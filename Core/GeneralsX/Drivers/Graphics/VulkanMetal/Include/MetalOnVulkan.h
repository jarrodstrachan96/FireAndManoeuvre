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

#pragma once

// GeneralsX @feature Jarrod Strachan 24/12/2026 The part of Metal that our renderer uses, on Vulkan.
//
// Tools/objc_to_cpp.py turns Metal/Source/MetalBackend.mm into C++ that calls what is declared here, so macOS and
// Windows draw with the same code and the same shaders (see MslTranslator.h). Names follow Metal's; a call with
// several parts joins them: [e setBuffer:b offset:o atIndex:i] is e->setBuffer_offset_atIndex(b, o, i).

#include <algorithm>
#include <array>
#include <atomic>
#include <cfloat>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <functional>
#include <initializer_list>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <type_traits>
#include <vector>

#ifdef _WIN32
#include <direct.h>
inline int mkdir(const char *path, int) { return _mkdir(path); }
#else
#include <sys/stat.h>
#endif

struct SDL_Window;

// ---------------------------------------------------------------------------
// Objects that count who holds them
// ---------------------------------------------------------------------------

struct NSObject
{
	std::atomic<int> holders{ 0 };
	virtual ~NSObject() = default;
	NSObject() = default;
	NSObject(const NSObject &) = delete;
	NSObject &operator=(const NSObject &) = delete;
};

// A call on `nil` reaches an empty object that does nothing, as in Objective-C.
template <class T> class id
{
public:
	id() = default;
	id(std::nullptr_t) {}
	id(T *object) : m_object(object) { hold(); }
	id(const id &other) : m_object(other.m_object) { hold(); }
	id(id &&other) noexcept : m_object(other.m_object) { other.m_object = nullptr; }
	template <class U, class = std::enable_if_t<std::is_convertible_v<U *, T *> && !std::is_same_v<U, T>>>
	id(const id<U> &other) : m_object(other.get()) { hold(); }
	~id() { drop(); }
	id &operator=(const id &other)
	{
		if (m_object != other.m_object)
		{
			id keep(other);
			std::swap(m_object, keep.m_object);
		}
		return *this;
	}
	id &operator=(id &&other) noexcept
	{
		std::swap(m_object, other.m_object);
		return *this;
	}
	T *get() const { return m_object; }
	T *operator->() const { return m_object ? m_object : nothing(); }
	explicit operator bool() const { return m_object != nullptr; }
	explicit operator const void *() const { return m_object; }
	friend bool operator==(const id &a, const id &b) { return a.m_object == b.m_object; }
	friend bool operator==(const id &a, std::nullptr_t) { return a.m_object == nullptr; }

private:
	T *m_object = nullptr;
	void hold() const { if (m_object) m_object->holders.fetch_add(1, std::memory_order_relaxed); }
	void drop()
	{
		if (m_object && m_object->holders.fetch_sub(1, std::memory_order_acq_rel) == 1)
			delete m_object;
		m_object = nullptr;
	}
	static T *nothing()
	{
		static T *const empty = new T;
		return empty;
	}
};

constexpr std::nullptr_t nil = nullptr;
using NSUInteger = size_t;
using NSInteger = ptrdiff_t;
using BOOL = bool;
constexpr bool YES = true;
constexpr bool NO = false;

struct NSString final : NSObject
{
	std::string text;
	static id<NSString> stringWithUTF8String(const char *s)
	{
		id<NSString> r = new NSString;
		r->text = s ? s : "";
		return r;
	}
	const char *UTF8String() const { return text.c_str(); }
	bool isEqualToString(const id<NSString> &o) const { return text == o->text; }
};
inline id<NSString> nsText(const char *s) { return NSString::stringWithUTF8String(s); }

struct NSError final : NSObject
{
	id<NSString> localizedDescription;
	static id<NSError> with(const std::string &text)
	{
		id<NSError> e = new NSError;
		e->localizedDescription = nsText(text.c_str());
		return e;
	}
};

template <class T> struct NSArray : NSObject
{
	std::vector<T> items;
	size_t count() const { return items.size(); }
	const std::vector<T> &each() const { return items; }
};
template <class T> struct NSMutableArray final : NSArray<T>
{
	static id<NSMutableArray<T>> array() { return new NSMutableArray<T>; }
	void addObject(const T &x) { this->items.push_back(x); }
};
// `[NSMutableArray array]` does not say of what: it becomes the kind it is put into.
struct NSMutableArrayMaker
{
	static NSMutableArrayMaker array() { return {}; }
	template <class T> operator id<NSMutableArray<T>>() const { return new NSMutableArray<T>; }
};
template <class T> id<NSArray<T>> nsArray(std::initializer_list<T> x)
{
	id<NSArray<T>> a = new NSArray<T>;
	a->items = x;
	return a;
}

struct NSData final : NSObject
{
	std::vector<uint8_t> store;
	const void *bytes = nullptr;
};

using NSDictionaryItems = std::map<std::string, std::string>;
inline id<NSString> nsNumber(int v) { return nsText(std::to_string(v).c_str()); }
inline NSDictionaryItems nsDictionary(std::initializer_list<id<NSString>> x) // key, value, key, value...
{
	NSDictionaryItems d;
	for (const id<NSString> *it = x.begin(); x.end() - it >= 2; it += 2)
		d[it[0]->text] = it[1]->text;
	return d;
}

struct NSRange { NSUInteger location, length; };
inline NSRange NSMakeRange(NSUInteger a, NSUInteger b) { return { a, b }; }
struct CGSize { double width = 0.0, height = 0.0; };
inline CGSize CGSizeMake(double w, double h) { return { w, h }; }
using CGFloat = double;

