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

// Fire & Manoeuvre: the AI texture upscaling network on the graphics card (Vulkan).
// GeneralsX @feature Jarrod Strachan 24/12/2026 The counterpart of MetalUpscaler.mm.
//
// Runs FamUpscale::Model's layers with exactly the same whole-number arithmetic as FamUpscale::runNetworkCPU (the
// reference), so every machine gives the same bytes and no player sees a different picture from another.
//
// The products are summed in 32-bit floating point, where graphics cards are quickest. That is still exact: values are
// whole numbers (between layers at most 16383, weights at most 127), and at most 8 products are added up before the sum
// goes into a whole number: 8 * 127 * 16383 = 16,645,128 < 2^24, which floating point holds exactly, in any order. On
// start the runner checks itself against the reference and stands down (the processor does the work) if anything differs.

#include "MetalOnVulkan.h"

#include "GraphicsDriver/FamUpscaler.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <deque>
#include <mutex>
#include <thread>
#include <vector>

namespace
{

namespace U = GeneralsX::Graphics::FamUpscale;

struct LayerNumbers
{
	uint32_t w = 0u, h = 0u, in = 0u, out = 0u; // channels in fours (the input's three with a zero)
	uint32_t start = 0u, count = 0u;            // which pixels, counted along the rows
	int32_t clampMax = 0;
	uint32_t weights = 0u, ints = 0u, longs = 0u; // where the layer's numbers start
};

// Tensors are stored with a one-pixel border of zeros (the network's zero padding), as floats that hold whole numbers,
// channels last: (w + 2) * (h + 2) * channels / 4 vec4s. OUT: output channels / 4, fixed so the sums stay in registers.
const char *const kSource = R"GLSL(#version 460
#extension GL_ARB_gpu_shader_int64 : require
layout(local_size_x = 64) in;
layout(std430, set = 0, binding = 0) readonly buffer A { vec4 src[]; };
layout(std430, set = 0, binding = 1) writeonly buffer B { vec4 dst[]; };
layout(std430, set = 0, binding = 2) readonly buffer C { mat4 weights[]; };
layout(std430, set = 0, binding = 3) readonly buffer D { int ints[]; };
layout(std430, set = 0, binding = 4) readonly buffer E { int64_t longs[]; };
layout(push_constant) uniform Numbers
{
	uint w, h, inputs, outputs, start, count;
	int clampMax;
	uint weightsAt, intsAt, longsAt;
} p;

float finish(int sum, uint c)
{
	const uint n = p.outputs * 4u;
	const int shift = ints[p.intsAt + n + c];
	int64_t v = (longs[p.longsAt + c] + int64_t(sum) * int64_t(ints[p.intsAt + c]) + (int64_t(1) << (shift - 1))) >> shift;
	if (v < int64_t(0))
		v = (v * int64_t(ints[p.intsAt + 2u * n + c]) + int64_t(32768)) >> 16;
	return float(int(clamp(v, int64_t(-p.clampMax), int64_t(p.clampMax))));
}

void main()
{
	if (gl_GlobalInvocationID.x >= p.count)
		return;
	const uint at = p.start + gl_GlobalInvocationID.x, x = at % p.w, y = at / p.w, row = p.w + 2u;
	ivec4 sum[OUT];
	for (uint m = 0u; m < OUT; ++m)
		sum[m] = ivec4(0);
	for (uint k = 0u; k < 9u; ++k)
	{
		const uint pixel = ((y + k / 3u) * row + x + k % 3u) * p.inputs, w = p.weightsAt + k * p.inputs * OUT;
		for (uint c = 0u; c < p.inputs; c += 2u)
		{
			const vec4 a = src[pixel + c], b = src[pixel + c + 1u];
			for (uint m = 0u; m < OUT; ++m)
			{
				const precise vec4 part = weights[w + c * OUT + m] * a + weights[w + (c + 1u) * OUT + m] * b;
				sum[m] += ivec4(part);
			}
		}
	}
	const uint to = ((y + 1u) * row + x + 1u) * OUT;
	for (uint m = 0u; m < OUT; ++m)
		dst[to + m] = vec4(finish(sum[m].x, m * 4u), finish(sum[m].y, m * 4u + 1u), finish(sum[m].z, m * 4u + 2u), finish(sum[m].w, m * 4u + 3u));
}
)GLSL";

class Runner
{
public:
	explicit Runner(const id<MTLDevice> &device) : m_device(device) {}

