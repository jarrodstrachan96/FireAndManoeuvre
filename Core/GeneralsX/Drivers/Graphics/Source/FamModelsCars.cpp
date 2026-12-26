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

// FILE: FamModelsCars.cpp //////////////////////////////////////////////////////////
// Fire & Manoeuvre: the cars, taxis and buses of the towns; see FamModel.h.
/////////////////////////////////////////////////////////////////////////////////

// GeneralsX @feature Jarrod Strachan 24/12/2026 New models: the cars, taxis and buses of the towns.
#include "FamModelKitTowns.h"
#include "FamModelKitVehicles.h"

#include <array>

namespace GeneralsX
{
namespace Graphics
{
namespace FamModel
{
namespace
{
// ---- What cars are made of ----

const Tint kTrim = { 0.075f, 0.075f, 0.08f, 0.6f }, kChrome = { 0.72f, 0.72f, 0.74f, 0.22f, 0.6f }, kAlloy = { 0.80f, 0.80f, 0.82f, 0.32f, 0.2f }, kHeadlamp = { 0.74f, 0.79f, 0.81f, 0.08f }, kTailRed = { 0.62f, 0.045f, 0.035f, 0.14f }, kAmber = { 0.92f, 0.47f, 0.05f, 0.2f },
	kNumberPlate = { 0.80f, 0.80f, 0.74f, 0.5f }, kHollow = { 0.014f, 0.014f, 0.017f, 0.8f }, kLowGlass = { 0.13f, 0.165f, 0.195f, 0.06f }, kHighGlass = { 0.30f, 0.35f, 0.385f, 0.06f }, kShard = { 0.44f, 0.50f, 0.53f, 0.12f }, kTyreBlack = { 0.10f, 0.10f, 0.105f, 0.85f };

// What a tank that rolled over it left whole.
enum Crush { Sound, NoseFlat, TailFlat, AllFlat };

using Rows = std::vector<Ring>;
using Curve = std::function<V3(float, float)>;

float along(const Line &l, float x)
{
	const float s = l.front().x < l.back().x ? 1.0f : -1.0f;
	if (x * s <= l.front().x * s)
		return l.front().y;
	for (size_t i = 0; i + 1u < l.size(); ++i)
		if (x * s <= l[i + 1u].x * s)
			return l[i].y + (l[i + 1u].y - l[i].y) * (x - l[i].x) / (l[i + 1u].x - l[i].x);
	return l.back().y;
}
Tint shaded(Tint t, float k)
{
	return { t.r * k, t.g * k, t.b * k, t.rough, t.metal, t.kind, t.r2 * k, t.g2 * k, t.b2 * k, t.blotch, t.rust };
}
// Scratched and black with soot.
Tint scorched(Tint t) { return { t.r * 0.85f, t.g * 0.85f, t.b * 0.85f, 0.5f, 0.0f, Marking, t.r * 0.45f, t.g * 0.45f, t.b * 0.46f }; }

// A curved surface through rows of as many points each, on the left; both: on the right too. Smooth, but for edges
// sharper than crease. code(row, column): which of the tints a field has; below 0: a hole. inside: a point behind it.
template <class F> void shell(Builder &b, Rows g, const std::vector<Tint> &tints, F code, V3 inside, float crease = 0.6f, bool both = true)
{
	const size_t m = g.size() - 1u, n = g[0].size() - 1u;
	const bool apart = both && b.fit; // what is dented is not the same on both sides
	for (int side = 0; side < (apart ? 2 : 1); ++side)
	{
		if (side)
		{
			for (Ring &r : g)
				for (V3 &p : r)
					p.y = -p.y;
			inside.y = -inside.y;
		}
		b.stamps = { { b.part } };
		if (both && !apart)
			b.stamps.push_back({ b.part, {}, true });
		++b.shape;
		Rows q = g;
		if (b.fit && !b.plain)
			for (Ring &r : q)
				for (V3 &p : r)
					p = b.fit(p);
		std::vector<V3> flat(m * n);
		float way = 0.0f;
		for (size_t r = 0; r < m; ++r)
			for (size_t i = 0; i < n; ++i)
			{
				flat[r * n + i] = cross(q[r + 1u][i + 1u] - q[r][i], q[r + 1u][i] - q[r][i + 1u]);
				way += dot(cross(g[r + 1u][i + 1u] - g[r][i], g[r + 1u][i] - g[r][i + 1u]), (g[r][i] + g[r + 1u][i + 1u]) * 0.5f - inside);
			}
		const bool turned = way < 0.0f;
		if (turned)
			for (V3 &f : flat)
				f = f * -1.0f;
		const float least = std::cos(crease);
		auto normal = [&](size_t r, size_t i, size_t row, size_t column) {
			const V3 own = unit(flat[r * n + i]);
			V3 sum = {};
			for (size_t y = row > 0u ? row - 1u : 0u; y <= row && y < m; ++y)
				for (size_t x = column > 0u ? column - 1u : 0u; x <= column && x < n; ++x)
				{
					const V3 f = flat[y * n + x];
					if (dot(f, f) > 1e-12f && dot(unit(f), own) >= least)
						sum = sum + f;
				}
			if (both && std::fabs(g[row][column].y) < 1e-3f)
				sum.y = 0.0f;
			return unit(dot(sum, sum) > 1e-12f ? sum : own);
		};
		auto length = [](V3 a) { return std::sqrt(dot(a, a)); };
		for (size_t r = 0; r < m; ++r)
			for (size_t from = 0; from < n;)
			{
				const int c = code(static_cast<int>(r), static_cast<int>(from));
				size_t to = from + 1u;
				while (to < n && code(static_cast<int>(r), static_cast<int>(to)) == c)
					++to;
				if (c >= 0)
				{
					std::vector<float> at = { 0.0f };
					float tall = 1e-3f;
					for (size_t i = from; i < to; ++i)
					{
						at.push_back(at.back() + std::max((length(g[r][i + 1u] - g[r][i]) + length(g[r + 1u][i + 1u] - g[r + 1u][i])) * 0.5f, 1e-3f));
						tall = std::max({ tall, length(g[r + 1u][i] - g[r][i]), length(g[r + 1u][i + 1u] - g[r][i + 1u]) });
					}
					b.tint = tints[static_cast<size_t>(c)];
					const int mine = b.chart++;
					for (size_t k = from; k < to; ++k)
					{
						const size_t i = turned ? from + to - 1u - k : k; // (along the skin from left to right)
						const size_t left = turned ? i + 1u : i, right = turned ? i : i + 1u;
						auto u = [&](size_t x) { return turned ? at.back() - at[x - from] : at[x - from]; };
						const std::vector<P2> on = { { u(left), 0.0f }, { u(right), 0.0f }, { u(right), tall }, { u(left), tall } };
						const std::vector<V3> round = { normal(r, i, r, left), normal(r, i, r, right), normal(r, i, r + 1u, right), normal(r, i, r + 1u, left) };
						const Builder::Band band = { mine, at.back(), tall, &on, true };
						b.face({ g[r][left], g[r][right], g[r + 1u][right], g[r + 1u][left] }, &round, &band);
					}
				}
				from = to;
			}
	}
	b.stamps = { { b.part } };
}

struct Post { float x, w, lean = 0.0f; }; // between two side windows; lean: how much further back its top is
enum Where { Nose, Tail, Flank, Top };
enum Rim { Spokes, Slots, Cap, Fan };

// A car: a hull drawn through sections from its tail to its nose with arches cut over the wheels, and a cabin on it.
struct Car
{
	const char *joint = "";
	float nose = 12.0f, tail = -12.0f, half = 5.0f, sill = 1.35f;
	float front = 7.5f, rear = -7.5f, wheel = 1.9f, tyre = 1.6f, arch = 1.18f; // arch: how much wider than the wheel
	Line top;                  // of the hull along the middle, from the nose to the tail
	float drop = 0.7f;         // how far its shoulders lie below that
	float noseBow = 1.5f, tailBow = 0.8f, noseIn = 0.10f, tailIn = 0.07f; // the ends, rounded and narrowed towards their corners
	Line brow, stern;          // how far the ends lie back at which height
	float lid = 0.78f;         // how much of the width the lids take
	float strip = 3.0f;        // a line along the flanks
	std::vector<float> doors;  // their seams
	float screen0 = 5.0f, screen1 = 2.0f, back1 = -5.0f, back0 = -8.0f; // the windscreen's foot and top, the rear window's top and foot
	float roof = 8.0f, crown = 0.25f, waist = 0.90f, above = 0.72f;     // how wide the cabin is below and above
	float last0 = -6.5f, last1 = -5.4f; // where the side windows end, below and above
	std::vector<Post> posts;
	Tint paint, lids, boot, roofing, doorPaint, line, low = kTrim, frame = kTrim;
	Rim rim = Spokes;
	Tint hub = kAlloy;
	bool seams = true;         // round the lids
	bool twoTone = false;      // another colour below the line on the flanks
	Tint lower;
	bool openNose = false, openTail = false; // the lids are gone
	float sheen = 1.0f;        // how much lighter the sky makes its shoulders and the middle of its roof
	Crush how = Sound;
	float press = 1.0f, sunk = 0.0f, spread = 0.42f, squeezed = 1.0f; // how much of that; how far it lies below its place; how much wider it got; how much shorter