struct FamSemaphore final : NSObject
{
	std::mutex mutex;
	std::condition_variable changed;
	long value = 0;
};
using dispatch_semaphore_t = id<FamSemaphore>;
constexpr uint64_t DISPATCH_TIME_FOREVER = ~0ull;
dispatch_semaphore_t dispatch_semaphore_create(long value);
void dispatch_semaphore_signal(const dispatch_semaphore_t &s);
long dispatch_semaphore_wait(const dispatch_semaphore_t &s, uint64_t until);

// A 16-bit float in memory.
struct FamHalf
{
	uint16_t bits;
	FamHalf() = default;
	FamHalf(float value) // (to the nearest, an even one if two are as near, as processors do it)
	{
		uint32_t in;
		std::memcpy(&in, &value, 4);
		const uint32_t sign = (in >> 16) & 0x8000u, size = in & 0x7fffffffu;
		uint32_t out;
		if (size >= 0x7f800000u)
		{
			out = size > 0x7f800000u ? 0x7e00u | ((size >> 13) & 1023u) : 0x7c00u;
		}
		else if (size >= 0x477ff000u)
		{
			out = 0x7c00u;
		}
		else if (size >= 0x38800000u)
		{
			out = (size - 0x38000000u) >> 13;
			const uint32_t rest = size & 0x1fffu;
			out += (rest > 0x1000u || (rest == 0x1000u && (out & 1u) != 0u)) ? 1u : 0u;
		}
		else if (size > 0x33000000u)
		{
			const uint32_t mantissa = (size & 0x7fffffu) | 0x800000u, shift = 126u - (size >> 23);
			out = mantissa >> shift;
			const uint32_t rest = mantissa & ((1u << shift) - 1u), middle = 1u << (shift - 1u);
			out += (rest > middle || (rest == middle && (out & 1u) != 0u)) ? 1u : 0u;
		}
		else
		{
			out = 0u;
		}
		bits = static_cast<uint16_t>(sign | out);
	}
	operator float() const
	{
		const uint32_t sign = static_cast<uint32_t>(bits & 0x8000u) << 16;
		uint32_t exponent = (bits >> 10) & 31u, mantissa = bits & 1023u, out;
		if (exponent == 31u)
		{
			out = sign | 0x7f800000u | (mantissa << 13);
		}
		else if (exponent != 0u)
		{
			out = sign | ((exponent + 112u) << 23) | (mantissa << 13);
		}
		else if (mantissa == 0u)
		{
			out = sign;
		}
		else
		{
			exponent = 113u;
			while ((mantissa & 1024u) == 0u)
			{
				mantissa <<= 1;
				--exponent;
			}
			out = sign | (exponent << 23) | ((mantissa & 1023u) << 13);
		}
		float f;
		std::memcpy(&f, &out, 4);
		return f;
	}
};
#define __fp16 FamHalf

// ---------------------------------------------------------------------------
// Metal's names
// ---------------------------------------------------------------------------

