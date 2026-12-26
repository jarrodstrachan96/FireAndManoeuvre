// Fire & Manoeuvre: converts Real-ESRGAN's realesr-general-x4v3 weights (read by readpth.py) into
// the whole-number model the game runs (FamUpscaler.bin), and checks it.
//
//   build_upscaler_model <weights.f32> <out.bin> <calibration images (24-bit BMP)...> [-- <check images...>]
//
// Each layer's value range is measured over the calibration images (running the network in
// floating point); weights become 8-bit per output channel, values between layers 15-bit.
// The check images are halved, upscaled back by both versions and compared with the originals.

#include "GraphicsDriver/FamUpscaler.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <thread>
#include <vector>

namespace
{

struct FLayer
{
	int in, out;
	std::vector<float> w;     // [out][in][3][3] as in PyTorch
	std::vector<float> b;
	std::vector<float> alpha; // PReLU slopes (empty for the last layer)
};

struct Image
{
	int w = 0, h = 0;
	std::vector<uint8_t> rgba;
};

bool readBmp(const char *path, Image &img)
{
	FILE *f = std::fopen(path, "rb");
	if (!f)
		return false;
	uint8_t hdr[54];
	if (std::fread(hdr, 1, 54, f) != 54 || hdr[0] != 'B' || hdr[1] != 'M')
	{
		std::fclose(f);
		return false;
	}
	auto u32 = [&](int o) { return uint32_t(hdr[o]) | uint32_t(hdr[o + 1]) << 8 | uint32_t(hdr[o + 2]) << 16 | uint32_t(hdr[o + 3]) << 24; };
	const uint32_t off = u32(10);
	const int32_t w = int32_t(u32(18)), h = int32_t(u32(22));
	const int bpp = hdr[28] | hdr[29] << 8;
	if (bpp != 24 && bpp != 32)
	{
		std::fclose(f);
		return false;
	}
	const int H = std::abs(h), Bp = bpp / 8, pitch = (w * Bp + 3) & ~3;
	std::vector<uint8_t> data(size_t(pitch) * H);
	std::fseek(f, off, SEEK_SET);
	const bool ok = std::fread(data.data(), 1, data.size(), f) == data.size();
	std::fclose(f);
	if (!ok)
		return false;
	img.w = w;
	img.h = H;
	img.rgba.resize(size_t(w) * H * 4);
	for (int y = 0; y < H; ++y)
	{
		const uint8_t *row = data.data() + size_t(h < 0 ? y : H - 1 - y) * pitch;
		for (int x = 0; x < w; ++x)
		{
			uint8_t *o = img.rgba.data() + (size_t(y) * w + x) * 4;
			o[0] = row[x * Bp + 2];
			o[1] = row[x * Bp + 1];
			o[2] = row[x * Bp + 0];
			o[3] = 255;
		}
	}
	return true;
}

bool writeBmp(const char *path, const Image &img)
{
	FILE *f = std::fopen(path, "wb");
	if (!f)
		return false;
	const int pitch = (img.w * 3 + 3) & ~3;
	const uint32_t size = 54 + uint32_t(pitch) * img.h;
	uint8_t hdr[54] = { 'B', 'M' };
	auto put = [&](int o, uint32_t v) { for (int i = 0; i < 4; ++i) hdr[o + i] = uint8_t(v >> (8 * i)); };
	put(2, size);
	put(10, 54);
	put(14, 40);
	put(18, uint32_t(img.w));
	put(22, uint32_t(-img.h));
	hdr[26] = 1;
	hdr[28] = 24;
	std::fwrite(hdr, 1, 54, f);
	std::vector<uint8_t> row(pitch);
	for (int y = 0; y < img.h; ++y)
	{
		for (int x = 0; x < img.w; ++x)
		{
			const uint8_t *p = img.rgba.data() + (size_t(y) * img.w + x) * 4;
			row[x * 3 + 0] = p[2];
			row[x * 3 + 1] = p[1];
			row[x * 3 + 2] = p[0];
		}
		std::fwrite(row.data(), 1, pitch, f);
	}
	std::fclose(f);
	return true;
}

Image halve(const Image &s)
{
	Image d;
	d.w = s.w / 2;
	d.h = s.h / 2;
	d.rgba.resize(size_t(d.w) * d.h * 4);
	for (int y = 0; y < d.h; ++y)
		for (int x = 0; x < d.w; ++x)
			for (int c = 0; c < 4; ++c)
			{
				int sum = 0;
				for (int i = 0; i < 2; ++i)
					for (int j = 0; j < 2; ++j)
						sum += s.rgba[(size_t(2 * y + i) * s.w + 2 * x + j) * 4 + c];
				d.rgba[(size_t(y) * d.w + x) * 4 + c] = uint8_t((sum + 2) / 4);
			}
	return d;
}

Image crop(const Image &s, int w, int h)
{
	Image d;
	d.w = w;
	d.h = h;
	d.rgba.resize(size_t(w) * h * 4);
	for (int y = 0; y < h; ++y)
		std::memcpy(&d.rgba[size_t(y) * w * 4], &s.rgba[size_t(y) * s.w * 4], size_t(w) * 4);
	return d;
}

// Floating-point network: returns 4x colour (0..1, w*4 x h*4 x 3) and records each layer's
// largest value.
void forwardFloat(const std::vector<FLayer> &net, const Image &img, std::vector<float> &out4, std::vector<float> *layerMax, unsigned threads)
{
	const int w = img.w, h = img.h;
	std::vector<float> a(size_t(w) * h * 64), b(size_t(w) * h * 64);
	for (size_t i = 0; i < size_t(w) * h; ++i)
		for (int c = 0; c < 3; ++c)
			a[i * 3 + c] = img.rgba[i * 4 + c] / 255.0f;
	for (size_t li = 0; li < net.size(); ++li)
	{
		const FLayer &L = net[li];
		// weights to [ky][kx][in][out]
		std::vector<float> wt(size_t(9) * L.in * L.out);
		for (int oc = 0; oc < L.out; ++oc)
			for (int ic = 0; ic < L.in; ++ic)
				for (int k = 0; k < 9; ++k)
					wt[(size_t(k) * L.in + ic) * L.out + oc] = L.w[(size_t(oc) * L.in + ic) * 9 + k];
		std::vector<float> maxes(threads, 0.0f);
		std::vector<std::thread> pool;
		for (unsigned t = 0; t < threads; ++t)
		{
			pool.emplace_back([&, t] {
				std::vector<float> acc(L.out);
				for (int y = int(t); y < h; y += int(threads))
					for (int x = 0; x < w; ++x)
					{
						std::copy(L.b.begin(), L.b.end(), acc.begin());
						for (int ky = 0; ky < 3; ++ky)
						{
							const int yy = y + ky - 1;
							if (yy < 0 || yy >= h)
								continue;
							for (int kx = 0; kx < 3; ++kx)
							{
								const int xx = x + kx - 1;
								if (xx < 0 || xx >= w)
									continue;
								const float *in = &a[(size_t(yy) * w + xx) * L.in];
								const float *wk = &wt[size_t(ky * 3 + kx) * L.in * L.out];
								for (int ic = 0; ic < L.in; ++ic)
								{
									const float v = in[ic];
									const float *wr = wk + size_t(ic) * L.out;
									for (int oc = 0; oc < L.out; ++oc)
										acc[oc] += v * wr[oc];
								}
							}
						}
						float *o = &b[(size_t(y) * w + x) * L.out];
						for (int oc = 0; oc < L.out; ++oc)
						{
							float v = acc[oc];
							if (!L.alpha.empty() && v < 0)
								v *= L.alpha[oc];
							o[oc] = v;
							maxes[t] = std::max(maxes[t], std::fabs(v));
						}
					}
			});
		}
		for (auto &th : pool)
			th.join();
		if (layerMax)
			(*layerMax)[li] = std::max((*layerMax)[li], *std::max_element(maxes.begin(), maxes.end()));
		std::swap(a, b);
	}
	out4.assign(size_t(w) * 4 * h * 4 * 3, 0.0f);
	for (int y = 0; y < h * 4; ++y)
		for (int x = 0; x < w * 4; ++x)
			for (int c = 0; c < 3; ++c)
			{
				const int sy = y / 4, sx = x / 4;
				const float r = a[(size_t(sy) * w + sx) * 48 + c * 16 + (y & 3) * 4 + (x & 3)];
				out4[(size_t(y) * w * 4 + x) * 3 + c] = r + img.rgba[(size_t(sy) * w + sx) * 4 + c] / 255.0f;
			}
}

Image float2x(const std::vector<FLayer> &net, const Image &img, unsigned threads)
{
	std::vector<float> o4;
	forwardFloat(net, img, o4, nullptr, threads);
	Image d;
	d.w = img.w * 2;
	d.h = img.h * 2;
	d.rgba.resize(size_t(d.w) * d.h * 4, 255);
	const int W4 = img.w * 4;
	for (int y = 0; y < d.h; ++y)
		for (int x = 0; x < d.w; ++x)
			for (int c = 0; c < 3; ++c)
			{
				float s = 0;
				for (int i = 0; i < 2; ++i)
					for (int j = 0; j < 2; ++j)
						s += std::clamp(o4[(size_t(2 * y + i) * W4 + 2 * x + j) * 3 + c], 0.0f, 1.0f);
				d.rgba[(size_t(y) * d.w + x) * 4 + c] = uint8_t(std::lround(s * 255.0f / 4.0f));
			}
	return d;
}

Image bilinear2x(const Image &s)
{
	Image d;
	d.w = s.w * 2;
	d.h = s.h * 2;
	d.rgba.resize(size_t(d.w) * d.h * 4);
	for (int Y = 0; Y < d.h; ++Y)
		for (int X = 0; X < d.w; ++X)
		{
			const int x = X / 2, y = Y / 2, sx = (X & 1) ? 1 : -1, sy = (Y & 1) ? 1 : -1;
			const int x2 = std::clamp(x + sx, 0, s.w - 1), y2 = std::clamp(y + sy, 0, s.h - 1);
			for (int c = 0; c < 4; ++c)
			{
				auto P = [&](int yy, int xx) { return int(s.rgba[(size_t(yy) * s.w + xx) * 4 + c]); };
				d.rgba[(size_t(Y) * d.w + X) * 4 + c] = uint8_t((9 * P(y, x) + 3 * P(y, x2) + 3 * P(y2, x) + P(y2, x2) + 8) >> 4);
			}
		}
	return d;
}

double psnr(const Image &a, const Image &b)
{
	double se = 0;
	size_t n = 0;
	for (int y = 0; y < std::min(a.h, b.h); ++y)
		for (int x = 0; x < std::min(a.w, b.w); ++x)
			for (int c = 0; c < 3; ++c)
			{
				const double d = double(a.rgba[(size_t(y) * a.w + x) * 4 + c]) - double(b.rgba[(size_t(y) * b.w + x) * 4 + c]);
				se += d * d;
				++n;
			}
	const double mse = se / double(n);
	return mse <= 0 ? 99.0 : 10.0 * std::log10(255.0 * 255.0 / mse);
}

// m * 2^-shift ~= v, with |m| < 2^30.
void toFixed(double v, int32_t &m, int32_t &shift)
{
	if (v == 0.0)
	{
		m = 0;
		shift = 30;
		return;
	}
	int e = 0;
	const double f = std::frexp(std::fabs(v), &e); // 0.5 <= f < 1
	shift = 30 - e;
	double mm = std::round(f * double(1 << 30));
	if (shift > 62)
	{
		mm = std::round(mm / std::ldexp(1.0, shift - 62));
		shift = 62;
	}
	if (shift < 1)
	{
		std::fprintf(stderr, "rescale factor too large: %g\n", v);
		std::exit(1);
	}
	m = int32_t(v < 0 ? -mm : mm);
}

} // namespace

