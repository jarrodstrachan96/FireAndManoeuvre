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

// FILE: FamGroundTiles.cpp //////////////////////////////////////////////////////
// Fire & Manoeuvre: original ground materials (see header).
/////////////////////////////////////////////////////////////////////////////////

#include "GraphicsDriver/FamGroundTiles.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <functional>
#include <thread>

namespace GeneralsX
{
namespace Graphics
{
namespace FamGround
{
namespace
{
// About 13 pixels to a world unit: a tank is some 250 pixels long, a blade of grass 20.

uint32_t hash(uint32_t x, uint32_t y, uint32_t s)
{
	uint32_t h = x * 0x8da6b343u ^ y * 0xd8163841u ^ s * 0xcb1ab31fu;
	h ^= h >> 15; h *= 0x2c1b3c6du;
	h ^= h >> 12; h *= 0x297a2d39u;
	return h ^ (h >> 15);
}

// Smooth noise, 0..4095, that repeats with the material. cell: a power of two.
int noise(int x, int y, int cell, int extent, uint32_t seed)
{
	const int n = extent / cell;
	x = ((x % extent) + extent) % extent;
	y = ((y % extent) + extent) % extent;
	const int ix = x / cell, iy = y / cell;
	const int fx = (x % cell) * 256 / cell, fy = (y % cell) * 256 / cell;
	const int wx = (fx * fx * (768 - 2 * fx)) >> 16, wy = (fy * fy * (768 - 2 * fy)) >> 16;
	auto v = [&](int i, int j) { return static_cast<int>(hash(static_cast<uint32_t>((ix + i) % n), static_cast<uint32_t>((iy + j) % n), seed) & 4095u); };
	const int a = v(0, 0) * (256 - wx) + v(1, 0) * wx, b = v(0, 1) * (256 - wx) + v(1, 1) * wx;
	return ((a >> 8) * (256 - wy) + (b >> 8) * wy) >> 8;
}

// Layers of noise from one cell size down to another, each half as strong: 0..4095.
int layers(int x, int y, int from, int to, int extent, uint32_t seed)
{
	int sum = 0, weight = 0, w = 256;
	for (int c = from; c >= to; c /= 2, w = w * 9 / 16)
	{
		sum += noise(x, y, c, extent, seed + static_cast<uint32_t>(c)) * w;
		weight += w;
	}
	return sum / weight;
}

int isqrt(int v)
{
	if (v <= 0)
		return 0;
	int r = 0;
	for (int b = 1 << 14; b; b >>= 1)
		if ((r + b) <= 46340 && (r + b) * (r + b) <= v)
			r += b;
	return r;
}

// sin of a (1024 to the turn), 16384 = 1.
int sine(int a)
{
	static const int q[17] = { 0, 1606, 3196, 4756, 6270, 7723, 9102, 10394, 11585, 12665, 13623, 14449, 15137, 15679, 16069, 16305, 16384 };
	a &= 1023;
	const int half = a & 511;
	const int up = (half <= 256) ? half : 512 - half;
	const int i = up >> 4, f = up & 15;
	const int v = (i >= 16) ? q[16] : q[i] + (q[i + 1] - q[i]) * f / 16;
	return (a < 512) ? v : -v;
}

void rows(uint32_t count, const std::function<void(uint32_t)> &work)
{
	const uint32_t n = std::clamp(std::thread::hardware_concurrency(), 1u, 16u);
	std::vector<std::thread> threads;
	for (uint32_t t = 1; t < n; ++t)
		threads.emplace_back([&, t] { for (uint32_t y = t; y < count; y += n) work(y); });
	for (uint32_t y = 0; y < count; y += n)
		work(y);
	for (std::thread &t : threads)
		t.join();
}

// Stones scattered over a grid: how high the one over (x, y) stands there (0 = none), its number.
struct Stone { int height = 0; uint32_t id = 0u; };
Stone stoneAt(int x, int y, int cell, int extent, int percent, uint32_t seed)
{
	Stone best;
	const int n = extent / cell, cx = x / cell, cy = y / cell;
	for (int j = -1; j <= 1; ++j)
		for (int i = -1; i <= 1; ++i)
		{
			const uint32_t h = hash(static_cast<uint32_t>((cx + i + n) % n), static_cast<uint32_t>((cy + j + n) % n), seed);
			if (static_cast<int>(h % 100u) >= percent)
				continue;
			const int px = (cx + i) * cell + static_cast<int>((h >> 8) & 255u) * cell / 256;
			const int py = (cy + j) * cell + static_cast<int>((h >> 16) & 255u) * cell / 256;
			const int r = cell * (18 + static_cast<int>((h >> 24) % 22u)) / 100 + 1;
			// Longer one way than the other, with a lumpy outline.
			const int a = static_cast<int>(h >> 5) & 1023, s = sine(a), c = sine(a + 256);
			const int dx = x - px, dy = y - py;
			const int u = (dx * c + dy * s) / 1024, v = (dy * c - dx * s) / 1024; // 16ths of a pixel
			const int lump = noise(x + static_cast<int>(h & 1023u), y, std::max(cell / 8, 4), extent, seed + 7u) - 2048;
			const int d2 = u * u + v * v * 2;
			const int rr = r * 16 + r * 16 * lump / 9000;
			if (d2 >= rr * rr)
				continue;
			const int dome = isqrt(rr * rr - d2); // 0 .. r * 16
			if (dome > best.height)
			{
				best.height = dome;
				best.id = h;
			}
		}
	return best;
}

// Cracked blocks: distance to the crack nearest to (x, y) in 16ths of a pixel, and the block's number.
struct Block { int crack = 0; uint32_t id = 0u; int dx = 0, dy = 0; }; // dx, dy: from its middle, 16ths
Block blockAt(int x, int y, int cell, int extent, uint32_t seed)
{
	x = ((x % extent) + extent) % extent;
	y = ((y % extent) + extent) % extent;
	const int n = extent / cell, cx = x / cell, cy = y / cell;
	int f1 = 1 << 28, f2 = 1 << 28;
	Block b;
	for (int j = -1; j <= 1; ++j)
		for (int i = -1; i <= 1; ++i)
		{
			const uint32_t h = hash(static_cast<uint32_t>((cx + i + n) % n), static_cast<uint32_t>((cy + j + n) % n), seed);
			const int dx = ((cx + i) * cell - x) * 16 + static_cast<int>((h >> 8) & 255u) * cell / 16;
			const int dy = ((cy + j) * cell - y) * 16 + static_cast<int>((h >> 16) & 255u) * cell / 16;
			const int d = dx * dx + dy * dy;
			if (d < f1) { f2 = f1; f1 = d; b.id = h; b.dx = -dx; b.dy = -dy; }
			else if (d < f2) f2 = d;
		}
	b.crack = isqrt(f2) - isqrt(f1);
	return b;
}

// The material while it is made: heights and brightness with room to spare.
struct Work
{
	int extent = 0;
	std::vector<int> height;        // any range; brought to 0..255 at the end
	std::vector<int> tone[3];       // blue, green, red: 1024 = the colour as it is
	explicit Work(int e) : extent(e), height(static_cast<size_t>(e) * e, 0)
	{
		for (auto &t : tone)
			t.assign(static_cast<size_t>(e) * e, 1024);
	}
	void set(size_t i, int b, int g, int r) { tone[0][i] = b; tone[1][i] = g; tone[2][i] = r; }
};

void makeGrass(Work &w)
{
	const int e = w.extent;
	rows(static_cast<uint32_t>(e), [&](uint32_t yy) {
		const int y = static_cast<int>(yy);
		for (int x = 0; x < e; ++x)
		{
			// Thatch and soil between the blades.
			const size_t i = static_cast<size_t>(y) * e + x;
			const int n = layers(x, y, 32, 4, e, 11u);
			w.height[i] = n / 14;
			const int v = 430 + n / 9;
			w.set(i, v * 88 / 100, v * 92 / 100, v * 108 / 100);
		}
	});
	const int count = e / 32 * (e / 32) * 62;
	for (int k = 0; k < count; ++k)
	{
		const uint32_t h = hash(static_cast<uint32_t>(k), 1u, 101u), h2 = hash(static_cast<uint32_t>(k), 2u, 102u);
		const int rx = static_cast<int>(h % static_cast<uint32_t>(e)), ry = static_cast<int>(h2 % static_cast<uint32_t>(e));
		// Tufts: blades lean together, and stand longer and denser in places.
		const int lush = noise(rx, ry, 64, e, 21u);
		if (static_cast<int>(hash(static_cast<uint32_t>(k), 3u, 103u) & 4095u) > 1500 + lush)
			continue;
		const int lean = noise(rx, ry, 32, e, 22u) * 1024 / 2048;
		int dir = lean + static_cast<int>(hash(static_cast<uint32_t>(k), 4u, 104u) % 420u) - 210;
		const int bend = static_cast<int>(hash(static_cast<uint32_t>(k), 5u, 105u) % 15u) - 7;
		const int length = 10 + static_cast<int>(hash(static_cast<uint32_t>(k), 6u, 106u) % 12u) + lush * 12 / 4096;
		const uint32_t mood = hash(static_cast<uint32_t>(k), 7u, 107u);
		const int bright = 860 + static_cast<int>(mood % 380u) + (lush - 2048) / 16;
		const bool dry = (mood >> 12) % 100u < 9u;
		int px = rx * 256, py = ry * 256;
		for (int t = 0; t < length; ++t, dir += bend)
		{
			px += sine(dir + 256) / 64;
			py += sine(dir) / 64;
			const int along = t * 256 / length;
			const int half = (t * 3 < length * 2) ? 1 : 0; // 2 pixels wide, then a 1 pixel tip
			const int rise = 260 + along * 5 + (length - 10) * 10 + static_cast<int>(mood >> 24) / 2;
			for (int s = 0; s <= half; ++s)
			{
				const int x = ((px - sine(dir) * s / 64) >> 8) % e, y = ((py + sine(dir + 256) * s / 64) >> 8) % e;
				const size_t i = static_cast<size_t>((y + e) % e) * e + static_cast<size_t>((x + e) % e);
				const int stand = rise - s * 14;
				if (stand <= w.height[i])
					continue;
				w.height[i] = stand;
				const int v = bright * (170 + along * 100 / 256) / 256 - s * 70;
				if (dry)
					w.set(i, v * 86 / 100, v * 104 / 100, v * 130 / 100);
				else
					w.set(i, v * (100 - along / 20) / 100, v, v * (96 + along / 18) / 100);
			}
		}
	}
}

void makeDirt(Work &w)
{
	const int e = w.extent;
	rows(static_cast<uint32_t>(e), [&](uint32_t yy) {
		const int y = static_cast<int>(yy);
		for (int x = 0; x < e; ++x)
		{
			const size_t i = static_cast<size_t>(y) * e + x;
			const int broad = layers(x, y, 128, 32, e, 31u), fine = layers(x, y, 16, 4, e, 32u);
			const int grit = static_cast<int>(hash(static_cast<uint32_t>(x), static_cast<uint32_t>(y), 33u) & 255u) - 128;
			// Clods: lumps with sharp hollows between them.
			const int lump = 2048 - std::abs(noise(x, y, 16, e, 34u) - 2048);
			int h = broad / 9 + fine / 8 + lump / 14 + grit / 10;
			int v = 860 + (broad - 2048) / 14 + (fine - 2048) / 10 + grit * 3 / 8;
			int b = v, g = v, r = v;
			static const int sizes[3] = { 64, 32, 16 }, share[3] = { 7, 15, 30 };
			for (int k = 0; k < 3; ++k)
			{
				const Stone st = stoneAt(x, y, sizes[k], e, share[k] * (1500 + noise(x, y, 128, e, 36u)) / 3600, 41u + static_cast<uint32_t>(k));
				if (!st.height)
					continue;
				// Half buried: earth lies over its rim, and its top is dusty.
				const int bare = std::clamp((st.height - 20 - (fine >> 6)) * 8, 0, 256);
				h += std::min(st.height, 200) * bare / 420;
				const int c = 900 + static_cast<int>((st.id >> 9) % 230u) + (fine - 2048) / 9 + grit / 4 + std::min(st.height, 160) / 3;
				const int warm = static_cast<int>((st.id >> 3) % 60u) - 30;
				b += (c * (1050 - warm) / 1000 - b) * bare / 256;
				g += (c - g) * bare / 256;
				r += (c * (960 + warm) / 1000 - r) * bare / 256;
			}
			w.height[i] = h;
			w.set(i, b, g, r);
		}
	});
}

void makeSand(Work &w)
{
	const int e = w.extent;
	rows(static_cast<uint32_t>(e), [&](uint32_t yy) {
		const int y = static_cast<int>(yy);
		for (int x = 0; x < e; ++x)
		{
			const size_t i = static_cast<size_t>(y) * e + x;
			const int broad = layers(x, y, 128, 64, e, 51u);
			const int warp = noise(x, y, 128, e, 52u) / 5 + noise(x, y, 64, e, 53u) / 8 + noise(x, y, 32, e, 57u) / 26;
			// Ripples left by the wind: a gentle side and a steep one, fading out in places.
			const int phase = ((x * 3 + y * 10) * 4 + warp) & 1023; // whole turns every 256 pixels
			const int ripple = (phase < 700) ? phase * 1024 / 700 : (1023 - phase) * 1024 / 323;
			const int smooth = (ripple * ripple / 1024) * (3072 - 2 * ripple) / 1024;
			const int amount = std::clamp((noise(x, y, 128, e, 54u) - 1100) / 8, 40, 256);
			const int grain = static_cast<int>(hash(static_cast<uint32_t>(x), static_cast<uint32_t>(y), 55u) & 255u) - 128;
			const int soft = noise(x, y, 4, e, 56u) - 2048;
			int h = broad / 16 + smooth * amount / 1024 + grain / 14 + soft / 120;
			int v = 960 + (broad - 2048) / 30 + (smooth - 512) * amount / 2600 + grain * 5 / 16 + soft / 40;
			int b = v, g = v, r = v;
			const Stone st = stoneAt(x, y, 32, e, 4, 58u);
			if (st.height)
			{
				h += 40 + std::min(st.height / 2, 110);
				const int c = 760 + static_cast<int>((st.id >> 9) % 380u);
				b = c * 108 / 100; g = c; r = c * 95 / 100;
			}
			w.height[i] = h;
			w.set(i, b, g, r);
		}
	});
}

void makeRock(Work &w)
{
	const int e = w.extent;
	rows(static_cast<uint32_t>(e), [&](uint32_t yy) {
		const int y = static_cast<int>(yy);
		for (int x = 0; x < e; ++x)
		{
			const size_t i = static_cast<size_t>(y) * e + x;
			const int wx = x + (layers(x, y, 64, 8, e, 61u) - 2048) / 40, wy = y + (layers(x, y, 64, 8, e, 62u) - 2048) / 40;
			const int fine = layers(x, y, 16, 4, e, 65u), broad = layers(x, y, 128, 32, e, 67u);
			// Broken faces, large to small: each tilted its own way, so where two meet there is a
			// ledge or a ridge, and only now and then a real crack.
			int h = broad / 9 + fine / 26, v = 960 + (broad - 2048) / 16 + (fine - 2048) / 12;
			static const int sizes[3] = { 128, 64, 32 };
			uint32_t id = 0u;
			for (int k = 0; k < 3; ++k)
			{
				const Block bl = blockAt(wx, wy, sizes[k], e, 63u + static_cast<uint32_t>(k) * 5u);
				const int tx = static_cast<int>((bl.id >> 4) & 15u) - 7, ty = static_cast<int>((bl.id >> 20) & 15u) - 7;
				const int tilt = (bl.dx * tx + bl.dy * ty) / 230;
				const int step = static_cast<int>((bl.id >> 9) % 100u);
				h += (tilt + step) >> k;
				v += (static_cast<int>((bl.id >> 13) % 110u) - 55) >> k;
				if (k == 0)
					id = bl.id;
				const int open = noise(x, y, 64, e, 68u + static_cast<uint32_t>(k)) - 2500; // where cracks gape
				if (open > 0 && k < 2)
				{
					const int width = 8 + open / 40;
					const int in = std::max(width - bl.crack, 0);
					h -= in * 4;
					v -= in * 9;
				}
			}
			// Dust and lichen where it lies flat.
			const int stain = noise(x, y, 64, e, 72u) - 2048;
			const int warm = static_cast<int>((id >> 15) % 40u) - 20 + stain / 70;
			w.height[i] = h;
			w.set(i, v * (1000 - warm) / 1000, v, v * (1000 + warm) / 1000);
		}
	});
}

void makeSnow(Work &w)
{
	const int e = w.extent;
	rows(static_cast<uint32_t>(e), [&](uint32_t yy) {
		const int y = static_cast<int>(yy);
		for (int x = 0; x < e; ++x)
		{
			const size_t i = static_cast<size_t>(y) * e + x;
			const int broad = layers(x, y, 128, 32, e, 71u), crust = layers(x, y, 16, 4, e, 72u);
			// Long low drifts across the wind, each with a softer and a sharper side.
			const int phase = ((x * 2 + y * 4) * 4 + noise(x, y, 128, e, 73u) / 4 + noise(x, y, 64, e, 74u) / 7) & 1023;
			const int side = (phase < 720) ? phase * 1024 / 720 : (1023 - phase) * 1024 / 303;
			const int drift = ((side * side / 1024) * (3072 - 2 * side) / 1024) * std::clamp(noise(x, y, 128, e, 76u) - 900, 0, 2048) / 2048;
			const int grain = static_cast<int>(hash(static_cast<uint32_t>(x), static_cast<uint32_t>(y), 75u) & 255u);
			w.height[i] = broad / 10 + drift / 6 + crust / 34;
			int v = 990 + (broad - 2048) / 40 + (crust - 2048) / 60 + ((grain > 250) ? 110 : grain / 16);
			w.set(i, v + (2048 - broad) / 60, v, v - (2048 - broad) / 90);
		}
	});
}

// Average over a square of 2 * r + 1 pixels, wrapping round.
std::vector<int> blurred(const std::vector<int> &in, int e, int r)
{
	std::vector<int> mid(in.size()), out(in.size());
	const int n = 2 * r + 1;
	rows(static_cast<uint32_t>(e), [&](uint32_t y) {
		const int *p = in.data() + static_cast<size_t>(y) * e;
		int sum = 0;
		for (int k = -r; k <= r; ++k)
			sum += p[(k + e) % e];
		for (int x = 0; x < e; ++x)
		{
			mid[static_cast<size_t>(y) * e + x] = sum / n;
			sum += p[(x + r + 1) % e] - p[(x - r + e) % e];
		}
	});
	rows(static_cast<uint32_t>(e), [&](uint32_t x) {
		int sum = 0;
		for (int k = -r; k <= r; ++k)
			sum += mid[static_cast<size_t>((k + e) % e) * e + x];
		for (int y = 0; y < e; ++y)
		{
			out[static_cast<size_t>(y) * e + x] = sum / n;
			sum += mid[static_cast<size_t>((y + r + 1) % e) * e + x] - mid[static_cast<size_t>((y - r + e) % e) * e + x];
		}
	});
	return out;
}
}

Kind kindFromName(const std::string &names, Kind hint)
{
	std::string s = names;
	for (char &c : s)
		c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
	auto has = [&s](std::initializer_list<const char *> words) {
		for (const char *w : words)
			if (s.find(w) != std::string::npos)
				return true;
		return false;
	};
	if (has({ "road", "asphalt", "concrete", "cement", "pave", "cobble", "brick", "sidewalk", "runway", "tarmac", "urban",
		"wood", "field", "farm", "crop", "resident", "floor", "metal", "lava", "edge", "parking", "plaza", "street", "helipad" }))
		return Kind::Keep;
	if (has({ "cliff", "rock", "mountain", "stone", "gravel", "boulder" }))
		return Kind::Rock;
	if (has({ "snow" }))
		return Kind::Snow;
	if (has({ "grass", "meadow", "lawn" }))
		return Kind::Grass;
	if (has({ "sand", "beach", "dune" }))
		return Kind::Sand;
	if (has({ "dirt", "mud", "soil", "earth" }))
		return Kind::Dirt;
	return hint;
}

const char *kindName(Kind kind)
{
	static const char *const names[] = { "kept", "grass", "dirt", "sand", "rock", "snow" };
	return names[static_cast<size_t>(kind)];
}

bool makeMaterial(Kind kind, uint32_t tiles, Material &out)
{
	if (kind == Kind::Keep || tiles == 0u || tiles > 16u)
		return false;
	const int e = static_cast<int>(tiles * kTilePixels);
	Work w(e);
	switch (kind)
	{
		case Kind::Grass: makeGrass(w); break;
		case Kind::Dirt:  makeDirt(w); break;
		case Kind::Sand:  makeSand(w); break;
		case Kind::Rock:  makeRock(w); break;
		default:          makeSnow(w); break;
	}
	// Broad rises and patches would give the repeat away, seen from above: a grid over the whole
	// map. They are mostly taken out here (sand and snow keep half, being all drifts), and the
	// driver varies the ground over the map instead, where nothing repeats.
	{
		const int keep = (kind == Kind::Sand || kind == Kind::Snow) ? 128 : 40; // of 256
		auto level = [&](std::vector<int> &v, bool light) {
			const std::vector<int> wide = blurred(blurred(v, e, 26), e, 26);
			int64_t total = 0;
			for (int x : wide)
				total += x;
			const int mid = static_cast<int>(total / static_cast<int64_t>(wide.size()));
			for (size_t i = 0; i < v.size(); ++i)
			{
				const int to = mid + (wide[i] - mid) * keep / 256;
				v[i] = light ? static_cast<int>(static_cast<int64_t>(v[i]) * to / std::max(wide[i], 1)) : v[i] - wide[i] + to;
			}
		};
		level(w.height, false);
		for (std::vector<int> &tone : w.tone)
			level(tone, true);
	}
	// Hollows are darker than what stands out: light reaches them from fewer sides.
	const std::vector<int> around = blurred(blurred(w.height, e, 5), e, 5);
	const int depth = (kind == Kind::Sand || kind == Kind::Snow) ? 2 : 1;
	int64_t sum[3] = {};
	for (size_t i = 0; i < w.height.size(); ++i)
	{
		const int open = std::clamp(1024 + (w.height[i] - around[i]) * depth, 560, 1200);
		for (int c = 0; c < 3; ++c)
		{
			w.tone[c][i] = std::max(w.tone[c][i], 0) * open / 1024;
			sum[c] += w.tone[c][i];
		}
	}
	int low = 1 << 30, high = -(1 << 30);
	for (int h : w.height)
	{
		low = std::min(low, h);
		high = std::max(high, h);
	}
	const int range = std::max(high - low, 1);
	out.extent = static_cast<uint32_t>(e);
	out.height.resize(w.height.size());
	out.tint.resize(w.height.size() * 3);
	int mean[3];
	for (int c = 0; c < 3; ++c)
		mean[c] = std::max(static_cast<int>(sum[c] / static_cast<int64_t>(w.height.size())), 1);
	for (size_t i = 0; i < w.height.size(); ++i)
	{
		out.height[i] = static_cast<uint8_t>((w.height[i] - low) * 255 / range);
		for (int c = 0; c < 3; ++c)
			out.tint[i * 3 + c] = static_cast<uint8_t>(std::clamp((w.tone[c][i] * 128 + mean[c] / 2) / mean[c], 0, 255));
	}
	return true;
}

bool makeGround(Kind kind, const uint8_t *source, uint32_t sourceExtent, uint32_t tiles, std::vector<uint8_t> &out)
{
	// The broad colours of the old ground: averages over patches 32 new pixels wide, smoothed.
	const uint32_t n = tiles * 8u;
	if (!source || kind == Kind::Keep || !tiles || sourceExtent < n || sourceExtent % n != 0u)
		return false;
	Material m;
	if (!makeMaterial(kind, tiles, m))
		return false;
	const uint32_t patch = sourceExtent / n;
	std::vector<int> broad[3];
	for (uint32_t c = 0; c < 3u; ++c)
	{
		broad[c].assign(static_cast<size_t>(n) * n, 0);
		for (uint32_t y = 0; y < sourceExtent; ++y)
			for (uint32_t x = 0; x < sourceExtent; ++x)
				broad[c][static_cast<size_t>(y / patch) * n + x / patch] += source[(static_cast<size_t>(y) * sourceExtent + x) * 4u + c];
		for (int &v : broad[c])
			v = v * 16 / static_cast<int>(patch * patch);
		broad[c] = blurred(broad[c], static_cast<int>(n), 1);
	}
	const uint32_t e = m.extent;
	out.resize(static_cast<size_t>(e) * e * 4u);
	rows(e, [&](uint32_t y) {
		const uint32_t sy = (y + e - 16u) % e, y0 = sy / 32u, y1 = (y0 + 1u) % n;
		const int fy = static_cast<int>(sy % 32u);
		for (uint32_t x = 0; x < e; ++x)
		{
			const uint32_t sx = (x + e - 16u) % e, x0 = sx / 32u, x1 = (x0 + 1u) % n;
			const int fx = static_cast<int>(sx % 32u);
			const size_t i = static_cast<size_t>(y) * e + x;
			for (uint32_t c = 0; c < 3u; ++c)
			{
				const std::vector<int> &b = broad[c];
				const int colour = (b[y0 * n + x0] * (32 - fx) + b[y0 * n + x1] * fx) * (32 - fy) +
					(b[y1 * n + x0] * (32 - fx) + b[y1 * n + x1] * fx) * fy; // 16384ths
				out[i * 4u + c] = static_cast<uint8_t>(std::min((colour / 128 * m.tint[i * 3u + c] + 8192) / 16384, 255));
			}
			out[i * 4u + 3u] = m.height[i];
		}
	});
	return true;
}

void heightFromPicture(uint8_t *bgra, uint32_t width, uint32_t height)
{
	std::vector<uint8_t> light(static_cast<size_t>(width) * height);
	for (size_t i = 0; i < light.size(); ++i)
		light[i] = static_cast<uint8_t>((bgra[i * 4] * 18 + bgra[i * 4 + 1] * 183 + bgra[i * 4 + 2] * 55) >> 8);
	for (uint32_t y = 0; y < height; ++y)
		for (uint32_t x = 0; x < width; ++x)
		{
			int sum = 0;
			for (uint32_t j = 0; j < 3u; ++j)
				for (uint32_t i = 0; i < 3u; ++i)
					sum += light[static_cast<size_t>((y + height + j - 1u) % height) * width + (x + width + i - 1u) % width];
			// Shallow: paving and roads are nearly flat.
			bgra[(static_cast<size_t>(y) * width + x) * 4 + 3] = static_cast<uint8_t>(96 + sum / 9 / 4);
		}
}

}
}
}
