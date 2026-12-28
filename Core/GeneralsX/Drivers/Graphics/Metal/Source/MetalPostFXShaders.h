/*
**	Fire & Manoeuvre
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

// FILE: MetalPostFXShaders.h ///////////////////////////////////////////////////
// Metal Shading Language source for native post-processing (compiled at runtime):
// screen-space ambient occlusion, multi-level bloom, filmic tone mapping and
// colour grading, vignette, FXAA and contrast-adaptive sharpening.
/////////////////////////////////////////////////////////////////////////////////

#pragma once

namespace GeneralsX
{
namespace Graphics
{
namespace Metal
{

static constexpr uint32_t kPFXMaxWaves = 6u;

// Must match struct PFXUniforms in the MSL source below.
struct PFXUniforms
{
	float texel[2];        // 1 / size of the texture being sampled
	float dir[2];          // blur direction (in texels)
	float depthScale[2];   // scene uv -> depth texture uv (depth may be larger than the scene)
	float pad0[2];
	float proj[4];         // _11, _22, _31, _32 of the D3D projection
	float depthParams[4];  // _33, _43, _34, _44
	float aoRadius;
	float aoIntensity;
	int   aoSamples;
	float bloomThreshold;
	float bloomIntensity;
	float exposure;
	float contrast;
	float saturation;
	float warmth;
	float vignette;
	float sharpen;
	int   flags;           // PFX_FLAG_* below
	float misc[4];         // x: time (s), y: heat distortion (pixels), z: bounce light strength, w: noise frame (TAA)
	float reproj[16];      // TAA: this frame's clip space -> last frame's (raw D3D row-major)
	float taa[4];          // x: weight of the new frame, y: history valid (0/1)
	float fx[4];           // x: dynamic light strength, y: water reflection strength, z: HDR peak (linear, 1 = SDR white), w: shock wave count
	float waveA[6][4];     // shock waves: view-space centre (z = forward distance), ring radius
	float waveB[6][4];     // x: amplitude (pixels at 1080p), y: ring width, z: brightness
	float waveUp[4];       // world up in the same view space (the ground plane's normal)
	float detailSun[4];    // surface detail: direction to the sun in that view space, w = ambient share
	float detailParams[4]; // x: strength, y: sun brightness, z: sample step (pixels)
	float blur[4];         // x: depth of field strength, y: motion blur strength, z: max blur (pixels at 1080p), w: fire glow strength
	float grade[4];        // dynamic grading: rgb = tint on the light (linear), w = saturation
	float grade2[4];       // x = contrast change; auto exposure / adaptation passes: y = blend, z = strength, w = unused
	float view[4];         // the 3D view inside the picture: left, top, right, bottom (0..1)
	float shift[4];        // camera shake: xy = how far the picture is moved within it (right, down); z = more sharpening while the camera moves; w = lightning flash
};

enum : int
{
	PFX_FLAG_AO       = 1 << 0,
	PFX_FLAG_BLOOM    = 1 << 1,
	PFX_FLAG_FILMIC   = 1 << 2,
	PFX_FLAG_VIGNETTE = 1 << 3,
	PFX_FLAG_FXAA     = 1 << 4,
	PFX_FLAG_SHARPEN  = 1 << 5,
	PFX_FLAG_SHADOW   = 1 << 6,
	PFX_FLAG_LIGHTS   = 1 << 7,
	PFX_FLAG_REFLECT  = 1 << 8,
	PFX_FLAG_GI       = 1 << 9,
	PFX_FLAG_ATMOS    = 1 << 10,
	PFX_FLAG_HEAT     = 1 << 11,
	PFX_FLAG_GRADE    = 1 << 12,
	PFX_FLAG_HDR      = 1 << 13,  // output may exceed 1 (extended-range display), up to fx.z
	PFX_FLAG_WATER    = 1 << 14,  // water detail: depth colour, foam, sun glints (texture 9)
	PFX_FLAG_DETAIL   = 1 << 15,  // surface detail: relief shading + highlights (texture 10)
	PFX_FLAG_WEATHER  = 1 << 16,  // cloud shadows and wet ground (texture 11)
	PFX_FLAG_SPARKS   = 1 << 17,  // sparks, embers and fireballs (texture 12, linear HDR, added)
	PFX_FLAG_GLOW     = 1 << 18,  // fire glow: emissive particles (texture 8 rgb, linear HDR, added)
	PFX_FLAG_PLUME    = 1 << 19,  // volumetric smoke (texture 13: rgb in-scattered + emitted, a = transmittance)
	PFX_FLAG_WATERMASK = 1 << 20, // water in front of the scene (texture 14, depth-texture uv): soften AO / sky darkening there
	PFX_FLAG_DYNGRADE = 1 << 21,  // dynamic grading (grade, grade2.x)
	PFX_FLAG_AUTOEXP  = 1 << 22,  // auto exposure (texture 15: adapted exposure in stops)
	PFX_FLAG_RELIGHT  = 1 << 23,  // natural light (texture 16: new light / the light the scene was drawn with)
	PFX_FLAG_GLOSS    = 1 << 24   // surface reflections (texture 17: rgb = reflected light, a = share of the surface it replaces)
};

// Heat-distortion mask: additive particles re-drawn into a small R16F target (heat_vs / heat_fs, buffer 2).
struct HeatDrawUniforms
{
	float worldViewProj[16];
	float params[4];         // x: 1 = colour already weighted by alpha (One/One blending), y: 1 / soft fade distance (0 = off),
	                         // zw: the projection's depth terms (_33, _43)
};
static_assert(sizeof(HeatDrawUniforms) == 80, "HeatDrawUniforms layout");

// Sun-shadow resolve pass (pfx_shadow_fs, buffer 1). Matrices are raw D3D
// row-major memory, which MSL reads as the transpose: m * v == v * M (D3D).
struct PFXShadowUniforms
{
	float invViewProj[16];   // clip -> world for the scene camera
	float lightViewProj[16]; // world -> shadow-map clip
	float toSun[4];          // xyz: unit vector towards the sun
	float camPos[4];         // xyz: camera position in world space
	float params[4];         // x: 1/map size, y: normal offset (world), z: depth bias, w: filter radius (texels)
	float light[4];          // x: sun diffuse luma, y: ambient luma, z: intensity, w: tap count
	float depthScale[2];
	float pad[2];
};
static_assert(sizeof(PFXShadowUniforms) == 208, "PFXShadowUniforms layout");

// Per-draw uniforms for rendering shadow casters (shadow_vs / shadow_alpha_fs, buffer 2).
struct ShadowDrawUniforms
{
	float worldLightViewProj[16];
	float alpha[4];          // x: alpha-test reference (0..1)
};
static_assert(sizeof(ShadowDrawUniforms) == 80, "ShadowDrawUniforms layout");

// Natural light (pfx_relight_fs, buffer 1); see SkyLight.h.
struct PFXRelightUniforms
{
	float invViewProj[16];   // raw D3D row-major (view * proj)^-1
	float camPos[4];         // xyz, w = share of the new light (0..1)
	float sunToward[4];      // xyz, w = shadow strength
	float sunColor[4];       // linear
	float up[4], down[4];    // sky and ground light on surfaces facing each way (linear)
	float toward[4];         // w = azimuth x
	float away[4];           // w = azimuth y
	float side[4];
	float mapAmbient[4];     // the map's lights, in display numbers; w = how many
	float mapToward[3][4];
	float mapDiffuse[3][4];
	float depthScale[2];
	float texel[2];
	float have[4];           // sun shadows, ambient occlusion, water mask (0/1 each)
};
static_assert(sizeof(PFXRelightUniforms) == 336, "PFXRelightUniforms layout");

// Per-draw uniforms for the screen movement of things that move (motion_vs / motion_fs, buffer 2).
struct MotionDrawUniforms
{
	float worldViewProjDrawn[16]; // as the scene drew it: jitter and half-pixel offset included
	float worldViewProj[16];      // this frame, without them
	float prevWorldViewProj[16];  // last frame, without them
	float params[4];              // x: alpha-test reference, y: depth tolerance, zw: scene size in pixels
	uint32_t skin[4];             // x: motion_skin_vs: the vertex last frame's shape begins with
};
static_assert(sizeof(MotionDrawUniforms) == 224, "MotionDrawUniforms layout");

static const char *kPostFXMSL = R"MSL(
// Ray-tracing instance masks: 1 = the world as drawn, 2 = aircraft lowered for their sun shadow.
constant uint kRTMaskWorld = 1u;
#include <metal_stdlib>
using namespace metal;

struct PFXUniforms
{
    float2 texel;
    float2 dir;
    float2 depthScale;
    float2 pad0;
    float4 proj;         // _11, _22, _31, _32
    float4 depthParams;  // _33, _43, _34, _44
    float aoRadius;
    float aoIntensity;
    int   aoSamples;
    float bloomThreshold;
    float bloomIntensity;
    float exposure;
    float contrast;
    float saturation;
    float warmth;
    float vignette;
    float sharpen;
    int   flags;
    float4 misc;
    float4x4 reproj;
    float4 taa;
    float4 fx;
    float4 waveA[6];
    float4 waveB[6];
    float4 waveUp;
    float4 detailSun;
    float4 detailParams;
    float4 blur;
    float4 grade;
    float4 grade2;
    float4 view;
    float4 shift;
};

constant int PFX_FLAG_AO       = 1 << 0;
constant int PFX_FLAG_BLOOM    = 1 << 1;
constant int PFX_FLAG_FILMIC   = 1 << 2;
constant int PFX_FLAG_VIGNETTE = 1 << 3;
constant int PFX_FLAG_FXAA     = 1 << 4;
constant int PFX_FLAG_SHARPEN  = 1 << 5;
constant int PFX_FLAG_SHADOW   = 1 << 6;
constant int PFX_FLAG_LIGHTS   = 1 << 7;
constant int PFX_FLAG_REFLECT  = 1 << 8;
constant int PFX_FLAG_GI       = 1 << 9;
constant int PFX_FLAG_ATMOS    = 1 << 10;
constant int PFX_FLAG_HEAT     = 1 << 11;
constant int PFX_FLAG_GRADE    = 1 << 12;
constant int PFX_FLAG_HDR      = 1 << 13;
constant int PFX_FLAG_WATER    = 1 << 14;
constant int PFX_FLAG_DETAIL   = 1 << 15;
constant int PFX_FLAG_WEATHER  = 1 << 16;
constant int PFX_FLAG_SPARKS   = 1 << 17;
constant int PFX_FLAG_GLOW     = 1 << 18;
constant int PFX_FLAG_PLUME    = 1 << 19;
constant int PFX_FLAG_WATERMASK = 1 << 20;
constant int PFX_FLAG_DYNGRADE = 1 << 21;
constant int PFX_FLAG_AUTOEXP  = 1 << 22;
constant int PFX_FLAG_RELIGHT  = 1 << 23;
constant int PFX_FLAG_GLOSS    = 1 << 24;

// Brightest value the output may take: SDR white, or the HDR peak.
static float pfxPeak(constant PFXUniforms &u) { return ((u.flags & PFX_FLAG_HDR) != 0u) ? max(u.fx.z, 1.0) : 1.0; }

struct PFXVaryings
{
    float4 position [[position]];
    float2 uv;
};

// Full-screen triangle; uv origin top-left like D3D8 / Metal textures.
vertex PFXVaryings pfx_vs(uint vid [[vertex_id]])
{
    const float2 p = float2((vid == 1u) ? 3.0 : -1.0, (vid == 2u) ? 3.0 : -1.0);
    PFXVaryings o;
    o.position = float4(p, 0.0, 1.0);
    o.uv = float2(p.x * 0.5 + 0.5, 0.5 - p.y * 0.5);
    return o;
}

static float luma(float3 c) { return dot(c, float3(0.2126, 0.7152, 0.0722)); }

// ---------------------------------------------------------------------------
// Ambient occlusion
// ---------------------------------------------------------------------------
// D3D row-vector projection: clip.z = z*_33 + _43, clip.w = z*_34 + _44.
static float linearDepth(float d, constant PFXUniforms &u)
{
    const float a = u.depthParams.x, b = u.depthParams.y, c = u.depthParams.z, e = u.depthParams.w;
    // d = (z*a + b) / (z*c + e)  ->  z = (b - d*e) / (d*c - a); return clip.w (positive forward depth)
    const float z = (b - d * e) / (d * c - a);
    return z * c + e;
}

static float3 viewPosition(float2 uv, float w, constant PFXUniforms &u)
{
    const float2 ndc = float2(uv.x * 2.0 - 1.0, 1.0 - uv.y * 2.0);
    // clip.x = x*_11 + z*_31; using w as the forward distance (|z| for _34 = +/-1)
    return float3((ndc.x * w - u.proj.z * w) / u.proj.x, (ndc.y * w - u.proj.w * w) / u.proj.y, w);
}

static float2 projectToUV(float3 p, constant PFXUniforms &u)
{
    const float2 ndc = float2((p.x * u.proj.x) / p.z + u.proj.z, (p.y * u.proj.y) / p.z + u.proj.w);
    return float2(ndc.x * 0.5 + 0.5, 0.5 - ndc.y * 0.5);
}

static float ign(float2 px) // interleaved gradient noise
{
    return fract(52.9829189 * fract(dot(px, float2(0.06711056, 0.00583715))));
}

fragment float4 pfx_ao_fs(PFXVaryings in [[stage_in]],
                          depth2d<float> depthTex [[texture(0)]],
                          sampler pointSmp [[sampler(0)]],
                          constant PFXUniforms &u [[buffer(0)]])
{
    const float d = depthTex.sample(pointSmp, in.uv * u.depthScale);
    if (d >= 0.99999) return float4(1.0);

    const float w = linearDepth(d, u);
    const float3 P = viewPosition(in.uv, w, u);
    float3 N = normalize(cross(dfdx(P), dfdy(P)));
    if (dot(N, -P) < 0.0) N = -N;

    // Radius scales with distance so the effect looks the same at any camera height.
    const float radius = u.aoRadius * w * 0.07;
    const int count = clamp(u.aoSamples, 4, 32);
    const float rot = ign(in.position.xy + 5.588238 * u.misc.w) * 6.2831853;

    // Tangent frame around N
    const float3 up = abs(N.y) < 0.95 ? float3(0, 1, 0) : float3(1, 0, 0);
    const float3 T = normalize(cross(up, N));
    const float3 B = cross(N, T);

    float occlusion = 0.0;
    for (int i = 0; i < count; ++i)
    {
        const float fi = (float(i) + 0.5) / float(count);
        const float ang = fi * 6.2831853 * 2.618 + rot;   // golden-angle spiral
        const float r = sqrt(fi);
        const float h = sqrt(max(0.0, 1.0 - r * r));       // cosine-weighted hemisphere
        const float3 dirV = T * (cos(ang) * r) + B * (sin(ang) * r) + N * h;
        const float3 S = P + dirV * radius * mix(0.25, 1.0, fi);

        const float2 suv = projectToUV(S, u);
        if (any(suv < 0.0) || any(suv > 1.0)) continue;
        const float sceneW = linearDepth(depthTex.sample(pointSmp, suv * u.depthScale), u);
        const float rangeCheck = smoothstep(0.0, 1.0, radius / max(abs(P.z - sceneW), 1e-4));
        occlusion += (sceneW < S.z - radius * 0.02 ? 1.0 : 0.0) * rangeCheck;
    }
    const float ao = 1.0 - (occlusion / float(count)) * u.aoIntensity;
    return float4(clamp(ao, 0.25, 1.0), w, 0.0, 1.0); // never fully black, whatever the strength
}

// Depth-aware separable blur of the AO term (r = ao, g = linear depth).
fragment float4 pfx_ao_blur_fs(PFXVaryings in [[stage_in]],
                               texture2d<float> aoTex [[texture(0)]],
                               sampler linSmp [[sampler(0)]],
                               constant PFXUniforms &u [[buffer(0)]])
{
    const float2 c = aoTex.sample(linSmp, in.uv).rg;
    float sum = c.r * 0.2270;
    float wsum = 0.2270;
    const float weights[4] = { 0.1945, 0.1216, 0.0540, 0.0162 };
    for (int i = 1; i <= 4; ++i)
    {
        for (int s = -1; s <= 1; s += 2)
        {
            const float2 o = aoTex.sample(linSmp, in.uv + u.dir * u.texel * float(i * s)).rg;
            const float dw = exp(-abs(o.g - c.g) / max(c.g * 0.02, 1e-3));
            const float wgt = weights[i - 1] * dw;
            sum += o.r * wgt;
            wsum += wgt;
        }
    }
    return float4(sum / wsum, c.g, 0.0, 1.0);
}

// Denoise of the ray-traced sun shadow, sized like a real penumbra: the blur only spreads as
// far as the shadow's own soft edge (the sun's width times the distance to what casts it).
// A shadow touching its caster stays crisp; a helicopter's shadow keeps its shape instead of
// melting into a round blob. Input / output: r shadow, g distance from the camera, b blocker
// distance (0: lit). u.pad0.x = tan(sun half-angle), u.proj.y = projection _22.
fragment float4 pfx_rt_shadow_blur_fs(PFXVaryings in [[stage_in]],
                                      texture2d<float> tex [[texture(0)]],
                                      sampler linSmp [[sampler(0)]],
                                      constant PFXUniforms &u [[buffer(0)]])
{
    constexpr sampler pointSmp(filter::nearest, address::clamp_to_edge);
    const float4 c = tex.sample(pointSmp, in.uv);
    if (c.g <= 0.0)
    {
        return c;
    }
    const float depthTol = max(c.g * 0.02, 1e-3);
    // Lit pixels beside a shadow take that shadow's blocker, so its edge softens on both sides.
    float blocker = c.b;
    for (int i = 1; i <= 4; ++i)
    {
        for (int s = -1; s <= 1; s += 2)
        {
            const float4 o = tex.sample(pointSmp, in.uv + u.dir * u.texel * float(2 * i * s));
            if (o.b > 0.0 && abs(o.g - c.g) < depthTol * 3.0)
            {
                blocker = max(blocker, o.b);
            }
        }
    }
    // Penumbra half-width in pixels of this texture.
    const float worldPerPixel = 2.0 * c.g / max(u.proj.y * float(tex.get_height()), 1e-3);
    const float pen = blocker * u.pad0.x / max(worldPerPixel, 1e-4);
    const float stepPx = clamp(pen, 0.3, 6.0) / 4.0;
    float2 sum = c.ra * 0.2270; // the shadow and how much of the sun is seen
    float wsum = 0.2270;
    const float weights[4] = { 0.1945, 0.1216, 0.0540, 0.0162 };
    for (int i = 1; i <= 4; ++i)
    {
        for (int s = -1; s <= 1; s += 2)
        {
            const float4 o = tex.sample(linSmp, in.uv + u.dir * u.texel * (stepPx * float(i * s)));
            const float wgt = weights[i - 1] * exp(-abs(o.g - c.g) / depthTol);
            sum += o.ra * wgt;
            wsum += wgt;
        }
    }
    return float4(sum.x / wsum, c.g, blocker, sum.y / wsum);
}

// ---------------------------------------------------------------------------
// Bloom: soft-knee bright pass, then dual-filter down/up chain
// ---------------------------------------------------------------------------
static float3 srgbToLinear(float3 c) { return pow(max(c, 0.0), 2.2); }
static float3 linearToSrgb(float3 c) { return pow(max(c, 0.0), 1.0 / 2.2); }

fragment float4 pfx_bright_fs(PFXVaryings in [[stage_in]],
                              texture2d<float> src [[texture(0)]],
                              sampler linSmp [[sampler(0)]],
                              constant PFXUniforms &u [[buffer(0)]])
{
    const float2 t = u.texel;
    float3 c = src.sample(linSmp, in.uv + float2(-t.x, -t.y)).rgb;
    c += src.sample(linSmp, in.uv + float2( t.x, -t.y)).rgb;
    c += src.sample(linSmp, in.uv + float2(-t.x,  t.y)).rgb;
    c += src.sample(linSmp, in.uv + float2( t.x,  t.y)).rgb;
    c = srgbToLinear(c * 0.25);
    const float br = max(c.r, max(c.g, c.b));
    const float knee = u.bloomThreshold * 0.5;
    float soft = clamp(br - u.bloomThreshold + knee, 0.0, 2.0 * knee);
    soft = soft * soft / (4.0 * knee + 1e-4);
    const float contrib = max(soft, br - u.bloomThreshold) / max(br, 1e-4);
    return float4(c * contrib, 1.0);
}

// Fire glow and the burning part of the smoke into the bloom chain (added onto the bright pass).
fragment float4 pfx_glow_bloom_fs(PFXVaryings in [[stage_in]],
                                  texture2d<float> src [[texture(0)]],
                                  sampler linSmp [[sampler(0)]],
                                  constant PFXUniforms &u [[buffer(0)]])
{
    return float4(min(src.sample(linSmp, in.uv).rgb * (0.6 * u.blur.w), float3(16.0)), 0.0);
}

fragment float4 pfx_plume_bloom_fs(PFXVaryings in [[stage_in]],
                                   texture2d<float> src [[texture(0)]],
                                   sampler linSmp [[sampler(0)]],
                                   constant PFXUniforms &u [[buffer(0)]])
{
    return float4(min(max(src.sample(linSmp, in.uv).rgb - 0.9, float3(0.0)) * 0.6, float3(16.0)), 0.0);
}

// Sparks and fireballs into the bloom chain (added onto the bright pass).
fragment float4 pfx_spark_bloom_fs(PFXVaryings in [[stage_in]],
                                   texture2d<float> src [[texture(0)]],
                                   sampler linSmp [[sampler(0)]],
                                   constant PFXUniforms &u [[buffer(0)]])
{
    const float4 s = src.sample(linSmp, in.uv);
    return float4(min(s.rgb * (0.5 * (1.0 - saturate(s.a))), float3(16.0)), 0.0);
}

fragment float4 pfx_down_fs(PFXVaryings in [[stage_in]],
                            texture2d<float> src [[texture(0)]],
                            sampler linSmp [[sampler(0)]],
                            constant PFXUniforms &u [[buffer(0)]])
{
    const float2 t = u.texel;
    float3 c = src.sample(linSmp, in.uv).rgb * 4.0;
    c += src.sample(linSmp, in.uv + float2(-t.x, -t.y)).rgb;
    c += src.sample(linSmp, in.uv + float2( t.x, -t.y)).rgb;
    c += src.sample(linSmp, in.uv + float2(-t.x,  t.y)).rgb;
    c += src.sample(linSmp, in.uv + float2( t.x,  t.y)).rgb;
    return float4(c / 8.0, 1.0);
}

// Tent upsample of the smaller level; blended additively onto the larger one.
fragment float4 pfx_up_fs(PFXVaryings in [[stage_in]],
                          texture2d<float> src [[texture(0)]],
                          sampler linSmp [[sampler(0)]],
                          constant PFXUniforms &u [[buffer(0)]])
{
    const float2 t = u.texel;
    float3 c = src.sample(linSmp, in.uv).rgb * 4.0;
    c += (src.sample(linSmp, in.uv + float2(-t.x, 0)).rgb + src.sample(linSmp, in.uv + float2(t.x, 0)).rgb +
          src.sample(linSmp, in.uv + float2(0, -t.y)).rgb + src.sample(linSmp, in.uv + float2(0, t.y)).rgb) * 2.0;
    c += src.sample(linSmp, in.uv + float2(-t.x, -t.y)).rgb + src.sample(linSmp, in.uv + float2(t.x, -t.y)).rgb +
         src.sample(linSmp, in.uv + float2(-t.x,  t.y)).rgb + src.sample(linSmp, in.uv + float2(t.x,  t.y)).rgb;
    return float4(c / 16.0, 1.0);
}

// ---------------------------------------------------------------------------
// Composite: AO, bloom, filmic tone curve, grading, vignette
// ---------------------------------------------------------------------------
// Neutral tone curve: the game's art is authored for direct display, so everything up
// to 0.8 passes through unchanged and only light pushed past that (dynamic lights, bloom,
// reflections) rolls off smoothly towards white. Applied to the brightest channel so
// hues are kept.
static float3 filmicShoulder(float3 x, float peak)
{
    // Unchanged below the knee; above it, rolls off smoothly towards the peak (SDR white,
    // or the display's HDR peak), so mid-tones look the same in SDR and HDR.
    const float k = 0.8;
    const float m = max(x.r, max(x.g, x.b));
    if (m <= k)
    {
        return max(x, 0.0);
    }
    const float mapped = k + (peak - k) * (1.0 - exp(-(m - k) / (peak - k)));
    return max(x, 0.0) * (mapped / m);
}

// Explosion shock waves: a ring expanding over the ground plane through the blast bends the view outwards at its
// front and back in behind it (smooth across object edges). Gives how far, and adds the light of it.
static float2 waveBend(float2 uv, constant PFXUniforms &u, thread float &waveLight)
{
    float2 waveOffset = float2(0.0);
    const int waves = int(u.fx.w);
    if (waves > 0)
    {
        const float3 ray = viewPosition(uv, 1.0, u);
        const float3 up = u.waveUp.xyz;
        const float rn = dot(ray, up);
        const float aspect = u.texel.y / u.texel.x;
        {
            for (int i = 0; i < waves; ++i)
            {
                const float4 a = u.waveA[i];
                const float4 b = u.waveB[i];
                const float t = dot(a.xyz, up) / ((abs(rn) > 1e-5) ? rn : 1e-5);
                if (t <= 0.0)
                {
                    continue;
                }
                const float x = (length(ray * t - a.xyz) - a.w) / max(b.y, 1.0);
                if (abs(x) > 3.0)
                {
                    continue;
                }
                const float2 c = projectToUV(a.xyz, u);
                float2 dir = (uv - c) * float2(aspect, 1.0);
                const float dl = length(dir);
                dir = (dl > 1e-5) ? dir / dl : float2(0.0);
                const float profile = x * exp(-x * x * 1.5);            // push out ahead, pull in behind
                waveOffset -= dir * float2(1.0 / aspect, 1.0) * (profile * b.x / 1080.0);
                waveLight += b.z * exp(-x * x * 3.0);
            }
        }
    }
    return waveOffset;
}

fragment float4 pfx_composite_fs(PFXVaryings in [[stage_in]],
                                 texture2d<float> scene [[texture(0)]],
                                 texture2d<float> aoTex [[texture(1)]],
                                 texture2d<float> bloomTex [[texture(2)]],
                                 texture2d<float> shadowTex [[texture(3)]],
                                 texture2d<float> lightTex [[texture(4)]],
                                 texture2d<float> reflectTex [[texture(5)]],
                                 texture2d<float> giTex [[texture(6)]],
                                 texture2d<float> atmosTex [[texture(7)]],
                                 texture2d<float> heatTex [[texture(8)]],
                                 texture2d<float> waterTex [[texture(9)]],
                                 texture2d<float> detailTex [[texture(10)]],
                                 texture2d<float> weatherTex [[texture(11)]],
                                 texture2d<float> sparkTex [[texture(12)]],
                                 texture2d<float> plumeTex [[texture(13)]],
                                 texture2d<float> waterMaskTex [[texture(14)]],
                                 texture2d<float> exposureTex [[texture(15)]],
                                 texture2d<float> relightTex [[texture(16)]],
                                 texture2d<float> glossTex [[texture(17)]],
                                 sampler linSmp [[sampler(0)]],
                                 constant PFXUniforms &u [[buffer(0)]])
{
    // GeneralsX @bugfix Jarrod Strachan 25/12/2026 Shock waves bend the finished picture (pfx_final_fs): bent here, the
    // smoothing over several frames took it for detail that comes and goes, and smeared all that a wave passed over.
    float waveLight = 0.0;
    const float2 bent = waveBend(in.uv, u, waveLight);
    const float2 waveOffset = (u.waveUp.w > 0.5) ? float2(0.0) : bent;
    waveLight = (u.waveUp.w > 0.5) ? 0.0 : waveLight;

    // Heat distortion: rising, wavering offsets where hot particles are.
    float2 suv = in.uv + waveOffset;
    if ((u.flags & PFX_FLAG_HEAT) != 0u)
    {
        const float m = min(heatTex.sample(linSmp, in.uv).a, 1.5);
        if (m > 0.002)
        {
            const float t = u.misc.x;
            const float2 p = in.uv / u.texel * (1080.0 / max(1.0 / u.texel.y, 1.0)); // resolution-independent
            const float2 w = float2(sin(p.y * 0.11 + t * 6.3 + sin(p.x * 0.07 + t * 1.3) * 1.8),
                                    cos(p.x * 0.09 - t * 4.7 + sin(p.y * 0.05 - t * 0.9) * 1.6));
            suv += w * u.texel * (u.misc.y * m);
        }
    }
    const float4 src = scene.sample(linSmp, suv);
    const float3 base = srgbToLinear(src.rgb);
    float3 lin = base * (1.0 + waveLight);

    // Open water is lit by the sky it reflects and the light under it: a rock or hull beside
    // it barely darkens it, and a shadow on it is lighter than on the ground.
    const float onWater = ((u.flags & PFX_FLAG_WATERMASK) != 0u) ? waterMaskTex.sample(linSmp, in.uv * u.depthScale).r : 0.0;
    const bool relit = (u.flags & PFX_FLAG_RELIGHT) != 0;
    if (relit)
    {
        // Lit again by the sun and sky; shadows and ambient occlusion are already in it.
        lin *= relightTex.sample(linSmp, in.uv).rgb;
    }
    if (!relit && ((u.flags & PFX_FLAG_SHADOW) != 0u))
    {
        lin *= mix(shadowTex.sample(linSmp, in.uv).r, 1.0, 0.3 * onWater);
    }

    // Light from fires, explosions, sparks and lamps (kept apart so night grading can leave
    // its colour alone: by night the eye sees dim light grey-blue, bright light in colour).
    float3 emitted = float3(0.0);
    float ao = 1.0;
    if ((u.flags & PFX_FLAG_AO) != 0u)
    {
        ao = mix(aoTex.sample(linSmp, in.uv).r, 1.0, 0.85 * onWater);
        lin *= relit ? 1.0 : ao;
    }
    if ((u.flags & PFX_FLAG_LIGHTS) != 0u)
    {
        // The light pass stores (dynamic light) / (sun + sky light) per pixel; the scene
        // colour divided by its own lighting is the surface colour, so this adds the
        // dynamic light as if the surface had been lit by it.
        const float3 dl = base * lightTex.sample(linSmp, in.uv).rgb * (ao * u.fx.x);
        lin += dl;
        emitted += max(dl, float3(0.0));
    }
    if ((u.flags & PFX_FLAG_GI) != 0u)
    {
        // Same idea as the dynamic lights: bounce light / this pixel's own lighting.
        // Negative where the sky is hidden (under cover, in alleys): darkens the flat ambient.
        lin += base * giTex.sample(linSmp, in.uv).rgb * (ao * u.misc.z * (1.0 - 0.75 * onWater));
        lin = max(lin, float3(0.0));
    }
    if ((u.flags & PFX_FLAG_WEATHER) != 0u)
    {
        // Cloud shadows and wet ground: a = light multiplier, rgb = wet sheen and glints.
        const float4 we = weatherTex.sample(linSmp, in.uv);
        lin = lin * we.a + we.rgb;
    }
    if ((u.flags & PFX_FLAG_DETAIL) != 0u)
    {
        // Surface relief from the textures (a = shading ratio), highlights where the sun reaches.
        const float4 dt = detailTex.sample(linSmp, in.uv);
        const float lit = ((u.flags & PFX_FLAG_SHADOW) != 0u) ? shadowTex.sample(linSmp, in.uv).r : 1.0;
        lin = lin * mix(1.0, dt.a, lit * 0.6 + 0.4) + dt.rgb * lit;
    }
    if ((u.flags & PFX_FLAG_GLOSS) != 0u)
    {
        // The sky and the surroundings in metal, glass, paint and wet ground.
        const float4 rf = glossTex.sample(linSmp, in.uv);
        lin = lin * (1.0 - rf.a) + rf.rgb;
    }
    if ((u.flags & PFX_FLAG_SPARKS) != 0u)
    {
        // Sparks, embers and fireballs give their own light (linear HDR, added).
        // Clods of earth hide what is behind them (a); sparks and flames add light (a = 0).
        const float4 sp = sparkTex.sample(linSmp, in.uv);
        lin = lin * (1.0 - saturate(sp.a)) + sp.rgb;
        emitted = emitted * (1.0 - saturate(sp.a)) + max(sp.rgb, float3(0.0));
    }
    if ((u.flags & PFX_FLAG_GLOW) != 0u)
    {
        // Fire glow: flames and explosions burn brighter than white (linear HDR, added).
        const float3 gl = heatTex.sample(linSmp, in.uv).rgb * u.blur.w;
        lin += gl;
        emitted += max(gl, float3(0.0));
    }
    // The share of this pixel's light that fire and lamps give it (a flame or explosion
    // sprite itself counts in full where its glow is noticeable).
    // (Half the light from fire is enough to see its colour fully.)
    float fireShare = saturate(1.9 * luma(emitted) / max(luma(lin), 1.0e-4));
    if ((u.flags & PFX_FLAG_GLOW) != 0u)
    {
        fireShare = max(fireShare, saturate(luma(heatTex.sample(linSmp, in.uv).rgb) * 6.0));
    }
    float4 water = float4(0.0);
    if ((u.flags & PFX_FLAG_WATER) != 0u)
    {
        // Deeper water absorbs red first: darker and bluer with depth, shallows unchanged.
        water = waterTex.sample(linSmp, in.uv);
        lin *= mix(float3(1.0), float3(0.38, 0.62, 0.72), water.a);
    }
    if ((u.flags & PFX_FLAG_REFLECT) != 0u)
    {
        const float4 r = reflectTex.sample(linSmp, in.uv);
        lin = mix(lin, r.rgb, clamp(r.a * u.fx.y, 0.0, 1.0));
    }
    if ((u.flags & PFX_FLAG_WATER) != 0u)
    {
        // Foam and sun glints sit on the surface; glints vanish in shadow.
        const float lit = ((u.flags & PFX_FLAG_SHADOW) != 0u) ? shadowTex.sample(linSmp, in.uv).r : 1.0;
        lin += water.rgb * mix(0.35, 1.0, lit);
    }
    if ((u.flags & PFX_FLAG_PLUME) != 0u)
    {
        // Volumetric smoke in front of the surface: rgb = light it sends here, a = what shows through.
        float4 pl = plumeTex.sample(linSmp, in.uv);
        // Never a wall: at least 30% of what is behind shows through, so a unit in the smoke
        // can still be seen and picked out (the smoke's own light is thinned to match).
        if (pl.a < 0.3)
        {
            pl.rgb *= 0.7 / max(1.0 - pl.a, 1e-3);
            pl.a = 0.3;
        }
        lin = lin * pl.a + pl.rgb;
    }
    if ((u.flags & PFX_FLAG_ATMOS) != 0u)
    {
        // rgb: light scattered towards the camera (haze, sun shafts), a: share of the surface hidden.
        const float4 a = atmosTex.sample(linSmp, in.uv);
        lin = lin * (1.0 - a.a) + a.rgb;
    }
    if ((u.flags & PFX_FLAG_BLOOM) != 0u)
    {
        lin += bloomTex.sample(linSmp, in.uv).rgb * u.bloomIntensity;
    }

    if ((u.flags & PFX_FLAG_AUTOEXP) != 0u)
    {
        // The eye adapting: exposure in stops, eased over a second or two (see pfx_adapt_fs).
        lin *= exp2(exposureTex.read(uint2(0, 0)).r);
    }
    if ((u.flags & PFX_FLAG_DYNGRADE) != 0u)
    {
        // The light's colour at this time of day and in this weather (cool at night, golden at
        // dusk, grey under storm cloud). Firelight keeps its own colour.
        lin *= mix(u.grade.rgb, float3(1.0), fireShare);
    }
    const float peak = pfxPeak(u);
    float3 g = ((u.flags & PFX_FLAG_FILMIC) != 0u) ? linearToSrgb(filmicShoulder(lin * u.exposure, peak)) : linearToSrgb(min(lin, float3(peak)));
    if ((u.flags & PFX_FLAG_GRADE) != 0u)
    {
        // Gentle S-curve: steeper through the mid-tones, black and white unchanged, no clipping
        // (below 1 it flattens the mid-tones instead). HDR highlights above white pass through.
        const float k = clamp((u.contrast - 1.0) * 2.0, -0.9, 0.9);
        const float3 over = max(g - 1.0, 0.0);
        g = clamp(g, 0.0, 1.0);
        g += k * g * (1.0 - g) * (2.0 * g - 1.0);
        g = mix(float3(luma(g)), g, u.saturation);
        g *= float3(1.0 + u.warmth * 0.06, 1.0, 1.0 - u.warmth * 0.06);
        g += over;
    }
    if ((u.flags & PFX_FLAG_DYNGRADE) != 0u)
    {
        // Saturation and contrast for the time and weather: muted at night and under cloud,
        // richer in low warm sun; flatter under overcast, punchier in clear light.
        const float3 over = max(g - 1.0, 0.0);
        g = clamp(g, 0.0, 1.0);
        // Muted where the light is dim; where fire, explosions and lamps light it, in full
        // colour - richer the more muted the rest is, so at night explosions and fires stand
        // out yellow and orange against the blue-grey.
        const float muted = max(1.0 - u.grade.w, 0.0);
        g = mix(float3(luma(g)), g, mix(u.grade.w, 1.0 + 0.6 * muted, fireShare));
        const float k = clamp(u.grade2.x * 2.0, -0.9, 0.9);
        g += k * g * (1.0 - g) * (2.0 * g - 1.0);
        g = max(g, 0.0) + over;
    }

    if ((u.flags & PFX_FLAG_VIGNETTE) != 0u)
    {
        const float2 v = (in.uv - 0.5) * 1.4142;
        g *= 1.0 - u.vignette * smoothstep(0.35, 1.0, dot(v, v));
    }
    return float4(clamp(g, float3(0.0), linearToSrgb(float3(peak))), src.a);
}

// ---------------------------------------------------------------------------
// Auto exposure: the picture's average brightness (log2 of luminance, so a few very bright
// pixels - fire, explosions - barely move it), reduced 64x64 -> 16x16 -> 4x4 -> 1x1, then eased.
fragment float4 pfx_lum_fs(PFXVaryings in [[stage_in]],
                           texture2d<float> src [[texture(0)]],
                           sampler linSmp [[sampler(0)]],
                           constant PFXUniforms &u [[buffer(0)]])
{
    // Sixteen taps spread over this output texel's share of the picture.
    float sum = 0.0;
    for (int j = 0; j < 4; ++j)
        for (int i = 0; i < 4; ++i)
        {
            const float2 o = (float2(float(i), float(j)) - 1.5) * 0.25 * u.texel;
            const float3 c = srgbToLinear(src.sample(linSmp, in.uv + o).rgb);
            sum += log2(clamp(luma(c), 1.0e-3, 1.0));
        }
    return float4(sum / 16.0, 0.0, 0.0, 1.0);
}

fragment float4 pfx_lum_down_fs(PFXVaryings in [[stage_in]],
                                texture2d<float> src [[texture(0)]],
                                sampler linSmp [[sampler(0)]],
                                constant PFXUniforms &u [[buffer(0)]])
{
    // Average of the 4x4 source texels under this one (four bilinear taps between texel pairs).
    const float2 t = u.texel; // source texel size
    float sum = 0.0;
    for (int j = 0; j < 2; ++j)
        for (int i = 0; i < 2; ++i)
            sum += src.sample(linSmp, in.uv + (float2(float(i), float(j)) * 2.0 - 1.0) * t).r;
    return float4(sum * 0.25, 0.0, 0.0, 1.0);
}

fragment float4 pfx_adapt_fs(PFXVaryings in [[stage_in]],
                             texture2d<float> avgTex [[texture(0)]],
                             texture2d<float> prevTex [[texture(1)]],
                             sampler linSmp [[sampler(0)]],
                             constant PFXUniforms &u [[buffer(0)]])
{
    // Target: halfway from this scene's average towards a normal daylight scene's, so night
    // still looks like night and a bright desert still looks bright, just easier to read.
    const float avg = avgTex.read(uint2(0, 0)).r;
    const float key = -2.6; // log2 of a typical daylight map's average luminance
    const float target = clamp(-0.5 * (avg - key), -0.75, u.grade2.w) * u.grade2.z;
    const float prev = prevTex.read(uint2(0, 0)).r;
    if (u.grade2.y >= 0.999 || isnan(prev) || isinf(prev))
    {
        return float4(target, 0.0, 0.0, 1.0); // first frame: no history to ease from
    }
    return float4(mix(prev, target, u.grade2.y), 0.0, 0.0, 1.0);
}

// Final: FXAA (luma edge AA) and/or contrast-adaptive sharpening
// ---------------------------------------------------------------------------
static float3 fxaa(texture2d<float> tex, sampler s, float2 uv, float2 t)
{
    const float3 rgbM  = tex.sample(s, uv).rgb;
    const float lumaM  = luma(rgbM);
    const float lumaNW = luma(tex.sample(s, uv + float2(-t.x, -t.y)).rgb);
    const float lumaNE = luma(tex.sample(s, uv + float2( t.x, -t.y)).rgb);
    const float lumaSW = luma(tex.sample(s, uv + float2(-t.x,  t.y)).rgb);
    const float lumaSE = luma(tex.sample(s, uv + float2( t.x,  t.y)).rgb);
    const float lumaMin = min(lumaM, min(min(lumaNW, lumaNE), min(lumaSW, lumaSE)));
    const float lumaMax = max(lumaM, max(max(lumaNW, lumaNE), max(lumaSW, lumaSE)));
    if (lumaMax - lumaMin < max(0.0312, lumaMax * 0.125)) return rgbM;

    float2 dir = float2(-((lumaNW + lumaNE) - (lumaSW + lumaSE)), ((lumaNW + lumaSW) - (lumaNE + lumaSE)));
    const float dirReduce = max((lumaNW + lumaNE + lumaSW + lumaSE) * 0.03125, 1.0 / 128.0);
    const float rcpDirMin = 1.0 / (min(abs(dir.x), abs(dir.y)) + dirReduce);
    dir = clamp(dir * rcpDirMin, -8.0, 8.0) * t;

    const float3 rgbA = 0.5 * (tex.sample(s, uv + dir * (1.0 / 3.0 - 0.5)).rgb + tex.sample(s, uv + dir * (2.0 / 3.0 - 0.5)).rgb);
    const float3 rgbB = rgbA * 0.5 + 0.25 * (tex.sample(s, uv - dir * 0.5).rgb + tex.sample(s, uv + dir * 0.5).rgb);
    const float lumaB = luma(rgbB);
    return (lumaB < lumaMin || lumaB > lumaMax) ? rgbA : rgbB;
}

// 5-tap Catmull-Rom: a sharp history fetch (bilinear would blur it a little every frame).
static float3 taaSampleHistory(texture2d<float> tex, sampler linSmp, float2 uv, float2 texel)
{
    const float2 size = 1.0 / texel;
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
    const float wsum = w12.x * w0.y + w0.x * w12.y + w12.x * w12.y + w3.x * w12.y + w12.x * w3.y;
    return max(r / wsum, 0.0);
}

fragment float4 pfx_final_fs(PFXVaryings in [[stage_in]],
                             texture2d<float> src [[texture(0)]],
                             sampler linSmp [[sampler(0)]],
                             constant PFXUniforms &u [[buffer(0)]])
{
    const float2 t = u.texel;
    float2 uv = in.uv;
    const bool inView = all(uv >= u.view.xy) && all(uv <= u.view.zw);
    if (any(u.shift.xy != 0.0) && inView)
    {
        // What the move uncovers at the edge is filled with its mirror image.
        uv = u.view.xy + abs(uv - u.shift.xy - u.view.xy);
        uv = u.view.zw - abs(u.view.zw - uv);
    }
    float waveLight = 0.0;
    const float2 bent = (inView && u.waveUp.w > 0.5) ? waveBend(uv, u, waveLight) : float2(0.0);
    uv = inView ? clamp(uv + bent, u.view.xy, u.view.zw) : uv;
    // (between two pixels the plain way of reading softens)
    float3 c = ((u.flags & PFX_FLAG_FXAA) != 0u) ? fxaa(src, linSmp, uv, t)
             : any(abs(bent) > t * 0.02) ? taaSampleHistory(src, linSmp, uv, t) : src.sample(linSmp, uv).rgb;

    if ((u.flags & PFX_FLAG_SHARPEN) != 0u)
    {
        // AMD FidelityFX CAS-style: adapt sharpening to local contrast.
        const float3 a = src.sample(linSmp, uv + float2(0, -t.y)).rgb;
        const float3 b = src.sample(linSmp, uv + float2(-t.x, 0)).rgb;
        const float3 d = src.sample(linSmp, uv + float2( t.x, 0)).rgb;
        const float3 e = src.sample(linSmp, uv + float2(0,  t.y)).rgb;
        const float3 mn = min(c, min(min(a, b), min(d, e)));
        const float3 mx = max(c, max(max(a, b), max(d, e)));
        const float3 amp = sqrt(clamp(min(mn, 1.0 - mx) / max(mx, 1e-4), 0.0, 1.0));
        const float3 w = -amp * mix(0.125, 0.2, clamp(u.sharpen, 0.0, 1.0));
        const float3 soft = (a + b + d + e) * 0.25;
        const float3 raw = c;
        c = clamp((c + (a + b + d + e) * w) / (1.0 + 4.0 * w), float3(0.0), linearToSrgb(float3(pfxPeak(u))));
        // More while the camera moves (shift.z), to make up for what the smoothing then loses;
        // held near what is around the pixel, so that no bright or dark rims appear.
        const float3 room = (mx - mn) * 0.5;
        c = clamp(c + (raw - soft) * u.shift.z, max(mn - room, 0.0), min(mx + room, linearToSrgb(float3(pfxPeak(u)))));
    }
    if (inView && u.shift.w > 0.0)
    {
        // GeneralsX @bugfix Jarrod Strachan 25/12/2026 Lightning lights the whole scene for an instant, cold and white. Lit
        // before the smoothing over several frames, each flash cost it all fine detail for as long as it lasted.
        const float peak = pfxPeak(u), more = 1.1 * u.shift.w;
        float3 lit = srgbToLinear(c);
        lit = lit * (1.0 + more) / (1.0 + lit * (more / peak));
        lit += float3(0.7, 0.78, 1.0) * (u.shift.w * 0.05) * saturate(1.0 - lit / peak);
        c = linearToSrgb(lit);
    }
    if (waveLight > 0.0)
    {
        c = min(linearToSrgb(srgbToLinear(c) * (1.0 + waveLight)), linearToSrgb(float3(pfxPeak(u))));
    }
    return float4(c, 1.0);
}

// ---------------------------------------------------------------------------
// Temporal anti-aliasing: reproject the history with the camera motion, clamp it to
// this frame's neighbourhood (YCoCg variance clipping) and blend.
// ---------------------------------------------------------------------------
static float3 taaToYCoCg(float3 c)
{
    return float3(0.25 * c.r + 0.5 * c.g + 0.25 * c.b, 0.5 * c.r - 0.5 * c.b, -0.25 * c.r + 0.5 * c.g - 0.25 * c.b);
}
static float3 taaFromYCoCg(float3 c)
{
    return float3(c.x + c.y - c.z, c.x + c.z, c.x - c.y - c.z);
}

fragment float4 pfx_taa_fs(PFXVaryings in [[stage_in]],
                           texture2d<float> cur [[texture(0)]],
                           texture2d<float> hist [[texture(1)]],
                           depth2d<float> depthTex [[texture(2)]],
                           texture2d<float> motionTex [[texture(3)]],
                           sampler linSmp [[sampler(0)]],
                           constant PFXUniforms &u [[buffer(0)]])
{
    const int2 px = int2(in.position.xy);
    const int2 maxPx = int2(cur.get_width(), cur.get_height()) - 1;
    float3 m1 = float3(0.0), m2 = float3(0.0), c0 = float3(0.0);
    float closest = 1.0;
    int2 closestPx = px;
    for (int y = -1; y <= 1; ++y)
    {
        for (int x = -1; x <= 1; ++x)
        {
            const int2 q = clamp(px + int2(x, y), int2(0), maxPx);
            const float3 c = taaToYCoCg(cur.read(uint2(q)).rgb);
            if (x == 0 && y == 0) c0 = c;
            m1 += c;
            m2 += c * c;
            const float d = depthTex.read(uint2(q));
            if (d < closest)
            {
                closest = d;
                closestPx = q;
            }
        }
    }
    if (u.taa.y < 0.5)
    {
        return float4(taaFromYCoCg(c0), 1.0);
    }
    // Where was this surface last frame? (The camera's movement and the unit's own.)
    const float2 velocity = motionTex.read(uint2(closestPx)).xy * u.texel;
    const float2 huv = in.uv + velocity;
    if (any(huv < 0.0) || any(huv > 1.0))
    {
        return float4(taaFromYCoCg(c0), 1.0);
    }
    const float3 mean = m1 / 9.0;
    const float3 sigma = sqrt(max(m2 / 9.0 - mean * mean, 0.0));
    const float3 lo = mean - sigma * 1.25, hi = mean + sigma * 1.25;
    float3 h = taaToYCoCg(taaSampleHistory(hist, linSmp, huv, u.texel));
    // Clip towards the mean (not a per-channel clamp): keeps hues from drifting.
    const float3 centre = (hi + lo) * 0.5, ext = max((hi - lo) * 0.5, 1e-4);
    const float3 rel = (h - centre) / ext;
    const float mx = max(abs(rel.x), max(abs(rel.y), abs(rel.z)));
    if (mx > 1.0) h = centre + (h - centre) / mx;
    // Fast motion: trust the new frame more (less smearing).
    const float speed = length(velocity / u.texel);
    const float wNew = mix(u.taa.x, 0.4, saturate(speed / 24.0));
    return float4(max(taaFromYCoCg(mix(h, c0, wNew)), 0.0), 1.0);
}

// Surface detail without new art: the opaque scene's own texture brightness is read as a
// height map on the surface rebuilt from depth (surface-gradient bump mapping), giving
// sun-facing relief and small highlights on bright, unsaturated materials.
// Output: rgb = highlight to add, a = shading ratio (1 = unchanged).
fragment float4 pfx_detail_fs(PFXVaryings in [[stage_in]],
                              texture2d<float> opaque [[texture(0)]],
                              texture2d<float> finalScene [[texture(1)]],
                              depth2d<float> depthTex [[texture(2)]],
                              sampler pointSmp [[sampler(0)]],
                              constant PFXUniforms &u [[buffer(0)]])
{
    const float2 uv = in.uv;
    const float d0 = depthTex.sample(pointSmp, uv * u.depthScale);
    if (d0 >= 0.999999)
    {
        return float4(0.0, 0.0, 0.0, 1.0);
    }
    const float2 o = u.texel * u.detailParams.z;
    const float2 ox = float2(o.x, 0.0), oy = float2(0.0, o.y);
    const float w0 = linearDepth(d0, u);
    const float wr = linearDepth(depthTex.sample(pointSmp, (uv + ox) * u.depthScale), u);
    const float wl = linearDepth(depthTex.sample(pointSmp, (uv - ox) * u.depthScale), u);
    const float wd = linearDepth(depthTex.sample(pointSmp, (uv + oy) * u.depthScale), u);
    const float wu = linearDepth(depthTex.sample(pointSmp, (uv - oy) * u.depthScale), u);
    const float tol = w0 * 0.012 + 0.05;
    const bool sx = abs(wr - w0) < tol && abs(wl - w0) < tol;   // same surface across x
    const bool sy = abs(wd - w0) < tol && abs(wu - w0) < tol;
    const float3 P0 = viewPosition(uv, w0, u);
    const float3 dpdx = (abs(wr - w0) <= abs(wl - w0)) ? viewPosition(uv + ox, wr, u) - P0 : P0 - viewPosition(uv - ox, wl, u);
    const float3 dpdy = (abs(wd - w0) <= abs(wu - w0)) ? viewPosition(uv + oy, wd, u) - P0 : P0 - viewPosition(uv - oy, wu, u);
    float3 N = cross(dpdx, dpdy);
    const float nl = length(N);
    if (nl < 1e-8)
    {
        return float4(0.0, 0.0, 0.0, 1.0);
    }
    N /= nl;
    if (dot(N, -P0) < 0.0)
    {
        N = -N;
    }
    const float3 c0 = opaque.sample(pointSmp, uv).rgb;
    const float hx = sx ? (luma(opaque.sample(pointSmp, uv + ox).rgb) - luma(opaque.sample(pointSmp, uv - ox).rgb)) * 0.5 : 0.0;
    const float hy = sy ? (luma(opaque.sample(pointSmp, uv + oy).rgb) - luma(opaque.sample(pointSmp, uv - oy).rgb)) * 0.5 : 0.0;
    const float k = u.detailParams.x;
    const float hs = 8.0 * k * length(dpdx);                    // height per unit of brightness
    const float3 r1 = cross(dpdy, N), r2 = cross(N, dpdx);
    const float det = dot(dpdx, r1);
    const float3 grad = sign(det) * (hx * hs * r1 + hy * hs * r2);
    const float3 Nb = normalize(abs(det) * N - grad);

    const float3 L = u.detailSun.xyz;
    const float amb = u.detailSun.w;
    const float flat = amb + (1.0 - amb) * saturate(dot(N, L));
    const float bump = amb + (1.0 - amb) * saturate(dot(Nb, L));
    const float relief = clamp(bump / max(flat, 0.05), 0.72, 1.32);

    // Highlights on bright, grey materials (metal, concrete, stone) facing the sun.
    const float lc = luma(c0);
    const float mx = max(c0.r, max(c0.g, c0.b)), mn = min(c0.r, min(c0.g, c0.b));
    const float sat = (mx > 1e-3) ? (mx - mn) / mx : 0.0;
    const float mask = smoothstep(0.42, 0.85, lc) * (1.0 - sat) * (1.0 - sat);
    const float3 H = normalize(L + normalize(-P0));
    const float spec = (dot(N, L) > 0.0) ? pow(saturate(dot(Nb, H)), 56.0) * mask * u.detailParams.y * 0.3 * k : 0.0;

    // Particles and effects drawn after the opaque scene keep their own look.
    const float diff = length(finalScene.sample(pointSmp, uv).rgb - c0);
    const float keep = 1.0 - smoothstep(0.03, 0.15, diff);
    return float4(float3(1.0, 0.97, 0.92) * spec * keep, mix(1.0, relief, keep));
}

// Camera motion per pixel for the temporal upscaler: where this pixel was last frame,
// in pixels relative to where it is now (MetalFX convention).
fragment float2 pfx_motion_fs(PFXVaryings in [[stage_in]],
                              depth2d<float> depthTex [[texture(0)]],
                              sampler linSmp [[sampler(0)]],
                              constant PFXUniforms &u [[buffer(0)]])
{
    const float d = depthTex.read(uint2(in.position.xy));
    const float4 pc = u.reproj * float4(in.uv.x * 2.0 - 1.0, 1.0 - in.uv.y * 2.0, d, 1.0);
    if (u.taa.y < 0.5 || pc.w <= 0.0)
    {
        return float2(0.0);
    }
    const float2 prevNdc = pc.xy / pc.w;
    const float2 prevUv = float2(prevNdc.x * 0.5 + 0.5, 0.5 - prevNdc.y * 0.5);
    return (prevUv - in.uv) / u.texel;
}

// Camera motion blur: the scene smeared along each pixel's screen motion since last frame
// (from the depth and both frames' cameras), as a camera shutter would.
fragment float4 pfx_camblur_fs(PFXVaryings in [[stage_in]],
                               texture2d<float> src [[texture(0)]],
                               depth2d<float> depthTex [[texture(1)]],
                               sampler linSmp [[sampler(0)]],
                               constant PFXUniforms &u [[buffer(0)]])
{
    const float4 c0 = src.sample(linSmp, in.uv);
    if (u.taa.y < 0.5)
    {
        return c0;
    }
    const float d = depthTex.sample(linSmp, in.uv * u.depthScale);
    const float4 pc = u.reproj * float4(in.uv.x * 2.0 - 1.0, 1.0 - in.uv.y * 2.0, d, 1.0);
    if (pc.w <= 0.0)
    {
        return c0;
    }
    const float2 prevUv = float2(pc.x / pc.w * 0.5 + 0.5, 0.5 - pc.y / pc.w * 0.5);
    float2 vel = (in.uv - prevUv) * (0.5 * u.blur.y);
    const float maxLen = u.blur.z / 1080.0;
    const float len = length(vel * float2(u.texel.y / u.texel.x, 1.0));
    if (len < 0.6 / 1080.0)
    {
        return c0;
    }
    if (len > maxLen)
    {
        vel *= maxLen / len;
    }
    float3 sum = float3(0.0);
    const float jitter = ign(in.position.xy) - 0.5;
    for (int i = 0; i < 8; ++i)
    {
        sum += src.sample(linSmp, in.uv + vel * ((float(i) + 0.5 + jitter) / 8.0 - 0.5)).rgb;
    }
    return float4(sum / 8.0, c0.a);
}

// Depth of field (12-tap Vogel disk) with a miniature (tilt-shift) feel: sharp where the camera looks, softening
// towards the foreground and the distance, and towards the top and bottom of the screen.
static float dofCoc(float dist, float focus, float v, float strength)
{
    const float depthTerm = saturate(abs(dist - focus) / max(focus, 1.0) * 2.2);
    const float band = smoothstep(0.16, 0.5, abs(v - 0.5));
    return saturate(max(depthTerm * 0.85, band * 0.75) * strength);
}

fragment float4 pfx_dof_fs(PFXVaryings in [[stage_in]],
                           texture2d<float> src [[texture(0)]],
                           depth2d<float> depthTex [[texture(1)]],
                           sampler linSmp [[sampler(0)]],
                           constant PFXUniforms &u [[buffer(0)]])
{
    const float4 c0 = src.sample(linSmp, in.uv);
    float focus = 0.0;
    const float2 taps[5] = { float2(0.5, 0.5), float2(0.42, 0.46), float2(0.58, 0.46), float2(0.45, 0.56), float2(0.55, 0.56) };
    for (int i = 0; i < 5; ++i)
    {
        focus += linearDepth(depthTex.sample(linSmp, taps[i] * u.depthScale), u);
    }
    focus /= 5.0;
    const float dist = linearDepth(depthTex.sample(linSmp, in.uv * u.depthScale), u);
    const float coc = dofCoc(dist, focus, in.uv.y, u.blur.x);
    const float radius = coc * u.blur.z / 1080.0;   // fraction of the screen height
    if (radius * 1080.0 < 0.5)
    {
        return c0;
    }
    const float2 scale = float2(u.texel.x / u.texel.y, 1.0);
    float3 sum = c0.rgb;
    float wsum = 1.0;
    const float rot = ign(in.position.xy) * 6.2831853;
    for (int i = 0; i < 12; ++i)
    {
        const float fi = (float(i) + 0.5) / 12.0;
        const float ang = float(i) * 2.39996323 + rot;
        const float2 o = float2(cos(ang), sin(ang)) * sqrt(fi) * radius * scale;
        const float2 suv = in.uv + o;
        const float sd = linearDepth(depthTex.sample(linSmp, suv * u.depthScale), u);
        const float scoc = dofCoc(sd, focus, suv.y, u.blur.x);
        // A sharp sample nearer than this pixel must not smear over it.
        const float w = (sd < dist) ? saturate(scoc / max(coc, 1e-3)) : 1.0;
        sum += src.sample(linSmp, suv).rgb * w;
        wsum += w;
    }
    return float4(sum / wsum, c0.a);
}

// Depth-aware blur for RGB results with distance in alpha (bounce light).
fragment float4 pfx_gi_blur_fs(PFXVaryings in [[stage_in]],
                               texture2d<float> src [[texture(0)]],
                               sampler linSmp [[sampler(0)]],
                               constant PFXUniforms &u [[buffer(0)]])
{
    const float4 c = src.sample(linSmp, in.uv);
    if (c.a < 0.0)
    {
        return c; // sky
    }
    float3 sum = c.rgb * 0.2270;
    float wsum = 0.2270;
    const float weights[4] = { 0.1945, 0.1216, 0.0540, 0.0162 };
    for (int i = 1; i <= 4; ++i)
    {
        for (int sgn = -1; sgn <= 1; sgn += 2)
        {
            const float4 o = src.sample(linSmp, in.uv + u.dir * u.texel * float(i * sgn));
            const float dw = (o.a < 0.0) ? 0.0 : exp(-abs(o.a - c.a) / max(c.a * 0.02, 1e-3));
            const float wgt = weights[i - 1] * dw;
            sum += o.rgb * wgt;
            wsum += wgt;
        }
    }
    return float4(sum / wsum, c.a);
}

// Heat-distortion mask: additive particles drawn again, brightness -> distortion strength.
struct HeatDrawUniforms
{
    float4x4 worldViewProj;
    float4 params;
};

struct HeatIn
{
    float4 position [[attribute(0)]];
    float4 diffuse  [[attribute(2)]];
    float4 uv0      [[attribute(4)]];
};

struct HeatOut
{
    float4 position [[position]];
    float4 color;
    float2 uv;
};

vertex HeatOut heat_vs(HeatIn in [[stage_in]], constant HeatDrawUniforms &u [[buffer(2)]])
{
    HeatOut o;
    o.position = u.worldViewProj * float4(in.position.xyz, 1.0);
    o.color = in.diffuse.bgra;
    o.uv = in.uv0.xy;
    return o;
}

// Smoke sprite coverage for volumetric smoke (premultiplied over: rgb = a = sprite opacity).
fragment float4 cover_fs(HeatOut in [[stage_in]],
                         texture2d<float> tex [[texture(0)]],
                         depth2d<float> sceneDepth [[texture(1)]],
                         sampler smp [[sampler(0)]],
                         constant HeatDrawUniforms &u [[buffer(2)]])
{
    // Half resolution: the scene pixel under this one. Sprites behind solid things hide nothing.
    const uint2 pix = min(uint2(in.position.xy * 2.0), uint2(sceneDepth.get_width() - 1u, sceneDepth.get_height() - 1u));
    if (in.position.z > sceneDepth.read(pix) + 1e-5)
    {
        discard_fragment();
    }
    const float a = saturate(tex.sample(smp, in.uv).a * in.color.a);
    return float4(a);
}

fragment float4 heat_fs(HeatOut in [[stage_in]],
                        texture2d<float> tex [[texture(0)]],
                        depth2d<float> sceneDepth [[texture(1)]],
                        sampler smp [[sampler(0)]],
                        constant HeatDrawUniforms &u [[buffer(2)]])
{
    // What is in front of the sprite hides its glow as it hides the sprite: the share of the
    // four scene pixels under this one where it shows, with the soft fade near surfaces that
    // the sprite itself has.
    const uint2 last = uint2(sceneDepth.get_width() - 1u, sceneDepth.get_height() - 1u);
    const uint2 base = uint2(in.position.xy) * 2u;
    float seen = 0.0;
    for (uint i = 0u; i < 4u; ++i)
    {
        const float d = sceneDepth.read(min(base + uint2(i & 1u, i >> 1u), last));
        if (in.position.z > d + 1e-5)
        {
            continue;
        }
        float f = 1.0;
        if (u.params.y > 0.0 && d < 0.999999)
        {
            f = saturate((u.params.w / (d - u.params.z) - u.params.w / (in.position.z - u.params.z)) * u.params.y);
            f = f * f * (3.0 - 2.0 * f);
        }
        seen += 0.25 * f;
    }
    if (seen <= 0.0)
    {
        discard_fragment();
    }
    const float4 c = tex.sample(smp, in.uv) * in.color;
    const float3 rgb = c.rgb * ((u.params.x > 1.5) ? (1.0 - saturate(c.a * 4.0)) : ((u.params.x > 0.5) ? 1.0 : c.a));
    const float m = dot(rgb, float3(0.3333));
    // Emission (linear): fire colours burn hottest; pale and blue effects get a little.
    const float3 lin = rgb * rgb * (0.6 + 0.4 * rgb);
    const float warm = saturate((rgb.r - rgb.b) * 2.0);
    return float4(lin * (0.6 + 2.4 * warm), m * 0.6) * seen;
}

// ---------------------------------------------------------------------------
// Sun shadows
// ---------------------------------------------------------------------------
struct ShadowDrawUniforms
{
    float4x4 worldLightViewProj;
    float4 alpha;
};

struct ShadowIn
{
    float4 position [[attribute(0)]];
    float4 uv0      [[attribute(4)]];
};

struct ShadowOut
{
    float4 position [[position]];
    float2 uv;
};

vertex ShadowOut shadow_vs(ShadowIn in [[stage_in]], constant ShadowDrawUniforms &u [[buffer(2)]])
{
    ShadowOut o;
    o.position = u.worldLightViewProj * float4(in.position.xyz, 1.0);
    o.uv = in.uv0.xy;
    return o;
}

// Alpha-tested casters (trees, fences, foliage cards).
fragment void shadow_alpha_fs(ShadowOut in [[stage_in]],
                              texture2d<float> tex [[texture(0)]],
                              sampler smp [[sampler(0)]],
                              constant ShadowDrawUniforms &u [[buffer(2)]])
{
    if (tex.sample(smp, in.uv).a < u.alpha.x)
    {
        discard_fragment();
    }
}

// Screen movement of moving units since last frame, drawn over the camera's own movement
// (pfx_motion_fs). Same units and sign: pixels, from here to where it was.
struct MotionDrawUniforms
{
    float4x4 worldViewProjDrawn;
    float4x4 worldViewProj;
    float4x4 prevWorldViewProj;
    float4 params;
    uint4 skin;
};

struct MotionOut
{
    float4 position [[position]];
    float4 cur;
    float4 prev;
    float2 uv;
};

vertex MotionOut motion_vs(ShadowIn in [[stage_in]], constant MotionDrawUniforms &u [[buffer(2)]])
{
    const float4 p = float4(in.position.xyz, 1.0);
    MotionOut o;
    o.position = u.worldViewProjDrawn * p;
    o.cur = u.worldViewProj * p;
    o.prev = u.prevWorldViewProj * p;
    o.uv = in.uv0.xy;
    return o;
}

// Soldiers: their shape is worked out anew every frame, so last frame's corners come along.
vertex MotionOut motion_skin_vs(ShadowIn in [[stage_in]], uint vid [[vertex_id]],
                                constant MotionDrawUniforms &u [[buffer(2)]],
                                const device packed_float3 *before [[buffer(3)]])
{
    const float4 p = float4(in.position.xyz, 1.0);
    MotionOut o;
    o.position = u.worldViewProjDrawn * p;
    o.cur = u.worldViewProj * p;
    o.prev = u.prevWorldViewProj * float4(float3(before[vid - u.skin.x]), 1.0);
    o.uv = in.uv0.xy;
    return o;
}

static float2 motionPixels(MotionOut in, depth2d<float> sceneDepth, constant MotionDrawUniforms &u, float slope)
{
    // Only where this is the surface on screen.
    if (in.position.z > sceneDepth.read(uint2(in.position.xy)) + u.params.y + slope || in.prev.w <= 0.0 || in.cur.w <= 0.0)
    {
        discard_fragment();
    }
    return (in.prev.xy / in.prev.w - in.cur.xy / in.cur.w) * float2(0.5, -0.5) * u.params.zw;
}

fragment float2 motion_fs(MotionOut in [[stage_in]],
                          depth2d<float> sceneDepth [[texture(1)]],
                          constant MotionDrawUniforms &u [[buffer(2)]])
{
    return motionPixels(in, sceneDepth, u, fwidth(in.position.z));
}

fragment float2 motion_alpha_fs(MotionOut in [[stage_in]],
                                texture2d<float> tex [[texture(0)]],
                                depth2d<float> sceneDepth [[texture(1)]],
                                sampler smp [[sampler(0)]],
                                constant MotionDrawUniforms &u [[buffer(2)]])
{
    const float slope = fwidth(in.position.z);
    if (tex.sample(smp, in.uv).a < u.params.x)
    {
        discard_fragment();
    }
    return motionPixels(in, sceneDepth, u, slope);
}

struct PFXShadowUniforms
{
    float4x4 invViewProj;
    float4x4 lightViewProj;
    float4 toSun;
    float4 camPos;
    float4 params;
    float4 light;
    float2 depthScale;
    float2 pad;
};

fragment float4 pfx_shadow_fs(PFXVaryings in [[stage_in]],
                              depth2d<float> sceneDepth [[texture(0)]],
                              depth2d<float> shadowMap [[texture(1)]],
                              sampler pointSmp [[sampler(0)]],
                              constant PFXShadowUniforms &s [[buffer(1)]])
{
    const float d = sceneDepth.sample(pointSmp, in.uv * s.depthScale);
    if (d >= 0.999999)
    {
        return float4(1.0);
    }
    const float2 ndc = float2(in.uv.x * 2.0 - 1.0, 1.0 - in.uv.y * 2.0);
    float4 wp4 = s.invViewProj * float4(ndc, d, 1.0);
    const float3 wp = wp4.xyz / wp4.w;

    float3 n = cross(dfdy(wp), dfdx(wp));
    const float nl = length(n);
    n = (nl > 1e-8) ? n / nl : float3(0.0, 0.0, 1.0);
    if (dot(n, s.camPos.xyz - wp) < 0.0)
    {
        n = -n;
    }
    const float ndl = dot(n, s.toSun.xyz);
    if (ndl <= 0.0)
    {
        return float4(1.0); // facing away from the sun: already unlit by the scene lighting
    }

    const float3 p = wp + n * s.params.y;
    const float4 lc = s.lightViewProj * float4(p, 1.0);
    const float2 luv = float2(lc.x * 0.5 + 0.5, 0.5 - lc.y * 0.5);
    const float2 edge = min(luv, 1.0 - luv);
    if (edge.x <= 0.0 || edge.y <= 0.0 || lc.z >= 1.0)
    {
        return float4(1.0);
    }
    const float ref = lc.z - s.params.z;

    constexpr sampler cmp(coord::normalized, filter::linear, address::clamp_to_edge, compare_func::less_equal);
    const int taps = int(s.light.w);
    const float radius = s.params.w * s.params.x;
    float vis = 0.0;
    // Vogel disk: even coverage for any tap count, no per-pixel noise.
    for (int i = 0; i < taps; ++i)
    {
        const float r = sqrt((float(i) + 0.5) / float(taps));
        const float a = float(i) * 2.39996323;
        vis += shadowMap.sample_compare(cmp, luv + float2(cos(a), sin(a)) * r * radius, ref);
    }
    vis /= float(max(taps, 1));
    vis = mix(1.0, vis, smoothstep(0.0, 0.04, min(edge.x, edge.y)));

    // Lit = albedo * (ambient + diffuse * N.L); in shadow only the ambient remains.
    const float diff = s.light.x * ndl;
    const float amb = max(s.light.y, 0.02);
    const float shadowed = amb / (amb + diff);
    float f = mix(1.0, shadowed, (1.0 - vis) * s.light.z);
    // A strength above 1 deepens shadows past the ambient light, but never to black (at night,
    // with little ambient, that blacked out everything in shade).
    f = max(f, max(shadowed * 0.6, 0.35));
    return float4(pow(f, 2.2), vis, 0.0, 1.0); // the composite works in linear light; g = how much of the sun is seen
}

// ---------------------------------------------------------------------------
// Natural light: what a surface gets from the sun, the sky and the ground around it, over
// what the map's lights gave it when the scene was drawn. The composite multiplies the scene
// by it, which takes the old light out and puts the new in; it may pass white.
// ---------------------------------------------------------------------------
struct PFXRelightUniforms
{
    float4x4 invViewProj;
    float4 camPos;
    float4 sunToward;
    float4 sunColor;
    float4 up, down, toward, away, side;
    float4 mapAmbient;
    float4 mapToward[3];
    float4 mapDiffuse[3];
    float2 depthScale;
    float2 texel;
    float4 have;
};

static float relightDepth(float2 uv, depth2d<float> depthTex, sampler smp, constant PFXRelightUniforms &r)
{
    return depthTex.sample(smp, uv * r.depthScale);
}

static float3 relightPos(float2 uv, float d, constant PFXRelightUniforms &r)
{
    const float4 p = r.invViewProj * float4(uv.x * 2.0 - 1.0, 1.0 - uv.y * 2.0, d, 1.0);
    return p.xyz / p.w;
}

// First step: the way each surface faces (xyz; w = 0 where there is only sky).
fragment float4 pfx_relight_normal_fs(PFXVaryings in [[stage_in]],
                                      depth2d<float> sceneDepth [[texture(0)]],
                                      sampler pointSmp [[sampler(0)]],
                                      constant PFXRelightUniforms &r [[buffer(1)]])
{
    const float d = relightDepth(in.uv, sceneDepth, pointSmp, r);
    if (d >= 0.999999)
    {
        return float4(0.0);
    }
    const float3 wp = relightPos(in.uv, d, r);
    // The way the surface faces, from its neighbours. Along an edge the neighbour on the same face
    // must be used, or the pixel gets the other face's light and shows as a bright line: depth
    // runs straight across a flat face, so it is the side where two steps lie on one line with here.
    const float2 px = float2(r.texel.x, 0.0), py = float2(0.0, r.texel.y);
    const float4 across = float4(relightDepth(in.uv - px, sceneDepth, pointSmp, r), relightDepth(in.uv + px, sceneDepth, pointSmp, r),
                                 relightDepth(in.uv - 2.0 * px, sceneDepth, pointSmp, r), relightDepth(in.uv + 2.0 * px, sceneDepth, pointSmp, r));
    const float4 down = float4(relightDepth(in.uv - py, sceneDepth, pointSmp, r), relightDepth(in.uv + py, sceneDepth, pointSmp, r),
                               relightDepth(in.uv - 2.0 * py, sceneDepth, pointSmp, r), relightDepth(in.uv + 2.0 * py, sceneDepth, pointSmp, r));
    const float2 bendX = abs(2.0 * across.xy - across.zw - d), bendY = abs(2.0 * down.xy - down.zw - d);
    // (two pixels along where the face is that wide: steadier than one)
    const bool left = bendX.x < bendX.y, above = bendY.x < bendY.y;
    const float3 dx = left ? wp - relightPos(in.uv - 2.0 * px, across.z, r) : relightPos(in.uv + 2.0 * px, across.w, r) - wp;
    const float3 dy = above ? wp - relightPos(in.uv - 2.0 * py, down.z, r) : relightPos(in.uv + 2.0 * py, down.w, r) - wp;
    float3 n = cross(dy, dx);
    const float len = length(n);
    n = (len > 1e-8) ? n / len : float3(0.0, 0.0, 1.0);
    n = (dot(n, r.camPos.xyz - wp) < 0.0) ? -n : n;
    return float4(n, 1.0);
}

// Twelve points spread evenly over a disc.
constant float2 kRelightDisc[12] = {
    float2(0.2415, 0.0000), float2(-0.2775, 0.2542), float2(0.0415, -0.4725), float2(0.3379, 0.4407),
    float2(-0.6163, -0.1090), float2(0.5815, -0.3699), float2(-0.1940, 0.7216), float2(-0.3692, -0.7109),
    float2(0.7998, 0.2921), float2(-0.8311, 0.3430), float2(0.4002, -0.8553), float2(0.2955, 0.9422)
};

// Second step: the light.
fragment float4 pfx_relight_fs(PFXVaryings in [[stage_in]],
                               texture2d<float> normals [[texture(0)]],
                               texture2d<float> shadowTex [[texture(1)]],
                               texture2d<float> aoTex [[texture(2)]],
                               texture2d<float> waterMask [[texture(3)]],
                               sampler pointSmp [[sampler(0)]],
                               sampler linSmp [[sampler(1)]],
                               constant PFXRelightUniforms &r [[buffer(1)]])
{
    const float4 here = normals.sample(pointSmp, in.uv);
    if (here.w < 0.5)
    {
        return float4(1.0);
    }
    // Barrels, domes and hills are made of flat pieces: a surface that turns only a little from
    // one to the next is taken as round. Real corners turn more and stay sharp.
    float3 n = here.xyz * 1.5;
    const float2 reach = float2(r.texel.x / r.texel.y, 1.0) * max(r.texel.y * 9.0, 9.0 / 1100.0);
    for (int i = 0; i < 12; ++i)
    {
        const float3 q = normals.sample(pointSmp, in.uv + kRelightDisc[i] * reach).xyz;
        n += q * smoothstep(0.86, 0.95, dot(q, here.xyz));
    }
    n = normalize(n);

    const float water = (r.have.z > 0.5) ? waterMask.sample(linSmp, in.uv * r.depthScale).r : 0.0;
    n = normalize(mix(n, float3(0.0, 0.0, 1.0), water));
    // Water is lit from within too: shadows and corners darken it less.
    const float2 shade = (r.have.x > 0.5) ? shadowTex.sample(linSmp, in.uv).rg : float2(1.0);
    const float ao = (r.have.y > 0.5) ? mix(aoTex.sample(linSmp, in.uv).r, 1.0, 0.85 * water) : 1.0;
    const float hidden = (1.0 - shade.g) * r.sunToward.w * (1.0 - 0.3 * water);

    float3 was = r.mapAmbient.rgb;
    for (int i = 0; i < int(r.mapAmbient.w); ++i)
    {
        was += r.mapDiffuse[i].rgb * max(dot(n, r.mapToward[i].xyz), 0.0);
    }
    was = pow(clamp(was, 0.12, 1.0), 2.2);

    const float2 az = float2(r.toward.w, r.away.w);
    const float h = dot(n.xy, az), s = dot(n.xy, float2(-az.y, az.x));
    float3 now = n.z * n.z * ((n.z >= 0.0) ? r.up.rgb : r.down.rgb) + h * h * ((h >= 0.0) ? r.toward.rgb : r.away.rgb) + s * s * r.side.rgb;
    // Corners lose sky light in full, sunlight only a little. Shadow strength above 1 takes some
    // of the sky's light as well.
    now *= ao * (1.0 - 0.35 * saturate(hidden - 1.0));
    now += r.sunColor.rgb * (max(dot(n, r.sunToward.xyz), 0.0) * saturate(1.0 - hidden) * mix(1.0, ao, 0.4));
    const float3 plain = float3(mix(shade.r, 1.0, 0.3 * water) * ao);
    return float4(mix(plain, clamp(now / was, 0.0, 6.0), r.camPos.w), 1.0);
}
)MSL";

static_assert(sizeof(PFXUniforms) == 544, "PFXUniforms must match the MSL layout");

// Ray-traced sun shadows and ambient occlusion (pfx_rt_fs, buffer 1). Compiled as a
// separate library (kPostFXMSL + kRayTracingMSL) only on GPUs that support ray tracing
// from render passes. Writes two targets: [0] = shadow factor (r) + distance (g),
// [1] = AO (r) + distance (g), both ready for the depth-aware blur.
struct PFXRTUniforms
{
	float invViewProj[16];  // raw D3D row-major (view * proj)^-1
	float toSun[4];         // xyz = unit vector towards the sun, w = tan(sun cone half-angle)
	float camPos[4];        // xyz = camera position, w = AO ray length (world units)
	float light[4];         // diffuse luma, ambient luma, shadow intensity, AO intensity
	float counts[4];        // shadow rays, AO rays, do shadows (0/1), do AO (0/1)
	float depthScale[2];
	float resScale;         // full-resolution pixels per traced pixel (1 or 2)
	float frame;            // noise frame (changes every frame under TAA, else 0)
};
static_assert(sizeof(PFXRTUniforms) == 144, "PFXRTUniforms layout");

// Dynamic-light and water-reflection passes (pfx_lights_fs, pfx_reflect_fs).
// kSceneFXMSL is compiled into both libraries: with FAM_RT 0 after kPostFXMSL, and
// with FAM_RT 1 after kPostFXMSL + kRayTracingMSL (shadows / reflections are then
// traced against the frame's acceleration structure at buffer 2).
struct PFXSceneUniforms
{
	float viewProj[16];     // raw D3D row-major view * proj
	float invViewProj[16];
	float camPos[4];        // xyz, w = time in seconds
	float sun[4];           // xyz = towards the sun, w = sun diffuse luma
	float params[4];        // x = ambient luma, y = light count, z = reflection strength, w = trace rays (0/1)
	float depthScale[2];
	float texel[2];         // 1 / scene size
	float weather[4];       // x = rain, y = cloud cover, z = lightning flash, w = crater count (buffer 3)
	float wind[4];          // xy = wind (world units / s), z = rain slant on screen, w = crater strength
	float windOffset[4];    // xy = distance the wind has carried the air (integrated)
	float sky[4];           // dynamic sky: x = strength (0 = off), y = night, z = overcast, w = cloud cover
	float sky2[4];          // dynamic sky: xy = wind offset, z = lightning flash, w = time (s)
	float field[4];         // the terrain's height field: xy = origin, z = 1 / spacing (0: none), w = the water mask is there (0/1)
};
static_assert(sizeof(PFXSceneUniforms) == 288, "PFXSceneUniforms layout");

// Sparks, embers, glowing debris and fireballs (spark_vs / spark_fs): one instance per particle.
struct PFXSparkUniforms
{
	float viewProj[16];     // raw D3D row-major view * proj (the scene's)
	float camPos[4];
	float camRight[4];      // world-space camera axes for billboards
	float camUp[4];
	float params[4];        // x: spark strength, y: fireball strength, z: sparks on, w: fireballs on
	float wind[4];          // xy: wind (world units / s)
	float depthParams[4];   // _33, _43, _34, _44 of the projection (linear depth for soft edges)
	float depthScale[2];
	float texel[2];         // 1 / target size
	float sun[4];           // xyz towards the sun, w = sun luma (clods of earth are sunlit)
	float sunColor[4];      // rgb sun colour, w = sky (ambient) luma
	float dirt[4];          // x: thrown dirt strength (0 = off), y: spray from blasts in water (world reactions)
};
static_assert(sizeof(PFXSparkUniforms) == 224, "PFXSparkUniforms layout");

struct PFXExplosionGPU
{
	float posReach[4];      // xyz, reach
	float ageSeed[4];       // x: age (s), y: seed, z: ground height, w: clods of earth thrown (0..1)
};
static_assert(sizeof(PFXExplosionGPU) == 32, "PFXExplosionGPU layout");

// Laser and energy beams (beam_vs / beam_fs): two instances each, the beam and its end flare.
struct PFXBeamGPU
{
	float startWidth[4];    // xyz, radius
	float endArc[4];        // xyz, how high the middle rises
	float color[4];         // rgb hue, w = brightness
	float misc[4];          // x: seed, y: time (s)
};
static_assert(sizeof(PFXBeamGPU) == 64, "PFXBeamGPU layout");
static constexpr uint32_t kPFXBeamVertices = 16u * 6u;

// Puffs of flame and smoke behind burning pieces (puff_vs / puff_fs).
struct PFXPuffGPU
{
	float posRadius[4];     // xyz, radius
	float misc[4];          // x: flame, y: smoke, z: seed, w: age (s)
};
static_assert(sizeof(PFXPuffGPU) == 32, "PFXPuffGPU layout");
static constexpr uint32_t kPFXPuffsAtOnce = 128u; // 4 KB, the most that can be handed over without a buffer
static constexpr uint32_t kPFXSparksPerExplosion = 128u; // 96 sparks/embers/fireball + 32 clods

struct PFXLightGPU
{
	float posInner[4];      // xyz position, w inner radius
	float colorOuter[4];    // rgb colour, w outer radius
	float spot[4];          // spotlights: xyz direction, w cosine of the cone's half-angle (0 = point light:
	                        // x = size of the source, y = 1 for a flash)
};
static_assert(sizeof(PFXLightGPU) == 48, "PFXLightGPU layout");

// Light shafts, atmosphere and bounce light (pfx_shafts_fs, pfx_atmos_fs, pfx_gi_fs, pfx_gi_upsample_fs).
struct PFXAtmosUniforms
{
	float viewProj[16];
	float invViewProj[16];
	float lightViewProj[16]; // shadow-map path of the light shafts
	float camPos[4];         // xyz, w = noise frame
	float sun[4];            // xyz = towards the sun, w = sun diffuse luma
	float haze[4];           // rgb = haze colour (linear), w = strength (0 = off)
	float sunColor[4];       // rgb = sun colour (linear), w = light-shaft strength (0 = off)
	float params[4];         // x = rays / steps, y = ray length, z = ambient luma, w = resolution scale
	float extra[4];          // x = shadow texture valid, y = shadow-map bias, z = bounce strength
	float depthScale[2];
	float sceneSize[2];
	float reproj[16];        // bounce light history: this frame's clip -> last frame's clip
	float history[4];        // x = history valid, y = history weight, z = multi-bounce strength, w = sky occlusion
	float sky[4];            // dynamic sky (as PFXSceneUniforms)
	float sky2[4];
};
static_assert(sizeof(PFXAtmosUniforms) == 416, "PFXAtmosUniforms layout");

// Volumetric smoke: explosion clouds and smoke columns, ray-marched at half resolution.
// (PlumeInfo in the shader)
struct PFXPlumeInfo
{
	float c[3], R;
	float H, lean[2], dens;
	float heat, dark, seed, age;
	float local[3], erode;
	float tint[3], earth;
	float lo[3], gas;
	float hi[3], unused; // 1: mushroom cloud, 2: wall of dust (famNuclearInfo)
};
static_assert(sizeof(PFXPlumeInfo) == 112, "PFXPlumeInfo layout");

struct PFXPlumeUniforms
{
	float invViewProj[16];
	float camPos[4];        // xyz, w = time (s)
	float sun[4];           // xyz towards the sun, w = sun luma
	float sunColor[4];      // rgb sun colour, w = sky (ambient) luma
	float skyColor[4];      // rgb sky colour, w = smoke strength
	float wind[4];          // xy = wind (world units / s), z = plume count, w = light count
	float params[4];        // x = march steps, y = resolution scale, z = noise frame, w = fire glow strength
	float depthScale[2];
	float sceneSize[2];     // full-resolution pixels
	float plumes[64 * 12];  // per plume: (xyz, radius), (height, age, life | drift x, seed), (heat, density, darkness, drift y | earth)
	float plumeLight[64 * 4]; // per plume: rgb light from nearby fires and flashes (eased on the CPU), w unused
	float windOffset[4];    // xy = distance the wind has carried the air (integrated)
	float field[4];         // the ground's height field: xy = its origin, z = 1 / spacing, w = 1: there is one
	PFXPlumeInfo info[64];
};
static_assert(sizeof(PFXPlumeUniforms) == 4304 + 64 * 112, "PFXPlumeUniforms layout");

// Ground detail: grass and scrub (grass_vs / grass_fs) and rock detail on cliffs (cliff_fs).
struct PFXGrassUniforms
{
	float viewProj[16];     // the scene's, with its half-pixel offset and jitter (lands on its pixels)
	float invViewProj[16];
	float camPos[4];        // xyz, w = time (s)
	float wind[4];          // xy = wind (world units / s), z = strength, w = pusher count
	float grid[4];          // xy = first cell of the grid of clumps, z = cell size, w = columns
	float field[4];         // xy = height field origin, z = 1 / spacing, w = cliff detail strength
	float fieldSize[4];     // xy = samples, zw = depth uv scale
	float texel[4];         // xy = 1 / scene size, z = scene height in pixels, w = water depth bound (0/1)
	float light[4];         // rgb = colour of the light on open ground (mean 1)
	float pushers[96 * 4];  // xy, radius, strength
};
static_assert(sizeof(PFXGrassUniforms) == 1776, "PFXGrassUniforms layout");

static const char *kSceneFXMSL = R"MSL(
struct PFXSceneUniforms
{
    float4x4 viewProj;
    float4x4 invViewProj;
    float4 camPos;
    float4 sun;
    float4 params;
    float2 depthScale;
    float2 texel;
    float4 weather;
    float4 wind;
    float4 windOffset;
    float4 sky;
    float4 sky2;
    float4 field;
};

struct PFXLightGPU
{
    float4 posInner;
    float4 colorOuter;
    float4 spot;
};

// Light shafts, atmosphere and bounce light (pfx_shafts_fs, pfx_atmos_fs, pfx_gi_fs, buffer 1).
struct PFXAtmosUniforms
{
    float4x4 viewProj;
    float4x4 invViewProj;
    float4x4 lightViewProj; // shadow-map path of the light shafts
    float4 camPos;          // xyz, w = noise frame
    float4 sun;             // xyz = towards the sun, w = sun diffuse luma
    float4 haze;            // rgb = haze colour (linear), w = haze strength (0 = off)
    float4 sunColor;        // rgb = sun colour (linear), w = light-shaft strength (0 = off)
    float4 params;          // x = rays / steps, y = ray length, z = ambient luma, w = resolution scale
    float4 extra;           // x = shadow texture valid, y = shadow-map bias, z = bounce strength, w = AO ray length
    float2 depthScale;
    float2 sceneSize;       // full-resolution pixels
    float4x4 reproj;
    float4 history;
    float4 sky;
    float4 sky2;
};

static float3 sceneWorldPos(float2 uv, float d, constant PFXSceneUniforms &s)
{
    const float2 ndc = float2(uv.x * 2.0 - 1.0, 1.0 - uv.y * 2.0);
    const float4 p = s.invViewProj * float4(ndc, d, 1.0);
    return p.xyz / p.w;
}

static float3 sceneWorldPosAt(float2 uv, depth2d<float> depthTex, sampler smp, constant PFXSceneUniforms &s)
{
    return sceneWorldPos(uv, depthTex.sample(smp, uv * s.depthScale), s);
}

// Face normal from depth, taking each axis from the neighbour on the same surface.
static float3 sceneNormal(float2 uv, float3 wp, depth2d<float> depthTex, sampler smp, constant PFXSceneUniforms &s)
{
    const float2 tx = s.texel;
    const float2 uvL = uv - float2(tx.x, 0.0), uvR = uv + float2(tx.x, 0.0);
    const float2 uvU = uv - float2(0.0, tx.y), uvD = uv + float2(0.0, tx.y);
    const float3 l = wp - sceneWorldPosAt(uvL, depthTex, smp, s), r = sceneWorldPosAt(uvR, depthTex, smp, s) - wp;
    const float3 u = wp - sceneWorldPosAt(uvU, depthTex, smp, s), d = sceneWorldPosAt(uvD, depthTex, smp, s) - wp;
    const float3 dx = (uvL.x <= 0.0) ? r : ((uvR.x >= 1.0) ? l : (dot(l, l) < dot(r, r) ? l : r));
    const float3 dy = (uvU.y <= 0.0) ? d : ((uvD.y >= 1.0) ? u : (dot(u, u) < dot(d, d) ? u : d));
    float3 n = cross(dy, dx);
    const float len = length(n);
    n = (len > 1e-8) ? n / len : float3(0.0, 0.0, 1.0);
    return (dot(n, s.camPos.xyz - wp) < 0.0) ? -n : n;
}

// GeneralsX @performance Jarrod Strachan 24/12/2026 Which lights (or craters) can reach what is seen in each square of the
// screen, one bit for each. Every pixel used to go through all of them, and most are reached by few or none.
constant uint NEAR_TILE = 32u;

static int nextNear(thread uint4 &set)
{
    for (int i = 0; i < 4; ++i)
    {
        if (set[i] != 0u)
        {
            const uint bit = ctz(set[i]);
            set[i] &= set[i] - 1u;
            return i * 32 + int(bit);
        }
    }
    return 0;
}

// posInner.xyz and colorOuter.w: a ball around everything the light or crater touches. params.y: how many there are.
fragment uint4 pfx_near_tile_fs(PFXVaryings in [[stage_in]],
                                constant PFXSceneUniforms &s [[buffer(1)]],
                                constant PFXLightGPU *things [[buffer(3)]])
{
    // (a pixel more on every side, for what rounding does)
    const float2 at = floor(in.position.xy) * float(NEAR_TILE);
    const float2 a = (at - 1.0) * s.texel, b = (at + float(NEAR_TILE) + 1.0) * s.texel;
    const float3 ro = s.camPos.xyz;
    const float3 ray[4] = { sceneWorldPos(a, 0.5, s) - ro, sceneWorldPos(float2(b.x, a.y), 0.5, s) - ro,
                            sceneWorldPos(b, 0.5, s) - ro, sceneWorldPos(float2(a.x, b.y), 0.5, s) - ro };
    const float3 middle = ray[0] + ray[1] + ray[2] + ray[3];
    float3 side[4];
    for (int i = 0; i < 4; ++i)
    {
        side[i] = normalize(cross(ray[i], ray[(i + 1) & 3]));
        side[i] = (dot(side[i], middle) < 0.0) ? -side[i] : side[i];
    }
    uint4 set = uint4(0u);
    const int count = min(int(s.params.y), 128);
    for (int i = 0; i < count; ++i)
    {
        const float3 v = things[i].posInner.xyz - ro;
        const float reach = things[i].colorOuter.w * 1.001 + 0.5;
        if (dot(side[0], v) >= -reach && dot(side[1], v) >= -reach && dot(side[2], v) >= -reach && dot(side[3], v) >= -reach)
        {
            set[i >> 5] |= 1u << uint(i & 31);
        }
    }
    return set;
}

// What a light adds to a surface when nothing is in its way. False where that is nothing, or too faint to see beside
// the sun and the sky (faint).
static bool lightOn(constant PFXLightGPU &L, float3 wp, float3 n, float faint, thread float3 &l, thread float &dist, thread float3 &contrib)
{
    const float3 v = L.posInner.xyz - wp;
    const float dist2 = dot(v, v);
    const float outer = L.colorOuter.w;
    if (dist2 >= outer * outer)
    {
        return false;
    }
    dist = sqrt(dist2);
    const float inner = L.posInner.w;
    float a = (dist <= inner) ? 1.0 : saturate((outer - dist) / max(outer - inner, 1e-3));
    a = a * a * (3.0 - 2.0 * a);
    l = (dist > 1e-3) ? v / dist : float3(0.0, 0.0, 1.0);
    // Spotlights: full strength in the middle of the cone, a soft edge, nothing outside it.
    if (L.spot.w > 0.0)
    {
        const float c = dot(-l, L.spot.xyz);
        const float edge = smoothstep(L.spot.w, mix(L.spot.w, 1.0, 0.8), c);
        a *= edge * edge;
    }
    // Effect lights often sit on the ground; wrap the falloff so flat ground still catches them.
    const float ndl = saturate((dot(n, l) + 0.35) / 1.35);
    contrib = L.colorOuter.rgb * (a * ndl);
    return a > 0.0 && dot(contrib, float3(0.2126, 0.7152, 0.0722)) >= faint;
}

fragment float4 pfx_lights_fs(PFXVaryings in [[stage_in]],
                              depth2d<float> sceneDepth [[texture(0)]],
                              texture2d<uint> tiles [[texture(1)]],
                              sampler pointSmp [[sampler(0)]],
                              constant PFXSceneUniforms &s [[buffer(1)]],
                              constant PFXLightGPU *lights [[buffer(3)]]
#if FAM_RT
                              , instance_acceleration_structure accel [[buffer(2)]]
#endif
                              )
{
    const float d = sceneDepth.sample(pointSmp, in.uv * s.depthScale);
    if (d >= 0.999999)
    {
        return float4(0.0);
    }
    const float3 wp = sceneWorldPos(in.uv, d, s);

    // Most pixels are out of every light's reach: find out before doing any real work.
    uint4 reaching = uint4(0u);
    for (uint4 left = (s.params.y > 0.5) ? tiles.read(uint2(in.position.xy) / NEAR_TILE) : uint4(0u); any(left != 0u);)
    {
        const int i = nextNear(left);
        const float3 v = lights[i].posInner.xyz - wp;
        if (dot(v, v) < lights[i].colorOuter.w * lights[i].colorOuter.w)
        {
            reaching[i >> 5] |= 1u << uint(i & 31);
        }
    }
    if (all(reaching == 0u))
    {
        return float4(0.0);
    }

    const float3 n = sceneNormal(in.uv, wp, sceneDepth, pointSmp, s);
    const float sunLight = s.params.x + s.sun.w * max(dot(n, s.sun.xyz), 0.0);
    const float bias = max(0.03, length(wp - s.camPos.xyz) * 0.0015);

#if FAM_RT
    intersector<instancing> isect;
    isect.assume_geometry_type(geometry_type::triangle);
    isect.force_opacity(forced_opacity::opaque);
    isect.accept_any_intersection(true);
#endif

    // GeneralsX @performance Jarrod Strachan 25/12/2026 In a big fight dozens of lights reach every pixel, and nearly all
    // of the time went into shadow rays for lights that are lost beside the others. First all light together, then rays.
    const float faint = 0.004 * sunLight;
    float together = sunLight;
    uint4 seen = uint4(0u);
    for (uint4 left = reaching; any(left != 0u);)
    {
        const int i = nextNear(left);
        float3 l, contrib;
        float dist;
        if (lightOn(lights[i], wp, n, faint, l, dist, contrib))
        {
            seen[i >> 5] |= 1u << uint(i & 31);
            together += dot(contrib, float3(0.2126, 0.7152, 0.0722));
        }
    }

    float3 sum = float3(0.0);
    // Shadows for up to this many lasting lights (they arrive first, strongest first) and for every
    // flash: explosions, missiles and gunfire never lose theirs to the fires burning around them.
    int raysLeft = 32;
    // The weakest go without a shadow, as long as all of them together stay below this share of the light here.
    float unshadowed = 0.03 * together;
    bool softEdge = false; // some shadow edge here is dithered: pfx_lights_soften_fs smooths it
    while (any(seen != 0u))
    {
        constant PFXLightGPU &L = lights[nextNear(seen)];
        float3 l, contrib;
        float dist;
        if (!lightOn(L, wp, n, faint, l, dist, contrib))
        {
            continue;
        }
        float vis = 1.0;
#if FAM_RT
        const bool flash = L.spot.w <= 0.0 && L.spot.y > 0.5;
        const float bright = dot(contrib, float3(0.2126, 0.7152, 0.0722));
        if (s.params.w > 0.5 && bright < 0.012 * together && bright < unshadowed)
        {
            unshadowed -= bright;
        }
        else if (s.params.w > 0.5 && (flash || raysLeft > 0))
        {
            raysLeft -= flash ? 0 : 1;
            // Stop short of the light: effect lights are often placed inside the object that emits them.
            const float tmax = dist - min(L.colorOuter.w * 0.15, 8.0);
            if (tmax > bias * 4.0)
            {
                const float size = (L.spot.w <= 0.0) ? min(L.spot.x, dist * 0.35) : 0.0;
                if (size < 1.0 || bright < 0.04 * together)
                {
                    ray r(wp + n * bias, l, 0.0, tmax);
                    vis = (isect.intersect(r, accel, kRTMaskWorld).type == intersection_type::none) ? 1.0 : 0.12;
                }
                else
                {
                    // A source with a size (a fireball): two rays to opposite sides of it, at another angle and
                    // distance for each pixel of a 4x4 block; pfx_lights_soften_fs averages the block. Wherever
                    // an edge crosses the source, the two disagree somewhere in the block.
                    const float3 t1 = normalize(cross(l, (abs(l.z) < 0.9) ? float3(0.0, 0.0, 1.0) : float3(1.0, 0.0, 0.0)));
                    const float3 t2 = cross(l, t1);
                    const uint2 px = uint2(in.position.xy) & 3u;
                    const uint order = (((px.x ^ px.y) & 1u) << 3) | ((px.y & 1u) << 2) | (((px.x ^ px.y) & 2u)) | ((px.y & 2u) >> 1);
                    const float turn = 2.3999632 * float(order);
                    const float3 side = (t1 * cos(turn) + t2 * sin(turn)) * (size * sqrt((float(order) + 0.5) / 16.0));
                    float open = 0.0;
                    for (int k = 0; k < 2; ++k)
                    {
                        ray r(wp + n * bias, normalize(l * dist + ((k == 0) ? side : -side)), 0.0, tmax);
                        open += (isect.intersect(r, accel, kRTMaskWorld).type == intersection_type::none) ? 0.5 : 0.0;
                    }
                    vis = mix(0.12, 1.0, open);
                    softEdge = softEdge || (open > 0.1 && open < 0.9);
                }
            }
        }
#endif
        sum += contrib * vis;
    }
    return float4(min(sum / max(sunLight, 0.12), float3(6.0)), softEdge ? 1.0 : 0.0);
}

// Smooths the dithered edges of soft light shadows: the average of a 4x4 block, over the same
// flat surface only. Everything without such an edge nearby is passed through untouched.
fragment float4 pfx_lights_soften_fs(PFXVaryings in [[stage_in]],
                                     depth2d<float> sceneDepth [[texture(0)]],
                                     texture2d<float> lightTex [[texture(1)]],
                                     sampler pointSmp [[sampler(0)]],
                                     constant PFXSceneUniforms &s [[buffer(1)]])
{
    const int2 p = int2(in.position.xy);
    const int2 last = int2(lightTex.get_width(), lightTex.get_height()) - 1;
    const float4 here = lightTex.read(uint2(p));
    float4 texels[16];
    float flagged = 0.0;
    for (int i = 0; i < 16; ++i)
    {
        texels[i] = lightTex.read(uint2(clamp(p + int2(i & 3, i >> 2) - 1, int2(0), last)));
        flagged += texels[i].a;
    }
    if (flagged < 0.5)
    {
        return here;
    }
    const float d = sceneDepth.sample(pointSmp, in.uv * s.depthScale);
    if (d >= 0.999999)
    {
        return here;
    }
    const float3 wp = sceneWorldPos(in.uv, d, s);
    const float3 n = sceneNormal(in.uv, wp, sceneDepth, pointSmp, s);
    const float reach = max(0.15, length(wp - s.camPos.xyz) * 0.002);
    float3 sum = here.rgb;
    float weight = 1.0;
    for (int i = 0; i < 16; ++i)
    {
        const int2 o = int2(i & 3, i >> 2) - 1;
        if (o.x == 0 && o.y == 0)
        {
            continue;
        }
        const float3 q = sceneWorldPosAt(in.uv + float2(o) * s.texel, sceneDepth, pointSmp, s) - wp;
        if (abs(dot(q, n)) < reach)
        {
            sum += texels[i].rgb;
            weight += 1.0;
        }
    }
    return float4(sum / weight, here.a);
}

static float4 sceneProject(float3 p, constant PFXSceneUniforms &s)
{
    const float4 c = s.viewProj * float4(p, 1.0);
    return float4(c.x / c.w * 0.5 + 0.5, 0.5 - c.y / c.w * 0.5, c.z / c.w, c.w);
}

static float2 waveSlope(float2 dir, float len, float spd, float2 q, float t)
{
    const float k = 6.2831853 / len;
    const float ph = dot(dir, q) * k + t * spd * sqrt(9.8 * k) * 3.0;
    return dir * (cos(ph) * 0.055);
}

// Waves on the water, as slopes (shared by reflections and the water detail).
static float2 waterSlope(float2 q, float t)
{
    // Wind-driven waves of several sizes (world units), summed as slopes.
    float2 s = waveSlope(normalize(float2(1.0, 0.35)), 41.0, 1.1, q, t);
    s += waveSlope(normalize(float2(0.6, 1.0)), 23.0, 0.85, q, t);
    s += waveSlope(normalize(float2(-0.8, 0.55)), 12.7, 0.7, q, t);
    s += waveSlope(normalize(float2(0.2, -1.0)), 7.3, 0.55, q, t);
    // Small chop at odd angles breaks up the pattern of the larger waves.
    const float2 e0 = normalize(float2(0.93, -0.37)), e1 = normalize(float2(-0.29, -0.96));
    s += e0 * (cos(dot(e0, q) * 1.53 + t * 3.9 + sin(dot(e1, q) * 0.4) * 1.5) * 0.032);
    s += e1 * (cos(dot(e1, q) * 2.41 - t * 4.7 + sin(dot(e0, q) * 0.55) * 1.7) * 0.026);
    return s;
}

// ---------------------------------------------------------------------------
// Dynamic sky: one model for the sky seen in the water, above the horizon and in the haze.
// dir: unit view direction (z up). k: x = strength, y = night, z = overcast, w = cloud cover.
// k2: xy = wind offset (clouds drift with it), z = lightning flash, w = time. toSun: the
// map's sun (its compass direction is kept; its height follows the time of day).
// Linear colour.
// ---------------------------------------------------------------------------
static float skyHash(float2 p)
{
    p = fract(p * float2(0.1031, 0.1030));
    p += dot(p, p.yx + 33.33);
    return fract((p.x + p.y) * p.x);
}

static float skyNoise(float2 p)
{
    const float2 i = floor(p), f = fract(p);
    const float2 w = f * f * (3.0 - 2.0 * f);
    return mix(mix(skyHash(i), skyHash(i + float2(1.0, 0.0)), w.x),
               mix(skyHash(i + float2(0.0, 1.0)), skyHash(i + float2(1.0, 1.0)), w.x), w.y);
}

static float skyFbm(float2 p)
{
    float v = 0.0, amp = 0.5;
    for (int i = 0; i < 5; ++i)
    {
        v += skyNoise(p) * amp;
        p = float2(p.x * 1.6 - p.y * 1.2, p.x * 1.2 + p.y * 1.6) + 7.3;
        amp *= 0.5;
    }
    return v / 0.97;
}

// skyTex: natural light's picture of the clear sky (see makeSkyPicture), if there is one.
static float3 famSky(float3 dir, float3 toSun, float4 k, float4 k2, texture2d<float> skyTex)
{
    constexpr sampler skySmp(filter::linear, address::clamp_to_edge);
    const bool natural = !is_null_texture(skyTex) && skyTex.get_width() > 16u;
    const float night = k.y, overcast = k.z, cover = k.w;
    const float height = natural ? skyTex.read(uint2(0, 0)).a : 0.0;
    const float nightW = natural ? 1.0 - smoothstep(-0.16, 0.0, height) : smoothstep(0.35, 0.85, night);
    const float dusk = natural ? (1.0 - smoothstep(0.06, 0.32, height)) * (1.0 - nightW)
                               : saturate(1.0 - abs(night * 2.0 - 1.0) * 1.5);
    const float up = saturate(dir.z);
    const float hor = pow(1.0 - up, 2.5);

    // The sun: the map's compass direction, its height from the time of day.
    float2 az = toSun.xy;
    az = (dot(az, az) > 1e-6) ? normalize(az) : float2(0.6, 0.8);
    const float elev = natural ? height : mix(0.72, -0.3, night);
    const float3 sunDir = float3(az * sqrt(max(1.0 - elev * elev, 0.0)), elev);
    const float2 dxy = (dot(dir.xy, dir.xy) > 1e-6) ? normalize(dir.xy) : float2(0.0);
    const float towardsSun = saturate(dot(dxy, az) * 0.5 + 0.5);

    // Clear sky: blue by day, deep blue at night, warm at the horizon towards the sun at dusk.
    const float3 dayCol = mix(float3(0.16, 0.33, 0.75), float3(0.6, 0.72, 0.88), hor);
    const float3 nightCol = mix(float3(0.003, 0.006, 0.018), float3(0.018, 0.026, 0.05), hor);
    float3 col = mix(dayCol, nightCol, nightW);
    if (natural)
    {
        const float round = acos(clamp(dot(dxy, az), -1.0, 1.0)) / 3.14159265;
        const float2 size = float2(skyTex.get_width(), skyTex.get_height());
        const float3 clear = skyTex.sample(skySmp, (float2(round, sqrt(up)) * (size - 1.0) + 0.5) / size).rgb;
        col = mix(clear, nightCol, nightW);
    }
    else
    col = mix(col, mix(float3(0.14, 0.17, 0.36), float3(0.42, 0.3, 0.38), hor), dusk * 0.55);
    col += float3(1.0, 0.4, 0.13) * ((natural ? 0.0 : dusk) * hor * (0.2 + 0.8 * pow(towardsSun, 3.0)) * 0.95);

    // Sun disc and its glow (behind any cloud).
    const float cs = dot(dir, sunDir);
    float3 sunLight = float3(0.0);
    if (elev > -0.08)
    {
        const float3 sunCol = mix(float3(1.0, 0.95, 0.85), float3(1.0, 0.5, 0.2), dusk);
        sunLight = sunCol * (smoothstep(0.99955, 0.9998, cs) * 12.0 + pow(saturate(cs), 220.0) * 0.6 + pow(saturate(cs), 12.0) * 0.12 * (1.0 - nightW));
    }
    // Stars and the moon (opposite the sun's compass direction, high in the sky).
    float3 nightLight = float3(0.0);
    if (nightW > 0.0 && dir.z > 0.0)
    {
        const float3 n = dir / (abs(dir.x) + abs(dir.y) + abs(dir.z));
        const float2 g = n.xy * 420.0;
        const float2 cell = floor(g);
        const float h = skyHash(cell);
        if (h > 0.99)
        {
            const float2 c = cell + 0.5 + 0.35 * (float2(skyHash(cell + 3.1), skyHash(cell + 7.7)) - 0.5);
            const float r = length(g - c);
            const float twinkle = 0.7 + 0.3 * sin(k2.w * (2.0 + 4.0 * skyHash(cell + 1.9)) + h * 40.0);
            nightLight += float3(0.85, 0.9, 1.0) * (smoothstep(0.55, 0.0, r) * (h - 0.99) / 0.01 * 0.9 * twinkle) * smoothstep(0.0, 0.25, dir.z);
        }
        const float3 moonDir = normalize(float3(-az * 0.8, 0.6));
        const float cm = dot(dir, moonDir);
        const float disc = smoothstep(0.99935, 0.99965, cm);
        const float mottled = 0.82 + 0.18 * skyNoise(float2(dir.x, dir.y) * 900.0);
        nightLight += float3(0.9, 0.93, 1.0) * (disc * 1.4 * mottled + pow(saturate(cm), 90.0) * 0.07 + pow(saturate(cm), 8.0) * 0.012);
        nightLight *= nightW;
    }

    // Clouds on a layer high above, drifting with the wind: their share of the sky follows the
    // weather, and overcast closes them into a grey sheet.
    float cloud = 0.0;
    float3 cloudCol = float3(0.0);
    if (dir.z > 0.0)
    {
        // (the layer is seen at a slant near the horizon: there it thins out before its
        // pattern would stretch into streaks)
        // (minus: a cloud carried downwind at world offset x + wind shows the pattern at x)
        const float2 p = dir.xy / (dir.z + 0.15) * 1400.0 - k2.xy * 2.0;
        const float n = skyFbm(p / 900.0);
        const float lo = mix(0.78, 0.25, cover);
        cloud = smoothstep(lo, lo + 0.25, n);
        cloud = max(cloud, overcast * (0.75 + 0.25 * n));
        cloud *= smoothstep(0.0, 0.18, dir.z);
        const float thick = saturate((n - lo) * 3.0 + overcast);
        const float3 dayCloud = mix(float3(0.92, 0.93, 0.95), float3(0.45, 0.47, 0.52), thick * 0.7 + overcast * 0.3);
        const float3 duskCloud = mix(float3(1.0, 0.55, 0.38), float3(0.35, 0.25, 0.3), thick) * (0.6 + 0.4 * towardsSun);
        const float3 nightCloud = float3(0.025, 0.03, 0.045) * (1.0 - 0.5 * thick);
        cloudCol = mix(dayCloud, nightCloud, nightW);
        cloudCol = mix(cloudCol, duskCloud, dusk * 0.8);
        cloudCol += float3(0.8, 0.85, 1.0) * (k2.z * (0.6 + 0.4 * thick));
    }
    col = mix(col + nightLight, cloudCol, cloud) + sunLight * (1.0 - cloud);
    return col * k.x;
}

fragment float4 pfx_reflect_fs(PFXVaryings in [[stage_in]],
                               texture2d<float> sceneColor [[texture(0)]],
                               depth2d<float> sceneDepth [[texture(1)]],
                               depth2d<float> waterDepth [[texture(2)]],
                               texture2d<float> skyTex [[texture(3)]],
                               sampler pointSmp [[sampler(0)]],
                               sampler linSmp [[sampler(1)]],
                               constant PFXSceneUniforms &s [[buffer(1)]]
#if FAM_RT
                               , instance_acceleration_structure accel [[buffer(2)]]
#endif
                               )
{
    const float wd = waterDepth.sample(pointSmp, in.uv);
    const float sd = sceneDepth.sample(pointSmp, in.uv * s.depthScale);
    if (wd >= 0.999999 || wd >= sd)
    {
        return float4(0.0); // no water here, or something stands in front of it
    }
    const float3 P = sceneWorldPos(in.uv, wd, s);
    // Anything whose surface here is above the water (a ship's deck or hull) is never under it,
    // whatever the two depths say.
    if (sd < 0.999999 && sceneWorldPos(in.uv, sd, s).z > P.z + 0.75)
    {
        return float4(0.0);
    }
    const float3 V = normalize(P - s.camPos.xyz);

    // Gentle animated ripples.
    const float t = s.camPos.w;
    const float2 q = P.xy;
    const float2 ripple = float2(sin(q.x * 0.071 + t * 1.30) + 0.6 * sin(q.y * 0.113 - t * 0.90 + q.x * 0.031),
                                 sin(q.y * 0.067 + t * 1.10) + 0.6 * sin(q.x * 0.097 + t * 0.70 - q.y * 0.043));
    // The same waves the water detail draws break the reflection up, as on real water.
    const float3 N = normalize(float3(ripple * 0.022 + waterSlope(q, t) * 0.9, 1.0));
    float3 R = reflect(V, N);
    R.z = abs(R.z);

    float3 color = float3(0.0);
    float conf = 0.0;
    bool traced = false;
#if FAM_RT
    if (s.params.w > 0.5)
    {
        traced = true;
        intersector<instancing> isect;
        isect.assume_geometry_type(geometry_type::triangle);
        isect.force_opacity(forced_opacity::opaque);
        ray r(P + N * 0.25, R, 0.0, 3000.0);
        const auto hit = isect.intersect(r, accel, kRTMaskWorld);
        if (hit.type != intersection_type::none)
        {
            // The hit point's colour is known only where the camera sees it.
            const float3 H = P + R * hit.distance;
            const float4 h = sceneProject(H, s);
            if (all(h.xy > 0.0) && all(h.xy < 1.0) && h.w > 0.0)
            {
                const float3 seen = sceneWorldPosAt(h.xy, sceneDepth, pointSmp, s);
                const float dh = distance(H, s.camPos.xyz), ds = distance(seen, s.camPos.xyz);
                if (abs(dh - ds) < max(2.0, dh * 0.02))
                {
                    color = sceneColor.sample(linSmp, h.xy).rgb;
                    const float2 e = min(h.xy, 1.0 - h.xy);
                    conf = smoothstep(0.0, 0.06, min(e.x, e.y));
                }
            }
        }
    }
#endif
    if (!traced)
    {
        // Screen-space march along the reflected ray.
        // GeneralsX @bugfix Jarrod Strachan 28/12/2026 One plain loop after the other, for the reason given at pfx_water_fs.
        float lo = 0.0, hi = 2.0, steps = 0.0;
        bool going = true, hit = false;
        for (int i = 0; i < 48 && going; ++i)
        {
            const float3 H = P + R * hi;
            const float4 h = sceneProject(H, s);
            const bool inside = all(h.xy > 0.0) && all(h.xy < 1.0) && h.w > 0.0;
            const float3 seen = sceneWorldPosAt(saturate(h.xy), sceneDepth, pointSmp, s);
            const float dh = distance(H, s.camPos.xyz), ds = distance(seen, s.camPos.xyz);
            hit = inside && dh > ds && dh - ds < max(3.0, (hi - lo) * 1.5);
            going = inside && !hit;
            steps = going ? steps + 1.0 : steps;
            lo = going ? hi : lo;
            hi = going ? hi * 1.18 + 2.0 : hi;
        }
        if (hit)
        {
            // Refine between the last two steps.
            for (int k = 0; k < 5; ++k)
            {
                const float mid = 0.5 * (lo + hi);
                const float3 M = P + R * mid;
                const float4 m = sceneProject(M, s);
                const float dm = distance(M, s.camPos.xyz);
                const float dsm = distance(sceneWorldPosAt(m.xy, sceneDepth, pointSmp, s), s.camPos.xyz);
                const bool behind = dm > dsm;
                hi = behind ? mid : hi;
                lo = behind ? lo : mid;
            }
            const float4 f = sceneProject(P + R * hi, s);
            color = sceneColor.sample(linSmp, f.xy).rgb;
            const float2 e = min(f.xy, 1.0 - f.xy);
            conf = smoothstep(0.0, 0.06, min(e.x, e.y)) * (1.0 - steps / 48.0);
        }
    }
    const float cosV = saturate(dot(-V, N));
    // Water reflects only a few percent looking down into it, more towards the horizon.
    const float fresnel = 0.05 + 0.95 * pow(1.0 - cosV, 5.0);
    if (s.sky.x > 0.0)
    {
        // Where the reflected ray finds nothing it reaches the sky: the dynamic sky.
        const float3 sk = famSky(normalize(float3(R.xy, max(R.z, 0.02))), s.sun.xyz, s.sky, s.sky2, skyTex);
        const float3 refl = mix(sk, srgbToLinear(color), conf);
        // Looking down into it, water shows its own body, lit by the sky above (blue by day,
        // dim violet at dusk, near black at night, grey under cloud): the game's water takes
        // on part of that colour, so it follows the time of day and the weather.
        const float4 skyNoSun = float4(s.sky.x, s.sky.y, s.sky.z, s.sky.w);
        const float3 body = famSky(float3(0.0, 0.0, 1.0), float3(0.0, 0.0, -1.0), skyNoSun, s.sky2, skyTex) * float3(0.12, 0.2, 0.24);
        // By day under a clear sky the game's own water colour is kept: the tint only comes in
        // as the light changes (dusk, night, overcast).
        const float nightW = smoothstep(0.35, 0.85, s.sky.y);
        const float duskW = saturate(1.0 - abs(s.sky.y * 2.0 - 1.0) * 1.5);
        const float change = saturate(max(max(nightW, duskW), s.sky.z));
        const float bodyShare = 0.3 * saturate(s.sky.x) * (1.0 - fresnel) * change;
        const float a = fresnel * s.params.z + bodyShare;
        return float4((refl * fresnel * s.params.z + body * bodyShare) / max(a, 1e-4), saturate(a));
    }
    if (conf <= 0.0)
    {
        return float4(0.0); // sky and unseen objects: keep the game's own water
    }
    return float4(srgbToLinear(color), conf * fresnel * s.params.z);
}

// Smooth value noise for the foam (organic shapes, no repeating strokes).
static float foamHash(float2 p)
{
    p = fract(p * float2(0.1031, 0.1030));
    p += dot(p, p.yx + 33.33);
    return fract((p.x + p.y) * p.x);
}

static float foamNoise(float2 p)
{
    const float2 i = floor(p), f = fract(p);
    const float2 w = f * f * (3.0 - 2.0 * f);
    return mix(mix(foamHash(i), foamHash(i + float2(1.0, 0.0)), w.x),
               mix(foamHash(i + float2(0.0, 1.0)), foamHash(i + float2(1.0, 1.0)), w.x), w.y);
}

static float foamFbm(float2 p)
{
    return foamNoise(p) * 0.55 + foamNoise(p * 2.07 + float2(5.2, 1.3)) * 0.3 + foamNoise(p * 4.3 + float2(2.7, 8.1)) * 0.15;
}

// Land, or something standing out of the water, at this point of its surface: it shows in the scene
// depth at or above the water level, and is not something tall in front of it.
static bool landAt(float3 Q, depth2d<float> sceneDepth, sampler pointSmp, constant PFXSceneUniforms &s)
{
    const float4 h = sceneProject(Q, s);
    const bool seen = all(h.xy > 0.0) && all(h.xy < 1.0) && h.w > 0.0;
    const float d = sceneDepth.sample(pointSmp, saturate(h.xy) * s.depthScale);
    const float z = sceneWorldPos(h.xy, d, s).z;
    return seen && d < 0.999999 && z > Q.z - 0.05 && z < Q.z + 4.0;
}

// The search for the shore one way. range: x = water up to here, y = land from here on, z = land was found (0/1).
static float3 shoreOut(float3 range, float radius, float3 P, float2 way, depth2d<float> sceneDepth, sampler pointSmp, constant PFXSceneUniforms &s)
{
    const bool land = landAt(P + float3(way * radius, 0.0), sceneDepth, pointSmp, s);
    const float3 next = land ? float3(range.x, radius, 1.0) : float3(radius, radius, 0.0);
    return range.z > 0.5 ? range : next;
}
static float3 shoreHalve(float3 range, float3 P, float2 way, depth2d<float> sceneDepth, sampler pointSmp, constant PFXSceneUniforms &s)
{
    const float mid = 0.5 * (range.x + range.y);
    const bool land = landAt(P + float3(way * mid, 0.0), sceneDepth, pointSmp, s);
    return float3(land ? range.x : mid, land ? mid : range.y, range.z);
}

// Water surface detail. Output: rgb = light added on the surface (foam, sun glints),
// a = share of light absorbed by the water's depth.
//
// GeneralsX @bugfix Jarrod Strachan 28/12/2026 No tables, no loops within loops and nothing that leaves one early:
// a graphics card keeps those in memory that its driver sets aside for the shader. A player's card (a Quadro
// M4000M) stopped in this pass or in the reflections just before it, writing to an address where nothing known was.

fragment float4 pfx_water_fs(PFXVaryings in [[stage_in]],
                             texture2d<float> sceneColor [[texture(0)]],
                             depth2d<float> sceneDepth [[texture(1)]],
                             depth2d<float> waterDepth [[texture(2)]],
                             sampler pointSmp [[sampler(0)]],
                             sampler linSmp [[sampler(1)]],
                             constant PFXSceneUniforms &s [[buffer(1)]],
                             constant PFXLightGPU *ripples [[buffer(3)]])
{
    const float wd = waterDepth.sample(pointSmp, in.uv);
    const float sd = sceneDepth.sample(pointSmp, in.uv * s.depthScale);
    if (wd >= 0.999999 || wd >= sd)
    {
        return float4(0.0);
    }
    const float k = s.params.z;
    const float t = s.camPos.w;
    const float3 P = sceneWorldPos(in.uv, wd, s);
    const bool noBottom = sd >= 0.999999;
    const float3 B = noBottom ? P : sceneWorldPos(in.uv, sd, s);
    // Anything whose surface here is above the water (a ship's deck or hull) is never under it,
    // whatever the two depths say.
    if (B.z > P.z + 0.75)
    {
        return float4(0.0);
    }
    const float through = noBottom ? 400.0 : distance(P, B);           // light path under water
    const float below = noBottom ? 400.0 : max(P.z - B.z, 0.0);         // depth of the bottom
    const float3 V = normalize(P - s.camPos.xyz);

    // Splashes and wakes (world reactions): waves running out in rings from where a blast hit
    // the water, with white water thrown up in the middle; behind anything moving through it,
    // the rings spreading from each point of its track overlap into a V, with churned water
    // along the track itself.
    const int rippleCount = int(s.weather.w);
    const float rk = s.wind.w;
    float2 rsl = float2(0.0);
    float rfoam = 0.0;
    for (int i = 0; i < rippleCount; ++i)
    {
        const float4 a = ripples[i].posInner;     // xyz, age
        const float4 b = ripples[i].colorOuter;   // size, strength, kind, life
        const float2 dv = P.xy - a.xy;
        const float r = length(dv);
        const float age = a.w, life = max(b.w, 0.1);
        const float fade = 1.0 - smoothstep(0.55 * life, life, age);
        const float2 dir = (r > 1e-3) ? dv / r : float2(0.0);
        if (b.z < 0.5)
        {
            const float S = b.x;
            const float front = (10.0 + S * 0.22) * age;
            const float reached = (r > front + 4.0) ? 0.0 : 1.0;
            const float lambda = 5.0 + S * 0.08;
            const float behind = front - r;
            const float env = smoothstep(-4.0, 0.0, behind) * exp(-max(behind, 0.0) / (lambda * 1.6)) * fade * b.y * reached;
            const float amp = env * (0.35 + S * 0.02) / (1.0 + r / (S * 0.5 + 4.0));
            rsl += dir * (amp * cos(6.2831853 * behind / lambda) * 6.2831853 / lambda);
            const float patch = S * (0.22 + 0.05 * age) + 3.0;
            rfoam += b.y * fade * (1.0 - smoothstep(0.2 * patch, patch, r)) * (1.0 - 0.7 * smoothstep(0.0, life * 0.8, age)) * reached;
            rfoam += env * 0.6 * exp(-behind * behind / 3.0) * (1.0 - smoothstep(0.5, 3.0, age));
        }
        else
        {
            const float W = b.x;
            const float front = W * 0.35 + (2.5 + W * 0.12) * age;
            const float reached = (r > front + 3.0) ? 0.0 : 1.0;
            const float behind = front - r;
            const float crest = exp(-behind * behind / 2.5) * fade * b.y * reached;
            rsl += dir * (crest * 0.4 * sin(behind * 2.5));
            rfoam += crest * 0.3 * (1.0 - smoothstep(0.0, life * 0.7, age));
            const float trail = W * (0.3 + 0.1 * age);
            rfoam += b.y * fade * (1.0 - smoothstep(0.3 * trail, trail, r)) * exp(-age / (life * 0.3)) * 0.8 * reached;
        }
    }
    rsl *= rk;
    float3 add = float3(0.0);
    if (rfoam > 0.0)
    {
        // White water broken into clumps, over the waves' own sheen.
        const float n = foamFbm(P.xy * 0.2 + float2(t * 0.05, -t * 0.04));
        const float n2 = foamFbm(P.xy * 0.55 - float2(t * 0.08, t * 0.03) + 3.7);
        const float f = saturate(rfoam) * smoothstep(0.4, 0.75, n * 0.65 + n2 * 0.45 + saturate(rfoam) * 0.2);
        add += float3(0.9, 0.93, 0.95) * f * 0.38 * (s.sun.w + s.params.x) * rk;
    }

    // Sun glints: a tight sparkle and a softer sheen off the moving waves.
    const float2 sl = waterSlope(P.xy, t) * saturate(k * 4.0) + rsl;
    const float3 N = normalize(float3(-sl, 1.0));
    const float3 R = reflect(V, N);
    const float rs = saturate(dot(R, s.sun.xyz));
    const float glint = pow(rs, 1100.0) * 3.5 + pow(rs, 60.0) * 0.07;
    add += float3(1.0, 0.95, 0.86) * glint * s.sun.w * max(k, min(length(rsl) * 4.0, 1.0) * rk);
    // Wave faces turned towards the camera mirror more of the bright sky.
    add += float3(0.7, 0.78, 0.86) * (s.sun.w * 0.3 + s.params.x) * clamp(dot(rsl, -V.xy) * 0.6, 0.0, 0.2);

    // How far the shore is: searched on the water plane in directions around this point.
    // Depth alone cannot tell: some seas are shallow everywhere, far from any shore.
    // GeneralsX @bugfix Jarrod Strachan 24/12/2026 The exact distance each way, blended: it was one of five
    // steps, and each step was a flat band with a hard edge around everything in the water.
    float shore = 12.6, coast = 0.0; // coast: how much of the way round there is land, 0..1
    if (!noBottom && below < 14.0)
    {
        float sum = 0.0;
        for (int di = 0; di < 10; ++di)
        {
            const float a = float(di) * 0.62831853 + 0.2;
            const float2 way = float2(cos(a), sin(a));
            float3 range = float3(0.0);
            range = shoreOut(range, 0.75, P, way, sceneDepth, pointSmp, s);
            range = shoreOut(range, 1.75, P, way, sceneDepth, pointSmp, s);
            range = shoreOut(range, 3.5, P, way, sceneDepth, pointSmp, s);
            range = shoreOut(range, 6.5, P, way, sceneDepth, pointSmp, s);
            range = shoreOut(range, 11.0, P, way, sceneDepth, pointSmp, s);
            range = shoreHalve(range, P, way, sceneDepth, pointSmp, s);
            range = shoreHalve(range, P, way, sceneDepth, pointSmp, s);
            range = shoreHalve(range, P, way, sceneDepth, pointSmp, s);
            range = shoreHalve(range, P, way, sceneDepth, pointSmp, s);
            const float found = range.z > 0.5 ? 0.5 * (range.x + range.y) : 16.0;
            sum += exp(-0.6 * found);
            coast += 0.1 * (1.0 - smoothstep(8.0, 11.0, found));
        }
        // About the distance to a straight shore; more to something small, which has less white water.
        shore = max(-log(sum * 0.1) / 0.6 - 1.15, 0.0) * 0.85;
    }
    const float kf = min(k, 1.25); // a stronger setting adds detail, not more white water

    // Shoreline foam: a soft band of uneven width where the water laps against the shore and
    // anything standing in it, broken into clumps, with a few faint patches drifting beyond.
    const float near = 1.0 - smoothstep(1.0, 8.0, shore);
    if (near > 0.0)
    {
        const float2 drift = float2(t * 0.6, t * 0.35);
        const float n1 = foamFbm(P.xy * 0.18 + drift * 0.18);
        const float n2 = foamFbm(P.xy * 0.3 - drift * 0.25 + 7.3);
        // GeneralsX @bugfix Jarrod Strachan 24/12/2026 Clumps and gaps right up to the edge: it was solid there,
        // and every rock had a white outline.
        const float n3 = foamFbm(P.xy * 0.85 + drift * 0.45 + 3.1);
        const float band = 1.0 - smoothstep(0.0, 0.5 + 3.2 * n1 * n1, shore);
        const float clumps = 0.1 + 0.9 * smoothstep(0.44, 0.66, n2 * 0.5 + n3 * 0.5);
        const float lapping = 0.75 + 0.25 * sin(shore * 1.8 + t * 1.1 + n1 * 4.0); // runs in towards the shore
        float foam = band * clumps * lapping;
        foam = max(foam, near * smoothstep(0.7, 0.88, n1 * 0.6 + n2 * 0.5) * 0.25);
        add += float3(0.9, 0.93, 0.95) * foam * 0.17 * (s.sun.w + s.params.x) * kf;
    }
    // Surf: sets of waves rolling in over the shallows, steepening as the water shoals and
    // breaking into white water a little way out from the shore. Crests travel shorewards
    // (towards shallower water), unevenly along their length.
    // Only along a coast: around a single rock it was a white ring.
    const float beach = smoothstep(0.2, 0.55, coast);
    if (shore < 11.0 && beach > 0.0)
    {
        const float wn = foamFbm(P.xy * 0.035 + float2(t * 0.03, -t * 0.02));
        const float phase = shore * 0.85 + t * 1.25 + wn * 5.0;
        const float crest = pow(saturate(0.5 + 0.5 * sin(phase)), 6.0);
        const float shoal = smoothstep(11.0, 4.0, shore) * smoothstep(0.4, 1.5, shore);
        const float breaking = smoothstep(4.0, 1.2, shore);
        const float clumps = smoothstep(0.3, 0.7, foamFbm(P.xy * 0.4 + float2(t * 0.15, t * 0.1) + 11.0) + 0.15 * crest);
        const float set = 0.55 + 0.45 * sin(t * 0.21 + wn * 3.0); // waves come in sets
        const float surf = crest * shoal * set * beach;
        const float lightHere = s.sun.w + s.params.x;
        add += float3(0.9, 0.93, 0.95) * surf * mix(0.05, 0.3 * clumps, breaking) * lightHere * kf;
    }
    // Caustics: sunlight focused by the moving surface into a faint, shifting web on the
    // seabed of clear shallows only, fading as the water deepens and the light scatters. It
    // brightens what is already there (the bottom seen through the water) rather than adding
    // white light, so it keeps the water's own colour.
    if (!noBottom && below > 0.15 && below < 6.0)
    {
        // (thin bright lines where two slowly drifting, smooth patterns cross their middle value)
        const float2 q = B.xy * 0.075;
        const float r1 = 1.0 - abs(2.0 * foamFbm(q + float2(t * 0.11, t * 0.07)) - 1.0);
        const float r2 = 1.0 - abs(2.0 * foamFbm(q * 1.31 + float2(-t * 0.09, t * 0.12) + 5.1) - 1.0);
        const float web = pow(r1, 12.0) + 0.7 * pow(r2, 12.0);
        const float depthW = smoothstep(0.15, 1.0, below) * (1.0 - smoothstep(2.0, 6.0, below));
        const float3 here = srgbToLinear(sceneColor.sample(linSmp, in.uv).rgb);
        add += here * (web * depthW * exp(-through * 0.08) * 0.35 * saturate(s.sun.w * 1.3) * saturate(k));
    }
    const float absorb = (1.0 - exp(-through * 0.022)) * saturate(k);
    return float4(add, absorb);
}

// Cloud shadows drifting over the map and wet ground (snow maps): rendering only.
// Output: a = light multiplier, rgb = light added (wet sheen, glints on puddles).
static float wxHash(float2 p)
{
    p = fract(p * float2(0.1031, 0.1030));
    p += dot(p, p.yx + 33.33);
    return fract((p.x + p.y) * p.x);
}

static float wxNoise(float2 p)
{
    const float2 i = floor(p), f = fract(p);
    const float2 w = f * f * (3.0 - 2.0 * f);
    return mix(mix(wxHash(i), wxHash(i + float2(1.0, 0.0)), w.x),
               mix(wxHash(i + float2(0.0, 1.0)), wxHash(i + float2(1.0, 1.0)), w.x), w.y);
}

static float wxFbm(float2 p)
{
    float v = 0.0, a = 0.5;
    for (int i = 0; i < 4; ++i)
    {
        v += a * wxNoise(p);
        p = p * 2.03 + float2(17.1, 9.4);
        a *= 0.5;
    }
    return v;
}

// Falling rain: thin streaks in a few layers at different distances from the camera, each
// hidden where something nearer stands in front of it.
static float rainLayer(float2 px, float slant, float t, float cellW, float len, float speed, float width, float density, float seed)
{
    float2 p = px;
    p.x += p.y * slant;
    p.y -= t * speed;
    const float cellH = len / 0.6;
    const float2 cell = floor(float2(p.x / cellW, p.y / cellH));
    const float2 f = float2(p.x / cellW, p.y / cellH) - cell;
    const float h0 = wxHash(cell + seed);
    if (h0 >= density)
    {
        return 0.0;
    }
    const float rx = 0.2 + 0.6 * wxHash(cell + seed + 17.3);
    const float ry = 0.4 * wxHash(cell + seed + 41.7);
    const float across = abs(f.x - rx) * cellW;
    const float along = (f.y - ry) / 0.6;
    if (along < 0.0 || along > 1.0)
    {
        return 0.0;
    }
    return saturate(1.0 - across / width) * sin(along * 3.14159);
}

// GeneralsX @tweak Jarrod Strachan 24/12/2026 Puddles that read as water: rounded pools where the ground dips,
// not a ragged pattern over all of it.
// x: where water stands on wet ground (0..1). They grow as the ground gets wetter. y: the same with
// the soaked rim about them. z: how deep it stands (0..1): next to nothing along the edge, where the
// ground still shows.
// hollow: how far the ground dips there (world units).
static float3 wxPuddle(float2 p, float upwards, float hollow, float wet)
{
    // (the second and third layer are turned, or their grids would show as a common direction)
    const float2 q = p + 9.0 * (float2(wxNoise(p / 23.0), wxNoise(p.yx / 23.0 + 31.0)) - 0.5);
    const float n = 0.6 * wxNoise(q / 64.0) + 0.29 * wxNoise(float2(q.x * 0.8 - q.y * 0.6, q.x * 0.6 + q.y * 0.8) / 27.0 + 7.0) +
        0.11 * wxNoise(float2(q.x * 0.6 + q.y * 0.8, q.y * 0.6 - q.x * 0.8) / 11.0 + 13.0) + clamp(hollow * 0.06, -0.08, 0.14) -
        1.9 * max(sqrt(max(2.0 - 2.0 * upwards, 0.0)) - 0.08, 0.0); // (water runs off a slope: none is left at some ten degrees)
    const float edge = mix(0.80, 0.655, wet);
    return float3(smoothstep(edge, edge + 0.012, n), smoothstep(edge - 0.045, edge, n), smoothstep(edge, edge + 0.1, n));
}

// Rings that drops make on standing water: which way and how steeply its surface leans there.
static float2 wxDrops(float2 p, float t, float rain, float footprint)
{
    float2 lean = float2(0.0);
    const float w = max(0.34, footprint * 1.1);
    for (int g = 0; g < 3; ++g)
    {
        const float2 q = p / 7.0 + float2(g * 0.37, g * 0.61);
        const float2 cell = floor(q);
        const float at = t / 1.15 + wxHash(cell + float(g) * 5.3);
        const float turn = fmod(floor(at), 64.0), phase = fract(at);
        if (wxHash(cell + turn * 1.7 + float(g) * 9.1) > rain * 0.85)
        {
            continue;
        }
        const float2 centre = cell + 0.38 + 0.24 * float2(wxHash(cell + turn + 3.1), wxHash(cell + turn + 5.9));
        const float2 v = (q - centre) * 7.0;
        const float r = max(length(v), 1e-3);
        const float x = (r - phase * 2.3) / w;
        lean += v / r * (-2.2 * x * exp(-x * x) * (1.0 - phase) * (0.34 / w));
    }
    return lean;
}

// 1 on the ground and on water, 0 on what stands up from it. Rings and puddles are laid out over
// the map: on a truck they would carry on the ground's, as if it could be seen through.
// y: how far the ground dips below what is 20 units round about. z: where puddles can lie, so not
// on the sea and rivers. w: how level it is (the z of its normal), of the field, for what grows on it
// is not level; below 0 where there is no field.
static float4 wxGround(float3 P, float2 uv, texture2d<float> field, texture2d<float> waterMask, sampler smp, constant PFXSceneUniforms &s)
{
    if (s.field.z <= 0.0)
    {
        return float4(1.0, 0.0, 1.0, -1.0);
    }
    if (s.field.w > 0.5 && waterMask.sample(smp, uv * s.depthScale).r > 0.5)
    {
        return float4(1.0, 0.0, 0.0, -1.0);
    }
    const float2 size = float2(field.get_width(), field.get_height());
    const float2 at = clamp((P.xy - s.field.xy) * s.field.z, float2(0.0), size - 1.001);
    const uint2 i = uint2(at);
    const float2 f = at - float2(i);
    const float h = mix(mix(field.read(i).r, field.read(i + uint2(1, 0)).r, f.x),
                        mix(field.read(i + uint2(0, 1)).r, field.read(i + uint2(1, 1)).r, f.x), f.y);
    // GeneralsX @bugfix Jarrod Strachan 24/12/2026 Between the four corners of the square, not one value for all of
    // it: on uneven ground puddles were cut off along the map's squares.
    const int2 last = int2(size) - 1;
    float round = 0.0;
    float2 slope = float2(0.0);
    for (int k = 0; k < 4; ++k)
    {
        const int2 c = min(int2(i) + int2(k & 1, k >> 1), last);
        const int2 lo = max(c - 2, int2(0)), hi = min(c + 2, last);
        const float4 beside = float4(field.read(uint2(lo.x, c.y)).r, field.read(uint2(hi.x, c.y)).r,
                                     field.read(uint2(c.x, lo.y)).r, field.read(uint2(c.x, hi.y)).r);
        const float w = (((k & 1) != 0) ? f.x : 1.0 - f.x) * (((k >> 1) != 0) ? f.y : 1.0 - f.y);
        round += w * 0.25 * (beside.x + beside.y + beside.z + beside.w);
        slope += w * float2(beside.y - beside.x, beside.w - beside.z) * s.field.z / max(float2(hi - lo), 1.0);
    }
    const float on = 1.0 - smoothstep(1.0, 2.6, P.z - h);
    return float4(on, round - h, on, 1.0 / sqrt(1.0 + dot(slope, slope)));
}

fragment float4 pfx_weather_fs(PFXVaryings in [[stage_in]],
                               depth2d<float> sceneDepth [[texture(0)]],
                               texture2d<float> shadowTex [[texture(1)]],
                               texture2d<float> groundField [[texture(2)]],
                               texture2d<float> waterMask [[texture(3)]],
                               texture2d<uint> tiles [[texture(4)]],
                               sampler pointSmp [[sampler(0)]],
                               sampler linSmp [[sampler(1)]],
                               constant PFXSceneUniforms &s [[buffer(1)]],
                               constant PFXLightGPU *craters [[buffer(3)]])
{
    const float d = sceneDepth.sample(pointSmp, in.uv * s.depthScale);
    const bool sky = d >= 0.999999;
    const float3 P = sky ? float3(0.0) : sceneWorldPos(in.uv, d, s);
    const float viewDist = sky ? 1e9 : length(P - s.camPos.xyz);
    const float t = s.camPos.w;
    const float rain = s.weather.x;
    const float flash = s.weather.z;
    const float skyLight = s.sun.w * 0.5 + s.params.x;
    float mul = 1.0;
    float3 add = float3(0.0);

    if (rain > 0.0)
    {
        // Streak layers (pixel sizes at 1080p): near ones big, fast and sparse.
        const float aspect = s.texel.y / s.texel.x;
        const float2 px = float2(in.uv.x * aspect, in.uv.y) * 1080.0;
        const float camH = max(s.camPos.z, 80.0);
        const float layerDist[3] = { 0.35, 0.6, 0.85 };
        const float cellW[3] = { 30.0, 17.0, 10.0 };
        const float len[3] = { 95.0, 58.0, 34.0 };
        const float speed[3] = { 1550.0, 1050.0, 680.0 };
        const float width[3] = { 1.7, 1.25, 0.95 };
        const float bright[3] = { 0.20, 0.15, 0.10 };
        float streaks = 0.0;
        for (int i = 0; i < 3; ++i)
        {
            if (viewDist < camH * layerDist[i])
            {
                continue; // behind something nearer
            }
            const float density = min(rain, 1.0) * (0.42 + 0.12 * float(i)) * min(rain, 1.5);
            streaks += bright[i] * rainLayer(px, s.wind.z * (1.0 - 0.2 * float(i)), t, cellW[i], len[i], speed[i], width[i], density, float(i) * 13.1);
        }
        add += float3(0.78, 0.84, 0.92) * streaks * (skyLight + flash * 2.5);
    }
    if (flash > 0.0)
    {
        // Lightning, where no final step follows that does it (pfx_final_fs).
        mul *= 1.0 + flash * 1.1;
        add += float3(0.7, 0.78, 1.0) * (flash * 0.05);
    }
    if (sky)
    {
        return float4(add, mul);
    }
    const float lit = (s.params.y > 0.5) ? shadowTex.sample(linSmp, in.uv).r : 1.0;
    const float sunShare = s.sun.w / max(s.sun.w + s.params.x, 1e-3);
    float sunLeft = lit;

    if (s.params.z > 0.0)
    {
        // The shadows of the sky's own clouds (the same pattern, cover and drift as the sky
        // draws): each point looks towards the sun up to the cloud layer, so the shadows lie
        // where the sun's slant puts them and slide over the ground with the wind. Under a
        // full overcast there is no direct sun left to cast them: the sheet dims everything.
        const float layer = 1000.0;
        const float3 toSun = normalize(s.sun.xyz);
        const float2 Q = P.xy + toSun.xy * ((layer - P.z) / max(toSun.z, 0.25));
        const float n = skyFbm((Q - s.windOffset.xy) / 700.0);
        const float lo = mix(0.78, 0.25, s.weather.y);
        float cover = smoothstep(lo, lo + 0.25, n);
        cover *= 0.55 + 0.45 * saturate((n - lo) * 3.0); // thicker cloud, deeper shadow
        cover *= 1.0 - 0.7 * saturate(s.sky.z);          // overcast: little direct sun left to block
        const float shade = saturate(cover * 0.65 * s.params.z);
        mul *= 1.0 - shade * sunShare * lit;
        sunLeft *= 1.0 - shade;
    }
    uint4 cratersHere = (s.weather.w > 0.5) ? tiles.read(uint2(in.position.xy) / NEAR_TILE) : uint4(0u);
    if (s.params.w > 0.0 || rain > 0.0 || any(cratersHere != 0u))
    {
        const float3 Px = sceneWorldPos(in.uv + float2(s.texel.x, 0.0), sceneDepth.sample(pointSmp, (in.uv + float2(s.texel.x, 0.0)) * s.depthScale), s);
        const float3 Py = sceneWorldPos(in.uv + float2(0.0, s.texel.y), sceneDepth.sample(pointSmp, (in.uv + float2(0.0, s.texel.y)) * s.depthScale), s);
        float3 N = cross(Px - P, Py - P);
        const float nl = length(N);
        N = (nl > 1e-6) ? N / nl : float3(0.0, 0.0, 1.0);
        const float3 V = normalize(P - s.camPos.xyz);
        if (dot(N, V) > 0.0)
        {
            N = -N;
        }
        const float footprint = length(Px - P);  // world size of a pixel here

        // Craters: a bowl with a raised, broken rim, scorched dark, shaded by the sun as if the
        // ground really dipped there (units standing in one are left alone).
        float burnt = 0.0;
        float3 molten = float3(0.0);
        while (any(cratersHere != 0u))
        {
            const int i = nextNear(cratersHere);
            if (craters[i].colorOuter.z > 1.5)
            {
                // GeneralsX @feature Jarrod Strachan 25/12/2026 Ground melted by an energy beam: glowing rock that skins over
                // with dark plates as it cools, in a wide band of scorched earth.
                const float3 a = craters[i].posInner.xyz, ab = craters[i].spot.xyz - a;
                const float h = saturate(dot(P.xy - a.xy, ab.xy) / max(dot(ab.xy, ab.xy), 1e-3));
                const float wide = craters[i].posInner.w;
                const float edge = wxFbm(P.xy * (1.6 / wide)) - 0.5;
                const float x = length(P.xy - (a.xy + ab.xy * h)) / wide + edge * 0.9;
                const float off = abs(P.z - (a.z + ab.z * h));
                const float onIt = (1.0 - smoothstep(2.5, 5.0, off)) * smoothstep(0.35, 0.7, N.z);
                if (x >= 2.0 || onIt <= 0.0)
                {
                    continue;
                }
                burnt = max(burnt, 0.8 * craters[i].colorOuter.w * smoothstep(1.9, 0.75, x) * onIt);
                const float hot = mix(craters[i].colorOuter.y, craters[i].spot.w, h);
                if (hot > 0.01 && x < 1.0)
                {
                    const float2 q = P.xy * (3.2 / wide);
                    const float plates = abs(wxFbm(q + 7.3) - 0.5) * 2.0 + 0.35 * abs(wxNoise(q * 3.1) - 0.5);
                    const float core = smoothstep(1.0, 0.15, x);
                    const float crust = smoothstep(0.05, 0.05 + 0.5 * hot + footprint * 0.6 / wide, plates + (1.0 - hot) * 0.12);
                    const float open = 1.0 - crust * (1.0 - smoothstep(0.65, 1.0, hot * core));
                    const float temp = hot * core * open * (0.9 + 0.1 * sin(t * 2.3 + plates * 20.0));
                    const float3 glow = float3(1.0, 0.2, 0.02) * temp + float3(0.9, 0.55, 0.12) * (temp * temp * 1.6) + float3(0.5, 0.6, 0.5) * pow(temp, 5.0);
                    molten = max(molten, glow * 2.2 * onIt);
                }
                continue;
            }
            const float4 c = craters[i].posInner;
            const float R0 = c.w;
            const float2 dv = P.xy - c.xy;
            const float r = length(dv);
            if (craters[i].colorOuter.z > 0.5)
            {
                // Soot scorched up a wall where a blast hit a building: blackest at the hit,
                // carried upward in streaks, little below it.
                const float3 d3 = P - c.xyz;
                const float r3 = length(float3(d3.xy, d3.z > 0.0 ? d3.z * 0.5 : d3.z * 1.8)) / R0;
                if (r3 >= 1.7)
                {
                    continue;
                }
                const float seed = craters[i].colorOuter.x * 97.0;
                const float along = P.x * 0.6 + P.y * 0.8;
                const float streak = wxNoise(float2(along * 0.45 + seed, P.z * 0.035));
                const float blotch = wxNoise(P.xy * 0.3 + P.z * 0.2 + seed);
                const float soot = smoothstep(1.45, 0.25, r3 + 0.5 * (streak - 0.5) + 0.3 * (blotch - 0.5));
                const float wall = mix(0.55, 1.0, 1.0 - smoothstep(0.55, 0.85, abs(N.z)));
                mul *= 1.0 - saturate(craters[i].colorOuter.w) * 0.72 * soot * wall;
                continue;
            }
            const float zLimit = max(7.0, R0 * 0.45);
            if (r > R0 * 2.3 || abs(P.z - c.z) > zLimit)
            {
                continue;
            }
            // Units and walls standing in the crater rise out of it: fade with height.
            const float onGround = 1.0 - smoothstep(0.55, 1.0, abs(P.z - c.z) / zLimit);
            const float seed = craters[i].colorOuter.x * 97.0;
            const float k = s.wind.w;
            const float R = R0 * (0.86 + 0.28 * wxNoise(dv / (R0 * 0.32) + seed));
            const float x = r / R;
            const float rimArg = (x - 0.98) / 0.22;
            const float rim = exp(-rimArg * rimArg);
            // Height: a smooth bowl, -(1 - x^2)^2, plus a raised lip just outside the edge.
            const float bowlSlope = (x < 1.0) ? 4.0 * x * (1.0 - x * x) : 0.0;
            const float dhdr = k * onGround * (0.42 * bowlSlope + 0.15 * rim * (-2.0 * rimArg / 0.22));
            const float2 radial = (r > 1e-3) ? dv / r : float2(0.0);
            const float3 Nc = normalize(float3(-dhdr * radial, 1.0));
            const float3 L = s.sun.xyz;
            const float num = s.sun.w * max(dot(Nc, L), 0.0) * sunLeft + s.params.x;
            const float den = s.sun.w * max(L.z, 0.0) * sunLeft + s.params.x;
            mul *= clamp(num / max(den, 1e-3), 0.4, 1.7);
            // Scorching: charred in the bowl, thrown-out dirt in dark rays beyond the rim.
            const float ang = atan2(dv.y, dv.x);
            const float rays = smoothstep(0.45, 0.75, wxNoise(float2(ang * 5.5 + seed, seed * 0.37))) *
                smoothstep(2.2, 1.1, x + 0.4 * wxNoise(dv * 0.15 + seed)) * smoothstep(0.85, 1.15, x);
            const float scorch = smoothstep(1.35, 0.3, x) * (0.7 + 0.3 * wxNoise(P.xy * 0.45 + seed));
            mul *= 1.0 - saturate(k) * onGround * saturate(0.5 * scorch + 0.22 * smoothstep(0.7, 0.15, x) + 0.4 * rays);
            // World reactions: a fresh crater's embers glow for a few seconds in thin, winding
            // seams near its middle (where a turned, layered noise crosses its middle value), on
            // the ground only, never on anything standing in it.
            const float heat = craters[i].colorOuter.y;
            if (heat > 0.02 && x < 0.65)
            {
                const float cell = max(R0 * 0.22, 1.5);
                const float2 q = float2(dv.x * 0.8 - dv.y * 0.6, dv.x * 0.6 + dv.y * 0.8) / cell + seed * 1.7;
                const float n = wxFbm(q);
                const float w = 0.03 + 0.7 * footprint / cell;   // never thinner than about a pixel
                const float seam = 1.0 - smoothstep(0.0, w, abs(n - 0.5));
                const float core = smoothstep(0.65, 0.1, x) * (1.0 - smoothstep(1.0, 3.0, abs(P.z - c.z))) *
                    smoothstep(0.6, 0.85, N.z);
                const float flick = 0.8 + 0.2 * sin(t * 3.0 + seed * 20.0 + n * 12.0);
                add += float3(1.0, 0.32, 0.07) * (heat * heat * 1.6) * core * seam * flick;
            }
        }

        mul *= 1.0 - burnt;
        add += molten;

        if (s.params.w <= 0.0 && rain <= 0.0)
        {
            return float4(add, mul); // dry: nothing more to draw
        }

        // Rain splashes: little rings on flat ground and water, drawn only where a ring's line
        // (about 0.36 world units across) is at least about two pixels wide. Any smaller and the
        // rings break up into a speckle of single bright pixels, which at night covered roofs
        // in the same dots as the ground and made buildings look see-through.
        const float4 lie = wxGround(P, in.uv, groundField, waterMask, pointSmp, s);
        const float ground = lie.x;
        const bool mirrored = s.windOffset.z > 0.5; // surface reflections draw what is seen in the water
        const float wet = saturate(s.params.w);
        const float3 water = wxPuddle(P.xy, lie.w < 0.0 ? N.z : lie.w, lie.y, wet) * lie.z;
        const float puddle = water.x;
        const float dry = mirrored ? 1.0 - 0.85 * puddle : 1.0; // (rings on puddles are part of what they mirror)
        if (rain > 0.0)
        {
            const float flatness = smoothstep(0.7, 0.95, N.z) * ground;
            const float fade = 1.0 - smoothstep(0.1, 0.18, footprint);
            if (flatness * fade > 0.0)
            {
                float ring = 0.0;
                for (int g = 0; g < 2; ++g)
                {
                    const float2 q = P.xy / 3.2 + float2(g * 0.5, g * 0.37);
                    const float2 cell = floor(q);
                    const float h = wxHash(cell + float(g) * 7.7);
                    if (h > min(rain, 1.0) * 0.85)
                    {
                        continue;
                    }
                    const float phase = fract(t / 0.55 + h * 13.0);
                    const float2 centre = cell + 0.25 + 0.5 * float2(wxHash(cell + 3.1), wxHash(cell + 5.9));
                    const float rr = length(q - centre) * 3.2;
                    const float ringR = 0.15 + phase * 1.2;
                    const float e = (rr - ringR) / 0.18;
                    ring += exp(-e * e) * (1.0 - phase) * (1.0 - phase);
                }
                add += float3(0.85, 0.9, 0.95) * ring * (0.35 * skyLight * dry) * flatness * fade * min(rain, 1.0);
            }
        }
        // Water collects on flat ground: a damp darkening everywhere, more under it.
        mul *= 1.0 - wet * (0.18 + 0.24 * water.y + (mirrored ? 0.04 + 0.2 * water.z : 0.12) * puddle);
        // Facet normals of the terrain mesh are pulled towards up so triangles never show.
        const float3 Nw = normalize(mix(N, float3(0.0, 0.0, 1.0), 0.7 + 0.3 * puddle));
        const float cosV = saturate(dot(-V, Nw));
        const float fres = min(0.03 + 0.97 * pow(1.0 - cosV, 5.0), 0.45);
        const float3 sky = float3(0.55, 0.62, 0.72) * (s.sun.w * 0.6 + s.params.x);
        add += sky * fres * (0.08 + 0.4 * puddle) * (mirrored ? 0.0 : wet);
        float3 Ng = Nw;
        if (mirrored && puddle > 0.0)
        {
            // The sun or moon in a puddle: small, and broken up by the water's own small waves.
            Ng.xy += (float2(wxNoise(P.xy * 1.6 + t * 0.7), wxNoise(P.yx * 1.6 - t * 0.6 + 9.0)) - 0.5) * 0.02;
            Ng = normalize(Ng);
        }
        const float rs = saturate(dot(reflect(V, Ng), s.sun.xyz));
        add += float3(1.0, 0.96, 0.9) * (pow(rs, mix(60.0, mirrored ? 20000.0 : 500.0, puddle)) * mix(0.12, 1.2, puddle)) * s.sun.w * sunLeft * wet;
    }
    return float4(add, mul);
}

// ---------------------------------------------------------------------------
// Surface reflections: the sky and whatever stands around, seen in metal, glass, paint and
// wet ground. How each surface shines was kept while the scene was drawn (see combiner_fs);
// the ground, which has no such record, shines by its wetness.
// ---------------------------------------------------------------------------

// The lit scene at half size with its blurred copies: rough surfaces see it out of focus.
fragment float4 pfx_gloss_scene_fs(PFXVaryings in [[stage_in]],
                                   texture2d<float> sceneColor [[texture(0)]],
                                   texture2d<float> lightTex [[texture(1)]],
                                   sampler pointSmp [[sampler(0)]],
                                   sampler linSmp [[sampler(1)]],
                                   constant PFXSceneUniforms &s [[buffer(1)]])
{
    // weather.x: 0 = nothing more to do, 1 = shadows (r), 2 = light of the sun and sky (rgb).
    float3 c = srgbToLinear(sceneColor.sample(linSmp, in.uv).rgb);
    if (s.weather.x > 0.5)
    {
        const float3 l = lightTex.sample(linSmp, in.uv).rgb;
        c *= (s.weather.x > 1.5) ? l : float3(l.r);
    }
    return float4(min(c, float3(4.0)), 1.0);
}

fragment float4 pfx_gloss_fs(PFXVaryings in [[stage_in]],
                             texture2d<float> sceneColor [[texture(0)]],
                             depth2d<float> sceneDepth [[texture(1)]],
                             texture2d<float> surfaceTex [[texture(2)]],
                             texture2d<float> skyTex [[texture(3)]],
                             texture2d<float> blurTex [[texture(4)]],
                             texture2d<float> waterMask [[texture(5)]],
                             texture2d<float> groundField [[texture(6)]],
                             sampler pointSmp [[sampler(0)]],
                             sampler linSmp [[sampler(1)]],
                             constant PFXSceneUniforms &s [[buffer(1)]],
                             constant PFXLightGPU *lights [[buffer(3)]]
#if FAM_RT
                             , instance_acceleration_structure accel [[buffer(2)]]
#endif
                             )
{
    constexpr sampler blurSmp(filter::linear, mip_filter::linear, address::clamp_to_edge);
    const float4 surf = surfaceTex.sample(pointSmp, in.uv);
    const float wetness = saturate(s.weather.y);
    const bool model = surf.a > 0.002;
    if (!model && wetness <= 0.0)
    {
        return float4(0.0);
    }
    const float d = sceneDepth.sample(pointSmp, in.uv * s.depthScale);
    if (d >= 0.999999 || (s.weather.z > 0.5 && waterMask.sample(pointSmp, in.uv * s.depthScale).r > 0.5))
    {
        return float4(0.0); // sky, or under water
    }
    const float3 P = sceneWorldPos(in.uv, d, s);
    const float3 toP = P - s.camPos.xyz;
    const float dist = length(toP);
    const float3 V = toP / max(dist, 1e-3);
    const float light = max(s.params.x + s.sun.w * 0.5, 0.05); // the light the scene was drawn in
    const float3 base = srgbToLinear(sceneColor.sample(pointSmp, in.uv).rgb);

    float3 N;
    float rough, metal, amount, mirror = 0.0, puddle = 0.0;
    float2 ripple = float2(0.0);
    if (model)
    {
        const float2 e = surf.xy * 2.0 - 1.0;
        N = float3(e, 1.0 - abs(e.x) - abs(e.y));
        const float t = saturate(-N.z);
        N.xy += float2(N.x >= 0.0 ? -t : t, N.y >= 0.0 ? -t : t);
        N = normalize(N);
        const float packed = round(surf.z * 65535.0);
        rough = floor(packed / 256.0) / 255.0;
        metal = fmod(packed, 256.0) / 255.0;
        amount = surf.a * 2.0;
    }
    else
    {
        // Wet ground: a damp sheen everywhere, puddles on the flat (the same ones the weather darkens).
        const float3 Px = sceneWorldPosAt(in.uv + float2(s.texel.x, 0.0), sceneDepth, pointSmp, s);
        const float3 Py = sceneWorldPosAt(in.uv + float2(0.0, s.texel.y), sceneDepth, pointSmp, s);
        N = cross(Px - P, Py - P);
        const float nl = length(N);
        N = (nl > 1e-6) ? N / nl : float3(0.0, 0.0, 1.0);
        N = (dot(N, V) > 0.0) ? -N : N;
        const float4 lie = wxGround(P, in.uv, groundField, waterMask, pointSmp, s);
        const float upwards = lie.w < 0.0 ? N.z : lie.w;
        const float3 water = wxPuddle(P.xy, upwards, lie.y, wetness) * lie.z;
        puddle = water.x;
        N = normalize(mix(N, float3(0.0, 0.0, 1.0), 0.7 + 0.3 * puddle));
        if (puddle > 0.0)
        {
            // Never quite still: small waves, and gusts that run over it; in rain every drop makes a ring.
            const float2 q = P.xy * 0.55;
            const float t = s.camPos.w;
            const float gust = 0.35 + 1.3 * smoothstep(0.35, 0.75, wxNoise(P.xy / 31.0 - s.sky2.xy * 0.02 - t * 0.12));
            ripple = (float2(wxNoise(q + float2(t, -t * 0.7)), wxNoise(q.yx + float2(-t * 0.8, t) + 17.0)) - 0.5) * (mix(0.03, 0.014, min(s.weather.w, 1.0)) * gust);
            ripple += wxDrops(P.xy, t, min(s.weather.w, 1.0), length(Px - P)) * 0.11;
            N.xy += ripple * water.z;
            N = normalize(N);
        }
        rough = mix(0.45, 0.04, puddle);
        // Seen from this high, real water gives back so little that it would pass for mud; much more
        // than this, and it passes for snow.
        mirror = 0.02 * puddle + 0.036 * water.z;
        metal = 0.0;
        amount = wetness * mix(0.35, 0.8 + 0.45 * smoothstep(0.0, 0.6, water.z), puddle) * smoothstep(0.2, 0.7, upwards);
        // Ground nobody has seen stays black. (Seen a little out of focus: the dark gaps between blades of
        // grass are no such ground, and tore every puddle in the grass to specks.)
        amount *= smoothstep(0.0, 0.015, max(luma(blurTex.sample(blurSmp, in.uv, level(2.0)).rgb), luma(base)) / light);
    }
    const float cosV = max(dot(-V, N), 1e-3);
    // Metal reflects in its own colour, everything else a few percent of white; both much
    // more at a glancing angle.
    float3 own = base / (light * (1.0 - 0.65 * metal)) + 0.03;
    own *= clamp(max(own.r, max(own.g, own.b)), 0.35, 0.92) / max(own.r, max(own.g, own.b)); // (its colour kept)
    const float3 F0 = mix(float3(mix(rough < 0.16 ? 0.06 : 0.04, 0.032, puddle) + mirror), own, metal);
    float3 F = F0 + (max(float3(1.0 - rough), F0) - F0) * pow(1.0 - cosV, 5.0);
    // Close by one looks down into a puddle, further off it is all mirror. Real water does this at lower
    // angles than the camera ever has; without it every puddle is of one grey.
    F *= mix(1.0, mix(0.6, 1.2, smoothstep(0.12, 0.5, 1.0 + dot(V, float3(0.0, 0.0, 1.0)))), puddle);
    const float3 share = saturate(F * ((1.0 - rough * 0.6) * amount * s.params.z));
    const float most = max(share.r, max(share.g, share.b));
    if (most < 0.004)
    {
        return float4(0.0);
    }
    float3 R = reflect(V, N);
    // (a bent surface can send it back into itself)
    R = normalize(R + N * max(0.0, 0.02 - dot(R, N)));

    // The sky that way; below the horizon, the ground out there. Rough surfaces see it all mixed.
    float3 sky;
    const float3 away = normalize(float3(R.xy, max(R.z, 0.03) + rough * 0.25));
    if (s.sky.x > 0.0)
    {
        // (the moon is drawn large in the sky: in a puddle it would be a white patch)
        sky = min(famSky(away, s.sun.xyz, s.sky, s.sky2, skyTex), float3(mix(1.5, 0.3, smoothstep(0.5, 0.9, s.sky.y))));
    }
    else
    {
        sky = float3(0.8, 0.95, 1.15) * (s.params.x * mix(1.5, 0.9, saturate(away.z)));
    }
    if (puddle > 0.0 && s.sky.x > 0.0)
    {
        // GeneralsX @bugfix Jarrod Strachan 24/12/2026 A cloudy sky is as bright here as at noon, whatever light
        // the map is drawn in: on dark ground every puddle was a flat white patch. And at night it is far darker than the light
        // the map is drawn in: there puddles were just as dark as the ground, and could not be seen. What they
        // give back follows the map's light both ways; and thicker and thinner cloud, not one even grey.
        const float full = luma(famSky(float3(0.0, 0.0, 1.0), float3(0.0, 0.0, -1.0), s.sky, s.sky2, skyTex));
        const float cloudy = smoothstep(0.30, 0.66, wxFbm(away.xy / (max(away.z, 0.0) + 0.3) * 6.0 + s.sky2.xy * 0.004));
        const float gain = light / max(full, 1e-3);
        const float follow = mix(min(gain, 1.0), gain, smoothstep(0.4, 0.9, s.sky.y)) * mix(0.7 + 0.3 * cloudy, 0.34 + 0.72 * cloudy, s.sky.z);
        const float3 pool = sky * follow * float3(0.95, 1.0, 1.05);
        // (the moon and the pale horizon of a clear night are not raised as well)
        const float brightest = light * mix(1.05, mix(0.32, 0.9, s.sky.z), smoothstep(0.4, 0.9, s.sky.y));
        // The side of a wave that leans away from the camera has the bright sky low down in it, the other
        // the dark one above.
        const float side = dot(ripple, V.xy / max(length(V.xy), 1e-3));
        sky = mix(sky, pool * (min(1.0, brightest / max(luma(pool), 1e-4)) * clamp(1.0 + 11.0 * side, 0.35, 2.4)), puddle);
    }
    const float soft = 0.05 + rough * 0.5;
    sky = mix(sky * float3(0.36, 0.33, 0.28), sky, smoothstep(-soft, soft, R.z));

    // What stands in the way. (Rough surfaces blur it away: only the sky's colour is left.)
    const float clear = 1.0 - smoothstep(0.28, 0.44, rough);
    float3 seenColor = float3(0.0);
    float seenShare = 0.0, nearest = -1.0;
    if (clear > 0.0 && most > 0.012)
    {
        const float reach = mix(900.0, 250.0, saturate(rough * 2.0));
        const float3 O = P + N * max(0.15, dist * 0.0015);
        float hitAt = -1.0;
        float3 H = float3(0.0);
#if FAM_RT
        intersector<instancing> isect;
        isect.assume_geometry_type(geometry_type::triangle);
        isect.force_opacity(forced_opacity::opaque);
        const auto hit = isect.intersect(ray(O, R, 0.0, reach), accel, kRTMaskWorld);
        if (hit.type != intersection_type::none)
        {
            hitAt = hit.distance;
            H = O + R * hitAt;
        }
#else
        float before = 0.0, at = 1.5;
        for (int i = 0; i < 28 && hitAt < 0.0 && at < reach; ++i)
        {
            const float3 q = O + R * at;
            const float4 h = sceneProject(q, s);
            if (any(h.xy <= 0.0) || any(h.xy >= 1.0) || h.w <= 0.0)
            {
                break;
            }
            const float behind = distance(q, s.camPos.xyz) - distance(sceneWorldPosAt(h.xy, sceneDepth, pointSmp, s), s.camPos.xyz);
            if (behind > 0.0 && behind < max(2.0, (at - before) * 1.5))
            {
                hitAt = 0.5 * (before + at);
                H = O + R * hitAt;
            }
            before = at;
            at = at * 1.22 + 1.0;
        }
#endif
        nearest = hitAt;
        if (hitAt > 0.0)
        {
            // Its colour is known where the camera sees that very spot; otherwise (its far side)
            // the general colour of the thing, darker, does.
            const float4 h = sceneProject(H, s);
            const float2 edge = min(h.xy, 1.0 - h.xy);
            const float onScreen = (h.w > 0.0) ? smoothstep(-0.02, 0.05, min(edge.x, edge.y)) : 0.0;
            const float2 huv = saturate(h.xy);
            const float off = distance(sceneWorldPosAt(huv, sceneDepth, pointSmp, s), H);
            const float same = 1.0 - smoothstep(1.0, 2.0, off / max(1.5, hitAt * 0.05));
            // How far out of focus: the rough surface's cone, in pixels of the half-size picture.
            const float cone = hitAt * rough * rough * 1.2 / max(h.w, 1.0) * float(blurTex.get_height());
            const float lod = log2(max(cone, 1.0));
            const float3 sharp = blurTex.sample(blurSmp, huv, level(lod)).rgb;
            const float3 general = blurTex.sample(blurSmp, huv, level(max(lod, 3.5))).rgb * 0.6;
            seenColor = mix(sky * 0.25, mix(general, sharp, same), onScreen);
            seenShare = clear * (1.0 - smoothstep(0.7, 1.0, hitAt / reach));
        }
    }
    float3 refl = mix(sky, seenColor, seenShare);
    if (puddle > 0.0)
    {
        // GeneralsX @feature Jarrod Strachan 24/12/2026 Fires, lamps and explosions in the water. Flames are no solid
        // things a ray could meet, so what counts is how close the mirrored view passes by each light.
        const int count = int(s.params.y);
        for (int i = 0; i < count; ++i)
        {
            const PFXLightGPU L = lights[i];
            const float3 to = L.posInner.xyz + float3(0.0, 0.0, L.spot.w > 0.0 ? 0.0 : 3.0) - P;
            const float along = dot(to, R);
            if (along <= 0.0 || along > 420.0)
            {
                continue;
            }
            float3 off = to - R * along;
            off.z *= 0.45; // flames are taller than wide, and waves draw every light out towards the eye
            const float size = clamp(L.posInner.w * 0.4, 1.8, 10.0) + along * 0.02;
            const float near = dot(off, off) / (size * size);
            if (near > 16.0)
            {
                continue;
            }
            const float open = (nearest > 0.0 && nearest < along * 0.85) ? 0.0 : 1.0;
            refl += L.colorOuter.rgb * ((exp(-near) + 0.12 * exp(-near * 0.22)) * 7.0 * puddle * open * smoothstep(420.0, 200.0, along));
        }
    }
    return float4(refl * share, luma(share));
}

// ---------------------------------------------------------------------------
// Volumetric smoke: explosion clouds and the columns over fires, ray-marched at half
// resolution through tiling 3D noise, lit by the sun (with self-shadowing), the sky and
// nearby fires, glowing where it is still burning.
// ---------------------------------------------------------------------------
// What a plume is like right now, worked out once for all pixels (famPlumeInfo in MetalBackend.mm).
struct PlumeInfo
{
    packed_float3 c;     // cloud centre / column base
    float R;             // cloud radius / column base radius
    float H;             // column height (0: cloud)
    packed_float2 lean;  // column: sideways drift per unit of height
    float dens;          // extinction scale
    float heat;
    float dark;
    float seed;
    float age;
    packed_float3 local; // light from nearby fires and flashes
    float erode;         // 0: whole, 1: torn into the last wisps (dissipating)
    packed_float3 tint;  // the colour of gas
    float earth;         // 0: grey smoke .. 1: the colour of the earth (dust)
    packed_float3 lo;    // the box it stays inside
    float gas;           // 1: toxin, anthrax or radiation
    packed_float3 hi;
    float nuclear;       // 1: mushroom cloud, 2: the wall of dust round it (famNuclearInfo)
};

struct PFXPlumeUniforms
{
    float4x4 invViewProj;
    float4 camPos;
    float4 sun;
    float4 sunColor;
    float4 skyColor;
    float4 wind;
    float4 params;
    float2 depthScale;
    float2 sceneSize;
    float4 plumes[192];
    float4 plumeLight[64];
    float4 windOffset;
    float4 field;
    PlumeInfo info[64];
};

static float3 plumeWorld(float2 uv, float d, constant PFXPlumeUniforms &u)
{
    const float4 p = u.invViewProj * float4(uv.x * 2.0 - 1.0, 1.0 - uv.y * 2.0, d, 1.0);
    return p.xyz / p.w;
}

// Ray against the plume's bounds: [t0, t1], or t1 < t0 when missed.
static float2 plumeBounds(constant PlumeInfo &p, float3 ro, float3 rd)
{
    const float3 lo = p.lo, hi = p.hi;
    const float3 inv = 1.0 / select(rd, float3(1e-6), abs(rd) < 1e-6);
    const float3 ta = (lo - ro) * inv, tb = (hi - ro) * inv;
    const float3 tmin = min(ta, tb), tmax = max(ta, tb);
    return float2(max(max(tmin.x, tmin.y), max(tmin.z, 0.0)), min(min(tmax.x, tmax.y), tmax.z));
}

// GeneralsX @performance Jarrod Strachan 24/12/2026 Which plumes can be seen in each square of the screen, one bit for
// each. Every pixel used to go through all of them, and most have none.
constant float PLUME_TILE = 16.0; // (pixels of the half size picture)

static float2 plumeLowSize(constant PFXPlumeUniforms &u)
{
    return floor((u.sceneSize + 1.0) * 0.5);
}

static uint2 plumesAt(float2 uv, texture2d<uint> tiles, constant PFXPlumeUniforms &u)
{
    const uint2 last = uint2(tiles.get_width(), tiles.get_height()) - 1u;
    return tiles.read(min(uint2(uv * plumeLowSize(u) / PLUME_TILE), last)).rg;
}

// The number of the next plume in a set, taken out of it. The set must not be empty.
static int nextPlume(thread uint2 &set)
{
    if (set.x != 0u)
    {
        const uint i = ctz(set.x);
        set.x &= set.x - 1u;
        return int(i);
    }
    const uint i = ctz(set.y);
    set.y &= set.y - 1u;
    return int(i) + 32;
}

fragment uint2 pfx_plume_tile_fs(PFXVaryings in [[stage_in]], constant PFXPlumeUniforms &u [[buffer(1)]])
{
    const float3 ro = u.camPos.xyz;
    // (a pixel more on every side, for what rounding does)
    const float2 lowSize = plumeLowSize(u), at = floor(in.position.xy) * PLUME_TILE;
    const float2 a = (at - 1.0) / lowSize, b = (at + PLUME_TILE + 1.0) / lowSize;
    const float3 ray[4] = { plumeWorld(a, 0.5, u) - ro, plumeWorld(float2(b.x, a.y), 0.5, u) - ro, plumeWorld(b, 0.5, u) - ro, plumeWorld(float2(a.x, b.y), 0.5, u) - ro };
    const float3 middle = ray[0] + ray[1] + ray[2] + ray[3];
    float3 side[4];
    for (int i = 0; i < 4; ++i)
    {
        side[i] = normalize(cross(ray[i], ray[(i + 1) & 3]));
        side[i] = (dot(side[i], middle) < 0.0) ? -side[i] : side[i];
    }
    uint2 set = uint2(0u);
    const int count = int(u.wind.z);
    for (int i = 0; i < count; ++i)
    {
        constant PlumeInfo &p = u.info[i];
        if (p.dens <= 0.0)
        {
            continue;
        }
        float3 lo = p.lo, hi = p.hi;
        if (p.gas > 0.0)
        {
            // Gas lies on whatever ground there is below or above it, and its vapour is seen from the side.
            lo -= float3(p.R * 0.1 + 56.0, p.R * 0.1 + 56.0, 200.0);
            hi += float3(p.R * 0.1 + 56.0, p.R * 0.1 + 56.0, 200.0);
        }
        const float3 centre = (lo + hi) * 0.5 - ro, halfSize = (hi - lo) * 0.5 + 0.5;
        bool seen = true;
        for (int k = 0; k < 4 && seen; ++k)
        {
            seen = dot(side[k], centre) + dot(abs(side[k]), halfSize) >= 0.0;
        }
        if (seen)
        {
            set[i >> 5] |= 1u << uint(i & 31);
        }
    }
    return set;
}

// The height of the ground at a point of the map.
static float plumeGround(float2 xy, texture2d<float> field, constant PFXPlumeUniforms &u)
{
    const float2 size = float2(field.get_width(), field.get_height());
    const float2 at = clamp((xy - u.field.xy) * u.field.z, float2(0.0), size - 1.001);
    const uint2 i = uint2(at);
    const float2 f = at - float2(i);
    return mix(mix(field.read(i).r, field.read(i + uint2(1, 0)).r, f.x),
               mix(field.read(i + uint2(0, 1)).r, field.read(i + uint2(1, 1)).r, f.x), f.y);
}

// 1 where what is seen there stands up from the ground (a unit, a wall, a roof), 0 where it is the
// ground or lies flat on it (a base's paving, a road).
static float plumeStanding(float3 p, texture2d<float> field, constant PFXPlumeUniforms &u)
{
    return smoothstep(1.0, 2.6, p.z - plumeGround(p.xy, field, u));
}

// GeneralsX @feature Jarrod Strachan 24/12/2026 Toxin is a spill now: a dark, wet pool on the ground with froth
// and bubbles, and thin vapour curling over it, in place of one flat glowing colour.

// How much gas there is over a point of the map (x: about 1 in the middle of a cloud), and its colour (yzw).
// Clouds that touch add up, so they make one pool with no seams.
static float4 gasOver(float2 xy, uint2 set, constant PFXPlumeUniforms &u, thread float3 &local)
{
    float sum = 0.0;
    float3 tint = float3(0.0);
    local = float3(0.0);
    while (any(set != 0u))
    {
        const int i = nextPlume(set);
        if (u.plumes[i * 3 + 1].x >= -1.5)
        {
            continue;
        }
        const float2 d = (xy - u.plumes[i * 3].xy) / (u.plumes[i * 3].w * 1.3);
        const float k = saturate(1.0 - dot(d, d) / 1.5);
        if (k <= 0.0)
        {
            continue;
        }
        const float w = k * k * u.plumes[i * 3 + 2].y;
        sum += w;
        tint += w * float3(u.plumes[i * 3 + 2].x, u.plumes[i * 3 + 1].z, u.plumes[i * 3 + 2].z);
        local += w * min(u.plumeLight[i].rgb, float3(3.0));
    }
    local /= max(sum, 1e-4);
    tint /= max(sum, 1e-4);
    // The gas shines softly on what is round it. That light, falling back on the gas itself, washed it
    // out to one bright colour: only light of another colour (fires, flashes, lamps) counts here.
    const float3 own = local / max(tint, float3(0.05));
    local = max(local - tint * min(own.r, min(own.g, own.b)), float3(0.0));
    return float4(sum, tint);
}

// The pool: rgb = its light, a = what it lets through.
static float4 toxinPool(float3 at, float3 rd, uint2 set, float pixel, float3 sunLight, float3 skyLight, texture3d<float> noise, sampler smp,
                        constant PFXPlumeUniforms &u)
{
    float3 local;
    const float4 over = gasOver(at.xy, set, u, local);
    if (over.x <= 0.02)
    {
        return float4(0.0, 0.0, 0.0, 1.0);
    }
    const float t = u.camPos.w;
    const float2 q = at.xy;
    const float broad = noise.sample(smp, float3(q / 105.0, 0.13)).r, fine = noise.sample(smp, float3(q / 41.0, 0.61 + t * 0.004)).g;
    const float grain = noise.sample(smp, float3(q / 13.0, 0.37)).g;
    const float level = over.x + (broad - 0.5) * 0.95 + (fine - 0.5) * 0.3 + (grain - 0.5) * 0.16 - 0.02;
    const float soft = 0.02 + pixel * 0.012;
    const float pool = smoothstep(0.36 - soft, 0.36 + soft, level);
    const float damp = smoothstep(0.12, 0.38, level);
    if (damp <= 0.0)
    {
        return float4(0.0, 0.0, 0.0, 1.0);
    }
    const float deep = smoothstep(0.36, 0.85, level);
    const float3 tint = over.yzw;
    const float3 dull = mix(tint, float3(dot(tint, float3(0.33))), 0.22);
    const float3 light = sunLight * max(u.sun.z, 0.0) + skyLight + local * 0.5;
    const float bright = max(max(light.r, light.g), light.b);

    // Slow swirls in a thick liquid: a pattern carried along by another one.
    const float2 push = float2(noise.sample(smp, float3(q / 70.0, t * 0.011)).r, noise.sample(smp, float3(q.yx / 70.0, 0.5 + t * 0.011)).r) - 0.5;
    const float2 m = q + push * 34.0;
    const float swirl = noise.sample(smp, float3(m / 30.0, 0.3 + t * 0.009)).g;
    const float thread1 = 1.0 - smoothstep(0.0, 0.075 + pixel * 0.02, abs(noise.sample(smp, float3(m / 46.0, 0.8 - t * 0.007)).r - 0.5));

    // Its surface leans with the swirls; the sky and the light shine in it.
    const float e = max(0.7, pixel);
    const float hx = noise.sample(smp, float3((m + float2(e, 0.0)) / 30.0, 0.3 + t * 0.009)).g - swirl;
    const float hy = noise.sample(smp, float3((m + float2(0.0, e)) / 30.0, 0.3 + t * 0.009)).g - swirl;
    float2 lean = -float2(hx, hy) / e * 1.6;

    // Bubbles rise, swell and burst.
    float skin = 0.0, rimLight = 0.0;
    const float near = 1.0 - smoothstep(0.35, 0.8, pixel);
    if (near > 0.0)
    {
        for (int g = 0; g < 2; ++g)
        {
            const float cellSize = g == 0 ? 7.0 : 4.3;
            const float2 b = q / cellSize + float(g) * 3.7;
            const float2 cell = floor(b);
            const float at1 = t / (1.7 + 1.5 * wxHash(cell + 2.3)) + wxHash(cell + 8.1);
            const float turn = fmod(floor(at1), 64.0), phase = fract(at1);
            if (wxHash(cell + turn * 1.3 + float(g) * 4.9) > 0.42)
            {
                continue;
            }
            const float2 centre = cell + 0.32 + 0.36 * float2(wxHash(cell + turn + 1.7), wxHash(cell + turn + 6.3));
            const float2 v = (b - centre) * cellSize;
            const float R = (0.35 + 0.8 * wxHash(cell + turn + 4.4)) * smoothstep(0.0, 0.55, phase) * (g == 0 ? 1.25 : 0.85);
            const float r = length(v) / max(R, 0.05);
            const float whole = 1.0 - smoothstep(0.93, 1.0, phase);
            const float inside = (1.0 - smoothstep(0.9, 1.08, r)) * whole * near;
            skin = max(skin, inside);
            rimLight = max(rimLight, inside * smoothstep(0.55, 0.95, r));
            lean = mix(lean, v / max(R, 0.05) * 0.75, inside);
        }
    }
    const float3 N = normalize(float3(lean, 1.0));
    const float cosV = saturate(dot(-rd, N));
    const float fresnel = 0.035 + 0.965 * pow(1.0 - cosV, 5.0);
    const float3 R = reflect(rd, N);
    const float shine = pow(saturate(dot(R, u.sun.xyz)), 90.0) * 5.0;
    const float glint = pow(saturate(dot(N, normalize(float3(-rd.xy, 0.0) * 0.75 + float3(0.0, 0.0, 1.0)))), 60.0);

    const float3 dark = tint * tint * 0.062 + tint * 0.004;                      // deep liquid swallows light
    const float3 thin = tint * tint * 0.15 + tint * 0.01;
    float3 body = mix(thin, dark, smoothstep(0.0, 0.7, deep) * (0.65 + 0.35 * swirl));
    const float froth = saturate(thread1 * (0.25 + 0.75 * smoothstep(0.35, 0.65, swirl))) * 0.55 +
        (smoothstep(0.36, 0.41, level) - smoothstep(0.41, 0.5, level)) * (0.35 + 0.5 * fine); // it gathers along the edge too
    body = mix(body, mix(dull * dull, float3(1.0), 0.12) * 0.3, saturate(froth) * 0.45);
    body = mix(body, dull * dull * 0.22, skin * 0.35);
    float3 lit = body * light;
    lit += skyLight * mix(float3(1.0), tint, 0.45) * (fresnel * 1.6 + 0.3 * glint) + sunLight * shine * 0.4 + (skyLight + local * 0.4) * rimLight * 0.3;
    // It glows faintly by itself: enough to be seen, and kept away from, on a dark night.
    lit += tint * (0.006 + 0.03 * thread1 * smoothstep(0.35, 0.65, swirl) + 0.015 * skin + 0.012 * (1.0 - deep)) * (0.25 + bright);
    const float cover = mix(0.6, 0.94, deep);
    const float a = pool * cover;
    // Round it the ground is only soaked.
    const float wet = damp * (1.0 - pool) * 0.5;
    const float3 stain = (dull * 0.12) * light * wet;
    return float4(lit * a + stain, (1.0 - a) * (1.0 - wet));
}

// Vapour over the pool, under whatever stands in it: rgb = its light, a = what it lets through.
// Only where the ground itself is seen, looked at through thin sheets one above the other.
static float4 gasOnGround(float3 at, float3 rd, uint2 set, float jitter, float3 sunLight, float3 skyLight, float phase,
                          texture3d<float> noise, sampler smp, constant PFXPlumeUniforms &u)
{
    const float slope = 1.0 / max(-rd.z, 0.25);
    const float t = u.camPos.w;
    const float2 blow = u.windOffset.xy * 0.35;
    float amount = 0.0;
    float3 tint = float3(0.0), local = float3(0.0);
    for (int s = 0; s < 8; ++s)
    {
        const float h = (float(s) + jitter) * 1.7; // (units above the ground)
        const float2 xy = at.xy - rd.xy * slope * h;
        float3 near;
        const float4 over = gasOver(xy, set, u, near);
        if (over.x <= 0.02)
        {
            continue;
        }
        // Torn sheets that ride the wind and curl as they go, thinner the higher they are.
        const float3 p0 = float3((xy - blow) / 78.0, h * 0.012 + t * 0.012);
        const float2 curl = float2(noise.sample(smp, p0 + float3(0.0, 0.0, 0.2)).r, noise.sample(smp, p0.yxz + float3(0.3, 0.1, 0.7)).r) - 0.5;
        const float n1 = noise.sample(smp, float3((xy - blow) / 62.0 + curl * 0.55, h * 0.02 + t * 0.017)).r;
        const float n2 = noise.sample(smp, float3((xy - blow * 1.25) / 25.0 + curl * 0.9, h * 0.03 - t * 0.021)).g;
        const float wisp = smoothstep(0.55, 0.9, n1 * 0.66 + n2 * 0.46 + 0.08 * min(over.x, 1.0));
        const float k = wisp * smoothstep(0.05, 0.6, over.x) * exp(-h * 0.11);
        amount += k;
        tint += k * over.yzw;
        local += k * near;
    }
    if (amount <= 0.0)
    {
        return float4(0.0, 0.0, 0.0, 1.0);
    }
    tint /= amount;
    local /= amount;
    const float a = 0.5 * (1.0 - exp(-0.36 * amount));
    const float3 pale = mix(tint, float3(dot(tint, float3(0.3333))), 0.5);
    const float3 light = pale * (sunLight * (phase * 0.55) + skyLight * 0.6 + local * 0.45) + tint * 0.008;
    return float4(light * a, 1.0 - a);
}

// GeneralsX @feature Jarrod Strachan 25/12/2026 A nuclear blast. The cap is a thick ring of smoke that turns over itself, up in
// the middle and down outside, closed by a dome; it draws the stem up after it. The wall is the same ring, flat on the ground
// and running outwards. Density (x) and heat (y) at a point.
static float2 nuclearSample(constant PlumeInfo &p, float3 pos, texture3d<float> noise, sampler smp, float ground, bool detail)
{
    const float3 d = pos - p.c;
    const float r = length(d.xy);
    const float2 dir = (r > 1e-3) ? d.xy / r : float2(1.0, 0.0);
    const bool wall = p.nuclear > 1.5;
    const float ring = p.lean.x, thick = p.lean.y;
    // The ring's middle is the origin; the pattern in it turns round with the smoke.
    const float2 q = wall ? float2(r - ring, (pos.z - ground) - p.tint.x * 0.25) : float2(r - ring, d.z - p.H);
    const float size = wall ? p.tint.x : thick;
    const float turn = wall ? p.tint.z : -p.tint.z;
    const float cs = cos(turn), sn = sin(turn);
    const float2 rolled = float2(q.x * cs + q.y * sn, q.y * cs - q.x * sn);
    float shape, heatShape;
    float3 at;
    if (wall)
    {
        // Steep in front, trailing away behind.
        const float across = q.x / ((q.x > 0.0) ? thick : thick * 1.6);
        const float up = q.y / p.tint.x;
        // (and all it has run over lies under a low haze, thinner towards the middle)
        const float low = (q.x < 0.0) ? 0.75 * smoothstep(0.0, 0.9, r / ring) * (1.0 - saturate((pos.z - ground) / (p.tint.x * 0.75))) - 0.12 : -1.0;
        const float front = 1.0 - sqrt(across * across + up * up);
        const float v = max(front, low);
        if (v <= -0.35)
        {
            return float2(0.0);
        }
        at = float3(dir * (ring * 0.012 + 1.0) * 1.9, 0.0) + float3(dir * rolled.x, rolled.y) / (size * 2.2);
        at = mix(at, float3(d.xy, pos.z - ground) / (size * 3.5) + p.seed, smoothstep(-0.1, 0.25, low - front)); // (it hangs where it was left)
        const float lobe = noise.sample(smp, float3(dir * (1.0 + ring * 0.006), 0.3) + p.seed).r;
        shape = smoothstep(0.0, 0.55, v + (lobe - 0.5) * 0.9);
        heatShape = shape;
    }
    else
    {
        const float lobe = noise.sample(smp, d / (thick * 5.5) + p.seed * float3(7.1, 2.3, 4.9) + float3(0.0, 0.0, -p.age * 0.03)).r - 0.5;
        const float roll = 1.0 - length(q * float2(1.0, 1.12)) / thick;
        const float3 e = float3(d.xy / (ring + thick * 0.45), (d.z - p.H - thick * 0.18) / (thick * ((d.z > p.H) ? 1.05 : 0.55)));
        const float dome = 1.0 - length(e);
        // The stem: wide at its foot, drawn thin, opening again under the cap.
        const float h = saturate(d.z / max(p.H, 1.0));
        const float stemR = p.tint.x * (0.8 + 2.4 * exp(-h * 6.0) + 1.0 * smoothstep(0.5, 1.0, h));
        const float stem = (d.z < p.H && d.z > -4.0) ? 1.0 - r / stemR : -1.0;
        const float v = max(max(roll, dome), stem);
        if (v <= -0.45)
        {
            return float2(0.0);
        }
        const bool inStem = stem > max(roll, dome);
        shape = smoothstep(0.0, inStem ? 0.7 : 0.42, v + lobe * (inStem ? 0.7 : 1.0));
        // (in the stem the smoke streams upwards; in the cap it turns)
        const float3 streaming = float3(d.xy / (thick * 1.5), (d.z - 34.0 * p.age * exp(-p.age * 0.12)) / (thick * 2.4));
        // (round the axis itself, where that would pinch it into a seam, it just hangs there)
        const float3 turning = mix(float3(d.xy, d.z - p.H), float3(dir * (ring * 0.9 + rolled.x), rolled.y), smoothstep(0.2, 0.9, r / ring)) / (thick * 1.55);
        at = (inStem ? streaming : turning) + p.seed * float3(3.1, 1.7, 5.3);
        heatShape = saturate(inStem ? 0.55 * stem * (1.0 - 0.5 * h) : 1.25 * max(roll, dome * 0.8));
        heatShape *= heatShape;
    }
    if (shape <= 0.0)
    {
        return float2(0.0);
    }
    const float4 n = noise.sample(smp, at);
    const float n2g = detail ? noise.sample(smp, at * 2.7 + float3(0.37, 0.11, 0.0)).g : 0.5;
    const float billow = n.g * 0.55 + n2g * 0.3 + n.r * 0.15;
    const float lo = 1.0 - shape * (1.0 - p.erode);
    const float dens = saturate(saturate((billow * 1.25 - lo) / max(1.0 - lo, 0.05)) * (0.6 + shape));
    // Hottest where the smoke is open: the fire shows between the billows.
    return float2(dens, p.heat * heatShape * (0.1 + 2.4 * pow(saturate(n.r * 1.5 - 0.25), 2.0)));
}

// Density (x) and heat (y) at a point.
static float2 plumeSample(constant PlumeInfo &p, float3 pos, float time, float2 wind, float2 windOff, texture3d<float> noise, sampler smp, bool detail, float ground)
{
    if (p.nuclear > 0.5)
    {
        return nuclearSample(p, pos, noise, smp, ground, detail);
    }
    float shape, uvScale, heatShape;
    float3 q;
    if (p.H <= 0.0)
    {
        float3 d = (pos - p.c) / p.R;
        if (dot(d, d) >= 2.2)
        {
            return float2(0.0);
        }
        // Big lobes: the outline bulges in and out instead of being a ball.
        const float lobe = noise.sample(smp, d * 0.3 + p.seed * float3(7.1, 2.3, 4.9) + float3(0.0, 0.0, -p.age * 0.05)).r;
        // Wind shear: the top of the cloud is carried further downwind than its base.
        const bool dust = p.H < 0.0;
        d.xy -= wind * ((dust ? 0.05 : 0.12) * min(p.age, 12.0) * d.z) / p.R;
        // Dust hugs the ground: lower than it is wide. Spray stands tall.
        const float squash = (p.gas > 0.0) ? 2.1 : (dust ? (p.earth < 0.0 ? 0.42 : 1.5) : 1.12);
        const float r = length(d * float3(1.0, 1.0, squash)) * (1.0 - (lobe - 0.5) * 1.3);
        if (r >= 1.0)
        {
            return float2(0.0);
        }
        shape = smoothstep(0.0, 0.6, 1.0 - r);
        // Billows roll upward through the cloud (the cloud carries its pattern with it).
        q = d * 0.8 + p.seed * float3(3.1, 1.7, 5.3) + float3(0.0, 0.0, -p.age * 0.12);
        if (p.gas > 0.0)
        {
            // Curls slowly within itself: two sizes of billow drifting against each other, so it
            // never slides or turns as a whole.
            const float3 g0 = d * 0.75 + p.seed * float3(3.1, 1.7, 5.3);
            const float n1 = noise.sample(smp, g0 + float3(0.021, 0.013, -0.045) * p.age).g;
            const float n2 = noise.sample(smp, g0 * 2.3 - float3(0.034, -0.027, 0.05) * p.age).g;
            const float wisp = saturate((n1 * 0.62 + n2 * 0.38 - 0.28) * 2.1);
            return float2(smoothstep(0.0, 0.3, 1.0 - r) * (0.18 + 0.82 * wisp), 0.0);
        }
        heatShape = (1.0 - r) * (1.0 - r);
    }
    else
    {
        const float h = pos.z - p.c.z;
        if (h < -2.0 || h > p.H)
        {
            return float2(0.0);
        }
        const float hn = saturate(h / p.H);
        const float2 axis = p.c.xy + p.lean * (h * h / (h + 35.0));
        // Starts as wide as the fire and spreads as it climbs (a pinched base made a funnel).
        const float rad = p.R * (1.0 + 1.2 * hn);
        const float rr = length(pos.xy - axis) / rad;
        if (rr >= 1.0)
        {
            return float2(0.0);
        }
        shape = smoothstep(1.0, 0.25, rr) * (1.0 - smoothstep(0.5, 1.0, hn)) * smoothstep(-2.0, p.R * 0.5, h) * (1.0 - 0.45 * hn);
        // The pattern rides with the smoke itself: up along the bent axis, spreading with the
        // column. (Carrying it sideways with the wind slid puffs in one side of the outline and out
        // of the other, which read as the whole column spinning like a tornado.)
        const float2 across = (pos.xy - axis) / (rad + 20.0);
        q = float3(across * 0.9, (h - 18.0 * time) / (p.R * 1.6 + 28.0)) + p.seed * float3(3.1, 1.7, 5.3);
        heatShape = exp(-max(h, 0.0) / (p.R * 0.9)) * (1.0 - rr);
    }
    const float4 n = noise.sample(smp, q);
    // Billows: rounded lumps (inverted cells) at two sizes carve the outline into cauliflower.
    // The small billows churn at their own rate, so the smoke boils instead of sliding.
    // (Where even the biggest small billow would leave nothing, there is no need to look at it.)
    const float lo = 1.0 - shape * (1.0 - p.erode);
    if ((n.g * 0.55 + (detail ? 0.3 : 0.15) + n.r * 0.15) * 1.25 <= lo)
    {
        return float2(0.0, p.heat * heatShape * (0.5 + n.r));
    }
    const float n2g = detail ? noise.sample(smp, q * 2.6 + float3(0.37, 0.11, (p.H <= 0.0) ? -p.age * 0.22 : 0.0)).g : 0.5;
    const float billow = n.g * 0.55 + n2g * 0.3 + n.r * 0.15;
    // Where the shape is thin only the biggest lumps of noise remain: cauliflower edges.
    // Dissipating smoke loses its body the same way, tearing into wisps before it fades.
    float d = saturate((billow * 1.25 - lo) / max(1.0 - lo, 0.05));
    d = saturate(d * (0.6 + shape));
    return float2(d, p.heat * heatShape * (0.5 + n.r));
}

static float3 plumeFireColour(float x)
{
    const float3 deep = float3(0.55, 0.06, 0.01), orange = float3(1.0, 0.42, 0.08), yellow = float3(1.0, 0.82, 0.5);
    return (x < 0.5) ? mix(deep, orange, x * 2.0) : mix(orange, yellow, saturate((x - 0.5) * 2.0));
}

// Depth of the visible surface: the scene, or the water where water lies in front of it.
// The game draws water as a see-through layer that writes no depth, so without this every
// lighting effect would land on the sea bed (shadows smeared and displaced, trenches showing
// through as dark canyons).
struct PFXDepthOut
{
    float depth [[depth(any)]];
    float water [[color(0)]];   // 1 where the water surface is in front of the scene
};

fragment PFXDepthOut pfx_surface_depth_fs(PFXVaryings in [[stage_in]],
                                          depth2d<float> sceneDepth [[texture(0)]],
                                          depth2d<float> waterDepth [[texture(1)]],
                                          constant uint2 &waterSize [[buffer(1)]])
{
    const uint2 p = uint2(in.position.xy);
    const float sd = sceneDepth.read(p);
    float d = sd;
    float water = 0.0;
    if (p.x < waterSize.x && p.y < waterSize.y)
    {
        const float wd = waterDepth.read(p);
        water = (wd < sd) ? 1.0 : 0.0;
        d = min(d, wd);
    }
    PFXDepthOut o;
    o.depth = d;
    o.water = water;
    return o;
}

fragment float4 pfx_plume_fs(PFXVaryings in [[stage_in]],
                             depth2d<float> sceneDepth [[texture(0)]],
                             texture3d<float> noise [[texture(1)]],
                             texture2d<float> field [[texture(2)]],
                             texture2d<uint> tiles [[texture(3)]],
                             sampler pointSmp [[sampler(0)]],
                             sampler linSmp [[sampler(1)]],
                             constant PFXPlumeUniforms &u [[buffer(1)]])
{
    constexpr sampler wrapSmp(filter::linear, address::repeat);
    const float2 uv = in.uv;
    const uint2 here = plumesAt(uv, tiles, u);
    if (all(here == 0u))
    {
        return float4(0.0, 0.0, 0.0, 1.0);
    }
    const float d = sceneDepth.sample(pointSmp, uv * u.depthScale);
    const float3 ro = u.camPos.xyz;
    const bool sky = d >= 0.999999;
    const float3 far = plumeWorld(uv, sky ? 0.9999 : d, u);
    float3 rd = far - ro;
    const float sceneDist = sky ? 1e9 : length(rd);
    rd = normalize(rd);

    // Plumes this ray passes through, nearest first: the nearest 10 (keeping whichever came
    // first in the list made volumes blink in and out where a ray crossed a long dust trail).
    const bool haveField = u.field.w > 0.5;
    const float standing = (haveField && !sky) ? plumeStanding(far, field, u) : 0.0;
    bool gas = false;
    int which[10];
    float2 seg[10];
    int n = 0;
    for (uint2 left = here; any(left != 0u);)
    {
        const int i = nextPlume(left);
        constant PlumeInfo &p = u.info[i];
        if (haveField && p.gas > 0.0)
        {
            gas = true; // drawn last, under the rest
            continue;
        }
        float2 t = plumeBounds(p, ro, rd);
        t.y = min(t.y, sceneDist);
        if (t.y <= t.x)
        {
            continue;
        }
        if (n == 10 && t.x >= seg[9].x)
        {
            continue; // further than the ten already found
        }
        int j = (n < 10) ? n++ : 9;
        while (j > 0 && seg[j - 1].x > t.x)
        {
            seg[j] = seg[j - 1];
            which[j] = which[j - 1];
            --j;
        }
        seg[j] = t;
        which[j] = i;
    }
    if (n == 0 && !gas)
    {
        return float4(0.0, 0.0, 0.0, 1.0);
    }

    const float3 L = u.sun.xyz;
    const float cosT = dot(rd, L);
    const float g = 0.45;
    const float hg = (1.0 - g * g) / pow(1.0 + g * g - 2.0 * g * cosT, 1.5);
    const float phase = 0.45 + 0.55 * hg;
    const float3 sunLight = u.sunColor.rgb * u.sun.w;
    const float3 skyLight = u.skyColor.rgb * u.sunColor.w;
    const float jitter = ign(in.position.xy + 7.13 * u.params.z);
    const int steps = int(u.params.x);
    const float time = u.camPos.w;

    float T = 1.0;
    float gasSoFar = 0.0; // depth of gas already looked through
    // What stands in a fire that burns on the ground is seen in front of its flames, not through them.
    float under[10];
    for (int i = 0; i < n; ++i)
    {
        under[i] = 0.0;
        constant PlumeInfo &p = u.info[which[i]];
        if (standing > 0.0 && p.H > 0.0 && p.heat > 0.0 && p.nuclear < 0.5 && p.c.z - plumeGround(float3(p.c).xy, field, u) < 3.0)
        {
            under[i] = standing * (1.0 - smoothstep(1.2, 1.9, length(far.xy - float3(p.c).xy) / p.R));
        }
    }
    // GeneralsX @performance Jarrod Strachan 25/12/2026 Light through the smoke is worked out where it shows. What adds
    // less than about a hundredth to the pixel takes it from the last step in the same cloud.
    float sunSeen[10];
    for (int i = 0; i < n; ++i)
    {
        sunSeen[i] = -1.0;
    }
    float3 C = float3(0.0);
    int k = 0;
    while (k < n && T > 0.02)
    {
        // Plumes whose spans overlap along the ray are one volume: marched together, their
        // densities add up and their light mixes, so crossing smoke blends with no seam.
        float g0 = seg[k].x, g1 = seg[k].y;
        int e = k + 1;
        while (e < n && seg[e].x < g1)
        {
            g1 = max(g1, seg[e].y);
            ++e;
        }
        int gs = min(steps + 6 * (e - k - 1), 32);
        for (int m = k; m < e; ++m)
        {
            gs = (u.info[which[m]].nuclear > 0.5) ? 44 : gs; // (large, with fine billows)
        }
        const float dt = (g1 - g0) / float(gs);
        for (int s = 0; s < gs && T > 0.02; ++s)
        {
            const float tt = g0 + (float(s) + jitter) * dt;
            const float3 pos = ro + rd * tt;
            float sigma = 0.0;
            float3 light = float3(0.0);
            float3 emit = float3(0.0);
            for (int m = k; m < e; ++m)
            {
                if (tt < seg[m].x || tt > seg[m].y)
                {
                    continue;
                }
                constant PlumeInfo &p = u.info[which[m]];
                const bool nuclear = p.nuclear > 0.5;
                const float ground = (p.nuclear > 1.5 && haveField) ? plumeGround(pos.xy, field, u) : p.c.z;
                const float2 dh = plumeSample(p, pos, time, u.wind.xy, u.windOffset.xy, noise, wrapSmp, true, ground);
                if (dh.x <= 0.002 && dh.y <= 0.002)
                {
                    continue;
                }
                float sm = dh.x * p.dens;
                if (under[m] > 0.0)
                {
                    sm *= 1.0 - under[m] * (1.0 - smoothstep(p.R * 0.6, p.R * 1.8, pos.z - p.c.z));
                }
                if (p.gas > 0.0)
                {
                    // However much of it there is, it never hides what stands in it or behind it.
                    sm *= exp(-3.2 * gasSoFar);
                    gasSoFar += sm * dt;
                    // Scatters light in its own colour, and glows a little by itself.
                    const float upG = saturate((pos.z - p.c.z) / p.R + 0.5);
                    const float3 pale = mix(p.tint, float3(dot(p.tint, float3(0.3333))), 0.3) * 0.85;
                    light += sm * pale * (sunLight * (phase * 0.7) + skyLight * (0.4 + 0.35 * upG) + p.local * 0.8);
                    light += sm * p.tint * (0.05 + 0.14 * dh.x);
                    sigma += sm;
                    continue;
                }
                // Light reaching this point from the sun through the plume.
                float sunT = sunSeen[m];
                if (sunT < 0.0 || T * sm * dt > 0.012)
                {
                    const float shadowStep = p.R * 0.45;
                    const float s1 = plumeSample(p, pos + L * shadowStep, time, u.wind.xy, u.windOffset.xy, noise, wrapSmp, false, ground).x;
                    const float s2 = plumeSample(p, pos + L * (shadowStep * 2.5), time, u.wind.xy, u.windOffset.xy, noise, wrapSmp, false, ground).x;
                    sunT = exp(-(s1 * 1.0 + s2 * 1.5) * shadowStep * p.dens);
                    sunSeen[m] = sunT;
                }
                const float up = (p.H > 0.0) ? saturate((pos.z - p.c.z) / p.H) : saturate((pos.z - p.c.z) / p.R * 0.5 + 0.5);
                const float3 albedo = (p.earth < 0.0) ? float3(0.88, 0.92, 0.95)
                                    : mix(float3(mix(0.75, 0.16, p.dark)),
                                          float3(0.72, 0.63, 0.50) * mix(1.0, 0.45, p.dark), p.earth);
                // Light from fires below falls off with the distance above them: a column is lit
                // where it leaves the fire (where its light was measured, about 1.5 radii up), not
                // all the way to its top (at night, with little else lighting it, the whole column
                // glowed). Clouds and dust are compact: lit through, a little less at the top.
                float localFall = 1.0 - 0.6 * up;
                if (p.H > 0.0 && !nuclear)
                {
                    const float above = max(pos.z - (p.c.z + p.R * 1.5), 0.0) / (p.R * 1.5 + 15.0);
                    localFall = 1.0 / (1.0 + above * above);
                }
                if (nuclear)
                {
                    // Its own fire lights the thin edges of the smoke more than the thick of it.
                    localFall *= 0.22 + 0.5 * (1.0 - dh.x) * (1.0 - dh.x);
                }
                light += sm * albedo * (sunLight * (sunT * phase * 1.3) + skyLight * ((0.3 + 0.45 * up) * mix(1.0, sunT, 0.45)) + p.local * localFall);
                emit += plumeFireColour(saturate(dh.y)) * (dh.y * 7.0 * u.params.w * (1.0 - under[m])) * max(sm, 0.02 * dh.y);
                sigma += sm;
            }
            if (sigma <= 0.0 && emit.x <= 0.0)
            {
                continue;
            }
            const float a = 1.0 - exp(-sigma * dt);
            C += T * a * (light / max(sigma, 1e-6)) + T * emit * dt;
            T *= 1.0 - a;
        }
        k = e;
    }
    if (gas && standing < 1.0 && !sky)
    {
        const float4 low = gasOnGround(far, rd, here, jitter, sunLight, skyLight, phase, noise, wrapSmp, u);
        C += low.rgb * (T * (1.0 - standing));
        T *= mix(low.a, 1.0, standing);
    }
    return float4(C, T);
}

// Joint-bilateral upsample of the smoke to full resolution (no halos around nearer objects).
fragment float4 pfx_plume_up_fs(PFXVaryings in [[stage_in]],
                                depth2d<float> sceneDepth [[texture(0)]],
                                texture2d<float> low [[texture(1)]],
                                texture2d<float> cover [[texture(2)]],
                                texture2d<float> field [[texture(3)]],
                                texture3d<float> noise [[texture(4)]],
                                texture2d<uint> tiles [[texture(5)]],
                                sampler pointSmp [[sampler(0)]],
                                sampler linSmp [[sampler(1)]],
                                constant PFXPlumeUniforms &u [[buffer(1)]])
{
    constexpr sampler wrapSmp(filter::linear, address::repeat);
    const float2 pix = floor(in.position.xy);
    const float2 uv = (pix + 0.5) / u.sceneSize;
    const float scale = u.params.y;
    const float2 lowPos = (pix + 0.5) / scale - 0.5;
    const int2 base = int2(floor(lowPos));
    const int2 lowMax = int2(low.get_width(), low.get_height()) - 1;
    float4 near[4];
    bool clear = true;
    for (int k = 0; k < 4; ++k)
    {
        near[k] = low.read(uint2(clamp(base + int2(k & 1, k >> 1), int2(0), lowMax)));
        clear = clear && all(near[k] == float4(0.0, 0.0, 0.0, 1.0));
    }
    const uint2 set = plumesAt(uv, tiles, u);
    if (clear && (u.wind.w <= 0.5 || all(set == 0u)))
    {
        return float4(0.0, 0.0, 0.0, 1.0); // (as most of the screen is)
    }
    const float d = sceneDepth.sample(pointSmp, uv * u.depthScale);
    const float3 here = plumeWorld(uv, d, u);
    const float dist = (d >= 0.999999) ? 1e6 : length(here - u.camPos.xyz);
    // (gas and fire stop at the feet of what stands in them: not smeared over the edge)
    const bool haveField = u.field.w > 0.5;
    const float standing = (haveField && d < 0.999999) ? plumeStanding(here, field, u) : 0.0;
    const float2 f = lowPos - float2(base);
    float4 sum = float4(0.0);
    float wsum = 0.0;
    const float tol = max(dist * 0.03, 0.5);
    for (int k = 0; k < 4; ++k)
    {
        const int2 o2 = int2(k & 1, k >> 1);
        const int2 lp = clamp(base + o2, int2(0), lowMax);
        const float2 luv = (float2(lp) + 0.5) * scale / u.sceneSize;
        const float ld = sceneDepth.sample(pointSmp, luv * u.depthScale);
        const float3 there = plumeWorld(luv, ld, u);
        const float ldist = (ld >= 0.999999) ? 1e6 : length(there - u.camPos.xyz);
        const float wb = ((o2.x != 0) ? f.x : 1.0 - f.x) * ((o2.y != 0) ? f.y : 1.0 - f.y);
        float w = (wb + 1e-3) * exp(-abs(ldist - dist) / tol);
        if (haveField && ld < 0.999999)
        {
            w *= exp(-6.0 * abs(plumeStanding(there, field, u) - standing));
        }
        sum += near[k] * w;
        wsum += w;
    }
    float4 pl = (wsum > 1e-5) ? sum / wsum : float4(0.0, 0.0, 0.0, 1.0);
    // Where the game's own smoke sprites are, they sit in front: the volume shows only through
    // what they leave uncovered. (With no sprites the 1x1 white placeholder is bound: skip.)
    if (cover.get_width() > 1u)
    {
        // Smoke sprites are mostly faint (a 0.2..0.4): together they hide what is behind them.
        const float c = 1.0 - pow(1.0 - saturate(cover.sample(linSmp, uv).a), 3.0);
        pl = float4(pl.rgb * (1.0 - c), mix(pl.a, 1.0, c));
    }
    if (haveField && u.wind.w > 0.5 && standing < 1.0 && d < 0.999999)
    {
        // (at full size, for its edge and its shine are sharp)
        const float4 pool = toxinPool(here, normalize(here - u.camPos.xyz), set, dist / u.sceneSize.y, u.sunColor.rgb * u.sun.w, u.skyColor.rgb * u.sunColor.w, noise, wrapSmp, u);
        pl.rgb += pl.a * pool.rgb * (1.0 - standing);
        pl.a *= mix(pool.a, 1.0, standing);
    }
    return pl;
}

// ---------------------------------------------------------------------------
// Sparks, embers, glowing debris and fireballs from recent explosions. Every particle is
// animated from its explosion's age and seed (no state on the GPU), drawn additively into a
// linear HDR target, hidden where the scene is nearer.
// ---------------------------------------------------------------------------
struct PFXSparkUniforms
{
    float4x4 viewProj;
    float4 camPos;
    float4 camRight;
    float4 camUp;
    float4 params;
    float4 wind;
    float4 depthParams;
    float2 depthScale;
    float2 texel;
    float4 sun;
    float4 sunColor;
    float4 dirt;
};

static float sparkLinear(float d, constant PFXSparkUniforms &u)
{
    // d = (z*_33 + _43) / (z*_34 + _44)  ->  z = (_43 - d*_44) / (d*_34 - _33); return clip.w
    const float a = u.depthParams.x, b = u.depthParams.y, c = u.depthParams.z, e = u.depthParams.w;
    const float den = d * c - a;
    const float z = (b - d * e) / ((abs(den) > 1e-9) ? den : -1e-9);
    return z * c + e;
}

struct PFXExplosionGPU
{
    float4 posReach;
    float4 ageSeed;
};

struct SparkOut
{
    float4 position [[position]];
    float2 corner;
    float4 color;
    float kind;      // 0 fireball, 1 spark, 2 ember, 3 debris, 4 clod of earth
    float age01;
    float seed;
    float size;      // world radius (fireball: soft meeting with the ground; clod: spin)
    float3 toEye;    // clod: towards the camera (its rounded side faces it)
};

static float sparkHash(float n) { return fract(sin(n * 12.9898 + 4.1414) * 43758.5453); }

// A ballistic path that bounces once on the ground (z = ground) and then slides to rest.
static float3 sparkPath(float3 p0, float3 v, float g, float ground, float t, thread float3 &vel)
{
    const float dz = max(p0.z - ground, 0.0);
    const float tb = (v.z + sqrt(v.z * v.z + 2.0 * g * dz)) / g;
    if (t < tb)
    {
        vel = float3(v.xy, v.z - g * t);
        return p0 + float3(v.xy * t, v.z * t - 0.5 * g * t * t);
    }
    const float3 pb = float3(p0.xy + v.xy * tb, ground);
    const float3 vb = float3(v.xy * 0.45, abs(v.z - g * tb) * 0.3);
    const float t2 = t - tb;
    const float tb2 = 2.0 * vb.z / g;
    if (t2 > tb2)
    {
        vel = float3(0.0);
        return float3(pb.xy + vb.xy * tb2, ground + 0.2);
    }
    vel = float3(vb.xy, vb.z - g * t2);
    return pb + float3(vb.xy * t2, vb.z * t2 - 0.5 * g * t2 * t2);
}

vertex SparkOut spark_vs(uint vid [[vertex_id]], uint iid [[instance_id]],
                         constant PFXSparkUniforms &u [[buffer(0)]],
                         constant PFXExplosionGPU *ex [[buffer(1)]])
{
    const float2 corners[6] = { float2(-1, -1), float2(1, -1), float2(1, 1), float2(-1, -1), float2(1, 1), float2(-1, 1) };
    const float2 c = corners[vid];
    SparkOut o;
    o.position = float4(0.0, 0.0, 2.0, 1.0); // clipped unless set below
    o.corner = c;
    o.color = float4(0.0);
    o.kind = 0.0;
    o.age01 = 1.0;
    o.seed = 0.0;
    o.size = 1.0;
    o.toEye = float3(0.0, 0.0, 1.0);
    const uint e = iid / 128u;
    const uint k = iid % 128u;
    const float3 p0 = ex[e].posReach.xyz;
    const float R = ex[e].posReach.w;
    const float age = ex[e].ageSeed.x;
    const float seed = ex[e].ageSeed.y * 1000.0 + float(k) * 7.31;
    const float ground = ex[e].ageSeed.z;
    const float sz = clamp(R / 80.0, 0.5, 2.0);
    const float h1 = sparkHash(seed), h2 = sparkHash(seed + 1.7), h3 = sparkHash(seed + 3.1), h4 = sparkHash(seed + 5.3);
    const float3 V = normalize(p0 - u.camPos.xyz);
    float3 worldPos;
    float3 offset;
    if (k >= 96u)
    {
        // Clods of earth thrown up by a ground blast: dark, sunlit lumps that arc out, bounce
        // once, roll to a stop and settle into the ground.
        // In water (negative): drops of spray that fly up and fall back in.
        const bool water = ex[e].ageSeed.w < 0.0;
        const float amount = water ? -ex[e].ageSeed.w * u.dirt.y : ex[e].ageSeed.w * u.dirt.x;
        if (amount <= 0.0 || float(k - 96u) >= 32.0 * min(amount, 1.0))
        {
            return o;
        }
        if (water)
        {
            const float az = h2 * 6.2831853;
            const float el = mix(1.1, 1.5, h3);
            const float speed = (35.0 + 70.0 * h4 * h4) * sz;
            const float3 v0 = float3(cos(el) * cos(az), cos(el) * sin(az), sin(el)) * speed;
            const float3 start = p0 + float3(cos(az), sin(az), 0.0) * (R * 0.05 * h3);
            const float g = 240.0;
            const float drop = max(start.z - ground, 0.0);
            const float tHit = (v0.z + sqrt(v0.z * v0.z + 2.0 * g * drop)) / g;
            if (age >= tHit)
            {
                return o;
            }
            worldPos = start + v0 * age + float3(0.0, 0.0, -0.5 * g * age * age);
            const float rad = (0.5 + 1.3 * h1 * h1) * sz;
            offset = (u.camRight.xyz * c.x + u.camUp.xyz * c.y) * rad;
            o.toEye = normalize(u.camPos.xyz - worldPos);
            o.color = float4(0.86, 0.9, 0.94, 0.85 * (1.0 - smoothstep(0.8, 1.0, age / tHit)));
            o.kind = 4.0;
            o.age01 = age / tHit;
            o.seed = h4;
            o.size = 0.0;
            o.position = u.viewProj * float4(worldPos + offset, 1.0);
            return o;
        }
        const float life = 2.4 + 1.4 * h1;
        const float a = age / life;
        if (a >= 1.0)
        {
            return o;
        }
        const float az = h2 * 6.2831853;
        const float el = mix(0.8, 1.45, h3);
        const float speed = (40.0 + 75.0 * h4 * h4) * sz;
        const float3 start = p0 + float3(cos(az), sin(az), 0.0) * (R * 0.06 * h3);
        float3 vel;
        const float3 pos = sparkPath(start, float3(cos(el) * cos(az), cos(el) * sin(az), sin(el)) * speed, 240.0, ground, age, vel);
        const float rad = (1.0 + 2.6 * h1 * h1 * h4) * sz * (1.0 - 0.6 * smoothstep(0.7, 1.0, a));
        worldPos = pos + float3(0.0, 0.0, rad * 0.6 - rad * 1.2 * smoothstep(0.75, 1.0, a));
        offset = (u.camRight.xyz * c.x + u.camUp.xyz * c.y) * rad;
        o.toEye = normalize(u.camPos.xyz - worldPos);
        const float3 soil = mix(float3(0.26, 0.20, 0.14), float3(0.44, 0.36, 0.26), sparkHash(seed + 9.1));
        o.color = float4(soil, 1.0 - smoothstep(0.85, 1.0, a));
        o.kind = 4.0;
        o.age01 = a;
        o.seed = h4;
        o.size = (h2 - 0.5) * 14.0 * (length(vel) > 0.1 ? 1.0 : 0.0) * age; // tumbling in flight
        o.position = u.viewProj * float4(worldPos + offset, 1.0);
        return o;
    }
    if (k == 0u)
    {
        if (u.params.w <= 0.0)
        {
            return o;
        }
        const float life = 0.5 + 0.25 * saturate(R / 150.0);
        const float a = age / life;
        if (a >= 1.0)
        {
            return o;
        }
        const float rad = (8.0 + R * 0.3) * (0.35 + 0.65 * (1.0 - (1.0 - a) * (1.0 - a)));
        worldPos = p0 + float3(0.0, 0.0, rad * (0.4 + 0.5 * a));
        offset = (u.camRight.xyz * c.x + u.camUp.xyz * c.y) * rad * 1.25;
        o.size = rad;
        o.kind = 0.0;
        o.age01 = a;
        o.color = float4(1.0, 1.0, 1.0, u.params.y);
    }
    else
    {
        if (u.params.z <= 0.0)
        {
            return o;
        }
        if (k < 48u)
        {
            // Sparks: fast, bright, streaked along their flight, bounce once.
            const float life = (0.45 + 0.8 * h1) * sqrt(sz);
            const float a = age / life;
            if (a >= 1.0)
            {
                return o;
            }
            const float az = h2 * 6.2831853;
            const float el = mix(0.25, 1.35, h3);
            const float speed = (60.0 + 110.0 * h4) * sz;
            float3 vel;
            const float3 head = sparkPath(p0, float3(cos(el) * cos(az), cos(el) * sin(az), sin(el)) * speed, 220.0, ground, age, vel);
            float3 axis = -vel * 0.035;
            if (length(axis) < 0.6)
            {
                axis = normalize(axis + float3(0.0, 0.0, -1e-3)) * 0.6;
            }
            float3 side = cross(axis, V);
            side = (length(side) > 1e-4) ? normalize(side) : u.camRight.xyz;
            worldPos = head + axis * (0.5 - 0.5 * c.y);
            offset = side * (c.x * 0.35 * sz);
            const float heat = 1.0 - a;
            o.color = float4(mix(float3(1.0, 0.25, 0.04), float3(1.0, 0.78, 0.4), heat) * (6.0 * heat * heat + 0.3), u.params.x);
            o.kind = 1.0;
            o.age01 = a;
        }
        else if (k < 72u)
        {
            // Embers: drift up and away on the wind, flickering, for several seconds.
            const float delay = 0.15 + 0.3 * h4;
            const float life = 2.5 + 3.0 * h1;
            const float t = age - delay;
            if (t < 0.0 || t > life)
            {
                return o;
            }
            const float a = t / life;
            const float ang = h2 * 6.2831853;
            const float3 start = p0 + float3(cos(ang), sin(ang), 0.2) * (R * 0.35 * sqrt(h3));
            worldPos = start + float3(u.wind.xy * 0.5, 14.0 + 10.0 * h3) * t +
                float3(sin(t * 1.7 + h4 * 6.0), cos(t * 1.3 + h1 * 6.0), 0.0) * 3.0;
            offset = (u.camRight.xyz * c.x + u.camUp.xyz * c.y) * (0.35 * sz);
            const float flicker = 0.6 + 0.4 * sin(t * 23.0 + h2 * 40.0);
            o.color = float4(float3(1.0, 0.35, 0.06) * (2.2 * flicker * pow(1.0 - a, 1.5)), u.params.x);
            o.kind = 2.0;
            o.age01 = a;
        }
        else
        {
            // Glowing debris: slower chunks that arc, bounce and cool.
            const float life = 1.2 + 1.0 * h1;
            const float a = age / life;
            if (a >= 1.0)
            {
                return o;
            }
            const float az = h2 * 6.2831853;
            const float el = mix(0.6, 1.4, h3);
            const float speed = (35.0 + 60.0 * h4) * sz;
            float3 vel;
            worldPos = sparkPath(p0, float3(cos(el) * cos(az), cos(el) * sin(az), sin(el)) * speed, 200.0, ground, age, vel);
            offset = (u.camRight.xyz * c.x + u.camUp.xyz * c.y) * (0.55 * sz);
            o.color = float4(float3(1.0, 0.4, 0.08) * (3.5 * (1.0 - a) * (1.0 - a) + 0.05), u.params.x);
            o.kind = 3.0;
            o.age01 = a;
        }
    }
    o.seed = ex[e].ageSeed.y;
    o.position = u.viewProj * float4(worldPos + offset, 1.0);
    return o;
}

// ---------------------------------------------------------------------------
// Laser and energy beams: a strip along the beam facing the camera (even instances), and a
// flare where it ends (odd ones).
// ---------------------------------------------------------------------------
struct PFXBeamGPU
{
    float4 startWidth;
    float4 endArc;
    float4 color;
    float4 misc;
};

struct BeamOut
{
    float4 position [[position]];
    float2 at;                       // strip: x across (-1..1), y = distance along; flare: its corner
    float4 color [[flat]];
    float4 shape [[flat]];           // half width of the strip, half width of the core, length, seed
    float2 more [[flat]];            // time, 1 for the flare
};

static float3 beamPoint(PFXBeamGPU b, float t)
{
    return mix(b.startWidth.xyz, b.endArc.xyz, t) + float3(0.0, 0.0, b.endArc.w * cos((t - 0.5) * 3.14159265));
}

vertex BeamOut beam_vs(uint vid [[vertex_id]], uint iid [[instance_id]],
                       constant PFXSparkUniforms &u [[buffer(0)]],
                       constant PFXBeamGPU *beams [[buffer(1)]])
{
    const float2 corners[6] = { float2(-1, 0), float2(1, 0), float2(1, 1), float2(-1, 0), float2(1, 1), float2(-1, 1) };
    const PFXBeamGPU b = beams[iid / 2u];
    const float2 c = corners[vid % 6u];
    const float w = clamp(b.startWidth.w, 0.3, 30.0);
    const float core = max(w * 0.17, 0.26), glow = w * 1.7 + 5.0;
    const float len = max(length(b.endArc.xyz - b.startWidth.xyz), 0.01);
    BeamOut o;
    o.color = b.color;
    o.shape = float4(glow, core, len, b.misc.x);
    o.more = float2(b.misc.y, float(iid & 1u));
    float3 pos;
    if ((iid & 1u) == 0u)
    {
        const float t = (float(vid / 6u) + c.y) / 16.0;
        pos = beamPoint(b, t);
        const float3 along = beamPoint(b, min(t + 0.03, 1.0)) - beamPoint(b, max(t - 0.03, 0.0));
        float3 side = cross(along, pos - u.camPos.xyz);
        side = (length(side) > 1e-4) ? normalize(side) : u.camRight.xyz;
        pos += side * (c.x * glow);
        o.at = float2(c.x, t * len);
    }
    else
    {
        if (vid >= 6u)
        {
            o.position = float4(0.0, 0.0, 2.0, 1.0);
            o.at = float2(0.0);
            return o;
        }
        const float2 q = float2(c.x, c.y * 2.0 - 1.0);
        // (a little towards the camera, so the surface it hits does not cut it in half)
        pos = b.endArc.xyz + normalize(u.camPos.xyz - b.endArc.xyz) * (glow * 0.5) + (u.camRight.xyz * q.x + u.camUp.xyz * q.y) * (glow * 1.9);
        o.at = q;
    }
    o.position = u.viewProj * float4(pos, 1.0);
    return o;
}

// An arc wandering round the beam: jumps to a new path about ten times a second, easing over.
static float beamArc(float x, float s, float time, float seed, float reach, float thin)
{
    const float k = time * 11.0 + seed * 13.0;
    const float k0 = floor(k), f = smoothstep(0.0, 1.0, k - k0);
    const float2 a = float2(s * 0.16, seed * 71.0 + k0 * 5.3), b = float2(s * 0.16, seed * 71.0 + (k0 + 1.0) * 5.3);
    const float path = mix(wxNoise(a) + 0.35 * wxNoise(a * float2(3.7, 1.0) + 9.1), wxNoise(b) + 0.35 * wxNoise(b * float2(3.7, 1.0) + 9.1), f) - 0.675;
    const float d = (x - path * 1.7 * reach) / thin;
    return exp(-d * d);
}

fragment float4 beam_fs(BeamOut in [[stage_in]],
                        depth2d<float> sceneDepth [[texture(0)]],
                        sampler pointSmp [[sampler(0)]],
                        constant PFXSparkUniforms &u [[buffer(0)]])
{
    const float sd = sceneDepth.sample(pointSmp, in.position.xy * u.texel * u.depthScale);
    if (in.position.z > sd + 1e-5)
    {
        discard_fragment(); // behind the scene
    }
    const float glow = in.shape.x, core = in.shape.y, len = in.shape.z, seed = in.shape.w, time = in.more.x;
    const float3 hue = in.color.rgb, hot = mix(hue, float3(1.0), 0.72);
    const float soft = saturate((sparkLinear(sd, u) - sparkLinear(in.position.z, u)) / max(glow * 0.4, 0.5));
    float3 col;
    if (in.more.y > 0.5)
    {
        const float r = length(in.at);
        const float ang = atan2(in.at.y, in.at.x);
        const float rays = 0.55 + 0.9 * wxNoise(float2(ang * 2.6 + seed * 31.0, time * 9.0));
        const float body = max(1.0 - r, 0.0);
        col = hot * (3.2 * pow(body, 7.0)) + hue * (0.9 * body * body * body * rays);
        return float4(col * soft * in.color.w, 0.0);
    }
    const float x = in.at.x * glow, s = in.at.y;
    // Energy runs along it towards the target.
    const float run = 0.72 + 0.56 * wxNoise(float2(s * 0.11 - time * 9.0, seed * 17.0));
    const float ends = smoothstep(0.0, min(core * 2.0, len * 0.2) + 1e-3, s) * smoothstep(0.0, min(core * 2.0, len * 0.2) + 1e-3, len - s);
    const float c = x / core;
    const float away = max(1.0 - abs(in.at.x), 0.0);
    col = hot * (3.4 * exp(-c * c) * (0.75 + 0.25 * run));
    col += hue * ((1.5 * exp(-c * c * 0.12) + 0.5 * away * away * away) * run);
    const float reach = glow * 0.62, thin = max(core * 0.4, 0.2);
    const float arcs = beamArc(x, s, time, seed, reach, thin) + beamArc(x, s, time, seed + 0.37, reach, thin);
    col += mix(hue, float3(1.0), 0.45) * (2.4 * arcs * smoothstep(0.0, 0.25, away));
    return float4(col * ends * mix(soft, 1.0, saturate(1.0 - abs(c))) * in.color.w, 0.0);
}

fragment float4 spark_fs(SparkOut in [[stage_in]],
                         depth2d<float> sceneDepth [[texture(0)]],
                         sampler pointSmp [[sampler(0)]],
                         constant PFXSparkUniforms &u [[buffer(0)]])
{
    const float sd = sceneDepth.sample(pointSmp, in.position.xy * u.texel * u.depthScale);
    if (in.position.z > sd + 1e-5)
    {
        discard_fragment(); // behind the scene
    }
    // Fade where the particle meets the ground or a wall instead of cutting into it.
    const float gap = sparkLinear(sd, u) - sparkLinear(in.position.z, u);
    const float2 c = in.corner;
    if (in.kind > 3.5)
    {
        // Clod of earth: a lumpy, solid ball lit by the sun and the sky (hides what is behind).
        const float r = length(c);
        const float ang = atan2(c.y, c.x) + in.size;
        const float edge = 0.78 + 0.12 * sin(ang * 3.0 + in.seed * 20.0) + 0.08 * sin(ang * 5.0 + in.seed * 41.0);
        if (r >= edge)
        {
            discard_fragment();
        }
        const float2 q = c / edge;
        const float z = sqrt(saturate(1.0 - dot(q, q)));
        const float3 n = normalize(u.camRight.xyz * q.x + u.camUp.xyz * q.y + in.toEye * z);
        const float diff = saturate(dot(n, u.sun.xyz));
        const float3 lit = u.sunColor.rgb * (u.sun.w * diff * 1.1) + float3(0.85, 0.9, 1.0) * (u.sunColor.w * (0.45 + 0.25 * n.z));
        const float grain = 0.8 + 0.4 * sparkHash(floor(q.x * 3.0) + floor(q.y * 3.0) * 7.0 + in.seed * 91.0);
        return float4(in.color.rgb * grain * lit * in.color.a, in.color.a);
    }
    float3 col;
    if (in.kind < 0.5)
    {
        // Fireball: a turbulent ball, white-hot at the core, orange and then deep red outside,
        // cooling as it grows.
        const float r = length(c);
        if (r >= 1.0)
        {
            discard_fragment();
        }
        const float a = in.age01;
        // Billowing: the noise is warped by a second, slower layer and rolls outwards.
        const float2 q = c * (1.8 + 0.6 * a) + float2(in.seed * 37.0, in.seed * 11.0);
        const float2 warp = float2(wxFbm(q * 0.7 + float2(0.0, -a * 0.9)), wxFbm(q * 0.7 + float2(5.2, 1.3 - a * 0.9))) - 0.5;
        const float n = saturate((wxFbm(q * 1.4 + warp * 1.6 + float2(0.0, -a * 2.2)) - 0.5) * 2.4 + 0.5);
        // Lumpy outline: a few big lobes around the rim plus the fine billows.
        const float ang = atan2(c.y, c.x);
        const float lobes = wxNoise(float2(ang * 1.6 + in.seed * 50.0, a * 1.5)) - 0.5;
        const float edge = r * (0.92 + 0.5 * (0.5 - n) + 0.35 * lobes);
        const float density = smoothstep(0.98, 0.45, edge) * smoothstep(1.0, 0.82, r) *
            saturate(gap / max(in.size * 0.45, 1.0)) * (0.55 + 0.45 * n);
        const float temp = saturate((1.0 - a * 1.15) * (1.35 - edge * 1.1) + (n - 0.5) * 0.8);
        const float3 ramp = (temp > 0.6) ? mix(float3(1.0, 0.5, 0.12), float3(1.0, 0.9, 0.65), (temp - 0.6) / 0.4)
                                         : mix(float3(0.3, 0.04, 0.01), float3(1.0, 0.5, 0.12), temp / 0.6);
        col = ramp * density * (5.5 * pow(1.0 - a, 1.6));
    }
    else if (in.kind < 1.5)
    {
        // Spark streak: bright core across, fading towards the tail.
        const float across = 1.0 - c.x * c.x;
        col = in.color.rgb * across * (0.35 + 0.65 * (0.5 + 0.5 * c.y));
    }
    else
    {
        const float r2 = dot(c, c);
        if (r2 >= 1.0)
        {
            discard_fragment();
        }
        col = in.color.rgb * (1.0 - r2) * (1.0 - r2);
    }
    return float4(col * in.color.a, 0.0);
}

// ---------------------------------------------------------------------------
// Puffs of flame and smoke left behind by burning pieces: colour over what is behind (premultiplied).
// ---------------------------------------------------------------------------
struct PFXPuffGPU
{
    float4 posRadius;
    float4 misc;
};

struct PuffOut
{
    float4 position [[position]];
    float2 corner;
    float4 misc [[flat]];
    float radius [[flat]];
};

vertex PuffOut puff_vs(uint vid [[vertex_id]], uint iid [[instance_id]],
                       constant PFXSparkUniforms &u [[buffer(0)]],
                       constant PFXPuffGPU *puffs [[buffer(1)]])
{
    const float2 corners[6] = { float2(-1, -1), float2(1, -1), float2(1, 1), float2(-1, -1), float2(1, 1), float2(-1, 1) };
    const PFXPuffGPU p = puffs[iid];
    PuffOut o;
    o.corner = corners[vid];
    o.misc = p.misc;
    o.radius = p.posRadius.w;
    o.position = u.viewProj * float4(p.posRadius.xyz + (u.camRight.xyz * o.corner.x + u.camUp.xyz * o.corner.y) * p.posRadius.w, 1.0);
    return o;
}

fragment float4 puff_fs(PuffOut in [[stage_in]],
                        depth2d<float> sceneDepth [[texture(0)]],
                        sampler pointSmp [[sampler(0)]],
                        constant PFXSparkUniforms &u [[buffer(0)]])
{
    const float r = length(in.corner);
    const float sd = sceneDepth.sample(pointSmp, in.position.xy * u.texel * u.depthScale);
    if (r >= 1.0 || in.position.z > sd + 1e-5)
    {
        discard_fragment();
    }
    const float soft = saturate((sparkLinear(sd, u) - sparkLinear(in.position.z, u)) / max(in.radius * 0.6, 0.3));
    const float seed = in.misc.z, age = in.misc.w;
    // It billows, and slowly turns as it goes.
    const float a = (seed - 0.5) * 2.0 * age, cs = cos(a), sn = sin(a);
    const float2 q = float2(in.corner.x * cs - in.corner.y * sn, in.corner.x * sn + in.corner.y * cs) * 1.5 + float2(seed * 37.0, seed * 91.0);
    const float n = wxFbm(q + float2(0.0, -age * 1.1));
    const float body = smoothstep(1.0, 0.25, r + (0.5 - n) * 0.9) * smoothstep(1.0, 0.8, r) * soft;
    const float3 day = u.sunColor.rgb * (u.sun.w * (0.55 + 0.45 * in.corner.y * saturate(u.sun.z))) + float3(0.85, 0.92, 1.0) * u.sunColor.w;
    const float cover = saturate(body * in.misc.y);
    float3 col = day * mix(0.05, 0.13, n) * cover;
    const float heat = saturate(in.misc.x * (1.35 - r) + (n - 0.5) * 0.6);
    const float3 ramp = heat > 0.6 ? mix(float3(1.0, 0.5, 0.12), float3(1.0, 0.88, 0.6), (heat - 0.6) / 0.4) : mix(float3(0.3, 0.04, 0.01), float3(1.0, 0.5, 0.12), heat / 0.6);
    col += ramp * (body * in.misc.x * 2.6);
    return float4(col, cover);
}

static float3 atmosWorldPos(float2 uv, float d, constant PFXAtmosUniforms &a)
{
    const float4 p = a.invViewProj * float4(uv.x * 2.0 - 1.0, 1.0 - uv.y * 2.0, d, 1.0);
    return p.xyz / p.w;
}

// Sunlight scattered by the air between the camera and the ground: marched over the last
// stretch of each view ray (where buildings and units cast their shadows into the air).
// Output: r = scattered light, g = distance (for the depth-aware blur).
fragment float4 pfx_shafts_fs(PFXVaryings in [[stage_in]],
                              depth2d<float> sceneDepth [[texture(0)]],
                              depth2d<float> shadowMap [[texture(1)]],
                              sampler pointSmp [[sampler(0)]],
                              constant PFXAtmosUniforms &a [[buffer(1)]]
#if FAM_RT
                              , instance_acceleration_structure accel [[buffer(2)]]
#endif
                              )
{
    const float2 uv = (floor(in.position.xy) * a.params.w + 0.5 * a.params.w) / a.sceneSize;
    const float d = sceneDepth.sample(pointSmp, uv * a.depthScale);
    const float3 cam = a.camPos.xyz;
    float3 wp = atmosWorldPos(uv, min(d, 0.9999), a);
    float3 v = wp - cam;
    float dist = length(v);
    v /= max(dist, 1e-3);
    const float span = min(dist, a.params.y);
    const int steps = int(a.params.x);
    const float jitter = ign(in.position.xy + 5.588238 * a.camPos.w);
#if FAM_RT
    intersector<instancing> isect;
    isect.assume_geometry_type(geometry_type::triangle);
    isect.force_opacity(forced_opacity::opaque);
    isect.accept_any_intersection(true);
#endif
    constexpr sampler cmp(coord::normalized, filter::linear, address::clamp_to_edge, compare_func::less_equal);
    float lit = 0.0;
    for (int i = 0; i < steps; ++i)
    {
        const float t = (float(i) + jitter) / float(steps);
        const float3 p = wp - v * (span * t);
        float vis = 1.0;
#if FAM_RT
        ray r(p, a.sun.xyz, 0.05, 600.0);
        vis = (isect.intersect(r, accel).type == intersection_type::none) ? 1.0 : 0.0;
#else
        const float4 lc = a.lightViewProj * float4(p, 1.0);
        const float2 luv = float2(lc.x * 0.5 + 0.5, 0.5 - lc.y * 0.5);
        if (all(luv > 0.0) && all(luv < 1.0) && lc.z < 1.0)
        {
            vis = shadowMap.sample_compare(cmp, luv, lc.z - a.extra.y);
        }
#endif
        lit += vis;
    }
    // Forward-scattering air (Henyey-Greenstein, g = 0.3): strongest looking towards the sun.
    // Relative to typical open air (mostly sunlit), so shadowed air reads as darker streaks
    // and sunlit gaps as slightly brighter, without a veil over the whole view.
    const float g = 0.3;
    const float cosT = dot(v, a.sun.xyz);
    const float phase = (1.0 - g * g) / pow(max(1.0 + g * g - 2.0 * g * cosT, 1e-3), 1.5) * 0.5;
    const float amount = (lit / float(max(steps, 1)) - 0.95) * (span / max(a.params.y, 1.0)) * phase;
    return float4(amount, (d >= 0.999999) ? -1.0 : dist, 0.0, 1.0);
}

// Distance haze plus the light shafts: rgb = scattered light, a = share of the surface hidden or dimmed.
fragment float4 pfx_atmos_fs(PFXVaryings in [[stage_in]],
                             depth2d<float> sceneDepth [[texture(0)]],
                             texture2d<float> shafts [[texture(1)]],
                             texture2d<float> skyTex [[texture(2)]],
                             sampler pointSmp [[sampler(0)]],
                             sampler linSmp [[sampler(1)]],
                             constant PFXAtmosUniforms &a [[buffer(1)]])
{
    const float d = sceneDepth.sample(pointSmp, in.uv * a.depthScale);
    if (d >= 0.999999 && a.sky.x > 0.0)
    {
        // Nothing drawn here: above the horizon it is the dynamic sky (below it, the void
        // beyond the map's edge stays as the game draws it).
        const float3 dir = normalize(atmosWorldPos(in.uv, 0.999, a) - a.camPos.xyz);
        const float f = smoothstep(-0.01, 0.03, dir.z);
        if (f <= 0.0)
        {
            return float4(0.0);
        }
        const float3 sk = famSky(dir, a.sun.xyz, a.sky, a.sky2, skyTex);
        return float4(sk * f, f);
    }
    float3 inscatter = float3(0.0);
    float hidden = 0.0;
    if (a.haze.w > 0.0 && d < 0.999999)
    {
        // Scale by the distance to what the camera looks at, so zoom levels read alike:
        // the haze starts just beyond the centre of the screen and thickens towards the horizon.
        const float3 cam = a.camPos.xyz;
        const float dc = sceneDepth.sample(pointSmp, float2(0.5, 0.5) * a.depthScale);
        const float focus = max(length(atmosWorldPos(float2(0.5), min(dc, 0.9999), a) - cam), 50.0);
        const float dist = length(atmosWorldPos(in.uv, d, a) - cam);
        hidden = (1.0 - exp(-max(dist - focus * 1.05, 0.0) / (focus * 3.5))) * a.haze.w;
        inscatter = a.haze.rgb * hidden;
    }
    float shade = 0.0;
    if (a.sunColor.w > 0.0)
    {
        // Above zero: sunlit air adds the sun's colour. Below zero: shadowed air, which
        // dims what lies behind it in proportion (so dark surfaces never go negative).
        const float s = shafts.sample(linSmp, in.uv).r * a.sunColor.w * (1.0 - hidden);
        inscatter += a.sunColor.rgb * max(s, 0.0);
        shade = clamp(-s, 0.0, 0.6);
    }
    return float4(inscatter, 1.0 - (1.0 - hidden) * (1.0 - shade));
}

#if FAM_RT
// Ray-traced one-bounce indirect light. Rays leave each (reduced-resolution) pixel over the
// cosine hemisphere; where they hit something on screen, the light leaving that surface
// (its colour in the frame, darkened by its sun shadow) lights this pixel.
// Output: rgb = bounce light / this pixel's own lighting (as the dynamic lights), a = distance.
fragment float4 pfx_gi_fs(PFXVaryings in [[stage_in]],
                          depth2d<float> sceneDepth [[texture(0)]],
                          texture2d<float> sceneColor [[texture(1)]],
                          texture2d<float> shadowTex [[texture(2)]],
                          sampler pointSmp [[sampler(0)]],
                          sampler linSmp [[sampler(1)]],
                          texture2d<float> giPrev [[texture(3)]],
                          constant PFXAtmosUniforms &a [[buffer(1)]],
                          instance_acceleration_structure accel [[buffer(2)]])
{
    const float2 uv = (floor(in.position.xy) * a.params.w + 0.5) / a.sceneSize;
    const float d = sceneDepth.sample(pointSmp, uv * a.depthScale);
    if (d >= 0.999999)
    {
        return float4(0.0, 0.0, 0.0, -1.0);
    }
    const float3 cam = a.camPos.xyz;
    const float3 wp = atmosWorldPos(uv, d, a);
    const float dist = length(wp - cam);
    const float2 texel = 1.0 / a.sceneSize;
    const float2 uvL = uv - float2(texel.x, 0.0), uvR = uv + float2(texel.x, 0.0);
    const float2 uvU = uv - float2(0.0, texel.y), uvD = uv + float2(0.0, texel.y);
    const float3 pl = atmosWorldPos(uvL, sceneDepth.sample(pointSmp, uvL * a.depthScale), a);
    const float3 pr = atmosWorldPos(uvR, sceneDepth.sample(pointSmp, uvR * a.depthScale), a);
    const float3 pu = atmosWorldPos(uvU, sceneDepth.sample(pointSmp, uvU * a.depthScale), a);
    const float3 pd = atmosWorldPos(uvD, sceneDepth.sample(pointSmp, uvD * a.depthScale), a);
    const float3 dx = rtNearerDelta(wp, pl, pr, uvL.x > 0.0, uvR.x < 1.0);
    const float3 dy = rtNearerDelta(wp, pu, pd, uvU.y > 0.0, uvD.y < 1.0);
    float3 n = cross(dy, dx);
    const float nl = length(n);
    n = (nl > 1e-8) ? n / nl : float3(0.0, 0.0, 1.0);
    if (dot(n, cam - wp) < 0.0)
    {
        n = -n;
    }

    intersector<instancing> isect;
    isect.assume_geometry_type(geometry_type::triangle);
    isect.force_opacity(forced_opacity::opaque);

    const float bias = max(0.05, dist * 0.002);
    const float3 origin = wp + n * bias;
    const float2 noise = float2(ign(in.position.xy + 5.588238 * a.camPos.w),
                                ign(in.position.xy + float2(31.0, 11.0) + 5.588238 * a.camPos.w));
    float3 t, b;
    rtBasis(n, t, b);
    const uint rays = uint(max(a.params.x, 1.0));
    const float3 own = srgbToLinear(sceneColor.sample(linSmp, uv).rgb);
    float3 sum = float3(0.0);
    for (uint i = 0; i < rays; ++i)
    {
        const float2 xi = rtSample(i + 3u, noise);
        const float r = sqrt(xi.x);
        const float ang = xi.y * 6.2831853;
        const float3 dir = t * (cos(ang) * r) + b * (sin(ang) * r) + n * sqrt(max(0.0, 1.0 - xi.x));
        ray rr(origin, dir, 0.0, a.params.y);
        const auto hit = isect.intersect(rr, accel, kRTMaskWorld);
        if (hit.type == intersection_type::none)
        {
            // Open sky: brighter overhead than at the horizon (normalised so an open, upward
            // facing surface keeps exactly the map's ambient light; walls and slopes get less).
            sum += float3(a.params.z * a.history.w * ((0.4 + 1.2 * max(dir.z, 0.0)) / 1.2 - 1.0));
            continue;
        }
        // Something hides the sky this way: take away the sky light the flat ambient assumed
        // (close range is the ambient occlusion's job).
        sum -= float3(a.params.z * a.history.w * smoothstep(a.extra.w * 0.6, a.extra.w * 1.4, hit.distance));
        const float3 hp = origin + dir * hit.distance;
        const float4 hc = a.viewProj * float4(hp, 1.0);
        float3 radiance = own * 0.5; // off screen or hidden: assume something like this surface
        if (hc.w > 0.0)
        {
            const float2 huv = float2(hc.x / hc.w * 0.5 + 0.5, 0.5 - hc.y / hc.w * 0.5);
            if (all(huv > 0.0) && all(huv < 1.0))
            {
                const float hd = sceneDepth.sample(pointSmp, huv * a.depthScale);
                const float3 seen = atmosWorldPos(huv, hd, a);
                if (length(seen - hp) < max(1.5, hit.distance * 0.1))
                {
                    radiance = srgbToLinear(sceneColor.sample(linSmp, huv).rgb);
                    if (a.extra.x > 0.5)
                    {
                        const float3 lit = shadowTex.sample(linSmp, huv).rgb;
                        radiance *= (a.extra.x > 1.5) ? lit : float3(lit.r); // 2: relit by sun and sky
                    }
                    if (a.history.z > 0.0)
                    {
                        // Multi-bounce: the surface hit also carries last frame's bounce light.
                        radiance *= 1.0 + max(giPrev.sample(linSmp, huv).rgb, float3(0.0)) * a.history.z;
                    }
                }
            }
        }
        sum += radiance;
    }
    const float3 irradiance = sum / float(rays);
    // The scene colour is albedo x (ambient + sun N.L): divide that out so the composite can
    // multiply the bounce light by this surface's own colour.
    const float lighting = max(a.params.z + a.sun.w * max(dot(n, a.sun.xyz), 0.0), 0.2);
    return float4(irradiance / lighting, dist);
}

// Joint-bilateral upsample of the bounce light (see pfx_rt_upsample_fs).
fragment float4 pfx_gi_upsample_fs(PFXVaryings in [[stage_in]],
                                   depth2d<float> sceneDepth [[texture(0)]],
                                   texture2d<float> low [[texture(1)]],
                                   texture2d<float> hist [[texture(2)]],
                                   sampler pointSmp [[sampler(0)]],
                                   sampler linSmp [[sampler(1)]],
                                   constant PFXAtmosUniforms &a [[buffer(1)]])
{
    const float2 pix = floor(in.position.xy);
    const float2 uv = (pix + 0.5) / a.sceneSize;
    const float d = sceneDepth.sample(pointSmp, uv * a.depthScale);
    if (d >= 0.999999)
    {
        return float4(0.0);
    }
    const float dist = length(atmosWorldPos(uv, d, a) - a.camPos.xyz);
    const float2 lowPos = pix / a.params.w;
    const int2 base = int2(floor(lowPos));
    const float2 f = lowPos - float2(base);
    const int2 lowMax = int2(low.get_width(), low.get_height()) - 1;
    float3 sum = float3(0.0);
    float wsum = 0.0, bestDiff = 1e30;
    float3 best = float3(0.0);
    const float tol = max(dist * 0.02, 0.05);
    for (int k = 0; k < 4; ++k)
    {
        const int2 o2 = int2(k & 1, k >> 1);
        const float4 g = low.read(uint2(clamp(base + o2, int2(0), lowMax)));
        const float wb = ((o2.x != 0) ? f.x : 1.0 - f.x) * ((o2.y != 0) ? f.y : 1.0 - f.y);
        const float diff = abs(((g.a < 0.0) ? 1e6 : g.a) - dist);
        const float w = (wb + 1e-3) * exp(-diff / tol);
        sum += g.rgb * w;
        wsum += w;
        if (diff < bestDiff)
        {
            bestDiff = diff;
            best = g.rgb;
        }
    }
    float3 res = (wsum > 1e-4) ? sum / wsum : best;
    if (a.history.x > 0.5)
    {
        // Accumulate over frames (many more rays for the same cost): last frame's result where
        // this point was then, if it was the same surface.
        const float4 pc = a.reproj * float4(uv.x * 2.0 - 1.0, 1.0 - uv.y * 2.0, d, 1.0);
        if (pc.w > 0.0)
        {
            const float2 puv = float2(pc.x / pc.w * 0.5 + 0.5, 0.5 - pc.y / pc.w * 0.5);
            if (all(puv > 0.0) && all(puv < 1.0))
            {
                const float4 h = hist.sample(linSmp, puv);
                const float agree = 1.0 - smoothstep(tol * 2.0, tol * 6.0, abs(h.a - dist));
                res = mix(res, h.rgb, a.history.y * agree);
            }
        }
    }
    return float4(res, dist);
}
#endif

// ---------------------------------------------------------------------------
// Ground detail. Grass and scrub: clumps of blades standing on the terrain wherever the
// ground looks grassy (green, or the yellow of dry grass), coloured like the ground under
// them, swaying in the wind and pressed down by vehicles, their tracks and blasts. Rock
// detail: layered strata and cracks on steep terrain.
// ---------------------------------------------------------------------------
struct PFXGrassUniforms
{
    float4x4 viewProj;
    float4x4 invViewProj;
    float4 camPos;
    float4 wind;
    float4 grid;
    float4 field;
    float4 fieldSize;
    float4 texel;
    float4 light;
    float4 pushers[96];
};

static float grassHash(float2 p)
{
    p = fract(p * float2(0.1031, 0.1030));
    p += dot(p, p.yx + 33.33);
    return fract((p.x + p.y) * p.x);
}

// Terrain height at p from the height field (bilinear between its samples).
static float fieldHeight(texture2d<float> hf, float2 p, constant PFXGrassUniforms &u)
{
    const float2 mx = max(u.fieldSize.xy - 1.0, float2(1.0));
    const float2 c = clamp((p - u.field.xy) * u.field.z, float2(0.0), mx);
    const float2 i = min(floor(c), mx - 1.0);
    const float2 f = c - i;
    const uint2 a = uint2(i);
    const float h00 = hf.read(a).r, h10 = hf.read(a + uint2(1, 0)).r;
    const float h01 = hf.read(a + uint2(0, 1)).r, h11 = hf.read(a + uint2(1, 1)).r;
    return mix(mix(h00, h10, f.x), mix(h01, h11, f.x), f.y);
}

struct GrassOut
{
    float4 position [[position]];
    float2 q;          // across the clump -1..1, up 0..1
    float3 colour;     // the ground under it
    float seed;
    float dry;         // 0 lush grass .. 1 dry scrub
    float flat;        // pressed down 0..1
};

vertex GrassOut grass_vs(uint vid [[vertex_id]], uint iid [[instance_id]],
                         constant PFXGrassUniforms &u [[buffer(0)]],
                         texture2d<float> hf [[texture(0)]],
                         texture2d<float> scene [[texture(1)]],
                         depth2d<float> depth [[texture(2)]],
                         depth2d<float> waterDepth [[texture(3)]],
                         sampler linSmp [[sampler(0)]],
                         sampler pointSmp [[sampler(1)]])
{
    const float2 corners[6] = { float2(-1, 0), float2(1, 0), float2(1, 1), float2(-1, 0), float2(1, 1), float2(-1, 1) };
    GrassOut o;
    o.position = float4(0.0, 0.0, 2.0, 1.0); // clipped unless set below
    o.q = float2(0.0);
    o.colour = float3(0.0);
    o.seed = 0.0;
    o.dry = 0.0;
    o.flat = 0.0;
    const uint cols = max(uint(u.grid.w), 1u);
    const float cs = u.grid.z;
    const float2 cell = floor(u.grid.xy / cs + 0.5) + float2(float(iid % cols), float(iid / cols));
    const float h1 = grassHash(cell), h2 = grassHash(cell + 17.31), h3 = grassHash(cell + 41.17), h4 = grassHash(cell + 73.71);
    const float2 root = (cell + float2(h1, h2)) * cs;
    const float k = u.wind.z;

    // On gentle ground only, and seen on screen.
    const float e = 1.0 / u.field.z;
    const float z = fieldHeight(hf, root, u);
    const float gx = fieldHeight(hf, root + float2(e * 0.5, 0.0), u) - fieldHeight(hf, root - float2(e * 0.5, 0.0), u);
    const float gy = fieldHeight(hf, root + float2(0.0, e * 0.5), u) - fieldHeight(hf, root - float2(0.0, e * 0.5), u);
    if (length(float2(gx, gy)) / e > 0.7)
    {
        return o;
    }
    const float4 rc = u.viewProj * float4(root, z, 1.0);
    if (rc.w <= 1e-3)
    {
        return o;
    }
    const float2 ndc = rc.xy / rc.w;
    if (any(abs(ndc) > 1.08))
    {
        return o;
    }
    const float2 uv = float2(ndc.x * 0.5 + 0.5, 0.5 - ndc.y * 0.5);
    // Is the ground there what the scene shows (not under a building or a unit, not water)?
    const float d = depth.sample(pointSmp, uv * u.fieldSize.zw, level(0));
    const float4 wp = u.invViewProj * float4(ndc, d, 1.0);
    const float sceneZ = wp.z / wp.w;
    if (d >= 0.999999 || sceneZ > z + 1.5 || sceneZ < z - 4.0)
    {
        return o;
    }
    if (u.texel.w > 0.5 && waterDepth.sample(pointSmp, uv, level(0)) < d)
    {
        return o; // under water
    }
    // Grassy ground: green, or the yellow of dry grass (not sand, snow, rock or water).
    const float3 g = scene.sample(linSmp, uv, level(0)).rgb;
    const float sum = g.r + g.g + g.b;
    if (sum < 0.03)
    {
        return o;
    }
    const float3 own = g / max(u.light.rgb, float3(0.1)); // its own colour, without the light's
    const float3 n = own / max(own.r + own.g + own.b, 1e-4);
    const float lush = smoothstep(0.355, 0.40, n.g) * smoothstep(0.30, 0.255, n.b);
    const float dry = smoothstep(0.235, 0.195, n.b) * smoothstep(0.335, 0.37, n.g) * smoothstep(0.47, 0.42, n.r) * (1.0 - lush);
    const float cover = max(lush, dry * 0.6) * saturate(0.35 + 0.5 * k);
    if (h3 >= cover)
    {
        return o;
    }
    const float dryF = dry / max(lush + dry, 1e-3);
    const float H = mix(4.2, 2.8, dryF) * (0.7 + 0.6 * h4) * (0.65 + 0.35 * min(k, 1.5));
    const float W = mix(3.4, 3.8, dryF) * (0.8 + 0.4 * h1);
    // Too small on screen to read as anything but shimmer: left out.
    const float4 tc = u.viewProj * float4(root, z + H, 1.0);
    if (abs(tc.y / tc.w - ndc.y) * u.texel.z * 0.5 < 2.0)
    {
        return o;
    }

    // Sway with the wind (gusts travel across the field), pushed away from what presses on it.
    const float t = u.camPos.w;
    const float ws = length(u.wind.xy);
    const float2 wdir = (ws > 1e-3) ? u.wind.xy / ws : float2(0.7071, 0.7071);
    const float gust = 0.5 + 0.5 * sin(t * 1.3 - dot(root, wdir) * 0.045 + h2 * 6.28);
    float2 bend = wdir * (0.1 + min(ws, 30.0) * 0.012) * (0.5 + 0.7 * gust) +
                  float2(sin(t * 2.3 + h1 * 30.0), cos(t * 1.9 + h2 * 30.0)) * 0.05;
    float flat = 0.0;
    const int np = int(u.wind.w);
    for (int i = 0; i < np; ++i)
    {
        const float4 p = u.pushers[i];
        const float2 dv = root - p.xy;
        const float dist = length(dv);
        const float reach = p.z * 1.5;
        if (dist >= reach)
        {
            continue;
        }
        const float f = min(p.w, 2.0) * (1.0 - smoothstep(p.z * 0.5, reach, dist));
        bend += ((dist > 1e-3) ? dv / dist : wdir) * f;
        flat = max(flat, saturate(f) * (1.0 - 0.5 * smoothstep(0.0, p.z, dist)));
    }
    const float bl = length(bend);
    bend *= (bl > 1.3) ? 1.3 / bl : 1.0;

    // A card standing on the ground, turned across the view.
    const float3 toCam = u.camPos.xyz - float3(root, z);
    const float2 side = normalize(float2(-toCam.y, toCam.x) + float2(1e-4, 0.0));
    const float2 c = corners[vid];
    const float hgt = H * (1.0 - 0.75 * flat);
    float3 pos = float3(root + side * (c.x * W * 0.5), z - 0.15);
    pos.xy += bend * (hgt * c.y * c.y);
    pos.z += hgt * c.y * (1.0 - 0.3 * min(dot(bend, bend), 1.0));
    o.position = u.viewProj * float4(pos, 1.0);
    o.q = c;
    o.colour = g;
    o.seed = h4;
    o.dry = dryF;
    o.flat = flat;
    return o;
}

fragment float4 grass_fs(GrassOut in [[stage_in]],
                         constant PFXGrassUniforms &u [[buffer(0)]],
                         depth2d<float> depth [[texture(2)]],
                         sampler pointSmp [[sampler(1)]])
{
    // Blades: thin, tapering, leaning a little each their own way.
    const float2 q = in.q;
    const int count = (in.dry > 0.5) ? 10 : 9;
    float hit = -1.0, tone = 0.0;
    for (int j = 0; j < count; ++j)
    {
        const float s = in.seed * 13.7 + float(j) * 1.618;
        const float bx = (grassHash(float2(s, 1.3)) - 0.5) * 1.5;
        const float lean = (grassHash(float2(s, 7.9)) - 0.5) * 0.9;
        const float hj = 0.45 + 0.55 * grassHash(float2(s, 3.7));
        if (q.y > hj)
        {
            continue;
        }
        const float yy = q.y / hj;
        const float cx = bx + lean * yy * yy;
        const float w = mix(0.11, 0.03, yy) * ((in.dry > 0.5) ? 1.25 : 1.0);
        if (abs(q.x - cx) < w)
        {
            hit = yy;
            tone = grassHash(float2(s, 5.1));
            break;
        }
    }
    if (hit < 0.0)
    {
        discard_fragment();
    }
    // Hidden behind anything nearer in the scene.
    const float sd = depth.sample(pointSmp, in.position.xy * u.texel.xy * u.fieldSize.zw);
    if (in.position.z > sd + 2e-5)
    {
        discard_fragment();
    }
    // The ground's own colour: darker at the roots, lighter towards the tips; dry scrub
    // yellower; pressed blades show their paler side.
    float3 c = in.colour * mix(0.8, 1.3, hit) * (0.85 + 0.3 * tone);
    c = mix(c, c * float3(1.05, 1.08, 0.8), hit * 0.5);      // sunlit tips, a little yellower
    c = mix(c, c * float3(1.12, 1.02, 0.78), in.dry * 0.6);
    c *= 1.0 + 0.2 * in.flat;
    return float4(c, 1.0);
}

// Rock detail on cliffs and steep slopes: layered strata following the height, wobbling across
// the face, seams between the layers, lit ledges and vertical cracks. Multiplies the scene.
fragment float4 cliff_fs(PFXVaryings in [[stage_in]],
                         constant PFXGrassUniforms &u [[buffer(0)]],
                         texture2d<float> hf [[texture(0)]],
                         depth2d<float> depth [[texture(2)]],
                         depth2d<float> waterDepth [[texture(3)]],
                         sampler pointSmp [[sampler(1)]])
{
    const float d = depth.sample(pointSmp, in.uv * u.fieldSize.zw);
    if (d >= 0.999999 || (u.texel.w > 0.5 && waterDepth.sample(pointSmp, in.uv) < d))
    {
        return float4(1.0);
    }
    const float4 wp = u.invViewProj * float4(in.uv.x * 2.0 - 1.0, 1.0 - in.uv.y * 2.0, d, 1.0);
    const float3 P = wp.xyz / wp.w;
    const float e = 1.0 / u.field.z;
    const float hz = fieldHeight(hf, P.xy, u);
    const float gx = (fieldHeight(hf, P.xy + float2(e, 0.0), u) - fieldHeight(hf, P.xy - float2(e, 0.0), u)) / (2.0 * e);
    const float gy = (fieldHeight(hf, P.xy + float2(0.0, e), u) - fieldHeight(hf, P.xy - float2(0.0, e), u)) / (2.0 * e);
    const float slope = length(float2(gx, gy));
    const float steep = smoothstep(0.55, 1.2, slope);
    // Only the terrain itself (not units or buildings standing on it): the surface seen must
    // lie on the height field and face the way it does.
    if (steep <= 0.0 || abs(P.z - hz) > 2.0 + slope * e * 0.6)
    {
        return float4(1.0);
    }
    const float3 Nt = normalize(float3(-gx, -gy, 1.0));
    const float3 ns = cross(dfdx(P), dfdy(P));
    if (length(ns) > 1e-6 && abs(dot(normalize(ns), Nt)) < 0.75)
    {
        return float4(1.0);
    }
    // Layers of rock of slightly different tones, wobbling across the face: each a step, its
    // lip catching the light and its foot in the shade of the one above; vertical cracks and a
    // fine grain.
    const float2 across = normalize(float2(gy, -gx) + float2(1e-5, 0.0));
    const float a = dot(P.xy, across);
    const float wob = wxNoise(float2(a * 0.03, P.z * 0.015)) * 0.7 + wxNoise(float2(a * 0.11, P.z * 0.05)) * 0.3;
    const float strata = P.z * 0.085 + wob * 1.2;
    const float layer = floor(strata);
    const float fr = strata - layer;
    const float tone = 0.8 + 0.32 * grassHash(float2(layer, 7.0));
    const float step = mix(0.84, 1.08, smoothstep(0.0, 0.92, fr)) * mix(1.0, 0.9, smoothstep(0.92, 1.0, fr));
    // Cracks run down the face (the noise barely changes with height), a few here and there.
    const float crackN = wxNoise(float2(a * 0.3 + wob * 2.0, P.z * 0.006));
    const float crack = (1.0 - smoothstep(0.0, 0.05, abs(crackN - 0.5))) * smoothstep(0.55, 0.8, wxNoise(float2(a * 0.04, P.z * 0.03) + 3.1));
    const float grain = wxNoise(float2(a, P.z) * 0.6);
    float f = tone * step * (1.0 - 0.3 * crack) * (0.94 + 0.12 * grain);
    f = mix(1.0, f, steep * clamp(u.field.w, 0.0, 1.5));
    return float4(f, f, f, 1.0);
}
)MSL";

static const char *kRayTracingMSL = R"MSL(
#include <metal_raytracing>
using namespace metal::raytracing;

struct PFXRTUniforms
{
    float4x4 invViewProj;
    float4 toSun;
    float4 camPos;
    float4 light;
    float4 counts;
    float2 depthScale;
    float resScale;
    float frame;
};

struct PFXRTOut
{
    float4 shadow [[color(0)]];
    float4 ao     [[color(1)]];
};

// Low-discrepancy 2D sequence (R2) offset per pixel by interleaved gradient noise:
// a fixed pattern (no flicker), turned into smooth soft shadows by the blur.
static float2 rtSample(uint i, float2 noise)
{
    return fract(noise + float2(0.7548776662, 0.5698402910) * float(i));
}

static float3 rtWorldPos(float2 uv, depth2d<float> depthTex, sampler smp, constant PFXRTUniforms &s)
{
    const float d = depthTex.sample(smp, uv * s.depthScale);
    const float2 ndc = float2(uv.x * 2.0 - 1.0, 1.0 - uv.y * 2.0);
    const float4 p = s.invViewProj * float4(ndc, d, 1.0);
    return p.xyz / p.w;
}

// Of the two neighbours, the one on the same surface is the closer one: using it keeps
// normals right along silhouettes, where screen derivatives mix two surfaces.
static float3 rtNearerDelta(float3 p, float3 a, float3 b, bool aOnScreen, bool bOnScreen)
{
    const float3 da = p - a;
    const float3 db = b - p;
    if (!aOnScreen) return db; // at the screen edge only one neighbour exists
    if (!bOnScreen) return da;
    return (dot(da, da) < dot(db, db)) ? da : db;
}

static void rtBasis(float3 n, thread float3 &t, thread float3 &b)
{
    const float3 up = abs(n.z) < 0.95 ? float3(0, 0, 1) : float3(1, 0, 0);
    t = normalize(cross(up, n));
    b = cross(n, t);
}

fragment PFXRTOut pfx_rt_fs(PFXVaryings in [[stage_in]],
                            depth2d<float> sceneDepth [[texture(0)]],
                            sampler pointSmp [[sampler(0)]],
                            constant PFXRTUniforms &s [[buffer(1)]],
                            instance_acceleration_structure accel [[buffer(2)]])
{
    PFXRTOut o;
    o.shadow = float4(1.0, -1.0, 0.0, 1.0);
    o.ao = float4(1.0, -1.0, 0.0, 1.0);

    // At reduced resolution each traced pixel stands for one exact full-resolution pixel
    // (the top-left of its block), so its depth and distance are those of a real pixel.
    const float2 sceneSize = float2(sceneDepth.get_width(), sceneDepth.get_height()) * s.depthScale;
    const float2 uv = (floor(in.position.xy) * s.resScale + 0.5) / sceneSize;
    const float d = sceneDepth.sample(pointSmp, uv * s.depthScale);
    if (d >= 0.999999)
    {
        return o; // sky (distance -1 marks it)
    }
    const float3 wp = rtWorldPos(uv, sceneDepth, pointSmp, s);
    const float dist = length(wp - s.camPos.xyz);

    // Face normal from the reconstructed surface, facing the camera.
    const float2 texel = 1.0 / sceneSize;
    const float2 uvL = uv - float2(texel.x, 0.0), uvR = uv + float2(texel.x, 0.0);
    const float2 uvU = uv - float2(0.0, texel.y), uvD = uv + float2(0.0, texel.y);
    const float3 dx = rtNearerDelta(wp, rtWorldPos(uvL, sceneDepth, pointSmp, s), rtWorldPos(uvR, sceneDepth, pointSmp, s),
                                    uvL.x > 0.0, uvR.x < 1.0);
    const float3 dy = rtNearerDelta(wp, rtWorldPos(uvU, sceneDepth, pointSmp, s), rtWorldPos(uvD, sceneDepth, pointSmp, s),
                                    uvU.y > 0.0, uvD.y < 1.0);
    float3 n = cross(dy, dx);
    const float nl = length(n);
    n = (nl > 1e-8) ? n / nl : float3(0.0, 0.0, 1.0);
    if (dot(n, s.camPos.xyz - wp) < 0.0)
    {
        n = -n;
    }
    o.shadow.g = dist;
    o.ao.g = dist;

    intersector<instancing> isect;
    isect.assume_geometry_type(geometry_type::triangle);
    isect.force_opacity(forced_opacity::opaque);
    isect.accept_any_intersection(true);

    // Start rays just off the surface; depth precision falls off with distance.
    const float bias = max(0.03, dist * 0.0015);
    const float3 origin = wp + n * bias;
    const float2 noise = float2(ign(in.position.xy + 5.588238 * s.frame), ign(in.position.xy + float2(17.0, 59.0) + 5.588238 * s.frame));

    // Sun: rays spread over the sun's disc give soft, contact-hardening shadows.
    const float3 L = s.toSun.xyz;
    const float ndl = dot(n, L);
    if (s.counts.z > 0.5 && ndl > 0.0)
    {
        float3 t, b;
        rtBasis(L, t, b);
        const uint rays = uint(max(s.counts.x, 1.0));
        float vis = 0.0;
        float blockerSum = 0.0, blocked = 0.0;
        for (uint i = 0; i < rays; ++i)
        {
            const float2 xi = rtSample(i, noise);
            const float r = sqrt(xi.x) * s.toSun.w;
            const float a = xi.y * 6.2831853;
            ray rr(origin, normalize(L + t * (cos(a) * r) + b * (sin(a) * r)), 0.0, 4000.0);
            const auto hit = isect.intersect(rr, accel);
            if (hit.type == intersection_type::none)
            {
                vis += 1.0;
            }
            else
            {
                blockerSum += hit.distance;
                blocked += 1.0;
            }
        }
        vis /= float(rays);
        // How far the sun is blocked from here: the shadow's softness grows with it.
        o.shadow.b = (blocked > 0.0) ? blockerSum / blocked : 0.0;
        // Lit = albedo * (ambient + diffuse * N.L); in shadow only the ambient remains.
        const float diff = s.light.x * ndl;
        const float amb = max(s.light.y, 0.02);
        const float shadowed = amb / (amb + diff);
        float f = mix(1.0, shadowed, (1.0 - vis) * s.light.z);
        // A strength above 1 deepens shadows past the ambient light, but never to black.
        f = max(f, max(shadowed * 0.6, 0.35));
        o.shadow.r = pow(f, 2.2); // the composite works in linear light
        o.shadow.a = vis;
    }

    // Ambient occlusion: short cosine-weighted rays into the hemisphere.
    if (s.counts.w > 0.5)
    {
        float3 t, b;
        rtBasis(n, t, b);
        const uint rays = uint(max(s.counts.y, 1.0));
        const float2 aoNoise = noise.yx;
        float occ = 0.0;
        for (uint i = 0; i < rays; ++i)
        {
            const float2 xi = rtSample(i + 7u, aoNoise);
            const float r = sqrt(xi.x);
            const float a = xi.y * 6.2831853;
            const float3 dir = t * (cos(a) * r) + b * (sin(a) * r) + n * sqrt(max(0.0, 1.0 - xi.x));
            ray rr(origin, dir, 0.0, s.camPos.w);
            occ += (isect.intersect(rr, accel, kRTMaskWorld).type == intersection_type::none) ? 0.0 : 1.0;
        }
        o.ao.r = clamp(1.0 - (occ / float(rays)) * s.light.w, 0.25, 1.0); // never fully black
    }
    return o;
}

// Joint-bilateral upsample of the reduced-resolution shadow / AO results: of the four
// nearest traced pixels, only those at the same distance as this full-resolution pixel
// count, so shadows and occlusion never leak across the edges of units and buildings.
fragment PFXRTOut pfx_rt_upsample_fs(PFXVaryings in [[stage_in]],
                                     depth2d<float> sceneDepth [[texture(0)]],
                                     texture2d<float> lowShadow [[texture(1)]],
                                     texture2d<float> lowAO [[texture(2)]],
                                     sampler pointSmp [[sampler(0)]],
                                     constant PFXRTUniforms &s [[buffer(1)]])
{
    PFXRTOut o;
    o.shadow = float4(1.0);
    o.ao = float4(1.0, -1.0, 0.0, 1.0);
    const float2 sceneSize = float2(sceneDepth.get_width(), sceneDepth.get_height()) * s.depthScale;
    const float2 pix = floor(in.position.xy);
    const float2 uv = (pix + 0.5) / sceneSize;
    const float d = sceneDepth.sample(pointSmp, uv * s.depthScale);
    if (d >= 0.999999)
    {
        return o;
    }
    const float dist = length(rtWorldPos(uv, sceneDepth, pointSmp, s) - s.camPos.xyz);
    o.ao.g = dist;

    // Traced pixel i stands for full-resolution pixel i * resScale.
    const float2 lowPos = pix / s.resScale;
    const int2 base = int2(floor(lowPos));
    const float2 f = lowPos - float2(base);
    const int2 lowMax = int2(lowShadow.get_width(), lowShadow.get_height()) - 1;
    float3 sum = float3(0.0);
    float wsum = 0.0;
    float bestDiff = 1e30;
    float3 best = float3(1.0);
    const float tol = max(dist * 0.02, 0.05);
    for (int k = 0; k < 4; ++k)
    {
        const int2 o2 = int2(k & 1, k >> 1);
        const int2 c = clamp(base + o2, int2(0), lowMax);
        const float4 sh = lowShadow.read(uint2(c));
        const float2 ao = lowAO.read(uint2(c)).rg;
        const float wb = ((o2.x != 0) ? f.x : 1.0 - f.x) * ((o2.y != 0) ? f.y : 1.0 - f.y);
        const float sd = (sh.g < 0.0) ? 1e6 : sh.g; // sky samples never match a surface
        const float diff = abs(sd - dist);
        const float w = (wb + 1e-3) * exp(-diff / tol);
        sum += float3(sh.r, ao.r, sh.a) * w;
        wsum += w;
        if (diff < bestDiff)
        {
            bestDiff = diff;
            best = float3(sh.r, ao.r, sh.a);
        }
    }
    const float3 v = (wsum > 1e-4) ? sum / wsum : best;
    o.shadow.r = v.x;
    o.shadow.g = v.z; // how much of the sun is seen
    o.ao.r = v.y;
    return o;
}
)MSL";

} // namespace Metal
} // namespace Graphics
} // namespace GeneralsX
