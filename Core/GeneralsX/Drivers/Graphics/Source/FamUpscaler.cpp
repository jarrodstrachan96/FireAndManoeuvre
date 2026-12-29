// Fire & Manoeuvre: AI texture upscaling and material maps with whole-number arithmetic
// (see FamUpscaler.h).

#include "GraphicsDriver/FamLogs.h"
#include "GraphicsDriver/FamModel.h"
#include "GraphicsDriver/FamUpscaler.h"

#include <algorithm>
#include <cmath>
#include <condition_variable>
#include <cstdio>
#include <cstring>
#include <deque>
#include <filesystem>
#include <future>
#include <mutex>
#include <thread>
#include <unordered_set>
#include <cstdarg>
#include <chrono>

#if defined(FAM_HAVE_ZLIB)
#include <zlib.h>
#endif
#if defined(__APPLE__)
#include <pthread.h>
#include <sys/qos.h>
#elif defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif
#if defined(__ARM_NEON) || defined(_M_ARM64)
#include <arm_neon.h>
#elif defined(__SSE2__) || defined(_M_X64)
#include <immintrin.h>
#if defined(_MSC_VER)
#include <intrin.h>
#endif
#endif

namespace GeneralsX::Graphics::FamUpscale
{
namespace
{

// Bumped whenever the way textures or maps are made changes (part of each cached texture's key,
// so old results are never used again).
constexpr uint64_t kMethodVersion = 6;
constexpr uint32_t kTile = 256;
constexpr char kCacheMagic[9] = "FAMTEX4\0"; // changes with the file's layout or the method
constexpr int kFinalShift = 6; // the output is colour * 255 * 64

Model &s_model = *new Model;   // never freed: the worker may still be running at exit
std::mutex s_loadMutex;
NetworkRunner *s_gpuRunner = nullptr;
std::mutex s_runnerMutex;

int64_t nowMs()
{
	return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

std::atomic<int64_t> s_fullSpeedUntil{ 0 }; // steady clock, milliseconds

bool isFullSpeed()
{
	return nowMs() < s_fullSpeedUntil.load();
}

// GeneralsX @bugfix Jarrod Strachan 29/12/2026 The game's own thread stands still while it has tiles enlarged. Each of its
// pictures used to wait for a whole piece of background work, made at a tenth of the card's speed so as not to disturb the
// very game that was waiting: half a minute a picture on an old card, until the player gave up. Now the piece under way is
// finished at full speed, and no other is begun until the game has what it asked for.
std::atomic<int> s_standing{ 0 };
std::atomic<int64_t> s_stoodUntil{ 0 };
constexpr int64_t kStandingGap = 300; // milliseconds: its pictures come one after another

struct Standing
{
	Standing() { s_standing.fetch_add(1); }
	~Standing()
	{
		s_stoodUntil.store(nowMs());
		s_standing.fetch_sub(1);
	}
	Standing(const Standing &) = delete;
	Standing &operator=(const Standing &) = delete;
};

void letTheGameGoFirst()
{
	while (s_standing.load() > 0 || nowMs() - s_stoodUntil.load() < kStandingGap)
		std::this_thread::sleep_for(std::chrono::milliseconds(10));
}

template <typename T>
bool readValue(FILE *f, T &v)
{
	return std::fread(&v, sizeof(T), 1, f) == 1;
}

template <typename T>
bool readArray(FILE *f, std::vector<T> &v, size_t n)
{
	v.resize(n);
	return n == 0 || std::fread(v.data(), sizeof(T), n, f) == n;
}

template <typename F>
void parallelRows(uint32_t h, unsigned threads, F &&fn)
{
	threads = std::max(1u, std::min(threads, h));
	if (threads == 1)
	{
		fn(0u, h, 0u);
		return;
	}
	std::vector<std::thread> pool;
	pool.reserve(threads);
	for (unsigned t = 0; t < threads; ++t)
	{
		const uint32_t y0 = uint32_t(uint64_t(h) * t / threads), y1 = uint32_t(uint64_t(h) * (t + 1) / threads);
		pool.emplace_back([&fn, y0, y1, t] { fn(y0, y1, t); });
	}
	for (std::thread &th : pool)
		th.join();
}

// GeneralsX @performance Jarrod Strachan 26/12/2026 One pixel's sums with the processor's instructions for several numbers
// at once; whole numbers throughout, so they are the same everywhere. a: the taps' inputs (null: outside the texture);
// weights: NetLayer::paired. Two inputs are taken at a time; their weights lie one after the other, or (kSideBySide) in
// turns for each output.
using SumPixel = void (*)(const int16_t *const a[9], const int16_t *weights, uint32_t inputs, uint32_t outputs, int32_t *sums);

#if defined(__ARM_NEON) || defined(_M_ARM64)
template <uint32_t OUT>
void sumOutputs(const int16_t *const a[9], const int16_t *weights, uint32_t inputs, uint32_t outputs, int32_t *sums)
{
	constexpr uint32_t kEights = OUT / 8u;
	int32x4_t lo[kEights], hi[kEights];
	for (uint32_t e = 0; e < kEights; ++e)
		lo[e] = hi[e] = vdupq_n_s32(0);
	for (uint32_t k = 0; k < 9u; ++k)
	{
		if (a[k] == nullptr)
			continue;
		const int16_t *w = weights + size_t(k) * inputs * outputs;
		for (uint32_t c = 0; c < inputs; c += 2u, w += size_t(outputs) * 2u)
		{
			for (uint32_t i = 0; i < 2u; ++i)
			{
				const int16x8_t in = vdupq_n_s16(a[k][c + i]);
				for (uint32_t e = 0; e < kEights; ++e)
				{
					const int16x8_t by = vld1q_s16(w + i * outputs + e * 8u);
					lo[e] = vmlal_s16(lo[e], vget_low_s16(by), vget_low_s16(in));
					hi[e] = vmlal_high_s16(hi[e], by, in);
				}
			}
		}
	}
	for (uint32_t e = 0; e < kEights; ++e)
	{
		vst1q_s32(sums + e * 8u, lo[e]);
		vst1q_s32(sums + e * 8u + 4u, hi[e]);
	}
}
void sumPixel(const int16_t *const a[9], const int16_t *weights, uint32_t inputs, uint32_t outputs, int32_t *sums)
{
	if (outputs == 64u)
		sumOutputs<64u>(a, weights, inputs, outputs, sums);
	else
		sumOutputs<48u>(a, weights, inputs, outputs, sums);
}
constexpr bool kSideBySide = false;
SumPixel bestSum()
{
	return sumPixel;
}
#elif defined(__SSE2__) || defined(_M_X64)
#if defined(_MSC_VER) && !defined(__clang__)
#define FAM_AVX2
#else
#define FAM_AVX2 __attribute__((target("avx2")))
#endif
constexpr bool kSideBySide = true;
int32_t pairOf(const int16_t *a)
{
	int32_t both;
	std::memcpy(&both, a, sizeof(both));
	return both;
}
void sumPixelSse(const int16_t *const a[9], const int16_t *weights, uint32_t inputs, uint32_t outputs, int32_t *sums)
{
	for (uint32_t o = 0; o < outputs; o += 16u)
	{
		__m128i s0 = _mm_setzero_si128(), s1 = s0, s2 = s0, s3 = s0;
		for (uint32_t k = 0; k < 9u; ++k)
		{
			if (a[k] == nullptr)
				continue;
			const int16_t *w = weights + size_t(k) * inputs * outputs + size_t(o) * 2u;
			for (uint32_t c = 0; c < inputs; c += 2u, w += size_t(outputs) * 2u)
			{
				const __m128i both = _mm_set1_epi32(pairOf(a[k] + c)), *at = reinterpret_cast<const __m128i *>(w);
				s0 = _mm_add_epi32(s0, _mm_madd_epi16(both, _mm_loadu_si128(at)));
				s1 = _mm_add_epi32(s1, _mm_madd_epi16(both, _mm_loadu_si128(at + 1)));
				s2 = _mm_add_epi32(s2, _mm_madd_epi16(both, _mm_loadu_si128(at + 2)));
				s3 = _mm_add_epi32(s3, _mm_madd_epi16(both, _mm_loadu_si128(at + 3)));
			}
		}
		__m128i *to = reinterpret_cast<__m128i *>(sums + o);
		_mm_storeu_si128(to, s0);
		_mm_storeu_si128(to + 1, s1);
		_mm_storeu_si128(to + 2, s2);
		_mm_storeu_si128(to + 3, s3);
	}
}
FAM_AVX2 void sumPixelAvx2(const int16_t *const a[9], const int16_t *weights, uint32_t inputs, uint32_t outputs, int32_t *sums)
{
	for (uint32_t o = 0; o < outputs; o += 16u)
	{
		__m256i s0 = _mm256_setzero_si256(), s1 = s0;
		for (uint32_t k = 0; k < 9u; ++k)
		{
			if (a[k] == nullptr)
				continue;
			const int16_t *w = weights + size_t(k) * inputs * outputs + size_t(o) * 2u;
			for (uint32_t c = 0; c < inputs; c += 2u, w += size_t(outputs) * 2u)
			{
				const __m256i both = _mm256_set1_epi32(pairOf(a[k] + c)), *at = reinterpret_cast<const __m256i *>(w);
				s0 = _mm256_add_epi32(s0, _mm256_madd_epi16(both, _mm256_loadu_si256(at)));
				s1 = _mm256_add_epi32(s1, _mm256_madd_epi16(both, _mm256_loadu_si256(at + 1)));
			}
		}
		_mm256_storeu_si256(reinterpret_cast<__m256i *>(sums + o), s0);
		_mm256_storeu_si256(reinterpret_cast<__m256i *>(sums + o) + 1, s1);
	}
}
bool hasAvx2()
{
#if defined(_MSC_VER) && !defined(__clang__)
	int id[4] = {};
	__cpuid(id, 0);
	if (id[0] < 7)
		return false;
	__cpuid(id, 1);
	if ((id[2] & (1 << 27)) == 0 || (_xgetbv(0) & 6u) != 6u) // (the system has to keep the wide registers, too)
		return false;
	__cpuidex(id, 7, 0);
	return (id[1] & (1 << 5)) != 0;
#else
	return __builtin_cpu_supports("avx2") != 0;
#endif
}
SumPixel bestSum()
{
	return hasAvx2() ? sumPixelAvx2 : sumPixelSse;
}
#else
constexpr bool kSideBySide = true;
void sumPixel(const int16_t *const a[9], const int16_t *weights, uint32_t inputs, uint32_t outputs, int32_t *sums)
{
	std::fill(sums, sums + outputs, 0);
	for (uint32_t k = 0; k < 9u; ++k)
	{
		if (a[k] == nullptr)
			continue;
		const int16_t *w = weights + size_t(k) * inputs * outputs;
		for (uint32_t c = 0; c < inputs; c += 2u, w += size_t(outputs) * 2u)
			for (uint32_t o = 0; o < outputs; ++o)
				sums[o] += int32_t(a[k][c]) * w[o * 2u] + int32_t(a[k][c + 1u]) * w[o * 2u + 1u];
	}
}
SumPixel bestSum()
{
	return sumPixel;
}
#endif

// (the inputs come in pairs: the texture's three with a zero)
void runLayerRows(const NetLayer &L, const int16_t *src, int16_t *dst, int w, int h, uint32_t y0, uint32_t y1)
{
	static const SumPixel s_sum = bestSum();
	const uint32_t inputs = (L.in + 1u) & ~1u, outputs = L.out;
	int32_t acc[64];
	for (int y = int(y0); y < int(y1); ++y)
		for (int x = 0; x < w; ++x)
		{
			const int16_t *taps[9];
			for (int k = 0; k < 9; ++k)
			{
				const int xx = x + k % 3 - 1, yy = y + k / 3 - 1;
				taps[k] = xx < 0 || xx >= w || yy < 0 || yy >= h ? nullptr : src + (size_t(yy) * w + xx) * inputs;
			}
			s_sum(taps, L.paired.data(), inputs, outputs, acc);
			int16_t *o = dst + (size_t(y) * w + x) * outputs;
			for (uint32_t oc = 0; oc < outputs; ++oc)
			{
				int64_t v = (L.bias[oc] + int64_t(acc[oc]) * L.mul[oc] + (int64_t(1) << (L.shift[oc] - 1))) >> L.shift[oc];
				if (v < 0)
					v = (v * L.slope[oc] + 32768) >> 16;
				o[oc] = int16_t(std::clamp<int64_t>(v, -L.clampMax, L.clampMax));
			}
		}
}

} // namespace

uint64_t hashBytes(const void *data, size_t size, uint64_t seed)
{
	const uint8_t *p = static_cast<const uint8_t *>(data);
	uint64_t h = seed;
	for (size_t i = 0; i < size; ++i)
	{
		h ^= p[i];
		h *= 1099511628211ull;
	}
	return h;
}

bool loadModel(const std::string &path)
{
	std::lock_guard<std::mutex> lock(s_loadMutex);
	if (s_model.loaded)
		return true;
	FILE *f = std::fopen(path.c_str(), "rb");
	if (!f)
		return false;
	Model m;
	char magic[8] = {};
	uint32_t count = 0;
	bool ok = std::fread(magic, 1, 8, f) == 8 && std::memcmp(magic, "FAMUP3\0\0", 8) == 0 && readValue(f, count) && count > 1 && count < 256;
	for (uint32_t i = 0; ok && i < count; ++i)
	{
		NetLayer L;
		const uint32_t in = i == 0 ? 3u : 64u, out = i + 1 == count ? 48u : 64u;
		ok = readValue(f, L.in) && readValue(f, L.out) && L.in == in && L.out == out && readValue(f, L.clampMax) && L.clampMax > 0 &&
			L.clampMax <= (i + 1 == count ? 32767 : 16383) && readArray(f, L.weights, size_t(9) * in * out) && readArray(f, L.mul, out) &&
			readArray(f, L.shift, out) && readArray(f, L.slope, out) && readArray(f, L.bias, out);
		for (uint32_t oc = 0; ok && oc < out; ++oc)
			ok = L.shift[oc] >= 1 && L.shift[oc] <= 62;
		// The weights once more as the processor's sums take them.
		const uint32_t inputs = (in + 1u) & ~1u;
		L.paired.assign(size_t(9) * inputs * out, 0);
		for (uint32_t k = 0; ok && k < 9u; ++k)
			for (uint32_t c = 0; c < in; ++c)
				for (uint32_t oc = 0; oc < out; ++oc)
					L.paired[kSideBySide ? (size_t(k) * inputs + (c & ~1u)) * out + size_t(oc) * 2u + (c & 1u) : (size_t(k) * inputs + c) * out + oc] = L.weights[(size_t(k) * in + c) * out + oc];
		m.layers.push_back(std::move(L));
	}
	std::fseek(f, 0, SEEK_END);
	const long size = std::ftell(f);
	std::vector<uint8_t> bytes(size > 0 ? size_t(size) : 0);
	std::fseek(f, 0, SEEK_SET);
	ok = ok && size > 0 && std::fread(bytes.data(), 1, bytes.size(), f) == bytes.size();
	std::fclose(f);
	if (!ok)
		return false;
	m.id = hashBytes(bytes.data(), bytes.size(), 0x9E3779B97F4A7C15ull * kMethodVersion);
	m.loaded = true;
	s_model = std::move(m);
	return true;
}

bool modelLoaded()
{
	return s_model.loaded;
}

const Model &model()
{
	return s_model;
}

uint64_t modelId()
{
	return s_model.id;
}

void setGpuRunner(NetworkRunner runner)
{
	std::lock_guard<std::mutex> lock(s_runnerMutex);
	delete s_gpuRunner;
	s_gpuRunner = runner ? new NetworkRunner(std::move(runner)) : nullptr;
}

bool runNetworkCPU(const Model &m, const int16_t *rgb, uint32_t w, uint32_t h, std::vector<int16_t> &out48, unsigned threads)
{
	if (!m.loaded)
		return false;
	std::vector<int16_t> a(size_t(w) * h * 4), b;
	for (size_t i = 0; i < size_t(w) * h; ++i)
		std::copy(rgb + i * 3, rgb + i * 3 + 3, a.data() + i * 4);
	for (const NetLayer &L : m.layers)
	{
		b.resize(size_t(w) * h * L.out);
		parallelRows(h, threads, [&](uint32_t y0, uint32_t y1, unsigned) {
			runLayerRows(L, a.data(), b.data(), int(w), int(h), y0, y1);
		});
		std::swap(a, b);
	}
	out48 = std::move(a);
	return true;
}

bool upscale2x(const uint8_t *rgba, uint32_t w, uint32_t h, std::vector<uint8_t> &out, unsigned threads, bool useGpu,
	uint32_t *gpuTiles, uint32_t *cpuTiles, const std::function<bool()> &fullSpeed)
{
	const unsigned allThreads = std::max(1u, threads);
	if (!s_model.loaded || !rgba || w == 0 || h == 0 || w > 4096 || h > 4096)
		return false;
	threads = allThreads;
	const uint32_t W2 = w * 2, H2 = h * 2;
	out.assign(size_t(W2) * H2 * 4, 0);
	NetworkRunner gpu;
	if (useGpu)
	{
		std::lock_guard<std::mutex> lock(s_runnerMutex);
		if (s_gpuRunner)
			gpu = *s_gpuRunner;
	}
	// Each layer sees one pixel further, so with this margin every tile's middle comes out exactly
	// as it would from the whole texture (which goes at once when it is small enough).
	const uint32_t margin = uint32_t(s_model.layers.size());
	// (larger tiles waste less on their margins, but keep a graphics card busy for longer)
	const uint32_t most = gpu && fullSpeed && fullSpeed() ? kTile * 2u : kTile;
	const uint32_t tile = (w <= most + margin && h <= most + margin) ? std::max(w, h) : most;
	std::vector<int16_t> rgb, out48;
	for (uint32_t ty = 0; ty < h; ty += tile)
	{
		for (uint32_t tx = 0; tx < w; tx += tile)
		{
			const uint32_t ix1 = std::min(w, tx + tile), iy1 = std::min(h, ty + tile);
			const uint32_t rx0 = tx > margin ? tx - margin : 0u, ry0 = ty > margin ? ty - margin : 0u;
			const uint32_t rx1 = std::min(w, ix1 + margin), ry1 = std::min(h, iy1 + margin);
			const uint32_t rw = rx1 - rx0, rh = ry1 - ry0;
			rgb.resize(size_t(rw) * rh * 3);
			for (uint32_t y = 0; y < rh; ++y)
				for (uint32_t x = 0; x < rw; ++x)
					for (int c = 0; c < 3; ++c)
						rgb[(size_t(y) * rw + x) * 3 + c] = rgba[(size_t(ry0 + y) * w + rx0 + x) * 4 + c];
			if (fullSpeed)
				letTheGameGoFirst();
			const bool fast = !fullSpeed || fullSpeed();
			threads = fast ? allThreads : std::min(allThreads, 2u);
			bool ok = gpu && gpu(s_model, rgb.data(), rw, rh, out48, !fast);
			if (ok && gpuTiles)
				++*gpuTiles;
			if (!ok)
			{
				ok = runNetworkCPU(s_model, rgb.data(), rw, rh, out48, threads);
				if (cpuTiles)
					++*cpuTiles;
			}
			if (!ok || out48.size() != size_t(rw) * rh * 48)
				return false;
			// Four times the size to twice: 2x2 averages of the colour, for the tile's middle.
			for (uint32_t Y = ty * 2; Y < iy1 * 2; ++Y)
			{
				for (uint32_t X = tx * 2; X < ix1 * 2; ++X)
				{
					uint8_t *o = out.data() + (size_t(Y) * W2 + X) * 4;
					const uint32_t y = Y >> 1, x = X >> 1;
					const int16_t *add = out48.data() + (size_t(y - ry0) * rw + x - rx0) * 48 + (Y & 1) * 8 + (X & 1) * 2;
					const uint8_t *p = rgba + (size_t(y) * w + x) * 4;
					for (int c = 0; c < 3; ++c)
					{
						const int16_t *r = add + c * 16;
						int32_t sum = 0;
						for (const int k : { 0, 1, 4, 5 })
							sum += std::clamp((int32_t(r[k]) + (int32_t(p[c]) << kFinalShift) + (1 << (kFinalShift - 1))) >> kFinalShift, 0, 255);
						o[c] = uint8_t((sum + 2) >> 2);
					}
				}
			}
		}
	}
	// Back-projection: shrinking the result back (2x2 averages) and comparing it with the original
	// shows what the network lost (fine grain it took for noise); that difference, enlarged, goes
	// back in, so the result shrinks to the original again. Alpha: bilinear enlargement.
	std::vector<int16_t> lost(size_t(w) * h * 3);
	parallelRows(h, threads, [&](uint32_t y0, uint32_t y1, unsigned) {
		for (uint32_t y = y0; y < y1; ++y)
			for (uint32_t x = 0; x < w; ++x)
				for (int c = 0; c < 3; ++c)
				{
					auto O = [&](uint32_t Y, uint32_t X) { return int32_t(out[(size_t(Y) * W2 + X) * 4 + c]); };
					const int32_t avg = (O(2 * y, 2 * x) + O(2 * y, 2 * x + 1) + O(2 * y + 1, 2 * x) + O(2 * y + 1, 2 * x + 1) + 2) >> 2;
					lost[(size_t(y) * w + x) * 3 + c] = int16_t(int32_t(rgba[(size_t(y) * w + x) * 4 + c]) - avg);
				}
	});
	parallelRows(H2, threads, [&](uint32_t Y0, uint32_t Y1, unsigned) {
		for (uint32_t Y = Y0; Y < Y1; ++Y)
			for (uint32_t X = 0; X < W2; ++X)
			{
				const uint32_t x = X >> 1, y = Y >> 1;
				const uint32_t x2 = uint32_t(std::clamp(int(x) + ((X & 1) ? 1 : -1), 0, int(w) - 1));
				const uint32_t y2 = uint32_t(std::clamp(int(y) + ((Y & 1) ? 1 : -1), 0, int(h) - 1));
				uint8_t *o = out.data() + (size_t(Y) * W2 + X) * 4;
				for (int c = 0; c < 3; ++c)
				{
					auto D = [&](uint32_t yy, uint32_t xx) { return int32_t(lost[(size_t(yy) * w + xx) * 3 + c]); };
					const int32_t d = (9 * D(y, x) + 3 * D(y, x2) + 3 * D(y2, x) + D(y2, x2) + 8) >> 4;
					o[c] = uint8_t(std::clamp(int32_t(o[c]) + d, 0, 255));
				}
				auto A = [&](uint32_t yy, uint32_t xx) { return int32_t(rgba[(size_t(yy) * w + xx) * 4 + 3]); };
				o[3] = uint8_t((9 * A(y, x) + 3 * A(y, x2) + 3 * A(y2, x) + A(y2, x2) + 8) >> 4);
			}
	});
	return true;
}

namespace
{

// Catmull-Rom weights (x 1024) of the four pixels around each of the four new pixels that replace
// one: the first two lie before its centre, the last two after it.
constexpr int32_t kCubic4[4][4] = { { -45, 399, 745, -75 }, { -7, 93, 987, -49 }, { -49, 987, 93, -7 }, { -75, 745, 399, -45 } };
static_assert(kCubic4[0][0] + kCubic4[0][1] + kCubic4[0][2] + kCubic4[0][3] == 1024 && kCubic4[1][0] + kCubic4[1][1] + kCubic4[1][2] + kCubic4[1][3] == 1024);

// One channel of a w x h image (values within +-1023, stride apart) at four times the size, times 16.
void cubic4x(const std::vector<int16_t> &in, uint32_t w, uint32_t h, bool wrap, std::vector<int32_t> &out, unsigned threads)
{
	auto at = [wrap](int i, int n) { return wrap ? (i % n + n) % n : std::clamp(i, 0, n - 1); };
	const uint32_t W4 = w * 4;
	std::vector<int32_t> rows(size_t(W4) * h); // x 1024
	parallelRows(h, threads, [&](uint32_t y0, uint32_t y1, unsigned) {
		for (uint32_t y = y0; y < y1; ++y)
			for (uint32_t x = 0; x < w; ++x)
				for (uint32_t s = 0; s < 4; ++s)
				{
					int32_t sum = 0;
					for (int k = 0; k < 4; ++k)
						sum += kCubic4[s][k] * in[size_t(y) * w + uint32_t(at(int(x) + k - (s < 2 ? 2 : 1), int(w)))];
					rows[size_t(y) * W4 + x * 4 + s] = sum;
				}
	});
	out.resize(size_t(W4) * h * 4);
	parallelRows(h * 4, threads, [&](uint32_t Y0, uint32_t Y1, unsigned) {
		for (uint32_t Y = Y0; Y < Y1; ++Y)
		{
			const uint32_t y = Y >> 2, s = Y & 3;
			const int32_t *r[4];
			for (int k = 0; k < 4; ++k)
				r[k] = rows.data() + size_t(at(int(y) + k - (s < 2 ? 2 : 1), int(h))) * W4;
			int32_t *o = out.data() + size_t(Y) * W4;
			for (uint32_t X = 0; X < W4; ++X)
			{
				int64_t sum = 0;
				for (int k = 0; k < 4; ++k)
					sum += int64_t(kCubic4[s][k]) * r[k][X];
				o[X] = int32_t((sum + (1 << 15)) >> 16);
			}
		}
	});
}

bool makeLarger(const uint8_t *rgba, uint32_t w, uint32_t h, bool wrap, bool useNetwork, float strength,
	std::vector<uint8_t> &out, unsigned threads, bool useGpu)
{
	const uint32_t W4 = w * 4, H4 = h * 4;
	const size_t n = size_t(w) * h, N = n * 16;
	const int32_t k = int32_t(std::lround(std::clamp(strength, 0.0f, 2.0f) * 256.0f));

	// The network's picture, from the texture with a border as wide as the network sees: what is
	// on the other side when it repeats, the edge itself otherwise.
	std::vector<int16_t> net; // N x 3, 0..255
	if (useNetwork && k > 0 && s_model.loaded)
	{
		NetworkRunner gpu;
		if (useGpu)
		{
			std::lock_guard<std::mutex> lock(s_runnerMutex);
			if (s_gpuRunner)
				gpu = *s_gpuRunner;
		}
		const int margin = int(s_model.layers.size());
		auto at = [wrap](int i, int size) { return uint32_t(wrap ? (i % size + size) % size : std::clamp(i, 0, size - 1)); };
		net.resize(N * 3);
		std::vector<int16_t> rgb, out48;
		for (uint32_t ty = 0; ty < h; ty += kTile)
			for (uint32_t tx = 0; tx < w; tx += kTile)
			{
				const uint32_t tw = std::min(kTile, w - tx), th = std::min(kTile, h - ty);
				const uint32_t rw = tw + 2 * margin, rh = th + 2 * margin;
				rgb.resize(size_t(rw) * rh * 3);
				for (uint32_t y = 0; y < rh; ++y)
					for (uint32_t x = 0; x < rw; ++x)
					{
						const uint8_t *p = rgba + (size_t(at(int(ty + y) - margin, int(h))) * w + at(int(tx + x) - margin, int(w))) * 4;
						for (int c = 0; c < 3; ++c)
							rgb[(size_t(y) * rw + x) * 3 + c] = p[c];
					}
				if (!(gpu && gpu(s_model, rgb.data(), rw, rh, out48, false)) && !runNetworkCPU(s_model, rgb.data(), rw, rh, out48, threads))
					return false;
				if (out48.size() != size_t(rw) * rh * 48)
					return false;
				for (uint32_t Y = 0; Y < th * 4; ++Y)
					for (uint32_t X = 0; X < tw * 4; ++X)
					{
						const uint32_t x = X >> 2, y = Y >> 2;
						const int16_t *add = out48.data() + (size_t(y + margin) * rw + x + margin) * 48 + (Y & 3) * 4 + (X & 3);
						const uint8_t *p = rgba + (size_t(ty + y) * w + tx + x) * 4;
						int16_t *o = net.data() + (size_t(ty * 4 + Y) * W4 + tx * 4 + X) * 3;
						for (int c = 0; c < 3; ++c)
							o[c] = int16_t(std::clamp((int32_t(add[c * 16]) + (int32_t(p[c]) << kFinalShift) + (1 << (kFinalShift - 1))) >> kFinalShift, 0, 255));
					}
			}
	}

	out.resize(N * 4);
	std::vector<int16_t> plane(n), lost(n);
	std::vector<int32_t> smooth, back;
	for (int c = 0; c < 4; ++c)
	{
		for (size_t i = 0; i < n; ++i)
			plane[i] = rgba[i * 4 + c];
		cubic4x(plane, w, h, wrap, smooth, threads);
		const bool colour = c < 3 && !net.empty();
		if (colour)
		{
			// What the network lost (fine grain it took for noise) goes back in, as in upscale2x.
			parallelRows(h, threads, [&](uint32_t y0, uint32_t y1, unsigned) {
				for (uint32_t y = y0; y < y1; ++y)
					for (uint32_t x = 0; x < w; ++x)
					{
						int32_t sum = 0;
						for (uint32_t Y = 0; Y < 4; ++Y)
							for (uint32_t X = 0; X < 4; ++X)
								sum += net[(size_t(y * 4 + Y) * W4 + x * 4 + X) * 3 + c];
						lost[size_t(y) * w + x] = int16_t(int32_t(plane[size_t(y) * w + x]) - ((sum + 8) >> 4));
					}
			});
			cubic4x(lost, w, h, wrap, back, threads);
		}
		parallelRows(H4, threads, [&](uint32_t Y0, uint32_t Y1, unsigned) {
			for (size_t i = size_t(Y0) * W4; i < size_t(Y1) * W4; ++i)
			{
				int32_t v = smooth[i];
				if (colour)
					v += int32_t((int64_t(int32_t(net[i * 3 + c]) * 16 + back[i] - v) * k + 128) >> 8);
				out[i * 4 + c] = uint8_t(std::clamp((v + 8) >> 4, 0, 255));
			}
		});
	}
	return true;
}

// Box blur (radius r, edges repeated), whole numbers: out = round(mean). Each sum is the one before with the next number
// put in and the last taken out.
void boxBlur(const std::vector<int32_t> &in, std::vector<int32_t> &out, uint32_t w, uint32_t h, int r)
{
	std::vector<int32_t> tmp(in.size()), sum(w, 0);
	const int32_t n = 2 * r + 1, d = n * n;
	for (uint32_t y = 0; y < h; ++y)
	{
		const int32_t *from = in.data() + size_t(y) * w;
		int32_t *to = tmp.data() + size_t(y) * w;
		const auto at = [&](int x) { return from[std::clamp(x, 0, int(w) - 1)]; };
		int32_t s = 0;
		for (int k = -r; k <= r; ++k)
			s += at(k);
		for (int x = 0; x < int(w); ++x)
		{
			to[x] = s;
			s += at(x + r + 1) - at(x - r);
		}
	}
	out.assign(in.size(), 0);
	const auto row = [&](int y) { return tmp.data() + size_t(std::clamp(y, 0, int(h) - 1)) * w; };
	for (int k = -r; k <= r; ++k)
		for (uint32_t x = 0; x < w; ++x)
			sum[x] += row(k)[x];
	for (int y = 0; y < int(h); ++y)
	{
		int32_t *to = out.data() + size_t(y) * w;
		const int32_t *next = row(y + r + 1), *last = row(y - r);
		for (uint32_t x = 0; x < w; ++x)
		{
			const int32_t s = sum[x];
			to[x] = (s >= 0 ? s + d / 2 : s - d / 2) / d;
			sum[x] = s + next[x] - last[x];
		}
	}
}

} // namespace

void makeMaterialMaps(const uint8_t *rgba, uint32_t w, uint32_t h, std::vector<uint8_t> &maps)
{
	const size_t n = size_t(w) * h;
	// Height: the brightness with its broad shading taken away (the light baked into the
	// texture), x16 for precision; smoothed a little so single-pixel speckle is not read as bumps.
	std::vector<int32_t> lum(n), broad, height, local;
	for (size_t i = 0; i < n; ++i)
		lum[i] = (54 * rgba[i * 4] + 183 * rgba[i * 4 + 1] + 19 * rgba[i * 4 + 2] + 8) >> 4; // 0..4080
	boxBlur(lum, broad, w, h, 8);
	std::vector<int32_t> hp(n);
	for (size_t i = 0; i < n; ++i)
		hp[i] = lum[i] - broad[i];
	boxBlur(hp, height, w, h, 1);
	// Occlusion of broad hollows only: how far the surface around a point (a few texels) lies
	// below or above the wider area. Finer pits are already dark in the texture itself, and
	// darkening them again only speckles it.
	std::vector<int32_t> mid, wide;
	boxBlur(height, mid, w, h, 3);
	boxBlur(mid, wide, w, h, 10);
	// Roughness: how much the brightness varies close by (worn, gritty surfaces vary; smooth
	// paint and metal do not), less for bright, even surfaces.
	std::vector<int32_t> dev(n);
	for (size_t i = 0; i < n; ++i)
		dev[i] = std::abs(lum[i] - broad[i]);
	boxBlur(dev, local, w, h, 2);
	maps.assign(n * 4, 0);
	for (uint32_t y = 0; y < h; ++y)
		for (uint32_t x = 0; x < w; ++x)
		{
			auto H = [&](int yy, int xx) {
				return height[size_t(std::clamp(yy, 0, int(h) - 1)) * w + uint32_t(std::clamp(xx, 0, int(w) - 1))];
			};
			// Slope (Sobel: 8 x the change per pixel, in 1/16 brightness steps), stored as
			// 128 + Sobel / 8, so one step is 1/16 of a brightness level per pixel.
			const int32_t gx = (H(y - 1, x + 1) + 2 * H(y, x + 1) + H(y + 1, x + 1)) - (H(y - 1, x - 1) + 2 * H(y, x - 1) + H(y + 1, x - 1));
			const int32_t gy = (H(y + 1, x - 1) + 2 * H(y + 1, x) + H(y + 1, x + 1)) - (H(y - 1, x - 1) + 2 * H(y - 1, x) + H(y - 1, x + 1));
			const size_t i = size_t(y) * w + x;
			uint8_t *o = maps.data() + i * 4;
			o[0] = uint8_t(std::clamp(128 + gx / 8, 1, 255));
			o[1] = uint8_t(std::clamp(128 + gy / 8, 1, 255));
			const int32_t bright = std::max(0, lum[i] - 2880); // above ~70% brightness
			o[2] = uint8_t(std::clamp(110 + local[i] * 2 - bright / 12, 40, 255));
			// 192: as open as the area around; lower in hollows, higher on rises
			o[3] = uint8_t(std::clamp(192 - (wide[i] - mid[i]) * 3, 0, 255));
		}
}

namespace
{

struct Queue
{
	std::mutex mutex;
	std::condition_variable wake;
	std::condition_variable wakeMaker;
	std::deque<std::shared_ptr<Job>> jobs;     // on screen: looked up in the cache first
	std::deque<std::shared_ptr<Job>> make;     // on screen and not in the cache: made first
	std::deque<std::shared_ptr<Job>> prepare;  // ahead of use: after those
	std::unordered_set<uint64_t> prepared;     // keys queued or found in the cache already
	std::string cacheDir;
	std::atomic<uint32_t> pending{ 0 };
	std::atomic<uint32_t> prepareQueued{ 0 }, prepareDone{ 0 }, prepareActive{ 0 };
	bool started = false;
	void start()
	{
		if (!started)
		{
			started = true;
			std::thread(reader).detach();
			std::thread(maker, false).detach();
			std::thread(maker, true).detach();
		}
	}
	static void reader();
	static void maker(bool second);
	std::atomic<bool> cardWorks{ false }; // the graphics card made the last one
};

Queue &queue()
{
	static Queue *q = new Queue; // never freed (see s_model)
	return *q;
}

std::string cachePath(const std::string &dir, uint64_t key, const char *kind = ".famtex")
{
	char name[40];
	std::snprintf(name, sizeof(name), "%016llx%s", static_cast<unsigned long long>(key), kind);
	return dir + "/" + name;
}

bool unpack(const std::vector<uint8_t> &data, size_t raw, std::vector<uint8_t> &out)
{
	if (data.size() == raw)
	{
		out = data;
		return true;
	}
#if defined(FAM_HAVE_ZLIB)
	out.resize(raw);
	uLongf len = static_cast<uLongf>(raw);
	if (uncompress(out.data(), &len, data.data(), static_cast<uLong>(data.size())) == Z_OK && len == raw)
		return true;
#endif
	out.clear();
	return false;
}

std::vector<uint8_t> pack(const std::vector<uint8_t> &raw)
{
#if defined(FAM_HAVE_ZLIB)
	uLongf len = compressBound(static_cast<uLong>(raw.size()));
	std::vector<uint8_t> packed(len);
	if (compress2(packed.data(), &len, raw.data(), static_cast<uLong>(raw.size()), 1) == Z_OK && len < raw.size())
	{
		packed.resize(len);
		return packed;
	}
#endif
	return raw;
}

// File: "FAMTEX4\0", key, width, height, then the colour and the material maps (each: stored
// size, then the RGBA, zlib-compressed when the stored size is below width * height * 4).
bool readCache(const std::string &dir, Job &job)
{
	if (dir.empty())
		return false;
	FILE *f = std::fopen(cachePath(dir, job.key).c_str(), "rb");
	if (!f)
		return false;
	char magic[8];
	uint64_t key = 0;
	uint32_t w = 0, h = 0, s1 = 0, s2 = 0;
	const size_t raw = size_t(job.width) * 2 * job.height * 2 * 4;
	std::vector<uint8_t> d1, d2;
	bool ok = std::fread(magic, 1, 8, f) == 8 && std::memcmp(magic, kCacheMagic, 8) == 0 && readValue(f, key) && readValue(f, w) &&
		readValue(f, h) && key == job.key && w == job.width * 2 && h == job.height * 2 && readValue(f, s1) && s1 > 0 && s1 <= raw &&
		readArray(f, d1, s1) && readValue(f, s2) && s2 > 0 && s2 <= raw && readArray(f, d2, s2);
	std::fclose(f);
	ok = ok && unpack(d1, raw, job.result) && unpack(d2, raw, job.maps);
	if (!ok)
	{
		job.result.clear();
		job.maps.clear();
	}
	return ok;
}

// Enlarged ground and tree tiles. File: "FAMTILE1", key, stored size, then the RGBA, zlib-compressed when that is below its
// full size.
constexpr char kTilesMagic[9] = "FAMTILE1";

bool readTiles(const std::string &path, uint64_t key, size_t raw, std::vector<uint8_t> &out)
{
	FILE *f = std::fopen(path.c_str(), "rb");
	if (!f)
		return false;
	char magic[8];
	uint64_t have = 0;
	uint32_t size = 0;
	std::vector<uint8_t> data;
	const bool ok = std::fread(magic, 1, 8, f) == 8 && std::memcmp(magic, kTilesMagic, 8) == 0 && readValue(f, have) && have == key &&
		readValue(f, size) && size > 0 && size <= raw && readArray(f, data, size);
	std::fclose(f);
	return ok && unpack(data, raw, out);
}

void writeTiles(const std::string &dir, const std::string &path, uint64_t key, const std::vector<uint8_t> &tiles)
{
	std::error_code ec;
	std::filesystem::create_directories(dir, ec);
	const std::vector<uint8_t> data = pack(tiles);
	const uint32_t size = static_cast<uint32_t>(data.size());
	const std::string temp = path + ".part";
	FILE *f = std::fopen(temp.c_str(), "wb");
	if (!f)
		return;
	bool ok = std::fwrite(kTilesMagic, 1, 8, f) == 8 && std::fwrite(&key, 8, 1, f) == 1 && std::fwrite(&size, 4, 1, f) == 1 &&
		std::fwrite(data.data(), 1, data.size(), f) == data.size();
	ok = (std::fclose(f) == 0) && ok;
	if (ok)
		std::filesystem::rename(temp, path, ec);
	else
		std::filesystem::remove(temp, ec);
}

// All the levels of an RGBA8 image, each the 2x2 averages of the one before (edges repeated for
// odd sizes).
std::vector<std::vector<uint8_t>> makeMips(std::vector<uint8_t> &&base, uint32_t lw, uint32_t lh)
{
	std::vector<std::vector<uint8_t>> mips;
	mips.push_back(std::move(base));
	while (lw > 1 || lh > 1)
	{
		const std::vector<uint8_t> &level = mips.back();
		const uint32_t nw = std::max(1u, lw >> 1), nh = std::max(1u, lh >> 1);
		std::vector<uint8_t> next(size_t(nw) * nh * 4);
		for (uint32_t y = 0; y < nh; ++y)
		{
			const uint8_t *r0 = level.data() + size_t(std::min(2 * y, lh - 1)) * lw * 4;
			const uint8_t *r1 = level.data() + size_t(std::min(2 * y + 1, lh - 1)) * lw * 4;
			uint8_t *o = next.data() + size_t(y) * nw * 4;
			for (uint32_t x = 0; x < nw; ++x)
			{
				const uint32_t x0 = std::min(2 * x, lw - 1) * 4, x1 = std::min(2 * x + 1, lw - 1) * 4;
				for (uint32_t c = 0; c < 4; ++c)
					*o++ = uint8_t((uint32_t(r0[x0 + c]) + r0[x1 + c] + r1[x0 + c] + r1[x1 + c] + 2) >> 2);
			}
		}
		mips.push_back(std::move(next));
		lw = nw;
		lh = nh;
	}
	return mips;
}

// The last steps before the game uses it, done here so its own thread only hands them over.
void finishForUse(Job &job)
{
	const uint32_t w = job.width, h = job.height, W2 = w * 2, H2 = h * 2;
	if (job.strength != 1.0f)
	{
		// Blend with plain (bilinear) enlargement: whole-number arithmetic, as everywhere here.
		const int32_t k = static_cast<int32_t>(std::lround(job.strength * 256.0f));
		for (uint32_t Y = 0; Y < H2; ++Y)
		{
			for (uint32_t X = 0; X < W2; ++X)
			{
				const uint32_t x = X >> 1, y = Y >> 1;
				const uint32_t x2 = static_cast<uint32_t>(std::clamp(static_cast<int>(x) + ((X & 1) ? 1 : -1), 0, static_cast<int>(w) - 1));
				const uint32_t y2 = static_cast<uint32_t>(std::clamp(static_cast<int>(y) + ((Y & 1) ? 1 : -1), 0, static_cast<int>(h) - 1));
				uint8_t *o = job.result.data() + (size_t(Y) * W2 + X) * 4;
				for (uint32_t c = 0; c < 3; ++c)
				{
					auto P = [&](uint32_t yy, uint32_t xx) { return static_cast<int32_t>(job.rgba[(size_t(yy) * w + xx) * 4 + c]); };
					const int32_t bil = (9 * P(y, x) + 3 * P(y, x2) + 3 * P(y2, x) + P(y2, x2) + 8) >> 4;
					const int32_t v = bil + (((static_cast<int32_t>(o[c]) - bil) * k + 128) >> 8);
					o[c] = static_cast<uint8_t>(std::clamp(v, 0, 255));
				}
			}
		}
	}
	job.resultMips = makeMips(std::move(job.result), W2, H2);
	if (job.maps.size() == size_t(W2) * H2 * 4)
		job.mapsMips = makeMips(std::move(job.maps), W2, H2);
	// GeneralsX @performance Jarrod Strachan 27/12/2026 In blocks they take a quarter of the graphics card's memory.
	job.blocks = W2 % 4u == 0u && H2 % 4u == 0u;
	if (job.blocks)
	{
		FamModel::compress(W2, H2, false, job.resultMips);
		FamModel::compress(W2, H2, false, job.mapsMips);
	}
	job.result = {};
	job.maps = {};
}

void writeCache(const std::string &dir, const Job &job)
{
	if (dir.empty())
		return;
	std::error_code ec;
	std::filesystem::create_directories(dir, ec);
	const std::vector<uint8_t> p1 = pack(job.result), p2 = pack(job.maps);
	const std::string path = cachePath(dir, job.key), temp = path + ".part";
	FILE *f = std::fopen(temp.c_str(), "wb");
	if (!f)
		return;
	const uint32_t w = job.width * 2, h = job.height * 2, s1 = uint32_t(p1.size()), s2 = uint32_t(p2.size());
	bool ok = std::fwrite(kCacheMagic, 1, 8, f) == 8 && std::fwrite(&job.key, 8, 1, f) == 1 && std::fwrite(&w, 4, 1, f) == 1 &&
		std::fwrite(&h, 4, 1, f) == 1 && std::fwrite(&s1, 4, 1, f) == 1 && std::fwrite(p1.data(), 1, p1.size(), f) == p1.size() &&
		std::fwrite(&s2, 4, 1, f) == 1 && std::fwrite(p2.data(), 1, p2.size(), f) == p2.size();
	ok = (std::fclose(f) == 0) && ok;
	if (ok)
		std::filesystem::rename(temp, path, ec);
	else
		std::filesystem::remove(temp, ec);
}

} // namespace

void log(const char *format, ...)
{
	static std::mutex mutex;
	static FILE *file = nullptr;
	static bool tried = false;
	static unsigned lines = 0;
	std::lock_guard<std::mutex> lock(mutex);
	if (!tried)
	{
		tried = true;
		if (const std::string &dir = logFolder(); !dir.empty())
			file = fopen((dir + "/texture-upscale.log").c_str(), "w");
	}
	if (!file || lines >= 6000)
		return;
	++lines;
	char line[640];
	va_list args;
	va_start(args, format);
	vsnprintf(line, sizeof(line), format, args);
	va_end(args);
	fprintf(file, "%s\n", line);
	fflush(file);
}

namespace
{

void famUpscaleLogPrepared(const Job &job, bool wasCached)
{
	// (a few only: thousands of these once pushed the match itself out of the log)
	static std::atomic<uint32_t> told{ 0 };
	if (told.fetch_add(1) >= 20u)
		return;
	log("prepared %ux%u: %s%.2f s (%u tiles on the graphics card, %u on the processor)", job.width, job.height,
		wasCached ? "already cached, " : "", job.seconds, job.gpuTiles, job.cpuTiles);
}

void lowerPriority(bool waitedFor = false)
{
	// Background work: below the game's own threads (threads started from here inherit it), unless
	// somebody is waiting for it.
#if defined(__APPLE__)
	pthread_set_qos_class_self_np(waitedFor ? QOS_CLASS_USER_INITIATED : QOS_CLASS_UTILITY, 0);
#elif defined(_WIN32)
	SetThreadPriority(GetCurrentThread(), waitedFor ? THREAD_PRIORITY_NORMAL : THREAD_PRIORITY_BELOW_NORMAL);
#endif
}

void finishJob(Queue &q, Job &job, bool ok)
{
	if (ok && !job.cancelled.load())
		finishForUse(job);
	job.rgba.clear();
	job.rgba.shrink_to_fit();
	job.state.store(ok ? 1 : 2);
	q.pending.fetch_sub(1);
}

// Out of memory, or a folder that cannot be read: this one stays as it is, and the game goes on.
void giveUp(Queue &q, Job &job, const char *why)
{
	log("a texture of %ux%u is left as it is: %s", job.width, job.height, why);
	job.rgba = {};
	job.result = {};
	job.maps = {};
	job.state.store(2);
	if (job.cacheOnly)
	{
		const std::lock_guard<std::mutex> lock(q.mutex);
		q.prepareDone.fetch_add(1);
		q.prepareActive.fetch_sub(1);
	}
	q.pending.fetch_sub(1);
}

// Results of older versions are never read again: they only take up space.
void removeOldResults(const std::string &dir)
{
	std::error_code ec;
	uint32_t count = 0;
	uint64_t bytes = 0;
	for (std::filesystem::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec))
	{
		const std::filesystem::path path = it->path();
		if (path.extension() != ".famtex")
			continue;
		char magic[8] = {};
		FILE *f = std::fopen(path.string().c_str(), "rb");
		const bool old = f && std::fread(magic, 1, 8, f) == 8 && std::memcmp(magic, "FAMTEX", 6) == 0 && std::memcmp(magic, kCacheMagic, 8) != 0;
		if (f)
			std::fclose(f);
		std::error_code err;
		const uint64_t size = old ? std::filesystem::file_size(path, err) : 0;
		if (old && std::filesystem::remove(path, err))
		{
			++count;
			bytes += size;
		}
	}
	if (count)
		log("removed %u results of an older version from the cache (%.0f MB)", count, double(bytes) / 1.0e6);
}

// Textures on screen that are in the cache: never kept waiting by those still to be made.
void Queue::reader()
{
	lowerPriority();
	Queue &q = queue();
	std::string cleaned;
	for (;;)
	{
		std::shared_ptr<Job> job;
		std::string dir;
		{
			std::unique_lock<std::mutex> lock(q.mutex);
			q.wake.wait(lock, [&q] { return !q.jobs.empty(); });
			job = std::move(q.jobs.front());
			q.jobs.pop_front();
			dir = q.cacheDir;
		}
		try
		{
			if (!dir.empty() && dir != cleaned)
			{
				cleaned = dir;
				removeOldResults(dir);
			}
			if (job->cancelled.load())
			{
				q.pending.fetch_sub(1);
				continue;
			}
			if (readCache(dir, *job))
			{
				job->fromCache = true;
				finishJob(q, *job, true);
				continue;
			}
			{
				std::lock_guard<std::mutex> lock(q.mutex);
				q.make.push_back(job);
			}
			q.wakeMaker.notify_all();
		}
		catch (const std::exception &e)
		{
			giveUp(q, *job, e.what());
		}
	}
}

// The processor's part of one made ahead of use: the maps, compression, writing. Nothing is kept.
void finishPrepared(Queue &q, Job &job, const std::string &dir, bool made, bool ready, std::chrono::steady_clock::time_point t0)
{
	try
	{
		if (made)
		{
			makeMaterialMaps(job.result.data(), job.width * 2, job.height * 2, job.maps);
			writeCache(dir, job);
		}
	}
	catch (const std::exception &e)
	{
		giveUp(q, job, e.what());
		return;
	}
	job.seconds = std::chrono::duration<float>(std::chrono::steady_clock::now() - t0).count();
	famUpscaleLogPrepared(job, ready);
	job.rgba = {};
	job.result = {};
	job.maps = {};
	job.state.store(1);
	const std::lock_guard<std::mutex> lock(q.mutex);
	q.prepareDone.fetch_add(1);
	q.prepareActive.fetch_sub(1);
	q.pending.fetch_sub(1);
}

// Making textures: those on screen, then those prepared ahead of use.
// GeneralsX @performance Jarrod Strachan 26/12/2026 There are two of these: while the graphics card is at one's texture, the
// other gets the next ready, so the card never waits. The second only helps when somebody waits for the prepared ones.
// (Processor cores making some of their own next to it made it slower: they share its power and memory, and the surfaces
// of the models need them.)
void Queue::maker(bool second)
{
	lowerPriority();
	Queue &q = queue();
	const unsigned threads = std::max(1u, std::thread::hardware_concurrency() > 3 ? std::thread::hardware_concurrency() - 2 : 1u);
	const std::function<bool()> fullSpeed = isFullSpeed;
	std::deque<std::future<void>> finishing;
	for (;;)
	{
		std::shared_ptr<Job> job;
		std::string dir;
		{
			std::unique_lock<std::mutex> lock(q.mutex);
			if (second)
				q.wakeMaker.wait(lock, [&q] { return q.cardWorks.load() && isFullSpeed() && !q.prepare.empty(); });
			else
				q.wakeMaker.wait(lock, [&q] { return !q.make.empty() || !q.prepare.empty(); });
			// At full speed somebody is waiting for the prepared ones: those first.
			const bool ahead = !q.prepare.empty() && (q.make.empty() || fullSpeed());
			std::deque<std::shared_ptr<Job>> &from = ahead ? q.prepare : q.make;
			job = std::move(from.front());
			from.pop_front();
			if (job->cacheOnly)
				q.prepareActive.fetch_add(1);
			dir = q.cacheDir;
		}
		try
		{
			lowerPriority(fullSpeed());
			const auto t0 = std::chrono::steady_clock::now();
			if (job->cacheOnly)
			{
				// Ahead of use: into the cache (unless it got there meanwhile), then nothing kept. The
				// processor's part of a few textures runs side by side, while the graphics card gets on
				// with the next.
				std::error_code ec;
				const bool ready = std::filesystem::exists(cachePath(dir, job->key), ec), fast = fullSpeed();
				const bool made = !ready && upscale2x(job->rgba.data(), job->width, job->height, job->result, threads, true, &job->gpuTiles, &job->cpuTiles, fullSpeed);
				if (made && fast)
				{
					q.cardWorks.store(job->cpuTiles == 0u);
					q.wakeMaker.notify_all();
				}
				while (finishing.size() >= (fullSpeed() ? 4u : 1u))
				{
					finishing.front().wait();
					finishing.pop_front();
				}
				finishing.emplace_back();
				try
				{
					finishing.back() = std::async(std::launch::async, [job, dir, made, ready, t0, &q, waitedFor = fullSpeed()] {
						lowerPriority(waitedFor);
						finishPrepared(q, *job, dir, made, ready, t0);
					});
				}
				catch (...)
				{
					finishing.pop_back(); // (no thread to be had)
					throw;
				}
				continue;
			}
			if (job->cancelled.load())
			{
				q.pending.fetch_sub(1);
				continue;
			}
			// (Another texture with the same contents, or the preparation, may have made it meanwhile.)
			bool ok = readCache(dir, *job);
			job->fromCache = ok;
			if (!ok)
			{
				ok = upscale2x(job->rgba.data(), job->width, job->height, job->result, threads, true, &job->gpuTiles, &job->cpuTiles, fullSpeed);
				if (ok)
				{
					makeMaterialMaps(job->result.data(), job->width * 2, job->height * 2, job->maps);
					writeCache(dir, *job);
				}
				job->seconds = std::chrono::duration<float>(std::chrono::steady_clock::now() - t0).count();
			}
			finishJob(q, *job, ok);
		}
		catch (const std::exception &e)
		{
			giveUp(q, *job, e.what());
		}
	}
}

} // namespace

void allowFullSpeed()
{
	s_fullSpeedUntil.store(nowMs() + 1000);
}

bool inAHurry()
{
	return s_standing.load() > 0 || isFullSpeed();
}

// GeneralsX @bugfix Jarrod Strachan 29/12/2026 Kept on disk like the other textures. The game asks for every tree on the map
// again whenever a new kind of tree comes up, in the middle of a match too, and for the ground each time a map is loaded.
bool enlarge4x(const uint8_t *rgba, uint32_t w, uint32_t h, bool wrap, bool useNetwork, float strength,
	std::vector<uint8_t> &out, unsigned threads, bool useGpu, bool *fromCache)
{
	if (fromCache)
		*fromCache = false;
	if (!rgba || w == 0 || h == 0 || w > 2048 || h > 2048)
		return false;
	threads = std::max(1u, threads);
	std::string dir;
	if (useNetwork && s_model.loaded)
	{
		Queue &q = queue();
		const std::lock_guard<std::mutex> lock(q.mutex);
		dir = q.cacheDir;
	}
	std::string path;
	uint64_t key = 0;
	const size_t raw = size_t(w) * h * 64;
	if (!dir.empty())
	{
		const uint32_t how[4] = { w, h, wrap ? 1u : 0u, static_cast<uint32_t>(std::lround(std::clamp(strength, 0.0f, 2.0f) * 256.0f)) };
		key = hashBytes(rgba, size_t(w) * h * 4, hashBytes(how, sizeof(how), s_model.id));
		path = cachePath(dir, key, ".famtiles");
		if (readTiles(path, key, raw, out))
		{
			if (fromCache)
				*fromCache = true;
			return true;
		}
	}
	{
		const Standing standing;
		if (!makeLarger(rgba, w, h, wrap, useNetwork, strength, out, threads, useGpu))
			return false;
	}
	if (!path.empty())
		writeTiles(dir, path, key, out);
	return true;
}

void setCacheDirectory(const std::string &directory)
{
	Queue &q = queue();
	std::lock_guard<std::mutex> lock(q.mutex);
	q.cacheDir = directory;
}

std::shared_ptr<Job> requestUpscale(std::vector<uint8_t> &&rgba, uint32_t width, uint32_t height, float strength)
{
	if (!s_model.loaded || rgba.size() != size_t(width) * height * 4)
		return nullptr;
	auto job = std::make_shared<Job>();
	job->width = width;
	job->height = height;
	job->key = hashBytes(rgba.data(), rgba.size(), s_model.id ^ (uint64_t(width) << 32 | height));
	job->rgba = std::move(rgba);
	job->strength = strength;
	Queue &q = queue();
	{
		std::lock_guard<std::mutex> lock(q.mutex);
		q.start();
		q.jobs.push_back(job);
		q.pending.fetch_add(1);
	}
	q.wake.notify_one();
	return job;
}

bool prepareInCache(std::vector<uint8_t> &&rgba, uint32_t width, uint32_t height)
{
	if (!s_model.loaded || rgba.size() != size_t(width) * height * 4)
		return false;
	const uint64_t key = hashBytes(rgba.data(), rgba.size(), s_model.id ^ (uint64_t(width) << 32 | height));
	Queue &q = queue();
	std::string dir;
	{
		std::lock_guard<std::mutex> lock(q.mutex);
		if (!q.prepared.insert(key).second)
			return false;
		dir = q.cacheDir;
	}
	std::error_code ec;
	if (dir.empty() || std::filesystem::exists(cachePath(dir, key), ec))
		return false;
	auto job = std::make_shared<Job>();
	job->width = width;
	job->height = height;
	job->key = key;
	job->cacheOnly = true;
	job->rgba = std::move(rgba);
	{
		std::lock_guard<std::mutex> lock(q.mutex);
		q.start();
		q.prepare.push_back(job);
		q.pending.fetch_add(1);
		q.prepareQueued.fetch_add(1);
	}
	q.wakeMaker.notify_all(); // (not every maker takes every one)
	return true;
}

void prepareProgress(uint32_t &done, uint32_t &queued)
{
	Queue &q = queue();
	done = q.prepareDone.load();
	queued = q.prepareQueued.load();
	done = std::min(done, queued);
}

void resetPrepareProgress()
{
	Queue &q = queue();
	std::lock_guard<std::mutex> lock(q.mutex);
	// (jobs still queued finish uncounted)
	const uint32_t left = static_cast<uint32_t>(q.prepare.size()) + q.prepareActive.load();
	q.prepareQueued.store(left);
	q.prepareDone.store(0);
}

uint32_t pendingCount()
{
	return queue().pending.load();
}

} // namespace GeneralsX::Graphics::FamUpscale