enum MTLPixelFormat : uint32_t
{
	MTLPixelFormatInvalid = 0,
	MTLPixelFormatR8Unorm = 10,
	MTLPixelFormatR16Float = 25,
	MTLPixelFormatR32Float = 55,
	MTLPixelFormatRG16Float = 65,
	MTLPixelFormatRGBA8Unorm = 70,
	MTLPixelFormatRGBA8Unorm_sRGB = 71,
	MTLPixelFormatRGBA8Snorm = 72,
	MTLPixelFormatBGRA8Unorm = 80,
	MTLPixelFormatBGRA8Unorm_sRGB = 81,
	MTLPixelFormatRGB10A2Unorm = 90,
	MTLPixelFormatRG11B10Float = 92,
	MTLPixelFormatRG32Uint = 103,
	MTLPixelFormatRGBA16Unorm = 110,
	MTLPixelFormatRGBA16Float = 115,
	MTLPixelFormatRGBA32Uint = 123,
	MTLPixelFormatRGBA32Float = 125,
	MTLPixelFormatBC1_RGBA = 130,
	MTLPixelFormatBC2_RGBA = 132,
	MTLPixelFormatBC3_RGBA = 134,
	MTLPixelFormatBC7_RGBAUnorm = 152,
	MTLPixelFormatDepth32Float = 252,
	MTLPixelFormatDepth32Float_Stencil8 = 260
};
enum MTLVertexFormat : uint32_t
{
	MTLVertexFormatInvalid, MTLVertexFormatFloat, MTLVertexFormatFloat2, MTLVertexFormatFloat3, MTLVertexFormatFloat4,
	MTLVertexFormatUChar4, MTLVertexFormatUChar4Normalized, MTLVertexFormatShort2, MTLVertexFormatShort4
};
enum MTLAttributeFormat : uint32_t { MTLAttributeFormatInvalid, MTLAttributeFormatFloat3 };
enum MTLVertexStepFunction : uint32_t { MTLVertexStepFunctionConstant, MTLVertexStepFunctionPerVertex };
// (the same order as Vulkan's)
enum MTLCompareFunction : uint32_t
{
	MTLCompareFunctionNever, MTLCompareFunctionLess, MTLCompareFunctionEqual, MTLCompareFunctionLessEqual, MTLCompareFunctionGreater,
	MTLCompareFunctionNotEqual, MTLCompareFunctionGreaterEqual, MTLCompareFunctionAlways
};
enum MTLStencilOperation : uint32_t
{
	MTLStencilOperationKeep, MTLStencilOperationZero, MTLStencilOperationReplace, MTLStencilOperationIncrementClamp,
	MTLStencilOperationDecrementClamp, MTLStencilOperationInvert, MTLStencilOperationIncrementWrap, MTLStencilOperationDecrementWrap
};
enum MTLBlendFactor : uint32_t
{
	MTLBlendFactorZero, MTLBlendFactorOne, MTLBlendFactorSourceColor, MTLBlendFactorOneMinusSourceColor, MTLBlendFactorSourceAlpha,
	MTLBlendFactorOneMinusSourceAlpha, MTLBlendFactorDestinationColor, MTLBlendFactorOneMinusDestinationColor, MTLBlendFactorDestinationAlpha,
	MTLBlendFactorOneMinusDestinationAlpha
};
enum MTLBlendOperation : uint32_t
{
	MTLBlendOperationAdd, MTLBlendOperationSubtract, MTLBlendOperationReverseSubtract, MTLBlendOperationMin, MTLBlendOperationMax
};
enum MTLPrimitiveType : uint32_t
{
	MTLPrimitiveTypePoint, MTLPrimitiveTypeLine, MTLPrimitiveTypeLineStrip, MTLPrimitiveTypeTriangle, MTLPrimitiveTypeTriangleStrip
};
enum MTLIndexType : uint32_t { MTLIndexTypeUInt16, MTLIndexTypeUInt32 };
enum MTLCullMode : uint32_t { MTLCullModeNone, MTLCullModeFront, MTLCullModeBack };
enum MTLWinding : uint32_t { MTLWindingClockwise, MTLWindingCounterClockwise };
enum MTLTriangleFillMode : uint32_t { MTLTriangleFillModeFill, MTLTriangleFillModeLines };
enum MTLDepthClipMode : uint32_t { MTLDepthClipModeClip, MTLDepthClipModeClamp };
enum MTLLoadAction : uint32_t { MTLLoadActionDontCare, MTLLoadActionLoad, MTLLoadActionClear };
enum MTLStoreAction : uint32_t { MTLStoreActionDontCare, MTLStoreActionStore, MTLStoreActionMultisampleResolve, MTLStoreActionStoreAndMultisampleResolve, MTLStoreActionUnknown };
enum MTLTextureType : uint32_t { MTLTextureType2D, MTLTextureType2DMultisample, MTLTextureType3D };
enum MTLStorageMode : uint32_t { MTLStorageModeShared, MTLStorageModePrivate };
enum MTLSamplerMinMagFilter : uint32_t { MTLSamplerMinMagFilterNearest, MTLSamplerMinMagFilterLinear };
enum MTLSamplerMipFilter : uint32_t { MTLSamplerMipFilterNotMipmapped, MTLSamplerMipFilterNearest, MTLSamplerMipFilterLinear };
enum MTLSamplerAddressMode : uint32_t { MTLSamplerAddressModeClampToEdge, MTLSamplerAddressModeRepeat, MTLSamplerAddressModeMirrorRepeat };
enum MTLGPUFamily : uint32_t { MTLGPUFamilyApple3, MTLGPUFamilyMac2 };
enum MTLCounterSamplingPoint : uint32_t { MTLCounterSamplingPointAtStageBoundary };
enum MTLResourceUsage : uint32_t { MTLResourceUsageRead };
enum MTLRenderStages : uint32_t { MTLRenderStageFragment };
enum MTLBlitOption : uint32_t { MTLBlitOptionNone, MTLBlitOptionDepthFromDepthStencil };
enum MTLAccelerationStructureInstanceDescriptorType : uint32_t { MTLAccelerationStructureInstanceDescriptorTypeDefault };
enum MTLAccelerationStructureUsage : uint32_t { MTLAccelerationStructureUsageNone, MTLAccelerationStructureUsagePreferFastBuild };

using MTLTextureUsage = NSUInteger;
constexpr MTLTextureUsage MTLTextureUsageShaderRead = 1u, MTLTextureUsageRenderTarget = 4u;
using MTLColorWriteMask = NSUInteger;
constexpr MTLColorWriteMask MTLColorWriteMaskNone = 0u, MTLColorWriteMaskRed = 1u, MTLColorWriteMaskGreen = 2u, MTLColorWriteMaskBlue = 4u, MTLColorWriteMaskAlpha = 8u,
	MTLColorWriteMaskAll = 15u; // (the same bits as Vulkan's)
using MTLResourceOptions = NSUInteger;
constexpr MTLResourceOptions MTLResourceStorageModeShared = 0u, MTLResourceStorageModePrivate = 1u;
using MTLAccelerationStructureInstanceOptions = uint32_t;
constexpr MTLAccelerationStructureInstanceOptions MTLAccelerationStructureInstanceOptionDisableTriangleCulling = 1u, MTLAccelerationStructureInstanceOptionOpaque = 4u;

struct MTLSize { NSUInteger width, height, depth; };
struct MTLOrigin { NSUInteger x, y, z; };
struct MTLRegion { MTLOrigin origin; MTLSize size; };
struct MTLClearColor { double red, green, blue, alpha; };
struct MTLViewport { double originX, originY, width, height, znear, zfar; };
struct MTLScissorRect { NSUInteger x, y, width, height; };
inline MTLSize MTLSizeMake(NSUInteger w, NSUInteger h, NSUInteger d) { return { w, h, d }; }
inline MTLOrigin MTLOriginMake(NSUInteger x, NSUInteger y, NSUInteger z) { return { x, y, z }; }
inline MTLRegion MTLRegionMake2D(NSUInteger x, NSUInteger y, NSUInteger w, NSUInteger h) { return { { x, y, 0u }, { w, h, 1u } }; }
inline MTLRegion MTLRegionMake3D(NSUInteger x, NSUInteger y, NSUInteger z, NSUInteger w, NSUInteger h, NSUInteger d) { return { { x, y, z }, { w, h, d } }; }
inline MTLClearColor MTLClearColorMake(double r, double g, double b, double a) { return { r, g, b, a }; }

