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

// FILE: FamModelsTownsAmerica.cpp //////////////////////////////////////////////////
// Fire & Manoeuvre: the towns of America; see FamModel.h.
/////////////////////////////////////////////////////////////////////////////////

// GeneralsX @feature Jarrod Strachan 24/12/2026 New models: the towns of America.
#include "FamModelKitTowns.h"

namespace GeneralsX
{
namespace Graphics
{
namespace FamModel
{
namespace
{
// ---- What American streets have in common ----

const Tint kStucco = { 0.76f, 0.695f, 0.585f, 0.88f, 0.0f, Plaster }, kStuccoTrim = { 0.82f, 0.77f, 0.66f, 0.75f, 0.0f, Plaster }, kFieldStone = { 0.66f, 0.62f, 0.53f, 0.9f, 0.0f, Stone, 0.36f, 0.32f, 0.26f }, kClayTiles = { 0.60f, 0.40f, 0.29f, 0.75f, 0.0f, Tiles }, kClayRidge = { 0.54f, 0.34f, 0.24f, 0.75f, 0.0f, Plaster },
	kSlates = { 0.25f, 0.265f, 0.32f, 0.7f, 0.0f, Tiles }, kSlateRidge = { 0.31f, 0.33f, 0.39f, 0.6f, 0.0f, Plaster }, kClapboard = { 0.80f, 0.785f, 0.735f, 0.7f, 0.0f, Plaster }, kGloss = { 0.83f, 0.82f, 0.79f, 0.45f, 0.0f, Plaster }, kSkyPane = { 0.27f, 0.36f, 0.41f, 0.08f }, kBluePane = { 0.17f, 0.24f, 0.33f, 0.08f },
	kGreyBlocks = { 0.56f, 0.55f, 0.52f, 0.9f, 0.0f, Brick, 0.42f, 0.41f, 0.39f }, kBrownBrick = { 0.30f, 0.225f, 0.185f, 0.9f, 0.0f, Brick, 0.46f, 0.41f, 0.36f }, kPaleSlab = { 0.68f, 0.66f, 0.61f, 0.9f, 0.0f, Ground }, kLeaves = { 0.19f, 0.27f, 0.09f, 0.95f, 0.0f, Earth }, kLeavesLight = { 0.29f, 0.36f, 0.12f, 0.95f, 0.0f, Earth }, kBlossom = { 0.78f, 0.30f, 0.38f, 0.8f, 0.0f, Plaster };

Tint shade(Tint t, float by) { t.r *= by; t.g *= by; t.b *= by; return t; }

// The soldiers' flag where its cloth hangs on joints of other names than most have.
void flagOn(Builder &b, V3 foot, const char *const joint[3], const char *pole = "POLE", float tall = 29.4f)
{
	const ByMen men(b);
	const Aside aside(b);
	b.on(pole, pole);
	b.tint = kWhiteTin;
	b.turned(foot - kUp * 1.0f, foot + kUp * tall, { { 0.0f, 0.5f }, { 0.08f, 0.5f }, { 0.085f, 0.3f }, { 0.985f, 0.24f }, { 0.985f, 0.45f }, { 1.0f, 0.2f } }, 6);
	const float y[4] = { 0.0f, 5.1f, 9.8f, 14.1f }, x[4] = { 0.05f, -1.45f, -1.75f, -2.3f }, z0[4] = { 19.7f, 19.7f, 19.7f, 19.8f }, z1[4] = { 28.7f, 28.6f, 28.3f, 28.0f };
	for (int i = 0; i < 3; ++i)
	{
		b.on(joint[i], std::string(joint[i]) + "|" + pole);
		b.tint = kTeam;
		auto ring = [&](int k) { const V3 p = foot + V3{ x[k], y[k], tall - 29.4f }, t = { 0.1f, 0.0f, 0.0f }; return Ring{ p - t + kUp * z0[k], p + t + kUp * z0[k], p + t + kUp * z1[k], p - t + kUp * z1[k] }; };
		b.block({ ring(i), ring(i + 1) });
	}
}

// One slope of a roof, whichever way round its corners are told; those that fall together count once.
void slope(Builder &b, const Ring &corners)
{
	Ring r;
	for (V3 p : corners)
		if (r.empty() || (dot(p - r.back(), p - r.back()) > 0.01f && dot(p - r.front(), p - r.front()) > 0.01f))
			r.push_back(p);
	if (cross(r[1] - r[0], r[2] - r[0]).z < 0.0f)
		std::reverse(r.begin(), r.end());
	++b.shape;
	b.face(r);
}
struct Cover { Tint tiles, ridge, board; };
// The board under the eaves all round.
void eaves(Builder &b, const Line &plan, float z, const Cover &c)
{
	b.tint = c.board;
	b.loft({ flat(grown(plan, -1.5f), z - 1.1f), flat(grown(plan, -0.35f), z - 1.1f), flat(grown(plan, -0.3f), z - 0.35f), flat(plan, z - 0.3f), flat(plan, z) }, false, false);
}
void capped(Builder &b, V3 from, V3 to, const Cover &c, float r = 0.62f)
{
	b.tint = c.ridge;
	b.turned(from, to, { { 0.0f, r }, { 1.0f, r } }, 6);
}
// A roof over a rectangle: from its eaves at z to a ridge between two points. Where the ridge reaches the end there is a gable, its wall that far in. ends: 1 the lower, 2 the higher, which of them are not lost in another roof.
void pitched(Builder &b, float x0, float x1, float y0, float y1, float z, V3 a, V3 c, const Cover &k, Tint gable = kStucco, float in = 0.9f, int ends = 3)
{
	const bool alongX = std::fabs(c.x - a.x) >= std::fabs(c.y - a.y);
	eaves(b, rect(x0, x1, y0, y1), z, k);
	auto at = [&](float x, float y, float h = 0.0f) { return V3{ x, y, z + h }; };
	b.tint = k.tiles;
	if (alongX)
	{
		slope(b, { at(x1, y1), at(x0, y1), a, c });
		slope(b, { at(x0, y0), at(x1, y0), c, a });
	}
	else
	{
		slope(b, { at(x0, y1), at(x0, y0), a, c });
		slope(b, { at(x1, y0), at(x1, y1), c, a });
	}
	capped(b, a, c, k);
	for (int end = 0; end < 2; ++end)
	{
		if (((ends >> end) & 1) == 0)
			continue;
		const V3 top = end ? c : a, way = alongX ? V3{ end ? 1.0f : -1.0f, 0.0f, 0.0f } : V3{ 0.0f, end ? 1.0f : -1.0f, 0.0f }, right = cross(kUp, way);
		const V3 mid = alongX ? V3{ end ? x1 : x0, 0.0f, z } : V3{ 0.0f, end ? y1 : y0, z };
		const V3 p = alongX ? at(mid.x, right.y > 0.0f ? y0 : y1) : at(right.x > 0.0f ? x0 : x1, mid.y), q = alongX ? at(mid.x, right.y > 0.0f ? y1 : y0) : at(right.x > 0.0f ? x1 : x0, mid.y);
		if (std::fabs(dot(top - mid, way)) > 0.6f)
		{
			b.tint = k.tiles;
			slope(b, { p, q, top });
			capped(b, p, top, k, 0.5f);
			capped(b, q, top, k, 0.5f);
			continue;
		}
		b.tint = gable;
		++b.shape;
		b.face({ p - way * in - kUp * 0.6f, q - way * in - kUp * 0.6f, top - way * in - kUp * 0.6f });
		b.tint = shade(k.board, 0.6f); // seen from below
		++b.shape;
		b.face({ q, p, p - way * in, q - way * in });
		b.tint = k.board;
		for (V3 e : { p, q })
		{
			const V3 d = unit(top - e), n = unit(cross(way, d)) * 0.62f, o = way * 0.18f;
			const V3 m = n.z > 0.0f ? n * -1.0f : n;
			b.block({ { e + o, e - o, e - o + m, e + o + m }, { top + o, top - o, top - o + m, top + o + m } });
		}
	}
}
// The same to one point, over any plan that is seen whole from below it.
void pointed(Builder &b, const Line &plan, float z, V3 top, const Cover &k)
{
	eaves(b, plan, z, k);
	const Ring foot = flat(plan, z);
	for (size_t i = 0; i < foot.size(); ++i)
	{
		b.tint = k.tiles;
		slope(b, { foot[i], foot[(i + 1u) % foot.size()], top });
		const P2 p = plan[(i + plan.size() - 1u) % plan.size()], q = plan[i], r = plan[(i + 1u) % plan.size()];
		if ((q.x - p.x) * (r.y - q.y) - (q.y - p.y) * (r.x - q.x) > 0.0f) // (none in a valley)
			capped(b, foot[i], top, k, 0.5f);
	}
}
// Boards lapped one over the other, on a wall and on a gable. bare: a height with no windows (all have the shade of the one there).
void clapboards(Builder &b, const Line &plan, float z0, float z1, float bare, Tint t = kClapboard, float lap = 1.7f)
{
	b.tint = shade(t, 0.8f);
	b.loft({ flat(plan, z0 - 0.3f), flat(plan, z1) }, false, false);
	b.tint = t;
	const int n = std::max(static_cast<int>((z1 - z0) / lap), 1);
	const float step = (z1 - z0) / static_cast<float>(n);
	const int first = std::clamp(static_cast<int>((bare - z0) / step), 0, n - 1);
	b.stamps.clear();
	for (int i = 0; i < n; ++i)
		b.stamps.push_back({ b.part, kUp * (step * static_cast<float>((i + first) % n - first)) });
	const float z = z0 + step * static_cast<float>(first);
	b.loft({ flat(plan, z), flat(grown(plan, 0.42f), z), flat(grown(plan, 0.08f), z + step) }, false, false);
	b.use(t);
}
void lappedGable(Builder &b, V3 foot, V3 right, float w, float h, Tint t = kClapboard, float lap = 1.7f)
{
	const int n = std::max(static_cast<int>(h / lap), 1);
	b.tint = t;
	const V3 out = unit(cross(right, kUp));
	for (int i = 0; i < n; ++i)
	{
		const float a = static_cast<float>(i) / static_cast<float>(n), c = static_cast<float>(i + 1) / static_cast<float>(n), u = w * 0.5f * (1.0f - a), v = w * 0.5f * (1.0f - c), z = h * a, y = h * c;
		const V3 p = foot + kUp * z, q = foot + kUp * y, o = out * 0.42f, e = out * 0.08f;
		++b.shape;
		b.face({ p - right * u, p + right * u, p + right * u + o, p - right * u + o });
		if (v > 0.05f)
			b.face({ p - right * u + o, p + right * u + o, q + right * v + e, q - right * v + e });
		else
			b.face({ p - right * u + o, p + right * u + o, q + e });
	}
}
// Windows with a round head.
void arched(Builder &b, const WallSide &s, const Spots &at, float w, float h, Tint frame, Tint glass = kSkyPane, uint32_t lamps = kAll)
{
	const V3 o = s.at(at[0].x, at[0].y), out = s.out();
	auto shape = [&](float g) { Line l = { { -w * 0.5f - g, -h * 0.5f - g }, { w * 0.5f + g, -h * 0.5f - g } }; Builder::arc(l, 0.0f, h * 0.5f - w * 0.5f, w * 0.5f + g, 0.0f, 180.0f, 6); return l; };
	auto pane = [&](float off, float g) { Ring r; for (P2 p : shape(g)) r.push_back(o + out * off + s.right * p.x + kUp * p.y); ++b.shape; b.face(r); };
	put(b, s, at);
	b.tint = frame;
	b.plaque(o, s.right, kUp, shape(0.5f), 0.4f);
	b.plaque(o - kUp * (h * 0.5f + 0.55f), s.right, kUp, w + 1.8f, 0.6f, 0.85f);
	b.tint = glass;
	pane(0.43f, 0.0f);
	b.tint = frame;
	b.plaque(o + out * 0.4f, s.right, kUp, 0.34f, h, 0.22f);
	for (float z : { -0.18f, 0.12f })
		b.plaque(o + out * 0.4f + kUp * (h * z), s.right, kUp, w, 0.34f, 0.18f);
	b.plaque(o + out * 0.4f + kUp * (h * 0.5f - w * 0.5f), s.right, kUp, w, 0.4f, 0.24f);
	put(b, s, at, lamps);
	if (!b.stamps.empty())
		shining(b, { 1.0f, 0.86f, 0.52f }, [&] { pane(0.47f, -0.06f); });
	b.use(frame);
}
const Pane kSash = { 2.7f, 5.4f, 1, 2, kStuccoTrim, kSkyPane, 0.5f };
// A door of a garage in five leaves that fold up, small panes in the uppermost.
void garageDoor(Builder &b, const WallSide &s, float a, float w, float h, Tint leaf, int panes)
{
	b.tint = shade(leaf, 0.35f);
	b.plaque(s.at(a, h * 0.5f), s.right, kUp, w, h, 0.05f);
	b.tint = leaf;
	const float step = h / 5.0f;
	b.stamps = { { b.part }, { b.part, kUp * step }, { b.part, kUp * (step * 2.0f) }, { b.part, kUp * (step * -1.0f) }, { b.part, kUp * (step * -2.0f) } };
	b.plaque(s.at(a, step * 2.5f, 0.05f), s.right, kUp, w - 0.2f, step - 0.32f, 0.35f, 0.12f);
	b.stamps.clear();
	for (int k : { 1, 0, 2 })
		for (int i = 0; i < panes; ++i)
			b.stamps.push_back({ b.part, b.turnedTo(s.right * (w * static_cast<float>(i) / static_cast<float>(panes)) + kUp * (step * static_cast<float>(k - 1))) });
	b.tint = shade(leaf, 1.12f);
	const float x = a - w * 0.5f + w * 0.5f / static_cast<float>(panes);
	b.plaque(s.at(x, step * 2.5f, 0.4f), s.right, kUp, w / static_cast<float>(panes) * 0.72f, step * 0.5f, 0.14f, 0.05f);
	const Spots top = grid([&] { std::vector<float> v; for (int i = 0; i < panes; ++i) v.push_back(x + w * static_cast<float>(i) / static_cast<float>(panes)); return v; }(), { step * 4.45f });
	put(b, s, top);
	b.tint = kBluePane;
	sheet(b, s.at(x, step * 4.45f, 0.46f), s.right, kUp, w / static_cast<float>(panes) * 0.62f, step * 0.62f);
	lit(b, s.at(x, step * 4.45f, 0.48f), s.right, kUp, w / static_cast<float>(panes) * 0.6f, step * 0.58f);
	b.use(kSteel);
	b.plaque(s.at(a, step * 0.5f, 0.4f), s.right, kUp, 1.8f, 0.35f, 0.3f);
}
bool within(const Line &plan, P2 p)
{
	bool in = false;
	for (size_t i = 0, j = plan.size() - 1u; i < plan.size(); j = i++)
		if ((plan[i].y > p.y) != (plan[j].y > p.y) && p.x < (plan[j].x - plan[i].x) * (p.y - plan[i].y) / (plan[j].y - plan[i].y) + plan[i].x)
			in = !in;
	return in;
}
// Shrubs in flower that fill a bed.
void shrubs(Builder &b, const Line &plan, float z, float h, float size = 3.4f)
{
	P2 lo = plan[0], hi = plan[0];
	for (P2 p : plan) { lo.x = std::min(lo.x, p.x); lo.y = std::min(lo.y, p.y); hi.x = std::max(hi.x, p.x); hi.y = std::max(hi.y, p.y); }
	b.tint = kLeaves;
	b.plate(plan, z - 0.2f, z + h * 0.45f);
	std::vector<V3> clumps;
	auto part = [](float x) { return x - std::floor(x); };
	int row = 0;
	for (float y = lo.y + size * 0.4f; y < hi.y; y += size * 0.86f, ++row)
		for (float x = lo.x + size * ((row & 1) ? 0.85f : 0.4f); x < hi.x; x += size)
		{
			const float k = static_cast<float>(clumps.size());
			const P2 p = { x + (part(k * 0.618f) - 0.5f) * size * 0.4f, y + (part(k * 0.377f) - 0.5f) * size * 0.4f };
			if (within(plan, p))
				clumps.push_back({ p.x, p.y, h * 0.24f * part(k * 0.71f) });
		}
	for (int kind = 0; kind < 2; ++kind)
	{
		b.stamps.clear();
		for (size_t i = static_cast<size_t>(kind); i < clumps.size(); i += 2)
			b.stamps.push_back({ b.part, clumps[i] - clumps[static_cast<size_t>(kind)] });
		if (b.stamps.empty())
			continue;
		b.tint = kind ? kLeavesLight : kLeaves;
		const V3 c = clumps[static_cast<size_t>(kind)] + kUp * z;
		b.turned(c, c + kUp * h, { { 0.1f, size * 0.60f }, { 0.45f, size * 0.68f }, { 0.8f, size * 0.46f }, { 1.0f, size * 0.12f } }, 7);
		b.tint = kBlossom;
		const bool loose = b.loose;
		b.loose = true;
		for (int f = 0; f < 5; ++f)
		{
			const float a = 1.2566f * static_cast<float>(f) + 0.7f + static_cast<float>(kind), up = (f & 1) ? 0.90f : 0.66f, out = (f & 1) ? 0.30f : 0.56f;
			const V3 e = c + V3{ std::cos(a) * size * out, std::sin(a) * size * out, h * up }, x = { -std::sin(a), std::cos(a), 0.0f }, n = unit(V3{ std::cos(a), std::sin(a), (f & 1) ? 1.6f : 0.5f });
			b.plaque(e, x, cross(n, x), { { -0.5f, 0.0f }, { 0.0f, -0.5f }, { 0.5f, 0.0f }, { 0.0f, 0.5f } }, 0.3f, 0.1f);
		}
		b.loose = loose;
	}
	b.use(kLeaves);
}
// A low wall of masonry along a way, with a coping.
void gardenWall(Builder &b, const Line &way, float h, float thick, Tint stone, Tint cope)
{
	for (size_t i = 0; i + 1 < way.size(); ++i)
	{
		const V3 p = { way[i].x, way[i].y, 0.0f }, q = { way[i + 1].x, way[i + 1].y, 0.0f }, d = unit(q - p), n = cross(kUp, d);
		const V3 a = p - d * (i > 0 ? thick * 0.5f : 0.0f), c = q + d * (i + 2 < way.size() ? thick * 0.5f : 0.0f);
		auto ring = [&](V3 o, float w, float z0, float z1) { return Ring{ o - n * w + kUp * z0, o + n * w + kUp * z0, o + n * w + kUp * z1, o - n * w + kUp * z1 }; };
		b.tint = stone;
		b.block({ ring(a, thick * 0.5f, -0.3f, h - 0.6f), ring(c, thick * 0.5f, -0.3f, h - 0.6f) });
		b.tint = cope;
		b.block({ ring(a, thick * 0.72f, h - 0.7f, h), ring(c, thick * 0.72f, h - 0.7f, h) });
	}
}
// A wall with the foot of field stones.
void stoneFoot(Builder &b, const Line &plan, float z, Tint stone = kFieldStone, float out = 0.7f)
{
	b.tint = stone;
	b.loft({ flat(grown(plan, out), -0.3f), flat(grown(plan, out), z) }, false, false);
	b.tint = shade(kStuccoTrim, 0.9f);
	b.loft({ flat(grown(plan, out + 0.25f), z - 0.25f), flat(grown(plan, out + 0.25f), z + 0.35f), flat(plan, z + 0.7f) }, false, false);
}

// ---- Homes ----

// A villa in stucco under clay tiles: a garage for two cars in front, a yard with a pergola behind.
void villa(Builder &b)
{
	begin(b);
	b.gives(14.0f, 20.0f, 17.0f);
	b.gives(40.0f, -18.0f, 15.0f);
	b.gives(-14.0f, -18.0f, 14.0f);
	const Cover clay = { kClayTiles, kClayRidge, { 0.55f, 0.50f, 0.42f, 0.7f, 0.0f, Plaster } };
	const Line house = { { -22.8f, -28.0f }, { 38.4f, -28.0f }, { 38.4f, 11.4f }, { 26.0f, 11.4f }, { 26.0f, 25.8f }, { 0.2f, 25.8f }, { 0.2f, -5.0f }, { -22.8f, -5.0f } };
	const float top = 46.2f;
	b.tint = kStucco;
	b.loft({ flat(house, 0.0f), flat(house, top) }, false, false);
	stoneFoot(b, house, 9.2f);
	b.tint = kStuccoTrim; // a string course over the ground floor
	b.loft({ flat(house, 23.6f), flat(grown(house, 0.4f), 23.8f), flat(grown(house, 0.4f), 24.7f), flat(house, 25.0f) }, false, false);
	// The garage and the tower over it.
	const Line garage = rect(38.0f, 47.4f, -28.0f, 11.4f);
	b.tint = kStucco;
	b.loft({ flat(garage, 0.0f), flat(garage, 26.0f) }, false, false);
	b.slab({ { 38.0f, 25.0f }, { 48.6f, 25.0f }, { 48.6f, 26.2f }, { 38.0f, 36.6f } }, 10.2f, 11.4f);
	b.box(47.0f, 48.8f, -28.0f, 11.4f, 21.4f, 26.0f);
	b.box(38.0f, 44.4f, -2.8f, 9.6f, 26.0f, 44.8f);
	for (float y : { -28.0f, -7.2f, 7.8f })
	{
		b.tint = kStucco;
		b.box(47.0f, 49.0f, y, y + 3.6f, 0.0f, 25.6f);
		b.tint = kFieldStone;
		b.box(46.8f, 49.6f, y - 0.4f, y + 4.0f, -0.3f, 8.6f);
		b.tint = kStuccoTrim;
		b.box(46.8f, 49.8f, y - 0.6f, y + 4.2f, 8.5f, 9.3f);
	}
	b.tint = kFieldStone;
	b.box(38.0f, 47.4f, 11.0f, 12.1f, -0.3f, 9.0f);
	const WallSide drive = { { 47.4f, -28.0f, 0.0f }, kOnFront, 39.4f };
	const Tint leaf = { 0.60f, 0.565f, 0.52f, 0.55f, 0.0f, Smooth };
	garageDoor(b, drive, 12.2f, 17.2f, 21.4f, leaf, 5);
	garageDoor(b, drive, 30.1f, 11.4f, 21.4f, leaf, 3);
	for (float a : { 12.2f, 30.1f }) // a lamp over each
	{
		b.tint = kScaffold;
		b.plaque(drive.at(a, 23.6f, 1.4f), kOnFront, kUp, 1.0f, 1.5f, 0.9f, 0.2f);
		lit(b, drive.at(a, 23.4f, 2.3f), kOnFront, kUp, 0.8f, 1.0f);
	}
	// Roofs, the highest last.
	leanTo(b, { 49.8f, 3.7f, 25.6f }, { 38.0f, 3.7f, 37.0f }, kLeft, 16.4f, kClayTiles, 0.6f);
	pitched(b, 37.6f, 50.6f, -29.0f, -4.4f, 26.0f, { 37.6f, -16.8f, 36.6f }, { 50.6f, -16.8f, 36.6f }, clay, kStucco, 1.6f, 2);
	leanTo(b, { 39.6f, 19.0f, 25.8f }, { 26.0f, 19.0f, 39.6f }, kLeft, 15.6f, kClayTiles, 0.6f);
	pointed(b, rect(35.0f, 45.6f, -4.0f, 10.8f), 45.0f, { 40.6f, 3.4f, 51.4f }, clay);
	pitched(b, 24.0f, 39.6f, -29.2f, -4.2f, 45.6f, { 31.6f, -16.7f, 52.6f }, { 33.6f, -16.7f, 52.6f }, clay);
	pitched(b, -24.2f, -0.2f, -29.2f, -3.8f, top + 0.6f, { -24.2f, -16.5f, 59.4f }, { -0.2f, -16.5f, 59.4f }, clay);
	pointed(b, { { 27.2f, -29.2f }, { 27.2f, -5.4f }, { 39.6f, -5.4f }, { 39.6f, 12.6f }, { 27.2f, 12.6f }, { 27.2f, 27.0f }, { -1.0f, 27.0f }, { -1.0f, -29.2f } }, top + 0.6f, { 14.6f, 3.4f, 63.9f }, clay);

	// The porch: a wall on one side that falls with its roof, the pillars, the oak door.
	b.tint = kStucco;
	b.slab({ { 26.0f, 0.0f }, { 38.2f, 0.0f }, { 38.2f, 26.0f }, { 26.0f, 39.0f } }, 24.6f, 25.8f);
	b.box(35.8f, 38.2f, 23.0f, 25.8f, 0.0f, 26.0f);
	b.box(35.8f, 38.2f, 11.4f, 13.6f, 0.0f, 26.0f);
	b.box(36.0f, 38.0f, 11.4f, 25.8f, 22.6f, 26.0f);
	b.tint = kFieldStone;
	b.slab({ { 25.6f, -0.3f }, { 38.8f, -0.3f }, { 38.8f, 9.2f }, { 25.6f, 9.2f } }, 25.6f, 26.5f);
	b.box(35.4f, 38.8f, 22.6f, 26.4f, -0.3f, 9.2f);
	b.box(35.4f, 38.8f, 11.4f, 14.2f, -0.3f, 9.2f);
	b.tint = kPaleSlab;
	b.box(26.0f, 39.8f, 12.0f, 25.6f, -0.2f, 0.9f);
	const WallSide in = { { 26.0f, 11.4f, 0.0f }, kOnFront, 14.4f };
	{
		const Tint oak = { 0.42f, 0.20f, 0.075f, 0.5f, 0.0f, Wood };
		b.tint = kStuccoTrim;
		b.plaque(in.at(7.0f, 10.0f), kOnFront, kUp, 11.0f, 19.0f, 0.5f);
		b.tint = oak;
		b.plaque(in.at(5.6f, 9.8f, 0.5f), kOnFront, kUp, 6.4f, 17.2f, 0.5f, 0.12f);
		b.plaque(in.at(10.6f, 9.8f, 0.5f), kOnFront, kUp, 2.6f, 17.2f, 0.4f, 0.12f);
		b.tint = kSkyPane;
		sheet(b, in.at(5.6f, 13.2f, 1.04f), kOnFront, kUp, 3.8f, 8.4f);
		sheet(b, in.at(10.6f, 11.6f, 0.94f), kOnFront, kUp, 1.5f, 12.0f);
		lit(b, in.at(5.6f, 13.2f, 1.06f), kOnFront, kUp, 3.6f, 8.0f);
		lit(b, in.at(10.6f, 11.6f, 0.96f), kOnFront, kUp, 1.3f, 11.6f);
		b.tint = shade(oak, 0.7f);
		b.plaque(in.at(5.6f, 4.8f, 1.0f), kOnFront, kUp, 4.0f, 4.6f, 0.2f, 0.08f);
		b.tint = kBronze;
		b.plaque(in.at(3.1f, 8.6f, 1.0f), kOnFront, kUp, 0.5f, 2.0f, 0.4f);
	}

	// Windows.
	const WallSide left = sideOf(Left, 0.0f, 26.0f, -28.0f, 25.8f), right = { { -22.8f, -28.0f, 0.0f }, kFore, 61.2f }, front = { { 38.4f, -28.0f, 0.0f }, kOnFront, 39.4f };
	glaze(b, left, { { 3.6f, 17.0f }, { 11.4f, 17.0f }, { 19.6f, 17.0f } }, kSash, 3u);
	arched(b, left, { { 7.6f, 36.4f }, { 17.0f, 36.4f } }, 3.9f, 8.0f, kStuccoTrim, kSkyPane, 1u);
	glaze(b, { { 48.6f, 11.4f, 0.0f }, kOnLeft, 10.4f }, { { 5.4f, 16.4f } }, kSash);
	glaze(b, front, { { 6.4f, 38.0f }, { 16.4f, 38.0f } }, kSash, 2u);
	glaze(b, in, { { 4.6f, 41.6f }, { 9.8f, 41.6f } }, { 2.0f, 3.8f, 1, 1, kStuccoTrim, kSkyPane, 0.4f }, 1u);
	arched(b, { { 44.4f, -2.8f, 0.0f }, kOnFront, 12.4f }, { { 4.0f, 36.8f }, { 8.4f, 36.8f } }, 2.5f, 6.0f, kStuccoTrim);
	glaze(b, right, { { 8.0f, 17.4f }, { 31.0f, 17.4f }, { 39.6f, 17.4f }, { 52.6f, 17.4f } }, { 2.7f, 5.0f, 1, 1, kStuccoTrim, kSkyPane, 0.5f }, 6u);
	glaze(b, right, { { 14.6f, 19.0f }, { 20.6f, 19.0f } }, { 2.6f, 2.0f, 1, 0, kStuccoTrim, kSkyPane, 0.5f });
	glaze(b, right, { { 6.0f, 36.4f }, { 13.2f, 36.4f }, { 20.4f, 36.4f } }, kSash, 5u);
	arched(b, right, { { 34.0f, 36.4f }, { 43.4f, 36.4f }, { 54.0f, 36.4f } }, 3.9f, 8.0f, kStuccoTrim, kSkyPane, 3u);
	const WallSide yard = { { 0.2f, 25.8f, 0.0f }, kOnBack, 30.8f }, wing = { { -22.8f, -5.0f, 0.0f }, kOnBack, 23.0f }, court = { { 0.2f, -5.0f, 0.0f }, kOnLeft, 23.0f };
	arched(b, yard, { { 8.0f, 36.4f }, { 22.0f, 36.4f } }, 3.9f, 8.0f, kStuccoTrim, kSkyPane, 2u);
	shop(b, yard, 9.0f, 23.0f, 1.0f, 16.0f, 4, -1, kGloss, { 1.0f, 0.86f, 0.52f }, kSkyPane);
	arched(b, wing, { { 7.6f, 36.4f }, { 15.4f, 36.4f } }, 3.6f, 7.6f, kStuccoTrim);
	b.tint = kGloss; // glass doors to the terrace
	b.plaque(wing.at(11.5f, 8.0f), kOnBack, kUp, 14.6f, 15.6f, 0.9f);
	b.tint = kSkyPane;
	const Spots leaves = { { 6.6f, 7.4f }, { 9.9f, 7.4f }, { 13.1f, 7.4f }, { 16.4f, 7.4f } };
	put(b, wing, leaves);
	sheet(b, wing.at(6.6f, 7.4f, 0.94f), kOnBack, kUp, 2.6f, 12.6f);
	lit(b, wing.at(6.6f, 7.4f, 0.96f), kOnBack, kUp, 2.5f, 12.4f);
	b.use(kGloss);
	glaze(b, court, { { 6.0f, 36.4f }, { 16.0f, 36.4f } }, kSash);
	for (float x : { -0.2f - 0.9f, 50.6f - 1.6f }) // a small one in each gable
	{
		const bool back = x < 0.0f;
		const WallSide g = { { x, back ? -28.0f : -28.0f, 0.0f }, kOnFront, 24.0f };
		glaze(b, g, { { 11.4f, back ? 51.6f : 30.0f } }, { 3.4f, 1.6f, 1, 0, kStuccoTrim, kSkyPane, 0.4f });
	}

	// The yard.
	const Tint cope = { 0.66f, 0.65f, 0.61f, 0.9f, 0.0f, Concrete };
	gardenWall(b, { { 0.2f, 25.6f }, { -50.0f, 25.6f }, { -50.0f, -27.6f }, { -22.8f, -27.6f } }, 14.5f, 1.4f, kGreyBlocks, cope);
	b.tint = kPaleSlab;
	b.box(-24.6f, 0.2f, -5.0f, 23.8f, -0.2f, 0.8f, 0.1f);
	b.box(-31.6f, -22.8f, -25.6f, -5.0f, -0.2f, 0.8f, 0.1f);
	const Line bed = { { -49.2f, -26.8f }, { -45.0f, -26.8f }, { -45.0f, -10.4f }, { -41.4f, -5.4f }, { -40.6f, -0.8f }, { -41.4f, 3.8f }, { -45.0f, 8.8f }, { -45.0f, 24.8f }, { -49.2f, 24.8f } };
	b.tint = shade(kGreyBlocks, 0.8f);
	b.plate(bed, -0.2f, 3.4f);
	shrubs(b, bed, 3.2f, 4.4f, 3.8f);
	b.tint = kGloss; // the pergola
	for (float x : { -7.4f, -22.0f })
	{
		b.box(x - 1.1f, x + 1.1f, 15.6f, 17.8f, 0.6f, 26.6f, 0.15f);
		b.box(x - 1.5f, x + 1.5f, 15.2f, 18.2f, 0.6f, 2.8f, 0.15f);
		for (float o : { -1.3f, 0.7f })
			b.box(x + o, x + o + 0.6f, -4.8f, 21.4f, 24.0f, 25.8f);
	}
	repeat(b, { 0.0f, -4.65f, 0.0f }, 5);
	b.slab({ { -28.6f, 26.0f }, { -27.6f, 25.6f }, { 0.4f, 25.6f }, { 0.4f, 27.4f }, { -28.6f, 27.4f } }, 16.2f, 17.0f);
	b.use(kGloss);
	{ // a table and chairs under it, and a grill
		b.tint = kGloss;
		b.turned({ -14.6f, 8.0f, 5.2f }, { -14.6f, 8.0f, 5.7f }, { { 0.0f, 3.2f }, { 1.0f, 3.2f } }, 10);
		b.turned({ -14.6f, 8.0f, 0.8f }, { -14.6f, 8.0f, 5.2f }, { { 0.0f, 1.2f }, { 0.1f, 0.3f }, { 1.0f, 0.3f } }, 6);
		for (float s : { -1.0f, 1.0f })
		{
			b.box(-15.6f, -13.6f, 8.0f + s * 4.4f - 1.0f, 8.0f + s * 4.4f + 1.0f, 2.8f, 3.2f);
			b.box(-15.6f, -13.6f, 8.0f + s * 5.4f - 0.15f, 8.0f + s * 5.4f + 0.15f, 0.8f, 6.8f);
			b.box(-15.6f, -13.6f, 8.0f + s * 3.5f - 0.15f, 8.0f + s * 3.5f + 0.15f, 0.8f, 3.0f);
		}
		b.tint = kBlack;
		b.turned({ -29.0f, 20.0f, 4.0f }, { -29.0f, 20.0f, 7.2f }, { { 0.0f, 0.6f }, { 0.35f, 1.7f }, { 0.55f, 1.8f }, { 1.0f, 0.4f } }, 8);
		b.tint = kIron;
		for (float a : { 0.0f, 2.1f, 4.2f })
			bar(b, { -29.0f + 1.5f * std::cos(a), 20.0f + 1.5f * std::sin(a), 0.0f }, { -29.0f, 20.0f, 4.6f }, 0.18f);
	}
	// The lamp at the drive.
	b.tint = kScaffold;
	b.turned({ 50.2f, 27.9f, -0.2f }, { 50.2f, 27.9f, 17.6f }, { { 0.0f, 0.9f }, { 0.06f, 0.9f }, { 0.08f, 0.45f }, { 0.96f, 0.4f }, { 1.0f, 0.9f } }, 6);
	b.turned({ 50.2f, 27.9f, 21.4f }, { 50.2f, 27.9f, 24.0f }, { { 0.0f, 1.5f }, { 0.4f, 0.9f }, { 0.6f, 0.3f }, { 1.0f, 0.08f } }, 6);
	b.tint = { 0.32f, 0.52f, 0.55f, 0.1f };
	b.turned({ 50.2f, 27.9f, 17.6f }, { 50.2f, 27.9f, 21.4f }, { { 0.0f, 0.7f }, { 1.0f, 1.2f } }, 6);
	shining(b, { 1.0f, 0.88f, 0.58f }, [&] { b.turned({ 50.2f, 27.9f, 17.6f }, { 50.2f, 27.9f, 21.4f }, { { 0.0f, 0.78f }, { 1.0f, 1.28f } }, 6); });

	// What soldiers bring.
	teamBand(b, house, 43.0f, 2.2f, 1.0f);
	teamBand(b, garage, 22.6f, 2.0f, 2.2f);
	coils(b, { { 0.0f, 25.6f, 14.4f }, { -50.0f, 25.6f, 14.4f }, { -50.0f, -27.6f, 14.4f }, { -24.0f, -27.6f, 14.4f } }, 3.6f);
	sandbags(b, { 56.0f, -28.0f, 0.0f }, { 56.0f, -4.0f, 0.0f });
	sandbags(b, { 58.6f, 3.0f, 0.0f }, { 58.6f, 26.0f, 0.0f });
	sandbags(b, { 36.0f, 32.4f, 0.0f }, { 54.0f, 32.4f, 0.0f });
	nailed(b, left, { { 3.6f, 17.0f }, { 11.4f, 17.0f }, { 19.6f, 17.0f }, { 7.6f, 36.4f } }, 4.2f, 6.0f);
	nailed(b, front, { { 6.4f, 38.0f }, { 16.4f, 38.0f } }, 4.0f, 6.0f);
	nailed(b, right, { { 8.0f, 17.4f }, { 31.0f, 17.4f }, { 39.6f, 17.4f }, { 13.2f, 36.4f }, { 34.0f, 36.4f } }, 4.0f, 6.0f);
	nailed(b, wing, { { 11.5f, 8.0f } }, 14.0f, 12.0f);
	static const char *const cloth[3] = { "HOUSECOLOR01", "HOUSECOLOR02", "HOUSECOLOR03" };
	flagOn(b, { 15.3f, 2.3f, 61.0f }, cloth, "POLE", 19.4f);
}

// A white house of lapped boards under slates: a gabled bay with a French window, a garage with a dormer, a walled garden.
void clapboardHouse(Builder &b)
{
	begin(b);
	b.gives(6.0f, -28.0f, 18.0f);
	b.gives(28.0f, 2.0f, 13.0f);
	b.gives(8.0f, 27.0f, 14.0f);
	const Cover slates = { kSlates, kSlateRidge, kGloss };
	const Line house = rect(-15.0f, 23.6f, -38.2f, 11.4f), bay = rect(23.0f, 33.4f, -11.2f, 11.4f), garage = rect(-5.6f, 21.4f, 11.0f, 37.0f);
	clapboards(b, house, 0.0f, 39.6f, 25.4f);
	clapboards(b, garage, 0.0f, 20.6f, 6.0f);
	clapboards(b, bay, 21.0f, 39.6f, 23.6f);
	b.tint = kBrownBrick;
	const Line foot = rect(23.0f, 32.6f, -10.6f, 11.4f);
	b.loft({ flat(foot, -0.3f), flat(foot, 20.0f) }, false, false);
	b.tint = kGloss;
	b.loft({ flat(foot, 19.4f), flat(grown(bay, 0.7f), 19.8f), flat(grown(bay, 0.7f), 21.0f), flat(bay, 21.4f) }, false, false);
	for (const Line *p : { &house, &garage }) // boards at the corners, a sill along the ground
	{
		const float x0 = (*p)[0].x, x1 = (*p)[1].x, y0 = (*p)[0].y, y1 = (*p)[2].y, h = p == &house ? 39.8f : 20.8f;
		b.tint = kGloss;
		for (float x : { x0, x1 })
			for (float y : { y0, y1 })
				b.box(x - (x == x1 ? 1.0f : 0.6f), x + (x == x1 ? 0.6f : 1.0f), y - (y == y1 ? 1.0f : 0.6f), y + (y == y1 ? 0.6f : 1.0f), 0.0f, h);
		b.tint = kFieldStone;
		b.loft({ flat(grown(*p, 0.65f), -0.3f), flat(grown(*p, 0.65f), 2.0f), flat(*p, 2.3f) }, false, false);
	}
	pitched(b, -16.6f, 25.2f, -39.7f, 12.8f, 40.6f, { 5.6f, -20.2f, 57.6f }, { 5.6f, -7.4f, 57.6f }, slates);
	pitched(b, 12.0f, 35.2f, -12.8f, 12.8f, 40.6f, { 12.0f, 0.0f, 52.4f }, { 35.2f, 0.0f, 52.4f }, slates, kClapboard, 1.8f, 2);
	pitched(b, -7.2f, 23.0f, 11.0f, 38.8f, 21.0f, { 8.2f, 11.0f, 38.0f }, { 8.2f, 38.8f, 38.0f }, slates, kClapboard, 1.8f, 2);
	lappedGable(b, { 33.4f, 0.0f, 40.4f }, kOnFront, 23.6f, 11.0f);
	lappedGable(b, { 7.9f, 37.0f, 21.0f }, kOnLeft, 27.4f, 15.6f);
	const float lap = 0.35f; // (the boards stand out so far)
	const WallSide front = sideOf(Front, -15.0f - lap, 23.6f + lap, -38.2f - lap, 11.4f + lap), left = sideOf(Left, -15.0f - lap, 23.6f + lap, -38.2f - lap, 11.4f + lap), back = sideOf(Back, -15.0f - lap, 23.6f + lap, -38.2f - lap, 11.4f + lap), right = sideOf(Right, -15.0f - lap, 23.6f + lap, -38.2f - lap, 11.4f + lap);
	const WallSide bayFront = sideOf(Front, 23.0f - lap, 33.4f + lap, -11.2f - lap, 11.4f + lap), bayFoot = sideOf(Front, 23.0f, 32.6f, -10.6f, 11.4f), bayLeft = sideOf(Left, 23.0f - lap, 33.4f + lap, -11.2f - lap, 11.4f + lap), carport = sideOf(Front, -5.6f - lap, 21.4f + lap, 11.0f - lap, 37.0f + lap), gable = sideOf(Left, -5.6f - lap, 21.4f + lap, 11.0f - lap, 37.0f + lap), shed = sideOf(Back, -5.6f - lap, 21.4f + lap, 11.0f - lap, 37.0f + lap);
	// The dormer over the garage's door.
	b.tint = kClapboard;
	b.box(8.0f, 22.6f, 18.4f, 30.6f, 20.0f, 30.2f);
	pitched(b, 6.0f, 24.0f, 17.2f, 31.8f, 30.4f, { 6.0f, 24.5f, 37.4f }, { 24.0f, 24.5f, 37.4f }, slates, kClapboard, 1.4f, 2);
	lappedGable(b, { 22.6f, 24.5f, 30.4f }, kOnFront, 13.4f, 6.4f);
	arched(b, { { 22.6f, 18.4f, 0.0f }, kOnFront, 12.2f }, { { 6.1f, 27.0f } }, 5.0f, 9.0f, kGloss);
	for (float z : { 40.6f + 3.2f, 21.0f + 6.0f }) // a round window in each of the large gables
	{
		const bool high = z > 40.0f;
		const V3 o = high ? V3{ 33.7f, 0.0f, z + 0.6f } : V3{ 7.9f, 37.3f, z + 1.6f }, r = high ? kOnFront : kOnLeft, out = cross(r, kUp);
		Line ring, pane;
		Builder::arc(ring, 0.0f, 0.0f, high ? 2.2f : 2.7f, 0.0f, 342.0f, 19);
		Builder::arc(pane, 0.0f, 0.0f, high ? 1.6f : 2.0f, 0.0f, 342.0f, 19);
		b.tint = kGloss;
		b.plaque(o, r, kUp, ring, 0.45f);
		b.tint = kBluePane;
		Ring glass, glow;
		for (P2 p : pane) { glass.push_back(o + out * 0.48f + r * p.x + kUp * p.y); glow.push_back(o + out * 0.5f + r * p.x + kUp * p.y); }
		++b.shape;
		b.face(glass);
		shining(b, { 1.0f, 0.86f, 0.52f }, [&] { ++b.shape; b.face(glow); });
		b.tint = kGloss;
		b.plaque(o + out * 0.45f, r, kUp, 0.4f, high ? 3.4f : 4.2f, 0.2f);
		b.plaque(o + out * 0.45f, r, kUp, high ? 3.4f : 4.2f, 0.4f, 0.2f);
	}
	// Windows and doors.
	const Pane sash = { 2.6f, 5.6f, 1, 2, kGloss, kBluePane, 0.5f };
	glaze(b, front, { { 4.0f, 13.6f }, { 9.6f, 13.6f }, { 4.0f, 32.2f }, { 9.6f, 32.2f } }, sash, 6u);
	arched(b, front, { { 20.0f, 32.0f } }, 4.4f, 8.4f, kGloss, kBluePane);
	glaze(b, bayFront, { { 11.3f, 30.4f } }, { 6.6f, 9.0f, 1, 1, kGloss, kBluePane, 0.7f });
	b.tint = kGloss; // the French window
	b.plaque(bayFoot.at(11.0f, 9.2f), kOnFront, kUp, 11.6f, 17.6f, 0.7f, 0.1f);
	glaze(b, { bayFoot.at(0.0f, 0.0f, 0.6f), kOnFront, 22.0f }, { { 8.2f, 9.0f }, { 13.8f, 9.0f } }, { 4.0f, 14.6f, 1, 4, kGloss, kBluePane, 0.0f });
	glaze(b, bayLeft, { { 5.2f, 13.6f }, { 5.2f, 32.2f } }, sash, 1u);
	glaze(b, gable, { { 7.0f, 12.4f }, { 19.4f, 12.4f } }, { 3.8f, 5.6f, 1, 2, kGloss, kBluePane, 0.6f }, 2u);
	glaze(b, left, { { 20.0f, 32.2f }, { 32.0f, 32.2f }, { 34.0f, 13.6f } }, sash, 3u);
	glaze(b, right, { { 4.4f, 13.6f }, { 12.0f, 13.6f }, { 26.0f, 13.6f }, { 33.6f, 13.6f }, { 4.4f, 32.2f }, { 12.0f, 32.2f }, { 26.0f, 32.2f }, { 33.6f, 32.2f } }, sash, 0x59u);
	glaze(b, back, { { 4.4f, 13.6f }, { 9.4f, 13.6f }, { 39.0f, 13.6f }, { 44.6f, 13.6f }, { 4.4f, 32.2f }, { 9.4f, 32.2f }, { 39.0f, 32.2f }, { 44.6f, 32.2f } }, sash, 0x96u);
	arched(b, back, { { 17.0f, 31.6f }, { 31.0f, 31.6f } }, 4.8f, 9.4f, kGloss, kBluePane);
	glaze(b, shed, { { 6.0f, 13.0f }, { 18.0f, 13.0f } }, sash);
	garageDoor(b, carport, 12.6f, 21.0f, 17.4f, { 0.56f, 0.63f, 0.70f, 0.5f, 0.0f, Smooth }, 4);
	b.tint = kGloss;
	b.plaque(carport.at(12.6f, 18.4f), kOnFront, kUp, 23.4f, 1.8f, 0.8f, 0.1f);
	for (float a : { 1.3f, 23.9f })
		b.plaque(carport.at(a, 9.0f), kOnFront, kUp, 1.4f, 18.0f, 0.7f, 0.1f);
	b.box(23.6f, 32.0f, -23.2f, -21.4f, 19.6f, 22.0f, 0.2f); // over the front door: a flat porch on two columns
	b.box(23.6f, 32.6f, -23.6f, -10.8f, 21.6f, 23.2f, 0.2f);
	b.turned({ 31.0f, -22.2f, 4.0f }, { 31.0f, -22.2f, 19.8f }, { { 0.0f, 1.3f }, { 0.08f, 1.3f }, { 0.1f, 0.9f }, { 0.9f, 0.8f }, { 0.92f, 1.2f }, { 1.0f, 1.2f } }, 8);
	door(b, front.at(21.0f, 4.2f), kOnFront, 5.4f, 12.4f, { 0.30f, 0.07f, 0.06f, 0.45f, 0.0f, Smooth });
	b.tint = kPaleSlab;
	for (int i = 0; i < 4; ++i)
		b.box(23.6f, 36.6f - 1.7f * static_cast<float>(i), -24.0f, -10.8f, i == 0 ? -0.2f : 1.05f * static_cast<float>(i), 1.05f * static_cast<float>(i + 1));
	// The drive, the chimney, the beds.
	b.tint = kPaleSlab;
	b.box(21.4f, 43.8f, 12.6f, 36.4f, -0.2f, 0.8f, 0.1f);
	b.tint = kBrownBrick;
	b.box(4.0f, 9.6f, -31.6f, -26.0f, 44.0f, 56.4f);
	b.tint = shade(kStuccoTrim, 0.7f);
	b.loft({ rectAt(3.7f, 9.9f, -31.9f, -25.7f, 56.2f), rectAt(3.4f, 10.2f, -32.2f, -25.4f, 56.8f), rectAt(3.4f, 10.2f, -32.2f, -25.4f, 58.2f), rectAt(5.0f, 8.6f, -30.6f, -27.0f, 58.2f), rectAt(5.0f, 8.6f, -30.6f, -27.0f, 56.6f) }, true, false);
	b.tint = kBore;
	stripe(b, 5.0f, 8.6f, -30.6f, -27.0f, 56.7f);
	auto bed = [&](const Line &plan, float h) {
		b.tint = kBrownBrick;
		b.plate(plan, -0.2f, h);
		b.tint = shade(kStuccoTrim, 0.8f);
		b.plate(grown(plan, 0.3f), h - 0.2f, h + 0.5f);
		shrubs(b, grown(plan, -0.9f), h + 0.3f, 4.6f, 3.6f);
	};
	bed(rect(25.4f, 43.8f, -35.2f, -27.4f), 6.6f);
	bed({ { -51.2f, 13.2f }, { -40.8f, 15.6f }, { -31.0f, 24.8f }, { -28.4f, 36.0f }, { -51.2f, 36.0f } }, 4.2f);
	gardenWall(b, { { -5.6f, 36.6f }, { -51.8f, 36.6f }, { -51.8f, -38.0f }, { -15.0f, -38.0f } }, 13.0f, 1.5f, kBrownBrick, { 0.50f, 0.46f, 0.41f, 0.9f, 0.0f, Concrete });
	// Behind: a striped awning over glass doors, the washing line.
	shop(b, back, 14.6f, 33.6f, 1.2f, 16.4f, 5, 2, kGloss, { 1.0f, 0.86f, 0.52f }, kBluePane);
	b.tint = kPaleSlab;
	b.box(-25.0f, -15.0f, -22.4f, -1.8f, -0.2f, 0.9f, 0.1f);
	const Tint cloth = { 0.80f, 0.78f, 0.74f, 0.9f }, teal = { 0.10f, 0.34f, 0.38f, 0.9f };
	canopy(b, back, 13.4f, 33.8f, sloping(24.0f, 5.0f, 9.0f, 0.2f), 13, cloth, teal);
	b.tint = kGloss;
	for (float y : { -21.8f, -2.6f })
		b.box(-23.8f, -22.6f, y - 0.6f, y + 0.6f, 0.6f, 19.4f, 0.1f);
	b.tint = kPole;
	for (float x : { -25.6f, -44.8f })
	{
		b.turned({ x, -29.4f, -0.2f }, { x, -29.4f, 20.0f }, { { 0.0f, 0.5f }, { 1.0f, 0.42f } }, 6);
		b.box(x - 0.4f, x + 0.4f, -33.0f, -25.8f, 18.8f, 19.7f);
	}
	washing(b, { -26.0f, -26.8f, 19.0f }, { -44.4f, -26.8f, 19.0f }, 6);
	washing(b, { -26.0f, -32.0f, 19.0f }, { -44.4f, -32.0f, 19.0f }, 4);

	teamBand(b, house, 36.6f, 2.2f, 1.2f);
	teamBand(b, garage, 18.6f, 1.8f, 1.4f);
	coils(b, { { -5.6f, 36.6f, 12.9f }, { -51.8f, 36.6f, 12.9f }, { -51.8f, -38.0f, 12.9f }, { -16.0f, -38.0f, 12.9f } }, 3.6f);
	sandbags(b, { 45.8f, -25.0f, 0.0f }, { 45.8f, -1.0f, 0.0f });
	sandbags(b, { 48.6f, 3.0f, 0.0f }, { 48.6f, 28.0f, 0.0f });
	sandbags(b, { 24.0f, 39.4f, 0.0f }, { 42.0f, 39.4f, 0.0f });
	nailed(b, front, { { 4.0f, 13.6f }, { 9.6f, 13.6f }, { 9.6f, 32.2f }, { 20.0f, 32.0f } }, 4.0f, 6.4f);
	nailed(b, bayFoot, { { 11.0f, 9.0f } }, 10.0f, 12.0f);
	nailed(b, bayFront, { { 11.3f, 30.4f } }, 7.0f, 8.4f);
	nailed(b, back, { { 9.4f, 13.6f }, { 39.0f, 13.6f }, { 17.0f, 31.6f }, { 39.0f, 32.2f } }, 4.0f, 6.4f);
	nailed(b, right, { { 12.0f, 13.6f }, { 26.0f, 13.6f }, { 4.4f, 32.2f }, { 26.0f, 32.2f } }, 4.0f, 6.4f);
	static const char *const joints[3] = { "HOUSECOLOR01", "HOUSECOLOR02", "HOUSECOLOR03" };
	flagOn(b, { 4.5f, -13.3f, 57.4f }, joints, "POLE", 23.0f);
}

// ---- Signs ----

// Letters for signs that are read from a car: strokes between points of a grid of 3 by 5.
const char *strokesOf(char c)
{
	switch (c)
	{
	case 'A': return "0003031414232320" "0222";
	case 'B': return "000404141423231212021221" "21100010";
	case 'C': return "24141403030101101020";
	case 'D': return "000404141423232121100010";
	case 'E': return "0004042402120020";
	case 'F': return "000404240212";
	case 'G': return "24141403030101102022" "10202212";
	case 'H': return "000420240222";
	case 'I': return "1014";
	case 'K': return "000402240220";
	case 'L': return "04000020";
	case 'M': return "0004041212242420";
	case 'N': return "000404202024";
	case 'O': case '0': return "030101101021212323141403";
	case 'P': return "00040414142323121202";
	case 'R': return "000404141423231212021220";
	case 'S': return "24040402022222202000";
	case 'T': return "10140424";
	case 'U': return "0401011010212124";
	case 'V': return "04101024";
	case 'W': return "0400001212202024";
	case 'X': return "00240420";
	case 'Y': return "041224121210";
	case 'Z': return "042424000020";
	case '1': return "10140314";
	case '2': return "0314142323000020";
	case '3': return "04242412122121101001";
	case '4': return "040202222024";
	case '5': return "240404020212122121100010";
	case '7': return "04242410";
	case '8': return "0004042424202000" "0222";
	case '9': return "2024240404020222";
	case '-': return "0222";
	default: return "";
	}
}
void lettering(Builder &b, V3 at, V3 right, V3 up, float w, float h, const char *text, float weight = 0.085f)
{
	const float n = static_cast<float>(std::char_traits<char>::length(text)), step = w / n, size = std::min(step * 0.70f, h * 0.62f);
	const V3 x = unit(right), y = unit(up), out = unit(cross(right, up));
	++b.shape;
	for (int i = 0; text[i] != '\0'; ++i)
	{
		const V3 o = at + x * ((static_cast<float>(i) + 0.5f) * step - w * 0.5f);
		for (const char *s = strokesOf(text[i]); *s != '\0'; s += 4)
		{
			auto point = [&](int k) { return o + x * (static_cast<float>(s[k] - '1') * size * 0.5f) + y * (static_cast<float>(s[k + 1] - '2') * h * 0.25f); };
			const V3 p = point(0), q = point(2), way = unit(q - p) * (h * weight), over = unit(cross(out, way)) * (h * weight);
			b.face({ p - way - over, q + way - over, q + way + over, p - way + over });
		}
	}
}
// The same in tubes that shine by night.
void neon(Builder &b, V3 at, V3 right, V3 up, float w, float h, const char *text, Tint ink, float weight = 0.085f)
{
	const V3 out = unit(cross(right, up));
	b.tint = ink;
	lettering(b, at + out * 0.05f, right, up, w, h, text, weight);
	const float k = 1.0f / std::max({ ink.r, ink.g, ink.b, 0.25f });
	shining(b, { ink.r * k, ink.g * k, ink.b * k }, [&] { lettering(b, at + out * 0.13f, right, up, w, h, text, weight); });
}
// A plain field that is lit from within.
void lantern(Builder &b, V3 at, V3 right, V3 up, float w, float h, Tint field, V3 light)
{
	const V3 out = unit(cross(right, up));
	b.tint = field;
	sheet(b, at + out * 0.02f, right, up, w, h);
	shining(b, light, [&] { sheet(b, at + out * 0.05f, right, up, w, h); });
}
// What lies on a flat roof: a hatch with a bent pipe beside it.
void hatch(Builder &b, float x, float y, float z, float w, float d, Tint lid)
{
	b.tint = shade(lid, 0.7f);
	b.box(x - w * 0.5f, x + w * 0.5f, y - d * 0.5f, y + d * 0.5f, z - 0.1f, z + 0.9f);
	b.tint = lid;
	b.box(x - w * 0.56f, x + w * 0.56f, y - d * 0.56f, y + d * 0.56f, z + 0.8f, z + 1.3f, 0.15f);
}
void gooseneck(Builder &b, V3 at, V3 way, float h = 2.6f, float r = 0.55f)
{
	b.tint = kGreyCase;
	pipe(b, { at, at + kUp * h, at + kUp * h + way * (r * 3.4f), at + kUp * (h * 0.55f) + way * (r * 3.4f) }, r, 6);
}
// A cube with a big fan in one side and slats round it.
void airUnit(Builder &b, float x0, float x1, float y0, float y1, float z, float h, V3 blows)
{
	b.tint = kGreyCase;
	b.box(x0, x1, y0, y1, z + 0.5f, z + h, 0.25f);
	b.tint = kIron;
	b.box(x0 - 0.3f, x1 + 0.3f, y0 + 0.4f, y0 + 1.4f, z - 0.1f, z + 0.6f);
	b.box(x0 - 0.3f, x1 + 0.3f, y1 - 1.4f, y1 - 0.4f, z - 0.1f, z + 0.6f);
	const V3 c = { (x0 + x1) * 0.5f, (y0 + y1) * 0.5f, z + h * 0.53f };
	for (int i = 0; i < 4; ++i)
	{
		const V3 out[4] = { kFore, kLeft, kAft, kRight }, o = out[i], r = cross(kUp, o);
		const float half = i & 1 ? (y1 - y0) * 0.5f : (x1 - x0) * 0.5f, wide = i & 1 ? x1 - x0 : y1 - y0;
		b.tint = kGrille;
		if (dot(o, blows) < 0.5f)
		{
			b.louvre(c + o * half, r, kUp, wide * 0.84f, h * 0.68f, 7, 0.25f);
			continue;
		}
		const float q = std::min(wide, h) * 0.4f;
		b.tint = kIron;
		b.turned(c + o * (half - 0.1f), c + o * (half + 0.6f), { { 0.0f, q * 1.12f }, { 1.0f, q * 1.12f }, { 1.0f, q }, { 0.1f, q } }, 14, false);
		b.tint = kBore;
		b.turned(c + o * (half - 0.2f), c + o * (half + 0.12f), { { 0.0f, q }, { 1.0f, q } }, 14);
		b.tint = kSteel;
		++b.shape;
		for (int k = 0; k < 5; ++k)
		{
			const float a = 1.2566f * static_cast<float>(k);
			auto p = [&](float t, float e, float d) { return c + o * (half + d) + r * (q * e * std::cos(a + t)) + kUp * (q * e * std::sin(a + t)); };
			b.face({ p(-0.5f, 0.2f, 0.2f), p(-0.35f, 0.9f, 0.18f), p(0.35f, 0.9f, 0.4f), p(0.5f, 0.2f, 0.4f) });
		}
	}
	b.tint = kGrille;
	b.louvre(c + kUp * (z + h - c.z), kFore, kLeft, (x1 - x0) * 0.8f, (y1 - y0) * 0.8f, 6, 0.22f);
}

// ---- Shops ----

// A bank of offices over a shop: five floors of windows between three tall piers, a fin of blue mosaic behind.
void officeShop(Builder &b)
{
	begin(b);
	b.gives(18.0f, -26.0f, 18.0f);
	b.gives(-14.0f, 30.0f, 16.0f);
	b.gives(-20.0f, -20.0f, 13.0f);
	const Tint render = { 0.56f, 0.54f, 0.505f, 0.9f, 0.0f, Plaster }, dado = { 0.33f, 0.325f, 0.31f, 0.92f, 0.0f, Concrete }, pier = { 0.68f, 0.64f, 0.59f, 0.85f, 0.0f, Concrete }, cope = { 0.56f, 0.53f, 0.405f, 0.88f, 0.0f, Concrete }, gravel = { 0.60f, 0.50f, 0.36f, 0.95f, 0.0f, Earth }, brown = { 0.26f, 0.19f, 0.155f, 0.7f, 0.0f, Plaster };
	const float x0 = -26.0f, x1 = 26.0f, y0 = -36.4f, y1 = 32.8f;
	const Line low = rect(x0, x1, y0, 24.0f), high = rect(x0, x1, y0, y1);
	b.tint = dado;
	b.loft({ flat(grown(low, 0.3f), -0.3f), flat(grown(low, 0.3f), 19.6f), flat(low, 20.0f) }, false, false);
	b.tint = render;
	b.loft({ flat(high, 14.4f), flat(high, 68.4f) }, true, false);
	b.tint = shade(cope, 0.42f); // two dark mouldings under the coping
	b.loft({ flat(high, 66.0f), flat(grown(high, 0.9f), 66.4f), flat(grown(high, 0.9f), 67.4f), flat(grown(high, 1.9f), 67.8f), flat(grown(high, 1.9f), 69.0f) }, false, false);
	const Line top = rect(-28.9f, 28.9f, -39.0f, 40.4f);
	b.tint = shade(cope, 0.42f);
	b.loft({ flat(high, 66.2f), flat(rect(-27.6f, 27.6f, -37.8f, 39.4f), 66.6f), flat(rect(-27.6f, 27.6f, -37.8f, 39.4f), 68.8f) }, true, false);
	walled(b, top, 68.6f, 72.2f, cope, gravel, cope, 2.0f, 4.2f);
	const WallSide street = { { x1, y1, 0.0f }, kOnLeft, x1 - x0 }, front = { { x1, y0, 0.0f }, kOnFront, y1 - y0 }, back = { { x0, y1, 0.0f }, kOnBack, y1 - y0 }, side = { { x0, y0, 0.0f }, kFore, x1 - x0 };
	// The piers, fluted, on a foot.
	for (float x : { -22.7f, 0.0f, 22.7f })
	{
		b.tint = pier;
		b.box(x - 3.8f, x + 3.8f, y1 - 1.0f, 38.8f, 3.0f, 66.4f, 0.25f);
		b.box(x - 4.4f, x + 4.4f, y1 - 1.0f, 39.4f, -0.3f, 3.4f, 0.3f);
		b.box(x - 4.3f, x + 4.3f, y1 - 1.0f, 39.3f, 63.0f, 66.4f, 0.4f);
		b.tint = shade(pier, 0.72f);
		b.plaque({ x, 38.8f, 33.6f }, kOnLeft, kUp, 4.4f, 56.0f, 0.12f);
		for (float s : { -1.0f, 1.0f })
			b.plaque({ x + s * 3.8f, 35.4f, 33.6f }, s > 0.0f ? kOnFront : kOnBack, kUp, 4.0f, 56.0f, 0.12f);
		b.tint = pier;
		b.plaque({ x, 38.9f, 33.6f }, kOnLeft, kUp, 2.4f, 54.0f, 0.3f, 0.1f);
		for (float s : { -1.0f, 1.0f })
			b.plaque({ x + s * 3.9f, 35.4f, 33.6f }, s > 0.0f ? kOnFront : kOnBack, kUp, 2.2f, 54.0f, 0.3f, 0.1f);
	}
	const std::vector<float> floors = { 19.4f, 29.4f, 39.4f, 49.4f, 59.4f };
	const Spots at = grid({ 8.4f + 2.3f, 13.2f + 3.6f, 34.0f + 1.2f, 39.8f + 1.5f }, floors);
	glaze(b, street, at, { 5.2f, 6.6f, 1, 1, kWhiteFrame, kBluePane, 0.0f }, 0x4b2d6u, 0x2a594u, { 0.70f, 0.69f, 0.62f, 0.85f });
	b.tint = brown;
	repeat(b, { 0.0f, 0.0f, 10.0f }, 6);
	for (float a : { 14.4f, 37.6f })
		b.plaque(street.at(a, 14.9f), kOnLeft, kUp, 15.6f, 1.6f, 0.9f, 0.1f);
	b.use(brown);
	// The shop, set back under the first floor.
	const WallSide inner = { { x1, 24.0f, 0.0f }, kOnLeft, x1 - x0 };
	shop(b, inner, 3.0f, 23.4f, 0.8f, 12.0f, 4, 2, kScaffold);
	shop(b, inner, 28.6f, 49.0f, 0.8f, 12.0f, 4, 1, kScaffold);
	b.tint = kPaleSlab;
	b.box(x0, x1, 24.0f, 38.0f, -0.3f, 0.5f);
	b.tint = { 0.13f, 0.27f, 0.30f, 0.6f, 0.0f, Plaster };
	for (float a : { 14.4f, 37.6f })
		b.plaque(street.at(a, 12.4f, -0.6f), kOnLeft, kUp, 15.0f, 3.2f, 0.8f, 0.1f);
	neon(b, street.at(14.4f, 12.4f, 0.2f), kOnLeft, kUp, 13.6f, 1.9f, "NICKEL", { 0.88f, 0.76f, 0.42f, 0.5f });
	neon(b, street.at(37.6f, 12.4f, 0.2f), kOnLeft, kUp, 13.6f, 1.9f, "AND DIME", { 0.88f, 0.76f, 0.42f, 0.5f });
	// Doors for deliveries, what boys have sprayed beside them, pipes.
	for (int i = 0; i < 2; ++i)
	{
		const WallSide &s = i ? back : front;
		const float a = i ? 47.4f : 21.0f;
		b.tint = shade(pier, 0.8f);
		b.plaque(s.at(a, 9.0f), s.right, kUp, 15.0f, 18.4f, 0.8f, 0.15f);
		shutter(b, s.at(a, 0.6f, 0.7f), s.right, 12.0f, 15.6f, { 0.42f, 0.42f, 0.42f, 0.6f, 0.0f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f });
		b.tint = { 0.68f, 0.30f, 0.08f, 0.8f, 0.0f, Plaster };
		lettering(b, s.at(a, 9.0f, 1.2f), s.right, kUp, 11.0f, 2.2f, "NO PARKING", 0.1f);
		b.tint = kScaffold;
		b.plaque(s.at(a, 19.6f), s.right, kUp, 1.6f, 1.0f, 1.8f, 0.2f);
		lit(b, s.at(a, 19.4f, 1.8f), s.right, kUp, 1.2f, 0.8f);
		b.tint = { 0.12f, 0.34f, 0.17f, 0.85f, 0.0f, Plaster };
		writing(b, s.at(i ? 24.0f : 46.0f, 8.4f, 0.34f), unit(s.right + kUp * 0.14f), kUp, 14.0f, 7.4f, "Zxs");
		b.tint = kGreyCase;
		b.turned(s.at(i ? 56.6f : 63.6f, 0.0f, 0.9f), s.at(i ? 56.6f : 63.6f, 66.0f, 0.9f), { { 0.0f, 0.6f }, { 1.0f, 0.6f } }, 6);
		repeat(b, kUp * 13.0f, 5);
		b.plaque(s.at(i ? 56.6f : 63.6f, 7.0f), s.right, kUp, 2.0f, 0.8f, 1.6f);
		b.use(kGreyCase);
		for (float z : { 36.0f, 52.0f }) // joints between the panels of the wall
			b.plaque(s.at(s.width * 0.5f, z), s.right, kUp, s.width - 0.6f, 0.35f, 0.12f);
	}
	// The side: large panels, the fin.
	b.tint = shade(render, 0.8f);
	b.stamps.clear();
	for (float z : { 0.0f, 17.0f, 34.0f })
		for (float x : { 0.0f, 7.0f, 35.4f, 42.4f })
			b.stamps.push_back({ b.part, { x, 0.0f, z } });
	b.plaque(side.at(4.6f, 23.0f), kFore, kUp, 6.2f, 15.6f, 0.4f, 0.12f);
	b.use(render);
	shop(b, side, 2.0f, 15.0f, 1.2f, 12.4f, 3, 1, kScaffold);
	shop(b, side, 37.4f, 50.0f, 1.2f, 12.4f, 3, 1, kScaffold);
	const Tint blue = { 0.10f, 0.185f, 0.26f, 0.45f, 0.0f, Brick, 0.22f, 0.36f, 0.42f }, green = { 0.11f, 0.27f, 0.20f, 0.45f, 0.0f, Brick, 0.24f, 0.45f, 0.38f };
	b.tint = blue;
	b.box(-10.2f, 10.6f, -40.2f, y0 + 0.4f, -0.2f, 72.2f);
	b.tint = green;
	b.box(-4.2f, 4.6f, -40.5f, y0 + 0.4f, -0.2f, 72.4f);
	b.tint = kScaffold;
	b.box(-4.4f, 4.8f, -40.9f, -40.3f, 24.0f, 64.0f, 0.1f);
	const char *const name[5] = { "S", "T", "O", "R", "E" };
	for (int i = 0; i < 5; ++i)
		neon(b, { 0.2f, -40.95f, 60.0f - 7.8f * static_cast<float>(i) }, kFore, kUp, 7.6f, 5.4f, name[i], { 0.92f, 0.62f, 0.22f, 0.4f }, 0.1f);

	// On the roof.
	fans(b, { -4.0f, -31.0f, 70.2f }, kFore, 2, 6.4f, 4.6f);
	duct(b, { 11.4f, -28.0f, 70.2f }, { 17.0f, -28.0f, 70.2f }, 4.0f, 3.0f);
	for (float x : { -9.0f, 2.0f, 13.0f })
		for (float y : { 4.0f, 19.0f })
			vent(b, x, y, 70.2f, 5.0f, 5.0f, 5);
	hatch(b, -16.0f, -14.0f, 70.2f, 5.0f, 4.0f, kGreyCase);
	gooseneck(b, { 18.0f, -8.0f, 70.0f }, kAft);
	gooseneck(b, { -17.0f, 26.0f, 70.0f }, kFore);
	aerial(b, { -19.0f, -30.0f, 70.2f }, 9.0f);

	teamBand(b, top, 68.2f, 2.0f, 1.0f);
	coils(b, ringOf(grown(top, -2.0f), 72.0f), 3.6f);
	coils(b, { { 29.4f, -36.0f, 0.2f }, { 29.4f, 0.0f, 0.2f } }, 3.6f);
	sandbags(b, { -16.0f, 41.4f, 0.0f }, { -6.0f, 41.4f, 0.0f });
	sandbags(b, { 6.0f, 41.4f, 0.0f }, { 17.0f, 41.4f, 0.0f });
	sandbags(b, { 24.0f, 6.0f, 72.0f }, { 24.0f, 32.0f, 72.0f }, 2);
	sandbags(b, { 24.0f, -34.0f, 72.0f }, { 24.0f, -12.0f, 72.0f }, 2);
	nailed(b, street, at, 5.2f, 6.6f, 0x29a4bu);
	nailed(b, inner, { { 13.2f, 6.6f }, { 38.8f, 6.6f } }, 18.0f, 8.0f);
	flagOfTheirs(b, { -21.2f, 31.5f, 66.5f });
}

// A shop that was a bank: fluted columns in fours on tall plinths, a cornice all round, rough brick on the long sides, an awning behind.
void bankShop(Builder &b)
{
	begin(b);
	b.gives(20.0f, -20.0f, 17.0f);
	b.gives(-18.0f, 24.0f, 16.0f);
	b.gives(-14.0f, -34.0f, 13.0f);
	const Tint lime = { 0.71f, 0.66f, 0.53f, 0.8f, 0.0f, Plaster }, limeDark = { 0.40f, 0.37f, 0.29f, 0.85f, 0.0f, Plaster }, ashlar = { 0.50f, 0.49f, 0.47f, 0.88f, 0.0f, Concrete }, attic = { 0.33f, 0.325f, 0.325f, 0.88f, 0.0f, Concrete }, granite = { 0.57f, 0.565f, 0.54f, 0.8f, 0.0f, Concrete }, brick = { 0.60f, 0.515f, 0.47f, 0.92f, 0.0f, Brick, 0.42f, 0.36f, 0.33f }, quoin = { 0.42f, 0.42f, 0.41f, 0.88f, 0.0f, Plaster }, cream = { 0.66f, 0.59f, 0.44f, 0.85f, 0.0f, Plaster }, gravel = { 0.68f, 0.61f, 0.54f, 0.95f, 0.0f, Earth };
	const float x0 = -23.6f, x1 = 23.6f, y0 = -39.6f, y1 = 36.4f;
	const Line plan = rect(x0, x1, y0, y1), wide = rect(-24.0f, 24.0f, -40.0f, 45.8f);
	b.tint = brick;
	b.loft({ flat(plan, -0.3f), flat(plan, 49.0f) }, false, false);
	b.tint = granite;
	b.loft({ flat(grown(plan, 0.8f), -0.3f), flat(grown(plan, 0.8f), 2.2f), flat(plan, 2.7f) }, false, false);
	// The cornice: steps outwards, dark below, bright on top; the attic with its teeth.
	b.tint = limeDark;
	b.loft({ flat(wide, 46.0f), flat(grown(wide, 0.6f), 46.0f), flat(grown(wide, 0.9f), 47.8f), flat(grown(wide, 2.4f), 48.6f), flat(grown(wide, 2.6f), 49.8f), flat(grown(wide, 4.6f), 51.2f), flat(grown(wide, 4.8f), 52.2f) }, true, false);
	b.tint = lime;
	b.loft({ flat(grown(wide, 4.8f), 52.1f), flat(grown(wide, 5.3f), 52.3f), flat(grown(wide, 5.3f), 53.4f), flat(grown(wide, 4.0f), 53.7f) }, false, true);
	const Line up = rect(-23.4f, 23.8f, -39.2f, 41.6f);
	walled(b, up, 53.4f, 59.5f, attic, gravel, shade(attic, 0.75f), 2.4f, 2.6f);
	for (int i = 0; i < 4; ++i)
	{
		const WallSide s = sideOf(static_cast<Facing>(i), -23.4f, 23.8f, -39.2f, 41.6f);
		const int n = static_cast<int>(s.width / 2.6f);
		b.tint = lime;
		repeat(b, s.right * (s.width / static_cast<float>(n)), n);
		b.plaque(s.at(s.width * 0.5f / static_cast<float>(n), 55.8f), s.right, kUp, 1.3f, 1.8f, 0.5f);
		b.use(shade(attic, 1.4f));
		b.plaque(s.at(s.width * 0.5f, 54.4f), s.right, kUp, s.width + 0.8f, 0.7f, 0.4f);
	}
	// Quoins at the four corners.
	for (int i = 0; i < 4; ++i)
	{
		const WallSide s = sideOf(static_cast<Facing>(i), x0, x1, y0, y1);
		for (int k = 0; k < 2; ++k)
		{
			b.tint = k ? quoin : shade(quoin, 1.18f);
			b.stamps.clear();
			const float w = k ? 5.6f : 3.8f, z = 12.6f + (k ? 2.1f : 0.0f);
			for (int n = 0; n < 8; ++n)
				for (float a : { w * 0.5f, s.width - w * 0.5f })
					b.stamps.push_back({ b.part, s.right * (a - w * 0.5f) + kUp * (4.2f * static_cast<float>(n)) });
			b.plaque(s.at(w * 0.5f, z), s.right, kUp, w, 1.9f, 0.5f, 0.12f);
		}
		b.use(quoin);
	}
	// The front that looks to the left: stone, a door under a pediment, four columns on either side.
	const WallSide street = sideOf(Left, x0, x1, y0, y1), back = sideOf(Right, x0, x1, y0, y1);
	b.tint = ashlar;
	b.plaque(street.at(23.6f, 25.0f), kOnLeft, kUp, 34.0f, 42.0f, 0.5f);
	for (float s : { -1.0f, 1.0f })
	{
		const float m = s * 23.4f;
		b.tint = granite;
		b.box(m - 6.0f, m + 6.0f, 36.0f, 48.4f, -0.3f, 2.4f, 0.25f);
		b.box(m - 5.7f, m + 5.7f, 36.0f, 48.1f, 2.3f, 4.6f, 0.25f);
		b.box(m - 4.9f, m + 4.9f, 36.0f, 47.2f, 4.5f, 12.8f, 0.2f);
		b.box(m - 5.5f, m + 5.5f, 36.0f, 47.8f, 12.6f, 13.8f, 0.3f);
		b.tint = shade(granite, 0.72f);
		b.plaque({ m, 47.2f, 8.6f }, kOnLeft, kUp, 6.8f, 5.4f, 0.12f);
		b.plaque({ m + 4.9f, 41.8f, 8.6f }, kOnFront, kUp, 7.8f, 5.4f, 0.12f);
		b.plaque({ m - 4.9f, 41.8f, 8.6f }, kOnBack, kUp, 7.8f, 5.4f, 0.12f);
		b.tint = granite;
		b.plaque({ m, 47.3f, 8.6f }, kOnLeft, kUp, 5.2f, 3.8f, 0.3f, 0.12f);
		b.plaque({ m + 5.0f, 41.8f, 8.6f }, kOnFront, kUp, 6.2f, 3.8f, 0.3f, 0.12f);
		b.plaque({ m - 5.0f, 41.8f, 8.6f }, kOnBack, kUp, 6.2f, 3.8f, 0.3f, 0.12f);
	}
	b.tint = lime;
	b.stamps.clear();
	for (float x : { 26.0f, 20.8f, -20.8f, -26.0f }) // (all have the shade of the outermost)
		for (float y : { 0.0f, -5.4f })
			b.stamps.push_back({ b.part, { x - 26.0f, y, 0.0f } });
	{
		auto ring = [&](float r, float z, bool plain) {
			Ring q;
			for (int i = 0; i < 20; ++i)
			{
				const float a = 0.3141593f * static_cast<float>(i), k = plain || (i & 1) ? r : r * 0.86f;
				q.push_back({ 26.0f + k * std::cos(a), 45.0f + k * std::sin(a), z });
			}
			return q;
		};
		b.loft({ ring(2.45f, 13.6f, true), ring(2.45f, 14.6f, true), ring(2.05f, 15.0f, true), ring(2.05f, 15.4f, false), ring(1.85f, 43.4f, false), ring(1.85f, 43.8f, true), ring(2.5f, 44.8f, true), ring(2.5f, 46.2f, true) }, false, false);
	}
	b.use(granite);
	for (int i = 0; i < 5; ++i)
		b.box(-17.4f, 17.4f, 36.4f, 47.4f - 1.9f * static_cast<float>(i), i == 0 ? -0.3f : 0.95f * static_cast<float>(i), 0.95f * static_cast<float>(i + 1));
	shop(b, { street.at(0.0f, 0.0f, 0.5f), kOnLeft, 47.2f }, 14.4f, 32.8f, 4.8f, 20.4f, 3, 1, shade(granite, 0.9f), { 1.0f, 0.88f, 0.58f });
	b.tint = lime;
	for (float s : { -1.0f, 1.0f })
		b.box(s * 10.6f - 1.3f, s * 10.6f + 1.3f, 36.8f, 39.6f, 4.6f, 22.0f, 0.15f);
	b.box(-13.4f, 13.4f, 36.6f, 40.6f, 21.8f, 25.4f, 0.4f);
	b.plaque({ 0.0f, 36.9f, 26.0f }, kOnLeft, kUp, { { -11.6f, 0.0f }, { 11.6f, 0.0f }, { 0.0f, 8.4f } }, 2.6f, 0.5f);
	b.tint = { 0.36f, 0.14f, 0.09f, 0.85f, 0.0f, Plaster };
	b.plaque({ 0.0f, 39.5f, 27.0f }, kOnLeft, kUp, { { -7.4f, 0.0f }, { 7.4f, 0.0f }, { 0.0f, 5.2f } }, 0.12f);
	neon(b, { 0.0f, 40.6f, 23.6f }, kOnLeft, kUp, 22.0f, 2.2f, "OLD TREASURY", { 0.36f, 0.25f, 0.12f, 0.6f });
	for (float x : { -15.6f, 15.6f }) // lanterns
	{
		b.tint = kScaffold;
		b.plaque({ x, 36.9f, 20.0f }, kOnLeft, kUp, 1.8f, 3.4f, 1.6f, 0.3f);
		lit(b, { x, 38.5f, 20.0f }, kOnLeft, kUp, 1.3f, 2.4f);
	}
	// Behind: windows with shutters over an awning, shops, bollards of stone.
	b.tint = cream;
	b.plaque(back.at(23.6f, 32.0f), kFore, kUp, 34.0f, 28.0f, 0.5f);
	const Spots upper = { { 10.6f, 40.4f }, { 23.6f, 40.4f }, { 36.6f, 40.4f } };
	glaze(b, { back.at(0.0f, 0.0f, 0.5f), kFore, 47.2f }, upper, { 4.6f, 7.6f, 1, 2, kWhiteFrame, kBluePane, 0.6f }, 5u);
	b.tint = { 0.17f, 0.20f, 0.23f, 0.7f, 0.0f, Smooth };
	b.stamps.clear();
	for (P2 p : upper)
		for (float k : { -4.1f, 4.1f })
			b.stamps.push_back({ b.part, { p.x + k - 6.5f, 0.0f, 0.0f } });
	b.louvre(back.at(6.5f, 40.4f, 0.5f), kFore, kUp, 2.6f, 8.6f, 8, 0.35f);
	b.use(cream);
	shop(b, back, 6.0f, 20.0f, 0.8f, 14.8f, 3, 2, kScaffold, { 1.0f, 0.84f, 0.42f });
	shop(b, back, 27.2f, 41.2f, 0.8f, 14.8f, 3, 0, kScaffold, { 1.0f, 0.84f, 0.42f });
	b.tint = kBore;
	b.plaque(back.at(23.6f, 7.0f), kFore, kUp, 5.6f, 13.6f, 0.2f);
	const Tint gold = { 0.50f, 0.345f, 0.12f, 0.9f }, goldDark = { 0.42f, 0.28f, 0.095f, 0.9f };
	canopy(b, back, 3.4f, 43.8f, sloping(32.4f, 14.6f, 8.8f, 0.6f), 14, gold, goldDark);
	b.tint = granite;
	for (float x : { -23.2f, 23.2f })
		b.box(x - 3.0f, x + 3.0f, -43.8f, -36.8f, -0.3f, 11.4f, 0.3f);

	hatch(b, -4.0f, 21.0f, 57.1f, 6.0f, 6.0f, { 0.30f, 0.31f, 0.33f, 0.7f, 0.0f, Plaster });
	hatch(b, 5.6f, 21.0f, 57.1f, 6.0f, 6.0f, { 0.30f, 0.31f, 0.33f, 0.7f, 0.0f, Plaster });
	fans(b, { -6.0f, -26.0f, 57.1f }, kFore, 2, 5.4f, 4.2f, kGreyCase);
	gooseneck(b, { 14.0f, -8.0f, 57.0f }, kAft);
	gooseneck(b, { -15.0f, 4.0f, 57.0f }, kFore);

	teamBand(b, grown(wide, 4.4f), 51.4f, 2.0f, 2.2f);
	coils(b, ringOf(grown(wide, 2.6f), 53.8f), 3.6f);
	sandbags(b, { -16.0f, 51.4f, 0.0f }, { -5.0f, 51.4f, 0.0f });
	sandbags(b, { 5.0f, 51.4f, 0.0f }, { 16.0f, 51.4f, 0.0f });
	sandbags(b, { -14.0f, -45.6f, 0.0f }, { 14.0f, -45.6f, 0.0f });
	nailed(b, back, { { 13.0f, 7.6f }, { 34.2f, 7.6f }, { 10.6f, 40.4f }, { 36.6f, 40.4f } }, 9.0f, 8.0f);
	nailed(b, { street.at(0.0f, 0.0f, 0.7f), kOnLeft, 47.2f }, { { 23.6f, 12.4f } }, 15.0f, 10.0f);
	flagOfTheirs(b, { -13.2f, 34.6f, 53.6f });
}

// ---- Food and fuel ----

// A hamburger on a sign: a bun with seeds, salad, cheese, meat.
void burger(Builder &b, V3 at, V3 right, V3 up, float r)
{
	const V3 x = unit(right), y = unit(up), out = unit(cross(right, up));
	const Tint bun = { 0.80f, 0.50f, 0.17f, 0.6f, 0.0f, Plaster }, seed = { 0.93f, 0.85f, 0.62f, 0.6f, 0.0f, Plaster }, salad = { 0.36f, 0.62f, 0.12f, 0.6f, 0.0f, Plaster }, cheese = { 0.90f, 0.64f, 0.10f, 0.6f, 0.0f, Plaster }, meat = { 0.25f, 0.115f, 0.05f, 0.7f, 0.0f, Plaster };
	Line crown = { { -r, r * 0.14f }, { r, r * 0.14f } }, heel = { { -r * 0.92f, -r * 0.42f }, { -r * 0.78f, -r * 0.72f }, { r * 0.78f, -r * 0.72f }, { r * 0.92f, -r * 0.42f } };
	for (int i = 1; i < 10; ++i)
	{
		const float a = 0.3141593f * static_cast<float>(i);
		crown.push_back({ r * std::cos(a), r * (0.14f + 0.74f * std::sin(a)) });
	}
	b.tint = bun;
	b.plaque(at, right, up, crown, 0.5f, 0.15f);
	b.plaque(at, right, up, heel, 0.5f, 0.12f);
	b.tint = meat;
	b.plaque(at - y * (r * 0.30f), right, up, r * 2.0f, r * 0.26f, 0.55f, 0.1f);
	b.tint = cheese;
	b.plaque(at - y * (r * 0.10f), right, up, { { -r * 0.98f, r * 0.05f }, { -r * 0.6f, -r * 0.16f }, { -r * 0.2f, r * 0.0f }, { r * 0.2f, -r * 0.18f }, { r * 0.6f, 0.0f }, { r * 0.98f, r * 0.05f }, { r * 0.98f, r * 0.09f }, { -r * 0.98f, r * 0.09f } }, 0.6f);
	b.tint = salad;
	b.plaque(at + y * (r * 0.07f), right, up, { { -r * 1.08f, 0.0f }, { -r * 0.8f, -r * 0.1f }, { -r * 0.5f, r * 0.02f }, { -r * 0.2f, -r * 0.1f }, { r * 0.1f, r * 0.02f }, { r * 0.4f, -r * 0.1f }, { r * 0.75f, r * 0.02f }, { r * 1.08f, -r * 0.05f }, { r * 1.0f, r * 0.13f }, { -r * 1.0f, r * 0.13f } }, 0.65f);
	b.tint = seed;
	for (P2 p : { P2{ -0.5f, 0.42f }, P2{ -0.16f, 0.62f }, P2{ 0.2f, 0.42f }, P2{ 0.52f, 0.52f } })
		b.plaque(at + x * (r * p.x) + y * (r * p.y) + out * 0.5f, right, up, r * 0.16f, r * 0.09f, 0.08f);
}
// The gable of the burger bar: a board with a hump, edged in red.
void humpedSign(Builder &b, V3 at, V3 right)
{
	const V3 out = unit(cross(right, kUp));
	auto shape = [](float g) {
		Line l = { { -6.6f - g, -3.6f - g }, { 6.6f + g, -3.6f - g }, { 6.6f + g, 1.2f + g }, { 4.2f + g * 0.8f, 1.5f + g } };
		for (int i = 1; i < 7; ++i)
		{
			const float a = 0.3490659f * static_cast<float>(i) + 0.3490659f;
			l.push_back({ (3.9f + g) * std::cos(a), 1.5f + (2.4f + g) * std::sin(a) });
		}
		l.push_back({ -4.2f - g * 0.8f, 1.5f + g });
		l.push_back({ -6.6f - g, 1.2f + g });
		return l;
	};
	b.tint = { 0.66f, 0.15f, 0.12f, 0.45f, 0.0f, Plaster };
	b.plaque(at, right, kUp, shape(0.7f), 0.9f, 0.12f);
	b.plaque(at, right * -1.0f, kUp, shape(0.7f), 0.7f, 0.12f);
	b.tint = { 0.70f, 0.66f, 0.58f, 0.6f, 0.0f, Plaster };
	b.plaque(at + out * 0.85f, right, kUp, shape(0.0f), 0.12f);
	shining(b, { 1.0f, 0.86f, 0.60f }, [&] { Ring r; for (P2 p : shape(-0.1f)) r.push_back(at + out * 1.03f + unit(right) * p.x + kUp * p.y); ++b.shape; b.face(r); });
	burger(b, at + out * 0.97f + kUp * 0.4f, right, kUp, 3.0f);
}
void burgerBar(Builder &b)
{
	begin(b);
	b.gives(20.0f, 8.0f, 13.0f);
	b.gives(-14.0f, 20.0f, 13.0f);
	b.gives(-4.0f, -14.0f, 10.0f);
	const Tint pebble = { 0.60f, 0.545f, 0.485f, 0.92f, 0.0f, Plaster }, stone = { 0.56f, 0.55f, 0.49f, 0.9f, 0.0f, Stone, 0.25f, 0.245f, 0.22f }, red = { 0.60f, 0.17f, 0.13f, 0.6f, 0.0f, Tiles }, lacquer = { 0.66f, 0.25f, 0.21f, 0.5f, 0.0f, Plaster }, felt = { 0.27f, 0.255f, 0.215f, 0.95f, 0.0f, Deck }, white = { 0.78f, 0.74f, 0.66f, 0.7f, 0.0f, Plaster };
	// The dining room.
	const Line room = rect(-19.4f, 14.4f, -7.6f, 25.0f), rim = rect(-20.8f, 15.8f, -9.0f, 26.4f), in = rect(-17.8f, 12.8f, -6.0f, 23.4f);
	b.tint = pebble;
	b.loft({ flat(room, 0.0f), flat(room, 14.8f) }, false, false);
	b.tint = stone;
	b.loft({ flat(grown(room, 0.6f), -0.3f), flat(grown(room, 0.6f), 5.8f) }, false, false);
	b.tint = white;
	b.loft({ flat(grown(room, 0.9f), 5.6f), flat(grown(room, 0.9f), 6.3f), flat(room, 6.6f) }, false, false);
	b.loft({ flat(room, 13.0f), flat(grown(rim, -0.4f), 13.2f), flat(grown(rim, -0.2f), 14.4f) }, false, false);
	b.tint = red; // the skirt of tiles round its flat roof
	{
		const Ring low = flat(rim, 14.3f), high = flat(in, 21.8f);
		for (size_t i = 0; i < 4u; ++i)
			slope(b, { low[i], low[(i + 1u) % 4u], high[(i + 1u) % 4u], high[i] });
		const Cover k = { red, lacquer, white };
		for (size_t i = 0; i < 4u; ++i)
			capped(b, low[i], high[i], k, 0.45f);
	}
	b.tint = lacquer;
	b.loft({ flat(grown(in, 0.4f), 21.5f), flat(grown(in, 0.4f), 22.3f), flat(grown(in, -0.6f), 22.3f) }, false, false);
	b.tint = shade(pebble, 0.85f);
	b.loft({ flat(grown(in, -0.6f), 22.3f), flat(grown(in, -1.6f), 21.8f), flat(grown(in, -1.6f), 19.2f) }, false, false);
	b.tint = felt;
	stripe(b, -16.4f, 11.4f, -4.6f, 22.0f, 19.3f);
	const WallSide left = sideOf(Left, -19.4f, 14.4f, -7.6f, 25.0f), front = sideOf(Front, -19.4f, 14.4f, -7.6f, 25.0f), back = sideOf(Back, -19.4f, 14.4f, -7.6f, 25.0f), hatchSide = sideOf(Right, -19.4f, 14.4f, -7.6f, 25.0f);
	const Tint pane = { 0.21f, 0.28f, 0.40f, 0.08f };
	const V3 warm = { 1.0f, 0.88f, 0.60f };
	auto wideWindow = [&](const WallSide &s, float a, float w) {
		b.tint = white;
		b.plaque(s.at(a, 9.9f), s.right, kUp, w + 1.2f, 7.0f, 0.4f);
		b.tint = pane;
		sheet(b, s.at(a, 9.9f, 0.43f), s.right, kUp, w, 5.8f);
		b.tint = { 0.44f, 0.14f, 0.11f, 0.7f, 0.0f, Plaster }; // seats inside, seen through it
		b.plaque(s.at(a, 8.0f, 0.44f), s.right, kUp, w * 0.8f, 1.6f, 0.05f);
		shining(b, warm, [&] { sheet(b, s.at(a, 9.9f, 0.52f), s.right, kUp, w * 0.98f, 5.6f); });
	};
	for (float a : { 4.8f, 12.8f, 20.8f, 28.8f })
		wideWindow(left, a, 6.6f);
	wideWindow(front, 29.4f, 4.8f);
	wideWindow(front, 2.4f, 3.0f);
	wideWindow(back, 3.0f, 4.0f);
	wideWindow(hatchSide, 7.0f, 6.0f); // where cars are served, and pay
	wideWindow(hatchSide, 25.0f, 6.0f);
	for (float a : { 7.0f, 25.0f })
	{
		b.tint = kSteel;
		b.plaque(hatchSide.at(a, 6.2f), kFore, kUp, 6.4f, 0.4f, 1.8f);
	}
	// The two square ends: an open porch in front, the kitchen behind.
	const Line porch = rect(7.6f, 29.2f, -2.4f, 19.6f), kitchen = rect(-29.6f, -13.2f, -2.4f, 19.6f);
	auto lid = [&](const Line &p, float z) {
		b.tint = pebble;
		b.loft({ flat(p, 14.6f), flat(p, z - 0.8f) }, true, false);
		walled(b, grown(p, 0.35f), z - 1.2f, z, white, felt, white, 0.5f, 0.5f);
	};
	lid(porch, 23.0f);
	lid(kitchen, 23.0f);
	b.tint = pebble;
	b.loft({ flat(kitchen, 0.0f), flat(kitchen, 14.8f) }, false, false);
	b.box(12.0f, 18.4f, -2.4f, 19.6f, 0.0f, 14.8f);
	b.tint = stone;
	b.loft({ flat(grown(kitchen, 0.6f), -0.3f), flat(grown(kitchen, 0.6f), 5.8f), flat(kitchen, 6.2f) }, false, false);
	b.box(12.0f, 18.9f, -2.9f, 20.1f, -0.3f, 5.8f);
	for (float y : { -2.4f, 15.6f })
	{
		b.tint = pebble;
		b.box(25.2f, 29.2f, y, y + 4.0f, 0.0f, 14.8f);
		b.tint = lacquer;
		b.box(25.0f, 29.4f, y - 0.2f, y + 4.2f, -0.3f, 3.8f, 0.15f);
		b.tint = white;
		b.box(24.9f, 29.5f, y - 0.3f, y + 4.3f, 3.7f, 4.3f);
	}
	const WallSide entrance = { { 18.4f, -2.4f, 0.0f }, kOnFront, 22.0f }, rear = { { -29.6f, 19.6f, 0.0f }, kOnBack, 22.0f };
	shop(b, { entrance.at(0.0f, 0.0f, 0.5f), kOnFront, 22.0f }, 4.0f, 18.0f, 0.6f, 11.4f, 4, 1, white, warm, pane);
	b.tint = white; // double doors behind
	b.plaque(rear.at(15.0f, 6.2f), kOnBack, kUp, 9.4f, 12.0f, 0.8f);
	b.tint = pane;
	for (float a : { 12.8f, 17.2f })
	{
		sheet(b, rear.at(a, 8.8f, 0.84f), kOnBack, kUp, 3.4f, 4.6f);
		lit(b, rear.at(a, 8.8f, 0.86f), kOnBack, kUp, 3.2f, 4.4f);
	}
	b.tint = shade(white, 0.7f);
	b.plaque(rear.at(15.0f, 6.2f, 0.8f), kOnBack, kUp, 0.4f, 11.6f, 0.12f);
	drum(b, { -31.0f + 0.4f, 16.6f, 0.0f }, { 0.20f, 0.30f, 0.24f, 0.6f, 0.0f, Painted }, 1.0f, 4.0f);
	humpedSign(b, { 29.5f, 8.6f, 22.7f }, kOnFront);
	humpedSign(b, { -29.9f, 8.6f, 22.7f }, kOnBack);
	// On the roofs.
	airUnit(b, -10.6f, -4.4f, 9.8f, 16.0f, 19.3f, 4.8f, kFore);
	for (float x : { 21.4f, 2.6f, -20.4f })
	{
		const float z = x > 0.0f && x < 10.0f ? 19.3f : 22.4f;
		hatch(b, x - 3.0f, 2.2f, z, 3.6f, 3.0f, white);
		hatch(b, x - 3.0f, 6.8f, z, 3.6f, 3.0f, white);
		hatch(b, x + 3.6f, 10.2f, z, 2.2f, 2.0f, white);
		gooseneck(b, { x + 3.6f, 13.4f, z - 0.1f }, kAft, 1.8f, 0.5f);
	}
	// The lane for cars: a kerb with gravel, two pillars, a trellis over it.
	const Line lane = rect(-20.4f, 26.4f, -25.8f, -20.0f);
	b.tint = lacquer;
	b.loft({ flat(lane, -0.3f), flat(lane, 2.4f), flat(grown(lane, -1.0f), 2.4f), flat(grown(lane, -1.0f), 1.9f) }, false, false);
	b.tint = { 0.58f, 0.57f, 0.53f, 0.95f, 0.0f, Earth };
	b.face(flat(grown(lane, -1.0f), 2.0f));
	shrubs(b, rect(9.0f, 22.0f, -24.6f, -21.2f), 1.8f, 3.2f, 2.8f);
	const Tint beam = { 0.42f, 0.43f, 0.36f, 0.85f, 0.0f, Wood };
	for (float x : { 5.8f, -12.0f })
	{
		b.tint = pebble;
		b.box(x - 1.8f, x + 1.8f, -24.7f, -21.1f, 1.9f, 17.0f);
		b.tint = lacquer;
		b.box(x - 2.0f, x + 2.0f, -24.9f, -20.9f, 1.9f, 5.0f, 0.1f);
		b.tint = white;
		b.box(x - 2.2f, x + 2.2f, -25.1f, -20.7f, 16.8f, 18.0f, 0.25f);
		b.tint = beam;
		b.box(x - 0.9f, x + 0.9f, -26.4f, -7.8f, 13.2f, 15.0f);
	}
	b.box(-15.4f, 9.0f, -23.8f, -22.0f, 12.8f, 14.6f);
	b.tint = lacquer;
	repeat(b, { 0.0f, 2.55f, 0.0f }, 4);
	b.box(-16.0f, 8.8f, -19.4f, -18.4f, 14.9f, 16.4f);
	b.use(lacquer);
	{ // the board with the prices, on a joint of its own
		b.tint = kWhiteTin;
		b.turned({ 26.4f - 2.0f, -23.0f, 1.8f }, { 26.4f - 2.0f, -23.0f, 13.6f }, { { 0.0f, 0.9f }, { 0.08f, 0.9f }, { 0.1f, 0.6f }, { 1.0f, 0.6f } }, 8);
		b.plaque({ 25.6f, -23.0f, 14.0f }, kOnBack, kUp, 1.8f, 2.4f, 1.6f);
		const Aside aside(b);
		b.on("SIGN", "SIGN");
		b.tint = { 0.50f, 0.51f, 0.53f, 0.4f, 0.3f, Smooth };
		b.box(25.6f, 27.4f, -27.7f, -18.4f, 12.8f, 31.0f, 0.25f);
		for (float s : { 1.0f, -1.0f })
		{
			const V3 r = s > 0.0f ? kOnFront : kOnBack, o = { s > 0.0f ? 27.4f : 25.6f, -23.05f, 21.9f }, f = { s, 0.0f, 0.0f };
			lantern(b, o, r, kUp, 7.9f, 16.8f, { 0.72f, 0.12f, 0.075f, 0.35f }, { 0.95f, 0.22f, 0.12f });
			burger(b, o + kUp * 4.0f + f * 0.06f, r, kUp, 3.2f);
			const Tint bone = { 0.92f, 0.88f, 0.76f, 0.5f };
			neon(b, o + kUp * -0.9f + f * 0.06f, r, kUp, 7.2f, 1.8f, "BUNNYS", bone, 0.1f);
			neon(b, o + kUp * -3.7f + f * 0.06f, r, kUp, 7.0f, 1.2f, "DEAL 1 99", bone);
			neon(b, o + kUp * -5.4f + f * 0.06f, r, kUp, 7.0f, 1.2f, "FRIES 59", bone);
			neon(b, o + kUp * -7.1f + f * 0.06f, r, kUp, 7.0f, 1.2f, "SHAKE 89", bone);
		}
	}
	teamBand(b, rim, 11.6f, 2.0f, 1.2f);
	coils(b, ringOf(grown(porch, -1.4f), 22.8f), 3.2f);
	coils(b, ringOf(grown(kitchen, -1.4f), 22.8f), 3.2f);
	sandbags(b, { 31.6f, 1.6f, 0.0f }, { 31.6f, 15.6f, 0.0f });
	sandbags(b, { 14.0f, 28.4f, 0.0f }, { -19.0f, 28.4f, 0.0f });
	sandbags(b, { -32.0f, 0.0f, 0.0f }, { -32.0f, 9.0f, 0.0f });
	nailed(b, left, { { 4.8f, 9.9f }, { 12.8f, 9.9f }, { 20.8f, 9.9f }, { 28.8f, 9.9f } }, 6.4f, 5.6f, 13u);
	nailed(b, { entrance.at(0.0f, 0.0f, 0.5f), kOnFront, 22.0f }, { { 13.0f, 6.0f } }, 9.0f, 8.0f);
	flagOfTheirs(b, { 23.9f, 15.6f, 22.4f });
}

// A pump: a case with a window for the figures, its hose in a loop. Faces both ways along x.
void pump(Builder &b, float x, float y, float z, Tint body, Tint face, float h = 12.4f, float w = 4.4f, float d = 3.0f)
{
	b.tint = body;
	b.box(x - d * 0.5f, x + d * 0.5f, y - w * 0.5f, y + w * 0.5f, z, z + h, 0.3f);
	for (float s : { -1.0f, 1.0f })
	{
		const V3 r = s > 0.0f ? kOnFront : kOnBack, o = { x + s * d * 0.5f, y, z };
		b.tint = face;
		b.plaque(o + kUp * (h * 0.34f), r, kUp, w * 0.8f, h * 0.5f, 0.12f);
		b.tint = kBlack;
		b.plaque(o + kUp * (h * 0.76f), r, kUp, w * 0.8f, h * 0.22f, 0.12f);
		b.tint = { 0.70f, 0.72f, 0.66f, 0.3f };
		b.plaque(o + kUp * (h * 0.80f) + V3{ s * 0.12f, 0.0f, 0.0f }, r, kUp, w * 0.62f, h * 0.05f, 0.05f);
		b.plaque(o + kUp * (h * 0.72f) + V3{ s * 0.12f, 0.0f, 0.0f }, r, kUp, w * 0.62f, h * 0.05f, 0.05f);
		lit(b, o + kUp * (h * 0.76f) + V3{ s * 0.14f, 0.0f, 0.0f }, r, kUp, w * 0.7f, h * 0.18f);
		b.tint = kBlack;
		const float e = y + s * (w * 0.5f + 0.4f), m = x + s * d * 0.2f;
		b.box(m - 0.4f, m + 0.4f, e - 0.35f, e + 0.35f, z + h * 0.5f, z + h * 0.68f);
		pipe(b, { { m, e, z + h * 0.52f }, { m + s * 0.5f, e + s * 0.5f, z + h * 0.2f }, { m + s * 1.0f, e + s * 0.2f, z + h * 0.16f }, { m + s * 1.0f, e - s * 0.2f, z + h * 0.9f } }, 0.16f, 5);
	}
}
void litterBin(Builder &b, V3 at, Tint paint, float r = 1.9f, float h = 5.6f)
{
	b.tint = paint;
	b.turned(at, at + kUp * h, { { 0.0f, r * 0.92f }, { 0.3f, r * 0.96f }, { 0.31f, r * 1.05f }, { 0.36f, r * 1.05f }, { 0.37f, r * 0.96f }, { 0.94f, r }, { 0.95f, r * 1.1f }, { 1.0f, r * 1.1f }, { 1.0f, r * 0.8f }, { 0.7f, r * 0.78f } }, 10, false);
	b.tint = kBore;
	b.turned(at + kUp * (h * 0.6f), at + kUp * (h * 0.8f), { { 0.0f, r * 0.82f }, { 1.0f, r * 0.82f } }, 10);
}
// A filling station at a highway: a red roof on posts over the pumps and the kiosk, its pole sign on an island by the road.
void highwayFuel(Builder &b)
{
	begin(b);
	b.gives(24.0f, -24.0f, 18.0f);
	b.gives(-34.0f, -14.0f, 15.0f);
	b.gives(48.0f, 40.0f, 9.0f);
	const Tint red = { 0.66f, 0.14f, 0.165f, 0.45f, 0.0f, Painted }, navy = { 0.12f, 0.115f, 0.30f, 0.45f, 0.0f, Plaster }, white = { 0.72f, 0.735f, 0.70f, 0.6f, 0.0f, Plaster }, felt = { 0.42f, 0.355f, 0.25f, 0.95f, 0.0f, Deck }, sunny = { 0.88f, 0.74f, 0.30f, 0.5f, 0.0f, Plaster };
	const Line roof = rect(-50.6f, 42.0f, -44.0f, -4.2f);
	b.tint = shade(white, 0.8f);
	b.face(Ring{ { 42.0f, -44.0f, 21.9f }, { -50.6f, -44.0f, 21.9f }, { -50.6f, -4.2f, 21.9f }, { 42.0f, -4.2f, 21.9f } });
	walled(b, roof, 21.8f, 27.6f, red, felt, red, 1.0f, 2.8f);
	b.tint = navy;
	b.loft({ flat(roof, 23.4f), flat(grown(roof, 0.35f), 23.5f), flat(grown(roof, 0.35f), 25.5f), flat(roof, 25.6f) }, false, false);
	b.tint = { 0.82f, 0.80f, 0.74f, 0.5f, 0.0f, Plaster };
	b.loft({ flat(roof, 23.0f), flat(grown(roof, 0.45f), 23.05f), flat(grown(roof, 0.45f), 23.4f), flat(roof, 23.45f) }, false, false);
	shining(b, { 1.0f, 0.36f, 0.32f }, [&] { b.loft({ flat(grown(roof, 0.5f), 23.0f), flat(grown(roof, 0.55f), 23.05f), flat(grown(roof, 0.55f), 23.4f), flat(grown(roof, 0.5f), 23.45f) }, false, false); });
	auto sun = [&](V3 at, V3 right, float r) {
		Line disc;
		for (int i = 0; i < 24; ++i)
		{
			const float a = 0.2617994f * static_cast<float>(i), k = (i & 1) ? r : r * 1.32f;
			disc.push_back({ k * std::cos(a), k * std::sin(a) });
		}
		b.tint = sunny;
		b.plaque(at, right, kUp, disc, 0.2f);
		const V3 out = unit(cross(right, kUp));
		shining(b, { 1.0f, 0.85f, 0.42f }, [&] { Ring q; for (P2 p : around(0.0f, 0.0f, r * 0.96f, 12)) q.push_back(at + out * 0.26f + unit(right) * p.x + kUp * p.y); ++b.shape; b.face(q); });
	};
	sun({ 42.3f, -9.4f, 24.6f }, kOnFront, 1.9f);
	sun({ -50.9f, -38.8f, 24.6f }, kOnBack, 1.9f);
	sun({ 34.0f, -3.9f, 24.6f }, kOnLeft, 1.9f);
	for (int s = 0; s < 2; ++s)
		neon(b, s ? V3{ -4.0f, -44.45f, 24.55f } : V3{ 14.0f, -3.75f, 24.55f }, s ? kFore : kOnLeft, kUp, 26.0f, 1.7f, "SUNDOWN FUEL", { 0.90f, 0.87f, 0.78f, 0.5f }, 0.1f);
	for (float x : { 5.0f, -30.0f }) // seams of the roof
	{
		b.tint = shade(felt, 0.6f);
		b.box(x - 0.25f, x + 0.25f, -41.0f, -7.2f, 26.4f, 26.9f);
	}
	hatch(b, 3.0f, -13.0f, 26.6f, 5.0f, 3.0f, shade(felt, 1.3f));
	hatch(b, 3.0f, -17.4f, 26.6f, 5.0f, 3.0f, shade(felt, 1.3f));
	airUnit(b, -38.2f, -22.4f, -28.2f, -14.4f, 26.6f, 11.2f, kFore);
	// The kiosk.
	const float kx0 = -47.8f, kx1 = -19.6f, ky0 = -41.0f, ky1 = -7.2f;
	const Line kiosk = rect(kx0, kx1, ky0, ky1);
	b.tint = white;
	b.loft({ flat(kiosk, 0.0f), flat(kiosk, 21.9f) }, false, false);
	b.tint = red;
	b.loft({ flat(grown(kiosk, 0.5f), -0.3f), flat(grown(kiosk, 0.5f), 7.6f), flat(kiosk, 7.9f) }, false, false);
	b.tint = navy;
	b.loft({ flat(grown(kiosk, 0.5f), 4.6f), flat(grown(kiosk, 0.7f), 4.7f), flat(grown(kiosk, 0.7f), 6.4f), flat(grown(kiosk, 0.5f), 6.5f) }, false, false);
	const WallSide front = sideOf(Front, kx0, kx1, ky0, ky1), left = sideOf(Left, kx0, kx1, ky0, ky1), back = sideOf(Back, kx0, kx1, ky0, ky1), right = sideOf(Right, kx0, kx1, ky0, ky1);
	const Tint cool = { 0.35f, 0.45f, 0.45f, 0.08f }, alu = { 0.55f, 0.57f, 0.56f, 0.4f, 0.4f, Smooth };
	const V3 bright = { 0.95f, 1.0f, 0.92f };
	shop(b, left, 1.4f, 21.0f, 8.0f, 20.4f, 4, -1, alu, bright, cool);
	shop(b, right, 7.4f, 26.6f, 8.0f, 20.4f, 4, -1, alu, bright, cool);
	shop(b, front, 1.6f, 11.6f, 8.0f, 20.4f, 2, -1, alu, bright, cool);
	shop(b, front, 13.4f, 20.4f, 0.4f, 20.0f, 1, 0, alu, bright, cool);
	shop(b, front, 22.2f, 32.2f, 8.0f, 20.4f, 2, -1, alu, bright, cool);
	b.tint = alu;
	b.plaque(back.at(12.0f, 8.0f), kOnBack, kUp, 7.4f, 16.6f, 0.9f, 0.1f);
	b.tint = shade(alu, 0.75f);
	b.plaque(back.at(12.0f, 7.8f, 0.9f), kOnBack, kUp, 6.0f, 15.0f, 0.2f, 0.08f);
	b.tint = kBore;
	b.plaque(back.at(12.0f, 11.4f, 1.1f), kOnBack, kUp, 2.2f, 2.6f, 0.06f);
	lit(b, back.at(12.0f, 11.4f, 1.18f), kOnBack, kUp, 2.0f, 2.4f);
	b.tint = kGrille;
	b.louvre(back.at(26.0f, 16.0f), kOnBack, kUp, 6.0f, 3.4f, 5, 0.25f);
	// The pumps on their two islands.
	for (float x : { 27.6f, 1.6f })
	{
		const Line isle = { { x - 2.8f, -42.0f }, { x - 1.4f, -43.4f }, { x + 1.4f, -43.4f }, { x + 2.8f, -42.0f }, { x + 2.8f, -7.0f }, { x + 1.4f, -5.6f }, { x - 1.4f, -5.6f }, { x - 2.8f, -7.0f } };
		b.tint = red;
		b.plate(isle, -0.3f, 2.0f, 0.2f);
		b.tint = kPaleSlab;
		stripe(b, x - 1.8f, x + 1.8f, -34.0f, -15.0f, 2.05f);
		for (float y : { -31.4f, -18.0f })
		{
			b.tint = white;
			b.box(x - 1.1f, x + 1.1f, y - 1.3f, y + 1.3f, 1.8f, 22.0f, 0.15f);
			b.tint = red;
			b.box(x - 1.2f, x + 1.2f, y - 1.4f, y + 1.4f, 10.0f, 11.2f);
		}
		pump(b, x, -38.6f, 1.9f, { 0.70f, 0.71f, 0.72f, 0.4f, 0.0f, Plaster }, { 0.10f, 0.11f, 0.34f, 0.4f, 0.0f, Plaster });
		pump(b, x, -10.4f, 1.9f, { 0.70f, 0.71f, 0.72f, 0.4f, 0.0f, Plaster }, { 0.10f, 0.11f, 0.34f, 0.4f, 0.0f, Plaster });
		litterBin(b, { x, -24.6f, 1.9f }, { 0.55f, 0.44f, 0.12f, 0.55f, 0.0f, Painted });
		shining(b, { 1.0f, 0.97f, 0.88f }, [&] { sheet(b, { x, -24.0f, 21.8f }, kOnFront, kFore, 26.0f, 2.4f); });
	}
	// The island by the road with its sign.
	b.tint = red;
	b.box(-21.2f, 49.4f, 36.0f, 42.6f, -0.3f, 2.2f, 0.25f);
	b.tint = { 0.40f, 0.42f, 0.22f, 0.95f, 0.0f, Earth };
	stripe(b, -11.0f, 43.0f, 37.4f, 41.2f, 2.26f);
	shrubs(b, rect(20.0f, 42.0f, 37.6f, 41.0f), 2.1f, 3.0f, 3.0f);
	litterBin(b, { -16.4f, 39.3f, 2.1f }, { 0.55f, 0.44f, 0.12f, 0.55f, 0.0f, Painted }, 2.2f, 7.0f);
	b.tint = kWhiteTin;
	for (float y : { 37.6f, 41.4f })
		b.turned({ 48.0f, y, 2.0f }, { 48.0f, y, 33.0f }, { { 0.0f, 0.75f }, { 1.0f, 0.65f } }, 8);
	b.tint = { 0.20f, 0.23f, 0.20f, 0.5f, 0.0f, Plaster };
	b.box(48.5f, 50.6f, 35.3f, 43.7f, 12.0f, 37.8f, 0.3f);
	const V3 o = { 50.6f, 39.5f, 0.0f };
	lantern(b, o + kUp * 34.0f, kOnFront, kUp, 7.4f, 6.4f, navy, { 0.24f, 0.24f, 0.72f });
	sun(o + kUp * 34.0f, kOnFront, 1.9f);
	lantern(b, o + kUp * 21.6f, kOnFront, kUp, 7.4f, 17.8f, { 0.56f, 0.085f, 0.10f, 0.4f }, { 0.85f, 0.16f, 0.17f });
	const Tint bone = { 0.93f, 0.90f, 0.82f, 0.5f };
	neon(b, o + kUp * 28.0f + kFore * 0.06f, kOnFront, kUp, 6.8f, 2.8f, "GAS", bone, 0.09f);
	const char *const price[4] = { "REG 1 12", "MID 1 19", "SUP 1 28", "DSL 1 05" };
	for (int i = 0; i < 4; ++i)
		neon(b, o + kUp * (24.2f - 3.0f * static_cast<float>(i)) + kFore * 0.06f, kOnFront, kUp, 6.8f, 1.5f, price[i], bone, 0.1f);
	b.tint = navy;
	b.plaque({ 48.5f, 39.5f, 24.9f }, kOnBack, kUp, 7.4f, 24.0f, 0.1f);
	neon(b, { 48.38f, 39.5f, 30.0f }, kOnBack, kUp, 6.6f, 2.6f, "GAS", bone, 0.09f);

	teamBand(b, roof, 25.6f, 2.0f, 1.2f);
	coils(b, ringOf(grown(roof, -1.6f), 27.4f), 3.4f);
	sandbags(b, { 12.0f, 46.0f, 0.0f }, { -20.0f, 46.0f, 0.0f });
	sandbags(b, { -54.0f, -38.0f, 0.0f }, { -54.0f, -24.0f, 0.0f });
	sandbags(b, { -18.0f, -4.2f, 0.0f }, { -46.0f, -4.2f, 0.0f });
	nailed(b, left, { { 11.0f, 14.4f } }, 18.0f, 9.0f);
	nailed(b, front, { { 6.6f, 14.4f }, { 27.2f, 14.4f } }, 9.0f, 9.0f);
	nailed(b, right, { { 17.0f, 14.4f } }, 18.0f, 9.0f);
	flagOfTheirs(b, { 2.8f, -14.2f, 28.3f });
}

// An old filling station: yellow plaster off its bricks, a workshop, a canopy on two chrome posts.
void oldFuel(Builder &b)
{
	begin(b);
	b.gives(22.0f, 16.0f, 14.0f);
	b.gives(-20.0f, 4.0f, 13.0f);
	b.gives(2.0f, -24.0f, 9.0f);
	const Tint plaster = { 0.72f, 0.63f, 0.42f, 0.92f, 0.0f, Plaster, 0.42f, 0.30f, 0.22f, 1.5f }, cope = { 0.74f, 0.71f, 0.58f, 0.88f, 0.0f, Concrete }, moss = { 0.265f, 0.28f, 0.215f, 0.95f, 0.0f, Earth }, chrome = { 0.62f, 0.62f, 0.64f, 0.2f, 0.9f }, dirty = { 0.36f, 0.33f, 0.30f, 0.93f, 0.0f, Concrete };
	const Line workshop = rect(8.6f, 30.4f, -2.0f, 29.6f), store = rect(-30.6f, 8.6f, -1.2f, 28.2f);
	auto building = [&](const Line &p, float z) {
		b.tint = plaster;
		b.loft({ flat(p, -0.2f), flat(p, z - 1.4f) }, false, false);
		b.tint = shade(plaster, 0.62f);
		b.tint.blotch = 0.0f;
		b.loft({ flat(grown(p, 0.45f), -0.3f), flat(grown(p, 0.45f), 1.6f), flat(p, 2.0f) }, false, false);
		b.tint = shade(cope, 0.55f);
		b.loft({ flat(p, z - 2.2f), flat(grown(p, 0.9f), z - 1.7f), flat(grown(p, 0.9f), z - 1.4f) }, false, false);
		walled(b, grown(p, 1.2f), z - 1.7f, z, cope, moss, cope, 0.9f, 2.6f);
	};
	building(workshop, 17.6f);
	building(store, 19.0f);
	const WallSide left = sideOf(Left, -30.6f, 8.6f, -1.2f, 28.2f), right = sideOf(Right, -30.6f, 8.6f, -1.2f, 28.2f), wLeft = sideOf(Left, 8.6f, 30.4f, -2.0f, 29.6f), wRight = sideOf(Right, 8.6f, 30.4f, -2.0f, 29.6f), wFront = sideOf(Front, 8.6f, 30.4f, -2.0f, 29.6f), back = sideOf(Back, -30.6f, 8.6f, -1.2f, 28.2f);
	const Tint chalk = { 0.68f, 0.69f, 0.68f, 0.6f, 0.0f, Plaster }, dark = { 0.13f, 0.16f, 0.19f, 0.08f };
	const V3 pale = { 1.0f, 0.93f, 0.72f };
	for (int i = 0; i < 2; ++i) // both sides of the store: a glass door, a window with a poster in it, enamel plates
	{
		const WallSide &s = i ? right : left;
		const float dir = i ? -1.0f : 1.0f, m = i ? s.width : 0.0f;
		auto a = [&](float x) { return m + dir * x; };
		shop(b, s, a(20.4f) - 4.6f, a(20.4f) + 4.6f, 5.8f, 13.6f, 2, -1, chalk, pale, dark);
		b.tint = { 0.62f, 0.68f, 0.72f, 0.6f, 0.0f, Plaster };
		b.plaque(s.at(a(20.8f), 9.8f, 0.62f), s.right, kUp, 4.4f, 4.8f, 0.05f);
		b.tint = { 0.20f, 0.32f, 0.46f, 0.6f, 0.0f, Plaster };
		lettering(b, s.at(a(20.8f), 10.6f, 0.7f), s.right, kUp, 4.0f, 1.6f, "SALE");
		b.tint = chalk;
		b.plaque(s.at(a(32.0f), 7.2f), s.right, kUp, 8.4f, 14.0f, 0.4f);
		b.tint = dark;
		sheet(b, s.at(a(32.0f), 9.6f, 0.44f), s.right, kUp, 5.6f, 7.4f);
		sheet(b, s.at(a(32.0f), 3.3f, 0.44f), s.right, kUp, 5.6f, 3.6f);
		lit(b, s.at(a(32.0f), 9.6f, 0.46f), s.right, kUp, 5.4f, 7.2f);
		b.tint = chrome;
		b.plaque(s.at(a(32.0f) + 2.4f, 6.2f, 0.42f), s.right, kUp, 0.35f, 2.6f, 0.5f);
		const Tint plates[4] = { { 0.70f, 0.67f, 0.60f, 0.5f, 0.0f, Plaster }, { 0.55f, 0.12f, 0.09f, 0.5f, 0.0f, Plaster }, { 0.72f, 0.52f, 0.10f, 0.5f, 0.0f, Plaster }, { 0.16f, 0.22f, 0.42f, 0.5f, 0.0f, Plaster } };
		const P2 spots[6] = { { 5.0f, 9.6f }, { 10.6f, 11.4f }, { 12.4f, 8.6f }, { 5.2f, 5.2f }, { 9.4f, 6.0f }, { 14.0f, 12.4f } };
		const P2 sizes[6] = { { 3.4f, 4.0f }, { 1.8f, 4.6f }, { 1.8f, 2.4f }, { 2.6f, 2.2f }, { 2.6f, 2.4f }, { 1.2f, 1.2f } };
		const int which[6] = { 0, 0, 0, 2, 2, 1 };
		for (int k = 0; k < 6; ++k)
		{
			b.tint = plates[which[k]];
			b.plaque(s.at(a(spots[k].x), spots[k].y), s.right, kUp, sizes[k].x, sizes[k].y, 0.25f, 0.06f);
		}
		b.tint = plates[1];
		glyph(b, s.at(a(5.0f), 9.8f, 0.27f), s.right, kUp, 2.8f, 'O');
		b.tint = kScaffold;
		glyph(b, s.at(a(5.2f), 5.2f, 0.27f), s.right, kUp, 1.7f, 'Z');
		glyph(b, s.at(a(9.4f), 6.0f, 0.27f), s.right, kUp, 1.8f, 'C');
	}
	const Tint wine = { 0.36f, 0.095f, 0.11f, 0.8f }, wineDark = { 0.30f, 0.075f, 0.09f, 0.8f };
	canopy(b, left, 26.6f, 37.4f, sloping(16.6f, 3.4f, 3.2f, 0.1f), 6, wine, wineDark);
	board(b, right.at(7.4f, 15.6f), kFore, kUp, { 7.6f, 1.6f, { 0.14f, 0.18f, 0.36f, 0.5f, 0.0f, Plaster }, kWhiteTin, { 0.84f, 0.83f, 0.78f, 0.5f }, "HZBT", Lantern, 0.4f });
	garageDoor(b, wRight, 11.4f, 13.0f, 13.0f, { 0.60f, 0.605f, 0.60f, 0.55f, 0.0f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f }, 3);
	b.tint = shade(cope, 0.8f);
	b.plaque(wRight.at(11.4f, 13.8f), kFore, kUp, 15.0f, 1.4f, 0.8f, 0.1f);
	b.tint = { 0.56f, 0.12f, 0.09f, 0.5f, 0.0f, Plaster };
	b.plaque(wRight.at(2.4f, 10.0f), kFore, kUp, 2.8f, 2.0f, 0.25f);
	b.tint = { 0.92f, 0.88f, 0.76f, 0.5f };
	lettering(b, wRight.at(2.4f, 10.0f, 0.28f), kFore, kUp, 2.6f, 1.1f, "OIL", 0.11f);
	bareBricks(b, wFront, { { 7.0f, 7.4f }, { 24.0f, 4.0f } });
	bareBricks(b, wLeft, { { 12.0f, 10.4f } });
	bareBricks(b, back, { { 8.0f, 9.0f }, { 22.0f, 4.4f } });
	glaze(b, back, { { 14.6f, 12.4f } }, { 5.0f, 2.4f, 2, 0, chalk, dark, 0.5f });
	for (int k = 0; k < 3; ++k) // tyres against the workshop
	{
		b.tint = kRubber;
		const V3 c = { 14.0f + 4.4f * static_cast<float>(k), 31.4f, k == 1 ? 0.9f : 2.2f };
		if (k == 1)
			for (float z : { 0.0f, 1.5f })
				b.turned(c + kUp * (z - 0.7f), c + kUp * (z + 0.7f), { { 0.0f, 1.2f }, { 0.0f, 2.0f }, { 0.3f, 2.2f }, { 0.7f, 2.2f }, { 1.0f, 2.0f }, { 1.0f, 1.2f }, { 0.0f, 1.2f } }, 12, false);
		else
			b.turned(c - kLeft * 0.7f, c + kLeft * 0.7f, { { 0.0f, 1.2f }, { 0.0f, 2.0f }, { 0.3f, 2.2f }, { 0.7f, 2.2f }, { 1.0f, 2.0f }, { 1.0f, 1.2f }, { 0.0f, 1.2f } }, 12, false);
	}
	// The machine on the roof with its duct.
	fans(b, { 4.8f, 8.4f, 18.0f }, kLeft, 2, 6.4f, 4.6f, { 0.34f, 0.34f, 0.345f, 0.5f, 0.2f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f });
	duct(b, { -1.6f, 14.8f, 18.0f }, { -10.8f, 14.8f, 18.0f }, 3.8f, 3.2f, { 0.42f, 0.43f, 0.45f, 0.4f, 0.4f, Sheet });
	gooseneck(b, { -22.0f, 22.0f, 18.0f }, kFore);
	hatch(b, 20.0f, 8.0f, 16.8f, 5.0f, 4.0f, kGreyCase);
	// The canopy and its pumps.
	b.tint = dirty;
	b.box(-17.0f, 8.6f, -5.4f, -1.0f, -0.2f, 1.0f, 0.12f);
	b.box(-13.6f, 13.8f, -26.0f, -18.6f, -0.2f, 1.4f, 0.2f);
	const Line lid = rect(-14.4f, 14.6f, -31.2f, -13.4f);
	b.tint = shade(cope, 0.7f);
	b.face(Ring{ { 14.6f, -31.2f, 15.4f }, { -14.4f, -31.2f, 15.4f }, { -14.4f, -13.4f, 15.4f }, { 14.6f, -13.4f, 15.4f } });
	walled(b, lid, 15.3f, 17.4f, cope, moss, cope, 0.7f, 1.6f);
	b.tint = chrome;
	for (float x : { -11.4f, 11.6f })
		for (float k : { -0.9f, 0.9f })
			b.turned({ x + k, -22.3f, 1.2f }, { x + k, -22.3f, 15.6f }, { { 0.0f, 0.95f }, { 0.04f, 0.95f }, { 0.05f, 0.7f }, { 1.0f, 0.7f } }, 8);
	const Tint rusty = { 0.68f, 0.50f, 0.14f, 0.6f, 0.0f, Painted, 0.0f, 0.0f, 0.0f, 0.0f, 0.65f };
	for (float x : { -4.4f, 4.6f })
		pump(b, x, -22.3f, 1.3f, rusty, shade(rusty, 0.8f), 11.6f, 4.8f, 4.0f);
	shining(b, pale, [&] { sheet(b, { 0.0f, -22.3f, 15.3f }, kOnFront, kFore, 3.0f, 18.0f); });
	drum(b, { -28.4f, -4.0f, 0.0f }, { 0.16f, 0.26f, 0.38f, 0.6f, 0.0f, Painted });

	teamBand(b, grown(workshop, 0.4f), 14.6f, 2.0f, 1.4f);
	teamBand(b, grown(store, 0.4f), 16.0f, 2.0f, 1.4f);
	teamBand(b, lid, 15.0f, 1.8f, 1.0f);
	coils(b, ringOf(store, 18.8f), 3.2f);
	coils(b, { { 32.2f, -2.0f, 0.2f }, { 32.2f, 28.0f, 0.2f } }, 3.2f);
	coils(b, { { -32.4f, -2.0f, 0.2f }, { -32.4f, 27.0f, 0.2f } }, 3.2f);
	sandbags(b, { -30.0f, 31.0f, 0.0f }, { 0.0f, 31.0f, 0.0f });
	sandbags(b, { -30.0f, -4.6f, 0.0f }, { -19.0f, -4.6f, 0.0f });
	sandbags(b, { 27.0f, 0.0f, 17.4f }, { 27.0f, 27.0f, 17.4f }, 2);
	sandbags(b, { -28.0f, 1.0f, 18.8f }, { -28.0f, 26.0f, 18.8f }, 2);
	nailed(b, left, { { 20.4f, 9.8f }, { 32.0f, 7.0f } }, 7.4f, 8.0f);
	nailed(b, right, { { 18.8f, 9.8f } }, 8.0f, 7.6f);
	flagOfTheirs(b, { 3.9f, 7.5f, 17.8f });
}

// ---- The drive-in cinema ----

const Tint kSeaGreen = { 0.225f, 0.345f, 0.31f, 0.55f, 0.0f, Painted, 0.0f, 0.0f, 0.0f, 0.0f, 0.35f }, kSunYellow = { 0.72f, 0.54f, 0.17f, 0.55f, 0.0f, Painted, 0.0f, 0.0f, 0.0f, 0.0f, 0.2f }, kCoral = { 0.66f, 0.18f, 0.145f, 0.5f, 0.0f, Painted, 0.0f, 0.0f, 0.0f, 0.0f, 0.2f }, kChrome = { 0.66f, 0.66f, 0.68f, 0.16f, 0.9f }, kLetterBoard = { 0.76f, 0.72f, 0.64f, 0.6f, 0.0f, Plaster };
const V3 kBoardLight = { 1.0f, 0.93f, 0.76f };

// A plan with round ends or round corners.
Line rounded(float x0, float x1, float y0, float y1, float r, int steps = 4)
{
	Line l;
	Builder::arc(l, x1 - r, y0 + r, r, -90.0f, 0.0f, steps);
	Builder::arc(l, x1 - r, y1 - r, r, 0.0f, 90.0f, steps);
	Builder::arc(l, x0 + r, y1 - r, r, 90.0f, 180.0f, steps);
	Builder::arc(l, x0 + r, y0 + r, r, 180.0f, 270.0f, steps);
	return l;
}
// The way in: a booth for the tickets under a long yellow roof with round ends, the programme on top.
void driveInGate(Builder &b)
{
	begin(b);
	b.gives(17.0f, 3.0f, 9.0f);
	b.gives(-16.0f, -3.0f, 8.0f);
	const Line roof = rounded(-27.4f, 27.4f, -7.7f, 7.7f, 7.6f, 6);
	b.tint = kSunYellow;
	b.loft({ flat(grown(roof, -0.9f), 16.6f), flat(roof, 17.0f) }, true, false);
	b.loft({ flat(roof, 18.4f), flat(grown(roof, -0.3f), 18.9f) }, false, true);
	b.tint = kChrome;
	b.loft({ flat(roof, 17.0f), flat(grown(roof, 0.05f), 17.3f), flat(grown(roof, -0.2f), 17.7f), flat(grown(roof, 0.05f), 18.1f), flat(roof, 18.4f) }, false, false);
	shining(b, { 1.0f, 0.72f, 0.30f }, [&] { b.loft({ flat(grown(roof, 0.0f), 17.45f), flat(grown(roof, 0.06f), 17.5f), flat(grown(roof, 0.06f), 17.9f), flat(grown(roof, 0.0f), 17.95f) }, false, false); });
	// The programme, read from both sides.
	b.tint = kScaffold;
	b.box(-24.9f, 24.9f, -1.2f, 1.2f, 18.7f, 19.8f);
	b.tint = kChrome;
	b.box(-25.2f, 25.2f, -1.3f, 1.3f, 19.6f, 27.1f, 0.3f);
	for (float s : { 1.0f, -1.0f })
	{
		const V3 r = s > 0.0f ? kOnLeft : kFore, o = { 0.0f, s * 1.3f, 23.3f }, f = { 0.0f, s * 0.07f, 0.0f };
		lantern(b, o, r, kUp, 48.8f, 6.3f, kLetterBoard, kBoardLight);
		b.tint = shade(kLetterBoard, 0.6f);
		repeat(b, { 0.0f, 0.0f, 3.0f }, 2);
		b.plaque(o - kUp * 2.9f, r, kUp, 48.4f, 0.22f, 0.12f);
		b.use(kLetterBoard);
		b.tint = { 0.23f, 0.10f, 0.06f, 0.7f };
		lettering(b, o + kUp * 1.4f + f * 1.8f, r, kUp, 41.0f, 2.1f, "TONIGHT 2 BIG MOVIES", 0.1f);
		lettering(b, o - kUp * 1.5f + f * 1.8f, r, kUp, 44.0f, 2.1f, "THE SAUCERS OF SECTOR 9", 0.1f);
	}
	// The islands, painted red, legs in a V.
	b.tint = kCoral;
	for (float s : { -1.0f, 1.0f })
	{
		const float x = s * 21.8f;
		b.plate({ { x - 2.6f, -8.8f }, { x - 1.4f, -10.4f }, { x + 1.4f, -10.4f }, { x + 2.6f, -8.8f }, { x + 2.6f, 8.8f }, { x + 1.4f, 10.4f }, { x - 1.4f, 10.4f }, { x - 2.6f, 8.8f } }, -0.3f, 2.2f, 0.25f);
	}
	b.plate({ { -5.6f, -7.0f }, { -4.0f, -9.0f }, { 4.0f, -9.0f }, { 5.6f, -7.0f }, { 5.6f, 7.0f }, { 4.0f, 9.0f }, { -4.0f, 9.0f }, { -5.6f, 7.0f } }, -0.3f, 2.4f, 0.25f);
	b.tint = kSeaGreen;
	for (float s : { -1.0f, 1.0f })
		for (float k : { -1.0f, 1.0f })
			b.turned({ s * 21.8f, k * 0.9f, 2.0f }, { s * 21.8f, k * 4.8f, 17.0f }, { { 0.0f, 0.95f }, { 0.04f, 0.95f }, { 0.05f, 0.75f }, { 1.0f, 0.75f } }, 8);
	// The booth.
	b.box(-3.8f, 3.8f, -6.0f, 6.0f, 2.2f, 16.8f, 0.2f);
	b.tint = shade(kSeaGreen, 1.25f);
	b.plaque({ 0.0f, 6.0f, 9.0f }, kOnLeft, kUp, 5.6f, 12.4f, 0.3f, 0.1f);
	b.tint = kBluePane;
	sheet(b, { 0.0f, 6.34f, 11.0f }, kOnLeft, kUp, 3.6f, 5.4f);
	lit(b, { 0.0f, 6.36f, 11.0f }, kOnLeft, kUp, 3.4f, 5.2f);
	b.tint = kSteel;
	b.plaque({ -2.0f, 6.3f, 7.0f }, kOnLeft, kUp, 0.4f, 1.6f, 0.3f);
	for (float s : { -1.0f, 1.0f })
	{
		const V3 r = s > 0.0f ? kOnFront : kOnBack, o = { s * 3.8f, 0.0f, 0.0f };
		b.tint = kChrome;
		b.plaque(o + kUp * 12.2f, r, kUp, 9.6f, 6.4f, 0.3f, 0.1f);
		b.tint = kBluePane;
		repeat(b, { 0.0f, 4.6f, 0.0f }, 2);
		sheet(b, o + V3{ s * 0.33f, -2.3f, 12.2f }, r, kUp, 4.0f, 5.4f);
		lit(b, o + V3{ s * 0.35f, -2.3f, 12.2f }, r, kUp, 3.9f, 5.2f);
		b.use(kWhiteTin);
		b.box(s > 0.0f ? 3.6f : -5.6f, s > 0.0f ? 5.6f : -3.6f, -5.0f, 5.0f, 8.2f, 9.0f, 0.15f);
		neon(b, o + V3{ s * 0.04f, 0.0f, 5.4f }, r, kUp, 9.0f, 2.0f, "TICKETS", { 0.86f, 0.68f, 0.28f, 0.5f }, 0.1f);
	}
	shining(b, kBoardLight, [&] { b.stamps = { { b.part }, { b.part, { -24.0f, 0.0f, 0.0f } } }; sheet(b, { 12.0f, 0.0f, 16.5f }, kOnFront, kFore, 7.0f, 14.0f); });
	b.use(kChrome);

	teamBand(b, roof, 16.8f, 1.8f, 1.6f);
	coils(b, { { -20.0f, 5.0f, 18.8f }, { 20.0f, 5.0f, 18.8f } }, 3.2f);
	coils(b, { { -20.0f, -5.0f, 18.8f }, { 20.0f, -5.0f, 18.8f } }, 3.2f);
	sandbags(b, { -19.0f, -12.6f, 0.0f }, { -4.0f, -12.6f, 0.0f });
	sandbags(b, { 4.0f, -12.6f, 0.0f }, { 18.0f, -12.6f, 0.0f });
	flagOfTheirs(b, { 2.7f, -3.4f, 17.4f });
}
// The screen: a slab broader above, a frame behind it, four green ribs that reach over the top.
void driveInScreen(Builder &b)
{
	begin(b);
	b.gives(46.0f, 0.0f, 26.0f);
	b.gives(-38.0f, 0.0f, 22.0f);
	const Tint boards = { 0.52f, 0.485f, 0.42f, 0.9f, 0.0f, Wall }, frame = { 0.44f, 0.405f, 0.365f, 0.85f, 0.0f, Plaster, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
	b.tint = { 0.50f, 0.47f, 0.41f, 0.9f, 0.0f, Concrete };
	b.box(-75.6f, 75.6f, -12.4f, 8.4f, -0.2f, 4.4f);
	b.tint = kSunYellow;
	b.box(-75.8f, 75.8f, -12.6f, 8.6f, 4.4f, 9.2f);
	b.tint = kCoral;
	b.box(-75.8f, 75.8f, -12.6f, 8.6f, 9.2f, 15.4f);
	b.tint = boards;
	b.beam({ { -13.0f, 15.0f }, { 6.0f, 15.0f }, { 11.0f, 85.4f }, { -15.4f, 85.4f } }, -77.8f, 77.8f);
	b.tint = frame; // the frame round the back, deep
	b.beam({ { 10.0f, 79.6f }, { 15.4f, 79.6f }, { 16.0f, 86.2f }, { -16.0f, 86.2f }, { -15.6f, 84.0f } }, -79.0f, 79.0f, 0.2f);
	for (float s : { -1.0f, 1.0f })
		b.beam({ { -13.2f, 14.6f }, { 10.0f, 14.6f }, { 15.4f, 80.0f }, { -15.7f, 85.0f } }, s > 0.0f ? 73.0f : -79.0f, s > 0.0f ? 79.0f : -73.0f, 0.2f);
	b.tint = { 0.56f, 0.52f, 0.44f, 0.88f, 0.0f, Wall };
	b.box(-75.0f, 75.0f, -5.4f, 5.4f, 86.0f, 96.4f, 0.2f);
	b.tint = kSeaGreen;
	for (float x : { -44.6f, -17.2f, 14.2f, 41.6f })
	{
		b.beam({ { -11.4f, -0.2f }, { 14.6f, -0.2f }, { 18.2f, 88.0f }, { 14.6f, 103.0f }, { -10.8f, 103.0f }, { -11.4f, 100.0f } }, x - 4.8f, x + 4.8f, 0.3f);
		b.tint = shade(kSeaGreen, 0.8f);
		b.box(x - 5.2f, x + 5.2f, -11.2f, 15.0f, 102.6f, 103.8f, 0.2f);
		b.tint = kSeaGreen;
	}
	b.tint = kIron; // braces between the ribs
	for (float x : { -39.8f, -12.4f, 19.0f })
	{
		const float to = x + (x < -30.0f ? 17.8f : x < 0.0f ? 21.8f : 17.8f);
		bar(b, { x, 13.2f, 24.0f }, { to, 15.0f, 70.0f }, 0.45f);
		bar(b, { to, 13.2f, 24.0f }, { x, 15.0f, 70.0f }, 0.45f);
	}
	// The screen itself, in sheets, leaning a little towards the cars.
	const V3 foot = { 0.0f, -12.9f, 18.6f }, head = { 0.0f, -15.5f, 83.6f }, up = unit(head - foot), out = unit(cross(kFore, up)), mid = (foot + head) * 0.5f;
	b.tint = kChrome;
	b.plaque(mid, kFore, up, 152.0f, 66.0f, 0.5f, 0.2f);
	b.tint = { 0.66f, 0.66f, 0.71f, 0.7f, 0.0f, Smooth };
	b.stamps.clear();
	for (int i = 0; i < 6; ++i)
		for (int k = 0; k < 3; ++k)
			b.stamps.push_back({ b.part, kFore * (24.9f * static_cast<float>(i)) + up * (21.2f * static_cast<float>(k)) });
	b.plaque(mid + out * 0.5f - kFore * 62.25f - up * 21.2f, kFore, up, 24.8f, 21.1f, 0.14f);
	b.use(kSteel);
	ladder(b, { 60.0f, 9.0f, 4.0f }, { 60.0f, 13.4f, 79.0f }, kOnLeft, 3.2f);
	for (float x : { -58.0f, 28.0f, 60.0f }) // lamps along the top that shine down on it
	{
		b.tint = kScaffold;
		bar(b, { x, -14.0f, 86.0f }, { x, -18.6f + 2.0f, 88.4f }, 0.3f);
		b.box(x - 2.2f, x + 2.2f, -16.7f, -15.2f, 87.6f, 89.4f, 0.2f);
		shining(b, { 1.0f, 0.95f, 0.82f }, [&] { sheet(b, { x, -16.0f, 87.5f }, kOnFront, kFore, 1.3f, 4.0f); });
	}
}
// Its name on two posts at the road.
void driveInSign(Builder &b)
{
	begin(b);
	b.tint = kSeaGreen;
	for (float s : { -1.0f, 1.0f })
		b.turned({ s * 26.0f, 0.0f, -0.3f }, { s * 26.0f, 0.0f, 24.0f }, { { 0.0f, 2.1f }, { 0.05f, 2.1f }, { 0.07f, 1.5f }, { 1.0f, 1.5f } }, 10);
	const Tint bands[4] = { kSunYellow, { 0.70f, 0.36f, 0.14f, 0.5f, 0.0f, Painted, 0.0f, 0.0f, 0.0f, 0.0f, 0.2f }, { 0.68f, 0.26f, 0.15f, 0.5f, 0.0f, Painted, 0.0f, 0.0f, 0.0f, 0.0f, 0.2f }, kCoral };
	const float z[5] = { 22.2f, 28.4f, 33.4f, 38.4f, 44.2f };
	for (float s : { -1.0f, 1.0f }) // sleeves round them, from yellow to red
		for (int i = 0; i < 4; ++i)
		{
			b.tint = bands[i];
			Line half;
			Builder::arc(half, 24.8f, 0.0f, 3.1f, -90.0f, 90.0f, 8);
			half.push_back({ 23.6f, 3.1f });
			half.push_back({ 23.6f, -3.1f });
			if (s < 0.0f)
			{
				for (P2 &p : half)
					p.x = -p.x;
				std::reverse(half.begin(), half.end());
			}
			b.plate(half, z[i], z[i + 1], i == 3 ? 0.4f : 0.0f);
		}
	auto shape = [](float g) {
		Line l = { { -24.0f + g, 23.4f + g }, { 24.0f - g, 23.4f + g } };
		Builder::arc(l, 18.4f, 41.4f, 5.6f - g, 0.0f, 90.0f, 5);
		Builder::arc(l, -18.4f, 41.4f, 5.6f - g, 90.0f, 180.0f, 5);
		return l;
	};
	b.tint = kChrome;
	b.slab(shape(0.0f), -1.5f, 1.5f, 0.35f);
	const Tint sea = { 0.115f, 0.23f, 0.22f, 0.5f, 0.0f, Plaster };
	for (float s : { 1.0f, -1.0f })
	{
		const V3 r = s > 0.0f ? kOnLeft : kFore, f = { 0.0f, s * 0.07f, 0.0f }, o = { 0.0f, s * 1.5f, 0.0f };
		b.tint = sea;
		b.plaque(o, r, kUp, shape(0.8f), 0.14f);
		const V3 p = o + f * 2.2f;
		lantern(b, p + kUp * 30.4f, r, kUp, 45.6f, 10.4f, kLetterBoard, kBoardLight);
		const Tint bone = { 0.90f, 0.86f, 0.74f, 0.5f };
		neon(b, p + kUp * 41.4f, r, kUp, 42.0f, 6.2f, "STARLITE", { 0.93f, 0.90f, 0.80f, 0.4f }, 0.085f);
		neon(b, p + kUp * 37.0f, r, kUp, 22.0f, 1.7f, "DRIVE-IN", { 0.94f, 0.66f, 0.24f, 0.4f }, 0.11f);
		b.tint = { 0.56f, 0.08f, 0.07f, 0.6f };
		lettering(b, p + kUp * 33.2f + f * 1.8f, r, kUp, 42.0f, 2.2f, "NOW ROBOT RODEO", 0.1f);
		lettering(b, p + kUp * 30.1f + f * 1.8f, r, kUp, 42.0f, 2.2f, "AND MOON SHERIFF", 0.1f);
		lettering(b, p + kUp * 27.0f + f * 1.8f, r, kUp, 34.0f, 2.2f, "CARLOAD 5 99", 0.1f);
		b.tint = bone;
		for (float x : { -17.0f, 17.0f })
			b.starOn(p + V3{ x, 0.0f, 37.0f }, r, kUp, 1.5f, 0.1f);
	}
	b.stamps.clear(); // bulbs along its rim
	for (int i = 0; i < 13; ++i)
		b.stamps.push_back({ b.part, { 2.9f * static_cast<float>(i), 0.0f, 0.0f } });
	b.tint = { 0.92f, 0.82f, 0.52f, 0.2f };
	b.turned({ -17.4f, 0.0f, 46.8f }, { -17.4f, 0.0f, 47.6f }, { { 0.0f, 0.5f }, { 0.6f, 0.45f }, { 1.0f, 0.15f } }, 6);
	shining(b, { 1.0f, 0.88f, 0.52f }, [&] { b.turned({ -17.4f, 0.0f, 46.9f }, { -17.4f, 0.0f, 47.7f }, { { 0.0f, 0.55f }, { 0.6f, 0.5f }, { 1.0f, 0.15f } }, 6); });
	b.use(kSeaGreen);
}
// A post with two loudspeakers that hang in the windows of cars.
void driveInSpeaker(Builder &b)
{
	begin(b);
	b.tint = { 0.45f, 0.43f, 0.40f, 0.9f, 0.0f, Concrete };
	b.turned({ 0.0f, 0.0f, -0.1f }, { 0.0f, 0.0f, 0.7f }, { { 0.0f, 0.95f }, { 0.7f, 0.85f }, { 1.0f, 0.5f } }, 8);
	const Tint bands[4] = { kSunYellow, { 0.72f, 0.42f, 0.15f, 0.5f, 0.0f, Plaster }, { 0.70f, 0.28f, 0.15f, 0.5f, 0.0f, Plaster }, kCoral };
	for (int i = 0; i < 4; ++i)
	{
		b.tint = bands[i];
		b.box(-0.45f, 0.45f, -0.45f, 0.45f, 0.5f + 2.2f * static_cast<float>(i), 2.72f + 2.2f * static_cast<float>(i));
	}
	const Tint grey = { 0.50f, 0.49f, 0.45f, 0.45f, 0.3f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f };
	b.tint = grey;
	b.box(-0.9f, 0.9f, -0.5f, 0.5f, 9.2f, 10.4f, 0.1f);
	for (float s : { -1.0f, 1.0f })
	{
		b.tint = grey;
		b.box(s > 0.0f ? 0.62f : -1.6f, s > 0.0f ? 1.6f : -0.62f, -0.7f, 0.7f, 8.3f, 11.1f, 0.14f);
		const V3 r = s > 0.0f ? kOnFront : kOnBack, o = { s * 1.6f, 0.0f, 9.9f };
		b.tint = kBore;
		Line disc;
		for (P2 p : around(0.0f, 0.0f, 0.52f, 10))
			disc.push_back(p);
		b.plaque(o, r, kUp, disc, 0.05f);
		b.tint = kChrome;
		for (float k : { -0.28f, 0.0f, 0.28f })
			b.plaque(o + kUp * k, r, kUp, 0.9f, 0.09f, 0.1f);
		b.tint = kBlack;
		b.plaque(o - kUp * 1.0f, r, kUp, 0.3f, 0.3f, 0.16f);
		pipe(b, { { s * 1.1f, 0.0f, 8.4f }, { s * 1.4f, 0.1f, 7.0f }, { s * 0.9f, 0.1f, 6.2f }, { s * 0.4f, 0.1f, 7.4f } }, 0.09f, 5);
	}
	shining(b, { 1.0f, 0.55f, 0.2f }, [&] { sheet(b, { 0.0f, 0.0f, 10.43f }, kOnFront, kFore, 0.4f, 0.4f); });
}
// A band of windows without wares: panes, posts, a rail, lamps behind some.
void windowBand(Builder &b, const WallSide &s, float a0, float a1, float z0, float z1, int panes, Tint frame, Tint glass)
{
	const float w = (a1 - a0) / static_cast<float>(panes), m = (z0 + z1) * 0.5f, h = z1 - z0;
	b.tint = frame;
	b.plaque(s.at((a0 + a1) * 0.5f, m), s.right, kUp, a1 - a0 + 0.8f, h + 0.8f, 0.3f);
	for (int t = 0; t < 2; ++t)
	{
		b.tint = shade(glass, t ? 1.0f : 1.8f);
		b.stamps.clear();
		for (int i = t; i < panes; i += 2)
			b.stamps.push_back({ b.part, s.right * (w * static_cast<float>(i - t)) });
		sheet(b, s.at(a0 + w * (static_cast<float>(t) + 0.5f), m, 0.34f), s.right, kUp, w - 0.5f, h);
		lit(b, s.at(a0 + w * (static_cast<float>(t) + 0.5f), m, 0.36f), s.right, kUp, w - 0.6f, h * 0.96f);
	}
	b.tint = kChrome;
	repeat(b, s.right * w, panes + 1);
	b.plaque(s.at(a0, m, 0.3f), s.right, kUp, 0.4f, h, 0.3f);
	b.use(frame);
	b.plaque(s.at((a0 + a1) * 0.5f, z0 + h * 0.72f, 0.3f), s.right, kUp, a1 - a0, 0.35f, 0.2f);
}
// The snack bar: long and low under a red brim, a stepped tower with a cross of bulbs and a sign that turns.
void driveInSnacks(Builder &b)
{
	begin(b);
	b.gives(-36.0f, 10.0f, 20.0f);
	b.gives(48.0f, 14.0f, 18.0f);
	b.gives(10.0f, 24.0f, 14.0f);
	const float x0 = -60.4f, x1 = 60.4f, y0 = -30.6f, y1 = 30.6f;
	const Line plan = rect(x0, x1, y0, y1), brim = rounded(-65.3f, 65.3f, -35.6f, 35.6f, 6.0f, 4), upper = rect(-60.6f, 60.6f, -31.0f, 31.0f);
	const Tint teal = { 0.20f, 0.27f, 0.25f, 0.55f, 0.0f, Painted, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f }, roof = { 0.52f, 0.45f, 0.345f, 0.95f, 0.0f, Deck };
	b.tint = kScaffold;
	b.loft({ flat(plan, 0.0f), flat(plan, 16.6f) }, false, false);
	b.tint = kSunYellow;
	b.loft({ flat(grown(plan, 0.9f), -0.3f), flat(grown(plan, 0.9f), 4.8f) }, false, false);
	b.tint = kChrome;
	b.loft({ flat(grown(plan, 1.3f), 4.7f), flat(grown(plan, 1.3f), 5.8f), flat(grown(plan, 0.2f), 6.0f) }, false, false);
	b.tint = kCoral;
	b.loft({ flat(plan, 15.6f), flat(grown(brim, -0.6f), 16.2f), flat(brim, 16.5f), flat(brim, 17.4f), flat(grown(brim, -0.4f), 17.6f) }, false, true);
	b.tint = kChrome;
	b.loft({ flat(grown(brim, 0.25f), 16.6f), flat(grown(brim, 0.25f), 17.2f) }, false, false);
	shining(b, { 1.0f, 0.34f, 0.26f }, [&] { b.loft({ flat(grown(brim, 0.32f), 16.7f), flat(grown(brim, 0.32f), 17.1f) }, false, false); });
	b.tint = kChrome;
	b.loft({ flat(upper, 17.4f), flat(upper, 19.4f), flat(grown(upper, 0.4f), 19.5f), flat(grown(upper, 0.4f), 20.3f) }, false, false);
	walled(b, upper, 20.2f, 21.6f, teal, roof, teal, 1.5f, 4.0f);
	b.tint = shade(roof, 0.8f);
	stripe(b, -56.0f, 56.0f, -0.4f, 0.4f, 20.18f);
	const WallSide left = sideOf(Left, x0, x1, y0, y1), front = sideOf(Front, x0, x1, y0, y1), back = sideOf(Back, x0, x1, y0, y1), right = sideOf(Right, x0, x1, y0, y1);
	const Tint frame = { 0.115f, 0.125f, 0.115f, 0.5f, 0.2f, Smooth }, pane = { 0.12f, 0.16f, 0.155f, 0.06f };
	for (int i = 0; i < 5; ++i)
		windowBand(b, left, 1.4f + 23.7f * static_cast<float>(i), 1.4f + 23.7f * static_cast<float>(i) + 23.0f, 6.2f, 15.2f, 5, frame, pane);
	for (float a : { 36.9f, 84.3f }) // the doors, down through the base
	{
		b.tint = kChrome;
		b.plaque(left.at(a, 8.0f), kOnLeft, kUp, 9.0f, 15.2f, 1.7f, 0.15f);
		b.tint = shade(pane, 1.6f);
		for (float k : { -2.1f, 2.1f })
		{
			sheet(b, left.at(a + k, 8.4f, 1.74f), kOnLeft, kUp, 3.5f, 12.6f);
			lit(b, left.at(a + k, 8.4f, 1.76f), kOnLeft, kUp, 3.4f, 12.4f);
		}
		b.tint = kSunYellow;
		b.box(left.at(a, 0.0f).x - 6.0f, left.at(a, 0.0f).x + 6.0f, 30.0f, 34.6f, -0.3f, 0.6f, 0.15f);
	}
	windowBand(b, front, 1.4f, 30.0f, 6.2f, 15.2f, 6, frame, pane);
	windowBand(b, front, 31.2f, 59.8f, 6.2f, 15.2f, 6, frame, pane);
	windowBand(b, back, 1.4f, 30.0f, 6.2f, 15.2f, 6, frame, pane);
	windowBand(b, back, 31.2f, 59.8f, 6.2f, 15.2f, 6, frame, pane);
	windowBand(b, right, 1.4f, 33.0f, 6.2f, 15.2f, 6, frame, pane);
	windowBand(b, right, 34.4f, 66.0f, 6.2f, 15.2f, 6, frame, pane);
	windowBand(b, right, 90.0f, 119.4f, 6.2f, 15.2f, 6, frame, pane);
	for (int s = 0; s < 2; ++s)
		neon(b, s ? V3{ -20.0f, -31.4f, 18.6f } : V3{ 0.0f, 31.4f, 18.6f }, s ? kFore : kOnLeft, kUp, 62.0f, 2.2f, "HOT DOGS COLD SODA POP CORN", { 0.94f, 0.80f, 0.40f, 0.4f }, 0.12f);
	// The tower: two steps, each under a yellow slab.
	const float tx = 18.2f, ty = -20.4f;
	auto step = [&](float half, float z0, float z1, float out) {
		b.tint = teal;
		const Line p = rect(tx - half, tx + half, ty - half, ty + half);
		b.loft({ flat(p, z0), flat(p, z1) }, false, false);
		b.tint = kSunYellow;
		b.loft({ flat(p, z1 - 0.1f), flat(grown(p, out), z1), flat(grown(p, out), z1 + 0.5f) }, false, false);
		b.tint = kChrome;
		b.loft({ flat(grown(p, out), z1 + 0.4f), flat(grown(p, out + 0.2f), z1 + 0.6f), flat(grown(p, out + 0.2f), z1 + 1.4f), flat(grown(p, out), z1 + 1.6f) }, false, false);
		b.tint = kSunYellow;
		b.loft({ flat(grown(p, out), z1 + 1.5f), flat(grown(p, out), z1 + 2.0f), flat(grown(p, out - 0.4f), z1 + 2.2f) }, false, true);
	};
	step(9.6f, 17.4f, 27.8f, 1.5f);
	step(7.9f, 29.4f, 35.6f, 1.2f);
	b.tint = teal; // it goes down to the ground behind, with a door
	b.box(tx - 9.6f, tx + 9.6f, -33.4f, -29.0f, -0.3f, 24.0f);
	const WallSide rear = { { tx - 9.6f, -33.4f, 0.0f }, kFore, 19.2f };
	door(b, rear.at(9.6f, 0.0f), kFore, 5.6f, 11.6f, { 0.30f, 0.09f, 0.075f, 0.5f, 0.0f, Smooth });
	const Tint rose = { 0.64f, 0.47f, 0.42f, 0.6f, 0.0f, Painted };
	b.tint = rose;
	const float wide = 5.3f, thin = 1.45f, z0 = 37.6f, z1 = 68.6f;
	b.plate({ { tx + thin, ty - wide }, { tx + thin, ty - thin }, { tx + wide, ty - thin }, { tx + wide, ty + thin }, { tx + thin, ty + thin }, { tx + thin, ty + wide }, { tx - thin, ty + wide }, { tx - thin, ty + thin }, { tx - wide, ty + thin }, { tx - wide, ty - thin }, { tx - thin, ty - thin }, { tx - thin, ty - wide } }, z0, z1);
	b.tint = kScaffold;
	b.box(tx - thin - 0.3f, tx + thin + 0.3f, ty - wide - 0.3f, ty + wide + 0.3f, z1 - 0.2f, z1 + 1.0f, 0.15f);
	b.box(tx - wide - 0.3f, tx + wide + 0.3f, ty - thin - 0.3f, ty + thin + 0.3f, z1 - 0.2f, z1 + 1.02f, 0.15f);
	b.turned({ tx, ty, z1 + 0.6f }, { tx, ty, 72.0f }, { { 0.0f, 0.7f }, { 1.0f, 0.7f } }, 8);
	b.tint = { 0.50f, 0.20f, 0.17f, 0.6f, 0.0f, Plaster }; // dark squares between the bulbs
	for (float k : { -3.4f, 3.4f })
	{
		repeat(b, { 0.0f, 0.0f, 3.0f }, 10);
		b.plaque({ tx + k, ty + thin, 40.0f }, kOnLeft, kUp, 1.5f, 1.3f, 0.1f);
		b.plaque({ tx + k, ty - thin, 40.0f }, kFore, kUp, 1.5f, 1.3f, 0.1f);
		b.plaque({ tx + thin, ty + k, 40.0f }, kOnFront, kUp, 1.5f, 1.3f, 0.1f);
		b.plaque({ tx - thin, ty + k, 40.0f }, kOnBack, kUp, 1.5f, 1.3f, 0.1f);
	}
	// Bulbs up its four edges: two sets that the game lights in turn.
	for (int set = 0; set < 2; ++set)
	{
		const Aside aside(b);
		if (b.wear == Whole || b.polys)
			b.on(set ? "B_LIGHT04" : "B_LIGHT03", set ? "B_LIGHT04" : "B_LIGHT03", set ? "B_LIGHT04" : "B_LIGHT03");
		const float z = 40.6f + (set ? 3.4f : 0.0f);
		const V3 o = { tx + wide, ty, z };
		b.stamps.clear();
		for (int i = 0; i < 4; ++i)
			for (P2 p : { P2{ 0.0f, 0.0f }, P2{ -2.0f * wide - 0.7f, 0.0f }, P2{ -wide, wide + 0.1f }, P2{ -wide, -wide - 0.1f } })
				b.stamps.push_back({ b.part, { p.x, p.y, 6.8f * static_cast<float>(i) } });
		b.tint = { 0.66f, 0.82f, 0.92f, 0.1f };
		b.turned(o + kFore * -0.1f, o + kFore * 0.8f, { { 0.0f, 0.75f }, { 0.5f, 0.75f }, { 1.0f, 0.3f } }, 6);
	}
	shining(b, { 0.62f, 0.86f, 1.0f }, [&] {
		b.stamps.clear();
		for (int i = 0; i < 8; ++i)
			for (P2 p : { P2{ 0.0f, 0.0f }, P2{ -2.0f * wide - 0.7f, 0.0f }, P2{ -wide, wide + 0.1f }, P2{ -wide, -wide - 0.1f } })
				b.stamps.push_back({ b.part, { p.x, p.y, 3.4f * static_cast<float>(i) } });
		b.turned(V3{ tx + wide - 0.2f, ty, 40.6f }, V3{ tx + wide + 0.9f, ty, 40.6f }, { { 0.0f, 0.85f }, { 0.5f, 0.85f }, { 1.0f, 0.35f } }, 6);
	});
	b.use(kChrome);
	{ // the sign on top, that turns
		const Aside aside(b);
		if (b.wear == Whole || b.polys)
			b.on("TOP", "TOP");
		auto shape = [](float g) { return Line{ { -7.9f + g, 73.4f + g * 0.3f }, { -1.6f, 70.8f + g }, { 1.6f, 70.8f + g }, { 7.9f - g, 73.4f + g * 0.3f }, { 7.9f - g, 77.2f - g * 0.3f }, { 1.6f, 79.8f - g }, { -1.6f, 79.8f - g }, { -7.9f + g, 77.2f - g * 0.3f } }; };
		b.tint = kChrome;
		const V3 o = { tx, ty, 0.0f };
		b.plaque(o + kLeft * 2.0f - kUp * 0.0f, kOnLeft, kUp, shape(0.0f), 0.2f);
		b.plaque(o - kLeft * 2.0f, kFore, kUp, shape(0.0f), 0.2f);
		Line side = shape(0.0f);
		b.tint = kScaffold;
		b.slab([&] { Line l; for (P2 p : side) l.push_back({ tx + p.x, p.y }); return l; }(), ty - 2.0f, ty + 2.0f, 0.2f);
		for (float s : { 1.0f, -1.0f })
		{
			const V3 r = s > 0.0f ? kOnLeft : kFore, f = o + V3{ 0.0f, s * 2.2f, 0.0f };
			b.tint = { 0.06f, 0.42f, 0.56f, 0.4f, 0.0f, Plaster };
			b.plaque(f, r, kUp, shape(0.7f), 0.12f);
			shining(b, { 0.16f, 0.62f, 0.85f }, [&] { Ring q; for (P2 p : shape(0.9f)) q.push_back(f + V3{ 0.0f, s * 0.15f, 0.0f } + r * p.x + kUp * p.y); ++b.shape; b.face(q); });
			b.tint = { 0.90f, 0.78f, 0.16f, 0.4f, 0.0f, Plaster };
			b.starOn(f + V3{ 0.0f, s * 0.16f, 75.4f }, r, kUp, 2.6f, 0.12f);
			b.starOn(f + r * -4.4f + V3{ 0.0f, s * 0.16f, 74.6f }, r, kUp, 1.4f, 0.12f);
			b.starOn(f + r * 4.4f + V3{ 0.0f, s * 0.16f, 76.0f }, r, kUp, 1.4f, 0.12f);
		}
	}
	// On the roof.
	fans(b, { -46.0f, 6.0f, 20.1f }, kFore, 3, 6.0f, 4.4f, kGreyCase);
	vent(b, 40.0f, 14.0f, 20.1f, 6.0f, 6.0f);
	vent(b, 40.0f, 2.0f, 20.1f, 6.0f, 6.0f);
	hatch(b, -10.0f, -14.0f, 20.1f, 6.0f, 5.0f, kGreyCase);
	gooseneck(b, { 6.0f, 18.0f, 20.0f }, kFore);
	gooseneck(b, { -24.0f, -20.0f, 20.0f }, kAft);

	teamBand(b, grown(brim, 0.3f), 16.4f, 1.8f, 1.6f);
	coils(b, { { -58.0f, 28.0f, 21.4f }, { 58.0f, 28.0f, 21.4f }, { 58.0f, -18.0f, 21.4f } }, 3.6f);
	coils(b, { { 2.0f, -28.0f, 21.4f }, { -58.0f, -28.0f, 21.4f }, { -58.0f, 22.0f, 21.4f } }, 3.6f);
	sandbags(b, { 2.0f, -38.0f, 0.0f }, { 35.0f, -38.0f, 0.0f });
	sandbags(b, { 42.0f, -8.0f, 20.1f }, { 42.0f, -26.0f, 20.1f });
	nailed(b, left, { { 12.9f, 10.6f }, { 60.3f, 10.6f }, { 107.7f, 10.6f } }, 20.0f, 7.0f);
	nailed(b, front, { { 15.7f, 10.6f }, { 45.5f, 10.6f } }, 24.0f, 7.0f);
	flagOfTheirs(b, { 56.4f, -27.1f, 21.4f });
}

// ---- Offices ----

// A slab of offices in ribbons of concrete and glass, one corner rounded off.
void ribbonOffices(Builder &b)
{
	begin(b);
	b.gives(18.0f, 8.0f, 20.0f);
	b.gives(-16.0f, -4.0f, 18.0f);
	const Tint sandy = { 0.66f, 0.615f, 0.52f, 0.88f, 0.0f, Concrete }, moss = { 0.235f, 0.255f, 0.215f, 0.95f, 0.0f, Earth }, glass = { 0.27f, 0.335f, 0.43f, 0.07f };
	const Line plan = { { -20.0f, -17.4f }, { 28.8f, -17.4f }, { 28.8f, 18.6f }, { -27.2f, 18.6f }, { -27.2f, -10.6f }, { -25.6f, -14.6f }, { -23.6f, -16.4f } }, out = grown(plan, 0.8f), core = grown(plan, -0.4f);
	b.tint = glass;
	b.loft({ flat(core, 6.0f), flat(core, 77.0f) }, false, false);
	const float pitch = 8.8f;
	b.tint = sandy;
	b.loft({ flat(out, -0.3f), flat(out, 7.0f), flat(grown(plan, -0.6f), 7.3f) }, false, false);
	repeat(b, { 0.0f, 0.0f, pitch }, 7);
	b.loft({ flat(core, 11.6f), flat(out, 11.9f), flat(out, 15.8f), flat(core, 16.2f) }, false, false);
	b.use(sandy);
	walled(b, out, 73.4f, 78.0f, sandy, moss, sandy, 1.4f, 1.6f);
	b.tint = shade(sandy, 0.8f);
	b.face([&] { Ring r = flat(out, 73.4f); std::reverse(r.begin(), r.end()); return r; }());
	const WallSide side[4] = { { { 28.4f, -17.0f, 0.0f }, kOnFront, 35.2f }, { { 28.4f, 18.2f, 0.0f }, kOnLeft, 55.2f }, { { -26.8f, 18.2f, 0.0f }, kOnBack, 28.8f }, { { -20.0f, -17.0f, 0.0f }, kFore, 48.4f } };
	const std::vector<float> floors = [&] { std::vector<float> f; for (int i = 0; i < 8; ++i) f.push_back(9.5f + pitch * static_cast<float>(i)); return f; }();
	const Tint tones[3] = { { 0.38f, 0.48f, 0.58f, 0.07f }, { 0.20f, 0.205f, 0.31f, 0.07f }, { 0.43f, 0.49f, 0.51f, 0.08f } };
	for (int i = 0; i < 4; ++i) // panes in several tones, posts between them
	{
		const WallSide &s = side[i];
		const int n = static_cast<int>(s.width / 5.5f);
		const float w = s.width / static_cast<float>(n);
		std::vector<float> across;
		for (int k = 0; k < n; ++k)
			across.push_back(w * (static_cast<float>(k) + 0.5f));
		const Spots all = grid(across, floors);
		Spots kind[3], light;
		for (size_t k = 0; k < all.size(); ++k)
		{
			const size_t h = (k * 7u + k / static_cast<size_t>(n) * 3u + static_cast<size_t>(i) * 5u) % 11u;
			if (h < 7u)
				kind[h % 3u].push_back(all[k]);
			if (h % 5u < 2u)
				light.push_back(all[k]);
		}
		for (int t = 0; t < 3; ++t)
		{
			put(b, s, kind[t]);
			b.tint = tones[t];
			sheet(b, s.at(kind[t][0].x, kind[t][0].y, 0.04f), s.right, kUp, w - 0.2f, 4.6f);
		}
		put(b, s, light);
		lit(b, s.at(light[0].x, light[0].y, 0.04f), s.right, kUp, w - 0.4f, 4.4f);
		Spots posts;
		for (float z : floors)
			for (int k = 0; k <= n; ++k)
				posts.push_back({ w * static_cast<float>(k), z });
		b.tint = shade(sandy, 1.2f);
		b.tint.kind = Plaster;
		put(b, s, posts);
		b.plaque(s.at(posts[0].x, posts[0].y), s.right, kUp, 0.4f, 4.7f, 0.25f);
		if (i == 2) // solid piers at the back
		{
			b.tint = sandy;
			const Spots piers = grid({ 7.6f, 26.4f }, floors);
			put(b, s, piers);
			b.plaque(s.at(piers[0].x, piers[0].y), s.right, kUp, 4.6f, 4.8f, 0.9f);
		}
		b.stamps.clear(); // joints of the ribbons
		b.tint = shade(sandy, 0.55f);
		b.tint.kind = Plaster;
		const int joints = std::max(static_cast<int>(s.width / 13.0f), 1);
		for (int f = 0; f < 7; ++f)
			for (int k = 1; k <= joints; ++k)
				b.stamps.push_back({ b.part, s.right * (s.width * static_cast<float>(k - 1) / static_cast<float>(joints)) + kUp * (pitch * static_cast<float>(f)) });
		b.plaque(s.at(s.width * 0.5f / static_cast<float>(joints), 13.85f, 1.2f), s.right, kUp, 0.25f, 3.8f, 0.05f);
		b.use(sandy);
	}
	// The way in, at the front.
	shop(b, { side[1].at(0.0f, 0.0f, 1.2f), kOnLeft, 55.2f }, 20.0f, 35.2f, 0.4f, 6.4f, 4, 1, kScaffold, { 1.0f, 0.92f, 0.72f });
	b.tint = kScaffold;
	b.box(-7.6f, 9.4f, 19.0f, 23.6f, 6.6f, 7.4f, 0.15f);
	// The roof: two houses for machines, a copper rooflight, coolers with their ducts.
	auto house = [&](float x0, float x1, float y0, float y1, float h) {
		walled(b, rect(x0, x1, y0, y1), 76.4f, 76.6f + h, shade(sandy, 0.92f), moss, sandy, 0.6f, 0.9f);
		vent(b, (x0 + x1) * 0.5f, (y0 + y1) * 0.5f, 76.0f + h, (x1 - x0) * (x1 - x0 > y1 - y0 ? 0.42f : 0.36f), (y1 - y0) * (x1 - x0 > y1 - y0 ? 0.36f : 0.42f));
	};
	house(12.0f, 20.4f, -8.8f, 12.6f, 8.0f);
	house(-22.0f, -2.4f, -11.6f, -2.0f, 7.4f);
	const Tint copper = { 0.40f, 0.245f, 0.165f, 0.5f, 0.2f, Sheet };
	b.tint = kBrownRoof;
	b.box(-22.6f, 3.2f, 5.6f, 14.8f, 76.4f, 77.4f, 0.2f);
	b.tint = copper;
	b.beam({ { 5.9f, 77.3f }, { 14.5f, 77.3f }, { 10.2f, 80.4f } }, -22.2f, 2.8f);
	repeat(b, { 3.1f, 0.0f, 0.0f }, 9);
	b.tint = shade(copper, 0.7f);
	b.beam({ { 5.7f, 77.3f }, { 6.1f, 77.2f }, { 10.2f, 80.3f }, { 14.3f, 77.2f }, { 14.7f, 77.3f }, { 10.2f, 80.8f } }, -22.4f, -22.0f);
	b.use(copper);
	const Tint pale = { 0.36f, 0.42f, 0.49f, 0.5f, 0.2f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.35f };
	fans(b, { 9.0f, 2.0f, 76.5f }, kLeft, 2, 4.2f, 4.4f, pale);
	duct(b, { 6.4f, 1.4f, 76.6f }, { 6.4f, -4.6f, 76.6f }, 3.2f, 3.0f, pale);
	fans(b, { -4.0f, 0.4f, 76.5f }, kAft, 2, 4.2f, 4.4f, pale);
	duct(b, { -13.0f, 2.4f, 76.6f }, { -17.6f, 2.4f, 76.6f }, 3.0f, 2.8f, pale);
	vent(b, 24.2f, 11.0f, 76.6f, 4.8f, 6.4f);
	vent(b, 5.0f, -12.0f, 76.6f, 5.4f, 5.2f);
	aerial(b, { 16.0f, -6.0f, 84.0f }, 5.0f);

	teamBand(b, out, 75.0f, 2.2f, 1.6f);
	coils(b, { { 28.8f, -21.0f, 0.2f }, { -18.0f, -21.0f, 0.2f } }, 3.6f);
	coils(b, { { 28.8f, 21.8f, 0.2f }, { 12.0f, 21.8f, 0.2f } }, 3.6f);
	coils(b, { { -10.0f, 21.8f, 0.2f }, { -27.0f, 21.8f, 0.2f } }, 3.6f);
	sandbags(b, { 34.4f, -14.0f, 0.0f }, { 34.4f, 16.0f, 0.0f });
	sandbags(b, { -32.4f, -8.0f, 0.0f }, { -32.4f, 16.0f, 0.0f });
	for (int i = 0; i < 4; ++i)
		nailed(b, side[i], grid({ side[i].width * 0.2f, side[i].width * 0.52f, side[i].width * 0.83f }, { floors[0], floors[2], floors[5] }), 6.0f, 5.0f, i & 1 ? 0xb5u : 0x15au);
	flagOfTheirs(b, { -1.6f, -0.5f, 77.4f });
}
// A square tower with rows of concrete sunshades between four pillars, on a base with shops.
void shadedTower(Builder &b)
{
	begin(b);
	b.gives(16.0f, 16.0f, 18.0f);
	b.gives(-18.0f, -12.0f, 17.0f);
	const Tint pale = { 0.62f, 0.615f, 0.585f, 0.88f, 0.0f, Concrete }, stain = { 0.655f, 0.645f, 0.60f, 0.85f, 0.0f, Concrete }, felt = { 0.335f, 0.305f, 0.24f, 0.95f, 0.0f, Earth }, moss = { 0.27f, 0.265f, 0.20f, 0.95f, 0.0f, Deck }, glass = { 0.21f, 0.255f, 0.35f, 0.07f };
	const Line base = rect(-29.7f, 30.1f, -29.6f, 29.9f), body = rect(-24.2f, 25.2f, -24.6f, 24.4f), crown = rect(-29.6f, 30.0f, -29.5f, 29.8f);
	b.tint = pale;
	walled(b, base, -0.3f, 12.0f, pale, moss, pale, 0.5f, 1.4f);
	b.tint = glass;
	b.loft({ flat(body, 11.0f), flat(body, 78.0f) }, false, false);
	b.tint = pale;
	for (float x : { -26.6f, 27.4f }) // pillars at the corners
		for (float y : { -27.2f, 26.8f })
			b.box(x - (x > 0.0f ? 5.0f : 0.0f), x + (x > 0.0f ? 0.0f : 5.0f), y - (y > 0.0f ? 5.0f : 0.0f), y + (y > 0.0f ? 0.0f : 5.0f), 11.4f, 78.0f, 0.2f);
	const float pitch = 7.0f;
	for (int i = 0; i < 4; ++i)
	{
		const WallSide s = sideOf(static_cast<Facing>(i), -24.2f, 25.2f, -24.6f, 24.4f);
		const float w = s.width, m = w * 0.5f;
		const std::vector<float> across = { m - 19.0f, m - 11.6f, m - 3.8f, m + 3.8f, m + 11.6f, m + 19.0f };
		std::vector<float> floors;
		for (int k = 0; k < 9; ++k)
			floors.push_back(17.0f + pitch * static_cast<float>(k));
		const Spots all = grid(across, floors);
		Spots kind[2], light;
		for (size_t k = 0; k < all.size(); ++k)
		{
			const size_t h = (k * 5u + k / 6u * 7u + static_cast<size_t>(i) * 3u) % 9u;
			if (h < 6u)
				kind[h & 1u].push_back(all[k]);
			if (h % 4u == 1u)
				light.push_back(all[k]);
		}
		for (int t = 0; t < 2; ++t)
		{
			put(b, s, kind[t]);
			b.tint = t ? Tint{ 0.42f, 0.48f, 0.60f, 0.07f } : Tint{ 0.24f, 0.22f, 0.25f, 0.09f };
			sheet(b, s.at(kind[t][0].x, kind[t][0].y, 0.05f), s.right, kUp, 7.0f, 5.0f);
		}
		put(b, s, light);
		lit(b, s.at(light[0].x, light[0].y, 0.07f), s.right, kUp, 6.8f, 3.8f);
		b.tint = kWhiteFrame;
		repeat(b, s.right * 7.6f, 7);
		sheet(b, s.at(m - 22.8f, 44.6f, 0.2f), s.right, kUp, 0.6f, 66.0f);
		// A shade before each floor: from the wall down and outwards.
		b.tint = stain;
		b.stamps.clear(); // (the shade is that of one in the middle)
		for (int k = 0; k < 9; ++k)
			b.stamps.push_back({ b.part, kUp * (pitch * static_cast<float>((k + 4) % 9 - 4)) });
		const float z = 12.6f + pitch * 4.0f, a = m - 22.0f, e = m + 22.0f;
		b.block({ { s.at(a, z + 2.0f, 0.4f), s.at(a, z - 0.8f, 3.1f), s.at(a, z, 3.3f) }, { s.at(e, z + 2.0f, 0.4f), s.at(e, z - 0.8f, 3.1f), s.at(e, z, 3.3f) } });
		b.use(pale);
		for (float x : { -16.4f, 0.0f, 16.4f }) // fins that hold them
			b.plaque(s.at(m + x, 45.0f), s.right, kUp, 0.8f, 68.0f, 3.0f);
		// The street: wide windows between buttresses with a round niche.
		const WallSide g = sideOf(static_cast<Facing>(i), -29.7f, 30.1f, -29.6f, 29.9f);
		shop(b, g, 9.2f, g.width * 0.5f - 0.8f, 0.8f, 8.2f, 5, i & 1 ? 4 : -1, kScaffold, { 1.0f, 0.88f, 0.60f }, { 0.27f, 0.31f, 0.35f, 0.08f });
		shop(b, g, g.width * 0.5f + 0.8f, g.width - 9.2f, 0.8f, 8.2f, 5, i & 1 ? 0 : -1, kScaffold, { 1.0f, 0.88f, 0.60f }, { 0.27f, 0.31f, 0.35f, 0.08f });
		b.tint = stain;
		b.plaque(g.at(g.width * 0.5f, 9.7f), g.right, kUp, g.width - 15.0f, 1.2f, 0.8f, 0.1f);
		for (float x : { 7.9f, g.width - 7.9f })
			b.plaque(g.at(x, 5.0f), g.right, kUp, 1.2f, 10.4f, 0.8f, 0.1f);
		b.tint = shade(pale, 0.45f);
		Line niche = { { -2.2f, -4.2f }, { 2.2f, -4.2f } };
		Builder::arc(niche, 0.0f, 2.0f, 2.2f, 0.0f, 180.0f, 6);
		put(b, g, { { 3.8f, 4.4f }, { g.width - 3.8f, 4.4f } });
		b.plaque(g.at(3.8f, 4.4f), g.right, kUp, niche, 0.1f);
		b.use(pale);
	}
	// The crown: a ribbon of glass between two of concrete.
	b.tint = pale;
	b.loft({ flat(body, 77.0f), flat(grown(crown, -0.3f), 77.2f), flat(grown(crown, -0.3f), 80.5f) }, false, false);
	b.tint = { 0.24f, 0.31f, 0.44f, 0.07f };
	b.loft({ flat(grown(crown, -0.9f), 80.4f), flat(grown(crown, -0.9f), 83.8f) }, false, false);
	walled(b, crown, 83.6f, 86.6f, pale, felt, pale, 1.2f, 1.9f);
	for (int i = 0; i < 4; ++i)
	{
		const WallSide s = sideOf(static_cast<Facing>(i), -28.7f, 29.1f, -28.6f, 28.9f);
		b.tint = kWhiteFrame;
		repeat(b, s.right * (s.width / 9.0f), 10);
		b.plaque(s.at(0.0f, 82.1f), s.right, kUp, 0.45f, 3.2f, 0.3f);
		repeat(b, s.right * (s.width / 9.0f * 3.0f), 3);
		lit(b, s.at(s.width / 9.0f * 1.5f, 82.1f, 0.05f), s.right, kUp, s.width / 9.0f * 0.92f, 3.0f);
		b.use(pale);
	}
	// On the roof.
	const Tint tan = { 0.47f, 0.37f, 0.22f, 0.6f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f };
	fans(b, { 5.6f, -9.8f, 85.4f }, kFore, 2, 5.7f, 4.6f, { 0.33f, 0.285f, 0.265f, 0.5f, 0.2f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f });
	duct(b, { -15.6f, -7.0f, 85.4f }, { -15.6f, 12.6f, 85.4f }, 4.8f, 3.6f, tan);
	airUnit(b, -13.6f, -6.8f, -4.8f, 2.2f, 85.4f, 4.8f, kAft);
	hatch(b, 14.0f, 14.0f, 85.4f, 5.0f, 5.0f, kGreyCase);
	gooseneck(b, { 0.0f, 18.0f, 85.3f }, kAft);
	mast(b, { 16.4f, -2.8f, 85.4f }, 28.6f, 0.62f);
	mast(b, { -10.0f, 10.4f, 85.4f }, 20.6f, 0.62f);
	mast(b, { -14.8f, -18.6f, 85.4f }, 22.4f, 0.62f);
	shining(b, { 1.0f, 0.18f, 0.12f }, [&] { for (V3 p : { V3{ 16.4f, -2.8f, 113.6f }, V3{ -10.0f, 10.4f, 105.6f }, V3{ -14.8f, -18.6f, 107.4f } }) b.turned(p, p + kUp * 0.9f, { { 0.0f, 0.5f }, { 1.0f, 0.4f } }, 5); });

	teamBand(b, grown(body, 2.6f), 74.6f, 2.4f, 1.6f);
	teamBand(b, base, 9.8f, 2.0f, 1.4f);
	coils(b, ringOf(grown(base, -1.4f), 11.8f), 3.4f);
	sandbags(b, { 35.0f, -17.0f, 0.0f }, { 35.0f, 16.0f, 0.0f });
	sandbags(b, { -35.0f, -17.0f, 0.0f }, { -35.0f, 16.0f, 0.0f });
	for (int i = 0; i < 4; ++i)
	{
		const WallSide s = { sideOf(static_cast<Facing>(i), -24.2f, 25.2f, -24.6f, 24.4f).at(0.0f, 0.0f, 0.2f), sideOf(static_cast<Facing>(i), -24.2f, 25.2f, -24.6f, 24.4f).right, 49.4f };
		nailed(b, s, grid({ 13.0f, 20.8f, 36.4f }, { 23.8f, 37.8f, 58.8f }), 6.8f, 3.6f, i & 1 ? 0xb5u : 0x15au);
	}
	flagOfTheirs(b, { -0.1f, -3.5f, 86.3f });
}
// Lawns round a tower, in a kerb; crossed: with a path both ways through the middle.
void lawns(Builder &b, float x0, float x1, float y0, float y1, float top, bool crossed)
{
	begin(b);
	const Tint kerb = { 0.70f, 0.69f, 0.65f, 0.88f, 0.0f, Concrete }, grass = { 0.285f, 0.345f, 0.165f, 0.95f, 0.0f, Earth }, path = { 0.66f, 0.65f, 0.61f, 0.9f, 0.0f, Ground };
	b.tint = kerb;
	b.loft({ rectAt(x0, x1, y0, y1, 0.0f), rectAt(x0, x1, y0, y1, 1.8f), rectAt(x0 + 1.4f, x1 - 1.4f, y0 + 1.4f, y1 - 1.4f, 1.8f) }, false, false);
	const float mx = (x0 + x1) * 0.5f, my = (y0 + y1) * 0.5f, w = 2.8f;
	std::vector<Line> plots;
	if (crossed)
	{
		b.tint = path;
		stripe(b, x0 + 1.4f, x1 - 1.4f, my - w, my + w, top);
		stripe(b, mx - w, mx + w, y0 + 1.4f, my - w, top);
		stripe(b, mx - w, mx + w, my + w, y1 - 1.4f, top);
		for (int i = 0; i < 4; ++i)
			plots.push_back(rect(i & 1 ? mx + w : x0 + 1.4f, i & 1 ? x1 - 1.4f : mx - w, i & 2 ? my + w : y0 + 1.4f, i & 2 ? y1 - 1.4f : my - w));
	}
	else
		plots.push_back(rect(x0 + 1.4f, x1 - 1.4f, y0 + 1.4f, y1 - 1.4f));
	for (const Line &p : plots)
	{
		b.tint = grass;
		stripe(b, p[0].x, p[1].x, p[0].y, p[2].y, 1.62f);
	}
	// Tufts and small flowers near the edges.
	auto part = [](float x) { return x - std::floor(x); };
	for (int kind = 0; kind < 3; ++kind)
	{
		V3 first = {};
		b.stamps.clear();
		for (int i = kind; i < 66; i += 3)
		{
			const float a = part(0.6180f * static_cast<float>(i) + 0.13f), c = part(0.3247f * static_cast<float>(i)) * 2.2f;
			const int edge = i / 3 % 4;
			const V3 p = edge < 2 ? V3{ x0 + 3.0f + a * (x1 - x0 - 6.0f), edge ? y0 + 2.4f + c : y1 - 2.4f - c, 1.6f } : V3{ edge == 2 ? x0 + 2.4f + c : x1 - 2.4f - c, y0 + 3.0f + a * (y1 - y0 - 6.0f), 1.6f };
			if (crossed && (std::fabs(p.x - mx) < w + 1.0f || std::fabs(p.y - my) < w + 1.0f))
				continue;
			if (b.stamps.empty())
				first = p;
			b.stamps.push_back({ b.part, p - first });
		}
		b.tint = kind == 0 ? kLeavesLight : kind == 1 ? kLeaves : Tint{ 0.78f, 0.72f, 0.42f, 0.9f, 0.0f, Plaster };
		if (kind < 2)
			b.turned(first - kUp * 0.1f, first + kUp * (0.9f + 0.3f * static_cast<float>(kind)), { { 0.0f, 0.55f }, { 0.5f, 0.75f }, { 1.0f, 0.15f } }, 5);
		else
			b.turned(first, first + kUp * 0.3f, { { 0.0f, 0.32f }, { 1.0f, 0.2f } }, 4);
	}
	b.use(grass);
}
// A television station: offices round a clad hall, dishes that turn, a lattice mast with the channel's cube on top.
void tvStation(Builder &b)
{
	begin(b);
	b.gives(20.0f, 18.0f, 15.0f);
	b.gives(-20.0f, -26.0f, 14.0f);
	b.gives(34.0f, -16.0f, 9.0f);
	const Tint white = { 0.70f, 0.69f, 0.66f, 0.85f, 0.0f, Brick, 0.62f, 0.61f, 0.58f }, cope = { 0.58f, 0.55f, 0.46f, 0.85f, 0.0f, Concrete }, moss = { 0.195f, 0.20f, 0.145f, 0.95f, 0.0f, Deck }, clad = { 0.68f, 0.675f, 0.65f, 0.7f, 0.0f, Wall }, orange = { 0.78f, 0.34f, 0.06f, 0.45f, 0.0f, Plaster }, steel = { 0.42f, 0.435f, 0.43f, 0.5f, 0.6f };
	const Line main = rect(-29.6f, 29.6f, -39.0f, 29.6f), wing = rect(28.8f, 39.2f, -34.4f, 3.4f);
	auto block = [&](const Line &p, float z) {
		b.tint = white;
		b.loft({ flat(p, -0.3f), flat(p, z - 1.6f) }, false, false);
		b.tint = shade(cope, 0.75f);
		b.loft({ flat(grown(p, 0.5f), -0.3f), flat(grown(p, 0.5f), 1.6f), flat(p, 1.9f) }, false, false);
		walled(b, grown(p, 0.6f), z - 1.7f, z, cope, moss, cope, 1.0f, 1.1f);
	};
	block(main, 15.6f);
	block(wing, 13.2f);
	const WallSide front = sideOf(Front, -29.6f, 29.6f, -39.0f, 29.6f), left = sideOf(Left, -29.6f, 29.6f, -39.0f, 29.6f), back = sideOf(Back, -29.6f, 29.6f, -39.0f, 29.6f), right = sideOf(Right, -29.6f, 29.6f, -39.0f, 29.6f), bay = sideOf(Front, 28.8f, 39.2f, -34.4f, 3.4f);
	const Tint pane = { 0.30f, 0.33f, 0.45f, 0.07f };
	const Pane band = { 9.4f, 5.4f, 2, 1, kWhiteFrame, pane, 0.5f }, sash = { 4.4f, 6.0f, 1, 1, kGreyCase, { 0.36f, 0.36f, 0.42f, 0.09f }, 0.5f };
	glaze(b, left, { { 9.0f, 7.4f } }, { 12.4f, 5.6f, 3, 1, kWhiteFrame, pane, 0.5f });
	glaze(b, left, { { 26.6f, 7.4f }, { 39.8f, 7.4f }, { 53.4f, 7.4f } }, { 6.0f, 6.4f, 1, 1, kGreyCase, { 0.36f, 0.36f, 0.42f, 0.09f }, 0.5f }, 5u, 2u);
	glaze(b, front, { { 49.0f, 6.6f }, { 61.6f, 6.6f } }, band, 1u);
	glaze(b, bay, { { 6.0f, 6.6f }, { 18.8f, 6.6f }, { 31.6f, 6.6f } }, sash, 6u, 1u);
	glaze(b, back, { { 9.0f, 7.4f }, { 22.6f, 7.4f }, { 36.2f, 7.4f } }, band, 5u);
	glaze(b, back, { { 50.0f, 7.4f }, { 58.6f, 7.4f } }, sash, 1u, 2u);
	glaze(b, right, { { 8.0f, 7.4f }, { 16.6f, 7.4f } }, sash, 2u);
	glaze(b, right, { { 30.0f, 7.4f }, { 45.0f, 7.4f } }, band, 2u);
	// The hall.
	const Line hall = rect(-26.8f, 12.4f, -14.4f, 26.8f);
	b.tint = clad;
	b.loft({ flat(hall, 14.6f), flat(hall, 30.0f) }, false, false);
	walled(b, grown(hall, 0.4f), 29.6f, 31.0f, cope, moss, cope, 0.7f, 0.8f);
	b.tint = kDirtyConcrete;
	b.loft({ flat(grown(hall, 0.5f), 14.4f), flat(grown(hall, 0.5f), 16.0f), flat(hall, 16.3f) }, false, false);
	const WallSide face = sideOf(Front, -26.8f, 12.4f, -14.4f, 26.8f);
	door(b, face.at(14.0f, 14.8f), kOnFront, 5.0f, 9.4f, { 0.17f, 0.215f, 0.135f, 0.6f, 0.0f, Smooth });
	// A sloping glass roof and its cooler, before the hall; a vent beside it; a white whip aerial.
	b.tint = kWhiteTin;
	b.slab({ { 12.2f, 14.6f }, { 22.6f, 14.6f }, { 22.6f, 18.6f }, { 12.2f, 25.6f } }, 8.4f, 24.2f, 0.2f);
	{
		const V3 lowEdge = { 22.6f, 16.3f, 18.9f }, highEdge = { 12.4f, 16.3f, 25.8f }, up = unit(highEdge - lowEdge), at = (lowEdge + highEdge) * 0.5f, n = unit(cross(kOnFront, up));
		for (int k = 0; k < 3; ++k)
		{
			b.tint = { 0.40f, 0.44f, 0.47f, 0.08f };
			sheet(b, at + n * 0.06f + kLeft * (5.0f * static_cast<float>(k - 1)), kOnFront, up, 4.4f, 11.4f);
		}
		repeat(b, up * 3.8f, 3);
		b.tint = kWhiteTin;
		b.plaque(at - up * 3.8f, kOnFront, up, 15.4f, 0.5f, 0.3f);
		b.use(kWhiteTin);
		shining(b, { 1.0f, 0.93f, 0.74f }, [&] { sheet(b, at + n * 0.12f, kOnFront, up, 14.6f, 11.2f); });
		b.tint = kGrille;
		b.louvre({ 22.6f, 16.3f, 16.7f }, kOnFront, kUp, 14.0f, 2.8f, 3, 0.25f);
	}
	{
		const V3 c = { 17.6f, 24.2f, 18.6f };
		b.tint = kIron;
		b.plaque(c, kOnLeft, kUp, 5.4f, 5.4f, 0.4f, 0.1f);
		b.tint = kBore;
		Line disc;
		for (P2 p : around(0.0f, 0.0f, 2.1f, 12))
			disc.push_back(p);
		b.plaque(c + kLeft * 0.4f, kOnLeft, kUp, disc, 0.06f);
		b.tint = kSteel;
		++b.shape;
		for (int k = 0; k < 5; ++k)
		{
			const float a = 1.2566f * static_cast<float>(k);
			auto p = [&](float t, float q, float d) { return c + kLeft * d - kFore * (2.0f * q * std::cos(a + t)) + kUp * (2.0f * q * std::sin(a + t)); };
			b.face({ p(-0.5f, 0.2f, 0.5f), p(-0.35f, 0.95f, 0.5f), p(0.35f, 0.95f, 0.65f), p(0.5f, 0.2f, 0.65f) });
		}
	}
	rooflight(b, 19.0f, 3.4f, 14.6f, 6.6f, 6.6f, 2.2f);
	b.tint = kWhiteTin;
	b.turned({ 25.4f, 24.6f, 14.6f }, { 25.4f, 24.6f, 52.0f }, { { 0.0f, 1.6f }, { 0.02f, 1.6f }, { 0.03f, 1.0f }, { 1.0f, 0.12f } }, 8);
	b.tint = kWhiteTin; // the ramp of cables between the dishes
	b.beam({ { -32.4f, 14.6f }, { -14.4f, 14.6f }, { -14.4f, 22.0f }, { -24.0f, 21.0f }, { -32.4f, 16.6f } }, -3.4f, 5.4f, 0.2f);
	b.tint = kGrille;
	{
		const V3 up = unit(V3{ 0.0f, 8.4f, 4.4f });
		b.louvre(V3{ 1.0f, -28.2f, 18.86f }, kFore, up, 7.0f, 7.6f, 6, 0.25f);
	}
	b.tint = kGreyCase;
	for (float y : { -21.4f, -17.6f })
		b.turned({ 1.0f, y, 21.2f }, { 1.0f, y, 23.4f }, { { 0.0f, 1.3f }, { 0.7f, 1.3f }, { 1.0f, 0.5f } }, 8);
	// The dishes, each on a pedestal of its own.
	auto dish = [&](const char *joint, V3 foot, V3 at, V3 way, float r) {
		b.tint = kIron;
		b.turned(foot, { foot.x, foot.y, at.z - r * 0.55f }, { { 0.0f, r * 0.34f }, { 0.1f, r * 0.34f }, { 0.14f, r * 0.2f }, { 1.0f, r * 0.17f } }, 8);
		const Aside aside(b);
		if (b.wear == Whole || b.polys)
			b.on(joint, joint);
		way = unit(way);
		const V3 side = unit(cross(kUp, way)), top = cross(way, side), hub = { foot.x, foot.y, at.z - r * 0.55f };
		b.tint = kIron;
		b.turned(hub - kUp * (r * 0.06f), hub + kUp * (r * 0.1f), { { 0.0f, r * 0.26f }, { 1.0f, r * 0.24f } }, 8);
		for (float s : { -0.16f, 0.16f })
			bar(b, hub + side * (r * s), at + side * (r * s) - way * (r * 0.05f), r * 0.055f);
		b.tint = { 0.72f, 0.71f, 0.67f, 0.5f, 0.0f, Painted };
		const Line shell = { { -0.1f, 0.0f }, { -0.06f, r * 0.18f }, { 0.12f, r * 0.45f }, { 0.52f, r * 0.80f }, { 1.0f, r }, { 1.04f, r }, { 1.04f, r * 0.97f }, { 0.60f, r * 0.80f }, { 0.22f, r * 0.45f }, { 0.06f, r * 0.18f }, { 0.04f, 0.0f } };
		b.turned(at, at + way * (r * 0.42f), shell, 20, false);
		b.tint = shade(b.tint, 0.72f);
		for (int k = 0; k < 8; ++k) // ribs behind
		{
			const float a = 0.7853982f * static_cast<float>(k);
			const V3 d = side * std::cos(a) + top * std::sin(a);
			bar(b, at + d * (r * 0.2f) - way * (r * 0.06f), at + d * (r * 0.94f) + way * (r * 0.33f), r * 0.03f);
		}
		b.tint = kIron;
		const V3 focus = at + way * (r * 1.0f);
		for (int k = 0; k < 3; ++k)
		{
			const float a = 2.0943951f * static_cast<float>(k) + 0.5f;
			bar(b, at + (side * std::cos(a) + top * std::sin(a)) * (r * 0.86f) + way * (r * 0.30f), focus, r * 0.022f);
		}
		b.tint = kWhiteTin;
		b.turned(focus - way * (r * 0.1f), focus + way * (r * 0.14f), { { 0.0f, r * 0.09f }, { 0.6f, r * 0.09f }, { 1.0f, r * 0.03f } }, 8);
	};
	dish("LARGEDISH", { -12.9f, -23.4f, 14.6f }, { -14.8f, -24.4f, 32.0f }, { -0.55f, -0.42f, 0.62f }, 13.0f);
	dish("SMALLDISH", { 10.8f, -22.2f, 14.6f }, { 13.6f, -21.6f, 30.2f }, { 0.78f, 0.22f, 0.42f }, 8.4f);
	// The mast.
	const float mx = -7.6f, my = 6.6f, zs[6] = { 30.6f, 45.0f, 58.0f, 69.6f, 80.0f, 90.0f };
	auto half = [](float z) { return 12.6f - 8.0f * (z - 30.6f) / 59.4f; };
	auto corner = [&](int k, float z) { const float h = half(z), sx[4] = { 1.0f, -1.0f, -1.0f, 1.0f }, sy[4] = { 1.0f, 1.0f, -1.0f, -1.0f }; return V3{ mx + h * sx[k % 4], my + h * sy[k % 4], z }; };
	b.tint = steel;
	for (int k = 0; k < 4; ++k)
	{
		bar(b, corner(k, 30.0f), corner(k, 90.4f), 0.62f);
		b.box(corner(k, 30.6f).x - 1.3f, corner(k, 30.6f).x + 1.3f, corner(k, 30.6f).y - 1.3f, corner(k, 30.6f).y + 1.3f, 30.2f, 31.4f);
		for (int i = 0; i < 5; ++i)
		{
			const V3 p = corner(k, zs[i]), q = corner(k + 1, zs[i]), t = corner(k, zs[i + 1]), u = corner(k + 1, zs[i + 1]), m = (t + u) * 0.5f, n = (p + q) * 0.5f;
			bar(b, t, u, 0.42f);
			bar(b, p, m, 0.34f);
			bar(b, q, m, 0.34f);
			bar(b, (p + t) * 0.5f, (p + m) * 0.5f, 0.22f);
			bar(b, (q + u) * 0.5f, (q + m) * 0.5f, 0.22f);
			if (i > 0)
				bar(b, n, m, 0.22f);
		}
	}
	ladder(b, { mx, my + 1.0f, 31.0f }, { mx, my + 1.0f, 89.0f }, kOnLeft, 2.0f);
	b.tint = kGloss;
	b.box(mx - 5.6f, mx + 5.6f, my - 5.6f, my + 5.6f, 89.6f, 100.0f, 0.25f);
	b.loft({ rectAt(mx - 5.6f, mx + 5.6f, my - 5.6f, my + 5.6f, 100.0f), rectAt(mx - 1.4f, mx + 1.4f, my - 1.4f, my + 1.4f, 103.4f) }, false, true);
	b.turned({ mx, my, 103.0f }, { mx, my, 128.4f }, { { 0.0f, 1.5f }, { 1.0f, 0.5f } }, 8);
	for (int i = 0; i < 4; ++i)
	{
		const WallSide s = sideOf(static_cast<Facing>(i), mx - 5.6f, mx + 5.6f, my - 5.6f, my + 5.6f);
		const V3 o = s.at(5.6f, 94.8f);
		lantern(b, o, s.right, kUp, 10.6f, 7.2f, orange, { 1.0f, 0.46f, 0.10f });
		b.tint = kGloss;
		++b.shape;
		auto ring = [&](int k, float r) { const float a = 0.3490659f * static_cast<float>(k); return o + s.out() * 0.07f + s.right * (r * std::cos(a)) + kUp * (r * std::sin(a)); };
		for (int k = 0; k < 18; ++k)
			b.face({ ring(k, 2.7f), ring(k, 3.2f), ring(k + 1, 3.2f), ring(k + 1, 2.7f) });
		neon(b, o + s.out() * 0.06f, s.right, kUp, 4.4f, 2.7f, "TV8", kGloss, 0.12f);
	}
	// Four lamps round the tip; the game lights them.
	const char *const lamp[4] = { "TOPLIGHT01", "TOPLIGHT02", "TOPLIGHT03", "TOPLIGHT04" };
	const P2 off[4] = { { 0.5f, -0.5f }, { 0.5f, 0.5f }, { -0.5f, 0.5f }, { -0.5f, -0.5f } };
	for (int i = 0; i < 4; ++i)
	{
		const Aside aside(b);
		if (b.wear == Whole || b.polys)
			b.on(lamp[i], lamp[i], lamp[i]);
		b.tint = { 0.72f, 0.10f, 0.07f, 0.2f };
		const V3 c = { mx + off[i].x, my + off[i].y, 127.8f };
		b.turned(c, c + kUp * 2.8f, { { 0.0f, 0.5f }, { 0.5f, 0.75f }, { 1.0f, 0.15f } }, 6);
	}
	shining(b, { 1.0f, 0.2f, 0.14f }, [&] { b.turned({ mx, my, 127.6f }, { mx, my, 130.8f }, { { 0.0f, 0.9f }, { 0.5f, 1.4f }, { 1.0f, 0.2f } }, 6); });
	// The channel's name along the front.
	neon(b, front.at(55.6f, 12.3f, 0.05f), kOnFront, kUp, 22.0f, 2.0f, "CHANNEL 8", orange, 0.12f);

	teamBand(b, grown(main, 0.6f), 13.4f, 2.0f, 1.4f);
	teamBand(b, grown(hall, 0.4f), 28.4f, 2.0f, 1.2f);
	coils(b, { { 29.4f, 5.0f, 15.4f }, { 29.4f, 29.0f, 15.4f } }, 3.4f);
	coils(b, { { 28.0f, -38.4f, 15.4f }, { -29.0f, -38.4f, 15.4f }, { -29.0f, 29.0f, 15.4f } }, 3.4f);
	coils(b, { { 38.6f, -33.8f, 13.0f }, { 38.6f, 3.0f, 13.0f } }, 3.4f);
	sandbags(b, { 44.4f, -30.0f, 0.0f }, { 44.4f, 0.0f, 0.0f });
	sandbags(b, { -24.0f, 34.0f, 0.0f }, { 4.0f, 34.0f, 0.0f });
	nailed(b, left, { { 9.0f, 7.4f }, { 39.8f, 7.4f } }, 8.0f, 6.0f);
	nailed(b, front, { { 49.0f, 7.4f }, { 61.6f, 7.4f } }, 9.0f, 5.6f);
	nailed(b, bay, { { 6.0f, 6.6f }, { 31.6f, 6.6f } }, 5.0f, 6.0f);
	nailed(b, back, { { 9.0f, 7.4f }, { 36.2f, 7.4f } }, 9.0f, 5.6f);
	flagOfTheirs(b, { -11.3f, 9.4f, 102.4f });
}

// ---- The stadium ----

const Tint kStand = { 0.60f, 0.585f, 0.55f, 0.9f, 0.0f, Concrete }, kStep = { 0.40f, 0.395f, 0.375f, 0.9f, 0.0f, Concrete }, kSeat = { 0.19f, 0.44f, 0.76f, 0.45f, 0.0f, Bare }, kSeatDark = { 0.15f, 0.35f, 0.62f, 0.45f, 0.0f, Bare }, kOchre = { 0.66f, 0.49f, 0.17f, 0.85f, 0.0f, Concrete };

// A seat that looks that way, its back behind; put where the stamps say.
void seat(Builder &b, V3 at, V3 looks, float w)
{
	const V3 r = cross(kUp, looks) * (w * 0.5f), d = looks * 1.35f, h = kUp * 0.9f, up = kUp * 2.3f - looks * 0.35f;
	const V3 a = at - r, c = at + r;
	++b.shape;
	b.face({ a + h, a + h + d, c + h + d, c + h });
	b.face({ a + h * 0.4f + d, c + h * 0.4f + d, c + h + d, a + h + d });
	b.face({ a + h, c + h, c + up, a + up });
	b.face({ c, a, a + up, c + up });
	b.face({ c + up, a + up, a + h * 2.0f - looks * 0.05f, c + h * 2.0f - looks * 0.05f });
}
void handrail(Builder &b, V3 from, V3 to, int posts, float h = 5.0f)
{
	rails(b, from, to, h, posts, { 0.24f, 0.25f, 0.27f, 0.45f, 0.5f }, 0.2f);
}
// The stand at the side: rows of seats up to the wall behind, a gangway that comes out in their middle.
void standSide(Builder &b)
{
	begin(b);
	b.gives(6.0f, -20.0f, 16.0f);
	b.gives(-8.0f, 18.0f, 16.0f);
	const float y0 = -31.7f, y1 = 32.2f, rim = 2.0f;
	const Line side = { { -21.1f, -0.2f }, { 21.4f, -0.2f }, { 21.4f, 8.0f }, { 19.6f, 8.0f }, { -15.0f, 39.5f }, { -21.1f, 39.5f } };
	b.tint = kStand;
	b.slab(side, y0, y0 + rim);
	b.slab(side, y1 - rim, y1);
	b.box(19.4f, 21.4f, y0 + rim, y1 - rim, -0.2f, 8.0f);
	b.box(-21.1f, -15.0f, y0 + rim, y1 - rim, -0.2f, 39.5f);
	b.tint = shade(kStand, 0.62f); // joints of the wall behind and in front
	repeat(b, { 0.0f, 12.8f, 0.0f }, 4);
	b.plaque({ -21.1f, -19.2f, 19.6f }, kOnBack, kUp, 0.35f, 39.4f, 0.1f);
	b.plaque({ 21.4f, -19.2f, 3.9f }, kOnFront, kUp, 0.35f, 7.6f, 0.1f);
	b.use(kStand);
	// The rows.
	const int rows = 8;
	const float in0 = 19.4f, in1 = -15.0f, run = (in0 - in1) / static_cast<float>(rows), low = 5.4f, rise = 3.75f;
	for (int i = 0; i < rows; ++i)
	{
		const float x = in0 - run * static_cast<float>(i), z = low + rise * static_cast<float>(i);
		b.tint = kStep;
		++b.shape;
		b.face({ { x, y0 + rim, z }, { x, y1 - rim, z }, { x - run, y1 - rim, z }, { x - run, y0 + rim, z } }); // looks up
		b.tint = shade(kStep, 0.8f);
		b.face({ { x - run, y0 + rim, z }, { x - run, y1 - rim, z }, { x - run, y1 - rim, z + rise }, { x - run, y0 + rim, z + rise } });
	}
	b.tint = kOchre; // the steps in the middle, and the way along the top
	for (int i = 0; i < rows; ++i)
	{
		const float x = in0 - run * static_cast<float>(i), z = low + rise * static_cast<float>(i);
		b.box(x - run, x + 0.1f, -3.2f, 3.2f, z - 0.2f, z + 0.25f);
		b.box(x - run - 0.1f, x - run * 0.5f, -3.2f, 3.2f, z, z + rise * 0.5f);
	}
	b.box(in1 - 0.1f, in1 + 1.0f, y0 + rim, y1 - rim, 36.2f, 36.8f);
	for (int shadeOf = 0; shadeOf < 2; ++shadeOf)
	{
		b.tint = shadeOf ? kSeatDark : kSeat;
		V3 first = {};
		b.stamps.clear();
		for (int i = rows - 1; i >= 0; --i)
		{
			const float x = in0 - run * (static_cast<float>(i) + 0.62f), z = low + rise * static_cast<float>(i);
			for (int k = 0; k < 26; ++k)
			{
				const float y = (k < 13 ? -28.4f : 28.4f) + (k < 13 ? 2.02f * static_cast<float>(k) : -2.02f * static_cast<float>(k - 13));
				if ((x > -7.5f && std::fabs(y) < 8.4f) || (i * 5 + k * 3 + k / 7) % 7 / 5 != shadeOf)
					continue;
				if (b.stamps.empty())
					first = { x, y, z };
				b.stamps.push_back({ b.part, V3{ x, y, z } - first });
			}
		}
		seat(b, first, kFore, 1.7f);
	}
	b.use(kStand);
	// Where they come out: walls, a roof with a rail, the doorway, its floor.
	b.box(-6.0f, 12.9f, -7.0f, -5.0f, 5.0f, 23.8f);
	b.box(-6.0f, 12.9f, 5.0f, 7.0f, 5.0f, 23.8f);
	b.box(-6.0f, 12.9f, -5.0f, 5.0f, 20.4f, 23.8f);
	b.tint = kOchre;
	b.box(-3.0f, 19.4f, -5.0f, 5.0f, 5.0f, 5.9f);
	b.tint = shade(kStand, 0.4f);
	b.box(-4.0f, -2.0f, -5.0f, 5.0f, 5.6f, 20.6f);
	b.tint = kBore;
	b.plaque({ -2.0f, 0.0f, 12.0f }, kOnFront, kUp, 7.0f, 12.0f, 0.1f);
	b.tint = kScaffold;
	b.stencil({ 13.0f, 0.0f, 22.1f }, kOnFront, kUp, 2.4f, "A2");
	shining(b, { 1.0f, 0.88f, 0.62f }, [&] { sheet(b, { -1.88f, 0.0f, 12.0f }, kOnFront, kUp, 6.6f, 11.6f); });
	b.use(kStand); // the door behind
	b.box(-23.0f, -20.6f, -7.0f, -4.6f, -0.2f, 18.4f, 0.15f);
	b.box(-23.0f, -20.6f, 4.6f, 7.0f, -0.2f, 18.4f, 0.15f);
	b.box(-23.0f, -20.6f, -7.0f, 7.0f, 15.8f, 18.41f, 0.15f);
	b.tint = kBore;
	b.plaque({ -21.1f, 0.0f, 8.0f }, kOnBack, kUp, 9.2f, 15.8f, 0.08f);
	b.tint = kOchre;
	b.box(-23.0f, -21.0f, -4.6f, 4.6f, -0.2f, 0.5f);
	shining(b, { 1.0f, 0.84f, 0.52f }, [&] { sheet(b, { -21.24f, 0.0f, 8.0f }, kOnBack, kUp, 8.8f, 15.0f); });
	handrail(b, { 20.5f, y0 + 1.0f, 7.9f }, { 20.5f, y1 - 1.0f, 7.9f }, 10);
	handrail(b, { -17.0f, y0 + 1.0f, 39.4f }, { -17.0f, y1 - 1.0f, 39.4f }, 10);
	handrail(b, { -5.0f, -6.2f, 23.7f }, { 12.2f, -6.2f, 23.7f }, 4);
	handrail(b, { 12.2f, -6.2f, 23.7f }, { 12.2f, 6.2f, 23.7f }, 3);
	handrail(b, { 12.2f, 6.2f, 23.7f }, { -5.0f, 6.2f, 23.7f }, 4);
}
// The stand in a corner: a triangle whose rows run along its long side.
void standCorner(Builder &b)
{
	begin(b);
	b.gives(4.0f, -2.0f, 14.0f);
	const float cx = 14.4f, cy = -13.7f, leg = 43.4f, rim = 2.0f, wall = 3.4f; // how far the wall behind reaches in, along the legs
	auto at = [&](float back, float left, float z) { return V3{ cx - back, cy + left, z }; };
	const float slopeOf = 31.5f / (leg - wall);
	b.tint = kStand;
	b.block({ { at(0.0f, leg, -0.2f), at(leg, 0.0f, -0.2f), at(leg - wall, 0.0f, -0.2f), at(0.0f, leg - wall, -0.2f) }, { at(0.0f, leg, 39.5f), at(leg, 0.0f, 39.5f), at(leg - wall, 0.0f, 39.5f), at(0.0f, leg - wall, 39.5f) } });
	const float e = leg - wall;
	b.block({ { at(0.0f, 0.0f, -0.2f), at(0.0f, e, -0.2f), at(rim, e - rim, -0.2f), at(rim, rim, -0.2f) }, { at(0.0f, 0.0f, 8.0f), at(0.0f, e, 39.5f), at(rim, e - rim, 39.5f), at(rim, rim, 8.0f + rim * slopeOf) } });
	b.block({ { at(0.0f, 0.0f, -0.2f), at(e, 0.0f, -0.2f), at(e - rim, rim, -0.2f), at(rim, rim, -0.2f) }, { at(0.0f, 0.0f, 8.0f), at(e, 0.0f, 39.5f), at(e - rim, rim, 39.5f), at(rim, rim, 8.0f + rim * slopeOf) } });
	b.tint = shade(kStand, 0.62f);
	{
		const V3 r = unit(V3{ 1.0f, 1.0f, 0.0f }), m = at(leg * 0.5f, leg * 0.5f, 19.6f);
		repeat(b, r * 14.6f, 3);
		b.plaque(m - r * 14.6f, r * -1.0f, kUp, 0.35f, 39.4f, 0.1f);
		b.use(kStand);
	}
	// Each row a strip from one leg to the other.
	const int rows = 8;
	const float s0 = rim * 2.0f, run = (e - s0) / static_cast<float>(rows), low = 7.6f, rise = 3.55f;
	auto line = [&](float s, float z, bool other) { return other ? at(rim, s - rim, z) : at(s - rim, rim, z); };
	const V3 looks = unit(V3{ 1.0f, -1.0f, 0.0f }), along = unit(V3{ 1.0f, 1.0f, 0.0f });
	for (int i = 0; i < rows; ++i)
	{
		const float s = s0 + run * static_cast<float>(i), z = low + rise * static_cast<float>(i);
		b.tint = kStep;
		++b.shape;
		if (i == 0)
			b.face({ at(rim, rim, z), line(s + run, z, true), line(s + run, z, false) });
		else
			b.face({ line(s, z, false), line(s, z, true), line(s + run, z, true), line(s + run, z, false) });
		b.tint = shade(kStep, 0.8f);
		b.face({ line(s + run, z, false), line(s + run, z, true), line(s + run, z + rise, true), line(s + run, z + rise, false) });
	}
	b.tint = kOchre;
	{
		const V3 p = line(e, low + rise * static_cast<float>(rows) - 0.4f, false), q = line(e, p.z, true);
		b.block({ { p, q, q + looks * 1.1f, p + looks * 1.1f }, { p + kUp * 0.7f, q + kUp * 0.7f, q + looks * 1.1f + kUp * 0.7f, p + looks * 1.1f + kUp * 0.7f } });
	}
	for (int shadeOf = 0; shadeOf < 2; ++shadeOf)
	{
		b.tint = shadeOf ? kSeatDark : kSeat;
		V3 first = {};
		b.stamps.clear();
		for (int i = rows - 1; i >= 1; --i)
		{
			const float s = s0 + run * (static_cast<float>(i) + 0.62f), z = low + rise * static_cast<float>(i);
			const V3 m = (line(s, z, false) + line(s, z, true)) * 0.5f;
			const int n = static_cast<int>((s - 2.0f * rim) * 1.41421f / 2.02f - 0.6f);
			for (int k = 0; k < n; ++k)
			{
				if ((i * 5 + k * 3 + k / 7) % 7 / 5 != shadeOf)
					continue;
				const V3 p = m + along * (2.02f * (static_cast<float>(k) - static_cast<float>(n - 1) * 0.5f));
				if (b.stamps.empty())
					first = p;
				b.stamps.push_back({ b.part, p - first });
			}
		}
		seat(b, first, looks, 1.7f);
	}
	b.use(kStand);
	handrail(b, at(1.0f, leg - 2.6f, 39.4f), at(leg - 2.6f, 1.0f, 39.4f), 9);
}
// The gate between two stands: a wall down either side, an arch across.
void standGate(Builder &b)
{
	begin(b);
	b.gives(4.0f, 28.0f, 12.0f);
	b.gives(-17.0f, -6.0f, 14.0f);
	b.tint = kStand;
	for (float s : { -1.0f, 1.0f })
	{
		const float y0 = s > 0.0f ? 26.0f : -31.6f, y1 = s > 0.0f ? 31.6f : -26.0f;
		b.tint = kStand;
		b.slab({ { -14.2f, -0.2f }, { 21.6f, -0.2f }, { 21.6f, 5.6f }, { -14.2f, 36.0f } }, y0, y1, 0.2f);
		b.box(-21.6f, -14.0f, y0 - 0.05f, y1 + 0.05f, -0.2f, 36.4f, 0.2f);
		for (int k = 0; k < 2; ++k) // slots for the gate, a joint in the wall
		{
			const V3 r = k ? kOnLeft : kFore;
			const float y = k ? y1 : y0;
			b.tint = kBore;
			b.plaque({ -16.8f, y + (k ? 0.05f : -0.05f), 16.6f }, r, kUp, 1.5f, 31.0f, 0.12f);
			b.tint = shade(kStand, 0.62f);
			b.plaque({ 2.6f, y, 10.6f }, r, kUp, 0.35f, 21.0f, 0.1f);
			b.plaque({ -5.8f, y, 14.2f }, r, kUp, 0.35f, 28.0f, 0.1f);
		}
		b.tint = kGrille;
		b.louvre({ 21.6f, (y0 + y1) * 0.5f, 2.7f }, kOnFront, kUp, 4.0f, 3.6f, 5, 0.2f);
	}
	// The arch, in pieces between its two curves.
	b.tint = kStand;
	const float bottom[9] = { 36.0f, 39.4f, 41.8f, 43.4f, 44.0f, 43.4f, 41.8f, 39.4f, 36.0f };
	std::vector<Ring> rings;
	auto section = [&](float y, float z0, float z1) { rings.push_back({ { -21.6f, y, z0 }, { -14.0f, y, z0 }, { -14.0f, y, z1 }, { -21.6f, y, z1 } }); };
	section(-31.6f, 36.0f, 44.6f);
	section(-26.0f, 36.0f, 50.2f);
	for (int i = 1; i < 8; ++i)
		section(-26.0f + 6.5f * static_cast<float>(i), bottom[i], 50.4f);
	section(26.0f, 36.0f, 50.2f);
	section(31.6f, 36.0f, 44.6f);
	b.block(rings);
	b.tint = shade(kStand, 0.6f);
	for (int k = 0; k < 2; ++k)
	{
		repeat(b, { 0.0f, 13.0f, 0.0f }, 4);
		b.plaque({ k ? -21.6f : -14.0f, -19.5f, 46.9f }, k ? kOnBack : kOnFront, kUp, 0.35f, 6.4f, 0.1f);
	}
	b.use(kScaffold); // a board over the way in
	b.plaque({ -14.0f, 0.0f, 47.4f }, kOnFront, kUp, 24.0f, 4.0f, 0.5f, 0.12f);
	neon(b, { -13.5f, 0.0f, 47.4f }, kOnFront, kUp, 22.6f, 2.6f, "HOME SIDE", { 0.93f, 0.74f, 0.30f, 0.4f }, 0.1f);
	for (float s : { -1.0f, 1.0f })
	{
		b.tint = kScaffold;
		b.plaque({ -14.0f, s * 28.8f, 33.0f }, kOnFront, kUp, 2.6f, 1.8f, 1.4f, 0.2f);
		lit(b, { -12.55f, s * 28.8f, 33.0f }, kOnFront, kUp, 2.0f, 1.2f);
	}
}
// The pitch: mown in stripes, worn before the goals, all its lines.
void pitch(Builder &b)
{
	begin(b);
	const float hx = 86.8f, hy = 54.3f, z = 2.2f, w = 1.15f;
	const Tint grass = { 0.225f, 0.335f, 0.105f, 0.95f, 0.0f, Earth }, line = { 0.80f, 0.81f, 0.77f, 0.8f, 0.0f, Bare };
	b.tint = grass;
	b.loft({ rectAt(-hx, hx, -hy, hy, 1.4f), rectAt(-hx, hx, -hy, hy, z) }, false, false);
	const int bands = 16;
	for (int i = 0; i < bands; ++i)
	{
		const float x0 = -hx + 2.0f * hx * static_cast<float>(i) / static_cast<float>(bands), x1 = -hx + 2.0f * hx * static_cast<float>(i + 1) / static_cast<float>(bands);
		b.tint = shade(grass, i & 1 ? 1.12f : 0.92f);
		stripe(b, x0, x1, -hy, hy, z);
	}
	b.tint = line;
	const float t = z + 0.06f;
	outline(b, -hx + 0.4f, hx - 0.4f, -hy + 0.4f, hy - 0.4f, t, w);
	stripe(b, -w * 0.5f, w * 0.5f, -hy + 1.5f, hy - 1.5f, t);
	circle(b, 0.0f, 0.0f, 16.5f, w, t, 40);
	circle(b, 0.0f, 0.0f, 1.2f, 1.1f, t, 10);
	for (float s : { -1.0f, 1.0f })
	{
		auto box = [&](float to, float half) {
			const float a = s * (hx - 1.5f), c = s * to;
			stripe(b, std::min(a, c), std::max(a, c), half - w, half, t);
			stripe(b, std::min(a, c), std::max(a, c), -half, -half + w, t);
			stripe(b, s > 0.0f ? to : -to - w, s > 0.0f ? to + w : -to, -half + w, half - w, t);
		};
		box(54.8f, 35.2f);
		box(69.3f, 18.0f);
		const float mid = s > 0.0f ? 3.1415927f : 0.0f; // the arc before the area
		circle(b, s * 61.5f, 0.0f, 17.0f, w, t, 18, mid - 1.16f, mid + 1.16f);
		circle(b, s * 61.5f, 0.0f, 1.1f, 1.0f, t, 8);
		for (float k : { -1.0f, 1.0f }) // where they take corners
		{
			const float from = std::atan2(-k, -s);
			circle(b, s * (hx - 0.6f), k * (hy - 0.6f), 4.6f, 0.8f, t, 6, from - 0.7853982f, from + 0.7853982f);
		}
	}
	b.tint = { 0.40f, 0.36f, 0.20f, 0.95f, 0.0f, Earth }; // worn to the ground before the goals
	for (float s : { -1.0f, 1.0f })
	{
		Ring r;
		for (P2 p : around(s * 80.4f, 0.0f, 1.0f, 12))
			r.push_back({ s * 80.4f + (p.x - s * 80.4f) * 3.6f, p.y * 7.4f, z + 0.03f });
		++b.shape;
		b.face(r);
	}
}
// A goal: white tubes, its net of cords.
void goal(Builder &b)
{
	begin(b);
	const float hy = 16.0f, front = 5.4f, back = -5.4f, bend = 0.4f, top = 16.8f, knee = 10.4f;
	b.tint = { 0.92f, 0.92f, 0.90f, 0.45f, 0.0f, Bare };
	auto tube = [&](V3 p, V3 q, float r = 0.45f) { b.turned(p, q, { { 0.0f, r }, { 1.0f, r } }, 8); };
	for (float s : { -1.0f, 1.0f })
	{
		const float y = s * hy;
		tube({ front, y, -0.1f }, { front, y, top + 0.4f }, 0.5f);
		tube({ front, y, top }, { bend, y, top });
		tube({ bend, y, top }, { back, y, knee });
		tube({ back, y, knee }, { back, y, 0.2f });
		tube({ back, y, 0.4f }, { front, y, 0.4f }, 0.3f);
	}
	tube({ front, -hy, top }, { front, hy, top }, 0.5f);
	tube({ bend, -hy, top }, { bend, hy, top }, 0.3f);
	tube({ back, -hy, knee }, { back, hy, knee }, 0.3f);
	tube({ back, -hy, 0.4f }, { back, hy, 0.4f }, 0.3f);
	// The cords: from the bar over the top and down behind; along; on both sides.
	b.tint = { 0.95f, 0.95f, 0.93f, 0.8f };
	auto cord = [&](V3 p, V3 q) { b.turned(p, q, { { 0.0f, 0.11f }, { 1.0f, 0.11f } }, 3, false); };
	const int across = 16;
	b.stamps.clear();
	for (int i = 1; i < across; ++i)
		b.stamps.push_back({ b.part, { 0.0f, 2.0f * static_cast<float>(i - 1), 0.0f } });
	const float y = -hy + 2.0f;
	cord({ front, y, top }, { bend, y, top });
	cord({ bend, y, top }, { back, y, knee });
	cord({ back, y, knee }, { back, y, 0.4f });
	b.use(b.tint);
	for (float x : { 3.8f, 2.1f })
		cord({ x, -hy, top }, { x, hy, top });
	for (float t : { 0.25f, 0.5f, 0.75f })
		cord({ bend + (back - bend) * t, -hy, top + (knee - top) * t }, { bend + (back - bend) * t, hy, top + (knee - top) * t });
	for (float z : { 2.4f, 4.4f, 6.4f, 8.4f })
		cord({ back, -hy, z }, { back, hy, z });
	b.stamps = { { b.part }, { b.part, { 0.0f, 2.0f * hy, 0.0f } } };
	auto roof = [&](float x) { return x > bend ? top : top + (knee - top) * (x - bend) / (back - bend); };
	for (float x : { -3.6f, -1.8f, 0.0f, 1.8f, 3.6f })
		cord({ x, -hy, 0.4f }, { x, -hy, roof(x) });
	for (int i = 1; i < 8; ++i)
	{
		const float z = 0.4f + 2.05f * static_cast<float>(i), x = z < knee ? back : back + (bend - back) * (z - knee) / (top - knee);
		cord({ x, -hy, z }, { front, -hy, z });
	}
	b.use(kWhiteTin);
}
// A mast with eighteen lamps.
void floodlight(Builder &b)
{
	begin(b);
	const Tint paint = { 0.50f, 0.56f, 0.58f, 0.4f, 0.3f, Painted, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f };
	b.tint = { 0.50f, 0.49f, 0.46f, 0.9f, 0.0f, Concrete };
	b.box(-2.8f, 1.6f, -2.2f, 2.2f, -0.2f, 1.1f, 0.2f);
	b.tint = paint;
	b.turned({ -0.65f, 0.0f, 1.0f }, { -0.65f, 0.0f, 66.0f }, { { 0.0f, 1.8f }, { 0.015f, 1.8f }, { 0.02f, 1.35f }, { 0.45f, 1.05f }, { 0.46f, 1.15f }, { 0.47f, 0.95f }, { 1.0f, 0.7f } }, 10);
	b.plaque({ 0.68f, 0.0f, 6.4f }, kOnFront, kUp, 1.4f, 3.0f, 0.25f, 0.08f);
	b.tint = shade(paint, 0.75f);
	b.stamps.clear();
	for (int i = 0; i < 13; ++i)
		b.stamps.push_back({ b.part, { 0.0f, 0.0f, 4.2f * static_cast<float>(i) } });
	b.box(-0.95f, -0.35f, -1.7f, 1.7f, 9.0f, 9.25f);
	b.use(paint);
	b.box(-0.9f, -0.3f, -9.9f, 9.9f, 61.8f, 62.6f);
	b.box(-0.9f, -0.3f, -9.9f, 9.9f, 73.9f, 74.7f);
	b.box(-0.9f, -0.3f, -9.9f, 9.9f, 65.8f, 66.3f);
	b.box(-0.9f, -0.3f, -9.9f, 9.9f, 69.9f, 70.4f);
	for (float y : { -9.9f, -3.3f, 3.0f, 9.2f })
		b.box(-1.0f, -0.2f, y, y + 0.7f, 61.8f, 74.7f);
	b.tint = shade(paint, 0.35f);
	b.plaque({ -0.45f, 0.0f, 68.2f }, kOnFront, kUp, 19.4f, 12.4f, 0.1f);
	auto all = [&] {
		b.stamps.clear();
		for (int k = 2; k >= 0; --k)
			for (int i = 0; i < 6; ++i)
				b.stamps.push_back({ b.part, { 0.0f, 3.2f * static_cast<float>(i), 4.05f * static_cast<float>(k - 2) } });
	};
	all();
	const V3 c = { -0.4f, -8.0f, 72.2f }, way = unit(V3{ 1.0f, 0.0f, -0.18f });
	b.tint = kSteel;
	b.turned(c, c + way * 1.5f, { { 0.0f, 0.9f }, { 0.35f, 1.4f }, { 1.0f, 1.55f } }, 8, false);
	const V3 over = unit(cross(kOnFront * -1.0f, way));
	auto lens = [&](float out, float r) { Ring q; for (P2 p : around(0.0f, 0.0f, r, 8)) q.push_back(c + way * out + kOnFront * p.x + over * p.y); if (dot(cross(q[1] - q[0], q[2] - q[0]), way) < 0.0f) std::reverse(q.begin(), q.end()); ++b.shape; b.face(q); };
	b.tint = { 0.92f, 0.90f, 0.80f, 0.15f };
	lens(1.5f, 1.52f);
	b.tint = { 0.66f, 0.66f, 0.60f, 0.15f };
	lens(1.53f, 0.7f);
	shining(b, { 1.0f, 0.97f, 0.86f }, [&] { all(); lens(1.56f, 1.48f); });
	b.use(paint);
}

// ---- The convention centre by the sea ----

const Tint kSilver = { 0.80f, 0.79f, 0.83f, 0.34f, 0.25f, Smooth }, kSilverDark = { 0.25f, 0.235f, 0.275f, 0.5f, 0.2f, Smooth }, kSeam = { 0.44f, 0.43f, 0.48f, 0.5f, 0.2f }, kTerrace = { 0.80f, 0.80f, 0.77f, 0.8f, 0.0f, Concrete }, kSeaPane = { 0.165f, 0.32f, 0.42f, 0.06f }, kAirPane = { 0.50f, 0.60f, 0.64f, 0.08f };

// What is told in a list at some places, read off between them.
float between(const Line &list, float at)
{
	for (size_t i = 0; i + 1u < list.size(); ++i)
		if (at <= list[i + 1u].x)
			return list[i].y + (list[i + 1u].y - list[i].y) * std::clamp((at - list[i].x) / (list[i + 1u].x - list[i].x), 0.0f, 1.0f);
	return list.back().y;
}
// A shell of metal: its upper face in rows from the back to the front of the house, seams where the sheets meet.
// (Once it sags every face is cut small: then its underside, which nobody sees any more, is left out.)
void shell(Builder &b, std::vector<Ring> rows, float thick)
{
	const size_t n = rows.size(), m = rows[0].size();
	if (rows[0].back().x < rows[0].front().x)
		for (Ring &r : rows)
			std::reverse(r.begin(), r.end());
	auto normal = [&](size_t i, size_t k) {
		const V3 along = rows[std::min(i + 1u, n - 1u)][k] - rows[i ? i - 1u : 0u][k], across = rows[i][std::min(k + 1u, m - 1u)] - rows[i][k ? k - 1u : 0u];
		return unit(cross(across, along));
	};
	auto length = [](V3 v) { return std::sqrt(dot(v, v)); };
	const bool hidden = b.hidden;
	b.tint = kSilver;
	for (int under = 0; under < 2; ++under)
	{
		b.hidden = hidden || (under && b.wear != Whole);
		++b.shape;
		for (size_t i = 0; i + 1u < n; ++i)
		{
			std::vector<float> at = { 0.0f };
			for (size_t k = 0; k + 1u < m; ++k)
				at.push_back(at.back() + (length(rows[i][k + 1u] - rows[i][k]) + length(rows[i + 1u][k + 1u] - rows[i + 1u][k])) * 0.5f);
			const float tall = length(rows[i + 1u][m / 2u] - rows[i][m / 2u]);
			const int chart = b.chart++;
			for (size_t k = 0; k + 1u < m; ++k)
			{
				Ring r = { rows[i][k], rows[i][k + 1u], rows[i + 1u][k + 1u], rows[i + 1u][k] };
				std::vector<V3> round = { normal(i, k), normal(i, k + 1u), normal(i + 1u, k + 1u), normal(i + 1u, k) };
				std::vector<P2> flat = { { at[k], 0.0f }, { at[k + 1u], 0.0f }, { at[k + 1u], tall }, { at[k], tall } };
				if (under)
				{
					r = { r[1] - kUp * thick, r[0] - kUp * thick, r[3] - kUp * thick, r[2] - kUp * thick };
					round = { round[1] * -1.0f, round[0] * -1.0f, round[3] * -1.0f, round[2] * -1.0f };
					flat = { { at.back() - at[k + 1u], 0.0f }, { at.back() - at[k], 0.0f }, { at.back() - at[k], tall }, { at.back() - at[k + 1u], tall } };
				}
				const Builder::Band band = { chart, at.back(), tall, &flat, true };
				b.face(r, &round, &band);
			}
		}
	}
	b.hidden = hidden;
	++b.shape;
	for (size_t k = 0; k + 1u < m; ++k) // how thick it is, at both ends
	{
		const V3 p = rows[0][k], q = rows[0][k + 1u], u = rows[n - 1u][k], v = rows[n - 1u][k + 1u], down = kUp * thick;
		b.face({ p - down, q - down, q, p });
		b.face({ v - down, u - down, u, v });
	}
	b.tint = kSeam;
	++b.shape;
	for (size_t i = 1; i + 1u < n; ++i)
	{
		b.hidden = hidden || (b.wear != Whole && i % 3u);
		for (size_t k = 0; k + 1u < m; ++k)
		{
			const V3 lift = kUp * 0.14f, half = { 0.0f, 0.3f, 0.0f }, p = rows[i][k] + lift, q = rows[i][k + 1u] + lift;
			b.face({ p - half, q - half, q + half, p + half });
		}
	}
	b.hidden = hidden;
}
// The dark edge of a shell, along a way; out: to its outer side.
void brim(Builder &b, const Ring &way, float out, float down, Tint paint = kSilverDark)
{
	b.tint = paint;
	std::vector<Ring> rings;
	for (size_t i = 0; i < way.size(); ++i)
	{
		const V3 t = unit(way[std::min(i + 1u, way.size() - 1u)] - way[i ? i - 1u : 0u]), side = unit(V3{ t.y, -t.x, 0.0f });
		const float s = side.x * way[i].x >= 0.0f ? 1.0f : -1.0f;
		const V3 o = side * (s * out), in = side * (s * -1.2f);
		rings.push_back({ way[i] + in + kUp * 0.3f, way[i] + o + kUp * 0.3f, way[i] + o * 0.6f - kUp * down });
	}
	++b.shape;
	for (size_t i = 0; i + 1u < rings.size(); ++i)
		for (size_t k = 0; k < 2u; ++k)
		{
			Ring f = { rings[i][k], rings[i][k + 1u], rings[i + 1u][k + 1u], rings[i + 1u][k] };
			const V3 out = k ? V3{ way[i].x, 0.0f, 0.0f } : kUp;
			if (dot(cross(f[1] - f[0], f[2] - f[0]), out) < 0.0f)
				std::reverse(f.begin(), f.end());
			b.face(f);
		}
}
// A wall of glass between two points on the ground: panes in rows, posts and rails; some lit by night.
void curtain(Builder &b, P2 from, P2 to, float z0, float z1, float w, float h, Tint glass, uint32_t lamps, float z2 = -1.0f)
{
	const V3 p = { from.x, from.y, 0.0f }, q = { to.x, to.y, 0.0f }, r = unit(q - p);
	const float wide = std::sqrt(dot(q - p, q - p));
	if (z2 < 0.0f)
		z2 = z1; // how high it is at the far end
	const WallSide s = { p, r, wide };
	b.tint = glass;
	++b.shape;
	b.face({ s.at(0.0f, z0), s.at(wide, z0), s.at(wide, z2), s.at(0.0f, z1) });
	const float low = std::min(z1, z2);
	const int across = std::max(static_cast<int>(wide / w + 0.5f), 1), up = static_cast<int>((low - z0) / h);
	const float step = wide / static_cast<float>(across);
	b.tint = kWhiteFrame;
	const bool hidden = b.hidden;
	for (int i = 0; i <= across; ++i)
	{
		const float a = step * static_cast<float>(i), top = z1 + (z2 - z1) * a / wide;
		b.hidden = hidden || (b.wear != Whole && i % 3); // (most of the posts are gone when it is damaged, and the lamps are out)
		sheet(b, s.at(a, (z0 + top) * 0.5f, 0.3f), r, kUp, 0.8f, top - z0);
	}
	b.hidden = hidden || b.wear != Whole;
	if (up > 0)
	{
		repeat(b, kUp * h, up);
		sheet(b, s.at(wide * 0.5f, z0 + h, 0.24f), r, kUp, wide, 0.5f);
	}
	Spots panes;
	for (int k = 0; k < up; ++k)
		for (int i = 0; i < across; ++i)
			if (((lamps * 97u + static_cast<uint32_t>(k) * 31u + static_cast<uint32_t>(i)) * 2654435761u >> 16) % 7u < 2u)
				panes.push_back({ step * (static_cast<float>(i) + 0.5f), z0 + h * (static_cast<float>(k) + 0.5f) });
	if (!panes.empty())
	{
		put(b, s, panes);
		b.tint = shade(glass, 1.35f); // these with a paler sky in them
		sheet(b, s.at(panes[0].x, panes[0].y, 0.06f), r, kUp, step - 0.7f, h - 0.5f);
		shining(b, { 0.86f, 0.95f, 1.0f }, [&] { sheet(b, s.at(panes[0].x, panes[0].y, 0.12f), r, kUp, step - 0.8f, h - 0.6f); });
	}
	b.hidden = hidden;
	b.use(glass);
}
// A white terrace: the wall round its edge and a floor, no wider than what is seen of it. Between the last and the first corner it is
// open, unless it goes all round. (Concrete: it still stands, straight, when the shells have come down.)
void terrace(Builder &b, const Line &plan, float z, float wide, float wall = 3.0f, bool round = false)
{
	const bool rooted = b.rooted;
	b.rooted = rooted && (b.wear == Whole || b.wear == Razed);
	const Line in = grown(plan, -0.9f), far = grown(plan, -wide);
	auto at = [](P2 p, float h) { return V3{ p.x, p.y, h }; };
	const size_t n = plan.size();
	++b.shape;
	for (size_t i = 0; i + (round ? 0u : 1u) < n; ++i)
	{
		const size_t j = (i + 1u) % n;
		b.tint = kTerrace;
		b.face({ at(plan[i], z - 2.2f), at(plan[j], z - 2.2f), at(plan[j], z + wall), at(plan[i], z + wall) });
		b.face({ at(plan[i], z + wall), at(plan[j], z + wall), at(in[j], z + wall), at(in[i], z + wall) });
		b.face({ at(in[j], z), at(in[i], z), at(in[i], z + wall), at(in[j], z + wall) });
		b.tint = shade(kTerrace, 0.82f);
		b.face({ at(in[i], z), at(in[j], z), at(far[j], z), at(far[i], z) });
		if (!round)
			b.face({ at(far[i], z - 2.2f), at(far[j], z - 2.2f), at(plan[j], z - 2.2f), at(plan[i], z - 2.2f) });
	}
	b.rooted = rooted;
}
void conventionCentre(Builder &b)
{
	begin(b);
	b.gives(30.0f, 60.0f, 34.0f);
	b.gives(-34.0f, -60.0f, 33.0f);
	b.gives(6.0f, -130.0f, 28.0f);
	b.gives(-60.0f, 100.0f, 28.0f);
	const Line sailWide = { { -180.0f, 5.0f }, { -173.0f, 29.0f }, { -160.0f, 41.0f }, { -145.0f, 51.0f }, { -109.0f, 65.0f }, { -22.0f, 48.0f }, { 27.0f, 21.0f }, { 59.5f, 0.6f } };
	const Line sailEdge = { { -180.0f, 108.0f }, { -173.0f, 100.0f }, { -160.0f, 91.0f }, { -145.0f, 82.0f }, { -109.0f, 66.0f }, { -22.0f, 92.0f }, { 27.0f, 106.0f }, { 59.5f, 113.4f } };
	const Line sailRidge = { { -180.0f, 109.0f }, { -160.0f, 114.0f }, { -130.0f, 116.0f }, { -20.0f, 116.2f }, { 59.5f, 114.0f } };
	auto sail = [&](float y, float s) { // s: -1 at the one edge, 0 on the ridge, 1 at the other
		const float e = between(sailEdge, y), t = std::fabs(s);
		return V3{ s * between(sailWide, y), y, e + (between(sailRidge, y) - e) * (1.0f - std::pow(t, 1.9f)) };
	};
	const Line gullWide = { { -24.0f, 46.0f }, { 0.0f, 60.0f }, { 40.0f, 66.0f }, { 110.0f, 67.0f }, { 165.0f, 62.0f } };
	auto gull = [&](float y, float s) { // two crests, a trough between
		const float t = std::fabs(s), w = between(gullWide, y), far = std::max((y - 120.0f) / 45.0f, 0.0f), rise = t < 0.7f ? 0.5f - 0.5f * std::cos(3.1415927f * t / 0.7f) : 1.0f - 0.62f * std::pow((t - 0.7f) / 0.3f, 2.0f);
		return V3{ s * w, y, 104.4f + 7.0f * rise - 5.0f * far * far };
	};
	const Line wingWide = { { -107.0f, 66.0f }, { -68.0f, 90.0f }, { 0.0f, 117.0f }, { 50.0f, 124.0f }, { 95.0f, 114.0f }, { 154.0f, 84.0f }, { 165.0f, 63.0f } };
	const Line wingRise = { { -107.0f, 3.0f }, { -68.0f, 16.0f }, { 0.0f, 25.0f }, { 50.0f, 26.0f }, { 95.0f, 25.0f }, { 154.0f, 16.0f }, { 165.0f, 10.0f } };
	auto wing = [&](float y, float s) { // s: 0 at its outer edge, 1 under the middle roof
		const float w = between(wingWide, y), in = std::min(between({ { 0.0f, 38.0f }, { 50.0f, 56.0f } }, y), w - 8.0f), t = std::min(s * 1.7f, 1.0f);
		return V3{ w + (in - w) * s, y, 65.6f + between(wingRise, y) * std::sin(1.5707963f * t) + 4.0f * s };
	};

	// The podium, the glass house on it, terraces along both sides and round the nose.
	const Line podium = { { 81.6f, -92.0f }, { 81.6f, 60.0f }, { 66.0f, 148.7f }, { -66.0f, 148.7f }, { -81.6f, 60.0f }, { -81.6f, -92.0f }, { -64.0f, -138.0f }, { -34.0f, -158.4f }, { 34.0f, -158.4f }, { 64.0f, -138.0f } };
	b.tint = shade(kTerrace, 0.7f);
	b.rooted = b.rooted && (b.wear == Whole || b.wear == Razed);
	b.loft({ flat(podium, -0.3f), flat(podium, 8.6f) }, false, false);
	b.use(kTerrace);
	b.rooted = true;
	terrace(b, podium, 10.8f, 23.0f, 2.6f, true);
	const Line core = { { 60.0f, -100.0f }, { 60.0f, 20.0f }, { 60.0f, 128.0f }, { 24.0f, 136.0f }, { -24.0f, 136.0f }, { -60.0f, 128.0f }, { -60.0f, 20.0f }, { -60.0f, -100.0f }, { -48.0f, -132.0f }, { -24.0f, -146.0f }, { 24.0f, -146.0f }, { 48.0f, -132.0f } };
	const float tops[12] = { 68.0f, 78.0f, 92.0f, 99.0f, 99.0f, 92.0f, 78.0f, 68.0f, 78.0f, 90.0f, 90.0f, 78.0f };
	for (size_t i = 0; i < core.size(); ++i)
	{
		const size_t j = (i + 1u) % core.size();
		if (i == 1u || i == 5u)
			continue; // behind the halls
		curtain(b, core[i], core[j], 10.8f, tops[i], 9.4f, 6.4f, kSeaPane, static_cast<uint32_t>(i) + 3u, tops[j]);
	}
	b.tint = kTerrace; // slim white shafts before the glass
	for (P2 p : { P2{ 25.0f, 137.0f }, P2{ -25.0f, 137.0f } })
		b.turned({ p.x, p.y, 10.0f }, { p.x, p.y, 97.0f }, { { 0.0f, 1.9f }, { 1.0f, 1.9f } }, 4);
	const float level[3] = { 25.0f, 37.6f, 50.2f };
	for (int i = 0; i < 3; ++i)
	{
		const float in = 2.0f * static_cast<float>(i);
		for (float s : { -1.0f, 1.0f })
		{
			Line side = { { s * 58.0f, -52.0f }, { s * (76.0f - in), -52.0f }, { s * (80.6f - in), -44.0f }, { s * (80.6f - in), 32.0f }, { s * 58.0f, 32.0f } };
			if (s < 0.0f)
				std::reverse(side.begin(), side.end());
			terrace(b, side, level[i], 11.0f);
		}
		if (i < 2)
			terrace(b, { { -66.0f + in, -96.0f }, { -66.0f + in, -104.0f }, { -56.0f + in, -138.0f + in }, { -28.0f, -154.0f + in }, { 28.0f, -154.0f + in }, { 56.0f - in, -138.0f + in }, { 66.0f - in, -104.0f }, { 66.0f - in, -96.0f } }, level[i], 12.0f);
		if (i < 2) // balconies in front
			terrace(b, { { 52.0f, 126.0f }, { 52.0f, 134.0f }, { 24.0f, 143.0f }, { -24.0f, 143.0f }, { -52.0f, 134.0f }, { -52.0f, 126.0f } }, level[i], 7.0f);
	}
	const bool rooted = b.rooted;
	b.rooted = rooted && (b.wear == Whole || b.wear == Razed);
	b.tint = kTerrace; // what holds the terraces up
	for (float s : { -1.0f, 1.0f })
	{
		b.stamps.clear();
		for (int i = 0; i < 5; ++i)
			b.stamps.push_back({ b.part, { 0.0f, 25.0f * static_cast<float>(i), 0.0f } });
		b.box(s * 74.6f - 1.0f, s * 74.6f + 1.0f, -46.0f, -44.0f, 10.0f, 74.0f);
		b.use(kTerrace);
		for (P2 p : { P2{ 60.0f, -104.0f }, P2{ 50.0f, -136.0f }, P2{ 23.0f, -149.0f } })
			b.box(s * p.x - 0.9f, s * p.x + 0.9f, p.y - 0.9f, p.y + 0.9f, 10.0f, 36.0f);
	}
	b.rooted = rooted;
	for (float s : { -1.0f, 1.0f })
	{
		// The halls of glass at the two front corners: high at the house, sloping outwards.
		const P2 plan[5] = { { 80.0f, 27.4f }, { 101.8f, 27.4f }, { 101.8f, 104.0f }, { 66.0f, 148.7f }, { 58.0f, 128.0f } };
		const float top[5] = { 74.0f, 50.0f, 50.0f, 74.0f, 80.0f };
		for (int i = 0; i < 4; ++i)
		{
			const P2 p = { plan[i].x * s, plan[i].y }, q = { plan[i + 1].x * s, plan[i + 1].y };
			if (s > 0.0f)
				curtain(b, p, q, 0.0f, top[i], 9.0f, 6.0f, kAirPane, static_cast<uint32_t>(i) + 21u, top[i + 1]);
			else
				curtain(b, q, p, 0.0f, top[i + 1], 9.0f, 6.0f, kAirPane, static_cast<uint32_t>(i) + 21u, top[i]);
		}
		b.tint = kAirPane; // its roof
		auto up = [&](P2 p, float z) { return V3{ p.x * s, p.y, z }; };
		auto lidOf = [&](Ring r) { if (s < 0.0f) std::reverse(r.begin(), r.end()); ++b.shape; b.face(r); };
		lidOf({ up(plan[1], 50.0f), up(plan[2], 50.0f), up({ 62.0f, 104.0f }, 80.0f), up({ 62.0f, 27.4f }, 80.0f) });
		lidOf({ up(plan[2], 50.0f), up(plan[3], 74.0f), up({ 62.0f, 104.0f }, 80.0f) });
		b.tint = kWhiteFrame;
		const bool hidden = b.hidden;
		for (int i = 0; i < 8; ++i)
		{
			const float y = 27.8f + 10.9f * static_cast<float>(i);
			++b.shape;
			const V3 p = { s * 101.8f, y, 50.3f }, q = { s * 62.0f, y, 80.3f }, w = kLeft * (0.5f * s);
			b.hidden = hidden || (b.wear != Whole && i % 3);
			b.face({ p - w, p + w, q + w, q - w });
		}
		b.hidden = hidden;
		bar(b, { s * 101.8f, 27.4f, 50.2f }, { s * 101.8f, 104.0f, 50.2f }, 0.7f);
		bar(b, { s * 101.8f, 104.0f, 50.2f }, { s * 66.0f, 148.7f, 74.2f }, 0.7f);
	}

	// The shells. First the two wings.
	const int across = 8;
	for (float s : { -1.0f, 1.0f })
	{
		std::vector<Ring> rows;
		Ring edge, strip;
		for (int i = 0; i <= 27; ++i)
		{
			const float y = -107.0f + 272.0f * static_cast<float>(i) / 27.0f;
			Ring r;
			for (int k = 0; k <= across; ++k)
			{
				V3 p = wing(y, static_cast<float>(k) / static_cast<float>(across));
				p.x *= s;
				r.push_back(p);
			}
			rows.push_back(r);
			edge.push_back(r[0]);
		}
		shell(b, rows, 3.0f);
		brim(b, edge, 1.0f, 5.4f);
		// The light along its edge.
		b.tint = { 0.88f, 0.88f, 0.90f, 0.3f };
		auto band = [&](float lift) {
			++b.shape;
			for (int i = 3; i < 22; ++i)
			{
				auto at = [&](int k, float t) { const float y = -107.0f + 272.0f * static_cast<float>(k) / 27.0f; V3 p = wing(y, t); p.x *= s; return p + kUp * lift; };
				Ring r = { at(i, 0.045f), at(i + 1, 0.045f), at(i + 1, 0.085f), at(i, 0.085f) };
				if (s < 0.0f)
					std::reverse(r.begin(), r.end());
				b.face(r);
			}
		};
		band(0.3f);
		shining(b, { 0.80f, 0.90f, 1.0f }, [&] { band(0.36f); });
	}
	// The dark lens under the middle roof, and the two fins behind it.
	for (float s : { -1.0f, 1.0f })
	{
		b.tint = kSilverDark;
		Ring top = { { s * 58.0f, -4.0f, 103.6f }, { s * 80.0f, 40.0f, 102.6f }, { s * 89.0f, 88.0f, 102.0f }, { s * 80.0f, 126.0f, 101.4f }, { s * 61.0f, 164.0f, 99.6f } };
		if (s < 0.0f)
			std::reverse(top.begin(), top.end());
		Ring low;
		for (V3 p : top)
			low.push_back({ p.x * 0.80f, p.y, p.z - 9.0f });
		b.loft({ low, top }, false);
		Ring fin = { { s * 62.0f, 160.0f, 93.0f }, { s * 23.0f, 187.0f, 84.0f }, { s * 9.0f, 163.0f, 92.0f } };
		if (s < 0.0f)
			std::reverse(fin.begin(), fin.end());
		Ring under;
		for (V3 p : fin)
			under.push_back(p - kUp * 2.4f);
		b.loft({ under, fin }, false);
	}
	{ // the middle roof, folded like a gull
		std::vector<Ring> rows;
		Ring left, right, front;
		for (int i = 0; i <= 20; ++i)
		{
			const float y = -24.0f + 189.0f * static_cast<float>(i) / 20.0f;
			Ring r;
			for (int k = 0; k <= 18; ++k)
				r.push_back(gull(y, -1.0f + static_cast<float>(k) / 9.0f));
			rows.push_back(r);
			right.push_back(r.back());
			left.push_back(r.front());
			front = r;
		}
		shell(b, rows, 2.6f);
		brim(b, left, 0.6f, 3.4f);
		brim(b, right, 0.6f, 3.4f);
		for (float s : { -1.0f, 1.0f })
		{
			auto quad = [&](float y0, float s0, float y1, float s1, float y2, float s2, float y3, float s3, float lift) {
				Ring r = { gull(y0, s * s0), gull(y1, s * s1), gull(y2, s * s2), gull(y3, s * s3) };
				for (V3 &p : r)
					p = p + kUp * lift;
				if (s < 0.0f)
					std::reverse(r.begin(), r.end());
				b.face(r);
			};
			auto dashes = [&](float lift) {
				++b.shape;
				for (int i = 0; i < 9; ++i)
				{
					const float y = 4.0f + 17.4f * static_cast<float>(i);
					quad(y, 0.955f, y + 14.0f, 0.955f, y + 14.0f, 0.895f, y, 0.895f, lift);
				}
			};
			b.tint = { 0.90f, 0.90f, 0.92f, 0.3f };
			dashes(0.35f);
			shining(b, { 0.80f, 0.90f, 1.0f }, [&] { dashes(0.41f); });
			b.tint = kSeam;
			++b.shape;
			for (int i = 0; i < 6; ++i) // openings that let the air out, askew
			{
				const float y = 30.0f + 19.0f * static_cast<float>(i);
				quad(y, 0.80f, y + 3.2f, 0.80f, y + 12.8f, 0.62f, y + 9.6f, 0.62f, 0.3f);
			}
		}
	}
	{ // the great sail in front of it all, its tip over the middle roof
		std::vector<Ring> rows;
		Ring left, right;
		const float y[26] = { -180.0f, -177.0f, -173.0f, -166.5f, -160.0f, -152.5f, -145.0f, -136.0f, -127.0f, -118.0f, -109.0f, -98.0f, -87.0f, -76.0f, -65.0f, -54.0f, -43.0f, -32.0f, -21.0f, -10.0f, 1.0f, 12.0f, 23.0f, 34.0f, 46.0f, 59.5f };
		for (float at : y)
		{
			Ring r;
			for (int k = 0; k <= 16; ++k)
				r.push_back(sail(at, -1.0f + static_cast<float>(k) / 8.0f));
			rows.push_back(r);
			left.push_back(r.front());
			right.push_back(r.back());
		}
		shell(b, rows, 2.4f);
		brim(b, left, 0.5f, 3.0f);
		brim(b, right, 0.5f, 3.0f);
		b.tint = kSilverDark; // four slots at either side of the nose
		for (float s : { -1.0f, 1.0f })
			for (float at : { -168.0f, -156.0f, -143.0f, -129.0f })
			{
				Ring r = { sail(at - 4.6f, s * 0.90f), sail(at + 1.4f, s * 0.93f), sail(at + 4.6f, s * 0.86f), sail(at - 1.4f, s * 0.83f) };
				for (V3 &p : r)
					p = p + kUp * 0.35f;
				if (dot(cross(r[1] - r[0], r[2] - r[0]), kUp) < 0.0f)
					std::reverse(r.begin(), r.end());
				++b.shape;
				b.face(r);
			}
	}

	{
		const ByMen men(b);
		const Aside aside(b);
		b.on("HOUSECOLOR01", "HOUSECOLOR01", "SCAFFOLD");
		b.tint = kTeam;
		b.loft({ flat(grown(podium, 0.3f), 4.4f), flat(grown(podium, 0.5f), 4.5f), flat(grown(podium, 0.5f), 7.6f), flat(grown(podium, 0.3f), 7.7f) }, false, false);
	}
	for (float s : { -1.0f, 1.0f })
	{
		sandbags(b, { s * 27.0f, 62.0f, 109.0f }, { s * 27.0f, 88.0f, 109.0f });
		for (int i = 0; i < 3; ++i)
			coils(b, { { s * (79.4f - 2.0f * static_cast<float>(i)), -44.0f, level[i] + 3.0f }, { s * (79.4f - 2.0f * static_cast<float>(i)), 26.0f, level[i] + 3.0f } }, 4.0f);
	}
	coils(b, { { -33.0f, -157.0f, 13.4f }, { 33.0f, -157.0f, 13.4f } }, 4.0f);
	const char *const first[3] = { "HOUSECOLOR04", "HOUSECOLOR02", "HOUSECOLOR03" }, *const second[3] = { "HOUSECOLOR05", "HOUSECOLOR06", "HOUSECOLOR07" };
	flagOn(b, { 0.6f, 82.7f, 105.0f }, first, "MESH02", 31.0f);
	flagOn(b, { 0.6f, -158.9f, 112.6f }, second, "MESH03", 27.0f);
}
}

const std::vector<Design> &designsTownsAmerica()
{
	static const std::vector<Design> s_designs = {
		bright(1.30f, { "cmamhome1", {}, {}, {}, villa, false, true, 2048u }),
		bright(1.27f, { "cmamhome2", {}, {}, {}, clapboardHouse, false, true, 2048u }),
		bright(0.80f, { "cbamershp1", {}, {}, {}, officeShop, false, true, 2048u }),
		bright(0.92f, { "cbamershp2", {}, {}, {}, bankShop, false, true, 2048u }),
		bright(1.33f, { "cmfastfoo", {}, {}, {}, burgerBar, false, true, 2048u }),
		bright(1.17f, { "cmamgasst", {}, {}, {}, highwayFuel, false, true, 2048u }),
		bright(0.98f, { "cbgassttn", {}, {}, {}, oldFuel, false, true, 2048u }),
		bright(1.03f, { "cbdriveine", {}, {}, {}, driveInGate, false, true, 2048u }),
		bright(1.28f, { "cbdriveinf", {}, {}, {}, driveInScreen, false, true, 4096u }),
		bright(0.72f, { "cbdriveinm", {}, {}, {}, driveInSign, false, true, 2048u }),
		bright(0.82f, { "cbdriveinp", {}, {}, {}, driveInSpeaker, false, true, 256u }),
		bright(1.19f, { "cbdriveins", {}, {}, {}, driveInSnacks, false, true, 2048u }),
		bright(1.13f, { "cbhigh01", {}, {}, {}, ribbonOffices, false, true, 2048u }),
		bright(1.18f, { "cbhigh01_tr", { "cbhigh01_trd" }, {}, {}, [](Builder &b) { lawns(b, -32.6f, 34.8f, -22.4f, 23.8f, 1.8f, false); }, false, true, 1024u }),
		bright(1.16f, { "cbhigh02", {}, {}, {}, shadedTower, false, true, 2048u }),
		bright(1.43f, { "cbhigh02_tr", { "cbhigh02_trd" }, {}, {}, [](Builder &b) { lawns(b, -39.1f, 39.1f, -38.2f, 38.6f, 2.4f, true); }, false, true, 1024u }),
		bright(1.02f, { "cbetvstat", {}, {}, {}, tvStation, false, true, 2048u }),
		bright(1.40f, { "cbstadside", {}, {}, {}, standSide, false, true, 2048u }),
		bright(1.37f, { "cbstadend", {}, {}, {}, standCorner, false, true, 2048u }),
		bright(1.11f, { "cbstadgate", {}, {}, {}, standGate, false, true, 2048u }),
		bright(1.10f, { "cbstadfield", {}, {}, {}, pitch, false, true, 4096u }),
		bright(0.87f, { "cbstadgoal", {}, {}, {}, goal, false, true, 512u }),
		bright(1.11f, { "cbstadlight", {}, {}, {}, floodlight, false, true, 1024u }),
		bright(0.91f, { "cmoceancen", {}, {}, {}, conventionCentre, false, true, 4096u }),
	};
	return s_designs;
}

}
}
}