int main(int argc, char **argv)
{
	if (argc < 4)
	{
		std::fprintf(stderr, "usage: %s weights.f32 out.bin calib.bmp... [-- check.bmp...]\n", argv[0]);
		return 1;
	}
	const unsigned threads = std::max(1u, std::thread::hardware_concurrency());
	// weights.f32: the tensors in order (readpth.py): conv w, conv b, prelu a, ... last conv w, b.
	std::vector<float> all;
	{
		FILE *f = std::fopen(argv[1], "rb");
		if (!f)
			return 1;
		std::fseek(f, 0, SEEK_END);
		all.resize(size_t(std::ftell(f)) / 4);
		std::fseek(f, 0, SEEK_SET);
		if (std::fread(all.data(), 4, all.size(), f) != all.size())
			return 1;
		std::fclose(f);
	}
	std::vector<FLayer> net;
	size_t pos = 0;
	auto take = [&](size_t n) { std::vector<float> v(all.begin() + pos, all.begin() + pos + n); pos += n; return v; };
	for (int i = 0; i < 34; ++i)
	{
		FLayer L;
		L.in = (i == 0) ? 3 : 64;
		L.out = (i == 33) ? 48 : 64;
		L.w = take(size_t(L.out) * L.in * 9);
		L.b = take(L.out);
		if (i != 33)
			L.alpha = take(L.out);
		net.push_back(std::move(L));
	}
	if (pos != all.size())
	{
		std::fprintf(stderr, "weights: %zu of %zu values used: not the expected network\n", pos, all.size());
		return 1;
	}

	std::vector<const char *> calib, check;
	bool inCheck = false;
	for (int i = 3; i < argc; ++i)
	{
		if (std::strcmp(argv[i], "--") == 0)
			inCheck = true;
		else
			(inCheck ? check : calib).push_back(argv[i]);
	}

	// 1. value ranges
	std::vector<float> layerMax(net.size(), 0.0f);
	for (const char *p : calib)
	{
		Image img;
		if (!readBmp(p, img))
			continue;
		Image small = halve(halve(img)); // game-texture sizes
		std::vector<float> o4;
		forwardFloat(net, small, o4, &layerMax, threads);
	}
	for (size_t i = 0; i < net.size(); ++i)
		std::printf("layer %2zu max %.3f\n", i, layerMax[i]);

	// 2. quantize and write
	const double kHeadroom = 1.5;
	FILE *f = std::fopen(argv[2], "wb");
	if (!f)
		return 1;
	std::fwrite("FAMUP3\0\0", 1, 8, f);
	const uint32_t count = uint32_t(net.size());
	std::fwrite(&count, 4, 1, f);
	double sIn = 1.0 / 255.0;
	int64_t worstSum = 0;
	for (size_t li = 0; li < net.size(); ++li)
	{
		const FLayer &L = net[li];
		const bool last = (li + 1 == net.size());
		const double sOut = last ? 1.0 / (255.0 * 64.0) : layerMax[li] * kHeadroom / 16383.0;
		const uint32_t in = uint32_t(L.in), out = uint32_t(L.out);
		std::fwrite(&in, 4, 1, f);
		std::fwrite(&out, 4, 1, f);
		std::vector<int8_t> q(size_t(9) * in * out);
		const int32_t clampMax = last ? 32767 : 16383;
		std::fwrite(&clampMax, 4, 1, f);
		std::vector<int32_t> mul(out), shift(out), slope(out, 65536);
		std::vector<int64_t> bias(out);
		const double inMax = (li == 0) ? 255.0 : 16383.0;
		for (uint32_t oc = 0; oc < out; ++oc)
		{
			float wm = 0;
			for (size_t k = 0; k < size_t(in) * 9; ++k)
				wm = std::max(wm, std::fabs(L.w[size_t(oc) * in * 9 + k]));
			const double sw = (wm > 0) ? wm / 127.0 : 1.0;
			int64_t absSum = 0;
			for (uint32_t ic = 0; ic < in; ++ic)
				for (int k = 0; k < 9; ++k)
				{
					const long v = std::lround(L.w[(size_t(oc) * in + ic) * 9 + k] / sw);
					q[(size_t(k) * in + ic) * out + oc] = int8_t(std::clamp(v, -127L, 127L));
					absSum += std::labs(v);
				}
			const double sumScale = sIn * sw;
			worstSum = std::max<int64_t>(worstSum, int64_t(absSum * inMax));
			toFixed(sumScale / sOut, mul[oc], shift[oc]);
			bias[oc] = std::llround(std::ldexp(double(L.b[oc]) / sOut, shift[oc]));
			if (std::llabs(bias[oc]) >= (1ll << 61))
			{
				std::fprintf(stderr, "layer %zu: bias too large\n", li);
				return 1;
			}
			if (!last)
				slope[oc] = int32_t(std::lround(L.alpha[oc] * 65536.0));
		}
		std::fwrite(q.data(), 1, q.size(), f);
		std::fwrite(mul.data(), 4, out, f);
		std::fwrite(shift.data(), 4, out, f);
		std::fwrite(slope.data(), 4, out, f);
		std::fwrite(bias.data(), 8, out, f);
		sIn = sOut;
	}
	std::fclose(f);
	std::printf("largest possible sum %lld (limit %d)\n", (long long)worstSum, 2147483647);
	if (worstSum >= 2147483647LL)
	{
		std::fprintf(stderr, "sums could overflow\n");
		return 1;
	}

	// 3. check
	namespace U = GeneralsX::Graphics::FamUpscale;
	if (!U::loadModel(argv[2]))
	{
		std::fprintf(stderr, "could not load %s\n", argv[2]);
		return 1;
	}
	double pf = 0, pi = 0, pb = 0, pfi = 0;
	int n = 0;
	for (const char *p : check)
	{
		Image img;
		if (!readBmp(p, img))
			continue;
		img = crop(img, img.w & ~1, img.h & ~1);
		const Image small = halve(img);
		const Image fl = float2x(net, small, threads);
		std::vector<uint8_t> o;
		U::upscale2x(small.rgba.data(), uint32_t(small.w), uint32_t(small.h), o, threads, false);
		Image in2;
		in2.w = small.w * 2;
		in2.h = small.h * 2;
		in2.rgba = o;
		std::vector<uint8_t> o1;
		U::upscale2x(small.rgba.data(), uint32_t(small.w), uint32_t(small.h), o1, 1, false);
		if (o1 != o)
		{
			std::fprintf(stderr, "%s: one thread and %u threads differ!\n", p, threads);
			return 1;
		}
		const Image bl = bilinear2x(small);
		pf += psnr(fl, img);
		pi += psnr(in2, img);
		pb += psnr(bl, img);
		pfi += psnr(fl, in2);
		++n;
		if (n <= 8)
		{
			const std::string pre = "check" + std::to_string(n) + "_";
			writeBmp((pre + "original.bmp").c_str(), img);
			writeBmp((pre + "bilinear.bmp").c_str(), bl);
			writeBmp((pre + "float.bmp").c_str(), fl);
			writeBmp((pre + "integer.bmp").c_str(), in2);
			std::printf("%s: bilinear %.2f float %.2f integer %.2f dB, integer hash %016llx\n", p, psnr(bl, img), psnr(fl, img),
				psnr(in2, img), (unsigned long long)U::hashBytes(o.data(), o.size()));
		}
	}
	if (n)
		std::printf("%d images: vs original  bilinear %.2f dB  float %.2f dB  integer %.2f dB;  integer vs float %.2f dB\n",
			n, pb / n, pf / n, pi / n, pfi / n);
	return 0;
}
