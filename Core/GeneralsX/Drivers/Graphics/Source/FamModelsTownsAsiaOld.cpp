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

// FILE: FamModelsTownsAsiaOld.cpp //////////////////////////////////////////////////
// Fire & Manoeuvre: the old far east: temples, palaces, farms, walls; see FamModel.h.
/////////////////////////////////////////////////////////////////////////////////

// GeneralsX @feature Jarrod Strachan 24/12/2026 New models: the old far east: temples, palaces, farms, walls.
#include "FamModelKitTowns.h"

#include <array>

namespace GeneralsX
{
namespace Graphics
{
namespace FamModel
{
namespace
{
// ---- What the old builders used ----

const Tint kMarble = { 0.78f, 0.765f, 0.72f, 0.75f, 0.0f, Bare }, kMarbleSlab = { 0.71f, 0.70f, 0.66f, 0.85f, 0.0f, Ground }, kPalaceRed = { 0.56f, 0.095f, 0.065f, 0.8f, 0.0f, Bare }, kColumnRed = { 0.55f, 0.075f, 0.05f, 0.45f, 0.0f, Bare }, kDoorRed = { 0.40f, 0.075f, 0.05f, 0.55f, 0.0f, Bare },
	kBeamGreen = { 0.07f, 0.20f, 0.15f, 0.6f, 0.0f, Bare }, kBeamBlue = { 0.07f, 0.13f, 0.34f, 0.55f, 0.0f, Bare }, kGilding = { 0.80f, 0.56f, 0.15f, 0.42f, 0.0f, Bare }, kPureGold = { 0.86f, 0.57f, 0.12f, 0.28f, 0.45f }, kEmber = { 0.52f, 0.16f, 0.08f, 0.6f, 0.0f, Bare }, kGloom = { 0.045f, 0.035f, 0.03f, 0.9f, 0.0f, Plaster };

// The tiles of one roof: the round ones that run down it, the bed between them, its ridges, the board under its eaves.
struct Glaze { Tint tile, bed, ridge, board; };
const Glaze kBlueGlaze = { { 0.33f, 0.41f, 0.53f, 0.42f, 0.0f, Tiles }, { 0.17f, 0.21f, 0.29f, 0.6f, 0.0f, Plaster }, { 0.21f, 0.27f, 0.38f, 0.4f, 0.0f, Bare }, { 0.42f, 0.09f, 0.06f, 0.6f, 0.0f, Bare } },
	kYellowGlaze = { { 0.72f, 0.53f, 0.17f, 0.42f, 0.0f, Tiles }, { 0.42f, 0.30f, 0.10f, 0.6f, 0.0f, Plaster }, { 0.68f, 0.46f, 0.12f, 0.4f, 0.0f, Bare }, { 0.42f, 0.09f, 0.06f, 0.6f, 0.0f, Bare } },
	kAmberGlaze = { { 0.76f, 0.47f, 0.24f, 0.45f, 0.0f, Tiles }, { 0.34f, 0.19f, 0.12f, 0.6f, 0.0f, Plaster }, { 0.70f, 0.42f, 0.21f, 0.4f, 0.0f, Bare }, { 0.58f, 0.13f, 0.09f, 0.6f, 0.0f, Bare } },
	kRoseTiles = { { 0.50f, 0.275f, 0.235f, 0.7f, 0.0f, Tiles }, { 0.21f, 0.115f, 0.10f, 0.85f, 0.0f, Plaster }, { 0.58f, 0.35f, 0.29f, 0.65f, 0.0f, Bare }, { 0.30f, 0.13f, 0.08f, 0.7f, 0.0f, Bare } };

inline float mix(float a, float b, float t) { return a + (b - a) * t; }
inline float length(V3 a) { return std::sqrt(dot(a, a)); }
inline Tint shaded(Tint t, float by) { t.r *= by; t.g *= by; t.b *= by; return t; }
// What follows appears here and over there: across the plane through mid that way points out of.
inline void bothWays(Builder &b, V3 mid, V3 way)
{
	b.across = unit(way);
	b.stamps = { { b.part }, { b.part, b.across * (2.0f * dot(mid, b.across)), true, b.across } };
}
inline void alone(Builder &b)
{
	b.across = kLeft;
	b.stamps = { { b.part } };
}
// Rings round something long, one over the other: its sides in pieces, so that it can sag when it was hit.
inline void courses(Builder &b, const std::vector<Ring> &rings, bool top = false)
{
	std::vector<Ring> cut(rings.size());
	const Ring &first = rings[0];
	for (size_t i = 0; i < first.size(); ++i)
	{
		const size_t j = (i + 1u) % first.size();
		const int n = std::max(static_cast<int>(std::ceil(length(first[j] - first[i]) / 25.0f)), 1);
		for (size_t r = 0; r < rings.size(); ++r)
			for (int k = 0; k < n; ++k)
				cut[r].push_back(rings[r][i] + (rings[r][j] - rings[r][i]) * (static_cast<float>(k) / static_cast<float>(n)));
	}
	b.loft(cut, false, false);
	if (top)
		b.face(rings.back());
}
// A floor in pieces, for the same reason.
inline void paved(Builder &b, float x0, float x1, float y0, float y1, float z)
{
	const int nx = std::max(static_cast<int>(std::ceil((x1 - x0) / 25.6f)), 1), ny = std::max(static_cast<int>(std::ceil((y1 - y0) / 25.6f)), 1);
	const float dx = (x1 - x0) / static_cast<float>(nx), dy = (y1 - y0) / static_cast<float>(ny);
	++b.shape;
	for (int i = 0; i < nx; ++i)
		for (int k = 0; k < ny; ++k)
			b.face(rectAt(x0 + dx * static_cast<float>(i), x0 + dx * static_cast<float>(i + 1), y0 + dy * static_cast<float>(k), y0 + dy * static_cast<float>(k + 1), z));
}
// A row of round tiles lying on a roof from its eaves upwards: where it runs, half its width to the right, the way up from the roof.
inline void rib(Builder &b, const Ring &way, const Ring &side, const Ring &up, float high)
{
	const size_t n = way.size();
	std::vector<float> run = { 0.0f };
	for (size_t i = 0; i + 1u < n; ++i)
		run.push_back(run.back() + length(way[i + 1u] - way[i]));
	const float half = 1.09f;
	const int mine = b.chart++;
	++b.shape;
	for (size_t i = 0; i + 1u < n; ++i)
	{
		const V3 a = way[i], c = way[i + 1u], a1 = a + up[i] * high, c1 = c + up[i + 1u] * high;
		auto leans = [&](size_t k, float s) { return unit(up[k] + unit(side[k]) * (1.3f * s)); };
		const std::vector<V3> n0 = { leans(i, -1.0f), up[i], up[i + 1u], leans(i + 1u, -1.0f) }, n1 = { up[i], leans(i, 1.0f), leans(i + 1u, 1.0f), up[i + 1u] };
		const std::vector<P2> f0 = { { 0.0f, run[i] }, { half, run[i] }, { half, run[i + 1u] }, { 0.0f, run[i + 1u] } }, f1 = { { half, run[i] }, { half * 2.0f, run[i] }, { half * 2.0f, run[i + 1u] }, { half, run[i + 1u] } };
		const Builder::Band b0 = { mine, half * 2.0f, run.back(), &f0, true }, b1 = { mine, half * 2.0f, run.back(), &f1, true };
		b.face({ a - side[i], a1, c1, c - side[i + 1u] }, &n0, &b0);
		b.face({ a1, a + side[i], c + side[i + 1u], c1 }, &n1, &b1);
	}
	const V3 o = way[0] - unit(way[1] - way[0]) * 0.15f, r = side[0] * 1.12f, u = up[0] * (high * 1.25f); // the round tile it ends in
	++b.shape;
	b.face({ o - r * 0.6f - u * 0.75f, o + r * 0.6f - u * 0.75f, o + r, o + r * 0.55f + u, o - r * 0.55f + u, o - r });
}
// A ridge of tiles laid along a line, thicker below; it may end in a point.
inline void ridge(Builder &b, const Ring &way, float wide, float high, float last = 1.0f)
{
	std::vector<Ring> rings;
	for (size_t i = 0; i < way.size(); ++i)
	{
		const V3 d = unit(way[std::min(i + 1u, way.size() - 1u)] - way[i > 0u ? i - 1u : 0u]), s = unit(cross(d, kUp)), u = unit(cross(s, d));
		const float k = i + 1u == way.size() ? last : 1.0f, w = wide * 0.5f * k, h = high * k;
		rings.push_back({ way[i] - s * w - u * 0.3f, way[i] + s * w - u * 0.3f, way[i] + s * (w * 0.75f) + u * (h * 0.7f), way[i] + u * h, way[i] - s * (w * 0.75f) + u * (h * 0.7f) });
	}
	b.block(rings);
}
// What stands on a ridge's end: a fish of glazed clay, its tail curled up. at: its foot; way: outwards.
inline void ridgeEnd(Builder &b, V3 at, V3 way, float size, float thick)
{
	static const Line shape = { { -2.4f, -0.4f }, { 1.2f, -0.4f }, { 1.9f, 1.0f }, { 1.4f, 2.6f }, { 1.9f, 4.0f }, { 1.0f, 5.5f }, { -0.7f, 5.8f }, { -1.7f, 5.0f }, { -0.5f, 4.6f }, { 0.0f, 3.8f }, { -0.7f, 2.6f }, { -2.2f, 2.0f } };
	Line l;
	for (P2 p : shape)
		l.push_back({ p.x * size, p.y * size });
	way = unit(way);
	const V3 out = unit(cross(way, kUp));
	b.plaque(at - out * (thick * 0.5f), way, kUp, l, thick, thick * 0.18f);
	b.plaque(at + out * (thick * 0.5f), way * -1.0f, kUp, [&] { Line m; for (size_t i = l.size(); i-- > 0u;) m.push_back({ -l[i].x * 0.72f, l[i].y * 0.74f + 0.4f * size }); return m; }(), 0.12f);
}

// A curved roof over four sides, its corners turned up. It rises from the eaves to what stands on it (a wall), to a ridge
// (half of it nought), to a point, or, if its ends stop short of the ridge, to a gable over them.
struct Eaves
{
	P2 mid, eave, top;       // half as long and wide: at the eaves, at the top
	float z0, z1;            // the eaves in the middle of a side, the top
	bool alongY = true;      // the way of the ridge
	float hip = 1.0f;        // how far up its ends reach, 0..1
	float lift = 4.0f, reach = 14.0f, flare = 3.0f, sag = 0.45f; // the corners: how far up, from how far away, how far out; how hollow the slope
	float pitch = 3.1f;      // from one row of tiles to the next

