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

// FILE: FamModelKitTowns.h /////////////////////////////////////////////////////////
// Fire & Manoeuvre: what the towns of all countries are put together from: walls with their
// windows, shops, signs, awnings, roofs and what stands on them, and what soldiers bring when
// they move in.
/////////////////////////////////////////////////////////////////////////////////
#pragma once

#include "FamModelKitGLA.h"

// GeneralsX @feature Jarrod Strachan 24/12/2026 New models: the towns' way of building.
namespace GeneralsX
{
namespace Graphics
{
namespace FamModel
{
const Tint kPane = { 0.16f, 0.185f, 0.215f, 0.10f }, kTealPane = { 0.24f, 0.35f, 0.345f, 0.10f }, kLilacPane = { 0.35f, 0.35f, 0.42f, 0.12f }, kBlackFrame = { 0.085f, 0.085f, 0.085f, 0.6f, 0.0f, Plaster }, kWhiteFrame = { 0.60f, 0.61f, 0.58f, 0.6f, 0.0f, Plaster }, kGreenFrame = { 0.10f, 0.155f, 0.12f, 0.6f, 0.0f, Plaster },
	kBlind = { 0.52f, 0.47f, 0.45f, 0.85f }, kNailed = { 0.50f, 0.355f, 0.165f, 0.85f, 0.0f, Wood }, kFanCase = { 0.42f, 0.36f, 0.275f, 0.6f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.35f }, kGreyCase = { 0.42f, 0.44f, 0.45f, 0.5f, 0.2f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f }, kBlueTin = { 0.165f, 0.195f, 0.235f, 0.45f, 0.3f, Sheet },
	kDirtyConcrete = { 0.43f, 0.40f, 0.35f, 0.9f, 0.0f, Concrete }, kGravel = { 0.18f, 0.195f, 0.18f, 0.95f, 0.0f, Earth }, kBrownRoof = { 0.31f, 0.28f, 0.215f, 0.95f, 0.0f, Deck }, kGreyRoof = { 0.33f, 0.335f, 0.32f, 0.95f, 0.0f, Deck }, kCream = { 0.70f, 0.67f, 0.61f, 0.85f, 0.0f, Smooth }, kScaffold = { 0.10f, 0.10f, 0.105f, 0.6f, 0.0f, Plaster },
	kRedTiles = { 0.37f, 0.19f, 0.175f, 0.75f, 0.0f, Tiles }, kTealTiles = { 0.18f, 0.32f, 0.31f, 0.65f, 0.0f, Tiles };

// ---- What the towns are put together from ----

// One of a building's walls: its foot on the left, as seen from outside, and the way to the right.
struct WallSide
{
	V3 from, right;
	float width;
	V3 out() const { return unit(cross(right, kUp)); }
	V3 at(float across, float z, float off = 0.0f) const { return from + right * across + kUp * z + out() * off; }
};
enum Facing { Front, Left, Back, Right };
inline WallSide sideOf(Facing f, float x0, float x1, float y0, float y1)
{
	if (f == Front)
		return { { x1, y0, 0.0f }, kOnFront, y1 - y0 };
	if (f == Left)
		return { { x1, y1, 0.0f }, kOnLeft, x1 - x0 };
	if (f == Back)
		return { { x0, y1, 0.0f }, kOnBack, y1 - y0 };
	return { { x0, y0, 0.0f }, kFore, x1 - x0 };
}
using Spots = std::vector<P2>; // on a wall: how far to the right, how high
inline Spots grid(const std::vector<float> &across, const std::vector<float> &up)
{
	Spots all;
	for (float z : up)
		for (float a : across)
			all.push_back({ a, z });
	return all;
}
const uint32_t kAll = 0xffffffffu;
// What follows is drawn at the first of these spots and appears at those whose bit is set.
inline void put(Builder &b, const WallSide &s, const Spots &at, uint32_t which = kAll)
{
	b.stamps.clear();
	for (size_t i = 0; i < at.size(); ++i)
		if ((which >> (i % 32u)) & 1u)
			b.stamps.push_back({ b.part, b.turnedTo(s.right * (at[i].x - at[0].x) + kUp * (at[i].y - at[0].y)) });
}
inline void repeat(Builder &b, V3 step, int n)
{
	b.stamps.clear();
	for (int i = 0; i < n; ++i)
		b.stamps.push_back({ b.part, b.turnedTo(step * static_cast<float>(i)) });
}
inline void sheet(Builder &b, V3 at, V3 right, V3 up, float w, float h)
{
	const V3 r = unit(right) * (w * 0.5f), u = unit(up) * (h * 0.5f);
	++b.shape;
	b.face({ at - r - u, at + r - u, at + r + u, at - r + u });
}
// While it lives, what is drawn is only there when soldiers are in the building, and throws no shade on it.
struct ByMen
{
	Builder &b;
	bool was, loose;
	explicit ByMen(Builder &of) : b(of), was(of.hidden), loose(of.loose) { b.hidden = was || !b.manned; b.loose = true; }
	~ByMen() { b.hidden = was; b.loose = loose; }
	ByMen(const ByMen &) = delete;
	ByMen &operator=(const ByMen &) = delete;
};
// What draw() draws shines by night in this colour; where the place was hit most of it is dead.
template <class F> inline void shining(Builder &b, V3 color, F draw)
{
	const Aside aside(b);
	const V3 ax = b.ax, ay = b.ay, az = b.az, origin = b.origin;
	const std::vector<Stamp> stamps = b.stamps;
	b.on("LIGHTS", "", nullptr, Light);
	b.ax = ax; b.ay = ay; b.az = az; b.origin = origin;
	const int part = b.part;
	b.stamps = stamps;
	for (Stamp &s : b.stamps)
		s.part = part;
	b.tint = { color.x, color.y, color.z, 0.9f, 0.0f, Glow };
	const bool was = b.hidden;
	const int nth = b.chart % 7;
	b.hidden = was || (b.wear == Damaged && nth < 4) || (b.wear == Ruined && nth < 6);
	draw();
	b.hidden = was;
}

// Windows of one kind on a wall: a frame, the glass, posts and rails, a sill. lamps, blinds: at which of them.
struct Pane { float w, h; int posts, rails; Tint frame = kBlackFrame, glass = kPane; float sill = 0.45f; };
inline void glaze(Builder &b, const WallSide &s, const Spots &at, const Pane &p, uint32_t lamps = kAll, uint32_t blinds = 0u, Tint blind = kBlind)
{
	const V3 o = s.at(at[0].x, at[0].y), out = s.out();
	put(b, s, at);
	b.tint = p.frame;
	b.plaque(o, s.right, kUp, p.w + 0.9f, p.h + 0.9f, 0.3f);
	if (p.sill > 0.0f)
		b.plaque(o - kUp * (p.h * 0.5f + 0.5f), s.right, kUp, p.w + 1.7f, 0.55f, 0.3f + p.sill);
	b.tint = p.glass;
	sheet(b, o + out * 0.33f, s.right, kUp, p.w, p.h);
	b.tint = p.frame;
	for (int i = 1; i <= p.posts; ++i)
		b.plaque(o + out * 0.3f + s.right * (p.w * (static_cast<float>(i) / static_cast<float>(p.posts + 1) - 0.5f)), s.right, kUp, 0.36f, p.h, 0.24f);
	for (int i = 1; i <= p.rails; ++i)
		b.plaque(o + out * 0.3f + kUp * (p.h * (static_cast<float>(i) / static_cast<float>(p.rails + 1) - 0.5f)), s.right, kUp, p.w, 0.36f, 0.2f);
	if (blinds != 0u)
	{
		put(b, s, at, blinds);
		b.tint = blind;
		if (!b.stamps.empty())
			sheet(b, o + out * 0.37f + kUp * (p.h * 0.24f), s.right, kUp, p.w * 0.96f, p.h * 0.5f);
	}
	put(b, s, at, lamps);
	if (!b.stamps.empty())
		lit(b, o + out * 0.36f, s.right, kUp, p.w * 0.97f, p.h * 0.96f);
	b.use(b.tint);
}
// Planks nailed over them by the soldiers: three, never quite level; flat: all one way.
inline void nailed(Builder &b, const WallSide &s, const Spots &at, float w, float h, uint32_t which = kAll)
{
	const ByMen men(b);
	put(b, s, at, which);
	b.tint = kNailed;
	const V3 o = s.at(at[0].x, at[0].y, 0.5f), out = s.out();
	const float way = (b.chart & 1) ? 1.0f : -1.0f, tilt[3] = { 0.16f * way, -0.24f * way, 0.09f * way }, up[3] = { 0.30f, 0.0f, -0.32f };
	for (int i = 0; i < 3 && !b.stamps.empty(); ++i)
		b.plaque(o + out * (0.12f * static_cast<float>(i)) + kUp * (h * up[i]), unit(s.right + kUp * tilt[i]), unit(kUp - s.right * tilt[i]), w * 0.94f + 1.4f, std::min(h * 0.24f, 1.5f), 0.2f);
	b.use(b.tint);
}
// Stones that stand out of a rough wall, in four sizes and tones, n in all, strewn over w times h round that middle.
inline void roughStones(Builder &b, V3 at, V3 right, V3 up, float w, float h, int n, Tint stone, float size = 1.0f)
{
	static const P2 sizes[4] = { { 3.4f, 1.6f }, { 2.4f, 1.3f }, { 4.4f, 1.9f }, { 2.9f, 1.8f } };
	const bool was = b.loose;
	b.loose = true; // (one in the lee of another would darken all of its kind)
	right = unit(right);
	up = unit(up);
	auto part = [](float x) { return x - std::floor(x); };
	for (int k = 0; k < 4; ++k)
	{
		V3 first;
		b.stamps.clear();
		for (int i = k; i < n; i += 4)
		{
			const float a = (part(0.754878f * static_cast<float>(i) + 0.31f) - 0.5f) * (w - sizes[k].x * size), z = (part(0.569840f * static_cast<float>(i) + 0.17f) - 0.5f) * (h - sizes[k].y * size);
			const V3 p = right * a + up * z;
			if (b.stamps.empty())
				first = p;
			b.stamps.push_back({ b.part, b.turnedTo(p - first) });
		}
		const float tone = 0.86f + 0.13f * static_cast<float>(k);
		b.tint = { stone.r * tone, stone.g * tone, stone.b * tone, 0.9f, 0.0f, Plaster };
		if (!b.stamps.empty())
			b.plaque(at + first, right, up, sizes[k].x * size, sizes[k].y * size, (0.35f + 0.1f * static_cast<float>(k)) * size, 0.18f * size);
	}
	b.use(stone);
	b.loose = was;
}
// Where the plaster has come off and the bricks show.
inline void bareBricks(Builder &b, const WallSide &s, const Spots &at)
{
	put(b, s, at);
	b.tint = { 0.36f, 0.25f, 0.20f, 0.92f, 0.0f, Brick, 0.42f, 0.38f, 0.34f };
	const V3 o = s.at(at[0].x, at[0].y, 0.09f);
	static const Line rim = { { -2.9f, -1.2f }, { -1.3f, -1.0f }, { -0.6f, -1.7f }, { 0.9f, -0.5f }, { 2.4f, -0.3f }, { 2.9f, 1.4f }, { 1.2f, 1.2f }, { 0.3f, 2.0f }, { -0.9f, 0.9f }, { -2.5f, 0.6f } };
	Ring patch;
	for (P2 p : rim)
		patch.push_back(o + s.right * p.x + kUp * p.y);
	++b.shape;
	b.face(patch);
	b.use(b.tint);
}
// The front of a shop: a low wall, a door of glass in one of its panes, wares behind the others.
inline void shop(Builder &b, const WallSide &s, float a0, float a1, float z0, float z1, int panes, int door = -1, Tint frame = kBlackFrame, V3 light = { 1.0f, 0.90f, 0.62f }, Tint glass = kPane)
{
	const float w = a1 - a0, h = z1 - z0, m = (a0 + a1) * 0.5f, step = w / static_cast<float>(panes), low = z0 + h * 0.2f;
	b.tint = frame;
	b.plaque(s.at(m, (z0 + z1) * 0.5f), s.right, kUp, w + 1.0f, h + 0.8f, 0.35f);
	b.tint = glass;
	sheet(b, s.at(m, (low + z1) * 0.5f, 0.38f), s.right, kUp, w, z1 - low);
	b.tint = frame;
	repeat(b, s.right * step, panes + 1);
	b.plaque(s.at(a0, (z0 + z1) * 0.5f, 0.35f), s.right, kUp, 0.45f, h, 0.3f);
	b.use(frame);
	b.plaque(s.at(m, z0 + h * 0.80f, 0.35f), s.right, kUp, w, 0.35f, 0.25f);
	static const Tint wares[4] = { { 0.42f, 0.18f, 0.13f, 0.6f, 0.0f, Smooth }, { 0.46f, 0.38f, 0.19f, 0.6f, 0.0f, Smooth }, { 0.21f, 0.32f, 0.21f, 0.6f, 0.0f, Smooth }, { 0.42f, 0.41f, 0.38f, 0.6f, 0.0f, Smooth } };
	const int n = panes * 3;
	for (int k = 0; k < 4; ++k) // in rows behind the glass
	{
		b.stamps.clear();
		for (int i = 0; i < n; ++i)
			if ((i * 3 + i / 4) % 4 == k && i / 3 != door)
				b.stamps.push_back({ b.part, b.turnedTo(s.right * (w * static_cast<float>(i) / static_cast<float>(n))) });
		b.tint = wares[k];
		const float tall = h * (0.16f + 0.05f * static_cast<float>(k));
		if (!b.stamps.empty())
			b.plaque(s.at(a0 + w * 0.5f / static_cast<float>(n), low + tall * 0.5f + 0.2f, 0.36f), s.right, kUp, step * 0.25f, tall, 0.09f);
	}
	b.use(frame);
	if (door >= 0)
	{
		const float x = a0 + step * (static_cast<float>(door) + 0.5f);
		b.plaque(s.at(x, z0 + h * 0.4f, 0.35f), s.right, kUp, step * 0.9f, h * 0.8f, 0.2f);
		b.tint = glass;
		sheet(b, s.at(x, z0 + h * 0.46f, 0.58f), s.right, kUp, step * 0.66f, h * 0.56f);
		b.tint = kSteel;
		b.plaque(s.at(x + step * 0.36f, z0 + h * 0.4f, 0.55f), s.right, kUp, 0.25f, h * 0.2f, 0.25f);
	}
	shining(b, light, [&] { sheet(b, s.at(m, (low + z1) * 0.5f, 0.48f), s.right, kUp, w * 0.98f, (z1 - low) * 0.96f); });
}
// A canopy on a wall between a0 and a1 in n stripes of two colours. way: from the wall outwards (how far, how high), ending in its hem.
inline void canopy(Builder &b, const WallSide &s, float a0, float a1, const Line &way, int n, Tint one, Tint two)
{
	const float w = (a1 - a0) / static_cast<float>(n);
	auto ring = [&](float a) {
		Ring r;
		for (P2 p : way)
			r.push_back(s.at(a, p.y, p.x));
		for (size_t i = way.size(); i-- > 0u;)
			r.push_back(s.at(a, way[i].y - (i + 1u < way.size() ? 0.35f : 0.0f), std::max(way[i].x - 0.2f, 0.0f)));
		return r;
	};
	std::vector<Ring> piece = { ring(a0), ring(a0 + w) };
	Builder::orient(piece);
	for (int k = 0; k < 2; ++k)
	{
		b.stamps.clear();
		for (int i = k; i < n; i += 2)
			b.stamps.push_back({ b.part, b.turnedTo(s.right * (w * static_cast<float>(i))) });
		b.tint = k ? two : one;
		if (!b.stamps.empty())
			b.loft(piece, false, false);
	}
	b.use(one);
	for (float a : { a0, a1 }) // its ends
	{
		Ring r;
		for (P2 p : way)
			r.push_back(s.at(a, p.y, p.x));
		r.push_back(s.at(a, way.back().y, 0.0f));
		++b.shape;
		b.face(r);
		b.face(Ring(r.rbegin(), r.rend()));
	}
	b.tint = kIron; // the rods that hold it
	for (float a : { a0 + 0.3f, a1 - 0.3f })
		bar(b, s.at(a, way.back().y + 0.2f, 0.1f), s.at(a, way.back().y + 0.2f, way.back().x - 0.2f), 0.13f);
}
inline Line sloping(float z, float drop, float reach, float from = 0.0f) { return { { from, z }, { reach, z - drop }, { reach + 0.05f, z - drop - 1.1f } }; }
inline Line barrel(float z, float drop, float reach)
{
	Line l;
	for (int i = 0; i <= 5; ++i)
	{
		const float a = 1.5707963f * static_cast<float>(i) / 5.0f;
		l.push_back({ reach * std::sin(a), z - drop * (1.0f - std::cos(a)) });
	}
	return l;
}

// Signs of the towns' own: strokes in a square of 1. H roof, B gate, O sun, T table, F tree, C comb, Z bolt, X star, W water; small letters: those of sign().
inline void glyph(Builder &b, V3 at, V3 right, V3 up, float size, char which)
{
	if (which >= 'a' && which <= 'z')
	{
		sign(b, at, right, up, size, which);
		return;
	}
	static const std::vector<Stroke> roof = { { -0.44f, 0.08f, 0.0f, 0.44f }, { 0.0f, 0.44f, 0.44f, 0.08f }, { -0.30f, 0.05f, -0.30f, -0.42f }, { 0.30f, 0.05f, 0.30f, -0.42f }, { -0.30f, -0.18f, 0.30f, -0.18f } },
		gate = { { -0.42f, 0.42f, -0.42f, -0.10f }, { -0.06f, 0.42f, -0.06f, -0.10f }, { -0.42f, 0.14f, -0.06f, 0.14f }, { -0.42f, -0.10f, -0.06f, -0.10f }, { 0.24f, 0.44f, 0.24f, -0.44f }, { 0.24f, 0.10f, 0.46f, 0.10f } },
		sun = { { -0.32f, 0.12f, -0.10f, 0.38f }, { -0.10f, 0.38f, 0.12f, 0.12f }, { 0.12f, 0.12f, -0.10f, -0.12f }, { -0.10f, -0.12f, -0.32f, 0.12f }, { 0.36f, 0.42f, 0.36f, -0.20f }, { -0.40f, -0.38f, 0.42f, -0.38f } },
		table = { { -0.44f, 0.24f, 0.44f, 0.24f }, { 0.0f, 0.46f, 0.0f, 0.24f }, { -0.26f, 0.24f, -0.30f, -0.44f }, { 0.26f, 0.24f, 0.30f, -0.44f }, { -0.26f, -0.10f, 0.26f, -0.10f } },
		tree = { { 0.0f, 0.46f, 0.0f, -0.46f }, { 0.0f, 0.30f, -0.40f, 0.02f }, { 0.0f, 0.30f, 0.40f, 0.02f }, { 0.0f, -0.02f, -0.30f, -0.32f }, { 0.0f, -0.02f, 0.30f, -0.32f } },
		comb = { { -0.42f, 0.42f, 0.42f, 0.42f }, { -0.40f, 0.42f, -0.40f, -0.02f }, { 0.0f, 0.42f, 0.0f, -0.02f }, { 0.40f, 0.42f, 0.40f, -0.02f }, { -0.42f, -0.36f, 0.42f, -0.36f } },
		bolt = { { -0.38f, 0.38f, 0.30f, 0.38f }, { 0.30f, 0.38f, -0.32f, -0.12f }, { -0.32f, -0.12f, 0.40f, -0.12f }, { 0.40f, -0.12f, 0.02f, -0.46f } }, star = { { -0.38f, 0.30f, 0.38f, -0.44f }, { 0.38f, 0.30f, -0.38f, -0.44f }, { -0.42f, 0.44f, 0.42f, 0.44f }, { 0.0f, 0.44f, 0.0f, -0.06f } },
		water = { { -0.44f, 0.20f, -0.16f, 0.38f }, { -0.16f, 0.38f, 0.12f, 0.20f }, { 0.12f, 0.20f, 0.44f, 0.38f }, { -0.44f, -0.30f, -0.16f, -0.12f }, { -0.16f, -0.12f, 0.12f, -0.30f }, { 0.12f, -0.30f, 0.44f, -0.12f } };
	const std::vector<Stroke> &s = which == 'H' ? roof : which == 'B' ? gate : which == 'O' ? sun : which == 'T' ? table : which == 'F' ? tree : which == 'C' ? comb : which == 'Z' ? bolt : which == 'X' ? star : water;
	const V3 x = unit(right) * size, y = unit(up) * size, out = unit(cross(right, up));
	++b.shape;
	for (const Stroke &k : s)
	{
		const V3 p = at + x * k.x0 + y * k.y0 + out * 0.05f, q = at + x * k.x1 + y * k.y1 + out * 0.05f, way = unit(q - p) * (size * 0.05f), over = unit(cross(out, way)) * (size * 0.085f);
		b.face({ p - way - over, q + way - over, q + way + over, p - way + over });
	}
}
inline void writing(Builder &b, V3 at, V3 right, V3 up, float w, float h, const char *text)
{
	const float n = static_cast<float>(std::char_traits<char>::length(text)), size = std::min(std::min(w, h) * 0.84f, std::max(w, h) * 0.94f / n);
	for (int i = 0; text[i] != '\0'; ++i)
	{
		const float k = (static_cast<float>(i) + 0.5f) / n - 0.5f;
		glyph(b, at + (w > h ? unit(right) * (k * w * 0.96f) : unit(up) * (-k * h * 0.96f)), right, up, size, text[i]);
	}
}
// How a sign shines at night: not at all, its writing, or all of it.
enum Shines { Dead, Neon, Lantern };
struct Board { float w, h; Tint field, edge, ink; const char *text; Shines shines = Lantern; float deep = 0.6f; };
inline void board(Builder &b, V3 at, V3 right, V3 up, const Board &s)
{
	const V3 out = unit(cross(right, up)), o = at + out * (s.deep + 0.1f);
	Tint edge = s.edge, field = s.field;
	edge.kind = field.kind = Plaster; // (metal that is painted would chip to white all along its rim)
	b.tint = edge;
	b.plaque(at, right, up, s.w, s.h, s.deep);
	const float rim = std::min(std::min(s.w, s.h) * 0.09f, 0.7f);
	b.tint = field;
	b.plaque(at + out * s.deep, right, up, s.w - rim * 2.0f, s.h - rim * 2.0f, 0.1f);
	b.tint = s.ink;
	writing(b, o, right, up, s.w - rim * 2.0f, s.h - rim * 2.0f, s.text);
	auto bright = [](const Tint &t) { const float k = 1.0f / std::max({ t.r, t.g, t.b, 0.25f }); return V3{ t.r * k, t.g * k, t.b * k }; };
	if (s.shines == Lantern)
		shining(b, bright(s.field) * 0.85f, [&] { sheet(b, o + out * 0.08f, right, up, s.w - rim * 2.0f, s.h - rim * 2.0f); });
	if (s.shines != Dead)
		shining(b, s.shines == Neon ? bright(s.ink) : V3{ s.ink.r, s.ink.g, s.ink.b }, [&] { writing(b, o + out * 0.08f, right, up, s.w - rim * 2.0f, s.h - rim * 2.0f, s.text); });
}
// One that stands out from a wall and is read from both sides. at: its middle; way: out from the wall.
inline void hungOut(Builder &b, V3 at, V3 way, const Board &s)
{
	board(b, at, unit(way), kUp, s);
	board(b, at, unit(way) * -1.0f, kUp, s);
	b.tint = kScaffold;
	for (float z : { -0.32f, 0.32f })
		bar(b, at + kUp * (s.h * z) - unit(way) * (s.w * 0.5f + 1.2f), at + kUp * (s.h * z) - unit(way) * (s.w * 0.45f), 0.22f);
}

// ---- On the roofs ----

// Walls of a building with a roof sunk behind a parapet, capped.
inline void walled(Builder &b, const Line &plan, float z0, float z1, Tint wall, Tint roof, Tint cap, float sink = 1.6f, float thick = 1.2f)
{
	b.tint = wall;
	b.loft({ flat(plan, z0), flat(plan, z1 - 0.7f) }, false, false);
	b.tint = cap;
	b.loft({ flat(plan, z1 - 0.8f), flat(grown(plan, 0.45f), z1 - 0.7f), flat(grown(plan, 0.45f), z1), flat(grown(plan, -thick), z1), flat(grown(plan, -thick), z1 - sink) }, false, false);
	b.tint = roof;
	++b.shape;
	b.face(flat(grown(plan, -thick), z1 - sink));
}
// Coolers in a row: a long case, a fan in its top for each. at: a lower corner; along, and to the left of it, it stands.
inline void fans(Builder &b, V3 at, V3 along, int n, float size, float h, Tint body = kFanCase)
{
	along = unit(along);
	const V3 over = cross(kUp, along), l = along * (size * static_cast<float>(n)), w = over * size;
	b.tint = body;
	const Ring foot = { at, at + l, at + l + w, at + w };
	Ring top;
	for (V3 p : foot)
		top.push_back(p + kUp * h);
	b.block({ foot, top }, false, true);
	b.louvre(at + l * 0.5f + kUp * (h * 0.5f), along, kUp, size * static_cast<float>(n) * 0.86f, h * 0.55f, 3, 0.2f);
	b.louvre(at + l * 0.5f + w + kUp * (h * 0.5f), along * -1.0f, kUp, size * static_cast<float>(n) * 0.86f, h * 0.55f, 3, 0.2f);
	repeat(b, along * size, n);
	const V3 c = at + along * (size * 0.5f) + w * 0.5f + kUp * h;
	const float r = size * 0.42f;
	b.tint = { body.r * 1.25f, body.g * 1.25f, body.b * 1.25f, 0.5f, 0.1f, Smooth };
	b.turned(c - kUp * 0.1f, c + kUp * 0.6f, { { 0.0f, r }, { 1.0f, r }, { 1.0f, r * 0.8f }, { 0.2f, r * 0.8f } }, 10, false);
	b.tint = kBore;
	++b.shape;
	Ring disc;
	for (P2 p : around(0.0f, 0.0f, r * 0.8f, 8))
		disc.push_back(c + kUp * 0.08f + V3{ p.x, p.y, 0.0f });
	b.face(disc);
	b.tint = kSteel;
	++b.shape;
	for (int i = 0; i < 4; ++i)
	{
		const float a = 1.5707963f * static_cast<float>(i) + 0.4f;
		auto p = [&](float t, float k, float z) { return c + V3{ r * k * std::cos(a + t), r * k * std::sin(a + t), z }; };
		b.face({ p(-0.5f, 0.2f, 0.14f), p(-0.4f, 0.76f, 0.14f), p(0.4f, 0.76f, 0.4f), p(0.5f, 0.2f, 0.4f) });
	}
	b.use(body);
}
// A duct lying on a roof, in lengths with collars, its mouth turned down.
inline void duct(Builder &b, V3 from, V3 to, float w, float h, Tint tin = kBlueTin)
{
	const V3 way = unit(to - from), over = cross(kUp, way) * (w * 0.5f);
	const float length = std::sqrt(dot(to - from, to - from));
	auto ring = [&](V3 p, float z0, float z1, float g) { return Ring{ p - over * g + kUp * z0, p + over * g + kUp * z0, p + over * g + kUp * z1, p - over * g + kUp * z1 }; };
	b.tint = tin;
	b.block({ ring(from, 0.2f, h, 1.0f), ring(to, 0.2f, h, 1.0f), ring(to + way * (h * 0.9f), 0.0f, h * 0.25f, 1.0f) }, true, true);
	b.tint = kGreyCase;
	const int n = std::max(static_cast<int>(length / 4.5f), 1);
	repeat(b, way * (length / static_cast<float>(n)), n + 1);
	b.block({ ring(from, 0.0f, h + 0.25f, 1.12f), ring(from + way * 0.45f, 0.0f, h + 0.25f, 1.12f) });
	b.use(tin);
}
// A roof light: a pyramid of glass on a curb.
inline void rooflight(Builder &b, float x, float y, float z, float w, float d, float h)
{
	b.tint = kGreyCase;
	b.plate(rect(x - w * 0.5f, x + w * 0.5f, y - d * 0.5f, y + d * 0.5f), z, z + 0.9f, 0.15f);
	const Ring foot = rectAt(x - w * 0.44f, x + w * 0.44f, y - d * 0.44f, y + d * 0.44f, z + 0.9f);
	const V3 top = { x, y, z + 0.9f + h };
	b.tint = { 0.38f, 0.42f, 0.50f, 0.12f };
	auto sides = [&](float up) { ++b.shape; for (size_t i = 0; i < 4u; ++i) b.face({ foot[i] + kUp * up, foot[(i + 1u) % 4u] + kUp * up, top + kUp * up }); };
	sides(0.0f);
	shining(b, { 1.0f, 0.92f, 0.70f }, [&] { sides(0.08f); });
	b.tint = kWhiteTin;
	for (V3 p : foot)
		bar(b, p, top, 0.16f);
}
inline void aerial(Builder &b, V3 at, float h, V3 along = kLeft)
{
	b.tint = kSteel;
	bar(b, at, at + kUp * h, 0.17f);
	const V3 way = cross(kUp, along);
	bar(b, at + kUp * (h * 0.95f) - way * (h * 0.22f), at + kUp * (h * 0.95f) + way * (h * 0.22f), 0.12f);
	for (int i = 0; i < 4; ++i)
	{
		const V3 c = at + kUp * (h * 0.95f) + way * (h * (0.13f * static_cast<float>(i) - 0.19f));
		const float w = h * (0.22f - 0.035f * static_cast<float>(i));
		bar(b, c - along * w, c + along * w, 0.1f);
	}
}
// A dish for the television, on a wall or a roof, looking that way and up.
inline void saucer(Builder &b, V3 at, V3 way, float r)
{
	const V3 to = unit(unit(way) + kUp * 0.5f);
	b.tint = kIron;
	bar(b, at - kUp * (r * 1.2f), at, 0.16f);
	b.tint = { 0.60f, 0.59f, 0.55f, 0.55f, 0.0f, Smooth };
	b.turned(at, at + to * (r * 0.4f), { { -0.1f, 0.0f }, { 0.25f, r * 0.62f }, { 1.0f, r }, { 1.0f, r * 0.96f }, { 0.35f, r * 0.58f }, { 0.05f, 0.0f } }, 10, false);
	b.tint = kIron;
	bar(b, at, at + to * (r * 0.95f), 0.1f);
}
// A water tank on legs with a lid.
inline void tank(Builder &b, float x, float y, float z, float r, float h, float legs, Tint skin)
{
	b.tint = kIron;
	for (float i : { -0.62f, 0.62f })
		for (float j : { -0.62f, 0.62f })
			bar(b, { x + r * i, y + r * j, z }, { x + r * i, y + r * j, z + legs + 0.1f }, 0.22f);
	b.tint = skin;
	const float at = z + legs;
	b.turned({ x, y, at }, { x, y, at + h }, { { 0.0f, r }, { 0.05f, r * 1.05f }, { 0.1f, r }, { 0.44f, r }, { 0.48f, r * 1.05f }, { 0.52f, r }, { 0.84f, r }, { 0.86f, r * 1.08f }, { 1.0f, r * 0.3f } }, 12);
}
// The washing: a line between two points, things on it.
inline void washing(Builder &b, V3 from, V3 to, int n)
{
	b.tint = kIron;
	bar(b, from, to, 0.07f);
	static const Tint dyes[4] = { { 0.60f, 0.58f, 0.54f, 0.95f }, { 0.42f, 0.17f, 0.15f, 0.95f }, { 0.24f, 0.32f, 0.42f, 0.95f }, { 0.52f, 0.43f, 0.24f, 0.95f } };
	const V3 way = to - from, w = way * (0.36f / static_cast<float>(n)), t = unit(cross(way, kUp)) * 0.08f;
	for (int i = 0; i < n; ++i)
	{
		const V3 c = from + way * ((static_cast<float>(i) + 0.5f) / static_cast<float>(n));
		const float h = 1.8f + 0.5f * static_cast<float>((i * 2) % 3);
		b.tint = dyes[(i * 3 + 1) % 4];
		b.block({ { c - w - t, c + w - t, c + w + t, c - w + t }, { c - w - t - kUp * h, c + w - t - kUp * h, c + w + t - kUp * h, c - w + t - kUp * h } });
	}
}

// ---- On the walls ----

// Boxes that cool a room, under or beside its window.
inline void aircons(Builder &b, const WallSide &s, const Spots &at)
{
	put(b, s, at);
	const V3 o = s.at(at[0].x, at[0].y);
	b.tint = { 0.56f, 0.55f, 0.50f, 0.55f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.35f };
	b.plaque(o, s.right, kUp, 3.4f, 2.3f, 1.7f, 0.12f);
	b.tint = kGrille;
	Line disc;
	for (P2 p : around(-0.6f, 0.0f, 0.85f, 8))
		disc.push_back(p);
	b.plaque(o + s.out() * 1.7f, s.right, kUp, disc, 0.06f);
	b.tint = kIron;
	for (float x : { -1.2f, 1.2f })
		bar(b, o + s.right * x - kUp * 2.2f, o + s.right * x - kUp * 1.2f + s.out() * 1.5f, 0.12f);
	b.use(b.tint);
}
// A tray of concrete that stands out: a balcony, with its floor inside.
inline void tray(Builder &b, const Line &plan, float z, float h, Tint wall, Tint floor, float thick = 0.9f, float lean = 0.0f)
{
	b.tint = wall;
	b.loft({ flat(plan, z), flat(grown(plan, lean), z + h), flat(grown(plan, lean - thick), z + h), flat(grown(plan, -thick), z + 0.9f) }, true, false);
	b.tint = floor;
	++b.shape;
	b.face(flat(grown(plan, -thick), z + 1.0f));
}
inline void rails(Builder &b, V3 from, V3 to, float h, int posts, Tint iron = kScaffold, float r = 0.16f)
{
	b.tint = iron;
	for (float z : { 0.5f, 1.0f })
		bar(b, from + kUp * (h * z), to + kUp * (h * z), r);
	repeat(b, (to - from) * (1.0f / static_cast<float>(posts - 1)), posts);
	bar(b, from, from + kUp * h, r);
	b.use(iron);
}
// Of a fire escape: a landing of gratings on brackets, and a flight of steps from one height to another.
inline void landing(Builder &b, const WallSide &s, float a0, float a1, float z, float reach, Tint iron)
{
	b.grating(s.at(a0, z, 0.0f), s.at(a0, z, reach), s.at(a1, z, reach), s.at(a1, z, 0.0f));
	b.tint = iron;
	for (float o : { 0.2f, reach })
		b.plaque(s.at((a0 + a1) * 0.5f, z - 0.2f, o - 0.2f), s.right, kUp, a1 - a0, 0.55f, 0.3f);
	rails(b, s.at(a0, z, reach), s.at(a1, z, reach), 3.6f, 5, iron);
	for (float a : { a0, a1 })
	{
		bar(b, s.at(a, z + 3.6f, 0.0f), s.at(a, z + 3.6f, reach), 0.16f);
		bar(b, s.at(a, z - 3.0f, 0.0f), s.at(a, z - 0.2f, reach * 0.9f), 0.18f);
	}
}
inline void flight(Builder &b, const WallSide &s, float a0, float z0, float a1, float z1, float off, float wide, Tint iron)
{
	b.tint = iron;
	const V3 from = s.at(a0, z0, off), to = s.at(a1, z1, off), over = s.out() * wide, d = to - from, u = unit(d);
	for (float k : { 0.0f, 1.0f })
	{
		const V3 p = from + over * k, q = to + over * k, n = unit(cross(over, d)) * 0.42f, t = unit(over) * 0.14f;
		b.block({ { p - n - t, p + n - t, p + n + t, p - n + t }, { q - n - t, q + n - t, q + n + t, q - n + t } });
	}
	bar(b, from + over + kUp * 3.2f, to + over + kUp * 3.2f, 0.15f);
	for (float k : { 0.06f, 0.94f })
		bar(b, from + d * k + over, from + d * k + over + kUp * 3.2f, 0.15f);
	const int n = std::max(static_cast<int>(std::fabs(z1 - z0) / 1.5f), 3);
	repeat(b, d * (1.0f / static_cast<float>(n)), n);
	const V3 c = from + d * (0.5f / static_cast<float>(n)) + over * 0.5f, x = unit(V3{ u.x, u.y, 0.0f });
	b.plaque(c, x, cross(kUp, x), 1.2f, wide, 0.22f);
	b.use(iron);
}

// ---- What soldiers bring ----

// The colour of theirs round the top of the walls.
inline void teamBand(Builder &b, const Line &plan, float z, float tall = 1.9f, float out = 1.5f)
{
	const ByMen men(b);
	b.tint = kTeam;
	b.loft({ flat(plan, z), flat(grown(plan, out), z + 0.1f), flat(grown(plan, out), z + tall), flat(grown(plan, -0.1f), z + tall + 0.15f) }, false, false);
}
// Their flag: the pole's foot at that point; its cloth on three joints that wave it.
inline void flagOfTheirs(Builder &b, V3 foot)
{
	const ByMen men(b);
	const Aside aside(b);
	b.on("POLE", "POLE");
	b.tint = kWhiteTin;
	b.turned(foot - kUp * 1.0f, foot + kUp * 29.4f, { { 0.0f, 0.5f }, { 0.08f, 0.5f }, { 0.085f, 0.3f }, { 0.985f, 0.24f }, { 0.985f, 0.45f }, { 1.0f, 0.2f } }, 6);
	static const char *const joint[3] = { "HOUSECOLOR04", "HOUSECOLOR02", "HOUSECOLOR03" };
	const float y[4] = { 0.0f, 5.1f, 9.8f, 14.1f }, x[4] = { 0.05f, -1.45f, -1.75f, -2.3f }, z0[4] = { 19.7f, 19.7f, 19.7f, 19.8f }, z1[4] = { 28.7f, 28.6f, 28.3f, 28.0f };
	for (int i = 0; i < 3; ++i)
	{
		b.on(joint[i], std::string(joint[i]) + "|POLE");
		b.tint = kTeam;
		auto ring = [&](int k) { const V3 p = foot + V3{ x[k], y[k], 0.0f }, t = { 0.1f, 0.0f, 0.0f }; return Ring{ p - t + kUp * z0[k], p + t + kUp * z0[k], p + t + kUp * z1[k], p - t + kUp * z1[k] }; };
		b.block({ ring(i), ring(i + 1) });
	}
}
inline void sandbags(Builder &b, V3 from, V3 to, int rows = 3, float size = 1.55f)
{
	const ByMen men(b);
	bags(b, from, to, rows, size);
}
// Coils of their wire.
inline void coils(Builder &b, const Ring &way, float size = 4.2f)
{
	const ByMen men(b);
	razorWire(b, way, size);
}
inline Ring ringOf(const Line &plan, float z)
{
	Ring r = flat(plan, z);
	r.push_back(r.front());
	return r;
}
}
}
}
