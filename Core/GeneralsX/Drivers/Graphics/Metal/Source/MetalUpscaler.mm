// Fire & Manoeuvre: the AI texture upscaling network on the graphics card (Metal compute).
//
// Runs FamUpscale::Model's layers with exactly the same whole-number arithmetic as
// FamUpscale::runNetworkCPU (the reference), so both give the same bytes.
//
// The sums use the graphics card's 8x8 matrix units in 32-bit floating point. That is still
// exact: values are whole numbers (between layers at most 16383, weights at most 127), and each
// 8x8x8 multiply sums 8 products, at most 8 * 127 * 16383 = 16,645,128 < 2^24, so every partial
// sum is a whole number floating point holds exactly, in any order. Each block's result is added
// into whole-number (32-bit) sums. On start the runner checks itself against the processor
// reference and stands down (the processor does the work) if anything differs.

#import <Metal/Metal.h>

#include "GraphicsDriver/FamUpscaler.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <deque>
#include <mutex>
#include <thread>
#include <vector>

#include <pthread.h>
#include <sys/qos.h>

namespace
{

namespace U = GeneralsX::Graphics::FamUpscale;

struct LayerParams
{
	uint32_t w, h, in, out;     // channels in eights (the input's three padded with zeros)
	uint32_t yStart;            // first row of this slice
	int32_t clampMax;
	uint32_t weights, ints, longs, pad;  // where the layer's numbers start
};

// Tensors are stored with a one-pixel border of zeros (the network's zero padding), as floats
// holding whole numbers, channels last: (w + 2) * (h + 2) * channels.
const char *kSource = R"MSL(
#include <metal_stdlib>
#include <metal_simdgroup_matrix>
using namespace metal;

struct LayerParams
{
    uint w, h, in, out;
    uint yStart;
    int clampMax;
    uint weights, ints, longs, pad;
};

static inline float fam_finish(int acc, uint oc, device const int *ints, device const long *longs, constant LayerParams &p)
{
    const int sh = ints[p.out + oc];
    long v = (longs[oc] + long(acc) * long(ints[oc]) + (long(1) << (sh - 1))) >> sh;
    if (v < 0)
        v = (v * long(ints[2u * p.out + oc]) + 32768) >> 16;
    return float(int(clamp(v, long(-p.clampMax), long(p.clampMax))));
}

// One simdgroup per 8 pixels of a row and all output channels. NM: output channels / 8, fixed
// so the sums stay in registers.
template <uint NM>
kernel void fam_layer(device const float *src [[buffer(0)]],
                      device float *dst [[buffer(1)]],
                      device const float *allWeights [[buffer(2)]],
                      device const int *allInts [[buffer(3)]],
                      device const long *allLongs [[buffer(4)]],
                      constant LayerParams &p [[buffer(5)]],
                      device const float *indexOf [[buffer(6)]],
                      uint2 tg [[threadgroup_position_in_grid]],
                      uint sg [[simdgroup_index_in_threadgroup]])
{
    const uint block = tg.x * 4u + sg;
    const int y = int(tg.y + p.yStart);
    if (block >= (p.w + 7u) / 8u || y >= int(p.h))
        return;
    // the last block of a row overlaps the one before when the width is not a multiple of 8
    const int x0 = min(int(block * 8u), int(p.w) - 8);
    const int stride = int(p.w) + 2;
    device const float *weights = allWeights + p.weights;
    device const int *ints = allInts + p.ints;
    device const long *longs = allLongs + p.longs;

    // which two elements of each 8x8 block this thread holds
    simdgroup_float8x8 im;
    simdgroup_load(im, indexOf, 8);
    const uint e0 = uint(im.thread_elements()[0]), e1 = uint(im.thread_elements()[1]);
    const uint pi0 = e0 / 8u, oj0 = e0 % 8u, pi1 = e1 / 8u, oj1 = e1 % 8u;

    int acc0[NM], acc1[NM];
    for (uint m = 0; m < NM; ++m)
        acc0[m] = acc1[m] = 0;
    for (uint k = 0; k < 9u; ++k)
    {
        device const float *a = src + uint((y + int(k / 3u)) * stride + x0 + int(k % 3u)) * p.in;
        device const float *wk = weights + k * p.in * p.out;
        for (uint c0 = 0; c0 < p.in; c0 += 8u)
        {
            simdgroup_float8x8 A;
            simdgroup_load(A, a + c0, p.in);
            for (uint m = 0; m < NM; ++m)
            {
                simdgroup_float8x8 B, C;
                simdgroup_load(B, wk + c0 * p.out + m * 8u, p.out);
                simdgroup_multiply(C, A, B);
                acc0[m] += int(C.thread_elements()[0]);
                acc1[m] += int(C.thread_elements()[1]);
            }
        }
    }
    const uint px0 = uint((y + 1) * stride + x0 + int(pi0) + 1), px1 = uint((y + 1) * stride + x0 + int(pi1) + 1);
    for (uint m = 0; m < NM; ++m)
    {
        dst[px0 * p.out + m * 8u + oj0] = fam_finish(acc0[m], m * 8u + oj0, ints, longs, p);
        dst[px1 * p.out + m * 8u + oj1] = fam_finish(acc1[m], m * 8u + oj1, ints, longs, p);
    }
}

template [[host_name("fam_layer48")]] kernel void fam_layer<6>(device const float *, device float *, device const float *,
    device const int *, device const long *, constant LayerParams &, device const float *, uint2, uint);
template [[host_name("fam_layer64")]] kernel void fam_layer<8>(device const float *, device float *, device const float *,
    device const int *, device const long *, constant LayerParams &, device const float *, uint2, uint);
)MSL";