	bool noseHit() const { return how == NoseFlat || how == AllFlat; }
	bool tailHit() const { return how == TailFlat || how == AllFlat; }
	void painted(Tint t) { paint = lids = boot = roofing = doorPaint = line = t; }
	float high(float x) const { return along(top, x); }
	float wide(float x) const
	{
		const float n = std::clamp((x - nose + 5.0f) / 5.0f, 0.0f, 1.0f), t = std::clamp((tail + 5.0f - x) / 5.0f, 0.0f, 1.0f);
		return half * (1.0f - noseIn * n * n - tailIn * t * t);
	}
	float under(float x) const
	{
		float z = sill + 0.35f * std::clamp((x - nose + 1.8f) / 1.8f, 0.0f, 1.0f) + 0.45f * std::clamp((tail + 2.6f - x) / 2.6f, 0.0f, 1.0f);
		const float r = wheel * arch;
		for (float at : { front, rear })
			if (std::fabs(x - at) < r)
				z = std::max(z, wheel + std::sqrt(r * r - (x - at) * (x - at)));
		return z;
	}
	V3 shaped(V3 p) const // sets the ends back
	{
		const float n = std::pow(std::clamp((p.x - nose + 3.6f) / 3.6f, 0.0f, 1.0f), 1.5f), t = std::pow(std::clamp((tail + 3.6f - p.x) / 3.6f, 0.0f, 1.0f), 1.5f), y = std::pow(std::min(std::fabs(p.y) / wide(p.x), 1.0f), 2.5f);
		p.x += t * (tailBow * y + along(stern, p.z)) - n * (noseBow * y + along(brow, p.z));
		return p;
	}
	static constexpr int kAcross = 13;
	Ring section(float x) const // from the middle of the top round to the underside, not yet set back
	{
		const float t = high(x), d = drop, l = under(x), w = wide(x);
		const P2 at[kAcross] = { { 0.0f, t }, { 0.45f, t - 0.08f * d }, { lid, t - 0.25f * d }, { lid + 0.025f, t - 0.28f * d }, { 0.92f, t - 0.5f * d }, { 0.975f, t - 0.8f * d }, { 0.995f, t - 1.3f * d }, { 1.0f, strip + 0.17f }, { 1.0f, strip - 0.17f }, { 0.995f, sill + 1.2f }, { 0.975f, sill + 0.45f }, { 0.95f, l }, { 0.6f, l } };
		Ring r;
		float z = 1e9f;
		for (int i = 0; i < kAcross; ++i)
		{
			z = std::max(std::min(at[i].y, z - 0.008f), l + 0.008f * static_cast<float>(std::max(11 - i, 0)));
			r.push_back({ x, at[i].x * w, z });
		}
		return r;
	}
	V3 on(Where at, float u, float v) const // Nose, Tail: y and z; Flank: x and z; Top: x and y
	{
		if (at == Nose || at == Tail)
			return shaped({ at == Nose ? nose : tail, u, v });
		const Ring s = section(u);
		V3 p = at == Flank ? V3{ u, s[11].y, v } : V3{ u, v, s[6].z };
		for (size_t i = at == Flank ? 4u : 0u; i < (at == Flank ? 11u : 6u); ++i)
		{
			if (at == Flank && v <= s[i].z && v >= s[i + 1u].z)
				p.y = s[i].y + (s[i + 1u].y - s[i].y) * (s[i].z - v) / std::max(s[i].z - s[i + 1u].z, 1e-4f);
			if (at == Top && std::fabs(v) >= s[i].y && std::fabs(v) <= s[i + 1u].y)
				p.z = s[i].z + (s[i + 1u].z - s[i].z) * (std::fabs(v) - s[i].y) / std::max(s[i + 1u].y - s[i].y, 1e-4f);
		}
		return shaped(p);
	}
	V3 core(V3 p) const { return { std::clamp(p.x, tail + 3.5f, nose - 3.5f), 0.0f, (sill + high(0.0f)) * 0.5f }; }
	V3 out(Where at, float u, float v) const
	{
		const float e = 0.05f;
		const V3 p = on(at, u, v), n = unit(cross(on(at, u + e, v) - on(at, u - e, v), on(at, u, v + e) - on(at, u, v - e)));
		return dot(n, p - core(p)) < 0.0f ? n * -1.0f : n;
	}
	V3 lifted(Where at, float u, float v, float by) const { return on(at, u, v) + out(at, u, v) * by; }
	V3 bent(V3 p) const // as the tank left it
	{
		const float span = nose - tail;
		float k = 0.0f;
		if (how == NoseFlat)
			k = 0.55f * std::clamp((p.x - (tail + span * 0.26f)) / (span * 0.72f), 0.0f, 1.0f);
		if (how == TailFlat)
			k = 0.55f * std::clamp(((nose - span * 0.32f) - p.x) / (span * 0.66f), 0.0f, 1.0f);
		if (how == AllFlat)
			k = press * (0.47f + 0.05f * std::sin(p.x * 0.6f));
		const float up = std::clamp((p.z - sill) / 3.5f, 0.0f, 1.0f);
		return { p.x * squeezed + k * 0.6f * std::sin(p.y * 0.7f + p.z), p.y * (1.0f + spread * k) + k * 0.35f * std::sin(p.x * 1.1f + p.z * 1.7f) * up, p.z * (1.0f - k) - sunk + k * up * (0.55f * std::sin(p.x * 2.1f + 0.8f * std::sin(p.y * 1.3f)) + 0.3f * std::sin(p.x * 0.9f - p.y * 1.4f)) };
	}
};

// Something lying on the hull between four corners, standing out by depth: rounded with it, on both sides.
void pad(Builder &b, const Car &c, Where at, const std::array<P2, 4> &p, Tint t, float depth = 0.1f, int nu = 1, int nv = 1, float base = 0.0f)
{
	Rows g;
	for (int j = -1; j <= nv + 1; ++j)
	{
		Ring r;
		for (int i = -1; i <= nu + 1; ++i)
		{
			const float s = std::clamp(static_cast<float>(i) / static_cast<float>(nu), 0.0f, 1.0f), q = std::clamp(static_cast<float>(j) / static_cast<float>(nv), 0.0f, 1.0f);
			auto mix = [&](float P2::*m) { return (p[0].*m * (1.0f - s) + p[1].*m * s) * (1.0f - q) + (p[3].*m * (1.0f - s) + p[2].*m * s) * q; };
			const bool rim = i < 0 || j < 0 || i > nu || j > nv;
			r.push_back(c.lifted(at, mix(&P2::x), mix(&P2::y), rim ? base - 0.04f : base + depth));
		}
		g.push_back(r);
	}
	const P2 m = { (p[0].x + p[2].x) * 0.5f, (p[0].y + p[2].y) * 0.5f };
	auto field = [&](int j, int i) { return (i == 0 || i == nu + 1) && (j == 0 || j == nv + 1) ? -1 : 0; };
	shell(b, g, { t }, field, c.lifted(at, m.x, m.y, -3.0f));
}
std::array<P2, 4> area(float u0, float u1, float v0, float v1) { return { { { u0, v0 }, { u1, v0 }, { u1, v1 }, { u0, v1 } } }; }
void pad(Builder &b, const Car &c, Where at, float u0, float u1, float v0, float v1, Tint t, float depth = 0.1f, int nu = 1, int nv = 1, float base = 0.0f) { pad(b, c, at, area(u0, u1, v0, v1), t, depth, nu, nv, base); }
// It shines after dark, if it is not smashed.
void beams(Builder &b, const Car &c, Where at, float u0, float u1, float v0, float v1, V3 color, float depth)
{
	shining(b, color, [&] { pad(b, c, at, u0, u1, v0, v1, b.tint, depth); });
}
const V3 kBeam = { 1.0f, 0.95f, 0.78f }, kRear = { 0.85f, 0.08f, 0.04f };
void headlamp(Builder &b, const Car &c, float y0, float y1, float z0, float z1, float depth = 0.1f)
{
	pad(b, c, Nose, y0, y1, z0, z1, c.noseHit() ? kHollow : kHeadlamp, depth, 2);
	if (!c.noseHit())
		beams(b, c, Nose, y0 + 0.06f, y1 - 0.06f, z0 + 0.06f, z1 - 0.06f, kBeam, depth + 0.03f);
}
void taillamp(Builder &b, const Car &c, float y0, float y1, float z0, float z1, float depth = 0.1f)
{
	pad(b, c, Tail, y0, y1, z0, z1, c.tailHit() ? shaded(kTailRed, 0.35f) : kTailRed, depth, 2);
	if (!c.tailHit())
		beams(b, c, Tail, y0 + 0.06f, y1 - 0.06f, z0 + 0.06f, z1 - 0.06f, kRear, depth + 0.03f);
}
// A round lamp in a ring.
void roundLamp(Builder &b, const Car &c, Where at, float u, float v, float r, Tint ring, Tint glass, float depth = 0.16f, bool shines = true)
{
	const V3 p = c.on(at, u, v), n = at == Nose ? kFore : kAft;
	b.use(ring, true);
	b.turned(p - n * 0.4f, p + n * depth, { { 0.0f, r * 1.22f }, { 1.0f, r * 1.16f }, { 1.0f, r * 0.94f }, { 0.9f, r * 0.9f } }, 10, false);
	b.use(glass, true);
	b.turned(p, p + n * (depth + 0.06f), { { 0.5f, r * 0.96f }, { 0.85f, r * 0.75f }, { 1.0f, 0.0f } }, 10, false);
	if (shines && !(at == Nose ? c.noseHit() : c.tailHit()))
		shining(b, at == Nose ? kBeam : kRear, [&] { b.turned(p, p + n * (depth + 0.1f), { { 0.5f, r * 0.9f }, { 0.85f, r * 0.7f }, { 1.0f, 0.0f } }, 8, false); });
}
// A plate with its number, in signs of nobody's.
void numberPlate(Builder &b, const Car &c, Where at, float z, float w = 2.3f, float h = 0.56f, float base = 0.0f, const char *text = "FHZTC", Tint field = kNumberPlate)
{
	const V3 right = at == Nose ? kOnFront : kOnBack, p = c.lifted(at, 0.0f, z, base + 0.02f), out = c.out(at, 0.0f, z), up = unit(cross(out, right));
	b.use(field);
	b.plaque(p, right, up, w, h, 0.08f);
	b.tint = kTrim;
	writing(b, p + out * 0.08f, right, up, w * 0.94f, h * 0.9f, text);
}
// A bumper round an end: its height, how far it stands out, how far it reaches along the flanks; the tints of its lower part, of its face, of its top.
void bumper(Builder &b, const Car &c, Where end, float z0, float z1, float out, float reach, Tint low, Tint face, Tint high)
{
	const float s = end == Nose ? -1.0f : 1.0f, x = end == Nose ? c.nose : c.tail, w = c.wide(x);
	const P2 shape[6] = { { z0, 0.0f }, { z0 + 0.06f, out * 0.75f }, { z0 + (z1 - z0) * 0.38f, out }, { z0 + (z1 - z0) * 0.72f, out }, { z1 - 0.06f, out * 0.7f }, { z1, -0.02f } };
	Rows g;
	for (const P2 &p : shape)
	{
		Ring r;
		for (float y : { 0.0f, 0.3f, 0.6f, 0.82f, 0.95f })
			r.push_back(c.lifted(end, y * w, p.x, p.y));
		for (float k : { 0.35f, 0.7f, 1.0f, 1.03f })
			r.push_back(c.lifted(Flank, x + s * (0.4f + (reach - 0.4f) * k), p.x, k > 1.0f ? -0.05f : p.y));
		for (V3 &q : r)
			q.z = p.x;
		g.push_back(r);
	}
	shell(b, g, { low, face, high }, [](int r, int) { return r < 1 ? 0 : r < 3 ? 1 : 2; }, { x + s * 5.0f, 0.0f, (z0 + z1) * 0.5f }, 0.5f);
}
// Folds along the edge of a wheel's arch.
void archLips(Builder &b, const Car &c, Tint t, float wide = 0.26f, float depth = 0.12f)
{
	for (float at : { c.front, c.rear })
	{
		Rows g;
		const float r = c.wheel * c.arch;
		const P2 rim[4] = { { r - 0.03f, -0.3f }, { r - 0.02f, depth }, { r + wide, depth * 0.8f }, { r + wide + 0.05f, -0.05f } };
		for (const P2 &p : rim)
		{
			Ring line;
			for (int i = 0; i <= 8; ++i)
			{
				const float a = (6.0f + 21.0f * static_cast<float>(i)) * 0.0174533f, x = at + p.x * std::cos(a), z = c.wheel + p.x * std::sin(a), x1 = at + (r + 0.12f) * std::cos(a), z1 = c.wheel + (r + 0.12f) * std::sin(a);
				line.push_back({ x, c.on(Flank, x1, z1).y + p.y, z });
			}
			g.push_back(line);
		}
		shell(b, g, { t }, [](int, int) { return 0; }, { at, 0.0f, c.wheel + r }, 0.6f);
	}
}

void wheel(Builder &b, V3 m, float r, float width, Rim rim, Tint hub)
{
	const V3 a = m - kLeft * (width * 0.5f), o = m + kLeft * (width * 0.5f);
	b.tint = kTyreBlack;
	b.turned(a, o, { { 0.0f, r * 0.93f }, { 0.08f, r }, { 0.90f, r }, { 1.0f, r * 0.92f }, { 1.02f, r * 0.72f } }, 14, false);
	b.tint = hub;
	b.turned(a, o, { { 1.02f, r * 0.72f }, { 1.05f, r * 0.68f }, { 0.80f, r * 0.60f } }, 14, false);
	if (rim == Cap || rim == Slots)
	{
		b.tint = rim == Cap ? hub : shaded(hub, 0.7f);
		b.turned(a, o, { { 0.84f, r * 0.60f }, { 0.96f, r * 0.42f }, { 0.94f, r * 0.30f }, { 1.05f, r * 0.24f }, { 1.08f, 0.0f } }, 14, false);
		if (rim == Slots)
		{
			b.tint = kHollow;
			for (int i = 0; i < 8; ++i)
			{
				const float q = 0.785398f * static_cast<float>(i);
				const V3 way = { std::cos(q), 0.0f, std::sin(q) };
				b.plaque(m + way * (r * 0.50f) + kLeft * (width * 0.44f), cross(way, kLeft) * -1.0f, way, r * 0.17f, r * 0.12f, width * 0.02f);
			}
		}
		return;
	}
	b.tint = kHollow;
	b.turned(a, o, { { 0.80f, r * 0.61f }, { 0.80f, 0.0f } }, 12, false);
	b.tint = hub;
	const int n = rim == Fan ? 8 : 5;
	const float w = rim == Fan ? 0.075f : 0.17f;
	for (int i = 0; i < n; ++i)
	{
		const float q = 6.2831853f * static_cast<float>(i) / static_cast<float>(n) + 0.3f;
		const V3 way = { std::cos(q), 0.0f, std::sin(q) };
		b.plaque(m + kLeft * (width * 0.40f), cross(way, kLeft) * -1.0f, way, { { -w * r * 1.2f, r * 0.12f }, { w * r * 1.2f, r * 0.12f }, { w * r * 0.8f, r * 0.64f }, { -w * r * 0.8f, r * 0.64f } }, width * 0.10f);
	}
	b.turned(a, o, { { 0.88f, r * 0.20f }, { 0.98f, r * 0.17f }, { 1.02f, 0.0f } }, 8, false);
}
// All four of them, on joints of their own (front left, front right, rear left, rear right) or on the body. Where it was run over they lie askew.
void wheels(Builder &b, const Car &c, const char *const *joints = nullptr)
{
	const float y = c.half - c.tyre * 0.5f - 0.02f;
	const std::function<V3(V3)> was = b.fit;
	const int body = b.part;
	std::vector<Stamp> upright, flat;
	for (int i = 0; i < 4; ++i)
	{
		static const char *const names[4] = { "WHEEL1", "WHEEL2", "WHEEL3", "WHEEL4" };
		if (joints)
			b.on(names[i], joints[i]);
		const bool hit = i < 2 ? c.noseHit() : c.tailHit();
		const float out = hit ? c.half - 0.9f + c.spread * 3.0f : y;
		(hit ? flat : upright).push_back({ b.part, { (i < 2 ? c.front : c.rear) * c.squeezed, (i & 1) ? -out : out, c.wheel }, (i & 1) != 0 });
	}
	b.fit = nullptr;
	if (!upright.empty())
	{
		b.stamps = upright;
		wheel(b, {}, c.wheel, c.tyre, c.rim, c.hub);
	}
	if (!flat.empty())
	{
		const float r = c.wheel;
		b.fit = [r](V3 p) { return V3{ p.x, p.y, std::max(p.z * 0.66f - r * 0.04f, 0.0f) }; };
		b.aim({}, 0.0f, 0.0f, 46.0f);
		b.stamps = flat;
		wheel(b, {}, c.wheel, c.tyre, c.rim, c.hub);
		b.level();
	}
	b.fit = was;
	b.part = body;
	b.use(b.tint);
}

// What still sticks in the frame of a broken window: a field between four corners, seen from outside.
void shards(Builder &b, V3 p0, V3 p1, V3 p2, V3 p3)
{
	const V3 at[4] = { p0, p1, p2, p3 }, m = (p0 + p1 + p2 + p3) * 0.25f, out = unit(cross(p2 - p0, p3 - p1)) * 0.03f;
	b.tint = kShard;
	++b.shape;
	for (int e = 0; e < 4; ++e)
		for (int i = 0; i < 3; ++i)
		{
			const V3 a = at[e], c = at[(e + 1) % 4];
			const float k = 0.333f * static_cast<float>(i) + 0.03f * static_cast<float>((e * 3 + i) % 4), deep = 0.14f + 0.12f * static_cast<float>((e * 5 + i * 3 + b.shape) % 4);
			const V3 p = mix3(a, c, k), q = mix3(a, c, std::min(k + 0.27f, 1.0f));
			b.face({ p + out, q + out, mix3(mix3(p, q, 0.4f), m, deep) + out });
		}
}

void cabin(Builder &b, const Car &c)
{
	enum { Paint, Black, LowGlass, HighGlass, Roof, Gone, Pale, Palest };
	struct Column { float k, x0, x1; int next; };
	const float bow = 0.8f, bowBack = 0.5f, s0 = c.screen0, s1 = c.screen1, r0 = c.back0, r1 = c.back1;
	const int glass = LowGlass;
	std::vector<Column> col = { { 0.0f, s0, s1, glass }, { 0.45f, s0 - bow * 0.2f, s1 - bow * 0.2f, glass }, { 0.82f, s0 - bow * 0.67f, s1 - bow * 0.67f, Black }, { 0.86f, s0 - bow * 0.75f, s1 - bow * 0.75f, Paint }, { 0.965f, s0 - bow - 0.3f, s1 - bow - 0.25f, Paint }, { 1.0f, s0 - bow - 1.0f, s1 - bow - 0.75f, Black }, { 1.0f, s0 - bow - 1.2f, s1 - bow - 0.9f, glass } };
	for (const Post &p : c.posts)
	{
		col.push_back({ 1.0f, p.x + p.w * 0.5f, p.x + p.w * 0.5f - p.lean, p.w < 0.55f ? static_cast<int>(Black) : static_cast<int>(Paint) });
		col.push_back({ 1.0f, p.x - p.w * 0.5f, p.x - p.w * 0.5f - p.lean, glass });
	}
	const float last0 = std::max(c.last0, r0 + bowBack + 0.55f), last1 = std::max(c.last1, r1 + bowBack + 0.55f);
	col.push_back({ 1.0f, last0 + 0.16f, last1 + 0.16f, Black });
	col.push_back({ 1.0f, last0, last1, Paint });
	for (const Column &q : { Column{ 0.965f, r0 + bowBack + 0.35f, r1 + bowBack + 0.35f, Paint }, Column{ 0.86f, r0 + bowBack * 0.75f, r1 + bowBack * 0.75f, Black }, Column{ 0.82f, r0 + bowBack * 0.67f, r1 + bowBack * 0.67f, glass }, Column{ 0.45f, r0 + bowBack * 0.2f, r1 + bowBack * 0.2f, glass }, Column{ 0.0f, r0, r1, Paint } })
		col.push_back(q);
	const float w0 = c.half * c.waist, w1 = c.half * c.above, up[7] = { 0.0f, 0.07f, 0.12f, 0.50f, 0.86f, 0.91f, 1.0f }, middle = (s1 + r1) * 0.5f, reach = (s1 - r1) * 0.5f;
	Rows g(10u);
	for (const Column &q : col)
	{
		const float y = std::min(q.k * w0, c.wide(q.x0) * 0.97f), z0 = c.on(Top, q.x0, y).z - 0.12f, z1 = c.roof - 0.24f;
		for (size_t j = 0; j < 7u; ++j)
		{
			const float t = up[j], belly = q.k > 0.95f ? 0.13f * std::sin(3.1416f * t) : 0.0f;
			g[j].push_back({ q.x0 + (q.x1 - q.x0) * t + (q.k < 0.95f ? 0.10f * std::sin(3.1416f * t) * (q.x1 > middle ? 1.0f : -1.0f) : 0.0f), y + (q.k * w1 - y) * t + belly, z0 + (z1 - z0) * t });
		}
		const struct { float in, y, z; } over[3] = { { 0.30f, 0.93f, c.roof - 0.06f }, { 1.0f, 0.55f, c.roof + c.crown * 0.75f }, { 1.3f, 0.0f, c.roof + c.crown } };
		for (size_t j = 0; j < 3u; ++j)
			g[7u + j].push_back({ middle + (q.x1 - middle) * (1.0f - over[j].in / reach), q.k * w1 * over[j].y, over[j].z });
	}
	const float pillar = c.posts.empty() ? middle : c.posts.front().x;
	auto broken = [&](int i) { const float x = (col[static_cast<size_t>(i)].x0 + col[static_cast<size_t>(i) + 1u].x0) * 0.5f; return x > pillar ? c.noseHit() : c.tailHit(); };
	auto code = [&](int j, int i) -> int {
		const int kind = col[static_cast<size_t>(i)].next;
		if (j == 0)
			return Paint;
		if (j >= 5)
			return j == 7 ? static_cast<int>(Pale) : j == 8 ? static_cast<int>(Palest) : static_cast<int>(Roof);
		if (kind != glass)
			return kind;
		return j == 1 || j == 4 ? static_cast<int>(Black) : broken(i) ? static_cast<int>(Gone) : j == 2 ? static_cast<int>(LowGlass) : static_cast<int>(HighGlass);
	};
	const float gloss = c.roofing.r > 0.4f ? 1.0f : c.sheen;
	shell(b, g, { c.paint, c.frame, kLowGlass, kHighGlass, c.roofing, kHollow, shaded(c.roofing, (1.0f + gloss) * 0.5f), shaded(c.roofing, gloss) }, code, { middle, 0.0f, c.high(0.0f) }, 0.95f);
	if (c.how != Sound)
		for (size_t i = 0; i + 1u < col.size(); ++i)
			if (col[i].next == glass && broken(static_cast<int>(i)))
			{
				b.use(kShard, true);
				shards(b, g[2][i], g[2][i + 1u], g[4][i + 1u], g[4][i]);
			}
}

void hull(Builder &b, const Car &c)
{
	enum { Paint, Lid, Seam, Stripe, Door, Low, Boot, Lower, Sheen };
	const float r = c.wheel * c.arch;
	std::vector<float> all = { c.nose, c.nose - 0.3f, c.nose - 0.8f, c.nose - 1.5f, c.nose - 2.5f, c.nose - 3.6f, c.tail, c.tail + 0.3f, c.tail + 0.8f, c.tail + 1.6f, c.tail + 2.6f };
	for (float at : { c.front, c.rear })
		for (float k : { 0.0f, 0.34f, 0.64f, 0.87f })
			for (float s : { -1.0f, 1.0f })
				all.push_back(at + s * r * k);
	for (float at : { c.front, c.rear })
		for (float s : { -1.0f, 1.0f })
			all.insert(all.end(), { at + s * (r + 0.01f), at + s * (r - 0.025f) });
	for (P2 p : c.top)
		all.push_back(p.x);
	for (float x : c.doors)
		all.insert(all.end(), { x - 0.07f, x + 0.07f });
	std::sort(all.begin(), all.end());
	std::vector<float> xs;
	for (float x : all)
	{
		if (x < c.tail - 0.001f || x > c.nose + 0.001f || (!xs.empty() && x - xs.back() < 0.02f))
			continue;
		if (!xs.empty() && x - xs.back() > 2.2f)
			xs.push_back((x + xs.back()) * 0.5f);
		xs.push_back(x);
	}
	Rows g(Car::kAcross); // from below upwards
	for (float x : xs)
	{
		const Ring s = c.section(x);
		for (size_t i = 0; i < s.size(); ++i)
			g[s.size() - 1u - i].push_back(c.shaped(s[i]));
	}
	auto code = [&](int row, int column) -> int {
		const int i = Car::kAcross - 2 - row;
		const float x = (xs[static_cast<size_t>(column)] + xs[static_cast<size_t>(column) + 1u]) * 0.5f;
		if (i < 3 && x > c.back0 + 1.6f && x < c.screen0 - 2.0f)
			return -1;
		if (i < 3 && ((c.openNose && x > c.screen0 && x < c.nose - 1.4f) || (c.openTail && x < c.back0 && x > c.tail + 1.2f)))
			return -1;
		const int lid = x > c.screen0 - 2.0f ? static_cast<int>(Lid) : static_cast<int>(Boot);
		if (i < 2)
			return lid;
		if (i == 2)
			return c.seams && x > c.tail + 0.4f && x < c.nose - 0.5f ? static_cast<int>(Seam) : lid;
		if (i >= 4 && i <= 9)
			for (float d : c.doors)
				if (std::fabs(x - d) < 0.07f)
					return Seam;
		if (i == 7)
			return Stripe;
		if (i == 4 && c.sheen > 1.0f)
			return Sheen;
		if (i >= 10)
			return Low;
		if (c.twoTone && i > 7)
			return Lower;
		return !c.doors.empty() && x > c.doors.back() && x < c.doors.front() ? static_cast<int>(Door) : static_cast<int>(Paint);
	};
	const std::vector<Tint> tints = { c.paint, c.lids, shaded(c.paint, 0.16f), c.line, c.doorPaint, c.low, c.boot, c.lower, shaded(c.paint, c.sheen) };
	const V3 inside = { (c.nose + c.tail) * 0.5f, 0.0f, 3.0f };
	shell(b, g, tints, code, inside, 0.75f);
	for (Where end : { Nose, Tail })
	{
		const Ring s = c.section(end == Nose ? c.nose : c.tail);
		Rows f;
		for (size_t i = 12u; i-- > 0u;)
		{
			Ring line;
			for (int k = 0; k <= 5; ++k)
				line.push_back(c.on(end, s[i].y * static_cast<float>(k) * 0.2f, s[i].z));
			f.push_back(line);
		}
		shell(b, f, tints, [&](int j, int) { return j < 4 && c.twoTone ? static_cast<int>(Lower) : j < 9 ? static_cast<int>(Paint) : end == Nose ? static_cast<int>(Lid) : static_cast<int>(Boot); }, inside, 0.7f);
	}
	b.use(kHollow); // the floor, and the wells behind the wheels
	const float wells = c.wheel + r + 0.2f, low = c.sill - 0.08f, x0 = c.tail + 2.0f, x1 = c.nose - 2.4f;
	auto lid = [&](float x) { return std::min(wells, c.high(x) - c.drop - 0.25f); };
	b.slab({ { x0, low }, { x1, low }, { x1, lid(x1) }, { c.front + r * 0.6f, lid(c.front + r * 0.6f) }, { c.rear - r * 0.6f, lid(c.rear - r * 0.6f) }, { x0, lid(x0) } }, -c.half * 0.62f, c.half * 0.62f);
}

// A car's body with what all have: handles, mirrors, wipers, an exhaust.
void body(Builder &b, Car &c, Crush how, float mirror = 1.0f)
{
	b.metre = 0.32f;
	c.how = how;
	if (how != Sound)
	{
		const Car copy = c;
		b.fit = [copy](V3 p) { return copy.bent(p); };
	}
	b.on("BODY", how == Sound || how == AllFlat ? c.joint : "");
	hull(b, c);
	cabin(b, c);
	const float belt = c.on(Flank, c.screen0 - 1.8f, c.high(c.screen0) - c.drop).z, waist = c.half * c.waist;
	for (size_t i = 0; i + 1u < c.doors.size(); ++i)
		pad(b, c, Flank, c.doors[i + 1u] + 0.45f, c.doors[i + 1u] + 1.35f, belt - 0.42f, belt - 0.2f, shaded(c.doorPaint, 0.35f), 0.12f);
	if (mirror > 0.0f)
	{
		const float x = c.screen0 - 1.9f, z = c.on(Top, x, waist).z;
		b.use(c.paint, true);
		b.block({ { { x + 0.5f * mirror, waist - 0.3f, z }, { x, waist - 0.3f, z }, { x, waist - 0.3f, z + 0.5f }, { x + 0.35f, waist - 0.3f, z + 0.5f } }, { { x + 0.55f, waist + 0.5f, z + 0.12f }, { x, waist + 0.5f, z + 0.12f }, { x, waist + 0.5f, z + 0.12f + 0.68f * mirror }, { x + 0.35f, waist + 0.5f, z + 0.12f + 0.68f * mirror } }, { { x + 0.35f, waist + 1.0f, z + 0.22f }, { x, waist + 1.05f, z + 0.2f }, { x, waist + 1.05f, z + 0.06f + 0.64f * mirror }, { x + 0.25f, waist + 1.0f, z + 0.6f * mirror } } });
	}
	for (int end = 0; end < 2; ++end) // soot
		if (end ? c.tailHit() : c.noseHit())
		{
			b.smokes({ end ? c.back0 : c.screen0 + 1.5f, 1.6f, c.high(0.0f) }, 5.5f);
			b.smokes({ end ? c.tail + 1.0f : c.nose - 1.5f, -c.half, 3.5f }, 4.5f);
			b.smokes({ (end ? c.back1 : c.screen1) * 0.6f, -2.0f, c.roof }, 4.0f);
		}
	b.use(kTrim); // wipers
	const V3 slope = { c.screen1 - c.screen0, 0.0f, c.roof - c.high(c.screen0) };
	const V3 foot = { c.screen0 + 0.12f, 0.0f, c.high(c.screen0) + 0.12f };
	for (float y : { 0.25f, -0.42f })
		b.rod(foot + kLeft * (y * c.half), foot + kLeft * ((y + 0.42f) * c.half) + slope * 0.2f + V3{ 0.02f, 0.0f, 0.04f }, 0.07f, 4);
	b.use(kGunmetal);
	b.turned({ c.tail + 2.2f, -c.half * 0.52f, c.sill + 0.1f }, { c.tail + 0.35f, -c.half * 0.52f, c.sill + 0.1f }, { { 0.0f, 0.2f }, { 1.0f, 0.22f }, { 1.0f, 0.15f }, { 0.8f, 0.0f } }, 8, false);
}

// ---- The cars ----

const Tint kSignal = { 0.60f, 0.125f, 0.115f, 0.26f }, kWine = { 0.44f, 0.065f, 0.13f, 0.26f }, kLake = { 0.24f, 0.25f, 0.56f, 0.26f, 0.1f }, kSnow = { 0.66f, 0.68f, 0.70f, 0.26f, 0.1f }, kSlate = { 0.17f, 0.175f, 0.19f, 0.28f, 0.1f }, kMoss = { 0.27f, 0.32f, 0.285f, 0.4f };

// A saloon of the better sort: a pair of round lamps on either side of a wide grille.
void luxury(Builder &b, Crush how, Tint paint, Tint boot, bool burnt = false, float ahead = 0.0f)
{
	Car c;
	c.joint = "BOX01";
	c.nose = 12.1f; c.tail = -12.2f; c.half = 5.2f; c.sill = 1.4f;
	c.front = 7.9f; c.rear = -7.1f; c.wheel = 1.95f;
	c.top = { { 12.1f, 4.65f }, { 11.4f, 4.95f }, { 9.0f, 5.55f }, { 4.8f, 6.15f }, { -8.3f, 6.5f }, { -11.0f, 6.25f }, { -12.2f, 5.75f } };
	c.drop = 1.05f;
	c.brow = { { 1.7f, 0.55f }, { 2.2f, 0.05f }, { 3.1f, 0.0f }, { 3.4f, 0.4f }, { 4.4f, 0.75f }, { 4.8f, 1.2f } };
	c.stern = { { 1.8f, 0.6f }, { 2.4f, 0.05f }, { 3.4f, 0.0f }, { 3.7f, 0.3f }, { 5.4f, 0.45f }, { 5.8f, 0.8f } };
	c.strip = 3.15f;
	c.doors = { 4.6f, -1.0f, -5.3f };
	c.screen0 = 5.0f; c.screen1 = 1.9f; c.back1 = -5.1f; c.back0 = -8.6f;
	c.roof = 8.3f;
	c.last0 = -6.6f; c.last1 = -4.3f;
	c.posts = { { -1.0f, 0.36f } };
	c.sheen = 1.3f;
	if (ahead != 0.0f) // one of them stands a little further back on its joint
	{
		for (P2 &p : c.top)
			p.x += ahead;
		for (float *x : { &c.nose, &c.tail, &c.front, &c.rear, &c.screen0, &c.screen1, &c.back0, &c.back1, &c.last0, &c.last1, &c.posts[0].x, &c.doors[0], &c.doors[1], &c.doors[2] })
			*x += ahead;
	}
	c.painted(burnt ? scorched(paint) : paint);
	c.boot = burnt ? scorched(boot) : boot;
	c.line = shaded(c.paint, 0.35f);
	c.hub = { 0.86f, 0.82f, 0.66f, 0.32f, 0.2f };
	if (how != Sound && !burnt)
		(how == TailFlat ? c.boot : c.lids) = scorched(paint);
	body(b, c, how);
	archLips(b, c, c.paint);
	bumper(b, c, Nose, 1.75f, 3.3f, 0.16f, 1.6f, shaded(c.paint, 0.5f), c.paint, shaded(c.paint, 0.4f));
	bumper(b, c, Tail, 1.9f, 3.55f, 0.16f, 1.9f, shaded(c.paint, 0.5f), c.boot, shaded(c.paint, 0.4f));
	pad(b, c, Nose, 0.0f, 3.2f, 1.85f, 2.2f, kHollow, 0.19f, 3);
	pad(b, c, Nose, 0.0f, 4.35f, 3.5f, 4.5f, kTrim, 0.05f, 5);
	pad(b, c, Nose, 0.12f, 1.75f, 3.52f, 4.5f, kChrome, 0.16f, 2);
	for (int i = 0; i < 4; ++i)
		pad(b, c, Nose, 0.24f + 0.36f * static_cast<float>(i), 0.48f + 0.36f * static_cast<float>(i), 3.62f, 4.4f, kHollow, 0.20f);
	for (float y : { 2.55f, 3.65f })
		roundLamp(b, c, Nose, y, 4.0f, 0.40f, kGunmetal, c.noseHit() ? kHollow : kHeadlamp, 0.2f);
	pad(b, c, Flank, 10.4f + ahead, 11.1f + ahead, 3.55f, 4.1f, kAmber, 0.07f, 2);
	pad(b, c, Tail, 0.0f, 4.7f, 4.05f, 5.25f, shaded(c.boot, 0.75f), 0.03f, 4);
	taillamp(b, c, 2.7f, 4.6f, 4.15f, 5.1f, 0.12f);
	pad(b, c, Tail, 3.1f, 4.1f, 4.5f, 4.75f, kNumberPlate, 0.16f);
	pad(b, c, Tail, 0.0f, 2.3f, 5.15f, 5.3f, kChrome, 0.1f, 2);
	numberPlate(b, c, Nose, 2.62f, 2.5f, 0.6f, 0.17f, "HFZCT");
	numberPlate(b, c, Tail, 4.55f, 2.5f, 0.6f, 0.04f, "HFZCT");
	pad(b, c, Top, 5.7f + ahead, 10.2f + ahead, 1.0f, 1.25f, shaded(c.lids, 0.72f), 0.05f, 4); // creases of the bonnet
	wheels(b, c);
}

// A round little car of long ago: wings of their own over the wheels, a bonnet like a snout, its engine behind.
void beetle(Builder &b, Tint paint, bool patched = false)
{
	Car c;
	c.joint = "BUG";
	c.nose = 9.4f; c.tail = -10.4f; c.half = 3.75f; c.sill = 1.5f;
	c.front = 5.15f; c.rear = -6.7f; c.wheel = 1.75f; c.tyre = 1.35f;
	c.top = { { 9.4f, 3.5f }, { 9.0f, 4.5f }, { 8.2f, 5.35f }, { 6.4f, 6.1f }, { 4.0f, 6.55f }, { -8.2f, 6.75f }, { -9.2f, 5.9f }, { -9.9f, 4.9f }, { -10.4f, 3.7f } };
	c.drop = 1.9f;
	c.noseBow = 1.3f; c.noseIn = 0.42f; c.tailBow = 1.7f; c.tailIn = 0.30f;
	c.brow = { { 1.8f, 0.8f }, { 3.0f, 0.0f } };
	c.stern = { { 1.8f, 0.7f }, { 3.0f, 0.0f } };
	c.lid = 0.70f;
	c.strip = 5.0f;
	c.doors = { 3.3f, -2.0f };
	c.screen0 = 4.2f; c.screen1 = 2.3f; c.back1 = -5.6f; c.back0 = -8.7f;
	c.roof = 9.0f; c.crown = 0.55f; c.waist = 0.93f; c.above = 0.70f;
	c.last0 = -6.6f; c.last1 = -4.6f;
	c.posts = { { -1.9f, 0.6f } };
	c.painted(paint);
	c.line = shaded(paint, 0.8f);
	c.frame = shaded(paint, 0.45f);
	c.rim = Cap;
	c.hub = kChrome;
	if (patched)
		c.lids = c.doorPaint = { 0.36f, 0.37f, 0.39f, 0.6f, 0.0f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.35f };
	body(b, c, Sound, 0.8f);
	b.on("BODY", c.joint);
	const float r = c.wheel * 1.12f;
	for (int end = 0; end < 2; ++end) // the wings
	{
		Rows g;
		const float x = end ? c.rear : c.front;
		const P2 rib[6] = { { 2.6f, 1.55f }, { 3.4f, 1.5f }, { 4.1f, 1.15f }, { 4.55f, 0.6f }, { 4.68f, 0.1f }, { 4.6f, -0.05f } };
		for (int i = 0; i <= 10; ++i)
		{
			const float a = (-4.0f + 19.4f * static_cast<float>(i)) * 0.0174533f;
			Ring line;
			for (const P2 &p : rib) // drawn out towards the end of the car
				line.push_back({ x + (end ? -1.0f : 1.0f) * std::cos(a) * (r + p.y * (1.0f + 0.35f * std::max(std::cos(a), 0.0f))), p.x - 0.25f * std::max(std::cos(a), 0.0f), c.wheel + std::sin(a) * (r + p.y * 0.92f) });
			g.push_back(line);
		}
		shell(b, g, { patched && end == 0 ? c.lids : c.paint }, [](int, int) { return 0; }, { x, 2.0f, c.wheel + 1.0f }, 0.8f);
	}
	b.use(kTrim, true); // running boards
	b.box(c.rear + 2.6f, c.front - 2.7f, 3.5f, 4.55f, 1.35f, 1.6f, 0.06f);
	// Lamps standing in the wings, turn lights on top.
	b.use(kChrome, true);
	b.turned({ 7.3f, 3.75f, 3.35f }, { 8.35f, 3.75f, 3.35f }, { { 0.0f, 0.62f }, { 0.9f, 0.68f }, { 1.0f, 0.55f } }, 14, false);
	b.use(kHeadlamp, true);
	b.turned({ 8.2f, 3.75f, 3.35f }, { 8.55f, 3.75f, 3.35f }, { { 0.0f, 0.56f }, { 0.7f, 0.42f }, { 1.0f, 0.0f } }, 14, false);
	shining(b, kBeam, [&] { b.turned({ 8.25f, 3.75f, 3.35f }, { 8.6f, 3.75f, 3.35f }, { { 0.0f, 0.54f }, { 0.7f, 0.40f }, { 1.0f, 0.0f } }, 10, false); });
	b.use(kAmber, true);
	b.box(6.5f, 7.3f, 3.6f, 3.9f, 4.75f, 5.0f, 0.08f);
	b.use(kTailRed, true);
	b.turned({ -9.0f, 3.75f, 3.9f }, { -9.75f, 3.75f, 3.7f }, { { 0.0f, 0.5f }, { 0.8f, 0.48f }, { 1.0f, 0.2f } }, 10);
	shining(b, kRear, [&] { b.turned({ -9.5f, 3.75f, 3.77f }, { -9.8f, 3.75f, 3.69f }, { { 0.0f, 0.44f }, { 0.8f, 0.40f }, { 1.0f, 0.0f } }, 8, false); });
	// Blade bumpers on brackets, of chrome.
	for (float s : { 1.0f, -1.0f })
	{
		const float x = s > 0.0f ? 10.2f : -10.8f;
		Rows g;
		for (const P2 &p : { P2{ 1.95f, -0.12f }, P2{ 2.0f, 0.0f }, P2{ 2.35f, 0.05f }, P2{ 2.7f, 0.0f }, P2{ 2.75f, -0.12f } })
			g.push_back({ { x + s * p.y, 0.0f, p.x }, { x + s * (p.y - 0.1f), 1.8f, p.x }, { x + s * (p.y - 0.5f), 3.3f, p.x }, { x + s * (p.y - 1.4f), 4.35f, p.x }, { x + s * (p.y - 2.2f), 4.6f, p.x } });
		shell(b, g, { patched ? kOldIron : kChrome }, [](int, int) { return 0; }, { x - s * 4.0f, 0.0f, 2.35f }, 0.7f);
		b.use(kGunmetal, true);
		b.box(std::min(x - s * 0.1f, x - s * 1.6f), std::max(x - s * 0.1f, x - s * 1.6f), 1.5f, 1.8f, 2.2f, 2.5f);
		b.use(patched ? kOldIron : kChrome, true);
		b.box(x - 0.1f, x + 0.1f, 1.5f, 1.8f, 1.8f, 3.1f, 0.05f);
	}
	pad(b, c, Top, 4.7f, 8.0f, 0.0f, 0.09f, kChrome, 0.07f, 4); // a line down the bonnet, its handle
	pad(b, c, Top, 8.15f, 8.7f, 0.0f, 0.2f, kChrome, 0.2f, 1);
	b.use(shaded(c.paint, 0.3f), true); // slits over the engine
	for (int i = 0; i < 4; ++i)
		pad(b, c, Top, -8.95f, -9.35f, 0.35f + 0.42f * static_cast<float>(i), 0.55f + 0.42f * static_cast<float>(i), b.tint, 0.05f);
	numberPlate(b, c, Tail, 3.2f, 1.9f, 0.55f, 0.25f, "TOH");
	wheels(b, c);
}

// A sports coupe with a flat nose and a great pane behind.
void wedge(Builder &b, Crush how)
{
	const Tint copper = { 0.64f, 0.415f, 0.285f, 0.26f, 0.15f };
	Car c;
	c.joint = "OBJECT01";
	c.nose = 12.8f; c.tail = -12.9f; c.half = 5.1f; c.sill = 1.3f;
	c.front = 7.5f; c.rear = -6.95f; c.wheel = 1.8f; c.tyre = 1.75f;
	c.top = { { 12.8f, 3.75f }, { 12.0f, 4.15f }, { 10.0f, 4.5f }, { 4.1f, 5.3f }, { -9.8f, 5.15f }, { -11.6f, 5.0f }, { -12.9f, 4.4f } };
	c.drop = 0.8f;
	c.noseBow = 1.0f; c.noseIn = 0.06f; c.tailBow = 0.7f; c.tailIn = 0.04f;
	c.brow = { { 1.6f, 1.0f }, { 2.4f, 0.0f }, { 3.0f, 0.1f }, { 3.7f, 0.9f } };
	c.stern = { { 1.7f, 0.8f }, { 2.6f, 0.0f }, { 3.3f, 0.1f }, { 4.4f, 1.1f } };
	c.strip = 2.75f;
	c.doors = { 3.6f, -3.9f };
	c.screen0 = 4.3f; c.screen1 = 0.9f; c.back1 = -4.3f; c.back0 = -10.0f;
	c.roof = 7.15f; c.crown = 0.12f; c.above = 0.70f; c.waist = 0.91f;
	c.last0 = -3.7f; c.last1 = -3.0f;
	c.painted(how == Sound ? copper : scorched(copper));
	c.line = shaded(c.paint, 0.5f);
	c.low = shaded(copper, 0.35f);
	c.hub = { 0.70f, 0.50f, 0.36f, 0.35f, 0.3f };
	body(b, c, how);
	archLips(b, c, c.paint, 0.35f, 0.15f);
	pad(b, c, Nose, 0.0f, 4.7f, 3.0f, 3.55f, kTrim, 0.03f, 5);
	for (float y : { 2.75f, 3.75f })
	{
		pad(b, c, Nose, y - 0.45f, y + 0.45f, 2.98f, 3.62f, kGunmetal, 0.10f);
		headlamp(b, c, y - 0.36f, y + 0.36f, 3.06f, 3.54f, 0.14f);
	}
	pad(b, c, Nose, 0.0f, 3.6f, 1.95f, 2.25f, kHollow, 0.05f, 4);
	pad(b, c, Flank, 10.6f, 11.5f, 2.75f, 3.05f, kAmber, 0.07f, 2);
	pad(b, c, Tail, 0.0f, 4.7f, 3.15f, 4.0f, kTrim, 0.04f, 5);
	taillamp(b, c, 1.75f, 3.1f, 3.22f, 3.94f, 0.1f);
	taillamp(b, c, 3.2f, 4.6f, 3.22f, 3.94f, 0.1f);
	pad(b, c, Tail, 2.2f, 2.6f, 3.4f, 3.75f, kAmber, 0.13f);
	numberPlate(b, c, Nose, 2.5f, 2.1f, 0.5f, 0.05f, "BTOCH");
	numberPlate(b, c, Tail, 3.55f, 2.4f, 0.62f, 0.05f, "BTOCH");
	pad(b, c, Top, 5.2f, 10.8f, 1.3f, 1.55f, shaded(c.lids, 0.6f), 0.03f, 3); // the bonnet's hump
	b.use(shaded(c.paint, 0.9f)); // a lip over the tail
	b.block({ { { -10.8f, -4.2f, 4.6f }, { -12.0f, -4.2f, 4.5f }, { -12.0f, -4.2f, 5.0f }, { -11.7f, -4.2f, 5.08f } }, { { -10.8f, 4.2f, 4.6f }, { -12.0f, 4.2f, 4.5f }, { -12.0f, 4.2f, 5.0f }, { -11.7f, 4.2f, 5.08f } } });
	wheels(b, c);
}

// A small car with three doors and thick black bumpers.
void compact(Builder &b, Crush how)
{
	const Tint white = { 0.76f, 0.79f, 0.79f, 0.32f };
	Car c;
	c.joint = "OBJECT01";
	c.nose = 11.6f; c.tail = -11.5f; c.half = 4.2f; c.sill = 1.25f;
	c.front = 6.95f; c.rear = -7.4f; c.wheel = 1.6f; c.tyre = 1.3f;
	c.top = { { 11.6f, 4.0f }, { 10.9f, 4.3f }, { 8.0f, 4.8f }, { 5.1f, 5.15f }, { -9.8f, 5.0f }, { -10.7f, 4.8f }, { -11.5f, 4.45f } };
	c.drop = 0.75f;
	c.noseBow = 0.6f; c.noseIn = 0.06f; c.tailBow = 0.5f; c.tailIn = 0.05f;
	c.brow = { { 1.6f, 0.5f }, { 2.2f, 0.1f }, { 3.4f, 0.1f }, { 4.0f, 0.5f } };
	c.stern = { { 1.7f, 0.4f }, { 2.4f, 0.1f }, { 3.4f, 0.1f }, { 4.4f, 0.4f } };
	c.strip = 2.65f;
	c.doors = { 4.5f, -3.3f };
	c.screen0 = 5.3f; c.screen1 = 0.9f; c.back1 = -7.0f; c.back0 = -10.4f;
	c.roof = 7.0f; c.crown = 0.16f; c.above = 0.76f;
	c.last0 = -8.9f; c.last1 = -5.9f;
	c.posts = { { -3.2f, 0.7f } };
	c.painted(how == Sound ? white : scorched(white));
	if (how == TailFlat)
		c.lids = c.roofing = c.doorPaint = white;
	c.line = kTrim;
	c.rim = Slots;
	c.hub = { 0.52f, 0.53f, 0.55f, 0.4f, 0.3f };
	if (how == AllFlat)
		c.press = 1.3f;
	body(b, c, how);
	const Tint black = { 0.085f, 0.085f, 0.09f, 0.7f };
	bumper(b, c, Nose, 1.85f, 3.1f, 0.38f, 2.2f, black, black, black);
	bumper(b, c, Tail, 1.95f, 3.2f, 0.38f, 2.2f, black, black, black);
	pad(b, c, Nose, 0.0f, 3.9f, 3.2f, 3.9f, kTrim, 0.05f, 4);
	for (float z : { 3.35f, 3.55f, 3.75f })
		pad(b, c, Nose, 0.0f, 2.1f, z - 0.03f, z + 0.03f, kSteel, 0.1f, 2);
	headlamp(b, c, 2.25f, 3.5f, 3.24f, 3.86f, 0.12f);
	pad(b, c, Flank, 10.2f, 11.0f, 3.25f, 3.85f, kAmber, 0.08f, 2);
	taillamp(b, c, 2.0f, 3.95f, 3.35f, 4.05f, 0.12f);
	pad(b, c, Tail, 2.05f, 2.6f, 3.45f, 3.95f, kNumberPlate, 0.16f);
	pad(b, c, Flank, -10.2f, -10.9f, 3.35f, 4.0f, c.tailHit() ? kHollow : kTailRed, 0.08f, 2);
	numberPlate(b, c, Nose, 2.5f, 2.0f, 0.52f, 0.38f, "XOT");
	numberPlate(b, c, Tail, 3.75f, 2.1f, 0.6f, 0.04f, "XOT");
	wheels(b, c);
}

// A family's saloon with rounded corners and slanting lamps.
void saloon(Builder &b, Crush how)
{
	const Tint pearl = { 0.80f, 0.765f, 0.735f, 0.26f };
	Car c;
	c.joint = "CVSEDAN01";
	c.nose = how == Sound ? 13.4f : 12.0f; c.tail = c.nose - 25.4f; c.half = 4.75f; c.sill = 1.35f;
	const float o = c.nose - 13.4f;
	c.front = 9.0f + o; c.rear = -7.1f + o; c.wheel = 2.0f;
	c.top = { { 13.4f + o, 4.2f }, { 12.8f + o, 4.75f }, { 10.7f + o, 5.4f }, { 7.0f + o, 5.85f }, { -9.2f + o, 5.95f }, { -11.2f + o, 5.7f }, { -12.0f + o, 5.1f } };
	c.drop = 0.95f;
	c.noseBow = 1.9f; c.noseIn = 0.14f; c.tailBow = 1.1f; c.tailIn = 0.10f;
	c.brow = { { 1.7f, 0.6f }, { 2.3f, 0.1f }, { 3.0f, 0.0f }, { 3.8f, 0.45f }, { 4.4f, 1.0f } };
	c.stern = { { 1.8f, 0.6f }, { 2.4f, 0.0f }, { 3.4f, 0.0f }, { 3.8f, 0.35f }, { 5.1f, 0.7f } };
	c.strip = 2.9f;
	c.doors = { 5.9f + o, -0.6f + o, -4.8f + o };
	c.screen0 = 7.2f + o; c.screen1 = 2.4f + o; c.back1 = -4.1f + o; c.back0 = -9.3f + o;
	c.roof = 7.95f; c.crown = 0.22f; c.above = 0.70f;
	c.last0 = -6.9f + o; c.last1 = -3.3f + o;
	c.posts = { { -0.5f + o, 0.34f } };
	c.painted(pearl);
	if (how != Sound)
	{
		c.lids = c.boot = c.roofing = scorched(pearl);
		if (how != AllFlat)
			(how == NoseFlat ? c.boot : c.lids) = pearl;
	}
	c.line = shaded(pearl, 0.72f);
	c.low = shaded(pearl, 0.45f);
	if (how == NoseFlat || how == TailFlat)
		c.spread = 0.12f;
	body(b, c, how);
	archLips(b, c, pearl, 0.22f, 0.10f);
	pad(b, c, Nose, 0.0f, 1.55f, 3.35f, 4.1f, kChrome, 0.09f, 2);
	pad(b, c, Nose, 0.0f, 1.42f, 3.45f, 4.0f, kHollow, 0.12f, 2);
	for (float z : { 3.6f, 3.85f })
		pad(b, c, Nose, 0.0f, 1.42f, z - 0.03f, z + 0.03f, kChrome, 0.15f, 2);
	const std::array<P2, 4> eye = { { { 1.85f, 3.35f }, { 4.45f, 3.6f }, { 4.45f, 4.15f }, { 1.85f, 4.0f } } };
	pad(b, c, Nose, eye, kGunmetal, 0.07f, 4);
	headlamp(b, c, 2.0f, 3.4f, 3.48f, 3.98f, 0.11f);
	pad(b, c, Nose, 3.5f, 4.35f, 3.6f, 4.05f, c.noseHit() ? kHollow : kAmber, 0.11f, 2);
	pad(b, c, Nose, 0.0f, 2.6f, 1.9f, 2.3f, kHollow, 0.05f, 3);
	roundLamp(b, c, Nose, 3.4f, 2.15f, 0.26f, kTrim, kHeadlamp, 0.1f, false);
	taillamp(b, c, 2.1f, 4.4f, 3.95f, 4.9f, 0.1f);
	pad(b, c, Tail, 2.3f, 3.1f, 4.1f, 4.4f, kNumberPlate, 0.14f);
	pad(b, c, Flank, c.tail + 1.0f, c.tail + 1.9f, 3.95f, 4.8f, c.tailHit() ? kHollow : kTailRed, 0.08f, 2);
	pad(b, c, Tail, 0.0f, 4.4f, 3.3f, 3.42f, shaded(pearl, 0.35f), 0.03f, 4);
	numberPlate(b, c, Nose, 2.65f, 2.1f, 0.52f, 0.04f, "OZWH");
	numberPlate(b, c, Tail, 4.4f, 2.2f, 0.62f, 0.04f, "OZWH");
	wheels(b, c);
}
// A pennant on a rod over a wing, blue with a pale ring. It hangs on three joints, or the game's one.
void pennant(Builder &b, const Tint &cloth, const Tint &mark, V3 foot, float tall, float side, const char *const joints[4], const char *const names[4])
{
	b.on(names[0], joints[0]);
	b.use(kChrome);
	b.turned(foot, foot + kUp * tall, { { 0.0f, 0.1f }, { 0.96f, 0.06f }, { 0.96f, 0.14f }, { 1.0f, 0.04f } }, 5);
	const float back[4] = { 0.05f, 0.75f, 1.45f, 2.15f }, sway[4] = { 0.0f, 0.10f, 0.42f, 0.50f }, sink[4] = { 0.0f, 0.02f, 0.10f, 0.2f }, h = tall * 0.44f;
	for (int i = 0; i < 3; ++i)
	{
		if (!joints[i + 1])
			break;
		b.on(names[i + 1], joints[i + 1]);
		b.use(cloth);
		auto rib = [&](int k) { const V3 p = foot + V3{ -back[k], -side * sway[k], tall * 0.95f - sink[k] }, t = { 0.0f, 0.03f, 0.0f }; return Ring{ p - t - kUp * h, p + t - kUp * h, p + t, p - t }; };
		std::vector<Ring> piece = { rib(i), rib(i + 1) };
		if (!joints[3] && i == 1)
			piece.push_back(rib(3));
		b.block(piece);
		if (i == 1)
		{
			b.use(mark);
			const V3 p = foot + V3{ -1.08f, -side * 0.26f, tall * 0.95f - 0.06f - h * 0.5f }, way = unit(V3{ -0.7f, -side * 0.32f, -0.08f });
			for (float s : { 1.0f, -1.0f })
				b.plaque(p + unit(cross(way * s, kUp)) * 0.02f, way * s, kUp, around(0.0f, 0.0f, h * 0.27f, 8), 0.04f);
		}
	}
}
// An engine lying open: the block with its covers, a grille of pipes, hoses, a battery, the fan before it.
void engine(Builder &b, float x0, float x1, float half, float z)
{
	const float m = (x0 + x1) * 0.5f, l = x1 - x0;
	const Tint cast = { 0.30f, 0.32f, 0.31f, 0.5f, 0.35f }, pale = { 0.55f, 0.58f, 0.56f, 0.45f, 0.4f };
	b.use(kGunmetal);
	b.box(x0, x1, -half, half, z - 0.5f, z - 0.3f);
	b.use(cast);
	b.box(m - l * 0.32f, m + l * 0.30f, -half * 0.36f, half * 0.36f, z - 0.4f, z + 0.35f, 0.12f);
	b.use(pale, true);
	b.box(m - l * 0.30f, m + l * 0.27f, half * 0.10f, half * 0.32f, z + 0.3f, z + 0.62f, 0.1f);
	b.box(m - l * 0.36f, m - l * 0.10f, half * 0.58f, half * 0.86f, z - 0.35f, z + 0.3f, 0.08f);
	b.use(pale);
	for (int i = 0; i < 5; ++i) // the pipes across
	{
		const float x = m - l * 0.24f + l * 0.115f * static_cast<float>(i);
		b.rod({ x, -half * 0.62f, z + 0.05f }, { x, -half * 0.2f, z + 0.72f }, 0.13f, 5);
		b.rod({ x, -half * 0.2f, z + 0.72f }, { x, half * 0.2f, z + 0.72f }, 0.13f, 5);
	}
	b.use(kGunmetal);
	b.rod({ m - l * 0.32f, -half * 0.62f, z + 0.05f }, { m + l * 0.28f, -half * 0.62f, z + 0.05f }, 0.24f, 6);
	b.turned({ m + l * 0.32f, half * 0.02f, z }, { m + l * 0.36f, half * 0.02f, z }, { { 0.0f, half * 0.3f }, { 1.0f, half * 0.3f } }, 10);
	b.use(kBlack);
	b.box(x1 - 0.5f, x1 - 0.15f, -half * 0.7f, half * 0.7f, z - 0.4f, z + 0.3f);
	b.rod({ x1 - 0.4f, half * 0.4f, z + 0.25f }, { m + l * 0.1f, half * 0.45f, z + 0.5f }, 0.16f, 5);
	b.rod({ x1 - 0.4f, -half * 0.5f, z + 0.2f }, { m, -half * 0.45f, z + 0.45f }, 0.14f, 5);
	b.use({ 0.45f, 0.10f, 0.06f, 0.5f });
	b.box(m - l * 0.42f, m - l * 0.22f, -half * 0.88f, -half * 0.62f, z - 0.35f, z + 0.25f, 0.06f);
}
// A hole from a bullet, the paint off round it.
void bulletHoles(Builder &b, const Car &c, std::initializer_list<P2> flank, std::initializer_list<P2> lids)
{
	const Tint bare = { 0.62f, 0.63f, 0.64f, 0.4f, 0.4f };
	auto hole = [&](V3 p, V3 out, float r) {
		const V3 right = unit(cross(std::fabs(out.z) > 0.7f ? kFore : kUp, out)), up = cross(out, right);
		b.tint = bare;
		b.plaque(p, right, up, { { -r, -r * 0.4f }, { -r * 0.2f, -r }, { r * 0.9f, -r * 0.6f }, { r * 0.6f, r * 0.5f }, { 0.0f, r }, { -r * 0.8f, r * 0.7f } }, 0.03f);
		b.tint = kHollow;
		b.plaque(p + out * 0.03f, right, up, around(0.0f, 0.0f, r * 0.48f, 6), 0.02f);
	};
	b.use(bare);
	for (P2 p : flank)
	{
		const V3 q = c.on(Flank, p.x, p.y), n = c.out(Flank, p.x, p.y);
		hole(q, n, 0.30f);
		hole({ q.x + 0.9f, -q.y, q.z + 0.4f }, { n.x, -n.y, n.z }, 0.26f);
	}
	for (P2 p : lids)
		hole(p.x < c.screen0 - 2.0f && p.x > c.back0 + 1.6f ? V3{ p.x, p.y, c.roof + 0.05f } : c.on(Top, p.x, p.y), kUp, 0.34f);
}
// The front and the rear the long ones share with the saloon.
void statelyEnds(Builder &b, const Car &c)
{
	const float k = c.half / 5.2f;
	bumper(b, c, Nose, 1.75f, 3.2f, 0.16f, 1.6f, kTrim, c.paint, kChrome);
	bumper(b, c, Tail, 1.9f, 3.4f, 0.16f, 1.9f, kTrim, c.paint, kChrome);
	pad(b, c, Nose, 0.0f, 3.2f * k, 1.85f, 2.2f, kHollow, 0.19f, 3);
	pad(b, c, Nose, 0.0f, 4.35f * k, 3.5f, 4.5f, kTrim, 0.05f, 5);
	pad(b, c, Nose, 0.0f, 1.75f, 3.45f, 4.65f, kChrome, 0.16f, 2);
	for (int i = 0; i < 4; ++i)
		pad(b, c, Nose, 0.12f + 0.40f * static_cast<float>(i), 0.38f + 0.40f * static_cast<float>(i), 3.56f, 4.5f, kHollow, 0.20f);
	for (float y : { 2.55f, 3.65f })
		roundLamp(b, c, Nose, y * k, 4.0f, 0.40f, kGunmetal, c.noseHit() ? kHollow : kHeadlamp, 0.2f);
	pad(b, c, Tail, 0.0f, 4.7f * k, 4.05f, 5.25f, shaded(c.boot, 0.7f), 0.03f, 4);
	taillamp(b, c, 2.4f * k, 4.6f * k, 4.2f, 5.0f, 0.12f);
	pad(b, c, Tail, 3.0f * k, 3.9f * k, 4.45f, 4.7f, kNumberPlate, 0.16f);
	numberPlate(b, c, Nose, 2.55f, 2.4f, 0.6f, 0.17f, "ZWOT");
	numberPlate(b, c, Tail, 4.6f, 2.4f, 0.6f, 0.04f, "ZWOT");
}
// Stretched cars: how long, what colour above.
struct Stretch { const char *joint; float nose, tail, half, front, rear, screen0, screen1, back1, back0, roof; std::vector<float> posts; Tint paint, above; };
Car stretched(const Stretch &s)
{
	Car c;
	c.joint = s.joint;
	c.nose = s.nose; c.tail = s.tail; c.half = s.half; c.sill = 1.35f;
	c.front = s.front; c.rear = s.rear; c.wheel = 2.0f;
	c.top = { { s.nose, 4.6f }, { s.nose - 0.8f, 4.95f }, { s.nose - 3.4f, 5.45f }, { s.screen0 - 0.2f, 5.95f }, { s.back0 + 0.3f, 6.6f }, { s.tail + 1.2f, 6.35f }, { s.tail, 5.8f } };
	c.drop = 1.0f;
	c.brow = { { 1.7f, 0.55f }, { 2.2f, 0.05f }, { 3.1f, 0.0f }, { 3.4f, 0.4f }, { 4.4f, 0.7f }, { 4.8f, 1.1f } };
	c.stern = { { 1.8f, 0.6f }, { 2.4f, 0.05f }, { 3.4f, 0.0f }, { 3.7f, 0.3f }, { 5.4f, 0.45f }, { 5.8f, 0.8f } };
	c.strip = 3.1f;
	c.screen0 = s.screen0; c.screen1 = s.screen1; c.back1 = s.back1; c.back0 = s.back0;
	c.roof = s.roof; c.above = 0.74f;
	c.last0 = s.back0 + 1.9f; c.last1 = s.back1 + 1.1f;
	for (float x : s.posts)
		c.posts.push_back({ x, 0.62f });
	c.doors = { s.screen0 - 0.5f, s.posts.front(), s.posts.back(), s.rear + 2.5f };
	c.painted(s.paint);
	c.lids = c.boot = c.roofing = s.above;
	c.line = kChrome;
	c.hub = s.paint.r > 0.3f ? kAlloy : Tint{ 0.80f, 0.68f, 0.44f, 0.3f, 0.3f };
	c.sheen = s.above.r > 0.3f ? 1.15f : 3.0f;
	return c;
}
void postLamps(Builder &b, const Car &c)
{
	for (const Post &p : c.posts)
	{
		const V3 q = { p.x, c.half * (c.waist + c.above) * 0.5f + 0.33f, (c.high(p.x) + c.roof) * 0.5f - 0.5f };
		b.use({ 0.85f, 0.84f, 0.78f, 0.15f }, true);
		b.box(q.x - 0.16f, q.x + 0.16f, q.y - 0.3f, q.y + 0.05f, q.z - 0.3f, q.z + 0.3f, 0.05f);
		shining(b, kBeam, [&] { b.box(q.x - 0.19f, q.x + 0.19f, q.y, q.y + 0.09f, q.z - 0.33f, q.z + 0.33f); });
	}
}
void limousine(Builder &b, const Stretch &s)
{
	Car c = stretched(s);
	body(b, c, Sound);
	archLips(b, c, c.paint, 0.2f, 0.08f);
	statelyEnds(b, c);
	postLamps(b, c);
	b.use(kGunmetal); // an aerial like a boomerang on the boot
	b.rod({ c.tail + 2.4f, 0.0f, c.high(c.tail + 2.4f) - 0.1f }, { c.tail + 2.4f, 0.0f, c.high(c.tail + 2.4f) + 0.7f }, 0.08f, 4);
	b.block({ { { c.tail + 2.0f, -1.5f, c.high(c.tail + 2.4f) + 0.7f }, { c.tail + 2.4f, -1.5f, c.high(c.tail + 2.4f) + 0.7f }, { c.tail + 2.2f, -1.5f, c.high(c.tail + 2.4f) + 0.8f } }, { { c.tail + 2.3f, 0.0f, c.high(c.tail + 2.4f) + 0.65f }, { c.tail + 2.9f, 0.0f, c.high(c.tail + 2.4f) + 0.65f }, { c.tail + 2.6f, 0.0f, c.high(c.tail + 2.4f) + 0.8f } }, { { c.tail + 2.0f, 1.5f, c.high(c.tail + 2.4f) + 0.7f }, { c.tail + 2.4f, 1.5f, c.high(c.tail + 2.4f) + 0.7f }, { c.tail + 2.2f, 1.5f, c.high(c.tail + 2.4f) + 0.8f } } });
	wheels(b, c);
}
const Tint kInk = { 0.058f, 0.061f, 0.068f, 0.14f }, kSilver = { 0.60f, 0.62f, 0.64f, 0.22f, 0.25f }, kFlagBlue = { 0.05f, 0.13f, 0.66f, 0.7f };
const Stretch kEnvoy = { "BOX01", 18.4f, -18.5f, 5.0f, 13.2f, -12.7f, 11.1f, 8.4f, -10.4f, -13.8f, 8.75f, { 3.4f, -1.4f, -6.1f }, kInk, kInk };
// The envoy's: flags over the wings, a hatch in the roof.
void envoy(Builder &b, bool hit)
{
	Car c = stretched(kEnvoy);
	c.joint = "BOX01";
	body(b, c, Sound);
	archLips(b, c, c.paint, 0.2f, 0.08f);
	statelyEnds(b, c);
	postLamps(b, c);
	b.use({ 0.10f, 0.115f, 0.13f, 0.08f }); // the hatch in the roof
	b.plaque({ -4.6f, 0.0f, c.roof + 0.17f }, kOnTop, kLeft, 2.6f, 4.2f, 0.14f, 0.05f);
	if (hit)
		bulletHoles(b, c, { { 7.6f, 3.9f }, { 5.0f, 2.4f }, { 1.2f, 4.1f }, { -3.4f, 3.6f }, { -8.0f, 4.4f }, { -16.0f, 4.4f } }, { { 14.6f, 1.8f }, { 13.2f, -2.2f }, { 5.6f, 1.4f }, { -0.6f, -1.6f }, { -8.8f, 1.9f }, { -16.2f, -1.4f } });
	static const char *const joints[4] = { "WHEELS04", "WHEELS01", "WHEELS03", "WHEELS02" };
	wheels(b, c, joints);
	static const char *const left[4] = { "BOX08", "BOX07", "MESH02", nullptr }, *const right[4] = { "BOX04", "BOX09", "MESH03", nullptr }, *const leftNames[4] = { "POLE1", "FLAG1A", "FLAG1B", nullptr }, *const rightNames[4] = { "POLE2", "FLAG2A", "FLAG2B", nullptr };
	pennant(b, kFlagBlue, kWhite, { 16.4f, 3.5f, 4.6f }, 5.0f, 1.0f, left, leftNames);
	pennant(b, kFlagBlue, kWhite, { 16.4f, -4.15f, 4.6f }, 5.0f, -1.0f, right, rightNames);
}
// What was left of it: pressed down on its axles, the lids blown off, the wheels turned out.
void envoyDead(Builder &b)
{
	Car c = stretched(kEnvoy);
	c.openNose = c.openTail = true;
	c.painted(scorched({ 0.10f, 0.105f, 0.112f, 0.4f }));
	c.line = shaded(c.paint, 0.8f);
	c.joint = "BOX01";
	c.frame = kTrim;
	c.press = 0.55f;
	c.sunk = 0.9f;
	body(b, c, AllFlat, 0.8f);
	statelyEnds(b, c);
	engine(b, 11.6f, 16.8f, 3.7f, 5.1f);
	b.use({ 0.33f, 0.31f, 0.27f, 0.7f }); // what was in the boot
	b.box(-17.0f, -14.4f, -3.4f, 3.4f, 4.6f, 4.9f);
	b.use(kGunmetal);
	for (int i = 0; i < 4; ++i)
		b.rod({ -16.8f + 0.6f * static_cast<float>(i), -3.0f, 5.0f }, { -15.6f + 0.3f * static_cast<float>(i), 3.0f, 5.5f - 0.2f * static_cast<float>(i) }, 0.2f, 5);
	bulletHoles(b, c, { { 7.6f, 3.9f }, { 1.2f, 4.1f }, { -3.4f, 3.6f }, { -8.0f, 4.4f } }, { { 5.6f, 1.4f }, { -0.6f, -1.6f }, { -8.8f, 1.9f } });
	b.fit = nullptr;
	b.on("WHEELS", "WHEELS01|BOX01");
	const struct { V3 at; float up, left; } lost[4] = { { { 13.0f, 7.6f, 0.75f }, 62.0f, 10.0f }, { { 12.0f, -7.6f, 0.75f }, 62.0f, 170.0f }, { { -12.9f, 7.2f, 0.75f }, 58.0f, -8.0f }, { { -12.7f, -7.4f, 0.75f }, 64.0f, 188.0f } };
	for (const auto &w : lost)
	{
		b.aim(w.at, 0.0f, w.left, w.up);
		b.use(kTyreBlack);
		wheel(b, {}, 2.0f, 1.5f, Spokes, c.hub);
	}
	b.level();
}

// The rich man's car: long, square and black over silver, chrome in front, gold flags.
enum Fate { Unhurt, Shot, Wrecked };
void sheikhs(Builder &b, Fate fate)
{
	const Tint coal = { 0.095f, 0.095f, 0.10f, 0.14f }, silver = { 0.60f, 0.60f, 0.61f, 0.25f, 0.3f }, gold = { 0.72f, 0.40f, 0.07f, 0.7f }, sand = { 0.88f, 0.74f, 0.42f, 0.7f };
	const bool wreck = fate == Wrecked;
	Car c;
	c.nose = 16.3f; c.tail = -16.4f; c.half = 4.7f; c.sill = 1.35f;
	c.front = 10.9f; c.rear = -8.5f; c.wheel = 2.15f; c.tyre = 1.5f; c.arch = 1.14f;
	c.top = { { 16.3f, 6.55f }, { 15.7f, 6.85f }, { 12.0f, 6.95f }, { 6.8f, 6.75f }, { -11.0f, 6.85f }, { -13.5f, 6.55f }, { -15.7f, 6.15f }, { -16.4f, 5.6f } };
	c.drop = 0.7f;
	c.noseBow = 0.5f; c.noseIn = 0.02f; c.tailBow = 0.5f; c.tailIn = 0.04f;
	c.brow = { { 1.7f, 0.5f }, { 2.4f, 0.0f }, { 3.4f, 0.0f }, { 3.7f, 0.25f }, { 5.8f, 0.25f }, { 6.6f, 0.6f } };
	c.stern = { { 1.7f, 0.5f }, { 2.4f, 0.0f }, { 3.4f, 0.0f }, { 5.0f, 0.4f }, { 5.7f, 0.9f } };
	c.strip = 3.45f;
	c.doors = { 6.6f, -2.3f, -5.6f };
	c.screen0 = 7.0f; c.screen1 = 2.8f; c.back1 = -8.3f; c.back0 = -11.2f;
	c.roof = 9.25f; c.crown = 0.2f; c.above = 0.76f;
	c.last0 = -7.4f; c.last1 = -6.9f;
	c.posts = { { -2.4f, 0.75f } };
	c.painted(wreck ? scorched({ 0.17f, 0.17f, 0.172f, 0.5f }) : coal);
	c.twoTone = true;
	c.sheen = wreck ? 1.0f : 2.2f;
	c.lower = wreck ? scorched(silver) : silver;
	c.low = shaded(silver, 0.5f);
	c.line = kChrome;
	c.hub = { 0.84f, 0.86f, 0.86f, 0.25f, 0.2f };
	c.joint = "CHASSIS";
	if (wreck) // down on its left front corner
		b.fit = [](V3 p) { return V3{ p.x, p.y + 0.03f * p.z, p.z - 0.35f - 0.04f * (p.x + 4.0f) - 0.05f * p.y + 0.25f * std::sin(p.x * 0.8f) * std::clamp(p.z / 9.0f, 0.0f, 1.0f) }; };
	body(b, c, Sound);
	// A radiator like a temple's front, two lamps on either side.
	b.use(kChrome);
	b.slab({ { 15.6f, 2.9f }, { 16.45f, 2.9f }, { 16.45f, 6.75f }, { 16.1f, 7.15f }, { 15.4f, 7.1f } }, -1.55f, 1.55f, 0.12f);
	b.use(kHollow);
	b.plaque({ 16.45f, 0.0f, 4.75f }, kOnFront, kUp, 2.6f, 3.1f, 0.03f);
	b.use(kChrome);
	for (int i = 0; i < 6; ++i)
		b.plaque({ 16.47f, 0.0f, 3.55f + 0.48f * static_cast<float>(i) }, kOnFront, kUp, 2.6f, 0.16f, 0.09f);
	b.rod({ 15.9f, 0.0f, 7.0f }, { 15.9f, 0.0f, 7.8f }, 0.09f, 5);
	for (float y : { 2.35f, 3.6f })
		roundLamp(b, c, Nose, y, 5.0f, 0.5f, kChrome, wreck ? kHollow : kHeadlamp, 0.12f, !wreck);
	bumper(b, c, Nose, 1.8f, 3.0f, 0.22f, 2.0f, kTrim, c.lower, kChrome);
	bumper(b, c, Tail, 1.9f, 3.2f, 0.22f, 2.6f, kTrim, c.lower, kChrome);
	pad(b, c, Tail, 2.3f, 4.2f, 4.1f, 5.1f, silver, 0.05f, 2);
	for (float y : { 2.8f, 3.7f })
		roundLamp(b, c, Tail, y, 4.6f, 0.33f, kChrome, kTailRed, 0.12f, !wreck);
	numberPlate(b, c, Tail, 4.6f, 2.4f, 0.75f, 0.04f, "HTO", { 0.10f, 0.10f, 0.10f, 0.5f });
	numberPlate(b, c, Nose, 2.4f, 2.2f, 0.6f, 0.24f, "HTO");
	b.use({ 0.30f, 0.30f, 0.31f, 0.3f, 0.3f }); // spread wings on the boot
	const float z = c.high(-13.6f) - 0.02f;
	b.plaque({ -13.7f, 0.0f, z }, kOnTop, unit(V3{ 0.16f, 0.0f, 0.03f } + kLeft), { { -0.55f, -1.9f }, { 0.0f, -0.9f }, { 0.55f, -0.3f }, { 0.95f, 0.0f }, { 0.55f, 0.3f }, { 0.0f, 0.9f }, { -0.55f, 1.9f }, { -0.15f, 0.8f }, { 0.1f, 0.0f }, { -0.15f, -0.8f } }, 0.1f);
	if (fate != Unhurt)
	{
		bulletHoles(b, c, { { 13.6f, 5.0f }, { 5.0f, 5.0f }, { 3.6f, 2.4f }, { -0.8f, 5.2f }, { -4.6f, 4.4f }, { -12.6f, 5.1f } }, { { 13.8f, -1.6f }, { 12.4f, -2.6f }, { 10.6f, 2.0f }, { 9.6f, -0.6f }, { 1.4f, 1.8f }, { -5.2f, -1.2f }, { -13.0f, 2.4f } });
		b.use({ 0.60f, 0.64f, 0.66f, 0.3f }); // cracks in the screen
		const V3 slope = unit(V3{ c.screen1 - c.screen0, 0.0f, c.roof - 6.75f }), face = unit(cross(kOnFront, slope)), at = V3{ c.screen0, 0.0f, 6.75f } + slope * 2.3f + face * 0.12f;
		for (float y : { -1.7f, 1.4f })
			for (int i = 0; i < 6; ++i)
			{
				const float a = 1.0472f * static_cast<float>(i) + y, l = 0.7f + 0.3f * static_cast<float>(i % 3);
				b.rod(at + kLeft * y, at + kLeft * (y + l * std::cos(a)) + slope * (l * std::sin(a)), 0.035f, 3);
			}
		b.smokes({ 11.0f, 3.0f, 6.8f }, 3.0f);
	}
	b.on("EXHAUST", "OBJECT01");
	b.use(kChrome, true);
	b.turned({ -14.8f, 3.3f, 2.1f }, { -17.0f, 3.3f, 2.1f }, { { 0.0f, 0.3f }, { 0.7f, 0.3f }, { 1.0f, 0.38f }, { 1.0f, 0.28f }, { 0.7f, 0.0f } }, 8, false);
	b.fit = nullptr;
	if (wreck)
	{
		b.on("WHEELA", "TIRE04");
		b.use(kRubber);
		b.stamps = { { b.part, { -8.4f, -4.7f, 2.1f }, true } };
		wheel(b, {}, 2.1f, 1.5f, Spokes, c.hub);
		b.on("WHEELB", "TIRE03");
		b.aim({ -8.4f, 5.0f, 1.3f }, 0.0f, 0.0f, 56.0f);
		b.use(kRubber);
		wheel(b, {}, 2.1f, 1.5f, Spokes, c.hub);
		b.level();
		b.on("WHEELC", "TIRE05");
		b.use(kRubber);
		b.stamps = { { b.part, { 10.9f, -4.2f, 2.1f }, true } };
		wheel(b, {}, 2.1f, 1.5f, Spokes, c.hub);
		return;
	}
	static const char *const joints[4] = { "TIRE01", "TIRE02", "TIRE04", "TIRE03" };
	wheels(b, c, joints);
	static const char *const left[4] = { "CHASSIS", "FLAG01A", "FLAG01B", "FLAG01C" }, *const right[4] = { "CHASSIS", "FLAG01A01", "FLAG01B01", "FLAG01C01" }, *const leftNames[4] = { "POLE1", "FLAG1A", "FLAG1B", "FLAG1C" }, *const rightNames[4] = { "POLE2", "FLAG2A", "FLAG2B", "FLAG2C" };
	pennant(b, gold, sand, { 15.5f, 4.3f, 6.2f }, 2.75f, 1.0f, left, leftNames);
	pennant(b, gold, sand, { 15.5f, -4.0f, 6.2f }, 2.75f, -1.0f, right, rightNames);
}

// A sports car of the seventies: a long bonnet with a bulge, lamps in hollows, a back that falls away.
void tourer(Builder &b, Crush how)
{
	const Tint slate = { 0.25f, 0.262f, 0.285f, 0.145f, 0.25f };
	Car c;
	c.joint = "CVSPTCAR01";
	c.nose = 11.2f; c.tail = -11.1f; c.half = 4.45f; c.sill = 1.25f;
	c.front = 6.8f; c.rear = -6.5f; c.wheel = 1.72f; c.tyre = 1.5f;
	c.top = { { 11.2f, 3.45f }, { 10.5f, 3.95f }, { 9.0f, 4.45f }, { 6.6f, 4.8f }, { 2.5f, 5.05f }, { -8.0f, 5.35f }, { -10.0f, 5.05f }, { -11.1f, 4.4f } };
	c.drop = 1.15f;
	c.noseBow = 1.6f; c.noseIn = 0.18f; c.tailBow = 0.8f; c.tailIn = 0.12f;
	c.brow = { { 1.5f, 0.9f }, { 2.4f, 0.1f }, { 3.0f, 0.0f }, { 3.4f, 0.4f } };
	c.stern = { { 1.6f, 0.9f }, { 2.4f, 0.1f }, { 3.6f, 0.2f }, { 4.4f, 0.7f } };
	c.strip = 1.95f;
	c.doors = { 2.4f, -3.9f };
	c.screen0 = 2.8f; c.screen1 = -0.1f; c.back1 = -5.4f; c.back0 = -9.6f;
	c.roof = 6.9f; c.crown = 0.2f; c.above = 0.70f; c.waist = 0.90f;
	c.last0 = -6.6f; c.last1 = -4.6f;
	c.posts = { { -3.8f, 0.4f, 0.3f } };
	c.painted(how == Sound ? slate : scorched({ 0.43f, 0.445f, 0.47f, 0.35f }));
	c.roofing = how == AllFlat || how == NoseFlat ? c.paint : Tint{ 0.52f, 0.54f, 0.565f, 0.2f, 0.2f };
	c.line = { 0.72f, 0.73f, 0.75f, 0.3f };
	c.low = shaded(slate, 0.4f);
	c.sheen = 1.7f;
	c.rim = Fan;
	body(b, c, how);
	archLips(b, c, c.paint, 0.22f, 0.10f);
	pad(b, c, Nose, 0.0f, 2.5f, 2.35f, 3.2f, kHollow, 0.04f, 3);
	pad(b, c, Nose, 0.0f, 2.6f, 3.2f, 3.32f, kChrome, 0.12f, 3);
	bumper(b, c, Nose, 2.62f, 2.86f, 0.24f, 1.7f, kChrome, kChrome, kChrome);
	bumper(b, c, Tail, 2.55f, 2.85f, 0.26f, 1.9f, kChrome, kChrome, kChrome);
	const float y = 3.35f;
	b.use(shaded(c.paint, 0.4f), true); // the hollows
	b.turned({ 8.6f, y, 3.55f }, { 9.75f, y, 3.45f }, { { 0.0f, 0.74f }, { 1.0f, 0.70f }, { 1.0f, 0.58f }, { 0.6f, 0.5f } }, 12, false);
	b.use(c.noseHit() ? kHollow : kHeadlamp, true);
	b.turned({ 9.1f, y, 3.5f }, { 9.75f, y, 3.45f }, { { 0.0f, 0.56f }, { 0.7f, 0.44f }, { 1.0f, 0.0f } }, 12, false);
	if (!c.noseHit())
		shining(b, kBeam, [&] { b.turned({ 9.15f, y, 3.5f }, { 9.8f, y, 3.45f }, { { 0.0f, 0.54f }, { 0.7f, 0.42f }, { 1.0f, 0.0f } }, 8, false); });
	pad(b, c, Nose, 1.6f, 3.4f, 1.75f, 2.2f, { 0.62f, 0.13f, 0.05f, 0.35f }, 0.08f, 3);
	pad(b, c, Flank, 9.2f, 9.8f, 2.9f, 3.25f, kAmber, 0.08f, 2);
	if (how == Sound)
		pad(b, c, Top, 3.2f, 8.4f, 0.0f, 0.85f, shaded(c.lids, 1.12f), 0.22f, 4, 1); // the bulge
	pad(b, c, Top, 4.0f, 6.0f, 1.9f, 2.5f, kTrim, 0.04f, 2);
	pad(b, c, Tail, 0.0f, 4.1f, 3.15f, 4.0f, kTrim, 0.04f, 4);
	taillamp(b, c, 1.6f, 3.9f, 3.42f, 3.82f, 0.10f);
	numberPlate(b, c, Tail, 3.55f, 2.1f, 0.55f, 0.05f, "XCF");
	b.use(kTrim); // slats over the rear pane
	const V3 slope = unit(V3{ c.back0 - c.back1, 0.0f, c.high(c.back0) - c.roof }), face = unit(cross(kOnBack, slope * -1.0f));
	for (int i = 0; i < 5 && how != TailFlat && how != AllFlat; ++i)
		b.plaque(V3{ c.back1, 0.0f, c.roof - 0.22f } + slope * (1.0f + 0.62f * static_cast<float>(i)) + face * 0.08f, kOnBack, slope * -1.0f, 4.0f + 0.14f * static_cast<float>(i), 0.3f, 0.10f);
	wheels(b, c);
}

// Something built in a shed for show: fenders like claws beside a narrow snout, the engine standing out of the bonnet.
void hotRod(Builder &b)
{
	const Tint blue = { 0.185f, 0.225f, 0.33f, 0.2f, 0.25f }, ice = { 0.54f, 0.63f, 0.71f, 0.18f, 0.25f }, dusk = { 0.40f, 0.47f, 0.55f, 0.2f, 0.25f };
	Car c;
	c.nose = 9.1f; c.tail = -10.2f; c.half = 3.95f; c.sill = 0.95f;
	c.front = 5.15f; c.rear = -5.8f; c.wheel = 1.75f; c.tyre = 1.5f; c.arch = 1.15f;
	c.top = { { 9.1f, 3.35f }, { 8.4f, 3.75f }, { 5.5f, 4.15f }, { 1.0f, 4.55f }, { -6.0f, 5.1f }, { -9.0f, 4.75f }, { -10.2f, 4.1f } };
	c.drop = 0.9f;
	c.noseBow = -0.9f; c.noseIn = 0.05f; c.tailBow = 1.0f; c.tailIn = 0.16f;
	c.brow = { { 1.2f, 0.2f }, { 2.0f, 0.3f }, { 3.4f, 1.3f } };
	c.stern = { { 1.4f, 0.8f }, { 2.0f, 0.0f }, { 3.0f, 0.1f }, { 4.1f, 0.7f } };
	c.strip = 2.6f;
	c.doors = { 0.4f, -4.1f };
	c.screen0 = 1.1f; c.screen1 = -1.4f; c.back1 = -5.4f; c.back0 = -8.6f;
	c.roof = 6.75f; c.crown = 0.2f; c.above = 0.74f; c.waist = 0.90f;
	c.last0 = -6.9f; c.last1 = -4.6f;
	c.posts = { { -4.2f, 1.1f } };
	c.painted(blue);
	c.roofing = ice;
	c.doorPaint = dusk;
	c.line = dusk;
	c.low = shaded(ice, 0.8f);
	c.sheen = 1.5f;
	c.rim = Fan;
	c.seams = false;
	body(b, c, Sound, 0.8f);
	archLips(b, c, shaded(blue, 1.15f), 0.4f, 0.2f);
	// The snout with its tall oval grille.
	b.use(ice);
	auto rib = [](float x, float w, float z0, float z1) { return Builder::oval(x, 0.0f, (z0 + z1) * 0.5f, w, (z1 - z0) * 0.5f, (z1 - z0) * 0.5f, 3.0f, 14); };
	b.tint = blue;
	b.skin({ rib(3.5f, 1.55f, 2.0f, 4.45f), rib(7.0f, 1.4f, 1.2f, 4.25f), rib(9.2f, 1.25f, 0.95f, 3.95f), rib(9.9f, 1.1f, 0.95f, 3.6f) }, false, true, 0.8f);
	b.use(kChrome);
	b.skin({ rib(9.8f, 1.05f, 1.15f, 3.45f), rib(10.2f, 0.95f, 1.2f, 3.35f) }, false, true, 0.8f);
	b.use(kHollow);
	b.plaque({ 10.19f, 0.0f, 2.27f }, kOnFront, kUp, { { -0.55f, -0.9f }, { 0.55f, -0.9f }, { 0.8f, -0.4f }, { 0.8f, 0.4f }, { 0.55f, 0.9f }, { -0.55f, 0.9f }, { -0.8f, 0.4f }, { -0.8f, -0.4f } }, 0.03f);
	b.use(kChrome);
	for (int i = 0; i < 5; ++i)
		b.plaque({ 10.21f, 0.0f, 1.62f + 0.32f * static_cast<float>(i) }, kOnFront, kUp, 1.5f, 0.1f, 0.07f);
	b.plaque({ 10.21f, 0.0f, 2.27f }, kOnFront, kUp, 0.1f, 1.8f, 0.1f);
	pad(b, c, Nose, { { { 1.55f, 2.0f }, { 3.55f, 2.0f }, { 3.6f, 3.15f }, { 1.6f, 3.3f } } }, kGunmetal, 0.06f, 2);
	headlamp(b, c, 1.75f, 3.2f, 2.35f, 3.1f, 0.2f);
	pad(b, c, Nose, 2.4f, 3.5f, 2.04f, 2.3f, kAmber, 0.12f, 2);
	// The engine's head through a hole in the bonnet: two banks, four pipes.
	b.use(kGunmetal);
	b.box(2.7f, 5.0f, -0.95f, 0.95f, 4.0f, 4.72f, 0.1f);
	b.use(kSteel, true);
	b.box(2.8f, 4.9f, 0.35f, 0.85f, 4.65f, 5.0f, 0.1f);
	for (int i = 0; i < 4; ++i)
		b.turned({ 3.05f + 0.55f * static_cast<float>(i), 0.6f, 4.9f }, { 3.05f + 0.55f * static_cast<float>(i), 0.6f, 5.25f }, { { 0.0f, 0.14f }, { 0.6f, 0.18f }, { 1.0f, 0.24f }, { 1.0f, 0.14f }, { 0.5f, 0.0f } }, 6, false);
	pad(b, c, Flank, { { { 0.1f, 1.7f }, { 2.6f, 1.5f }, { 2.4f, 2.3f }, { 0.6f, 2.9f } } }, kHollow, 0.05f, 2); // air behind the front wheels
	pad(b, c, Flank, { { { 0.0f, 1.45f }, { 2.6f, 1.35f }, { 2.6f, 1.6f }, { 0.0f, 1.8f } } }, ice, 0.10f, 2);
	// Behind the pane a shell of ribs, round lamps, a red badge on the pillar.
	for (int i = 0; i < 3; ++i)
		pad(b, c, Top, -8.95f - 0.32f * static_cast<float>(i), -8.80f - 0.32f * static_cast<float>(i), 0.3f, 2.9f, ice, 0.09f, 1, 3);
	const V3 badge = { -4.2f, c.half * 0.85f + 0.22f, 5.35f };
	b.use({ 0.55f, 0.05f, 0.04f, 0.3f }, true);
	b.turned(badge - kLeft * 0.3f, badge, { { 0.0f, 0.24f }, { 0.8f, 0.24f }, { 1.0f, 0.15f } }, 8);
	taillamp(b, c, 2.0f, 3.2f, 2.6f, 3.4f, 0.1f);
	pad(b, c, Tail, 2.1f, 3.1f, 2.62f, 2.85f, kNumberPlate, 0.14f);
	numberPlate(b, c, Tail, 3.0f, 2.3f, 0.6f, 0.05f, "ZXWO");
	pad(b, c, Tail, 0.0f, 3.2f, 1.6f, 1.72f, shaded(blue, 0.3f), 0.03f, 3);
	wheels(b, c);
}

// ---- Taxis ----

// Squares in two rows along a lid's edge.
void chequers(Builder &b, const Car &c, Where at, float x0, float x1, float v, float size, Tint ink, int rows = 2)
{
	const int n = std::max(static_cast<int>((x1 - x0) / size), 1);
	for (int j = 0; j < rows; ++j)
		for (int i = j & 1; i < n; i += 2)
			pad(b, c, at, x0 + size * static_cast<float>(i), x0 + size * static_cast<float>(i + 1), v + size * static_cast<float>(j), v + size * static_cast<float>(j + 1), ink, 0.035f);
}
// Writing on a flank, read from left to right on both.
void flankWords(Builder &b, const Car &c, float x, float z, float w, float h, const char *text, Tint ink)
{
	b.use(ink);
	const float y = c.on(Flank, x, z).y + 0.06f;
	writing(b, { x, y, z }, kOnLeft, kUp, w, h, text);
	writing(b, { x, -y, z }, kFore, kUp, w, h, text);
}
enum Firm { Dove, Rusty, Night }; // white lids and doors; the same worn, under a yellow roof; black ones with large signs
void taxi(Builder &b, Crush how, Firm firm)
{
	const Tint white = { 0.70f, 0.735f, 0.735f, 0.35f }, dirty = { 0.68f, 0.67f, 0.62f, 0.45f, 0.0f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f }, black = { 0.085f, 0.085f, 0.08f, 0.14f };
	const Tint yellow = firm == Dove ? Tint{ 0.66f, 0.50f, 0.055f, 0.32f } : Tint{ 0.70f, 0.50f, 0.05f, 0.35f, 0.0f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.30f };
	const float o = firm == Dove ? 0.95f : 0.0f;
	Car c;
	c.joint = firm == Dove ? "TAXICAB" : "TAXI YELLOW";
	c.nose = 13.45f + o; c.tail = -13.5f; c.half = 5.1f; c.sill = 1.35f;
	c.front = 8.8f + o; c.rear = -7.8f; c.wheel = 2.0f; c.tyre = 1.55f;
	c.top = { { 13.45f + o, 5.1f }, { 12.3f + o, 5.45f }, { 9.0f + o, 5.8f }, { 5.2f + o, 6.15f }, { -7.6f, 6.3f }, { -11.6f, 5.85f }, { -12.8f, 5.5f }, { -13.5f, 5.0f } };
	c.drop = 0.95f;
	c.noseBow = 0.9f; c.noseIn = 0.06f; c.tailBow = 0.7f; c.tailIn = 0.05f;
	c.brow = { { 1.8f, 0.5f }, { 2.3f, 0.0f }, { 3.4f, 0.1f }, { 3.7f, 0.5f }, { 5.1f, 1.0f } };
	c.stern = { { 1.8f, 0.5f }, { 2.3f, 0.0f }, { 3.4f, 0.1f }, { 3.7f, 0.4f }, { 5.0f, 0.8f } };
	c.strip = 2.35f;
	c.doors = { 5.3f + o, -0.6f, -5.4f };
	c.screen0 = 5.6f + o; c.screen1 = 1.7f + o * 0.9f; c.back1 = -4.9f; c.back0 = -8.0f;
	c.roof = 8.3f; c.crown = 0.22f;
	c.last0 = -6.0f; c.last1 = -3.9f;
	c.posts = { { -0.6f, 0.36f } };
	c.painted(yellow);
	const Tint field = firm == Night ? black : firm == Rusty ? dirty : white;
	c.lids = c.boot = c.doorPaint = field;
	if (firm == Dove)
		c.roofing = field;
	if (how != Sound)
	{
		c.lids = c.noseHit() ? scorched(field) : field;
		c.boot = c.tailHit() ? scorched(field) : field;
		c.roofing = scorched(field);
	}
	c.line = firm == Night ? black : shaded(field, 0.55f);
	c.low = shaded(yellow, 0.5f);
	c.hub = firm == Dove ? Tint{ 0.34f, 0.36f, 0.35f, 0.4f, 0.3f } : firm == Night ? Tint{ 0.34f, 0.44f, 0.38f, 0.35f, 0.3f } : Tint{ 0.64f, 0.60f, 0.62f, 0.35f, 0.3f };
	body(b, c, how);
	bumper(b, c, Nose, 1.85f, 3.4f, 0.28f, 1.9f, kTrim, yellow, yellow);
	bumper(b, c, Tail, 1.9f, 3.4f, 0.28f, 2.4f, kTrim, yellow, yellow);
	pad(b, c, Nose, 0.0f, 2.4f, 3.65f, 4.6f, kTrim, 0.06f, 3);
	for (int i = 0; i < 3; ++i)
		pad(b, c, Nose, 0.0f, 2.3f, 3.80f + 0.28f * static_cast<float>(i), 3.88f + 0.28f * static_cast<float>(i), kSteel, 0.11f, 3);
	pad(b, c, Nose, 2.5f, 4.55f, 3.6f, 4.65f, kGunmetal, 0.06f, 2);
	headlamp(b, c, 2.65f, 3.95f, 3.72f, 4.55f, 0.13f);
	pad(b, c, Nose, 4.05f, 4.5f, 3.72f, 4.5f, c.noseHit() ? kHollow : kAmber, 0.12f);
	pad(b, c, Flank, c.nose - 1.9f, c.nose - 1.0f, 3.7f, 4.4f, kAmber, 0.08f, 2);
	pad(b, c, Tail, 0.0f, 4.6f, 3.75f, 4.75f, shaded(field, 0.8f), 0.03f, 4);
	taillamp(b, c, 2.3f, 4.5f, 3.8f, 4.7f, 0.12f);
	pad(b, c, Tail, 2.5f, 3.2f, 3.95f, 4.3f, kAmber, 0.16f);
	numberPlate(b, c, Nose, 2.7f, 2.3f, 0.6f, 0.30f, "TFX");
	numberPlate(b, c, Tail, 4.25f, 2.4f, 0.66f, 0.05f, "TFX");
	// What the firm has painted on it.
	const float edge = c.half * c.lid;
	if (firm == Night)
	{
		b.use({ 0.86f, 0.85f, 0.80f, 0.5f });
		const V3 fore = unit(V3{ -4.0f, 0.0f, 0.4f });
		writing(b, c.lifted(Top, 9.0f, 0.0f, 0.04f), kOnFront, fore, 3.9f, 3.9f, "H");
		writing(b, c.lifted(Top, -10.4f, 0.0f, 0.09f), kOnBack, unit(V3{ 4.0f, 0.0f, 0.5f }), 3.2f, 3.2f, "B");
		flankWords(b, c, 0.4f, 3.95f, 8.6f, 2.3f, "HTFB", { 0.86f, 0.85f, 0.80f, 0.5f });
	}
	else
	{
		const Tint ink = { 0.10f, 0.095f, 0.08f, 0.6f };
		chequers(b, c, Top, c.screen0 + 0.8f, c.nose - 1.6f, edge - 0.95f, 0.45f, ink);
		chequers(b, c, Top, c.tail + 1.0f, c.back0 - 0.7f, edge - 0.95f, 0.45f, ink);
		chequers(b, c, Flank, 0.4f, 4.4f, 4.75f, 0.33f, ink);
		chequers(b, c, Flank, 0.4f, 4.4f, 2.62f, 0.33f, ink);
		flankWords(b, c, 2.4f, 4.03f, 4.0f, 1.25f, "TXHB", ink);
		flankWords(b, c, -2.9f, 4.35f, 3.6f, 0.6f, "OFHCTZ", ink);
		flankWords(b, c, -2.9f, 3.6f, 3.4f, 0.6f, "WHTOB", ink);
	}
	b.use({ 0.10f, 0.095f, 0.08f, 0.6f });
	for (float s : { 1.0f, -1.0f }) // the number of the car on its hind wings
		b.stencil({ c.tail + 2.2f, s * (c.on(Flank, c.tail + 2.2f, 4.35f).y + 0.07f), 4.35f }, s > 0.0f ? kOnLeft : kFore, kUp, 0.8f, "08");
	// The sign on the roof.
	const float x = firm == Dove ? 1.0f : -1.2f, w = firm == Dove ? 0.95f : 2.3f, h = firm == Dove ? 0.55f : 1.45f, z = c.roof + c.crown - 0.06f, d = firm == Dove ? 0.35f : 0.85f;
	b.use(firm == Dove ? Tint{ 0.18f, 0.19f, 0.17f, 0.5f } : yellow);
	b.block({ { { x - d, -w, z }, { x + d, -w, z }, { x + d, w, z }, { x - d, w, z } }, { { x - d * 0.45f, -w * 0.94f, z + h }, { x + d * 0.45f, -w * 0.94f, z + h }, { x + d * 0.45f, w * 0.94f, z + h }, { x - d * 0.45f, w * 0.94f, z + h } } });
	for (float s : { 1.0f, -1.0f })
	{
		const V3 right = s > 0.0f ? kOnFront : kOnBack, up = unit(V3{ -s * d * 0.55f, 0.0f, h }), face = unit(cross(right, up)), at = V3{ x + s * d * 0.73f, 0.0f, z + h * 0.5f } + face * 0.02f;
		b.use({ 0.11f, 0.10f, 0.08f, 0.5f });
		b.plaque(at, right, up, w * 1.75f, h * 0.74f, 0.05f);
		b.use({ 0.86f, 0.80f, 0.55f, 0.4f });
		writing(b, at + face * 0.05f, right, up, w * 1.7f, h * 0.7f, "TXHB");
		if (how == Sound)
			shining(b, { 1.0f, 0.86f, 0.45f }, [&] { writing(b, at + face * 0.08f, right, up, w * 1.7f, h * 0.7f, "TXHB"); });
	}
	wheels(b, c);
}

// ---- Others ----

// A tall car for rough roads: green over silver, three windows on a side, rails on its roof.
void offRoader(Builder &b, Crush how)
{
	const Tint teal = { 0.25f, 0.39f, 0.385f, 0.25f, 0.1f }, silver = { 0.50f, 0.52f, 0.52f, 0.35f, 0.2f };
	Car c;
	c.joint = "CVSUV01";
	c.nose = how == Sound ? 12.1f : 11.8f; c.tail = c.nose - 24.2f; c.half = 4.4f; c.sill = 2.1f;
	c.front = 8.2f; c.rear = -7.0f; c.wheel = 2.2f; c.tyre = 1.7f; c.arch = 1.2f;
	c.top = { { 12.1f, 5.75f }, { 11.5f, 6.4f }, { 9.0f, 6.95f }, { 5.4f, 7.3f }, { -11.4f, 7.2f }, { -12.4f, 7.0f } };
	c.drop = 0.7f;
	c.noseBow = 0.8f; c.noseIn = 0.05f; c.tailBow = 0.5f; c.tailIn = 0.04f;
	c.brow = { { 2.3f, 0.5f }, { 2.8f, 0.0f }, { 4.1f, 0.1f }, { 4.4f, 0.4f }, { 5.6f, 0.5f } };
	c.stern = { { 2.3f, 0.4f }, { 2.8f, 0.0f }, { 4.1f, 0.1f }, { 4.4f, 0.35f }, { 7.0f, 0.5f } };
	c.strip = 3.75f;
	c.doors = { 5.2f, -1.8f };
	c.screen0 = 5.6f; c.screen1 = 2.3f; c.back1 = -10.6f; c.back0 = -11.8f;
	c.roof = 9.75f; c.crown = 0.2f; c.above = 0.80f; c.waist = 0.92f;
	c.last0 = -10.5f; c.last1 = -9.6f;
	c.posts = { { -1.9f, 0.7f }, { -5.0f, 0.8f, 0.3f } };
	c.painted(teal);
	if (how != Sound)
	{
		(how == TailFlat ? c.boot : c.lids) = scorched(teal);
		if (how != NoseFlat)
			c.roofing = scorched(teal);
	}
	c.twoTone = true;
	c.sheen = how == Sound ? 1.25f : 1.0f;
	c.lower = c.low = silver;
	c.line = shaded(silver, 0.6f);
	c.hub = { 0.82f, 0.83f, 0.85f, 0.3f, 0.2f };
	if (how == AllFlat)
		c.press = 1.28f;
	if (how == TailFlat)
		c.squeezed = 0.84f;
	body(b, c, how, 1.15f);
	archLips(b, c, silver, 0.55f, 0.32f);
	bumper(b, c, Nose, 2.4f, 4.0f, 0.32f, 1.7f, kTrim, silver, kTrim);
	bumper(b, c, Tail, 2.4f, 4.0f, 0.32f, 2.1f, kTrim, silver, kTrim);
	pad(b, c, Nose, 0.0f, 4.0f, 4.45f, 5.6f, kTrim, 0.04f, 4);
	pad(b, c, Nose, 0.0f, 2.2f, 4.5f, 5.55f, kChrome, 0.10f, 2);
	for (int i = 0; i < 2; ++i)
		pad(b, c, Nose, 0.0f, 2.05f, 4.62f + 0.46f * static_cast<float>(i), 4.98f + 0.46f * static_cast<float>(i), kHollow, 0.13f, 2);
	headlamp(b, c, 2.35f, 3.7f, 4.6f, 5.5f, 0.12f);
	pad(b, c, Nose, 3.75f, 4.05f, 4.6f, 5.45f, kAmber, 0.12f);
	pad(b, c, Flank, c.nose - 1.5f, c.nose - 0.8f, 4.6f, 5.4f, kAmber, 0.08f, 2);
	taillamp(b, c, 3.3f, 4.1f, 4.5f, 6.3f, 0.12f);
	pad(b, c, Tail, 3.35f, 4.05f, 5.0f, 5.35f, kNumberPlate, 0.16f);
	pad(b, c, Tail, 0.0f, 3.0f, 4.55f, 4.67f, shaded(teal, 0.3f), 0.03f, 3);
	numberPlate(b, c, Nose, 3.2f, 2.0f, 0.55f, 0.33f, "WFB");
	numberPlate(b, c, Tail, 5.3f, 2.1f, 0.65f, 0.05f, "WFB");
	b.use(kGunmetal, true); // rails, their feet
	b.box(-8.6f, 0.6f, 2.75f, 2.95f, 10.0f, 10.15f, 0.04f);
	for (float x : { -8.4f, -4.0f, 0.4f })
		b.box(x - 0.2f, x + 0.2f, 2.75f, 2.95f, 9.65f, 10.05f);
	const V3 cap = c.lifted(Flank, -9.2f, 5.8f, 0.0f);
	b.use(shaded(teal, 0.6f)); // the filler's lid
	b.turned(cap - kLeft * 0.1f, cap + kLeft * 0.05f, { { 0.0f, 0.45f }, { 1.0f, 0.42f } }, 10);
	wheels(b, c);
}

// A tiny car for two, silver, as high as it is short.
void micro(Builder &b)
{
	const Tint silver = { 0.56f, 0.585f, 0.60f, 0.22f, 0.2f }, pale = { 0.70f, 0.72f, 0.735f, 0.22f, 0.15f };
	Car c;
	c.nose = 6.8f; c.tail = -6.8f; c.half = 4.6f; c.sill = 1.2f;
	c.front = 3.7f; c.rear = -4.65f; c.wheel = 1.65f; c.tyre = 1.5f; c.arch = 1.16f;
	c.top = { { 6.8f, 3.5f }, { 6.4f, 4.3f }, { 5.6f, 4.95f }, { 4.6f, 5.3f }, { -6.0f, 5.45f }, { -6.8f, 5.1f } };
	c.drop = 0.7f;
	c.noseBow = 1.3f; c.noseIn = 0.10f; c.tailBow = 0.8f; c.tailIn = 0.08f;
	c.brow = { { 1.4f, 0.5f }, { 2.0f, 0.05f }, { 2.9f, 0.0f }, { 3.4f, 0.2f } };
	c.stern = { { 1.4f, 0.5f }, { 2.0f, 0.0f }, { 3.2f, 0.0f }, { 5.0f, 0.35f } };
	c.strip = 2.5f;
	c.doors = { 3.6f, -0.3f };
	c.screen0 = 5.3f; c.screen1 = 2.3f; c.back1 = -5.4f; c.back0 = -6.4f;
	c.roof = 8.35f; c.crown = 0.25f; c.above = 0.76f; c.waist = 0.92f;
	c.last0 = -4.9f; c.last1 = -4.3f;
	c.posts = { { 0.4f, 0.34f }, { -2.6f, 0.85f, 1.1f } };
	c.painted(silver);
	c.roofing = pale;
	c.line = shaded(silver, 0.8f);
	c.rim = Fan;
	c.seams = false;
	body(b, c, Sound, 1.1f);
	archLips(b, c, shaded(silver, 0.9f), 0.25f, 0.14f);
	pad(b, c, Nose, 0.0f, 3.4f, 1.55f, 2.1f, kHollow, 0.05f, 4);
	pad(b, c, Nose, 0.0f, 1.7f, 2.85f, 3.35f, kGunmetal, 0.06f, 3);
	for (float z : { 2.96f, 3.18f })
		pad(b, c, Nose, 0.0f, 1.6f, z, z + 0.07f, kChrome, 0.12f, 3);
	const std::array<P2, 4> eye = { { { 2.3f, 2.75f }, { 4.1f, 3.0f }, { 3.9f, 3.45f }, { 2.4f, 3.3f } } };
	pad(b, c, Nose, eye, kGunmetal, 0.05f, 3);
	headlamp(b, c, 2.5f, 3.75f, 2.95f, 3.3f, 0.12f);
	pad(b, c, Flank, 5.0f, 6.0f, 3.1f, 3.8f, kHeadlamp, 0.08f, 2);
	roundLamp(b, c, Nose, 3.6f, 1.85f, 0.24f, kTrim, kHeadlamp, 0.1f, false);
	taillamp(b, c, 3.35f, 4.15f, 2.7f, 4.5f, 0.12f);
	pad(b, c, Tail, 3.45f, 4.05f, 3.35f, 3.7f, kNumberPlate, 0.16f);
	pad(b, c, Tail, 0.0f, 3.4f, 1.5f, 2.0f, kTrim, 0.06f, 3);
	numberPlate(b, c, Nose, 2.45f, 2.0f, 0.5f, 0.06f, "OTZ");
	numberPlate(b, c, Tail, 3.7f, 2.5f, 0.65f, 0.05f, "OTZ");
	pad(b, c, Tail, 0.0f, 0.5f, 3.0f, 3.12f, kTrim, 0.1f);
	wheels(b, c);
}

// Put together from four others: no bonnet, a roof of corrugated iron, a red door; what it carries lies where the boot was.
void scrapCar(Builder &b)
{
	const Tint ash = { 0.50f, 0.55f, 0.51f, 0.6f, 0.0f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.42f }, coal = { 0.10f, 0.105f, 0.105f, 0.6f, 0.0f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.38f }, lead = { 0.25f, 0.27f, 0.275f, 0.6f, 0.0f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.40f }, scarlet = { 0.60f, 0.075f, 0.055f, 0.5f, 0.0f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.36f };
	Car c;
	c.nose = 13.9f; c.tail = -13.3f; c.half = 5.35f; c.sill = 1.4f;
	c.front = 8.7f; c.rear = -7.3f; c.wheel = 2.1f; c.tyre = 1.6f;
	c.top = { { 13.9f, 4.5f }, { 12.9f, 4.9f }, { 9.5f, 5.6f }, { 5.1f, 6.1f }, { -8.8f, 6.35f }, { -12.0f, 6.1f }, { -13.3f, 5.5f } };
	c.drop = 1.0f;
	c.noseBow = 1.7f; c.noseIn = 0.12f;
	c.brow = { { 1.7f, 0.55f }, { 2.2f, 0.05f }, { 3.1f, 0.0f }, { 3.4f, 0.4f }, { 4.4f, 0.7f }, { 4.8f, 1.1f } };
	c.stern = { { 1.8f, 0.6f }, { 2.4f, 0.05f }, { 3.4f, 0.0f }, { 3.7f, 0.3f }, { 5.4f, 0.45f }, { 5.8f, 0.8f } };
	c.strip = 3.2f;
	c.doors = { 5.0f, -1.0f, -5.4f };
	c.screen0 = 5.4f; c.screen1 = 2.4f; c.back1 = -5.4f; c.back0 = -8.9f;
	c.roof = 8.1f; c.crown = 0.1f; c.above = 0.76f;
	c.last0 = -6.8f; c.last1 = -4.4f;
	c.posts = { { -1.0f, 0.4f } };
	c.painted(ash);
	c.doorPaint = coal;
	c.boot = lead;
	c.line = shaded(lead, 0.7f);
	c.rim = Slots;
	c.hub = { 0.50f, 0.52f, 0.56f, 0.5f, 0.3f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.35f };
	c.openNose = c.openTail = true;
	body(b, c, Sound);
	archLips(b, c, shaded(lead, 0.9f), 0.25f, 0.12f);
	// The driver's door, from another car.
	pad(b, c, Flank, -0.9f, 4.9f, 1.95f, 5.0f, scarlet, 0.05f, 3, 3);
	pad(b, c, Flank, -0.8f, 0.2f, 4.45f, 4.7f, kTrim, 0.16f);
	pad(b, c, Flank, -13.0f, -9.8f, 2.6f, 5.2f, lead, 0.04f, 3, 2);
	b.use(scarlet, true); // its window's frame
	{
		const float y0 = c.half * c.waist + 0.10f, y1 = c.half * c.above + 0.12f;
		b.rod({ -0.75f, y0, 5.75f }, { -0.75f, y1, 7.95f }, 0.13f, 4);
		b.rod({ -0.75f, y1, 7.95f }, { 1.4f, y1, 7.95f }, 0.13f, 4);
		b.rod({ 1.4f, y1, 7.95f }, { 3.9f, y0, 5.75f }, 0.13f, 4);
	}
	// The roof: sheets of iron nailed on, longer than it.
	const Tint tin = { 0.52f, 0.52f, 0.49f, 0.55f, 0.25f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f };
	b.use(tin);
	{
		Rows g(2u);
		for (int i = 0; i <= 26; ++i)
		{
			const float y = -4.2f + 8.4f * static_cast<float>(i) / 26.0f, z = 8.36f + ((i & 1) ? 0.18f : 0.0f) - 0.012f * y * y;
			g[0].push_back({ -5.75f, y, z });
			g[1].push_back({ 3.0f, y, z - 0.06f });
		}
		shell(b, g, { tin }, [](int, int) { return 0; }, { 0.0f, 0.0f, 0.0f }, 0.3f, false);
		b.use(shaded(tin, 0.5f)); // its edges
		b.box(2.85f, 3.0f, -4.2f, 4.2f, 7.95f, 8.32f);
		b.box(-5.75f, -5.6f, -4.2f, 4.2f, 8.0f, 8.36f);
		b.use(shaded(tin, 0.5f), true);
		b.box(-5.75f, 3.0f, 4.05f, 4.2f, 7.9f, 8.3f);
	}
	engine(b, 6.0f, 12.0f, 4.0f, 5.3f);
	// What it carries: tubs and bottles wired together.
	b.use({ 0.30f, 0.30f, 0.26f, 0.8f });
	b.box(-12.0f, -9.2f, -3.9f, 3.9f, 5.0f, 5.3f);
	const Tint tubs[3] = { { 0.40f, 0.38f, 0.30f, 0.6f, 0.0f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f }, { 0.42f, 0.12f, 0.07f, 0.5f }, { 0.20f, 0.26f, 0.21f, 0.6f } };
	for (int i = 0; i < 6; ++i)
	{
		const float y = -3.2f + 1.28f * static_cast<float>(i);
		b.use(tubs[i % 3]);
		b.turned({ -11.7f, y, 5.75f }, { -9.4f, y, 5.8f }, { { 0.0f, 0.45f }, { 0.05f, 0.56f }, { 0.95f, 0.56f }, { 1.0f, 0.45f } }, 8);
	}
	b.use({ 0.62f, 0.10f, 0.07f, 0.6f });
	b.rod({ -10.4f, -3.4f, 6.4f }, { -10.7f, 3.4f, 6.45f }, 0.08f, 4);
	b.use({ 0.70f, 0.58f, 0.16f, 0.6f });
	b.rod({ -11.2f, -3.2f, 6.4f }, { -10.2f, 3.3f, 6.45f }, 0.08f, 4);
	// Tread plate for bumpers; one eye redder than the other.
	const Tint tread = { 0.33f, 0.40f, 0.38f, 0.5f, 0.35f, Deck };
	bumper(b, c, Nose, 1.5f, 3.35f, 0.32f, 2.0f, tread, tread, tread);
	bumper(b, c, Tail, 1.5f, 3.4f, 0.32f, 2.4f, tread, tread, tread);
	pad(b, c, Nose, 0.0f, 4.5f, 3.45f, 4.45f, kTrim, 0.04f, 5);
	pad(b, c, Nose, 0.0f, 1.9f, 3.4f, 4.6f, kChrome, 0.14f, 3);
	for (int i = 0; i < 5; ++i)
		pad(b, c, Nose, 0.08f + 0.36f * static_cast<float>(i), 0.30f + 0.36f * static_cast<float>(i), 3.5f, 4.5f, kHollow, 0.18f);
	for (float y : { 2.65f, 3.75f })
		roundLamp(b, c, Nose, y, 3.95f, 0.42f, { 0.42f, 0.20f, 0.16f, 0.5f }, { 0.62f, 0.50f, 0.52f, 0.12f }, 0.18f);
	pad(b, c, Tail, 0.0f, 4.7f, 3.75f, 5.2f, coal, 0.03f, 4);
	taillamp(b, c, 3.2f, 4.6f, 3.9f, 5.0f, 0.12f);
	numberPlate(b, c, Tail, 4.4f, 2.4f, 0.6f, 0.05f, "BZX", { 0.62f, 0.55f, 0.36f, 0.6f });
	const V3 slope = unit(V3{ c.screen1 - c.screen0, 0.0f, c.roof - 6.1f }), face = unit(cross(kOnFront, slope)), at = V3{ c.screen0, 0.0f, 6.1f } + slope * 1.8f + face * 0.12f;
	b.use({ 0.66f, 0.68f, 0.68f, 0.3f });
	for (int i = 0; i < 7; ++i) // the cracked screen
	{
		const float a = 0.8976f * static_cast<float>(i), l = 0.8f + 0.35f * static_cast<float>(i % 3);
		b.rod(at + kLeft * 1.9f, at + kLeft * (1.9f + l * std::cos(a)) + slope * (l * std::sin(a) * 0.9f), 0.035f, 3);
	}
	wheels(b, c);
}

// ---- Vans ----

// A section across a box with round upper corners, its roof a little arched.
Ring arched(float x, float y, float z0, float z1, float r)
{
	return { { x, -y, z0 }, { x, y, z0 }, { x, y, z1 - r }, { x, y - r * 0.2f, z1 - r * 0.43f }, { x, y - r * 0.71f, z1 - r * 0.04f }, { x, y * 0.5f, z1 + 0.12f }, { x, 0.0f, z1 + 0.17f }, { x, -y * 0.5f, z1 + 0.12f }, { x, -y + r * 0.71f, z1 - r * 0.04f }, { x, -y + r * 0.2f, z1 - r * 0.43f }, { x, -y, z1 - r } };
}
// A van with a box for a body and a stub of a bonnet. Its colour, what it says on its side.
enum Trade { Seal, Watch, Raid };
void stepVan(Builder &b, Trade trade)
{
	b.metre = 0.32f;
	const Tint paint = trade == Seal ? Tint{ 0.56f, 0.515f, 0.475f, 0.45f } : trade == Watch ? Tint{ 0.66f, 0.70f, 0.67f, 0.4f } : Tint{ 0.10f, 0.073f, 0.105f, 0.14f }, top = trade == Seal ? Tint{ 0.72f, 0.69f, 0.66f, 0.5f } : trade == Watch ? Tint{ 0.72f, 0.77f, 0.74f, 0.45f } : Tint{ 0.11f, 0.08f, 0.115f, 0.14f }, line = shaded(paint, trade == Raid ? 2.0f : 0.55f);
	const Tint sky = trade == Raid ? Tint{ 0.52f, 0.62f, 0.66f, 0.06f } : kHighGlass, below = trade == Raid ? Tint{ 0.30f, 0.38f, 0.42f, 0.06f } : kLowGlass;
	const float w = 4.55f, front = 7.4f, rear = -8.2f, r = 1.85f, arch = 2.25f, roof = 12.55f, tail = -12.0f;
	b.on("BODY", trade == Raid ? "BOX01" : "CBEUROVAN1");
	b.use(kTrim); // the frame
	b.box(tail + 0.5f, 9.6f, -2.9f, 2.9f, 1.3f, 3.0f);
	// The box: its corners round, the roof a little arched.
	b.use(paint);
	b.skin({ arched(tail, w - 0.25f, 3.0f, roof - 0.25f, 0.7f), arched(tail + 0.3f, w, 3.0f, roof, 0.7f), arched(3.6f, w, 3.0f, roof, 0.7f), arched(4.4f, w - 0.12f, 6.6f, roof - 0.05f, 0.7f), arched(4.75f, w - 0.4f, 7.5f, roof - 0.35f, 0.7f) }, true, true, 0.7f);
	b.use(top);
	b.box(tail + 0.5f, 3.9f, -w + 0.75f, w - 0.75f, roof - 0.1f, roof + 0.2f, 0.12f);
	b.use(paint, true);
	{ // its flanks down to the sills, round the wheels
		Line side = { { tail, 2.0f }, { rear - arch, 2.0f } };
		Builder::arc(side, rear, r, arch, 176.0f, 4.0f, 8);
		side.push_back({ rear + arch, 1.55f });
		side.push_back({ 4.6f, 1.55f });
		side.push_back({ 5.1f, 1.7f });
		Builder::arc(side, front, r, arch, 174.0f, 4.0f, 8);
		for (P2 p : { P2{ 10.4f, 2.0f }, P2{ 10.65f, 2.4f }, P2{ 10.65f, 6.2f }, P2{ 10.35f, 6.9f }, P2{ 6.0f, 8.15f }, P2{ 4.2f, 8.4f }, P2{ tail, 8.4f } })
			side.push_back(p);
		b.slab(side, w - 1.0f, w, 0.14f);
	}
	b.use(paint); // the bonnet, falling forward
	{
		auto rib = [&](float x, float z, float y) { return Ring{ { x, -y, 2.2f }, { x, y, 2.2f }, { x, y, z - 0.45f }, { x, y - 0.25f, z - 0.1f }, { x, y - 0.9f, z + 0.06f }, { x, 0.0f, z + 0.16f }, { x, -y + 0.9f, z + 0.06f }, { x, -y + 0.25f, z - 0.1f }, { x, -y, z - 0.45f } }; };
		b.skin({ rib(4.0f, 8.6f, w - 0.9f), rib(9.6f, 7.25f, w - 0.9f), rib(10.5f, 6.75f, w - 0.9f), rib(10.75f, 6.25f, w - 0.95f) }, false, true, 0.7f);
	}
	b.use(kHollow);
	for (float x : { front, rear })
		b.box(x - arch * 0.95f, x + arch * 0.95f, -w + 1.05f, w - 1.05f, 1.7f, r + arch * 0.95f);
	// Its face.
	b.use(kTrim);
	b.plaque({ 10.75f, 0.0f, 4.7f }, kOnFront, kUp, 6.6f, 1.6f, 0.05f, 0.02f);
	b.use(trade == Raid ? kGunmetal : kSteel);
	for (int i = 0; i < 4; ++i)
		b.plaque({ 10.8f, 0.0f, 4.15f + 0.36f * static_cast<float>(i) }, kOnFront, kUp, 4.4f, 0.13f, 0.08f);
	b.use(kGunmetal, true);
	b.plaque({ 10.78f, 3.05f, 4.7f }, kOnFront, kUp, 1.35f, 1.35f, 0.1f, 0.04f);
	b.use(kHeadlamp, true);
	b.plaque({ 10.88f, 3.05f, 4.7f }, kOnFront, kUp, around(0.0f, 0.0f, 0.52f, 10), 0.1f, 0.04f);
	shining(b, kBeam, [&] { b.plaque({ 10.99f, 3.05f, 4.7f }, kOnFront, kUp, around(0.0f, 0.0f, 0.48f, 8), 0.02f); });
	b.use(kAmber, true);
	b.plaque({ 9.7f, w, 5.1f }, kOnLeft, kUp, 0.8f, 0.45f, 0.1f, 0.03f);
	b.use(kTrim); // bumpers
	b.plate({ { 9.9f, -4.6f }, { 11.0f, -4.35f }, { 11.4f, -2.8f }, { 11.4f, 2.8f }, { 11.0f, 4.35f }, { 9.9f, 4.6f } }, 2.35f, 3.45f, 0.15f);
	b.box(-12.5f, -11.6f, -4.5f, 4.5f, 1.8f, 2.7f, 0.12f);
	b.use(kNumberPlate);
	b.plaque({ 11.4f, 0.0f, 2.9f }, kOnFront, kUp, 2.0f, 0.55f, 0.05f);
	b.plaque({ tail, 0.0f, 3.5f }, kOnBack, kUp, 2.0f, 0.55f, 0.1f);
	b.use(kTrim);
	writing(b, { 11.45f, 0.0f, 2.9f }, kOnFront, kUp, 1.9f, 0.5f, "TZB");
	writing(b, { tail - 0.1f, 0.0f, 3.5f }, kOnBack, kUp, 1.9f, 0.5f, "TZB");
	// Windows: the screen in two panes, a sliding door on each side.
	const V3 slope = { -0.85f, 0.0f, 3.3f }, lay = unit(cross(kOnFront, slope)), mid = { 4.92f, 0.0f, 10.05f };
	b.use(kTrim);
	b.block({ { { 5.35f, -w + 0.35f, 8.3f }, { 5.35f, w - 0.35f, 8.3f }, { 4.3f, w - 0.35f, 8.3f }, { 4.3f, -w + 0.35f, 8.3f } }, { { 4.5f, -w + 0.55f, 11.9f }, { 4.5f, w - 0.55f, 11.9f }, { 4.0f, w - 0.55f, 11.9f }, { 4.0f, -w + 0.55f, 11.9f } } });
	b.use(below, true);
	b.plaque(mid + lay * 0.03f + kLeft * 1.93f - unit(slope) * 0.72f, kOnFront, slope, 3.6f, 1.4f, 0.05f);
	b.use(sky, true);
	b.plaque(mid + lay * 0.03f + kLeft * 1.93f + unit(slope) * 0.70f, kOnFront, slope, 3.6f, 1.44f, 0.05f);
	b.use(kTrim);
	for (float y : { 0.4f, -2.9f })
		b.rod(mid + lay * 0.13f + kLeft * y - unit(slope) * 1.6f, mid + lay * 0.13f + kLeft * (y + 1.6f) - unit(slope) * 0.7f, 0.06f, 4);
	b.use(line, true); // the doors' seams
	for (float x : { 4.1f, 0.5f })
		b.plaque({ x, w, 7.0f }, kOnLeft, kUp, 0.12f, 9.8f, 0.03f);
	b.use(kTrim, true);
	b.plaque({ 2.4f, w, 9.7f }, kOnLeft, kUp, 3.0f, 3.5f, 0.06f, 0.02f);
	b.use(below, true);
	b.plaque({ 2.4f, w + 0.06f, 8.95f }, kOnLeft, kUp, 2.7f, 1.7f, 0.04f);
	b.use(sky, true);
	b.plaque({ 2.4f, w + 0.06f, 10.55f }, kOnLeft, kUp, 2.7f, 1.45f, 0.04f);
	b.use(kTrim, true);
	b.plaque({ 1.0f, w, 6.6f }, kOnLeft, kUp, 0.35f, 0.9f, 0.14f, 0.04f);
	b.rod({ 5.0f, w - 0.1f, 8.6f }, { 5.7f, w + 0.75f, 9.0f }, 0.09f, 4); // mirrors
	b.rod({ 4.9f, w - 0.1f, 10.8f }, { 5.7f, w + 0.75f, 10.4f }, 0.09f, 4);
	b.box(5.55f, 5.85f, w + 0.45f, w + 1.15f, 8.9f, 10.5f, 0.1f);
	b.use(line, true); // seams and rubbing strips along the box
	for (float z : { 11.6f, 6.7f, 5.6f, 4.3f })
		b.box(tail + 0.1f, 0.2f, w - 0.05f, w + 0.07f, z - 0.07f, z + 0.07f);
	b.use(kTailRed, true);
	b.plaque({ -10.6f, w, 4.95f }, kOnLeft, kUp, 0.7f, 0.4f, 0.1f, 0.03f);
	b.use(shaded(paint, trade == Raid ? 1.35f : 0.82f)); // the rear: a rolling door, its handle, lamps above and below
	b.plaque({ tail, 0.0f, 7.4f }, kOnBack, kUp, 7.0f, 7.2f, 0.06f);
	b.use(line);
	for (int i = 0; i < 5; ++i)
		b.plaque({ tail - 0.06f, 0.0f, 4.9f + 1.25f * static_cast<float>(i) }, kOnBack, kUp, 7.0f, 0.12f, 0.03f);
	b.use(kSteel);
	b.plaque({ tail - 0.06f, 0.0f, 4.35f }, kOnBack, kUp, 1.3f, 0.3f, 0.15f, 0.05f);
	b.use(kTailRed, true);
	b.plaque({ tail, 3.95f, 4.1f }, kOnBack, kUp, 0.6f, 1.2f, 0.12f, 0.04f);
	b.plaque({ tail + 0.05f, 3.6f, 11.6f }, kOnBack, kUp, 0.7f, 0.3f, 0.15f, 0.04f);
	shining(b, kRear, [&] { b.plaque({ tail - 0.13f, 3.95f, 4.1f }, kOnBack, kUp, 0.5f, 1.1f, 0.02f); });
	auto round = [&](V3 at, V3 right, float size) { // a laughing sun over two hands: the baker's mark
		const V3 out = unit(cross(right, kUp));
		b.use(kTrim);
		b.plaque(at, right, kUp, around(0.0f, 0.0f, size, 20), 0.04f);
		b.use({ 0.78f, 0.74f, 0.05f, 0.5f });
		b.plaque(at + out * 0.04f, right, kUp, around(0.0f, 0.0f, size * 0.93f, 20), 0.03f);
		b.use({ 0.20f, 0.47f, 0.64f, 0.5f });
		for (float s : { 1.0f, -1.0f })
			b.plaque(at + out * 0.07f + right * (s * size * 0.52f) - kUp * (size * 0.30f), right, unit(kUp + right * (s * 0.35f)), size * 0.55f, size * 0.95f, 0.03f);
		b.use({ 0.86f, 0.87f, 0.85f, 0.5f });
		b.plaque(at + out * 0.10f + kUp * (size * 0.16f), right, kUp, { { -size * 1.0f, size * 0.15f }, { -size * 0.45f, -size * 0.32f }, { size * 0.45f, -size * 0.32f }, { size * 1.0f, size * 0.15f }, { size * 0.45f, size * 0.36f }, { -size * 0.45f, size * 0.36f } }, 0.03f);
		b.use(kTrim);
		b.plaque(at + out * 0.13f + kUp * (size * 0.20f), right, kUp, around(0.0f, 0.0f, size * 0.24f, 12), 0.03f);
	};
	if (trade == Seal)
	{
		round({ -4.6f, w + 0.07f, 9.0f }, kOnLeft, 2.65f);
		round({ -4.6f, -w - 0.07f, 9.0f }, kFore, 2.65f);
		round({ tail - 0.1f, 0.0f, 8.3f }, kOnBack, 1.9f);
	}
	if (trade == Watch)
	{
		b.use({ 0.09f, 0.10f, 0.105f, 0.5f });
		writing(b, { -5.2f, w + 0.02f, 9.0f }, kOnLeft, kUp, 11.0f, 2.3f, "BHZTC");
		writing(b, { -5.2f, -w - 0.02f, 9.0f }, kFore, kUp, 11.0f, 2.3f, "BHZTC");
		b.use({ 0.10f, 0.20f, 0.36f, 0.4f }, true);
		b.box(tail + 0.1f, 0.35f, w - 0.05f, w + 0.09f, 5.75f, 6.4f);
	}
	if (trade == Raid) // a bar of lights over the screen: red on the right, blue on the left, on joints of their own
	{
		b.use(kGunmetal);
		b.box(3.7f, 4.8f, -3.6f, 3.6f, roof + 0.05f, roof + 0.3f, 0.06f);
		b.use({ 0.30f, 0.27f, 0.32f, 0.4f }, true);
		b.starOn({ -5.2f, w + 0.02f, 9.0f }, kOnLeft, kUp, 1.5f, 0.05f);
		const struct { const char *name; const char *joint; float y0, y1; Tint glass; V3 glow; } side[2] = { { "RED", "LIGHT RED", -3.5f, -0.2f, { 0.75f, 0.06f, 0.05f, 0.12f }, { 1.0f, 0.16f, 0.10f } }, { "BLUE", "LIGHT BLUE", 0.2f, 3.5f, { 0.10f, 0.42f, 0.80f, 0.12f }, { 0.15f, 0.45f, 1.0f } } };
		for (const auto &s : side)
		{
			b.on(s.name, s.joint);
			for (int i = 0; i < 3; ++i)
			{
				const float y = s.y0 + (s.y1 - s.y0) * static_cast<float>(i) / 3.0f, step = (s.y1 - s.y0) / 3.0f;
				b.use(i == 1 ? kHeadlamp : s.glass);
				b.box(3.8f, 4.7f, y + 0.04f, y + step - 0.04f, roof + 0.3f, roof + 0.85f, 0.12f);
				if (i != 1)
					shining(b, s.glow, [&] { b.box(3.75f, 4.75f, y + 0.02f, y + step - 0.02f, roof + 0.36f, roof + 0.88f, 0.12f); });
			}
		}
		b.on("BODY", "BOX01");
	}
	b.stamps = { { b.part, { front, w - 0.75f, r } }, { b.part, { rear, w - 0.75f, r } }, { b.part, { front, -w + 0.75f, r }, true }, { b.part, { rear, -w + 0.75f, r }, true } };
	wheel(b, {}, r, 1.4f, Slots, { 0.74f, 0.73f, 0.68f, 0.4f, 0.2f });
	b.use(kTrim);
}

// ---- Buses and engines ----

// A pane in its frame, the sky in its upper half; or what is left of it.
void pane(Builder &b, V3 at, V3 right, V3 up, float w, float h, bool broken = false, float rim = 0.2f)
{
	const V3 r = unit(right), u = unit(up), out = unit(cross(r, u));
	b.tint = kTrim;
	b.plaque(at, r, u, w, h, 0.06f);
	const float iw = w - rim * 2.0f, ih = h - rim * 2.0f;
	if (broken)
	{
		b.tint = kHollow;
		b.plaque(at + out * 0.06f, r, u, iw, ih, 0.03f);
		const V3 o = at + out * 0.1f, x = r * (iw * 0.5f), y = u * (ih * 0.5f);
		shards(b, o - x - y, o + x - y, o + x + y, o - x + y);
		return;
	}
	b.tint = kLowGlass;
	b.plaque(at + out * 0.06f - u * (ih * 0.22f), r, u, iw, ih * 0.56f, 0.04f);
	b.tint = kHighGlass;
	b.plaque(at + out * 0.06f + u * (ih * 0.28f), r, u, iw, ih * 0.44f, 0.04f);
}
// Soot and torn metal round a hole.
void blasted(Builder &b, V3 at, V3 right, V3 up, float size)
{
	const V3 out = unit(cross(right, up));
	Line rim, hole;
	for (int i = 0; i < 11; ++i)
	{
		const float a = 0.5712f * static_cast<float>(i), k = 0.72f + 0.28f * std::sin(static_cast<float>(i) * 2.4f + size);
		rim.push_back({ size * k * std::cos(a), size * k * std::sin(a) });
		hole.push_back({ size * 0.74f * k * std::cos(a), size * 0.74f * k * std::sin(a) });
	}
	b.tint = { 0.30f, 0.28f, 0.26f, 0.5f, 0.3f };
	b.plaque(at, right, up, rim, 0.07f);
	b.tint = kHollow;
	b.plaque(at + out * 0.07f, right, up, hole, 0.03f);
	b.smokes(at, size * 3.2f);
}
struct Axle { float x, y; };
void axles(Builder &b, const std::vector<Axle> &at, float r, float width, Rim rim, Tint hub)
{
	b.stamps.clear();
	for (const Axle &a : at)
		for (float s : { 1.0f, -1.0f })
			b.stamps.push_back({ b.part, { a.x, s * a.y, r }, s < 0.0f });
	wheel(b, {}, r, width, rim, hub);
	b.stamps = { { b.part } };
}
// A plate over the wheels: its foot at z0, cut round them, up to z1.
Line skirt(float x0, float x1, float z0, float z1, const std::vector<float> &at, float r, float arch)
{
	Line side = { { x0, z0 } };
	const float a = std::asin(std::clamp((z0 - r) / arch, -1.0f, 1.0f)) * 57.29578f;
	for (float x : at)
		Builder::arc(side, x, r, arch, 180.0f - a, a, 9);
	side.push_back({ x1, z0 });
	side.push_back({ x1, z1 });
	side.push_back({ x0, z1 });
	return side;
}
void squareLamp(Builder &b, V3 at, V3 right, float w, float h, Tint glass, V3 color, bool both = true)
{
	const V3 out = unit(cross(right, kUp));
	b.use(kGunmetal, both);
	b.plaque(at, right, kUp, w + 0.3f, h + 0.3f, 0.12f, 0.04f);
	b.use(glass, both);
	b.plaque(at + out * 0.12f, right, kUp, w, h, 0.1f, 0.04f);
	shining(b, color, [&] { b.plaque(at + out * 0.23f, right, kUp, w * 0.92f, h * 0.92f, 0.02f); });
	b.use(b.tint, both);
}

// Two decks, red all over: the driver in a cabin of his own beside the bonnet, an open platform behind.
void doubleDecker(Builder &b, bool hit)
{
	const Tint red = { 0.62f, 0.150f, 0.095f, 0.145f }, deep = shaded(red, 0.78f), cream = { 0.80f, 0.72f, 0.50f, 0.5f }, gold = { 0.88f, 0.60f, 0.10f, 0.4f }, green = { 0.27f, 0.39f, 0.32f, 0.4f, 0.2f };
	b.metre = 0.32f;
	if (hit) // the one in ruins is drawn smaller, its nose crushed, its corner pushed in
		b.fit = [](V3 p) {
			const float k = std::clamp((p.x - 10.0f) / 14.0f, 0.0f, 1.0f), up = std::clamp(p.z / 9.0f, 0.0f, 1.0f), high = std::clamp((p.z - 20.0f) / 6.0f, 0.0f, 1.0f);
			return V3{ p.x * 0.856f + k * up * 0.6f * std::sin(p.y * 0.9f), p.y * 0.855f + k * 0.5f * std::sin(p.x * 0.8f + p.z) * up, p.z * 0.86f + k * up * (0.6f * std::sin(p.x * 1.5f + p.y * 0.7f) - 0.5f) + high * 0.5f * std::sin(p.x * 0.5f + p.y * 0.4f) };
		};
	const float w = 6.0f, r = 3.75f;
	b.on("BODY", hit ? "CHASSIS" : "CBDBLBUS");
	b.use(kHollow); // the frame and the wells
	b.box(-28.8f, 23.6f, -4.4f, 4.4f, 2.4f, 9.6f);
	b.use(red, true);
	b.slab(skirt(-29.4f, 24.6f, 3.6f, 9.6f, { -19.1f, 16.9f }, r, 4.35f), 4.4f, w, 0.2f);
	b.use(red);
	b.box(-29.4f, 4.0f, -w, w, 9.5f, 17.2f, 0.2f); // the lower deck
	b.box(-29.4f, -28.6f, -4.5f, 4.5f, 3.6f, 9.6f);
	b.box(3.8f, 18.6f, -w, w, 9.4f, 10.1f, 0.1f);
	b.box(3.8f, 18.6f, -w, -0.3f, 10.0f, 17.2f, 0.2f); // the driver's
	b.block({ { { 18.4f, -5.2f, 5.0f }, { 18.4f, 5.2f, 5.0f }, { 18.4f, 5.2f, 9.9f }, { 18.4f, 4.4f, 10.4f }, { 18.4f, -4.4f, 10.4f }, { 18.4f, -5.2f, 9.9f } }, { { 24.6f, -4.9f, 4.2f }, { 24.6f, 4.9f, 4.2f }, { 24.6f, 4.9f, 9.0f }, { 24.6f, 4.0f, 9.5f }, { 24.6f, -4.0f, 9.5f }, { 24.6f, -4.9f, 9.0f } } }); // the bonnet
	b.use(deep);
	b.slab({ { 18.7f, 9.8f }, { 24.4f, 9.0f }, { 24.4f, 9.65f }, { 18.7f, 10.48f } }, -0.14f, 0.14f);
	// The upper deck with its rounded roof.
	auto rib = [&](float x, float y, float z) { return arched(x, y, 17.0f, z, 1.9f); };
	b.use(red);
	b.skin({ rib(-29.6f, w - 0.25f, 25.0f), rib(-29.2f, w, 25.8f), rib(-27.0f, w, 26.7f), rib(-10.0f, w, 26.85f), rib(15.0f, w, 26.8f), rib(18.2f, w, 25.9f), rib(18.9f, w - 0.25f, 25.0f) }, true, true, 0.7f);
	b.use(deep); // seams of the roof
	for (float x : { 12.6f, 9.3f, -17.6f })
		b.beam({ { -4.3f, 26.6f }, { 4.3f, 26.6f }, { 4.3f, 26.84f }, { 3.0f, 27.05f }, { 0.0f, 27.10f }, { -3.0f, 27.05f }, { -4.3f, 26.84f } }, x - 0.12f, x + 0.12f);
	b.use(cream, true); // mouldings under the windows
	for (float z : { 17.05f, 20.7f })
		b.box(-29.3f, 18.6f, w - 0.1f, w + 0.09f, z - 0.1f, z + 0.1f);
	b.box(-29.3f, 3.9f, w - 0.1f, w + 0.09f, 14.6f, 14.8f);
	b.box(-29.3f, 18.4f, w - 0.1f, w + 0.09f, 9.55f, 9.75f);
	const float upper[6][2] = { { 17.4f, 10.2f }, { 9.5f, 2.6f }, { 1.9f, -5.2f }, { -5.9f, -12.8f }, { -13.5f, -20.6f }, { -21.8f, -27.8f } };
	b.use(kTrim, true);
	for (int i = 0; i < 6; ++i)
		pane(b, { (upper[i][0] + upper[i][1]) * 0.5f, w, 22.85f }, kOnLeft, kUp, upper[i][0] - upper[i][1], 3.7f, hit && (i == 0 || i == 3));
	for (int i = 0; i < 3; ++i)
		pane(b, { -0.9f - 7.6f * static_cast<float>(i), w, 12.5f }, kOnLeft, kUp, 6.7f, 3.4f, hit && i == 1);
	b.use(red, true); // vents over some of them
	for (int i = 0; i < 3; ++i)
		b.box(-3.6f - 7.6f * static_cast<float>(i), 1.8f - 7.6f * static_cast<float>(i), w, w + 0.16f, 13.05f, 13.2f);
	b.use(kTrim);
	pane(b, { 12.0f, -w, 13.4f }, kOnLeft * -1.0f, kUp, 11.6f, 6.0f, hit, 0.35f); // his windows
	pane(b, { 18.6f, -3.15f, 13.5f }, kOnFront, kUp, 5.0f, 6.0f, hit, 0.35f);
	pane(b, { 12.0f, -0.3f, 13.4f }, kOnLeft, kUp, 11.0f, 5.4f, false, 0.35f);
	pane(b, { 4.0f, 2.9f, 13.3f }, kOnFront, kUp, 5.2f, 5.4f, false, 0.35f);
	b.use(cream);
	b.box(17.9f, 18.4f, 5.35f, 5.85f, 10.0f, 17.2f, 0.08f);
	b.box(18.55f, 18.72f, -5.95f, -5.7f, 10.2f, 17.0f);
	b.box(18.55f, 18.72f, -0.6f, -0.35f, 10.2f, 17.0f);
	for (float y : { 2.75f, -2.75f })
		pane(b, { 18.9f, y, 22.6f }, kOnFront, kUp, 5.0f, 3.5f, hit && y > 0.0f);
	auto blind = [&](V3 at, V3 right, float wide, float tall, const char *text) { // where it goes
		const V3 out = unit(cross(right, kUp));
		b.use(kTrim);
		b.plaque(at, right, kUp, wide, tall, 0.12f, 0.04f);
		b.use({ 0.86f, 0.78f, 0.48f, 0.4f });
		writing(b, at + out * 0.12f, right, kUp, wide * 0.94f, tall * 0.8f, text);
		shining(b, { 1.0f, 0.88f, 0.55f }, [&] { writing(b, at + out * 0.16f, right, kUp, wide * 0.94f, tall * 0.8f, text); });
	};
	blind({ 18.9f, 0.0f, 18.9f }, kOnFront, 6.4f, 2.0f, "FOHZT");
	blind({ -29.6f, 0.0f, 18.7f }, kOnBack, 5.2f, 2.0f, "TZH");
	// What it is paid for: a strip between the decks. What it belongs to, in gold.
	const Tint paper = { 0.82f, 0.84f, 0.83f, 0.5f }, sky = { 0.10f, 0.36f, 0.72f, 0.5f }, sun = { 0.86f, 0.18f, 0.10f, 0.5f };
	for (float s : { 1.0f, -1.0f })
	{
		const V3 right = s > 0.0f ? kOnLeft : kFore;
		const float y = s * (w + 0.01f);
		b.use(paper);
		b.plaque({ -11.1f, y, 18.85f }, right, kUp, 25.4f, 2.9f, 0.08f);
		b.use(sky);
		writing(b, { -11.1f - right.x * 7.6f, y + s * 0.08f, 18.85f }, right, kUp, 9.0f, 2.3f, "CHXB");
		b.plaque({ -11.1f + right.x * 8.4f, y + s * 0.08f, 18.85f }, right, kUp, { { -4.0f, -1.4f }, { 4.1f, -1.4f }, { 4.1f, -0.2f }, { 3.0f, 0.5f }, { 2.2f, -0.1f }, { 1.2f, 1.1f }, { 0.4f, 0.1f }, { -0.8f, 0.7f }, { -2.0f, -0.5f }, { -3.0f, 0.1f } }, 0.03f);
		b.use(sun);
		b.plaque({ -11.1f, y + s * 0.08f, 18.85f }, right, kUp, 5.6f, 2.5f, 0.03f);
		b.use(paper);
		b.plaque({ -11.1f, y + s * 0.11f, 18.85f }, right, kUp, around(0.0f, 0.0f, 0.95f, 12), 0.03f);
		b.use(gold);
		writing(b, { -0.2f, s * w, 7.9f }, right, kUp, 16.0f, 1.9f, "OFHZTCWXB");
		b.use(kHollow); // the platform behind, its pole, its step
		b.plaque({ -25.9f, y, 10.0f }, right, kUp, 5.0f, 9.4f, 0.03f);
		b.use(cream);
		b.rod({ -24.4f, s * (w + 0.12f), 5.4f }, { -24.4f, s * (w + 0.12f), 14.6f }, 0.12f, 6);
		b.use({ 0.42f, 0.33f, 0.22f, 0.7f });
		b.plaque({ -25.9f, y + s * 0.03f, 6.6f }, right, kUp, 4.0f, 1.0f, 0.08f);
	}
	// Its face: a tall radiator, a lamp on each side.
	b.use(kTrim);
	b.plaque({ 24.6f, 0.0f, 6.6f }, kOnFront, kUp, { { -4.4f, -1.8f }, { 4.4f, -1.8f }, { 4.4f, 1.0f }, { 3.4f, 1.9f }, { -3.4f, 1.9f }, { -4.4f, 1.0f } }, 0.12f, 0.04f);
	b.use(kSteel);
	for (int i = 0; i < 9; ++i)
		b.plaque({ 24.72f, -1.8f + 0.45f * static_cast<float>(i), 6.7f }, kOnFront, kUp, 0.14f, 2.9f, 0.08f);
	b.plaque({ 24.72f, 0.0f, 8.3f }, kOnFront, kUp, 4.2f, 0.25f, 0.1f);
	b.use(kChrome, true);
	b.turned({ 24.3f, 3.5f, 6.4f }, { 24.9f, 3.5f, 6.4f }, { { 0.0f, 0.95f }, { 1.0f, 0.9f }, { 1.0f, 0.75f } }, 12, false);
	b.use(hit ? kHollow : kHeadlamp, true);
	b.turned({ 24.3f, 3.5f, 6.4f }, { 25.0f, 3.5f, 6.4f }, { { 0.5f, 0.76f }, { 0.9f, 0.6f }, { 1.0f, 0.0f } }, 12, false);
	if (!hit)
		shining(b, kBeam, [&] { b.turned({ 24.3f, 3.5f, 6.4f }, { 25.05f, 3.5f, 6.4f }, { { 0.6f, 0.72f }, { 1.0f, 0.0f } }, 10, false); });
	b.use(kTrim);
	b.box(24.0f, 24.95f, -5.6f, 5.6f, 3.7f, 4.5f, 0.12f);
	// Its back.
	pane(b, { -29.4f, 0.0f, 12.6f }, kOnBack, kUp, 8.6f, 4.0f, false, 0.3f);
	for (float y : { 2.75f, -2.75f })
		pane(b, { -29.6f, y, 22.9f }, kOnBack, kUp, 4.8f, 2.8f);
	b.use(deep);
	for (int i = 0; i < 3; ++i)
		b.plaque({ -29.4f, 0.0f, 6.2f + 0.6f * static_cast<float>(i) }, kOnBack, kUp, 4.4f, 0.25f, 0.1f);
	squareLamp(b, { -29.4f, 5.0f, 6.6f }, kOnBack, 0.7f, 1.3f, kTailRed, kRear);
	b.use(kNumberPlate);
	b.plaque({ -29.4f, 0.0f, 4.7f }, kOnBack, kUp, 3.4f, 0.9f, 0.08f);
	b.use(kTrim);
	writing(b, { -29.48f, 0.0f, 4.7f }, kOnBack, kUp, 3.2f, 0.8f, "ZHTO");
	b.use(kTrim, true); // mirrors
	b.rod({ 18.3f, 5.9f, 15.8f }, { 19.2f, 6.9f, 15.4f }, 0.09f, 4);
	b.box(19.05f, 19.3f, 6.3f, 7.2f, 14.2f, 15.7f, 0.06f);
	if (hit)
	{
		b.use(kTrim);
		blasted(b, { 21.6f, 1.2f, 9.95f }, kOnTop, kLeft, 2.6f);
		blasted(b, { 9.0f, w, 7.0f }, kOnLeft, kUp, 1.5f);
		blasted(b, { -9.0f, w, 5.6f }, kOnLeft, kUp, 1.2f);
		blasted(b, { -3.0f, -w, 7.6f }, kFore, kUp, 1.6f);
		blasted(b, { 5.0f, 2.0f, 26.95f }, kOnTop, kLeft, 1.4f);
		b.smokes({ 17.0f, 0.0f, 26.0f }, 9.0f);
		b.smokes({ 22.0f, 3.0f, 8.0f }, 8.0f);
	}
	axles(b, { { 16.9f, 4.95f }, { -19.1f, 4.95f } }, r, 2.0f, Slots, green);
	b.fit = nullptr;
}

// A long coach of silver sheet, its glass black all round, stripes along its side, its number on the roof.
void coach(Builder &b, bool hit)
{
	const Tint silver = { 0.60f, 0.61f, 0.61f, 0.35f, 0.2f }, white = { 0.74f, 0.75f, 0.74f, 0.35f }, black = { 0.055f, 0.058f, 0.06f, 0.14f }, navy = { 0.05f, 0.10f, 0.38f, 0.3f }, blue = { 0.07f, 0.24f, 0.56f, 0.3f }, red = { 0.62f, 0.07f, 0.06f, 0.3f };
	const float w = 7.0f, r = 1.95f;
	const std::vector<float> at = { -16.3f, -11.0f, 19.1f };
	b.metre = 0.32f;
	b.on("BODY", "CHASSIS");
	b.use(kHollow);
	b.box(-26.0f, 25.8f, -5.2f, 5.2f, 1.3f, 5.0f);
	// Its shape: the front laid back.
	auto laid = [](V3 p) { p.x -= std::clamp((p.x - 18.0f) / 7.0f, 0.0f, 1.0f) * std::max(p.z - 5.2f, 0.0f) * 0.20f; return p; };
	auto rib = [&](float x, float y, float z) { Ring g = arched(x, y, 2.6f, z, 1.1f); for (V3 &p : g) p = laid(p); return g; };
	b.use(black);
	b.skin({ rib(-26.9f, w - 0.35f, 13.6f), rib(-26.5f, w, 14.0f), rib(-10.0f, w, 14.15f), rib(17.0f, w, 14.15f), rib(25.6f, w, 14.0f), rib(26.5f, w - 0.3f, 13.7f), rib(26.8f, w - 0.8f, 13.4f) }, true, true, 0.7f);
	b.use(white); // the roof, in four sheets
	const float seam[5] = { 22.6f, 14.0f, -11.4f, -18.3f, -25.6f };
	for (int i = 0; i < 4; ++i)
		b.plate({ { seam[i + 1] + 0.12f, -5.5f }, { seam[i] - 0.12f, -5.5f }, { seam[i] - 0.12f, 5.5f }, { seam[i + 1] + 0.12f, 5.5f } }, 14.1f, 14.42f, 0.05f);
	b.use({ 0.05f, 0.05f, 0.055f, 0.5f });
	b.stencil({ 5.4f, 0.0f, 14.47f }, kOnTop, kLeft, 5.2f, "1973");
	b.use(silver); // a hatch
	b.box(-17.2f, -12.8f, -2.2f, 2.2f, 14.35f, 14.7f, 0.1f);
	b.use(shaded(silver, 0.5f));
	b.frame(-17.6f, -12.4f, -2.6f, 2.6f, 14.42f, 0.3f, 0.12f);
	// Its flanks: windows without posts, silver below, stripes between.
	b.use(silver, true);
	b.slab(skirt(-26.5f, 25.6f, 2.6f, 7.0f, at, r, 2.45f), w - 0.2f, w + 0.10f, 0.04f);
	b.use(white, true);
	b.slab({ { -26.5f, 6.9f }, { 25.2f, 6.9f }, { 24.9f, 8.0f }, { 22.8f, 9.4f }, { -26.5f, 9.4f } }, w - 0.2f, w + 0.10f, 0.04f);
	b.use(navy, true);
	b.plaque({ -3.6f, w + 0.1f, 6.95f }, kOnLeft, kUp, 45.8f, 0.95f, 0.04f);
	b.use(red, true);
	b.plaque({ -6.6f, w + 0.1f, 8.05f }, kOnLeft, kUp, 39.6f, 0.55f, 0.04f);
	b.plaque({ 12.2f, w + 0.1f, 8.35f }, kOnLeft, kUp, { { -1.9f, -0.32f }, { 2.0f, -0.32f }, { 1.4f, 0.62f }, { -1.1f, 0.62f } }, 0.05f);
	b.use(blue, true);
	b.plaque({ 18.4f, w + 0.1f, 7.8f }, kOnLeft, kUp, { { -4.8f, -1.3f }, { 3.8f, -1.3f }, { 3.8f, -0.4f }, { 2.9f, 1.3f }, { -1.8f, 1.3f } }, 0.05f);
	b.use(kTrim, true);
	b.plaque({ -1.3f, w, 11.5f }, kOnLeft, kUp, 47.0f, 4.0f, 0.03f);
	for (int i = 0; i < 7; ++i)
		pane(b, { 18.2f - 6.5f * static_cast<float>(i), w + 0.03f, 11.5f }, kOnLeft, kUp, 6.3f, 3.8f, hit && (i == 2 || i == 5), 0.14f);
	b.use(shaded(silver, 0.45f), true); // doors of the holds, ribs
	for (float x : { 15.6f, 9.9f, 4.2f, -1.5f, -7.2f, -19.8f, -24.2f })
		b.plaque({ x, w + 0.1f, 4.6f }, kOnLeft, kUp, 0.12f, 3.5f, 0.02f);
	b.use(shaded(silver, 0.62f), true);
	for (float z : { 3.4f, 4.1f, 4.8f, 5.5f })
		b.plaque({ 4.1f, w + 0.1f, z }, kOnLeft, kUp, 22.4f, 0.13f, 0.03f);
	b.use(kTrim, true);
	for (int i = 0; i < 4; ++i)
	{
		b.plaque({ 12.7f - 5.7f * static_cast<float>(i), w + 0.13f, 5.95f }, kOnLeft, kUp, 0.9f, 0.25f, 0.08f);
		b.plaque({ -22.0f, w + 0.1f, 3.6f + 0.6f * static_cast<float>(i) }, kOnLeft, kUp, 3.4f, 0.28f, 0.04f);
	}
	b.use(kAmber, true);
	for (float x : { 22.4f, 7.0f, -4.4f })
		b.plaque({ x, w + 0.1f, 3.2f }, kOnLeft, kUp, 0.7f, 0.3f, 0.08f, 0.02f);
	b.use(kTrim, true); // the rubber strip round its foot
	b.slab(skirt(-27.2f, 26.4f, 1.1f, 2.65f, at, r, 2.45f), w - 0.6f, w + 0.35f, 0.06f);
	b.use(kTrim);
	b.box(26.2f, 27.25f, -7.3f, 7.3f, 1.1f, 2.65f, 0.15f);
	b.box(-27.25f, -26.4f, -7.3f, 7.3f, 1.1f, 2.65f, 0.15f);
	// Its face: two great panes, silver below, lamps over them.
	const V3 rise = unit(V3{ -0.20f, 0.0f, 1.0f }), face = unit(cross(kOnFront, rise));
	for (float y : { 3.12f, -3.12f })
		pane(b, V3{ 26.05f, y, 9.35f } + face * 0.02f, kOnFront, rise, 6.0f, 6.4f, hit && y > 0.0f, 0.18f);
	b.use(silver);
	b.block({ { { 26.4f, -6.7f, 2.6f }, { 26.95f, -6.2f, 2.6f }, { 26.95f, 6.2f, 2.6f }, { 26.4f, 6.7f, 2.6f } }, { { 26.4f, -6.7f, 5.6f }, { 26.95f, -6.2f, 5.4f }, { 26.95f, 6.2f, 5.4f }, { 26.4f, 6.7f, 5.6f } } });
	b.use(kTrim);
	b.plaque({ 26.95f, 0.0f, 4.1f }, kOnFront, kUp, 5.4f, 1.6f, 0.06f, 0.02f);
	b.use(kSteel);
	for (int i = 0; i < 4; ++i)
		b.plaque({ 27.0f, 0.0f, 3.55f + 0.37f * static_cast<float>(i) }, kOnFront, kUp, 5.0f, 0.14f, 0.06f);
	squareLamp(b, { 26.95f, 4.9f, 4.2f }, kOnFront, 1.9f, 0.9f, kHeadlamp, kBeam);
	b.use(kAmber, true);
	for (float y : { 0.0f, 2.2f, 4.4f })
		b.box(24.6f, 24.95f, y - 0.3f, y + 0.3f, 13.55f, 13.85f, 0.05f);
	b.use(kTrim); // wipers, mirrors on arms
	for (float y : { 0.6f, -4.6f })
		b.rod(V3{ 26.75f, y, 6.3f } + face * 0.1f, V3{ 26.75f, y + 3.2f, 6.3f } + rise * 3.2f + face * 0.12f, 0.08f, 4);
	b.use(kTrim, true);
	b.rod({ 24.7f, 6.4f, 13.0f }, { 26.4f, 7.7f, 12.4f }, 0.12f, 5);
	b.box(26.2f, 26.6f, 7.1f, 8.2f, 9.9f, 12.4f, 0.12f);
	b.use(kNumberPlate);
	b.plaque({ 27.25f, 0.0f, 1.9f }, kOnFront, kUp, 2.4f, 0.7f, 0.05f);
	b.plaque({ -27.25f, 0.0f, 1.9f }, kOnBack, kUp, 2.4f, 0.7f, 0.05f);
	b.use(kTrim);
	writing(b, { 27.3f, 0.0f, 1.9f }, kOnFront, kUp, 2.3f, 0.65f, "HBZ");
	writing(b, { -27.3f, 0.0f, 1.9f }, kOnBack, kUp, 2.3f, 0.65f, "HBZ");
	// Its back: silver, the engine behind slats.
	b.use(silver);
	b.plaque({ -26.9f, 0.0f, 7.9f }, kOnBack, kUp, 12.8f, 10.4f, 0.12f, 0.05f);
	b.use(kTrim);
	b.plaque({ -27.02f, 0.0f, 8.4f }, kOnBack, kUp, 10.6f, 3.4f, 0.03f);
	b.use(silver);
	for (int i = 0; i < 13; ++i)
		b.plaque({ -27.04f, -4.9f + 0.815f * static_cast<float>(i), 8.4f }, kOnBack, kUp, 0.4f, 3.3f, 0.1f);
	b.use(kTrim);
	b.plaque({ -27.02f, 0.0f, 4.2f }, kOnBack, kUp, 7.0f, 1.8f, 0.03f);
	squareLamp(b, { -27.02f, 5.4f, 5.0f }, kOnBack, 1.1f, 1.8f, kTailRed, kRear);
	b.use(kAmber, true);
	b.plaque({ -27.02f, 5.4f, 12.4f }, kOnBack, kUp, 0.7f, 0.7f, 0.1f, 0.03f);
	if (hit)
	{
		b.use(kTrim);
		blasted(b, { 11.6f, w + 0.1f, 5.0f }, kOnLeft, kUp, 1.5f);
		blasted(b, { -6.4f, w + 0.1f, 4.2f }, kOnLeft, kUp, 1.2f);
		blasted(b, { 1.6f, -w - 0.1f, 5.2f }, kFore, kUp, 1.6f);
		blasted(b, { -21.0f, 3.2f, 14.42f }, kOnTop, kLeft, 2.0f);
		blasted(b, { 17.4f, -2.6f, 14.42f }, kOnTop, kLeft, 1.5f);
		b.smokes({ -24.0f, 6.5f, 5.0f }, 8.0f);
		b.smokes({ 27.0f, 1.4f, 5.7f }, 5.0f);
	}
	b.use(kTrim);
	axles(b, { { 19.1f, 6.15f }, { -11.0f, 6.15f }, { -16.3f, 6.15f } }, r, 1.5f, Slots, kAlloy);
}

// An engine of the fire brigade: a cab for six, the pump behind it, shutters along its body, a ladder over all.
void fireEngine(Builder &b, bool hit)
{
	const Tint red = { 0.56f, 0.070f, 0.080f, 0.145f }, deep = shaded(red, 0.6f), white = { 0.80f, 0.80f, 0.78f, 0.4f }, steel = { 0.56f, 0.57f, 0.58f, 0.32f, 0.5f }, tread = { 0.46f, 0.47f, 0.48f, 0.45f, 0.4f, Deck }, gold = { 0.80f, 0.58f, 0.14f, 0.35f, 0.3f };
	const Tint worn = hit ? scorched(red) : red;
	const float w = 5.95f, r = 3.0f;
	b.metre = 0.32f;
	b.on("BODY", "CHASSIS");
	b.use(kHollow);
	b.box(-21.0f, 24.2f, -4.2f, 4.2f, 2.0f, 7.0f);
	// The cab, its face a little laid back.
	b.use(red);
	b.box(6.4f, 24.0f, -w + 0.2f, w - 0.2f, 7.0f, 13.2f);
	{
		Line side = skirt(6.2f, 25.5f, 2.4f, 13.6f, { 15.0f }, r, 3.55f);
		side.pop_back();
		side.pop_back();
		for (P2 p : { P2{ 25.5f, 7.6f }, P2{ 24.5f, 13.5f }, P2{ 23.9f, 14.0f }, P2{ 6.2f, 14.0f } })
			side.push_back(p);
		b.use(worn, true);
		b.slab(side, 4.2f, w, 0.2f);
		b.use(worn);
		b.slab({ { 6.4f, 2.4f }, { 11.0f, 2.4f }, { 11.0f, 7.0f }, { 19.0f, 7.0f }, { 19.0f, 2.4f }, { 25.45f, 2.4f }, { 25.45f, 7.6f }, { 24.45f, 13.5f }, { 23.9f, 13.95f }, { 6.4f, 13.95f } }, -4.3f, 4.3f);
	}
	// The body: a tray on top with its hoses, shutters along its sides.
	b.use(red, true);
	b.slab(skirt(-21.8f, 0.4f, 2.4f, 14.1f, { -16.3f, -9.2f }, r, 3.5f), 4.2f, w, 0.2f);
	b.use(worn);
	b.box(-21.8f, 0.4f, -4.4f, 4.4f, 6.6f, 13.2f);
	b.use(steel, true);
	b.box(-21.9f, 0.5f, w - 0.55f, w + 0.12f, 13.95f, 14.25f, 0.06f);
	b.use(tread, true);
	b.box(-21.6f, 0.2f, 4.2f, 4.55f, 13.0f, 14.0f);
	b.use(red); // lids over the hoses, two stiff ones beside them
	for (int i = 0; i < 3; ++i)
		b.box(-21.2f + 4.9f * static_cast<float>(i), -16.5f + 4.9f * static_cast<float>(i), -2.7f, 2.7f, 13.1f, 13.95f, 0.12f);
	b.use(kRubber, true);
	b.rod({ -20.9f, 3.5f, 13.6f }, { -8.0f, 3.5f, 13.6f }, 0.42f, 8);
	b.use(gold, true);
	for (float x : { -20.9f, -8.3f })
		b.rod({ x, 3.5f, 13.6f }, { x + 0.5f, 3.5f, 13.6f }, 0.5f, 8);
	b.use(deep);
	b.box(-6.6f, 0.2f, -4.2f, 4.2f, 13.1f, 13.7f, 0.1f);
	const float door[4] = { 0.0f, -6.6f, -13.9f, -21.4f };
	for (int i = 0; i < 3; ++i)
	{
		const float m = (door[i] + door[i + 1]) * 0.5f, wide = door[i] - door[i + 1] - 0.5f;
		b.use(shaded(red, 0.82f), true);
		b.plaque({ m, w, 11.7f }, kOnLeft, kUp, wide, 3.4f, 0.08f, 0.03f);
		b.use(deep, true);
		for (int k = 0; k < 5; ++k)
			b.plaque({ m, w + 0.08f, 10.5f + 0.6f * static_cast<float>(k) }, kOnLeft, kUp, wide - 0.4f, 0.1f, 0.03f);
		b.use(steel, true);
		b.plaque({ m, w + 0.08f, 10.25f }, kOnLeft, kUp, 1.5f, 0.24f, 0.14f, 0.04f);
	}
	b.use(shaded(red, 0.82f), true); // lockers between the wheels
	b.plaque({ -2.6f, w, 5.0f }, kOnLeft, kUp, 4.6f, 4.0f, 0.08f, 0.03f);
	b.plaque({ -20.7f, w, 5.0f }, kOnLeft, kUp, 1.6f, 4.0f, 0.08f, 0.03f);
	b.use(white, true); // the band: narrow round the cab, broad along the body, a step between
	b.plaque({ 15.9f, w, 7.1f }, kOnLeft, kUp, 19.0f, 0.62f, 0.07f);
	b.plaque({ 15.9f, w, 7.85f }, kOnLeft, kUp, 19.0f, 0.2f, 0.07f);
	b.plaque({ -10.7f, w, 8.9f }, kOnLeft, kUp, { { 11.0f, -0.6f }, { 11.0f, 0.6f }, { -9.4f, 0.6f }, { -10.9f, -2.9f }, { -8.9f, -2.9f }, { -7.9f, -0.6f } }, 0.1f);
	// The pump: gauges, valves, inlets.
	b.use(steel);
	b.box(0.3f, 6.3f, -5.5f, 5.5f, 2.6f, 12.4f, 0.1f);
	b.use(kTrim, true);
	b.plaque({ 3.3f, 5.5f, 8.2f }, kOnLeft, kUp, 5.4f, 7.6f, 0.06f, 0.02f);
	for (int i = 0; i < 6; ++i)
	{
		const V3 at = { 4.9f - 1.6f * static_cast<float>(i % 3), 5.56f, 11.0f - 1.4f * static_cast<float>(i / 3) };
		b.use(steel, true);
		b.turned(at, at + kLeft * 0.14f, { { 0.0f, 0.58f }, { 1.0f, 0.54f } }, 10);
		b.use(white, true);
		b.turned(at + kLeft * 0.13f, at + kLeft * 0.18f, { { 0.0f, 0.42f }, { 1.0f, 0.42f } }, 10);
	}
	for (int i = 0; i < 4; ++i)
	{
		const V3 at = { 5.2f - 1.25f * static_cast<float>(i), 5.5f, i & 1 ? 7.8f : 7.3f };
		b.use(i & 1 ? gold : steel, true);
		b.rod(at, at + V3{ 0.0f, 0.45f, 0.3f }, 0.14f, 5);
		b.use(i & 1 ? red : kTrim, true);
		b.box(at.x - 0.28f, at.x + 0.28f, 5.8f, 6.1f, at.z + 0.2f, at.z + 0.55f, 0.06f);
	}
	for (float x : { 4.9f, 1.8f })
	{
		b.use(steel, true);
		b.turned({ x, 5.5f, 5.2f }, { x, 6.2f, 5.2f }, { { 0.0f, 0.85f }, { 0.4f, 0.85f }, { 0.42f, 1.0f }, { 1.0f, 0.95f } }, 12);
		b.use(gold, true);
		b.turned({ x, 6.15f, 5.2f }, { x, 6.3f, 5.2f }, { { 0.0f, 0.6f }, { 1.0f, 0.5f } }, 8);
	}
	b.use(tread, true); // steps, bumpers
	b.box(0.4f, 6.2f, 4.4f, 6.1f, 2.0f, 2.7f, 0.06f);
	b.use(tread);
	b.box(-26.1f, -21.6f, -w, w, 2.4f, 3.3f, 0.1f);
	b.use(steel);
	b.plate({ { 24.6f, -6.0f }, { 25.3f, -6.0f }, { 25.85f, -4.8f }, { 25.85f, 4.8f }, { 25.3f, 6.0f }, { 24.6f, 6.0f } }, 2.1f, 4.3f, 0.12f);
	// Doors and windows.
	const float window[3][3] = { { 23.8f, 19.9f, 10.5f }, { 18.4f, 14.0f, 10.5f }, { 11.8f, 7.4f, 10.5f } };
	b.use(kTrim, true);
	for (int i = 0; i < 3; ++i)
		pane(b, { (window[i][0] + window[i][1]) * 0.5f, w, window[i][2] }, kOnLeft, kUp, window[i][0] - window[i][1], 4.0f, hit && i != 1, 0.3f);
	b.use(deep, true);
	for (float x : { 24.4f, 19.2f, 12.6f, 6.8f })
		b.plaque({ x, w, 10.4f }, kOnLeft, kUp, 0.14f, 6.6f, 0.03f);
	b.use(steel, true);
	for (float x : { 19.9f, 7.6f })
	{
		b.plaque({ x, w + 0.05f, 8.15f }, kOnLeft, kUp, 1.0f, 0.24f, 0.14f, 0.04f);
		b.rod({ x - 1.1f, w + 0.3f, 8.6f }, { x - 1.1f, w + 0.3f, 12.4f }, 0.11f, 5);
	}
	b.use(gold, true); // the brigade's mark
	b.starOn({ 21.8f, w + 0.02f, 5.4f }, kOnLeft, kUp, 1.25f, 0.06f);
	b.use(white, true);
	b.plaque({ 21.8f, w + 0.08f, 5.4f }, kOnLeft, kUp, around(0.0f, 0.0f, 0.5f, 10), 0.03f);
	b.use(kTrim);
	const V3 rise = unit(V3{ -1.0f, 0.0f, 5.9f }), face = unit(cross(kOnFront, rise));
	for (float y : { 2.75f, -2.75f })
		pane(b, V3{ 24.98f, y, 10.9f } + face * 0.05f, kOnFront, rise, 5.3f, 4.2f, hit && y < 0.0f, 0.3f);
	b.use(kTrim);
	for (float y : { 0.7f, -4.2f })
		b.rod(V3{ 25.3f, y, 9.2f } + face * 0.1f, V3{ 25.3f, y + 2.6f, 9.2f } + rise * 1.9f + face * 0.12f, 0.08f, 4);
	b.use(white);
	b.plaque({ 25.5f, 0.0f, 7.75f }, kOnFront, kUp, 11.4f, 0.5f, 0.06f);
	b.use(kTrim);
	b.plaque({ 25.5f, 0.0f, 5.9f }, kOnFront, kUp, 5.6f, 2.7f, 0.08f, 0.03f);
	b.use(steel);
	for (int i = 0; i < 6; ++i)
		b.plaque({ 25.56f, 0.0f, 4.9f + 0.42f * static_cast<float>(i) }, kOnFront, kUp, 5.2f, 0.17f, 0.1f);
	squareLamp(b, { 25.5f, 4.4f, 5.6f }, kOnFront, 2.0f, 1.0f, kHeadlamp, kBeam);
	squareLamp(b, { 25.5f, 4.4f, 6.95f }, kOnFront, 2.0f, 0.5f, { 0.70f, 0.05f, 0.04f, 0.14f }, { 1.0f, 0.14f, 0.08f });
	b.use(gold);
	writing(b, { 25.85f, 0.0f, 3.2f }, kOnFront, kUp, 6.0f, 1.4f, "FHXZ");
	for (float y : { 5.2f, -5.2f }) // the turning lights over the corners
	{
		b.use(kGunmetal);
		b.turned({ 22.6f, y, 13.9f }, { 22.6f, y, 14.2f }, { { 0.0f, 0.72f }, { 1.0f, 0.65f } }, 10);
		b.use({ 0.75f, 0.06f, 0.04f, 0.12f });
		b.turned({ 22.6f, y, 14.2f }, { 22.6f, y, 15.2f }, { { 0.0f, 0.55f }, { 0.7f, 0.5f }, { 1.0f, 0.25f } }, 10);
		if (!hit)
			shining(b, { 1.0f, 0.14f, 0.08f }, [&] { b.turned({ 22.6f, y, 14.2f }, { 22.6f, y, 15.26f }, { { 0.0f, 0.6f }, { 0.7f, 0.55f }, { 1.0f, 0.28f } }, 8); });
	}
	b.use(kTrim, true);
	b.rod({ 24.4f, w - 0.1f, 12.6f }, { 25.0f, 6.7f, 12.3f }, 0.1f, 4);
	b.box(24.8f, 25.1f, 6.1f, 7.0f, 9.9f, 12.4f, 0.08f);
	// Its back: a shutter between slanting stripes, a way up.
	b.use(shaded(steel, 0.8f));
	b.plaque({ -21.8f, 0.0f, 8.4f }, kOnBack, kUp, 6.4f, 8.8f, 0.1f, 0.03f);
	b.use(shaded(steel, 0.45f));
	for (int i = 0; i < 9; ++i)
		b.plaque({ -21.9f, 0.0f, 4.7f + 0.92f * static_cast<float>(i) }, kOnBack, kUp, 6.2f, 0.12f, 0.03f);
	b.use({ 0.78f, 0.66f, 0.12f, 0.4f }, true);
	for (int i = 0; i < 5; ++i)
		b.plaque({ -21.8f, 4.6f, 5.2f + 1.7f * static_cast<float>(i) }, kOnBack, kUp, { { -1.15f, -0.1f }, { 1.15f, -0.9f }, { 1.15f, -0.05f }, { -1.15f, 0.75f } }, 0.06f);
	squareLamp(b, { -21.86f, 4.6f, 3.9f }, kOnBack, 1.4f, 0.7f, kTailRed, kRear);
	b.use(steel);
	for (int i = 0; i < 6; ++i)
		b.rod({ -22.3f, -3.9f, 4.6f + 1.6f * static_cast<float>(i) }, { -22.3f, -5.3f, 4.6f + 1.6f * static_cast<float>(i) }, 0.1f, 4);
	for (float y : { -3.9f, -5.3f })
		b.rod({ -22.3f, y, 3.3f }, { -22.3f, y, 14.2f }, 0.13f, 5);
	if (hit)
	{
		b.use(kTrim);
		blasted(b, { 9.6f, w, 9.4f }, kOnLeft, kUp, 1.4f);
		blasted(b, { -4.0f, w + 0.05f, 11.0f }, kOnLeft, kUp, 2.0f);
		blasted(b, { -17.6f, w + 0.05f, 9.6f }, kOnLeft, kUp, 1.7f);
		blasted(b, { -10.0f, -w - 0.05f, 10.6f }, kFore, kUp, 2.1f);
		blasted(b, { 21.0f, -w, 6.6f }, kFore, kUp, 1.3f);
		b.smokes({ 25.5f, -4.0f, 8.0f }, 6.0f);
		b.smokes({ -20.0f, 0.0f, 14.0f }, 7.0f);
	}
	b.use(kTrim);
	axles(b, { { 15.0f, 4.85f }, { -9.2f, 4.85f }, { -16.3f, 4.85f } }, r, 2.1f, Slots, { 0.62f, 0.63f, 0.64f, 0.35f, 0.3f });
	// What the ladder lies on, and the ladder.
	b.use(kGunmetal);
	b.turned({ -4.2f, 0.0f, 13.6f }, { -4.2f, 0.0f, 14.5f }, { { 0.0f, 3.0f }, { 0.7f, 2.9f }, { 1.0f, 2.5f } }, 14);
	b.box(17.0f, 17.8f, -4.2f, 4.2f, 13.9f, 15.0f, 0.1f);
	b.on("LADDER", "LADDER");
	const Tint bright = { 0.72f, 0.73f, 0.74f, 0.34f, 0.35f };
	auto lie = [](float x) { return 13.9f + (x + 6.2f) * 0.0755f; };
	const float x0 = -6.2f, x1 = 26.0f;
	b.use(bright, true);
	for (int up = 0; up < 2; ++up)
	{
		const float z = up ? 1.85f : 0.0f, thick = up ? 0.22f : 0.38f;
		b.slab({ { x0, lie(x0) + z }, { x1, lie(x1) + z }, { x1, lie(x1) + z + thick }, { x0, lie(x0) + z + thick } }, 3.95f, 4.5f);
	}
	const int n = 11;
	for (int i = 0; i <= n; ++i)
	{
		const float x = x0 + 0.3f + (x1 - x0 - 0.6f) * static_cast<float>(i) / static_cast<float>(n), next = x + (x1 - x0 - 0.6f) / static_cast<float>(n);
		b.use(bright, true);
		b.rod({ x, 4.22f, lie(x) + 0.3f }, { x, 4.22f, lie(x) + 1.95f }, 0.12f, 4);
		if (i < n)
			b.rod({ x, 4.22f, lie(x) + 0.35f }, { next, 4.22f, lie(next) + 1.9f }, 0.09f, 4);
		b.use(bright);
		b.rod({ x, -4.0f, lie(x) + 0.2f }, { x, 4.0f, lie(x) + 0.2f }, 0.2f, 6);
	}
	b.use(red, true);
	b.box(x1 - 1.6f, x1 + 0.05f, 3.9f, 4.55f, lie(x1) + 0.3f, lie(x1) + 1.95f, 0.05f);
}

// ---- What soldiers drove ----

// An old Humvee painted white, a ribbed hard top of dark grey behind its windscreen, a gun over it.
void peaceHumvee(Builder &b)
{
	const Tint white = { 0.72f, 0.72f, 0.69f, 0.4f, 0.0f, Smooth }, pale = shaded(white, 1.12f), slate = { 0.24f, 0.29f, 0.31f, 0.7f }, stripe = { 0.115f, 0.145f, 0.155f, 0.75f }, tan = { 0.50f, 0.40f, 0.26f, 0.5f, 0.2f };
	const float rear = -10.9f, axle = -7.1f, belt = 7.3f, roof = 11.6f, lean = 0.19f;
	const V3 upSide = { 0.0f, -lean, 1.0f };
	auto side = [&](float x, float z) { return V3{ x, 6.62f - lean * (z - belt), z }; };
	b.on("HULL", "CHASSIS");
	b.use(kDark);
	b.box(rear + 0.8f, 12.4f, -3.9f, 3.9f, 3.0f, 6.3f, 0.2f);
	b.use(kGunmetal, true);
	for (float x : { 10.4f, axle })
		b.rod({ x, 0.0f, 3.0f }, { x, 4.6f, 3.0f }, 0.4f);
	// The bonnet with its vent, the face with seven slots.
	b.use(white);
	b.slab({ { 6.6f, 6.0f }, { 13.1f, 5.0f }, { 13.3f, 7.05f }, { 12.6f, 7.55f }, { 6.6f, 8.75f } }, -4.35f, 4.35f, 0.2f);
	b.slab({ { 7.9f, 8.2f }, { 11.6f, 7.6f }, { 11.6f, 7.85f }, { 7.9f, 8.75f } }, -2.2f, 2.2f, 0.12f);
	b.louvre({ 9.75f, 0.0f, 8.33f }, kRight, { 1.0f, 0.0f, -0.235f }, 3.4f, 2.6f, 5, 0.2f);
	b.use(kHollow);
	for (int i = -3; i <= 3; ++i)
		b.plaque({ 13.2f, 0.72f * static_cast<float>(i), 6.2f }, kOnFront, { 0.1f, 0.0f, 1.0f }, 0.38f, 1.35f, 0.09f);
	b.use(white, true);
	b.slab({ { 7.0f, 6.15f }, { 13.1f, 6.15f }, { 13.2f, 6.9f }, { 12.2f, 7.45f }, { 7.0f, 8.3f } }, 4.3f, 6.75f, 0.16f);
	b.slab({ { 5.6f, 4.4f }, { 6.6f, 4.4f }, { 7.7f, 6.2f }, { 5.6f, 7.4f } }, 4.3f, 6.7f, 0.1f);
	b.use(kTrim, true); // creases of the bonnet, slits behind the wheel
	b.plaque({ 9.9f, 4.33f, 8.0f }, { -1.0f, 0.0f, 0.2f }, { 0.0f, -1.0f, 0.02f }, 5.8f, 0.12f, 0.1f);
	for (int i = 0; i < 3; ++i)
		b.plaque({ 6.9f - 0.35f * static_cast<float>(i), 6.7f, 5.9f - 0.42f * static_cast<float>(i) }, kOnLeft, { 0.5f, 0.0f, 1.0f }, 0.9f, 0.16f, 0.04f);
	squareLamp(b, { 13.15f, 5.4f, 6.62f }, kOnFront, 0.95f, 0.72f, kHeadlamp, kBeam);
	b.use(kAmber, true);
	b.plaque({ 13.1f, 6.4f, 6.62f }, kOnFront, kUp, 0.4f, 0.4f, 0.12f);
	b.use(pale); // where it breathes in
	b.turned({ 7.6f, -5.7f, 8.0f }, { 7.6f, -5.7f, 12.0f }, { { 0.0f, 0.55f }, { 0.55f, 0.55f }, { 0.56f, 0.8f }, { 0.94f, 0.8f }, { 1.0f, 0.55f } }, 12);
	b.use(kTrim);
	b.turned({ 7.6f, -5.7f, 11.0f }, { 7.6f, -5.7f, 11.6f }, { { 0.0f, 0.83f }, { 1.0f, 0.83f } }, 12, false);
	// Its flanks below the belt.
	b.use(white, true);
	b.slab({ { axle + 3.9f, 3.9f }, { 5.7f, 3.9f }, { 5.7f, belt }, { axle + 3.9f, belt } }, 4.2f, 6.62f, 0.12f);
	b.slab({ { axle + 2.9f, 6.2f }, { axle + 4.0f, 4.3f }, { axle + 4.0f, belt }, { axle + 2.9f, belt } }, 4.2f, 6.6f);
	b.slab({ { rear, 6.1f }, { axle + 3.0f, 6.1f }, { axle + 3.0f, belt }, { rear, belt } }, 4.2f, 6.62f, 0.12f);
	b.slab({ { rear, 4.6f }, { rear + 0.9f, 4.6f }, { rear + 1.3f, 6.2f }, { rear, 6.2f } }, 4.2f, 6.6f);
	b.use(kSteel, true); // mirrors
	b.rod({ 6.4f, 6.2f, 9.4f }, { 6.6f, 7.7f, 9.6f }, 0.1f, 5);
	b.use(white, true);
	b.box(6.45f, 6.85f, 7.3f, 8.45f, 8.6f, 10.4f, 0.1f);
	// The cab and the top behind it.
	b.use(white, true);
	b.leaning({ { -4.4f, belt }, { 7.0f, belt }, { 7.0f, 7.9f }, { 5.3f, roof }, { -4.4f, roof } }, 0.0f, 6.62f, belt, lean, 0.16f);
	b.use(slate, true);
	b.leaning({ { rear, belt }, { -4.2f, belt }, { -4.2f, roof + 0.05f }, { rear + 0.4f, roof + 0.05f }, { rear, roof - 0.6f } }, 0.0f, 6.64f, belt, lean, 0.2f);
	b.use(slate);
	b.block({ { { rear + 0.1f, -5.86f, roof - 0.25f }, { 5.5f, -5.86f, roof - 0.25f }, { 5.5f, 5.86f, roof - 0.25f }, { rear + 0.1f, 5.86f, roof - 0.25f } }, { { rear + 0.8f, -5.2f, roof + 0.32f }, { 4.7f, -5.2f, roof + 0.32f }, { 4.7f, 5.2f, roof + 0.32f }, { rear + 0.8f, 5.2f, roof + 0.32f } } });
	b.use(stripe);
	for (int i = 0; i < 6; ++i)
		if (i != 1)
			b.box(-6.0f + 1.75f * static_cast<float>(i), -5.2f + 1.75f * static_cast<float>(i), -4.7f, 4.7f, roof + 0.3f, roof + 0.44f, 0.05f);
	b.use(stripe, true); // folds of the cloth on its flanks
	for (int i = 0; i < 7; ++i)
		b.plaque(side(-10.0f + 0.85f * static_cast<float>(i), 9.3f) + V3{ 0.0f, 0.02f, 0.0f }, kOnLeft, upSide + V3{ 0.07f * static_cast<float>(i % 3 - 1), 0.0f, 0.0f }, 0.3f, 3.5f, 0.06f);
	b.use({ 0.80f, 0.82f, 0.81f, 0.5f }); // whose it is, in white, read from behind
	writing(b, { -8.4f, 0.0f, roof + 0.32f }, kRight, kFore, 6.4f, 3.0f, "FH");
	auto door = [&](float x0, float x1, float slope) {
		const float mid = (x0 + x1) * 0.5f, w = x1 - x0;
		b.use(white, true);
		b.plaque({ mid, 6.6f, 5.75f }, kOnLeft, kUp, w - 0.15f, 2.9f, 0.14f, 0.06f);
		b.use(pale, true); // braced with a cross
		b.plaque({ mid, 6.7f, 5.75f }, { -w, 0.0f, 2.4f }, { 2.4f, 0.0f, w }, w * 0.98f, 0.34f, 0.12f, 0.03f);
		b.plaque({ mid, 6.7f, 5.75f }, { -w, 0.0f, -2.4f }, { -2.4f, 0.0f, w }, w * 0.98f, 0.34f, 0.12f, 0.03f);
		b.use(white, true);
		b.plaque(side(mid, 9.4f), kOnLeft, upSide, { { -w * 0.5f + slope, -1.75f }, { w * 0.46f, -1.75f }, { w * 0.46f, 1.75f }, { -w * 0.5f + slope * 2.3f, 1.75f } }, 0.12f, 0.05f);
		b.use(kGlass, true);
		b.plaque(side(mid, 9.4f) + V3{ 0.0f, 0.1f, 0.0f }, kOnLeft, upSide, { { -w * 0.5f + slope * 1.3f + 0.35f, -1.35f }, { w * 0.46f - 0.38f, -1.35f }, { w * 0.46f - 0.38f, 1.35f }, { -w * 0.5f + slope * 2.1f + 0.35f, 1.35f } }, 0.06f);
		b.use(kGunmetal, true);
		b.plaque({ x0 + 0.7f, 6.75f, 6.85f }, kOnLeft, kUp, 0.7f, 0.22f, 0.16f);
		b.plaque({ x1 - 0.1f, 6.72f, 4.9f }, kOnLeft, kUp, 0.4f, 0.5f, 0.14f);
	};
	door(1.1f, 6.0f, 0.55f);
	door(-3.9f, 0.9f, 0.0f);
	b.use(white);
	b.plaque({ 6.2f, 0.0f, 9.65f }, kOnFront, { -1.7f, 0.0f, 3.8f }, 10.9f, 3.5f, 0.12f, 0.05f);
	b.use(kGlass, true);
	b.plaque({ 6.28f, 2.6f, 9.7f }, kOnFront, { -1.7f, 0.0f, 3.8f }, 4.5f, 2.6f, 0.08f);
	b.use(kGunmetal, true);
	b.plaque({ 6.6f, 2.6f, 9.05f }, { 0.0f, 1.0f, 0.35f }, { -1.7f, 0.0f, 3.8f }, 3.0f, 0.1f, 0.1f);
	// Its back: panes beside the door, lamps.
	b.use(kTrim, true);
	b.plaque({ rear, 4.6f, 9.3f }, kOnBack, { 0.0f, -0.12f, 1.0f }, 1.7f, 2.2f, 0.08f, 0.02f);
	b.use(kGlass, true);
	b.plaque({ rear - 0.08f, 4.6f, 9.3f }, kOnBack, { 0.0f, -0.12f, 1.0f }, 1.3f, 1.8f, 0.03f);
	b.use(white);
	b.box(rear - 0.05f, rear + 0.3f, -6.5f, 6.5f, 4.9f, 7.4f, 0.06f);
	squareLamp(b, { rear - 0.05f, 5.6f, 6.4f }, kOnBack, 0.7f, 0.7f, kTailRed, kRear);
	b.use(kGunmetal);
	b.turned({ 2.6f, 0.0f, roof + 0.3f }, { 2.6f, 0.0f, roof + 0.6f }, { { 0.0f, 1.9f }, { 0.6f, 1.85f }, { 1.0f, 1.5f } }, 18);
	b.on("BACKDOOR", "BACKDOOR01");
	b.use(white);
	b.box(rear - 0.25f, rear - 0.02f, -3.2f, 3.2f, 5.6f, 10.4f, 0.06f);
	b.use(kGlass);
	b.plaque({ rear - 0.25f, 0.0f, 9.3f }, kOnBack, kUp, 5.2f, 1.3f, 0.05f);
	b.use(pale);
	for (float s : { 1.0f, -1.0f })
		b.plaque({ rear - 0.25f, 0.0f, 7.1f }, { 0.0f, -5.4f, s * 2.0f }, { 0.0f, s * 2.0f, 5.4f }, 5.6f, 0.3f, 0.1f, 0.03f);
	b.use(kGunmetal);
	b.plaque({ rear - 0.25f, 2.7f, 7.2f }, kOnBack, kUp, 0.3f, 0.9f, 0.16f, 0.04f);
	// The team's: bumpers, sills, the bonnet's hind edge, a box hung behind.
	b.on("TEAM", "HOUSECOLOR01");
	b.use(kTeam);
	b.slab({ { 13.2f, 3.5f }, { 14.35f, 3.7f }, { 14.4f, 4.75f }, { 13.2f, 5.0f } }, -4.6f, 4.6f, 0.14f);
	b.slab({ { 6.75f, 8.7f }, { 7.75f, 8.5f }, { 7.8f, 8.66f }, { 6.8f, 8.9f } }, -4.3f, 4.3f, 0.04f);
	b.box(rear - 0.4f, rear + 0.1f, -6.6f, 6.6f, 4.1f, 5.0f, 0.08f);
	b.box(-12.7f, -11.2f, -6.2f, -3.5f, 4.4f, 8.2f, 0.14f);
	b.use(kTeam, true);
	b.box(axle + 4.3f, 5.4f, 6.3f, 7.15f, 3.4f, 4.3f, 0.12f);
	b.use(kGunmetal);
	b.turned({ -12.0f, -5.4f, 8.1f }, { -12.0f, -5.4f, 8.45f }, { { 0.0f, 0.42f }, { 1.0f, 0.38f } }, 10);
	b.use(kGunmetal, true);
	b.plaque({ 14.36f, 2.9f, 4.2f }, kOnFront, kUp, 0.6f, 0.75f, 0.35f, 0.06f);
	b.on("GUN", "TURRETEL"); // the gun: receiver, a drum, a long barrel
	b.use({ 0.09f, 0.09f, 0.095f, 0.4f, 0.4f });
	b.box(1.4f, 4.6f, -0.36f, 0.36f, 12.05f, 12.95f, 0.1f);
	b.box(2.5f, 3.9f, 0.3f, 1.0f, 11.85f, 12.75f, 0.12f);
	b.rod({ 2.6f, 0.0f, 11.7f }, { 2.6f, 0.0f, 12.2f }, 0.3f, 8);
	b.turned({ 4.5f, 0.0f, 12.5f }, { 9.0f, 0.0f, 12.62f }, { { 0.0f, 0.3f }, { 0.35f, 0.3f }, { 0.36f, 0.17f }, { 0.9f, 0.17f }, { 0.91f, 0.27f }, { 1.0f, 0.24f }, { 1.0f, 0.12f }, { 0.94f, 0.0f } }, 10);
	b.use(kGunmetal, true);
	b.rod({ 1.45f, 0.2f, 12.6f }, { 0.9f, 0.45f, 12.7f }, 0.12f, 5);
	tyres(b, 10.4f, axle, 5.7f, 2.9f, 2.85f, 2.35f, 13, tan);
}

// A militia's tank: a round casting for a turret, painted in sand, green and brown, what the crew owns tied on.
void crawler(Builder &b, bool dead, float shift)
{
	// Six wheels in a row, the track round them, small rollers above.
	const Tint dish = dead ? Tint{ 0.16f, 0.15f, 0.14f, 0.7f } : Tint{ 0.56f, 0.50f, 0.38f, 0.5f };
	const float r = 1.28f, y = 8.5f, wide = 2.4f;
	auto roller = [&](float x, float z, float big, bool cog) {
		const V3 a = { x + shift, y - wide * 0.7f, z }, o = { x + shift, y - 0.1f, z };
		if (!cog)
		{
			b.use(kRubber, true);
			b.turned(a, o, { { 0.0f, 0.0f }, { 0.0f, big }, { 0.94f, big }, { 1.0f, big * 0.76f } }, 14, false);
		}
		b.use(dish, true);
		b.turned(a, o, { { 0.98f, big * (cog ? 0.98f : 0.78f) }, { 0.88f, big * 0.60f }, { 1.03f, big * 0.34f }, { 1.08f, 0.0f } }, cog ? 10 : 14, false);
	};
	for (int i = 0; i < 6; ++i)
		roller(-11.2f + 2.94f * static_cast<float>(i), r + 0.3f, r, false);
	roller(6.0f, 2.55f, 1.0f, true);
	roller(-14.55f, 2.55f, 1.0f, false);
	Line way;
	Builder::arc(way, 3.5f + shift, r + 0.3f, r + 0.28f, 270.0f, 305.0f, 2);
	Builder::arc(way, 6.0f + shift, 2.95f, 1.24f, 320.0f, 450.0f, 5);
	Builder::arc(way, -14.55f + shift, 2.95f, 1.24f, 90.0f, 220.0f, 5);
	Builder::arc(way, -11.2f + shift, r + 0.3f, r + 0.28f, 235.0f, 270.0f, 2);
	b.tracks(way, y - wide, y + 0.05f, 0.26f);
}
void militiaTank(Builder &b, bool dead)
{
	const float s = dead ? 4.1f : 0.0f, up = dead ? 0.6f : 0.0f;
	const Tint sand = dead ? Tint{ 0.19f, 0.175f, 0.15f, 0.8f, 0.0f, Bare, 0.06f, 0.057f, 0.055f, 1.6f } : Tint{ 0.55f, 0.46f, 0.29f, 0.55f, 0.0f, Smooth, 0.30f, 0.31f, 0.125f, 1.6f }, brown = dead ? sand : Tint{ 0.55f, 0.46f, 0.29f, 0.55f, 0.0f, Smooth, 0.37f, 0.235f, 0.125f, 1.5f }, bare = dead ? Tint{ 0.24f, 0.22f, 0.20f, 0.8f } : Tint{ 0.62f, 0.56f, 0.42f, 0.5f, 0.0f, Smooth }, dark = dead ? Tint{ 0.05f, 0.05f, 0.05f, 0.8f } : Tint{ 0.22f, 0.20f, 0.14f, 0.6f };
	auto X = [&](float x) { return x + s; };
	auto side = [&](Line l) { for (P2 &p : l) { p.x += s; if (p.y > 4.3f) p.y += up; } return l; };
	b.on("HULL", "CHASSIS");
	if (dead) // sunk to one side, its plates sprung
		b.fit = [](V3 p) { return V3{ p.x, p.y, p.z + std::clamp((p.z - 2.0f) / 3.0f, 0.0f, 1.0f) * (0.035f * p.y + 0.16f * std::sin(p.x * 0.7f + p.y * 0.4f)) }; };
	b.use(dark);
	b.box(X(-14.8f), X(5.6f), -5.7f, 5.7f, 1.4f, 4.6f, 0.2f);
	b.use(sand);
	b.slab(side({ { 4.4f, 1.6f }, { 6.6f, 2.6f }, { 7.4f, 3.9f }, { 2.6f, 6.5f }, { -9.6f, 6.6f }, { -15.2f, 6.2f }, { -15.6f, 5.0f }, { -14.6f, 1.8f } }), -5.6f, 5.6f, 0.24f);
	// The bow: a hatch, tow hooks, a splash board.
	const V3 slope = unit(V3{ -4.8f, 0.0f, 2.6f }), face = unit(cross(kOnFront, slope));
	auto bow = [&](float along, float y) { return V3{ X(7.4f), y, 3.9f + up } + slope * along + face * 0.02f; };
	if (!dead)
	{
		b.use(bare);
		b.plaque(bow(2.6f, 2.0f), kOnFront, slope, { { -1.0f, -1.2f }, { 1.0f, -1.2f }, { 1.2f, 0.0f }, { 0.9f, 1.2f }, { -0.9f, 1.2f }, { -1.2f, 0.0f } }, 0.16f, 0.06f);
		b.plaque(bow(2.6f, -2.0f), kOnFront, slope, { { -1.0f, -1.2f }, { 1.0f, -1.2f }, { 1.2f, 0.0f }, { 0.9f, 1.2f }, { -0.9f, 1.2f }, { -1.2f, 0.0f } }, 0.16f, 0.06f);
		b.use(dark, true);
		b.plaque(bow(2.6f, 2.0f) + face * 0.16f, kOnFront, slope, 1.1f, 0.5f, 0.1f);
	}
	b.use(dead ? bare : kSteel, true);
	b.box(X(6.6f), X(7.7f), 3.4f, 4.0f, 2.7f, 3.5f, 0.1f);
	b.use(bare);
	b.plaque(bow(4.7f, 0.0f), kOnFront, slope, 9.4f, 0.24f, 0.4f);
	// Guards over the tracks, rolled down at both ends; boxes and vents on them.
	b.use(sand, true);
	b.slab(side({ { 7.1f, 3.5f }, { 8.2f, 3.6f }, { 8.0f, 4.7f }, { 6.6f, 5.2f }, { -14.6f, 5.2f }, { -15.7f, 4.6f }, { -15.7f, 3.8f }, { -15.4f, 3.8f }, { -14.8f, 4.7f }, { 6.4f, 4.7f } }), 5.4f, 8.6f, 0.06f);
	b.use(bare, true);
	for (float x : { 5.8f, -13.6f })
		for (int i = 0; i < 2; ++i)
			b.box(X(x + 0.7f * static_cast<float>(i)), X(x + 0.7f * static_cast<float>(i) + 0.25f), 5.7f, 8.5f, 5.15f + up, 5.33f + up);
	b.box(X(-1.8f), X(1.7f), 5.9f, 8.1f, 5.1f + up, 6.3f + up, 0.16f);
	b.use(brown, true);
	b.box(X(-11.4f), X(-6.8f), 5.7f, 8.2f, 5.1f + up, 6.5f + up, 0.18f);
	b.use(dark, true);
	for (int i = 0; i < 3; ++i)
		b.plaque({ X(-10.4f + 1.3f * static_cast<float>(i)), 6.95f, 6.5f + up }, kOnTop, kLeft, 0.6f, 1.7f, 0.05f);
	b.plaque({ X(-0.05f), 8.1f, 5.7f + up }, kOnLeft, kUp, 0.4f, 0.5f, 0.1f);
	for (float y : { 5.95f, 7.0f }) // a pair of lamps in a cage on each guard
	{
		b.use(kGunmetal, true);
		b.turned({ X(5.2f), y + 0.3f, 5.8f + up }, { X(6.0f), y + 0.3f, 5.8f + up }, { { 0.0f, 0.3f }, { 0.4f, 0.48f }, { 1.0f, 0.48f }, { 1.0f, 0.38f } }, 10, false);
		b.use(dead ? kHollow : kHeadlamp, true);
		b.plaque({ X(5.95f), y + 0.3f, 5.8f + up }, kOnFront, kUp, around(0.0f, 0.0f, 0.38f, 10), 0.07f, 0.03f);
		if (!dead)
			shining(b, kBeam, [&] { b.plaque({ X(6.03f), y + 0.3f, 5.8f }, kOnFront, kUp, around(0.0f, 0.0f, 0.36f, 8), 0.02f); });
	}
	b.use(bare, true);
	b.slab(side({ { 4.9f, 5.1f }, { 5.3f, 5.1f }, { 5.3f, 6.6f }, { 4.9f, 6.6f } }), 5.7f, 7.9f, 0.05f);
	// The engine's deck: a grille in a frame; the tail with a roll of canvas.
	b.use(dark);
	b.box(X(-14.8f), X(-10.4f), -3.5f, 3.5f, 6.3f + up, 6.62f + up, 0.05f);
	b.use(bare);
	b.frame(X(-14.9f), X(-10.3f), -3.6f, 3.6f, 6.45f + up, 0.42f, 0.3f);
	for (int i = 0; i < 5; ++i)
		b.box(X(-14.3f), X(-10.9f), -2.75f + 1.25f * static_cast<float>(i), -2.25f + 1.25f * static_cast<float>(i), 6.55f + up, 6.85f + up, 0.06f);
	b.use(sand);
	b.plaque({ X(-15.4f), 0.0f, 4.0f + up }, kOnBack, kUp, 6.4f, 1.1f, 0.2f, 0.06f);
	b.use(dead ? kTrim : kTailRed, true);
	b.plaque({ X(-15.4f), 4.4f, 4.6f + up }, kOnBack, kUp, 0.6f, 0.6f, 0.18f, 0.05f);
	if (dead) // where the turret stood: a black pit, its torn rim, what burnt in it
	{
		b.use(bare);
		b.turned({ X(-2.6f), 0.0f, 7.0f }, { X(-2.6f), 0.0f, 7.6f }, { { 0.0f, 4.5f }, { 0.7f, 4.4f }, { 1.0f, 4.1f }, { 1.0f, 3.7f }, { 0.55f, 3.6f } }, 18, false);
		b.use(kHollow);
		b.plaque({ X(-2.6f), 0.0f, 7.22f }, kOnTop, kLeft, around(0.0f, 0.0f, 3.65f, 16), 0.04f);
		b.use(dark);
		for (int i = 0; i < 6; ++i)
		{
			const float a = 1.05f * static_cast<float>(i) + 0.4f, l = 1.4f + 0.5f * static_cast<float>(i % 3);
			b.rod({ X(-2.6f) + 3.4f * std::cos(a), 3.4f * std::sin(a), 7.2f }, { X(-2.6f) + (3.4f - l) * std::cos(a + 0.3f), (3.4f - l) * std::sin(a + 0.3f), 7.7f + 0.2f * static_cast<float>(i % 2) }, 0.16f, 5);
		}
		b.fit = nullptr;
		crawler(b, true, s);
		b.on("LINKL", "DESTROYED01"); // links that came off
		b.use({ 0.16f, 0.13f, 0.11f, 0.8f });
		b.box(6.0f, 8.6f, 6.2f, 8.4f, 4.25f, 4.5f, 0.06f);
		b.on("LINKR", "DESTROYED02");
		b.use({ 0.16f, 0.13f, 0.11f, 0.8f });
		b.box(-8.0f, -5.0f, -8.4f, -6.2f, 4.25f, 4.5f, 0.06f);
		return;
	}
	crawler(b, false, 0.0f);
	// The turret, cast in one piece.
	b.on("TURRET", "TURRET01", "TURRET01");
	auto cast = [](float x0, float x1, float half, float z) {
		Ring g;
		for (int i = 0; i < 20; ++i)
		{
			const float a = 0.314159f * static_cast<float>(i), c = std::cos(a), y = std::sin(a);
			g.push_back({ (x0 + x1) * 0.5f + (x1 - x0) * 0.5f * (c < 0.0f ? -1.0f : 1.0f) * std::pow(std::fabs(c), 0.8f), half * (y < 0.0f ? -1.0f : 1.0f) * std::pow(std::fabs(y), 0.8f), z });
		}
		return g;
	};
	b.use(brown);
	b.skin({ cast(-8.6f, 1.6f, 4.4f, 6.8f), cast(-9.5f, 2.5f, 5.35f, 7.4f), cast(-9.4f, 2.4f, 5.3f, 8.6f), cast(-8.6f, 1.6f, 4.8f, 10.0f), cast(-7.2f, 0.4f, 3.8f, 11.0f), cast(-5.6f, -1.0f, 2.4f, 11.4f) }, true, true, 0.8f);
	b.use(bare);
	b.box(-1.3f, 1.0f, -1.6f, 1.6f, 10.4f, 11.2f, 0.14f); // the sight's box
	b.turned({ -3.4f, 2.3f, 10.6f }, { -3.4f, 2.3f, 12.6f }, { { 0.0f, 1.75f }, { 0.55f, 1.8f }, { 0.6f, 2.0f }, { 0.85f, 2.0f }, { 1.0f, 1.7f } }, 14); // the cupola
	b.use(dark);
	for (int i = 0; i < 6; ++i)
	{
		const float a = 1.047f * static_cast<float>(i) + 0.3f;
		const V3 way = { std::cos(a), std::sin(a), 0.0f };
		b.plaque(V3{ -3.4f, 2.3f, 11.35f } + way * 1.72f, cross(kUp, way), kUp, 0.9f, 0.45f, 0.1f);
	}
	b.use(kPale);
	b.turned({ -3.4f, 2.3f, 12.55f }, { -3.4f, 2.3f, 12.85f }, { { 0.0f, 1.35f }, { 0.7f, 1.3f }, { 1.0f, 1.0f } }, 14);
	b.use(kHollow); // the other hatch stands open
	b.plaque({ -3.6f, -1.7f, 11.3f }, kOnTop, kLeft, around(0.0f, 0.0f, 1.25f, 14), 0.1f);
	b.use(bare);
	b.turned({ -4.9f, -1.7f, 12.7f }, { -4.6f, -1.7f, 12.75f }, { { 0.0f, 1.2f }, { 0.4f, 1.35f }, { 1.0f, 1.3f } }, 16);
	b.use(kDark);
	b.turned({ -4.62f, -1.7f, 12.75f }, { -4.52f, -1.7f, 12.76f }, { { 0.0f, 1.0f }, { 1.0f, 0.95f } }, 14);
	b.use(kGunmetal, true);
	b.rod({ -7.2f, 4.0f, 9.6f }, { -5.2f, 4.5f, 9.6f }, 0.14f, 5);
	b.use(kGunmetal);
	aerial(b, { -7.6f, -2.2f, 10.2f }, { -8.4f, -2.6f, 13.7f });
	b.on("PACKS", "HOUSECOLOR01");
	b.use(kTeam, true); // packs lashed to its flanks
	b.box(-5.1f, -3.25f, 5.0f, 6.65f, 7.5f, 9.4f, 0.3f);
	b.box(-3.15f, -1.2f, 5.0f, 6.65f, 7.5f, 9.4f, 0.3f);
	b.use(kTrim, true);
	for (float x : { -4.2f, -2.2f })
		b.box(x - 0.14f, x + 0.14f, 4.95f, 6.72f, 7.44f, 9.46f);
	b.on("GUN", "BARREL01", "BARREL01");
	b.use(bare);
	b.block({ { { 1.2f, -1.35f, 7.4f }, { 1.2f, 1.35f, 7.4f }, { 1.2f, 1.35f, 9.9f }, { 1.2f, -1.35f, 9.9f } }, { { 3.4f, -1.1f, 7.7f }, { 3.4f, 1.1f, 7.7f }, { 3.4f, 1.1f, 9.8f }, { 3.4f, -1.1f, 9.8f } }, { { 4.7f, -0.8f, 8.05f }, { 4.7f, 0.8f, 8.05f }, { 4.7f, 0.8f, 9.55f }, { 4.7f, -0.8f, 9.55f } } });
	b.turned({ 4.5f, 0.0f, 8.8f }, { 15.8f, 0.0f, 8.8f }, { { 0.0f, 0.62f }, { 0.44f, 0.58f }, { 0.45f, 0.70f }, { 0.52f, 0.70f }, { 0.53f, 0.56f }, { 0.96f, 0.50f }, { 1.0f, 0.50f }, { 1.0f, 0.34f }, { 0.93f, 0.30f } }, 16, false);
	b.use(kBore);
	b.turned({ 15.0f, 0.0f, 8.8f }, { 15.3f, 0.0f, 8.8f }, { { 0.0f, 0.36f }, { 1.0f, 0.36f } }, 10);
	b.on("SLEEVE", "HOUSECOLOR02", "BARREL01");
	b.use(kTeam);
	b.turned({ 4.8f, 0.0f, 8.8f }, { 8.2f, 0.0f, 8.8f }, { { 0.0f, 0.6f }, { 0.02f, 0.92f }, { 0.98f, 0.92f }, { 1.0f, 0.6f } }, 14);
	b.use(kTrim);
	for (int row = 0; row < 6; ++row)
		for (int i = 0; i < 2; ++i)
		{
			const float a = 1.0472f * static_cast<float>(row);
			const V3 way = { 0.0f, std::cos(a), std::sin(a) };
			b.plaque(V3{ 5.7f + 1.6f * static_cast<float>(i), 0.0f, 8.8f } + way * 0.9f, cross(kFore, way) * -1.0f, kFore, 0.34f, 0.8f, 0.05f);
		}
}

// ---- The tanker ----

void tankerWheel(Builder &b, const char *name, const char *joint, float x, float side, bool twin)
{
	b.on(name, joint);
	b.stamps = { { b.part, { x, side * (twin ? 4.55f : 4.6f), 2.5f }, side < 0.0f } };
	wheel(b, {}, 2.45f, twin ? 2.5f : 1.8f, Slots, { 0.72f, 0.72f, 0.70f, 0.3f, 0.3f });
}
void fuelTanker(Builder &b)
{
	b.metre = 0.32f;
	const Tint red = { 0.40f, 0.085f, 0.050f, 0.35f, 0.0f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.2f }, tin = { 0.52f, 0.54f, 0.55f, 0.30f, 0.45f }, polished = { 0.66f, 0.68f, 0.70f, 0.24f, 0.45f }, iron = { 0.20f, 0.20f, 0.20f, 0.6f, 0.2f }, gold = { 0.80f, 0.63f, 0.10f, 0.4f };
	// The trailer: an oval tank on two axles, a walk along its top with three manholes.
	b.on("TANK", "TRAILER");
	auto oval = [](float x, float k) { return Builder::oval(x, 0.0f, 11.3f, 6.6f * k, 4.75f * k, 5.0f * k, 2.7f, 28); };
	b.use(tin);
	b.skin({ oval(-49.0f, 0.86f), oval(-48.5f, 0.95f), oval(-47.6f, 1.0f), oval(-22.0f, 1.0f), oval(3.4f, 1.0f), oval(4.3f, 0.95f), oval(4.8f, 0.86f) }, true, true, 0.7f);
	b.use(polished);
	for (float x : { 1.6f, -13.8f, -30.2f, -46.0f }) // hoops round it
		b.skin({ oval(x - 0.35f, 1.0f), oval(x - 0.3f, 1.018f), oval(x + 0.3f, 1.018f), oval(x + 0.35f, 1.0f) }, false, false, 0.5f);
	b.use(polished, true); // rails along the walk
	b.box(-47.4f, 3.2f, 2.1f, 2.45f, 15.4f, 16.35f, 0.06f);
	b.use({ 0.42f, 0.44f, 0.42f, 0.5f, 0.3f, Kind::Deck });
	b.box(-47.2f, 3.0f, -2.1f, 2.1f, 15.4f, 16.08f);
	b.use(polished);
	for (float x : { -47.4f, 3.0f })
		b.box(x - 0.1f, x + 0.15f, -2.4f, 2.4f, 15.5f, 16.35f);
	for (float x : { -26.5f, -34.8f, -43.0f }) // manholes with their catches
	{
		b.use(polished);
		b.turned({ x, 0.0f, 16.0f }, { x, 0.0f, 16.5f }, { { 0.0f, 1.7f }, { 0.5f, 1.65f }, { 0.55f, 1.4f }, { 1.0f, 1.15f } }, 16);
		b.use(kTrim);
		b.box(x - 1.35f, x + 1.35f, -0.16f, 0.16f, 16.35f, 16.62f, 0.05f);
	}
	b.use(iron);
	for (float y : { 1.4f, -1.4f })
		b.rod({ -22.0f, y, 16.2f }, { 1.6f, y, 16.2f }, 0.16f, 6);
	b.use(iron, true); // the frame, landing legs, guards over the wheels
	b.box(-48.0f, 1.0f, 2.0f, 2.8f, 5.3f, 6.8f, 0.1f);
	b.slab({ { -46.2f, 5.0f }, { -32.6f, 5.0f }, { -33.6f, 6.6f }, { -45.4f, 6.6f } }, 1.2f, 5.6f, 0.08f);
	b.box(-12.6f, -11.8f, 2.6f, 3.4f, 1.3f, 6.6f, 0.06f);
	b.box(-13.0f, -11.4f, 2.2f, 3.8f, 1.0f, 1.35f, 0.06f);
	b.use(polished, true);
	b.box(-27.5f, -17.5f, 3.4f, 5.2f, 4.6f, 6.4f, 0.2f); // lockers for the hoses
	b.use(iron);
	b.rod({ -39.4f, -4.4f, 2.5f }, { -39.4f, 4.4f, 2.5f }, 0.3f, 6);
	b.box(-48.2f, -47.6f, -4.6f, 4.6f, 4.0f, 6.6f, 0.06f);
	b.box(-49.5f, -48.9f, -6.2f, 6.2f, 2.7f, 3.5f, 0.06f); // the bar behind
	b.use(iron, true);
	b.slab({ { -49.3f, 3.0f }, { -48.7f, 3.0f }, { -47.6f, 6.4f }, { -48.4f, 6.4f } }, 3.2f, 3.8f);
	b.use({ 0.70f, 0.70f, 0.68f, 0.4f });
	b.plaque({ -49.5f, 0.0f, 3.1f }, kOnBack, kUp, 12.0f, 0.62f, 0.05f);
	b.use(kTailRed);
	for (int i = 0; i < 6; ++i)
		b.plaque({ -49.55f, -5.0f + 2.0f * static_cast<float>(i), 3.1f }, kOnBack, kUp, { { -0.6f, -0.3f }, { 0.4f, -0.3f }, { 0.6f, 0.3f }, { -0.4f, 0.3f } }, 0.04f);
	squareLamp(b, { -48.2f, 3.8f, 5.2f }, kOnBack, 1.3f, 0.8f, kTailRed, kRear);
	b.use(polished); // valves and a ladder on its back
	b.turned({ -48.9f, 0.0f, 9.0f }, { -49.6f, 0.0f, 9.0f }, { { 0.0f, 1.2f }, { 0.5f, 1.2f }, { 0.6f, 0.8f }, { 1.0f, 0.7f } }, 12);
	for (float y : { 2.6f, 3.9f })
		b.rod({ -49.2f, y, 6.6f }, { -48.9f, y * 0.8f, 15.6f }, 0.12f, 5);
	for (int i = 0; i < 6; ++i)
		b.rod({ -49.2f, 3.9f - 0.1f * static_cast<float>(i), 7.4f + 1.4f * static_cast<float>(i) }, { -49.2f, 2.6f - 0.07f * static_cast<float>(i), 7.4f + 1.4f * static_cast<float>(i) }, 0.1f, 4);
	// What it warns of, in signs of gold on a dark field along each flank.
	for (float s : { 1.0f, -1.0f })
	{
		const V3 right = s > 0.0f ? kOnLeft : kFore;
		b.use({ 0.17f, 0.19f, 0.20f, 0.35f, 0.2f });
		b.plaque({ -22.0f, s * 6.5f, 10.8f }, right, kUp, 49.0f, 4.3f, 0.3f, 0.06f);
		b.use(gold);
		writing(b, { -22.0f, s * 6.8f, 10.8f }, right, kUp, 47.5f, 3.6f, "HFOTZCXBTWHOF");
		b.use({ 0.78f, 0.62f, 0.10f, 0.4f });
		b.plaque({ 3.3f, s * 6.5f, 8.0f }, right, kUp, { { -0.9f, 0.0f }, { 0.0f, -0.9f }, { 0.9f, 0.0f }, { 0.0f, 0.9f } }, 0.12f);
	}
	// The tractor: a long bonnet, a cab with a bed behind it, two chimneys.
	b.on("CAB", "CAB");
	b.use(iron, true);
	b.box(-3.0f, 24.0f, 1.6f, 2.5f, 3.9f, 5.2f, 0.08f);
	b.use(iron);
	b.box(-2.8f, 6.0f, -2.4f, 2.4f, 4.4f, 5.0f);
	b.turned({ 2.6f, 0.0f, 5.0f }, { 2.6f, 0.0f, 5.8f }, { { 0.0f, 2.5f }, { 0.8f, 2.6f }, { 1.0f, 2.3f } }, 16); // what the trailer rests on
	for (float x : { 0.1f, 5.8f, 20.7f })
		b.rod({ x, -4.0f, 2.5f }, { x, 4.0f, 2.5f }, 0.4f, 6);
	b.use(red);
	auto rib = [](float x, float y, float z0, float z1) { return Ring{ { x, -y, z0 }, { x, y, z0 }, { x, y, z1 - 0.9f }, { x, y - 0.35f, z1 - 0.25f }, { x, y - 1.1f, z1 }, { x, -y + 1.1f, z1 }, { x, -y + 0.35f, z1 - 0.25f }, { x, -y, z1 - 0.9f } }; };
	b.skin({ rib(16.6f, 4.3f, 4.4f, 10.6f), rib(20.0f, 4.0f, 4.4f, 10.0f), rib(24.6f, 3.6f, 4.0f, 9.0f), rib(25.2f, 3.4f, 4.0f, 8.6f) }, false, true, 0.6f);
	b.skin({ rib(11.0f, 4.7f, 4.6f, 13.2f), rib(11.2f, 4.9f, 4.6f, 13.6f), rib(15.6f, 4.9f, 4.6f, 13.5f), rib(16.3f, 4.8f, 4.6f, 13.0f), rib(17.6f, 4.75f, 4.6f, 10.9f) }, true, true, 0.6f);
	b.use(red, true); // wings, doors, steps
	{
		Line wing;
		Builder::arc(wing, 20.7f, 2.5f, 2.95f, 168.0f, 12.0f, 9);
		for (P2 p : { P2{ 25.3f, 3.2f }, P2{ 25.3f, 5.6f }, P2{ 24.4f, 6.6f }, P2{ 18.6f, 6.9f }, P2{ 16.8f, 5.4f } })
			wing.push_back(p);
		b.slab(wing, 3.2f, 5.75f, 0.22f);
	}
	b.use(shaded(red, 0.45f), true);
	for (float x : { 12.2f, 16.0f })
		b.plaque({ x, 4.9f, 8.6f }, kOnLeft, kUp, 0.12f, 7.4f, 0.03f);
	b.use(kSteel, true);
	b.plaque({ 12.9f, 4.9f, 8.6f }, kOnLeft, kUp, 0.8f, 0.24f, 0.14f, 0.04f);
	b.use({ 0.72f, 0.66f, 0.55f, 0.4f }, true); // a line along the bonnet
	b.plaque({ 14.1f, 4.9f, 7.6f }, kOnLeft, kUp, 3.6f, 0.4f, 0.04f);
	b.use(kTrim, true);
	pane(b, { 14.1f, 4.85f, 11.2f }, kOnLeft, kUp, 3.5f, 2.7f, false, 0.22f);
	const V3 rise = unit(V3{ -1.3f, 0.0f, 2.1f }), face = unit(cross(kOnFront, rise));
	b.use(kTrim, true);
	pane(b, V3{ 16.98f, 2.2f, 11.95f } + face * 0.06f, kOnFront, rise, 4.1f, 2.3f, false, 0.2f);
	b.use(red); // a visor, lamps on the roof
	b.slab({ { 15.8f, 12.95f }, { 17.5f, 12.7f }, { 17.5f, 12.95f }, { 15.8f, 13.4f } }, -4.6f, 4.6f, 0.05f);
	b.use(kAmber);
	for (float y : { -3.2f, -1.6f, 0.0f, 1.6f, 3.2f })
		b.box(15.0f, 15.6f, y - 0.3f, y + 0.3f, 13.4f, 13.85f, 0.08f);
	b.use(kChrome); // the radiator, the bumper
	b.plaque({ 25.2f, 0.0f, 6.4f }, kOnFront, kUp, 5.6f, 4.3f, 0.16f, 0.05f);
	b.use(kHollow);
	b.plaque({ 25.36f, 0.0f, 6.4f }, kOnFront, kUp, 4.9f, 3.6f, 0.03f);
	b.use(kChrome);
	for (int i = 0; i < 8; ++i)
		b.plaque({ 25.38f, -2.1f + 0.6f * static_cast<float>(i), 6.4f }, kOnFront, kUp, 0.16f, 3.6f, 0.08f);
	b.use(kChrome);
	b.plate({ { 24.4f, -5.6f }, { 25.4f, -5.6f }, { 25.9f, -4.4f }, { 25.9f, 4.4f }, { 25.4f, 5.6f }, { 24.4f, 5.6f } }, 1.9f, 3.4f, 0.12f);
	squareLamp(b, { 25.3f, 4.4f, 4.7f }, kOnFront, 1.4f, 0.9f, kHeadlamp, kBeam);
	b.use(kNumberPlate);
	b.plaque({ 25.9f, 0.0f, 2.65f }, kOnFront, kUp, 2.6f, 0.8f, 0.05f);
	b.use(kTrim);
	writing(b, { 25.95f, 0.0f, 2.65f }, kOnFront, kUp, 2.5f, 0.7f, "CXTO");
	b.use(kChrome, true); // tanks of its own, chimneys in their shields, mirrors
	b.turned({ 9.5f, 4.7f, 4.4f }, { 16.4f, 4.7f, 4.4f }, { { 0.0f, 1.3f }, { 0.02f, 1.45f }, { 0.98f, 1.45f }, { 1.0f, 1.3f } }, 14);
	b.turned({ 10.2f, 5.6f, 5.0f }, { 10.2f, 5.6f, 18.8f }, { { 0.0f, 0.5f }, { 0.06f, 0.75f }, { 0.56f, 0.75f }, { 0.6f, 0.38f }, { 0.97f, 0.38f }, { 1.0f, 0.44f }, { 1.0f, 0.3f }, { 0.94f, 0.0f } }, 12, false);
	b.use(kTrim, true);
	for (float x : { 11.4f, 14.6f })
		b.turned({ x - 0.2f, 4.7f, 4.4f }, { x + 0.2f, 4.7f, 4.4f }, { { 0.0f, 1.49f }, { 1.0f, 1.49f } }, 14, false);
	b.rod({ 16.4f, 4.8f, 12.2f }, { 17.0f, 6.6f, 12.0f }, 0.1f, 4);
	b.rod({ 16.4f, 4.8f, 10.2f }, { 17.0f, 6.6f, 10.4f }, 0.1f, 4);
	b.box(16.85f, 17.15f, 6.0f, 6.95f, 9.9f, 12.4f, 0.08f);
	b.use(iron, true);
	b.slab({ { -2.6f, 5.0f }, { 8.5f, 5.0f }, { 7.6f, 5.6f }, { -1.7f, 5.6f } }, 3.3f, 5.8f, 0.05f);
	b.smokes({ 10.2f, 5.6f, 18.8f }, 4.0f);
	b.smokes({ 10.2f, -5.6f, 18.8f }, 4.0f);
	const struct { const char *name, *joint; float x, side; } all[10] = { { "WHEEL1", "TIRE01", 20.7f, -1.0f }, { "WHEEL2", "TIRE02", 20.7f, 1.0f }, { "WHEEL3", "TIRE03", 5.8f, -1.0f }, { "WHEEL4", "TIRE04", 5.8f, 1.0f }, { "WHEEL5", "TIRE05", 0.1f, -1.0f }, { "WHEEL6", "TIRE06", 0.1f, 1.0f }, { "WHEEL7", "TIRE07", -42.2f, 1.0f }, { "WHEEL8", "TIRE08", -36.6f, -1.0f }, { "WHEEL9", "TIRE09", -42.2f, -1.0f }, { "WHEEL10", "TIRE10", -36.6f, 1.0f } };
	for (const auto &w : all)
		tankerWheel(b, w.name, w.joint, w.x, w.side, w.x < 20.0f);
}
}

const std::vector<Design> &designsCars()
{
	static const std::vector<Design> s_designs = {
		bright(1.37f, { "cvbmw", {}, {}, {}, [](Builder &b) { luxury(b, Sound, kSignal, kWine); }, false, false, 1024u }),
		bright(1.14f, { "cvbmw_d", {}, {}, {}, [](Builder &b) { luxury(b, AllFlat, kSignal, kWine); }, false, false, 1024u }),
		bright(1.04f, { "cvbmw_d1", {}, {}, {}, [](Builder &b) { luxury(b, NoseFlat, kSignal, kWine); }, false, false, 1024u }),
		bright(1.02f, { "cvbmw_d2", {}, {}, {}, [](Builder &b) { luxury(b, TailFlat, kSignal, kWine); }, false, false, 1024u }),
		bright(1.19f, { "cvbmw2", {}, {}, {}, [](Builder &b) { luxury(b, Sound, kLake, kLake, false, -1.0f); }, false, false, 1024u }),
		bright(0.98f, { "cvbmw2_d", {}, {}, {}, [](Builder &b) { luxury(b, AllFlat, kLake, kLake); }, false, false, 1024u }),
		bright(0.86f, { "cvbmw2_d1", {}, {}, {}, [](Builder &b) { luxury(b, NoseFlat, kLake, kLake); }, false, false, 1024u }),
		bright(0.95f, { "cvbmw2_d2", {}, {}, {}, [](Builder &b) { luxury(b, TailFlat, kLake, kLake); }, false, false, 1024u }),
		bright(1.20f, { "cvbmw3_d", {}, {}, {}, [](Builder &b) { luxury(b, AllFlat, kMoss, kMoss, true); }, false, false, 1024u }),
		bright(0.93f, { "cvbmw4", {}, {}, {}, [](Builder &b) { luxury(b, Sound, kSnow, kSlate); }, false, false, 1024u }),
		bright(0.95f, { "cvbmw4_d", {}, {}, {}, [](Builder &b) { luxury(b, AllFlat, kSnow, kSlate, true); }, false, false, 1024u }),
		bright(0.83f, { "cvbmw4_d1", {}, {}, {}, [](Builder &b) { luxury(b, NoseFlat, kSnow, kSlate); }, false, false, 1024u }),
		bright(0.78f, { "cvbmw4_d2", {}, {}, {}, [](Builder &b) { luxury(b, TailFlat, kSnow, kSlate); }, false, false, 1024u }),
		bright(1.19f, { "cvbug1", {}, {}, {}, [](Builder &b) { beetle(b, { 0.72f, 0.56f, 0.05f, 0.3f }); }, false, false, 1024u }),
		bright(1.39f, { "cvbug2", {}, {}, {}, [](Builder &b) { beetle(b, { 0.56f, 0.29f, 0.08f, 0.4f }, true); }, false, false, 1024u }),
		bright(1.13f, { "cvbug3", {}, {}, {}, [](Builder &b) { beetle(b, { 0.30f, 0.52f, 0.66f, 0.3f }); }, false, false, 1024u }),
		bright(1.35f, { "cvcamaro", {}, {}, {}, [](Builder &b) { wedge(b, Sound); }, false, false, 1024u }),
		bright(1.42f, { "cvcamaro_d", {}, {}, {}, [](Builder &b) { wedge(b, AllFlat); }, false, false, 1024u }),
		bright(1.52f, { "cvcamaro_d1", {}, {}, {}, [](Builder &b) { wedge(b, NoseFlat); }, false, false, 1024u }),
		bright(1.56f, { "cvcamaro_d2", {}, {}, {}, [](Builder &b) { wedge(b, TailFlat); }, false, false, 1024u }),
		bright(0.93f, { "cvcmpcar", {}, {}, {}, [](Builder &b) { compact(b, Sound); }, false, false, 1024u }),
		bright(1.07f, { "cvcmpcar_d", {}, {}, {}, [](Builder &b) { compact(b, AllFlat); }, false, false, 1024u }),
		bright(1.08f, { "cvcmpcar_d1", {}, {}, {}, [](Builder &b) { compact(b, NoseFlat); }, false, false, 1024u }),
		bright(1.02f, { "cvcmpcar_d2", {}, {}, {}, [](Builder &b) { compact(b, TailFlat); }, false, false, 1024u }),
		bright(1.14f, { "cvsedan01", {}, {}, {}, [](Builder &b) { saloon(b, Sound); }, false, false, 1024u }),
		bright(1.10f, { "cvsedan01_d", {}, {}, {}, [](Builder &b) { saloon(b, AllFlat); }, false, false, 1024u }),
		bright(1.06f, { "cvsedan01_d1", {}, {}, {}, [](Builder &b) { saloon(b, NoseFlat); }, false, false, 1024u }),
		bright(1.36f, { "cvsedan01_d2", {}, {}, {}, [](Builder &b) { saloon(b, TailFlat); }, false, false, 1024u }),
		bright(1.41f, { "cvsptcar01", {}, {}, {}, [](Builder &b) { tourer(b, Sound); }, false, false, 1024u }),
		bright(1.22f, { "cvsptcar01_d", {}, {}, {}, [](Builder &b) { tourer(b, AllFlat); }, false, false, 1024u }),
		bright(1.59f, { "cvsptcar01_d1", {}, {}, {}, [](Builder &b) { tourer(b, NoseFlat); }, false, false, 1024u }),
		bright(1.56f, { "cvsptcar01_d2", {}, {}, {}, [](Builder &b) { tourer(b, TailFlat); }, false, false, 1024u }),
		bright(1.45f, { "cvsuv01", {}, {}, {}, [](Builder &b) { offRoader(b, Sound); }, false, false, 1024u }),
		bright(1.05f, { "cvsuv01_d", {}, {}, {}, [](Builder &b) { offRoader(b, AllFlat); }, false, false, 1024u }),
		bright(1.21f, { "cvsuv01_d1", {}, {}, {}, [](Builder &b) { offRoader(b, NoseFlat); }, false, false, 1024u }),
		bright(1.33f, { "cvsuv01_d2", {}, {}, {}, [](Builder &b) { offRoader(b, TailFlat); }, false, false, 1024u }),
		bright(1.58f, { "cvsptcar02", {}, {}, {}, [](Builder &b) { hotRod(b); }, false, false, 1024u }),
		bright(0.92f, { "cvtaxi01", {}, {}, {}, [](Builder &b) { taxi(b, Sound, Dove); }, false, false, 1024u }),
		bright(0.82f, { "cvtaxi01_d", {}, {}, {}, [](Builder &b) { taxi(b, AllFlat, Dove); }, false, false, 1024u }),
		bright(0.99f, { "cvtaxi01_d1", {}, {}, {}, [](Builder &b) { taxi(b, NoseFlat, Dove); }, false, false, 1024u }),
		bright(0.98f, { "cvtaxi01_d2", {}, {}, {}, [](Builder &b) { taxi(b, TailFlat, Dove); }, false, false, 1024u }),
		bright(0.97f, { "cvtaxi02", {}, {}, {}, [](Builder &b) { taxi(b, Sound, Rusty); }, false, false, 1024u }),
		bright(1.79f, { "cvtaxi05", {}, {}, {}, [](Builder &b) { taxi(b, Sound, Night); }, false, false, 1024u }),
		bright(1.96f, { "cvlimo1", {}, {}, {}, [](Builder &b) { limousine(b, { "BOX01", 21.2f, -20.5f, 5.5f, 17.2f, -15.1f, 13.8f, 10.7f, -12.6f, -15.9f, 8.75f, { 5.3f, -0.7f, -6.7f }, kInk, kInk }); }, false, false, 1024u }),
		bright(0.86f, { "cvlimo2", {}, {}, {}, [](Builder &b) { limousine(b, { "BOX01", 19.0f, -19.5f, 5.1f, 15.4f, -14.3f, 12.4f, 9.6f, -11.8f, -14.9f, 8.25f, { 4.7f, -0.7f, -6.1f }, kSilver, kSilver }); }, false, false, 1024u }),
		bright(1.79f, { "cvlimo3", {}, {}, {}, [](Builder &b) { envoy(b, false); }, false, false, 1024u }),
		bright(1.46f, { "cvlimo3_d", {}, {}, {}, [](Builder &b) { envoy(b, true); }, false, false, 1024u }),
		bright(0.90f, { "cvlimo3_d1", {}, {}, {}, [](Builder &b) { envoyDead(b); }, false, false, 1024u }),
		bright(1.31f, { "cvshklimo", {}, {}, {}, [](Builder &b) { sheikhs(b, Unhurt); }, false, false, 1024u }),
		bright(1.29f, { "cvshklimo_d", {}, {}, {}, [](Builder &b) { sheikhs(b, Shot); }, false, false, 1024u }),
		bright(0.79f, { "cvshklimo_d1", {}, {}, {}, [](Builder &b) { sheikhs(b, Wrecked); }, false, false, 1024u }),
		bright(0.99f, { "cvscrpcar1", {}, {}, {}, [](Builder &b) { scrapCar(b); }, false, false, 1024u }),
		bright(1.13f, { "cvswatch01", {}, {}, {}, [](Builder &b) { micro(b); }, false, false, 1024u }),
		bright(1.08f, { "cveurovan1", {}, {}, {}, [](Builder &b) { stepVan(b, Seal); }, false, false, 1024u }),
		bright(1.05f, { "cveurovan2", {}, {}, {}, [](Builder &b) { stepVan(b, Watch); }, false, false, 1024u }),
		bright(1.94f, { "cveurovan3", {}, {}, {}, [](Builder &b) { stepVan(b, Raid); }, false, false, 1024u }),
		bright(1.38f, { "cvdblbus", {}, {}, {}, [](Builder &b) { doubleDecker(b, false); }, false, false, 2048u }),
		bright(1.52f, { "cvdblbus_d", {}, {}, {}, [](Builder &b) { doubleDecker(b, true); }, false, false, 2048u }),
		bright(1.08f, { "cvtourbus", {}, {}, {}, [](Builder &b) { coach(b, false); }, false, false, 2048u }),
		bright(0.96f, { "cvtourbus_d", {}, {}, {}, [](Builder &b) { coach(b, true); }, false, false, 2048u }),
		bright(1.33f, { "cvfiretck", {}, {}, {}, [](Builder &b) { fireEngine(b, false); }, false, false, 2048u }),
		bright(1.15f, { "cvfiretck_d", {}, {}, {}, [](Builder &b) { fireEngine(b, true); }, false, false, 2048u }),
		bright(1.27f, { "cvhumvee", {}, { "cvhumvee_d" }, {}, [](Builder &b) { peaceHumvee(b); }, false, false, 2048u }),
		bright(1.48f, { "cvtank", {}, { "cvtank_d" }, {}, [](Builder &b) { militiaTank(b, false); }, false, false, 2048u }),
		bright(1.34f, { "cvtank_d1", {}, {}, {}, [](Builder &b) { militiaTank(b, true); }, false, false, 2048u }),
		bright(1.16f, { "cvtanker", {}, {}, {}, [](Builder &b) { fuelTanker(b); }, false, false, 2048u }),
	};
	return s_designs;
}

}
}
}