struct MTLPackedFloat3 { float x, y, z; };
struct MTLPackedFloat4x3 { MTLPackedFloat3 columns[4]; };
struct MTLAccelerationStructureInstanceDescriptor
{
	MTLPackedFloat4x3 transformationMatrix;
	MTLAccelerationStructureInstanceOptions options;
	uint32_t mask;
	uint32_t intersectionFunctionTableOffset;
	uint32_t accelerationStructureIndex;
};
struct MTLAccelerationStructureSizes { NSUInteger accelerationStructureSize, buildScratchBufferSize, refitScratchBufferSize; };
struct MTLCounterResultTimestamp { uint64_t timestamp; };
constexpr uint64_t MTLCounterErrorValue = ~0ull;
constexpr NSUInteger MTLCounterDontSample = ~NSUInteger(0);

// ---------------------------------------------------------------------------
// Resources
// ---------------------------------------------------------------------------

struct VkImageOfTexture; // MetalOnVulkan.cpp
struct VkBufferOfBuffer;
struct VkPartsOfPipeline;
struct VkPartsOfCommandBuffer;
struct VkPartsOfLayer;
struct VkPartsOfFunction;

struct MTLResource : NSObject
{
	MTLStorageMode storageMode = MTLStorageModeShared;
};

struct MTLBuffer final : MTLResource
{
	NSUInteger length = 0u;
	void *contents = nullptr;
	std::unique_ptr<VkBufferOfBuffer> vk;
	MTLBuffer();
	~MTLBuffer() override;
};

struct MTLTextureDescriptor final : NSObject
{
	MTLTextureType textureType = MTLTextureType2D;
	MTLPixelFormat pixelFormat = MTLPixelFormatRGBA8Unorm;
	NSUInteger width = 1u, height = 1u, depth = 1u, mipmapLevelCount = 1u, sampleCount = 1u;
	MTLTextureUsage usage = MTLTextureUsageShaderRead;
	MTLStorageMode storageMode = MTLStorageModePrivate;
	static id<MTLTextureDescriptor> new_() { return new MTLTextureDescriptor; }
	static id<MTLTextureDescriptor> texture2DDescriptorWithPixelFormat_width_height_mipmapped(MTLPixelFormat format, NSUInteger w, NSUInteger h, bool mipmapped);
};

struct MTLTexture final : MTLResource
{
	NSUInteger width = 0u, height = 0u, depth = 0u, mipmapLevelCount = 0u, sampleCount = 0u;
	MTLPixelFormat pixelFormat = MTLPixelFormatInvalid;
	MTLTextureType textureType = MTLTextureType2D;
	MTLTextureUsage usage = 0u;
	bool framebufferOnly = false;
	std::unique_ptr<VkImageOfTexture> vk;
	MTLTexture();
	~MTLTexture() override;
	void replaceRegion_mipmapLevel_withBytes_bytesPerRow(const MTLRegion &r, NSUInteger level, const void *bytes, NSUInteger rowBytes);
	void replaceRegion_mipmapLevel_slice_withBytes_bytesPerRow_bytesPerImage(const MTLRegion &r, NSUInteger level, NSUInteger slice, const void *bytes, NSUInteger rowBytes, NSUInteger imageBytes);
};

struct MTLSamplerDescriptor final : NSObject
{
	MTLSamplerMinMagFilter minFilter = MTLSamplerMinMagFilterNearest, magFilter = MTLSamplerMinMagFilterNearest;
	MTLSamplerMipFilter mipFilter = MTLSamplerMipFilterNotMipmapped;
	MTLSamplerAddressMode sAddressMode = MTLSamplerAddressModeClampToEdge, tAddressMode = MTLSamplerAddressModeClampToEdge, rAddressMode = MTLSamplerAddressModeClampToEdge;
	float lodMinClamp = 0.0f, lodMaxClamp = FLT_MAX;
	NSUInteger maxAnisotropy = 1u;
	static id<MTLSamplerDescriptor> new_() { return new MTLSamplerDescriptor; }
	static id<MTLSamplerDescriptor> alloc_() { return new_(); }
	id<MTLSamplerDescriptor> init() { return this; }
};
struct MTLSamplerState final : NSObject
{
	void *vk = nullptr; // VkSampler (one for each kind, kept until the end)
};

struct MTLStencilDescriptor final : NSObject
{
	MTLCompareFunction stencilCompareFunction = MTLCompareFunctionAlways;
	MTLStencilOperation stencilFailureOperation = MTLStencilOperationKeep, depthFailureOperation = MTLStencilOperationKeep, depthStencilPassOperation = MTLStencilOperationKeep;
	uint32_t readMask = 0xffffffffu, writeMask = 0xffffffffu;
	static id<MTLStencilDescriptor> alloc_() { return new MTLStencilDescriptor; }
	id<MTLStencilDescriptor> init() { return this; }
};
struct MTLDepthStencilDescriptor final : NSObject
{
	MTLCompareFunction depthCompareFunction = MTLCompareFunctionAlways;
	bool depthWriteEnabled = false;
	id<MTLStencilDescriptor> frontFaceStencil, backFaceStencil;
	static id<MTLDepthStencilDescriptor> new_() { return new MTLDepthStencilDescriptor; }
	static id<MTLDepthStencilDescriptor> alloc_() { return new_(); }
	id<MTLDepthStencilDescriptor> init() { return this; }
};
struct MTLDepthStencilState final : NSObject
{
	id<MTLDepthStencilDescriptor> made;
};

// ---------------------------------------------------------------------------
// Shaders and pipelines
// ---------------------------------------------------------------------------