// The system lets a low-priority thread's short sleeps run on by tens of milliseconds (to save
// power), which would make the gentle pace three times slower than meant. This thread does next
// to nothing but wait here, so it keeps time at a normal priority for as long as that lasts.
struct KeepTime
{
	qos_class_t before = QOS_CLASS_UNSPECIFIED;
	KeepTime()
	{
		int relative = 0;
		pthread_get_qos_class_np(pthread_self(), &before, &relative);
		pthread_set_qos_class_self_np(QOS_CLASS_USER_INITIATED, 0);
	}
	~KeepTime() { pthread_set_qos_class_self_np(before == QOS_CLASS_UNSPECIFIED ? QOS_CLASS_DEFAULT : before, 0); }
};

class Runner
{
public:
	explicit Runner(id<MTLDevice> device) : m_device(device) {}

	bool run(const U::Model &m, const int16_t *rgb, uint32_t w, uint32_t h, std::vector<int16_t> &out48, bool gently)
	{
		std::lock_guard<std::mutex> lock(m_mutex);
		if (m_failed || !prepare(m))
			return false;
		const KeepTime keepTime;
		return runLocked(m, rgb, w, h, out48, gently);
	}

private:
	id<MTLBuffer> room(id<MTLBuffer> have, size_t bytes)
	{
		return have && have.length >= bytes ? have : [m_device newBufferWithLength:bytes options:MTLResourceStorageModeShared];
	}