	bool run(const U::Model &m, const int16_t *rgb, uint32_t w, uint32_t h, std::vector<int16_t> &out48, bool gently)
	{
		const std::lock_guard<std::mutex> lock(m_mutex);
		return !m_failed && prepare(m) && runLocked(m, rgb, w, h, out48, gently);
	}

private:
	id<MTLBuffer> room(const id<MTLBuffer> &have, size_t bytes, MTLResourceOptions where)
	{
		return have && have->length >= bytes ? have : m_device->newBufferWithLength_options(bytes, where);
	}

	bool runLocked(const U::Model &m, const int16_t *rgb, uint32_t w, uint32_t h, std::vector<int16_t> &out48, bool background)
	{
		if (w < 1u || h < 1u || w > 1024u || h > 1024u)
			return false;
		// Handed over and back through memory the processor reads quickly; the sums are done in the card's own.
		const size_t cells = static_cast<size_t>(w + 2u) * (h + 2u);
		m_handed = room(m_handed, cells * 48u * 4u, MTLResourceStorageModeShared);
		m_input = room(m_input, cells * 8u * 4u, MTLResourceStorageModePrivate);
		m_a = room(m_a, cells * 64u * 4u, MTLResourceStorageModePrivate);
		m_b = room(m_b, cells * 64u * 4u, MTLResourceStorageModePrivate);
		if (!m_handed || !m_input || !m_a || !m_b)
			return false;
		float *in = static_cast<float *>(m_handed->contents);
		std::memset(in, 0, cells * 8u * 4u);
		for (uint32_t y = 0u; y < h; ++y)
			for (uint32_t x = 0u; x < w; ++x)
				for (uint32_t c = 0u; c < 3u; ++c)
					in[(static_cast<size_t>(y + 1u) * (w + 2u) + x + 1u) * 8u + c] = static_cast<float>(rgb[(static_cast<size_t>(y) * w + x) * 3u + c]);

		// The work goes in slices, each its own command buffer, so the game's frames get the graphics card in between. At
		// full speed a few are queued at once; gently, each takes about a millisecond and a half and the next follows no
		// sooner than ten times that later, so the share taken stays at a tenth on a slower card too. A slow card gets
		// smaller slices at full speed as well: Windows restarts the driver after two seconds without an answer.
		// How much fits in that time goes by the quickest work seen: a card that was idle takes a while to wake up, and
		// going by that would make the slices ever smaller without making them any quicker.
		constexpr double kSmallest = 2.0e7, kLargest = 4.0e9, kFirst = 5.0e8, kGentleMs = 1.5, kGentleShare = 0.1, kFullMs = 60.0;
		bool gently = background && !U::inAHurry();
		const auto sliceNow = [&]() { return m_msPerWork > 0.0 ? std::clamp((gently ? kGentleMs : kFullMs) / m_msPerWork, kSmallest, kLargest) : kFirst; };
		auto lastSent = std::chrono::steady_clock::now();
		std::deque<std::pair<id<MTLCommandBuffer>, double>> flying;
		double lastMs = 0.0;
		bool good = true;
		const auto waitOne = [&]()
		{
			const std::pair<id<MTLCommandBuffer>, double> one = flying.front();
			flying.pop_front();
			one.first->waitUntilCompleted();
			good = good && !one.first->failed;
			lastMs = (one.first->GPUEndTime - one.first->GPUStartTime) * 1000.0;
			if (lastMs > 0.3 && one.second > 0.0 && (m_msPerWork <= 0.0 || lastMs / one.second < m_msPerWork))
				m_msPerWork = lastMs / one.second;
		};
		id<MTLCommandBuffer> cb = m_queue->commandBuffer();
		if (!cb)
			return false;
		{
			const id<MTLBlitCommandEncoder> blit = cb->blitCommandEncoder();
			blit->fillBuffer_range_value(m_a, NSMakeRange(0u, cells * 64u * 4u), 0u); // zeros around every tensor
			blit->fillBuffer_range_value(m_b, NSMakeRange(0u, cells * 64u * 4u), 0u);
			blit->copyFromBuffer_sourceOffset_toBuffer_destinationOffset_size(m_handed, 0u, m_input, 0u, cells * 8u * 4u);
			blit->endEncoding();
		}
		id<MTLComputeCommandEncoder> enc;
		double work = 0.0;
		const auto send = [&]()
		{
			if (enc)
				enc->endEncoding();
			enc = nil;
			cb->commit();
			flying.push_back({ cb, work });
			cb = nil;
			gently = background && !U::inAHurry();
			while (flying.size() > (gently ? 0u : 2u))
				waitOne();
			if (gently)
			{
				const double cycleMs = std::clamp(lastMs / kGentleShare, 2.0, 40.0);
				std::this_thread::sleep_until(lastSent + std::chrono::microseconds(static_cast<int64_t>(cycleMs * 1000.0)));
				lastSent = std::chrono::steady_clock::now();
			}
			work = 0.0;
		};
		id<MTLBuffer> src = m_input, dst = m_a;
		for (size_t i = 0; i < m.layers.size(); ++i)
		{
			LayerNumbers p = m_layout[i];
			p.w = w;
			p.h = h;
			const double each = 16.0 * p.in * p.out * 9.0;
			for (uint32_t at = 0u; at < w * h;)
			{
				const double slice = sliceNow();
				p.start = at;
				p.count = (std::min)(w * h - at, (std::max)(64u, static_cast<uint32_t>((std::min)((slice - work) / each, 4.0e6)) & ~63u));
				if (!cb && !(cb = m_queue->commandBuffer()))
					return false;
				if (!enc)
					enc = cb->computeCommandEncoder();
				enc->setComputePipelineState(p.out == 16u ? m_layer64 : m_layer48);
				enc->setBuffer_atIndex(src, 0u);
				enc->setBuffer_atIndex(dst, 1u);
				enc->setBuffer_atIndex(m_weights, 2u);
				enc->setBuffer_atIndex(m_ints, 3u);
				enc->setBuffer_atIndex(m_longs, 4u);
				enc->setNumbers(&p, sizeof(p));
				enc->dispatchGroups((p.count + 63u) / 64u, 1u, 1u);
				at += p.count;
				work += each * p.count;
				if (work >= slice * 0.99)
					send();
			}
			src = dst;
			dst = dst == m_a ? m_b : m_a;
		}
		if (enc)
			enc->endEncoding();
		enc = nil;
		if (!cb && !(cb = m_queue->commandBuffer()))
			return false;
		{
			const id<MTLBlitCommandEncoder> blit = cb->blitCommandEncoder();
			blit->copyFromBuffer_sourceOffset_toBuffer_destinationOffset_size(src, 0u, m_handed, 0u, cells * 48u * 4u);
			blit->endEncoding();
		}
		send();
		while (!flying.empty())
			waitOne();
		if (!good)
			return stop("it stopped answering"); // (what is there is no picture, and would be kept for good)
		const float *res = static_cast<const float *>(m_handed->contents);
		out48.resize(static_cast<size_t>(w) * h * 48u);
		for (uint32_t y = 0u; y < h; ++y)
		{
			const float *row = res + (static_cast<size_t>(y + 1u) * (w + 2u) + 1u) * 48u;
			int16_t *o = out48.data() + static_cast<size_t>(y) * w * 48u;
			for (size_t k = 0; k < static_cast<size_t>(w) * 48u; ++k)
				o[k] = static_cast<int16_t>(row[k]);
		}
		return true;
	}

