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

// FILE: FamModelKitChina.h //////////////////////////////////////////////////////
// Fire & Manoeuvre: what China's structures are put together from; see FamModel.h. Footings of
// field stone, cream plaster over them with small barred windows, roofs of broad brown planks with
// horned ridges and a strip in the team's colour, palings, red banners, green seals with a star.
/////////////////////////////////////////////////////////////////////////////////
#pragma once

#include "FamModelKitBuildings.h"

// GeneralsX @feature Jarrod Strachan 23/12/2026 New models: China's way of building.
namespace GeneralsX
{
namespace Graphics
{
namespace FamModel
{
const Tint kFieldStone = { 0.56f, 0.44f, 0.27f, 0.88f, 0.0f, Stone, 0.25f, 0.20f, 0.14f }, kGreyStone = { 0.46f, 0.45f, 0.42f, 0.88f, 0.0f, Stone, 0.24f, 0.235f, 0.22f },
	kPlaster = { 0.76f, 0.71f, 0.59f, 0.85f, 0.0f, Plaster, 0.50f, 0.36f, 0.25f, 2.3f }, kPlasterClean = { 0.76f, 0.71f, 0.59f, 0.85f, 0.0f, Plaster },
	kRoofBoards = { 0.40f, 0.27f, 0.19f, 0.82f, 0.0f, Boards }, kRoofEdge = { 0.52f, 0.39f, 0.28f, 0.8f, 0.0f, Smooth }, kYard = { 0.40f, 0.395f, 0.345f, 0.9f, 0.0f, Ground }, kFlagstone = { 0.50f, 0.495f, 0.44f, 0.88f, 0.0f, Concrete },
	kPaling = { 0.55f, 0.48f, 0.37f, 0.9f, 0.0f, Wood }, kSealGreen = { 0.19f, 0.27f, 0.11f, 0.75f, 0.0f, Smooth }, kSealRed = { 0.60f, 0.06f, 0.045f, 0.6f, 0.0f, Smooth }, kGold = { 0.88f, 0.66f, 0.16f, 0.42f, 0.0f, Smooth },
	kHorn = { 0.74f, 0.55f, 0.20f, 0.45f, 0.25f }, kChinaIron = { 0.36f, 0.365f, 0.38f, 0.5f, 0.5f }, kChinaTin = { 0.45f, 0.455f, 0.48f, 0.5f, 0.3f, Scrap, 0.36f, 0.22f, 0.13f }, kGreenPaint = { 0.27f, 0.34f, 0.20f, 0.6f, 0.0f, Smooth },
	kDoorGreen = { 0.30f, 0.37f, 0.27f, 0.6f, 0.0f, Smooth };

inline void beginChina(Builder &b)
{
	b.metre = 0.11f;
	b.plates = 1.25f;
	b.on("BODY");
}
// Corners of something with n sides round a point, a flat side to the front; r: to the middle of a side.
inline Line around(float x, float y, float r, int n = 8, float turn = 0.0f)
{
	Line l;
	const float k = r / std::cos(3.1415927f / static_cast<float>(n));
	for (int i = 0; i < n; ++i)
	{
		const float a = 6.2831853f * (static_cast<float>(i) - 0.5f) / static_cast<float>(n) + turn * 0.0174533f;
		l.push_back({ x + k * std::cos(a), y + k * std::sin(a) });
	}
	return l;
}
// A plan grown outwards by so much, round its middle (for what is near round or square).
inline Line grown(const Line &plan, float by)
{
	P2 m = { 0.0f, 0.0f };
	for (P2 p : plan) { m.x += p.x / static_cast<float>(plan.size()); m.y += p.y / static_cast<float>(plan.size()); }
	Line out;
	const size_t n = plan.size();
	for (size_t i = 0; i < n; ++i)
	{
		const P2 a = plan[(i + n - 1) % n], c = plan[i], e = plan[(i + 1) % n];
		auto away = [](P2 from, P2 to) { const float dx = to.x - from.x, dy = to.y - from.y, l = std::max(std::sqrt(dx * dx + dy * dy), 1e-5f); return P2{ dy / l, -dx / l }; };
		const P2 u = away(a, c), v = away(c, e);
		const float k = by / std::max(1.0f + u.x * v.x + u.y * v.y, 0.3f);
		out.push_back({ c.x + (u.x + v.x) * k, c.y + (u.y + v.y) * k });
	}
	return out;
}
// Walls: field stones below, battered a little, a ledge, plaster above. z: ground, where the plaster begins, the top.
inline void walls(Builder &b, const Line &plan, float z0, float z1, float z2, Tint stone = kFieldStone, Tint plaster = kPlaster)
{
	if (z1 > z0)
	{
		b.tint = stone;
		b.loft({ flat(grown(plan, 1.5f), z0 - 0.3f), flat(grown(plan, 0.75f), z1) }, false);
		b.tint = kRoofEdge;
		b.tint.r = 0.58f; b.tint.g = 0.53f; b.tint.b = 0.42f; b.tint.kind = Concrete;
		b.loft({ flat(grown(plan, 1.05f), z1 - 0.15f), flat(grown(plan, 1.05f), z1 + 0.3f), flat(grown(plan, 0.1f), z1 + 0.55f) }, true, false);
	}
	if (z2 > z1)
	{
		b.tint = plaster;
		b.loft({ flat(plan, z1), flat(plan, z2) }, false);
	}
}
// A small window: a dark frame of wood, a sill, bars across.
inline void barred(Builder &b, V3 at, V3 right, float w = 2.8f, float h = 3.1f)
{
	const V3 out = unit(cross(right, kUp));
	b.tint = { 0.25f, 0.17f, 0.13f, 0.7f, 0.0f, Smooth };
	b.plaque(at, right, kUp, w + 0.9f, h + 0.9f, 0.28f, 0.1f);
	b.plaque(at - kUp * (h * 0.5f + 0.5f), right, kUp, w + 1.4f, 0.4f, 0.6f, 0.1f);
	b.tint = kGlass;
	b.plaque(at + out * 0.28f, right, kUp, w, h, 0.05f);
	lit(b, at + out * 0.3f, right, kUp, w * 0.94f, h * 0.94f);
	b.tint = { 0.33f, 0.24f, 0.18f, 0.7f, 0.0f, Smooth };
	for (float z : { -0.22f, 0.12f })
		b.plaque(at + out * 0.3f + kUp * (z * h), right, kUp, w, 0.26f, 0.18f);
	b.plaque(at + out * 0.3f, right, kUp, 0.26f, h, 0.2f);
}
// The same at several places, each step further.
inline void barredRow(Builder &b, V3 at, V3 right, V3 step, int n, float w = 2.8f, float h = 3.1f)
{
	const std::vector<Stamp> was = b.stamps;
	b.stamps.clear();
	for (int i = 0; i < n; ++i)
		b.stamps.push_back({ b.part, b.turnedTo(step * static_cast<float>(i)) });
	barred(b, at, right, w, h);
	b.stamps = was;
}
// An iron door with a lattice, in a frame of timber on a stone sill. at: the middle of its foot.
inline void ironDoor(Builder &b, V3 at, V3 right, float w, float h, Tint leaf = kDoorGreen)
{
	const V3 out = unit(cross(right, kUp)), r = unit(right);
	b.tint = kRoofEdge;
	b.plaque(at + kUp * (h * 0.5f), right, kUp, w + 1.7f, h + 1.2f, 0.45f, 0.12f);
	b.tint = kGrille;
	b.plaque(at + kUp * (h * 0.5f) + out * 0.42f, right, kUp, w, h, 0.05f);
	b.tint = leaf;
	const int n = std::max(static_cast<int>(std::lround(w / 1.5f)), 2), m = std::max(static_cast<int>(std::lround(h / 1.7f)), 3);
	const std::vector<Stamp> was = b.stamps;
	auto many = [&](V3 step, int count) {
		std::vector<Stamp> all;
		for (int i = 0; i < count; ++i)
			for (const Stamp &s : was)
				all.push_back({ s.part, s.move + b.turnedTo(step * static_cast<float>(i)), s.flip });
		b.stamps = all;
	};
	many(r * (w / static_cast<float>(n)), n + 1);
	b.plaque(at + out * 0.45f - r * (w * 0.5f) + kUp * (h * 0.5f), right, kUp, 0.34f, h, 0.28f, 0.06f);
	many(kUp * (h / static_cast<float>(m)), m + 1);
	b.plaque(at + out * 0.45f, right, kUp, w, 0.34f, 0.22f, 0.06f);
	b.stamps = was;
	b.plaque(at + out * 0.45f + kUp * (h * 0.24f), right, kUp, w * 0.92f, h * 0.44f, 0.12f, 0.05f);
}
// What roofs end in at the corners: a curved horn. way: outwards, level.
inline void horn(Builder &b, V3 at, V3 way, float size = 1.0f)
{
	way = unit(way);
	const V3 side = unit(cross(kUp, way));
	auto ring = [&](float out, float z, float w, float h) {
		const V3 c = at + way * (out * size) + kUp * (z * size);
		return Ring{ c - side * (w * size) - kUp * (h * size), c + side * (w * size) - kUp * (h * size), c + side * (w * 0.6f * size) + kUp * (h * size), c - side * (w * 0.6f * size) + kUp * (h * size) };
	};
	b.tint = kHorn;
	b.block({ ring(-1.0f, 0.0f, 0.55f, 0.5f), ring(0.8f, 0.05f, 0.55f, 0.55f), ring(2.2f, 0.7f, 0.42f, 0.42f), ring(3.0f, 1.9f, 0.26f, 0.28f), ring(3.2f, 3.0f, 0.08f, 0.1f) });
}
// A lantern hanging from a point: red, lit at night.
inline void lantern(Builder &b, V3 at, float size = 1.0f)
{
	b.tint = kChinaIron;
	bar(b, at, at - kUp * (0.9f * size), 0.08f * size);
	b.tint = kSealRed;
	b.turned(at - kUp * (0.8f * size), at - kUp * (3.0f * size), { { 0.0f, 0.35f * size }, { 0.12f, 0.5f * size }, { 0.3f, 0.95f * size }, { 0.7f, 0.95f * size }, { 0.88f, 0.5f * size }, { 1.0f, 0.35f * size } }, 8);
	b.tint = kGold;
	b.turned(at - kUp * (2.95f * size), at - kUp * (3.9f * size), { { 0.0f, 0.3f * size }, { 0.25f, 0.2f * size }, { 1.0f, 0.26f * size } }, 6);
	for (V3 right : { kLeft, kRight, kFore, kAft })
		lit(b, at - kUp * (1.9f * size) + unit(cross(right, kUp)) * (0.98f * size), right, kUp, 0.7f * size, 0.9f * size);
}
// A pitched roof of planks along x, with gables of plaster; the ridge capped in the team's colour.
// half: from the ridge to the walls; over: how far the eaves stand out; z: the walls' top, rise: to the ridge.
inline void gable(Builder &b, float x0, float x1, float y, float half, float z, float rise, float over = 2.4f, float ends = 1.8f, Tint gables = kPlaster, bool horns = true)
{
	const float slope = rise / half, t = 0.9f, eave = half + over, ez = z - over * slope;
	b.tint = gables;
	b.beam({ { y - half, z - 0.1f }, { y + half, z - 0.1f }, { y, z + rise - 0.05f } }, x0, x1);
	for (float side : { -1.0f, 1.0f })
	{
		// The slope in three lengths of roof, its lower edge upturned a little.
		auto rib = [&](float x) {
			Ring r = { { x, y, z + rise }, { x, y + side * half * 0.6f, z + rise * 0.4f }, { x, y + side * (eave - 1.2f), ez + 1.2f * slope }, { x, y + side * eave, ez + 0.75f * slope }, { x, y + side * eave, ez + 0.75f * slope + t }, { x, y + side * (eave - 1.2f), ez + 1.2f * slope + t }, { x, y + side * half * 0.6f, z + rise * 0.4f + t }, { x, y, z + rise + t } };
			return r;
		};
		b.tint = kRoofBoards;
		b.block({ rib(x0 - ends), rib(x1 + ends) });
		b.tint = kRoofEdge; // boards along the eaves and the verges
		const V3 e0 = { x0 - ends - 0.2f, y + side * (eave + 0.05f), ez + 0.75f * slope + 0.35f }, e1 = { x1 + ends + 0.2f, e0.y, e0.z };
		b.block({ { e0 - kUp * 0.65f, e0 + V3{ 0.0f, side * 0.4f, -0.65f }, e0 + V3{ 0.0f, side * 0.4f, 0.75f }, e0 + kUp * 0.75f }, { e1 - kUp * 0.65f, e1 + V3{ 0.0f, side * 0.4f, -0.65f }, e1 + V3{ 0.0f, side * 0.4f, 0.75f }, e1 + kUp * 0.75f } });
		for (float x : { x0 - ends, x1 + ends })
		{
			const float w = x < x0 ? -0.45f : 0.45f;
			auto verge = [&](float d, float up) { const V3 p = { x, y + side * d, up }; return Ring{ p - kUp * 0.35f, p + V3{ w, 0.0f, -0.35f }, p + V3{ w, 0.0f, t + 0.3f }, p + kUp * (t + 0.3f) }; };
			b.block({ verge(0.0f, z + rise), verge(half * 0.6f, z + rise * 0.4f), verge(eave - 1.2f, ez + 1.2f * slope), verge(eave, ez + 0.75f * slope) });
			if (horns)
			{
				horn(b, { x, y + side * eave, ez + 0.75f * slope + 0.6f }, { 0.0f, side, 0.0f }, 0.8f);
				b.tint = kRoofEdge;
			}
		}
	}
	b.tint = kTeam; // the ridge
	b.beam({ { y - 1.35f, z + rise + t * 0.2f }, { y + 1.35f, z + rise + t * 0.2f }, { y + 0.85f, z + rise + t + 0.85f }, { y - 0.85f, z + rise + t + 0.85f } }, x0 - ends - 0.3f, x1 + ends + 0.3f, 0.12f);
	if (horns)
	{
		horn(b, { x0 - ends - 0.2f, y, z + rise + t + 0.3f }, kAft);
		horn(b, { x1 + ends + 0.2f, y, z + rise + t + 0.3f }, kFore);
	}
}
// The same along y: turns the drawing about, so that its x runs along y. Call level() after it.
inline void alongY(Builder &b, V3 at = { 0.0f, 0.0f, 0.0f }) { b.aim(at, 0.0f, 90.0f); }
// A roof of planks sloping on every side of a plan to a smaller one (top: nothing but a point),
// ribs on its corners, the team's strip round its foot. over: how far its eaves stand out.
inline void hipped(Builder &b, const Line &plan, float z, float rise, float over, const Line &top, bool team = true, Tint boards = kRoofBoards)
{
	const Line eave = grown(plan, over);
	const float t = 0.7f;
	P2 m = { 0.0f, 0.0f };
	const Line &to = top.empty() ? plan : top;
	for (P2 p : to) { m.x += p.x / static_cast<float>(to.size()); m.y += p.y / static_cast<float>(to.size()); }
	b.tint = boards;
	auto upper = [&](size_t i) { return top.empty() ? V3{ m.x, m.y, z + rise } : V3{ top[i].x, top[i].y, z + rise }; };
	const size_t n = plan.size();
	for (size_t i = 0; i < n; ++i)
	{
		const P2 p = eave[i], q = eave[(i + 1) % n];
		++b.shape;
		if (top.empty())
			b.face({ { p.x, p.y, z + t }, { q.x, q.y, z + t }, upper(i) });
		else
			b.face({ { p.x, p.y, z + t }, { q.x, q.y, z + t }, upper((i + 1) % n), upper(i) });
	}
	b.tint = kRoofEdge; // under the eaves
	b.loft({ flat(plan, z - 0.9f), flat(eave, z - 0.35f), flat(eave, z + t) }, false, false);
	for (size_t i = 0; i < n; ++i) // the ribs
		bar(b, V3{ eave[i].x, eave[i].y, z + t }, upper(i) + kUp * 0.1f, 0.42f);
	b.tint = team ? kTeam : kRoofEdge;
	const Line one = grown(eave, 0.45f);
	b.loft({ flat(eave, z - 0.55f), flat(one, z - 0.45f), flat(one, z + t + 0.35f), flat(grown(eave, -0.1f), z + t + 0.45f), flat(grown(eave, -0.5f), z + t + 0.05f) }, false, false);
}
// A green seal: a star in a wreath.
inline void seal(Builder &b, V3 at, V3 right, V3 up, float r, Tint field = kSealGreen, Tint sign = kGold)
{
	const V3 out = unit(cross(right, up)), x = unit(right), y = unit(up);
	Line disc, inner;
	for (int i = 0; i < 16; ++i)
	{
		const float a = 0.3926991f * static_cast<float>(i);
		disc.push_back({ r * std::cos(a), r * std::sin(a) });
	}
	b.tint = field;
	b.plaque(at, right, up, disc, 0.22f, 0.06f);
	b.tint = sign;
	++b.shape;
	for (int i = 0; i < 14; ++i) // leaves
	{
		const float a = 1.5707963f + 0.32f + (6.2831853f - 0.64f) * static_cast<float>(i) / 13.0f, q = r * 0.80f, l = r * 0.135f;
		const V3 c = at + out * 0.27f + x * (q * std::cos(a)) + y * (q * std::sin(a)), way = x * -std::sin(a) + y * std::cos(a), off = x * std::cos(a) + y * std::sin(a);
		b.face({ c - way * l, c + off * (l * 0.62f), c + way * l, c - off * (l * 0.62f) });
	}
	b.starOn(at + out * 0.2f, right, up, r * 0.55f, 0.12f);
}
// Strokes of a sign, in a square of 1: from, to.
struct Stroke { float x0, y0, x1, y1; };
inline void sign(Builder &b, V3 at, V3 right, V3 up, float size, char which)
{
	static const std::vector<Stroke> work = { { -0.36f, 0.36f, 0.36f, 0.36f }, { 0.0f, 0.36f, 0.0f, -0.36f }, { -0.44f, -0.36f, 0.44f, -0.36f } }, person = { { 0.02f, 0.44f, -0.42f, -0.42f }, { -0.02f, 0.12f, 0.44f, -0.42f } },
		great = { { -0.42f, 0.14f, 0.42f, 0.14f }, { 0.0f, 0.46f, -0.40f, -0.44f }, { 0.0f, 0.10f, 0.42f, -0.44f } }, middle = { { -0.36f, 0.22f, 0.36f, 0.22f }, { -0.36f, 0.22f, -0.36f, -0.14f }, { 0.36f, 0.22f, 0.36f, -0.14f }, { -0.36f, -0.14f, 0.36f, -0.14f }, { 0.0f, 0.46f, 0.0f, -0.46f } },
		strength = { { -0.40f, 0.16f, 0.36f, 0.16f }, { 0.36f, 0.16f, 0.28f, -0.40f }, { 0.28f, -0.40f, 0.10f, -0.32f }, { 0.0f, 0.44f, -0.36f, -0.42f } }, above = { { 0.0f, 0.42f, 0.0f, -0.36f }, { 0.0f, 0.08f, 0.32f, 0.08f }, { -0.44f, -0.36f, 0.44f, -0.36f } },
		soldier = { { -0.42f, 0.14f, 0.42f, 0.14f }, { 0.0f, 0.46f, 0.0f, -0.36f }, { -0.30f, -0.36f, 0.30f, -0.36f } }, sky = { { -0.34f, 0.36f, 0.34f, 0.36f }, { -0.42f, 0.04f, 0.42f, 0.04f }, { 0.0f, 0.36f, -0.38f, -0.44f }, { 0.0f, 0.02f, 0.42f, -0.44f } };
	const std::vector<Stroke> &s = which == 'w' ? work : which == 'p' ? person : which == 'g' ? great : which == 'm' ? middle : which == 's' ? strength : which == 'a' ? above : which == 'o' ? soldier : sky;
	const V3 x = unit(right) * size, y = unit(up) * size, out = unit(cross(right, up)) * 0.05f;
	++b.shape;
	for (const Stroke &k : s) // drawn with a brush: broad where it begins
	{
		const V3 p = at + x * k.x0 + y * k.y0 + out, q = at + x * k.x1 + y * k.y1 + out, way = unit(q - p), over = unit(cross(unit(cross(right, up)), way)) * (size * 0.075f);
		b.face({ p - over * 1.15f, q - over * 0.8f, q + over * 0.8f, p + over * 1.15f });
	}
}
// A red banner with signs in gold, from left to right or, if it is taller than wide, downwards.
// w work, p people, g great, m middle, s strength, a above, o soldier, k sky.
inline void slogan(Builder &b, V3 at, V3 right, V3 up, float w, float h, const char *signs, Tint field = kSealRed)
{
	const V3 out = unit(cross(right, up));
	b.tint = field;
	b.plaque(at, right, up, w, h, 0.16f, 0.04f);
	b.tint = kGold;
	const float n = static_cast<float>(std::char_traits<char>::length(signs)), size = std::min(std::min(w, h) * 0.78f, std::max(w, h) * 0.92f / n);
	for (int i = 0; signs[i] != '\0'; ++i)
	{
		const float k = (static_cast<float>(i) + 0.5f) / n - 0.5f;
		sign(b, at + out * 0.17f + (w > h ? unit(right) * (k * w * 0.94f) : unit(up) * (-k * h * 0.94f)), right, up, size, signs[i]);
	}
	b.shape++;
	const V3 x = unit(right) * (w * 0.5f - 0.18f), y = unit(up) * (h * 0.5f - 0.18f), o = at + out * 0.2f; // a line round it
	for (float s : { -1.0f, 1.0f })
	{
		b.face({ o - x + y * s - unit(up) * 0.09f, o + x + y * s - unit(up) * 0.09f, o + x + y * s + unit(up) * 0.09f, o - x + y * s + unit(up) * 0.09f });
		b.face({ o + x * s - y - unit(right) * 0.09f, o + x * s - y + unit(right) * 0.09f, o + x * s + y + unit(right) * 0.09f, o + x * s + y - unit(right) * 0.09f });
	}
}
// Cloth hung on three joints, one below or beyond the other: red with a star, or a field and its star.
// from: its upper corner at the pole, across: along the pole's rail or away from the pole, along: from joint to joint.
inline void hanging(Builder &b, V3 from, V3 across, V3 along, const char *const joint[3], Tint cloth = kSealRed, Tint mark = kGold)
{
	const Aside aside(b);
	const V3 n = unit(cross(across, along)) * 0.06f, step = along * (1.0f / 3.0f);
	for (int i = 0; i < 3; ++i)
	{
		b.on(joint[i], joint[i]);
		b.tint = cloth;
		const V3 a = from + step * static_cast<float>(i), c = a + step;
		b.block({ { a - n, a + across - n, a + across + n, a + n }, { c - n, c + across - n, c + across + n, c + n } });
	}
	b.on(joint[1], joint[1]);
	b.tint = mark;
	const V3 m = from + across * 0.5f + along * 0.5f;
	const float r = std::min(std::sqrt(dot(across, across)), std::sqrt(dot(step, step))) * 0.44f;
	const V3 up = std::fabs(unit(along).z) > 0.6f ? kUp : unit(across).z > 0.0f ? across : across * -1.0f;
	V3 right = unit(cross(up, n));
	b.starOn(m + n * 0.9f, right, up, r, 0.05f);
	b.starOn(m - n * 0.9f, right * -1.0f, up, r, 0.05f);
}
// Palings of split logs, no two of a height, on two rails.
inline void palings(Builder &b, V3 from, V3 to, float h = 10.5f)
{
	const V3 d = to - from;
	const float length = std::sqrt(dot(d, d)), w = 1.15f;
	const V3 way = d * (1.0f / length), out = unit(cross(way, kUp));
	const int n = std::max(static_cast<int>(std::lround(length / w)), 1);
	const std::vector<Stamp> was = b.stamps;
	for (int kind = 0; kind < 5; ++kind)
	{
		std::vector<Stamp> all;
		for (int i = 0; i < n; ++i)
			if ((i * 7 + i / 5) % 5 == kind)
				all.push_back({ b.part, b.turnedTo(way * (length * (static_cast<float>(i) + 0.5f) / static_cast<float>(n))) });
		if (all.empty())
			continue;
		b.stamps = all;
		const float t = h * (0.86f + 0.035f * static_cast<float>((kind * 3) % 5)), lean = 0.25f * static_cast<float>(kind - 2) * 0.5f, k = 0.5f * w * (0.92f + 0.05f * static_cast<float>(kind & 1));
		b.tint = kPaling;
		const float shade = 0.80f + 0.1f * static_cast<float>((kind * 2) % 5);
		b.tint.r *= shade; b.tint.g *= shade; b.tint.b *= shade;
		auto ring = [&](float z, float s, float q) { const V3 c = from + kUp * z + way * (q * z / h); return Ring{ c - way * (k * s) - out * 0.12f, c + out * (0.45f * s), c + way * (k * s) - out * 0.12f, c - out * (0.45f * s) }; };
		b.block({ ring(-0.2f, 1.0f, lean), ring(t - 1.1f, 0.94f, lean), ring(t, 0.16f, lean) }, false);
	}
	b.stamps = was;
	b.tint = { 0.38f, 0.30f, 0.21f, 0.85f, 0.0f, Wood };
	for (float z : { 0.27f, 0.72f })
	{
		const V3 a = from - out * 0.55f + kUp * (h * z), c = to - out * 0.55f + kUp * (h * z);
		b.block({ { a - kUp * 0.35f, a - kUp * 0.35f - out * 0.4f, a + kUp * 0.35f - out * 0.4f, a + kUp * 0.35f }, { c - kUp * 0.35f, c - kUp * 0.35f - out * 0.4f, c + kUp * 0.35f - out * 0.4f, c + kUp * 0.35f } });
	}
}
// Large flagstones in a row, cut by hand: corners rounded, no two alike.
inline void flagstones(Builder &b, V3 from, V3 step, int n, float w, float d, float z, float h = 0.35f)
{
	const std::vector<Stamp> was = b.stamps;
	for (int kind = 0; kind < 3; ++kind)
	{
		std::vector<Stamp> all;
		for (int i = kind; i < n; i += 3)
			all.push_back({ b.part, b.turnedTo(step * static_cast<float>(i)) });
		if (all.empty())
			continue;
		b.stamps = all;
		const float s = 0.93f + 0.03f * static_cast<float>(kind), x = w * 0.5f * s, y = d * 0.5f * (1.89f - s), c = std::min(w, d) * (0.15f + 0.03f * static_cast<float>(kind));
		b.tint = kFlagstone;
		const float shade = 0.92f + 0.07f * static_cast<float>(kind);
		b.tint.r *= shade; b.tint.g *= shade; b.tint.b *= shade;
		const Line plan = { { from.x - x + c, from.y - y }, { from.x + x - c * 0.7f, from.y - y }, { from.x + x, from.y - y + c * 0.8f }, { from.x + x, from.y + y - c }, { from.x + x - c, from.y + y }, { from.x - x + c * 0.8f, from.y + y }, { from.x - x, from.y + y - c * 0.7f }, { from.x - x, from.y - y + c } };
		b.plate(plan, z - 0.1f, z + h, 0.22f);
	}
	b.stamps = was;
}

}
}
}