	bool runLocked(const U::Model &m, const int16_t *rgb, uint32_t w, uint32_t h, std::vector<int16_t> &out48, bool background)
	{
		if (w < 8 || h < 1 || w > 1024 || h > 1024)
			return false;
		@autoreleasepool
		{
			const size_t cells = size_t(w + 2) * (h + 2);
			m_input = room(m_input, cells * 8 * 4);
			m_a = room(m_a, cells * 64 * 4);
			m_b = room(m_b, cells * 64 * 4);
			if (!m_input || !m_a || !m_b)
				return false;
			float *in = static_cast<float *>(m_input.contents);
			std::memset(in, 0, cells * 8 * 4);
			for (uint32_t y = 0; y < h; ++y)
				for (uint32_t x = 0; x < w; ++x)
					for (int c = 0; c < 3; ++c)
						in[(size_t(y + 1) * (w + 2) + x + 1) * 8 + c] = float(rgb[(size_t(y) * w + x) * 3 + c]);

			// The work goes in slices, each its own command buffer, so the game's frames get the
			// graphics card in between. At full speed a few are queued at once; gently, each takes
			// about a millisecond and a half and the next follows no sooner than ten times that
			// later (waiting behind the game's frames included), so the share taken stays at a
			// tenth on a slower card too.
			constexpr double kFullSlice = 4.0e9, kGentleMs = 1.5, kGentleShare = 0.1;
			bool gently = background && !U::inAHurry();
			auto lastSent = std::chrono::steady_clock::now();
			std::deque<id<MTLCommandBuffer>> flying;
			auto waitOne = [&]() -> bool {
				id<MTLCommandBuffer> cb = flying.front();
				flying.pop_front();
				[cb waitUntilCompleted];
				if (cb.status == MTLCommandBufferStatusCompleted)
				{
					m_lastMs = (cb.GPUEndTime - cb.GPUStartTime) * 1000.0;
					return true;
				}
				std::fprintf(stderr, "[F&M] AI upscaling on the graphics card failed: %s\n",
					cb.error ? [[cb.error localizedDescription] UTF8String] : "unknown");
				return false;
			};
			id<MTLCommandBuffer> cb = [m_queue commandBuffer];
			{
				// zeros around every tensor
				id<MTLBlitCommandEncoder> blit = [cb blitCommandEncoder];
				[blit fillBuffer:m_a range:NSMakeRange(0, cells * 64 * 4) value:0];
				[blit fillBuffer:m_b range:NSMakeRange(0, cells * 64 * 4) value:0];
				[blit endEncoding];
			}
			id<MTLComputeCommandEncoder> enc = nil;
			double work = 0;
			auto send = [&]() -> bool {
				[enc endEncoding];
				enc = nil;
				[cb commit];
				flying.push_back(cb);
				cb = nil;
				gently = background && !U::inAHurry();
				bool ok = true;
				while (ok && flying.size() > (gently ? 0u : 2u))
					ok = waitOne();
				if (ok && gently)
				{
					m_gentleSlice = std::clamp(m_gentleSlice * std::clamp(kGentleMs / std::max(m_lastMs, 0.05), 0.5, 1.5), 1.0e8, kFullSlice);
					const double cycleMs = std::clamp(m_lastMs / kGentleShare, 2.0, 100.0);
					std::this_thread::sleep_until(lastSent + std::chrono::microseconds(int64_t(cycleMs * 1000.0)));
					lastSent = std::chrono::steady_clock::now();
				}
				work = 0;
				return ok;
			};
			id<MTLBuffer> src = m_input, dst = m_a;
			for (size_t i = 0; i < m.layers.size(); ++i)
			{
				LayerParams p = m_layout[i];
				p.w = w;
				p.h = h;
				const double rowWork = double(w) * p.in * p.out * 9.0;
				for (uint32_t y0 = 0; y0 < h;)
				{
					const double slice = gently ? m_gentleSlice : kFullSlice;
					const uint32_t rows = std::min(h - y0, uint32_t(std::max(1.0, (slice - work) / rowWork)));
					if (!cb)
						cb = [m_queue commandBuffer];
					if (!enc)
						enc = [cb computeCommandEncoder]; // (serial: each dispatch sees the ones before)
					[enc setComputePipelineState:p.out == 64 ? m_layer64 : m_layer48];
					[enc setBuffer:src offset:0 atIndex:0];
					[enc setBuffer:dst offset:0 atIndex:1];
					[enc setBuffer:m_weights offset:0 atIndex:2];
					[enc setBuffer:m_ints offset:0 atIndex:3];
					[enc setBuffer:m_longs offset:0 atIndex:4];
					p.yStart = y0;
					[enc setBytes:&p length:sizeof(p) atIndex:5];
					[enc setBuffer:m_indexOf offset:0 atIndex:6];
					[enc dispatchThreadgroups:MTLSizeMake(((w + 7) / 8 + 3) / 4, rows, 1) threadsPerThreadgroup:MTLSizeMake(m_simd * 4, 1, 1)];
					y0 += rows;
					work += rowWork * rows;
					if (work >= slice * 0.99 && !send())
						return false;
				}
				src = dst;
				dst = (dst == m_a) ? m_b : m_a;
			}
			if (enc && !send())
				return false;
			while (!flying.empty())
				if (!waitOne())
					return false;
			const float *res = static_cast<const float *>(src.contents);
			out48.resize(size_t(w) * h * 48);
			for (uint32_t y = 0; y < h; ++y)
			{
				const float *row = res + (size_t(y + 1) * (w + 2) + 1) * 48;
				int16_t *o = out48.data() + size_t(y) * w * 48;
				for (size_t k = 0; k < size_t(w) * 48; ++k)
					o[k] = int16_t(row[k]);
			}
		}
		return true;
	}

