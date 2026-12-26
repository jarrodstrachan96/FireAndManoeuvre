/*
**	Command & Conquer Generals Zero Hour(tm)
**	Copyright 2026 Electronic Arts Inc.
**
**	This program is free software: you can redistribute it and/or modify
**	it under the terms of the GNU General Public License as published by
**	the Free Software Foundation, either version 3 of the License, or
**	(at your option) any later version.
**
**	This program is distributed in the hope that it will be useful,
**	but WITHOUT ANY WARRANTY; without even the implied warranty of
**	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
**	GNU General Public License for more details.
**
**	You should have received a copy of the GNU General Public License
**	along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

// GeneralsX @feature Jarrod Strachan 24/12/2026 Our own temporal upscaling, where Apple's MetalFX is not to be had.
//
// The 3D scene is drawn smaller than the screen, each picture shifted by a different part of a pixel. Here every point
// of the screen gathers those pictures: what is known from before is fetched from where the surface was, held to what
// can be seen around it now, and mixed with the new picture by how close the nearest new dot lies.

#include "MetalOnVulkan.h"

#include <cstdio>

namespace
{

constexpr char kShaders[] = R"MSL(
#include <metal_stdlib>
using namespace metal;

struct UpUniforms
{
    float4 size;   // drawn width, height; screen width, height
    float4 jitter; // x, y in drawn pixels; z = 1: there is a picture from before
    float4 motion; // scale of the movements
};

struct UpVaryings
{
    float4 position [[position]];
    float2 uv;
};

struct UpOut
{
    float4 screen [[color(0)]];
    float4 kept   [[color(1)]];
};

vertex UpVaryings up_vs(uint vid [[vertex_id]])
{
    const float2 p = float2((vid == 1u) ? 3.0 : -1.0, (vid == 2u) ? 3.0 : -1.0);
    UpVaryings o;
    o.position = float4(p, 0.0, 1.0);
    o.uv = float2(p.x * 0.5 + 0.5, 0.5 - p.y * 0.5);
    return o;
}

// Brightness, and two of colour. Bright dots count for less, or single ones would sparkle.
static float3 upPack(float3 c)
{
    const float3 k = c / (1.0 + max(c.r, max(c.g, c.b)));
    return float3(0.25 * k.r + 0.5 * k.g + 0.25 * k.b, 0.5 * k.r - 0.5 * k.b, -0.25 * k.r + 0.5 * k.g - 0.25 * k.b);
}
static float3 upUnpack(float3 c)
{
    const float3 k = clamp(float3(c.x + c.y - c.z, c.x + c.z, c.x - c.y - c.z), float3(0.0), float3(0.9985));
    return k / (1.0 - max(k.r, max(k.g, k.b)));
}

static float3 upBefore(texture2d<float> tex, sampler linSmp, float2 uv, float2 size)
{
    const float2 texel = 1.0 / size;
    const float2 pos = uv * size;
    const float2 c = floor(pos - 0.5) + 0.5;
    const float2 f = pos - c;
    const float2 w0 = f * (-0.5 + f * (1.0 - 0.5 * f));
    const float2 w1 = 1.0 + f * f * (-2.5 + 1.5 * f);
    const float2 w2 = f * (0.5 + f * (2.0 - 1.5 * f));
    const float2 w3 = f * f * (-0.5 + 0.5 * f);
    const float2 w12 = w1 + w2;
    const float2 tc0 = (c - 1.0) * texel;
    const float2 tc3 = (c + 2.0) * texel;
    const float2 tc12 = (c + w2 / w12) * texel;
    float3 r = tex.sample(linSmp, float2(tc12.x, tc0.y)).rgb * (w12.x * w0.y);
    r += tex.sample(linSmp, float2(tc0.x, tc12.y)).rgb * (w0.x * w12.y);
    r += tex.sample(linSmp, tc12).rgb * (w12.x * w12.y);
    r += tex.sample(linSmp, float2(tc3.x, tc12.y)).rgb * (w3.x * w12.y);
    r += tex.sample(linSmp, float2(tc12.x, tc3.y)).rgb * (w12.x * w3.y);
    return r / (w12.x * w0.y + w0.x * w12.y + w12.x * w12.y + w3.x * w12.y + w12.x * w3.y);
}

fragment UpOut up_fs(UpVaryings in [[stage_in]],
                     texture2d<float> now [[texture(0)]],
                     depth2d<float> depthTex [[texture(1)]],
                     texture2d<float> motionTex [[texture(2)]],
                     texture2d<float> before [[texture(3)]],
                     sampler linSmp [[sampler(0)]],
                     constant UpUniforms &u [[buffer(0)]])
{
    const float2 at = in.uv * u.size.xy + u.jitter.xy; // this point in the picture as it was drawn
    const int2 maxPx = int2(u.size.xy) - 1;
    const int2 middle = int2(floor(at));
    const float scale = u.size.z / u.size.x;
    float3 m1 = float3(0.0), m2 = float3(0.0), sum = float3(0.0);
    float3 least = float3(9.0), most = float3(-9.0);
    float weight = 0.0, nearest = 9.0, closest = 1.1;
    int2 closestPx = clamp(middle, int2(0), maxPx);
    for (int y = -1; y <= 1; ++y)
    {
        for (int x = -1; x <= 1; ++x)
        {
            const int2 cell = middle + int2(x, y);
            const int2 q = clamp(cell, int2(0), maxPx);
            const float3 c = upPack(max(now.read(uint2(q)).rgb, float3(0.0)));
            const float2 away = float2(cell) + 0.5 - at;
            const float d2 = dot(away, away);
            // A dot counts for the points around it, sharply (a narrow bell, a little below nought further out).
            const float w = max(exp(-2.6 * d2) - 0.02, 0.0);
            sum += c * w;
            weight += w;
            nearest = min(nearest, d2);
            m1 += c;
            m2 += c * c;
            least = min(least, c);
            most = max(most, c);
            const float d = depthTex.read(uint2(q));
            if (d < closest)
            {
                closest = d;
                closestPx = q;
            }
        }
    }
    const float3 fresh = clamp(sum / max(weight, 1e-4), least, most);
    UpOut o;
    const float2 moved = motionTex.read(uint2(closestPx)).xy * u.motion.xy;
    const float2 huv = in.uv + moved / u.size.xy;
    if (u.jitter.z < 0.5 || huv.x < 0.0 || huv.y < 0.0 || huv.x > 1.0 || huv.y > 1.0)
    {
        o.screen = float4(upUnpack(fresh), 1.0);
        o.kept = float4(fresh, 1.0);
        return o;
    }
    const float3 mean = m1 / 9.0;
    const float3 sigma = sqrt(max(m2 / 9.0 - mean * mean, float3(0.0)));
    const float speed = length(moved);
    // What was before is held to what is around now: loosely while nothing moves, so that thin lines stay.
    const float room = mix(1.6, 1.0, saturate(speed / 4.0));
    const float3 lo = max(mean - sigma * room, least), hi = min(mean + sigma * room, most);
    float3 h = upBefore(before, linSmp, huv, u.size.zw);
    const float3 centre = (hi + lo) * 0.5, ext = max((hi - lo) * 0.5, float3(0.0005));
    const float3 rel = (h - centre) / ext;
    const float mx = max(abs(rel.x), max(abs(rel.y), abs(rel.z)));
    if (mx > 1.0) h = centre + (h - centre) / mx;
    // The closer a new dot, the more it counts.
    const float near = exp(-1.4 * nearest * scale * scale);
    const float share = mix(mix(0.035, 0.13, near), 0.35, saturate(speed / 24.0));
    const float3 r = mix(h, fresh, share);
    o.screen = float4(upUnpack(r), 1.0);
    o.kept = float4(r, 1.0);
    return o;
}
)MSL";

struct Uniforms
{
	float size[4], jitter[4], motion[4];
};

} // namespace

struct MTLFXTemporalScaler::State
{
	id<MTLDevice> device;
	id<MTLRenderPipelineState> pipeline;
	id<MTLSamplerState> smooth;
	id<MTLTexture> kept[2]; // what the screen showed, packed
	uint32_t turn = 0u;
	NSUInteger width = 0u, height = 0u;
	bool any = false;
};

MTLFXTemporalScaler::MTLFXTemporalScaler() = default;
MTLFXTemporalScaler::~MTLFXTemporalScaler() = default;

id<MTLFXTemporalScaler> MTLFXTemporalScalerDescriptor::newTemporalScalerWithDevice(const id<MTLDevice> &device)
{
	id<NSError> error;
	const id<MTLLibrary> library = device->newLibraryWithSource_options_error(nsText(kShaders), nil, &error);
	id<MTLRenderPipelineDescriptor> d = MTLRenderPipelineDescriptor::new_();
	d->vertexFunction = library->newFunctionWithName(nsText("up_vs"));
	d->fragmentFunction = library->newFunctionWithName(nsText("up_fs"));
	d->colorAttachments[0].pixelFormat = outputTextureFormat;
	d->colorAttachments[1].pixelFormat = MTLPixelFormatRGBA16Float;
	id<MTLFXTemporalScaler> f = new MTLFXTemporalScaler;
	f->s = std::make_unique<MTLFXTemporalScaler::State>();
	f->s->device = device;
	f->s->pipeline = library ? device->newRenderPipelineStateWithDescriptor_error(d, &error) : id<MTLRenderPipelineState>();
	id<MTLTextureDescriptor> t = MTLTextureDescriptor::texture2DDescriptorWithPixelFormat_width_height_mipmapped(MTLPixelFormatRGBA16Float, outputWidth, outputHeight, NO);
	t->usage = MTLTextureUsageRenderTarget | MTLTextureUsageShaderRead;
	for (id<MTLTexture> &k : f->s->kept)
		k = device->newTextureWithDescriptor(t);
	id<MTLSamplerDescriptor> smooth = MTLSamplerDescriptor::new_();
	smooth->minFilter = smooth->magFilter = MTLSamplerMinMagFilterLinear;
	f->s->smooth = device->newSamplerStateWithDescriptor(smooth);
	f->s->width = outputWidth;
	f->s->height = outputHeight;
	f->depthTextureFormat = depthTextureFormat;
	if (!f->s->pipeline || !f->s->kept[0] || !f->s->kept[1])
	{
		std::fprintf(stderr, "[Vulkan] No temporal upscaling: %s\n", error->localizedDescription->UTF8String());
		return nil;
	}
	return f;
}

void MTLFXTemporalScaler::encodeToCommandBuffer(const id<MTLCommandBuffer> &cb)
{
	if (!s || !colorTexture || !depthTexture || !motionTexture || !outputTexture)
		return;
	const uint32_t to = s->turn ^ 1u;
	id<MTLRenderPassDescriptor> pass = MTLRenderPassDescriptor::renderPassDescriptor();
	pass->colorAttachments[0].texture = outputTexture;
	pass->colorAttachments[1].texture = s->kept[to];
	id<MTLRenderCommandEncoder> e = cb->renderCommandEncoderWithDescriptor(pass);
	if (!e)
		return;
	Uniforms u = {};
	u.size[0] = static_cast<float>(inputContentWidth);
	u.size[1] = static_cast<float>(inputContentHeight);
	u.size[2] = static_cast<float>(s->width);
	u.size[3] = static_cast<float>(s->height);
	u.jitter[0] = jitterOffsetX;
	u.jitter[1] = jitterOffsetY;
	u.jitter[2] = (s->any && !reset) ? 1.0f : 0.0f;
	u.motion[0] = motionVectorScaleX;
	u.motion[1] = motionVectorScaleY;
	e->setRenderPipelineState(s->pipeline);
	e->setFragmentTexture_atIndex(colorTexture, 0u);
	e->setFragmentTexture_atIndex(depthTexture, 1u);
	e->setFragmentTexture_atIndex(motionTexture, 2u);
	e->setFragmentTexture_atIndex(s->kept[s->turn], 3u);
	e->setFragmentSamplerState_atIndex(s->smooth, 0u);
	e->setFragmentBytes_length_atIndex(&u, sizeof(u), 0u);
	e->drawPrimitives_vertexStart_vertexCount(MTLPrimitiveTypeTriangle, 0u, 3u);
	e->endEncoding();
	s->turn = to;
	s->any = true;
}
