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

////////////////////////////////////////////////////////////////////////////////
//
//  MetalBackend.mm
//  IGfxBackend implementation backed by native Apple Metal via SDL3
//  GeneralsX @feature Mr. Meeseeks 09/12/2026 Phase 3B Metal backend
//
////////////////////////////////////////////////////////////////////////////////

#include "MetalBackend.h"
#include "MetalShaders.h"
#include "MetalPostFXShaders.h"

#include "GraphicsDriver/FamLogs.h"
#include "GraphicsDriver/GpuSelection.h"
#include "GraphicsDriver/GraphicsDriver.h"


#ifdef SAGE_USE_SDL3
#include <SDL3/SDL.h>
#endif

// GeneralsX @feature Jarrod Strachan 24/12/2026 This file is also the renderer of the Windows version: there
// VulkanMetal/Tools/objc_to_cpp.py turns it into plain C++ (without __OBJC__) on top of VulkanMetal/MetalOnVulkan.h.
#ifdef __OBJC__
#ifdef SAGE_USE_SDL3
#include <SDL3/SDL_metal.h>
#endif
#import <AppKit/AppKit.h>
#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#import <QuartzCore/CAMetalLayer.h>
#import <MetalFX/MetalFX.h>

#if !__has_feature(objc_arc)
#error "MetalBackend.mm must be compiled with ARC (-fobjc-arc)"
#endif

#include <dispatch/dispatch.h>
#else
#include "MetalOnVulkan.h"
#endif

#include <algorithm>
#include <array>
#include <atomic>
#include <cfloat>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <chrono>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

void famRegisterMetalUpscaler(id<MTLDevice> device); // MetalUpscaler.mm

namespace GeneralsX
{
namespace Graphics
{
static std::atomic<bool> s_famFrameCapture{ false };
void requestFrameCapture() { s_famFrameCapture.store(true); }
namespace Metal
{

// Debug menu "Save this frame": textures read back at the end of the command buffer and written
// as 24-bit BMPs (8-bit and half-float colour; values above 1 are clipped).
static void famCaptureTextures(id<MTLDevice> device, id<MTLCommandBuffer> cmd, const std::vector<std::pair<std::string, id<MTLTexture>>> &list)
{
	if (logFolder().empty() || !cmd)
		return;
	const std::string dir = logFolder() + "/";
	id<MTLBlitCommandEncoder> blit = [cmd blitCommandEncoder];
	struct Item { std::string name; id<MTLBuffer> buf; NSUInteger w, h, bpp; MTLPixelFormat fmt; };
	auto items = std::make_shared<std::vector<Item>>();
	std::string skipped;
	for (const auto &e : list)
	{
		id<MTLTexture> t = e.second;
		if (!t) { skipped += " " + e.first + " (none this frame)"; continue; }
		NSUInteger bpp = 0;
		switch (t.pixelFormat)
		{
		case MTLPixelFormatBGRA8Unorm: case MTLPixelFormatBGRA8Unorm_sRGB: case MTLPixelFormatRGBA8Unorm: case MTLPixelFormatRGBA8Unorm_sRGB: bpp = 4; break;
		case MTLPixelFormatRGBA16Float: bpp = 8; break;
		default: break;
		}
		if (!bpp || t.sampleCount > 1 || t.textureType != MTLTextureType2D || t.framebufferOnly)
		{
			skipped += " " + e.first + " (format " + std::to_string((int)t.pixelFormat) + ")";
			continue;
		}
		id<MTLBuffer> buf = [device newBufferWithLength:t.width * t.height * bpp options:MTLResourceStorageModeShared];
		if (!buf || !blit) continue;
		[blit copyFromTexture:t sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0, 0, 0) sourceSize:MTLSizeMake(t.width, t.height, 1)
			toBuffer:buf destinationOffset:0 destinationBytesPerRow:t.width * bpp destinationBytesPerImage:t.width * t.height * bpp];
		items->push_back({ e.first, buf, t.width, t.height, bpp, t.pixelFormat });
	}
	[blit endEncoding];
	[cmd addCompletedHandler:^(id<MTLCommandBuffer>) {
		std::string saved;
		for (const Item &it : *items)
		{
			FILE *f = fopen((dir + it.name + ".bmp").c_str(), "wb");
			if (!f) continue;
			const uint32_t rowBytes = (static_cast<uint32_t>(it.w) * 3u + 3u) & ~3u;
			const uint32_t dataBytes = rowBytes * static_cast<uint32_t>(it.h);
			unsigned char hdr[54] = { 'B', 'M' };
			auto put32 = [&](int at, uint32_t v) { hdr[at] = v & 255; hdr[at + 1] = (v >> 8) & 255; hdr[at + 2] = (v >> 16) & 255; hdr[at + 3] = (v >> 24) & 255; };
			put32(2, 54u + dataBytes); put32(10, 54u); put32(14, 40u); put32(18, (uint32_t)it.w); put32(22, (uint32_t)it.h);
			hdr[26] = 1; hdr[28] = 24; put32(34, dataBytes);
			fwrite(hdr, 1, 54, f);
			std::vector<unsigned char> row(rowBytes, 0);
			const unsigned char *px = static_cast<const unsigned char *>([it.buf contents]);
			const bool bgra = it.fmt == MTLPixelFormatBGRA8Unorm || it.fmt == MTLPixelFormatBGRA8Unorm_sRGB;
			for (NSInteger y = (NSInteger)it.h - 1; y >= 0; --y)
			{
				for (NSUInteger x = 0; x < it.w; ++x)
				{
					float c[3];
					const size_t o = ((size_t)y * it.w + x) * it.bpp;
					if (it.bpp == 8)
					{
						const __fp16 *hp = reinterpret_cast<const __fp16 *>(px + o);
						for (int k = 0; k < 3; ++k) c[k] = (float)hp[k];
					}
					else
					{
						for (int k = 0; k < 3; ++k) c[k] = px[o + (bgra ? 2 - k : k)] / 255.0f;
					}
					for (int k = 0; k < 3; ++k)
						row[x * 3 + (2 - k)] = static_cast<unsigned char>(std::clamp(c[k], 0.0f, 1.0f) * 255.0f + 0.5f);
				}
				fwrite(row.data(), 1, rowBytes, f);
			}
			fclose(f);
			saved += " " + it.name + " (" + std::to_string(it.w) + "x" + std::to_string(it.h) + ")";
		}
		if (FILE *lf = fopen((dir + "frame-capture.log").c_str(), "a"))
		{
			fprintf(lf, "renderer saved:%s%s%s\n", saved.c_str(), skipped.empty() ? "" : "; not saved:", skipped.c_str());
			fclose(lf);
		}
	}];
}
namespace
{

inline constexpr uint32_t kFramesInFlight      = 3u;
inline constexpr size_t kUniformRingBytes      = 6u * 1024u * 1024u;
inline constexpr size_t kCanonicalRingBytes    = 4u * 1024u * 1024u;
inline constexpr size_t kUniformAlignment      = 256u;
inline constexpr size_t kDefaultAttrBufferSize = 64u;
inline constexpr size_t kMaxDynamicPoolEntries = 6u;

std::atomic<MetalBackend *> g_activeMetalBackend{ nullptr };

struct PipelineKey
{
	bool isFfp = false;
	uint32_t colorFormat = 0u;
	uint32_t depthFormat = 0u;
	uint8_t sampleCount = 1u;
	bool alphaBlendEnable = false;
	uint8_t srcBlend = 0u;
	uint8_t dstBlend = 0u;
	uint8_t blendOp = 0u;
	uint8_t colorWriteMask = 0x0fu;
	RHI::VertexShaderHandle vertexShader = RHI::kInvalidVertexShader;
	RHI::PixelShaderHandle pixelShader = RHI::kInvalidPixelShader;
	RHI::GfxVertexLayout layout = {};
	bool perPixel = false; // Fire & Manoeuvre: per-pixel lighting shader variant
	bool soft = false;     // Fire & Manoeuvre: soft-particle shader variant
	bool surface = false;  // Fire & Manoeuvre: the pass also keeps how surfaces shine

	bool operator==(const PipelineKey &other) const
	{
		if (isFfp != other.isFfp ||
			perPixel != other.perPixel ||
			soft != other.soft ||
			surface != other.surface ||
			colorFormat != other.colorFormat ||
			depthFormat != other.depthFormat ||
			sampleCount != other.sampleCount ||
			alphaBlendEnable != other.alphaBlendEnable ||
			srcBlend != other.srcBlend ||
			dstBlend != other.dstBlend ||
			blendOp != other.blendOp ||
			colorWriteMask != other.colorWriteMask ||
			vertexShader != other.vertexShader ||
			pixelShader != other.pixelShader)
		{
			return false;
		}
		if (!isFfp || vertexShader != RHI::kInvalidVertexShader)
		{
			return true;
		}
		if (layout.fvfKey != other.layout.fvfKey ||
			layout.stride != other.layout.stride ||
			layout.preTransformed != other.layout.preTransformed ||
			layout.attributeCount != other.layout.attributeCount)
		{
			return false;
		}
		for (uint32_t i = 0u; i < layout.attributeCount; ++i)
		{
			if (layout.attributes[i].semantic != other.layout.attributes[i].semantic ||
				layout.attributes[i].format != other.layout.attributes[i].format ||
				layout.attributes[i].offset != other.layout.attributes[i].offset)
			{
				return false;
			}
		}
		return true;
	}
};

struct PipelineKeyHash
{
	size_t operator()(const PipelineKey &key) const
	{
		size_t h = 14695981039346656037ull;
		auto mix = [&h](uint64_t v) {
			h ^= v;
			h *= 1099511628211ull;
		};
		mix(key.isFfp ? 1ull : 0ull);
		mix(key.perPixel ? 1ull : 0ull);
		mix(key.soft ? 1ull : 0ull);
		mix(key.surface ? 1ull : 0ull);
		mix(key.colorFormat);
		mix(key.depthFormat);
		mix(key.sampleCount);
		mix(key.alphaBlendEnable ? 1ull : 0ull);
		mix(key.srcBlend);
		mix(key.dstBlend);
		mix(key.blendOp);
		mix(key.colorWriteMask);
		mix(key.vertexShader);
		mix(key.pixelShader);
		if (key.isFfp && key.vertexShader == RHI::kInvalidVertexShader)
		{
			mix(key.layout.fvfKey);
			mix(key.layout.stride);
			mix(key.layout.preTransformed ? 1ull : 0ull);
			mix(key.layout.attributeCount);
			for (uint32_t i = 0u; i < key.layout.attributeCount; ++i)
			{
				mix(static_cast<uint64_t>(key.layout.attributes[i].semantic));
				mix(static_cast<uint64_t>(key.layout.attributes[i].format));
				mix(key.layout.attributes[i].offset);
			}
		}
		return h;
	}
};

struct DepthStencilKey
{
	bool depthTestEnable = true;
	bool depthWriteEnable = true;
	uint8_t depthFunc = 0u;
	bool stencilEnable = false;
	uint8_t stencilFunc = 0u;
	uint8_t stencilFail = 0u;
	uint8_t stencilDepthFail = 0u;
	uint8_t stencilPass = 0u;
	uint8_t stencilReadMask = 0xffu;
	uint8_t stencilWriteMask = 0xffu;

	bool operator==(const DepthStencilKey &other) const
	{
		return std::memcmp(this, &other, sizeof(DepthStencilKey)) == 0;
	}
};

struct DepthStencilKeyHash
{
	size_t operator()(const DepthStencilKey &key) const
	{
		const uint8_t *bytes = reinterpret_cast<const uint8_t *>(&key);
		size_t h = 14695981039346656037ull;
		for (size_t i = 0; i < sizeof(DepthStencilKey); ++i)
		{
			h ^= bytes[i];
			h *= 1099511628211ull;
		}
		return h;
	}
};

MTLBlendFactor toMTLBlendFactorRgb(RHI::GfxBlendFactor factor)
{
	switch (factor)
	{
		case RHI::GfxBlendFactor::Zero:        return MTLBlendFactorZero;
		case RHI::GfxBlendFactor::One:         return MTLBlendFactorOne;
		case RHI::GfxBlendFactor::SrcColor:    return MTLBlendFactorSourceColor;
		case RHI::GfxBlendFactor::InvSrcColor: return MTLBlendFactorOneMinusSourceColor;
		case RHI::GfxBlendFactor::SrcAlpha:    return MTLBlendFactorSourceAlpha;
		case RHI::GfxBlendFactor::InvSrcAlpha: return MTLBlendFactorOneMinusSourceAlpha;
		case RHI::GfxBlendFactor::DstAlpha:    return MTLBlendFactorDestinationAlpha;
		case RHI::GfxBlendFactor::InvDstAlpha: return MTLBlendFactorOneMinusDestinationAlpha;
		case RHI::GfxBlendFactor::DstColor:    return MTLBlendFactorDestinationColor;
		case RHI::GfxBlendFactor::InvDstColor: return MTLBlendFactorOneMinusDestinationColor;
		default:                               return MTLBlendFactorOne;
	}
}

MTLBlendFactor toMTLBlendFactorAlpha(RHI::GfxBlendFactor factor)
{
	switch (factor)
	{
		case RHI::GfxBlendFactor::Zero:        return MTLBlendFactorZero;
		case RHI::GfxBlendFactor::One:         return MTLBlendFactorOne;
		case RHI::GfxBlendFactor::SrcColor:
		case RHI::GfxBlendFactor::SrcAlpha:    return MTLBlendFactorSourceAlpha;
		case RHI::GfxBlendFactor::InvSrcColor:
		case RHI::GfxBlendFactor::InvSrcAlpha: return MTLBlendFactorOneMinusSourceAlpha;
		case RHI::GfxBlendFactor::DstColor:
		case RHI::GfxBlendFactor::DstAlpha:    return MTLBlendFactorDestinationAlpha;
		case RHI::GfxBlendFactor::InvDstColor:
		case RHI::GfxBlendFactor::InvDstAlpha: return MTLBlendFactorOneMinusDestinationAlpha;
		default:                               return MTLBlendFactorOne;
	}
}

MTLBlendOperation toMTLBlendOp(RHI::GfxBlendOp op)
{
	switch (op)
	{
		case RHI::GfxBlendOp::Subtract:    return MTLBlendOperationSubtract;
		case RHI::GfxBlendOp::RevSubtract: return MTLBlendOperationReverseSubtract;
		case RHI::GfxBlendOp::Min:         return MTLBlendOperationMin;
		case RHI::GfxBlendOp::Max:         return MTLBlendOperationMax;
		case RHI::GfxBlendOp::Add:
		default:                           return MTLBlendOperationAdd;
	}
}

MTLCompareFunction toMTLCompareFunc(RHI::GfxCompareFunc func)
{
	switch (func)
	{
		case RHI::GfxCompareFunc::Never:        return MTLCompareFunctionNever;
		case RHI::GfxCompareFunc::Less:         return MTLCompareFunctionLess;
		case RHI::GfxCompareFunc::Equal:        return MTLCompareFunctionEqual;
		case RHI::GfxCompareFunc::LessEqual:    return MTLCompareFunctionLessEqual;
		case RHI::GfxCompareFunc::Greater:      return MTLCompareFunctionGreater;
		case RHI::GfxCompareFunc::NotEqual:     return MTLCompareFunctionNotEqual;
		case RHI::GfxCompareFunc::GreaterEqual: return MTLCompareFunctionGreaterEqual;
		default:                                return MTLCompareFunctionAlways;
	}
}

MTLStencilOperation toMTLStencilOp(RHI::GfxStencilOp op)
{
	switch (op)
	{
		case RHI::GfxStencilOp::Zero:     return MTLStencilOperationZero;
		case RHI::GfxStencilOp::Replace:  return MTLStencilOperationReplace;
		case RHI::GfxStencilOp::IncrSat:  return MTLStencilOperationIncrementClamp;
		case RHI::GfxStencilOp::DecrSat:  return MTLStencilOperationDecrementClamp;
		case RHI::GfxStencilOp::Invert:   return MTLStencilOperationInvert;
		case RHI::GfxStencilOp::IncrWrap: return MTLStencilOperationIncrementWrap;
		case RHI::GfxStencilOp::DecrWrap: return MTLStencilOperationDecrementWrap;
		default:                          return MTLStencilOperationKeep;
	}
}

MTLSamplerAddressMode toMTLAddressMode(RHI::GfxAddressMode mode)
{
	switch (mode)
	{
		case RHI::GfxAddressMode::Mirror: return MTLSamplerAddressModeMirrorRepeat;
		case RHI::GfxAddressMode::Clamp:
		case RHI::GfxAddressMode::Border: return MTLSamplerAddressModeClampToEdge;
		default:                          return MTLSamplerAddressModeRepeat;
	}
}

MTLPrimitiveType toMTLPrimitiveType(RHI::GfxPrimitiveTopology topology)
{
	switch (topology)
	{
		case RHI::GfxPrimitiveTopology::PointList:     return MTLPrimitiveTypePoint;
		case RHI::GfxPrimitiveTopology::LineList:      return MTLPrimitiveTypeLine;
		case RHI::GfxPrimitiveTopology::LineStrip:     return MTLPrimitiveTypeLineStrip;
		case RHI::GfxPrimitiveTopology::TriangleStrip: return MTLPrimitiveTypeTriangleStrip;
		case RHI::GfxPrimitiveTopology::TriangleList:
		default:                                       return MTLPrimitiveTypeTriangle;
	}
}

MTLPixelFormat toMTLPixelFormat(RHI::GfxPixelFormat format)
{
	switch (format)
	{
		case RHI::GfxPixelFormat::RGBA8Unorm:     return MTLPixelFormatRGBA8Unorm;
		case RHI::GfxPixelFormat::BGRA8Unorm:     return MTLPixelFormatBGRA8Unorm;
		case RHI::GfxPixelFormat::BC1RGBAUnorm:   return MTLPixelFormatBC1_RGBA;
		case RHI::GfxPixelFormat::BC2RGBAUnorm:   return MTLPixelFormatBC2_RGBA;
		case RHI::GfxPixelFormat::BC3RGBAUnorm:   return MTLPixelFormatBC3_RGBA;
		case RHI::GfxPixelFormat::BC7RGBAUnorm:   return MTLPixelFormatBC7_RGBAUnorm;
		case RHI::GfxPixelFormat::Depth24Stencil8: return MTLPixelFormatDepth32Float_Stencil8;
		default:                                  return MTLPixelFormatInvalid;
	}
}

bool isCompressedFormat(RHI::GfxPixelFormat format)
{
	return format == RHI::GfxPixelFormat::BC1RGBAUnorm ||
		format == RHI::GfxPixelFormat::BC2RGBAUnorm ||
		format == RHI::GfxPixelFormat::BC3RGBAUnorm ||
		format == RHI::GfxPixelFormat::BC7RGBAUnorm;
}

uint32_t attribLocationForSemantic(RHI::GfxVertexAttrSemantic semantic)
{
	switch (semantic)
	{
		case RHI::GfxVertexAttrSemantic::Position:
		case RHI::GfxVertexAttrSemantic::PositionRHW: return 0u;
		case RHI::GfxVertexAttrSemantic::Normal:      return 1u;
		case RHI::GfxVertexAttrSemantic::Diffuse:     return 2u;
		case RHI::GfxVertexAttrSemantic::Specular:    return 3u;
		case RHI::GfxVertexAttrSemantic::TexCoord0:   return 4u;
		case RHI::GfxVertexAttrSemantic::TexCoord1:   return 5u;
		case RHI::GfxVertexAttrSemantic::TexCoord2:   return 6u;
		case RHI::GfxVertexAttrSemantic::TexCoord3:   return 7u;
		default:                                      return 0u;
	}
}

MTLVertexFormat toMTLVertexFormat(RHI::GfxVertexAttrFormat format)
{
	switch (format)
	{
		case RHI::GfxVertexAttrFormat::Float1:     return MTLVertexFormatFloat;
		case RHI::GfxVertexAttrFormat::Float2:     return MTLVertexFormatFloat2;
		case RHI::GfxVertexAttrFormat::Float3:     return MTLVertexFormatFloat3;
		case RHI::GfxVertexAttrFormat::Float4:     return MTLVertexFormatFloat4;
		case RHI::GfxVertexAttrFormat::ColorBGRA8: return MTLVertexFormatUChar4Normalized;
		default:                                   return MTLVertexFormatFloat4;
	}
}

uint32_t fvfFlagsFromLayout(const RHI::GfxVertexLayout &layout)
{
	uint32_t flags = layout.preTransformed ? kMetalFvfFlag_PreTransformed : 0u;
	for (uint32_t i = 0u; i < layout.attributeCount; ++i)
	{
		const RHI::GfxVertexAttribute &attr = layout.attributes[i];
		switch (attr.semantic)
		{
			case RHI::GfxVertexAttrSemantic::Normal:   flags |= kMetalFvfFlag_HasNormal; break;
			case RHI::GfxVertexAttrSemantic::Diffuse:  flags |= kMetalFvfFlag_HasDiffuse; break;
			case RHI::GfxVertexAttrSemantic::Specular: flags |= kMetalFvfFlag_HasSpecular; break;
			case RHI::GfxVertexAttrSemantic::TexCoord0:
				if (attr.format == RHI::GfxVertexAttrFormat::Float2) flags |= kMetalFvfFlag_Tex0Is2D;
				break;
			case RHI::GfxVertexAttrSemantic::TexCoord1:
				if (attr.format == RHI::GfxVertexAttrFormat::Float2) flags |= kMetalFvfFlag_Tex1Is2D;
				break;
			case RHI::GfxVertexAttrSemantic::TexCoord2:
				if (attr.format == RHI::GfxVertexAttrFormat::Float2) flags |= kMetalFvfFlag_Tex2Is2D;
				break;
			case RHI::GfxVertexAttrSemantic::TexCoord3:
				if (attr.format == RHI::GfxVertexAttrFormat::Float2) flags |= kMetalFvfFlag_Tex3Is2D;
				break;
			default: break;
		}
	}
	return flags;
}

id<MTLDevice> selectBestMetalDevice()
{
	NSArray<id<MTLDevice>> *devices = MTLCopyAllDevices();
	if (devices && [devices count] > 0)
	{
		std::vector<GpuCandidate> candidates;
		std::vector<id<MTLDevice>> mappedDevices;
		candidates.reserve([devices count]);
		mappedDevices.reserve([devices count]);
		for (id<MTLDevice> dev in devices)
		{
			if (dev.isHeadless)
			{
				continue;
			}
			GpuCandidate candidate;
			candidate.name = dev.name ? [dev.name UTF8String] : "Metal GPU";
			if (@available(macOS 10.15, *))
			{
				candidate.kind = dev.hasUnifiedMemory ? GpuDeviceKind::Integrated : GpuDeviceKind::Discrete;
			}
			else
			{
				candidate.kind = dev.isLowPower ? GpuDeviceKind::Integrated : GpuDeviceKind::Discrete;
			}
			candidate.dedicatedVideoMemory = static_cast<uint64_t>(dev.recommendedMaxWorkingSetSize);
			candidates.push_back(candidate);
			mappedDevices.push_back(dev);
		}
		if (!candidates.empty())
		{
			const int best = chooseBestGpu(candidates.data(), candidates.size());
			if (best >= 0 && static_cast<size_t>(best) < mappedDevices.size())
			{
				return mappedDevices[static_cast<size_t>(best)];
			}
		}
	}
	return MTLCreateSystemDefaultDevice();
}

bool viewportsEqual(const RHI::GfxViewport &a, const RHI::GfxViewport &b)
{
	return a.x == b.x &&
		a.y == b.y &&
		a.width == b.width &&
		a.height == b.height &&
		a.minZ == b.minZ &&
		a.maxZ == b.maxZ;
}

uint64_t makeDepthKey(uint32_t width, uint32_t height, uint32_t sampleCount)
{
	return (static_cast<uint64_t>(width) << 36) |
		(static_cast<uint64_t>(height) << 8) |
		static_cast<uint64_t>(sampleCount & 0xffu);
}

struct MTLTextureResource
{
	id<MTLTexture> texture = nil;
	RHI::GfxTextureDesc desc;
	MTLPixelFormat mtlFormat = MTLPixelFormatInvalid;
	bool holdsHdr = false; // the finished picture, on its way to the screen, with light above white
};

struct PooledBuffer
{
	id<MTLBuffer> buffer = nil;
	uint64_t lastUsedFrame = 0u;
};

struct MTLBufferResource
{
	id<MTLBuffer> buffer = nil;
	RHI::GfxBufferDesc desc;
	std::vector<PooledBuffer> pool;
	size_t activePoolIndex = 0u;
	bool isPrivate = false;
	bool mapped = false;
	uint64_t version = 0u; // Fire & Manoeuvre: bumped on every content update (ray-tracing mesh cache)
};

struct MTLCustomPixelShader
{
	id<MTLLibrary> library = nil;
	id<MTLFunction> function = nil;
	// Fire & Manoeuvre: the version for the ground with surface relief (compiled when first needed).
	std::string msl;
	id<MTLLibrary> famTerrainLibrary = nil;
	id<MTLFunction> famTerrainFunction = nil;
	bool famTerrainFailed = false;
};

struct MTLCustomVertexShader
{
	id<MTLLibrary> library = nil;
	id<MTLFunction> function = nil;
	std::vector<MetalVsInputElement> inputs;
};

struct FrameRingResources
{
	id<MTLBuffer> uniformBuffer = nil;
	size_t uniformOffset = 0u;
	std::vector<id<MTLBuffer>> overflowUniformBuffers;
	id<MTLBuffer> canonicalBuffer = nil;
	size_t canonicalCapacity = 0u;
	size_t canonicalOffset = 0u;
	std::vector<id<MTLBuffer>> overflowCanonicalBuffers;
	std::vector<id<MTLBuffer>> transientBuffers;
};

} // namespace

// Fire & Manoeuvre: sun-shadow math ----------------------------------------------
namespace
{
// D3D row-major 4x4 helpers (row vectors: v' = v * M).
void famMatMul(const float *a, const float *b, float *out)
{
	float r[16];
	for (int i = 0; i < 4; ++i)
	{
		for (int j = 0; j < 4; ++j)
		{
			r[i * 4 + j] = a[i * 4 + 0] * b[0 * 4 + j] + a[i * 4 + 1] * b[1 * 4 + j] +
				a[i * 4 + 2] * b[2 * 4 + j] + a[i * 4 + 3] * b[3 * 4 + j];
		}
	}
	std::memcpy(out, r, sizeof(r));
}

bool famMatInverse(const float *m, float *out)
{
	float inv[16];
	inv[0] = m[5] * m[10] * m[15] - m[5] * m[11] * m[14] - m[9] * m[6] * m[15] + m[9] * m[7] * m[14] + m[13] * m[6] * m[11] - m[13] * m[7] * m[10];
	inv[4] = -m[4] * m[10] * m[15] + m[4] * m[11] * m[14] + m[8] * m[6] * m[15] - m[8] * m[7] * m[14] - m[12] * m[6] * m[11] + m[12] * m[7] * m[10];
	inv[8] = m[4] * m[9] * m[15] - m[4] * m[11] * m[13] - m[8] * m[5] * m[15] + m[8] * m[7] * m[13] + m[12] * m[5] * m[11] - m[12] * m[7] * m[9];
	inv[12] = -m[4] * m[9] * m[14] + m[4] * m[10] * m[13] + m[8] * m[5] * m[14] - m[8] * m[6] * m[13] - m[12] * m[5] * m[10] + m[12] * m[6] * m[9];
	inv[1] = -m[1] * m[10] * m[15] + m[1] * m[11] * m[14] + m[9] * m[2] * m[15] - m[9] * m[3] * m[14] - m[13] * m[2] * m[11] + m[13] * m[3] * m[10];
	inv[5] = m[0] * m[10] * m[15] - m[0] * m[11] * m[14] - m[8] * m[2] * m[15] + m[8] * m[3] * m[14] + m[12] * m[2] * m[11] - m[12] * m[3] * m[10];
	inv[9] = -m[0] * m[9] * m[15] + m[0] * m[11] * m[13] + m[8] * m[1] * m[15] - m[8] * m[3] * m[13] - m[12] * m[1] * m[11] + m[12] * m[3] * m[9];
	inv[13] = m[0] * m[9] * m[14] - m[0] * m[10] * m[13] - m[8] * m[1] * m[14] + m[8] * m[2] * m[13] + m[12] * m[1] * m[10] - m[12] * m[2] * m[9];
	inv[2] = m[1] * m[6] * m[15] - m[1] * m[7] * m[14] - m[5] * m[2] * m[15] + m[5] * m[3] * m[14] + m[13] * m[2] * m[7] - m[13] * m[3] * m[6];
	inv[6] = -m[0] * m[6] * m[15] + m[0] * m[7] * m[14] + m[4] * m[2] * m[15] - m[4] * m[3] * m[14] - m[12] * m[2] * m[7] + m[12] * m[3] * m[6];
	inv[10] = m[0] * m[5] * m[15] - m[0] * m[7] * m[13] - m[4] * m[1] * m[15] + m[4] * m[3] * m[13] + m[12] * m[1] * m[7] - m[12] * m[3] * m[5];
	inv[14] = -m[0] * m[5] * m[14] + m[0] * m[6] * m[13] + m[4] * m[1] * m[14] - m[4] * m[2] * m[13] - m[12] * m[1] * m[6] + m[12] * m[2] * m[5];
	inv[3] = -m[1] * m[6] * m[11] + m[1] * m[7] * m[10] + m[5] * m[2] * m[11] - m[5] * m[3] * m[10] - m[9] * m[2] * m[7] + m[9] * m[3] * m[6];
	inv[7] = m[0] * m[6] * m[11] - m[0] * m[7] * m[10] - m[4] * m[2] * m[11] + m[4] * m[3] * m[10] + m[8] * m[2] * m[7] - m[8] * m[3] * m[6];
	inv[11] = -m[0] * m[5] * m[11] + m[0] * m[7] * m[9] + m[4] * m[1] * m[11] - m[4] * m[3] * m[9] - m[8] * m[1] * m[7] + m[8] * m[3] * m[5];
	inv[15] = m[0] * m[5] * m[10] - m[0] * m[6] * m[9] - m[4] * m[1] * m[10] + m[4] * m[2] * m[9] + m[8] * m[1] * m[6] - m[8] * m[2] * m[5];
	const float det = m[0] * inv[0] + m[1] * inv[4] + m[2] * inv[8] + m[3] * inv[12];
	if (std::fabs(det) < 1e-20f)
	{
		return false;
	}
	for (int i = 0; i < 16; ++i)
	{
		out[i] = inv[i] / det;
	}
	return true;
}

void famTransform(const float *m, const float v[4], float out[4])
{
	for (int j = 0; j < 4; ++j)
	{
		out[j] = v[0] * m[0 * 4 + j] + v[1] * m[1 * 4 + j] + v[2] * m[2 * 4 + j] + v[3] * m[3 * 4 + j];
	}
}

struct FamVec3
{
	float x, y, z;
};
inline FamVec3 famSub(FamVec3 a, FamVec3 b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
inline float famDot(FamVec3 a, FamVec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FamVec3 famCross(FamVec3 a, FamVec3 b) { return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x }; }
inline FamVec3 famNormalize(FamVec3 v)
{
	const float l = std::sqrt(famDot(v, v));
	return (l > 1e-8f) ? FamVec3{ v.x / l, v.y / l, v.z / l } : FamVec3{ 0.0f, 0.0f, -1.0f };
}

inline float famSmoothstep(float e0, float e1, float x)
{
	const float t = std::clamp((x - e0) / (e1 - e0), 0.0f, 1.0f);
	return t * t * (3.0f - 2.0f * t);
}

// GeneralsX @feature Jarrod Strachan 25/12/2026 A nuclear blast t seconds after it went off (R comes in as how far it reaches).
// The cloud: lean = distance of the cap's roll from the axis and how thick the roll is, H = how high the middle of the cap is,
// tint = the stem's radius, how much of the cap is there, the roll's turn. The wall of dust: lean = how far out it is and
// how deep, H = -1, tint = its height, 0, its turn.
inline void famNuclearInfo(Metal::PFXPlumeInfo &p, bool wall, float t, float life, float amount, float strength)
{
	const float reach = p.R, size = std::clamp(reach * 1.05f, 120.0f, 250.0f);
	const float end = famSmoothstep(0.45f, 1.0f, t / life);
	p.unused = wall ? 2.0f : 1.0f;
	p.dark = wall ? 0.3f : 0.62f;
	float wide = 0.0f;
	if (wall)
	{
		const float out = 1.0f - std::exp(-t / 1.5f);
		p.lean[0] = reach * 1.05f * out + 6.0f;
		p.lean[1] = 9.0f + reach * 0.085f * out;
		p.H = -1.0f;
		p.tint[0] = (7.0f + size * 0.13f * out) * (1.0f + 0.03f * t);
		p.tint[2] = p.lean[0] / (p.tint[0] * 1.6f); // (it rolls over the ground)
		p.earth = 0.8f;
		p.erode = famSmoothstep(0.25f, 1.0f, t / life) * 0.6f;
		p.dens = 0.11f * amount * famSmoothstep(0.0f, 0.25f, t) * (1.0f - famSmoothstep(0.35f, 1.0f, t / life));
		p.heat = 0.35f * std::exp(-t / 0.5f);
		wide = p.lean[0] + p.lean[1] * 1.6f;
		p.R = p.lean[1];
		p.lo[2] = p.c[2] - 45.0f; // (the ground is uneven)
		p.hi[2] = p.c[2] + 45.0f + p.tint[0] * 1.5f;
	}
	else
	{
		const float rise = 1.0f - std::exp(-t / 2.3f), spread = 1.0f - std::exp(-t / 3.6f);
		p.H = size * (0.12f + 0.68f * rise) + 1.2f * t;
		p.lean[0] = size * (0.05f + 0.21f * spread) + 0.6f * t;
		p.lean[1] = size * (0.10f + 0.09f * spread) * famSmoothstep(-0.05f, 0.25f, t) + 0.25f * t;
		p.tint[0] = size * (0.08f + 0.04f * spread);
		p.tint[1] = 1.0f;
		p.tint[2] = 1.6f * t * std::exp(-t / 14.0f) + 0.0f;
		p.erode = end * 0.5f;
		p.dens = 0.16f * (0.5f + 0.5f * strength) * amount * famSmoothstep(0.0f, 0.08f, t) * (1.0f - 0.97f * famSmoothstep(0.55f, 1.0f, t / life)) * (1.0f - famSmoothstep(0.9f, 1.0f, t / life));
		p.heat = 2.6f * std::exp(-t / 1.5f) + 0.75f * std::exp(-t / 4.5f);
		p.earth = 0.45f;
		wide = (p.lean[0] + p.lean[1]) * 1.3f;
		p.R = p.lean[1];
		p.lo[2] = p.c[2] - 4.0f;
		p.hi[2] = p.c[2] + p.H + p.lean[1] * 1.7f;
	}
	for (int k = 0; k < 2; ++k)
	{
		p.lo[k] = p.c[k] - wide;
		p.hi[k] = p.c[k] + wide;
	}
}

// GeneralsX @performance Jarrod Strachan 24/12/2026 What every plume is like in this frame: how large, how thick, where.
// Every pixel of the smoke used to work this out for all of them.
inline void famPlumeInfo(Metal::PFXPlumeUniforms &u, uint32_t count)
{
	const auto smoothstep = [](float from, float to, float v)
	{
		const float t = std::clamp((v - from) / (to - from), 0.0f, 1.0f);
		return t * t * (3.0f - 2.0f * t);
	};
	const float strength = u.skyColor[3];
	for (uint32_t i = 0u; i < count; ++i)
	{
		const float *const a = u.plumes + i * 12u, *const b = a + 4, *const c = a + 8;
		Metal::PFXPlumeInfo &p = u.info[i];
		p = {};
		p.R = a[3];
		p.H = b[0];
		p.age = b[1];
		p.seed = b[3];
		p.dark = c[2];
		p.c[0] = a[0]; p.c[1] = a[1]; p.c[2] = a[2];
		const float nuclear = u.plumeLight[i * 4u + 3u];
		if (nuclear > 0.5f)
		{
			famNuclearInfo(p, nuclear > 1.5f, b[1], (std::max)(b[2], 1.0f), c[1], strength);
			for (int k = 0; k < 3; ++k)
			{
				p.local[k] = (std::min)(u.plumeLight[i * 4u + k], 3.0f);
			}
			continue;
		}
		if (p.H < -1.5f)
		{
			// Gas: a low, thin cloud that hangs where the game says it is. Its thickness goes down
			// with its size, so what stands in it always shows through.
			p.gas = 1.0f;
			p.tint[0] = c[0]; p.tint[1] = b[2]; p.tint[2] = c[2];
			p.R *= 1.3f; // (its edge is ragged: this fills the ground the gas covers)
			p.c[2] += p.R * 0.2f;
			p.dens = 2.1f * c[1] / p.R;
			p.erode = 0.12f;
			p.dark = 0.0f;
		}
		else if (p.H < 0.0f)
		{
			// Dust kicked up by a vehicle or thrown out by a blast: a low, flat puff that billows
			// out over the ground, settles a little higher and thins away. Thrown dust slides out
			// with the blast (its centre is moved with the plume), and the wind carries it.
			const float t = b[1], L = (std::max)(b[2], 0.5f), R0 = a[3];
			const float grow = 1.0f - std::exp(-t / 0.9f);
			p.R = R0 * (0.45f + 1.0f * grow) * (1.0f + 0.08f * t);
			p.c[2] = a[2] + p.R * 0.3f + 1.5f * t;
			p.erode = smoothstep(0.3f, 1.0f, t / L) * 0.85f;
			// Fades in as it billows up and out (a new puff never pops in), thins away at the end.
			p.dens = 0.32f * c[1] * smoothstep(0.0f, 0.5f, t) * (1.0f - smoothstep(0.55f, 1.0f, t / L));
			p.earth = c[3];
			if (c[3] < 0.0f)
			{
				// Spray where a blast hit water (earth < 0): white water shoots up in a column and
				// falls back, breaking up as it goes.
				p.R = R0 * (0.45f + 0.75f * (1.0f - std::exp(-t / 0.25f)));
				const float up = R0 * 2.6f * (t / 0.6f) * std::exp(1.0f - t / 0.6f);
				p.c[2] = a[2] + p.R * 0.5f + up;
				p.erode = smoothstep(0.2f, 1.0f, t / L) * 0.9f;
				p.dens = 0.45f * c[1] * smoothstep(0.0f, 0.08f, t) * (1.0f - smoothstep(0.35f, 1.0f, t / L));
			}
		}
		else if (p.H <= 0.0f)
		{
			// Explosion cloud: grows fast, then rises, spreads and drifts on the wind while it thins.
			const float t = b[1], L = (std::max)(b[2], 1.0f), R0 = a[3];
			const float grow = 1.0f - std::exp(-t * 2.5f);
			p.R = R0 * (0.45f + 0.55f * grow) * (1.0f + 0.035f * t);
			const float rise = (8.0f + R0 * 0.25f) * (L * 0.5f) * (1.0f - std::exp(-t / (L * 0.5f)));
			// (The wind's carry is added up frame by frame and already in its position.)
			p.c[2] = a[2] + R0 * 0.35f + rise;
			// It dissipates by tearing apart from the edges inward; only the last wisps fade out.
			p.erode = smoothstep(0.3f, 1.0f, t / L) * 0.8f;
			p.dens = 0.2f * strength * c[1] * smoothstep(0.0f, 0.12f, t) * (1.0f - smoothstep(0.8f, 1.0f, t / L));
			p.heat = c[0] * (std::exp(-t * 2.2f) + 0.12f * std::exp(-t * 0.5f));
			p.earth = c[3];
		}
		else
		{
			// Column: hot smoke shoots up (about 30 units a second) and only bends over higher up. It
			// leaves the source and rides the wind, so it bends downwind, and a moving source (a
			// burning vehicle) leaves its smoke behind as a trail.
			p.lean[0] = (u.wind[0] - 0.6f * b[2]) / 30.0f;
			p.lean[1] = (u.wind[1] - 0.6f * c[3]) / 30.0f;
			const float length = std::hypot(p.lean[0], p.lean[1]);
			if (length > 0.45f)
			{
				p.lean[0] *= 0.45f / length;
				p.lean[1] *= 0.45f / length;
			}
			p.erode = std::clamp(1.0f - c[1] / 0.45f, 0.0f, 1.0f) * 0.7f; // a dying fire's smoke thins into wisps
			p.dens = 0.15f * strength * c[1];
			p.heat = c[0];
		}
		// Fires and flashes nearby light the smoke from inside and below: worked out from every light in
		// the scene, and eased from frame to frame so the smoke never switches (famPlumeLights).
		for (int k = 0; k < 3; ++k)
		{
			p.local[k] = (std::min)(u.plumeLight[i * 4u + k], 3.0f);
		}
		if (p.H <= 0.0f)
		{
			for (int k = 0; k < 3; ++k)
			{
				const float half = p.R * ((p.gas > 0.0f && k == 2) ? 0.65f : 1.15f);
				p.lo[k] = p.c[k] - half;
				p.hi[k] = p.c[k] + half;
			}
		}
		else
		{
			for (int k = 0; k < 2; ++k)
			{
				const float top = p.c[k] + p.lean[k] * p.H, wide = p.R * 2.6f;
				p.lo[k] = (std::min)(p.c[k] - p.R, top - wide);
				p.hi[k] = (std::max)(p.c[k] + p.R, top + wide);
			}
			p.lo[2] = p.c[2] - 2.0f;
			p.hi[2] = p.c[2] + p.H;
		}
	}
}

// Fire & Manoeuvre: the light each volumetric plume gets from the fires and flashes around it.
// Worked out here from every point light in the scene. (The shader used to get only the first
// 16 lights in the list, whose order and length change every frame with fireballs, burning
// debris and muzzle flashes, so a fire's light dropped in and out of its own smoke: the column
// switched between lit and unlit.) Each plume's light is then eased from frame to frame, so a
// light that comes or goes brightens or dims the smoke over a moment instead of at once.
// The point it is measured at matches famPlumeInfo(): a column a little above its
// base, a cloud or a dust puff at its centre. Spotlights (headlights) are left out.
inline void famPlumeLights(const GeneralsX::Graphics::PostFXSettings &s, uint32_t count, float *out)
{
	using GeneralsX::Graphics::PostFXLight;
	using GeneralsX::Graphics::PostFXPlume;
	struct Eased { float rgb[3]; float seen; };
	static std::unordered_map<uint32_t, Eased> s_eased;
	static float s_last = -1.0f;
	const float now = s.timeSeconds;
	float dt = now - s_last;
	if (s_last < 0.0f || dt < 0.0f)
	{
		s_eased.clear(); // first frame, or the clock wrapped
		dt = 0.0f;
	}
	dt = (std::min)(dt, 0.5f);
	s_last = now;
	for (uint32_t i = 0u; i < count; ++i)
	{
		const PostFXPlume &pl = s.plume[i];
		const float R0 = pl.radius, t = (std::max)(pl.age, 0.0f);
		float rz = 0.0f;
		uint32_t kind = 0u;
		if (pl.gas)
		{
			rz = R0 * 0.25f;
			kind = 5u;
		}
		else if (pl.nuclear != 0)
		{
			rz = (pl.nuclear == 1) ? std::clamp(R0 * 1.05f, 120.0f, 250.0f) * 0.6f * (1.0f - std::exp(-t / 2.3f)) : 10.0f;
			kind = 5u + static_cast<uint32_t>(pl.nuclear);
		}
		else if (pl.height > 0.0f)
		{
			rz = R0 * 1.5f; // column
			kind = 1u;
		}
		else if (pl.height == 0.0f)
		{
			const float L = (std::max)(pl.life, 1.0f); // explosion cloud
			rz = R0 * 0.35f + (8.0f + R0 * 0.25f) * (L * 0.5f) * (1.0f - std::exp(-t / (L * 0.5f)));
			kind = 2u;
		}
		else if (pl.earth < 0.0f)
		{
			const float R = R0 * (0.45f + 0.75f * (1.0f - std::exp(-t / 0.25f))); // water spray
			rz = R * 0.5f + R0 * 2.6f * (t / 0.6f) * std::exp(1.0f - t / 0.6f);
			kind = 3u;
		}
		else
		{
			const float R = R0 * (0.45f + (1.0f - std::exp(-t / 0.9f))) * (1.0f + 0.08f * t); // dust
			rz = R * 0.3f + 1.5f * t;
			kind = 4u;
		}
		const float ref[3] = { pl.position[0], pl.position[1], pl.position[2] + rz };
		float target[3] = { 0.0f, 0.0f, 0.0f };
		for (uint32_t j = 0u; j < s.lightCount && j < GeneralsX::Graphics::kMaxPostFXLights; ++j)
		{
			const PostFXLight &l = s.lights[j];
			if (l.spotCos > 0.0f)
				continue;
			const float dx = l.position[0] - ref[0], dy = l.position[1] - ref[1], dz = l.position[2] - ref[2];
			const float reach = (std::max)(l.outerRadius, l.innerRadius + 1.0f) * 1.3f;
			const float d2 = dx * dx + dy * dy + dz * dz;
			if (d2 >= reach * reach)
				continue;
			const float att = 1.0f - famSmoothstep(l.innerRadius, reach, std::sqrt(d2));
			for (int c = 0; c < 3; ++c)
				target[c] += l.color[c] * att * att;
		}
		for (int c = 0; c < 3; ++c)
			target[c] = (std::min)(target[c], 3.0f);
		uint32_t key = 0u;
		std::memcpy(&key, &pl.seed, sizeof(key));
		key ^= kind * 0x9E3779B9u;
		auto it = s_eased.find(key);
		if (it == s_eased.end())
		{
			// A new plume starts with the light it is in (a cloud lit by its own fireball).
			Eased e;
			e.rgb[0] = target[0]; e.rgb[1] = target[1]; e.rgb[2] = target[2];
			e.seen = now;
			it = s_eased.emplace(key, e).first;
		}
		else
		{
			Eased &e = it->second;
			const float cur = 0.2126f * e.rgb[0] + 0.7152f * e.rgb[1] + 0.0722f * e.rgb[2];
			const float tgt = 0.2126f * target[0] + 0.7152f * target[1] + 0.0722f * target[2];
			// Brightens over about a fifth of a second (a flash still reads as a flash), dims over half a second.
			const float k = 1.0f - std::exp(-dt / ((tgt > cur) ? 0.2f : 0.5f));
			for (int c = 0; c < 3; ++c)
				e.rgb[c] += (target[c] - e.rgb[c]) * k;
			e.seen = now;
		}
		out[i * 4u + 0u] = it->second.rgb[0];
		out[i * 4u + 1u] = it->second.rgb[1];
		out[i * 4u + 2u] = it->second.rgb[2];
		out[i * 4u + 3u] = 0.0f;
	}
	for (auto it = s_eased.begin(); it != s_eased.end();)
		it = (now - it->second.seen > 3.0f) ? s_eased.erase(it) : std::next(it);
}

// Dynamic sky uniforms (shared by the reflection and atmosphere passes).
inline void famSkyUniforms(const GeneralsX::Graphics::PostFXSettings &s, float sky[4], float sky2[4])
{
	sky[0] = s.dynamicSky ? (std::max)(s.skyStrength, 0.0f) : 0.0f;
	sky[1] = s.night;
	sky[2] = s.overcast;
	sky[3] = s.cloudCover;
	sky2[0] = s.windOffset[0];
	sky2[1] = s.windOffset[1];
	sky2[2] = s.lightning;
	sky2[3] = s.timeSeconds;
}

// Fits an orthographic sun projection around the part of the world the camera can
// see (frustum clipped at the ground plane), snapped to whole shadow-map texels so
// the shadows do not shimmer as the camera pans.
struct FamSunFit
{
	float lightViewProj[16];
	float invViewProj[16];
	float camPos[3];
	float texelWorld;
	float depthRange;
};

bool famFitSunShadow(const float *view, const float *proj, const float sunDir[3], uint32_t mapSize, FamSunFit &fit)
{
	float vp[16];
	famMatMul(view, proj, vp);
	if (!famMatInverse(vp, fit.invViewProj))
	{
		return false;
	}
	float invView[16];
	if (!famMatInverse(view, invView))
	{
		return false;
	}
	fit.camPos[0] = invView[12];
	fit.camPos[1] = invView[13];
	fit.camPos[2] = invView[14];

	const FamVec3 f = famNormalize({ sunDir[0], sunDir[1], sunDir[2] });
	const FamVec3 up = (std::fabs(f.z) > 0.99f) ? FamVec3{ 0.0f, 1.0f, 0.0f } : FamVec3{ 0.0f, 0.0f, 1.0f };
	const FamVec3 r = famNormalize(famCross(up, f));
	const FamVec3 u = famCross(f, r);

	const float kGroundZ = -20.0f;     // world terrain never goes below 0
	const float kMaxDistance = 3500.0f;
	float minX = 1e30f, minY = 1e30f, minZ = 1e30f, maxX = -1e30f, maxY = -1e30f, maxZ = -1e30f;
	auto addPoint = [&](FamVec3 p) {
		const float lx = famDot(p, r), ly = famDot(p, u), lz = famDot(p, f);
		minX = (std::min)(minX, lx); maxX = (std::max)(maxX, lx);
		minY = (std::min)(minY, ly); maxY = (std::max)(maxY, ly);
		minZ = (std::min)(minZ, lz); maxZ = (std::max)(maxZ, lz);
	};
	for (int c = 0; c < 4; ++c)
	{
		const float x = (c & 1) ? 1.0f : -1.0f;
		const float y = (c & 2) ? 1.0f : -1.0f;
		const float nearClip[4] = { x, y, 0.0f, 1.0f };
		const float farClip[4] = { x, y, 1.0f, 1.0f };
		float n4[4], f4[4];
		famTransform(fit.invViewProj, nearClip, n4);
		famTransform(fit.invViewProj, farClip, f4);
		if (std::fabs(n4[3]) < 1e-8f || std::fabs(f4[3]) < 1e-8f)
		{
			return false;
		}
		const FamVec3 pn = { n4[0] / n4[3], n4[1] / n4[3], n4[2] / n4[3] };
		FamVec3 pf = { f4[0] / f4[3], f4[1] / f4[3], f4[2] / f4[3] };
		FamVec3 d = famSub(pf, pn);
		if (d.z < -1e-4f && pf.z < kGroundZ)
		{
			const float t = (kGroundZ - pn.z) / d.z;
			if (t > 0.0f && t < 1.0f)
			{
				pf = { pn.x + d.x * t, pn.y + d.y * t, pn.z + d.z * t };
				d = famSub(pf, pn);
			}
		}
		const float len = std::sqrt(famDot(d, d));
		if (len > kMaxDistance)
		{
			const float k = kMaxDistance / len;
			pf = { pn.x + d.x * k, pn.y + d.y * k, pn.z + d.z * k };
		}
		addPoint(pn);
		addPoint(pf);
	}

	float extent = (std::max)(maxX - minX, maxY - minY) * 1.06f;
	extent = std::ceil(extent / 64.0f) * 64.0f;
	if (extent < 64.0f)
	{
		return false;
	}
	fit.texelWorld = extent / static_cast<float>(mapSize);
	const float cx = std::floor(((minX + maxX) * 0.5f) / fit.texelWorld) * fit.texelWorld;
	const float cy = std::floor(((minY + maxY) * 0.5f) / fit.texelWorld) * fit.texelWorld;
	const float L = cx - extent * 0.5f, R = cx + extent * 0.5f;
	const float B = cy - extent * 0.5f, T = cy + extent * 0.5f;
	const float N = minZ - 1500.0f; // casters between the sun and the visible ground
	const float F = maxZ + 20.0f;
	fit.depthRange = F - N;

	const float lightView[16] = {
		r.x, u.x, f.x, 0.0f,
		r.y, u.y, f.y, 0.0f,
		r.z, u.z, f.z, 0.0f,
		0.0f, 0.0f, 0.0f, 1.0f };
	const float lightProj[16] = {
		2.0f / (R - L), 0.0f, 0.0f, 0.0f,
		0.0f, 2.0f / (T - B), 0.0f, 0.0f,
		0.0f, 0.0f, 1.0f / (F - N), 0.0f,
		-(R + L) / (R - L), -(T + B) / (T - B), -N / (F - N), 1.0f };
	famMatMul(lightView, lightProj, fit.lightViewProj);
	return true;
}
} // namespace

struct MetalBackend::Impl
{
	std::string *externalErrorSink = nullptr;
	SDL_Window *window = nullptr;
#ifdef __OBJC__
#ifdef SAGE_USE_SDL3
	SDL_MetalView metalView = nullptr;
#endif
	NSView *embeddedMetalView = nil;
#endif
	CAMetalLayer *metalLayer = nil;
	id<MTLDevice> device = nil;
	id<MTLCommandQueue> commandQueue = nil;
	id<MTLLibrary> shaderLibrary = nil;
	id<MTLFunction> canonicalVS = nil;
	id<MTLFunction> ffpVS = nil;
	id<MTLFunction> combinerFS = nil;

	id<MTLTexture> whiteTexture = nil;
	id<MTLTexture> gammaTexture = nil;
	bool gammaEnabled = false;

	id<MTLTexture> mainDepthTexture = nil;
	uint32_t mainDepthW = 0u;
	uint32_t mainDepthH = 0u;
	id<MTLTexture> msaaColorTexture = nil;
	id<MTLTexture> msaaDepthTexture = nil;
	uint32_t msaaW = 0u;
	uint32_t msaaH = 0u;
	uint32_t msaaSamples = 0u;
	std::unordered_map<uint64_t, id<MTLTexture>> offscreenDepthCache;

	// Fire & Manoeuvre: native post-processing state.
	std::unordered_map<RHI::TextureHandle, id<MTLTexture>> sceneDepthForColor; // last depth attached to each offscreen colour target
	id<MTLLibrary> postFXLibrary = nil;
	bool postFXCompileFailed = false;
	std::unordered_map<std::string, id<MTLRenderPipelineState>> postFXPipelines;
	id<MTLSamplerState> postFXLinear = nil;
	id<MTLSamplerState> postFXPoint = nil;
	id<MTLDepthStencilState> postFXNoDepth = nil;
	std::array<id<MTLTexture>, 2> postFXAO = {};
	std::array<id<MTLTexture>, 5> postFXBloom = {};
	id<MTLTexture> postFXComposite = nil;
	// Auto exposure: average brightness 64x64 -> 1x1, and the adapted exposure (ping-pong).
	id<MTLTexture> lumTex[4] = { nil, nil, nil, nil };
	id<MTLTexture> adaptTex[2] = { nil, nil };
	uint32_t adaptIndex = 0u;
	bool exposureValid = false;
	std::chrono::steady_clock::time_point exposureLast;
	id<MTLTexture> postFXShadow = nil;
	uint32_t postFXW = 0u;
	uint32_t postFXH = 0u;

	// Fire & Manoeuvre: sun shadow maps. Solid 3D draws into the post-FX scene target
	// are recorded while the scene is drawn and re-rendered from the sun before the
	// post-processing chain runs.
	// Fire & Manoeuvre: graphics profiler. Every render pass gets GPU timestamps at its
	// start and end; a summary is written to ~/Library/Logs/FireAndManoeuvre/graphics-perf.log
	// every few seconds so slow frames can be traced to a pass. FAM_GRAPHICS_PROFILER=0 turns it off.
	struct PerfRange
	{
		const char *label;
		uint32_t sample;   // start sample; end is sample + 1
	};
	struct PerfFrameStats
	{
		double cpuPostFXMs = 0.0, cpuAccelMs = 0.0, waitMs = 0.0;
		uint32_t waves = 0u, flashes = 0u, unjittered = 0u;
		uint32_t casters = 0u, marked = 0u, moved = 0u, movedShapes = 0u, rtInstances = 0u, rtChanging = 0u, rtNewMeshes = 0u, lights = 0u, waterDraws = 0u;
		uint32_t shaken = 0u, restarts = 0u, cameraMoved = 0u;
		uint64_t rtTriangles = 0u;
	};
	struct PerfAccum
	{
		std::map<std::string, double> gpuMs;
		double gpuTotalMs = 0.0, gpuLabelledMs = 0.0;
		uint32_t gpuFrames = 0u;
		uint64_t lastEnd = 0u; // end of the last timed pass of the previous frame (carried across frames)
	};
	static constexpr uint32_t kPerfSamples = 512u;
	bool perfChecked = false;
	bool perfEnabled = false;
	std::array<id<MTLCounterSampleBuffer>, kFramesInFlight> perfBuffers = {};
	std::array<std::vector<PerfRange>, kFramesInFlight> perfRanges = {};
	PerfFrameStats perfFrame = {};
	std::map<std::string, uint32_t> perfPauses; // how often drawing was broken off in the middle of a pass, by reason
	PostFXSettings perfSettings = {};
	bool perfHaveSettings = false;
	std::chrono::steady_clock::time_point perfLastPresent = {}, perfPeriodStart = {}, perfStart = {};
	std::shared_ptr<std::mutex> perfMutex = std::make_shared<std::mutex>();
	std::shared_ptr<PerfAccum> perfAccum = std::make_shared<PerfAccum>();
	PerfFrameStats perfCpuSum = {};
	double perfFrameMsSum = 0.0, perfFrameMsMax = 0.0;
	uint32_t perfCpuFrames = 0u;
	FILE *perfLog = nullptr;

	void perfInit()
	{
		perfChecked = true;
		const char *off = getenv("FAM_GRAPHICS_PROFILER");
		if ((off && off[0] == '0') || ![device supportsCounterSampling:MTLCounterSamplingPointAtStageBoundary])
		{
			return;
		}
		id<MTLCounterSet> timestamps = nil;
		for (id<MTLCounterSet> set in device.counterSets)
		{
			if ([set.name isEqualToString:MTLCommonCounterSetTimestamp])
			{
				timestamps = set;
			}
		}
		if (!timestamps)
		{
			return;
		}
		MTLCounterSampleBufferDescriptor *desc = [MTLCounterSampleBufferDescriptor new];
		desc.counterSet = timestamps;
		desc.sampleCount = kPerfSamples;
		desc.storageMode = MTLStorageModeShared;
		for (auto &buf : perfBuffers)
		{
			NSError *err = nil;
			buf = [device newCounterSampleBufferWithDescriptor:desc error:&err];
			if (!buf)
			{
				return;
			}
		}
		if (const std::string &dir = logFolder(); !dir.empty())
			perfLog = fopen((dir + "/graphics-perf.log").c_str(), "w");
		perfEnabled = perfLog != nullptr;
		if (perfEnabled)
		{
			perfStart = std::chrono::steady_clock::now();
			fprintf(perfLog, "Fire & Manoeuvre graphics profile (%s). Times are per-frame averages over each period.\n",
				[[device name] UTF8String]);
			fflush(perfLog);
		}
	}

	// Asks the GPU to time the render pass described by rpd.
	void perfAttach(MTLRenderPassDescriptor *rpd, const char *label)
	{
#ifndef __OBJC__
		if (rpd)
		{
			rpd->label = label; // (on Vulkan: the pass that a crash report names)
		}
#endif
		if (!perfChecked)
		{
			perfInit();
		}
		if (!perfEnabled || !rpd)
		{
			return;
		}
		std::vector<PerfRange> &ranges = perfRanges[frameIndex];
		if ((ranges.size() + 1u) * 2u > kPerfSamples)
		{
			return;
		}
		const uint32_t sample = static_cast<uint32_t>(ranges.size()) * 2u;
		MTLRenderPassSampleBufferAttachmentDescriptor *att = rpd.sampleBufferAttachments[0];
		att.sampleBuffer = perfBuffers[frameIndex];
		att.startOfVertexSampleIndex = sample;
		att.endOfVertexSampleIndex = MTLCounterDontSample;
		att.startOfFragmentSampleIndex = MTLCounterDontSample;
		att.endOfFragmentSampleIndex = sample + 1u;
		ranges.push_back({ label, sample });
	}

	static const char *perfLabelForPostFX(const char *fragmentName)
	{
		if (std::strstr(fragmentName, "bloom") || std::strstr(fragmentName, "_up_") || std::strstr(fragmentName, "_down_")) return "bloom";
		if (std::strstr(fragmentName, "pfx_gi")) return "bounce light (ray traced)";
		if (std::strstr(fragmentName, "camblur")) return "motion blur";
		if (std::strstr(fragmentName, "pfx_dof")) return "depth of field";
		if (std::strstr(fragmentName, "spark")) return "sparks + fireballs";
		if (std::strstr(fragmentName, "motion")) return "movement of the view";
		if (std::strstr(fragmentName, "pfx_water")) return "water detail";
		if (std::strstr(fragmentName, "pfx_detail")) return "surface detail";
		if (std::strstr(fragmentName, "pfx_weather")) return "cloud shadows + wet ground";
		if (std::strstr(fragmentName, "taa")) return "temporal anti-aliasing";
		if (std::strstr(fragmentName, "shafts") || std::strstr(fragmentName, "atmos")) return "light shafts + haze";
		if (std::strstr(fragmentName, "ao")) return "ambient occlusion (screen-space + blur)";
		if (std::strstr(fragmentName, "composite")) return "final composite";
		if (std::strstr(fragmentName, "fxaa")) return "anti-aliasing";
		if (std::strstr(fragmentName, "sharpen")) return "sharpen";
		return "other post-processing";
	}

	// Called from present(): hands this frame's GPU ranges to a completion handler.
	void perfEndFrame(id<MTLCommandBuffer> cb)
	{
		if (!perfEnabled)
		{
			return;
		}
		const auto now = std::chrono::steady_clock::now();
		if (perfLastPresent.time_since_epoch().count() != 0)
		{
			const double frameMs = std::chrono::duration<double, std::milli>(now - perfLastPresent).count();
			perfFrameMsSum += frameMs;
			perfFrameMsMax = (std::max)(perfFrameMsMax, frameMs);
			perfCpuSum.cpuPostFXMs += perfFrame.cpuPostFXMs;
			perfCpuSum.cpuAccelMs += perfFrame.cpuAccelMs;
			perfCpuSum.waitMs += perfFrame.waitMs;
			perfCpuSum.waves += perfFrame.waves;
			perfCpuSum.flashes += perfFrame.flashes;
			perfCpuSum.unjittered += perfFrame.unjittered;
			perfCpuSum.casters += perfFrame.casters;
			perfCpuSum.marked += perfFrame.marked;
			perfCpuSum.shaken += perfFrame.shaken;
			perfCpuSum.restarts += perfFrame.restarts;
			perfCpuSum.cameraMoved += perfFrame.cameraMoved;
			perfCpuSum.moved += perfFrame.moved;
			perfCpuSum.movedShapes += perfFrame.movedShapes;
			perfCpuSum.rtInstances += perfFrame.rtInstances;
			perfCpuSum.rtChanging += perfFrame.rtChanging;
			perfCpuSum.rtNewMeshes += perfFrame.rtNewMeshes;
			perfCpuSum.rtTriangles += perfFrame.rtTriangles;
			perfCpuSum.lights += perfFrame.lights;
			perfCpuSum.waterDraws += perfFrame.waterDraws;
			++perfCpuFrames;
		}
		else
		{
			perfPeriodStart = now;
		}
		perfLastPresent = now;
		perfFrame = {};

		std::vector<PerfRange> ranges;
		ranges.swap(perfRanges[frameIndex]);
		id<MTLCounterSampleBuffer> buffer = perfBuffers[frameIndex];
		std::shared_ptr<std::mutex> mtx = perfMutex;
		std::shared_ptr<PerfAccum> accum = perfAccum;
		[cb addCompletedHandler:^(id<MTLCommandBuffer> done) {
			std::map<std::string, double> frameMs;
			double labelled = 0.0;
			uint64_t frameEnd = 0u;
			if (!ranges.empty())
			{
				NSData *data = [buffer resolveCounterRange:NSMakeRange(0, ranges.size() * 2u)];
				const auto *ts = data ? static_cast<const MTLCounterResultTimestamp *>(data.bytes) : nullptr;
				// A pass's start is stamped when the GPU schedules it, often long before the passes it
				// depends on finish. Charge each pass only from the end of the pass that finished before it,
				// so the passes add up to the GPU's busy time.
				struct Span { uint64_t start, end; const char *label; };
				std::vector<Span> spans;
				for (size_t i = 0; ts && i < ranges.size(); ++i)
				{
					const uint64_t a = ts[ranges[i].sample].timestamp, b = ts[ranges[i].sample + 1u].timestamp;
					if (a == 0u || b <= a || a == MTLCounterErrorValue || b == MTLCounterErrorValue)
					{
						continue;
					}
					spans.push_back({ a, b, ranges[i].label });
				}
				std::sort(spans.begin(), spans.end(), [](const Span &x, const Span &y) { return x.end < y.end; });
				uint64_t prevEnd;
				{
					std::lock_guard<std::mutex> lock(*mtx);
					prevEnd = accum->lastEnd;
				}
				for (const Span &sp : spans)
				{
					const uint64_t from = (std::max)(sp.start, prevEnd);
					const double ms = (sp.end > from) ? static_cast<double>(sp.end - from) * 1e-6 : 0.0; // nanoseconds
					prevEnd = (std::max)(prevEnd, sp.end);
					frameMs[sp.label] += ms;
					labelled += ms;
				}
				frameEnd = prevEnd;
			}
			std::lock_guard<std::mutex> lock(*mtx);
			accum->lastEnd = (std::max)(accum->lastEnd, frameEnd);
			for (const auto &kv : frameMs)
			{
				accum->gpuMs[kv.first] += kv.second;
			}
			accum->gpuLabelledMs += labelled;
			accum->gpuTotalMs += (done.GPUEndTime - done.GPUStartTime) * 1000.0;
			++accum->gpuFrames;
		}];

		if (perfCpuFrames > 0u && std::chrono::duration<double>(now - perfPeriodStart).count() >= 5.0)
		{
			perfWriteSummary(now);
		}
	}

	void perfWriteSummary(std::chrono::steady_clock::time_point now)
	{
		PerfAccum gpu;
		{
			std::lock_guard<std::mutex> lock(*perfMutex);
			gpu = *perfAccum;
			*perfAccum = PerfAccum{};
			perfAccum->lastEnd = gpu.lastEnd;
		}
		const double n = static_cast<double>(perfCpuFrames);
		const double avgFrame = perfFrameMsSum / n;
		fprintf(perfLog, "\n[%5.0f s] %.1f fps | frame %.1f ms (worst %.1f) | CPU waited for GPU %.1f ms | CPU post-FX %.2f ms (ray-tracing scene %.2f ms)\n",
			std::chrono::duration<double>(now - perfStart).count(), 1000.0 / avgFrame, avgFrame, perfFrameMsMax,
			perfCpuSum.waitMs / n, perfCpuSum.cpuPostFXMs / n, perfCpuSum.cpuAccelMs / n);
		// GeneralsX @feature Jarrod Strachan 27/12/2026 A full card is slow in a hundred places at once: say so here.
		fprintf(perfLog, "  graphics memory: %.2f of %.2f GB in use", static_cast<double>([device currentAllocatedSize]) / 1e9, static_cast<double>(cachedAdapterInfo.graphicsMemory) / 1e9);
#ifndef __OBJC__
		double refusedMs = 0.0;
		const uint64_t refused = famTakeRefusals(refusedMs);
		if (refused > 0u)
			fprintf(perfLog, "; it is FULL: refused %.1f times per frame, which took %.1f ms", static_cast<double>(refused) / n, refusedMs / n);
#endif
		fprintf(perfLog, " (%s)\n", cachedAdapterInfo.description.c_str());
		if (gpu.gpuFrames > 0u)
		{
			const double g = static_cast<double>(gpu.gpuFrames);
			std::vector<std::pair<double, std::string>> sorted;
			for (const auto &kv : gpu.gpuMs)
			{
				sorted.emplace_back(kv.second / g, kv.first);
			}
			std::sort(sorted.rbegin(), sorted.rend());
			fprintf(perfLog, "  GPU busy %.2f ms per frame (command buffer span %.2f ms):\n", gpu.gpuLabelledMs / g, gpu.gpuTotalMs / g);
			for (const auto &e : sorted)
			{
				fprintf(perfLog, "    %6.2f ms  %s\n", e.first, e.second.c_str());
			}

		}
		// The processor's side: the average frame and the longest one, largest parts first.
		{
			const GeneralsX::Graphics::FrameCpuTotals cpu = GeneralsX::Graphics::takeFrameCpuTotals();
			auto line = [this](const char *what, const GeneralsX::Graphics::FrameCpuPart *parts, int count, double divide, double least) {
				std::vector<GeneralsX::Graphics::FrameCpuPart> sorted(parts, parts + count);
				std::sort(sorted.begin(), sorted.end(), [](const auto &a, const auto &b) { return a.ms > b.ms; });
				fprintf(perfLog, "  %s", what);
				for (const auto &p : sorted)
					if (p.name && p.ms / divide >= least)
						fprintf(perfLog, " | %s %.2f", p.name, p.ms / divide);
				fprintf(perfLog, "\n");
			};
			if (cpu.frames > 0u)
			{
				char what[96];
				snprintf(what, sizeof(what), "CPU, average frame (ms):");
				line(what, cpu.sum, cpu.count, static_cast<double>(cpu.frames), 0.03);
				snprintf(what, sizeof(what), "CPU, longest frame (%.1f ms):", cpu.worstMs);
				line(what, cpu.worst, cpu.count, 1.0, 0.3);
			}
		}
		fprintf(perfLog, "  per frame: %.0f shadow casters (%.0f marked for behind buildings), %.1f moved (%.1f of them soldiers' parts), ray tracing %.0f instances (%.0f changing, %.1f new), %.0fk triangles, %.1f lights, %.1f water draws\n",
			perfCpuSum.casters / n, perfCpuSum.marked / n, perfCpuSum.moved / n, perfCpuSum.movedShapes / n, perfCpuSum.rtInstances / n, perfCpuSum.rtChanging / n, perfCpuSum.rtNewMeshes / n,
			static_cast<double>(perfCpuSum.rtTriangles) / n / 1000.0, perfCpuSum.lights / n, perfCpuSum.waterDraws / n);
		if (!perfPauses.empty())
		{
			// (each one writes the whole picture out and reads it back in)
			fprintf(perfLog, "  drawing broken off, times per frame:");
			for (const auto &pause : perfPauses)
			{
				fprintf(perfLog, " | %s %.1f", pause.first.c_str(), pause.second / n);
			}
			fprintf(perfLog, "\n");
			perfPauses.clear();
		}
		fprintf(perfLog, "  picture: of %.0f frames, the camera moved in %u, shook in %u, and the smoothing began afresh in %u; a shock wave passed in %u, lightning lit %u, %u were drawn without it\n",
			static_cast<double>(n), perfCpuSum.cameraMoved, perfCpuSum.shaken, perfCpuSum.restarts, perfCpuSum.waves, perfCpuSum.flashes, perfCpuSum.unjittered);
		if (perfHaveSettings)
		{
			const PostFXSettings &s = perfSettings;
			fprintf(perfLog, "  settings: ray tracing %u, sun shadows %s (quality %u), AO %s (quality %u), bloom %d, filmic %d, FXAA %d, sharpen %d, dynamic lights %d, water reflections %d\n",
				s.rayTracing, s.sunShadows ? "on" : "off", static_cast<unsigned>(s.shadowQuality), s.ambientOcclusion ? "on" : "off",
				static_cast<unsigned>(s.aoQuality), s.bloom, s.filmic, s.antiAliasing, s.sharpen, s.dynamicLights, s.waterReflections);
			fprintf(perfLog, "            bounce light %u, temporal AA %d, soft particles %d, heat haze %d, light shafts %d, haze %d\n",
				s.globalIllumination, s.temporalAA, s.softParticles, s.heatDistortion, s.lightShafts, s.atmosphericHaze);
			fprintf(perfLog, "            colour grading %d; strengths: shadows %.2f, AO %.2f, lights %.2f, reflections %.2f, bounce %.2f, shafts %.2f, haze %.2f, soft %.2f, heat %.2f, bloom %.2f, exposure %.2f, contrast %.2f, sharpen %.2f, vignette %.2f\n",
				s.colourGrading, s.shadowIntensity, s.aoIntensity, s.dynamicLightStrength, s.reflectionStrength, s.bounceStrength,
				s.lightShaftStrength, s.hazeStrength, s.softParticleStrength, s.heatStrength, s.bloomIntensity, s.exposure,
				s.contrast, s.sharpenAmount, s.vignetteStrength);
			fprintf(perfLog, "            HDR %d (%.2f, display headroom %.1f, active %d), render scale %.2f%s, shock waves %d, lit smoke %d (%.2f), water detail %d (%.2f), surface detail %d (%.2f), cloud shadows %d (%.2f), wetness %.2f\n",
				s.hdrOutput, s.hdrStrength, edrHeadroom, hdrLayerActive, s.renderScale, fxUnsupported ? " (MetalFX unavailable)" : "",
				s.shockwaves, s.litSmoke, s.litSmokeStrength, s.waterDetail, s.waterDetailStrength, s.surfaceDetail,
				s.surfaceDetailStrength, s.cloudShadows, s.cloudShadowStrength, s.wetness);
			const MapLights &m = s.mapLights;
			fprintf(perfLog, "            natural light %d (%.2f), sun height %.2f, map light: %d, ambient %.2f %.2f %.2f, sun %.2f %.2f %.2f from %.2f %.2f %.2f\n",
				s.naturalLight, s.naturalLightStrength, s.sunHeight, m.count, m.ambient[0], m.ambient[1], m.ambient[2],
				m.diffuse[0][0], m.diffuse[0][1], m.diffuse[0][2], m.toward[0][0], m.toward[0][1], m.toward[0][2]);
			fprintf(perfLog, "            weather: rain %.2f, lightning %.2f, cloud cover %.2f, night %.2f, wind %.1f %.1f; sparks %d (%.2f), fireballs %d (%.2f), explosions %u, craters %d (%.2f, %u), depth of field %d (%.2f), motion blur %d (%.2f)\n",
				s.rain, s.lightning, s.cloudCover, s.night, s.windVelocity[0], s.windVelocity[1], s.sparks, s.sparkStrength,
				s.fireballs, s.fireballStrength, s.explosionCount, s.craters, s.craterStrength, s.craterCount,
				s.depthOfField, s.depthOfFieldStrength, s.motionBlur, s.motionBlurStrength);
		}
		fflush(perfLog);
		perfCpuSum = {};
		perfFrameMsSum = 0.0;
		perfFrameMsMax = 0.0;
		perfCpuFrames = 0u;
		perfPeriodStart = now;
	}

	struct ShadowCaster
	{
		id<MTLBuffer> vertexBuffer = nil;
		uint32_t vertexOffset = 0u;
		uint32_t vertexCount = 0u;
		id<MTLBuffer> indexBuffer = nil;
		MTLIndexType indexType = MTLIndexTypeUInt16;
		NSUInteger indexOffset = 0u;
		uint32_t indexCount = 0u;
		int32_t baseVertex = 0;
		uint32_t firstVertex = 0u;
		MTLPrimitiveType primitive = MTLPrimitiveTypeTriangle;
		RHI::GfxVertexLayout layout = {};
		float world[16] = {};
		id<MTLTexture> alphaTexture = nil;
		float alphaRef = 0.0f;
		bool staticGeometry = false;   // GPU-only buffers: the mesh can be cached for ray tracing
		uint64_t contentVersion = 0u;
	};
	bool shadowArmed = false;
	RHI::TextureHandle shadowSceneColor = RHI::kInvalidTexture;
	PostFXSettings shadowSettings = {};
	std::vector<ShadowCaster> shadowCasters;
	// What moved since last frame (temporal smoothing and upscaling need to know).
	struct MotionPlace { uint64_t mesh = 0u; float world[16] = {}; };
	struct MotionDraw { ShadowCaster caster; float prevWorld[16] = {}; id<MTLBuffer> before = nil; NSUInteger beforeOffset = 0u; };
	std::vector<MotionPlace> motionPrev, motionNow; // sorted by mesh
	// The corners of what is rewritten every frame (soldiers), kept until the next frame. One buffer
	// a frame, in turn: more of them than frames under way, as the card still reads last frame's.
	struct MotionShape { uint64_t mesh = 0u; uint32_t start = 0u, count = 0u; float world[16] = {}; float at[4][3] = {}; };
	std::vector<MotionShape> shapePrev, shapeNow; // sorted by mesh
	std::array<id<MTLBuffer>, kFramesInFlight + 2u> shapeBuffers = {};
	uint32_t shapeIndex = 0u; // the one shapePrev is in
	std::vector<MotionDraw> motionDraws;
	std::unordered_map<PipelineKey, id<MTLRenderPipelineState>, PipelineKeyHash> motionPipelines;
	float shadowCamView[16] = {};
	float shadowCamProj[16] = {};
	float shadowCamPos[3] = {};
	bool shadowCamValid = false;
	float shadowCamView01[4] = { 0.0f, 0.0f, 1.0f, 1.0f }; // the 3D view inside the scene texture: left, top, right, bottom
	id<MTLTexture> shadowMap = nil;
	uint32_t shadowMapSize = 0u;
	std::unordered_map<PipelineKey, id<MTLRenderPipelineState>, PipelineKeyHash> shadowPipelines;
	id<MTLDepthStencilState> shadowDepthState = nil;
	id<MTLSamplerState> shadowAlphaSampler = nil;

	// Fire & Manoeuvre: per-pixel lighting (the FFP shaders compiled with FAM_PPL).
	bool pplActive = false;
	bool pplCompileFailed = false;
	id<MTLLibrary> pplLibrary = nil;
	id<MTLFunction> pplVS = nil;
	id<MTLFunction> pplFS = nil;

	// Fire & Manoeuvre: hardware ray tracing (sun shadows + ambient occlusion).
	bool rtChecked = false;
	bool rtAvailable = false;
	id<MTLLibrary> rtLibrary = nil;
	id<MTLRenderPipelineState> rtPipeline = nil;
	id<MTLRenderPipelineState> rtUpsamplePipeline = nil;
	// Reduced-resolution ray tracing: traced and blurred here, then upsampled into postFXRT[0] / postFXAO[0].
	std::array<id<MTLTexture>, 2> rtLowShadow = {};
	std::array<id<MTLTexture>, 2> rtLowAO = {};
	uint32_t rtResScale = 1u;
	std::array<id<MTLTexture>, 2> postFXRT = {};
	struct RTFrameResources
	{
		id<MTLAccelerationStructure> dynamicAccel = nil;  // this frame's changing geometry (world space)
		NSUInteger dynamicAccelSize = 0u;
		id<MTLAccelerationStructure> dynamicAirAccel = nil;  // changing geometry of aircraft (lowered, shadow mask)
		NSUInteger dynamicAirAccelSize = 0u;
		id<MTLAccelerationStructure> sceneAccel = nil;    // instances of everything
		NSUInteger sceneAccelSize = 0u;
		id<MTLBuffer> scratch = nil;
		id<MTLBuffer> transforms = nil;
		id<MTLBuffer> instances = nil;
		NSArray<id<MTLAccelerationStructure>> *meshes = nil;  // made resident for the trace pass
	};
	std::array<RTFrameResources, kFramesInFlight> rtFrames = {};
	uint64_t rtFramesTraced = 0u;

	// Static meshes are built once and reused across frames.
	struct RTMeshKey
	{
		const void *vertexBuffer = nullptr;
		const void *indexBuffer = nullptr;
		uint64_t vertexStart = 0u;
		uint64_t indexOffset = 0u;
		uint64_t version = 0u;
		uint32_t triangles = 0u;
		uint32_t stride = 0u;
		uint32_t indexType = 0u;
		bool operator==(const RTMeshKey &o) const
		{
			return vertexBuffer == o.vertexBuffer && indexBuffer == o.indexBuffer && vertexStart == o.vertexStart &&
				indexOffset == o.indexOffset && version == o.version && triangles == o.triangles && stride == o.stride &&
				indexType == o.indexType;
		}
	};
	struct RTMeshKeyHash
	{
		size_t operator()(const RTMeshKey &k) const
		{
			size_t h = std::hash<const void *>()(k.vertexBuffer);
			auto mix = [&h](uint64_t v) { h ^= std::hash<uint64_t>()(v) + 0x9e3779b97f4a7c15ull + (h << 6) + (h >> 2); };
			mix(reinterpret_cast<uintptr_t>(k.indexBuffer));
			mix(k.vertexStart);
			mix(k.indexOffset);
			mix(k.version);
			mix((static_cast<uint64_t>(k.triangles) << 32) | (static_cast<uint64_t>(k.stride) << 8) | k.indexType);
			return h;
		}
	};
	struct RTCachedMesh
	{
		id<MTLAccelerationStructure> accel = nil;
		id<MTLBuffer> vertexBuffer = nil; // kept alive while cached
		id<MTLBuffer> indexBuffer = nil;
		uint64_t lastUsedFrame = 0u;
	};
	std::unordered_map<RTMeshKey, RTCachedMesh, RTMeshKeyHash> rtMeshCache;
	std::unordered_map<std::string, id<MTLRenderPipelineState>> rtPassPipelines;

	// Fire & Manoeuvre: dynamic lights and water reflections.
	bool waterCapture = false;
	std::vector<ShadowCaster> waterDraws;   // this frame's water surfaces (positions only)
	id<MTLTexture> postFXWater = nil;       // water detail (foam + glints, absorption)
	id<MTLTexture> postFXDetail = nil;      // surface detail (highlights, relief ratio)
	id<MTLTexture> postFXWeather = nil;     // cloud shadows + wet ground
	id<MTLTexture> postFXSparks = nil;      // sparks, embers and fireballs (linear HDR)
	id<MTLTexture> postFXBlur[2] = { nil, nil }; // motion blur / depth of field (after TAA or upscaling)
	id<MTLRenderPipelineState> sparkPSO = nil;
	id<MTLRenderPipelineState> beamPSO = nil;
	id<MTLRenderPipelineState> puffPSO = nil;
	// Ground detail (grass and cliff rock detail), drawn into the scene before post-processing.
	id<MTLRenderPipelineState> grassPSO = nil;
	id<MTLRenderPipelineState> cliffPSO = nil;
	MTLPixelFormat groundFormat = MTLPixelFormatInvalid;
	id<MTLDepthStencilState> grassDepthState = nil;
	id<MTLDepthStencilState> cliffDepthState = nil;
	id<MTLTexture> heightTex = nil;
	uint32_t heightTexVersion = 0u;
	id<MTLTexture> groundSceneCopy = nil;
	id<MTLTexture> grassDepth = nil;
	id<MTLTexture> opaqueColor = nil;       // the scene before particles (surface detail source)
	bool opaqueReady = false;
	bool detailWanted = false;
	id<MTLTexture> waterDepth = nil;
	id<MTLTexture> surfaceDepth = nil;                 // scene depth with the water surfaces in front
	id<MTLTexture> waterMask = nil;                    // 1 where water is in front (same size as surfaceDepth)
	id<MTLRenderPipelineState> surfaceDepthPSO = nil;
	id<MTLDepthStencilState> depthAlwaysState = nil;
	id<MTLTexture> relight = nil;  // natural light: new light / the light the scene was drawn with
	id<MTLTexture> relightNormals = nil; // the way each surface faces
	id<MTLTexture> skyPicture = nil; // natural light: the clear sky (makeSkyPicture)
	float skyPictureHeight = 10.0f;  // the sun's height it was made for
	id<MTLTexture> postFXLights = nil;
	id<MTLTexture> postFXLightsSoft = nil; // swapped with postFXLights when soft edges are smoothed
	id<MTLTexture> postFXReflect = nil;

	// Fire & Manoeuvre: soft particles and heat distortion (draws tagged as particles by the game).
	bool particleCapture = false;
	bool softActive = false;          // soft particles wanted this frame and the shader variant is ready
	bool softDepthReady = false;      // this frame's depth has been copied for the particles to read
	id<MTLTexture> softDepth = nil;
	id<MTLLibrary> softLibrary = nil;
	id<MTLFunction> softFS = nil;
	bool softCompileFailed = false;
	struct HeatDraw
	{
		ShadowCaster geo;
		id<MTLTexture> texture = nil;
		float worldViewProj[16] = {};
		float alphaWeighted = 0.0f;   // 1: One/One blending (colour already carries the alpha)
		float depthTerms[2] = { 0.0f, 0.0f }; // _33 and _43 of its projection (depth to distance)
		// The viewport it was drawn with, in scene pixels: the 3D view is not the whole target
		// (the control bar's strip below it), and the masks must put each sprite where it was.
		float vp[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
	};
	std::vector<HeatDraw> heatDraws;
	id<MTLTexture> heatMask = nil;
	std::unordered_map<PipelineKey, id<MTLRenderPipelineState>, PipelineKeyHash> heatPipelines;
	// The game's own smoke sprites, re-drawn as coverage so volumetric smoke goes behind them.
	std::vector<HeatDraw> coverDraws;
	id<MTLTexture> coverMask = nil;
	std::unordered_map<PipelineKey, id<MTLRenderPipelineState>, PipelineKeyHash> coverPipelines;

	// Fire & Manoeuvre: temporal anti-aliasing.
	bool jitterActive = false;        // 3D draws into the scene target are jittered this frame
	float jitter[2] = {};
	float lastVertexJitter[2] = {};
	// Surface reflections: how each surface in the scene shines, drawn along with it.
	static constexpr MTLPixelFormat kSurfaceFormat = MTLPixelFormatRGBA16Unorm;
	bool surfaceWanted = false;
	bool surfaceTargetOpen = false;    // the open pass writes it
	uint64_t surfaceFrame = 0u;        // the frame it holds
	id<MTLTexture> surfaceTarget = nil;
	id<MTLTexture> gloss = nil;        // what they reflect
	id<MTLTexture> glossScene = nil;   // the lit scene at half size, with blurred copies
	uint32_t materialValue = 0u;       // surface materials strength * 1000 (0: off), wetness * 1000 << 16
	uint32_t lastVertexMaterial = 0u;
	uint32_t lastVertexSurface = 0u;
	// Surface relief and close-up detail: bit 0 relief, bit 1 detail, bits 8-15 relief strength
	// * 100, bits 16-23 detail strength * 100 (bit 2 is set per draw on the terrain).
	uint32_t surfaceValue = 0u;
	uint32_t groundValue = 0u;        // for ground with heights: its depth, percent (0 = off)
	float famSun[4] = { 0.0f, 0.0f, 1.0f, 0.8f };
	float famAmb[4] = { 0.4f, 0.0f, 0.0f, 0.0f };
	bool drawIsTerrain = false;
	uint32_t taaFrame = 0u;
	std::array<id<MTLTexture>, 2> taaHistory = {};
	uint32_t taaIndex = 0u;
	bool taaValid = false;
	float prevViewProj[16] = {};
	bool prevViewProjValid = false;
	float movingSharpen = 0.0f; // 0..1: how much to sharpen for the detail lost to a moving camera

	// Fire & Manoeuvre: lit smoke (particle draws see the camera, sun and lights).
	float vpPix[4] = { 0.0f, 0.0f, 1.0f, 1.0f };   // current viewport in target pixels
	float smokeView[16] = {};
	float smokeProj[16] = {};
	float smokeInvVP[16] = {};
	float smokeVP[16] = {};
	float smokeCamPos[3] = {};
	bool smokeInvValid = false;

	// Fire & Manoeuvre: HDR output and render-scale upscaling.
	uint32_t targetPixW = 1u;          // pixel size of the bound target (smaller than logical for a scaled scene)
	uint32_t targetPixH = 1u;
	bool hdrLayerWanted = false;       // switch the layer to extended range at the next present
	bool hdrLayerActive = false;
	float edrPotential = -1.0f;        // display's possible headroom (<0: not asked yet)
	float edrHeadroom = 1.0f;          // headroom available right now
	uint32_t edrQueryFrame = 0u;
	bool sceneFloatWanted = false;     // scene drawn into RGBA16F (keeps light above white)
	float sceneScaleWanted = 1.0f;     // scene drawn at this fraction of its size
	id<MTLFXTemporalScaler> fxScaler = nil;
	uint32_t fxInW = 0u, fxInH = 0u, fxOutW = 0u, fxOutH = 0u;
	bool fxUnsupported = false;
	id<MTLTexture> fxOutput = nil;
	id<MTLTexture> fxMotion = nil;

	// Fire & Manoeuvre: bounce light, light shafts and atmosphere.
	std::array<id<MTLTexture>, 2> giLow = {};
	id<MTLTexture> giFull = nil;
	id<MTLTexture> giHist = nil;      // last frame's bounce light (accumulation, multi-bounce)
	bool giHistValid = false;
	id<MTLTexture> plumeLow = nil;    // volumetric smoke, half resolution
	id<MTLTexture> plumeTiles = nil;  // which plumes are in each square of that
	id<MTLTexture> lightTiles = nil;  // which lights reach each square of the picture
	id<MTLTexture> craterTiles = nil; // and which craters lie in it
	id<MTLTexture> plumeFull = nil;
	id<MTLTexture> noise3D = nil;     // tiling 3D noise (smoke)
	bool noise3DFailed = false;
	std::array<id<MTLTexture>, 2> shaftsLow = {};
	id<MTLTexture> atmos = nil;

	id<MTLBuffer> defaultAttrBuffer = nil;

	dispatch_semaphore_t inFlightSemaphore = nil;
	std::array<FrameRingResources, kFramesInFlight> frameRings = {};
	uint32_t frameIndex = 0u;
	uint64_t currentFrameId = 1u;
	std::shared_ptr<std::atomic<uint64_t>> completedFrameId = std::make_shared<std::atomic<uint64_t>>(0u);

	id<MTLCommandBuffer> currentCommandBuffer = nil;
	id<MTLCommandBuffer> lastSubmittedCommandBuffer = nil;
	id<CAMetalDrawable> currentDrawable = nil;
	id<MTLRenderCommandEncoder> currentEncoder = nil;
	bool frameStarted = false;
	bool onscreenClearedThisFrame = false;
	bool onscreenDepthClearedThisFrame = false;
	bool pendingReopenTarget = false;
	bool screenDepthUndecided = false; // the open pass draws to the screen: endActiveEncoder says whether its depth is kept
	RHI::GfxRenderTargetBinding savedTarget = {};
	RHI::GfxViewport savedViewport = {};

	bool hasActiveTarget = false;
	RHI::GfxRenderTargetBinding activeTarget = {};
	MTLPixelFormat activeColorFormat = MTLPixelFormatBGRA8Unorm;
	MTLPixelFormat activeDepthFormat = MTLPixelFormatDepth32Float_Stencil8;
	uint8_t activeSampleCount = 1u;
	uint32_t targetWidth = 1024u;
	uint32_t targetHeight = 768u;
	uint32_t drawablePixW = 1024u;
	uint32_t drawablePixH = 768u;
	bool drawableSizeInitialized = false;
	RHI::GfxViewport currentViewport = {};
	bool viewportValid = false;

	// Per-encoder cached bindings
	id<MTLRenderPipelineState> boundPipeline = nil;
	PipelineKey lastPipelineKey = {};
	bool hasLastPipelineKey = false;
	id<MTLDepthStencilState> boundDepthStencil = nil;
	DepthStencilKey lastDepthStencilKey = {};
	bool hasLastDepthStencilKey = false;
	MTLCullMode boundCullMode = static_cast<MTLCullMode>(0xff);
	bool cullInitialized = false;
	MTLTriangleFillMode boundFillMode = MTLTriangleFillModeFill;
	bool fillModeInitialized = false;
	int32_t boundZBias = 0;
	bool zBiasInitialized = false;
	uint32_t boundStencilRef = 0u;
	bool stencilRefInitialized = false;
	std::array<id<MTLTexture>, 6> boundTextures = {}; // 5: the material maps
	std::array<id<MTLSamplerState>, 4> boundSamplers = {};
	std::array<uint64_t, 4> lastSamplerKeys = {};
	std::array<bool, 4> hasLastSamplerKey = {};
	id<MTLBuffer> boundVertexBuffer = nil;
	uint32_t boundVertexOffset = 0u;
	bool defaultAttrBound = false;
	bool hasLastCombinerBlock = false;
	MetalCombinerUniformBlock lastCombinerBlock = {};
	bool hasLastVertexBlock = false;
	uint64_t lastVertexUniformVersion = 0u;
	uint32_t lastVertexFvfFlags = 0u;
	float lastVertexPixW = 0.0f;
	float lastVertexPixH = 0.0f;
	MetalVertexUniformBlock lastVertexBlock = {};

	RHI::GfxSwapchainDesc swapchain = {};
	RHI::GfxAdapterInfo cachedAdapterInfo = {};
	std::string lastError;
	bool deviceReady = false;
	bool noDrawable = false; // none to be had this frame: asking again waits up to a second each time
	id<MTLLibrary> shadersAhead = nil; // (see openAhead)

	id<MTLLibrary> readShaders()
	{
		if (shadersAhead)
		{
			id<MTLLibrary> ready = shadersAhead;
			shadersAhead = nil;
			return ready;
		}
		NSString *mslSource = [NSString stringWithUTF8String:getMetalShaderSource()];
		NSError *shaderErr = nil;
		id<MTLLibrary> made = [device newLibraryWithSource:mslSource options:nil error:&shaderErr];
		if (!made)
		{
			setError(shaderErr
				? std::string("Metal shader compilation failed: ") + [[shaderErr localizedDescription] UTF8String]
				: "Metal shader compilation failed");
			fprintf(stderr, "ERROR: MetalBackend - %s\n", lastError.c_str());
		}
		return made;
	}

	std::unordered_map<RHI::TextureHandle, MTLTextureResource> textures;
	std::unordered_map<RHI::BufferHandle, MTLBufferResource> buffers;
	std::unordered_map<RHI::PixelShaderHandle, MTLCustomPixelShader> pixelShaders;
	std::unordered_map<RHI::VertexShaderHandle, MTLCustomVertexShader> vertexShaders;
	std::unordered_map<uint64_t, id<MTLSamplerState>> samplerCache;
	std::unordered_map<PipelineKey, id<MTLRenderPipelineState>, PipelineKeyHash> pipelineCache;
	std::unordered_map<DepthStencilKey, id<MTLDepthStencilState>, DepthStencilKeyHash> depthStencilCache;
	RHI::TextureHandle nextTextureHandle = 1u;
	RHI::BufferHandle nextBufferHandle = 1u;
	RHI::PixelShaderHandle nextPixelShaderHandle = 1u;
	RHI::VertexShaderHandle nextVertexShaderHandle = 1u;

	void setError(const std::string &err)
	{
		lastError = err;
		if (externalErrorSink)
		{
			*externalErrorSink = err;
		}
	}

	void resetEncoderCaches()
	{
		boundPipeline = nil;
		hasLastPipelineKey = false;
		boundDepthStencil = nil;
		hasLastDepthStencilKey = false;
		cullInitialized = false;
		fillModeInitialized = false;
		zBiasInitialized = false;
		stencilRefInitialized = false;
		boundTextures.fill(nil);
		boundSamplers.fill(nil);
		hasLastSamplerKey.fill(false);
		boundVertexBuffer = nil;
		boundVertexOffset = 0u;
		defaultAttrBound = false;
		hasLastCombinerBlock = false;
		hasLastVertexBlock = false;
		lastVertexUniformVersion = 0u;
	}

	void releasePostFXTargets()
	{
		surfaceDepth = nil;
		waterMask = nil;
		giLow.fill(nil);
		giFull = nil;
		giHist = nil;
		giHistValid = false;
		plumeLow = nil;
		plumeTiles = nil;
		lightTiles = nil;
		craterTiles = nil;
		plumeFull = nil;
		shaftsLow.fill(nil);
		atmos = nil;
		taaHistory.fill(nil);
		taaValid = false;
		heatMask = nil;
		rtLowShadow.fill(nil);
		rtLowAO.fill(nil);
		postFXAO.fill(nil);
		postFXBloom.fill(nil);
		postFXComposite = nil;
		postFXShadow = nil;
		relight = nil;
		relightNormals = nil;
		surfaceTarget = nil;
		surfaceFrame = 0u;
		gloss = nil;
		glossScene = nil;
		postFXRT.fill(nil);
		waterDepth = nil;
		postFXLights = nil;
		postFXLightsSoft = nil;
		postFXReflect = nil;
		waterDraws.clear();
		postFXW = 0u;
		postFXH = 0u;
		sceneDepthForColor.clear();
		shadowMap = nil;
		shadowMapSize = 0u;
		shadowCasters.clear();
		shadowArmed = false;
		fxMotion = nil;
		motionPrev.clear();
		motionDraws.clear();
	}

	id<MTLTexture> makePostFXTexture(MTLPixelFormat format, uint32_t width, uint32_t height)
	{
		MTLTextureDescriptor *desc = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:format
			width:(std::max)(1u, width)
			height:(std::max)(1u, height)
			mipmapped:NO];
		desc.storageMode = MTLStorageModePrivate;
		desc.usage = MTLTextureUsageRenderTarget | MTLTextureUsageShaderRead;
		return [device newTextureWithDescriptor:desc];
	}

	bool ensurePostFXTargets(uint32_t width, uint32_t height)
	{
		if (postFXComposite && postFXW == width && postFXH == height)
		{
			return true;
		}
		postFXAO[0] = makePostFXTexture(MTLPixelFormatRG16Float, width, height);
		postFXAO[1] = makePostFXTexture(MTLPixelFormatRG16Float, width, height);
		for (size_t i = 0u; i < postFXBloom.size(); ++i)
		{
			postFXBloom[i] = makePostFXTexture(MTLPixelFormatRGBA16Float, width >> (i + 1u), height >> (i + 1u));
		}
		postFXComposite = makePostFXTexture(MTLPixelFormatRGBA16Float, width, height);
		postFXShadow = makePostFXTexture(MTLPixelFormatRG16Float, width, height);
		bool ok = postFXComposite && postFXShadow && postFXAO[0] && postFXAO[1];
		for (id<MTLTexture> tex : postFXBloom)
		{
			ok = ok && tex;
		}
		if (!ok)
		{
			postFXAO.fill(nil);
			postFXBloom.fill(nil);
			postFXComposite = nil;
			postFXShadow = nil;
			postFXW = postFXH = 0u;
			return false;
		}
		postFXW = width;
		postFXH = height;
		return true;
	}

	bool ensurePostFXLibrary()
	{
		if (postFXLibrary)
		{
			return true;
		}
		if (postFXCompileFailed || !device)
		{
			return false;
		}
		NSError *err = nil;
		const std::string fullSrc = std::string(Metal::kPostFXMSL) + "#define FAM_RT 0\n" + Metal::kSceneFXMSL;
		NSString *src = [NSString stringWithUTF8String:fullSrc.c_str()];
		postFXLibrary = [device newLibraryWithSource:src options:nil error:&err];
		if (!postFXLibrary)
		{
			postFXCompileFailed = true;
			fprintf(stderr, "[Metal PostFX] Shader compile failed: %s\n",
				err ? [[err localizedDescription] UTF8String] : "unknown error");
			return false;
		}

		MTLSamplerDescriptor *lin = [MTLSamplerDescriptor new];
		lin.minFilter = MTLSamplerMinMagFilterLinear;
		lin.magFilter = MTLSamplerMinMagFilterLinear;
		lin.sAddressMode = MTLSamplerAddressModeClampToEdge;
		lin.tAddressMode = MTLSamplerAddressModeClampToEdge;
		postFXLinear = [device newSamplerStateWithDescriptor:lin];

		MTLSamplerDescriptor *pt = [MTLSamplerDescriptor new];
		pt.minFilter = MTLSamplerMinMagFilterNearest;
		pt.magFilter = MTLSamplerMinMagFilterNearest;
		pt.sAddressMode = MTLSamplerAddressModeClampToEdge;
		pt.tAddressMode = MTLSamplerAddressModeClampToEdge;
		postFXPoint = [device newSamplerStateWithDescriptor:pt];

		MTLDepthStencilDescriptor *ds = [MTLDepthStencilDescriptor new];
		ds.depthCompareFunction = MTLCompareFunctionAlways;
		ds.depthWriteEnabled = NO;
		postFXNoDepth = [device newDepthStencilStateWithDescriptor:ds];
		return postFXLinear && postFXPoint && postFXNoDepth;
	}

	id<MTLRenderPipelineState> postFXPipeline(const char *fragmentName, MTLPixelFormat color, MTLPixelFormat depth, uint32_t samples, bool additive)
	{
		const std::string key = std::string(fragmentName) + ":" + std::to_string(static_cast<unsigned long>(color)) + ":" +
			std::to_string(static_cast<unsigned long>(depth)) + ":" + std::to_string(samples) + (additive ? ":add" : "");
		const auto it = postFXPipelines.find(key);
		if (it != postFXPipelines.end())
		{
			return it->second;
		}
		MTLRenderPipelineDescriptor *desc = [MTLRenderPipelineDescriptor new];
		desc.vertexFunction = [postFXLibrary newFunctionWithName:@"pfx_vs"];
		desc.fragmentFunction = [postFXLibrary newFunctionWithName:[NSString stringWithUTF8String:fragmentName]];
		desc.colorAttachments[0].pixelFormat = color;
		if (additive)
		{
			desc.colorAttachments[0].blendingEnabled = YES;
			desc.colorAttachments[0].rgbBlendOperation = MTLBlendOperationAdd;
			desc.colorAttachments[0].alphaBlendOperation = MTLBlendOperationAdd;
			desc.colorAttachments[0].sourceRGBBlendFactor = MTLBlendFactorOne;
			desc.colorAttachments[0].destinationRGBBlendFactor = MTLBlendFactorOne;
			desc.colorAttachments[0].sourceAlphaBlendFactor = MTLBlendFactorZero;
			desc.colorAttachments[0].destinationAlphaBlendFactor = MTLBlendFactorOne;
		}
		desc.depthAttachmentPixelFormat = depth;
		if (depth == MTLPixelFormatDepth32Float_Stencil8)
		{
			desc.stencilAttachmentPixelFormat = depth;
		}
		desc.rasterSampleCount = samples > 0u ? samples : 1u;
		NSError *err = nil;
		id<MTLRenderPipelineState> pso = (desc.vertexFunction && desc.fragmentFunction)
			? [device newRenderPipelineStateWithDescriptor:desc error:&err]
			: nil;
		if (!pso)
		{
			fprintf(stderr, "[Metal PostFX] Pipeline '%s' failed: %s\n", fragmentName,
				err ? [[err localizedDescription] UTF8String] : "missing function");
		}
		postFXPipelines.emplace(key, pso);
		return pso;
	}

	void encodePostFXDraw(id<MTLRenderCommandEncoder> enc, id<MTLRenderPipelineState> pso,
		std::initializer_list<id<MTLTexture>> inputs, id<MTLSamplerState> sampler, const Metal::PFXUniforms &u)
	{
		[enc setRenderPipelineState:pso];
		[enc setCullMode:MTLCullModeNone];
		[enc setTriangleFillMode:MTLTriangleFillModeFill];
		NSUInteger index = 0u;
		for (id<MTLTexture> tex : inputs)
		{
			[enc setFragmentTexture:(tex ? tex : whiteTexture) atIndex:index++];
		}
		[enc setFragmentSamplerState:sampler atIndex:0];
		[enc setFragmentBytes:&u length:sizeof(u) atIndex:0];
		[enc drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
	}

	bool runPostFXPass(id<MTLTexture> target, bool additive, const char *fragmentName,
		std::initializer_list<id<MTLTexture>> inputs, id<MTLSamplerState> sampler, const Metal::PFXUniforms &u)
	{
		id<MTLRenderPipelineState> pso = postFXPipeline(fragmentName, target.pixelFormat, MTLPixelFormatInvalid, 1u, additive);
		if (!pso)
		{
			return false;
		}
		MTLRenderPassDescriptor *rpd = [MTLRenderPassDescriptor renderPassDescriptor];
		rpd.colorAttachments[0].texture = target;
		rpd.colorAttachments[0].loadAction = additive ? MTLLoadActionLoad : MTLLoadActionDontCare;
		rpd.colorAttachments[0].storeAction = MTLStoreActionStore;
		perfAttach(rpd, perfLabelForPostFX(fragmentName));
		id<MTLRenderCommandEncoder> enc = [currentCommandBuffer renderCommandEncoderWithDescriptor:rpd];
		if (!enc)
		{
			return false;
		}
		encodePostFXDraw(enc, pso, inputs, sampler, u);
		[enc endEncoding];
		return true;
	}

	// A game pixel shader's version for the ground, with surface relief and close-up detail.
	id<MTLFunction> famTerrainPixelShader(MTLCustomPixelShader &ps)
	{
		if (ps.famTerrainFunction || ps.famTerrainFailed)
		{
			return ps.famTerrainFunction;
		}
		ps.famTerrainFailed = true;
		std::string msl;
		if (!makeFamTerrainPixelShaderMsl(ps.msl, msl))
		{
			fprintf(stderr, "[Metal PostFX] Surface relief: a ground pixel shader has an unexpected form; drawn without relief.\n");
			return nil;
		}
		@autoreleasepool
		{
			MTLCompileOptions *opts = [MTLCompileOptions new];
			opts.preprocessorMacros = @{ @"FAM_PPL" : @1 };
			NSError *err = nil;
			id<MTLLibrary> lib = [device newLibraryWithSource:[NSString stringWithUTF8String:msl.c_str()] options:opts error:&err];
			id<MTLFunction> fn = lib ? [lib newFunctionWithName:@"custom_ps"] : nil;
			if (!fn)
			{
				fprintf(stderr, "[Metal PostFX] Surface relief: ground pixel shader failed to compile: %s\n",
					err ? [[err localizedDescription] UTF8String] : "missing entry point");
				return nil;
			}
			ps.famTerrainLibrary = lib;
			ps.famTerrainFunction = fn;
			ps.famTerrainFailed = false;
			fprintf(stderr, "[Metal PostFX] Surface relief: ground pixel shader ready.\n");
		}
		return ps.famTerrainFunction;
	}

	bool ensurePPLLibrary()
	{
		if (pplLibrary)
		{
			return true;
		}
		if (pplCompileFailed || !device)
		{
			return false;
		}
		@autoreleasepool
		{
			MTLCompileOptions *opts = [MTLCompileOptions new];
			opts.preprocessorMacros = @{ @"FAM_PPL" : @1 };
			NSError *err = nil;
			NSString *src = [NSString stringWithUTF8String:getMetalShaderSource()];
			id<MTLLibrary> lib = [device newLibraryWithSource:src options:opts error:&err];
			id<MTLFunction> vs = lib ? [lib newFunctionWithName:@"ffp_vs"] : nil;
			id<MTLFunction> fs = lib ? [lib newFunctionWithName:@"combiner_fs"] : nil;
			if (!lib || !vs || !fs)
			{
				pplCompileFailed = true;
				fprintf(stderr, "[Metal PostFX] Per-pixel lighting shaders failed to compile: %s\n",
					err ? [[err localizedDescription] UTF8String] : "missing entry point");
				return false;
			}
			pplLibrary = lib;
			pplVS = vs;
			pplFS = fs;
		}
		return true;
	}

	bool ensureSoftLibrary()
	{
		if (softLibrary)
		{
			return true;
		}
		if (softCompileFailed || !device)
		{
			return false;
		}
		@autoreleasepool
		{
			MTLCompileOptions *opts = [MTLCompileOptions new];
			opts.preprocessorMacros = @{ @"FAM_SOFT" : @1 };
			NSError *err = nil;
			NSString *src = [NSString stringWithUTF8String:getMetalShaderSource()];
			id<MTLLibrary> lib = [device newLibraryWithSource:src options:opts error:&err];
			id<MTLFunction> fs = lib ? [lib newFunctionWithName:@"combiner_fs"] : nil;
			if (!lib || !fs)
			{
				softCompileFailed = true;
				fprintf(stderr, "[Metal PostFX] Soft-particle shader failed to compile: %s\n",
					err ? [[err localizedDescription] UTF8String] : "missing entry point");
				return false;
			}
			softLibrary = lib;
			softFS = fs;
		}
		return true;
	}

	// Particle draws that fade against the copied scene depth (see combiner_fs FAM_SOFT).
	bool isSoftParticleDraw(bool isFfp, const RHI::GfxPipelineState &pipeline, RHI::VertexShaderHandle vsHandle,
		RHI::PixelShaderHandle psHandle, const RHI::GfxVertexLayout *layout) const
	{
		return softActive && softDepthReady && particleCapture && softFS && isFfp && layout && !layout->preTransformed &&
			vsHandle == RHI::kInvalidVertexShader && psHandle == RHI::kInvalidPixelShader &&
			activeTarget.colorTexture == shadowSceneColor && activeSampleCount <= 1u &&
			pipeline.alphaBlendEnable && pipeline.depthTestEnable && !pipeline.depthWriteEnable;
	}

	// Copies the scene depth once, just before the first particles, for soft particles to read.
	void snapshotSoftDepth()
	{
		const auto depthIt = sceneDepthForColor.find(shadowSceneColor);
		id<MTLTexture> depth = (depthIt != sceneDepthForColor.end()) ? depthIt->second : nil;
		if (!depth || depth.sampleCount > 1u || !currentCommandBuffer)
		{
			return;
		}
		if (!softDepth || softDepth.width != depth.width || softDepth.height != depth.height || softDepth.pixelFormat != depth.pixelFormat)
		{
			MTLTextureDescriptor *desc = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:depth.pixelFormat
				width:depth.width height:depth.height mipmapped:NO];
			desc.storageMode = MTLStorageModePrivate;
			desc.usage = MTLTextureUsageShaderRead;
			softDepth = [device newTextureWithDescriptor:desc];
			if (!softDepth)
			{
				return;
			}
		}
		pauseEncoderForBlitIfNeeded("soft particles");
		id<MTLBlitCommandEncoder> blit = [currentCommandBuffer blitCommandEncoder];
		if (!blit)
		{
			return;
		}
		[blit copyFromTexture:depth sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0, 0, 0)
			sourceSize:MTLSizeMake(depth.width, depth.height, 1)
			toTexture:softDepth destinationSlice:0 destinationLevel:0 destinationOrigin:MTLOriginMake(0, 0, 0)];
		[blit endEncoding];
		softDepthReady = true;
	}

	// Copies the opaque scene once, just before the first particles (surface detail reads it).
	void snapshotOpaqueColor()
	{
		const auto it = textures.find(shadowSceneColor);
		id<MTLTexture> src = (it != textures.end()) ? it->second.texture : nil;
		if (!src || src.sampleCount > 1u || !currentCommandBuffer)
		{
			return;
		}
		if (!opaqueColor || opaqueColor.width != src.width || opaqueColor.height != src.height || opaqueColor.pixelFormat != src.pixelFormat)
		{
			MTLTextureDescriptor *desc = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:src.pixelFormat
				width:src.width height:src.height mipmapped:NO];
			desc.storageMode = MTLStorageModePrivate;
			desc.usage = MTLTextureUsageShaderRead;
			opaqueColor = [device newTextureWithDescriptor:desc];
			if (!opaqueColor)
			{
				return;
			}
		}
		pauseEncoderForBlitIfNeeded("scene copy");
		id<MTLBlitCommandEncoder> blit = [currentCommandBuffer blitCommandEncoder];
		if (!blit)
		{
			return;
		}
		[blit copyFromTexture:src sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0, 0, 0)
			sourceSize:MTLSizeMake(src.width, src.height, 1)
			toTexture:opaqueColor destinationSlice:0 destinationLevel:0 destinationOrigin:MTLOriginMake(0, 0, 0)];
		[blit endEncoding];
		opaqueReady = true;
	}

	// Additive particles (fire, explosions, exhaust) are kept to draw the heat-distortion mask.
	void recordHeatDraw(const RHI::GfxGpuDrawDesc &draw, id<MTLBuffer> vb, id<MTLBuffer> ib)
	{
		const RHI::GfxPipelineState &p = draw.pipeline;
		if (activeTarget.colorTexture != shadowSceneColor || heatDraws.size() >= 2048u || draw.vertexLayout.preTransformed ||
			!p.alphaBlendEnable ||
			!(p.dstBlend == RHI::GfxBlendFactor::One ||
			  (p.srcBlend == RHI::GfxBlendFactor::One && p.dstBlend == RHI::GfxBlendFactor::InvSrcAlpha)) ||
			(p.topology != RHI::GfxPrimitiveTopology::TriangleList && p.topology != RHI::GfxPrimitiveTopology::TriangleStrip) ||
			!p.depthTestEnable || p.depthFunc == RHI::GfxCompareFunc::Always)
		{
			return; // (also anything drawn over everything, like rally and waypoint lines: not fire)
		}
		bool hasDiffuse = false, hasUV = false;
		for (uint32_t i = 0u; i < draw.vertexLayout.attributeCount; ++i)
		{
			hasDiffuse = hasDiffuse || draw.vertexLayout.attributes[i].semantic == RHI::GfxVertexAttrSemantic::Diffuse;
			hasUV = hasUV || draw.vertexLayout.attributes[i].semantic == RHI::GfxVertexAttrSemantic::TexCoord0;
		}
		const auto texIt = textures.find(draw.bindings.textures[0]);
		if (!hasDiffuse || !hasUV || texIt == textures.end() || !texIt->second.texture)
		{
			return;
		}
		HeatDraw h;
		h.geo.vertexBuffer = vb;
		h.geo.vertexOffset = draw.vertexOffsetBytes;
		h.geo.vertexCount = draw.vertexCount;
		if (ib && draw.indexCount > 0u)
		{
			h.geo.indexBuffer = ib;
			h.geo.indexType = (draw.indexFormat == RHI::GfxIndexFormat::UInt32) ? MTLIndexTypeUInt32 : MTLIndexTypeUInt16;
			h.geo.indexOffset = static_cast<NSUInteger>(draw.indexStart) * ((draw.indexFormat == RHI::GfxIndexFormat::UInt32) ? 4u : 2u);
			h.geo.indexCount = draw.indexCount;
			h.geo.baseVertex = draw.baseVertex;
		}
		h.geo.primitive = toMTLPrimitiveType(p.topology);
		h.geo.layout = draw.vertexLayout;
		h.texture = texIt->second.texture;
		float wv[16];
		famMatMul(draw.vertexUniforms.world, draw.vertexUniforms.view, wv);
		famMatMul(wv, draw.vertexUniforms.projection, h.worldViewProj);
		// 1: One/One (colour already carries the alpha); 2: premultiplied atlas batch, where fire is
		// the part with no alpha (smoke in the same batch must not shimmer).
		h.alphaWeighted = (p.dstBlend == RHI::GfxBlendFactor::InvSrcAlpha) ? 2.0f : ((p.srcBlend == RHI::GfxBlendFactor::One) ? 1.0f : 0.0f);
		h.depthTerms[0] = draw.vertexUniforms.projection[10];
		h.depthTerms[1] = draw.vertexUniforms.projection[14];
		std::memcpy(h.vp, vpPix, sizeof(h.vp));
		heatDraws.push_back(h);
	}

	// Alpha-blended particles (and the premultiplied atlas batch) as coverage for volumetric smoke.
	void recordCoverDraw(const RHI::GfxGpuDrawDesc &draw, id<MTLBuffer> vb, id<MTLBuffer> ib)
	{
		const RHI::GfxPipelineState &p = draw.pipeline;
		if (activeTarget.colorTexture != shadowSceneColor || coverDraws.size() >= 2048u || draw.vertexLayout.preTransformed ||
			!p.alphaBlendEnable || p.depthWriteEnable || p.dstBlend != RHI::GfxBlendFactor::InvSrcAlpha ||
			!(p.srcBlend == RHI::GfxBlendFactor::SrcAlpha || p.srcBlend == RHI::GfxBlendFactor::One) ||
			(p.topology != RHI::GfxPrimitiveTopology::TriangleList && p.topology != RHI::GfxPrimitiveTopology::TriangleStrip))
		{
			return;
		}
		bool hasDiffuse = false, hasUV = false;
		for (uint32_t i = 0u; i < draw.vertexLayout.attributeCount; ++i)
		{
			hasDiffuse = hasDiffuse || draw.vertexLayout.attributes[i].semantic == RHI::GfxVertexAttrSemantic::Diffuse;
			hasUV = hasUV || draw.vertexLayout.attributes[i].semantic == RHI::GfxVertexAttrSemantic::TexCoord0;
		}
		const auto texIt = textures.find(draw.bindings.textures[0]);
		if (!hasDiffuse || !hasUV || texIt == textures.end() || !texIt->second.texture)
		{
			return;
		}
		HeatDraw h;
		h.geo.vertexBuffer = vb;
		h.geo.vertexOffset = draw.vertexOffsetBytes;
		h.geo.vertexCount = draw.vertexCount;
		if (ib && draw.indexCount > 0u)
		{
			h.geo.indexBuffer = ib;
			h.geo.indexType = (draw.indexFormat == RHI::GfxIndexFormat::UInt32) ? MTLIndexTypeUInt32 : MTLIndexTypeUInt16;
			h.geo.indexOffset = static_cast<NSUInteger>(draw.indexStart) * ((draw.indexFormat == RHI::GfxIndexFormat::UInt32) ? 4u : 2u);
			h.geo.indexCount = draw.indexCount;
			h.geo.baseVertex = draw.baseVertex;
		}
		h.geo.primitive = toMTLPrimitiveType(p.topology);
		h.geo.layout = draw.vertexLayout;
		h.texture = texIt->second.texture;
		float wv[16];
		famMatMul(draw.vertexUniforms.world, draw.vertexUniforms.view, wv);
		famMatMul(wv, draw.vertexUniforms.projection, h.worldViewProj);
		std::memcpy(h.vp, vpPix, sizeof(h.vp));
		coverDraws.push_back(h);
	}

	id<MTLRenderPipelineState> coverPipeline(const RHI::GfxVertexLayout &layout)
	{
		PipelineKey key;
		key.isFfp = true;
		key.layout = layout;
		const auto it = coverPipelines.find(key);
		if (it != coverPipelines.end())
		{
			return it->second;
		}
		id<MTLRenderPipelineState> pso = nil;
		@autoreleasepool
		{
			MTLRenderPipelineDescriptor *desc = [MTLRenderPipelineDescriptor new];
			desc.vertexFunction = [postFXLibrary newFunctionWithName:@"heat_vs"];
			desc.fragmentFunction = [postFXLibrary newFunctionWithName:@"cover_fs"];
			desc.vertexDescriptor = makeFfpVertexDescriptor(layout);
			desc.colorAttachments[0].pixelFormat = MTLPixelFormatRGBA8Unorm;
			desc.colorAttachments[0].blendingEnabled = YES;
			desc.colorAttachments[0].sourceRGBBlendFactor = MTLBlendFactorOne;
			desc.colorAttachments[0].destinationRGBBlendFactor = MTLBlendFactorOneMinusSourceAlpha;
			desc.colorAttachments[0].sourceAlphaBlendFactor = MTLBlendFactorOne;
			desc.colorAttachments[0].destinationAlphaBlendFactor = MTLBlendFactorOneMinusSourceAlpha;
			NSError *err = nil;
			pso = (desc.vertexFunction && desc.fragmentFunction) ? [device newRenderPipelineStateWithDescriptor:desc error:&err] : nil;
		}
		coverPipelines.emplace(key, pso);
		return pso;
	}

	// Half-resolution coverage of the game's smoke sprites (a: how much they hide behind them).
	bool renderCoverMask(uint32_t width, uint32_t height, id<MTLTexture> depth)
	{
		if (!depth)
		{
			return false;
		}
		const uint32_t w = (std::max)(1u, width / 2u), h = (std::max)(1u, height / 2u);
		if (!coverMask || coverMask.width != w || coverMask.height != h)
		{
			coverMask = makePostFXTexture(MTLPixelFormatRGBA8Unorm, w, h);
			if (!coverMask)
			{
				return false;
			}
		}
		MTLRenderPassDescriptor *rpd = [MTLRenderPassDescriptor renderPassDescriptor];
		rpd.colorAttachments[0].texture = coverMask;
		rpd.colorAttachments[0].loadAction = MTLLoadActionClear;
		rpd.colorAttachments[0].clearColor = MTLClearColorMake(0, 0, 0, 0);
		rpd.colorAttachments[0].storeAction = MTLStoreActionStore;
		perfAttach(rpd, "smoke sprite coverage");
		id<MTLRenderCommandEncoder> enc = [currentCommandBuffer renderCommandEncoderWithDescriptor:rpd];
		if (!enc)
		{
			return false;
		}
		[enc setCullMode:MTLCullModeNone];
		[enc setFragmentTexture:depth atIndex:1];
		[enc setVertexBuffer:defaultAttrBuffer offset:0 atIndex:1];
		[enc setFragmentSamplerState:postFXLinear atIndex:0];
		for (const HeatDraw &d : coverDraws)
		{
			if (d.vp[2] > 0.0f && d.vp[3] > 0.0f)
			{
				// Scene pixels to mask pixels (the mask is half the scene's size).
				const double sx = static_cast<double>(w) / static_cast<double>(width ? width : 1u);
				const double sy = static_cast<double>(h) / static_cast<double>(height ? height : 1u);
				[enc setViewport:MTLViewport{ d.vp[0] * sx, d.vp[1] * sy, d.vp[2] * sx, d.vp[3] * sy, 0.0, 1.0 }];
			}
			id<MTLRenderPipelineState> pso = coverPipeline(d.geo.layout);
			if (!pso)
			{
				continue;
			}
			[enc setRenderPipelineState:pso];
			Metal::HeatDrawUniforms hu = {};
			std::memcpy(hu.worldViewProj, d.worldViewProj, sizeof(hu.worldViewProj));
			[enc setVertexBytes:&hu length:sizeof(hu) atIndex:2];
			[enc setFragmentBytes:&hu length:sizeof(hu) atIndex:2];
			[enc setFragmentTexture:d.texture atIndex:0];
			[enc setVertexBuffer:d.geo.vertexBuffer offset:d.geo.vertexOffset atIndex:0];
			if (d.geo.indexBuffer)
			{
				[enc drawIndexedPrimitives:d.geo.primitive indexCount:d.geo.indexCount indexType:d.geo.indexType
					indexBuffer:d.geo.indexBuffer indexBufferOffset:d.geo.indexOffset instanceCount:1
					baseVertex:d.geo.baseVertex baseInstance:0];
			}
			else
			{
				[enc drawPrimitives:d.geo.primitive vertexStart:0 vertexCount:d.geo.vertexCount];
			}
		}
		[enc endEncoding];
		return true;
	}

	id<MTLRenderPipelineState> heatPipeline(const RHI::GfxVertexLayout &layout)
	{
		PipelineKey key;
		key.isFfp = true;
		key.layout = layout;
		const auto it = heatPipelines.find(key);
		if (it != heatPipelines.end())
		{
			return it->second;
		}
		id<MTLRenderPipelineState> pso = nil;
		@autoreleasepool
		{
			MTLRenderPipelineDescriptor *desc = [MTLRenderPipelineDescriptor new];
			desc.vertexFunction = [postFXLibrary newFunctionWithName:@"heat_vs"];
			desc.fragmentFunction = [postFXLibrary newFunctionWithName:@"heat_fs"];
			desc.vertexDescriptor = makeFfpVertexDescriptor(layout);
			desc.colorAttachments[0].pixelFormat = MTLPixelFormatRGBA16Float;
			desc.colorAttachments[0].blendingEnabled = YES;
			desc.colorAttachments[0].sourceRGBBlendFactor = MTLBlendFactorOne;
			desc.colorAttachments[0].destinationRGBBlendFactor = MTLBlendFactorOne;
			desc.colorAttachments[0].sourceAlphaBlendFactor = MTLBlendFactorOne;
			desc.colorAttachments[0].destinationAlphaBlendFactor = MTLBlendFactorOne;
			NSError *err = nil;
			pso = (desc.vertexFunction && desc.fragmentFunction) ? [device newRenderPipelineStateWithDescriptor:desc error:&err] : nil;
			if (!pso)
			{
				fprintf(stderr, "[Metal PostFX] Heat pipeline failed: %s\n", err ? [[err localizedDescription] UTF8String] : "missing function");
			}
		}
		heatPipelines.emplace(key, pso);
		return pso;
	}

	// Heat-distortion mask at half resolution from this frame's additive particles.
	bool renderHeatMask(uint32_t width, uint32_t height, id<MTLTexture> depth, float softPerUnit)
	{
		if (!depth)
		{
			return false;
		}
		const uint32_t w = (std::max)(1u, width / 2u), h = (std::max)(1u, height / 2u);
		if (!heatMask || heatMask.width != w || heatMask.height != h || heatMask.pixelFormat != MTLPixelFormatRGBA16Float)
		{
			heatMask = makePostFXTexture(MTLPixelFormatRGBA16Float, w, h);
			if (!heatMask)
			{
				return false;
			}
		}
		MTLRenderPassDescriptor *rpd = [MTLRenderPassDescriptor renderPassDescriptor];
		rpd.colorAttachments[0].texture = heatMask;
		rpd.colorAttachments[0].loadAction = MTLLoadActionClear;
		rpd.colorAttachments[0].clearColor = MTLClearColorMake(0, 0, 0, 0);
		rpd.colorAttachments[0].storeAction = MTLStoreActionStore;
		perfAttach(rpd, "heat distortion + fire glow");
		id<MTLRenderCommandEncoder> enc = [currentCommandBuffer renderCommandEncoderWithDescriptor:rpd];
		if (!enc)
		{
			return false;
		}
		[enc setCullMode:MTLCullModeNone];
		[enc setVertexBuffer:defaultAttrBuffer offset:0 atIndex:1];
		[enc setFragmentSamplerState:postFXLinear atIndex:0];
		[enc setFragmentTexture:depth atIndex:1];
		for (const HeatDraw &d : heatDraws)
		{
			if (d.vp[2] > 0.0f && d.vp[3] > 0.0f)
			{
				// Scene pixels to mask pixels (the mask is half the scene's size).
				const double sx = static_cast<double>(w) / static_cast<double>(width ? width : 1u);
				const double sy = static_cast<double>(h) / static_cast<double>(height ? height : 1u);
				[enc setViewport:MTLViewport{ d.vp[0] * sx, d.vp[1] * sy, d.vp[2] * sx, d.vp[3] * sy, 0.0, 1.0 }];
			}
			id<MTLRenderPipelineState> pso = heatPipeline(d.geo.layout);
			if (!pso)
			{
				continue;
			}
			[enc setRenderPipelineState:pso];
			Metal::HeatDrawUniforms hu = {};
			std::memcpy(hu.worldViewProj, d.worldViewProj, sizeof(hu.worldViewProj));
			hu.params[0] = d.alphaWeighted;
			hu.params[1] = softPerUnit;
			hu.params[2] = d.depthTerms[0];
			hu.params[3] = d.depthTerms[1];
			[enc setVertexBytes:&hu length:sizeof(hu) atIndex:2];
			[enc setFragmentBytes:&hu length:sizeof(hu) atIndex:2];
			[enc setFragmentTexture:d.texture atIndex:0];
			[enc setVertexBuffer:d.geo.vertexBuffer offset:d.geo.vertexOffset atIndex:0];
			if (d.geo.indexBuffer)
			{
				[enc drawIndexedPrimitives:d.geo.primitive indexCount:d.geo.indexCount indexType:d.geo.indexType
					indexBuffer:d.geo.indexBuffer indexBufferOffset:d.geo.indexOffset instanceCount:1
					baseVertex:d.geo.baseVertex baseInstance:0];
			}
			else
			{
				[enc drawPrimitives:d.geo.primitive vertexStart:0 vertexCount:d.geo.vertexCount];
			}
		}
		[enc endEncoding];
		return true;
	}

	// One full-screen pass with explicit textures, both samplers (0 point, 1 linear), bytes at
	// buffer 1 and optionally an acceleration structure at buffer 2.
	bool runCustomPass(id<MTLTexture> target, id<MTLRenderPipelineState> pso, std::initializer_list<id<MTLTexture>> inputs,
		const void *bytes, size_t length, id<MTLAccelerationStructure> accel, const char *label, const std::vector<Metal::PFXLightGPU> *lights = nullptr)
	{
		if (!pso || !target)
		{
			return false;
		}
		MTLRenderPassDescriptor *rpd = [MTLRenderPassDescriptor renderPassDescriptor];
		rpd.colorAttachments[0].texture = target;
		rpd.colorAttachments[0].loadAction = MTLLoadActionDontCare;
		rpd.colorAttachments[0].storeAction = MTLStoreActionStore;
		perfAttach(rpd, label);
		id<MTLRenderCommandEncoder> enc = [currentCommandBuffer renderCommandEncoderWithDescriptor:rpd];
		if (!enc)
		{
			return false;
		}
		[enc setRenderPipelineState:pso];
		[enc setCullMode:MTLCullModeNone];
		NSUInteger index = 0u;
		for (id<MTLTexture> tex : inputs)
		{
			[enc setFragmentTexture:(tex ? tex : whiteTexture) atIndex:index++];
		}
		[enc setFragmentSamplerState:postFXPoint atIndex:0];
		[enc setFragmentSamplerState:postFXLinear atIndex:1];
		if (length <= 4096u)
		{
			[enc setFragmentBytes:bytes length:length atIndex:1];
		}
		else // more than Metal takes inline (volumetric smoke's settings)
		{
			[enc setFragmentBuffer:[device newBufferWithBytes:bytes length:length options:MTLResourceStorageModeShared] offset:0 atIndex:1];
		}
		if (lights)
		{
			static const Metal::PFXLightGPU kNoLight = {};
			[enc setFragmentBytes:(lights->empty() ? &kNoLight : lights->data()) length:(std::max)(lights->size(), size_t(1)) * sizeof(Metal::PFXLightGPU) atIndex:3];
		}
		if (accel)
		{
			[enc setFragmentAccelerationStructure:accel atBufferIndex:2];
			NSArray<id<MTLAccelerationStructure>> *meshes = rtFrames[frameIndex].meshes;
			if ([meshes count] > 0u)
			{
				std::vector<id<MTLResource>> resident;
				resident.reserve([meshes count]);
				for (id<MTLAccelerationStructure> m in meshes)
				{
					resident.push_back(m);
				}
				[enc useResources:resident.data() count:resident.size() usage:MTLResourceUsageRead stages:MTLRenderStageFragment];
			}
		}
		[enc drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
		[enc endEncoding];
		return true;
	}

	// Headroom of the display the window is on (1 = SDR only).
	float queryEdr(bool potential)
	{
#ifdef __OBJC__
		NSScreen *screen = nil;
#ifdef SAGE_USE_SDL3
		if (window)
		{
			NSWindow *nsWindow = (__bridge NSWindow *)SDL_GetPointerProperty(SDL_GetWindowProperties(window),
				SDL_PROP_WINDOW_COCOA_WINDOW_POINTER, nullptr);
			screen = nsWindow ? nsWindow.screen : nil;
		}
#endif
		if (!screen && embeddedMetalView && embeddedMetalView.window)
		{
			screen = embeddedMetalView.window.screen;
		}
		if (!screen)
		{
			screen = [NSScreen mainScreen];
		}
		if (!screen)
		{
			return 1.0f;
		}
		return static_cast<float>(potential ? screen.maximumPotentialExtendedDynamicRangeColorComponentValue
			: screen.maximumExtendedDynamicRangeColorComponentValue);
#else
		(void)potential;
		return 1.0f;
#endif
	}

	// Between frames: the scene texture takes the format and size the enabled features need
	// (float for HDR, smaller for upscaling); the game keeps seeing its logical size.
	void updateSceneBacking(RHI::TextureHandle handle)
	{
		const auto it = textures.find(handle);
		if (it == textures.end() || !it->second.texture || it->second.desc.mipLevels > 1u)
		{
			return;
		}
		MTLTextureResource &r = it->second;
		const MTLPixelFormat format = sceneFloatWanted ? MTLPixelFormatRGBA16Float : toMTLPixelFormat(r.desc.format);
		const uint32_t w = (std::max)(1u, static_cast<uint32_t>(std::lround(r.desc.width * sceneScaleWanted)));
		const uint32_t h = (std::max)(1u, static_cast<uint32_t>(std::lround(r.desc.height * sceneScaleWanted)));
		if (r.texture.pixelFormat == format && r.texture.width == w && r.texture.height == h)
		{
			return;
		}
		MTLTextureDescriptor *desc = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:format width:w height:h mipmapped:NO];
		desc.storageMode = MTLStorageModePrivate;
		desc.usage = MTLTextureUsageRenderTarget | MTLTextureUsageShaderRead;
		id<MTLTexture> tex = [device newTextureWithDescriptor:desc];
		if (!tex)
		{
			return;
		}
		r.texture = tex;
		r.mtlFormat = format;
		sceneDepthForColor.erase(handle);
		taaValid = false;
	}

	// GeneralsX @bugfix Jarrod Strachan 23/12/2026 HDR where the game draws into an in-between
	// picture first (resolution not the display's shape): that picture is 8 bits a channel and
	// stops at white. While HDR is on it is backed by floats; the game keeps seeing its own format.
	// Called just before the finished scene covers the whole of it, so nothing needs copying.
	bool updateOutputBacking(RHI::TextureHandle handle, bool hdr)
	{
		const auto it = textures.find(handle);
		if (it == textures.end() || !it->second.texture || it->second.desc.mipLevels > 1u)
		{
			return false;
		}
		MTLTextureResource &r = it->second;
		const MTLPixelFormat format = hdr ? MTLPixelFormatRGBA16Float : toMTLPixelFormat(r.desc.format);
		if (r.texture.pixelFormat != format)
		{
			MTLTextureDescriptor *desc = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:format
				width:r.texture.width height:r.texture.height mipmapped:NO];
			desc.storageMode = MTLStorageModePrivate;
			desc.usage = MTLTextureUsageRenderTarget | MTLTextureUsageShaderRead;
			id<MTLTexture> tex = [device newTextureWithDescriptor:desc];
			if (!tex)
			{
				return r.holdsHdr;
			}
			r.texture = tex;
			r.mtlFormat = format;
		}
		r.holdsHdr = hdr;
		return hdr;
	}

	// MetalFX temporal upscaler for the given input / output sizes.
	bool ensureUpscaler(uint32_t inW, uint32_t inH, uint32_t outW, uint32_t outH, MTLPixelFormat depthFormat)
	{
		if (fxUnsupported)
		{
			return false;
		}
		if (fxScaler && fxInW == inW && fxInH == inH && fxOutW == outW && fxOutH == outH && fxScaler.depthTextureFormat == depthFormat)
		{
			return true;
		}
		fxScaler = nil;
		if (![MTLFXTemporalScalerDescriptor supportsDevice:device])
		{
			fxUnsupported = true;
			fprintf(stderr, "[Metal PostFX] MetalFX temporal upscaling is not supported on this GPU.\n");
			return false;
		}
		MTLFXTemporalScalerDescriptor *d = [MTLFXTemporalScalerDescriptor new];
		d.colorTextureFormat = MTLPixelFormatRGBA16Float;
		d.depthTextureFormat = depthFormat;
		d.motionTextureFormat = MTLPixelFormatRG16Float;
		d.outputTextureFormat = MTLPixelFormatRGBA16Float;
		d.inputWidth = inW;
		d.inputHeight = inH;
		d.outputWidth = outW;
		d.outputHeight = outH;
		d.autoExposureEnabled = NO;
		fxScaler = [d newTemporalScalerWithDevice:device];
		if (!fxScaler)
		{
			fprintf(stderr, "[Metal PostFX] MetalFX temporal upscaler could not be created (%ux%u -> %ux%u).\n", inW, inH, outW, outH);
			fxUnsupported = true;
			return false;
		}
		fxInW = inW; fxInH = inH; fxOutW = outW; fxOutH = outH;
		MTLTextureDescriptor *od = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA16Float width:outW height:outH mipmapped:NO];
		od.storageMode = MTLStorageModePrivate;
		od.usage = fxScaler.outputTextureUsage | MTLTextureUsageShaderRead;
		fxOutput = [device newTextureWithDescriptor:od];
		if (!fxOutput)
		{
			fxScaler = nil;
			return false;
		}
		fprintf(stderr, "[Metal PostFX] MetalFX upscaling %ux%u -> %ux%u.\n", inW, inH, outW, outH);
		return true;
	}

	// Tiling 64^3 noise for smoke: r = value-noise fbm, g = inverted Worley fbm, b = fine Worley.
	bool ensureNoise3D()
	{
		if (noise3D)
		{
			return true;
		}
		if (noise3DFailed || !device)
		{
			return false;
		}
		constexpr int N = 64;
		std::vector<uint8_t> data(static_cast<size_t>(N) * N * N * 4u);
		auto hash = [](uint32_t x) {
			x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16;
			return x;
		};
		auto lattice = [&](int x, int y, int z, int period, uint32_t salt) {
			x = ((x % period) + period) % period; y = ((y % period) + period) % period; z = ((z % period) + period) % period;
			return static_cast<float>(hash(static_cast<uint32_t>(x + period * (y + period * z)) * 2654435761u + salt) & 0xFFFFu) / 65535.0f;
		};
		auto value = [&](float x, float y, float z, int period, uint32_t salt) {
			const int ix = static_cast<int>(std::floor(x)), iy = static_cast<int>(std::floor(y)), iz = static_cast<int>(std::floor(z));
			const float fx = x - ix, fy = y - iy, fz = z - iz;
			auto q = [](float t) { return t * t * t * (t * (t * 6.0f - 15.0f) + 10.0f); };
			const float ux = q(fx), uy = q(fy), uz = q(fz);
			float c[2][2][2];
			for (int a = 0; a < 2; ++a) for (int b = 0; b < 2; ++b) for (int d = 0; d < 2; ++d)
				c[a][b][d] = lattice(ix + a, iy + b, iz + d, period, salt);
			auto L = [](float a, float b, float t) { return a + (b - a) * t; };
			return L(L(L(c[0][0][0], c[1][0][0], ux), L(c[0][1][0], c[1][1][0], ux), uy),
				L(L(c[0][0][1], c[1][0][1], ux), L(c[0][1][1], c[1][1][1], ux), uy), uz);
		};
		auto worley = [&](float x, float y, float z, int cells, uint32_t salt) {
			const int ix = static_cast<int>(std::floor(x)), iy = static_cast<int>(std::floor(y)), iz = static_cast<int>(std::floor(z));
			float best = 9.0f;
			for (int a = -1; a <= 1; ++a) for (int b = -1; b <= 1; ++b) for (int d = -1; d <= 1; ++d)
			{
				const int cx = ix + a, cy = iy + b, cz = iz + d;
				const float px = cx + lattice(cx, cy, cz, cells, salt);
				const float py = cy + lattice(cx, cy, cz, cells, salt + 101u);
				const float pz = cz + lattice(cx, cy, cz, cells, salt + 202u);
				const float dx = px - x, dy = py - y, dz = pz - z;
				best = (std::min)(best, dx * dx + dy * dy + dz * dz);
			}
			return std::clamp(1.0f - std::sqrt(best) * 1.15f, 0.0f, 1.0f);
		};
		for (int z = 0; z < N; ++z)
		{
			for (int y = 0; y < N; ++y)
			{
				for (int x = 0; x < N; ++x)
				{
					const float u = static_cast<float>(x) / N, v = static_cast<float>(y) / N, w = static_cast<float>(z) / N;
					const float r = 0.5f * value(u * 4, v * 4, w * 4, 4, 11u) + 0.3f * value(u * 8, v * 8, w * 8, 8, 23u) +
						0.2f * value(u * 16, v * 16, w * 16, 16, 37u);
					const float g = 0.6f * worley(u * 4, v * 4, w * 4, 4, 51u) + 0.4f * worley(u * 8, v * 8, w * 8, 8, 67u);
					const float b = worley(u * 16, v * 16, w * 16, 16, 83u);
					uint8_t *o = &data[(static_cast<size_t>(z) * N * N + static_cast<size_t>(y) * N + x) * 4u];
					o[0] = static_cast<uint8_t>(std::clamp(r, 0.0f, 1.0f) * 255.0f + 0.5f);
					o[1] = static_cast<uint8_t>(g * 255.0f + 0.5f);
					o[2] = static_cast<uint8_t>(b * 255.0f + 0.5f);
					o[3] = 255;
				}
			}
		}
		MTLTextureDescriptor *desc = [MTLTextureDescriptor new];
		desc.textureType = MTLTextureType3D;
		desc.pixelFormat = MTLPixelFormatRGBA8Unorm;
		desc.width = N; desc.height = N; desc.depth = N;
		desc.usage = MTLTextureUsageShaderRead;
		desc.storageMode = MTLStorageModeShared;
		noise3D = [device newTextureWithDescriptor:desc];
		if (!noise3D)
		{
			noise3DFailed = true;
			return false;
		}
		[noise3D replaceRegion:MTLRegionMake3D(0, 0, 0, N, N, N) mipmapLevel:0 slice:0 withBytes:data.data()
			bytesPerRow:N * 4 bytesPerImage:N * N * 4];
		return true;
	}

	// Sparks, embers, debris and fireballs: instanced quads animated in the vertex shader,
	// drawn additively into a cleared linear HDR target (hidden behind the scene by depth).
	// Laser and energy beams are drawn into the same target.
	bool renderSparks(id<MTLTexture> depth, const Metal::PFXSparkUniforms &su, const Metal::PFXExplosionGPU *explosions, uint32_t count,
		const Metal::PFXBeamGPU *beams, uint32_t beamCount, const Metal::PFXPuffGPU *puffs, uint32_t puffCount)
	{
		if (puffCount > 0u && !puffPSO)
		{
			MTLRenderPipelineDescriptor *desc = [MTLRenderPipelineDescriptor new];
			desc.vertexFunction = [postFXLibrary newFunctionWithName:@"puff_vs"];
			desc.fragmentFunction = [postFXLibrary newFunctionWithName:@"puff_fs"];
			desc.colorAttachments[0].pixelFormat = MTLPixelFormatRGBA16Float;
			desc.colorAttachments[0].blendingEnabled = YES;
			desc.colorAttachments[0].sourceRGBBlendFactor = MTLBlendFactorOne;
			desc.colorAttachments[0].destinationRGBBlendFactor = MTLBlendFactorOneMinusSourceAlpha;
			desc.colorAttachments[0].sourceAlphaBlendFactor = MTLBlendFactorOne;
			desc.colorAttachments[0].destinationAlphaBlendFactor = MTLBlendFactorOneMinusSourceAlpha;
			NSError *err = nil;
			puffPSO = (desc.vertexFunction && desc.fragmentFunction) ? [device newRenderPipelineStateWithDescriptor:desc error:&err] : nil;
			if (!puffPSO)
			{
				fprintf(stderr, "[Metal PostFX] Puff pipeline failed: %s\n", err ? [[err localizedDescription] UTF8String] : "missing function");
				puffCount = 0u;
			}
		}
		if (beamCount > 0u && !beamPSO)
		{
			MTLRenderPipelineDescriptor *desc = [MTLRenderPipelineDescriptor new];
			desc.vertexFunction = [postFXLibrary newFunctionWithName:@"beam_vs"];
			desc.fragmentFunction = [postFXLibrary newFunctionWithName:@"beam_fs"];
			desc.colorAttachments[0].pixelFormat = MTLPixelFormatRGBA16Float;
			desc.colorAttachments[0].blendingEnabled = YES;
			desc.colorAttachments[0].sourceRGBBlendFactor = MTLBlendFactorOne;
			desc.colorAttachments[0].destinationRGBBlendFactor = MTLBlendFactorOne;
			desc.colorAttachments[0].sourceAlphaBlendFactor = MTLBlendFactorZero;
			desc.colorAttachments[0].destinationAlphaBlendFactor = MTLBlendFactorOne;
			NSError *err = nil;
			beamPSO = (desc.vertexFunction && desc.fragmentFunction) ? [device newRenderPipelineStateWithDescriptor:desc error:&err] : nil;
			if (!beamPSO)
			{
				fprintf(stderr, "[Metal PostFX] Beam pipeline failed: %s\n", err ? [[err localizedDescription] UTF8String] : "missing function");
				beamCount = 0u;
			}
		}
		if (!sparkPSO)
		{
			MTLRenderPipelineDescriptor *desc = [MTLRenderPipelineDescriptor new];
			desc.vertexFunction = [postFXLibrary newFunctionWithName:@"spark_vs"];
			desc.fragmentFunction = [postFXLibrary newFunctionWithName:@"spark_fs"];
			desc.colorAttachments[0].pixelFormat = MTLPixelFormatRGBA16Float;
			desc.colorAttachments[0].blendingEnabled = YES;
			desc.colorAttachments[0].rgbBlendOperation = MTLBlendOperationAdd;
			desc.colorAttachments[0].alphaBlendOperation = MTLBlendOperationAdd;
			desc.colorAttachments[0].sourceRGBBlendFactor = MTLBlendFactorOne;
			desc.colorAttachments[0].destinationRGBBlendFactor = MTLBlendFactorOne;
			desc.colorAttachments[0].sourceAlphaBlendFactor = MTLBlendFactorOne; // clods of earth: coverage
			desc.colorAttachments[0].destinationAlphaBlendFactor = MTLBlendFactorOne;
			NSError *err = nil;
			sparkPSO = (desc.vertexFunction && desc.fragmentFunction) ? [device newRenderPipelineStateWithDescriptor:desc error:&err] : nil;
			if (!sparkPSO)
			{
				fprintf(stderr, "[Metal PostFX] Spark pipeline failed: %s\n", err ? [[err localizedDescription] UTF8String] : "missing function");
				return false;
			}
		}
		MTLRenderPassDescriptor *rpd = [MTLRenderPassDescriptor renderPassDescriptor];
		rpd.colorAttachments[0].texture = postFXSparks;
		rpd.colorAttachments[0].loadAction = MTLLoadActionClear;
		rpd.colorAttachments[0].clearColor = MTLClearColorMake(0.0, 0.0, 0.0, 0.0);
		rpd.colorAttachments[0].storeAction = MTLStoreActionStore;
		perfAttach(rpd, "sparks + fireballs");
		id<MTLRenderCommandEncoder> enc = [currentCommandBuffer renderCommandEncoderWithDescriptor:rpd];
		if (!enc)
		{
			return false;
		}
		[enc setCullMode:MTLCullModeNone];
		[enc setVertexBytes:&su length:sizeof(su) atIndex:0];
		[enc setFragmentBytes:&su length:sizeof(su) atIndex:0];
		[enc setFragmentTexture:depth atIndex:0];
		[enc setFragmentSamplerState:postFXPoint atIndex:0];
		if (puffCount > 0u)
		{
			[enc setRenderPipelineState:puffPSO];
			for (uint32_t first = 0u; first < puffCount; first += Metal::kPFXPuffsAtOnce)
			{
				const uint32_t some = (std::min)(puffCount - first, Metal::kPFXPuffsAtOnce);
				[enc setVertexBytes:puffs + first length:some * sizeof(Metal::PFXPuffGPU) atIndex:1];
				[enc drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:6 instanceCount:some];
			}
		}
		if (count > 0u)
		{
			[enc setRenderPipelineState:sparkPSO];
			[enc setVertexBytes:explosions length:count * sizeof(Metal::PFXExplosionGPU) atIndex:1];
			[enc drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:6 instanceCount:count * Metal::kPFXSparksPerExplosion];
		}
		if (beamCount > 0u)
		{
			// Each beam twice: the beam itself, then the flare at its end.
			[enc setRenderPipelineState:beamPSO];
			[enc setVertexBytes:beams length:beamCount * sizeof(Metal::PFXBeamGPU) atIndex:1];
			[enc drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:Metal::kPFXBeamVertices instanceCount:beamCount * 2u];
		}
		[enc endEncoding];
		return true;
	}

	// The terrain's height field (uploaded again only when the game rebuilds it).
	bool uploadHeightField(const PostFXSettings &s)
	{
		if (!s.heightField || s.heightFieldSize[0] < 2u || s.heightFieldSize[1] < 2u)
		{
			return false;
		}
		if (heightTex && heightTexVersion == s.heightFieldVersion && heightTex.width == s.heightFieldSize[0] && heightTex.height == s.heightFieldSize[1])
		{
			return true;
		}
		MTLTextureDescriptor *desc = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatR32Float
			width:s.heightFieldSize[0] height:s.heightFieldSize[1] mipmapped:NO];
		desc.storageMode = MTLStorageModeShared;
		desc.usage = MTLTextureUsageShaderRead;
		heightTex = [device newTextureWithDescriptor:desc];
		if (!heightTex)
		{
			return false;
		}
		[heightTex replaceRegion:MTLRegionMake2D(0, 0, s.heightFieldSize[0], s.heightFieldSize[1]) mipmapLevel:0
			withBytes:s.heightField bytesPerRow:s.heightFieldSize[0] * sizeof(float)];
		heightTexVersion = s.heightFieldVersion;
		return true;
	}

	// Ground detail: rock detail on cliffs (multiplied into the scene), then grass and scrub
	// standing on the terrain, coloured from a copy of the scene under them.
	bool renderGroundDetail(id<MTLTexture> scene, id<MTLTexture> depth, id<MTLTexture> waterDepthTex, const PostFXSettings &s,
		Metal::PFXGrassUniforms &gu, const float *invViewProj)
	{
		if (!s.heightField || s.heightFieldSize[0] < 2u || s.heightFieldSize[1] < 2u || !(scene.usage & MTLTextureUsageRenderTarget))
		{
			return false;
		}
		if (!uploadHeightField(s))
		{
			return false;
		}
		if (!grassPSO || groundFormat != scene.pixelFormat)
		{
			MTLRenderPipelineDescriptor *desc = [MTLRenderPipelineDescriptor new];
			desc.vertexFunction = [postFXLibrary newFunctionWithName:@"grass_vs"];
			desc.fragmentFunction = [postFXLibrary newFunctionWithName:@"grass_fs"];
			desc.colorAttachments[0].pixelFormat = scene.pixelFormat;
			desc.depthAttachmentPixelFormat = MTLPixelFormatDepth32Float;
			NSError *err = nil;
			grassPSO = (desc.vertexFunction && desc.fragmentFunction) ? [device newRenderPipelineStateWithDescriptor:desc error:&err] : nil;
			MTLRenderPipelineDescriptor *cd = [MTLRenderPipelineDescriptor new];
			cd.vertexFunction = [postFXLibrary newFunctionWithName:@"pfx_vs"];
			cd.fragmentFunction = [postFXLibrary newFunctionWithName:@"cliff_fs"];
			cd.colorAttachments[0].pixelFormat = scene.pixelFormat;
			cd.colorAttachments[0].blendingEnabled = YES;
			cd.colorAttachments[0].rgbBlendOperation = MTLBlendOperationAdd;
			cd.colorAttachments[0].alphaBlendOperation = MTLBlendOperationAdd;
			cd.colorAttachments[0].sourceRGBBlendFactor = MTLBlendFactorDestinationColor; // multiply
			cd.colorAttachments[0].destinationRGBBlendFactor = MTLBlendFactorZero;
			cd.colorAttachments[0].sourceAlphaBlendFactor = MTLBlendFactorZero;
			cd.colorAttachments[0].destinationAlphaBlendFactor = MTLBlendFactorOne;
			cd.depthAttachmentPixelFormat = MTLPixelFormatDepth32Float;
			NSError *err2 = nil;
			cliffPSO = (cd.vertexFunction && cd.fragmentFunction) ? [device newRenderPipelineStateWithDescriptor:cd error:&err2] : nil;
			groundFormat = scene.pixelFormat;
			if (!grassPSO || !cliffPSO)
			{
				fprintf(stderr, "[Metal PostFX] Ground detail pipeline failed: %s\n",
					err ? [[err localizedDescription] UTF8String] : (err2 ? [[err2 localizedDescription] UTF8String] : "missing function"));
				grassPSO = nil;
				return false;
			}
			MTLDepthStencilDescriptor *ds = [MTLDepthStencilDescriptor new];
			ds.depthCompareFunction = MTLCompareFunctionLess;
			ds.depthWriteEnabled = YES;
			grassDepthState = [device newDepthStencilStateWithDescriptor:ds];
			MTLDepthStencilDescriptor *ds2 = [MTLDepthStencilDescriptor new];
			ds2.depthCompareFunction = MTLCompareFunctionAlways;
			ds2.depthWriteEnabled = NO;
			cliffDepthState = [device newDepthStencilStateWithDescriptor:ds2];
		}
		const uint32_t w = static_cast<uint32_t>(scene.width), h = static_cast<uint32_t>(scene.height);
		if (!groundSceneCopy || groundSceneCopy.width != w || groundSceneCopy.height != h || groundSceneCopy.pixelFormat != scene.pixelFormat)
		{
			groundSceneCopy = makePostFXTexture(scene.pixelFormat, w, h);
		}
		if (!ensureTex(grassDepth, MTLPixelFormatDepth32Float, w, h) || !groundSceneCopy)
		{
			return false;
		}

		// The clumps: a grid of cells over the ground in view, from where the corners of the
		// screen meet the terrain (refined once on the height field), nearest the camera first.
		auto unproject = [&](float x, float y, float z, float out[3]) {
			const float v[4] = { x, y, z, 1.0f };
			float r[4] = {};
			for (int c = 0; c < 4; ++c)
				r[c] = v[0] * invViewProj[0 * 4 + c] + v[1] * invViewProj[1 * 4 + c] + v[2] * invViewProj[2 * 4 + c] + v[3] * invViewProj[3 * 4 + c];
			const float iw = (std::fabs(r[3]) > 1e-9f) ? 1.0f / r[3] : 0.0f;
			out[0] = r[0] * iw; out[1] = r[1] * iw; out[2] = r[2] * iw;
		};
		auto fieldAt = [&](float x, float y) {
			const float fx = std::clamp((x - s.heightFieldOrigin[0]) / s.heightFieldSpacing, 0.0f, static_cast<float>(s.heightFieldSize[0] - 1u));
			const float fy = std::clamp((y - s.heightFieldOrigin[1]) / s.heightFieldSpacing, 0.0f, static_cast<float>(s.heightFieldSize[1] - 1u));
			return s.heightField[static_cast<size_t>(fy + 0.5f) * s.heightFieldSize[0] + static_cast<size_t>(fx + 0.5f)];
		};
		float lo[2] = { 1e9f, 1e9f }, hi[2] = { -1e9f, -1e9f };
		const float cam[3] = { gu.camPos[0], gu.camPos[1], gu.camPos[2] };
		for (int corner = 0; corner < 4; ++corner)
		{
			const float nx = (corner & 1) ? 1.0f : -1.0f, ny = (corner & 2) ? 1.0f : -1.0f;
			float a[3], b[3];
			unproject(nx, ny, 0.0f, a);
			unproject(nx, ny, 1.0f, b);
			const float dz = b[2] - a[2];
			float px = b[0], py = b[1];
			float planeZ = fieldAt(cam[0], cam[1]);
			for (int it = 0; it < 2; ++it)
			{
				if (dz < -1e-4f)
				{
					const float t = std::clamp((planeZ - a[2]) / dz, 0.0f, 1.0f);
					px = a[0] + (b[0] - a[0]) * t;
					py = a[1] + (b[1] - a[1]) * t;
				}
				planeZ = fieldAt(px, py);
			}
			// Not further than the grass can be seen.
			const float ddx = px - cam[0], ddy = py - cam[1];
			const float dl = std::sqrt(ddx * ddx + ddy * ddy);
			const float maxD = 900.0f;
			if (dl > maxD)
			{
				px = cam[0] + ddx * maxD / dl;
				py = cam[1] + ddy * maxD / dl;
			}
			lo[0] = (std::min)(lo[0], px); lo[1] = (std::min)(lo[1], py);
			hi[0] = (std::max)(hi[0], px); hi[1] = (std::max)(hi[1], py);
		}
		const float cell = 2.6f;
		lo[0] = std::floor((lo[0] - 10.0f) / cell) * cell; lo[1] = std::floor((lo[1] - 10.0f) / cell) * cell;
		hi[0] += 10.0f; hi[1] += 10.0f;
		uint32_t cols = static_cast<uint32_t>(std::clamp((hi[0] - lo[0]) / cell, 1.0f, 600.0f));
		uint32_t rows = static_cast<uint32_t>(std::clamp((hi[1] - lo[1]) / cell, 1.0f, 600.0f));
		const uint32_t maxClumps = 120000u;
		if (cols * rows > maxClumps)
		{
			// Keep the part round the middle of the view.
			const float scale = std::sqrt(static_cast<float>(maxClumps) / static_cast<float>(cols * rows));
			const uint32_t nc = (std::max)(1u, static_cast<uint32_t>(cols * scale)), nr = (std::max)(1u, static_cast<uint32_t>(rows * scale));
			lo[0] += std::floor((cols - nc) * 0.5f) * cell;
			lo[1] += std::floor((rows - nr) * 0.5f) * cell;
			cols = nc;
			rows = nr;
		}
		gu.grid[0] = lo[0]; gu.grid[1] = lo[1]; gu.grid[2] = cell; gu.grid[3] = static_cast<float>(cols);
		gu.field[0] = s.heightFieldOrigin[0]; gu.field[1] = s.heightFieldOrigin[1];
		gu.field[2] = 1.0f / s.heightFieldSpacing;
		gu.fieldSize[0] = static_cast<float>(s.heightFieldSize[0]); gu.fieldSize[1] = static_cast<float>(s.heightFieldSize[1]);
		gu.fieldSize[2] = static_cast<float>(w) / static_cast<float>(depth.width);
		gu.fieldSize[3] = static_cast<float>(h) / static_cast<float>(depth.height);
		gu.texel[0] = 1.0f / static_cast<float>(w); gu.texel[1] = 1.0f / static_cast<float>(h);
		gu.texel[2] = static_cast<float>(h);
		const uint32_t np = (std::min)(s.pusherCount, kMaxPostFXPushers);
		gu.wind[3] = static_cast<float>(np);
		for (uint32_t i = 0u; i < np; ++i)
		{
			gu.pushers[i * 4 + 0] = s.pusher[i].position[0]; gu.pushers[i * 4 + 1] = s.pusher[i].position[1];
			gu.pushers[i * 4 + 2] = s.pusher[i].radius; gu.pushers[i * 4 + 3] = s.pusher[i].strength;
		}

		id<MTLBlitCommandEncoder> blit = [currentCommandBuffer blitCommandEncoder];
		if (!blit)
		{
			return false;
		}
		[blit copyFromTexture:scene toTexture:groundSceneCopy];
		[blit endEncoding];

		MTLRenderPassDescriptor *rpd = [MTLRenderPassDescriptor renderPassDescriptor];
		rpd.colorAttachments[0].texture = scene;
		rpd.colorAttachments[0].loadAction = MTLLoadActionLoad;
		rpd.colorAttachments[0].storeAction = MTLStoreActionStore;
		rpd.depthAttachment.texture = grassDepth;
		rpd.depthAttachment.loadAction = MTLLoadActionClear;
		rpd.depthAttachment.clearDepth = 1.0;
		rpd.depthAttachment.storeAction = MTLStoreActionDontCare;
		perfAttach(rpd, "ground detail (grass, cliffs)");
		id<MTLRenderCommandEncoder> enc = [currentCommandBuffer renderCommandEncoderWithDescriptor:rpd];
		if (!enc)
		{
			return false;
		}
		[enc setCullMode:MTLCullModeNone];
		[enc setFragmentBytes:&gu length:sizeof(gu) atIndex:0];
		[enc setFragmentTexture:heightTex atIndex:0];
		[enc setFragmentTexture:depth atIndex:2];
		[enc setFragmentTexture:waterDepthTex atIndex:3];
		[enc setFragmentSamplerState:postFXLinear atIndex:0];
		[enc setFragmentSamplerState:postFXPoint atIndex:1];
		if (gu.field[3] > 0.0f)
		{
			[enc setRenderPipelineState:cliffPSO];
			[enc setDepthStencilState:cliffDepthState];
			[enc drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
		}
		if (gu.wind[2] > 0.0f)
		{
			[enc setRenderPipelineState:grassPSO];
			[enc setDepthStencilState:grassDepthState];
			[enc setVertexBytes:&gu length:sizeof(gu) atIndex:0];
			[enc setVertexTexture:heightTex atIndex:0];
			[enc setVertexTexture:groundSceneCopy atIndex:1];
			[enc setVertexTexture:depth atIndex:2];
			[enc setVertexTexture:waterDepthTex atIndex:3];
			[enc setVertexSamplerState:postFXLinear atIndex:0];
			[enc setVertexSamplerState:postFXPoint atIndex:1];
			[enc drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:6 instanceCount:cols * rows];
		}
		[enc endEncoding];
		return true;
	}

	bool ensureTex(id<MTLTexture> __strong &tex, MTLPixelFormat format, uint32_t w, uint32_t h)
	{
		w = (std::max)(1u, w);
		h = (std::max)(1u, h);
		if (tex && tex.width == w && tex.height == h && tex.pixelFormat == format)
		{
			return true;
		}
		tex = makePostFXTexture(format, w, h);
		return tex != nil;
	}

	// GeneralsX @feature Fire & Manoeuvre 23/12/2026
	// Surface reflections: the lit scene with its blurred copies, then what each surface sees.
	bool renderGloss(id<MTLTexture> scene, id<MTLTexture> depth, id<MTLTexture> light, id<MTLTexture> sky, id<MTLTexture> water,
		id<MTLAccelerationStructure> accel, const Metal::PFXSceneUniforms &su, const std::vector<Metal::PFXLightGPU> &lights, uint32_t w, uint32_t h)
	{
		const uint32_t hw = (std::max)(1u, w / 2u), hh = (std::max)(1u, h / 2u);
		if (!glossScene || glossScene.width != hw || glossScene.height != hh)
		{
			MTLTextureDescriptor *desc = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA16Float width:hw height:hh mipmapped:YES];
			desc.mipmapLevelCount = (std::min)(desc.mipmapLevelCount, static_cast<NSUInteger>(8u));
			desc.usage = MTLTextureUsageRenderTarget | MTLTextureUsageShaderRead;
			desc.storageMode = MTLStorageModePrivate;
			glossScene = [device newTextureWithDescriptor:desc];
		}
		if (!glossScene || !ensureTex(gloss, MTLPixelFormatRGBA16Float, w, h) ||
			!runCustomPass(glossScene, sceneFXPipeline("pfx_gloss_scene_fs", false), { scene, light }, &su, sizeof(su), nil, "surface reflections"))
		{
			return false;
		}
		id<MTLBlitCommandEncoder> blit = [currentCommandBuffer blitCommandEncoder];
		[blit generateMipmapsForTexture:glossScene];
		[blit endEncoding];
		return runCustomPass(gloss, sceneFXPipeline("pfx_gloss_fs", accel != nil), { scene, depth, surfaceTarget, sky, glossScene, water, su.field[2] > 0.0f ? heightTex : nil },
			&su, sizeof(su), accel, "surface reflections", &lights);
	}

	id<MTLRenderPipelineState> shadowPipeline(const RHI::GfxVertexLayout &layout, bool alphaTest)
	{
		PipelineKey key;
		key.isFfp = true;
		key.layout = layout;
		key.alphaBlendEnable = alphaTest;
		const auto it = shadowPipelines.find(key);
		if (it != shadowPipelines.end())
		{
			return it->second;
		}
		id<MTLRenderPipelineState> pso = nil;
		@autoreleasepool
		{
			MTLRenderPipelineDescriptor *desc = [MTLRenderPipelineDescriptor new];
			desc.vertexFunction = [postFXLibrary newFunctionWithName:@"shadow_vs"];
			desc.fragmentFunction = alphaTest ? [postFXLibrary newFunctionWithName:@"shadow_alpha_fs"] : nil;
			desc.vertexDescriptor = makeFfpVertexDescriptor(layout);
			desc.depthAttachmentPixelFormat = MTLPixelFormatDepth32Float;
			NSError *err = nil;
			pso = desc.vertexFunction ? [device newRenderPipelineStateWithDescriptor:desc error:&err] : nil;
			if (!pso)
			{
				fprintf(stderr, "[Metal PostFX] Shadow pipeline failed: %s\n",
					err ? [[err localizedDescription] UTF8String] : "missing function");
			}
		}
		shadowPipelines.emplace(key, pso);
		return pso;
	}

	// Called after each GPU-buffer draw while shadow capture is armed.
	void recordShadowCaster(const RHI::GfxGpuDrawDesc &draw, id<MTLBuffer> vb, id<MTLBuffer> ib,
		bool staticGeometry, uint64_t contentVersion)
	{
		if (activeTarget.colorTexture != shadowSceneColor || shadowCasters.size() >= 30000u)
		{
			return;
		}
		const RHI::GfxPipelineState &p = draw.pipeline;
		// GeneralsX @bugfix Jarrod Strachan 23/12/2026 With "show units behind buildings" on and a building in
		// view, the game draws every unit and building marking the stencil buffer as it goes. They are
		// solid all the same: leaving them out here left them without movement, and so see-through.
		if (draw.vertexLayout.preTransformed || !p.depthTestEnable || !p.depthWriteEnable ||
			(p.stencilEnable && p.stencilFunc != RHI::GfxCompareFunc::Always) ||
			p.colorWriteMask == 0u || p.zBias != 0 || p.fillMode != RHI::GfxFillMode::Solid)
		{
			return;
		}
		if (p.topology != RHI::GfxPrimitiveTopology::TriangleList && p.topology != RHI::GfxPrimitiveTopology::TriangleStrip)
		{
			return;
		}
		const bool alphaTest = draw.bindings.uniforms.alphaTestEnable != 0u && draw.bindings.uniforms.alphaRef > 0.02f;
		if (p.alphaBlendEnable && !alphaTest)
		{
			return; // translucent: does not block the sun
		}
		const float *proj = draw.vertexUniforms.projection;
		if (std::fabs(proj[11]) < 0.5f)
		{
			return; // not the perspective scene camera
		}
		if (!shadowCamValid)
		{
			float invView[16];
			if (!famMatInverse(draw.vertexUniforms.view, invView))
			{
				return;
			}
			std::memcpy(shadowCamView, draw.vertexUniforms.view, sizeof(shadowCamView));
			std::memcpy(shadowCamProj, draw.vertexUniforms.projection, sizeof(shadowCamProj));
			// The 3D view is not always the whole scene texture: it ends above the control bar (80% of
			// the height). The projection fills the view; every effect works on the whole texture. So
			// keep the projection that lands on the same pixels of the whole texture. (Without this the
			// effects' idea of where things are was right along the top edge only and drifted further
			// off down the screen: grass grew in a strip at the top and nowhere else.)
			{
				const float tw = static_cast<float>(targetPixW ? targetPixW : (std::max)(1u, targetWidth));
				const float th = static_cast<float>(targetPixH ? targetPixH : (std::max)(1u, targetHeight));
				const float sx = vpPix[2] / tw, sy = vpPix[3] / th;
				if (viewportValid && sx > 0.05f && sy > 0.05f)
				{
					shadowCamView01[0] = vpPix[0] / tw;
					shadowCamView01[1] = vpPix[1] / th;
					shadowCamView01[2] = (std::min)(shadowCamView01[0] + sx, 1.0f);
					shadowCamView01[3] = (std::min)(shadowCamView01[1] + sy, 1.0f);
					const float ox = (2.0f * vpPix[0] + vpPix[2]) / tw - 1.0f;
					const float oy = 1.0f - (2.0f * vpPix[1] + vpPix[3]) / th;
					for (int r = 0; r < 4; ++r)
					{
						shadowCamProj[r * 4 + 0] = shadowCamProj[r * 4 + 0] * sx + shadowCamProj[r * 4 + 3] * ox;
						shadowCamProj[r * 4 + 1] = shadowCamProj[r * 4 + 1] * sy + shadowCamProj[r * 4 + 3] * oy;
					}
				}
			}
			shadowCamPos[0] = invView[12];
			shadowCamPos[1] = invView[13];
			shadowCamPos[2] = invView[14];
			shadowCamValid = true;
		}
		// The sky box is re-centred on the camera every frame; it must never block the sun.
		const float *w = draw.vertexUniforms.world;
		if (std::fabs(w[12] - shadowCamPos[0]) < 0.5f && std::fabs(w[13] - shadowCamPos[1]) < 0.5f)
		{
			return;
		}
		ShadowCaster c;
		c.vertexBuffer = vb;
		c.vertexOffset = draw.vertexOffsetBytes;
		c.vertexCount = draw.vertexCount;
		if (ib && draw.indexCount > 0u)
		{
			c.indexBuffer = ib;
			c.indexType = (draw.indexFormat == RHI::GfxIndexFormat::UInt32) ? MTLIndexTypeUInt32 : MTLIndexTypeUInt16;
			c.indexOffset = static_cast<NSUInteger>(draw.indexStart) * ((draw.indexFormat == RHI::GfxIndexFormat::UInt32) ? 4u : 2u);
			c.indexCount = draw.indexCount;
			c.baseVertex = draw.baseVertex;
			c.firstVertex = draw.firstVertex;
		}
		c.primitive = toMTLPrimitiveType(p.topology);
		c.layout = draw.vertexLayout;
		c.staticGeometry = staticGeometry;
		c.contentVersion = contentVersion;
		std::memcpy(c.world, draw.vertexUniforms.world, sizeof(c.world));
		if (alphaTest)
		{
			const auto texIt = textures.find(draw.bindings.textures[0]);
			if (texIt != textures.end() && texIt->second.texture)
			{
				c.alphaTexture = texIt->second.texture;
				c.alphaRef = draw.bindings.uniforms.alphaRef;
			}
		}
		perfFrame.marked += p.stencilEnable ? 1u : 0u;
		shadowCasters.push_back(c);
	}

	// GeneralsX @bugfix Jarrod Strachan 23/12/2026 Tell temporal smoothing and upscaling how units move.
	// Finds the recorded meshes that are not where they were last frame. The same mesh can be drawn
	// many times (ten tanks of one kind), so each is paired with the nearest of last frame's places.
	void findMovedCasters()
	{
		motionDraws.clear();
		motionNow.clear();
		const auto meshId = [](const ShadowCaster &c) {
			uint64_t h = 1469598103934665603ull;
			const auto mix = [&h](uint64_t v) { h = (h ^ v) * 1099511628211ull; h ^= h >> 29; };
			mix(reinterpret_cast<uintptr_t>((__bridge const void *)c.vertexBuffer));
			mix(reinterpret_cast<uintptr_t>((__bridge const void *)c.indexBuffer));
			mix((static_cast<uint64_t>(c.vertexOffset) << 32) | c.indexCount);
			mix((static_cast<uint64_t>(c.indexOffset) << 32) ^ static_cast<uint32_t>(c.baseVertex));
			mix(c.vertexCount);
			return h;
		};
		constexpr float kFurthest = 60.0f; // further than this in one frame is a jump, not a move
		for (const ShadowCaster &c : shadowCasters)
		{
			if (!c.staticGeometry)
			{
				continue; // rewritten every frame: findMovedShapes
			}
			MotionPlace now;
			now.mesh = meshId(c);
			std::memcpy(now.world, c.world, sizeof(now.world));
			motionNow.push_back(now);
			const MotionPlace *best = nullptr;
			float bestCost = 0.0f;
			auto it = std::lower_bound(motionPrev.begin(), motionPrev.end(), now.mesh,
				[](const MotionPlace &p, uint64_t mesh) { return p.mesh < mesh; });
			for (; it != motionPrev.end() && it->mesh == now.mesh; ++it)
			{
				if (std::memcmp(it->world, c.world, sizeof(it->world)) == 0)
				{
					best = nullptr; // has not moved
					break;
				}
				float turn = 0.0f, shift = 0.0f;
				for (int k = 0; k < 16; ++k)
				{
					const float d = it->world[k] - c.world[k];
					(k < 12 ? turn : shift) += d * d;
				}
				const float cost = shift + 100.0f * turn;
				if (shift < kFurthest * kFurthest && (!best || cost < bestCost))
				{
					best = &*it;
					bestCost = cost;
				}
			}
			if (best)
			{
				MotionDraw d;
				d.caster = c;
				std::memcpy(d.prevWorld, best->world, sizeof(d.prevWorld));
				motionDraws.push_back(d);
			}
		}
		std::sort(motionNow.begin(), motionNow.end(), [](const MotionPlace &a, const MotionPlace &b) { return a.mesh < b.mesh; });
		motionPrev.swap(motionNow);
		findMovedShapes();
	}

	// GeneralsX @bugfix Jarrod Strachan 23/12/2026 Soldiers looked see-through, the more so the smaller they
	// were on screen: their shape is written anew every frame, so nothing told the smoothing that they had
	// moved, and it mixed them with the ground they were stepping onto. Keep every such shape for a frame,
	// find the same one in the last (of a squad of the same model, the nearest) and compare corner by corner.
	void findMovedShapes()
	{
		constexpr uint32_t kMostCorners = 1000000u; // 12 MB; far beyond a full army
		constexpr float kFurthest = 60.0f;
		const auto isShape = [](const ShadowCaster &c) {
			return !c.staticGeometry && c.indexBuffer && c.vertexCount >= 3u && c.vertexBuffer.storageMode == MTLStorageModeShared &&
				c.layout.stride >= 12u && c.baseVertex >= 0 &&
				c.vertexOffset + (static_cast<uint64_t>(c.baseVertex) + c.firstVertex + c.vertexCount) * c.layout.stride <= c.vertexBuffer.length;
		};
		// Each begins at a multiple of 768 bytes: Vulkan reads a buffer only from multiples of up to 256.
		const auto roomFor = [](uint32_t count) { return (count + 63u) & ~63u; };
		uint32_t corners = 0u;
		for (const ShadowCaster &c : shadowCasters)
		{
			if (isShape(c) && corners + roomFor(c.vertexCount) <= kMostCorners)
			{
				corners += roomFor(c.vertexCount);
			}
		}
		shapeNow.clear();
		const uint32_t nextIndex = (shapeIndex + 1u) % static_cast<uint32_t>(shapeBuffers.size());
		id<MTLBuffer> before = shapeBuffers[shapeIndex];
		id<MTLBuffer> now = shapeBuffers[nextIndex];
		if (corners > 0u && (!now || now.length < corners * 12u))
		{
			now = shapeBuffers[nextIndex] = [device newBufferWithLength:(corners + corners / 2u) * 12u options:MTLResourceStorageModeShared];
		}
		if (corners == 0u || !now)
		{
			shapePrev.clear();
			return;
		}
		float *const kept = static_cast<float *>(now.contents);
		const float *const old = before ? static_cast<const float *>(before.contents) : nullptr;
		const auto place = [](const float *at, const float *w, float out[3]) {
			for (int k = 0; k < 3; ++k)
			{
				out[k] = at[0] * w[k] + at[1] * w[4 + k] + at[2] * w[8 + k] + w[12 + k];
			}
		};
		uint32_t used = 0u;
		std::unordered_map<uint64_t, size_t> next; // where in shapePrev the next of a model is likely to be
		for (const ShadowCaster &c : shadowCasters)
		{
			if (!isShape(c) || used + roomFor(c.vertexCount) > corners)
			{
				continue;
			}
			MotionShape shape;
			// The indices are the model's own and stay where they are; its corners go anywhere.
			shape.mesh = (static_cast<uint64_t>(reinterpret_cast<uintptr_t>((__bridge const void *)c.indexBuffer)) * 1099511628211ull ^ c.indexOffset) * 1099511628211ull ^
				(static_cast<uint64_t>(c.indexCount) << 32 | c.vertexCount);
			shape.start = used;
			shape.count = c.vertexCount;
			std::memcpy(shape.world, c.world, sizeof(shape.world));
			const uint8_t *from = static_cast<const uint8_t *>(c.vertexBuffer.contents) + c.vertexOffset +
				static_cast<size_t>(static_cast<uint32_t>(c.baseVertex) + c.firstVertex) * c.layout.stride;
			float *to = kept + static_cast<size_t>(used) * 3u;
			for (uint32_t i = 0u; i < c.vertexCount; ++i, from += c.layout.stride)
			{
				std::memcpy(to + static_cast<size_t>(i) * 3u, from, 12u);
			}
			used += roomFor(c.vertexCount);
			for (uint32_t k = 0u; k < 4u; ++k)
			{
				place(to + static_cast<size_t>(k) * (c.vertexCount - 1u) / 3u * 3u, c.world, shape.at[k]);
			}
			shapeNow.push_back(shape);
			const auto cost = [&shape](const MotionShape &p) {
				float sum = 0.0f;
				for (int k = 0; k < 4; ++k)
				{
					for (int m = 0; m < 3; ++m)
					{
						const float d = shape.at[k][m] - p.at[k][m];
						sum += d * d;
					}
				}
				return sum;
			};
			// The game draws a model's soldiers in much the same order every frame: look there first.
			const MotionShape *best = nullptr;
			const auto known = next.find(shape.mesh);
			if (old && known != next.end() && known->second < shapePrev.size() && shapePrev[known->second].mesh == shape.mesh &&
				cost(shapePrev[known->second]) < 4.0f)
			{
				best = &shapePrev[known->second];
			}
			else if (old)
			{
				float bestCost = 4.0f * kFurthest * kFurthest;
				for (auto it = std::lower_bound(shapePrev.begin(), shapePrev.end(), shape.mesh,
					[](const MotionShape &p, uint64_t mesh) { return p.mesh < mesh; });
					it != shapePrev.end() && it->mesh == shape.mesh; ++it)
				{
					const float is = cost(*it);
					if (is < bestCost)
					{
						best = &*it;
						bestCost = is;
					}
				}
			}
			if (best)
			{
				next[shape.mesh] = static_cast<size_t>(best - shapePrev.data()) + 1u;
			}
			if (!best || (std::memcmp(best->world, c.world, sizeof(best->world)) == 0 &&
				std::memcmp(old + static_cast<size_t>(best->start) * 3u, to, static_cast<size_t>(c.vertexCount) * 12u) == 0))
			{
				continue; // new, or has not moved
			}
			MotionDraw d;
			d.caster = c;
			std::memcpy(d.prevWorld, best->world, sizeof(d.prevWorld));
			d.before = before;
			d.beforeOffset = static_cast<NSUInteger>(best->start) * 12u;
			motionDraws.push_back(d);
		}
		std::stable_sort(shapeNow.begin(), shapeNow.end(), [](const MotionShape &a, const MotionShape &b) { return a.mesh < b.mesh; });
		shapePrev.swap(shapeNow);
		shapeIndex = nextIndex;
	}

	id<MTLRenderPipelineState> motionPipeline(const RHI::GfxVertexLayout &layout, bool alphaTest, bool shape)
	{
		PipelineKey key;
		key.isFfp = true;
		key.layout = layout;
		key.alphaBlendEnable = alphaTest;
		key.sampleCount = shape ? 2u : 1u; // only tells the two apart here
		const auto it = motionPipelines.find(key);
		if (it != motionPipelines.end())
		{
			return it->second;
		}
		id<MTLRenderPipelineState> pso = nil;
		@autoreleasepool
		{
			MTLRenderPipelineDescriptor *desc = [MTLRenderPipelineDescriptor new];
			desc.vertexFunction = [postFXLibrary newFunctionWithName:(shape ? @"motion_skin_vs" : @"motion_vs")];
			desc.fragmentFunction = [postFXLibrary newFunctionWithName:(alphaTest ? @"motion_alpha_fs" : @"motion_fs")];
			desc.vertexDescriptor = makeFfpVertexDescriptor(layout);
			desc.colorAttachments[0].pixelFormat = MTLPixelFormatRG16Float;
			NSError *err = nil;
			pso = (desc.vertexFunction && desc.fragmentFunction) ? [device newRenderPipelineStateWithDescriptor:desc error:&err] : nil;
			if (!pso)
			{
				fprintf(stderr, "[Metal PostFX] Motion pipeline failed: %s\n",
					err ? [[err localizedDescription] UTF8String] : "missing function");
			}
		}
		motionPipelines.emplace(key, pso);
		return pso;
	}

	// Draws the moved meshes' own screen movement over the camera's (already in fxMotion).
	void renderUnitMotion(const float *viewProj, const float *viewProjDrawn, id<MTLTexture> depth)
	{
		if (motionDraws.empty() || !fxMotion || !depth)
		{
			return;
		}
		if (!shadowAlphaSampler)
		{
			MTLSamplerDescriptor *sd = [MTLSamplerDescriptor new];
			sd.minFilter = MTLSamplerMinMagFilterLinear;
			sd.magFilter = MTLSamplerMinMagFilterLinear;
			sd.mipFilter = MTLSamplerMipFilterLinear;
			sd.sAddressMode = MTLSamplerAddressModeRepeat;
			sd.tAddressMode = MTLSamplerAddressModeRepeat;
			shadowAlphaSampler = [device newSamplerStateWithDescriptor:sd];
		}
		MTLRenderPassDescriptor *rpd = [MTLRenderPassDescriptor renderPassDescriptor];
		rpd.colorAttachments[0].texture = fxMotion;
		rpd.colorAttachments[0].loadAction = MTLLoadActionLoad;
		rpd.colorAttachments[0].storeAction = MTLStoreActionStore;
		perfAttach(rpd, "movement of units");
		id<MTLRenderCommandEncoder> enc = [currentCommandBuffer renderCommandEncoderWithDescriptor:rpd];
		if (!enc)
		{
			return;
		}
		[enc setCullMode:MTLCullModeNone];
		[enc setVertexBuffer:defaultAttrBuffer offset:0 atIndex:1];
		[enc setFragmentTexture:depth atIndex:1];
		[enc setFragmentSamplerState:shadowAlphaSampler atIndex:0];
		id<MTLRenderPipelineState> bound = nil;
		for (const MotionDraw &d : motionDraws)
		{
			const ShadowCaster &c = d.caster;
			id<MTLRenderPipelineState> pso = motionPipeline(c.layout, c.alphaTexture != nil, d.before != nil);
			if (!pso)
			{
				continue;
			}
			if (pso != bound)
			{
				[enc setRenderPipelineState:pso];
				bound = pso;
			}
			Metal::MotionDrawUniforms mu = {};
			famMatMul(c.world, viewProjDrawn, mu.worldViewProjDrawn);
			famMatMul(c.world, viewProj, mu.worldViewProj);
			famMatMul(d.prevWorld, prevViewProj, mu.prevWorldViewProj);
			++perfFrame.moved;
			perfFrame.movedShapes += d.before ? 1u : 0u;
			mu.params[0] = c.alphaRef;
			mu.params[1] = 2.0e-5f;
			mu.params[2] = static_cast<float>(fxMotion.width);
			mu.params[3] = static_cast<float>(fxMotion.height);
			if (d.before)
			{
				mu.skin[0] = static_cast<uint32_t>(c.baseVertex) + c.firstVertex;
				[enc setVertexBuffer:d.before offset:d.beforeOffset atIndex:3];
			}
			[enc setVertexBytes:&mu length:sizeof(mu) atIndex:2];
			[enc setFragmentBytes:&mu length:sizeof(mu) atIndex:2];
			if (c.alphaTexture)
			{
				[enc setFragmentTexture:c.alphaTexture atIndex:0];
			}
			[enc setVertexBuffer:c.vertexBuffer offset:c.vertexOffset atIndex:0];
			if (c.indexBuffer)
			{
				[enc drawIndexedPrimitives:c.primitive indexCount:c.indexCount indexType:c.indexType indexBuffer:c.indexBuffer
					indexBufferOffset:c.indexOffset instanceCount:1 baseVertex:static_cast<NSInteger>(c.baseVertex) baseInstance:0];
			}
			else
			{
				[enc drawPrimitives:c.primitive vertexStart:0 vertexCount:c.vertexCount];
			}
		}
		[enc endEncoding];
	}

	bool renderShadowMap(uint32_t size, const float *lightViewProj)
	{
		if (!shadowMap || shadowMapSize != size)
		{
			MTLTextureDescriptor *desc = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatDepth32Float
				width:size height:size mipmapped:NO];
			desc.storageMode = MTLStorageModePrivate;
			desc.usage = MTLTextureUsageRenderTarget | MTLTextureUsageShaderRead;
			shadowMap = [device newTextureWithDescriptor:desc];
			shadowMapSize = shadowMap ? size : 0u;
			if (!shadowMap)
			{
				return false;
			}
		}
		if (!shadowDepthState)
		{
			MTLDepthStencilDescriptor *ds = [MTLDepthStencilDescriptor new];
			ds.depthCompareFunction = MTLCompareFunctionLess;
			ds.depthWriteEnabled = YES;
			shadowDepthState = [device newDepthStencilStateWithDescriptor:ds];
		}
		if (!shadowAlphaSampler)
		{
			MTLSamplerDescriptor *sd = [MTLSamplerDescriptor new];
			sd.minFilter = MTLSamplerMinMagFilterLinear;
			sd.magFilter = MTLSamplerMinMagFilterLinear;
			sd.mipFilter = MTLSamplerMipFilterLinear;
			sd.sAddressMode = MTLSamplerAddressModeRepeat;
			sd.tAddressMode = MTLSamplerAddressModeRepeat;
			shadowAlphaSampler = [device newSamplerStateWithDescriptor:sd];
		}
		if (!shadowDepthState || !shadowAlphaSampler)
		{
			return false;
		}

		MTLRenderPassDescriptor *rpd = [MTLRenderPassDescriptor renderPassDescriptor];
		rpd.depthAttachment.texture = shadowMap;
		rpd.depthAttachment.loadAction = MTLLoadActionClear;
		rpd.depthAttachment.storeAction = MTLStoreActionStore;
		rpd.depthAttachment.clearDepth = 1.0;
		perfAttach(rpd, "sun shadow map (scene redrawn from the sun)");
		id<MTLRenderCommandEncoder> enc = [currentCommandBuffer renderCommandEncoderWithDescriptor:rpd];
		if (!enc)
		{
			return false;
		}
		[enc setDepthStencilState:shadowDepthState];
		[enc setDepthClipMode:MTLDepthClipModeClamp]; // casters nearer than the box still block the sun
		[enc setDepthBias:0.0f slopeScale:1.75f clamp:0.0f];
		[enc setCullMode:MTLCullModeNone];
		[enc setVertexBuffer:defaultAttrBuffer offset:0 atIndex:1];

		id<MTLRenderPipelineState> boundPso = nil;
		for (const ShadowCaster &c : shadowCasters)
		{
			const bool alpha = (c.alphaTexture != nil);
			id<MTLRenderPipelineState> pso = shadowPipeline(c.layout, alpha);
			if (!pso)
			{
				continue;
			}
			if (pso != boundPso)
			{
				[enc setRenderPipelineState:pso];
				boundPso = pso;
			}
			Metal::ShadowDrawUniforms du = {};
			famMatMul(c.world, lightViewProj, du.worldLightViewProj);
			du.alpha[0] = c.alphaRef;
			[enc setVertexBytes:&du length:sizeof(du) atIndex:2];
			if (alpha)
			{
				[enc setFragmentBytes:&du length:sizeof(du) atIndex:2];
				[enc setFragmentTexture:c.alphaTexture atIndex:0];
				[enc setFragmentSamplerState:shadowAlphaSampler atIndex:0];
			}
			[enc setVertexBuffer:c.vertexBuffer offset:c.vertexOffset atIndex:0];
			if (c.indexBuffer)
			{
				[enc drawIndexedPrimitives:c.primitive
					indexCount:c.indexCount
					indexType:c.indexType
					indexBuffer:c.indexBuffer
					indexBufferOffset:c.indexOffset
					instanceCount:1
					baseVertex:static_cast<NSInteger>(c.baseVertex)
					baseInstance:0];
			}
			else
			{
				[enc drawPrimitives:c.primitive vertexStart:0 vertexCount:c.vertexCount];
			}
		}
		[enc endEncoding];
		return true;
	}

	// Ray tracing needs GPU support from render passes and its own shader library.
	bool ensureRayTracing()
	{
		if (rtChecked)
		{
			return rtAvailable;
		}
		rtChecked = true;
		if (!device || !device.supportsRaytracing || !device.supportsRaytracingFromRender)
		{
			fprintf(stderr, "[Metal RT] This GPU cannot ray trace from render passes; using shadow maps and SSAO.\n");
			return false;
		}
		const std::string src = std::string(Metal::kPostFXMSL) + Metal::kRayTracingMSL + "#define FAM_RT 1\n" + Metal::kSceneFXMSL;
		NSError *err = nil;
		rtLibrary = [device newLibraryWithSource:[NSString stringWithUTF8String:src.c_str()] options:nil error:&err];
		if (!rtLibrary)
		{
			fprintf(stderr, "[Metal RT] Shader compile failed: %s\n", err ? [[err localizedDescription] UTF8String] : "unknown error");
			return false;
		}
		MTLRenderPipelineDescriptor *desc = [MTLRenderPipelineDescriptor new];
		desc.vertexFunction = [rtLibrary newFunctionWithName:@"pfx_vs"];
		desc.fragmentFunction = [rtLibrary newFunctionWithName:@"pfx_rt_fs"];
		desc.colorAttachments[0].pixelFormat = MTLPixelFormatRGBA16Float; // shadow, distance, blocker distance
		desc.colorAttachments[1].pixelFormat = MTLPixelFormatRG16Float;
		err = nil;
		rtPipeline = (desc.vertexFunction && desc.fragmentFunction) ? [device newRenderPipelineStateWithDescriptor:desc error:&err] : nil;
		desc.colorAttachments[0].pixelFormat = MTLPixelFormatRG16Float;
		desc.fragmentFunction = [rtLibrary newFunctionWithName:@"pfx_rt_upsample_fs"];
		rtUpsamplePipeline = (rtPipeline && desc.fragmentFunction) ? [device newRenderPipelineStateWithDescriptor:desc error:&err] : nil;
		if (!rtPipeline || !rtUpsamplePipeline)
		{
			fprintf(stderr, "[Metal RT] Pipeline failed: %s\n", err ? [[err localizedDescription] UTF8String] : "missing function");
			rtLibrary = nil;
			return false;
		}
		fprintf(stderr, "[Metal RT] Hardware ray tracing ready on %s.\n", [[device name] UTF8String]);
		rtAvailable = true;
		return true;
	}

	bool ensureRTTargets(uint32_t width, uint32_t height)
	{
		// Above ~2 million pixels (e.g. Retina displays) rays are traced for one pixel in four:
		// shadows and AO are soft, and the depth-aware upsample keeps edges sharp.
		uint32_t scale = (static_cast<uint64_t>(width) * height > 2000000u) ? 2u : 1u;
		if (const char *forced = getenv("FAM_RT_SCALE")) // testing: 1 = trace every pixel, 2 = one in four
		{
			scale = (forced[0] == '1') ? 1u : (forced[0] == '2' ? 2u : scale);
		}
		const uint32_t lw = (width + scale - 1u) / scale, lh = (height + scale - 1u) / scale;
		if (postFXRT[0] && postFXRT[0].width == width && postFXRT[0].height == height && rtResScale == scale &&
			rtLowShadow[0] && rtLowShadow[0].width == lw && rtLowShadow[0].height == lh &&
			rtLowShadow[0].pixelFormat == MTLPixelFormatRGBA16Float)
		{
			return true;
		}
		rtResScale = scale;
		postFXRT[0] = makePostFXTexture(MTLPixelFormatRG16Float, width, height);
		postFXRT[1] = nil;
		for (uint32_t i = 0u; i < 2u; ++i)
		{
			rtLowShadow[i] = makePostFXTexture(MTLPixelFormatRGBA16Float, lw, lh);
			rtLowAO[i] = makePostFXTexture(MTLPixelFormatRG16Float, lw, lh);
		}
		if (!postFXRT[0] || !rtLowShadow[0] || !rtLowShadow[1] || !rtLowAO[0] || !rtLowAO[1])
		{
			postFXRT.fill(nil);
			rtLowShadow.fill(nil);
			rtLowAO.fill(nil);
			return false;
		}
		return true;
	}

	static MTLAccelerationStructureTriangleGeometryDescriptor *rtGeometry(id<MTLBuffer> vb, uint64_t vertexStart, uint32_t stride,
		id<MTLBuffer> ib, NSUInteger indexOffset, MTLIndexType indexType, uint32_t triangles)
	{
		MTLAccelerationStructureTriangleGeometryDescriptor *g = [MTLAccelerationStructureTriangleGeometryDescriptor descriptor];
		g.vertexBuffer = vb;
		g.vertexBufferOffset = static_cast<NSUInteger>(vertexStart);
		g.vertexStride = stride;
		g.vertexFormat = MTLAttributeFormatFloat3;
		if (ib)
		{
			g.indexBuffer = ib;
			g.indexBufferOffset = indexOffset;
			g.indexType = indexType;
		}
		g.triangleCount = triangles;
		g.opaque = YES;
		return g;
	}

	// Column-major 4x3: column j is row j of the D3D row-vector world matrix.
	static void rtPackTransform(const float *world, float *out12)
	{
		for (int col = 0; col < 4; ++col)
		{
			out12[col * 3 + 0] = world[col * 4 + 0];
			out12[col * 3 + 1] = world[col * 4 + 1];
			out12[col * 3 + 2] = world[col * 4 + 2];
		}
	}

	static id<MTLBuffer> rtGrowBuffer(id<MTLDevice> dev, id<MTLBuffer> buf, NSUInteger bytes, MTLResourceOptions opts)
	{
		if (buf && buf.length >= bytes)
		{
			return buf;
		}
		return [dev newBufferWithLength:(std::max<NSUInteger>)(bytes + bytes / 2u, 64u * 1024u) options:opts];
	}

	// Two-level acceleration structure for this frame: cached meshes for static geometry
	// (terrain, buildings, rigid unit parts) placed by per-instance transforms, plus one
	// mesh rebuilt each frame for geometry whose buffers change (skinned units, effects).
	// Must be called with no encoder open.
	id<MTLAccelerationStructure> buildRayTracingAccel(const PostFXSettings &settings)
	{
		// Aircraft: anything drawn inside an airborne unit's bounds is lowered to a quarter of its
		// height above the ground and seen by sun shadows only, so its shadow lies near beneath it.
		const uint32_t airCount = (std::min)(settings.airborneCount, kMaxPostFXAirborne);
		const auto airDrop = [&](const float *w) -> float
		{
			for (uint32_t i = 0u; i < airCount; ++i)
			{
				const PostFXAirborne &a = settings.airborne[i];
				const float reach = a.radius * 1.2f + 5.0f;
				const float alt = a.position[2] - a.ground;
				// Parts of the aircraft: near it and well clear of the ground (not a tank below it).
				if (alt > 8.0f && std::fabs(w[12] - a.position[0]) < reach && std::fabs(w[13] - a.position[1]) < reach &&
					std::fabs(w[14] - a.position[2]) < reach && (w[14] - a.ground) > 0.5f * alt)
				{
					return -0.75f * alt;
				}
			}
			return 0.0f;
		};
		RTFrameResources &fr = rtFrames[frameIndex];
		const size_t casterCount = shadowCasters.size();
		fr.transforms = rtGrowBuffer(device, fr.transforms, (std::max<size_t>)(casterCount, 1u) * 48u, MTLResourceStorageModeShared);
		fr.instances = rtGrowBuffer(device, fr.instances,
			(casterCount + 2u) * sizeof(MTLAccelerationStructureInstanceDescriptor), MTLResourceStorageModeShared);
		if (!fr.transforms || !fr.instances)
		{
			return nil;
		}
		float *xf = static_cast<float *>([fr.transforms contents]);
		MTLAccelerationStructureInstanceDescriptor *inst =
			static_cast<MTLAccelerationStructureInstanceDescriptor *>([fr.instances contents]);

		struct PendingBuild
		{
			id<MTLAccelerationStructure> accel;
			MTLPrimitiveAccelerationStructureDescriptor *shape;
			NSUInteger scratchSize;
		};
		std::vector<PendingBuild> builds;
		NSMutableArray<MTLAccelerationStructureTriangleGeometryDescriptor *> *dynamicGeometries = [NSMutableArray array];
		NSMutableArray<MTLAccelerationStructureTriangleGeometryDescriptor *> *dynamicAirGeometries = [NSMutableArray array];
		NSMutableArray<id<MTLAccelerationStructure>> *meshes = [NSMutableArray array];
		std::unordered_map<const void *, uint32_t> meshIndex;
		uint32_t instanceCount = 0u;
		uint32_t dynamicCount = 0u;
		uint32_t skipped = 0u;
		uint32_t newMeshes = 0u;
		std::vector<RTMeshKey> added; // to rtMeshCache, this time
		uint64_t triangles = 0u;
		const uint32_t kMaxNewMeshesPerFrame = 256u;

		for (const ShadowCaster &c : shadowCasters)
		{
			// Alpha-tested casters (fences, foliage cards) would block the sun as solid sheets;
			// strips are not supported by acceleration structures.
			if (c.alphaTexture || c.primitive != MTLPrimitiveTypeTriangle || !c.vertexBuffer)
			{
				++skipped;
				continue;
			}
			int32_t posOffset = -1;
			for (uint32_t a = 0u; a < c.layout.attributeCount && a < c.layout.attributes.size(); ++a)
			{
				const RHI::GfxVertexAttribute &attr = c.layout.attributes[a];
				if (attr.semantic == RHI::GfxVertexAttrSemantic::Position && attr.format == RHI::GfxVertexAttrFormat::Float3)
				{
					posOffset = static_cast<int32_t>(attr.offset);
				}
			}
			const uint32_t stride = c.layout.stride;
			const int64_t vertexStart = static_cast<int64_t>(c.vertexOffset) +
				static_cast<int64_t>(c.baseVertex) * static_cast<int64_t>(stride) + posOffset;
			const uint32_t indexSize = (c.indexType == MTLIndexTypeUInt32) ? 4u : 2u;
			const uint32_t triangleCount = (c.indexBuffer ? c.indexCount : c.vertexCount) / 3u;
			if (posOffset < 0 || stride == 0u || (stride % 4u) != 0u || vertexStart < 0 || (vertexStart % 4) != 0 ||
				triangleCount == 0u || (c.indexBuffer && (c.indexOffset % indexSize) != 0u))
			{
				++skipped;
				continue;
			}
			triangles += triangleCount;
			const float drop = airDrop(c.world);
			float world[16];
			std::memcpy(world, c.world, sizeof(world));
			world[14] += drop;

			id<MTLAccelerationStructure> mesh = nil;
			if (c.staticGeometry)
			{
				RTMeshKey key;
				key.vertexBuffer = (__bridge const void *)c.vertexBuffer;
				key.indexBuffer = (__bridge const void *)c.indexBuffer;
				key.vertexStart = static_cast<uint64_t>(vertexStart);
				key.indexOffset = c.indexBuffer ? c.indexOffset : 0u;
				key.version = c.contentVersion;
				key.triangles = triangleCount;
				key.stride = stride;
				key.indexType = c.indexBuffer ? indexSize : 0u;
				auto it = rtMeshCache.find(key);
				if (it != rtMeshCache.end())
				{
					mesh = it->second.accel;
					it->second.lastUsedFrame = currentFrameId;
				}
				else if (newMeshes < kMaxNewMeshesPerFrame)
				{
					MTLPrimitiveAccelerationStructureDescriptor *desc = [MTLPrimitiveAccelerationStructureDescriptor descriptor];
					desc.geometryDescriptors = @[ rtGeometry(c.vertexBuffer, key.vertexStart, stride, c.indexBuffer, c.indexOffset, c.indexType, triangleCount) ];
					const MTLAccelerationStructureSizes sizes = [device accelerationStructureSizesWithDescriptor:desc];
					mesh = [device newAccelerationStructureWithSize:sizes.accelerationStructureSize];
					if (mesh)
					{
						builds.push_back({ mesh, desc, sizes.buildScratchBufferSize });
						RTCachedMesh cached;
						cached.accel = mesh;
						cached.vertexBuffer = c.vertexBuffer;
						cached.indexBuffer = c.indexBuffer;
						cached.lastUsedFrame = currentFrameId;
						rtMeshCache.emplace(key, cached);
						added.push_back(key);
						++newMeshes;
					}
				}
			}

			if (mesh)
			{
				const void *meshKey = (__bridge const void *)mesh;
				auto mi = meshIndex.find(meshKey);
				uint32_t index;
				if (mi == meshIndex.end())
				{
					index = static_cast<uint32_t>([meshes count]);
					[meshes addObject:mesh];
					meshIndex.emplace(meshKey, index);
				}
				else
				{
					index = mi->second;
				}
				MTLAccelerationStructureInstanceDescriptor &d = inst[instanceCount++];
				std::memset(&d, 0, sizeof(d));
				rtPackTransform(world, reinterpret_cast<float *>(&d.transformationMatrix));
				d.options = MTLAccelerationStructureInstanceOptionOpaque | MTLAccelerationStructureInstanceOptionDisableTriangleCulling;
				d.mask = (drop != 0.0f) ? 0x02u : 0x01u;
				d.accelerationStructureIndex = index;
			}
			else
			{
				// Changing (or not yet cached) geometry goes into this frame's world-space mesh.
				MTLAccelerationStructureTriangleGeometryDescriptor *g =
					rtGeometry(c.vertexBuffer, static_cast<uint64_t>(vertexStart), stride, c.indexBuffer, c.indexOffset, c.indexType, triangleCount);
				rtPackTransform(world, xf + dynamicCount * 12u);
				g.transformationMatrixBuffer = fr.transforms;
				g.transformationMatrixBufferOffset = dynamicCount * 48u;
				[((drop != 0.0f) ? dynamicAirGeometries : dynamicGeometries) addObject:g];
				++dynamicCount;
			}
		}

		// Changing geometry: one world-space mesh for the world, one for lowered aircraft.
		const auto addDynamic = [&](NSMutableArray<MTLAccelerationStructureTriangleGeometryDescriptor *> *geoms,
			id<MTLAccelerationStructure> __strong &accel, NSUInteger &accelSize, uint32_t mask)
		{
			if ([geoms count] == 0u)
			{
				return;
			}
			MTLPrimitiveAccelerationStructureDescriptor *desc = [MTLPrimitiveAccelerationStructureDescriptor descriptor];
			desc.geometryDescriptors = geoms;
			desc.usage = MTLAccelerationStructureUsagePreferFastBuild;
			const MTLAccelerationStructureSizes sizes = [device accelerationStructureSizesWithDescriptor:desc];
			if (!accel || accelSize < sizes.accelerationStructureSize)
			{
				const NSUInteger size = sizes.accelerationStructureSize + sizes.accelerationStructureSize / 4u;
				accel = [device newAccelerationStructureWithSize:size];
				accelSize = accel ? size : 0u;
			}
			if (accel)
			{
				builds.push_back({ accel, desc, sizes.buildScratchBufferSize });
				MTLAccelerationStructureInstanceDescriptor &d = inst[instanceCount++];
				std::memset(&d, 0, sizeof(d));
				static const float kIdentity[16] = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 };
				rtPackTransform(kIdentity, reinterpret_cast<float *>(&d.transformationMatrix));
				d.options = MTLAccelerationStructureInstanceOptionOpaque | MTLAccelerationStructureInstanceOptionDisableTriangleCulling;
				d.mask = mask;
				d.accelerationStructureIndex = static_cast<uint32_t>([meshes count]);
				[meshes addObject:accel];
			}
		};
		addDynamic(dynamicGeometries, fr.dynamicAccel, fr.dynamicAccelSize, 0x01u);
		addDynamic(dynamicAirGeometries, fr.dynamicAirAccel, fr.dynamicAirAccelSize, 0x02u);
		if (instanceCount == 0u)
		{
			return nil;
		}

		MTLInstanceAccelerationStructureDescriptor *sceneDesc = [MTLInstanceAccelerationStructureDescriptor descriptor];
		sceneDesc.instancedAccelerationStructures = meshes;
		sceneDesc.instanceCount = instanceCount;
		sceneDesc.instanceDescriptorBuffer = fr.instances;
		sceneDesc.instanceDescriptorType = MTLAccelerationStructureInstanceDescriptorTypeDefault;
		sceneDesc.usage = MTLAccelerationStructureUsagePreferFastBuild;
		const MTLAccelerationStructureSizes sceneSizes = [device accelerationStructureSizesWithDescriptor:sceneDesc];
		if (!fr.sceneAccel || fr.sceneAccelSize < sceneSizes.accelerationStructureSize)
		{
			const NSUInteger size = sceneSizes.accelerationStructureSize + sceneSizes.accelerationStructureSize / 4u;
			fr.sceneAccel = [device newAccelerationStructureWithSize:size];
			fr.sceneAccelSize = fr.sceneAccel ? size : 0u;
		}

		// Each build gets its own slice of one scratch buffer so builds never share scratch memory.
		NSUInteger scratchTotal = (sceneSizes.buildScratchBufferSize + 255u) & ~NSUInteger(255u);
		for (const PendingBuild &b : builds)
		{
			scratchTotal += (b.scratchSize + 255u) & ~NSUInteger(255u);
		}
		fr.scratch = rtGrowBuffer(device, fr.scratch, scratchTotal, MTLResourceStorageModePrivate);
		// Out of memory: what was to be made above never is, and must not be used next time.
		const auto forgetNew = [&]()
		{
			for (const RTMeshKey &key : added)
			{
				rtMeshCache.erase(key);
			}
		};
		if (!fr.sceneAccel || !fr.scratch)
		{
			forgetNew();
			return nil;
		}

		NSUInteger scratchOffset = 0u;
		if (!builds.empty())
		{
			id<MTLAccelerationStructureCommandEncoder> enc = [currentCommandBuffer accelerationStructureCommandEncoder];
			if (!enc)
			{
				forgetNew();
				return nil;
			}
			for (const PendingBuild &b : builds)
			{
				[enc buildAccelerationStructure:b.accel descriptor:b.shape scratchBuffer:fr.scratch scratchBufferOffset:scratchOffset];
				scratchOffset += (b.scratchSize + 255u) & ~NSUInteger(255u);
			}
			[enc endEncoding];
		}
		// The instance level is built in its own encoder, after the meshes it references.
		id<MTLAccelerationStructureCommandEncoder> enc = [currentCommandBuffer accelerationStructureCommandEncoder];
		if (!enc)
		{
			return nil;
		}
		[enc buildAccelerationStructure:fr.sceneAccel descriptor:sceneDesc scratchBuffer:fr.scratch scratchBufferOffset:scratchOffset];
		[enc endEncoding];
		fr.meshes = meshes;

		// Forget meshes that have not been drawn for a while (their buffers are released with them).
		if ((currentFrameId % 120u) == 0u)
		{
			for (auto it = rtMeshCache.begin(); it != rtMeshCache.end();)
			{
				it = (it->second.lastUsedFrame + 600u < currentFrameId) ? rtMeshCache.erase(it) : std::next(it);
			}
		}
		perfFrame.rtInstances = instanceCount;
		perfFrame.rtChanging = dynamicCount;
		perfFrame.rtNewMeshes = newMeshes;
		perfFrame.rtTriangles = triangles;
		if ((rtFramesTraced++ % 1800u) == 0u)
		{
			fprintf(stderr, "[Metal RT] Tracing %u instances (%u changing meshes), %llu triangles, %zu cached meshes, %u skipped.\n",
				instanceCount, dynamicCount, static_cast<unsigned long long>(triangles), rtMeshCache.size(), skipped);
		}
		return fr.sceneAccel;
	}

	// Joint-bilateral upsample of the traced (and blurred) results into postFXRT[0] / postFXAO[0].
	bool runRTUpsample(id<MTLTexture> sceneDepth, const Metal::PFXRTUniforms &ru)
	{
		MTLRenderPassDescriptor *rpd = [MTLRenderPassDescriptor renderPassDescriptor];
		rpd.colorAttachments[0].texture = postFXRT[0];
		rpd.colorAttachments[0].loadAction = MTLLoadActionDontCare;
		rpd.colorAttachments[0].storeAction = MTLStoreActionStore;
		rpd.colorAttachments[1].texture = postFXAO[0];
		rpd.colorAttachments[1].loadAction = MTLLoadActionDontCare;
		rpd.colorAttachments[1].storeAction = MTLStoreActionStore;
		perfAttach(rpd, "ray-traced sun shadows + AO");
		id<MTLRenderCommandEncoder> enc = [currentCommandBuffer renderCommandEncoderWithDescriptor:rpd];
		if (!enc)
		{
			return false;
		}
		[enc setRenderPipelineState:rtUpsamplePipeline];
		[enc setCullMode:MTLCullModeNone];
		[enc setFragmentTexture:sceneDepth atIndex:0];
		[enc setFragmentTexture:rtLowShadow[0] atIndex:1];
		[enc setFragmentTexture:rtLowAO[0] atIndex:2];
		[enc setFragmentSamplerState:postFXPoint atIndex:0];
		[enc setFragmentBytes:&ru length:sizeof(ru) atIndex:1];
		[enc drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
		[enc endEncoding];
		return true;
	}

	bool runRayTracePass(id<MTLTexture> sceneDepth, id<MTLAccelerationStructure> accel, const Metal::PFXRTUniforms &ru)
	{
		MTLRenderPassDescriptor *rpd = [MTLRenderPassDescriptor renderPassDescriptor];
		rpd.colorAttachments[0].texture = rtLowShadow[0];
		rpd.colorAttachments[0].loadAction = MTLLoadActionDontCare;
		rpd.colorAttachments[0].storeAction = MTLStoreActionStore;
		rpd.colorAttachments[1].texture = rtLowAO[0];
		rpd.colorAttachments[1].loadAction = MTLLoadActionDontCare;
		rpd.colorAttachments[1].storeAction = MTLStoreActionStore;
		perfAttach(rpd, "ray-traced sun shadows + AO");
		id<MTLRenderCommandEncoder> enc = [currentCommandBuffer renderCommandEncoderWithDescriptor:rpd];
		if (!enc)
		{
			return false;
		}
		[enc setRenderPipelineState:rtPipeline];
		[enc setCullMode:MTLCullModeNone];
		[enc setFragmentTexture:sceneDepth atIndex:0];
		[enc setFragmentSamplerState:postFXPoint atIndex:0];
		[enc setFragmentBytes:&ru length:sizeof(ru) atIndex:1];
		[enc setFragmentAccelerationStructure:accel atBufferIndex:2];
		NSArray<id<MTLAccelerationStructure>> *meshes = rtFrames[frameIndex].meshes;
		if ([meshes count] > 0u)
		{
			std::vector<id<MTLResource>> resident;
			resident.reserve([meshes count]);
			for (id<MTLAccelerationStructure> m in meshes)
			{
				resident.push_back(m);
			}
			[enc useResources:resident.data() count:resident.size() usage:MTLResourceUsageRead stages:MTLRenderStageFragment];
		}
		[enc drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
		[enc endEncoding];
		return true;
	}

	bool ensureSceneFXTargets(uint32_t width, uint32_t height, bool lights, bool reflect)
	{
		bool ok = true;
		if (lights)
		{
			if (!postFXLights || postFXLights.width != width || postFXLights.height != height)
			{
				postFXLights = makePostFXTexture(MTLPixelFormatRGBA16Float, width, height);
			}
			ok = ok && postFXLights;
		}
		if (reflect)
		{
			if (!postFXReflect || postFXReflect.width != width || postFXReflect.height != height)
			{
				postFXReflect = makePostFXTexture(MTLPixelFormatRGBA16Float, width, height);
			}
			ok = ok && postFXReflect;
			if (!waterDepth || waterDepth.width != width || waterDepth.height != height)
			{
				MTLTextureDescriptor *desc = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatDepth32Float
					width:width height:height mipmapped:NO];
				desc.storageMode = MTLStorageModePrivate;
				desc.usage = MTLTextureUsageRenderTarget | MTLTextureUsageShaderRead;
				waterDepth = [device newTextureWithDescriptor:desc];
			}
			ok = ok && waterDepth;
		}
		return ok;
	}

	void recordWaterDraw(const RHI::GfxGpuDrawDesc &draw, id<MTLBuffer> vb, id<MTLBuffer> ib)
	{
		if (activeTarget.colorTexture != shadowSceneColor || waterDraws.size() >= 4096u || draw.vertexLayout.preTransformed)
		{
			return;
		}
		const RHI::GfxPipelineState &p = draw.pipeline;
		if (p.topology != RHI::GfxPrimitiveTopology::TriangleList && p.topology != RHI::GfxPrimitiveTopology::TriangleStrip)
		{
			return;
		}
		if (std::fabs(draw.vertexUniforms.projection[11]) < 0.5f)
		{
			return;
		}
		ShadowCaster c;
		c.vertexBuffer = vb;
		c.vertexOffset = draw.vertexOffsetBytes;
		c.vertexCount = draw.vertexCount;
		if (ib && draw.indexCount > 0u)
		{
			c.indexBuffer = ib;
			c.indexType = (draw.indexFormat == RHI::GfxIndexFormat::UInt32) ? MTLIndexTypeUInt32 : MTLIndexTypeUInt16;
			c.indexOffset = static_cast<NSUInteger>(draw.indexStart) * ((draw.indexFormat == RHI::GfxIndexFormat::UInt32) ? 4u : 2u);
			c.indexCount = draw.indexCount;
			c.baseVertex = draw.baseVertex;
		}
		c.primitive = toMTLPrimitiveType(p.topology);
		c.layout = draw.vertexLayout;
		std::memcpy(c.world, draw.vertexUniforms.world, sizeof(c.world));
		waterDraws.push_back(c);
	}

	// Scene depth with the water surfaces in front of it (min of the two), for every effect
	// that lights, shadows or hides things at the visible surface.
	bool renderSurfaceDepth(id<MTLTexture> sceneDepth, uint32_t width, uint32_t height)
	{
		if (!sceneDepth || !waterDepth || !postFXLibrary)
		{
			return false;
		}
		if (!surfaceDepth || surfaceDepth.width != sceneDepth.width || surfaceDepth.height != sceneDepth.height)
		{
			MTLTextureDescriptor *desc = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatDepth32Float
				width:sceneDepth.width height:sceneDepth.height mipmapped:NO];
			desc.storageMode = MTLStorageModePrivate;
			desc.usage = MTLTextureUsageRenderTarget | MTLTextureUsageShaderRead;
			surfaceDepth = [device newTextureWithDescriptor:desc];
			waterMask = makePostFXTexture(MTLPixelFormatR8Unorm, sceneDepth.width, sceneDepth.height);
		}
		if (!surfaceDepthPSO)
		{
			MTLRenderPipelineDescriptor *desc = [MTLRenderPipelineDescriptor new];
			desc.vertexFunction = [postFXLibrary newFunctionWithName:@"pfx_vs"];
			desc.fragmentFunction = [postFXLibrary newFunctionWithName:@"pfx_surface_depth_fs"];
			desc.depthAttachmentPixelFormat = MTLPixelFormatDepth32Float;
			desc.colorAttachments[0].pixelFormat = MTLPixelFormatR8Unorm;
			NSError *err = nil;
			surfaceDepthPSO = (desc.vertexFunction && desc.fragmentFunction)
				? [device newRenderPipelineStateWithDescriptor:desc error:&err] : nil;
			if (!surfaceDepthPSO)
			{
				fprintf(stderr, "[Metal PostFX] Surface depth pipeline failed: %s\n",
					err ? [[err localizedDescription] UTF8String] : "missing function");
				return false;
			}
		}
		if (!depthAlwaysState)
		{
			MTLDepthStencilDescriptor *ds = [MTLDepthStencilDescriptor new];
			ds.depthCompareFunction = MTLCompareFunctionAlways;
			ds.depthWriteEnabled = YES;
			depthAlwaysState = [device newDepthStencilStateWithDescriptor:ds];
		}
		if (!surfaceDepth || !waterMask || !depthAlwaysState)
		{
			return false;
		}
		MTLRenderPassDescriptor *rpd = [MTLRenderPassDescriptor renderPassDescriptor];
		rpd.colorAttachments[0].texture = waterMask;
		rpd.colorAttachments[0].loadAction = MTLLoadActionDontCare;
		rpd.colorAttachments[0].storeAction = MTLStoreActionStore;
		rpd.depthAttachment.texture = surfaceDepth;
		rpd.depthAttachment.loadAction = MTLLoadActionDontCare;
		rpd.depthAttachment.storeAction = MTLStoreActionStore;
		perfAttach(rpd, "water surface depth");
		id<MTLRenderCommandEncoder> enc = [currentCommandBuffer renderCommandEncoderWithDescriptor:rpd];
		if (!enc)
		{
			return false;
		}
		[enc setRenderPipelineState:surfaceDepthPSO];
		[enc setDepthStencilState:depthAlwaysState];
		[enc setCullMode:MTLCullModeNone];
		[enc setFragmentTexture:sceneDepth atIndex:0];
		[enc setFragmentTexture:waterDepth atIndex:1];
		const uint32_t waterSize[2] = { (std::min)(width, static_cast<uint32_t>(waterDepth.width)),
			(std::min)(height, static_cast<uint32_t>(waterDepth.height)) };
		[enc setFragmentBytes:waterSize length:sizeof(waterSize) atIndex:1];
		[enc drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
		[enc endEncoding];
		return true;
	}

	// Depth of the water surfaces alone, from the scene camera.
	bool renderWaterDepth(const float *viewProj)
	{
		if (!shadowDepthState)
		{
			MTLDepthStencilDescriptor *ds = [MTLDepthStencilDescriptor new];
			ds.depthCompareFunction = MTLCompareFunctionLess;
			ds.depthWriteEnabled = YES;
			shadowDepthState = [device newDepthStencilStateWithDescriptor:ds];
		}
		MTLRenderPassDescriptor *rpd = [MTLRenderPassDescriptor renderPassDescriptor];
		rpd.depthAttachment.texture = waterDepth;
		rpd.depthAttachment.loadAction = MTLLoadActionClear;
		rpd.depthAttachment.storeAction = MTLStoreActionStore;
		rpd.depthAttachment.clearDepth = 1.0;
		perfAttach(rpd, "water surface depth");
		id<MTLRenderCommandEncoder> enc = [currentCommandBuffer renderCommandEncoderWithDescriptor:rpd];
		if (!enc || !shadowDepthState)
		{
			return false;
		}
		[enc setDepthStencilState:shadowDepthState];
		[enc setCullMode:MTLCullModeNone];
		[enc setVertexBuffer:defaultAttrBuffer offset:0 atIndex:1];
		id<MTLRenderPipelineState> bound = nil;
		for (const ShadowCaster &c : waterDraws)
		{
			id<MTLRenderPipelineState> pso = shadowPipeline(c.layout, false);
			if (!pso)
			{
				continue;
			}
			if (pso != bound)
			{
				[enc setRenderPipelineState:pso];
				bound = pso;
			}
			Metal::ShadowDrawUniforms du = {};
			famMatMul(c.world, viewProj, du.worldLightViewProj);
			[enc setVertexBytes:&du length:sizeof(du) atIndex:2];
			[enc setVertexBuffer:c.vertexBuffer offset:c.vertexOffset atIndex:0];
			if (c.indexBuffer)
			{
				[enc drawIndexedPrimitives:c.primitive indexCount:c.indexCount indexType:c.indexType indexBuffer:c.indexBuffer
					indexBufferOffset:c.indexOffset instanceCount:1 baseVertex:static_cast<NSInteger>(c.baseVertex) baseInstance:0];
			}
			else
			{
				[enc drawPrimitives:c.primitive vertexStart:0 vertexCount:c.vertexCount];
			}
		}
		[enc endEncoding];
		return true;
	}

	id<MTLRenderPipelineState> sceneFXPipeline(const char *fragmentName, bool rt, MTLPixelFormat format = MTLPixelFormatRGBA16Float)
	{
		if (!rt)
		{
			return postFXPipeline(fragmentName, format, MTLPixelFormatInvalid, 1u, false);
		}
		const std::string cacheKey = std::string(fragmentName) + ":" + std::to_string(static_cast<unsigned long>(format));
		const auto it = rtPassPipelines.find(cacheKey);
		if (it != rtPassPipelines.end())
		{
			return it->second;
		}
		MTLRenderPipelineDescriptor *desc = [MTLRenderPipelineDescriptor new];
		desc.vertexFunction = [rtLibrary newFunctionWithName:@"pfx_vs"];
		desc.fragmentFunction = [rtLibrary newFunctionWithName:[NSString stringWithUTF8String:fragmentName]];
		desc.colorAttachments[0].pixelFormat = format;
		NSError *err = nil;
		id<MTLRenderPipelineState> pso = (desc.vertexFunction && desc.fragmentFunction)
			? [device newRenderPipelineStateWithDescriptor:desc error:&err] : nil;
		if (!pso)
		{
			fprintf(stderr, "[Metal RT] Pipeline '%s' failed: %s\n", fragmentName,
				err ? [[err localizedDescription] UTF8String] : "missing function");
		}
		rtPassPipelines.emplace(cacheKey, pso);
		return pso;
	}

	// Which of these lights (or craters) can be seen in each square of the picture (pfx_near_tile_fs).
	id<MTLTexture> runNearTiles(id<MTLTexture> __strong &tiles, const Metal::PFXSceneUniforms &su, const std::vector<Metal::PFXLightGPU> &reach,
		uint32_t width, uint32_t height, const char *label)
	{
		static constexpr uint32_t kTile = 32u; // NEAR_TILE in the shader
		Metal::PFXSceneUniforms tu = su;
		tu.params[1] = static_cast<float>(reach.size());
		return ensureTex(tiles, MTLPixelFormatRGBA32Uint, (width + kTile - 1u) / kTile, (height + kTile - 1u) / kTile) &&
			runCustomPass(tiles, sceneFXPipeline("pfx_near_tile_fs", false, MTLPixelFormatRGBA32Uint), {}, &tu, sizeof(tu), nil, label, &reach)
			? tiles : nil;
	}

	bool runSceneFXPass(id<MTLTexture> target, const char *fragmentName, std::initializer_list<id<MTLTexture>> inputs,
		const Metal::PFXSceneUniforms &su, const Metal::PFXLightGPU *lights, uint32_t lightCount,
		id<MTLAccelerationStructure> accel, bool scissorToLights = true)
	{
		id<MTLRenderPipelineState> pso = sceneFXPipeline(fragmentName, accel != nil);
		if (!pso)
		{
			return false;
		}
		// Lights only reach part of the screen: shade just the rectangle around their spheres
		// (outside it the target is cleared to no light, which costs nothing on Apple GPUs).
		MTLScissorRect scissor = { 0u, 0u, target.width, target.height };
		bool useScissor = false;
		if (lightCount > 0u && scissorToLights)
		{
			float minX = 1.0f, minY = 1.0f, maxX = 0.0f, maxY = 0.0f;
			bool full = false;
			for (uint32_t i = 0u; i < lightCount && !full; ++i)
			{
				const float r = lights[i].colorOuter[3];
				for (int c = 0; c < 8; ++c)
				{
					const float p[3] = { lights[i].posInner[0] + ((c & 1) ? r : -r), lights[i].posInner[1] + ((c & 2) ? r : -r),
						lights[i].posInner[2] + ((c & 4) ? r : -r) };
					float clip[4];
					for (int j = 0; j < 4; ++j)
					{
						clip[j] = p[0] * su.viewProj[j] + p[1] * su.viewProj[4 + j] + p[2] * su.viewProj[8 + j] + su.viewProj[12 + j];
					}
					if (clip[3] <= 1e-3f)
					{
						full = true; // a corner is behind the camera: the sphere may cover anything
						break;
					}
					const float sx = clip[0] / clip[3] * 0.5f + 0.5f, sy = 0.5f - clip[1] / clip[3] * 0.5f;
					minX = (std::min)(minX, sx); maxX = (std::max)(maxX, sx);
					minY = (std::min)(minY, sy); maxY = (std::max)(maxY, sy);
				}
			}
			if (!full)
			{
				minX = std::clamp(minX, 0.0f, 1.0f); maxX = std::clamp(maxX, 0.0f, 1.0f);
				minY = std::clamp(minY, 0.0f, 1.0f); maxY = std::clamp(maxY, 0.0f, 1.0f);
				const NSUInteger x0 = static_cast<NSUInteger>(std::floor(minX * target.width));
				const NSUInteger y0 = static_cast<NSUInteger>(std::floor(minY * target.height));
				const NSUInteger x1 = (std::min)(target.width, static_cast<NSUInteger>(std::ceil(maxX * target.width)) + 1u);
				const NSUInteger y1 = (std::min)(target.height, static_cast<NSUInteger>(std::ceil(maxY * target.height)) + 1u);
				scissor = { x0, y0, (x1 > x0) ? x1 - x0 : 0u, (y1 > y0) ? y1 - y0 : 0u };
				useScissor = true;
			}
		}
		MTLRenderPassDescriptor *rpd = [MTLRenderPassDescriptor renderPassDescriptor];
		rpd.colorAttachments[0].texture = target;
		rpd.colorAttachments[0].loadAction = useScissor ? MTLLoadActionClear : MTLLoadActionDontCare;
		rpd.colorAttachments[0].clearColor = MTLClearColorMake(0.0, 0.0, 0.0, 0.0);
		rpd.colorAttachments[0].storeAction = MTLStoreActionStore;
		perfAttach(rpd, std::strstr(fragmentName, "lights") ? "dynamic lights" :
			(std::strstr(fragmentName, "pfx_water") ? "water detail" :
			(std::strstr(fragmentName, "pfx_weather") ? "weather (clouds, rain, wet ground, craters)" : "water reflections")));
		id<MTLRenderCommandEncoder> enc = [currentCommandBuffer renderCommandEncoderWithDescriptor:rpd];
		if (!enc)
		{
			return false;
		}
		[enc setRenderPipelineState:pso];
		[enc setCullMode:MTLCullModeNone];
		if (useScissor)
		{
			if (scissor.width == 0u || scissor.height == 0u)
			{
				[enc endEncoding];
				return true; // no light on screen
			}
			[enc setScissorRect:scissor];
		}
		NSUInteger index = 0u;
		for (id<MTLTexture> tex : inputs)
		{
			[enc setFragmentTexture:tex atIndex:index++];
		}
		[enc setFragmentSamplerState:postFXPoint atIndex:0];
		[enc setFragmentSamplerState:postFXLinear atIndex:1];
		[enc setFragmentBytes:&su length:sizeof(su) atIndex:1];
		static const Metal::PFXLightGPU kNoLight = {};
		[enc setFragmentBytes:(lightCount ? static_cast<const void *>(lights) : &kNoLight)
			length:(lightCount ? lightCount : 1u) * sizeof(Metal::PFXLightGPU) atIndex:3];
		if (accel)
		{
			[enc setFragmentAccelerationStructure:accel atBufferIndex:2];
			NSArray<id<MTLAccelerationStructure>> *meshes = rtFrames[frameIndex].meshes;
			std::vector<id<MTLResource>> resident;
			for (id<MTLAccelerationStructure> m in meshes)
			{
				resident.push_back(m);
			}
			if (!resident.empty())
			{
				[enc useResources:resident.data() count:resident.size() usage:MTLResourceUsageRead stages:MTLRenderStageFragment];
			}
		}
		[enc drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
		[enc endEncoding];
		return true;
	}

	// The clear sky for a sun this high, made again when it has moved enough to see.
	id<MTLTexture> skyPictureFor(float sunHeight)
	{
		if (skyPicture && std::fabs(sunHeight - skyPictureHeight) < 0.004f)
		{
			return skyPicture;
		}
		std::vector<float> rgba;
		makeSkyPicture(sunHeight, rgba);
		std::vector<__fp16> half(rgba.size());
		for (size_t i = 0; i < rgba.size(); ++i)
			half[i] = rgba[i];
		MTLTextureDescriptor *desc = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA16Float
			width:kSkyPictureWidth height:kSkyPictureHeight mipmapped:NO];
		desc.usage = MTLTextureUsageShaderRead;
		id<MTLTexture> made = [device newTextureWithDescriptor:desc]; // a new one: the GPU may still read the last
		if (!made)
		{
			return skyPicture;
		}
		[made replaceRegion:MTLRegionMake2D(0, 0, kSkyPictureWidth, kSkyPictureHeight) mipmapLevel:0 withBytes:half.data()
			bytesPerRow:kSkyPictureWidth * 4u * sizeof(__fp16)];
		skyPicture = made;
		skyPictureHeight = sunHeight;
		return skyPicture;
	}

	bool runShadowResolve(id<MTLTexture> sceneDepth, const Metal::PFXShadowUniforms &su)
	{
		id<MTLRenderPipelineState> pso = postFXPipeline("pfx_shadow_fs", postFXShadow.pixelFormat, MTLPixelFormatInvalid, 1u, false);
		if (!pso || !shadowMap)
		{
			return false;
		}
		MTLRenderPassDescriptor *rpd = [MTLRenderPassDescriptor renderPassDescriptor];
		rpd.colorAttachments[0].texture = postFXShadow;
		rpd.colorAttachments[0].loadAction = MTLLoadActionDontCare;
		rpd.colorAttachments[0].storeAction = MTLStoreActionStore;
		perfAttach(rpd, "sun shadow resolve");
		id<MTLRenderCommandEncoder> enc = [currentCommandBuffer renderCommandEncoderWithDescriptor:rpd];
		if (!enc)
		{
			return false;
		}
		[enc setRenderPipelineState:pso];
		[enc setCullMode:MTLCullModeNone];
		[enc setFragmentTexture:sceneDepth atIndex:0];
		[enc setFragmentTexture:shadowMap atIndex:1];
		[enc setFragmentSamplerState:postFXPoint atIndex:0];
		[enc setFragmentBytes:&su length:sizeof(su) atIndex:1];
		[enc drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
		[enc endEncoding];
		return true;
	}

	// lastOfFrame: nothing draws to the screen after this, so its depth need not be written out.
	void endActiveEncoder(bool lastOfFrame = false)
	{
		if (currentEncoder)
		{
			if (screenDepthUndecided)
			{
				const MTLStoreAction keep = lastOfFrame ? MTLStoreActionDontCare : MTLStoreActionStore;
				[currentEncoder setDepthStoreAction:keep];
				[currentEncoder setStencilStoreAction:keep];
				screenDepthUndecided = false;
			}
			[currentEncoder endEncoding];
			currentEncoder = nil;
		}
		hasActiveTarget = false;
		resetEncoderCaches();
	}

	void pauseEncoderForBlitIfNeeded(const char *why)
	{
		if (currentEncoder && hasActiveTarget)
		{
			if (perfEnabled)
			{
				++perfPauses[why];
			}
			savedTarget = activeTarget;
			savedViewport = currentViewport;
			pendingReopenTarget = true;
			endActiveEncoder();
		}
	}

	void refreshDrawableSize()
	{
#ifdef SAGE_USE_SDL3
#ifdef __OBJC__
		if (embeddedMetalView || window)
#else
		if (window)
#endif
		{
			int pixW = 0;
			int pixH = 0;
			float scale = 0.0f;
#ifdef __OBJC__
			if (embeddedMetalView)
			{
				if (embeddedMetalView.superview)
				{
					embeddedMetalView.frame = embeddedMetalView.superview.bounds;
				}
				const NSRect backingBounds = [embeddedMetalView convertRectToBacking:embeddedMetalView.bounds];
				pixW = static_cast<int>(backingBounds.size.width + 0.5);
				pixH = static_cast<int>(backingBounds.size.height + 0.5);
				if (pixW <= 0 || pixH <= 0)
				{
					pixW = static_cast<int>(swapchain.width);
					pixH = static_cast<int>(swapchain.height);
				}
				scale = embeddedMetalView.window ? static_cast<float>(embeddedMetalView.window.backingScaleFactor) : 1.0f;
			}
			else
#endif
			{
				SDL_GetWindowSizeInPixels(window, &pixW, &pixH);
				scale = SDL_GetWindowDisplayScale(window);
			}
			if (pixW > 0 && pixH > 0)
			{
				const uint32_t newW = static_cast<uint32_t>(pixW);
				const uint32_t newH = static_cast<uint32_t>(pixH);
				if (!drawableSizeInitialized || newW != drawablePixW || newH != drawablePixH)
				{
					drawablePixW = newW;
					drawablePixH = newH;
					drawableSizeInitialized = true;
					if (metalLayer)
					{
						metalLayer.drawableSize = CGSizeMake(drawablePixW, drawablePixH);
						if (scale > 0.0f)
						{
							metalLayer.contentsScale = static_cast<CGFloat>(scale);
						}
					}
				}
			}
		}
#endif
	}

	id<MTLTexture> createDepthTexture(uint32_t width, uint32_t height, uint32_t sampleCount = 1u)
	{
		MTLTextureDescriptor *desc = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatDepth32Float_Stencil8
			width:(std::max)(1u, width)
			height:(std::max)(1u, height)
			mipmapped:NO];
		if (sampleCount > 1u)
		{
			desc.textureType = MTLTextureType2DMultisample;
			desc.sampleCount = sampleCount;
		}
		desc.storageMode = MTLStorageModePrivate;
		// Fire & Manoeuvre: ShaderRead so post-processing (SSAO) can sample scene depth.
		desc.usage = MTLTextureUsageRenderTarget | (sampleCount > 1u ? 0u : MTLTextureUsageShaderRead);
		return [device newTextureWithDescriptor:desc];
	}

	id<MTLTexture> ensureMainDepthTexture(uint32_t width, uint32_t height)
	{
		if (!mainDepthTexture || mainDepthW != width || mainDepthH != height)
		{
			mainDepthTexture = createDepthTexture(width, height, 1u);
			mainDepthW = width;
			mainDepthH = height;
		}
		return mainDepthTexture;
	}

	bool ensureMsaaTargets(uint32_t width, uint32_t height, uint32_t samples)
	{
		if (!width || !height || samples <= 1u)
		{
			return false;
		}
		if (msaaColorTexture && msaaDepthTexture && msaaW == width && msaaH == height && msaaSamples == samples &&
			msaaColorTexture.pixelFormat == metalLayer.pixelFormat)
		{
			return true;
		}
		MTLTextureDescriptor *colorDesc = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:metalLayer.pixelFormat
			width:width
			height:height
			mipmapped:NO];
		colorDesc.textureType = MTLTextureType2DMultisample;
		colorDesc.sampleCount = samples;
		colorDesc.storageMode = MTLStorageModePrivate;
		colorDesc.usage = MTLTextureUsageRenderTarget;
		msaaColorTexture = [device newTextureWithDescriptor:colorDesc];
		msaaDepthTexture = createDepthTexture(width, height, samples);
		if (msaaColorTexture && msaaDepthTexture)
		{
			msaaW = width;
			msaaH = height;
			msaaSamples = samples;
			return true;
		}
		msaaColorTexture = nil;
		msaaDepthTexture = nil;
		return false;
	}

	id<MTLTexture> ensureOffscreenDepthTexture(uint32_t width, uint32_t height, uint32_t sampleCount = 1u)
	{
		const uint64_t key = makeDepthKey(width, height, sampleCount);
		const auto it = offscreenDepthCache.find(key);
		if (it != offscreenDepthCache.end())
		{
			return it->second;
		}
		id<MTLTexture> depthTex = createDepthTexture(width, height, sampleCount);
		if (depthTex)
		{
			offscreenDepthCache.emplace(key, depthTex);
		}
		return depthTex;
	}

	bool uploadBytesToPrivateTexture(
		id<MTLTexture> dstTex,
		uint32_t mipLevel,
		uint32_t width,
		uint32_t height,
		const uint8_t *data,
		uint32_t rowPitch,
		uint32_t rowCount)
	{
		if (!dstTex || !data || !width || !height || !rowCount || !rowPitch)
		{
			return false;
		}
		const size_t totalBytes = static_cast<size_t>(rowPitch) * rowCount;
		id<MTLBuffer> staging = [device newBufferWithBytes:data length:totalBytes options:MTLResourceStorageModeShared];
		if (!staging)
		{
			return false;
		}

		pauseEncoderForBlitIfNeeded("picture upload");

		id<MTLCommandBuffer> cmdBuf = currentCommandBuffer;
		bool temporaryCmdBuf = false;
		if (!cmdBuf)
		{
			cmdBuf = [commandQueue commandBuffer];
			temporaryCmdBuf = true;
		}
		if (!cmdBuf)
		{
			return false;
		}

		id<MTLBlitCommandEncoder> blit = [cmdBuf blitCommandEncoder];
		if (!blit)
		{
			return false;
		}
		[blit copyFromBuffer:staging
			sourceOffset:0
			sourceBytesPerRow:rowPitch
			sourceBytesPerImage:totalBytes
			sourceSize:MTLSizeMake(width, height, 1)
			toTexture:dstTex
			destinationSlice:0
			destinationLevel:mipLevel
			destinationOrigin:MTLOriginMake(0, 0, 0)];
		[blit endEncoding];

		if (temporaryCmdBuf)
		{
			[cmdBuf addCompletedHandler:^(id<MTLCommandBuffer>) {
				(void)staging;
			}];
			[cmdBuf commit];
		}
		else
		{
			frameRings[frameIndex].transientBuffers.push_back(staging);
		}
		return true;
	}

	id<MTLSamplerState> getOrCreateSampler(const RHI::GfxSamplerState &state, uint64_t &outKey)
	{
		outKey = static_cast<uint64_t>(state.addressU) |
			(static_cast<uint64_t>(state.addressV) << 3) |
			(static_cast<uint64_t>(state.magFilter) << 6) |
			(static_cast<uint64_t>(state.minFilter) << 8) |
			(static_cast<uint64_t>(state.mipFilter) << 10) |
			(static_cast<uint64_t>(state.mipDisable) << 12) |
			(static_cast<uint64_t>(state.anisotropic) << 13) |
			(static_cast<uint64_t>(state.maxMipLevel & 255u) << 14) |
			(static_cast<uint64_t>(state.maxAnisotropy & 31u) << 22);

		const auto it = samplerCache.find(outKey);
		if (it != samplerCache.end())
		{
			return it->second;
		}

		@autoreleasepool
		{
			MTLSamplerDescriptor *desc = [[MTLSamplerDescriptor alloc] init];
			desc.sAddressMode = toMTLAddressMode(state.addressU);
			desc.tAddressMode = toMTLAddressMode(state.addressV);
			desc.rAddressMode = MTLSamplerAddressModeClampToEdge;

			const bool linearMag = state.anisotropic || state.magFilter == RHI::GfxFilterMode::Linear;
			const bool linearMin = state.anisotropic || state.minFilter == RHI::GfxFilterMode::Linear;
			desc.magFilter = linearMag ? MTLSamplerMinMagFilterLinear : MTLSamplerMinMagFilterNearest;
			desc.minFilter = linearMin ? MTLSamplerMinMagFilterLinear : MTLSamplerMinMagFilterNearest;

			// Keep MTLSamplerMipFilterNearest when mipDisable is true so lodMinClamp/lodMaxClamp works cleanly
			if (state.mipDisable)
			{
				desc.mipFilter = MTLSamplerMipFilterNearest;
				desc.lodMinClamp = static_cast<float>(state.maxMipLevel);
				desc.lodMaxClamp = static_cast<float>(state.maxMipLevel);
			}
			else
			{
				desc.mipFilter = (state.mipFilter == RHI::GfxFilterMode::Linear)
					? MTLSamplerMipFilterLinear
					: MTLSamplerMipFilterNearest;
				desc.lodMinClamp = static_cast<float>(state.maxMipLevel);
				desc.lodMaxClamp = FLT_MAX;
			}
			desc.maxAnisotropy = state.anisotropic ? std::clamp(static_cast<NSUInteger>(state.maxAnisotropy), NSUInteger{ 1 }, NSUInteger{ 16 }) : 1;

			id<MTLSamplerState> sampler = [device newSamplerStateWithDescriptor:desc];
			if (sampler)
			{
				samplerCache.emplace(outKey, sampler);
			}
			return sampler;
		}
	}

	id<MTLDepthStencilState> getOrCreateDepthStencil(const DepthStencilKey &key)
	{
		const auto it = depthStencilCache.find(key);
		if (it != depthStencilCache.end())
		{
			return it->second;
		}

		@autoreleasepool
		{
			MTLDepthStencilDescriptor *desc = [[MTLDepthStencilDescriptor alloc] init];
			desc.depthCompareFunction = key.depthTestEnable ? toMTLCompareFunc(static_cast<RHI::GfxCompareFunc>(key.depthFunc)) : MTLCompareFunctionAlways;
			desc.depthWriteEnabled = (key.depthTestEnable && key.depthWriteEnable) ? YES : NO;
			if (key.stencilEnable)
			{
				MTLStencilDescriptor *stencil = [[MTLStencilDescriptor alloc] init];
				stencil.stencilCompareFunction = toMTLCompareFunc(static_cast<RHI::GfxCompareFunc>(key.stencilFunc));
				stencil.stencilFailureOperation = toMTLStencilOp(static_cast<RHI::GfxStencilOp>(key.stencilFail));
				stencil.depthFailureOperation = toMTLStencilOp(static_cast<RHI::GfxStencilOp>(key.stencilDepthFail));
				stencil.depthStencilPassOperation = toMTLStencilOp(static_cast<RHI::GfxStencilOp>(key.stencilPass));
				stencil.readMask = key.stencilReadMask;
				stencil.writeMask = key.stencilWriteMask;
				desc.frontFaceStencil = stencil;
				desc.backFaceStencil = stencil;
			}

			id<MTLDepthStencilState> state = [device newDepthStencilStateWithDescriptor:desc];
			if (state)
			{
				depthStencilCache.emplace(key, state);
			}
			return state;
		}
	}

	// FFP vertex fetch: declared attributes come from buffer 0, missing ones from the
	// constant default-attribute buffer at index 1.
	static MTLVertexDescriptor *makeFfpVertexDescriptor(const RHI::GfxVertexLayout &layout)
	{
		MTLVertexDescriptor *vdesc = [MTLVertexDescriptor vertexDescriptor];
		std::array<bool, 8> activeLocs = {};
				for (uint32_t i = 0u; i < layout.attributeCount; ++i)
				{
					const RHI::GfxVertexAttribute &attr = layout.attributes[i];
					const uint32_t loc = attribLocationForSemantic(attr.semantic);
					if (loc >= activeLocs.size())
					{
						continue;
					}
					activeLocs[loc] = true;
					vdesc.attributes[loc].format = toMTLVertexFormat(attr.format);
					vdesc.attributes[loc].offset = attr.offset;
					vdesc.attributes[loc].bufferIndex = 0;
				}

				for (uint32_t loc = 0u; loc < activeLocs.size(); ++loc)
				{
					if (activeLocs[loc])
					{
						continue;
					}
					vdesc.attributes[loc].bufferIndex = 1;
					if (loc == 1u)
					{
						vdesc.attributes[loc].format = MTLVertexFormatFloat3;
						vdesc.attributes[loc].offset = 0;
					}
					else if (loc == 2u)
					{
						vdesc.attributes[loc].format = MTLVertexFormatFloat4;
						vdesc.attributes[loc].offset = 16;
					}
					else
					{
						vdesc.attributes[loc].format = MTLVertexFormatFloat4;
						vdesc.attributes[loc].offset = 32;
					}
				}

				vdesc.layouts[0].stride = layout.stride > 0u ? layout.stride : 16u;
				vdesc.layouts[0].stepFunction = MTLVertexStepFunctionPerVertex;
				vdesc.layouts[0].stepRate = 1;

				vdesc.layouts[1].stride = kDefaultAttrBufferSize;
				vdesc.layouts[1].stepFunction = MTLVertexStepFunctionConstant;
				vdesc.layouts[1].stepRate = 0;
		return vdesc;
	}

	id<MTLRenderPipelineState> getOrCreatePipeline(const PipelineKey &key)
	{
		const auto it = pipelineCache.find(key);
		if (it != pipelineCache.end())
		{
			return it->second;
		}

		@autoreleasepool
		{
			MTLRenderPipelineDescriptor *desc = [[MTLRenderPipelineDescriptor alloc] init];
			if (key.vertexShader != RHI::kInvalidVertexShader)
			{
				const auto vsIt = vertexShaders.find(key.vertexShader);
				desc.vertexFunction = (vsIt != vertexShaders.end() && vsIt->second.function) ? vsIt->second.function : ffpVS;
			}
			else if (key.perPixel && pplVS)
			{
				desc.vertexFunction = pplVS;
			}
			else
			{
				desc.vertexFunction = key.isFfp ? ffpVS : canonicalVS;
			}

			if (key.pixelShader != RHI::kInvalidPixelShader)
			{
				const auto psIt = pixelShaders.find(key.pixelShader);
				desc.fragmentFunction = (psIt != pixelShaders.end() && psIt->second.function) ? psIt->second.function : combinerFS;
				if (key.perPixel && psIt != pixelShaders.end())
				{
					// The ground drawn with one of the game's pixel shaders: its relief version.
					id<MTLFunction> fn = famTerrainPixelShader(psIt->second);
					if (fn)
					{
						desc.fragmentFunction = fn;
					}
				}
			}
			else if (key.soft && softFS)
			{
				desc.fragmentFunction = softFS;
			}
			else
			{
				desc.fragmentFunction = (key.perPixel && pplFS) ? pplFS : combinerFS;
			}

			MTLVertexDescriptor *vdesc = [MTLVertexDescriptor vertexDescriptor];
			if (!key.isFfp)
			{
				const NSUInteger stride = sizeof(RHI::GfxCanonicalVertex);
				vdesc.attributes[0].format = MTLVertexFormatFloat4;
				vdesc.attributes[0].offset = offsetof(RHI::GfxCanonicalVertex, position);
				vdesc.attributes[0].bufferIndex = 0;

				vdesc.attributes[1].format = MTLVertexFormatFloat4;
				vdesc.attributes[1].offset = offsetof(RHI::GfxCanonicalVertex, color);
				vdesc.attributes[1].bufferIndex = 0;

				vdesc.attributes[2].format = MTLVertexFormatFloat2;
				vdesc.attributes[2].offset = offsetof(RHI::GfxCanonicalVertex, uv);
				vdesc.attributes[2].bufferIndex = 0;

				vdesc.attributes[3].format = MTLVertexFormatFloat2;
				vdesc.attributes[3].offset = offsetof(RHI::GfxCanonicalVertex, uv) + sizeof(float) * 2;
				vdesc.attributes[3].bufferIndex = 0;

				vdesc.attributes[4].format = MTLVertexFormatFloat2;
				vdesc.attributes[4].offset = offsetof(RHI::GfxCanonicalVertex, uv) + sizeof(float) * 4;
				vdesc.attributes[4].bufferIndex = 0;

				vdesc.attributes[5].format = MTLVertexFormatFloat2;
				vdesc.attributes[5].offset = offsetof(RHI::GfxCanonicalVertex, uv) + sizeof(float) * 6;
				vdesc.attributes[5].bufferIndex = 0;

				vdesc.attributes[6].format = MTLVertexFormatFloat;
				vdesc.attributes[6].offset = offsetof(RHI::GfxCanonicalVertex, fog);
				vdesc.attributes[6].bufferIndex = 0;

				vdesc.layouts[0].stride = stride;
				vdesc.layouts[0].stepFunction = MTLVertexStepFunctionPerVertex;
				vdesc.layouts[0].stepRate = 1;
			}
			else if (key.vertexShader != RHI::kInvalidVertexShader)
			{
				const auto vsIt = vertexShaders.find(key.vertexShader);
				if (vsIt != vertexShaders.end())
				{
					for (const MetalVsInputElement &el : vsIt->second.inputs)
					{
						MTLVertexFormat vfmt = MTLVertexFormatFloat4;
						switch (el.dataType)
						{
							case 0u: vfmt = MTLVertexFormatFloat; break;
							case 1u: vfmt = MTLVertexFormatFloat2; break;
							case 2u: vfmt = MTLVertexFormatFloat3; break;
							case 3u: vfmt = MTLVertexFormatFloat4; break;
							case 4u: vfmt = MTLVertexFormatUChar4Normalized; break;
							case 5u: vfmt = MTLVertexFormatUChar4; break;
							case 6u: vfmt = MTLVertexFormatShort2; break;
							case 7u: vfmt = MTLVertexFormatShort4; break;
							default: break;
						}
						vdesc.attributes[el.semanticIndex].format = vfmt;
						vdesc.attributes[el.semanticIndex].offset = el.offset;
						vdesc.attributes[el.semanticIndex].bufferIndex = 0;
					}
				}
				vdesc.layouts[0].stride = key.layout.stride > 0u ? key.layout.stride : 16u;
				vdesc.layouts[0].stepFunction = MTLVertexStepFunctionPerVertex;
				vdesc.layouts[0].stepRate = 1;
			}
			else
			{
				vdesc = makeFfpVertexDescriptor(key.layout);
			}
			desc.vertexDescriptor = vdesc;
			desc.rasterSampleCount = key.sampleCount > 0u ? key.sampleCount : 1u;

			MTLRenderPipelineColorAttachmentDescriptor *color0 = desc.colorAttachments[0];
			color0.pixelFormat = static_cast<MTLPixelFormat>(key.colorFormat);
			color0.blendingEnabled = key.alphaBlendEnable ? YES : NO;
			if (key.alphaBlendEnable)
			{
				const MTLBlendOperation mtlOp = toMTLBlendOp(static_cast<RHI::GfxBlendOp>(key.blendOp));
				color0.rgbBlendOperation = mtlOp;
				color0.alphaBlendOperation = mtlOp;
				color0.sourceRGBBlendFactor = toMTLBlendFactorRgb(static_cast<RHI::GfxBlendFactor>(key.srcBlend));
				color0.sourceAlphaBlendFactor = toMTLBlendFactorAlpha(static_cast<RHI::GfxBlendFactor>(key.srcBlend));
				color0.destinationRGBBlendFactor = toMTLBlendFactorRgb(static_cast<RHI::GfxBlendFactor>(key.dstBlend));
				color0.destinationAlphaBlendFactor = toMTLBlendFactorAlpha(static_cast<RHI::GfxBlendFactor>(key.dstBlend));
			}
			MTLColorWriteMask writeMask = MTLColorWriteMaskNone;
			if (key.colorWriteMask & RHI::GfxColorWrite_Red)   writeMask |= MTLColorWriteMaskRed;
			if (key.colorWriteMask & RHI::GfxColorWrite_Green) writeMask |= MTLColorWriteMaskGreen;
			if (key.colorWriteMask & RHI::GfxColorWrite_Blue)  writeMask |= MTLColorWriteMaskBlue;
			if (key.colorWriteMask & RHI::GfxColorWrite_Alpha) writeMask |= MTLColorWriteMaskAlpha;
			color0.writeMask = writeMask;

			// GeneralsX @feature Fire & Manoeuvre 23/12/2026 Surface reflections: how surfaces shine.
			// Lit models write theirs, whatever else is solid clears it, and smoke, glass and the
			// like drawn over it thin it out. Light added on top leaves it alone.
			if (key.surface)
			{
				MTLRenderPipelineColorAttachmentDescriptor *shine = desc.colorAttachments[1];
				shine.pixelFormat = kSurfaceFormat;
				shine.writeMask = MTLColorWriteMaskNone;
				if (key.pixelShader == RHI::kInvalidPixelShader && writeMask != MTLColorWriteMaskNone)
				{
					const bool lit = key.perPixel && pplFS;
					if (!key.alphaBlendEnable)
					{
						shine.writeMask = MTLColorWriteMaskAll;
						if (!lit)
						{
							shine.blendingEnabled = YES;
							shine.sourceRGBBlendFactor = shine.sourceAlphaBlendFactor = MTLBlendFactorZero;
							shine.destinationRGBBlendFactor = shine.destinationAlphaBlendFactor = MTLBlendFactorZero;
						}
					}
					else if (!lit && static_cast<RHI::GfxBlendFactor>(key.dstBlend) == RHI::GfxBlendFactor::InvSrcAlpha)
					{
						shine.writeMask = MTLColorWriteMaskAlpha;
						shine.blendingEnabled = YES;
						shine.sourceRGBBlendFactor = shine.sourceAlphaBlendFactor = MTLBlendFactorZero;
						shine.destinationRGBBlendFactor = shine.destinationAlphaBlendFactor = MTLBlendFactorOneMinusSourceAlpha;
					}
				}
			}

			desc.depthAttachmentPixelFormat = static_cast<MTLPixelFormat>(key.depthFormat);
			desc.stencilAttachmentPixelFormat = static_cast<MTLPixelFormat>(key.depthFormat);

			NSError *error = nil;
			id<MTLRenderPipelineState> pso = [device newRenderPipelineStateWithDescriptor:desc error:&error];
			if (!pso)
			{
				setError(error
					? std::string("Failed to create Metal render pipeline: ") + [[error localizedDescription] UTF8String]
					: "Failed to create Metal render pipeline");
				fprintf(stderr, "ERROR: MetalBackend - %s\n", lastError.c_str());
				return nil;
			}
			pipelineCache.emplace(key, pso);
			return pso;
		}
	}

	PipelineKey makePipelineKey(
		bool isFfp,
		const RHI::GfxPipelineState &pipeline,
		RHI::VertexShaderHandle vsHandle,
		RHI::PixelShaderHandle psHandle,
		const RHI::GfxVertexLayout *vertexLayout) const
	{
		PipelineKey key;
		key.isFfp = isFfp;
		key.colorFormat = static_cast<uint32_t>(activeColorFormat);
		key.depthFormat = static_cast<uint32_t>(activeDepthFormat);
		key.sampleCount = activeSampleCount;
		key.surface = surfaceTargetOpen;
		key.alphaBlendEnable = pipeline.alphaBlendEnable;
		if (pipeline.alphaBlendEnable)
		{
			key.srcBlend = static_cast<uint8_t>(pipeline.srcBlend);
			key.dstBlend = static_cast<uint8_t>(pipeline.dstBlend);
			key.blendOp = static_cast<uint8_t>(pipeline.blendOp);
		}
		key.colorWriteMask = static_cast<uint8_t>(pipeline.colorWriteMask & 0x0fu);
		key.vertexShader = vsHandle;
		key.pixelShader = psHandle;
		if (isFfp && vertexLayout)
		{
			key.layout.stride = vertexLayout->stride;
			if (vsHandle == RHI::kInvalidVertexShader)
			{
				key.layout = *vertexLayout;
			}
			// (the ground also when drawn with one of the game's pixel shaders: see famTerrainPixelShader)
			if (pplActive && vsHandle == RHI::kInvalidVertexShader && !vertexLayout->preTransformed &&
				((psHandle == RHI::kInvalidPixelShader && (fvfFlagsFromLayout(*vertexLayout) & kMetalFvfFlag_HasNormal) != 0u) ||
				 drawIsTerrain))
			{
				key.perPixel = true;   // the ground has no normals, but relief needs the per-pixel path
			}
			key.soft = !key.perPixel && isSoftParticleDraw(isFfp, pipeline, vsHandle, psHandle, vertexLayout);
		}
		return key;
	}

	void bindPipelineForDraw(
		bool isFfp,
		const RHI::GfxPipelineState &pipeline,
		RHI::VertexShaderHandle vsHandle,
		RHI::PixelShaderHandle psHandle,
		const RHI::GfxVertexLayout *vertexLayout)
	{
		const PipelineKey key = makePipelineKey(isFfp, pipeline, vsHandle, psHandle, vertexLayout);
		if (hasLastPipelineKey && boundPipeline && key == lastPipelineKey)
		{
			return;
		}
		id<MTLRenderPipelineState> pso = getOrCreatePipeline(key);
		if (pso)
		{
			if (pso != boundPipeline)
			{
				[currentEncoder setRenderPipelineState:pso];
				boundPipeline = pso;
			}
			lastPipelineKey = key;
			hasLastPipelineKey = true;
		}
		else
		{
			// (the one still set is for something else: whoever asked does not draw)
			boundPipeline = nil;
			hasLastPipelineKey = false;
		}
	}

	bool ensureUniformCapacity(FrameRingResources &ring, size_t bytes, __strong id<MTLBuffer> &outBuffer, size_t &outOffset)
	{
		const size_t aligned = ((bytes + kUniformAlignment - 1u) / kUniformAlignment) * kUniformAlignment;
		if (ring.uniformOffset + aligned > [ring.uniformBuffer length])
		{
			ring.overflowUniformBuffers.push_back(ring.uniformBuffer);
			const size_t nextCap = (std::max)(kUniformRingBytes, aligned);
			id<MTLBuffer> nextBuf = [device newBufferWithLength:nextCap options:MTLResourceStorageModeShared];
			if (!nextBuf)
			{
				setError("Metal uniform overflow allocation failed");
				return false;
			}
			ring.uniformBuffer = nextBuf;
			ring.uniformOffset = 0u;
		}
		outBuffer = ring.uniformBuffer;
		outOffset = ring.uniformOffset;
		ring.uniformOffset += aligned;
		return true;
	}

	bool ensureCanonicalCapacity(FrameRingResources &ring, size_t bytes, size_t align, size_t &outOffset)
	{
		const size_t start = ((ring.canonicalOffset + align - 1u) / align) * align;
		if (start + bytes > ring.canonicalCapacity)
		{
			if (ring.canonicalBuffer)
			{
				ring.overflowCanonicalBuffers.push_back(ring.canonicalBuffer);
			}
			const size_t newCap = (std::max)(ring.canonicalCapacity * 2u, bytes);
			id<MTLBuffer> bigger = [device newBufferWithLength:newCap options:MTLResourceStorageModeShared];
			if (!bigger)
			{
				return false;
			}
			ring.canonicalBuffer = bigger;
			ring.canonicalCapacity = newCap;
			outOffset = 0u;
			ring.canonicalOffset = bytes;
			return true;
		}
		outOffset = start;
		ring.canonicalOffset = start + bytes;
		return true;
	}

	void applyViewportScaled(const RHI::GfxViewport &viewport)
	{
		currentViewport = viewport;
		viewportValid = true;
		if (!currentEncoder)
		{
			return;
		}

		const uint32_t logicalW = targetWidth ? targetWidth : 1u;
		const uint32_t logicalH = targetHeight ? targetHeight : 1u;
		const uint32_t pixW = targetPixW ? targetPixW : logicalW;
		const uint32_t pixH = targetPixH ? targetPixH : logicalH;

		const double scaleX = static_cast<double>(pixW) / static_cast<double>(logicalW);
		const double scaleY = static_cast<double>(pixH) / static_cast<double>(logicalH);

		double ox = static_cast<double>(viewport.x) * scaleX;
		double oy = static_cast<double>(viewport.y) * scaleY;
		double w = (std::max)(1.0, static_cast<double>(viewport.width) * scaleX);
		double h = (std::max)(1.0, static_cast<double>(viewport.height) * scaleY);

		ox = std::clamp(ox, 0.0, static_cast<double>(pixW));
		oy = std::clamp(oy, 0.0, static_cast<double>(pixH));
		if (ox + w > static_cast<double>(pixW)) w = (std::max)(1.0, static_cast<double>(pixW) - ox);
		if (oy + h > static_cast<double>(pixH)) h = (std::max)(1.0, static_cast<double>(pixH) - oy);

		MTLViewport mtlVP;
		mtlVP.originX = ox;
		mtlVP.originY = oy;
		mtlVP.width = w;
		mtlVP.height = h;
		vpPix[0] = static_cast<float>(ox);
		vpPix[1] = static_cast<float>(oy);
		vpPix[2] = static_cast<float>(w);
		vpPix[3] = static_cast<float>(h);
		mtlVP.znear = static_cast<double>(viewport.minZ);
		mtlVP.zfar = static_cast<double>(viewport.maxZ);
		[currentEncoder setViewport:mtlVP];
	}

	void applyCommonDrawState(
		const RHI::GfxPipelineState &pipeline,
		const RHI::GfxDrawBindings &bindings,
		bool forceGammaDisable = false)
	{
		DepthStencilKey dsKey;
		dsKey.depthTestEnable = pipeline.depthTestEnable;
		dsKey.depthWriteEnable = pipeline.depthTestEnable && pipeline.depthWriteEnable;
		dsKey.depthFunc = static_cast<uint8_t>(pipeline.depthTestEnable ? pipeline.depthFunc : RHI::GfxCompareFunc::Always);
		dsKey.stencilEnable = pipeline.stencilEnable;
		if (pipeline.stencilEnable)
		{
			dsKey.stencilFunc = static_cast<uint8_t>(pipeline.stencilFunc);
			dsKey.stencilFail = static_cast<uint8_t>(pipeline.stencilFail);
			dsKey.stencilDepthFail = static_cast<uint8_t>(pipeline.stencilDepthFail);
			dsKey.stencilPass = static_cast<uint8_t>(pipeline.stencilPass);
			dsKey.stencilReadMask = static_cast<uint8_t>(pipeline.stencilReadMask & 0xffu);
			dsKey.stencilWriteMask = static_cast<uint8_t>(pipeline.stencilWriteMask & 0xffu);
		}

		if (!hasLastDepthStencilKey || !(dsKey == lastDepthStencilKey))
		{
			id<MTLDepthStencilState> dss = getOrCreateDepthStencil(dsKey);
			if (dss)
			{
				if (dss != boundDepthStencil)
				{
					[currentEncoder setDepthStencilState:dss];
					boundDepthStencil = dss;
				}
				lastDepthStencilKey = dsKey;
				hasLastDepthStencilKey = true;
			}
		}

		MTLCullMode cull = MTLCullModeNone;
		if (pipeline.cullMode == RHI::GfxCullMode::Front)
		{
			cull = MTLCullModeFront;
		}
		else if (pipeline.cullMode == RHI::GfxCullMode::Back)
		{
			cull = MTLCullModeBack;
		}
		if (!cullInitialized || cull != boundCullMode)
		{
			if (!cullInitialized)
			{
				[currentEncoder setFrontFacingWinding:MTLWindingClockwise];
			}
			[currentEncoder setCullMode:cull];
			boundCullMode = cull;
			cullInitialized = true;
		}

		const MTLTriangleFillMode mtlFill = (pipeline.fillMode == RHI::GfxFillMode::Wireframe)
			? MTLTriangleFillModeLines
			: MTLTriangleFillModeFill;
		if (!fillModeInitialized || mtlFill != boundFillMode)
		{
			[currentEncoder setTriangleFillMode:mtlFill];
			boundFillMode = mtlFill;
			fillModeInitialized = true;
		}

		if (!zBiasInitialized || pipeline.zBias != boundZBias)
		{
			[currentEncoder setDepthBias:static_cast<float>(pipeline.zBias) * -2.0f slopeScale:0.0f clamp:0.0f];
			boundZBias = pipeline.zBias;
			zBiasInitialized = true;
		}

		if (pipeline.stencilEnable)
		{
			const uint32_t ref = pipeline.stencilRef & 0xffu;
			if (!stencilRefInitialized || ref != boundStencilRef)
			{
				[currentEncoder setStencilReferenceValue:ref];
				boundStencilRef = ref;
				stencilRefInitialized = true;
			}
		}

		for (uint32_t stage = 0u; stage < 4u; ++stage)
		{
			id<MTLTexture> tex = whiteTexture;
			if (bindings.textures[stage] != RHI::kInvalidTexture)
			{
				const auto it = textures.find(bindings.textures[stage]);
				if (it != textures.end() && it->second.texture)
				{
					tex = it->second.texture;
				}
			}
			if (tex != boundTextures[stage])
			{
				[currentEncoder setFragmentTexture:tex atIndex:stage];
				boundTextures[stage] = tex;
			}

			const RHI::GfxSamplerState &sState = bindings.samplers[stage];
			const uint64_t sKey = static_cast<uint64_t>(sState.addressU) |
				(static_cast<uint64_t>(sState.addressV) << 3) |
				(static_cast<uint64_t>(sState.magFilter) << 6) |
				(static_cast<uint64_t>(sState.minFilter) << 8) |
				(static_cast<uint64_t>(sState.mipFilter) << 10) |
				(static_cast<uint64_t>(sState.mipDisable) << 12) |
				(static_cast<uint64_t>(sState.anisotropic) << 13) |
				(static_cast<uint64_t>(sState.maxMipLevel & 255u) << 14) |
				(static_cast<uint64_t>(sState.maxAnisotropy & 31u) << 22);

			if (!hasLastSamplerKey[stage] || sKey != lastSamplerKeys[stage])
			{
				uint64_t resolvedKey = 0u;
				id<MTLSamplerState> samp = getOrCreateSampler(sState, resolvedKey);
				if (samp)
				{
					if (samp != boundSamplers[stage])
					{
						[currentEncoder setFragmentSamplerState:samp atIndex:stage];
						boundSamplers[stage] = samp;
					}
					lastSamplerKeys[stage] = sKey;
					hasLastSamplerKey[stage] = true;
				}
			}
		}

		const bool useGamma = gammaEnabled && !forceGammaDisable;
		id<MTLTexture> lutTex = useGamma ? gammaTexture : whiteTexture;
		if (lutTex != boundTextures[4])
		{
			[currentEncoder setFragmentTexture:lutTex atIndex:4];
			boundTextures[4] = lutTex;
		}
		// Fire & Manoeuvre: the first texture's material maps, when it has them (nil otherwise).
		{
			id<MTLTexture> mapTex = nil;
			if (bindings.famMaterialMap != RHI::kInvalidTexture)
			{
				const auto it = textures.find(bindings.famMaterialMap);
				if (it != textures.end())
				{
					mapTex = it->second.texture;
				}
			}
			if (mapTex != boundTextures[5])
			{
				[currentEncoder setFragmentTexture:mapTex atIndex:5];
				boundTextures[5] = mapTex;
			}
		}

		MetalCombinerUniformBlock combinerBlock = packMetalCombinerUniformBlock(bindings, useGamma);
		// GeneralsX @bugfix Jarrod Strachan 23/12/2026 Upscaled, the scene is drawn smaller than it is shown and
		// textures were picked for that smaller size, so all of it was softer than it should be. Pick them
		// for the size on screen.
		if (sceneScaleWanted < 0.999f && jitterActive && activeTarget.colorTexture == shadowSceneColor)
		{
			for (float &bias : combinerBlock.mipLodBias)
			{
				bias += (std::max)(std::log2(sceneScaleWanted), -1.0f);
			}
		}
		if (hdrLayerActive && activeTarget.colorTexture == RHI::kInvalidTexture &&
			bindings.pixelShader == RHI::kInvalidPixelShader && bindings.textures[0] != RHI::kInvalidTexture)
		{
			const auto it = textures.find(bindings.textures[0]);
			combinerBlock.gammaFlags[1] = (it != textures.end() && it->second.holdsHdr) ? 1u : 0u;
		}
		if (!hasLastCombinerBlock ||
			std::memcmp(&combinerBlock, &lastCombinerBlock, sizeof(combinerBlock)) != 0)
		{
			FrameRingResources &ring = frameRings[frameIndex];
			id<MTLBuffer> targetBuf = nil;
			size_t offset = 0u;
			if (ensureUniformCapacity(ring, sizeof(MetalCombinerUniformBlock), targetBuf, offset))
			{
				std::memcpy(static_cast<uint8_t *>([targetBuf contents]) + offset,
					&combinerBlock, sizeof(MetalCombinerUniformBlock));
				[currentEncoder setFragmentBuffer:targetBuf offset:offset atIndex:0];
				lastCombinerBlock = combinerBlock;
				hasLastCombinerBlock = true;
			}
		}

		if (bindings.pixelShader != RHI::kInvalidPixelShader)
		{
			MetalPsConstantsBlock psConsts;
			for (size_t i = 0u; i < 8u; ++i)
			{
				for (size_t c = 0u; c < 4u; ++c)
				{
					psConsts.constants[i][c] = bindings.pixelShaderConstants[i][c];
				}
			}
			FrameRingResources &ring = frameRings[frameIndex];
			id<MTLBuffer> targetBuf = nil;
			size_t offset = 0u;
			if (ensureUniformCapacity(ring, sizeof(MetalPsConstantsBlock), targetBuf, offset))
			{
				std::memcpy(static_cast<uint8_t *>([targetBuf contents]) + offset,
					&psConsts, sizeof(MetalPsConstantsBlock));
				[currentEncoder setFragmentBuffer:targetBuf offset:offset atIndex:1];
			}
		}
	}
};

bool probeMetalDevice(char *reasonBuffer, size_t reasonSize)
{
	@autoreleasepool
	{
		id<MTLDevice> dev = selectBestMetalDevice();
		if (!dev)
		{
			if (reasonBuffer && reasonSize > 0u)
			{
				std::snprintf(reasonBuffer, reasonSize, "No Metal-capable GPU device found");
			}
			return false;
		}
		if (reasonBuffer && reasonSize > 0u)
		{
			reasonBuffer[0] = '\0';
		}
		return true;
	}
}

MetalBackend::MetalBackend(std::string *externalErrorSink) :
	m_impl(std::make_unique<Impl>())
{
	m_impl->externalErrorSink = externalErrorSink;
	g_activeMetalBackend.store(this, std::memory_order_release);
}

MetalBackend::~MetalBackend()
{
	destroyDevice();
	MetalBackend *expected = this;
	g_activeMetalBackend.compare_exchange_strong(expected, nullptr, std::memory_order_acq_rel);
}

const std::string &MetalBackend::lastError() const
{
	return m_impl->lastError;
}

bool MetalBackend::canSubmitFrameActive()
{
	MetalBackend *active = g_activeMetalBackend.load(std::memory_order_acquire);
	return active ? active->canSubmitFrame() : true;
}

bool MetalBackend::canSubmitFrame() const
{
#ifdef SAGE_USE_SDL3
#ifdef __OBJC__
	const bool hasView = m_impl->embeddedMetalView != nil;
#else
	const bool hasView = false;
#endif
	if (!m_impl->deviceReady || (!m_impl->window && !hasView))
	{
		return false;
	}
	if (m_impl->window)
	{
		const SDL_WindowFlags flags = SDL_GetWindowFlags(m_impl->window);
		if ((flags & SDL_WINDOW_MINIMIZED) != 0)
		{
			return false;
		}
	}
#ifdef __OBJC__
	else if (m_impl->embeddedMetalView.window && m_impl->embeddedMetalView.window.isMiniaturized)
	{
		return false;
	}
#endif
	int pixW = 0;
	int pixH = 0;
#ifdef __OBJC__
	if (m_impl->embeddedMetalView)
	{
		const NSRect backingBounds = [m_impl->embeddedMetalView convertRectToBacking:m_impl->embeddedMetalView.bounds];
		pixW = static_cast<int>(backingBounds.size.width + 0.5);
		pixH = static_cast<int>(backingBounds.size.height + 0.5);
		if (pixW <= 0 || pixH <= 0)
		{
			pixW = static_cast<int>(m_impl->swapchain.width);
			pixH = static_cast<int>(m_impl->swapchain.height);
		}
	}
#endif
	if (m_impl->window)
	{
		SDL_GetWindowSizeInPixels(m_impl->window, &pixW, &pixH);
	}
	if (pixW <= 0 || pixH <= 0)
	{
		return false;
	}
#endif
	return true;
}

bool MetalBackend::initializeAdapter()
{
	@autoreleasepool
	{
		m_impl->device = selectBestMetalDevice();
		if (!m_impl->device)
		{
			m_impl->setError("Failed to acquire a Metal device");
			fprintf(stderr, "ERROR: MetalBackend - %s\n", m_impl->lastError.c_str());
			return false;
		}

		RHI::GfxAdapterInfo &info = m_impl->cachedAdapterInfo;
		info = {};
#ifdef __OBJC__
		info.driverName = "Metal";
#else
		info.driverName = "Vulkan";
#endif
		info.description = m_impl->device.name ? [m_impl->device.name UTF8String] : "Apple Metal GPU";
		info.whqlLevel = 1u;
		info.maxTextureSize = 8192u;
		if (@available(macOS 10.15, *))
		{
			if ([m_impl->device supportsFamily:MTLGPUFamilyApple3] ||
				[m_impl->device supportsFamily:MTLGPUFamilyMac2])
			{
				info.maxTextureSize = 16384u;
			}
		}
		info.maxAnisotropy = 16u;
		const uint64_t workingSet = static_cast<uint64_t>(m_impl->device.recommendedMaxWorkingSetSize);
		info.graphicsMemory = workingSet;
		info.availableTextureMem = workingSet > 0ull
			? static_cast<uint32_t>((std::min)(workingSet, uint64_t{ 2147483647ull }))
			: (256u * 1024u * 1024u);

		info.supportsBCCompression = true;
		if (@available(macOS 11.0, *))
		{
			if ([m_impl->device respondsToSelector:@selector(supportsBCTextureCompression)])
			{
				info.supportsBCCompression = m_impl->device.supportsBCTextureCompression ? true : false;
			}
		}
		info.supportsMSAA4x = [m_impl->device supportsTextureSampleCount:4] ? true : false;
		info.supportsGpuFixedFunction = true;
		info.supportsZBias = true;
		info.supportsBlendOp = true;
		info.supportsBorderAddress = true;
		info.supportsGammaRamp = true;
		info.supportsDot3 = true;
		info.supportsSpecular = true;
		info.supportsBgraTextures = true;
		info.supportsBumpEnvMap = true;
		info.defaultDisplayMode = { 1024u, 768u, 60u };

#ifdef SAGE_USE_SDL3
		const SDL_DisplayID primaryDisplay = SDL_GetPrimaryDisplay();
		if (primaryDisplay != 0)
		{
			if (const SDL_DisplayMode *desktopMode = SDL_GetDesktopDisplayMode(primaryDisplay))
			{
				const float density = desktopMode->pixel_density > 0.0f ? desktopMode->pixel_density : 1.0f;
				const uint32_t dw = static_cast<uint32_t>(desktopMode->w * density + 0.5f);
				const uint32_t dh = static_cast<uint32_t>(desktopMode->h * density + 0.5f);
				if (dw > 0u && dh > 0u)
				{
					info.defaultDisplayMode = {
						dw,
						dh,
						desktopMode->refresh_rate > 0.0f ? static_cast<uint32_t>(desktopMode->refresh_rate + 0.5f) : 60u
					};
				}
			}

			int modeCount = 0;
			SDL_DisplayMode **modes = SDL_GetFullscreenDisplayModes(primaryDisplay, &modeCount);
			if (modes)
			{
				auto addMode = [&info](uint32_t w, uint32_t h, uint32_t hz) {
					if (w < 800u || h < 600u)
					{
						return;
					}
					const bool duplicate = std::any_of(
						info.displayModes.begin(),
						info.displayModes.end(),
						[w, h, hz](const RHI::GfxDisplayMode &existing) {
							return existing.width == w && existing.height == h && existing.refreshRate == hz;
						});
					if (!duplicate)
					{
						info.displayModes.push_back({ w, h, hz });
					}
				};
				for (int i = 0; i < modeCount; ++i)
				{
					const SDL_DisplayMode *mode = modes[i];
					if (!mode)
					{
						continue;
					}
					const float density = mode->pixel_density > 0.0f ? mode->pixel_density : 1.0f;
					const uint32_t physW = static_cast<uint32_t>(mode->w * density + 0.5f);
					const uint32_t physH = static_cast<uint32_t>(mode->h * density + 0.5f);
					const uint32_t hz = mode->refresh_rate > 0.0f ? static_cast<uint32_t>(mode->refresh_rate + 0.5f) : 60u;
					addMode(physW, physH, hz);
					if (mode->w > 0 && mode->h > 0)
					{
						const uint32_t logW = static_cast<uint32_t>(mode->w);
						const uint32_t logH = static_cast<uint32_t>(mode->h);
						if (logW != physW || logH != physH)
						{
							addMode(logW, logH, hz);
						}
					}
				}
				SDL_free(modes);
			}
		}
#endif

		if (info.displayModes.empty())
		{
			info.displayModes = {
				{ 800u, 600u, 60u },
				{ 1024u, 768u, 60u },
				{ 1280u, 720u, 60u },
				{ 1280u, 800u, 60u },
				{ 1600u, 900u, 60u },
				{ 1920u, 1080u, 60u },
			};
		}

		return true;
	}
}

RHI::GfxAdapterInfo MetalBackend::queryAdapterInfo() const
{
	return m_impl->cachedAdapterInfo;
}

bool MetalBackend::openAhead()
{
	@autoreleasepool
	{
		if (!m_impl->device && !initializeAdapter())
		{
			return false;
		}
		m_impl->shadersAhead = m_impl->readShaders();
		if (!m_impl->shadersAhead)
		{
			return false;
		}
		const float some[4] = {};
		id<MTLBuffer> buffer = [m_impl->device newBufferWithBytes:some length:sizeof(some) options:MTLResourceStorageModeShared];
		if (!buffer || ![m_impl->device newCommandQueue])
		{
			m_impl->setError("The graphics card could not be opened");
			return false;
		}
		return true;
	}
}

bool MetalBackend::createDevice(const RHI::GfxSwapchainDesc &desc)
{
	@autoreleasepool
	{
		destroyDevice();
		m_impl->lastError.clear();
		m_impl->swapchain = desc;
		if (!m_impl->swapchain.width) m_impl->swapchain.width = 1024u;
		if (!m_impl->swapchain.height) m_impl->swapchain.height = 768u;

		if (!m_impl->device && !initializeAdapter())
		{
			return false;
		}

#ifdef SAGE_USE_SDL3
		// GeneralsX @bugfix fbraz 14/12/2026 Support rendering directly into an embedded NSView* (e.g. Qt Viewport3D) without wrapping it in an SDL_Window.
		SDL_Window *sdlWin = static_cast<SDL_Window *>(GeneralsX::Graphics::getSDLWindow());
		if (!sdlWin && desc.nativeWindow)
		{
			bool isSdlWindow = false;
			if (SDL_WasInit(SDL_INIT_VIDEO))
			{
				int winCount = 0;
				SDL_Window **wins = SDL_GetWindows(&winCount);
				if (wins)
				{
					for (int i = 0; i < winCount; ++i)
					{
						if (wins[i] == desc.nativeWindow)
						{
							isSdlWindow = true;
							break;
						}
					}
					SDL_free(wins);
				}
			}
			if (isSdlWindow)
			{
				sdlWin = static_cast<SDL_Window *>(desc.nativeWindow);
			}
#ifdef __OBJC__
			else
			{
				id nativeObj = (__bridge id)desc.nativeWindow;
				if ([nativeObj isKindOfClass:[NSView class]])
				{
					NSView *cocoaView = static_cast<NSView *>(nativeObj);
					CAMetalLayer *layer = [CAMetalLayer layer];
					NSView *subview = [[NSView alloc] initWithFrame:cocoaView.bounds];
					subview.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
					subview.wantsLayer = YES;
					subview.layer = layer;
					[cocoaView addSubview:subview];
					m_impl->embeddedMetalView = subview;
					m_impl->metalLayer = layer;
					m_impl->window = nullptr;
				}
			}
#endif
		}

		if (sdlWin)
		{
			m_impl->window = sdlWin;
#ifdef __OBJC__
			m_impl->metalView = SDL_Metal_CreateView(m_impl->window);
			if (!m_impl->metalView)
			{
				m_impl->setError(std::string("SDL_Metal_CreateView failed: ") + SDL_GetError());
				fprintf(stderr, "ERROR: MetalBackend - %s\n", m_impl->lastError.c_str());
				return false;
			}

			m_impl->metalLayer = (__bridge CAMetalLayer *)SDL_Metal_GetLayer(m_impl->metalView);
			if (!m_impl->metalLayer)
			{
				m_impl->setError("SDL_Metal_GetLayer returned null CAMetalLayer");
				fprintf(stderr, "ERROR: MetalBackend - %s\n", m_impl->lastError.c_str());
				destroyDevice();
				return false;
			}
#else
			m_impl->metalLayer = [CAMetalLayer layerForWindow:m_impl->window];
#endif
		}

		if (!m_impl->metalLayer)
		{
			m_impl->setError("No active SDL_Window or embedded NSView available for Metal layer creation");
			fprintf(stderr, "ERROR: MetalBackend - %s\n", m_impl->lastError.c_str());
			return false;
		}

		m_impl->metalLayer.device = m_impl->device;
		m_impl->metalLayer.pixelFormat = MTLPixelFormatBGRA8Unorm;
		m_impl->metalLayer.framebufferOnly = NO;
		m_impl->metalLayer.displaySyncEnabled = (desc.presentInterval != 0u) ? YES : NO;
		m_impl->drawablePixW = m_impl->swapchain.width;
		m_impl->drawablePixH = m_impl->swapchain.height;
		m_impl->drawableSizeInitialized = false;
		m_impl->currentFrameId = 1u;
		m_impl->completedFrameId = std::make_shared<std::atomic<uint64_t>>(0u);
		m_impl->refreshDrawableSize();

		m_impl->commandQueue = [m_impl->device newCommandQueue];
		if (!m_impl->commandQueue)
		{
			m_impl->setError("Failed to create MTLCommandQueue");
			fprintf(stderr, "ERROR: MetalBackend - %s\n", m_impl->lastError.c_str());
			destroyDevice();
			return false;
		}

		m_impl->shaderLibrary = m_impl->readShaders();
		if (!m_impl->shaderLibrary)
		{
			destroyDevice();
			return false;
		}

		m_impl->canonicalVS = [m_impl->shaderLibrary newFunctionWithName:@"canonical_vs"];
		m_impl->ffpVS = [m_impl->shaderLibrary newFunctionWithName:@"ffp_vs"];
		m_impl->combinerFS = [m_impl->shaderLibrary newFunctionWithName:@"combiner_fs"];
		if (!m_impl->canonicalVS || !m_impl->ffpVS || !m_impl->combinerFS)
		{
			m_impl->setError("Missing expected Metal shader entry points");
			fprintf(stderr, "ERROR: MetalBackend - %s\n", m_impl->lastError.c_str());
			destroyDevice();
			return false;
		}

		MTLTextureDescriptor *whiteDesc = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm
			width:1
			height:1
			mipmapped:NO];
		whiteDesc.storageMode = MTLStorageModePrivate;
		whiteDesc.usage = MTLTextureUsageShaderRead;
		m_impl->whiteTexture = [m_impl->device newTextureWithDescriptor:whiteDesc];
		const uint8_t white[4] = { 255, 255, 255, 255 };
		m_impl->uploadBytesToPrivateTexture(m_impl->whiteTexture, 0u, 1u, 1u, white, 4u, 1u);

		MTLTextureDescriptor *gammaDesc = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm
			width:256
			height:1
			mipmapped:NO];
		gammaDesc.storageMode = MTLStorageModePrivate;
		gammaDesc.usage = MTLTextureUsageShaderRead;
		m_impl->gammaTexture = [m_impl->device newTextureWithDescriptor:gammaDesc];
		std::array<uint8_t, 256u * 4u> identityLut = {};
		for (uint32_t i = 0u; i < 256u; ++i)
		{
			identityLut[i * 4u + 0u] = static_cast<uint8_t>(i);
			identityLut[i * 4u + 1u] = static_cast<uint8_t>(i);
			identityLut[i * 4u + 2u] = static_cast<uint8_t>(i);
			identityLut[i * 4u + 3u] = 255u;
		}
		m_impl->uploadBytesToPrivateTexture(m_impl->gammaTexture, 0u, 256u, 1u, identityLut.data(), 256u * 4u, 1u);
		m_impl->gammaEnabled = false;

		const float defaultAttrs[16] = {
			0.0f, 0.0f, 1.0f, 0.0f, // offset 0: normal
			1.0f, 1.0f, 1.0f, 1.0f, // offset 16: diffuse
			0.0f, 0.0f, 0.0f, 1.0f, // offset 32: specular / uvs
			0.0f, 0.0f, 0.0f, 0.0f  // offset 48: padding to 64 bytes
		};
		m_impl->defaultAttrBuffer = [m_impl->device newBufferWithBytes:defaultAttrs
			length:kDefaultAttrBufferSize
			options:MTLResourceStorageModeShared];

		m_impl->inFlightSemaphore = dispatch_semaphore_create(kFramesInFlight);
		for (uint32_t i = 0u; i < kFramesInFlight; ++i)
		{
			m_impl->frameRings[i].uniformBuffer = [m_impl->device newBufferWithLength:kUniformRingBytes
				options:MTLResourceStorageModeShared];
			m_impl->frameRings[i].uniformOffset = 0u;
			m_impl->frameRings[i].canonicalBuffer = [m_impl->device newBufferWithLength:kCanonicalRingBytes
				options:MTLResourceStorageModeShared];
			m_impl->frameRings[i].canonicalCapacity = kCanonicalRingBytes;
			m_impl->frameRings[i].canonicalOffset = 0u;
			if (!m_impl->frameRings[i].uniformBuffer || !m_impl->frameRings[i].canonicalBuffer)
			{
				m_impl->setError("Failed to allocate Metal per-frame ring buffers");
				fprintf(stderr, "ERROR: MetalBackend - %s\n", m_impl->lastError.c_str());
				destroyDevice();
				return false;
			}
		}

		m_impl->ensureMainDepthTexture(m_impl->drawablePixW, m_impl->drawablePixH);
		m_impl->targetWidth = m_impl->swapchain.width;
		m_impl->targetHeight = m_impl->swapchain.height;
		m_impl->currentViewport = { 0u, 0u, m_impl->targetWidth, m_impl->targetHeight, 0.0f, 1.0f };
		m_impl->viewportValid = false;
		m_impl->frameIndex = 0u;
		m_impl->frameStarted = false;
		m_impl->pendingReopenTarget = false;
		m_impl->deviceReady = true;
		famRegisterMetalUpscaler(m_impl->device);

		fprintf(stderr, "INFO: Native Metal backend initialized (Device: %s, Drawable: %ux%u, MSAA4x: %s, BC: %s)\n",
			m_impl->cachedAdapterInfo.description.c_str(),
			m_impl->drawablePixW,
			m_impl->drawablePixH,
			m_impl->cachedAdapterInfo.supportsMSAA4x ? "yes" : "no",
			m_impl->cachedAdapterInfo.supportsBCCompression ? "yes" : "no");
		return true;
#else
		m_impl->setError("MetalBackend requires SAGE_USE_SDL3=ON");
		return false;
#endif
	}
}

void MetalBackend::destroyDevice()
{
	@autoreleasepool
	{
		m_impl->endActiveEncoder();

		if (m_impl->currentCommandBuffer)
		{
			[m_impl->currentCommandBuffer commit];
			[m_impl->currentCommandBuffer waitUntilCompleted];
			m_impl->currentCommandBuffer = nil;
			if (m_impl->inFlightSemaphore)
			{
				dispatch_semaphore_signal(m_impl->inFlightSemaphore);
			}
		}
		else if (m_impl->lastSubmittedCommandBuffer)
		{
			[m_impl->lastSubmittedCommandBuffer waitUntilCompleted];
		}
		m_impl->lastSubmittedCommandBuffer = nil;
		m_impl->currentDrawable = nil;
		m_impl->frameStarted = false;
		m_impl->pendingReopenTarget = false;

		if (m_impl->inFlightSemaphore)
		{
			for (uint32_t i = 0u; i < kFramesInFlight; ++i)
			{
				dispatch_semaphore_wait(m_impl->inFlightSemaphore, DISPATCH_TIME_FOREVER);
			}
			for (uint32_t i = 0u; i < kFramesInFlight; ++i)
			{
				dispatch_semaphore_signal(m_impl->inFlightSemaphore);
			}
		}

		m_impl->textures.clear();
		m_impl->buffers.clear();
		m_impl->pixelShaders.clear();
		m_impl->vertexShaders.clear();
		m_impl->samplerCache.clear();
		m_impl->pipelineCache.clear();
		m_impl->depthStencilCache.clear();
		m_impl->offscreenDepthCache.clear();
		m_impl->releasePostFXTargets();

		for (auto &ring : m_impl->frameRings)
		{
			ring = {};
		}
		m_impl->defaultAttrBuffer = nil;
		m_impl->msaaColorTexture = nil;
		m_impl->msaaDepthTexture = nil;
		m_impl->msaaW = 0u;
		m_impl->msaaH = 0u;
		m_impl->msaaSamples = 0u;
		m_impl->mainDepthTexture = nil;
		m_impl->mainDepthW = 0u;
		m_impl->mainDepthH = 0u;
		m_impl->whiteTexture = nil;
		m_impl->gammaTexture = nil;
		m_impl->combinerFS = nil;
		m_impl->ffpVS = nil;
		m_impl->canonicalVS = nil;
		m_impl->shaderLibrary = nil;
		m_impl->postFXPipelines.clear();
		m_impl->shadowPipelines.clear();
		m_impl->postFXLibrary = nil;
		m_impl->postFXLinear = nil;
		m_impl->postFXPoint = nil;
		m_impl->postFXNoDepth = nil;
		m_impl->shadowDepthState = nil;
		m_impl->shadowAlphaSampler = nil;
		m_impl->pplVS = nil;
		m_impl->pplFS = nil;
		m_impl->pplLibrary = nil;
		m_impl->softLibrary = nil;
		m_impl->softFS = nil;
		m_impl->softDepth = nil;
		m_impl->heatPipelines.clear();
		m_impl->coverPipelines.clear();
		m_impl->heatDraws.clear();
		m_impl->pplActive = false;
		m_impl->rtPipeline = nil;
		m_impl->rtUpsamplePipeline = nil;
		m_impl->rtLowShadow.fill(nil);
		m_impl->rtLowAO.fill(nil);
		m_impl->rtLibrary = nil;
		m_impl->rtChecked = false;
		m_impl->rtAvailable = false;
		m_impl->rtFrames.fill({});
		m_impl->rtMeshCache.clear();
		m_impl->rtPassPipelines.clear();
		m_impl->postFXRT.fill(nil);
		m_impl->commandQueue = nil;
		m_impl->inFlightSemaphore = nil;
		m_impl->metalLayer = nil;

#ifdef SAGE_USE_SDL3
#ifdef __OBJC__
		if (m_impl->embeddedMetalView)
		{
			[m_impl->embeddedMetalView removeFromSuperview];
			m_impl->embeddedMetalView = nil;
		}
		if (m_impl->metalView)
		{
			SDL_Metal_DestroyView(m_impl->metalView);
			m_impl->metalView = nullptr;
		}
#endif
#endif
		m_impl->window = nullptr;
		m_impl->drawableSizeInitialized = false;
		m_impl->deviceReady = false;
	}
}

bool MetalBackend::resetDevice(const RHI::GfxSwapchainDesc &desc)
{
	m_impl->noDrawable = false;
	@autoreleasepool
	{
		if (!m_impl->deviceReady)
		{
			return false;
		}

		m_impl->endActiveEncoder();
		if (m_impl->currentCommandBuffer)
		{
			[m_impl->currentCommandBuffer commit];
			[m_impl->currentCommandBuffer waitUntilCompleted];
			m_impl->currentCommandBuffer = nil;
			m_impl->frameStarted = false;
			if (m_impl->inFlightSemaphore)
			{
				dispatch_semaphore_signal(m_impl->inFlightSemaphore);
			}
		}
		else if (m_impl->lastSubmittedCommandBuffer)
		{
			[m_impl->lastSubmittedCommandBuffer waitUntilCompleted];
		}
		m_impl->lastSubmittedCommandBuffer = nil;
		m_impl->currentDrawable = nil;
		m_impl->pendingReopenTarget = false;
		m_impl->offscreenDepthCache.clear();
		m_impl->releasePostFXTargets();
		m_impl->msaaColorTexture = nil;
		m_impl->msaaDepthTexture = nil;
		m_impl->msaaW = 0u;
		m_impl->msaaH = 0u;
		m_impl->msaaSamples = 0u;

		m_impl->swapchain = desc;
		if (!m_impl->swapchain.width) m_impl->swapchain.width = 1024u;
		if (!m_impl->swapchain.height) m_impl->swapchain.height = 768u;
		if (m_impl->metalLayer)
		{
			m_impl->metalLayer.displaySyncEnabled = (desc.presentInterval != 0u) ? YES : NO;
		}
		m_impl->targetWidth = m_impl->swapchain.width;
		m_impl->targetHeight = m_impl->swapchain.height;
		m_impl->refreshDrawableSize();
		m_impl->ensureMainDepthTexture(m_impl->drawablePixW, m_impl->drawablePixH);
		m_impl->currentViewport = { 0u, 0u, m_impl->targetWidth, m_impl->targetHeight, 0.0f, 1.0f };
		m_impl->viewportValid = false;
		return true;
	}
}

RHI::PixelShaderHandle MetalBackend::createPixelShader(const uint32_t *bytecode, uint32_t dwordCount)
{
	@autoreleasepool
	{
		if (!m_impl->deviceReady || !bytecode || !dwordCount)
		{
			return RHI::kInvalidPixelShader;
		}
		std::string msl;
		std::string err;
		if (!translateD3D8PixelShaderToMsl(bytecode, dwordCount, msl, &err))
		{
			fprintf(stderr, "WARNING: MetalBackend::createPixelShader translation failed: %s\n", err.c_str());
			return RHI::kInvalidPixelShader;
		}
		NSString *src = [NSString stringWithUTF8String:msl.c_str()];
		NSError *nsErr = nil;
		id<MTLLibrary> lib = [m_impl->device newLibraryWithSource:src options:nil error:&nsErr];
		if (!lib)
		{
			fprintf(stderr, "WARNING: MetalBackend::createPixelShader compile failed: %s\n",
				nsErr ? [[nsErr localizedDescription] UTF8String] : "unknown");
			return RHI::kInvalidPixelShader;
		}
		id<MTLFunction> fn = [lib newFunctionWithName:@"custom_ps"];
		if (!fn)
		{
			return RHI::kInvalidPixelShader;
		}
		const RHI::PixelShaderHandle handle = m_impl->nextPixelShaderHandle++;
		MTLCustomPixelShader ps;
		ps.library = lib;
		ps.function = fn;
		ps.msl = msl;
		m_impl->pixelShaders.emplace(handle, std::move(ps));
		return handle;
	}
}

void MetalBackend::destroyPixelShader(RHI::PixelShaderHandle handle)
{
	@autoreleasepool
	{
		const auto it = m_impl->pixelShaders.find(handle);
		if (it == m_impl->pixelShaders.end())
		{
			return;
		}
		for (auto pIt = m_impl->pipelineCache.begin(); pIt != m_impl->pipelineCache.end();)
		{
			if (pIt->first.pixelShader == handle)
			{
				pIt = m_impl->pipelineCache.erase(pIt);
			}
			else
			{
				++pIt;
			}
		}
		m_impl->pixelShaders.erase(it);
	}
}

RHI::VertexShaderHandle MetalBackend::createVertexShader(
	const uint32_t *declaration,
	uint32_t declDwordCount,
	const uint32_t *function,
	uint32_t funcDwordCount)
{
	@autoreleasepool
	{
		if (!m_impl->deviceReady || !declaration || !function || !declDwordCount || !funcDwordCount)
		{
			return RHI::kInvalidVertexShader;
		}
		std::string msl;
		std::vector<MetalVsInputElement> inputs;
		std::string err;
		if (!translateD3D8VertexShaderToMsl(declaration, declDwordCount, function, funcDwordCount, msl, inputs, &err))
		{
			fprintf(stderr, "WARNING: MetalBackend::createVertexShader translation failed: %s\n", err.c_str());
			return RHI::kInvalidVertexShader;
		}
		NSString *src = [NSString stringWithUTF8String:msl.c_str()];
		NSError *nsErr = nil;
		id<MTLLibrary> lib = [m_impl->device newLibraryWithSource:src options:nil error:&nsErr];
		if (!lib)
		{
			fprintf(stderr, "WARNING: MetalBackend::createVertexShader compile failed: %s\n",
				nsErr ? [[nsErr localizedDescription] UTF8String] : "unknown");
			return RHI::kInvalidVertexShader;
		}
		id<MTLFunction> fn = [lib newFunctionWithName:@"custom_vs"];
		if (!fn)
		{
			return RHI::kInvalidVertexShader;
		}
		const RHI::VertexShaderHandle handle = m_impl->nextVertexShaderHandle++;
		m_impl->vertexShaders.emplace(handle, MTLCustomVertexShader{ lib, fn, std::move(inputs) });
		return handle;
	}
}

void MetalBackend::destroyVertexShader(RHI::VertexShaderHandle handle)
{
	@autoreleasepool
	{
		const auto it = m_impl->vertexShaders.find(handle);
		if (it == m_impl->vertexShaders.end())
		{
			return;
		}
		for (auto pIt = m_impl->pipelineCache.begin(); pIt != m_impl->pipelineCache.end();)
		{
			if (pIt->first.vertexShader == handle)
			{
				pIt = m_impl->pipelineCache.erase(pIt);
			}
			else
			{
				++pIt;
			}
		}
		m_impl->vertexShaders.erase(it);
	}
}

RHI::TextureHandle MetalBackend::createTexture(const RHI::GfxTextureDesc &desc)
{
	@autoreleasepool
	{
		if (!m_impl->deviceReady || !desc.width || !desc.height)
		{
			return RHI::kInvalidTexture;
		}

		const bool isDepth = (desc.usage & RHI::GfxTextureUsage_DepthStencil) != 0 ||
			desc.format == RHI::GfxPixelFormat::Depth24Stencil8;
		const bool compressed = isCompressedFormat(desc.format);
		if (compressed && !m_impl->cachedAdapterInfo.supportsBCCompression)
		{
			return RHI::kInvalidTexture;
		}
		const MTLPixelFormat mtlFmt = isDepth
			? MTLPixelFormatDepth32Float_Stencil8
			: toMTLPixelFormat(desc.format);
		if (mtlFmt == MTLPixelFormatInvalid)
		{
			return RHI::kInvalidTexture;
		}

		const uint32_t mipLevels = (std::max)(1u, desc.mipLevels);
		MTLTextureDescriptor *texDesc = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:mtlFmt
			width:desc.width
			height:desc.height
			mipmapped:(mipLevels > 1u ? YES : NO)];
		texDesc.mipmapLevelCount = mipLevels;
		texDesc.storageMode = MTLStorageModePrivate;

		MTLTextureUsage usage = 0u;
		if (desc.usage & RHI::GfxTextureUsage_Sampled)
		{
			usage |= MTLTextureUsageShaderRead;
		}
		if (isDepth || ((desc.usage & RHI::GfxTextureUsage_RenderTarget) && !compressed))
		{
			usage |= MTLTextureUsageRenderTarget;
		}
		if (isDepth)
		{
			usage |= MTLTextureUsageShaderRead; // Fire & Manoeuvre: SSAO samples scene depth
		}
		if (!usage)
		{
			usage = MTLTextureUsageShaderRead;
		}
		texDesc.usage = usage;

		id<MTLTexture> tex = [m_impl->device newTextureWithDescriptor:texDesc];
		if (!tex)
		{
			return RHI::kInvalidTexture;
		}

		const RHI::TextureHandle handle = m_impl->nextTextureHandle++;
		MTLTextureResource res;
		res.texture = tex;
		res.desc = desc;
		res.desc.mipLevels = mipLevels;
		res.mtlFormat = mtlFmt;
		m_impl->textures.emplace(handle, res);
		return handle;
	}
}

void MetalBackend::destroyTexture(RHI::TextureHandle handle)
{
	@autoreleasepool
	{
		const auto it = m_impl->textures.find(handle);
		if (it == m_impl->textures.end())
		{
			return;
		}
		if (m_impl->hasActiveTarget &&
			(m_impl->activeTarget.colorTexture == handle || m_impl->activeTarget.depthTexture == handle))
		{
			m_impl->endActiveEncoder();
		}
		m_impl->sceneDepthForColor.erase(handle);
		for (auto depthIt = m_impl->sceneDepthForColor.begin(); depthIt != m_impl->sceneDepthForColor.end();)
		{
			depthIt = (depthIt->second == it->second.texture) ? m_impl->sceneDepthForColor.erase(depthIt) : std::next(depthIt);
		}
		if (m_impl->pendingReopenTarget &&
			(m_impl->savedTarget.colorTexture == handle || m_impl->savedTarget.depthTexture == handle))
		{
			m_impl->pendingReopenTarget = false;
		}
		for (size_t i = 0u; i < m_impl->boundTextures.size(); ++i)
		{
			if (m_impl->boundTextures[i] == it->second.texture)
			{
				m_impl->boundTextures[i] = nil;
			}
		}
		m_impl->textures.erase(it);
	}
}

bool MetalBackend::uploadTextureMip(
	RHI::TextureHandle handle,
	uint32_t mipLevel,
	uint32_t width,
	uint32_t height,
	const uint8_t *data,
	uint32_t rowPitch,
	uint32_t rowCount)
{
	@autoreleasepool
	{
		const auto it = m_impl->textures.find(handle);
		if (it == m_impl->textures.end() || !it->second.texture || !data || !width || !height || !rowCount)
		{
			return false;
		}
		if (mipLevel >= it->second.desc.mipLevels)
		{
			return false;
		}

		return m_impl->uploadBytesToPrivateTexture(it->second.texture, mipLevel, width, height, data, rowPitch, rowCount);
	}
}

bool MetalBackend::copyTexture(
	RHI::TextureHandle src,
	uint32_t srcMip,
	const RHI::GfxRect *srcRect,
	RHI::TextureHandle dst,
	uint32_t dstMip,
	uint32_t dstX,
	uint32_t dstY)
{
	@autoreleasepool
	{
		if (!m_impl->deviceReady || dst == RHI::kInvalidTexture)
		{
			return false;
		}
		const auto dstIt = m_impl->textures.find(dst);
		if (dstIt == m_impl->textures.end() || !dstIt->second.texture || dstMip >= dstIt->second.desc.mipLevels)
		{
			return false;
		}

		id<MTLTexture> srcTex = nil;
		uint32_t srcW = 0u;
		uint32_t srcH = 0u;
		if (src == RHI::kInvalidTexture)
		{
			m_impl->endActiveEncoder();
			m_impl->pendingReopenTarget = false;
			if (!m_impl->currentDrawable || !m_impl->currentDrawable.texture)
			{
				return false;
			}
			srcTex = m_impl->currentDrawable.texture;
			srcMip = 0u;
			srcW = static_cast<uint32_t>(srcTex.width);
			srcH = static_cast<uint32_t>(srcTex.height);
		}
		else
		{
			const auto srcIt = m_impl->textures.find(src);
			if (srcIt == m_impl->textures.end() || !srcIt->second.texture || srcMip >= srcIt->second.desc.mipLevels)
			{
				return false;
			}
			srcTex = srcIt->second.texture;
			srcW = (std::max)(1u, srcIt->second.desc.width >> srcMip);
			srcH = (std::max)(1u, srcIt->second.desc.height >> srcMip);
		}

		id<MTLTexture> dstTex = dstIt->second.texture;
		const uint32_t dstW = (std::max)(1u, dstIt->second.desc.width >> dstMip);
		const uint32_t dstH = (std::max)(1u, dstIt->second.desc.height >> dstMip);

		const uint32_t left = srcRect ? (std::min)(srcRect->left, srcW) : 0u;
		const uint32_t top = srcRect ? (std::min)(srcRect->top, srcH) : 0u;
		const uint32_t right = srcRect ? (std::min)(srcRect->right, srcW) : srcW;
		const uint32_t bottom = srcRect ? (std::min)(srcRect->bottom, srcH) : srcH;
		if (right <= left || bottom <= top)
		{
			return false;
		}

		const uint32_t copyW = (std::min)(right - left, dstW > dstX ? dstW - dstX : 0u);
		const uint32_t copyH = (std::min)(bottom - top, dstH > dstY ? dstH - dstY : 0u);
		if (!copyW || !copyH)
		{
			return false;
		}

		m_impl->pauseEncoderForBlitIfNeeded("picture copy");

		id<MTLCommandBuffer> cmdBuf = m_impl->currentCommandBuffer;
		bool temporaryCmdBuf = false;
		if (!cmdBuf)
		{
			cmdBuf = [m_impl->commandQueue commandBuffer];
			temporaryCmdBuf = true;
		}
		if (!cmdBuf)
		{
			return false;
		}

		if (srcTex.pixelFormat == dstTex.pixelFormat && srcTex.sampleCount == 1u && dstTex.sampleCount == 1u)
		{
			id<MTLBlitCommandEncoder> blit = [cmdBuf blitCommandEncoder];
			if (!blit)
			{
				return false;
			}
			[blit copyFromTexture:srcTex
				sourceSlice:0
				sourceLevel:srcMip
				sourceOrigin:MTLOriginMake(left, top, 0)
				sourceSize:MTLSizeMake(copyW, copyH, 1)
				toTexture:dstTex
				destinationSlice:0
				destinationLevel:dstMip
				destinationOrigin:MTLOriginMake(dstX, dstY, 0)];
			[blit endEncoding];
		}
		else
		{
			// Pixel format mismatch (e.g. BGRA8Unorm drawable -> RGBA8Unorm RT): GPU render-quad blit
			MTLRenderPassDescriptor *rpd = [MTLRenderPassDescriptor renderPassDescriptor];
			rpd.colorAttachments[0].texture = dstTex;
			rpd.colorAttachments[0].level = dstMip;
			rpd.colorAttachments[0].loadAction = MTLLoadActionLoad;
			rpd.colorAttachments[0].storeAction = MTLStoreActionStore;

			id<MTLRenderCommandEncoder> enc = [cmdBuf renderCommandEncoderWithDescriptor:rpd];
			if (!enc)
			{
				return false;
			}
			PipelineKey key;
			key.isFfp = false;
			key.colorFormat = static_cast<uint32_t>(dstTex.pixelFormat);
			key.depthFormat = static_cast<uint32_t>(MTLPixelFormatInvalid);
			key.sampleCount = 1u;
			key.colorWriteMask = RHI::GfxColorWrite_All;
			id<MTLRenderPipelineState> pso = m_impl->getOrCreatePipeline(key);
			if (!pso)
			{
				[enc endEncoding];
				return false;
			}
			[enc setRenderPipelineState:pso];
			[enc setCullMode:MTLCullModeNone];
			[enc setViewport:MTLViewport{
				static_cast<double>(dstX),
				static_cast<double>(dstY),
				static_cast<double>(copyW),
				static_cast<double>(copyH),
				0.0,
				1.0
			}];

			const float u0 = static_cast<float>(left) / static_cast<float>(srcW);
			const float v0 = static_cast<float>(top) / static_cast<float>(srcH);
			const float u1 = static_cast<float>(left + copyW) / static_cast<float>(srcW);
			const float v1 = static_cast<float>(top + copyH) / static_cast<float>(srcH);
			std::array<RHI::GfxCanonicalVertex, 4> quad = {};
			const float xs[4] = { -1.0f, 1.0f, -1.0f, 1.0f };
			const float ys[4] = {  1.0f, 1.0f, -1.0f, -1.0f };
			const float us[4] = { u0, u1, u0, u1 };
			const float vs[4] = { v0, v0, v1, v1 };
			for (int i = 0; i < 4; ++i)
			{
				quad[i].position[0] = xs[i];
				quad[i].position[1] = ys[i];
				quad[i].position[2] = 0.0f;
				quad[i].position[3] = 1.0f;
				quad[i].color[0] = 1.0f;
				quad[i].color[1] = 1.0f;
				quad[i].color[2] = 1.0f;
				quad[i].color[3] = 1.0f;
				quad[i].uv[0][0] = us[i];
				quad[i].uv[0][1] = vs[i];
				quad[i].fog = 1.0f;
			}
			RHI::GfxDrawBindings quadBind;
			quadBind.uniforms.colorOp0 = 2u;   // SELECTARG1
			quadBind.uniforms.colorArg10 = 2u; // TEXTURE
			quadBind.uniforms.alphaOp0 = 2u;
			quadBind.uniforms.alphaArg10 = 2u;
			quadBind.uniforms.colorOp1 = 1u;
			quadBind.uniforms.alphaOp1 = 1u;
			const MetalCombinerUniformBlock cb = packMetalCombinerUniformBlock(quadBind, false);

			RHI::GfxSamplerState pointSamp;
			uint64_t sKey = 0u;
			id<MTLSamplerState> mtlSamp = m_impl->getOrCreateSampler(pointSamp, sKey);
			[enc setVertexBytes:quad.data() length:sizeof(quad) atIndex:0];
			[enc setFragmentTexture:srcTex atIndex:0];
			[enc setFragmentTexture:m_impl->whiteTexture atIndex:4];
			[enc setFragmentSamplerState:mtlSamp atIndex:0];
			[enc setFragmentBytes:&cb length:sizeof(cb) atIndex:0];
			[enc drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4];
			[enc endEncoding];
		}

		if (temporaryCmdBuf)
		{
			[cmdBuf commit];
		}
		return true;
	}
}

bool MetalBackend::readbackTexture(
	RHI::TextureHandle src,
	uint32_t srcMip,
	const RHI::GfxRect *srcRect,
	uint8_t *outBuffer,
	uint32_t outRowPitch)
{
	@autoreleasepool
	{
		if (!m_impl->deviceReady || !outBuffer || !outRowPitch)
		{
			return false;
		}

		m_impl->endActiveEncoder();
		m_impl->pendingReopenTarget = false;

		id<MTLTexture> srcTex = nil;
		uint32_t texW = 0u;
		uint32_t texH = 0u;
		if (src == RHI::kInvalidTexture)
		{
			if (!m_impl->currentDrawable || !m_impl->currentDrawable.texture)
			{
				return false;
			}
			srcTex = m_impl->currentDrawable.texture;
			srcMip = 0u;
			texW = static_cast<uint32_t>(srcTex.width);
			texH = static_cast<uint32_t>(srcTex.height);
		}
		else
		{
			const auto srcIt = m_impl->textures.find(src);
			if (srcIt == m_impl->textures.end() || !srcIt->second.texture || srcMip >= srcIt->second.desc.mipLevels)
			{
				return false;
			}
			srcTex = srcIt->second.texture;
			texW = (std::max)(1u, srcIt->second.desc.width >> srcMip);
			texH = (std::max)(1u, srcIt->second.desc.height >> srcMip);
		}

		if (srcTex.sampleCount > 1u)
		{
			return false;
		}

		const uint32_t left = srcRect ? (std::min)(srcRect->left, texW) : 0u;
		const uint32_t top = srcRect ? (std::min)(srcRect->top, texH) : 0u;
		const uint32_t right = srcRect ? (std::min)(srcRect->right, texW) : texW;
		const uint32_t bottom = srcRect ? (std::min)(srcRect->bottom, texH) : texH;
		if (right <= left || bottom <= top)
		{
			return false;
		}

		const uint32_t copyW = right - left;
		const uint32_t copyH = bottom - top;
		const uint32_t rowBytes = copyW * 4u;
		if (outRowPitch < rowBytes)
		{
			return false;
		}
		// The HDR screen buffer holds 16-bit floats: converted (and clipped to SDR) below.
		const bool isHalf = (srcTex.pixelFormat == MTLPixelFormatRGBA16Float);
		const uint32_t srcRowBytes = copyW * (isHalf ? 8u : 4u);

		const uint32_t alignedRowPitch = ((srcRowBytes + 255u) / 256u) * 256u;
		const size_t bufSize = static_cast<size_t>(alignedRowPitch) * copyH;
		id<MTLBuffer> readbackBuf = [m_impl->device newBufferWithLength:bufSize options:MTLResourceStorageModeShared];
		if (!readbackBuf)
		{
			return false;
		}

		if (m_impl->currentCommandBuffer)
		{
			id<MTLBlitCommandEncoder> blit = [m_impl->currentCommandBuffer blitCommandEncoder];
			if (!blit)
			{
				return false;
			}
			[blit copyFromTexture:srcTex
				sourceSlice:0
				sourceLevel:srcMip
				sourceOrigin:MTLOriginMake(left, top, 0)
				sourceSize:MTLSizeMake(copyW, copyH, 1)
				toBuffer:readbackBuf
				destinationOffset:0
				destinationBytesPerRow:alignedRowPitch
				destinationBytesPerImage:bufSize];
			[blit endEncoding];

			std::shared_ptr<std::atomic<uint64_t>> completedPtr = m_impl->completedFrameId;
			const uint64_t submittedFrame = m_impl->currentFrameId;
			__block dispatch_semaphore_t sem = m_impl->inFlightSemaphore;
			[m_impl->currentCommandBuffer addCompletedHandler:^(id<MTLCommandBuffer>) {
				if (completedPtr)
				{
					uint64_t prev = completedPtr->load(std::memory_order_acquire);
					while (prev < submittedFrame &&
						!completedPtr->compare_exchange_weak(prev, submittedFrame,
							std::memory_order_release, std::memory_order_acquire))
					{
					}
				}
				if (sem)
				{
					dispatch_semaphore_signal(sem);
				}
			}];
			[m_impl->currentCommandBuffer commit];
			[m_impl->currentCommandBuffer waitUntilCompleted];
			m_impl->lastSubmittedCommandBuffer = nil;
			m_impl->currentCommandBuffer = nil;
			m_impl->currentDrawable = nil;
			m_impl->frameStarted = false;
			m_impl->frameIndex = (m_impl->frameIndex + 1u) % kFramesInFlight;
			++m_impl->currentFrameId;
		}
		else
		{
			if (m_impl->lastSubmittedCommandBuffer)
			{
				[m_impl->lastSubmittedCommandBuffer waitUntilCompleted];
			}
			id<MTLCommandBuffer> cmdBuf = [m_impl->commandQueue commandBuffer];
			if (!cmdBuf)
			{
				return false;
			}
			id<MTLBlitCommandEncoder> blit = [cmdBuf blitCommandEncoder];
			if (!blit)
			{
				return false;
			}
			[blit copyFromTexture:srcTex
				sourceSlice:0
				sourceLevel:srcMip
				sourceOrigin:MTLOriginMake(left, top, 0)
				sourceSize:MTLSizeMake(copyW, copyH, 1)
				toBuffer:readbackBuf
				destinationOffset:0
				destinationBytesPerRow:alignedRowPitch
				destinationBytesPerImage:bufSize];
			[blit endEncoding];
			[cmdBuf commit];
			[cmdBuf waitUntilCompleted];
		}

		const bool isBgra = (srcTex.pixelFormat == MTLPixelFormatBGRA8Unorm);
		const uint8_t *mapped = static_cast<const uint8_t *>([readbackBuf contents]);
		for (uint32_t y = 0u; y < copyH; ++y)
		{
			const uint8_t *srcRow = mapped + static_cast<size_t>(y) * alignedRowPitch;
			uint8_t *dstRow = outBuffer + static_cast<size_t>(y) * outRowPitch;
			if (isHalf)
			{
				const __fp16 *h = reinterpret_cast<const __fp16 *>(srcRow);
				for (uint32_t x = 0u; x < copyW * 4u; ++x)
				{
					const float v = std::clamp(static_cast<float>(h[x]), 0.0f, 1.0f);
					dstRow[x] = static_cast<uint8_t>(v * 255.0f + 0.5f);
				}
			}
			else if (!isBgra)
			{
				std::memcpy(dstRow, srcRow, rowBytes);
			}
			else
			{
				for (uint32_t x = 0u; x < copyW; ++x)
				{
					dstRow[x * 4u + 0u] = srcRow[x * 4u + 2u];
					dstRow[x * 4u + 1u] = srcRow[x * 4u + 1u];
					dstRow[x * 4u + 2u] = srcRow[x * 4u + 0u];
					dstRow[x * 4u + 3u] = srcRow[x * 4u + 3u];
				}
			}
		}
		return true;
	}
}

void MetalBackend::setGammaRamp(const uint16_t red[256], const uint16_t green[256], const uint16_t blue[256])
{
	@autoreleasepool
	{
		if (!m_impl->deviceReady || !m_impl->gammaTexture || !red || !green || !blue)
		{
			return;
		}
		std::array<uint8_t, 256u * 4u> lut = {};
		bool isIdentity = true;
		for (uint32_t i = 0u; i < 256u; ++i)
		{
			const uint8_t r = static_cast<uint8_t>(red[i] >> 8);
			const uint8_t g = static_cast<uint8_t>(green[i] >> 8);
			const uint8_t b = static_cast<uint8_t>(blue[i] >> 8);
			lut[i * 4u + 0u] = r;
			lut[i * 4u + 1u] = g;
			lut[i * 4u + 2u] = b;
			lut[i * 4u + 3u] = 255u;
			if (r != i || g != i || b != i)
			{
				isIdentity = false;
			}
		}
		m_impl->gammaEnabled = !isIdentity;
		m_impl->uploadBytesToPrivateTexture(m_impl->gammaTexture, 0u, 256u, 1u, lut.data(), 256u * 4u, 1u);
		m_impl->hasLastCombinerBlock = false;
	}
}

RHI::BufferHandle MetalBackend::createBuffer(const RHI::GfxBufferDesc &desc)
{
	@autoreleasepool
	{
		if (!m_impl->deviceReady || !desc.sizeBytes)
		{
			return RHI::kInvalidBuffer;
		}
		const bool isDynamic = (desc.usage == RHI::GfxBufferUsage::Dynamic);
		const MTLResourceOptions opts = isDynamic ? MTLResourceStorageModeShared : MTLResourceStorageModePrivate;
		id<MTLBuffer> buf = [m_impl->device newBufferWithLength:desc.sizeBytes options:opts];
		if (!buf)
		{
			return RHI::kInvalidBuffer;
		}
		const RHI::BufferHandle handle = m_impl->nextBufferHandle++;
		MTLBufferResource res;
		res.buffer = buf;
		res.desc = desc;
		res.isPrivate = !isDynamic;
		res.pool.push_back(PooledBuffer{ buf, 0u });
		res.activePoolIndex = 0u;
		m_impl->buffers.emplace(handle, std::move(res));
		return handle;
	}
}

void MetalBackend::destroyBuffer(RHI::BufferHandle handle)
{
	@autoreleasepool
	{
		const auto it = m_impl->buffers.find(handle);
		if (it == m_impl->buffers.end())
		{
			return;
		}
		for (const PooledBuffer &entry : it->second.pool)
		{
			if (m_impl->boundVertexBuffer == entry.buffer)
			{
				m_impl->boundVertexBuffer = nil;
				break;
			}
		}
		m_impl->buffers.erase(it);
	}
}

bool MetalBackend::updateBuffer(
	RHI::BufferHandle handle,
	uint32_t offsetBytes,
	const void *data,
	uint32_t sizeBytes,
	RHI::GfxBufferUpdateMode mode)
{
	const auto it = m_impl->buffers.find(handle);
	if (it == m_impl->buffers.end() || !it->second.buffer || !data || !sizeBytes)
	{
		return false;
	}
	MTLBufferResource &res = it->second;
	if (static_cast<size_t>(offsetBytes) + sizeBytes > res.desc.sizeBytes)
	{
		return false;
	}
	++res.version;

	if (res.isPrivate)
	{
		@autoreleasepool
		{
			id<MTLBuffer> staging = [m_impl->device newBufferWithBytes:data length:sizeBytes options:MTLResourceStorageModeShared];
			if (!staging)
			{
				return false;
			}
			m_impl->pauseEncoderForBlitIfNeeded("buffer upload");
			id<MTLCommandBuffer> cmdBuf = m_impl->currentCommandBuffer;
			bool temporaryCmdBuf = false;
			if (!cmdBuf)
			{
				cmdBuf = [m_impl->commandQueue commandBuffer];
				temporaryCmdBuf = true;
			}
			if (!cmdBuf)
			{
				return false;
			}
			id<MTLBlitCommandEncoder> blit = [cmdBuf blitCommandEncoder];
			if (!blit)
			{
				return false;
			}
			[blit copyFromBuffer:staging sourceOffset:0 toBuffer:res.buffer destinationOffset:offsetBytes size:sizeBytes];
			[blit endEncoding];
			if (temporaryCmdBuf)
			{
				[cmdBuf addCompletedHandler:^(id<MTLCommandBuffer>) {
					(void)staging;
				}];
				[cmdBuf commit];
			}
			else
			{
				m_impl->frameRings[m_impl->frameIndex].transientBuffers.push_back(staging);
			}
		}
		return true;
	}

	const uint64_t done = m_impl->completedFrameId->load(std::memory_order_acquire);
	const bool currentlyInFlight = (res.activePoolIndex < res.pool.size()) &&
		(res.pool[res.activePoolIndex].lastUsedFrame > done);

	if (mode == RHI::GfxBufferUpdateMode::Discard ||
		(mode == RHI::GfxBufferUpdateMode::Default && currentlyInFlight && offsetBytes == 0u && sizeBytes == res.desc.sizeBytes))
	{
		size_t chosenIdx = res.pool.size();
		for (size_t i = 0u; i < res.pool.size(); ++i)
		{
			if (res.pool[i].lastUsedFrame <= done)
			{
				chosenIdx = i;
				break;
			}
		}

		// Trim stale pooled buffers beyond kMaxDynamicPoolEntries when idle
		if (res.pool.size() > kMaxDynamicPoolEntries)
		{
			for (size_t i = res.pool.size(); i > 0u;)
			{
				--i;
				if (i != res.activePoolIndex && i != chosenIdx && res.pool[i].lastUsedFrame + 8u < m_impl->currentFrameId && res.pool[i].lastUsedFrame <= done)
				{
					if (chosenIdx != res.pool.size() && chosenIdx > i)
					{
						--chosenIdx;
					}
					if (res.activePoolIndex > i)
					{
						--res.activePoolIndex;
					}
					res.pool.erase(res.pool.begin() + static_cast<ptrdiff_t>(i));
				}
			}
		}

		id<MTLBuffer> chosen = nil;
		if (chosenIdx < res.pool.size())
		{
			chosen = res.pool[chosenIdx].buffer;
		}
		else
		{
			@autoreleasepool
			{
				chosen = [m_impl->device newBufferWithLength:res.desc.sizeBytes options:MTLResourceStorageModeShared];
			}
			if (!chosen)
			{
				return false;
			}
			res.pool.push_back(PooledBuffer{ chosen, 0u });
			chosenIdx = res.pool.size() - 1u;
		}

		std::memcpy(static_cast<uint8_t *>([chosen contents]) + offsetBytes, data, sizeBytes);
		res.pool[chosenIdx].lastUsedFrame = m_impl->currentFrameId;
		if (chosen != res.buffer && m_impl->boundVertexBuffer == res.buffer)
		{
			m_impl->boundVertexBuffer = nil;
		}
		res.buffer = chosen;
		res.activePoolIndex = chosenIdx;
		return true;
	}

	if (mode == RHI::GfxBufferUpdateMode::Default && currentlyInFlight)
	{
		// Partial overwrite on an in-flight buffer: stage via blit so GPU draws earlier in the frame remain intact
		@autoreleasepool
		{
			id<MTLBuffer> staging = [m_impl->device newBufferWithBytes:data length:sizeBytes options:MTLResourceStorageModeShared];
			if (staging)
			{
				m_impl->pauseEncoderForBlitIfNeeded("buffer part upload");
				id<MTLCommandBuffer> cmdBuf = m_impl->currentCommandBuffer ? m_impl->currentCommandBuffer : [m_impl->commandQueue commandBuffer];
				if (cmdBuf)
				{
					id<MTLBlitCommandEncoder> blit = [cmdBuf blitCommandEncoder];
					if (blit)
					{
						[blit copyFromBuffer:staging sourceOffset:0 toBuffer:res.buffer destinationOffset:offsetBytes size:sizeBytes];
						[blit endEncoding];
						if (cmdBuf == m_impl->currentCommandBuffer)
						{
							m_impl->frameRings[m_impl->frameIndex].transientBuffers.push_back(staging);
						}
						else
						{
							[cmdBuf addCompletedHandler:^(id<MTLCommandBuffer>) { (void)staging; }];
							[cmdBuf commit];
						}
						return true;
					}
				}
			}
		}
	}

	std::memcpy(static_cast<uint8_t *>([res.buffer contents]) + offsetBytes, data, sizeBytes);
	if (res.activePoolIndex < res.pool.size())
	{
		res.pool[res.activePoolIndex].lastUsedFrame = m_impl->currentFrameId;
	}
	return true;
}

void *MetalBackend::mapBuffer(
	RHI::BufferHandle handle,
	uint32_t offsetBytes,
	uint32_t sizeBytes,
	RHI::GfxBufferUpdateMode mode)
{
	const auto it = m_impl->buffers.find(handle);
	if (it == m_impl->buffers.end() || !it->second.buffer || !sizeBytes || it->second.isPrivate || it->second.mapped)
	{
		return nullptr;
	}
	MTLBufferResource &res = it->second;
	if (static_cast<size_t>(offsetBytes) + sizeBytes > res.desc.sizeBytes)
	{
		return nullptr;
	}

	if (mode == RHI::GfxBufferUpdateMode::Discard)
	{
		const uint64_t done = m_impl->completedFrameId->load(std::memory_order_acquire);
		size_t chosenIdx = res.pool.size();
		for (size_t i = 0u; i < res.pool.size(); ++i)
		{
			if (res.pool[i].lastUsedFrame <= done)
			{
				chosenIdx = i;
				break;
			}
		}
		id<MTLBuffer> chosen = nil;
		if (chosenIdx < res.pool.size())
		{
			chosen = res.pool[chosenIdx].buffer;
		}
		else
		{
			@autoreleasepool
			{
				chosen = [m_impl->device newBufferWithLength:res.desc.sizeBytes options:MTLResourceStorageModeShared];
			}
			if (!chosen)
			{
				return nullptr;
			}
			res.pool.push_back(PooledBuffer{ chosen, 0u });
			chosenIdx = res.pool.size() - 1u;
		}
		if (chosen != res.buffer && m_impl->boundVertexBuffer == res.buffer)
		{
			m_impl->boundVertexBuffer = nil;
		}
		res.buffer = chosen;
		res.activePoolIndex = chosenIdx;
	}

	res.mapped = true;
	if (res.activePoolIndex < res.pool.size())
	{
		res.pool[res.activePoolIndex].lastUsedFrame = m_impl->currentFrameId;
	}
	return static_cast<uint8_t *>([res.buffer contents]) + offsetBytes;
}

void MetalBackend::unmapBuffer(RHI::BufferHandle handle)
{
	const auto it = m_impl->buffers.find(handle);
	if (it != m_impl->buffers.end())
	{
		it->second.mapped = false;
	}
}

bool MetalBackend::beginPass(
	const RHI::GfxRenderTargetBinding &target,
	const RHI::GfxViewport &viewport,
	const RHI::GfxClearParams &clear)
{
	if (!m_impl->deviceReady)
	{
		return false;
	}
	m_impl->pendingReopenTarget = false;

	uint32_t logicalW = m_impl->swapchain.width ? m_impl->swapchain.width : 1024u;
	uint32_t logicalH = m_impl->swapchain.height ? m_impl->swapchain.height : 768u;
	if (target.colorTexture != RHI::kInvalidTexture)
	{
		const auto colorIt = m_impl->textures.find(target.colorTexture);
		if (colorIt == m_impl->textures.end() || !colorIt->second.texture)
		{
			return false;
		}
		logicalW = (std::max)(1u, colorIt->second.desc.width >> target.colorMipLevel);
		logicalH = (std::max)(1u, colorIt->second.desc.height >> target.colorMipLevel);
	}

	const bool isPartialRectClear = (clear.flags != RHI::GfxClear_None) && (clear.rectCount > 0u);
	const bool isSubViewportClear = (clear.flags != RHI::GfxClear_None) && !isPartialRectClear &&
		(viewport.x > 0u || viewport.y > 0u || viewport.width < logicalW || viewport.height < logicalH);
	const bool needsInPassQuadClear = isPartialRectClear || isSubViewportClear;

	const bool sameTargetAlreadyOpen = m_impl->frameStarted && m_impl->hasActiveTarget && m_impl->currentEncoder &&
		target.colorTexture == m_impl->activeTarget.colorTexture &&
		target.colorMipLevel == m_impl->activeTarget.colorMipLevel &&
		target.depthTexture == m_impl->activeTarget.depthTexture &&
		target.depthMipLevel == m_impl->activeTarget.depthMipLevel &&
		target.useDefaultDepth == m_impl->activeTarget.useDefaultDepth;

	if (sameTargetAlreadyOpen && clear.flags == RHI::GfxClear_None)
	{
		if (!m_impl->viewportValid || !viewportsEqual(viewport, m_impl->currentViewport))
		{
			m_impl->applyViewportScaled(viewport);
		}
		return true;
	}

	@autoreleasepool
	{
		bool acquiredSemThisCall = false;
		if (!m_impl->frameStarted)
		{
			const auto waitStart = std::chrono::steady_clock::now();
			dispatch_semaphore_wait(m_impl->inFlightSemaphore, DISPATCH_TIME_FOREVER);
			m_impl->perfFrame.waitMs += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - waitStart).count();
			acquiredSemThisCall = true;
			FrameRingResources &ring = m_impl->frameRings[m_impl->frameIndex];
			ring.uniformOffset = 0u;
			ring.canonicalOffset = 0u;
			ring.overflowUniformBuffers.clear();
			ring.overflowCanonicalBuffers.clear();
			ring.transientBuffers.clear();

			m_impl->currentCommandBuffer = [m_impl->commandQueue commandBuffer];
			if (!m_impl->currentCommandBuffer)
			{
				dispatch_semaphore_signal(m_impl->inFlightSemaphore);
				m_impl->setError("Failed to allocate MTLCommandBuffer");
				return false;
			}
			m_impl->frameStarted = true;
			m_impl->onscreenClearedThisFrame = false;
			m_impl->onscreenDepthClearedThisFrame = false;
			m_impl->hasActiveTarget = false;
			m_impl->viewportValid = false;
		}

		if (!sameTargetAlreadyOpen || !needsInPassQuadClear)
		{
			if (!sameTargetAlreadyOpen || clear.flags != RHI::GfxClear_None)
			{
				m_impl->endActiveEncoder();

				MTLRenderPassDescriptor *rpd = [MTLRenderPassDescriptor renderPassDescriptor];
				id<MTLTexture> colorTex = nil;
				id<MTLTexture> resolveTex = nil;
				uint32_t colorLevel = 0u;
				id<MTLTexture> depthTex = nil;
				uint32_t depthLevel = 0u;
				uint8_t sampleCount = 1u;

				const bool isOffscreen = (target.colorTexture != RHI::kInvalidTexture);
				if (isOffscreen)
				{
					const auto colorIt = m_impl->textures.find(target.colorTexture);
					if (colorIt == m_impl->textures.end() || !colorIt->second.texture)
					{
						return false;
					}
					colorTex = colorIt->second.texture;
					colorLevel = target.colorMipLevel;
					m_impl->activeColorFormat = colorIt->second.mtlFormat;
					m_impl->targetWidth = (std::max)(1u, colorIt->second.desc.width >> colorLevel);
					m_impl->targetHeight = (std::max)(1u, colorIt->second.desc.height >> colorLevel);

					if (target.depthTexture != RHI::kInvalidTexture)
					{
						const auto depthIt = m_impl->textures.find(target.depthTexture);
						if (depthIt != m_impl->textures.end() && depthIt->second.texture)
						{
							const uint32_t dw = (std::max)(1u, depthIt->second.desc.width >> target.depthMipLevel);
							const uint32_t dh = (std::max)(1u, depthIt->second.desc.height >> target.depthMipLevel);
							if (dw >= m_impl->targetWidth && dh >= m_impl->targetHeight)
							{
								depthTex = depthIt->second.texture;
								depthLevel = target.depthMipLevel;
							}
						}
					}
					if (!depthTex && target.useDefaultDepth)
					{
						depthTex = m_impl->ensureOffscreenDepthTexture(m_impl->targetWidth, m_impl->targetHeight, 1u);
						depthLevel = 0u;
					}
					m_impl->targetPixW = (std::max)(1u, static_cast<uint32_t>(colorTex.width) >> colorLevel);
					m_impl->targetPixH = (std::max)(1u, static_cast<uint32_t>(colorTex.height) >> colorLevel);
					if ((m_impl->targetPixW != m_impl->targetWidth || m_impl->targetPixH != m_impl->targetHeight) &&
						(target.depthTexture != RHI::kInvalidTexture || target.useDefaultDepth))
					{
						// A scene drawn at reduced resolution needs depth of its own size.
						depthTex = m_impl->ensureOffscreenDepthTexture(m_impl->targetPixW, m_impl->targetPixH, 1u);
						depthLevel = 0u;
					}
					m_impl->activeDepthFormat = depthTex ? MTLPixelFormatDepth32Float_Stencil8 : MTLPixelFormatInvalid;
					m_impl->activeSampleCount = 1u;
				}
				else
				{
					if (!m_impl->currentDrawable)
					{
						m_impl->refreshDrawableSize();
						const auto drawableWait = std::chrono::steady_clock::now();
						if (!m_impl->noDrawable)
						{
							m_impl->currentDrawable = [m_impl->metalLayer nextDrawable];
							m_impl->noDrawable = !m_impl->currentDrawable;
						}
						m_impl->perfFrame.waitMs += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - drawableWait).count();
						if (!m_impl->currentDrawable)
						{
							if (acquiredSemThisCall)
							{
								m_impl->currentCommandBuffer = nil;
								m_impl->frameStarted = false;
								dispatch_semaphore_signal(m_impl->inFlightSemaphore);
							}
							return false;
						}
					}
					id<MTLTexture> drawableTex = m_impl->currentDrawable.texture;
					const uint32_t pixW = static_cast<uint32_t>(drawableTex.width);
					const uint32_t pixH = static_cast<uint32_t>(drawableTex.height);
					m_impl->drawablePixW = pixW;
					m_impl->drawablePixH = pixH;
					m_impl->targetPixW = pixW;
					m_impl->targetPixH = pixH;
					m_impl->activeColorFormat = m_impl->metalLayer.pixelFormat;
					m_impl->targetWidth = m_impl->swapchain.width ? m_impl->swapchain.width : 1024u;
					m_impl->targetHeight = m_impl->swapchain.height ? m_impl->swapchain.height : 768u;

					const bool wantsMsaa4x = (m_impl->swapchain.sampleCount >= 4u) &&
						m_impl->cachedAdapterInfo.supportsMSAA4x &&
						(target.depthTexture == RHI::kInvalidTexture);

					if (wantsMsaa4x && m_impl->ensureMsaaTargets(pixW, pixH, 4u))
					{
						colorTex = m_impl->msaaColorTexture;
						resolveTex = drawableTex;
						depthTex = m_impl->msaaDepthTexture;
						sampleCount = 4u;
					}
					else
					{
						colorTex = drawableTex;
						if (target.depthTexture != RHI::kInvalidTexture)
						{
							const auto depthIt = m_impl->textures.find(target.depthTexture);
							if (depthIt != m_impl->textures.end() && depthIt->second.texture &&
								depthIt->second.texture.width >= pixW && depthIt->second.texture.height >= pixH)
							{
								depthTex = depthIt->second.texture;
								depthLevel = target.depthMipLevel;
							}
						}
						if (!depthTex && target.useDefaultDepth)
						{
							depthTex = m_impl->ensureMainDepthTexture(pixW, pixH);
							depthLevel = 0u;
						}
					}
					m_impl->activeDepthFormat = depthTex ? MTLPixelFormatDepth32Float_Stencil8 : MTLPixelFormatInvalid;
					m_impl->activeSampleCount = sampleCount;
				}

				const uint32_t loadActionFlags = needsInPassQuadClear ? RHI::GfxClear_None : clear.flags;
				rpd.colorAttachments[0].texture = colorTex;
				rpd.colorAttachments[0].level = colorLevel;
				if (resolveTex)
				{
					rpd.colorAttachments[0].resolveTexture = resolveTex;
					// GeneralsX @bugfix khiziresmars 20/12/2026 Keep the multisample contents as well as resolving them.
					// The frame's pass is closed and reopened with MTLLoadActionLoad around in-frame uploads, blits and
					// target switches; with resolve-only the reopened pass loaded undefined MSAA contents and its resolve
					// overwrote everything drawn earlier in the frame.
					rpd.colorAttachments[0].storeAction = MTLStoreActionStoreAndMultisampleResolve;
				}
				else
				{
					rpd.colorAttachments[0].storeAction = MTLStoreActionStore;
				}

				if (loadActionFlags & RHI::GfxClear_Color)
				{
					rpd.colorAttachments[0].loadAction = MTLLoadActionClear;
					rpd.colorAttachments[0].clearColor = MTLClearColorMake(clear.color[0], clear.color[1], clear.color[2], clear.color[3]);
					if (!isOffscreen) m_impl->onscreenClearedThisFrame = true;
				}
				else if (!isOffscreen && !m_impl->onscreenClearedThisFrame)
				{
					rpd.colorAttachments[0].loadAction = MTLLoadActionClear;
					rpd.colorAttachments[0].clearColor = MTLClearColorMake(0.0, 0.0, 0.0, 1.0);
					m_impl->onscreenClearedThisFrame = true;
				}
				else
				{
					rpd.colorAttachments[0].loadAction = MTLLoadActionLoad;
				}

				if (depthTex)
				{
					// P0 fix: capture initial depth/stencil clear need BEFORE mutating flag
					const bool needInitialDepthClear = !isOffscreen && !m_impl->onscreenDepthClearedThisFrame;
					if (!isOffscreen)
					{
						m_impl->onscreenDepthClearedThisFrame = true;
					}

					rpd.depthAttachment.texture = depthTex;
					rpd.depthAttachment.level = depthLevel;
					rpd.depthAttachment.storeAction = isOffscreen ? MTLStoreActionStore : MTLStoreActionUnknown;
					if (loadActionFlags & RHI::GfxClear_Depth)
					{
						rpd.depthAttachment.loadAction = MTLLoadActionClear;
						rpd.depthAttachment.clearDepth = static_cast<double>(clear.depth);
					}
					else if (needInitialDepthClear)
					{
						rpd.depthAttachment.loadAction = MTLLoadActionClear;
						rpd.depthAttachment.clearDepth = 1.0;
					}
					else
					{
						rpd.depthAttachment.loadAction = MTLLoadActionLoad;
					}

					rpd.stencilAttachment.texture = depthTex;
					rpd.stencilAttachment.level = depthLevel;
					rpd.stencilAttachment.storeAction = isOffscreen ? MTLStoreActionStore : MTLStoreActionUnknown;
					if (loadActionFlags & RHI::GfxClear_Stencil)
					{
						rpd.stencilAttachment.loadAction = MTLLoadActionClear;
						rpd.stencilAttachment.clearStencil = clear.stencil;
					}
					else if (needInitialDepthClear)
					{
						rpd.stencilAttachment.loadAction = MTLLoadActionClear;
						rpd.stencilAttachment.clearStencil = 0u;
					}
					else
					{
						rpd.stencilAttachment.loadAction = MTLLoadActionLoad;
					}
				}

				m_impl->surfaceTargetOpen = false;
				id<MTLTexture> const keptSurface = m_impl->surfaceTarget;
				if (m_impl->surfaceWanted && isOffscreen && colorLevel == 0u && target.colorTexture == m_impl->shadowSceneColor &&
					m_impl->ensureTex(m_impl->surfaceTarget, Impl::kSurfaceFormat, static_cast<uint32_t>(colorTex.width), static_cast<uint32_t>(colorTex.height)))
				{
					// (the pass is closed and opened again within a frame: kept, unless the picture is cleared too)
					const bool fresh = m_impl->surfaceFrame != m_impl->currentFrameId || keptSurface != m_impl->surfaceTarget || (loadActionFlags & RHI::GfxClear_Color);
					rpd.colorAttachments[1].texture = m_impl->surfaceTarget;
					rpd.colorAttachments[1].loadAction = fresh ? MTLLoadActionClear : MTLLoadActionLoad;
					rpd.colorAttachments[1].clearColor = MTLClearColorMake(0.0, 0.0, 0.0, 0.0);
					rpd.colorAttachments[1].storeAction = MTLStoreActionStore;
					m_impl->surfaceFrame = m_impl->currentFrameId;
					m_impl->surfaceTargetOpen = true;
				}

				m_impl->perfAttach(rpd, (target.colorTexture != RHI::kInvalidTexture && target.colorTexture == m_impl->shadowSceneColor)
					? "3D scene (terrain, units, effects)" : (isOffscreen ? "drawing into other pictures" : "final step on screen, UI and menus"));
				m_impl->currentEncoder = [m_impl->currentCommandBuffer renderCommandEncoderWithDescriptor:rpd];
				if (!m_impl->currentEncoder)
				{
					return false;
				}

				m_impl->screenDepthUndecided = !isOffscreen && depthTex != nil;
				m_impl->hasActiveTarget = true;
				m_impl->activeTarget = target;
				m_impl->resetEncoderCaches();
				if (isOffscreen)
				{
					if (depthTex && depthLevel == 0u && depthTex.textureType == MTLTextureType2D)
					{
						m_impl->sceneDepthForColor[target.colorTexture] = depthTex;
					}
					else
					{
						m_impl->sceneDepthForColor.erase(target.colorTexture);
					}
				}
			}
		}

		m_impl->applyViewportScaled(viewport);

		if (needsInPassQuadClear && m_impl->currentEncoder)
		{
			const uint32_t tgtLogW = m_impl->targetWidth ? m_impl->targetWidth : 1u;
			const uint32_t tgtLogH = m_impl->targetHeight ? m_impl->targetHeight : 1u;
			const uint32_t pixW = m_impl->targetPixW ? m_impl->targetPixW : tgtLogW;
			const uint32_t pixH = m_impl->targetPixH ? m_impl->targetPixH : tgtLogH;
			const double sx = static_cast<double>(pixW) / static_cast<double>(tgtLogW);
			const double sy = static_cast<double>(pixH) / static_cast<double>(tgtLogH);

			RHI::GfxPipelineState clearPipe;
			clearPipe.topology = RHI::GfxPrimitiveTopology::TriangleStrip;
			clearPipe.alphaBlendEnable = false;
			clearPipe.colorWriteMask = (clear.flags & RHI::GfxClear_Color) != 0u ? RHI::GfxColorWrite_All : 0u;
			clearPipe.depthTestEnable = (m_impl->activeDepthFormat != MTLPixelFormatInvalid) &&
				((clear.flags & (RHI::GfxClear_Depth | RHI::GfxClear_Stencil)) != 0u);
			clearPipe.depthWriteEnable = (m_impl->activeDepthFormat != MTLPixelFormatInvalid) &&
				((clear.flags & RHI::GfxClear_Depth) != 0u);
			clearPipe.depthFunc = RHI::GfxCompareFunc::Always;
			clearPipe.cullMode = RHI::GfxCullMode::None;
			clearPipe.stencilEnable = (m_impl->activeDepthFormat != MTLPixelFormatInvalid) &&
				((clear.flags & RHI::GfxClear_Stencil) != 0u);
			clearPipe.stencilFunc = RHI::GfxCompareFunc::Always;
			clearPipe.stencilFail = RHI::GfxStencilOp::Keep;
			clearPipe.stencilDepthFail = RHI::GfxStencilOp::Keep;
			clearPipe.stencilPass = RHI::GfxStencilOp::Replace;
			clearPipe.stencilReadMask = 0xffu;
			clearPipe.stencilWriteMask = 0xffu;
			clearPipe.stencilRef = clear.stencil & 0xffu;

			RHI::GfxDrawBindings clearBind;
			clearBind.uniforms.colorOp0 = 2u;   // D3DTOP_SELECTARG1
			clearBind.uniforms.colorArg10 = 0u; // D3DTA_DIFFUSE
			clearBind.uniforms.alphaOp0 = 2u;
			clearBind.uniforms.alphaArg10 = 0u;
			clearBind.uniforms.colorOp1 = 1u;   // D3DTOP_DISABLE
			clearBind.uniforms.alphaOp1 = 1u;

			std::array<RHI::GfxCanonicalVertex, 4> quad = {};
			const float xs[4] = { -1.0f, 1.0f, -1.0f, 1.0f };
			const float ys[4] = {  1.0f, 1.0f, -1.0f, -1.0f };
			for (int i = 0; i < 4; ++i)
			{
				quad[i].position[0] = xs[i];
				quad[i].position[1] = ys[i];
				quad[i].position[2] = clear.depth;
				quad[i].position[3] = 1.0f;
				quad[i].color[0] = clear.color[0];
				quad[i].color[1] = clear.color[1];
				quad[i].color[2] = clear.color[2];
				quad[i].color[3] = clear.color[3];
				quad[i].fog = 1.0f;
			}

			// Temporarily cover the full target with viewport so quad fills any scissor rect cleanly
			[m_impl->currentEncoder setViewport:MTLViewport{
				0.0, 0.0, static_cast<double>(pixW), static_cast<double>(pixH), 0.0, 1.0
			}];

			m_impl->bindPipelineForDraw(false, clearPipe, RHI::kInvalidVertexShader, RHI::kInvalidPixelShader, nullptr);
			m_impl->applyCommonDrawState(clearPipe, clearBind, true /* forceGammaDisable */);
			FrameRingResources &ring = m_impl->frameRings[m_impl->frameIndex];
			size_t vOffset = 0u;
			if (m_impl->ensureCanonicalCapacity(ring, sizeof(quad), 16u, vOffset))
			{
				std::memcpy(static_cast<uint8_t *>([ring.canonicalBuffer contents]) + vOffset, quad.data(), sizeof(quad));
				[m_impl->currentEncoder setVertexBuffer:ring.canonicalBuffer offset:vOffset atIndex:0];
				m_impl->boundVertexBuffer = ring.canonicalBuffer;
				m_impl->boundVertexOffset = static_cast<uint32_t>(vOffset);

				if (isPartialRectClear)
				{
					const uint32_t rectNum = (std::min)(clear.rectCount, static_cast<uint32_t>(clear.rects.size()));
					for (uint32_t i = 0u; i < rectNum; ++i)
					{
						const RHI::GfxRect &r = clear.rects[i];
						const NSUInteger x0 = static_cast<NSUInteger>(std::clamp(static_cast<uint32_t>(r.left * sx), 0u, pixW));
						const NSUInteger y0 = static_cast<NSUInteger>(std::clamp(static_cast<uint32_t>(r.top * sy), 0u, pixH));
						const NSUInteger x1 = static_cast<NSUInteger>(std::clamp(static_cast<uint32_t>(r.right * sx), 0u, pixW));
						const NSUInteger y1 = static_cast<NSUInteger>(std::clamp(static_cast<uint32_t>(r.bottom * sy), 0u, pixH));
						if (x1 <= x0 || y1 <= y0)
						{
							continue;
						}
						[m_impl->currentEncoder setScissorRect:MTLScissorRect{ x0, y0, x1 - x0, y1 - y0 }];
						[m_impl->currentEncoder drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4];
					}
				}
				else
				{
					const NSUInteger x0 = static_cast<NSUInteger>(std::clamp(static_cast<uint32_t>(viewport.x * sx), 0u, pixW));
					const NSUInteger y0 = static_cast<NSUInteger>(std::clamp(static_cast<uint32_t>(viewport.y * sy), 0u, pixH));
					const NSUInteger x1 = static_cast<NSUInteger>(std::clamp(static_cast<uint32_t>((viewport.x + viewport.width) * sx), 0u, pixW));
					const NSUInteger y1 = static_cast<NSUInteger>(std::clamp(static_cast<uint32_t>((viewport.y + viewport.height) * sy), 0u, pixH));
					if (x1 > x0 && y1 > y0)
					{
						[m_impl->currentEncoder setScissorRect:MTLScissorRect{ x0, y0, x1 - x0, y1 - y0 }];
						[m_impl->currentEncoder drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4];
					}
				}
			}

			// Restore full-target scissor and logical viewport
			[m_impl->currentEncoder setScissorRect:MTLScissorRect{ 0u, 0u, pixW, pixH }];
			m_impl->applyViewportScaled(viewport);
		}

		return true;
	}
}

void MetalBackend::endPass()
{
	@autoreleasepool
	{
		m_impl->endActiveEncoder();
		m_impl->pendingReopenTarget = false;
	}
}

void MetalBackend::setViewport(const RHI::GfxViewport &viewport)
{
	if (!m_impl->deviceReady)
	{
		return;
	}
	m_impl->applyViewportScaled(viewport);
}

bool MetalBackend::drawVertices(
	const RHI::GfxPipelineState &pipeline,
	const RHI::GfxDrawBindings &bindings,
	const RHI::GfxCanonicalVertex *vertices,
	uint32_t vertexCount,
	const uint32_t *indices,
	uint32_t indexCount)
{
	if (!m_impl->deviceReady || !vertices || !vertexCount)
	{
		return false;
	}
	if (m_impl->pendingReopenTarget && !m_impl->currentEncoder)
	{
		if (!beginPass(m_impl->savedTarget, m_impl->savedViewport, RHI::GfxClearParams{}))
		{
			return false;
		}
	}
	if (!m_impl->currentEncoder)
	{
		return false;
	}

	m_impl->bindPipelineForDraw(false, pipeline, RHI::kInvalidVertexShader, bindings.pixelShader, nullptr);
	if (!m_impl->boundPipeline)
	{
		return false;
	}

	m_impl->applyCommonDrawState(pipeline, bindings);

	FrameRingResources &ring = m_impl->frameRings[m_impl->frameIndex];
	const size_t vertexBytes = static_cast<size_t>(vertexCount) * sizeof(RHI::GfxCanonicalVertex);
	size_t vertexOffset = 0u;
	if (!m_impl->ensureCanonicalCapacity(ring, vertexBytes, 16u, vertexOffset))
	{
		return false;
	}
	std::memcpy(static_cast<uint8_t *>([ring.canonicalBuffer contents]) + vertexOffset, vertices, vertexBytes);

	[m_impl->currentEncoder setVertexBuffer:ring.canonicalBuffer offset:vertexOffset atIndex:0];
	m_impl->boundVertexBuffer = ring.canonicalBuffer;
	m_impl->boundVertexOffset = static_cast<uint32_t>(vertexOffset);

	const MTLPrimitiveType prim = toMTLPrimitiveType(pipeline.topology);
	if (indices && indexCount)
	{
		const size_t indexBytes = static_cast<size_t>(indexCount) * sizeof(uint32_t);
		size_t indexOffset = 0u;
		if (!m_impl->ensureCanonicalCapacity(ring, indexBytes, 4u, indexOffset))
		{
			return false;
		}
		std::memcpy(static_cast<uint8_t *>([ring.canonicalBuffer contents]) + indexOffset, indices, indexBytes);
		[m_impl->currentEncoder drawIndexedPrimitives:prim
			indexCount:indexCount
			indexType:MTLIndexTypeUInt32
			indexBuffer:ring.canonicalBuffer
			indexBufferOffset:indexOffset];
	}
	else
	{
		[m_impl->currentEncoder drawPrimitives:prim vertexStart:0 vertexCount:vertexCount];
	}

	return true;
}

bool MetalBackend::drawGpuBuffers(const RHI::GfxGpuDrawDesc &draw)
{
	if (!m_impl->deviceReady || draw.vertexBuffer == RHI::kInvalidBuffer)
	{
		return false;
	}
	if (m_impl->pendingReopenTarget && !m_impl->currentEncoder)
	{
		if (!beginPass(m_impl->savedTarget, m_impl->savedViewport, RHI::GfxClearParams{}))
		{
			return false;
		}
	}
	if (!m_impl->currentEncoder)
	{
		return false;
	}

	auto vbIt = m_impl->buffers.find(draw.vertexBuffer);
	if (vbIt == m_impl->buffers.end() || !vbIt->second.buffer)
	{
		return false;
	}

	const bool indexed = (draw.indexBuffer != RHI::kInvalidBuffer && draw.indexCount > 0u);
	id<MTLBuffer> indexBuffer = nil;
	if (indexed)
	{
		auto ibIt = m_impl->buffers.find(draw.indexBuffer);
		if (ibIt == m_impl->buffers.end() || !ibIt->second.buffer)
		{
			return false;
		}
		indexBuffer = ibIt->second.buffer;
		if (ibIt->second.activePoolIndex < ibIt->second.pool.size())
		{
			ibIt->second.pool[ibIt->second.activePoolIndex].lastUsedFrame = m_impl->currentFrameId;
		}
	}

	const bool usingCustomVs = (draw.vertexShader != RHI::kInvalidVertexShader &&
		m_impl->vertexShaders.find(draw.vertexShader) != m_impl->vertexShaders.end());

	// The ground: drawn with one of its own textures first, in the 3D scene.
	{
		const bool sceneDraw = (m_impl->jitterActive && m_impl->activeTarget.colorTexture == m_impl->shadowSceneColor) ||
			(m_impl->activeTarget.colorTexture == m_impl->shadowSceneColor && m_impl->shadowArmed);
		m_impl->drawIsTerrain = draw.bindings.famTerrain &&
			// (heights in the alpha must be understood wherever the ground is drawn, reflections too)
			((sceneDraw && m_impl->surfaceValue != 0u) || (m_impl->groundValue != 0u && draw.bindings.famGroundHeights)) &&
			draw.bindings.textures[0] != RHI::kInvalidTexture;
	}

	m_impl->bindPipelineForDraw(
		true,
		draw.pipeline,
		usingCustomVs ? draw.vertexShader : RHI::kInvalidVertexShader,
		draw.bindings.pixelShader,
		&draw.vertexLayout);
	if (!m_impl->boundPipeline)
	{
		return false;
	}

	m_impl->applyCommonDrawState(draw.pipeline, draw.bindings);

	float pixW = static_cast<float>(m_impl->targetPixW ? m_impl->targetPixW : m_impl->targetWidth);
	float pixH = static_cast<float>(m_impl->targetPixH ? m_impl->targetPixH : m_impl->targetHeight);
	if (m_impl->viewportValid && m_impl->activeTarget.colorTexture == m_impl->shadowSceneColor && !draw.vertexLayout.preTransformed)
	{
		// The half-pixel offset and the sub-pixel jitter are in pixels of the view the scene is
		// drawn in, which can be smaller than the target (see recordShadowCaster).
		pixW = m_impl->vpPix[2];
		pixH = m_impl->vpPix[3];
	}

	if (usingCustomVs)
	{
		MetalVsCustomConstantsBlock vsCustom;
		if (draw.vertexShaderConstants)
		{
			for (size_t i = 0u; i < 96u; ++i)
			{
				for (size_t c = 0u; c < 4u; ++c)
				{
					vsCustom.constants[i][c] = (*draw.vertexShaderConstants)[i][c];
				}
			}
		}
		std::memcpy(vsCustom.viewport, draw.vertexUniforms.viewport, sizeof(vsCustom.viewport));
		vsCustom.flags[0] = draw.vertexUniforms.fogEnable;
		vsCustom.physicalViewport[0] = pixW;
		vsCustom.physicalViewport[1] = pixH;
		if (m_impl->jitterActive && m_impl->activeTarget.colorTexture == m_impl->shadowSceneColor)
		{
			vsCustom.physicalViewport[2] = m_impl->jitter[0];
			vsCustom.physicalViewport[3] = m_impl->jitter[1];
		}

		FrameRingResources &ring = m_impl->frameRings[m_impl->frameIndex];
		id<MTLBuffer> targetBuf = nil;
		size_t uboOffset = 0u;
		if (m_impl->ensureUniformCapacity(ring, sizeof(MetalVsCustomConstantsBlock), targetBuf, uboOffset))
		{
			std::memcpy(static_cast<uint8_t *>([targetBuf contents]) + uboOffset,
				&vsCustom, sizeof(MetalVsCustomConstantsBlock));
			[m_impl->currentEncoder setVertexBuffer:targetBuf offset:uboOffset atIndex:2];
			m_impl->hasLastVertexBlock = false;
		}
	}
	else
	{
		const uint32_t fvfFlags = fvfFlagsFromLayout(draw.vertexLayout);
		const bool jittered = m_impl->jitterActive && m_impl->activeTarget.colorTexture == m_impl->shadowSceneColor;
		const float jx = jittered ? m_impl->jitter[0] : 0.0f;
		const float jy = jittered ? m_impl->jitter[1] : 0.0f;
		// Surface materials: the 3D scene's lit models only (not the UI or offscreen passes).
		const bool sceneDraw = jittered || (m_impl->activeTarget.colorTexture == m_impl->shadowSceneColor && m_impl->shadowArmed);
		// (0x8000: its surroundings are reflected afterwards; see-through draws keep the simple way)
		const uint32_t material = (sceneDraw && m_impl->materialValue != 0u)
			? (m_impl->materialValue | ((m_impl->surfaceTargetOpen && !draw.pipeline.alphaBlendEnable) ? 0x8000u : 0u)) : 0u;
		// (not the water, nor particles: they keep their own look)
		const uint32_t ground = (m_impl->drawIsTerrain && draw.bindings.famGroundHeights && m_impl->groundValue != 0u)
			? (16u | (draw.bindings.famGroundLayers ? 32u : 0u) | (m_impl->groundValue << 24)) : 0u;
		// (64: a surface with a material of its own, whatever the options for the guessed ones)
		const uint32_t own = (draw.bindings.famOwnMaterial && draw.bindings.famMaterialMap != RHI::kInvalidTexture) ? 64u : 0u;
		const uint32_t surface = ((sceneDraw || ground != 0u) && m_impl->pplActive && (m_impl->surfaceValue | ground | own) != 0u && !m_impl->waterCapture && !m_impl->particleCapture)
			? (m_impl->surfaceValue | ground | own | (m_impl->drawIsTerrain ? 4u : 0u) |
				(draw.bindings.famMaterialMap != RHI::kInvalidTexture && draw.bindings.textures[0] != RHI::kInvalidTexture ? 8u : 0u)) : 0u;
		const bool versionSkip = (m_impl->hasLastVertexBlock &&
			jx == m_impl->lastVertexJitter[0] && jy == m_impl->lastVertexJitter[1] &&
			material == m_impl->lastVertexMaterial && surface == m_impl->lastVertexSurface &&
			draw.vertexUniforms.version != 0u &&
			draw.vertexUniforms.version == m_impl->lastVertexUniformVersion &&
			fvfFlags == m_impl->lastVertexFvfFlags &&
			pixW == m_impl->lastVertexPixW &&
			pixH == m_impl->lastVertexPixH);
		if (!versionSkip)
		{
			MetalVertexUniformBlock vsBlock = packMetalVertexUniformBlock(draw.vertexUniforms, fvfFlags, pixW, pixH, jx, jy);
			vsBlock.miscFlags[2] = material;
			vsBlock.miscFlags[3] = surface;
			std::memcpy(vsBlock.famSun, m_impl->famSun, sizeof(vsBlock.famSun));
			std::memcpy(vsBlock.famAmb, m_impl->famAmb, sizeof(vsBlock.famAmb));
			if (!m_impl->hasLastVertexBlock || std::memcmp(&vsBlock, &m_impl->lastVertexBlock, sizeof(vsBlock)) != 0)
			{
				FrameRingResources &ring = m_impl->frameRings[m_impl->frameIndex];
				id<MTLBuffer> targetBuf = nil;
				size_t uboOffset = 0u;
				if (!m_impl->ensureUniformCapacity(ring, sizeof(MetalVertexUniformBlock), targetBuf, uboOffset))
				{
					return false;
				}
				std::memcpy(static_cast<uint8_t *>([targetBuf contents]) + uboOffset,
					&vsBlock, sizeof(MetalVertexUniformBlock));
				[m_impl->currentEncoder setVertexBuffer:targetBuf offset:uboOffset atIndex:2];
				if (m_impl->pplActive)
				{
					[m_impl->currentEncoder setFragmentBuffer:targetBuf offset:uboOffset atIndex:2];
				}
				m_impl->lastVertexBlock = vsBlock;
				m_impl->hasLastVertexBlock = true;
			}
			m_impl->lastVertexUniformVersion = draw.vertexUniforms.version;
			m_impl->lastVertexFvfFlags = fvfFlags;
			m_impl->lastVertexPixW = pixW;
			m_impl->lastVertexPixH = pixH;
			m_impl->lastVertexMaterial = material;
			m_impl->lastVertexSurface = surface;
			m_impl->lastVertexJitter[0] = jx;
			m_impl->lastVertexJitter[1] = jy;
		}

		if (!m_impl->defaultAttrBound)
		{
			[m_impl->currentEncoder setVertexBuffer:m_impl->defaultAttrBuffer offset:0 atIndex:1];
			m_impl->defaultAttrBound = true;
		}
	}

	if (m_impl->lastPipelineKey.soft && m_impl->hasLastPipelineKey && m_impl->softDepth)
	{
		// Soft particles and lit smoke: the copied scene depth, the projection's depth terms,
		// the blend kind, and the camera / sun / lights for smoke lighting.
		const float *proj = draw.vertexUniforms.projection;
		const RHI::GfxPipelineState &bp = draw.pipeline;
		const PostFXSettings &ps = m_impl->shadowSettings;
		float kind = 0.0f;
		if (bp.srcBlend == RHI::GfxBlendFactor::Zero || bp.srcBlend == RHI::GfxBlendFactor::DstColor)
			kind = 2.0f;   // multiply blending: fade towards "no change"
		else if (bp.srcBlend == RHI::GfxBlendFactor::One && bp.dstBlend == RHI::GfxBlendFactor::One)
			kind = 1.0f;   // additive
		else if (bp.srcBlend == RHI::GfxBlendFactor::One && bp.dstBlend == RHI::GfxBlendFactor::InvSrcAlpha)
			kind = 3.0f;   // premultiplied alpha (the particle texture atlas: smoke and fire in one batch)
		struct
		{
			float soft[4];
			float invViewProj[16];
			float viewport[4];
			float camPos[4];
			float sun[4];
			float sunColor[4];
			float lights[64 * 2];
			float extra[4];     // x = time (s), y = smoke detail strength
		} fu = {};
		fu.soft[0] = proj[10];
		fu.soft[1] = proj[14];
		fu.soft[2] = ps.softParticles ? 1.0f / (6.0f * (std::max)(ps.softParticleStrength, 0.05f)) : 0.0f;
		fu.soft[3] = kind;
		if (ps.litSmoke && (kind == 0.0f || kind == 3.0f))
		{
			if (!m_impl->smokeInvValid || std::memcmp(m_impl->smokeView, draw.vertexUniforms.view, sizeof(m_impl->smokeView)) != 0 ||
				std::memcmp(m_impl->smokeProj, proj, sizeof(m_impl->smokeProj)) != 0)
			{
				std::memcpy(m_impl->smokeView, draw.vertexUniforms.view, sizeof(m_impl->smokeView));
				std::memcpy(m_impl->smokeProj, proj, sizeof(m_impl->smokeProj));
				float vpm[16], invView[16];
				famMatMul(m_impl->smokeView, m_impl->smokeProj, vpm);
				std::memcpy(m_impl->smokeVP, vpm, sizeof(vpm));
				m_impl->smokeInvValid = famMatInverse(vpm, m_impl->smokeInvVP) && famMatInverse(m_impl->smokeView, invView);
				if (m_impl->smokeInvValid)
				{
					m_impl->smokeCamPos[0] = invView[12];
					m_impl->smokeCamPos[1] = invView[13];
					m_impl->smokeCamPos[2] = invView[14];
				}
			}
			if (m_impl->smokeInvValid)
			{
				std::memcpy(fu.invViewProj, m_impl->smokeInvVP, sizeof(fu.invViewProj));
				std::memcpy(fu.viewport, m_impl->vpPix, sizeof(fu.viewport));
				fu.camPos[0] = m_impl->smokeCamPos[0];
				fu.camPos[1] = m_impl->smokeCamPos[1];
				fu.camPos[2] = m_impl->smokeCamPos[2];
				fu.camPos[3] = ps.litSmokeStrength;
				const float sd = std::sqrt(ps.sunDirection[0] * ps.sunDirection[0] + ps.sunDirection[1] * ps.sunDirection[1] +
					ps.sunDirection[2] * ps.sunDirection[2]);
				for (int i = 0; i < 3; ++i)
				{
					fu.sun[i] = (sd > 1e-5f) ? -ps.sunDirection[i] / sd : (i == 2 ? 1.0f : 0.0f);
				}
				const float sunMax = (std::max)({ ps.sunColor[0], ps.sunColor[1], ps.sunColor[2], 1e-3f });
				for (int i = 0; i < 3; ++i)
				{
					fu.sunColor[i] = ps.sunColor[i] / sunMax;
				}
				const float total = ps.sunDiffuseLuma + ps.sunAmbientLuma;
				fu.sunColor[3] = (total > 1e-3f) ? std::clamp(ps.sunAmbientLuma / total, 0.25f, 0.9f) : 0.6f;
				// Up to 16 lights: the strongest of those that can reach the screen. (Not the first
				// 16 in the list: its order and length change every frame with fireballs, burning
				// debris and muzzle flashes, which switched a fire's light on its smoke on and off.)
				// Smoke treats every light as a point, so spotlights (headlights) are left out.
				uint32_t pick[GeneralsX::Graphics::kMaxPostFXLights];
				uint32_t candidates = 0u;
				const float *vp = m_impl->smokeVP;
				for (uint32_t j = 0u; j < ps.lightCount && j < GeneralsX::Graphics::kMaxPostFXLights; ++j)
				{
					const PostFXLight &l = ps.lights[j];
					if (l.spotCos > 0.0f)
						continue;
					const float r = (std::max)(l.outerRadius, l.innerRadius + 1.0f) * 1.3f;
					float clip[4];
					for (int c = 0; c < 4; ++c)
						clip[c] = l.position[0] * vp[c] + l.position[1] * vp[4 + c] + l.position[2] * vp[8 + c] + vp[12 + c];
					if (clip[3] > r)
					{
						// Its sphere's size on screen (a little generous), from the projection's scale.
						const float mx = 1.0f + 1.25f * r * std::fabs(m_impl->smokeProj[0]) / clip[3];
						const float my = 1.0f + 1.25f * r * std::fabs(m_impl->smokeProj[5]) / clip[3];
						if (std::fabs(clip[0] / clip[3]) > mx || std::fabs(clip[1] / clip[3]) > my)
							continue; // its light cannot reach anything on screen
					}
					pick[candidates] = j;
					++candidates;
				}
				if (candidates > 16u)
				{
					std::partial_sort(pick, pick + 16u, pick + candidates, [&](uint32_t a, uint32_t b) {
						// (By strength without flicker, so the choice stays the same.)
						auto strength = [&](uint32_t i) {
							const PostFXLight &l = ps.lights[i];
							return (l.steadyStrength > 0.0f) ? l.steadyStrength :
								(0.2126f * l.color[0] + 0.7152f * l.color[1] + 0.0722f * l.color[2]) * l.outerRadius;
						};
						const float sa = strength(a), sb = strength(b);
						return (sa != sb) ? sa > sb : a < b;
					});
					candidates = 16u;
				}
				uint32_t n = 0u;
				for (uint32_t q = 0u; q < candidates; ++q)
				{
					const PostFXLight &l = ps.lights[pick[q]];
					float *a = fu.lights + (n++) * 8u;
					a[0] = l.position[0]; a[1] = l.position[1]; a[2] = l.position[2]; a[3] = l.innerRadius;
					a[4] = l.color[0]; a[5] = l.color[1]; a[6] = l.color[2]; a[7] = l.outerRadius;
				}
				fu.sun[3] = static_cast<float>(n);
			}
		}
		fu.extra[0] = ps.timeSeconds;
		fu.extra[1] = (ps.litSmoke && (kind == 0.0f || kind == 3.0f) && m_impl->ensureNoise3D()) ? (std::min)(ps.litSmokeStrength, 2.0f) : 0.0f;
		[m_impl->currentEncoder setFragmentTexture:m_impl->softDepth atIndex:6];
		[m_impl->currentEncoder setFragmentTexture:m_impl->noise3D atIndex:7];
		[m_impl->currentEncoder setFragmentBytes:&fu length:sizeof(fu) atIndex:6];
	}

	if (vbIt->second.activePoolIndex < vbIt->second.pool.size())
	{
		vbIt->second.pool[vbIt->second.activePoolIndex].lastUsedFrame = m_impl->currentFrameId;
	}
	id<MTLBuffer> vb = vbIt->second.buffer;
	if (m_impl->boundVertexBuffer != vb || m_impl->boundVertexOffset != draw.vertexOffsetBytes)
	{
		[m_impl->currentEncoder setVertexBuffer:vb offset:draw.vertexOffsetBytes atIndex:0];
		m_impl->boundVertexBuffer = vb;
		m_impl->boundVertexOffset = draw.vertexOffsetBytes;
	}

	const MTLPrimitiveType prim = toMTLPrimitiveType(draw.pipeline.topology);
	if (indexed)
	{
		const MTLIndexType idxType = (draw.indexFormat == RHI::GfxIndexFormat::UInt32)
			? MTLIndexTypeUInt32
			: MTLIndexTypeUInt16;
		const size_t idxSize = (draw.indexFormat == RHI::GfxIndexFormat::UInt32) ? 4u : 2u;
		const NSUInteger idxOffset = static_cast<NSUInteger>(draw.indexStart) * idxSize;
		[m_impl->currentEncoder drawIndexedPrimitives:prim
			indexCount:draw.indexCount
			indexType:idxType
			indexBuffer:indexBuffer
			indexBufferOffset:idxOffset
			instanceCount:1
			baseVertex:static_cast<NSInteger>(draw.baseVertex)
			baseInstance:0];
	}
	else
	{
		[m_impl->currentEncoder drawPrimitives:prim vertexStart:0 vertexCount:draw.vertexCount];
	}

	if (m_impl->shadowArmed && !usingCustomVs)
	{
		// Static (GPU-only) buffers change only through updateBuffer, which bumps their version.
		bool staticGeometry = vbIt->second.isPrivate;
		uint64_t contentVersion = vbIt->second.version;
		if (indexed)
		{
			const auto ibIt = m_impl->buffers.find(draw.indexBuffer);
			staticGeometry = staticGeometry && ibIt != m_impl->buffers.end() && ibIt->second.isPrivate;
			contentVersion ^= (ibIt != m_impl->buffers.end()) ? (ibIt->second.version << 32) : 0u;
		}
		if (m_impl->particleCapture)
		{
			if (m_impl->shadowSettings.heatDistortion || m_impl->shadowSettings.fireGlow)
			{
				m_impl->recordHeatDraw(draw, vb, indexBuffer);
			}
			if (m_impl->shadowSettings.volumetricSmoke || m_impl->shadowSettings.dustDebris || m_impl->shadowSettings.worldReactions)
			{
				m_impl->recordCoverDraw(draw, vb, indexBuffer);
			}
		}
		else if (m_impl->waterCapture)
		{
			m_impl->recordWaterDraw(draw, vb, indexBuffer);
		}
		else
		{
			m_impl->recordShadowCaster(draw, vb, indexBuffer, staticGeometry, contentVersion);
		}
	}
	return true;
}

// Fire & Manoeuvre: native post-processing --------------------------------------

bool MetalBackend::beginPostFXScene(RHI::TextureHandle sceneColor, const RHI::GfxPostFXParams &params)
{
	m_impl->shadowCasters.clear();
	m_impl->waterDraws.clear();
	m_impl->heatDraws.clear();
	m_impl->coverDraws.clear();
	m_impl->shadowCamValid = false;
	m_impl->shadowCamView01[0] = m_impl->shadowCamView01[1] = 0.0f;
	m_impl->shadowCamView01[2] = m_impl->shadowCamView01[3] = 1.0f;
	m_impl->shadowArmed = false;
	m_impl->softActive = false;
	m_impl->softDepthReady = false;
	m_impl->jitterActive = false;
	m_impl->hasLastVertexBlock = false;
	const PostFXSettings &fx = params.settings;
	// HDR output only where the display can show it.
	if (m_impl->edrPotential < 0.0f || (m_impl->edrQueryFrame++ % 120u) == 0u)
	{
		m_impl->edrPotential = m_impl->queryEdr(true);
		m_impl->edrHeadroom = m_impl->queryEdr(false);
	}
	const bool hdr = fx.hdrOutput && m_impl->edrPotential > 1.01f;
	const bool upscale = fx.renderScale < 0.999f && !m_impl->fxUnsupported;
	m_impl->hdrLayerWanted = hdr;
	m_impl->sceneFloatWanted = hdr;
	m_impl->sceneScaleWanted = upscale ? std::clamp(fx.renderScale, 0.34f, 1.0f) : 1.0f;
	const bool wantCapture = fx.sunShadows || fx.dynamicLights || fx.waterReflections ||
		(fx.rayTracing > 0u && fx.ambientOcclusion) || fx.globalIllumination > 0u || fx.temporalAA ||
		fx.softParticles || fx.heatDistortion || fx.lightShafts || fx.atmosphericHaze || hdr || upscale ||
		fx.litSmoke || (fx.shockwaves && fx.shockwaveCount > 0u) || fx.waterDetail || fx.surfaceDetail ||
		fx.cloudShadows || fx.naturalLight || fx.surfaceReflections || fx.wetness > 0.0f || fx.ambientOcclusion || fx.depthOfField || fx.motionBlur || fx.fireGlow ||
		(fx.groundDetail && fx.heightField) || (fx.craters && fx.craterCount > 0u) || (fx.worldReactions && fx.rippleCount > 0u) ||
		((fx.sparks || fx.fireballs || fx.dustDebris || fx.worldReactions) && fx.explosionCount > 0u) ||
		((fx.volumetricSmoke || fx.dustDebris || fx.worldReactions || fx.gasClouds) && fx.plumeCount > 0u) || fx.energyBeams || fx.puffCount > 0u;
	if (!fx.temporalAA && !upscale)
	{
		m_impl->taaValid = false;
	}
	if (!wantCapture || !m_impl->deviceReady || sceneColor == RHI::kInvalidTexture)
	{
		return false;
	}
	if (fx.temporalAA || upscale)
	{
		// Halton (2, 3): eight well-spread sub-pixel positions, centred on the pixel.
		auto halton = [](uint32_t i, uint32_t b) {
			float f = 1.0f, r = 0.0f;
			for (; i > 0u; i /= b)
			{
				f /= static_cast<float>(b);
				r += f * static_cast<float>(i % b);
			}
			return r;
		};
		++m_impl->taaFrame;
		// Upscaling needs more sub-pixel positions (one cycle covers every output pixel).
		const uint32_t phases = upscale ? static_cast<uint32_t>(std::ceil(8.0f / (m_impl->sceneScaleWanted * m_impl->sceneScaleWanted))) : 8u;
		const uint32_t k = (m_impl->taaFrame % phases) + 1u;
		m_impl->jitter[0] = halton(k, 2u) - 0.5f;
		m_impl->jitter[1] = halton(k, 3u) - 0.5f;
		m_impl->jitterActive = true;
	}
	m_impl->softActive = (fx.softParticles || fx.litSmoke) && m_impl->ensureSoftLibrary() && m_impl->ensureNoise3D();
	m_impl->detailWanted = fx.surfaceDetail;
	m_impl->opaqueReady = false;
	m_impl->smokeInvValid = false;
	@autoreleasepool
	{
		if (!m_impl->ensurePostFXLibrary())
		{
			return false;
		}
	}
	m_impl->shadowSceneColor = sceneColor;
	m_impl->shadowSettings = params.settings;
	m_impl->shadowArmed = true;
	return true;
}

void MetalBackend::setWaterCapture(bool active)
{
	m_impl->waterCapture = active;
}

void MetalBackend::setParticleCapture(bool active)
{
	m_impl->particleCapture = active && m_impl->shadowArmed;
	if (m_impl->particleCapture && m_impl->softActive && !m_impl->softDepthReady)
	{
		m_impl->snapshotSoftDepth();
	}
	if (m_impl->particleCapture && m_impl->detailWanted && !m_impl->opaqueReady)
	{
		m_impl->snapshotOpaqueColor();
	}
	m_impl->hasLastPipelineKey = false; // particle draws pick a different shader variant
}

void MetalBackend::setSceneLighting(const SceneLightingSettings &settings)
{
	bool active = false;
	if ((settings.perPixelLighting || settings.materials || settings.relief || settings.closeupDetail || settings.groundHeightStrength > 0.0f) && m_impl->deviceReady)
	{
		active = m_impl->ensurePPLLibrary();
	}
	// Surface relief and close-up detail (the per-pixel path).
	{
		uint32_t surface = 0u;
		if (active && (settings.relief || settings.closeupDetail))
		{
			const uint32_t rk = settings.relief ? static_cast<uint32_t>(std::clamp(settings.reliefStrength, 0.0f, 2.5f) * 100.0f + 0.5f) : 0u;
			const uint32_t dk = settings.closeupDetail ? static_cast<uint32_t>(std::clamp(settings.closeupDetailStrength, 0.0f, 2.5f) * 100.0f + 0.5f) : 0u;
			surface = (rk > 0u ? 1u : 0u) | (dk > 0u ? 2u : 0u) | (rk << 8) | (dk << 16);
		}
		m_impl->groundValue = active ? static_cast<uint32_t>(std::clamp(settings.groundHeightStrength, 0.0f, 2.5f) * 100.0f + 0.5f) : 0u;
		const float sun[4] = { settings.sunToward[0], settings.sunToward[1], settings.sunToward[2], settings.sunDiffuse };
		const float amb[4] = { settings.sunAmbient, 0.0f, 0.0f, 0.0f };
		if (surface != m_impl->surfaceValue || std::memcmp(sun, m_impl->famSun, sizeof(sun)) != 0 ||
			std::memcmp(amb, m_impl->famAmb, sizeof(amb)) != 0)
		{
			m_impl->surfaceValue = surface;
			std::memcpy(m_impl->famSun, sun, sizeof(sun));
			std::memcpy(m_impl->famAmb, amb, sizeof(amb));
			m_impl->hasLastVertexBlock = false;
		}
	}
	uint32_t material = (active && settings.materials)
		? static_cast<uint32_t>(std::clamp(settings.materialStrength, 0.0f, 2.0f) * 1000.0f + 0.5f) : 0u;
	if (material != 0u)
	{
		// Rain-wet surfaces (in steps of 1/50, so a slowly drying scene rebinds rarely).
		const uint32_t wet = static_cast<uint32_t>(std::clamp(settings.wetness, 0.0f, 1.0f) * 50.0f + 0.5f) * 20u;
		material |= wet << 16;
	}
	m_impl->surfaceWanted = material != 0u && settings.surfaceReflections;
	if (material != m_impl->materialValue)
	{
		m_impl->materialValue = material;
		m_impl->hasLastVertexBlock = false;
	}
	if (active != m_impl->pplActive)
	{
		m_impl->pplActive = active;
		m_impl->hasLastVertexBlock = false;   // rebind uniforms (fragment stage too)
		m_impl->hasLastPipelineKey = false;
	}
}
bool MetalBackend::supportsPostFX() const
{
	return m_impl->deviceReady && !m_impl->postFXCompileFailed;
}

bool MetalBackend::supportsRayTracing() const
{
	return supportsPostFX() && m_impl->device.supportsRaytracing && m_impl->device.supportsRaytracingFromRender &&
		!(m_impl->rtChecked && !m_impl->rtAvailable);
}

bool MetalBackend::supportsHdrOutput() const
{
#ifdef __APPLE__
	return supportsPostFX();
#else
	return false; // (see queryEdr)
#endif
}

// Sign of the jitter MetalFX is told about, relative to the offset the 3D draws were given.
static const float kFxJitterSign = []() { const char *e = std::getenv("FAM_FX_JITTER_SIGN"); return (e && e[0] == '-') ? -1.0f : 1.0f; }();

bool MetalBackend::applyPostFX(
	RHI::TextureHandle sceneColor,
	const RHI::GfxRenderTargetBinding &output,
	const RHI::GfxPostFXParams &params)
{
	if (!m_impl->deviceReady || !m_impl->frameStarted || !m_impl->currentCommandBuffer)
	{
		return false;
	}
	// Profiler: CPU time of this call and what it had to work with.
	struct PerfScope
	{
		MetalBackend::Impl *impl;
		std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();
		~PerfScope()
		{
			impl->perfFrame.cpuPostFXMs += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
		}
	} perfScope{ m_impl.get() };
	// Whatever happens below, the scene texture gets the backing next frame needs.
	struct BackingScope
	{
		MetalBackend::Impl *impl;
		RHI::TextureHandle handle;
		~BackingScope() { impl->updateSceneBacking(handle); }
	} backingScope{ m_impl.get(), sceneColor };
	m_impl->perfFrame.casters = static_cast<uint32_t>(m_impl->shadowCasters.size());
	m_impl->perfFrame.waterDraws = static_cast<uint32_t>(m_impl->waterDraws.size());
	m_impl->perfFrame.lights = params.settings.dynamicLights ? params.settings.lightCount : 0u;
	m_impl->perfSettings = params.settings;
	m_impl->perfHaveSettings = true;
	// The 3D scene is complete: whatever is drawn from here on (UI) is not jittered.
	const bool sceneWasJittered = m_impl->jitterActive;
	m_impl->jitterActive = false;
	m_impl->hasLastVertexBlock = false;
	@autoreleasepool
	{
		if (!m_impl->ensurePostFXLibrary())
		{
			return false;
		}
		const auto sceneIt = m_impl->textures.find(sceneColor);
		if (sceneIt == m_impl->textures.end() || !sceneIt->second.texture)
		{
			return false;
		}
		id<MTLTexture> scene = sceneIt->second.texture;
		const uint32_t width = static_cast<uint32_t>(scene.width);
		const uint32_t height = static_cast<uint32_t>(scene.height);
		if (!m_impl->ensurePostFXTargets(width, height))
		{
			return false;
		}

		const PostFXSettings &s = params.settings;
		// The camera the 3D scene was drawn with, recorded from its own draws. The projection
		// last set before this pass is whatever the game drew with last (a move marker, the
		// placement outline, the 3D cursor, a 2D overlay): using it flattened or hazed the frame
		// whenever one of those was on screen, and made temporal history jump.
		const bool sceneCamKnown = m_impl->shadowArmed && m_impl->shadowSceneColor == sceneColor && m_impl->shadowCamValid;
		const float *m = sceneCamKnown ? m_impl->shadowCamProj : params.projection; // D3D row-major: _11=m[0] _22=m[5] _31=m[8] _32=m[9] _33=m[10] _34=m[11] _43=m[14] _44=m[15]

		id<MTLTexture> depth = nil;
		const auto depthIt = m_impl->sceneDepthForColor.find(sceneColor);
		if (depthIt != m_impl->sceneDepthForColor.end())
		{
			depth = depthIt->second;
		}
		const bool perspective = std::fabs(m[11]) > 0.5f && std::fabs(m[0]) > 1e-6f && std::fabs(m[5]) > 1e-6f;
		const bool doAO = s.ambientOcclusion && depth && (depth.usage & MTLTextureUsageShaderRead) && perspective &&
			depth.width >= width && depth.height >= height;
		const bool doBloom = s.bloom;
		// Upscaling: the scene was drawn smaller than the screen; MetalFX rebuilds full resolution
		// (and does the anti-aliasing). Without a usable depth it falls back to a plain resize.
		const bool toScreen = (output.colorTexture == RHI::kInvalidTexture);
		// GeneralsX @bugfix Jarrod Strachan 23/12/2026 Upscale into an intermediate picture as well.
		// Where the chosen resolution is not the display's own shape, the game draws into one and
		// copies that to the screen; upscaling used to be left out there and the image was stretched.
		uint32_t outPixW = m_impl->drawablePixW ? m_impl->drawablePixW : m_impl->swapchain.width;
		uint32_t outPixH = m_impl->drawablePixH ? m_impl->drawablePixH : m_impl->swapchain.height;
		uint32_t outWidth = m_impl->swapchain.width;
		if (!toScreen)
		{
			const auto outIt = m_impl->textures.find(output.colorTexture);
			id<MTLTexture> outTex = (outIt != m_impl->textures.end()) ? outIt->second.texture : nil;
			outPixW = outTex ? (std::max)(1u, static_cast<uint32_t>(outTex.width) >> output.colorMipLevel) : 0u;
			outPixH = outTex ? (std::max)(1u, static_cast<uint32_t>(outTex.height) >> output.colorMipLevel) : 0u;
			outWidth = outPixW;
		}
		const bool sceneScaled = s.renderScale < 0.999f && outWidth > width + 1u;
		const bool depthUsable = depth && (depth.usage & MTLTextureUsageShaderRead) && depth.width >= width && depth.height >= height;
		const bool doTAA = s.temporalAA && !sceneScaled && depthUsable;
		const bool doBlurFX = (s.depthOfField || s.motionBlur) && depthUsable && perspective;
		const bool shaken = sceneCamKnown && (s.pictureShift[0] != 0.0f || s.pictureShift[1] != 0.0f);
		const bool needFinal = s.antiAliasing || s.sharpen || doTAA || sceneScaled || doBlurFX || shaken;
		// HDR: the composite may go above SDR white, up to a share of the display's headroom.
		bool hdrNow = s.hdrOutput && m_impl->hdrLayerActive;
		if (!toScreen)
		{
			m_impl->endActiveEncoder();
			hdrNow = m_impl->updateOutputBacking(output.colorTexture, hdrNow);
		}
		const float hdrPeak = hdrNow
			? 1.0f + ((std::min)(m_impl->edrHeadroom, 16.0f) - 1.0f) * std::clamp(0.5f * s.hdrStrength, 0.0f, 1.0f)
			: 1.0f;
		// Noise patterns of the ray-traced / sampled effects move every frame under TAA,
		// which then averages them out; without TAA they stay put (no flicker).
		const float noiseFrame = (doTAA && sceneWasJittered) ? static_cast<float>(m_impl->taaFrame % 64u) : 0.0f;

		// Sun shadows and ray tracing need this frame's recorded casters and the scene depth.
		const bool haveCasters = m_impl->shadowArmed && m_impl->shadowSceneColor == sceneColor &&
			m_impl->shadowCamValid && !m_impl->shadowCasters.empty();
		const bool depthReadable = depth && (depth.usage & MTLTextureUsageShaderRead) && depth.width >= width && depth.height >= height;

		// Scene camera (recorded from this frame's 3D draws).
		float camViewProj[16] = {};
		float rtInvViewProj[16] = {};
		const bool haveCamera = m_impl->shadowArmed && m_impl->shadowSceneColor == sceneColor && m_impl->shadowCamValid &&
			depthReadable && perspective;
		bool cameraOK = false;
		if (haveCamera)
		{
			famMatMul(m_impl->shadowCamView, m_impl->shadowCamProj, camViewProj);
			cameraOK = famMatInverse(camViewProj, rtInvViewProj);
		}
		const bool doLights = s.dynamicLights && s.lightCount > 0u && cameraOK;
		const bool doReflect = s.waterReflections && !m_impl->waterDraws.empty() && cameraOK;

		// Ray tracing replaces the shadow map and SSAO for the effects that are on, and adds
		// light shadows and traced reflections.
		const bool wantGI = s.globalIllumination > 0u;
		bool useRT = haveCasters && cameraOK &&
			((s.rayTracing > 0u && (s.sunShadows || doAO || doLights || doReflect)) || wantGI ||
			 (s.rayTracing > 0u && s.lightShafts)) &&
			m_impl->ensureRayTracing() && m_impl->ensureRTTargets(width, height);

		m_impl->endActiveEncoder();
		m_impl->pendingReopenTarget = false;

		const auto accelStart = std::chrono::steady_clock::now();
		id<MTLAccelerationStructure> rtAccel = useRT ? m_impl->buildRayTracingAccel(s) : nil;
		m_impl->perfFrame.cpuAccelMs += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - accelStart).count();
		useRT = useRT && rtAccel;
		const bool rtShadow = useRT && s.rayTracing > 0u && s.sunShadows;
		const bool rtAO = useRT && s.rayTracing > 0u && doAO;

		const uint32_t shadowSize = (s.shadowQuality == PostFXQuality::Low) ? 2048u : (s.shadowQuality == PostFXQuality::High ? 4096u : 3072u);
		FamSunFit sunFit = {};
		const bool doShadow = s.sunShadows && !rtShadow && haveCasters && depthReadable &&
			famFitSunShadow(m_impl->shadowCamView, m_impl->shadowCamProj, s.sunDirection, shadowSize, sunFit);

		if (doShadow && !m_impl->renderShadowMap(shadowSize, sunFit.lightViewProj))
		{
			m_impl->shadowCasters.clear();
			m_impl->shadowArmed = false;
			return false;
		}
		if (haveCasters && cameraOK && (doTAA || sceneScaled))
		{
			m_impl->findMovedCasters();
		}
		else
		{
			m_impl->motionPrev.clear();
			m_impl->shapePrev.clear();
			m_impl->motionDraws.clear();
		}
		m_impl->shadowCasters.clear();
		m_impl->shadowArmed = false;

		const uint32_t rippleCount = s.worldReactions ? (std::min)(s.rippleCount, kMaxPostFXRipples) : 0u;
		const bool doWater = (s.waterDetail || rippleCount > 0u) && !m_impl->waterDraws.empty() && cameraOK;
		const bool haveWater = !m_impl->waterDraws.empty() && cameraOK && depthReadable;
		const bool sceneFXTargets = (doLights || haveWater) &&
			m_impl->ensureSceneFXTargets(width, height, doLights, haveWater);
		const bool lightsOn = doLights && sceneFXTargets;
		// The water's depth must land on exactly the pixels the game drew it on: the same half-pixel
		// offset and TAA jitter as the scene's own draws. Without them the shallows, where the
		// water surface and the sand are nearly the same depth, flipped between "water" and
		// "beach" from frame to frame (flickering foam, darkening and colour).
		float waterViewProj[16];
		std::memcpy(waterViewProj, camViewProj, sizeof(waterViewProj));
		{
			const float jx = sceneWasJittered ? m_impl->jitter[0] : 0.0f;
			const float jy = sceneWasJittered ? m_impl->jitter[1] : 0.0f;
			const float kx = (1.0f + 2.0f * jx) / static_cast<float>(width);
			const float ky = (1.0f + 2.0f * jy) / static_cast<float>(height);
			for (int r = 0; r < 4; ++r)
			{
				waterViewProj[r * 4 + 0] += kx * waterViewProj[r * 4 + 3];
				waterViewProj[r * 4 + 1] -= ky * waterViewProj[r * 4 + 3];
			}
		}
		// GeneralsX @bugfix Jarrod Strachan 26/12/2026 From a pixel back to the place that is seen in it: with the same offset and
		// jitter. Without them that place was up to a pixel off, and at low resolutions under the ground, which then flickered dark.
		float seenInvViewProj[16];
		if (!cameraOK || !famMatInverse(waterViewProj, seenInvViewProj))
		{
			std::memcpy(seenInvViewProj, rtInvViewProj, sizeof(seenInvViewProj));
		}
		const bool waterDepthOK = haveWater && sceneFXTargets && m_impl->renderWaterDepth(waterViewProj);
		// Effects that light, shadow or hide things work on the visible surface: the water where
		// there is water (the scene depth there is the sea bed under the see-through water).
		// Ground detail goes into the scene itself, before anything reads it (the water depth only
		// tells it where the ground is under water).
		if (s.groundDetail && s.heightField && cameraOK && depthReadable)
		{
			Metal::PFXGrassUniforms gu = {};
			std::memcpy(gu.viewProj, camViewProj, sizeof(gu.viewProj));
			{
				// The scene's own half-pixel offset and jitter, so the grass lands on its pixels.
				const float jx = sceneWasJittered ? m_impl->jitter[0] : 0.0f;
				const float jy = sceneWasJittered ? m_impl->jitter[1] : 0.0f;
				const float kx = (1.0f + 2.0f * jx) / static_cast<float>(width);
				const float ky = (1.0f + 2.0f * jy) / static_cast<float>(height);
				for (int r = 0; r < 4; ++r)
				{
					gu.viewProj[r * 4 + 0] += kx * gu.viewProj[r * 4 + 3];
					gu.viewProj[r * 4 + 1] -= ky * gu.viewProj[r * 4 + 3];
				}
			}
			std::memcpy(gu.invViewProj, rtInvViewProj, sizeof(gu.invViewProj));
			gu.camPos[0] = m_impl->shadowCamPos[0]; gu.camPos[1] = m_impl->shadowCamPos[1]; gu.camPos[2] = m_impl->shadowCamPos[2];
			gu.camPos[3] = s.timeSeconds;
			gu.wind[0] = s.windVelocity[0]; gu.wind[1] = s.windVelocity[1];
			gu.wind[2] = s.groundDetailStrength;
			for (int c = 0; c < 3; ++c)
				gu.light[c] = s.groundLight[c];
			gu.field[3] = s.groundDetailStrength;
			gu.texel[3] = waterDepthOK ? 1.0f : 0.0f; // no grass where water covers the ground
			m_impl->renderGroundDetail(scene, depth, waterDepthOK ? m_impl->waterDepth : depth, s, gu, rtInvViewProj);
		}

		const bool surfaceOK = waterDepthOK && m_impl->renderSurfaceDepth(depth, width, height);
		id<MTLTexture> fxDepth = surfaceOK ? m_impl->surfaceDepth : depth;
		id<MTLTexture> waterMaskInput = surfaceOK ? m_impl->waterMask : nil;
		const bool reflectOn = doReflect && waterDepthOK;
		const bool waterOn = doWater && waterDepthOK && m_impl->ensureTex(m_impl->postFXWater, MTLPixelFormatRGBA16Float, width, height);
		m_impl->waterDraws.clear();
		const bool heatMaskOn = (s.heatDistortion || s.fireGlow) && !m_impl->heatDraws.empty() && depthReadable &&
			m_impl->renderHeatMask(width, height, depth, s.softParticles ? 1.0f / (6.0f * (std::max)(s.softParticleStrength, 0.05f)) : 0.0f);
		const bool heatOn = heatMaskOn && s.heatDistortion;
		const bool glowOn = heatMaskOn && s.fireGlow;
		m_impl->heatDraws.clear();

		Metal::PFXUniforms u = {};
		u.texel[0] = 1.0f / static_cast<float>(width);
		u.texel[1] = 1.0f / static_cast<float>(height);
		u.depthScale[0] = depth ? static_cast<float>(width) / static_cast<float>(depth.width) : 1.0f;
		u.depthScale[1] = depth ? static_cast<float>(height) / static_cast<float>(depth.height) : 1.0f;
		u.proj[0] = m[0];
		u.proj[1] = m[5];
		u.proj[2] = m[8];
		u.proj[3] = m[9];
		u.depthParams[0] = m[10];
		u.depthParams[1] = m[14];
		u.depthParams[2] = m[11];
		u.depthParams[3] = m[15];
		u.aoRadius = s.aoRadius;
		u.aoIntensity = s.aoIntensity;
		u.aoSamples = (s.aoQuality == PostFXQuality::Low) ? 8 : (s.aoQuality == PostFXQuality::High ? 24 : 14);
		u.bloomThreshold = s.bloomThreshold;
		// The upsample chain adds every level together: average them so intensity means
		// "this share of the over-threshold light", independent of the number of levels.
		u.bloomIntensity = s.bloomIntensity / static_cast<float>(m_impl->postFXBloom.size());
		u.exposure = s.exposure;
		u.contrast = s.contrast;
		u.saturation = s.saturation;
		u.warmth = s.warmth;
		u.vignette = s.vignetteStrength;
		u.sharpen = s.sharpenAmount;
		u.misc[0] = s.timeSeconds;
		u.misc[1] = 4.0f * s.heatStrength * static_cast<float>(height) / 1080.0f; // heat shimmer, in pixels at full strength
		u.misc[2] = 1.3f * s.bounceStrength;                                       // bounce + sky light strength
		u.fx[0] = s.dynamicLightStrength;
		u.fx[1] = s.reflectionStrength;
		u.fx[2] = hdrPeak;
		u.misc[3] = noiseFrame;
		u.blur[3] = s.fireGlow ? 1.4f * s.fireGlowStrength : 0.0f;
		u.flags = (doAO ? Metal::PFX_FLAG_AO : 0) | (doBloom ? Metal::PFX_FLAG_BLOOM : 0) |
			(s.filmic ? Metal::PFX_FLAG_FILMIC : 0) | (s.colourGrading ? Metal::PFX_FLAG_GRADE : 0) |
			(s.vignette ? Metal::PFX_FLAG_VIGNETTE : 0) |
			((s.antiAliasing && !doTAA && !sceneScaled) ? Metal::PFX_FLAG_FXAA : 0) | (s.sharpen ? Metal::PFX_FLAG_SHARPEN : 0) |
			(hdrNow ? Metal::PFX_FLAG_HDR : 0) |
			(heatOn ? Metal::PFX_FLAG_HEAT : 0) | (glowOn ? Metal::PFX_FLAG_GLOW : 0) |
			((doShadow || rtShadow) ? Metal::PFX_FLAG_SHADOW : 0) |
			(lightsOn ? Metal::PFX_FLAG_LIGHTS : 0) | (reflectOn ? Metal::PFX_FLAG_REFLECT : 0) |
			(waterMaskInput ? Metal::PFX_FLAG_WATERMASK : 0);

		id<MTLSamplerState> linear = m_impl->postFXLinear;
		bool ok = true;

		// 0. Sun shadows: which pixels can see the sun.
		if (doShadow)
		{
			Metal::PFXShadowUniforms su = {};
			std::memcpy(su.invViewProj, sunFit.invViewProj, sizeof(su.invViewProj));
			std::memcpy(su.lightViewProj, sunFit.lightViewProj, sizeof(su.lightViewProj));
			const FamVec3 toSun = famNormalize({ -s.sunDirection[0], -s.sunDirection[1], -s.sunDirection[2] });
			su.toSun[0] = toSun.x; su.toSun[1] = toSun.y; su.toSun[2] = toSun.z;
			su.camPos[0] = sunFit.camPos[0]; su.camPos[1] = sunFit.camPos[1]; su.camPos[2] = sunFit.camPos[2];
			su.params[0] = 1.0f / static_cast<float>(shadowSize);
			su.params[1] = sunFit.texelWorld * 1.5f;
			su.params[2] = (sunFit.texelWorld * 0.75f) / sunFit.depthRange;
			su.params[3] = (s.shadowQuality == PostFXQuality::Low) ? 1.5f : (s.shadowQuality == PostFXQuality::High ? 2.5f : 2.0f);
			su.light[0] = s.sunDiffuseLuma;
			su.light[1] = s.sunAmbientLuma;
			su.light[2] = s.shadowIntensity;
			su.light[3] = (s.shadowQuality == PostFXQuality::Low) ? 6.0f : (s.shadowQuality == PostFXQuality::High ? 24.0f : 12.0f);
			su.depthScale[0] = u.depthScale[0];
			su.depthScale[1] = u.depthScale[1];
			if (!m_impl->runShadowResolve(fxDepth, su))
			{
				return false;
			}
		}

		// 0b. Ray-traced sun shadows / AO, then a wide depth-aware blur turns the few rays
		//     per pixel into smooth soft shadows.
		if (rtShadow || rtAO)
		{
			const uint32_t level = (std::min)(s.rayTracing, 3u);
			Metal::PFXRTUniforms ru = {};
			std::memcpy(ru.invViewProj, seenInvViewProj, sizeof(ru.invViewProj));
			const FamVec3 toSun = famNormalize({ -s.sunDirection[0], -s.sunDirection[1], -s.sunDirection[2] });
			ru.toSun[0] = toSun.x; ru.toSun[1] = toSun.y; ru.toSun[2] = toSun.z;
			ru.toSun[3] = 0.012f; // sun disc half-angle (tan), a little wider than the real sun for softer edges
			ru.camPos[0] = m_impl->shadowCamPos[0]; ru.camPos[1] = m_impl->shadowCamPos[1]; ru.camPos[2] = m_impl->shadowCamPos[2];
			ru.camPos[3] = 16.0f * s.aoRadius; // AO ray length in world units
			ru.light[0] = s.sunDiffuseLuma;
			ru.light[1] = s.sunAmbientLuma;
			ru.light[2] = s.shadowIntensity;
			ru.light[3] = s.aoIntensity;
			static const float kShadowRays[3] = { 1.0f, 2.0f, 4.0f };
			static const float kAORays[3] = { 2.0f, 4.0f, 8.0f };
			ru.counts[0] = kShadowRays[level - 1u];
			ru.counts[1] = kAORays[level - 1u];
			ru.counts[2] = rtShadow ? 1.0f : 0.0f;
			ru.counts[3] = rtAO ? 1.0f : 0.0f;
			ru.depthScale[0] = u.depthScale[0];
			ru.depthScale[1] = u.depthScale[1];
			ru.resScale = static_cast<float>(m_impl->rtResScale);
			ru.frame = noiseFrame;
			if (!m_impl->runRayTracePass(fxDepth, rtAccel, ru))
			{
				return false;
			}
			// Denoise at the traced resolution (texel steps are in traced pixels).
			auto blur2D = [&](std::array<id<MTLTexture>, 2> &tex, float step)
			{
				Metal::PFXUniforms b = u;
				b.texel[0] = 1.0f / static_cast<float>(tex[0].width);
				b.texel[1] = 1.0f / static_cast<float>(tex[0].height);
				b.dir[0] = step; b.dir[1] = 0.0f;
				bool r = m_impl->runPostFXPass(tex[1], false, "pfx_ao_blur_fs", { tex[0] }, linear, b);
				b.dir[0] = 0.0f; b.dir[1] = step;
				return r && m_impl->runPostFXPass(tex[0], false, "pfx_ao_blur_fs", { tex[1] }, linear, b);
			};
			const float firstStep = ((level >= 3u) ? 1.0f : 1.5f) / static_cast<float>(m_impl->rtResScale == 2u ? 1.5f : 1.0f);
			if (rtShadow)
			{
				// Penumbra-sized: only as soft as real sunlight makes it at that distance from the caster.
				Metal::PFXUniforms b = u;
				b.texel[0] = 1.0f / static_cast<float>(m_impl->rtLowShadow[0].width);
				b.texel[1] = 1.0f / static_cast<float>(m_impl->rtLowShadow[0].height);
				b.pad0[0] = ru.toSun[3];
				b.dir[0] = 1.0f; b.dir[1] = 0.0f;
				ok = ok && m_impl->runPostFXPass(m_impl->rtLowShadow[1], false, "pfx_rt_shadow_blur_fs", { m_impl->rtLowShadow[0] }, linear, b);
				b.dir[0] = 0.0f; b.dir[1] = 1.0f;
				ok = ok && m_impl->runPostFXPass(m_impl->rtLowShadow[0], false, "pfx_rt_shadow_blur_fs", { m_impl->rtLowShadow[1] }, linear, b);
			}
			if (rtAO)
			{
				ok = ok && blur2D(m_impl->rtLowAO, firstStep) && blur2D(m_impl->rtLowAO, firstStep * 2.0f);
			}
			ok = ok && m_impl->runRTUpsample(fxDepth, ru);
		}

		// 1. Ambient occlusion + two depth-aware blur passes.
		if (doAO && !rtAO)
		{
			ok = ok && m_impl->runPostFXPass(m_impl->postFXAO[0], false, "pfx_ao_fs", { fxDepth }, m_impl->postFXPoint, u);
			Metal::PFXUniforms blur = u;
			blur.dir[0] = 1.0f; blur.dir[1] = 0.0f;
			ok = ok && m_impl->runPostFXPass(m_impl->postFXAO[1], false, "pfx_ao_blur_fs", { m_impl->postFXAO[0] }, linear, blur);
			blur.dir[0] = 0.0f; blur.dir[1] = 1.0f;
			ok = ok && m_impl->runPostFXPass(m_impl->postFXAO[0], false, "pfx_ao_blur_fs", { m_impl->postFXAO[1] }, linear, blur);
		}

		// GeneralsX @feature Fire & Manoeuvre 23/12/2026
		// 1a. Natural light: the light of the sun and sky over the light the scene was drawn with.
		// (nothing kept this frame, as on the first one: the models drew the simple reflections themselves)
		const bool glossOn = s.surfaceReflections && s.surfaceReflectionStrength > 0.0f && cameraOK && m_impl->surfaceTarget &&
			m_impl->surfaceFrame == m_impl->currentFrameId && m_impl->surfaceTarget.width == width && m_impl->surfaceTarget.height == height;
		id<MTLTexture> relightInput = nil;
		id<MTLTexture> skyPicture = nil;
		NaturalLight natural;
		if (ok && s.naturalLight && cameraOK && s.naturalLightStrength > 0.0f &&
			m_impl->ensureTex(m_impl->relight, MTLPixelFormatRGBA16Float, width, height))
		{
			skyPicture = m_impl->skyPictureFor(s.sunHeight);
			natural = makeNaturalLight(s.mapLights, s.sunHeight, s.overcast, (std::max)(s.naturalLightStrength, 1.0f));
			Metal::PFXRelightUniforms r = {};
			std::memcpy(r.invViewProj, seenInvViewProj, sizeof(r.invViewProj));
			for (int c = 0; c < 3; ++c)
			{
				r.camPos[c] = m_impl->shadowCamPos[c];
				r.sunToward[c] = natural.toward[c];
				r.sunColor[c] = natural.sun[c];
				r.up[c] = natural.fill.up[c];
				r.down[c] = natural.fill.down[c];
				r.toward[c] = natural.fill.toward[c];
				r.away[c] = natural.fill.away[c];
				r.side[c] = natural.fill.side[c];
				r.mapAmbient[c] = s.mapLights.ambient[c];
			}
			const int mapCount = std::clamp(s.mapLights.count, 1, kMaxMapLights);
			for (int i = 0; i < mapCount; ++i)
				for (int c = 0; c < 3; ++c)
				{
					r.mapToward[i][c] = s.mapLights.toward[i][c];
					r.mapDiffuse[i][c] = s.mapLights.diffuse[i][c];
				}
			r.camPos[3] = (std::min)(s.naturalLightStrength, 1.0f);
			r.sunToward[3] = s.shadowIntensity;
			r.toward[3] = natural.azimuth[0];
			r.away[3] = natural.azimuth[1];
			r.mapAmbient[3] = static_cast<float>(mapCount);
			r.depthScale[0] = u.depthScale[0];
			r.depthScale[1] = u.depthScale[1];
			r.texel[0] = u.texel[0];
			r.texel[1] = u.texel[1];
			id<MTLTexture> shade = rtShadow ? m_impl->postFXRT[0] : (doShadow ? m_impl->postFXShadow : nil);
			r.have[0] = shade ? 1.0f : 0.0f;
			r.have[1] = doAO ? 1.0f : 0.0f;
			r.have[2] = waterMaskInput ? 1.0f : 0.0f;
			if (m_impl->ensureTex(m_impl->relightNormals, MTLPixelFormatRGBA8Snorm, width, height) &&
				m_impl->runCustomPass(m_impl->relightNormals, m_impl->sceneFXPipeline("pfx_relight_normal_fs", false, MTLPixelFormatRGBA8Snorm),
					{ fxDepth }, &r, sizeof(r), nil, "natural light") &&
				m_impl->runCustomPass(m_impl->relight, m_impl->sceneFXPipeline("pfx_relight_fs", false),
				{ m_impl->relightNormals, shade, doAO ? m_impl->postFXAO[0] : nil, waterMaskInput }, &r, sizeof(r), nil, "natural light"))
			{
				relightInput = m_impl->relight;
				u.flags |= Metal::PFX_FLAG_RELIGHT;
			}
		}

		// 1b. Sparks, embers, glowing debris and fireballs from recent explosions.
		id<MTLTexture> sparkInput = nil;
		const bool wantSparks = (s.sparks || s.fireballs || s.dustDebris || s.worldReactions) && s.explosionCount > 0u;
		const bool wantBeams = s.energyBeams && s.beamCount > 0u;
		if (ok && (wantSparks || wantBeams || s.puffCount > 0u) && cameraOK && depthUsable &&
			m_impl->ensureTex(m_impl->postFXSparks, MTLPixelFormatRGBA16Float, width, height))
		{
			Metal::PFXSparkUniforms sp = {};
			std::memcpy(sp.viewProj, camViewProj, sizeof(sp.viewProj));
			sp.camPos[0] = m_impl->shadowCamPos[0]; sp.camPos[1] = m_impl->shadowCamPos[1]; sp.camPos[2] = m_impl->shadowCamPos[2];
			const float *V = m_impl->shadowCamView;
			const FamVec3 right = famNormalize({ V[0], V[4], V[8] });
			const FamVec3 up = famNormalize({ V[1], V[5], V[9] });
			sp.camRight[0] = right.x; sp.camRight[1] = right.y; sp.camRight[2] = right.z;
			sp.camUp[0] = up.x; sp.camUp[1] = up.y; sp.camUp[2] = up.z;
			sp.params[0] = s.sparkStrength;
			sp.params[1] = s.fireballStrength;
			sp.params[2] = s.sparks ? 1.0f : 0.0f;
			sp.params[3] = s.fireballs ? 1.0f : 0.0f;
			sp.wind[0] = s.windVelocity[0]; sp.wind[1] = s.windVelocity[1];
			sp.depthParams[0] = m[10]; sp.depthParams[1] = m[14]; sp.depthParams[2] = m[11]; sp.depthParams[3] = m[15];
			sp.depthScale[0] = u.depthScale[0]; sp.depthScale[1] = u.depthScale[1];
			sp.texel[0] = 1.0f / static_cast<float>(width); sp.texel[1] = 1.0f / static_cast<float>(height);
			{
				const FamVec3 toSun = famNormalize({ -s.sunDirection[0], -s.sunDirection[1], -s.sunDirection[2] });
				sp.sun[0] = toSun.x; sp.sun[1] = toSun.y; sp.sun[2] = toSun.z; sp.sun[3] = s.sunDiffuseLuma;
				sp.sunColor[0] = s.sunColor[0]; sp.sunColor[1] = s.sunColor[1]; sp.sunColor[2] = s.sunColor[2];
				sp.sunColor[3] = s.sunAmbientLuma;
				sp.dirt[0] = s.dustDebris ? s.dustStrength : 0.0f;
				sp.dirt[1] = s.worldReactions ? s.worldReactionStrength : 0.0f; // spray from blasts in water
			}
			Metal::PFXExplosionGPU ex[kMaxPostFXExplosions] = {};
			const uint32_t n = wantSparks ? (std::min)(s.explosionCount, kMaxPostFXExplosions) : 0u;
			for (uint32_t i = 0u; i < n; ++i)
			{
				const PostFXExplosion &e = s.explosion[i];
				ex[i].posReach[0] = e.position[0]; ex[i].posReach[1] = e.position[1]; ex[i].posReach[2] = e.position[2];
				ex[i].posReach[3] = e.reach;
				ex[i].ageSeed[0] = e.age; ex[i].ageSeed[1] = e.seed; ex[i].ageSeed[2] = e.ground; ex[i].ageSeed[3] = e.dirt;
			}
			Metal::PFXBeamGPU bm[kMaxPostFXBeams] = {};
			const uint32_t bn = wantBeams ? (std::min)(s.beamCount, kMaxPostFXBeams) : 0u;
			for (uint32_t i = 0u; i < bn; ++i)
			{
				const PostFXBeam &b = s.beam[i];
				for (int c = 0; c < 3; ++c)
				{
					bm[i].startWidth[c] = b.start[c];
					bm[i].endArc[c] = b.end[c];
					bm[i].color[c] = b.color[c];
				}
				bm[i].startWidth[3] = b.width;
				bm[i].endArc[3] = b.arc;
				bm[i].color[3] = s.beamStrength;
				bm[i].misc[0] = b.seed;
				bm[i].misc[1] = s.timeSeconds;
			}
			Metal::PFXPuffGPU pf[kMaxPostFXPuffs] = {};
			const uint32_t pn = (std::min)(s.puffCount, kMaxPostFXPuffs);
			for (uint32_t i = 0u; i < pn; ++i)
			{
				const PostFXPuff &p = s.puff[i];
				std::memcpy(pf[i].posRadius, p.position, sizeof(p.position));
				pf[i].posRadius[3] = p.radius;
				pf[i].misc[0] = p.flame; pf[i].misc[1] = p.smoke; pf[i].misc[2] = p.seed; pf[i].misc[3] = p.age;
			}
			if ((n > 0u || bn > 0u || pn > 0u) && m_impl->renderSparks(fxDepth, sp, ex, n, bm, bn, pf, pn))
			{
				sparkInput = m_impl->postFXSparks;
				u.flags |= Metal::PFX_FLAG_SPARKS;
			}
		}

		// 1c. Volumetric smoke: explosion clouds and smoke columns, half resolution, then upsampled.
		id<MTLTexture> plumeInput = nil;
		if (ok && (s.volumetricSmoke || s.dustDebris || s.worldReactions || s.gasClouds) && s.plumeCount > 0u && cameraOK && depthUsable && m_impl->ensureNoise3D() &&
			m_impl->ensureTex(m_impl->plumeLow, MTLPixelFormatRGBA16Float, (width + 1u) / 2u, (height + 1u) / 2u) &&
			m_impl->ensureTex(m_impl->plumeTiles, MTLPixelFormatRG32Uint, ((width + 1u) / 2u + 15u) / 16u, ((height + 1u) / 2u + 15u) / 16u) &&
			m_impl->ensureTex(m_impl->plumeFull, MTLPixelFormatRGBA16Float, width, height))
		{
			// The game's smoke sprites are drawn over the volumetric smoke, not under it.
			id<MTLTexture> coverInput = (!m_impl->coverDraws.empty() && m_impl->renderCoverMask(width, height, depth)) ? m_impl->coverMask : nil;
			Metal::PFXPlumeUniforms pu = {};
			std::memcpy(pu.invViewProj, seenInvViewProj, sizeof(pu.invViewProj));
			pu.camPos[0] = m_impl->shadowCamPos[0]; pu.camPos[1] = m_impl->shadowCamPos[1]; pu.camPos[2] = m_impl->shadowCamPos[2];
			pu.camPos[3] = s.timeSeconds;
			const FamVec3 toSun = famNormalize({ -s.sunDirection[0], -s.sunDirection[1], -s.sunDirection[2] });
			pu.sun[0] = toSun.x; pu.sun[1] = toSun.y; pu.sun[2] = toSun.z; pu.sun[3] = s.sunDiffuseLuma;
			pu.sunColor[0] = s.sunColor[0]; pu.sunColor[1] = s.sunColor[1]; pu.sunColor[2] = s.sunColor[2];
			pu.sunColor[3] = s.sunAmbientLuma;
			pu.skyColor[0] = s.skyColor[0]; pu.skyColor[1] = s.skyColor[1]; pu.skyColor[2] = s.skyColor[2];
			pu.skyColor[3] = s.smokeStrength;
			pu.wind[0] = s.windVelocity[0]; pu.wind[1] = s.windVelocity[1];
			const uint32_t pc = (std::min)(s.plumeCount, kMaxPostFXPlumes);
			pu.wind[2] = static_cast<float>(pc);
			pu.wind[3] = 0.0f;
			pu.params[0] = 16.0f;
			pu.params[1] = 2.0f;
			pu.params[2] = noiseFrame;
			pu.params[3] = s.fireGlow ? (std::max)(s.fireGlowStrength, 0.25f) : 0.6f;
			pu.windOffset[0] = s.windOffset[0]; pu.windOffset[1] = s.windOffset[1];
			pu.depthScale[0] = u.depthScale[0]; pu.depthScale[1] = u.depthScale[1];
			pu.sceneSize[0] = static_cast<float>(width); pu.sceneSize[1] = static_cast<float>(height);
			for (uint32_t i = 0u; i < pc; ++i)
			{
				const PostFXPlume &pl = s.plume[i];
				float *o = pu.plumes + i * 12u;
				o[0] = pl.position[0]; o[1] = pl.position[1]; o[2] = pl.position[2]; o[3] = pl.radius;
				const bool column = pl.height > 0.0f && pl.nuclear == 0; // (that one has a life, not a drift)
				o[4] = pl.height; o[5] = pl.age; o[6] = column ? pl.drift[0] : pl.life; o[7] = pl.seed;
				o[8] = pl.heat; o[9] = pl.density; o[10] = pl.darkness; o[11] = column ? pl.drift[1] : pl.earth;
				if (pl.gas)
				{
					// (height -2: gas; its colour goes where life, heat and darkness would)
					pu.wind[3] = 1.0f;
					o[4] = -2.0f; o[8] = pl.color[0]; o[6] = pl.color[1]; o[10] = pl.color[2]; o[11] = 0.0f;
				}
			}
			famPlumeLights(s, pc, pu.plumeLight);
			for (uint32_t i = 0u; i < pc; ++i)
			{
				pu.plumeLight[i * 4u + 3u] = static_cast<float>(s.plume[i].nuclear);
			}
			famPlumeInfo(pu, pc);
			// GeneralsX @bugfix Jarrod Strachan 23/12/2026 Gas and ground fires lie on the ground, under units and buildings.
			id<MTLTexture> field = m_impl->uploadHeightField(s) ? m_impl->heightTex : nil;
			if (field)
			{
				pu.field[0] = s.heightFieldOrigin[0]; pu.field[1] = s.heightFieldOrigin[1];
				pu.field[2] = 1.0f / s.heightFieldSpacing;
				pu.field[3] = 1.0f;
			}
			if (m_impl->runCustomPass(m_impl->plumeTiles, m_impl->sceneFXPipeline("pfx_plume_tile_fs", false, MTLPixelFormatRG32Uint),
					{}, &pu, sizeof(pu), nil, "volumetric smoke") &&
				m_impl->runCustomPass(m_impl->plumeLow, m_impl->sceneFXPipeline("pfx_plume_fs", false),
					{ fxDepth, m_impl->noise3D, field, m_impl->plumeTiles }, &pu, sizeof(pu), nil, "volumetric smoke") &&
				m_impl->runCustomPass(m_impl->plumeFull, m_impl->sceneFXPipeline("pfx_plume_up_fs", false),
					{ fxDepth, m_impl->plumeLow, coverInput, field, m_impl->noise3D, m_impl->plumeTiles }, &pu, sizeof(pu), nil, "volumetric smoke, full size"))
			{
				plumeInput = m_impl->plumeFull;
				u.flags |= Metal::PFX_FLAG_PLUME;
			}
		}
		m_impl->coverDraws.clear();

		// 2. Bloom: bright pass to 1/2, downsample to 1/32, then additive upsample back to 1/2.
		if (ok && doBloom)
		{
			Metal::PFXUniforms b = u;
			ok = m_impl->runPostFXPass(m_impl->postFXBloom[0], false, "pfx_bright_fs", { scene }, linear, b);
			if (ok && sparkInput)
			{
				ok = m_impl->runPostFXPass(m_impl->postFXBloom[0], true, "pfx_spark_bloom_fs", { sparkInput }, linear, b);
			}
			if (ok && glowOn)
			{
				ok = m_impl->runPostFXPass(m_impl->postFXBloom[0], true, "pfx_glow_bloom_fs", { m_impl->heatMask }, linear, b);
			}
			if (ok && plumeInput)
			{
				ok = m_impl->runPostFXPass(m_impl->postFXBloom[0], true, "pfx_plume_bloom_fs", { m_impl->plumeLow }, linear, b);
			}
			for (size_t i = 1u; ok && i < m_impl->postFXBloom.size(); ++i)
			{
				id<MTLTexture> src = m_impl->postFXBloom[i - 1u];
				b.texel[0] = 1.0f / static_cast<float>(src.width);
				b.texel[1] = 1.0f / static_cast<float>(src.height);
				ok = m_impl->runPostFXPass(m_impl->postFXBloom[i], false, "pfx_down_fs", { src }, linear, b);
			}
			for (size_t i = m_impl->postFXBloom.size() - 1u; ok && i > 0u; --i)
			{
				id<MTLTexture> src = m_impl->postFXBloom[i];
				b.texel[0] = 1.0f / static_cast<float>(src.width);
				b.texel[1] = 1.0f / static_cast<float>(src.height);
				ok = m_impl->runPostFXPass(m_impl->postFXBloom[i - 1u], true, "pfx_up_fs", { src }, linear, b);
			}
		}
		if (!ok)
		{
			return false;
		}

		// 2b. Dynamic lights and water reflections.
		std::vector<Metal::PFXLightGPU> sceneLights; // (puddles mirror them)
		if (ok && (lightsOn || reflectOn || waterOn))
		{
			Metal::PFXSceneUniforms su = {};
			std::memcpy(su.viewProj, waterViewProj, sizeof(su.viewProj));
			std::memcpy(su.invViewProj, seenInvViewProj, sizeof(su.invViewProj));
			su.camPos[0] = m_impl->shadowCamPos[0]; su.camPos[1] = m_impl->shadowCamPos[1]; su.camPos[2] = m_impl->shadowCamPos[2];
			su.camPos[3] = s.timeSeconds;
			const FamVec3 toSun = famNormalize({ -s.sunDirection[0], -s.sunDirection[1], -s.sunDirection[2] });
			su.sun[0] = toSun.x; su.sun[1] = toSun.y; su.sun[2] = toSun.z;
			su.sun[3] = s.sunDiffuseLuma;
			const uint32_t lightCount = (std::min)(s.lightCount, kMaxPostFXLights);
			su.params[0] = s.sunAmbientLuma;
			su.params[1] = static_cast<float>(lightCount);
			su.params[2] = 0.85f; // reflection strength
			su.params[3] = useRT ? 1.0f : 0.0f;
			famSkyUniforms(s, su.sky, su.sky2);
			su.depthScale[0] = u.depthScale[0];
			su.depthScale[1] = u.depthScale[1];
			su.texel[0] = u.texel[0];
			su.texel[1] = u.texel[1];
			id<MTLAccelerationStructure> accel = useRT ? rtAccel : nil;
			if (lightsOn)
			{
				Metal::PFXLightGPU gpuLights[kMaxPostFXLights] = {};
				// Strongest lights first: the shader gives shadow rays to the first ones that reach a pixel.
				uint32_t order[kMaxPostFXLights];
				for (uint32_t i = 0u; i < lightCount; ++i)
				{
					order[i] = i;
				}
				// (Lasting lights before flashes, by strength without their flicker: an order that
				// changed with the flicker switched shadows on and off.)
				auto strength = [&](uint32_t i) {
					const PostFXLight &L = s.lights[i];
					if (L.steadyStrength > 0.0f)
						return L.steadyStrength + (L.lasting ? 1.0e6f : 0.0f);
					return (0.2126f * L.color[0] + 0.7152f * L.color[1] + 0.0722f * L.color[2]) * L.outerRadius;
				};
				std::sort(order, order + lightCount, [&](uint32_t a, uint32_t b) {
					const float sa = strength(a), sb = strength(b);
					return (sa != sb) ? sa > sb : a < b;
				});
				static_assert(sizeof(gpuLights) <= 4096u, "setFragmentBytes takes at most 4 KB");
				for (uint32_t i = 0u; i < lightCount; ++i)
				{
					const PostFXLight &L = s.lights[order[i]];
					gpuLights[i].posInner[0] = L.position[0]; gpuLights[i].posInner[1] = L.position[1];
					gpuLights[i].posInner[2] = L.position[2]; gpuLights[i].posInner[3] = L.innerRadius;
					gpuLights[i].colorOuter[0] = L.color[0]; gpuLights[i].colorOuter[1] = L.color[1];
					gpuLights[i].colorOuter[2] = L.color[2]; gpuLights[i].colorOuter[3] = L.outerRadius;
					gpuLights[i].spot[0] = L.direction[0]; gpuLights[i].spot[1] = L.direction[1];
					gpuLights[i].spot[2] = L.direction[2]; gpuLights[i].spot[3] = L.spotCos;
					if (L.spotCos <= 0.0f)
					{
						gpuLights[i].spot[0] = L.sourceRadius;
						gpuLights[i].spot[1] = L.lasting ? 0.0f : 1.0f;
					}
				}
				sceneLights.assign(gpuLights, gpuLights + lightCount);
				id<MTLTexture> const tiles = lightCount ? m_impl->runNearTiles(m_impl->lightTiles, su, sceneLights, width, height, "dynamic lights") : nil;
				ok = (tiles || lightCount == 0u) &&
					m_impl->runSceneFXPass(m_impl->postFXLights, "pfx_lights_fs", { fxDepth, tiles }, su, gpuLights, lightCount, accel);
				// The edges of soft shadows are dithered: smooth them (only while such a light burns).
				bool softLight = false;
				for (uint32_t i = 0u; i < lightCount && !softLight; ++i)
					softLight = gpuLights[i].spot[3] <= 0.0f && gpuLights[i].spot[0] >= 1.0f;
				if (ok && accel && softLight)
				{
					id<MTLTexture> from = m_impl->postFXLights;
					if (!m_impl->postFXLightsSoft || m_impl->postFXLightsSoft.width != from.width || m_impl->postFXLightsSoft.height != from.height)
						m_impl->postFXLightsSoft = m_impl->makePostFXTexture(MTLPixelFormatRGBA16Float, static_cast<uint32_t>(from.width), static_cast<uint32_t>(from.height));
					if (m_impl->postFXLightsSoft &&
						m_impl->runSceneFXPass(m_impl->postFXLightsSoft, "pfx_lights_soften_fs", { fxDepth, from }, su, nullptr, 0u, nil))
						std::swap(m_impl->postFXLights, m_impl->postFXLightsSoft);
				}
			}
			if (ok && reflectOn)
			{
				ok = m_impl->runSceneFXPass(m_impl->postFXReflect, "pfx_reflect_fs", { scene, depth, m_impl->waterDepth, skyPicture }, su, nullptr, 0u, accel);
			}
			if (ok && waterOn)
			{
				Metal::PFXSceneUniforms wu = su;
				wu.params[2] = s.waterDetail ? s.waterDetailStrength : 0.0f;
				// Splashes and wakes (buffer 3): xyz on the water, w age | size, strength, kind, life.
				wu.weather[3] = static_cast<float>(rippleCount);
				wu.wind[3] = s.worldReactionStrength;
				Metal::PFXLightGPU rippleGPU[kMaxPostFXRipples] = {};
				for (uint32_t i = 0u; i < rippleCount; ++i)
				{
					const PostFXRipple &r = s.ripple[i];
					rippleGPU[i].posInner[0] = r.position[0]; rippleGPU[i].posInner[1] = r.position[1];
					rippleGPU[i].posInner[2] = r.position[2]; rippleGPU[i].posInner[3] = r.age;
					rippleGPU[i].colorOuter[0] = r.size; rippleGPU[i].colorOuter[1] = r.strength;
					rippleGPU[i].colorOuter[2] = r.kind; rippleGPU[i].colorOuter[3] = r.life;
				}
				ok = m_impl->runSceneFXPass(m_impl->postFXWater, "pfx_water_fs", { scene, depth, m_impl->waterDepth }, wu,
					rippleCount ? rippleGPU : nullptr, rippleCount, nil, false);
			}
			if (!ok)
			{
				return false;
			}
		}

		id<MTLTexture> aoInput = doAO ? m_impl->postFXAO[0] : nil;
		id<MTLTexture> lightsInput = lightsOn ? m_impl->postFXLights : nil;
		id<MTLTexture> reflectInput = reflectOn ? m_impl->postFXReflect : nil;
		id<MTLTexture> bloomInput = doBloom ? m_impl->postFXBloom[0] : nil;
		id<MTLTexture> shadowInput = rtShadow ? m_impl->postFXRT[0] : (doShadow ? m_impl->postFXShadow : nil);

		// 2c. Bounce light, light shafts and distance haze share one set of uniforms.
		Metal::PFXAtmosUniforms au = {};
		std::memcpy(au.viewProj, waterViewProj, sizeof(au.viewProj));
		std::memcpy(au.invViewProj, seenInvViewProj, sizeof(au.invViewProj));
		if (doShadow)
		{
			std::memcpy(au.lightViewProj, sunFit.lightViewProj, sizeof(au.lightViewProj));
		}
		au.camPos[0] = m_impl->shadowCamPos[0]; au.camPos[1] = m_impl->shadowCamPos[1]; au.camPos[2] = m_impl->shadowCamPos[2];
		au.camPos[3] = noiseFrame;
		{
			const FamVec3 toSun = famNormalize({ -s.sunDirection[0], -s.sunDirection[1], -s.sunDirection[2] });
			au.sun[0] = toSun.x; au.sun[1] = toSun.y; au.sun[2] = toSun.z; au.sun[3] = s.sunDiffuseLuma;
		}
		au.params[2] = s.sunAmbientLuma;
		au.depthScale[0] = u.depthScale[0];
		au.depthScale[1] = u.depthScale[1];
		au.sceneSize[0] = static_cast<float>(width);
		au.sceneSize[1] = static_cast<float>(height);

		id<MTLTexture> giInput = nil;
		if (ok && useRT && wantGI && cameraOK)
		{
			// Same reduced resolution as the ray-traced shadows; a few rays, denoised, then upsampled.
			static const float kGIRays[3] = { 1.0f, 2.0f, 4.0f };
			static const float kGIRange[3] = { 60.0f, 100.0f, 140.0f };
			const uint32_t gl = (std::min)(s.globalIllumination, 3u) - 1u;
			const uint32_t scale = m_impl->rtResScale;
			const uint32_t lw = (width + scale - 1u) / scale, lh = (height + scale - 1u) / scale;
			std::swap(m_impl->giFull, m_impl->giHist); // last frame's result becomes the history
			const bool histSize = m_impl->giHist && m_impl->giHist.width == width && m_impl->giHist.height == height;
			if (m_impl->ensureTex(m_impl->giLow[0], MTLPixelFormatRGBA16Float, lw, lh) &&
				m_impl->ensureTex(m_impl->giLow[1], MTLPixelFormatRGBA16Float, lw, lh) &&
				m_impl->ensureTex(m_impl->giFull, MTLPixelFormatRGBA16Float, width, height) &&
				m_impl->ensureTex(m_impl->giHist, MTLPixelFormatRGBA16Float, width, height))
			{
				Metal::PFXAtmosUniforms gu = au;
				gu.params[0] = kGIRays[gl];
				gu.params[1] = kGIRange[gl];
				gu.params[3] = static_cast<float>(scale);
				gu.extra[0] = relightInput ? 2.0f : (shadowInput ? 1.0f : 0.0f);
				gu.extra[3] = doAO ? 16.0f * s.aoRadius : 0.0f;   // the ambient occlusion covers this close range
				const bool histOK = histSize && m_impl->giHistValid && m_impl->prevViewProjValid;
				if (histOK)
				{
					famMatMul(rtInvViewProj, m_impl->prevViewProj, gu.reproj);
				}
				gu.history[0] = histOK ? 1.0f : 0.0f;
				gu.history[1] = 0.82f;                               // share of the accumulated history kept
				gu.history[2] = histOK ? 0.6f : 0.0f;                // multi-bounce
				gu.history[3] = 1.0f;                                // directional sky light and its occlusion
				ok = m_impl->runCustomPass(m_impl->giLow[0], m_impl->sceneFXPipeline("pfx_gi_fs", true),
					{ fxDepth, scene, relightInput ? relightInput : shadowInput, m_impl->giHist }, &gu, sizeof(gu), rtAccel, "bounce light (ray traced)");
				for (int pass = 0; ok && pass < 2; ++pass)
				{
					Metal::PFXUniforms b = u;
					b.texel[0] = 1.0f / static_cast<float>(lw);
					b.texel[1] = 1.0f / static_cast<float>(lh);
					const float step = (pass == 0) ? 1.0f : 2.5f;
					b.dir[0] = step; b.dir[1] = 0.0f;
					ok = m_impl->runPostFXPass(m_impl->giLow[1], false, "pfx_gi_blur_fs", { m_impl->giLow[0] }, linear, b);
					b.dir[0] = 0.0f; b.dir[1] = step;
					ok = ok && m_impl->runPostFXPass(m_impl->giLow[0], false, "pfx_gi_blur_fs", { m_impl->giLow[1] }, linear, b);
				}
				ok = ok && m_impl->runCustomPass(m_impl->giFull, m_impl->sceneFXPipeline("pfx_gi_upsample_fs", true),
					{ fxDepth, m_impl->giLow[0], m_impl->giHist }, &gu, sizeof(gu), nil, "bounce light (ray traced)");
				giInput = ok ? m_impl->giFull : nil;
				m_impl->giHistValid = ok;
			}
		}

		if (!giInput)
		{
			m_impl->giHistValid = false;
		}

		// Light shafts: traced (or shadow-mapped) at a quarter of each dimension, blurred.
		bool shaftsOn = false;
		if (ok && s.lightShafts && cameraOK && (useRT || doShadow))
		{
			const uint32_t sw = (width + 3u) / 4u, sh = (height + 3u) / 4u;
			if (m_impl->ensureTex(m_impl->shaftsLow[0], MTLPixelFormatRG16Float, sw, sh) &&
				m_impl->ensureTex(m_impl->shaftsLow[1], MTLPixelFormatRG16Float, sw, sh))
			{
				Metal::PFXAtmosUniforms su2 = au;
				su2.params[0] = 8.0f;     // steps
				su2.params[1] = 160.0f;   // marched stretch of each view ray (world units)
				su2.params[3] = 4.0f;
				su2.extra[1] = doShadow ? (sunFit.texelWorld * 1.5f) / sunFit.depthRange : 0.0f;
				ok = m_impl->runCustomPass(m_impl->shaftsLow[0], useRT ? m_impl->sceneFXPipeline("pfx_shafts_fs", true, MTLPixelFormatRG16Float) :
					m_impl->postFXPipeline("pfx_shafts_fs", MTLPixelFormatRG16Float, MTLPixelFormatInvalid, 1u, false),
					{ fxDepth, doShadow ? m_impl->shadowMap : fxDepth }, &su2, sizeof(su2), useRT ? rtAccel : nil, "light shafts + haze");
				Metal::PFXUniforms b = u;
				b.texel[0] = 1.0f / static_cast<float>(sw);
				b.texel[1] = 1.0f / static_cast<float>(sh);
				b.dir[0] = 1.5f; b.dir[1] = 0.0f;
				ok = ok && m_impl->runPostFXPass(m_impl->shaftsLow[1], false, "pfx_ao_blur_fs", { m_impl->shaftsLow[0] }, linear, b);
				b.dir[0] = 0.0f; b.dir[1] = 1.5f;
				ok = ok && m_impl->runPostFXPass(m_impl->shaftsLow[0], false, "pfx_ao_blur_fs", { m_impl->shaftsLow[1] }, linear, b);
				shaftsOn = ok;
			}
		}

		id<MTLTexture> atmosInput = nil;
		if (ok && cameraOK && (s.atmosphericHaze || shaftsOn || s.dynamicSky) &&
			m_impl->ensureTex(m_impl->atmos, MTLPixelFormatRGBA16Float, width, height))
		{
			Metal::PFXAtmosUniforms a2 = au;
			for (int i = 0; i < 3; ++i)
			{
				a2.haze[i] = std::pow(s.hazeColor[i], 2.2f);
				a2.sunColor[i] = std::pow(s.sunColor[i], 2.2f) * s.sunDiffuseLuma;
			}
			if (relightInput)
			{
				// The air takes the colour of the sky at the horizon, as bright as before.
				const float share = 0.7f * (std::min)(s.naturalLightStrength, 1.0f) * (1.0f - 0.6f * s.overcast);
				const float was = 0.2126f * a2.haze[0] + 0.7152f * a2.haze[1] + 0.0722f * a2.haze[2];
				const float is = 0.2126f * natural.horizon[0] + 0.7152f * natural.horizon[1] + 0.0722f * natural.horizon[2];
				for (int i = 0; i < 3; ++i)
				{
					a2.haze[i] += (natural.horizon[i] * was / (std::max)(is, 1e-4f) - a2.haze[i]) * share;
				}
			}
			a2.haze[3] = s.atmosphericHaze ? 0.25f * s.hazeStrength : 0.0f;
			a2.sunColor[3] = shaftsOn ? 1.0f * s.lightShaftStrength : 0.0f;
			famSkyUniforms(s, a2.sky, a2.sky2);
			ok = m_impl->runCustomPass(m_impl->atmos, m_impl->sceneFXPipeline("pfx_atmos_fs", false),
				{ fxDepth, shaftsOn ? m_impl->shaftsLow[0] : nil, skyPicture }, &a2, sizeof(a2), nil, "light shafts + haze");
			atmosInput = ok ? m_impl->atmos : nil;
		}
		if (!ok)
		{
			return false;
		}
		u.flags |= (giInput ? Metal::PFX_FLAG_GI : 0) | (atmosInput ? Metal::PFX_FLAG_ATMOS : 0);
		id<MTLTexture> heatInput = heatMaskOn ? m_impl->heatMask : nil;
		id<MTLTexture> waterInput = waterOn ? m_impl->postFXWater : nil;
		u.flags |= waterInput ? Metal::PFX_FLAG_WATER : 0;

		// Surface reflections (metal, glass, paint, wet ground).
		id<MTLTexture> glossInput = nil;
		if (glossOn)
		{
			Metal::PFXSceneUniforms su = {};
			std::memcpy(su.viewProj, waterViewProj, sizeof(su.viewProj));
			std::memcpy(su.invViewProj, seenInvViewProj, sizeof(su.invViewProj));
			for (int c = 0; c < 3; ++c)
				su.camPos[c] = m_impl->shadowCamPos[c];
			su.camPos[3] = s.timeSeconds;
			const FamVec3 toSun = famNormalize({ -s.sunDirection[0], -s.sunDirection[1], -s.sunDirection[2] });
			su.sun[0] = toSun.x; su.sun[1] = toSun.y; su.sun[2] = toSun.z;
			su.sun[3] = s.sunDiffuseLuma;
			su.params[0] = s.sunAmbientLuma;
			su.params[1] = static_cast<float>(sceneLights.size());
			su.params[2] = s.surfaceReflectionStrength;
			su.depthScale[0] = u.depthScale[0]; su.depthScale[1] = u.depthScale[1];
			su.texel[0] = u.texel[0]; su.texel[1] = u.texel[1];
			su.weather[0] = relightInput ? 2.0f : (shadowInput ? 1.0f : 0.0f);
			su.weather[1] = s.wetness;
			su.weather[2] = waterMaskInput ? 1.0f : 0.0f;
			su.weather[3] = s.rain;
			if (m_impl->uploadHeightField(s))
			{
				su.field[0] = s.heightFieldOrigin[0]; su.field[1] = s.heightFieldOrigin[1];
				su.field[2] = 1.0f / s.heightFieldSpacing;
				su.field[3] = waterMaskInput ? 1.0f : 0.0f;
			}
			famSkyUniforms(s, su.sky, su.sky2);
			if (su.sky[0] <= 0.0f && skyPicture)
				su.sky[0] = 1.0f;
			if (m_impl->renderGloss(scene, fxDepth, relightInput ? relightInput : shadowInput, skyPicture, waterMaskInput,
				useRT ? rtAccel : nil, su, sceneLights, width, height))
			{
				glossInput = m_impl->gloss;
				u.flags |= Metal::PFX_FLAG_GLOSS;
			}
		}

		// Cloud shadows and wet ground.
		id<MTLTexture> weatherInput = nil;
		const uint32_t craterCount = s.craters ? (std::min)(s.craterCount, kMaxPostFXCraters) : 0u;
		if ((s.cloudShadows || s.wetness > 0.0f || s.rain > 0.0f || s.lightning > 0.0f || craterCount > 0u) && cameraOK &&
			m_impl->ensureTex(m_impl->postFXWeather, MTLPixelFormatRGBA16Float, width, height))
		{
			Metal::PFXSceneUniforms wu = {};
			std::memcpy(wu.viewProj, waterViewProj, sizeof(wu.viewProj));
			std::memcpy(wu.invViewProj, seenInvViewProj, sizeof(wu.invViewProj));
			wu.camPos[0] = m_impl->shadowCamPos[0]; wu.camPos[1] = m_impl->shadowCamPos[1]; wu.camPos[2] = m_impl->shadowCamPos[2];
			wu.camPos[3] = s.timeSeconds;
			const FamVec3 toSun = famNormalize({ -s.sunDirection[0], -s.sunDirection[1], -s.sunDirection[2] });
			wu.sun[0] = toSun.x; wu.sun[1] = toSun.y; wu.sun[2] = toSun.z;
			wu.sun[3] = s.sunDiffuseLuma;
			wu.params[0] = s.sunAmbientLuma;
			wu.params[1] = shadowInput ? 1.0f : 0.0f;
			wu.params[2] = s.cloudShadows ? s.cloudShadowStrength : 0.0f;
			wu.params[3] = s.wetness;
			wu.depthScale[0] = u.depthScale[0]; wu.depthScale[1] = u.depthScale[1];
			wu.texel[0] = u.texel[0]; wu.texel[1] = u.texel[1];
			wu.weather[0] = s.rain;
			if (m_impl->uploadHeightField(s))
			{
				wu.field[0] = s.heightFieldOrigin[0]; wu.field[1] = s.heightFieldOrigin[1];
				wu.field[2] = 1.0f / s.heightFieldSpacing;
				wu.field[3] = waterMaskInput ? 1.0f : 0.0f;
			}
			wu.weather[1] = s.cloudCover;
			wu.weather[2] = needFinal ? 0.0f : s.lightning; // (else the final step does it)
			wu.weather[3] = static_cast<float>(craterCount);
			wu.wind[0] = s.windVelocity[0];
			wu.wind[1] = s.windVelocity[1];
			wu.windOffset[0] = s.windOffset[0];
			wu.windOffset[1] = s.windOffset[1];
			wu.windOffset[2] = glossOn ? 1.0f : 0.0f;
			famSkyUniforms(s, wu.sky, wu.sky2); // cloud shadows: the sky's overcast
			{
				// Rain slants with the wind across the screen (camera right in world space).
				const float *V = m_impl->shadowCamView;
				const FamVec3 right = famNormalize({ V[0], V[4], V[8] });
				wu.wind[2] = std::clamp((s.windVelocity[0] * right.x + s.windVelocity[1] * right.y) * 0.012f, -0.45f, 0.45f);
			}
			wu.wind[3] = s.craterStrength;
			Metal::PFXLightGPU craterGPU[kMaxPostFXCraters] = {};
			for (uint32_t i = 0u; i < craterCount; ++i)
			{
				const PostFXCrater &c = s.crater[i];
				craterGPU[i].posInner[0] = c.position[0]; craterGPU[i].posInner[1] = c.position[1];
				craterGPU[i].posInner[2] = c.position[2]; craterGPU[i].posInner[3] = c.radius;
				craterGPU[i].colorOuter[0] = c.seed;
				craterGPU[i].colorOuter[1] = c.heat;
				craterGPU[i].colorOuter[2] = c.kind;
				craterGPU[i].colorOuter[3] = c.pad;   // scorch: its strength
				craterGPU[i].spot[0] = c.end[0]; craterGPU[i].spot[1] = c.end[1]; craterGPU[i].spot[2] = c.end[2];
				craterGPU[i].spot[3] = c.endHeat;
			}
			std::vector<Metal::PFXLightGPU> reach(craterGPU, craterGPU + craterCount);
			for (Metal::PFXLightGPU &r : reach)
			{
				const float size = r.posInner[3]; // (as far as pfx_weather_fs draws it)
				if (r.colorOuter[2] > 1.5f)
				{
					const float half[3] = { (r.spot[0] - r.posInner[0]) * 0.5f, (r.spot[1] - r.posInner[1]) * 0.5f, (r.spot[2] - r.posInner[2]) * 0.5f };
					for (int k = 0; k < 3; ++k)
						r.posInner[k] += half[k];
					r.colorOuter[3] = std::hypot(half[0], half[1], half[2]) + size * 2.0f + 8.0f;
					continue;
				}
				r.colorOuter[3] = (r.colorOuter[2] > 0.5f) ? size * 3.4f : std::hypot(size * 2.3f, (std::max)(7.0f, size * 0.45f));
			}
			id<MTLTexture> const craterTiles = craterCount
				? m_impl->runNearTiles(m_impl->craterTiles, wu, reach, width, height, "weather (clouds, rain, wet ground, craters)") : nil;
			if ((craterTiles || craterCount == 0u) && m_impl->runSceneFXPass(m_impl->postFXWeather, "pfx_weather_fs",
				{ depth, shadowInput, wu.field[2] > 0.0f ? m_impl->heightTex : nil, waterMaskInput, craterTiles }, wu,
				craterCount ? craterGPU : nullptr, craterCount, nil, false))
			{
				weatherInput = m_impl->postFXWeather;
				u.flags |= Metal::PFX_FLAG_WEATHER;
			}
		}

		// Surface detail from the opaque scene (before particles, when they were drawn).
		id<MTLTexture> detailInput = nil;
		if (s.surfaceDetail && cameraOK && m_impl->ensureTex(m_impl->postFXDetail, MTLPixelFormatRGBA16Float, width, height))
		{
			id<MTLTexture> src = (m_impl->opaqueReady && m_impl->opaqueColor && m_impl->opaqueColor.width == scene.width &&
				m_impl->opaqueColor.height == scene.height) ? m_impl->opaqueColor : scene;
			Metal::PFXUniforms du = u;
			const float *V = m_impl->shadowCamView;
			const float zs = (m_impl->shadowCamProj[11] < 0.0f) ? -1.0f : 1.0f;
			const FamVec3 ts = famNormalize({ -s.sunDirection[0], -s.sunDirection[1], -s.sunDirection[2] });
			du.detailSun[0] = ts.x * V[0] + ts.y * V[4] + ts.z * V[8];
			du.detailSun[1] = ts.x * V[1] + ts.y * V[5] + ts.z * V[9];
			du.detailSun[2] = (ts.x * V[2] + ts.y * V[6] + ts.z * V[10]) * zs;
			const float total = s.sunDiffuseLuma + s.sunAmbientLuma;
			du.detailSun[3] = (total > 1e-3f) ? std::clamp(s.sunAmbientLuma / total, 0.2f, 0.9f) : 0.5f;
			du.detailParams[0] = s.surfaceDetailStrength;
			du.detailParams[1] = s.sunDiffuseLuma;
			du.detailParams[2] = (std::max)(1.0f, static_cast<float>(height) / 1080.0f);
			if (m_impl->runPostFXPass(m_impl->postFXDetail, false, "pfx_detail_fs", { src, scene, depth }, m_impl->postFXPoint, du))
			{
				detailInput = m_impl->postFXDetail;
				u.flags |= Metal::PFX_FLAG_DETAIL;
			}
		}

		// Explosion shock waves (view-space rings, distorted in the composite).
		if (s.shockwaves && s.shockwaveCount > 0u && cameraOK)
		{
			uint32_t n = 0u;
			for (uint32_t i = 0u; i < (std::min)(s.shockwaveCount, Metal::kPFXMaxWaves); ++i)
			{
				const PostFXShockwave &w = s.shockwave[i];
				const float *V = m_impl->shadowCamView;
				const float *P = m_impl->shadowCamProj;
				const float vx = w.position[0] * V[0] + w.position[1] * V[4] + w.position[2] * V[8] + V[12];
				const float vy = w.position[0] * V[1] + w.position[1] * V[5] + w.position[2] * V[9] + V[13];
				const float vz = w.position[0] * V[2] + w.position[1] * V[6] + w.position[2] * V[10] + V[14];
				const float fwd = vz * P[11] + P[15];  // clip w: forward distance
				if (fwd <= 1.0f || w.amplitude <= 0.0f)
				{
					continue;
				}
				u.waveA[n][0] = vx; u.waveA[n][1] = vy; u.waveA[n][2] = fwd; u.waveA[n][3] = w.radius;
				u.waveB[n][0] = w.amplitude; u.waveB[n][1] = w.width; u.waveB[n][2] = w.brightness; u.waveB[n][3] = 0.0f;
				++n;
			}
			u.fx[3] = static_cast<float>(n);
			// World up (z) in the shader's view space (x, y, forward distance).
			const float *V = m_impl->shadowCamView;
			const float zs = (m_impl->shadowCamProj[11] < 0.0f) ? -1.0f : 1.0f;
			u.waveUp[0] = V[8]; u.waveUp[1] = V[9]; u.waveUp[2] = V[10] * zs; u.waveUp[3] = needFinal ? 1.0f : 0.0f; // (which step bends the picture)
		}

		// 2d. Dynamic grading: the colour of the light for the time of day and the weather.
		if (s.dynamicGrading)
		{
			u.grade[0] = s.gradeTint[0]; u.grade[1] = s.gradeTint[1]; u.grade[2] = s.gradeTint[2];
			u.grade[3] = s.gradeSaturation;
			u.grade2[0] = s.gradeContrast;
			u.flags |= Metal::PFX_FLAG_DYNGRADE;
		}
		// 2e. Auto exposure: the picture's average brightness, and the exposure eased towards
		//     what suits it (about a second and a half to adapt).
		id<MTLTexture> exposureInput = nil;
		if (ok && s.autoExposure &&
			m_impl->ensureTex(m_impl->lumTex[0], MTLPixelFormatR16Float, 64u, 64u) &&
			m_impl->ensureTex(m_impl->lumTex[1], MTLPixelFormatR16Float, 16u, 16u) &&
			m_impl->ensureTex(m_impl->lumTex[2], MTLPixelFormatR16Float, 4u, 4u) &&
			m_impl->ensureTex(m_impl->lumTex[3], MTLPixelFormatR16Float, 1u, 1u) &&
			m_impl->ensureTex(m_impl->adaptTex[0], MTLPixelFormatR16Float, 1u, 1u) &&
			m_impl->ensureTex(m_impl->adaptTex[1], MTLPixelFormatR16Float, 1u, 1u))
		{
			Metal::PFXUniforms e = u;
			e.texel[0] = 1.0f / 64.0f; e.texel[1] = 1.0f / 64.0f; // the output texel's share of the picture
			bool eok = m_impl->runPostFXPass(m_impl->lumTex[0], false, "pfx_lum_fs", { scene }, linear, e);
			for (int i = 1; eok && i < 4; ++i)
			{
				e.texel[0] = e.texel[1] = 1.0f / static_cast<float>(m_impl->lumTex[i - 1].width); // source texel
				eok = m_impl->runPostFXPass(m_impl->lumTex[i], false, "pfx_lum_down_fs", { m_impl->lumTex[i - 1] }, linear, e);
			}
			const auto now = std::chrono::steady_clock::now();
			const float dt = m_impl->exposureValid ? std::chrono::duration<float>(now - m_impl->exposureLast).count() : 0.0f;
			m_impl->exposureLast = now;
			e.grade2[1] = m_impl->exposureValid ? 1.0f - std::exp(-std::clamp(dt, 0.0f, 0.5f) / 1.5f) : 1.0f;
			e.grade2[2] = std::clamp(s.autoExposureStrength, 0.0f, 2.0f);
			// How far it may brighten: a little by day (a day scene's own brightness is the map's
			// look), up to a stop at night so the dark stays readable.
			e.grade2[3] = 0.3f + 0.7f * std::clamp((s.night - 0.3f) / 0.5f, 0.0f, 1.0f);
			id<MTLTexture> prevAdapt = m_impl->adaptTex[m_impl->adaptIndex];
			id<MTLTexture> nextAdapt = m_impl->adaptTex[m_impl->adaptIndex ^ 1u];
			eok = eok && m_impl->runPostFXPass(nextAdapt, false, "pfx_adapt_fs", { m_impl->lumTex[3], prevAdapt }, linear, e);
			if (eok)
			{
				m_impl->adaptIndex ^= 1u;
				m_impl->exposureValid = true;
				exposureInput = nextAdapt;
				u.flags |= Metal::PFX_FLAG_AUTOEXP;
			}
		}
		else if (!s.autoExposure)
		{
			m_impl->exposureValid = false;
		}

		// 3. Composite (AO, bloom, tone map, grade, vignette); into an intermediate if FXAA/sharpen follow.
		if (needFinal)
		{
			if (!m_impl->runPostFXPass(m_impl->postFXComposite, false, "pfx_composite_fs",
				{ scene, aoInput, bloomInput, shadowInput, lightsInput, reflectInput, giInput, atmosInput, heatInput, waterInput, detailInput, weatherInput, sparkInput, plumeInput, waterMaskInput, exposureInput, relightInput, glossInput }, linear, u))
			{
				return false;
			}
		}

		// How far each pixel moved since last frame: the camera's movement, then the units' own.
		bool motionReady = false;
		if ((doTAA || sceneScaled) && depthUsable && m_impl->ensureTex(m_impl->fxMotion, MTLPixelFormatRG16Float, width, height))
		{
			Metal::PFXUniforms mu = u;
			const bool historyOK = m_impl->prevViewProjValid && cameraOK && sceneWasJittered;
			if (historyOK)
			{
				famMatMul(rtInvViewProj, m_impl->prevViewProj, mu.reproj);
			}
			mu.taa[1] = historyOK ? 1.0f : 0.0f;
			motionReady = m_impl->runPostFXPass(m_impl->fxMotion, false, "pfx_motion_fs", { fxDepth }, linear, mu);
			if (motionReady && historyOK)
			{
				// waterViewProj carries the scene draws' own pixel offset and jitter.
				m_impl->renderUnitMotion(camViewProj, waterViewProj, fxDepth);
			}
		}
		m_impl->motionDraws.clear();

		// 3b. Temporal anti-aliasing: blend with the reprojected history.
		id<MTLTexture> finalInput = m_impl->postFXComposite;
		if (doTAA)
		{
			if (!m_impl->ensureTex(m_impl->taaHistory[0], MTLPixelFormatRGBA16Float, width, height) ||
				!m_impl->ensureTex(m_impl->taaHistory[1], MTLPixelFormatRGBA16Float, width, height))
			{
				return false;
			}
			id<MTLTexture> history = m_impl->taaHistory[m_impl->taaIndex];
			id<MTLTexture> resolved = m_impl->taaHistory[m_impl->taaIndex ^ 1u];
			Metal::PFXUniforms t = u;
			const bool historyOK = m_impl->taaValid && m_impl->prevViewProjValid && cameraOK && sceneWasJittered && motionReady;
			t.taa[0] = 0.1f;
			t.taa[1] = historyOK ? 1.0f : 0.0f;
			if (!m_impl->runPostFXPass(resolved, false, "pfx_taa_fs", { m_impl->postFXComposite, history, fxDepth, m_impl->fxMotion }, linear, t))
			{
				return false;
			}
			m_impl->taaIndex ^= 1u;
			m_impl->taaValid = cameraOK;
			finalInput = resolved;
		}
		// 3c. MetalFX temporal upscaling to the screen's resolution.
		if (sceneScaled)
		{
			if (motionReady && m_impl->ensureUpscaler(width, height, outPixW, outPixH, depth.pixelFormat))
			{
				const bool historyOK = m_impl->prevViewProjValid && cameraOK && sceneWasJittered;
				id<MTLFXTemporalScaler> fx = m_impl->fxScaler;
				fx.colorTexture = m_impl->postFXComposite;
				fx.depthTexture = depth;
				fx.motionTexture = m_impl->fxMotion;
				fx.outputTexture = m_impl->fxOutput;
				fx.inputContentWidth = width;
				fx.inputContentHeight = height;
				fx.jitterOffsetX = kFxJitterSign * m_impl->jitter[0];
				fx.jitterOffsetY = kFxJitterSign * m_impl->jitter[1];
				fx.motionVectorScaleX = 1.0f;
				fx.motionVectorScaleY = 1.0f;
				fx.reset = historyOK ? NO : YES;
				fx.depthReversed = NO;
				[fx encodeToCommandBuffer:m_impl->currentCommandBuffer];
				finalInput = m_impl->fxOutput;
			}
		}
		// 3d. Camera motion blur, then depth of field (miniature look), on the finished image.
		if (doBlurFX && finalInput)
		{
			const uint32_t bw = static_cast<uint32_t>(finalInput.width), bh = static_cast<uint32_t>(finalInput.height);
			Metal::PFXUniforms bu = u;
			bu.texel[0] = 1.0f / static_cast<float>(bw);
			bu.texel[1] = 1.0f / static_cast<float>(bh);
			bu.blur[0] = s.depthOfField ? s.depthOfFieldStrength : 0.0f;
			bu.blur[1] = s.motionBlur ? s.motionBlurStrength : 0.0f;
			bu.blur[2] = 0.0f;
			const bool historyOK = m_impl->prevViewProjValid && cameraOK;
			if (historyOK)
			{
				famMatMul(rtInvViewProj, m_impl->prevViewProj, bu.reproj);
			}
			bu.taa[1] = historyOK ? 1.0f : 0.0f;
			if (s.motionBlur && historyOK && m_impl->ensureTex(m_impl->postFXBlur[0], MTLPixelFormatRGBA16Float, bw, bh))
			{
				bu.blur[2] = 40.0f; // longest smear, pixels at 1080p
				if (m_impl->runPostFXPass(m_impl->postFXBlur[0], false, "pfx_camblur_fs", { finalInput, fxDepth }, linear, bu))
				{
					finalInput = m_impl->postFXBlur[0];
				}
			}
			if (s.depthOfField && m_impl->ensureTex(m_impl->postFXBlur[1], MTLPixelFormatRGBA16Float, bw, bh))
			{
				bu.blur[2] = 9.0f; // widest blur radius, pixels at 1080p
				if (m_impl->runPostFXPass(m_impl->postFXBlur[1], false, "pfx_dof_fs", { finalInput, fxDepth }, linear, bu))
				{
					finalInput = m_impl->postFXBlur[1];
				}
			}
		}
		m_impl->perfFrame.shaken = shaken ? 1u : 0u;
		m_impl->perfFrame.waves = s.shockwaveCount > 0 ? 1u : 0u;
		m_impl->perfFrame.flashes = s.lightning > 0.01f ? 1u : 0u;
		m_impl->perfFrame.unjittered = sceneWasJittered ? 0u : 1u;
		m_impl->perfFrame.restarts = (cameraOK && m_impl->prevViewProjValid) ? 0u : 1u;
		m_impl->perfFrame.cameraMoved = (cameraOK && m_impl->prevViewProjValid &&
			std::memcmp(m_impl->prevViewProj, camViewProj, sizeof(camViewProj)) != 0) ? 1u : 0u;
		// GeneralsX @bugfix Jarrod Strachan 23/12/2026 Smoothing over several frames loses fine detail while the
		// camera moves: sharpen more meanwhile. Eased in as that sets in and out as the detail comes back.
		{
			float moving = 0.0f;
			if (cameraOK && m_impl->prevViewProjValid)
			{
				// A point in the middle of the view about as far off as the ground: how many pixels has it moved?
				const float at[4] = { 0.0f, 0.0f, 0.98f, 1.0f };
				float world[4], before[4];
				famTransform(rtInvViewProj, at, world);
				famTransform(m_impl->prevViewProj, world, before);
				if (std::fabs(before[3]) > 1e-6f)
				{
					const float px = 0.5f * std::hypot(before[0] / before[3] * static_cast<float>(width), before[1] / before[3] * static_cast<float>(height));
					moving = std::clamp((px - 0.05f) / 0.45f, 0.0f, 1.0f);
				}
			}
			m_impl->movingSharpen += (moving - m_impl->movingSharpen) * (moving > m_impl->movingSharpen ? 0.25f : 0.12f);
			if (m_impl->movingSharpen < 0.004f)
			{
				m_impl->movingSharpen = 0.0f;
			}
		}
		if (cameraOK)
		{
			std::memcpy(m_impl->prevViewProj, camViewProj, sizeof(camViewProj));
		}
		m_impl->prevViewProjValid = cameraOK;
		if (s_famFrameCapture.exchange(false))
		{
			famCaptureTextures(m_impl->device, m_impl->currentCommandBuffer, {
				{ "frame-1-scene", scene }, { "frame-2-lights", lightsInput }, { "frame-3-bloom", bloomInput }, { "frame-4-glow", heatInput },
				{ "frame-5-composite", needFinal ? m_impl->postFXComposite : nil }, { "frame-6-final", needFinal ? finalInput : nil } });
		}

		// 4. Draw into the caller's render target through the normal pass path so MSAA,
		//    drawable acquisition and first-pass clears behave exactly like engine draws.
		RHI::GfxViewport vp;
		if (output.colorTexture != RHI::kInvalidTexture)
		{
			const auto outIt = m_impl->textures.find(output.colorTexture);
			if (outIt == m_impl->textures.end())
			{
				return false;
			}
			vp.width = (std::max)(1u, outIt->second.desc.width >> output.colorMipLevel);
			vp.height = (std::max)(1u, outIt->second.desc.height >> output.colorMipLevel);
		}
		else
		{
			vp.width = m_impl->swapchain.width ? m_impl->swapchain.width : width;
			vp.height = m_impl->swapchain.height ? m_impl->swapchain.height : height;
		}
		if (!beginPass(output, vp, RHI::GfxClearParams{}) || !m_impl->currentEncoder)
		{
			return false;
		}
		id<MTLRenderPipelineState> pso = m_impl->postFXPipeline(needFinal ? "pfx_final_fs" : "pfx_composite_fs",
			m_impl->activeColorFormat, m_impl->activeDepthFormat, m_impl->activeSampleCount, false);
		if (!pso)
		{
			return false;
		}
		id<MTLRenderCommandEncoder> enc = m_impl->currentEncoder;
		if (m_impl->activeDepthFormat != MTLPixelFormatInvalid)
		{
			[enc setDepthStencilState:m_impl->postFXNoDepth];
		}
		if (needFinal)
		{
			Metal::PFXUniforms f = u;
			f.texel[0] = 1.0f / static_cast<float>(finalInput.width);
			f.texel[1] = 1.0f / static_cast<float>(finalInput.height);
			const float *v = m_impl->shadowCamView01;
			std::memcpy(f.view, v, sizeof(f.view));
			if (shaken)
			{
				// By whole pixels: anything between two would soften the picture.
				f.shift[0] = std::round(s.pictureShift[0] * (v[2] - v[0]) / f.texel[0]) * f.texel[0];
				f.shift[1] = std::round(s.pictureShift[1] * (v[3] - v[1]) / f.texel[1]) * f.texel[1];
			}
			f.shift[3] = std::max(s.lightning, 0.0f);
			f.shift[2] = (doTAA || sceneScaled) ? m_impl->movingSharpen * std::clamp(s.sharpenAmount / 0.4f, 0.0f, 1.5f) : 0.0f;
			m_impl->encodePostFXDraw(enc, pso, { finalInput }, linear, f);
		}
		else
		{
			m_impl->encodePostFXDraw(enc, pso, { scene, aoInput, bloomInput, shadowInput, lightsInput, reflectInput, giInput, atmosInput, heatInput, waterInput, detailInput, weatherInput, sparkInput, plumeInput, waterMaskInput, exposureInput, relightInput, glossInput }, linear, u);
		}
		// Engine draws that follow must rebind everything we touched.
		m_impl->resetEncoderCaches();
		return true;
	}
}

bool MetalBackend::present()
{
	m_impl->noDrawable = false;
	// Shadow capture that was not consumed this frame (post-FX declined) must not
	// keep buffers alive or leak into the next frame.
	m_impl->shadowCasters.clear();
	m_impl->waterDraws.clear();
	m_impl->waterCapture = false;
	m_impl->heatDraws.clear();
	m_impl->particleCapture = false;
	m_impl->softDepthReady = false;
	m_impl->jitterActive = false;
	m_impl->shadowArmed = false;
	@autoreleasepool
	{
		if (!m_impl->deviceReady)
		{
			return false;
		}

		m_impl->endActiveEncoder(true);
		m_impl->pendingReopenTarget = false;
		if (m_impl->currentCommandBuffer)
		{
			if (m_impl->currentDrawable)
			{
				[m_impl->currentCommandBuffer presentDrawable:m_impl->currentDrawable];
			}
			m_impl->perfEndFrame(m_impl->currentCommandBuffer);
			std::shared_ptr<std::atomic<uint64_t>> completedPtr = m_impl->completedFrameId;
			const uint64_t submittedFrame = m_impl->currentFrameId;
			__block dispatch_semaphore_t sem = m_impl->inFlightSemaphore;
			[m_impl->currentCommandBuffer addCompletedHandler:^(id<MTLCommandBuffer>) {
				if (completedPtr)
				{
					uint64_t prev = completedPtr->load(std::memory_order_acquire);
					while (prev < submittedFrame &&
						!completedPtr->compare_exchange_weak(prev, submittedFrame,
							std::memory_order_release, std::memory_order_acquire))
					{
					}
				}
				if (sem)
				{
					dispatch_semaphore_signal(sem);
				}
			}];
			[m_impl->currentCommandBuffer commit];
			m_impl->lastSubmittedCommandBuffer = m_impl->currentCommandBuffer;
			m_impl->currentCommandBuffer = nil;
			m_impl->currentDrawable = nil;
			m_impl->frameStarted = false;
			m_impl->frameIndex = (m_impl->frameIndex + 1u) % kFramesInFlight;
			++m_impl->currentFrameId;
		}
		// HDR on / off: the layer changes format between frames (no drawable held).
		if (m_impl->metalLayer && m_impl->hdrLayerWanted != m_impl->hdrLayerActive)
		{
			m_impl->hdrLayerActive = m_impl->hdrLayerWanted;
#ifdef __OBJC__
			if (m_impl->hdrLayerActive)
			{
				CGColorSpaceRef cs = CGColorSpaceCreateWithName(kCGColorSpaceExtendedSRGB);
				m_impl->metalLayer.pixelFormat = MTLPixelFormatRGBA16Float;
				m_impl->metalLayer.colorspace = cs;
				m_impl->metalLayer.wantsExtendedDynamicRangeContent = YES;
				CGColorSpaceRelease(cs);
			}
			else
			{
				m_impl->metalLayer.wantsExtendedDynamicRangeContent = NO;
				m_impl->metalLayer.colorspace = nil;
				m_impl->metalLayer.pixelFormat = MTLPixelFormatBGRA8Unorm;
			}
#endif
			fprintf(stderr, "[Metal PostFX] HDR output %s.\n", m_impl->hdrLayerActive ? "on" : "off");
		}
		m_impl->refreshDrawableSize();
		return true;
	}
}

} // namespace Metal
} // namespace Graphics
} // namespace GeneralsX