	bool prepare(const U::Model &m)
	{
		if (m_preparedId == m.id && m_layer64)
			return true;
		@autoreleasepool
		{
			NSError *err = nil;
			MTLCompileOptions *opts = [MTLCompileOptions new];
			opts.mathMode = MTLMathModeSafe;
			id<MTLLibrary> lib = [m_device newLibraryWithSource:[NSString stringWithUTF8String:kSource] options:opts error:&err];
			id<MTLFunction> f64 = lib ? [lib newFunctionWithName:@"fam_layer64"] : nil;
			id<MTLFunction> f48 = lib ? [lib newFunctionWithName:@"fam_layer48"] : nil;
			m_layer64 = f64 ? [m_device newComputePipelineStateWithFunction:f64 error:&err] : nil;
			m_layer48 = f48 ? [m_device newComputePipelineStateWithFunction:f48 error:&err] : nil;
			m_simd = m_layer64 ? m_layer64.threadExecutionWidth : 0;
			// (each thread holds two of a matrix's 64 numbers: simdgroups of 32)
			if (!m_layer64 || !m_layer48 || m_simd != 32 || m_layer48.threadExecutionWidth != 32)
			{
				std::fprintf(stderr, "[F&M] AI upscaling kernels are not usable here: %s\n", err ? [[err localizedDescription] UTF8String] : "simdgroup size");
				m_failed = true;
				return false;
			}
			std::vector<float> weights;
			std::vector<int32_t> ints;
			std::vector<int64_t> longs;
			m_layout.clear();
			for (const U::NetLayer &L : m.layers)
			{
				LayerParams p = {};
				p.in = (L.in + 7) & ~7u;
				p.out = L.out;
				p.clampMax = L.clampMax;
				p.weights = uint32_t(weights.size());
				p.ints = uint32_t(ints.size());
				p.longs = uint32_t(longs.size());
				for (uint32_t k = 0; k < 9; ++k)
					for (uint32_t c = 0; c < p.in; ++c)
						for (uint32_t oc = 0; oc < L.out; ++oc)
							weights.push_back(c < L.in ? float(L.weights[(size_t(k) * L.in + c) * L.out + oc]) : 0.0f);
				ints.insert(ints.end(), L.mul.begin(), L.mul.end());
				ints.insert(ints.end(), L.shift.begin(), L.shift.end());
				ints.insert(ints.end(), L.slope.begin(), L.slope.end());
				longs.insert(longs.end(), L.bias.begin(), L.bias.end());
				m_layout.push_back(p);
			}
			float index[64];
			for (int i = 0; i < 64; ++i)
				index[i] = float(i);
			m_weights = [m_device newBufferWithBytes:weights.data() length:weights.size() * 4 options:MTLResourceStorageModeShared];
			m_ints = [m_device newBufferWithBytes:ints.data() length:ints.size() * 4 options:MTLResourceStorageModeShared];
			m_longs = [m_device newBufferWithBytes:longs.data() length:longs.size() * 8 options:MTLResourceStorageModeShared];
			m_indexOf = [m_device newBufferWithBytes:index length:sizeof(index) options:MTLResourceStorageModeShared];
			m_queue = [m_device newCommandQueue];
			if (!m_weights || !m_ints || !m_longs || !m_indexOf || !m_queue)
			{
				m_failed = true;
				return false;
			}
			m_preparedId = m.id;
		}
		// Check against the processor reference on a small made-up texture (both edges, a width
		// that is not a multiple of 8): any difference and the processor does all the work.
		const uint32_t tw = 45, th = 37;
		std::vector<int16_t> rgb(size_t(tw) * th * 3), cpu, gpu;
		uint32_t seed = 12345;
		for (int16_t &v : rgb)
		{
			seed = seed * 1103515245u + 12345u;
			v = int16_t((seed >> 16) & 255);
		}
		const bool ran = runLocked(m, rgb.data(), tw, th, gpu, false);
		U::runNetworkCPU(m, rgb.data(), tw, th, cpu, std::max(1u, std::thread::hardware_concurrency() / 2));
		if (!ran || gpu != cpu)
		{
			size_t diff = 0;
			for (size_t i = 0; i < std::min(gpu.size(), cpu.size()); ++i)
				diff += gpu[i] != cpu[i];
			std::fprintf(stderr, "[F&M] AI upscaling: the graphics card's results differ from the reference (%s, %zu values); using the processor\n",
				ran ? "ran" : "did not run", diff);
			m_failed = true;
			return false;
		}
		std::fprintf(stderr, "[F&M] AI upscaling: running on the graphics card (checked against the reference)\n");
		return true;
	}

	id<MTLDevice> m_device;
	id<MTLCommandQueue> m_queue = nil;
	id<MTLComputePipelineState> m_layer64 = nil, m_layer48 = nil;
	id<MTLBuffer> m_weights = nil, m_ints = nil, m_longs = nil, m_indexOf = nil;
	id<MTLBuffer> m_input = nil, m_a = nil, m_b = nil;
	std::vector<LayerParams> m_layout;
	NSUInteger m_simd = 0;
	double m_lastMs = 0, m_gentleSlice = 5.0e8;
	uint64_t m_preparedId = 0;
	bool m_failed = false;
	std::mutex m_mutex;
};

Runner *s_runner = nullptr; // never freed: the upscaling worker may use it until exit

} // namespace

// Runs the network on the graphics card (false if it cannot; the caller then uses the processor).
bool famRunMetalNetwork(const U::Model &m, const int16_t *rgb, uint32_t w, uint32_t h, std::vector<int16_t> &out48, bool gently)
{
	return s_runner && s_runner->run(m, rgb, w, h, out48, gently);
}

// Called by the Metal backend once its device is ready.
void famRegisterMetalUpscaler(id<MTLDevice> device)
{
	if (s_runner || !device)
		return;
	s_runner = new Runner(device);
	U::setGpuRunner(famRunMetalNetwork);
}