struct MTLCompileOptions final : NSObject
{
	NSDictionaryItems preprocessorMacros;
	static id<MTLCompileOptions> new_() { return new MTLCompileOptions; }
};
struct MTLFunction final : NSObject
{
	std::unique_ptr<VkPartsOfFunction> vk;
	MTLFunction();
	~MTLFunction() override;
};
struct MTLLibrary final : NSObject
{
	std::shared_ptr<void> source; // MslLibrary
	std::map<std::string, id<MTLFunction>> functions;
	id<MTLFunction> newFunctionWithName(const id<NSString> &name);
};

struct MTLVertexAttributeDescriptor
{
	MTLVertexFormat format = MTLVertexFormatInvalid;
	NSUInteger offset = 0u, bufferIndex = 0u;
};
struct MTLVertexBufferLayoutDescriptor
{
	NSUInteger stride = 0u, stepRate = 1u;
	MTLVertexStepFunction stepFunction = MTLVertexStepFunctionPerVertex;
};
struct MTLVertexDescriptor final : NSObject
{
	std::array<MTLVertexAttributeDescriptor, 16> attributes = {};
	std::array<MTLVertexBufferLayoutDescriptor, 8> layouts = {};
	static id<MTLVertexDescriptor> vertexDescriptor() { return new MTLVertexDescriptor; }
};
struct MTLRenderPipelineColorAttachmentDescriptor
{
	MTLPixelFormat pixelFormat = MTLPixelFormatInvalid;
	bool blendingEnabled = false;
	MTLBlendFactor sourceRGBBlendFactor = MTLBlendFactorOne, destinationRGBBlendFactor = MTLBlendFactorZero, sourceAlphaBlendFactor = MTLBlendFactorOne,
		destinationAlphaBlendFactor = MTLBlendFactorZero;
	MTLBlendOperation rgbBlendOperation = MTLBlendOperationAdd, alphaBlendOperation = MTLBlendOperationAdd;
	MTLColorWriteMask writeMask = MTLColorWriteMaskAll;
};
struct MTLRenderPipelineDescriptor final : NSObject
{
	id<MTLFunction> vertexFunction, fragmentFunction;
	id<MTLVertexDescriptor> vertexDescriptor;
	std::array<MTLRenderPipelineColorAttachmentDescriptor, 4> colorAttachments = {};
	MTLPixelFormat depthAttachmentPixelFormat = MTLPixelFormatInvalid, stencilAttachmentPixelFormat = MTLPixelFormatInvalid;
	NSUInteger rasterSampleCount = 1u;
	static id<MTLRenderPipelineDescriptor> new_() { return new MTLRenderPipelineDescriptor; }
	static id<MTLRenderPipelineDescriptor> alloc_() { return new_(); }
	id<MTLRenderPipelineDescriptor> init() { return this; }
};
struct MTLRenderPipelineState final : NSObject
{
	std::unique_ptr<VkPartsOfPipeline> vk;
	MTLRenderPipelineState();
	~MTLRenderPipelineState() override;
};

// ---------------------------------------------------------------------------
// Ray tracing
// ---------------------------------------------------------------------------

struct MTLAccelerationStructure final : MTLResource
{
	NSUInteger size = 0u;
	uint64_t vk = 0u;      // VkAccelerationStructureKHR
	uint64_t address = 0u;
	id<MTLBuffer> store;
	~MTLAccelerationStructure() override;
};
struct MTLAccelerationStructureTriangleGeometryDescriptor final : NSObject
{
	id<MTLBuffer> vertexBuffer, indexBuffer, transformationMatrixBuffer;
	NSUInteger vertexBufferOffset = 0u, vertexStride = 0u, indexBufferOffset = 0u, triangleCount = 0u, transformationMatrixBufferOffset = 0u;
	MTLAttributeFormat vertexFormat = MTLAttributeFormatFloat3;
	MTLIndexType indexType = MTLIndexTypeUInt32;
	bool opaque = true;
	static id<MTLAccelerationStructureTriangleGeometryDescriptor> descriptor() { return new MTLAccelerationStructureTriangleGeometryDescriptor; }
};
struct MTLAccelerationStructureDescriptor : NSObject
{
	MTLAccelerationStructureUsage usage = MTLAccelerationStructureUsageNone;
};
struct FamGeometries
{
	std::vector<id<MTLAccelerationStructureTriangleGeometryDescriptor>> items;
	FamGeometries() = default;
	template <class L> FamGeometries(const id<L> &l) : items(l->items) {}
};
struct MTLPrimitiveAccelerationStructureDescriptor final : MTLAccelerationStructureDescriptor
{
	FamGeometries geometryDescriptors;
	static id<MTLPrimitiveAccelerationStructureDescriptor> descriptor() { return new MTLPrimitiveAccelerationStructureDescriptor; }
};
struct MTLInstanceAccelerationStructureDescriptor final : MTLAccelerationStructureDescriptor
{
	id<NSMutableArray<id<MTLAccelerationStructure>>> instancedAccelerationStructures;
	NSUInteger instanceCount = 0u;
	id<MTLBuffer> instanceDescriptorBuffer;
	MTLAccelerationStructureInstanceDescriptorType instanceDescriptorType = MTLAccelerationStructureInstanceDescriptorTypeDefault;
	static id<MTLInstanceAccelerationStructureDescriptor> descriptor() { return new MTLInstanceAccelerationStructureDescriptor; }
};

// ---------------------------------------------------------------------------
// Drawing
// ---------------------------------------------------------------------------

