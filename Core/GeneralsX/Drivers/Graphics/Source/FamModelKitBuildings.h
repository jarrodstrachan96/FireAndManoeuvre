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

// FILE: FamModelKitBuildings.h /////////////////////////////////////////////////////
// Fire & Manoeuvre: what structures of every side are put together from; see FamModel.h.
// Walls, windows that light up at night, doors, girders, fences, machines, crates and sandbags.
/////////////////////////////////////////////////////////////////////////////////
#pragma once

#include "FamModelBuilder.h"

#include <string>

namespace GeneralsX
{
namespace Graphics
{
namespace FamModel
{
const Tint kClad = { 0.71f, 0.655f, 0.53f, 0.8f, 0.0f, Wall }, kCast = { 0.52f, 0.465f, 0.365f, 0.88f, 0.0f, Concrete }, kSlab = { 0.47f, 0.435f, 0.375f, 0.9f, 0.0f, Ground },
	kFelt = { 0.235f, 0.21f, 0.17f, 0.95f, 0.0f, Deck }, kTin = { 0.50f, 0.505f, 0.545f, 0.42f, 0.3f, Sheet }, kDarkTin = { 0.30f, 0.305f, 0.335f, 0.45f, 0.35f, Sheet },
	kTrim = { 0.53f, 0.50f, 0.42f, 0.7f, 0.0f, Smooth }, kWhiteTin = { 0.60f, 0.60f, 0.595f, 0.5f, 0.1f, Smooth }, kDoor = { 0.21f, 0.27f, 0.22f, 0.6f, 0.0f, Smooth },
	kStone = { 0.44f, 0.445f, 0.40f, 0.8f, 0.0f, Smooth }, kIron = { 0.31f, 0.31f, 0.32f, 0.5f, 0.6f }, kPlank = { 0.55f, 0.44f, 0.25f, 0.85f, 0.0f, Wood },
	kRust = { 0.42f, 0.17f, 0.11f, 0.8f, 0.1f }, kYellowLine = { 0.69f, 0.50f, 0.15f, 0.85f, 0.0f, Marking, 0.43f, 0.40f, 0.34f }, kWhiteLine = { 0.74f, 0.73f, 0.68f, 0.85f, 0.0f, Marking, 0.40f, 0.375f, 0.33f },
	kRedLine = { 0.50f, 0.13f, 0.10f, 0.85f, 0.0f, Marking, 0.36f, 0.30f, 0.27f }, kDarkLine = { 0.13f, 0.125f, 0.12f, 0.9f, 0.0f, Marking, 0.38f, 0.35f, 0.30f }, kPath = { 0.42f, 0.42f, 0.435f, 0.85f, 0.0f, Ground },
	kTarmac = { 0.27f, 0.255f, 0.23f, 0.92f, 0.0f, Ground }, kBag = { 0.50f, 0.455f, 0.335f, 0.95f, 0.0f, Concrete }, kGlow = { 1.0f, 0.86f, 0.52f, 0.9f, 0.0f, Glow };

inline void begin(Builder &b)
{
	b.metre = 0.11f;
	b.plates = 1.25f;
	b.on("BODY");
}
inline Line rect(float x0, float x1, float y0, float y1) { return { { x0, y0 }, { x1, y0 }, { x1, y1 }, { x0, y1 } }; }
inline Ring flat(const Line &plan, float z) { Ring r; for (P2 p : plan) r.push_back({ p.x, p.y, z }); return r; }
inline Ring rectAt(float x0, float x1, float y0, float y1, float z) { return flat(rect(x0, x1, y0, y1), z); }

// Shines in the dark; when it was hit, few still do.
inline void lit(Builder &b, V3 at, V3 right, V3 up, float w, float h)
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
	b.tint = kGlow;
	const bool was = b.hidden;
	const int nth = b.chart % 7;
	b.hidden = was || (b.wear == Damaged && nth < 4) || (b.wear == Ruined && nth < 6);
	const V3 r = unit(right) * (w * 0.5f), u = unit(up) * (h * 0.5f), o = at + unit(cross(right, up)) * 0.06f;
	++b.shape;
	b.face({ o - r - u, o + r - u, o + r + u, o - r + u });
	b.hidden = was;
}
// Two panes in a frame with a sill. at: its middle, on the wall.
inline void window(Builder &b, V3 at, V3 right, float w = 2.6f, float h = 4.2f)
{
	const V3 out = unit(cross(right, kUp));
	b.tint = kTrim;
	b.plaque(at, right, kUp, w + 1.0f, h + 1.0f, 0.3f, 0.1f);
	b.tint = kGlass;
	for (float side : { -1.0f, 1.0f })
	{
		b.plaque(at + out * 0.3f + kUp * (side * h * 0.25f), right, kUp, w, h * 0.42f, 0.1f);
		lit(b, at + out * 0.4f + kUp * (side * h * 0.25f), right, kUp, w * 0.94f, h * 0.38f);
	}
	b.tint = kTrim;
	b.plaque(at - kUp * (h * 0.5f + 0.55f), right, kUp, w + 1.6f, 0.5f, 0.75f, 0.1f);
}
// The same n times, each step further.
inline void windows(Builder &b, V3 at, V3 right, V3 step, int n, float w = 2.6f, float h = 4.2f)
{
	b.stamps.clear();
	for (int i = 0; i < n; ++i)
		b.stamps.push_back({ b.part, b.turnedTo(step * static_cast<float>(i)) });
	window(b, at, right, w, h);
	b.use(b.tint);
}
// at: the middle of its foot.
inline void door(Builder &b, V3 at, V3 right, float w, float h, Tint leaf = kDoor)
{
	const V3 out = unit(cross(right, kUp)), up = kUp * (h * 0.5f);
	b.tint = kTrim;
	b.plaque(at + up, right, kUp, w + 1.2f, h + 0.7f, 0.35f, 0.12f);
	b.tint = leaf;
	b.plaque(at + up * 0.98f + out * 0.3f, right, kUp, w, h * 0.97f, 0.3f, 0.12f);
	b.plaque(at + up * 1.4f + out * 0.55f, right, kUp, w * 0.7f, h * 0.3f, 0.12f, 0.05f);
	b.plaque(at + up * 0.55f + out * 0.55f, right, kUp, w * 0.7f, h * 0.36f, 0.12f, 0.05f);
	b.tint = kSteel;
	b.plaque(at + up * 0.95f + out * 0.6f + unit(right) * (w * 0.36f), right, kUp, 0.3f, 0.7f, 0.25f);
	b.tint = kTrim;
	b.plaque(at + kUp * (h + 1.3f), right, kUp, w * 0.4f, 0.7f, 0.9f, 0.15f); // its lamp
	lit(b, at + kUp * (h + 1.3f) + out * 0.9f, right, kUp, w * 0.34f, 0.5f);
}
// A door of slats that rolls up.
inline void shutter(Builder &b, V3 at, V3 right, float w, float h, Tint slat = kTin)
{
	const V3 out = unit(cross(right, kUp));
	b.tint = kGrille;
	b.plaque(at + kUp * (h * 0.5f), right, kUp, w, h, 0.05f);
	slat.kind = Smooth;
	b.tint = slat;
	const int n = std::max(static_cast<int>(h / 1.5f), 2);
	const float step = h / static_cast<float>(n);
	b.stamps.clear();
	for (int i = 0; i < n; ++i)
		b.stamps.push_back({ b.part, b.turnedTo(kUp * (step * static_cast<float>(i))) });
	b.plaque(at + kUp * (step * 0.5f) + out * 0.03f, right, kUp, w, step * 0.9f, 0.28f, 0.1f);
	b.use(slat);
}
// A star painted on something round: laid round the axis through at, its middle where out points from
// there, one point towards up (at a right angle to the axis and to out).
inline void roundStar(Builder &b, V3 at, V3 up, V3 out, float radius, float size)
{
	const V3 along = cross(up, out);
	auto point = [&](int i, float far) {
		const float a = 0.6283185f * static_cast<float>(i), d = far * size * ((i & 1) ? 0.40f : 1.0f), round = d * std::cos(a) / radius;
		return at + along * (d * std::sin(a)) + out * (radius * std::cos(round)) + up * (radius * std::sin(round));
	};
	for (int i = 0; i < 10; ++i)
	{
		b.face({ point(0, 0.0f), point(i + 1, 0.5f), point(i, 0.5f) });
		b.face({ point(i, 0.5f), point(i + 1, 0.5f), point(i + 1, 1.0f), point(i, 1.0f) });
	}
}
inline void bar(Builder &b, V3 from, V3 to, float r) { b.turned(from, to, { { 0.0f, r }, { 1.0f, r } }, 4); }
// A flat girder: two chords and what joins them. up: from the lower to the upper one.
inline void truss(Builder &b, V3 from, V3 to, V3 up, int bays, float r = 0.24f)
{
	const V3 step = (to - from) * (1.0f / static_cast<float>(bays));
	bar(b, from, to, r);
	bar(b, from + up, to + up, r);
	const std::vector<Stamp> was = b.stamps;
	std::vector<Stamp> two = {}, posts = {};
	for (int i = 0; i <= bays; ++i)
		for (const Stamp &s : was)
		{
			const Stamp at = { s.part, s.move + b.turnedTo(step * static_cast<float>(i)), s.flip };
			posts.push_back(at);
			if (i + 1 < bays && !(i & 1))
				two.push_back(at);
		}
	b.stamps = posts;
	bar(b, from, from + up, r * 0.8f);
	b.stamps = two;
	if (!two.empty())
	{
		bar(b, from, from + step + up, r * 0.7f);
		bar(b, from + step + up, from + step * 2.0f, r * 0.7f);
	}
	b.stamps = was;
}
inline void ladder(Builder &b, V3 foot, V3 top, V3 right, float w = 2.4f)
{
	right = unit(right) * (w * 0.5f);
	b.tint = kIron;
	bar(b, foot - right, top - right, 0.16f);
	bar(b, foot + right, top + right, 0.16f);
	const V3 d = top - foot;
	const int n = std::max(static_cast<int>(std::sqrt(dot(d, d)) / 1.5f), 2);
	const std::vector<Stamp> was = b.stamps;
	std::vector<Stamp> rungs;
	for (int i = 1; i < n; ++i)
		rungs.push_back({ b.part, b.turnedTo(d * (static_cast<float>(i) / static_cast<float>(n))) });
	b.stamps = rungs;
	bar(b, foot - right, foot + right, 0.11f);
	b.stamps = was;
}
inline void railing(Builder &b, V3 from, V3 to, float h = 4.0f, int posts = 5)
{
	b.tint = kTin; b.tint.kind = Smooth;
	for (float z : { 0.55f, 1.0f })
		bar(b, from + kUp * (h * z), to + kUp * (h * z), 0.2f);
	const std::vector<Stamp> was = b.stamps;
	b.stamps.clear();
	for (int i = 0; i < posts; ++i)
		b.stamps.push_back({ b.part, b.turnedTo((to - from) * (static_cast<float>(i) / static_cast<float>(posts - 1))) });
	bar(b, from, from + kUp * (h * 1.05f), 0.24f);
	b.stamps = was;
}
// Posts, wire between them, a coil of barbed wire on top.
inline void fence(Builder &b, const Line &way, float z, float h = 9.0f)
{
	for (size_t i = 0; i + 1 < way.size(); ++i)
	{
		const V3 from = { way[i].x, way[i].y, z }, to = { way[i + 1].x, way[i + 1].y, z }, d = to - from;
		const int n = std::max(static_cast<int>(std::lround(std::sqrt(dot(d, d)) / 11.0f)), 1);
		const bool last = i + 2 == way.size();
		b.tint = kSteel;
		b.stamps.clear();
		for (int k = 0; k < n + (last ? 1 : 0); ++k)
			b.stamps.push_back({ b.part, d * (static_cast<float>(k) / static_cast<float>(n)) });
		b.turned(from, from + kUp * (h + 0.8f), { { 0.0f, 0.34f }, { 0.96f, 0.34f }, { 1.0f, 0.2f } }, 6);
		b.use(kSteel);
		bar(b, from + kUp * h, to + kUp * h, 0.17f);
		b.mesh(from + kUp * 0.1f, to + kUp * 0.1f, h);
		b.mesh(from + kUp * (h - 0.3f), to + kUp * (h - 0.3f), 2.6f, true);
	}
}
// A machine's housing with slats on the sides.
inline void cooler(Builder &b, float x0, float x1, float y0, float y1, float z, float h)
{
	b.tint = kWhiteTin;
	b.box(x0, x1, y0, y1, z, z + h, 0.18f);
	const float m = z + h * 0.52f, x = (x0 + x1) * 0.5f, y = (y0 + y1) * 0.5f;
	b.tint = kTrim;
	b.louvre({ x1, y, m }, kLeft, kUp, (y1 - y0) * 0.78f, h * 0.6f, 4, 0.16f);
	b.louvre({ x0, y, m }, kRight, kUp, (y1 - y0) * 0.78f, h * 0.6f, 4, 0.16f);
	b.louvre({ x, y1, m }, kAft, kUp, (x1 - x0) * 0.78f, h * 0.6f, 4, 0.16f);
	b.louvre({ x, y0, m }, kFore, kUp, (x1 - x0) * 0.78f, h * 0.6f, 4, 0.16f);
	b.tint = kWhiteTin;
	b.plaque({ x, y, z + h }, kFore, kLeft, (x1 - x0) * 0.72f, (y1 - y0) * 0.72f, 0.16f, 0.08f);
}
inline void vent(Builder &b, float x, float y, float z, float w, float d, int slats = 5)
{
	b.tint = kTrim;
	b.plaque({ x, y, z }, kFore, kLeft, w, d, 0.5f, 0.12f);
	b.tint = kTin; b.tint.kind = Smooth;
	b.louvre({ x, y, z + 0.5f }, kFore, kLeft, w * 0.84f, d * 0.86f, slats, 0.22f);
}
// A fan in a round housing: its rotor at that height, turned by one of the game's joints. When the
// place was hit it stands still.
inline void fan(Builder &b, V3 at, float r, const char *joint, float tall = 3.4f)
{
	b.tint = kWhiteTin;
	const V3 foot = at - kUp * tall;
	b.turned(foot, at + kUp * 0.5f, { { 0.0f, r * 1.12f }, { 0.12f, r * 1.12f }, { 0.16f, r }, { 0.9f, r }, { 0.92f, r * 1.1f }, { 1.0f, r * 1.1f }, { 1.0f, r * 0.94f }, { 0.55f, r * 0.9f } }, 10, false);
	b.tint = kGrille;
	b.plate({ { at.x + r * 0.95f, at.y }, { at.x + r * 0.48f, at.y + r * 0.82f }, { at.x - r * 0.48f, at.y + r * 0.82f }, { at.x - r * 0.95f, at.y }, { at.x - r * 0.48f, at.y - r * 0.82f }, { at.x + r * 0.48f, at.y - r * 0.82f } }, at.z - 1.6f, at.z - 1.2f);
	const Aside aside(b);
	if (b.wear == Whole || b.polys)
		b.on(joint, joint);
	b.tint = kTin; b.tint.kind = Smooth;
	b.turned(at - kUp * 0.5f, at + kUp * 0.2f, { { 0.0f, r * 0.2f }, { 0.8f, r * 0.2f }, { 1.0f, r * 0.1f } }, 8);
	++b.shape;
	for (int i = 0; i < 5; ++i)
	{
		const float a = 1.2566371f * static_cast<float>(i), wide = 0.40f;
		auto p = [&](float t, float k, float z) { return V3{ at.x + r * k * std::cos(a + t), at.y + r * k * std::sin(a + t), at.z + z }; };
		const Ring blade = { p(-wide * 0.7f, 0.18f, -0.25f), p(-wide * 0.6f, 0.84f, -0.32f), p(wide * 0.6f, 0.84f, 0.12f), p(wide * 0.7f, 0.18f, 0.12f) };
		b.face(blade);
	}
}
// Bowed tin over a roof's edge, along x, its foot at y0 and its top at y1, on trusses; ribbed.
inline void bow(Builder &b, float x0, float x1, float y0, float y1, float z, float h, int bays, Tint tin = kTin)
{
	auto section = [&](float x, float out) {
		Ring r;
		for (int k = 0; k <= 6; ++k)
		{
			const float a = 1.5707963f * static_cast<float>(k) / 6.0f;
			r.push_back({ x, y1 + (y0 - y1) * (std::cos(a) + out / std::fabs(y1 - y0) * 0.6f), z + h * std::sin(a) + out });
		}
		r.push_back({ x, y1, z + h - 0.45f });
		r.push_back({ x, y0 + (y1 - y0) * 0.45f, z + h * 0.62f });
		r.push_back({ x, y0 + (y1 - y0) * 0.12f, z });
		return r;
	};
	b.tint = tin;
	const float step = (x1 - x0) / static_cast<float>(bays);
	std::vector<Ring> rings;
	for (int i = 0; i <= bays; ++i)
		rings.push_back(section(x0 + step * static_cast<float>(i), 0.0f));
	b.skin(rings, true, true, 0.6f);
	const std::vector<Stamp> was = b.stamps;
	std::vector<Stamp> all;
	for (int i = 0; i <= bays; ++i)
		all.push_back({ b.part, b.turnedTo({ step * static_cast<float>(i), 0.0f, 0.0f }) });
	b.stamps = all;
	b.tint = kTrim; b.tint.r = tin.r * 0.82f; b.tint.g = tin.g * 0.82f; b.tint.b = tin.b * 0.82f;
	const float in = step > 0.0f ? 0.0f : 0.0f;
	b.skin({ section(x0 - 0.28f + in, 0.22f), section(x0 + 0.28f + in, 0.22f) }, true, true, 0.6f);
	b.tint = kSteel;
	const V3 top = { x0, y1, z + h - 0.3f };
	bar(b, { x0, y1, z - 0.4f }, top, 0.2f);
	bar(b, { x0, y0 + (y1 - y0) * 0.35f, z }, top, 0.16f);
	b.stamps = was;
	b.tint = kSteel;
	bar(b, { x0, y1, z + h - 0.3f }, { x1, y1, z + h - 0.3f }, 0.22f);
}
// Four walls on a cast foot, the band of the team's colour round the top, a sunk roof of felt.
// z1: under the band.
inline void hall(Builder &b, float x0, float x1, float y0, float y1, float z0, float z1, float skirt = 3.4f, bool band = true, Tint clad = kClad)
{
	if (skirt > 0.0f)
	{
		b.tint = kCast;
		const float o = 1.25f, i = 0.45f;
		b.loft({ rectAt(x0 - o, x1 + o, y0 - o, y1 + o, z0 - 0.3f), rectAt(x0 - o * 0.8f, x1 + o * 0.8f, y0 - o * 0.8f, y1 + o * 0.8f, z0 + skirt - 0.5f), rectAt(x0 - i, x1 + i, y0 - i, y1 + i, z0 + skirt) }, false);
	}
	b.tint = clad;
	b.box(x0, x1, y0, y1, z0, z1 + 0.6f);
	b.tint = kTrim; // posts on the corners
	for (float x : { x0, x1 })
		for (float y : { y0, y1 })
			b.box(x - 0.45f, x + 0.45f, y - 0.45f, y + 0.45f, z0 + skirt, z1 + 0.1f, 0.12f);
	const float o = band ? 1.0f : 0.5f, tall = band ? 2.3f : 1.0f;
	b.tint = band ? kTeam : kTrim;
	b.loft({ rectAt(x0 - 0.2f, x1 + 0.2f, y0 - 0.2f, y1 + 0.2f, z1 - 0.2f), rectAt(x0 - o, x1 + o, y0 - o, y1 + o, z1 + 0.1f), rectAt(x0 - o, x1 + o, y0 - o, y1 + o, z1 + tall) }, false, false);
	b.tint = kTrim;
	b.frame(x0 - o, x1 + o, y0 - o, y1 + o, z1 + tall - 0.05f, 1.1f, 0.5f);
	b.tint = kFelt;
	++b.shape;
	b.face(rectAt(x0, x1, y0, y1, z1 + tall - 0.4f));
}
// Flat things painted on the ground.
inline void stripe(Builder &b, float x0, float x1, float y0, float y1, float z) { ++b.shape; b.face(rectAt(x0, x1, y0, y1, z)); }
inline void outline(Builder &b, float x0, float x1, float y0, float y1, float z, float w)
{
	stripe(b, x0, x1, y0, y0 + w, z);
	stripe(b, x0, x1, y1 - w, y1, z);
	stripe(b, x0, x0 + w, y0 + w, y1 - w, z);
	stripe(b, x1 - w, x1, y0 + w, y1 - w, z);
}
inline void hatching(Builder &b, float x0, float x1, float y0, float y1, float z, float w)
{
	++b.shape;
	for (float y = y0; y + w <= y1; y += w * 2.0f)
		b.face({ { x0, y, z }, { x1, y + w * 0.9f, z }, { x1, y + w * 1.9f, z }, { x0, y + w, z } });
}
inline void circle(Builder &b, float x, float y, float r, float w, float z, int n = 28, float from = 0.0f, float to = 6.2831853f)
{
	++b.shape;
	for (int i = 0; i < n; ++i)
	{
		auto p = [&](int k, float q) { const float a = from + (to - from) * static_cast<float>(k) / static_cast<float>(n); return V3{ x + q * std::cos(a), y + q * std::sin(a), z }; };
		b.face({ p(i, r - w), p(i, r), p(i + 1, r), p(i + 1, r - w) });
	}
}
inline void crate(Builder &b, V3 at, float w, float d, float h, float turn, Tint wood = kPlank)
{
	b.aim(at, 0.0f, turn);
	b.tint = wood;
	b.box(-w * 0.5f, w * 0.5f, -d * 0.5f, d * 0.5f, 0.0f, h);
	Tint batten = wood;
	batten.r *= 0.72f; batten.g *= 0.72f; batten.b *= 0.72f;
	b.tint = batten;
	const float e = 0.42f;
	for (float side : { -1.0f, 1.0f })
	{
		const V3 right = side > 0.0f ? kLeft : kRight;
		for (float s : { -1.0f, 1.0f })
		{
			b.plaque({ side * w * 0.5f, s * (d * 0.5f - e * 0.5f), h * 0.5f }, right, kUp, e, h, 0.16f);
			b.plaque({ side * w * 0.5f, 0.0f, h * 0.5f + s * (h * 0.5f - e * 0.5f) }, right, kUp, d, e, 0.14f);
			b.plaque({ s * (w * 0.5f - e * 0.5f), side * d * 0.5f, h * 0.5f }, side > 0.0f ? kAft : kFore, kUp, e, h, 0.16f);
			b.plaque({ 0.0f, side * d * 0.5f, h * 0.5f + s * (h * 0.5f - e * 0.5f) }, side > 0.0f ? kAft : kFore, kUp, w, e, 0.14f);
		}
		b.plaque({ side * (w * 0.5f - e * 0.5f), 0.0f, h }, kFore, kLeft, e, d, 0.15f);
	}
	b.level();
}
// A wall of sandbags, so many high.
inline void bags(Builder &b, V3 from, V3 to, int rows, float size = 1.0f)
{
	const V3 d = to - from;
	const float length = std::sqrt(dot(d, d)), l = 3.1f * size, h = 1.15f * size, w = 1.05f * size;
	const int n = std::max(static_cast<int>(std::lround(length / l)), 1);
	const float turn = std::atan2(d.y, d.x) * 57.29578f;
	b.aim({ 0.0f, 0.0f, 0.0f }, 0.0f, turn);
	b.tint = kBag;
	for (int kind = 0; kind < 3; ++kind) // three bags, over and over
	{
		b.stamps.clear();
		for (int row = 0; row < rows; ++row)
			for (int i = 0; i < n; ++i)
				if ((i + row * 2) % 3 == kind)
					b.stamps.push_back({ b.part, from + d * ((static_cast<float>(i) + ((row & 1) ? 0.72f : 0.36f)) / (static_cast<float>(n) + 0.1f)) + kUp * (h * 0.86f * static_cast<float>(row)) });
		if (b.stamps.empty())
			continue;
		const float a = 0.12f * static_cast<float>(kind - 1), t = 1.0f + 0.07f * static_cast<float>(kind - 1);
		auto ring = [&](float x, float k, float y) { return Ring{ { x, y - w * k, h * 0.45f * k }, { x, y - w * k * 0.72f, h * 0.05f }, { x, y + w * k * 0.72f, h * 0.05f }, { x, y + w * k, h * 0.45f * k }, { x, y + w * 0.55f * k, h * k * t }, { x, y - w * 0.55f * k, h * k * t } }; };
		b.skin({ ring(-l * 0.53f, 0.55f, -a), ring(-l * 0.36f, 1.0f, 0.0f), ring(l * 0.36f, 1.0f, a), ring(l * 0.53f, 0.55f, a) }, true, true, 1.0f);
	}
	b.use(kBag);
	b.level();
}
inline void mast(Builder &b, V3 at, float h, float r = 0.2f)
{
	b.tint = kSteel;
	b.turned(at, at + kUp * h, { { 0.0f, r * 2.2f }, { 0.03f, r * 2.2f }, { 0.035f, r }, { 0.5f, r * 0.8f }, { 0.5f, r * 0.5f }, { 1.0f, r * 0.35f } }, 5);
}
inline void pipe(Builder &b, const Ring &way, float r, int sides = 10)
{
	for (size_t i = 0; i + 1 < way.size(); ++i)
	{
		const V3 d = unit(way[i + 1] - way[i]) * (i + 2 < way.size() ? r * 0.35f : 0.0f), e = unit(way[i + 1] - way[i]) * (i > 0 ? r * 0.35f : 0.0f);
		b.rod(way[i] - e, way[i + 1] + d, r, sides);
	}
}
// The army's sign: a star over a spread wing, red, white and blue.
inline void emblem(Builder &b, V3 at, V3 right, V3 up, float r)
{
	right = unit(right);
	const V3 out = unit(cross(right, up));
	const Tint black = { 0.07f, 0.07f, 0.08f, 0.6f, 0.0f, Smooth }, white = { 0.86f, 0.85f, 0.80f, 0.6f, 0.0f, Smooth }, red = { 0.62f, 0.09f, 0.07f, 0.6f, 0.0f, Smooth }, blue = { 0.10f, 0.24f, 0.55f, 0.6f, 0.0f, Smooth }, gold = { 0.86f, 0.64f, 0.12f, 0.5f, 0.0f, Smooth };
	b.tint = black;
	b.plaque(at, right, up, { { -r, -r * 0.55f }, { 0.0f, -r * 0.95f }, { r, -r * 0.55f }, { r * 0.18f, r * 0.9f }, { -r * 0.18f, r * 0.9f } }, 0.18f);
	const V3 o = at + out * 0.18f;
	b.tint = white;
	for (int i = 0; i < 3; ++i)
	{
		const float y = -r * (0.52f - 0.24f * static_cast<float>(i)), w = r * (0.86f - 0.2f * static_cast<float>(i));
		b.plaque(o, right, up, { { -w, y }, { -r * 0.16f, y - r * 0.24f }, { -r * 0.16f, y - r * 0.09f }, { -w + r * 0.07f, y + r * 0.13f } }, 0.08f);
		b.plaque(o, right, up, { { r * 0.16f, y - r * 0.24f }, { w, y }, { w - r * 0.07f, y + r * 0.13f }, { r * 0.16f, y - r * 0.09f } }, 0.08f);
	}
	b.tint = red;
	b.plaque(o, right, up, { { -r * 0.42f, r * 0.08f }, { -r * 0.1f, -r * 0.05f }, { -r * 0.1f, r * 0.72f } }, 0.1f);
	b.tint = blue;
	b.plaque(o, right, up, { { r * 0.1f, -r * 0.05f }, { r * 0.42f, r * 0.08f }, { r * 0.1f, r * 0.72f } }, 0.1f);
	b.tint = gold;
	const V3 c = o + out * 0.2f, u = unit(up);
	auto tip = [&](int i) { const float a = 1.5707963f + 0.6283185f * static_cast<float>(i), q = (i & 1) ? r * 0.21f : r * 0.52f; return c + right * (q * std::cos(a)) + u * (q * std::sin(a)); };
	++b.shape;
	for (int i = 0; i < 10; ++i)
		b.face({ c, tip(i), tip(i + 1) });
}
// The flag: a pole, and the cloth in three pieces that the game's joints wave.
inline void flag(Builder &b, float x, float y, float z0, float z1, float cloth0, float cloth1, const float at[4], const char *const joint[3])
{
	b.tint = kWhiteTin;
	b.turned({ x, y, z0 }, { x, y, z1 }, { { 0.0f, 0.75f }, { 0.02f, 0.75f }, { 0.025f, 0.38f }, { 0.985f, 0.24f }, { 0.985f, 0.45f }, { 1.0f, 0.2f } }, 8);
	const Aside aside(b);
	for (int i = 0; i < 3; ++i)
	{
		b.on(joint[i], joint[i]);
		b.tint = kTeam;
		b.box(at[i], at[i + 1], y - 0.09f, y + 0.09f, cloth0, cloth1);
	}
}
// A hall bowed from end to end, along x, resting on the ground: skin and ribs.
inline void vault(Builder &b, float x0, float x1, float y, float half, float z, float h, int bays, Tint tin)
{
	auto section = [&](float x, float out) {
		Ring r;
		for (int k = 0; k <= 14; ++k)
		{
			const float a = 3.1415927f * static_cast<float>(k) / 14.0f;
			r.push_back({ x, y + (half + out) * std::copysign(std::pow(std::fabs(std::cos(a)), 0.85f), std::cos(a)), z + (h + out) * std::pow(std::sin(a) + 1e-6f, 0.85f) });
		}
		return r;
	};
	b.tint = tin;
	const float step = (x1 - x0) / static_cast<float>(bays);
	std::vector<Ring> rings;
	for (int i = 0; i <= bays; ++i)
		rings.push_back(section(x0 + step * static_cast<float>(i), 0.0f));
	b.skin(rings, true, true, 0.6f);
	const std::vector<Stamp> was = b.stamps;
	std::vector<Stamp> all;
	for (int i = 1; i < bays; ++i)
		all.push_back({ b.part, b.turnedTo({ step * static_cast<float>(i), 0.0f, 0.0f }) });
	b.stamps = all;
	b.tint = { tin.r * 0.8f, tin.g * 0.8f, tin.b * 0.8f, 0.5f, 0.3f, Smooth };
	b.skin({ section(x0 - 0.35f, 0.3f), section(x0 + 0.35f, 0.3f) }, true, true, 0.6f);
	b.stamps = was;
}
// The cast arch at its mouth: from x0 to x1, so thick.
inline void arch(Builder &b, float x0, float x1, float y, float half, float z, float h, float thick)
{
	b.tint = kCast;
	auto at = [&](float x, int k, float grow) {
		const float a = 3.1415927f * static_cast<float>(k) / 12.0f;
		return V3{ x, y + (half + grow) * std::copysign(std::pow(std::fabs(std::cos(a)), 0.8f), std::cos(a)), z + (h + grow) * std::pow(std::sin(a) + 1e-6f, 0.8f) };
	};
	++b.shape;
	for (int k = 0; k < 12; ++k)
	{
		const V3 a0 = at(x0, k, 0.0f), a1 = at(x0, k, thick), b0 = at(x0, k + 1, 0.0f), b1 = at(x0, k + 1, thick), d = { x1 - x0, 0.0f, 0.0f };
		b.face({ a0 + d, a1 + d, b1 + d, b0 + d });
		b.face({ a1, a0, b0, b1 });
		b.face({ a1 + d, a1, b1, b1 + d });
		b.face({ a0, a0 + d, b0 + d, b0 });
	}
	for (float side : { -1.0f, 1.0f })
		b.box(x0 - 0.6f, x1 + 0.6f, y + side * (half + thick * 0.5f) - thick * 0.75f, y + side * (half + thick * 0.5f) + thick * 0.75f, z, z + h * 0.42f, 0.4f);
}

}
}
}
