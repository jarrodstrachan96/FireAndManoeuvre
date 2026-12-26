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

// FILE: FamModelsTownsDesert.cpp ///////////////////////////////////////////////////
// Fire & Manoeuvre: the towns of the desert; see FamModel.h.
/////////////////////////////////////////////////////////////////////////////////

// GeneralsX @feature Jarrod Strachan 24/12/2026 New models: the towns of the desert.
#include "FamModelKitTowns.h"

namespace GeneralsX
{
namespace Graphics
{
namespace FamModel
{
namespace
{
// ---- What this city is built from ----

const Tint kMudRoof = { 0.45f, 0.35f, 0.21f, 0.95f, 0.0f, Plaster }, kDustRoof = { 0.42f, 0.395f, 0.285f, 0.95f, 0.0f, Plaster }, kTarRoof = { 0.215f, 0.22f, 0.20f, 0.95f, 0.0f, Deck, 0.33f, 0.335f, 0.30f, 1.4f }, kShade = { 0.075f, 0.06f, 0.05f, 0.9f, 0.0f, Plaster },
	kZinc = { 0.62f, 0.63f, 0.64f, 0.45f, 0.35f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.18f }, kPipe = { 0.60f, 0.585f, 0.55f, 0.5f, 0.2f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.35f }, kSlat = { 0.56f, 0.44f, 0.32f, 0.85f, 0.0f, Wood }, kGreenSlat = { 0.36f, 0.44f, 0.38f, 0.85f, 0.0f, Wood },
	kDarkWood = { 0.17f, 0.105f, 0.075f, 0.85f, 0.0f, Wood }, kClayPot = { 0.50f, 0.27f, 0.16f, 0.85f, 0.0f, Smooth }, kRopeBed = { 0.44f, 0.32f, 0.19f, 0.9f, 0.0f, Wood };

inline Tint toned(Tint t, float by) { t.r *= by; t.g *= by; t.b *= by; return t; }
inline float chanceOf(int i, int j) { const float s = std::sin(static_cast<float>(i) * 12.9898f + static_cast<float>(j) * 78.233f) * 43758.547f; return s - std::floor(s); }

// The outline of an arch about the middle of its foot. point: 0 round to 1 a gable; wide: a horseshoe, its jambs drawn in.
Line archOf(float w, float h, float point = 0.0f, bool wide = false, int n = 12)
{
	const float r = w * 0.5f, low = wide ? -0.5f : 0.0f, z = h - r * (1.0f + point * 0.35f), jamb = r * std::cos(low);
	Line l = { { -jamb, 0.0f }, { jamb, 0.0f } };
	for (int i = 0; i <= n; ++i)
	{
		const float a = low + (3.1415927f - low * 2.0f) * static_cast<float>(i) / static_cast<float>(n), s = std::sin(a), c = std::cos(a);
		l.push_back({ r * c, z + r * (1.0f + point * 0.35f) * (s > 0.0f ? s * (1.0f - point) + (1.0f - std::fabs(c)) * point : s) });
	}
	return l;
}
Line oblong(float w, float h) { return { { -w * 0.5f, 0.0f }, { w * 0.5f, 0.0f }, { w * 0.5f, h }, { -w * 0.5f, h } }; }
// The same shape grown by so much; its foot stays, or goes down with it.
Line wider(Line l, float by, bool foot = false)
{
	l = grown(l, by);
	if (!foot)
		l[0].y = l[1].y = 0.0f;
	return l;
}
// What stands out from a wall round an opening: from one outline to another. foot: across the bottom too.
void hoop(Builder &b, V3 at, V3 right, V3 up, const Line &in, const Line &out, float depth, bool foot = false)
{
	const V3 r = unit(right), u = unit(up), o = unit(cross(r, u));
	auto p = [&](P2 q, float d) { return at + r * q.x + u * q.y + o * d; };
	++b.shape;
	for (size_t i = foot ? 0u : 1u; i < in.size(); ++i)
	{
		const size_t j = (i + 1u) % in.size();
		b.face({ p(out[i], depth), p(out[j], depth), p(in[j], depth), p(in[i], depth) });
		b.face({ p(out[i], 0.0f), p(out[j], 0.0f), p(out[j], depth), p(out[i], depth) });
		b.face({ p(in[j], 0.0f), p(in[i], 0.0f), p(in[i], depth), p(in[j], depth) });
	}
}
void flatShape(Builder &b, V3 at, V3 right, V3 up, const Line &shape)
{
	const V3 r = unit(right), u = unit(up);
	Ring ring;
	for (P2 p : shape)
		ring.push_back(at + r * p.x + u * p.y);
	++b.shape;
	b.face(ring);
}
// Painted tiles: over a field from that corner on, in cells of about that size: a star of eight points, a light in its middle.
void mosaic(Builder &b, V3 corner, V3 right, V3 up, float w, float h, float cell, Tint ink, Tint heart, float star = 0.46f)
{
	const int n = std::max(static_cast<int>(std::lround(w / cell)), 1), m = std::max(static_cast<int>(std::lround(h / cell)), 1);
	const V3 r = unit(right), u = unit(up), o = unit(cross(r, u)), x = r * (w / static_cast<float>(n)), y = u * (h / static_cast<float>(m));
	const float s = std::min(w / static_cast<float>(n), h / static_cast<float>(m)) * star;
	const std::vector<Stamp> was = b.stamps;
	std::vector<Stamp> all;
	for (const Stamp &k : was)
		for (int i = 0; i < n; ++i)
			for (int j = 0; j < m; ++j)
				all.push_back({ k.part, k.move + b.turnedTo(x * static_cast<float>(i - n / 2) + y * static_cast<float>(j - m / 2)), k.flip });
	b.stamps = all;
	const V3 c = corner + x * (static_cast<float>(n / 2) + 0.5f) + y * (static_cast<float>(m / 2) + 0.5f);
	b.tint = ink;
	flatShape(b, c + o * 0.07f, r, u, { { 0.0f, -s }, { s, 0.0f }, { 0.0f, s }, { -s, 0.0f } });
	flatShape(b, c + o * 0.07f, r, u, { { -s * 0.7f, -s * 0.7f }, { s * 0.7f, -s * 0.7f }, { s * 0.7f, s * 0.7f }, { -s * 0.7f, s * 0.7f } });
	b.tint = heart;
	flatShape(b, c + o * 0.13f, r, u, { { 0.0f, -s * 0.48f }, { s * 0.48f, 0.0f }, { 0.0f, s * 0.48f }, { -s * 0.48f, 0.0f } });
	b.stamps = was;
}
// Squared blocks in courses that show in a wall, that share of them, in four tones. clear: where nothing stands before the wall.
void blocks(Builder &b, const WallSide &s, float a0, float a1, float z0, float z1, float long_, float high, Tint stone, P2 clear, float share = 1.0f, int seed = 1, float off = 0.07f, bool pier = false)
{
	const int wide = pier ? 1 : 2, tall = pier ? 4 : 2; // the open place: two by two, or four on top of each other
	const int n = std::max(static_cast<int>(std::lround((a1 - a0) / long_)), 1), m = std::max(static_cast<int>(std::lround((z1 - z0) / high)), 1);
	const float w = (a1 - a0) / static_cast<float>(n), h = (z1 - z0) / static_cast<float>(m);
	const bool was = b.loose;
	b.loose = true;
	for (int kind = 0; kind < 4; ++kind)
	{
		Spots at;
		size_t first = 0u;
		const int ci = std::clamp(static_cast<int>((clear.x - a0) / w), 0, std::max(n - 1 - wide, 0)), cj = std::clamp(static_cast<int>((clear.y - z0) / h), 0, std::max(m - tall, 0));
		for (int j = 0; j < m; ++j)
			for (int i = 0; i + (j & 1) < n; ++i)
			{
				const int own = i >= ci && i < ci + wide && j >= cj && j < cj + tall ? (i - ci) + (j - cj) * wide : -1; // (one of each tone there)
				if (own >= 0 ? own != kind : static_cast<int>(chanceOf(i + seed * 7, j + seed) * 4.0f) != kind || chanceOf(j + 5 * seed, i + 3) > share)
					continue;
				at.push_back({ a0 + w * (static_cast<float>(i) + ((j & 1) ? 1.0f : 0.5f)), z0 + h * (static_cast<float>(j) + 0.5f) });
				if (own >= 0)
					first = at.size() - 1u;
			}
		if (at.empty())
			continue;
		std::swap(at[0], at[first]);
		put(b, s, at);
		b.tint = toned(stone, 0.86f + 0.085f * static_cast<float>(kind));
		b.tint.blotch = 0.0f;
		b.tint.kind = Bare; // (no rain has run down the one they are all copies of)
		sheet(b, s.at(at[0].x, at[0].y, off), s.right, kUp, w - 0.35f, h - 0.3f);
	}
	b.use(stone);
	b.loose = was;
}

// ---- Walls and roofs ----

// Points added along a plan, so that its edge need not be straight.
Line stitched(const Line &plan, float step)
{
	Line l;
	for (size_t i = 0; i < plan.size(); ++i)
	{
		const P2 p = plan[i], q = plan[(i + 1u) % plan.size()];
		const int n = std::max(static_cast<int>(std::sqrt((q.x - p.x) * (q.x - p.x) + (q.y - p.y) * (q.y - p.y)) / step), 1);
		for (int k = 0; k < n; ++k)
		{
			const float t = static_cast<float>(k) / static_cast<float>(n);
			l.push_back({ p.x + (q.x - p.x) * t, p.y + (q.y - p.y) * t });
		}
	}
	return l;
}
// A wall round a roof, its top uneven and worn, the roof sunk behind it.
void parapet(Builder &b, const Line &plan, float z0, float z1, Tint cap, Tint inside, Tint roof, float sink, float thick, float out = 0.3f, float worn = 0.55f)
{
	const Line edge = stitched(plan, 7.5f);
	auto ring = [&](float by, float z, float rough) {
		Ring r = flat(grown(edge, by), z);
		for (size_t i = 0; i < r.size(); ++i)
			r[i].z -= rough * chanceOf(static_cast<int>(i), static_cast<int>(edge.size()));
		return r;
	};
	b.tint = cap;
	b.loft({ ring(0.0f, z0, 0.0f), ring(out, z0 + 0.25f, 0.0f), ring(out, z1 - 0.25f, worn), ring(out - 0.35f, z1, worn), ring(-thick + 0.3f, z1, worn), ring(-thick, z1 - 0.3f, worn) }, false, false);
	b.tint = inside;
	b.loft({ flat(grown(plan, -thick), z1 - 0.8f), flat(grown(plan, -thick), z1 - sink) }, false, false);
	b.tint = roof;
	++b.shape;
	b.face(flat(grown(plan, -thick), z1 - sink));
}
// Walls of mud and plaster on a thicker foot, ending in such a parapet.
void house(Builder &b, const Line &plan, float z0, float z1, Tint wall, Tint cap, Tint roof, float sink = 4.0f, float thick = 1.9f, float foot = 0.45f, float lip = 1.0f)
{
	b.tint = wall;
	if (foot > 0.0f)
		b.loft({ flat(grown(plan, foot), z0), flat(grown(plan, foot * 0.75f), z0 + 1.7f), flat(plan, z0 + 2.6f), flat(plan, z1 - lip) }, false, false);
	else
		b.loft({ flat(plan, z0), flat(plan, z1 - lip) }, false, false);
	parapet(b, plan, z1 - lip, z1, cap, wall, roof, sink, thick);
}
// One of an arcade: a wall of that thickness with openings that reach the ground; its back and its thickness are seen through them.
struct Opening { float a, w, h, point = 0.0f; bool wide = false; };
void arcade(Builder &b, const WallSide &s, float z0, float z1, float thick, const std::vector<Opening> &gaps, Tint wall, Tint inside)
{
	Line l = { { 0.0f, z0 } };
	std::vector<std::pair<size_t, size_t>> rims;
	for (const Opening &g : gaps)
	{
		const Line arch = archOf(g.w, g.h - z0, g.point, g.wide);
		rims.push_back({ l.size(), l.size() + arch.size() - 1u });
		l.push_back({ g.a + arch[0].x, z0 });
		for (size_t i = arch.size() - 1u; i >= 2u; --i)
			l.push_back({ g.a + arch[i].x, z0 + arch[i].y });
		l.push_back({ g.a + arch[1].x, z0 });
	}
	l.insert(l.end(), { { s.width, z0 }, { s.width, z1 }, { 0.0f, z1 } });
	auto p = [&](P2 q, float back) { return s.at(q.x, q.y, -back); };
	Ring front, rear;
	for (P2 q : l)
	{
		front.push_back(p(q, 0.0f));
		rear.insert(rear.begin(), p(q, thick));
	}
	++b.shape;
	b.tint = wall;
	b.face(front);
	b.tint = inside;
	b.face(rear);
	b.tint = wall;
	for (const auto &[from, to] : rims)
		for (size_t i = from; i < to; ++i)
			b.face({ p(l[i], 0.0f), p(l[i], thick), p(l[i + 1u], thick), p(l[i + 1u], 0.0f) });
}
// A rail of plaster round a wall: a ledge between two storeys.
void ledge(Builder &b, const Line &plan, float z, float tall, float out, Tint tint)
{
	b.tint = tint;
	b.loft({ flat(plan, z), flat(grown(plan, out), z + tall * 0.25f), flat(grown(plan, out), z + tall * 0.8f), flat(plan, z + tall) }, false, false);
}

// ---- Openings ----

// How the windows and the doors of a house are painted.
struct Paint
{
	Tint stucco, trim, leaf, door, field, ink, heart; // round a window; the ribs of an arch; its leaves; a door; tiles, what is painted on them
};
const V3 kEvening = { 1.0f, 0.78f, 0.42f };

// A window with a horseshoe arch in a field of stucco that steps in at half its height, two leaves in it. at: the middle of their feet.
void archWindow(Builder &b, const WallSide &s, const Spots &at, float w, float h, const Paint &c, uint32_t lamps = kAll)
{
	const V3 o = s.at(at[0].x, at[0].y), out = s.out();
	const Line hole = archOf(w, h, 0.0f, true, 10);
	put(b, s, at);
	b.tint = c.stucco;
	const float k = w * 0.5f;
	b.plaque(o, s.right, kUp, { { -k - 0.7f, -0.8f }, { k + 0.7f, -0.8f }, { k + 0.7f, h * 0.5f }, { k + 1.7f, h * 0.56f }, { k + 1.7f, h + 1.6f }, { -k - 1.7f, h + 1.6f }, { -k - 1.7f, h * 0.56f }, { -k - 0.7f, h * 0.5f } }, 0.4f);
	b.tint = kShade;
	flatShape(b, o + out * 0.43f, s.right, kUp, hole);
	b.tint = toned(c.stucco, 1.22f);
	hoop(b, o + out * 0.38f, s.right, kUp, hole, wider(hole, 0.6f), 0.5f);
	b.plaque(o - kUp * 0.7f, s.right, kUp, w + 1.9f, 0.6f, 1.3f);
	b.tint = c.leaf;
	const float leaf = w * 0.43f;
	for (float side : { -1.0f, 1.0f })
	{
		b.plaque(o + out * 0.42f + s.right * (side * leaf * 0.52f) + kUp * (h * 0.31f), s.right, kUp, leaf * 0.96f, h * 0.6f, 0.2f);
		b.plaque(o + out * 0.62f + s.right * (side * leaf * 0.52f) + kUp * (h * 0.31f), s.right, kUp, leaf * 0.5f, h * 0.44f, 0.1f);
	}
	b.plaque(o + out * 0.42f + kUp * (h * 0.78f), s.right, kUp, 0.3f, h * 0.36f, 0.22f);
	b.plaque(o + out * 0.42f + kUp * (h * 0.80f), s.right, kUp, w * 0.94f, 0.3f, 0.2f);
	put(b, s, at, lamps);
	if (!b.stamps.empty())
		shining(b, kEvening, [&] { flatShape(b, o + out * 0.48f, s.right, kUp, hole); });
	b.use(c.leaf);
}
// Two narrow arches side by side with a little column between them, shutters below, in a field of stucco or bare; at: the middle of the pair's foot.
void twinWindow(Builder &b, const WallSide &s, const Spots &at, float w, float h, const Paint &c, bool field, uint32_t lamps = kAll, float shutters = 0.62f)
{
	const V3 o = s.at(at[0].x, at[0].y), out = s.out();
	const float half = w * 0.5f, one = half * 0.80f;
	const Line hole = archOf(one, h, 0.0f, field, 8);
	put(b, s, at);
	if (field)
	{
		b.tint = c.stucco;
		b.plaque(o + kUp * (h * 0.52f), s.right, kUp, w + 6.0f, h + 5.0f, 0.3f);
		b.tint = toned(c.stucco, 1.28f);
		const Line frame = { { -half - 2.0f, -1.5f }, { half + 2.0f, -1.5f }, { half + 2.0f, h + 1.7f }, { -half - 2.0f, h + 1.7f } };
		hoop(b, o + out * 0.28f, s.right, kUp, frame, grown(frame, 0.55f), 0.3f, true);
	}
	const float base = field ? 0.3f : 0.0f;
	b.tint = field ? toned(c.stucco, 1.28f) : c.trim;
	b.plaque(o - kUp * 0.45f, s.right, kUp, w + 1.3f, 0.7f, base + 0.95f);
	for (float side : { -0.5f, 0.5f })
	{
		const V3 p = o + s.right * (side * half) + out * base;
		b.tint = kShade;
		flatShape(b, p + out * 0.06f, s.right, kUp, hole);
		b.tint = field ? toned(c.stucco, 1.28f) : c.trim;
		hoop(b, p, s.right, kUp, hole, wider(hole, half * 0.1f), 0.5f);
		b.tint = c.leaf;
		b.plaque(p + kUp * (h * shutters * 0.5f + 0.1f), s.right, kUp, one * (field ? 0.84f : 0.94f), h * shutters, 0.26f);
		b.tint = toned(c.leaf, 0.72f);
		b.plaque(p + out * 0.26f + kUp * (h * shutters * 0.5f + 0.1f), s.right, kUp, 0.18f, h * shutters, 0.06f);
	}
	put(b, s, at, lamps);
	if (!b.stamps.empty())
		shining(b, kEvening, [&] {
			for (float side : { -0.5f, 0.5f })
				sheet(b, o + s.right * (side * half) + out * (base + 0.1f) + kUp * (h * (shutters + 0.92f) * 0.5f), s.right, kUp, one * 0.62f, h * (0.92f - shutters));
		});
	b.use(c.leaf);
}
// Four panes in a white frame, a sill under it that has run down the wall.
void paneWindow(Builder &b, const WallSide &s, const Spots &at, float w, float h, Tint frame, uint32_t lamps = kAll)
{
	glaze(b, s, at, { w, h, 1, 1, frame, { 0.105f, 0.10f, 0.085f, 0.12f }, 0.7f }, lamps);
}
// Two leaves of planks with rows of studs and two rings; fanlight: panes from there up to the arch.
void leaves(Builder &b, V3 o, V3 right, float w, float h, const Line &arch, Tint wood, bool fanlight)
{
	const V3 r = unit(right), out = unit(cross(r, kUp));
	b.tint = kShade;
	flatShape(b, o + out * 0.04f, r, kUp, arch);
	const float top = fanlight ? h * 0.66f : h;
	b.tint = wood;
	for (float side : { -1.0f, 1.0f })
	{
		Line leaf;
		if (fanlight)
			leaf = { { -w * 0.225f, 0.0f }, { w * 0.225f, 0.0f }, { w * 0.225f, top }, { -w * 0.225f, top } };
		else
		{
			for (P2 p : arch) // (its half of the arch)
				if (side * p.x > -0.001f)
					leaf.push_back({ std::max(side * p.x * 0.97f, 0.07f) * side, p.y * 0.985f });
			const bool square = arch.size() == 4u;
			if (side > 0.0f)
			{
				leaf.insert(leaf.begin(), { 0.07f, 0.0f });
				if (square)
					leaf.push_back({ 0.07f, h * 0.985f });
			}
			else
			{
				leaf.insert(leaf.begin() + 1, { -0.07f, 0.0f });
				if (square)
					leaf.insert(leaf.begin() + 2, { -0.07f, h * 0.985f });
			}
		}
		b.plaque(o + out * 0.05f + r * (fanlight ? side * w * 0.236f : 0.0f), r, kUp, leaf, 0.26f);
	}
	b.tint = toned(wood, 0.66f); // straps, studs and the bar across
	for (float z : { 0.14f, 0.36f, 0.58f })
		b.plaque(o + out * 0.31f + kUp * (top * z), r, kUp, w * 0.88f, 0.42f, 0.09f);
	const std::vector<Stamp> was = b.stamps;
	std::vector<Stamp> all;
	for (const Stamp &k : was)
		for (int i = 0; i < 6; ++i)
			for (int j = 0; j < 2; ++j)
				all.push_back({ k.part, k.move + b.turnedTo(r * (w * 0.152f * static_cast<float>(i)) + kUp * (top * 0.22f * static_cast<float>(j))), k.flip });
	b.stamps = all;
	b.tint = kGunmetal;
	b.plaque(o + out * 0.31f - r * (w * 0.38f) + kUp * (top * 0.25f), r, kUp, { { -0.28f, 0.0f }, { 0.0f, -0.28f }, { 0.28f, 0.0f }, { 0.0f, 0.28f } }, 0.16f);
	b.stamps = was;
	for (float side : { -1.0f, 1.0f })
		b.plaque(o + out * 0.31f + r * (side * w * 0.09f) + kUp * (top * 0.66f), r, kUp, { { -0.42f, 0.0f }, { 0.0f, -0.62f }, { 0.42f, 0.0f }, { 0.0f, 0.5f } }, 0.34f);
	if (fanlight)
	{
		b.tint = { 0.15f, 0.21f, 0.27f, 0.12f };
		for (float side : { -1.0f, 1.0f })
			sheet(b, o + out * 0.1f + r * (side * w * 0.22f) + kUp * (h * 0.735f), r, kUp, w * 0.36f, h * 0.10f);
		b.tint = wood;
		b.plaque(o + out * 0.05f + kUp * (h * 0.80f), r, kUp, w * 0.94f, 0.5f, 0.26f);
		b.plaque(o + out * 0.05f + kUp * (h * 0.83f), r, kUp, 0.42f, h * 0.30f, 0.26f);
		shining(b, kEvening, [&] { sheet(b, o + out * 0.13f + kUp * (h * 0.735f), r, kUp, w * 0.8f, h * 0.10f); });
	}
}
// A great door in a field of painted tiles: w, h the arch; W, H the field.
void gate(Builder &b, const WallSide &s, float a, float w, float h, float W, float H, const Paint &c, bool fanlight = false, bool step = true, float cell = 1.9f)
{
	const V3 o = s.at(a, 0.0f), out = s.out();
	const Line arch = archOf(w, h), field = oblong(W, H), rim = oblong(W - 1.5f, H - 0.75f), inner = wider(arch, 0.85f);
	b.use(c.field);
	hoop(b, o, s.right, kUp, inner, archOf(w + 1.72f, h + 0.86f), 0.55f);
	b.plaque(o, s.right, kUp, field, 0.45f);
	b.tint = c.trim;
	hoop(b, o + out * 0.43f, s.right, kUp, rim, field, 0.35f);
	hoop(b, o + out * 0.43f, s.right, kUp, arch, inner, 0.6f);
	const float side = (W - 1.5f - w - 1.7f) * 0.5f, corner = W * 0.5f - 0.75f;
	const V3 q = o + out * 0.46f;
	for (float k : { -1.0f, 1.0f })
		mosaic(b, q + s.right * (k < 0.0f ? -corner : corner - std::max(side, 1.2f)), s.right, kUp, std::max(side, 1.2f), H - 3.0f, std::max(side, 1.2f) * 1.15f, c.ink, c.heart, 0.44f);
	mosaic(b, q + s.right * -corner + kUp * (H - 0.9f - cell), s.right, kUp, corner * 2.0f, cell, cell, c.ink, c.heart, 0.44f);
	leaves(b, o + out * 0.46f, s.right, w, h, arch, c.door, fanlight);
	b.tint = c.trim;
	if (step)
		b.plaque(o + kUp * 0.35f, s.right, kUp, W - 1.0f, 0.8f, 1.6f);
}
// A plain door in a frame, its leaf of planks.
void plankDoor(Builder &b, const WallSide &s, float a, float z, float w, float h, Tint wood, Tint frame, float rim = 1.0f)
{
	const V3 o = s.at(a, z);
	b.use(frame);
	hoop(b, o, s.right, kUp, oblong(w, h), oblong(w + rim * 2.0f, h + rim), 0.7f);
	leaves(b, o, s.right, w, h, oblong(w, h), wood, false);
	b.tint = frame;
	b.plaque(o + kUp * 0.3f, s.right, kUp, w + rim * 2.0f, 0.6f, 1.5f);
}
// Small, deep, dark: a hole in a thick wall with a frame.
void smallWindow(Builder &b, const WallSide &s, const Spots &at, float w, float h, Tint frame, Tint pane, uint32_t lamps = kAll)
{
	const V3 o = s.at(at[0].x, at[0].y), out = s.out();
	const Line hole = { { -w * 0.5f, -h * 0.5f }, { w * 0.5f, -h * 0.5f }, { w * 0.5f, h * 0.5f }, { -w * 0.5f, h * 0.5f } };
	put(b, s, at);
	b.tint = frame;
	hoop(b, o, s.right, kUp, hole, grown(hole, 0.7f), 0.55f, true);
	b.plaque(o - kUp * (h * 0.5f + 0.6f), s.right, kUp, w + 2.2f, 0.55f, 1.0f);
	b.tint = kShade;
	flatShape(b, o + out * 0.13f, s.right, kUp, hole);
	b.tint = pane;
	b.plaque(o + out * 0.12f, s.right, kUp, w * 0.80f, h * 0.88f, 0.12f);
	b.tint = toned(pane, 0.6f);
	b.plaque(o + out * 0.24f, s.right, kUp, 0.22f, h * 0.88f, 0.1f);
	put(b, s, at, lamps);
	if (!b.stamps.empty())
		lit(b, o + out * 0.3f, s.right, kUp, w * 0.7f, h * 0.7f);
	b.use(frame);
}

// ---- What hangs on the walls and stands on the roofs ----

// The rain's way down: a box under the edge of the roof, a pipe with its brackets, a spout. way: across and up the wall.
void downpipe(Builder &b, const WallSide &s, float a, float z, const Line &way, Tint tin = kPipe)
{
	const V3 o = s.at(a, z), r = s.right, out = s.out();
	b.tint = kZinc;
	auto ring = [&](float w, float d, float up) { return Ring{ o + r * (-w) + kUp * up, o + r * w + kUp * up, o + r * w + out * d + kUp * up, o + r * (-w) + out * d + kUp * up }; };
	b.block({ ring(0.7f, 1.3f, -3.0f), ring(2.4f, 2.4f, -1.4f), ring(2.4f, 2.4f, 0.0f) }, true, false);
	b.tint = kBore;
	++b.shape;
	Ring mouth = ring(2.2f, 2.2f, -0.35f);
	if (dot(cross(mouth[1] - mouth[0], mouth[2] - mouth[0]), kUp) < 0.0f)
		std::reverse(mouth.begin(), mouth.end());
	b.face(mouth);
	b.tint = tin;
	Ring line = { o + out * 0.8f - kUp * 2.8f };
	for (P2 p : way)
		line.push_back(s.at(p.x, p.y, 0.8f));
	line.push_back(s.at(way.back().x - 0.4f, way.back().y - 1.1f, 2.3f));
	pipe(b, line, 0.46f, 7);
	b.tint = kOldIron;
	const float from = way[way.size() - 2u].y, to = way.back().y;
	for (float t : { 0.12f, 0.5f, 0.86f })
		b.plaque(s.at(way.back().x, from + (to - from) * t), r, kUp, 1.7f, 0.5f, 1.35f);
}
// A cooler of pressed tin on legs, slats on the side to that way. x, y: its middle; z: the roof.
void cowl(Builder &b, float x, float y, float z, float w, float h, V3 way)
{
	const float k = w * 0.5f, z0 = z + h * 0.18f, z1 = z + h * 0.86f;
	b.tint = kOldIron;
	for (float i : { -0.42f, 0.42f })
		for (float j : { -0.42f, 0.42f })
			bar(b, { x + w * i, y + w * j, z }, { x + w * i, y + w * j, z0 + 0.1f }, 0.24f);
	b.tint = kZinc;
	b.loft({ rectAt(x - k * 0.7f, x + k * 0.7f, y - k * 0.7f, y + k * 0.7f, z0 - 0.7f), rectAt(x - k, x + k, y - k, y + k, z0), rectAt(x - k, x + k, y - k, y + k, z1), rectAt(x - 0.4f, x + 0.4f, y - 0.4f, y + 0.4f, z + h) }, true, true);
	b.loft({ rectAt(x - k - 0.25f, x + k + 0.25f, y - k - 0.25f, y + k + 0.25f, z1 - 0.3f), rectAt(x - k - 0.25f, x + k + 0.25f, y - k - 0.25f, y + k + 0.25f, z1 + 0.1f), rectAt(x - k + 0.1f, x + k - 0.1f, y - k + 0.1f, y + k - 0.1f, z1 + 0.35f) }, true, false);
	const V3 c = { x, y, (z0 + z1) * 0.5f };
	for (V3 to : { kFore, kLeft, kAft, kRight })
	{
		const V3 r = cross(kUp, to), o = c + to * k;
		const float tall = (z1 - z0) * 0.5f - 0.3f;
		if (dot(to, way) > 0.5f)
		{
			b.tint = kZinc;
			b.louvre(o, r, kUp, w * 0.86f, tall * 1.9f, 5, 0.34f);
			continue;
		}
		b.tint = toned(kZinc, 0.94f); // pressed to a point, so that it does not drum
		const V3 p[4] = { o - r * (k * 0.86f) - kUp * tall, o + r * (k * 0.86f) - kUp * tall, o + r * (k * 0.86f) + kUp * tall, o - r * (k * 0.86f) + kUp * tall }, tip = o + to * 0.5f;
		++b.shape;
		for (int i = 0; i < 4; ++i)
			b.face({ p[i] + to * 0.02f, p[(i + 1) % 4] + to * 0.02f, tip });
	}
}
// A flat cooler with sloping sides, fans and hatches in its lid.
void plenum(Builder &b, float x, float y, float z, float w, float d, float h, Tint tin = kZinc)
{
	const float i = w * 0.5f, j = d * 0.5f, in = std::min(h * 0.35f, w * 0.12f);
	b.tint = tin;
	b.loft({ rectAt(x - i + in, x + i - in, y - j + in, y + j - in, z), rectAt(x - i, x + i, y - j, y + j, z + h - 0.7f), rectAt(x - i, x + i, y - j, y + j, z + h) }, false, true);
	b.tint = toned(tin, 0.8f);
	const V3 c = { x, y, z + h };
	b.plaque(c + V3{ -w * 0.24f, d * 0.24f, 0.0f }, kFore, kLeft, w * 0.42f, d * 0.40f, 0.22f);
	b.tint = kGreyCase;
	b.louvre(c + V3{ w * 0.25f, -d * 0.22f, 0.0f }, kFore, kLeft, w * 0.36f, d * 0.42f, 4, 0.3f);
	for (float k : { -0.27f, 0.25f })
	{
		const V3 o = c + V3{ k * w, (k > 0.0f ? 0.25f : -0.24f) * d, 0.0f };
		const float r = std::min(w, d) * 0.17f;
		b.tint = kGreyCase;
		b.turned(o, o + kUp * 0.5f, { { 0.0f, r }, { 1.0f, r }, { 1.0f, r * 0.82f }, { 0.2f, r * 0.8f } }, 10, false);
		b.tint = kBore;
		Line disc;
		for (P2 p : around(0.0f, 0.0f, r * 0.8f, 8))
			disc.push_back(p);
		flatShape(b, o + kUp * 0.12f, kFore, kLeft, disc);
	}
}
// A crate of slats, for hens or a cooler.
void crateOf(Builder &b, float x, float y, float z, float w, float d, float h, Tint wood)
{
	const float i = w * 0.5f, j = d * 0.5f;
	b.use(kShade);
	b.box(x - i + 0.25f, x + i - 0.25f, y - j + 0.25f, y + j - 0.25f, z + 0.2f, z + h - 0.25f);
	b.tint = wood;
	for (float u : { 0.35f, h - 0.3f }) // its rims
		b.loft({ rectAt(x - i, x + i, y - j, y + j, z + u - 0.35f), rectAt(x - i, x + i, y - j, y + j, z + u + 0.3f) }, false, u > 1.0f);
	const int n = std::max(static_cast<int>(w / 1.05f), 3), m = std::max(static_cast<int>(d / 1.05f), 2);
	b.stamps.clear();
	for (int k = 0; k < n; ++k)
		for (float side : { 0.0f, 1.0f })
			b.stamps.push_back({ b.part, b.turnedTo({ w / static_cast<float>(n) * static_cast<float>(k), side * (d - 0.3f), 0.0f }) });
	b.box(x - i + 0.15f, x - i + 0.15f + w / static_cast<float>(n) * 0.55f, y - j, y - j + 0.3f, z + 0.5f, z + h - 0.4f);
	b.stamps.clear();
	for (int k = 0; k < m; ++k)
		for (float side : { 0.0f, 1.0f })
			b.stamps.push_back({ b.part, b.turnedTo({ side * (w - 0.3f), d / static_cast<float>(m) * static_cast<float>(k), 0.0f }) });
	b.box(x - i, x - i + 0.3f, y - j + 0.15f, y - j + 0.15f + d / static_cast<float>(m) * 0.55f, z + 0.5f, z + h - 0.4f);
	b.use(kShade); // gaps in the lid
	repeat(b, { w / static_cast<float>(n), 0.0f, 0.0f }, n);
	stripe(b, x - i + w / static_cast<float>(n) * 0.30f, x - i + w / static_cast<float>(n) * 0.72f, y - j + 0.5f, y + j - 0.5f, z + h + 0.06f);
	b.use(wood);
}
void jar(Builder &b, float x, float y, float z, float r, float h, Tint clay = kClayPot)
{
	b.tint = clay;
	b.turned({ x, y, z }, { x, y, z + h }, { { 0.0f, r * 0.5f }, { 0.3f, r * 0.95f }, { 0.5f, r }, { 0.75f, r * 0.62f }, { 0.88f, r * 0.42f }, { 1.0f, r * 0.62f }, { 1.0f, r * 0.45f }, { 0.9f, 0.05f } }, 9);
}
// Poles on a roof with the washing between them.
void clothesline(Builder &b, V3 from, V3 to, int n, float h = 5.4f)
{
	b.tint = kPole;
	for (V3 p : { from, to })
		bar(b, p, p + kUp * h, 0.2f);
	washing(b, from + kUp * (h - 0.4f), to + kUp * (h - 0.4f), n);
}
// A carpet hung over a parapet to air, or laid out: a field, a border, marks along it.
void carpet(Builder &b, V3 at, V3 right, V3 up, float w, float h, Tint field, Tint edge)
{
	b.use(edge);
	b.plaque(at, right, up, w, h, 0.3f);
	b.tint = field;
	b.plaque(at + unit(cross(right, up)) * 0.3f, right, up, w - 1.1f, h - 1.1f, 0.05f);
	const V3 q = at + unit(cross(right, up)) * 0.36f - unit(right) * (w * 0.5f - 0.9f) - unit(up) * (h * 0.5f - 0.9f);
	mosaic(b, q, right, up, w - 1.8f, h - 1.8f, std::min(w, h) - 1.8f, edge, toned(field, 1.5f), 0.42f);
}
// Cables slung along a wall, with their knots.
void cable(Builder &b, const WallSide &s, float a0, float z0, float a1, float z1, float sag)
{
	b.tint = kBlack;
	V3 last = s.at(a0, z0, 0.35f);
	for (int i = 1; i <= 4; ++i)
	{
		const float t = static_cast<float>(i) * 0.25f;
		const V3 p = s.at(a0 + (a1 - a0) * t, z0 + (z1 - z0) * t - sag * 4.0f * t * (1.0f - t), 0.35f);
		bar(b, last, p, 0.11f);
		last = p;
	}
}
// Plaster gone from a wall in a large piece: courses of brick, a rim; about that size.
void bare(Builder &b, const WallSide &s, float a, float z, float w, float h, Tint brick, int seed)
{
	Line rim;
	for (int i = 0; i < 20; ++i)
	{
		const float t = 6.2831853f * static_cast<float>(i) / 20.0f, k = 0.72f + 0.28f * chanceOf(i, seed) - (i % 5 == seed % 5 ? 0.24f : 0.0f), c = std::cos(t), u = std::sin(t);
		rim.push_back({ w * 0.55f * k * std::copysign(std::pow(std::fabs(c), 0.7f), c), h * 0.55f * k * std::copysign(std::pow(std::fabs(u), 0.7f), u) });
	}
	b.use(toned(brick, 0.62f));
	flatShape(b, s.at(a - 0.12f, z + 0.14f, 0.05f), s.right, kUp, rim);
	b.tint = brick;
	flatShape(b, s.at(a, z, 0.1f), s.right, kUp, rim);
}
// A line of a script nobody reads: joined at its foot, with teeth, tails and dots.
void scrawl(Builder &b, V3 at, V3 right, V3 up, float w, float h, int seed)
{
	const V3 r = unit(right), u = unit(up);
	const float t = h * 0.13f;
	auto stroke = [&](float x0, float y0, float x1, float y1) {
		const float dx = x1 - x0, dy = y1 - y0, l = std::max(std::sqrt(dx * dx + dy * dy), 1e-4f), nx = -dy / l * t * 0.5f, ny = dx / l * t * 0.5f;
		flatShape(b, at, r, u, { { x0 - nx * 0.7f, y0 - ny * 0.7f }, { x1 - nx, y1 - ny }, { x1 + nx, y1 + ny }, { x0 + nx * 0.7f, y0 + ny * 0.7f } });
	};
	float x = -w * 0.5f;
	const float low = -h * 0.2f;
	for (int i = 0; x < w * 0.5f - h * 0.3f; ++i)
	{
		const int kind = static_cast<int>(chanceOf(i, seed) * 5.0f);
		const float s = h * (0.32f + 0.22f * chanceOf(seed, i));
		if (kind == 4) // a gap, and a tail below the line
			stroke(x, low, x - s * 0.5f, low - h * 0.26f);
		else
			stroke(x, low, x + s, low);
		if (kind == 0 || kind == 3)
			stroke(x + s * 0.9f, low, x + s * 0.8f, low + h * (kind ? 0.32f : 0.68f));
		if (kind == 1)
		{
			stroke(x + s * 0.2f, low, x + s * 0.5f, low + h * 0.34f);
			stroke(x + s * 0.5f, low + h * 0.34f, x + s * 0.85f, low);
		}
		if (kind == 2 || kind == 3)
			flatShape(b, at, r, u, { { x + s * 0.4f - t * 0.6f, low + h * 0.55f }, { x + s * 0.4f, low + h * 0.55f - t * 0.7f }, { x + s * 0.4f + t * 0.6f, low + h * 0.55f }, { x + s * 0.4f, low + h * 0.55f + t * 0.7f } });
		x += s;
	}
}
// A painted board over a shop: a field, a border, two lines of that script.
void shopBoard(Builder &b, const WallSide &s, float a, float z, float w, float h, Tint field, Tint ink, int seed)
{
	b.use(ink);
	b.plaque(s.at(a, z), s.right, kUp, w, h, 0.5f);
	b.tint = field;
	b.plaque(s.at(a, z, 0.5f), s.right, kUp, w - 0.7f, h - 0.7f, 0.06f);
	b.tint = ink;
	scrawl(b, s.at(a, z + h * 0.04f, 0.62f), s.right, kUp, w * 0.82f, h * 0.72f, seed);
}

// What soldiers do to a roof: bags inside its wall, wire on top of it.
void manRoof(Builder &b, float x0, float x1, float y0, float y1, float roof, float top, float in = 3.0f)
{
	coils(b, ringOf(rect(x0 + 0.8f, x1 - 0.8f, y0 + 0.8f, y1 - 0.8f), top - 0.2f), 3.6f);
	const float w = (x1 - x0) * 0.30f, d = (y1 - y0) * 0.30f, cx = (x0 + x1) * 0.5f, cy = (y0 + y1) * 0.5f;
	sandbags(b, { x1 - in, cy - d, roof }, { x1 - in, cy + d, roof });
	sandbags(b, { x0 + in, cy - d, roof }, { x0 + in, cy + d, roof });
	sandbags(b, { cx - w, y1 - in, roof }, { cx + w, y1 - in, roof });
	sandbags(b, { cx - w, y0 + in, roof }, { cx + w, y0 + in, roof });
}

// ---- The newer streets: garages, shops, blocks of flats ----

// The lower part of a hall with a bay let into both its long sides, from dx0 to dx1, as high as the lintel.
void letIn(Builder &b, float x0, float x1, float y0, float y1, float dx0, float dx1, float deep, float lintel, float top, Tint wall)
{
	b.tint = wall;
	b.loft({ flat({ { x0, y0 }, { dx0, y0 }, { dx0, y0 + deep }, { dx1, y0 + deep }, { dx1, y0 }, { x1, y0 }, { x1, y1 }, { dx1, y1 }, { dx1, y1 - deep }, { dx0, y1 - deep }, { dx0, y1 }, { x0, y1 } }, -0.2f), flat({ { x0, y0 }, { dx0, y0 }, { dx0, y0 + deep }, { dx1, y0 + deep }, { dx1, y0 }, { x1, y0 }, { x1, y1 }, { dx1, y1 }, { dx1, y1 - deep }, { dx0, y1 - deep }, { dx0, y1 }, { x0, y1 } }, lintel) }, false, false);
	b.loft({ rectAt(x0, x1, y0, y1, lintel), rectAt(x0, x1, y0, y1, top) }, true, false);
}
const float kHall[4] = { -21.0f, 21.0f, -18.1f, 18.1f };

// A garage of mud bricks: a rolling door on two sides, one of them nailed shut in every wall; coolers on its tarred roof.
void garage(Builder &b, Tint brick, Tint cap, Tint slats)
{
	begin(b);
	b.gives(25.0f, 14.0f, 17.0f);
	b.gives(-22.0f, -17.0f, 16.0f);
	b.gives(-8.0f, 21.0f, 11.0f);
	const float x0 = kHall[0], x1 = kHall[1], y0 = kHall[2], y1 = kHall[3], dx0 = -5.6f, dx1 = 10.4f, roof = 24.8f;
	const Line plan = rect(x0, x1, y0, y1);
	const WallSide side[4] = { sideOf(Front, x0, x1, y0, y1), sideOf(Left, x0, x1, y0, y1), sideOf(Back, x0, x1, y0, y1), sideOf(Right, x0, x1, y0, y1) };
	letIn(b, x0, x1, y0, y1, dx0, dx1, 2.6f, 17.6f, 27.4f, brick);
	parapet(b, plan, 27.2f, 28.5f, cap, brick, kTarRoof, 28.5f - roof, 1.8f);
	b.tint = toned(cap, 0.62f);
	b.loft({ flat(grown(plan, 0.7f), -0.2f), flat(grown(plan, 0.7f), 0.7f), flat(grown(plan, 0.1f), 1.3f) }, false, false);
	for (int i = 0; i < 4; ++i)
	{
		const WallSide &s = side[i];
		if (i % 2 == 0) // a window under a lintel of wood
		{
			b.tint = toned(cap, 0.95f);
			const Line hole = { { -5.0f, -4.7f }, { 5.0f, -4.7f }, { 5.0f, 4.7f }, { -5.0f, 4.7f } };
			hoop(b, s.at(18.1f, 13.4f), s.right, kUp, hole, grown(hole, 0.8f), 0.6f, true);
			b.plaque(s.at(18.1f, 8.0f), s.right, kUp, 13.4f, 1.1f, 1.5f, 0.2f);
			b.tint = kOldWood;
			b.plaque(s.at(18.6f, 19.5f), s.right, kUp, 17.0f, 1.4f, 0.8f);
			b.tint = { 0.12f, 0.135f, 0.115f, 0.12f };
			sheet(b, s.at(18.1f, 13.4f, 0.08f), s.right, kUp, 10.0f, 9.4f);
			b.tint = { 0.38f, 0.37f, 0.33f, 0.6f, 0.0f, Plaster };
			b.plaque(s.at(18.1f, 13.4f, 0.06f), s.right, kUp, 0.55f, 9.4f, 0.35f);
			b.plaque(s.at(18.1f, 13.0f, 0.06f), s.right, kUp, 10.0f, 0.55f, 0.32f);
			lit(b, s.at(18.1f, 13.4f, 0.1f), s.right, kUp, 9.6f, 9.0f);
			b.tint = kOldIron; // bars before it
			repeat(b, s.right * 2.5f, 4);
			bar(b, s.at(14.35f, 8.6f, 0.75f), s.at(14.35f, 18.0f, 0.75f), 0.13f);
			b.use(brick);
			nailed(b, s, { { 18.1f, 13.4f } }, 10.0f, 9.4f);
			bare(b, s, i ? 30.6f : 6.4f, 21.0f, 9.0f, 4.0f, { 0.42f, 0.28f, 0.19f, 0.92f, 0.0f, Brick, 0.36f, 0.31f, 0.25f }, i + 3);
			continue;
		}
		const bool left = i == 1;
		const float a0 = left ? x1 - dx1 : dx0 - x0, a1 = left ? x1 - dx0 : dx1 - x0, m = (a0 + a1) * 0.5f, w = a1 - a0;
		shutter(b, s.at(m, 0.2f, -2.6f), s.right, w, 17.4f, slats);
		b.tint = kDirtyConcrete;
		b.plaque(s.at(m, 0.3f, -2.6f), s.right, kUp, w, 0.7f, 3.4f);
		b.tint = toned(slats, 0.7f); // smears on it, a handle, a lock
		b.plaque(s.at(m, 1.4f, -2.3f), s.right, kUp, w * 0.96f, 1.4f, 0.22f);
		b.tint = kIron;
		b.plaque(s.at(m, 3.2f, -2.2f), s.right, kUp, 2.6f, 0.6f, 0.5f);
		b.tint = { 0.60f, 0.59f, 0.54f, 0.6f, 0.0f, Plaster, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f };
		hoop(b, s.at(m, 0.0f), s.right, kUp, oblong(w - 0.1f, 17.6f), oblong(w + 1.3f, 18.4f), 0.35f);
		b.tint = { 0.40f, 0.12f, 0.08f, 0.9f, 0.0f, Marking, brick.r, brick.g, brick.b }; // written on the wall, years ago
		scrawl(b, s.at(left ? m + 3.0f : m - 2.0f, 21.6f, 0.13f), s.right, kUp, 13.0f, 4.4f, i + 2);
		const float n = left ? 36.0f : 6.0f; // the opening nobody uses
		b.tint = cap;
		b.plaque(s.at(n, 10.4f), s.right, kUp, 8.6f, 9.0f, 0.35f);
		b.tint = { 0.47f, 0.30f, 0.21f, 0.75f, 0.1f, Scrap, 0.33f, 0.17f, 0.10f };
		b.plaque(s.at(n, 10.4f, 0.3f), s.right, kUp, 7.0f, 7.4f, 0.3f);
		b.tint = kOldWood;
		for (float z : { 7.9f, 12.8f })
			b.plaque(s.at(n, z, 0.6f), unit(s.right + kUp * (z > 9.0f ? 0.05f : -0.09f)), kUp, 8.2f, 0.9f, 0.25f);
		if (left)
			downpipe(b, s, x1 + 4.0f, 27.0f, { { 24.4f, 23.2f }, { 8.2f, 20.0f }, { 8.2f, 1.6f } });
		else
			downpipe(b, s, x1 - 4.0f, 27.0f, { { 18.0f, 23.2f }, { 34.6f, 20.0f }, { 34.6f, 1.6f } });
		cable(b, s, 1.0f, 22.6f, left ? 23.0f : 15.0f, 24.0f, 0.9f);
	}
	cowl(b, 11.9f, 0.6f, roof, 6.0f, 7.8f, kFore);
	plenum(b, -8.6f, 0.4f, roof, 7.4f, 7.6f, 4.2f);
	b.tint = kPipe;
	pipe(b, { { 9.2f, 0.6f, roof + 5.4f }, { 4.4f, 0.6f, roof + 5.4f }, { 0.6f, 0.6f, roof + 1.5f }, { -5.4f, 0.6f, roof + 1.5f } }, 0.5f, 7);
	b.tint = kRubber; // tyres left on the roof
	for (int i = 0; i < 3; ++i)
		b.turned({ -15.6f + 0.4f * static_cast<float>(i), -11.0f, roof + 1.1f * static_cast<float>(i) }, { -15.6f + 0.4f * static_cast<float>(i), -11.0f, roof + 1.1f * static_cast<float>(i + 1) }, { { 0.0f, 1.3f }, { 0.0f, 2.1f }, { 0.3f, 2.4f }, { 0.7f, 2.4f }, { 1.0f, 2.1f }, { 1.0f, 1.3f }, { 0.0f, 1.3f } }, 10, false);
	aerial(b, { -17.0f, 13.6f, roof }, 9.0f);

	teamBand(b, grown(plan, 0.5f), 24.9f, 1.9f, 1.7f);
	manRoof(b, x0, x1, y0, y1, roof, 28.5f);
	sandbags(b, { 14.0f, y1 + 2.0f, 0.0f }, { -14.0f, y1 + 2.0f, 0.0f });
	flagOfTheirs(b, { 0.0f, 0.0f, 21.4f });
}

// Sash windows in dark frames: a blind half drawn, a sill that the rain has washed black.
void sash(Builder &b, const WallSide &s, const Spots &at, float w, float h, uint32_t lamps, uint32_t blinds, Tint blind = { 0.50f, 0.47f, 0.40f, 0.9f }, Tint rim = kBlackFrame)
{
	glaze(b, s, at, { w, h, 0, 1, rim, { 0.11f, 0.12f, 0.12f, 0.12f }, 1.0f }, lamps, blinds, blind);
}
// A shop with a broad glazed entrance let into two sides, a dark moulding with a rusty stripe under its parapet.
void smallShop(Builder &b, Tint wall, Tint cap, Tint frame, bool twoCowls, int seed)
{
	begin(b);
	b.gives(25.0f, -13.0f, 17.0f);
	b.gives(-23.0f, 16.0f, 16.0f);
	b.gives(6.0f, -21.0f, 11.0f);
	const float x0 = kHall[0], x1 = kHall[1], y0 = kHall[2], y1 = kHall[3], dx0 = -2.6f, dx1 = 18.2f, roof = 25.2f, deep = 3.0f;
	const Line plan = rect(x0, x1, y0, y1);
	letIn(b, x0, x1, y0, y1, dx0, dx1, deep, 20.2f, 27.6f, wall);
	parapet(b, plan, 26.4f, 28.5f, cap, toned(wall, 0.9f), { 0.38f, 0.335f, 0.26f, 0.95f, 0.0f, Plaster }, 28.5f - roof, 1.8f, 0.5f);
	const Tint moulding = { 0.13f, 0.125f, 0.115f, 0.7f, 0.0f, Plaster }, stripe_ = { 0.38f, 0.235f, 0.14f, 0.85f, 0.0f, Plaster };
	b.tint = moulding;
	b.loft({ flat(plan, 22.4f), flat(grown(plan, 0.75f), 22.7f), flat(grown(plan, 0.75f), 24.9f), flat(plan, 25.2f) }, false, false);
	b.tint = stripe_;
	b.loft({ flat(grown(plan, 0.7f), 23.2f), flat(grown(plan, 0.95f), 23.3f), flat(grown(plan, 0.95f), 24.3f), flat(grown(plan, 0.7f), 24.4f) }, false, false);
	b.tint = { 0.45f, 0.33f, 0.22f, 0.92f, 0.0f, Plaster }; // splashed earth along the foot
	b.loft({ flat(grown(plan, 0.5f), -0.2f), flat(grown(plan, 0.4f), 1.0f), flat(grown(plan, 0.05f), 1.7f) }, false, false);
	for (int i = 0; i < 4; ++i)
	{
		const WallSide s = sideOf(static_cast<Facing>(i), x0, x1, y0, y1);
		auto on = [&](float a) { return i == 0 || i == 1 ? a : s.width - a; }; // the back and the right are the others turned about
		if (i % 2 == 0)
		{
			sash(b, s, { { on(6.0f), 14.0f } }, 5.8f, 13.2f, kAll, 1u);
			sash(b, s, { { on(19.0f), 16.0f }, { on(29.8f), 16.0f } }, 5.4f, 7.8f, 2u, 3u);
			nailed(b, s, { { on(6.0f), 14.0f }, { on(19.0f), 16.0f }, { on(29.8f), 16.0f } }, 5.6f, 8.6f);
			aircons(b, s, { { on(24.4f), 18.2f } });
			bare(b, s, on(12.6f), 5.0f, 7.4f, 5.6f, { 0.44f, 0.31f, 0.23f, 0.92f, 0.0f, Brick, 0.40f, 0.36f, 0.30f }, i + 2);
			b.tint = { frame.r * 0.7f, frame.g * 0.7f, frame.b * 0.7f, 0.9f, 0.0f, Marking, wall.r, wall.g, wall.b };
			scrawl(b, s.at(on(24.4f), 7.4f, 0.12f), s.right, kUp, 15.0f, 5.0f, seed + i);
			continue;
		}
		const float a0 = i == 1 ? x1 - dx1 : dx0 - x0, a1 = i == 1 ? x1 - dx0 : dx1 - x0;
		WallSide in = s;
		in.from = s.at(0.0f, 0.0f, -deep);
		shop(b, in, a0 + 0.5f, a1 - 0.5f, 0.9f, 19.4f, 4, i == 1 ? 1 : 2, frame, { 1.0f, 0.90f, 0.62f }, { 0.10f, 0.12f, 0.13f, 0.1f });
		b.tint = toned(cap, 0.7f);
		b.plaque(s.at((a0 + a1) * 0.5f, 0.4f, -deep), s.right, kUp, a1 - a0, 0.9f, deep + 0.9f);
		b.tint = toned(wall, 1.12f);
		hoop(b, s.at((a0 + a1) * 0.5f, 0.0f), s.right, kUp, oblong(a1 - a0, 20.2f), oblong(a1 - a0 + 1.4f, 21.0f), 0.35f);
		shopBoard(b, { s.at(0.0f, 0.0f, 0.9f), s.right, s.width }, (a0 + a1) * 0.5f, 23.8f, 17.4f, 3.6f, toned(frame, 0.62f), { 0.72f, 0.66f, 0.44f, 0.8f, 0.0f, Plaster }, seed + i);
		sash(b, s, { { i == 1 ? 34.6f : 7.4f, 13.6f } }, 6.6f, 13.0f, kAll, 1u);
		nailed(b, s, { { i == 1 ? 34.6f : 7.4f, 13.6f } }, 6.6f, 13.0f);
		nailed(b, s, { { (a0 + a1) * 0.5f, 11.0f } }, 17.0f, 13.0f);
		if (i == 1)
			downpipe(b, s, 7.8f, 26.9f, { { 3.4f, 22.0f }, { 1.3f, 21.0f }, { 1.3f, 1.6f } }, { 0.50f, 0.36f, 0.29f, 0.6f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.6f });
		else
			downpipe(b, s, 3.6f, 26.9f, { { 6.0f, 22.6f }, { 14.6f, 21.4f }, { 14.6f, 1.6f } }, { 0.50f, 0.36f, 0.29f, 0.6f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.6f });
	}
	b.tint = kPipe;
	if (twoCowls)
		for (float y : { 7.9f, -7.9f })
		{
			cowl(b, -4.4f, y, roof, 6.0f, 7.4f, kFore);
			b.tint = kPipe;
			pipe(b, { { -7.2f, y + 0.4f, roof + 5.2f }, { -10.6f, y + 0.4f, roof + 5.2f }, { -13.6f, y + 0.4f, roof + 1.5f }, { -19.4f, y + 0.4f, roof + 1.5f } }, 0.5f, 7);
		}
	else
	{
		cowl(b, 11.9f, -0.4f, roof, 6.0f, 7.4f, kFore);
		plenum(b, -8.4f, -0.7f, roof, 7.4f, 7.6f, 4.2f);
		b.tint = { 0.50f, 0.36f, 0.29f, 0.6f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.6f };
		pipe(b, { { 9.2f, -0.4f, roof + 5.2f }, { 5.6f, -0.4f, roof + 5.2f }, { 2.2f, -0.4f, roof + 1.5f }, { -5.2f, -0.4f, roof + 1.5f } }, 0.5f, 7);
	}
	b.tint = kGreyCase;
	b.plate(rect(8.0f, 13.6f, twoCowls ? -3.0f : -14.6f, twoCowls ? 3.0f : -9.4f), roof, roof + 1.0f, 0.2f); // a hatch
	b.tint = kOldIron;
	b.plaque({ 12.6f, twoCowls ? 0.0f : -12.0f, roof + 1.0f }, kFore, kLeft, 1.0f, 1.6f, 0.35f);

	teamBand(b, grown(plan, 0.8f), 25.2f, 1.9f, 1.6f);
	manRoof(b, x0, x1, y0, y1, roof, 28.5f);
	sandbags(b, { 17.0f, y1 + 2.0f, 0.0f }, { -2.0f, y1 + 2.0f, 0.0f });
	sandbags(b, { -2.0f, y0 - 2.0f, 0.0f }, { 17.0f, y0 - 2.0f, 0.0f });
	flagOfTheirs(b, { 7.95f, 0.0f, 23.8f });
}

// Five storeys of flats, the windows wherever a room needed one, a brown ledge above the ground floor, an entrance let in on two sides.
void flats(Builder &b, Tint wall, Tint cap, Tint band, Tint rim, bool frontPipes)
{
	begin(b);
	b.gives(20.0f, 26.0f, 34.0f);
	b.gives(-22.0f, -26.0f, 30.0f);
	const float x0 = -20.0f, x1 = 17.4f, y0 = -29.5f, y1 = 30.2f, top = 67.8f, roof = 64.7f, low = 14.6f, deep = 2.8f;
	const Line plan = rect(x0, x1, y0, y1);
	const float dx0[2] = { -17.8f, -18.4f }, dx1[2] = { -3.6f, -4.2f }; // the entrances: left, right
	b.tint = wall;
	const Line foot = { { x0, y0 }, { dx0[1], y0 }, { dx0[1], y0 + deep }, { dx1[1], y0 + deep }, { dx1[1], y0 }, { x1, y0 }, { x1, y1 }, { dx1[0], y1 }, { dx1[0], y1 - deep }, { dx0[0], y1 - deep }, { dx0[0], y1 }, { x0, y1 } };
	b.loft({ flat(foot, -0.2f), flat(foot, low) }, false, false);
	b.loft({ flat(plan, low), flat(plan, top - 2.2f) }, true, false);
	b.tint = band;
	b.loft({ flat(plan, 14.9f), flat(grown(plan, 1.1f), 15.4f), flat(grown(plan, 1.1f), 17.0f), flat(plan, 17.5f) }, false, false);
	b.tint = toned(band, 0.62f);
	b.loft({ flat(grown(plan, 1.0f), 16.0f), flat(grown(plan, 1.35f), 16.1f), flat(grown(plan, 1.35f), 16.6f), flat(grown(plan, 1.0f), 16.7f) }, false, false);
	b.tint = kBlackFrame;
	b.loft({ flat(plan, top - 3.0f), flat(grown(plan, 0.55f), top - 2.8f), flat(grown(plan, 0.55f), top - 1.9f) }, false, false);
	parapet(b, plan, top - 2.1f, top, cap, toned(wall, 0.92f), kTarRoof, top - roof, 1.7f, 0.85f, 0.25f);
	b.tint = toned(wall, 0.66f);
	b.loft({ flat(grown(plan, 0.4f), -0.2f), flat(grown(plan, 0.4f), 1.2f), flat(plan, 1.6f) }, false, false);
	const Tint curtain = { 0.52f, 0.235f, 0.08f, 0.9f };
	for (int i = 0; i < 4; ++i)
	{
		const WallSide s = sideOf(static_cast<Facing>(i), x0, x1, y0, y1);
		const bool turned = i >= 2;
		auto on = [&](float a) { return turned ? s.width - a : a; };
		if (i % 2 == 0)
		{
			const Spots tall = { { on(7.4f), 60.0f }, { on(7.4f), 42.6f }, { on(10.2f), 8.4f }, { on(24.8f), 25.2f }, { on(36.0f), 24.4f } }, half = { { on(38.6f), 59.6f }, { on(38.6f), 42.0f }, { on(39.0f), 8.6f }, { on(10.2f), 24.4f } }, small = { { on(51.6f), 61.2f }, { on(51.6f), 43.8f }, { on(51.6f), 10.6f } }, wide = { { on(50.8f), 24.8f } };
			sash(b, s, tall, 4.6f, 10.4f, i ? 0x9u : 0x16u, i ? 0x4u : 0x1u, { 0.36f, 0.38f, 0.37f, 0.9f }, rim);
			sash(b, s, half, 5.4f, 9.0f, i ? 0xau : 0x5u, 0xfu, { 0.52f, 0.50f, 0.42f, 0.9f }, rim);
			sash(b, s, small, 4.6f, 6.0f, 0x1u, 0x1u, curtain, rim);
			sash(b, s, wide, 7.0f, 10.6f, kAll, kAll, { 0.52f, 0.50f, 0.42f, 0.9f }, rim);
			nailed(b, s, tall, 4.8f, 9.6f, i ? 0x15u : 0x1au);
			nailed(b, s, half, 5.6f, 8.6f, i ? 0xdu : 0xbu);
			nailed(b, s, small, 4.6f, 6.0f, 0x2u);
			nailed(b, s, wide, 7.0f, 9.6f);
			aircons(b, s, { { on(44.6f), 57.4f }, { on(32.8f), 40.6f }, { on(17.0f), 23.0f } });
			bare(b, s, on(23.0f), 50.0f, 11.0f, 8.0f, { 0.42f, 0.30f, 0.23f, 0.92f, 0.0f, Brick, 0.42f, 0.38f, 0.33f }, i + 1);
			bare(b, s, on(30.0f), 6.4f, 9.0f, 6.4f, { 0.42f, 0.30f, 0.23f, 0.92f, 0.0f, Brick, 0.42f, 0.38f, 0.33f }, i + 6);
			bare(b, s, on(56.2f), 33.6f, 5.4f, 8.0f, { 0.42f, 0.30f, 0.23f, 0.92f, 0.0f, Brick, 0.42f, 0.38f, 0.33f }, i + 4);
			washing(b, s.at(on(turned ? 20.6f : 12.0f), 37.8f, 1.6f), s.at(on(turned ? 12.0f : 20.6f), 37.4f, 1.6f), 4);
			b.tint = kOldIron;
			for (float a : { 12.0f, 20.6f })
				bar(b, s.at(on(a), 37.6f, 0.0f), s.at(on(a), 37.6f, 1.9f), 0.16f);
			cable(b, s, on(1.0f), 34.6f, on(34.0f), 36.6f, 1.6f);
			if (frontPipes)
				downpipe(b, s, on(15.0f), 66.2f, { { on(16.4f), 61.2f }, { on(20.6f), 59.4f }, { on(20.6f), 1.6f } });
			continue;
		}
		const int k = i == 1 ? 0 : 1;
		const Spots half = { { on(20.0f), 59.6f }, { on(20.0f), 42.0f } }, small = { { on(31.0f), 61.2f }, { on(31.0f), 43.8f } }, tall = { { on(6.0f), 24.4f }, { on(17.4f), 25.2f } }, wide = { { on(29.6f), 24.8f }, { on(5.2f), 7.6f } };
		sash(b, s, half, 5.4f, 9.0f, i == 1 ? 0x2u : 0x1u, 0x3u, { 0.52f, 0.50f, 0.42f, 0.9f }, rim);
		sash(b, s, small, 4.6f, 6.0f, 0x1u, 0x1u, curtain, rim);
		sash(b, s, tall, 4.4f, 10.4f, i == 1 ? 0x2u : 0x1u, 0u, kBlind, rim);
		sash(b, s, wide, 5.8f, 10.2f, kAll, kAll, { 0.52f, 0.50f, 0.42f, 0.9f }, rim);
		nailed(b, s, half, 5.6f, 8.6f);
		nailed(b, s, tall, 4.6f, 9.6f);
		nailed(b, s, wide, 5.8f, 9.6f);
		aircons(b, s, { { on(26.0f), 57.6f } });
		const float a0 = i == 1 ? x1 - dx1[k] : dx0[k] - x0, a1 = i == 1 ? x1 - dx0[k] : dx1[k] - x0, m = (a0 + a1) * 0.5f;
		WallSide in = s;
		in.from = s.at(0.0f, 0.0f, -deep);
		shop(b, in, a0 + 0.4f, a1 - 0.4f, 0.8f, 13.6f, 3, 1, kWhiteFrame, { 1.0f, 0.88f, 0.60f }, { 0.11f, 0.13f, 0.14f, 0.1f });
		b.tint = kDirtyConcrete;
		b.plaque(s.at(m, 0.35f, -deep), s.right, kUp, a1 - a0, 0.8f, deep + 1.2f);
		if (!frontPipes)
			downpipe(b, s, on(2.6f), 66.0f, { { on(3.0f), 61.6f }, { on(11.6f), 60.4f }, { on(11.6f), 1.6f } });
		saucer(b, s.at(on(26.4f), 34.0f, 2.2f), s.out(), 2.2f);
	}
	if (frontPipes)
	{
		for (float x : { 10.0f, -8.6f })
			plenum(b, x, -20.0f, roof, 7.0f, 7.2f, 3.6f);
		for (float y : { 6.4f, 17.6f })
		{
			cowl(b, -9.4f, y, roof, 5.8f, 6.3f, kAft);
			b.tint = kPipe;
			pipe(b, { { -6.6f, y, roof + 4.4f }, { -2.4f, y, roof + 4.4f }, { 1.2f, y, roof + 1.4f }, { 15.4f, y, roof + 1.4f } }, 0.48f, 7);
		}
	}
	else
	{
		plenum(b, -0.8f, -14.4f, roof, 16.0f, 15.6f, 4.4f);
		for (float x : { 4.6f, -6.8f })
		{
			cowl(b, x, 17.2f, roof, 6.0f, 6.3f, kLeft);
			b.tint = kPipe;
			pipe(b, { { x + 0.6f, 14.4f, roof + 4.4f }, { x + 0.6f, 9.0f, roof + 4.4f }, { x + 0.6f, 5.6f, roof + 1.4f }, { x + 0.6f, -7.0f, roof + 1.4f } }, 0.48f, 7);
		}
	}
	aerial(b, { -15.4f, 25.6f, roof }, 8.4f);
	saucer(b, { 13.0f, 26.4f, roof + 2.6f }, { 1.0f, -0.6f, 0.0f }, 2.1f);

	teamBand(b, grown(plan, 0.9f), 64.7f, 1.8f, 1.6f);
	manRoof(b, x0, x1, y0, y1, roof, top);
	coils(b, { { x1 + 2.6f, y0 + 2.0f, 0.2f }, { x1 + 2.6f, y1 - 2.0f, 0.2f } });
	sandbags(b, { x1 - 21.0f, y1 + 2.0f, 0.0f }, { x0 + 2.0f, y1 + 2.0f, 0.0f });
	flagOfTheirs(b, { 0.0f, 0.0f, 63.5f });
}

// Shutters of planks before a window: closed, or folded back against the wall with the panes showing. at: the middle of its foot.
void shuttered(Builder &b, const WallSide &s, const Spots &at, float w, float h, Tint leaf, Tint stone, bool open, uint32_t lamps = kAll)
{
	const V3 o = s.at(at[0].x, at[0].y), out = s.out();
	put(b, s, at);
	b.tint = stone;
	hoop(b, o, s.right, kUp, oblong(w, h), oblong(w + 1.7f, h + 0.85f), 0.45f);
	b.plaque(o - kUp * 0.45f, s.right, kUp, w + 3.0f, 0.9f, 1.3f);
	b.tint = kShade;
	flatShape(b, o + out * 0.13f, s.right, kUp, oblong(w, h));
	const float l = w * 0.48f;
	if (open)
	{
		b.tint = { 0.14f, 0.15f, 0.15f, 0.12f };
		sheet(b, o + out * 0.17f + kUp * (h * 0.5f), s.right, kUp, w * 0.9f, h * 0.92f);
		b.tint = kWhiteFrame;
		b.plaque(o + out * 0.1f + kUp * (h * 0.5f), s.right, kUp, 0.5f, h * 0.94f, 0.25f);
		b.plaque(o + out * 0.1f + kUp * (h * 0.62f), s.right, kUp, w * 0.92f, 0.4f, 0.22f);
	}
	const float way = open ? w * 0.5f + 0.9f + l * 0.5f : l * 0.51f, off = open ? 0.46f : 0.12f;
	for (float side : { -1.0f, 1.0f })
	{
		const V3 c = o + out * off + s.right * (side * way) + kUp * (h * 0.5f);
		b.tint = leaf;
		b.plaque(c, s.right, kUp, l * 0.96f, h * 0.96f, 0.28f);
		b.tint = toned(leaf, 0.70f);
		for (float z : { -0.32f, 0.32f })
			b.plaque(c + out * 0.28f + kUp * (h * z), s.right, kUp, l * 0.9f, 0.55f, 0.14f);
	}
	put(b, s, at, lamps);
	if (!b.stamps.empty())
	{
		if (open)
			lit(b, o + out * 0.22f + kUp * (h * 0.5f), s.right, kUp, w * 0.88f, h * 0.9f);
		else
			shining(b, kEvening, [&] { b.plaque(o + out * 0.02f + kUp * (h * 0.5f), s.right, kUp, 0.4f, h * 0.9f, 0.32f); }); // through the chink
	}
	b.use(leaf);
}
// A house from before the war, of brick that shows wherever the plaster has let go: green shutters, white stone round the doors.
void oldHouse(Builder &b)
{
	begin(b);
	b.gives(27.0f, 15.0f, 18.0f);
	b.gives(-27.0f, -13.0f, 18.0f);
	b.gives(2.0f, -22.0f, 12.0f);
	const float x0 = -24.5f, x1 = 24.5f, y0 = -19.2f, y1 = 19.2f, top = 34.3f, roof = 31.8f;
	const Line plan = rect(x0, x1, y0, y1);
	const Tint wall = { 0.55f, 0.46f, 0.36f, 0.9f, 0.0f, Plaster, 0.42f, 0.26f, 0.18f, 2.3f }, brick = { 0.46f, 0.28f, 0.195f, 0.92f, 0.0f, Brick, 0.52f, 0.46f, 0.38f }, green = { 0.10f, 0.29f, 0.135f, 0.75f, 0.0f, Wood }, dull = { 0.13f, 0.225f, 0.18f, 0.8f, 0.0f, Wood }, brown = { 0.20f, 0.14f, 0.095f, 0.85f, 0.0f, Wood }, stone = { 0.70f, 0.68f, 0.62f, 0.8f, 0.0f, Plaster };
	house(b, plan, -0.2f, top, wall, { 0.70f, 0.58f, 0.42f, 0.9f, 0.0f, Plaster }, { 0.30f, 0.275f, 0.19f, 0.95f, 0.0f, Plaster }, top - roof, 1.3f, 0.35f, 0.9f);
	b.tint = toned(wall, 0.72f);
	b.tint.blotch = 0.0f;
	b.loft({ flat(grown(plan, 0.55f), -0.2f), flat(grown(plan, 0.55f), 2.4f), flat(grown(plan, 0.1f), 2.9f) }, false, false);
	for (int i = 0; i < 4; ++i)
	{
		const WallSide s = sideOf(static_cast<Facing>(i), x0, x1, y0, y1);
		auto on = [&](float a) { return i >= 2 ? s.width - a : a; };
		if (i % 2 == 0)
		{
			for (float a : { 3.0f, 35.4f })
				bare(b, s, on(a), i ? 13.0f : 17.0f, 6.4f, 19.0f, brick, i + static_cast<int>(a));
			bare(b, s, on(18.8f), 15.0f, 15.0f, 8.4f, brick, i + 8);
			bare(b, s, on(17.0f), 5.4f, 9.0f, 5.0f, brick, i + 11);
			b.tint = brick; // arches of brick over the tall ones
			for (float a : { 8.6f, 28.0f })
				hoop(b, s.at(on(a), 16.0f, 0.05f), s.right, kUp, archOf(6.4f, 8.2f), archOf(8.6f, 9.4f), 0.3f);
			shuttered(b, s, { { on(8.6f), 5.2f }, { on(28.0f), 5.2f } }, 6.0f, 14.2f, green, stone, false, 1u);
			shuttered(b, s, { { on(7.6f), 24.2f }, { on(27.6f), 24.2f } }, 4.8f, 8.0f, dull, toned(stone, 0.86f), true, i ? 1u : 2u);
			nailed(b, s, { { on(8.6f), 12.0f }, { on(28.0f), 12.0f }, { on(7.6f), 28.0f } }, 6.0f, 11.0f);
			b.tint = { 0.24f, 0.26f, 0.26f, 0.6f, 0.2f, Plaster, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f }; // a rail before each
			for (float a : { 7.6f, 27.6f })
				for (float z : { 25.4f, 27.6f })
					b.plaque(s.at(on(a), z, 0.5f), s.right, kUp, 5.6f, 0.3f, 0.5f);
			b.tint = stone;
			b.plaque(s.at(on(18.4f), 21.4f), s.right, kUp, 4.4f, 1.1f, 0.3f);
			cable(b, s, on(0.6f), 21.8f, on(37.6f), 22.6f, 1.2f);
			continue;
		}
		bare(b, s, on(12.0f), 9.0f, 19.0f, 13.0f, brick, i + 3);
		bare(b, s, on(33.6f), 16.4f, 14.0f, 9.0f, brick, i + 5);
		bare(b, s, on(24.0f), 30.0f, 12.0f, 3.6f, brick, i + 7);
		bare(b, s, on(46.6f), 6.4f, 5.0f, 9.0f, brick, i + 9);
		shuttered(b, s, { { on(8.6f), 20.2f }, { on(25.2f), 20.2f } }, 5.2f, 9.0f, green, stone, false, i == 1 ? 2u : 1u);
		shuttered(b, s, { { on(41.0f), 20.2f } }, 4.6f, 9.0f, green, stone, true);
		shuttered(b, s, { { on(8.8f), 5.2f }, { on(41.0f), 5.2f } }, 4.6f, 8.8f, brown, toned(stone, 0.9f), true, i == 1 ? 1u : 2u);
		nailed(b, s, { { on(25.2f), 24.6f }, { on(41.0f), 24.6f }, { on(8.8f), 9.6f }, { on(41.0f), 9.6f } }, 5.2f, 7.6f);
		b.tint = stone;
		hoop(b, s.at(on(24.6f), 0.0f), s.right, kUp, oblong(6.8f, 13.6f), oblong(9.2f, 14.8f), 0.6f);
		b.tint = { 0.075f, 0.25f, 0.13f, 0.7f, 0.0f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.1f };
		b.plaque(s.at(on(24.6f), 7.2f), s.right, kUp, 6.8f, 12.8f, 0.25f);
		b.tint = toned(b.tint, 0.72f);
		for (float z : { 4.0f, 10.2f })
			hoop(b, s.at(on(24.6f), z - 2.4f, 0.23f), s.right, kUp, oblong(4.4f, 4.8f), wider(oblong(4.4f, 4.8f), 0.4f, true), 0.18f, true);
		b.tint = kSteel;
		b.plaque(s.at(on(26.8f), 6.6f, 0.25f), s.right, kUp, 0.4f, 0.9f, 0.4f);
		b.tint = stone;
		if (i == 1)
			b.plaque(s.at(on(24.6f), 0.5f), s.right, kUp, 9.6f, 1.0f, 1.6f, 0.2f);
		else
			for (int k = 0; k < 2; ++k) // steps
				b.plaque(s.at(on(24.6f), 0.9f - 0.5f * static_cast<float>(k)), s.right, kUp, 9.4f, 1.8f - static_cast<float>(k), 1.5f + 1.6f * static_cast<float>(k), 0.2f);
		downpipe(b, s, on(30.8f), 33.4f, { { on(30.8f), 28.0f }, { on(30.8f), 1.6f } }, { 0.47f, 0.42f, 0.37f, 0.6f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.45f });
		b.tint = kIron; // a lamp over the door
		bar(b, s.at(on(18.4f), 15.6f), s.at(on(18.4f), 16.2f, 1.8f), 0.16f);
		b.tint = { 0.76f, 0.72f, 0.58f, 0.4f };
		b.turned(s.at(on(18.4f), 15.0f, 1.8f), s.at(on(18.4f), 16.4f, 1.8f), { { 0.0f, 0.4f }, { 0.4f, 0.7f }, { 1.0f, 0.3f } }, 7);
	}
	const Tint dark = { 0.27f, 0.265f, 0.255f, 0.6f, 0.2f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f };
	plenum(b, 17.4f, -9.2f, roof, 4.8f, 4.8f, 2.3f, dark);
	plenum(b, -5.6f, 11.0f, roof, 4.8f, 4.8f, 2.3f, dark);
	plenum(b, -15.8f, 11.0f, roof, 4.8f, 4.8f, 2.3f, dark);
	clothesline(b, { 8.0f, -14.0f, roof }, { -8.0f, -14.0f, roof }, 6, 4.6f);
	saucer(b, { -19.8f, -13.8f, roof + 2.6f }, { 1.0f, 0.4f, 0.0f }, 2.0f);
	carpet(b, { 6.0f, 6.0f, roof + 0.05f }, kFore, kLeft, 9.0f, 5.4f, { 0.36f, 0.12f, 0.09f, 0.95f }, { 0.20f, 0.13f, 0.12f, 0.95f });

	teamBand(b, plan, 31.2f, 1.8f, 1.7f);
	manRoof(b, x0, x1, y0, y1, roof, top);
	sandbags(b, { x1 + 2.0f, -14.0f, 0.0f }, { x1 + 2.0f, 14.0f, 0.0f });
	sandbags(b, { 20.0f, y1 + 2.0f, 0.0f }, { 5.0f, y1 + 2.0f, 0.0f });
	flagOfTheirs(b, { 0.0f, 0.0f, 29.7f });
}

// A basin of stone on a tiled step, blue tiles round the water.
void well(Builder &b)
{
	begin(b);
	b.gives(9.0f, 7.0f, 7.0f);
	b.gives(-8.0f, -9.0f, 6.0f);
	const Tint stone = { 0.60f, 0.53f, 0.41f, 0.9f, 0.0f, Plaster }, cream = { 0.72f, 0.65f, 0.48f, 0.7f, 0.0f, Smooth }, maroon = { 0.23f, 0.12f, 0.085f, 0.6f, 0.0f, Plaster }, ochre = { 0.56f, 0.37f, 0.16f, 0.6f, 0.0f, Smooth }, turquoise = { 0.24f, 0.46f, 0.45f, 0.5f, 0.0f, Smooth }, pale = { 0.62f, 0.72f, 0.68f, 0.5f, 0.0f, Smooth };
	b.tint = cream;
	b.plate(rect(-16.0f, 16.0f, -16.0f, 16.0f), 0.0f, 2.0f, 0.15f);
	b.tint = maroon;
	b.frame(-12.95f, 12.95f, -12.95f, 12.95f, 1.98f, 0.35f, 0.12f);
	b.tint = stone;
	b.plaque({ 0.0f, 0.0f, 1.98f }, kFore, kLeft, 25.2f, 25.2f, 0.08f);
	for (int i = 0; i < 4; ++i)
	{
		const WallSide s = sideOf(static_cast<Facing>(i), -16.0f, 16.0f, -16.0f, 16.0f), t = sideOf(static_cast<Facing>(i), -9.3f, 9.3f, -9.3f, 9.3f), in = sideOf(static_cast<Facing>(i), -8.9f, 8.9f, -8.9f, 8.9f);
		const V3 inward = s.out() * -1.0f;
		b.use(cream);
		mosaic(b, s.at(0.0f, 2.0f), s.right, inward, 28.9f, 3.0f, 3.2f, maroon, ochre, 0.45f);
		mosaic(b, t.at(0.0f, 2.1f), t.right, kUp, 18.6f, 1.6f, 1.7f, maroon, cream, 0.46f);
		mosaic(b, in.at(0.0f, 6.74f), in.right, inward, 16.2f, 1.6f, 1.62f, { 0.10f, 0.29f, 0.30f, 0.45f, 0.0f, Smooth }, pale, 0.45f);
	}
	b.tint = cream;
	b.loft({ rectAt(-9.3f, 9.3f, -9.3f, 9.3f, 1.9f), rectAt(-9.3f, 9.3f, -9.3f, 9.3f, 3.9f) }, false, false);
	b.tint = stone;
	b.loft({ rectAt(-9.3f, 9.3f, -9.3f, 9.3f, 3.8f), rectAt(-10.5f, 10.5f, -10.5f, 10.5f, 4.2f), rectAt(-10.8f, 10.8f, -10.8f, 10.8f, 4.6f), rectAt(-10.8f, 10.8f, -10.8f, 10.8f, 6.2f), rectAt(-10.3f, 10.3f, -10.3f, 10.3f, 6.7f), rectAt(-9.0f, 9.0f, -9.0f, 9.0f, 6.7f) }, false, false);
	b.tint = turquoise;
	b.loft({ rectAt(-9.0f, 9.0f, -9.0f, 9.0f, 6.72f), rectAt(-7.2f, 7.2f, -7.2f, 7.2f, 6.72f), rectAt(-7.2f, 7.2f, -7.2f, 7.2f, 4.0f) }, false, false);
	b.tint = b.wear == Ruined ? Tint{ 0.33f, 0.27f, 0.18f, 0.95f, 0.0f, Earth } : Tint{ 0.13f, 0.34f, 0.47f, 0.05f };
	b.plates = 3.0f;
	stripe(b, -7.2f, 7.2f, -7.2f, 7.2f, 5.6f);
	b.plates = 1.25f;
	const bool was = b.hidden;
	b.hidden = was || b.wear != Whole;
	b.tint = { 0.52f, 0.72f, 0.80f, 0.08f }; // light on the ripples
	for (int i = 0; i < 9; ++i)
	{
		const float x = -5.8f + 11.6f * chanceOf(i, 3), y = -5.4f + 10.8f * chanceOf(i, 8), l = 0.6f + 0.8f * chanceOf(i, 5);
		b.stamps = { { b.part } };
		flatShape(b, { x, y, 5.66f }, kFore, kLeft, { { -0.16f, -l }, { 0.1f, -l * 0.4f }, { 0.2f, l * 0.5f }, { 0.05f, l }, { -0.1f, l * 0.3f } });
	}
	b.hidden = was;
	b.use(kOldWood); // a bucket on its rope, and jars waiting
	b.turned({ 9.4f, -4.4f, 6.7f }, { 9.4f, -4.4f, 8.9f }, { { 0.0f, 0.8f }, { 1.0f, 1.1f }, { 1.0f, 0.95f }, { 0.4f, 0.85f } }, 9);
	jar(b, 13.8f, -13.2f, 2.0f, 1.5f, 4.0f);
	jar(b, 11.0f, -14.0f, 2.0f, 1.2f, 3.2f, { 0.42f, 0.24f, 0.16f, 0.85f, 0.0f, Smooth });
	jar(b, -14.0f, 12.6f, 2.0f, 1.4f, 3.8f);
}

// ---- The old town: houses of plastered stone, painted tiles round their doors ----

// How one of these families is coloured.
struct Colours
{
	Tint wall, cap, roof, edge, light, dark; // edge: the mosaic round a low roof, light and dark the pebbles in it
	Paint paint;                             // its gates and windows
	Tint dado, dadoInk, dadoHeart;           // the tiles along its foot
	Tint pillar, pillarInk;                  // tiled pillars before a portal
	Tint slab, slabInk;                      // the slab on them
};
const Tint kPane = { 0.60f, 0.56f, 0.44f, 0.8f, 0.0f, Plaster };
const Colours kSandyHouse = {
	{ 0.62f, 0.50f, 0.30f, 0.9f, 0.0f, Plaster, 0.46f, 0.32f, 0.19f, 0.9f }, { 0.74f, 0.61f, 0.37f, 0.9f, 0.0f, Plaster }, kMudRoof, { 0.30f, 0.30f, 0.33f, 0.8f, 0.0f, Plaster }, { 0.50f, 0.50f, 0.50f, 0.7f, 0.0f, Plaster }, { 0.13f, 0.14f, 0.18f, 0.7f, 0.0f, Plaster },
	{ { 0.49f, 0.34f, 0.23f, 0.9f, 0.0f, Plaster }, { 0.60f, 0.62f, 0.62f, 0.7f, 0.0f, Plaster }, { 0.14f, 0.085f, 0.06f, 0.8f, 0.0f, Wood }, { 0.07f, 0.245f, 0.26f, 0.75f, 0.0f, Wood }, { 0.38f, 0.48f, 0.58f, 0.6f, 0.0f, Plaster }, { 0.11f, 0.20f, 0.34f, 0.5f, 0.0f, Plaster }, { 0.66f, 0.68f, 0.64f, 0.5f, 0.0f, Plaster } },
	{ 0.40f, 0.44f, 0.53f, 0.7f, 0.0f, Plaster }, { 0.13f, 0.17f, 0.31f, 0.6f, 0.0f, Plaster }, { 0.62f, 0.62f, 0.58f, 0.6f, 0.0f, Plaster },
	{ 0.42f, 0.49f, 0.56f, 0.7f, 0.0f, Plaster }, { 0.14f, 0.20f, 0.32f, 0.6f, 0.0f, Plaster }, { 0.60f, 0.48f, 0.45f, 0.85f, 0.0f, Plaster }, { 0.25f, 0.13f, 0.11f, 0.8f, 0.0f, Plaster } };
const Colours kGreenish = {
	{ 0.63f, 0.60f, 0.42f, 0.9f, 0.0f, Plaster, 0.44f, 0.37f, 0.24f, 0.9f }, { 0.74f, 0.71f, 0.53f, 0.9f, 0.0f, Plaster }, kDustRoof, { 0.41f, 0.235f, 0.18f, 0.8f, 0.0f, Plaster }, { 0.60f, 0.47f, 0.37f, 0.7f, 0.0f, Plaster }, { 0.21f, 0.10f, 0.08f, 0.7f, 0.0f, Plaster },
	{ { 0.52f, 0.33f, 0.245f, 0.9f, 0.0f, Plaster }, { 0.68f, 0.60f, 0.50f, 0.7f, 0.0f, Plaster }, { 0.17f, 0.095f, 0.06f, 0.8f, 0.0f, Wood }, { 0.28f, 0.135f, 0.075f, 0.75f, 0.0f, Wood }, { 0.56f, 0.40f, 0.33f, 0.6f, 0.0f, Plaster }, { 0.29f, 0.12f, 0.09f, 0.5f, 0.0f, Plaster }, { 0.70f, 0.64f, 0.52f, 0.5f, 0.0f, Plaster } },
	{ 0.55f, 0.46f, 0.43f, 0.7f, 0.0f, Plaster }, { 0.29f, 0.17f, 0.16f, 0.6f, 0.0f, Plaster }, { 0.68f, 0.62f, 0.52f, 0.6f, 0.0f, Plaster },
	{ 0.53f, 0.42f, 0.38f, 0.7f, 0.0f, Plaster }, { 0.28f, 0.16f, 0.14f, 0.6f, 0.0f, Plaster }, { 0.62f, 0.50f, 0.45f, 0.85f, 0.0f, Plaster }, { 0.27f, 0.14f, 0.11f, 0.8f, 0.0f, Plaster } };

// Painted tiles along the foot of a wall, a ledge on them.
void dado(Builder &b, const WallSide &s, float a0, float a1, float h, const Colours &c, float depth = 1.1f)
{
	const float m = (a0 + a1) * 0.5f, w = a1 - a0;
	b.use(c.dado);
	b.plaque(s.at(m, h * 0.5f - 0.1f), s.right, kUp, w, h + 0.2f, depth);
	b.tint = toned(c.dado, 0.72f);
	b.plaque(s.at(m, h - 0.2f), s.right, kUp, w + 0.1f, 0.7f, depth + 0.35f);
	b.plaque(s.at(m, 0.6f), s.right, kUp, w + 0.1f, 1.2f, depth + 0.2f);
	mosaic(b, s.at(a0 + 0.2f, 1.4f, depth), s.right, kUp, w - 0.4f, h - 2.2f, (h - 2.2f) * 0.5f, c.dadoInk, c.dadoHeart, 0.47f);
}
// A floor of large painted tiles in a pale bed.
void tiles(Builder &b, V3 corner, V3 right, V3 up, float w, float h, float cell, Tint tile, Tint ink, Tint heart)
{
	const V3 o = unit(cross(right, up));
	b.stamps.clear();
	const int n = std::max(static_cast<int>(std::lround(w / cell)), 1), m = std::max(static_cast<int>(std::lround(h / cell)), 1);
	const float x = w / static_cast<float>(n), y = h / static_cast<float>(m);
	for (int i = 0; i < n; ++i)
		for (int j = 0; j < m; ++j)
			b.stamps.push_back({ b.part, b.turnedTo(unit(right) * (x * static_cast<float>(i - n / 2)) + unit(up) * (y * static_cast<float>(j - m / 2))) });
	b.tint = tile;
	sheet(b, corner + unit(right) * (x * (static_cast<float>(n / 2) + 0.5f)) + unit(up) * (y * (static_cast<float>(m / 2) + 0.5f)) + o * 0.05f, right, up, x * 0.86f, y * 0.86f);
	b.use(tile);
	mosaic(b, corner + o * 0.05f, right, up, w, h, cell, ink, heart, 0.37f);
}
// A mat of such tiles before a door.
void tiledMat(Builder &b, float x0, float x1, float y0, float y1, const Colours &c)
{
	b.use({ 0.70f, 0.60f, 0.40f, 0.9f, 0.0f, Plaster });
	b.plate(rect(x0, x1, y0, y1), -0.2f, 0.55f, 0.1f);
	tiles(b, { x0 + 0.4f, y0 + 0.4f, 0.55f }, kFore, kLeft, x1 - x0 - 0.8f, y1 - y0 - 0.8f, 4.9f, c.dado, c.dadoInk, c.dadoHeart);
}

// The tall house: a gate in every wall, tiles along its foot. Stands with its middle a little to the left of the origin.
// joined: a wing hides the front's gate; mat: tiles before the gate on the right.
void tallHouse(Builder &b, const Colours &c, bool joined)
{
	const float x0 = -22.6f, x1 = 22.6f, y0 = -16.2f, y1 = 26.5f, top = 39.6f, roof = 34.6f;
	const Line plan = rect(x0, x1, y0, y1);
	house(b, plan, -0.2f, top, c.wall, c.cap, c.roof, top - roof, 1.8f, 0.0f);
	const P2 open[5] = { { 3.0f, 14.0f }, { 16.0f, 28.4f }, { 32.0f, 14.0f }, { 35.0f, 26.0f }, { 15.0f, 34.0f } }; // of each wall, and of the joined front
	for (int i = 0; i < 4; ++i)
	{
		const WallSide s = sideOf(static_cast<Facing>(i), x0, x1, y0, y1);
		blocks(b, s, 0.3f, s.width - 0.3f, joined && i == 0 ? 24.0f : 8.4f, 38.0f, 4.6f, 2.1f, c.wall, open[joined && i == 0 ? 4u : static_cast<size_t>(i)], 0.32f, i + 1);
		if (i == 0 || i == 2)
		{
			const float m = i ? 20.1f : 22.6f;
			const Spots panes = { { m - 11.0f, 28.4f }, { m + 11.0f, 28.4f } };
			paneWindow(b, s, panes, 5.6f, 6.4f, kPane, i ? 2u : 1u);
			nailed(b, s, panes, 6.0f, 6.4f, 1u);
			if (i == 0 && joined)
				continue;
			gate(b, s, m, 10.6f, 17.8f, 16.0f, 22.0f, c.paint, false, false);
			if (i == 0)
				dado(b, s, -1.1f, s.width + 1.1f, 8.0f, c);
			else
			{
				dado(b, s, -1.1f, m - 8.4f, 8.0f, c);
				dado(b, s, m + 8.4f, s.width + 1.1f, 8.0f, c);
			}
			continue;
		}
		if (i == 1)
		{
			gate(b, s, 22.6f, 12.2f, 21.0f, 19.4f, 25.5f, c.paint, false, false, 2.2f);
			archWindow(b, s, { { 6.4f, 22.4f }, { 37.8f, 22.4f } }, 5.0f, 10.4f, c.paint, 1u);
			const Spots panes = { { 6.6f, 12.4f }, { 37.8f, 12.4f } };
			paneWindow(b, s, panes, 4.8f, 5.0f, kPane, 2u);
			nailed(b, s, panes, 5.0f, 5.4f);
			nailed(b, s, { { 6.4f, 27.2f }, { 37.8f, 27.2f } }, 5.0f, 7.4f, 2u);
			dado(b, s, -1.1f, 12.6f, 8.0f, c);
			dado(b, s, 32.6f, s.width + 1.1f, 8.0f, c);
			continue;
		}
		gate(b, s, 25.6f, 11.0f, 18.4f, 16.8f, 22.4f, c.paint, false, false);
		archWindow(b, s, { { 7.0f, 7.8f }, { 27.0f, 24.6f } }, 5.0f, 9.6f, c.paint, 2u);
		paneWindow(b, s, { { 7.0f, 28.4f } }, 4.6f, 5.0f, kPane);
		nailed(b, s, { { 7.0f, 12.8f }, { 7.0f, 28.4f } }, 5.0f, 6.0f);
		dado(b, s, -1.1f, 17.0f, 8.0f, c);
		dado(b, s, 34.2f, s.width + 1.1f, 8.0f, c);
	}
	crateOf(b, -10.0f, 16.0f, roof, 3.6f, 7.5f, 3.3f, kSlat);
	clothesline(b, { 15.0f, -10.0f, roof }, { 15.0f, 10.0f, roof }, 7);
	carpet(b, { 23.2f, 14.6f, top - 3.6f }, kLeft, kUp, 6.4f, 7.0f, { 0.36f, 0.10f, 0.075f, 0.95f }, { 0.13f, 0.12f, 0.17f, 0.95f });
	jar(b, -17.6f, -11.4f, roof, 1.3f, 3.6f);
	jar(b, -14.8f, -12.0f, roof, 1.1f, 3.0f, { 0.42f, 0.24f, 0.16f, 0.85f, 0.0f, Smooth });
	b.use(kOldWood); // a hatch
	b.plate(rect(-4.6f, 1.6f, -9.6f, -4.0f), roof, roof + 0.9f, 0.15f);
	b.tint = kOldIron;
	for (float x : { -3.4f, 0.4f })
		stripe(b, x - 0.3f, x + 0.3f, -9.4f, -4.2f, roof + 0.96f);
	teamBand(b, plan, 33.6f);
}
// The low house: a room of arches under one end of its roof, a rim of pebbles round it. far: how far its back reaches (into the house it leans on).
void porchHouse(Builder &b, const Colours &c, float far)
{
	const float x0 = -31.0f, x1 = 31.0f, y0 = -13.5f, y1 = 19.1f, bx = -6.6f, by = -19.1f, eaves = 20.0f, top = 24.5f, roof = 21.0f, inner = 9.0f, thick = 1.7f;
	const bool joined = far < x0 - 1.0f;
	const Line plan = { { far, by }, { bx, by }, { bx, y0 }, { x1, y0 }, { x1, y1 }, { far, y1 } };
	const Tint inside = toned(c.wall, 0.84f);
	const WallSide front = sideOf(Front, x0, x1, y0, y1), left = sideOf(Left, x0, x1, y0, y1), back = sideOf(Back, x0, x1, by, y1), open = { { bx, y0, 0.0f }, kFore, x1 - bx }, block = sideOf(Right, x0, bx, by, y1), step = { { bx, by, 0.0f }, kOnFront, y0 - by };
	auto wall = [&](const WallSide &s) {
		++b.shape;
		b.face({ s.at(0.0f, -0.2f), s.at(s.width, -0.2f), s.at(s.width, eaves), s.at(0.0f, eaves) });
	};
	b.use(c.wall);
	for (const WallSide &s : { left, block, step })
		wall(s);
	if (!joined)
		wall(back);
	const Opening door = { 15.5f, 10.4f, 15.6f, 0.15f, true };
	const std::vector<Opening> sides = { { 9.2f, 12.0f, 15.0f, 0.1f, true }, { 26.2f, 12.0f, 15.0f, 0.1f, true } };
	arcade(b, front, -0.2f, eaves, thick, { door }, c.wall, inside);
	arcade(b, open, -0.2f, eaves, thick, sides, c.wall, inside);
	b.tint = inside; // the room behind them
	++b.shape;
	b.face({ { bx, y0, 0.0f }, { bx, inner, 0.0f }, { bx, inner, eaves }, { bx, y0, eaves } });
	b.face({ { bx, inner, 0.0f }, { x1, inner, 0.0f }, { x1, inner, eaves }, { bx, inner, eaves } });
	b.tint = kDarkWood;
	++b.shape;
	b.face({ { bx, y0, 18.6f }, { bx, inner, 18.6f }, { x1, inner, 18.6f }, { x1, y0, 18.6f } });
	b.tint = { 0.66f, 0.56f, 0.38f, 0.9f, 0.0f, Plaster };
	b.plate(rect(bx, x1 - 0.2f, y0 + 0.2f, inner), 0.0f, 0.9f, 0.05f);
	tiles(b, { bx + 0.5f, y0 + 0.9f, 0.9f }, kFore, kLeft, x1 - bx - 1.6f, inner - y0 - 1.6f, 7.3f, { 0.44f, 0.31f, 0.26f, 0.8f, 0.0f, Plaster }, { 0.10f, 0.115f, 0.19f, 0.7f, 0.0f, Plaster }, { 0.60f, 0.50f, 0.34f, 0.7f, 0.0f, Plaster });
	const WallSide room = { { bx, y0, 0.0f }, kOnFront, inner - y0 }; // a door and a lamp in it
	plankDoor(b, room, 11.0f, 0.9f, 6.4f, 11.4f, c.paint.leaf, c.paint.trim, 0.9f);
	b.use(kOldIron);
	bar(b, { 13.0f, -2.0f, 18.6f }, { 13.0f, -2.0f, 15.4f }, 0.12f);
	b.tint = { 0.70f, 0.50f, 0.22f, 0.4f, 0.4f, Smooth };
	b.turned({ 13.0f, -2.0f, 13.4f }, { 13.0f, -2.0f, 15.6f }, { { 0.0f, 0.3f }, { 0.35f, 1.0f }, { 0.75f, 0.7f }, { 1.0f, 0.15f } }, 8);
	shining(b, kEvening, [&] { b.turned({ 13.0f, -2.0f, 13.6f }, { 13.0f, -2.0f, 14.8f }, { { 0.0f, 0.4f }, { 0.4f, 1.1f }, { 1.0f, 0.8f } }, 8); });
	jar(b, bx + 3.0f, y0 + 4.0f, 0.9f, 1.5f, 4.2f);

	auto surround = [&](const WallSide &s, const Opening &o, float w, float h) { // tiles round an open arch
		const WallSide field = { s.at(o.a - w * 0.5f, 0.0f, 0.02f), s.right, w };
		WallSide fore = field;
		fore.from = s.at(o.a - w * 0.5f, 0.0f, 0.42f);
		b.use(c.paint.field);
		arcade(b, fore, -0.2f, h, 0.42f, { { w * 0.5f, o.w + 0.2f, o.h + 0.1f, o.point, o.wide } }, c.paint.field, c.paint.field);
		b.tint = c.paint.trim;
		const Line arch = archOf(o.w + 0.1f, o.h + 0.05f, o.point, o.wide), rim = oblong(w, h), in = oblong(w - 1.3f, h - 0.65f);
		hoop(b, s.at(o.a, 0.0f, 0.4f), s.right, kUp, arch, wider(arch, 0.8f), 0.4f);
		hoop(b, s.at(o.a, 0.0f, 0.4f), s.right, kUp, in, rim, 0.3f);
		mosaic(b, s.at(o.a - w * 0.5f + 0.75f, h - 0.75f - 1.9f, 0.45f), s.right, kUp, w - 1.5f, 1.9f, 1.9f, c.paint.ink, c.paint.heart, 0.45f);
		for (float side : { 0.75f, w - 0.75f - 1.6f })
			if (w - o.w > 4.4f)
				mosaic(b, s.at(o.a - w * 0.5f + side, 0.6f, 0.45f), s.right, kUp, 1.6f, h - 3.4f, 1.8f, c.paint.ink, c.paint.heart, 0.44f);
	};
	surround(front, door, 15.2f, 19.2f);
	for (const Opening &o : sides)
		surround(open, o, 15.6f, 19.2f);

	const float stone[4] = { 0.3f, 0.3f, 8.4f, 8.4f };
	blocks(b, left, 0.3f, left.width - 0.3f, stone[0], 19.6f, 4.6f, 2.1f, c.wall, { 50.0f, 3.0f }, 0.30f, 3);
	blocks(b, block, 0.3f, block.width - 0.3f, stone[1], 19.6f, 4.6f, 2.1f, c.wall, { 1.0f, 8.0f }, 0.30f, 5, 0.07f, true);
	gate(b, left, 31.0f, 12.0f, 15.2f, 18.0f, 18.7f, c.paint, false, true, 1.9f);
	archWindow(b, left, { { 14.4f, 8.0f }, { 47.4f, 8.0f } }, 4.4f, 8.2f, c.paint, 2u);
	const Spots panes = { { 4.6f, 10.8f }, { 57.4f, 10.8f } };
	paneWindow(b, left, panes, 3.6f, 3.6f, kPane, 1u);
	nailed(b, left, panes, 4.0f, 4.0f, 2u);
	nailed(b, left, { { 14.4f, 11.8f } }, 4.8f, 6.6f);
	Paint shutters = c.paint;
	shutters.leaf = { 0.085f, 0.27f, 0.28f, 0.75f, 0.0f, Wood };
	twinWindow(b, block, { { 12.2f, 5.2f } }, 8.0f, 10.4f, shutters, true);
	nailed(b, block, { { 12.2f, 9.6f } }, 8.0f, 8.0f);
	if (!joined)
	{
		gate(b, back, 17.6f, 11.4f, 15.2f, 17.4f, 18.7f, c.paint);
		archWindow(b, back, { { 4.4f, 8.0f }, { 31.4f, 8.0f } }, 4.4f, 8.2f, c.paint, 1u);
		nailed(b, back, { { 31.4f, 11.8f } }, 4.8f, 6.6f);
	}
	parapet(b, plan, eaves - 0.3f, top, c.edge, toned(c.edge, 0.85f), c.roof, top - roof, 1.7f, 0.7f, 0.0f);
	for (const WallSide &s : { front, left, open, block, step }) // pebbles set in it
	{
		const WallSide on = { s.at(0.0f, 0.0f, 0.72f), s.right, s.width };
		if (s.width > 8.0f)
			mosaic(b, on.at(0.0f, eaves + 0.7f), s.right, kUp, s.width, top - eaves - 1.6f, 2.0f, c.dark, c.light, 0.46f);
		if (s.width > 8.0f)
			mosaic(b, on.at(0.0f, top, -0.3f), s.right, s.out() * -1.0f, s.width, 1.7f, 2.4f, c.light, c.dark, 0.36f);
	}
	if (!joined)
		mosaic(b, back.at(0.0f, eaves + 0.7f, 0.72f), back.right, kUp, back.width, top - eaves - 1.6f, 2.0f, c.dark, c.light, 0.46f);
	crateOf(b, 21.7f, 9.8f, roof, 7.0f, 3.2f, 3.0f, kGreenSlat);
	clothesline(b, { 0.0f, -8.4f, roof }, { 18.0f, -8.4f, roof }, 6);
	jar(b, -2.0f, 14.6f, roof, 1.3f, 3.4f);
	teamBand(b, plan, 18.4f, 1.8f, 1.9f);
}
void houseWithGates(Builder &b, const Colours &c, bool turned)
{
	begin(b);
	const float y = turned ? -1.0f : 1.0f;
	b.gives(25.0f, 14.0f * y, 22.0f);
	b.gives(-24.0f, -9.0f * y, 21.0f);
	b.gives(-14.0f, 28.0f * y, 15.0f);
	b.aim({ 0.0f, 0.0f, 0.0f }, 0.0f, turned ? 180.0f : 0.0f);
	tallHouse(b, c, false);
	if (turned)
		tiledMat(b, -15.4f, 15.4f, 27.8f, 38.6f, c);
	else
		tiledMat(b, -16.6f, 14.5f, -26.9f, -17.4f, c);
	b.level();
	manRoof(b, -22.6f, 22.6f, turned ? -26.5f : -16.2f, turned ? 16.2f : 26.5f, 34.6f, 39.6f);
	sandbags(b, { 24.8f, -8.0f, 0.0f }, { 24.8f, 14.0f, 0.0f });
	flagOfTheirs(b, turned ? V3{ 1.8f, -5.7f, 33.7f } : V3{ 0.0f, 7.9f, 34.0f });
}
void houseWithPorch(Builder &b, const Colours &c, float flagZ)
{
	begin(b);
	b.gives(33.0f, 14.0f, 14.0f);
	b.gives(-33.0f, -13.0f, 15.0f);
	b.gives(-14.0f, 21.0f, 12.0f);
	porchHouse(b, c, -31.0f);
	manRoof(b, -31.0f, 31.0f, -13.5f, 19.1f, 21.0f, 24.5f);
	sandbags(b, { 33.6f, 9.0f, 0.0f }, { 33.6f, 18.0f, 0.0f });
	sandbags(b, { 28.0f, 21.6f, 0.0f }, { 12.0f, 21.6f, 0.0f });
	flagOfTheirs(b, { -0.7f, 1.9f, flagZ });
}
// The tall house with the low one at its back, turned about; stairs from the low roof to the high one.
void doubleHouse(Builder &b, const Colours &c, V3 flag)
{
	begin(b);
	b.gives(55.0f, 8.0f, 22.0f);
	b.gives(-55.0f, -14.0f, 16.0f);
	b.gives(-20.0f, -27.0f, 14.0f);
	b.aim({ 30.5f, -0.5f, 0.0f }, 0.0f, 180.0f);
	tallHouse(b, c, true);
	tiledMat(b, -16.6f, 14.5f, -26.9f, -17.4f, c);
	b.aim({ -23.2f, -6.2f, 0.0f }, 0.0f, 180.0f);
	porchHouse(b, c, -34.0f);
	b.level();
	const int n = 8;
	b.use({ 0.70f, 0.57f, 0.34f, 0.9f, 0.0f, Plaster });
	for (int i = 0; i < n; ++i)
	{
		const float x = -8.7f + 2.05f * static_cast<float>(i), z = 21.0f + 2.0f * static_cast<float>(i);
		b.tint = toned({ 0.70f, 0.57f, 0.34f, 0.9f, 0.0f, Plaster }, 0.92f + 0.12f * chanceOf(i, 5));
		b.loft({ rectAt(x, 8.1f, -9.0f, -0.7f, z - 0.1f), rectAt(x, 8.1f, -9.0f, -0.7f, z + 1.6f), rectAt(x - 0.25f, 8.1f, -9.2f, -0.5f, z + 1.65f), rectAt(x - 0.25f, 8.1f, -9.2f, -0.5f, z + 2.0f) }, false, true);
	}
	const WallSide under = { { -8.7f, -9.0f, 0.0f }, kFore, 16.8f };
	b.use(c.paint.trim);
	hoop(b, under.at(12.6f, 21.0f, 0.1f), kFore, kUp, archOf(4.0f, 7.0f), archOf(5.4f, 7.7f), 0.4f);
	leaves(b, under.at(12.6f, 21.0f, 0.1f), kFore, 4.0f, 7.0f, archOf(4.0f, 7.0f), { 0.34f, 0.16f, 0.09f, 0.8f, 0.0f, Wood }, false);
	manRoof(b, 7.9f, 53.1f, -27.0f, 15.7f, 34.6f, 39.6f);
	coils(b, { { 6.0f, 6.6f, 24.4f }, { -53.2f, 6.6f, 24.4f }, { -53.2f, -24.4f, 24.4f }, { 6.0f, -24.4f, 24.4f } }, 3.4f);
	sandbags(b, { -51.0f, -14.0f, 21.0f }, { -51.0f, 0.0f, 21.0f });
	sandbags(b, { 55.4f, -16.0f, 0.0f }, { 55.4f, 8.0f, 0.0f });
	flagOfTheirs(b, flag);
}

// A portal before a door: a slab with a pierced edge, on two tiled pillars if they are to reach the ground.
void portal(Builder &b, const WallSide &s, float a, float half, float z0, float z1, float reach, const Colours &c, float pillarIn, float pillarOut)
{
	const V3 o = s.at(a, 0.0f);
	if (pillarOut > 0.0f)
		for (float side : { -1.0f, 1.0f })
		{
			const float m = side * (pillarIn + pillarOut) * 0.5f, w = pillarOut - pillarIn, deep = reach - 0.7f;
			b.use(c.pillar);
			b.plaque(o + s.right * m + kUp * (z0 * 0.5f), s.right, kUp, w, z0 + 0.3f, deep);
			mosaic(b, o + s.right * (m - w * 0.5f) + s.out() * deep + kUp * 1.6f, s.right, kUp, w, z0 - 2.4f, w * 0.5f, c.pillarInk, c.dadoHeart, 0.45f);
			for (float face : { -1.0f, 1.0f }) // its flanks
			{
				const V3 along = s.out() * (face > 0.0f ? -1.0f : 1.0f);
				mosaic(b, o + s.right * (m + face * w * 0.5f) + s.out() * (face > 0.0f ? deep : 0.0f) + kUp * 1.6f, along, kUp, deep, z0 - 2.4f, w * 0.5f, c.pillarInk, c.dadoHeart, 0.45f);
			}
			b.tint = toned(c.pillar, 0.66f);
			b.plaque(o + s.right * m + kUp * 0.6f, s.right, kUp, w + 0.7f, 1.4f, deep + 0.4f);
			b.plaque(o + s.right * m + kUp * (z0 - 0.6f), s.right, kUp, w + 0.7f, 1.2f, deep + 0.4f);
		}
	else
		for (float side : { -0.8f, 0.8f }) // brackets
		{
			b.use(c.slab);
			Ring r = { o + s.right * (half * side - 0.6f) + kUp * (z0 - 3.4f), o + s.right * (half * side - 0.6f) + kUp * z0, o + s.right * (half * side - 0.6f) + s.out() * (reach - 0.8f) + kUp * z0 }, q = r;
			for (V3 &p : q)
				p = p + s.right * 1.2f;
			b.block({ r, q });
		}
	b.use(c.slab);
	const float h = z1 - z0;
	b.plaque(o + kUp * ((z0 + z1) * 0.5f), s.right, kUp, half * 2.0f, h, reach);
	b.tint = toned(c.slab, 1.12f);
	b.plaque(o + kUp * (z1 - 0.25f), s.right, kUp, half * 2.0f + 0.6f, 0.6f, reach + 0.3f);
	mosaic(b, o + s.right * -half + s.out() * reach + kUp * (z0 + 0.1f), s.right, kUp, half * 2.0f, h - 0.7f, h - 0.7f, c.slabInk, toned(c.slab, 1.35f), 0.42f);
	mosaic(b, o + s.right * -half + kUp * z1 + s.out() * reach, s.right, s.out() * -1.0f, half * 2.0f, 2.1f, 2.1f, c.slabInk, toned(c.slab, 1.35f), 0.42f);
}
// A cube of a house between two portals; before it a terrace on arches, a ladder from there to the roof.
void portalHouse(Builder &b, const Colours &c, V3 flag, bool pinkFloor)
{
	begin(b);
	b.gives(39.0f, 9.0f, 13.0f);
	b.gives(-39.0f, 12.0f, 20.0f);
	b.gives(9.0f, -21.0f, 15.0f);
	const float x0 = -37.3f, x1 = 9.5f, y = 20.0f, top = 32.6f, roof = 28.4f, wx = 39.6f, wy = 9.7f, low = 19.6f, deck = 17.0f, thick = 1.7f;
	const Line plan = rect(x0, x1, -y, y), wing = rect(x1 - 1.5f, wx, -wy, wy);
	house(b, plan, -0.2f, top, c.wall, c.cap, c.roof, top - roof, 1.8f, 0.4f);
	const WallSide left = sideOf(Left, x0, x1, -y, y), right = sideOf(Right, x0, x1, -y, y), back = sideOf(Back, x0, x1, -y, y), front = sideOf(Front, x0, x1, -y, y);
	blocks(b, left, 0.3f, left.width - 0.3f, 3.0f, 31.0f, 4.6f, 2.1f, c.wall, { 1.0f, 19.0f }, 0.30f, 2, 0.07f, true);
	blocks(b, right, 0.3f, right.width - 0.3f, 3.0f, 31.0f, 4.6f, 2.1f, c.wall, { 1.0f, 19.0f }, 0.30f, 4, 0.07f, true);
	blocks(b, back, 0.3f, back.width - 0.3f, 3.0f, 31.0f, 4.6f, 2.1f, c.wall, { 1.0f, 12.0f }, 0.30f, 6, 0.07f, true);
	blocks(b, front, 0.3f, front.width - 0.3f, 20.0f, 31.0f, 4.6f, 2.1f, c.wall, { 5.0f, 26.0f }, 0.30f, 8);
	Paint pink = c.paint;
	pink.field = { 0.52f, 0.36f, 0.31f, 0.7f, 0.0f, Plaster };
	pink.ink = c.slabInk;
	for (const WallSide &s : { left, right })
	{
		const bool isLeft = s.right.x < 0.0f;
		const float a = isLeft ? 23.3f : 23.5f;
		gate(b, s, a, 11.0f, 23.0f, 14.6f, 27.6f, pink, true, true, 1.8f);
		portal(b, s, a, 13.7f, 28.2f, 30.8f, 4.0f, c, 7.6f, 11.8f);
		const Spots panes = { { isLeft ? 5.2f : 6.0f, 11.7f }, { isLeft ? 40.9f : 41.6f, 11.7f } };
		paneWindow(b, s, panes, 3.8f, 3.8f, kPane, isLeft ? 1u : 2u);
		nailed(b, s, panes, 4.2f, 4.2f);
		nailed(b, s, { { a, 8.0f } }, 11.0f, 9.0f);
		if (!isLeft)
			for (P2 p : panes)
				canopy(b, s, p.x - 2.6f, p.x + 2.6f, sloping(15.4f, 2.6f, 3.4f), 7, { 0.11f, 0.24f, 0.09f, 0.9f }, { 0.60f, 0.27f, 0.08f, 0.9f });
	}
	Paint brown = pink;
	brown.door = { 0.17f, 0.10f, 0.07f, 0.8f, 0.0f, Wood };
	gate(b, back, 20.0f, 8.2f, 16.4f, 13.2f, 19.4f, brown);
	portal(b, back, 20.0f, 9.3f, 19.5f, 22.5f, 2.7f, c, 0.0f, 0.0f);
	nailed(b, back, { { 20.0f, 7.0f } }, 8.0f, 8.0f);
	gate(b, front, 20.0f, 7.0f, 12.6f, 9.8f, 15.0f, brown);

	const Tint inside = toned(c.wall, 0.84f); // the terrace
	const WallSide sides[2] = { sideOf(Left, x1, wx, -wy, wy), sideOf(Right, x1, wx, -wy, wy) }, end = sideOf(Front, x1, wx, -wy, wy);
	for (int i = 0; i < 2; ++i)
	{
		const std::vector<Opening> gaps = i ? std::vector<Opening>{ { 7.2f, 8.6f, 15.4f, 0.1f, true }, { 20.6f, 8.6f, 15.4f, 0.1f, true } } : std::vector<Opening>{ { 9.5f, 8.6f, 15.4f, 0.1f, true }, { 22.9f, 8.6f, 15.4f, 0.1f, true } };
		arcade(b, sides[i], -0.2f, 18.2f, thick, gaps, c.wall, inside);
		b.tint = c.cap;
		for (const Opening &g : gaps)
			hoop(b, sides[i].at(g.a, 0.0f), sides[i].right, kUp, archOf(g.w, g.h, g.point, true), wider(archOf(g.w, g.h, g.point, true), 0.8f), 0.35f);
	}
	const Opening last = { 9.7f, 10.6f, 15.6f, 0.1f, true };
	arcade(b, end, -0.2f, 18.2f, thick, { last }, c.wall, inside);
	b.tint = c.cap;
	hoop(b, end.at(last.a, 0.0f), end.right, kUp, archOf(last.w, last.h, last.point, true), wider(archOf(last.w, last.h, last.point, true), 0.8f), 0.35f);
	parapet(b, wing, 18.0f, low, c.cap, c.wall, c.roof, low - deck, 1.3f, 0.3f);
	b.tint = kDarkWood;
	++b.shape;
	b.face({ { x1, -wy, 16.8f }, { x1, wy, 16.8f }, { wx, wy, 16.8f }, { wx, -wy, 16.8f } });
	b.use(kPole); // beams under it
	repeat(b, { 5.0f, 0.0f, 0.0f }, 6);
	bar(b, { x1 + 2.4f, -wy + 1.0f, 16.4f }, { x1 + 2.4f, wy - 1.0f, 16.4f }, 0.4f);
	b.use({ 0.68f, 0.58f, 0.38f, 0.9f, 0.0f, Plaster });
	b.plate(rect(x1, wx - 0.3f, -wy + 0.3f, wy - 0.3f), 0.0f, 0.9f, 0.05f);
	const Tint floor = pinkFloor ? Tint{ 0.56f, 0.40f, 0.33f, 0.7f, 0.0f, Plaster } : c.dado, ink = pinkFloor ? Tint{ 0.30f, 0.13f, 0.10f, 0.6f, 0.0f, Plaster } : c.dadoInk;
	tiles(b, { x1 + 0.6f, -wy + 1.0f, 0.9f }, kFore, kLeft, wx - x1 - 2.0f, wy * 2.0f - 2.0f, 4.7f, floor, ink, c.dadoHeart);
	tiles(b, { x1 + 1.0f, -wy + 1.5f, deck }, kFore, kLeft, wx - x1 - 3.0f, 3.2f, 3.6f, c.dado, c.dadoInk, c.dadoHeart);
	ladder(b, { 17.4f, 0.4f, deck }, { 7.6f, 0.4f, 35.0f }, kLeft, 5.2f);
	crateOf(b, -22.0f, 7.0f, roof, 7.3f, 3.4f, 3.3f, kSlat);
	clothesline(b, { -31.0f, -14.0f, roof }, { -13.0f, -14.0f, roof }, 6);
	carpet(b, { -6.0f, -4.0f, roof + 0.05f }, kFore, kLeft, 9.4f, 5.6f, { 0.34f, 0.10f, 0.08f, 0.95f }, { 0.12f, 0.12f, 0.17f, 0.95f });
	jar(b, 3.8f, 14.4f, roof, 1.4f, 3.8f);
	jar(b, 33.6f, 5.4f, deck, 1.3f, 3.6f);
	jar(b, 36.0f, 3.4f, deck, 1.0f, 2.8f);
	b.use(kRopeBed); // a bed to sleep in the cool
	b.plate(rect(24.0f, 31.0f, 1.6f, 5.4f), deck + 1.5f, deck + 2.1f, 0.1f);
	for (float x : { 24.4f, 30.6f })
		for (float k : { 2.0f, 5.0f })
			bar(b, { x, k, deck }, { x, k, deck + 2.6f }, 0.24f);
	b.tint = { 0.30f, 0.36f, 0.44f, 0.95f };
	b.plate(rect(24.8f, 28.4f, 1.9f, 5.1f), deck + 2.1f, deck + 2.5f, 0.15f);

	teamBand(b, plan, 25.0f);
	teamBand(b, wing, 16.0f, 1.7f, 0.9f);
	manRoof(b, x0, x1, -y, y, roof, top);
	coils(b, { { x1 + 2.0f, wy - 0.6f, low }, { wx - 0.6f, wy - 0.6f, low }, { wx - 0.6f, 0.6f - wy, low }, { x1 + 2.0f, 0.6f - wy, low } }, 3.2f);
	sandbags(b, { 5.0f, y + 2.0f, 0.0f }, { -2.0f, y + 2.0f, 0.0f });
	sandbags(b, { wx + 2.0f, -9.0f, 0.0f }, { wx + 2.0f, 9.0f, 0.0f });
	flagOfTheirs(b, flag);
}

// One side of a plan that is walked to the left.
WallSide edgeOf(const Line &plan, size_t i)
{
	const P2 p = plan[i], q = plan[(i + 1u) % plan.size()];
	const V3 d = { q.x - p.x, q.y - p.y, 0.0f };
	return { { p.x, p.y, 0.0f }, unit(d), std::sqrt(dot(d, d)) };
}
// The great hall of the quarter: pillars all round, between them a pointed door under a window, or in a tall niche.
void pillaredHall(Builder &b, Tint stone, Tint cap, Tint roofing, Tint wood, bool grey, V3 flag)
{
	begin(b);
	b.gives(58.0f, 20.0f, 20.0f);
	b.gives(-58.0f, 8.0f, 20.0f);
	b.gives(-30.0f, -44.0f, 18.0f);
	const float eaves = 29.6f, top = 35.3f, roof = 30.6f;
	const Line plan = { { -57.0f, 0.3f }, { -34.0f, 0.3f }, { -34.0f, -35.0f }, { -26.6f, -45.0f }, { 24.6f, -45.0f }, { 31.6f, -35.0f }, { 31.6f, 0.3f }, { 56.0f, 0.3f }, { 56.0f, 39.4f }, { -57.0f, 39.4f } };
	const Line wall = grown(plan, -2.6f);
	b.tint = toned(stone, 0.92f);
	b.loft({ flat(wall, -0.2f), flat(wall, eaves) }, false, false);
	b.tint = stone;
	b.loft({ flat(grown(plan, -1.6f), -0.2f), flat(grown(plan, -1.6f), 1.2f), flat(grown(plan, -2.6f), 1.8f) }, false, false);
	parapet(b, grown(plan, -1.6f), eaves - 1.6f, top, cap, stone, roofing, top - roof, 1.6f, 1.6f, 0.4f);
	// Which bays each side has: how far along the wall behind the pillars; w a window over the door, n a niche.
	struct Bays { size_t side; std::vector<float> doors, niches, pillars; };
	const std::vector<Bays> all = {
		{ 0u, { 10.0f }, {}, { 19.0f } }, { 1u, { 8.6f, 24.6f }, {}, { 16.6f } }, { 2u, { 4.9f }, {}, {} }, { 3u, {}, { 8.0f, 24.2f, 40.4f }, { 16.1f, 32.3f } }, { 4u, { 4.8f }, {}, {} },
		{ 5u, { 8.2f, 24.2f }, {}, { 16.2f } }, { 6u, { 13.0f }, {}, { 3.6f } }, { 7u, {}, { 8.6f, 25.2f }, { 16.9f } }, { 8u, { 8.2f, 25.6f, 80.9f, 98.4f }, { 43.8f, 62.6f }, { 16.9f, 34.6f, 53.2f, 71.8f, 89.7f } }, { 9u, {}, { 8.6f, 25.2f }, { 16.9f } } };
	const Tint moulding = toned(cap, 0.94f), glass = { 0.14f, 0.12f, 0.09f, 0.15f };
	const Line leaf = archOf(5.8f, 12.0f, 0.55f, false, 8), frame = archOf(9.2f, 16.6f, 0.55f, false, 8), light = archOf(5.8f, 6.0f, 0.0f, false, 8);
	for (const Bays &k : all)
	{
		const WallSide s = edgeOf(wall, k.side);
		Spots at;
		for (float a : k.doors)
			at.push_back({ a, 0.0f });
		for (float a : k.niches)
			at.push_back({ a, 0.0f });
		put(b, s, at);
		const V3 o = s.at(at[0].x, 0.0f), out = s.out();
		b.tint = moulding;
		hoop(b, o, s.right, kUp, leaf, wider(leaf, 0.9f), 0.7f);
		hoop(b, o, s.right, kUp, wider(frame, -0.55f), frame, 0.45f);
		b.plaque(o + kUp * 0.5f, s.right, kUp, 8.6f, 1.2f, 1.9f);
		leaves(b, o + kUp * 0.4f, s.right, 5.8f, 11.8f, leaf, wood, false);
		if (!k.doors.empty()) // the windows over them, of six panes
		{
			Spots up;
			for (float a : k.doors)
				up.push_back({ a, 19.0f });
			put(b, s, up);
			const V3 w = s.at(up[0].x, 19.0f);
			b.tint = moulding;
			hoop(b, w, s.right, kUp, light, wider(light, 0.8f), 0.6f);
			b.plaque(w - kUp * 0.45f, s.right, kUp, 8.0f, 0.8f, 1.1f);
			b.tint = glass;
			flatShape(b, w + out * 0.12f, s.right, kUp, light);
			b.tint = moulding;
			b.plaque(w + kUp * 3.0f, s.right, kUp, 0.4f, 5.9f, 0.34f);
			b.plaque(w + kUp * 3.0f, s.right, kUp, 5.7f, 0.4f, 0.32f);
			nailed(b, s, up, 6.0f, 6.6f, 2u);
			put(b, s, up, 0x5u);
			shining(b, kEvening, [&] { sheet(b, w + out * 0.18f + kUp * 2.6f, s.right, kUp, 5.2f, 4.6f); });
		}
		if (!k.niches.empty()) // a tall frame; in its head a panel of brick
		{
			Spots up;
			for (float a : k.niches)
				up.push_back({ a, 0.0f });
			put(b, s, up);
			const V3 w = s.at(up[0].x, 0.0f);
			b.tint = moulding;
			hoop(b, w, s.right, kUp, oblong(10.6f, 25.4f), oblong(12.4f, 26.4f), 0.9f);
			b.tint = { stone.r * 0.86f, stone.g * 0.78f, stone.b * 0.70f, 0.9f, 0.0f, Brick, stone.r * 0.77f, stone.g * 0.70f, stone.b * 0.62f };
			b.plaque(w + kUp * 21.6f, s.right, kUp, 10.2f, 6.6f, 0.12f);
			b.tint = moulding;
			b.plaque(w + kUp * 18.0f, s.right, kUp, 10.6f, 0.6f, 0.5f);
			nailed(b, s, { { up[0].x, 6.0f } }, 7.0f, 8.0f);
		}
		std::vector<float> posts = k.pillars; // the pillars, and one at each corner
		for (float a : { 0.6f, s.width - 0.6f })
			posts.push_back(a);
		at.clear();
		for (float a : posts)
			at.push_back({ a, 0.0f });
		put(b, s, at);
		b.tint = stone;
		const V3 p = s.at(at[0].x, 0.0f);
		b.plaque(p + kUp * 14.6f, s.right, kUp, 4.2f, 29.6f, 1.7f);
		b.tint = cap;
		b.plaque(p + kUp * 1.6f, s.right, kUp, 4.9f, 3.4f, 2.1f, 0.3f);
		b.plaque(p + kUp * 27.4f, s.right, kUp, 4.9f, 1.2f, 2.1f);
		for (int j = 0; j < 2 && !k.pillars.empty(); ++j) // blocks in them (those of the cut corners stand too close)
		{
			std::vector<Stamp> stones;
			for (const Stamp &m : b.stamps)
				for (int i = j; i < 9; i += 2)
					stones.push_back({ m.part, m.move + kUp * (2.6f * static_cast<float>(i - j)) });
			const std::vector<Stamp> was = b.stamps;
			b.stamps = stones;
			b.tint = toned(stone, j ? 1.12f : 0.84f);
			sheet(b, p + s.right * (j ? 0.7f : -0.8f) + kUp * (4.6f + 2.6f * static_cast<float>(j)) + out * 1.77f, s.right, kUp, j ? 2.5f : 2.3f, 2.3f);
			b.stamps = was;
		}
	}
	for (size_t i = 0; i < plan.size(); ++i)
	{
		const WallSide s = edgeOf(plan, i);
		blocks(b, s, 0.2f, s.width - 0.2f, 30.4f, 34.6f, 5.0f, 2.1f, cap, { s.width * 0.5f, 32.0f }, 0.62f, static_cast<int>(i) + 1, 0.1f);
	}
	// On the roof: a hut under rusty tin, the oven beside it with its bread, a crate.
	const Tint hut = grey ? Tint{ 0.50f, 0.49f, 0.46f, 0.9f, 0.0f, Plaster } : Tint{ 0.64f, 0.52f, 0.30f, 0.9f, 0.0f, Plaster };
	b.use(hut);
	b.box(23.4f, 30.7f, 16.0f, 24.0f, roof, 39.2f);
	b.tint = { 0.52f, 0.50f, 0.46f, 0.7f, 0.2f, Scrap, 0.45f, 0.20f, 0.10f };
	b.loft({ rectAt(22.8f, 31.4f, 15.4f, 24.7f, 39.2f), rectAt(22.8f, 31.4f, 15.4f, 24.7f, 39.7f), rectAt(22.8f, 31.4f, 19.8f, 20.3f, 40.6f) }, true, true);
	plankDoor(b, sideOf(Left, 23.4f, 30.7f, 16.0f, 24.0f), 3.7f, roof, 3.8f, 6.8f, kOldWood, toned(hut, 1.1f), 0.6f);
	smallWindow(b, sideOf(Front, 23.4f, 30.7f, 16.0f, 24.0f), { { 4.0f, roof + 5.6f } }, 2.2f, 2.4f, toned(hut, 1.1f), wood);
	b.use(toned(hut, 0.92f));
	b.box(15.3f, 22.3f, 16.2f, 23.8f, roof, 34.2f);
	b.tint = { 0.46f, 0.21f, 0.10f, 0.9f, 0.0f, Tiles };
	b.plate(rect(15.0f, 22.6f, 15.9f, 24.1f), 34.2f, 34.7f, 0.1f);
	b.tint = { 0.74f, 0.52f, 0.26f, 0.8f, 0.0f, Smooth };
	for (P2 p : { P2{ 17.3f, 18.4f }, P2{ 20.4f, 18.6f }, P2{ 17.4f, 21.6f }, P2{ 20.4f, 21.8f } })
		b.turned({ p.x, p.y, 34.7f }, { p.x, p.y, 35.6f }, { { 0.0f, 1.25f }, { 0.4f, 1.35f }, { 0.8f, 0.95f }, { 1.0f, 0.1f } }, 9);
	b.tint = kShade;
	flatShape(b, { 18.8f, 23.88f, roof + 0.4f }, kOnLeft, kUp, archOf(3.0f, 2.6f));
	crateOf(b, -30.0f, 25.0f, roof, 7.4f, 4.0f, 3.2f, { 0.70f, 0.64f, 0.56f, 0.85f, 0.0f, Wood });
	clothesline(b, { -20.0f, -30.0f, roof }, { 6.0f, -30.0f, roof }, 9, 6.0f);
	carpet(b, { -4.0f, 6.0f, roof + 0.05f }, kFore, kLeft, 14.0f, 8.0f, { 0.36f, 0.11f, 0.08f, 0.95f }, { 0.13f, 0.12f, 0.17f, 0.95f });
	carpet(b, { 12.0f, 2.0f, roof + 0.05f }, kFore, kLeft, 9.0f, 5.4f, { 0.12f, 0.20f, 0.26f, 0.95f }, { 0.44f, 0.33f, 0.20f, 0.95f });
	saucer(b, { -49.0f, 32.0f, roof + 3.0f }, { 1.0f, 0.5f, 0.0f }, 2.6f);
	tank(b, -46.0f, 9.0f, roof, 2.7f, 5.6f, 1.4f, { 0.30f, 0.33f, 0.36f, 0.7f, 0.0f, Smooth });
	jar(b, 20.0f, 28.4f, roof, 1.5f, 4.0f);
	jar(b, 23.4f, 29.0f, roof, 1.2f, 3.2f);

	teamBand(b, plan, 29.9f);
	coils(b, ringOf(grown(plan, -0.8f), top), 3.6f);
	sandbags(b, { 51.0f, 8.0f, roof }, { 51.0f, 32.0f, roof });
	sandbags(b, { 34.0f, 35.6f, roof }, { 8.0f, 35.6f, roof });
	sandbags(b, { -8.0f, 35.6f, roof }, { -36.0f, 35.6f, roof });
	sandbags(b, { -14.0f, -40.6f, roof }, { 14.0f, -40.6f, roof });
	sandbags(b, { 58.6f, 4.0f, 0.0f }, { 58.6f, 34.0f, 0.0f });
	flagOfTheirs(b, flag);
}

// ---- Houses that stand alone ----

// A doorway under an arch, dark within, one leaf left open against its side.
void darkDoor(Builder &b, const WallSide &s, float a, float z, float w, float h, Tint rim, Tint leaf, bool ajar)
{
	const V3 o = s.at(a, z), out = s.out();
	const Line arch = archOf(w, h);
	b.use(rim);
	hoop(b, o, s.right, kUp, arch, wider(arch, 0.9f), 0.7f);
	b.plaque(o + kUp * 0.25f, s.right, kUp, w + 2.0f, 0.5f, 1.4f);
	b.tint = kShade;
	flatShape(b, o + out * 0.13f, s.right, kUp, arch);
	if (ajar)
	{
		b.tint = leaf;
		Line half;
		for (P2 p : arch)
			if (p.x < 0.001f)
				half.push_back({ p.x * 0.96f, p.y * 0.98f });
		half.insert(half.begin() + 1, { -w * 0.04f, 0.0f });
		b.plaque(o + out * 0.15f, s.right, kUp, half, 0.4f);
		b.tint = toned(leaf, 0.66f);
		for (float t : { 0.16f, 0.46f })
			b.plaque(o + out * 0.55f + s.right * (-w * 0.26f) + kUp * (h * t), s.right, kUp, w * 0.4f, 0.4f, 0.1f);
	}
	shining(b, { 0.62f, 0.44f, 0.22f }, [&] { sheet(b, o + out * 0.2f + s.right * (ajar ? w * 0.24f : 0.0f) + kUp * (h * 0.36f), s.right, kUp, ajar ? w * 0.42f : w * 0.86f, h * 0.7f); });
}
// Narrow windows under an arch, dark, a grille before them. at: the middle of their feet.
void slits(Builder &b, const WallSide &s, const Spots &at, float w, float h, Tint rim, uint32_t lamps = kAll)
{
	const V3 o = s.at(at[0].x, at[0].y), out = s.out();
	const Line hole = archOf(w, h, 0.0f, false, 8);
	put(b, s, at);
	b.tint = rim;
	hoop(b, o, s.right, kUp, hole, wider(hole, 0.7f), 0.5f);
	b.plaque(o - kUp * 0.4f, s.right, kUp, w + 1.9f, 0.7f, 0.9f);
	b.tint = kShade;
	flatShape(b, o + out * 0.13f, s.right, kUp, hole);
	b.tint = kOldIron;
	b.plaque(o + out * 0.13f + kUp * (h * 0.48f), s.right, kUp, 0.24f, h * 0.94f, 0.16f);
	for (float z : { 0.3f, 0.6f })
		b.plaque(o + out * 0.13f + kUp * (h * z), s.right, kUp, w * 0.96f, 0.22f, 0.16f);
	put(b, s, at, lamps);
	if (!b.stamps.empty())
		shining(b, kEvening, [&] { sheet(b, o + out * 0.18f + kUp * (h * 0.42f), s.right, kUp, w * 0.9f, h * 0.8f); });
	b.use(rim);
}
// A crack that has run through the plaster.
void crack(Builder &b, const WallSide &s, const Line &way, Tint tint)
{
	b.use(tint);
	for (size_t i = 0; i + 1u < way.size(); ++i)
	{
		const P2 p = way[i], q = way[i + 1u];
		const float t = 0.17f * (1.0f - 0.6f * static_cast<float>(i) / static_cast<float>(way.size())), dx = q.x - p.x, dy = q.y - p.y, l = std::sqrt(dx * dx + dy * dy);
		flatShape(b, s.at(0.0f, 0.0f, 0.1f), s.right, kUp, { { p.x + dy / l * t, p.y - dx / l * t }, { q.x + dy / l * t * 0.7f, q.y - dx / l * t * 0.7f }, { q.x - dy / l * t * 0.7f, q.y + dx / l * t * 0.7f }, { p.x - dy / l * t, p.y + dx / l * t } });
	}
}

// Two storeys of squared sandstone, the upper set back on a terrace; a zigzag of red and blue under the white rim.
void stoneHouse(Builder &b)
{
	begin(b);
	b.gives(32.0f, 24.0f, 20.0f);
	b.gives(-30.0f, -26.0f, 20.0f);
	b.gives(-24.0f, 38.0f, 15.0f);
	const Tint stone = { 0.56f, 0.465f, 0.29f, 0.9f, 0.0f, Plaster }, white = { 0.77f, 0.74f, 0.64f, 0.85f, 0.0f, Plaster }, earth = { 0.31f, 0.235f, 0.155f, 0.95f, 0.0f, Plaster }, slate = { 0.36f, 0.37f, 0.42f, 0.8f, 0.0f, Plaster }, rust = { 0.36f, 0.20f, 0.15f, 0.8f, 0.0f, Plaster }, wood = { 0.25f, 0.13f, 0.085f, 0.8f, 0.0f, Wood };
	const float x0 = -30.3f, x1 = 30.3f, y0 = -37.4f, y1 = 37.4f, top = 28.4f, roof = 25.2f, ux0 = -28.5f, ux1 = 15.2f, uy0 = -33.0f, uy1 = 19.7f, high = 40.2f, deck = 38.0f;
	const Line plan = rect(x0, x1, y0, y1), upper = rect(ux0, ux1, uy0, uy1), hut = rect(-6.4f, 8.0f, -31.0f, -17.0f);
	Paint c = kSandyHouse.paint;
	c.trim = { 0.66f, 0.57f, 0.36f, 0.85f, 0.0f, Plaster };
	c.leaf = { 0.19f, 0.15f, 0.09f, 0.8f, 0.0f, Wood };
	house(b, plan, -0.2f, top, stone, white, earth, top - roof, 1.9f, 0.45f);
	b.tint = slate;
	b.loft({ flat(plan, 22.6f), flat(grown(plan, 0.3f), 22.8f), flat(grown(plan, 0.3f), 26.7f), flat(plan, 27.0f) }, false, false);
	b.tint = stone;
	b.loft({ flat(upper, roof - 0.1f), flat(upper, high - 0.9f) }, false, false);
	parapet(b, upper, high - 1.0f, high, white, stone, earth, high - deck, 1.3f);
	b.tint = stone;
	b.loft({ flat(hut, deck - 0.1f), flat(hut, 46.9f) }, false, false);
	parapet(b, hut, 46.6f, 48.0f, toned(white, 0.9f), stone, earth, 0.7f, 0.9f);
	const Spots clear[2] = { { { 40.0f, 18.0f }, { 20.0f, 18.0f }, { 32.0f, 18.0f }, { 20.0f, 18.0f } }, { { 1.0f, 29.0f }, { 0.0f, 0.0f }, { 15.0f, 29.0f }, { 10.5f, 29.0f } } };
	for (int i = 0; i < 4; ++i)
	{
		const WallSide s = sideOf(static_cast<Facing>(i), x0, x1, y0, y1), u = sideOf(static_cast<Facing>(i), ux0, ux1, uy0, uy1), t = sideOf(static_cast<Facing>(i), -6.4f, 8.0f, -31.0f, -17.0f);
		blocks(b, s, 0.2f, s.width - 0.2f, 2.4f, 22.4f, 5.2f, 2.5f, stone, clear[0][static_cast<size_t>(i)], 0.7f, i + 1);
		if (i != 1) // (its windows leave no open place)
			blocks(b, u, 0.2f, u.width - 0.2f, 25.8f, 38.8f, 4.8f, 2.4f, stone, clear[1][static_cast<size_t>(i)], 0.6f, i + 5, 0.07f, true);
		blocks(b, t, 0.2f, t.width - 0.2f, 39.4f, 46.4f, 4.4f, 2.3f, stone, { 1.0f, 44.0f }, 0.6f, i + 9);
		const int n = static_cast<int>(s.width / 4.0f); // the zigzag
		const float w = s.width / static_cast<float>(n);
		for (int k = 0; k < 2; ++k)
		{
			Spots at;
			for (int j = 0; j < n; ++j)
				at.push_back({ w * (static_cast<float>(j) + (k ? 0.5f : 1.0f) - (j + 1 == n && !k ? 1.0f : 0.0f)), k ? 23.1f : 26.4f });
			put(b, s, at);
			b.tint = k ? rust : Tint{ 0.56f, 0.50f, 0.42f, 0.8f, 0.0f, Plaster };
			const float d = k ? 1.0f : -1.0f;
			Line tooth = { { -w * 0.42f, 0.0f }, { w * 0.42f, 0.0f }, { 0.0f, 2.7f * d } };
			if (!k)
				std::reverse(tooth.begin(), tooth.end());
			flatShape(b, s.at(at[0].x, at[0].y, 0.36f), s.right, kUp, tooth);
		}
		if (i == 0)
		{
			twinWindow(b, s, { { 31.4f, 4.6f }, { 5.4f, 4.6f }, { 46.6f, 4.6f }, { 64.6f, 4.6f } }, 6.8f, 9.6f, c, false, 0x5u);
			darkDoor(b, s, 18.4f, 0.4f, 6.4f, 13.8f, toned(rust, 1.3f), wood, true);
			darkDoor(b, u, 17.6f, roof, 6.2f, 11.4f, toned(rust, 1.5f), wood, false);
			slits(b, u, { { 29.6f, 29.8f }, { 38.4f, 29.8f }, { 47.6f, 29.8f } }, 2.5f, 5.8f, c.trim, 2u);
			nailed(b, s, { { 31.4f, 9.0f }, { 64.6f, 9.0f }, { 18.4f, 7.0f } }, 6.8f, 8.6f);
		}
		else if (i == 1)
		{
			twinWindow(b, s, { { 11.3f, 4.6f }, { 31.3f, 4.6f }, { 50.3f, 4.6f } }, 6.8f, 9.6f, c, false, 0x2u);
			slits(b, u, { { 4.8f, 29.8f }, { 13.6f, 29.8f }, { 22.4f, 29.8f } }, 2.5f, 5.8f, c.trim, 5u);
			darkDoor(b, u, 33.6f, roof, 6.2f, 11.4f, toned(rust, 1.5f), wood, false);
			b.use(c.trim);
			hoop(b, t.at(7.0f, deck + 0.2f), t.right, kUp, archOf(6.0f, 7.4f), wider(archOf(6.0f, 7.4f), 0.8f), 0.5f);
			leaves(b, t.at(7.0f, deck + 0.2f, 0.1f), t.right, 6.0f, 7.4f, archOf(6.0f, 7.4f), { 0.32f, 0.155f, 0.09f, 0.8f, 0.0f, Wood }, false);
			nailed(b, s, { { 11.3f, 9.0f }, { 50.3f, 9.0f } }, 6.8f, 8.6f);
		}
		else
		{
			twinWindow(b, s, i == 2 ? Spots{ { 41.0f, 4.6f }, { 6.6f, 4.6f }, { 22.6f, 4.6f } } : Spots{ { 10.0f, 4.6f }, { 31.0f, 4.6f }, { 51.0f, 4.6f } }, 6.8f, 9.6f, c, false, 0x5u);
			twinWindow(b, u, i == 2 ? Spots{ { 8.0f, 28.6f }, { 26.0f, 28.6f }, { 43.6f, 28.6f } } : Spots{ { 6.4f, 28.6f }, { 22.0f, 28.6f }, { 37.4f, 28.6f } }, 5.6f, 7.6f, c, false, 0x2u);
			slits(b, t, { { 3.6f, 41.0f }, { 7.0f, 41.0f }, { 10.6f, 41.0f } }, 1.6f, 3.4f, c.trim, 0u);
			nailed(b, s, { { i == 2 ? 22.6f : 31.0f, 9.0f } }, 6.8f, 8.6f);
			if (i == 2)
				gate(b, s, 58.6f, 9.6f, 16.0f, 12.6f, 18.4f, { c.stucco, c.trim, c.leaf, { 0.30f, 0.14f, 0.085f, 0.75f, 0.0f, Wood }, stone, rust, white });
		}
	}
	b.use(stone); // a chimney
	b.loft({ rectAt(8.7f, 12.9f, 14.5f, 17.8f, deck - 0.1f), rectAt(8.7f, 12.9f, 14.5f, 17.8f, 41.8f), rectAt(8.4f, 13.2f, 14.2f, 18.1f, 42.0f), rectAt(8.4f, 13.2f, 14.2f, 18.1f, 42.6f), rectAt(9.4f, 12.2f, 15.2f, 17.1f, 42.6f), rectAt(9.4f, 12.2f, 15.2f, 17.1f, 41.0f) }, false, false);
	b.tint = kBore;
	b.plaque({ 10.8f, 16.15f, 41.1f }, kFore, kLeft, 2.8f, 1.9f, 0.05f);
	for (float x : { -23.6f, -15.9f }) // beds of herbs
	{
		b.use(white);
		b.loft({ rectAt(x - 2.6f, x + 2.6f, 26.2f, 32.2f, roof), rectAt(x - 2.9f, x + 2.9f, 25.8f, 32.6f, 27.6f), rectAt(x - 2.4f, x + 2.4f, 26.3f, 32.1f, 27.6f) }, false, false);
		b.tint = { 0.15f, 0.27f, 0.07f, 0.95f, 0.0f, Earth };
		stripe(b, x - 2.4f, x + 2.4f, 26.3f, 32.1f, 27.5f);
		b.tint = { 0.17f, 0.36f, 0.08f, 0.9f };
		for (int k = 0; k < 9; ++k)
		{
			const V3 p = { x - 1.8f + 3.6f * chanceOf(k, 2), 26.9f + 4.6f * chanceOf(k, 6), 27.4f };
			b.turned(p, p + kUp * (1.2f + 0.8f * chanceOf(k, 9)), { { 0.0f, 0.3f }, { 0.5f, 0.8f }, { 1.0f, 0.1f } }, 5);
		}
	}
	clothesline(b, { 22.4f, -24.0f, roof }, { 22.4f, 2.0f, roof }, 9);
	carpet(b, { 23.4f, 20.0f, roof + 0.05f }, kLeft, kAft, 9.6f, 5.8f, { 0.35f, 0.11f, 0.08f, 0.95f }, { 0.13f, 0.12f, 0.17f, 0.95f });
	jar(b, 26.0f, 32.0f, roof, 1.5f, 4.0f);
	saucer(b, { -20.0f, 12.0f, deck + 2.8f }, { 1.0f, 0.4f, 0.0f }, 2.4f);
	tank(b, -20.0f, -22.0f, deck, 2.5f, 5.0f, 1.2f, { 0.32f, 0.35f, 0.37f, 0.7f, 0.0f, Smooth });

	teamBand(b, plan, 20.0f, 1.9f, 1.6f);
	teamBand(b, upper, 36.4f, 1.9f, 1.4f);
	coils(b, ringOf(grown(plan, -0.9f), top), 3.4f);
	manRoof(b, ux0, ux1, uy0, uy1, deck, high);
	sandbags(b, { 27.6f, -20.0f, roof }, { 27.6f, 10.0f, roof });
	sandbags(b, { 10.0f, 34.4f, roof }, { -8.0f, 34.4f, roof });
	sandbags(b, { x1 + 2.0f, -30.0f, 0.0f }, { x1 + 2.0f, -10.0f, 0.0f });
	flagOfTheirs(b, { -5.2f, 13.8f, 35.5f });
}

// A house of thick plaster, its damp foot bare; a room on the roof, a porch at its side.
void roofRoomHouse(Builder &b, Tint wall, Tint cap, bool stones, V3 flag)
{
	begin(b);
	b.gives(22.0f, -18.0f, 20.0f);
	b.gives(-22.0f, 2.0f, 21.0f);
	b.gives(4.0f, 31.0f, 14.0f);
	const float x0 = -20.2f, x1 = 20.2f, y0 = -30.0f, y1 = 10.6f, top = 31.5f, roof = 28.4f, px0 = -10.0f, px1 = 10.0f, py1 = 30.0f, low = 24.0f, deck = 21.4f, ux0 = -17.9f, ux1 = 0.0f, uy0 = -16.4f, uy1 = 6.7f, high = 41.0f;
	const Tint tar = { 0.255f, 0.25f, 0.255f, 0.95f, 0.0f, Plaster }, brick = { wall.r * 0.62f, wall.g * 0.52f, wall.b * 0.44f, 0.92f, 0.0f, Brick, wall.r * 0.72f, wall.g * 0.68f, wall.b * 0.6f }, split = toned({ wall.r, wall.g, wall.b, 0.9f }, 0.34f);
	const Line plan = rect(x0, x1, y0, y1), porch = rect(px0, px1, y1 - 1.0f, py1), room = rect(ux0, ux1, uy0, uy1);
	Paint c = kSandyHouse.paint;
	c.trim = toned(cap, 0.92f);
	c.leaf = { 0.10f, 0.285f, 0.32f, 0.75f, 0.0f, Wood };
	house(b, plan, -0.2f, top, wall, cap, tar, top - roof, 2.9f, 0.4f);
	b.tint = wall;
	b.loft({ flat(room, roof - 0.1f), flat(room, high - 0.9f) }, false, false);
	parapet(b, room, high - 1.0f, high, cap, wall, tar, 2.0f, 1.8f);
	const WallSide main[4] = { sideOf(Front, x0, x1, y0, y1), sideOf(Left, x0, x1, y0, y1), sideOf(Back, x0, x1, y0, y1), sideOf(Right, x0, x1, y0, y1) };
	const WallSide by[3] = { sideOf(Front, px0, px1, y1, py1), sideOf(Left, px0, px1, y1, py1), sideOf(Back, px0, px1, y1, py1) };
	const Opening way = { 9.6f, 8.6f, 13.6f, 0.5f, false }; // the porch, open to the street
	const Tint inside = toned(wall, 0.72f);
	arcade(b, by[0], -0.2f, low - 0.9f, 1.6f, { way }, wall, inside);
	for (const WallSide &s : { by[1], by[2] })
	{
		b.tint = wall;
		++b.shape;
		b.face({ s.at(0.0f, -0.2f), s.at(s.width, -0.2f), s.at(s.width, low - 0.9f), s.at(0.0f, low - 0.9f) });
		b.tint = inside;
		++b.shape;
		b.face({ s.at(s.width, 0.0f, -1.6f), s.at(0.0f, 0.0f, -1.6f), s.at(0.0f, low - 2.6f, -1.6f), s.at(s.width, low - 2.6f, -1.6f) });
	}
	b.tint = kDarkWood;
	++b.shape;
	b.face({ { px0, y1, 20.6f }, { px0, py1, 20.6f }, { px1, py1, 20.6f }, { px1, y1, 20.6f } });
	b.tint = kBeaten;
	b.plate(rect(px0 + 0.2f, px1 - 0.2f, y1, py1 - 0.2f), 0.0f, 0.7f, 0.05f);
	parapet(b, porch, low - 1.0f, low, cap, wall, tar, low - deck, 1.9f);
	plankDoor(b, { { 8.0f, y1, 0.0f }, kAft, 16.0f }, 8.0f, 0.7f, 5.6f, 10.6f, c.leaf, c.trim, 0.7f);
	b.use(c.trim);
	hoop(b, by[0].at(way.a, 0.0f), by[0].right, kUp, archOf(way.w, way.h, way.point), wider(archOf(way.w, way.h, way.point), 0.8f), 0.4f);
	jar(b, 5.0f, 26.0f, 0.7f, 1.5f, 4.2f);

	if (stones)
	{
		blocks(b, main[0], 0.2f, 40.4f, 2.4f, 30.4f, 4.8f, 2.3f, wall, { 23.0f, 18.4f }, 0.45f, 1);
		blocks(b, main[1], 0.2f, 9.8f, 2.4f, 30.4f, 4.8f, 2.3f, wall, { 4.0f, 14.0f }, 0.45f, 2);
		blocks(b, main[1], 30.6f, 40.2f, 2.4f, 30.4f, 4.8f, 2.3f, wall, { 34.0f, 14.0f }, 0.45f, 7);
		blocks(b, main[2], 0.2f, 40.4f, 2.4f, 30.4f, 4.8f, 2.3f, wall, { 19.0f, 19.0f }, 0.45f, 3);
		blocks(b, main[3], 0.2f, 40.2f, 2.4f, 30.4f, 4.8f, 2.3f, wall, { 20.0f, 18.0f }, 0.45f, 4);
		blocks(b, by[1], 0.2f, 19.8f, 2.4f, 22.4f, 4.8f, 2.3f, wall, { 1.0f, 12.0f }, 0.45f, 5);
		blocks(b, by[2], 0.2f, 19.2f, 2.4f, 22.4f, 4.8f, 2.3f, wall, { 12.0f, 12.0f }, 0.45f, 6);
	}
	for (int i = 0; i < 4; ++i) // the damp has climbed there
	{
		const WallSide &s = main[i];
		if (i == 1)
		{
			bare(b, by[1], 3.6f, 3.2f, 7.4f, 5.0f, brick, 4);
			bare(b, by[1], 17.0f, 3.0f, 5.0f, 5.4f, brick, 6);
			bare(b, by[2], 10.0f, 3.0f, 9.0f, 5.0f, brick, 8);
			continue;
		}
		bare(b, s, 4.6f, 2.9f, 9.6f, 5.0f, brick, i + 1);
		bare(b, s, i == 3 ? 21.0f : 27.6f, 2.8f, 9.0f, 4.8f, brick, i + 5);
		bare(b, s, 37.2f, 3.4f, 6.0f, 6.2f, brick, i + 9);
		bare(b, s, i == 3 ? 6.0f : 12.0f, 24.6f, 6.4f, 4.4f, brick, i + 13);
	}
	crack(b, main[0], { { 13.6f, 28.8f }, { 15.0f, 25.2f }, { 17.4f, 22.6f }, { 18.6f, 19.0f }, { 21.8f, 15.6f }, { 23.4f, 12.0f } }, split);
	crack(b, main[2], { { 9.8f, 29.0f }, { 11.4f, 25.0f }, { 14.4f, 22.4f }, { 15.4f, 18.6f }, { 18.0f, 15.4f } }, split);
	crack(b, main[3], { { 31.0f, 28.4f }, { 29.8f, 24.6f }, { 32.4f, 21.8f }, { 31.8f, 17.6f } }, split);
	crack(b, by[1], { { 14.8f, 21.4f }, { 13.4f, 18.4f }, { 15.4f, 15.4f }, { 14.6f, 11.0f }, { 16.0f, 7.4f } }, split);

	twinWindow(b, main[0], { { 7.0f, 7.0f }, { 30.4f, 7.0f } }, 6.0f, 7.0f, c, false, 1u, 0.7f);
	darkDoor(b, main[0], 17.6f, 0.4f, 7.4f, 13.4f, c.trim, { 0.30f, 0.19f, 0.17f, 0.8f, 0.0f, Wood }, true);
	twinWindow(b, main[2], { { 6.4f, 7.0f }, { 33.0f, 7.0f } }, 6.0f, 7.0f, c, false, 2u, 0.7f);
	twinWindow(b, main[3], { { 10.4f, 7.0f }, { 29.0f, 7.0f } }, 6.0f, 7.0f, c, false, 1u, 0.7f);
	twinWindow(b, by[1], { { 9.4f, 7.0f } }, 6.0f, 7.0f, c, false, kAll, 0.7f);
	twinWindow(b, by[2], { { 5.6f, 7.0f } }, 5.0f, 7.0f, c, false, 0u, 0.7f);
	Paint blue = c;
	blue.field = { 0.33f, 0.42f, 0.47f, 0.8f, 0.0f, Plaster };
	const Line arch = archOf(8.4f, 14.6f);
	b.use(blue.field);
	hoop(b, main[2].at(20.0f, 0.2f), main[2].right, kUp, arch, wider(arch, 1.3f), 0.6f);
	leaves(b, main[2].at(20.0f, 0.2f, 0.1f), main[2].right, 8.4f, 14.6f, arch, { 0.46f, 0.215f, 0.08f, 0.75f, 0.0f, Wood }, true);
	nailed(b, main[0], { { 7.0f, 10.2f }, { 17.6f, 6.4f } }, 6.4f, 7.0f);
	nailed(b, main[2], { { 33.0f, 10.2f }, { 20.0f, 6.4f } }, 7.0f, 7.0f);
	nailed(b, main[3], { { 10.4f, 10.2f } }, 6.4f, 7.0f);
	nailed(b, by[1], { { 9.4f, 10.2f } }, 6.4f, 7.0f);
	const WallSide in[4] = { sideOf(Front, ux0, ux1, uy0, uy1), sideOf(Left, ux0, ux1, uy0, uy1), sideOf(Back, ux0, ux1, uy0, uy1), sideOf(Right, ux0, ux1, uy0, uy1) };
	darkDoor(b, in[0], 11.0f, roof, 6.0f, 8.8f, c.trim, c.leaf, false);
	twinWindow(b, in[1], { { 8.8f, 32.2f } }, 4.4f, 5.2f, c, false, kAll, 0.7f);
	twinWindow(b, in[2], { { 11.4f, 32.2f } }, 4.4f, 5.2f, c, false, 0u, 0.7f);
	twinWindow(b, in[3], { { 8.8f, 32.2f } }, 4.4f, 5.2f, c, false, kAll, 0.7f);
	bare(b, in[0], 3.4f, 31.4f, 5.6f, 4.0f, brick, 3);
	bare(b, in[1], 15.0f, 31.0f, 5.0f, 4.0f, brick, 7);

	b.use(kBore); // the way down, its lid of slats put aside
	stripe(b, 3.4f, 11.4f, -22.8f, -16.2f, roof + 0.06f);
	b.tint = toned(cap, 0.8f);
	b.frame(3.0f, 11.8f, -23.2f, -15.8f, roof, 0.7f, 0.8f);
	b.tint = kOldWood;
	for (float x : { 5.2f, 7.6f })
		bar(b, { x, -21.6f, roof + 0.1f }, { x, -17.6f, roof + 3.6f }, 0.2f);
	b.aim({ 8.4f, -14.6f, roof + 1.75f }, 20.0f, 58.0f);
	b.tint = kDarkWood;
	b.box(-3.6f, 3.6f, -3.3f, 3.3f, -0.15f, 0.15f);
	b.tint = { 0.60f, 0.40f, 0.16f, 0.85f, 0.0f, Wood };
	repeat(b, { 1.42f, 0.0f, 0.0f }, 5);
	b.box(-3.4f, -2.5f, -3.5f, 3.5f, 0.15f, 0.5f);
	b.level();
	b.use(cap);
	clothesline(b, { 14.6f, -8.0f, roof }, { 14.6f, 6.0f, roof }, 5);
	jar(b, -14.0f, -24.0f, roof, 1.4f, 3.8f);
	jar(b, -11.0f, -25.4f, roof, 1.1f, 3.0f, { 0.42f, 0.24f, 0.16f, 0.85f, 0.0f, Smooth });
	aerial(b, { -9.0f, -4.0f, high - 2.0f }, 8.0f);

	teamBand(b, plan, 25.4f, 1.9f, 1.3f);
	teamBand(b, porch, 18.4f, 1.8f, 1.2f);
	teamBand(b, room, 37.0f, 1.8f, 1.2f);
	coils(b, ringOf(grown(plan, -1.4f), top), 3.4f);
	coils(b, ringOf(grown(room, -0.9f), high), 3.2f);
	sandbags(b, { 16.2f, -24.0f, roof }, { 16.2f, 4.0f, roof });
	sandbags(b, { -14.0f, -26.0f, roof }, { 12.0f, -26.0f, roof });
	sandbags(b, { 7.0f, 14.0f, deck }, { 7.0f, 27.0f, deck });
	sandbags(b, { 22.4f, -28.0f, 0.0f }, { 22.4f, -4.0f, 0.0f });
	flagOfTheirs(b, flag);
}

// A square hall under a broad dome, a frieze of painted tiles round its head, sheds of dark wood before two of its doors.
void domedHall(Builder &b)
{
	begin(b);
	b.gives(21.0f, 12.0f, 22.0f);
	b.gives(-21.0f, -10.0f, 21.0f);
	b.gives(9.0f, 3.0f, 45.0f);
	const Tint wall = { 0.54f, 0.52f, 0.37f, 0.9f, 0.0f, Plaster, 0.42f, 0.36f, 0.24f, 1.2f }, cap = { 0.70f, 0.67f, 0.50f, 0.9f, 0.0f, Plaster }, mauve = { 0.45f, 0.37f, 0.40f, 0.75f, 0.0f, Plaster }, plum = { 0.175f, 0.10f, 0.125f, 0.7f, 0.0f, Plaster }, milk = { 0.62f, 0.57f, 0.57f, 0.7f, 0.0f, Plaster }, pink = { 0.47f, 0.34f, 0.29f, 0.85f, 0.0f, Plaster };
	const float k = 18.8f, top = 41.0f, roof = 36.6f;
	const Line plan = rect(-k, k, -k, k);
	house(b, plan, -0.2f, top, wall, cap, { 0.30f, 0.27f, 0.17f, 0.95f, 0.0f, Plaster }, top - roof, 1.7f, 0.5f);
	Paint c = kGreenish.paint;
	c.field = pink;
	c.trim = { 0.60f, 0.49f, 0.42f, 0.85f, 0.0f, Plaster };
	for (int i = 0; i < 4; ++i)
	{
		const WallSide s = sideOf(static_cast<Facing>(i), -k, k, -k, k);
		blocks(b, s, 0.2f, s.width - 0.2f, 2.6f, 30.4f, 4.4f, 2.1f, wall, { 18.0f, 21.4f }, 0.45f, i + 1);
		b.use(mauve);
		b.plaque(s.at(k, 35.0f), s.right, kUp, k * 2.0f + 0.7f, 8.4f, 0.35f);
		for (float z : { 31.1f, 37.3f })
			mosaic(b, s.at(0.0f, z, 0.36f), s.right, kUp, k * 2.0f, 1.8f, 1.9f, plum, milk, 0.46f);
		repeat(b, s.right * 4.7f, 8);
		b.tint = plum;
		b.plaque(s.at(2.35f, 35.1f, 0.33f), s.right, kUp, 2.9f, 3.0f, 0.12f);
		b.tint = milk;
		b.plaque(s.at(2.35f, 35.1f, 0.44f), s.right, kUp, { { -1.0f, 0.0f }, { 0.0f, -1.1f }, { 1.0f, 0.0f }, { 0.0f, 1.1f } }, 0.1f);
		c.door = i % 2 ? Tint{ 0.20f, 0.12f, 0.085f, 0.8f, 0.0f, Wood } : Tint{ 0.31f, 0.19f, 0.145f, 0.8f, 0.0f, Wood };
		gate(b, s, k, 7.4f, 13.4f, 11.4f, 17.0f, c, i % 2 == 0, true, 1.6f);
		slits(b, s, { { 7.4f, 7.2f }, { k * 2.0f - 7.4f, 7.2f } }, 2.5f, 5.8f, toned(wall, 0.9f), i % 2 ? 1u : 2u);
		nailed(b, s, { { k, 6.0f } }, 7.6f, 7.6f);
		if (i % 2 == 0)
			continue;
		const float side = i == 1 ? 1.0f : -1.0f;
		leanTo(b, { 0.0f, 29.8f * side, 12.2f }, { 0.0f, 19.4f * side, 17.9f }, kFore, 10.2f, { 0.27f, 0.145f, 0.06f, 0.8f, 0.0f, Wood }, 0.5f);
		b.tint = { 0.50f, 0.32f, 0.25f, 0.85f, 0.0f, Wood };
		for (float x : { -4.0f, 4.0f })
		{
			bar(b, { x, 27.0f * side, -0.2f }, { x, 28.8f * side, 12.6f }, 0.36f);
			bar(b, { x, 28.4f * side, 8.0f }, { x, 24.4f * side, 14.8f }, 0.22f);
		}
	}
	const int n = 32; // the drum, a ring of tiles, the dome
	b.tint = cap;
	b.loft({ flat(around(0.0f, 0.0f, 16.6f, 8, 22.5f), roof - 0.1f), flat(around(0.0f, 0.0f, 16.6f, 8, 22.5f), 38.6f), flat(around(0.0f, 0.0f, 16.0f, 8, 22.5f), 39.1f) }, false, true);
	b.tint = mauve;
	b.loft({ flat(around(0.0f, 0.0f, 14.9f, n), 39.0f), flat(around(0.0f, 0.0f, 14.9f, n), 41.5f), flat(around(0.0f, 0.0f, 14.2f, n), 41.7f) }, false, false);
	const float r = 14.9f * std::cos(3.1415927f / static_cast<float>(n)), w = 2.0f * 14.9f * std::sin(3.1415927f / static_cast<float>(n));
	for (int i = 0; i < n; ++i)
	{
		const float a = 6.2831853f * (static_cast<float>(i) + 0.5f) / static_cast<float>(n);
		const V3 out = { std::cos(a), std::sin(a), 0.0f }, right = cross(kUp, out);
		b.use(plum);
		mosaic(b, out * r - right * (w * 0.5f) + kUp * 39.4f, right, kUp, w, 1.8f, 1.95f, plum, milk, 0.46f);
	}
	b.use({ 0.63f, 0.60f, 0.46f, 0.9f, 0.0f, Plaster });
	std::vector<Ring> rings;
	const float up[7] = { 0.0f, 0.24f, 0.46f, 0.66f, 0.83f, 0.95f, 1.0f }, out[7] = { 1.0f, 0.985f, 0.92f, 0.79f, 0.58f, 0.30f, 0.08f };
	for (int i = 0; i < 7; ++i)
		rings.push_back(flat(around(0.0f, 0.0f, 14.4f * out[i], n), 41.5f + 9.0f * up[i]));
	b.loft(rings, false, true);
	b.tint = kGilt;
	b.turned({ 0.0f, 0.0f, 50.2f }, { 0.0f, 0.0f, 53.0f }, { { 0.0f, 0.9f }, { 0.15f, 0.35f }, { 0.35f, 0.75f }, { 0.55f, 0.35f }, { 1.0f, 0.05f } }, 9);
	jar(b, 14.0f, -14.4f, roof, 1.4f, 3.8f);
	jar(b, 14.8f, 14.2f, roof, 1.2f, 3.2f);
	clothesline(b, { -15.4f, -8.0f, roof }, { -15.4f, 8.0f, roof }, 5, 6.4f);

	teamBand(b, plan, 28.0f, 1.9f, 1.6f);
	coils(b, ringOf(grown(plan, -0.8f), top), 3.6f);
	sandbags(b, { 21.4f, -12.0f, 0.0f }, { 21.4f, 12.0f, 0.0f });
	sandbags(b, { -7.0f, 32.0f, 0.0f }, { 7.0f, 32.0f, 0.0f });
	flagOfTheirs(b, { 0.0f, 0.0f, 43.8f });
}

// Four narrow floors: a great door on the lane, arched windows, rosettes along the foot, a duct on the roof.
void towerFlat(Builder &b)
{
	begin(b);
	b.gives(14.0f, 11.0f, 21.0f);
	b.gives(-15.0f, -12.0f, 17.0f);
	const Colours &c = kGreenish;
	const float x0 = -12.8f, x1 = 12.8f, y0 = -13.6f, y1 = 13.6f, top = 36.0f, roof = 33.4f;
	const Line plan = rect(x0, x1, y0, y1);
	house(b, plan, -0.2f, top, { 0.60f, 0.58f, 0.43f, 0.9f, 0.0f, Plaster, 0.43f, 0.35f, 0.24f, 0.9f }, { 0.74f, 0.71f, 0.56f, 0.9f, 0.0f, Plaster }, { 0.45f, 0.43f, 0.32f, 0.95f, 0.0f, Plaster }, top - roof, 2.3f, 0.0f);
	const WallSide front = sideOf(Front, x0, x1, y0, y1), left = sideOf(Left, x0, x1, y0, y1), back = sideOf(Back, x0, x1, y0, y1), right = sideOf(Right, x0, x1, y0, y1);
	Paint p = c.paint;
	p.leaf = { 0.075f, 0.24f, 0.31f, 0.7f, 0.0f, Wood };
	const Tint red = { 0.38f, 0.155f, 0.095f, 0.75f, 0.0f, Wood }, brown = { 0.18f, 0.11f, 0.07f, 0.8f, 0.0f, Wood };
	blocks(b, front, 0.2f, 27.0f, 5.6f, 35.0f, 3.8f, 1.9f, c.wall, { 16.0f, 8.0f }, 0.28f, 1);
	blocks(b, left, 0.2f, 25.4f, 5.6f, 35.0f, 3.8f, 1.9f, c.wall, { 1.0f, 9.0f }, 0.28f, 2, 0.07f, true);
	blocks(b, back, 0.2f, 27.0f, 5.6f, 35.0f, 3.8f, 1.9f, c.wall, { 10.0f, 30.0f }, 0.28f, 3);
	blocks(b, right, 0.2f, 25.4f, 5.6f, 35.0f, 3.8f, 1.9f, c.wall, { 10.0f, 30.0f }, 0.28f, 4);
	twinWindow(b, front, { { 14.8f, 18.2f } }, 7.2f, 8.4f, p, true);
	b.use(p.field);
	hoop(b, front.at(6.2f, 0.0f), front.right, kUp, archOf(6.6f, 12.8f), wider(archOf(6.6f, 12.8f), 1.2f), 0.7f);
	leaves(b, front.at(6.2f, 0.0f, 0.1f), front.right, 6.6f, 12.8f, archOf(6.6f, 12.8f), red, false);
	dado(b, front, 11.4f, 27.5f, 5.0f, c, 0.4f);
	p.door = { 0.36f, 0.22f, 0.165f, 0.8f, 0.0f, Wood };
	gate(b, left, 12.8f, 10.2f, 16.2f, 14.6f, 19.0f, p, true, true, 1.6f);
	dado(b, left, -0.3f, 5.2f, 5.0f, c, 0.4f);
	dado(b, left, 20.4f, 25.9f, 5.0f, c, 0.4f);
	paneWindow(b, left, { { 5.2f, 31.0f }, { 12.8f, 31.0f }, { 20.2f, 31.0f } }, 2.8f, 2.8f, kPane, 2u);
	slits(b, left, { { 5.2f, 20.8f }, { 12.8f, 20.8f }, { 20.2f, 20.8f } }, 2.6f, 5.8f, toned(c.cap, 0.95f), 5u);
	Paint dark = c.paint;
	archWindow(b, back, { { 8.6f, 19.6f }, { 19.0f, 19.6f } }, 3.8f, 7.6f, dark, 1u);
	paneWindow(b, back, { { 5.4f, 10.4f }, { 13.6f, 10.4f }, { 21.8f, 10.4f } }, 3.8f, 4.0f, kPane, 6u);
	dado(b, back, -0.3f, 27.5f, 5.0f, c, 0.4f);
	p.door = brown;
	gate(b, right, 14.4f, 7.4f, 13.2f, 11.4f, 17.0f, p, false, true, 1.5f);
	dado(b, right, -0.3f, 8.4f, 5.0f, c, 0.4f);
	dado(b, right, 20.4f, 25.9f, 5.0f, c, 0.4f);
	paneWindow(b, right, { { 6.4f, 23.4f }, { 18.6f, 23.4f } }, 3.8f, 4.2f, kPane, 1u);
	aircons(b, right, { { 18.6f, 19.8f } });
	nailed(b, front, { { 14.8f, 21.8f }, { 6.2f, 6.0f } }, 7.0f, 6.4f);
	nailed(b, left, { { 12.8f, 7.0f }, { 5.2f, 23.4f } }, 8.0f, 6.4f);
	nailed(b, back, { { 8.6f, 23.0f }, { 13.6f, 10.4f } }, 4.8f, 5.6f);
	washing(b, back.at(3.0f, 16.6f, 1.6f), back.at(24.0f, 16.2f, 1.6f), 6);
	b.use(kOldIron);
	for (float a : { 3.0f, 24.0f })
		bar(b, back.at(a, 16.5f), back.at(a, 16.5f, 1.9f), 0.16f);
	const Tint tin = { 0.70f, 0.69f, 0.64f, 0.5f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.25f };
	b.use(tin); // the duct: a long box, a shorter one across, their ends cut slanting
	b.block({ { { -7.0f, 6.0f, roof }, { -7.0f, 8.4f, roof }, { -7.0f, 8.4f, roof + 2.2f }, { -7.0f, 6.0f, roof + 2.2f } }, { { 6.8f, 6.0f, roof }, { 6.8f, 8.4f, roof }, { 4.8f, 8.4f, roof + 2.2f }, { 4.8f, 6.0f, roof + 2.2f } } });
	b.block({ { { -2.6f, 6.1f, roof }, { -0.2f, 6.1f, roof }, { -0.2f, 6.1f, roof + 2.1f }, { -2.6f, 6.1f, roof + 2.1f } }, { { -2.6f, -5.2f, roof }, { -0.2f, -5.2f, roof }, { -0.2f, -3.4f, roof + 2.1f }, { -2.6f, -3.4f, roof + 2.1f } } });
	b.tint = toned(tin, 0.74f);
	for (float x : { -4.4f, 1.6f, 4.2f })
		b.loft({ rectAt(x - 0.2f, x + 0.2f, 5.8f, 8.6f, roof), rectAt(x - 0.2f, x + 0.2f, 5.8f, 8.6f, roof + 2.4f) }, false, true);
	crateOf(b, -8.3f, 7.6f, roof, 2.9f, 5.2f, 3.1f, { 0.56f, 0.52f, 0.38f, 0.85f, 0.0f, Wood });
	clothesline(b, { 6.6f, -9.4f, roof }, { -7.4f, -9.4f, roof }, 5, 5.0f);
	saucer(b, { 7.6f, 0.0f, roof + 2.6f }, { 1.0f, -0.4f, 0.0f }, 1.9f);

	teamBand(b, plan, 31.6f, 1.8f, 1.3f);
	manRoof(b, x0, x1, y0, y1, roof, top, 3.4f);
	flagOfTheirs(b, { 0.0f, 0.0f, 31.7f });
}

// Ornament in relief above a pair of lancets: two squares laced into a star, lozenges below and above it on a stem.
void strapwork(Builder &b, V3 at, V3 right, Tint tint)
{
	b.use(tint);
	auto ring = [&](float z, float r, int n, float turn, float broad) {
		Line in;
		for (int i = 0; i < n; ++i)
		{
			const float a = turn + 6.2831853f * static_cast<float>(i) / static_cast<float>(n);
			in.push_back({ r * std::cos(a), r * std::sin(a) });
		}
		hoop(b, at + kUp * z, right, kUp, in, wider(in, broad, true), 0.32f, true);
	};
	ring(4.6f, 2.5f, 4, 0.0f, 0.4f);
	ring(4.6f, 2.5f, 4, 0.7853982f, 0.4f);
	ring(4.6f, 0.7f, 8, 0.0f, 0.4f);
	ring(9.0f, 1.1f, 4, 0.0f, 0.4f);
	ring(0.9f, 0.6f, 4, 0.0f, 0.4f);
	for (P2 p : { P2{ 0.0f, 7.4f }, P2{ 0.0f, 10.8f } })
		b.plaque(at + kUp * p.y, right, kUp, 0.42f, 1.0f, 0.32f);
}
// A fluted column against a wall, its foot and its head.
void halfColumn(Builder &b, V3 foot, float h, float r)
{
	b.turned(foot, foot + kUp * h, { { 0.0f, r * 1.5f }, { 0.05f, r * 1.5f }, { 0.06f, r * 1.12f }, { 0.10f, r }, { 0.87f, r * 0.9f }, { 0.88f, r * 1.15f }, { 0.93f, r * 1.2f }, { 0.94f, r * 1.55f }, { 1.0f, r * 1.55f } }, 10, false);
}
// A rich man's house once: columns and an entablature round its blue door, a hall of two arches behind, blue tiles along its foot.
void archedHouse(Builder &b)
{
	begin(b);
	b.gives(22.0f, -9.0f, 18.0f);
	b.gives(-22.0f, 8.0f, 18.0f);
	b.gives(-15.0f, 17.0f, 12.0f);
	const Tint wall = { 0.64f, 0.46f, 0.21f, 0.9f, 0.0f, Plaster, 0.46f, 0.29f, 0.15f, 1.0f }, cream = { 0.76f, 0.65f, 0.42f, 0.85f, 0.0f, Plaster }, navy = { 0.11f, 0.12f, 0.22f, 0.6f, 0.0f, Plaster }, orange = { 0.52f, 0.29f, 0.17f, 0.6f, 0.0f, Plaster }, white = { 0.70f, 0.67f, 0.63f, 0.6f, 0.0f, Plaster }, maroon = { 0.20f, 0.085f, 0.075f, 0.6f, 0.0f, Plaster }, blue = { 0.055f, 0.19f, 0.27f, 0.75f, 0.0f, Wood };
	const float x0 = -20.0f, x1 = 20.0f, y0 = -15.1f, y1 = 15.1f, top = 27.2f, roof = 24.4f, inner = -6.4f, thick = 1.6f;
	const Line plan = rect(x0, x1, y0, y1);
	const WallSide front = sideOf(Front, x0, x1, y0, y1), left = sideOf(Left, x0, x1, y0, y1), back = sideOf(Back, x0, x1, y0, y1), right = sideOf(Right, x0, x1, y0, y1);
	b.use(wall);
	for (const WallSide &s : { front, left, back })
	{
		++b.shape;
		b.face({ s.at(0.0f, -0.2f), s.at(s.width, -0.2f), s.at(s.width, top - 1.0f), s.at(0.0f, top - 1.0f) });
	}
	const std::vector<Opening> gaps = { { 12.9f, 9.8f, 17.2f }, { 27.1f, 9.8f, 17.2f } };
	arcade(b, right, -0.2f, top - 1.0f, thick, gaps, wall, toned(wall, 0.9f));
	parapet(b, plan, top - 1.1f, top, cream, wall, { 0.60f, 0.45f, 0.23f, 0.95f, 0.0f, Ground }, top - roof, 1.9f);
	const Tint inside = toned(cream, 0.86f); // the hall
	b.tint = inside;
	++b.shape;
	b.face({ { x0, inner, 0.0f }, { x1, inner, 0.0f }, { x1, inner, 21.0f }, { x0, inner, 21.0f } });
	for (float x : { x0 + 1.4f, x1 - 1.4f })
	{
		const float d = x < 0.0f ? 1.0f : -1.0f;
		++b.shape;
		b.face({ { x, d > 0.0f ? y0 : inner, 0.0f }, { x, d > 0.0f ? inner : y0, 0.0f }, { x, d > 0.0f ? inner : y0, 21.0f }, { x, d > 0.0f ? y0 : inner, 21.0f } });
	}
	b.tint = kDarkWood;
	++b.shape;
	b.face({ { x0, y0, 20.4f }, { x0, inner, 20.4f }, { x1, inner, 20.4f }, { x1, y0, 20.4f } });
	b.tint = navy;
	b.plate(rect(x0 + 0.3f, x1 - 0.3f, y0 + 0.2f, inner), 0.0f, 0.8f, 0.05f);
	mosaic(b, { x0 + 2.0f, y0 + 0.6f, 0.8f }, kFore, kLeft, 36.0f, 7.6f, 3.8f, orange, white, 0.48f);
	b.use(white);
	for (float x : { -7.2f, 7.0f }) // its two tiled pillars
	{
		b.loft({ rectAt(x - 1.3f, x + 1.3f, -9.4f, -6.8f, 0.6f), rectAt(x - 1.3f, x + 1.3f, -9.4f, -6.8f, 20.4f) }, false, false);
		mosaic(b, { x - 1.3f, -9.4f, 1.6f }, kFore, kUp, 2.6f, 17.6f, 2.5f, maroon, white, 0.46f);
	}
	const WallSide hall = { { x0, inner, 0.0f }, kFore, x1 - x0 };
	plankDoor(b, hall, 27.0f, 0.8f, 5.6f, 11.6f, blue, cream, 0.8f);
	jar(b, -16.0f, -9.0f, 0.8f, 1.5f, 4.4f);

	for (const WallSide &s : { front, left, back, right }) // blue tiles along the foot
	{
		std::vector<P2> runs = { { -0.3f, s.width + 0.3f } };
		if (s.right.x < -0.5f)
			runs = { { -0.3f, 11.4f }, { 28.6f, s.width + 0.3f } };
		else if (s.right.x > 0.5f)
			runs = { { -0.3f, 4.8f }, { 35.2f, s.width + 0.3f } };
		for (P2 r : runs)
		{
			const float m = (r.x + r.y) * 0.5f, w = r.y - r.x;
			b.use(navy);
			b.plaque(s.at(m, 1.7f), s.right, kUp, w, 3.8f, 0.3f);
			b.tint = cream;
			b.plaque(s.at(m, 3.9f), s.right, kUp, w, 0.6f, 0.55f);
			mosaic(b, s.at(r.x + 0.2f, 0.4f, 0.3f), s.right, kUp, w - 0.4f, 3.0f, 2.7f, orange, { 0.30f, 0.38f, 0.30f, 0.6f, 0.0f, Plaster }, 0.45f);
		}
	}
	for (float a : { 7.2f, 21.6f }) // windows in frames of white tiles
	{
		const V3 o = front.at(a, 12.6f), out = front.out();
		b.use(white);
		hoop(b, o, front.right, kUp, { { -2.8f, -3.7f }, { 2.8f, -3.7f }, { 2.8f, 3.7f }, { -2.8f, 3.7f } }, { { -5.0f, -6.7f }, { 5.0f, -6.7f }, { 5.0f, 6.7f }, { -5.0f, 6.7f } }, 0.4f, true);
		for (float side : { -5.0f, 2.8f })
			mosaic(b, o + front.right * side - kUp * 6.7f + out * 0.4f, front.right, kUp, 2.2f, 13.4f, 2.2f, side < 0.0f ? maroon : navy, white, 0.45f);
		for (float up : { -6.5f, 4.1f })
			mosaic(b, o - front.right * 2.8f + kUp * up + out * 0.4f, front.right, kUp, 5.6f, 2.2f, 2.0f, up < 0.0f ? navy : maroon, white, 0.45f);
	}
	smallWindow(b, front, { { 7.2f, 12.6f }, { 21.6f, 12.6f } }, 3.2f, 5.4f, cream, { 0.17f, 0.08f, 0.06f, 0.8f, 0.0f, Wood }, 1u);
	smallWindow(b, back, { { 7.4f, 11.0f }, { 20.0f, 11.0f } }, 3.2f, 5.6f, toned(cream, 0.8f), { 0.16f, 0.09f, 0.06f, 0.8f, 0.0f, Wood }, 2u);
	b.use(kOldWood);
	for (float a : { 7.4f, 20.0f })
		b.plaque(back.at(a, 15.0f), back.right, kUp, 5.8f, 1.0f, 0.8f);
	bare(b, back, 14.0f, 6.6f, 8.0f, 4.6f, { 0.44f, 0.27f, 0.17f, 0.92f, 0.0f, Brick, 0.42f, 0.33f, 0.22f }, 3);
	const V3 door = left.at(20.0f, 0.0f); // the blue door
	b.use(cream);
	hoop(b, door, left.right, kUp, archOf(8.2f, 16.4f), archOf(12.0f, 18.3f), 0.55f);
	b.tint = toned(cream, 0.62f); // joints between its wedges
	for (int i = 0; i < 7; ++i)
	{
		const float a = 0.35f + 0.41f * static_cast<float>(i), c = std::cos(a), s = std::sin(a);
		const V3 p = door + left.out() * 0.6f + kUp * 12.3f + left.right * (c * 5.05f) + kUp * (s * 5.05f), along = unit(left.right * c + kUp * s);
		sheet(b, p, along, cross(left.out(), along), 1.7f, 0.16f);
	}
	leaves(b, door + left.out() * 0.1f, left.right, 8.2f, 16.4f, archOf(8.2f, 16.4f), blue, false);
	b.use(cream);
	for (float a : { 12.8f, 27.2f })
		halfColumn(b, left.at(a, 0.0f, 0.9f), 17.6f, 0.95f);
	for (float a : { 6.2f, 20.0f, 33.8f })
		halfColumn(b, right.at(a, 0.0f, 0.7f), 18.0f, 1.05f);
	for (int i = 0; i < 3; ++i) // the entablatures
	{
		const float z = 18.1f + 0.85f * static_cast<float>(i), reach = 1.5f + 0.45f * static_cast<float>(i);
		b.plaque(left.at(20.0f, z), left.right, kUp, 17.6f + 0.8f * static_cast<float>(i), 0.8f, reach);
		b.plaque(right.at(20.0f, z + 0.5f), right.right, kUp, 32.0f + 0.8f * static_cast<float>(i), 0.8f, reach);
	}
	b.tint = toned(cream, 0.92f);
	for (const Opening &g : gaps)
		hoop(b, right.at(g.a, 0.0f), right.right, kUp, archOf(g.w, g.h), wider(archOf(g.w, g.h), 0.9f), 0.5f);
	slits(b, left, { { 5.0f, 5.8f }, { 7.4f, 5.8f }, { 32.6f, 5.8f }, { 35.0f, 5.8f } }, 1.7f, 6.4f, cream, 0x5u);
	for (float a : { 6.2f, 33.8f })
		strapwork(b, left.at(a, 12.8f, 0.05f), left.right, { 0.30f, 0.19f, 0.09f, 0.85f, 0.0f, Plaster });
	nailed(b, front, { { 21.6f, 12.6f } }, 4.4f, 6.0f);
	nailed(b, left, { { 20.0f, 7.0f }, { 6.2f, 9.0f } }, 7.0f, 7.0f);

	b.use(cream); // the stair's hutch under old tiles
	b.block({ { { 3.4f, 0.0f, roof - 0.1f }, { 3.4f, 13.4f, roof - 0.1f }, { 3.4f, 13.4f, 37.8f }, { 3.4f, 0.0f, 37.8f } }, { { 18.0f, 0.0f, roof - 0.1f }, { 18.0f, 13.4f, roof - 0.1f }, { 18.0f, 13.4f, 35.4f }, { 18.0f, 0.0f, 35.4f } } });
	leanTo(b, { 18.3f, 6.7f, 35.5f }, { 3.1f, 6.7f, 38.0f }, kLeft, 14.2f, { 0.35f, 0.185f, 0.12f, 0.8f, 0.0f, Tiles }, 0.6f);
	plankDoor(b, { { 3.4f, 0.0f, 0.0f }, kFore, 14.6f }, 5.0f, roof, 3.8f, 8.0f, { 0.24f, 0.13f, 0.09f, 0.8f, 0.0f, Wood }, toned(cream, 0.85f), 0.5f);
	b.use(kDirtyConcrete);
	b.loft({ rectAt(-17.2f, -14.2f, 6.6f, 12.0f, roof), rectAt(-17.2f, -14.2f, 6.6f, 12.0f, 30.0f), rectAt(-16.7f, -14.7f, 7.1f, 11.5f, 30.0f), rectAt(-16.7f, -14.7f, 7.1f, 11.5f, 28.0f) }, false, false);
	b.tint = kBore;
	stripe(b, -16.7f, -14.7f, 7.1f, 11.5f, 28.1f);
	clothesline(b, { -13.0f, -10.4f, roof }, { 12.0f, -10.4f, roof }, 8);
	carpet(b, { -6.4f, 4.0f, roof + 0.05f }, kLeft, kAft, 9.4f, 5.6f, { 0.12f, 0.20f, 0.27f, 0.95f }, { 0.46f, 0.32f, 0.19f, 0.95f });
	jar(b, -16.0f, -4.0f, roof, 1.3f, 3.6f);

	teamBand(b, plan, 23.4f, 1.9f, 1.8f);
	coils(b, ringOf(grown(plan, -0.9f), top), 3.4f);
	sandbags(b, { 16.8f, -12.0f, roof }, { 16.8f, -2.0f, roof });
	sandbags(b, { -4.0f, 12.0f, roof }, { -12.0f, 12.0f, roof });
	sandbags(b, { 22.2f, -13.0f, 0.0f }, { 22.2f, 13.0f, 0.0f });
	flagOfTheirs(b, { 8.65f, 6.7f, 33.8f });
}

// A hut of mud with horns at its corners, a dome on a drum, an awning before its door.
void domeHut(Builder &b)
{
	begin(b);
	b.gives(16.0f, -9.0f, 13.0f);
	b.gives(-16.0f, 8.0f, 13.0f);
	b.gives(6.0f, 8.0f, 26.0f);
	const Tint mud = { 0.62f, 0.58f, 0.44f, 0.92f, 0.0f, Plaster, 0.50f, 0.42f, 0.28f, 1.0f }, pale = { 0.70f, 0.66f, 0.52f, 0.92f, 0.0f, Plaster }, white = { 0.72f, 0.69f, 0.60f, 0.85f, 0.0f, Plaster }, brown = { 0.20f, 0.15f, 0.09f, 0.85f, 0.0f, Wood };
	const float k = 14.8f, roof = 18.0f;
	Line edge; // more points towards the corners, where the wall sweeps up
	std::vector<float> high;
	const float along[7] = { 0.0f, 0.06f, 0.14f, 0.26f, 0.5f, 0.74f, 0.88f }, up[7] = { 23.0f, 21.4f, 20.1f, 19.4f, 19.2f, 19.4f, 20.1f };
	const Line plan = rect(-k, k, -k, k);
	for (size_t i = 0; i < 4u; ++i)
		for (int j = 0; j < 7; ++j)
		{
			const P2 p = plan[i], q = plan[(i + 1u) % 4u];
			edge.push_back({ p.x + (q.x - p.x) * along[j], p.y + (q.y - p.y) * along[j] });
			high.push_back(up[j]);
		}
	auto ring = [&](float by, float down) {
		Ring r = flat(grown(edge, by), 0.0f);
		for (size_t i = 0; i < r.size(); ++i)
			r[i].z = high[i] - down;
		return r;
	};
	b.tint = mud;
	b.loft({ flat(grown(edge, 0.7f), -0.2f), flat(grown(edge, 0.5f), 2.0f), flat(grown(edge, 0.1f), 3.4f), flat(edge, 16.0f), ring(0.0f, 0.4f) }, false, false);
	b.tint = pale;
	b.loft({ ring(0.0f, 0.4f), ring(-0.35f, 0.0f), ring(-1.2f, 0.0f), ring(-1.6f, 0.5f) }, false, false);
	b.tint = mud;
	b.loft({ ring(-1.6f, 0.5f), flat(grown(edge, -1.7f), roof) }, false, false);
	b.tint = { 0.52f, 0.46f, 0.32f, 0.95f, 0.0f, Plaster };
	++b.shape;
	b.face(flat(rect(-k + 1.7f, k - 1.7f, -k + 1.7f, k - 1.7f), roof));
	const float turn = 22.5f, r = 12.9f; // the drum, a window in every other side
	b.tint = mud;
	b.loft({ flat(around(0.0f, 0.0f, r, 8, turn), roof - 0.1f), flat(around(0.0f, 0.0f, r, 8, turn), 22.9f), flat(around(0.0f, 0.0f, r - 0.4f, 8, turn), 23.4f), flat(around(0.0f, 0.0f, 10.8f, 8, turn), 23.1f) }, false, true);
	const Line ring8 = around(0.0f, 0.0f, r, 8, turn);
	for (size_t i = 0; i < 8u; ++i)
	{
		const WallSide s = edgeOf(ring8, i);
		smallWindow(b, s, { { s.width * 0.5f, 20.9f } }, 1.8f, 2.0f, pale, brown, i % 3u == 0u ? kAll : 0u);
	}
	const int n = 32;
	b.use({ 0.66f, 0.62f, 0.47f, 0.92f, 0.0f, Plaster });
	std::vector<Ring> rings;
	const float z[8] = { 0.0f, 0.10f, 0.32f, 0.54f, 0.74f, 0.90f, 0.98f, 1.0f }, out[8] = { 1.03f, 1.02f, 0.97f, 0.86f, 0.68f, 0.42f, 0.19f, 0.05f };
	for (int i = 0; i < 8; ++i)
		rings.push_back(flat(around(0.0f, 0.0f, 10.4f * out[i], n), 23.0f + 11.3f * z[i]));
	b.loft(rings, false, true);
	b.tint = pale; // a rope of plaster round its foot, a knob on top
	b.loft({ flat(around(0.0f, 0.0f, 10.6f, n), 23.0f), flat(around(0.0f, 0.0f, 11.2f, n), 23.4f), flat(around(0.0f, 0.0f, 11.2f, n), 24.0f), flat(around(0.0f, 0.0f, 10.5f, n), 24.4f) }, false, false);
	b.turned({ 0.0f, 0.0f, 34.0f }, { 0.0f, 0.0f, 36.0f }, { { 0.0f, 1.3f }, { 0.3f, 0.7f }, { 0.55f, 1.0f }, { 0.8f, 0.7f }, { 1.0f, 0.1f } }, 9);

	const WallSide front = sideOf(Front, -k, k, -k, k), left = sideOf(Left, -k, k, -k, k), back = sideOf(Back, -k, k, -k, k), right = sideOf(Right, -k, k, -k, k);
	b.use(white);
	hoop(b, front.at(k, 0.2f), front.right, kUp, oblong(5.4f, 13.6f), oblong(6.8f, 14.3f), 0.6f);
	b.tint = kShade;
	flatShape(b, front.at(k, 0.2f, 0.13f), front.right, kUp, oblong(5.4f, 13.6f));
	shining(b, { 0.8f, 0.58f, 0.3f }, [&] { sheet(b, front.at(k, 6.6f, 0.2f), front.right, kUp, 5.0f, 12.6f); });
	b.use({ 0.46f, 0.13f, 0.09f, 0.95f, 0.0f, Cloth, 0.30f, 0.09f, 0.07f, 0.6f }); // a curtain drawn aside
	b.plaque(front.at(k - 1.8f, 7.2f, 0.2f), front.right, kUp, { { -0.9f, -6.6f }, { -0.1f, -6.8f }, { 0.4f, -3.0f }, { 1.4f, 6.4f }, { -0.9f, 6.4f } }, 0.25f);
	smallWindow(b, front, { { 6.4f, 10.8f }, { 23.4f, 10.8f } }, 3.2f, 4.6f, white, brown, 2u);
	smallWindow(b, left, { { 5.8f, 10.9f }, { k, 10.9f }, { 23.4f, 10.9f } }, 2.8f, 4.4f, white, brown, 5u);
	smallWindow(b, back, { { 5.2f, 10.9f }, { 24.0f, 10.9f } }, 3.0f, 4.4f, white, brown, 1u);
	smallWindow(b, right, { { 9.8f, 10.9f }, { 20.4f, 10.9f } }, 2.8f, 4.4f, white, brown, 2u);
	plankDoor(b, back, 14.4f, 0.2f, 5.2f, 12.6f, { 0.47f, 0.36f, 0.16f, 0.8f, 0.0f, Wood }, toned(white, 0.86f), 0.7f);
	nailed(b, front, { { 23.4f, 10.8f } }, 4.0f, 5.0f);
	nailed(b, left, { { 5.8f, 10.9f }, { 23.4f, 10.9f } }, 3.8f, 5.0f);
	nailed(b, back, { { 5.2f, 10.9f }, { 14.4f, 6.0f } }, 4.6f, 5.6f);
	const Tint stripes[3] = { { 0.20f, 0.42f, 0.09f, 0.9f }, { 0.72f, 0.64f, 0.18f, 0.9f }, { 0.64f, 0.31f, 0.12f, 0.9f } };
	for (int i = 0; i < 9; ++i)
	{
		const float a = 10.2f + 1.06f * static_cast<float>(i);
		b.use(stripes[i % 3]);
		canopy(b, front, a, a + 1.06f, { { 0.0f, 19.6f }, { 2.4f, 18.8f }, { 4.8f, 17.4f }, { 6.2f, 15.2f }, { 6.3f, 14.4f } }, 1, stripes[i % 3], stripes[i % 3]);
	}
	b.use({ 0.60f, 0.52f, 0.36f, 0.9f, 0.0f, Wood });
	for (float y : { -4.0f, 4.0f })
		bar(b, { k + 7.6f, y * 1.12f, -0.2f }, { k + 5.9f, y, 15.6f }, 0.34f);
	bar(b, { k + 5.9f, -4.8f, 15.4f }, { k + 5.9f, 4.9f, 15.4f }, 0.26f);
	b.use(kRopeBed); // a bench in its shade, jars
	b.box(k + 0.6f, k + 2.6f, 4.0f, 9.6f, 1.6f, 2.1f);
	for (float y : { 4.6f, 9.0f })
		b.box(k + 0.8f, k + 2.4f, y - 0.25f, y + 0.25f, -0.1f, 1.6f);
	jar(b, k + 2.0f, -6.4f, -0.1f, 1.5f, 4.2f);
	jar(b, k + 1.9f, -9.4f, -0.1f, 1.2f, 3.2f, { 0.42f, 0.24f, 0.16f, 0.85f, 0.0f, Smooth });
	b.use(kPole); // ends of the beams that carry the roof
	for (const WallSide &s : { left, right, back })
	{
		repeat(b, s.right * 5.3f, 5);
		b.turned(s.at(4.2f, 17.0f, -0.2f), s.at(4.2f, 17.0f, 1.5f), { { 0.0f, 0.42f }, { 1.0f, 0.38f } }, 6);
	}

	b.use(kTeam); // (ends the row of beams)
	teamBand(b, rect(-13.6f, 13.6f, -13.6f, 13.6f), 19.0f, 3.2f, 0.3f);
	coils(b, ringOf(around(0.0f, 0.0f, 12.0f, 12), 23.4f), 2.8f);
	sandbags(b, { 17.4f, -13.0f, 0.0f }, { 17.4f, -10.0f, 0.0f });
	sandbags(b, { 17.4f, 10.6f, 0.0f }, { 17.4f, 14.0f, 0.0f });
	sandbags(b, { 10.0f, 17.0f, 0.0f }, { -10.0f, 17.0f, 0.0f });
	flagOfTheirs(b, { 0.0f, 0.0f, 28.0f });
}

// A merchant's house: a tall middle under a hipped roof, a lower wing on either side; a loggia looks over an open hall.
void merchantHouse(Builder &b)
{
	begin(b);
	b.gives(22.0f, 12.0f, 30.0f);
	b.gives(-21.0f, -14.0f, 30.0f);
	b.gives(12.0f, 33.0f, 18.0f);
	const Tint wall = { 0.66f, 0.51f, 0.28f, 0.9f, 0.0f, Plaster, 0.48f, 0.34f, 0.19f, 0.8f }, cap = { 0.76f, 0.62f, 0.37f, 0.9f, 0.0f, Plaster }, trim = { 0.52f, 0.39f, 0.21f, 0.85f, 0.0f, Plaster }, deck = { 0.62f, 0.50f, 0.30f, 0.95f, 0.0f, Plaster }, door = { 0.48f, 0.225f, 0.075f, 0.75f, 0.0f, Wood }, pane = { 0.145f, 0.095f, 0.07f, 0.8f, 0.0f, Wood }, cover = { 0.35f, 0.195f, 0.085f, 0.8f, 0.0f, Tiles };
	const float x0 = -19.8f, x1 = 19.8f, y0 = -16.8f, y1 = 16.0f, top = 43.5f, seam = 21.6f, wx = 14.8f, wy = 31.6f, wing = 34.0f, wdeck = 31.0f, py = -31.6f, porch = 20.0f, pdeck = 17.6f, thick = 1.8f;
	const Line plan = rect(x0, x1, y0, y1), east = rect(-wx, wx, y1 - 1.5f, wy), west = rect(x0 - 0.2f, x1 + 0.2f, py, y0 + 1.5f);
	const WallSide front = sideOf(Front, x0, x1, y0, y1), back = sideOf(Back, x0, x1, y0, y1), left = sideOf(Left, x0, x1, y0, y1), right = sideOf(Right, x0, x1, y0, y1);
	b.use(wall);
	b.loft({ flat(grown(plan, 0.45f), -0.2f), flat(grown(plan, 0.3f), 1.8f), flat(plan, 2.6f), flat(plan, seam) }, false, false);
	for (const WallSide &s : { front, left, back })
	{
		b.tint = wall;
		++b.shape;
		b.face({ s.at(0.0f, seam), s.at(s.width, seam), s.at(s.width, 42.0f), s.at(0.0f, 42.0f) });
	}
	const Opening loggia = { 22.6f, 18.4f, 37.4f, 0.2f };
	arcade(b, right, pdeck - 0.2f, 42.0f, thick, { loggia }, wall, toned(wall, 0.85f));
	const float deep = -8.4f; // the loggia's room
	b.tint = toned(wall, 0.92f);
	++b.shape;
	b.face({ { x0, deep, seam - 4.0f }, { x1, deep, seam - 4.0f }, { x1, deep, 42.0f }, { x0, deep, 42.0f } });
	b.tint = deck;
	stripe(b, x0 + 0.3f, x1 - 0.3f, y0, deep, seam - 0.4f);
	b.tint = kDarkWood;
	++b.shape;
	b.face({ { x0, y0, 40.0f }, { x0, deep, 40.0f }, { x1, deep, 40.0f }, { x1, y0, 40.0f } });
	plankDoor(b, { { x0, deep, 0.0f }, kFore, x1 - x0 }, 18.0f, seam - 0.4f, 5.0f, 9.4f, door, trim, 0.8f);
	const Line arch = archOf(loggia.w, loggia.h - pdeck, loggia.point);
	b.use(trim);
	hoop(b, right.at(loggia.a, pdeck), right.right, kUp, arch, wider(arch, 0.9f), 0.5f);
	b.plaque(right.at(loggia.a, 40.0f), right.right, kUp, 22.4f, 0.7f, 0.7f);
	for (float a : { loggia.a - 11.2f, loggia.a + 11.2f })
		b.plaque(right.at(a, 30.0f), right.right, kUp, 0.7f, 20.0f, 0.5f);
	ledge(b, plan, seam - 0.6f, 1.2f, 0.45f, cap);
	parapet(b, plan, 41.8f, top, cap, wall, kDarkWood, 1.6f, 1.4f, 0.45f, 0.25f);
	const V3 peak = { 0.0f, -0.4f, 53.0f }; // the hipped roof
	const Ring eaves = flat(grown(plan, -1.5f), 42.4f);
	b.use(cover);
	++b.shape;
	for (size_t i = 0; i < 4u; ++i)
		b.face({ eaves[i], eaves[(i + 1u) % 4u], peak });
	b.tint = toned(cover, 1.3f);
	for (const V3 &p : eaves)
		bar(b, p + kUp * 0.2f, peak + kUp * 0.1f, 0.42f);
	b.tint = kClayPot;
	b.turned(peak - kUp * 0.4f, peak + kUp * 2.0f, { { 0.0f, 1.1f }, { 0.3f, 0.6f }, { 0.55f, 0.9f }, { 1.0f, 0.08f } }, 8);
	for (const WallSide &s : { front, back }) // a panel in relief round the upper windows
	{
		const Line in = { { -14.6f, 24.4f }, { 14.6f, 24.4f }, { 14.6f, 40.2f }, { -14.6f, 40.2f } };
		b.use(cap);
		hoop(b, s.at(s.width * 0.5f, 0.0f), s.right, kUp, in, grown(in, 0.8f), 0.45f, true);
	}
	smallWindow(b, front, { { 15.5f, 35.6f }, { 5.6f, 28.4f }, { 10.2f, 28.4f } }, 2.2f, 3.4f, trim, pane, 1u);
	plankDoor(b, front, 18.0f, 0.0f, 6.0f, 12.0f, door, trim, 1.1f);
	smallWindow(b, back, { { 5.4f, 36.4f }, { 26.4f, 28.4f } }, 2.2f, 3.4f, trim, pane, 2u);
	smallWindow(b, left, { { 10.4f, 38.4f }, { 29.2f, 38.4f } }, 2.0f, 3.2f, trim, pane, 1u);
	plankDoor(b, left, 19.8f, wdeck, 5.0f, 8.4f, door, trim, 0.9f);
	smallWindow(b, right, { { 4.6f, 35.8f }, { 36.4f, 35.8f }, { 5.2f, 25.4f } }, 2.0f, 3.2f, trim, pane, 4u);

	house(b, east, -0.2f, wing, wall, cap, deck, wing - wdeck, 1.4f, 0.4f); // the wing to the left
	ledge(b, east, 30.4f, 1.1f, 0.5f, cap);
	ledge(b, east, seam - 0.6f, 1.0f, 0.4f, cap);
	const WallSide gable = sideOf(Left, -wx, wx, y1, wy), side = sideOf(Front, -wx, wx, y1, wy), rear = sideOf(Back, -wx, wx, y1, wy);
	plankDoor(b, gable, 14.8f, 0.0f, 6.0f, 10.4f, door, trim, 1.1f);
	smallWindow(b, gable, { { 5.6f, 6.0f }, { 24.0f, 6.0f }, { 14.4f, 26.0f } }, 2.2f, 3.4f, trim, pane, 5u);
	smallWindow(b, side, { { 4.4f, 6.0f }, { 9.6f, 25.6f } }, 2.2f, 3.4f, trim, pane, 2u);
	smallWindow(b, rear, { { 8.0f, 25.6f }, { 8.0f, 8.0f } }, 2.2f, 3.4f, trim, pane, 1u);

	const WallSide low = sideOf(Right, x0 - 0.2f, x1 + 0.2f, py, y0), flank = sideOf(Front, x0 - 0.2f, x1 + 0.2f, py, y0), other = sideOf(Back, x0 - 0.2f, x1 + 0.2f, py, y0); // the open hall to the right
	const std::vector<Opening> arches = { { 10.8f, 6.8f, 12.0f, 0.1f }, { 19.2f, 6.8f, 12.0f, 0.1f }, { 27.6f, 6.8f, 12.0f, 0.1f } };
	arcade(b, low, -0.2f, porch - 1.0f, 1.6f, arches, wall, toned(wall, 0.8f));
	for (const WallSide &s : { flank, other })
	{
		b.tint = wall;
		++b.shape;
		b.face({ s.at(0.0f, -0.2f), s.at(s.width, -0.2f), s.at(s.width, porch - 1.0f), s.at(0.0f, porch - 1.0f) });
		b.tint = toned(wall, 0.8f);
		++b.shape;
		b.face({ s.at(s.width, 0.0f, -1.4f), s.at(0.0f, 0.0f, -1.4f), s.at(0.0f, porch - 3.0f, -1.4f), s.at(s.width, porch - 3.0f, -1.4f) });
	}
	b.tint = kDarkWood;
	++b.shape;
	b.face({ { x0, py, 16.8f }, { x0, y0, 16.8f }, { x1, y0, 16.8f }, { x1, py, 16.8f } });
	b.tint = deck;
	b.plate(rect(x0, x1, py + 0.2f, y0), 0.0f, 0.8f, 0.05f);
	b.plate(rect(-14.0f, 13.4f, py - 1.8f, py + 0.4f), -0.2f, 1.0f, 0.2f);
	parapet(b, west, porch - 1.1f, porch, cap, wall, deck, porch - pdeck, 1.4f);
	ledge(b, west, 16.0f, 1.0f, 0.5f, cap);
	b.use(trim);
	for (const Opening &g : arches)
		hoop(b, low.at(g.a, 0.0f), low.right, kUp, archOf(g.w, g.h, g.point), wider(archOf(g.w, g.h, g.point), 0.8f), 0.4f);
	plankDoor(b, { { x0, y0, 0.0f }, kFore, x1 - x0 }, 19.2f, 0.8f, 5.8f, 10.4f, door, trim, 0.9f);
	const Tint brick = { 0.46f, 0.30f, 0.18f, 0.92f, 0.0f, Brick, 0.44f, 0.35f, 0.23f };
	bare(b, front, 27.0f, 15.4f, 8.4f, 5.4f, brick, 2);
	bare(b, front, 5.4f, 6.0f, 6.4f, 5.4f, brick, 5);
	bare(b, back, 13.0f, 14.0f, 9.4f, 6.0f, brick, 7);
	bare(b, gable, 24.6f, 16.4f, 6.4f, 5.0f, brick, 9);
	bare(b, side, 9.4f, 13.6f, 7.0f, 5.0f, brick, 11);
	nailed(b, front, { { 18.0f, 5.6f }, { 15.5f, 35.6f } }, 5.4f, 6.0f);
	nailed(b, gable, { { 14.8f, 5.4f } }, 6.2f, 6.0f);
	clothesline(b, { -11.0f, 26.6f, wdeck }, { 11.0f, 26.6f, wdeck }, 8);
	carpet(b, { -8.0f, 21.0f, wdeck + 0.05f }, kFore, kLeft, 8.0f, 5.0f, { 0.35f, 0.11f, 0.08f, 0.95f }, { 0.13f, 0.12f, 0.17f, 0.95f });
	jar(b, 11.4f, 20.0f, wdeck, 1.3f, 3.6f);
	jar(b, -15.6f, -28.0f, pdeck, 1.4f, 3.8f);
	jar(b, -12.8f, -28.4f, pdeck, 1.1f, 3.0f, { 0.42f, 0.24f, 0.16f, 0.85f, 0.0f, Smooth });
	b.use(kRopeBed);
	b.plate(rect(6.0f, 13.0f, -28.0f, -24.4f), pdeck + 1.5f, pdeck + 2.1f, 0.1f);
	for (float x : { 6.4f, 12.6f })
		for (float y : { -27.6f, -24.8f })
			bar(b, { x, y, pdeck }, { x, y, pdeck + 2.6f }, 0.24f);

	teamBand(b, plan, 40.6f, 1.9f, 1.5f);
	teamBand(b, east, 27.4f, 1.8f, 1.2f);
	coils(b, { { wx - 0.8f, y1 + 1.0f, wing }, { wx - 0.8f, wy - 0.8f, wing }, { 0.8f - wx, wy - 0.8f, wing }, { 0.8f - wx, y1 + 1.0f, wing } }, 3.4f);
	coils(b, { { x1 - 0.8f, y0 - 1.0f, porch }, { x1 - 0.8f, py + 0.8f, porch }, { x0 + 0.8f, py + 0.8f, porch }, { x0 + 0.8f, y0 - 1.0f, porch } }, 3.4f);
	sandbags(b, { -9.0f, 28.8f, wdeck }, { 9.0f, 28.8f, wdeck });
	sandbags(b, { -14.0f, -29.0f, pdeck }, { 14.0f, -29.0f, pdeck });
	sandbags(b, { 22.4f, -12.0f, 0.0f }, { 22.4f, 0.0f, 0.0f });
	flagOfTheirs(b, { 0.3f, 0.7f, 52.2f });
}

// An old tomb of squared stone on a plinth: a tiled roof, a porch of white columns, two stairs that meet.
void crypt(Builder &b)
{
	begin(b);
	b.gives(16.0f, 14.0f, 16.0f);
	b.gives(-15.0f, -12.0f, 14.0f);
	b.gives(9.0f, -4.0f, 32.0f);
	const Tint stone = { 0.63f, 0.585f, 0.48f, 0.9f, 0.0f, Plaster }, white = { 0.75f, 0.73f, 0.67f, 0.85f, 0.0f, Plaster }, dark = { 0.245f, 0.205f, 0.175f, 0.95f, 0.0f, Stone }, stain = { 0.24f, 0.17f, 0.12f, 0.9f, 0.0f, Plaster }, tile = { 0.35f, 0.205f, 0.145f, 0.85f, 0.0f, Tiles };
	const float w = 15.4f, y0 = -20.8f, y1 = 25.0f, floor = 6.2f, front = 2.0f, rear = 24.0f, eave = 25.0f, ridge = 37.0f;
	const Line plinth = rect(-w, w, y0, y1);
	b.tint = dark;
	b.loft({ flat(grown(plinth, 0.4f), -0.2f), flat(plinth, 5.2f) }, false, false);
	b.tint = white;
	b.loft({ flat(plinth, 5.0f), flat(grown(plinth, 0.6f), 5.3f), flat(grown(plinth, 0.6f), 6.0f), flat(grown(plinth, 0.3f), floor) }, false, true);
	b.tint = { 0.60f, 0.59f, 0.54f, 0.85f, 0.0f, Ground };
	stripe(b, -14.6f, 14.6f, y0 + 0.4f, front, floor + 0.05f);
	const Line room = rect(-14.4f, 14.4f, front, rear);
	b.tint = stone;
	b.loft({ flat(grown(room, 0.35f), floor), flat(grown(room, 0.3f), floor + 1.4f), flat(room, floor + 1.7f), flat(room, eave) }, false, false);
	for (int i = 0; i < 4; ++i)
	{
		const WallSide s = sideOf(static_cast<Facing>(i), -14.4f, 14.4f, front, rear);
		blocks(b, s, 0.2f, s.width - 0.2f, floor + 1.9f, 24.0f, 5.0f, 2.2f, stone, i == 3 ? P2{ 20.0f, 15.0f } : P2{ 10.0f, 15.0f }, 0.72f, i + 1);
	}
	const Tint brick = { 0.42f, 0.27f, 0.20f, 0.92f, 0.0f, Brick, 0.45f, 0.40f, 0.33f };
	bare(b, sideOf(Left, -14.4f, 14.4f, front, rear), 8.0f, 18.4f, 7.0f, 6.0f, brick, 3);
	bare(b, sideOf(Front, -14.4f, 14.4f, front, rear), 16.6f, 10.6f, 8.4f, 4.4f, brick, 6);
	const V3 up = kUp * ridge;
	for (float side : { -1.0f, 1.0f }) // the ends under the roof, of blocks too
	{
		const float y = side > 0.0f ? rear : -21.4f;
		const V3 r = { -side, 0.0f, 0.0f };
		b.use(stone);
		++b.shape;
		b.face({ V3{ 0.0f, y, eave - 1.6f } - r * 14.4f, V3{ 0.0f, y, eave - 1.6f } + r * 14.4f, V3{ 0.0f, y, eave - 0.2f } + r * 14.4f, V3{ 0.0f, y, 0.0f } + up - kUp * 0.6f, V3{ 0.0f, y, eave - 0.2f } - r * 14.4f });
		const WallSide s = { V3{ 0.0f, y, 0.0f } - r * 14.4f, r, 28.8f };
		for (int j = 0; j < 4; ++j)
		{
			const float z = 25.0f + 2.4f * static_cast<float>(j), half = 12.0f - 2.9f * static_cast<float>(j);
			blocks(b, s, 14.4f - half, 14.4f + half, z, z + 2.3f, 4.6f, 2.3f, stone, { 14.4f, z + 1.0f }, 0.8f, j + 3);
		}
	}
	b.use(stone); // the beam over the columns
	b.loft({ rectAt(-14.4f, 14.4f, -21.4f, front, 22.4f), rectAt(-14.4f, 14.4f, -21.4f, front, eave) }, true, false);
	b.tint = white;
	b.loft({ rectAt(-14.7f, 14.7f, -21.7f, front, 22.3f), rectAt(-14.7f, 14.7f, -21.7f, front, 23.2f) }, true, true);
	b.stamps.clear();
	const P2 first = { 12.8f, -19.0f };
	for (P2 p : { first, P2{ 12.8f, -12.5f }, P2{ 12.8f, -6.0f }, P2{ 5.0f, -19.0f }, P2{ -5.0f, -19.0f }, P2{ -12.8f, -19.0f }, P2{ -12.8f, -12.5f }, P2{ -12.8f, -6.0f } })
		b.stamps.push_back({ b.part, { p.x - first.x, p.y - first.y, 0.0f } });
	const V3 c = { first.x, first.y, floor };
	b.tint = stain;
	b.loft({ rectAt(c.x - 1.25f, c.x + 1.25f, c.y - 1.25f, c.y + 1.25f, floor), rectAt(c.x - 1.2f, c.x + 1.2f, c.y - 1.2f, c.y + 1.2f, floor + 2.2f) }, false, true);
	b.tint = white;
	b.turned(c + kUp * 2.2f, { c.x, c.y, 22.4f }, { { 0.0f, 1.25f }, { 0.04f, 1.25f }, { 0.05f, 1.0f }, { 0.88f, 0.86f }, { 0.89f, 1.1f }, { 0.93f, 1.15f }, { 0.94f, 1.45f }, { 1.0f, 1.45f } }, 10, false);
	const WallSide face = sideOf(Right, -14.4f, 14.4f, front, rear); // the door, in a deep frame
	b.use(white);
	hoop(b, face.at(14.4f, floor), face.right, kUp, archOf(7.4f, 13.0f), wider(archOf(7.4f, 13.0f), 1.3f), 0.9f);
	leaves(b, face.at(14.4f, floor, 0.1f), face.right, 7.4f, 13.0f, archOf(7.4f, 13.0f), { 0.16f, 0.21f, 0.17f, 0.6f, 0.3f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f }, false);
	slits(b, face, { { 4.4f, 11.6f }, { 24.4f, 11.6f } }, 2.2f, 5.6f, white, 1u);
	slits(b, sideOf(Left, -14.4f, 14.4f, front, rear), { { 14.4f, 28.0f } }, 2.0f, 3.6f, white);
	nailed(b, face, { { 14.4f, 12.0f } }, 7.6f, 7.0f);

	const float m = (y1 - 28.2f) * 0.5f, l = 53.2f; // the roof
	for (float side : { -1.0f, 1.0f })
	{
		leanTo(b, { 16.4f * side, m, 24.0f }, { 0.35f * side, m, ridge }, kLeft, l, tile, 0.7f);
		b.tint = toned(tile, 0.5f);
		bar(b, { 16.7f * side, m - l * 0.5f, 24.0f }, { 16.7f * side, m + l * 0.5f, 24.0f }, 0.34f);
		b.tint = white; // a coping up the front, a spike where it starts
		const V3 lo = { 15.2f * side, -24.8f, 25.6f }, hi = { 0.8f * side, -24.8f, 37.4f }, way = unit(hi - lo), n = unit(cross(way, kLeft)) * (side > 0.0f ? -1.0f : 1.0f), t = { 0.0f, 0.75f, 0.0f };
		const V3 raised = n.z > 0.0f ? n * 1.5f : n * -1.5f;
		b.block({ { lo - t, lo + t, lo + t + raised, lo - t + raised }, { hi - t, hi + t, hi + t + raised, hi - t + raised } });
		b.loft({ rectAt(15.0f * side - 0.9f, 15.0f * side + 0.9f, -25.7f, -23.9f, 24.8f), rectAt(15.0f * side - 0.9f, 15.0f * side + 0.9f, -25.7f, -23.9f, 28.4f), rectAt(15.0f * side - 0.2f, 15.0f * side + 0.2f, -25.0f, -24.6f, 29.2f) }, false, true);
		b.tint = kOldIron;
		b.turned({ 15.0f * side, -24.8f, 29.0f }, { 15.0f * side, -24.8f, 33.0f }, { { 0.0f, 0.2f }, { 0.2f, 0.35f }, { 0.4f, 0.16f }, { 1.0f, 0.03f } }, 6);
	}
	b.use(toned(tile, 1.15f));
	bar(b, { 0.0f, m - l * 0.5f, ridge + 0.7f }, { 0.0f, m + l * 0.5f, ridge + 0.7f }, 0.62f);
	b.tint = white; // the little tower
	b.loft({ rectAt(-1.5f, 1.5f, -26.3f, -23.3f, 35.0f), rectAt(-1.5f, 1.5f, -26.3f, -23.3f, 39.0f), rectAt(-1.9f, 1.9f, -26.7f, -22.9f, 39.2f), rectAt(-1.9f, 1.9f, -26.7f, -22.9f, 39.6f) }, true, true);
	b.tint = tile;
	b.loft({ rectAt(-1.9f, 1.9f, -26.7f, -22.9f, 39.6f), rectAt(-0.15f, 0.15f, -24.95f, -24.65f, 42.0f) }, false, true);
	for (float side : { -1.0f, 1.0f }) // the stairs, down towards the middle
	{
		b.use(dark);
		b.loft({ rectAt(12.4f * side - 2.6f, 12.4f * side + 2.6f, -30.0f, -21.0f, -0.2f), rectAt(12.4f * side - 2.5f, 12.4f * side + 2.5f, -29.9f, -21.0f, 5.4f) }, false, false);
		b.tint = white;
		b.loft({ rectAt(12.4f * side - 2.8f, 12.4f * side + 2.8f, -30.2f, -21.0f, 5.3f), rectAt(12.4f * side - 2.8f, 12.4f * side + 2.8f, -30.2f, -21.0f, floor) }, true, true);
		for (int i = 0; i < 5; ++i)
		{
			const float a = 9.8f - 1.25f * static_cast<float>(i), z = 5.0f - 1.05f * static_cast<float>(i);
			b.tint = toned(white, 0.94f - 0.05f * static_cast<float>(i));
			b.loft({ rectAt(std::min(a * side, (a - 1.25f) * side), std::max(a * side, (a - 1.25f) * side), -29.8f, -21.2f, -0.2f), rectAt(std::min(a * side, (a - 1.25f) * side), std::max(a * side, (a - 1.25f) * side), -29.8f, -21.2f, z) }, false, true);
		}
	}
	jar(b, 9.4f, -3.0f, floor, 1.4f, 4.0f, { 0.44f, 0.40f, 0.33f, 0.85f, 0.0f, Smooth });

	teamBand(b, rect(-14.8f, 14.8f, -21.8f, 24.4f), 22.6f, 1.8f, 1.0f);
	sandbags(b, { -15.0f, -33.0f, 0.0f }, { 15.0f, -33.0f, 0.0f });
	sandbags(b, { 14.0f, 29.0f, 0.0f }, { -14.0f, 29.0f, 0.0f });
	coils(b, { { 16.0f, -36.6f, 0.2f }, { -16.0f, -36.6f, 0.2f } }, 3.8f);
	coils(b, { { 16.0f, 32.4f, 0.2f }, { -16.0f, 32.4f, 0.2f } }, 3.8f);
	flagOfTheirs(b, { 0.0f, 0.0f, 24.5f });
}

// ---- The ground they stand on ----

const Tint kSandEdge = { 0.62f, 0.49f, 0.29f, 0.95f, 0.0f, Plaster }, kSandPath = { 0.58f, 0.45f, 0.27f, 0.95f, 0.0f, Earth }, kDryGrass = { 0.29f, 0.29f, 0.14f, 0.95f, 0.0f, Earth };

// A slab with a kerb round it, filled up to just below that.
void ground(Builder &b, float x0, float x1, float y0, float y1, float top, float edge, Tint kerb, Tint fill)
{
	begin(b);
	b.tint = kerb;
	b.loft({ rectAt(x0, x1, y0, y1, -0.3f), rectAt(x0, x1, y0, y1, top - 0.2f), rectAt(x0 + 0.2f, x1 - 0.2f, y0 + 0.2f, y1 - 0.2f, top), rectAt(x0 + edge, x1 - edge, y0 + edge, y1 - edge, top), rectAt(x0 + edge, x1 - edge, y0 + edge, y1 - edge, top - 0.3f) }, false, false);
	b.tint = fill;
	stripe(b, x0 + edge, x1 - edge, y0 + edge, y1 - edge, top - 0.2f);
}
// A piece of paving or sand laid in it.
void laid(Builder &b, float x0, float x1, float y0, float y1, float z, Tint tint)
{
	b.use(tint);
	b.plate(rect(x0, x1, y0, y1), z - 0.4f, z, 0.1f);
}
// Grass scattered over it: flat clumps, a tuft standing up among every few of them.
void growth(Builder &b, float x0, float x1, float y0, float y1, float z, int n, Tint green, int seed)
{
	const V3 c = { (x0 + x1) * 0.5f, (y0 + y1) * 0.5f, z };
	const bool was = b.loose;
	b.loose = true;
	for (int kind = 0; kind < 3; ++kind)
	{
		b.stamps = { { b.part } };
		for (int i = kind; i < n; i += 3)
			b.stamps.push_back({ b.part, { (x1 - x0) * (chanceOf(i, seed) - 0.5f), (y1 - y0) * (chanceOf(seed + 3, i) - 0.5f), 0.0f } });
		b.tint = toned(green, kind == 0 ? 1.2f : kind == 1 ? 0.92f : 1.5f);
		if (kind < 2)
		{
			Line leaf;
			for (int i = 0; i < 9; ++i)
			{
				const float a = 6.2831853f * static_cast<float>(i) / 9.0f, r = (i % 2 ? 0.45f : 1.0f) * (0.7f + 0.5f * chanceOf(i, kind + 2));
				leaf.push_back({ r * std::cos(a), r * std::sin(a) });
			}
			flatShape(b, c + kUp * 0.06f, kFore, kLeft, leaf);
			continue;
		}
		++b.shape;
		for (float a : { 0.3f, 2.4f, 4.5f })
		{
			const V3 r = V3{ std::cos(a), std::sin(a), 0.0f } * 0.34f, tip = c + V3{ -std::sin(a), std::cos(a), 0.0f } * 0.8f + kUp * 0.9f;
			b.face({ c - r, c + r, tip });
			b.face({ c + r, c - r, tip });
		}
	}
	b.loose = was;
	b.use(green);
}
void lawnSlab(Builder &b)
{
	const Tint kerb = { 0.58f, 0.57f, 0.545f, 0.9f, 0.0f, Concrete }, grass = { 0.185f, 0.26f, 0.085f, 0.95f, 0.0f, Earth };
	ground(b, -39.8f, 39.8f, -41.7f, 41.7f, 1.8f, 1.7f, kerb, grass);
	for (float x : { -29.6f, 30.0f })
		for (float y : { 25.0f, -23.8f })
		{
			laid(b, x - 9.0f, x + 9.0f, y - 3.1f, y + 3.1f, 1.95f, toned(kerb, 1.05f));
			b.tint = toned(kerb, 0.62f);
			for (float k : { -4.5f, 0.0f, 4.5f })
				stripe(b, x + k - 0.12f, x + k + 0.12f, y - 3.0f, y + 3.0f, 2.0f);
		}
	growth(b, -37.0f, 37.0f, -39.0f, 39.0f, 1.6f, 150, { 0.23f, 0.36f, 0.10f, 0.9f }, 3);
	growth(b, -37.0f, 37.0f, -39.0f, 39.0f, 1.6f, 90, { 0.33f, 0.37f, 0.13f, 0.9f }, 8);
	b.use(kIron); // drains
	for (float y : { 34.0f, -34.0f })
	{
		b.plate(rect(-1.6f, 1.6f, y - 1.6f, y + 1.6f), 1.4f, 1.9f, 0.1f);
		b.tint = kBore;
		for (float x : { -0.9f, 0.0f, 0.9f })
			stripe(b, x - 0.25f, x + 0.25f, y - 1.2f, y + 1.2f, 1.93f);
		b.tint = kIron;
	}
}
void merchantSlab(Builder &b)
{
	const Tint cream = { 0.60f, 0.53f, 0.38f, 0.9f, 0.0f, Plaster }, blue = { 0.36f, 0.42f, 0.48f, 0.7f, 0.0f, Plaster }, ink = { 0.12f, 0.17f, 0.29f, 0.6f, 0.0f, Plaster }, heart = { 0.62f, 0.60f, 0.52f, 0.6f, 0.0f, Plaster };
	ground(b, -20.4f, 20.4f, -42.9f, 40.1f, 2.2f, 1.2f, kSandEdge, cream);
	tiles(b, { -19.0f, -41.4f, 2.05f }, kFore, kLeft, 38.0f, 80.0f, 5.0f, blue, ink, heart);
	laid(b, -2.8f, 2.0f, 18.7f, 39.0f, 2.3f, kSandPath);
	growth(b, -19.4f, 19.4f, 38.4f, 39.0f, 2.0f, 14, { 0.30f, 0.33f, 0.13f, 0.9f }, 5);
	growth(b, 18.6f, 19.3f, -41.0f, 39.0f, 2.0f, 18, { 0.30f, 0.33f, 0.13f, 0.9f }, 7);
	growth(b, -19.3f, -18.6f, -41.0f, 39.0f, 2.0f, 18, { 0.30f, 0.33f, 0.13f, 0.9f }, 9);
}
void hallSlab(Builder &b)
{
	const Tint blue = { 0.33f, 0.41f, 0.44f, 0.7f, 0.0f, Plaster }, ink = { 0.11f, 0.17f, 0.27f, 0.6f, 0.0f, Plaster }, heart = { 0.60f, 0.58f, 0.50f, 0.6f, 0.0f, Plaster }, bed = { 0.55f, 0.49f, 0.35f, 0.9f, 0.0f, Plaster };
	ground(b, -61.9f, 60.9f, -47.1f, 54.5f, 2.2f, 1.3f, kSandEdge, kDryGrass);
	struct Piece { float x0, x1, y0, y1; };
	for (Piece p : { Piece{ 22.9f, 52.0f, 35.4f, 47.4f }, Piece{ -52.1f, -22.9f, 35.4f, 47.4f }, Piece{ 20.9f, 33.8f, -28.1f, 0.0f }, Piece{ -35.8f, -22.9f, -28.1f, 0.0f } })
	{
		laid(b, p.x0, p.x1, p.y0, p.y1, 2.15f, bed);
		tiles(b, { p.x0 + 0.4f, p.y0 + 0.4f, 2.15f }, kFore, kLeft, p.x1 - p.x0 - 0.8f, p.y1 - p.y0 - 0.8f, 4.0f, blue, ink, heart);
	}
	for (Piece p : { Piece{ 40.1f, 45.6f, -45.6f, 6.0f }, Piece{ -47.0f, -41.5f, -45.6f, 6.0f }, Piece{ 5.9f, 14.0f, 35.4f, 53.0f }, Piece{ -15.0f, -6.8f, 35.4f, 53.0f } })
	{
		laid(b, p.x0, p.x1, p.y0, p.y1, 2.25f, kSandPath);
		b.use(toned(kSandEdge, 0.9f)); // stones along both its sides
		const int n = static_cast<int>((p.y1 - p.y0) / 3.4f);
		for (float x : { p.x0, p.x1 })
		{
			b.stamps.clear();
			for (int i = 0; i < n; ++i)
				b.stamps.push_back({ b.part, { 0.0f, 3.4f * static_cast<float>(i), 0.0f } });
			b.plate(rect(x - 0.45f, x + 0.45f, p.y0 + 0.4f, p.y0 + 3.3f), 1.8f, 2.6f, 0.15f);
		}
	}
	growth(b, -60.0f, 59.0f, 47.8f, 53.0f, 2.0f, 60, { 0.33f, 0.34f, 0.14f, 0.9f }, 2);
	growth(b, 34.6f, 59.0f, -45.4f, -1.0f, 2.0f, 80, { 0.33f, 0.34f, 0.14f, 0.9f }, 4);
	growth(b, -60.0f, -36.6f, -45.4f, -1.0f, 2.0f, 80, { 0.33f, 0.34f, 0.14f, 0.9f }, 6);
	growth(b, -60.0f, 59.0f, -45.4f, 53.0f, 2.0f, 110, { 0.42f, 0.38f, 0.19f, 0.9f }, 11);
}
void portalSlab(Builder &b)
{
	const Tint terracotta = { 0.40f, 0.25f, 0.17f, 0.8f, 0.0f, Plaster }, ink = { 0.60f, 0.52f, 0.39f, 0.7f, 0.0f, Plaster }, heart = { 0.17f, 0.10f, 0.08f, 0.7f, 0.0f, Plaster }, pale = { 0.66f, 0.62f, 0.54f, 0.9f, 0.0f, Plaster }, stone = { 0.52f, 0.43f, 0.27f, 0.9f, 0.0f, Stone };
	ground(b, -48.5f, 43.7f, -32.4f, 32.4f, 2.2f, 1.2f, kSandEdge, kDryGrass);
	struct Piece { float x0, x1, y0, y1; };
	for (Piece p : { Piece{ -8.0f, 38.0f, -24.2f, 24.2f }, Piece{ -41.0f, -19.2f, 4.6f, 24.2f }, Piece{ -41.0f, -19.2f, -24.2f, -4.6f } })
	{
		laid(b, p.x0, p.x1, p.y0, p.y1, 2.15f, pale);
		tiles(b, { p.x0 + 0.3f, p.y0 + 0.3f, 2.15f }, kFore, kLeft, p.x1 - p.x0 - 0.6f, p.y1 - p.y0 - 0.6f, 4.85f, terracotta, ink, heart);
	}
	laid(b, -19.0f, -8.3f, -31.0f, 31.0f, 2.25f, stone);
	laid(b, -47.2f, -19.0f, -4.4f, 4.4f, 2.2f, stone);
	for (float y : { 28.0f, -28.0f })
	{
		growth(b, -6.0f, 42.0f, y - 3.0f, y + 3.0f, 2.0f, 34, { 0.33f, 0.34f, 0.14f, 0.9f }, y > 0.0f ? 2 : 4);
		growth(b, -47.0f, -20.0f, y - 3.0f, y + 3.0f, 2.0f, 26, { 0.33f, 0.34f, 0.14f, 0.9f }, y > 0.0f ? 6 : 8);
	}
	growth(b, 39.0f, 42.2f, -30.0f, 30.0f, 2.0f, 28, { 0.42f, 0.38f, 0.19f, 0.9f }, 9);
	growth(b, -46.8f, -42.0f, 6.0f, 30.0f, 2.0f, 16, { 0.42f, 0.38f, 0.19f, 0.9f }, 12);
}
void towerSlab(Builder &b)
{
	const Tint teal = { 0.24f, 0.42f, 0.39f, 0.7f, 0.0f, Plaster }, ink = { 0.09f, 0.22f, 0.25f, 0.6f, 0.0f, Plaster }, heart = { 0.60f, 0.59f, 0.47f, 0.6f, 0.0f, Plaster };
	ground(b, -13.2f, 13.2f, -20.6f, 22.2f, 2.2f, 0.9f, kSandEdge, kSandPath);
	for (float x : { 3.1f, -11.9f })
	{
		laid(b, x, x + 8.8f, -19.2f, 20.8f, 2.12f, { 0.58f, 0.50f, 0.33f, 0.9f, 0.0f, Plaster });
		tiles(b, { x + 0.2f, -19.0f, 2.12f }, kFore, kLeft, 8.4f, 39.6f, 2.9f, teal, ink, heart);
	}
	growth(b, -2.6f, 2.6f, 17.0f, 20.6f, 2.0f, 5, { 0.33f, 0.34f, 0.14f, 0.9f }, 3);
	growth(b, 11.9f, 12.2f, -19.0f, 20.0f, 2.0f, 9, { 0.33f, 0.34f, 0.14f, 0.9f }, 6);
}
}

const std::vector<Design> &designsTownsDesert()
{
	static const Tint sandBrick = { 0.53f, 0.45f, 0.32f, 0.92f, 0.0f, Brick, 0.40f, 0.34f, 0.25f }, mossBrick = { 0.44f, 0.44f, 0.29f, 0.92f, 0.0f, Brick, 0.33f, 0.32f, 0.22f };
	static const std::vector<Design> s_designs = {
		bright(1.23f, { "cbmogdis02", {}, {}, {}, [](Builder &b) { garage(b, sandBrick, { 0.72f, 0.63f, 0.44f, 0.9f, 0.0f, Plaster }, { 0.58f, 0.57f, 0.52f, 0.6f, 0.2f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.35f }); }, false, true }),
		bright(1.23f, { "cbmogdis05", {}, {}, {}, [](Builder &b) { garage(b, mossBrick, { 0.66f, 0.63f, 0.42f, 0.9f, 0.0f, Plaster }, { 0.50f, 0.52f, 0.42f, 0.6f, 0.2f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f }); }, false, true }),
		bright(1.28f, { "cbmogdis03", {}, {}, {}, [](Builder &b) { smallShop(b, { 0.60f, 0.585f, 0.54f, 0.9f, 0.0f, Plaster }, { 0.66f, 0.63f, 0.54f, 0.9f, 0.0f, Plaster }, { 0.38f, 0.50f, 0.57f, 0.6f, 0.0f, Plaster }, false, 3); }, false, true }),
		bright(1.36f, { "cbmogdis04", {}, {}, {}, [](Builder &b) { smallShop(b, { 0.43f, 0.56f, 0.47f, 0.9f, 0.0f, Plaster }, { 0.55f, 0.67f, 0.53f, 0.9f, 0.0f, Plaster }, { 0.36f, 0.52f, 0.53f, 0.6f, 0.0f, Plaster }, true, 8); }, false, true }),
		bright(1.27f, { "cbmogdis06", {}, {}, {}, [](Builder &b) { flats(b, { 0.54f, 0.55f, 0.56f, 0.9f, 0.0f, Plaster }, { 0.68f, 0.70f, 0.69f, 0.85f, 0.0f, Plaster }, { 0.37f, 0.255f, 0.165f, 0.85f, 0.0f, Plaster }, { 0.10f, 0.13f, 0.145f, 0.6f, 0.0f, Plaster }, false); }, false, true }),
		bright(1.35f, { "cbmogdis07", {}, {}, {}, [](Builder &b) { flats(b, { 0.62f, 0.54f, 0.39f, 0.9f, 0.0f, Plaster }, { 0.76f, 0.70f, 0.55f, 0.85f, 0.0f, Plaster }, { 0.27f, 0.175f, 0.115f, 0.85f, 0.0f, Plaster }, { 0.115f, 0.105f, 0.075f, 0.6f, 0.0f, Plaster }, true); }, false, true }),
		bright(1.14f, { "cbmogdis08", {}, {}, {}, oldHouse, false, true }),
		bright(1.34f, { "cbmogwell", {}, {}, {}, well, false, true, 1024u }),
		bright(1.21f, { "cbthouse05", {}, {}, {}, [](Builder &b) { houseWithGates(b, kSandyHouse, false); }, false, true }),
		bright(1.43f, { "cbthouse10", {}, {}, {}, [](Builder &b) { houseWithGates(b, kGreenish, true); }, false, true }),
		bright(1.14f, { "cbthouse06", {}, {}, {}, [](Builder &b) { houseWithPorch(b, kSandyHouse, 19.4f); }, false, true }),
		bright(1.3f, { "cbthouse11", {}, {}, {}, [](Builder &b) { houseWithPorch(b, kGreenish, 18.6f); }, false, true }),
		bright(1.21f, { "cbthouse07", {}, {}, {}, [](Builder &b) { doubleHouse(b, kSandyHouse, { 30.1f, -6.8f, 33.2f }); }, false, true }),
		bright(1.35f, { "cbthouse12", {}, {}, {}, [](Builder &b) { doubleHouse(b, kGreenish, { 31.1f, -5.9f, 31.0f }); }, false, true }),
		bright(1.27f, { "cbthouse04", {}, {}, {}, [](Builder &b) { portalHouse(b, kSandyHouse, { 0.0f, 0.0f, 23.5f }, false); }, false, true }),
		bright(1.37f, { "cbthouse09", {}, {}, {}, [](Builder &b) { portalHouse(b, kGreenish, { -7.9f, 0.7f, 23.8f }, true); }, false, true }),
		bright(1.10f, { "cbthouse03", {}, {}, {}, [](Builder &b) { pillaredHall(b, { 0.64f, 0.54f, 0.34f, 0.9f, 0.0f, Plaster }, { 0.74f, 0.64f, 0.42f, 0.9f, 0.0f, Plaster }, { 0.55f, 0.45f, 0.28f, 0.95f, 0.0f, Plaster }, { 0.24f, 0.155f, 0.10f, 0.85f, 0.0f, Wood }, false, { 27.1f, 20.6f, 37.3f }); }, false, true }),
		bright(1.27f, { "cbthouse08", {}, {}, {}, [](Builder &b) { pillaredHall(b, { 0.61f, 0.59f, 0.42f, 0.9f, 0.0f, Plaster }, { 0.72f, 0.70f, 0.52f, 0.9f, 0.0f, Plaster }, { 0.44f, 0.42f, 0.30f, 0.95f, 0.0f, Plaster }, { 0.25f, 0.215f, 0.115f, 0.85f, 0.0f, Wood }, true, { -0.7f, -16.8f, 27.3f }); }, false, true }),
		bright(1.04f, { "cbthouse13", {}, {}, {}, stoneHouse, false, true }),
		bright(1.3f, { "cbthouse15", {}, {}, {}, [](Builder &b) { roofRoomHouse(b, { 0.70f, 0.68f, 0.62f, 0.9f, 0.0f, Plaster, 0.42f, 0.36f, 0.28f, 0.0f }, { 0.78f, 0.755f, 0.68f, 0.9f, 0.0f, Plaster }, false, { -10.5f, 0.0f, 29.4f }); }, false, true }),
		bright(1.25f, { "cbthouse16", {}, {}, {}, [](Builder &b) { roofRoomHouse(b, { 0.58f, 0.48f, 0.31f, 0.9f, 0.0f, Plaster, 0.44f, 0.33f, 0.21f, 1.6f }, { 0.68f, 0.56f, 0.37f, 0.9f, 0.0f, Plaster }, true, { -8.0f, -6.3f, 37.7f }); }, false, true }),
		bright(1.19f, { "cbthouse17", {}, {}, {}, domedHall, false, true }),
		bright(1.44f, { "cbtsmlapt", {}, {}, {}, towerFlat, false, true }),
		bright(1.51f, { "cbtarchse", {}, {}, {}, archedHouse, false, true }),
		bright(1.50f, { "cbtdome", {}, {}, {}, domeHut, false, true }),
		bright(1.43f, { "cbthouse01", {}, {}, {}, merchantHouse, false, true }),
		bright(1.85f, { "cboldmslm", {}, {}, {}, crypt, false, true }),
		bright(1.37f, { "cbmogdis01_tr", {}, {}, {}, lawnSlab, false, true }),
		bright(1.18f, { "cbthouse01_tr", {}, {}, {}, merchantSlab, false, true }),
		bright(1.44f, { "cbthouse03_tr", {}, {}, {}, hallSlab, false, true }),
		bright(1.35f, { "cbthouse04_tr", {}, {}, {}, portalSlab, false, true }),
		bright(1.34f, { "cbtsmlapt_tr", {}, {}, {}, towerSlab, false, true, 1024u }),
	};
	return s_designs;
}

}
}
}