struct MTLCounterSet final : NSObject
{
	id<NSString> name;
};
#define MTLCommonCounterSetTimestamp nsText("timestamp")
struct MTLCounterSampleBufferDescriptor final : NSObject
{
	id<MTLCounterSet> counterSet;
	NSUInteger sampleCount = 0u;
	MTLStorageMode storageMode = MTLStorageModeShared;
	static id<MTLCounterSampleBufferDescriptor> new_() { return new MTLCounterSampleBufferDescriptor; }
};
struct MTLCounterSampleBuffer final : NSObject
{
	uint64_t vk = 0u; // VkQueryPool
	uint32_t count = 0u;
	~MTLCounterSampleBuffer() override;
	id<NSData> resolveCounterRange(NSRange range); // and makes them ready for use again
};

struct MTLRenderPassColorAttachmentDescriptor
{
	id<MTLTexture> texture, resolveTexture;
	NSUInteger level = 0u;
	MTLLoadAction loadAction = MTLLoadActionDontCare;
	MTLStoreAction storeAction = MTLStoreActionStore;
	MTLClearColor clearColor = { 0.0, 0.0, 0.0, 1.0 };
};
struct MTLRenderPassDepthAttachmentDescriptor
{
	id<MTLTexture> texture;
	NSUInteger level = 0u;
	MTLLoadAction loadAction = MTLLoadActionClear;
	MTLStoreAction storeAction = MTLStoreActionDontCare;
	double clearDepth = 1.0;
};
struct MTLRenderPassStencilAttachmentDescriptor
{
	id<MTLTexture> texture;
	NSUInteger level = 0u;
	MTLLoadAction loadAction = MTLLoadActionClear;
	MTLStoreAction storeAction = MTLStoreActionDontCare;
	uint32_t clearStencil = 0u;
};
struct MTLRenderPassSampleBufferAttachmentDescriptor
{
	id<MTLCounterSampleBuffer> sampleBuffer;
	NSUInteger startOfVertexSampleIndex = MTLCounterDontSample, endOfVertexSampleIndex = MTLCounterDontSample, startOfFragmentSampleIndex = MTLCounterDontSample,
		endOfFragmentSampleIndex = MTLCounterDontSample;
};
struct MTLRenderPassDescriptor final : NSObject
{
	std::array<MTLRenderPassColorAttachmentDescriptor, 4> colorAttachments;
	MTLRenderPassDepthAttachmentDescriptor depthAttachment;
	MTLRenderPassStencilAttachmentDescriptor stencilAttachment;
	std::array<MTLRenderPassSampleBufferAttachmentDescriptor, 1> sampleBufferAttachments;
	const char *label = nullptr; // (Metal has none) its name in a crash report; must last
	static id<MTLRenderPassDescriptor> renderPassDescriptor() { return new MTLRenderPassDescriptor; }
};

struct MTLCommandBuffer;
struct CAMetalDrawable;

struct MTLRenderCommandEncoder final : NSObject
{
	struct State;
	std::unique_ptr<State> s;
	MTLRenderCommandEncoder();
	~MTLRenderCommandEncoder() override;

	void setRenderPipelineState(const id<MTLRenderPipelineState> &p);
	void setDepthStencilState(const id<MTLDepthStencilState> &d);
	void setCullMode(MTLCullMode m);
	void setFrontFacingWinding(MTLWinding w);
	void setTriangleFillMode(MTLTriangleFillMode m);
	void setDepthClipMode(MTLDepthClipMode m);
	void setDepthBias_slopeScale_clamp(float bias, float slope, float clamp);
	void setStencilReferenceValue(uint32_t v);
	void setViewport(const MTLViewport &v);
	void setScissorRect(const MTLScissorRect &r);
	void setVertexBuffer_offset_atIndex(const id<MTLBuffer> &b, NSUInteger offset, NSUInteger index);
	void setVertexBytes_length_atIndex(const void *bytes, NSUInteger length, NSUInteger index);
	void setVertexTexture_atIndex(const id<MTLTexture> &t, NSUInteger index);
	void setVertexSamplerState_atIndex(const id<MTLSamplerState> &s, NSUInteger index);
	void setFragmentBuffer_offset_atIndex(const id<MTLBuffer> &b, NSUInteger offset, NSUInteger index);
	void setFragmentBytes_length_atIndex(const void *bytes, NSUInteger length, NSUInteger index);
	void setFragmentTexture_atIndex(const id<MTLTexture> &t, NSUInteger index);
	void setFragmentSamplerState_atIndex(const id<MTLSamplerState> &s, NSUInteger index);
	void setFragmentAccelerationStructure_atBufferIndex(const id<MTLAccelerationStructure> &a, NSUInteger index);
	void useResources_count_usage_stages(const id<MTLResource> *, NSUInteger, MTLResourceUsage, MTLRenderStages) {} // (everything is always there)
	void setDepthStoreAction(MTLStoreAction) {}   // (always kept: graphics cards with memory of their own gain
	void setStencilStoreAction(MTLStoreAction) {} // nothing by leaving it out)
	void drawPrimitives_vertexStart_vertexCount(MTLPrimitiveType type, NSUInteger start, NSUInteger count);
	void drawPrimitives_vertexStart_vertexCount_instanceCount(MTLPrimitiveType type, NSUInteger start, NSUInteger count, NSUInteger instances);
	void drawIndexedPrimitives_indexCount_indexType_indexBuffer_indexBufferOffset(MTLPrimitiveType type, NSUInteger count, MTLIndexType index, const id<MTLBuffer> &b, NSUInteger offset);
	void drawIndexedPrimitives_indexCount_indexType_indexBuffer_indexBufferOffset_instanceCount_baseVertex_baseInstance(MTLPrimitiveType type, NSUInteger count,
		MTLIndexType index, const id<MTLBuffer> &b, NSUInteger offset, NSUInteger instances, NSInteger baseVertex, NSUInteger baseInstance);
	void endEncoding();
};