	bool gabled() const { return hip < 0.02f; } // no slopes at its ends at all
	bool end(V3 out) const { return alongY ? std::fabs(out.y) > 0.5f : std::fabs(out.x) > 0.5f; }
	float across(float t) const { return alongY ? mix(eave.x, top.x, t) : mix(eave.y, top.y, t); }
	float along(float t) const { const float k = std::min(t / hip, 1.0f); return alongY ? mix(eave.y, top.y, k) : mix(eave.x, top.x, k); }
	float away(V3 out, float t) const { return end(out) ? along(t) : across(t); }
	float half(V3 out, float t) const { return end(out) ? across(t) : along(t); }
	float height(float t) const { return z0 + (z1 - z0) * ((1.0f - sag) * t + sag * t * t); }
	V3 at(V3 out, float a, float t) const
	{
		const float h = half(out, t), r = std::max(std::min(reach, h), 0.01f), k = std::clamp((std::fabs(a) - (h - r)) / r, 0.0f, 1.0f), low = std::max(1.0f - t / hip, 0.0f), q = k * k * low * low;
		const V3 right = cross(kUp, out);
		return V3{ mid.x, mid.y, height(t) + lift * q } + out * (away(out, t) + flare * q) + right * (a + std::copysign(flare * q, a));
	}
	V3 up(V3 out, float a, float t) const { return unit(cross(at(out, a + 0.2f, t) - at(out, a - 0.2f, t), at(out, a, std::min(t + 0.02f, 1.0f)) - at(out, a, std::max(t - 0.02f, 0.0f)))); }
	// Where a side is cut from corner to corner: close together where it turns up, wide apart between.
	std::vector<float> spots(V3 out, float t) const
	{
		const float h = half(out, t), c = std::min(reach, h);
		const int n = std::max(static_cast<int>(std::ceil((half(out, 0.0f) - std::min(reach, half(out, 0.0f))) / 12.5f)), 1);
		std::vector<float> s = { -h, c * 0.35f - h, c * 0.7f - h };
		for (int i = 0; i <= n; ++i)
			s.push_back((h - c) * (2.0f * static_cast<float>(i) / static_cast<float>(n) - 1.0f));
		s.insert(s.end(), { h - c * 0.7f, h - c * 0.35f, h });
		return s;
	}
	// The edge of the roof all round, a little lower or higher.
	Ring edge(float drop, float in = 0.0f) const
	{
		Ring r;
		for (V3 out : { kFore, kLeft, kAft, kRight })
		{
			std::vector<float> s = spots(out, 0.0f);
			s.pop_back();
			for (float a : s)
				r.push_back(at(out, a, 0.0f) - out * in - kUp * drop);
		}
		return r;
	}
};
inline void tiledRoof(Builder &b, const Eaves &e, const Glaze &g, P2 wall, float under, float beasts = 1.0f)
{
	const std::vector<float> low = { 0.0f, 0.12f, 0.36f, 0.66f, 1.0f };
	const V3 sides[4] = { kFore, kLeft, kAft, kRight };
	for (V3 out : sides) // its bed
	{
		std::vector<float> steps;
		if (e.gabled() && e.end(out))
			continue;
		for (float t : low)
			steps.push_back(e.gabled() ? t : t * e.hip);
		if (e.hip < 1.0f && !e.gabled() && !e.end(out))
			for (float t : { 0.5f, 1.0f })
				steps.push_back(mix(e.hip, 1.0f, t));
		b.tint = g.bed;
		++b.shape;
		for (size_t i = 0; i + 1u < steps.size(); ++i)
		{
			const float t0 = steps[i], t1 = steps[i + 1u];
			const std::vector<float> s0 = e.spots(out, t0), s1 = e.spots(out, t1);
			for (size_t k = 0; k + 1u < s0.size(); ++k)
			{
				Ring r;
				std::vector<V3> n;
				auto add = [&](float a, float t) {
					const V3 p = e.at(out, a, t);
					if (!r.empty() && (length(p - r.back()) < 0.02f || length(p - r.front()) < 0.02f))
						return;
					r.push_back(p);
					n.push_back(e.up(out, a, std::min(t, 0.97f)));
				};
				add(s0[k], t0); add(s0[k + 1u], t0); add(s1[k + 1u], t1); add(s1[k], t1);
				if (r.size() > 2u)
					b.face(r, &n);
			}
		}
	}
	const V3 mid = { e.mid.x, e.mid.y, 0.0f };
	for (V3 out : { kFore, kLeft }) // its rows of tiles, those of the far side as those of the near one
	{
		if (e.gabled() && e.end(out))
			continue;
		const V3 right = cross(kUp, out);
		const float h = e.half(out, 0.0f), w = e.pitch * 0.33f, top = e.end(out) ? e.hip : 1.0f, full = e.half(out, top);
		auto row = [&](float a, float until) {
			Ring way, side, up;
			const int n = std::clamp(static_cast<int>(std::ceil(length(e.at(out, a, until) - e.at(out, a, 0.0f)) / 6.4f)), 2, 6);
			for (int i = 0; i <= n; ++i)
			{
				const float t = static_cast<float>(i) / static_cast<float>(n);
				way.push_back(e.at(out, a, t * until));
				const V3 r = unit(e.at(out, a + 0.2f, t * until) - e.at(out, a - 0.2f, t * until));
				side.push_back(r * w);
				up.push_back(e.up(out, a, std::min(t * until, 0.97f)));
			}
			rib(b, way, side, up, e.pitch * 0.24f);
		};
		const int n = static_cast<int>(h / e.pitch);
		const float still = std::min(h - std::min(e.reach, h), full - e.pitch * 0.2f); // up to here all are alike
		const int same = still > 0.0f ? static_cast<int>(still / e.pitch) : -1;
		for (int kind = 0; kind < 3 && same >= 0; ++kind)
		{
			b.across = out;
			b.stamps.clear();
			int first = -same;
			while (((first % 3) + 3) % 3 != kind)
				++first;
			for (int i = first; i <= same; i += 3)
			{
				const V3 move = right * (e.pitch * static_cast<float>(i - first));
				b.stamps.push_back({ b.part, move });
				b.stamps.push_back({ b.part, move + out * (2.0f * dot(mid, out)), true, out });
			}
			if (b.stamps.empty())
				continue;
			b.tint = shaded(g.tile, 0.90f + 0.10f * static_cast<float>(kind));
			row(e.pitch * static_cast<float>(first), top);
		}
		for (int i = same + 1; i <= n; ++i)
			for (float s : { -1.0f, 1.0f })
			{
				if (i == 0 && s < 0.0f)
					continue;
				const float a = e.pitch * static_cast<float>(i), k = (h - a) / std::max(h - full, 0.01f);
				const float until = a <= full ? top : k * e.hip;
				if (until < 0.05f)
					continue;
				bothWays(b, mid, out);
				b.tint = shaded(g.tile, 0.88f + 0.08f * static_cast<float>((i * 5 + (s > 0.0f ? 1 : 0)) % 4));
				row(a * s, std::min(until, top));
			}
	}
	alone(b);
	b.tint = shaded(g.tile, 0.8f); // the edge: tiles, a painted board, the rafters behind it
	b.tint.kind = Bare;
	b.loft({ e.edge(0.7f), e.edge(-0.05f) }, false, false);
	b.tint = g.board;
	b.loft({ e.edge(1.5f, 0.35f), e.edge(0.65f, 0.35f) }, false, false);
	b.tint = kBeamGreen;
	{
		Ring in, out = e.edge(1.45f, 0.4f);
		for (V3 p : out)
			in.push_back({ e.mid.x + std::clamp(p.x - e.mid.x, -wall.x, wall.x), e.mid.y + std::clamp(p.y - e.mid.y, -wall.y, wall.y), under });
		b.loft({ in, out }, false, false);
	}
	// The ridges down its corners, each with its end turned up and beasts sitting on it.
	const bool point = e.top.x < 0.5f && e.top.y < 0.5f, skirt = e.top.x >= 0.5f && e.top.y >= 0.5f;
	const V3 out = e.alongY ? kFore : kLeft, right = cross(kUp, out);
	for (float s : { -1.0f, 1.0f })
	{
		auto on = [&](float t) { return e.at(out, s * (e.half(out, t) - (t > e.hip * 0.999f && e.hip < 1.0f ? 0.6f : 0.0f)), t); };
		Ring way;
		if (e.hip < 1.0f)
			way = { on(0.99f), on(mix(e.hip, 1.0f, 0.5f)) };
		if (e.gabled())
			way = { on(0.99f), on(0.75f), on(0.5f), on(0.25f), on(0.0f) };
		for (float t : { 1.0f, 0.66f, 0.36f, 0.14f, 0.0f })
			if (!e.gabled())
				way.push_back(on(t * e.hip * 0.998f));
		const V3 d = unit(V3{ way.back().x - way[way.size() - 2u].x, way.back().y - way[way.size() - 2u].y, 0.0f });
		if (beasts > 0.0f)
		{
			way.push_back(way.back() + d * (1.5f * beasts) + kUp * (1.1f * beasts));
			way.push_back(way.back() + d * (0.7f * beasts) + kUp * (1.7f * beasts));
		}
		b.tint = g.ridge;
		bothWays(b, mid, out);
		ridge(b, way, 1.5f, 1.3f, beasts > 0.0f ? 0.3f : 1.0f);
		for (int i = 0; i < 3 && beasts > 0.0f; ++i)
		{
			const V3 p = on((0.10f + 0.085f * static_cast<float>(i)) * e.hip) + kUp * 1.1f, q = unit(cross(kUp, d));
			auto ring = [&](float x, float w, float z0, float z1) { const V3 c = p + d * (x * beasts); return Ring{ c - q * (w * beasts) + kUp * (z0 * beasts), c + q * (w * beasts) + kUp * (z0 * beasts), c + q * (w * 0.6f * beasts) + kUp * (z1 * beasts), c - q * (w * 0.6f * beasts) + kUp * (z1 * beasts) }; };
			b.block({ ring(-0.75f, 0.35f, 0.0f, 0.7f), ring(0.15f, 0.42f, 0.0f, 1.6f), ring(0.75f, 0.25f, 0.9f, 1.7f) });
		}
	}
	alone(b);
	const float crown = e.height(1.0f), long_ = e.half(out, 1.0f);
	const V3 c = { e.mid.x, e.mid.y, crown };
	if (!point && !skirt) // the ridge on top, its ends rising to the fish on them
	{
		auto section = [&](float a, float rise) {
			const V3 p = c + right * a + kUp * rise;
			Ring r;
			static const Line half = { { 1.15f, -0.9f }, { 1.0f, 0.5f }, { 0.65f, 0.8f }, { 0.65f, 1.7f }, { 1.0f, 1.9f }, { 0.75f, 2.7f } };
			for (P2 q : half)
				r.push_back(p + out * q.x + kUp * q.y);
			for (size_t i = half.size(); i-- > 0u;)
				r.push_back(p - out * half[i].x + kUp * half[i].y);
			return r;
		};
		b.tint = g.ridge;
		const float l = long_ + (e.hip < 1.0f && beasts > 0.0f ? 0.3f : 0.0f), rise = beasts > 0.0f ? 0.7f : 0.0f;
std::vector<Ring> whole;
		const int n = std::max(static_cast<int>(std::ceil(l / 12.5f)), 2) * 2;
		for (int i = 0; i <= n; ++i)
		{
			const float a = 2.0f * static_cast<float>(i) / static_cast<float>(n) - 1.0f, k = std::max(std::fabs(a) - 0.5f, 0.0f) * 2.0f;
			whole.push_back(section(l * a, rise * k * k));
		}
		b.block(whole);
		for (float s : { -1.0f, 1.0f })
			if (beasts > 0.0f)

			ridgeEnd(b, c + right * (s * (l - 1.0f)) + kUp * 1.2f, right * s, beasts, 1.5f);
	}
	if (skirt) // a low ridge where it meets the wall
	{
		b.tint = g.ridge;
		const Line w = rect(e.mid.x - e.top.x, e.mid.x + e.top.x, e.mid.y - e.top.y, e.mid.y + e.top.y);
		courses(b, { flat(grown(w, 0.9f), crown - 0.6f), flat(grown(w, 0.8f), crown + 0.5f), flat(grown(w, -0.1f), crown + 0.9f) });
	}
	if (e.hip < 1.0f) // the gables: a red field, gilt work in it, boards along the edges of the roof
		for (float s : { -1.0f, 1.0f })
		{
			const V3 way = right * s;
			auto rim = [&](float in, float shrink, float drop) {
				Ring r;
				for (float side : { 1.0f, -1.0f })
					for (int i = 0; i < 4; ++i)
					{
						const float k = static_cast<float>(side > 0.0f ? i : 3 - i) / 3.0f, t = mix(e.hip, 1.0f, k);
						if (side < 0.0f && i == 0 && e.across(1.0f) < 0.01f)
							continue;
						r.push_back({ c.x + out.x * side * e.across(t) * shrink + way.x * (long_ - in), c.y + out.y * side * e.across(t) * shrink + way.y * (long_ - in), mix(e.height(e.hip), e.height(t) - drop, shrink) });
					}
				if (s > 0.0f)
					std::reverse(r.begin(), r.end());
				return r;
			};
			b.tint = g.ridge; // the lower roof goes on in under it
			{
				const V3 o = V3{ c.x, c.y, e.height(e.hip) } + way * long_, half = out * (e.across(e.hip) * s);
				++b.shape;
				b.face({ o + half, o - half * 1.0f, o - half - way * 1.4f, o + half - way * 1.4f });
			}
			b.tint = kDoorRed;
			++b.shape;
			b.face(rim(1.3f, 1.0f, 0.2f));
			b.tint = { 0.66f, 0.50f, 0.27f, 0.6f, 0.0f, Bare };
			++b.shape;
			Ring inner = rim(1.15f, 0.62f, 0.2f);
			for (V3 &p : inner)
				p.z += (e.height(1.0f) - e.height(e.hip)) * 0.07f;
			b.face(inner);
			b.tint = kDoorRed; // rings of clay on it
			const float tall = e.height(1.0f) - e.height(e.hip);
			const V3 o = V3{ c.x, c.y, e.height(e.hip) + tall * 0.24f } + way * (long_ - 1.15f), r = cross(kUp, way);
			for (P2 p : { P2{ 0.0f, 0.13f }, P2{ -0.17f, 0.0f }, P2{ 0.17f, 0.0f } })
				b.plaque(o + r * (p.x * tall) + kUp * (p.y * tall), r, kUp, { { -0.05f * tall, 0.0f }, { 0.0f, -0.05f * tall }, { 0.05f * tall, 0.0f }, { 0.0f, 0.05f * tall } }, 0.2f);
			b.tint = g.board;
			b.tint = shaded(b.tint, 1.15f);
			for (float side : { -1.0f, 1.0f })
			{
				std::vector<Ring> rings;
				for (int i = 0; i < 4; ++i)
				{
					const float t = mix(e.hip, 1.0f, static_cast<float>(i) / 3.0f);
					const V3 p = V3{ c.x, c.y, e.height(t) } + out * (side * e.across(t)) + way * long_;
					rings.push_back({ p - way * 0.35f - kUp * 1.9f, p + way * 0.25f - kUp * 1.9f, p + way * 0.25f + kUp * 0.35f, p - way * 0.35f + kUp * 0.35f });
				}
				b.block(rings);
			}
		}
}
// A round roof, hollow, on a round wall: rows of tiles that draw together towards its top.
inline void roundRoof(Builder &b, P2 mid, float r0, float r1, float z0, float z1, float sag, int rows, const Glaze &g, float wall, float under)
{
	const int n = 36;
	const V3 c = { mid.x, mid.y, 0.0f };
	auto radius = [&](float t) { return mix(r0, r1, t); };
	auto height = [&](float t) { return z0 + (z1 - z0) * ((1.0f - sag) * t + sag * t * t); };
	auto at = [&](float a, float t) { return c + V3{ radius(t) * std::cos(a), radius(t) * std::sin(a), height(t) }; };
	auto up = [&](float a, float t) { const float dr = r0 - r1, dz = (z1 - z0) * ((1.0f - sag) + 2.0f * sag * t); return unit(V3{ dz * std::cos(a), dz * std::sin(a), dr }); };
	const float steps[5] = { 0.0f, 0.2f, 0.45f, 0.72f, 1.0f };
	b.tint = g.bed;
	++b.shape;
	for (int k = 0; k < 4; ++k)
		for (int i = 0; i < n; ++i)
		{
			const float a = 6.2831853f * static_cast<float>(i) / static_cast<float>(n), d = 6.2831853f / static_cast<float>(n);
			const std::vector<V3> s = { up(a, steps[k]), up(a + d, steps[k]), up(a + d, steps[k + 1]), up(a, steps[k + 1]) };
			b.face({ at(a, steps[k]), at(a + d, steps[k]), at(a + d, steps[k + 1]), at(a, steps[k + 1]) }, &s);
		}
	const float step = 6.2831853f / static_cast<float>(rows), least = 0.55f;
	for (int i = 0; i < rows; ++i)
	{
		// Every other one stops where they would touch, and of the rest again.
		const float a = step * static_cast<float>(i);
		float until = 1.0f;
		const int every = (i & 1) ? 1 : (i & 2) ? 2 : 4;
		if (radius(1.0f) * step * static_cast<float>(every) < least * 2.0f)
			until = std::clamp((r0 - least * 2.0f / (step * static_cast<float>(every))) / (r0 - r1), 0.2f, 1.0f);
		Ring way, side, lift;
		for (float t : { 0.0f, 0.33f, 0.66f, 1.0f })
		{
			const V3 s = { -std::sin(a), std::cos(a), 0.0f };
			way.push_back(at(a, t * until));
			side.push_back(s * std::max(radius(t * until) * step * 0.34f, least * 0.7f));
			lift.push_back(up(a, t * until));
		}
		b.tint = shaded(g.tile, 0.88f + 0.08f * static_cast<float>((i * 7 + i / 5) % 4));
		rib(b, way, side, lift, r0 * step * 0.25f);
	}
	auto ring = [&](float r, float z) { return flat(around(mid.x, mid.y, r, n), z); };
	b.tint = shaded(g.tile, 0.8f);
	b.tint.kind = Bare;
	b.loft({ ring(r0 - 0.1f, z0 - 0.7f), ring(r0, z0) }, false, false);
	b.tint = g.board;
	b.loft({ ring(r0 - 0.7f, z0 - 1.6f), ring(r0 - 0.4f, z0 - 0.65f) }, false, false);
	b.tint = kBeamGreen;
	b.loft({ ring(wall, under), ring(r0 - 0.7f, z0 - 1.55f) }, false, false);
}

// ---- Stone ----

// A rail of marble on the ground or up a flight of steps: posts with heads, a hand rail, slabs between them.
inline void balustrade(Builder &b, V3 from, V3 to, float h, float pitch = 6.2f, Tint stone = kMarble)
{
	const V3 d = to - from, way = unit(V3{ d.x, d.y, 0.0f }), s = cross(kUp, way);
	const int n = std::max(static_cast<int>(std::lround(length(d) / pitch)), 1);
	b.tint = stone;
	repeat(b, d * (1.0f / static_cast<float>(n)), n + 1);
	auto ring = [&](float r, float z) { return Ring{ from - way * r - s * r + kUp * z, from + way * r - s * r + kUp * z, from + way * r + s * r + kUp * z, from - way * r + s * r + kUp * z }; };
	b.loft({ ring(0.5f, -0.1f), ring(0.5f, h * 0.86f), ring(0.66f, h * 0.9f), ring(0.36f, h * 1.12f) }, false, true);
	const V3 one = d * (1.0f / static_cast<float>(n));
	repeat(b, one, n);
	auto bar = [&](float z0, float z1, float r) {
		auto end = [&](V3 p) { return Ring{ p - s * r + kUp * z0, p + s * r + kUp * z0, p + s * r + kUp * z1, p - s * r + kUp * z1 }; };
		b.block({ end(from), end(from + one) }, false, false);
	};
	bar(h * 0.68f, h * 0.82f, 0.32f);
	bar(0.0f, h * 0.44f, 0.22f);
	b.use(stone);
}
// Steps out from a wall, between two sloping cheeks. reach: how far out they begin.
inline void steps(Builder &b, const WallSide &s, float a0, float a1, float reach, float z0, float z1, int n, Tint stone = kMarbleSlab, float cheek = 1.1f)
{
	const float d = reach / static_cast<float>(n), up = (z1 - z0) / static_cast<float>(n);
	Line side = { { 0.0f, z0 - 0.2f }, { reach, z0 - 0.2f } };
	for (int i = 0; i < n; ++i)
	{
		side.push_back({ reach - d * static_cast<float>(i), z0 + up * static_cast<float>(i + 1) });
		side.push_back({ reach - d * static_cast<float>(i + 1), z0 + up * static_cast<float>(i + 1) });
	}
	auto ring = [&](const Line &l, float a) { Ring r; for (P2 p : l) r.push_back(s.at(a, p.y, p.x)); return r; };
	b.tint = stone;
	b.block({ ring(side, a0 + cheek), ring(side, a1 - cheek) }, false, false);
	const Line wall = { { 0.0f, z0 - 0.2f }, { reach + 0.9f, z0 - 0.2f }, { reach + 0.9f, z0 + 0.7f }, { 0.0f, z1 + 0.5f } };
	b.tint = kMarble;
	b.block({ ring(wall, a0), ring(wall, a0 + cheek) });
	b.block({ ring(wall, a1 - cheek), ring(wall, a1) });
}
// A terrace of white stone: a foot, a hollow, a row of blocks, a ledge.
inline void terrace(Builder &b, const Line &plan, float z0, float z1, Tint block = kMarbleSlab)
{
	const float h = z1 - z0;
	b.tint = kMarble;
	courses(b, { flat(plan, z0 - 0.2f), flat(plan, z0 + h * 0.20f), flat(grown(plan, -0.5f), z0 + h * 0.28f) });
	b.tint = block;
	const float was = b.plates;
	const int rows = std::max(static_cast<int>(std::lround(h * 0.52f / 2.7f)), 1);
	b.plates = 0.62f;
	for (int i = 0; i < rows; ++i)
		courses(b, { flat(grown(plan, -0.5f), z0 + h * (0.27f + 0.53f * static_cast<float>(i) / static_cast<float>(rows))), flat(grown(plan, -0.5f), z0 + h * (0.27f + 0.53f * static_cast<float>(i + 1) / static_cast<float>(rows))) });
	b.plates = was;
	b.tint = kMarble;
	courses(b, { flat(grown(plan, -0.5f), z0 + h * 0.79f), flat(plan, z0 + h * 0.88f), flat(plan, z1) });
	b.tint = kMarbleSlab;
	++b.shape;
	b.face(flat(plan, z1));
}

// ---- Wood and paint ----

// Painted beams along the top of a wall, bay for bay: green and blue fields with gilt in them.
inline void paintedBeam(Builder &b, const WallSide &s, float a0, float a1, float z0, float z1, int bays, float off = 0.0f)
{
	const float w = a1 - a0, h = z1 - z0, step = w / static_cast<float>(bays), z = (z0 + z1) * 0.5f;
	const V3 o = s.at(a0 + step * 0.5f, z, off + 0.35f);
	repeat(b, s.right * step, bays);
	b.tint = kBeamGreen;
	const V3 r = s.right * (step * 0.5f), u = kUp * (h * 0.5f), in = s.out() * 0.35f;
	b.face({ o - r - u, o + r - u, o + r + u, o - r + u });
	b.face({ o - r - u - in, o + r - u - in, o + r - u, o - r - u });
	b.tint = kGilding;
	for (float k : { 0.18f - h * 0.5f, h * 0.5f - 0.18f })
		sheet(b, o + kUp * k + s.out() * 0.1f, s.right, kUp, step, 0.26f);
	b.tint = kBeamBlue;
	const float x = step * 0.30f, y = h * 0.31f;
	++b.shape;
	Ring field;
	for (P2 p : { P2{ -x, -y }, P2{ x, -y }, P2{ x + y, 0.0f }, P2{ x, y }, P2{ -x, y }, P2{ -x - y, 0.0f } })
		field.push_back(o + s.right * p.x + kUp * p.y + s.out() * 0.1f);
	b.face(field);
	b.tint = kGilding;
	const V3 n = o + s.out() * 0.18f;
	b.shape++;
	for (int i = -1; i <= 1; ++i) // a dragon's worth of gold, as far as one can tell from here
	{
		const V3 c = n + s.right * (x * 0.62f * static_cast<float>(i));
		b.face({ c - s.right * (x * 0.25f) - kUp * (y * 0.2f), c + s.right * (x * 0.10f) - kUp * (y * 0.62f), c + s.right * (x * 0.27f) + kUp * (y * 0.25f), c - s.right * (x * 0.05f) + kUp * (y * 0.62f) });
	}
	b.tint = kEmber;
	sheet(b, o - s.right * (step * 0.46f) + s.out() * 0.12f, s.right, kUp, step * 0.055f, h * 0.7f);
	b.use(kBeamGreen);
}
inline void columns(Builder &b, V3 foot, V3 step, int n, float r, float h, Tint paint = kColumnRed, int sides = 8)
{
	b.stamps.clear();
	for (int i = 0; i < n; ++i)
		b.stamps.push_back({ b.part, step * static_cast<float>(i) });
	b.tint = paint;
	b.turned(foot + kUp * 0.5f, foot + kUp * h, { { 0.0f, r }, { 1.0f, r * 0.9f } }, sides, false);
	b.tint = kMarble;
	b.turned(foot - kUp * 0.1f, foot + kUp * 1.0f, { { 0.0f, r * 1.45f }, { 0.45f, r * 1.45f }, { 1.0f, r * 1.05f } }, sides, false);
	b.use(paint);
}
// Folding doors, n leaves: a lattice above, a gilt field below; light behind the lattice at night.
inline void latticeDoors(Builder &b, const WallSide &s, float a0, float a1, float z0, float z1, int n, float off = 0.0f, Tint wood = kDoorRed, bool lamps = true)
{
	const float step = (a1 - a0) / static_cast<float>(n), h = z1 - z0, w = step * 0.94f, a = a0 + step * 0.5f, pane = h * 0.52f;
	const V3 o = s.at(a, z0 + h * 0.5f, off), m = s.at(a, z0 + h * 0.67f, off), out = s.out();
	repeat(b, s.right * step, n);
	b.tint = wood;
	b.plaque(o, s.right, kUp, w, h, 0.3f);
	b.tint = kGloom;
	sheet(b, m + out * 0.33f, s.right, kUp, w * 0.76f, pane);
	b.tint = shaded(wood, 1.45f);
	for (float k : { -0.13f, 0.13f })
		sheet(b, m + out * 0.41f + s.right * (w * k), s.right, kUp, 0.18f, pane);
	for (float k : { -0.25f, 0.0f, 0.25f })
		sheet(b, m + out * 0.42f + kUp * (pane * k), s.right, kUp, w * 0.76f, 0.18f);
	b.tint = kGilding;
	const V3 low = s.at(a, z0 + h * 0.20f, off + 0.34f);
	sheet(b, low, s.right, kUp, w * 0.62f, h * 0.22f);
	b.tint = shaded(wood, 1.2f);
	++b.shape;
	b.face({ low + out * 0.06f - s.right * (w * 0.2f), low + out * 0.06f - kUp * (h * 0.075f), low + out * 0.06f + s.right * (w * 0.2f), low + out * 0.06f + kUp * (h * 0.075f) });
	if (lamps)
		lit(b, m + out * 0.36f, s.right, kUp, w * 0.74f, pane * 0.98f);
	b.use(wood);
}
// A doorway with a round head: a rim, the dark inside; leaves: two of wood, studded, else open.
inline void roundDoor(Builder &b, const WallSide &s, float a, float z0, float w, float h, bool leaves, Tint rim, Tint wood = { 0.27f, 0.135f, 0.07f, 0.7f, 0.0f, Wood }, bool lamp = false, Tint stud = kGilding)
{
	auto shape = [&](float g, float from, float to) {
		Line l = { { from * (w * 0.5f + g), 0.0f }, { to * (w * 0.5f + g), 0.0f } };
		const float up = h - w * 0.5f;
		for (int i = 0; i <= 8; ++i)
		{
			const float q = 3.1415927f * static_cast<float>(i) / 8.0f, x = std::cos(q);
			if (x <= to + 1e-3f && x >= from - 1e-3f)
				l.push_back({ x * (w * 0.5f + g), up + (w * 0.5f + g) * std::sin(q) });
		}
		return l;
	};
	b.tint = rim;
	b.plaque(s.at(a, z0), s.right, kUp, shape(0.9f, -1.0f, 1.0f), 0.45f);
	b.tint = kGloom;
	b.plaque(s.at(a, z0, 0.45f), s.right, kUp, shape(0.0f, -1.0f, 1.0f), 0.04f);
	if (lamp)
		lit(b, s.at(a, z0 + h * 0.36f, 0.5f), s.right, kUp, w * 0.7f, h * 0.55f);
	if (!leaves)
		return;
	b.tint = wood;
	b.plaque(s.at(a - 0.06f, z0, 0.48f), s.right, kUp, shape(-0.25f, -1.0f, 0.0f), 0.3f);
	b.plaque(s.at(a + 0.06f, z0, 0.48f), s.right, kUp, shape(-0.25f, 0.0f, 1.0f), 0.3f);
	b.tint = stud; // rows of studs
	Spots studs;
	for (float z : { 0.16f, 0.36f, 0.56f, 0.74f })
		for (float x : { -0.36f, -0.22f, -0.09f, 0.09f, 0.22f, 0.36f })
			studs.push_back({ a + x * w, z0 + h * z });
	put(b, s, studs);
	const float r = std::max(w * 0.035f, 0.18f);
	b.plaque(s.at(studs[0].x, studs[0].y, 0.78f), s.right, kUp, { { -r, 0.0f }, { 0.0f, -r }, { r, 0.0f }, { 0.0f, r } }, 0.15f);
	b.use(wood);
}
// A flag of the owner's or of cloth: three pieces from joint to joint, through those points of its upper edge.
inline void streamer(Builder &b, const char *const joint[3], const V3 at[4], const float low[4], const float high[4], Tint cloth, Tint hem)
{
	const Aside aside(b);
	for (int i = 0; i < 3; ++i)
	{
		b.on(joint[i], joint[i]);
		auto ring = [&](int k, float z0, float z1, float t) { const V3 n = unit(cross(kUp, at[i + 1] - at[i])) * t; return Ring{ at[k] - n + kUp * z0, at[k] + n + kUp * z0, at[k] + n + kUp * z1, at[k] - n + kUp * z1 }; };
		b.tint = cloth;
		b.block({ ring(i, low[i], high[i], 0.08f), ring(i + 1, low[i + 1], high[i + 1], 0.08f) });
		b.tint = hem;
		b.block({ ring(i, low[i] + 0.5f, low[i] + 1.1f, 0.12f), ring(i + 1, low[i + 1] + 0.5f, low[i + 1] + 1.1f, 0.12f) });
	}
}
// The soldiers' flag where the wind of the game blows it backwards. foot: of the pole.
inline void flagAft(Builder &b, V3 foot)
{
	const ByMen men(b);
	const Aside aside(b);
	b.on("POLE", "POLE");
	b.tint = kWhiteTin;
	b.turned(foot - kUp * 1.0f, foot + kUp * 29.4f, { { 0.0f, 0.5f }, { 0.08f, 0.5f }, { 0.085f, 0.3f }, { 0.985f, 0.24f }, { 0.985f, 0.45f }, { 1.0f, 0.2f } }, 6);
	static const char *const joint[3] = { "HOUSECOLOR04", "HOUSECOLOR02", "HOUSECOLOR03" };
	const V3 at[4] = { foot, foot + V3{ -5.2f, 0.4f, 0.0f }, foot + V3{ -9.4f, 2.4f, 0.0f }, foot + V3{ -13.0f, 4.9f, 0.0f } };
	const float z0[4] = { 19.7f, 19.7f, 19.7f, 19.8f }, z1[4] = { 28.7f, 28.6f, 28.3f, 28.0f };
	for (int i = 0; i < 3; ++i)
	{
		b.on(joint[i], std::string(joint[i]) + "|POLE");
		b.tint = kTeam;
		const V3 t = unit(cross(kUp, at[i + 1] - at[i])) * 0.09f;
		auto ring = [&](int k) { return Ring{ at[k] - t + kUp * z0[k], at[k] + t + kUp * z0[k], at[k] + t + kUp * z1[k], at[k] - t + kUp * z1[k] }; };
		b.block({ ring(i), ring(i + 1) });
	}
}
inline WallSide wallOf(Facing f, P2 mid, P2 half) { return sideOf(f, mid.x - half.x, mid.x + half.x, mid.y - half.y, mid.y + half.y); }
inline Line planOf(P2 mid, P2 half) { return rect(mid.x - half.x, mid.x + half.x, mid.y - half.y, mid.y + half.y); }

// The open front of a hall: columns before a row of folding doors, painted beams above, the wall whole for a piece at either end.
inline void openFront(Builder &b, const WallSide &s, float end, int bays, float z0, float z1, float beam, float deep = 4.0f)
{
	const float w = s.width, bay = (w - end * 2.0f) / static_cast<float>(bays);
	b.tint = kPalaceRed;
	for (float a : { 0.0f, w - end })
		b.block({ { s.at(a, z0, -deep - 0.4f), s.at(a, z0), s.at(a + end, z0), s.at(a + end, z0, -deep - 0.4f) }, { s.at(a, z1, -deep - 0.4f), s.at(a, z1), s.at(a + end, z1), s.at(a + end, z1, -deep - 0.4f) } }, false, true);
	for (float a : { end * 0.5f, w - end * 0.5f })
		latticeDoors(b, s, a - end * 0.4f, a + end * 0.4f, z0 + 1.0f, beam - 0.4f, 2, 0.0f, kDoorRed, false);
	columns(b, s.at(end + bay, z0, -0.9f), s.right * bay, bays - 1, 0.95f, beam - z0 + 0.6f, kColumnRed, 6);
	WallSide in = s;
	in.from = s.at(0.0f, 0.0f, -deep);
	for (int i = 0; i < bays; ++i)
		latticeDoors(b, in, end + bay * static_cast<float>(i) + 0.9f, end + bay * static_cast<float>(i + 1) - 0.9f, z0 + 0.4f, beam, 4, 0.05f, kDoorRed, i % 2 == 0);
	b.tint = kBeamGreen; // its ceiling
	repeat(b, s.right * bay, bays);
	b.block({ { s.at(end, beam + 0.2f, -deep - 0.2f), s.at(end, beam + 0.2f, 0.0f), s.at(end + bay, beam + 0.2f, 0.0f), s.at(end + bay, beam + 0.2f, -deep - 0.2f) }, { s.at(end, z1, -deep - 0.2f), s.at(end, z1, 0.0f), s.at(end + bay, z1, 0.0f), s.at(end + bay, z1, -deep - 0.2f) } }, true, false);
	b.tint = kBeamBlue; // carved wings where columns and beam meet
	b.stamps.clear();
	for (int i = 0; i < bays; ++i)
		b.stamps.push_back({ b.part, s.right * (bay * static_cast<float>(i)) });
	b.plaque(s.at(end + 0.1f, beam, -0.8f), s.right, kUp, { { 0.0f, -2.2f }, { 0.8f, -1.8f }, { 2.4f, -0.5f }, { 2.6f, 0.0f }, { 0.0f, 0.0f } }, 0.4f);
	b.plaque(s.at(end + bay - 0.1f, beam, -0.8f), s.right, kUp, { { 0.0f, -2.2f }, { 0.0f, 0.0f }, { -2.6f, 0.0f }, { -2.4f, -0.5f }, { -0.8f, -1.8f } }, 0.4f);
	b.use(kBeamBlue);
}
// A band of the owner's colour on a roof, sloping with it.
inline void roofBand(Builder &b, const Line &plan, float z, float out = 1.2f, float tall = 2.6f)
{
	const ByMen men(b);
	b.tint = kTeam;
	courses(b, { flat(plan, z), flat(grown(plan, out), z - 0.3f), flat(grown(plan, out * 0.9f), z + tall), flat(grown(plan, -out * 0.6f), z + tall + 0.3f) });
}

// ---- The round temple and its court ----

// Three round roofs of blue tiles, one over the other, a gilt ball on top; red doors all round, painted beams between the roofs.
void roundTemple(Builder &b)
{
	begin(b);
	b.gives(24.0f, 16.0f, 22.0f);
	b.gives(-22.0f, -18.0f, 20.0f);
	b.gives(-6.0f, 26.0f, 15.0f);
	const int n = 36;
	auto ring = [&](float r, float z) { return flat(around(0.0f, 0.0f, r, n), z); };
	b.tint = kMarble;
	b.loft({ ring(28.4f, -0.2f), ring(28.4f, 1.0f), ring(27.6f, 1.4f) }, false, false);
	b.tint = { 0.15f, 0.22f, 0.44f, 0.6f, 0.0f, Brick, 0.30f, 0.36f, 0.50f }; // glazed bricks under the doors
	b.loft({ ring(27.2f, 1.2f), ring(27.2f, 3.8f) }, false, false);
	b.tint = kColumnRed;
	b.loft({ ring(27.5f, 3.6f), ring(27.5f, 4.3f), ring(26.8f, 4.4f), ring(26.8f, 14.4f) }, false, false);
	// Twelve bays between twelve columns: doors in four of them, lattices in the others.
	for (int i = 0; i < 12; ++i)
	{
		const float a = 6.2831853f * static_cast<float>(i) / 12.0f, far = 26.7f, wide = 14.1f;
		const V3 out = { std::cos(a), std::sin(a), 0.0f }, right = cross(kUp, out);
		const WallSide s = { out * far - right * (wide * 0.5f), right, wide };
		const bool open = i % 3 == 0;
		if (open)
		{
			b.tint = kGilding;
			b.plaque(s.at(wide * 0.5f, 8.0f, 0.1f), right, kUp, 5.4f, 11.6f, 0.5f);
			b.tint = kGloom;
			b.plaque(s.at(wide * 0.5f, 7.6f, 0.6f), right, kUp, 4.4f, 10.6f, 0.05f);
			lit(b, s.at(wide * 0.5f, 7.6f, 0.62f), right, kUp, 4.2f, 10.4f);
			latticeDoors(b, s, 1.2f, 4.2f, 4.4f, 13.6f, 1, 0.1f);
			latticeDoors(b, s, wide - 4.2f, wide - 1.2f, 4.4f, 13.6f, 1, 0.1f);
			b.tint = kMarble;
			b.plaque(s.at(wide * 0.5f, 0.9f), right, kUp, 6.4f, 2.0f, 3.0f);
		}
		else
			latticeDoors(b, s, 1.2f, wide - 1.2f, 4.4f, 13.6f, 4, 0.1f, kDoorRed, i % 3 == 1);
		paintedBeam(b, s, 0.4f, wide - 0.4f, 13.9f, 17.6f, 2, 0.4f);
		b.tint = kColumnRed;
		const float q = a + 0.2617994f;
		const V3 foot = { 27.4f * std::cos(q), 27.4f * std::sin(q), 0.9f };
		b.turned(foot, foot + kUp * 17.0f, { { 0.0f, 1.1f }, { 1.0f, 1.0f } }, 8, false);
	}
	b.tint = kBeamGreen;
	b.loft({ ring(26.8f, 14.0f), ring(26.8f, 18.4f) }, false, false);
	auto storey = [&](float r, float z0, float z1, float z2, float wide, int bays) { // a drum of beams, brackets above
		b.tint = kBeamGreen;
		b.loft({ ring(r, z0 - 1.0f), ring(r, z1), ring(wide, z2) }, false, false);
		b.tint = kGilding;
		for (float z : { z0 + 0.5f, z1 - 0.3f })
			b.loft({ ring(r, z - 0.3f), ring(r + 0.3f, z - 0.2f), ring(r + 0.3f, z + 0.2f), ring(r, z + 0.3f) }, false, false);
		for (int i = 0; i < bays; ++i)
		{
			const float a = 6.2831853f * static_cast<float>(i) / static_cast<float>(bays), w = 6.2831853f * r / static_cast<float>(bays), h = z1 - z0;
			const V3 out = { std::cos(a), std::sin(a), 0.0f }, right = cross(kUp, out), o = out * r + kUp * ((z0 + z1) * 0.5f + 0.2f);
			b.tint = kBeamBlue;
			b.plaque(o - out * 0.15f, right, kUp, w * 0.62f, h * 0.60f, 0.4f);
			b.tint = kGilding;
			b.plaque(o + out * 0.25f, right, kUp, { { -w * 0.22f, 0.0f }, { 0.0f, -h * 0.20f }, { w * 0.22f, 0.0f }, { 0.0f, h * 0.20f } }, 0.12f);
			b.plaque(o - out * 0.1f + right * (w * 0.5f * std::cos(3.1415927f / static_cast<float>(bays))), right, kUp, w * 0.10f, h * 0.60f, 0.35f);
			b.tint = i & 1 ? shaded(kBeamGreen, 1.7f) : kBeamBlue; // its bracket
			const V3 p = out * (r + 0.1f) + kUp * (z1 + 0.2f), q = out * (wide - 0.2f) + kUp * (z2 - 0.2f), t = right * (w * 0.16f);
			b.block({ { p - t, p + t, p + t + kUp * 1.0f, p - t + kUp * 1.0f }, { q - t * 1.5f - kUp * 1.2f, q + t * 1.5f - kUp * 1.2f, q + t * 1.5f, q - t * 1.5f } });
		}
	};
	storey(21.9f, 24.0f, 29.6f, 33.6f, 25.6f, 24);
	storey(15.2f, 42.6f, 48.6f, 51.6f, 18.2f, 16);
	roundRoof(b, { 0.0f, 0.0f }, 34.1f, 21.8f, 19.4f, 25.4f, 0.35f, 76, kBlueGlaze, 26.8f, 17.6f);
	roundRoof(b, { 0.0f, 0.0f }, 30.0f, 15.1f, 35.2f, 44.0f, 0.35f, 68, kBlueGlaze, 25.4f, 33.4f);
	roundRoof(b, { 0.0f, 0.0f }, 20.2f, 3.0f, 53.0f, 69.4f, 0.4f, 48, kBlueGlaze, 18.0f, 51.4f);
	b.tint = kBlueGlaze.ridge;
	for (P2 p : { P2{ 22.0f, 25.2f }, P2{ 15.3f, 43.8f } })
		b.loft({ ring(p.x + 0.9f, p.y - 0.7f), ring(p.x + 0.7f, p.y + 0.5f), ring(p.x - 0.3f, p.y + 0.8f) }, false, false);
	b.turned({ 0.0f, 0.0f, 68.4f }, { 0.0f, 0.0f, 73.2f }, { { 0.0f, 3.5f }, { 0.15f, 3.6f }, { 0.2f, 3.1f }, { 0.7f, 3.1f }, { 1.0f, 2.0f } }, 16, false);
	b.tint = kPureGold;
	b.turned({ 0.0f, 0.0f, 72.8f }, { 0.0f, 0.0f, 84.2f }, { { 0.0f, 2.1f }, { 0.08f, 2.3f }, { 0.12f, 1.8f }, { 0.24f, 1.7f }, { 0.30f, 2.3f }, { 0.36f, 1.9f }, { 0.44f, 1.9f }, { 0.70f, 3.2f }, { 0.82f, 3.0f }, { 0.94f, 1.7f }, { 1.0f, 0.3f } }, 14);
	{
		// The board with its name, blue in a gilt frame, leaning forward under the top roof.
		const V3 at = { 16.6f, 0.0f, 46.8f }, up = unit(V3{ 0.28f, 0.0f, 1.0f });
		b.tint = kEmber;
		b.plaque(at, kLeft, up, 5.6f, 8.4f, 0.9f, 0.2f);
		b.tint = kGilding;
		b.plaque(at + unit(cross(kLeft, up)) * 0.85f, kLeft, up, 5.0f, 7.8f, 0.15f);
		b.tint = { 0.07f, 0.10f, 0.42f, 0.5f, 0.0f, Bare };
		b.plaque(at + unit(cross(kLeft, up)) * 0.98f, kLeft, up, 4.0f, 6.8f, 0.1f);
		b.tint = kGilding;
		writing(b, at + unit(cross(kLeft, up)) * 1.08f, kLeft, up, 3.6f, 6.6f, "HOX");
	}

	{
		const ByMen men(b);
		b.tint = kTeam;
		b.loft({ ring(30.3f, 32.8f), ring(31.3f, 33.2f), ring(31.3f, 35.6f), ring(30.0f, 36.0f) }, false, false);
		b.loft({ ring(11.4f, 59.6f), ring(12.6f, 59.4f), ring(11.6f, 61.4f), ring(10.6f, 61.2f) }, false, false);
	}
	Ring wire;
	for (int i = 0; i <= 16; ++i)
	{
		const float a = 6.2831853f * static_cast<float>(i) / 16.0f;
		wire.push_back({ 30.6f * std::cos(a), 30.6f * std::sin(a), 21.2f });
	}
	coils(b, wire, 3.6f);
	for (float s : { -1.0f, 1.0f })
	{
		for (P2 p : { P2{ -17.0f, 24.6f }, P2{ 0.0f, 30.4f }, P2{ 17.0f, 24.6f } })
		{
			const V3 at = { s * p.y, p.x, 0.0f }, d = { p.x == 0.0f ? 0.0f : -s * (p.x > 0.0f ? 4.6f : -4.6f), 7.0f, 0.0f };
			sandbags(b, at - d, at + d);
		}
		coils(b, { { s * 24.0f, -21.0f, 3.2f }, { s * 31.0f, -7.4f, 3.2f }, { s * 31.0f, 7.4f, 3.2f }, { s * 24.0f, 21.0f, 3.2f } }, 3.4f);
	}
	flagOfTheirs(b, { 0.0f, 0.1f, 72.6f });
}

// The halls round the court: red walls on a terrace behind a marble rail, one blue roof.
struct Hall
{
	P2 mid, wall, court;     // of the walls and of the terrace: half as wide and long
	float floor, eaves;      // how high the terrace is, how high the walls
	Eaves roof;
	std::vector<float> stairsFront, stairsBack; // where, along y
	int bays;                // of the open front
	bool backOpen;
};
void templeHall(Builder &b, const Hall &h)
{
	const Line court = planOf({ 0.0f, 0.0f }, h.court);
	terrace(b, court, 0.0f, h.floor);
	const float x = h.court.x, y = h.court.y, wide = 4.3f, reach = 8.4f;
	const WallSide out[2] = { sideOf(Front, -x, x, -y, y), sideOf(Back, -x, x, -y, y) };
	for (int side = 0; side < 2; ++side) // rails with gaps for the stairs
	{
		const WallSide &s = out[side];
		float from = 0.6f;
		for (float at : side ? h.stairsBack : h.stairsFront)
		{
			const float a = side ? y - at : at + y;
			balustrade(b, s.at(from, h.floor, -0.7f), s.at(a - wide, h.floor, -0.7f), 3.4f);
			steps(b, s, a - wide, a + wide, reach, 0.0f, h.floor, 5);
			for (float k : { -1.0f, 1.0f })
				balustrade(b, s.at(a + k * (wide - 0.55f), 0.7f, reach), s.at(a + k * (wide - 0.55f), h.floor + 0.5f, 0.0f), 2.9f, 4.6f);
			from = a + wide;
		}
		balustrade(b, s.at(from, h.floor, -0.7f), s.at(s.width - 0.6f, h.floor, -0.7f), 3.4f);
	}
	for (Facing f : { Left, Right })
	{
		const WallSide s = sideOf(f, -x, x, -y, y);
		balustrade(b, s.at(0.7f, h.floor, -0.6f), s.at(s.width - 0.7f, h.floor, -0.6f), 3.4f);
	}
	// The walls: whole at the ends, an open hall in front with columns before its doors.
	const WallSide front = wallOf(Front, h.mid, h.wall), back = wallOf(Back, h.mid, h.wall), left = wallOf(Left, h.mid, h.wall), right = wallOf(Right, h.mid, h.wall);
	const float z0 = h.floor, z1 = h.eaves, beam = z1 - 3.4f, w = front.width, end = 5.4f;
	const Line inner = rect(h.mid.x - h.wall.x + (h.backOpen ? 4.0f : 0.0f), h.mid.x + h.wall.x - 4.0f, h.mid.y - h.wall.y, h.mid.y + h.wall.y);
	b.tint = kMarble;
	courses(b, { flat(grown(inner, 0.5f), z0 - 0.1f), flat(grown(inner, 0.5f), z0 + 0.9f), flat(inner, z0 + 1.1f) });
	b.tint = kPalaceRed;
	courses(b, { flat(inner, z0), flat(inner, z1 + 1.0f) });
	for (int side = 0; side < (h.backOpen ? 2 : 1); ++side)
	{
		const WallSide &s = side ? back : front;
		openFront(b, s, end, h.bays, z0, z1, beam);
		paintedBeam(b, s, 0.2f, w - 0.2f, beam, z1, static_cast<int>(w / 6.0f));
	}
	for (const WallSide *s : { &left, &right })
		paintedBeam(b, *s, 0.2f, s->width - 0.2f, beam, z1, 6);
	if (!h.backOpen)
		paintedBeam(b, back, 0.2f, w - 0.2f, beam, z1, static_cast<int>(w / 6.0f));
	tiledRoof(b, h.roof, kBlueGlaze, h.wall, z1 - 0.2f);
}
void frontHall(Builder &b)
{
	begin(b);
	b.gives(18.0f, 28.0f, 20.0f);
	b.gives(-16.0f, -30.0f, 20.0f);
	b.gives(16.0f, -8.0f, 14.0f);
	Eaves r;
	r.mid = { 0.0f, 0.0f }; r.eave = { 24.4f, 43.4f }; r.top = { 0.0f, 23.0f }; r.z0 = 22.6f; r.z1 = 36.0f;
	r.lift = 4.6f; r.reach = 13.0f; r.flare = 3.0f; r.sag = 0.42f;
	templeHall(b, { { 0.0f, 0.0f }, { 19.0f, 36.8f }, { 21.8f, 41.7f }, 5.2f, 22.0f, r, { -19.0f, 0.0f, 19.0f }, { -19.0f, 0.0f, 19.0f }, 5, true });

	const Line band = rect(-12.0f, 12.0f, -33.5f, 33.5f);
	roofBand(b, band, 27.8f, 1.4f);
	for (float s : { -1.0f, 1.0f })
	{
		coils(b, { { s * 19.6f, -32.0f, 25.0f }, { s * 19.6f, 32.0f, 25.0f } }, 3.6f);
		for (P2 y : { P2{ -26.8f, -15.0f }, P2{ -4.0f, 4.0f }, P2{ 15.0f, 26.8f } })
			sandbags(b, { s * 29.4f, y.x, 0.0f }, { s * 29.4f, y.y, 0.0f });
		coils(b, { { s * 27.6f, -14.6f, 0.4f }, { s * 27.6f, -4.6f, 0.4f } }, 3.4f);
		coils(b, { { s * 27.6f, 4.6f, 0.4f }, { s * 27.6f, 14.6f, 0.4f } }, 3.4f);
	}
	flagOfTheirs(b, { 4.6f, 11.3f, 27.4f });
}
void sideHall(Builder &b)
{
	begin(b);
	b.gives(16.0f, 38.0f, 20.0f);
	b.gives(14.0f, -36.0f, 20.0f);
	b.gives(-17.0f, 6.0f, 17.0f);
	Eaves r;
	r.mid = { 0.6f, 0.0f }; r.eave = { 23.4f, 67.6f }; r.top = { 0.0f, 57.4f }; r.z0 = 22.6f; r.z1 = 36.2f; r.hip = 0.45f;
	r.lift = 4.4f; r.reach = 12.0f; r.flare = 2.9f; r.sag = 0.42f;
	templeHall(b, { { 0.0f, 0.0f }, { 17.6f, 60.6f }, { 20.6f, 65.5f }, 5.2f, 22.0f, r, { 0.0f }, {}, 8, false });

	const Line band = rect(-13.0f, 14.0f, -59.6f, 59.6f);
	roofBand(b, band, 26.6f, 1.2f);
	for (float s : { -1.0f, 1.0f })
		coils(b, { { s * 18.8f + 0.4f, -52.0f, 24.8f }, { s * 18.8f + 0.4f, 52.0f, 24.8f } }, 3.6f);
	for (float s : { -1.0f, 1.0f })
	{
		sandbags(b, { 23.4f, s * 7.6f, 0.0f }, { 23.4f, s * 63.0f, 0.0f });
		coils(b, { { 23.4f, s * 8.0f, 3.6f }, { 23.4f, s * 63.0f, 3.6f } }, 3.2f);
	}
	sandbags(b, { 30.4f, -6.0f, 0.0f }, { 30.4f, 6.0f, 0.0f });
	sandbags(b, { -23.0f, -61.0f, 0.0f }, { -23.0f, 61.0f, 0.0f });
	flagOfTheirs(b, { 8.6f, 12.9f, 26.0f });
}
// The gate of the court: three round doorways through a red wall, the middle one shut.
void courtGate(Builder &b)
{
	begin(b);
	b.gives(11.0f, 18.0f, 14.0f);
	b.gives(-11.0f, -18.0f, 14.0f);
	const P2 mid = { 0.2f, 0.3f }, half = { 11.6f, 23.4f };
	const Line plan = planOf(mid, half);
	b.tint = kPalaceRed;
	courses(b, { flat(plan, 0.0f), flat(plan, 18.4f) });
	b.tint = kMarble;
	courses(b, { flat(grown(plan, 0.7f), -0.2f), flat(grown(plan, 0.7f), 0.9f), flat(grown(plan, 0.1f), 1.2f) });
	for (int i = 0; i < 4; ++i)
	{
		const WallSide s = wallOf(static_cast<Facing>(i), mid, half);
		paintedBeam(b, s, 0.1f, s.width - 0.1f, 15.6f, 18.4f, (i & 1) ? 3 : 6);
		if (i & 1)
		{
			balustrade(b, s.at(0.2f, 0.9f, 0.35f), s.at(s.width - 0.2f, 0.9f, 0.35f), 3.4f, 3.8f);
			continue;
		}
		const float m = s.width * 0.5f;
		for (float a : { -14.4f, 0.0f, 14.4f })
			roundDoor(b, s, m + a, 0.9f, 7.0f, 12.0f, a == 0.0f, { 0.52f, 0.41f, 0.17f, 0.7f, 0.0f, Bare }, { 0.27f, 0.135f, 0.07f, 0.7f, 0.0f, Wood }, a != 0.0f);
		for (P2 a : { P2{ 0.2f, m - 19.2f }, P2{ m - 9.8f, m - 4.6f }, P2{ m + 4.6f, m + 9.8f }, P2{ m + 19.2f, s.width - 0.2f } })
			balustrade(b, s.at(a.x, 0.9f, 0.35f), s.at(a.y, 0.9f, 0.35f), 3.4f, 3.8f);
		b.tint = kMarble;
		for (float a : { -14.4f, 0.0f, 14.4f })
			b.plaque(s.at(m + a, 0.45f), s.right, kUp, 8.6f, 1.0f, 2.4f);
	}
	Eaves r;
	r.mid = mid; r.eave = { 15.9f, 29.4f }; r.top = { 0.0f, 15.2f }; r.z0 = 18.8f; r.z1 = 27.9f;
	r.lift = 3.2f; r.reach = 9.0f; r.flare = 1.1f; r.sag = 0.42f; r.pitch = 2.7f;
	tiledRoof(b, r, kBlueGlaze, half, 18.2f, 0.8f);

	const Line band = rect(-8.4f, 9.0f, -23.2f, 23.4f);
	roofBand(b, band, 21.6f, 1.0f);
	for (float s : { -1.0f, 1.0f })
	{
		coils(b, { { s * 12.0f, -22.0f, 21.4f }, { s * 12.0f, 22.0f, 21.4f } }, 3.4f);
		sandbags(b, { s * 15.8f, -22.0f, 0.0f }, { s * 15.8f, 22.0f, 0.0f });
		coils(b, { { s * 15.8f, -21.0f, 3.4f }, { s * 15.8f, 21.0f, 3.4f } }, 3.2f);
	}
	flagOfTheirs(b, { 2.8f, 10.3f, 17.7f });
}
// The wall round the court: a stone foot, red plaster, a small roof. One end is cut slantwise: there the next one turns off.
void courtWall(Builder &b)
{
	begin(b);
	const float x0 = -50.8f, mitre = 48.15f;
	auto length3 = [&](const Line &half, Tint t) { // its cross section, the right half of it, from the bottom up
		Line all = half;
		for (size_t i = half.size(); i-- > 0u;)
			if (std::fabs(half[i].x) > 0.01f)
				all.push_back({ -half[i].x, half[i].y });
		Ring a, c;
		for (P2 p : all)
		{
			a.push_back({ x0, p.x, p.y });
			c.push_back({ mitre - p.x * 0.946f, p.x, p.y });
		}
		b.tint = t;
		b.block({ a, c });
	};
	length3({ { 2.75f, -0.2f }, { 2.75f, 1.7f }, { 2.4f, 2.1f } }, { 0.46f, 0.47f, 0.47f, 0.85f, 0.0f, Stone });
	length3({ { 2.2f, 2.0f }, { 2.2f, 10.6f } }, kPalaceRed);
	length3({ { 2.35f, 9.7f }, { 2.35f, 10.1f } }, kGilding);
	length3({ { 2.45f, 10.4f }, { 2.45f, 11.1f }, { 2.65f, 11.3f }, { 2.65f, 11.8f } }, kBeamGreen);
	length3({ { 2.8f, 11.6f }, { 2.8f, 11.95f }, { 1.3f, 12.9f }, { 0.5f, 13.9f } }, kBlueGlaze.bed);
	length3({ { 0.75f, 13.2f }, { 0.75f, 14.1f }, { 0.55f, 14.3f }, { 0.55f, 14.7f } }, kBlueGlaze.ridge);
	const float pitch = 2.03f;
	for (float s : { -1.0f, 1.0f }) // its rows of tiles
	{
		const int n = static_cast<int>((mitre - s * 2.75f * 0.946f - x0 - 0.4f) / pitch);
		for (int kind = 0; kind < 3; ++kind)
		{
			b.stamps.clear();
			for (int i = kind; i <= n; i += 3)
				b.stamps.push_back({ b.part, kFore * (pitch * static_cast<float>(i - kind)) });
			b.tint = shaded(kBlueGlaze.tile, 0.88f + 0.10f * static_cast<float>(kind));
			const float x = x0 + 0.7f + pitch * static_cast<float>(kind);
			const V3 side = kFore * (-s * 0.62f), up = unit(V3{ 0.0f, s * 0.6f, 0.8f });
			rib(b, { { x, s * 2.8f, 11.95f }, { x, s * 1.3f, 12.9f }, { x, s * 0.5f, 13.9f } }, { side, side, side }, { up, up, up }, 0.42f);
		}
	}
	b.use(kBlueGlaze.tile);
}
// Two lanterns of the court. The large one: five sides of paper and red slats under a tiled hat.
void courtLantern(Builder &b)
{
	begin(b);
	auto ring = [&](float r, float z, float turn = 0.0f) { Ring o; for (int i = 0; i < 5; ++i) { const float a = 1.2566371f * static_cast<float>(i) + turn; o.push_back({ r * std::cos(a), r * std::sin(a), z }); } return o; };
	b.tint = kMarble;
	b.loft({ ring(3.7f, -0.1f), ring(3.7f, 0.6f), ring(3.4f, 0.8f) }, false, true);
	b.tint = { 0.62f, 0.43f, 0.20f, 0.6f, 0.0f, Bare };
	b.loft({ ring(3.0f, 0.7f), ring(3.0f, 9.0f) }, false, false);
	b.tint = kColumnRed;
	for (P2 z : { P2{ 0.7f, 1.2f }, P2{ 2.6f, 3.0f }, P2{ 8.3f, 9.2f } })
		b.loft({ ring(3.15f, z.x), ring(3.15f, z.y) }, false, true);
	for (int i = 0; i < 5; ++i)
	{
		const float a = 1.2566371f * (static_cast<float>(i) + 0.5f), q = a + 0.6283185f, far = 3.0f * 0.809f;
		const V3 out = { std::cos(a), std::sin(a), 0.0f }, right = cross(kUp, out), post = { 3.1f * std::cos(q), 3.1f * std::sin(q), 0.6f };
		b.tint = kColumnRed;
		b.rod(post, post + kUp * 8.6f, 0.34f, 5);
		b.tint = { 0.70f, 0.66f, 0.55f, 0.7f, 0.0f, Bare };
		b.plaque(out * far + kUp * 1.9f, right, kUp, 2.6f, 1.1f, 0.1f);
		b.tint = { 0.82f, 0.62f, 0.28f, 0.6f, 0.0f, Bare };
		sheet(b, out * (far + 0.04f) + kUp * 5.6f, right, kUp, 2.8f, 5.0f);
		b.tint = kDoorRed;
		for (float x : { -0.9f, -0.3f, 0.3f, 0.9f })
			sheet(b, out * (far + 0.09f) + right * x + kUp * 5.6f, right, kUp, 0.14f, 5.2f);
		for (float z : { 4.2f, 5.6f, 7.0f })
			sheet(b, out * (far + 0.1f) + kUp * z, right, kUp, 2.9f, 0.14f);
		lit(b, out * (far + 0.05f) + kUp * 5.6f, right, kUp, 2.8f, 5.0f);
	}
	auto hat = [&](float r, float z) { return ring(r, z); };
	b.tint = kBlueGlaze.board;
	b.loft({ hat(3.2f, 8.9f), hat(4.3f, 9.4f) }, false, false);
	b.tint = kBlueGlaze.bed;
	b.loft({ hat(4.2f, 9.35f), hat(4.2f, 9.7f), hat(2.6f, 10.6f), hat(1.0f, 12.0f), hat(0.5f, 12.2f) }, false, true);
	b.tint = kBlueGlaze.tile;
	for (int i = 0; i < 5; ++i)
	{
		const float a = 1.2566371f * (static_cast<float>(i) + 0.5f), q = a + 0.6283185f;
		const V3 out = { std::cos(a), std::sin(a), 0.0f }, right = cross(kUp, out), up = unit(out * 0.45f + kUp);
		for (float x : { -1.4f, -0.5f, 0.5f, 1.4f })
		{
			const float k = std::fabs(x) > 1.0f ? 0.5f : 1.0f;
			const V3 p0 = out * (4.2f * 0.809f) + right * x + kUp * 9.7f, p1 = out * (mix(4.2f, 2.6f, k) * 0.809f) + right * (x * mix(1.0f, 0.8f, k)) + kUp * mix(9.7f, 10.6f, k), side = right * 0.3f;
			rib(b, { p0, p1 }, { side, side }, { up, up }, 0.22f);
		}
		const V3 d = { std::cos(q), std::sin(q), 0.0f };
		ridge(b, { d * 0.8f + kUp * 12.0f, d * 2.6f + kUp * 10.65f, d * 4.0f + kUp * 9.75f, d * 4.5f + kUp * 10.1f }, 0.5f, 0.45f, 0.5f);
	}
	b.tint = kPureGold;
	b.turned({ 0.0f, 0.0f, 12.0f }, { 0.0f, 0.0f, 13.0f }, { { 0.0f, 0.6f }, { 0.4f, 0.7f }, { 0.8f, 0.4f }, { 1.0f, 0.1f } }, 6);
}
// The small one: a red box of light on a thin foot.
void courtLight(Builder &b)
{
	begin(b);
	b.tint = { 0.13f, 0.12f, 0.11f, 0.6f, 0.2f };
	for (V3 d : { V3{ 1.0f, 0.0f, 0.0f }, V3{ 0.0f, 1.0f, 0.0f } })
	{
		b.plaque(cross(kUp, d) * 0.16f, d, kUp, { { -2.1f, 0.0f }, { 2.1f, 0.0f }, { 1.9f, 0.6f }, { 0.35f, 2.3f }, { -0.35f, 2.3f }, { -1.9f, 0.6f } }, 0.32f);
	}
	b.turned({ 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 5.6f }, { { 0.0f, 0.42f }, { 1.0f, 0.26f } }, 6);
	auto box = [&](Tint t, float w, float z0, float z1, float bevel) { b.tint = t; b.box(-w, w, -w, w, z0, z1, bevel); };
	box(kPureGold, 0.95f, 5.3f, 5.7f, 0.08f);
	box(kColumnRed, 1.4f, 5.6f, 10.2f, 0.12f);
	box(kGilding, 1.48f, 6.1f, 6.5f, 0.04f);
	box(kGilding, 1.48f, 9.3f, 9.7f, 0.04f);
	b.tint = kBlueGlaze.ridge;
	b.block({ flat(rect(-1.75f, 1.75f, -1.75f, 1.75f), 10.1f), flat(rect(-1.75f, 1.75f, -1.75f, 1.75f), 10.4f), flat(rect(-0.6f, 0.6f, -0.6f, 0.6f), 11.0f) });
	for (int i = 0; i < 4; ++i)
	{
		const WallSide s = sideOf(static_cast<Facing>(i), -1.4f, 1.4f, -1.4f, 1.4f);
		b.tint = { 0.80f, 0.70f, 0.47f, 0.6f, 0.0f, Bare };
		sheet(b, s.at(1.4f, 7.9f, 0.05f), s.right, kUp, 1.3f, 2.4f);
		lit(b, s.at(1.4f, 7.9f, 0.07f), s.right, kUp, 1.3f, 2.4f);
		b.tint = kDoorRed;
		sheet(b, s.at(1.4f, 7.9f, 0.09f), s.right, kUp, 0.16f, 2.4f);
		sheet(b, s.at(1.4f, 7.9f, 0.10f), s.right, kUp, 1.3f, 0.16f);
	}
}
// The round terrace the temple stands on: three steps of it behind marble rails, stairs from six sides.
void roundTerrace(Builder &b)
{
	begin(b);
	const P2 mid = { 0.0f, 1.0f };
	const float r[3] = { 99.0f, 84.0f, 68.5f }, deck[4] = { 0.0f, 4.7f, 9.4f, 14.1f };
	const float way[6] = { 0.0f, 0.942f, 1.5708f, 2.234f, 3.1415927f, 4.712389f }, half = 6.2f;
	const int n = 72;
	auto ring = [&](float radius, float z) { return flat(around(mid.x, mid.y, radius, n), z); };
	const V3 c = { mid.x, mid.y, 0.0f };
	for (int t = 0; t < 3; ++t)
	{
		const float z0 = deck[t], z1 = deck[t + 1], h = z1 - z0;
		b.tint = kMarble;
		b.loft({ ring(r[t] + 0.5f, z0 - 0.2f), ring(r[t] + 0.5f, z0 + 0.9f), ring(r[t], z0 + 1.2f) }, false, false);
		b.tint = kMarbleSlab;
		b.loft({ ring(r[t], z0 + 1.1f), ring(r[t], z0 + h * 0.78f) }, false, false);
		b.tint = kMarble;
		b.loft({ ring(r[t], z0 + h * 0.77f), ring(r[t] + 0.7f, z0 + h * 0.88f), ring(r[t] + 0.7f, z1 + 0.05f), ring(r[t] - 2.0f, z1 + 0.06f) }, false, false);
		b.tint = { 0.64f, 0.48f, 0.38f, 0.85f, 0.0f, Brick, 0.46f, 0.36f, 0.30f }; // paved with warm tiles, sector by sector
		if (t < 2)
			for (int i = 0; i < 8; ++i)
			{
				Ring piece;
				const int k = n / 8;
				const Ring far = ring(r[t], z1), near = ring(r[t + 1], z1);
				for (int q = 0; q <= k; ++q)
					piece.push_back(far[static_cast<size_t>((i * k + q) % n)]);
				for (int q = k; q >= 0; --q)
					piece.push_back(near[static_cast<size_t>((i * k + q) % n)]);
				++b.shape;
				b.face(piece);
			}
		else
		{
			++b.shape;
			b.face(ring(r[t], z1));
			b.tint = kMarbleSlab;
			++b.shape;
			b.face(ring(24.0f, z1 + 0.12f));
			b.tint = kMarble; // a ring of white stone round the middle
			b.loft({ ring(25.6f, z1), ring(25.4f, z1 + 0.3f), ring(23.8f, z1 + 0.3f), ring(23.6f, z1 + 0.1f) }, false, false);
		}
		// Its rail, between the stairs.
		for (int i = 0; i < 6; ++i)
		{
			const float a0 = way[i] + (half + 0.3f) / r[t], a1 = (i < 5 ? way[i + 1] : way[0] + 6.2831853f) - (half + 0.3f) / r[t];
			const int posts = std::max(static_cast<int>(std::lround((a1 - a0) * r[t] / 6.4f)), 1);
			const float d = (a1 - a0) / static_cast<float>(posts), far = r[t] - 0.6f;
			auto at = [&](float a, float z) { return c + V3{ far * std::cos(a), far * std::sin(a), z }; };
			b.tint = kMarble;
			for (int k = 0; k <= posts; ++k)
			{
				const float a = a0 + d * static_cast<float>(k);
				const V3 out = { std::cos(a), std::sin(a), 0.0f }, side = cross(kUp, out);
				auto ring4 = [&](float s, float z) { const V3 p = at(a, z); return Ring{ p + out * s - side * s, p + out * s + side * s, p - out * s + side * s, p - out * s - side * s }; };
				b.loft({ ring4(0.55f, z1), ring4(0.55f, z1 + 3.5f), ring4(0.75f, z1 + 3.7f), ring4(0.4f, z1 + 4.6f) }, false, true);
				if (k == posts)
					break;
				auto bar = [&](float low, float high, float w) {
					auto end = [&](float q) { const V3 o = V3{ std::cos(q), std::sin(q), 0.0f } * w; return Ring{ at(q, z1 + low) - o, at(q, z1 + low) + o, at(q, z1 + high) + o, at(q, z1 + high) - o }; };
					b.block({ end(a), end(a + d) }, false, false);
				};
				bar(2.7f, 3.3f, 0.36f);
				bar(0.0f, 1.9f, 0.24f);
			}
		}
		for (float a : way)
		{
			const V3 out = { std::cos(a), std::sin(a), 0.0f }, right = cross(kUp, out);
			const WallSide s = { c + out * (r[t] - 0.4f) - right * half, right, half * 2.0f };
			const float reach = t ? 9.8f : 8.6f;
			steps(b, s, 0.0f, half * 2.0f, reach, z0, z1, 6);
			for (float k : { 0.55f, half * 2.0f - 0.55f })
				balustrade(b, s.at(k, z0 + 0.7f, reach), s.at(k, z1 + 0.5f, 0.0f), 3.0f, 5.4f);
		}
	}
}

// ---- The palace ----

// The upper part of its buildings: painted beams over the wall, a roof all round, a low storey of beams, the great roof on it.
struct Storeys
{
	P2 mid, wall, drum;
	float beam, eaves, top;  // where the beams of the wall begin and end, where those of the storey end
	Eaves low, high;
};
void twoRoofs(Builder &b, const Storeys &s, const Glaze &g, float beasts)
{
	for (int i = 0; i < 4; ++i)
	{
		const WallSide w = wallOf(static_cast<Facing>(i), s.mid, s.wall), d = wallOf(static_cast<Facing>(i), s.mid, s.drum);
		paintedBeam(b, w, 0.1f, w.width - 0.1f, s.beam, s.eaves, std::max(static_cast<int>(w.width / 6.2f), 2));
		paintedBeam(b, d, 0.1f, d.width - 0.1f, s.low.z1 + 0.4f, s.top - 0.2f, std::max(static_cast<int>(d.width / 6.2f), 2));
	}
	b.tint = kBeamGreen;
	courses(b, { flat(planOf(s.mid, s.drum), s.low.z1 - 1.0f), flat(planOf(s.mid, s.drum), s.top + 0.6f) });
	tiledRoof(b, s.low, g, s.wall, s.eaves - 0.2f, beasts * 0.9f);
	tiledRoof(b, s.high, g, s.drum, s.top - 0.2f, beasts);
}
// The tower at the corners of its wall.
void cornerTower(Builder &b)
{
	begin(b);
	b.gives(20.0f, 14.0f, 18.0f);
	b.gives(-20.0f, -14.0f, 18.0f);
	const P2 mid = { 0.0f, 0.0f }, half = { 20.0f, 20.0f };
	terrace(b, planOf(mid, { 23.2f, 23.2f }), 0.0f, 11.2f);
	b.tint = kPalaceRed;
	courses(b, { flat(planOf(mid, half), 11.0f), flat(planOf(mid, half), 28.0f) });
	b.tint = kMarble;
	courses(b, { flat(grown(planOf(mid, half), 0.6f), 11.0f), flat(grown(planOf(mid, half), 0.6f), 12.2f), flat(planOf(mid, half), 12.5f) });
	for (int i = 0; i < 4; ++i)
	{
		const WallSide s = wallOf(static_cast<Facing>(i), mid, half);
		if (i == 0)
			latticeDoors(b, s, 14.4f, 25.6f, 12.3f, 22.4f, 4, 0.0f);
		for (float a : { 7.0f, 33.0f, i == 0 ? -1.0f : 20.0f })
			if (a > 0.0f)
			{
				b.tint = kGilding;
				b.plaque(s.at(a, 18.2f), s.right, kUp, 7.0f, 6.6f, 0.2f);
				latticeDoors(b, s, a - 3.1f, a + 3.1f, 15.3f, 21.1f, 2, 0.1f, kDoorRed, a > 10.0f);
			}
		columns(b, s.at(0.0f, 11.6f), {}, 1, 1.1f, 12.2f);
	}
	Storeys t = { mid, half, { 14.0f, 17.0f }, 23.0f, 27.4f, 44.0f, {}, {} };
	t.low.mid = t.high.mid = mid;
	t.low.eave = { 24.6f, 28.8f }; t.low.top = t.drum; t.low.z0 = 28.2f; t.low.z1 = 38.4f; t.low.lift = 3.6f; t.low.reach = 12.0f; t.low.flare = 1.8f; t.low.sag = 0.35f; t.low.pitch = 2.7f;
	t.high.eave = { 19.2f, 23.6f }; t.high.top = { 0.0f, 18.4f }; t.high.z0 = 44.8f; t.high.z1 = 63.0f; t.high.hip = 0.55f; t.high.lift = 3.4f; t.high.reach = 11.0f; t.high.flare = 1.4f; t.high.sag = 0.5f; t.high.pitch = 2.7f;
	twoRoofs(b, t, kYellowGlaze, 0.8f);

	roofBand(b, planOf(mid, { 17.0f, 20.6f }), 36.2f);
	roofBand(b, planOf(mid, { 9.0f, 19.0f }), 52.8f);
	coils(b, [] { Ring r = flat(rect(-22.0f, 22.0f, -25.0f, 25.0f), 31.4f); r.push_back(r[0]); return r; }(), 3.4f);
	flagOfTheirs(b, { 7.2f, -0.5f, 47.8f });
}
// The hall over its gate: a terrace of two steps, three stairs in front and one behind, a long open front.
void palaceGate(Builder &b)
{
	begin(b);
	b.gives(24.0f, 60.0f, 24.0f);
	b.gives(24.0f, -60.0f, 24.0f);
	b.gives(-24.0f, 40.0f, 24.0f);
	const P2 mid = { 0.0f, 0.0f }, half = { 25.0f, 75.0f }, court = { 30.4f, 79.0f };
	const float z0 = 11.6f, z1 = 36.0f, beam = 31.6f;
	terrace(b, planOf(mid, { 34.8f, 83.4f }), 0.0f, 5.7f);
	terrace(b, planOf(mid, court), 5.6f, z0);
	const WallSide out[2] = { wallOf(Front, mid, court), wallOf(Back, mid, court) };
	struct Stair { float at, half; };
	for (int side = 0; side < 2; ++side)
	{
		const WallSide &s = out[side];
		float from = 0.7f;
		for (const Stair &t : side ? std::vector<Stair>{ { 0.0f, 7.7f } } : std::vector<Stair>{ { -18.4f, 5.5f }, { 0.0f, 7.7f }, { 18.4f, 5.5f } })
		{
			const float a = side ? court.y - t.at : t.at + court.y;
			balustrade(b, s.at(from, z0, -0.8f), s.at(a - t.half, z0, -0.8f), 3.2f, 6.4f);
			steps(b, s, a - t.half, a + t.half, 25.6f, 0.0f, z0, 12);
			for (float k : { -1.0f, 1.0f })
				balustrade(b, s.at(a + k * (t.half - 0.55f), 0.7f, 25.8f), s.at(a + k * (t.half - 0.55f), z0 + 0.5f, 0.0f), 2.9f, 6.2f);
			from = a + t.half;
		}
		balustrade(b, s.at(from, z0, -0.8f), s.at(s.width - 0.7f, z0, -0.8f), 3.2f, 6.4f);
	}
	for (Facing f : { Left, Right })
	{
		const WallSide s = wallOf(f, mid, court);
		balustrade(b, s.at(0.7f, z0, -0.8f), s.at(s.width - 0.7f, z0, -0.8f), 3.2f, 6.4f);
	}
	const Line inner = rect(-half.x, half.x - 5.0f, -half.y, half.y);
	b.tint = kMarble;
	courses(b, { flat(grown(inner, 0.5f), z0 - 0.1f), flat(grown(inner, 0.5f), z0 + 1.0f), flat(inner, z0 + 1.2f) });
	b.tint = kPalaceRed;
	courses(b, { flat(inner, z0), flat(inner, z1 + 0.6f) });
	openFront(b, wallOf(Front, mid, half), 9.0f, 7, z0, z1, beam, 5.0f);
	const WallSide back = wallOf(Back, mid, half);
	b.tint = kGilding;
	b.plaque(back.at(75.0f, z0 + 7.6f), back.right, kUp, 13.4f, 15.6f, 0.3f);
	latticeDoors(b, back, 69.0f, 81.0f, z0 + 0.3f, z0 + 14.8f, 4, 0.25f);
	Spots panes;
	for (float a : { 14.0f, 34.0f, 54.0f, 96.0f, 116.0f, 136.0f })
		panes.push_back({ a, 0.0f });
	for (P2 p : panes)
	{
		b.tint = kGilding;
		b.plaque(back.at(p.x, 23.0f), back.right, kUp, 8.8f, 8.4f, 0.2f);
		latticeDoors(b, back, p.x - 4.0f, p.x + 4.0f, 19.2f, 26.8f, 3, 0.1f, kDoorRed, p.x > 40.0f && p.x < 120.0f);
	}
	Storeys t = { mid, half, { 16.4f, 66.4f }, beam, z1, 53.8f, {}, {} };
	t.low.mid = t.high.mid = mid;
	t.low.eave = { 33.4f, 84.4f }; t.low.top = t.drum; t.low.z0 = 36.8f; t.low.z1 = 48.0f; t.low.lift = 3.8f; t.low.reach = 14.0f; t.low.flare = 2.4f; t.low.sag = 0.35f; t.low.pitch = 4.2f;
	t.high.eave = { 24.4f, 75.4f }; t.high.top = { 0.0f, 65.4f }; t.high.z0 = 54.6f; t.high.z1 = 75.0f; t.high.hip = 0.55f; t.high.lift = 3.8f; t.high.reach = 13.0f; t.high.flare = 1.8f; t.high.sag = 0.5f; t.high.pitch = 4.2f;
	twoRoofs(b, t, kYellowGlaze, 1.0f);

	roofBand(b, planOf(mid, { 20.4f, 70.6f }), 45.4f);
	roofBand(b, planOf(mid, { 10.8f, 66.0f }), 64.8f);
	for (float s : { -1.0f, 1.0f })
	{
		coils(b, { { s * 28.6f, -70.0f, 40.2f }, { s * 28.6f, 70.0f, 40.2f } }, 3.8f);
		coils(b, { { 32.6f, s * 27.0f, 6.2f }, { 32.6f, s * 80.0f, 6.2f } }, 3.8f);
		sandbags(b, { 58.6f, s * 10.0f, 0.0f }, { 58.6f, s * 24.0f, 0.0f });
		sandbags(b, { 40.0f, s * 28.0f, 0.0f }, { 54.0f, s * 28.0f, 0.0f });
		sandbags(b, { -40.0f, s * 11.4f, 0.0f }, { -56.0f, s * 11.4f, 0.0f });
	}
	sandbags(b, { 58.8f, -6.4f, 0.0f }, { 58.8f, 6.4f, 0.0f });
	sandbags(b, { -58.4f, -7.0f, 0.0f }, { -58.4f, 7.0f, 0.0f });
	flagOfTheirs(b, { 7.2f, 26.6f, 61.4f });
}
// A length of its wall, a covered way: closed along both sides, open at its ends, where the next one stands.
void palaceWall(Builder &b)
{
	begin(b);
	b.gives(13.0f, 40.0f, 18.0f);
	b.gives(-13.0f, -40.0f, 18.0f);
	const P2 mid = { 0.0f, -0.2f }, half = { 13.0f, 70.8f };
	terrace(b, planOf(mid, { 15.7f, 70.9f }), 0.0f, 12.0f);
	const Line plan = planOf(mid, { half.x, half.y - 5.0f });
	b.tint = kPalaceRed;
	courses(b, { flat(plan, 11.8f), flat(plan, 26.6f) });
	b.tint = kMarble;
	courses(b, { flat(grown(planOf(mid, half), 0.0f), 11.9f), flat(planOf(mid, half), 12.5f) }, true);
	for (Facing f : { Front, Back })
	{
		const WallSide s = wallOf(f, mid, half);
		b.tint = kPalaceRed;
		for (float a : { 0.0f, s.width - 5.1f })
			b.block({ { s.at(a, 12.0f, -1.4f), s.at(a, 12.0f), s.at(a + 5.1f, 12.0f), s.at(a + 5.1f, 12.0f, -1.4f) }, { s.at(a, 26.4f, -1.4f), s.at(a, 26.4f), s.at(a + 5.1f, 26.4f), s.at(a + 5.1f, 26.4f, -1.4f) } }, false, true);
		paintedBeam(b, s, 0.1f, s.width - 0.1f, 22.8f, 26.2f, 23);
		columns(b, s.at(0.4f + 17.6f, 11.9f, 0.1f), s.right * 17.6f, 7, 0.75f, 11.4f);
		for (int i = 0; i < 8; i += 1)
		{
			const float a = 9.2f + 17.6f * static_cast<float>(i);
			b.tint = kGilding;
			b.plaque(s.at(a, 17.8f), s.right, kUp, 6.4f, 5.4f, 0.2f);
			latticeDoors(b, s, a - 2.8f, a + 2.8f, 15.5f, 20.1f, 2, 0.1f, kDoorRed, i % 3 == 1);
		}
	}
	for (Facing f : { Left, Right }) // the open ends
	{
		const WallSide s = wallOf(f, mid, half);
		WallSide in = s;
		in.from = s.at(0.0f, 0.0f, -5.0f);
		latticeDoors(b, in, 7.0f, s.width - 7.0f, 12.6f, 21.6f, 4, 0.05f);
		b.tint = kBeamGreen;
		b.block({ { s.at(0.0f, 22.6f, -5.2f), s.at(0.0f, 22.6f), s.at(s.width, 22.6f), s.at(s.width, 22.6f, -5.2f) }, { s.at(0.0f, 26.4f, -5.2f), s.at(0.0f, 26.4f), s.at(s.width, 26.4f), s.at(s.width, 26.4f, -5.2f) } });
		paintedBeam(b, s, 0.1f, s.width - 0.1f, 22.8f, 26.2f, 4, -0.3f);
		columns(b, s.at(1.6f, 12.2f, -1.9f), s.right * (s.width - 3.2f), 2, 1.2f, 10.6f);
	}
	Eaves r;
	r.mid = mid; r.eave = { 15.4f, 70.7f }; r.top = { 0.0f, 70.7f }; r.z0 = 26.8f; r.z1 = 33.2f; r.hip = 0.001f;
	r.lift = 0.0f; r.reach = 10.0f; r.flare = 0.0f; r.sag = 0.3f; r.pitch = 2.95f;
	tiledRoof(b, r, kYellowGlaze, half, 26.2f, 0.0f);

	for (float s : { -1.0f, 1.0f })
	{
		coils(b, { { s * 14.6f, -66.0f, 12.4f }, { s * 14.6f, 66.0f, 12.4f } }, 3.4f);
		const ByMen men(b);
		b.tint = kTeam;
		b.block({ rectAt(s * 14.4f - 1.4f, s * 14.4f + 1.4f, -67.0f, 67.0f, 25.2f), rectAt(s * 14.4f - 1.4f, s * 14.4f + 1.4f, -67.0f, 67.0f, 27.0f) });
	}
}

// The great red gate: a platform with five arched ways through it, a hall with two roofs on top, a ramp up at either end.
void greatGate(Builder &b)
{
	begin(b);
	b.gives(20.0f, 40.0f, 22.0f);
	b.gives(56.0f, -50.0f, 20.0f);
	b.gives(-30.0f, 0.0f, 22.0f);
	const P2 mid = { 0.0f, 0.0f }, half = { 65.4f, 110.8f };
	const float deck = 36.4f, brow = 33.2f, top = 38.9f;
	const Tint red = { 0.60f, 0.12f, 0.085f, 0.85f, 0.0f, Bare }, white = { 0.80f, 0.78f, 0.72f, 0.75f, 0.0f, Bare }, lacquer = { 0.36f, 0.065f, 0.075f, 0.5f, 0.0f, Bare };
	struct Way { float at, half, high; };
	static const Way ways[5] = { { -70.0f, 5.8f, 13.6f }, { -36.0f, 6.6f, 15.0f }, { 0.0f, 8.4f, 18.4f }, { 36.0f, 6.6f, 15.0f }, { 70.0f, 5.8f, 13.6f } };
	auto vault = [&](const Way &w, float g) { // from its right foot over the top to its left
		Line l;
		const float r = w.half + g, up = w.high - w.half;
		l.push_back({ r, 0.0f });
		for (int i = 0; i <= 10; ++i)
		{
			const float q = 3.1415927f * static_cast<float>(i) / 10.0f;
			l.push_back({ r * std::cos(q), up + r * std::sin(q) });
		}
		l.push_back({ -r, 0.0f });
		return l;
	};
	for (Facing f : { Front, Back })
	{
		const WallSide s = wallOf(f, mid, half);
		const float m = s.width * 0.5f;
		b.tint = red;
		++b.shape;
		float from = 0.0f;
		auto plain = [&](float to) { // wall between the ways, in pieces about as wide as high
			const int n = std::max(static_cast<int>(std::lround((to - from) / 28.0f)), 1);
			const float step = (to - from) / static_cast<float>(n);
			for (int i = 0; i < n; ++i)
			{
				const float a = from + step * static_cast<float>(i);
				b.face({ s.at(a, 0.0f), s.at(a + step, 0.0f), s.at(a + step, brow), s.at(a, brow) });
			}
		};
		for (const Way &w : ways)
		{
			const float a0 = m + w.at - w.half - 2.0f, a1 = m + w.at + w.half + 2.0f, up = w.high - w.half;
			plain(a0);
			from = a1;
			for (float k : { -1.0f, 1.0f }) // beside it, and over it from the middle to either side
			{
				const float x0 = m + w.at + k * w.half, x1 = k > 0.0f ? a1 : a0;
				b.face({ s.at(std::min(x0, x1), 0.0f), s.at(std::max(x0, x1), 0.0f), s.at(std::max(x0, x1), up), s.at(std::min(x0, x1), up) });
				const Line l = vault(w, 0.0f);
				for (size_t i = 1; i < 6u; ++i)
				{
					auto arc = [&](size_t q) { return P2{ m + w.at + k * l[q].x, l[q].y }; };
					auto rim = [&](size_t q) { return q < 3u ? P2{ x1, up + (brow - up) * 0.5f * static_cast<float>(q - 1u) } : P2{ x1 + (m + w.at - x1) * static_cast<float>(q - 3u) / 3.0f, brow }; };
					Ring r;
					for (P2 q : { arc(i), rim(i), rim(i + 1u), arc(i + 1u) })
						r.push_back(s.at(q.x, q.y));
					if (k < 0.0f)
						std::reverse(r.begin(), r.end());
					b.face(r);
				}
			}
		}
		plain(s.width);
		for (const Way &w : ways)
		{
			const Line l = vault(w, 0.0f), rim = vault(w, 1.0f);
			const float deep = 16.0f;
			b.tint = shaded(red, 0.8f); // its sides and vault
			++b.shape;
			for (size_t i = 0; i + 1u < l.size(); ++i)
				for (int k = 0; k < 3; ++k)
				{
					const float in = deep * static_cast<float>(k) / 3.0f, on = deep * static_cast<float>(k + 1) / 3.0f;
					b.face({ s.at(m + w.at + l[i + 1u].x, l[i + 1u].y, -in), s.at(m + w.at + l[i + 1u].x, l[i + 1u].y, -on), s.at(m + w.at + l[i].x, l[i].y, -on), s.at(m + w.at + l[i].x, l[i].y, -in) });
				}
			b.tint = white; // a stone rim
			for (size_t i = 0; i + 1u < l.size(); ++i)
			{
				auto at = [&](P2 p, float off) { return s.at(m + w.at + p.x, p.y, off); };
				b.block({ { at(l[i], -0.3f), at(rim[i], -0.3f), at(rim[i], 0.35f), at(l[i], 0.35f) }, { at(l[i + 1u], -0.3f), at(rim[i + 1u], -0.3f), at(rim[i + 1u], 0.35f), at(l[i + 1u], 0.35f) } }, false, false);
			}
			b.tint = { 0.24f, 0.10f, 0.05f, 0.65f, 0.0f, Wood }; // the gate in it, studded
			Ring gate;
			for (P2 p : l)
				gate.push_back(s.at(m + w.at + p.x, p.y, -deep + 0.4f));
			++b.shape;
			b.face(gate);
			b.tint = kGloom;
			sheet(b, s.at(m + w.at, w.high * 0.45f, -deep + 0.46f), s.right, kUp, 0.35f, w.high * 0.9f);
			b.tint = kGilding;
			Spots studs;
			for (int z = 0; z < 4; ++z)
				for (int x = 0; x < 3; ++x)
					for (float k : { -1.0f, 1.0f })
						studs.push_back({ m + w.at + k * w.half * (0.2f + 0.28f * static_cast<float>(x)), w.high * (0.13f + 0.19f * static_cast<float>(z)) });
			put(b, s, studs);
++b.shape;
			const V3 o = s.at(studs[0].x, studs[0].y, -deep + 0.55f);
			b.face({ o - s.right * 0.45f, o - kUp * 0.45f, o + s.right * 0.45f, o + kUp * 0.45f });
			b.use(red);
		}
	}
	for (Facing f : { Left, Right })
	{
		const WallSide s = wallOf(f, mid, half);
		b.tint = red;
		++b.shape;
		const float step = s.width * 0.25f;
		for (int i = 0; i < 4; ++i)
			b.face({ s.at(step * static_cast<float>(i), 0.0f), s.at(step * static_cast<float>(i + 1), 0.0f), s.at(step * static_cast<float>(i + 1), brow), s.at(step * static_cast<float>(i), brow) });
	}
	// Its brow: a white band with a red line, the parapet behind it.
	const Line plan = planOf(mid, half);
	b.tint = white;
	courses(b, { flat(grown(plan, 0.5f), brow - 0.1f), flat(grown(plan, 0.5f), top), flat(grown(plan, -2.6f), top) });
	b.tint = red;
	courses(b, { flat(grown(plan, 0.62f), brow + 3.4f), flat(grown(plan, 0.62f), brow + 4.4f) });
	courses(b, { flat(grown(plan, -2.6f), top), flat(grown(plan, -2.6f), deck) });
	// The deck, a ramp sunk into it at each end.
	const Tint paving = { 0.66f, 0.62f, 0.48f, 0.9f, 0.0f, Ground };
	const float x0 = -62.8f, x1 = 62.8f, r0 = 87.0f, r1 = 104.6f, y1 = 108.2f, foot = -54.0f, head = 50.0f, down = 20.0f;
	b.tint = paving;
	auto floor = [&](float a0, float a1, float c0, float c1) { paved(b, a0, a1, c0, c1, deck); };
	floor(39.0f, x1, -r0, r0); // round the hall
	floor(x0, -34.8f, -r0, r0);
	floor(-34.8f, 39.0f, -r0, -62.8f);
	floor(-34.8f, 39.0f, 62.8f, r0);
	for (float s : { -1.0f, 1.0f })
	{
		auto between = [&](float c0, float c1) { return P2{ std::min(s * c0, s * c1), std::max(s * c0, s * c1) }; };
		const P2 all = between(r0, y1), rim = between(r1, y1), way = between(r0, r1);
		b.tint = paving;
		floor(head, x1, all.x, all.y);
		floor(x0, foot, all.x, all.y);
		floor(foot, head, rim.x, rim.y);
		for (int side = 0; side < 3; ++side) // the ramp and the walls beside it
		{
			b.tint = side ? red : paving;
			++b.shape;
			for (int k = 0; k < 5; ++k)
			{
				const float t0 = static_cast<float>(k) / 5.0f, t1 = static_cast<float>(k + 1) / 5.0f, a0 = mix(foot, head, t0), a1 = mix(foot, head, t1), h0 = mix(down, deck, t0), h1 = mix(down, deck, t1);
				if (side == 0)
					b.face({ { a0, way.x, h0 }, { a1, way.x, h1 }, { a1, way.y, h1 }, { a0, way.y, h0 } });
				else if (side == 1)
					b.face({ { a1, way.x, h1 }, { a0, way.x, h0 }, { a0, way.x, deck }, { a1, way.x, deck } });
				else
					b.face({ { a0, way.y, h0 }, { a1, way.y, h1 }, { a1, way.y, deck }, { a0, way.y, deck } });
			}
		}
		b.tint = red;
		b.face({ { foot, way.x, down }, { foot, way.y, down }, { foot, way.y, deck }, { foot, way.x, deck } });
		b.tint = white; // a kerb round it
		repeat(b, kFore * ((head - foot) * 0.25f), 4);
		const float piece = foot + (head - foot) * 0.25f;
		b.block({ rectAt(foot, piece, way.x - 0.8f, way.x, deck - 0.1f), rectAt(foot, piece, way.x - 0.8f, way.x, deck + 0.8f) }, false, true);
		b.block({ rectAt(foot, piece, way.y, way.y + 0.8f, deck - 0.1f), rectAt(foot, piece, way.y, way.y + 0.8f, deck + 0.8f) }, false, true);
		b.use(white);
		b.block({ rectAt(foot - 0.8f, foot, way.x - 0.8f, way.y + 0.8f, deck - 0.1f), rectAt(foot - 0.8f, foot, way.x - 0.8f, way.y + 0.8f, deck + 0.8f) }, false, true);
		roundDoor(b, { { foot, way.x, 0.0f }, kLeft, way.y - way.x }, (way.y - way.x) * 0.5f, down, 7.6f, 12.0f, true, white);
		// The boards on its front: made-up signs, white on red.
		const WallSide front = wallOf(Front, mid, half);
		const float a = half.y + s * 51.0f;
		b.tint = white;
		b.plaque(front.at(a, 25.6f), front.right, kUp, 47.0f, 8.0f, 0.5f);
		b.tint = shaded(red, 1.05f);
		b.plaque(front.at(a, 25.6f, 0.5f), front.right, kUp, 45.6f, 6.6f, 0.12f);
		b.tint = white;
		writing(b, front.at(a, 25.6f, 0.66f), front.right, kUp, 43.0f, 4.7f, s < 0.0f ? "KOXTHNZE" : "TZHXKENO");
	}
	// The hall on top.
	const P2 c = { 2.1f, 0.0f };
	b.tint = white;
	courses(b, { flat(planOf(c, { 38.2f, 63.4f }), deck - 0.1f), flat(planOf(c, { 38.2f, 63.4f }), deck + 1.6f), flat(planOf(c, { 37.7f, 62.9f }), deck + 1.9f), flat(planOf(c, { 29.0f, 54.2f }), deck + 1.9f) });
	const float z0 = deck + 1.9f, beam = 48.8f, z1 = 53.2f;
	const P2 room = { 29.6f, 54.8f }, posts = { 34.4f, 59.8f };
	b.tint = lacquer;
	courses(b, { flat(planOf(c, room), z0 - 0.1f), flat(planOf(c, room), z1 + 0.8f) });
	for (int i = 0; i < 4; ++i)
	{
		const WallSide in = wallOf(static_cast<Facing>(i), c, room), s = wallOf(static_cast<Facing>(i), c, posts);
		const bool end = i & 1;
		const int bays = end ? 5 : 9;
		const float step = s.width / static_cast<float>(bays), one = in.width / static_cast<float>(bays);
		columns(b, s.at(0.0f, z0), s.right * step, bays, 1.15f, beam - z0 + 0.4f, lacquer, 6);
		for (int k = 0; k < bays; ++k)
			latticeDoors(b, in, one * static_cast<float>(k) + 0.8f, one * static_cast<float>(k + 1) - 0.8f, z0 + 0.3f, beam - 0.4f, 3, 0.05f, { 0.33f, 0.07f, 0.09f, 0.55f, 0.0f, Bare }, k % 2 == 0);
		b.tint = kBeamBlue;
		repeat(b, s.right * step, bays);
		b.block({ { s.at(-0.9f, beam, -1.0f), s.at(-0.9f, beam, 0.4f), s.at(step + 0.9f, beam, 0.4f), s.at(step + 0.9f, beam, -1.0f) }, { s.at(-0.9f, z1, -1.0f), s.at(-0.9f, z1, 0.4f), s.at(step + 0.9f, z1, 0.4f), s.at(step + 0.9f, z1, -1.0f) } });
		repeat(b, s.right * step, bays); // carved wings at the columns
		b.tint = white;
		b.plaque(s.at(1.1f, beam, -0.4f), s.right, kUp, { { 0.0f, -2.0f }, { 0.8f, -1.6f }, { 2.4f, -0.5f }, { 2.6f, 0.0f }, { 0.0f, 0.0f } }, 0.4f);
		b.plaque(s.at(step - 1.1f, beam, -0.4f), s.right, kUp, { { 0.0f, -2.0f }, { 0.0f, 0.0f }, { -2.6f, 0.0f }, { -2.4f, -0.5f }, { -0.8f, -1.6f } }, 0.4f);
		b.use(white);
	}
	Storeys t = { c, { posts.x + 0.4f, posts.y + 0.4f }, { 24.6f, 46.0f }, beam, z1, 73.2f, {}, {} };
	t.low.mid = t.high.mid = c;
	t.low.eave = { 38.2f, 63.2f }; t.low.top = t.drum; t.low.z0 = 54.4f; t.low.z1 = 65.0f; t.low.lift = 3.0f; t.low.reach = 12.0f; t.low.flare = 0.8f; t.low.sag = 0.3f; t.low.pitch = 4.2f;
	t.high.eave = { 31.4f, 52.4f }; t.high.top = { 0.0f, 42.6f }; t.high.z0 = 74.4f; t.high.z1 = 93.4f; t.high.hip = 0.46f; t.high.lift = 3.0f; t.high.reach = 12.0f; t.high.flare = 0.8f; t.high.sag = 0.25f; t.high.pitch = 4.2f;
	twoRoofs(b, t, kAmberGlaze, 0.9f);
	Ring wire;
	for (int i = -4; i <= 4; ++i)
		wire.push_back({ 63.2f, 27.0f * static_cast<float>(i), top - 0.9f });
	razorWire(b, wire, 3.4f);
	struct Flag { float y; const char *joint[3]; };
	static const Flag flags[4] = { { -103.7f, { "FLAG01A", "FLAG01B", "FLAG01C" } }, { -77.5f, { "FLAG01A01", "FLAG01B01", "FLAG01C01" } }, { 77.4f, { "FLAG01A03", "FLAG01B03", "FLAG01C03" } }, { 103.7f, { "FLAG01A02", "FLAG01B02", "FLAG01C02" } } };
	for (const Flag &f : flags)
	{
		const V3 at = { 56.9f, f.y, 0.0f };
		b.tint = kWhiteTin;
		b.turned(at + kUp * (deck - 0.1f), at + kUp * 60.6f, { { 0.0f, 0.8f }, { 0.05f, 0.8f }, { 0.055f, 0.34f }, { 0.98f, 0.26f }, { 0.98f, 0.5f }, { 1.0f, 0.2f } }, 6);
		const V3 way[4] = { at, at + V3{ -4.0f, 3.6f, 0.0f }, at + V3{ -6.8f, 7.3f, 0.0f }, at + V3{ -10.6f, 10.2f, 0.0f } };
		const float low[4] = { 51.0f, 50.6f, 50.2f, 48.6f }, high[4] = { 59.6f, 59.4f, 58.8f, 57.4f };
		streamer(b, f.joint, way, low, high, { 0.60f, 0.045f, 0.035f, 0.9f, 0.0f, Bare }, { 0.42f, 0.03f, 0.025f, 0.9f, 0.0f, Bare });
	}
}

// ---- The town hall ----

const Tint kJade = { 0.10f, 0.36f, 0.28f, 0.55f, 0.0f, Bare }, kLoam = { 0.62f, 0.55f, 0.42f, 0.85f, 0.0f, Plaster }, kOldBeam = { 0.24f, 0.13f, 0.075f, 0.75f, 0.0f, Wood };
// A rail of fretwork, bay by bay.
void fretwork(Builder &b, V3 from, V3 to, float h, Tint paint)
{
	const V3 d = to - from, way = unit(d);
	const int n = std::max(static_cast<int>(std::lround(length(d) / 5.4f)), 1);
	const float w = length(d) / static_cast<float>(n);
	repeat(b, d * (1.0f / static_cast<float>(n)), n + 1);
	b.tint = paint;
	b.rod(from, from + kUp * (h + 0.4f), 0.32f, 5);
	repeat(b, d * (1.0f / static_cast<float>(n)), n);
	b.tint = paint;
	auto stick = [&](float x0, float z0, float x1, float z1, float r) { b.turned(from + way * (w * x0) + kUp * (h * z0), from + way * (w * x1) + kUp * (h * z1), { { 0.0f, r }, { 1.0f, r } }, 4, false); };
	stick(0.0f, 1.0f, 1.0f, 1.0f, 0.26f);
	stick(0.0f, 0.12f, 1.0f, 0.12f, 0.2f);
	stick(0.0f, 0.56f, 0.28f, 0.56f, 0.14f);
	stick(0.72f, 0.56f, 1.0f, 0.56f, 0.14f);
	stick(0.28f, 0.34f, 0.72f, 0.34f, 0.14f);
	stick(0.28f, 0.78f, 0.72f, 0.78f, 0.14f);
	stick(0.28f, 0.12f, 0.28f, 1.0f, 0.14f);
	stick(0.72f, 0.12f, 0.72f, 1.0f, 0.14f);
	b.use(paint);
}
void townHall(Builder &b)
{
	begin(b);
	b.gives(18.0f, 16.0f, 18.0f);
	b.gives(-18.0f, -12.0f, 18.0f);
	const P2 mid = { 0.0f, 2.0f }, foot = { 25.4f, 25.8f }, room = { 18.6f, 18.6f }, high = { 14.0f, 14.0f };
	b.tint = { 0.62f, 0.56f, 0.42f, 0.9f, 0.0f, Stone, 0.36f, 0.32f, 0.24f };
	courses(b, { flat(planOf(mid, foot), -0.2f), flat(planOf(mid, foot), 3.0f) });
	b.tint = kLoam;
	courses(b, { flat(grown(planOf(mid, foot), 0.3f), 2.9f), flat(grown(planOf(mid, foot), 0.3f), 3.7f) });
	b.tint = { 0.60f, 0.55f, 0.44f, 0.9f, 0.0f, Ground };
	++b.shape;
	b.face(flat(grown(planOf(mid, foot), 0.3f), 3.7f));
	const WallSide right = wallOf(Right, mid, foot);
	steps(b, right, foot.x - 5.9f, foot.x + 5.9f, 7.0f, 0.0f, 3.7f, 4, { 0.60f, 0.55f, 0.44f, 0.9f, 0.0f, Ground }, 0.9f);
	for (int i = 0; i < 4; ++i)
	{
		const WallSide s = wallOf(static_cast<Facing>(i), mid, foot), in = wallOf(static_cast<Facing>(i), mid, room), up = wallOf(static_cast<Facing>(i), mid, high);
		if (i == Right)
		{
			fretwork(b, s.at(0.5f, 3.7f, -0.5f), s.at(foot.x - 6.2f, 3.7f, -0.5f), 2.9f, kJade);
			fretwork(b, s.at(foot.x + 6.2f, 3.7f, -0.5f), s.at(s.width - 0.5f, 3.7f, -0.5f), 2.9f, kJade);
		}
		else
			fretwork(b, s.at(0.5f, 3.7f, -0.5f), s.at(s.width - 0.5f, 3.7f, -0.5f), 2.9f, kJade);
		columns(b, s.at(foot.y - 21.3f + (i & 1 ? foot.x - foot.y : 0.0f), 3.7f, i & 1 ? -4.5f : -4.1f), s.right * 14.2f, 3, 1.05f, 13.6f, kJade);
		const float w = in.width;
		latticeDoors(b, in, 8.8f, w - 8.8f, 3.9f, 12.6f, 6, 0.0f, { 0.34f, 0.085f, 0.05f, 0.6f, 0.0f, Bare });
		for (float a : { 4.4f, w - 4.4f }) // a dark way in either side, lattice over it
		{
			b.tint = kOldBeam;
			b.plaque(in.at(a, 9.6f), in.right, kUp, 7.4f, 11.8f, 0.3f);
			b.tint = kGloom;
			b.plaque(in.at(a, 7.6f, 0.3f), in.right, kUp, 6.0f, 7.4f, 0.04f);
			lit(b, in.at(a, 7.6f, 0.4f), in.right, kUp, 5.6f, 7.0f);
			b.tint = { 0.42f, 0.10f, 0.06f, 0.6f, 0.0f, Bare };
			for (int k = -2; k <= 2; ++k)
				for (float t : { -1.0f, 1.0f })
					bar(b, in.at(a + 1.2f * static_cast<float>(k) - t * 1.2f, 12.0f, 0.4f), in.at(a + 1.2f * static_cast<float>(k) + t * 1.2f, 14.8f, 0.4f), 0.12f);
		}
		paintedBeam(b, in, 8.4f, w - 8.4f, 13.0f, 17.0f, 3);
		// Upstairs: cream walls between posts, dark windows, the balcony before them.
		paintedBeam(b, up, 0.1f, up.width - 0.1f, 30.6f, 33.6f, 5);
		glaze(b, up, { { 7.6f, 27.8f }, { up.width - 7.6f, 27.8f } }, { 4.6f, 4.4f, 1, 2, kOldBeam, { 0.05f, 0.04f, 0.035f, 0.4f, 0.0f, Bare }, 0.3f });
		b.tint = kOldBeam;
		b.stamps.clear();
		for (float a : { 0.5f, 4.0f, 11.2f, up.width - 11.2f, up.width - 4.0f, up.width - 0.5f })
			b.stamps.push_back({ b.part, up.right * (a - 0.5f) });
		b.plaque(up.at(0.5f, 27.4f), up.right, kUp, 0.9f, 6.6f, 0.35f);
		b.use(kOldBeam);
		const WallSide edge = wallOf(static_cast<Facing>(i), mid, { 15.7f, 15.7f });
		fretwork(b, edge.at(0.0f, 24.4f), edge.at(edge.width, 24.4f), 2.9f, kJade);
	}
	b.tint = kLoam;
	courses(b, { flat(planOf(mid, room), 3.6f), flat(planOf(mid, room), 18.4f) });
	courses(b, { flat(planOf(mid, high), 23.0f), flat(planOf(mid, high), 34.4f) });
	b.tint = kOldBeam;
	courses(b, { flat(planOf(mid, { 16.2f, 16.2f }), 22.6f), flat(planOf(mid, { 16.2f, 16.2f }), 24.5f) }, true);
	Eaves low, top;
	low.mid = top.mid = mid;
	low.eave = { 23.4f, 23.4f }; low.top = { 16.0f, 16.0f }; low.z0 = 18.6f; low.z1 = 23.2f; low.lift = 1.0f; low.reach = 8.0f; low.flare = 0.5f; low.sag = 0.2f; low.pitch = 2.5f;
	top.eave = { 17.4f, 17.4f }; top.top = { 0.0f, 0.0f }; top.z0 = 35.0f; top.z1 = 45.6f; top.lift = 1.0f; top.reach = 8.0f; top.flare = 0.4f; top.sag = 0.4f; top.pitch = 2.5f;
	tiledRoof(b, low, kRoseTiles, room, 17.6f, 0.35f);
	tiledRoof(b, top, kRoseTiles, high, 33.4f, 0.8f);
	b.tint = kRoseTiles.ridge;
	for (float x : { -1.0f, 1.0f }) // curled ends on its corners
		for (float y : { -1.0f, 1.0f })
			ridgeEnd(b, { x * 16.4f, mid.y + y * 16.4f, 36.2f }, unit(V3{ x, y, 0.0f }), 0.7f, 0.9f);
	b.tint = kJade;
	b.turned({ mid.x, mid.y, 45.0f }, { mid.x, mid.y, 47.6f }, { { 0.0f, 0.9f }, { 0.2f, 0.7f }, { 1.0f, 1.7f } }, 8, false);
	b.tint = { 0.70f, 0.38f, 0.20f, 0.5f, 0.0f, Bare };
	b.turned({ mid.x, mid.y, 47.5f }, { mid.x, mid.y, 51.2f }, { { 0.0f, 1.7f }, { 0.12f, 1.8f }, { 0.5f, 0.9f }, { 1.0f, 0.4f } }, 8, false);
	b.tint = kPureGold;
	b.turned({ mid.x, mid.y, 51.0f }, { mid.x, mid.y, 55.8f }, { { 0.0f, 0.42f }, { 0.15f, 0.7f }, { 0.3f, 0.4f }, { 1.0f, 0.08f } }, 8);

	teamBand(b, planOf(mid, { 23.0f, 23.0f }), 16.6f);
	coils(b, [&] { Ring r = flat(planOf(mid, { 20.4f, 20.4f }), 20.2f); r.push_back(r[0]); return r; }(), 3.4f);
	for (int i = 0; i < 4; ++i)
	{
		const WallSide s = wallOf(static_cast<Facing>(i), mid, { 23.0f, 23.4f }), up = wallOf(static_cast<Facing>(i), mid, high);
		for (P2 a : { P2{ 2.0f, 15.0f }, P2{ s.width - 15.0f, s.width - 2.0f } })
			sandbags(b, s.at(a.x, 3.7f), s.at(a.y, 3.7f));
		nailed(b, up, { { 7.6f, 27.8f }, { up.width - 7.6f, 27.8f } }, 4.8f, 4.4f);
	}
	flagOfTheirs(b, { 0.0f, 5.0f, 38.9f });
}

// ---- Farms and the houses on the river ----

const Tint kBamboo = { 0.66f, 0.60f, 0.47f, 0.75f, 0.0f, Bare }, kStraw = { 0.56f, 0.49f, 0.36f, 0.95f, 0.0f, Wood }, kStrawDark = { 0.24f, 0.18f, 0.10f, 0.95f, 0.0f, Bare }, kWoven = { 0.57f, 0.51f, 0.40f, 0.9f, 0.0f, Wood },
	kBarnBoards = { 0.40f, 0.30f, 0.21f, 0.85f, 0.0f, Boards }, kBarnBeam = { 0.44f, 0.37f, 0.30f, 0.85f, 0.0f, Wood }, kGreyPlanks = { 0.40f, 0.44f, 0.45f, 0.8f, 0.0f, Boards }, kPlankBrown = { 0.36f, 0.225f, 0.12f, 0.85f, 0.0f, Wood }, kPileBrown = { 0.25f, 0.155f, 0.09f, 0.9f, 0.0f, Bare },
	kTealBoards = { 0.22f, 0.35f, 0.38f, 0.8f, 0.0f, Boards }, kTealTrim = { 0.18f, 0.30f, 0.25f, 0.75f, 0.0f, Wood }, kRedScrap = { 0.37f, 0.165f, 0.115f, 0.7f, 0.1f, Scrap, 0.30f, 0.17f, 0.085f }, kBlueScrap = { 0.20f, 0.27f, 0.33f, 0.65f, 0.1f, Scrap, 0.29f, 0.27f, 0.17f }, kDarkScrap = { 0.16f, 0.19f, 0.22f, 0.7f, 0.15f, Scrap, 0.24f, 0.15f, 0.09f };

inline float shake(int i, int k = 0) { const float s = std::sin(static_cast<float>(i) * 12.9898f + static_cast<float>(k) * 78.233f) * 43758.547f; return (s - std::floor(s)) * 2.0f - 1.0f; } // -1..1, the same each time
// A roof slope of loose sheets, each a little off from the next. The corners: at the eaves, then above them.
inline void sheets(Builder &b, V3 low0, V3 low1, V3 high1, V3 high0, int across, int laps, Tint one, Tint two, float thick = 0.35f, float ragged = 0.5f, int waves = 0)
{
	const V3 up = unit(cross(low1 - low0, high0 - low0)), down = unit(low0 - high0);
	auto at = [&](float s, float t) { return mix3(mix3(low0, low1, s), mix3(high0, high1, s), t); };
	for (int k = 0; k < laps; ++k)
		for (int i = 0; i < across; ++i)
		{
			const float s0 = static_cast<float>(i) / static_cast<float>(across), s1 = static_cast<float>(i + 1) / static_cast<float>(across), t0 = static_cast<float>(k) / static_cast<float>(laps), t1 = static_cast<float>(k + 1) / static_cast<float>(laps);
			const V3 lift = up * (0.12f * static_cast<float>(i & 1) + 0.10f * (shake(i, k) + 1.0f)), hang = down * (k == 0 ? ragged * shake(i, 7) : 0.6f + 0.3f * shake(i, k + 3));
			b.tint = shaded(shake(i * 3 + 1, k) > 0.25f ? two : one, 1.0f + 0.14f * shake(i + 5, k));
			Ring top = { at(s0, t0) + lift + hang + up * 0.25f, at(s1, t0) + lift + hang + up * 0.25f, at(s1, t1) + lift, at(s0, t1) + lift }, under;
			for (V3 p : top)
				under.push_back(p - up * thick);
			if (waves == 0)
			{
				b.block({ under, top });
				continue;
			}
			auto section = [&](V3 from, V3 to) { // corrugated iron, across
				Ring o = { from - up * 0.2f, to - up * 0.2f };
				for (int m = waves * 2; m >= 0; --m)
					o.push_back(mix3(from, to, static_cast<float>(m) / static_cast<float>(waves * 2)) + up * (m & 1 ? 0.34f : 0.0f));
				return o;
			};
			++b.shape;
			b.block({ section(top[0], top[1]), section(top[3], top[2]) }, true, false);
		}
}
// A slope of thatch: bundles laid course over course, their ends ragged. The corners as above; the upper two may be one.
inline void thatch(Builder &b, V3 low0, V3 low1, V3 high1, V3 high0, int rows, Tint straw = kStraw)
{
	const V3 up = unit(cross(low1 - low0, high0 - low0));
	auto at = [&](float s, float t) { return mix3(mix3(low0, low1, s), mix3(high0, high1, s), t); };
	for (int k = 0; k < rows; ++k)
	{
		const float t0 = static_cast<float>(k) / static_cast<float>(rows), t1 = static_cast<float>(k + 1) / static_cast<float>(rows), w = length(at(1.0f, t0) - at(0.0f, t0));
		const int n = std::max(static_cast<int>(w / 1.7f), 3);
		const V3 down = unit(at(0.5f, t0) - at(0.5f, t1));
		++b.shape;
		for (int i = 0; i < n; ++i) // each bundle with its end
		{
			const float s0 = static_cast<float>(i) / static_cast<float>(n), s1 = static_cast<float>(i + 1) / static_cast<float>(n);
			const V3 lift = up * (0.95f + 0.12f * shake(i, k)), a = at(s0, t0) + down * 0.5f + lift, c = at(s1, t0) + down * 0.5f + lift, tip = at(mix(s0, s1, 0.5f + 0.25f * shake(i, k + 2)), t0) + down * (1.05f + 0.45f * shake(i, k + 11)) + up * (0.7f + 0.15f * shake(i, k + 4));
			b.tint = shaded(straw, 0.96f + 0.05f * static_cast<float>(k % 2) + 0.09f * shake(i, k + 5));
			b.face({ a, tip, c, at(s1, t1) + up * 0.15f, at(s0, t1) + up * 0.15f });
			b.tint = kStrawDark;
			b.face({ a - up * 0.9f, tip - up * 0.5f, tip, a });
			b.face({ tip - up * 0.5f, c - up * 0.9f, c, tip });
		}
	}
}
// Matting on a wall: strips of bamboo woven over and under. top: how high it goes there.
template <class F> inline void matting(Builder &b, const WallSide &s, float a0, float a1, float z0, F top, Tint one = kWoven)
{
	const float size = 2.7f, wide = (a1 - a0) / std::max(std::round((a1 - a0) / size), 1.0f);
	for (int i = 0; a0 + wide * static_cast<float>(i + 1) <= a1 + 0.1f; ++i)
		for (int k = 0; z0 + size * static_cast<float>(k + 1) <= std::min(top(a0 + wide * static_cast<float>(i)), top(a0 + wide * static_cast<float>(i + 1))) + 0.3f; ++k)
		{
			const bool level = ((i + k) & 1) != 0;
			b.tint = shaded(one, level ? 1.0f : 0.84f);
			sheet(b, s.at(a0 + wide * (static_cast<float>(i) + 0.5f), z0 + size * (static_cast<float>(k) + 0.5f), 0.12f), s.right, kUp, wide * (level ? 0.98f : 0.86f), size * (level ? 0.86f : 0.98f));
		}
	b.use(one);
}
// Planks side by side, their gaps showing. from: a corner; along: the length of a plank; step: from one to the next.
inline void planks(Builder &b, V3 from, V3 along, V3 step, int n, Tint wood = kPlankBrown, float thick = 0.6f)
{
	const V3 w = step * 0.93f;
	const float half = thick;
	for (int kind = 0; kind < 4; ++kind)
	{
		b.stamps.clear();
		for (int i = kind; i < n; i += 4)
			b.stamps.push_back({ b.part, step * static_cast<float>(i - kind) + kUp * (0.10f * shake(i, 2)) + unit(along) * (0.35f * shake(i, 5)) });
		if (b.stamps.empty())
			continue;
		b.tint = shaded(wood, 0.80f + 0.14f * static_cast<float>(kind));
		const V3 o = from + step * static_cast<float>(kind);
		b.block({ { o - kUp * half, o + along - kUp * half, o + along + w - kUp * half, o + w - kUp * half }, { o, o + along, o + along + w, o + w } });
	}
	b.use(wood);
}
// A post in the water or the ground, its head bound with rope.
inline void pile(Builder &b, V3 foot, float h, float r, bool bound = true, V3 lean = {})
{
	const bool was = b.loose; // it throws no shade on the planks: many of them share one skin
	b.loose = true;
	b.tint = kPileBrown;
	b.turned(foot, foot + kUp * h + lean, { { 0.0f, r * 1.08f }, { 0.5f, r }, { 1.0f, r * 0.94f } }, 7);
	if (bound)
	{
		b.tint = kBamboo;
		const V3 way = kUp * h + lean;
		b.turned(foot + way * (1.0f - 1.7f / h), foot + way * (1.0f - 0.8f / h), { { 0.0f, r * 1.1f }, { 0.5f, r * 1.28f }, { 1.0f, r * 1.1f } }, 7, false);
	}
	b.loose = was;
}
inline void rungs(Builder &b, V3 foot, V3 top, V3 right, float w) // a ladder of poles
{
	b.tint = kPlankBrown;
	for (float s : { -0.5f, 0.5f })
		bar(b, foot + right * (w * s), top + right * (w * s), 0.24f);
	const int n = std::max(static_cast<int>(length(top - foot) / 2.0f), 2);
	repeat(b, (top - foot) * (1.0f / static_cast<float>(n)), n);
	const V3 o = foot + (top - foot) * (0.5f / static_cast<float>(n));
	bar(b, o - right * (w * 0.62f), o + right * (w * 0.62f), 0.2f);
	b.use(kPlankBrown);
}
// A board wall under a gable, or without one: a skirting, posts at its corners. gable: how high over z1.
inline void boarding(Builder &b, const WallSide &s, float z0, float z1, float gable, Tint boards, Tint trim)
{
	b.tint = boards;
	++b.shape;
	Ring r = { s.at(0.0f, z0), s.at(s.width, z0), s.at(s.width, z1) };
	if (gable > 0.0f)
		r.push_back(s.at(s.width * 0.5f, z1 + gable));
	r.push_back(s.at(0.0f, z1));
	b.face(r);
	b.tint = trim;
	const float m = s.width * 0.5f;
	b.plaque(s.at(m, z0 + 0.6f), s.right, kUp, s.width, 1.2f, 0.4f);
	b.plaque(s.at(m, z1 - 0.4f), s.right, kUp, s.width, 0.9f, 0.4f);
	for (float a : { 0.5f, s.width - 0.5f })
		b.plaque(s.at(a, (z0 + z1) * 0.5f, 0.05f), s.right, kUp, 1.1f, z1 - z0, 0.45f);
}
// A window of old wood, half of it broken; behind some a slatted blind.
inline void oldWindow(Builder &b, const WallSide &s, float a, float z, float w, float h, Tint frame, bool slats, bool lamp)
{
	const V3 o = s.at(a, z), out = s.out();
	b.tint = frame;
	b.plaque(o, s.right, kUp, w + 1.5f, h + 1.5f, 0.45f);
	b.tint = { 0.05f, 0.045f, 0.04f, 0.35f, 0.0f, Bare };
	sheet(b, o + out * 0.5f, s.right, kUp, w, h);
	if (lamp)
		lit(b, o + out * 0.5f, s.right, kUp, w * 0.96f, h * 0.96f);
	b.tint = frame;
	b.plaque(o - kUp * (h * 0.5f + 0.7f), s.right, kUp, w + 2.2f, 0.6f, 0.95f);
	if (slats)
	{
		const int n = static_cast<int>(h / 1.1f);
		repeat(b, kUp * (h / static_cast<float>(n)), n);
		b.tint = shaded(frame, 0.75f);
		const V3 p = o + out * 0.62f - kUp * (h * 0.5f - 0.25f);
		b.face({ p - s.right * (w * 0.5f) + out * 0.35f, p + s.right * (w * 0.5f) + out * 0.35f, p + s.right * (w * 0.5f) + kUp * 0.65f, p - s.right * (w * 0.5f) + kUp * 0.65f });
		b.use(frame);
	}
	else
	{
		b.plaque(o + out * 0.45f, s.right, kUp, w, 0.45f, 0.25f);
		b.plaque(o + out * 0.45f, s.right, kUp, 0.4f, h, 0.2f);
	}
}
// A plank door in a frame, battens across it.
inline void plankDoor(Builder &b, const WallSide &s, float a, float z, float w, float h, Tint leaf, Tint frame, bool cross_ = false)
{
	const V3 o = s.at(a, z + h * 0.5f), out = s.out();
	b.tint = frame;
	b.plaque(o + kUp * 0.4f, s.right, kUp, w + 1.8f, h + 1.0f, 0.35f);
	b.tint = leaf;
	b.plaque(o + out * 0.3f, s.right, kUp, w, h, 0.35f);
	b.tint = shaded(frame, 1.15f);
	for (float k : { -0.42f, cross_ ? 0.02f : 0.0f, 0.42f })
		b.plaque(o + out * 0.62f + kUp * (h * k), s.right, kUp, w * 0.94f, 0.75f, 0.2f);
	if (cross_)
		for (float t : { -1.0f, 1.0f })
			for (float k : { -0.2f, 0.22f })
				bar(b, o + out * 0.78f + s.right * (w * -0.44f * t) + kUp * (h * (k - 0.19f)), o + out * 0.78f + s.right * (w * 0.44f * t) + kUp * (h * (k + 0.19f)), 0.36f);
	b.tint = kIron;
	b.plaque(o + out * 0.65f + s.right * (w * 0.36f), s.right, kUp, 0.4f, 1.3f, 0.3f);
}
// A farm house of bamboo, its upper floor jutting out, one long slope of thatch behind.
void farmHouse(Builder &b)
{
	begin(b);
	b.gives(10.0f, 8.0f, 15.0f);
	b.gives(-22.0f, -8.0f, 15.0f);
	const float x0 = -26.5f, x1 = 10.8f, y0 = -14.0f, y1 = 12.5f, u0 = -27.6f, u1 = 12.0f, v0 = -14.9f, v1 = 13.3f;
	b.tint = { 0.40f, 0.37f, 0.32f, 0.9f, 0.0f, Stone, 0.24f, 0.21f, 0.17f };
	b.loft({ flat(rect(x0 - 0.5f, x1 + 0.5f, y0 - 0.5f, y1 + 0.5f), -0.2f), flat(rect(x0 - 0.5f, x1 + 0.5f, y0 - 0.5f, y1 + 0.5f), 1.0f), flat(rect(x0, x1, y0, y1), 1.2f) }, false, false);
	const Tint backing = { 0.29f, 0.22f, 0.13f, 0.95f, 0.0f, Bare };
	b.tint = backing;
	b.loft({ flat(rect(x0, x1, y0, y1), 1.0f), flat(rect(x0, x1, y0, y1), 12.4f) }, false, false);
	b.tint = { 0.40f, 0.31f, 0.19f, 0.9f, 0.0f, Boards };
	b.loft({ flat(rect(u0, u1, v0, v1), 12.0f), flat(rect(u0, u1, v0, v1), 17.6f) }, true, true);
	// The upper walls follow the long slope down behind.
	const V3 crest0 = { 0.0f, -9.7f, 39.2f }, crest1 = { 0.0f, 8.2f, 39.2f };
	b.tint = backing;
	b.face({ { u1, v0, 17.5f }, { u1, v1, 17.5f }, { u1, v1, 27.6f }, { u1, v0, 27.6f } });
	for (float s : { -1.0f, 1.0f })
	{
		const float y = s < 0.0f ? v0 : v1;
		Ring r = { { u0, y, 17.5f }, { u1, y, 17.5f }, { u1, y, 27.6f }, { -15.6f, y, 27.0f }, { u0, y, 17.6f } };
		if (s > 0.0f)
			std::reverse(r.begin(), r.end());
		++b.shape;
		b.face(r);
	}
	const WallSide low4[4] = { sideOf(Front, x0, x1, y0, y1), sideOf(Left, x0, x1, y0, y1), sideOf(Back, x0, x1, y0, y1), sideOf(Right, x0, x1, y0, y1) };
	for (const WallSide &s : low4)
		matting(b, s, 0.2f, s.width, 1.2f, [](float) { return 12.0f; });
	const Tint pale = { 0.64f, 0.585f, 0.47f, 0.9f, 0.0f, Wood };
	const WallSide face = sideOf(Front, u0, u1, v0, v1), one = sideOf(Left, u0, u1, v0, v1), other = sideOf(Right, u0, u1, v0, v1);
	matting(b, face, 0.4f, face.width, 17.8f, [](float) { return 27.4f; }, pale);
	matting(b, one, 0.2f, one.width, 17.8f, [&](float a) { return std::min(17.8f + (one.width - a) * 0.77f, 27.2f); }, pale);
	matting(b, other, 0.2f, other.width, 17.8f, [&](float a) { return std::min(17.8f + a * 0.77f, 27.2f); }, pale);
	// Poles: at the corners, along the edges, between the panels.
	b.tint = kBamboo;
	auto pole = [&](V3 a, V3 c, float r = 0.55f) { b.turned(a, c, { { 0.0f, r }, { 1.0f, r * 0.92f } }, 6); };
	for (float y : { y0, y1 })
	{
		for (float x : { x0, -11.5f, -5.5f, x1 })
			pole({ x, y, 0.0f }, { x, y, 12.4f });
		pole({ x0, y, 9.4f }, { x1, y, 9.4f }, 0.42f);
	}
	for (float x : { x0, x1 })
	{
		for (float y : { -6.2f, 3.6f })
			pole({ x, y, 0.0f }, { x, y, 12.2f });
		pole({ x, y0, 10.2f }, { x, y1, 10.2f }, 0.42f);
	}
	for (float z : { 12.1f, 17.6f })
	{
		for (float y : { v0, v1 })
			pole({ u0 - 0.8f, y, z }, { u1 + 0.8f, y, z });
		for (float x : { u0, u1 })
			pole({ x, v0 - 0.8f, z }, { x, v1 + 0.8f, z });
	}
	for (float y : { v0, v1 })
	{
		pole({ u1, y, 12.0f }, { u1, y, 27.6f });
		pole({ u0, y, 12.0f }, { u0, y, 17.8f });
		for (float x : { -1.4f, 7.4f, -14.6f })
			pole({ x, y, 17.6f }, { x, y, 27.0f }, 0.45f);
	}
	for (int side = 0; side < 2; ++side) // windows with their shutters propped open, on both sides
	{
		const WallSide s = side ? sideOf(Left, u0, u1, v0, v1) : sideOf(Right, u0, u1, v0, v1);
		const float a = side ? u1 - 3.0f : 3.0f - u0;
		b.tint = kGloom;
		b.plaque(s.at(a, 22.2f), s.right, kUp, 7.8f, 7.0f, 0.1f);
		lit(b, s.at(a, 22.2f, 0.12f), s.right, kUp, 7.4f, 6.6f);
		b.tint = kBamboo;
		for (float z : { 18.7f, 25.9f })
			pole(s.at(a - 4.4f, z, 0.2f), s.at(a + 4.4f, z, 0.2f), 0.4f);
		b.tint = kWoven;
		const V3 hinge = s.at(a, 25.9f, 0.6f), edge = s.at(a, 21.2f, 5.0f), r = s.right * 4.2f, n = unit(cross(s.right, hinge - edge)) * 0.35f;
		b.block({ { edge - r - n, edge + r - n, hinge + r - n, hinge - r - n }, { edge - r, edge + r, hinge + r, hinge - r } });
		b.tint = kBamboo;
		for (float k : { -1.0f, 1.0f })
		{
			pole(edge + r * k + n * 0.5f, hinge + r * k + n * 0.5f, 0.32f);
			pole(s.at(a + 3.6f * k, 18.9f, 0.3f), edge + r * (0.86f * k), 0.2f);
		}
		pole(edge - r * 1.08f + n * 0.5f, edge + r * 1.08f + n * 0.5f, 0.32f);
	}
	const WallSide front = sideOf(Front, x0, x1, y0, y1), back = sideOf(Back, x0, x1, y0, y1);
	plankDoor(b, front, 22.3f, 0.8f, 5.4f, 9.0f, { 0.25f, 0.15f, 0.085f, 0.85f, 0.0f, Boards }, kBamboo);
	plankDoor(b, back, 13.0f, 0.8f, 5.4f, 9.0f, { 0.25f, 0.15f, 0.085f, 0.85f, 0.0f, Boards }, kBamboo);
	b.tint = { 0.30f, 0.23f, 0.14f, 0.9f, 0.0f, Boards };
	b.plaque(front.at(9.6f, 5.6f), front.right, kUp, 14.0f, 6.8f, 0.3f);
	oldWindow(b, back, 21.0f, 6.0f, 4.0f, 3.6f, kBamboo, true, true);
	for (float a : { 7.0f, 14.0f, 21.0f })
		oldWindow(b, sideOf(Front, u0, u1, v0, v1), a, 22.8f, 3.4f, 4.4f, kBamboo, a != 14.0f, a != 7.0f);
	// The roof: three short slopes, the long one, a roll of straw on every ridge.
	const float e = 26.4f, low = 15.6f;
	const V3 f0 = { 14.0f, v0 - 0.4f, e }, f1 = { 14.0f, v1 + 0.4f, e }, m0 = { -16.0f, v0 - 0.4f, e }, m1 = { -16.0f, v1 + 0.4f, e }, r0 = { -29.4f, v0 - 0.4f, low }, r1 = { -29.4f, v1 + 0.4f, low };
	thatch(b, f0, f1, crest1, crest0, 5);
	thatch(b, m0, f0, crest0, crest0, 5);
	thatch(b, f1, m1, crest1, crest1, 5);
	thatch(b, m1, m0, crest0, crest1, 5);
	thatch(b, r1, r0, m0, m1, 5);
	b.tint = kStrawDark;
	b.face({ f1, f0, m0, m1 });
	b.face({ m1, m0, r0, r1 });
	b.tint = shaded(kStraw, 1.12f);
	auto roll = [&](V3 a, V3 c, float r) { b.turned(a, c, { { 0.0f, r * 0.8f }, { 0.08f, r }, { 0.92f, r }, { 1.0f, r * 0.8f } }, 7); };
	roll(crest0 - kLeft * 1.2f + kUp * 0.5f, crest1 + kLeft * 1.2f + kUp * 0.5f, 1.25f);
	for (V3 p : { f0, f1 })
		roll((p.y < 0.0f ? crest0 : crest1) + kUp * 0.3f, p + kUp * 0.5f, 0.85f);
	for (V3 p : { m0, m1 })
		roll((p.y < 0.0f ? crest0 : crest1) + kUp * 0.2f, p + kUp * 0.4f, 0.75f);
	b.tint = kBamboo; // poles that hold the straw down
	for (float t : { 0.30f, 0.68f })
	{
		pole(mix3(f0, crest0, t) + V3{ 0.9f, 0.0f, 0.9f }, mix3(f1, crest1, t) + V3{ 0.9f, 0.0f, 0.9f }, 0.3f);
		pole(mix3(m0, crest0, t) + V3{ -0.8f, 0.0f, 1.0f }, mix3(m1, crest1, t) + V3{ -0.8f, 0.0f, 1.0f }, 0.3f);
		pole(mix3(r0, m0, t) + V3{ -0.8f, 0.0f, 1.0f }, mix3(r1, m1, t) + V3{ -0.8f, 0.0f, 1.0f }, 0.3f);
		for (float s : { -1.0f, 1.0f })
			pole(mix3(s < 0.0f ? m0 : m1, s < 0.0f ? crest0 : crest1, t) + V3{ 0.0f, s * 0.8f, 0.9f }, mix3(s < 0.0f ? f0 : f1, s < 0.0f ? crest0 : crest1, t) + V3{ 0.0f, s * 0.8f, 0.9f }, 0.3f);
	}

	b.tint = kTeam;
	{
		const ByMen men(b);
		b.block({ rectAt(13.6f, 15.0f, v0 - 0.2f, v1 + 0.2f, 27.4f), rectAt(12.6f, 14.2f, v0 - 0.2f, v1 + 0.2f, 29.4f) });
	}
	for (float y : { -10.0f, 9.4f })
		sandbags(b, { 12.4f, y - 3.6f, 0.0f }, { 12.4f, y + 3.6f, 0.0f });
	sandbags(b, { -28.2f, -13.0f, 0.0f }, { -28.2f, 11.0f, 0.0f });
	coils(b, { { 13.4f, -14.0f, 18.4f }, { 13.4f, 12.6f, 18.4f } }, 3.2f);
	coils(b, { { u0 - 1.0f, -14.0f, 11.6f }, { u0 - 1.0f, 12.6f, 11.6f } }, 3.2f);
	flagAft(b, { 8.5f, 2.3f, 28.2f });
}
// A barn with a wing, a hen house and its pen.
void barn(Builder &b)
{
	begin(b);
	b.gives(-4.0f, -14.0f, 15.0f);
	b.gives(18.0f, 26.0f, 13.0f);
	b.gives(-20.0f, 22.0f, 15.0f);
	const float x0 = -23.0f, x1 = -1.4f, y0 = -21.4f, y1 = 29.6f, mid = -12.2f, eave = 14.4f, high = 14.2f;
	const WallSide front = sideOf(Front, x0, x1, y0, y1), left = sideOf(Left, x0, x1, y0, y1), back = sideOf(Back, x0, x1, y0, y1), right = sideOf(Right, x0, x1, y0, y1);
	b.tint = { 0.36f, 0.34f, 0.31f, 0.9f, 0.0f, Stone, 0.20f, 0.18f, 0.16f };
	b.loft({ flat(rect(x0 - 0.4f, x1 + 0.4f, y0 - 0.4f, y1 + 0.4f), -0.2f), flat(rect(x0 - 0.4f, x1 + 0.4f, y0 - 0.4f, y1 + 0.4f), 1.1f), flat(rect(x0, x1, y0, y1), 1.2f) }, false, false);
	b.loft({ flat(rect(-2.0f, 22.8f, 10.4f, 29.4f), -0.2f), flat(rect(-2.0f, 22.8f, 10.4f, 29.4f), 1.1f), flat(rect(-2.0f, 22.4f, 10.8f, 29.0f), 1.2f) }, false, false);
	boarding(b, front, 1.0f, eave + 0.4f, 0.0f, kBarnBoards, kBarnBeam);
	boarding(b, back, 1.0f, eave + 0.4f, 0.0f, kBarnBoards, kBarnBeam);
	boarding(b, left, 1.0f, eave, high, kBarnBoards, kBarnBeam);
	boarding(b, right, 1.0f, eave, high, kBarnBoards, kBarnBeam);
	// The wing.
	const WallSide wf = sideOf(Front, -2.0f, 22.4f, 10.8f, 29.0f), wl = sideOf(Left, -1.4f, 22.4f, 10.8f, 29.0f), wr = sideOf(Right, -1.4f, 22.4f, 10.8f, 29.0f);
	boarding(b, wf, 1.0f, 13.4f, 11.8f, kBarnBoards, kBarnBeam);
	boarding(b, wl, 1.0f, 13.6f, 0.0f, kBarnBoards, kBarnBeam);
	boarding(b, wr, 1.0f, 13.6f, 0.0f, kBarnBoards, kBarnBeam);
	// Its roofs.
	const Tint planksTwo = { 0.46f, 0.49f, 0.48f, 0.8f, 0.0f, Boards };
	sheets(b, { -0.2f, y0 - 1.2f, eave - 0.3f }, { -0.2f, y1 + 1.4f, eave - 0.3f }, { mid, y1 + 1.4f, 29.2f }, { mid, y0 - 1.2f, 29.2f }, 9, 2, kGreyPlanks, planksTwo);
	sheets(b, { -23.7f, y1 + 1.4f, eave - 0.3f }, { -23.7f, y0 - 1.2f, eave - 0.3f }, { mid, y0 - 1.2f, 29.2f }, { mid, y1 + 1.4f, 29.2f }, 9, 2, kGreyPlanks, planksTwo);
	sheets(b, { 23.3f, 29.8f, 13.0f }, { -0.6f, 29.8f, 13.0f }, { -9.6f, 19.9f, 25.7f }, { 23.3f, 19.9f, 25.7f }, 5, 2, planksTwo, kGreyPlanks);
	sheets(b, { -0.6f, 10.0f, 13.0f }, { 23.3f, 10.0f, 13.0f }, { 23.3f, 19.9f, 25.7f }, { -9.6f, 19.9f, 25.7f }, 5, 2, planksTwo, kGreyPlanks);
	b.tint = kBarnBeam;
	bar(b, { mid, y0 - 1.3f, 29.4f }, { mid, y1 + 1.5f, 29.4f }, 0.6f);
	bar(b, { -9.6f, 19.9f, 25.9f }, { 23.5f, 19.9f, 25.9f }, 0.55f);
	for (float s : { -1.0f, 1.0f }) // boards along the gables
	{
		for (float y : { y0 - 1.1f, y1 + 1.3f })
			bar(b, { mid, y, 28.6f }, { mid + s * 11.4f, y, eave - 1.0f }, 0.55f);
		bar(b, { 23.2f, 19.9f, 25.0f }, { 23.2f, 19.9f + s * 9.8f, 12.4f }, 0.5f);
	}
	// Doors: two great leaves at the end, a small one at the other with a hatch over it.
	for (float s : { -1.0f, 1.0f })
		plankDoor(b, left, 10.8f + s * 4.6f, 0.9f, 8.8f, 12.0f, { 0.37f, 0.275f, 0.19f, 0.85f, 0.0f, Boards }, kBarnBeam, true);
	plankDoor(b, right, 10.8f, 0.9f, 6.0f, 10.0f, { 0.34f, 0.25f, 0.175f, 0.85f, 0.0f, Boards }, kBarnBeam);
	plankDoor(b, right, 10.8f, 15.6f, 5.0f, 5.6f, { 0.34f, 0.25f, 0.175f, 0.85f, 0.0f, Boards }, kBarnBeam);
	b.tint = { 0.42f, 0.40f, 0.37f, 0.9f, 0.0f, Bare };
	b.block({ rectAt(-16.4f, -8.0f, -25.2f, -21.0f, -0.1f), rectAt(-16.0f, -8.4f, -24.8f, -21.0f, 1.0f) }, false, true);
	oldWindow(b, front, 10.0f, 7.6f, 4.6f, 4.6f, kBarnBeam, false, true);
	oldWindow(b, front, 22.0f, 7.6f, 4.6f, 4.6f, kBarnBeam, true, true);
	for (float a : { 9.0f, 25.0f, 41.0f })
		oldWindow(b, back, a, 7.6f, 4.6f, 4.6f, kBarnBeam, a == 25.0f, a != 9.0f);
	oldWindow(b, wl, 11.0f, 7.4f, 4.6f, 4.6f, kBarnBeam, false, true);
	oldWindow(b, wr, 13.0f, 7.4f, 4.6f, 4.6f, kBarnBeam, true, false);
	oldWindow(b, wf, 9.1f, 17.2f, 3.2f, 3.6f, kBarnBeam, true, false);
	plankDoor(b, wf, 9.1f, 0.9f, 5.6f, 9.4f, { 0.34f, 0.25f, 0.175f, 0.85f, 0.0f, Boards }, kBarnBeam);
	// The chimney, two copper hats of vents.
	b.tint = { 0.40f, 0.26f, 0.19f, 0.9f, 0.0f, Brick, 0.38f, 0.34f, 0.29f };
	b.box(-10.6f, -7.2f, 7.4f, 11.0f, 20.0f, 30.4f);
	b.tint = { 0.42f, 0.40f, 0.37f, 0.9f, 0.0f, Bare };
	b.box(-11.0f, -6.8f, 7.0f, 11.4f, 30.2f, 31.2f, 0.15f);
	b.tint = kGloom;
	sheet(b, { -8.9f, 9.2f, 31.25f }, kFore, kLeft, 2.2f, 2.4f);
	for (V3 p : { V3{ 19.6f, 19.9f, 25.4f }, V3{ 14.0f, -30.6f, 9.0f } })
	{
		b.tint = kDarkScrap;
		b.rod(p, p + kUp * 2.0f, 0.4f);
		b.tint = { 0.60f, 0.33f, 0.20f, 0.45f, 0.5f };
		b.turned(p + kUp * 1.8f, p + kUp * 4.6f, { { 0.0f, 0.5f }, { 0.3f, 1.1f }, { 1.0f, 0.1f } }, 8);
	}
	// The hen house, open in front behind wire, and its pen.
	const float c0 = 8.2f, c1 = 22.4f, d0 = -32.2f, d1 = -24.2f;
	const WallSide cr = sideOf(Right, c0, c1, d0, d1), cl = sideOf(Left, c0, c1, d0, d1);
	b.tint = kBarnBoards;
	++b.shape;
	b.face({ cr.at(0.0f, 0.0f), cr.at(cr.width, 0.0f), cr.at(cr.width, 7.4f), cr.at(0.0f, 7.4f) });
	for (Facing f : { Front, Back })
	{
		const WallSide s = sideOf(f, c0, c1, d0, d1);
		const bool low = f == Front; // (the side at which this wall begins is the low one)
		b.face({ s.at(0.0f, 0.0f), s.at(s.width, 0.0f), s.at(s.width, low ? 9.4f : 7.4f), s.at(0.0f, low ? 7.4f : 9.4f) });
	}
	b.tint = kGloom;
	++b.shape;
	b.face({ cl.at(0.0f, 0.0f, -0.4f), cl.at(cl.width, 0.0f, -0.4f), cl.at(cl.width, 9.4f, -0.4f), cl.at(0.0f, 9.4f, -0.4f) });
	b.mesh(cl.at(0.4f, 0.4f, -0.1f), cl.at(cl.width - 0.4f, 0.4f, -0.1f), 8.6f);
	b.tint = kBarnBeam;
	for (float a : { 0.4f, cl.width * 0.36f, cl.width * 0.66f, cl.width - 0.4f })
		bar(b, cl.at(a, 0.0f), cl.at(a, 9.3f), 0.4f);
	bar(b, cl.at(0.0f, 9.0f), cl.at(cl.width, 9.0f), 0.4f);
	bar(b, cl.at(cl.width * 0.36f, 0.8f), cl.at(cl.width * 0.66f, 8.4f), 0.25f);
	bar(b, cl.at(cl.width * 0.36f, 8.4f), cl.at(cl.width * 0.66f, 0.8f), 0.25f);
	sheets(b, { c0 - 0.8f, d0 - 0.6f, 7.2f }, { c1 + 0.8f, d0 - 0.6f, 7.2f }, { c1 + 0.8f, d1 + 1.0f, 9.7f }, { c0 - 0.8f, d1 + 1.0f, 9.7f }, 4, 1, kGreyPlanks, planksTwo);
	const Line pen = { { c0, d1 }, { c0, -9.4f }, { c1, -9.4f }, { c1, d1 } };
	for (size_t i = 0; i + 1u < pen.size(); ++i)
	{
		const V3 a = { pen[i].x, pen[i].y, 0.0f }, c = { pen[i + 1u].x, pen[i + 1u].y, 0.0f };
		b.mesh(a + kUp * 0.3f, c + kUp * 0.3f, 7.0f);
		b.tint = kBarnBeam;
		bar(b, a + kUp * 7.3f, c + kUp * 7.3f, 0.3f);
		bar(b, a + kUp * 3.6f, c + kUp * 3.6f, 0.22f);
		const V3 half = (c - a) * 0.5f, m = a + half; // posts, from the middle one
		b.stamps = { { b.part, {} }, { b.part, half } };
		if (i == 0u)
			b.stamps.push_back({ b.part, half * -1.0f });
		b.box(m.x - 0.35f, m.x + 0.35f, m.y - 0.35f, m.y + 0.35f, -0.1f, 7.8f);
		b.use(kBarnBeam);
	}
	b.tint = { 0.34f, 0.25f, 0.16f, 0.9f, 0.0f, Wood }; // a trough
	b.box(12.0f, 18.0f, -16.6f, -14.8f, 0.0f, 1.3f, 0.12f);

	{
		const ByMen men(b);
		b.tint = kTeam;
		const Line plan = { { -24.0f, -22.4f }, { 0.4f, -22.4f }, { 0.4f, 9.6f }, { 23.6f, 9.6f }, { 23.6f, 30.2f }, { 0.4f, 30.2f }, { 0.4f, 31.2f }, { -24.0f, 31.2f } };
		b.loft({ flat(plan, 12.6f), flat(plan, 14.8f) }, false, false);
	}
	sandbags(b, { -24.8f, -20.0f, 0.0f }, { -24.8f, 28.0f, 0.0f });
	sandbags(b, { 2.0f, 31.0f, 0.0f }, { 22.0f, 31.0f, 0.0f });
	sandbags(b, { 0.6f, -20.0f, 0.0f }, { 0.6f, 6.0f, 0.0f });
	coils(b, { { 0.8f, -20.0f, 3.4f }, { 0.8f, 6.0f, 3.4f } }, 3.2f);
	coils(b, { { mid - 6.6f, -20.0f, 22.0f }, { mid - 6.6f, 28.0f, 22.0f } }, 3.2f);
	flagOfTheirs(b, { -12.0f, -2.9f, 25.0f });
}
// The first house over the water: blue boards on stilts, rusty tin above, a porch at either end.
void riverHouse(Builder &b)
{
	begin(b);
	b.gives(6.0f, 13.0f, 13.0f);
	b.gives(-6.0f, -13.0f, 13.0f);
	const float x = 9.0f, y = 8.5f, z0 = 9.1f, z1 = 21.2f;
	const Tint trim = { 0.52f, 0.46f, 0.37f, 0.85f, 0.0f, Wood };
	for (float sx : { -1.0f, 1.0f })
		for (float sy : { -1.0f, 1.0f })
		{
			pile(b, { sx * 9.0f, sy * 12.4f, 0.0f }, 9.2f, 0.85f, false);
			pile(b, { sx * 8.4f, sy * 6.0f, 0.0f }, 9.0f, 0.7f, false);
			b.tint = trim;
			bar(b, { sx * 9.6f, sy * 13.2f, z0 }, { sx * 9.6f, sy * 13.2f, 19.2f }, 0.5f);
		}
	b.tint = kPlankBrown;
	for (float s : { -1.0f, 1.0f })
	{
		bar(b, { s * 9.0f, -13.6f, 8.4f }, { s * 9.0f, 13.6f, 8.4f }, 0.75f);
		bar(b, { s * 9.0f, 12.0f, 1.4f }, { s * 9.0f, 5.6f, 8.0f }, 0.3f);
		bar(b, { s * 9.0f, -12.0f, 1.4f }, { s * 9.0f, -5.6f, 8.0f }, 0.3f);
		planks(b, { -11.8f, s > 0.0f ? 8.0f : -14.2f, z0 }, kFore * 23.6f, kLeft * 1.24f, 5, { 0.44f, 0.31f, 0.145f, 0.85f, 0.0f, Wood });
	}
	b.tint = kPlankBrown;
	b.box(-9.4f, 9.4f, -8.9f, 8.9f, 7.9f, 9.3f);
	for (int i = 0; i < 4; ++i)
	{
		const WallSide s = sideOf(static_cast<Facing>(i), -x, x, -y, y);
		boarding(b, s, z0, z1, (i & 1) ? 6.0f : 0.0f, kTealBoards, i & 1 ? trim : kTealTrim);
		if (i & 1)
		{
			plankDoor(b, s, x, z0 + 0.2f, 4.6f, 9.0f, { 0.42f, 0.29f, 0.17f, 0.8f, 0.0f, Boards }, trim);
			for (float a : { 3.2f, 14.8f })
				oldWindow(b, s, a, 15.6f, 3.0f, 5.0f, trim, a > 10.0f, a < 10.0f);
			b.tint = kWoven;
			b.plaque(s.at(x, z0 + 0.22f, 2.4f), s.right, s.out() * -1.0f, 4.6f, 3.0f, 0.1f); // a mat
		}
		else
			for (float a : { 4.6f, 12.4f })
				oldWindow(b, s, a, 15.4f, 3.0f, 5.4f, trim, (a > 10.0f) == (i == 0), true);
	}
	const Tint two = { 0.33f, 0.175f, 0.12f, 0.75f, 0.1f, Scrap, 0.46f, 0.22f, 0.13f };
	sheets(b, { 11.0f, -9.6f, 20.4f }, { 11.0f, 9.6f, 20.4f }, { 0.0f, 9.6f, 27.6f }, { 0.0f, -9.6f, 27.6f }, 6, 2, kRedScrap, two, 0.35f, 0.5f, 4);
	sheets(b, { -11.0f, 9.6f, 20.4f }, { -11.0f, -9.6f, 20.4f }, { 0.0f, -9.6f, 27.6f }, { 0.0f, 9.6f, 27.6f }, 6, 2, kRedScrap, two, 0.35f, 0.5f, 4);
	b.tint = { 0.42f, 0.20f, 0.13f, 0.6f, 0.1f };
	bar(b, { 0.0f, -9.8f, 27.8f }, { 0.0f, 9.8f, 27.8f }, 0.5f);
	for (float s : { -1.0f, 1.0f })
	{
		sheets(b, { s * 10.8f, s * 15.2f, 18.6f }, { s * -10.8f, s * 15.2f, 18.6f }, { s * -10.8f, s * 8.9f, 21.4f }, { s * 10.8f, s * 8.9f, 21.4f }, 6, 1, two, kRedScrap, 0.35f, 0.5f, 4);
		b.tint = trim;
		bar(b, { -10.4f, s * 13.4f, 18.8f }, { 10.4f, s * 13.4f, 18.8f }, 0.5f);
		b.tint = kTealTrim;
		for (float k : { -1.0f, 1.0f })
			bar(b, { 0.0f, s * 9.7f, 27.2f }, { k * 10.8f, s * 9.7f, 20.1f }, 0.4f);
	}

	{
		const ByMen men(b);
		b.tint = kTeam;
		for (float s : { -1.0f, 1.0f })
			b.block({ rectAt(s * 10.6f - 0.9f, s * 10.6f + 0.9f, -9.8f, 9.8f, 20.6f), rectAt(s * 10.0f - 0.9f, s * 10.0f + 0.9f, -9.8f, 9.8f, 22.4f) });
	}
	for (float s : { -1.0f, 1.0f })
	{
		sandbags(b, { -8.4f, s * 12.4f, z0 }, { 8.4f, s * 12.4f, z0 });
		coils(b, { { -9.0f, s * 14.2f, z0 + 2.0f }, { 9.0f, s * 14.2f, z0 + 2.0f } }, 3.0f);
	}
	flagAft(b, { 0.0f, 0.1f, 23.7f });
}
// The second one: bare planks and tin, two walks that lead down to the water.
void riverHut(Builder &b)
{
	begin(b);
	b.gives(9.0f, 16.0f, 13.0f);
	b.gives(-9.0f, -16.0f, 13.0f);
	const float x = 12.7f, y = 14.2f, z0 = 10.4f, z1 = 23.4f;
	const Tint raw = { 0.45f, 0.33f, 0.21f, 0.9f, 0.0f, Boards }, trim = { 0.50f, 0.32f, 0.17f, 0.85f, 0.0f, Wood };
	for (float sx : { -1.0f, 1.0f })
		for (float sy : { -1.0f, 1.0f })
			pile(b, { sx * 11.6f, sy * 16.0f, -1.0f }, 11.0f, 0.95f, false);
	for (V3 p : { V3{ 19.0f, -29.4f, -0.8f }, V3{ 12.2f, 28.8f, -0.8f }, V3{ -19.0f, 29.4f, -0.8f }, V3{ -12.2f, -28.8f, -0.8f } })
		pile(b, p, 21.0f, 0.75f, true, { p.x > 0.0f ? 0.6f : -0.6f, 0.0f, 0.0f });
	b.tint = kPlankBrown;
	for (float s : { -1.0f, 1.0f })
	{
		bar(b, { s * 11.6f, -17.8f, 9.0f }, { s * 11.6f, 17.8f, 9.0f }, 0.8f);
		bar(b, { -12.8f, s * 16.4f, 8.6f }, { 12.8f, s * 16.4f, 8.6f }, 0.6f);
	}
	planks(b, { -13.2f, -18.2f, z0 }, kFore * 26.4f, kLeft * 1.3f, 28, kPlankBrown);
	for (int i = 0; i < 4; ++i)
	{
		const WallSide s = sideOf(static_cast<Facing>(i), -x, x, -y, y);
		if (i & 1)
		{
			boarding(b, s, z0, z1, 7.2f, raw, trim);
			plankDoor(b, s, x, z0 + 0.1f, 5.0f, 9.6f, { 0.20f, 0.15f, 0.12f, 0.8f, 0.0f, Boards }, trim);
			for (float a : { 4.8f, x * 2.0f - 4.8f })
				oldWindow(b, s, a, 18.2f, 5.0f, 5.4f, trim, true, a < 10.0f);
			sheets(b, s.at(x - 3.6f, 20.4f, 4.0f), s.at(x + 3.6f, 20.4f, 4.0f), s.at(x + 3.6f, 22.8f, 0.3f), s.at(x - 3.6f, 22.8f, 0.3f), 3, 1, kDarkScrap, kRedScrap, 0.3f, 0.3f);
		}
		else // sides of old tin, a gap in it closed with boards
		{
			boarding(b, s, z0, z1 - 0.9f, 0.0f, raw, trim);
			b.tint = kDarkScrap;
			for (int k = 0; k < 6; ++k)
			{
				const float a = 1.4f + 4.3f * static_cast<float>(k), low = k == 5 ? 17.0f : z0 + 1.0f + 0.3f * shake(k, i);
				b.tint = shaded(k == 3 ? Tint{ 0.24f, 0.29f, 0.36f, 0.7f, 0.15f, Scrap, 0.28f, 0.16f, 0.10f } : kDarkScrap, 1.0f + 0.2f * shake(k, 4));
				b.plaque(s.at(a + 2.1f, (low + z1 - 0.9f) * 0.5f, 0.3f + 0.12f * static_cast<float>(k & 1)), s.right, kUp, 4.5f, z1 - 0.9f - low, 0.2f);
			}
		}
	}
	const Tint two = { 0.33f, 0.32f, 0.20f, 0.65f, 0.1f, Scrap, 0.22f, 0.27f, 0.31f };
	sheets(b, { 14.6f, -15.4f, 22.2f }, { 14.6f, 15.4f, 22.2f }, { 0.0f, 15.4f, 30.8f }, { 0.0f, -15.4f, 30.8f }, 8, 2, kBlueScrap, two, 0.35f, 0.5f, 4);
	sheets(b, { -14.6f, 15.4f, 22.2f }, { -14.6f, -15.4f, 22.2f }, { 0.0f, -15.4f, 30.8f }, { 0.0f, 15.4f, 30.8f }, 8, 2, kBlueScrap, two, 0.35f, 0.5f, 4);
	b.tint = { 0.26f, 0.33f, 0.36f, 0.6f, 0.1f };
	bar(b, { 0.0f, -15.6f, 31.0f }, { 0.0f, 15.6f, 31.0f }, 0.5f);
	b.tint = trim;
	for (float s : { -1.0f, 1.0f })
		for (float k : { -1.0f, 1.0f })
			bar(b, { 0.0f, s * 15.2f, 30.2f }, { k * 14.2f, s * 15.2f, 21.8f }, 0.45f);
	for (float s : { -1.0f, 1.0f }) // the walks: level by the house, then down in a bow
	{
		auto at = [&](float along, float z, float side) { return V3{ s * (15.1f + side), -s * along, z }; };
		static const Line way = { { -5.0f, 10.4f }, { 9.0f, 10.4f }, { 18.0f, 9.4f }, { 25.0f, 7.4f }, { 30.4f, 5.0f } };
		b.tint = kPlankBrown;
		for (size_t i = 0; i + 1u < way.size(); ++i)
			for (float side : { -2.4f, 2.4f })
				bar(b, at(way[i].x, way[i].y - 0.9f, side), at(way[i + 1u].x, way[i + 1u].y - 0.9f, side), 0.35f);
		int nth = 0;
		for (size_t i = 0; i + 1u < way.size(); ++i)
		{
			const V3 a = at(way[i].x, way[i].y, -3.0f), c = at(way[i + 1u].x, way[i + 1u].y, -3.0f), over = kFore * (s * 6.0f);
			const int n = static_cast<int>(length(c - a) / 1.35f);
			for (int k = 0; k < n; ++k, ++nth)
			{
				const V3 o = a + (c - a) * (static_cast<float>(k) / static_cast<float>(n)), w = (c - a) * (0.92f / static_cast<float>(n)), slip = kFore * (0.3f * shake(nth, 3));
				b.tint = shaded(kPlankBrown, 1.0f + 0.2f * shake(nth, 1));
				b.block({ { o + slip - kUp * 0.5f, o + over + slip - kUp * 0.5f, o + over + slip + w - kUp * 0.5f, o + slip + w - kUp * 0.5f }, { o + slip, o + over + slip, o + over + slip + w, o + slip + w } });
			}
		}
		for (float along : { 7.0f, 20.0f, 29.0f })
			for (float side : { -2.4f, 2.4f })
				pile(b, at(along, -1.0f, side), along < 10.0f ? 10.8f : along < 25.0f ? 9.2f : 6.2f, 0.4f, false);
		rungs(b, at(33.0f, -0.8f, 0.0f), at(30.6f, 5.6f, 0.0f), kFore, 4.2f);
	}

	{
		const ByMen men(b);
		b.tint = kTeam;
		for (float s : { -1.0f, 1.0f })
			b.block({ rectAt(s * 13.4f - 0.9f, s * 13.4f + 0.9f, -15.6f, 15.6f, 23.2f), rectAt(s * 12.6f - 0.9f, s * 12.6f + 0.9f, -15.6f, 15.6f, 25.2f) });
	}
	for (float s : { -1.0f, 1.0f })
	{
		sandbags(b, { -9.6f, s * 16.4f, z0 }, { 9.6f, s * 16.4f, z0 });
		coils(b, { { s * 14.0f, -12.0f, 24.0f }, { s * 14.0f, 12.0f, 24.0f } }, 3.2f);
	}
	flagAft(b, { 0.0f, 0.1f, 23.7f });
}
// A tyre hung out as a buffer.
inline void tyre(Builder &b, V3 at, V3 way, float r)
{
	b.tint = { 0.05f, 0.05f, 0.052f, 0.9f, 0.0f, Bare };
	b.turned(at - way * (r * 0.32f), at + way * (r * 0.32f), { { 0.0f, r * 0.58f }, { 0.02f, r * 0.86f }, { 0.25f, r }, { 0.75f, r }, { 0.98f, r * 0.86f }, { 1.0f, r * 0.58f } }, 14, false);
	b.turned(at + way * (r * 0.32f), at - way * (r * 0.32f), { { 0.0f, r * 0.58f }, { 1.0f, r * 0.58f } }, 14, false);
}
// A pier for boats, three lamps along it.
void lampPier(Builder &b)
{
	begin(b);
	b.gives(5.0f, 20.0f, 10.0f);
	b.gives(-5.0f, -20.0f, 10.0f);
	const Tint red = { 0.33f, 0.165f, 0.095f, 0.85f, 0.0f, Wood };
	planks(b, { -5.6f, -39.4f, 0.0f }, kFore * 11.2f, kLeft * 1.55f, 44, red);
	for (int i = 0; i < 8; ++i) // it slopes to the shore at its end
	{
		const float y = 28.8f + 1.4f * static_cast<float>(i), z = -0.16f * static_cast<float>(i);
		b.tint = shaded(red, 0.8f + 0.1f * static_cast<float>(i * 3 % 5));
		b.block({ rectAt(-5.6f + 0.2f * shake(i), 5.6f + 0.2f * shake(i), y, y + 1.3f, z - 0.6f), { { -5.6f, y, z }, { 5.6f, y, z }, { 5.6f, y + 1.3f, z - 0.15f }, { -5.6f, y + 1.3f, z - 0.15f } } });
	}
	b.tint = shaded(red, 0.7f);
	for (float s : { -1.0f, 1.0f })
	{
		repeat(b, kLeft * 17.0f, 4);
		bar(b, { s * 4.8f, -39.0f, -1.3f }, { s * 4.8f, -22.0f, -1.3f }, 0.6f);
		b.use(red);
		for (float y : { 20.0f, 0.0f, -20.0f })
			pile(b, { s * 5.5f, y, -13.6f }, 16.4f, 0.95f);
		pile(b, { s * 5.5f, -39.6f, -13.6f }, 27.4f, 1.0f);
	}
	for (P2 z : { P2{ 4.6f, 0.9f }, P2{ 8.8f, 0.7f }, P2{ -4.6f, 0.7f } })
	{
		b.tint = shaded(red, 1.1f);
		b.box(-5.4f, 5.4f, -39.9f, -39.3f, z.x - 0.9f * z.y, z.x + 0.9f * z.y);
	}
	for (float y : { -20.0f, 0.0f, 20.0f })
	{
		b.tint = shaded(red, 0.75f);
		bar(b, { -5.4f, y, -9.0f }, { 5.4f, y, -2.0f }, 0.4f);
	}
	tyre(b, { 7.4f, -39.8f, -1.6f }, kFore, 3.4f);
	tyre(b, { 7.0f, -20.0f, -2.6f }, kFore, 2.6f);
	b.tint = kBamboo;
	b.rod({ 6.8f, -39.8f, 1.4f }, { 5.8f, -39.8f, 5.0f }, 0.18f, 4);
	{
		const Aside aside(b); // a coil of rope, a crate, a pail
		b.tint = { 0.52f, 0.44f, 0.29f, 0.95f, 0.0f, Bare };
		for (int i = 0; i < 3; ++i)
			b.turned({ -3.0f, -30.0f, 0.05f + 0.45f * static_cast<float>(i) }, { -3.0f, -30.0f, 0.5f + 0.45f * static_cast<float>(i) }, { { 0.0f, 1.5f }, { 0.5f, 1.8f }, { 1.0f, 1.5f } }, 10);
	}
	crate(b, { -3.0f, 9.0f, 0.0f }, 3.4f, 3.0f, 2.6f, 0.3f);
	crate(b, { -3.2f, 12.6f, 0.0f }, 2.8f, 2.8f, 2.2f, -0.2f);
	static const char *const joint[3] = { "NEWPOST", "NEWPOST01", "NEWPOST02" };
	for (int i = 0; i < 3; ++i)
	{
		const Aside aside(b);
		const V3 o = { 4.7f, -0.6f - 20.0f * static_cast<float>(i), 0.0f }, tip = { -0.3f, o.y + 9.9f, 27.2f };
		b.on("BODY", joint[i]);
		b.tint = { 0.36f, 0.20f, 0.13f, 0.8f, 0.2f };
		b.turned(o, o + kUp * 30.4f, { { 0.0f, 0.55f }, { 1.0f, 0.32f } }, 7);
		b.tint = { 0.40f, 0.44f, 0.40f, 0.6f, 0.4f };
		b.rod(o + kUp * 27.4f, tip, 0.24f, 5);
		b.rod(o + kUp * 30.0f, tip + kUp * 0.2f, 0.09f, 4);
		b.tint = { 0.42f, 0.50f, 0.45f, 0.5f, 0.3f };
		b.turned(tip + kUp * 0.3f, tip - kUp * 1.9f, { { 0.0f, 0.3f }, { 0.35f, 0.45f }, { 0.8f, 1.25f }, { 1.0f, 1.35f } }, 9, false);
		b.tint = { 0.72f, 0.70f, 0.60f, 0.4f, 0.0f, Bare };
		b.turned(tip - kUp * 1.3f, tip - kUp * 2.9f, { { 0.0f, 0.7f }, { 0.8f, 0.7f }, { 1.0f, 0.3f } }, 7);
		b.hidden = b.wear != Whole; // (a hit bends the posts away from their lights)
		for (V3 d : { kFore, kLeft, kAft, kRight })
			lit(b, tip - kUp * 2.3f + d * 0.72f, cross(kUp, d), kUp, 1.44f, 1.0f);
		b.hidden = false;
	}

	{
		const ByMen men(b);
		b.tint = kTeam;
		for (float s : { -1.0f, 1.0f })
			b.block({ rectAt(s * 6.3f - 0.5f, s * 6.3f + 0.5f, -39.0f, 28.0f, -1.6f), rectAt(s * 6.3f - 0.5f, s * 6.3f + 0.5f, -39.0f, 28.0f, 0.3f) });
	}
	for (float s : { -1.0f, 1.0f })
	{
		sandbags(b, { s * 4.6f, 22.4f, 0.0f }, { s * 4.6f, 28.0f, 0.0f });
		coils(b, { { s * 7.8f, -36.0f, 0.4f }, { s * 7.8f, 36.0f, 0.4f } }, 3.2f);
	}
	sandbags(b, { -3.6f, -37.4f, 0.0f }, { 3.6f, -37.4f, 0.0f });
	flagOfTheirs(b, { -3.5f, 17.1f, -0.1f });
}
// Fruit in rows on a sloping board.
inline void fruit(Builder &b, V3 from, V3 along, V3 back, int n, int rows, Tint skin, float r)
{
	b.stamps.clear();
	for (int k = 0; k < rows; ++k)
		for (int i = 0; i < n; ++i)
			b.stamps.push_back({ b.part, along * ((static_cast<float>(i) + 0.5f + 0.12f * shake(i, k)) / static_cast<float>(n)) + back * (static_cast<float>(k) / static_cast<float>(rows)) + kUp * (0.10f * shake(k, i)) });
	b.tint = skin;
	b.turned(from, from + kUp * (r * 1.7f), { { 0.0f, r * 0.8f }, { 0.4f, r }, { 0.8f, r * 0.7f }, { 1.0f, 0.0f } }, 6, false);
	b.use(skin);
}
// A pier with a small market on it.
void marketPier(Builder &b)
{
	begin(b);
	b.gives(5.0f, 22.0f, 10.0f);
	b.gives(5.0f, -8.0f, 10.0f);
	const Tint deck = { 0.37f, 0.245f, 0.135f, 0.85f, 0.0f, Wood };
	planks(b, { -11.8f, -35.6f, 0.0f }, kFore * 23.6f, kLeft * 1.6f, 55, deck);
	b.tint = shaded(deck, 0.65f);
	for (float s : { -1.0f, 1.0f })
	{
		repeat(b, kLeft * 21.8f, 4);
		bar(b, { s * 10.6f, -35.2f, -1.4f }, { s * 10.6f, -13.4f, -1.4f }, 0.75f);
		b.use(deck);
		for (float y : { 34.8f, 14.8f, -14.0f })
			pile(b, { s * 9.6f, y, -26.5f }, 32.4f, 1.0f);
		pile(b, { s * 9.6f, -34.0f, -26.5f }, 40.3f, 1.05f);
	}
	for (float y : { 34.8f, 14.8f, -14.0f, -34.0f })
	{
		b.tint = shaded(deck, 0.7f);
		bar(b, { -9.4f, y, -14.0f }, { 9.4f, y, -3.0f }, 0.45f);
	}
	b.tint = shaded(deck, 0.8f);
	bar(b, { -9.6f, -34.0f, 6.4f }, { 9.6f, -34.0f, 6.0f }, 0.45f);
	// The stalls, their boards sloping to the customers in front.
	const Tint box = { 0.55f, 0.47f, 0.36f, 0.9f, 0.0f, Boards }, cloth = { 0.40f, 0.245f, 0.155f, 0.9f, 0.0f, Boards };
	struct Stall { float y0, y1; Tint roof; float back, front; };
	static const Stall stalls[3] = { { 15.2f, 29.4f, { 0.42f, 0.255f, 0.16f, 0.9f, 0.0f, Boards }, 10.0f, 11.6f }, { -14.4f, -0.4f, { 0.50f, 0.43f, 0.26f, 0.95f, 0.0f, Boards }, 10.6f, 12.4f }, { -28.0f, -15.4f, { 0.40f, 0.235f, 0.15f, 0.9f, 0.0f, Boards }, 12.2f, 10.8f } };
	for (int i = 0; i < 3; ++i)
	{
		const Stall &s = stalls[i];
		const float w = s.y1 - s.y0;
		b.tint = box;
		const Ring side = { { 2.0f, 0.0f, 0.0f }, { 7.0f, 0.0f, 0.0f }, { 7.0f, 0.0f, 3.4f }, { 2.0f, 0.0f, 5.4f } };
		Ring a, c;
		for (V3 p : side)
		{
			a.push_back(p + kLeft * s.y0);
			c.push_back(p + kLeft * s.y1);
		}
		b.block({ a, c });
		b.tint = shaded(box, 0.7f); // trays
		repeat(b, kLeft * (w / 3.0f), 4);
		bar(b, { 2.0f, s.y0 + 0.1f, 5.6f }, { 7.1f, s.y0 + 0.1f, 3.6f }, 0.3f);
		b.use(box);
		bar(b, { 7.1f, s.y0, 3.6f }, { 7.1f, s.y1, 3.6f }, 0.32f);
		static const Tint fruits[3][3] = { { { 0.16f, 0.40f, 0.08f, 0.55f, 0.0f, Bare }, { 0.55f, 0.50f, 0.09f, 0.55f, 0.0f, Bare }, { 0.12f, 0.33f, 0.09f, 0.55f, 0.0f, Bare } }, { { 0.62f, 0.07f, 0.04f, 0.4f, 0.0f, Bare }, { 0.72f, 0.52f, 0.10f, 0.5f, 0.0f, Bare }, { 0.48f, 0.05f, 0.05f, 0.4f, 0.0f, Bare } }, { { 0.70f, 0.32f, 0.05f, 0.5f, 0.0f, Bare }, { 0.34f, 0.42f, 0.12f, 0.6f, 0.0f, Bare }, { 0.60f, 0.52f, 0.40f, 0.7f, 0.0f, Bare } } };
		for (int k = 0; k < 3; ++k)
			fruit(b, { 6.4f, s.y0 + 0.4f + w / 3.0f * static_cast<float>(k), 3.7f }, kLeft * (w / 3.0f - 0.6f), { -4.2f, 0.0f, 1.65f }, 5, 4, fruits[i][k], 0.52f);
		b.tint = kBamboo; // poles, a cover on them
		for (float y : { s.y0 + 0.4f, s.y1 - 0.4f })
		{
			b.rod({ 1.6f, y, 0.0f }, { 1.6f, y, s.back }, 0.22f, 5);
			b.rod({ 7.6f, y, 0.0f }, { 7.6f, y, s.front }, 0.22f, 5);
			b.rod({ 0.4f, y, s.back + (s.back - s.front) * 0.2f }, { 9.0f, y, s.front - (s.back - s.front) * 0.23f }, 0.2f, 5);
		}
		const float slope = (s.front - s.back) / 6.0f;
		if (i == 1)
			thatch(b, { 9.0f, s.y0 - 0.4f, s.front + slope * 1.4f - 0.4f }, { 9.0f, s.y1 + 0.4f, s.front + slope * 1.4f - 0.4f }, { 0.2f, s.y1 + 0.4f, s.back - slope * 1.4f + 0.2f }, { 0.2f, s.y0 - 0.4f, s.back - slope * 1.4f + 0.2f }, 4, { 0.56f, 0.48f, 0.29f, 0.95f, 0.0f, Boards });
		else
			sheets(b, { 9.0f, s.y0 - 0.4f, s.front + slope * 1.4f + 0.3f }, { 9.0f, s.y1 + 0.4f, s.front + slope * 1.4f + 0.3f }, { 0.2f, s.y1 + 0.4f, s.back - slope * 1.4f + 0.3f }, { 0.2f, s.y0 - 0.4f, s.back - slope * 1.4f + 0.3f }, 5, 1, s.roof, cloth, 0.25f, 0.3f);
	}
	// An open crate and sacks between them, baskets, a lantern under each roof.
	b.tint = { 0.44f, 0.31f, 0.19f, 0.9f, 0.0f, Boards };
	b.loft({ rectAt(2.2f, 7.2f, 2.0f, 12.6f, -0.1f), rectAt(2.2f, 7.2f, 2.0f, 12.6f, 4.8f), rectAt(2.7f, 6.7f, 2.5f, 12.1f, 4.8f), rectAt(2.7f, 6.7f, 2.5f, 12.1f, 3.6f) }, false, false);
	b.tint = { 0.40f, 0.25f, 0.12f, 0.95f, 0.0f, Bare };
	++b.shape;
	b.face(rectAt(2.7f, 6.7f, 2.5f, 12.1f, 3.6f));
	fruit(b, { 3.4f, 2.8f, 3.5f }, kLeft * 9.2f, { 3.4f, 0.0f, 0.0f }, 8, 4, { 0.60f, 0.36f, 0.10f, 0.6f, 0.0f, Bare }, 0.55f);
	for (V3 p : { V3{ -1.6f, 24.0f, 0.0f }, V3{ -2.0f, 20.6f, 0.0f }, V3{ -1.6f, -6.0f, 0.0f }, V3{ 8.6f, 14.0f, 0.0f } })
	{
		b.tint = { 0.52f, 0.40f, 0.22f, 0.9f, 0.0f, Brick, 0.32f, 0.22f, 0.11f };
		b.turned(p, p + kUp * 2.0f, { { 0.0f, 1.0f }, { 0.9f, 1.5f }, { 1.0f, 1.4f }, { 1.0f, 0.0f } }, 9, false);
	}
	for (V3 p : { V3{ 0.4f, 4.0f, 0.0f }, V3{ 0.0f, 7.4f, 0.0f } })
	{
		b.tint = { 0.50f, 0.44f, 0.33f, 0.95f, 0.0f, Bare };
		b.turned(p, p + kUp * 3.0f, { { 0.0f, 1.3f }, { 0.3f, 1.6f }, { 0.75f, 1.3f }, { 0.85f, 0.5f }, { 1.0f, 0.8f } }, 8);
	}
	for (float y : { 22.3f, -7.4f, -21.7f })
	{
		b.tint = { 0.62f, 0.09f, 0.055f, 0.6f, 0.0f, Bare };
		const V3 p = { 8.2f, y, 8.4f };
		b.turned(p, p + kUp * 1.9f, { { 0.0f, 0.4f }, { 0.25f, 0.95f }, { 0.75f, 0.95f }, { 1.0f, 0.4f } }, 8);
		for (V3 d : { kFore, kLeft, kAft, kRight })
			lit(b, p + kUp * 0.95f + d * 0.9f, cross(kUp, d), kUp, 1.0f, 1.2f);
	}

	{
		const ByMen men(b);
		b.tint = kTeam;
		for (float s : { -1.0f, 1.0f })
			b.block({ rectAt(s * 12.4f - 0.5f, s * 12.4f + 0.5f, -35.6f, 50.0f, -1.6f), rectAt(s * 12.4f - 0.5f, s * 12.4f + 0.5f, -35.6f, 50.0f, 0.3f) });
	}
	sandbags(b, { -8.4f, 8.0f, 0.1f }, { -8.4f, 38.0f, 0.1f });
	sandbags(b, { -8.4f, -16.0f, 0.1f }, { -8.4f, 4.0f, 0.1f });
	sandbags(b, { -10.0f, -30.4f, 0.0f }, { 10.0f, -30.4f, 0.0f });
	sandbags(b, { -10.0f, 46.0f, 0.0f }, { 10.0f, 46.0f, 0.0f });
	for (float s : { -1.0f, 1.0f })
		coils(b, { { s * 12.4f, -33.0f, 0.4f }, { s * 12.4f, 33.0f, 0.4f } }, 3.2f);
	flagOfTheirs(b, { -2.0f, 34.8f, -5.0f });
}

// ---- The listening post ----

// A block of sandy bricks under a mansard of brown boards, a lattice mast with two dishes growing out of its roof.
void listeningPost(Builder &b)
{
	begin(b);
	b.gives(16.0f, 14.0f, 15.0f);
	b.gives(-14.0f, -8.0f, 16.0f);
	b.gives(4.0f, 18.0f, 14.0f);
	const float x0 = -19.2f, x1 = 19.2f, y0 = -12.0f, y1 = 21.2f;
	const Tint sandy = { 0.56f, 0.46f, 0.30f, 0.9f, 0.0f, Brick, 0.42f, 0.35f, 0.24f }, slate = { 0.36f, 0.215f, 0.13f, 0.8f, 0.0f, Boards }, curb = { 0.60f, 0.56f, 0.47f, 0.85f, 0.0f, Bare }, sign = { 0.50f, 0.045f, 0.035f, 0.7f, 0.0f, Bare }, light = { 0.80f, 0.68f, 0.42f, 0.7f, 0.0f, Bare }, rods = { 0.42f, 0.43f, 0.45f, 0.5f, 0.4f };
	const Line plan = rect(x0, x1, y0, y1);
	b.tint = { 0.40f, 0.36f, 0.29f, 0.9f, 0.0f, Concrete };
	b.loft({ flat(grown(plan, 0.5f), -0.2f), flat(grown(plan, 0.5f), 1.6f), flat(plan, 1.9f) }, false, false);
	b.tint = sandy;
	b.loft({ flat(plan, 1.7f), flat(plan, 17.0f) }, false, false);
	// Barred windows, the boards with their slogans in our made-up writing.
	const WallSide front = sideOf(Front, x0, x1, y0, y1), left = sideOf(Left, x0, x1, y0, y1), back = sideOf(Back, x0, x1, y0, y1), right = sideOf(Right, x0, x1, y0, y1);
	auto holes = [&](const WallSide &s, const Spots &at) {
		for (P2 p : at)
		{
			barred(b, s.at(p.x, p.y), s.right, 3.0f, 2.6f);
			lit(b, s.at(p.x, p.y, 0.35f), s.right, kUp, 2.6f, 2.2f);
		}
	};
	holes(front, { { 14.4f, 12.0f }, { 30.6f, 12.0f } });
	holes(left, { { 4.0f, 9.6f }, { 28.6f, 9.6f }, { 33.6f, 9.6f } });
	holes(back, { { 3.4f, 9.6f }, { 19.6f, 9.6f }, { 25.0f, 9.6f }, { 30.0f, 9.6f } });
	holes(right, { { 24.6f, 10.4f }, { 32.6f, 10.4f } });
	auto notice = [&](const WallSide &s, float a, float z, float w, float h, const char *big) {
		b.tint = shaded(sign, 0.6f);
		b.plaque(s.at(a, z), s.right, kUp, w + 0.6f, h + 0.6f, 0.25f);
		b.tint = sign;
		b.plaque(s.at(a, z, 0.25f), s.right, kUp, w, h, 0.12f);
		b.tint = light;
		writing(b, s.at(a, z + h * 0.19f, 0.39f), s.right, kUp, w * 0.88f, h * 0.46f, big);
		for (float k : { -0.16f, -0.32f })
		{
			b.stamps.clear();
			const float unit_ = w / 9.0f;
			for (int i = 0; i < 8; ++i)
				if ((i * 5 + (k < -0.2f ? 2 : 0)) % 7 != 0)
					b.stamps.push_back({ b.part, s.right * (unit_ * static_cast<float>(i)) });
			sheet(b, s.at(a - w * 0.5f + unit_, z + h * k, 0.39f), s.right, kUp, unit_ * 0.7f, h * 0.07f);
			b.use(light);
		}
	};
	notice(left, x1 - 3.1f, 9.4f, 18.4f, 7.0f, "TKHNXO");
	notice(back, y1 - 10.2f, 9.0f, 10.4f, 5.8f, "ZEKH");
	notice(front, 11.3f - y0, 7.2f, 10.4f, 5.6f, "HXTO");
	// The owner's colour round the eaves, the mansard, its curb, the sunken roof.
	b.tint = shaded(slate, 0.6f);
	b.loft({ flat(plan, 15.9f), flat(rect(-20.6f, 20.6f, -14.6f, 22.4f), 16.2f) }, false, false);
	const Line eaves = rect(-20.9f, 20.9f, -15.1f, 22.7f), top = rect(-13.9f, 13.9f, -8.1f, 15.5f);
	{
		const Aside aside(b);
		b.on("BODY", "HOUSECOLOR01");
		b.tint = kTeam;
		b.loft({ flat(grown(eaves, 0.0f), 16.0f), flat(grown(eaves, 0.5f), 16.1f), flat(grown(eaves, 0.5f), 17.5f), flat(grown(eaves, -0.4f), 17.8f) }, false, false);
	}
	b.tint = slate;
	b.loft({ flat(eaves, 17.2f), flat(top, 25.2f) }, false, false);
	b.tint = shaded(slate, 0.7f); // battens over its boards, a ridge at each corner
	for (int i = 0; i < 4; ++i)
	{
		const WallSide s = sideOf(static_cast<Facing>(i), -20.9f, 20.9f, -15.1f, 22.7f), t = sideOf(static_cast<Facing>(i), -13.9f, 13.9f, -8.1f, 15.5f);
		const int n = static_cast<int>(t.width / 3.4f);
		repeat(b, t.right * (t.width / static_cast<float>(n)), n);
		const float a = t.width * 0.5f / static_cast<float>(n);
		bar(b, s.at(a + 7.0f, 17.4f), t.at(a, 25.3f), 0.28f);
		b.use(b.tint);
		bar(b, s.at(0.1f, 17.5f, -0.1f), t.at(0.0f, 25.4f), 0.5f);
	}
	b.tint = curb;
	b.loft({ flat(grown(top, 0.5f), 24.7f), flat(grown(top, 0.5f), 26.0f), flat(grown(top, -1.1f), 26.0f), flat(grown(top, -1.1f), 23.6f) }, false, false);
	b.tint = kTar;
	++b.shape;
	b.face(flat(grown(top, -1.1f), 23.7f));
	// The porch of field stones, a path to it; a shed of dark boards on the other side.
	const Tint tin = { 0.33f, 0.32f, 0.25f, 0.7f, 0.1f, Scrap, 0.26f, 0.18f, 0.10f }, tin2 = { 0.27f, 0.27f, 0.22f, 0.75f, 0.1f, Scrap, 0.30f, 0.20f, 0.11f };
	b.tint = { 0.52f, 0.40f, 0.23f, 0.9f, 0.0f, Stone, 0.22f, 0.17f, 0.11f };
	for (float y : { -9.8f, 1.0f })
		b.block({ rectAt(19.0f, 26.2f, y, y + 4.2f, -0.1f), rectAt(19.0f, 26.2f, y, y + 4.2f, 10.6f) }, false, true);
	b.block({ rectAt(19.0f, 26.2f, -9.8f, 5.2f, 10.4f), { { 19.0f, -9.8f, 14.4f }, { 26.2f, -9.8f, 11.8f }, { 26.2f, 5.2f, 11.8f }, { 19.0f, 5.2f, 14.4f } } });
	ironDoor(b, front.at(-2.3f - y0, 1.6f, 0.2f), front.right, 5.4f, 8.8f);
	b.tint = { 0.46f, 0.41f, 0.32f, 0.9f, 0.0f, Ground };
	b.block({ rectAt(19.0f, 32.6f, -5.6f, 1.0f, -0.1f), rectAt(19.0f, 32.6f, -5.6f, 1.0f, 0.7f) }, false, true);
	sheets(b, { 27.6f, -10.6f, 11.4f }, { 27.6f, 6.0f, 11.4f }, { 19.0f, 6.0f, 14.8f }, { 19.0f, -10.6f, 14.8f }, 5, 1, tin, tin2);
	b.tint = { 0.27f, 0.225f, 0.165f, 0.9f, 0.0f, Boards };
	b.block({ rectAt(-16.6f, 1.6f, -19.6f, -11.8f, -0.1f), { { -16.6f, -19.6f, 11.6f }, { 1.6f, -19.6f, 11.6f }, { 1.6f, -11.8f, 15.0f }, { -16.6f, -11.8f, 15.0f } } });
	sheets(b, { -17.2f, -20.3f, 11.4f }, { 2.2f, -20.3f, 11.4f }, { 2.2f, -11.8f, 15.3f }, { -17.2f, -11.8f, 15.3f }, 6, 1, tin2, tin);
	const WallSide shed = sideOf(Right, -16.6f, 1.6f, -19.6f, -11.8f);
	ironDoor(b, shed.at(5.4f, 0.2f), shed.right, 4.6f, 8.6f, { 0.16f, 0.25f, 0.27f, 0.6f, 0.2f });
	notice(shed, 13.0f, 4.4f, 7.2f, 6.0f, "XTH");
	b.tint = kHazard;
	b.plaque(shed.at(12.2f, 9.4f), shed.right, kUp, 1.8f, 3.0f, 0.15f);
	b.tint = light;
	b.plaque(shed.at(15.2f, 9.4f), shed.right, kUp, 1.8f, 3.0f, 0.15f);
	// On the roof: coolers, a case, rods of all lengths.
	cooler(b, -2.0f, 4.6f, 8.0f, 13.4f, 23.7f, 3.8f);
	cooler(b, -12.0f, -8.0f, 3.4f, 9.0f, 23.7f, 3.4f);
	cooler(b, 6.0f, 11.4f, -6.0f, -1.4f, 23.7f, 3.2f);
	b.tint = kGreyCase;
	b.box(-1.4f, 3.4f, -4.8f, -1.6f, 23.7f, 27.4f, 0.15f);
	b.tint = kGrille;
	b.plaque({ 1.0f, -1.55f, 25.6f }, kAft, kUp, 1.6f, 1.6f, 0.1f);
	{
		const Aside aside(b);
		b.on("BODY", "EXTRA ANTENNA");
		b.tint = rods;
		const V3 foot = { 2.2f, 12.0f, 23.7f };
		b.turned(foot, foot + V3{ 0.3f, 0.0f, 17.4f }, { { 0.0f, 0.5f }, { 0.1f, 0.42f }, { 1.0f, 0.12f } }, 6);
		for (float z : { 9.0f, 11.6f, 14.0f })
			bar(b, foot + V3{ -2.0f + z * 0.05f, 0.0f, z }, foot + V3{ 2.0f - z * 0.05f, 0.0f, z }, 0.10f);
	}
	b.tint = rods;
	for (V3 p : { V3{ 9.6f, 6.0f, 12.0f }, V3{ 10.6f, 9.2f, 9.0f }, V3{ 11.4f, 12.8f, 14.6f } })
		b.turned({ p.x, p.y, 23.7f }, { p.x, p.y, 23.7f + p.z }, { { 0.0f, 0.42f }, { 0.12f, 0.24f }, { 1.0f, 0.10f } }, 6);
	// The mast: four legs drawing together, braces, a tall rod.
	const V3 c = { -8.1f, -2.7f, 0.0f };
	const Tint steel = { 0.155f, 0.175f, 0.20f, 0.55f, 0.5f };
	auto leg = [&](int i, float t) { const float r = mix(3.7f, 1.7f, t); return c + V3{ (i == 0 || i == 3) ? r : -r, i < 2 ? r : -r, 24.0f + 26.4f * t }; };
	for (int part = 0; part < 2; ++part) // the inner braces hang on a joint of their own
	{
		const Aside aside(b);
		b.on("BODY", part ? "INNERTWR" : "OUTERTWR");
		b.tint = steel;
		for (int i = 0; i < 4; ++i)
		{
			if (part == 0)
				bar(b, leg(i, 0.0f), leg(i, 1.0f), 0.36f);
			for (int k = 0; k < 6; ++k)
			{
				const float t0 = static_cast<float>(k) / 6.0f, t1 = static_cast<float>(k + 1) / 6.0f;
				const int j = (i + 1) % 4;
				if (part == 0)
					bar(b, leg(i, t1), leg(j, t1), 0.2f);
				else
				{
					bar(b, leg(i, t0), leg(j, t1), 0.15f);
					bar(b, leg(j, t0), leg(i, t1), 0.15f);
				}
			}
		}
	}
	b.tint = steel;
	b.box(c.x - 2.1f, c.x + 2.1f, c.y - 2.1f, c.y + 2.1f, 50.2f, 50.9f, 0.1f);
	b.tint = rods;
	b.turned(c + kUp * 50.6f, c + kUp * 76.7f, { { 0.0f, 0.95f }, { 0.35f, 0.7f }, { 0.36f, 0.5f }, { 0.75f, 0.34f }, { 1.0f, 0.12f } }, 8);
	const V3 ways[2] = { unit(V3{ 1.0f, -0.25f, 0.06f }), unit(V3{ -0.1f, 1.0f, 0.06f }) }, spots[2] = { { -4.6f, -4.4f, 44.0f }, { -8.2f, 0.4f, 37.6f } };
	for (int i = 0; i < 2; ++i) // drums with bulging covers
	{
		b.tint = { 0.62f, 0.62f, 0.60f, 0.6f, 0.0f, Smooth };
		b.turned(spots[i] - ways[i] * 0.6f, spots[i] + ways[i] * 3.0f, { { 0.0f, 2.0f }, { 0.12f, 4.6f }, { 0.75f, 4.8f }, { 0.8f, 4.5f }, { 0.93f, 3.0f }, { 1.0f, 0.0f } }, 16);
		b.tint = kGreyCase;
		bar(b, spots[i] - ways[i] * 0.4f, V3{ c.x, c.y, spots[i].z } + ways[i] * 1.0f, 0.6f);
	}
}

// ---- The long wall ----

const Tint kWallBrown = { 0.40f, 0.35f, 0.275f, 0.92f, 0.0f, Stone, 0.17f, 0.15f, 0.12f }, kWallCut = { 0.48f, 0.44f, 0.36f, 0.9f, 0.0f, Ground }, kWallCap = { 0.62f, 0.56f, 0.46f, 0.88f, 0.0f, Bare }, kWallRubble = { 0.42f, 0.395f, 0.36f, 0.95f, 0.0f, Stone, 0.16f, 0.14f, 0.12f }, kWallWalk = { 0.36f, 0.335f, 0.245f, 0.92f, 0.0f, Brick, 0.24f, 0.225f, 0.165f };

// A wall of field stones, its outline along it and up.
inline void stones(Builder &b, const WallSide &s, const std::vector<P2> &outline)
{
	Ring r;
	for (P2 p : outline)
		r.push_back(s.at(p.x, p.y));
	++b.shape;
	b.face(r);
}
// Leaves climbing a wall, in tufts, thickest at its foot. open: where it may grow.
template <class F> inline void ivy(Builder &b, const WallSide &s, float z0, float z1, int n, F open, float off = 0.15f)
{
	for (int kind = 0; kind < 6; ++kind)
	{
		Spots at;
		for (int i = kind; i < n; i += 6)
		{
			const float u = shake(i, 1) * 0.5f + 0.5f, a = std::clamp(s.width * (static_cast<float>(i) + 0.8f * shake(i, 9) + 0.5f) / static_cast<float>(n), 4.1f, s.width - 4.1f), z = z0 + 2.6f + (z1 - z0 - 5.0f) * u * u;
			if (open(a, z))
				at.push_back({ a, z });
		}
		if (at.empty())
			continue;
		put(b, s, at);
		const V3 o = s.at(at[0].x, at[0].y, off), out = s.out();
		++b.shape;
		for (int k = 0; k < 13; ++k)
		{
			const float a = 2.9f * shake(k, kind + 20) * (1.0f - 0.25f * shake(k, kind + 40)), z = 3.1f * shake(k, kind + 60), size = 0.72f + 0.26f * shake(k, kind + 80), lean = 0.25f + 0.2f * shake(k, kind);
			const V3 c = o + s.right * a + kUp * z + out * (0.06f * static_cast<float>(k % 4)), side = s.right * size + kUp * (0.35f * size * shake(k, 3));
			b.tint = { 0.17f + 0.08f * shake(k, kind + 5), 0.27f + 0.09f * shake(k, kind + 7), 0.06f, 0.75f, 0.0f, Bare };
			b.face({ c - side, c - kUp * (size * 1.35f) + out * lean, c + side, c + kUp * (size * 0.8f) });
		}
	}
	b.use(kWallBrown);
}
// Grass along the foot of a wall.
template <class F> inline void grass(Builder &b, const WallSide &s, int n, F open)
{
	for (int kind = 0; kind < 4; ++kind)
	{
		Spots at;
		for (int i = kind; i < n; i += 4)
		{
			const float a = 1.8f + (s.width - 3.6f) * (static_cast<float>(i) + 0.5f + 0.5f * shake(i, 4)) / static_cast<float>(n);
			if (open(a, 0.5f))
				at.push_back({ a, 0.0f });
		}
		if (at.empty())
			continue;
		put(b, s, at);
		const V3 o = s.at(at[0].x, -0.1f, 0.1f), out = s.out();
		++b.shape;
		for (int k = 0; k < 7; ++k)
		{
			const V3 c = o + s.right * (0.26f * static_cast<float>(k * 2 - 6)) + out * (0.12f * static_cast<float>(k % 3)), tip = c + s.right * (0.6f * shake(k, kind)) + out * (0.4f + 0.3f * shake(k, kind + 2)) + kUp * (1.9f + 0.9f * shake(k, kind + 4));
			b.tint = { 0.15f, 0.27f + 0.05f * shake(k, kind), 0.075f, 0.85f, 0.0f, Bare };
			b.face({ c - s.right * 0.28f, c + s.right * 0.28f, tip });
		}
	}
	b.use(kWallBrown);
}
// The parapet on a wall's edge: a ledge under it, merlons with caps and loopholes. mid: the middle one rises higher by this much.
inline void battlement(Builder &b, const WallSide &s, const std::vector<float> &at, float wide, float mid = 0.0f)
{
	const float z0 = 33.0f, z1 = 37.4f, top = 43.0f, thick = 3.0f;
	auto across = [&](float a, float z, float in, float out) { return std::array<V3, 2>{ s.at(a, z, out), s.at(a, z, -in) }; };
	auto length2 = [&](float low, float high, float in, float out, Tint t, bool under) {
		auto end = [&](float a) { const std::array<V3, 2> p = across(a, low, in, out), q = across(a, high, in, out); return Ring{ p[0], p[1], q[1], q[0] }; };
		b.tint = t;
		std::vector<Ring> rings;
		const int n = std::max(static_cast<int>(std::ceil(s.width / 25.0f)), 1);
		for (int i = 0; i <= n; ++i)
			rings.push_back(end(s.width * static_cast<float>(i) / static_cast<float>(n)));
		b.block(rings, under, under);
	};
	const float was = b.plates;
	b.plates = 0.42f;
	length2(z0 - 1.0f, z1, thick, 0.0f, kWallCut, true);
	length2(z0 - 1.9f, z0 - 0.7f, 0.2f, 0.55f, kWallCap, true);
	length2(z1 - 0.05f, z1 + 0.5f, thick + 0.15f, 0.2f, kWallCap, true);
	for (int kind = 0; kind < 2; ++kind) // the middle one by itself where it is higher
	{
		Spots put_;
		for (size_t i = 0; i < at.size(); ++i)
			if ((mid > 0.0f && i == at.size() / 2u) == (kind == 1))
				put_.push_back({ at[i], 0.0f });
		if (put_.empty())
			continue;
		put(b, s, put_);
		const float a = put_[0].x, h = top + (kind ? mid : 0.0f), w0 = wide * 0.5f, w1 = wide * 0.41f;
		auto ring = [&](float w, float z, float g) { return Ring{ s.at(a - w, z, -thick - g), s.at(a - w, z, g), s.at(a + w, z, g), s.at(a + w, z, -thick - g) }; };
		b.tint = kWallCut;
		b.block({ ring(w0, z1 + 0.4f, -0.05f), ring(w1, h, -0.05f) }, false, false);
		b.tint = kWallCap;
		b.block({ ring(w1 + 0.25f, h - 0.05f, 0.2f), ring(w1 + 0.15f, h + 0.7f, 0.1f) });
		b.tint = kGloom;
		b.plaque(s.at(a, z1 - 1.6f), s.right, kUp, 1.1f, 2.2f, 0.06f);
	}
	b.plates = was;
	b.use(kWallCut);
}
// The way along its top: worn bricks between kerbs, a strip of lighter stone every so often.
inline void walk(Builder &b, float x, float y0, float y1)
{
	const float z = 33.0f;
	b.tint = kWallWalk;
	paved(b, -x, x, y0, y1, z);
	b.tint = kWallCap;
	for (float s : { -1.0f, 1.0f })
	{
		const int n = std::max(static_cast<int>(std::ceil((y1 - y0) / 25.0f)), 1);
		const float d = (y1 - y0) / static_cast<float>(n);
		repeat(b, kLeft * d, n);
		b.block({ rectAt(s * (x - 0.6f) - 0.7f, s * (x - 0.6f) + 0.7f, y0, y0 + d, z - 0.1f), rectAt(s * (x - 0.6f) - 0.7f, s * (x - 0.6f) + 0.7f, y0, y0 + d, z + 0.35f) }, false, true);
		b.use(kWallCap);
	}
	b.tint = shaded(kWallWalk, 1.3f);
	for (float k : { -0.34f, 0.0f, 0.34f })
	{
		++b.shape;
		b.face(rectAt(x * 2.0f * k - 0.4f, x * 2.0f * k + 0.4f, y0, y1, z + 0.06f));
	}
}
// The end of a piece, where another one is set against it: the rubble the wall is filled with.
inline void innards(Builder &b, V3 from, V3 to)
{
	const V3 right = unit(to - from);
	const WallSide s = { from, right, length(to - from) };
	b.tint = kWallRubble;
	++b.shape;
	b.face({ s.at(0.0f, 0.0f), s.at(s.width, 0.0f), s.at(s.width, 33.0f), s.at(0.0f, 33.0f) });
	b.tint = kWallCap;
	b.stamps.clear();
	for (int i = 0; i < 14; ++i)
		b.stamps.push_back({ b.part, right * (s.width * (0.42f + 0.40f * shake(i, 3))) + kUp * (13.0f + 12.0f * shake(i, 8)) });
	b.tint = shaded(kWallRubble, 1.15f);
	b.tint.kind = Bare;
	b.plaque(s.at(2.0f, 1.6f, -0.02f), right, kUp, { { -1.5f, -0.5f }, { 0.4f, -1.0f }, { 1.6f, -0.1f }, { 1.0f, 0.9f }, { -0.9f, 0.8f } }, 0.10f);
	b.use(kWallRubble);
}
// A length of it, whole or with an arch under it. half, rise: of the arch.
struct Rampart { float x, y0, y1; std::vector<float> merlons; float half = 0.0f, rise = 0.0f, drop = 0.0f; bool green = false; };
void rampart(Builder &b, const Rampart &r)
{
	begin(b);
	if (r.drop == 0.0f)
	{
		b.gives(r.x - 2.0f, r.y0 * 0.45f, 18.0f);
		b.gives(-r.x + 2.0f, r.y1 * 0.4f, 18.0f);
	}
	b.aim({ 0.0f, 0.0f, -r.drop }, 0.0f);
	const float width = r.y1 - r.y0, m = width * 0.5f;
	Line arc; // from the left foot of the arch to the right one, along the wall
	if (r.half > 0.0f)
		for (int i = 0; i <= 14; ++i)
		{
			const float q = 3.1415927f * (1.0f - static_cast<float>(i) / 14.0f);
			arc.push_back({ m + r.half * std::cos(q), r.rise * std::sin(q) });
		}
	auto under = [&](float a) { const float k = (a - m) / std::max(r.half, 0.01f); return r.half > 0.0f && std::fabs(k) < 1.0f ? r.rise * std::sqrt(1.0f - k * k) : 0.0f; };
	for (Facing f : { Front, Back })
	{
		const WallSide s = sideOf(f, -r.x, r.x, r.y0, r.y1);
		std::vector<P2> outline = { { 0.0f, 0.0f } };
		outline.insert(outline.end(), arc.begin(), arc.end());
		outline.insert(outline.end(), { { width, 0.0f }, { width, 32.4f }, { 0.0f, 32.4f } });
		b.tint = kWallBrown;
		stones(b, s, outline);
		std::vector<float> at;
		for (float y : r.merlons)
			at.push_back(f == Front ? y - r.y0 : r.y1 - y);
		battlement(b, s, at, width > 80.0f || r.merlons.size() < 5u ? 10.6f : 11.4f);
		if (!arc.empty()) // cut stones round the arch
		{
			for (size_t i = 0; i + 1u < arc.size(); ++i)
			{
				auto out = [&](P2 p, float g) { const float dx = (p.x - m) / (r.half * r.half), dy = p.y / (r.rise * r.rise), l = std::sqrt(dx * dx + dy * dy); return P2{ std::clamp(p.x + g * dx / l, 0.0f, width), p.y + g * dy / l }; };
				const P2 e0 = arc[i], e1 = arc[i + 1u], a = { mix(e0.x, e1.x, 0.05f), mix(e0.y, e1.y, 0.05f) }, c = { mix(e0.x, e1.x, 0.95f), mix(e0.y, e1.y, 0.95f) }, a1 = out(a, 3.0f), c1 = out(c, 3.0f);
				auto at3 = [&](P2 p, float off) { return s.at(p.x, p.y, off); };
				b.tint = shaded(kWallCap, i & 1u ? 0.96f : 0.76f);
				b.block({ { at3(a, -0.4f), at3(c, -0.4f), at3(c1, -0.4f), at3(a1, -0.4f) }, { at3(a, 0.4f), at3(c, 0.4f), at3(c1, 0.4f), at3(a1, 0.4f) } }, false, true);
			}
		}
		auto open = [&](float a, float z) { return z > under(a) + 3.4f && (r.half <= 0.0f || std::min(under(a - 2.8f), under(a + 2.8f)) + 2.0f < z + 3.0f) && z > std::max(under(a - 2.6f), under(a + 2.6f)) + 1.2f; };
		if (r.green)
		{
			const int n = static_cast<int>(width * 0.95f);
			ivy(b, s, 0.0f, 33.0f, n, open);
			WallSide over = s;
			ivy(b, over, 24.0f, 41.0f, n / 3, open, 0.7f);
		}
		else if (r.drop == 0.0f)
			grass(b, s, static_cast<int>(width / 2.6f), [&](float a, float) { return under(a) <= 0.0f; });
	}
	if (!arc.empty()) // the vault
	{
		b.tint = shaded(kWallBrown, 0.75f);
		for (size_t i = 0; i + 1u < arc.size(); ++i)
			for (int k = 0; k < 3; ++k)
			{
				const float x0 = -r.x + r.x * 2.0f * static_cast<float>(k) / 3.0f, x1 = x0 + r.x * 2.0f / 3.0f, a = r.y0 + arc[i].x, c = r.y0 + arc[i + 1u].x;
				b.face({ { x0, a, arc[i].y }, { x0, c, arc[i + 1u].y }, { x1, c, arc[i + 1u].y }, { x1, a, arc[i].y } });
			}
	}
	walk(b, r.x - 2.9f, r.y0, r.y1);
	innards(b, { r.x, r.y1, 0.0f }, { -r.x, r.y1, 0.0f });
	innards(b, { -r.x, r.y0, 0.0f }, { r.x, r.y0, 0.0f });
	b.level();
}
template <bool Green> void longWall(Builder &b) { rampart(b, { 29.3f, -56.8f, 56.8f, { -48.6f, -32.4f, -16.2f, 0.0f, 16.2f, 32.4f, 48.6f }, 0.0f, 0.0f, 0.0f, Green }); }
template <bool Green> void smallArch(Builder &b) { rampart(b, { 29.3f, -32.3f, 32.3f, { -24.0f, -8.0f, 8.0f, 24.0f }, 21.0f, 26.5f, Green ? 32.9f : 0.0f, Green }); }
void largeArchGreen(Builder &b) { rampart(b, { 29.3f, -43.0f, 41.6f, { -34.4f, -17.6f, -0.7f, 16.2f, 33.0f }, 39.6f, 26.0f, 32.9f, true }); }
void largeArch(Builder &b) { rampart(b, { 29.3f, -49.6f, 49.6f, { -41.2f, -24.7f, -8.2f, 8.2f, 24.7f, 41.2f }, 46.6f, 26.0f, 32.9f, false }); }

// The guard houses in it: a door between corner piers in every outer side, a deck of planks. outer: which sides are not built against.
struct Guard { float x0, x1, y0, y1; std::vector<Facing> outer; bool green; };
void guardHouse(Builder &b, const Guard &g)
{
	begin(b);
	b.gives(g.x1 - 5.0f, 1.0f, 15.0f);
	b.gives(g.x0 + 8.0f, -3.0f, 15.0f);
	const V3 corner[4] = { { g.x1, g.y0, 0.0f }, { g.x1, g.y1, 0.0f }, { g.x0, g.y1, 0.0f }, { g.x0, g.y0, 0.0f } };
	for (int i = 0; i < 4; ++i)
	{
		const Facing f = static_cast<Facing>(i);
		if (std::find(g.outer.begin(), g.outer.end(), f) == g.outer.end())
		{
			innards(b, corner[i], corner[(i + 1) % 4]);
			continue;
		}
		const WallSide s = sideOf(f, g.x0, g.x1, g.y0, g.y1);
		const float w = s.width, m = w * 0.5f;
		b.tint = kWallBrown;
		stones(b, s, { { 0.0f, 0.0f }, { w, 0.0f }, { w, 32.4f }, { 0.0f, 32.4f } });
		battlement(b, s, { w * 0.17f, m, w * 0.83f }, w * 0.22f, 4.6f);
		roundDoor(b, s, m, 0.2f, 8.4f, 16.0f, true, shaded(kWallCap, 0.85f), { 0.10f, 0.25f, 0.155f, 0.7f, 0.0f, Boards }, false, kIron);
		b.tint = kWallCap;
		b.plaque(s.at(m, 0.5f), s.right, kUp, 11.0f, 1.2f, 1.8f);
		for (float a : { w * 0.27f, w * 0.73f })
		{
			const float tall = g.green ? 6.4f : 3.8f, wide = g.green ? 1.5f : 3.0f;
			b.tint = shaded(kWallCap, 0.8f);
			b.plaque(s.at(a, 16.0f), s.right, kUp, wide + 1.8f, tall + 1.8f, 0.4f);
			b.tint = kGloom;
			b.plaque(s.at(a, 16.0f, 0.4f), s.right, kUp, wide, tall, 0.04f);
			lit(b, s.at(a, 16.0f, 0.46f), s.right, kUp, wide * 0.94f, tall * 0.96f);
			if (!g.green)
			{
				b.tint = kIron;
				for (float k : { -0.7f, 0.7f })
					bar(b, s.at(a + k, 14.1f, 0.5f), s.at(a + k, 17.9f, 0.5f), 0.14f);
			}
		}
		for (float a : { 3.9f, w - 3.9f }) // piers at its corners, their tops sloping back
		{
			auto ring = [&](float z, float off, float h) { return Ring{ s.at(a - h, z, -0.5f), s.at(a - h, z, off), s.at(a + h, z, off), s.at(a + h, z, -0.5f) }; };
			b.tint = kWallRubble;
			b.block({ ring(0.0f, 2.9f, 3.5f), ring(3.0f, 2.6f, 3.2f), ring(28.6f, 2.4f, 3.0f), ring(32.6f, 0.5f, 3.0f) }, false, false);
			b.tint = kWallCap;
			b.block({ ring(27.6f, 2.8f, 3.4f), ring(28.7f, 2.8f, 3.4f) });
		}
		auto open = [&](float a, float) { return std::fabs(a - m) > 7.8f && std::fabs(std::fabs(a - m) - w * 0.23f) > 3.8f; };
		if (g.green)
		{
			ivy(b, s, 0.0f, 32.0f, static_cast<int>(w * 1.0f), open, 0.2f);
			for (float a : { 3.9f, w - 3.9f })
			{
				const WallSide pier = { s.at(a - 4.6f, 0.0f, 2.55f), s.right, 9.2f };
				ivy(b, pier, 0.0f, 32.0f, 9, [](float, float) { return true; });
			}
		}
		else
			grass(b, s, static_cast<int>(w / 2.8f), [&](float a, float) { return std::fabs(a - m) > 6.6f && a > 8.4f && a < w - 8.4f; });
	}
	// The deck.
	const float in = 2.9f;
	b.tint = kGloom;
	paved(b, g.x0, g.x1, g.y0, g.y1, 32.4f);
	auto outer = [&](Facing f) { return std::find(g.outer.begin(), g.outer.end(), f) != g.outer.end() ? in : 0.0f; };
	const float a0 = g.x0 + outer(Back), a1 = g.x1 - outer(Front), c0 = g.y0 + outer(Right), c1 = g.y1 - outer(Left);
	const int n = static_cast<int>((c1 - c0) / 2.3f);
	const float half = (a1 - a0) * 0.5f;
	planks(b, { a0 + 0.3f, c0, 33.2f }, kFore * (half - 0.6f), kLeft * ((c1 - c0) / static_cast<float>(n)), n, { 0.42f, 0.30f, 0.18f, 0.88f, 0.0f, Wood }, 0.7f);
	planks(b, { a0 + half + 0.2f, c0, 33.2f }, kFore * (half - 0.6f), kLeft * ((c1 - c0) / static_cast<float>(n)), n, { 0.38f, 0.27f, 0.165f, 0.88f, 0.0f, Wood }, 0.7f);
	b.tint = kPlankBrown; // a hatch, a stack of shot
	b.box(a0 + 8.0f, a0 + 15.0f, c0 + 8.0f, c0 + 14.0f, 33.1f, 34.0f, 0.12f);
	b.tint = kIron;
	b.plaque({ a0 + 11.5f, c0 + 11.0f, 34.0f }, kFore, kLeft, 1.6f, 0.7f, 0.25f);
	crate(b, { a0 + 10.0f, c1 - 9.0f, 33.2f }, 4.0f, 3.4f, 3.2f, 0.2f);
	crate(b, { a0 + 14.8f, c1 - 8.0f, 33.2f }, 3.2f, 3.2f, 2.6f, -0.3f);
}
// A flag of the owner's on a pole at a corner of the guard house, numbered from there on.
void cornerFlag(Builder &b, const char *const joint[3], const V3 way[4])
{
	b.tint = kGreyCase;
	b.turned({ way[0].x, way[0].y, 28.0f }, { way[0].x, way[0].y, 47.4f }, { { 0.0f, 0.42f }, { 0.97f, 0.3f }, { 0.97f, 0.5f }, { 1.0f, 0.2f } }, 6);
	const float low[4] = { 39.8f, 39.6f, 39.6f, 39.8f }, high[4] = { 46.6f, 46.4f, 46.3f, 45.8f };
	streamer(b, joint, way, low, high, kTeam, kTeam);
}
const char *const kFlagOne[3] = { "HOUSECOLOR183", "HOUSECOLOR184", "HOUSECOLOR185" }, *const kFlagTwo[3] = { "HOUSECOLOR189", "HOUSECOLOR190", "HOUSECOLOR191" }, *const kFlagThree[3] = { "HOUSECOLOR192", "HOUSECOLOR193", "HOUSECOLOR194" }, *const kFlagFour[3] = { "HOUSECOLOR195", "HOUSECOLOR196", "HOUSECOLOR197" };
const V3 kFlagWay[4] = { { 31.9f, 22.1f, 0.0f }, { 31.9f, 26.2f, 0.0f }, { 31.3f, 29.7f, 0.0f }, { 29.6f, 32.4f, 0.0f } };
template <bool Green> void guardMiddle(Builder &b)
{
	guardHouse(b, { -29.3f, 29.3f, -26.1f, 26.1f, { Front, Back }, Green });
	const V3 two[4] = { { 31.9f, -22.5f, 0.0f }, { 32.1f, -18.5f, 0.0f }, { 32.9f, -15.1f, 0.0f }, { 33.6f, -11.9f, 0.0f } }, three[4] = { { -31.5f, 22.1f, 0.0f }, { -31.6f, 26.2f, 0.0f }, { -32.5f, 29.4f, 0.0f }, { -34.3f, 32.1f, 0.0f } }, four[4] = { { -31.5f, -22.6f, 0.0f }, { -32.8f, -19.1f, 0.0f }, { -33.9f, -15.7f, 0.0f }, { -35.1f, -12.7f, 0.0f } };
	cornerFlag(b, kFlagOne, kFlagWay);
	cornerFlag(b, kFlagTwo, two);
	cornerFlag(b, kFlagThree, three);
	cornerFlag(b, kFlagFour, four);
}
template <bool Green> void guardCorner(Builder &b)
{
	guardHouse(b, { -29.3f, 29.3f, -28.8f, 28.0f, { Front, Right }, Green });
	cornerFlag(b, kFlagOne, kFlagWay);
	const float y = Green ? -33.3f : -27.6f;
	const V3 four[4] = { { -25.9f, y, 0.0f }, { -22.4f, y - 2.0f, 0.0f }, { -19.8f, y - 4.4f, 0.0f }, { -17.4f, y - 6.5f, 0.0f } };
	cornerFlag(b, kFlagFour, four);
	if (!Green)
	{
		const V3 two[4] = { { 30.4f, -29.8f, 0.0f }, { 33.8f, -28.6f, 0.0f }, { 37.0f, -26.2f, 0.0f }, { 39.7f, -23.4f, 0.0f } };
		cornerFlag(b, kFlagTwo, two);
		return;
	}
	// A banner that hangs from a slanting pole.
	b.tint = kGreyCase;
	b.rod({ 28.6f, -30.8f, 30.6f }, { 48.6f, -33.4f, 34.0f }, 0.36f);
	const V3 left[4] = { { 40.9f, -33.0f, 33.0f }, { 41.2f, -30.8f, 29.1f }, { 41.6f, -29.4f, 25.9f }, { 42.1f, -28.1f, 22.7f } }, right[4] = { { 47.8f, -33.1f, 33.6f }, { 48.0f, -30.8f, 29.6f }, { 48.1f, -29.4f, 26.4f }, { 48.2f, -28.1f, 23.1f } };
	const Aside aside(b);
	for (int i = 0; i < 3; ++i)
	{
		b.on(kFlagTwo[i], kFlagTwo[i]);
		b.tint = kTeam;
		const V3 n = unit(cross(right[i] - left[i], left[i + 1] - left[i])) * 0.09f;
		b.block({ { left[i] - n, right[i] - n, right[i + 1] - n, left[i + 1] - n }, { left[i] + n, right[i] + n, right[i + 1] + n, left[i + 1] + n } });
	}
}
// A wedge that turns the wall: one outer side, two that others are set against.
void wallWedge(Builder &b)
{
	begin(b);
	b.gives(-24.0f, 10.0f, 16.0f);
	const V3 one = { -29.3f, 29.3f, 0.0f }, two = { -29.3f, -29.3f, 0.0f }, tip = { 22.6f, 1.7f, 0.0f };
	const WallSide s = { one, kRight, 58.6f };
	b.tint = kWallBrown;
	stones(b, s, { { 0.0f, 0.0f }, { 58.6f, 0.0f }, { 58.6f, 32.4f }, { 0.0f, 32.4f } });
	battlement(b, s, { 9.4f, 28.0f, 46.3f }, 11.4f);
	ivy(b, s, 0.0f, 33.0f, 56, [](float, float) { return true; });
	ivy(b, s, 24.0f, 41.0f, 13, [](float, float) { return true; }, 0.7f);
	innards(b, two, tip);
	innards(b, tip, one);
	b.tint = kWallWalk;
	++b.shape;
	b.face({ two + kUp * 33.0f, tip + kUp * 33.0f, one + kUp * 33.0f });
	b.tint = kWallCap;
	b.block({ { { -26.4f, -27.6f, 32.9f }, { -25.0f, -26.8f, 32.9f }, { -25.0f, 26.8f, 32.9f }, { -26.4f, 27.6f, 32.9f } }, { { -26.4f, -27.6f, 33.35f }, { -25.0f, -26.8f, 33.35f }, { -25.0f, 26.8f, 33.35f }, { -26.4f, 27.6f, 33.35f } } }, false, true);
	const Ring post = { { 19.2f, 0.0f, 32.8f }, { 22.6f, 1.7f, 32.8f }, { 19.2f, 3.6f, 32.8f } };
	Ring head = post, cap = post, over = post; // the stub of the inner parapet in the corner
	for (size_t i = 0; i < 3u; ++i)
	{
		head[i].z = 37.4f;
		cap[i].z = 37.35f;
		over[i].z = 37.9f;
	}
	b.tint = kWallCut;
	b.block({ post, head }, false, false);
	b.tint = kWallCap;
	b.block({ cap, over });
}
// What is left of it: heaps of its stones.
void wallRubble(Builder &b)
{
	begin(b);
	struct Heap { float x0, y0, x1, y1, h; };
	static const Heap heaps[14] = { { -10.9f, -9.8f, 9.9f, 5.3f, 6.9f }, { 12.2f, -1.9f, 19.1f, 4.5f, 2.6f }, { -4.1f, 5.0f, 5.8f, 12.3f, 5.7f }, { -25.3f, -16.0f, -9.0f, 4.0f, 6.9f }, { 2.8f, -27.3f, 8.7f, -21.3f, 2.4f }, { -42.8f, 7.5f, -19.7f, 20.9f, 6.9f }, { -15.8f, -26.5f, -9.9f, -20.4f, 2.4f }, { -13.8f, 9.2f, -7.3f, 16.0f, 3.2f }, { -6.2f, -5.2f, -0.3f, 0.9f, 2.6f }, { -32.7f, -20.9f, -22.9f, -13.6f, 5.7f }, { -2.6f, 17.9f, 19.7f, 31.7f, 6.9f }, { -23.0f, 16.7f, 0.1f, 30.2f, 6.9f }, { -11.2f, 13.9f, 5.7f, 24.5f, 5.7f }, { -13.2f, -28.3f, 5.2f, -9.6f, 6.6f } };
	int seed = 0;
	auto boulder = [&](V3 at, float r, float h) { // a cut stone, its corners broken, lying askew
		++seed;
		const float turn = 1.6f * shake(seed, 1), flat_ = 0.72f + 0.2f * shake(seed, 2);
		const V3 fore = { std::cos(turn), std::sin(turn), 0.18f * shake(seed, 3) }, side = { -std::sin(turn), std::cos(turn), 0.22f * shake(seed, 4) };
		auto ring = [&](float k, float z) {
			Ring o;
			static const Line shape = { { 1.0f, -0.55f }, { 1.0f, 0.5f }, { 0.55f, 0.95f }, { -0.6f, 1.0f }, { -1.0f, 0.45f }, { -0.95f, -0.6f }, { -0.45f, -1.0f }, { 0.6f, -0.95f } };
			for (size_t i = 0; i < shape.size(); ++i)
			{
				const float j = k * (1.0f + 0.13f * shake(seed, static_cast<int>(i) + 10)) * r;
				const V3 p = fore * (shape[i].x * j) + side * (shape[i].y * j * flat_);
				o.push_back(at + V3{ p.x, p.y, std::max(z + p.z, -0.2f) });
			}
			return o;
		};
		const int c = seed % 5;
		b.tint = c == 0 ? Tint{ 0.40f, 0.32f, 0.23f, 0.95f, 0.0f, Bare } : c == 3 ? Tint{ 0.46f, 0.44f, 0.39f, 0.95f, 0.0f, Bare } : Tint{ 0.35f + 0.04f * shake(seed, 5), 0.345f + 0.04f * shake(seed, 5), 0.335f + 0.04f * shake(seed, 5), 0.95f, 0.0f, Bare };
		b.block({ ring(0.95f, -0.1f), ring(1.0f, h * 0.55f), ring(0.80f, h) }, false, true);
	};
	for (const Heap &p : heaps)
	{
		const float w = p.x1 - p.x0, d = p.y1 - p.y0, least = std::min(w, d);
		const V3 c = { (p.x0 + p.x1) * 0.5f, (p.y0 + p.y1) * 0.5f, 0.0f };
		if (least < 7.0f)
		{
			boulder(c, least * 0.34f, p.h);
			boulder(c + V3{ w * 0.32f, d * 0.26f, 0.0f }, least * 0.17f, p.h * 0.5f);
			boulder(c + V3{ -w * 0.30f, d * 0.30f, 0.0f }, least * 0.15f, p.h * 0.4f);
			continue;
		}
		const V3 way = w > d ? V3{ w * 0.5f, 0.0f, 0.0f } : V3{ 0.0f, d * 0.5f, 0.0f }, cross_ = w > d ? V3{ 0.0f, d * 0.5f, 0.0f } : V3{ w * 0.5f, 0.0f, 0.0f };
		b.tint = { 0.29f, 0.265f, 0.225f, 1.0f, 0.0f, Earth }; // dust and small stones under them
		{
			auto ring = [&](float k, float z) { Ring o; for (int i = 0; i < 10; ++i) { const float a = 0.6283185f * static_cast<float>(i), j = k * (1.0f + 0.12f * shake(i, seed)); o.push_back(c + V3{ w * 0.48f * j * std::cos(a), d * 0.48f * j * std::sin(a), z }); } return o; };
			b.loft({ ring(0.96f, -0.1f), ring(0.66f, p.h * 0.28f), ring(0.24f, p.h * 0.5f) }, false, true);
		}
		boulder(c + kUp * (p.h * 0.42f), least * 0.21f, p.h * 0.58f);
		boulder(c + way * 0.42f + cross_ * 0.18f + kUp * (p.h * 0.12f), least * 0.23f, p.h * 0.55f);
		boulder(c - way * 0.45f - cross_ * 0.15f + kUp * (p.h * 0.10f), least * 0.22f, p.h * 0.52f);
		boulder(c + way * 0.12f - cross_ * 0.52f + kUp * (p.h * 0.06f), least * 0.19f, p.h * 0.48f);
		boulder(c - way * 0.14f + cross_ * 0.55f + kUp * (p.h * 0.04f), least * 0.20f, p.h * 0.5f);
		boulder(c + way * 0.76f - cross_ * 0.16f, least * 0.13f, p.h * 0.3f);
		boulder(c - way * 0.78f + cross_ * 0.18f, least * 0.12f, p.h * 0.28f);
	}
}
}

const std::vector<Design> &designsTownsAsiaOld()
{
	static const std::vector<Design> list = {
		bright(0.81f, { "cbntmhvmn", {}, {}, {}, roundTemple, false, true, 2048u }),
		bright(1.24f, { "cbntmhvfh", { "cbtmphvnfh" }, {}, {}, frontHall, false, true, 2048u }),
		bright(1.25f, { "cbntmhvsh", { "cbtmhvsh" }, {}, {}, sideHall, false, true, 2048u }),
		bright(1.19f, { "cbntmhvgt", {}, {}, {}, courtGate, false, true, 2048u }),
		bright(1.48f, { "cbntmhvln", {}, {}, {}, courtLantern, false, true, 512u }),
		bright(1.10f, { "cbntmhvlt", {}, {}, {}, courtLight, false, true, 512u }),
		bright(0.74f, { "cbntmhvwl", {}, {}, {}, courtWall, false, true, 1024u }),
		bright(1.28f, { "cbntmplhvn_tr", {}, { "cbntmplhvn_trd" }, {}, roundTerrace, false, true, 4096u }),
		bright(0.96f, { "cbnfcitych", {}, {}, {}, cornerTower, false, true, 2048u }),
		bright(1.04f, { "cbnfcitysh", {}, {}, {}, palaceGate, false, true, 4096u }),
		bright(0.87f, { "cbnfcitywh", {}, {}, {}, palaceWall, false, true, 2048u }),
		bright(1.48f, { "cmtiangate", {}, {}, {}, greatGate, false, true, 4096u }),
		bright(1.56f, { "cbntbuil", {}, {}, {}, townHall, false, true, 2048u }),
		bright(1.20f, { "cbnfarmhse", {}, {}, {}, farmHouse, false, true, 2048u }),
		bright(1.45f, { "cbnbarncoo", {}, {}, {}, barn, false, true, 2048u }),
		bright(1.67f, { "cbnriverho", {}, {}, {}, riverHouse, false, true, 1024u }),
		bright(1.44f, { "cbnriverh2", {}, {}, {}, riverHut, false, true, 2048u }),
		bright(1.08f, { "cbnboatdoc", {}, {}, {}, lampPier, false, true, 2048u }),
		bright(1.13f, { "cbnboatdo2", {}, {}, {}, marketPier, false, true, 2048u }),
		bright(1.61f, { "cbnspypost", {}, {}, {}, listeningPost, false, true, 2048u }),
		bright(1.0f, { "cmwalakml1", {}, {}, {}, longWall<true>, false, true, 2048u }),
		bright(0.93f, { "cmwalchna1", {}, {}, {}, longWall<false>, false, true, 2048u }),
		bright(1.0f, { "cmwalakml2", {}, {}, {}, smallArch<true>, false, true, 2048u }),
		bright(0.93f, { "cmwalchna2", {}, {}, {}, smallArch<false>, false, true, 2048u }),
		bright(0.94f, { "cmwalakml3", {}, {}, {}, largeArchGreen, false, true, 2048u }),
		bright(0.91f, { "cmwalchna3", {}, {}, {}, largeArch, false, true, 2048u }),
		bright(1.04f, { "cmwalakml4", {}, {}, {}, guardMiddle<true>, false, true, 2048u }),
		bright(1.05f, { "cmwalchna4", {}, {}, {}, guardMiddle<false>, false, true, 2048u }),
		bright(1.0f, { "cmwalakml5", {}, {}, {}, guardCorner<true>, false, true, 2048u }),
		bright(1.06f, { "cmwalchna5", {}, {}, {}, guardCorner<false>, false, true, 2048u }),
		bright(1.0f, { "cmwalakml6", {}, {}, {}, wallWedge, false, true, 2048u }),
		bright(1.44f, { "cmwalakml7_r", {}, {}, {}, wallRubble, false, true, 1024u }),
	};
	return list;
}
}
}
}
