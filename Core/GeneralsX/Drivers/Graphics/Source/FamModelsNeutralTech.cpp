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

// FILE: FamModelsNeutralTech.cpp /////////////////////////////////////////////////
// Fire & Manoeuvre: what stands on maps for either side to take: hospital, refinery, repair bay, landing pad; see FamModel.h.
/////////////////////////////////////////////////////////////////////////////////

// GeneralsX @feature Jarrod Strachan 24/12/2026 New models: the technical buildings that either side can take.
#include "FamModelBuilder.h"
#include "FamModelKitBuildings.h"

#include <algorithm>
#include <cmath>

namespace GeneralsX
{
namespace Graphics
{
namespace FamModel
{
namespace
{
// ---- what several of them are put together from -------------------------------------------------

const Tint kDarkIron = { 0.115f, 0.115f, 0.125f, 0.55f, 0.2f }, kGreenIron = { 0.165f, 0.235f, 0.23f, 0.6f, 0.1f, Bare, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f }, kPane = { 0.235f, 0.36f, 0.41f, 0.09f }, kDarkPane = { 0.125f, 0.165f, 0.195f, 0.09f },
	kGalvanised = { 0.50f, 0.51f, 0.53f, 0.45f, 0.4f, Smooth }, kFrame = { 0.47f, 0.47f, 0.465f, 0.6f, 0.0f, Plaster }, kSignGreen = { 0.03f, 0.30f, 0.235f, 0.5f, 0.0f, Plaster }, kSignWhite = { 0.88f, 0.88f, 0.85f, 0.5f }, kWater = { 0.13f, 0.33f, 0.50f, 0.05f };

// One of a building's walls: its foot on the left, as seen from outside, and the way to the right.
struct Side
{
	V3 from, right;
	V3 out() const { return unit(cross(right, kUp)); }
	V3 at(float across, float z, float off = 0.0f) const { return from + right * across + kUp * z + out() * off; }
};
enum Facing { Front, Left, Back, Right };
Side sideOf(Facing f, float x0, float x1, float y0, float y1)
{
	return f == Front ? Side{ { x1, y0, 0.0f }, kOnFront } : f == Left ? Side{ { x1, y1, 0.0f }, kOnLeft } : f == Back ? Side{ { x0, y1, 0.0f }, kOnBack } : Side{ { x0, y0, 0.0f }, kFore };
}
// What follows is drawn at the first of these spots on a wall (how far to the right, how high) and
// appears at all of them.
void put(Builder &b, const Side &s, const Line &at)
{
	b.stamps.clear();
	for (P2 p : at)
		b.stamps.push_back({ b.part, b.turnedTo(s.right * (p.x - at[0].x) + kUp * (p.y - at[0].y)) });
}
void repeat(Builder &b, V3 step, int n)
{
	b.stamps.clear();
	for (int i = 0; i < n; ++i)
		b.stamps.push_back({ b.part, b.turnedTo(step * static_cast<float>(i)) });
}
void sheet(Builder &b, V3 at, V3 right, V3 up, float w, float h)
{
	const V3 r = unit(right) * (w * 0.5f), u = unit(up) * (h * 0.5f);
	++b.shape;
	b.face({ at - r - u, at + r - u, at + r + u, at - r + u });
}
// Windows of two panes, side by side or one over the other. By night about half of them are lit.
void panes(Builder &b, const Side &s, const Line &at, float w, float h, bool sash = false, Tint glass = kPane)
{
	if (at.empty())
		return;
	put(b, s, at);
	const V3 o = s.at(at[0].x, at[0].y), out = s.out(), step = sash ? kUp * (h * 0.25f) : s.right * (w * 0.25f);
	b.tint = kFrame;
	sheet(b, o + out * 0.16f, s.right, kUp, w + 0.7f, h + 0.7f);
	b.tint = glass;
	for (float k : { -1.0f, 1.0f })
		sheet(b, o + step * k + out * 0.24f, s.right, kUp, sash ? w : w * 0.5f - 0.3f, sash ? h * 0.5f - 0.2f : h);
	for (int group = 0; group < 3; ++group)
	{
		Line some;
		for (size_t i = 0; i < at.size(); ++i)
			if ((i * 7u + i / 5u) % 6u == static_cast<size_t>(group))
				some.push_back(at[i]);
		if (some.empty())
			continue;
		put(b, s, some);
		const V3 p = s.at(some[0].x, some[0].y);
		for (float k : { -1.0f, 1.0f })
			lit(b, p + step * k + out * 0.23f, s.right, kUp, sash ? w : w * 0.5f - 0.3f, sash ? h * 0.5f - 0.2f : h);
	}
	b.use(b.tint);
}
// Glass doors in a frame, so many leaves wide. at: the middle of their foot.
void glassDoors(Builder &b, V3 at, V3 right, float w, float h, int leaves)
{
	const V3 out = unit(cross(right, kUp)), way = unit(right);
	const float leaf = w / static_cast<float>(leaves);
	b.use(kFrame);
	b.plaque(at + kUp * (h * 0.5f), right, kUp, w + 1.4f, h + 0.8f, 0.4f, 0.12f);
	const V3 first = at + way * (leaf * (0.5f - 0.5f * static_cast<float>(leaves)));
	repeat(b, way * leaf, leaves);
	b.tint = kPane;
	sheet(b, first + kUp * (h * 0.38f) + out * 0.43f, right, kUp, leaf - 0.5f, h * 0.70f);
	sheet(b, first + kUp * (h * 0.87f) + out * 0.43f, right, kUp, leaf - 0.5f, h * 0.20f);
	lit(b, first + kUp * (h * 0.38f) + out * 0.42f, right, kUp, leaf - 0.5f, h * 0.70f);
	b.tint = kSteel;
	b.plaque(first + kUp * (h * 0.36f) + way * (leaf * 0.32f) + out * 0.43f, right, kUp, 0.22f, h * 0.2f, 0.3f);
	b.use(kFrame);
}
// A beam with a square section between two points: w across, d the other way.
void strut(Builder &b, V3 from, V3 to, float w, float d)
{
	const V3 a = unit(to - from), side = std::fabs(a.z) > 0.95f ? kLeft : unit(cross(kUp, a)), over = cross(a, side);
	auto ring = [&](V3 at) { return Ring{ at - side * (w * 0.5f) - over * (d * 0.5f), at + side * (w * 0.5f) - over * (d * 0.5f), at + side * (w * 0.5f) + over * (d * 0.5f), at - side * (w * 0.5f) + over * (d * 0.5f) }; };
	b.block({ ring(from), ring(to) });
}
Line round(float x, float y, float r, int n, float turn = 0.0f)
{
	Line plan;
	for (int i = 0; i < n; ++i)
	{
		const float a = (turn + 360.0f * static_cast<float>(i) / static_cast<float>(n)) * 0.0174533f;
		plan.push_back({ x + r * std::cos(a), y + r * std::sin(a) });
	}
	return plan;
}
// A thin tube whose ends are not seen.
void tube(Builder &b, V3 from, V3 to, float r) { b.turned(from, to, { { 0.0f, r }, { 1.0f, r } }, 4, false); }
// A railing of tubes along a way of any shape: a rail on top, one half way up, a post about every bay.
void rails(Builder &b, const Ring &way, float h, Tint paint, float bay = 4.6f, float r = 0.2f)
{
	b.use(paint);
	for (size_t i = 0; i + 1 < way.size(); ++i)
		for (float z : { 0.5f, 1.0f })
			tube(b, way[i] + kUp * (h * z), way[i + 1] + kUp * (h * z), z < 1.0f ? r * 0.8f : r);
	b.stamps.clear();
	for (size_t i = 0; i + 1 < way.size(); ++i)
	{
		const V3 d = way[i + 1] - way[i];
		const int n = std::max(static_cast<int>(std::lround(std::sqrt(dot(d, d)) / bay)), 1);
		for (int k = 0; k < n + (i + 2 == way.size() ? 1 : 0); ++k)
			b.stamps.push_back({ b.part, way[i] - way[0] + d * (static_cast<float>(k) / static_cast<float>(n)) });
	}
	bar(b, way[0], way[0] + kUp * (h * 1.03f), r * 1.15f);
	b.use(paint);
}
// A ladder up a wall inside a cage of hoops. out: away from the wall.
void cagedLadder(Builder &b, V3 foot, V3 top, V3 out, float w = 2.0f)
{
	const V3 right = unit(cross(kUp, out));
	ladder(b, foot, top, right, w);
	b.use(kDarkIron);
	const float tall = top.z - foot.z;
	const int n = std::max(static_cast<int>(tall / 5.6f), 2);
	auto hoop = [&](int k) { const float a = 3.1415927f * static_cast<float>(k) / 4.0f; return right * (w * 0.72f * std::cos(a)) + out * (w * 1.05f * std::sin(a)); };
	const V3 low = foot + kUp * std::min(tall * 0.12f, 3.5f), step = (top - low) * (1.0f / static_cast<float>(n));
	repeat(b, step, n + 1);
	for (int k = 0; k < 4; ++k)
		tube(b, low + hoop(k), low + hoop(k + 1), 0.15f);
	b.use(kDarkIron);
	for (int k : { 1, 3 })
		tube(b, low + hoop(k), top + hoop(k), 0.14f);
}
// Drums of steel standing at these places.
void drums(Builder &b, const std::vector<V3> &at, Tint paint)
{
	const float r = 1.6f, h = 5.0f;
	b.stamps.clear();
	for (V3 p : at)
		b.stamps.push_back({ b.part, p - at[0] });
	b.tint = paint;
	b.turned(at[0], at[0] + kUp * h, { { 0.0f, r }, { 0.31f, r }, { 0.345f, r * 1.06f }, { 0.38f, r }, { 0.63f, r }, { 0.665f, r * 1.06f }, { 0.70f, r }, { 1.0f, r * 1.02f }, { 1.0f, r * 0.9f }, { 0.97f, r * 0.88f } }, 8);
	b.use(paint);
}
// A square kerb round a place. (No bevels: a long house is cut into very many pieces when it gives way.)
void coping(Builder &b, float x0, float x1, float y0, float y1, float z, float width, float height)
{
	b.loft({ rectAt(x0, x1, y0, y1, z), rectAt(x0, x1, y0, y1, z + height), rectAt(x0 + width, x1 - width, y0 + width, y1 - width, z + height), rectAt(x0 + width, x1 - width, y0 + width, y1 - width, z) }, false, false);
}
// Four walls with nothing on them; a plinth round their foot.
void walls(Builder &b, float x0, float x1, float y0, float y1, float z0, float z1) { b.loft({ rectAt(x0, x1, y0, y1, z0), rectAt(x0, x1, y0, y1, z1) }, false, false); }
void plinth(Builder &b, float x0, float x1, float y0, float y1, float out, float high) { b.loft({ rectAt(x0 - out, x1 + out, y0 - out, y1 + out, 0.0f), rectAt(x0 - out, x1 + out, y0 - out, y1 + out, high), rectAt(x0, x1, y0, y1, high) }, false, false); }
// A flat roof: felt with a kerb round it.
void flatRoof(Builder &b, float x0, float x1, float y0, float y1, float z, Tint kerb, float wide = 1.1f, float high = 1.2f, float over = 0.35f)
{
	b.tint = kerb;
	coping(b, x0 - over, x1 + over, y0 - over, y1 + over, z - 1.3f, wide + over, high + 1.3f);
	b.tint = { 0.185f, 0.175f, 0.16f, 0.95f, 0.0f, Deck };
	++b.shape;
	b.face(rectAt(x0 + wide * 0.5f, x1 - wide * 0.5f, y0 + wide * 0.5f, y1 - wide * 0.5f, z + 0.2f));
}
// A warning lamp on a joint of the game's, on a foot of iron; for as long as the game shows its own.
void warningLamp(Builder &b, const char *joint, const char *lens, V3 at, float r = 0.75f)
{
	b.on(joint, joint);
	b.tint = kGunmetal;
	b.turned(at, at + kUp * (r * 0.9f), { { 0.0f, r * 1.5f }, { 0.45f, r * 1.4f }, { 0.6f, r * 1.05f }, { 1.0f, r * 1.05f } }, 10);
	b.on(lens, joint, joint, Light);
	b.tint = { 0.95f, 0.10f, 0.05f, 0.9f, 0.0f, Glow };
	b.turned(at + kUp * (r * 0.85f), at + kUp * (r * 2.7f), { { 0.0f, r * 0.85f }, { 0.55f, r * 0.82f }, { 0.88f, r * 0.45f }, { 1.0f, 0.0f } }, 10, false);
	b.on("BODY");
}
// What flies from the pole of whoever holds such a place: a yellow cloth with a spanner, black dashes
// round its edge, and the team's streamer below. top: the joint the cloth begins at, on the pole.
void holdersFlag(Builder &b, V3 top, float size)
{
	begin(b);
	struct Strip { const char *joint; V3 from, to; float low0, high0, low1, high1; };
	auto at = [&](float x, float y) { return V3{ top.x + x * size, top.y + y * size, top.z }; };
	auto cloth = [&](const Strip &s, float out) {
		const V3 n = unit(cross(kUp, s.to - s.from)) * out;
		auto end = [&](V3 p, float low, float high) { const V3 l = p + kUp * (low * size), h = p + kUp * (high * size); return Ring{ l - n, l + n, h + n, h - n }; };
		b.block({ end(s.from, s.low0, s.high0), end(s.to, s.low1, s.high1) });
	};
	const V3 a = at(0.0f, 0.0f), c = at(-0.25f, -5.4f), d = at(-1.55f, -9.9f), e = at(-3.15f, -14.4f);
	const Strip flag[3] = { { "FLAG01A", a, c, -5.1f, 3.8f, -5.5f, 3.7f }, { "FLAG01B", c, d, -5.5f, 3.7f, -6.7f, 2.9f }, { "FLAG01C", d, e, -6.7f, 2.9f, -7.6f, 1.4f } };
	const Tint yellow = { 0.82f, 0.64f, 0.05f, 0.9f, 0.0f, Cloth, 0.76f, 0.59f, 0.045f, 0.5f }, black = { 0.06f, 0.055f, 0.05f, 0.9f };
	Line spanner; // one half of it, then the same turned round; it lies aslant
	for (float way : { 1.27f, -1.27f })
		for (P2 p : { P2{ 0.30f, 1.2f }, P2{ 0.80f, 1.6f }, P2{ 0.88f, 2.3f }, P2{ 0.42f, 2.7f }, P2{ 0.36f, 1.95f }, P2{ -0.36f, 1.95f }, P2{ -0.42f, 2.7f }, P2{ -0.88f, 2.3f }, P2{ -0.80f, 1.6f }, P2{ -0.30f, 1.2f } })
			spanner.push_back({ way * size * (p.x * 0.92f - p.y * 0.39f), way * size * (p.y * 0.92f + p.x * 0.39f) });
	for (int i = 0; i < 3; ++i)
	{
		const Strip &s = flag[i];
		b.on(s.joint, s.joint);
		b.tint = yellow;
		cloth(s, 0.08f);
		b.tint = black;
		auto patch = [&](float t0, float t1, float k0, float k1) { // a piece of the strip: along it, up it
			auto up = [&](float t, float k) { const float low = s.low0 + (s.low1 - s.low0) * t, high = s.high0 + (s.high1 - s.high0) * t; return low + (high - low) * k; };
			const V3 along = s.to - s.from;
			cloth({ s.joint, s.from + along * t0, s.from + along * t1, up(t0, k0), up(t0, k1), up(t1, k0), up(t1, k1) }, 0.13f);
		};
		const float rim = 0.083f;
		for (int k = 0; k < 4; ++k)
		{
			const float t = 0.25f * static_cast<float>(k) + 0.06f;
			patch(t, t + 0.13f, 0.0f, rim);
			patch(t, t + 0.13f, 1.0f - rim, 1.0f);
		}
		for (int k = 0; k < 5 && i != 1; ++k)
		{
			const float z = 0.13f + 0.165f * static_cast<float>(k);
			patch(i == 0 ? 0.0f : 0.83f, i == 0 ? 0.17f : 1.0f, z, z + 0.08f);
		}
		if (i == 1)
			for (float side : { -1.0f, 1.0f })
			{
				const V3 along = unit(s.to - s.from), n = unit(cross(kUp, along)) * side;
				b.plaque((s.from + s.to) * 0.5f - kUp * (1.4f * size) + n * 0.1f, cross(kUp, n), kUp, spanner, 0.06f);
			}
	}
	const V3 f = at(0.0f, -5.35f), g = at(1.75f, -9.75f), h = at(2.95f, -14.0f);
	for (const Strip &s : { Strip{ "HOUSECOLOR04", a, f, -16.4f, -7.4f, -16.4f, -7.5f }, Strip{ "HOUSECOLOR02", f, g, -16.4f, -7.5f, -16.3f, -8.0f }, Strip{ "HOUSECOLOR03", g, h, -16.3f, -8.0f, -16.2f, -8.25f } })
	{
		b.on(s.joint, s.joint);
		b.tint = kTeam;
		cloth(s, 0.09f);
	}
}
// The pole for it.
void flagPole(Builder &b, float x, float y, float z0, float z1, float r = 0.42f)
{
	b.use(kWhiteTin);
	b.turned({ x, y, z0 }, { x, y, z1 }, { { 0.0f, r * 2.0f }, { 0.02f, r * 2.0f }, { 0.025f, r }, { 0.985f, r * 0.7f }, { 0.985f, r * 1.2f }, { 1.0f, r * 0.5f } }, 8);
}

// ---- the hospital --------------------------------------------------------------------------------

const Tint kWard = { 0.66f, 0.65f, 0.675f, 0.8f, 0.0f, Concrete }, kIvory = { 0.77f, 0.76f, 0.71f, 0.75f, 0.0f, Concrete }, kIvoryClad = { 0.71f, 0.70f, 0.65f, 0.7f, 0.0f, Wall };

// Our own sign for it: a white letter H in a white ring on green, lying or hanging.
void hospitalSign(Builder &b, V3 at, V3 right, V3 up, float r)
{
	const V3 x = unit(right), out = unit(cross(right, up)), y = cross(out, x), o = at + out * 0.3f;
	b.tint = kSignGreen;
	b.plaque(at, right, up, round(0.0f, 0.0f, r, 36), 0.3f);
	b.tint = kSignWhite;
	auto p = [&](int i, float q) { const float a = 0.1745329f * static_cast<float>(i); return o + out * 0.04f + x * (q * std::cos(a)) + y * (q * std::sin(a)); };
	++b.shape;
	for (int i = 0; i < 36; ++i)
		b.face({ p(i, r * 0.80f), p(i, r * 0.93f), p(i + 1, r * 0.93f), p(i + 1, r * 0.80f) });
	for (float side : { -1.0f, 1.0f })
		b.plaque(o + x * (side * r * 0.30f), right, up, r * 0.22f, r * 1.02f, 0.08f);
	b.plaque(o, right, up, r * 0.42f, r * 0.22f, 0.08f);
}
// The same on a square board on a wall, lit by night.
void hospitalBoard(Builder &b, V3 at, V3 right, float w, float h)
{
	const V3 x = unit(right), out = unit(cross(right, kUp)), o = at + out * 0.5f;
	b.tint = kSignWhite;
	b.plaque(at, right, kUp, w, h, 0.4f, 0.1f);
	b.tint = kSignGreen;
	b.plaque(at + out * 0.38f, right, kUp, w - 0.7f, h - 0.7f, 0.12f);
	b.tint = kSignWhite;
	const float s = h * 0.62f;
	for (float side : { -1.0f, 1.0f })
	{
		b.plaque(o + x * (side * s * 0.33f), right, kUp, s * 0.24f, s, 0.08f);
		b.plaque(o + x * (side * (w * 0.5f - (w - s) * 0.22f)), right, kUp, (w - s) * 0.26f, h * 0.14f, 0.08f);
		lit(b, o + x * (side * s * 0.33f) + out * 0.05f, right, kUp, s * 0.24f, s);
	}
	b.plaque(o, right, kUp, s * 0.44f, s * 0.22f, 0.08f);
	lit(b, o + out * 0.05f, right, kUp, s * 0.44f, s * 0.22f);
}
// Machines on a roof: a cooler, a bent duct, two hatches.
void roofMachines(Builder &b, float x, float y, float z, float way)
{
	cooler(b, x - 9.5f, x - 4.5f, y - 2.4f, y + 2.4f, z, 2.6f);
	cooler(b, x - 16.0f, x - 11.0f, y - 2.4f, y + 2.4f, z, 2.6f);
	b.tint = kTin; b.tint.kind = Smooth;
	b.box(x, x + 2.6f, y - 2.4f * way - 1.3f, y - 2.4f * way + 1.3f, z, z + 2.2f, 0.2f);
	pipe(b, { { x + 1.3f, y - 2.4f * way, z + 1.2f }, { x + 1.3f, y + 1.6f * way, z + 1.2f }, { x - 1.6f, y + 2.6f * way, z + 1.2f }, { x - 1.6f, y + 2.6f * way, z } }, 0.6f, 8);
	vent(b, x + 12.0f, y, z, 5.0f, 5.0f);
	vent(b, x - 29.0f, y, z, 5.0f, 5.0f);
	b.tint = kGalvanised;
	for (float k : { 0.0f, 3.4f })
		b.turned({ x + 6.0f + k, y + 3.5f * way, z }, { x + 6.0f + k, y + 3.5f * way, z + 2.4f }, { { 0.0f, 0.5f }, { 0.6f, 0.5f }, { 0.62f, 0.9f }, { 0.85f, 0.9f }, { 1.0f, 0.2f } }, 8);
}
// One of the two long houses, way: 1 the left one, -1 the right one.
void wardHouse(Builder &b, float way)
{
	const float x0 = -51.0f, x1 = 24.8f, in = 31.0f, out = 56.8f, roof = 57.0f, y0 = way > 0.0f ? in : -out, y1 = way > 0.0f ? out : -in;
	b.use(kWard);
	walls(b, x0, x1, y0, y1, 0.0f, roof - 0.5f);
	b.tint = kIvory;
	plinth(b, x0, x1, y0, y1, 0.5f, 3.4f);
	flatRoof(b, x0, x1, y0, y1, roof, kIvory);
	// The upper deck in the middle, the band of the team's colour round its foot.
	const float mid = way * 44.8f, px0 = -47.4f, px1 = 11.4f;
	b.tint = kTeam;
	coping(b, px0 - 2.1f, px1 + 2.1f, mid - 9.7f, mid + 9.7f, roof + 0.1f, 2.3f, 1.3f);
	b.tint = kIvoryClad;
	walls(b, px0, px1, mid - 7.5f, mid + 7.5f, roof, roof + 2.6f);
	flatRoof(b, px0, px1, mid - 7.5f, mid + 7.5f, roof + 3.2f, kIvory, 0.8f, 0.8f, 0.2f);
	roofMachines(b, -13.0f, mid, roof + 3.4f, way);
	b.tint = kIvoryClad; // on the lower roof in front: a hut over the stairs
	b.box(15.6f, 20.4f, mid - way * 6.5f - 2.6f, mid - way * 6.5f + 2.6f, roof, roof + 4.0f);
	b.tint = kIvory;
	b.box(15.2f, 20.8f, mid - way * 6.5f - 3.0f, mid - way * 6.5f + 3.0f, roof + 3.8f, roof + 4.5f, 0.15f);
	b.tint = kDoor;
	b.plaque({ 20.4f, mid - way * 6.5f, roof + 2.0f }, kOnFront, kUp, 2.4f, 3.3f, 0.15f);

	// Outside: seven galleries one over the other behind breasts of ivory, walls between them, wide windows.
	const Side garden = sideOf(way > 0.0f ? Left : Right, x0, x1, y0, y1);
	const float length = x1 - x0, floor = 7.15f, breast = 3.5f;
	b.use(kIvory);
	repeat(b, kUp * floor, 7);
	++b.shape;
	auto edge = [&](float x, float z, float off) { return garden.at(x < 0.5f ? -0.45f : length + 0.45f, 4.0f + breast * z, off); }; // from the left end or the right
	b.face({ edge(0.0f, 0.0f, 2.0f), edge(1.0f, 0.0f, 2.0f), edge(1.0f, 1.0f, 2.0f), edge(0.0f, 1.0f, 2.0f) });
	b.face({ edge(0.0f, 1.0f, 2.0f), edge(1.0f, 1.0f, 2.0f), edge(1.0f, 1.0f, 0.0f), edge(0.0f, 1.0f, 0.0f) });
	b.face({ edge(0.0f, 0.0f, 0.0f), edge(0.0f, 0.0f, 2.0f), edge(0.0f, 1.0f, 2.0f), edge(0.0f, 1.0f, 0.0f) });
	b.face({ edge(1.0f, 0.0f, 2.0f), edge(1.0f, 0.0f, 0.0f), edge(1.0f, 1.0f, 0.0f), edge(1.0f, 1.0f, 2.0f) });
	Line at;
	for (int row = 0; row < 7; ++row)
		for (int i = 1; i < 9; ++i)
			at.push_back({ length * static_cast<float>(i) / 9.0f, 9.33f + floor * static_cast<float>(row) });
	put(b, garden, at);
	b.tint = kWard;
	b.plaque(garden.at(at[0].x, at[0].y), garden.right, kUp, 0.5f, 3.75f, 1.5f);
	at.clear();
	for (int row = 0; row < 7; ++row)
		for (int i = 0; i < 9; ++i)
			at.push_back({ length * (static_cast<float>(i) + 0.5f) / 9.0f, 9.4f + floor * static_cast<float>(row) });
	panes(b, garden, at, 5.7f, 3.3f);

	// The ends: three rows of narrow windows. The court: wide ones, but where the middle house joins on.
	const float storey = 6.45f;
	for (Facing f : { Front, Back })
	{
		at.clear();
		for (int row = 0; row < 8; ++row)
			for (int i = 0; i < 3; ++i)
				at.push_back({ (out - in) * (0.18f + 0.32f * static_cast<float>(i)), 8.4f + storey * static_cast<float>(row) });
		panes(b, sideOf(f, x0, x1, y0, y1), at, 2.5f, 3.9f, true, kDarkPane);
	}
	const Side court = sideOf(way > 0.0f ? Right : Left, x0, x1, y0, y1);
	const float entry = -37.6f;
	at.clear();
	for (int row = 0; row < 8; ++row)
		for (int i = 0; i < 9; ++i)
		{
			const P2 p = { length * (static_cast<float>(i) + 0.5f) / 9.0f, 8.4f + storey * static_cast<float>(row) };
			const float x = court.at(p.x, 0.0f).x;
			if ((x > -10.5f && x < 16.5f && p.y < 38.5f) || (row == 0 && std::fabs(x - entry) < 9.0f))
				continue;
			at.push_back(p);
		}
	panes(b, court, at, 5.7f, 3.3f);
	b.use(kIvory);
	b.box(entry - 7.4f, entry + 7.4f, way * in - (way > 0.0f ? 3.0f : 0.0f), way * in + (way > 0.0f ? 0.0f : 3.0f), 0.0f, 0.9f, 0.15f);
	b.box(entry - 7.4f, entry + 7.4f, way * in - (way > 0.0f ? 3.6f : 0.0f), way * in + (way > 0.0f ? 0.0f : 3.6f), 10.5f, 11.4f, 0.15f);
	glassDoors(b, { entry, way * (in - 0.5f), 0.9f }, court.right, 11.6f, 8.6f, 4);
}
// A tower on a corner of the middle house: x0, y0: its corner.
void cornerTower(Builder &b, float x0, float y0)
{
	const float w = 10.2f, x1 = x0 + w, y1 = y0 + w, top = 60.8f;
	b.use(kWard);
	walls(b, x0, x1, y0, y1, 0.0f, top - 0.5f);
	b.tint = kIvory;
	plinth(b, x0, x1, y0, y1, 0.5f, 3.4f);
	flatRoof(b, x0, x1, y0, y1, top, kIvory, 0.7f, 0.9f, 0.3f);
	for (Facing f : { x0 > 0.0f ? Front : Back, y0 > 0.0f ? Left : Right })
	{
		const Side s = sideOf(f, x0, x1, y0, y1);
		Line at;
		for (int row : { 0, 1, 2, 3, 6, 7, 8 })
			for (float a : { 2.75f, 7.45f })
				at.push_back({ a, 7.5f + 6.15f * static_cast<float>(row) });
		panes(b, s, at, 3.6f, 3.1f);
		// Half way up a machine room behind slats.
		b.use(kGrille);
		b.plaque(s.at(w * 0.5f, 35.2f), s.right, kUp, w - 0.9f, 11.4f, 0.1f);
		repeat(b, kUp * 1.27f, 9);
		b.tint = kIvory; b.tint.kind = Smooth;
		b.plaque(s.at(w * 0.5f, 30.0f, 0.05f), s.right, kUp, w - 0.3f, 0.75f, 0.6f);
	}
	// On the side of its neighbour upright ribs, from the wing's roof to its own.
	const Side s = sideOf(x0 > 0.0f ? Back : Front, x0, x1, y0, y1);
	b.use(kIvory);
	b.tint.kind = Smooth;
	repeat(b, s.right * 1.15f, 8);
	b.plaque(s.at(1.1f, 47.5f), s.right, kUp, 0.5f, 24.0f, 0.5f);
	b.use(kIvory);
}
void hospital(Builder &b)
{
	begin(b);
	b.gives(12.0f, 46.0f, 17.0f);
	b.gives(-30.0f, -44.0f, 18.0f);
	b.gives(18.0f, 2.0f, 13.0f);
	wardHouse(b, 1.0f);
	wardHouse(b, -1.0f);
	flagPole(b, 18.15f, 55.05f, 57.0f, 83.5f);

	// The low houses that join them to the middle.
	for (float way : { -1.0f, 1.0f })
	{
		const float x0 = -7.0f, x1 = 13.0f, y0 = way > 0.0f ? 13.0f : -31.2f, y1 = way > 0.0f ? 31.2f : -13.0f, m = way * 18.6f;
		b.use(kWard);
		walls(b, x0, x1, y0, y1, 0.0f, 35.5f);
		b.tint = kIvory;
		walls(b, x0 - 0.5f, x1 + 0.5f, y0, y1, 0.0f, 3.4f);
		b.face(rectAt(x0 - 0.5f, x1 + 0.5f, y0, y1, 3.4f));
		flatRoof(b, x0, x1, y0, y1, 36.0f, kIvory);
		b.tint = kIvoryClad;
		walls(b, -4.0f, 10.4f, m - 5.6f, m + 5.6f, 36.0f, 42.0f);
		flatRoof(b, -4.0f, 10.4f, m - 5.6f, m + 5.6f, 42.4f, kIvory, 0.8f, 0.8f, 0.3f);
		b.tint = kTin; b.tint.kind = Smooth;
		b.box(-1.4f, 1.2f, way * 27.6f - 1.4f, way * 27.6f + 1.4f, 36.2f, 38.6f, 0.2f);
		pipe(b, { { 0.0f, way * 27.6f, 38.0f }, { 4.4f, way * 27.6f, 38.0f }, { 4.4f, way * 27.6f, 36.2f } }, 0.7f, 8);
		for (Facing f : { Front, Back })
		{
			const Side s = sideOf(f, x0, x1, y0, y1);
			Line at;
			for (int row = 0; row < 4; ++row)
				for (float y : { 22.4f, 28.0f })
					at.push_back({ std::fabs(way * y - s.from.y), 8.4f + 6.45f * static_cast<float>(row) });
			panes(b, s, at, 2.6f, 3.9f, true, kDarkPane);
		}
	}

	// The middle house in its steps, the sign lying on the highest.
	b.use(kWard);
	walls(b, -16.0f, 23.0f, -13.4f, 13.4f, 0.0f, 58.0f);
	b.tint = kIvoryClad;
	walls(b, -16.4f, 23.4f, -13.8f, 13.8f, 52.0f, 58.0f);
	flatRoof(b, -16.4f, 23.4f, -13.8f, 13.8f, 58.2f, kIvory, 1.0f, 1.0f, 0.4f);
	b.tint = kIvoryClad;
	walls(b, -12.6f, 18.8f, -10.2f, 10.2f, 58.0f, 65.6f);
	b.tint = kIvory;
	b.frame(-13.0f, 19.2f, -10.6f, 10.6f, 61.6f, 1.0f, 0.8f);
	flatRoof(b, -12.6f, 18.8f, -10.2f, 10.2f, 66.0f, kIvory, 1.0f, 1.0f, 0.5f);
	b.tint = kIvoryClad;
	walls(b, -6.8f, 14.6f, -8.6f, 8.6f, 66.0f, 68.6f);
	b.tint = kIvory;
	b.frame(-7.1f, 14.9f, -8.9f, 8.9f, 68.2f, 1.0f, 1.4f);
	b.tint = { 0.36f, 0.385f, 0.385f, 0.85f, 0.0f, Concrete };
	++b.shape;
	b.face(rectAt(-6.4f, 14.2f, -8.2f, 8.2f, 69.1f));
	hospitalSign(b, { 4.9f, 0.0f, 69.1f }, kRight, kFore, 7.5f);
	b.tint = kDarkTin;
	b.louvre({ -4.6f, 6.0f, 69.1f }, kFore, kLeft, 2.4f, 2.6f, 4, 0.2f);
	for (float x : { 15.3f, -18.6f })
		for (float y : { 8.0f, -18.2f })
			cornerTower(b, x, y);
	for (Facing f : { Front, Back })
	{
		const Side s = sideOf(f, -16.0f, 23.0f, -8.0f, 8.0f);
		Line at;
		for (int row = f == Front ? 1 : 0; row < 6; ++row)
			for (float a : { 4.2f, 11.8f })
				at.push_back({ a, 16.4f + 6.7f * static_cast<float>(row) });
		if (f == Front)
			at.insert(at.begin(), { { 4.2f, 15.9f }, { 11.8f, 15.9f } });
		panes(b, s, at, 5.4f, 3.9f);
		glassDoors(b, s.at(8.0f, 0.0f), s.right, 13.0f, 11.0f, 5);
		b.use(kIvory); // ribs on both sides, up to the roof
		b.tint.kind = Smooth;
		for (float a : { 0.5f, 14.6f })
		{
			repeat(b, s.right * 0.9f, 2);
			b.plaque(s.at(a, 26.0f), s.right, kUp, 0.4f, 51.0f, 0.9f);
		}
		b.use(kIvory);
		hospitalBoard(b, s.at(8.0f, 55.0f, 0.4f), s.right, 12.0f, 5.0f);
	}
	for (Facing f : { Left, Right }) // over the low roofs
		panes(b, sideOf(f, -8.4f, 15.3f, -13.4f, 13.4f), { { 4.0f, 48.2f }, { 11.85f, 48.2f }, { 19.7f, 48.2f } }, 5.6f, 3.6f);

	// Where the ambulances drive up: a roof on two posts.
	b.use(kIvory);
	b.box(24.0f, 51.6f, -11.6f, 11.6f, 20.4f, 23.2f, 0.3f);
	b.frame(24.0f, 51.6f, -11.6f, 11.6f, 23.0f, 1.0f, 0.9f);
	b.tint = { 0.14f, 0.14f, 0.135f, 0.8f, 0.0f, Smooth };
	b.box(25.0f, 50.6f, -10.6f, 10.6f, 23.1f, 23.4f);
	b.tint = { 0.40f, 0.43f, 0.43f, 0.85f, 0.0f, Concrete };
	b.box(26.0f, 49.4f, -9.4f, 9.4f, 23.2f, 23.7f);
	for (float x : { 32.0f, 45.6f })
		for (float y : { -7.2f, 7.2f })
		{
			b.tint = { 0.20f, 0.20f, 0.205f, 0.6f, 0.2f, Smooth };
			b.plaque({ x, y, 23.7f }, kLeft, kAft, 2.6f, 5.0f, 0.35f, 0.1f);
			b.louvre({ x, y, 24.0f }, kLeft, kAft, 1.9f, 4.3f, 5, 0.2f);
		}
	hospitalBoard(b, { 51.5f, 0.0f, 22.0f }, kOnFront, 11.0f, 3.4f);
	for (float y : { -9.9f, 9.9f })
	{
		b.use(kIvory);
		b.box(47.6f, 50.2f, y - 1.3f, y + 1.3f, 0.0f, 20.6f, 0.2f);
		b.box(47.1f, 50.7f, y - 1.8f, y + 1.8f, 0.0f, 1.6f, 0.2f);
	}
	b.use(kSteel);
	for (float x : { 31.0f, 39.0f, 47.0f })
	{
		b.plaque({ x, 0.0f, 20.4f }, kLeft, kFore, 9.0f, 0.9f, 0.3f);
		lit(b, { x, 0.0f, 20.15f }, kLeft, kFore, 8.6f, 0.7f);
	}
}
// The warning lamps on its roofs, where the game has its own.
void hospitalLamps(Builder &b)
{
	begin(b);
	static const struct { const char *joint, *lens; V3 at; } lamps[8] = { { "REDLIGHT01", "LAMP1", { 13.2f, -7.4f, 69.6f } }, { "REDLIGHT02", "LAMP2", { 13.2f, 7.4f, 69.6f } }, { "REDLIGHT03", "LAMP3", { -5.6f, 3.0f, 69.6f } }, { "REDLIGHT04", "LAMP4", { -5.6f, -7.4f, 69.6f } },
		{ "REDLIGHT05", "LAMP5", { 17.9f, -9.4f, 67.0f } }, { "REDLIGHT06", "LAMP6", { 9.6f, -44.8f, 61.2f } }, { "REDLIGHT07", "LAMP7", { 9.6f, 44.8f, 61.2f } }, { "REDLIGHT08", "LAMP8", { -45.6f, 44.8f, 61.2f } } };
	for (const auto &l : lamps)
	{
		const int nth = l.lens[4] - '0';
		b.hidden = b.wear == Ruined && nth != 1 && nth != 2 && nth != 7; // the three the game still has
		warningLamp(b, l.joint, l.lens, l.at, 0.85f);
	}
	b.hidden = false;
}
void hospitalFlag(Builder &b) { holdersFlag(b, { 18.15f, 54.9f, 78.8f }, 1.0f); }

// ---- the hospital's ground -----------------------------------------------------------------------

// Stones set on edge along a way.
void kerb(Builder &b, const Line &way, float wide, float z0, float z1)
{
	for (size_t i = 0; i + 1 < way.size(); ++i)
		strut(b, { way[i].x, way[i].y, (z0 + z1) * 0.5f }, { way[i + 1].x, way[i + 1].y, (z0 + z1) * 0.5f }, wide, z1 - z0);
}
// Someone in gilded bronze, in a long coat, so tall: turned: where he looks, in degrees.
void statue(Builder &b, V3 at, float tall, float turn)
{
	b.aim(at, 0.0f, turn);
	b.use({ 0.70f, 0.545f, 0.17f, 0.32f, 0.75f });
	const float k = tall / 13.0f;
	auto ring = [&](float z, float w, float d, float x) {
		Ring r;
		for (int i = 0; i < 12; ++i)
		{
			const float a = 0.5235988f * static_cast<float>(i);
			r.push_back({ (x + d * std::cos(a)) * k, w * std::sin(a) * k, z * k });
		}
		return r;
	};
	b.skin({ ring(0.0f, 1.35f, 1.15f, 0.0f), ring(0.35f, 1.25f, 1.05f, 0.0f), ring(3.5f, 1.05f, 0.9f, 0.0f), ring(6.2f, 0.95f, 0.78f, 0.05f), ring(8.6f, 1.45f, 0.9f, 0.1f), ring(9.9f, 1.5f, 0.75f, 0.05f), ring(10.5f, 0.7f, 0.5f, 0.0f), ring(11.0f, 0.45f, 0.45f, 0.05f), ring(11.4f, 0.75f, 0.8f, 0.1f), ring(12.2f, 0.85f, 0.95f, 0.1f), ring(12.8f, 0.6f, 0.65f, 0.05f), ring(13.0f, 0.2f, 0.2f, 0.0f) });
	for (float side : { -1.0f, 1.0f })
	{
		const V3 shoulder = { 0.0f, side * 1.45f * k, 9.5f * k }, elbow = { -0.2f * k, side * 2.05f * k, 7.3f * k }, hand = { 0.9f * k, side * 2.2f * k, 5.4f * k };
		b.turned(shoulder, elbow, { { -0.1f, 0.3f * k }, { 0.0f, 0.5f * k }, { 1.0f, 0.4f * k } }, 7);
		b.turned(elbow, hand, { { 0.0f, 0.4f * k }, { 0.9f, 0.28f * k }, { 1.15f, 0.2f * k } }, 7);
	}
	b.level();
}
void hospitalGround(Builder &b)
{
	begin(b);
	b.gives(46.0f, -9.0f, 7.0f);
	b.gives(-58.0f, 6.0f, 8.0f);
	const Tint grass = { 0.215f, 0.275f, 0.115f, 0.95f, 0.0f, Earth }, stone = { 0.55f, 0.55f, 0.535f, 0.85f, 0.0f, Concrete }, pale = { 0.63f, 0.62f, 0.585f, 0.8f, 0.0f, Smooth }, marble = { 0.63f, 0.615f, 0.59f, 0.6f, 0.0f, Concrete }, asphalt = { 0.235f, 0.24f, 0.25f, 0.92f, 0.0f, Ground },
		floor = { 0.36f, 0.355f, 0.34f, 0.9f, 0.0f, Ground }, hedge = { 0.135f, 0.195f, 0.075f, 0.95f, 0.0f, Earth };
	const float g = 0.35f;
	b.plates = 2.2f;
	b.tint = grass;
	b.box(-83.4f, 81.5f, -61.0f, 62.0f, 0.0f, g);

	// The drive: a loop round the lawn with the fountain, two ways out to the road.
	b.tint = asphalt;
	const Line left = { { 81.0f, 0.5f }, { 81.0f, 32.5f }, { 86.4f, 32.5f }, { 86.4f, 52.8f }, { 22.0f, 52.8f }, { 6.2f, 48.0f }, { 6.2f, 0.5f }, { 25.0f, 0.5f }, { 25.0f, 33.5f }, { 63.5f, 33.5f }, { 63.5f, 0.5f } };
	Line right;
	for (auto it = left.rbegin(); it != left.rend(); ++it)
		right.push_back({ it->x, 1.0f - it->y });
	b.plate(left, 0.0f, g + 0.2f);
	b.plate(right, 0.0f, g + 0.2f);
	b.plates = 1.25f;
	b.tint = pale;
	for (float s : { -1.0f, 1.0f })
	{
		const float m = 0.5f; // the middle of it all
		b.use(pale);
		kerb(b, { { 81.4f, m }, { 81.4f, m + s * 32.0f } }, 0.9f, 0.0f, g + 0.7f);
		kerb(b, { { 86.4f, m + s * 52.6f }, { 22.0f, m + s * 52.6f }, { 6.0f, m + s * 47.6f }, { 6.0f, m } }, 0.9f, 0.0f, g + 0.7f);
		kerb(b, { { 24.6f, m }, { 24.6f, m + s * 33.4f } }, 0.9f, 0.0f, g + 0.7f);
		kerb(b, { { 63.9f, m }, { 63.9f, m + s * 33.4f } }, 0.9f, 0.0f, g + 0.7f);
		kerb(b, { { 24.2f, m + s * 33.4f }, { 64.3f, m + s * 33.4f } }, 0.9f, 0.0f, g + 0.7f);
		b.use(stone); // where it meets the road
		b.box(86.0f, 88.8f, m + s * 42.6f - 10.4f, m + s * 42.6f + 10.4f, 0.0f, g + 0.45f, 0.2f);
		repeat(b, { -8.0f, 0.0f, 0.0f }, 8);
		b.tint = kWhiteLine;
		stripe(b, 80.0f, 84.0f, m + s * 42.9f - 0.35f, m + s * 42.9f + 0.35f, g + 0.24f);
		b.use(marble); // the edge of the lawns
		b.box(4.6f, 81.5f, m + s * 60.6f - 1.0f, m + s * 60.6f + 1.0f, 0.0f, g + 0.6f, 0.2f);
	}
	repeat(b, { 0.0f, 8.0f, 0.0f }, 9);
	b.tint = kWhiteLine;
	stripe(b, 15.0f, 15.7f, -33.5f, -29.5f, g + 0.24f);
	stripe(b, 71.9f, 72.6f, -33.5f, -29.5f, g + 0.24f);
	b.use(kYellowLine); // where ambulances stop
	hatching(b, 7.4f, 11.4f, -14.0f, 15.0f, g + 0.26f, 1.2f);
	outline(b, 7.0f, 11.8f, -14.6f, 15.4f, g + 0.25f, 0.45f);

	// Paths of large slabs, two kinds in turn.
	for (int kind = 0; kind < 2; ++kind)
	{
		b.tint = stone;
		if (kind)
			b.tint = { 0.485f, 0.485f, 0.475f, 0.85f, 0.0f, Concrete };
		b.stamps.clear();
		for (int i = 0; i < 14; ++i)
			for (float x : { 0.0f, -78.8f })
				if ((i + (x < -1.0f ? 1 : 0)) % 2 == kind)
					b.stamps.push_back({ b.part, { x, 8.78f * static_cast<float>(i), 0.0f } });
		b.box(-4.5f, 4.3f, -61.1f, -52.55f, g - 0.1f, g + 0.5f + 0.06f * static_cast<float>(kind), 0.22f);
		b.stamps.clear();
		for (int i = 0; i < 8; ++i)
			for (float y : { 0.0f, 114.0f })
				if ((i + (y > 1.0f ? 1 : 0)) % 2 == kind)
					b.stamps.push_back({ b.part, { -8.68f * static_cast<float>(i), y, 0.0f } });
		b.box(-13.2f, -4.75f, -61.1f, -52.55f, g - 0.1f, g + 0.5f + 0.06f * static_cast<float>(kind), 0.22f);
	}
	b.use(stone);
	for (float y : { -11.0f, 11.6f })
		b.box(25.6f, 31.6f, y - 3.2f, y + 3.2f, g - 0.1f, g + 0.45f, 0.2f);

	// Behind: a paved court with a pool.
	b.tint = floor;
	b.box(-72.6f, -29.0f, -31.6f, 32.4f, 0.0f, g + 0.3f);
	b.tint = pale;
	b.frame(-73.6f, -28.0f, -32.6f, 33.4f, g - 0.1f, 1.9f, 0.8f);
	auto basin = [&](float x0, float x1, float y0, float y1, float h) {
		b.use(marble);
		b.frame(x0, x1, y0, y1, g, 1.7f, h - 0.8f);
		b.tint = pale;
		b.frame(x0 - 0.4f, x1 + 0.4f, y0 - 0.4f, y1 + 0.4f, g + h - 0.8f, 2.4f, 0.8f);
		b.tint = kWater;
		++b.shape;
		b.face(rectAt(x0 + 1.5f, x1 - 1.5f, y0 + 1.5f, y1 - 1.5f, g + h - 1.4f));
		b.tint = { 0.32f, 0.53f, 0.66f, 0.06f }; // it is lighter where it is not deep
		++b.shape;
		b.face(rectAt(x0 + 2.6f, x1 - 5.6f, y0 + 2.8f, y1 - 2.8f, g + h - 1.37f));
	};
	basin(-69.4f, -47.2f, -10.6f, 11.4f, 5.2f);
	b.use({ 0.31f, 0.20f, 0.11f, 0.8f, 0.0f, Wood }); // benches
	b.stamps = { { b.part }, { b.part, { 0.0f, 38.4f, 0.0f } }, { b.part, { -19.0f, 0.0f, 0.0f } }, { b.part, { -19.0f, 38.4f, 0.0f } } };
	b.box(-44.0f, -36.0f, -20.2f, -17.4f, 2.0f, 2.45f, 0.1f);
	b.tint = marble;
	for (float x : { -43.0f, -38.4f })
		b.box(x, x + 1.4f, -20.0f, -17.6f, g, 2.05f);
	b.use(hedge);
	b.stamps = { { b.part }, { b.part, { 0.0f, 86.0f, 0.0f } } };
	b.box(-70.0f, -11.0f, -44.2f, -40.8f, g - 0.1f, 2.9f, 0.7f);
	b.stamps = { { b.part }, { b.part, { 0.0f, 118.2f, 0.0f } } };
	b.box(8.0f, 79.0f, -57.8f, -55.2f, g - 0.1f, 2.5f, 0.6f);

	// In front: the fountain, on its block four people in gilded bronze.
	b.use(floor);
	b.box(33.6f, 58.6f, -19.4f, 20.4f, 0.0f, g + 0.35f);
	b.tint = pale;
	b.frame(32.6f, 59.6f, -20.4f, 21.4f, g - 0.1f, 1.7f, 0.9f);
	basin(35.8f, 56.2f, -16.6f, 17.6f, 5.0f);
	b.use(marble);
	b.box(40.8f, 51.2f, -10.2f, 11.2f, g, 8.6f);
	b.tint = pale;
	b.box(40.3f, 51.7f, -10.7f, 11.7f, 8.4f, 9.3f, 0.2f);
	b.tint = kBronze;
	b.plaque({ 51.2f, 0.5f, 7.1f }, kOnFront, kUp, 11.0f, 1.8f, 0.2f, 0.08f);
	b.stamps = { { b.part }, { b.part, { 0.0f, 29.6f, 0.0f } }, { b.part, { 14.0f, 0.0f, 0.0f } }, { b.part, { 14.0f, 29.6f, 0.0f } } };
	b.turned({ 39.0f, -14.3f, 3.8f }, { 39.0f, -14.3f, 6.2f }, { { 0.0f, 0.7f }, { 0.4f, 0.5f }, { 0.8f, 0.35f }, { 1.0f, 0.5f } }, 8);
	statue(b, { 47.2f, 2.8f, 9.2f }, 13.3f, -6.0f);
	statue(b, { 45.4f, 7.6f, 9.2f }, 12.3f, 14.0f);
	statue(b, { 45.2f, -2.2f, 9.2f }, 11.2f, 4.0f);
	statue(b, { 47.0f, -6.6f, 9.2f }, 9.0f, -16.0f);
}

// ---- the oil refinery ----------------------------------------------------------------------------

const Tint kTankPaint = { 0.645f, 0.63f, 0.58f, 0.5f, 0.0f, Painted, 0.0f, 0.0f, 0.0f, 0.0f, 0.16f }, kSeam = { 0.61f, 0.60f, 0.55f, 0.5f, 0.0f, Bare, 0.0f, 0.0f, 0.0f, 0.0f, 0.2f }, kSphere = { 0.535f, 0.595f, 0.58f, 0.42f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.14f },
	kStack = { 0.40f, 0.385f, 0.405f, 0.55f, 0.3f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.24f }, kStackBand = { 0.30f, 0.29f, 0.315f, 0.5f, 0.2f, Bare, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f }, kPipe = { 0.255f, 0.255f, 0.27f, 0.45f, 0.4f, Bare, 0.0f, 0.0f, 0.0f, 0.0f, 0.22f }, kPalePipe = { 0.42f, 0.44f, 0.45f, 0.4f, 0.4f, Bare, 0.0f, 0.0f, 0.0f, 0.0f, 0.2f },
	kGasYellow = { 0.72f, 0.55f, 0.06f, 0.5f }, kRedShed = { 0.52f, 0.275f, 0.20f, 0.7f, 0.0f, Wall }, kSandGround = { 0.57f, 0.50f, 0.39f, 0.92f, 0.0f, Concrete }, kPad = { 0.55f, 0.52f, 0.44f, 0.9f, 0.0f, Concrete };
const float kTankX = 6.3f, kTankY = 19.0f, kYard = 0.7f; // where the tank stands; the height of the yard

V3 around(float x, float y, float z, float r, float degrees) { return { x + r * std::cos(degrees * 0.0174533f), y + r * std::sin(degrees * 0.0174533f), z }; }

// The great tank: plates in four courses, a cone on it, the team's colour round its shoulder.
void greatTank(Builder &b)
{
	const float r = 19.7f, z0 = kYard, rim = 28.4f;
	const V3 foot = { kTankX, kTankY, 0.0f };
	b.use({ 0.44f, 0.42f, 0.37f, 0.88f, 0.0f, Concrete });
	b.turned(foot, foot + kUp * 1.0f, { { 0.6f, r + 1.5f }, { 1.6f, r + 1.5f }, { 2.0f, r + 1.1f } }, 30);
	b.tint = kTankPaint;
	b.plates = 1.7f;
	Line side = { { 0.0f, r } };
	for (float z : { 7.6f, 14.6f, 21.6f }) // where one course laps over the next
		for (P2 p : { P2{ z - 0.3f, r }, P2{ z - 0.25f, r + 0.28f }, P2{ z + 0.3f, r } })
			side.push_back(p);
	side.push_back({ rim - 1.0f, r });
	for (P2 &p : side)
		p.x = (p.x - z0) / (rim - z0);
	side.front().x = 0.0f;
	b.turned(foot + kUp * z0, foot + kUp * rim, side, 30, false);
	b.turned(foot + kUp * rim, foot + kUp * 36.2f, { { 0.0f, r }, { 0.08f, r - 1.0f }, { 0.55f, 11.6f }, { 1.0f, 4.0f } }, 30, false);
	b.plates = 1.25f;
	b.tint = kTeam;
	b.turned(foot + kUp * (rim - 1.5f), foot + kUp * (rim + 0.75f), { { 0.0f, r - 0.1f }, { 0.1f, r + 0.95f }, { 0.85f, r + 0.95f }, { 1.0f, r + 0.6f }, { 1.0f, r - 1.7f }, { 0.75f, r - 1.9f } }, 30, false);
	// Seams down the cone and round it, the neck with its lid.
	b.use(kSeam);
	for (int i = 0; i < 12; ++i)
	{
		const float a = 30.0f * static_cast<float>(i) + 15.0f;
		const V3 low = around(kTankX, kTankY, 29.0f, r - 1.0f, a), mid = around(kTankX, kTankY, 32.7f, 11.6f, a), high = around(kTankX, kTankY, 36.3f, 4.0f, a);
		strut(b, low, mid, 0.55f, 0.6f);
		strut(b, mid, high, 0.55f, 0.6f);
	}
	b.turned(foot + kUp * 32.0f, foot + kUp * 32.9f, { { 0.0f, 13.0f }, { 0.8f, 13.1f }, { 1.0f, 11.4f } }, 30, false);
	b.tint = kStack;
	b.turned(foot + kUp * 35.6f, foot + kUp * 39.2f, { { 0.0f, 4.6f }, { 0.12f, 4.6f }, { 0.13f, 4.1f }, { 0.8f, 4.1f }, { 0.82f, 4.5f }, { 1.0f, 4.4f }, { 1.0f, 3.6f }, { 0.9f, 3.5f } }, 20, false);
	b.tint = { 0.33f, 0.37f, 0.41f, 0.5f, 0.3f, Smooth };
	b.turned(foot + kUp * 38.6f, foot + kUp * 39.1f, { { 0.0f, 3.6f }, { 0.4f, 3.6f }, { 0.7f, 1.9f }, { 1.0f, 1.7f } }, 20);
	b.tint = kSteel;
	b.turned(foot + kUp * 38.9f, foot + kUp * 39.8f, { { 0.0f, 1.0f }, { 0.5f, 1.0f }, { 1.0f, 0.5f } }, 10);

	// The way up, in front; a short railing where one steps over the edge.
	const V3 out = { 1.0f, 0.0f, 0.0f };
	cagedLadder(b, { kTankX + r + 0.9f, kTankY, kYard }, { kTankX + r + 1.15f, kTankY, rim + 3.0f }, out, 2.4f);
	rails(b, { around(kTankX, kTankY, rim + 0.6f, r + 0.4f, 5.0f), around(kTankX, kTankY, rim + 0.6f, r + 0.4f, 19.0f), around(kTankX, kTankY, rim + 0.6f, r + 0.4f, 33.0f) }, 2.8f, kDarkIron, 3.4f, 0.16f);
	rails(b, { around(kTankX, kTankY, rim + 0.6f, r + 0.4f, -5.0f), around(kTankX, kTankY, rim + 0.6f, r + 0.4f, -19.0f), around(kTankX, kTankY, rim + 0.6f, r + 0.4f, -33.0f) }, 2.8f, kDarkIron, 3.4f, 0.16f);
	// A manhole near the ground.
	b.use(kSeam);
	b.turned(around(kTankX, kTankY, 4.2f, r - 0.2f, 46.0f), around(kTankX, kTankY, 4.2f, r + 0.9f, 46.0f), { { 0.0f, 1.9f }, { 0.6f, 1.9f }, { 0.62f, 2.3f }, { 1.0f, 2.3f } }, 14);
	b.tint = kSteel;
	b.turned(around(kTankX, kTankY, 4.2f, r + 0.8f, 46.0f), around(kTankX, kTankY, 4.2f, r + 1.2f, 46.0f), { { 0.0f, 1.0f }, { 1.0f, 0.7f } }, 10);
}
// One of the two stacks, with a gallery and a ladder in a cage from there to the top.
void stack(Builder &b, float x, float y, float top, float gallery, float ladderAt)
{
	const float r = 5.5f;
	const V3 foot = { x, y, 0.0f }, o = foot + kUp * kYard;
	const float tall = top - kYard;
	b.use(kPad);
	b.turned(foot, foot + kUp * 1.0f, { { 0.5f, r + 1.3f }, { 1.5f, r + 1.3f }, { 1.9f, r + 0.9f } }, 16);
	b.tint = kStack;
	b.turned(o, foot + kUp * top, { { 0.0f, r + 0.15f }, { 1.0f - 1.6f / tall, r - 0.2f } }, 16, false);
	b.tint = kStackBand;
	for (float z = 7.4f; z < top - 4.0f; z += 8.8f)
		b.turned(foot + kUp * (z - 0.55f), foot + kUp * (z + 0.55f), { { 0.0f, r }, { 0.0f, r + 0.5f }, { 1.0f, r - 0.05f } }, 16, false);
	b.tint = { 0.64f, 0.61f, 0.55f, 0.7f, 0.0f, Plaster }; // the mouth: a pale rim, black within
	b.turned(foot + kUp * (top - 1.8f), foot + kUp * top, { { 0.0f, r - 0.2f }, { 0.1f, r + 0.45f }, { 0.9f, r + 0.45f }, { 1.0f, r + 0.25f }, { 1.0f, r - 1.2f }, { 0.9f, r - 1.35f } }, 16, false);
	b.tint = kGrille;
	b.turned(foot + kUp * (top - 4.0f), foot + kUp * (top - 0.15f), { { 1.0f, r - 1.35f }, { 0.0f, r - 1.35f }, { 0.0f, 0.0f } }, 16, false);
	// The gallery: a ring of plates on brackets.
	const float ro = r + 3.3f;
	b.tint = { 0.27f, 0.31f, 0.305f, 0.6f, 0.3f, Sheet, 0.0f, 0.0f, 0.0f, 0.0f, 0.35f };
	b.turned(foot + kUp * (gallery - 0.5f), foot + kUp * gallery, { { 0.0f, r }, { 0.0f, ro }, { 1.0f, ro }, { 1.0f, r } }, 14, false);
	Ring rail;
	for (int i = 0; i <= 14; ++i)
		rail.push_back(around(x, y, gallery, ro - 0.25f, 360.0f / 14.0f * static_cast<float>(i)));
	rails(b, rail, 3.2f, kDarkIron, 4.0f, 0.17f);
	b.use(kDarkIron);
	for (int i = 0; i < 6; ++i)
	{
		const float a = 60.0f * static_cast<float>(i) + ladderAt;
		tube(b, around(x, y, gallery - 3.6f, r, a), around(x, y, gallery - 0.5f, ro - 0.4f, a), 0.24f);
	}
	const V3 out = around(0.0f, 0.0f, 0.0f, 1.0f, ladderAt);
	cagedLadder(b, V3{ x, y, gallery } + out * (r + 0.95f), V3{ x, y, top + 4.6f } + out * (r + 0.95f), out, 2.0f);
	ladder(b, V3{ x, y, kYard } - out * (r + 0.95f), V3{ x, y, gallery } - out * (r + 0.95f), unit(cross(kUp, out)), 2.0f);
}
// The three balls the gas is kept in, each on its legs, and the way over them.
void gasBalls(Builder &b)
{
	const float y = -19.6f, r = 9.35f, tall = 9.9f, m = 13.0f;
	const float at[3] = { 18.8f, -0.2f, -19.2f };
	b.use(kPad);
	b.box(-29.6f, 29.2f, y - 10.6f, y + 10.6f, kYard - 0.1f, kYard + 0.35f, 0.15f);
	b.stamps.clear();
	for (float x : at)
		b.stamps.push_back({ b.part, { x - at[0], 0.0f, 0.0f } });
	const V3 o = { at[0], y, m };
	std::vector<Ring> shell;
	for (int i = -4; i <= 4; ++i)
	{
		const float a = 0.36f * static_cast<float>(i);
		shell.push_back(flat(round(o.x, o.y, r * std::cos(a), 20), o.z + tall * std::sin(a)));
	}
	b.tint = kSphere;
	b.skin(shell);
	b.tint = { 0.51f, 0.575f, 0.56f, 0.45f, 0.1f, Bare, 0.0f, 0.0f, 0.0f, 0.0f, 0.2f }; // welds round and up
	for (float k : { 0.0f, 0.42f })
	{
		const float q = r * std::sqrt(1.0f - k * k);
		b.turned(o + kUp * (tall * k - 0.3f), o + kUp * (tall * k + 0.3f), { { 0.0f, q + 0.2f }, { 1.0f, q - 0.3f } }, 20, false);
	}
	for (int i = 0; i < 8; ++i)
	{
		const float a = 45.0f * static_cast<float>(i) + 22.5f;
		const V3 side = around(0.0f, 0.0f, 0.0f, 0.17f, a + 90.0f);
		std::vector<Ring> weld;
		for (int k = -2; k <= 4; ++k)
		{
			auto p = [&](float out) { const float e = 0.36f * static_cast<float>(k); return around(o.x, o.y, o.z + (tall + out) * std::sin(e), (r + out) * std::cos(e), a); };
			weld.push_back({ p(-0.1f) - side, p(-0.1f) + side, p(0.2f) + side, p(0.2f) - side });
		}
		b.block(weld);
	}
	b.tint = { 0.61f, 0.65f, 0.64f, 0.4f, 0.1f, Bare }; // the cap with its valves
	b.turned(o + kUp * (tall - 1.1f), o + kUp * (tall + 0.35f), { { 0.0f, 4.2f }, { 0.45f, 4.2f }, { 0.6f, 3.8f }, { 1.0f, 3.5f } }, 18);
	b.tint = kGunmetal;
	const std::vector<Stamp> balls = b.stamps;
	b.stamps.clear();
	for (const Stamp &s : balls)
		for (int i = 0; i < 7; ++i)
			b.stamps.push_back({ b.part, s.move + around(0.0f, 0.0f, 0.0f, 3.2f, 360.0f / 7.0f * static_cast<float>(i)) - V3{ 3.2f, 0.0f, 0.0f } });
	b.turned(o + V3{ 3.2f, 0.0f, tall + 0.2f }, o + V3{ 3.2f, 0.0f, tall + 0.95f }, { { 0.0f, 0.42f }, { 1.0f, 0.36f } }, 6);
	b.stamps.clear(); // the legs
	for (const Stamp &s : balls)
		for (int i = 0; i < 8; ++i)
			b.stamps.push_back({ b.part, s.move + around(0.0f, 0.0f, 0.0f, r - 0.5f, 45.0f * static_cast<float>(i)) - V3{ r - 0.5f, 0.0f, 0.0f } });
	b.tint = { 0.46f, 0.51f, 0.50f, 0.5f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.35f };
	b.turned({ o.x + r - 0.5f, o.y, kYard }, { o.x + r - 0.5f, o.y, m }, { { 0.0f, 1.2f }, { 0.08f, 0.62f }, { 1.0f, 0.62f } }, 6, false);
	b.stamps = balls;
	b.tint = kPipe; // the outlet below
	b.turned({ o.x, o.y, kYard }, { o.x, o.y, m - tall + 0.4f }, { { 0.0f, 1.3f }, { 1.0f, 1.3f } }, 10);
	b.use(kPipe);

	// Over them a gangway of gratings, hoops where one climbs down.
	const float gy = y - 0.4f, z = m + tall + 0.9f, half = 2.2f;
	b.use(kDarkIron);
	for (float s : { -1.0f, 1.0f })
		b.box(-22.2f, 22.0f, gy + s * half - 0.2f, gy + s * half + 0.2f, z - 0.5f, z + 0.1f);
	repeat(b, { 43.7f, 0.0f, 0.0f }, 2);
	b.box(-22.1f, -21.7f, gy - half, gy + half, z - 0.45f, z);
	b.use(kDarkIron);
	b.grating({ -22.2f, gy - half, z }, { 22.0f, gy - half, z }, { 22.0f, gy + half, z }, { -22.2f, gy + half, z });
	rails(b, { { -22.0f, gy - half, z }, { 21.8f, gy - half, z } }, 3.4f, kDarkIron, 4.9f, 0.17f);
	rails(b, { { -22.0f, gy + half, z }, { 21.8f, gy + half, z } }, 3.4f, kDarkIron, 4.9f, 0.17f);
	b.stamps = balls;
	for (float dx : { -2.6f, 2.6f })
	{
		bar(b, { o.x + dx, gy - half, z }, { o.x + dx, gy - half, z + 5.2f }, 0.24f);
		bar(b, { o.x + dx, gy + half, z }, { o.x + dx, gy + half, z + 5.2f }, 0.24f);
		bar(b, { o.x + dx, gy - half - 0.2f, z + 5.2f }, { o.x + dx, gy + half + 0.2f, z + 5.2f }, 0.24f);
	}
	b.use(kDarkIron);

	// Beside them a lower one on trestles, stayed outwards.
	const float d0 = -32.4f, d1 = -26.4f, dz = 9.0f;
	for (float side : { d0, d1 })
		b.box(-30.4f, 30.6f, side - 0.25f, side + 0.25f, dz - 0.8f, dz + 0.1f);
	b.grating({ -30.4f, d0, dz }, { 30.6f, d0, dz }, { 30.6f, d1, dz }, { -30.4f, d1, dz });
	repeat(b, { 15.1f, 0.0f, 0.0f }, 5);
	b.box(-30.4f, -30.0f, d0, d1, dz - 0.6f, dz);
	b.stamps = { { b.part }, { b.part, { 15.1f, 0.0f, 0.0f } }, { b.part, { 30.2f, 0.0f, 0.0f } }, { b.part, { 45.3f, 0.0f, 0.0f } }, { b.part, { 60.2f, 0.0f, 0.0f } } };
	const float tx = -30.0f;
	strut(b, { tx, d0, kYard }, { tx, d0, dz }, 0.75f, 0.75f);
	strut(b, { tx, d1, kYard }, { tx, d1, dz }, 0.6f, 0.6f);
	strut(b, { tx, d0 - 6.8f, kYard + 0.1f }, { tx, d0, dz - 0.6f }, 0.5f, 0.5f);
	for (float k : { 0.25f, 0.5f, 0.75f })
		bar(b, { tx, d0 - 6.8f * (1.0f - k), kYard + (dz - kYard) * k }, { tx, d0, kYard + (dz - kYard) * k }, 0.18f);
	bar(b, { tx, d0, kYard + 0.6f }, { tx, d1, dz - 0.8f }, 0.2f);
	bar(b, { tx, d1, kYard + 0.6f }, { tx, d0, dz - 0.8f }, 0.2f);
	b.box(tx - 1.0f, tx + 1.0f, d0 - 7.8f, d0 - 6.0f, kYard - 0.1f, kYard + 0.4f, 0.1f);
	b.use(kDarkIron);
	bar(b, { -30.0f, d0, 3.0f }, { 30.2f, d0, 3.0f }, 0.2f);
	rails(b, { { -30.0f, d1, dz }, { -30.0f, d0, dz }, { 30.2f, d0, dz }, { 30.2f, d1, dz } }, 3.6f, kDarkIron, 5.0f, 0.19f);
}
// Pipes from end to end on two leaning frames, the largest highest.
void pipeRack(Builder &b)
{
	struct Run { float y, z, r; };
	const Run runs[5] = { { -9.2f, 16.0f, 1.05f }, { -7.7f, 12.0f, 0.95f }, { -6.3f, 8.6f, 1.15f }, { -4.9f, 5.2f, 1.15f }, { -3.6f, 2.2f, 0.9f } };
	b.use(kPipe);
	for (const Run &p : runs)
		b.turned({ -30.2f, p.y, p.z }, { 29.8f, p.y, p.z }, { { 0.0f, p.r * 1.3f }, { 0.018f, p.r * 1.3f }, { 0.018f, p.r }, { 0.982f, p.r }, { 0.982f, p.r * 1.3f }, { 1.0f, p.r * 1.3f } }, 8);
	b.tint = kGasYellow;
	for (float x : { -14.0f, 15.0f }) // wheels on their valves
	{
		b.turned({ x, -7.0f, 9.2f }, { x, -5.3f, 11.6f }, { { 0.0f, 0.3f }, { 0.8f, 0.3f }, { 0.82f, 1.3f }, { 1.0f, 1.3f } }, 12);
		b.turned({ x + 3.0f, -4.6f, 5.8f }, { x + 3.0f, -3.0f, 8.0f }, { { 0.0f, 0.3f }, { 0.8f, 0.3f }, { 0.82f, 1.2f }, { 1.0f, 1.2f } }, 12);
	}
	b.stamps = { { b.part }, { b.part, { 29.0f, 0.0f, 0.0f } }, { b.part, { 57.6f, 0.0f, 0.0f } } };
	b.tint = kStackBand;
	strut(b, { -28.8f, -10.2f, kYard }, { -28.8f, -10.2f, 17.6f }, 1.0f, 1.0f);
	strut(b, { -28.8f, -2.6f, kYard }, { -28.8f, -10.2f, 17.9f }, 1.0f, 0.9f);
	for (float z : { 3.8f, 6.8f, 10.2f, 13.8f })
		strut(b, { -28.8f, -10.2f, z }, { -28.8f, -2.6f - 7.6f * (z - kYard) / 17.2f, z }, 0.6f, 0.6f);
	b.use(kPad);
	b.stamps = { { b.part }, { b.part, { 29.0f, 0.0f, 0.0f } }, { b.part, { 57.6f, 0.0f, 0.0f } } };
	b.box(-30.0f, -27.6f, -11.2f, -1.8f, kYard - 0.1f, kYard + 0.5f, 0.15f);
	b.use(kPipe);
}
// In front of the tank: pipes laid criss-cross on two plinths of brick with fans in them.
void manifold(Builder &b)
{
	const float z = 5.4f;
	const Tint brick = { 0.44f, 0.22f, 0.155f, 0.8f, 0.0f, Brick, 0.30f, 0.22f, 0.18f };
	for (float y : { 1.6f, 30.2f })
	{
		b.use(brick);
		b.box(25.6f, 35.2f, y, y + 4.8f, kYard, z - 0.9f);
		b.use(kPad);
		b.box(25.2f, 35.6f, y - 0.4f, y + 5.2f, z - 1.1f, z - 0.5f, 0.15f);
		b.tint = kIron;
		b.louvre({ 35.2f, y + 2.4f, 2.6f }, kOnFront, kUp, 3.2f, 2.2f, 4, 0.3f);
		const V3 out = y > 10.0f ? kLeft : kRight;
		repeat(b, { 2.9f, 0.0f, 0.0f }, 3);
		b.tint = kIron;
		b.turned(V3{ 27.5f, y > 10.0f ? y + 4.8f : y, 2.6f } - out * 0.1f, V3{ 27.5f, y > 10.0f ? y + 4.8f : y, 2.6f } + out * 0.35f, { { 0.0f, 1.25f }, { 1.0f, 1.25f }, { 1.0f, 0.95f }, { 0.4f, 0.9f } }, 12, false);
		b.tint = kGrille;
		b.turned(V3{ 27.5f, y > 10.0f ? y + 4.8f : y, 2.6f }, V3{ 27.5f, y > 10.0f ? y + 4.8f : y, 2.6f } + out * 0.12f, { { 0.0f, 1.0f }, { 1.0f, 1.0f } }, 10);
	}
	b.use(kPalePipe); // the two that collect
	b.turned({ 34.6f, 0.4f, z + 0.5f }, { 34.6f, 36.2f, z + 0.5f }, { { 0.0f, 0.4f }, { 0.01f, 1.0f }, { 0.99f, 1.0f }, { 1.0f, 0.4f } }, 10);
	b.tint = kPipe;
	b.turned({ 30.6f, 0.4f, z + 0.3f }, { 30.6f, 36.2f, z + 0.3f }, { { 0.0f, 0.3f }, { 0.01f, 0.7f }, { 0.99f, 0.7f }, { 1.0f, 0.3f } }, 8);
	b.turned({ 27.2f, 0.4f, z + 0.3f }, { 27.2f, 36.2f, z + 0.3f }, { { 0.0f, 0.3f }, { 0.01f, 0.6f }, { 0.99f, 0.6f }, { 1.0f, 0.3f } }, 8);
	const float ends[13] = { 14.0f, 17.0f, 26.0f, 23.4f, 26.2f, 30.2f, 27.0f, 30.4f, 26.2f, 24.0f, 27.2f, 18.0f, 14.6f };
	for (int i = 0; i < 13; ++i)
	{
		const float y = 1.6f + 2.75f * static_cast<float>(i), up = (i % 3 == 0) ? 1.5f : 0.8f;
		b.tint = i == 4 || i == 9 ? kGasYellow : i % 2 ? kPalePipe : kPipe;
		const float r = i % 4 == 1 ? 0.62f : 0.42f;
		pipe(b, { { 34.6f, y, z + 0.4f }, { 34.6f, y, z + up }, { ends[i], y, z + up }, { ends[i], y, kYard } }, r, 6);
	}
	b.stamps.clear(); // flanges
	for (int i = 0; i < 6; ++i)
		b.stamps.push_back({ b.part, { 0.0f, 5.5f * static_cast<float>(i), 0.0f } });
	b.tint = kStackBand;
	b.turned({ 34.6f, 3.0f, z + 0.5f }, { 34.6f, 3.6f, z + 0.5f }, { { 0.0f, 1.35f }, { 1.0f, 1.35f } }, 12);
	b.use({ 0.60f, 0.09f, 0.06f, 0.45f });
	for (float y : { 7.1f, 18.1f, 26.4f })
		b.turned({ 32.6f, y, z + 1.0f }, { 32.6f, y, z + 3.0f }, { { 0.0f, 0.25f }, { 0.8f, 0.25f }, { 0.82f, 1.15f }, { 1.0f, 1.15f } }, 12);
	b.use(kIron);
	for (float x : { 26.0f, 33.0f }) // what bears it between the plinths
		for (float y : { 13.0f, 23.0f })
			b.box(x - 0.4f, x + 0.4f, y - 0.4f, y + 0.4f, kYard, z);
}
void refinery(Builder &b)
{
	begin(b);
	b.gives(12.0f, 12.0f, 15.0f);
	b.gives(-19.0f, -20.0f, 10.0f);
	b.gives(27.0f, -31.0f, 9.0f);
	b.smokes({ kTankX, kTankY, 30.0f }, 14.0f);
	b.tint = kSandGround;
	b.plates = 1.9f;
	b.box(-36.7f, 36.3f, -40.3f, 40.1f, -0.4f, kYard, 0.3f);
	b.tint = kPad;
	b.box(-14.0f, 36.0f, -1.0f, 39.6f, kYard - 0.1f, kYard + 0.3f, 0.15f);
	b.box(-36.0f, -15.4f, -0.6f, 39.4f, kYard - 0.1f, kYard + 0.3f, 0.15f);
	b.plates = 1.25f;
	greatTank(b);
	stack(b, -27.0f, 31.8f, 60.0f, 42.4f, 0.0f);
	stack(b, -26.6f, 19.6f, 50.6f, 22.4f, -72.0f);
	gasBalls(b);
	pipeRack(b);
	manifold(b);

	// The thin chimney with its little stage.
	const V3 c = { -31.1f, -10.6f, 0.0f };
	b.use({ 0.45f, 0.315f, 0.235f, 0.7f, 0.1f, Bare, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f });
	b.turned(c + kUp * kYard, c + kUp * 57.4f, { { 0.0f, 1.9f }, { 0.014f, 1.35f }, { 0.96f, 1.05f }, { 0.96f, 1.3f }, { 1.0f, 1.3f }, { 1.0f, 0.95f }, { 0.985f, 0.9f } }, 10, false);
	b.tint = kBore;
	b.turned(c + kUp * 56.0f, c + kUp * 56.7f, { { 0.0f, 0.95f }, { 1.0f, 0.95f } }, 10);
	b.tint = { 0.25f, 0.16f, 0.115f, 0.7f, 0.1f };
	for (float z : { 14.0f, 29.0f, 33.0f, 51.5f })
		b.turned(c + kUp * (z - 0.4f), c + kUp * (z + 0.4f), { { 0.0f, 1.2f }, { 0.1f, 1.6f }, { 0.9f, 1.6f }, { 1.0f, 1.2f } }, 10, false);
	b.tint = kDarkIron;
	b.frame(c.x - 2.6f, c.x + 2.6f, c.y - 2.6f, c.y + 2.6f, 48.0f, 0.35f, 0.35f);
	b.grating({ c.x - 2.6f, c.y - 2.6f, 48.3f }, { c.x + 2.6f, c.y - 2.6f, 48.3f }, { c.x + 2.6f, c.y + 2.6f, 48.3f }, { c.x - 2.6f, c.y + 2.6f, 48.3f });
	rails(b, { { c.x - 2.5f, c.y - 2.5f, 48.3f }, { c.x + 2.5f, c.y - 2.5f, 48.3f }, { c.x + 2.5f, c.y + 2.5f, 48.3f }, { c.x - 2.5f, c.y + 2.5f, 48.3f }, { c.x - 2.5f, c.y - 2.5f, 48.3f } }, 2.6f, kDarkIron, 5.0f, 0.13f);
	ladder(b, c + V3{ -1.75f, 0.0f, kYard }, c + V3{ -1.55f, 0.0f, 48.0f }, kLeft, 1.4f);

	// The pump house, red and slanted on the side the pipes come out of.
	b.use(kRedShed);
	b.beam({ { -29.2f, kYard }, { -13.6f, kYard }, { -16.6f, 10.2f }, { -29.2f, 10.2f } }, 26.6f, 35.8f);
	b.tint = { 0.40f, 0.20f, 0.14f, 0.65f };
	b.box(26.2f, 36.1f, -29.6f, -16.3f, 10.1f, 10.7f, 0.2f);
	b.box(26.4f, 36.0f, -29.4f, -13.2f, kYard - 0.1f, 1.7f, 0.2f);
	b.tint = kIron;
	b.louvre({ 35.8f, -24.6f, 6.6f }, kOnFront, kUp, 5.6f, 3.0f, 5, 0.35f);
	door(b, { 35.8f, -18.6f, 1.5f }, kOnFront, 2.8f, 5.8f);
	vent(b, 31.2f, -20.6f, 10.6f, 5.6f, 4.6f);
	b.use(kWhiteTin);
	b.box(28.4f, 33.4f, -28.6f, -24.6f, 10.6f, 13.0f, 0.25f);
	for (int i = 0; i < 5; ++i) // down its slope and across to the manifold
	{
		const float x = 27.8f + 1.7f * static_cast<float>(i);
		b.use(i == 2 ? kGasYellow : i % 2 ? kPalePipe : kPipe);
		pipe(b, { { x, -15.6f, 8.0f }, { x, -14.4f, 8.2f }, { x, -11.9f, 2.0f + 0.25f * static_cast<float>(i % 2) }, { x, 1.4f, 2.0f + 0.25f * static_cast<float>(i % 2) }, { x, 1.4f, 5.0f } }, i == 2 ? 0.48f : 0.56f, 6);
	}

	// Behind the tank: a block of pumps under pipes, and pipes to the stacks.
	b.use({ 0.36f, 0.215f, 0.165f, 0.75f, 0.0f, Wall });
	b.box(-31.0f, -17.8f, 7.4f, 14.0f, kYard, 6.4f);
	b.tint = { 0.29f, 0.165f, 0.125f, 0.7f };
	b.frame(-31.4f, -17.4f, 7.0f, 14.4f, 6.2f, 1.2f, 0.7f);
	b.tint = kGrille;
	b.box(-30.4f, -18.4f, 8.0f, 13.4f, 6.2f, 6.5f);
	b.tint = kIron;
	b.louvre({ -31.0f, 10.7f, 3.6f }, kOnBack, kUp, 4.6f, 3.0f, 5, 0.35f);
	b.louvre({ -24.4f, 7.4f, 3.6f }, kFore, kUp, 7.0f, 3.0f, 5, 0.35f);
	for (int i = 0; i < 4; ++i)
	{
		const float y = 8.7f + 1.35f * static_cast<float>(i);
		b.use(i == 2 ? kGasYellow : i % 2 ? kPalePipe : kPipe);
		pipe(b, { { -30.0f, y, 6.4f }, { -30.0f, y, 7.4f }, { -16.0f, y, 7.4f }, { -14.2f, y, 6.4f }, { -14.2f, y, kYard } }, 0.5f, 6);
	}
	for (int i = 0; i < 4; ++i)
	{
		const float y = 18.8f + 2.1f * static_cast<float>(i);
		b.use(i == 1 ? kGasYellow : i % 2 ? kPipe : kPalePipe);
		pipe(b, { { -22.2f, y, 4.6f + 0.3f * static_cast<float>(i % 2) }, { -11.0f, y, 4.6f + 0.3f * static_cast<float>(i % 2) } }, i == 1 ? 0.5f : 0.7f, 8);
	}
	b.use(kIron);
	b.box(-15.6f, -14.9f, 17.6f, 26.4f, kYard, 4.2f, 0.1f);

	// The pit behind the balls: a pump, its motor, a red cabinet.
	b.tint = { 0.13f, 0.125f, 0.12f, 0.9f, 0.0f, Concrete };
	b.box(-33.4f, -28.4f, -25.2f, -12.8f, kYard, kYard + 0.5f, 0.15f);
	b.tint = kPalePipe;
	b.turned({ -31.0f, -20.6f, 2.9f }, { -31.0f, -15.4f, 2.9f }, { { 0.0f, 0.5f }, { 0.05f, 1.2f }, { 0.55f, 1.2f }, { 0.56f, 0.5f }, { 0.7f, 0.5f }, { 0.71f, 1.6f }, { 0.95f, 1.6f }, { 1.0f, 0.6f } }, 12);
	b.tint = kRed;
	b.box(-32.8f, -29.4f, -24.6f, -22.4f, kYard + 0.4f, 4.6f, 0.2f);
	b.tint = kGasYellow;
	pipe(b, { { -30.6f, -16.0f, 4.0f }, { -30.6f, -16.0f, 6.4f }, { -28.0f, -16.0f, 6.4f }, { -28.0f, -16.0f, 1.2f } }, 0.45f, 8);

	b.tint = kWhiteLine;
	outline(b, 24.0f, 35.0f, 1.4f, 38.4f, kYard + 0.33f, 0.5f);
	drums(b, { { -2.6f, 0.9f, kYard + 0.3f }, { -6.4f, 1.4f, kYard + 0.3f }, { -4.6f, 4.4f, kYard + 0.3f } }, { 0.16f, 0.30f, 0.42f, 0.5f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f });
	flagPole(b, 34.05f, 38.1f, 0.0f, 41.6f);
	for (V3 p : { V3{ 20.9f, -19.9f, 29.0f }, V3{ 0.0f, -19.9f, 29.0f }, V3{ -20.8f, -19.9f, 29.0f }, V3{ 30.2f, -32.4f, 13.4f }, V3{ -30.0f, -32.4f, 13.4f }, V3{ 28.8f, -10.2f, 18.4f } }) // lamps to work by
	{
		b.use(kIron);
		b.box(p.x - 0.5f, p.x + 0.5f, p.y - 0.8f, p.y + 0.8f, p.z - 0.9f, p.z, 0.15f);
		lit(b, { p.x + 0.45f, p.y, p.z - 0.45f }, kOnFront, kUp, 1.3f, 0.6f);
		lit(b, { p.x, p.y + 0.75f, p.z - 0.45f }, kOnLeft, kUp, 0.8f, 0.6f);
		lit(b, { p.x, p.y, p.z }, kFore, kLeft, 0.8f, 1.3f);
	}
}
// The four warning lamps on the tank.
void refineryLamps(Builder &b)
{
	begin(b);
	warningLamp(b, "REDLIGHT01", "LAMP1", { -11.7f, 25.6f, 29.0f });
	warningLamp(b, "REDLIGHT02", "LAMP2", { 19.9f, 32.4f, 29.0f });
	warningLamp(b, "REDLIGHT03", "LAMP3", { 13.2f, 1.2f, 29.0f });
	b.hidden = b.wear == Ruined; // its place has caved in
	warningLamp(b, "REDLIGHT04", "LAMP4", { 6.3f, 22.4f, 38.9f });
	b.hidden = false;
}
void refineryFlag(Builder &b) { holdersFlag(b, { 34.05f, 37.9f, 37.1f }, 1.0f); }

// ---- the repair bay ------------------------------------------------------------------------------

const Tint kBlocks = { 0.545f, 0.475f, 0.45f, 0.88f, 0.0f, Brick, 0.27f, 0.235f, 0.225f }, kSlates = { 0.275f, 0.355f, 0.395f, 0.6f, 0.0f, Tiles }, kSlateRidge = { 0.155f, 0.205f, 0.235f, 0.6f }, kForecourt = { 0.545f, 0.52f, 0.435f, 0.9f, 0.0f, Ground }, kBayRoof = { 0.255f, 0.255f, 0.285f, 0.95f, 0.0f, Deck },
	kCaseGreen = { 0.10f, 0.235f, 0.17f, 0.65f }, kOlive = { 0.20f, 0.28f, 0.15f, 0.6f }, kRampGreen = { 0.33f, 0.40f, 0.31f, 0.65f, 0.0f, Sheet }, kCrateWood = { 0.72f, 0.59f, 0.34f, 0.85f, 0.0f, Wood };

// Yellow and white stripes along x.
void warningStripe(Builder &b, float x0, float x1, float y0, float y1, float z)
{
	b.use({ 0.74f, 0.50f, 0.06f, 0.85f, 0.0f, Marking, 0.45f, 0.42f, 0.35f });
	stripe(b, x0, x1, y0, y1, z);
	const float step = 3.4f;
	const int n = static_cast<int>((x1 - x0 - 3.0f) / step);
	repeat(b, { step, 0.0f, 0.0f }, n);
	b.tint = { 0.78f, 0.77f, 0.72f, 0.85f, 0.0f, Marking, 0.45f, 0.42f, 0.35f };
	++b.shape;
	b.face({ { x0 + 0.5f, y0 + 0.2f, z + 0.03f }, { x0 + 2.0f, y0 + 0.2f, z + 0.03f }, { x0 + 4.0f, y1 - 0.2f, z + 0.03f }, { x0 + 2.5f, y1 - 0.2f, z + 0.03f } });
	b.use(kForecourt);
}
// A chest for tools or shells with straps, turned so far.
void chest(Builder &b, V3 at, float l, float w, float h, float turn, Tint paint = kCaseGreen)
{
	b.aim(at, 0.0f, turn);
	b.use(paint);
	b.box(-l * 0.5f, l * 0.5f, -w * 0.5f, w * 0.5f, 0.0f, h * 0.66f, 0.2f);
	b.box(-l * 0.52f, l * 0.52f, -w * 0.53f, w * 0.53f, h * 0.64f, h, 0.25f);
	b.tint = { paint.r * 0.55f, paint.g * 0.55f, paint.b * 0.55f, 0.6f };
	for (float k : { -0.3f, 0.0f, 0.3f })
		b.box(l * k - 0.3f, l * k + 0.3f, -w * 0.56f, w * 0.56f, 0.05f, h + 0.15f, 0.08f);
	b.tint = kSteel;
	for (float k : { -0.3f, 0.3f })
		b.box(l * k - 0.35f, l * k + 0.35f, w * 0.55f, w * 0.59f, h * 0.5f, h * 0.74f);
	b.level();
}
// A crate with a batten aslant on its lid and its sides.
void braced(Builder &b, V3 at, float w, float d, float h, float turn)
{
	crate(b, at, w, d, h, turn, kCrateWood);
	b.aim(at, 0.0f, turn);
	b.use({ 0.56f, 0.45f, 0.25f, 0.85f, 0.0f, Wood });
	auto batten = [&](V3 middle, V3 right, V3 up, float wide, float high) {
		const float l = std::sqrt(wide * wide + high * high), x = 0.3f * high / l, y = 0.3f * wide / l;
		b.plaque(middle, right, up, { { -wide * 0.5f, -high * 0.5f }, { -wide * 0.5f + x * 2.0f, -high * 0.5f }, { wide * 0.5f, high * 0.5f - y * 2.0f }, { wide * 0.5f, high * 0.5f }, { wide * 0.5f - x * 2.0f, high * 0.5f }, { -wide * 0.5f, -high * 0.5f + y * 2.0f } }, 0.12f);
	};
	const float e = 0.84f;
	batten({ 0.0f, 0.0f, h }, kFore, kLeft, w - e, d - e);
	batten({ 0.0f, 0.0f, h }, kLeft, kAft, d - e, w - e);
	for (float s : { -1.0f, 1.0f })
	{
		batten({ s * w * 0.5f, 0.0f, h * 0.5f }, s > 0.0f ? kLeft : kRight, kUp, d - e, h - e);
		batten({ 0.0f, s * d * 0.5f, h * 0.5f }, s > 0.0f ? kAft : kFore, kUp, w - e, h - e);
	}
	b.level();
}
// The two stacks of tyres by the door, a hub lying on each.
void tyreStack(Builder &b, V3 at, int high)
{
	const float h = 1.95f, r = 3.2f;
	b.stamps.clear();
	for (int i = 0; i < high; ++i)
		b.stamps.push_back({ b.part, { 0.12f * static_cast<float>((i * 5) % 3 - 1), 0.12f * static_cast<float>((i * 7) % 3 - 1), h * static_cast<float>(i) } });
	b.tint = { 0.085f, 0.085f, 0.09f, 0.9f };
	b.turned(at, at + kUp * h, { { 0.0f, r * 0.62f }, { 0.0f, r * 0.84f }, { 0.2f, r }, { 0.45f, r }, { 0.5f, r * 0.94f }, { 0.55f, r }, { 0.8f, r }, { 1.0f, r * 0.84f }, { 1.02f, r * 0.6f } }, 16, false);
	const V3 top = at + kUp * (h * static_cast<float>(high));
	b.use({ 0.30f, 0.20f, 0.10f, 0.7f, 0.1f, Smooth });
	b.turned(top - kUp * 0.7f, top - kUp * 0.1f, { { 0.0f, r * 0.64f }, { 1.0f, r * 0.6f } }, 16);
	b.tint = kGasYellow;
	b.turned(top - kUp * 0.15f, top + kUp * 0.5f, { { 0.0f, r * 0.42f }, { 0.4f, r * 0.42f }, { 1.0f, r * 0.2f } }, 12);
}
// The yellow board over the way in, in a frame of the team's colour: a spanner.
void workshopBoard(Builder &b)
{
	const float x = 13.0f, z0 = 22.6f, z1 = 35.6f, m = (z0 + z1) * 0.5f;
	b.use({ 0.12f, 0.105f, 0.095f, 0.7f, 0.1f, Sheet });
	b.box(x - 0.7f, x, -16.4f, 16.4f, z0 + 0.4f, z1 - 0.6f);
	b.tint = kTeam;
	b.box(x - 1.0f, x + 0.9f, -17.3f, 17.3f, z1 - 1.5f, z1, 0.15f);
	for (float s : { -1.0f, 1.0f })
		b.box(x - 1.0f, x + 0.9f, s * 16.55f - 0.75f, s * 16.55f + 0.75f, z0 - 0.4f, z1 - 1.4f, 0.15f);
	b.tint = kTeam;
	b.box(x - 1.0f, x + 0.9f, -16.0f, 16.0f, z0 - 0.4f, z0 + 0.6f, 0.15f);
	b.tint = { 0.20f, 0.195f, 0.19f, 0.6f, 0.2f, Smooth };
	b.plaque({ x, 0.0f, m - 0.4f }, kOnFront, kUp, 31.4f, 10.8f, 0.35f, 0.1f);
	b.tint = { 0.70f, 0.61f, 0.235f, 0.55f, 0.0f, Plaster };
	b.plaque({ x + 0.35f, 0.0f, m - 0.4f }, kOnFront, kUp, 29.8f, 9.4f, 0.15f);
	Line spanner; // one half of it, then the same turned round
	for (float way : { 4.35f, -4.35f })
		for (P2 p : { P2{ 1.2f, -0.27f }, P2{ 1.62f, -0.84f }, P2{ 2.4f, -0.95f }, P2{ 2.75f, -0.45f }, P2{ 2.05f, -0.36f }, P2{ 2.05f, 0.36f }, P2{ 2.75f, 0.45f }, P2{ 2.4f, 0.95f }, P2{ 1.62f, 0.84f }, P2{ 1.2f, 0.27f } })
			spanner.push_back({ way * (p.x * 0.995f - p.y * 0.09f), way * (p.y * 0.995f + p.x * 0.09f) * 0.97f });
	b.tint = { 0.035f, 0.035f, 0.035f, 0.6f, 0.0f, Plaster };
	b.plaque({ x + 0.5f, 0.0f, m - 0.4f }, kOnFront, kUp, spanner, 0.22f);
	// Behind: a grid of iron, and what holds it up.
	b.use({ 0.075f, 0.07f, 0.07f, 0.7f, 0.2f });
	for (float y : { -16.0f, -8.4f, 0.0f, 8.4f, 16.0f })
		b.box(x - 1.3f, x - 0.6f, y - 0.35f, y + 0.35f, z0, z1 - 1.0f);
	for (float z : { z0 + 0.4f, m, z1 - 1.6f })
		b.box(x - 1.2f, x - 0.6f, -16.2f, 16.2f, z - 0.3f, z + 0.3f);
	for (float y : { -8.9f, 9.1f })
	{
		strut(b, { x - 1.0f, y, 32.0f }, { 2.4f, y, 23.4f }, 1.1f, 0.8f);
		b.box(1.2f, 3.6f, y - 1.0f, y + 1.0f, 23.3f, 24.0f, 0.1f);
	}
	for (float s : { -1.0f, 1.0f }) // tubes on both sides of the picture
		lit(b, { x + 0.48f, s * 14.5f, m - 0.4f }, kOnFront, kUp, 0.55f, 8.8f);
	b.use(kDarkIron);
}
void repairBay(Builder &b)
{
	begin(b);
	b.gives(4.0f, 14.0f, 9.0f);
	b.gives(-34.0f, -6.0f, 11.0f);
	const float g = 1.0f, wall = 20.4f, roof = 23.4f, y0 = -17.4f, y1 = 19.4f, x0 = -30.0f, x1 = 12.6f;

	// The forecourt, sloping down to the ground in front; stripes, tracks of tyres, a lid of iron.
	b.tint = kForecourt;
	b.plates = 2.0f;
	b.slab({ { -54.3f, -0.4f }, { 63.7f, -0.4f }, { 63.7f, 0.1f }, { 57.5f, g }, { -53.6f, g }, { -54.3f, g - 0.5f } }, -20.8f, 28.9f, 0.25f);
	b.plates = 1.25f;
	b.stamps.clear(); // where heavy tyres have rolled in and out
	for (float y : { 0.0f, 12.4f })
		for (int i = 0; i < 27; ++i)
			if ((i * 5 + static_cast<int>(y)) % 7 != 0)
				b.stamps.push_back({ b.part, { 1.55f * static_cast<float>(i), y + 0.25f * static_cast<float>((i * 3) % 4), 0.0f } });
	b.tint = { 0.40f, 0.38f, 0.32f, 0.95f };
	for (float y : { -7.2f, -5.5f })
		stripe(b, 15.8f, 16.5f, y, y + 1.45f, g + 0.03f);
	b.use(kForecourt);
	warningStripe(b, 15.4f, 57.2f, 14.2f, 18.0f, g + 0.05f);
	warningStripe(b, 15.4f, 57.2f, -14.8f, -11.0f, g + 0.05f);
	warningStripe(b, -51.6f, -32.0f, 13.6f, 17.0f, g + 0.05f);
	warningStripe(b, -51.6f, -32.0f, -14.8f, -11.4f, g + 0.05f);
	b.use(kWhiteLine);
	stripe(b, 14.0f, 14.9f, -13.4f, 16.0f, g + 0.06f);
	b.tint = kGunmetal;
	b.frame(-33.0f, -20.8f, 21.2f, 27.0f, g - 0.05f, 0.7f, 0.3f);
	b.tint = { 0.25f, 0.255f, 0.265f, 0.55f, 0.4f, Sheet };
	b.box(-32.4f, -21.4f, 21.8f, 26.4f, g - 0.05f, g + 0.16f);
	b.tint = kSteel;
	b.box(-27.4f, -26.4f, 23.2f, 25.0f, g + 0.1f, g + 0.35f);

	// The hall: walls of blocks, open in front. Within a ramp of green plates, a bench, a lift.
	b.tint = kBlocks;
	for (float s : { 0.0f, 1.0f })
		b.box(x0, x1, s > 0.0f ? y1 - 2.4f : y0, s > 0.0f ? y1 : y0 + 2.4f, g - 0.2f, wall);
	b.box(x0, x0 + 2.0f, y0, y1, g - 0.2f, wall);
	b.box(x1 - 2.2f, x1 - 0.1f, y0 + 2.4f, y1 - 2.4f, wall - 2.2f, wall);
	b.tint = kCast;
	b.box(x0 - 0.5f, x1 + 0.35f, y1 - 0.4f, y1 + 0.5f, g - 0.2f, g + 1.6f, 0.12f);
	b.box(x0 - 0.5f, x1 + 0.35f, y0 - 0.5f, y0 + 0.4f, g - 0.2f, g + 1.6f, 0.12f);
	for (float y : { y0 + 1.2f, y1 - 1.2f }) // corners that lorries have run into
	{
		b.tint = kHazard;
		b.box(x1 - 0.8f, x1 + 0.35f, y - 1.5f, y + 1.5f, g + 1.4f, g + 7.4f, 0.1f);
	}
	b.tint = { 0.20f, 0.19f, 0.18f, 0.9f, 0.0f, Ground };
	stripe(b, x0 + 2.0f, x1 - 0.2f, y0 + 2.4f, y1 - 2.4f, g + 0.04f);
	b.tint = kRampGreen;
	for (float y : { -7.6f, 3.2f })
	{
		b.slab({ { -14.0f, g }, { 9.4f, g }, { 9.4f, g + 0.3f }, { 1.6f, g + 3.0f }, { -14.0f, g + 3.0f } }, y, y + 5.4f, 0.12f);
		b.box(-13.6f, 1.4f, y + 0.4f, y + 5.0f, g + 2.95f, g + 3.15f);
	}
	b.tint = kIron;
	b.box(-27.6f, -23.4f, -12.0f, 14.0f, g, g + 5.4f, 0.15f);
	b.tint = kRed;
	b.box(-3.0f, 6.0f, y1 - 5.2f, y1 - 2.5f, g, g + 6.2f, 0.2f);
	b.tint = kSteel;
	for (float z : { 2.0f, 3.6f, 5.2f })
		b.box(-2.6f, 5.6f, y1 - 5.45f, y1 - 5.1f, g + z - 0.6f, g + z + 0.6f, 0.08f);
	b.use(kWhiteTin);
	for (float y : { -7.0f, 8.6f }) // tubes of light under the roof
	{
		b.box(-10.0f, 8.0f, y - 0.8f, y + 0.8f, wall - 2.4f, wall - 1.8f, 0.1f);
		lit(b, { -1.0f, y, wall - 2.42f }, kLeft, kFore, 1.3f, 17.6f);
	}
	for (float y : { -10.0f, -3.4f, 3.2f, 9.8f }) // and on the wall behind, which is what one sees by night
	{
		b.box(x0 + 1.9f, x0 + 2.6f, y - 2.4f, y + 2.4f, 13.6f, 15.0f, 0.1f);
		lit(b, { x0 + 2.6f, y, 14.3f }, kOnFront, kUp, 4.4f, 1.1f);
	}

	// Its flat roof between skirts of slates.
	b.tint = kBayRoof;
	b.box(x0 + 0.2f, x1 - 0.2f, y0 + 1.0f, y1 - 1.0f, wall - 0.4f, roof);
	auto skirt = [&](float s) { // from the ridge down over the wall; s: which side
		const float w = s > 0.0f ? y1 : -y0, in = w - 1.0f, over = w + 4.4f;
		Line section = { { s * in, roof - 1.0f }, { s * over, wall - 1.6f }, { s * over, wall - 0.7f }, { s * in, roof + 0.7f } };
		if (s < 0.0f)
			std::reverse(section.begin(), section.end());
		b.tint = kSlates;
		b.beam(section, -32.4f, 15.0f);
		b.tint = kSlateRidge;
		b.box(-32.6f, 15.2f, s * in - 0.6f, s * in + 0.6f, roof - 0.2f, roof + 1.1f, 0.25f);
		b.tint = { 0.40f, 0.41f, 0.41f, 0.6f, 0.2f, Smooth }; // its gutter and a pipe down
		b.box(-32.4f, 15.0f, s * over - 0.45f, s * over + 0.45f, wall - 2.0f, wall - 1.2f, 0.15f);
	};
	skirt(1.0f);
	skirt(-1.0f);
	b.tint = kSlates;
	b.slab({ { x1 - 1.0f, roof - 1.6f }, { x1 + 2.8f, wall - 1.0f }, { x1 + 2.8f, wall - 0.2f }, { x1 - 1.0f, roof + 0.2f } }, y0 + 0.8f, y1 - 0.8f);

	// The office behind, a storey higher, its end cut off at the corners.
	const Line plan = { { -17.8f, 13.2f }, { -35.6f, 13.2f }, { -43.0f, 6.0f }, { -43.0f, -5.6f }, { -35.6f, -12.0f }, { -17.8f, -12.0f } };
	const Line eave = { { -18.1f, 15.7f }, { -36.6f, 15.7f }, { -45.7f, 7.0f }, { -45.7f, -6.6f }, { -36.6f, -14.5f }, { -18.1f, -14.5f } };
	const Line flatTop = { { -18.5f, 9.0f }, { -35.0f, 9.0f }, { -41.0f, 3.2f }, { -41.0f, -3.2f }, { -35.0f, -8.0f }, { -18.5f, -8.0f } };
	b.tint = kBlocks;
	b.loft({ flat(plan, g - 0.2f), flat(plan, 26.4f) }, false, false);
	b.tint = kCast;
	b.loft({ flat({ { -30.2f, 13.6f }, { -35.8f, 13.6f }, { -43.5f, 6.2f }, { -43.5f, -5.8f }, { -35.8f, -12.5f }, { -30.2f, -12.5f } }, g - 0.2f), flat({ { -30.2f, 13.6f }, { -35.8f, 13.6f }, { -43.5f, 6.2f }, { -43.5f, -5.8f }, { -35.8f, -12.5f }, { -30.2f, -12.5f } }, g + 1.6f) }, false);
	b.tint = kFrame;
	b.loft({ flat(plan, 25.4f), flat(eave, 25.6f), flat(eave, 26.0f) }, false, false);
	b.tint = kSlates;
	b.loft({ flat(eave, 26.0f), flat(eave, 26.6f), flat(flatTop, 30.2f) }, false, false);
	b.tint = kBayRoof;
	++b.shape;
	b.face(flat(flatTop, 29.9f));
	b.use(kSlateRidge);
	for (size_t i = 0; i < flatTop.size(); ++i)
	{
		const P2 p = flatTop[i], q = flatTop[(i + 1) % flatTop.size()], e = eave[i];
		strut(b, { p.x, p.y, 30.1f }, { q.x, q.y, 30.1f }, 1.1f, 0.9f);
		strut(b, { p.x, p.y, 30.2f }, { e.x, e.y, 26.6f }, 0.9f, 0.7f);
	}
	b.use(kBlocks); // its gable stands clear of the roof
	b.plaque({ -18.4f, 0.0f, 0.0f }, kOnFront, kUp, { { -12.0f, roof - 0.6f }, { 13.2f, roof - 0.6f }, { 13.2f, 25.6f }, { 15.4f, 26.6f }, { 9.0f, 30.4f }, { -8.0f, 30.4f }, { -14.2f, 26.6f }, { -12.0f, 25.6f } }, 0.9f);
	const Side brow = { { -17.5f, -12.0f, 0.0f }, kOnFront };
	panes(b, brow, { { 18.0f, 26.9f } }, 2.8f, 3.0f, true, kDarkPane);
	panes(b, brow, { { 5.2f, 26.9f }, { 8.7f, 26.9f } }, 2.8f, 3.0f, true, kDarkPane);
	b.use(kSlateRidge);
	const Side rear = { { -43.0f, 6.0f, 0.0f }, kOnBack };
	panes(b, rear, { { 2.6f, 22.6f }, { 8.2f, 22.6f } }, 3.4f, 3.4f, true, kDarkPane);
	const Side cut = { { -35.6f, 13.2f, 0.0f }, unit(V3{ -7.4f, -7.2f, 0.0f }) };
	panes(b, cut, { { 5.2f, 22.6f } }, 3.2f, 3.4f, true, kDarkPane);
	const Side cut2 = { { -43.0f, -5.6f, 0.0f }, unit(V3{ 7.4f, -6.4f, 0.0f }) };
	panes(b, cut2, { { 4.9f, 22.6f } }, 3.2f, 3.4f, true, kDarkPane);
	const Tint leaf = { 0.44f, 0.465f, 0.48f, 0.55f, 0.1f, Smooth };
	b.use(leaf);
	door(b, { -43.0f, 2.0f, g }, kOnBack, 4.6f, 9.6f, leaf);
	door(b, { 1.8f, y1, g }, kOnLeft, 5.0f, 10.4f, leaf);
	door(b, { -21.6f, y0, g }, kFore, 5.0f, 10.4f, leaf);
	windows(b, { -17.0f, y1, 12.2f }, kOnLeft, { 8.6f, 0.0f, 0.0f }, 2, 4.0f, 4.2f);
	windows(b, { -8.0f, y0, 12.2f }, kFore, { 9.0f, 0.0f, 0.0f }, 2, 4.0f, 4.2f);

	workshopBoard(b);
	// On the roof: a yellow machine and a green one, joined by pipes.
	b.use({ 0.66f, 0.61f, 0.27f, 0.6f, 0.0f, Painted, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f });
	b.beam({ { -9.4f, roof }, { -3.4f, roof }, { -4.0f, roof + 3.6f }, { -8.8f, roof + 3.6f } }, -10.2f, 1.2f, 0.2f);
	b.tint = kGrille;
	b.louvre({ -4.5f, -6.4f, roof + 3.6f }, kFore, kLeft, 7.0f, 3.0f, 6, 0.25f);
	b.louvre({ 1.2f, -6.4f, roof + 1.8f }, kOnFront, kUp, 3.6f, 1.8f, 4, 0.2f);
	b.use(kOlive);
	b.box(-9.8f, -5.6f, -0.8f, 10.4f, roof, roof + 3.4f, 0.25f);
	repeat(b, { 0.0f, 1.3f, 0.0f }, 8);
	b.tint = { 0.13f, 0.19f, 0.095f, 0.6f };
	b.box(-10.0f, -5.4f, 0.1f, 0.55f, roof + 0.2f, roof + 3.6f, 0.1f);
	b.use(kGalvanised);
	for (float x : { -8.6f, -6.6f })
		pipe(b, { { x, -3.8f, roof + 1.6f }, { x, -0.6f, roof + 1.6f } }, 0.4f, 8);
	vent(b, 6.0f, 1.0f, roof, 5.0f, 5.0f);

	// The yard behind the fence.
	const Ring wire = { { -31.0f, 17.3f, g }, { -51.6f, 17.3f, g }, { -51.6f, -15.2f, g }, { -31.0f, -15.2f, g } };
	const float high = 15.6f;
	rails(b, { wire[0] + kUp * 0.2f, wire[1] + kUp * 0.2f, wire[2] + kUp * 0.2f, wire[3] + kUp * 0.2f }, high, kGalvanised, 11.0f, 0.26f);
	for (size_t i = 0; i + 1 < wire.size(); ++i)
		b.mesh(wire[i] + kUp * 0.1f, wire[i + 1] + kUp * 0.1f, high);
	b.use(kGalvanised);
	for (size_t i = 1; i < 3; ++i)
		b.turned(wire[i], wire[i] + kUp * (high + 1.6f), { { 0.0f, 0.75f }, { 0.97f, 0.75f }, { 1.0f, 0.4f } }, 10);
	braced(b, { -47.4f, 10.0f, g }, 6.0f, 6.2f, 8.4f, 3.0f);
	braced(b, { -47.6f, 1.2f, g }, 5.6f, 6.4f, 8.6f, -4.0f);
	braced(b, { -47.0f, -5.8f, g }, 5.0f, 5.0f, 5.0f, 8.0f);

	// Things that wait on both sides.
	braced(b, { 7.8f, -29.0f, 0.0f }, 9.6f, 6.0f, 4.8f, 1.0f);
	braced(b, { -3.2f, -30.2f, 0.0f }, 9.6f, 6.0f, 4.8f, -2.0f);
	braced(b, { 2.8f, -30.0f, 4.9f }, 9.8f, 5.9f, 4.7f, 1.5f);
	chest(b, { 28.4f, -29.6f, 0.0f }, 8.2f, 5.0f, 2.3f, 8.0f);
	chest(b, { 28.6f, -29.9f, 2.4f }, 8.0f, 5.2f, 2.3f, -7.0f);
	chest(b, { 24.6f, -39.0f, 0.0f }, 6.6f, 4.6f, 1.6f, 8.0f, { 0.24f, 0.33f, 0.21f, 0.7f });
	b.use(kOlive);
	tyreStack(b, { 9.9f, 23.2f, g }, 3);
	tyreStack(b, { 2.6f, 26.0f, 0.95f }, 1);
	tyreStack(b, { 3.0f, 23.0f, g }, 3);
	b.tint = kRed; // the pump for air
	b.box(-9.0f, -6.6f, y1 + 0.4f, y1 + 2.2f, g, g + 5.6f, 0.2f);
	b.tint = kSignWhite;
	b.plaque({ -7.8f, y1 + 2.2f, g + 4.2f }, kOnLeft, kUp, 1.7f, 1.5f, 0.15f);

	flagPole(b, -44.5f, 23.6f, 0.0f, 43.2f, 0.5f);
	b.use(kGunmetal);
	warningLamp(b, "RUNWAYLIGHT06", "LAMP1", { 56.5f, 20.0f, g }, 0.62f);
	warningLamp(b, "RUNWAYLIGHT07", "LAMP2", { 45.3f, -13.3f, g }, 0.62f);
}
void repairBayFlag(Builder &b) { holdersFlag(b, { -44.5f, 23.35f, 36.9f }, 0.79f); }

// ---- the reinforcement pad -----------------------------------------------------------------------

const Tint kPadStone = { 0.39f, 0.375f, 0.335f, 0.92f, 0.0f, Ground }, kPadPale = { 0.50f, 0.485f, 0.44f, 0.9f, 0.0f, Concrete }, kPadDark = { 0.225f, 0.215f, 0.195f, 0.92f, 0.0f, Concrete }, kTowerWall = { 0.50f, 0.445f, 0.385f, 0.88f, 0.0f, Concrete }, kTowerDark = { 0.375f, 0.33f, 0.28f, 0.9f, 0.0f, Concrete }, kCoping = { 0.60f, 0.57f, 0.46f, 0.85f, 0.0f, Concrete };
const float kTowerX = -21.8f, kTowerY = 32.0f;

Line around(float half) { return rect(kTowerX - half, kTowerX + half, kTowerY - half, kTowerY + half); }

// Where they land.
void landingPad(Builder &b)
{
	const float z = 1.45f; // below 1.6, where ruins begin to bend
	const Line foot = { { -36.9f, 21.2f }, { -36.9f, -30.5f }, { -15.6f, -51.6f }, { 15.6f, -51.6f }, { 36.9f, -30.5f }, { 36.9f, 21.2f } };
	const Line top = { { -34.8f, 21.0f }, { -34.8f, -28.4f }, { -14.4f, -48.4f }, { 14.4f, -48.4f }, { 34.8f, -28.4f }, { 34.8f, 21.0f } };
	b.tint = kPadDark;
	b.loft({ flat(foot, -0.8f), flat(foot, 0.1f), flat(top, z - 0.15f) }, false, false);
	b.tint = kPadStone;
	b.plates = 2.6f;
	Line inner = top;
	for (P2 &p : inner)
		p = { p.x * 0.995f, p.y * 0.995f };
	b.loft({ flat(top, z - 0.15f), flat(inner, z) }, false, true);
	b.plates = 1.25f;
	// Slabs let in later, lighter or darker, and covers.
	const float s = z + 0.02f;
	b.tint = kPadPale;
	b.plate({ { 7.4f, 3.4f }, { 17.6f, 3.4f }, { 17.6f, 17.4f }, { 12.2f, 17.4f }, { 12.2f, 9.0f }, { 7.4f, 9.0f } }, z - 0.1f, z + 0.3f, 0.12f);
	b.box(-34.4f, -24.2f, 14.6f, 20.4f, z - 0.1f, z + 0.25f, 0.1f);
	b.box(19.0f, 34.2f, 15.0f, 20.4f, z - 0.1f, z + 0.25f, 0.1f);
	stripe(b, 26.4f, 33.6f, -14.0f, 1.4f, s);
	b.tint = kPadDark;
	b.plate({ { 9.8f, -41.4f }, { 14.6f, -41.4f }, { 14.6f, -26.4f }, { 12.0f, -26.4f }, { 12.0f, -35.6f }, { 9.8f, -35.6f } }, z - 0.1f, z + 0.12f);
	b.box(-11.8f, -3.8f, -42.4f, -35.6f, z - 0.1f, z + 0.12f);
	b.box(0.6f, 2.8f, -48.6f, -42.0f, z - 0.1f, z + 0.12f);
	b.box(9.6f, 10.8f, -11.8f, -9.0f, z - 0.1f, z + 0.12f);
	for (float y : { 14.0f, -4.2f }) // the joints between the great slabs
		b.box(-34.6f, 34.6f, y - 0.16f, y + 0.16f, z - 0.1f, z + 0.03f);
	b.box(-3.9f, -3.5f, -48.2f, 20.8f, z - 0.1f, z + 0.035f);
	// The rings, and boxes on both sides where nobody may stand.
	const float cx = 0.0f, cy = -15.4f, m = z + 0.16f;
	b.tint = { 0.86f, 0.86f, 0.83f, 0.8f, 0.0f, Marking, 0.42f, 0.40f, 0.36f };
	circle(b, cx, cy, 17.0f, 1.25f, m, 40);
	circle(b, cx, cy, 8.1f, 1.1f, m, 28);
	stripe(b, cx + 16.8f, cx + 22.0f, cy - 0.5f, cy + 0.5f, m);
	stripe(b, cx - 22.0f, cx - 16.8f, cy - 0.5f, cy + 0.5f, m);
	stripe(b, cx - 0.5f, cx + 0.5f, cy + 16.8f, cy + 21.2f, m);
	stripe(b, cx - 0.5f, cx + 0.5f, cy - 21.4f, cy - 16.8f, m);
	const Tint yellow = { 0.80f, 0.70f, 0.08f, 0.8f, 0.0f, Marking, 0.42f, 0.40f, 0.34f };
	for (float way : { 1.0f, -1.0f }) // each an oblong with its far end aslant, and bars across
	{
		b.use(yellow);
		auto q = [&](P2 p0, P2 p1, P2 p2, P2 p3) { // corners as for the box in front; mirrored for the other
			Ring r;
			for (P2 p : { p0, p1, p2, p3 })
				r.push_back({ way * p.x, p.y, m });
			if (way < 0.0f)
				std::reverse(r.begin(), r.end());
			++b.shape;
			b.face(r);
		};
		const float in = 20.2f, out = 29.6f, near = 12.2f, w = 0.75f;
		q({ in, -37.4f }, { in + w, -36.85f }, { in + w, near }, { in, near });
		q({ out - w, -29.85f }, { out, -29.3f }, { out, near }, { out - w, near });
		q({ in + w, near - w }, { out - w, near - w }, { out - w, near }, { in + w, near });
		for (int i = 0; i < 10; ++i)
		{
			const float y = 5.0f - 4.6f * static_cast<float>(i);
			q({ in + w, y - 0.45f }, { out - w, y + 7.0f - 0.45f }, { out - w, y + 7.0f + 0.35f }, { in + w, y + 0.35f });
		}
	}
	b.use(kPadStone);
	// The team's panel, sunk into a frame.
	b.tint = kPadDark;
	b.frame(-18.6f, -3.8f, 7.6f, 14.8f, z - 0.1f, 1.3f, 0.55f);
	b.tint = kTeam;
	b.box(-17.4f, -5.0f, 8.8f, 13.6f, z - 0.1f, z + 0.35f, 0.12f);
	b.box(-15.6f, -11.8f, 9.8f, 12.6f, z + 0.3f, z + 0.65f, 0.12f);
	b.box(-10.6f, -6.6f, 9.8f, 12.6f, z + 0.3f, z + 0.65f, 0.12f);
	// The lamps on its corners, all on one joint of the game's.
	const Ring lamps = { { -33.2f, 19.6f, z }, { 33.2f, 19.6f, z }, { 33.2f, -27.6f, z }, { -33.2f, -27.6f, z } };
	b.on("REDLIGHT01", "REDLIGHT01");
	std::vector<Stamp> four;
	for (V3 p : lamps)
		four.push_back({ b.part, p - lamps[0] });
	b.stamps = four;
	b.tint = kGunmetal;
	b.turned(lamps[0] - kUp * 0.05f, lamps[0] + kUp * 0.6f, { { 0.0f, 1.2f }, { 0.5f, 1.1f }, { 0.6f, 0.75f }, { 1.0f, 0.75f } }, 10);
	b.on("LAMPS", "REDLIGHT01", "REDLIGHT01", Light);
	for (Stamp &p : four)
		p.part = b.part;
	b.stamps = four;
	b.tint = { 0.95f, 0.10f, 0.05f, 0.9f, 0.0f, Glow };
	b.turned(lamps[0] + kUp * 0.55f, lamps[0] + kUp * 1.7f, { { 0.0f, 0.62f }, { 0.55f, 0.6f }, { 0.88f, 0.34f }, { 1.0f, 0.0f } }, 10, false);
	b.on("BODY");
}
// The path from the pad round to the tower and up to its door below.
void gangway(Builder &b)
{
	const float z = 1.55f;
	const Tint slab = { 0.50f, 0.48f, 0.435f, 0.9f, 0.0f, Ground }, edge = { 0.40f, 0.38f, 0.34f, 0.9f, 0.0f, Concrete };
	b.use(slab);
	b.plate({ { -2.4f, 20.8f }, { 11.4f, 20.8f }, { 11.4f, 47.4f }, { 10.2f, 50.2f }, { 7.6f, 51.4f }, { -2.4f, 51.4f } }, 0.0f, z, 0.25f);
	b.slab({ { -20.8f, 6.8f }, { -2.4f, -0.1f }, { -2.4f, z }, { -20.8f, 8.7f } }, 40.4f, 51.4f, 0.15f);
	b.slab({ { -29.4f, 7.2f }, { -20.7f, 7.0f }, { -20.7f, 8.7f }, { -29.4f, 8.7f } }, 40.4f, 51.4f, 0.15f);
	b.tint = edge;
	for (float y : { 30.8f, 40.6f })
		b.box(-2.3f, 11.3f, y - 0.16f, y + 0.16f, z - 0.1f, z + 0.03f);
	for (float t : { 0.33f, 0.66f })
	{
		const float x = -2.4f - 18.4f * t, h = z + 7.15f * t;
		b.box(x - 0.18f, x + 0.18f, 40.7f, 51.2f, h - 0.3f, h + 0.06f);
	}
	b.tint = kGreenIron; // posts under the high end
	for (float y : { 42.0f, 49.8f })
	{
		strut(b, { -28.2f, y, 0.0f }, { -28.2f, y, 7.4f }, 0.9f, 0.9f);
		strut(b, { -20.4f, y, 0.0f }, { -20.4f, y, 7.4f }, 0.9f, 0.9f);
	}
	strut(b, { -28.2f, 49.8f, 0.6f }, { -20.4f, 49.8f, 7.0f }, 0.5f, 0.5f);
	strut(b, { -28.2f, 49.8f, 7.0f }, { -20.4f, 49.8f, 0.6f }, 0.5f, 0.5f);
	const float o = 50.8f;
	rails(b, { { 10.8f, 22.0f, z }, { 10.8f, 47.2f, z }, { 9.8f, 49.6f, z }, { 7.4f, o, z }, { -2.4f, o, z }, { -20.8f, o, 8.7f }, { -29.0f, o, 8.7f }, { -29.0f, 45.8f, 8.7f } }, 3.9f, kGreenIron, 3.7f, 0.24f);
}
void controlTower(Builder &b)
{
	const V3 o = { kTowerX, kTowerY, 0.0f };
	// Legs in pairs on every corner, stays between them.
	b.use(kGreenIron);
	for (int i = 0; i < 4; ++i)
	{
		b.aim(o, 0.0f, 90.0f * static_cast<float>(i));
		for (float s : { -1.0f, 1.0f })
		{
			strut(b, { 12.4f, s * 6.4f, 0.2f }, { 8.2f, s * 6.4f, 11.4f }, 1.9f, 1.6f);
			b.tint = kCast;
			b.box(10.8f, 14.0f, s * 6.4f - 1.6f, s * 6.4f + 1.6f, -0.2f, 0.9f, 0.15f);
			b.tint = kGreenIron;
			strut(b, { 11.0f, s * 5.6f, 4.0f }, { 8.8f, 0.0f, 9.8f }, 0.7f, 0.6f);
			strut(b, { 12.2f, s * 5.6f, 1.2f }, { 10.4f, 0.0f, 5.8f }, 0.6f, 0.5f);
		}
		b.box(7.6f, 9.0f, -8.8f, 8.8f, 9.6f, 11.6f, 0.15f);
	}
	// The shaft: it widens under the gallery.
	b.level();
	b.use(kTowerDark);
	b.loft({ flat(around(8.6f), 11.0f), flat(around(8.6f), 22.6f), flat(around(9.3f), 25.6f), flat(around(9.5f), 30.0f) }, true, false);
	b.tint = kTowerWall;
	b.loft({ flat(around(9.3f), 30.0f), flat(around(9.3f), 46.8f) }, false, false);
	b.tint = kTowerDark; // the gallery: a trough with a breast wall
	b.loft({ flat(around(9.4f), 28.4f), flat(around(12.4f), 29.4f), flat(around(13.3f), 30.4f), flat(around(13.3f), 35.0f) }, false, false);
	b.tint = kCoping;
	b.frame(kTowerX - 13.6f, kTowerX + 13.6f, kTowerY - 13.6f, kTowerY + 13.6f, 34.6f, 1.5f, 0.9f);
	b.tint = kPadPale;
	b.box(kTowerX - 12.4f, kTowerX + 12.4f, kTowerY - 12.4f, kTowerY + 12.4f, 30.2f, 31.2f);
	b.tint = kTowerDark;
	b.frame(kTowerX - 13.0f, kTowerX + 13.0f, kTowerY - 13.0f, kTowerY + 13.0f, 31.0f, 0.9f, 3.8f);
	const float h = 13.0f, gz = 35.4f;
	rails(b, { { kTowerX - h, kTowerY - h, gz }, { kTowerX + h, kTowerY - h, gz }, { kTowerX + h, kTowerY + h, gz }, { kTowerX - h, kTowerY + h, gz }, { kTowerX - h, kTowerY - h, gz } }, 2.7f, kGreenIron, 3.7f, 0.24f);
	for (float sx : { -1.0f, 1.0f }) // iron on its corners
		for (float sy : { -1.0f, 1.0f })
		{
			const float x = kTowerX + sx * 13.2f, y = kTowerY + sy * 13.2f;
			b.use(kGreenIron);
			b.box(x - 1.1f, x + 1.1f, y - 1.1f, y + 1.1f, 29.6f, 34.9f, 0.25f);
			b.tint = kGalvanised;
			for (float z : { 30.4f, 33.6f })
				b.box(x - 1.45f, x + 1.45f, y - 1.45f, y + 1.45f, z, z + 0.5f, 0.12f);
		}
	// The room above: a door to the gallery in front, windows under little roofs on the other sides.
	const Side front = sideOf(Front, kTowerX - 9.3f, kTowerX + 9.3f, kTowerY - 9.3f, kTowerY + 9.3f);
	b.use(kGreenIron);
	b.plaque(front.at(11.2f, 36.0f), kOnFront, kUp, 6.2f, 10.0f, 0.4f, 0.1f);
	door(b, front.at(11.2f, 31.2f, 0.3f), kOnFront, 4.4f, 8.6f, { 0.52f, 0.54f, 0.54f, 0.5f, 0.1f, Smooth });
	for (Facing f : { Left, Back, Right })
	{
		const Side s = sideOf(f, kTowerX - 9.3f, kTowerX + 9.3f, kTowerY - 9.3f, kTowerY + 9.3f);
		panes(b, s, { { 9.3f, 38.4f } }, 4.2f, 3.8f, false, kDarkPane);
		lit(b, s.at(9.3f, 38.4f, 0.3f), s.right, kUp, 3.8f, 3.6f);
		b.use({ 0.74f, 0.74f, 0.72f, 0.5f, 0.2f, Smooth });
		const V3 at = s.at(9.3f, 41.6f), side = s.right * 2.9f, out = s.out() * 2.3f - kUp * 0.9f;
		b.block({ { at - side, at + side, at + side + kUp * 0.4f, at - side + kUp * 0.4f }, { at - side + out, at + side + out, at + side + out + kUp * 0.3f, at - side + out + kUp * 0.3f } });
	}
	b.use(kCoping);
	b.frame(kTowerX - 10.0f, kTowerX + 10.0f, kTowerY - 10.0f, kTowerY + 10.0f, 46.2f, 2.0f, 1.8f);
	b.tint = kPadDark;
	++b.shape;
	b.face(rectAt(kTowerX - 8.4f, kTowerX + 8.4f, kTowerY - 8.4f, kTowerY + 8.4f, 46.2f));
	b.tint = kTeam; // the skylight, in the team's colour
	b.loft({ flat(around(5.4f), 46.1f), flat(around(5.4f), 46.9f), flat(around(4.2f), 47.6f), flat(around(4.0f), 47.9f), flat(around(2.6f), 48.3f) }, false);
	b.tint = kTowerDark;
	b.frame(kTowerX - 5.9f, kTowerX + 5.9f, kTowerY - 5.9f, kTowerY + 5.9f, 46.1f, 0.7f, 0.5f);
	b.tint = kIron;
	b.box(kTowerX + 6.2f, kTowerX + 8.0f, kTowerY - 5.0f, kTowerY - 1.0f, 46.2f, 48.0f, 0.2f);
	// Downpipes, stains of rust under them come by themselves.
	for (float y : { -7.6f, 7.6f })
		bar(b, { kTowerX - 9.6f, kTowerY + y, 31.0f }, { kTowerX - 9.6f, kTowerY + y, 46.2f }, 0.28f);
}
// On its roof: a mast, and what turns round it, a dish below and a curved plate with holes above.
void padRadar(Builder &b)
{
	const V3 m = { -27.1f, 27.8f, 0.0f };
	b.use(kPalePipe);
	b.turned(m + kUp * 46.0f, m + kUp * 64.8f, { { 0.0f, 0.9f }, { 0.03f, 0.9f }, { 0.04f, 0.42f }, { 0.76f, 0.36f }, { 0.78f, 0.24f }, { 1.0f, 0.12f } }, 10);
	const Tint pale = { 0.62f, 0.62f, 0.60f, 0.45f, 0.2f, Smooth };
	b.on("CYLINDER02", "CYLINDER02");
	b.tint = kGunmetal;
	b.turned(m + kUp * 50.0f, m + kUp * 53.2f, { { 0.0f, 0.75f }, { 0.1f, 0.95f }, { 0.9f, 0.95f }, { 1.0f, 0.75f } }, 10);
	const V3 way = unit(V3{ -0.45f, -0.86f, 0.24f }), hub = m + V3{ 0.0f, 0.0f, 51.5f } + way * 1.4f;
	b.tint = pale;
	b.turned(hub, hub + way * 2.0f, { { 0.0f, 0.5f }, { 0.12f, 1.4f }, { 0.42f, 2.7f }, { 1.0f, 3.9f }, { 1.02f, 3.75f }, { 0.52f, 2.5f }, { 0.25f, 1.2f }, { 0.2f, 0.0f } }, 24, false);
	b.tint = kGunmetal;
	b.turned(hub + way * 0.3f, hub + way * 3.0f, { { 0.0f, 0.18f }, { 0.75f, 0.14f }, { 0.76f, 0.42f }, { 1.0f, 0.3f } }, 8);
	b.turned(m + V3{ 0.0f, 0.0f, 51.5f }, hub + way * 0.2f, { { 0.0f, 0.45f }, { 1.0f, 0.45f } }, 8);
	b.on("BOX01", "BOX01");
	b.tint = kGunmetal;
	b.turned(m + kUp * 57.0f, m + kUp * 59.4f, { { 0.0f, 0.55f }, { 0.1f, 0.7f }, { 0.9f, 0.7f }, { 1.0f, 0.55f } }, 10);
	auto p = [&](int i, float z, float r) { const float a = (113.0f + 19.0f * static_cast<float>(i)) * 0.0174533f; return V3{ m.x + r * std::cos(a) + 0.2f, m.y + r * std::sin(a) - 1.1f, z }; };
	b.tint = { 0.70f, 0.70f, 0.67f, 0.4f, 0.2f, Smooth };
	std::vector<Ring> curve;
	for (int i = 0; i <= 7; ++i)
		curve.push_back({ p(i, 56.5f, 3.3f), p(i, 56.5f, 3.6f), p(i, 59.8f, 3.6f), p(i, 59.8f, 3.3f) });
	b.block(curve);
	b.tint = kBore;
	for (int i = 0; i < 7; ++i)
		for (float z : { 57.4f, 59.1f })
		{
			const V3 c = (p(i, z, 3.45f) + p(i + 1, z, 3.45f)) * 0.5f, n = unit(V3{ c.x - m.x - 0.2f, c.y - m.y + 1.1f, 0.0f });
			b.plaque(c + n * 0.13f, cross(kUp, n), kUp, round(0.0f, 0.0f, 0.36f, 8), 0.04f);
			b.plaque(c - n * 0.13f, cross(kUp, n * -1.0f), kUp, round(0.0f, 0.0f, 0.36f, 8), 0.04f);
		}
	b.tint = kGunmetal;
	for (int i : { 2, 5 })
		bar(b, m + kUp * 58.2f, p(i, 58.2f, 3.35f), 0.17f);
	b.on("BODY");
}
void reinforcementPad(Builder &b)
{
	begin(b);
	b.gives(16.0f, -30.0f, 12.0f);
	b.gives(-20.0f, 32.0f, 10.0f);
	landingPad(b);
	gangway(b);
	controlTower(b);
	padRadar(b);
	// The pole for the flag on its foot, which is the team's too.
	const V3 f = { 15.55f, 25.2f, 0.0f };
	auto foot = [&](float half, float z) { return rectAt(f.x - half, f.x + half, f.y - half, f.y + half, z); };
	b.use(kTeam);
	b.loft({ foot(3.6f, -0.1f), foot(3.6f, 1.3f), foot(3.1f, 1.7f), foot(1.6f, 6.9f), foot(1.2f, 7.2f) }, false);
	b.tint = kGunmetal;
	b.frame(f.x - 3.8f, f.x + 3.8f, f.y - 3.8f, f.y + 3.8f, -0.1f, 0.6f, 0.5f);
	flagPole(b, f.x, f.y + 0.6f, 7.0f, 32.0f, 0.45f);
	// Floodlights by the way up.
	for (V3 p : { V3{ -8.4f, 45.4f, 37.6f }, V3{ -8.4f, 18.6f, 37.6f } })
	{
		b.use(kIron);
		b.turned(p, p + kUp * 2.0f, { { 0.0f, 0.3f }, { 1.0f, 0.3f } }, 6);
		b.aim(p + kUp * 2.6f, -24.0f, p.y > 30.0f ? 10.0f : -10.0f);
		b.box(-0.8f, 0.8f, -1.5f, 1.5f, -0.9f, 0.9f, 0.2f);
		b.tint = kLamp;
		b.plaque({ 0.8f, 0.0f, 0.0f }, kOnFront, kUp, 2.4f, 1.3f, 0.06f);
		lit(b, { 0.86f, 0.0f, 0.0f }, kOnFront, kUp, 2.4f, 1.3f);
		b.level();
	}
}
void reinforcementPadFlag(Builder &b) { holdersFlag(b, { 15.55f, 25.8f, 27.7f }, 0.79f); }
}

const std::vector<Design> &designsNeutralTech()
{
	static const std::vector<Design> s_designs = {
		bright(1.32f, { "zbhospital", {}, {}, {}, hospital, false, true, 4096u }),
		bright(1.0f, { "zbhospital_a1", {}, {}, {}, hospitalLamps, false, true, 512u }),
		bright(1.23f, { "zbhospital_f", {}, {}, {}, hospitalFlag, false, true, 1024u }),
		bright(1.45f, { "zbhospibib", {}, {}, {}, hospitalGround, false, true, 4096u }),
		bright(1.44f, { "zbrefinery", {}, {}, {}, refinery, false, true, 4096u }),
		bright(1.0f, { "zbrefinery_a1", {}, {}, {}, refineryLamps, false, true, 512u }),
		bright(1.22f, { "zbrefinery_f", {}, {}, {}, refineryFlag, false, true, 1024u }),
		bright(1.26f, { "zbrprbay", {}, {}, {}, repairBay, false, true, 4096u }),
		bright(1.26f, { "zbrprbay_f", {}, {}, {}, repairBayFlag, false, true, 1024u }),
		bright(1.27f, { "zblndbay", {}, {}, {}, reinforcementPad, false, true, 4096u }),
		bright(1.20f, { "zblndbay_f", {}, {}, {}, reinforcementPadFlag, false, true, 1024u }),
	};
	return s_designs;
}

}
}
}