struct MTLBlitCommandEncoder final : NSObject
{
	id<MTLCommandBuffer> owner;
	bool open = false;
	~MTLBlitCommandEncoder() override;
	void fillBuffer_range_value(const id<MTLBuffer> &b, NSRange range, uint8_t value);
	void copyFromBuffer_sourceOffset_toBuffer_destinationOffset_size(const id<MTLBuffer> &a, NSUInteger ao, const id<MTLBuffer> &b, NSUInteger bo, NSUInteger size);
	void copyFromBuffer_sourceOffset_sourceBytesPerRow_sourceBytesPerImage_sourceSize_toTexture_destinationSlice_destinationLevel_destinationOrigin(const id<MTLBuffer> &b,
		NSUInteger offset, NSUInteger rowBytes, NSUInteger imageBytes, MTLSize size, const id<MTLTexture> &t, NSUInteger slice, NSUInteger level, MTLOrigin origin);
	void copyFromTexture_sourceSlice_sourceLevel_sourceOrigin_sourceSize_toBuffer_destinationOffset_destinationBytesPerRow_destinationBytesPerImage(const id<MTLTexture> &t,
		NSUInteger slice, NSUInteger level, MTLOrigin origin, MTLSize size, const id<MTLBuffer> &b, NSUInteger offset, NSUInteger rowBytes, NSUInteger imageBytes);
	void copyFromTexture_sourceSlice_sourceLevel_sourceOrigin_sourceSize_toBuffer_destinationOffset_destinationBytesPerRow_destinationBytesPerImage_options(
		const id<MTLTexture> &t, NSUInteger slice, NSUInteger level, MTLOrigin origin, MTLSize size, const id<MTLBuffer> &b, NSUInteger offset, NSUInteger rowBytes,
		NSUInteger imageBytes, MTLBlitOption option);
	void copyFromTexture_sourceSlice_sourceLevel_sourceOrigin_sourceSize_toTexture_destinationSlice_destinationLevel_destinationOrigin(const id<MTLTexture> &a, NSUInteger as,
		NSUInteger al, MTLOrigin ao, MTLSize size, const id<MTLTexture> &b, NSUInteger bs, NSUInteger bl, MTLOrigin bo);
	void copyFromTexture_toTexture(const id<MTLTexture> &a, const id<MTLTexture> &b);
	void generateMipmapsForTexture(const id<MTLTexture> &t);
	void endEncoding();
};

// Sums on the graphics card. Unlike the rest these take their shader as GLSL: buffers at (set = 0, binding = 0, 1, ...),
// and up to 64 bytes of numbers as push constants.
struct VkPartsOfSum;
struct MTLComputePipelineState final : NSObject
{
	std::unique_ptr<VkPartsOfSum> vk;
	MTLComputePipelineState();
	~MTLComputePipelineState() override;
};
struct MTLComputeCommandEncoder final : NSObject
{
	id<MTLCommandBuffer> owner;
	id<MTLComputePipelineState> pipeline;
	std::array<id<MTLBuffer>, 8> buffers;
	std::array<uint8_t, 64> numbers = {};
	bool open = false;
	~MTLComputeCommandEncoder() override;
	void setComputePipelineState(const id<MTLComputePipelineState> &p) { pipeline = p; }
	void setBuffer_atIndex(const id<MTLBuffer> &b, NSUInteger index) { if (index < buffers.size()) buffers[index] = b; }
	void setNumbers(const void *bytes, NSUInteger length) { std::memcpy(numbers.data(), bytes, (std::min)(length, static_cast<NSUInteger>(numbers.size()))); }
	void dispatchGroups(uint32_t x, uint32_t y, uint32_t z); // each sees what the ones before wrote
	void endEncoding();
};

struct MTLAccelerationStructureCommandEncoder final : NSObject
{
	id<MTLCommandBuffer> owner;
	bool open = false;
	~MTLAccelerationStructureCommandEncoder() override;
	void buildAccelerationStructure_descriptor_scratchBuffer_scratchBufferOffset(const id<MTLAccelerationStructure> &a, const id<MTLPrimitiveAccelerationStructureDescriptor> &d,
		const id<MTLBuffer> &scratch, NSUInteger offset);
	void buildAccelerationStructure_descriptor_scratchBuffer_scratchBufferOffset(const id<MTLAccelerationStructure> &a, const id<MTLInstanceAccelerationStructureDescriptor> &d,
		const id<MTLBuffer> &scratch, NSUInteger offset);
	void endEncoding();
};

struct MTLCommandBuffer final : NSObject
{
	std::unique_ptr<VkPartsOfCommandBuffer> vk;
	std::vector<std::function<void(id<MTLCommandBuffer>)>> handlers;
	id<CAMetalDrawable> shown;
	std::mutex mutex;
	std::condition_variable finished;
	bool committed = false, done = false;
	bool failed = false; // (settled once it is done)
	double GPUStartTime = 0.0, GPUEndTime = 0.0; // seconds
	MTLCommandBuffer();
	~MTLCommandBuffer() override;
	id<MTLRenderCommandEncoder> renderCommandEncoderWithDescriptor(const id<MTLRenderPassDescriptor> &d);
	id<MTLBlitCommandEncoder> blitCommandEncoder();
	id<MTLAccelerationStructureCommandEncoder> accelerationStructureCommandEncoder();
	id<MTLComputeCommandEncoder> computeCommandEncoder();
	void addCompletedHandler(std::function<void(id<MTLCommandBuffer>)> f) { handlers.push_back(std::move(f)); }
	void presentDrawable(const id<CAMetalDrawable> &d);
	void commit();
	void waitUntilCompleted();
};
struct MTLCommandQueue final : NSObject
{
	id<MTLCommandBuffer> commandBuffer();
};

