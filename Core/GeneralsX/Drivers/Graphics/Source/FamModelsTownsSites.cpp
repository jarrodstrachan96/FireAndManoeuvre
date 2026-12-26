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

// FILE: FamModelsTownsSites.cpp ////////////////////////////////////////////////////
// Fire & Manoeuvre: launch sites, harbours, dams, bridges; see FamModel.h.
/////////////////////////////////////////////////////////////////////////////////

// GeneralsX @feature Jarrod Strachan 24/12/2026 New models: launch sites, harbours, dams, bridges.
#include "FamModelKitTowns.h"

namespace GeneralsX
{
namespace Graphics
{
namespace FamModel
{
namespace
{
// ---- What works and harbours are put together from ----

const Tint kDarkSteel = { 0.115f, 0.12f, 0.135f, 0.5f, 0.3f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.25f }, kZinc = { 0.52f, 0.54f, 0.56f, 0.45f, 0.4f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.2f }, kWhitePole = { 0.72f, 0.73f, 0.74f, 0.4f, 0.1f, Smooth },
	kGreyConcrete = { 0.40f, 0.395f, 0.375f, 0.9f, 0.0f, Concrete }, kPaleConcrete = { 0.60f, 0.59f, 0.55f, 0.9f, 0.0f, Concrete }, kCabinet = { 0.27f, 0.35f, 0.31f, 0.5f, 0.2f, Sheet, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f }, kPink = { 0.52f, 0.43f, 0.41f, 0.9f, 0.0f, Concrete },
	kOldScaffold = { 0.34f, 0.27f, 0.18f, 0.75f, 0.2f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f }, kGreenScaffold = { 0.34f, 0.44f, 0.36f, 0.7f, 0.2f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.45f };

inline float along(float a, float b, float t) { return a + (b - a) * t; }
// Long thin faces are cut into pieces beforehand where a ruin bends them: cut by halves, as others are, they
// would come out in ten times as many. The skin has them in one.
bool bending(const Builder &b) { return b.ruin > 0.0f && b.rooted && b.polys == nullptr; }
const float kPiece = 6.2f;
float length(V3 a) { return std::sqrt(dot(a, a)); }
void quad(Builder &b, const Ring &p)
{
	const V3 both = cross(p[1] - p[0], p[2] - p[0]) + cross(p[2] - p[0], p[3] - p[0]);
	const float wide = std::max(length(p[1] - p[0]), length(p[2] - p[3])), high = std::max(length(p[3] - p[0]), length(p[2] - p[1])), most = std::max(wide, high), thin = length(both) * 0.5f / std::max(most, 1e-6f);
	const bool lies = wide > high;
	if (!bending(b) || most <= kPiece || thin > 4.8f)
	{
		b.face(p);
		return;
	}
	V3 out = b.turnedTo(both);
	if (dot(out, out) < 1e-12f)
		return;
	out = unit(out);
	if (b.structure && out.z < -0.97f && b.origin.z + b.turnedTo(p[0]).z < 2.0f)
		return;
	const int id = b.chart++;
	const bool level = std::fabs(out.z) > (b.tint.kind == Boards || b.tint.kind == Tiles || b.tint.kind == Scrap ? 0.995f : 0.9f); // (as face() lays them on the skin)
	const V3 v = level ? unit(cross(out, unit(V3{ 1.0f, 0.0f, 0.0f } - out * out.x))) : unit(V3{ 0.0f, 0.0f, 1.0f } - out * out.z), u = cross(v, out);
	P2 at[4];
	float x0 = 1e9f, y0 = 1e9f, w = 0.0f, h = 0.0f;
	for (int i = 0; i < 4; ++i)
	{
		const V3 c = b.origin + b.turnedTo(p[static_cast<size_t>(i)]);
		at[i] = { dot(c, u), dot(c, v) };
		x0 = std::min(x0, at[i].x);
		y0 = std::min(y0, at[i].y);
	}
	for (P2 &q : at)
	{
		q = { q.x - x0, q.y - y0 };
		w = std::max(w, q.x);
		h = std::max(h, q.y);
	}
	const int n = static_cast<int>(std::ceil(most / std::min(std::sqrt(41.0f - thin * thin), kPiece)));
	auto flatMix = [](P2 a, P2 c, float t) { return P2{ along(a.x, c.x, t), along(a.y, c.y, t) }; };
	for (int i = 0; i < n; ++i)
	{
		const float t0 = static_cast<float>(i) / static_cast<float>(n), t1 = static_cast<float>(i + 1) / static_cast<float>(n);
		const std::vector<P2> on = lies ? std::vector<P2>{ flatMix(at[0], at[1], t0), flatMix(at[0], at[1], t1), flatMix(at[3], at[2], t1), flatMix(at[3], at[2], t0) } : std::vector<P2>{ flatMix(at[0], at[3], t0), flatMix(at[1], at[2], t0), flatMix(at[1], at[2], t1), flatMix(at[0], at[3], t1) };
		const Builder::Band band = { id, w, h, &on };
		b.face(lies ? Ring{ mix3(p[0], p[1], t0), mix3(p[0], p[1], t1), mix3(p[3], p[2], t1), mix3(p[3], p[2], t0) } : Ring{ mix3(p[0], p[3], t0), mix3(p[1], p[2], t0), mix3(p[1], p[2], t1), mix3(p[0], p[3], t1) }, nullptr, &band);
	}
}
// The builder's own loft, block and box, with such faces.
void skinOf(Builder &b, const std::vector<Ring> &rings, bool capFirst = true, bool capLast = true)
{
	++b.shape;
	auto cap = [&](const Ring &r) { if (r.size() == 4u) quad(b, r); else b.face(r); };
	const size_t n = rings[0].size();
	for (size_t r = 0; r + 1 < rings.size(); ++r)
		for (size_t i = 0; i < n; ++i)
			quad(b, { rings[r][i], rings[r][(i + 1) % n], rings[r + 1][(i + 1) % n], rings[r + 1][i] });
	if (capFirst)
		cap(Ring(rings.front().rbegin(), rings.front().rend()));
	if (capLast)
		cap(rings.back());
}
void block(Builder &b, std::vector<Ring> rings, bool capFirst = true, bool capLast = true)
{
	Builder::orient(rings);
	skinOf(b, rings, capFirst, capLast);
}
void box(Builder &b, float x0, float x1, float y0, float y1, float z0, float z1, bool bottom = true, bool top = true) { skinOf(b, { rectAt(x0, x1, y0, y1, z0), rectAt(x0, x1, y0, y1, z1) }, bottom, top); }
// Walls with a roof sunk behind a parapet, capped; as walled() of the towns, for the long ones.
void parapeted(Builder &b, const Line &plan, float z0, float z1, Tint wall, Tint roof, Tint cap, float sink = 1.6f, float thick = 1.2f, bool cover = true)
{
	b.tint = wall;
	skinOf(b, { flat(plan, z0), flat(plan, z1 - 0.7f) }, false, false);
	b.tint = cap;
	skinOf(b, { flat(plan, z1 - 0.8f), flat(grown(plan, 0.45f), z1 - 0.7f), flat(grown(plan, 0.45f), z1), flat(grown(plan, -thick), z1), flat(grown(plan, -thick), z1 - sink) }, false, false);
	b.tint = roof;
	++b.shape;
	if (cover)
		b.face(flat(grown(plan, -thick), z1 - sink));
}
// A thin member, open at its ends.
void strut(Builder &b, V3 from, V3 to, float r, int sides = 4)
{
	const V3 d = to - from;
	const float length = std::sqrt(dot(d, d));
	if (!bending(b) || length <= kPiece)
	{
		b.turned(from, to, { { 0.0f, r }, { 1.0f, r } }, sides, false);
		return;
	}
	const V3 axis = unit(d), s = unit(cross(std::fabs(axis.z) > 0.9f ? kFore : kUp, axis)), t = cross(axis, s);
	auto way = [&](int i) { const float q = 6.2831853f * static_cast<float>(i % sides) / static_cast<float>(sides); return s * std::cos(q) + t * std::sin(q); };
	const int n = static_cast<int>(std::ceil(length / kPiece)), id = b.chart++;
	const float step = 6.2831853f * r / static_cast<float>(sides);
	++b.shape;
	for (int i = 0; i < sides; ++i)
	{
		const V3 a = way(i), c = way(i + 1);
		const float x0 = step * static_cast<float>(i), x1 = x0 + step;
		const std::vector<V3> round = { a, c, c, a };
		for (int k = 0; k < n; ++k)
		{
			const float t0 = static_cast<float>(k) / static_cast<float>(n), t1 = static_cast<float>(k + 1) / static_cast<float>(n);
			const std::vector<P2> on = { { x0, t0 * length }, { x1, t0 * length }, { x1, t1 * length }, { x0, t1 * length } };
			const Builder::Band band = { id, step * static_cast<float>(sides), length, &on };
			b.face({ from + d * t0 + a * r, from + d * t0 + c * r, from + d * t1 + c * r, from + d * t1 + a * r }, &round, &band);
		}
	}
}
// A pole with a round head.
void pole(Builder &b, V3 from, V3 to, float r, int sides = 8)
{
	strut(b, from, to, r, sides);
	b.turned(to, to + unit(to - from) * (r * 1.2f), { { 0.0f, r }, { 1.0f, r * 0.4f } }, sides);
}
// A girder of four chords from one ring of corners to another, braced across every bay and side; crossed: both ways.
void lattice(Builder &b, const Ring &from, const Ring &to, int bays, float r, float thin, bool crossed = false)
{
	auto at = [&](size_t i, int k) { return mix3(from[i % from.size()], to[i % to.size()], static_cast<float>(k) / static_cast<float>(bays)); };
	const size_t n = from.size();
	for (size_t i = 0; i < n; ++i)
		strut(b, from[i], to[i], r);
	for (int k = 0; k <= bays; ++k)
		for (size_t i = 0; i < n; ++i)
		{
			strut(b, at(i, k), at(i + 1u, k), thin);
			if (k == bays)
				continue;
			const bool back = (k + static_cast<int>(i)) & 1;
			strut(b, at(back ? i + 1u : i, k), at(back ? i : i + 1u, k + 1), thin);
			if (crossed)
				strut(b, at(back ? i : i + 1u, k), at(back ? i + 1u : i, k + 1), thin);
		}
}
// A handrail along several corners: two rails, posts every so far.
void handrail(Builder &b, const Ring &way, float h, float gap, Tint iron = kDarkSteel, float r = 0.2f)
{
	b.tint = iron;
	for (size_t i = 0; i + 1 < way.size(); ++i)
	{
		const V3 d = way[i + 1] - way[i];
		const float l = std::sqrt(dot(d, d));
		const int n = std::max(static_cast<int>(std::lround(l / gap)), 1);
		const std::vector<Stamp> was = b.stamps;
		for (float z : { 0.52f, 1.0f })
			strut(b, way[i] + kUp * (h * z), way[i + 1] + kUp * (h * z), r);
		b.stamps.clear();
		for (const Stamp &s : was)
			for (int k = 0; k < n + (i + 2 == way.size() ? 1 : 0); ++k)
				b.stamps.push_back({ s.part, s.move + s.way(b.turnedTo(d * (static_cast<float>(k) / static_cast<float>(n)))), s.flip, s.across });
		strut(b, way[i], way[i] + kUp * (h * 1.02f), r * 1.2f);
		b.stamps = was;
	}
}
// Steps of iron between two points, so wide to that side: cheeks, treads, rails on both.
void steps(Builder &b, V3 from, V3 to, V3 wide, Tint iron = kZinc, float rail = 4.2f, float rise = 1.5f)
{
	const V3 d = to - from, n = unit(cross(wide, d)) * 0.5f, t = unit(wide) * 0.16f, flatWay = unit(V3{ d.x, d.y, 0.0f });
	b.tint = iron;
	for (float k : { 0.0f, 1.0f })
	{
		const V3 p = from + wide * k, q = to + wide * k;
		block(b, { { p - n - t, p + n - t, p + n + t, p - n + t }, { q - n - t, q + n - t, q + n + t, q - n + t } });
		strut(b, p + kUp * rail, q + kUp * rail, 0.2f);
		strut(b, p + kUp * (rail * 0.5f), q + kUp * (rail * 0.5f), 0.14f);
		for (float s : { 0.03f, 0.5f, 0.97f })
			strut(b, p + d * s, p + d * s + kUp * rail, 0.2f);
	}
	const int count = std::max(static_cast<int>(std::fabs(d.z) / rise), 3);
	const std::vector<Stamp> was = b.stamps;
	repeat(b, d * (1.0f / static_cast<float>(count)), count);
	const float w = std::sqrt(dot(wide, wide));
	b.plaque(from + d * (0.5f / static_cast<float>(count)) + wide * 0.5f, flatWay, cross(kUp, flatWay), 1.3f, w, 0.22f);
	b.stamps = was;
}
// Lamps that warn aircraft: a red ball that shines.
void warningLamp(Builder &b, V3 at, float r = 0.9f)
{
	b.tint = kRed;
	b.turned(at - kUp * r, at + kUp * r, { { 0.0f, r * 0.5f }, { 0.3f, r }, { 0.7f, r }, { 1.0f, r * 0.4f } }, 6);
	const float s = r * 1.15f;
	shining(b, { 1.0f, 0.12f, 0.08f }, [&] {
		b.turned(at - kUp * s, at + kUp * s, { { 0.0f, s * 0.5f }, { 0.3f, s }, { 0.7f, s }, { 1.0f, s * 0.4f } }, 6);
	});
}
// Small lamps on poles that light a yard or a deck.
void floodlight(Builder &b, V3 foot, float h, V3 way)
{
	b.tint = kZinc;
	b.turned(foot, foot + kUp * h, { { 0.0f, 0.36f }, { 1.0f, 0.22f } }, 6, false);
	const V3 right = cross(kUp, unit(way)), face = unit(unit(way) - kUp * 0.7f), up = cross(face, right), o = foot + kUp * h;
	b.tint = kDarkSteel;
	b.plaque(o, right, up, 2.6f, 1.6f, 0.7f, 0.12f);
	b.plaque(o, right * -1.0f, up, 2.4f, 1.4f, 0.4f, 0.3f);
	b.tint = kLamp;
	sheet(b, o + face * 0.74f, right, up, 2.2f, 1.2f);
	shining(b, { 1.0f, 0.95f, 0.80f }, [&] { sheet(b, o + face * 0.80f, right, up, 2.2f, 1.2f); });
}

// ---- The launch site ----

// A dish that looks straight up, on a round tower of brick with stairs up its back.
void skyDish(Builder &b, float x, float y)
{
	const Tint brick = { 0.46f, 0.42f, 0.38f, 0.92f, 0.0f, Brick, 0.33f, 0.30f, 0.28f }, red = { 0.27f, 0.135f, 0.115f, 0.9f, 0.0f, Brick, 0.20f, 0.12f, 0.10f };
	auto ring = [&](float r, float z) { return flat(around(x, y, r, 12, 15.0f), z); };
	b.tint = brick;
	b.loft({ ring(10.0f, 0.0f), ring(10.0f, 35.0f), ring(7.4f, 41.0f) }, false, false);
	b.tint = kGreyConcrete;
	b.loft({ ring(11.2f, -0.2f), ring(11.0f, 1.8f), ring(9.9f, 2.4f) }, false, false);
	b.tint = red;
	for (float z : { 10.6f, 21.4f, 31.8f })
		b.loft({ ring(9.9f, z - 0.2f), ring(10.55f, z), ring(10.55f, z + 2.7f), ring(9.9f, z + 2.9f) }, false, false);
	b.loft({ ring(7.3f, 40.4f), ring(8.2f, 40.7f), ring(8.2f, 43.0f), ring(3.0f, 43.4f) }, false, false);
	b.tint = kBore; // slits all round
	b.stamps.clear();
	for (float z : { 0.0f, 10.8f, 21.4f })
		b.stamps.push_back({ b.part, { 0.0f, 0.0f, z } });
	for (float a : { 0.0f, 90.0f, 180.0f, 270.0f })
	{
		const V3 way = { std::cos(a * 0.0174533f), std::sin(a * 0.0174533f), 0.0f }, right = cross(kUp, way), o = V3{ x, y, 6.6f } + way * 9.62f;
		b.tint = kStone;
		b.plaque(o, right, kUp, 4.6f, 2.0f, 0.35f, 0.1f);
		b.tint = kPane;
		b.plaque(o + way * 0.33f, right, kUp, 3.6f, 1.1f, 0.08f);
		lit(b, o + way * 0.42f, right, kUp, 3.4f, 1.0f);
	}
	b.use(kZinc);
	b.turned({ x, y, 43.0f }, { x, y, 61.0f }, { { 0.0f, 5.0f }, { 0.08f, 5.0f }, { 0.1f, 4.0f }, { 0.72f, 4.0f }, { 0.76f, 5.4f }, { 0.92f, 5.4f }, { 1.0f, 6.6f } }, 12, false);
	b.tint = kDarkSteel; // the door in its neck, the drive's boxes
	b.box(x - 1.6f, x + 1.6f, y + 3.4f, y + 4.4f, 43.4f, 50.0f, 0.2f);
	b.box(x + 3.2f, x + 6.2f, y - 1.8f, y + 1.8f, 43.4f, 47.4f, 0.3f);
	b.tint = kCabinet;
	b.box(x - 6.4f, x - 3.4f, y - 1.5f, y + 1.5f, 43.4f, 48.4f, 0.25f);
	// The bowl: its outside with ribs, its inside in rings of panels.
	const float z0 = 60.0f, rim[7] = { 6.0f, 9.5f, 14.0f, 18.5f, 23.0f, 26.8f, 29.2f }, up[7] = { 0.0f, 1.2f, 3.6f, 6.8f, 10.9f, 15.0f, 18.6f };
	auto bowl = [&](int k, float in) { return flat(around(x, y, rim[k] - in * 0.5f, 20, 9.0f), z0 + up[k] + in * 0.8f); };
	b.plates = 0.9f;
	b.tint = { 0.40f, 0.42f, 0.45f, 0.5f, 0.3f, Sheet };
	b.loft({ bowl(0, 0.0f), bowl(1, 0.0f), bowl(2, 0.0f), bowl(3, 0.0f), bowl(4, 0.0f), bowl(5, 0.0f), bowl(6, 0.0f), bowl(6, 0.55f) }, true, false);
	for (int k = 0; k < 6; ++k)
	{
		const Ring lower = bowl(k, 0.6f), upper = bowl(k + 1, 0.6f);
		++b.shape;
		for (size_t i = 0; i < lower.size(); ++i)
		{
			const size_t j = (i + 1u) % lower.size();
			const bool dark = (k == 3 && i % 5u < 2u) || k == 1;
			b.tint = dark ? Tint{ 0.30f, 0.32f, 0.35f, 0.5f, 0.3f, Sheet } : k == 5 ? Tint{ 0.50f, 0.545f, 0.585f, 0.45f, 0.3f, Sheet } : Tint{ 0.41f, 0.44f, 0.47f, 0.5f, 0.3f, Sheet };
			b.face({ upper[i], upper[j], lower[j], lower[i] });
		}
	}
	b.plates = 1.25f;
	b.tint = kPaleConcrete;
	b.tint.kind = Smooth;
	b.turned({ x, y, z0 + 0.5f }, { x, y, z0 + 4.0f }, { { 0.0f, 6.4f }, { 0.55f, 6.4f }, { 0.6f, 5.6f }, { 0.62f, 2.4f }, { 1.0f, 1.8f } }, 12);
	b.tint = kZinc;
	for (int i = 0; i < 10; ++i) // ribs under it
	{
		const float a = 0.6283185f * static_cast<float>(i);
		auto p = [&](int k, float drop) { return V3{ x + rim[k] * std::cos(a), y + rim[k] * std::sin(a), z0 + up[k] - drop }; };
		for (int k = 0; k < 6; k += 2)
			strut(b, p(k, 0.5f), p(k + 2, 0.4f), 0.3f);
	}
	for (int k : { 2, 4 })
	{
		const Line hoop = around(x, y, rim[k] + 0.3f, 10);
		for (size_t i = 0; i < hoop.size(); ++i)
			strut(b, { hoop[i].x, hoop[i].y, z0 + up[k] - 0.8f }, { hoop[(i + 1u) % 10u].x, hoop[(i + 1u) % 10u].y, z0 + up[k] - 0.8f }, 0.24f);
	}
	// The feed on three legs.
	b.tint = kWhitePole;
	for (float a : { 0.0f, 120.0f, 240.0f })
	{
		const V3 way = { std::cos(a * 0.0174533f), std::sin(a * 0.0174533f), 0.0f }, o = { x, y, 0.0f };
		b.turned(o + way * 22.0f + kUp * (z0 + 10.2f), o + way * 5.2f + kUp * 101.0f, { { 0.0f, 0.75f }, { 1.0f, 0.55f } }, 6, false);
		strut(b, o + way * 5.2f + kUp * 101.0f, o + way * 2.0f + kUp * 101.0f, 0.6f, 6);
	}
	b.tint = { 0.50f, 0.47f, 0.45f, 0.5f, 0.2f, Sheet };
	b.turned({ x, y, 97.0f }, { x, y, 108.0f }, { { 0.0f, 1.8f }, { 0.08f, 3.2f }, { 0.68f, 3.2f }, { 0.72f, 3.5f }, { 0.78f, 3.5f }, { 0.9f, 1.8f }, { 0.92f, 0.5f }, { 1.0f, 0.4f } }, 10);
	// Stairs up the back of the tower.
	b.tint = kZinc;
	const float side = y > 0.0f ? 1.0f : -1.0f;
	steps(b, { x - 32.0f, y - 2.2f + side * 1.0f, 0.4f }, { x - 17.0f, y - 2.2f + side * 1.0f, 21.4f }, { 0.0f, 4.4f, 0.0f });
	b.tint = kZinc;
	b.box(x - 17.0f, x - 9.4f, y - 2.6f + side, y + 2.6f + side, 21.0f, 21.6f);
	handrail(b, { { x - 17.0f, y - 2.5f + side, 21.6f }, { x - 9.8f, y - 2.5f + side, 21.6f } }, 4.2f, 3.5f, kZinc);
	handrail(b, { { x - 17.0f, y + 2.5f + side, 21.6f }, { x - 9.8f, y + 2.5f + side, 21.6f } }, 4.2f, 3.5f, kZinc);
	for (float j : { -2.2f, 2.2f })
		strut(b, { x - 16.6f, y + j + side, 0.0f }, { x - 16.6f, y + j + side, 21.2f }, 0.3f);
	b.tint = kDarkSteel;
	b.box(x - 10.2f, x - 9.0f, y - 1.7f + side, y + 1.7f + side, 21.6f, 28.4f, 0.15f);
}
void groundControl(Builder &b)
{
	begin(b);
	b.gives(20.0f, -34.0f, 30.0f);
	b.gives(-8.0f, 30.0f, 26.0f);
	const Tint blocks = { 0.50f, 0.505f, 0.465f, 0.92f, 0.0f, Brick, 0.375f, 0.38f, 0.345f };
	const float x0 = -32.7f, x1 = 22.7f, y0 = -57.8f, y1 = 57.8f;
	const Line plan = rect(x0, x1, y0, y1);
	parapeted(b, plan, 0.0f, 37.9f, blocks, { 0.33f, 0.265f, 0.18f, 0.95f, 0.0f, Deck }, kPaleConcrete, 2.6f, 1.6f);
	b.tint = kGreyConcrete;
	b.loft({ flat(grown(plan, 1.0f), -0.2f), flat(grown(plan, 0.9f), 2.0f), flat(plan, 2.5f) }, false, false);
	b.tint = kTeam; // the band of colour under its parapet
	b.loft({ flat(plan, 33.6f), flat(grown(plan, 0.8f), 33.8f), flat(grown(plan, 0.8f), 36.8f), flat(plan, 37.0f) }, false, false);
	const Pane pane = { 5.6f, 9.0f, 2, 1, kGreenFrame, kTealPane, 0.6f };
	const std::vector<float> long1 = { 12.4f, 25.2f, 48.2f, 63.6f, 89.8f, 104.6f };
	for (Facing f : { Front, Back })
	{
		const WallSide s = sideOf(f, x0, x1, y0, y1);
		glaze(b, s, grid(long1, { 9.4f, 24.6f }), pane, 0x5a7u, 0x208u);
		b.tint = kGreyConcrete; // joints of the wall, gutters
		for (float a : { 36.7f, 77.0f })
			b.plaque(s.at(a, 18.0f), s.right, kUp, 1.6f, 31.0f, 0.5f);
		b.tint = kWhiteTin;
		strut(b, s.at(3.0f, 1.0f, 0.6f), s.at(3.0f, 34.0f, 0.6f), 0.42f, 6);
		b.plaque(s.at(3.0f, 35.2f, 0.8f), s.right, kUp, 2.4f, 2.4f, 1.2f, 0.3f);
		// A gangway half way up and the ladder to it.
		const float a0 = f == Front ? 22.0f : 24.0f;
		landing(b, s, a0, a0 + 32.0f, 17.4f, 4.8f, kZinc);
		ladder(b, s.at(a0 + 20.0f, 0.2f, 5.2f), s.at(a0 + 20.0f, 21.0f, 5.2f), s.right);
	}
	for (Facing f : { Left, Right })
	{
		const WallSide s = sideOf(f, x0, x1, y0, y1);
		glaze(b, s, grid({ 13.4f, 29.0f, 44.4f }, { 27.0f }), { 7.0f, 9.4f, 2, 1, kGreenFrame, kTealPane, 0.6f }, 5u);
		b.tint = kGreenFrame;
		b.plaque(s.at(28.0f, 8.8f), s.right, kUp, 22.6f, 17.6f, 0.8f, 0.2f);
		b.tint = kWhiteTin;
		for (float a : { 22.7f, 33.3f })
		{
			b.plaque(s.at(a, 8.0f, 0.78f), s.right, kUp, 10.2f, 15.6f, 0.4f, 0.1f);
			b.plaque(s.at(a, 11.6f, 1.16f), s.right, kUp, 7.6f, 5.6f, 0.16f);
			b.plaque(s.at(a, 4.2f, 1.16f), s.right, kUp, 7.6f, 5.6f, 0.16f);
		}
		b.tint = { 0.55f, 0.10f, 0.08f, 0.6f, 0.0f, Smooth };
		b.plaque(s.at(22.7f, 12.4f, 1.34f), s.right, kUp, 4.6f, 1.4f, 0.08f);
		b.plaque(s.at(22.7f, 10.2f, 1.34f), s.right, kUp, 3.0f, 0.8f, 0.08f);
		b.tint = kSteel;
		b.plaque(s.at(29.2f, 7.4f, 1.18f), s.right, kUp, 0.5f, 2.6f, 0.4f);
		b.tint = kZinc;
		b.plaque(s.at(28.0f, 19.4f), s.right, kUp, 25.0f, 0.7f, 4.4f, 0.1f);
		b.plaque(s.at(28.0f, 21.2f), s.right, kUp, 2.4f, 1.0f, 1.0f, 0.2f);
		lit(b, s.at(28.0f, 21.2f, 1.02f), s.right, kUp, 2.0f, 0.7f);
	}
	// On the roof: hooded vents with their pipes, coolers, a small aerial.
	const float z = 35.3f;
	for (P2 p : { P2{ -7.0f, 36.0f }, P2{ -7.0f, 12.5f }, P2{ -2.0f, -34.4f } })
	{
		const float s = p.y < 0.0f ? 1.0f : -1.0f;
		b.tint = kZinc;
		b.plate(rect(p.x - 2.9f, p.x + 2.9f, p.y - 2.9f, p.y + 2.9f), z, z + 3.0f, 0.2f);
		b.block({ rectAt(p.x - 3.5f, p.x + 3.5f, p.y - 3.5f, p.y + 3.5f, z + 3.6f), rectAt(p.x - 0.4f, p.x + 0.4f, p.y - 0.4f, p.y + 0.4f, z + 6.0f) });
		b.tint = kWhiteTin;
		b.rod({ p.x + s * 2.6f, p.y, z + 1.4f }, { p.x + s * 9.0f, p.y, z + 1.4f }, 0.5f);
		b.rod({ p.x + s * 9.0f, p.y, z + 1.6f }, { p.x + s * 13.5f, p.y, z + 0.6f }, 0.5f);
		b.rod({ p.x + s * 13.3f, p.y, z + 0.6f }, { s > 0.0f ? x1 - 1.4f : x0 + 1.4f, p.y, z + 0.6f }, 0.5f);
	}
	fans(b, { 8.0f, 32.6f, z }, kLeft, 2, 6.0f, 3.6f, kGreyCase);
	fans(b, { 3.2f, 44.0f, z }, kLeft, 2, 6.0f, 3.6f, kGreyCase);
	fans(b, { -26.0f, -51.0f, z }, kLeft, 2, 6.0f, 3.6f, kGreyCase);
	for (float x : { 5.0f, 11.0f })
	{
		b.tint = kZinc;
		b.turned({ x, -15.4f, z }, { x, -15.4f, z + 3.6f }, { { 0.0f, 1.0f }, { 0.6f, 1.0f }, { 0.62f, 1.6f }, { 1.0f, 0.4f } }, 8);
	}
	aerial(b, { -26.0f, 48.0f, z }, 17.0f);
	skyDish(b, -37.1f, 84.3f);
	skyDish(b, -37.1f, -85.0f);
}

// The hall where the rockets are put together: concrete, its gate half open, offices along both sides.
void rocketHall(Builder &b)
{
	begin(b);
	b.gives(60.0f, 40.0f, 46.0f);
	b.gives(-40.0f, -44.0f, 44.0f);
	b.gives(10.0f, 88.0f, 34.0f);
	const Tint wall = { 0.60f, 0.595f, 0.555f, 0.92f, 0.0f, Concrete }, office = { 0.64f, 0.635f, 0.61f, 0.9f, 0.0f, Smooth }, roof = { 0.355f, 0.31f, 0.245f, 0.95f, 0.0f, Deck }, cap = { 0.70f, 0.69f, 0.65f, 0.9f, 0.0f, Smooth };
	const float x0 = -78.7f, x1 = 95.0f, y0 = -74.0f, y1 = 90.5f, top = 60.5f, gate0 = -44.0f, gate1 = 54.0f, over = 42.0f, deep = 56.0f;
	parapeted(b, rect(x0, x1, y0, y1), 48.0f, top, wall, roof, cap, 1.8f, 1.8f);
	b.tint = wall;
	const Ring foot = rectAt(x0 + 7.0f, deep, y0, y1, 0.0f), head = rectAt(x0 + 7.0f, deep, y0, y1, 48.4f);
	for (size_t i = 0; i < 4u; ++i) // (beside the offices only what stands above them)
	{
		const size_t j = (i + 1u) % 4u;
		const V3 up = kUp * (i == 3u ? 0.0f : 37.6f);
		if (i != 1u)
			quad(b, { foot[i] + up, foot[j] + up, head[j], head[i] });
	}
	box(b, deep - 0.5f, x1, y0, gate0, 0.0f, 48.4f, false, false);
	box(b, deep - 0.5f, x1, gate1, y1, 0.0f, 48.4f, false, false);
	box(b, deep - 0.5f, x1, gate0 - 0.5f, gate1 + 0.5f, over, 48.4f, false, false);
	box(b, x0, x0 + 7.4f, y0, -42.0f, 0.0f, 48.4f, false, false); // the recess behind
	box(b, x0, x0 + 7.4f, 56.0f, y1, 0.0f, 48.4f, false, false);
	b.tint = cap;
	box(b, x0 - 0.5f, x0 + 0.4f, -43.0f, 57.0f, 45.4f, 47.8f);
	quad(b, { { deep, gate0, 0.0f }, { deep, gate1, 0.0f }, { deep, gate1, over }, { deep, gate0, over } });
	b.tint = kGreyConcrete; // the foot of its walls, darker
	for (float y : { y0, y1 })
		box(b, x0 - 0.5f, x1 + 0.5f, y - 0.5f, y + 0.5f, -0.2f, 4.4f);
	box(b, x1 - 0.5f, x1 + 0.6f, y0, gate0, -0.2f, 4.4f);
	box(b, x1 - 0.5f, x1 + 0.6f, gate1, y1, -0.2f, 4.4f);
	// The inside, as far as one sees: floor with rails, a crane under the ceiling, tanks of a rocket on their cradles.
	b.tint = kTarmac;
	++b.shape;
	b.face(rectAt(deep, x1 + 0.4f, gate0, gate1, 0.5f));
	b.tint = kSteel;
	for (float y : { -30.0f, -18.0f })
		box(b, deep, x1 + 9.0f, y - 0.35f, y + 0.35f, 0.4f, 1.0f);
	b.tint = kYellowLine;
	stripe(b, deep + 2.0f, x1, -36.0f, -35.0f, 0.62f);
	stripe(b, deep + 2.0f, x1, -13.0f, -12.0f, 0.62f);
	b.tint = kHazard;
	box(b, deep + 14.0f, deep + 17.0f, gate0 + 0.2f, gate1 - 0.2f, 36.0f, 39.4f);
	b.tint = kDarkSteel;
	b.box(deep + 13.0f, deep + 18.0f, -27.0f, -21.0f, 33.6f, 36.2f, 0.4f);
	strut(b, { deep + 15.5f, -24.0f, 22.0f }, { deep + 15.5f, -24.0f, 34.0f }, 0.3f);
	b.tint = kWhitePole;
	b.turned({ deep + 4.0f, -24.0f, 11.0f }, { x1 - 10.0f, -24.0f, 11.0f }, { { 0.0f, 6.0f }, { 0.72f, 6.0f }, { 0.74f, 5.0f }, { 0.8f, 5.0f }, { 1.0f, 1.0f } }, 14);
	b.tint = kRed;
	b.turned({ deep + 18.0f, -24.0f, 11.0f }, { deep + 22.0f, -24.0f, 11.0f }, { { 0.0f, 6.15f }, { 1.0f, 6.15f } }, 14, false);
	b.tint = kDarkSteel;
	for (float x : { deep + 9.0f, deep + 24.0f })
		b.box(x, x + 2.4f, -31.0f, -17.0f, 0.9f, 6.2f, 0.3f);
	for (float y : { -34.0f, 6.0f, 30.0f }) // lamps under the ceiling
		shining(b, { 1.0f, 0.92f, 0.72f }, [&] { sheet(b, { deep + 0.3f, y, 34.0f }, kLeft, kUp, 9.0f, 3.0f); });
	// The gate: one leaf shut, one gone behind the wall, their rail above.
	const Tint teal = { 0.34f, 0.485f, 0.485f, 0.55f, 0.1f, Sheet };
	b.tint = teal;
	b.box(93.5f, 94.6f, -0.8f, 43.2f, 0.4f, 38.9f, 0.2f);
	b.tint = { 0.25f, 0.375f, 0.38f, 0.5f, 0.1f, Smooth };
	for (float z : { 1.4f, 10.4f, 19.6f, 28.8f, 38.0f })
		box(b, 94.4f, 95.2f, -0.8f, 43.2f, z - 0.8f, z + 0.8f);
	b.stamps.clear();
	for (int i = 0; i < 5; ++i)
		b.stamps.push_back({ b.part, { 0.0f, 10.65f * static_cast<float>(i), 0.0f } });
	box(b, 94.4f, 95.1f, -0.8f, 0.6f, 0.4f, 38.9f);
	b.use(kGreyConcrete);
	b.box(90.6f, 93.0f, 42.4f, gate1 + 0.2f, 0.4f, over + 0.2f);
	b.box(84.0f, 87.0f, gate0 - 0.2f, gate0 + 9.0f, 0.4f, over + 0.2f);
	b.tint = kDarkSteel;
	box(b, 94.8f, 96.8f, gate0 - 4.0f, gate1 + 2.0f, over + 0.4f, over + 2.2f);
	for (float y : { 4.0f, 16.0f, 27.0f, 39.0f })
		b.box(94.8f, 96.0f, y - 0.9f, y + 0.9f, 38.6f, over + 0.8f, 0.15f);
	b.tint = kHazard;
	b.box(94.8f, 95.7f, gate0 - 2.4f, gate0, 0.4f, 12.0f);
	b.box(94.8f, 95.7f, gate1, gate1 + 2.4f, 0.4f, 12.0f);
	b.tint = kIron; // cables down the front and the back
	for (float y : { -65.0f, -60.0f })
	{
		strut(b, { x1 + 0.5f, y, 6.0f }, { x1 + 0.5f, y, 53.0f }, 0.45f, 6);
		strut(b, { x0 - 0.5f, y + 4.0f, 2.0f }, { x0 - 0.5f, y + 4.0f, 48.0f }, 0.45f, 6);
		strut(b, { x0 - 0.5f, y + 128.0f, 2.0f }, { x0 - 0.5f, y + 128.0f, 48.0f }, 0.45f, 6);
	}
	for (float y : { gate0 - 7.0f, gate1 + 6.0f }) // lamps beside the gate
	{
		b.tint = kDarkSteel;
		b.plaque({ x1, y, over + 1.0f }, kLeft, kUp, 5.0f, 3.2f, 1.4f, 0.4f);
		b.tint = kLamp;
		sheet(b, { x1 + 1.43f, y, over + 1.0f }, kLeft, kUp, 3.8f, 2.0f);
		lit(b, { x1 + 1.46f, y, over + 1.0f }, kLeft, kUp, 3.8f, 2.0f);
	}
	// The ridge across its roof, a hatch beside it, seams of the roof.
	parapeted(b, rect(-3.0f, 19.0f, -81.0f, 98.0f), 57.0f, 70.6f, wall, roof, cap, 1.8f, 1.8f);
	b.tint = wall;
	box(b, -3.0f, 19.0f, 90.0f, 98.0f, 38.6f, 57.0f, false, false);
	box(b, -3.0f, 19.0f, -81.0f, -73.6f, 38.6f, 57.0f, false, false);
	parapeted(b, rect(19.0f, 46.6f, 18.6f, 44.6f), 58.0f, 66.4f, wall, roof, cap, 1.5f, 1.4f);
	b.tint = { 0.28f, 0.24f, 0.185f, 0.95f, 0.0f, Deck };
	for (float y : { -46.0f, 60.0f })
		box(b, x0 + 2.0f, x1 - 2.0f, y - 1.5f, y + 1.5f, 58.6f, 59.4f);
	box(b, 72.0f, 75.0f, -44.0f, 58.0f, 58.6f, 59.4f);
	box(b, -40.0f, -37.0f, -44.0f, 58.0f, 58.6f, 59.4f);
	const float z = top - 1.8f;
	fans(b, { 54.0f, 60.4f, z }, kLeft, 1, 7.0f, 4.4f, kGreyCase);
	for (P2 p : { P2{ 67.6f, 72.6f }, P2{ 67.6f, 54.8f }, P2{ -57.0f, 72.0f }, P2{ -50.0f, -24.0f } })
	{
		b.tint = kPaleConcrete;
		b.plate(rect(p.x - 4.4f, p.x + 4.4f, p.y - 3.0f, p.y + 3.0f), z, z + 2.0f, 0.2f);
		vent(b, p.x, p.y, z + 2.0f, 7.0f, 4.6f, 4);
	}
	fans(b, { 61.0f, -7.0f, z }, kRight, 2, 8.4f, 4.6f, kBlueTin);
	fans(b, { 60.0f, -44.0f, z }, kRight, 2, 6.6f, 4.6f, kGreyCase);
	fans(b, { -32.0f, 67.0f, z }, kRight, 2, 6.4f, 4.6f, kDarkTin);
	fans(b, { -24.0f, 67.0f, z }, kRight, 2, 6.4f, 4.6f, kDarkTin);
	b.tint = kZinc; // the ribbed cowl
	b.skin([&] {
		std::vector<Ring> r;
		for (int i = 0; i <= 8; ++i)
		{
			const float x = 33.0f + 1.1f * static_cast<float>(i), k = (i & 1) ? 3.4f : 3.0f;
			r.push_back(Builder::oval(x, 0.0f, z + 0.4f, k, k * 1.3f, 0.6f, 2.0f, 12));
			for (V3 &p : r.back())
				p.y -= 8.4f;
		}
		return r;
	}(), true, true, 1.4f);
	b.tint = kWhitePole; // two fat ducts in lengths
	const float from[2] = { -3.0f, -22.0f }, to[2] = { -31.6f, -54.4f }, at[2] = { 38.4f, 4.0f };
	for (int i = 0; i < 2; ++i)
	{
		b.turned({ from[i], at[i], z + 2.6f }, { to[i], at[i], z + 2.6f }, { { 0.0f, 2.5f }, { 0.24f, 2.5f }, { 0.25f, 2.9f }, { 0.28f, 2.9f }, { 0.29f, 2.5f }, { 0.49f, 2.5f }, { 0.50f, 2.9f }, { 0.53f, 2.9f }, { 0.54f, 2.5f }, { 0.74f, 2.5f }, { 0.75f, 2.9f }, { 0.78f, 2.9f }, { 0.79f, 2.5f }, { 1.0f, 2.5f } }, 10);
		b.tint = kDarkSteel;
		for (float t : { 0.12f, 0.88f })
			b.box(along(from[i], to[i], t) - 0.5f, along(from[i], to[i], t) + 0.5f, at[i] - 2.8f, at[i] + 2.8f, z, z + 1.4f);
		b.tint = kWhitePole;
	}
	b.tint = { 0.43f, 0.44f, 0.455f, 0.5f, 0.3f, Sheet }; // the row of steel cases
	for (int i = 0; i < 5; ++i)
		b.box(-68.6f + 10.0f * static_cast<float>(i) + 0.2f, -58.8f + 10.0f * static_cast<float>(i), -54.0f, -39.6f, z, z + 7.4f + (i == 1 ? 1.0f : 0.0f), 0.35f);
	// The offices: long low wings, a stair tower at each of their ends.
	const Pane pane = { 4.4f, 3.7f, 1, 1, { 0.36f, 0.35f, 0.32f, 0.7f, 0.0f, Plaster }, kPane, 0.6f };
	for (int s = 0; s < 2; ++s)
	{
		const bool left = s == 0;
		const float a = left ? 90.0f : -89.6f, c = left ? 105.0f : -73.5f, wx0 = -73.5f, wx1 = 90.0f;
		parapeted(b, rect(wx0, wx1, a, c), 35.4f, 40.0f, office, roof, kGreyConcrete, 1.2f, 1.0f);
		b.tint = office;
		const Ring sill = rectAt(wx0, wx1, a, c, 0.0f), eave = rectAt(wx0, wx1, a, c, 35.4f);
		for (size_t i = 0; i < 4u; ++i)
			if (i != (left ? 0u : 2u))
				quad(b, { sill[i], sill[(i + 1u) % 4u], eave[(i + 1u) % 4u], eave[i] });
		const WallSide w = sideOf(left ? Left : Right, wx0, wx1, a, c), end = sideOf(Front, wx0, wx1, a, c);
		b.tint = { 0.52f, 0.505f, 0.42f, 0.9f, 0.0f, Smooth };
		skinOf(b, { rectAt(wx0 - 0.6f, wx1 + 0.6f, a - 0.6f, c + 0.6f, 9.6f), rectAt(wx0 - 0.6f, wx1 + 0.6f, a - 0.6f, c + 0.6f, 10.7f), rectAt(wx0, wx1, a, c, 10.9f) }, false, false);
		std::vector<float> across = { 45.0f, 60.4f, 74.4f, 88.4f, 103.0f, 117.0f, 132.4f };
		if (!left)
			across = { 32.6f, 46.0f, 60.4f, 74.6f, 88.8f, 103.0f, 118.4f };
		glaze(b, w, grid(across, { 14.6f, 21.4f, 28.2f, 35.0f }), pane, 0x4a916b5u, 0x1204810u);
		glaze(b, w, grid({ 8.4f, 156.0f }, { 14.6f, 21.4f, 28.2f, 35.0f }), pane, 0x96u);
		glaze(b, end, grid({ 5.6f }, { 14.6f, 21.4f, 28.2f, 35.0f }), pane, 0x5u);
		for (float x : { left ? 54.0f : 55.0f, -60.0f })
		{
			parapeted(b, rect(x, x + 19.7f, left ? 88.0f : -95.0f, left ? 112.0f : -72.0f), 0.0f, 49.8f, wall, kDirtyConcrete, cap, 0.8f, 1.2f);
			const WallSide t = sideOf(left ? Left : Right, x, x + 19.7f, left ? 88.0f : -95.0f, left ? 112.0f : -72.0f);
			door(b, t.at(9.8f, 0.2f), t.right, 5.0f, 8.0f);
			b.tint = kGreyConcrete;
			b.plaque(t.at(9.8f, 28.0f), t.right, kUp, 1.2f, 30.0f, 0.4f, 0.1f);
		}
		if (left)
			crate(b, { -50.0f, 100.0f, 49.0f }, 8.0f, 9.0f, 3.6f, 0.0f);
		else
		{
			b.tint = kPaleConcrete;
			b.box(59.0f, 68.0f, -89.0f, -82.6f, 49.0f, 52.0f, 0.3f);
			vent(b, 63.5f, -85.8f, 52.0f, 7.0f, 4.6f, 4);
		}
		// On their roofs: transformers in a row, a cooler.
		const float ty = left ? 91.0f : -78.0f, tx = left ? -28.6f : 23.0f;
		for (int i = 0; i < 4; ++i)
		{
			b.tint = (i & 1) ? Tint{ 0.10f, 0.26f, 0.34f, 0.5f, 0.2f, Sheet, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f } : Tint{ 0.24f, 0.25f, 0.18f, 0.6f, 0.2f, Sheet, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f };
			b.box(tx + 5.6f * static_cast<float>(i), tx + 5.2f + 5.6f * static_cast<float>(i), ty, ty + 4.4f, 38.8f, 45.6f, 0.3f);
			b.tint = kZinc;
			b.turned({ tx + 2.6f + 5.6f * static_cast<float>(i), ty + 2.2f, 45.4f }, { tx + 2.6f + 5.6f * static_cast<float>(i), ty + 2.2f, 47.6f }, { { 0.0f, 0.5f }, { 0.3f, 0.9f }, { 0.5f, 0.5f }, { 0.7f, 0.9f }, { 1.0f, 0.3f } }, 6);
		}
		fans(b, { left ? 34.0f : -24.6f, left ? 97.0f : -83.0f, 38.8f }, kFore, 2, 6.4f, 4.0f, left ? kGreyCase : kFanCase);
	}
	// Two small houses built on: behind, and at the front on the right.
	auto annex = [&](float ax0, float ax1, float ay0, float ay1, float h, std::initializer_list<Facing> sides, const std::vector<float> &up) {
		parapeted(b, rect(ax0, ax1, ay0, ay1), 0.0f, h, office, roof, cap, 1.0f, 1.0f);
		b.tint = kGreyConcrete;
		box(b, ax0 - 0.5f, ax1 + 0.5f, ay0 - 0.5f, ay1 + 0.5f, -0.2f, 6.6f);
		for (Facing f : sides)
		{
			const WallSide w = sideOf(f, ax0, ax1, ay0, ay1);
			std::vector<float> across;
			for (int i = 0, n = std::max(static_cast<int>(w.width / 9.5f), 1); i < n; ++i)
				across.push_back(w.width * (static_cast<float>(i) + 0.5f) / static_cast<float>(n));
			glaze(b, w, grid(across, up), pane, 0x6bu);
		}
	};
	annex(-93.5f, -71.0f, -34.0f, 9.5f, 26.6f, { Back, Left, Right }, { 13.0f, 20.6f });
	annex(63.0f, 82.0f, -112.2f, -89.0f, 16.6f, { Front, Right, Back }, { 11.2f });
	b.tint = kDarkTin;
	b.box(-86.6f, -80.0f, -28.0f, -20.6f, 25.6f, 28.8f, 0.3f);
	vent(b, -83.3f, -24.3f, 28.8f, 5.4f, 5.4f, 4);
	// What the soldiers have added.
	teamBand(b, rect(-3.0f, 19.0f, -81.0f, 98.0f), 62.0f, 2.4f, 1.2f);
	sandbags(b, { 98.0f, -50.0f, 0.0f }, { 98.0f, -20.0f, 0.0f }, 4, 1.6f);
	sandbags(b, { 98.0f, 24.0f, 0.0f }, { 98.0f, 54.0f, 0.0f }, 4, 1.6f);
	sandbags(b, { 106.0f, -38.0f, 0.0f }, { 106.0f, -8.0f, 0.0f }, 4, 1.6f);
	for (float y : { -71.0f, -42.0f, 60.0f, 90.0f })
		sandbags(b, { 0.0f, y, 70.4f }, { 16.0f, y, 70.4f }, 3, 1.6f);
	for (float x : { -0.6f, 16.6f })
	{
		sandbags(b, { x, -68.0f, 70.4f }, { x, -44.0f, 70.4f }, 3, 1.6f);
		sandbags(b, { x, 62.0f, 70.4f }, { x, 88.0f, 70.4f }, 3, 1.6f);
	}
	coils(b, { { 88.0f, 52.0f, 59.8f }, { 88.0f, 84.0f, 59.8f }, { 62.0f, 84.0f, 59.8f } });
	coils(b, { { 88.0f, -40.0f, 59.8f }, { 88.0f, -68.0f, 59.8f }, { 60.0f, -68.0f, 59.8f } });
	coils(b, { { -40.0f, -83.0f, 39.6f }, { 54.0f, -83.0f, 39.6f } });
	coils(b, { { -40.0f, 103.0f, 39.6f }, { 53.0f, 103.0f, 39.6f } });
	nailed(b, sideOf(Left, -73.5f, 90.0f, 90.0f, 105.0f), grid({ 45.0f, 74.4f, 103.0f, 132.4f }, { 14.6f, 28.2f }), 4.4f, 3.7f, 0x6du);
	flagOfTheirs(b, { 9.6f, 32.3f, 66.2f });
}

// Where a part stands in the game's model at rest: leaning outwards round its joint, this way, by so
// much; its movement then brings it upright. What follows is drawn as it stands upright.
void leaned(Builder &b, V3 joint, float azimuth, float by)
{
	const float a = azimuth * 0.0174533f, t = by * 0.0174533f, c = std::cos(t), s = std::sin(t);
	const V3 way = { std::cos(a), std::sin(a), 0.0f }, over = { -std::sin(a), std::cos(a), 0.0f };
	auto turn = [&](V3 p) { const float u = dot(p, way); return way * (u * c + p.z * s) + over * dot(p, over) + kUp * (p.z * c - u * s); };
	b.ax = turn(kFore);
	b.ay = turn(kLeft);
	b.az = turn(kUp);
	b.origin = joint - turn(joint);
}
struct RocketPaint { Tint body, band, skirt, dark; bool bio; };
// The rocket, its foot at z. Six boosters lean on its waist.
void rocket(Builder &b, float x, float y, float z, const RocketPaint &c)
{
	const V3 o = { x, y, z };
	auto lathe = [&](float z0, float z1, const Line &r, Tint t, int n = 18) { b.tint = t; b.turned(o + kUp * z0, o + kUp * z1, r, n, false); };
	Tint stripes = c.band;
	lathe(2.0f, 59.0f, { { 0.0f, 4.4f }, { 0.86f, 4.1f }, { 1.0f, 4.1f } }, c.body);
	lathe(56.0f, 65.0f, { { 0.0f, 4.15f }, { 0.1f, 4.35f }, { 0.9f, 4.35f }, { 1.0f, 4.1f } }, c.dark);
	lathe(64.6f, 76.0f, { { 0.0f, 4.15f }, { 1.0f, 4.15f } }, stripes);
	if (c.bio) // black stripes winding round it
	{
		b.tint = c.dark;
		b.stamps = { { b.part } };
		auto on = [&](float a, float h) { return o + V3{ 4.22f * std::cos(a), 4.22f * std::sin(a), h }; };
		for (int i = 0; i < 6; ++i)
		{
			const float a = 1.0471976f * static_cast<float>(i);
			++b.shape;
			for (int k = 0; k < 3; ++k)
			{
				const float t0 = static_cast<float>(k) / 3.0f, t1 = static_cast<float>(k + 1) / 3.0f, turn = 0.9f;
				b.face({ on(a + turn * t0, 64.8f + 11.0f * t0), on(a + turn * t0 + 0.42f, 64.8f + 11.0f * t0), on(a + turn * t1 + 0.42f, 64.8f + 11.0f * t1), on(a + turn * t1, 64.8f + 11.0f * t1) });
			}
		}
	}
	lathe(76.0f, 82.4f, { { 0.0f, 4.1f }, { 0.04f, 4.3f }, { 0.1f, 4.1f }, { 1.0f, 4.1f } }, c.body);
	lathe(82.4f, 94.6f, { { 0.0f, 4.1f }, { 0.05f, 4.35f }, { 0.5f, 4.35f }, { 0.55f, 3.9f }, { 1.0f, 3.9f } }, c.dark);
	lathe(88.6f, 93.0f, { { 0.0f, 3.95f }, { 0.1f, 4.2f }, { 0.9f, 4.2f }, { 1.0f, 3.95f } }, stripes);
	lathe(94.0f, 108.8f, { { 0.0f, 3.9f }, { 0.08f, 4.7f }, { 1.0f, 4.7f } }, c.body);
	lathe(105.0f, 109.2f, { { 0.0f, 4.72f }, { 0.06f, 4.86f }, { 0.94f, 4.86f }, { 1.0f, 4.72f } }, stripes);
	lathe(108.6f, 117.0f, { { 0.0f, 4.72f }, { 0.12f, 4.55f }, { 0.4f, 3.5f }, { 0.75f, 1.9f }, { 1.0f, 0.9f } }, c.body);
	lathe(117.0f, 142.0f, { { 0.0f, 0.95f }, { 0.28f, 0.8f }, { 0.3f, 0.42f }, { 0.62f, 0.3f }, { 0.64f, 0.18f }, { 1.0f, 0.05f } }, c.dark, 8);
	b.tint = kBore; // ports round the fairing, small fins of the escape motor
	b.stamps = { { b.part } };
	for (int i = 0; i < 4; ++i)
	{
		const float a = 0.7853982f + 1.5707963f * static_cast<float>(i);
		const V3 way = { std::cos(a), std::sin(a), 0.0f }, right = cross(kUp, way);
		b.plaque(o + way * 4.66f + kUp * 97.6f, right, kUp, 1.0f, 1.3f, 0.1f);
		b.plaque(o + way * 4.0f + kUp * 78.8f, right, kUp, 1.0f, 1.0f, 0.2f);
	}
	if (c.bio) // three rings through one another, in green, on both sides
		for (float s : { 1.0f, -1.0f })
		{
			b.tint = c.band;
			b.tint.kind = Smooth;
			++b.shape;
			for (int k = 0; k < 3; ++k)
			{
				const float a0 = 1.5707963f + 2.0943951f * static_cast<float>(k), cu = 1.45f * std::cos(a0), cv = 1.45f * std::sin(a0);
				auto p = [&](float a, float r) { const float u = cu + r * std::cos(a), v = cv + r * std::sin(a), t = u / 4.8f; return o + V3{ s * -std::sin(t) * 4.8f, s * std::cos(t) * 4.8f, 100.6f + v }; };
				for (int i = 0; i < 10; ++i)
				{
					const float q0 = a0 + 0.55f + 5.18f * static_cast<float>(i) / 10.0f, q1 = a0 + 0.55f + 5.18f * static_cast<float>(i + 1) / 10.0f;
					b.face({ p(q0, 1.35f), p(q0, 2.05f), p(q1, 2.05f), p(q1, 1.35f) });
				}
			}
		}
	for (int i = 0; i < 6; ++i)
	{
		const float a = 1.0471976f * static_cast<float>(i) + 1.5707963f;
		const V3 way = { std::cos(a), std::sin(a), 0.0f }, foot = o + way * 6.3f, tip = o + way * 3.4f + kUp * 53.0f;
		auto at = [&](float h) { return mix3(foot, tip, h / 53.0f); };
		b.tint = c.skirt;
		b.turned(at(1.6f), at(8.6f), { { 0.0f, 3.1f }, { 0.96f, 2.95f }, { 1.0f, 2.7f } }, 12);
		b.tint = c.bio ? Tint{ 0.40f, 0.33f, 0.27f, 0.5f, 0.3f, Sheet, 0.0f, 0.0f, 0.0f, 0.0f, 0.75f } : Tint{ 0.52f, 0.52f, 0.53f, 0.45f, 0.3f, Sheet };
		b.turned(at(8.4f), at(49.0f), { { 0.0f, 2.85f }, { 0.32f, 2.6f }, { 0.33f, 2.75f }, { 0.36f, 2.75f }, { 0.37f, 2.55f }, { 0.8f, 1.3f }, { 1.0f, 0.25f } }, 12);
		b.tint = c.dark;
		b.turned(at(49.0f), tip, { { 0.0f, 0.5f }, { 1.0f, 0.4f } }, 6);
		b.turned(foot - kUp * 0.0f, foot + kUp * 2.0f, { { 0.0f, 2.1f }, { 1.0f, 1.2f }, { 1.0f, 0.6f }, { 0.05f, 1.7f } }, 10, false); // its engine
		b.tint = c.skirt; // a fin
		const V3 t = cross(kUp, way) * 0.2f, f = foot + way * 2.8f + kUp * 1.8f;
		b.block({ { f - t, f + way * 0.7f - t, f + way * 0.7f + t, f + t }, { f - t + kUp * 6.0f, f + way * 0.1f - t + kUp * 6.0f, f + way * 0.1f + t + kUp * 6.0f, f + t + kUp * 6.0f } });
	}
}
// One of the three towers that hold it, seen from the rocket this way (degrees), upright: two white
// poles, a lattice, arms that close round the rocket at two heights.
void serviceTower(Builder &b, V3 heart, float azimuth, float foot, bool climb)
{
	const float a = azimuth * 0.0174533f;
	const V3 way = { std::cos(a), std::sin(a), 0.0f }, over = { -std::sin(a), std::cos(a), 0.0f }, o = { heart.x, heart.y, 0.0f };
	auto at = [&](float out, float across, float z) { return o + way * out + over * across + kUp * z; };
	b.tint = kWhitePole;
	for (float s : { -4.5f, 4.5f })
		pole(b, at(13.9f, s, foot), at(13.9f, s, 149.2f), 0.72f);
	b.tint = kDarkSteel;
	lattice(b, { at(13.2f, -3.9f, foot), at(13.2f, 3.9f, foot), at(9.2f, 3.9f, foot), at(9.2f, -3.9f, foot) }, { at(13.2f, -3.9f, 148.6f), at(13.2f, 3.9f, 148.6f), at(9.2f, 3.9f, 148.6f), at(9.2f, -3.9f, 148.6f) }, 13, 0.42f, 0.26f);
	for (float z : { 107.4f, 139.4f }) // the arms: a third of a ring each, decked, latticed
	{
		auto ring = [&](float r, float h, int i) { const float q = a + 1.0471976f * (static_cast<float>(i) / 2.0f - 1.0f) * 0.94f; return o + V3{ r * std::cos(q), r * std::sin(q), h }; };
		b.tint = kDarkSteel;
		for (int i = 0; i < 4; ++i)
		{
			b.block({ { ring(5.3f, z, i), ring(9.4f, z, i), ring(9.4f, z, i + 1), ring(5.3f, z, i + 1) }, { ring(5.3f, z + 0.5f, i), ring(9.4f, z + 0.5f, i), ring(9.4f, z + 0.5f, i + 1), ring(5.3f, z + 0.5f, i + 1) } });
			strut(b, ring(9.3f, z + 4.6f, i), ring(9.3f, z + 4.6f, i + 1), 0.32f);
			strut(b, ring(9.3f, z + 0.4f, i), ring(9.3f, z + 4.6f, i + 1), 0.24f);
			strut(b, ring(9.3f, z + 4.6f, i), ring(9.3f, z + 0.4f, i + 1), 0.24f);
			strut(b, ring(9.3f, z, i), ring(9.3f, z + 4.6f, i), 0.3f);
		}
		strut(b, ring(9.3f, z, 4), ring(9.3f, z + 4.6f, 4), 0.3f);
		b.tint = kHazard;
		b.block({ { ring(4.7f, z + 0.2f, 1), ring(5.5f, z + 0.2f, 1), ring(5.5f, z + 0.2f, 3), ring(4.7f, z + 0.2f, 3) }, { ring(4.7f, z + 1.3f, 1), ring(5.5f, z + 1.3f, 1), ring(5.5f, z + 1.3f, 3), ring(4.7f, z + 1.3f, 3) } });
	}
	if (climb)
		ladder(b, at(8.6f, 3.0f, foot + 0.4f), at(8.6f, 3.0f, 113.0f), over, 2.8f);
	// A thick hose hanging between the tower and the rocket.
	b.tint = kRubber;
	const V3 hose[5] = { at(9.6f, -2.0f, 131.0f), at(8.4f, -2.2f, 125.0f), at(6.6f, -2.2f, 122.6f), at(5.0f, -1.8f, 124.6f), at(4.0f, -1.4f, 128.0f) };
	for (int i = 0; i < 4; ++i)
		strut(b, hose[i], hose[i + 1], 0.42f, 6);
}
// The leaning truss at the foot of such a tower.
void towerBrace(Builder &b, V3 heart, float azimuth, float foot, float footOut, float top, Tint paint)
{
	const float a = azimuth * 0.0174533f;
	const V3 way = { std::cos(a), std::sin(a), 0.0f }, over = { -std::sin(a), std::cos(a), 0.0f }, o = { heart.x, heart.y, 0.0f };
	auto at = [&](float out, float across, float z) { return o + way * out + over * across + kUp * z; };
	b.tint = paint;
	lattice(b, { at(footOut + 3.0f, -6.2f, foot), at(footOut + 3.0f, 6.2f, foot), at(footOut - 1.6f, 5.4f, foot), at(footOut - 1.6f, -5.4f, foot) }, { at(14.8f, -4.0f, top), at(14.8f, 4.0f, top), at(14.8f, 3.8f, top - 7.4f), at(14.8f, -3.8f, top - 7.4f) }, 5, 0.46f, 0.28f);
	for (float s : { -6.2f, 6.2f })
	{
		const V3 p = at(footOut + 2.0f, s, foot);
		b.tint = kIron;
		b.box(p.x - 1.4f, p.x + 1.4f, p.y - 1.4f, p.y + 1.4f, foot - 0.4f, foot + 0.6f, 0.2f);
	}
}
const V3 kHeart = { 7.3f, 0.3f, 0.0f };
// The platform on its legs: slabs, a trough for the flames, cabinets and their cables, a railing.
void launchTable(Builder &b)
{
	const float z = 49.4f;
	b.tint = kPaleConcrete;
	skinOf(b, { rectAt(-34.9f, 35.1f, -34.8f, 34.0f, 47.0f), rectAt(-34.9f, 35.1f, -34.8f, 34.0f, z - 0.4f), rectAt(-34.5f, 34.7f, -34.4f, 33.6f, z) });
	b.tint = { 0.27f, 0.215f, 0.205f, 0.92f, 0.0f, Brick, 0.20f, 0.17f, 0.17f };
	box(b, -32.4f, 32.4f, -32.2f, 31.4f, 36.6f, 47.2f, false, false);
	b.tint = kGreyConcrete;
	box(b, -33.0f, 33.0f, -32.8f, 32.0f, 35.4f, 37.4f, false, true);
	b.tint = { 0.25f, 0.23f, 0.20f, 0.95f, 0.0f, Ground }; // the scorched middle
	stripe(b, -29.8f, 30.6f, -30.4f, 29.6f, z + 0.12f);
	b.tint = kBore;
	circle(b, kHeart.x, kHeart.y, 9.2f, 9.1f, z + 0.24f, 20);
	b.tint = kIron;
	circle(b, kHeart.x, kHeart.y, 11.0f, 2.0f, z + 0.3f, 20);
	b.tint = kYellowLine;
	outline(b, -28.6f, 29.4f, -29.2f, 28.4f, z + 0.22f, 0.9f);
	b.tint = kGreyConcrete; // its legs, battered, with corbels
	for (float x : { 27.0f, -27.0f })
		for (float y : { -26.4f, 25.6f })
		{
			b.block({ rectAt(x - 6.0f, x + 6.0f, y - 6.0f, y + 6.0f, -0.2f), rectAt(x - 5.4f, x + 5.4f, y - 5.4f, y + 5.4f, 2.4f), rectAt(x - 4.7f, x + 4.7f, y - 4.7f, y + 4.7f, 31.0f), rectAt(x - 6.2f, x + 6.2f, y - 6.2f, y + 6.2f, 35.6f) }, false, false);
			b.tint = kZinc;
			for (float s : { -1.0f, 1.0f })
				strut(b, { x - 5.0f * (x > 0.0f ? 1.0f : -1.0f), y + 2.4f * s, 26.0f }, { x - 14.0f * (x > 0.0f ? 1.0f : -1.0f), y + 2.4f * s, 35.6f }, 0.6f);
			b.tint = kGreyConcrete;
		}
	b.tint = kGreyConcrete; // the funnel that turns the flames aside
	b.block({ flat(around(kHeart.x, kHeart.y, 13.0f, 12), 35.6f), flat(around(kHeart.x, kHeart.y, 9.0f, 12), 29.0f) }, true, false);
	const float low = z + 0.2f; // cabinets, two and two
	for (float y : { 24.6f, 17.2f, -17.3f, -24.7f })
	{
		b.tint = kCabinet;
		b.box(-20.0f, -13.4f, y - 2.4f, y + 2.4f, low, low + 9.6f, 0.35f);
		b.louvre({ -13.4f, y, low + 6.4f }, kLeft, kUp, 3.4f, 3.6f, 4, 0.16f);
		b.tint = kZinc;
		b.plaque({ -13.4f, y, low + 2.6f }, kLeft, kUp, 3.4f, 2.6f, 0.14f);
		b.tint = kHazard;
		b.plaque({ -20.0f, y, low + 1.2f }, kRight, kUp, 4.6f, 1.6f, 0.12f);
	}
	for (float s : { 1.0f, -1.0f }) // the cables, red and blue
		for (int k = 0; k < 4; ++k)
		{
			const float d = (k & 1) ? 1.5f : 0.0f;
			b.tint = (k & 1) ? Tint{ 0.10f, 0.12f, 0.50f, 0.6f } : Tint{ 0.52f, 0.08f, 0.07f, 0.6f };
			const Line way = k < 2 ? Line{ { -13.2f, 24.0f + d }, { -6.0f, 27.4f + d }, { 0.0f, 26.2f + d }, { 1.0f - d, 20.0f }, { -2.0f - d, 14.6f }, { 1.4f, 9.6f } } : Line{ { -13.2f, 16.4f + d }, { -8.0f, 13.0f + d }, { -4.0f, 15.6f + d }, { -1.0f, 13.6f + d }, { 1.0f, 8.4f + d } };
			for (size_t i = 0; i + 1 < way.size(); ++i)
				strut(b, { way[i].x, s * way[i].y, low + 0.35f }, { way[i + 1].x, s * way[i + 1].y, low + 0.35f }, 0.42f, 5);
		}
	handrail(b, { { 34.0f, 33.0f, z }, { 34.0f, -33.8f, z }, { -33.8f, -33.8f, z }, { -33.8f, 33.0f, z }, { 9.0f, 33.0f, z } }, 5.2f, 8.4f, kDarkSteel, 0.3f);
	handrail(b, { { 17.6f, 33.0f, z }, { 34.0f, 33.0f, z } }, 5.2f, 8.2f, kDarkSteel, 0.3f);
	for (P2 p : { P2{ 31.0f, 30.0f }, P2{ 31.0f, -30.8f }, P2{ -30.8f, -30.8f }, P2{ -30.8f, 30.0f } })
		floodlight(b, { p.x, p.y, z }, 11.0f, V3{ kHeart.x - p.x, -p.y, 0.0f });
}
// The stairs down its left side.
void tableStairs(Builder &b)
{
	steps(b, { 10.6f, 52.0f, 27.4f }, { 10.6f, 34.0f, 49.2f }, { 5.8f, 0.0f, 0.0f });
	b.tint = kZinc;
	b.box(10.4f, 31.8f, 51.6f, 58.0f, 26.8f, 27.4f);
	steps(b, { 25.4f, 76.0f, 0.2f }, { 25.4f, 58.0f, 27.2f }, { 5.8f, 0.0f, 0.0f });
	handrail(b, { { 10.6f, 51.8f, 27.4f }, { 10.6f, 57.8f, 27.4f }, { 25.2f, 57.8f, 27.4f } }, 4.4f, 4.8f, kZinc);
	handrail(b, { { 16.6f, 51.8f, 27.4f }, { 31.6f, 51.8f, 27.4f }, { 31.6f, 57.8f, 27.4f } }, 4.4f, 4.8f, kZinc);
	for (P2 p : { P2{ 11.0f, 57.4f }, P2{ 31.2f, 52.2f }, P2{ 11.0f, 52.2f } })
		b.turned({ p.x, p.y, -0.1f }, { p.x, p.y, 27.0f }, { { 0.0f, 0.55f }, { 1.0f, 0.42f } }, 6, false);
	strut(b, { 11.0f, 57.4f, 3.0f }, { 11.0f, 52.2f, 24.0f }, 0.25f);
	strut(b, { 31.2f, 52.2f, 26.8f }, { 24.0f, 33.0f, 38.0f }, 0.4f);
}
// The pad with its rocket. The game's parts lean outwards at rest and are brought up when the rocket is made ready.
void rocketPad(Builder &b, const RocketPaint &c, bool standing)
{
	begin(b);
	launchTable(b);
	tableStairs(b);
	const V3 arm[3] = { { -6.3f, 0.3f, 48.6f }, { 14.2f, 11.9f, 48.6f }, { 14.6f, -11.5f, 48.6f } }, foot[3] = { { -23.3f, 0.3f, 48.6f }, { 22.2f, 23.3f, 48.6f }, { 22.1f, -22.2f, 48.6f } };
	const float where[3] = { 180.0f, 59.0f, -59.0f }, way[3] = { 180.0f, 55.3f, -55.0f }, armBack[3] = { 45.5f, 40.2f, 41.4f }, footBack[3] = { 55.5f, 46.6f, 48.2f }, high[3] = { 89.4f, 81.2f, 81.2f }, out[3] = { 30.4f, 27.4f, 27.4f };
	static const char *const tower[3] = { "TOWER4", "TOWER2", "TOWER3" }, *const armJoint[3] = { "LADDER04", "LADDER02", "LADDER03" }, *const brace[3] = { "BRACE1", "BRACE2", "BRACE3" }, *const footJoint[3] = { "GANTRY01", "GANTRY02", "GANTRY03" }, *const cabin[3] = { "HOUSECOLOR04", "HOUSECOLOR02", "HOUSECOLOR03" };
	for (int i = 0; i < 3; ++i)
	{
		b.on(tower[i], armJoint[i]);
		if (!standing)
			leaned(b, arm[i], way[i], armBack[i]);
		serviceTower(b, kHeart, where[i], 49.6f, i == 2);
		if (standing) // cabins in the team's colour on the towers
		{
			b.on(cabin[i], cabin[i]);
			const float a = where[i] * 0.0174533f;
			const V3 u = { std::cos(a), std::sin(a), 0.0f }, v = { -std::sin(a), std::cos(a), 0.0f };
			for (float z : { i == 0 ? 134.6f : i == 1 ? 142.4f : 115.0f, i == 1 ? 94.0f : 0.0f })
			{
				if (z == 0.0f)
					continue;
				const V3 o = kHeart + u * 14.4f + kUp * z;
				b.tint = kTeam;
				b.plaque(o, v, kUp, 7.2f, 8.8f, 2.6f, 0.8f);
				b.tint = kDarkSteel;
				b.plaque(o + u * 2.6f, v, kUp, 4.2f, 1.2f, 0.2f);
				b.plaque(o + u * 2.6f - kUp * 2.2f, v, kUp, 4.2f, 1.2f, 0.2f);
			}
		}
		b.on(brace[i], footJoint[i]);
		if (!standing)
			leaned(b, foot[i], way[i], footBack[i]);
		towerBrace(b, kHeart, where[i], 49.8f, out[i], high[i], i == 1 ? kZinc : kDarkSteel);
	}
	if (standing)
	{
		b.on("HOUSECOLOR01", "HOUSECOLOR01");
		b.tint = kTeam;
		b.box(27.7f, 31.3f, -18.1f, -11.4f, 49.4f, 54.8f, 0.4f);
		b.tint = kDarkSteel;
		b.louvre({ 31.3f, -14.75f, 52.4f }, kLeft, kUp, 4.8f, 2.6f, 3, 0.2f);
	}
	b.on("ROCKET", "ROCKET");
	rocket(b, 7.3f, standing ? 0.3f : 0.5f, standing ? 49.6f : 94.5f, c);
}
// A tower of old scaffolding: posts, rails at every height, some boards.
void scaffolding(Builder &b, float x0, float x1, float y0, float y1, float z0, float z1, float step)
{
	const int n = std::max(static_cast<int>(std::lround((z1 - z0) / step)), 1);
	const float h = (z1 - z0) / static_cast<float>(n), xm = (x0 + x1) * 0.5f, ym = (y0 + y1) * 0.5f;
	b.tint = kGreenScaffold;
	for (P2 p : { P2{ x0, y0 }, P2{ x1, y0 }, P2{ x1, y1 }, P2{ x0, y1 }, P2{ xm, y0 }, P2{ xm, y1 }, P2{ x0, ym }, P2{ x1, ym } })
		strut(b, { p.x, p.y, z0 }, { p.x, p.y, z1 + 0.6f }, 0.3f);
	b.tint = kOldScaffold;
	const std::vector<Stamp> was = b.stamps;
	repeat(b, kUp * h, n);
	const float z = z0 + h;
	strut(b, { x0 - 0.6f, y0, z }, { x1 + 0.6f, y0, z }, 0.3f);
	strut(b, { x0 - 0.6f, y1, z }, { x1 + 0.6f, y1, z }, 0.3f);
	strut(b, { x0, y0 - 0.6f, z }, { x0, y1 + 0.6f, z }, 0.3f);
	strut(b, { x1, y0 - 0.6f, z }, { x1, y1 + 0.6f, z }, 0.3f);
	repeat(b, kUp * (h * 3.0f), std::max(n / 3, 1));
	b.tint = kOldWood;
	b.box(x0 + 0.2f, x1 - 0.2f, y1 - 2.6f, y1 - 0.2f, z + 0.3f, z + 0.7f);
	b.box(x0 + 0.2f, x1 - 0.2f, y0 + 0.2f, y0 + 2.4f, z + 0.3f, z + 0.7f);
	b.stamps = was;
}
// The pad when no rocket stands on it: the poles and braces left, all of it in scaffolding.
void emptyPad(Builder &b, bool bio)
{
	begin(b);
	b.gives(36.0f, 1.0f, 21.0f);
	b.gives(-26.0f, 34.0f, 18.0f);
	b.gives(-34.0f, -34.0f, 15.0f);
	launchTable(b);
	tableStairs(b);
	const float where[3] = { 180.0f, 59.0f, -59.0f }, high[3] = { 89.4f, 81.2f, 81.2f }, out[3] = { 30.4f, 27.4f, 27.4f }, top[3] = { 136.0f, 116.0f, 126.0f };
	for (int i = 0; i < 3; ++i)
	{
		const float a = where[i] * 0.0174533f;
		const V3 u = { std::cos(a), std::sin(a), 0.0f }, v = { -std::sin(a), std::cos(a), 0.0f }, o = kHeart + u * 13.9f;
		b.tint = kWhitePole;
		for (float s : { -4.5f, 4.5f })
			pole(b, o + v * s + kUp * 49.6f, o + v * s + kUp * 149.2f, 0.72f);
		towerBrace(b, kHeart, where[i], 49.8f, out[i], high[i], i == 1 ? kZinc : kDarkSteel);
		scaffolding(b, o.x - 5.8f, o.x + 5.8f, o.y - 5.8f, o.y + 5.8f, 49.6f, top[i], 5.4f);
	}
	b.tint = kGreenScaffold; // round the edge of the platform
	for (int side = 0; side < 4; ++side)
	{
		const float a = 1.5707963f * static_cast<float>(side);
		const V3 u = { std::cos(a), std::sin(a), 0.0f }, v = { -std::sin(a), std::cos(a), 0.0f };
		repeat(b, v * 7.4f, 10);
		const V3 p = u * 37.0f - v * 33.3f;
		strut(b, p + kUp * 44.0f, p + kUp * 60.0f, 0.3f);
		strut(b, p + kUp * 44.4f, p - u * 4.4f + kUp * 44.4f, 0.26f);
		b.use(kOldScaffold);
		for (float z : { 45.0f, 52.0f, 59.0f })
			strut(b, u * 37.0f - v * 37.2f + kUp * z, u * 37.0f + v * 37.2f + kUp * z, 0.3f);
		b.use(kGreenScaffold);
	}
	for (float y : { -26.4f, 25.6f }) // and round the legs in front
		scaffolding(b, 20.0f, 34.0f, y - 7.0f, y + 7.0f, 0.0f, 35.0f, 7.0f);
	if (bio)
	{
		b.tint = kTeam;
		b.box(27.7f, 31.3f, -18.1f, -11.4f, 49.4f, 54.8f, 0.4f);
		b.tint = kDarkSteel;
		b.louvre({ 31.3f, -14.75f, 52.4f }, kLeft, kUp, 4.8f, 2.6f, 3, 0.2f);
	}
}
const RocketPaint kRedRocket = { { 0.80f, 0.80f, 0.80f, 0.45f, 0.1f, Sheet }, { 0.50f, 0.06f, 0.05f, 0.45f, 0.0f, Smooth }, { 0.52f, 0.05f, 0.045f, 0.45f, 0.0f, Smooth }, { 0.17f, 0.17f, 0.18f, 0.5f, 0.2f, Sheet }, false },
	kGreenRocket = { { 0.78f, 0.79f, 0.74f, 0.5f, 0.1f, Sheet, 0.0f, 0.0f, 0.0f, 0.0f, 0.25f }, { 0.44f, 0.78f, 0.12f, 0.5f, 0.0f, Smooth }, { 0.33f, 0.56f, 0.09f, 0.5f, 0.0f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f }, { 0.09f, 0.095f, 0.09f, 0.5f, 0.2f, Sheet }, true };

// ---- Bridges of stone, their towers, scaffolds ----

const Tint kBridgeStone = { 0.47f, 0.385f, 0.27f, 0.93f, 0.0f, Stone, 0.19f, 0.145f, 0.095f }, kBridgeBlocks = { 0.50f, 0.42f, 0.31f, 0.92f, 0.0f, Concrete }, kCutStone = { 0.60f, 0.51f, 0.385f, 0.9f, 0.0f, Smooth }, kOldRoad = { 0.355f, 0.33f, 0.275f, 0.95f, 0.0f, Concrete };

// Bays of a bridge, all alike: a pier and half an arch to either side of it.
struct StoneBridge
{
	std::vector<float> piers;        // where along x
	std::vector<const char *> joint; // of each
	float bay, y, deck, end0, end1;  // how long a bay is, the middle of the road, its height, where the road ends
	float half = 38.6f;              // to the wall's face

};
void stoneBridge(Builder &b, const StoneBridge &s)
{
	begin(b);
	std::vector<int> part;
	for (size_t i = 0; i < s.piers.size(); ++i)
	{
		static const char *const name[4] = { "BAY1", "BAY2", "BAY3", "BAY4" };
		if (s.joint.empty())
			b.on("BODY");
		else
			b.on(name[i], s.joint[i]);
		part.push_back(b.part);
	}
	const float arch = s.bay * 0.5f, deck = s.deck, spring = deck - 29.0f, crown = deck - 12.3f, base = deck - 57.5f, leg = 7.2f, y1 = s.y + s.half, y0 = s.y - s.half;
	auto atPiers = [&] { // what follows stands at every pier
		b.stamps.clear();
		for (size_t i = 0; i < s.piers.size(); ++i)
			b.stamps.push_back({ part[i], { s.piers[i], 0.0f, 0.0f } });
	};
	auto curve = [&](float t) { const float a = t * 1.5707963f; return P2{ leg + (arch - leg) * (1.0f - std::cos(a)), spring + (crown - spring) * std::sin(a) }; }; // from the pier to the crown
	const int n = 8;
	// The wall over the arch, each way and side of its own picture.
	b.tint = kBridgeStone;
	atPiers();
	for (float way : { 1.0f, -1.0f })
		for (float side : { 1.0f, -1.0f })
		{
			const float y = side > 0.0f ? y1 : y0;
			Ring r = { { 0.0f, y, spring } };
			for (int i = 0; i <= n; ++i)
			{
				const P2 p = curve(static_cast<float>(i) / static_cast<float>(n));
				r.push_back({ way * p.x, y, p.y });
			}
			r.push_back({ way * arch, y, deck - 2.0f });
			r.push_back({ 0.0f, y, deck - 2.0f });
			if (way * side > 0.0f)
				std::reverse(r.begin(), r.end());
			++b.shape;
			b.face(r);
		}
	b.tint = kBridgeBlocks; // under the arch
	for (float way : { 1.0f, -1.0f })
	{
		++b.shape;
		for (int i = 0; i < n; ++i)
		{
			const P2 p = curve(static_cast<float>(i) / static_cast<float>(n)), q = curve(static_cast<float>(i + 1) / static_cast<float>(n));
			Ring r = { { way * p.x, y0, p.y }, { way * p.x, y1, p.y }, { way * q.x, y1, q.y - 0.01f }, { way * q.x, y0, q.y - 0.01f } };
			if (way < 0.0f)
				std::reverse(r.begin(), r.end());
			b.face(r);
		}
	}
	// The stones of the arch, wedge by wedge.
	for (float side : { 1.0f, -1.0f })
		for (float way : { 1.0f, -1.0f })
		{
			const float y = side > 0.0f ? y1 : y0;
			const V3 right = side > 0.0f ? kAft : kFore;
			for (int i = 0; i < n; ++i)
			{
				const float t0 = (static_cast<float>(i) + 0.04f) / static_cast<float>(n), t1 = (static_cast<float>(i) + 0.96f) / static_cast<float>(n);
				auto outward = [&](float t, float by) { const P2 p = curve(t), q = curve(std::min(t + 0.02f, 1.0f)), o = curve(std::max(t - 0.02f, 0.0f)); const float dx = q.x - o.x, dz = q.y - o.y, l = std::sqrt(dx * dx + dz * dz); return P2{ p.x - dz / l * by, p.y + dx / l * by }; };
				const float tall = 5.0f + ((i & 1) ? 0.5f : 0.0f);
				const P2 p[4] = { curve(t0), curve(t1), outward(t1, tall), outward(t0, tall) };
				const P2 c = { (p[0].x + p[1].x) * 0.5f, (p[0].y + p[1].y) * 0.5f };
				Line shape;
				for (P2 q : p)
					shape.push_back({ (q.x - c.x) * way * right.x, q.y - c.y });
				if (way * right.x < 0.0f)
					std::reverse(shape.begin(), shape.end());
				b.tint = kCutStone;
				const float tone = 0.86f + 0.05f * static_cast<float>((i * 3) % 4);
				b.tint.r *= tone; b.tint.g *= tone; b.tint.b *= tone;
				b.plaque({ way * c.x, y, c.y }, right, kUp, shape, 0.8f, 0.2f);
			}
		}
	// The pier: a flat buttress up to the parapet with a shield, a stouter foot with a shoulder.
	for (float side : { 1.0f, -1.0f })
	{
		const float y = side > 0.0f ? y1 : y0;
		const V3 right = side > 0.0f ? kAft : kFore;
		b.tint = kBridgeBlocks;
		b.plaque({ 0.0f, y, (spring + deck - 3.0f) * 0.5f }, right, kUp, 9.0f, deck - 3.0f - spring, 0.9f, 0.2f);
		b.tint = kCutStone;
		for (int i = 0; i < 5; ++i)
			b.plaque({ (i & 1) ? 1.2f : -1.2f, y + side * 0.85f, spring + 2.4f + 4.2f * static_cast<float>(i) }, right, kUp, 6.0f, 3.0f, 0.3f, 0.12f);
		b.tint = { 0.62f, 0.42f, 0.24f, 0.8f, 0.0f, Smooth };
		b.plaque({ 0.0f, y + side * 0.88f, deck - 9.6f }, right, kUp, { { 0.0f, -4.6f }, { 2.6f, -2.0f }, { 3.2f, 3.0f }, { 0.0f, 2.2f }, { -3.2f, 3.0f }, { -2.6f, -2.0f } }, 0.7f, 0.25f);
	}
	b.tint = kBridgeStone;
	const float w = leg + 0.2f;
	skinOf(b, { rectAt(-w, w, y0 - 1.6f, y1 + 1.6f, base), rectAt(-w, w, y0 - 1.6f, y1 + 1.6f, spring - 7.4f) }, false, false);
	b.tint = kCutStone;
	skinOf(b, { rectAt(-w, w, y0 - 1.6f, y1 + 1.6f, spring - 7.6f), rectAt(-w - 0.7f, w + 0.7f, y0 - 2.3f, y1 + 2.3f, spring - 7.2f), rectAt(-w - 0.7f, w + 0.7f, y0 - 2.3f, y1 + 2.3f, spring - 5.8f), rectAt(-leg, leg, y0 - 0.2f, y1 + 0.2f, spring - 0.6f), rectAt(-leg, leg, y0 - 0.2f, y1 + 0.2f, spring + 0.1f) }, false, false);
	for (float side : { 1.0f, -1.0f }) // quoins on the pier
		for (int i = 0; i < 5; ++i)
			for (float x : { -1.0f, 1.0f })
			{
				const float l = (i & 1) ? 4.6f : 3.0f, z = base + 3.0f + 4.0f * static_cast<float>(i);
				b.plaque({ x * (w - l * 0.5f), side > 0.0f ? y1 + 1.6f : y0 - 1.6f, z }, side > 0.0f ? kAft : kFore, kUp, l, 3.4f, 0.35f, 0.12f);
			}
	for (float way : { 1.0f, -1.0f }) // and lighter stones here and there on its flanks
		for (size_t i = 0; i < s.piers.size(); ++i)
		{
			b.part = part[i];
			roughStones(b, { s.piers[i] + way * w, s.y, spring - 18.0f }, way > 0.0f ? kLeft : kRight, kUp, s.half * 1.9f, 18.0f, 16, { 0.33f, 0.275f, 0.195f, 0.9f, 0.0f, Plaster }, 1.5f);
		}
	atPiers();
	// Cornice on little brackets, the parapet, the road.
	for (float side : { 1.0f, -1.0f })
	{
		const float y = side > 0.0f ? y1 : y0;
		auto section = [&](float x, float in, float out, float z0, float z1) { const float a = y + side * in, c = y + side * out; return Ring{ { x, std::min(a, c), z0 }, { x, std::max(a, c), z0 }, { x, std::max(a, c), z1 }, { x, std::min(a, c), z1 } }; };
		b.tint = kCutStone;
		block(b, { section(-arch, -0.2f, 1.7f, deck - 3.2f, deck - 0.8f), section(arch, -0.2f, 1.7f, deck - 3.2f, deck - 0.8f) }, false, false);
		b.tint = kBridgeBlocks;
		block(b, { section(-arch, -1.4f, 1.1f, deck - 1.0f, deck + 3.0f), section(arch, -1.4f, 1.1f, deck - 1.0f, deck + 3.0f) }, false, false);
		b.tint = { 0.66f, 0.575f, 0.44f, 0.9f, 0.0f, Smooth };
		block(b, { section(-arch, -1.8f, 1.6f, deck + 2.9f, deck + 3.74f), section(arch, -1.8f, 1.6f, deck + 2.9f, deck + 3.74f) }, false, false);
		const std::vector<Stamp> bays = b.stamps;
		const int brackets = 14;
		b.stamps.clear();
		for (const Stamp &p : bays)
			for (int i = 0; i < brackets; ++i)
				b.stamps.push_back({ p.part, p.move + V3{ s.bay * static_cast<float>(i) / static_cast<float>(brackets), 0.0f, 0.0f } });
		b.tint = kCutStone;
		b.plaque({ -arch + s.bay * 0.5f / static_cast<float>(brackets), y, deck - 4.2f }, side > 0.0f ? kAft : kFore, kUp, { { -0.8f, -1.1f }, { 0.8f, -1.1f }, { 1.1f, 1.1f }, { -1.1f, 1.1f } }, 1.3f);
		b.stamps.clear(); // joints of the parapet's stones
		for (const Stamp &p : bays)
			for (int i = 0; i < 8; ++i)
				b.stamps.push_back({ p.part, p.move + V3{ s.bay * static_cast<float>(i) / 8.0f, 0.0f, 0.0f } });
		b.tint = kBridgeStone;
		b.box(-arch + 0.4f, -arch + 1.0f, y + side * -0.15f - 1.55f, y + side * -0.15f + 1.55f, deck - 0.2f, deck + 3.86f);
		b.stamps = bays;
	}
	auto across = [&](float from, float to) { return std::pair<float, float>{ s.y + from, s.y + to }; };
	const float in = s.half - 1.2f;
	const int rows = 4, slabs = 6; // slabs of the road, some patched and worn
	for (int i = 0; i < rows; ++i)
		for (int j = 0; j < slabs; ++j)
		{
			const float tone = 0.78f + 0.07f * static_cast<float>((i * 5 + j * 3 + i * j) % 7);
			b.tint = kOldRoad;
			b.tint.r *= tone; b.tint.g *= tone; b.tint.b *= tone;
			++b.shape;
			b.face(rectAt(-arch + s.bay * static_cast<float>(j) / slabs, -arch + s.bay * static_cast<float>(j + 1) / slabs, y0 + 1.0f + (y1 - y0 - 2.0f) * static_cast<float>(i) / rows, y0 + 1.0f + (y1 - y0 - 2.0f) * static_cast<float>(i + 1) / rows, deck));
		}
	auto line = [&](float a, float c, Tint t, float z) { b.tint = t; const auto [p, q] = across(a, c); quad(b, rectAt(-arch, arch, p, q, deck + z)); };
	line(-3.0f, 3.0f, { 0.30f, 0.30f, 0.225f, 0.95f, 0.0f, Concrete }, 0.12f);
	for (float side : { 1.0f, -1.0f })
	{
		line(side * 3.6f - 0.35f, side * 3.6f + 0.35f, kCutStone, 0.16f);
		line(side * 5.6f - 0.45f, side * 5.6f + 0.45f, kYellowLine, 0.13f);
		line(side * (in - 1.6f) - 0.4f, side * (in - 1.6f) + 0.4f, kWhiteLine, 0.13f);
	}
	const std::vector<Stamp> bays = b.stamps; // dashes, joints across
	b.stamps.clear();
	for (const Stamp &p : bays)
		for (int i = 0; i < 5; ++i)
			b.stamps.push_back({ p.part, p.move + V3{ s.bay * static_cast<float>(i) / 5.0f, 0.0f, 0.0f } });
	b.tint = kWhiteLine;
	for (float y : { -26.4f, -16.0f, 16.0f, 26.4f })
		stripe(b, -arch + 3.0f, -arch + 9.4f, s.y + y - 0.4f, s.y + y + 0.4f, deck + 0.13f);
	b.tint = { 0.20f, 0.185f, 0.15f, 0.95f, 0.0f, Smooth };
	for (float side : { 1.0f, -1.0f })
		quad(b, rectAt(-arch - 0.2f, -arch + 0.25f, s.y + std::min(side * 6.4f, side * in), s.y + std::max(side * 6.4f, side * in), deck + 0.1f));
	b.stamps = bays;
	// The ends: the road runs out over the bank, a post on each side.
	for (int e = 0; e < 2; ++e)
	{
		const size_t i = e ? s.piers.size() - 1u : 0u;
		const float way = s.piers[i] > 0.0f ? 1.0f : -1.0f, x0 = s.piers[i] + way * arch, x1 = way > 0.0f ? s.end1 : s.end0;
		b.stamps = { { part[i] } };
		b.tint = kBridgeStone;
		const Line side = { { x0, crown }, { x0 + (x1 - x0) * 0.35f, crown + 1.6f }, { x1, deck - 3.6f }, { x1, deck - 1.0f }, { x0, deck - 1.4f } };
		Line shape = side;
		if (way < 0.0f)
			std::reverse(shape.begin(), shape.end());
		b.slab(shape, y0, y1);
		b.tint = kOldRoad;
		Ring road = { { x0, y0 + 0.4f, deck }, { x1, y0 + 0.4f, deck - 1.0f }, { x1, y1 - 0.4f, deck - 1.0f }, { x0, y1 - 0.4f, deck } };
		if (way < 0.0f)
			std::reverse(road.begin(), road.end());
		++b.shape;
		b.face(road);
		b.tint = kYellowLine; // the median's round end
		for (float k : { 1.0f, -1.0f })
		{
			Ring r = { { x0, s.y + k * 5.15f, deck + 0.13f }, { x0 + way * 4.6f, s.y, deck - 0.36f }, { x0 + way * 5.6f, s.y, deck - 0.46f }, { x0, s.y + k * 6.05f, deck + 0.13f } };
			if (way * k < 0.0f)
				std::reverse(r.begin(), r.end());
			b.face(r);
		}
		b.tint = { 0.30f, 0.30f, 0.225f, 0.95f, 0.0f, Concrete };
		Ring nose = { { x0, s.y - 3.0f, deck + 0.12f }, { x0 + way * 3.0f, s.y, deck - 0.2f }, { x0, s.y + 3.0f, deck + 0.12f } };
		if (way < 0.0f)
			std::reverse(nose.begin(), nose.end());
		b.face(nose);
		for (float k : { 1.0f, -1.0f })
		{
			const float y = s.y + k * s.half, px = x0 - way * 4.4f;
			b.tint = kBridgeBlocks; // the parapet slopes down
			Line low = { { x0, deck - 3.2f }, { x1, deck - 3.6f }, { x1, deck + 0.2f }, { x0, deck + 3.4f } };
			if (way < 0.0f)
				std::reverse(low.begin(), low.end());
			b.slab(low, y + k * 1.3f, y - k * 1.6f);
			b.tint = kCutStone;
			b.loose = true; // (its shade would fall on every bay)
			b.box(px - 2.0f, px + 2.0f, y + k * 0.2f - 2.0f, y + k * 0.2f + 2.0f, deck - 8.6f, deck + 5.0f, 0.3f);
			b.box(px - 2.8f, px + 2.8f, y + k * 0.2f - 2.8f, y + k * 0.2f + 2.8f, deck + 4.9f, deck + 6.54f, 0.4f);
			b.loose = false;
		}
	}
	b.use(kBridgeStone);
}
void floodBridge(Builder &b) { stoneBridge(b, { { 88.4f, 29.0f, -30.4f, -89.8f }, { "BRIDGE_RIGHT", "BRIDGE_SPAN01", "BRIDGE_SPAN", "BRIDGE_LEFT" }, 59.4f, 0.0f, 0.0f, -128.9f, 126.4f }); }
// Broken masonry strewn over a place.
void stoneHeap(Builder &b, float x, float y, float rx, float ry, float z, int n, float size)
{
	auto part = [](float v) { return v - std::floor(v); };
	const bool was = b.loose;
	b.loose = true;
	for (int i = 0; i < n; ++i)
	{
		const float a = 6.2831853f * part(0.618034f * static_cast<float>(i) + 0.1f), d = std::sqrt((static_cast<float>(i) + 0.5f) / static_cast<float>(n)), s = size * (0.6f + 0.7f * part(0.754878f * static_cast<float>(i)));
		b.aim({ x + rx * d * std::cos(a), y + ry * d * std::sin(a), z + size * 0.5f * (1.0f - d) }, 40.0f * part(0.33f * static_cast<float>(i)) - 20.0f, 137.0f * static_cast<float>(i), 50.0f * part(0.57f * static_cast<float>(i)) - 25.0f);
		b.tint = i % 3 == 0 ? kCutStone : i % 3 == 1 ? kBridgeStone : Tint{ 0.42f, 0.41f, 0.40f, 0.92f, 0.0f, Concrete };
		b.block({ { { -s, -s * 0.7f, -s * 0.6f }, { s * 0.9f, -s * 0.8f, -s * 0.6f }, { s, s * 0.7f, -s * 0.6f }, { -s * 0.8f, s * 0.8f, -s * 0.6f } }, { { -s * 0.8f, -s * 0.5f, s * 0.5f }, { s * 0.7f, -s * 0.7f, s * 0.4f }, { s * 0.8f, s * 0.6f, s * 0.6f }, { -s * 0.7f, s * 0.6f, s * 0.5f } } });
	}
	b.level();
	b.loose = was;
}
const StoneBridge kArcBridge = { { 64.0f, 0.0f, -64.0f }, {}, 64.0f, 4.3f, 0.66f, -105.2f, 105.1f };
void arcBridge(Builder &b)
{
	stoneBridge(b, kArcBridge);
	// Craters in the road, stones off the parapet: more of them when it is about to fall.
	const bool was = b.hidden;
	const float at[6][3] = { { 40.0f, 24.0f, 7.0f }, { -20.0f, -14.0f, 8.0f }, { -74.0f, 22.0f, 6.0f }, { 74.0f, -16.0f, 8.0f }, { 8.0f, 30.0f, 9.0f }, { -46.0f, 6.0f, 9.0f } };
	for (int i = 0; i < 6; ++i)
	{
		b.hidden = was || b.wear == Whole || (i > 1 && b.wear == Damaged);
		b.tint = { 0.10f, 0.09f, 0.075f, 0.95f, 0.0f, Earth };
		++b.shape;
		Ring r;
		for (int k = 0; k < 11; ++k)
		{
			const float a = 0.5711987f * static_cast<float>(k), q = at[i][2] * (0.72f + 0.28f * std::sin(static_cast<float>(k * k + i)));
			r.push_back({ at[i][0] + q * 1.2f * std::cos(a), at[i][1] + q * std::sin(a), kArcBridge.deck + 0.22f });
		}
		b.face(r);
		stoneHeap(b, at[i][0], at[i][1], at[i][2] * 1.2f, at[i][2], kArcBridge.deck + 0.3f, 9, 1.0f);
	}
	b.hidden = was;
}
// What is left of it: both ends, broken off beyond their piers, the middle one a stump.
void arcBridgeFallen(Builder &b)
{
	begin(b);
	const float deck = kArcBridge.deck, y0 = kArcBridge.y - 38.6f, y1 = kArcBridge.y + 38.6f, spring = deck - 29.0f, base = deck - 57.5f;
	for (float way : { 1.0f, -1.0f })
	{
		const float px = way * 64.0f, end = way > 0.0f ? 105.1f : 105.2f, in = way > 0.0f ? 53.0f : 47.0f;
		// The side of it: from the bank to the pier, a stump of the arch beyond.
		Line shape = { { px - 7.2f * way, spring }, { px + 7.2f * way, spring } };
		for (int i = 1; i <= 8; ++i)
		{
			const float a = 1.5707963f * static_cast<float>(i) / 8.0f;
			shape.push_back({ px + way * (7.2f + 24.8f * (1.0f - std::cos(a))), spring + 16.7f * std::sin(a) });
		}
		shape.insert(shape.end(), { { way * end, deck - 3.6f }, { way * end, deck - 1.0f }, { way * 96.0f, deck - 0.1f }, { way * (in + 22.0f), deck - 0.1f }, { way * (in + 19.0f), deck - 2.6f }, { way * (in + 8.0f), deck - 5.0f }, { way * (in + 2.0f), deck - 11.0f }, { way * in, deck - 15.0f }, { way * (in + 1.6f), deck - 21.0f } });
		if (way < 0.0f)
			std::reverse(shape.begin(), shape.end());
		b.tint = kBridgeStone;
		b.slab(shape, y0, y1);
		b.tint = kBridgeStone;
		b.box(px - 7.4f, px + 7.4f, y0 - 1.6f, y1 + 1.6f, base, spring - 5.0f, 0.4f);
		b.tint = kCutStone;
		b.box(px - 8.1f, px + 8.1f, y0 - 2.3f, y1 + 2.3f, spring - 7.4f, spring - 5.6f, 0.4f);
		b.box(px - 7.4f, px + 7.4f, y0 - 0.4f, y1 + 0.4f, spring - 5.8f, spring + 0.4f, 0.5f);
		for (float k : { 1.0f, -1.0f })
		{
			const float y = k > 0.0f ? y1 : y0;
			const V3 right = k > 0.0f ? kAft : kFore;
			b.tint = kBridgeBlocks;
			b.plaque({ px, y, (spring + deck - 8.0f) * 0.5f }, right, kUp, 9.0f, deck - 8.0f - spring, 0.9f, 0.2f);
			b.tint = { 0.62f, 0.42f, 0.24f, 0.8f, 0.0f, Smooth };
			b.plaque({ px, y + k * 0.88f, deck - 11.6f }, right, kUp, { { 0.0f, -4.6f }, { 2.6f, -2.0f }, { 3.2f, 3.0f }, { 0.0f, 2.2f }, { -3.2f, 3.0f }, { -2.6f, -2.0f } }, 0.7f, 0.25f);
			b.tint = kCutStone;
			for (int i = 0; i < 8; ++i)
			{
				auto on = [&](float t, float by) { const float a = t * 1.5707963f, c = std::cos(a), z = std::sin(a); const float nx = -c * 16.7f, nz = z * 24.8f, l = std::sqrt(nx * nx + nz * nz); return P2{ way * (7.2f + 24.8f * (1.0f - c) + nx / l * by) * right.x, 16.7f * z + nz / l * by }; };
				const float t0 = (static_cast<float>(i) + 0.04f) / 8.0f, t1 = (static_cast<float>(i) + 0.96f) / 8.0f;
				Line stone = { on(t0, 0.0f), on(t1, 0.0f), on(t1, 5.2f), on(t0, 5.2f) };
				if (way * right.x < 0.0f)
					std::reverse(stone.begin(), stone.end());
				b.plaque({ px, y, spring }, right, kUp, stone, 0.8f, 0.2f);
			}
			// Parapet, broken off, and its post.
			const float from = way * (in + (k > 0.0f ? 24.0f : 30.0f));
			b.tint = kBridgeBlocks;
			b.box(std::min(from, way * 96.0f), std::max(from, way * 96.0f), y + k * 1.1f - (k > 0.0f ? 2.5f : 0.0f), y + k * 1.1f + (k > 0.0f ? 0.0f : 2.5f), deck - 1.0f, deck + 3.0f, 0.2f);
			b.tint = kCutStone;
			b.box(std::min(from + way * 3.0f, way * 96.0f), std::max(from + way * 3.0f, way * 96.0f), y + k * 1.5f - (k > 0.0f ? 3.3f : 0.0f), y + k * 1.5f + (k > 0.0f ? 0.0f : 3.3f), deck + 2.9f, deck + 3.74f, 0.2f);
			b.box(way * 91.6f - 2.0f, way * 91.6f + 2.0f, y + k * 0.2f - 2.0f, y + k * 0.2f + 2.0f, deck - 8.6f, deck + 5.0f, 0.3f);
			b.box(way * 91.6f - 2.8f, way * 91.6f + 2.8f, y + k * 0.2f - 2.8f, y + k * 0.2f + 2.8f, deck + 4.9f, deck + 6.54f, 0.4f);
		}
		// What is left of the road: a jagged edge, stone and earth where it is gone.
		auto road = [&](float a, float c, float x, Tint t, float z) {
			b.tint = t;
			Ring r = { { way * x, a, deck + z }, { way * (x + 3.0f), a * 0.6f + c * 0.4f, deck + z }, { way * (x - 1.5f), a * 0.2f + c * 0.8f, deck + z }, { way * (x + 1.0f), c, deck + z }, { way * 96.0f, c, deck + z }, { way * 96.0f, a, deck + z } };
			if (way > 0.0f)
				std::reverse(r.begin(), r.end());
			b.face(r);
		};
		const float cy = kArcBridge.y;
		road(y0 + 1.0f, cy - 12.0f, in + 24.0f, kOldRoad, 0.0f);
		road(cy - 12.0f, cy + 14.0f, in + 20.0f, kOldRoad, 0.0f);
		road(cy + 14.0f, y1 - 1.0f, in + 27.0f, kOldRoad, 0.0f);
		road(cy - 3.0f, cy + 3.0f, in + 13.0f, { 0.30f, 0.30f, 0.225f, 0.95f, 0.0f, Concrete }, 0.14f);
		b.tint = kYellowLine;
		stripe(b, std::min(way * (in + 26.0f), way * 96.0f), std::max(way * (in + 26.0f), way * 96.0f), cy + 5.1f, cy + 6.0f, deck + 0.13f);
		stripe(b, std::min(way * (in + 25.0f), way * 96.0f), std::max(way * (in + 25.0f), way * 96.0f), cy - 6.0f, cy - 5.1f, deck + 0.13f);
		b.tint = kOldRoad;
		Ring bank = { { way * 96.0f, y0 + 0.4f, deck }, { way * end, y0 + 0.4f, deck - 1.0f }, { way * end, y1 - 0.4f, deck - 1.0f }, { way * 96.0f, y1 - 0.4f, deck } };
		if (way < 0.0f)
			std::reverse(bank.begin(), bank.end());
		b.face(bank);
		stoneHeap(b, way * (in + 13.0f), cy, 9.0f, 35.0f, deck - 3.2f, 46, 2.2f);
		stoneHeap(b, way * (in + 4.0f), cy, 3.0f, 34.0f, deck - 10.0f, 18, 2.4f);
		b.tint = kIron; // bars that stuck in it
		for (int i = 0; i < 7; ++i)
		{
			const float y = cy - 32.0f + 10.2f * static_cast<float>(i);
			strut(b, { way * (in + 16.0f), y, deck - 1.0f }, { way * (in + 6.0f - static_cast<float>(i % 3) * 2.0f), y + 1.4f, deck - 1.6f - static_cast<float>(i % 2) * 2.0f }, 0.24f);
		}
	}
	b.tint = kBridgeStone;
	b.box(-7.4f, 7.4f, y0 - 1.6f, y1 + 1.6f, base, spring - 5.0f, 0.4f);
	b.tint = kCutStone;
	b.box(-8.1f, 8.1f, y0 - 2.3f, y1 + 2.3f, spring - 7.4f, spring - 5.6f, 0.4f);
	b.tint = kBridgeBlocks;
	b.block({ rectAt(-7.0f, 7.0f, y0, y1, spring - 5.8f), rectAt(-4.6f, 5.4f, y0 + 5.0f, y1 - 9.0f, spring - 1.4f) });
	stoneHeap(b, 0.0f, kArcBridge.y, 6.0f, 37.0f, spring - 3.4f, 40, 2.2f);
	stoneHeap(b, 24.0f, kArcBridge.y, 14.0f, 34.0f, base + 3.4f, 26, 3.0f); // in the water below
	stoneHeap(b, -26.0f, kArcBridge.y, 14.0f, 34.0f, base + 3.4f, 26, 3.0f);
}

// The posts of small bridges, each a little tower. A window on every side of a wall that leans in:
// at that height, as deep as the wall is far out there.
void fourSlits(Builder &b, float out, float z, float w, float h, Tint frame)
{
	const V3 way[4] = { kFore, kLeft, kAft, kRight };
	for (V3 u : way)
	{
		const V3 right = cross(kUp, u), o = u * out + kUp * z;
		b.tint = frame;
		b.plaque(o, right, kUp, w + 0.8f, h + 0.8f, 0.3f, 0.1f);
		b.tint = kBore;
		b.plaque(o + u * 0.3f, right, kUp, w, h, 0.05f);
		lit(b, o + u * 0.34f, right, kUp, w * 0.9f, h * 0.9f);
	}
}
void stoneTower(Builder &b)
{
	begin(b);
	b.gives(4.4f, 3.6f, 3.0f);
	b.tint = { 0.46f, 0.43f, 0.29f, 0.93f, 0.0f, Stone, 0.17f, 0.15f, 0.10f };
	auto at = [](float r, float z) { return rectAt(-r, r, -r, r, z); };
	b.loft({ at(4.7f, -15.3f), at(4.55f, -2.0f), at(3.35f, 24.4f) }, false, false);
	const Tint quoin = { 0.42f, 0.33f, 0.22f, 0.9f, 0.0f, Smooth };
	for (float x : { -1.0f, 1.0f })
		for (float y : { -1.0f, 1.0f })
			for (int i = 0; i < 8; ++i)
			{
				const float z = -0.6f + 3.1f * static_cast<float>(i), r = 4.55f - (z + 2.0f) * 0.0455f - 0.35f, l = (i & 1) ? 1.5f : 0.9f, w = (i & 1) ? 0.9f : 1.5f;
				b.tint = quoin;
				b.box(std::min(x * (r + 0.55f), x * (r + 0.55f - l)), std::max(x * (r + 0.55f), x * (r + 0.55f - l)), std::min(y * (r + 0.55f), y * (r + 0.55f - w)), std::max(y * (r + 0.55f), y * (r + 0.55f - w)), z, z + 2.0f, 0.1f);
			}
	b.tint = quoin;
	b.loft({ at(4.75f, -0.6f), at(5.0f, -0.4f), at(5.0f, 0.5f), at(4.4f, 1.1f) }, false, false);
	const V3 way[4] = { kFore, kLeft, kAft, kRight };
	for (V3 u : way)
		roughStones(b, u * 3.95f + kUp * 10.0f, cross(kUp, u), unit(kUp - u * 0.0455f), 5.0f, 13.0f, 8, { 0.36f, 0.335f, 0.23f, 0.9f, 0.0f, Plaster }, 0.6f);
	fourSlits(b, 3.55f, 19.4f, 1.9f, 2.6f, quoin);
	b.tint = kOldWood;
	b.box(-4.1f, 4.1f, -4.1f, 4.1f, 23.9f, 24.7f, 0.1f);
	b.tint = { 0.35f, 0.16f, 0.105f, 0.85f, 0.0f, Tiles };
	b.loft({ at(4.3f, 24.6f), at(4.4f, 24.9f), at(0.25f, 28.3f) });
}
void castTower(Builder &b)
{
	begin(b);
	b.gives(-4.4f, 3.8f, 3.0f);
	auto at = [](float r, float z) { return rectAt(-r, r, -r, r, z); };
	b.tint = kPaleConcrete;
	b.loft({ at(5.1f, -3.5f), at(5.05f, 3.6f), at(3.95f, 26.0f) }, false, false);
	b.tint = { 0.25f, 0.27f, 0.315f, 0.85f, 0.0f, Concrete };
	b.loft({ at(5.3f, -3.6f), at(5.28f, 0.4f), at(5.1f, 0.7f), at(5.1f, 1.2f), at(5.2f, 1.5f), at(5.1f, 5.4f), at(4.8f, 5.9f) }, false, false);
	b.tint = { 0.38f, 0.23f, 0.13f, 0.8f, 0.2f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.6f }; // angle irons on its edges
	for (float x : { -1.0f, 1.0f })
		for (float y : { -1.0f, 1.0f })
			b.block({ { { x * 4.45f, y * 4.45f, 5.8f }, { x * 5.05f, y * 4.45f, 5.8f }, { x * 5.05f, y * 5.05f, 5.8f }, { x * 4.45f, y * 5.05f, 5.8f } }, { { x * 3.45f, y * 3.45f, 26.0f }, { x * 4.05f, y * 3.45f, 26.0f }, { x * 4.05f, y * 4.05f, 26.0f }, { x * 3.45f, y * 4.05f, 26.0f } } });
	fourSlits(b, 4.25f, 18.8f, 1.7f, 4.4f, { 0.33f, 0.33f, 0.34f, 0.9f, 0.0f, Concrete });
	b.tint = { 0.30f, 0.155f, 0.11f, 0.85f, 0.0f, Tiles };
	b.loft({ at(4.5f, 25.6f), at(4.7f, 25.9f), at(4.7f, 26.5f), at(0.8f, 28.3f) });
}
void signalTower(Builder &b)
{
	begin(b);
	b.gives(4.6f, 4.8f, 3.6f);
	const Tint blue = { 0.155f, 0.20f, 0.26f, 0.55f, 0.3f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.35f }, panel = { 0.52f, 0.50f, 0.52f, 0.7f, 0.1f, Painted };
	b.tint = blue;
	for (float x : { -1.0f, 1.0f })
		for (float y : { -1.0f, 1.0f })
		{
			const float a = 5.3f, c = 4.2f, w = 0.62f;
			b.block({ { { x * a - w, y * a - w, 0.0f }, { x * a + w, y * a - w, 0.0f }, { x * a + w, y * a + w, 0.0f }, { x * a - w, y * a + w, 0.0f } }, { { x * c - w, y * c - w, 9.6f }, { x * c + w, y * c - w, 9.6f }, { x * c + w, y * c + w, 9.6f }, { x * c - w, y * c + w, 9.6f } } });
			b.box(x * a - 1.1f, x * a + 1.1f, y * a - 1.1f, y * a + 1.1f, 0.0f, 0.6f, 0.1f);
		}
	const float r = 4.75f;
	const Ring mid = rectAt(-r, r, -r, r, 5.0f), low = rectAt(-r - 0.4f, r + 0.4f, -r - 0.4f, r + 0.4f, 1.2f);
	for (size_t i = 0; i < 4u; ++i)
	{
		bar(b, mid[i], mid[(i + 1u) % 4u], 0.42f);
		bar(b, low[i], mid[(i + 1u) % 4u] + kUp * 4.0f, 0.22f);
	}
	const float h = 4.85f;
	b.tint = panel;
	b.plates = 0.5f;
	b.box(-h, h, -h, h, 9.4f, 25.6f);
	b.plates = 1.25f;
	b.tint = kGreyCase;
	b.box(-h - 0.35f, h + 0.35f, -h - 0.35f, h + 0.35f, 9.0f, 10.0f, 0.12f);
	const V3 way[4] = { kFore, kLeft, kAft, kRight };
	for (V3 u : way)
	{
		const V3 right = cross(kUp, u);
		const WallSide s = { u * h - right * h, right, h * 2.0f };
		glaze(b, s, grid({ 1.25f, 3.05f, 4.85f, 6.65f, 8.45f }, { 20.2f }), { 1.25f, 2.3f, 0, 0, kWhiteFrame, kPane, 0.0f }, 0x16u);
		b.tint = kGreyCase;
		for (float a : { 0.2f, 3.3f, 6.4f, 9.5f })
			b.plaque(s.at(a, 14.2f), right, kUp, 0.4f, 7.8f, 0.22f);
		b.plaque(s.at(4.85f, 18.2f), right, kUp, 9.9f, 0.45f, 0.45f);
		b.plaque(s.at(4.85f, 22.2f), right, kUp, 9.9f, 0.45f, 0.45f);
	}
	auto at = [](float q, float z) { return rectAt(-q, q, -q, q, z); };
	b.tint = kOldWood;
	b.loft({ at(5.0f, 24.9f), at(6.0f, 25.4f), at(6.0f, 26.0f) }, false, false);
	b.tint = { 0.20f, 0.31f, 0.33f, 0.75f, 0.0f, Tiles };
	b.loft({ at(6.05f, 25.9f), at(6.05f, 26.3f), at(3.0f, 29.2f), at(0.3f, 33.0f) }, false, true);
	b.tint = { 0.42f, 0.19f, 0.13f, 0.75f, 0.0f, Smooth }; // ridges in red, a few red tiles
	for (float x : { -1.0f, 1.0f })
		for (float y : { -1.0f, 1.0f })
		{
			bar(b, { x * 6.0f, y * 6.0f, 26.35f }, { x * 3.0f, y * 3.0f, 29.25f }, 0.3f);
			bar(b, { x * 3.0f, y * 3.0f, 29.25f }, { x * 0.2f, y * 0.2f, 33.0f }, 0.3f);
		}
}

// Scaffolds that stand in for a bridge being mended: 74 by 114, hollow.
void rustyFrame(Builder &b)
{
	begin(b);
	b.on("BODY", "BOX01");
	const Tint rust = { 0.30f, 0.20f, 0.115f, 0.8f, 0.2f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.6f }, green = { 0.31f, 0.37f, 0.30f, 0.75f, 0.2f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f };
	const float x = 36.0f, y = 56.1f, top = 54.8f;
	auto girder = [&](V3 p, V3 q, float r) { // an H beam: two flanges and a web
		const V3 d = unit(q - p), s = std::fabs(d.z) > 0.9f ? kFore : unit(cross(kUp, d)), n = cross(d, s);
		for (float k : { -1.0f, 1.0f })
			b.block({ { p + n * (k * r) - s * r - n * 0.2f, p + n * (k * r) + s * r - n * 0.2f, p + n * (k * r) + s * r + n * 0.2f, p + n * (k * r) - s * r + n * 0.2f }, { q + n * (k * r) - s * r - n * 0.2f, q + n * (k * r) + s * r - n * 0.2f, q + n * (k * r) + s * r + n * 0.2f, q + n * (k * r) - s * r + n * 0.2f } });
		b.block({ { p - n * r - s * 0.2f, p - n * r + s * 0.2f, p + n * r + s * 0.2f, p + n * r - s * 0.2f }, { q - n * r - s * 0.2f, q - n * r + s * 0.2f, q + n * r + s * 0.2f, q + n * r - s * 0.2f } }, false, false);
	};
	b.tint = green;
	for (float px : { -x, x })
		for (float py : { -y, 0.0f, y })
		{
			girder({ px, py, 0.6f }, { px, py, top - 2.6f }, 1.1f);
			b.box(px - 1.1f, px + 1.1f, std::max(py - 6.6f, -57.2f), std::min(py + 6.6f, 57.2f), 0.0f, 0.7f, 0.1f);
		}
	for (float py : { -y, y })
	{
		girder({ 0.0f, py, 0.6f }, { 0.0f, py, top - 2.6f }, 1.0f);
		b.box(-5.6f, 5.6f, py - 1.1f, py + 1.1f, 0.0f, 0.7f, 0.1f);
	}
	b.tint = rust;
	const float zs[2] = { 27.0f, top - 1.3f };
	for (float z : zs)
	{
		const float r = z > 40.0f ? 1.1f : 0.8f;
		for (float px : { -x, x })
			girder({ px, -y - 1.1f, z }, { px, y + 1.1f, z }, r);
		for (float py : { -y, y })
			girder({ -x - 1.1f, py, z }, { x + 1.1f, py, z }, r);
	}
	girder({ -x, 0.0f, zs[1] }, { x, 0.0f, zs[1] }, 1.7f);
	b.tint = green;
	girder({ 0.0f, -y, zs[1] }, { 0.0f, y, zs[1] }, 0.9f);
	b.tint = kIron; // stays across its corners, bolted plates
	for (float px : { -x, x })
		for (float py : { -y, 0.0f, y })
			for (float k : { -1.0f, 1.0f })
				if (std::fabs(py + k * 8.0f) < 57.0f)
					strut(b, { px, py, 46.0f }, { px, py + k * 8.0f, zs[1] - 0.6f }, 0.5f);
	b.stamps.clear();
	for (float px : { -x, x })
		for (float py : { -y, 0.0f, y })
			for (float z : zs)
				b.stamps.push_back({ b.part, { px + x, py + y, z - zs[0] } });
	b.box(-x - 1.5f, -x + 1.5f, -y - 1.5f, -y + 1.5f, zs[0] - 2.0f, zs[0] + 1.1f, 0.2f);
	b.use(rust);
}
// A cage of white tubes, every field of it crossed. high: fields; heavy: with dark bearers and lozenges.
void whiteCage(Builder &b, int high, bool heavy)
{
	begin(b);
	b.on("BODY", "BOX02");
	const Tint white = { 0.70f, 0.70f, 0.67f, 0.5f, 0.2f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.15f };
	const float x = 36.4f, y = 56.5f, top = 71.7f, bay = y * 0.5f, step = (top - 0.6f) / static_cast<float>(high);
	auto stamped = [&](V3 one, int n, V3 two, int m, V3 three = {}, int k = 1) {
		b.stamps.clear();
		for (int i = 0; i < n; ++i)
			for (int j = 0; j < m; ++j)
				for (int l = 0; l < k; ++l)
					b.stamps.push_back({ b.part, one * static_cast<float>(i) + two * static_cast<float>(j) + three * static_cast<float>(l) });
	};
	const V3 o = { -x, -y, 0.6f }, dy = { 0.0f, bay, 0.0f }, dx = { x, 0.0f, 0.0f }, dz = { 0.0f, 0.0f, step }, X = { 2.0f * x, 0.0f, 0.0f }, Y = { 0.0f, 2.0f * y, 0.0f };
	b.tint = white;
	stamped(X, 2, dy, 5);
	strut(b, o, o + kUp * (top - 0.6f), 0.62f, 6); // posts
	stamped(Y, 2, {}, 1);
	strut(b, o + dx, o + dx + kUp * (top - 0.6f), 0.62f, 6);
	stamped(X, 2, dz, high + 1);
	strut(b, o, o + Y, 0.55f, 6);
	stamped(Y, 2, dz, high + 1);
	strut(b, o, o + X, 0.55f, 6);
	const float thin = 0.34f;
	stamped(X, 2, dy, 4, dz, high); // crosses on the long sides, the short ones, the top
	strut(b, o, o + dy + dz, thin);
	strut(b, o + dy, o + dz, thin);
	stamped(Y, 2, dx, 2, dz, high);
	strut(b, o, o + dx + dz, thin);
	strut(b, o + dx, o + dz, thin);
	const V3 t = o + kUp * (top - 0.6f);
	stamped(dx, 2, dy, 4);
	strut(b, t, t + dx + dy, thin);
	strut(b, t + dx, t + dy, thin);
	stamped(dy, 5, {}, 1);
	strut(b, t, t + X, 0.5f, 6);
	stamped({}, 1, {}, 1);
	strut(b, t + dx, t + dx + Y, 0.62f, 6);
	b.tint = kZinc; // knots
	stamped(X, 2, dy, 5, dz, high + 1);
	b.box(-x - 0.7f, -x + 0.7f, -y - 0.7f, -y + 0.7f, 0.0f, 1.4f, 0.15f);
	stamped(X, 2, dy, 4, dz, high);
	const V3 c = o + (dy + dz) * 0.5f;
	b.box(c.x - 0.5f, c.x + 0.5f, c.y - 0.9f, c.y + 0.9f, c.z - 0.9f, c.z + 0.9f, 0.12f);
	stamped(Y, 2, dx, 2, dz, high);
	const V3 e = o + (dx + dz) * 0.5f;
	b.box(e.x - 0.9f, e.x + 0.9f, e.y - 0.5f, e.y + 0.5f, e.z - 0.9f, e.z + 0.9f, 0.12f);
	if (heavy)
	{
		const Tint dark = { 0.10f, 0.105f, 0.115f, 0.6f, 0.3f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.2f };
		b.tint = dark; // bearers of dark steel under each floor and across the top
		stamped(X, 2, dy, 4, dz, high);
		b.box(-x - 0.4f, -x + 0.4f, -y + 2.4f, -y + bay - 2.4f, 1.6f, 4.0f, 0.15f);
		stamped(Y, 2, dx, 2, dz, high);
		b.box(-x + 3.0f, -3.0f, -y - 0.4f, -y + 0.4f, 1.6f, 4.0f, 0.15f);
		stamped(dy, 4, {}, 1);
		b.box(-x + 1.4f, x - 1.4f, -y + bay * 0.5f - 1.3f, -y + bay * 0.5f + 1.3f, top - 0.6f, top, 0.15f);
		b.tint = kZinc; // lozenges in the crosses
		stamped(X, 2, dy, 4, dz, high);
		const V3 lz = { -x, c.y, c.z };
		b.block({ { lz + V3{ -0.35f, 0.0f, -3.4f }, lz + V3{ -0.35f, 3.4f, 0.0f }, lz + V3{ -0.35f, 0.0f, 3.4f }, lz + V3{ -0.35f, -3.4f, 0.0f } }, { lz + V3{ 0.35f, 0.0f, -3.4f }, lz + V3{ 0.35f, 3.4f, 0.0f }, lz + V3{ 0.35f, 0.0f, 3.4f }, lz + V3{ 0.35f, -3.4f, 0.0f } } });
	}
	b.use(white);
}
// A portal of heavy teal girders, ribbed, with crosses of flat iron.
void tealPortal(Builder &b)
{
	begin(b);
	b.on("BODY", "BOX01");
	const Tint teal = { 0.185f, 0.24f, 0.25f, 0.6f, 0.3f, Painted, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f }, dark = { 0.06f, 0.06f, 0.075f, 0.7f, 0.2f, Smooth };
	const float x = 37.1f, y = 57.2f, top = 54.8f, w = 7.0f;
	b.tint = teal;
	for (float k : { -1.0f, 1.0f }) // the long top girders
		b.box(std::min(k * x, k * (x - w)), std::max(k * x, k * (x - w)), -y, y, top - 5.0f, top, 0.7f);
	for (float kx : { -1.0f, 1.0f })
		for (float ky : { -1.0f, 1.0f }) // the legs, with a broad foot, gussets under the top
		{
			const float x0 = std::min(kx * x, kx * (x - w)), x1 = std::max(kx * x, kx * (x - w)), y0 = std::min(ky * y, ky * (y - 11.0f)), y1 = std::max(ky * y, ky * (y - 11.0f));
			b.tint = teal;
			b.box(x0, x1, y0, y1, 0.0f, top - 4.8f, 0.7f);
			Line gusset = { { ky * (y - 10.6f), top - 14.0f }, { ky * (y - 21.0f), top - 4.6f }, { ky * (y - 10.6f), top - 4.6f } };
			if (ky > 0.0f)
				std::reverse(gusset.begin(), gusset.end());
			b.beam(gusset, x0 + 1.2f, x1 - 1.2f);
			Line foot = { { ky * (y - 10.6f), 8.0f }, { ky * (y - 10.6f), 0.0f }, { ky * (y - 20.0f), 0.0f } };
			if (ky > 0.0f)
				std::reverse(foot.begin(), foot.end());
			b.beam(foot, x0 + 1.2f, x1 - 1.2f);
			Line top2 = { { kx * (x - w + 0.4f), top - 0.4f }, { kx * (x - 17.0f), top - 0.4f }, { kx * (x - w + 0.4f), top - 9.0f } };
			if (kx < 0.0f)
				std::reverse(top2.begin(), top2.end());
			b.slab(top2, y0 + (ky > 0.0f ? 8.6f : 0.6f), y1 - (ky > 0.0f ? 0.6f : 8.6f));
			b.tint = dark; // sunk fields with rows of rivets
			const V3 out = { kx, 0.0f, 0.0f }, side = { 0.0f, ky, 0.0f };
			b.plaque({ kx * x, ky * (y - 6.6f), 25.0f }, cross(kUp, out), kUp, 5.0f, 28.0f, 0.12f);
			b.plaque({ kx * (x - 4.6f), ky * y, 25.0f }, cross(kUp, side), kUp, 2.8f, 28.0f, 0.12f);
			b.tint = kZinc;
			for (float z : { 14.0f, 25.0f, 36.0f })
				b.plaque({ kx * (x + 0.1f), ky * (y - 6.6f), z }, cross(kUp, out), kUp, 5.4f, 0.9f, 0.25f);
		}
	b.tint = dark;
	for (float k : { -1.0f, 1.0f })
		b.plaque({ k * (x - 3.6f), 0.0f, top }, kFore, kLeft, 3.4f, 72.0f, 0.1f);
	b.tint = kZinc;
	repeat(b, { 0.0f, 12.0f, 0.0f }, 6);
	for (float k : { -1.0f, 1.0f })
		b.plaque({ k * (x - 3.6f), -30.0f, top + 0.05f }, kFore, kLeft, 4.2f, 0.9f, 0.25f);
	b.use(teal);
	auto flatIron = [&](V3 p, V3 q, V3 n, float wide) { const V3 s = unit(cross(n, q - p)) * wide, t = n * 0.35f; b.block({ { p - s - t, p + s - t, p + s + t, p - s + t }, { q - s - t, q + s - t, q + s + t, q - s + t } }); };
	for (float k : { -1.0f, 1.0f }) // crosses in the long sides, the ends, on the top
	{
		const float px = k * (x - 3.0f);
		flatIron({ px, -y + 10.0f, 44.0f }, { px, y - 10.0f, 8.0f }, kFore, 1.0f);
		flatIron({ px + 0.4f, y - 10.0f, 44.0f }, { px + 0.4f, -y + 10.0f, 8.0f }, kFore, 1.0f);
		const float py = k * (y - 3.0f);
		flatIron({ -x + 6.0f, py, 42.0f }, { x - 6.0f, py, 8.0f }, kLeft, 0.9f);
		flatIron({ x - 6.0f, py + 0.4f, 42.0f }, { -x + 6.0f, py + 0.4f, 8.0f }, kLeft, 0.9f);
	}
	flatIron({ -x + 5.0f, -30.0f, top - 1.0f }, { x - 5.0f, 30.0f, top - 1.0f }, kUp, 1.7f);
	flatIron({ x - 5.0f, -30.0f, top - 1.4f }, { -x + 5.0f, 30.0f, top - 1.4f }, kUp, 1.7f);
	b.tint = kZinc;
	b.box(-3.4f, 3.4f, -3.4f, 3.4f, top - 1.8f, top - 0.4f, 0.3f);
}

// ---- Bridges of steel ----

const Tint kBridgeSteel = { 0.125f, 0.16f, 0.195f, 0.55f, 0.3f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f };

// An H beam: two flanges (tall apart) and a web.
void girder(Builder &b, V3 p, V3 q, float wide, float tall)
{
	const V3 d = unit(q - p), s = std::fabs(d.z) > 0.98f ? kLeft : unit(cross(kUp, d)), n = cross(d, s);
	const float t = 0.09f * (wide + tall);
	for (float k : { -1.0f, 1.0f })
	{
		const V3 c = n * (k * (tall - t));
		b.block({ { p + c - s * wide - n * t, p + c + s * wide - n * t, p + c + s * wide + n * t, p + c - s * wide + n * t }, { q + c - s * wide - n * t, q + c + s * wide - n * t, q + c + s * wide + n * t, q + c - s * wide + n * t } });
	}
	b.block({ { p - n * tall - s * t, p - n * tall + s * t, p + n * tall + s * t, p + n * tall - s * t }, { q - n * tall - s * t, q - n * tall + s * t, q + n * tall + s * t, q + n * tall - s * t } }, false, false);
}
// The railway bridge: an arched truss over a straight deck. What falls hangs on joints of its own;
// z: how high the rails are; still: nothing falls.
void trainBridge(Builder &b, float z, bool still)
{
	begin(b);
	const float bay = 38.1f, mid = 0.4f, half = 17.0f;
	auto part = [&](const char *name) { if (!still) b.on(name, name, name); };
	auto body = [&] { b.on("BODY"); };
	auto top = [&](int i, float side) { static const float h[5] = { 65.8f, 64.4f, 61.6f, 53.6f, 42.2f }; return V3{ bay * static_cast<float>(i), mid + side * half, z + h[std::abs(i)] }; };
	auto low = [&](int i, float side) { static const float h[6] = { -1.0f, -1.0f, -4.4f, -17.8f, -39.0f, -3.0f }; return V3{ bay * static_cast<float>(i), mid + side * half, z + h[std::abs(i)] }; };
	auto deck = [&](int i, float side) { return V3{ bay * static_cast<float>(i), mid + side * half, z - 1.0f }; };
	auto chord = [&](V3 p, V3 q) { b.tint = kBridgeSteel; girder(b, p, q, 1.5f, 1.8f); };
	auto diagonal = [&](V3 p, V3 q) { b.tint = kBridgeSteel; const V3 d = unit(q - p); girder(b, p + d * 1.2f, q - d * 0.6f, 0.95f, 1.1f); };
	auto gusset = [&](V3 at, float s, float w, float h) { b.tint = kBridgeSteel; b.plaque(at + kLeft * (s * 1.15f), s > 0.0f ? kAft : kFore, kUp, { { -w, -h }, { w, -h }, { w * 1.2f, 0.0f }, { w * 0.6f, h }, { -w * 0.6f, h }, { -w * 1.2f, 0.0f } }, 0.4f, 0.12f); };
	auto vertical = [&](int i, float s, float foot) { b.tint = kBridgeSteel; const V3 t = top(i, s); girder(b, { t.x, t.y, z + foot }, t - kUp * 1.0f, 0.95f, 0.95f); gusset({ t.x, t.y, z + 1.4f }, s, 2.8f, 2.4f); };
	auto portal = [&](int i) { // across between the tops, with small crosses
		const V3 a = top(i, -1.0f), c = top(i, 1.0f), down = kUp * -7.2f;
		b.tint = kBridgeSteel;
		girder(b, a, c, 0.8f, 0.8f);
		girder(b, a + down, c + down, 0.7f, 0.7f);
		repeat(b, (c - a) * 0.25f, 4);
		strut(b, a, a + (c - a) * 0.25f + down, 0.3f);
		strut(b, a + down, a + (c - a) * 0.25f, 0.3f);
		b.use(kBridgeSteel);
		for (float s : { -1.0f, 1.0f })
			gusset(top(i, s), s, 3.0f, 2.2f);
	};
	// The deck from x0 to x1: cross girders, stringers, kerbs that carry a footway.
	auto floor = [&](float x0, float x1) {
		const int n = std::max(static_cast<int>(std::lround((x1 - x0) / 9.525f)), 1);
		const float step = (x1 - x0) / static_cast<float>(n);
		b.tint = kBridgeSteel;
		for (float s : { -1.0f, 1.0f })
		{
			b.box(x0, x1, mid + s * 18.2f - 0.7f, mid + s * 18.2f + 0.7f, z - 4.9f, z - 0.3f, 0.1f);
			b.box(x0, x1, mid + s * 5.2f - 0.5f, mid + s * 5.2f + 0.5f, z - 3.9f, z - 1.2f);
		}
		repeat(b, { step, 0.0f, 0.0f }, n);
		b.box(x0 + step * 0.5f - 0.6f, x0 + step * 0.5f + 0.6f, mid - 17.5f, mid + 17.5f, z - 4.6f, z - 1.4f);
		for (float s : { -1.0f, 1.0f }) // web stiffeners outside
			b.box(x0 + step * 0.5f - 0.25f, x0 + step * 0.5f + 0.25f, mid + s * 18.6f - 0.3f, mid + s * 18.6f + 0.3f, z - 4.7f, z - 0.5f);
		b.use({ 0.285f, 0.285f, 0.265f, 0.95f, 0.0f, Concrete });
		b.box(x0, x1, mid - 17.5f, mid + 17.5f, z - 1.5f, z - 0.75f);
		b.tint = { 0.335f, 0.34f, 0.32f, 0.93f, 0.0f, Concrete };
		for (float s : { -1.0f, 1.0f })
			b.box(x0, x1, mid + s * 13.0f - 4.6f, mid + s * 13.0f + 4.6f, z - 0.9f, z - 0.22f, 0.08f);
	};
	// Ballast, sleepers, rails.
	auto track = [&](float x0, float x1, float up) {
		const float y = 0.55f, zz = z - 0.2f + up;
		b.tint = { 0.40f, 0.37f, 0.32f, 0.97f, 0.0f, Earth, 0.29f, 0.265f, 0.225f, 0.5f };
		quad(b, rectAt(x0, x1, y - 7.85f, y + 7.85f, zz - 0.08f));
		const int n = std::max(static_cast<int>(std::lround((x1 - x0) / 4.0688f)), 1);
		b.tint = { 0.19f, 0.145f, 0.105f, 0.92f, 0.0f, Wood };
		repeat(b, { (x1 - x0) / static_cast<float>(n), 0.0f, 0.0f }, n);
		b.box(x0 + 1.1f, x0 + 2.9f, y - 6.9f, y + 6.9f, zz - 0.1f, zz + 0.16f);
		b.use({ 0.34f, 0.25f, 0.19f, 0.45f, 0.6f, Smooth });
		for (float s : { -1.0f, 1.0f })
		{
			b.tint = { 0.27f, 0.17f, 0.11f, 0.6f, 0.4f, Smooth };
			b.box(x0, x1, y + s * 4.7f - 0.45f, y + s * 4.7f + 0.45f, zz + 0.1f, zz + 0.3f);
			b.tint = { 0.60f, 0.59f, 0.57f, 0.25f, 0.9f, Bare };
			b.box(x0, x1, y + s * 4.7f - 0.2f, y + s * 4.7f + 0.2f, zz + 0.25f, zz + 0.55f);
		}
	};
	// Both ends stand fast.
	for (float way : { -1.0f, 1.0f })
	{
		const int w = static_cast<int>(way);
		auto x = [&](float at) { return way * at; };
		body();
		for (float s : { -1.0f, 1.0f })
		{
			const V3 foot = { x(188.6f), mid + s * half, z }, knee = low(4 * w, s), inner = { x(174.8f), mid + s * half, z - 94.6f };
			chord(top(3 * w, s), top(4 * w, s));
			chord(top(4 * w, s), { x(190.4f), mid + s * half, z - 0.2f });
			chord(low(3 * w, s), knee);
			chord(knee, inner);
			b.tint = kBridgeSteel;
			girder(b, foot - kUp * 4.6f, foot - kUp * 95.6f, 2.0f, 2.2f);
			b.box(foot.x - 3.2f, foot.x + 3.2f, foot.y - 1.8f, foot.y + 1.8f, z - 96.0f, z - 94.4f, 0.2f);
			girder(b, foot - kUp * 94.6f, inner, 0.9f, 0.9f);
			diagonal(foot - kUp * 39.0f, knee);
			diagonal(foot - kUp * 4.0f, knee);
			diagonal(deck(4 * w, s) - kUp * 2.4f, low(3 * w, s));
			diagonal(top(4 * w, s), deck(3 * w, s));
			vertical(3 * w, s, -17.0f);
			vertical(4 * w, s, -38.0f);
			gusset(low(4 * w, s), s, 3.6f, 3.0f);
			gusset(low(3 * w, s), s, 3.2f, 2.4f);
			gusset({ x(188.0f), mid + s * half, z + 1.0f }, s, 3.4f, 2.8f);
			if (still || way > 0.0f)
			{
				chord(top(2 * w, s), top(3 * w, s));
				chord(low(2 * w, s), low(3 * w, s));
				vertical(2 * w, s, -1.0f);
				diagonal(top(2 * w, s), deck(3 * w, s));
			}
		}
		portal(3 * w);
		portal(4 * w);
		if (still || way > 0.0f)
			portal(2 * w);
		b.tint = kBridgeSteel;
		for (float at : { 39.0f, 94.6f }) // across between the legs, a cross at the foot
			girder(b, { x(188.6f), mid - half, z - at }, { x(188.6f), mid + half, z - at }, 0.8f, 0.9f);
		girder(b, low(4 * w, -1.0f), low(4 * w, 1.0f), 0.8f, 0.9f);
		girder(b, low(3 * w, -1.0f), low(3 * w, 1.0f), 0.7f, 0.8f);
		girder(b, { x(174.8f), mid - half, z - 94.6f }, { x(174.8f), mid + half, z - 94.6f }, 0.8f, 0.9f);
		strut(b, { x(188.0f), mid - half, z - 94.6f }, { x(175.4f), mid + half, z - 94.6f }, 0.45f);
		strut(b, { x(188.0f), mid + half, z - 94.6f }, { x(175.4f), mid - half, z - 94.6f }, 0.45f);
		for (float s : { -1.0f, 1.0f }) // the portal frame between the legs
			strut(b, { x(188.6f), mid + s * half, z - 5.0f }, { x(188.6f), mid - s * half, z - 38.4f }, 0.5f);
		floor(std::min(x(75.0f), x(195.2f)), std::max(x(75.0f), x(195.2f)));
	}
	// The left shoulder of the arch, which goes as one.
	part("MESH23");
	for (float s : { -1.0f, 1.0f })
	{
		if (still)
			break;
		chord(top(-3, s), top(-2, s));
		chord(low(-3, s), low(-2, s));
		vertical(-2, s, -1.0f);
		diagonal(top(-2, s), deck(-3, s));
	}
	if (!still)
	{
		portal(-2);
		chord(top(-2, -1.0f), top(-1, -1.0f));
	}
	// The middle, piece by piece.
	const struct { const char *name; int from, to; float side; } ties[8] = { { "MESH05", 0, 1, -1.0f }, { "MESH08", 0, 1, 1.0f }, { "MESH11", 0, -1, -1.0f }, { "MESH10", 0, -1, 1.0f }, { "MESH19", 2, 1, -1.0f }, { "MESH25", 2, 1, 1.0f }, { "MESH22", -2, -1, -1.0f }, { "MESH21", -2, -1, 1.0f } };
	for (const auto &t : ties)
	{
		part(t.name);
		diagonal(top(t.from, t.side), deck(t.to, t.side));
	}
	const struct { const char *name; int from; float side; } tops[7] = { { "MESH07", 0, -1.0f }, { "MESH06", 0, 1.0f }, { "MESH16", 1, -1.0f }, { "MESH24", 1, 1.0f }, { "MESH12", -1, 1.0f }, { "MESH03", -1, -1.0f }, { "MESH13", -2, 1.0f } };
	for (const auto &t : tops)
	{
		part(t.name);
		chord(top(t.from, t.side), top(t.from + 1, t.side));
	}
	if (still)
		chord(top(-2, -1.0f), top(-1, -1.0f));
	const struct { const char *name; int at; float side; } posts[6] = { { "MESH09", 0, -1.0f }, { "MESH10", 0, 1.0f }, { "MESH17", 1, -1.0f }, { "MESH18", 1, 1.0f }, { "MESH02", -1, -1.0f }, { "MESH14", -1, 1.0f } };
	for (const auto &p : posts)
	{
		part(p.name);
		vertical(p.at, p.side, -1.0f);
	}
	const struct { const char *name; int at; } gates[3] = { { "MESH10", 0 }, { "MESH15", 1 }, { "MESH03", -1 } };
	for (const auto &g : gates)
	{
		part(g.name);
		portal(g.at);
	}
	const struct { const char *name; float from, to; } floors[4] = { { "MESH20", -75.0f, -48.8f }, { "OBJECT01", -48.8f, 0.0f }, { "MESH01", 0.0f, 48.8f }, { "OBJECT02", 48.8f, 75.0f } };
	for (const auto &f : floors)
	{
		part(f.name);
		floor(f.from, f.to);
	}
	const struct { const char *name; V3 from, to; } pipes[6] = { { "CYLINDER01", { 61.0f, 16.0f, -2.6f }, { 83.6f, 16.0f, -2.6f } }, { "CYLINDER02", { 61.2f, -16.0f, -2.9f }, { 83.6f, -16.0f, -2.9f } }, { "CYLINDER03", { 58.0f, 0.8f, -2.6f }, { 87.4f, 0.8f, -2.6f } }, { "CYLINDER04", { -51.0f, 3.2f, -2.5f }, { -28.8f, 3.2f, -2.5f } }, { "CYLINDER05", { -51.0f, -10.4f, -2.8f }, { -29.0f, -10.4f, -2.8f } }, { "CYLINDER06", { -55.0f, 12.6f, -2.6f }, { -25.0f, 12.6f, -2.6f } } };
	for (const auto &p : pipes) // mains under the deck, which show when it breaks
	{
		part(p.name);
		b.tint = kIron;
		strut(b, p.from + kUp * z, p.to + kUp * z, 0.9f, 6);
	}
	if (!still)
	{
		b.on("MESH04", "MESH04", "MESH04");
		track(0.0f, 48.8f, -0.03f);
		b.on("PLANE01", "PLANE01", "PLANE01");
	}
	track(-195.2f, 195.3f, 0.0f);
}

// The great suspension bridge. fallen: the form whose pieces drop, with the lengths of deck that go down.
const Tint kTowerStone = { 0.545f, 0.515f, 0.45f, 0.9f, 0.0f, Concrete };
const float kModule = 65.26f; // one length of deck

void suspensionBridge(Builder &b, bool fallen)
{
	begin(b);
	b.on("BODY", "MESH01");
	const int body = b.part;
	// The deck, one length drawn, the rest repeated.
	std::vector<Stamp> lengths;
	for (int i = 0; i < 4; ++i)
	{
		lengths.push_back({ body, { -816.8f - kModule * static_cast<float>(i + 1), 0.0f, 0.0f } });
		lengths.push_back({ body, { 814.7f + kModule * static_cast<float>(i), 0.0f, 0.0f } });
	}
	b.on("MESH105", "MESH105", "MESH105");
	for (int i = 0; i < 25; ++i)
		lengths.push_back({ b.part, { -816.8f + kModule * static_cast<float>(i), 0.0f, 0.0f } });
	if (fallen)
	{
		const struct { const char *name; float from; int n; } drops[7] = { { "MESH59", -816.8f, 3 }, { "MESH52", -621.0f, 4 }, { "MESH61", -360.0f, 4 }, { "MESH29", -98.9f, 4 }, { "MESH60", 162.1f, 4 }, { "MESH51", 423.2f, 4 }, { "MESH56", 684.2f, 2 } };
		for (const auto &d : drops)
		{
			b.on(d.name, d.name, d.name);
			for (int i = 0; i < d.n; ++i)
				lengths.push_back({ b.part, { d.from + kModule * static_cast<float>(i), 0.0f, -162.0f } });
		}
	}
	const Tint hull = { 0.33f, 0.335f, 0.33f, 0.7f, 0.1f, Painted }, road = { 0.215f, 0.235f, 0.255f, 0.93f, 0.0f, Concrete }, kerb = { 0.58f, 0.565f, 0.50f, 0.85f, 0.0f, Smooth };
	auto deck = [&](float x0, float x1, bool ends) {
		auto shape = [](float x) { return Ring{ { x, -31.0f, -2.6f }, { x, -21.0f, -7.8f }, { x, 21.0f, -7.8f }, { x, 31.0f, -2.6f }, { x, 31.0f, -0.6f }, { x, -31.0f, -0.6f } }; };
		b.tint = hull;
		b.plates = 0.4f;
		skinOf(b, { shape(x0), shape(x1) }, ends, ends);
		b.plates = 1.25f;
		b.tint = road;
		quad(b, rectAt(x0, x1, -28.0f, 28.0f, 0.0f));
		b.tint = kerb;
		for (float s : { -1.0f, 1.0f })
		{
			const float in = s * 27.6f, out = s * 31.0f;
			auto wall = [&](float x) { return Ring{ { x, std::min(in, out), -0.7f }, { x, std::max(in, out), -0.7f }, { x, s > 0.0f ? out : out + 1.3f, 2.5f }, { x, s > 0.0f ? out - 1.3f : out, 2.5f } }; };
			skinOf(b, { wall(x0), wall(x1) }, false, false);
			strut(b, { x0, s * 30.3f, 4.0f }, { x1, s * 30.3f, 4.0f }, 0.46f, 3);
		}
		b.tint = kYellowLine;
		for (float y : { -0.9f, 0.9f })
			stripe(b, x0, x1, y - 0.4f, y + 0.4f, 0.12f);
		b.tint = kWhiteLine;
		for (float s : { -1.0f, 1.0f })
			stripe(b, x0, x1, s * 26.4f - 0.3f, s * 26.4f + 0.3f, 0.12f);
		b.tint = { 0.10f, 0.11f, 0.12f, 0.8f, 0.2f, Smooth }; // the joint between two lengths
		stripe(b, x0, x0 + 0.7f, -27.4f, 27.4f, 0.1f);
	};
	b.stamps = lengths;
	deck(0.0f, kModule, false);
	std::vector<Stamp> more; // posts of the rail, dashes
	for (const Stamp &s : lengths)
		for (int i = 0; i < 3; ++i)
			more.push_back({ s.part, s.move + V3{ kModule * static_cast<float>(i) / 3.0f, 0.0f, 0.0f } });
	b.stamps = more;
	b.tint = kerb;
	for (float s : { -1.0f, 1.0f })
		strut(b, { kModule / 6.0f, s * 30.3f, 2.3f }, { kModule / 6.0f, s * 30.3f, 4.0f }, 0.5f, 3);
	b.tint = kWhiteLine;
	for (float y : { -13.6f, 13.6f })
		stripe(b, 4.0f, 13.0f, y - 0.4f, y + 0.4f, 0.12f);
	b.on("BODY", "MESH01");
	deck(-1118.6f, -816.8f - kModule * 4.0f, true);
	deck(814.7f + kModule * 4.0f, 1118.6f, true);
	// Approach piers, the bank between them.
	const float piers[4] = { -1070.0f, -1020.35f, 1006.2f, 1055.85f };
	for (int i = 0; i < 4; ++i)
	{
		const bool right = i > 1, outer = i == 0 || i == 3;
		const float x = piers[i], foot = right ? -80.3f : -75.6f, y = outer ? 36.6f : 34.0f;
		for (float s : { -1.0f, 1.0f })
		{
			b.tint = kTowerStone;
			const float a = std::min(s * y, s * (y - 7.0f)), c = std::max(s * y, s * (y - 7.0f));
			b.block({ rectAt(x - 5.9f, x + 5.9f, a - 0.2f, c + 0.2f, foot), rectAt(x - 4.4f, x + 4.4f, a, c, -9.0f), rectAt(x - 4.4f, x + 4.4f, a, c, -4.0f) });
			b.tint = kDarkSteel; // the saddle at the rail where the cable goes down
			b.loose = true; // (its shade would fall on every length of the deck, like that of all that touches one)
			b.box(x - 2.6f, x + 2.6f, s * (outer ? 31.4f : 30.0f) - 1.9f, s * (outer ? 31.4f : 30.0f) + 1.9f, -7.5f, 6.0f, 0.3f);
			b.loose = false;
		}
		b.tint = kTowerStone;
		b.box(x - 4.0f, x + 4.0f, -y + 1.0f, y - 1.0f, -13.5f, -7.4f, 0.4f);
		b.box(x - 2.6f, x + 2.6f, -y + 6.0f, y - 6.0f, -48.0f, -42.0f, 0.3f);
	}
	for (float way : { -1.0f, 1.0f })
	{
		const float x0 = way > 0.0f ? 1003.2f : -1019.8f, x1 = way > 0.0f ? 1060.9f : -1072.8f;
		b.tint = { 0.265f, 0.27f, 0.245f, 0.95f, 0.0f, Concrete };
		b.slab(way > 0.0f ? Line{ { x0, -5.4f }, { x1, -55.6f }, { x1, -52.8f }, { x0, -2.6f } } : Line{ { x1, -55.6f }, { x0, -5.4f }, { x0, -2.6f }, { x1, -52.8f } }, -27.0f, 27.0f);
	}
	// The towers: two legs that lean in, three crossbeams, a saddle on each.
	b.stamps = { { body, { -854.3f, 0.0f, 0.0f } }, { body, { 839.5f, 0.0f, 0.0f } } };
	b.loose = true;
	for (float s : { -1.0f, 1.0f })
	{
		auto at = [&](float z, float wx, float wy) { const float y = s * along(33.4f, 26.3f, std::clamp((z + 96.0f) / 242.6f, 0.0f, 1.0f)) + 0.3f; return ringOf({ { -wx + 0.9f, y - wy }, { wx - 0.9f, y - wy }, { wx, y - wy + 0.9f }, { wx, y + wy - 0.9f }, { wx - 0.9f, y + wy }, { -wx + 0.9f, y + wy }, { -wx, y + wy - 0.9f }, { -wx, y - wy + 0.9f } }, z); };
		b.tint = { 0.40f, 0.405f, 0.43f, 0.92f, 0.0f, Concrete }; // stained by the sea
		b.loft({ at(-96.0f, 9.4f, 4.6f), at(-78.0f, 8.8f, 4.3f) }, false, false);
		b.loft({ at(-78.0f, 8.0f, 4.0f), at(-30.0f, 7.2f, 3.8f) }, false, true);
		b.tint = kTowerStone;
		b.loft({ at(-30.0f, 7.2f, 3.8f), at(26.0f, 6.4f, 3.6f), at(82.0f, 5.8f, 3.4f), at(146.0f, 5.2f, 3.2f) }, false, true);
		b.tint = kerb;
		for (float z : { 32.0f, 74.0f, 118.0f })
		{
			const float w = along(6.7f, 5.4f, (z + 0.0f) / 146.0f);
			b.loft({ at(z - 6.2f, w + 0.5f, 4.1f), at(z + 6.2f, w + 0.4f, 4.0f) });
		}
		b.tint = { 0.16f, 0.16f, 0.155f, 0.9f, 0.0f, Smooth }; // a groove down the front and back
		for (float way : { -1.0f, 1.0f })
			for (float z : { 53.0f, 96.0f, 134.0f })
			{
				const float y = s * along(33.4f, 26.3f, (z + 96.0f) / 242.6f) + 0.3f;
				b.plaque({ way * along(6.6f, 5.2f, z / 146.0f), y, z }, way > 0.0f ? kLeft : kRight, kUp, 1.8f, 22.0f, 0.1f);
			}
	}
	b.tint = kTowerStone;
	for (float z : { -16.0f, 32.0f, 74.0f, 118.0f })
	{
		const float y = along(33.4f, 26.3f, (z + 96.0f) / 242.6f) - 2.8f;
		auto beam = [&](float at, float h) { return Ring{ { -3.4f, at, z - h }, { 3.4f, at, z - h }, { 3.4f, at, z + h }, { -3.4f, at, z + h } }; };
		std::vector<Ring> r = { beam(-y, 6.0f), beam(-y + 8.0f, 3.6f), beam(y - 8.0f, 3.6f), beam(y, 6.0f) };
		b.block(r, false, false);
	}
	b.loose = false;
	b.stamps = { { body } };
	const struct { const char *name; float x, y; } saddles[4] = { { "CYLINDER06", 839.8f, -26.9f }, { "CYLINDER07", 839.8f, 25.3f }, { "CYLINDER08", -854.0f, 25.95f }, { "CYLINDER09", -854.0f, -26.7f } };
	b.tint = { 0.40f, 0.39f, 0.36f, 0.6f, 0.3f, Painted };
	for (const auto &s : saddles)
		b.slab({ { s.x - 6.6f, 146.0f }, { s.x + 6.6f, 146.0f }, { s.x + 6.2f, 149.0f }, { s.x + 3.0f, 152.0f }, { s.x, 152.7f }, { s.x - 3.0f, 152.0f }, { s.x - 6.2f, 149.0f } }, s.y - 3.6f, s.y + 3.6f);
	// The cables: every length on its own joint.
	const Tint cable = { 0.17f, 0.155f, 0.135f, 0.6f, 0.4f, Smooth };
	const struct { const char *name; float x0, z0, x1, z1; } left[11] = { { "BOX288", -853.1f, 148.4f, -692.5f, 109.2f }, { "BOX287", -692.5f, 109.2f, -529.1f, 74.2f }, { "BOX286", -529.1f, 74.2f, -334.1f, 45.2f }, { "BOX285", -334.1f, 45.2f, -131.0f, 31.3f }, { "BOX284", -131.0f, 31.3f, -7.4f, 31.2f }, { "BOX05", -7.4f, 31.2f, 116.2f, 31.4f }, { "MESH02", 116.2f, 31.4f, 220.4f, 38.4f }, { "MESH48", 220.4f, 38.4f, 317.7f, 45.1f }, { "MESH35", 317.7f, 45.1f, 512.6f, 74.2f }, { "MESH46", 512.6f, 74.2f, 676.2f, 109.1f }, { "MESH34", 676.2f, 109.1f, 839.2f, 149.0f } },
		right[11] = { { "MESH25", -853.2f, 148.4f, -692.6f, 109.2f }, { "MESH22", -692.6f, 109.2f, -529.1f, 74.2f }, { "MESH23", -529.1f, 74.2f, -334.2f, 45.2f }, { "MESH24", -334.2f, 45.2f, -131.1f, 31.4f }, { "BOX301", -134.2f, 31.4f, -10.7f, 31.2f }, { "BOX300", -10.7f, 31.2f, 112.9f, 31.1f }, { "BOX299", 112.9f, 31.1f, 316.1f, 45.1f }, { "BOX298", 316.1f, 45.1f, 514.1f, 74.2f }, { "BOX297", 514.1f, 74.2f, 674.5f, 109.1f }, { "BOX302", 674.5f, 109.1f, 839.7f, 149.2f }, {} };
	auto height = [](float x, float x0, float z0, float x1, float z1) { const float t = (x - x0) / (x1 - x0); return z0 + (z1 - z0) * t + 1.64e-4f * (x - x0) * (x - x1); };
	auto rope = [&](const auto &c, float y) {
		b.on(c.name, c.name, c.name);
		b.tint = cable;
		V3 last = { c.x0, y, c.z0 };
		for (int i = 1; i <= 3; ++i)
		{
			const float x = c.x0 + (c.x1 - c.x0) * static_cast<float>(i) / 3.0f;
			const V3 next = { x, y, height(x, c.x0, c.z0, c.x1, c.z1) };
			strut(b, last, next, 1.05f, 6);
			last = next;
		}
	};
	const float y0 = -24.7f, y1 = 26.2f;
	for (const auto &c : left)
		rope(c, y1);
	for (const auto &c : right)
		if (c.name)
			rope(c, y0);
	const struct { const char *name; V3 from, to; } stays[4] = { { "MESH07", { -853.5f, 26.0f, 148.2f }, { -1021.6f, 30.0f, 3.0f } }, { "MESH07", { -853.5f, -26.6f, 148.2f }, { -1021.6f, -30.0f, 3.0f } }, { "MESH101", { 841.9f, 26.2f, 149.0f }, { 1004.9f, 29.8f, 3.0f } }, { "MESH26", { 841.9f, -26.4f, 149.0f }, { 1004.9f, -29.5f, 3.0f } } };
	for (const auto &s : stays)
	{
		b.on(s.name, s.name, s.name);
		b.tint = cable;
		strut(b, s.from, s.to, 1.05f, 6);
	}
	// The hangers: those of the side spans stay with the ends.
	const Tint hanger = { 0.225f, 0.165f, 0.115f, 0.7f, 0.3f, Smooth };
	b.on("BODY", "MESH01");
	b.tint = hanger;
	for (const auto &s : stays)
		for (int i = 1; i < 9; ++i)
		{
			const V3 at = mix3(s.from, s.to, static_cast<float>(i) / 9.0f);
			strut(b, { at.x, s.from.y > 0.0f ? 29.6f : -29.6f, 2.0f }, at, 0.42f, 3);
		}
	b.on("MESH104", "MESH104", "MESH104");
	b.tint = hanger;
	auto hang = [&](const auto &c, float y) {
		const int n = static_cast<int>(std::lround((c.x1 - c.x0) / 21.75f));
		for (int i = 0; i < n; ++i)
		{
			const float x = c.x0 + (c.x1 - c.x0) * (static_cast<float>(i) + 0.5f) / static_cast<float>(n);
			strut(b, { x, y > 0.0f ? 29.6f : -29.6f, 2.0f }, { x, y, height(x, c.x0, c.z0, c.x1, c.z1) - 0.6f }, 0.42f, 3);
		}
	};
	for (const auto &c : left)
		hang(c, y1);
	for (const auto &c : right)
		if (c.name)
			hang(c, y0);
	// The charges under the edge of the deck, with their lamps.
	const struct { const char *name; float x; const char *lamps[2], *third; } bombs[7] = { { "BOMB01", 684.5f, { "BOMBLIGHT01", "BOMBLIGHT08" }, "BOMBLIGHT21" }, { "BOMB02", 423.05f, { "BOMBLIGHT09", "BOMBLIGHT10" }, "BOMBLIGHT22" }, { "BOMB03", 161.6f, { "BOMBLIGHT11", "BOMBLIGHT12" }, "BOMBLIGHT23" }, { "BOMB04", -99.95f, { "BOMBLIGHT13", "BOMBLIGHT14" }, "BOMBLIGHT24" }, { "BOMB05", -360.65f, { "BOMBLIGHT15", "BOMBLIGHT16" }, "BOMBLIGHT25" }, { "BOMB06", -621.25f, { "BOMBLIGHT17", "BOMBLIGHT18" }, "BOMBLIGHT26" }, { "BOMB07", -815.85f, { "BOMBLIGHT19", "BOMBLIGHT20" }, "BOMBLIGHT27" } };
	std::vector<Stamp> bags;
	for (const auto &c : bombs)
	{
		b.on(c.name, c.name, c.name);
		bags.push_back({ b.part, { c.x, -31.0f, -4.5f } });
	}
	b.stamps = bags;
	b.loose = true;
	b.tint = { 0.32f, 0.33f, 0.24f, 0.85f, 0.0f, Smooth };
	b.box(-1.9f, 1.9f, -1.2f, 2.0f, -1.5f, 1.4f, 0.3f);
	b.tint = kRed;
	for (float z : { -0.9f, 0.1f, 1.1f })
		b.turned({ -2.1f, -1.4f, z }, { 2.1f, -1.4f, z }, { { 0.0f, 0.55f }, { 1.0f, 0.55f } }, 6);
	b.tint = kIron;
	for (float x : { -1.1f, 1.1f })
		b.box(x - 0.25f, x + 0.25f, -2.1f, 2.1f, -1.6f, 1.8f);
	for (const auto &c : bombs)
		for (int i = 0; i < (fallen ? 3 : 2); ++i)
		{
			const char *name = i < 2 ? c.lamps[i] : c.third;
			b.on(name, name, name);
			const V3 at = i == 0 ? V3{ c.x, -31.7f, -5.9f } : i == 1 ? V3{ c.x + 1.3f, -30.7f, -4.9f } : V3{ c.x, -32.2f, -3.5f };
			b.tint = kRed;
			b.box(at.x - 0.45f, at.x + 0.45f, at.y - 0.45f, at.y + 0.45f, at.z - 0.45f, at.z + 0.45f);
			shining(b, { 1.0f, 0.12f, 0.08f }, [&] { b.box(at.x - 0.55f, at.x + 0.55f, at.y - 0.55f, at.y + 0.55f, at.z - 0.55f, at.z + 0.55f); });
		}
	b.loose = false;
	b.on("BODY", "MESH01");
}

// ---- Docks ----

const Tint kQuay = { 0.49f, 0.455f, 0.445f, 0.93f, 0.0f, Concrete }, kQuayFoot = { 0.17f, 0.19f, 0.165f, 0.95f, 0.0f, Concrete }, kQuayTop = { 0.57f, 0.56f, 0.505f, 0.93f, 0.0f, Concrete }, kQuayDark = { 0.36f, 0.335f, 0.295f, 0.93f, 0.0f, Concrete }, kTar = { 0.36f, 0.26f, 0.11f, 0.85f, 0.0f, Wood }, kSeaBlue = { 0.23f, 0.42f, 0.45f, 0.55f, 0.2f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.55f };

struct Quay
{
	float x0, x1, y0, y1; // of the slab on top
	float foot;           // how far down it goes
	bool dark;            // tarred over
};
// A quay: a wall of cast blocks, green at the foot, under a slab whose top is exactly 16.5 high.
void quayWall(Builder &b, const Quay &q)
{
	begin(b);
	const float top = 16.5f, in = 1.5f, x0 = q.x0 + in, x1 = q.x1 - in, y0 = q.y0 + in, y1 = q.y1 - in;
	auto at = [&](float grow, float z) { return rectAt(x0 - grow, x1 + grow, y0 - grow, y1 + grow, z); };
	b.tint = kQuay;
	b.plates = 0.6f;
	if (q.foot < -50.0f)
	{
		b.loft({ at(0.0f, -42.0f), at(0.0f, 15.2f) }, false, false);
		b.tint = { 0.34f, 0.335f, 0.315f, 0.94f, 0.0f, Concrete };
		b.loft({ at(0.0f, -52.0f), at(0.0f, -42.0f) }, false, false);
		b.tint = kQuayFoot;
		b.loft({ at(0.0f, q.foot), at(0.0f, -52.0f) }, false, false);
	}
	else
		b.loft({ at(0.0f, q.foot), at(0.0f, 15.2f) }, false, false);
	b.plates = 1.25f;
	// The slab: a kerb round it, the floor in fields.
	b.tint = kQuayTop;
	b.loft({ rectAt(q.x0, q.x1, q.y0, q.y1, 14.0f), rectAt(q.x0, q.x1, q.y0, q.y1, 16.2f), rectAt(q.x0 + 0.3f, q.x1 - 0.3f, q.y0 + 0.3f, q.y1 - 0.3f, top - 0.02f) }, true, false);
	const float fx0 = q.x0 + 0.3f, fx1 = q.x1 - 0.3f, fy0 = q.y0 + 0.3f, fy1 = q.y1 - 0.3f;
	const int nx = std::max(static_cast<int>(std::lround((fx1 - fx0) / 14.0f)), 1), ny = 3;
	for (int i = 0; i < nx; ++i)
		for (int j = 0; j < ny; ++j)
		{
			const float tone = 0.88f + 0.05f * static_cast<float>((i * 5 + j * 3 + i * j) % 5);
			b.tint = q.dark ? kQuayDark : kQuayTop;
			b.tint.r *= tone; b.tint.g *= tone; b.tint.b *= tone;
			++b.shape;
			b.face(rectAt(along(fx0, fx1, static_cast<float>(i) / nx), along(fx0, fx1, static_cast<float>(i + 1) / nx), along(fy0, fy1, static_cast<float>(j) / ny), along(fy0, fy1, static_cast<float>(j + 1) / ny), top - 0.02f));
		}
	b.tint = { 0.15f, 0.14f, 0.13f, 0.95f, 0.0f, Smooth }; // joints between the fields
	for (int i = 1; i < nx; ++i)
		stripe(b, along(fx0, fx1, static_cast<float>(i) / nx) - 0.14f, along(fx0, fx1, static_cast<float>(i) / nx) + 0.14f, fy0, fy1, top);
	for (int j = 1; j < ny; ++j)
		stripe(b, fx0, fx1, along(fy0, fy1, static_cast<float>(j) / ny) - 0.14f, along(fy0, fy1, static_cast<float>(j) / ny) + 0.14f, top);
	// On every side: a course that stands out, drains with rust under them, tall niches.
	const struct { V3 mid, right, out; float w; } sides[4] = { { { (x0 + x1) * 0.5f, y0, 0.0f }, kFore, kRight, x1 - x0 }, { { x1, (y0 + y1) * 0.5f, 0.0f }, kLeft, kFore, y1 - y0 }, { { (x0 + x1) * 0.5f, y1, 0.0f }, kAft, kLeft, x1 - x0 }, { { x0, (y0 + y1) * 0.5f, 0.0f }, kRight, kAft, y1 - y0 } };
	const float bottom = std::max(q.foot, -52.0f);
	for (const auto &s : sides)
	{
		const int n = std::max(static_cast<int>(s.w / 10.0f), 3);
		const V3 first = s.mid - s.right * (s.w * 0.5f - s.w * 0.5f / static_cast<float>(n));
		b.tint = kQuay;
		if (q.foot < -50.0f)
			b.plaque(s.mid + kUp * -4.2f, s.right, kUp, s.w + 0.6f, 1.6f, 0.45f, 0.15f);
		repeat(b, s.right * (s.w / static_cast<float>(n)), n);
		b.tint = kDarkSteel;
		b.plaque(first + kUp * 10.4f, s.right, kUp, 1.5f, 1.9f, 0.18f, 0.08f);
		b.tint = kBore;
		b.plaque(first + kUp * 10.4f + s.out * 0.18f, s.right, kUp, 0.95f, 1.3f, 0.03f);
		b.tint = { 0.27f, 0.16f, 0.10f, 0.95f, 0.0f, Smooth };
		b.plaque(first + kUp * 6.6f, s.right, kUp, { { -0.35f, -2.9f }, { 0.25f, -2.4f }, { 0.55f, 2.8f }, { -0.55f, 2.8f } }, 0.05f);
		b.use(kQuay);
		if (bottom > -50.0f)
			continue;
		b.stamps.clear(); // weed that hangs above the tide line
		for (int i = 0; i < n; ++i)
			b.stamps.push_back({ b.part, s.right * (s.w * static_cast<float>(i) / static_cast<float>(n)) });
		b.tint = kQuayFoot;
		const float f = s.w / static_cast<float>(n);
		b.plaque(first + kUp * -47.0f, s.right, kUp, { { -f * 0.5f, -5.4f }, { f * 0.5f, -5.4f }, { f * 0.42f, 2.0f }, { f * 0.3f, -1.4f }, { f * 0.12f, 6.4f }, { -f * 0.02f, -0.6f }, { -f * 0.2f, 3.6f }, { -f * 0.36f, -2.2f } }, 0.06f);
		const int holes = s.w > 60.0f ? 4 : 2;
		b.stamps.clear();
		for (int i = 0; i < holes; ++i)
			b.stamps.push_back({ b.part, s.right * (s.w * (static_cast<float>(i) + 0.5f) / static_cast<float>(holes)) + kUp * ((i & 1) ? -21.0f : 0.0f) });
		const V3 o = s.mid - s.right * (s.w * 0.5f) + kUp * -16.0f;
		b.tint = kQuayTop;
		b.plaque(o, s.right, kUp, { { -2.3f, -7.0f }, { 2.3f, -7.0f }, { 2.3f, 5.6f }, { 1.2f, 7.4f }, { -1.2f, 7.4f }, { -2.3f, 5.6f } }, 0.45f, 0.15f);
		b.tint = { 0.14f, 0.075f, 0.06f, 0.95f, 0.0f, Smooth };
		b.plaque(o + s.out * 0.45f, s.right, kUp, { { -1.5f, -6.2f }, { 1.5f, -6.2f }, { 1.5f, 5.0f }, { 0.8f, 6.4f }, { -0.8f, 6.4f }, { -1.5f, 5.0f } }, 0.05f);
		b.use(kQuay);
	}
}
// A mooring post on the quay: a blue shank, a red cap worn by ropes.
void bollard(Builder &b, float x, float y)
{
	const float z = 16.45f;
	b.tint = kDarkSteel;
	b.turned({ x, y, z }, { x, y, z + 0.4f }, { { 0.0f, 2.2f }, { 1.0f, 2.1f } }, 10);
	b.tint = kSeaBlue;
	b.turned({ x, y, z + 0.3f }, { x, y, z + 4.0f }, { { 0.0f, 1.5f }, { 0.7f, 1.15f }, { 1.0f, 1.3f } }, 10);
	b.tint = { 0.33f, 0.11f, 0.065f, 0.6f, 0.3f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.6f };
	b.turned({ x, y, z + 3.8f }, { x, y, z + 5.95f }, { { 0.0f, 1.3f }, { 0.45f, 2.7f }, { 0.75f, 2.7f }, { 1.0f, 1.9f } }, 10);
	b.tint = { 0.50f, 0.42f, 0.28f, 0.95f, 0.0f, Cloth, 0.40f, 0.33f, 0.21f, 0.4f }; // a rope left on it
	b.turned({ x, y, z + 1.5f }, { x, y, z + 2.4f }, { { 0.0f, 1.5f }, { 0.5f, 1.95f }, { 1.0f, 1.5f } }, 10, false);
}
// Kerbs of cast iron in red and white, from one end to the other along x or y.
void stripedKerb(Builder &b, V3 from, V3 to)
{
	const V3 d = to - from, u = unit(d), s = cross(kUp, u);
	const int n = std::max(static_cast<int>(std::lround(std::sqrt(dot(d, d)) / 1.75f)), 2) | 1;
	const V3 step = d * (1.0f / static_cast<float>(n));
	for (int k = 0; k < 2; ++k)
	{
		b.tint = k ? Tint{ 0.72f, 0.69f, 0.65f, 0.7f, 0.0f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.2f } : Tint{ 0.38f, 0.08f, 0.065f, 0.7f, 0.0f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f };
		repeat(b, step * 2.0f, k ? n / 2 : n / 2 + 1);
		auto end = [&](V3 p) { return Ring{ p - s * 1.0f, p + s * 1.0f, p + s * 0.7f + kUp * 1.9f, p - s * 0.7f + kUp * 1.9f }; };
		const V3 p = from + step * static_cast<float>(k);
		b.block({ end(p), end(p + step) }, k == 0, k == 0);
		b.use(kIron);
	}
}
// A fender: a ribbed steel box with rubber behind it, on the wall whose outward way is `out`; at: middle of its back.
void fenderBox(Builder &b, V3 at, V3 right, float w, float h)
{
	const V3 out = cross(right, kUp);
	b.tint = kRust;
	b.plaque(at, right, kUp, w + 1.8f, h * 0.6f, 0.9f, 0.1f);
	b.tint = kSeaBlue;
	b.plaque(at + out * 0.4f, right, kUp, w, h, 1.5f, 0.2f);
	const int n = static_cast<int>(w / 1.55f);
	repeat(b, right * (w / static_cast<float>(n)), n);
	b.plaque(at + out * 1.8f - right * (w * 0.5f - w * 0.5f / static_cast<float>(n)), right, kUp, 0.7f, h - 0.4f, 0.4f, 0.1f);
	b.use(kIron);
}
// A baulk of timber bolted along the edge.
void edgeBeam(Builder &b, V3 from, V3 to)
{
	const V3 d = to - from, u = unit(d), s = cross(kUp, u);
	const float l = std::sqrt(dot(d, d));
	b.tint = kTar;
	auto end = [&](V3 p) { return Ring{ p - s * 1.2f, p + s * 1.2f, p + s * 1.2f + kUp * 1.35f, p + s * 0.95f + kUp * 1.6f, p - s * 0.95f + kUp * 1.6f, p - s * 1.2f + kUp * 1.35f }; };
	const int n = std::max(static_cast<int>(std::lround(l / 17.0f)), 1);
	repeat(b, d * (1.0f / static_cast<float>(n)), n);
	b.block({ end(from + u * 0.05f), end(from + d * (1.0f / static_cast<float>(n)) - u * 0.05f) });
	repeat(b, u * 5.1f, static_cast<int>(l / 5.1f));
	b.tint = kZinc;
	const V3 bolt = from + u * 2.4f + kUp * 1.55f;
	b.turned(bolt, bolt + kUp * 0.3f, { { 0.0f, 0.42f }, { 1.0f, 0.36f } }, 6);
	b.use(kTar);
}
void quayLadder(Builder &b, float x)
{
	ladder(b, { x, -21.75f, -30.0f }, { x, -21.75f, 15.6f }, kFore, 2.6f);
}
enum { QuayClean, QuayWorn };
void straightQuay(Builder &b, int kind, bool dark, float foot)
{
	quayWall(b, { -49.3f, 51.0f, -22.9f, 20.0f, foot, dark });
	const float z = 16.45f;
	if (kind == QuayClean)
	{
		for (float x : { 33.3f, 5.0f, -22.2f, -49.2f })
			stripedKerb(b, { x, -16.25f, z }, { x + 17.7f, -16.25f, z });
		bollard(b, 27.6f, -13.0f);
		bollard(b, -26.6f, -13.4f);
	}
	else
	{
		for (V3 k : { V3{ 33.3f, 51.0f, 0 }, V3{ 24.2f, 29.4f, 0 }, V3{ -27.9f, -22.5f, 0 }, V3{ -49.0f, -31.5f, 0 } })
			stripedKerb(b, { k.x, -16.4f, z }, { k.y, -16.4f, z });
		bollard(b, 9.3f, -15.4f);
		bollard(b, -2.9f, -15.0f);
		// Rust and spilt paint round them, old patches in the floor.
		b.tint = { 0.30f, 0.19f, 0.16f, 0.9f, 0.0f, Smooth };
		b.plaque({ 11.6f, -13.6f, z + 0.06f }, kFore, kLeft, { { -5.0f, -2.0f }, { 1.0f, -3.4f }, { 7.0f, -1.6f }, { 3.6f, 1.6f }, { 1.0f, 4.0f }, { -3.6f, 2.6f } }, 0.03f);
		b.tint = { 0.17f, 0.30f, 0.31f, 0.8f, 0.0f, Smooth };
		b.plaque({ -3.6f, -14.4f, z + 0.06f }, kFore, kLeft, { { -4.4f, -3.0f }, { 2.0f, -3.6f }, { 4.6f, -0.4f }, { 1.0f, 3.2f }, { -3.0f, 2.0f } }, 0.03f);
		b.tint = kQuayDark;
		b.tint.r *= dark ? 0.72f : 1.0f; b.tint.g *= dark ? 0.72f : 1.0f; b.tint.b *= dark ? 0.72f : 1.0f;
		b.plaque({ 36.0f, 6.4f, z + 0.05f }, kFore, kLeft, 14.0f, 9.0f, 0.04f);
		b.plaque({ -14.0f, 1.0f, z + 0.05f }, kFore, kLeft, { { -16.0f, -7.0f }, { 2.0f, -7.0f }, { 2.0f, -2.0f }, { 14.0f, -2.0f }, { 14.0f, 6.0f }, { -6.0f, 6.0f }, { -6.0f, 1.0f }, { -16.0f, 1.0f } }, 0.04f);
	}
	edgeBeam(b, { -49.9f, -19.85f, z }, { 51.4f, -19.85f, z });
	for (float x : { 22.8f, -21.8f })
		fenderBox(b, { x, -21.4f, 9.4f }, kFore, 12.4f, 7.6f);
	for (float x : { 42.4f, 1.0f, -40.6f })
		fenderBox(b, { x, -21.4f, 2.4f }, kFore, 15.0f, 3.4f);
	fenderBox(b, { 49.5f, -9.8f, 9.0f }, kLeft, 9.4f, 7.0f);
	fenderBox(b, { -47.8f, -9.8f, 9.0f }, kRight, 9.4f, 7.0f);
	if (foot < -50.0f)
		for (float x : { 33.0f, -8.6f })
			quayLadder(b, x);
}
void cornerQuay(Builder &b, bool dark)
{
	quayWall(b, { -21.4f, 21.7f, -22.9f, 20.0f, -87.5f, dark });
	const float z = 16.45f;
	bollard(b, 2.7f, -14.6f);
	bollard(b, -13.8f, 1.0f);
	stripedKerb(b, { -0.8f, -17.2f, z }, { -16.6f, -17.2f, z });
	stripedKerb(b, { -15.8f, -3.4f, z }, { -15.8f, -15.6f, z });
	edgeBeam(b, { -20.8f, -19.85f, z }, { 21.7f, -19.85f, z });
	edgeBeam(b, { -18.4f, -18.0f, z }, { -18.4f, 19.9f, z });
	b.tint = kQuayDark;
	b.tint.r *= dark ? 0.72f : 1.0f; b.tint.g *= dark ? 0.72f : 1.0f; b.tint.b *= dark ? 0.72f : 1.0f;
	b.plaque({ 10.0f, 4.0f, z + 0.05f }, kFore, kLeft, { { -7.0f, -9.0f }, { 5.0f, -9.0f }, { 5.0f, 1.0f }, { 8.0f, 1.0f }, { 8.0f, 9.0f }, { -4.0f, 9.0f }, { -4.0f, 3.0f }, { -7.0f, 3.0f } }, 0.04f);
	fenderBox(b, { 9.8f, -21.4f, 9.4f }, kFore, 9.4f, 7.6f);
	fenderBox(b, { -10.0f, -21.4f, 4.4f }, kFore, 14.0f, 3.4f);
	fenderBox(b, { -19.9f, -8.4f, 9.4f }, kRight, 9.4f, 7.6f);
	fenderBox(b, { -19.9f, 10.0f, 4.4f }, kRight, 12.0f, 3.4f);
	quayLadder(b, 0.4f);
}
void fillerQuay(Builder &b, bool dark)
{
	quayWall(b, { -22.7f, 19.9f, -20.0f, 22.6f, -87.5f, dark });
}

// The commercial docks: a walkway on the shore over a bank of boulders, a pier on round piles.
const Tint kWalkway = { 0.53f, 0.475f, 0.385f, 0.92f, 0.0f, Concrete }, kDockBrick = { 0.29f, 0.225f, 0.215f, 0.9f, 0.0f, Brick }, kBankEarth = { 0.17f, 0.15f, 0.125f, 0.97f, 0.0f, Earth, 0.11f, 0.10f, 0.085f, 0.5f };
const float kDockTop = 31.7f;

// A slab with a rounded edge over a wall of brick, along a line; the brick stands `in` behind the edge.
void brickEdge(Builder &b, V3 from, V3 to, float in)
{
	const V3 u = unit(to - from), out = cross(u, kUp);
	b.tint = kDockBrick;
	quad(b, { from - out * in + kUp * 23.0f, to - out * in + kUp * 23.0f, to - out * in + kUp * 29.9f, from - out * in + kUp * 29.9f });
	b.tint = kWalkway; // piers of the wall, its foot
	const float l = std::sqrt(dot(to - from, to - from));
	const int n = std::max(static_cast<int>(std::lround(l / 11.0f)), 1);
	b.plaque((from + to) * 0.5f - out * in + kUp * 23.3f, u, kUp, l, 0.9f, 0.4f, 0.1f);
	repeat(b, (to - from) * (1.0f / static_cast<float>(n)), n);
	b.plaque(from + (to - from) * (0.5f / static_cast<float>(n)) - out * in + kUp * 26.4f, u, kUp, 1.4f, 6.8f, 0.45f, 0.12f);
	b.use(kWalkway);
}
// The slab itself from its plan, its top exactly as high as the original's.
void walkway(Builder &b, const Line &plan)
{
	b.tint = kWalkway;
	skinOf(b, { ringOf(plan, 29.9f), ringOf(plan, kDockTop - 0.02f) }, true, true);
}
// Boulders thrown on a slope between four corners: the lower edge from a to c, the upper from d to e.
void boulders(Builder &b, V3 a, V3 c, V3 e, V3 d, int n, float size)
{
	b.tint = kBankEarth;
	++b.shape;
	b.face({ a, c, e, d });
	const V3 out = unit(cross(c - a, d - a)), u = unit(c - a), v = cross(out, u);
	auto part = [](float x) { return x - std::floor(x); };
	const bool was = b.loose;
	b.loose = true;
	for (int k = 0; k < 6; ++k)
	{
		V3 first;
		b.stamps.clear();
		for (int i = k; i < n; i += 6)
		{
			const float t = 0.03f + 0.94f * part(0.754878f * static_cast<float>(i) + 0.31f), w = part(0.569840f * static_cast<float>(i) + 0.17f);
			const V3 p = mix3(mix3(a, c, t), mix3(d, e, t), 0.09f + w * w * 0.8f);
			if (b.stamps.empty())
				first = p;
			b.stamps.push_back({ b.part, p - first });
		}
		if (b.stamps.empty())
			break;
		const float s = size * (0.72f + 0.13f * static_cast<float>(k)), tone = 0.75f + 0.11f * static_cast<float>((k * 2) % 5);
		b.tint = { 0.35f * tone, 0.30f * tone, 0.235f * tone, 0.95f, 0.0f, Plaster };
		Ring low, high;
		for (int j = 0; j < 6; ++j)
		{
			const float q = 1.0471976f * static_cast<float>(j) + 0.5f * static_cast<float>(k), r = s * (0.86f + 0.24f * std::sin(static_cast<float>(j * (k + 2)) + static_cast<float>(k)));
			const V3 way = u * std::cos(q) * 1.25f + v * std::sin(q);
			low.push_back(first + way * r - out * (0.3f * s));
			high.push_back(first + way * (r * 0.62f) + out * (s * (0.62f + 0.16f * std::sin(static_cast<float>(j + k)))));
		}
		b.loft({ low, high }, false, true);
	}
	b.loose = was;
	b.use(kBankEarth);
}
// An iron railing on posts with brackets, as the original's stands, 5.6 high.
void dockRail(Builder &b, const Ring &way)
{
	const Tint iron = { 0.085f, 0.085f, 0.085f, 0.6f, 0.3f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.2f };
	b.tint = iron;
	for (size_t i = 0; i + 1u < way.size(); ++i)
	{
		const V3 p = way[i], q = way[i + 1u], d = q - p, u = unit(d);
		const float l = std::sqrt(dot(d, d));
		const int n = std::max(static_cast<int>(std::lround(l / 10.0f)), 1);
		b.tint = iron;
		strut(b, p + kUp * 5.4f, q + kUp * 5.4f, 0.32f);
		strut(b, p + kUp * 2.9f, q + kUp * 2.9f, 0.22f);
		b.stamps.clear();
		for (int k = 0; k < n + (i + 2u == way.size() ? 1 : 0); ++k)
			b.stamps.push_back({ b.part, d * (static_cast<float>(k) / static_cast<float>(n)) });
		strut(b, p, p + kUp * 5.4f, 0.36f);
		const V3 s = cross(kUp, u);
		b.plaque(p + kUp * 0.1f, u, s, 1.5f, 1.5f, 0.2f);
		b.stamps.clear();
		for (int k = 0; k < n; ++k)
			b.stamps.push_back({ b.part, d * (static_cast<float>(k) / static_cast<float>(n)) });
		const float step = l / static_cast<float>(n);
		strut(b, p + kUp * 4.2f, p + u * 1.3f + kUp * 5.3f, 0.2f, 3);
		strut(b, p + u * step + kUp * 4.2f, p + u * (step - 1.3f) + kUp * 5.3f, 0.2f, 3);
		b.use(iron);
	}
}
void commercialPier(Builder &b)
{
	begin(b);
	b.on("BODY", "DOCK");
	const float top = kDockTop;
	walkway(b, { { 43.8f, -60.0f }, { 54.3f, -60.0f }, { 54.3f, 60.0f }, { 43.8f, 60.0f } });
	walkway(b, { { -56.0f, -30.0f }, { 43.9f, -30.0f }, { 43.9f, 30.0f }, { -56.0f, 30.0f } });
	// The floor of the pier in fields of tarred concrete, a steel edge round them.
	for (int i = 0; i < 6; ++i)
		for (int j = 0; j < 3; ++j)
		{
			const float tone = 0.86f + 0.05f * static_cast<float>((i * 5 + j * 2 + i * j) % 6);
			b.tint = { 0.355f * tone, 0.335f * tone, 0.29f * tone, 0.94f, 0.0f, Concrete };
			b.plaque({ -52.6f + 15.567f * (static_cast<float>(i) + 0.5f), -26.6f + 17.733f * (static_cast<float>(j) + 0.5f), top - 0.04f }, kFore, kLeft, 15.3f, 17.45f, 0.05f);
		}
	b.tint = kDarkSteel;
	for (float y : { -27.0f, 27.0f })
		stripe(b, -53.3f, 41.5f, y - 0.3f, y + 0.3f, top + 0.02f);
	for (float x : { -53.0f, 41.2f })
		stripe(b, x - 0.3f, x + 0.3f, -27.0f, 27.0f, top + 0.02f);
	b.tint = kYellowLine;
	for (float y : { -24.6f, 24.6f })
		stripe(b, -50.0f, 38.0f, y - 0.4f, y + 0.4f, top + 0.03f);
	b.tint = kYellowLine;
	hatching(b, -52.4f, -50.4f, -24.0f, 24.0f, top + 0.03f, 2.4f);
	for (float s : { -1.0f, 1.0f }) // the sides: brick on beams of concrete
	{
		const V3 a = { s > 0.0f ? 43.0f : -56.0f, s * 30.0f, 0.0f }, c = { s > 0.0f ? -56.0f : 43.0f, s * 30.0f, 0.0f };
		brickEdge(b, a, c, 2.2f);
	}
	brickEdge(b, { -56.0f, 30.0f, 0.0f }, { -56.0f, -30.0f, 0.0f }, 2.4f);
	b.tint = { 0.24f, 0.225f, 0.20f, 0.95f, 0.0f, Concrete };
	repeat(b, { 40.9f, 0.0f, 0.0f }, 3);
	b.box(-51.0f, -45.4f, -27.4f, 27.4f, 20.6f, 24.4f, 0.4f);
	// Piles: grey above, mussels and weed below.
	b.stamps.clear();
	for (float x : { 33.6f, -7.3f, -48.2f })
		for (float y : { -24.0f, 24.0f, 0.0f })
			b.stamps.push_back({ b.part, { x, y, 0.0f } });
	b.tint = { 0.40f, 0.375f, 0.335f, 0.93f, 0.0f, Concrete };
	b.turned({ 0.0f, 0.0f, 9.0f }, { 0.0f, 0.0f, 21.0f }, { { 0.0f, 3.5f }, { 0.86f, 3.5f }, { 1.0f, 4.4f } }, 10, false);
	b.tint = { 0.20f, 0.18f, 0.12f, 0.97f, 0.0f, Earth, 0.09f, 0.095f, 0.07f, 0.7f };
	b.turned({ 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 10.4f }, { { 0.0f, 4.1f }, { 0.35f, 3.8f }, { 0.75f, 4.2f }, { 1.0f, 3.4f } }, 10, false);
	b.stamps.clear(); // tyres along the end, where ships come
	for (int i = 0; i < 6; ++i)
		b.stamps.push_back({ b.part, { 0.0f, -25.0f + 10.0f * static_cast<float>(i), 0.0f } });
	b.tint = kRubber;
	b.turned({ -53.8f, 0.0f, 26.6f }, { -55.6f, 0.0f, 26.6f }, { { 0.0f, 1.5f }, { 0.0f, 2.7f }, { 0.3f, 3.1f }, { 0.7f, 3.1f }, { 1.0f, 2.7f }, { 1.0f, 1.5f } }, 10, false);
	b.tint = kIron;
	strut(b, { -55.0f, 0.0f, 29.4f }, { -56.0f, 0.0f, 31.6f }, 0.2f, 3);
	b.use(kIron);
	// The shore: brick, the bank.
	for (float s : { -1.0f, 1.0f })
	{
		const float y0 = s * 30.0f, y1 = s * 60.0f;
		const V3 a = { 43.8f, std::max(y0, y1), 0.0f }, c = { 43.8f, std::min(y0, y1), 0.0f };
		brickEdge(b, a, c, 2.2f);
	}
	boulders(b, { 36.2f, 55.0f, -0.1f }, { 36.2f, -55.0f, -0.1f }, { 46.0f, -57.0f, 23.4f }, { 46.0f, 57.0f, 23.4f }, 168, 2.5f);
	++b.shape; // held on the land side
	b.face({ { 52.0f, -56.0f, -0.1f }, { 52.0f, 56.0f, -0.1f }, { 52.0f, 57.0f, 29.9f }, { 52.0f, -57.0f, 29.9f } });
	b.tint = kBankEarth;
	for (float s : { -1.0f, 1.0f }) // its ends
	{
		Ring r = { { 36.2f, s * 55.0f, -0.1f }, { 46.0f, s * 57.0f, 23.4f }, { 52.0f, s * 57.0f, 23.4f }, { 52.0f, s * 55.0f, -0.1f } };
		if (s > 0.0f)
			std::reverse(r.begin(), r.end());
		++b.shape;
		b.face(r);
		b.tint = kDockBrick;
		b.box(46.0f, 52.4f, std::min(s * 54.0f, s * 57.4f), std::max(s * 54.0f, s * 57.4f), 23.0f, 29.9f);
		b.tint = kBankEarth;
	}
	for (float s : { -1.0f, 1.0f })
	{
		dockRail(b, { { -53.0f, s * 28.0f, top }, { 46.2f, s * 28.0f, top }, { 46.2f, s * 57.8f, top } });
		dockRail(b, { { 46.2f, s * 57.8f, top }, { 53.8f, s * 57.8f, top } });
		for (float x : { -50.6f, 0.0f }) // cleats for the ropes on the kerb
		{
			b.tint = kIron;
			b.box(x - 1.6f, x + 1.6f, s * 29.0f - 0.35f, s * 29.0f + 0.35f, top + 0.5f, top + 0.95f, 0.1f);
			b.box(x - 0.6f, x + 0.6f, s * 29.0f - 0.4f, s * 29.0f + 0.4f, top - 0.05f, top + 0.6f);
		}
	}
}
// The corner of the shore walkway; far: how long its two arms are.
void dockCorner(Builder &b, float far)
{
	begin(b);
	b.on("BODY", "DOCK01");
	const float in = 5.6f, out = 15.8f, top = kDockTop, short1 = far > 30.0f ? 1.6f : 1.2f;
	walkway(b, { { -far, -out }, { 0.0f, -out }, { out, 0.0f }, { out, far }, { in, far }, { in, 0.0f }, { 0.0f, -in }, { -far, -in } });
	b.tint = { 0.30f, 0.27f, 0.225f, 0.95f, 0.0f, Smooth }; // joints
	for (float t = 10.0f; t < far - 5.0f; t += 10.0f)
	{
		stripe(b, in, out, t - 0.14f, t + 0.14f, top);
		stripe(b, -t - 0.14f, -t + 0.14f, -out, -in, top);
	}
	const float w = 2.2f, k = 0.9f; // the brick stands back
	brickEdge(b, { in, far, 0.0f }, { in, k, 0.0f }, w);
	brickEdge(b, { in, 0.0f, 0.0f }, { 0.0f, -in, 0.0f }, w);
	brickEdge(b, { -k, -in, 0.0f }, { -far, -in, 0.0f }, w);
	// The bank below, cut where the arms meet.
	const float hi = in + w, lo = -1.7f, up = 23.4f;
	const int n = far > 30.0f ? 78 : 14;
	boulders(b, { lo, far - 3.0f, -0.1f }, { lo, 1.7f, -0.1f }, { hi, -0.9f, up }, { hi, far - short1, up }, n, 2.6f);
	boulders(b, { lo, 1.7f, -0.1f }, { lo - 0.1f, 1.7f, -0.1f }, { 0.9f, -hi, up }, { hi, -0.9f, up }, 3, 2.2f);
	boulders(b, { lo, 1.7f, -0.1f }, { -far + 3.0f, 1.7f, -0.1f }, { -far + short1, -hi, up }, { 0.9f, -hi, up }, n, 2.6f);
	b.tint = kBankEarth; // held on the land side, its ends
	const float back = out - 2.0f;
	const Line land = { { -far + 0.6f, -back }, { 0.8f, -back }, { back, -0.8f }, { back, far - 0.6f } };
	for (size_t i = 0; i + 1u < land.size(); ++i)
	{
		++b.shape;
		b.face({ { land[i].x, land[i].y, -0.1f }, { land[i + 1u].x, land[i + 1u].y, -0.1f }, { land[i + 1u].x, land[i + 1u].y, 29.9f }, { land[i].x, land[i].y, 29.9f } });
	}
	++b.shape;
	b.face({ { lo, far - 3.0f, -0.1f }, { hi, far - short1, up }, { out - 2.0f, far - short1, up }, { out - 2.0f, far - 3.0f, -0.1f } });
	++b.shape;
	b.face({ { -far + 3.0f, 1.7f, -0.1f }, { -far + 3.0f, -out + 2.0f, -0.1f }, { -far + short1, -out + 2.0f, up }, { -far + short1, -hi, up } });
	b.tint = kDockBrick;
	b.box(hi, out - 2.0f, far - 4.0f, far - 0.5f, 23.0f, 29.9f);
	b.box(-far + 0.5f, -far + 4.0f, -out + 2.0f, -hi, 23.0f, 29.9f);
	dockRail(b, { { 7.7f, far, top }, { 7.7f, 0.0f, top }, { 0.0f, -7.7f, top }, { -far, -7.7f, top } });
}

// ---- The dam ----

const Tint kDamStone = { 0.475f, 0.41f, 0.29f, 0.93f, 0.0f, Concrete }, kDamPale = { 0.555f, 0.485f, 0.35f, 0.92f, 0.0f, Concrete }, kDamDark = { 0.345f, 0.30f, 0.215f, 0.94f, 0.0f, Concrete }, kDamRed = { 0.40f, 0.18f, 0.14f, 0.7f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f };
const float kDamMid = -4.7f, kCrest = 147.2f;

// How far the crest lies back from its middle, at x.
float damBend(float x) { return (x - kDamMid) * (x - kDamMid) / 868.0f; }
// A point on the wall: how far from the middle to an end, how high; down: on the valley's side.
V3 damAt(float s, float z, bool down)
{
	const float t = std::clamp(z / 130.0f, 0.0f, 1.0f), x = kDamMid + s * along(136.0f, 145.5f, t);
	static const float zs[6] = { 0.0f, 24.0f, 48.0f, 68.0f, 98.0f, 130.0f }, out[6] = { -40.0f, -31.6f, -25.0f, -20.2f, -15.0f, -11.4f };
	float y = 6.9f;
	if (down)
	{
		int i = 0;
		while (i < 4 && z > zs[i + 1])
			++i;
		y = along(out[i], out[i + 1], (z - zs[i]) / (zs[i + 1] - zs[i]));
	}
	return { x, y - damBend(x) * along(1.38f, 1.0f, t), z };
}
void damChunk(Builder &b, V3 lo, V3 hi)
{
	const V3 c = (lo + hi) * 0.5f, h = (hi - lo) * 0.5f;
	b.tint = kDamDark;
	b.loft({ { { c.x - h.x * 0.6f, c.y - h.y, lo.z + h.z * 0.4f }, { c.x + h.x, c.y - h.y * 0.5f, lo.z }, { c.x + h.x * 0.7f, c.y + h.y, lo.z + h.z * 0.3f }, { c.x - h.x, c.y + h.y * 0.5f, lo.z } }, { { c.x - h.x, c.y - h.y * 0.7f, c.z + h.z * 0.2f }, { c.x + h.x * 0.9f, c.y - h.y, c.z - h.z * 0.1f }, { c.x + h.x, c.y + h.y * 0.8f, c.z + h.z * 0.3f }, { c.x - h.x * 0.8f, c.y + h.y, c.z } }, { { c.x - h.x * 0.5f, c.y - h.y * 0.4f, hi.z }, { c.x + h.x * 0.5f, c.y - h.y * 0.6f, hi.z - h.z * 0.3f }, { c.x + h.x * 0.6f, c.y + h.y * 0.4f, hi.z - h.z * 0.1f }, { c.x - h.x * 0.4f, c.y + h.y * 0.5f, hi.z - h.z * 0.4f } } });
	b.tint = kIron;
	for (int i = 0; i < 3; ++i)
		strut(b, c + V3{ h.x * 0.4f, h.y * (0.4f * static_cast<float>(i) - 0.4f), h.z * 0.2f }, c + V3{ h.x * 1.05f, h.y * (0.5f * static_cast<float>(i) - 0.5f), h.z * (0.5f + 0.2f * static_cast<float>(i)) }, 0.35f, 3);
}
void damChunkOn(Builder &b, const char *joint, V3 lo, V3 hi)
{
	b.on(joint, joint);
	damChunk(b, lo, hi);
}
enum { DamStands, DamHit, DamBreaks };
// DamHit: a crater in the valley's side; DamBreaks: the pieces of the middle hang on joints and break away.
void dam(Builder &b, int state)
{
	begin(b);
	const bool broken = state == DamBreaks;
	b.gives(20.0f, -14.0f, 34.0f);
	b.gives(-46.0f, -66.0f, 24.0f);
	const int columns = 16, rows = 8;
	const float zs[rows + 1] = { 0.0f, 16.0f, 33.0f, 50.0f, 68.0f, 85.0f, 102.0f, 115.0f, 130.0f };
	const char *const names[4] = { "BODY", "CBDAM04", "CBDAM05", "CBDAM06" };
	auto owner = [&](int i, int k) { // which piece a field of the wall belongs to; k past the rows: the crest
		if (!broken || i < 0 || i >= columns)
			return 0;
		if (i >= 9 && i <= 11 && k >= 3)
			return 2;
		if ((i >= 6 && i <= 8 && k >= 5) || (i == 8 && k >= 4))
			return 3;
		return i >= 5 && i <= 7 && k >= 3 && k < 5 ? 1 : 0;
	};
	auto hit = [&](int i, int k) { return state == DamHit && ((i >= 7 && i <= 8 && k >= 3 && k <= 5) || (i == 7 && k == 2) || (i == 9 && k == 4)); };
	auto part = [&](int o) { if (o) b.on(names[o], names[o]); else b.on("BODY"); };
	auto across = [&](int i) { return static_cast<float>(i) / static_cast<float>(columns) * 2.0f - 1.0f; };
	auto point = [&](int i, int k, bool down) {
		float s = across(i), z = zs[k];
		if (state != DamStands && i > 4 && i < 13 && k > 1 && k < rows) // breaks are never straight
		{
			s += 0.032f * std::sin(static_cast<float>(i * 7 + k * 5));
			z += 5.0f * std::sin(static_cast<float>(i * 5 + k * 11));
		}
		return damAt(s, z, down);
	};
	for (int o = 0; o < (broken ? 4 : 1); ++o)
	{
		part(o);
		for (int i = 0; i < columns; ++i)
			for (int k = 0; k < rows; ++k)
			{
				if (owner(i, k) != o)
					continue;
				const V3 a = point(i, k, true), c = point(i + 1, k, true), d = point(i + 1, k + 1, true), e = point(i, k + 1, true), a2 = point(i, k, false), c2 = point(i + 1, k, false), d2 = point(i + 1, k + 1, false), e2 = point(i, k + 1, false);
				if (hit(i, k))
				{
					const V3 m = (a + c + d + e) * 0.25f, rim[4] = { a, c, d, e };
					Ring floor;
					for (V3 p : rim)
						floor.push_back(p + kLeft * (6.5f + 2.5f * std::sin(p.x * 0.9f + p.z)));
					b.tint = { 0.25f, 0.215f, 0.155f, 0.96f, 0.0f, Scrap };
					++b.shape;
					b.face({ floor[0], floor[1], floor[2] });
					b.face({ floor[0], floor[2], floor[3] });
					b.tint = kDamDark;
					const bool open[4] = { hit(i, k - 1), hit(i + 1, k), hit(i, k + 1), hit(i - 1, k) };
					for (size_t j = 0; j < 4u; ++j)
						if (!open[j])
							b.face({ rim[j], rim[(j + 1u) % 4u], floor[(j + 1u) % 4u], floor[j] });
					b.face({ c2, a2, e2, d2 });
					if (!open[0])
						stoneHeap(b, m.x, m.y + 4.0f, 8.0f, 3.0f, a.z + 2.0f, 9, 2.4f);
					continue;
				}
				const float tone = 0.90f + 0.045f * static_cast<float>((i * 5 + k * 3 + i * k) % 5);
				b.tint = k < 2 ? kDamDark : kDamStone;
				b.tint.r *= tone; b.tint.g *= tone; b.tint.b *= tone;
				++b.shape;
				b.face({ a, c, d, e });
				++b.shape;
				b.face({ c2, a2, e2, d2 });
				b.tint = kDamDark; // where it ends or breaks
				if (owner(i - 1, k) != o || i == 0)
					b.face({ a2, a, e, e2 });
				if (owner(i + 1, k) != o || i == columns - 1)
					b.face({ c, c2, d2, d });
				if (k > 0 && owner(i, k - 1) != o)
					b.face({ a2, c2, c, a });
				if (k + 1 < rows && owner(i, k + 1) != o)
					b.face({ e, d, d2, e2 });
			}
		// Three belts round the wall, a rib on every second joint.
		for (float z : { 33.0f, 68.0f, 102.0f })
			for (int i = 0; i < columns; ++i)
			{
				const int k = z < 40.0f ? 2 : z < 80.0f ? 4 : 6;
				if (owner(i, k) != o || owner(i, k - 1) != o || hit(i, k) || hit(i, k - 1))
					continue;
				b.tint = kDamPale;
				for (bool down : { true, false })
				{
					const V3 way = down ? kRight : kLeft;
					auto at = [&](float s, float zz, float out) { return damAt(s, zz, down) + way * out; };
					const float s0 = across(down ? i : i + 1), s1 = across(down ? i + 1 : i);
					++b.shape;
					b.face({ at(s0, z - 1.0f, 1.3f), at(s1, z - 1.0f, 1.3f), at(s1, z + 5.4f, 1.3f), at(s0, z + 5.4f, 1.3f) });
					b.face({ at(s0, z + 5.4f, 1.3f), at(s1, z + 5.4f, 1.3f), at(s1, z + 6.6f, -0.3f), at(s0, z + 6.6f, -0.3f) });
					b.face({ at(s0, z - 1.8f, -0.2f), at(s1, z - 1.8f, -0.2f), at(s1, z - 1.0f, 1.3f), at(s0, z - 1.0f, 1.3f) });
				}
			}
		// Crest: it flares out over the wall and carries a road between kerbs.
		for (int i = 0; i < columns; ++i)
		{
			if (owner(i, rows) != o)
				continue;
			auto end = [&](int j) {
				const float s = across(j), x = kDamMid + s * 154.0f + (s < 0.0f ? s * 0.1f : 0.0f), y = 10.2f - damBend(x) * 1.0f;
				const V3 in = damAt(s, 130.0f, false), out = damAt(s, 130.0f, true);
				return Ring{ in + kUp * -1.0f, out + kUp * -1.0f, { x, y - 29.2f, 139.6f }, { x, y - 29.2f, kCrest }, { x, y, kCrest }, { x, y, 139.6f } };
			};
			const Ring p = end(i), q = end(i + 1);
			auto strip = [&](size_t u, size_t v, Tint t) { b.tint = t; ++b.shape; b.face({ p[u], q[u], q[v], p[v] }); };
			strip(1, 2, kDamStone);
			strip(2, 3, kDamPale);
			strip(4, 5, kDamPale);
			strip(5, 0, kDamStone);
			auto lane = [&](float f0, float f1, float up, Tint t) { b.tint = t; ++b.shape; b.face({ mix3(p[3], p[4], f0) + kUp * up, mix3(q[3], q[4], f0) + kUp * up, mix3(q[3], q[4], f1) + kUp * up, mix3(p[3], p[4], f1) + kUp * up }); };
			auto riser = [&](float f, float up, float to, bool turned) { b.tint = kDamPale; const V3 a = mix3(p[3], p[4], f), c = mix3(q[3], q[4], f); Ring r = { a + kUp * up, c + kUp * up, c + kUp * to, a + kUp * to }; if (turned) std::reverse(r.begin(), r.end()); ++b.shape; b.face(r); };
			lane(0.0f, 0.13f, 0.0f, kDamPale);
			lane(0.87f, 1.0f, 0.0f, kDamPale);
			riser(0.13f, 0.0f, -0.5f, true);
			riser(0.87f, -0.5f, 0.0f, false);
			lane(0.13f, 0.87f, -0.5f, { 0.36f, 0.32f, 0.245f, 0.94f, 0.0f, Concrete });
			lane(0.17f, 0.185f, -0.4f, kWhiteLine);
			lane(0.815f, 0.83f, -0.4f, kWhiteLine);
			if (owner(i - 1, rows) != o || i == 0 || owner(i + 1, rows) != o || i == columns - 1)
			{
				b.tint = kDamDark;
				if (owner(i - 1, rows) != o || i == 0)
				{
					++b.shape;
					b.face(p);
				}
				if (owner(i + 1, rows) != o || i == columns - 1)
				{
					Ring r = q;
					std::reverse(r.begin(), r.end());
					++b.shape;
					b.face(r);
				}
			}
			for (int j = 0; j < 2; ++j) // dashes on the middle of the road
			{
				b.tint = kYellowLine;
				const V3 m0 = mix3(p[3], p[4], 0.5f), m1 = mix3(q[3], q[4], 0.5f), u = m1 - m0;
				const V3 a = m0 + u * (0.12f + 0.5f * static_cast<float>(j)) - kUp * 0.4f, c = a + u * 0.26f, w = { 0.0f, 0.4f, 0.0f };
				b.face({ a - w, c - w, c + w, a + w });
			}
			for (float f : { 0.03f, 0.97f })
				handrail(b, { mix3(p[3], p[4], f), mix3(q[3], q[4], f) }, 4.4f, 9.6f, kDamRed, 0.3f);
		}
		// Hoists of the sluices on the valley side, each with its rail, its ladder down the wall and its gate.
		const float at[9] = { -130.0f, -97.5f, -66.0f, -36.0f, -4.4f, 26.4f, 58.0f, 88.0f, 121.0f };
		for (float x : at)
		{
			const int i = std::clamp(static_cast<int>((x - kDamMid + 154.0f) / 308.0f * static_cast<float>(columns)), 0, columns - 1);
			if (owner(i, rows) != o)
				continue;
			const float y = -19.0f - damBend(x);
			b.tint = kDamPale;
			b.box(x - 4.0f, x + 4.0f, y - 2.4f, y + 5.6f, 143.4f, 147.9f, 0.4f);
			b.tint = kDamRed;
			b.box(x - 2.3f, x + 2.3f, y - 0.4f, y + 3.8f, 147.8f, 150.0f, 0.4f);
			b.tint = kIron;
			b.turned({ x - 2.7f, y + 1.7f, 149.8f }, { x + 2.7f, y + 1.7f, 149.8f }, { { 0.0f, 1.2f }, { 0.12f, 1.2f }, { 0.12f, 0.75f }, { 0.88f, 0.75f }, { 0.88f, 1.2f }, { 1.0f, 1.2f } }, 8);
			handrail(b, { { x - 3.7f, y + 0.6f, 147.8f }, { x - 3.7f, y - 2.1f, 147.8f }, { x + 3.7f, y - 2.1f, 147.8f }, { x + 3.7f, y + 0.6f, 147.8f } }, 3.9f, 4.0f, kDamRed, 0.26f);
			const float s = (x - kDamMid) / 145.0f;
			const V3 foot = damAt(s, 112.0f, true), head = damAt(s, 127.0f, true);
			b.tint = kDamPale;
			const V3 up = unit(head - foot);
			b.plaque(foot, kFore, up, 7.0f, 9.0f, 1.2f, 0.3f);
			b.tint = kDamRed;
			b.plaque(foot + kRight * 1.2f, kFore, up, 4.6f, 6.4f, 0.4f, 0.15f);
			b.tint = { 0.20f, 0.165f, 0.11f, 0.95f, 0.0f, Smooth }; // water has run down from it
			b.plaque(damAt(s, 87.0f, true), kFore, unit(damAt(s, 98.0f, true) - damAt(s, 87.0f, true)), { { -0.7f, -13.0f }, { 1.1f, -9.0f }, { 2.3f, 12.0f }, { -2.2f, 12.0f } }, 0.1f);
			b.tint = kIron;
			strut(b, { x, y - 1.6f, 143.6f }, foot + kUp * 3.0f + kRight * 1.4f, 0.3f);
		}
	}
	// The power house: turbines behind a sloping front, outlets between buttresses, three penstocks.
	b.on("BODY");
	const float x0 = -65.0f, x1 = 55.7f;
	b.tint = kDamStone;
	b.beam({ { -80.4f, 4.0f }, { -51.0f, 4.0f }, { -51.0f, 33.4f }, { -70.6f, 33.4f }, { -80.0f, 17.6f } }, x0 + 0.6f, x1 - 0.6f);
	parapeted(b, { { x0, -71.4f }, { x1, -71.4f }, { x1, -51.0f }, { x0, -51.0f } }, 31.0f, 34.7f, kDamPale, { 0.49f, 0.42f, 0.32f, 0.94f, 0.0f, Concrete }, kDamPale, 1.0f, 1.2f, true);
	const float ribs[6] = { -68.0f, -43.4f, -18.8f, 5.7f, 30.3f, 54.8f };
	for (int i = 0; i < 6; ++i)
	{
		b.tint = kDamPale;
		b.beam({ { -86.0f, 4.0f }, { -52.6f, 4.0f }, { -52.6f, 20.0f }, { -76.0f, 26.6f }, { -86.0f, 14.6f } }, ribs[i], ribs[i] + 3.6f);
	}
	for (int i = 0; i < 5; ++i)
	{
		const float x = -54.8f + 24.55f * static_cast<float>(i) + 1.0f;
		b.tint = kDamPale; // the mouth of an outlet
		b.plaque({ x, -80.3f, 10.6f }, kFore, kUp, { { -7.0f, -6.0f }, { 7.0f, -6.0f }, { 7.0f, 2.0f }, { 4.6f, 5.6f }, { -4.6f, 5.6f }, { -7.0f, 2.0f } }, 1.4f, 0.4f);
		b.tint = kBore;
		b.plaque({ x, -81.7f, 10.2f }, kFore, kUp, { { -5.2f, -5.6f }, { 5.2f, -5.6f }, { 5.2f, 1.4f }, { 3.4f, 4.2f }, { -3.4f, 4.2f }, { -5.2f, 1.4f } }, 0.1f);
		const V3 up = unit(V3{ 0.0f, 9.4f, 15.8f }); // windows in the slope over it
		for (float d : { -6.0f, 0.0f, 6.0f })
		{
			const V3 o = { x + d, -75.0f, 26.0f };
			b.tint = kGreyCase;
			b.plaque(o, kFore, up, 4.8f, 7.4f, 0.4f, 0.1f);
			b.tint = { 0.07f, 0.09f, 0.10f, 0.25f, 0.3f, Smooth };
			b.plaque(o + cross(kFore, up) * 0.4f, kFore, up, 3.8f, 6.2f, 0.05f);
			lit(b, o + cross(kFore, up) * 0.46f, kFore, up, 3.6f, 6.0f);
			b.tint = kGreyCase;
			b.plaque(o + cross(kFore, up) * 0.44f, kFore, up, 3.8f, 0.4f, 0.1f);
		}
	}
	for (float x : { -47.8f, -3.9f, 39.8f })
	{
		const float back = -14.0f - damBend(x) - 12.0f;
		b.tint = { 0.43f, 0.36f, 0.215f, 0.6f, 0.3f, Painted, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f };
		b.turned({ x, back + 8.0f, 26.0f }, { x, -52.0f, 26.0f }, { { 0.0f, 6.9f }, { 1.0f, 6.9f } }, 14, false);
		b.tint = kDamDark;
		for (float y : { back - 1.0f, -42.0f, -48.4f })
			b.turned({ x, y + 0.8f, 26.0f }, { x, y - 0.8f, 26.0f }, { { 0.0f, 6.8f }, { 0.0f, 7.6f }, { 1.0f, 7.6f }, { 1.0f, 6.8f } }, 14, false);
		b.tint = kDamStone; // the block it comes out of, a saddle under it
		b.box(x - 9.0f, x + 9.0f, back - 0.4f, back + 14.0f, 14.0f, 35.6f, 0.8f);
		b.box(x - 6.0f, x + 6.0f, -46.8f, -43.6f, 4.0f, 22.0f, 0.4f);
	}
	// Its roof: hatches over the turbines, a gantry crane, fans, a line of transformers.
	for (int i = 0; i < 5; ++i)
	{
		const float x = -53.0f + 24.2f * static_cast<float>(i);
		b.tint = kGreyCase;
		b.box(x - 6.4f, x + 6.4f, -67.4f, -55.0f, 33.4f, 34.6f, 0.3f);
		b.tint = kDarkSteel;
		b.turned({ x, -61.2f, 34.5f }, { x, -61.2f, 35.4f }, { { 0.0f, 4.4f }, { 1.0f, 4.1f } }, 14);
		b.tint = kYellowLine;
		for (float d : { -5.4f, 5.4f })
			b.box(x + d - 0.3f, x + d + 0.3f, -66.4f, -56.0f, 34.6f, 34.75f);
	}
	const float g = 18.6f;
	b.tint = { 0.52f, 0.40f, 0.10f, 0.6f, 0.2f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.35f };
	for (float y : { -69.0f, -53.4f })
	{
		for (float x : { g - 4.0f, g + 4.0f })
			b.box(x - 0.8f, x + 0.8f, y - 0.8f, y + 0.8f, 34.0f, 46.0f, 0.15f);
		b.box(g - 6.0f, g + 6.0f, y - 1.0f, y + 1.0f, 34.2f, 36.4f, 0.2f);
	}
	for (float x : { g - 4.0f, g + 4.0f })
		b.box(x - 1.0f, x + 1.0f, -71.4f, -51.4f, 45.4f, 47.8f, 0.2f);
	b.tint = kDarkSteel;
	b.box(g - 5.0f, g + 5.0f, -64.0f, -58.6f, 47.2f, 49.6f, 0.3f);
	strut(b, { g, -61.4f, 47.4f }, { g, -61.4f, 40.0f }, 0.22f);
	b.box(g - 1.0f, g + 1.0f, -62.2f, -60.6f, 38.6f, 40.2f, 0.2f);
	if (state == DamHit) // what lies on the power house and before it
	{
		damChunk(b, { -30.0f, -66.0f, 33.0f }, { -4.0f, -40.0f, 52.0f });
		damChunk(b, { 6.0f, -96.0f, 0.0f }, { 24.0f, -82.0f, 13.0f });
		damChunk(b, { -44.0f, -108.0f, 0.0f }, { -26.0f, -92.0f, 10.0f });
		stoneHeap(b, -14.0f, -96.0f, 34.0f, 12.0f, 1.6f, 34, 2.6f);
		stoneHeap(b, 4.0f, -60.0f, 22.0f, 7.0f, 35.0f, 20, 2.0f);
	}
	if (broken) // what has already come down
	{
		damChunkOn(b, "CBDAM01", { -11.0f, -60.0f, 14.0f }, { 39.6f, -22.0f, 61.0f });
		damChunkOn(b, "CBDAM_FRAG01", { -37.0f, -116.0f, 4.4f }, { 3.2f, -83.0f, 27.7f });
		damChunkOn(b, "CBDAM_FRAG02", { -19.8f, -153.5f, 4.1f }, { 17.2f, -115.1f, 20.8f });
		damChunkOn(b, "CBDAM_FRAG03", { -65.3f, -166.8f, 5.8f }, { -27.5f, -135.2f, 21.2f });
		damChunkOn(b, "CBDAM_FRAG04", { -29.5f, -169.9f, 5.1f }, { -4.7f, -132.0f, 17.6f });
	}
}

// ---- The nuclear plant ----

const Tint kPlantWall = { 0.60f, 0.575f, 0.565f, 0.88f, 0.0f, Plaster }, kPlantFoot = { 0.40f, 0.405f, 0.385f, 0.92f, 0.0f, Concrete }, kPlantRoof = { 0.27f, 0.225f, 0.165f, 0.95f, 0.0f, Deck },
	kShellTop = { 0.61f, 0.58f, 0.475f, 0.9f, 0.0f, Concrete }, kShellMid = { 0.555f, 0.50f, 0.36f, 0.9f, 0.0f, Concrete }, kShellLow = { 0.50f, 0.41f, 0.23f, 0.92f, 0.0f, Concrete }, kShellMark = { 0.235f, 0.185f, 0.10f, 0.9f, 0.0f, Concrete },
	kRibbed = { 0.40f, 0.27f, 0.18f, 0.75f, 0.2f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.8f }, kRibs = { 0.33f, 0.30f, 0.265f, 0.7f, 0.3f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.6f }, kFadedRed = { 0.50f, 0.17f, 0.15f, 0.7f, 0.0f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f };

// A long ladder of few faces.
void climb(Builder &b, V3 from, V3 to, V3 right)
{
	b.tint = kZinc;
	const V3 d = to - from, half = right * 0.95f;
	for (float s : { -1.0f, 1.0f })
		strut(b, from + half * s, to + half * s, 0.2f, 3);
	const int n = static_cast<int>(length(d) / 2.3f);
	repeat(b, d * (1.0f / static_cast<float>(n)), n);
	const V3 first = from + d * (0.5f / static_cast<float>(n));
	strut(b, first - half, first + half, 0.17f, 3);
	b.use(kZinc);
}
// Offices: windows in bands between pilasters over a grey foot, a heavy pink cornice, a sunken roof.
// The plan is the cornice's; bare: walls (bits of Facing) where a neighbour stands.
struct Offices { float x0, x1, y0, y1, foot, top; int floors; uint32_t bare; uint32_t dark = 0x91u; };
const float kCornice = 4.0f, kOver = 1.6f, kSunk = 1.5f;
void offices(Builder &b, const Offices &o)
{
	const Line outer = rect(o.x0, o.x1, o.y0, o.y1), wall = grown(outer, -kOver);
	const float under = o.top - kCornice, first = o.foot + 6.4f;
	b.tint = kPlantWall;
	skinOf(b, { flat(wall, first - 0.5f), flat(wall, under + 0.1f) }, false, false);
	b.tint = kPlantFoot;
	skinOf(b, { flat(grown(wall, 0.4f), o.foot), flat(grown(wall, 0.4f), first - 0.8f), flat(wall, first - 0.3f) }, false, false);
	b.tint = kPink;
	skinOf(b, { flat(wall, under), flat(grown(outer, -0.2f), under + 0.3f), flat(outer, under + 0.8f), flat(outer, o.top - 0.3f), flat(grown(outer, -0.3f), o.top), flat(grown(outer, -2.8f), o.top), flat(grown(outer, -3.0f), o.top - kSunk) }, false, false);
	b.tint = kPlantRoof;
	++b.shape;
	b.face(flat(grown(outer, -3.0f), o.top - kSunk));
	const float storey = (under - first) / static_cast<float>(o.floors);
	for (Facing f : { Front, Left, Back, Right })
	{
		if ((o.bare >> f) & 1u)
			continue;
		const WallSide s = sideOf(f, o.x0 + kOver, o.x1 - kOver, o.y0 + kOver, o.y1 - kOver);
		const int bays = std::max(static_cast<int>(std::lround(s.width / 12.6f)), 2);
		const float bay = s.width / static_cast<float>(bays);
		std::vector<float> across, up;
		for (int i = 0; i < bays; ++i)
			across.push_back(bay * (static_cast<float>(i) + 0.5f));
		for (int i = 0; i < o.floors; ++i)
			up.push_back(first + storey * (static_cast<float>(i) + 0.54f));
		// A band of windows to every storey: its frame and its sill in one piece, panes and posts to every bay.
		const float w = bay - 3.6f, h = storey - 2.6f, at = first + storey * 0.54f;
		const Spots spots = grid(across, up);
		repeat(b, kUp * storey, o.floors);
		auto band = [&](float z0, float z1, float off0, float off1) { ++b.shape; quad(b, { s.at(0.0f, z0, off0), s.at(s.width, z0, off0), s.at(s.width, z1, off1), s.at(0.0f, z1, off1) }); };
		b.tint = kGreenFrame;
		band(at - h * 0.5f - 0.5f, at, 0.08f, 0.08f);
		band(at, at + h * 0.5f + 0.5f, 0.08f, 0.08f);
		b.tint = kWhiteTin;
		band(at - h * 0.5f - 1.2f, at - h * 0.5f - 0.3f, 0.65f, 0.1f);
		const V3 mid = s.at(spots[0].x, at);
		put(b, s, spots);
		b.tint = kTealPane;
		sheet(b, mid + s.out() * 0.16f, s.right, kUp, w, h);
		b.tint = kGreenFrame;
		for (float d : { -0.17f, 0.17f })
			sheet(b, mid + s.out() * 0.24f + s.right * (w * d), s.right, kUp, 0.45f, h);
		put(b, s, spots, o.dark << f);
		b.tint = { 0.12f, 0.20f, 0.19f, 0.5f };
		if (!b.stamps.empty())
			sheet(b, mid + s.out() * 0.2f + kUp * (h * 0.24f), s.right, kUp, w * 0.96f, h * 0.5f);
		put(b, s, spots, 0x5b36d9adu >> (f * 3));
		lit(b, mid + s.out() * 0.2f, s.right, kUp, w * 0.97f, h * 0.96f);
		b.tint = kPlantWall;
		repeat(b, s.right * bay, bays + 1);
		auto strip = [&](float a0, float a1, float off0, float off1) { ++b.shape; quad(b, { s.at(a0, first, off0), s.at(a1, first, off1), s.at(a1, under, off1), s.at(a0, under, off0) }); };
		strip(-1.0f, -0.8f, 0.0f, 0.7f);
		strip(-0.8f, 0.8f, 0.7f, 0.7f);
		strip(0.8f, 1.0f, 0.7f, 0.0f);
		b.use(kBore); // cellar windows
		repeat(b, s.right * bay, bays);
		b.plaque(s.at(bay * 0.36f, o.foot + 3.4f, 0.4f), s.right, kUp, 3.4f, 1.9f, 0.1f);
		b.use(kPlantFoot);
	}
}
// A way in: steps, a pair of doors, a roof over them.
void plantDoor(Builder &b, const WallSide &s, float a, float foot)
{
	b.tint = kPaleConcrete;
	b.plaque(s.at(a, foot + 0.9f, 0.4f), s.right, kUp, 9.0f, 1.8f, 2.4f, 0.1f);
	b.tint = kGreenFrame;
	b.plaque(s.at(a, foot + 5.0f, 0.2f), s.right, kUp, 7.4f, 7.2f, 0.9f, 0.1f);
	b.tint = kTealPane;
	for (float d : { -1.65f, 1.65f })
		b.plaque(s.at(a + d, foot + 4.9f, 1.1f), s.right, kUp, 2.8f, 6.0f, 0.06f);
	lit(b, s.at(a, foot + 4.9f, 1.18f), s.right, kUp, 6.0f, 5.8f);
	b.tint = kPink;
	b.plaque(s.at(a, foot + 9.4f, 0.2f), s.right, kUp, 10.4f, 1.0f, 4.6f, 0.15f);
}
// Hoods that draw in air: a slanting back, louvres before the mouth; way: where it opens, in y.
void intake(Builder &b, float x, float y, float z, float way)
{
	b.tint = { 0.44f, 0.42f, 0.39f, 0.55f, 0.3f, Sheet, 0.0f, 0.0f, 0.0f, 0.0f, 0.7f };
	const float w = 4.8f, back = y - way * 11.0f;
	block(b, { rectAt(x - w - 0.3f, x + w + 0.3f, std::min(y, back), std::max(y, back), z - 0.1f), rectAt(x - w - 0.3f, x + w + 0.3f, std::min(y, back), std::max(y, back), z + 0.7f) });
	b.block({ { { x - w, y, z + 0.6f }, { x + w, y, z + 0.6f }, { x + w, y, z + 9.6f }, { x - w, y, z + 9.6f } }, { { x - w * 0.8f, back, z + 0.6f }, { x + w * 0.8f, back, z + 0.6f }, { x + w * 0.8f, back, z + 1.6f }, { x - w * 0.8f, back, z + 1.6f } } });
	const V3 right = way > 0.0f ? kOnLeft : kFore;
	b.tint = kWhiteTin;
	b.plaque({ x, y, z + 5.1f }, right, kUp, w * 2.0f + 0.5f, 9.4f, 0.6f, 0.15f);
	b.louvre({ x, y + way * 0.6f, z + 5.1f }, right, kUp, w * 1.7f, 7.8f, 5, 0.5f);
}
// The lattice mast with its lamps, which stand where the old ones did.
void lampMast(Builder &b, float x, float y, float z, float top)
{
	b.tint = kPaleConcrete;
	for (float i : { -8.4f, 8.4f })
		for (float j : { -8.4f, 8.4f })
			b.box(x + i - 1.2f, x + i + 1.2f, y + j - 1.2f, y + j + 1.2f, z - 0.2f, z + 1.4f, 0.15f);
	b.tint = kZinc;
	const float zs[6] = { z + 0.6f, z + 17.0f, z + 30.0f, z + 43.0f, z + 57.0f, top - 3.0f };
	auto ring = [&](float at) { const float h = along(8.5f, 2.0f, (at - z) / (top - 3.0f - z)); return rectAt(x - h, x + h, y - h, y + h, at); };
	for (int i = 0; i < 5; ++i)
		lattice(b, ring(zs[i]), ring(zs[i + 1]), 1, i == 0 ? 0.75f : 0.6f, i == 0 ? 0.42f : 0.3f, true);
	b.tint = kDarkSteel;
	b.box(x - 2.8f, x + 2.8f, y - 2.8f, y + 2.8f, top - 3.2f, top - 2.5f, 0.15f);
	b.tint = kWhitePole;
	strut(b, { x, y, top - 2.6f }, { x, y, top }, 0.35f, 6);
	for (float d : { -1.0f, 1.0f })
	{
		b.tint = { 0.62f, 0.62f, 0.58f, 0.5f, 0.0f, Smooth };
		b.turned({ x + d * 3.4f, y, top - 34.0f }, { x + d * 5.0f, y, top - 34.0f }, { { 0.0f, 0.5f }, { 0.4f, 2.2f }, { 1.0f, 2.5f }, { 1.0f, 2.2f }, { 0.6f, 0.0f } }, 10, false);
		warningLamp(b, { x + d * 3.3f, y, top - 20.4f }, 0.9f);
	}
	climb(b, { x, y - 7.6f, z + 0.6f }, { x, y - 2.3f, top - 4.0f }, kFore);
}
// A white tank with a red belt under a shallow dome.
void plantTank(Builder &b, float x, float y, float r, float foot, float top, float azimuth)
{
	const Tint white = { 0.66f, 0.635f, 0.59f, 0.7f, 0.0f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.55f };
	auto shell = [&](float z0, float z1, const Line &p) { b.turned({ x, y, z0 }, { x, y, z1 }, p, 18, false); };
	b.tint = kPlantFoot;
	shell(foot, foot + 2.0f, { { 0.0f, r }, { 0.8f, r }, { 1.0f, r * 0.96f } });
	const float h = top - foot;
	b.tint = white;
	shell(foot + 1.8f, foot + h * 0.52f, { { 0.0f, r * 0.96f }, { 1.0f, r * 0.96f } });
	shell(foot + h * 0.74f, top - 1.4f, { { 0.0f, r * 0.96f }, { 1.0f, r * 0.96f } });
	b.tint = kFadedRed;
	shell(foot + h * 0.52f, foot + h * 0.74f, { { 0.0f, r * 0.965f }, { 1.0f, r * 0.965f } });
	b.tint = kZinc;
	for (float t : { 0.29f, 0.52f, 0.74f })
		shell(foot + h * t - 0.4f, foot + h * t + 0.4f, { { 0.0f, r * 0.96f }, { 0.0f, r * 0.99f }, { 1.0f, r * 0.99f }, { 1.0f, r * 0.96f } });
	b.tint = { 0.52f, 0.55f, 0.53f, 0.5f, 0.1f, Smooth };
	shell(top - 1.6f, top, { { 0.0f, r * 0.96f }, { 0.1f, r }, { 0.8f, r }, { 1.0f, r * 0.95f } });
	b.tint = { 0.70f, 0.70f, 0.68f, 0.5f, 0.0f, Smooth };
	b.turned({ x, y, top - 0.1f }, { x, y, top + r * 0.12f }, { { 0.0f, r * 0.95f }, { 0.55f, r * 0.62f }, { 1.0f, r * 0.2f } }, 18);
	b.tint = kGreyCase;
	b.turned({ x, y, top + r * 0.08f }, { x, y, top + r * 0.12f + 1.6f }, { { 0.0f, r * 0.34f }, { 0.7f, r * 0.34f }, { 0.75f, r * 0.42f }, { 1.0f, r * 0.12f } }, 12);
	const V3 out = { std::cos(azimuth), std::sin(azimuth), 0.0f }, c = { x, y, 0.0f };
	climb(b, c + out * (r + 0.5f) + kUp * (foot + 0.4f), c + out * (r + 0.5f) + kUp * (top + 2.0f), cross(kUp, out));
	Ring round;
	for (int i = 0; i <= 12; ++i)
	{
		const float a = azimuth + 0.12f + 6.04f * static_cast<float>(i) / 12.0f;
		round.push_back({ x + r * 0.93f * std::cos(a), y + r * 0.93f * std::sin(a), top - 0.1f });
	}
	handrail(b, round, 3.2f, 99.0f, kZinc, 0.16f);
}
// Where a pipe goes into a wall: a rusty plate, a dark ring. way: out of the wall.
void sleeve(Builder &b, V3 at, V3 way, float r)
{
	const V3 right = cross(kUp, way);
	b.tint = { 0.40f, 0.35f, 0.30f, 0.7f, 0.2f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.8f };
	b.plaque(at, right, kUp, r * 3.0f, r * 3.0f, 0.7f, 0.15f);
	b.tint = kIron;
	b.turned(at + way * 0.5f, at + way * 1.6f, { { 0.0f, r * 1.3f }, { 1.0f, r * 1.22f }, { 1.0f, r } }, 10, false);
}
// A rusty ribbed pipe near the ground, on saddles.
void ribbedPipe(Builder &b, V3 from, V3 to, float r, float ground)
{
	const V3 d = to - from, w = unit(d);
	const float l = length(d);
	b.tint = kRibbed;
	strut(b, from, to, r, 8);
	b.tint = kRibs;
	const int n = static_cast<int>(l / 4.0f);
	repeat(b, d * (1.0f / static_cast<float>(n)), n);
	const V3 c = from + d * (0.5f / static_cast<float>(n));
	b.turned(c - w * 0.8f, c + w * 0.8f, { { 0.0f, r * 1.01f }, { 0.5f, r * 1.15f }, { 1.0f, r * 1.01f } }, 8, false);
	const int feet = std::max(static_cast<int>(l / 18.0f), 1);
	repeat(b, d * (1.0f / static_cast<float>(feet)), feet);
	b.tint = kPlantFoot;
	const V3 m = from + d * (0.5f / static_cast<float>(feet)), over = cross(kUp, w);
	b.plaque({ m.x - w.x * 0.9f, m.y - w.y * 0.9f, (ground + from.z - r * 0.3f) * 0.5f }, over, kUp, r * 1.9f, from.z - r * 0.3f - ground, 1.8f, 0.15f);
	b.use(b.tint);
}
// A mark that warns of rays, on a wall at that point.
void raysMark(Builder &b, V3 at, V3 out, float r)
{
	const V3 right = cross(kUp, out);
	auto disc = [&](float q) { Line l; for (P2 p : around(0.0f, 0.0f, q, 16)) l.push_back(p); return l; };
	b.tint = kShellMark;
	b.plaque(at - out * 1.2f, right, kUp, disc(r), 1.5f);
	b.tint = kShellTop;
	b.plaque(at + out * 0.3f, right, kUp, disc(r * 0.88f), 0.12f);
	b.tint = kShellMark;
	for (int i = 0; i < 3; ++i)
	{
		const float a = 1.5707963f + 1.0471976f + 2.0943951f * static_cast<float>(i);
		Line fan;
		for (float t : { -0.5f, 0.5f })
			fan.push_back({ r * 0.22f * std::cos(a + t), r * 0.22f * std::sin(a + t) });
		for (float t : { 0.5f, 0.17f, -0.17f, -0.5f })
			fan.push_back({ r * 0.72f * std::cos(a + t), r * 0.72f * std::sin(a + t) });
		b.plaque(at + out * 0.42f, right, kUp, fan, 0.12f);
	}
	b.plaque(at + out * 0.42f, right, kUp, disc(r * 0.14f), 0.12f);
}
void plantOffices(Builder &b)
{
	begin(b);
	b.gives(0.0f, -20.0f, 26.0f);
	b.gives(4.0f, 80.0f, 22.0f);
	const float foot = -1.3f, top = 35.3f, z = top - kSunk;
	offices(b, { -40.0f, 37.4f, -47.4f, 8.3f, foot, top, 3, 0u });
	offices(b, { -29.8f, 26.6f, 26.6f, 102.5f, foot, top, 3, 0u });
	offices(b, { 11.9f, 51.4f, -110.3f, -57.0f, foot, top, 3, 0u, 0x24u });
	offices(b, { 10.6f, 49.8f, 32.1f, 73.8f, foot, 49.0f, 5, 1u << Back, 0x48u });
	offices(b, { -55.5f, -34.7f, 70.6f, 99.8f, foot, 20.3f, 2, 0u });
	plantDoor(b, sideOf(Front, 12.2f, 48.2f, 33.7f, 72.2f), 19.2f, foot);
	plantDoor(b, sideOf(Front, -28.2f, 25.0f, 28.2f, 100.9f), 13.0f, foot);
	plantDoor(b, sideOf(Front, 13.5f, 49.8f, -108.7f, -58.6f), 12.6f, foot);
	plantDoor(b, sideOf(Front, -38.4f, 35.8f, -45.8f, 6.7f), 26.4f, foot);
	plantDoor(b, sideOf(Front, -53.9f, -36.3f, 72.2f, 98.2f), 13.0f, foot);
	lampMast(b, -15.9f, 43.4f, z, 114.0f);
	plantTank(b, -31.7f, -69.0f, 17.4f, foot, 41.4f, 3.9f);
	plantTank(b, 10.2f, 20.4f, 8.0f, foot, 38.4f, 0.4f);
	ribbedPipe(b, { 39.4f, -58.4f, 8.0f }, { 39.4f, 34.0f, 8.0f }, 5.4f, foot);
	ribbedPipe(b, { -21.8f, 6.6f, 8.6f }, { -21.8f, 28.4f, 8.6f }, 3.6f, foot);
	ribbedPipe(b, { -44.4f, -56.4f, 9.6f }, { -44.4f, 72.4f, 9.6f }, 3.6f, foot);
	sleeve(b, { 39.4f, -58.6f, 8.0f }, kLeft, 5.4f);
	sleeve(b, { 39.4f, 33.7f, 8.0f }, kRight, 5.4f);
	sleeve(b, { -21.8f, 6.7f, 8.6f }, kLeft, 3.6f);
	sleeve(b, { -21.8f, 28.2f, 8.6f }, kRight, 3.6f);
	sleeve(b, { -44.4f, 72.2f, 9.6f }, kRight, 3.6f);
	// On the roofs.
	for (float x : { 34.2f, 20.0f })
		intake(b, x, 68.6f, 49.0f - kSunk, 1.0f);
	rooflight(b, 6.0f, -19.6f, z, 13.0f, 26.0f, 4.0f);
	fans(b, { -12.0f, -40.0f, z }, kFore, 3, 6.4f, 4.0f, kGreyCase);
	duct(b, { -30.0f, -4.0f, z }, { -30.0f, -30.0f, z }, 4.0f, 2.8f);
	fans(b, { 22.0f, -4.0f, z }, kLeft * -1.0f, 2, 6.0f, 4.0f, kGreyCase);
	fans(b, { -18.0f, 88.0f, z }, kFore, 3, 6.4f, 4.0f, kGreyCase);
	rooflight(b, -13.0f, 73.0f, z, 14.0f, 14.0f, 3.4f);
	duct(b, { 4.0f, 80.0f, z }, { 18.0f, 80.0f, z }, 4.0f, 2.8f);
	fans(b, { 24.0f, -72.0f, z }, kFore, 3, 6.0f, 4.0f, kGreyCase);
	duct(b, { 28.0f, -80.0f, z }, { 28.0f, -98.0f, z }, 4.0f, 2.8f);
	parapeted(b, rect(34.0f, 43.0f, -101.0f, -90.0f), z - 0.1f, z + 8.0f, kPlantWall, kPlantRoof, kPink, 0.8f, 0.8f);
	fans(b, { 16.0f, 38.0f, 47.5f }, kFore, 2, 6.0f, 4.0f, kGreyCase);
	aerial(b, { 40.0f, 40.0f, 47.5f }, 9.4f);
	fans(b, { -51.0f, 78.0f, 18.8f }, kFore, 2, 5.4f, 3.4f, kGreyCase);
	// Their men.
	teamBand(b, rect(-40.0f, 37.4f, -47.4f, 8.3f), 31.9f, 2.4f, 0.7f);
	flagOfTheirs(b, { 44.2f, 51.8f, 48.8f });
	coils(b, ringOf(rect(-38.6f, 36.0f, -46.0f, 6.9f), top), 3.6f);
	coils(b, ringOf(rect(13.3f, 48.0f, -106.0f, -58.4f), top), 3.6f);
	coils(b, { { -28.4f, 28.0f, top }, { -28.4f, 94.0f, top }, { 25.0f, 94.0f, top }, { 25.0f, 75.6f, top } }, 3.6f);
	sandbags(b, { 54.6f, -48.0f, 0.0f }, { 54.6f, -26.0f, 0.0f }, 3, 1.5f);
	sandbags(b, { 53.6f, 40.0f, 0.0f }, { 53.6f, 48.0f, 0.0f }, 3, 1.5f);
	sandbags(b, { 53.6f, 57.0f, 0.0f }, { 53.6f, 68.0f, 0.0f }, 3, 1.5f);
	sandbags(b, { 38.0f, 80.0f, 0.0f }, { 38.0f, 95.0f, 0.0f }, 3, 1.5f);
	sandbags(b, { -52.6f, -40.0f, 0.0f }, { -52.6f, -14.0f, 0.0f }, 3, 1.5f);
	nailed(b, sideOf(Front, 12.2f, 48.2f, 33.7f, 72.2f), grid({ 6.4f, 32.1f }, { 8.9f, 24.9f }), 8.6f, 5.0f);
	nailed(b, sideOf(Left, -28.2f, 25.0f, 28.2f, 100.9f), grid({ 6.6f, 33.2f }, { 9.5f, 26.9f }), 8.6f, 5.4f);
	nailed(b, sideOf(Front, 13.5f, 49.8f, -108.7f, -58.6f), grid({ 18.8f, 43.8f }, { 9.5f, 18.2f }), 8.6f, 5.4f);
	nailed(b, sideOf(Back, -38.4f, 35.8f, -45.8f, 6.7f), grid({ 6.4f, 32.0f }, { 18.2f }), 8.6f, 5.4f);
}
void plantOffice(Builder &b)
{
	begin(b);
	b.gives(10.0f, -10.0f, 22.0f);
	const float foot = 0.7f, top = 35.3f, z = top - kSunk;
	offices(b, { -38.1f, 38.0f, -39.8f, 16.3f, foot, top, 3, 0u });
	offices(b, { -27.6f, -1.3f, 13.0f, 39.9f, foot, 25.3f, 2, 1u << Right });
	plantDoor(b, sideOf(Front, -36.5f, 36.4f, -38.2f, 14.7f), 26.4f, foot);
	plantDoor(b, sideOf(Front, -26.0f, -2.9f, 14.6f, 38.3f), 11.8f, foot);
	lampMast(b, -16.9f, -0.9f, z, 112.7f);
	for (float x : { 29.9f, 11.5f })
		intake(b, x, -34.0f, z, -1.0f);
	rooflight(b, 16.0f, -8.0f, z, 22.0f, 13.0f, 4.0f);
	fans(b, { -28.0f, -32.0f, z }, kFore, 3, 6.4f, 4.0f, kGreyCase);
	duct(b, { 2.0f, 9.0f, z }, { 28.0f, 9.0f, z }, 4.0f, 2.8f);
	aerial(b, { -33.0f, -14.0f, z }, 12.0f);
	fans(b, { -20.0f, 25.0f, 23.8f }, kFore, 2, 5.6f, 3.6f, kGreyCase);
	teamBand(b, rect(-38.1f, 38.0f, -39.8f, 16.3f), 31.9f, 2.4f, 0.7f);
	flagOfTheirs(b, { -5.2f, 36.0f, 26.1f });
	coils(b, ringOf(rect(-35.6f, 36.4f, -36.4f, 14.9f), top), 3.6f);
	coils(b, { { -26.2f, 18.0f, 25.3f }, { -26.2f, 38.5f, 25.3f }, { -8.0f, 38.5f, 25.3f } }, 3.6f);
	sandbags(b, { 11.0f, 32.0f, 0.7f }, { 11.0f, 20.0f, 0.7f }, 3, 1.5f);
	sandbags(b, { -24.0f, 44.4f, 0.7f }, { -8.0f, 44.4f, 0.7f }, 3, 1.5f);
	sandbags(b, { -42.2f, -34.0f, 0.7f }, { -42.2f, -14.0f, 0.7f }, 3, 1.5f);
	sandbags(b, { 0.0f, -44.0f, 0.7f }, { 24.0f, -44.0f, 0.7f }, 3, 1.5f);
	nailed(b, sideOf(Front, -36.5f, 36.4f, -38.2f, 14.7f), grid({ 6.6f, 46.2f }, { 11.0f, 27.0f }), 8.6f, 5.0f);
	nailed(b, sideOf(Right, -36.5f, 36.4f, -38.2f, 14.7f), grid({ 18.2f, 54.7f }, { 11.0f, 19.0f }), 8.0f, 5.0f);
	nailed(b, sideOf(Left, -26.0f, -2.9f, 14.6f, 38.3f), grid({ 5.8f }, { 10.8f, 17.8f }), 7.6f, 5.0f);
}
// A cooling tower on its hall. The hall's plan, the tower's middle; alongX: its lamps are at the ends in x.
void coolingTower(Builder &b, float x0, float x1, float y0, float y1, float x, float y, float foot, bool alongX)
{
	const Line plan = rect(x0, x1, y0, y1);
	const float top = 11.7f;
	b.tint = kPlantFoot;
	skinOf(b, { flat(plan, foot), flat(plan, top - 2.0f) }, false, false);
	b.tint = kPink;
	skinOf(b, { flat(plan, top - 2.2f), flat(grown(plan, 0.5f), top - 1.9f), flat(grown(plan, 0.5f), top - 0.2f), flat(grown(plan, 0.3f), top), flat(grown(plan, -3.8f), top), flat(grown(plan, -4.0f), top - 1.0f) }, false, false);
	b.tint = { 0.235f, 0.235f, 0.195f, 0.95f, 0.0f, Earth, 0.34f, 0.35f, 0.32f, 0.6f };
	++b.shape;
	b.face(flat(grown(plan, -4.0f), top - 1.0f));
	b.tint = kPink; // the ring its legs stand on
	b.turned({ x, y, top - 1.0f }, { x, y, top + 0.6f }, { { 0.0f, 47.2f }, { 0.7f, 47.2f }, { 1.0f, 46.8f }, { 1.0f, 41.6f }, { 0.4f, 41.2f } }, 28, false);
	b.tint = kBore;
	b.turned({ x, y, top - 1.0f }, { x, y, 19.0f }, { { 0.0f, 37.6f }, { 1.0f, 36.0f } }, 20, false);
	b.tint = kShellLow; // legs in a zigzag, air goes in between them
	const std::vector<Stamp> one = { { b.part } };
	const int legs = 22;
	for (int i = 0; i < legs; ++i)
		for (float d : { -0.5f, 0.5f })
		{
			const float a0 = 6.2831853f * static_cast<float>(i) / static_cast<float>(legs), a1 = a0 + 6.2831853f * d / static_cast<float>(legs);
			strut(b, { x + 40.8f * std::cos(a0), y + 40.8f * std::sin(a0), top + 0.2f }, { x + 38.8f * std::cos(a1), y + 38.8f * std::sin(a1), 18.4f }, 0.9f, 3);
		}
	auto radius = [](float z) {
		static const float zs[9] = { 17.8f, 25.0f, 40.0f, 55.0f, 70.0f, 84.0f, 91.0f, 106.0f, 111.2f }, rs[9] = { 39.4f, 36.4f, 32.0f, 29.3f, 27.6f, 26.6f, 26.2f, 25.2f, 25.0f };
		int i = 0;
		while (i < 7 && z > zs[i + 1])
			++i;
		return along(rs[i], rs[i + 1], (z - zs[i]) / (zs[i + 1] - zs[i]));
	};
	auto shell = [&](std::initializer_list<float> at) {
		const float z0 = *at.begin(), z1 = *(at.end() - 1);
		Line p;
		for (float z : at)
			p.push_back({ (z - z0) / (z1 - z0), radius(z) });
		b.turned({ x, y, z0 }, { x, y, z1 }, p, 28, false);
	};
	b.tint = kShellLow;
	shell({ 17.8f, 25.0f, 40.0f });
	b.tint = kShellMid;
	shell({ 40.0f, 55.0f, 70.0f });
	b.tint = kShellTop;
	shell({ 70.0f, 84.0f });
	shell({ 91.0f, 106.0f, 111.2f });
	b.tint = kShellMark;
	shell({ 84.0f, 91.0f });
	b.tint = kShellMid; // the lip and what is seen inside
	b.turned({ x, y, 108.4f }, { x, y, 111.4f }, { { 0.0f, 25.1f }, { 0.2f, 26.1f }, { 0.85f, 26.1f }, { 1.0f, 25.7f }, { 1.0f, 23.2f } }, 28, false);
	b.tint = { 0.10f, 0.095f, 0.08f, 0.95f, 0.0f, Concrete };
	b.turned({ x, y, 88.0f }, { x, y, 111.4f }, { { 1.0f, 23.2f }, { 0.0f, 24.0f } }, 28, false);
	b.tint = kBore;
	Ring disc;
	for (P2 p : around(x, y, 24.2f, 20))
		disc.push_back({ p.x, p.y, 88.4f });
	++b.shape;
	b.face(disc);
	b.tint = kShellLow; // ribs down the shell
	for (int i = 0; i < 14; ++i)
	{
		const float a = 6.2831853f * static_cast<float>(i) / 14.0f;
		const V3 out = { std::cos(a), std::sin(a), 0.0f }, over = cross(kUp, out) * 0.6f, c = { x, y, 0.0f };
		static const float zs[6] = { 19.0f, 25.0f, 40.0f, 55.0f, 84.0f, 108.6f };
		static const Tint tones[5] = { kShellLow, kShellLow, kShellMid, kShellTop, kShellTop };
		for (int k = 0; k < 5; ++k)
		{
			const V3 p = c + out * (radius(zs[k]) - 0.3f) + kUp * zs[k], q = c + out * (radius(zs[k + 1]) - 0.3f) + kUp * zs[k + 1];
			b.tint = tones[k];
			++b.shape;
			quad(b, { p + over, q + over, q + out, p + out });
			quad(b, { p + out, q + out, q - over, p - over });
		}
	}
	// Lamps, marks, ladders with a landing, doors of the hall.
	for (float side : { -1.0f, 1.0f })
	{
		const V3 way = alongX ? V3{ side, 0.0f, 0.0f } : V3{ 0.0f, side, 0.0f }, c = { x, y, 0.0f };
		for (float z : { 86.8f, 105.8f })
		{
			b.tint = kIron;
			b.plaque(c + way * (radius(z) - 0.2f) + kUp * (z - 1.4f), cross(kUp, way), kUp, 1.8f, 0.5f, 2.2f, 0.1f);
			warningLamp(b, c + way * (radius(z) + 1.2f) + kUp * z, 0.9f);
		}
		const V3 m = unit(V3{ 0.8f * side, 0.6f * side, 0.0f });
		raysMark(b, c + m * (radius(88.0f) + 1.2f) + kUp * 88.0f, m, 7.4f);
		if (side < 0.0f)
			continue;
		const V3 l = unit(V3{ 0.93f, -0.37f, 0.0f });
		const float zs[4] = { 12.4f, 25.0f, 55.0f, 108.0f };
		for (int i = 0; i < 3; ++i)
			climb(b, c + l * (radius(std::max(zs[i], 18.0f)) + (i == 0 ? 2.4f : 1.5f)) + kUp * zs[i], c + l * (radius(zs[i + 1]) + 1.5f) + kUp * zs[i + 1], cross(kUp, l));
		b.tint = kZinc;
		b.plaque(c + l * (radius(55.0f) - 0.4f) + kUp * 55.0f, cross(kUp, l), kUp, 7.0f, 0.5f, 5.0f, 0.1f);
		const V3 o = c + l * (radius(55.0f) + 4.4f) + kUp * 55.2f, t = cross(kUp, l) * 3.3f;
		handrail(b, { o - t - l * 4.0f, o - t, o + t, o + t - l * 4.0f }, 3.6f, 5.0f, kZinc, 0.17f);
	}
	b.stamps = one;
	for (Facing f : { Front, Left, Back, Right })
	{
		const WallSide s = sideOf(f, x0, x1, y0, y1);
		b.tint = kBore;
		const Spots slits = { { 7.0f, foot + 8.0f }, { 17.0f, foot + 8.0f }, { s.width - 22.0f, foot + 8.0f }, { s.width - 32.0f, foot + 8.0f } };
		put(b, s, slits);
		b.plaque(s.at(slits[0].x, slits[0].y), s.right, kUp, 6.4f, 2.4f, 0.1f);
		b.tint = kGreyCase;
		b.plaque(s.at(slits[0].x, slits[0].y - 1.6f), s.right, kUp, 7.2f, 0.5f, 0.5f);
		const Spots doors = { { s.width - 8.0f, foot + 4.2f }, { s.width * 0.34f, foot + 4.2f } };
		put(b, s, doors);
		b.tint = kGreyCase;
		b.plaque(s.at(doors[0].x, doors[0].y), s.right, kUp, 7.4f, 8.4f, 0.5f, 0.12f);
		b.tint = { 0.13f, 0.155f, 0.17f, 0.6f, 0.2f, Sheet };
		b.plaque(s.at(doors[0].x, doors[0].y - 0.3f, 0.4f), s.right, kUp, 6.0f, 7.4f, 0.2f);
		b.use(kGreyCase);
		b.louvre(s.at(s.width * 0.48f, foot + 5.0f, 0.1f), s.right, kUp, 6.4f, 5.6f, 4, 0.4f);
		if (f == Front || f == Back)
			floodlight(b, s.at(s.width * 0.41f, top, -2.0f), 5.0f, s.out());
	}
}
// The lattice bridge with cables between two towers, from one point to another at its lower corner; wide: to its other side.
void cableBridge(Builder &b, V3 from, V3 to, V3 wide, float high, int bays)
{
	const V3 up = kUp * high, d = to - from;
	b.tint = kDarkSteel;
	lattice(b, { from, from + wide, from + wide + up, from + up }, { to, to + wide, to + wide + up, to + up }, bays, 0.62f, 0.3f);
	b.tint = kZinc;
	repeat(b, d * (1.0f / static_cast<float>(bays)), bays + 1);
	for (float s : { 0.0f, 1.0f })
		strut(b, from + wide * s, from + wide * s + up, 0.6f);
	strut(b, from + up, from + up + wide, 0.55f);
	b.use(kYellowLine);
	for (int i = 0; i < bays; ++i)
	{
		auto at = [&](int k, float s) { return from + d * (static_cast<float>(k) / static_cast<float>(bays)) + wide * (s + 0.12f * std::sin(static_cast<float>(k) * 1.7f)) + up * (0.45f + 0.18f * std::cos(static_cast<float>(k) * 2.3f)); };
		for (float s : { 0.35f, 0.62f })
			strut(b, at(i, s), at(i + 1, s), 0.32f, 3);
	}
	const V3 m = from + d * 0.5f + wide * 0.5f;
	b.tint = kGrille; // planks to walk on
	const V3 a = unit(cross(kUp, d)) * 1.9f, h = d * 0.5f;
	++b.shape;
	quad(b, { m - h - a, m + h - a, m + h + a, m - h + a });
	quad(b, { m - h + a - kUp * 0.3f, m + h + a - kUp * 0.3f, m + h - a - kUp * 0.3f, m - h - a - kUp * 0.3f });
}
void steelPipe(Builder &b, V3 from, V3 to, float r)
{
	b.tint = { 0.50f, 0.56f, 0.62f, 0.28f, 0.7f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.12f };
	strut(b, from, to, r, 12);
	const V3 w = unit(to - from), t = w * 0.4f;
	b.tint = kZinc; // its flanges
	repeat(b, (to - from) * 0.125f, 9);
	b.turned(from - t, from + t, { { 0.0f, r }, { 0.0f, r * 1.12f }, { 1.0f, r * 1.12f }, { 1.0f, r } }, 12, false);
	b.use(kZinc);
	sleeve(b, from + w * 0.6f, w, r);
	sleeve(b, to - w * 0.6f, w * -1.0f, r);
}
void towersB(Builder &b)
{
	begin(b);
	b.gives(6.0f, 96.0f, 26.0f);
	b.gives(-6.0f, -98.0f, 20.0f);
	coolingTower(b, -54.3f, 54.8f, 39.7f, 146.7f, 1.6f, 93.9f, -1.3f, true);
	coolingTower(b, -54.3f, 54.8f, -147.4f, -40.9f, 1.5f, -92.6f, -1.3f, true);
	cableBridge(b, { -9.0f, 68.0f, 47.0f }, { -9.0f, -67.0f, 47.0f }, { 13.0f, 0.0f, 0.0f }, 13.4f, 12);
	steelPipe(b, { 7.6f, 62.6f, 39.5f }, { 7.6f, -61.4f, 39.5f }, 4.0f);
	ribbedPipe(b, { 25.0f, 39.0f, 4.6f }, { 25.0f, -40.0f, 4.6f }, 3.9f, -1.3f);
	sleeve(b, { 25.0f, 39.7f, 4.8f }, kRight, 3.9f);
	sleeve(b, { 25.0f, -40.9f, 4.8f }, kLeft, 3.9f);
	ribbedPipe(b, { -38.9f, 39.0f, 6.0f }, { -38.9f, 12.0f, 6.0f }, 2.5f, -1.3f);
	ribbedPipe(b, { -38.9f, -7.0f, 6.0f }, { -38.9f, -40.0f, 6.0f }, 2.5f, -1.3f);
	for (float y : { 39.7f, -7.0f })
		sleeve(b, { -38.9f, y, 6.0f }, kRight, 2.5f);
	for (float y : { 12.0f, -40.9f })
		sleeve(b, { -38.9f, y, 6.0f }, kLeft, 2.5f);
	offices(b, { -47.0f, -17.0f, -8.5f, 13.5f, -1.3f, 20.3f, 2, 0u });
	fans(b, { -40.0f, -1.0f, 18.8f }, kFore, 2, 5.4f, 3.4f, kGreyCase);
	plantTank(b, 39.4f, 31.0f, 8.0f, -1.3f, 38.4f, 0.3f);
}
void towersD(Builder &b)
{
	begin(b);
	b.gives(104.0f, 12.0f, 26.0f);
	b.gives(-92.0f, 2.0f, 20.0f);
	coolingTower(b, 46.0f, 152.5f, -45.9f, 61.7f, 102.0f, 7.0f, -0.1f, false);
	coolingTower(b, -142.0f, -35.2f, -45.9f, 61.7f, -88.4f, 6.6f, -0.1f, false);
	cableBridge(b, { 75.4f, 5.2f, 47.0f }, { -62.0f, 5.2f, 47.0f }, { 0.0f, 12.4f, 0.0f }, 13.4f, 12);
	steelPipe(b, { 70.6f, -1.2f, 39.5f }, { -57.0f, -1.2f, 39.5f }, 4.2f);
	ribbedPipe(b, { 45.4f, 5.6f, 7.0f }, { 11.4f, 5.6f, 7.0f }, 2.5f, -0.1f);
	ribbedPipe(b, { -7.2f, 5.6f, 7.0f }, { -34.6f, 5.6f, 7.0f }, 2.5f, -0.1f);
	for (float x : { 46.0f, -7.2f })
		sleeve(b, { x, 5.6f, 6.6f }, kFore * -1.0f, 2.5f);
	for (float x : { 11.4f, -35.2f })
		sleeve(b, { x, 5.6f, 6.6f }, kFore, 2.5f);
	offices(b, { -8.8f, 13.0f, -16.8f, 12.7f, -0.1f, 20.3f, 2, 0u });
	fans(b, { -4.0f, -11.0f, 18.8f }, kFore, 2, 5.4f, 3.4f, kGreyCase);
	plantTank(b, 40.8f, -54.7f, 13.0f, -0.1f, 44.0f, 5.2f);
}
// A reactor in its round shield, with a crown of cables and a fan on its cover.
void reactorShield(Builder &b, float x, float y)
{
	const float r = 33.9f, foot = 0.9f;
	auto shell = [&](float z0, float z1, const Line &p, int sides = 32) { b.turned({ x, y, z0 }, { x, y, z1 }, p, sides, false); };
	b.tint = kShellLow;
	shell(foot, 14.0f, { { 0.0f, r - 0.2f }, { 0.12f, r - 0.2f }, { 0.14f, r - 1.0f }, { 1.0f, r - 1.0f } });
	b.tint = kShellMid;
	shell(14.0f, 23.0f, { { 0.0f, r - 1.0f }, { 1.0f, r - 1.0f } });
	b.tint = kShellMark;
	shell(23.0f, 26.4f, { { 0.0f, r - 1.0f }, { 1.0f, r - 1.0f } });
	b.tint = kShellTop;
	shell(26.4f, 32.4f, { { 0.0f, r - 1.0f }, { 1.0f, r - 1.0f } });
	b.tint = kShellMid; // the crown, a gutter with pipes, the cover in two steps
	shell(31.6f, 34.2f, { { 0.0f, r - 1.0f }, { 0.2f, r }, { 0.8f, r }, { 1.0f, r - 0.5f }, { 1.0f, r - 3.6f }, { 0.55f, r - 3.8f } });
	b.tint = { 0.27f, 0.27f, 0.22f, 0.93f, 0.0f, Concrete };
	shell(33.0f, 33.1f, { { 0.0f, r - 3.7f }, { 1.0f, r - 7.6f } });
	b.tint = kZinc;
	shell(33.2f, 34.2f, { { 0.0f, r - 5.0f }, { 0.5f, r - 4.5f }, { 1.0f, r - 5.0f }, { 1.0f, r - 5.6f }, { 0.4f, r - 6.0f } });
	b.tint = { 0.64f, 0.59f, 0.44f, 0.9f, 0.0f, Concrete };
	b.turned({ x, y, 33.0f }, { x, y, 36.0f }, { { 0.0f, r - 7.4f }, { 0.45f, r - 7.4f }, { 0.6f, r - 8.2f }, { 0.85f, 13.0f }, { 1.0f, 3.0f } }, 32);
	b.tint = kShellMid; // slabs that can be lifted off
	for (int i = 0; i < 12; ++i)
	{
		const float a = 0.5235988f * static_cast<float>(i) + 0.2f;
		const V3 out = { std::cos(a), std::sin(a), 0.0f }, over = cross(kUp, out);
		if (std::fabs(std::sin(a) - 0.75f) < 0.4f)
			continue;
		b.plaque(V3{ x, y, 35.1f } + out * 19.0f, over, unit(out * -1.0f + kUp * 0.06f), { { -3.6f, -3.4f }, { 3.6f, -3.4f }, { 2.6f, 3.4f }, { -2.6f, 3.4f } }, 0.5f, 0.12f);
	}
	const float fy = y + 11.6f; // the fan
	b.tint = kGreyCase;
	b.turned({ x - 1.0f, fy, 34.0f }, { x - 1.0f, fy, 36.6f }, { { 0.0f, 9.8f }, { 0.7f, 9.8f }, { 0.8f, 9.4f }, { 0.8f, 8.4f }, { 0.4f, 8.3f } }, 20, false);
	b.tint = kBore;
	Ring disc;
	for (P2 p : around(x - 1.0f, fy, 8.5f, 14))
		disc.push_back({ p.x, p.y, 35.3f });
	++b.shape;
	b.face(disc);
	b.tint = kSteel;
	++b.shape;
	for (int i = 0; i < 8; ++i)
	{
		const float a = 0.7853982f * static_cast<float>(i);
		auto p = [&](float t, float k, float z) { return V3{ x - 1.0f + k * std::cos(a + t), fy + k * std::sin(a + t), z }; };
		b.face({ p(-0.2f, 1.6f, 35.5f), p(-0.28f, 8.1f, 35.4f), p(0.2f, 8.1f, 36.0f), p(0.3f, 1.6f, 35.9f) });
	}
	b.turned({ x - 1.0f, fy, 35.3f }, { x - 1.0f, fy, 36.1f }, { { 0.0f, 1.9f }, { 0.7f, 1.9f }, { 1.0f, 1.0f } }, 10);
	b.tint = kShellMid; // buttresses that hold its cables
	for (int i = 0; i < 16; ++i)
	{
		const float a = 0.3926991f * static_cast<float>(i) + 0.196f;
		const V3 out = { std::cos(a), std::sin(a), 0.0f };
		b.plaque(V3{ x, y, 17.4f } + out * (r - 1.6f), cross(kUp, out), kUp, 2.6f, 29.4f, 1.5f, 0.12f);
	}
	for (float a : { 0.589f, 2.553f, 3.731f, 5.694f })
	{
		const V3 out = { std::cos(a), std::sin(a), 0.0f };
		raysMark(b, V3{ x, y, 21.4f } + out * (r - 0.2f), out, 4.6f);
	}
	const V3 out = unit(V3{ 0.707f, 0.707f, 0.0f }), c = { x, y, 0.0f };
	const V3 d = unit(V3{ 0.0f, 1.0f, 0.0f });
	for (float s : { 1.0f, -1.0f })
	{
		climb(b, c + out * (s * (r + 0.7f)) + kUp * foot, c + out * (s * (r + 0.7f)) + kUp * 36.0f, cross(kUp, out));
		const V3 o = c + d * (s * (r - 1.2f)), right = cross(kUp, d * s); // a lock for people
		b.tint = kPlantFoot;
		b.plaque(o + kUp * (foot + 4.6f), right, kUp, 9.6f, 9.2f, 1.1f, 0.2f);
		b.tint = kCabinet;
		b.plaque(o + d * (s * 1.0f) + kUp * (foot + 3.9f), right, kUp, 6.4f, 7.4f, 0.2f, 0.1f);
		b.tint = kYellowLine;
		b.plaque(o + d * (s * 1.05f) + kUp * (foot + 8.4f), right, kUp, 6.4f, 0.7f, 0.2f);
	}
}
void reactors(Builder &b)
{
	begin(b);
	b.gives(40.0f, 4.0f, 18.0f);
	b.gives(-32.0f, -6.0f, 14.0f);
	reactorShield(b, 41.3f, -0.4f);
	reactorShield(b, -29.8f, -0.4f);
	cableBridge(b, { 58.0f, -34.0f, 17.8f }, { -41.8f, -34.0f, 17.8f }, { 0.0f, 11.6f, 0.0f }, 12.4f, 9);
	b.tint = kZinc;
	for (float x : { 41.3f, 5.8f, -29.8f })
	{
		strut(b, { x, -33.6f, 0.9f }, { x, -33.6f, 18.0f }, 0.8f, 6);
		b.tint = kPlantFoot;
		b.box(x - 1.8f, x + 1.8f, -34.6f, -31.8f, 0.9f, 2.4f, 0.2f);
		b.tint = kZinc;
	}
	offices(b, { -75.1f, -56.0f, -13.0f, 16.2f, 0.9f, 20.3f, 2, 1u << Front });
	fans(b, { -71.0f, -7.0f, 18.8f }, kLeft, 2, 5.0f, 3.4f, kGreyCase);
}

// ---- The secret laboratory ----

const Tint kLabGlass = { 0.20f, 0.45f, 0.53f, 0.12f, 0.1f }, kLabWhite = { 0.64f, 0.63f, 0.60f, 0.8f, 0.0f, Plaster }, kLabMetal = { 0.255f, 0.31f, 0.385f, 0.4f, 0.3f, Smooth },
	kLabRust = { 0.36f, 0.17f, 0.11f, 0.8f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f }, kLabGround = { 0.40f, 0.41f, 0.375f, 0.94f, 0.0f, Concrete };

// What follows is drawn with its x that way (degrees from x towards y), its middle at that point.
void faced(Builder &b, float azimuth, V3 at)
{
	const float a = azimuth * 0.0174533f, c = std::round(std::cos(a) * 1e5f) * 1e-5f, s = std::round(std::sin(a) * 1e5f) * 1e-5f;
	b.ax = { c, s, 0.0f };
	b.ay = { -s, c, 0.0f };
	b.az = kUp;
	b.origin = at;
}
// A flat strip between two points on a face that looks out that way.
void strip(Builder &b, V3 p, V3 q, V3 out, float w, float off = 0.1f)
{
	const V3 over = unit(cross(out, q - p)) * (w * 0.5f), up = out * off;
	++b.shape;
	quad(b, { p + over + up, p - over + up, q - over + up, q + over + up });
}
// A wall of glass: rows and columns of panes between white bars; mask: which are lit.
void curtain(Builder &b, const WallSide &s, float a0, float a1, float z0, float z1, int rows, int cols, uint32_t mask)
{
	const V3 mid = s.at((a0 + a1) * 0.5f, (z0 + z1) * 0.5f), out = s.out();
	b.tint = kLabGlass;
	++b.shape;
	quad(b, { s.at(a0, z0, 0.05f), s.at(a1, z0, 0.05f), s.at(a1, z1, 0.05f), s.at(a0, z1, 0.05f) });
	const float w = (a1 - a0) / static_cast<float>(cols), h = (z1 - z0) / static_cast<float>(rows);
	b.tint = kBlackFrame;
	repeat(b, s.right * w, cols - 1);
	if (cols > 1)
		strip(b, s.at(a0 + w, z0), s.at(a0 + w, z1), out, 0.3f, 0.14f);
	b.tint = kLabWhite;
	repeat(b, kUp * h, rows + 1);
	b.plaque({ mid.x, mid.y, z0 }, s.right, kUp, a1 - a0, 0.55f, 0.4f);
	std::vector<float> across, up;
	for (int i = 0; i < cols; ++i)
		across.push_back(a0 + w * (static_cast<float>(i) + 0.5f));
	for (int i = 0; i < rows; ++i)
		up.push_back(z0 + h * (static_cast<float>(i) + 0.5f));
	put(b, s, grid(across, up), mask);
	if (!b.stamps.empty())
		lit(b, s.at(across[0], up[0], 0.09f), s.right, kUp, w - 0.3f, h - 0.55f);
	b.use(kLabWhite);
}
// A roof that rises in a bow from its eaves (at out) to its crest (at in), glazed between ribs, coffers under its edge.
void bowedRoof(Builder &b, float in, float out, float half, float under, float eave, float top, int panes)
{
	const int n = 5;
	auto at = [&](float t) { return P2{ along(out, in, t), eave + (top - eave) * std::sin(t * 1.5707963f) }; };
	Line side = { { in, under }, { out, under } };
	for (int i = 0; i <= n; ++i)
		side.push_back(at(static_cast<float>(i) / static_cast<float>(n)));
	b.tint = kLabWhite;
	b.slab(side, -half, half);
	b.tint = kLabRust; // a gutter all round
	b.box(out - 0.5f, out + 0.35f, -half - 0.3f, half + 0.3f, eave - 0.3f, eave + 0.45f, 0.1f);
	const float w = (half * 2.0f - 1.2f) / static_cast<float>(panes);
	static const Tint sky[3] = { { 0.42f, 0.545f, 0.49f, 0.12f, 0.1f }, { 0.235f, 0.35f, 0.305f, 0.12f, 0.1f }, { 0.135f, 0.215f, 0.185f, 0.12f, 0.1f } }; // the sky in its panes, each a little darker
	for (int k = 0; k < panes; ++k)
	{
		const float y0 = -half + 0.9f + w * static_cast<float>(panes - 1 - k), y1 = y0 + w - 0.6f;
		b.tint = sky[k % 3];
		++b.shape;
		for (int i = 0; i < n; ++i)
		{
			const float t0 = 0.05f + 0.92f * static_cast<float>(i) / static_cast<float>(n), t1 = 0.05f + 0.92f * static_cast<float>(i + 1) / static_cast<float>(n);
			const P2 p = at(t0), q = at(t1);
			b.face({ { p.x, y0, p.y + 0.22f }, { p.x, y1, p.y + 0.22f }, { q.x, y1, q.y + 0.22f }, { q.x, y0, q.y + 0.22f } });
		}
	}
	b.tint = kLabWhite;
	const float mid = (under + eave) * 0.5f, h = (eave - under) * 0.42f;
	const int along1 = std::max(static_cast<int>(half * 2.0f / 5.4f), 2), along2 = std::max(static_cast<int>((out - in) / 5.4f), 2);
	auto coffer = [&](V3 c, V3 right, float cw) {
		const V3 o = unit(cross(right, kUp)), r = right * (cw * 0.44f), u = kUp * h;
		b.block({ { c - r - u, c + r - u, c + r + u, c - r + u }, { c + o * 0.9f - r * 0.1f - u * 0.1f, c + o * 0.9f + r * 0.1f - u * 0.1f, c + o * 0.9f + r * 0.1f + u * 0.1f, c + o * 0.9f - r * 0.1f + u * 0.1f } }, false, true);
	};
	const float w1 = half * 2.0f / static_cast<float>(along1), w2 = (out - in) / static_cast<float>(along2);
	repeat(b, kLeft * w1, along1);
	coffer({ out - 0.1f, -half + w1 * 0.5f, mid }, kOnFront, w1);
	repeat(b, kFore * w2, along2);
	coffer({ in + w2 * 0.5f, half - 0.1f, mid }, kOnLeft, w2);
	coffer({ in + w2 * 0.5f, -half + 0.1f, mid }, kFore, w2);
	b.use(kLabWhite);
}
// One of the four halls round it.
void labHall(Builder &b, float azimuth, V3 at, float in, float out, float half, uint32_t mask)
{
	faced(b, azimuth, at);
	const float x1 = out - 2.4f, y = half - 2.4f;
	b.tint = kBore;
	b.box(in - 2.0f, x1 - 0.3f, -y + 0.3f, y - 0.3f, 2.0f, 13.0f);
	const WallSide sides[3] = { sideOf(Front, in, x1, -y, y), sideOf(Left, in, x1, -y, y), sideOf(Right, in, x1, -y, y) };
	for (int i = 0; i < 3; ++i)
	{
		const WallSide &s = sides[i];
		curtain(b, s, 0.0f, s.width, 2.6f, 11.4f, 3, std::max(static_cast<int>(s.width / 3.4f), 3), mask >> i);
		b.tint = kLabWhite;
		const int posts = s.width > 20.0f ? 3 : 2;
		repeat(b, s.right * (s.width / static_cast<float>(posts - 1)), posts);
		b.plaque(s.at(0.0f, 7.4f), s.right, kUp, 1.3f, 11.0f, 1.0f, 0.15f);
		b.use(kDarkSteel);
		repeat(b, s.right * (s.width / static_cast<float>(posts - 1)), posts);
		for (float z : { 5.5f, 11.4f })
			b.plaque(s.at(0.0f, z, 0.9f), s.right, kUp, 2.2f, 0.7f, 0.5f, 0.12f);
		b.use(kLabWhite);
	}
	bowedRoof(b, in, out, half, 12.8f, 16.0f, 20.6f, 3);
}
// The storey between them and the towers: dark slits all round, a roof of blue metal with sloping edges.
void labStorey(Builder &b, float azimuth, V3 at, float in, float out, float half, uint32_t mask)
{
	faced(b, azimuth, at);
	const Line plan = rect(in, out, -half, half);
	b.tint = kLabWhite;
	b.loft({ flat(plan, 14.0f), flat(plan, 24.4f) }, false, false);
	b.tint = kLabMetal;
	b.loft({ flat(plan, 24.2f), flat(grown(plan, 0.6f), 24.4f), flat(grown(plan, 0.6f), 24.9f), flat(grown(plan, -2.6f), 28.0f) }, false, true);
	b.tint = { 0.40f, 0.45f, 0.51f, 0.2f, 0.2f }; // panes in it
	repeat(b, kLeft * ((half * 2.0f - 7.0f) / 3.0f), 4);
	b.plate(rect(out - 5.4f, out - 3.2f, -half + 2.7f, -half + 5.8f), 28.0f, 28.3f, 0.06f);
	b.use(kLabMetal);
	for (Facing f : { Front, Left, Right })
	{
		const WallSide s = sideOf(f, in, out, -half, half);
		const int n = static_cast<int>(s.width / 4.1f);
		std::vector<float> across;
		for (int i = 0; i < n; ++i)
			across.push_back(s.width * (static_cast<float>(i) + 0.5f) / static_cast<float>(n));
		glaze(b, s, grid(across, { 19.8f }), { 2.2f, 6.0f, 0, 2, kBlackFrame, { 0.10f, 0.095f, 0.09f, 0.2f }, 0.0f }, mask >> f);
	}
}
// A tower of glass on a shaft: its foot cut back, a gap under its top storeys, the bow of its roof.
void labTower(Builder &b, float azimuth, V3 at, float in, float out, uint32_t mask)
{
	faced(b, azimuth, at);
	const float half = 9.65f, waist = in + 9.6f;
	b.tint = kLabWhite; // the shafts with their rusty joints
	b.box(in + 1.0f, in + 13.0f, -4.8f, 4.8f, 26.0f, 38.0f);
	b.box(in - 3.4f, in + 0.4f, -5.5f, 5.5f, 24.0f, 64.6f, 0.1f);
	b.box(in + 1.0f, out - 3.0f, -5.0f, 5.0f, 58.0f, 61.0f);
	b.tint = kPlantFoot;
	b.box(in - 3.9f, in + 0.4f, -6.0f, 6.0f, 64.4f, 65.6f, 0.2f);
	b.tint = kLabRust;
	for (float y : { -4.6f, -1.2f, 1.2f, 4.6f })
		strip(b, { in - 3.4f, y, 26.0f }, { in - 3.4f, y, 64.4f }, kFore * -1.0f, 0.6f, 0.07f);
	for (float s : { -1.0f, 1.0f })
	{
		strip(b, { in - 3.0f, s * 5.5f, 26.0f }, { in - 3.0f, s * 5.5f, 64.4f }, kLeft * s, 0.6f, 0.07f);
		for (float x : { 2.0f, 7.0f, 12.0f })
			strip(b, { in + x, s * 4.8f, 28.0f }, { in + x, s * 4.8f, 37.6f }, kLeft * s, 0.6f, 0.07f);
	}
	for (float y : { -3.6f, 0.0f, 3.6f })
		strip(b, { in + 13.0f, y, 28.0f }, { in + 13.0f, y, 37.6f }, kFore, 0.6f, 0.07f);
	b.tint = kLabGlass;
	b.slab({ { in, 36.8f }, { waist, 36.8f }, { out, 47.0f }, { out, 58.6f }, { in, 58.6f } }, -half, half);
	b.slab({ { in, 60.8f }, { out, 60.8f }, { out, 63.8f }, { in, 66.6f } }, -half, half);
	auto reach = [&](float z) { return z < 47.0f ? along(waist, out, (z - 36.8f) / 10.2f) : out; };
	b.tint = kLabWhite; // floors
	const float storey = 5.45f;
	for (float z : { 36.8f, 36.8f + storey, 36.8f + storey * 2.0f, 36.8f + storey * 3.0f, 58.6f, 61.0f })
		b.box(in - 0.3f, reach(z) + 0.4f, -half - 0.4f, half + 0.4f, z - 0.4f, z + 0.4f);
	b.tint = kDarkSteel; // brackets at the corners
	for (float z : { 42.2f, 47.7f, 53.1f, 58.4f, 61.2f })
		for (float s : { -1.0f, 1.0f })
			b.box(reach(z) - 1.0f, reach(z) + 0.8f, s * half - 0.8f, s * half + 0.8f, z - 0.9f, z + 0.2f);
	b.tint = kBlackFrame; // the bars between the panes
	const int cols = 6;
	const float w = half * 2.0f / static_cast<float>(cols), d = (out - in) / 5.0f;
	for (int i = 1; i < cols; ++i)
	{
		const float y = -half + w * static_cast<float>(i);
		strip(b, { out, y, 47.0f }, { out, y, 58.4f }, kFore, 0.26f, 0.08f);
		strip(b, { out, y, 61.0f }, { out, y, 63.6f }, kFore, 0.26f, 0.08f);
		strip(b, { waist, y, 36.8f }, { out, y, 47.0f }, unit(V3{ 10.2f, 0.0f, waist - out }), 0.26f, 0.08f);
	}
	for (float s : { -1.0f, 1.0f })
		for (int i = 1; i < 5; ++i)
		{
			const float x = in + d * static_cast<float>(i), z = x > waist ? 36.8f + 10.2f * (x - waist) / (out - waist) : 36.8f;
			strip(b, { x, s * half, z }, { x, s * half, 58.4f }, kLeft * s, 0.26f, 0.08f);
			strip(b, { x, s * half, 61.0f }, { x, s * half, 63.8f }, kLeft * s, 0.26f, 0.08f);
		}
	// By night.
	const WallSide faces[3] = { sideOf(Front, in, out, -half, half), sideOf(Left, in, out, -half, half), sideOf(Right, in, out, -half, half) };
	for (int i = 0; i < 3; ++i)
	{
		const WallSide &s = faces[i];
		const float pw = i == 0 ? w : d;
		std::vector<float> across;
		for (int k = 0; k < (i == 0 ? cols : 5); ++k)
			across.push_back(pw * (static_cast<float>(k) + 0.5f));
		const Spots spots = grid(across, { 50.45f, 55.8f });
		put(b, s, spots, mask >> (i * 2));
		if (!b.stamps.empty())
			lit(b, s.at(spots[0].x, spots[0].y, 0.1f), s.right, kUp, pw - 0.4f, storey - 1.0f);
	}
	b.use(kLabWhite);
	bowedRoof(b, in + 3.4f, out + 0.5f, half + 0.4f, 63.4f, 64.2f, 68.0f, 3);
	b.tint = kTeam;
	b.box(in - 0.3f, in + 3.5f, -half - 0.2f, half + 0.2f, 66.4f, 68.4f, 0.2f);
	nailed(b, faces[0], grid({ w * 1.0f, w * 4.5f }, { 50.4f }), 4.6f, 4.0f);
	nailed(b, faces[1], grid({ d * 1.5f, d * 3.5f }, { 55.8f }), 4.2f, 4.0f);
	nailed(b, faces[2], grid({ d * 2.5f }, { 50.4f, 55.8f }), 4.2f, 4.0f);
	coils(b, { { in + 1.0f, -half - 0.6f, 60.6f }, { out + 0.8f, -half - 0.6f, 60.6f }, { out + 0.8f, half + 0.6f, 60.6f }, { in + 1.0f, half + 0.6f, 60.6f } }, 3.0f);
}
void laboratory(Builder &b)
{
	begin(b);
	b.gives(28.0f, 14.0f, 22.0f);
	b.gives(6.0f, 24.0f, 16.0f);
	b.gives(-24.0f, -20.0f, 14.0f);
	// The ground it stands on.
	b.tint = kLabGround;
	b.plate({ { 40.3f, 23.0f }, { 29.5f, 23.0f }, { 24.0f, 28.4f }, { 22.8f, 40.6f }, { 20.0f, 42.7f }, { -10.0f, 42.7f }, { -16.0f, 37.0f }, { -36.0f, 37.0f }, { -40.3f, 33.6f }, { -40.3f, -33.4f }, { -36.0f, -36.6f }, { -16.0f, -36.6f }, { -10.0f, -42.3f }, { 20.0f, -42.3f }, { 22.8f, -40.2f }, { 24.0f, -28.0f }, { 29.5f, -22.6f }, { 40.3f, -22.6f } }, 0.0f, 2.0f, 0.3f);
	// Its heart, louvred terraces in the corners between the halls.
	b.tint = kPlantFoot;
	b.box(-8.4f, 23.4f, -20.0f, 20.4f, 1.8f, 15.4f, 0.3f);
	b.box(-28.0f, -8.0f, -10.4f, 11.6f, 1.8f, 15.4f);
	for (float s : { -1.0f, 1.0f })
	{
		b.tint = kLabGround;
		b.box(23.0f, 29.4f, std::min(s * 19.0f, s * 25.6f), std::max(s * 19.0f, s * 25.6f), 1.8f, 7.0f, 0.3f);
		b.box(22.8f, 26.4f, std::min(s * 19.0f, s * 22.8f), std::max(s * 19.0f, s * 22.8f), 1.8f, 11.6f, 0.3f);
		b.box(-15.4f, -8.0f, std::min(s * 11.0f, s * 23.4f), std::max(s * 11.0f, s * 23.4f), 1.8f, 7.6f, 0.3f);
		b.box(-12.0f, -8.0f, std::min(s * 11.0f, s * 19.8f), std::max(s * 11.0f, s * 19.8f), 1.8f, 12.0f, 0.3f);
		b.louvre({ -15.4f, s * 17.4f, 4.6f }, kOnBack, kUp, 10.6f, 3.8f, 4, 0.3f);
		b.louvre({ -12.0f, s * 15.6f, 9.8f }, kOnBack, kUp, 7.4f, 3.2f, 3, 0.3f);
		b.louvre({ 29.4f, s * 22.4f, 4.4f }, kOnFront, kUp, 5.4f, 3.6f, 4, 0.3f);
	}
	labHall(b, 0.0f, { 0.0f, 0.5f, 0.0f }, 22.8f, 40.2f, 19.7f, 0x2d6b4d9u);
	labHall(b, 90.0f, { 7.3f, 0.0f, 0.0f }, 20.4f, 42.2f, 15.1f, 0x1b5a6d3u);
	labHall(b, -90.0f, { 7.3f, 0.0f, 0.0f }, 19.7f, 42.0f, 15.1f, 0x35a9b56u);
	labHall(b, 180.0f, { 0.0f, 0.5f, 0.0f }, 26.0f, 39.6f, 11.5f, 0x2cb5a6du);
	labStorey(b, 90.0f, { 7.9f, 0.0f, 0.0f }, 6.0f, 32.6f, 10.6f, 0xb6du);
	labStorey(b, -90.0f, { 7.9f, 0.0f, 0.0f }, 6.0f, 32.0f, 10.6f, 0x5b6u);
	labStorey(b, 180.0f, { 0.0f, 0.3f, 0.0f }, 2.0f, 23.6f, 10.6f, 0xdb5u);
	// The high hall before the towers.
	faced(b, 0.0f, { 0.0f, 0.45f, 0.0f });
	b.tint = kLabWhite;
	b.box(6.0f, 29.2f, -10.4f, 10.4f, 14.6f, 23.0f);
	for (Facing f : { Front, Left, Right })
	{
		const WallSide s = sideOf(f, 6.0f, 29.2f, -10.4f, 10.4f);
		const Spots at = f == Front ? grid({ 3.0f, 7.9f, 12.9f, 17.8f }, { 19.8f }) : f == Left ? grid({ 3.0f }, { 19.8f }) : grid({ 20.2f }, { 19.8f });
		glaze(b, s, at, { 2.6f, 3.6f, 0, 1, kBlackFrame, { 0.10f, 0.095f, 0.09f, 0.2f }, 0.4f }, 0xbu);
	}
	bowedRoof(b, 6.4f, 31.3f, 11.85f, 22.6f, 25.0f, 30.4f, 3);
	b.tint = kTeam;
	b.box(4.4f, 7.2f, -11.4f, 10.8f, 28.4f, 31.8f, 0.2f);
	labTower(b, 90.0f, { 8.15f, 0.0f, 0.0f }, 14.4f, 32.4f, 0x2d6b4du);
	labTower(b, -90.0f, { 8.15f, 0.0f, 0.0f }, 13.6f, 31.4f, 0x1b5a6du);
	labTower(b, 180.0f, { 0.0f, 0.2f, 0.0f }, 11.0f, 28.4f, 0x35a9b5u);
	// The lift shaft they are joined to, with bridges on four floors and two aerials.
	b.on("BODY");
	b.tint = kLabWhite;
	b.box(7.4f, 10.4f, -2.0f, 1.4f, 15.0f, 39.0f, 0.1f);
	b.box(4.9f, 11.6f, -4.3f, 3.7f, 37.0f, 66.4f, 0.1f);
	b.tint = kPlantFoot;
	b.box(4.4f, 12.2f, -4.8f, 4.2f, 66.2f, 67.4f, 0.2f);
	b.tint = kLabRust;
	for (float y : { -4.0f, 3.4f })
		strip(b, { 11.6f, y, 37.4f }, { 11.6f, y, 66.0f }, kFore, 0.6f, 0.07f);
	b.tint = kLabWhite;
	b.box(11.4f, 13.0f, -2.6f, 2.0f, 36.2f, 62.4f, 0.2f);
	const WallSide lift = { { 13.0f, -2.6f, 0.0f }, kOnFront, 4.6f };
	glaze(b, lift, grid({ 2.3f }, { 38.8f, 44.1f, 49.4f, 54.7f, 60.0f }), { 2.8f, 3.2f, 0, 1, kBlackFrame, { 0.10f, 0.095f, 0.09f, 0.2f }, 0.0f }, 0x2du);
	const Tint slit = { 0.10f, 0.095f, 0.09f, 0.2f };
	for (float z : { 39.4f, 45.4f, 51.4f, 57.4f })
	{
		b.tint = kLabWhite;
		b.box(6.6f, 9.2f, 3.6f, 11.6f, z, z + 3.6f);
		b.box(6.6f, 9.2f, -11.0f, -4.2f, z, z + 3.6f);
		b.box(-8.0f, 5.0f, -1.4f, 1.0f, z, z + 3.6f);
		b.tint = kPlantFoot;
		b.box(6.2f, 9.6f, -11.0f, 11.6f, z + 3.6f, z + 4.1f);
		b.box(-8.0f, 5.0f, -1.8f, 1.4f, z + 3.6f, z + 4.1f);
		b.tint = slit;
		for (float y : { 5.6f, 9.4f, -6.2f, -9.4f })
			for (float s : { -1.0f, 1.0f })
				b.plaque({ 7.9f + s * 1.3f, y, z + 1.9f }, s > 0.0f ? kOnFront : kOnBack, kUp, 1.9f, 2.1f, 0.1f);
	}
	b.tint = kZinc;
	b.box(6.6f, 10.2f, -2.4f, 1.6f, 67.2f, 68.6f, 0.3f);
	b.turned({ 8.6f, -0.9f, 68.4f }, { 8.6f, -0.9f, 103.6f }, { { 0.0f, 0.62f }, { 0.36f, 0.5f }, { 0.37f, 0.34f }, { 0.7f, 0.28f }, { 0.71f, 0.18f }, { 1.0f, 0.08f } }, 6, false);
	b.turned({ 7.6f, 0.8f, 68.4f }, { 7.6f, 0.8f, 92.6f }, { { 0.0f, 0.5f }, { 0.4f, 0.4f }, { 0.41f, 0.25f }, { 1.0f, 0.08f } }, 6, false);
	b.tint = kIron;
	for (float z : { 74.0f, 80.0f, 86.0f })
		strut(b, { 8.6f, -0.9f, z }, { 7.6f, 0.8f, z }, 0.14f);
	warningLamp(b, { 8.6f, -0.9f, 93.2f }, 0.6f);
	// Two bunkers behind it, their hatches in its colour.
	for (float s : { -1.0f, 1.0f })
	{
		const float m = s < 0.0f ? 0.4f : 0.0f;
		auto cell = [&](float x0, float x1, float ya, float yb, float z) {
			const float y0 = std::min(s * ya, s * yb) + m, y1 = std::max(s * ya, s * yb) + m;
			b.tint = kPlantFoot;
			b.box(x0, x1, y0, y1, 1.8f, z, 0.4f);
			for (Facing f : { Back, s > 0.0f ? Left : Right })
			{
				const WallSide w = sideOf(f, x0, x1, y0, y1);
				b.louvre(w.at(w.width * 0.3f, z - 3.2f), w.right, kUp, 2.6f, 1.6f, 3, 0.3f);
				b.louvre(w.at(w.width * 0.7f, z - 3.2f), w.right, kUp, 2.6f, 1.6f, 3, 0.3f);
			}
		};
		cell(-28.4f, -17.2f, 19.4f, 33.4f, 9.4f);
		cell(-32.4f, -20.8f, 17.2f, 27.8f, 10.6f);
		b.tint = kTeam;
		b.box(-27.4f, -24.0f, std::min(s * 18.9f, s * 26.9f) + m, std::max(s * 18.9f, s * 26.9f) + m, 10.4f, 12.0f, 0.25f);
	}
	for (float s : { -1.0f, 1.0f })
	{
		floodlight(b, { -37.6f, s * 30.0f, 2.0f }, 7.0f, { 1.0f, -s * 0.4f, 0.0f });
		floodlight(b, { 25.6f, s * 26.4f, 2.0f }, 7.0f, { -1.0f, -s * 0.6f, 0.0f });
	}
	// Their men.
	for (float s : { -1.0f, 1.0f })
	{
		sandbags(b, { -0.4f, s * 25.6f, 28.0f }, { 15.6f, s * 25.6f, 28.0f }, 3, 1.4f);
		sandbags(b, { 0.0f, s * 33.4f, 18.6f }, { 16.0f, s * 33.4f, 18.6f }, 3, 1.4f);
		coils(b, { { -9.0f, s * 41.4f, 2.0f }, { 23.0f, s * 41.4f, 2.0f }, { 23.4f, s * 24.4f, 2.0f } }, 3.6f);
	}
	sandbags(b, { 39.6f, -15.0f, 2.0f }, { 39.6f, 15.0f, 2.0f }, 3, 1.4f);
	sandbags(b, { -25.0f, -9.0f, 18.6f }, { -25.0f, 9.0f, 18.6f }, 2, 1.4f);
	coils(b, { { -39.4f, -13.0f, 2.0f }, { -39.4f, 13.0f, 2.0f }, { -17.0f, 13.6f, 2.0f } }, 3.6f);
	{
		const ByMen men(b);
		const Aside aside(b);
		b.on("FLAGPOLE", "FLAGPOLE");
		b.tint = kWhiteTin;
		b.turned({ 6.0f, -1.5f, 66.8f }, { 6.0f, -1.5f, 96.5f }, { { 0.0f, 0.6f }, { 0.08f, 0.6f }, { 0.085f, 0.36f }, { 0.985f, 0.3f }, { 0.985f, 0.5f }, { 1.0f, 0.2f } }, 6);
		static const char *const joint[3] = { "HOUSECOLOR02", "HOUSECOLOR03", "HOUSECOLOR04" };
		const V3 foot[4] = { { 6.0f, -1.6f, 85.4f }, { 3.0f, -6.6f, 85.2f }, { 2.2f, -11.2f, 84.4f }, { 3.8f, -15.6f, 83.0f } };
		for (int i = 0; i < 3; ++i)
		{
			b.on(joint[i], std::string(joint[i]) + "|FLAGPOLE");
			b.tint = kTeam;
			auto ring = [&](V3 p) { const V3 t = { 0.1f, 0.0f, 0.0f }; return Ring{ p + t, p - t, p - t + kUp * 9.0f, p + t + kUp * 9.0f }; };
			b.block({ ring(foot[i]), ring(foot[i + 1]) });
		}
	}
}

// ---- The toxin repository ----

const Tint kSiloCream = { 0.60f, 0.535f, 0.40f, 0.75f, 0.0f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.65f }, kSiloGrey = { 0.36f, 0.345f, 0.30f, 0.8f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.55f }, kSiloRust = { 0.40f, 0.235f, 0.12f, 0.85f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.9f }, kSiloFoot = { 0.36f, 0.375f, 0.34f, 0.93f, 0.0f, Concrete },
	kPipeColumn = { 0.52f, 0.45f, 0.38f, 0.85f, 0.0f, Concrete }, kBeltBlue = { 0.20f, 0.285f, 0.37f, 0.6f, 0.2f, Sheet, 0.0f, 0.0f, 0.0f, 0.0f, 0.35f }, kWhiteBrick = { 0.70f, 0.69f, 0.70f, 0.88f, 0.0f, Brick, 0.54f, 0.53f, 0.54f }, kToxRoof = { 0.27f, 0.29f, 0.26f, 0.95f, 0.0f, Ground }, kToxCap = { 0.435f, 0.355f, 0.24f, 0.85f, 0.0f, Smooth },
	kPiling = { 0.47f, 0.385f, 0.165f, 0.75f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.6f };

// A silo of plates: a concrete foot, a rusty lap, grey and cream belts of riveted sheet up to its top.
void plateSilo(Builder &b, float x, float y, float r, float foot, float top)
{
	auto shell = [&](float z0, float z1, float r0, float r1, Tint t) { b.tint = t; b.turned({ x, y, z0 }, { x, y, z1 }, { { 0.0f, r0 }, { 1.0f, r1 } }, 16, false); };
	const float h = top - foot;
	shell(0.0f, foot, r * 0.93f, r * 0.93f, kSiloFoot);
	b.tint = kToxCap;
	const std::vector<Stamp> was = b.stamps;
	for (int i = 0; i < 6; ++i)
	{
		const float a = 1.0471976f * static_cast<float>(i) + 0.3f;
		const V3 out = { std::cos(a), std::sin(a), 0.0f };
		b.plaque(V3{ x, y, foot * 0.5f } + out * (r * 0.9f), cross(kUp, out), kUp, 1.2f, foot, r * 0.1f, 0.1f);
	}
	shell(foot, foot + h * 0.13f, r, r, kSiloRust);
	shell(foot + h * 0.13f, foot + h * 0.44f, r, r, kSiloGrey);
	shell(foot + h * 0.44f, foot + h * 0.56f, r, r, kSiloCream);
	shell(foot + h * 0.56f, foot + h * 0.82f, r, r, kSiloGrey);
	shell(foot + h * 0.82f, top, r, r, kSiloCream);
	b.tint = kSiloCream;
	for (float t : { 0.0f, 0.44f, 0.56f, 0.82f, 1.0f })
	{
		const float z = foot + h * t;
		b.turned({ x, y, z - 0.35f }, { x, y, z + 0.35f }, { { 0.0f, r }, { 0.0f, r * 1.03f }, { 1.0f, r * 1.03f }, { 1.0f, r } }, 16, false);
	}
	b.stamps = was;
}
// A column of rings, round or pointed at its head.
void ringColumn(Builder &b, float x, float y, float r, float foot, float h, bool pointed)
{
	b.tint = kPipeColumn;
	strut(b, { x, y, foot }, { x, y, h }, r, 10);
	if (pointed)
		b.turned({ x, y, h }, { x, y, h + 4.4f }, { { 0.0f, r }, { 0.2f, r * 0.9f }, { 0.85f, r * 0.25f }, { 1.0f, r * 0.2f } }, 10);
	else
		b.turned({ x, y, h }, { x, y, h + 1.6f }, { { 0.0f, r }, { 0.6f, r * 0.82f }, { 1.0f, r * 0.35f } }, 10);
	const int n = static_cast<int>((h - foot) / 5.8f);
	repeat(b, kUp * ((h - foot) / static_cast<float>(n)), n + 1);
	b.tint = { 0.37f, 0.31f, 0.26f, 0.85f, 0.0f, Concrete };
	b.turned({ x, y, foot - 0.35f }, { x, y, foot + 0.35f }, { { 0.0f, r }, { 0.5f, r * 1.1f }, { 1.0f, r } }, 10, false);
	b.use(kPipeColumn);
}
// A closed conveyor from one point to another, ribs round it, a pitched lid.
void belt(Builder &b, V3 from, V3 to, float w, float h)
{
	const V3 d = unit(to - from), s = std::fabs(d.z) > 0.95f ? kFore : unit(cross(kUp, d)), n = cross(d, s);
	auto ring = [&](V3 p, float g) { return Ring{ p - s * (w * g) - n * (h * g), p + s * (w * g) - n * (h * g), p + s * (w * g) + n * (h * 0.7f * g), p + n * (h * 1.05f * g), p - s * (w * g) + n * (h * 0.7f * g) }; };
	b.tint = kBeltBlue;
	b.block({ ring(from, 1.0f), ring(to, 1.0f) });
	const int count = std::max(static_cast<int>(length(to - from) / 5.0f), 1);
	repeat(b, (to - from) * (1.0f / static_cast<float>(count)), count + 1);
	b.tint = { 0.145f, 0.20f, 0.265f, 0.6f, 0.3f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f };
	b.block({ ring(from - d * 0.3f, 1.08f), ring(from + d * 0.3f, 1.08f) });
	b.use(kBeltBlue);
}
// Valves and pipes in a frame of yellow bars, seen from the side it looks to.
void valveRack(Builder &b, V3 at, V3 right, float w, float h)
{
	const V3 out = unit(cross(right, kUp));
	b.tint = kYellowLine;
	for (float t : { -0.5f, -0.17f, 0.17f, 0.5f })
		strut(b, at + right * (w * t), at + right * (w * t) + kUp * h, 0.35f);
	for (float z : { 0.45f, 1.0f })
		strut(b, at - right * (w * 0.5f) + kUp * (h * z), at + right * (w * 0.5f) + kUp * (h * z), 0.35f);
	const Tint pipes[3] = { kSteel, kLabRust, kDarkSteel };
	for (int i = 0; i < 3; ++i)
	{
		b.tint = pipes[i];
		const V3 o = at + out * 1.2f + kUp * (h * (0.52f + 0.17f * static_cast<float>(i)));
		strut(b, o - right * (w * 0.52f), o + right * (w * 0.52f), 0.75f - 0.12f * static_cast<float>(i), 6);
		for (float t : { -0.3f, 0.06f, 0.36f })
		{
			const V3 c = o + right * (w * (t + 0.05f * static_cast<float>(i)));
			b.turned(c - right * 0.5f, c + right * 0.5f, { { 0.0f, 1.2f }, { 1.0f, 1.2f } }, 8);
			strut(b, c, c + out * 1.6f, 0.2f);
			b.turned(c + out * 1.5f, c + out * 1.8f, { { 0.0f, 0.9f }, { 1.0f, 0.9f } }, 8);
		}
	}
}
// A white drum with rings, its lid marked. axis: the way it lies.
void toxinDrum(Builder &b, V3 at, V3 axis, float r, float l, Tint skin)
{
	b.tint = skin;
	b.turned(at, at + axis * l, { { 0.0f, r }, { 0.3f, r }, { 0.34f, r * 1.08f }, { 0.38f, r }, { 0.96f, r }, { 1.0f, r * 0.9f } }, 8);
}
void toxinWorks(Builder &b)
{
	begin(b);
	b.gives(16.0f, -20.0f, 18.0f);
	b.gives(-14.0f, -2.0f, 18.0f);
	const float dock = 5.1f;
	// The yard: earth on concrete, a dock of steel piles, a ramp up to it beside a pit.
	const Tint yard = { 0.32f, 0.325f, 0.285f, 0.95f, 0.0f, Ground, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f };
	b.tint = yard;
	b.plate({ { 32.0f, 42.4f }, { 1.0f, 42.4f }, { 1.0f, 6.0f }, { -47.0f, 6.0f }, { -47.0f, -23.3f }, { -18.7f, -23.3f }, { -18.7f, -56.7f }, { 32.0f, -56.7f } }, -0.1f, 0.5f, 0.1f);
	b.plate({ { 1.0f, 32.4f }, { -22.0f, 32.4f }, { -22.0f, 42.4f }, { -47.2f, 42.4f }, { -47.2f, 5.6f }, { 1.0f, 5.6f } }, 0.0f, dock, 0.1f);
	b.block({ rectAt(-22.4f, 1.0f, 32.4f, 42.4f, 0.0f), { { -22.4f, 32.4f, dock }, { 1.0f, 32.4f, 0.5f }, { 1.0f, 42.4f, 0.5f }, { -22.4f, 42.4f, dock } } });
	b.tint = kPiling;
	auto piles = [&](V3 from, V3 to, float h0, float h1) {
		const V3 d = to - from, u = unit(d), out = unit(cross(d, kUp));
		const int n = std::max(static_cast<int>(length(d) / 2.6f), 1);
		for (int i = 0; i < n; ++i)
		{
			const float t0 = static_cast<float>(i) / static_cast<float>(n), t1 = static_cast<float>(i + 1) / static_cast<float>(n);
			const V3 p = from + d * t0, q = p + u * (length(d) / static_cast<float>(n) * 0.55f);
			const float h = along(h0, h1, (t0 + t1) * 0.5f);
			b.block({ { p, q, q + out * 0.45f - u * 0.3f, p + out * 0.45f + u * 0.3f }, { p + kUp * h, q + kUp * h, q + out * 0.45f - u * 0.3f + kUp * h, p + out * 0.45f + u * 0.3f + kUp * h } }, false, true);
		}
	};
	piles({ -47.2f, 42.4f, 0.0f }, { -47.2f, 5.6f, 0.0f }, dock - 0.2f, dock - 0.2f);
	piles({ -22.0f, 42.4f, 0.0f }, { -47.2f, 42.4f, 0.0f }, dock - 0.2f, dock - 0.2f);
	piles({ 1.0f, 42.4f, 0.0f }, { -22.0f, 42.4f, 0.0f }, 0.4f, dock - 0.4f);
	piles({ 1.0f, 32.4f, 0.0f }, { -20.0f, 32.4f, 0.0f }, dock - 0.2f, dock - 0.2f);
	piles({ 1.0f, 16.0f, 0.0f }, { 1.0f, 32.4f, 0.0f }, dock - 0.2f, dock - 0.2f);
	b.tint = kYellowLine; // its edge, bays for lorries, arrows
	strip(b, { 0.5f, 16.4f, dock }, { 0.5f, 32.0f, dock }, kUp, 0.7f);
	strip(b, { 0.4f, 31.9f, dock }, { -21.0f, 31.9f, dock }, kUp, 0.7f);
	strip(b, { -46.6f, 6.4f, dock }, { -46.6f, 41.6f, dock }, kUp, 0.8f);
	b.tint = kWhiteLine;
	for (float x : { -3.0f, -10.8f, -16.4f, -24.6f })
		strip(b, { x, 18.4f, dock }, { x, 28.6f, dock }, kUp, 0.9f);
	auto arrow = [&](V3 c, V3 way, V3 up) {
		const V3 over = cross(up, way);
		++b.shape;
		b.face({ c - way * 3.0f - over * 0.9f + up * 0.12f, c + way * 0.4f - over * 0.9f + up * 0.12f, c + way * 0.4f + over * 0.9f + up * 0.12f, c - way * 3.0f + over * 0.9f + up * 0.12f });
		b.face({ c + way * 0.4f - over * 2.2f + up * 0.12f, c + way * 3.6f + up * 0.12f, c + way * 0.4f + over * 2.2f + up * 0.12f });
	};
	const V3 slope = unit(V3{ -23.4f, 0.0f, 4.6f }), over = kUp * -slope.x + kFore * slope.z;
	arrow({ -10.6f, 37.4f, 2.78f }, slope, over);
	arrow({ 9.0f, 12.0f, 0.5f }, unit(V3{ -0.4f, 1.0f, 0.0f }), kUp);
	arrow({ 21.0f, 9.0f, 0.5f }, unit(V3{ -1.0f, 0.2f, 0.0f }), kUp);
	b.tint = kHazard;
	b.box(-18.0f, -17.0f, -55.0f, -25.0f, 0.4f, 0.7f);
	// The lift tower and what stands beside it.
	parapeted(b, rect(-22.2f, 1.0f, -0.5f, 15.8f), 0.0f, 63.1f, kWhiteBrick, kToxRoof, kToxCap, 1.2f, 1.1f);
	parapeted(b, rect(-36.2f, -15.3f, -12.0f, 8.6f), 0.0f, 50.4f, kWhiteBrick, kToxRoof, kToxCap, 1.2f, 1.1f);
	parapeted(b, rect(-28.2f, -20.6f, -17.4f, -12.0f), 0.0f, 9.2f, kWhiteBrick, kToxRoof, kToxCap, 0.8f, 0.7f);
	for (Facing f : { Front, Left, Back, Right })
	{
		const WallSide s = sideOf(f, -22.2f, 1.0f, -0.5f, 15.8f);
		glaze(b, s, grid({ s.width * 0.24f, s.width * 0.5f, s.width * 0.76f }, { 56.0f }), { 2.2f, 3.2f, 1, 1, kGreenFrame, kPane, 0.5f }, 5u);
		b.tint = kToxCap;
		b.plaque(s.at(s.width * 0.5f, 51.6f), s.right, kUp, s.width, 0.7f, 0.4f);
		b.plaque(s.at(s.width * 0.5f, 26.0f), s.right, kUp, s.width, 0.7f, 0.4f);
	}
	glaze(b, sideOf(Front, -22.2f, 1.0f, -0.5f, 15.8f), { { 4.6f, 32.0f }, { 11.6f, 32.0f }, { 4.6f, 19.0f } }, { 2.4f, 3.0f, 1, 1, kGreenFrame, kPane, 0.5f }, 2u);
	const WallSide hut = sideOf(Right, -28.2f, -20.6f, -17.4f, -12.0f);
	b.tint = kCabinet;
	b.plaque(hut.at(3.8f, 4.0f), hut.right, kUp, 3.6f, 6.6f, 0.3f, 0.08f);
	b.tint = kGreyCase;
	b.plaque(hut.at(3.8f, 8.0f), hut.right, kUp, 1.4f, 0.8f, 0.7f, 0.1f);
	lit(b, hut.at(3.8f, 8.0f, 0.75f), hut.right, kUp, 1.2f, 0.6f);
	const WallSide gate = sideOf(Front, -22.2f, 1.0f, -0.5f, 15.8f); // a gate for lorries under it
	b.tint = kToxCap;
	b.plaque(gate.at(8.1f, 6.6f), gate.right, kUp, 11.6f, 13.0f, 0.7f, 0.15f);
	b.tint = kBeltBlue;
	b.plaque(gate.at(8.1f, 6.0f, 0.6f), gate.right, kUp, 9.6f, 11.6f, 0.2f);
	for (P2 p : { P2{ -35.4f, 9.0f }, P2{ -35.4f, -12.2f }, P2{ -15.6f, -12.2f } })
		ringColumn(b, p.x, p.y, 3.8f, 0.4f, 46.0f, true);
	parapeted(b, rect(-10.4f, 3.0f, -51.0f, -27.0f), 0.0f, 51.4f, kWhiteBrick, kToxRoof, kToxCap, 1.2f, 1.1f);
	for (float y : { -25.8f, -34.6f, -43.4f, -52.2f })
		for (float x : { 3.4f, -10.8f })
			ringColumn(b, x, y, 4.0f, 0.4f, 49.0f, false);
	// Silos: two under rusty cones, a pair with a bridge between their heads.
	for (P2 p : { P2{ 20.7f, -11.8f }, P2{ 20.7f, -38.0f } })
	{
		plateSilo(b, p.x, p.y, 12.0f, 7.0f, 30.4f);
		b.tint = kSiloCream;
		b.turned({ p.x, p.y, 30.0f }, { p.x, p.y, 42.4f }, { { 0.0f, 12.4f }, { 0.03f, 12.7f }, { 0.06f, 12.5f }, { 0.95f, 1.9f }, { 1.0f, 1.9f } }, 16);
		b.tint = kSiloRust;
		for (int i = 0; i < 8; ++i)
		{
			const float a = 0.7853982f * static_cast<float>(i) + 0.2f;
			const V3 out = { std::cos(a), std::sin(a), 0.0f }, c = { p.x, p.y, 0.0f };
			strut(b, c + out * 12.4f + kUp * 30.8f, c + out * 2.0f + kUp * 41.8f, 0.3f, 3);
		}
		climb(b, { p.x + 8.8f, p.y + 8.8f, 0.5f }, { p.x + 8.8f, p.y + 8.8f, 31.6f }, unit(V3{ -1.0f, 1.0f, 0.0f }));
		belt(b, { p.x + 0.6f, p.y, 41.6f }, { 8.2f, p.y, 54.6f }, 1.9f, 1.7f);
		belt(b, { 8.6f, p.y, 54.4f }, { -0.4f, p.y, 54.4f }, 1.9f, 1.7f);
	}
	for (P2 p : { P2{ 23.8f, 32.6f }, P2{ 16.8f, 41.0f } })
	{
		plateSilo(b, p.x, p.y, 7.6f, 19.6f, 57.0f);
		b.tint = kSiloCream;
		b.turned({ p.x, p.y, 57.0f }, { p.x, p.y, 58.6f }, { { 0.0f, 7.6f }, { 0.5f, 6.6f }, { 1.0f, 2.0f } }, 16);
	}
	const V3 ridge = unit(V3{ -7.0f, 8.4f, 0.0f }), cross1 = cross(kUp, ridge), heart = { 20.3f, 36.8f, 58.4f };
	b.tint = kGrille;
	b.block({ { heart - ridge * 6.0f - cross1 * 1.5f, heart - ridge * 6.0f + cross1 * 1.5f, heart - ridge * 6.0f + cross1 * 1.5f + kUp * 0.4f, heart - ridge * 6.0f - cross1 * 1.5f + kUp * 0.4f }, { heart + ridge * 6.0f - cross1 * 1.5f, heart + ridge * 6.0f + cross1 * 1.5f, heart + ridge * 6.0f + cross1 * 1.5f + kUp * 0.4f, heart + ridge * 6.0f - cross1 * 1.5f + kUp * 0.4f } });
	for (float s : { -1.4f, 1.4f })
		handrail(b, { heart - ridge * 6.0f + cross1 * s, heart + ridge * 6.0f + cross1 * s }, 3.0f, 4.0f, kYellowLine, 0.18f);
	const V3 back = cross1 * (cross1.x < 0.0f ? 1.0f : -1.0f); // pipes and a ladder in the notch between them
	b.tint = kLabRust;
	strut(b, V3{ 20.3f, 36.8f, 0.5f } + back * 4.4f, V3{ 20.3f, 36.8f, 58.0f } + back * 4.4f, 1.0f, 8);
	climb(b, V3{ 20.3f, 36.8f, 0.5f } + back * 6.6f, V3{ 20.3f, 36.8f, 60.0f } + back * 6.6f, ridge);
	// Conveyors.
	belt(b, { -2.4f, -42.0f, 54.4f }, { -2.4f, -0.2f, 54.4f }, 2.5f, 3.0f);
	belt(b, { -10.6f, 17.8f, dock }, { -10.6f, 17.8f, 49.8f }, 1.9f, 1.8f);
	b.tint = kBeltBlue;
	b.box(-12.8f, -8.4f, 15.6f, 19.9f, 49.4f, 51.0f, 0.3f);
	valveRack(b, { -8.0f, 17.4f, dock }, kOnLeft, 18.0f, 12.0f);
	valveRack(b, { -16.0f, -39.0f, 0.4f }, kOnBack, 24.0f, 11.0f);
	// Drums.
	const Tint dyes[3] = { { 0.62f, 0.635f, 0.66f, 0.45f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.2f }, { 0.53f, 0.60f, 0.565f, 0.45f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.25f }, { 0.62f, 0.565f, 0.46f, 0.45f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.35f } };
	for (int i = 0; i < 4; ++i)
	{
		toxinDrum(b, { -17.0f + 4.9f * static_cast<float>(i) + 1.6f, 21.4f, dock }, kUp, 2.1f, 5.0f, dyes[i % 3]);
		for (int k = 0; k < 3; ++k)
			toxinDrum(b, { -46.0f + 4.2f * static_cast<float>(i), 17.6f + 4.4f * static_cast<float>(k), dock + 2.15f }, kFore, 2.1f, 4.0f, dyes[(i + k * 2) % 3]);
		if (i < 3)
			for (int k = 0; k < 2; ++k)
				toxinDrum(b, { -45.4f + 5.4f * static_cast<float>(i), 19.8f + 4.4f * static_cast<float>(k), dock + 5.9f }, kFore, 2.1f, 4.0f, dyes[(i + k + 1) % 3]);
	}
	toxinDrum(b, { -44.4f, 39.6f, dock }, kUp, 2.1f, 5.0f, dyes[0]);
	b.tint = kNailed;
	for (float y : { 15.2f, 28.6f })
		b.block({ rectAt(-46.0f, -29.6f, y - 0.5f, y + 0.5f, dock), rectAt(-46.0f, -29.6f, y - 0.2f, y + 0.2f, dock + 1.4f) });
	raysMark(b, { 1.4f, 7.6f, 43.0f }, kFore, 4.4f);
	for (V3 p : { V3{ 30.0f, 14.0f, 0.5f }, V3{ -44.6f, 9.0f, dock }, V3{ -16.0f, -24.0f, 0.5f } })
		floodlight(b, p, 14.0f, V3{ -8.0f - p.x, 4.0f - p.y, 0.0f });
}

// ---- Cranes ----

const Tint kCraneYellow = { 0.56f, 0.41f, 0.05f, 0.6f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.55f }, kCraneSteel = { 0.25f, 0.30f, 0.36f, 0.55f, 0.3f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f }, kCraneRust = { 0.37f, 0.265f, 0.205f, 0.85f, 0.1f, Sheet, 0.0f, 0.0f, 0.0f, 0.0f, 0.8f }, kPortRed = { 0.58f, 0.20f, 0.125f, 0.6f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.35f };

void craneBucket(Builder &b, V3 hook, V3 down)
{
	const V3 s = unit(cross(std::fabs(down.z) > 0.9f ? kFore : kUp, down)), t = cross(down, s);
	b.tint = kLabRust;
	b.turned(hook, hook + down * 3.0f, { { 0.0f, 0.7f }, { 0.1f, 1.1f }, { 0.9f, 1.1f }, { 1.0f, 0.5f } }, 8);
	b.tint = kIron;
	for (float i : { -1.0f, 1.0f })
		for (float j : { -1.0f, 1.0f })
			strut(b, hook + down * 2.8f + s * (0.4f * i) + t * (0.4f * j), hook + down * 5.6f + s * (2.0f * i) + t * (2.0f * j), 0.13f);
	b.tint = { 0.40f, 0.35f, 0.18f, 0.5f, 0.4f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f };
	b.turned(hook + down * 5.5f, hook + down * 12.0f, { { 0.0f, 2.7f }, { 0.0f, 3.1f }, { 0.1f, 3.1f }, { 0.12f, 2.9f }, { 0.5f, 2.9f }, { 0.52f, 3.1f }, { 0.6f, 3.1f }, { 0.66f, 2.6f }, { 1.0f, 0.3f } }, 12, false);
	b.tint = kBore;
	b.turned(hook + down * 5.6f, hook + down * 5.8f, { { 0.0f, 2.75f }, { 1.0f, 2.7f } }, 12);
}
enum { CraneStands, CraneHit, CraneFallen };
// The jib crane of a building site. Hit: its railing is torn; fallen: the head has tipped over, the jib lies on the ground.
void jibCrane(Builder &b, int state)
{
	begin(b);
	const bool hit = state != CraneStands, fallen = state == CraneFallen;
	// A block of concrete, a riveted column.
	b.tint = kGreyConcrete;
	b.box(-6.6f, 10.2f, -8.4f, 8.4f, -0.2f, 8.6f, 0.5f);
	b.tint = kCraneRust;
	b.box(-7.0f, 10.6f, -8.8f, 8.8f, 8.2f, 9.4f, 0.2f);
	const V3 foot = { 1.8f, 0.0f, 9.2f };
	if (fallen)
		leaned(b, foot, 0.0f, 4.0f);
	b.tint = kCraneSteel;
	b.box(-2.4f, 6.0f, -4.2f, 4.2f, 9.2f, 46.0f, 0.4f);
	for (Facing f : { Front, Left, Back, Right })
	{
		const WallSide s = sideOf(f, -2.4f, 6.0f, -4.2f, 4.2f);
		b.tint = kCraneSteel;
		for (float a : { 0.9f, 7.5f })
			b.plaque(s.at(a, 27.6f), s.right, kUp, 1.5f, 36.0f, 0.3f, 0.08f);
		std::vector<float> up;
		for (int i = 0; i < 8; ++i)
			up.push_back(12.0f + 4.4f * static_cast<float>(i));
		b.tint = kZinc;
		put(b, s, grid({ 0.9f, 7.5f }, up));
		b.block({ { s.at(0.5f, 11.6f, 0.3f), s.at(1.3f, 11.6f, 0.3f), s.at(1.3f, 12.4f, 0.3f), s.at(0.5f, 12.4f, 0.3f) }, { s.at(0.75f, 11.85f, 0.65f), s.at(1.05f, 11.85f, 0.65f), s.at(1.05f, 12.15f, 0.65f), s.at(0.75f, 12.15f, 0.65f) } }, false, true);
		b.use(kCraneSteel);
		for (float z : { 10.4f, 27.6f, 44.6f })
			b.plaque(s.at(4.2f, z), s.right, kUp, 8.6f, 1.6f, 0.45f, 0.1f);
	}
	climb(b, { 7.6f, 0.0f, 9.4f }, { 7.6f, 0.0f, 46.0f }, kLeft);
	// The platform with five sides.
	if (fallen)
		leaned(b, { 1.0f, 0.0f, 46.0f }, 160.0f, 17.0f);
	const Line five = { { 14.4f, 0.0f }, { 5.0f, 13.4f }, { -10.8f, 8.2f }, { -10.8f, -8.2f }, { 5.0f, -13.4f } };
	b.tint = kCraneRust;
	b.loft({ flat(grown(five, -1.6f), 44.6f), flat(five, 45.6f), flat(five, 51.4f), flat(grown(five, -0.4f), 51.8f) }, true, true);
	b.tint = kCraneYellow;
	b.loft({ flat(grown(five, -0.5f), 51.6f), flat(grown(five, -0.5f), 53.0f), flat(grown(five, -1.3f), 53.0f), flat(grown(five, -1.3f), 51.6f) }, false, false);
	const Line rim = grown(five, -0.9f);
	for (size_t i = 0; i < 5u; ++i)
	{
		const P2 p = five[i], q = five[(i + 1u) % 5u];
		const V3 a = { p.x, p.y, 48.6f }, c = { q.x, q.y, 48.6f }, d = c - a;
		b.tint = kCraneSteel;
		for (float t : { 0.06f, 0.5f, 0.94f })
			b.plaque(a + d * t, unit(d), kUp, 1.0f, 5.6f, 0.5f, 0.08f);
		if (i == 2u) // the jib comes out here
			continue;
		if (hit && (i == 0u || i == 3u))
		{
			handrail(b, { V3{ rim[i].x, rim[i].y, 53.0f }, mix3(V3{ rim[i].x, rim[i].y, 53.0f }, V3{ rim[(i + 1u) % 5u].x, rim[(i + 1u) % 5u].y, 53.0f }, 0.4f) + V3{ 0.8f, 0.5f, -0.6f } }, 5.4f, 4.4f, kZinc, 0.2f);
			continue;
		}
		const V3 u = { rim[i].x, rim[i].y, 53.0f }, v = { rim[(i + 1u) % 5u].x, rim[(i + 1u) % 5u].y, 53.0f };
		handrail(b, { u, v }, 5.6f, 4.4f, kZinc, 0.22f);
		b.tint = kGrille; // wire mesh
		const V3 w = v - u;
		for (int k = 0; k < 9; ++k)
		{
			const V3 f0 = u + w * ((static_cast<float>(k) + 0.1f) / 9.0f), g = w * (0.8f / 9.0f);
			strut(b, f0, f0 + g + kUp * 5.4f, 0.1f, 3);
			strut(b, f0 + g, f0 + kUp * 5.4f, 0.1f, 3);
		}
	}
	// The cabin's tower, the winch behind it.
	if (fallen)
		leaned(b, { 1.0f, 0.0f, 47.0f }, 205.0f, 52.0f);
	b.tint = kCraneYellow;
	b.slab({ { -2.7f, 52.0f }, { 3.1f, 52.0f }, { 3.1f, 85.0f }, { -2.7f, 81.0f } }, -3.0f, 3.0f);
	b.box(3.0f, 6.1f, -2.7f, 2.7f, 66.0f, 82.4f, 0.2f);
	for (float s : { -1.0f, 1.0f })
	{
		b.tint = kIron; // panels in its sides, a hazard stripe, a window
		const V3 right = s > 0.0f ? kOnLeft : kFore;
		b.plaque({ 0.2f, s * 3.0f, 71.0f }, right, kUp, 4.4f, 15.0f, 0.12f);
		b.tint = kCraneYellow;
		b.plaque({ 0.2f, s * 3.1f, 71.0f }, right, kUp, 4.0f, 14.6f, 0.12f);
		b.tint = kHazard;
		b.plaque({ 0.2f, s * 3.0f, 54.8f }, right, kUp, 5.7f, 3.4f, 0.16f);
		b.tint = kPane;
		b.plaque({ 0.2f, s * 3.0f, 60.0f }, right, kUp, 3.8f, 4.2f, 0.2f, 0.06f);
		b.tint = kIron;
		b.plaque({ 0.2f, s * 3.0f, 60.0f }, right, kUp, 4.6f, 5.0f, 0.12f);
	}
	b.tint = kIron;
	b.plaque({ -2.7f, 0.0f, 61.0f }, kOnBack, kUp, 4.6f, 6.0f, 0.12f);
	b.tint = kPane;
	b.plaque({ -2.78f, 0.0f, 61.0f }, kOnBack, kUp, 4.0f, 5.4f, 0.12f);
	b.tint = kGreyCase;
	b.box(3.0f, 7.4f, -2.2f, 2.2f, 52.0f, 63.4f, 0.4f);
	b.tint = kDarkSteel;
	b.turned({ 6.2f, -2.8f, 65.6f }, { 6.2f, 2.8f, 65.6f }, { { 0.0f, 2.4f }, { 0.1f, 2.4f }, { 0.12f, 1.5f }, { 0.88f, 1.5f }, { 0.9f, 2.4f }, { 1.0f, 2.4f } }, 12);
	b.louvre({ 7.4f, 0.0f, 58.0f }, kOnFront, kUp, 3.4f, 7.0f, 5, 0.3f);
	const V3 head = b.origin + b.turnedTo({ -2.0f, 0.0f, 81.0f });
	if (fallen)
		b.on("BODY");
	// The jib, its stay, the line and the bucket.
	const V3 root = fallen ? V3{ -7.0f, 4.0f, 41.6f } : V3{ -4.4f, 0.0f, 54.6f }, tip = fallen ? V3{ -52.4f, 0.4f, 2.8f } : V3{ -61.8f, 0.0f, 81.4f };
	const V3 d = unit(tip - root), side0 = unit(cross(kUp, d)), up = cross(d, side0);
	auto ring = [&](V3 p, float w, float h) { return Ring{ p - side0 * w - up * h, p + side0 * w - up * h, p + side0 * w + up * h, p - side0 * w + up * h }; };
	b.tint = kCraneYellow;
	const V3 knee = mix3(root, tip, 0.14f);
	lattice(b, ring(root, 1.6f, 0.9f), ring(knee, 1.9f, 2.9f), 1, 0.42f, 0.26f);
	lattice(b, ring(knee, 1.9f, 2.9f), ring(tip, 1.5f, 2.1f), 9, 0.42f, 0.26f);
	const V3 nose = tip + d * 4.0f + up * 1.6f;
	for (V3 p : ring(tip, 1.5f, 2.1f))
		strut(b, p, nose, 0.36f);
	b.tint = kIron;
	b.turned(nose - side0 * 1.0f, nose + side0 * 1.0f, { { 0.0f, 1.0f }, { 0.3f, 0.7f }, { 0.7f, 0.7f }, { 1.0f, 1.0f } }, 10);
	b.tint = kLabRust;
	if (fallen)
		strut(b, head, mix3(knee, tip, 0.05f) + up * 2.4f, 0.4f, 6);
	else
		for (float s : { -0.8f, 0.8f })
			strut(b, { -1.0f, s, 81.8f }, { -62.4f, s, 83.4f }, 0.3f, 5);
	const V3 hang = fallen ? V3{ -53.4f, -0.8f, 1.9f } : V3{ -62.9f, 0.0f, 82.4f }, hook = fallen ? V3{ -41.4f, -17.6f, 3.2f } : V3{ -62.9f, 0.0f, 56.6f };
	b.tint = kCraneSteel;
	strut(b, hang, hook, 0.42f, 6);
	const V3 ball = mix3(hang, hook, 0.6f), line = unit(hook - hang);
	b.tint = kDarkSteel;
	b.turned(ball - line * 1.3f, ball + line * 1.3f, { { 0.0f, 0.5f }, { 0.25f, 1.3f }, { 0.75f, 1.3f }, { 1.0f, 0.5f } }, 8);
	craneBucket(b, hook, line);
	if (fallen) // what fell from the platform
	{
		const V3 p = { -14.2f, 19.2f, 1.4f }, u = unit(V3{ 0.62f, -0.78f, 0.1f }), v = unit(V3{ -0.76f, -0.6f, 0.24f });
		for (float t : { -1.0f, 0.0f, 1.0f })
		{
			b.tint = kIron;
			strut(b, p + u * (5.0f * t) - v * 2.8f, p + u * (5.0f * t) + v * 2.8f, 0.24f);
			strut(b, p + v * (2.8f * t) - u * 5.0f, p + v * (2.8f * t) + u * 5.0f, 0.24f);
			strut(b, p + u * (5.0f * t) - v * 2.8f, p - u * (5.0f * t) + v * 2.8f, 0.12f, 3);
		}
	}
}
// The crane that loads ships: a portal, a beam through it to both sides, a hut for its winches.
void loadingCrane(Builder &b, bool hit)
{
	begin(b);
	auto beam = [&](V3 p, V3 q, float w, float h) { girder(b, p, q, w, h); };
	auto post = [&](V3 p, V3 q, float w) {
		const V3 d = unit(q - p), s = std::fabs(d.y) > 0.9f ? kFore : unit(cross(kLeft, d)), t = cross(d, s);
		b.block({ { p - s * w - t * w, p + s * w - t * w, p + s * w + t * w, p - s * w + t * w }, { q - s * w - t * w, q + s * w - t * w, q + s * w + t * w, q - s * w + t * w } });
	};
	const float deck = 60.6f, y0 = -30.0f, y1 = 30.0f;
	const V3 high = hit ? V3{ 6.4f, 23.0f, 82.4f } : V3{ 6.6f, 30.0f, 101.8f }, low = { 5.0f, -30.0f, 82.6f };
	for (float s : { -1.0f, 1.0f })
	{
		auto at = [&](V3 p) { return V3{ p.x * s, p.y, p.z }; };
		b.tint = kPortRed;
		for (float y : { y0, y1 })
		{
			post(at({ 14.7f, y, 1.0f }), at({ 14.7f, y, deck + 1.6f }), 1.55f);
			b.tint = kDarkSteel; // wheels on the quay's rails
			b.box(s * 14.7f - 1.6f, s * 14.7f + 1.6f, y - 3.6f, y + 3.6f, 1.0f, 2.8f, 0.3f);
			for (float d : { -2.2f, 2.2f })
				b.turned({ s * 14.7f - 0.9f, y + d, 1.1f }, { s * 14.7f + 0.9f, y + d, 1.1f }, { { 0.0f, 1.1f }, { 1.0f, 1.1f } }, 8);
			b.tint = kPortRed;
		}
		beam(at({ 14.7f, y0, deck }), at({ 14.7f, y1, deck }), 1.2f, 1.7f);
		strut(b, at({ 14.7f, y1 - 1.0f, 21.4f }), at({ 14.7f, y0 + 1.0f, 57.6f }), 0.75f, 6);
		b.tint = kPortRed;
		post(at({ 14.9f, y1, deck + 1.0f }), at(high), 1.3f);
		post(at({ 14.9f, y0, deck + 1.0f }), at(low), 1.2f);
		// Stays from the heads to the ends of the beam and to one another.
		b.tint = { 0.40f, 0.11f, 0.07f, 0.6f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f };
		strut(b, at({ 6.0f, high.y, high.z + 0.4f }), at({ 4.8f, y0, 83.2f }), 0.75f, 6);
		strut(b, at({ 4.8f, y0, 82.6f }), at({ 6.6f, -56.6f, 62.0f }), 0.6f, 6);
		if (!hit)
		{
			strut(b, at({ 6.0f, 30.6f, 101.4f }), at({ 6.6f, 71.0f, 62.4f }), 0.7f, 6);
			strut(b, at({ 6.2f, 30.6f, 90.0f }), at({ 6.6f, 50.0f, 62.4f }), 0.5f, 6);
		}
		else
			strut(b, at({ 6.0f, high.y + 0.6f, high.z }), at({ 7.4f, 35.0f, 64.0f }), 0.6f, 6);
		climb(b, at({ 16.0f, y0 + 2.6f, 3.0f }), at({ 16.0f, y0 + 2.6f, deck + 1.0f }), kLeft);
	}
	b.tint = kPortRed;
	post({ -high.x - 1.2f, high.y, high.z }, { high.x + 1.2f, high.y, high.z }, 1.75f);
	post({ -low.x - 1.0f, low.y, low.z }, { low.x + 1.0f, low.y, low.z }, 1.6f);
	for (float y : { y0, -14.0f, 0.6f, 17.4f, y1 })
		beam({ -14.7f, y, deck - 0.1f }, { 14.7f, y, deck - 0.1f }, 1.0f, 1.5f);
	// The beam; hit, its end over the water hangs down.
	const float sag = hit ? -13.0f : 0.0f;
	auto length1 = [&](float a, float c, float drop) {
		const V3 p = { 0.0f, a, 61.0f }, q = { 0.0f, c, 61.0f + drop };
		const V3 d = q - p;
		const int bays = std::max(static_cast<int>(std::lround(std::fabs(c - a) / 7.4f)), 1);
		b.tint = kPortRed;
		for (float s : { -6.6f, 6.6f })
			beam(p + kFore * s, q + kFore * s, 0.95f, 1.6f);
		for (int i = 0; i <= bays; ++i)
		{
			const V3 m = p + d * (static_cast<float>(i) / static_cast<float>(bays));
			strut(b, m - kFore * 6.2f, m + kFore * 6.2f, 0.55f);
			if (i == bays)
				continue;
			const V3 n = p + d * (static_cast<float>(i + 1) / static_cast<float>(bays));
			strut(b, m - kFore * 6.2f, n + kFore * 6.2f, 0.5f);
			strut(b, m + kFore * 6.2f, n - kFore * 6.2f, 0.5f);
		}
		b.tint = kGrille; // a gangway beside it
		for (float s : { -4.6f, 4.6f })
			b.block({ { p + V3{ s - 0.9f, 0.0f, 1.2f }, p + V3{ s + 0.9f, 0.0f, 1.2f }, p + V3{ s + 0.9f, 0.0f, 1.5f }, p + V3{ s - 0.9f, 0.0f, 1.5f } }, { q + V3{ s - 0.9f, 0.0f, 1.2f }, q + V3{ s + 0.9f, 0.0f, 1.2f }, q + V3{ s + 0.9f, 0.0f, 1.5f }, q + V3{ s - 0.9f, 0.0f, 1.5f } } });
		handrail(b, { p + V3{ 7.2f, 0.0f, 1.5f }, q + V3{ 7.2f, 0.0f, 1.5f } }, 3.2f, 6.0f, kYellowLine, 0.17f);
		handrail(b, { p + V3{ -7.2f, 0.0f, 1.5f }, q + V3{ -7.2f, 0.0f, 1.5f } }, 3.2f, 6.0f, kYellowLine, 0.17f);
	};
	length1(-72.0f, y1, 0.0f);
	length1(y1 + 0.6f, hit ? 92.2f : 95.4f, sag);
	b.tint = kPortRed;
	b.box(-7.6f, 7.6f, -72.6f, -71.0f, 59.2f, 62.8f, 0.2f);
	b.box(-7.6f, 7.6f, hit ? 91.4f : 94.4f, hit ? 92.8f : 96.0f, 59.2f + sag, 62.8f + sag, 0.2f);
	// The winches' hut; hit, it has slid from its place.
	if (hit)
		leaned(b, { 0.0f, -21.0f, 62.0f }, 60.0f, 9.0f);
	const Tint hut = { 0.60f, 0.50f, 0.17f, 0.6f, 0.1f, Sheet, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f };
	b.tint = kDarkSteel;
	b.box(-15.4f, 15.4f, -29.2f, -13.2f, 62.4f, 63.4f, 0.2f);
	b.tint = hut;
	b.box(-14.8f, 14.8f, -28.6f, -13.8f, 63.2f, 73.0f, 0.3f);
	b.slab({ { -15.4f, 72.8f }, { 15.4f, 72.8f }, { 15.4f, 73.4f }, { 0.0f, 75.0f }, { -15.4f, 73.4f } }, -29.2f, -13.2f);
	repeat(b, kUp * 1.9f, 5); // its ribs
	for (Facing f : { Front, Left, Back, Right })
	{
		const WallSide s = sideOf(f, -14.8f, 14.8f, -28.6f, -13.8f);
		b.plaque(s.at(s.width * 0.5f, 64.4f), s.right, kUp, s.width, 0.7f, 0.35f, 0.1f);
	}
	b.use(kIron);
	for (float s : { -1.0f, 1.0f })
	{
		const V3 right = s > 0.0f ? kOnFront : kOnBack;
		b.plaque({ s * 14.8f, -18.0f, 67.2f }, right, kUp, 3.6f, 7.2f, 0.5f, 0.08f);
		b.louvre({ s * 14.8f, -24.4f, 68.6f }, right, kUp, 5.0f, 4.4f, 4, 0.6f);
		b.tint = kIron;
	}
	const WallSide look = sideOf(Left, -14.8f, 14.8f, -28.6f, -13.8f);
	glaze(b, look, grid({ 5.0f, 11.5f, 18.1f, 24.6f }, { 69.0f }), { 4.6f, 3.4f, 1, 0, kIron, kPane, 0.4f }, 6u);
	b.tint = kGreyCase;
	b.turned({ 8.0f, -21.0f, 74.0f }, { 8.0f, -21.0f, 77.0f }, { { 0.0f, 1.8f }, { 0.6f, 1.8f }, { 0.65f, 2.3f }, { 1.0f, 0.8f } }, 10);
	// The trolley and the grab on its ropes.
	const V3 trolley = { 0.0f, 81.6f, 0.0f };
	auto grab = [&](V3 o) {
		b.tint = kPortRed;
		b.block({ rectAt(o.x - 6.0f, o.x + 6.0f, o.y - 6.0f, o.y + 6.0f, o.z), rectAt(o.x - 6.0f, o.x + 6.0f, o.y - 6.0f, o.y + 6.0f, o.z + 1.2f), rectAt(o.x - 3.4f, o.x + 3.4f, o.y - 4.4f, o.y + 4.4f, o.z + 4.6f) });
		b.tint = kHazard;
		for (float s : { -1.0f, 1.0f })
			b.plaque({ o.x + s * 6.0f, o.y, o.z + 0.6f }, s > 0.0f ? kOnFront : kOnBack, kUp, 11.6f, 1.0f, 0.12f);
		b.tint = kDarkSteel;
		for (float i : { -1.0f, 1.0f })
			for (float j : { -1.0f, 1.0f })
				b.box(o.x + i * 5.4f - 0.6f, o.x + i * 5.4f + 0.6f, o.y + j * 5.4f - 0.6f, o.y + j * 5.4f + 0.6f, o.z - 0.0f, o.z + 2.0f, 0.1f);
		b.box(o.x - 2.4f, o.x + 2.4f, o.y - 1.6f, o.y + 1.6f, o.z + 4.4f, o.z + 6.4f, 0.3f);
	};
	if (hit)
	{
		b.on("BODY");
		grab({ 0.6f, 12.0f, 0.1f });
		b.tint = kIron;
		strut(b, { 1.0f, 12.0f, 6.0f }, { 5.0f, 5.0f, 0.6f }, 0.25f);
		strut(b, { 5.0f, 5.0f, 0.6f }, { 9.0f, 9.0f, 0.4f }, 0.25f);
		return;
	}
	b.on("OBJECT01", "OBJECT01");
	b.tint = kDarkSteel;
	b.box(-6.6f, 6.6f, trolley.y - 4.2f, trolley.y + 4.2f, 57.0f, 58.8f, 0.3f);
	b.tint = kYellowLine;
	b.box(-4.0f, 4.0f, trolley.y - 2.6f, trolley.y + 2.6f, 56.2f, 57.2f, 0.2f);
	b.tint = kSteel;
	for (float s : { -5.6f, 5.6f })
		for (float d : { -3.0f, 3.0f })
			b.turned({ s - 0.5f, trolley.y + d, 58.7f }, { s + 0.5f, trolley.y + d, 58.7f }, { { 0.0f, 0.5f }, { 1.0f, 0.5f } }, 8);
	b.on("OBJECT02", "OBJECT02|OBJECT01");
	grab({ 0.0f, trolley.y, 36.9f });
	b.tint = kIron;
	for (float i : { -1.0f, 1.0f })
		for (float j : { -1.0f, 1.0f })
			strut(b, { i * 2.0f, trolley.y + j * 1.3f, 43.0f }, { i * 3.2f, trolley.y + j * 1.8f, 56.6f }, 0.2f);
	b.on("BODY");
	for (float y : { y0, y1 })
		warningLamp(b, { 0.0f, y, y > 0.0f ? 103.0f : 83.8f }, 0.6f);
}

}

const std::vector<Design> &designsTownsSites()
{
	static const std::vector<Design> s_designs = {
		bright(1.26f, { "cbbaikgrnd", {}, {}, {}, groundControl, false, true, 4096u }),
		bright(1.46f, { "cbbaikhang", {}, {}, {}, rocketHall, false, true, 4096u }),
		bright(1.37f, { "cbbaikrock_a1", {}, {}, {}, [](Builder &b) { rocketPad(b, kRedRocket, false); }, false, false, 2048u }),
		bright(1.30f, { "cbbiorock_a1", {}, {}, {}, [](Builder &b) { rocketPad(b, kGreenRocket, true); }, false, false, 2048u }),
		bright(1.30f, { "cbbaikrock_c", {}, {}, {}, [](Builder &b) { emptyPad(b, false); }, false, true, 2048u }),
		bright(1.30f, { "cbbiorock_c", {}, {}, {}, [](Builder &b) { emptyPad(b, true); }, false, true, 2048u }),
		bright(1.59f, { "cbbarcp01", {}, {}, {}, stoneTower, false, true, 1024u }),
		bright(1.40f, { "cbbstpl01", {}, {}, {}, castTower, false, true, 1024u }),
		bright(1.12f, { "cbbin01", {}, {}, {}, signalTower, false, true, 1024u }),
		bright(1.26f, { "cmfldbrdg", {}, {}, {}, floodBridge, true, false, 4096u }),
		bright(1.26f, { "cbbridgearc", {}, {}, {}, arcBridge, true, true, 4096u }),
		bright(1.10f, { "cbbridgearc_r", {}, { "cbbridgearc_r" }, {}, arcBridgeFallen, true, false, 4096u }),
		bright(1.13f, { "cbbridscaf01_b", {}, {}, {}, rustyFrame, true, false, 1024u }),
		bright(1.37f, { "cbbridscaf01_t", {}, {}, {}, [](Builder &b) { whiteCage(b, 2, false); }, true, false, 1024u }),
		bright(1.08f, { "cbbridscaf02_b", {}, {}, {}, tealPortal, true, false, 1024u }),
		bright(1.79f, { "cbbridscaf02_t", {}, {}, {}, [](Builder &b) { whiteCage(b, 3, true); }, true, false, 1024u }),
		bright(1.12f, { "cmtbridge_a1", {}, {}, {}, [](Builder &b) { trainBridge(b, 0.0f, false); }, true, false, 4096u }),
		bright(1.13f, { "cmtbridgeh", {}, {}, {}, [](Builder &b) { trainBridge(b, 196.9f, true); }, true, false, 4096u }),
		bright(1.63f, { "cmtsingma", {}, {}, {}, [](Builder &b) { suspensionBridge(b, false); }, true, false, 4096u }),
		bright(1.63f, { "cmtsingma_a", {}, {}, {}, [](Builder &b) { suspensionBridge(b, true); }, true, false, 4096u }),
		bright(1.32f, { "cbmilitdckcln", {}, {}, {}, [](Builder &b) { straightQuay(b, QuayClean, false, -3.5f); }, true, false, 2048u }),
		bright(1.50f, { "cbmilitdckclndk", {}, {}, {}, [](Builder &b) { straightQuay(b, QuayClean, true, -87.5f); }, true, false, 2048u }),
		bright(1.32f, { "cbmilitdckstr", {}, {}, {}, [](Builder &b) { straightQuay(b, QuayWorn, false, -87.5f); }, true, false, 2048u }),
		bright(1.50f, { "cbmilitdckstrdk", {}, {}, {}, [](Builder &b) { straightQuay(b, QuayWorn, true, -87.5f); }, true, false, 2048u }),
		bright(1.32f, { "cbmilitdckcrnr", {}, {}, {}, [](Builder &b) { cornerQuay(b, false); }, true, false, 1024u }),
		bright(1.50f, { "cbmilitdckcrnrd", {}, {}, {}, [](Builder &b) { cornerQuay(b, true); }, true, false, 1024u }),
		bright(1.32f, { "cbmilitdckfllr", {}, {}, {}, [](Builder &b) { fillerQuay(b, false); }, true, false, 1024u }),
		bright(1.50f, { "cbmilitdckfllrd", {}, {}, {}, [](Builder &b) { fillerQuay(b, true); }, true, false, 1024u }),
		bright(1.14f, { "pmdock01", {}, {}, {}, commercialPier, true, false, 2048u }),
		bright(1.44f, { "pmdock06", {}, {}, {}, [](Builder &b) { dockCorner(b, 60.0f); }, true, false, 2048u }),
		bright(1.48f, { "pmdock08", {}, {}, {}, [](Builder &b) { dockCorner(b, 10.0f); }, true, false, 1024u }),
		bright(1.38f, { "cbdam", {}, {}, {}, [](Builder &b) { dam(b, DamStands); }, true, true, 4096u }),
		bright(1.56f, { "cbdam_e", {}, { "cbdam_e" }, {}, [](Builder &b) { dam(b, DamHit); }, true, false, 4096u }),
		bright(1.49f, { "cbdam_r", {}, { "cbdam_r" }, {}, [](Builder &b) { dam(b, DamBreaks); }, true, false, 4096u }),
		bright(1.21f, { "cbnukea", {}, {}, {}, plantOffices, false, true, 4096u }),
		bright(1.20f, { "cbnukeb", {}, {}, {}, towersB, false, true, 4096u }),
		bright(1.18f, { "cbnukec", {}, {}, {}, plantOffice, false, true, 4096u }),
		bright(1.20f, { "cbnuked", {}, {}, {}, towersD, false, true, 4096u }),
		bright(1.01f, { "cbnukee", {}, {}, {}, reactors, false, true, 4096u }),
		bright(1.44f, { "cbsecrtlab", {}, {}, {}, laboratory, false, true, 2048u }),
		bright(1.35f, { "cbtoxrepos", {}, {}, {}, toxinWorks, false, true, 2048u }),
		bright(1.55f, { "cvcstcrn", {}, {}, {}, [](Builder &b) { jibCrane(b, CraneStands); }, false, false, 2048u }),
		bright(1.18f, { "cvcstcrn_d", {}, { "cvcstcrn_d" }, {}, [](Builder &b) { jibCrane(b, CraneHit); }, false, false, 2048u }),
		bright(2.16f, { "cvcstcrn_d1", {}, {}, { "cvcstcrn_d1" }, [](Builder &b) { jibCrane(b, CraneFallen); }, false, false, 2048u }),
		bright(1.59f, { "pmcrane", {}, {}, {}, [](Builder &b) { loadingCrane(b, false); }, false, false, 2048u }),
		bright(0.74f, { "pmcrane_d", {}, { "pmcrane_d" }, {}, [](Builder &b) { loadingCrane(b, true); }, false, false, 2048u }),
	};
	return s_designs;
}

}
}
}
