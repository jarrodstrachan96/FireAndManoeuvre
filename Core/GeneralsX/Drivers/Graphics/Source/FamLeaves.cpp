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

// FILE: FamLeaves.cpp ///////////////////////////////////////////////////////////
// Fire & Manoeuvre: new trees; see FamLeaves.h.
/////////////////////////////////////////////////////////////////////////////////

#include "GraphicsDriver/FamLeaves.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <initializer_list>

namespace GeneralsX
{
namespace Graphics
{
namespace FamLeaves
{
namespace
{
uint32_t hash(uint32_t x, uint32_t y, uint32_t s)
{
	uint32_t h = x * 0x8da6b343u ^ y * 0xd8163841u ^ s * 0xcb1ab31fu;
	h ^= h >> 15; h *= 0x2c1b3c6du;
	h ^= h >> 12; h *= 0x297a2d39u;
	return h ^ (h >> 15);
}
float unit(uint32_t h) { return static_cast<float>(h & 0xffffu) / 65535.0f; }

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

// One leaf, needle or twig. Everything in sixteenths of a pixel.
enum class Shape : uint8_t { Twig, Leaf, Needle };
struct Blade { int x, y, angle, length, width, bright; Shape shape; };

// What grows on one of a sheet's places, from its foot at the bottom upwards; a palm's leaf from
// the left to the right.
void spray(Sheet sheet, uint32_t n, std::vector<Blade> &out)
{
	const int size = static_cast<int>(kSheetPixels / 2u) * 16;
	const int foot = size - size / 16;
	auto rnd = [&](uint32_t i, uint32_t s, int range) { return static_cast<int>(hash(i, n + 11u, s) % static_cast<uint32_t>(range)); };
	auto on = [](int from, int length, int along, int of, int s) { return from + length * along / of * s / 16384; };
	out.clear();
	if (sheet == Sheet::Needle)
	{
		// A fan of twigs, each thick with long needles.
		for (uint32_t t = 0; t < 7u; ++t)
		{
			const int angle = 768 + (static_cast<int>(t) - 3) * 58 + rnd(t, 1u, 31) - 15;
			const int length = size * (t == 3u ? 88 : 80 - 7 * std::abs(static_cast<int>(t) - 3) + rnd(t, 2u, 9)) / 100;
			const int c = sine(angle + 256), s = sine(angle);
			out.push_back({ size / 2, foot, angle, length, 22, 120, Shape::Twig });
			for (int k = 12; k < 100; k += 3)
			{
				const uint32_t id = t * 200u + static_cast<uint32_t>(k);
				const int x = on(size / 2, length, k, 100, c), y = on(foot, length, k, 100, s);
				const int reach = size * (15 - k / 14) / 100;
				for (int side = -1; side <= 1; side += 2)
					out.push_back({ x, y, angle + side * (95 + rnd(id, 3u, 50)), reach + rnd(id, 4u, size / 40), 24,
						150 + rnd(id + (side > 0 ? 7000u : 0u), 5u, 100), Shape::Needle });
			}
		}
		return;
	}
	if (sheet == Sheet::Bough)
	{
		// A spruce's: a stem with twigs on both sides, shorter towards the tip, short needles all along.
		const int angle = 768 + rnd(1u, 1u, 21) - 10, length = size * 86 / 100;
		const int c = sine(angle + 256), s = sine(angle);
		auto needles = [&](int x, int y, int way, int run, uint32_t seed) {
			const int cw = sine(way + 256), sw = sine(way);
			const int steps = std::max(run / 34, 3);
			for (int k = 0; k <= steps; ++k)
				for (int side = -1; side <= 1; side += 2)
				{
					const uint32_t id = seed * 131u + static_cast<uint32_t>(k * 2 + (side > 0));
					out.push_back({ on(x, run, k, steps, cw), on(y, run, k, steps, sw), way + side * (85 + rnd(id, 3u, 50)), size * (5 + rnd(id, 4u, 3)) / 100, 24,
						(side > 0 ? 160 : 118) + rnd(id, 5u, 70), Shape::Needle });
				}
		};
		for (int k = 8; k < 100; k += 13)
			for (int side = -1; side <= 1; side += 2)
			{
				const uint32_t id = static_cast<uint32_t>(k * 2 + (side > 0));
				const int x = on(size / 2, length, k, 100, c), y = on(foot, length, k, 100, s);
				const int way = angle + side * (135 + rnd(id, 1u, 30)), run = size * (k < 20 ? 30 + k : 58 - k * 50 / 100) / 100 * (88 + rnd(id, 2u, 25)) / 100;
				out.push_back({ x, y, way, run, 14, 118, Shape::Twig });
				needles(x, y, way, run, id + 400u);
			}
		out.push_back({ size / 2, foot, angle, length, 26, 110, Shape::Twig });
		needles(size / 2, foot, angle, length, 900u);
		return;
	}
	if (sheet == Sheet::Twig)
	{
		// Bare wood: every branch forks into thinner ones.
		struct Fork { int x, y, angle, length, width; };
		std::vector<Fork> open = { { size / 2, foot, 768 + rnd(0u, 1u, 41) - 20, size * 42 / 100, 40 } };
		for (uint32_t i = 0; i < open.size() && i < 60u; ++i)
		{
			const Fork f = open[i];
			const int c = sine(f.angle + 256), s = sine(f.angle);
			out.push_back({ f.x, f.y, f.angle, f.length, f.width, 165 + rnd(i, 2u, 60), Shape::Twig });
			if (f.width < 12)
				continue;
			for (uint32_t k = 0; k < 3u; ++k)
			{
				const int at = 55 + static_cast<int>(k) * 22;
				out.reserve(out.size() + 1u);
				open.push_back({ on(f.x, f.length, at, 100, c), on(f.y, f.length, at, 100, s), f.angle + (k & 1u ? 1 : -1) * (55 + rnd(i * 4u + k, 3u, 60)) * (k == 2u ? 1 : 2) / 2,
					f.length * (62 + rnd(i * 4u + k, 4u, 16)) / 100, f.width * 62 / 100 });
			}
		}
		return;
	}
	if (sheet == Sheet::Frond)
	{
		const int long_ = size * 2;
		if (n == 0u) // a feather: a stem with narrow leaves close by each other, those by the foot shorter
		{
			for (int k = 6; k <= 100; k += 1)
				for (int side = -1; side <= 1; side += 2)
				{
					const uint32_t id = static_cast<uint32_t>(k * 2 + (side > 0));
					const int shape = k < 30 ? 55 + k * 3 / 2 : 100 - (k - 30) * (k - 30) * 60 / 4900;
					out.push_back({ long_ * 2 / 100 + long_ * 94 / 100 * k / 100, size / 2, side * (200 - k * 13 / 10 + rnd(id, 1u, 30)), size * 47 / 100 * shape / 100 * (86 + rnd(id, 2u, 20)) / 100, 30,
						140 + rnd(id, 3u, 90), Shape::Needle });
				}
			out.push_back({ 0, size / 2, 0, long_ * 97 / 100, 34, 190, Shape::Twig });
			return;
		}
		// A fan: broad fingers from one point, which is a third of the way up.
		for (int k = 0; k < 19; ++k)
		{
			const uint32_t id = static_cast<uint32_t>(k);
			const int off = k - 9;
			out.push_back({ size / 2, size * 60 / 100, 768 + off * 43 + rnd(id, 1u, 15) - 7, size * (54 - std::abs(off) * 2 + rnd(id, 2u, 5)) / 100, 74, 140 + rnd(id, 3u, 90), Shape::Leaf });
		}
		out.push_back({ size / 2, size * 99 / 100, 768, size * 40 / 100, 30, 170, Shape::Twig });
		return;
	}
	// Leaves on a forked twig, the far ones first so that the near ones lie over them. Broad: lobed
	// ones, each of three blades; Fine: more and smaller.
	const bool fine = sheet == Sheet::Fine;
	const int forks[7] = { 0, -110, 104, -190, 186, -60, 52 };
	for (int f = fine ? 6 : 4; f >= 0; --f)
	{
		const uint32_t uf = static_cast<uint32_t>(f);
		const int angle = 768 + forks[f] + rnd(uf, 1u, 41) - 20;
		const int length = size * ((f == 0 ? 72 : f < 3 ? 58 : f < 5 ? 42 : 66) - (fine ? 0 : 8) + rnd(uf, 2u, 6)) / 100; // clear of the edges
		const int c = sine(angle + 256), s = sine(angle);
		const int fx = size / 2, fy = foot - size * (f == 0 ? 0 : 6) / 100;
		out.push_back({ fx, fy, angle, length, 20, 110, Shape::Twig });
		for (int k = fine ? 22 : 26; k <= 100; k += fine ? 8 : 13)
		{
			const uint32_t id = uf * 200u + static_cast<uint32_t>(k);
			const int x = on(fx, length, k, 100, c), y = on(fy, length, k, 100, s);
			for (int side = -1; side <= 1; ++side)
			{
				if (side == 0 && k < 98 && rnd(id, 9u, 3) != 0)
					continue;
				const uint32_t li = id + static_cast<uint32_t>(side + 1) * 5000u;
				const int way = angle + side * (110 + rnd(li, 3u, 70)) + (side == 0 ? rnd(li, 3u, 61) - 30 : 0);
				const int reach = size * (fine ? 11 + rnd(li, 4u, 5) : 17 + rnd(li, 4u, 8)) / 100, bright = 150 + rnd(li, 5u, 100);
				if (!fine)
					for (int lobe = -1; lobe <= 1; lobe += 2)
						out.push_back({ x, y, way + lobe * (105 + rnd(li, 7u, 25)), reach * 70 / 100, size * 5 / 100, bright - 14, Shape::Leaf });
				out.push_back({ x, y, way, reach, size * (fine ? 4 + rnd(li, 6u, 2) : 5 + rnd(li, 6u, 3)) / 100, bright, Shape::Leaf });
			}
		}
	}
}

// Draws blades onto a place of the sheet: 3 x 3 points a pixel, how much of it is covered and with
// what brightness.
void draw(const std::vector<Blade> &blades, int ox, int oy, int width, int height, std::vector<uint8_t> &bgra)
{
	std::vector<uint8_t> value(static_cast<size_t>(width) * height * 9u, 0u);
	const int wide = width * 3, high = height * 3;
	for (const Blade &b : blades)
	{
		const int c = sine(b.angle + 256), s = sine(b.angle);
		const int reach = b.length + b.width;
		const int x0 = std::max(0, (b.x - reach) * 3 / 16), x1 = std::min(wide - 1, (b.x + reach) * 3 / 16);
		const int y0 = std::max(0, (b.y - reach) * 3 / 16), y1 = std::min(high - 1, (b.y + reach) * 3 / 16);
		for (int y = y0; y <= y1; ++y)
			for (int x = x0; x <= x1; ++x)
			{
				const int dx = x * 16 / 3 + 2 - b.x, dy = y * 16 / 3 + 2 - b.y;
				const int u = (dx * c + dy * s) / 16384, v = (dy * c - dx * s) / 16384;
				if (u < 0 || u > b.length)
					continue;
				const int t = u * 256 / std::max(b.length, 1); // 0 .. 256 from foot to tip
				int w = b.width;
				if (b.shape == Shape::Twig)
					w = std::max(b.width * (320 - t) / 320, 6);
				else if (b.shape == Shape::Leaf) // widest a third of the way along, pointed at the tip
					w = b.width * ((t < 96) ? 64 + t * 2 : 256 - (t - 96) * (t - 96) / 100) / 256;
				else
					w = b.width * (300 - t) / 300;
				const int av = v < 0 ? -v : v;
				if (av > w)
					continue;
				int bright = b.bright;
				if (b.shape == Shape::Leaf)
				{
					// A pale rib, one half a little darker than the other, the tip lighter.
					if (av * 8 < b.width)
						bright += 26;
					bright += (v < 0) ? -16 : 6;
					bright += t / 12 - 8;
				}
				else if (b.shape == Shape::Needle)
					bright += t / 6 - 20;
				value[static_cast<size_t>(y) * wide + x] = static_cast<uint8_t>(std::clamp(bright, 60, 252));
			}
	}
	for (int y = 0; y < height; ++y)
		for (int x = 0; x < width; ++x)
		{
			int sum = 0, count = 0;
			for (int j = 0; j < 3; ++j)
				for (int i = 0; i < 3; ++i)
					if (const int v = value[static_cast<size_t>(y * 3 + j) * wide + x * 3 + i])
					{
						sum += v;
						++count;
					}
			uint8_t *p = &bgra[(static_cast<size_t>(oy + y) * kSheetPixels + ox + x) * 4u];
			const int v = count ? sum / count : 170;
			// The brighter a leaf, the yellower.
			p[0] = static_cast<uint8_t>(v - v * std::max(v - 150, 0) / 700);
			p[1] = static_cast<uint8_t>(v);
			p[2] = static_cast<uint8_t>(v - 4);
			const bool rim = x < 2 || y < 2 || x >= width - 2 || y >= height - 2;
			p[3] = static_cast<uint8_t>(rim ? 0 : count * 255 / 9);
		}
}

// Smooth noise 0..255 that joins up after wx cells across and wy down.
int grain(int x, int y, int cx, int cy, int wx, int wy, uint32_t s)
{
	const int ix = x / cx, iy = y / cy, fx = x % cx, fy = y % cy;
	auto at = [&](int i, int j) { return static_cast<int>(hash(static_cast<uint32_t>(i % wx), static_cast<uint32_t>(j % wy), s) & 255u); };
	const int a = at(ix, iy) * (cx - fx) + at(ix + 1, iy) * fx, b = at(ix, iy + 1) * (cx - fx) + at(ix + 1, iy + 1) * fx;
	return (a * (cy - fy) + b * fy) / (cx * cy);
}

// Round the trunk along x, up it along y: furrowed; a birch's, white with dark scars; a pine's
// plates; a palm's rings.
void bark(std::vector<uint8_t> &bgra)
{
	const int wide = static_cast<int>(kSheetPixels / 4u), high = static_cast<int>(kSheetPixels);
	for (int column = 0; column < 4; ++column)
		for (int y = 0; y < high; ++y)
			for (int x = 0; x < wide; ++x)
			{
				const uint32_t s = static_cast<uint32_t>(column) * 9u + 40u;
				const int fine = grain(x, y, 4, 4, wide / 4, high / 4, s), broad = grain(x, y, 16, 32, wide / 16, high / 32, s + 1u);
				int v = 0;
				if (column == 0)
				{
					const int furrow = grain((x + broad / 32) % wide, y, 8, 64, wide / 8, high / 64, s + 2u);
					v = 105 + std::min(std::abs(furrow - 128) * 2, 110) + (fine - 128) / 5;
				}
				else if (column == 1)
				{
					const int scar = grain(x, y, 32, 8, wide / 32, high / 8, s + 2u);
					v = scar > 178 ? 92 : 222 + (fine - 128) / 10 + (broad - 128) / 8;
				}
				else if (column == 2)
				{
					const int crack = std::min(std::abs(grain(x, y, 16, 32, wide / 16, high / 32, s + 2u) - 128), std::abs(grain(x, y, 8, 16, wide / 8, high / 16, s + 3u) - 128) + 6);
					v = 98 + std::min(crack * 6, 105) + (broad - 128) / 6 + (fine - 128) / 6;
				}
				else
				{
					const int ring = (y + broad / 24) % 16;
					v = ring < 3 ? 105 : 165 + ring * 5 + (fine - 128) / 5;
				}
				uint8_t *p = &bgra[(static_cast<size_t>(y) * kSheetPixels + column * wide + x) * 4u];
				p[0] = p[1] = p[2] = static_cast<uint8_t>(std::clamp(v, 60, 250));
				p[3] = 255u;
			}
}

bool isConifer(Kind kind) { return kind == Kind::Pine || kind == Kind::Spruce || kind == Kind::Cypress; }
bool named(const std::string &names, std::initializer_list<const char *> words)
{
	std::string s;
	for (char c : names)
		s += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
	for (const char *w : words)
		if (s.find(w) != std::string::npos)
			return true;
	return false;
}

struct Vec { float x, y, z; };
Vec operator+(Vec a, Vec b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
Vec operator-(Vec a, Vec b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
Vec operator*(Vec a, float f) { return { a.x * f, a.y * f, a.z * f }; }
float dot(Vec a, Vec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
Vec cross(Vec a, Vec b) { return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x }; }
Vec toUnit(Vec a, Vec otherwise = { 0.0f, 0.0f, 1.0f })
{
	const float l = std::sqrt(dot(a, a));
	return l > 1e-4f ? a * (1.0f / l) : otherwise;
}
const float kGolden = 2.3999632f;
// Two steps, of a turn and of a height, that together never fall into a pattern.
float turnOf(uint32_t i) { return 6.2831853f * std::fmod(static_cast<float>(i) * 0.5698403f, 1.0f); }
float levelOf(uint32_t i) { return std::fmod(static_cast<float>(i) * 0.7548777f + 0.31f, 1.0f); }

struct Spot { float p[3]; float c[3]; };

// Grows the new tree within the measures of the old one.
struct Grower
{
	Crown &out;
	const std::vector<Spot> &spots; // where the old one had leaves, and their colours
	Vec centre, radius;
	float mean;
	const uint8_t *wood = nullptr; // the colour of its bark, if it is known
	bool fan = false, burnt = false;

	Grower(Crown &crown, const std::vector<Spot> &leaves) : out(crown), spots(leaves),
		centre{ crown.centre[0], crown.centre[1], crown.centre[2] }, radius{ crown.radius[0], crown.radius[1], crown.radius[2] },
		mean(std::cbrt(radius.x * radius.y * radius.z)) {}

	float any(uint32_t i, uint32_t s, float from, float to) const { return from + (to - from) * unit(hash(i, s, 21u)); }

	// The colour the old tree had nearest there, whichever side of it.
	void colour(Vec at, uint8_t c[3], float by = 1.0f) const
	{
		const float r = std::hypot(at.x - centre.x, at.y - centre.y);
		float best = 1e30f;
		const Spot *found = &spots.front();
		for (const Spot &s : spots)
		{
			const float dz = s.p[2] - at.z, dr = std::hypot(s.p[0] - centre.x, s.p[1] - centre.y) - r;
			const float d = dz * dz + dr * dr;
			if (d < best)
			{
				best = d;
				found = &s;
			}
		}
		for (int k = 0; k < 3; ++k)
			c[k] = static_cast<uint8_t>(std::clamp(found->c[k] * by, 0.0f, 255.0f));
	}

	void card(Vec at, Vec along, Vec normal, Vec round, Sheet sheet, float turn, float by = 1.0f)
	{
		Card c = {};
		const uint32_t i = static_cast<uint32_t>(out.cards.size());
		const Vec values[4] = { at, along, normal, round };
		float *const into[4] = { c.centre, c.along, c.normal, c.round };
		for (int k = 0; k < 4; ++k)
		{
			into[k][0] = values[k].x;
			into[k][1] = values[k].y;
			into[k][2] = values[k].z;
		}
		colour(at, c.color, by * any(i, 9u, 0.9f, 1.12f));
		c.sprite = static_cast<uint8_t>(hash(i, 8u, 21u) & 3u);
		c.sheet = sheet;
		c.turn = turn;
		out.cards.push_back(c);
	}

	uint16_t point(Vec p, Vec n, float u, float v, const uint8_t c[3], Sheet sheet)
	{
		out.solid.push_back({ { p.x, p.y, p.z }, { n.x, n.y, n.z }, { u, v }, { c[0], c[1], c[2] }, sheet });
		return static_cast<uint16_t>(out.solid.size() - 1u);
	}
	void limb() { out.limbs.push_back({ static_cast<uint32_t>(out.solid.size()), static_cast<uint32_t>(out.index.size()) }); }

	// A trunk or branch through some points, as thick as it is told at each.
	void tube(const std::vector<Vec> &way, const std::vector<float> &thick, int sides)
	{
		struct Look { int column; uint8_t c[3]; };
		static const Look looks[] = { { 0, { 96, 80, 62 } }, { 0, { 98, 80, 60 } }, { 1, { 206, 200, 188 } }, { 0, { 142, 130, 112 } }, { 0, { 92, 76, 56 } }, { 2, { 136, 98, 72 } },
			{ 0, { 92, 74, 58 } }, { 0, { 100, 80, 62 } }, { 3, { 146, 126, 98 } }, { 0, { 104, 92, 78 } } };
		const Look &look = looks[static_cast<size_t>(out.kind)];
		uint8_t c[3] = { look.c[0], look.c[1], look.c[2] };
		if (wood)
			std::copy(wood, wood + 3, c);
		else if (out.kind == Kind::Bare)
			colour(way.front(), c);
		const float inset = 2.0f / static_cast<float>(kSheetPixels);
		const uint16_t base = static_cast<uint16_t>(out.solid.size());
		Vec side = { 1.0f, 0.0f, 0.0f };
		float run = 0.0f;
		for (size_t i = 0; i < way.size(); ++i)
		{
			const Vec ahead = toUnit(way[std::min(i + 1u, way.size() - 1u)] - way[i ? i - 1u : 0u]);
			side = toUnit(side - ahead * dot(side, ahead), toUnit(cross(ahead, { 0.0f, 1.0f, 0.0f })));
			const Vec other = cross(ahead, side);
			if (i)
				run += std::sqrt(dot(way[i] - way[i - 1u], way[i] - way[i - 1u]));
			for (int k = 0; k <= sides; ++k)
			{
				const float a = 6.2831853f * static_cast<float>(k) / static_cast<float>(sides);
				const Vec n = side * std::cos(a) + other * std::sin(a);
				// The picture stands for 40 units of trunk; it does not repeat, so longer ones stretch it.
				const float u = (static_cast<float>(look.column) + static_cast<float>(k) / static_cast<float>(sides)) * 0.25f;
				point(way[i] + n * thick[i], n, std::clamp(u, look.column * 0.25f + inset, (look.column + 1) * 0.25f - inset), std::clamp(1.0f - run / 40.0f, inset, 1.0f - inset), c, Sheet::Bark);
			}
		}
		const uint16_t row = static_cast<uint16_t>(sides + 1);
		for (size_t i = 0; i + 1u < way.size(); ++i)
			for (int k = 0; k < sides; ++k)
			{
				const uint16_t a = static_cast<uint16_t>(base + i * row + static_cast<size_t>(k)), b = static_cast<uint16_t>(a + 1u);
				for (const uint16_t v : { a, b, static_cast<uint16_t>(b + row), a, static_cast<uint16_t>(b + row), static_cast<uint16_t>(a + row) })
					out.index.push_back(v);
			}
	}

	// Where the trunk is at a height (0..1 of it): never quite straight.
	Vec foot = {}, crest = {};
	float bend = 0.0f;
	Vec trunkAt(float t) const
	{
		const Vec p = foot + (crest - foot) * t;
		const float off = bend * std::sin(t * 5.5f) * t;
		return { p.x + off, p.y - off * 0.6f, p.z };
	}
	void trunk(float thick, float tip, float to = 1.0f)
	{
		const bool bush = out.kind == Kind::Bush, palm = out.kind == Kind::Palm;
		std::vector<Vec> way;
		std::vector<float> r;
		const int rings = bush ? 2 : palm ? 8 : 6;
		for (int i = 0; i < rings; ++i)
		{
			const float t = i == 0 ? -0.01f : to * static_cast<float>(i) / static_cast<float>(rings - 1);
			way.push_back(trunkAt(t));
			r.push_back((thick + (tip - thick) * std::max(t, 0.0f)) * (i == 0 ? 1.55f : 1.0f));
		}
		if (!bush) // the roots spread close to the ground
		{
			way.insert(way.begin() + 1, trunkAt(0.05f));
			r.insert(r.begin() + 1, thick);
		}
		tube(way, r, bush ? 4 : 6);
		limb();
	}
	// A branch from the trunk to a point, rising first and then bending over.
	void branch(float from, Vec to, float thick, float rise)
	{
		const Vec a = trunkAt(from);
		Vec mid = a + (to - a) * 0.5f;
		mid.z += rise;
		tube({ a, mid, to }, { thick, thick * 0.62f, thick * 0.2f }, 3);
		limb();
	}

	// How far the old crown reached from the trunk at a height.
	std::vector<float> outline;
	void measure()
	{
		outline.assign(12u, 0.0f);
		const float lo = centre.z - radius.z, high = radius.z * 2.0f;
		std::vector<std::vector<float>> far(outline.size());
		for (const Spot &s : spots)
		{
			const float t = (s.p[2] - lo) / high * static_cast<float>(outline.size());
			far[static_cast<size_t>(std::clamp(t, 0.0f, static_cast<float>(outline.size()) - 0.01f))].push_back(std::hypot(s.p[0] - centre.x, s.p[1] - centre.y));
		}
		for (size_t i = 0; i < outline.size(); ++i)
		{
			const float t = (static_cast<float>(i) + 0.5f) / static_cast<float>(outline.size());
			outline[i] = std::max(radius.x, radius.y) * (1.02f - t); // a cone, where nothing is seen
			if (far[i].size() >= 8u)
			{
				std::sort(far[i].begin(), far[i].end());
				outline[i] = std::clamp(far[i][far[i].size() * 9u / 10u] * 1.05f, outline[i] * 0.45f, std::max(radius.x, radius.y) * 1.1f);
			}
		}
	}
	float reach(float t) const
	{
		const float f = std::clamp(t * static_cast<float>(outline.size()) - 0.5f, 0.0f, static_cast<float>(outline.size()) - 1.001f);
		const size_t i = static_cast<size_t>(f);
		return outline[i] + (outline[i + 1u] - outline[i]) * (f - static_cast<float>(i));
	}

	void plant(const float at[3])
	{
		foot = { at[0], at[1], at[2] };
		crest = { centre.x, centre.y, centre.z + radius.z * 0.35f };
		const float height = centre.z + radius.z - foot.z;
		bend = height * 0.022f * (unit(hash(static_cast<uint32_t>(height * 8.0f), 3u, 5u)) - 0.5f) * 2.0f;
		switch (out.kind)
		{
		case Kind::Pine: case Kind::Spruce: case Kind::Cypress: conifer(height); break;
		case Kind::Palm: palm(height); break;
		case Kind::Bare: bare(height); break;
		case Kind::Bush: bush(height); break;
		default: leafy(height); break;
		}
	}

	// Masses of leaves, each on a branch of its own, with gaps and shade between them.
	void leafy(float height)
	{
		const bool birch = out.kind == Kind::Birch;
		const uint32_t masses = birch ? 11u : 10u; // the last one in the middle, so that nothing shows through
		const Sheet sheet = out.kind == Kind::Broad ? Sheet::Broad : Sheet::Fine;
		const float thick = height * (birch ? 0.019f : 0.028f);
		trunk(thick, thick * 0.45f);
		std::vector<Vec> way(masses), middle(masses);
		for (uint32_t i = 0; i < masses; ++i)
		{
			if (i + 1u == masses)
			{
				way[i] = { 0.0f, 0.0f, 0.6f };
				middle[i] = centre;
				continue;
			}
			const float up = i == 0u ? 0.95f : 0.68f - 1.12f * (static_cast<float>(i) - 0.5f) / static_cast<float>(masses - 2u);
			const float a = static_cast<float>(i) * kGolden + any(i, 1u, -0.3f, 0.3f), flat = std::sqrt(std::max(1.0f - up * up, 0.0f));
			way[i] = { flat * std::cos(a), flat * std::sin(a), up };
			const float far = any(i, 2u, 0.5f, 0.62f);
			middle[i] = { centre.x + way[i].x * radius.x * far, centre.y + way[i].y * radius.y * far, centre.z + way[i].z * radius.z * far };
		}
		for (uint32_t i = 0; i + 1u < masses; ++i)
			branch(std::clamp((middle[i].z - foot.z) / std::max(crest.z - foot.z, 0.1f) - any(i, 3u, 0.24f, 0.36f), 0.28f, 0.95f), middle[i], thick * 0.5f, mean * 0.05f);
		const float size = mean * (birch ? 0.31f : 0.355f);
		for (uint32_t i = 0; i < kMaxCards; ++i)
		{
			const uint32_t m = i % masses, k = i / masses;
			// Round the mass, less on the side towards the trunk.
			const float up = 0.9f - 1.5f * std::fmod(static_cast<float>(k) * 0.618034f + any(m, 4u, 0.0f, 1.0f), 1.0f), a = static_cast<float>(k) * kGolden + static_cast<float>(m) * 1.3f;
			const float flat = std::sqrt(std::max(1.0f - up * up, 0.0f));
			const Vec n = toUnit(Vec{ flat * std::cos(a), flat * std::sin(a), up } + way[m] * 0.75f);
			const float far = any(i, 5u, 0.26f, 0.42f);
			Vec p = middle[m] + Vec{ n.x * radius.x, n.y * radius.y, n.z * radius.z } * far;
			const Vec rel = { (p.x - centre.x) / radius.x, (p.y - centre.y) / radius.y, (p.z - centre.z) / radius.z };
			const float l = std::sqrt(dot(rel, rel));
			if (l > 0.93f)
				p = centre + (p - centre) * (0.93f / l);
			const Vec lies = toUnit(n + Vec{ any(i, 6u, -0.6f, 0.6f), any(i, 7u, -0.6f, 0.6f), 0.35f });
			Vec g = Vec{ way[m].x + n.x, way[m].y + n.y, 0.45f + any(i, 10u, -0.5f, 0.5f) } + Vec{ any(i, 11u, -0.5f, 0.5f), any(i, 12u, -0.5f, 0.5f), 0.0f };
			g = toUnit(g - lies * dot(g, lies), { 1.0f, 0.0f, 0.0f });
			card(p, g * (size * any(i, 13u, 0.8f, 1.25f)), lies, toUnit(n * 0.6f + rel * 0.55f + Vec{ 0.0f, 0.0f, 0.12f }), sheet, 0.5f);
		}
	}

	// Leaves from the ground up, in a dome.
	void bush(float height)
	{
		crest = { centre.x, centre.y, centre.z };
		trunk(height * 0.022f, height * 0.014f);
		for (uint32_t i = 0; i < kMaxCards; ++i)
		{
			const float r = std::sqrt(levelOf(i)) * 0.8f, a = turnOf(i), up = std::sqrt(1.0f - r * r);
			const Vec away = { std::cos(a), std::sin(a), 0.0f };
			const Vec p = { centre.x + away.x * radius.x * r, centre.y + away.y * radius.y * r, centre.z + radius.z * (up * 0.95f - 0.55f + any(i, 5u, -0.3f, 0.1f)) };
			const Vec lies = toUnit(away * r + Vec{ any(i, 6u, -0.5f, 0.5f), any(i, 7u, -0.5f, 0.5f), up + 0.2f });
			Vec g = away * (0.4f + r) + Vec{ any(i, 10u, -0.4f, 0.4f), any(i, 11u, -0.4f, 0.4f), 0.5f };
			g = toUnit(g - lies * dot(g, lies), { 1.0f, 0.0f, 0.0f });
			card(p, g * (std::cbrt(radius.x * radius.y * std::max(radius.z, radius.x * 0.5f)) * any(i, 13u, 0.36f, 0.54f)), lies, toUnit(away * r + Vec{ any(i, 14u, -0.3f, 0.3f), any(i, 15u, -0.3f, 0.3f), up }), Sheet::Fine, 0.45f);
		}
	}

	void conifer(float height)
	{
		measure();
		const bool pine = out.kind == Kind::Pine, cypress = out.kind == Kind::Cypress;
		const float lo = centre.z - radius.z, high = radius.z * 2.0f, thick = height * (pine ? 0.0185f : 0.017f);
		crest = { centre.x, centre.y, centre.z + radius.z * 0.97f };
		trunk(thick, thick * 0.14f);
		const float tiers = pine ? 8.0f : 11.0f;
		for (uint32_t i = 0; i < kMaxCards; ++i)
		{
			// More of them where the crown is wide; in tiers, as such trees grow.
			const float f = levelOf(i);
			float t = cypress ? f : 1.0f - std::pow(f * 0.985f + 0.004f, 0.62f);
			const float a = turnOf(i);
			if (!cypress)
				t = (std::floor(t * tiers) + 0.5f + any(i, 1u, -0.16f, 0.16f)) / tiers;
			const Vec away = { std::cos(a), std::sin(a), 0.0f };
			const float r = std::max(reach(t), height * (cypress ? 0.02f : 0.075f)), z = lo + high * t;
			const Vec axis = { centre.x, centre.y, z };
			if (cypress)
			{
				const float half = std::max(r * 1.05f, height * 0.1f);
				card(axis + away * (r * 0.5f) + Vec{ 0.0f, 0.0f, half * 0.2f }, toUnit(away * 0.16f + Vec{ 0.0f, 0.0f, 1.0f }) * half, away, toUnit(away + Vec{ 0.0f, 0.0f, 0.25f }), Sheet::Bough, 0.4f, 1.15f);
				continue;
			}
			if (i == 0u) // the tip
			{
				const float half = height * 0.07f;
				card({ centre.x, centre.y, lo + high - half * 0.9f }, { 0.0f, 0.0f, half }, { 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f }, pine ? Sheet::Needle : Sheet::Bough, 0.8f, 1.2f);
				continue;
			}
			// Young boughs near the top rise, the old ones below hang.
			const float slope = pine ? 0.55f * t - 0.02f : 0.75f * t - 0.42f;
			const Vec along = toUnit(away + Vec{ 0.0f, 0.0f, slope }), across = { -away.y, away.x, 0.0f }, lies = toUnit(cross(along, across));
			if (pine)
			{
				// Tufts at the ends of the boughs, and fewer half way along.
				const float far = (i % 3u == 2u ? 0.42f : 0.74f) * any(i, 2u, 0.86f, 1.1f), half = std::max(mean * 0.27f, r * 0.34f) * any(i, 3u, 0.85f, 1.15f);
				const Vec end = axis + along * (r * far);
				card(end, toUnit(along + Vec{ 0.0f, 0.0f, 0.35f }) * half, lies, toUnit(away * 0.8f + Vec{ 0.0f, 0.0f, 0.75f }), Sheet::Needle, 0.4f, 1.22f);
				if (i < 34u && i % 3u != 2u)
					branch(std::clamp((z - foot.z) / (crest.z - foot.z) - 0.02f, 0.02f, 0.98f), end, thick * 0.32f, 0.0f);
			}
			else
			{
				const float half = r * 0.52f * any(i, 3u, 0.88f, 1.12f);
				card(axis + along * (r * 0.43f), along * half, lies, toUnit(away * 0.75f + Vec{ 0.0f, 0.0f, 0.8f }), Sheet::Bough, 0.22f, 1.22f);
			}
		}
	}

	void palm(float height)
	{
		crest = { centre.x, centre.y, centre.z + radius.z * 0.3f };
		bend = height * 0.016f;
		trunk(height * 0.016f, height * 0.0115f);
		const float reach = std::max(radius.x, radius.y) * 1.12f;
		const Vec heart = trunkAt(1.0f);
		uint8_t c[3], dry[3] = { 150, 122, 78 };
		if (burnt)
			for (int k = 0; k < 3; ++k)
				dry[k] = static_cast<uint8_t>(dry[k] / 2 + 6); // singed
		const uint32_t living = 14u;
		for (uint32_t i = 0; i < living + 9u; i += burnt && i < living ? 2u : 1u)
		{
			const bool dead = i >= living; // these hang down along the trunk
			colour({ heart.x + reach * 0.5f, heart.y, heart.z }, c, 1.1f);
			const float a = static_cast<float>(i) * kGolden + any(i, 1u, -0.15f, 0.15f);
			if (fan && !dead)
				fanned(heart, a, reach * any(i, 2u, 0.82f, 1.0f), 1.15f - 0.16f * static_cast<float>(i), c);
			else
				frond(heart, a, dead ? reach * any(i, 2u, 0.62f, 0.78f) : reach * any(i, 2u, 0.9f, 1.08f) * (burnt ? 0.8f : 1.0f), dead ? any(i, 3u, -2.2f, -1.2f) : 1.05f - 0.085f * static_cast<float>(i), dead ? 0.35f : 1.5f, dead ? dry : c, dead ? 0.75f : burnt ? 0.3f : 1.0f);
			limb();
		}
	}
	// A round fan on a stalk, a little folded along its middle.
	void fanned(Vec heart, float a, float length, float slope, const uint8_t c[3])
	{
		const float angle = std::atan(slope), edge = 2.0f / static_cast<float>(kSheetPixels);
		const Vec away = { std::cos(a), std::sin(a), 0.0f }, across = { -away.y, away.x, 0.0f };
		const Vec along = away * std::cos(angle) + Vec{ 0.0f, 0.0f, std::sin(angle) }, over = away * std::cos(angle - 0.8f) + Vec{ 0.0f, 0.0f, std::sin(angle - 0.8f) };
		const Vec up = cross(over, across);
		const float half = length * 0.46f;
		const uint16_t base = static_cast<uint16_t>(out.solid.size());
		const Vec row[3] = { heart, heart + along * (length * 0.36f), heart + along * (length * 0.36f) + over * (length * 0.68f) };
		const float v[3] = { 1.0f - edge, 0.83f, 0.5f + edge };
		for (int i = 0; i < 3; ++i)
			for (int side = -1; side <= 1; ++side)
				point(row[i] + across * (half * static_cast<float>(side)) - up * (side ? half * 0.3f : 0.0f), toUnit(up + across * (0.3f * static_cast<float>(side))),
					0.25f + static_cast<float>(side) * (0.25f - edge), v[i], c, Sheet::Frond);
		for (int i = 0; i < 2; ++i)
			for (int k = 0; k < 2; ++k)
			{
				const uint16_t q = static_cast<uint16_t>(base + i * 3 + k);
				for (const uint16_t p : { q, static_cast<uint16_t>(q + 3u), static_cast<uint16_t>(q + 4u), q, static_cast<uint16_t>(q + 4u), static_cast<uint16_t>(q + 1u) })
					out.index.push_back(p);
			}
	}
	// A palm's leaf: it leaves the crown at a slope and bends over; both halves hang a little.
	void frond(Vec heart, float a, float length, float slope, float over, const uint8_t c[3], float wide)
	{
		const Vec away = { std::cos(a), std::sin(a), 0.0f }, across = { -away.y, away.x, 0.0f };
		const int steps = 5;
		const float half = length * 0.22f * wide, step = length * 1.12f / static_cast<float>(steps), edge = 2.0f / static_cast<float>(kSheetPixels);
		const uint16_t base = static_cast<uint16_t>(out.solid.size());
		Vec p = heart;
		float angle = std::atan(slope);
		for (int i = 0; i <= steps; ++i)
		{
			const Vec along = away * std::cos(angle) + Vec{ 0.0f, 0.0f, std::sin(angle) }, up = cross(along, across);
			const float u = std::clamp(static_cast<float>(i) / static_cast<float>(steps), edge, 1.0f - edge);
			for (int side = -1; side <= 1; ++side)
			{
				const Vec at = p + across * (half * static_cast<float>(side)) - up * (side ? half * 0.36f : 0.0f);
				point(at, toUnit(up + across * (0.35f * static_cast<float>(side))), u, 0.25f + static_cast<float>(side) * (0.25f - edge), c, Sheet::Frond);
			}
			p = p + along * step;
			angle = std::max(angle - over / static_cast<float>(steps) * (0.6f + 0.2f * static_cast<float>(i)), -1.45f);
		}
		for (int i = 0; i < steps; ++i)
			for (int k = 0; k < 2; ++k)
			{
				const uint16_t q = static_cast<uint16_t>(base + i * 3 + k);
				for (const uint16_t v : { q, static_cast<uint16_t>(q + 3u), static_cast<uint16_t>(q + 4u), q, static_cast<uint16_t>(q + 4u), static_cast<uint16_t>(q + 1u) })
					out.index.push_back(v);
			}
	}

	void bare(float height)
	{
		const float thick = height * 0.024f;
		crest = { centre.x, centre.y, centre.z + radius.z * 0.75f };
		trunk(thick, thick * 0.3f);
		const float size = mean * 0.42f;
		for (uint32_t i = 0; i < 36u; ++i)
		{
			const float t = levelOf(i), a = turnOf(i);
			const Vec away = { std::cos(a), std::sin(a), 0.0f };
			const float r = std::max(radius.x, radius.y) * (0.95f - 0.6f * t) * any(i, 1u, 0.7f, 1.0f);
			const float from = std::max(0.36f + 0.6f * t, 0.05f);
			const Vec root = trunkAt(from), tip = root + away * r * 0.62f + Vec{ 0.0f, 0.0f, r * 0.5f };
			if (i < 11u)
				branch(from, tip, thick * (0.5f - 0.25f * t), 0.0f);
			const Vec along = toUnit(away + Vec{ 0.0f, 0.0f, 0.7f }), across = { -away.y, away.x, 0.0f };
			card(root + along * (r * 0.7f), along * std::min(size, r * 0.55f), toUnit(cross(along, across) + across * any(i, 2u, -0.8f, 0.8f)), toUnit(away + Vec{ 0.0f, 0.0f, 0.5f }), Sheet::Twig, 0.45f);
		}
	}
};
}

Kind kindFromName(const std::string &names)
{
	if (named(names, { "cactus", "stump", "log", "grass", "reed", "corn", "wheat", "crop", "flower", "weed", "vine", "bamboo", "fern", "rock",
		"cattail", "yucca", "agave", "banana" }))
		return Kind::Keep;
	const bool dead = named(names, { "dead", "burn" });
	if (named(names, { "palm" }))
		return dead ? Kind::Keep : Kind::Palm;
	if (dead)
		return Kind::Bare;
	if (named(names, { "cypress", "juniper" }))
		return Kind::Cypress;
	if (named(names, { "spruce", "fir", "conifer", "cedar", "evergreen", "xmas" }))
		return Kind::Spruce;
	if (named(names, { "pine" }))
		return Kind::Pine;
	if (named(names, { "snow" }))
		return Kind::Keep;
	if (named(names, { "bush", "shrub", "hedge" }))
		return Kind::Bush;
	if (named(names, { "birch", "aspen", "poplar" }))
		return Kind::Birch;
	if (named(names, { "dogw" }))
		return Kind::Dogwood;
	return Kind::Broad;
}

bool isTreeByName(const std::string &names)
{
	return named(names, { "maple", "dogw", "birch", "oak", "elm", "aspen", "poplar", "willow", "tree", "dead", "burn" });
}

const char *kindName(Kind kind)
{
	static const char *const names[] = { "as it was", "broad", "birch", "dogwood", "bush", "pine", "spruce", "cypress", "palm", "bare" };
	return names[static_cast<size_t>(kind)];
}

bool uses(Kind kind, Sheet sheet)
{
	switch (sheet)
	{
	case Sheet::Broad: return kind == Kind::Broad;
	case Sheet::Fine: return kind == Kind::Birch || kind == Kind::Dogwood || kind == Kind::Bush;
	case Sheet::Needle: return kind == Kind::Pine;
	case Sheet::Bough: return kind == Kind::Spruce || kind == Kind::Cypress;
	case Sheet::Twig: return kind == Kind::Bare || kind == Kind::Broad || kind == Kind::Birch || kind == Kind::Dogwood; // (those without leaves)
	case Sheet::Frond: return kind == Kind::Palm;
	case Sheet::Bark: return kind != Kind::Keep;
	}
	return false;
}

void makeSheet(Sheet sheet, std::vector<uint8_t> &bgra)
{
	const int half = static_cast<int>(kSheetPixels / 2u);
	bgra.assign(static_cast<size_t>(kSheetPixels) * kSheetPixels * 4u, 0u);
	if (sheet == Sheet::Bark)
	{
		bark(bgra);
		return;
	}
	std::vector<Blade> blades;
	for (uint32_t n = 0; n < (sheet == Sheet::Frond ? 3u : 4u); ++n)
	{
		spray(sheet, n, blades);
		if (sheet == Sheet::Frond)
			draw(blades, n == 2u ? half : 0, n == 0u ? 0 : half, n == 0u ? half * 2 : half, half, bgra);
		else
			draw(blades, static_cast<int>(n & 1u) * half, static_cast<int>(n >> 1) * half, half, half, bgra);
	}
}

// GeneralsX @bugfix Jarrod Strachan 24/12/2026 One tree, one colour: that of its usual leaf, a little
// darker below. Each spray used to take the colour of the one spot of the picture it stands at, and
// a painted light, shadow or grey foot there coloured all of a bough.
void settleColours(std::vector<Spot> &spots, bool conifer)
{
	const auto isSnow = [](const Spot &s) { return std::min(s.c[0], std::min(s.c[1], s.c[2])) > 105.0f && std::max(s.c[0], std::max(s.c[1], s.c[2])) < std::min(s.c[0], std::min(s.c[1], s.c[2])) * 1.3f; };
	size_t white = 0u;
	for (const Spot &s : spots)
		white += conifer && isSnow(s) ? 1u : 0u;
	const bool snowed = white * 5u > spots.size() * 3u; // all of it, not only its foot
	std::vector<const Spot *> usual;
	for (const Spot &s : spots)
		if (!conifer || isSnow(s) == snowed)
			usual.push_back(&s);
	float c[3] = {};
	for (int k = 0; k < 3; ++k)
	{
		std::vector<float> v;
		for (const Spot *s : usual)
			v.push_back(s->c[k]);
		std::sort(v.begin(), v.end());
		const size_t from = v.size() * 3u / 10u, to = std::max(v.size() * 7u / 10u, from + 1u);
		for (size_t i = from; i < to; ++i)
			c[k] += v[i] / static_cast<float>(to - from);
	}
	float lo = 1e30f, hi = -1e30f;
	for (const Spot &s : spots)
	{
		lo = std::min(lo, s.p[2]);
		hi = std::max(hi, s.p[2]);
	}
	for (Spot &s : spots)
		for (int k = 0; k < 3; ++k)
			s.c[k] = c[k] * (0.90f + 0.16f * (s.p[2] - lo) / std::max(hi - lo, 0.01f));
}

bool grow(Kind kind, const Mesh &mesh, const Picture &pic, Crown &out)
{
	out = Crown();
	const uint32_t triangles = static_cast<uint32_t>(mesh.index.size() / 3u);
	if (kind == Kind::Keep || !mesh.position || !mesh.uv || !pic.bgra || triangles == 0u || mesh.vertexCount < 3u)
		return false;
	auto pos = [&](uint32_t t, uint32_t k) { return mesh.position + mesh.index[t * 3u + k] * 3u; };
	auto uvAt = [&](uint32_t t, uint32_t k) { return mesh.uv + mesh.index[t * 3u + k] * 2u; };
	std::vector<float> sizes(triangles);
	float total = 0.0f;
	for (uint32_t t = 0; t < triangles; ++t)
	{
		const float *a = pos(t, 0), *b = pos(t, 1), *c = pos(t, 2);
		const float e[3] = { b[0] - a[0], b[1] - a[1], b[2] - a[2] }, f[3] = { c[0] - a[0], c[1] - a[1], c[2] - a[2] };
		const float x = e[1] * f[2] - e[2] * f[1], y = e[2] * f[0] - e[0] * f[2], z = e[0] * f[1] - e[1] * f[0];
		total += sizes[t] = std::sqrt(x * x + y * y + z * z);
	}
	if (!(total > 1e-4f))
		return false;

	std::vector<Spot> spots;
	std::vector<Spot> wood; // what is not leaves
	uint32_t solid = 0u;
	const float samples = 1500.0f;
	float carry = 0.0f;
	const int w = static_cast<int>(pic.width), h = static_cast<int>(pic.height);
	const int step = std::max(1, static_cast<int>(pic.reach) / 128);
	for (uint32_t t = 0; t < triangles; ++t)
	{
		carry += samples * sizes[t] / total;
		const int n = std::max(static_cast<int>(carry), 6);
		carry = std::max(carry - static_cast<float>(n), 0.0f);
		for (int i = 0; i < n; ++i)
		{
			const uint32_t r = hash(t, static_cast<uint32_t>(i), 77u);
			float a = unit(r), b = unit(r >> 15);
			if (a + b > 1.0f) { a = 1.0f - a; b = 1.0f - b; }
			const float c = 1.0f - a - b;
			const float *u0 = uvAt(t, 0), *u1 = uvAt(t, 1), *u2 = uvAt(t, 2);
			const int px = static_cast<int>((u0[0] * c + u1[0] * a + u2[0] * b) * static_cast<float>(w));
			const int py = static_cast<int>((u0[1] * c + u1[1] * a + u2[1] * b) * static_cast<float>(h));
			// The colour round this point, of what is not cut away.
			float sum[3] = {}, count = 0.0f;
			for (int j = -2; j <= 2; ++j)
				for (int k = -2; k <= 2; ++k)
				{
					const int x = std::clamp(px + k * step, 0, w - 1), y = std::clamp(py + j * step, 0, h - 1);
					const uint8_t *q = pic.bgra + static_cast<size_t>(y) * pic.pitch + static_cast<size_t>(x) * 4u;
					if (q[3] >= 96u)
					{
						sum[0] += q[2]; sum[1] += q[1]; sum[2] += q[0];
						count += 1.0f;
					}
				}
			if (count < 13.0f)
				continue; // on the edge or outside
			++solid;
			for (float &v : sum)
				v /= count;
			Spot s;
			for (int k = 0; k < 3; ++k)
			{
				s.p[k] = pos(t, 0)[k] * c + pos(t, 1)[k] * a + pos(t, 2)[k] * b;
				s.c[k] = sum[k];
			}
			// Green; or the yellow and red of autumn, brighter in colour than any bark; or, on a
			// conifer, snow. Not bark or soil.
			const float most = std::max(sum[0], std::max(sum[1], sum[2])), least = std::min(sum[0], std::min(sum[1], sum[2]));
			const bool green = sum[1] >= sum[0] * 0.92f && sum[1] >= sum[2] * 1.05f && sum[1] >= 12.0f;
			const bool autumn = sum[0] > sum[2] && most > 70.0f && most - least > most * 0.56f;
			const bool snowy = isConifer(kind) && least > 105.0f;
			(kind != Kind::Bare && (green || autumn || snowy) ? spots : wood).push_back(s);
		}
	}
	out.leafShare = solid ? static_cast<float>(spots.size()) / static_cast<float>(solid) : 0.0f;
	if (kind == Kind::Bare)
		spots = wood;
	else if (out.leafShare < 0.3f)
		return false;
	if (spots.size() < 40u)
		return false;
	settleColours(spots, isConifer(kind));

	// The round of the crown, from all but the outermost points each way.
	for (int k = 0; k < 3; ++k)
	{
		std::vector<float> v;
		v.reserve(spots.size());
		for (const Spot &s : spots)
			v.push_back(s.p[k]);
		std::sort(v.begin(), v.end());
		const float lo = v[v.size() / 50u], hi = v[v.size() - 1u - v.size() / 50u];
		out.centre[k] = (lo + hi) * 0.5f;
		out.radius[k] = std::max((hi - lo) * 0.54f, 0.01f);
	}
	const float widest = std::max(out.radius[0], out.radius[1]);
	for (int k = 0; k < 2; ++k)
		out.radius[k] = std::max(out.radius[k], widest * 0.35f);
	out.radius[2] = std::max(out.radius[2], widest * 0.2f);
	if (out.radius[2] < 1.5f || widest < 1.5f)
		return false; // a tuft on the ground

	out.kind = kind;
	Grower grower(out, spots);
	// The trunk stands where the lowest of its wood is, or below the crown.
	float low = mesh.position[2];
	for (uint32_t i = 1; i < mesh.vertexCount; ++i)
		low = std::min(low, mesh.position[i * 3u + 2u]);
	float foot[3] = { 0.0f, 0.0f, 0.0f }, n = 0.0f;
	const float top = out.centre[2] + out.radius[2];
	for (const Spot &s : wood)
		if (s.p[2] < low + (top - low) * 0.2f)
		{
			for (int k = 0; k < 2; ++k)
				foot[k] += s.p[k];
			n += 1.0f;
		}
	for (int k = 0; k < 2; ++k)
		foot[k] = n >= 8.0f ? foot[k] / n : out.centre[k];
	foot[2] = low;
	grower.plant(foot);
	return true;
}

uint32_t cardCount(const Crown &crown, float strength)
{
	// Small ones need fewer; a slender conifer as many as its height asks for.
	const float mean = std::max(std::cbrt(crown.radius[0] * crown.radius[1] * crown.radius[2]), isConifer(crown.kind) ? crown.radius[2] * 0.8f : 0.0f);
	const float n = static_cast<float>(kUsualCards) * strength * std::clamp(mean / 10.0f, 0.45f, isConifer(crown.kind) ? 1.7f : 1.0f);
	return std::min(static_cast<uint32_t>(std::max(n, 0.0f)), static_cast<uint32_t>(crown.cards.size()));
}

void grow(Kind kind, const Measures &shape, Crown &out)
{
	out = Crown();
	out.kind = kind;
	std::copy(shape.centre, shape.centre + 3, out.centre);
	std::copy(shape.radius, shape.radius + 3, out.radius);
	// Lighter leaves above, darker ones below.
	std::vector<Spot> spots;
	for (int i = 0; i < 3; ++i)
	{
		Spot s;
		for (int k = 0; k < 3; ++k)
		{
			s.p[k] = shape.centre[k] + (k == 2 ? shape.radius[2] * 0.8f * static_cast<float>(i - 1) : 0.0f);
			s.c[k] = static_cast<float>(shape.leaf[k]) * (0.88f + 0.12f * static_cast<float>(i));
		}
		spots.push_back(s);
	}
	Grower grower(out, spots);
	grower.wood = shape.wood;
	grower.fan = shape.fan;
	grower.burnt = shape.burnt;
	grower.plant(shape.foot);
}

void corners(const Card &card, const float look[3], Corner out[4])
{
	float n[3], g[3], l = 0.0f, d = 0.0f, size = 0.0f;
	const float side = (card.normal[0] * look[0] + card.normal[1] * look[1] + card.normal[2] * look[2]) > 0.0f ? -1.0f : 1.0f;
	for (int k = 0; k < 3; ++k)
	{
		n[k] = card.normal[k] * side * (1.0f - card.turn) - look[k] * card.turn;
		l += n[k] * n[k];
		size += card.along[k] * card.along[k];
	}
	l = std::sqrt(l);
	for (int k = 0; k < 3; ++k)
	{
		n[k] /= l; // never 0: the two point the same way
		d += n[k] * card.along[k];
	}
	l = 0.0f;
	for (int k = 0; k < 3; ++k)
	{
		g[k] = card.along[k] - n[k] * d;
		l += g[k] * g[k];
	}
	// Seen straight along its twig a spray becomes shorter, but not nothing.
	size = std::sqrt(size);
	l = std::sqrt(l);
	const float stretch = (l > 1e-4f) ? std::max(1.0f, 0.75f * size / l) : 1.0f;
	for (float &v : g)
		v *= stretch;
	l = std::max(l * stretch, 1e-4f);
	const float a[3] = { (n[1] * g[2] - n[2] * g[1]) * size / l, (n[2] * g[0] - n[0] * g[2]) * size / l, (n[0] * g[1] - n[1] * g[0]) * size / l };
	const float edge = 1.0f / static_cast<float>(kSheetPixels); // keeps clear of the next spray
	for (int c = 0; c < 4; ++c)
	{
		const bool right = c == 1 || c == 2, tip = c >= 2;
		for (int k = 0; k < 3; ++k)
			out[c].position[k] = card.centre[k] + a[k] * (right ? 1.0f : -1.0f) + g[k] * (tip ? 1.2f : -0.8f);
		out[c].uv[0] = static_cast<float>(card.sprite & 1u) * 0.5f + (right ? 0.5f - edge : edge);
		out[c].uv[1] = static_cast<float>(card.sprite >> 1) * 0.5f + (tip ? edge : 0.5f - edge);
		out[c].bright = tip ? 1.1f : 0.68f;
	}
}

namespace
{
// How much of the sun is left after coming through the leaves: through the ellipsoid of the crown.
// up: where that point is in it (-1..1); inside: 0 at the skin of the crown, 1 in the middle.
float sunLeft(const Crown &crown, const Light &light, const float position[3], float &up, float &inside)
{
	float rel[3], s[3], a = 0.0f, b = 0.0f, c = -1.0f;
	for (int k = 0; k < 3; ++k)
	{
		rel[k] = (position[k] - crown.centre[k]) / crown.radius[k];
		s[k] = light.toSun[k] / crown.radius[k];
		a += s[k] * s[k];
		b += rel[k] * s[k];
		c += rel[k] * rel[k];
	}
	up = std::clamp(rel[2], -1.0f, 1.0f);
	inside = std::clamp(-c, 0.0f, 1.0f);
	const float mean = (crown.radius[0] + crown.radius[1] + crown.radius[2]) / 3.0f;
	const float disc = b * b - a * c;
	return (disc > 0.0f && a > 1e-9f) ? std::exp(-0.7f * std::max(-b + std::sqrt(disc), 0.0f) / a / mean) : 1.0f;
}
const float kGlow[3] = { 1.05f, 1.2f, 0.5f }; // sun through a leaf comes out yellow-green
}

void shade(const Crown &crown, const Light &light, const float position[3], const float normal[3], float out[3])
{
	float up, inside;
	const float reach = sunLeft(crown, light, position, up, inside);
	const float facing = normal[0] * light.toSun[0] + normal[1] * light.toSun[1] + normal[2] * light.toSun[2];
	const float into = std::max(light.look[0] * light.toSun[0] + light.look[1] * light.toSun[1] + light.look[2] * light.toSun[2], 0.0f);
	const float front = std::max(facing * 0.65f + 0.35f, 0.0f) * reach;
	const float behind = std::max(0.45f - facing * 0.55f, 0.0f) * reach * (0.4f + 0.9f * into * into);
	const float open = (1.12f - 0.45f * inside) * (0.85f + 0.15f * up);
	for (int k = 0; k < 3; ++k)
		out[k] = light.ambient[k] * open + light.sun[k] * (front * 1.35f + behind * 1.05f * kGlow[k]);
}

void shadeSolid(const Crown &crown, const Light &light, const Solid &at, float out[3])
{
	const float facing = at.normal[0] * light.toSun[0] + at.normal[1] * light.toSun[1] + at.normal[2] * light.toSun[2];
	if (at.sheet == Sheet::Frond)
	{
		const float front = std::max(facing * 0.85f + 0.15f, 0.0f), behind = std::max(0.3f - facing * 0.6f, 0.0f);
		for (int k = 0; k < 3; ++k)
			out[k] = light.ambient[k] * (0.85f + 0.2f * at.normal[2]) + light.sun[k] * (front * 1.2f + behind * kGlow[k]);
		return;
	}
	float up, inside;
	float reach = sunLeft(crown, light, at.position, up, inside);
	if (crown.kind == Kind::Bare || crown.kind == Kind::Palm)
	{
		reach = 1.0f; // nothing much in the way
		inside *= 0.3f;
	}
	for (int k = 0; k < 3; ++k)
		out[k] = light.ambient[k] * (1.05f - 0.5f * inside) + light.sun[k] * std::max(facing, 0.0f) * reach * 1.15f;
}

float coverage(const uint8_t *bgra, uint32_t pitch, uint32_t width, uint32_t height, uint32_t ref)
{
	uint32_t n = 0u;
	for (uint32_t y = 0; y < height; ++y)
		for (uint32_t x = 0; x < width; ++x)
			n += bgra[static_cast<size_t>(y) * pitch + x * 4u + 3u] >= ref ? 1u : 0u;
	return (width && height) ? static_cast<float>(n) / static_cast<float>(width * height) : 0.0f;
}

void matchCoverage(uint8_t *bgra, uint32_t pitch, uint32_t width, uint32_t height, uint32_t ref, float wanted)
{
	if (!width || !height || wanted <= 0.0f || wanted >= 1.0f)
		return;
	uint32_t count[256] = {};
	for (uint32_t y = 0; y < height; ++y)
		for (uint32_t x = 0; x < width; ++x)
			++count[bgra[static_cast<size_t>(y) * pitch + x * 4u + 3u]];
	// The alpha that as many pixels reach as should show; it becomes ref.
	const uint32_t target = static_cast<uint32_t>(wanted * static_cast<float>(width * height) + 0.5f);
	uint32_t at = 255u, n = count[255];
	while (at > 8u && n < target)
		n += count[--at];
	if (at >= ref)
		return; // already enough
	for (uint32_t y = 0; y < height; ++y)
		for (uint32_t x = 0; x < width; ++x)
		{
			uint8_t &a = bgra[static_cast<size_t>(y) * pitch + x * 4u + 3u];
			a = static_cast<uint8_t>(std::min(255u, (a * ref + at - 1u) / at));
		}
}

}
}
}