struct MTLDevice final : NSObject
{
	uint32_t which = 0u; // the number of the graphics card
	id<NSString> name;
	bool isHeadless = false, hasUnifiedMemory = false, isLowPower = false, supportsRaytracing = false, supportsRaytracingFromRender = false, supportsBCTextureCompression = true;
	uint64_t recommendedMaxWorkingSetSize = 0u;
	id<NSArray<id<MTLCounterSet>>> counterSets;

	bool respondsToSelector(const id<NSString> &) const { return true; }
	bool supportsFamily(MTLGPUFamily) const { return true; }
	bool supportsTextureSampleCount(NSUInteger n) const;
	bool supportsCounterSampling(MTLCounterSamplingPoint) const;
	uint64_t currentAllocatedSize() const;
	id<MTLCommandQueue> newCommandQueue();
	id<MTLBuffer> newBufferWithLength_options(NSUInteger length, MTLResourceOptions options);
	id<MTLBuffer> newBufferWithBytes_length_options(const void *bytes, NSUInteger length, MTLResourceOptions options);
	id<MTLTexture> newTextureWithDescriptor(const id<MTLTextureDescriptor> &d);
	id<MTLSamplerState> newSamplerStateWithDescriptor(const id<MTLSamplerDescriptor> &d);
	id<MTLDepthStencilState> newDepthStencilStateWithDescriptor(const id<MTLDepthStencilDescriptor> &d);
	id<MTLLibrary> newLibraryWithSource_options_error(const id<NSString> &source, const id<MTLCompileOptions> &options, id<NSError> *error);
	id<MTLRenderPipelineState> newRenderPipelineStateWithDescriptor_error(const id<MTLRenderPipelineDescriptor> &d, id<NSError> *error);
	bool hasLongIntegers(); // 64-bit whole numbers in shaders
	id<MTLComputePipelineState> newComputePipelineStateWithGlsl(const std::string &glsl, uint32_t buffers, std::string &error);
	id<MTLCounterSampleBuffer> newCounterSampleBufferWithDescriptor_error(const id<MTLCounterSampleBufferDescriptor> &d, id<NSError> *error);
	MTLAccelerationStructureSizes accelerationStructureSizesWithDescriptor(const id<MTLPrimitiveAccelerationStructureDescriptor> &d);
	MTLAccelerationStructureSizes accelerationStructureSizesWithDescriptor(const id<MTLInstanceAccelerationStructureDescriptor> &d);
	id<MTLAccelerationStructure> newAccelerationStructureWithSize(NSUInteger size);
};
id<NSArray<id<MTLDevice>>> MTLCopyAllDevices();
id<MTLDevice> MTLCreateSystemDefaultDevice();
// Not of Metal: a sentence for the player on why there is no such device; empty if there is one.
std::string famWhyNoDevice();
// How often the card had no more memory for us since the last call, and how long it took to say so.
uint64_t famTakeRefusals(double &milliseconds);

// ---------------------------------------------------------------------------
// The window
// ---------------------------------------------------------------------------

struct CAMetalLayer;
struct CAMetalDrawable final : NSObject
{
	id<MTLTexture> texture;
	id<CAMetalLayer> layer;
	uint32_t image = 0u;
	uint64_t acquired = 0u, rendered = 0u; // VkSemaphore
	uint64_t chain = 0u;                   // VkSwapchainKHR
	bool used = false;                     // sent to the screen
	~CAMetalDrawable() override;
};
struct CAMetalLayer final : NSObject
{
	id<MTLDevice> device;
	MTLPixelFormat pixelFormat = MTLPixelFormatBGRA8Unorm;
	bool framebufferOnly = true, displaySyncEnabled = true;
	CGSize drawableSize;
	CGFloat contentsScale = 1.0;
	std::unique_ptr<VkPartsOfLayer> vk;
	CAMetalLayer();
	~CAMetalLayer() override;
	static id<CAMetalLayer> layerForWindow(SDL_Window *window);
	id<CAMetalDrawable> nextDrawable();
};

// ---------------------------------------------------------------------------
// Temporal upscaling (in place of MetalFX): TemporalUpscaler.cpp
// ---------------------------------------------------------------------------

struct MTLFXTemporalScaler final : NSObject
{
	struct State;
	std::unique_ptr<State> s;
	MTLPixelFormat depthTextureFormat = MTLPixelFormatInvalid;
	MTLTextureUsage outputTextureUsage = MTLTextureUsageRenderTarget;
	id<MTLTexture> colorTexture, depthTexture, motionTexture, outputTexture;
	NSUInteger inputContentWidth = 0u, inputContentHeight = 0u;
	float jitterOffsetX = 0.0f, jitterOffsetY = 0.0f, motionVectorScaleX = 1.0f, motionVectorScaleY = 1.0f;
	bool reset = false, depthReversed = false;
	MTLFXTemporalScaler();
	~MTLFXTemporalScaler() override;
	void encodeToCommandBuffer(const id<MTLCommandBuffer> &cb);
};
struct MTLFXTemporalScalerDescriptor final : NSObject
{
	MTLPixelFormat colorTextureFormat = MTLPixelFormatInvalid, depthTextureFormat = MTLPixelFormatInvalid, motionTextureFormat = MTLPixelFormatInvalid,
		outputTextureFormat = MTLPixelFormatInvalid;
	NSUInteger inputWidth = 0u, inputHeight = 0u, outputWidth = 0u, outputHeight = 0u;
	bool autoExposureEnabled = false;
	static bool supportsDevice(const id<MTLDevice> &) { return true; }
	static id<MTLFXTemporalScalerDescriptor> new_() { return new MTLFXTemporalScalerDescriptor; }
	id<MTLFXTemporalScaler> newTemporalScalerWithDevice(const id<MTLDevice> &device);
};
