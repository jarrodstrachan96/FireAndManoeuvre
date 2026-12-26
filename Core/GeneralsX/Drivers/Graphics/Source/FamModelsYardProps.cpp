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

// FILE: FamModelsYardProps.cpp /////////////////////////////////////////////////////
// Fire & Manoeuvre: what stands in yards, on farms and building sites; see FamModel.h.
/////////////////////////////////////////////////////////////////////////////////

// GeneralsX @feature Jarrod Strachan 24/12/2026 New models: what stands in yards, on farms and building sites.
#include "FamModelKitTowns.h"

namespace GeneralsX
{
namespace Graphics
{
namespace FamModel
{
namespace
{
// ---- What several of them are put together from ----

const Tint kGreyLog = { 0.44f, 0.41f, 0.37f, 0.9f, 0.0f, Wood }, kLogEnd = { 0.60f, 0.52f, 0.42f, 0.9f }, kAgedOak = { 0.36f, 0.25f, 0.15f, 0.88f, 0.0f, Wood },
	kStraw = { 0.80f, 0.63f, 0.19f, 0.95f, 0.0f, Cloth, 0.52f, 0.37f, 0.07f, 0.013f }, kStrawLight = { 0.93f, 0.79f, 0.32f, 0.95f }, kStrawDark = { 0.45f, 0.31f, 0.07f, 0.95f },
	kHoop = { 0.13f, 0.13f, 0.135f, 0.55f, 0.4f }, kRustIron = { 0.31f, 0.225f, 0.185f, 0.75f, 0.2f, Plaster, 0.21f, 0.145f, 0.125f }, kRope = { 0.62f, 0.50f, 0.24f, 0.95f }, kPuddle = { 0.44f, 0.32f, 0.07f, 0.35f, 0.0f, Marking, 0.26f, 0.19f, 0.05f },
	kBamboo = { 0.76f, 0.66f, 0.36f, 0.6f }, kBambooRing = { 0.38f, 0.29f, 0.11f, 0.8f }, kLeafDark = { 0.17f, 0.25f, 0.13f, 0.95f, 0.0f, Cloth, 0.045f, 0.085f, 0.04f, 0.018f }, kLeafLight = { 0.30f, 0.37f, 0.17f, 0.95f, 0.0f, Cloth, 0.13f, 0.19f, 0.07f, 0.018f };

void prop(Builder &b, float metre)
{
	b.metre = metre;
	b.on("BODY");
}
bool isHit(const Builder &b) { return b.wear == Damaged || b.wear == Ruined; }
Tint toned(Tint t, float k)
{
	t.r *= k; t.g *= k; t.b *= k;
	return t;
}
// Even numbers between 0 and 1: the same every time.
float chance(int seed, int nth)
{
	uint32_t h = static_cast<uint32_t>(seed) * 73856093u ^ static_cast<uint32_t>(nth) * 19349663u;
	h = (h ^ (h >> 13)) * 1274126177u;
	return static_cast<float>((h ^ (h >> 16)) & 0xFFFFu) / 65535.0f;
}
// What burnt is darker all over: said last.
void charred(Builder &b, float k)
{
	if (isHit(b))
		for (Part &p : b.parts)
			for (Vertex &v : p.vertices)
				for (uint8_t &c : v.color)
					c = static_cast<uint8_t>(static_cast<float>(c) * k);
}
// While it lives, what is drawn is only there if that is so; fallen: it lies about, neither shading the rest nor sagging with it.
struct When
{
	Builder &b;
	bool was, loose;
	float ruin;
	When(Builder &of, bool there, bool fallen = false) : b(of), was(of.hidden), loose(of.loose), ruin(of.ruin)
	{
		b.hidden = was || !there;
		if (fallen)
		{
			b.loose = true;
			b.ruin = 0.0f;
		}
	}
	~When() { b.hidden = was; b.loose = loose; b.ruin = ruin; }
	When(const When &) = delete;
	When &operator=(const When &) = delete;
};
// A squared beam between two points: w across, d the other way.
void spar(Builder &b, V3 from, V3 to, float w, float d)
{
	const V3 a = unit(to - from), side = std::fabs(a.z) > 0.95f ? kLeft : unit(cross(kUp, a)), over = cross(a, side);
	auto ring = [&](V3 p) { return Ring{ p - side * (w * 0.5f) - over * (d * 0.5f), p + side * (w * 0.5f) - over * (d * 0.5f), p + side * (w * 0.5f) + over * (d * 0.5f), p - side * (w * 0.5f) + over * (d * 0.5f) }; };
	b.block({ ring(from), ring(to) });
}
// A trunk with the bark off, thinner at one end.
void trunk(Builder &b, V3 from, V3 to, float r0, float r1, Tint wood = kGreyLog, int sides = 7)
{
	b.tint = wood;
	b.turned(from, to, { { 0.0f, r0 }, { 1.0f, r1 } }, sides, false);
	b.tint = kLogEnd;
	b.turned(from, to, { { 0.0f, 0.0f }, { 0.0f, r0 } }, sides, false);
	b.turned(from, to, { { 1.0f, r1 }, { 1.0f, 0.0f } }, sides, false);
}
// The same shape again at each of these places, turned as it is drawn at the first.
void at(Builder &b, const std::vector<V3> &places)
{
	b.stamps.clear();
	for (V3 p : places)
		b.stamps.push_back({ b.part, p - places[0] });
}
// A box about a middle, turned about, as long as l along its own x.
void lying(Builder &b, V3 middle, float up, float left, float roll, float l, float w, float h, float bevel = 0.0f)
{
	b.aim(middle, up, left, roll);
	b.box(-l * 0.5f, l * 0.5f, -w * 0.5f, w * 0.5f, -h * 0.5f, h * 0.5f, bevel);
	b.level();
}
// An uneven blot on the ground.
Line blot(float w, float d, int n, int seed, float ragged = 0.35f)
{
	Line l;
	for (int i = 0; i < n; ++i)
	{
		const float a = 6.2831853f * static_cast<float>(i) / static_cast<float>(n), r = 1.0f - ragged * chance(seed, i);
		l.push_back({ w * r * std::cos(a), d * r * std::sin(a) });
	}
	return l;
}
void spill(Builder &b, V3 middle, const Line &shape, Tint wet)
{
	b.tint = wet;
	Ring r;
	for (P2 p : shape)
		r.push_back(middle + V3{ p.x, p.y, 0.0f });
	++b.shape;
	b.face(r);
}
// Staves that bulge between two ends; hoops: where along it (0..1), each as wide as wide.
void cask(Builder &b, V3 from, V3 to, float end, float belly, Tint staves, Tint hoop, const std::vector<float> &hoops, float wide, int sides = 12)
{
	const V3 way = to - from;
	const float length = std::sqrt(dot(way, way));
	auto swell = [&](float t) { return end + (belly - end) * (1.0f - (2.0f * t - 1.0f) * (2.0f * t - 1.0f)); };
	const V3 axis = unit(way), s = unit(cross(std::fabs(axis.z) > 0.9f ? kFore : kUp, axis)), o = cross(axis, s);
	std::vector<Ring> rings; // face by face, so that the grain runs along the staves
	for (int i = 0; i <= 3; ++i)
	{
		Ring q;
		for (int k = 0; k < sides; ++k)
		{
			const float a = 6.2831853f * static_cast<float>(k) / static_cast<float>(sides), t = static_cast<float>(i) / 3.0f;
			q.push_back(from + way * t + s * (swell(t) * std::cos(a)) + o * (swell(t) * std::sin(a)));
		}
		rings.push_back(q);
	}
	b.tint = staves;
	b.block(rings, false, false);
	for (float e : { 0.0f, 1.0f }) // the heads, sunk between the staves
	{
		const float in = e > 0.0f ? 0.96f : 0.04f;
		b.tint = staves;
		if (e > 0.0f)
			b.turned(from, to, { { 1.0f, end }, { 1.0f, end * 0.9f }, { in, end * 0.89f }, { in, 0.0f } }, sides, false);
		else
			b.turned(from, to, { { in, 0.0f }, { in, end * 0.89f }, { 0.0f, end * 0.9f }, { 0.0f, end } }, sides, false);
	}
	b.tint = hoop;
	for (float t : hoops)
	{
		const float h = wide * 0.5f / length, a = std::max(t - h, 0.0f), c = std::min(t + h, 1.0f), out = belly * 0.035f + 0.05f;
		b.turned(from, to, { { a, swell(a) }, { a, swell(a) + out }, { c, swell(c) + out }, { c, swell(c) } }, sides, false);
	}
}
// A tube that bends, its ends open.
void hose(Builder &b, const Ring &way, float r, int sides = 6)
{
	std::vector<Ring> rings;
	V3 side = kFore;
	for (size_t i = 0; i < way.size(); ++i)
	{
		const V3 d = unit(way[std::min(i + 1u, way.size() - 1u)] - way[i > 0u ? i - 1u : 0u]), s = i == 0u ? unit(cross(std::fabs(d.z) > 0.9f ? kFore : kUp, d)) : unit(side - d * dot(side, d)), t = cross(d, s);
		side = s; // carried along: chosen anew at every bend, it could turn round between two
		Ring o;
		for (int k = 0; k < sides; ++k)
		{
			const float a = 6.2831853f * static_cast<float>(k) / static_cast<float>(sides);
			o.push_back(way[i] + s * (r * std::cos(a)) + t * (r * std::sin(a)));
		}
		rings.push_back(o);
	}
	b.skin(rings, true, true, 1.2f);
}
// Everything netted since then in this colour (it darkens the wire's own grey).
struct Dyed
{
	Builder &b;
	V3 color;
	size_t before;
	static size_t wires(const Builder &b)
	{
		for (const Part &p : b.parts)
			if (p.surface == Lattice)
				return p.vertices.size();
		return 0u;
	}
	Dyed(Builder &of, V3 c) : b(of), color(c), before(wires(of)) {}
	~Dyed()
	{
		for (Part &p : b.parts)
			for (size_t i = before; p.surface == Lattice && i < p.vertices.size(); ++i)
			{
				p.vertices[i].color[0] = static_cast<uint8_t>(color.x * 255.0f);
				p.vertices[i].color[1] = static_cast<uint8_t>(color.y * 255.0f);
				p.vertices[i].color[2] = static_cast<uint8_t>(color.z * 255.0f);
			}
	}
	Dyed(const Dyed &) = delete;
	Dyed &operator=(const Dyed &) = delete;
};
// Steel stairs and landings round something tall: from point to point, level where a leg does not climb; rails on the outer side, or both.
void climb(Builder &b, const Ring &way, float wide, Tint iron, float rise = 1.7f)
{
	const float h = 3.6f;
	for (size_t i = 0; i + 1u < way.size(); ++i)
	{
		const V3 d = way[i + 1u] - way[i], along = unit(V3{ d.x, d.y, 0.0f }), over = cross(kUp, along) * (wide * 0.5f);
		b.tint = iron;
		b.use(iron);
		for (float side : { -1.0f, 1.0f })
		{
			spar(b, way[i] + over * side, way[i + 1u] + over * side, 0.35f, 0.9f);
			bar(b, way[i] + over * side + kUp * h, way[i + 1u] + over * side + kUp * h, 0.17f);
			bar(b, way[i] + over * side + kUp * (h * 0.5f), way[i + 1u] + over * side + kUp * (h * 0.5f), 0.12f);
		}
		const int posts = std::max(static_cast<int>(std::sqrt(dot(d, d)) / 5.0f), 1);
		for (float side : { -1.0f, 1.0f })
		{
			repeat(b, d * (1.0f / static_cast<float>(posts)), posts + 1);
			bar(b, way[i] + over * side, way[i] + over * side + kUp * h, 0.16f);
			b.use(iron);
		}
		if (std::fabs(d.z) < 0.5f)
		{
			b.grating(way[i] - over, way[i + 1u] - over, way[i + 1u] + over, way[i] + over);
			continue;
		}
		const int n = std::max(static_cast<int>(std::fabs(d.z) / rise), 2);
		repeat(b, d * (1.0f / static_cast<float>(n)), n);
		b.plaque(way[i] + d * (0.5f / static_cast<float>(n)), along, cross(kUp, along), 1.5f, wide, 0.2f);
		b.use(iron);
	}
}

// ---- Walls ----

// Every piece ends square where the game's does, so that rows of them join. What is bitten out of the top when it was hit
// stays clear of both ends.
struct Bite { float middle, half, deep; };
float bitten(const Bite &e, float x)
{
	const float t = std::fabs(x - e.middle) / e.half;
	return t >= 1.0f ? 0.0f : e.deep * std::min(1.0f, 1.6f * (1.0f - t)) * (0.78f + 0.22f * std::sin(x * 2.9f));
}
// A wall drawn as seen from the right (counter-clockwise), alike on both sides, its thickness from y0 to y1.
void panel(Builder &b, const Line &side, float y0, float y1)
{
	const Tint skin = b.tint;
	const float m = (y0 + y1) * 0.5f;
	b.middle = { 0.0f, m, 0.0f };
	b.use(skin, true);
	auto ring = [&](float y) { Ring r; for (auto it = side.rbegin(); it != side.rend(); ++it) r.push_back({ it->x, y, it->y }); return r; };
	b.loft({ ring(m), ring(y1) }, false, true);
	b.middle = { 0.0f, 0.0f, 0.0f };
	b.use(skin);
}
Line crown(const Builder &b, float x0, float x1, float z0, float top, const Bite &e, int steps = 7)
{
	Line l = { { x0, z0 }, { x1, z0 }, { x1, top } };
	for (int i = 0; i <= steps; ++i)
	{
		const float x = e.middle + e.half * (1.0f - 2.0f * static_cast<float>(i) / static_cast<float>(steps));
		l.push_back({ x, top - 0.03f - (isHit(b) ? bitten(e, x) : 0.0f) });
	}
	l.push_back({ x0, top });
	return l;
}
// n stones along the top; those over the bite are gone.
void coping(Builder &b, float x0, float x1, float y0, float y1, float z0, float z1, int n, const Bite &e, float bevel = 0.0f, float gap = 0.12f)
{
	const float step = (x1 - x0) / static_cast<float>(n);
	b.stamps.clear();
	for (int i = 0; i < n; ++i)
	{
		const float x = x0 + step * (static_cast<float>(i) + 0.5f);
		if (!isHit(b) || std::fabs(x - e.middle) > e.half * 0.92f)
			b.stamps.push_back({ b.part, { step * static_cast<float>(i), 0.0f, 0.0f } });
	}
	b.box(x0, x0 + step - gap, y0, y1, z0, z1, bevel);
	b.use(b.tint);
	b.face({ { x1 + 0.01f, y0, z0 }, { x1 + 0.01f, y1, z0 }, { x1 + 0.01f, y1, z1 - bevel }, { x1 + 0.01f, y0, z1 - bevel } }); // the two ends: no stone darkens those
	b.face({ { x0 - 0.01f, y1, z0 }, { x0 - 0.01f, y0, z0 }, { x0 - 0.01f, y0, z1 - bevel }, { x0 - 0.01f, y1, z1 - bevel } });
}
// Moss or grass that grows up a wall's foot, ragged, on both sides.
void growth(Builder &b, float x0, float x1, float half, float z0, float low, float high, Tint green, int seed, int n = 26)
{
	b.use(green, true);
	Ring r = { { x1, half, z0 }, { x0, half, z0 } };
	for (int i = 0; i <= n; ++i)
		r.push_back({ x0 + (x1 - x0) * static_cast<float>(i) / static_cast<float>(n), half, z0 + low + (high - low) * chance(seed, i) * ((i & 1) ? 1.0f : 0.2f) });
	++b.shape;
	b.face(r);
	b.use(green);
}
// What is left when the wall is down: a low bank of dust, and its stones all over it.
void heap(Builder &b, float x0, float x1, float deep, float high, Tint stone, V3 size, Tint dust, int seed, Tint other = {})
{
	const When down(b, b.wear == Razed, true);
	const float m = (x0 + x1) * 0.5f, half = (x1 - x0) * 0.5f;
	b.use(dust);
	const Line foot = blot(half + 0.3f, deep * 0.84f, 16, seed), top = blot(half * 0.86f, deep * 0.3f, 16, seed);
	Ring low, up;
	for (size_t i = 0; i < foot.size(); ++i)
	{
		low.push_back({ m + foot[i].x, foot[i].y, 0.05f });
		up.push_back({ m + top[i].x, top[i].y, high * (0.32f + 0.3f * chance(seed + 1, static_cast<int>(i))) });
	}
	b.block({ low, up }, false);
	const int kinds = 7, each = 8;
	for (int k = 0; k < kinds; ++k)
	{
		std::vector<V3> places;
		for (int i = 0; i < each; ++i)
		{
			const int nth = i * kinds + k;
			const float x = m + (half + 1.0f) * (2.0f * (static_cast<float>(nth) + 0.5f + 0.8f * (chance(seed, nth) - 0.5f)) / static_cast<float>(kinds * each) - 1.0f), q = 2.0f * chance(seed + 3, nth) - 1.0f, y = deep * 0.95f * q * std::fabs(q);
			places.push_back({ x, y, 0.3f + high * 0.75f * (1.0f - std::fabs(y) / deep) });
		}
		at(b, places);
		const float s = 0.75f + 0.5f * chance(seed + 5, k), tone = 0.8f + 0.4f * chance(seed + 7, k);
		b.tint = toned(other.r > 0.0f && k % 3 == 2 ? other : stone, tone);
		lying(b, places[0], 40.0f * (chance(seed + 9, k) - 0.5f), 180.0f * chance(seed + 11, k), 60.0f * (chance(seed + 13, k) - 0.5f), size.x * s, size.y * s, size.z);
	}
	b.use(stone);
}
struct Wall { float x0, x1, y0, y1, z0, top; };
// Bricks or blocks under a course of their own.
struct Courses { float metre; Tint face, cap; float capHigh; int caps; Tint moss; float mossLow, mossHigh; V3 brick; Bite bite; bool stands = true; };
void brickWall(Builder &b, const Wall &w, const Courses &c)
{
	prop(b, c.metre);
	{
		const When up(b, b.wear != Razed);
		b.tint = c.face;
		panel(b, crown(b, w.x0, w.x1, w.z0, w.top - (c.capHigh > 0.0f ? c.capHigh - 0.05f : 0.0f), c.bite), w.y0 + 0.06f, w.y1 - 0.06f);
		if (c.capHigh > 0.0f)
		{
			b.tint = c.cap;
			coping(b, w.x0, w.x1, w.y0, w.y1, w.top - c.capHigh, w.top, c.caps, c.bite, 0.1f);
		}
		if (c.mossHigh > 0.0f)
			growth(b, w.x0, w.x1, std::max(w.y1, -w.y0) - 0.02f, w.z0, c.mossLow, c.mossHigh, c.moss, 5);
	}
	Tint dust = c.face;
	dust.kind = Earth;
	Tint loose = c.cap.r > 0.0f ? c.cap : c.face;
	loose.kind = Plaster;
	heap(b, w.x0, w.x1, 7.6f, 2.0f, toned(loose, 1.05f), c.brick, toned(dust, 0.62f), 21);
}
// Field stones in mortar; capped with a smooth band, or with stones of their own.
void stoneWall(Builder &b, const Wall &w, const Courses &c)
{
	prop(b, c.metre);
	{
		const When up(b, b.wear != Razed);
		b.tint = c.face;
		panel(b, crown(b, w.x0, w.x1, w.z0, w.top - (c.capHigh > 0.0f ? c.capHigh - 0.05f : 0.0f), c.bite), w.y0 + 0.08f, w.y1 - 0.08f);
		if (c.capHigh > 0.0f)
		{
			b.tint = c.cap;
			coping(b, w.x0, w.x1, w.y0, w.y1, w.top - c.capHigh, w.top, c.caps, c.bite, 0.12f, c.stands ? 0.16f : 0.05f);
		}
		// Some stand out further, in three sizes.
		static const P2 sizes[3] = { { 1.0f, 0.62f }, { 0.72f, 0.7f }, { 0.86f, 0.5f } };
		const float usable = w.top - w.z0 - c.capHigh - 1.4f;
		for (int k = 0; k < 3 && c.stands; ++k)
		{
			b.middle = { 0.0f, (w.y0 + w.y1) * 0.5f, 0.0f };
			std::vector<V3> places;
			for (int i = 0; i < 4; ++i)
			{
				const int nth = i * 3 + k;
				const V3 p = { w.x0 + 2.4f + (w.x1 - w.x0 - 4.8f) * (static_cast<float>(nth) + 0.5f) / 12.0f, w.y1 - 0.1f, w.z0 + 0.8f + usable * chance(31, nth * 5 + 2) };
				if (!isHit(b) || p.z < w.top - c.capHigh - bitten(c.bite, p.x) - 1.2f || i == 0)
					places.push_back(p);
			}
			b.stamps.clear();
			for (V3 p : places)
				for (bool flip : { false, true })
				{
					const V3 q = p - places[0];
					b.stamps.push_back({ b.part, flip ? V3{ q.x, 2.0f * b.middle.y, q.z } : q, flip, kLeft });
				}
			Tint stone = toned(c.face, 0.86f + 0.16f * static_cast<float>(k));
			stone.kind = Plaster;
			stone.blotch = 0.0f;
			b.tint = stone;
			const float l = c.brick.x * 0.5f * sizes[k].x, h = c.brick.y * 0.5f * sizes[k].y / 0.62f;
			b.plaque(places[0], kOnLeft, kUp, { { -l, -h * 0.4f }, { -l * 0.4f, -h }, { l * 0.7f, -h * 0.9f }, { l, h * 0.2f }, { l * 0.5f, h }, { -l * 0.7f, h * 0.8f } }, 0.28f, 0.14f);
		}
		b.middle = {};
		if (c.mossHigh > 0.0f)
			growth(b, w.x0, w.x1, w.y1 - 0.03f, w.z0, c.mossLow, c.mossHigh, c.moss, 5);
	}
	Tint dust = c.face, loose = c.face;
	dust.kind = Earth;
	loose.kind = Plaster;
	loose.blotch = 0.0f;
	heap(b, w.x0, w.x1, 7.8f, 2.0f, loose, { c.brick.x * 0.8f, c.brick.y * 0.9f, 1.3f }, toned(dust, 0.62f), 17, c.face.r2 > 0.5f ? Tint{ c.face.r2, c.face.g2, c.face.b2, 0.9f, 0.0f, Plaster } : c.cap);
}
const Bite kGap = { 3.4f, 6.2f, 3.4f };
const Tint kOrangeBrick = { 0.56f, 0.36f, 0.19f, 0.9f, 0.0f, Brick, 0.20f, 0.13f, 0.05f }, kTanBlock = { 0.52f, 0.43f, 0.32f, 0.92f, 0.0f, Brick, 0.10f, 0.075f, 0.05f }, kRoseBlock = { 0.50f, 0.405f, 0.36f, 0.92f, 0.0f, Brick, 0.10f, 0.07f, 0.06f },
	kSlateBlock = { 0.43f, 0.455f, 0.405f, 0.92f, 0.0f, Brick, 0.09f, 0.10f, 0.09f }, kRedField = { 0.31f, 0.17f, 0.115f, 0.92f, 0.0f, Stone, 0.62f, 0.57f, 0.48f }, kBrownField = { 0.46f, 0.36f, 0.295f, 0.92f, 0.0f, Stone, 0.11f, 0.085f, 0.07f },
	kPlumField = { 0.29f, 0.15f, 0.15f, 0.92f, 0.0f, Stone, 0.72f, 0.60f, 0.52f }, kSandField = { 0.66f, 0.58f, 0.43f, 0.92f, 0.0f, Stone, 0.46f, 0.385f, 0.25f };
Tint plainly(Tint t, float k = 1.0f)
{
	t.kind = Plaster;
	return toned(t, k);
}
void brickOrange(Builder &b) { brickWall(b, { -15.0f, 15.0f, -0.5f, 0.5f, 0.0f, 10.0f }, { 0.078f, kOrangeBrick, plainly(kOrangeBrick, 0.72f), 1.3f, 14, { 0.25f, 0.30f, 0.06f, 0.95f, 0.0f, Earth }, 0.1f, 1.7f, { 2.3f, 1.1f, 0.9f }, kGap }); }
void brickTan(Builder &b) { brickWall(b, { -13.2f, 13.2f, -0.7f, 0.7f, 0.0f, 10.6f }, { 0.062f, kTanBlock, plainly(kTanBlock, 0.78f), 1.5f, 6, {}, 0.0f, 0.0f, { 3.2f, 1.6f, 1.2f }, { -2.6f, 5.4f, 3.6f } }); }
void brickRose(Builder &b) { brickWall(b, { -15.0f, 15.0f, -0.9f, 0.9f, 0.0f, 10.0f }, { 0.073f, kRoseBlock, plainly(kRoseBlock, 0.88f), 1.2f, 7, { 0.44f, 0.36f, 0.14f, 0.95f, 0.0f, Earth }, 0.05f, 1.5f, { 3.0f, 1.3f, 1.1f }, { 2.2f, 5.8f, 3.4f } }); }
void brickSlate(Builder &b) { brickWall(b, { -18.8f, 18.8f, -0.45f, 0.45f, 0.0f, 8.6f }, { 0.125f, kSlateBlock, plainly(kSlateBlock, 0.92f), 0.7f, 17, {}, 0.0f, 0.0f, { 1.9f, 0.9f, 0.7f }, { -4.0f, 7.0f, 2.8f } }); }
// The same, half of it taken away long ago.
void brickSlateRuin(Builder &b)
{
	prop(b, 0.125f);
	const When up(b, b.wear != Razed);
	const float more = isHit(b) ? 1.1f : 0.0f;
	b.tint = kSlateBlock;
	const Line side = { { -18.8f, 0.0f }, { 18.8f, 0.0f }, { 18.8f, 8.55f }, { 13.4f, 8.5f }, { 13.0f, 7.7f }, { 11.6f, 7.4f }, { 11.2f, 6.5f }, { 9.6f, 6.2f }, { 8.8f, 5.2f }, { 4.4f, 5.3f - more }, { 3.9f, 4.7f - more }, { 0.4f, 4.8f - more }, { 0.0f, 5.3f - more }, { -5.4f, 5.2f - more * 0.4f }, { -5.8f, 6.7f }, { -8.4f, 6.8f }, { -8.8f, 6.1f }, { -11.2f, 6.7f }, { -11.8f, 8.5f }, { -18.8f, 8.55f } };
	panel(b, side, -0.45f, 0.45f);
	b.tint = plainly(kSlateBlock, 0.92f);
	at(b, { { 16.1f, 0.0f, 8.25f }, { -13.4f, 0.0f, 8.25f }, { -15.7f, 0.0f, 8.25f }, { -18.0f, 0.0f, 8.25f }, { 7.4f, 0.0f, 5.05f }, { 1.9f, 1.9f, 0.3f }, { -9.6f, -2.0f, 0.3f }, { 11.6f, 2.3f, 0.3f } });
	b.stamps.push_back({ b.part, { 2.2f, 0.0f, 0.0f } });
	lying(b, { 16.1f, 0.0f, 8.25f }, 0.0f, 0.0f, 0.0f, 1.6f, 0.95f, 0.7f, 0.1f);
	b.use(b.tint);
}
void stoneRed(Builder &b) { stoneWall(b, { -15.0f, 15.0f, -0.5f, 0.5f, 0.0f, 10.0f }, { 0.17f, kRedField, { 0.36f, 0.27f, 0.21f, 0.9f, 0.0f, Plaster }, 0.7f, 13, {}, 0.0f, 0.0f, { 2.6f, 1.7f, 0.0f }, { -3.2f, 6.0f, 3.2f } }); }
void stoneBrown(Builder &b) { stoneWall(b, { -15.0f, 15.0f, -1.0f, 1.0f, 0.0f, 10.0f }, { 0.12f, kBrownField, plainly(kBrownField, 0.78f), 1.3f, 9, {}, 0.0f, 0.0f, { 3.6f, 2.6f, 0.0f }, { 3.0f, 6.0f, 3.4f } }); }
void stonePlum(Builder &b) { stoneWall(b, { -15.0f, 15.0f, -1.0f, 1.0f, 0.0f, 10.0f }, { 0.125f, kPlumField, { 0.45f, 0.335f, 0.295f, 0.9f, 0.0f, Plaster }, 1.4f, 5, {}, 0.0f, 0.0f, { 3.4f, 2.4f, 0.0f }, { -2.4f, 5.6f, 3.0f } }); }
void stoneSand(Builder &b) { stoneWall(b, { -15.0f, 15.0f, -1.05f, 1.05f, 0.0f, 6.6f }, { 0.14f, kSandField, plainly(kSandField, 0.74f), 0.5f, 7, {}, 0.0f, 0.0f, { 4.2f, 2.4f, 0.0f }, { 2.6f, 6.4f, 2.0f }, false }); }
// Two arms that meet in a corner, their tops rising to it.
void stoneSandCorner(Builder &b)
{
	prop(b, 0.14f);
	const float e = 4.35f, in = -2.2f, end = 6.6f, high = isHit(b) ? 8.2f : 9.3f;
	b.tint = kSandField;
	b.slab({ { -e, 0.0f }, { e, 0.0f }, { e, end }, { in, high }, { -e, high } }, -e, in);
	auto ring = [&](float x) { return Ring{ { x, in, 0.0f }, { x, e, 0.0f }, { x, e, end }, { x, in, high } }; };
	b.block({ ring(-e), ring(in) });
	const When fell(b, isHit(b), true);
	b.tint = plainly(kSandField, 0.9f);
	at(b, { { 2.0f, 1.6f, 0.5f }, { 3.4f, -0.6f, 0.45f }, { -0.6f, 3.2f, 0.45f } });
	lying(b, { 2.0f, 1.6f, 0.5f }, 12.0f, 35.0f, 0.0f, 1.9f, 1.4f, 0.9f, 0.12f);
	b.use(b.tint);
}
// Its gate: a pointed arch between two pieces of the wall. When it was hit only the feet stand.
void stoneSandArch(Builder &b)
{
	prop(b, 0.14f);
	const bool fallen = isHit(b);
	{
		const When whole(b, !fallen);
		b.tint = kSandField;
		const P2 out[6] = { { 15.0f, 0.0f }, { 15.0f, 6.6f }, { 10.6f, 12.0f }, { 7.4f, 20.4f }, { 3.6f, 22.7f }, { 0.0f, 24.7f } }, in[6] = { { 6.7f, 0.0f }, { 6.7f, 6.6f }, { 6.7f, 11.3f }, { 4.7f, 18.0f }, { 2.3f, 19.2f }, { 0.0f, 20.2f } };
		b.stamps.push_back({ b.part, {}, true, kFore });
		for (int i = 0; i < 5; ++i)
			b.slab({ in[i], out[i], out[i + 1], in[i + 1] }, -1.05f, 1.05f);
		b.use(b.tint);
		b.tint = plainly(kSandField, 0.95f); // the keystone
		b.slab({ { -1.0f, 19.4f }, { 1.0f, 19.4f }, { 1.5f, 24.9f }, { -1.5f, 24.9f } }, -1.2f, 1.2f, 0.12f);
	}
	const When lies(b, fallen, true);
	b.tint = kSandField;
	b.slab({ { 7.0f, 0.0f }, { 15.0f, 0.0f }, { 15.0f, 6.5f }, { 12.8f, 5.6f }, { 11.0f, 3.2f }, { 9.0f, 2.8f }, { 7.2f, 1.2f } }, -1.05f, 1.05f);
	b.slab({ { -15.0f, 0.0f }, { -7.0f, 0.0f }, { -7.2f, 2.2f }, { -10.2f, 3.0f }, { -12.4f, 5.4f }, { -15.0f, 6.5f } }, -1.05f, 1.05f);
	b.tint = plainly(kSandField);
	for (int k = 0; k < 5; ++k)
	{
		std::vector<V3> places;
		for (int i = 0; i < 4; ++i)
		{
			const int nth = i * 5 + k;
			places.push_back({ -11.0f + 22.0f * chance(41, nth), 7.0f * (2.0f * chance(43, nth) - 1.0f), 0.55f + 0.5f * chance(45, nth) });
		}
		at(b, places);
		b.tint = plainly(kSandField, 0.85f + 0.06f * static_cast<float>(k));
		lying(b, places[0], 24.0f * chance(47, k), 180.0f * chance(49, k), 20.0f, 3.6f - 0.4f * static_cast<float>(k), 2.0f, 1.5f, 0.2f);
	}
	b.use(b.tint);
}
// What the desert left of a wall of clay: a plan of its top, dark damp at its foot, cracks.
void clayRuin(Builder &b, const std::vector<Line> &pieces, const std::vector<P2> &damp)
{
	prop(b, 0.075f);
	const Tint clay = { 0.60f, 0.51f, 0.30f, 0.92f, 0.0f, Plaster, 0.44f, 0.32f, 0.17f, 0.75f }, wet = { 0.27f, 0.185f, 0.105f, 0.95f, 0.0f, Earth };
	auto ring = [](const Line &l, float y, float in) {
		Ring r;
		for (auto it = l.rbegin(); it != l.rend(); ++it)
			r.push_back({ it->x, y + in * 0.14f * (1.0f + std::sin(it->y * 0.42f + it->x * 0.3f)), it->y });
		return r;
	};
	for (const Line &l : pieces)
	{
		b.tint = clay;
		b.block({ ring(l, -2.6f, 1.0f), ring(l, -1.0f, 0.0f), ring(l, 2.95f, -1.0f) });
	}
	b.middle = { 0.0f, 0.175f, 0.0f };
	b.use(wet, true);
	for (size_t i = 0; i + 1u < damp.size(); i += 2u)
	{
		const float x0 = damp[i].x, x1 = damp[i + 1u].x;
		const int n = 9;
		Ring r = { { x1, 3.02f, -0.2f }, { x0, 3.02f, -0.2f } };
		for (int k = 0; k <= n; ++k)
		{
			const float t = static_cast<float>(k) / static_cast<float>(n);
			r.push_back({ x0 + (x1 - x0) * t, 3.02f, damp[i].y + (damp[i + 1u].y - damp[i].y) * t + 1.9f * (chance(61, k + static_cast<int>(i) * 7) - 0.5f) });
		}
		++b.shape;
		b.face(r);
	}
	b.middle = {};
	b.use(clay);
}
void clayArch(Builder &b)
{
	// (three pieces, so that none goes round the opening)
	clayRuin(b, { { { 14.0f, -0.2f }, { 21.5f, -0.2f }, { 21.5f, 29.9f }, { 14.8f, 30.5f }, { 9.8f, 29.5f }, { 9.8f, 17.7f } }, { { 0.0f, 22.0f }, { 9.8f, 17.7f }, { 9.8f, 29.5f }, { 5.0f, 29.1f }, { 0.0f, 29.6f }, { -10.0f, 30.5f }, { -10.0f, 17.7f } }, { { -21.7f, -0.2f }, { -14.0f, -0.2f }, { -10.0f, 17.7f }, { -10.0f, 30.5f }, { -14.5f, 29.5f }, { -21.7f, 29.9f } } },
		{ { 14.1f, 7.0f }, { 21.5f, 7.6f }, { -21.7f, 8.0f }, { -14.1f, 6.6f } });
}
void clayTwoPeaks(Builder &b) { clayRuin(b, { { { -18.0f, -0.2f }, { 17.9f, -0.2f }, { 17.9f, 29.6f }, { 15.0f, 26.6f }, { 12.5f, 24.5f }, { 8.2f, 27.0f }, { 3.0f, 23.2f }, { -1.4f, 21.0f }, { -5.1f, 18.1f }, { -9.6f, 23.0f }, { -14.5f, 28.4f }, { -18.0f, 29.6f } } }, { { -18.0f, 9.0f }, { 17.9f, 8.4f } }); }
void clayDip(Builder &b) { clayRuin(b, { { { -17.8f, -0.2f }, { 18.1f, -0.2f }, { 18.1f, 29.9f }, { 10.9f, 30.2f }, { 5.0f, 27.9f }, { 0.4f, 26.9f }, { -4.9f, 25.2f }, { -7.0f, 27.6f }, { -9.6f, 31.2f }, { -17.8f, 29.9f } } }, { { -17.8f, 8.6f }, { 18.1f, 9.4f } }); }
void clayFall(Builder &b) { clayRuin(b, { { { -19.1f, -0.2f }, { 16.9f, -0.2f }, { 16.9f, 29.3f }, { 11.8f, 29.7f }, { 7.6f, 24.0f }, { 2.4f, 18.9f }, { -3.0f, 17.8f }, { -8.0f, 16.2f }, { -12.0f, 12.4f }, { -15.4f, 9.5f }, { -19.1f, 9.2f } } }, { { -19.1f, 6.8f }, { 16.9f, 9.2f } }); }
void clayRise(Builder &b) { clayRuin(b, { { { -19.2f, -0.2f }, { 16.8f, -0.2f }, { 16.8f, 5.8f }, { 11.0f, 10.8f }, { 6.0f, 11.8f }, { 2.3f, 12.4f }, { -1.0f, 18.4f }, { -4.8f, 25.0f }, { -10.0f, 28.6f }, { -14.2f, 31.8f }, { -19.2f, 30.0f } } }, { { -19.2f, 9.6f }, { 16.8f, 4.4f } }); }

const Tint kGreyCement = { 0.40f, 0.43f, 0.475f, 0.9f, 0.0f, Concrete }, kRibCement = { 0.54f, 0.52f, 0.48f, 0.9f, 0.0f, Plaster };
// Cast in one, a smooth coping, a dark foot, green where the rain runs down.
void cementWall(Builder &b)
{
	prop(b, 0.09f);
	{
		const When up(b, b.wear != Razed);
		b.tint = kGreyCement;
		panel(b, crown(b, -15.0f, 15.0f, 0.0f, 9.1f, kGap), -0.42f, 0.42f);
		b.tint = { 0.42f, 0.45f, 0.49f, 0.85f, 0.0f, Plaster };
		coping(b, -15.0f, 15.0f, -0.58f, 0.58f, 9.0f, 10.0f, 5, kGap, 0.0f, 0.0f);
		b.use({ 0.19f, 0.195f, 0.19f, 0.9f, 0.0f, Plaster }, true);
		++b.shape;
		b.face({ { 15.0f, 0.45f, 0.0f }, { -15.0f, 0.45f, 0.0f }, { -15.0f, 0.45f, 0.8f }, { -7.0f, 0.45f, 1.15f }, { 1.0f, 0.45f, 0.75f }, { 9.0f, 0.45f, 1.2f }, { 15.0f, 0.45f, 0.8f } });
		b.use({ 0.30f, 0.32f, 0.27f, 0.9f, 0.0f, Marking, 0.40f, 0.43f, 0.475f }, true);
		for (int i = 0; i < 15; ++i)
		{
			const float x = -14.0f + 2.0f * static_cast<float>(i) + 0.7f * chance(33, i), w = 0.25f + 0.45f * chance(35, i), run = 1.6f + 5.4f * chance(37, i) * chance(39, i);
			++b.shape;
			b.face({ { x + w * 0.5f, 0.44f, 9.0f - run }, { x - w * 0.6f, 0.44f, 8.4f - run }, { x - w, 0.44f, 9.0f }, { x + w, 0.44f, 9.0f } });
		}
		b.use(kGreyCement);
	}
	heap(b, -16.0f, 15.0f, 8.6f, 2.2f, { 0.42f, 0.42f, 0.42f, 0.9f, 0.0f, Plaster }, { 4.6f, 3.2f, 0.9f }, { 0.22f, 0.22f, 0.22f, 0.95f, 0.0f, Earth }, 23);
}
// Fluted: ribs between a foot and a flat band, half a rib at either end.
void ribbedWall(Builder &b)
{
	prop(b, 0.09f);
	{
		const When up(b, b.wear != Razed);
		b.tint = { 0.27f, 0.22f, 0.17f, 0.9f, 0.0f, Plaster };
		panel(b, crown(b, -15.0f, 15.0f, 0.0f, 9.0f, kGap), -0.26f, 0.26f);
		b.tint = toned(kRibCement, 0.92f);
		b.box(-15.0f, 15.0f, -0.42f, 0.42f, 0.0f, 0.7f);
		coping(b, -15.0f, 15.0f, -0.5f, 0.5f, 9.0f, 10.0f, 5, kGap, 0.0f, 0.0f);
		const int n = 12;
		const float pitch = 30.0f / static_cast<float>(n);
		for (int kind = 0; kind < 3; ++kind) // whole ones; those that broke off lower; halves at the ends
		{
			b.stamps.clear();
			for (int i = 1; i < n; ++i)
			{
				const float x = -15.0f + pitch * static_cast<float>(i);
				const bool low = isHit(b) && std::fabs(x - kGap.middle) < kGap.half * 0.9f;
				if (kind == 2 ? i == 1 : low == (kind == 1) || (kind == 1 && i == 1 && !isHit(b)))
					b.stamps.push_back({ b.part, { pitch * static_cast<float>(i), 0.0f, 0.0f } });
			}
			const When there(b, kind != 1 || isHit(b));
			b.tint = toned(kRibCement, kind == 1 ? 0.92f : 1.0f);
			if (kind == 2)
			{
				b.stamps = { { b.part }, { b.part, {}, true, kFore } };
				b.box(-15.0f, -14.05f, -0.5f, 0.5f, 0.0f, 9.0f);
			}
			else
				b.box(-15.95f, -14.05f, -0.5f, 0.5f, 0.0f, kind == 1 ? 6.1f : 9.0f, 0.1f);
		}
		b.use(kRibCement);
	}
	heap(b, -14.8f, 15.0f, 7.4f, 2.4f, toned(kRibCement, 0.95f), { 4.4f, 1.5f, 1.0f }, { 0.30f, 0.27f, 0.23f, 0.95f, 0.0f, Earth }, 29);
}
// Dressed white blocks: every course and joint of them; mouldings under the top.
void ashlar(Builder &b, float x0, float x1, float y0, float y1, float foot, float top, int across, int rows, bool ends)
{
	const Tint white = { 0.74f, 0.74f, 0.72f, 0.75f, 0.0f, Plaster }, joint = { 0.30f, 0.30f, 0.29f, 0.9f, 0.0f, Plaster };
	const float lip = 1.9f, body = top - lip, high = (body - foot - 0.7f) / static_cast<float>(rows), wide = (x1 - x0) / static_cast<float>(across);
	b.tint = joint;
	b.box(x0 + 0.06f, x1 - 0.06f, y0 + 0.07f, y1 - 0.07f, foot, body);
	b.tint = { 0.36f, 0.36f, 0.345f, 0.9f, 0.0f, Plaster }; // the foot, always wet
	b.box(x0, x1, y0, y1, foot, foot + 0.66f);
	for (int tone = 0; tone < 3; ++tone)
		for (bool left : { true, false })
		{
			V3 first = {};
			b.stamps.clear();
			for (int r = 0; r < rows; ++r)
				for (int c = 0; c < across; ++c)
				{
					const int nth = r * across + c;
					const bool gone = isHit(b) && nth % 7 == 4 && nth > 2;
					if ((gone && !b.stamps.empty()) || static_cast<int>(chance(71, nth) * 2.999f) != tone)
						continue;
					const V3 p = { x0 + wide * (static_cast<float>(c) + 0.5f), left ? y1 - 0.06f : y0 + 0.06f, foot + 0.7f + high * (static_cast<float>(r) + 0.5f) };
					if (b.stamps.empty())
						first = p;
					b.stamps.push_back({ b.part, p - first });
				}
			b.tint = toned(white, 0.93f + 0.06f * static_cast<float>(tone));
			if (!b.stamps.empty())
				b.plaque(first, left ? kOnLeft : kFore, kUp, wide - 0.09f, high - 0.09f, 0.06f);
		}
	for (float side : { -1.0f, 1.0f })
	{
		b.use(white);
		repeat(b, kUp * high, rows);
		const int n = ends ? 2 : 1;
		const float half = (y1 - y0) * 0.5f / static_cast<float>(n);
		for (int k = 0; k < n; ++k)
			b.plaque({ side > 0.0f ? x1 - 0.06f : x0 + 0.06f, y0 + half * (1.0f + 2.0f * static_cast<float>(k)), foot + 0.7f + high * 0.5f }, side > 0.0f ? kOnFront : kOnBack, kUp, half * 2.0f - 0.09f, high - 0.09f, 0.06f);
	}
	b.use(toned(joint, 0.35f));
	b.box(x0, x1, y0 + 0.1f, y1 - 0.1f, body, top - 0.2f);
	b.tint = toned(white, 0.86f);
	const float out = ends ? 0.12f : 0.0f;
	b.box(x0 - out, x1 + out, y0 - 0.12f, y1 + 0.12f, body + 0.12f, body + 0.42f);
	b.box(x0 - out, x1 + out, y0 - 0.02f, y1 + 0.02f, body + 0.6f, body + 0.85f);
	b.box(x0 - out * 2.0f, x1 + out * 2.0f, y0 - 0.2f, y1 + 0.2f, body + 1.2f, top, 0.1f);
}
void whiteWall(Builder &b)
{
	prop(b, 0.12f);
	{
		const When up(b, b.wear != Razed);
		ashlar(b, -10.4f, 10.1f, -0.5f, 0.3f, 0.1f, 10.2f, 10, 4, false);
		// Two shields hung on garlands.
		const Tint relief = { 0.60f, 0.60f, 0.57f, 0.8f, 0.0f, Plaster };
		b.middle = { 0.0f, -0.1f, 0.0f };
		b.tint = relief;
		b.stamps.clear();
		for (float x : { 0.0f, -9.6f })
			for (bool flip : { false, true })
				b.stamps.push_back({ b.part, { x, flip ? -0.2f : 0.0f, 0.0f }, flip, kLeft });
		const std::vector<Stamp> four = b.stamps;
		b.tint = toned(relief, 0.35f);
		b.plaque({ 4.8f, 0.3f, 7.1f }, kOnLeft, kUp, { { 0.0f, -2.2f }, { 1.0f, -1.7f }, { 1.55f, -0.7f }, { 1.3f, 1.7f }, { -1.3f, 1.7f }, { -1.55f, -0.7f }, { -1.0f, -1.7f } }, 0.14f);
		b.tint = relief;
		b.plaque({ 4.8f, 0.42f, 7.55f }, kOnLeft, kUp, 1.7f, 1.7f, 0.2f, 0.08f);
		b.plaque({ 4.8f, 0.42f, 6.05f }, kOnLeft, kUp, { { 0.0f, -0.85f }, { 0.75f, -0.35f }, { 1.05f, 0.5f }, { 0.5f, 0.1f }, { 0.0f, -0.1f }, { -0.5f, 0.1f }, { -1.05f, 0.5f }, { -0.75f, -0.35f } }, 0.2f);
		b.tint = toned(relief, 0.5f);
		b.plaque({ 4.8f, 0.6f, 7.55f }, kOnLeft, kUp, { { 0.0f, -0.55f }, { 0.55f, 0.0f }, { 0.0f, 0.55f }, { -0.55f, 0.0f } }, 0.08f);
		b.middle = {};
		b.use(relief);
	}
	heap(b, -11.0f, 13.0f, 7.4f, 3.0f, { 0.48f, 0.48f, 0.48f, 0.85f, 0.0f, Plaster }, { 2.6f, 1.5f, 0.9f }, { 0.20f, 0.20f, 0.20f, 0.95f, 0.0f, Earth }, 37);
}
void whiteColumn(Builder &b)
{
	prop(b, 0.12f);
	ashlar(b, -1.9f, 1.4f, -1.7f, 1.7f, 0.1f, 11.5f, 2, 4, true);
}
// Plaster with a hedge at its foot and another along its top, creeper hanging down in two places.
void greenWall(Builder &b)
{
	prop(b, 0.11f);
	const Tint lilac = { 0.50f, 0.455f, 0.49f, 0.9f, 0.0f, Plaster, 0.38f, 0.34f, 0.36f, 1.4f }, white = { 0.74f, 0.74f, 0.70f, 0.8f, 0.0f, Plaster };
	b.tint = lilac;
	b.box(-16.6f, 16.6f, -0.8f, 0.8f, 0.1f, 7.0f);
	b.tint = white;
	b.box(-16.6f, 16.6f, -1.0f, 1.0f, 6.9f, 7.5f);
	auto hedge = [&](float z0, float z1, float half, int seed, int n) { // lumpy, but square at its ends
		std::vector<Ring> rings;
		for (int i = 0; i <= n; ++i)
		{
			const float x = -16.6f + 33.2f * static_cast<float>(i) / static_cast<float>(n), k = i == 0 || i == n ? 0.5f : chance(seed, i), m = i == 0 || i == n ? 0.5f : chance(seed + 1, i), out = half * (0.86f + 0.24f * k), top = z1 - 0.55f * m;
			rings.push_back({ { x, -out * 0.9f, z0 }, { x, out * 0.9f, z0 }, { x, half * (0.86f + 0.24f * m), z0 + (top - z0) * 0.6f }, { x, out * 0.72f, top }, { x, -out * 0.72f, top }, { x, -half * (0.86f + 0.24f * m), z0 + (top - z0) * 0.6f } });
		}
		b.tint = kLeafDark;
		b.skin(rings, true, true, 0.5f);
	};
	hedge(7.4f, 8.85f, 1.12f, 81, 11);
	hedge(0.1f, 2.3f, 1.18f, 87, 11);
	b.use(kLeafLight, true); // leaves of this year, yellower
	for (int i = 0; i < 9; ++i)
	{
		const float x = -15.2f + 3.8f * static_cast<float>(i) + 1.2f * chance(91, i), w = 0.7f + 0.8f * chance(93, i), z = i & 1 ? 1.5f : 8.1f;
		b.plaque({ x, 1.1f, z }, kOnLeft, kUp, { { -w, -0.3f }, { 0.1f, -0.5f }, { w, -0.1f }, { w * 0.4f, 0.5f }, { -w * 0.6f, 0.4f } }, 0.16f);
	}
	const bool torn = isHit(b);
	const Line trail = { { -1.3f, 0.6f }, { -1.6f, -0.6f }, { -0.8f, -1.9f }, { -0.2f, -3.3f }, { 0.5f, -2.8f }, { 0.9f, -1.7f }, { 1.7f, -0.8f }, { 1.2f, 0.6f } };
	b.use(kLeafDark, true);
	const When there(b, !torn);
	for (float x : { 7.6f, -8.4f })
	{
		b.tint = kLeafDark;
		b.plaque({ x, 0.8f, 7.1f }, kOnLeft, kUp, trail, 0.55f, 0.25f);
		b.tint = kLeafLight;
		b.plaque({ x + 0.2f, 1.3f, 6.2f }, kOnLeft, kUp, { { -0.8f, 0.5f }, { -0.5f, -0.6f }, { 0.3f, -1.1f }, { 0.8f, 0.3f } }, 0.12f);
	}
	b.tint = { 0.42f, 0.42f, 0.12f, 0.95f, 0.0f, Earth };
	Ring fringe;
	for (int i = 0; i <= 22; ++i)
		fringe.push_back({ 16.6f - 33.2f * static_cast<float>(i) / 22.0f, 0.83f, i == 0 || i == 22 ? 6.6f : 6.7f - 1.1f * chance(97, i) });
	fringe.push_back({ -16.6f, 0.83f, 6.95f });
	fringe.push_back({ 16.6f, 0.83f, 6.95f });
	++b.shape;
	b.face(fringe);
	b.use(kLeafDark);
}

// ---- Fences ----

// Wire netting between posts at either end, in pieces, so that one can be missing: a hole is torn in it when it was hit.
struct Netting { float x0, x1, z0, z1; };
void netting(Builder &b, const Netting &n, float hole)
{
	const bool torn = isHit(b);
	const float per = 0.5f / (n.z1 - n.z0), low = 0.495f, tall = 0.49f;
	const int across = 8, up = 4;
	auto piece = [&](float x0, float x1, float z0, float z1) {
		const size_t before = Dyed::wires(b);
		auto v = [&](float z) { return low - tall * (z - n.z0) / (n.z1 - n.z0); };
		b.wire({ { x0, 0.0f, z0 }, { x1, 0.0f, z0 }, { x1, 0.0f, z1 }, { x0, 0.0f, z1 } }, (x1 - x0) * per, v(z0), v(z1));
		for (Part &p : b.parts)
			for (size_t i = before; p.surface == Lattice && i < p.vertices.size(); ++i)
				p.vertices[i].uv[0] += (x0 - n.x0) * per;
	};
	if (!torn)
	{
		piece(n.x0, n.x1, n.z0, n.z1);
		return;
	}
	static const char *const left[4] = { "XXXXXXXX", "XX...XXX", "X....XXX", "XX..X.XX" }; // from the top
	const float w = (n.x1 - n.x0) / static_cast<float>(across), h = (n.z1 - n.z0) / static_cast<float>(up);
	for (int r = 0; r < up && hole > 0.0f; ++r)
		for (int c = 0; c < across; ++c)
			if (left[r][c] == 'X')
				piece(n.x0 + w * static_cast<float>(c), n.x0 + w * static_cast<float>(c + 1), n.z1 - h * static_cast<float>(r + 1), n.z1 - h * static_cast<float>(r));
	// What was cut hangs out of the hole.
	b.wire({ { n.x0 + w * 1.6f, 1.9f, n.z0 + h * 1.3f }, { n.x0 + w * 3.4f, 2.6f, n.z0 + h * 0.7f }, { n.x0 + w * 4.0f, 0.0f, n.z0 + h * 2.9f }, { n.x0 + w * 2.0f, 0.0f, n.z0 + h * 3.0f } }, w * 2.0f * per, 0.35f, 0.12f);
}
void fencePosts(Builder &b, float x0, float x1, float h, float r, Tint paint)
{
	b.stamps = { { b.part }, { b.part, { x1 - x0, 0.0f, 0.0f } } };
	b.tint = paint;
	b.turned({ x0, 0.0f, 0.0f }, { x0, 0.0f, h }, { { 0.0f, r * 1.7f }, { 0.02f, r * 1.7f }, { 0.03f, r }, { 0.93f, r }, { 0.935f, r * 1.25f }, { 1.0f, r * 1.15f } }, 8);
	b.tint = toned(paint, 0.4f);
	for (float z : { 0.32f, 0.62f, 0.89f })
		b.turned({ x0, 0.0f, h * z }, { x0, 0.0f, h * z + 0.4f }, { { 0.0f, r * 1.3f }, { 1.0f, r * 1.3f } }, 8, false);
	b.use(paint);
}
const Tint kPostBlue = { 0.20f, 0.265f, 0.31f, 0.45f, 0.3f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.15f }, kPostPale = { 0.78f, 0.79f, 0.80f, 0.4f, 0.4f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.15f };
const V3 kBlueWire = { 0.62f, 0.68f, 0.86f }, kPaleWire = { 1.0f, 1.0f, 1.0f };
void linkFence(Builder &b, float x0, float x1)
{
	prop(b, 0.11f);
	fencePosts(b, x0, x1, 18.4f, 0.42f, kPostBlue);
	const Dyed dyed(b, kBlueWire);
	netting(b, { x0 + 0.15f, x1 - 0.15f, 0.4f, 17.4f }, 1.0f);
	b.use({ 0.30f, 0.34f, 0.42f, 0.4f, 0.5f });
	b.turned({ x0, 0.0f, 0.5f }, { x1, 0.0f, 0.5f }, { { 0.0f, 0.13f }, { 1.0f, 0.13f } }, 4, false);
}
void linkFenceFromPost(Builder &b) { linkFence(b, 0.15f, 27.55f); }
// Two boards wired to it: danger, keep out.
void linkFenceSigned(Builder &b)
{
	linkFence(b, -13.75f, 13.75f);
	const When there(b, !isHit(b));
	for (float side : { 1.0f, -1.0f })
	{
		const V3 right = side > 0.0f ? kOnLeft : kFore;
		const float y = 0.12f * side;
		b.tint = { 0.62f, 0.25f, 0.13f, 0.55f, 0.0f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.25f };
		b.plaque({ 0.2f, y, 13.0f }, right, kUp, 9.6f, 4.9f, 0.16f, 0.05f);
		b.tint = { 0.36f, 0.06f, 0.04f, 0.6f, 0.0f, Smooth };
		writing(b, { 0.2f, y + 0.18f * side, 14.6f }, right, kUp, 8.8f, 1.5f, "TZCOF");
		writing(b, { 0.2f, y + 0.18f * side, 11.4f }, right, kUp, 8.8f, 1.2f, "HBXWTC");
		b.tint = { 0.93f, 0.68f, 0.05f, 0.5f, 0.0f, Smooth };
		b.plaque({ 0.2f, y + 0.16f * side, 12.9f }, right, kUp, { { 0.0f, -2.9f }, { 2.9f, 0.0f }, { 0.0f, 2.9f }, { -2.9f, 0.0f } }, 0.12f);
		b.tint = kBlack;
		b.plaque({ 0.2f, y + 0.28f * side, 13.4f }, right, kUp, { { -0.28f, -0.9f }, { 0.28f, -0.9f }, { 0.42f, 1.2f }, { -0.42f, 1.2f } }, 0.04f);
		b.plaque({ 0.2f, y + 0.28f * side, 11.7f }, right, kUp, 0.65f, 0.6f, 0.04f);
		b.tint = { 0.82f, 0.82f, 0.79f, 0.5f, 0.0f, Smooth };
		b.plaque({ 0.2f, y, 8.0f }, right, kUp, 6.6f, 2.3f, 0.14f, 0.05f);
		b.tint = { 0.07f, 0.10f, 0.15f, 0.6f, 0.0f, Smooth };
		writing(b, { 0.2f, y + 0.16f * side, 8.0f }, right, kUp, 6.0f, 1.5f, "FTHOB");
	}
}
// With a coil of razor wire along the top.
void linkFenceCoil(Builder &b)
{
	prop(b, 0.11f);
	fencePosts(b, -13.75f, 13.75f, 22.4f, 0.42f, kPostPale);
	b.tint = kPostPale;
	for (float z : { 0.5f, 16.6f })
		b.turned({ -13.75f, 0.0f, z }, { 13.75f, 0.0f, z }, { { 0.0f, 0.15f }, { 1.0f, 0.15f } }, 5, false);
	b.tint = { 0.80f, 0.80f, 0.80f, 0.4f, 0.3f };
	const int turns = 9;
	const float pitch = 27.0f / static_cast<float>(turns);
	repeat(b, kFore * pitch, turns);
	Ring turn;
	for (int i = 0; i <= 8; ++i)
	{
		const float t = static_cast<float>(i) / 8.0f, a = 6.2831853f * t;
		turn.push_back({ -13.5f + pitch * t + 1.5f * std::sin(a), 1.5f * std::sin(a), 19.5f - 2.6f * std::cos(a) });
	}
	hose(b, turn, 0.13f, 3);
	for (size_t i : { 1u, 3u, 5u, 7u })
		b.turned(turn[i] - V3{ 0.5f, 0.0f, 0.4f }, turn[i] + V3{ 0.5f, 0.0f, 0.4f }, { { 0.0f, 0.1f }, { 1.0f, 0.1f } }, 3, false);
	b.use(b.tint);
	const Dyed dyed(b, kPaleWire);
	netting(b, { -13.6f, 13.6f, 0.4f, 16.6f }, 1.0f);
}
// Arms lean out at the top with strands of barbed wire between them.
void linkFenceBarbed(Builder &b, Tint paint, V3 wire)
{
	prop(b, 0.11f);
	fencePosts(b, -14.55f, 14.55f, 17.6f, 0.44f, paint);
	b.stamps = { { b.part }, { b.part, { 29.1f, 0.0f, 0.0f } } };
	b.tint = paint;
	spar(b, { -14.55f, 0.0f, 17.2f }, { -14.55f, -3.3f, 22.4f }, 0.5f, 0.5f);
	b.use(paint);
	b.turned({ -14.55f, 0.0f, 0.5f }, { 14.55f, 0.0f, 0.5f }, { { 0.0f, 0.13f }, { 1.0f, 0.13f } }, 4, false);
	b.tint = { 0.80f, 0.80f, 0.80f, 0.4f, 0.3f };
	const V3 first = { -14.55f, -0.85f, 18.6f }, step = { 0.0f, -0.76f, 1.2f };
	repeat(b, step, 4);
	b.turned(first, first + V3{ 29.1f, 0.0f, 0.0f }, { { 0.0f, 0.12f }, { 1.0f, 0.12f } }, 3, false);
	b.stamps.clear();
	for (int s = 0; s < 4; ++s)
		for (int i = 0; i < 9; ++i)
			b.stamps.push_back({ b.part, step * static_cast<float>(s) + V3{ 3.1f * static_cast<float>(i) + ((s & 1) ? 1.5f : 0.0f), 0.0f, 0.0f } });
	const V3 barb = first + V3{ 1.2f, 0.0f, 0.0f };
	b.turned(barb - V3{ 0.45f, 0.1f, 0.55f }, barb + V3{ 0.45f, 0.1f, 0.55f }, { { 0.0f, 0.11f }, { 1.0f, 0.11f } }, 3, false);
	repeat(b, kFore * 6.6f, 4);
	b.turned(first + V3{ 4.6f, 0.0f, 0.0f }, first + V3{ 5.3f, 0.0f, 0.0f } + step * 3.0f, { { 0.0f, 0.1f }, { 1.0f, 0.1f } }, 3, false);
	b.use(paint);
	const Dyed dyed(b, wire);
	netting(b, { -14.4f, 14.4f, 0.4f, 17.2f }, 1.0f);
}
void linkFenceBarbedBlue(Builder &b) { linkFenceBarbed(b, kPostBlue, kBlueWire); }
void linkFenceBarbedPale(Builder &b) { linkFenceBarbed(b, kPostPale, kPaleWire); }

// Boards lying between posts; when it was hit some hang by one nail, some are gone.
void boardWall(Builder &b)
{
	prop(b, 0.12f);
	const Tint board = { 0.37f, 0.275f, 0.175f, 0.9f, 0.0f, Wood }, upright = { 0.47f, 0.375f, 0.27f, 0.88f, 0.0f, Wood };
	{
		const When up(b, b.wear != Razed);
		const bool hit = isHit(b);
		for (int row = 0; row < 5; ++row)
			for (int kind = 0; kind < 2; ++kind) // two bays each, so that no two rows are alike
			{
				const float z = 1.0f + 1.9f * static_cast<float>(row), x = -11.25f + 7.5f * static_cast<float>((row + kind) & 1), tone = 0.8f + 0.36f * chance(101, row * 2 + kind);
				b.tint = toned(board, tone);
				b.stamps = { { b.part }, { b.part, { 15.0f, 0.0f, 0.0f } } };
				const bool hangs = hit && (row + kind) % 3 == 1;
				if (hit && (row * 2 + kind) % 5 == 3)
					b.stamps.pop_back();
				if (hangs)
					lying(b, { x, 0.0f, z - 0.5f }, kind ? 15.0f : -13.0f, 0.0f, 0.0f, 7.3f, 0.32f, 1.76f);
				else
					b.box(x - 3.7f, x + 3.7f, -0.17f, 0.17f, z - 0.92f, z + 0.92f);
			}
		b.tint = upright;
		at(b, { { -7.5f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 7.5f, 0.0f, 0.0f } });
		b.box(-8.2f, -6.8f, -0.42f, 0.42f, 0.0f, 10.0f, 0.1f);
		b.stamps = { { b.part }, { b.part, {}, true, kFore } }; // half a post at each end: the next wall has the other
		b.box(-15.0f, -14.2f, -0.42f, 0.42f, 0.0f, 10.0f);
		b.use({ 0.12f, 0.10f, 0.09f, 0.6f, 0.4f }, true);
		b.stamps.clear();
		for (float x : { 0.0f, 7.5f, 15.0f })
			for (float z : { 0.0f, 1.9f, 3.8f, 5.7f, 7.6f })
				for (bool flip : { false, true })
					b.stamps.push_back({ b.part, { x, 0.0f, z }, flip });
		b.plaque({ -7.5f, 0.42f, 1.0f }, kOnLeft, kUp, 0.26f, 0.26f, 0.06f);
		b.use(board);
	}
	const When down(b, b.wear == Razed, true);
	const Tint red = { 0.36f, 0.17f, 0.13f, 0.9f, 0.0f, Wood };
	for (int k = 0; k < 10; ++k) // it lies there in boards, some still nailed together
	{
		const float x = -13.0f + 26.0f * chance(103, k), y = 5.6f * (2.0f * chance(105, k) - 1.0f), turn = k % 3 == 0 ? 80.0f + 30.0f * chance(107, k) : -30.0f + 60.0f * chance(107, k);
		b.tint = toned(k & 1 ? red : board, 0.8f + 0.5f * chance(109, k));
		b.stamps = { { b.part }, { b.part, { -x * 1.1f, -y * 0.8f + 1.3f, 0.35f } } };
		lying(b, { x, y, 0.45f + 0.05f * static_cast<float>(k) }, k % 4 == 1 ? 7.0f : 0.0f, turn, 0.0f, 8.6f + 3.0f * chance(111, k), 1.75f, 0.36f);
	}
	b.use(board);
}
// Tarred red boards on end, nailed to two rails; none as high as the next.
void redPalings(Builder &b)
{
	prop(b, 0.12f);
	const When up(b, b.wear != Razed);
	const bool hit = isHit(b);
	const Tint red = { 0.38f, 0.20f, 0.165f, 0.88f, 0.0f, Wood };
	const int n = 14;
	const float w = 30.0f / static_cast<float>(n);
	for (int k = 0; k < 7; ++k)
	{
		const float tone = 0.72f + 0.5f * chance(113, k), top = 9.35f + 0.6f * chance(115, k), x = -15.0f + w * (static_cast<float>(k) + 0.5f);
		b.tint = toned(red, tone);
		b.stamps = { { b.part }, { b.part, { w * 7.0f, 0.0f, 0.0f } } };
		const bool askew = hit && (k == 2 || k == 5);
		if (hit && k == 3)
			b.stamps.pop_back();
		if (askew)
			lying(b, { x, 0.12f, top * 0.47f }, k == 2 ? 72.0f : 104.0f, 0.0f, 90.0f, top * 0.94f, w - 0.1f, 0.3f);
		else
			lying(b, { x, 0.0f, top * 0.5f }, 90.0f, 0.0f, 90.0f, top, w - 0.09f, 0.3f);
	}
	b.use(toned(red, 1.15f), true);
	repeat(b, kUp * 5.4f, 2);
	b.stamps.push_back({ b.part, {}, true });
	b.stamps.push_back({ b.part, { 0.0f, 0.0f, 5.4f }, true });
	b.box(-15.0f, 15.0f, 0.14f, 0.34f, 1.75f, 2.65f);
	b.use(red);
	const When nailedOver(b, hit, true); // a plank across the gap
	b.tint = toned(red, 1.35f);
	at(b, { { -4.6f, 0.45f, 5.0f }, { 9.6f, 0.45f, 4.6f } });
	lying(b, { -4.6f, 0.45f, 5.0f }, 56.0f, 0.0f, 90.0f, 8.4f, 1.3f, 0.24f);
	b.use(red);
}
// White palings on two rails.
void whitePalings(Builder &b)
{
	prop(b, 0.12f);
	const bool hit = isHit(b);
	const Tint white = { 0.86f, 0.85f, 0.82f, 0.7f };
	const int n = 24;
	const float w = 32.3f / static_cast<float>(n);
	for (int k = 0; k < 4; ++k)
	{
		const float x = -16.1f + w * (static_cast<float>(k) + 0.5f), top = 8.35f + (k == 1 ? 0.45f : k == 3 ? 0.2f : 0.0f), tip = hit && k == 2 ? 0.6f : 0.0f;
		b.tint = toned(white, 0.9f + 0.05f * static_cast<float>(k));
		b.stamps.clear();
		for (int i = 0; i * 4 + k < n; ++i)
			if (!hit || chance(117, i * 4 + k) < 0.86f || i == 0)
				b.stamps.push_back({ b.part, { w * 4.0f * static_cast<float>(i), 0.0f, 0.0f } });
		b.slab({ { x - 0.45f, 0.1f }, { x + 0.45f, 0.1f }, { x + 0.45f + tip, top - 0.35f }, { x + 0.3f + tip, top }, { x - 0.3f + tip, top }, { x - 0.45f + tip, top - 0.35f } }, -0.1f, 0.12f);
	}
	b.use({ 0.42f, 0.41f, 0.40f, 0.8f, 0.0f, Smooth });
	repeat(b, kUp * 5.3f, 2);
	b.box(-16.1f, 16.2f, -0.3f, -0.1f, 0.9f, 1.75f);
	b.use(white);
}
// Railings painted blue: spears through two bars.
void blueRailings(Builder &b)
{
	prop(b, 0.12f);
	const bool hit = isHit(b);
	const Tint blue = { 0.07f, 0.25f, 0.40f, 0.45f, 0.1f };
	const int n = 12;
	const float w = 30.0f / static_cast<float>(n);
	for (int k = 0; k < 3; ++k) // upright; bent when it was hit
	{
		b.tint = toned(blue, 0.9f + 0.12f * static_cast<float>(k));
		b.stamps.clear();
		for (int i = 0; i * 3 + k < n; ++i)
			b.stamps.push_back({ b.part, { w * 3.0f * static_cast<float>(i), 0.0f, 0.0f } });
		const float x = -15.0f + w * (static_cast<float>(k) + 0.5f), lean = hit ? (k == 1 ? 0.9f : k == 2 ? -0.55f : 0.0f) : 0.0f, side = hit && k == 1 ? 0.5f : 0.0f;
		auto ring = [&](float z, float r) { const float t = z / 9.9f; const V3 m = { x + lean * t * t, side * t, z }; return Ring{ m + V3{ -r, -r, 0.0f }, m + V3{ r, -r, 0.0f }, m + V3{ r, r, 0.0f }, m + V3{ -r, r, 0.0f } }; };
		b.loft({ ring(0.0f, 0.3f), ring(7.9f, 0.3f), ring(8.3f, 0.46f), ring(9.9f, 0.05f) }, false, false);
	}
	for (int k = 0; k < 2; ++k)
	{
		const float z = k ? 6.7f : 1.9f;
		b.tint = toned(blue, 0.8f);
		b.stamps = { { b.part }, { b.part, { 15.0f, 0.0f, 0.0f } } };
		const float drop = hit ? (k ? 0.9f : 1.3f) : 0.0f;
		b.slab({ { -15.0f, z - 0.42f }, { -11.0f, z - 0.42f - drop * 0.2f }, { -5.0f, z - 0.42f - drop }, { 0.0f, z - 0.42f }, { 0.0f, z + 0.42f }, { -5.0f, z + 0.42f - drop }, { -11.0f, z + 0.42f - drop * 0.2f }, { -15.0f, z + 0.42f } }, -0.2f, 0.2f);
	}
	b.use(blue);
}

// ---- Goods: boxes, barrels, bales ----

// What was hit leans that way with its height, and is crushed a little.
void battered(Builder &b, float leanX, float leanY, float crush = 0.0f)
{
	if (!isHit(b))
		return;
	b.ruin = 0.0f;
	b.fit = [=](V3 p) {
		const float dent = crush * (0.5f + 0.5f * std::sin(p.x * 1.1f + p.y * 0.8f));
		return V3{ p.x + leanX * p.z, p.y + leanY * p.z, p.z * (1.0f - dent) };
	};
}
// Heads of something lying side by side: fruit, eggs, stones.
void knob(Builder &b, V3 p, float r, float h, int sides = 5) { b.turned(p, p + kUp * h, { { 0.0f, r }, { 0.6f, r * 0.75f }, { 1.0f, 0.0f } }, sides, false); }
// Straws lying on a face (its corners counter-clockwise), light and dark in turn.
void straws(Builder &b, const V3 (&q)[4], int n, int seed, float length = 3.0f)
{
	const V3 out = unit(cross(q[1] - q[0], q[3] - q[0])), right = unit(q[1] - q[0]), up = cross(out, right);
	for (int i = 0; i < n; ++i)
	{
		const float s = 0.12f + 0.76f * chance(seed, i), t = 0.14f + 0.72f * chance(seed + 1, i), a = 3.1416f * chance(seed + 2, i), l = length * (0.55f + 0.6f * chance(seed + 3, i)) * 0.5f;
		const V3 m = mix3(mix3(q[0], q[1], s), mix3(q[3], q[2], s), t) + out * 0.09f, d = right * std::cos(a) + up * std::sin(a), w = cross(out, d) * 0.13f;
		b.tint = i % 3 == 1 ? kStrawDark : i % 3 == 2 ? toned(kStrawLight, 0.85f) : kStrawLight;
		++b.shape;
		b.face({ m - d * l - w, m + d * l - w, m + d * l + w, m - d * l + w });
	}
}

struct Paint { Tint wall; const char *name, *code; };
// Sea containers: ribbed steel, two doors with their bars behind, the owner's name along both sides.
void container(Builder &b, const Paint &p)
{
	prop(b, 0.085f);
	const float m = 0.15f;
	const bool hit = isHit(b);
	Tint steel = p.wall, ribs = p.wall;
	ribs.kind = Scrap; ribs.r2 = 0.13f + p.wall.r * 0.45f; ribs.g2 = 0.065f + p.wall.g * 0.45f; ribs.b2 = 0.04f + p.wall.b * 0.45f; ribs.rough = 0.6f;
	steel = toned(steel, 0.82f);
	b.middle = { 0.0f, m, 0.0f };
	b.use(ribs, true);
	b.plaque({ 0.0f, m + 6.5f, 7.4f }, kOnLeft, kUp, 55.4f, 12.8f, 0.2f);
	b.use(ribs);
	b.plaque({ 27.8f, m, 7.4f }, kOnFront, kUp, 12.6f, 12.8f, 0.2f);
	static const float sunk[9] = { 0.0f, 0.15f, 0.9f, 3.0f, 4.6f, 3.4f, 1.0f, 0.2f, 0.0f };
	Tint lid = ribs;
	lid.kind = Bare;
	b.tint = lid; // the roof, trodden in when it was hit
	std::vector<Ring> roof;
	for (int i = 0; i < 9; ++i)
	{
		const float x = -28.0f + 7.0f * static_cast<float>(i), z = 14.45f - (hit ? sunk[i] : 0.0f);
		roof.push_back({ { x, m - 6.6f, 13.6f }, { x, m + 6.6f, 13.6f }, { x, m + 6.6f, 14.45f }, { x, m + 5.9f, z }, { x, m - 5.9f, z }, { x, m - 6.6f, 14.45f } });
	}
	b.block(roof);
	b.tint = toned(lid, 0.8f);
	for (int i = 0; i < 8; ++i) // its ribs
		for (float t : { 0.25f, 0.75f })
		{
			const float x = -28.0f + 7.0f * (static_cast<float>(i) + t), z = 14.45f - (hit ? sunk[i] + (sunk[i + 1] - sunk[i]) * t : 0.0f);
			auto ring = [&](float y, float h) { return Ring{ { x - 0.5f, y, h }, { x + 0.5f, y, h }, { x + 0.25f, y, h + 0.32f }, { x - 0.25f, y, h + 0.32f } }; };
			b.block({ ring(m - 5.9f, z), ring(m + 5.9f, z) });
		}
	b.middle = { 0.0f, m, 0.0f }; // the frame
	b.use(steel, true);
	b.box(-28.0f, 28.0f, m + 6.3f, m + 7.05f, 0.25f, 1.3f);
	b.box(-28.0f, 28.0f, m + 6.4f, m + 7.05f, 13.7f, 14.6f);
	b.stamps.push_back({ b.part, { 55.7f, 0.0f, 0.0f } });
	b.stamps.push_back({ b.part, { 55.7f, 2.0f * m, 0.0f }, true });
	b.box(-28.5f, -27.2f, m + 5.85f, m + 7.05f, 0.0f, 14.8f);
	b.use(steel);
	b.box(-28.4f, -27.4f, m - 6.0f, m + 6.0f, 0.25f, 1.2f);
	b.box(-28.4f, -27.4f, m - 6.0f, m + 6.0f, 13.6f, 14.7f);
	b.box(27.4f, 28.4f, m - 6.0f, m + 6.0f, 0.25f, 1.2f);
	b.box(27.4f, 28.4f, m - 6.0f, m + 6.0f, 13.6f, 14.7f);
	b.use(toned(p.wall, 0.95f), true); // the doors
	b.plaque({ -27.9f, m + 2.95f, 7.4f }, kOnBack, kUp, 5.7f, 12.0f, 0.25f, 0.08f);
	b.tint = toned(p.wall, 0.7f);
	for (float z : { 4.4f, 7.4f, 10.4f })
		b.plaque({ -28.15f, m + 2.95f, z }, kOnBack, kUp, 5.0f, 0.5f, 0.12f);
	b.stamps.push_back({ b.part, { 0.0f, 2.9f, 0.0f } });
	b.stamps.push_back({ b.part, { 0.0f, 2.0f * m - 2.9f, 0.0f }, true });
	b.tint = { 0.50f, 0.50f, 0.49f, 0.45f, 0.4f };
	b.turned({ -28.4f, m + 1.5f, 1.2f }, { -28.4f, m + 1.5f, 13.6f }, { { 0.0f, 0.16f }, { 1.0f, 0.16f } }, 5, false);
	b.plaque({ -28.45f, m + 1.9f, 5.6f }, kOnBack, kUp, 1.5f, 0.35f, 0.15f);
	const Tint letter = { 0.76f, 0.76f, 0.73f, 0.7f };
	for (float side : { 1.0f, -1.0f })
	{
		const V3 right = side > 0.0f ? kOnLeft : kFore;
		const float y = m + 6.78f * side, ahead = side > 0.0f ? -1.0f : 1.0f;
		b.use(letter);
		b.stencil({ 3.5f * ahead, y, 7.3f }, right, kUp, 6.4f, p.name);
		b.stencil({ -21.8f * ahead, y, 10.6f }, right, kUp, 1.9f, p.code);
		b.stencil({ -21.8f * ahead, y, 8.0f }, right, kUp, 1.9f, "2281");
		b.stencil({ -21.8f * ahead, y, 5.4f }, right, kUp, 1.9f, "045");
	}
	b.use(steel);
	b.gives(0.0f, 0.0f, 9.0f);
	charred(b, 0.8f);
}
void containerRed(Builder &b) { container(b, { { 0.40f, 0.165f, 0.16f, 0.5f, 0.0f }, "SEALEE", "HLU5" }); }
void containerBlue(Builder &b) { container(b, { { 0.175f, 0.255f, 0.33f, 0.5f, 0.0f }, "HULLSEA", "PAS8" }); }
void containerGreen(Builder &b) { container(b, { { 0.165f, 0.31f, 0.21f, 0.5f, 0.0f }, "FALSHUS", "EUF3" }); }

// A trough at the market: peppers and trays of eggs.
void marketBox(Builder &b)
{
	prop(b, 0.10f);
	const Tint wood = { 0.38f, 0.255f, 0.16f, 0.9f, 0.0f, Wood }, dark = { 0.15f, 0.07f, 0.05f, 0.95f };
	b.tint = wood;
	b.box(-8.2f, 8.2f, -2.75f, 2.75f, 0.0f, 5.6f);
	b.use(toned(wood, 0.8f), true);
	b.box(-8.4f, 8.4f, 2.45f, 2.9f, 5.3f, 6.2f);
	b.box(-8.4f, 8.4f, 2.7f, 2.9f, 0.0f, 0.7f);
	b.use(toned(wood, 0.8f));
	at(b, { { 8.1f, 0.0f, 0.0f }, { 2.3f, 0.0f, 0.0f }, { -0.7f, 0.0f, 0.0f }, { -5.9f, 0.0f, 0.0f }, { -8.1f, 0.0f, 0.0f } });
	b.box(7.85f, 8.35f, -2.5f, 2.5f, 5.3f, 6.2f);
	b.use(dark);
	b.box(-0.6f, 2.2f, -2.45f, 2.45f, 5.5f, 5.75f);
	b.box(-8.0f, -5.8f, -2.45f, 2.45f, 5.5f, 5.75f);
	b.box(2.6f, 7.9f, -2.45f, 2.45f, 5.5f, 5.7f);
	b.box(-5.6f, -0.9f, -2.45f, 2.45f, 5.5f, 5.7f);
	const Tint red = { 0.55f, 0.07f, 0.06f, 0.35f }, green = { 0.33f, 0.40f, 0.12f, 0.4f };
	for (int kind = 0; kind < 3; ++kind)
	{
		std::vector<V3> places;
		for (int i = 0; i < 33; ++i)
		{
			const int field = i < 18 ? 0 : 1, n = i - field * 18, rows = 3, along = field ? 5 : 6;
			if (i % 3 != kind)
				continue;
			places.push_back({ (field ? -5.4f : 2.8f) + 0.92f * (static_cast<float>(n % along) + 0.5f * static_cast<float>(n / along % 2)), -1.75f + 1.72f * static_cast<float>(n / along % rows) + 0.4f * (chance(3, i) - 0.5f), 5.4f + 0.25f * chance(5, i) });
		}
		at(b, places);
		b.tint = kind == 2 ? green : toned(red, kind ? 1.15f : 0.85f);
		knob(b, places[0], 0.95f, 1.0f);
	}
	std::vector<V3> eggs;
	for (int i = 0; i < 15; ++i)
		eggs.push_back({ (i < 9 ? -0.05f + 0.9f * static_cast<float>(i % 3) : -7.4f + 1.0f * static_cast<float>(i % 2)), -1.7f + 1.7f * static_cast<float>(i < 9 ? i / 3 : (i - 9) / 2), 5.7f });
	at(b, eggs);
	b.tint = { 0.86f, 0.84f, 0.80f, 0.4f };
	knob(b, eggs[0], 0.48f, 0.65f, 6);
	b.use(wood);
}
// Half full of corn, half a lid on it.
void grainBin(Builder &b)
{
	prop(b, 0.12f);
	const Tint plum = { 0.30f, 0.17f, 0.215f, 0.6f, 0.1f, Plaster, 0.20f, 0.18f, 0.27f };
	b.tint = plum;
	b.box(-3.35f, 3.35f, -3.35f, 3.35f, 0.0f, 4.75f);
	b.tint = toned(plum, 0.75f);
	b.frame(-3.5f, 3.5f, -3.5f, 3.5f, 4.45f, 0.35f, 0.42f);
	b.frame(-3.5f, 3.5f, -3.5f, 3.5f, 0.0f, 0.3f, 0.4f);
	const Tint band = { 0.20f, 0.19f, 0.28f, 0.5f, 0.2f };
	for (float side : { -1.0f, 1.0f })
	{
		b.use(band);
		repeat(b, kFore * 3.9f, 2);
		b.plaque({ -1.95f, side * 3.35f, 2.4f }, side > 0.0f ? kOnLeft : kFore, kUp, 0.7f, 4.4f, 0.14f);
		repeat(b, kLeft * 3.9f, 2);
		b.plaque({ side * 3.35f, -1.95f, 2.4f }, side > 0.0f ? kOnFront : kOnBack, kUp, 0.7f, 4.4f, 0.14f);
	}
	b.use(toned(plum, 1.15f));
	b.box(-3.2f, -0.1f, -3.2f, 3.2f, 4.7f, 4.95f);
	b.tint = band;
	b.box(-2.0f, -1.4f, -3.2f, 3.2f, 4.95f, 5.05f);
	b.tint = { 0.80f, 0.53f, 0.07f, 0.8f, 0.0f, Cloth, 0.46f, 0.26f, 0.03f, 0.02f }; // the corn
	auto ring = [](float in, float z) { return Ring{ { -0.05f + in, -3.15f + in, z }, { 3.15f - in, -3.15f + in, z }, { 3.15f - in, 3.15f - in, z }, { -0.05f + in, 3.15f - in, z } }; };
	b.block({ ring(0.0f, 4.7f), ring(1.0f, 5.0f) });
	for (int k = 0; k < 2; ++k)
	{
		std::vector<V3> places;
		for (int i = k; i < 12; i += 2)
			places.push_back({ 0.45f + 2.3f * chance(9, i), -2.7f + 5.4f * chance(10, i), 4.8f + 0.12f * chance(7, i) });
		at(b, places);
		b.tint = k ? Tint{ 0.86f, 0.60f, 0.10f, 0.7f } : Tint{ 0.56f, 0.32f, 0.03f, 0.8f };
		knob(b, places[0], 0.42f, 0.36f, 4);
	}
	b.use(plum);
}
const Tint kPaleCrate = { 0.72f, 0.61f, 0.36f, 0.88f, 0.0f, Wood }, kPly = { 0.66f, 0.47f, 0.255f, 0.85f, 0.0f, Wood };
// Two of them crossed with battens, one across the other, on a pallet.
void cratesOnPallet(Builder &b)
{
	prop(b, 0.11f);
	const Tint pallet = { 0.17f, 0.115f, 0.075f, 0.95f, 0.0f, Wood };
	b.tint = pallet;
	repeat(b, kFore * 1.47f, 6);
	b.box(-4.3f, -3.05f, -4.4f, 4.4f, 0.65f, 0.95f);
	repeat(b, kLeft * 3.7f, 3);
	b.box(-4.35f, 4.35f, -4.3f, -3.1f, 0.0f, 0.65f);
	b.use(pallet);
	const struct { V3 at; float w, h, turn; } boxes[2] = { { { 0.0f, 0.0f, 0.95f }, 6.2f, 4.2f, 0.0f }, { { 0.2f, -0.2f, 5.3f }, 5.0f, 2.45f, 27.0f } };
	for (const auto &c : boxes)
	{
		crate(b, c.at, c.w, c.w, c.h, c.turn, kPaleCrate);
		b.aim(c.at, 0.0f, c.turn);
		b.tint = toned(kPaleCrate, 1.12f);
		const float s = c.w * 0.5f - 0.35f;
		lying(b, c.at + kUp * (c.h + 0.08f), 0.0f, c.turn + 45.0f, 0.0f, s * 2.75f, 0.55f, 0.18f);
		lying(b, c.at + kUp * (c.h + 0.12f), 0.0f, c.turn - 45.0f, 0.0f, s * 2.75f, 0.55f, 0.18f);
	}
	b.use(kPaleCrate);
}
// The band's or the army's own kind: black boards in bright edges, clasps in front (to +y, or to -y).
void flightCase(Builder &b, V3 at, float w, float d, float h, float turn, float front)
{
	const Tint black = { 0.05f, 0.05f, 0.055f, 0.55f, 0.0f, Smooth }, edge = { 0.72f, 0.72f, 0.70f, 0.3f, 0.6f };
	b.aim(at, 0.0f, turn);
	b.use(black);
	b.box(-w * 0.5f + 0.06f, w * 0.5f - 0.06f, -d * 0.5f + 0.06f, d * 0.5f - 0.06f, 0.05f, h - 0.06f);
	b.tint = edge;
	const float e = 0.32f;
	b.frame(-w * 0.5f, w * 0.5f, -d * 0.5f, d * 0.5f, 0.0f, e, e);
	b.frame(-w * 0.5f, w * 0.5f, -d * 0.5f, d * 0.5f, h - e, e, e);
	for (float x : { -w * 0.5f, w * 0.5f - e })
		for (float y : { -d * 0.5f, d * 0.5f - e })
			b.box(x, x + e, y, y + e, e, h - e);
	const V3 right = front > 0.0f ? kOnLeft : kFore;
	const float y = front * (d * 0.5f - 0.05f);
	b.plaque({ w * 0.28f, y, h * 0.5f }, right, kUp, 0.2f, h - 0.6f, 0.08f);
	repeat(b, kUp * (h * 0.42f), 2);
	b.plaque({ w * 0.28f, y, h * 0.3f }, right, kUp, 0.62f, 0.62f, 0.2f, 0.05f);
	b.use(toned(edge, 0.8f));
	b.plaque({ -w * 0.12f, y, h * 0.55f }, right, kUp, w * 0.26f, h * 0.17f, 0.1f, 0.03f);
	b.tint = black;
	b.plaque({ -w * 0.12f, y + front * 0.1f, h * 0.55f }, right, kUp, w * 0.17f, h * 0.08f, 0.03f);
	b.level();
}
void plyCrate(Builder &b, V3 at, float w, float d, float h, float turn, float label)
{
	const Tint red = { 0.62f, 0.09f, 0.05f, 0.6f }, ink = { 0.09f, 0.075f, 0.06f, 0.7f };
	crate(b, at, w, d, h, turn, kPly);
	b.aim(at, 0.0f, turn);
	b.tint = red;
	b.stencil({ 0.0f, 0.0f, h + 0.05f }, kAft, kRight, h * 0.19f, "UP 88");
	b.stencil({ w * 0.5f + 0.05f, d * 0.05f, h * 0.36f }, kOnFront, kUp, h * 0.2f, "PULL");
	b.tint = ink;
	b.stencil({ 0.0f, -d * 0.32f, h + 0.05f }, kAft, kRight, h * 0.13f, "HULL 05");
	b.stencil({ w * 0.5f + 0.05f, 0.0f, h * 0.74f }, kOnFront, kUp, h * 0.13f, "HULL 05");
	b.stencil({ 0.0f, -d * 0.5f - 0.05f, h * 0.4f }, kFore, kUp, h * 0.2f, "UP");
	for (float side : { 1.0f, -1.0f })
	{
		const V3 right = side > 0.0f ? kOnLeft : kFore, p = { label * w * -0.22f, side * (d * 0.5f + 0.02f), h * 0.66f };
		b.tint = { 0.86f, 0.86f, 0.84f, 0.5f };
		b.plaque(p, right, kUp, h * 0.24f, h * 0.36f, 0.05f);
		b.tint = red;
		b.plaque(p + V3{ 0.0f, side * 0.05f, h * 0.09f }, right, kUp, h * 0.24f, h * 0.18f, 0.03f);
	}
	b.level();
}
void shippedCrates(Builder &b)
{
	prop(b, 0.13f);
	const bool hit = isHit(b);
	if (hit)
		b.ruin = 0.0f;
	plyCrate(b, { -2.65f, 1.5f, 0.0f }, 7.0f, 7.0f, 7.0f, hit ? 9.0f : 0.0f, 1.0f);
	flightCase(b, hit ? V3{ 4.6f, 2.4f, 0.0f } : V3{ 3.6f, 1.55f, 0.0f }, 5.1f, 5.0f, 5.5f, hit ? -14.0f : 0.0f, 1.0f);
	if (hit)
		b.fit = [](V3 p) { const V3 o = p - V3{ 3.6f, 1.55f, 5.5f }; return V3{ 3.7f, -4.6f, 0.75f } + V3{ o.x, o.y * 0.62f - o.z * 0.78f, o.y * 0.78f + o.z * 0.62f } + V3{ 0.0f, 0.0f, 1.0f }; };
	plyCrate(b, { 3.6f, 1.55f, 5.5f }, 3.4f, 3.4f, 3.2f, 0.0f, -1.0f);
	b.fit = nullptr;
	flightCase(b, hit ? V3{ -3.4f, -4.6f, 0.0f } : V3{ -1.7f, -3.55f, 0.0f }, 3.2f, 3.1f, 4.0f, hit ? 21.0f : 0.0f, -1.0f);
	b.use(kPly);
	charred(b, 0.75f);
}

void yellowBarrel(Builder &b)
{
	prop(b, 0.075f);
	battered(b, 0.05f, 0.09f, 0.08f);
	const Tint staves = { 0.56f, 0.44f, 0.16f, 0.85f, 0.0f, Wood };
	cask(b, {}, { 0.0f, 0.0f, 9.0f }, 2.65f, 3.3f, staves, kHoop, { 0.05f, 0.34f, 0.62f, 0.94f }, 0.95f);
	b.tint = { 0.52f, 0.52f, 0.51f, 0.35f, 0.7f };
	for (float z : { 3.4f, 5.95f }) // a bright line on each
	{
		const float r = 2.65f + 0.65f * (1.0f - (z / 4.5f - 1.0f) * (z / 4.5f - 1.0f)) + 0.2f;
		b.turned({ 0.0f, 0.0f, z - 0.13f }, { 0.0f, 0.0f, z + 0.13f }, { { 0.0f, r }, { 1.0f, r } }, 12, false);
	}
	b.use(staves);
	charred(b, 0.6f);
}
void wineBarrel(Builder &b)
{
	prop(b, 0.08f);
	const Tint staves = { 0.285f, 0.175f, 0.145f, 0.85f, 0.0f, Wood }, hoop = { 0.52f, 0.43f, 0.42f, 0.5f, 0.3f };
	const V3 m = { 0.45f, 0.1f, 0.0f };
	{
		const When whole(b, !isHit(b));
		cask(b, m, m + kUp * 10.7f, 2.95f, 4.1f, staves, hoop, { 0.14f, 0.42f, 0.7f }, 0.75f);
	}
	// Burst: its foot stands, the staves lie about.
	const When burst(b, isHit(b), true);
	b.tint = staves;
	b.turned(m, m + kUp * 2.4f, { { 0.0f, 0.0f }, { 0.0f, 3.0f }, { 1.0f, 3.5f }, { 1.0f, 3.25f }, { 0.12f, 2.8f }, { 0.12f, 0.0f } }, 10, false);
	b.tint = hoop;
	b.turned(m + kUp * 1.2f, m + kUp * 1.9f, { { 0.0f, 3.32f }, { 1.0f, 3.47f } }, 10, false);
	for (int k = 0; k < 3; ++k)
	{
		std::vector<V3> places;
		for (int i = 0; i < 3; ++i)
		{
			const float a = 6.2832f * (static_cast<float>(i * 3 + k) / 9.0f + 0.05f), r = 4.4f + 2.0f * chance(19, i * 3 + k);
			places.push_back({ -0.9f + r * std::cos(a), r * std::sin(a), 0.35f });
		}
		at(b, places);
		b.tint = toned(staves, 0.8f + 0.25f * static_cast<float>(k));
		lying(b, places[0], 6.0f, 25.0f + 64.0f * static_cast<float>(k), 0.0f, 4.4f, 1.5f, 0.35f);
	}
	const V3 stave = m + V3{ -2.6f, -1.9f, 2.4f }; // one still up
	b.use(staves);
	b.aim(stave, 82.0f, 216.0f);
	b.box(-0.4f, 1.6f, -0.8f, 0.8f, -0.15f, 0.2f);
	b.level();
	charred(b, 0.8f);
}

// Corn stalks set up in a sheaf.
void sheaf(Builder &b)
{
	prop(b, 0.09f);
	battered(b, 0.03f, 0.02f, 0.05f);
	const bool hit = isHit(b);
	const V3 m = { 1.0f, 0.25f, 0.0f };
	const Tint stalk = { 0.62f, 0.535f, 0.14f, 0.95f, 0.0f, Wood };
	const int n = 14;
	auto ring = [&](float z, float r, float deep) {
		Ring o;
		for (int i = 0; i < n; ++i)
		{
			const float a = 6.2831853f * static_cast<float>(i) / static_cast<float>(n), q = r * ((i & 1) ? 1.0f - deep : 1.0f) * (0.94f + 0.12f * chance(23, i));
			o.push_back(m + V3{ q * std::cos(a), q * std::sin(a), z });
		}
		return o;
	};
	b.tint = stalk;
	const float w = hit ? 1.2f : 1.0f;
	b.block({ ring(0.0f, 2.9f * w, 0.1f), ring(3.4f, 4.1f * w, 0.14f), ring(8.5f, 2.7f * w, 0.2f), ring(13.4f, 1.15f, 0.2f), ring(16.0f, 1.9f, 0.35f) });
	b.tint = { 0.40f, 0.27f, 0.08f, 0.95f };
	b.turned(m + kUp * 13.0f, m + kUp * 13.9f, { { 0.0f, 1.4f }, { 1.0f, 1.4f } }, 8, false);
	for (int i = 0; i < 9; ++i) // the leaves and ears above the string
	{
		const float a = 6.2831853f * static_cast<float>(i) / 9.0f + 0.3f, out = 1.0f + 1.7f * chance(27, i), top = 17.6f + 2.9f * chance(29, i), droop = i % 3 == 0 ? 2.2f : 0.0f;
		const V3 d = { std::cos(a), std::sin(a), 0.0f }, s = cross(kUp, d) * 0.42f, foot = m + d * 0.9f + kUp * 14.6f, mid = m + d * (0.9f + out * 0.6f) + kUp * (top - 0.6f), tip = m + d * (1.2f + out) + kUp * (top - droop);
		b.tint = i % 3 == 0 ? kStrawDark : i % 3 == 1 ? kStrawLight : kStraw;
		auto cut = [&](V3 p, float k) { return Ring{ p - s * k, p + s * k, p + s * k + d * 0.14f, p - s * k + d * 0.14f }; };
		b.block({ cut(foot, 1.0f), cut(mid, 1.1f), cut(tip, 0.15f) });
	}
	for (int i = 0; i < 12; ++i) // straws, darker and lighter, down its sides
	{
		const float a = 6.2831853f * (static_cast<float>(i) + 0.25f) / 12.0f;
		const V3 d = { std::cos(a), std::sin(a), 0.0f }, s = cross(kUp, d) * 0.16f, low = m + d * (4.0f * w) + kUp * (1.8f + 1.8f * chance(31, i)), high = m + d * (2.75f * w) + kUp * 9.0f;
		b.tint = i & 1 ? kStrawDark : kStrawLight;
		++b.shape;
		b.face({ low - s, low + s, high + s, high - s });
	}
	b.use(stalk);
	charred(b, 0.55f);
}
// A net stretched over a face: so many meshes along it and up it, so that it goes on over the next.
void netOver(Builder &b, const Ring &q, int along, int up) { b.wire(q, static_cast<float>(along) / 16.0f, 0.03125f + static_cast<float>(up) / 16.0f, 0.03125f); }
// Goods under a net, tied down.
void nettedGoods(Builder &b)
{
	prop(b, 0.11f);
	const bool hit = isHit(b);
	const Tint sheet = { 0.075f, 0.10f, 0.07f, 0.95f };
	const int n = 8;
	auto ring = [&](float r, float z, int seed) {
		Ring o;
		for (int i = 0; i < n; ++i)
		{
			const float a = 6.2831853f * (static_cast<float>(i) + 0.5f) / static_cast<float>(n), q = r * (0.9f + 0.1f * chance(seed, i)) * (hit ? 1.12f : 1.0f);
			o.push_back({ q * std::cos(a), q * std::sin(a), (hit ? 0.62f : 1.0f) * z * (1.0f + (seed > 40 ? 0.22f * (chance(seed + 1, i) - 0.5f) : 0.0f)) });
		}
		return o;
	};
	const std::vector<Ring> hump = { ring(10.4f, 0.3f, 40), ring(9.7f, 3.2f, 42), ring(6.4f, 7.2f, 44), ring(1.8f, 8.7f, 46) };
	b.tint = sheet;
	b.block(hump, false, true);
	const Dyed dyed(b, { 0.92f, 0.92f, 0.68f });
	for (size_t r = 0; r + 1 < hump.size(); ++r)
		for (int i = 0; i < n; ++i)
		{
			const size_t j = static_cast<size_t>((i + 1) % n), k = static_cast<size_t>(i);
			Ring q = { hump[r][k], hump[r][j], hump[r + 1][j], hump[r + 1][k] };
			const V3 out = unit(cross(q[1] - q[0], q[3] - q[0])) * 0.16f;
			for (V3 &p : q)
				p = p + out;
			netOver(b, q, r < 2 ? 5 : 3, r < 1 ? 2 : 3);
		}
	b.tint = kHoop;
	const Ring &foot = hump[0];
	at(b, { foot[0], foot[2], foot[4], foot[6] });
	b.turned(foot[0] - kUp * 0.3f, foot[0] + kUp * 1.1f, { { 0.0f, 0.2f }, { 1.0f, 0.2f } }, 5);
	b.use(sheet);
	charred(b, 0.6f);
}
// One laid out on the ground, pegged at its corners.
void ropeNet(Builder &b)
{
	prop(b, 0.10f);
	const V3 c[4] = { { -8.6f, -7.7f, 0.0f }, { 12.3f, -6.6f, 0.0f }, { 9.6f, 10.4f, 0.0f }, { -8.4f, 9.4f, 0.0f } };
	const Tint olive = { 0.27f, 0.24f, 0.13f, 0.95f };
	const int n = 5;
	auto point = [&](int i, int k) {
		const float s = static_cast<float>(i) / static_cast<float>(n), t = static_cast<float>(k) / static_cast<float>(n);
		V3 p = mix3(mix3(c[0], c[1], s), mix3(c[3], c[2], s), t);
		p.z = 0.3f + 0.9f * chance(33, i * 7 + k) * (i > 0 && k > 0 && i < n && k < n ? 1.0f : 0.25f);
		return p;
	};
	static const char *const torn[5] = { "XXXXX", "X..XX", "XXX.X", "X...X", "XX.XX" };
	const Dyed dyed(b, { 0.80f, 0.74f, 0.42f });
	for (int i = 0; i < n; ++i)
		for (int k = 0; k < n; ++k)
			if (!isHit(b) || torn[k][i] == 'X')
				netOver(b, { point(i, k), point(i + 1, k), point(i + 1, k + 1), point(i, k + 1) }, 3, 3);
	b.tint = olive;
	for (int e = 0; e < 4; ++e) // the rope round it
		bar(b, c[e] + kUp * 0.35f, c[(e + 1) % 4] + kUp * 0.35f, 0.17f);
	b.tint = kHoop;
	at(b, { c[0], c[1], c[2], c[3] });
	b.turned(c[0] - kUp * 0.3f, c[0] + V3{ 0.3f, 0.2f, 1.6f }, { { 0.0f, 0.2f }, { 0.85f, 0.18f }, { 0.86f, 0.36f }, { 1.0f, 0.3f } }, 5);
	b.use(olive);
	charred(b, 0.7f);
}
// Loose stones: a cone of them, some lying free.
void gravelHeap(Builder &b, V3 at0, float rx, float ry, float h, Tint stone, int seed)
{
	const int n = 11;
	auto ring = [&](float k, float z, int s) { Ring o; for (int i = 0; i < n; ++i) { const float a = 6.2831853f * static_cast<float>(i) / static_cast<float>(n), q = k * (0.85f + 0.3f * chance(seed + s, i)); o.push_back(at0 + V3{ rx * q * std::cos(a), ry * q * std::sin(a), z * (0.85f + 0.3f * chance(seed + s + 1, i)) }); } return o; };
	b.tint = stone;
	b.block({ ring(1.0f, 0.05f, 0), ring(0.72f, h * 0.45f, 2), ring(0.36f, h * 0.82f, 4), ring(0.08f, h, 6) });
	for (int k = 0; k < 4; ++k)
	{
		std::vector<V3> places;
		for (int i = 0; i < 9; ++i)
		{
			const float a = 6.2831853f * chance(seed + 9, i * 4 + k), q = 0.12f + 0.92f * chance(seed + 11, i * 4 + k);
			places.push_back(at0 + V3{ rx * q * std::cos(a), ry * q * std::sin(a), h * std::max(1.0f - q * 0.96f, 0.0f) + 0.1f });
		}
		::GeneralsX::Graphics::FamModel::at(b, places);
		b.tint = plainly(stone, 0.62f + 0.38f * static_cast<float>(k));
		knob(b, places[0], 0.55f + 0.16f * static_cast<float>(k), 0.62f, 4);
	}
	b.use(stone);
}

// ---- What farms and camps have standing about ----

// A cart with two wheels of solid wood; it rests on its shafts.
void handCart(Builder &b)
{
	prop(b, 0.09f);
	const Tint deck = { 0.42f, 0.29f, 0.19f, 0.9f, 0.0f, Wood }, shaft = { 0.50f, 0.36f, 0.24f, 0.9f, 0.0f, Wood }, teal = { 0.13f, 0.24f, 0.26f, 0.5f, 0.3f }, dark = { 0.20f, 0.165f, 0.12f, 0.92f, 0.0f, Wood }, rail = { 0.17f, 0.10f, 0.07f, 0.8f, 0.2f };
	const V3 hub = { 0.0f, 0.0f, 2.45f };
	const float down = -7.5f;
	b.aim(hub, down);
	b.tint = deck;
	repeat(b, kLeft * 1.66f, 5);
	b.box(-6.2f, 8.8f, -4.1f, -2.5f, -0.18f, 0.18f);
	b.stamps = { { b.part }, { b.part, {}, true } };
	b.tint = shaft;
	b.box(-5.6f, 15.8f, 1.5f, 2.0f, -0.65f, -0.18f);
	b.use(teal);
	b.box(14.2f, 15.1f, -1.6f, 1.6f, -0.35f, -0.1f);
	b.tint = kOldIron;
	b.rod({ 0.0f, -4.9f, 0.0f }, { 0.0f, 4.9f, 0.0f }, 0.22f, 5);
	b.tint = dark; // what it carries
	b.box(-1.9f, 1.6f, -2.9f, 1.0f, 0.18f, 3.0f, 0.1f);
	b.box(1.8f, 4.3f, -2.6f, 1.4f, 0.18f, 2.4f, 0.1f);
	b.tint = toned(dark, 0.6f);
	repeat(b, kFore * 2.4f, 2);
	b.box(-1.65f, -1.25f, -2.95f, 1.05f, 0.18f, 3.06f);
	b.use(dark);
	const Tint hay = { 0.76f, 0.67f, 0.34f, 0.95f, 0.0f, Cloth, 0.58f, 0.49f, 0.20f, 0.013f };
	b.tint = hay;
	b.plate({ { -6.0f, -3.2f }, { -2.4f, -3.2f }, { -2.4f, 3.2f }, { -6.0f, 3.2f } }, 0.18f, 3.0f, 0.0f, 0.5f);
	auto p = [&](float x, float y, float z) { return V3{ x, y, z }; };
	straws(b, { p(-5.5f, -2.7f, 3.0f), p(-2.9f, -2.7f, 3.0f), p(-2.9f, 2.7f, 3.0f), p(-5.5f, 2.7f, 3.0f) }, 10, 3, 1.8f);
	b.use(rail);
	b.stamps.push_back({ b.part, {}, true });
	const float h = 3.4f;
	for (float x : { -6.0f, -2.6f, 0.8f, 4.4f })
		b.box(x - 0.13f, x + 0.13f, 3.8f, 4.06f, 0.18f, h);
	b.box(-6.1f, 4.6f, 3.8f, 4.06f, h, h + 0.22f);
	b.use(rail);
	b.box(-6.13f, -5.87f, -4.06f, 4.06f, h, h + 0.22f);
	repeat(b, kLeft * 2.7f, 2);
	b.box(-6.1f, -5.9f, -1.45f, -1.25f, 0.18f, h);
	b.level();
	const Tint wheel = { 0.40f, 0.30f, 0.21f, 0.9f, 0.0f, Wood };
	b.use(wheel, true);
	const V3 w = hub + kLeft * 4.35f;
	b.turned(w, w + kLeft * 0.45f, { { 0.0f, 0.0f }, { 0.0f, 2.35f }, { 1.0f, 2.35f }, { 1.0f, 0.0f } }, 12, false);
	b.tint = teal;
	b.turned(w - kLeft * 0.08f, w + kLeft * 0.52f, { { 0.0f, 2.3f }, { 0.0f, 2.7f }, { 1.0f, 2.7f }, { 1.0f, 2.3f } }, 12, false);
	b.tint = kOldIron;
	b.turned(w + kLeft * 0.4f, w + kLeft * 0.75f, { { 0.0f, 0.55f }, { 1.0f, 0.42f } }, 6);
	b.box(-2.2f, 2.2f, 4.78f, 4.88f, 2.2f, 2.7f);
	b.use(wheel);
}
// Two bollards on a plate, to tie ships to.
void bollards(Builder &b)
{
	prop(b, 0.12f);
	b.tint = kRustIron;
	b.box(-6.9f, 6.7f, -1.8f, 1.8f, 0.0f, 0.55f, 0.1f);
	const bool hit = isHit(b);
	for (float side : { 1.0f, -1.0f })
	{
		const bool fell = hit && side < 0.0f;
		const V3 low = fell ? V3{ -2.4f, 0.5f, 1.9f } : V3{ side * 2.6f, 0.0f, 0.5f }, high = fell ? V3{ -6.2f, -0.7f, 2.0f } : V3{ side * 4.6f, 0.0f, 5.0f };
		b.tint = kRustIron;
		b.turned(low, high, { { 0.0f, 1.55f }, { 0.12f, 1.3f }, { 0.74f, 1.55f }, { 0.8f, 2.0f }, { 0.94f, 2.0f }, { 1.0f, 1.8f } }, 10);
		b.tint = toned(kRustIron, 1.35f); // rubbed bright by ropes
		b.turned(low, high, { { 0.3f, 1.42f }, { 0.62f, 1.56f } }, 10, false);
	}
	b.tint = { 0.22f, 0.15f, 0.12f, 0.7f, 0.4f };
	at(b, { { -6.1f, 1.2f, 0.55f }, { -6.1f, -1.2f, 0.55f }, { 5.9f, 1.2f, 0.55f }, { 5.9f, -1.2f, 0.55f }, { 0.0f, 1.2f, 0.55f }, { 0.0f, -1.2f, 0.55f } });
	b.turned({ -6.1f, 1.2f, 0.5f }, { -6.1f, 1.2f, 0.85f }, { { 0.0f, 0.36f }, { 1.0f, 0.3f } }, 6);
	b.use(kRustIron);
	charred(b, 0.65f);
}
void girder(Builder &b, V3 from, float left, float up, float length, Tint iron)
{
	b.aim(from, up, left);
	b.tint = iron;
	const float w = 0.85f, h = 1.5f, t = 0.24f, s = 0.12f;
	b.beam({ { -w, 0.0f }, { w, 0.0f }, { w, t }, { s, t }, { s, h - t }, { w, h - t }, { w, h }, { -w, h }, { -w, h - t }, { -s, h - t }, { -s, t }, { -w, t } }, 0.0f, length);
	b.level();
}
// Gravel, timber and girders for a building that is not there yet.
void buildersPile(Builder &b)
{
	prop(b, 0.10f);
	const bool hit = isHit(b);
	const Tint iron = { 0.36f, 0.185f, 0.115f, 0.8f, 0.1f, Plaster };
	gravelHeap(b, { 9.3f, -15.4f, 0.0f }, 7.0f, 7.4f, 3.7f, { 0.40f, 0.40f, 0.41f, 0.95f, 0.0f, Cloth, 0.17f, 0.17f, 0.18f, 0.02f }, 51);
	b.stamps = { { b.part }, { b.part, hit ? V3{ -2.0f, -7.0f, 0.3f } : V3{ 0.4f, 0.4f, 1.55f } } };
	girder(b, { -5.5f, 19.0f, 0.0f }, hit ? -24.0f : -37.7f, hit ? 2.0f : 0.0f, 26.0f, iron);
	b.stamps = { { b.part }, { b.part, hit ? V3{ 1.5f, 4.0f, 2.4f } : V3{ -0.3f, 0.2f, 1.55f } } };
	girder(b, { -5.0f, 16.0f, hit ? 1.6f : 0.0f }, hit ? -84.0f : -57.0f, hit ? -1.0f : 0.0f, 25.4f, toned(iron, 0.85f));
	const V3 m = { -8.1f, -3.9f, 0.0f };
	const float turn = 64.0f;
	for (int k = 0; k < 2; ++k)
	{
		b.aim(m, 0.0f, turn);
		b.stamps.clear();
		for (int layer = k * 3; layer < 3 + k; ++layer) // (the uppermost by itself: nothing darkens it)
			for (int i = 0; i < 4; ++i)
				b.stamps.push_back({ b.part, b.turnedTo({ (layer & 1) ? 0.25f : 0.0f, 1.62f * static_cast<float>(i), 1.06f * static_cast<float>(layer - k * 3) }) });
		b.tint = toned(kPaleCrate, k ? 1.12f : 1.28f);
		b.box(-7.0f, 7.0f, -3.22f, -1.68f, 3.18f * static_cast<float>(k), 3.18f * static_cast<float>(k) + 0.96f);
	}
	b.level();
	b.use(toned(kPaleCrate, 1.1f));
	lying(b, hit ? V3{ 0.4f, -8.8f, 1.2f } : V3{ -2.7f, -8.0f, 2.7f }, hit ? -8.0f : -22.0f, -47.0f, 0.0f, 11.0f, 1.2f, 0.4f);
	b.use(iron);
	charred(b, 0.75f);
}
// Three trunks between four posts, standing zigzag.
void trunkFence(Builder &b)
{
	prop(b, 0.11f);
	const bool hit = isHit(b);
	const Tint post = toned(kGreyLog, 0.85f);
	const V3 low1 = { -3.5f, 18.6f, 0.0f }, tall1 = { 15.8f, 7.6f, 0.0f }, tall2 = { -7.3f, 1.0f, 0.0f }, low2 = { 3.6f, -18.6f, 0.0f };
	auto stands = [&](V3 p, float h, float lean) {
		b.tint = post;
		spar(b, p, p + V3{ lean, lean * 0.6f, h }, 1.5f, 1.5f);
	};
	stands(low1, hit ? 4.6f : 7.2f, 0.0f);
	stands(low2, 7.6f, hit ? 0.6f : 0.0f);
	stands(tall1, 14.0f, hit ? 1.4f : 0.0f);
	stands(tall2, 14.0f, hit ? -0.5f : 0.0f);
	const float z = hit ? 5.2f : 7.9f;
	trunk(b, low1 + V3{ -0.9f, 1.0f, z }, tall1 + V3{ 1.0f, 0.0f, hit ? 8.8f : 7.6f }, 0.72f, 0.6f);
	trunk(b, tall1 + V3{ -0.3f, -0.8f, hit ? 11.0f : 10.4f }, tall2 + V3{ 0.4f, 0.9f, hit ? 2.4f : 8.6f }, 0.7f, 0.62f);
	trunk(b, tall2 + V3{ 0.6f, 0.4f, 10.6f }, low2 + V3{ 0.3f, -1.6f, 8.2f }, 0.72f, 0.6f);
	b.tint = kRope;
	b.turned(tall1 + V3{ 0.0f, 0.0f, 9.0f }, tall1 + V3{ 0.0f, 0.0f, 9.8f }, { { 0.0f, 1.25f }, { 1.0f, 1.25f } }, 6, false);
	b.turned(tall2 + V3{ 0.0f, 0.0f, 9.0f }, tall2 + V3{ 0.0f, 0.0f, 9.8f }, { { 0.0f, 1.25f }, { 1.0f, 1.25f } }, 6, false);
	b.use(post);
	charred(b, 0.45f);
}
// A tree trunk lying over two trestles.
void sawHorse(Builder &b)
{
	prop(b, 0.12f);
	const bool hit = isHit(b);
	const Tint pale = { 0.50f, 0.47f, 0.43f, 0.9f, 0.0f, Wood };
	trunk(b, { 10.2f, 0.0f, hit ? 0.9f : 6.4f }, { -10.2f, 0.0f, 6.6f }, 0.85f, 0.75f, pale, 8);
	for (float x : { 5.6f, -6.4f })
	{
		const bool fell = hit && x > 0.0f;
		const V3 top = { x, 0.0f, fell ? 0.8f : 7.2f };
		trunk(b, top + V3{ fell ? -6.0f : 0.4f, fell ? 3.2f : -1.0f, fell ? 0.0f : 0.5f }, { x - 0.5f, 8.4f, fell ? 0.5f : 0.1f }, 0.42f, 0.5f, toned(pale, 0.9f), 5);
		trunk(b, top + V3{ -0.3f, 1.0f, fell ? 0.2f : 0.5f }, { x + (fell ? 5.0f : 0.8f), -8.4f, fell ? 0.6f : 0.1f }, 0.42f, 0.5f, toned(pale, 0.85f), 5);
	}
	b.use(pale);
	charred(b, 0.45f);
}
// A tower of bamboo poles with a floor on each of three heights.
void bambooTower(Builder &b)
{
	prop(b, 0.10f);
	if (isHit(b))
		b.fit = [](V3 p) { const float t = p.z / 34.0f; return V3{ p.x + 1.4f * std::sin(t * 4.0f) - (p.x > 4.0f && p.y < -4.0f && p.z < 8.0f ? -0.25f * (8.0f - p.z) : 0.0f), p.y - 1.6f * t * t * (p.y > 0.0f ? 1.0f : 1.3f), p.z }; };
	const float x = 5.7f, y = 7.0f;
	at(b, { { x, y, 0.0f }, { -x, y, 0.0f }, { x, -y, 0.0f }, { -x, -y, 0.0f } });
	b.tint = kBamboo;
	b.turned({ x, y, 0.0f }, { x, y, 34.4f }, { { 0.0f, 0.42f }, { 0.35f, 0.38f }, { 0.7f, 0.34f }, { 1.0f, 0.3f } }, 6);
	b.stamps.clear();
	for (float px : { 0.0f, -2.0f * x })
		for (float py : { 0.0f, -2.0f * y })
			for (int i = 0; i < 6; ++i)
				b.stamps.push_back({ b.part, { px, py, 5.6f * static_cast<float>(i) } });
	b.tint = kBambooRing;
	b.turned({ x, y, 3.0f }, { x, y, 3.35f }, { { 0.0f, 0.5f }, { 1.0f, 0.5f } }, 6, false);
	const Tint plank = { 0.68f, 0.60f, 0.39f, 0.88f, 0.0f, Wood };
	for (int k = 0; k < 3; ++k)
	{
		b.tint = toned(k == 1 ? Tint{ 0.50f, 0.38f, 0.24f, 0.88f, 0.0f, Wood } : plank, k == 2 ? 0.82f : 1.0f);
		b.stamps.clear();
		for (float z : { 0.0f, 9.7f, 19.4f })
			for (int i = 0; i < 3; ++i)
				if (!(isHit(b) && k == 1 && i == 1 && z > 5.0f))
					b.stamps.push_back({ b.part, { 0.0f, 5.05f * static_cast<float>(i), z } });
		const float y0 = -7.6f + 1.68f * static_cast<float>(k);
		b.box(-6.3f + 0.2f * static_cast<float>(k), 6.3f, y0, y0 + 1.6f, 8.6f, 9.0f);
	}
	b.tint = toned(kBamboo, 0.9f);
	repeat(b, kUp * 9.7f, 3);
	const size_t three = b.stamps.size();
	for (size_t i = 0; i < three; ++i)
		b.stamps.push_back({ b.part, b.stamps[i].move, true, kFore });
	bar(b, { 5.7f, -7.6f, 8.3f }, { 5.7f, 7.6f, 8.3f }, 0.32f);
	b.use(toned(kBamboo, 0.85f)); // to climb up by: one side below, the other above
	repeat(b, kUp * 1.9f, 3);
	bar(b, { -6.0f, -7.0f, 2.4f }, { 6.0f, -7.0f, 2.4f }, 0.24f);
	bar(b, { 5.7f, -7.4f, 12.0f }, { 5.7f, 7.4f, 12.0f }, 0.24f);
	bar(b, { -6.0f, 7.0f, 21.4f }, { 6.0f, 7.0f, 21.4f }, 0.24f);
	b.use(kBamboo);
	charred(b, 0.6f);
}

// Washing on a line. Every piece hangs on its own joint and swings.
void washing(Builder &b)
{
	b.metre = 0.09f;
	b.on("CYLINDER02", "CYLINDER02");
	b.tint = { 0.56f, 0.38f, 0.22f, 0.85f, 0.0f, Wood };
	at(b, { { 35.0f, 0.0f, 0.0f }, { -35.0f, 0.0f, 0.0f } });
	b.turned({ 35.0f, 0.0f, -0.1f }, { 35.0f, 0.0f, 23.4f }, { { 0.0f, 0.42f }, { 1.0f, 0.3f } }, 6);
	const Tint rope = { 0.55f, 0.42f, 0.27f, 0.9f };
	const struct { const char *joint; V3 a, b; } line[4] = { { "OBJECT01", { 35.0f, 0.0f, 23.1f }, { 17.0f, 0.2f, 20.7f } }, { "OBJECT02", { 17.0f, 0.2f, 20.7f }, { 1.7f, 0.3f, 20.2f } }, { "OBJECT03", { 1.7f, 0.3f, 20.2f }, { -15.1f, 0.3f, 20.1f } }, { "OBJECT04", { -15.1f, 0.3f, 20.1f }, { -35.0f, 0.0f, 23.1f } } };
	for (const auto &l : line)
	{
		b.on(l.joint, l.joint);
		b.tint = rope;
		b.turned(l.a, l.b, { { 0.0f, 0.13f }, { 1.0f, 0.13f } }, 4, false);
	}
	struct Wash { const char *joint[3]; float x0, x1, z[4], y[4]; Tint cloth, edge; int print; };
	static const Wash all[4] = {
		{ { "PLANE04", "OBJECT10", "OBJECT09" }, 19.6f, 29.7f, { 22.0f, 16.1f, 10.5f, 5.0f }, { 0.1f, 0.5f, 1.15f, 2.4f }, { 0.36f, 0.09f, 0.08f, 0.95f }, { 0.58f, 0.36f, 0.27f, 0.95f }, 0 },
		{ { "PLANE02", "OBJECT05", nullptr }, 2.0f, 12.1f, { 20.5f, 14.8f, 9.2f, 0.0f }, { 0.2f, 0.65f, 1.35f, 0.0f }, { 0.11f, 0.20f, 0.30f, 0.95f }, { 0.055f, 0.06f, 0.09f, 0.95f }, 1 },
		{ { "PLANE03", "OBJECT07", "OBJECT08" }, -13.4f, 0.9f, { 20.1f, 14.8f, 9.2f, 3.7f }, { 0.1f, 0.0f, 0.75f, 2.6f }, { 0.60f, 0.46f, 0.32f, 0.95f }, { 0.47f, 0.18f, 0.09f, 0.95f }, 2 },
		{ { "PLANE05", "OBJECT11", "OBJECT12" }, -31.8f, -17.4f, { 22.4f, 16.0f, 10.4f, 4.7f }, { 0.05f, 0.1f, 0.2f, 0.95f }, { 0.36f, 0.02f, 0.10f, 0.9f }, { 0.24f, 0.01f, 0.07f, 0.9f }, 3 } };
	for (const Wash &w : all)
		for (int k = 0; k < 3 && w.joint[k]; ++k)
		{
			b.on(w.joint[k], w.joint[k]);
			auto p = [&](float s, float t, float out) { return V3{ w.x0 + (w.x1 - w.x0) * s, w.y[k] + (w.y[k + 1] - w.y[k]) * t + out, w.z[k] + (w.z[k + 1] - w.z[k]) * t }; }; // s along, t down
			b.tint = w.cloth;
			b.block({ { p(0.0f, 0.0f, -0.1f), p(1.0f, 0.0f, -0.1f), p(1.0f, 0.0f, 0.1f), p(0.0f, 0.0f, 0.1f) }, { p(0.0f, 1.0f, -0.1f), p(1.0f, 1.0f, -0.1f), p(1.0f, 1.0f, 0.1f), p(0.0f, 1.0f, 0.1f) } });
			for (float side : { 0.14f, -0.14f }) // printed on both sides
			{
				auto mark = [&](std::vector<P2> q) {
					Ring r;
					for (P2 c : q)
						r.push_back(p(c.x, c.y, side));
					if (dot(cross(r[1] - r[0], r[2] - r[0]), { 0.0f, side, 0.0f }) < 0.0f)
						std::reverse(r.begin(), r.end());
					++b.shape;
					b.face(r);
				};
				const bool last = k == 2 || !w.joint[k + 1];
				b.tint = w.edge;
				if (w.print == 0) // small flowers
					for (int i = 0; i < 6; ++i)
					{
						const float s = 0.18f + 0.32f * static_cast<float>(i % 3), t = i < 3 ? 0.25f : 0.75f, o = i < 3 ? 0.0f : 0.06f;
						mark({ { s + o - 0.05f, t }, { s + o, t - 0.1f }, { s + o + 0.05f, t }, { s + o, t + 0.1f } });
					}
				else if (w.print == 1) // diamonds, one inside the other, half on each piece
				{
					const float t0 = k ? 0.0f : 1.0f, d = k ? 1.0f : -1.0f;
					mark({ { 0.08f, t0 }, { 0.5f, t0 + d * 0.86f }, { 0.92f, t0 } });
					b.tint = { 0.52f, 0.62f, 0.68f, 0.95f };
					const float off = side > 0.0f ? 0.03f : -0.03f;
					Ring r = { p(0.2f, t0, side + off), p(0.5f, t0 + d * 0.62f, side + off), p(0.8f, t0, side + off) };
					if (dot(cross(r[1] - r[0], r[2] - r[0]), { 0.0f, side, 0.0f }) < 0.0f)
						std::reverse(r.begin(), r.end());
					++b.shape;
					b.face(r);
					b.tint = { 0.05f, 0.08f, 0.27f, 0.95f };
					r = { p(0.32f, t0, side + off * 2.0f), p(0.5f, t0 + d * 0.38f, side + off * 2.0f), p(0.68f, t0, side + off * 2.0f) };
					if (dot(cross(r[1] - r[0], r[2] - r[0]), { 0.0f, side, 0.0f }) < 0.0f)
						std::reverse(r.begin(), r.end());
					++b.shape;
					b.face(r);
				}
				else
				{
					const float e = w.print == 2 ? 0.11f : 0.05f;
					mark({ { 0.0f, 0.0f }, { e, 0.0f }, { e, 1.0f }, { 0.0f, 1.0f } });
					mark({ { 1.0f - e, 0.0f }, { 1.0f, 0.0f }, { 1.0f, 1.0f }, { 1.0f - e, 1.0f } });
					if (last || (k == 0 && w.print == 2))
						mark({ { e, last ? 0.75f : 0.0f }, { 1.0f - e, last ? 0.75f : 0.0f }, { 1.0f - e, last ? 1.0f : 0.25f }, { e, last ? 1.0f : 0.25f } });
					if (w.print == 2)
						for (int i = 0; i < 2; ++i)
							mark({ { 0.36f + 0.28f * static_cast<float>(i) - 0.05f, 0.5f }, { 0.36f + 0.28f * static_cast<float>(i), 0.3f }, { 0.36f + 0.28f * static_cast<float>(i) + 0.05f, 0.5f }, { 0.36f + 0.28f * static_cast<float>(i), 0.7f } });
				}
			}
		}
}

// A round block that keeps lorries out.
void concreteBlock(Builder &b)
{
	prop(b, 0.10f);
	const Tint side = { 0.45f, 0.42f, 0.395f, 0.92f, 0.0f, Concrete }, top = { 0.55f, 0.555f, 0.47f, 0.95f, 0.0f, Cloth, 0.40f, 0.41f, 0.35f, 0.012f };
	b.tint = side;
	b.turned({}, { 0.0f, 0.0f, 10.4f }, { { 0.0f, 10.6f }, { 0.94f, 11.0f }, { 1.0f, 10.4f }, { 1.0f, 9.7f }, { 0.965f, 9.5f }, { 0.965f, 9.1f } }, 12, false);
	b.tint = top;
	b.turned({}, { 0.0f, 0.0f, 10.4f }, { { 0.965f, 9.1f }, { 1.0f, 8.7f }, { 1.0f, 0.0f } }, 12, false);
	b.tint = kOldIron; // eyes to lift it by
	b.stamps = { { b.part }, { b.part, {}, true } };
	b.plaque({ 0.0f, 5.6f, 10.4f }, kFore, kUp, { { -0.9f, 0.0f }, { -0.55f, 0.0f }, { -0.4f, 0.75f }, { 0.4f, 0.75f }, { 0.55f, 0.0f }, { 0.9f, 0.0f }, { 0.65f, 1.15f }, { -0.65f, 1.15f } }, 0.35f);
	b.use(side);
	const When bits(b, isHit(b), true);
	b.tint = plainly(side, 1.2f);
	at(b, { { 10.6f, 6.0f, 0.5f }, { 4.0f, -11.3f, 0.5f }, { -11.0f, 5.0f, 0.5f }, { -9.5f, -7.5f, 0.5f } });
	lying(b, { 10.6f, 6.0f, 0.5f }, 20.0f, 30.0f, 20.0f, 2.2f, 1.6f, 1.1f);
	at(b, { { 11.8f, 2.0f, 0.3f }, { 7.5f, -10.4f, 0.3f }, { -6.5f, 10.5f, 0.3f } });
	lying(b, { 11.8f, 2.0f, 0.3f }, 0.0f, 65.0f, 30.0f, 1.3f, 1.0f, 0.7f);
	b.use(side);
	charred(b, 0.75f);
}
void hayPile(Builder &b)
{
	prop(b, 0.09f);
	const bool hit = isHit(b);
	const int n = 10;
	auto ring = [&](float r, float z, int seed) { Ring o; for (int i = 0; i < n; ++i) { const float a = 6.2831853f * static_cast<float>(i) / static_cast<float>(n), q = r * (0.88f + 0.2f * chance(seed, i)); o.push_back({ 0.5f + q * std::cos(a), q * std::sin(a), z * (0.9f + 0.2f * chance(seed + 1, i)) * (hit ? 0.88f : 1.0f) }); } return o; };
	const std::vector<Ring> hump = { ring(9.9f, 0.0f, 61), ring(9.5f, 3.4f, 63), ring(7.4f, 7.2f, 65), ring(3.6f, 9.7f, 67) };
	b.tint = kStraw;
	b.block(hump, false, true);
	for (size_t r = 0; r + 1 < hump.size(); ++r)
		for (size_t i = 0; i < static_cast<size_t>(n); ++i)
		{
			const size_t j = (i + 1u) % static_cast<size_t>(n);
			straws(b, { hump[r][i], hump[r][j], hump[r + 1][j], hump[r + 1][i] }, 4 - static_cast<int>(r), static_cast<int>(r * 31u + i * 7u), 3.4f);
		}
	const Ring &top = hump.back();
	straws(b, { top[0], top[2], top[5], top[7] }, 5, 77, 3.0f);
	b.use(kStraw);
	charred(b, 0.42f);
}
// A bale, two strings round it.
void bale(Builder &b, V3 middle, float turn, float up, float l, float w, float h, int seed)
{
	b.aim(middle, up, turn);
	b.use(kStraw);
	const float x = l * 0.5f, y = w * 0.5f, z = h * 0.5f;
	b.box(-x, x, -y, y, -z, z, 0.22f);
	b.tint = { 0.30f, 0.20f, 0.08f, 0.9f };
	repeat(b, kFore * (l * 0.44f), 2);
	b.box(-l * 0.22f - 0.12f, -l * 0.22f + 0.12f, -y - 0.06f, y + 0.06f, -z - 0.06f, z + 0.06f);
	b.use(kStraw);
	auto on = [&](float s, float t, float u) { return V3{ x * s, y * t, z * u }; };
	straws(b, { on(-1, -1, 1), on(1, -1, 1), on(1, 1, 1), on(-1, 1, 1) }, 9, seed, 2.4f);
	straws(b, { on(1, 1, -1), on(-1, 1, -1), on(-1, 1, 1), on(1, 1, 1) }, 8, seed + 5, 2.4f);
	straws(b, { on(-1, -1, -1), on(1, -1, -1), on(1, -1, 1), on(-1, -1, 1) }, 8, seed + 9, 2.4f);
	straws(b, { on(1, -1, -1), on(1, 1, -1), on(1, 1, 1), on(1, -1, 1) }, 4, seed + 13, 2.0f);
	straws(b, { on(-1, 1, -1), on(-1, -1, -1), on(-1, -1, 1), on(-1, 1, 1) }, 4, seed + 17, 2.0f);
	b.level();
}
void hayBales(Builder &b)
{
	prop(b, 0.09f);
	const bool hit = isHit(b);
	bale(b, { 3.3f, 0.5f, 2.65f }, 80.0f, 0.0f, 14.6f, 5.2f, 5.3f, 81);
	bale(b, { -3.6f, -0.7f, 2.65f }, 95.0f, 0.0f, 14.6f, 5.2f, 5.3f, 101);
	bale(b, hit ? V3{ 6.4f, 3.0f, 5.6f } : V3{ 0.4f, 0.2f, 7.65f }, hit ? 14.0f : 70.0f, hit ? -46.0f : 0.0f, 13.6f, 5.0f, 4.7f, 121);
	b.use(kStraw);
	charred(b, 0.45f);
}

// The largest bomb there is, waiting to be loaded.
void greatBomb(Builder &b)
{
	prop(b, 0.13f);
	const Tint paint = { 0.40f, 0.50f, 0.52f, 0.4f, 0.1f, Smooth }, dark = { 0.035f, 0.04f, 0.045f, 0.6f }, fin = { 0.35f, 0.455f, 0.465f, 0.45f, 0.1f };
	std::vector<Ring> hull;
	const float along[9][2] = { { -11.1f, 0.62f }, { -9.6f, 0.5f }, { -8.8f, 0.95f }, { -7.2f, 1.28f }, { 5.6f, 1.32f }, { 7.6f, 1.2f }, { 9.8f, 0.72f }, { 11.4f, 0.22f }, { 12.1f, 0.02f } };
	for (const float(&s)[2] : along)
		hull.push_back(Builder::oval(s[0], 0.0f, 0.62f, s[1], s[1], s[1], 2.0f, 14));
	b.tint = paint;
	b.skin(hull);
	b.use(dark, true); // a stripe down each side; ribs round the nozzle
	b.over(hull, 3.15f, 4.0f, 0.06f, 0.11f, 0.03f);
	b.use(toned(paint, 0.75f));
	b.turned({ -10.9f, 0.0f, 0.62f }, { -9.7f, 0.0f, 0.62f }, { { 0.0f, 0.72f }, { 0.25f, 0.72f }, { 0.25f, 0.6f }, { 0.6f, 0.57f }, { 0.6f, 0.68f }, { 0.85f, 0.66f } }, 10, false);
	b.stamps = { { b.part }, { b.part, {}, true } };
	b.tint = fin;
	const float z = 0.55f, t = 0.16f;
	auto ring = [&](float x0, float x1, float y) { return Ring{ { x0, y, z - t }, { x1, y, z - t }, { x1, y, z + t }, { x0, y, z + t } }; };
	b.block({ ring(-3.4f, 1.0f, 1.0f), ring(-5.8f, -2.0f, 4.0f) });
	b.tint = toned(fin, 1.4f);
	b.block({ ring(-5.95f, -1.85f, 3.95f), ring(-6.0f, -1.95f, 4.12f) });
	b.tint = dark; // two bars on each fin
	for (float x : { -2.1f, -2.9f })
	{
		b.aim({ x, 2.5f, z + t }, 0.0f, 118.0f);
		b.box(-1.0f, 1.0f, -0.19f, 0.19f, 0.0f, 0.03f);
	}
	b.level();
	b.use(paint);
	b.tint = { 0.62f, 0.55f, 0.12f, 0.5f };
	b.turned({ 8.6f, 0.0f, 0.62f }, { 9.0f, 0.0f, 0.62f }, { { 0.0f, 1.03f }, { 1.0f, 0.94f } }, 14, false);
	b.use(paint);
	b.tint = kAgedOak; // chocks
	at(b, { { 4.0f, 0.0f, 0.0f }, { -6.6f, 0.0f, 0.0f } });
	b.box(3.5f, 4.5f, -1.5f, 1.5f, -0.7f, -0.45f);
	b.use(paint);
}
// A launcher on the ground with four rails, rockets on two of them.
void rocketRack(Builder &b)
{
	prop(b, 0.11f);
	const bool hit = isHit(b);
	const Tint iron = { 0.38f, 0.30f, 0.255f, 0.7f, 0.2f, Plaster }, rail = { 0.21f, 0.155f, 0.12f, 0.65f, 0.3f }, white = { 0.72f, 0.72f, 0.70f, 0.55f }, red = { 0.60f, 0.07f, 0.05f, 0.5f };
	const V3 m = { -0.7f, 0.9f, 0.0f };
	b.tint = iron;
	b.turned(m + kUp * 0.2f, m + kUp * 2.8f, { { 0.0f, 4.3f }, { 0.25f, 4.3f }, { 0.4f, 2.6f }, { 0.48f, 2.6f }, { 0.8f, 1.2f }, { 1.0f, 1.0f } }, 6);
	b.tint = toned(iron, 0.55f);
	std::vector<V3> bolts;
	for (int i = 0; i < 6; ++i)
		bolts.push_back(m + V3{ 3.35f * std::cos(1.0472f * static_cast<float>(i) + 0.52f), 3.35f * std::sin(1.0472f * static_cast<float>(i) + 0.52f), 0.8f });
	at(b, bolts);
	b.turned(bolts[0], bolts[0] + kUp * 0.4f, { { 0.0f, 0.36f }, { 1.0f, 0.3f } }, 6);
	b.use(toned(iron, 0.85f));
	b.box(-5.5f, 4.4f, -0.8f, 2.4f, 3.7f, 5.0f, 0.12f);
	b.turned(m + kUp * 2.4f, m + kUp * 4.0f, { { 0.0f, 1.0f }, { 1.0f, 0.9f } }, 8, false);
	const float x0[4] = { 4.3f, 1.0f, -2.9f, -5.95f }, x1[4] = { 5.4f, 1.4f, -2.75f, -6.6f };
	for (int i = 0; i < 4; ++i)
	{
		const V3 low = { x0[i], -2.3f, 3.0f }, high = { x1[i], 8.4f, 8.3f };
		b.tint = rail;
		const float sag = b.ruin;
		if (hit && i == 0) // bent down
		{
			b.ruin = 0.0f;
				b.fit = [](V3 p) { return V3{ p.x + std::max(p.y - 2.0f, 0.0f) * 0.12f, p.y, p.z - std::max(p.y - 2.0f, 0.0f) * 0.62f }; };
		}
		spar(b, low, high, 0.75f, 0.55f);
		b.stamps = { { b.part }, { b.part, { -0.5f, 0.0f, 0.0f } } };
		spar(b, low + V3{ 0.25f, 0.0f, 0.4f }, high + V3{ 0.25f, 0.0f, 0.4f }, 0.16f, 0.35f);
		b.use(rail);
		b.fit = nullptr;
		b.ruin = sag;
		if (i < 2)
			continue;
		const V3 way = unit(high - low), tail = low - way * 0.9f + kUp * 1.0f, nose = tail + way * 16.8f;
		b.tint = white;
		b.turned(tail, nose, { { 0.0f, 0.62f }, { 0.06f, 0.72f }, { 0.74f, 0.66f }, { 0.76f, 0.72f }, { 0.8f, 0.7f }, { 0.9f, 0.32f }, { 1.0f, 0.0f } }, 8);
		b.tint = red;
		b.turned(tail, nose, { { 0.66f, 0.71f }, { 0.745f, 0.71f } }, 8, false);
		b.tint = { 0.38f, 0.60f, 0.62f, 0.5f };
		b.turned(tail, nose, { { 0.745f, 0.73f }, { 0.76f, 0.75f } }, 8, false);
		b.tint = toned(white, 0.72f);
		const V3 side = unit(cross(way, kUp)), over = cross(side, way);
		for (float a : { 45.0f, 135.0f, 225.0f, 315.0f })
		{
			const V3 d = side * std::cos(a * 0.0174533f) + over * std::sin(a * 0.0174533f), n = cross(d, way) * 0.06f;
			b.block({ { tail + d * 0.6f - n, tail + d * 1.75f - way * 0.3f - n, tail + d * 1.6f + way * 0.5f - n, tail + d * 0.65f + way * 2.4f - n }, { tail + d * 0.6f + n, tail + d * 1.75f - way * 0.3f + n, tail + d * 1.6f + way * 0.5f + n, tail + d * 0.65f + way * 2.4f + n } });
		}
	}
	b.use(iron);
	charred(b, 0.75f);
}
// Tyres in the road.
void tyreObstacle(Builder &b)
{
	prop(b, 0.12f);
	const Tint worn = { 0.21f, 0.20f, 0.195f, 0.95f, 0.0f, Cloth, 0.11f, 0.11f, 0.12f, 0.018f }, tread = { 0.10f, 0.10f, 0.105f, 0.95f };
	const std::vector<V3> places = { { 7.4f, 1.7f, 0.0f }, { 5.0f, -3.9f, 0.0f }, { 1.9f, 1.1f, 0.0f }, { -0.5f, -3.7f, 0.0f }, { -3.8f, 0.8f, 0.0f }, { -6.1f, -4.2f, 0.0f } };
	at(b, places);
	const V3 o = places[0];
	b.tint = worn;
	b.turned(o, o + kUp * 1.7f, { { 0.88f, 2.72f }, { 1.0f, 2.35f }, { 0.94f, 1.65f }, { 0.62f, 1.38f } }, 12, false);
	b.tint = tread;
	b.turned(o, o + kUp * 1.7f, { { 0.0f, 2.45f }, { 0.12f, 2.8f }, { 0.88f, 2.8f } }, 12, false);
	b.tint = { 0.03f, 0.03f, 0.03f, 0.95f };
	b.turned(o, o + kUp * 1.7f, { { 0.62f, 1.38f }, { 0.1f, 1.45f }, { 0.1f, 0.0f } }, 12, false);
	b.use(toned(worn, 0.7f)); // lugs
	for (int k = 0; k < 6; ++k)
	{
		const float a = 1.0472f * static_cast<float>(k) + 0.26f;
		at(b, places);
		b.plaque(o + V3{ 2.72f * std::cos(a), 2.72f * std::sin(a), 0.85f }, { -std::sin(a), std::cos(a), 0.0f }, kUp, 0.75f, 1.25f, 0.2f);
	}
	b.use(worn);
	charred(b, 0.55f);
}

// ---- Wood and cloth ----

// A roof bent over y, thatched; laths along it.
void bentRoof(Builder &b, float x0, float x1, float y0, float y1, float z0, float z1, Tint thatch, Tint lath)
{
	const int n = 6;
	std::vector<V3> line;
	for (int i = 0; i <= n; ++i)
	{
		const float t = 2.0f * static_cast<float>(i) / static_cast<float>(n) - 1.0f;
		line.push_back({ 0.0f, (y0 + y1) * 0.5f + (y1 - y0) * 0.5f * t, z0 + (z1 - z0) * (1.0f - t * t) });
	}
	const V3 far0 = kFore * x0, far1 = kFore * x1;
	b.tint = thatch;
	for (int i = 0; i < n; ++i)
	{
		const V3 p = line[static_cast<size_t>(i)], q = line[static_cast<size_t>(i + 1)], d = kUp * 0.4f;
		b.block({ { p + far0 - d, q + far0 - d, q + far0, p + far0 }, { p + far1 - d, q + far1 - d, q + far1, p + far1 } });
	}
	b.tint = lath;
	for (int i = 0; i <= n; ++i)
	{
		const V3 p = line[static_cast<size_t>(i)] + kUp * 0.05f;
		b.box(x0 - 0.15f, x1 + 0.15f, p.y - 0.2f, p.y + 0.2f, p.z - 0.45f, p.z + 0.16f);
	}
	for (float x : { x0, x1 })
		for (int i = 0; i < n; ++i)
			spar(b, line[static_cast<size_t>(i)] + kFore * x - kUp * 0.1f, line[static_cast<size_t>(i + 1)] + kFore * x - kUp * 0.1f, 0.36f, 0.5f);
}
// An old trader's wagon, its thatch on posts.
void oldWagon(Builder &b)
{
	prop(b, 0.095f);
	const float m = 16.25f;
	const Tint dark = { 0.255f, 0.18f, 0.095f, 0.92f, 0.0f, Wood }, frame = { 0.44f, 0.315f, 0.155f, 0.88f, 0.0f, Wood }, thatch = { 0.32f, 0.20f, 0.10f, 0.95f, 0.0f, Wood }, red = { 0.42f, 0.23f, 0.135f, 0.85f, 0.0f, Wood };
	b.aim({ 0.0f, m, 0.0f }, 0.0f);
	b.middle = { 0.0f, m, 0.0f };
	b.tint = dark;
	b.box(-4.5f, 4.7f, -4.6f, 4.6f, 4.5f, 9.0f);
	b.slab({ { 4.7f, 4.7f }, { 10.2f, 6.3f }, { 10.2f, 9.0f }, { 4.7f, 9.0f } }, -4.8f, 4.8f);
	b.tint = frame;
	b.frame(-4.7f, 4.7f, -4.8f, 4.8f, 8.7f, 0.5f, 0.6f);
	b.frame(-4.7f, 4.7f, -4.8f, 4.8f, 4.3f, 0.5f, 0.5f);
	b.frame(4.7f, 10.5f, -5.0f, 5.0f, 8.8f, 0.5f, 0.6f);
	b.box(10.0f, 10.5f, -5.0f, 5.0f, 6.1f, 6.7f);
	b.use(frame, true);
	for (float x : { -4.5f, 0.0f, 4.5f })
		b.box(x - 0.25f, x + 0.25f, 4.6f, 4.8f, 4.8f, 8.7f);
	b.box(10.0f, 10.5f, 4.5f, 5.0f, 6.7f, 8.8f);
	b.box(9.9f, 10.3f, 4.45f, 4.85f, 9.4f, 12.8f);
	b.box(4.9f, 5.3f, 4.45f, 4.85f, 9.4f, 12.8f);
	b.use(frame);
	b.box(4.8f, 5.1f, -4.5f, 4.5f, 11.0f, 11.4f);
	bentRoof(b, 4.1f, 11.3f, -5.1f, 5.1f, 12.2f, 14.1f, thatch, frame);
	bentRoof(b, -7.8f, 4.7f, -7.8f, 7.8f, 14.8f, 17.9f, thatch, frame);
	b.use(red, true); // two turned posts carry the large one
	b.turned({ 3.0f, 3.9f, 9.0f }, { 3.0f, 3.9f, 16.6f }, { { 0.0f, 0.42f }, { 0.12f, 0.42f }, { 0.18f, 0.28f }, { 0.3f, 0.45f }, { 0.42f, 0.28f }, { 0.55f, 0.42f }, { 0.68f, 0.28f }, { 1.0f, 0.3f } }, 6, false);
	b.turned({ -4.0f, 3.9f, 9.0f }, { -4.0f, 3.9f, 16.6f }, { { 0.0f, 0.3f }, { 1.0f, 0.3f } }, 6, false);
	const V3 hub = { 0.8f, 5.55f, 3.46f }; // the wheels
	const float r = 4.46f;
	b.tint = red;
	b.turned(hub, hub + kLeft * 0.55f, { { 0.0f, r - 0.5f }, { 0.0f, r }, { 1.0f, r }, { 1.0f, r - 0.5f }, { 0.0f, r - 0.5f } }, 14, false);
	b.turned(hub - kLeft * 0.4f, hub + kLeft * 0.9f, { { 0.0f, 0.75f }, { 0.55f, 0.95f }, { 1.0f, 0.5f } }, 8);
	b.tint = { 0.52f, 0.29f, 0.17f, 0.85f };
	for (int i = 0; i < 12; ++i)
	{
		const float a = 0.5236f * static_cast<float>(i);
		const V3 d = { std::cos(a), 0.0f, std::sin(a) }, o = hub + kLeft * 0.28f;
		b.turned(o + d * 0.7f, o + d * (r - 0.4f), { { 0.0f, 0.24f }, { 1.0f, 0.17f } }, 4, false);
	}
	b.use(kOldIron);
	b.rod({ 0.8f, -6.4f, 3.46f }, { 0.8f, 6.4f, 3.46f }, 0.3f, 6);
	b.tint = red;
	b.box(-0.2f, 1.8f, -4.0f, 4.0f, 3.6f, 4.5f);
	b.slab({ { -13.4f, 4.4f }, { -4.6f, 4.6f }, { -4.6f, 5.8f }, { -13.4f, 5.5f } }, -0.75f, 0.6f, 0.1f);
	b.tint = kOldIron;
	b.box(-14.0f, -12.4f, -0.85f, 0.7f, 5.5f, 5.75f);
	b.turned({ -13.4f, 0.0f, 5.7f }, { -13.4f, 0.0f, 6.4f }, { { 0.0f, 0.25f }, { 1.0f, 0.2f } }, 5);
	b.level();
	b.use(dark);
}
// Scaffold with two ropes; its beam comes down when it was hit.
void gallows(Builder &b)
{
	prop(b, 0.08f);
	const bool hit = isHit(b);
	const Tint plank = { 0.42f, 0.33f, 0.28f, 0.92f, 0.0f, Wood }, post = { 0.27f, 0.18f, 0.125f, 0.92f, 0.0f, Wood };
	b.tint = toned(plank, 0.62f);
	b.box(-7.2f, 7.2f, -21.4f, 14.7f, 0.6f, 7.7f);
	for (int k = 0; k < 2; ++k)
	{
		repeat(b, kFore * 3.75f, 4);
		b.tint = toned(plank, k ? 0.92f : 1.06f);
		b.box(-7.5f + 1.88f * static_cast<float>(k), -5.72f + 1.88f * static_cast<float>(k), -21.7f, 15.0f, 7.7f, 8.5f - 0.1f * static_cast<float>(k));
	}
	b.use(plank);
	for (float side : { -1.0f, 1.0f }) // boards nailed on round it
	{
		b.use(toned(plank, side > 0.0f ? 0.95f : 0.85f));
		repeat(b, kUp * 2.35f, 3);
		b.plaque({ side * 7.2f, -3.35f, 1.85f }, side > 0.0f ? kOnFront : kOnBack, kUp, 36.4f, 2.15f, 0.25f);
		b.plaque({ 0.0f, side > 0.0f ? 14.7f : -21.4f, 1.85f }, side > 0.0f ? kOnLeft : kFore, kUp, 14.6f, 2.15f, 0.25f);
	}
	b.use(toned(plank, 1.05f)); // the steps
	repeat(b, { 0.0f, -1.95f, 1.75f }, 4);
	b.box(2.6f, 7.2f, 21.2f, 23.2f, 1.1f, 1.6f);
	for (float x : { 2.4f, 7.0f })
	{
		b.use(post);
		b.block({ { { x, 23.4f, 0.0f }, { x + 0.45f, 23.4f, 0.0f }, { x + 0.45f, 23.4f, 1.6f }, { x, 23.4f, 1.6f } }, { { x, 15.0f, 6.6f }, { x + 0.45f, 15.0f, 6.6f }, { x + 0.45f, 15.0f, 8.2f }, { x, 15.0f, 8.2f } } });
	}
	b.tint = post;
	const V3 up0 = { -0.4f, -21.0f, 8.4f }, up1 = { -0.4f, 13.5f, 8.4f };
	spar(b, up0, up0 + kUp * 15.4f, 1.35f, 1.35f);
	spar(b, up1, up1 + V3{ hit ? 0.5f : 0.0f, hit ? 0.8f : 0.0f, hit ? 13.4f : 15.4f }, 1.35f, 1.35f);
	const V3 e0 = { -0.4f, -23.2f, hit ? 26.2f : 24.7f }, e1 = hit ? V3{ 0.6f, 10.6f, 9.6f } : V3{ -0.4f, 16.8f, 24.7f };
	b.tint = toned(post, 0.9f);
	spar(b, e0, e1, 1.9f, 2.0f);
	b.tint = post;
	auto along = [&](float y) { return mix3(e0, e1, (y + 23.2f) / (hit ? 33.8f : 40.0f)); };
	{
		const When braces(b, !hit);
		spar(b, up0 + V3{ 0.0f, 0.4f, 11.0f }, up0 + V3{ 0.0f, 4.4f, 15.2f }, 0.8f, 0.8f);
		spar(b, up1 + V3{ 0.0f, -0.4f, 11.0f }, up1 + V3{ 0.0f, -4.4f, 15.2f }, 0.8f, 0.8f);
	}
	for (float y : { -4.0f, -14.5f })
	{
		const V3 p = along(y);
		b.tint = kRope;
		at(b, { p - kLeft * 0.75f, p, p + kLeft * 0.75f });
		b.box(p.x - 1.05f, p.x + 1.05f, p.y - 1.05f, p.y - 0.45f, p.z - 1.12f, p.z + 1.12f);
		b.use(kRope);
		if (y > -10.0f)
		{
			const V3 knot = p - kUp * 5.6f;
			b.turned(p - kUp, knot, { { 0.0f, 0.2f }, { 1.0f, 0.2f } }, 5, false);
			b.turned(knot + kUp * 0.2f, knot - kUp * 1.9f, { { 0.0f, 0.3f }, { 0.1f, 0.42f }, { 0.9f, 0.42f }, { 1.0f, 0.3f } }, 6);
			Ring loop;
			for (int i = 0; i <= 8; ++i)
			{
				const float a = 0.7854f * static_cast<float>(i);
				loop.push_back(knot + V3{ 0.0f, 0.95f * std::sin(a), -3.4f + 1.6f * std::cos(a) });
			}
			hose(b, loop, 0.17f, 4);
		}
		else
			b.turned(p - kUp, p - kUp * 3.4f, { { 0.0f, 0.2f }, { 0.8f, 0.2f }, { 1.0f, 0.34f } }, 5);
	}
	b.use(plank);
	charred(b, 0.75f);
}
// A hut of old boards with a shingled roof.
void boardHut(Builder &b)
{
	prop(b, 0.12f);
	battered(b, 0.05f, -0.03f, 0.02f);
	const Tint wall = { 0.47f, 0.345f, 0.205f, 0.92f, 0.0f, Wood }, shingle = { 0.255f, 0.25f, 0.225f, 0.95f, 0.0f, Brick, 0.09f, 0.09f, 0.085f }, dark = { 0.18f, 0.125f, 0.08f, 0.95f, 0.0f, Wood };
	auto side = [](float y) { return Ring{ { 4.35f, y, 0.0f }, { -4.35f, y, 0.0f }, { -4.35f, y, 14.35f }, { 0.0f, y, 16.6f }, { 4.35f, y, 14.35f } }; };
	b.tint = wall;
	b.block({ side(-5.3f), side(5.3f) });
	b.tint = dark;
	b.stamps = { { b.part }, { b.part, { -8.6f, 0.0f, 0.0f } }, { b.part, { 0.0f, 10.5f, 0.0f } }, { b.part, { -8.6f, 10.5f, 0.0f } } };
	b.box(4.0f, 4.6f, -5.55f, -4.95f, 0.0f, 14.6f);
	b.use(toned(wall, 0.72f)); // battens over the joints, unevenly
	for (float s : { 1.0f, -1.0f })
	{
		at(b, { { s * 4.35f, -3.2f, 0.0f }, { s * 4.35f, -0.7f, 0.0f }, { s * 4.35f, 1.4f, 0.0f }, { s * 4.35f, 3.6f, 0.0f } });
		b.plaque({ s * 4.35f, -3.2f, 7.2f }, s > 0.0f ? kOnFront : kOnBack, kUp, 0.32f, 14.2f, 0.12f);
	}
	b.use(toned(wall, 0.8f));
	b.plaque({ 0.0f, 5.3f, 6.6f }, kOnLeft, kUp, 5.6f, 12.4f, 0.2f); // the door
	b.tint = dark;
	at(b, { { 0.0f, 5.5f, 2.6f }, { 0.0f, 5.5f, 10.4f } });
	b.plaque({ 0.0f, 5.5f, 2.6f }, kOnLeft, kUp, 5.4f, 0.8f, 0.12f);
	b.use({ 0.03f, 0.03f, 0.035f, 0.9f });
	b.plaque({ 1.0f, -5.3f, 11.4f }, kFore, kUp, 2.0f, 2.6f, 0.05f);
	b.tint = { 0.42f, 0.42f, 0.38f, 0.9f, 0.0f, Wood };
	at(b, { { 1.0f, -5.3f, 10.0f }, { 1.0f, -5.3f, 12.8f } });
	b.plaque({ 1.0f, -5.3f, 10.0f }, kFore, kUp, 2.8f, 0.4f, 0.16f);
	at(b, { { -0.2f, -5.3f, 11.4f }, { 2.2f, -5.3f, 11.4f } });
	b.plaque({ -0.2f, -5.3f, 11.4f }, kFore, kUp, 0.4f, 2.5f, 0.16f);
	b.use(shingle);
	for (float s : { 1.0f, -1.0f })
	{
		auto ring = [&](float y) { return Ring{ { 0.0f, y, 16.6f }, { s * 5.2f, y, 13.85f }, { s * 5.2f, y, 14.25f }, { 0.0f, y, 17.0f } }; };
		b.block({ ring(-6.15f), ring(6.15f) });
	}
	b.tint = toned(shingle, 0.8f);
	b.tint.kind = Wood;
	b.block({ { { -0.6f, -6.2f, 16.7f }, { 0.6f, -6.2f, 16.7f }, { 0.0f, -6.2f, 17.05f } }, { { -0.6f, 6.2f, 16.7f }, { 0.6f, 6.2f, 16.7f }, { 0.0f, 6.2f, 17.05f } } });
	b.use(wall);
	charred(b, 0.4f);
}
// What is left of a privy: its boards or panels in a heap, in what was under it.
void privyHeap(Builder &b, const Tint (&sheet)[4], float l, float w, float thick)
{
	const When down(b, b.wear == Ruined || b.wear == Razed, true);
	spill(b, { 0.5f, 0.0f, 0.08f }, blot(11.0f, 9.2f, 17, 131, 0.45f), kPuddle);
	spill(b, { -2.0f, 1.0f, 0.14f }, blot(7.5f, 5.8f, 13, 137, 0.4f), { 0.55f, 0.41f, 0.12f, 0.3f, 0.0f, Marking, 0.40f, 0.29f, 0.07f });
	b.tint = { 0.40f, 0.29f, 0.07f, 0.35f };
	at(b, { { 11.4f, 3.0f, 0.08f }, { -12.0f, -2.4f, 0.08f }, { 5.0f, -10.6f, 0.08f }, { -7.0f, 10.2f, 0.08f }, { 9.6f, 8.4f, 0.08f } });
	++b.shape;
	b.face({ { 12.3f, 3.0f, 0.08f }, { 11.6f, 3.8f, 0.08f }, { 10.5f, 3.3f, 0.08f }, { 10.8f, 2.3f, 0.08f }, { 11.9f, 2.2f, 0.08f } });
	const float put[9][6] = { { -4.0f, 2.6f, 1.3f, 8.0f, 24.0f, 6.0f }, { 3.6f, -2.8f, 1.2f, -7.0f, -34.0f, 8.0f }, { 2.5f, 4.0f, 1.6f, 14.0f, 78.0f, -9.0f }, { -3.6f, -3.8f, 1.9f, 11.0f, -15.0f, 14.0f }, { 0.6f, 0.4f, 2.9f, -13.0f, 48.0f, 10.0f }, { 5.0f, 1.6f, 3.0f, 24.0f, 5.0f, -16.0f }, { -1.6f, 0.8f, 4.2f, 32.0f, 104.0f, 8.0f }, { 1.6f, -1.6f, 4.6f, 38.0f, -58.0f, 0.0f }, { -6.4f, -0.4f, 0.9f, 3.0f, 86.0f, 4.0f } };
	for (int i = 0; i < 9; ++i)
	{
		const float(&p)[6] = put[i];
		b.use(sheet[i % 4]);
		lying(b, { p[0], p[1], p[2] }, p[3], p[4], p[5], l * (0.75f + 0.3f * chance(139, i)), w * (0.7f + 0.4f * chance(141, i)), thick);
	}
	b.use(kPuddle);
}
// The plastic kind, as builders and festivals have.
void plasticPrivy(Builder &b)
{
	prop(b, 0.14f);
	const Tint blue = { 0.055f, 0.265f, 0.47f, 0.35f }, white = { 0.72f, 0.74f, 0.76f, 0.35f }, dark = { 0.02f, 0.045f, 0.06f, 0.9f };
	{
		const When up(b, b.wear != Ruined && b.wear != Razed);
		const bool hit = isHit(b);
		b.tint = blue;
		b.box(-3.35f, 3.35f, -3.15f, 3.15f, 0.9f, 14.4f);
		b.tint = toned(blue, 0.6f);
		b.box(-3.6f, 3.7f, -3.45f, 3.45f, 0.4f, 1.1f, 0.1f);
		b.tint = blue;
		b.stamps = { { b.part }, { b.part, { -6.7f, 0.0f, 0.0f } }, { b.part, { 0.0f, 6.3f, 0.0f } }, { b.part, { -6.7f, 6.3f, 0.0f } } };
		b.box(3.05f, 3.65f, -3.45f, -2.85f, 1.0f, 14.5f, 0.1f);
		for (float s : { 1.0f, -1.0f }) // sides: a sunk panel, and slits to breathe through
		{
			b.use(toned(blue, 0.85f));
			b.plaque({ s * 3.35f, 0.0f, 6.4f }, s > 0.0f ? kOnFront : kOnBack, kUp, 4.6f, 8.6f, 0.14f, 0.05f);
			b.tint = toned(blue, 1.5f);
			repeat(b, kLeft * 1.0f, 5);
			b.plaque({ s * 3.35f, -2.0f, 12.8f }, s > 0.0f ? kOnFront : kOnBack, kUp, 0.6f, 1.2f, 0.1f);
		}
		for (float s : { 1.0f, -1.0f }) // a door before and behind
		{
			const V3 right = s > 0.0f ? kOnLeft : kFore;
			const float y = s * 3.15f;
			b.use(white);
			b.plaque({ 0.0f, y, 13.1f }, right, kUp, 4.9f, 0.45f, 0.22f);
			at(b, { { 2.25f, y, 0.0f }, { -2.25f, y, 0.0f } });
			b.plaque({ 2.25f, y, 7.0f }, right, kUp, 0.4f, 12.0f, 0.22f);
			b.use(dark);
			b.plaque({ 0.0f, y, 7.0f }, right, kUp, 4.1f, 11.8f, 0.04f);
			const bool open = hit && s < 0.0f, gone = hit && s > 0.0f;
			const When leaf(b, !gone);
			if (open)
				b.aim({ -2.0f, y, 0.0f }, 0.0f, -86.0f);
			else
				b.aim({ s > 0.0f ? 2.0f : -2.0f, y, 0.0f }, 0.0f, s > 0.0f ? 180.0f : 0.0f);
			b.use(toned(blue, 1.12f));
			b.box(0.0f, 4.0f, -0.16f, 0.0f, 1.2f, 12.7f);
			b.use(blue);
			b.stamps = { { b.part }, { b.part, { 0.0f, 0.0f, 5.4f } } };
			b.plaque({ 2.0f, -0.16f, 4.0f }, kFore, kUp, 3.0f, 4.6f, 0.08f, 0.04f);
			b.use(white); // a little figure on it
			b.plaque({ 2.0f, -0.22f, 10.6f }, kFore, kUp, { { -0.3f, 0.0f }, { 0.0f, -0.3f }, { 0.3f, 0.0f }, { 0.0f, 0.3f } }, 0.08f);
			b.plaque({ 2.0f, -0.22f, 9.3f }, kFore, kUp, { { -0.42f, -1.0f }, { -0.12f, -1.0f }, { 0.0f, -0.3f }, { 0.12f, -1.0f }, { 0.42f, -1.0f }, { 0.3f, 0.9f }, { -0.3f, 0.9f } }, 0.08f);
			b.tint = kSteel;
			b.plaque({ 3.4f, -0.16f, 6.8f }, kFore, kUp, 0.4f, 1.0f, 0.14f);
			b.level();
		}
		b.use(white); // the roof lets light in
		Line bow = { { 3.8f, 14.3f }, { 3.8f, 14.65f }, { 2.6f, 15.25f }, { 0.9f, 15.6f }, { -0.9f, 15.6f }, { -2.6f, 15.25f }, { -3.8f, 14.65f }, { -3.8f, 14.3f } };
		auto ring = [&](float y) { Ring r; for (P2 p : bow) r.push_back({ p.x, y, p.y }); return r; };
		b.block({ ring(-3.6f), ring(3.6f) });
		b.tint = toned(white, 0.62f);
		for (int i = 1; i < 6; ++i) // ribs along it
		{
			const P2 p = { (bow[static_cast<size_t>(i)].x + bow[static_cast<size_t>(i + 1)].x) * 0.5f, (bow[static_cast<size_t>(i)].y + bow[static_cast<size_t>(i + 1)].y) * 0.5f };
			b.box(p.x - 0.16f, p.x + 0.16f, -3.62f, 3.62f, p.y - 0.1f, p.y + 0.12f);
		}
		b.tint = { 0.30f, 0.33f, 0.36f, 0.5f };
		const When pipe(b, !hit);
		b.turned({ -2.7f, 0.0f, 14.9f }, { -2.7f, 0.0f, 16.1f }, { { 0.0f, 0.4f }, { 0.75f, 0.4f }, { 0.76f, 0.6f }, { 1.0f, 0.5f } }, 6);
	}
	b.use(blue);
	privyHeap(b, { blue, white, toned(blue, 0.75f), toned(white, 0.8f) }, 8.6f, 6.0f, 0.3f);
	flagOfTheirs(b, { 0.0f, 0.0f, 12.5f });
	sandbags(b, { -7.4f, 6.2f, 0.0f }, { 7.0f, 6.2f, 0.0f }, 3, 1.35f);
	sandbags(b, { 7.0f, -6.6f, 0.0f }, { -7.4f, -6.6f, 0.0f }, 3, 1.35f);
	sandbags(b, { 6.4f, 4.6f, 0.0f }, { 6.4f, -5.0f, 0.0f }, 3, 1.35f);
	sandbags(b, { -6.8f, -5.0f, 0.0f }, { -6.8f, 4.6f, 0.0f }, 3, 1.35f);
	coils(b, { { 6.6f, 6.2f, 2.8f }, { -7.0f, 6.2f, 2.8f }, { -7.0f, -6.6f, 2.8f }, { 6.6f, -6.6f, 2.8f }, { 6.6f, 6.2f, 2.8f } }, 3.3f);
	b.use(blue);
}
void plankPrivy(Builder &b)
{
	prop(b, 0.115f);
	const Tint grey = { 0.44f, 0.375f, 0.355f, 0.92f, 0.0f, Wood }, edge = { 0.42f, 0.255f, 0.205f, 0.9f, 0.0f, Wood }, roof = { 0.42f, 0.31f, 0.235f, 0.9f, 0.0f, Wood }, dark = { 0.15f, 0.035f, 0.03f, 0.9f, 0.0f, Wood };
	{
		const When up(b, b.wear != Ruined && b.wear != Razed);
		const bool hit = isHit(b);
		if (hit)
		{
			b.ruin = 0.0f;
			b.fit = [](V3 p) { return V3{ p.x - 0.045f * p.z, p.y + 0.02f * p.z, p.z }; };
		}
		auto wall = [](float x) { return Ring{ { x, -2.9f, 0.5f }, { x, 4.4f, 0.5f }, { x, 4.4f, 15.4f }, { x, -2.9f, 17.8f } }; };
		b.tint = grey;
		b.block({ wall(-3.8f), wall(3.6f) });
		b.tint = edge;
		b.stamps = { { b.part }, { b.part, { -7.4f, 0.0f, 0.0f } } };
		b.box(3.2f, 3.95f, 3.95f, 4.7f, 0.5f, 15.2f);
		b.box(3.2f, 3.95f, -3.2f, -2.45f, 0.5f, 17.6f);
		b.use(toned(grey, 0.6f));
		for (float s : { 1.0f, -1.0f })
		{
			at(b, { { s > 0.0f ? 3.6f : -3.8f, -1.1f, 0.0f }, { s > 0.0f ? 3.6f : -3.8f, 0.8f, 0.0f }, { s > 0.0f ? 3.6f : -3.8f, 2.6f, 0.0f } });
			b.plaque({ s > 0.0f ? 3.6f : -3.8f, -1.1f, 8.0f }, s > 0.0f ? kOnFront : kOnBack, kUp, 0.16f, 14.6f, 0.06f);
		}
		b.use(edge);
		b.box(-3.4f, 3.2f, 4.4f, 4.6f, 0.5f, 1.3f);
		b.box(-3.4f, 3.2f, -3.1f, -2.9f, 0.5f, 1.6f);
		b.box(-3.4f, 3.2f, -3.1f, -2.9f, 16.4f, 17.4f);
		b.tint = dark; // no door any more
		b.plaque({ 0.6f, -2.9f, 9.0f }, kFore, kUp, 4.2f, 14.6f, 0.06f);
		b.tint = toned(grey, 0.9f);
		if (hit)
			b.aim({ 2.4f, -5.0f, 0.6f }, 76.0f, 84.0f);
		else
			b.aim({ -2.5f, -2.96f, 1.6f }, 90.0f, 90.0f);
		b.box(0.0f, 14.4f, -0.85f, 0.85f, -0.15f, 0.15f);
		b.level();
		b.tint = kOldIron;
		b.plaque({ 1.9f, -2.98f, 8.2f }, kFore, kUp, 0.35f, 0.8f, 0.14f);
		for (int i = 0; i < 4; ++i)
		{
			const float x = -4.5f + 2.18f * static_cast<float>(i);
			b.tint = toned(roof, 0.82f + 0.13f * static_cast<float>((i * 3) % 4));
			const float slip = hit && i == 2 ? 1.1f : 0.0f;
			b.block({ { { x, -3.5f + slip, 18.0f - slip * 0.3f }, { x + 2.12f, -3.5f + slip, 18.0f - slip * 0.3f }, { x + 2.12f, -3.5f + slip, 18.35f - slip * 0.3f }, { x, -3.5f + slip, 18.35f - slip * 0.3f } }, { { x, 5.1f + slip, 15.15f - slip * 0.3f }, { x + 2.12f, 5.1f + slip, 15.15f - slip * 0.3f }, { x + 2.12f, 5.1f + slip, 15.5f - slip * 0.3f }, { x, 5.1f + slip, 15.5f - slip * 0.3f } } });
		}
		b.fit = nullptr;
	}
	b.use(grey);
	privyHeap(b, { { 0.31f, 0.155f, 0.12f, 0.9f, 0.0f, Wood }, toned(edge, 0.8f), roof, { 0.24f, 0.13f, 0.11f, 0.9f, 0.0f, Wood } }, 10.0f, 2.6f, 0.36f);
	charred(b, 0.85f);
}
// A hole in the ground that prisoners are kept in, bamboo over it.
void prisonPit(Builder &b)
{
	prop(b, 0.11f);
	const bool hit = isHit(b);
	const Tint earth = { 0.40f, 0.315f, 0.25f, 0.95f, 0.0f, Cloth, 0.26f, 0.19f, 0.14f, 0.022f };
	const int n = 16;
	auto ring = [&](float r, float z, float rough, int seed) { Ring o; for (int i = 0; i < n; ++i) { const float a = 6.2831853f * static_cast<float>(i) / static_cast<float>(n), q = r * (1.0f - rough * chance(seed, i)); o.push_back({ q * std::cos(a), q * 0.95f * std::sin(a), z * (1.0f - rough * chance(seed + 1, i)) }); } return o; };
	const std::vector<Ring> bank = { ring(15.0f, 0.02f, 0.1f, 151), ring(11.4f, 2.4f, 0.1f, 153), ring(8.4f, 3.9f, 0.08f, 155), ring(6.9f, 3.3f, 0.08f, 157), ring(6.1f, 0.3f, 0.02f, 159) };
	b.tint = earth;
	auto band = [&](size_t k) { // seen from above and from inside
		for (size_t i = 0; i < bank[k].size(); ++i)
		{
			const size_t j = (i + 1u) % bank[k].size();
			b.face({ bank[k][i], bank[k][j], bank[k + 1][j], bank[k + 1][i] });
		}
	};
	band(0);
	band(1);
	b.tint = toned(earth, 0.55f);
	band(2);
	b.tint = toned(earth, 0.22f);
	band(3);
	b.tint = { 0.008f, 0.008f, 0.008f, 1.0f };
	++b.shape;
	b.face(bank[4]);
	const Tint cane = { 0.66f, 0.60f, 0.38f, 0.65f };
	for (int way = 0; way < 2; ++way)
		for (int i = 0; i < 5; ++i)
		{
			const float o = -6.0f + 3.0f * static_cast<float>(i) + 0.8f * (chance(161 + way, i) - 0.5f), e = 9.6f - 0.09f * o * o + 1.2f * chance(163 + way, i), z = 4.0f + 0.25f * static_cast<float>(way);
			const When there(b, !(hit && ((way == 0 && (i == 2 || i == 3)) || (way == 1 && i == 2))));
			const V3 p = way ? V3{ o, -e, z } : V3{ -e, o, z }, q = way ? V3{ o + 0.5f, e, z } : V3{ e, o - 0.5f, z };
			b.tint = toned(cane, 0.85f + 0.2f * chance(165 + way, i));
			b.turned(p, q, { { 0.0f, 0.28f }, { 1.0f, 0.24f } }, 5);
			b.tint = kBambooRing;
			std::vector<V3> knots;
			for (int k = 0; k < 4; ++k)
				knots.push_back(mix3(p, q, 0.14f + 0.24f * static_cast<float>(k)));
			const V3 d = unit(q - p) * 0.14f;
			at(b, knots);
			b.turned(knots[0] - d, knots[0] + d, { { 0.0f, 0.34f }, { 1.0f, 0.34f } }, 5, false);
			b.use(cane);
		}
	b.use(earth);
	charred(b, 0.5f);
}
// Sleepers stacked two ways.
void sleepers(Builder &b)
{
	prop(b, 0.075f);
	const bool hit = isHit(b);
	const Tint pale = { 0.66f, 0.57f, 0.33f, 0.9f, 0.0f, Wood };
	for (int stack = 0; stack < 2; ++stack)
	{
		const float turn = stack ? 27.0f : 0.0f, z = stack ? (hit ? 6.6f : 9.4f) : 0.0f, half = stack ? 6.8f : 7.4f;
		const int layers = hit ? 3 : 5;
		const V3 m = { 0.3f, -0.2f, z };
		for (int k = 0; k < 3; ++k) // two layers in turn, and the uppermost
		{
			b.aim(m, 0.0f, turn);
			b.stamps.clear();
			if (k == 2)
				b.stamps.push_back({ b.part, kUp * (1.86f * static_cast<float>(layers - 5)) });
			else
				for (int l = k; l < layers - 1; l += 2)
					b.stamps.push_back({ b.part, kUp * (1.86f * static_cast<float>(l - k)) });
			b.tint = toned(pale, k == 1 ? 0.8f : 1.0f);
			const float z0 = 1.86f * static_cast<float>(k == 2 ? 4 : k), out = k == 1 ? 0.25f : 0.0f;
			b.box(-half + out, half - out, -half + 0.25f - out, half - 0.25f + out, z0 + 0.12f, z0 + 1.8f);
			if (k < 2)
				continue;
			b.tint = toned(pale, 0.35f); // gaps between those on top
			for (int i = 1; i < 6; ++i)
			{
				const float y = -half + 0.25f + (2.0f * half - 0.5f) * static_cast<float>(i) / 6.0f;
				b.box(-half + 0.05f, half - 0.05f, y - 0.09f, y + 0.09f, z0 + 1.8f, z0 + 1.86f);
			}
		}
		b.level();
	}
	b.use(toned(pale, 1.1f));
	lying(b, { -0.6f, -1.2f, hit ? 12.63f : 19.15f }, 0.0f, -62.0f, 0.0f, 12.0f, 1.7f, 0.8f);
	lying(b, hit ? V3{ 8.0f, -9.0f, 0.5f } : V3{ 9.4f, -4.4f, 6.1f }, hit ? 0.0f : 76.0f, hit ? 34.0f : 176.0f, 0.0f, 12.6f, 1.6f, 0.8f);
	b.use(pale);
	charred(b, 0.7f);
}
void ropeCoil(Builder &b)
{
	prop(b, 0.11f);
	const Tint grey = { 0.56f, 0.545f, 0.55f, 0.95f }, dark = toned(grey, 0.74f), yellow = { 0.70f, 0.57f, 0.11f, 0.5f }, red = { 0.42f, 0.05f, 0.04f, 0.5f };
	const float flat = isHit(b) ? 0.72f : 1.0f;
	for (int k = 0; k < 6; ++k) // coil on coil, a little beside each other
	{
		const V3 m = { 0.12f * std::sin(2.2f * static_cast<float>(k)), 0.12f * std::cos(3.1f * static_cast<float>(k)), (0.42f + 0.19f * static_cast<float>(k)) * flat };
		const float r = 3.95f - 0.52f * static_cast<float>(k), t = 0.36f;
		b.tint = k & 1 ? dark : grey;
		b.turned(m - kUp * t, m + kUp * t, { { 0.0f, r + 0.1f }, { 0.55f, r + t }, { 1.0f, r }, { 0.6f, r - t }, { 0.0f, r - t } }, 14, false);
	}
	b.tint = toned(grey, 0.3f);
	b.turned({ 0.0f, 0.0f, 0.1f }, { 0.0f, 0.0f, 0.75f }, { { 1.0f, 1.3f }, { 0.99f, 0.0f } }, 10, false);
	b.tint = grey;
	hose(b, { { 3.4f, 2.0f, 0.5f }, { 4.4f, 0.0f, 0.45f }, { 4.5f, -2.4f, 0.4f }, { 4.45f, -4.6f, 0.5f } }, 0.36f, 6);
	const V3 a = { 4.45f, -4.4f, 0.6f }, e = { 4.6f, -7.2f, 0.75f }; // its end: a grip painted yellow and red
	b.tint = yellow;
	b.turned(a, e, { { 0.0f, 0.42f }, { 0.35f, 0.62f } }, 6);
	b.turned(a, e, { { 0.62f, 0.74f }, { 1.0f, 0.95f } }, 6);
	b.tint = red;
	b.turned(a, e, { { 0.35f, 0.62f }, { 0.62f, 0.74f } }, 6, false);
	b.use(grey);
	charred(b, 0.5f);
}
// Old clothes stuffed with straw.
void scarecrow(Builder &b)
{
	prop(b, 0.11f);
	const bool hit = isHit(b);
	const Tint coat = { 0.44f, 0.355f, 0.265f, 0.95f, 0.0f, Plaster, 0.24f, 0.175f, 0.12f }, sleeve = { 0.54f, 0.46f, 0.36f, 0.95f, 0.0f, Plaster, 0.34f, 0.25f, 0.18f }, jeans = { 0.235f, 0.29f, 0.37f, 0.95f, 0.0f, Plaster, 0.13f, 0.17f, 0.23f }, hat = { 0.035f, 0.035f, 0.038f, 0.6f }, pale = { 0.76f, 0.70f, 0.54f, 0.95f };
	if (hit)
		b.fit = [](V3 p) { return V3{ p.x + 0.011f * p.z * p.z, p.y + 0.02f * p.z, p.z }; };
	b.aim({}, 0.0f, 90.0f); // it looks to the left
	b.tint = kAgedOak;
	spar(b, { 0.0f, 0.0f, -0.4f }, { 0.0f, 0.0f, 11.0f }, 0.45f, 0.45f);
	auto ring = [](float x, float y, float z, float w, float d) { Ring r; for (int i = 0; i < 8; ++i) { const float a = 0.7854f * static_cast<float>(i) + 0.39f; r.push_back({ x + d * std::cos(a), y + w * std::sin(a), z }); } return r; };
	b.tint = jeans;
	b.skin({ ring(0.0f, 0.0f, 1.4f, 0.8f, 0.65f), ring(0.1f, 0.05f, 3.2f, 0.95f, 0.75f), ring(0.0f, 0.0f, 6.2f, 1.2f, 0.9f) }, true, true, 0.4f);
	b.tint = coat;
	b.skin({ ring(0.0f, 0.0f, 5.6f, 1.2f, 0.95f), ring(0.05f, 0.0f, 6.1f, 2.05f, 1.35f), ring(0.0f, 0.0f, 9.3f, 1.4f, 1.0f), ring(0.0f, 0.0f, 10.3f, 2.1f, 0.95f), ring(0.0f, 0.0f, 11.1f, 1.2f, 0.6f) }, true, true, 0.4f);
	b.tint = { 0.30f, 0.35f, 0.16f, 0.95f }; // patches, a rope for a belt
	b.plaque({ 1.05f, 0.6f, 9.2f }, kOnFront, kUp, 0.9f, 1.0f, 0.14f);
	b.tint = { 0.40f, 0.11f, 0.08f, 0.95f };
	b.plaque({ 1.15f, -0.55f, 7.4f }, kOnFront, kUp, 0.8f, 0.9f, 0.18f);
	b.tint = kRope;
	b.turned({ 0.0f, 0.0f, 7.7f }, { 0.0f, 0.0f, 8.1f }, { { 0.0f, 1.55f }, { 1.0f, 1.5f } }, 8, false);
	for (float s : { 1.0f, -1.0f })
	{
		const When arm(b, !(hit && s < 0.0f));
		auto cut = [&](float y, float z, float r) { return Ring{ { -r * 0.7f, s * y, z - r }, { r * 0.7f, s * y, z - r }, { r * 0.7f, s * y, z + r }, { -r * 0.7f, s * y, z + r } }; };
		b.tint = sleeve;
		b.block({ cut(1.4f, 10.5f, 0.55f), cut(3.4f, 10.15f, 0.58f), cut(5.6f, 9.75f, 0.62f) });
		b.tint = pale;
		b.block({ cut(5.6f, 9.75f, 0.4f), cut(6.4f, 9.6f, 0.7f) });
		b.tint = toned(coat, 0.7f);
		b.plaque({ 0.38f, s * 3.6f, 10.1f }, kOnFront, kUp, 0.8f, 0.7f, 0.1f);
	}
	b.fit = nullptr;
	const V3 dropped = hit ? V3{ -5.0f, 3.4f, -10.9f } : V3{};
	{
		b.tint = pale; // straw round its neck, spikes hanging down
		const int n = 16;
		Ring low, high;
		for (int i = 0; i < n; ++i)
		{
			const float a = 6.2831853f * static_cast<float>(i) / static_cast<float>(n), r = 1.75f + (i & 1 ? 0.3f : 0.0f), z = (i & 1 ? 10.3f : 11.0f) + 0.3f * chance(171, i);
			low.push_back(dropped + V3{ r * std::cos(a), r * std::sin(a), hit ? std::max(z, 11.0f) : z });
			high.push_back(dropped + V3{ 0.75f * std::cos(a), 0.75f * std::sin(a), 13.0f });
		}
		b.block({ low, high }, true, true);
		b.tint = kBlack;
		for (float y : { 0.42f, -0.42f }) // buttons for eyes, a stitched mouth
			b.plaque(dropped + V3{ 0.95f, y, 12.3f }, kOnFront, { -0.45f, 0.0f, 0.9f }, 0.36f, 0.36f, 0.14f);
		b.plaque(dropped + V3{ 1.25f, 0.0f, 11.7f }, kOnFront, { -0.45f, 0.0f, 0.9f }, 0.9f, 0.14f, 0.14f);
		b.use(hat);
		Ring under, over;
		for (int i = 0; i < 12; ++i)
		{
			const float a = 0.5236f * static_cast<float>(i), r = 2.5f + 0.35f * chance(173, i), z = 12.7f + 0.35f * std::sin(a * 2.0f + 0.6f);
			under.push_back(dropped + V3{ r * std::cos(a), r * std::sin(a), z });
			over.push_back(dropped + V3{ r * 0.97f * std::cos(a), r * 0.97f * std::sin(a), z + 0.18f });
		}
		b.block({ under, over });
		const V3 o = dropped + kUp * 12.75f;
		b.block({ { o + V3{ 1.15f, 0.0f, 0.0f }, o + V3{ 0.36f, 1.1f, 0.0f }, o + V3{ -0.93f, 0.68f, 0.0f }, o + V3{ -0.93f, -0.68f, 0.0f }, o + V3{ 0.36f, -1.1f, 0.0f } }, { o + V3{ 0.65f, -0.1f, 1.4f }, o + V3{ 0.2f, 0.52f, 1.4f }, o + V3{ -0.52f, 0.28f, 1.4f }, o + V3{ -0.52f, -0.48f, 1.4f }, o + V3{ 0.2f, -0.72f, 1.4f } }, { o + V3{ 0.1f, -0.75f, 2.5f }, o + V3{ 0.02f, -0.62f, 2.5f }, o + V3{ -0.12f, -0.68f, 2.5f }, o + V3{ -0.12f, -0.82f, 2.5f }, o + V3{ 0.02f, -0.88f, 2.5f } } });
		b.tint = { 0.34f, 0.31f, 0.27f, 0.8f };
		b.turned(o + kUp * 0.08f, o + kUp * 0.4f, { { 0.0f, 1.2f }, { 1.0f, 1.08f } }, 6, false);
	}
	const When scraps(b, hit, true);
	b.tint = { 0.45f, 0.45f, 0.42f, 0.95f };
	at(b, { { 4.2f, 4.0f, 0.1f }, { -5.2f, 3.0f, 0.1f }, { 6.6f, -2.0f, 0.1f }, { 1.0f, -6.4f, 0.1f } });
	b.plate({ { 3.4f, 3.6f }, { 4.6f, 3.2f }, { 5.1f, 4.4f }, { 3.9f, 4.9f } }, 0.0f, 0.14f);
	at(b, { { 2.6f, -3.4f, 0.1f }, { -3.0f, 5.6f, 0.1f }, { 7.0f, 2.4f, 0.1f } });
	b.tint = jeans;
	b.plate({ { 2.0f, -3.8f }, { 3.1f, -4.0f }, { 3.4f, -3.0f }, { 2.3f, -2.8f } }, 0.0f, 0.14f);
	b.use(sleeve);
	b.box(-2.6f, -1.4f, -10.4f, -5.7f, 0.1f, 1.2f);
	b.level();
	b.use(coat);
	charred(b, 0.8f);
}
// An awning sewn together from what there was, over a market or a camp.
void patchedAwning(Builder &b)
{
	prop(b, 0.09f);
	const Tint ochre = { 0.33f, 0.25f, 0.135f, 0.95f, 0.0f, Plaster, 0.27f, 0.195f, 0.10f }, green = { 0.14f, 0.21f, 0.115f, 0.95f, 0.0f, Plaster, 0.105f, 0.165f, 0.085f }, sage = { 0.235f, 0.30f, 0.235f, 0.95f, 0.0f, Plaster, 0.18f, 0.24f, 0.18f }, red = { 0.27f, 0.13f, 0.10f, 0.95f, 0.0f, Plaster, 0.20f, 0.105f, 0.085f }, slate = { 0.20f, 0.245f, 0.285f, 0.95f, 0.0f, Plaster, 0.16f, 0.19f, 0.225f }, post = { 0.10f, 0.07f, 0.045f, 0.9f, 0.0f, Wood };
	auto top = [](float x, float y) { // held up by the poles, sagging between them
		const float a = std::fabs(std::sin(x * 0.1717f)), c = 1.0f - (y / 11.6f) * (y / 11.6f);
		return 16.2f - 0.9f * a - 1.1f * c * (0.5f + 0.5f * a);
	};
	const int bays = 6;
	const float x0 = -18.9f, step = 37.8f / static_cast<float>(bays), y[5] = { -11.3f, -4.9f, 0.9f, 5.4f, 11.8f };
	for (int band = 0; band < 4; ++band)
		for (int i = 0; i < bays; ++i)
		{
			const float a = x0 + step * static_cast<float>(i), c = a + step;
			Tint t = band == 0 ? ochre : band == 1 ? green : band == 2 ? sage : i < 3 ? red : slate;
			if (band == 3 && i == 5)
				t = toned(red, 0.9f);
			b.tint = toned(t, 0.9f + 0.2f * chance(181, band * bays + i));
			const V3 p[4] = { { a, y[band], top(a, y[band]) }, { c, y[band], top(c, y[band]) }, { c, y[band + 1], top(c, y[band + 1]) }, { a, y[band + 1], top(a, y[band + 1]) } };
			const V3 d = kUp * 0.18f;
			b.block({ { p[0] - d, p[1] - d, p[2] - d, p[3] - d }, { p[0], p[1], p[2], p[3] } });
		}
	b.tint = toned(kRope, 0.5f); // seams
	for (int band = 1; band < 4; ++band)
		for (int i = 0; i < bays; i += 2)
		{
			const float a = x0 + step * static_cast<float>(i), c = a + step * 2.0f, m = a + step;
			auto cut = [&](float x) { const float z = top(x, y[band]); return Ring{ { x, y[band] - 0.18f, z + 0.02f }, { x, y[band] + 0.18f, z + 0.02f }, { x, y[band], z + 0.14f } }; };
			b.block({ cut(a), cut(m), cut(c) });
		}
	auto hem = [&](V3 a, V3 c, int n, int seed, Tint t, bool high) { // torn below; seen from inside too
		Ring r;
		for (int i = 0; i <= n; ++i)
		{
			const V3 p = mix3(a, c, static_cast<float>(i) / static_cast<float>(n));
			const float z = top(p.x, p.y);
			r.push_back({ p.x, p.y, high ? z - 1.4f - 1.8f * chance(seed, i) : z - 1.0f - 0.9f * chance(seed, i) });
		}
		for (int i = n / 2; i >= 0; --i)
		{
			const V3 p = mix3(a, c, 2.0f * static_cast<float>(i) / static_cast<float>(n));
			r.push_back({ p.x, p.y, top(p.x, p.y) - 0.05f });
		}
		const V3 out = unit(cross(c - a, kUp)) * 0.05f;
		b.tint = t;
		++b.shape;
		Ring front = r, back(r.rbegin(), r.rend());
		for (V3 &p : front)
			p = p + out;
		for (V3 &p : back)
			p = p - out;
		b.face(front);
		b.face(back);
	};
	const float e = 18.9f;
	hem({ -e, y[0], 0.0f }, { e, y[0], 0.0f }, 14, 183, toned(ochre, 0.85f), true);
	hem({ e, y[4], 0.0f }, { 0.0f, y[4], 0.0f }, 8, 185, toned(slate, 0.85f), true);
	hem({ 0.0f, y[4], 0.0f }, { -e, y[4], 0.0f }, 8, 187, toned(red, 0.85f), true);
	const Tint ends[4] = { ochre, green, sage, red };
	for (int k = 0; k < 4; ++k)
	{
		hem({ e, y[k], 0.0f }, { e, y[k + 1], 0.0f }, 4, 191 + k, toned(ends[k], 0.88f), false);
		hem({ -e, y[k + 1], 0.0f }, { -e, y[k], 0.0f }, 4, 197 + k, toned(ends[k], 0.88f), false);
	}
	b.stamps.clear();
	for (float x : { 0.0f, -18.3f, -36.6f })
		for (float s : { 0.0f, -22.2f })
			b.stamps.push_back({ b.part, { x, s, 0.0f } });
	b.tint = post;
	b.turned({ 18.3f, 11.1f, -0.6f }, { 18.3f, 11.1f, 16.9f }, { { 0.0f, 0.34f }, { 1.0f, 0.24f } }, 5);
	b.use(ochre);
}
// Bamboo with a head of pitch to burn.
void torch(Builder &b)
{
	prop(b, 0.12f);
	const bool hit = isHit(b);
	const Tint cane = { 0.80f, 0.52f, 0.27f, 0.7f, 0.0f, Wood }, head = { 0.80f, 0.50f, 0.25f, 0.9f };
	const V3 k0 = { 0.0f, 0.0f, -0.1f }, k1 = hit ? V3{ 1.4f, 0.0f, 7.4f } : V3{ 1.0f, 0.0f, 7.5f }, k2 = hit ? V3{ 5.4f, 0.0f, 13.4f } : V3{ 2.1f, 0.0f, 15.4f }, tip = hit ? V3{ 6.0f, 0.0f, 16.6f } : V3{ 2.45f, 0.0f, 18.4f };
	b.tint = cane;
	hose(b, { k0, mix3(k0, k1, hit ? 0.8f : 0.92f), mix3(k1, k2, hit ? 0.2f : 0.08f), k2 }, 0.36f, 7);
	for (float t : { 0.6f, 1.4f })
	{
		const V3 p = t < 1.0f ? mix3(k0, k1, t) : mix3(k1, k2, t - 1.0f), d = unit(t < 1.0f ? k1 - k0 : k2 - k1);
		b.tint = kBambooRing;
		b.turned(p, p + d * 0.24f, { { 0.0f, 0.44f }, { 1.0f, 0.44f } }, 7, false);
		b.tint = { 0.85f, 0.74f, 0.55f, 0.7f };
		b.turned(p + d * 0.24f, p + d * 0.36f, { { 0.0f, 0.42f }, { 1.0f, 0.42f } }, 7, false);
	}
	b.tint = head;
	b.turned(k2 - unit(tip - k2) * 0.2f, tip, { { 0.0f, 0.5f }, { 0.1f, 0.9f }, { 0.25f, 0.86f }, { 0.92f, 0.36f }, { 1.0f, 0.3f } }, 8);
	b.tint = kBambooRing;
	b.turned(mix3(k2, tip, 0.02f), mix3(k2, tip, 0.12f), { { 0.0f, 0.95f }, { 1.0f, 0.97f } }, 8, false);
	b.use({ 0.05f, 0.035f, 0.025f, 0.95f });
	b.turned(mix3(k2, tip, 0.9f), tip + unit(tip - k2) * 0.05f, { { 0.0f, 0.42f }, { 1.0f, 0.33f } }, 8);
	b.use(cane);
	charred(b, 0.75f);
}
// Of sheet iron, full of feed.
void feedTrough(Builder &b)
{
	prop(b, 0.10f);
	const bool hit = isHit(b);
	const Tint tin = { 0.23f, 0.235f, 0.26f, 0.55f, 0.4f, Plaster }, inside = { 0.30f, 0.31f, 0.36f, 0.6f, 0.3f }, feed = { 0.50f, 0.38f, 0.19f, 0.95f, 0.0f, Cloth, 0.24f, 0.13f, 0.04f, 0.013f };
	if (hit)
		b.fit = [](V3 p) { return V3{ p.x, p.y + (p.y < 0.0f && p.z > 1.5f && p.x > 0.0f ? 0.7f * std::sin(p.x * 0.194f) : 0.0f), p.z - (p.x > 8.0f ? 0.06f * (p.x - 8.0f) * (p.y > 0.0f ? 1.6f : 0.2f) : 0.0f) }; };
	const int n = 4;
	std::vector<Ring> shell;
	for (int i = 0; i <= n; ++i)
	{
		const float x = -15.5f + 31.0f * static_cast<float>(i) / static_cast<float>(n);
		shell.push_back({ { x, -1.6f, 0.75f }, { x, 1.6f, 0.75f }, { x, 2.25f, 2.75f }, { x, 1.9f, 2.75f }, { x, 1.6f, 1.95f }, { x, -1.6f, 1.95f }, { x, -1.9f, 2.75f }, { x, -2.25f, 2.75f } });
	}
	b.tint = tin;
	b.block(shell);
	b.tint = feed;
	std::vector<Ring> corn;
	for (int i = 0; i <= n; ++i)
	{
		const float x = -14.9f + 29.8f * static_cast<float>(i) / static_cast<float>(n);
		corn.push_back({ { x, -1.75f, 1.9f }, { x, 1.75f, 1.9f }, { x, 0.7f, 2.35f + 0.15f * chance(201, i) }, { x, -0.8f, 2.35f + 0.15f * chance(203, i) } });
	}
	b.block(corn);
	b.tint = toned(inside, 1.25f);
	for (float s : { 1.0f, -1.0f }) // the ends slope outwards; a rolled rim all round
	{
		b.block({ { { s * 14.9f, -1.8f, 1.9f }, { s * 14.9f, 1.8f, 1.9f }, { s * 15.2f, 1.8f, 0.9f }, { s * 15.2f, -1.8f, 0.9f } }, { { s * 16.0f, -2.2f, 2.9f }, { s * 16.0f, 2.2f, 2.9f }, { s * 16.2f, 2.2f, 2.6f }, { s * 16.2f, -2.2f, 2.6f } } });
		std::vector<Ring> rim;
		for (int i = 0; i <= n; ++i)
		{
			const float x = -16.1f + 32.2f * static_cast<float>(i) / static_cast<float>(n);
			rim.push_back({ { x, s * 1.95f, 2.65f }, { x, s * 2.45f, 2.65f }, { x, s * 2.45f, 3.0f }, { x, s * 1.95f, 3.0f } });
		}
		b.block(rim);
	}
	b.tint = toned(tin, 0.7f);
	at(b, { { -13.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 13.0f, 0.0f, 0.0f } });
	b.box(-13.6f, -12.4f, -1.9f, 1.9f, 0.0f, 0.85f);
	b.use(tin);
	charred(b, 0.7f);
}
// A bench with a windlass at its head and irons to be tied to.
void bench(Builder &b)
{
	prop(b, 0.10f);
	const bool hit = isHit(b);
	const Tint oak = { 0.355f, 0.27f, 0.20f, 0.92f, 0.0f, Wood }, iron = { 0.47f, 0.27f, 0.12f, 0.6f, 0.4f };
	b.tint = toned(oak, 0.82f);
	b.box(-8.2f, 8.0f, -3.3f, 3.3f, 5.2f, 6.5f);
	for (int k = 0; k < 4; ++k)
	{
		const float y = -3.4f + 1.71f * static_cast<float>(k), tone = 0.95f + 0.15f * chance(211, k);
		b.tint = toned(oak, tone);
		b.box(hit && k == 1 ? -5.2f : -8.3f, 8.0f, y, y + 1.62f, 6.4f, 6.9f);
	}
	b.tint = toned(oak, 0.9f);
	b.stamps = { { b.part }, { b.part, { 0.0f, 5.5f, 0.0f } } };
	b.slab({ { 7.6f, 5.3f }, { 11.0f, 5.6f }, { 11.4f, 6.2f }, { 11.0f, 6.9f }, { 7.6f, 6.9f } }, -3.35f, -2.15f, 0.08f);
	b.use(toned(oak, 0.9f));
	for (float x : { 6.4f, -6.3f }) // trestles, spread at the foot
	{
		b.block({ { { x - 0.65f, -3.4f, 0.0f }, { x + 0.65f, -3.4f, 0.0f }, { x + 0.65f, 3.4f, 0.0f }, { x - 0.65f, 3.4f, 0.0f } }, { { x - 0.65f, -1.9f, 5.2f }, { x + 0.65f, -1.9f, 5.2f }, { x + 0.65f, 1.9f, 5.2f }, { x - 0.65f, 1.9f, 5.2f } } });
		b.tint = toned(oak, 0.6f);
		b.box(x - 0.8f, x + 0.8f, -2.8f, 2.8f, 2.3f, 2.8f);
		b.tint = toned(oak, 0.9f);
	}
	const V3 ax = { 9.4f, 0.0f, 6.4f };
	b.tint = kRope;
	b.turned(ax - kLeft * 2.0f, ax + kLeft * 2.0f, { { 0.0f, 1.0f }, { 0.12f, 1.2f }, { 0.88f, 1.2f }, { 1.0f, 1.0f } }, 9);
	b.tint = toned(kRope, 0.45f); // turn by turn
	repeat(b, kLeft * 0.62f, 6);
	b.turned(ax - kLeft * 1.62f, ax - kLeft * 1.48f, { { 0.0f, 1.24f }, { 1.0f, 1.24f } }, 9, false);
	b.use(toned(oak, 0.7f));
	b.rod(ax - kLeft * 3.7f, ax + kLeft * 3.8f, 0.42f, 6);
	b.tint = { 0.42f, 0.42f, 0.43f, 0.5f, 0.5f };
	b.turned(ax + kLeft * 3.5f, ax + kLeft * 4.0f, { { 0.0f, 0.75f }, { 0.4f, 0.95f }, { 1.0f, 0.8f } }, 10);
	b.tint = toned(oak, 1.2f);
	for (int i = 0; i < 6; ++i) // spokes to turn it by
	{
		const When spoke(b, !hit || i != 1);
		const float a = 1.0472f * static_cast<float>(i) + 0.3f;
		const V3 d = { std::cos(a), 0.0f, std::sin(a) }, o = ax + kLeft * 3.85f;
		b.turned(o + d * 0.6f, o + d * 2.0f, { { 0.0f, 0.13f }, { 1.0f, 0.1f } }, 4);
	}
	b.tint = kRope; // two ropes run back from it
	at(b, { { 0.0f, 1.0f, 0.0f }, { 0.0f, -1.0f, 0.0f } });
	b.turned({ 9.2f, 1.0f, 7.4f }, { 3.6f, 1.0f, 7.05f }, { { 0.0f, 0.12f }, { 1.0f, 0.12f } }, 4, false);
	b.tint = iron;
	const std::vector<V3> cuffs = { { 3.2f, 1.0f, 6.9f }, { 3.2f, -1.0f, 6.9f }, { -6.2f, 1.2f, 6.9f }, { -6.2f, -1.2f, 6.9f }, { -4.4f, 0.0f, 6.9f } };
	at(b, cuffs);
	b.turned(cuffs[0], cuffs[0] + kUp * 0.3f, { { 0.0f, 0.62f }, { 1.0f, 0.62f }, { 1.0f, 0.36f }, { 0.0f, 0.36f } }, 8, false);
	at(b, { cuffs[2], cuffs[3] });
	b.box(cuffs[2].x + 0.6f, cuffs[2].x + 1.6f, cuffs[2].y - 0.13f, cuffs[2].y + 0.13f, 6.9f, 7.1f);
	b.use(oak);
	charred(b, 0.65f);
}
// A vat lying on its side.
void wineVat(Builder &b)
{
	prop(b, 0.095f);
	const bool hit = isHit(b);
	const Tint slab = { 0.20f, 0.14f, 0.10f, 0.92f, 0.0f, Wood }, oak = { 0.29f, 0.195f, 0.095f, 0.88f, 0.0f, Wood }, hoop = { 0.53f, 0.44f, 0.38f, 0.5f, 0.3f };
	b.tint = slab;
	b.box(-10.5f, 10.5f, -7.2f, 7.2f, 0.0f, 1.5f, 0.12f);
	b.tint = toned(slab, 1.4f);
	for (float x : { 6.2f, -6.2f })
		b.block({ { { x - 0.8f, -4.6f, 1.5f }, { x + 0.8f, -4.6f, 1.5f }, { x + 0.8f, 4.6f, 1.5f }, { x - 0.8f, 4.6f, 1.5f } }, { { x - 0.8f, -4.0f, 3.6f }, { x + 0.8f, -4.0f, 3.6f }, { x + 0.8f, 4.0f, 3.6f }, { x - 0.8f, 4.0f, 3.6f } } });
	if (hit)
		b.fit = [](V3 p) { // staved in from above, in front
			const float d = std::max(1.0f - std::sqrt((p.x - 3.0f) * (p.x - 3.0f) * 0.05f + p.y * p.y * 0.03f), 0.0f);
			return V3{ p.x, p.y, p.z > 6.5f ? p.z - d * (p.z - 6.5f) * 0.9f : p.z };
		};
	const V3 e0 = { -9.7f, 0.0f, 7.3f }, e1 = { 9.7f, 0.0f, 7.3f };
	cask(b, e0, e1, 4.0f, 5.1f, oak, hoop, { 0.04f, 0.21f, 0.4f, 0.6f, 0.79f, 0.96f }, 1.0f, 12);
	b.tint = { 0.30f, 0.24f, 0.21f, 0.5f, 0.4f }; // rivets
	b.stamps.clear();
	std::vector<V3> rivets;
	for (float x : { 5.56f, 1.94f, -1.94f, -5.56f })
		for (float s : { 1.0f, -1.0f })
			rivets.push_back({ x, s * 4.05f, 10.2f });
	at(b, rivets);
	b.box(rivets[0].x - 0.2f, rivets[0].x + 0.2f, rivets[0].y - 0.3f, rivets[0].y + 0.3f, rivets[0].z, rivets[0].z + 0.42f);
	b.use(toned(oak, 0.7f)); // a door in its front, a tap below
	b.plaque({ 9.35f, 0.0f, 5.9f }, kOnFront, kUp, 2.6f, 3.0f, 0.3f, 0.05f);
	b.tint = kBronze;
	b.turned({ 9.6f, 0.0f, 5.2f }, { 10.4f, 0.0f, 5.0f }, { { 0.0f, 0.24f }, { 1.0f, 0.2f } }, 6);
	b.fit = nullptr;
	b.use(oak);
	charred(b, 0.45f);
}

// ---- Tanks ----

// Down which rain has carried rust: n of them round something, from below its rim.
void rustRuns(Builder &b, V3 m, float r, float z, int n, int seed, Tint rust, float longest)
{
	b.use(rust);
	for (int i = 0; i < n; ++i)
	{
		const float a = 6.2831853f * (static_cast<float>(i) + 0.8f * chance(seed, i)) / static_cast<float>(n), w = 0.35f + 0.9f * chance(seed + 1, i), l = longest * (0.25f + 0.75f * chance(seed + 2, i));
		const V3 d = { std::cos(a), std::sin(a), 0.0f }, s = cross(kUp, d), o = m + d * r + kUp * z;
		++b.shape;
		b.face({ o - s * (w * 0.4f) - kUp * l, o + s * (w * 0.3f) - kUp * (l * 0.9f), o + s * w, o - s * w });
	}
}
// A walk round a tank between two angles (degrees), held up from below, a rail on its outer side.
void gallery(Builder &b, V3 m, float r0, float r1, float z, float from, float to, int n, Tint iron)
{
	auto at0 = [&](float r, int i, float up) { const float a = (from + (to - from) * static_cast<float>(i) / static_cast<float>(n)) * 0.0174533f; return m + V3{ r * std::cos(a), r * std::sin(a), z + up }; };
	b.use(iron);
	for (int i = 0; i < n; ++i)
	{
		b.grating(at0(r1, i, 0.0f), at0(r1, i + 1, 0.0f), at0(r0, i + 1, 0.0f), at0(r0, i, 0.0f));
		spar(b, at0(r1, i, -0.4f), at0(r1, i + 1, -0.4f), 0.4f, 0.8f);
		for (float h : { 2.2f, 4.2f })
			bar(b, at0(r1, i, h), at0(r1, i + 1, h), 0.18f);
		bar(b, mix3(at0(r1, i, 0.0f), at0(r1, i + 1, 0.0f), 0.5f), mix3(at0(r1, i, 4.2f), at0(r1, i + 1, 4.2f), 0.5f), 0.17f);
	}
	for (int i = 0; i <= n; ++i)
	{
		bar(b, at0(r1, i, 0.0f), at0(r1, i, 4.2f), 0.2f);
		spar(b, at0(r0, i, -0.4f), at0(r1, i, -0.4f), 0.4f, 0.7f);
		bar(b, at0(r0, i, -5.5f), at0(r0 + (r1 - r0) * 0.8f, i, -0.6f), 0.28f);
	}
}
const Tint kTankWhite = { 0.70f, 0.685f, 0.655f, 0.6f, 0.0f, Plaster, 0.60f, 0.56f, 0.50f }, kTankCream = { 0.68f, 0.605f, 0.50f, 0.6f, 0.0f, Plaster, 0.56f, 0.47f, 0.36f }, kRustRun = { 0.42f, 0.27f, 0.18f, 0.85f, 0.0f, Marking, 0.66f, 0.60f, 0.53f }, kStairIron = { 0.23f, 0.235f, 0.25f, 0.5f, 0.4f };
// Two drums one on the other, a rib where plates meet, a dished lid.
void drumTank(Builder &b, V3 m, float r0, float z0, float r1, float z1, float rib, Tint wall, Tint lid, int sides)
{
	b.tint = wall;
	b.turned(m, m + kUp * z0, { { 0.0f, r0 }, { rib / z0, r0 } }, sides, false);
	b.turned(m, m + kUp * z0, { { (rib + 0.9f) / z0, r0 }, { 1.0f, r0 } }, sides, false);
	b.tint = toned(wall, 0.92f);
	b.turned(m + kUp * z0, m + kUp * (z0 + 0.8f), { { 0.0f, r0 + 0.5f }, { 0.8f, r0 + 0.5f }, { 1.0f, r0 - 0.2f }, { 1.0f, r1 } }, sides, false);
	b.tint = toned(wall, 0.96f);
	b.turned(m + kUp * z0, m + kUp * z1, { { 0.0f, r1 }, { 1.0f, r1 } }, sides, false);
	b.tint = toned(wall, 0.45f);
	b.turned(m + kUp * rib, m + kUp * (rib + 0.9f), { { 0.0f, r0 }, { 0.2f, r0 + 0.45f }, { 0.8f, r0 + 0.45f }, { 1.0f, r0 } }, sides, false);
	b.turned(m + kUp * (z0 - 0.8f), m + kUp * z0, { { 0.0f, r0 }, { 0.2f, r0 + 0.4f }, { 1.0f, r0 + 0.4f } }, sides, false);
	b.tint = toned(wall, 0.8f);
	b.turned(m, m + kUp * 1.0f, { { 0.0f, r0 + 0.8f }, { 0.7f, r0 + 0.8f }, { 1.0f, r0 } }, sides, false);
	b.tint = lid;
	b.turned(m + kUp * z1, m + kUp * (z1 + 1.2f), { { 0.0f, r1 + 0.4f }, { 0.4f, r1 + 0.4f }, { 0.5f, r1 - 0.8f }, { 0.75f, r1 * 0.55f }, { 1.0f, 0.0f } }, sides, false);
	b.tint = { lid.r2 * 0.95f, lid.g2 * 0.85f, lid.b2 * 0.75f, 0.85f, 0.0f, Marking, lid.r, lid.g, lid.b }; // rust washed out from the middle
	for (int i = 0; i < 11; ++i)
	{
		const float a = 6.2831853f * (static_cast<float>(i) + 0.7f * chance(251, i)) / 11.0f, l = r1 * (0.2f + 0.32f * chance(253, i)), w = 0.02f + 0.03f * chance(255, i);
		auto on = [&](float k, float turn) { return m + V3{ k * std::cos(a + turn), k * std::sin(a + turn), z1 + 1.27f - 0.3f * k / (r1 * 0.55f) }; };
		++b.shape;
		b.face({ on(1.6f, -0.25f), on(l * 0.6f, -w), on(l, 0.0f), on(l * 0.7f, w), on(1.6f, 0.25f) });
	}
	b.tint = toned(wall, 0.7f);
	b.turned(m + V3{ r1 * 0.35f, r1 * 0.3f, z1 + 0.6f }, m + V3{ r1 * 0.35f, r1 * 0.3f, z1 + 1.7f }, { { 0.0f, 1.9f }, { 0.8f, 1.9f }, { 0.8f, 2.2f }, { 1.0f, 2.1f } }, 10);
	b.tint = kRustIron;
	b.turned(m + kUp * (z1 + 1.0f), m + kUp * (z1 + 2.0f), { { 0.0f, 0.9f }, { 0.7f, 0.9f }, { 1.0f, 0.5f } }, 8);
}
void oilTank(Builder &b)
{
	prop(b, 0.14f);
	const V3 m = { 2.95f, 3.25f, 0.0f };
	drumTank(b, m, 24.0f, 29.2f, 21.1f, 39.9f, 17.0f, kTankWhite, { 0.82f, 0.79f, 0.75f, 0.8f, 0.0f, Plaster, 0.60f, 0.50f, 0.40f }, 18);
	rustRuns(b, m, 24.05f, 28.4f, 13, 221, kRustRun, 8.0f);
	rustRuns(b, m, 24.05f, 16.9f, 11, 227, kRustRun, 11.0f);
	b.use(toned(kTankWhite, 0.72f)); // ribs up the upper drum
	for (int i = 0; i < 6; ++i)
	{
		const float a = 1.0472f * static_cast<float>(i) + 0.1f;
		const V3 d = { std::cos(a), std::sin(a), 0.0f };
		b.plaque(m + d * 20.9f + kUp * 35.0f, cross(kUp, d), kUp, 0.7f, 9.4f, 0.35f);
	}
	const int posts = 18; // the rail round its top
	b.tint = kStairIron;
	std::vector<V3> feet;
	for (int i = 0; i < posts; ++i)
		feet.push_back(m + V3{ 20.8f * std::cos(0.34907f * static_cast<float>(i)), 20.8f * std::sin(0.34907f * static_cast<float>(i)), 40.1f });
	at(b, feet);
	bar(b, feet[0], feet[0] + kUp * 3.9f, 0.2f);
	b.use(kStairIron);
	for (int i = 0; i < posts; ++i)
	{
		const V3 p = feet[static_cast<size_t>(i)], q = feet[static_cast<size_t>((i + 1) % posts)];
		b.stamps = { { b.part }, { b.part, { 0.0f, 0.0f, -1.8f } } };
		bar(b, p + kUp * 3.8f, q + kUp * 3.8f, 0.18f);
	}
	b.use(kStairIron);
	gallery(b, m, 21.4f, 28.6f, 39.6f, 177.0f, 244.0f, 4, kStairIron);
	climb(b, { { 30.6f, 11.2f, 0.2f }, { 30.6f, -2.8f, 15.6f }, { 30.6f, -9.4f, 15.6f }, { 20.4f, -24.1f, 25.4f }, { 16.8f, -24.1f, 25.4f }, { 4.4f, -24.1f, 33.0f }, { 0.4f, -24.1f, 33.0f }, { -7.6f, -21.9f, 39.6f } }, 5.2f, kStairIron);
	b.tint = kStairIron;
	spar(b, { 30.6f, -6.0f, 0.0f }, { 30.6f, -6.0f, 15.0f }, 0.7f, 0.7f);
	spar(b, { 18.6f, -24.1f, 0.0f }, { 18.6f, -24.1f, 25.0f }, 0.7f, 0.7f);
	spar(b, { 2.4f, -24.1f, 0.0f }, { 2.4f, -24.1f, 32.6f }, 0.7f, 0.7f);
	b.tint = { 0.12f, 0.14f, 0.18f, 0.7f };
	b.stencil(m + V3{ 17.1f, 17.1f, 23.0f }, { -0.7071f, 0.7071f, 0.0f }, kUp, 6.0f, "08");
	b.smokes(m + kUp * 40.0f, 16.0f);
	b.use(kTankWhite);
	charred(b, 0.8f);
}
void waterTank(Builder &b)
{
	prop(b, 0.14f);
	const V3 m = { 4.65f, 2.1f, 0.0f };
	drumTank(b, m, 32.6f, 28.5f, 29.3f, 32.8f, 17.0f, kTankCream, { 0.80f, 0.72f, 0.60f, 0.85f, 0.0f, Plaster, 0.55f, 0.38f, 0.22f }, 18);
	rustRuns(b, m, 32.65f, 27.6f, 19, 231, { 0.44f, 0.27f, 0.17f, 0.85f, 0.0f, Marking, 0.62f, 0.52f, 0.41f }, 9.0f);
	rustRuns(b, m, 32.65f, 16.9f, 15, 237, { 0.44f, 0.27f, 0.17f, 0.85f, 0.0f, Marking, 0.62f, 0.52f, 0.41f }, 11.0f);
	const Tint pipe = { 0.13f, 0.13f, 0.14f, 0.45f, 0.4f };
	b.tint = pipe; // the ring main
	const int n = 18;
	std::vector<V3> ring;
	for (int i = 0; i < n; ++i)
		ring.push_back(m + V3{ 34.6f * std::cos(0.34907f * static_cast<float>(i)), 34.6f * std::sin(0.34907f * static_cast<float>(i)), 26.4f });
	for (int i = 0; i < n; ++i)
	{
		b.stamps = { { b.part }, { b.part, { 0.0f, 0.0f, 1.1f } } };
		bar(b, ring[static_cast<size_t>(i)], ring[static_cast<size_t>((i + 1) % n)], 0.32f);
	}
	b.use(pipe);
	for (int i = 0; i < n; i += 2)
	{
		const V3 d = unit(ring[static_cast<size_t>(i)] - m - kUp * 26.4f);
		spar(b, ring[static_cast<size_t>(i)] - d * 2.0f - kUp * 0.5f, ring[static_cast<size_t>(i)] + d * 0.4f - kUp * 0.5f, 0.5f, 0.5f);
	}
	for (int i : { 2, 8, 16 })
	{
		const V3 p = ring[static_cast<size_t>(i)] + unit(ring[static_cast<size_t>(i)] - m - kUp * 26.4f) * 0.4f;
		b.rod({ p.x, p.y, 0.0f }, { p.x, p.y, 30.4f }, 0.42f, 6);
	}
	b.tint = toned(kTankCream, 0.9f); // a screen on its lid's edge, front and left
	for (int i = 0; i < 5; ++i)
	{
		const float a = (12.0f + 20.0f * static_cast<float>(i)) * 0.0174533f, c = a + 0.34907f;
		auto cut = [&](float t) { const V3 d = { std::cos(t), std::sin(t), 0.0f }; return Ring{ m + d * 28.7f + kUp * 32.6f, m + d * 29.1f + kUp * 32.6f, m + d * 29.1f + kUp * 34.0f, m + d * 28.7f + kUp * 34.0f }; };
		b.block({ cut(a), cut(c) });
	}
	gallery(b, m, 32.4f, 39.2f, 29.0f, 176.0f, 230.0f, 4, kStairIron);
	climb(b, { { 18.6f, -35.0f, 0.2f }, { 1.2f, -35.0f, 14.6f }, { -6.6f, -34.4f, 14.6f }, { -18.6f, -29.4f, 29.0f } }, 5.4f, kStairIron);
	b.tint = kStairIron;
	spar(b, { -2.7f, -34.7f, 0.0f }, { -2.7f, -34.7f, 14.2f }, 0.7f, 0.7f);
	b.tint = { 0.24f, 0.15f, 0.12f, 0.7f };
	b.stencil(m + V3{ -16.4f, -28.6f, 22.4f }, { 0.866f, -0.5f, 0.0f }, kUp, 4.0f, "PURE 2");
	b.smokes(m + kUp * 33.0f, 20.0f);
	b.use(kTankCream);
	charred(b, 0.8f);
}
// Gas under pressure in a ball on legs.
void gasBall(Builder &b)
{
	prop(b, 0.15f);
	const V3 m = { 1.3f, 7.05f, 34.9f };
	const Tint cream = { 0.74f, 0.71f, 0.56f, 0.55f, 0.0f, Plaster, 0.60f, 0.54f, 0.32f }, iron = { 0.27f, 0.215f, 0.185f, 0.7f, 0.3f }, rust = { 0.33f, 0.165f, 0.085f, 0.8f, 0.1f, Plaster };
	const int sides = 20;
	const float r = 27.8f, tall = 25.0f;
	Line half;
	for (int i = 0; i <= 10; ++i)
	{
		const float a = (-90.0f + 18.0f * static_cast<float>(i)) * 0.0174533f;
		half.push_back({ 0.5f + 0.5f * std::sin(a), i == 0 || i == 10 ? 0.0f : r * std::cos(a) });
	}
	for (size_t i = 0; i + 1u < half.size(); ++i) // course by course, no two plates' white the same
	{
		b.tint = toned(cream, i < 3 ? 0.9f : 0.96f + 0.05f * static_cast<float>(i % 3));
		b.turned(m - kUp * tall, m + kUp * tall, { half[i], half[i + 1u] }, sides, false);
	}
	b.tint = toned(cream, 0.62f); // welds
	for (size_t i : { 5u, 7u, 9u })
	{
		const float z = -tall + 2.0f * tall * half[i].x, k = half[i].y;
		b.turned(m + kUp * (z - 0.16f), m + kUp * (z + 0.16f), { { 0.0f, k + 0.04f }, { 0.5f, k + 0.2f }, { 1.0f, k + 0.04f } }, sides, false);
	}
	b.tint = rust; // the belt it hangs in, and its legs
	b.turned(m - kUp * 9.0f, m - kUp * 6.9f, { { 0.0f, 25.6f }, { 0.0f, 27.4f }, { 1.0f, 27.9f }, { 1.0f, 26.4f } }, sides, false);
	for (int i = 0; i < 6; ++i)
	{
		const float a = 1.0472f * static_cast<float>(i) + 0.42f;
		const V3 d = { std::cos(a), std::sin(a), 0.0f }, foot = m + d * 25.6f - kUp * 34.9f, head = m + d * 26.6f - kUp * 7.6f;
		spar(b, foot, head, 1.5f, 1.5f);
		b.tint = toned(rust, 0.8f);
		b.box(foot.x - 1.6f, foot.x + 1.6f, foot.y - 1.6f, foot.y + 1.6f, 0.0f, 0.7f);
		b.tint = rust;
	}
	b.tint = toned(cream, 0.8f); // the collar on top
	b.turned(m + kUp * 23.4f, m + kUp * 25.0f, { { 0.0f, 9.4f }, { 0.5f, 9.4f }, { 1.0f, 8.6f }, { 1.0f, 0.0f } }, sides, false);
	b.tint = iron;
	b.stamps.clear();
	for (P2 p : { P2{ 0.0f, 0.0f }, P2{ 13.6f, 0.0f }, P2{ 0.0f, 15.4f }, P2{ 13.6f, 15.4f } })
		b.stamps.push_back({ b.part, { p.x, p.y, 0.0f } });
	spar(b, { -5.4f, -0.4f, 56.0f }, { -5.4f, -0.4f, 60.4f }, 0.6f, 0.6f);
	b.use(iron);
	b.grating({ -6.0f, -1.0f, 60.4f }, { 8.8f, -1.0f, 60.4f }, { 8.8f, 15.6f, 60.4f }, { -6.0f, 15.6f, 60.4f });
	b.frame(-6.0f, 8.8f, -1.0f, 15.6f, 59.8f, 0.5f, 0.8f);
	b.tint = toned(iron, 0.55f);
	b.box(-5.6f, 8.4f, -0.6f, 15.2f, 59.6f, 59.9f);
	const V3 c[4] = { { 8.8f, 0.8f, 60.4f }, { 8.8f, -1.0f, 60.4f }, { -6.0f, -1.0f, 60.4f }, { -6.0f, 15.6f, 60.4f } };
	rails(b, c[1], c[2], 4.1f, 4, iron, 0.2f);
	rails(b, c[2], c[3], 4.1f, 4, iron, 0.2f);
	rails(b, c[3], { 8.8f, 15.6f, 60.4f }, 4.1f, 4, iron, 0.2f);
	rails(b, { 8.8f, 15.6f, 60.4f }, { 8.8f, 6.8f, 60.4f }, 4.1f, 3, iron, 0.2f);
	b.turned({ 1.4f, 10.0f, 60.0f }, { 1.4f, 10.0f, 63.2f }, { { 0.0f, 1.2f }, { 0.55f, 1.2f }, { 0.6f, 0.6f }, { 0.85f, 0.6f }, { 0.9f, 1.0f }, { 1.0f, 0.9f } }, 8);
	climb(b, { { -21.4f, -3.4f, 0.2f }, { -21.4f, -11.4f, 8.2f }, { -21.4f, -16.0f, 8.2f }, { -5.4f, -23.0f, 27.0f }, { 3.2f, -23.0f, 27.0f }, { 18.6f, -17.6f, 43.0f }, { 20.6f, -12.4f, 43.0f }, { 20.6f, 0.6f, 55.0f }, { 20.6f, 6.4f, 55.0f } }, 5.4f, iron, 2.0f);
	climb(b, { { 18.0f, 3.8f, 55.0f }, { 8.9f, 3.8f, 60.4f } }, 5.2f, iron, 1.4f);
	b.tint = iron; // struts hold the landings off the ball
	bar(b, { -21.4f, -14.0f, 0.0f }, { -21.4f, -14.0f, 8.0f }, 0.45f);
	bar(b, { -1.0f, -23.0f, 26.6f }, { -0.4f, -19.0f, 29.0f }, 0.4f);
	bar(b, { -1.0f, -23.4f, 26.6f }, { -1.0f, -23.4f, 0.0f }, 0.45f);
	bar(b, { 20.0f, -14.0f, 42.6f }, { 16.0f, -8.0f, 45.0f }, 0.4f);
	bar(b, { 20.6f, 3.6f, 54.6f }, { 15.0f, 5.0f, 54.4f }, 0.4f);
	b.smokes(m, 18.0f);
	b.use(cream);
	charred(b, 0.75f);
}
// Gas for a filling station: a long tank on two saddles, its pump beside it.
void gasTank(Builder &b)
{
	prop(b, 0.115f);
	const V3 m = { 0.0f, 5.6f, 11.7f };
	const Tint white = { 0.73f, 0.72f, 0.72f, 0.45f, 0.0f, Plaster, 0.55f, 0.36f, 0.25f, 0.0f }, rust = { 0.40f, 0.215f, 0.135f, 0.85f, 0.0f, Marking, 0.55f, 0.38f, 0.30f }, pale = { 0.60f, 0.47f, 0.41f, 0.7f, 0.0f, Marking, 0.70f, 0.66f, 0.64f }, bare = { 0.73f, 0.72f, 0.72f, 0.45f }, pipe = { 0.66f, 0.56f, 0.44f, 0.6f }, brown = { 0.30f, 0.19f, 0.13f, 0.7f, 0.2f };
	const int sides = 18;
	b.tint = white;
	const float r = 8.6f;
	for (int k = 0; k < 3; ++k)
		b.turned(m + kFore * (-21.0f + 14.1f * static_cast<float>(k)), m + kFore * (-6.95f + 14.1f * static_cast<float>(k)), { { 0.0f, r }, { 1.0f, r } }, sides, false);
	b.tint = bare;
	b.turned(m + kFore * 21.3f, m + kFore * 23.4f, { { 0.0f, r }, { 0.35f, 7.7f }, { 0.75f, 4.8f }, { 1.0f, 0.0f } }, sides, false);
	b.turned(m - kFore * 21.0f, m - kFore * 23.4f, { { 0.0f, r }, { 0.35f, 7.7f }, { 0.75f, 4.8f }, { 1.0f, 0.0f } }, sides, false);
	b.tint = toned(white, 0.72f);
	for (float x : { -19.8f, -6.95f, 7.15f, 19.8f })
		b.turned(m + kFore * (x - 0.35f), m + kFore * (x + 0.35f), { { 0.0f, r + 0.02f }, { 0.15f, r + 0.22f }, { 0.85f, r + 0.22f }, { 1.0f, r + 0.02f } }, sides, false);
	for (int coat = 0; coat < 2; ++coat) // rust at both ends of its sides, facet by facet: brown, a paler edge round it
		for (float s : { 1.0f, -1.0f })
			for (float end : { 13.4f, -13.4f })
				for (int row = 0; row < 3; ++row)
				{
					const float out = r + 0.06f + 0.05f * static_cast<float>(coat), size = coat ? 0.78f : 1.0f;
					auto on = [&](float x, float up) { const float a = (20.0f * (1.0f - static_cast<float>(row) + up)) * 0.0174533f; return m + V3{ end + x, s * out * std::cos(a), out * std::sin(a) }; };
					const int n = 9, seed = 241 + row * 3 + coat * 80 + (end > 0.0f ? 40 : 0) + (s > 0.0f ? 20 : 0);
					const float half = (row == 1 ? 5.2f : row == 0 ? 3.6f : 4.6f) * size;
					Ring q;
					for (int i = 0; i <= n; ++i)
						q.push_back(on(-half + 2.0f * half * static_cast<float>(i) / static_cast<float>(n), row == 2 ? 0.05f + (1.0f - size) + 0.66f * chance(seed, i) : 0.0f));
					for (int i = n; i >= 0; --i)
						q.push_back(on(-half * (0.92f + 0.14f * chance(seed + 1, i)) + 2.0f * half * static_cast<float>(i) / static_cast<float>(n), row == 0 ? 0.25f + 0.7f * size * chance(seed + 2, i) : 1.0f));
					if (s > 0.0f)
						std::reverse(q.begin(), q.end());
					b.tint = coat ? rust : pale;
					++b.shape;
					b.face(q);
				}
	b.tint = { 0.12f, 0.15f, 0.36f, 0.6f }; // the seller's name on both sides
	for (float s : { 1.0f, -1.0f })
	{
		const V3 right = s > 0.0f ? kOnLeft : kFore, n = { 0.0f, s * std::cos(0.12f), std::sin(0.12f) }, up = { 0.0f, -s * std::sin(0.12f), std::cos(0.12f) };
		b.stencil(m + n * (r + 0.22f) + up * 1.0f, right, up, 3.4f, "FUEL PLUS");
		b.stencil(m + n * (r + 0.16f) - up * 1.9f, right, up, 1.7f, "805 26");
	}
	b.tint = kRed;
	for (float s : { 1.0f, -1.0f })
		b.plaque(m + V3{ s * 22.0f, 3.2f * s, 5.4f }, s > 0.0f ? kOnFront : kOnBack, unit({ -s * 0.45f, 0.0f, 0.9f }), { { 0.0f, -1.2f }, { 1.2f, 0.0f }, { 0.0f, 1.2f }, { -1.2f, 0.0f } }, 0.3f);
	const Tint block = { 0.27f, 0.27f, 0.265f, 0.9f, 0.0f, Concrete };
	b.tint = block; // saddles
	repeat(b, kFore * -38.0f, 2);
	b.slab({ { 17.2f, -2.4f }, { 20.8f, -2.4f }, { 20.8f, 5.4f }, { 17.2f, 5.4f } }, -0.6f, 11.8f, 0.15f);
	b.use(brown);
	b.turned({ 17.2f, 5.9f, 19.9f }, { 17.2f, 5.9f, 21.4f }, { { 0.0f, 1.5f }, { 0.65f, 1.5f }, { 0.65f, 1.85f }, { 1.0f, 1.7f } }, 10);
	b.tint = pipe;
	hose(b, { { -13.0f, 5.9f, 20.0f }, { -13.0f, 5.9f, 21.3f }, { -23.2f, 5.9f, 21.3f }, { -23.4f, 5.9f, -2.2f } }, 0.36f, 6);
	b.tint = { 0.12f, 0.20f, 0.30f, 0.85f, 0.0f, Cloth, 0.21f, 0.31f, 0.41f, 0.05f };
	b.box(-11.5f, 9.8f, -12.4f, -3.6f, -0.9f, 1.4f);
	b.tint = pipe;
	for (int k = 0; k < 2; ++k)
	{
		const float x = k ? 8.4f : 7.2f, y0 = k ? -11.4f : -9.8f, y1 = k ? -8.6f : -4.6f, z = k ? 3.0f : 3.6f;
		hose(b, { { x, y0, z }, { x, y1, z }, { -x - 1.4f, y1, z }, { -x - 1.4f, y0, z }, { x, y0, z } }, 0.34f, 5);
	}
	hose(b, { { -6.4f, -4.6f, 3.6f }, { -6.4f, -2.2f, 3.6f }, { -6.4f, -1.4f, 6.4f } }, 0.34f, 5);
	hose(b, { { 5.6f, -11.4f, 3.0f }, { 5.6f, -14.2f, 3.0f }, { -5.4f, -14.2f, 3.0f }, { -5.6f, -14.2f, -2.0f } }, 0.36f, 5);
	b.tint = brown;
	at(b, { { 8.2f, -7.8f, 0.0f }, { -9.6f, -7.8f, 0.0f } });
	b.turned({ 8.2f, -7.8f, 1.0f }, { 8.2f, -7.8f, 7.2f }, { { 0.0f, 0.45f }, { 0.78f, 0.45f }, { 0.8f, 0.85f }, { 0.94f, 0.85f }, { 1.0f, 0.4f } }, 7);
	b.use(white);
	b.smokes(m + kUp * 6.0f, 10.0f);
	charred(b, 0.78f);
}
// A tank trailer left standing by itself, for its fuel.
void fuelTrailer(Builder &b)
{
	prop(b, 0.115f);
	const bool hit = isHit(b);
	const Tint green = { 0.255f, 0.27f, 0.235f, 0.65f, 0.2f, Plaster, 0.27f, 0.20f, 0.16f }, rust = { 0.25f, 0.205f, 0.17f, 0.8f, 0.2f }, under = { 0.13f, 0.135f, 0.125f, 0.8f };
	b.aim({}, 0.0f, 90.0f); // drawn driving forwards, turned to the left
	auto ring = [&](float x, float k) {
		const float dent = hit ? 0.12f * std::sin(x * 0.9f) : 0.0f, z = 7.4f;
		Ring o;
		for (P2 p : { P2{ 0.0f, 0.9f }, P2{ 5.6f, 2.0f }, P2{ 8.55f, 6.2f }, P2{ 7.6f, 10.9f }, P2{ 3.0f, 13.9f }, P2{ -3.0f, 13.9f }, P2{ -7.6f, 10.9f }, P2{ -8.55f, 6.2f }, P2{ -5.6f, 2.0f } })
			o.push_back({ x, p.x * k * (1.0f - (p.x > 0.0f ? dent : 0.0f)), z + (p.y - z) * k });
		return o;
	};
	b.tint = green;
	b.block({ ring(-28.4f, 0.62f), ring(-26.6f, 0.97f), ring(-25.8f, 1.0f) }, true, false);
	b.block({ ring(-25.8f, 1.0f), ring(-15.6f, 1.0f), ring(-3.0f, 1.0f), ring(10.7f, 1.0f), ring(24.4f, 1.0f) }, false, false);
	b.block({ ring(24.4f, 1.0f), ring(25.2f, 0.97f), ring(26.7f, 0.62f) }, false, true);
	b.tint = rust; // bands
	for (float x : { -25.8f, -15.6f, -2.6f, 10.7f, 24.4f })
		b.block({ ring(x - 0.28f, 1.02f), ring(x + 0.28f, 1.02f) });
	b.tint = toned(green, 0.85f);
	b.block({ { { -25.0f, -3.0f, 13.6f }, { -25.0f, 3.0f, 13.6f }, { -25.0f, 2.3f, 17.0f }, { -25.0f, -2.3f, 17.0f } }, { { 24.0f, -3.0f, 13.6f }, { 24.0f, 3.0f, 13.6f }, { 24.0f, 2.3f, 17.0f }, { 24.0f, -2.3f, 17.0f } } });
	b.tint = toned(rust, 0.85f); // a tread plate to walk on
	b.box(-24.6f, 23.6f, -2.05f, 2.05f, 16.9f, 17.2f);
	b.tint = toned(green, 0.55f);
	repeat(b, kFore * 3.0f, 16);
	b.box(-23.4f, -23.0f, -2.1f, 2.1f, 17.15f, 17.32f);
	b.stamps = { { b.part } };
	b.tint = toned(green, 0.7f);
	at(b, { { 0.0f, 0.0f, 0.0f }, { 0.0f, -12.0f, 0.0f }, { 0.0f, -24.0f, 0.0f } });
	b.turned({ 12.0f, 0.0f, 16.9f }, { 12.0f, 0.0f, 17.8f }, { { 0.0f, 1.5f }, { 0.7f, 1.5f }, { 1.0f, 1.2f } }, 8);
	b.use(under);
	b.box(-20.0f, 22.0f, -3.4f, 3.4f, 0.9f, 2.6f);
	b.across = { 1.0f, 0.0f, 0.0f };
	b.use(toned(green, 0.92f), true); // lockers, a step before them, legs, mudguards
	b.box(-7.0f, 3.4f, 5.2f, 8.4f, 0.9f, 5.8f, 0.1f);
	b.tint = toned(green, 0.6f);
	b.plaque({ -4.4f, 8.4f, 3.3f }, kOnLeft, kUp, 4.4f, 4.0f, 0.12f);
	b.plaque({ 0.8f, 8.4f, 3.3f }, kOnLeft, kUp, 4.4f, 4.0f, 0.12f);
	b.tint = rust;
	b.box(-1.6f, 5.4f, 7.2f, 10.4f, 0.5f, 0.8f);
	b.box(-9.4f, -8.4f, 5.4f, 6.4f, 0.2f, 4.6f);
	b.box(-9.9f, -7.9f, 4.9f, 6.9f, 0.0f, 0.35f);
	b.tint = toned(green, 1.05f);
	b.slab({ { 5.0f, 3.6f }, { 5.5f, 3.6f }, { 6.6f, 5.6f }, { 19.0f, 5.6f }, { 20.6f, 2.6f }, { 21.0f, 2.8f }, { 19.3f, 6.1f }, { 6.2f, 6.1f } }, 5.4f, 10.4f);
	for (float x : { 9.4f, 15.9f })
		b.tyre({ x, 8.4f, 2.65f }, 2.65f, 2.6f, 0, kOldIron);
	b.use({ 0.42f, 0.44f, 0.41f, 0.7f });
	b.stencil({ -1.4f, 8.45f, 8.2f }, kOnLeft, unit({ 0.0f, -0.2f, 1.0f }), 2.9f, "FUEL 88");
	b.stencil({ -1.4f, -8.45f, 8.2f }, kFore, unit({ 0.0f, 0.2f, 1.0f }), 2.9f, "FUEL 88");
	b.stencil({ 26.8f, 0.0f, 7.4f }, kOnFront, kUp, 1.9f, "FUEL 88");
	b.level();
	b.use(green);
	charred(b, 0.75f);
}
// The end of a great drain, a grille across it.
void drain(Builder &b)
{
	prop(b, 0.12f);
	const float z = 25.65f, r = 21.4f, bore = 17.6f;
	const V3 back = { -25.6f, 0.0f, z }, front = { 25.6f, 0.0f, z };
	const Tint cast = { 0.52f, 0.525f, 0.485f, 0.9f, 0.0f, Concrete }, stain = { 0.33f, 0.185f, 0.09f, 0.8f, 0.0f, Marking, 0.44f, 0.38f, 0.30f }, iron = { 0.19f, 0.15f, 0.14f, 0.7f, 0.3f };
	const int sides = 18;
	b.tint = cast;
	b.turned(back, front, { { 0.0f, r - 0.7f }, { 0.49f, r - 0.7f } }, sides, false);
	b.turned(back, front, { { 0.51f, r - 0.7f }, { 0.9f, r - 0.7f } }, sides, false);
	b.tint = toned(cast, 0.9f);
	b.turned(back, front, { { 0.49f, r - 0.7f }, { 0.49f, r - 0.2f }, { 0.51f, r - 0.2f }, { 0.51f, r - 0.7f } }, sides, false);
	b.tint = toned(cast, 1.12f);
	b.turned(back, front, { { 0.9f, r - 0.7f }, { 0.9f, r }, { 1.0f, r }, { 1.0f, bore } }, sides, false);
	b.tint = toned(cast, 0.85f);
	b.turned(back, front, { { 1.0f, bore }, { 0.84f, bore } }, sides, false);
	b.tint = toned(cast, 0.3f);
	b.turned(back, front, { { 0.84f, bore }, { 0.55f, bore } }, sides, false);
	b.tint = { 0.012f, 0.014f, 0.016f, 1.0f };
	b.turned(back, front, { { 0.55f, bore }, { 0.55f, 0.0f } }, sides, false);
	b.tint = toned(cast, 0.7f);
	b.turned(back, front, { { 0.0f, 0.0f }, { 0.0f, r - 0.7f } }, sides, false);
	b.tint = iron;
	const float x = 18.2f;
	for (int way = 0; way < 2; ++way)
		for (int i = -3; i <= 3; ++i)
		{
			const float o = 4.7f * static_cast<float>(i), h = std::sqrt(bore * bore - o * o) + 0.1f;
			const V3 p = way ? V3{ x, o, z - h } : V3{ x + 0.35f, -h, z + o }, q = way ? V3{ x, o, z + h } : V3{ x + 0.35f, h, z + o };
			spar(b, p, q, 0.6f, 0.6f);
		}
	b.tint = stain; // what runs out has coloured the lip
	auto lip = [&](float at0, float a, float k) { return V3{ at0, (k) * std::sin(a), z - (k) * std::cos(a) }; };
	for (int i = -2; i < 2; ++i)
	{
		const float a = 0.2f * static_cast<float>(i), c = a + 0.2f;
		++b.shape;
		b.face({ lip(25.4f, a, bore - 0.14f), lip(25.4f, c, bore - 0.14f), lip(18.6f, c * 0.7f, bore - 0.3f), lip(18.6f, a * 0.7f, bore - 0.3f) });
		b.face({ lip(25.68f, c, bore), lip(25.68f, a, bore), lip(25.68f, a * 0.8f, r - 0.2f), lip(25.68f, c * 0.8f, r - 0.2f) });
	}
	b.use(cast);
	b.box(-22.0f, 21.0f, -9.0f, 9.0f, 3.6f, 5.4f);
}
// Of ribbed iron, on a table of beams.
void waterTower(Builder &b)
{
	prop(b, 0.10f);
	const bool hit = isHit(b);
	const Tint wood = { 0.40f, 0.29f, 0.13f, 0.9f, 0.0f, Wood }, shoe = { 0.23f, 0.18f, 0.165f, 0.7f, 0.3f };
	const float x = 9.6f, y = 8.6f;
	for (float sx : { 1.0f, -1.0f })
		for (float sy : { 1.0f, -1.0f })
		{
			const bool gave = hit && sx < 0.0f && sy > 0.0f;
			const V3 head = { sx * x, sy * y, 18.0f }, foot = { sx * x + (gave ? 5.5f : 0.0f), sy * y + (gave ? 2.0f : 0.0f), 0.0f };
			b.tint = wood;
			spar(b, foot, head, 2.6f, 2.6f);
			b.tint = shoe;
			spar(b, mix3(foot, head, 0.84f), mix3(foot, head, 0.99f), 2.95f, 2.95f);
		}
	b.tint = toned(wood, 0.85f);
	b.box(-11.0f, 11.0f, -10.0f, -7.4f, 18.0f, 19.4f);
	b.box(-11.0f, 11.0f, 7.4f, 10.0f, 18.0f, 19.4f);
	b.use(toned(wood, 1.05f));
	repeat(b, kFore * 4.04f, 6);
	b.box(-12.1f, -8.12f, -10.9f, 10.9f, 19.3f, 20.6f);
	b.use(wood);
	bar(b, { x, -y, 8.0f }, { x, y, 17.0f }, 0.32f);
	bar(b, { -x, y, 8.0f }, { -x, -y, 17.0f }, 0.32f);
	if (hit)
	{
		b.ruin = 0.0f;
		b.fit = [](V3 p) { // it leans over the leg that gave, dented in front
			const float t = std::max(p.z - 20.5f, 0.0f), d = p.x > 0.0f && t > 0.0f ? 1.6f * std::sin(std::min(t / 21.7f, 1.0f) * 3.1416f) : 0.0f;
			return V3{ p.x * (1.0f - 0.07f * d) - t * 0.17f, p.y + t * 0.10f, p.z };
		};
	}
	const int sides = 14, ribs = 17;
	const float z0 = 20.6f, high = 21.7f / static_cast<float>(ribs);
	b.tint = { 0.065f, 0.055f, 0.05f, 0.8f, 0.2f };
	b.turned(kUp * z0, kUp * 42.3f, { { 0.0f, 9.7f }, { 0.25f, 9.7f }, { 0.5f, 9.7f }, { 0.75f, 9.7f }, { 1.0f, 9.7f } }, sides, false);
	const Tint tin[3] = { { 0.40f, 0.38f, 0.365f, 0.55f, 0.3f, Plaster }, { 0.36f, 0.305f, 0.275f, 0.6f, 0.3f, Plaster }, { 0.44f, 0.42f, 0.40f, 0.5f, 0.3f, Plaster } };
	for (int k = 0; k < 3; ++k)
	{
		b.stamps.clear();
		for (int i = k; i < ribs; i += 3)
			b.stamps.push_back({ b.part, kUp * (high * static_cast<float>(i - k)) });
		b.tint = tin[k];
		const V3 low = kUp * (z0 + high * static_cast<float>(k));
		b.turned(low, low + kUp * high, { { 0.18f, 9.7f }, { 0.38f, 10.2f }, { 0.62f, 10.2f }, { 0.82f, 9.7f } }, sides, false);
	}
	b.use({ 0.31f, 0.25f, 0.19f, 0.7f, 0.2f, Plaster });
	b.turned(kUp * 42.1f, kUp * 44.7f, { { 0.0f, 10.0f }, { 0.12f, 10.6f }, { 0.25f, 10.4f }, { 0.75f, 4.6f } }, sides, false);
	b.tint = { 0.55f, 0.51f, 0.37f, 0.7f, 0.1f, Plaster };
	b.turned(kUp * 42.1f, kUp * 44.7f, { { 0.75f, 4.6f }, { 0.95f, 1.2f }, { 1.0f, 0.0f } }, sides, false);
	b.fit = nullptr;
	b.tint = shoe; // the way down
	b.turned({ 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 19.4f }, { { 0.0f, 0.55f }, { 1.0f, 0.55f } }, 7, false);
	b.use(wood);
	charred(b, 0.4f);
}

// ---- And ----

// A pump over a shaft: its block, the head on struts, the rods that go down.
void shaftPump(Builder &b)
{
	prop(b, 0.12f);
	battered(b, 0.035f, 0.05f);
	const Tint cream = { 0.53f, 0.47f, 0.41f, 0.7f, 0.1f, Plaster, 0.38f, 0.24f, 0.16f }, brown = { 0.33f, 0.21f, 0.115f, 0.75f, 0.2f }, ochre = { 0.45f, 0.315f, 0.13f, 0.7f, 0.1f, Plaster, 0.30f, 0.18f, 0.08f };
	b.tint = cream;
	b.box(-2.9f, 6.2f, -6.3f, 6.3f, -0.8f, 1.7f, 0.25f);
	b.plate({ { -4.8f, -5.4f }, { 1.8f, -5.4f }, { 1.8f, 5.4f }, { -4.8f, 5.4f } }, 1.7f, 4.5f, 0.0f, 0.9f);
	b.tint = { 0.035f, 0.03f, 0.03f, 0.9f };
	b.box(-3.2f, 0.2f, -2.4f, 2.4f, 4.4f, 4.6f);
	b.box(3.0f, 4.6f, -2.8f, -1.2f, 1.7f, 1.8f);
	b.tint = brown;
	at(b, { { 5.6f, -5.5f, 1.7f }, { 5.6f, 5.5f, 1.7f }, { 2.6f, 5.5f, 1.7f }, { 2.6f, -5.5f, 1.7f } });
	b.turned({ 5.6f, -5.5f, 1.7f }, { 5.6f, -5.5f, 2.1f }, { { 0.0f, 0.42f }, { 1.0f, 0.36f } }, 6);
	b.use(toned(brown, 0.9f)); // the flywheel behind
	b.turned({ -4.6f, 0.0f, 2.3f }, { -6.1f, 0.0f, 2.3f }, { { 0.0f, 1.0f }, { 0.4f, 1.0f }, { 0.4f, 2.1f }, { 1.0f, 2.1f }, { 1.0f, 1.2f }, { 0.85f, 1.2f }, { 0.85f, 0.0f } }, 12, false);
	b.tint = kOldIron;
	for (int i = 0; i < 4; ++i)
		spar(b, { -5.95f, 1.7f * std::cos(1.5708f * static_cast<float>(i)), 2.3f + 1.7f * std::sin(1.5708f * static_cast<float>(i)) }, { -5.95f, 0.0f, 2.3f }, 0.3f, 0.2f);
	b.tint = ochre; // its head
	b.box(-5.3f, -0.5f, -1.8f, 1.8f, 13.8f, 17.6f, 0.2f);
	b.tint = toned(ochre, 0.65f);
	for (float z : { 14.6f, 15.7f, 16.8f })
		b.box(-5.45f, -0.35f, -1.9f, 1.9f, z - 0.14f, z + 0.14f);
	b.tint = brown;
	for (float sx : { 0.0f, 1.0f })
		for (float sy : { 1.0f, -1.0f })
			spar(b, { 1.0f - 4.6f * sx, sy * 3.0f, 4.2f }, { -2.2f - 1.4f * sx, sy * 1.0f, 14.0f }, 0.5f, 0.5f);
	b.rod({ -2.9f, 0.0f, 2.0f }, { -2.9f, 0.0f, 14.0f }, 0.4f, 6);
	b.tint = { 0.52f, 0.34f, 0.17f, 0.6f, 0.2f };
	hose(b, { { 0.4f, 1.2f, 4.2f }, { 0.6f, 1.2f, 8.0f }, { -0.9f, 0.9f, 10.4f }, { -1.2f, 0.7f, 13.9f } }, 0.4f, 6);
	b.tint = brown; // down the shaft
	b.turned({ 0.8f, 0.0f, -0.7f }, { 0.8f, 0.0f, -46.5f }, { { 0.0f, 0.42f }, { 1.0f, 0.2f } }, 5);
	b.turned({ 2.0f, -5.0f, -0.7f }, { 4.0f, -14.0f, -46.0f }, { { 0.0f, 0.36f }, { 1.0f, 0.1f } }, 4);
	b.turned({ 2.0f, 5.0f, -0.7f }, { 4.0f, 14.0f, -46.0f }, { { 0.0f, 0.36f }, { 1.0f, 0.1f } }, 4);
	b.turned({ -2.6f, 0.0f, -0.7f }, { -5.6f, 0.0f, -46.0f }, { { 0.0f, 0.36f }, { 1.0f, 0.1f } }, 4);
	b.use(cream);
	charred(b, 0.65f);
}
// Money dropped from the air: seen from anywhere. Its lamps blink, each hidden and shown by the game.
void moneyCrate(Builder &b)
{
	b.metre = 0.11f;
	b.on("BOX01", "BOX01");
	const Tint pallet = { 0.58f, 0.46f, 0.27f, 0.85f, 0.0f, Wood }, blue = { 0.13f, 0.36f, 0.48f, 0.4f }, pale = { 0.40f, 0.60f, 0.68f, 0.35f }, edge = { 0.80f, 0.87f, 0.90f, 0.35f }, strap = { 0.60f, 0.50f, 0.32f, 0.85f }, sign = { 0.93f, 0.94f, 0.93f, 0.45f };
	b.tint = pallet;
	repeat(b, kLeft * 4.86f, 5);
	b.box(-10.3f, 10.3f, -11.9f, -7.55f, 1.1f, 1.9f);
	b.tint = toned(pallet, 0.7f);
	repeat(b, kFore * 9.1f, 3);
	b.box(-10.2f, -8.0f, -11.8f, 11.8f, 0.0f, 1.1f);
	const float x = 7.6f, y = 9.7f, z0 = 1.9f, z1 = 12.1f, m = (z0 + z1) * 0.5f;
	b.use(blue);
	b.box(-x + 0.4f, x - 0.4f, -y + 0.4f, y - 0.4f, z0, z1 - 0.2f);
	b.tint = pale;
	b.stamps.clear();
	for (float sx : { 0.0f, -7.3f })
		for (float sy : { 0.0f, -9.4f })
			b.stamps.push_back({ b.part, { sx, sy, 0.0f } });
	b.box(0.6f, 6.7f, 0.75f, 8.65f, z1 - 0.2f, z1 + 0.12f, 0.12f);
	b.use(edge); // white all along its edges
	b.frame(-x, x, -y, y, z1 - 0.8f, 0.95f, 1.1f);
	b.frame(-x, x, -y, y, z0, 0.9f, 0.9f);
	at(b, { { x, y, 0.0f }, { -x + 0.95f, y, 0.0f }, { x, -y + 0.95f, 0.0f }, { -x + 0.95f, -y + 0.95f, 0.0f } });
	b.box(x - 0.95f, x, y - 0.95f, y, z0 + 0.9f, z1 - 0.8f);
	for (float s : { 1.0f, -1.0f })
	{
		b.use(toned(blue, 1.45f)); // ribs at its short sides
		std::vector<V3> ribs;
		for (float o : { -5.6f, -3.9f, -2.2f, 2.2f, 3.9f, 5.6f })
			ribs.push_back({ o, s * (y - 0.4f), m });
		at(b, ribs);
		b.plaque(ribs[0], s > 0.0f ? kOnLeft : kFore, kUp, 0.75f, z1 - z0 - 1.9f, 0.3f);
		b.use(sign); // what it is worth
		const V3 right = s > 0.0f ? kOnFront : kOnBack;
		for (float o : { 4.7f, -4.7f })
		{
			const V3 p = { s * (x - 0.4f), o, m - 0.1f };
			for (float k : { -1.0f, 0.0f, 1.0f })
				b.plaque(p + kUp * (2.5f * k), right, kUp, 3.9f, 1.0f, 0.3f);
			b.plaque(p - right * 1.45f + kUp * 1.25f, right, kUp, 1.0f, 1.55f, 0.3f);
			b.plaque(p + right * 1.45f - kUp * 1.25f, right, kUp, 1.0f, 1.55f, 0.3f);
			b.plaque(p, right, kUp, 0.8f, 7.6f, 0.38f);
		}
	}
	b.use(strap); // straps both ways over it
	b.box(-x - 0.2f, x + 0.2f, -0.65f, 0.65f, z1 + 0.05f, z1 + 0.42f);
	b.box(-0.65f, 0.65f, -y - 0.2f, y + 0.2f, z1 + 0.05f, z1 + 0.42f);
	for (float s : { 1.0f, -1.0f })
	{
		spar(b, { s * (x + 0.15f), 0.0f, z1 + 0.3f }, { s * (x + 1.9f), 0.0f, z0 - 0.1f }, 1.3f, 0.35f);
		spar(b, { 0.0f, s * (y + 0.15f), z1 + 0.3f }, { 0.0f, s * (y + 1.4f), z0 - 0.1f }, 1.3f, 0.35f);
	}
	b.tint = kGunmetal;
	b.box(-0.9f, 0.9f, -0.9f, 0.9f, z1 + 0.42f, z1 + 0.6f);
	static const struct { const char *name; float x, y; } lamps[4] = { { "REDLIGHT01", 6.7f, -8.8f }, { "REDLIGHT02", -6.8f, -8.8f }, { "REDLIGHT03", -6.8f, 8.9f }, { "REDLIGHT04", 6.7f, 8.9f } };
	for (const auto &l : lamps)
	{
		b.tint = kGunmetal;
		b.turned({ l.x, l.y, z1 }, { l.x, l.y, z1 + 0.55f }, { { 0.0f, 1.05f }, { 1.0f, 0.95f } }, 8);
		b.tint = { 0.62f, 0.04f, 0.03f, 0.2f }; // red glass, lit or not
		b.turned({ l.x, l.y, z1 + 0.5f }, { l.x, l.y, z1 + 1.6f }, { { 0.0f, 0.78f }, { 0.5f, 0.78f }, { 0.85f, 0.5f }, { 1.0f, 0.0f } }, 8, false);
	}
	for (const auto &l : lamps)
	{
		b.on(l.name, l.name, l.name, Light);
		b.tint = { 0.95f, 0.10f, 0.05f, 0.2f, 0.0f, Glow };
		b.turned({ l.x, l.y, z1 + 0.5f }, { l.x, l.y, z1 + 1.7f }, { { 0.0f, 0.9f }, { 0.5f, 0.9f }, { 0.85f, 0.58f }, { 1.0f, 0.0f } }, 8);
	}
}
}

const std::vector<Design> &designsYardProps()
{
	static const std::vector<Design> s_designs = {
		// Walls
		bright(1.0f, { "pmwalcmnt1", {}, {}, {}, cementWall, false, true, 512u }),
		bright(1.0f, { "pmwalcmnt2", {}, {}, {}, ribbedWall, false, true, 512u }),
		bright(1.47f, { "pmwallbrk1", {}, {}, {}, brickOrange, false, true, 512u }),
		bright(1.12f, { "pmwallbrk2", {}, {}, {}, brickTan, false, true, 512u }),
		bright(1.11f, { "pmwallbrk3", {}, {}, {}, brickRose, false, true, 512u }),
		bright(1.14f, { "pmwallbrk4", {}, {}, {}, brickSlate, false, true, 512u }),
		bright(1.31f, { "pmwallbrk5", {}, {}, {}, brickSlateRuin, false, true, 512u }),
		bright(1.24f, { "pmwallstn1", {}, {}, {}, whiteWall, false, true, 512u }),
		bright(1.0f, { "pmwalstn1e", {}, {}, {}, whiteColumn, false, true, 256u }),
		bright(1.47f, { "pmwallstn2", {}, {}, {}, stoneRed, false, true, 512u }),
		bright(1.35f, { "pmwallstn3", {}, {}, {}, stoneBrown, false, true, 512u }),
		bright(1.43f, { "pmwallstn4", {}, {}, {}, stonePlum, false, true, 512u }),
		bright(1.72f, { "pmwallstn5", {}, {}, {}, greenWall, false, true, 512u }),
		bright(1.27f, { "pmwallstn6", {}, {}, {}, stoneSand, false, true, 512u }),
		bright(1.45f, { "pmwallstn6_a", {}, { "pmwallstn6_ad" }, {}, stoneSandArch, false, false, 512u }),
		bright(1.18f, { "pmwallstn6_c", {}, { "pmwallstn6_cd" }, {}, stoneSandCorner, false, false, 256u }),
		bright(1.23f, { "pmwalarcd1", {}, {}, {}, clayArch, false, false, 512u }),
		bright(1.20f, { "pmwalarcd2", {}, {}, {}, clayTwoPeaks, false, false, 512u }),
		bright(1.23f, { "pmwalarcd3", {}, {}, {}, clayDip, false, false, 512u }),
		bright(1.15f, { "pmwalarcd4", {}, {}, {}, clayFall, false, false, 512u }),
		bright(1.32f, { "pmwalarcd5", {}, {}, {}, clayRise, false, false, 512u }),
		// Fences
		bright(0.89f, { "pmwallchn1", {}, {}, {}, linkFenceFromPost, false, false, 256u }),
		bright(0.96f, { "pmwallchnt", {}, { "pmwallchn1_d" }, {}, linkFenceSigned, false, false, 512u }),
		bright(1.55f, { "pmwallchn4", {}, { "pmwallchn4_d" }, {}, linkFenceCoil, false, false, 256u }),
		bright(1.0f, { "pmwallchn5", {}, { "pmwallchn5_d" }, {}, linkFenceBarbedBlue, false, false, 256u }),
		bright(1.59f, { "pmwallchn6", {}, { "pmwallchn6_d" }, {}, linkFenceBarbedPale, false, false, 256u }),
		bright(1.10f, { "pmwallwd1", {}, {}, {}, boardWall, false, true, 512u }),
		bright(1.38f, { "pmwallwd2", {}, {}, {}, redPalings, false, true, 512u }),
		bright(1.42f, { "pmwalpckt1", {}, { "pmwalpckt1_d" }, {}, whitePalings, false, false, 256u }),
		bright(1.05f, { "pmwalpckt2", {}, {}, {}, blueRailings, false, true, 256u }),
		// Goods
		bright(1.90f, { "pmcontainr1", {}, {}, {}, containerRed, false, true, 1024u }),
		bright(1.99f, { "pmcontainr2", {}, {}, {}, containerBlue, false, true, 1024u }),
		bright(2.02f, { "pmcontainr3", {}, {}, {}, containerGreen, false, true, 1024u }),
		bright(1.20f, { "pmcrat01", {}, {}, {}, marketBox, false, false, 512u }),
		bright(1.14f, { "pmcrat02", {}, {}, {}, grainBin, false, false, 256u }),
		bright(0.95f, { "pmcrates01", {}, {}, {}, cratesOnPallet, false, false, 512u }),
		bright(1.07f, { "pmcrates03", {}, {}, {}, shippedCrates, false, true, 512u }),
		bright(1.36f, { "pmbarrel", {}, { "pmbarrel_d" }, {}, yellowBarrel, false, false, 256u }),
		bright(1.06f, { "pmbarrels02", {}, { "pmbarrels02_d" }, {}, wineBarrel, false, false, 256u }),
		bright(1.56f, { "pmbundle", {}, { "pmbundle_d" }, {}, sheaf, false, false, 256u }),
		bright(1.09f, { "pmcargonet", {}, { "pmcargonet_d" }, {}, nettedGoods, false, false, 256u }),
		bright(0.75f, { "pmcrgonet", {}, { "pmcrgonet_d" }, {}, ropeNet, true, false, 128u }),
		bright(1.62f, { "pmhaypile", {}, { "pmhaypile_d" }, {}, hayPile, false, false, 512u }),
		bright(1.61f, { "pmhaystack", {}, { "pmhaystack_d" }, {}, hayBales, false, false, 512u }),
		// Farms, building sites and camps
		bright(1.10f, { "pmcart01", {}, {}, {}, handCart, false, false, 512u }),
		bright(1.16f, { "pmclete", {}, {}, {}, bollards, false, true, 256u }),
		bright(1.06f, { "pmctrslpy", {}, {}, {}, buildersPile, false, true, 512u }),
		bright(1.13f, { "pmbalbeam", {}, { "pmbalbeam_d" }, {}, trunkFence, false, false, 256u }),
		bright(1.0f, { "pmwdswhrs", {}, { "pmwdswhrs_d" }, {}, sawHorse, false, false, 256u }),
		bright(1.0f, { "pmbampltr", {}, { "pmbampltr_d" }, {}, bambooTower, false, false, 512u }),
		bright(1.61f, { "pmclthln", {}, {}, {}, washing, true, false, 512u }),
		bright(1.36f, { "pmdrum", {}, {}, {}, concreteBlock, false, true, 512u }),
		bright(1.04f, { "pmmoab", {}, {}, {}, greatBomb, true, false, 512u }),
		bright(1.40f, { "pmmsleche", {}, {}, {}, rocketRack, false, true, 512u }),
		bright(1.82f, { "pmobstire", {}, { "pmobstire_d" }, {}, tyreObstacle, true, false, 256u }),
		bright(1.0f, { "pm_wdwgn", {}, {}, {}, oldWagon, false, false, 512u }),
		bright(0.95f, { "pmhangman", {}, {}, {}, gallows, false, true, 512u }),
		bright(1.30f, { "pmouthous", {}, { "pmouthous_d" }, {}, boardHut, false, false, 512u }),
		bright(1.40f, { "pmouthouse01", {}, {}, {}, plasticPrivy, false, true, 512u }),
		bright(1.0f, { "pmouthouse02", {}, {}, {}, plankPrivy, false, true, 512u }),
		bright(1.31f, { "pmpowpit", {}, { "pmpowpit_d" }, {}, prisonPit, true, false, 512u }),
		bright(1.05f, { "pmrailtie", {}, { "pmrailtie_d" }, {}, sleepers, false, false, 512u }),
		bright(1.31f, { "pmropecoil", {}, { "pmropecoil_d" }, {}, ropeCoil, true, false, 256u }),
		bright(1.50f, { "pmscare", {}, { "pmscare_d" }, {}, scarecrow, true, false, 256u }),
		bright(0.93f, { "pmtent01", {}, {}, {}, patchedAwning, false, false, 512u }),
		bright(2.35f, { "pmtorch", {}, { "pmtorch_d" }, {}, torch, true, false, 128u }),
		bright(1.30f, { "pmtrough", {}, { "pmtrough_d" }, {}, feedTrough, true, false, 256u }),
		bright(1.28f, { "pmtrtrrack", {}, { "pmtrtrrack_d" }, {}, bench, true, false, 512u }),
		bright(0.93f, { "pmwinevat", {}, { "pmwinevat_d" }, {}, wineVat, true, false, 512u }),
		// Tanks
		bright(1.26f, { "pmoilsttk", {}, {}, {}, oilTank, false, true, 1024u }),
		bright(1.18f, { "pmwtrsttk", {}, {}, {}, waterTank, false, true, 1024u }),
		bright(1.28f, { "pmgsstgtk01", {}, {}, {}, gasTank, false, true, 1024u }),
		bright(1.27f, { "pmgsstgtk02", {}, {}, {}, gasBall, false, true, 1024u }),
		bright(1.34f, { "pmfueltnk", {}, {}, {}, fuelTrailer, false, true, 1024u }),
		bright(1.44f, { "pmdrnpipe", {}, {}, {}, drain, false, false, 512u }),
		bright(0.88f, { "pmwtrtwr", { "pmwtrtwr02" }, { "pmwtrtwr_d", "pmwtrtwr02_d" }, {}, waterTower, false, false, 512u }),
		bright(1.46f, { "pmpump", {}, { "pmpump_d" }, {}, shaftPump, false, false, 256u }),
		bright(1.13f, { "pmuncrate03", {}, {}, {}, moneyCrate, true, false, 512u }),
	};
	return s_designs;
}

}
}
}