	// Into the card's own memory.
	id<MTLBuffer> keep(const void *data, size_t bytes)
	{
		const id<MTLBuffer> from = m_device->newBufferWithBytes_length_options(data, bytes, MTLResourceStorageModeShared);
		const id<MTLBuffer> to = m_device->newBufferWithLength_options(bytes, MTLResourceStorageModePrivate);
		const id<MTLCommandBuffer> cb = m_queue->commandBuffer();
		if (!from || !to || !cb)
			return nil;
		const id<MTLBlitCommandEncoder> blit = cb->blitCommandEncoder();
		blit->copyFromBuffer_sourceOffset_toBuffer_destinationOffset_size(from, 0u, to, 0u, bytes);
		blit->endEncoding();
		cb->commit();
		cb->waitUntilCompleted();
		return cb->failed ? id<MTLBuffer>() : to;
	}

	bool stop(const char *why)
	{
		std::fprintf(stderr, "[F&M] AI upscaling cannot run on this graphics card: %s\n", why);
		m_failed = true;
		return false;
	}

	bool prepare(const U::Model &m)
	{
		if (m_preparedId == m.id && m_layer64)
			return true;
		if (!m_device->hasLongIntegers())
			return stop("no 64-bit whole numbers");
		std::string error;
		const auto make = [&](uint32_t out)
		{
			std::string text = kSource;
			const size_t line = text.find('\n') + 1u;
			text.insert(line, "#define OUT " + std::to_string(out) + "u\n");
			return m_device->newComputePipelineStateWithGlsl(text, 5u, error);
		};
		m_layer64 = make(16u);
		m_layer48 = make(12u);
		m_queue = m_device->newCommandQueue();
		if (!m_layer64 || !m_layer48 || !m_queue)
			return stop(error.c_str());
		std::vector<float> weights;
		std::vector<int32_t> ints;
		std::vector<int64_t> longs;
		m_layout.clear();
		for (const U::NetLayer &L : m.layers)
		{
			if ((L.out != 64u && L.out != 48u) || L.in > 64u)
				return stop("an unknown kind of network");
			LayerNumbers p;
			const uint32_t in = (L.in + 7u) & ~7u; // (in eights: two fours are added up at a time)
			p.in = in / 4u;
			p.out = L.out / 4u;
			p.clampMax = L.clampMax;
			p.weights = static_cast<uint32_t>(weights.size() / 16u);
			p.ints = static_cast<uint32_t>(ints.size());
			p.longs = static_cast<uint32_t>(longs.size());
			// blocks of 4 x 4: a column for each input, a row for each output
			for (uint32_t k = 0u; k < 9u; ++k)
				for (uint32_t c = 0u; c < in; c += 4u)
					for (uint32_t oc = 0u; oc < L.out; oc += 4u)
						for (uint32_t i = 0u; i < 4u; ++i)
							for (uint32_t j = 0u; j < 4u; ++j)
								weights.push_back(c + i < L.in ? static_cast<float>(L.weights[(static_cast<size_t>(k) * L.in + c + i) * L.out + oc + j]) : 0.0f);
			ints.insert(ints.end(), L.mul.begin(), L.mul.end());
			ints.insert(ints.end(), L.shift.begin(), L.shift.end());
			ints.insert(ints.end(), L.slope.begin(), L.slope.end());
			longs.insert(longs.end(), L.bias.begin(), L.bias.end());
			m_layout.push_back(p);
		}
		m_weights = keep(weights.data(), weights.size() * 4u);
		m_ints = keep(ints.data(), ints.size() * 4u);
		m_longs = keep(longs.data(), longs.size() * 8u);
		if (!m_weights || !m_ints || !m_longs)
			return stop("not enough memory");
		m_preparedId = m.id;
		// Checked against the processor's reference on a small made-up texture: any difference and the processor does all
		// the work.
		const uint32_t tw = 45u, th = 37u;
		std::vector<int16_t> rgb(static_cast<size_t>(tw) * th * 3u), cpu, gpu;
		uint32_t seed = 12345u;
		for (int16_t &v : rgb)
		{
			seed = seed * 1103515245u + 12345u;
			v = static_cast<int16_t>((seed >> 16) & 255u);
		}
		const bool ran = runLocked(m, rgb.data(), tw, th, gpu, false);
		U::runNetworkCPU(m, rgb.data(), tw, th, cpu, (std::max)(1u, std::thread::hardware_concurrency() / 2u));
		if (!ran || gpu != cpu)
			return stop(ran ? "its results differ from the reference" : "it did not run");
		std::fprintf(stderr, "[F&M] AI upscaling: running on the graphics card (checked against the reference)\n");
		return true;
	}

	id<MTLDevice> m_device;
	id<MTLCommandQueue> m_queue;
	id<MTLComputePipelineState> m_layer64, m_layer48;
	id<MTLBuffer> m_weights, m_ints, m_longs, m_handed, m_input, m_a, m_b;
	std::vector<LayerNumbers> m_layout;
	double m_msPerWork = 0.0; // the quickest seen
	uint64_t m_preparedId = 0u;
	bool m_failed = false;
	std::mutex m_mutex;
};

Runner *s_runner = nullptr; // never freed: the upscaling worker may use it until exit

} // namespace

// Called by the graphics backend once its device is ready.
void famRegisterMetalUpscaler(id<MTLDevice> device)
{
	if (s_runner || !device)
		return;
	s_runner = new Runner(device);
	U::setGpuRunner([](const U::Model &m, const int16_t *rgb, uint32_t w, uint32_t h, std::vector<int16_t> &out48, bool gently)
	{
		return s_runner->run(m, rgb, w, h, out48, gently);
	});
}
