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

// FILE: FamModelsTrucks.cpp ////////////////////////////////////////////////////////
// Fire & Manoeuvre: trucks, trains, boats, planes and farm machines; see FamModel.h.
/////////////////////////////////////////////////////////////////////////////////

// GeneralsX @feature Jarrod Strachan 24/12/2026 New models: trucks, trains, boats, planes and farm machines.
#include "FamModelKitTowns.h"
#include "FamModelKitVehicles.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace GeneralsX
{
namespace Graphics
{
namespace FamModel
{
namespace
{
Tint paint(float r, float g, float b, float rust = 0.0f, float rough = 0.45f, Kind kind = Smooth) { return { r, g, b, rough, 0.1f, kind, 0.0f, 0.0f, 0.0f, 0.0f, rust }; }
const Tint kUnder = { 0.12f, 0.115f, 0.11f, 0.8f, 0.2f }, kChromed = { 0.72f, 0.72f, 0.74f, 0.22f, 0.75f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.04f }, kDullTin = { 0.52f, 0.53f, 0.55f, 0.4f, 0.5f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.12f },
	kAmber = { 0.95f, 0.42f, 0.05f, 0.25f }, kBogieRust = { 0.40f, 0.22f, 0.15f, 0.75f, 0.2f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.6f }, kDeckWood = { 0.52f, 0.36f, 0.20f, 0.85f, 0.0f, Wood }, kOldPlank = { 0.40f, 0.29f, 0.17f, 0.9f, 0.0f, Wood },
	kPine = { 0.60f, 0.46f, 0.28f, 0.85f, 0.0f, Wood }, kPineEdge = { 0.74f, 0.58f, 0.36f, 0.85f, 0.0f, Smooth }, kRimSilver = { 0.86f, 0.85f, 0.86f, 0.3f, 0.3f }, kDarkGlass = { 0.045f, 0.055f, 0.07f, 0.08f };

// ---- What they are put together from ------------------------------------------------------------

// A cross-section at x, given by its left half from below upwards (y, z).
Ring bay(float x, const Line &half)
{
	Ring r;
	for (P2 p : half)
		r.push_back({ x, p.x, p.y });
	for (auto p = half.rbegin(); p != half.rend(); ++p)
		if (p->x > 1e-4f)
			r.push_back({ x, -p->x, p->y });
	return r;
}
// Four corners of a wall as seen from outside: low left, low right, high right, high left.
struct Quad
{
	V3 a, b, c, d;
	V3 at(float u, float v) const { return (a * (1.0f - u) + b * u) * (1.0f - v) + (d * (1.0f - u) + c * u) * v; }
	V3 out() const { return unit(cross(b - a, d - a)); }
	Quad part(float u0, float v0, float u1, float v1) const { return { at(u0, v0), at(u1, v0), at(u1, v1), at(u0, v1) }; }
	Quad off(float by) const { const V3 n = out() * by; return { a + n, b + n, c + n, d + n }; }
};
// A plate on it, standing out so far.
void plateOn(Builder &b, const Quad &q, float out)
{
	const V3 n = q.out();
	b.loft({ { q.a, q.b, q.c, q.d }, { q.a + n * out, q.b + n * out, q.c + n * out, q.d + n * out } }, false);
}
// A pane with a rubber or metal rim.
void pane(Builder &b, const Quad &q, Tint rim, float edge = 0.18f, float out = 0.1f, Tint glass = kDarkGlass)
{
	const std::vector<Stamp> was = b.stamps;
	auto length = [](V3 v) { return std::max(std::sqrt(dot(v, v)), 0.1f); };
	const float u = edge / length(q.b - q.a), v = edge / length(q.d - q.a);
	b.tint = rim;
	plateOn(b, q, out);
	b.tint = glass;
	plateOn(b, q.off(out).part(u, v, 1.0f - u, 1.0f - v), 0.05f);
	b.stamps = was;
}
// The walls of something from one level rectangle (x0..x1, -w..w) to another above it.
struct Box4
{
	float x0, x1, w, z0, X0, X1, W, z1;
	void draw(Builder &b) const { b.block({ rectAt(x0, x1, -w, w, z0), rectAt(X0, X1, -W, W, z1) }); }
	Quad front() const { return { { x1, -w, z0 }, { x1, w, z0 }, { X1, W, z1 }, { X1, -W, z1 } }; }
	Quad left() const { return { { x1, w, z0 }, { x0, w, z0 }, { X0, W, z1 }, { X1, W, z1 } }; }
	Quad back() const { return { { x0, w, z0 }, { x0, -w, z0 }, { X0, -W, z1 }, { X0, W, z1 } }; }
};
// Bars side by side: what draw() draws, n times, that far apart.
template <class F> void row(Builder &b, V3 step, int n, F draw)
{
	const std::vector<Stamp> was = b.stamps;
	b.stamps.clear();
	for (const Stamp &s : was)
		for (int i = 0; i < n; ++i)
		{
			b.stamps.push_back(s);
			b.stamps.back().move = s.move + s.way(step) * static_cast<float>(i);
		}
	draw();
	b.stamps = was;
}
// Letters on both sides of something, read from outside.
void letters(Builder &b, float x, float y, float z, float height, const char *text)
{
	b.use(b.tint);
	for (float s : { 1.0f, -1.0f })
		b.stencil({ x, s * y, z }, s > 0.0f ? kOnLeft : kFore, kUp, height, text);
}

// A wheel round the origin, its outer face to the left: a tyre, bars across it if it goes off the
// road, a dished rim with holes. twin: another tyre behind it.
void roadWheel(Builder &b, float r, float width, int lugs, Tint rim, bool twin = false, Tint rubber = kRubber)
{
	const V3 a = { 0.0f, -width * 0.5f, 0.0f }, c = { 0.0f, width * 0.5f, 0.0f };
	const float tread = lugs ? 0.95f : 1.0f;
	b.tint = rubber;
	b.turned(a, c, { { 0.0f, r * 0.3f }, { 0.0f, r * 0.86f }, { 0.16f, r * tread }, { 0.84f, r * tread }, { 1.0f, r * 0.86f }, { 1.0f, r * 0.64f } }, 16, false);
	if (twin)
		b.turned(a - V3{ 0.0f, width * 1.15f, 0.0f }, c - V3{ 0.0f, width * 1.15f, 0.0f }, { { 0.0f, r * 0.5f }, { 0.0f, r * 0.86f }, { 0.16f, r }, { 0.84f, r } }, 12, false);
	for (int side = 0; side < (lugs ? 2 : 0); ++side) // each side's bars slant the other way
		for (int i = 0; i < lugs; ++i)
		{
			const float q = 6.2831853f * (static_cast<float>(i) + 0.5f * static_cast<float>(side)) / static_cast<float>(lugs), wide = 1.6f / static_cast<float>(lugs), slant = side ? -wide : wide;
			const float y0 = side ? -width * 0.47f : width * 0.02f, y1 = side ? -width * 0.02f : width * 0.47f;
			auto p = [&](float y, float s, float k) { return V3{ k * r * std::cos(q + s), y, k * r * std::sin(q + s) }; };
			const float s0 = side ? slant : 0.0f, s1 = side ? 0.0f : slant;
			++b.shape;
			b.face({ p(y0, s0 + wide * 0.8f, 1.0f), p(y0, s0 - wide * 0.8f, 1.0f), p(y1, s1 - wide * 0.8f, 1.0f), p(y1, s1 + wide * 0.8f, 1.0f) });
			b.face({ p(y0, s0 - wide * 0.8f, 1.0f), p(y0, s0 - wide, 0.92f), p(y1, s1 - wide, 0.92f), p(y1, s1 - wide * 0.8f, 1.0f) });
			b.face({ p(y1, s1 + wide * 0.8f, 1.0f), p(y1, s1 + wide, 0.92f), p(y0, s0 + wide, 0.92f), p(y0, s0 + wide * 0.8f, 1.0f) });
			const float y = side ? y0 : y1, s = side ? s0 : s1;
			if (side)
				b.face({ p(y, s - wide * 0.8f, 1.0f), p(y, s + wide * 0.8f, 1.0f), p(y, s + wide, 0.9f), p(y, s - wide, 0.9f) });
			else
				b.face({ p(y, s + wide * 0.8f, 1.0f), p(y, s - wide * 0.8f, 1.0f), p(y, s - wide, 0.9f), p(y, s + wide, 0.9f) });
		}
	b.tint = rim;
	b.turned(a, c, { { 1.0f, r * 0.66f }, { 1.03f, r * 0.59f }, { 0.84f, r * 0.52f }, { 0.80f, r * 0.30f }, { 1.02f, r * 0.24f }, { 1.06f, r * 0.15f }, { 1.06f, 0.0f } }, 14, false);
	b.tint = kBore;
	for (int i = 0; i < 6; ++i)
	{
		const float q = 1.0471976f * static_cast<float>(i);
		const V3 out = { std::cos(q), 0.0f, std::sin(q) };
		b.plaque(V3{ 0.0f, width * 0.32f, 0.0f } + out * (r * 0.41f), cross(kLeft, out) * -1.0f, out, r * 0.16f, r * 0.13f, width * 0.03f);
	}
}
struct Wheel { const char *name, *joint; float x, y, z; bool there = true; };
// The same wheel in many places, each on its own joint; those with y below zero face right.
template <class F> void wheels(Builder &b, const std::vector<Wheel> &at, F draw)
{
	std::vector<Stamp> all;
	for (const Wheel &w : at)
	{
		b.on(w.name, w.joint);
		if (w.there)
			all.push_back({ b.part, { w.x, w.y, w.z }, w.y < 0.0f });
	}
	b.stamps = all;
	draw();
}

// An exhaust that stands upright: a shield with holes, the pipe, its end bent back.
void stack(Builder &b, V3 at, float shield, float top, float r, Tint tin, V3 bend = { -0.9f, 0.0f, 0.7f })
{
	b.tint = tin;
	b.turned(at, { at.x, at.y, shield }, { { 0.0f, r * 0.8f }, { 0.04f, r * 1.5f }, { 0.96f, r * 1.5f }, { 1.0f, r } }, 10);
	b.turned({ at.x, at.y, shield - 0.1f }, { at.x, at.y, top - 0.6f }, { { 0.0f, r }, { 1.0f, r } }, 8);
	const V3 e = { at.x, at.y, top - 0.75f };
	b.turned(e, e + unit(bend) * (r * 3.4f), { { 0.0f, r }, { 1.0f, r }, { 1.0f, r * 0.75f }, { 0.75f, r * 0.7f } }, 8);
	b.tint = kBore;
	b.turned(e + unit(bend) * (r * 2.4f), e + unit(bend) * (r * 2.7f), { { 0.0f, r * 0.8f }, { 1.0f, r * 0.78f } }, 8);
	const int n = std::max(static_cast<int>((shield - at.z) / (r * 2.3f)), 2);
	for (float s : { 1.0f, -1.0f })
		row(b, { 0.0f, 0.0f, (shield - at.z) / static_cast<float>(n) }, n, [&] { b.plaque({ at.x, at.y + s * r * 1.42f, at.z + (shield - at.z) * 0.5f / static_cast<float>(n) }, s > 0.0f ? kOnLeft : kFore, kUp, r * 0.95f, r * 1.0f, 0.06f + r * 0.1f); });
}
// A tank along x with straps.
void saddleTank(Builder &b, float x0, float x1, float y, float z, float r, Tint tin)
{
	b.tint = tin;
	b.turned({ x0, y, z }, { x1, y, z }, { { 0.0f, r * 0.8f }, { 0.03f, r }, { 0.97f, r }, { 1.0f, r * 0.8f } }, 14);
	b.tint = kUnder;
	for (float t : { 0.2f, 0.8f })
		b.turned({ x0 + (x1 - x0) * t - 0.2f, y, z }, { x0 + (x1 - x0) * t + 0.2f, y, z }, { { 0.0f, r * 1.04f }, { 1.0f, r * 1.04f } }, 14);
	b.turned({ x1 - (x1 - x0) * 0.08f, y, z + r * 0.9f }, { x1 - (x1 - x0) * 0.08f, y, z + r * 1.16f }, { { 0.0f, r * 0.2f }, { 1.0f, r * 0.18f } }, 8);
}
// Mirrors on both sides (use(..., true) before it): two arms from the door, the glass looking back.
void mirrors(Builder &b, V3 door, float reach, float w, float h, Tint shell)
{
	b.tint = kUnder;
	b.rod(door + V3{ 0.0f, -0.2f, h * 0.45f }, door + V3{ 0.35f, reach, h * 0.4f }, 0.1f, 5);
	b.rod(door + V3{ 0.0f, -0.2f, -h * 0.35f }, door + V3{ 0.35f, reach, -h * 0.35f }, 0.1f, 5);
	b.tint = shell;
	b.box(door.x + 0.2f, door.x + 0.6f, door.y + reach - w * 0.5f, door.y + reach + w * 0.5f, door.z - h * 0.5f, door.z + h * 0.5f, 0.08f);
	b.tint = kGlass;
	b.plaque({ door.x + 0.2f, door.y + reach, door.z }, kOnBack, kUp, w * 0.8f, h * 0.85f, 0.04f);
}
// A round lamp in a bright ring, both sides.
void roundLamps(Builder &b, float x, float y, float z, float r)
{
	b.use(kChromed, true);
	b.turned({ x - 0.5f, y, z }, { x + 0.25f, y, z }, { { 0.0f, r * 1.2f }, { 1.0f, r * 1.25f }, { 1.0f, r } }, 12, false);
	b.use(kLamp, true);
	b.turned({ x, y, z }, { x + 0.35f, y, z }, { { 0.0f, r }, { 0.6f, r * 0.85f }, { 1.0f, 0.0f } }, 12, false);
}
// A beam from p to q in the x-z plane, w wide across y, as high as h0 where it begins and h1 at its end.
void arm(Builder &b, V3 p, V3 q, float h0, float h1, float w)
{
	const V3 over = unit(cross(q - p, kLeft)), side = kLeft * (w * 0.5f);
	auto end = [&](V3 at, float h) { const V3 u = over * (h * 0.5f); return Ring{ at - side - u, at + side - u, at + side + u, at - side + u }; };
	b.block({ end(p, h0), end(q, h1) });
}
// A strip as thick as thick along a way (x, z) as seen from the right, from y0 to y1.
void bent(Builder &b, const Line &way, float thick, float y0, float y1)
{
	Line all = way;
	for (size_t i = way.size(); i-- > 0u;)
	{
		const P2 p = way[i > 0u ? i - 1u : 0u], q = way[std::min(i + 1u, way.size() - 1u)];
		const V3 n = unit(V3{ -(q.y - p.y), 0.0f, q.x - p.x });
		all.push_back({ way[i].x + n.x * thick, way[i].y + n.z * thick });
	}
	b.slab(all, y0, y1);
}
// Half a mudguard over a wheel at (x, z): a strip from..to degrees round it.
void mudguard(Builder &b, float x, float z, float r, float from, float to, float y0, float y1, float thick = 0.2f, int steps = 9)
{
	Line in, way;
	Builder::arc(way, x, z, r + thick, from, to, steps);
	Builder::arc(in, x, z, r, from, to, steps);
	way.insert(way.end(), in.rbegin(), in.rend());
	b.slab(way, y0, y1);
}
// Crates in a block, nx by ny by nz: boards inside, frames of lighter wood round each.
void crates(Builder &b, float x0, float x1, float y0, float y1, float z0, float z1, int nx, int ny, int nz)
{
	b.use(kPine);
	b.box(x0 + 0.22f, x1 - 0.22f, y0 + 0.22f, y1 - 0.22f, z0, z1 - 0.22f);
	const float dx = (x1 - x0) / static_cast<float>(nx), dy = (y1 - y0) / static_cast<float>(ny), dz = (z1 - z0) / static_cast<float>(nz), e = 0.62f;
	// On a wall: uprights and rails at every crate's edges. from: low left corner.
	auto frames = [&](V3 from, V3 right, V3 up, float du, int nu, float dv, int nv) {
		const V3 r = unit(right), u = unit(up);
		b.use(kPineEdge);
		b.stamps.clear();
		for (int i = 0; i < nu; ++i)
			for (float k : { 0.0f, 1.0f })
				b.stamps.push_back({ b.part, r * (du * (static_cast<float>(i) + k) - k * e - (k > 0.5f ? 0.05f : -0.05f)) });
		b.plaque(from + r * (e * 0.5f) + u * (dv * static_cast<float>(nv) * 0.5f), r, u, e, dv * static_cast<float>(nv), 0.24f);
		b.use(kPineEdge);
		b.stamps.clear();
		for (int i = 0; i < nv; ++i)
			for (float k : { 0.0f, 1.0f })
				b.stamps.push_back({ b.part, u * (dv * (static_cast<float>(i) + k) - k * e - (k > 0.5f ? 0.05f : -0.05f)) });
		b.plaque(from + u * (e * 0.5f) + r * (du * static_cast<float>(nu) * 0.5f), r, u, du * static_cast<float>(nu) - 0.02f, e, 0.2f);
		b.use({ 0.50f, 0.36f, 0.21f, 0.9f }); // a brace across every crate
		b.stamps.clear();
		for (int i = 0; i < nu; ++i)
			for (int k = 0; k < nv; ++k)
				b.stamps.push_back({ b.part, r * (du * static_cast<float>(i)) + u * (dv * static_cast<float>(k)) });
		const V3 p = from + r * e + u * e, q = from + r * (du - e) + u * (dv - e), n = unit(cross(r, u)), way = unit(q - p), over = cross(n, way) * 0.26f;
		b.block({ { p - over, q - over, q + over, p + over }, { p - over + n * 0.14f, q - over + n * 0.14f, q + over + n * 0.14f, p + over + n * 0.14f } }, false);
	};
	const float g = 0.22f;
	frames({ x1 - g, y0, z0 }, kLeft, kUp, dy, ny, dz, nz);
	frames({ x0 + g, y1, z0 }, kRight, kUp, dy, ny, dz, nz);
	frames({ x1, y1 - g, z0 }, kAft, kUp, dx, nx, dz, nz);
	frames({ x0, y0 + g, z0 }, kFore, kUp, dx, nx, dz, nz);
	frames({ x0, y0, z1 - g }, kFore, kLeft, dx, nx, dy, ny);
}

// ---- lorries for the road -----------------------------------------------------------------------

// The frame, tanks, fifth wheel and mudguards behind a cab. x: from its tail to where the cab begins.
void tractorFrame(Builder &b, float tail, float front, float tankFrom, float tankTo, Tint tank, float axle1, float axle2)
{
	b.use(kUnder, true);
	b.box(tail, front, 1.5f, 2.4f, 3.1f, 4.7f, 0.08f);
	b.box(axle2 - 1.6f, axle1 + 1.6f, 2.4f, 3.0f, 2.2f, 3.2f, 0.1f); // springs
	b.use(kUnder);
	for (float x : { axle1, axle2 })
	{
		b.rod({ x, -4.4f, 2.45f }, { x, 4.4f, 2.45f }, 0.42f, 6);
		b.turned({ x, 0.0f, 1.4f }, { x, 0.0f, 3.5f }, { { 0.0f, 0.5f }, { 0.3f, 1.0f }, { 0.7f, 1.0f }, { 1.0f, 0.5f } }, 8);
	}
	b.box(tail, tail + 0.5f, -2.4f, 2.4f, 3.1f, 4.7f);
	b.use(kDullTin); // a tread plate between the rails
	b.box(axle1 + 2.6f, tankTo, -1.7f, 1.7f, 4.6f, 4.85f);
	b.use(tank, true);
	saddleTank(b, tankFrom, tankTo, 4.7f, 3.2f, 1.62f, tank);
	b.use(kDullTin, true); // steps on it
	b.box(tankTo - 2.6f, tankTo - 0.4f, 4.0f, 6.2f, 4.75f, 5.0f, 0.05f);
}
void trailerAxles(Builder &b, float axle1, float axle2, float floor)
{
	b.use(kUnder, true);
	b.box(axle2 - 3.4f, axle1 + 3.4f, 1.7f, 2.6f, floor - 1.6f, floor, 0.08f);
	b.box(axle2 - 1.4f, axle1 + 1.4f, 2.1f, 2.8f, 2.1f, 3.1f, 0.1f);
	for (float x : { axle1, axle2 })
		b.block({ rectAt(x - 0.4f, x + 0.4f, 1.9f, 2.5f, 3.0f), rectAt(x - 1.0f, x + 1.0f, 1.9f, 2.5f, floor - 1.4f) });
	b.use(kUnder);
	for (float x : { axle1, axle2 })
		b.rod({ x, -4.4f, 2.45f }, { x, 4.4f, 2.45f }, 0.42f, 6);
	b.use(kRubber, true); // flaps behind the wheels
	b.box(axle2 - 3.3f, axle2 - 3.1f, 2.6f, 5.7f, 1.0f, floor - 0.2f);
}

// A long-nosed tractor and a trailer from a bakery.
void bigRig(Builder &b)
{
	const Tint blue = paint(0.075f, 0.085f, 0.23f, 0.05f, 0.25f), light = paint(0.10f, 0.17f, 0.40f, 0.04f, 0.25f), tin = paint(0.43f, 0.485f, 0.475f, 0.12f, 0.5f), dark = paint(0.27f, 0.295f, 0.30f, 0.2f, 0.6f);
	b.on("CAB", "CAB");
	tractorFrame(b, -2.9f, 24.0f, 9.4f, 16.2f, kChromed, 5.8f, 0.2f);
	b.use(kDullTin); // the fifth wheel
	b.box(1.2f, 5.0f, -2.2f, 2.2f, 4.7f, 5.3f, 0.15f);
	b.box(-1.0f, 1.2f, -2.2f, -0.7f, 4.7f, 5.1f, 0.1f);
	b.box(-1.0f, 1.2f, 0.7f, 2.2f, 4.7f, 5.1f, 0.1f);
	// The bonnet, narrower at the grille; wings out to the full width.
	b.use(blue);
	b.block({ bay(17.8f, { { 4.5f, 4.4f }, { 4.6f, 8.4f }, { 3.9f, 9.55f }, { 1.6f, 9.85f } }), bay(24.7f, { { 3.0f, 3.2f }, { 3.0f, 7.4f }, { 2.5f, 8.3f }, { 1.2f, 8.5f } }) });
	b.use(light);
	b.block({ { { 17.9f, -0.35f, 9.7f }, { 17.9f, 0.35f, 9.7f }, { 17.9f, 0.2f, 10.05f }, { 17.9f, -0.2f, 10.05f } }, { { 24.5f, -0.25f, 8.4f }, { 24.5f, 0.25f, 8.4f }, { 24.5f, 0.12f, 8.72f }, { 24.5f, -0.12f, 8.72f } } });
	b.use(blue, true);
	Line wing = { { 25.3f, 3.0f }, { 25.35f, 5.7f }, { 24.4f, 6.3f }, { 21.2f, 6.75f }, { 19.0f, 6.5f }, { 17.2f, 4.6f }, { 16.6f, 1.9f } }, arch;
	Builder::arc(arch, 20.5f, 2.4f, 3.05f, 8.0f, 176.0f, 8);
	wing.insert(wing.end(), arch.rbegin(), arch.rend());
	b.slab(wing, 2.8f, 5.75f, 0.14f);
	b.use(light, true);
	mudguard(b, 20.5f, 2.4f, 3.05f, 20.0f, 160.0f, 5.55f, 5.95f, 0.28f, 8);
	b.use(kAmber, true);
	b.plaque({ 25.0f, 5.75f, 4.9f }, kOnLeft, kUp, 0.7f, 0.9f, 0.12f, 0.04f);
	// Grille, bumper, lamps.
	b.use(kChromed);
	b.plaque({ 24.68f, 0.0f, 5.6f }, kOnFront, kUp, 5.6f, 4.7f, 0.35f, 0.1f);
	b.use(kGrille);
	b.plaque({ 25.02f, 0.0f, 5.6f }, kOnFront, kUp, 4.7f, 3.9f, 0.04f);
	b.use(kChromed);
	row(b, { 0.0f, 0.52f, 0.0f }, 9, [&] { b.box(25.0f, 25.22f, -2.18f, -1.98f, 3.7f, 7.5f); });
	b.beam({ { -5.9f, 1.75f }, { 5.9f, 1.75f }, { 5.9f, 3.2f }, { -5.9f, 3.2f } }, 24.9f, 25.7f, 0.14f);
	b.use(kBore, true);
	b.plaque({ 25.7f, 2.2f, 2.45f }, kOnFront, kUp, 1.6f, 0.55f, 0.03f);
	lamps(b, 25.3f, 4.55f, 4.55f, 1.6f, 0.95f);
	// The cab: doors, windows, a visor over the screen, lamps along the roof.
	const Box4 low = { 11.4f, 17.8f, 4.5f, 4.7f, 11.4f, 17.7f, 4.6f, 9.7f }, high = { 11.4f, 17.7f, 4.6f, 9.6f, 11.6f, 16.5f, 4.25f, 13.0f };
	b.use(blue);
	low.draw(b);
	high.draw(b);
	b.block({ rectAt(11.6f, 16.5f, -4.25f, 4.25f, 13.0f), rectAt(12.1f, 15.7f, -3.7f, 3.7f, 13.55f) });
	b.use(kUnder);
	for (float s : { 0.03f, 0.515f })
		pane(b, high.front().part(s, 0.08f, s + 0.455f, 0.94f), kBlack);
	pane(b, high.back().part(0.2f, 0.25f, 0.8f, 0.85f), kBlack);
	b.use(blue, true);
	plateOn(b, low.left().part(0.12f, 0.02f, 0.9f, 1.0f), 0.1f);
	plateOn(b, high.left().part(0.12f, 0.0f, 0.9f, 0.96f), 0.1f);
	b.use(kUnder, true);
	pane(b, high.left().off(0.1f).part(0.16f, 0.08f, 0.8f, 0.9f), kBlack);
	b.use(kChromed, true);
	b.plaque({ 12.9f, 4.72f, 8.9f }, kOnLeft, kUp, 0.8f, 0.25f, 0.2f);
	b.rod({ 11.9f, 4.7f, 6.0f }, { 11.9f, 4.7f, 9.4f }, 0.1f, 5);
	b.use({ 0.86f, 0.44f, 0.08f, 0.5f }); // the baker's sign on the doors
	for (float s : { 1.0f, -1.0f })
	{
		Line disc;
		Builder::arc(disc, 0.0f, 0.0f, 1.0f, 0.0f, 330.0f, 11);
		b.plaque({ 14.8f, s * 4.66f, 7.3f }, s > 0.0f ? kOnLeft : kFore, kUp, disc, 0.05f);
	}
	b.use(light);
	b.block({ { { 16.4f, -4.3f, 12.75f }, { 16.4f, 4.3f, 12.75f }, { 16.35f, 4.3f, 13.1f }, { 16.35f, -4.3f, 13.1f } }, { { 17.9f, -4.0f, 12.2f }, { 17.9f, 4.0f, 12.2f }, { 17.85f, 4.0f, 12.4f }, { 17.85f, -4.0f, 12.4f } } });
	b.use(kAmber);
	row(b, { 0.0f, 1.7f, 0.0f }, 5, [&] { b.box(15.5f, 16.1f, -3.65f, -3.15f, 13.3f, 13.75f, 0.08f); });
	b.use(kUnder, true);
	mirrors(b, { 17.3f, 4.6f, 10.9f }, 1.75f, 1.2f, 3.2f, kUnder);
	b.use(kUnder);
	stack(b, { 10.4f, -4.7f, 4.6f }, 12.4f, 18.6f, 0.42f, kChromed);
	b.use(kChromed); // horns on the roof
	b.turned({ 12.6f, 1.4f, 13.8f }, { 14.9f, 1.4f, 13.8f }, { { 0.0f, 0.12f }, { 0.7f, 0.16f }, { 1.0f, 0.36f } }, 8);
	b.turned({ 12.9f, 0.7f, 13.8f }, { 14.6f, 0.7f, 13.8f }, { { 0.0f, 0.12f }, { 0.7f, 0.16f }, { 1.0f, 0.32f } }, 8);
	b.use(kDullTin); // behind it a rack, and the hoses to the trailer
	b.box(10.0f, 10.3f, -2.4f, 2.4f, 4.8f, 9.4f);
	b.use(kRed);
	pipe(b, { { 10.0f, -1.0f, 8.4f }, { 8.2f, -1.2f, 6.6f }, { 6.6f, -1.0f, 7.0f }, { 5.1f, -0.8f, 8.0f } }, 0.13f, 5);
	b.use({ 0.10f, 0.22f, 0.60f, 0.5f });
	pipe(b, { { 10.0f, 1.0f, 8.4f }, { 8.4f, 1.2f, 6.4f }, { 6.8f, 1.0f, 6.9f }, { 5.1f, 0.8f, 8.0f } }, 0.13f, 5);
	b.use(kUnder, true); // guards over the driving wheels
	mudguard(b, 5.8f, 2.4f, 2.9f, 60.0f, 150.0f, 2.6f, 5.6f, 0.15f, 5);
	mudguard(b, 0.2f, 2.4f, 2.9f, 30.0f, 120.0f, 2.6f, 5.6f, 0.15f, 5);

	b.on("TRAILER", "TRAILER");
	b.use(kUnder);
	b.box(-47.8f, 4.8f, -5.4f, 5.4f, 5.4f, 6.2f);
	trailerAxles(b, -36.8f, -42.5f, 5.6f);
	b.use(tin);
	b.box(-48.8f, 5.0f, -6.2f, 6.2f, 6.1f, 17.7f);
	b.block({ rectAt(-48.8f, 5.0f, -6.2f, 6.2f, 17.7f), rectAt(-48.5f, 4.7f, -5.8f, 5.8f, 18.15f) });
	b.use(dark);
	b.box(4.9f, 5.2f, -5.8f, 5.8f, 6.5f, 17.4f, 0.1f);
	b.use(tin);
	row(b, { 0.0f, 2.2f, 0.0f }, 5, [&] { b.box(5.1f, 5.4f, -4.55f, -4.25f, 6.7f, 17.2f); });
	b.use(paint(0.52f, 0.57f, 0.565f, 0.1f)); // hoops under the roof's skin
	row(b, { -4.85f, 0.0f, 0.0f }, 11, [&] { b.box(2.2f, 2.5f, -5.8f, 5.8f, 18.1f, 18.25f); });
	b.use(paint(0.50f, 0.555f, 0.545f, 0.12f), true); // rails along the top and bottom, posts at the corners
	b.box(-49.0f, 5.2f, 6.15f, 6.45f, 17.0f, 17.75f, 0.05f);
	b.box(-49.0f, 5.2f, 6.15f, 6.45f, 6.0f, 6.7f, 0.05f);
	for (float x : { -48.7f, 4.8f })
		b.box(x - 0.4f, x + 0.4f, 6.1f, 6.5f, 6.0f, 17.7f, 0.05f);
	b.use(blue, true);
	b.box(-48.2f, 4.3f, 6.1f, 6.3f, 6.75f, 9.0f);
	b.use(kRed, true); // what shines back at night
	row(b, { -4.6f, 0.0f, 0.0f }, 12, [&] { b.box(1.6f, 3.4f, 6.4f, 6.5f, 6.2f, 6.55f); });
	b.use(kAmber, true);
	for (float x : { -48.0f, 4.0f })
		b.box(x - 0.4f, x + 0.4f, 6.4f, 6.6f, 17.15f, 17.6f, 0.04f);
	// A loaf in a ring, and big letters.
	for (float s : { 1.0f, -1.0f })
	{
		const V3 at = { -2.6f, s * 6.2f, 13.1f }, right = s > 0.0f ? kOnLeft : kFore;
		Line disc, inner, loaf = { { -2.2f, -1.7f }, { 2.2f, -1.7f }, { 2.2f, 0.1f } };
		Builder::arc(disc, 0.0f, 0.0f, 3.7f, 0.0f, 345.0f, 23);
		Builder::arc(inner, 0.0f, 0.0f, 3.1f, 0.0f, 345.0f, 23);
		Builder::arc(loaf, 1.3f, 0.6f, 1.25f, -20.0f, 100.0f, 5);
		Builder::arc(loaf, -1.3f, 0.6f, 1.25f, 80.0f, 200.0f, 5);
		b.use({ 0.88f, 0.43f, 0.06f, 0.5f });
		b.plaque(at, right, kUp, disc, 0.08f);
		b.use({ 0.12f, 0.11f, 0.46f, 0.5f });
		b.plaque(at + kLeft * (s * 0.08f), right, kUp, inner, 0.05f);
		b.use({ 0.90f, 0.52f, 0.13f, 0.5f });
		b.plaque(at + kLeft * (s * 0.13f), right, kUp, loaf, 0.06f);
		b.use({ 0.35f, 0.17f, 0.10f, 0.5f });
		for (float k : { -1.1f, 0.0f, 1.1f })
			b.plaque(at + kLeft * (s * 0.19f) + right * k + kUp * 0.75f, right + kUp * 0.7f, kUp - right * 0.7f, 0.32f, 1.1f, 0.03f);
	}
	b.use({ 0.36f, 0.19f, 0.09f, 0.5f });
	letters(b, -26.9f, 6.24f, 14.05f, 4.5f, "HEAPS FULL");
	b.use({ 0.93f, 0.50f, 0.10f, 0.5f });
	letters(b, -26.6f, 6.28f, 14.3f, 4.5f, "HEAPS FULL");
	b.use({ 0.13f, 0.12f, 0.50f, 0.5f });
	letters(b, -26.6f, 6.28f, 10.45f, 1.7f, "FULL SHELF SALE");
	// The doors behind, a bar to stop cars under them, legs to stand on.
	b.use(dark);
	for (float s : { -1.0f, 1.0f })
	{
		b.plaque({ -48.8f, s * 2.95f, 11.9f }, kOnBack, kUp, 5.7f, 10.6f, 0.25f, 0.1f);
	}
	b.use(kDullTin);
	for (float y : { -4.4f, -1.2f, 1.2f, 4.4f })
	{
		b.rod({ -49.2f, y, 6.8f }, { -49.2f, y, 17.0f }, 0.14f, 5);
		b.box(-49.4f, -49.0f, y - 0.5f, y + 0.5f, 9.4f, 9.8f);
	}
	b.use(kRed, true);
	b.plaque({ -49.0f, 5.4f, 6.35f }, kOnBack, kUp, 1.2f, 0.5f, 0.1f);
	b.use(kDullTin, true);
	b.block({ rectAt(-48.8f, -48.3f, 3.0f, 3.6f, 2.6f), rectAt(-47.2f, -46.6f, 3.0f, 3.6f, 5.6f) });
	b.use(kHazard);
	b.box(-49.1f, -48.6f, -5.4f, 5.4f, 2.4f, 3.3f, 0.08f);
	b.use(kDullTin, true);
	b.box(-9.4f, -8.4f, 3.6f, 4.6f, 1.6f, 5.6f, 0.08f);
	b.box(-9.9f, -7.9f, 3.2f, 5.0f, 1.2f, 1.6f, 0.1f);
	b.rod({ -8.9f, 4.0f, 2.6f }, { -6.0f, 4.0f, 5.6f }, 0.16f, 5);

	wheels(b, { { "TIRE01", "TIRE01", 20.5f, -4.8f, 2.42f }, { "TIRE02", "TIRE02", 20.5f, 4.6f, 2.42f } }, [&] { roadWheel(b, 2.42f, 2.0f, 0, kRimSilver); });
	wheels(b, { { "TIRE03", "TIRE03", 5.7f, -4.8f, 2.42f }, { "TIRE04", "TIRE04", 5.7f, 4.6f, 2.42f }, { "TIRE05", "TIRE05", 0.1f, -4.8f, 2.42f }, { "TIRE06", "TIRE06", 0.1f, 4.6f, 2.42f }, { "TIRE07", "TIRE07", -42.0f, 4.6f, 2.42f },
		{ "TIRE08", "TIRE08", -36.3f, -4.8f, 2.42f }, { "TIRE09", "TIRE09", -42.0f, -4.8f, 2.42f }, { "TIRE10", "TIRE10", -36.3f, 4.6f, 2.42f } }, [&] { roadWheel(b, 2.42f, 1.7f, 0, kRimSilver, true); });
}

// A cab over the engine, a row of ribbed pipes behind it, a low flat trailer. load: 0 nothing, 1 two
// crates wide, 2 the same but larger.
void convoyTruck(Builder &b, int load)
{
	const Tint teal = paint(0.07f, 0.36f, 0.44f, 0.05f, 0.22f), deep = paint(0.035f, 0.16f, 0.22f, 0.05f, 0.3f), red = paint(0.50f, 0.07f, 0.045f, 0.0f, 0.3f), pale = paint(0.30f, 0.72f, 0.72f, 0.0f, 0.3f);
	b.on("CAB", "CAB");
	tractorFrame(b, -1.9f, 22.6f, 9.0f, 15.6f, kChromed, 4.6f, -1.2f);
	// The cab seen from the side: upright below, the screen raked, the brow running up to the pipes.
	b.use(teal);
	auto rib = [](float x0, float x1, float z, float w) { return rectAt(x0, x1, -w, w, z); };
	b.block({ rib(14.2f, 23.6f, 5.8f, 6.0f), rib(14.2f, 23.8f, 9.4f, 6.15f), rib(14.2f, 22.2f, 12.9f, 6.0f), rib(14.2f, 20.8f, 14.4f, 5.6f), rib(14.2f, 18.4f, 15.3f, 4.9f), rib(14.2f, 15.8f, 15.8f, 4.0f) });
	b.use(deep);
	b.block({ rectAt(21.9f, 23.4f, -5.8f, 5.8f, 3.3f), rectAt(21.9f, 23.62f, -6.05f, 6.05f, 5.85f) });
	b.use(teal, true); // cheeks before and behind the wheel
	b.slab({ { 14.2f, 5.9f }, { 14.2f, 5.0f }, { 15.4f, 5.0f }, { 16.0f, 5.9f } }, 4.0f, 6.0f);
	b.use(red, true); // a band that sweeps over the wheel, its lower edge pale
	mudguard(b, 19.2f, 3.0f, 3.9f, 21.0f, 148.0f, 5.6f, 6.28f, 1.25f, 10);
	b.use(pale, true);
	mudguard(b, 19.2f, 3.0f, 3.25f, 8.0f, 162.0f, 4.0f, 6.4f, 0.68f, 10);
	b.use(kUnder, true); // the dark over the wheel
	mudguard(b, 19.2f, 3.0f, 3.0f, 0.0f, 180.0f, 3.2f, 6.0f, 0.25f, 9);
	b.use(red);
	b.block({ { { 21.1f, -0.7f, 14.3f }, { 21.1f, 0.7f, 14.3f }, { 21.1f, 0.35f, 14.35f }, { 21.1f, -0.35f, 14.35f } }, { { 17.2f, -0.5f, 15.5f }, { 17.2f, 0.5f, 15.5f }, { 17.2f, 0.3f, 15.7f }, { 17.2f, -0.3f, 15.7f } } });
	// Windows.
	const Quad screen = { { 23.8f, -6.15f, 9.4f }, { 23.8f, 6.15f, 9.4f }, { 22.2f, 6.0f, 12.9f }, { 22.2f, -6.0f, 12.9f } }, side = { { 23.8f, 6.15f, 9.4f }, { 14.2f, 6.15f, 9.4f }, { 14.2f, 6.0f, 12.9f }, { 22.2f, 6.0f, 12.9f } };
	b.use(kChromed);
	pane(b, screen.part(0.04f, 0.08f, 0.49f, 0.96f), kChromed, 0.16f);
	pane(b, screen.part(0.51f, 0.08f, 0.96f, 0.96f), kChromed, 0.16f);
	b.use(kChromed, true);
	pane(b, side.part(0.06f, 0.06f, 0.63f, 0.84f), kChromed, 0.16f);
	pane(b, side.part(0.79f, 0.24f, 0.94f, 0.94f), kChromed, 0.16f);
	b.use(kUnder, true);
	b.rod(screen.at(0.6f, 0.1f) + V3{ 0.25f, 0.0f, 0.0f }, screen.at(0.76f, 0.55f) + V3{ 0.25f, 0.0f, 0.0f }, 0.09f, 4);
	b.use(teal, true);
	b.plaque({ 17.6f, 6.05f, 8.4f }, kOnLeft, kUp, 0.9f, 0.25f, 0.25f);
	b.use(kBore); // two hatches on the roof
	for (float y : { -2.7f, 2.7f })
		b.block({ { { 18.0f, y - 1.3f, 15.4f }, { 18.0f, y + 1.3f, 15.4f }, { 16.4f, y + 1.1f, 15.75f }, { 16.4f, y - 1.1f, 15.75f } }, { { 18.1f, y - 1.3f, 15.55f }, { 18.1f, y + 1.3f, 15.55f }, { 16.5f, y + 1.1f, 15.9f }, { 16.5f, y - 1.1f, 15.9f } } });
	// Face: grille, round lamps, bumper.
	b.use(kChromed);
	b.plaque({ 23.6f, 0.0f, 6.9f }, kOnFront, kUp, 5.4f, 2.9f, 0.25f, 0.08f);
	b.use(kGrille);
	b.plaque({ 23.85f, 0.0f, 6.9f }, kOnFront, kUp, 4.9f, 2.4f, 0.04f);
	b.use(kDullTin);
	row(b, { 0.0f, 0.0f, 0.55f }, 4, [&] { b.box(23.85f, 24.0f, -2.4f, 2.4f, 5.95f, 6.15f); });
	row(b, { 0.0f, 0.8f, 0.0f }, 6, [&] { b.box(23.85f, 24.0f, -2.1f, -1.95f, 5.7f, 8.1f); });
	roundLamps(b, 23.7f, 4.3f, 6.8f, 0.82f);
	b.use(kDullTin);
	b.beam({ { -6.3f, 3.2f }, { 6.3f, 3.2f }, { 6.3f, 4.9f }, { -6.3f, 4.9f } }, 23.2f, 24.1f, 0.15f);
	b.use(kChromed, true);
	b.box(24.0f, 24.4f, 1.6f, 2.2f, 3.0f, 5.2f, 0.08f);
	b.use(kUnder, true);
	mirrors(b, { 21.2f, 6.0f, 11.2f }, 1.0f, 0.9f, 2.4f, kChromed);
	// The pipes: nine side by side, leaning back, each ribbed.
	b.use({ 0.40f, 0.39f, 0.41f, 0.35f, 0.7f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.1f });
	Line ribbed;
	for (int i = 0; i < 6; ++i)
	{
		const float t = static_cast<float>(i) / 6.0f;
		ribbed.push_back({ t, 0.62f });
		ribbed.push_back({ t + 0.083f, 0.42f });
	}
	ribbed.push_back({ 1.0f, 0.62f });
	row(b, { 0.0f, 1.24f, 0.0f }, 9, [&] { b.turned({ 13.55f, -4.96f, 11.4f }, { 13.0f, -4.96f, 17.6f }, ribbed, 6, false); });
	row(b, { 0.0f, 1.24f, 0.0f }, 9, [&] { b.turned({ 13.0f, -4.96f, 17.3f }, { 11.4f, -4.96f, 18.9f }, { { 0.0f, 0.62f }, { 0.3f, 0.45f }, { 0.45f, 0.62f }, { 0.75f, 0.45f }, { 0.9f, 0.62f }, { 1.0f, 0.62f } }, 6); });
	b.use(kChromed, true);
	b.box(12.7f, 14.1f, 5.45f, 5.9f, 11.2f, 17.4f, 0.12f);
	b.use(kChromed);
	b.box(12.7f, 14.2f, -5.9f, 5.9f, 10.8f, 11.5f, 0.12f);
	b.use(kTeam); // their colour: a deflector on the roof, a bar along the ends of the pipes
	b.block({ { { 17.4f, -0.3f, 15.6f }, { 17.4f, 0.3f, 15.6f }, { 14.0f, 2.8f, 15.7f }, { 14.0f, -2.8f, 15.7f } }, { { 17.2f, -0.1f, 15.8f }, { 17.2f, 0.1f, 15.8f }, { 13.8f, 2.4f, 17.6f }, { 13.8f, -2.4f, 17.6f } } });
	b.box(10.2f, 11.2f, -5.3f, 5.5f, 17.0f, 18.9f, 0.12f);
	// A box of tools in planks, a deck of planks, a board that keeps the load from the cab.
	b.use(kOldPlank);
	b.box(9.0f, 12.4f, -3.9f, 3.9f, 5.2f, 11.0f, 0.1f);
	b.use(kUnder);
	for (float y : { -2.6f, 2.6f })
		b.box(8.9f, 12.5f, y - 0.25f, y + 0.25f, 5.2f, 11.15f, 0.05f);
	b.use(teal, true);
	b.box(8.0f, 14.2f, 5.0f, 6.1f, 4.9f, 5.4f, 0.08f);
	b.use(kUnder, true);
	b.box(-1.8f, 7.6f, 2.4f, 3.1f, 4.4f, 5.2f);

	b.on("TRAILER", "TRAILER");
	const Tint deck = paint(0.17f, 0.17f, 0.175f, 0.18f, 0.7f), seam = Tint{ 0.075f, 0.075f, 0.08f, 0.8f };
	b.use(deck);
	b.box(-47.6f, 7.0f, -5.9f, 5.9f, 6.1f, 7.35f, 0.1f);
	b.slab({ { 6.4f, 7.3f }, { 6.4f, 9.9f }, { -1.0f, 9.9f }, { -3.8f, 7.3f } }, -3.9f, 3.9f, 0.1f);
	b.use(seam);
	for (float y : { -3.9f, -1.3f, 1.3f, 3.9f })
	{
		b.box(-47.3f, -3.9f, y - 0.14f, y + 0.14f, 7.3f, 7.48f);
		if (std::fabs(y) < 2.0f)
			b.box(-0.9f, 6.2f, y - 0.14f, y + 0.14f, 9.85f, 10.03f);
	}
	b.use(paint(0.25f, 0.25f, 0.26f, 0.25f, 0.6f), true); // rails along it, pockets for stakes
	b.box(-48.0f, 7.1f, 5.7f, 6.2f, 6.0f, 7.6f, 0.08f);
	b.use(seam, true);
	row(b, { -4.6f, 0.0f, 0.0f }, 12, [&] { b.box(3.4f, 4.4f, 6.15f, 6.35f, 6.3f, 7.3f); });
	trailerAxles(b, -34.0f, -39.8f, 6.1f);
	b.use(kUnder, true);
	b.box(-36.0f, 4.0f, 1.6f, 2.6f, 5.2f, 6.1f);
	b.use(kDullTin, true);
	b.box(-6.4f, -5.4f, 3.4f, 4.4f, 1.8f, 6.1f, 0.08f);
	b.box(-6.9f, -4.9f, 3.0f, 4.8f, 1.4f, 1.8f, 0.1f);
	b.use(kOldPlank);
	const Tint boards[3] = { { 0.47f, 0.34f, 0.19f, 0.9f, 0.0f, Wood }, { 0.37f, 0.26f, 0.15f, 0.9f, 0.0f, Wood }, { 0.56f, 0.42f, 0.25f, 0.9f, 0.0f, Wood } };
	for (int i = 0; i < 8; ++i)
	{
		b.use(boards[(i * 2 + i / 3) % 3]);
		b.box(6.7f, 7.4f, -6.1f + 1.54f * static_cast<float>(i), -4.68f + 1.54f * static_cast<float>(i), 6.0f, 17.4f + 0.95f * std::fabs(std::sin(2.3f * static_cast<float>(i) + 0.6f)), 0.08f);
	}
	b.use(kUnder);
	for (float z : { 8.4f, 15.2f })
		b.box(6.5f, 6.75f, -6.0f, 6.0f, z, z + 0.8f);
	b.use(kTeam);
	b.box(-48.3f, -47.7f, -5.8f, 5.6f, 6.0f, 7.1f, 0.08f);
	b.box(-48.1f, -46.6f, -5.9f, 5.7f, 7.3f, 7.55f, 0.05f);
	b.use(kRed, true);
	b.plaque({ -48.0f, 4.6f, 5.4f }, kOnBack, kUp, 1.4f, 0.6f, 0.15f);
	b.use(kUnder);
	b.box(-47.9f, -47.4f, -5.2f, 5.2f, 5.0f, 6.0f);
	if (load > 0)
	{
		const float w = load == 1 ? 4.5f : 7.7f;
		b.on("BOXES", "BOXES");
		crates(b, -34.4f, -5.9f, -w - 0.1f, w - 0.1f, 7.5f, 17.3f, 4, 2, 2);
		b.loose = true; // (or all crates would show the shade of the first one's strap)
		b.use({ 0.14f, 0.13f, 0.12f, 0.7f }); // straps over them
		for (float x : { -30.8f, -9.5f })
		{
			b.box(x - 0.3f, x + 0.3f, -w - 0.25f, w + 0.05f, 17.3f, 17.48f);
			for (float y : { -w - 0.1f, w - 0.1f })
				b.box(x - 0.3f, x + 0.3f, y - 0.16f, y + 0.16f, 7.5f, 17.4f);
		}
		b.loose = false;
	}
	wheels(b, { { "TIRE01", "TIRE01", 19.2f, -4.9f, 2.5f }, { "TIRE02", "TIRE02", 19.2f, 4.7f, 2.5f } }, [&] { roadWheel(b, 2.5f, 2.0f, 0, kRimSilver); });
	wheels(b, { { "TIRE03", "TIRE03", 4.6f, -4.9f, 2.5f }, { "TIRE04", "TIRE04", 4.6f, 4.7f, 2.5f }, { "TIRE05", "TIRE05", -1.2f, -4.9f, 2.5f }, { "TIRE06", "TIRE06", -1.2f, 4.7f, 2.5f }, { "TIRE07", "TIRE07", -34.0f, -4.9f, 2.5f },
		{ "TIRE08", "TIRE08", -34.0f, 4.7f, 2.5f }, { "TIRE09", "TIRE09", -39.8f, -4.9f, 2.5f }, { "TIRE10", "TIRE10", -39.8f, 4.7f, 2.5f } }, [&] { roadWheel(b, 2.5f, 1.7f, 0, kRimSilver, true); });
}

// ---- lorries of armies and farms ----------------------------------------------------------------

const Tint kTiltSide = { 0.50f, 0.325f, 0.17f, 0.95f, 0.0f, Cloth, 0.46f, 0.29f, 0.145f, 0.9f }, kTiltTop = { 0.88f, 0.77f, 0.58f, 0.95f, 0.0f, Cloth, 0.82f, 0.69f, 0.49f, 0.9f }, kRope = { 0.62f, 0.50f, 0.28f, 0.9f }, kTanHub = { 0.62f, 0.46f, 0.24f, 0.5f, 0.2f },
	kMudRubber = { 0.33f, 0.295f, 0.25f, 0.95f };

// Six wheels, a long nose, a canvas over the bed on four hoops.
void supplyTruck(Builder &b)
{
	const bool hit = b.wear != Whole, wreck = b.wear == Burnt;
	const Tint green = paint(0.285f, 0.29f, 0.235f, 0.16f, 0.6f), pale = paint(0.50f, 0.48f, 0.43f, 0.2f, 0.5f), dark = paint(0.19f, 0.195f, 0.165f, 0.2f, 0.7f);
	b.fit = [=](V3 p) { // a little to the right, as its wheels stand; a wreck has sunk and leans
		return wreck ? V3{ p.x, p.y - 0.25f - (p.z - 4.0f) * 0.07f, p.z - 0.7f + p.y * 0.05f + p.x * 0.02f } : V3{ p.x, p.y - 0.25f, p.z };
	};
	b.on("HULL", "CHASSIS");
	b.use(kUnder, true);
	b.box(-16.0f, 17.6f, 1.6f, 2.5f, 3.2f, 4.6f, 0.08f);
	b.box(-14.2f, -3.4f, 2.6f, 3.2f, 2.1f, 3.3f, 0.1f);
	b.use(kUnder);
	for (float x : { 13.9f, -6.0f, -11.6f })
	{
		b.rod({ x, -5.4f, 2.5f }, { x, 5.4f, 2.5f }, 0.45f, 6);
		b.turned({ x, 0.0f, 1.4f }, { x, 0.0f, 3.6f }, { { 0.0f, 0.5f }, { 0.3f, 1.1f }, { 0.7f, 1.1f }, { 1.0f, 0.5f } }, 8);
	}
	b.box(5.0f, 11.0f, -1.4f, 1.4f, 2.4f, 4.4f, 0.3f);
	// Nose, with a raised lid and a star on it.
	b.use(green);
	b.block({ bay(10.2f, { { 5.0f, 4.4f }, { 5.1f, 8.1f }, { 4.5f, 8.95f } }), bay(17.0f, { { 4.7f, 4.5f }, { 4.7f, 7.6f }, { 4.1f, 8.4f } }), bay(17.5f, { { 4.5f, 4.6f }, { 4.5f, 7.4f }, { 3.9f, 8.0f } }) });
	const Quad lid = { { 10.2f, 4.5f, 8.95f }, { 10.2f, -4.5f, 8.95f }, { 17.0f, -4.1f, 8.4f }, { 17.0f, 4.1f, 8.4f } };
	plateOn(b, lid.part(0.12f, 0.1f, 0.88f, 0.94f), 0.22f);
	b.use(kWhite);
	b.starOn(lid.off(0.23f).at(0.5f, 0.5f), kRight, lid.d - lid.a, 1.95f, 0.05f);
	b.use(green);
	for (float s : { 1.0f, -1.0f }) // louvres on its sides
		row(b, { -0.8f, 0.0f, 0.0f }, 5, [&] { b.plaque({ 15.6f, s * 4.88f, 7.1f }, s > 0.0f ? kOnLeft : kFore, kUp, 0.4f, 1.3f, 0.14f, 0.05f); });
	b.use(pale);
	b.plaque({ 17.48f, 0.0f, 6.1f }, kOnFront, kUp, 7.0f, 3.1f, 0.28f, 0.08f);
	b.use(kGrille);
	b.plaque({ 17.76f, 0.0f, 6.1f }, kOnFront, kUp, 6.3f, 2.5f, 0.04f);
	b.use(pale);
	row(b, { 0.0f, 0.0f, 0.55f }, 5, [&] { b.box(17.76f, 17.95f, -3.15f, 3.15f, 4.9f, 5.12f); });
	roundLamps(b, 17.3f, 4.05f, 7.75f, 0.6f);
	b.use(kDullTin, true); // wings of bent sheet that run out into the step
	bent(b, { { 17.0f, 4.6f }, { 16.3f, 6.35f }, { 12.2f, 6.45f }, { 10.1f, 3.2f }, { 4.9f, 3.2f } }, 0.3f, 4.6f, 7.0f);
	b.use(paint(0.24f, 0.17f, 0.125f, 0.55f, 0.7f)); // a bumper of rusty channel, a rail over it
	b.beam({ { -7.5f, 3.0f }, { 7.5f, 3.0f }, { 7.5f, 4.6f }, { -7.5f, 4.6f } }, 17.9f, 18.7f, 0.12f);
	b.use(kDullTin);
	b.rod({ 18.5f, -7.2f, 5.6f }, { 18.5f, 7.2f, 5.6f }, 0.2f, 6);
	row(b, { 0.0f, 3.55f, 0.0f }, 5, [&] { b.rod({ 18.4f, -7.1f, 4.5f }, { 18.5f, -7.1f, 5.7f }, 0.17f, 5); });
	b.use(kRed, true);
	b.box(18.6f, 19.0f, 3.2f, 4.2f, 3.4f, 4.2f, 0.1f);
	// The cab.
	const Box4 low = { 5.1f, 10.4f, 5.2f, 4.3f, 5.1f, 10.4f, 5.2f, 8.7f }, high = { 5.1f, 10.4f, 5.2f, 8.65f, 5.4f, 9.5f, 4.75f, 11.3f };
	b.use(green);
	low.draw(b);
	high.draw(b);
	b.block({ rectAt(5.2f, 9.8f, -4.9f, 4.9f, 11.25f), rectAt(5.3f, 9.7f, -4.7f, 4.7f, 11.5f), rectAt(5.8f, 9.0f, -4.2f, 4.2f, 11.8f) });
	b.box(6.4f, 8.2f, -1.6f, 1.6f, 11.7f, 11.95f, 0.08f);
	for (float s : { 0.04f, 0.515f })
		pane(b, high.front().part(s, 0.1f, s + 0.445f, 0.9f), green, 0.22f, 0.12f);
	pane(b, high.back().part(0.25f, 0.2f, 0.75f, 0.8f), dark);
	b.use(green, true);
	plateOn(b, low.left().part(0.07f, 0.06f, 0.9f, 0.98f), 0.1f);
	pane(b, high.left().part(0.12f, 0.08f, 0.86f, 0.88f), green, 0.22f, 0.12f);
	b.use(kWhite, true);
	b.starOn({ 7.6f, 5.32f, 6.4f }, kOnLeft, kUp, 1.05f, 0.05f);
	b.use(dark, true);
	b.plaque({ 6.0f, 5.3f, 7.9f }, kOnLeft, kUp, 0.8f, 0.25f, 0.2f);
	mirrors(b, { 10.0f, 5.0f, 9.8f }, 1.3f, 0.9f, 1.8f, dark);
	b.use(kUnder);
	stack(b, { 11.0f, -5.9f, 6.4f }, 10.6f, 14.3f, 0.4f, kDullTin);
	// The bed: boards with ribs, lockers under it, flaps.
	b.use(dark);
	b.box(-16.4f, 4.8f, -7.1f, 7.1f, 4.6f, 5.1f);
	b.use(green, true);
	b.box(-16.4f, 4.8f, 6.8f, 7.2f, 4.7f, 7.6f, 0.06f);
	row(b, { -2.95f, 0.0f, 0.0f }, 8, [&] { b.box(4.3f, 4.75f, 7.15f, 7.45f, 4.7f, 7.6f, 0.06f); });
	b.use(dark, true);
	row(b, { -2.95f, 0.0f, 0.0f }, 7, [&] { b.plaque({ 3.05f, 7.2f, 5.6f }, kOnLeft, kUp, 1.5f, 0.5f, 0.05f); });
	b.use(green);
	b.box(-16.75f, -16.4f, -7.2f, 7.2f, 4.7f, 7.7f, 0.06f);
	b.box(4.5f, 4.8f, -7.1f, 7.1f, 4.7f, 7.7f);
	row(b, { 0.0f, 3.4f, 0.0f }, 4, [&] { b.box(-16.95f, -16.7f, -5.35f, -4.85f, 4.7f, 7.7f, 0.05f); });
	b.use(green, true);
	b.box(-2.0f, 4.2f, 5.0f, 7.0f, 1.7f, 4.3f, 0.12f);
	b.use(dark, true);
	bar(b, { 3.9f, 7.0f, 2.0f }, { -1.7f, 7.0f, 4.0f }, 0.13f); // straps over them
	bar(b, { 3.9f, 7.0f, 4.0f }, { -1.7f, 7.0f, 2.0f }, 0.13f);
	for (float x : { 0.6f, 2.6f, -1.0f })
		b.box(x - 0.15f, x + 0.15f, 6.95f, 7.12f, 1.65f, 4.35f);
	b.use(paint(0.55f, 0.30f, 0.25f, 0.2f, 0.6f), true);
	b.block({ { { -15.8f, 5.0f, 2.8f }, { -15.6f, 5.0f, 2.8f }, { -15.6f, 7.0f, 2.8f }, { -15.8f, 7.0f, 2.8f } }, { { -14.6f, 5.0f, 4.7f }, { -14.4f, 5.0f, 4.7f }, { -14.4f, 7.0f, 4.7f }, { -14.6f, 7.0f, 4.7f } } });
	b.use(kRed, true);
	b.plaque({ -16.95f, 6.3f, 5.2f }, kOnBack, kUp, 0.9f, 0.6f, 0.15f);
	// The canvas: drawn tight over the hoops, slack between them.
	auto side = [&](float x, float in) { return bay(x, { { 7.0f - in, 7.3f }, { 7.15f - in * 1.2f, 9.8f }, { 6.9f - in, 12.3f } }); };
	auto top = [&](float x, float in) { return bay(x, { { 7.05f - in, 11.9f }, { 6.95f - in, 12.4f }, { 5.7f, 13.35f - in }, { 3.0f, 14.2f - in * 1.5f }, { 0.0f, 14.45f - in * 1.6f } }); };
	std::vector<Ring> sides, tops;
	for (int i = 0; i <= 8; ++i)
	{
		const float x = 4.6f - 2.6f * static_cast<float>(i), in = (i & 1) ? 0.32f : 0.0f;
		sides.push_back(side(x, in));
		tops.push_back(top(x + (i == 0 ? 0.15f : i == 8 ? -0.15f : 0.0f), in));
	}
	b.use(kTiltSide);
	b.skin(sides, true, true, 0.9f);
	b.use(kTiltTop);
	b.skin(tops, true, true, 0.9f);
	b.use({ 0.57f, 0.40f, 0.22f, 0.95f, 0.0f, Cloth, 0.64f, 0.47f, 0.28f, 0.5f }); // water has stood in the hollows
	for (int i = 1; i < 8; i += 2)
		b.over(tops, static_cast<float>(i) - 0.26f, static_cast<float>(i) + 0.26f, 2.6f / 9.0f, 5.4f / 9.0f, 0.05f);
	b.use(kRope, true); // lashed down at every rib
	row(b, { -2.95f, 0.0f, 0.0f }, 7, [&] {
		b.rod({ 4.4f, 7.25f, 6.6f }, { 3.0f, 7.3f, 8.0f }, 0.09f, 4);
		b.rod({ 3.0f, 7.3f, 8.0f }, { 1.6f, 7.25f, 6.6f }, 0.09f, 4);
	});
	b.use({ 0.36f, 0.22f, 0.11f, 0.95f, 0.0f, Cloth, 0.30f, 0.18f, 0.09f, 1.0f }); // the flap behind, tied shut
	b.plaque({ -16.2f, 0.0f, 10.2f }, kOnBack, kUp, 8.0f, 5.4f, 0.16f, 0.1f);
	b.use(kRope);
	for (float y : { -4.0f, 0.0f, 4.0f })
		b.box(-16.45f, -16.3f, y - 0.1f, y + 0.1f, 7.6f, 12.8f);
	// What hits have torn: holes, a hoop showing.
	b.hidden = !hit;
	b.loose = true; // (they throw no shade on the whole one's skin)
	b.use(kBore);
	const Line tear = { { -2.0f, -0.6f }, { -0.7f, -1.2f }, { 0.4f, -0.5f }, { 1.9f, -0.9f }, { 1.2f, 0.4f }, { 0.2f, 1.1f }, { -0.6f, 0.5f }, { -1.5f, 0.8f } };
	b.plaque({ -6.6f, -7.1f, 10.4f }, kFore, kUp, tear, 0.1f);
	b.plaque({ -13.0f, 7.1f, 10.6f }, kOnLeft, kUp, tear, 0.1f);
	b.plaque({ -3.0f, 3.2f, 14.0f }, kFore, { 0.0f, 1.0f, -0.3f }, tear, 0.12f);
	b.loose = b.hidden = false;
	auto off = [&](float dy, float dz) { return wreck ? V3{ 0.0f, dy, dz } : V3{ 0.0f, 0.0f, 0.0f }; };
	const V3 a = off(1.3f, 0.3f), c = off(0.8f, 0.0f), d = off(-0.9f, 0.6f), e = off(1.4f, 0.6f);
	wheels(b, { { "TIRE01", "TIRE01|01", 13.9f, 4.9f + a.y, 2.52f + a.z }, { "TIRE02", "TIRE02|02", 13.9f, -4.95f, 2.52f }, { "TIRE03", "TIRE03|03", -6.0f, 5.95f, 2.52f }, { "TIRE04", "TIRE04|04", -6.0f, -5.85f + e.y, 2.52f + e.z },
		{ "TIRE05", "TIRE05|05", -11.6f, 5.95f + c.y, 2.52f }, { "TIRE06", "TIRE06|06", -11.6f, -5.85f + d.y, 2.52f + d.z } }, [&] { roadWheel(b, 2.55f, 2.1f, 11, kTanHub); });
	b.fit = nullptr;
}

// A stubby lorry with an open bed and their colour on its rails; what it brings are drums.
void toxicTruck(Builder &b)
{
	const Tint green = paint(0.43f, 0.49f, 0.44f, 0.18f, 0.55f), pale = paint(0.68f, 0.70f, 0.64f, 0.18f, 0.5f), dark = paint(0.31f, 0.35f, 0.315f, 0.2f, 0.6f), white = paint(0.72f, 0.70f, 0.74f, 0.1f, 0.4f);
	b.on("HULL", "CHASSIS");
	b.use(kUnder, true);
	b.box(-17.6f, 13.0f, 1.6f, 2.5f, 3.2f, 4.8f, 0.08f);
	b.use(kUnder);
	for (float x : { 8.4f, -12.7f })
	{
		b.rod({ x, -5.4f, 2.6f }, { x, 5.4f, 2.6f }, 0.45f, 6);
		b.turned({ x, 0.0f, 1.4f }, { x, 0.0f, 3.7f }, { { 0.0f, 0.5f }, { 0.3f, 1.1f }, { 0.7f, 1.1f }, { 1.0f, 0.5f } }, 8);
	}
	b.box(0.5f, 6.0f, -1.6f, 1.6f, 2.2f, 4.6f, 0.3f);
	// The nose, short and blunt.
	b.use(green);
	b.block({ bay(9.7f, { { 5.4f, 5.0f }, { 5.5f, 9.1f }, { 4.8f, 10.2f } }), bay(13.0f, { { 5.2f, 5.0f }, { 5.2f, 8.6f }, { 4.5f, 9.6f } }), bay(13.7f, { { 4.9f, 5.2f }, { 4.9f, 8.3f }, { 4.2f, 9.1f } }) });
	b.use(pale);
	b.plaque({ 13.66f, 0.0f, 6.9f }, kOnFront, kUp, 6.0f, 3.2f, 0.25f, 0.08f);
	b.use(kGrille);
	b.plaque({ 13.92f, 0.0f, 6.9f }, kOnFront, kUp, 5.4f, 2.6f, 0.04f);
	b.use(pale);
	row(b, { 0.0f, 0.0f, 0.46f }, 6, [&] { b.box(13.92f, 14.08f, -2.7f, 2.7f, 5.68f, 5.88f); });
	b.use(green);
	row(b, { 0.0f, 0.9f, 0.0f }, 4, [&] { b.box(13.6f, 13.95f, -1.7f, -1.0f, 8.65f, 8.95f, 0.06f); });
	lamps(b, 13.7f, 4.0f, 7.6f, 1.1f, 1.0f);
	b.use(kAmber, true);
	b.plaque({ 13.5f, 4.95f, 7.6f }, kOnLeft, kUp, 0.4f, 0.9f, 0.1f);
	b.use(kGrille); // a slot across the lid
	const Quad lid = { { 9.7f, 4.8f, 10.2f }, { 9.7f, -4.8f, 10.2f }, { 13.0f, -4.5f, 9.6f }, { 13.0f, 4.5f, 9.6f } };
	plateOn(b, lid.part(0.25f, 0.52f, 0.75f, 0.68f), 0.08f);
	b.use(pale);
	plateOn(b, lid.part(0.22f, 0.7f, 0.78f, 0.82f), 0.16f);
	b.use(white); // a deep white bumper, wrapped round
	b.block({ { { 13.8f, -6.4f, 2.6f }, { 14.7f, -5.0f, 2.6f }, { 14.7f, 5.0f, 2.6f }, { 13.8f, 6.4f, 2.6f }, { 11.0f, 6.6f, 2.6f }, { 11.0f, -6.6f, 2.6f } }, { { 14.0f, -6.5f, 4.3f }, { 14.9f, -5.1f, 4.3f }, { 14.9f, 5.1f, 4.3f }, { 14.0f, 6.5f, 4.3f }, { 11.0f, 6.7f, 4.3f }, { 11.0f, -6.7f, 4.3f } } });
	b.use(dark);
	b.box(14.72f, 14.86f, -5.0f, 5.0f, 3.35f, 3.6f);
	b.use(kUnder, true);
	b.box(14.7f, 15.0f, 2.4f, 3.6f, 2.8f, 3.3f, 0.06f);
	b.use(white, true); // edges of the wheel arches
	mudguard(b, 8.4f, 2.6f, 3.0f, 32.0f, 168.0f, 5.3f, 6.9f, 0.32f, 7);
	b.use(dark, true);
	mudguard(b, 8.4f, 2.6f, 2.85f, 10.0f, 170.0f, 3.0f, 5.6f, 0.2f, 7);
	// The cab.
	const Box4 low = { 1.3f, 10.0f, 5.5f, 4.9f, 1.3f, 10.0f, 5.6f, 10.0f }, high = { 1.3f, 10.0f, 5.6f, 9.95f, 1.6f, 8.0f, 5.0f, 14.2f };
	b.use(green);
	low.draw(b);
	high.draw(b);
	b.block({ rectAt(1.4f, 8.5f, -5.15f, 5.15f, 14.1f), rectAt(1.5f, 8.4f, -5.0f, 5.0f, 14.5f), rectAt(2.0f, 7.5f, -4.4f, 4.4f, 14.95f) });
	b.box(2.6f, 6.0f, -2.6f, 2.6f, 14.85f, 15.1f, 0.08f);
	b.use(kLamp); // lamps on the roof
	for (float y : { -3.6f, 3.6f })
		b.box(6.9f, 7.9f, y - 0.65f, y + 0.65f, 14.6f, 15.15f, 0.1f);
	b.use(pale);
	pane(b, high.front().part(0.05f, 0.1f, 0.95f, 0.92f), dark, 0.25f, 0.12f, { 0.10f, 0.075f, 0.065f, 0.08f });
	b.use(kUnder);
	for (float y : { -2.4f, 0.6f })
		b.rod({ 10.0f, y, 10.4f }, { 9.3f, y + 1.7f, 12.0f }, 0.09f, 4);
	b.use(pale);
	b.box(9.6f, 10.4f, -4.9f, 4.9f, 9.9f, 10.35f, 0.1f);
	b.use(green, true);
	plateOn(b, low.left().part(0.3f, 0.12f, 0.94f, 1.0f), 0.12f);
	pane(b, high.left().part(0.18f, 0.06f, 0.9f, 0.86f), green, 0.22f, 0.12f, { 0.10f, 0.075f, 0.065f, 0.08f });
	b.use(pale, true);
	b.plaque({ 2.8f, 5.68f, 9.1f }, kOnLeft, kUp, 1.1f, 0.35f, 0.2f, 0.05f);
	mirrors(b, { 8.6f, 5.4f, 12.1f }, 2.1f, 0.9f, 2.8f, kBlack);
	b.use(kChromed);
	stack(b, { 0.7f, 6.5f, 3.2f }, 9.8f, 15.6f, 0.4f, kChromed, { -0.1f, 0.0f, 1.0f });
	b.use(dark);
	b.box(0.4f, 1.0f, 5.0f, 6.5f, 5.0f, 5.5f);
	// The bed: a floor of worn planks in sides of pressed steel.
	b.use(kDeckWood);
	b.box(-17.8f, -0.3f, -7.0f, 7.0f, 5.2f, 5.7f);
	b.use(kOldPlank);
	row(b, { -2.18f, 0.0f, 0.0f }, 7, [&] { b.box(-2.55f, -2.4f, -6.9f, 6.9f, 5.66f, 5.74f); });
	b.use(green, true);
	b.box(-18.0f, -0.1f, 6.75f, 7.15f, 5.1f, 8.5f, 0.05f);
	row(b, { -3.4f, 0.0f, 0.0f }, 6, [&] { b.box(-0.8f, -0.2f, 7.1f, 7.4f, 5.2f, 8.3f, 0.08f); });
	b.use(green);
	for (float x : { -18.0f, -0.5f })
		b.box(x - 0.1f, x + 0.35f, -7.1f, 7.1f, 5.1f, 8.5f, 0.05f);
	row(b, { 0.0f, 3.3f, 0.0f }, 5, [&] { b.box(-18.3f, -18.05f, -6.9f, -6.4f, 5.2f, 8.3f, 0.06f); });
	b.use(white, true); // the rim, worn bright
	b.box(-18.2f, 0.1f, 6.65f, 7.4f, 8.35f, 8.85f, 0.1f);
	b.use(white);
	for (float x : { -17.95f, -0.2f })
		b.box(x - 0.3f, x + 0.3f, -7.3f, 7.3f, 8.33f, 8.82f, 0.1f);
	b.use(green, true); // lockers under it with a cross pressed in
	b.box(-7.4f, 0.0f, 4.6f, 6.9f, 1.8f, 5.1f, 0.12f);
	b.use(pale, true);
	const V3 k0 = { -0.5f, 6.95f, 2.2f }, k1 = { -6.9f, 6.95f, 4.7f }, k2 = { -0.5f, 6.95f, 4.7f }, k3 = { -6.9f, 6.95f, 2.2f };
	bar(b, k0, k1, 0.17f);
	bar(b, k2, k3, 0.17f);
	b.use(kRubber, true);
	b.box(-16.6f, -16.35f, 4.4f, 6.9f, 1.4f, 5.1f);
	b.use(kRed, true);
	b.plaque({ -18.3f, 5.6f, 4.7f }, kOnBack, kUp, 1.2f, 0.6f, 0.2f);

	b.on("RAILS", "HOUSECOLOR01");
	b.use(kTeam, true);
	for (float z : { 11.0f, 13.3f })
		b.box(-17.9f, -0.4f, 6.85f, 7.35f, z, z + 0.62f, 0.08f);
	row(b, { -5.2f, 0.0f, 0.0f }, 4, [&] { b.box(-1.7f, -1.1f, 6.8f, 7.4f, 8.6f, 13.9f, 0.08f); });
	b.on("DRUMS", "BOX04", "BOX04");
	b.use(paint(0.36f, 0.43f, 0.10f, 0.3f, 0.5f));
	b.stamps.clear();
	for (int i = 0; i < 4; ++i)
		for (int k = 0; k < 3; ++k)
			b.stamps.push_back({ b.part, { -2.6f - 4.25f * static_cast<float>(i), 4.3f * static_cast<float>(k - 1), 0.0f } });
	const std::vector<Stamp> drums = b.stamps;
	b.turned({ 0.0f, 0.0f, 5.75f }, { 0.0f, 0.0f, 12.6f }, { { 0.0f, 2.0f }, { 0.02f, 2.08f }, { 0.31f, 1.98f }, { 0.34f, 2.1f }, { 0.37f, 1.98f }, { 0.63f, 1.98f }, { 0.66f, 2.1f }, { 0.69f, 1.98f }, { 0.98f, 2.08f }, { 1.0f, 1.9f } }, 12);
	b.tint = kHazard;
	b.turned({ 0.0f, 0.0f, 8.6f }, { 0.0f, 0.0f, 10.0f }, { { 0.0f, 2.02f }, { 1.0f, 2.02f } }, 12, false);
	b.stamps = drums;
	b.tint = kUnder;
	b.turned({ 0.8f, 0.6f, 12.55f }, { 0.8f, 0.6f, 12.85f }, { { 0.0f, 0.42f }, { 1.0f, 0.4f } }, 7);

	wheels(b, { { "TIRE01", "TIRE01", 8.4f, 6.1f, 2.62f }, { "TIRE02", "TIRE02", 8.4f, -6.1f, 2.62f } }, [&] { roadWheel(b, 2.62f, 2.1f, 12, { 0.74f, 0.62f, 0.38f, 0.45f, 0.2f }, false, { 0.25f, 0.21f, 0.16f, 0.9f }); });
	wheels(b, { { "TIRE03", "TIRE03", -12.7f, 5.6f, 2.62f }, { "TIRE04", "TIRE04", -12.7f, -5.6f, 2.62f } }, [&] { roadWheel(b, 2.62f, 2.5f, 12, { 0.74f, 0.62f, 0.38f, 0.45f, 0.2f }, false, { 0.25f, 0.21f, 0.16f, 0.9f }); });
}

// A farmer's lorry with a screen that comes to a point and slatted sides. hens: painted in flames, a
// hen's head on its roof, cages in the bed; else bales of straw.
void slatTruck(Builder &b, bool hens)
{
	const float grow = hens ? 1.11f : 1.0f;
	const bool hit = b.wear != Whole;
	if (hens)
		b.fit = [=](V3 p) { return p * grow; };
	const Tint body = hens ? paint(0.44f, 0.135f, 0.12f, 0.12f, 0.35f) : paint(0.21f, 0.27f, 0.38f, 0.14f, 0.35f), top = hens ? paint(0.86f, 0.52f, 0.12f, 0.05f, 0.35f) : body, slat = { 0.60f, 0.555f, 0.42f, 0.9f, 0.0f, Wood }, post = { 0.31f, 0.255f, 0.165f, 0.9f, 0.0f, Wood };
	const char *joint = hens ? "CHASSIS" : "TRUCK LEFT HEMI";
	b.on("HULL", joint);
	b.use(kUnder, true);
	b.box(-14.0f, 13.6f, 1.6f, 2.5f, 2.6f, 4.0f, 0.08f);
	b.use(kUnder);
	for (float x : { 10.0f, -7.2f })
		b.rod({ x, -5.0f, 2.65f }, { x, 5.0f, 2.65f }, 0.42f, 6);
	b.turned({ -7.2f, 0.0f, 1.5f }, { -7.2f, 0.0f, 3.7f }, { { 0.0f, 0.5f }, { 0.3f, 1.05f }, { 0.7f, 1.05f }, { 1.0f, 0.5f } }, 8);
	// Bonnet and round wings.
	auto nose = [](float x, float w, float low, float high) { return bay(x, { { w, low }, { w, high - 1.5f }, { w * 0.86f, high - 0.5f }, { w * 0.5f, high - 0.1f }, { 0.0f, high } }); };
	b.use(hens ? top : body);
	b.skin({ nose(8.4f, 4.7f, 3.0f, 8.3f), nose(11.5f, 4.1f, 3.0f, 7.9f), nose(13.6f, 3.5f, 3.1f, 7.3f), nose(14.1f, 3.2f, 3.4f, 6.7f) }, true, true, 0.7f);
	if (hens) // the paint of the wings runs up the bonnet's sides
	{
		b.use(body, true);
		b.block({ { { 13.7f, 3.4f, 3.1f }, { 13.7f, 3.62f, 3.1f }, { 13.7f, 3.62f, 5.9f }, { 13.7f, 3.4f, 5.9f } }, { { 8.4f, 4.6f, 3.0f }, { 8.4f, 4.85f, 3.0f }, { 8.4f, 4.85f, 7.5f }, { 8.4f, 4.6f, 7.5f } } });
	}
	b.use(body, true);
	Line wing = { { 14.0f, 2.6f }, { 14.2f, 4.0f }, { 13.6f, 5.3f }, { 12.0f, 6.0f }, { 9.4f, 6.05f }, { 7.4f, 5.1f }, { 6.5f, 2.4f } }, arch;
	Builder::arc(arch, 10.0f, 2.65f, 2.85f, 4.0f, 176.0f, 8);
	wing.insert(wing.end(), arch.rbegin(), arch.rend());
	b.slab(wing, 3.2f, 6.7f, 0.3f);
	b.use(kAmber, true);
	b.plaque({ 13.2f, 6.55f, 4.6f }, kOnLeft, kUp, 0.9f, 0.4f, 0.12f);
	// Face: a broad grille with the lamps in its ends, a bumper.
	b.use(kChromed);
	b.plaque({ 13.95f, 0.0f, 4.7f }, kOnFront, kUp, 7.6f, 2.5f, 0.35f, 0.1f);
	b.use(kGrille);
	b.plaque({ 14.28f, 0.0f, 4.7f }, kOnFront, kUp, 6.9f, 1.9f, 0.04f);
	b.use(kChromed);
	row(b, { 0.0f, 0.0f, 0.62f }, 3, [&] { b.box(14.28f, 14.48f, -3.4f, 3.4f, 3.98f, 4.2f); });
	roundLamps(b, 13.9f, 5.05f, 4.55f, 0.72f);
	b.use(kBlack);
	b.beam({ { -6.5f, 1.9f }, { 6.5f, 1.9f }, { 6.5f, 3.0f }, { -6.5f, 3.0f } }, 14.0f, 14.6f, 0.12f);
	b.use(kWhite);
	b.plaque({ 14.6f, 0.0f, 2.45f }, kOnFront, kUp, 1.7f, 0.7f, 0.04f);
	// The cab, its screen in two halves that meet at a point.
	const Box4 low = { 3.2f, 8.7f, 5.4f, 2.4f, 3.2f, 8.7f, 5.5f, 8.0f };
	b.use(body);
	low.draw(b);
	b.use(hens ? top : body);
	const Ring foot = { { 3.2f, -5.45f, 7.95f }, { 8.4f, -5.35f, 7.95f }, { 9.5f, 0.0f, 7.95f }, { 8.4f, 5.35f, 7.95f }, { 3.2f, 5.45f, 7.95f } }, head = { { 3.5f, -4.75f, 11.0f }, { 6.5f, -4.65f, 11.0f }, { 7.3f, 0.0f, 11.0f }, { 6.5f, 4.65f, 11.0f }, { 3.5f, 4.75f, 11.0f } };
	auto grown = [](const Ring &r, float by, float z) { Ring o; for (V3 p : r) o.push_back({ p.x + (p.x > 5.0f ? by : -by), p.y + (p.y > 1.0f ? by : p.y < -1.0f ? -by : 0.0f), z }); return o; };
	b.block({ foot, head });
	b.block({ grown(head, 0.3f, 10.95f), grown(head, 0.25f, 11.25f), grown(head, -0.6f, 11.65f) });
	const Quad left = { foot[2], foot[3], head[3], head[2] }, right = { foot[1], foot[2], head[2], head[1] }, door = { foot[3], foot[4], head[4], head[3] };
	const Tint pale = { 0.34f, 0.36f, 0.35f, 0.08f };
	b.use(kChromed);
	pane(b, left.part(0.03f, 0.1f, 0.94f, 0.94f), kDullTin, 0.18f, 0.1f, hens ? kDarkGlass : pale);
	pane(b, right.part(0.06f, 0.1f, 0.97f, 0.94f), kDullTin, 0.18f, 0.1f, hens ? kDarkGlass : pale);
	const Quad behind = { foot[4], foot[0], head[0], head[4] };
	pane(b, behind.part(0.2f, 0.2f, 0.8f, 0.8f), kBlack);
	b.use(body, true);
	plateOn(b, low.left().part(0.2f, 0.05f, 0.94f, 1.0f), 0.1f);
	pane(b, door.part(0.1f, 0.06f, 0.9f, 0.9f), kDullTin, 0.16f, 0.1f);
	b.use(kChromed, true);
	b.plaque({ 4.3f, 5.58f, 7.0f }, kOnLeft, kUp, 0.8f, 0.24f, 0.2f);
	b.use(kAmber); // lamps along the roof
	for (float y : { -3.6f, -1.2f, 1.2f, 3.6f })
		b.box(6.3f - 0.17f * std::fabs(y), 6.95f - 0.17f * std::fabs(y), y - 0.3f, y + 0.3f, 11.3f, 11.75f, 0.08f);
	b.use(kUnder, true);
	mirrors(b, { 7.9f, 5.3f, 9.2f }, 1.2f, 0.9f, 2.2f, kPlain);
	for (float s : { 1.0f, -1.0f }) // what is painted on the doors
	{
		const V3 right2 = s > 0.0f ? kOnLeft : kFore, at = { 5.7f, s * 5.6f, 4.9f };
		Line disc, hen;
		if (hens)
		{
			b.use({ 0.86f, 0.84f, 0.78f, 0.6f });
			b.plaque(at, right2, kUp, 3.5f, 4.2f, 0.04f);
			hen = { { -1.2f, 0.3f }, { -0.7f, -0.5f }, { 0.3f, -0.8f }, { 1.0f, -0.1f }, { 1.5f, 1.1f }, { 0.7f, 0.6f }, { 0.0f, 0.5f }, { -0.4f, 1.3f }, { -0.8f, 1.7f }, { -1.3f, 1.4f } };
			b.use(paint(0.72f, 0.30f, 0.10f));
			b.plaque(at + kLeft * (s * 0.05f), right2, kUp, hen, 0.05f);
			b.use(kRed);
			b.plaque(at + kLeft * (s * 0.05f) - right2 * 0.85f + kUp * 1.85f, right2, kUp, 0.6f, 0.35f, 0.06f);
			b.use({ 0.95f, 0.78f, 0.10f, 0.6f });
			b.stencil(at + kLeft * (s * 0.06f) - kUp * 1.45f, right2, kUp, 0.95f, "5550");
		}
		else
		{
			Builder::arc(disc, 0.0f, 0.0f, 1.35f, 0.0f, 330.0f, 11);
			b.use({ 0.36f, 0.47f, 0.60f, 0.5f });
			b.plaque(at, right2, kUp, disc, 0.04f);
			b.use({ 0.72f, 0.62f, 0.30f, 0.6f }); // an ear of corn
			b.plaque(at + kLeft * (s * 0.04f), right2, kUp, 0.18f, 2.0f, 0.04f);
			row(b, { 0.0f, 0.0f, 0.42f }, 4, [&] {
				for (float k : { -1.0f, 1.0f })
					b.plaque(at + kLeft * (s * 0.04f) + right2 * (k * 0.34f) - kUp * 0.45f, right2 + kUp * (0.9f * k), kUp - right2 * (0.9f * k), 0.62f, 0.24f, 0.04f);
			});
		}
	}
	// The bed: a dark box, slats on posts round it.
	b.use(paint(0.17f, 0.16f, 0.15f, 0.35f, 0.8f));
	b.box(-14.4f, 3.0f, -5.4f, 5.4f, 2.3f, 4.9f, 0.1f);
	b.use(kUnder, true);
	mudguard(b, -7.2f, 2.65f, 2.85f, 15.0f, 165.0f, 5.0f, 6.9f, 0.18f, 6);
	b.use(post, true);
	row(b, { -2.42f, 0.0f, 0.0f }, 8, [&] { b.box(2.2f, 2.8f, 5.25f, 5.55f, 4.7f, 10.0f, 0.05f); });
	b.use(post);
	row(b, { 0.0f, 2.1f, 0.0f }, 6, [&] { b.box(-14.6f, -14.3f, -5.55f, -4.95f, 4.7f, 10.0f, 0.05f); });
	for (int i = 0; i < 3; ++i)
	{
		const float z = 4.9f + 2.35f * static_cast<float>(i);
		b.hidden = hit && i == 1;
		b.use(slat, true);
		b.box(-14.7f, 3.0f, 5.5f, 5.8f, z, z + 0.72f, 0.05f);
		b.hidden = false;
		b.use(slat);
		b.box(-14.9f, -14.6f, -5.8f, 5.8f, z, z + 0.72f, 0.05f);
		b.box(2.9f, 3.15f, -5.6f, 5.6f, z, z + 0.72f, 0.05f);
	}
	b.use({ 0.14f, 0.12f, 0.09f, 0.9f });
	b.box(-14.3f, 2.8f, -5.2f, 5.2f, 4.8f, hens ? 5.4f : 8.8f);
	b.use(kRed, true);
	b.plaque({ -14.6f, 4.4f, 3.2f }, kOnBack, kUp, 1.0f, 0.6f, 0.15f);
	if (hens)
	{
		// Cages three high; the hens of the uppermost show through the bars.
		b.use({ 0.60f, 0.47f, 0.27f, 1.0f, 0.0f, Cloth, 0.46f, 0.34f, 0.18f, 0.06f });
		for (float z : { 7.6f, 9.9f })
			b.box(-14.2f, 2.7f, -5.1f, 5.1f, z, z + 0.2f);
		const Tint white = { 0.97f, 0.95f, 0.90f, 0.95f, 0.0f, Cloth, 0.86f, 0.82f, 0.74f, 0.2f }, brown = { 0.47f, 0.31f, 0.20f, 0.95f, 0.0f, Cloth, 0.34f, 0.22f, 0.15f, 0.25f };
		for (int kind = 0; kind < 3; ++kind)
		{
			b.use(kind == 2 ? brown : white);
			b.stamps.clear();
			for (int layer = 0; layer < 2; ++layer)
				for (int i = 0; i < 8; ++i)
					for (int k = 0; k < 5; ++k)
						if ((i * 3 + k * 5 + layer) % 7 % 3 == kind && (layer == 1 || k == 0 || k == 4 || i == 7))
							b.stamps.push_back({ b.part, { -13.2f + 2.12f * static_cast<float>(i), -4.1f + 2.05f * static_cast<float>(k), layer ? 10.1f : 7.8f }, ((i + k) & 1) != 0 });
			const float turn = 0.25f * static_cast<float>(kind - 1);
			b.skin({ Builder::oval(-1.05f, turn, 1.3f, 0.25f, 0.4f, 0.25f, 2.0f, 6), Builder::oval(-0.45f, turn * 0.5f, 0.9f, 0.88f, 0.75f, 0.8f, 2.0f, 6), Builder::oval(0.45f, -turn * 0.5f, 0.9f, 0.8f, 0.7f, 0.8f, 2.0f, 6), Builder::oval(0.95f, -turn, 1.45f, 0.32f, 0.5f, 0.5f, 2.0f, 6) });
			b.tint = kRed;
			b.box(0.65f, 1.1f, -turn - 0.12f, -turn + 0.12f, 1.75f, 2.15f);
		}
		b.loose = true; // (bars so thin throw no shade)
		b.use(kUnder);
		row(b, { 2.12f, 0.0f, 0.0f }, 9, [&] { b.box(-14.35f, -14.17f, -5.2f, 5.2f, 12.05f, 12.2f); });
		row(b, { 0.0f, 2.05f, 0.0f }, 6, [&] { b.box(-14.3f, 2.8f, -5.2f, -5.02f, 12.07f, 12.23f); });
		b.use(kUnder, true);
		row(b, { 2.12f, 0.0f, 0.0f }, 9, [&] { b.box(-14.35f, -14.17f, 5.05f, 5.2f, 7.8f, 12.2f); });
		b.loose = false;
		// The head on the roof: a big hen of tin.
		const Tint tin = paint(1.0f, 0.93f, 0.78f, 0.04f, 0.5f);
		b.use(tin);
		b.skin({ rectAt(3.6f, 6.6f, -1.5f, 1.5f, 11.4f), rectAt(3.9f, 6.2f, -1.1f, 1.1f, 12.3f), rectAt(4.0f, 6.0f, -0.8f, 0.8f, 13.0f), rectAt(3.8f, 6.7f, -1.0f, 1.0f, 13.6f), rectAt(4.0f, 6.6f, -0.95f, 0.95f, 14.5f), rectAt(4.5f, 6.1f, -0.45f, 0.45f, 14.95f) }, true, true, 1.2f);
		b.use({ 0.93f, 0.62f, 0.10f, 0.45f });
		b.block({ { { 6.5f, -0.6f, 13.6f }, { 6.5f, 0.6f, 13.6f }, { 6.5f, 0.45f, 14.3f }, { 6.5f, -0.45f, 14.3f } }, { { 8.0f, -0.05f, 13.45f }, { 8.0f, 0.05f, 13.45f }, { 8.0f, 0.05f, 13.6f }, { 8.0f, -0.05f, 13.6f } } });
		b.use(paint(0.70f, 0.12f, 0.06f, 0.0f, 0.4f));
		b.slab({ { 6.3f, 14.5f }, { 6.4f, 15.2f }, { 5.9f, 14.95f }, { 5.6f, 15.4f }, { 5.2f, 15.0f }, { 4.7f, 15.3f }, { 4.5f, 14.7f }, { 4.0f, 14.6f }, { 4.2f, 14.1f } }, -0.22f, 0.22f);
		b.box(6.3f, 6.7f, -0.3f, 0.3f, 12.7f, 13.55f, 0.1f);
		b.use(kBlack, true);
		b.plaque({ 5.9f, 0.95f, 14.1f }, kOnLeft, kUp, 0.4f, 0.4f, 0.08f);
	}
	else
	{
		// Bales in two layers, bound with twine, straw hanging out of the slats.
		for (int kind = 0; kind < 3; ++kind)
		{
			const float k = static_cast<float>(kind);
			b.use({ 0.74f + 0.04f * k, 0.56f + 0.045f * k, 0.31f + 0.03f * k, 1.0f, 0.0f, Cloth, 0.63f + 0.04f * k, 0.46f + 0.04f * k, 0.235f + 0.03f * k, 0.09f });
			b.stamps.clear();
			for (int i = 0; i < 4; ++i)
				for (int j = 0; j < 4; ++j)
					if ((i * 2 + j) % 3 == kind)
						b.stamps.push_back({ b.part, { -12.1f + 4.25f * static_cast<float>(i), -3.85f + 2.57f * static_cast<float>(j), 0.0f } });
			b.block({ rectAt(-2.05f, 2.05f, -1.22f, 1.22f, 8.4f), rectAt(-2.1f, 2.1f, -1.26f, 1.26f, 9.4f), rectAt(-2.0f, 2.02f, -1.2f, 1.18f, 11.0f + 0.12f * k), rectAt(-1.8f, 1.85f, -0.95f, 0.95f, 11.3f + 0.12f * k) });
			b.tint = { 0.34f, 0.22f, 0.10f, 0.9f };
			for (float x : { -0.95f, 0.95f })
				b.box(x - 0.07f, x + 0.07f, -1.1f, 1.1f, 11.1f + 0.12f * k, 11.4f + 0.12f * k);
		}
		b.use({ 0.72f, 0.54f, 0.29f, 1.0f, 0.0f, Cloth, 0.61f, 0.445f, 0.225f, 0.09f }, true);
		row(b, { -2.42f, 0.0f, 0.0f }, 7, [&] { b.box(0.05f, 2.05f, 5.0f, 5.35f, 5.8f, 8.9f, 0.1f); });
	}
	b.on("WHEELS", joint);
	b.stamps.clear();
	for (float x : { 10.0f, -7.2f })
		for (float s : { 1.0f, -1.0f })
			b.stamps.push_back({ b.part, { x, s * 5.65f, 2.65f }, s < 0.0f });
	roadWheel(b, 2.55f, 1.9f, 10, hens ? Tint{ 0.86f, 0.36f, 0.10f, 0.5f } : Tint{ 0.66f, 0.64f, 0.58f, 0.4f, 0.4f });
	b.fit = nullptr;
}

// ---- farm machines ------------------------------------------------------------------------------

void tractor(Builder &b)
{
	const Tint blue = paint(0.19f, 0.41f, 0.76f, 0.12f, 0.35f), bright = paint(0.36f, 0.59f, 0.88f, 0.08f, 0.35f), grey = paint(0.52f, 0.49f, 0.495f, 0.25f, 0.6f), white = paint(0.80f, 0.78f, 0.80f, 0.12f, 0.45f);
	b.on("HULL", "DEFAULT01");
	// Engine and gearbox, open at the sides.
	b.use(kUnder);
	b.box(-7.0f, 7.6f, -1.05f, 1.05f, 2.7f, 5.6f, 0.2f);
	b.box(1.0f, 6.0f, -1.45f, 1.45f, 3.7f, 6.0f, 0.2f);
	b.use(kIron, true);
	row(b, { 1.05f, 0.0f, 0.0f }, 5, [&] { b.box(1.0f, 1.7f, 1.4f, 1.75f, 4.6f, 5.9f, 0.08f); });
	b.use(kDullTin, true);
	b.rod({ 1.2f, 1.75f, 4.1f }, { 6.2f, 1.6f, 4.1f }, 0.16f, 5);
	b.use(kRed, true);
	b.turned({ 2.2f, 1.7f, 3.3f }, { 2.2f, 1.7f, 4.3f }, { { 0.0f, 0.36f }, { 1.0f, 0.36f } }, 8);
	b.use(blue, true); // its frame
	b.box(-1.0f, 8.6f, 1.05f, 1.75f, 2.5f, 3.3f, 0.1f);
	// Bonnet: narrow at the nose.
	b.use(blue);
	b.block({ bay(0.4f, { { 2.3f, 5.8f }, { 2.4f, 7.7f }, { 1.8f, 8.6f }, { 0.6f, 8.8f } }), bay(8.2f, { { 1.45f, 5.6f }, { 1.5f, 6.7f }, { 1.15f, 7.45f }, { 0.4f, 7.6f } }) });
	b.block({ bay(6.4f, { { 1.6f, 3.2f }, { 1.65f, 6.0f } }), bay(8.3f, { { 1.45f, 3.2f }, { 1.5f, 6.3f } }) });
	b.use(bright);
	b.block({ bay(0.8f, { { 1.1f, 8.6f }, { 0.9f, 8.95f } }), bay(3.2f, { { 0.9f, 8.3f }, { 0.75f, 8.55f } }) });
	b.block({ bay(5.6f, { { 0.8f, 7.95f }, { 0.6f, 8.2f } }), bay(8.1f, { { 0.55f, 7.5f }, { 0.4f, 7.75f } }) });
	b.use(kGrille);
	b.block({ bay(3.6f, { { 1.15f, 8.3f }, { 1.0f, 8.42f } }), bay(5.3f, { { 1.0f, 8.0f }, { 0.9f, 8.12f } }) });
	b.use(bright, true); // a line along its side
	b.block({ { { 0.5f, 2.3f, 6.6f }, { 0.5f, 2.46f, 6.6f }, { 0.5f, 2.46f, 7.0f }, { 0.5f, 2.3f, 7.0f } }, { { 8.1f, 1.4f, 6.0f }, { 8.1f, 1.56f, 6.0f }, { 8.1f, 1.56f, 6.3f }, { 8.1f, 1.4f, 6.3f } } });
	b.use(white); // the face
	b.plaque({ 8.25f, 0.0f, 5.2f }, kOnFront, kUp, 2.7f, 4.0f, 0.3f, 0.12f);
	b.use(kGrille);
	b.plaque({ 8.52f, 0.0f, 5.1f }, kOnFront, kUp, 2.0f, 3.2f, 0.04f);
	b.use(kDullTin);
	row(b, { 0.0f, 0.4f, 0.0f }, 5, [&] { b.box(8.5f, 8.66f, -0.9f, -0.74f, 3.6f, 6.6f); });
	b.use(kLamp, true);
	b.plaque({ 8.52f, 0.62f, 6.75f }, kOnFront, kUp, 0.6f, 0.5f, 0.14f, 0.05f);
	b.use(kUnder); // weights at the nose, the front axle
	b.box(8.4f, 9.1f, -1.3f, 1.3f, 2.4f, 3.4f, 0.1f);
	b.block({ { { 7.0f, -2.8f, 1.6f }, { 8.0f, -2.8f, 1.6f }, { 8.0f, -2.8f, 2.3f }, { 7.0f, -2.8f, 2.3f } }, { { 7.0f, 0.0f, 2.2f }, { 8.0f, 0.0f, 2.2f }, { 8.0f, 0.0f, 3.0f }, { 7.0f, 0.0f, 3.0f } }, { { 7.0f, 2.8f, 1.6f }, { 8.0f, 2.8f, 1.6f }, { 8.0f, 2.8f, 2.3f }, { 7.0f, 2.8f, 2.3f } } });
	b.rod({ -5.4f, -3.4f, 3.7f }, { -5.4f, 3.4f, 3.7f }, 0.75f, 8);
	b.use(kUnder);
	stack(b, { 2.4f, -1.5f, 8.0f }, 10.2f, 12.4f, 0.22f, kIron);
	// The cab: glass all round on a plinth, a roof with a white panel.
	const Box4 low = { -8.2f, 0.4f, 2.45f, 4.6f, -8.3f, 0.3f, 2.55f, 8.2f }, high = { -8.3f, 0.3f, 2.55f, 8.15f, -7.4f, -1.2f, 2.1f, 12.4f };
	b.use(grey);
	low.draw(b);
	b.use(grey);
	high.draw(b);
	const Tint glass = { 0.27f, 0.31f, 0.36f, 0.06f };
	pane(b, high.front().part(0.07f, 0.03f, 0.93f, 0.95f), kBlack, 0.14f, 0.08f, glass);
	pane(b, high.back().part(0.08f, 0.05f, 0.92f, 0.95f), kBlack, 0.14f, 0.08f, glass);
	b.use(grey, true);
	pane(b, high.left().part(0.05f, 0.03f, 0.6f, 0.95f), kBlack, 0.14f, 0.08f, glass);
	pane(b, high.left().part(0.64f, 0.03f, 0.95f, 0.95f), kBlack, 0.14f, 0.08f, glass);
	b.use(grey);
	b.block({ rectAt(-7.9f, -0.6f, -2.4f, 2.4f, 12.3f), rectAt(-7.8f, -0.5f, -2.35f, 2.35f, 12.7f), rectAt(-7.0f, -1.3f, -1.8f, 1.8f, 13.1f) });
	b.use(white);
	b.box(-5.6f, -2.9f, -0.75f, 0.75f, 13.0f, 13.25f, 0.1f);
	b.use(kLamp, true);
	b.box(-0.7f, -0.3f, 1.3f, 2.1f, 12.35f, 12.75f, 0.06f);
	b.use(kAmber);
	b.turned({ -7.0f, 1.4f, 12.9f }, { -7.0f, 1.4f, 13.7f }, { { 0.0f, 0.32f }, { 0.8f, 0.3f }, { 1.0f, 0.12f } }, 8);
	// Mudguards, steps, the hitch behind.
	b.use(blue, true);
	mudguard(b, -5.4f, 3.7f, 3.95f, 12.0f, 150.0f, 2.4f, 5.6f, 0.22f, 9);
	b.use(kUnder, true);
	b.box(-0.6f, 0.9f, 2.4f, 3.7f, 3.0f, 3.25f, 0.05f);
	b.box(-0.5f, 0.8f, 2.4f, 3.6f, 4.5f, 4.75f, 0.05f);
	b.use(kIron, true);
	b.rod({ -7.6f, 1.2f, 4.0f }, { -9.4f, 1.6f, 2.6f }, 0.22f, 5);
	b.rod({ -7.6f, 0.8f, 6.6f }, { -9.2f, 1.6f, 2.8f }, 0.16f, 5);
	b.use(kRed, true);
	b.plaque({ -7.9f, 4.4f, 6.9f }, kOnBack, { -0.5f, 0.0f, 1.0f }, 0.9f, 0.5f, 0.15f);
	b.use(kUnder, true);
	mirrors(b, { 0.0f, 2.5f, 10.4f }, 1.3f, 0.7f, 1.3f, kBlack);

	const Tint rim = { 0.84f, 0.80f, 0.80f, 0.45f, 0.1f };
	wheels(b, { { "TIRE01", "TIRE01", 7.5f, 3.4f, 1.9f }, { "TIRE02", "TIRE02", 7.5f, -3.4f, 1.9f } }, [&] { roadWheel(b, 1.9f, 1.7f, 10, rim, false, kMudRubber); });
	wheels(b, { { "TIRE03", "TIRE03", -5.4f, 4.85f, 3.75f }, { "TIRE04", "TIRE04", -5.4f, -4.85f, 3.75f } }, [&] { roadWheel(b, 3.75f, 3.4f, 13, rim, false, kMudRubber); });
}

// An old combine: the cab up in front, a header with its reel, the grain pipe swung back.
void combine(Builder &b)
{
	const Tint teal = paint(0.225f, 0.325f, 0.33f, 0.3f, 0.6f), pale = paint(0.60f, 0.63f, 0.61f, 0.25f, 0.55f), dark = paint(0.115f, 0.16f, 0.165f, 0.3f, 0.7f), rusty = paint(0.40f, 0.30f, 0.22f, 0.7f, 0.8f);
	b.on("HULL", "CHASSIS");
	// The throat, and the header it feeds from.
	b.use(teal);
	b.block({ { { 14.6f, -1.8f, 1.2f }, { 14.6f, 1.8f, 1.2f }, { 14.6f, 1.8f, 3.6f }, { 14.6f, -1.8f, 3.6f } }, { { 8.4f, -1.6f, 4.0f }, { 8.4f, 1.6f, 4.0f }, { 8.4f, 1.6f, 6.9f }, { 8.4f, -1.6f, 6.9f } } });
	b.use(teal);
	bent(b, { { 17.6f, 0.55f }, { 15.0f, 0.4f }, { 13.9f, 1.4f }, { 13.8f, 4.2f }, { 14.3f, 4.8f } }, 0.22f, -4.3f, 4.3f);
	b.use(teal, true);
	b.slab({ { 18.0f, 0.4f }, { 17.0f, 1.8f }, { 14.6f, 4.9f }, { 13.6f, 4.7f }, { 13.6f, 1.0f }, { 14.8f, 0.3f } }, 4.15f, 4.5f, 0.05f);
	b.use(rusty); // the screw that draws the corn to the middle
	Line screw;
	for (int i = 0; i < 9; ++i)
	{
		const float t = static_cast<float>(i) / 9.0f;
		screw.push_back({ t, 0.35f });
		screw.push_back({ t + 0.045f, 0.85f });
		screw.push_back({ t + 0.05f, 0.35f });
	}
	screw.push_back({ 1.0f, 0.35f });
	b.turned({ 15.0f, -4.1f, 1.6f }, { 15.0f, 4.1f, 1.6f }, screw, 8, false);
	b.use(kGold); // the reel: six bats with tines
	b.rod({ 16.0f, -4.2f, 3.7f }, { 16.0f, 4.2f, 3.7f }, 0.18f, 6);
	for (int i = 0; i < 6; ++i)
	{
		const float a = 1.0471976f * static_cast<float>(i) + 0.3f;
		const V3 r = { 1.7f * std::cos(a), 0.0f, 1.7f * std::sin(a) }, o = { 16.0f, 0.0f, 3.7f };
		b.use(kDullTin);
		b.box(o.x + r.x - 0.1f, o.x + r.x + 0.1f, -4.1f, 4.1f, o.z + r.z - 0.16f, o.z + r.z + 0.16f);
		b.stamps = { { b.part, { 0.0f, -3.9f, 0.0f } }, { b.part, { 0.0f, 0.0f, 0.0f } }, { b.part, { 0.0f, 3.9f, 0.0f } } };
		bar(b, o, o + r, 0.1f);
	}
	b.use(rusty); // fingers under it
	row(b, { 0.0f, 0.86f, 0.0f }, 10, [&] { b.block({ { { 17.4f, -3.97f, 0.45f }, { 17.4f, -3.77f, 0.45f }, { 17.4f, -3.87f, 0.75f } }, { { 18.4f, -3.9f, 0.4f }, { 18.4f, -3.84f, 0.4f }, { 18.4f, -3.87f, 0.5f } } }); });
	// The cab: a glass front that leans out.
	const Box4 cab = { 5.6f, 11.7f, 3.35f, 6.6f, 5.6f, 12.7f, 3.5f, 13.4f };
	b.use(teal);
	cab.draw(b);
	b.use(pale);
	b.block({ rectAt(5.4f, 13.1f, -3.7f, 3.7f, 13.3f), rectAt(5.5f, 13.0f, -3.6f, 3.6f, 13.9f), rectAt(6.2f, 11.8f, -2.8f, 2.8f, 14.4f) });
	const Tint glass = { 0.26f, 0.31f, 0.33f, 0.07f };
	b.use(pale);
	pane(b, cab.front().part(0.04f, 0.04f, 0.49f, 0.97f), pale, 0.22f, 0.1f, glass);
	pane(b, cab.front().part(0.51f, 0.04f, 0.96f, 0.97f), pale, 0.22f, 0.1f, glass);
	b.use(pale, true);
	pane(b, cab.left().part(0.05f, 0.04f, 0.8f, 0.97f), pale, 0.22f, 0.1f, glass);
	b.use(kLamp);
	row(b, { 0.0f, 1.7f, 0.0f }, 4, [&] { b.box(12.9f, 13.2f, -3.0f, -2.1f, 13.4f, 13.85f, 0.06f); });
	b.use(kUnder, true);
	mirrors(b, { 12.0f, 3.4f, 11.4f }, 0.75f, 0.6f, 1.6f, kBlack);
	b.use(kDullTin); // steps up to the door, and a rail
	ladder(b, { 6.6f, 4.2f, 1.8f }, { 6.6f, 3.9f, 6.8f }, kAft, 1.6f);
	// The body: the thresher below, the grain tank above, a hood behind.
	b.use(teal);
	b.slab({ { 5.8f, 6.5f }, { 5.8f, 7.0f }, { -11.0f, 7.0f }, { -11.0f, 1.5f }, { -1.0f, 1.5f } }, -4.2f, 4.2f, 0.12f);
	b.block({ rectAt(-2.6f, 5.8f, -4.2f, 4.2f, 6.9f), rectAt(-2.4f, 5.8f, -4.0f, 4.0f, 10.3f) });
	b.use(pale, true); // edges that shine
	b.box(-11.1f, 5.9f, 4.1f, 4.35f, 6.75f, 7.1f, 0.05f);
	b.use(pale);
	b.block({ rectAt(-2.5f, 5.8f, -4.1f, 4.1f, 10.2f), rectAt(-2.4f, 5.7f, -3.9f, 3.9f, 10.5f) });
	b.use(teal);
	b.block({ rectAt(-2.0f, 5.7f, -2.2f, 2.2f, 10.4f), rectAt(-1.8f, 5.7f, -2.1f, 2.1f, 14.0f), rectAt(-1.4f, 5.7f, -1.4f, 1.4f, 14.7f) });
	b.use(pale);
	b.block({ rectAt(-1.7f, 5.6f, -1.8f, 1.8f, 14.25f), rectAt(-1.4f, 5.4f, -1.3f, 1.3f, 14.8f) });
	b.use(kGrille, true);
	b.louvre({ 1.6f, 2.15f, 12.4f }, kOnLeft, kUp, 3.6f, 1.8f, 4, 0.2f);
	b.use(pale);
	b.block({ bay(-2.6f, { { 3.4f, 6.9f }, { 3.4f, 8.6f }, { 2.4f, 10.0f } }), bay(-10.0f, { { 3.1f, 6.9f }, { 3.1f, 8.2f }, { 2.0f, 9.5f } }), bay(-10.9f, { { 3.0f, 6.9f }, { 3.0f, 7.2f }, { 2.6f, 7.4f } }) });
	b.use(teal, true); // panels, belts and pulleys on its flank
	b.plaque({ -6.6f, 4.2f, 4.4f }, kOnLeft, kUp, 7.0f, 3.6f, 0.2f, 0.08f);
	b.plaque({ -0.2f, 4.2f, 4.9f }, kOnLeft, kUp, 3.6f, 2.4f, 0.2f, 0.08f);
	b.use(rusty, true);
	b.turned({ 1.5f, 4.1f, 5.6f }, { 1.5f, 4.6f, 5.6f }, { { 0.0f, 0.9f }, { 0.5f, 0.8f }, { 1.0f, 0.9f }, { 1.0f, 0.6f }, { 0.7f, 0.0f } }, 12);
	b.turned({ -2.2f, 4.2f, 3.0f }, { -2.2f, 4.6f, 3.0f }, { { 0.0f, 0.55f }, { 0.5f, 0.5f }, { 1.0f, 0.55f }, { 1.0f, 0.0f } }, 10);
	b.use(kRubber, true);
	bar(b, { 1.0f, 4.45f, 6.35f }, { -2.6f, 4.45f, 3.4f }, 0.12f);
	bar(b, { 2.0f, 4.45f, 4.9f }, { -1.9f, 4.45f, 2.6f }, 0.12f);
	for (float s : { 1.0f, -1.0f }) // two round signs
		for (float x : { 3.0f, 1.1f })
		{
			Line disc;
			Builder::arc(disc, 0.0f, 0.0f, 0.82f, 0.0f, 330.0f, 11);
			b.use(x > 2.0f ? kWhite : kRed);
			b.plaque({ x, s * 4.1f, 8.8f }, s > 0.0f ? kOnLeft : kFore, kUp, disc, 0.1f);
			b.use(x > 2.0f ? kRed : kWhite);
			b.plaque({ x, s * 4.2f, 8.8f }, s > 0.0f ? kOnLeft : kFore, V3{ 0.0f, 0.0f, 1.0f }, 1.1f, 0.3f, 0.04f);
		}
	b.use(dark); // straw falls out here
	b.plaque({ -11.0f, 0.0f, 3.6f }, kOnBack, kUp, 6.0f, 2.6f, 0.1f);
	b.use(kRed, true);
	b.plaque({ -11.0f, 3.6f, 6.0f }, kOnBack, kUp, 0.7f, 0.7f, 0.15f);
	// The grain pipe.
	b.use(teal);
	b.turned({ -0.2f, 3.0f, 10.4f }, { -0.2f, 3.0f, 12.9f }, { { 0.0f, 0.95f }, { 1.0f, 0.95f } }, 10);
	b.turned({ 0.4f, 3.0f, 11.9f }, { -17.6f, 3.0f, 13.8f }, { { 0.0f, 0.8f }, { 0.28f, 0.8f }, { 0.28f, 0.9f }, { 0.3f, 0.9f }, { 0.3f, 0.76f }, { 0.66f, 0.76f }, { 0.66f, 0.86f }, { 0.68f, 0.86f }, { 0.68f, 0.74f }, { 1.0f, 0.74f } }, 10);
	b.block({ { { -18.1f, 2.2f, 14.4f }, { -16.8f, 2.2f, 14.4f }, { -16.8f, 3.8f, 14.4f }, { -18.1f, 3.8f, 14.4f } }, { { -18.1f, 2.3f, 12.0f }, { -17.0f, 2.3f, 12.0f }, { -17.0f, 3.7f, 12.0f }, { -18.1f, 3.7f, 12.0f } } });
	b.use(kIron);
	b.rod({ -8.0f, 3.0f, 9.4f }, { -8.0f, 3.0f, 12.0f }, 0.2f, 5); // a rest for it
	stack(b, { 4.6f, -3.0f, 10.4f }, 12.8f, 15.0f, 0.24f, kIron);
	b.use(kUnder);
	b.rod({ 8.0f, -3.4f, 3.3f }, { 8.0f, 3.4f, 3.3f }, 0.8f, 8);
	b.rod({ -8.2f, -3.2f, 1.75f }, { -8.2f, 3.2f, 1.75f }, 0.4f, 6);
	b.use(kUnder, true);
	b.box(6.6f, 9.2f, 1.6f, 2.4f, 2.8f, 6.8f, 0.1f);

	const Tint rim = { 0.58f, 0.60f, 0.20f, 0.6f };
	b.on("WHEELS", "CHASSIS");
	b.stamps = { { b.part, { 8.0f, 3.45f, 3.3f } }, { b.part, { 8.0f, -3.45f, 3.3f }, true } };
	roadWheel(b, 3.3f, 2.1f, 13, rim, false, { 0.17f, 0.145f, 0.12f, 0.95f });
	b.stamps = { { b.part, { -8.2f, 3.5f, 1.75f } }, { b.part, { -8.2f, -3.5f, 1.75f }, true } };
	roadWheel(b, 1.75f, 1.5f, 10, rim, false, { 0.17f, 0.145f, 0.12f, 0.95f });
}

// ---- diggers and forklifts ----------------------------------------------------------------------

// A bucket seen from the side: a bent sheet between two cheeks, teeth along its lip.
void scoop(Builder &b, const Line &sheet, float half, int teeth, V3 bite, Tint skin, Tint steel)
{
	b.use(skin);
	bent(b, sheet, 0.3f, -half + 0.1f, half - 0.1f);
	b.use(skin, true);
	b.slab(sheet, half - 0.35f, half);
	b.use(steel);
	const V3 lip = { sheet[0].x, 0.0f, sheet[0].y };
	row(b, { 0.0f, (half * 2.0f - 0.7f) / static_cast<float>(teeth - 1), 0.0f }, teeth, [&] {
		const float y = -half + 0.35f;
		const V3 u = unit(cross(bite, kLeft)) * 0.16f;
		auto at = [&](V3 p, float w, float t) { return Ring{ p + kLeft * (y - w) - u * t, p + kLeft * (y + w) - u * t, p + kLeft * (y + w) + u * t, p + kLeft * (y - w) + u * t }; };
		b.block({ at(lip - bite * 0.5f, 0.24f, 1.2f), at(lip + bite, 0.1f, 0.4f) });
	});
}
void backhoe(Builder &b)
{
	const bool hit = b.wear != Whole, wreck = b.wear == Burnt;
	// The game's damaged one is smaller, its axles elsewhere; the wreck lies on its belly.
	const float k = 0.834f;
	if (hit)
		b.fit = [=](V3 p) { return V3{ p.x * k + 1.2f, p.y * k, wreck ? (p.z - 1.7f) * k + (p.y + 2.0f) * 0.05f - std::max(p.z - 13.0f, 0.0f) * 0.35f : p.z * k }; };
	const Tint yellow = paint(0.76f, 0.51f, 0.055f, 0.32f, 0.5f), dark = paint(0.075f, 0.105f, 0.135f, 0.12f, 0.45f), worn = paint(0.53f, 0.33f, 0.05f, 0.62f, 0.65f), steel = paint(0.36f, 0.34f, 0.31f, 0.4f, 0.5f);
	b.on("HULL", "DEFAULT|CHASSIS");
	b.use(kUnder);
	b.box(-9.6f, 9.0f, -1.6f, 1.6f, 3.4f, 6.4f, 0.2f);
	b.rod({ 5.4f, -3.2f, 2.8f }, { 5.4f, 3.2f, 2.8f }, 0.5f, 6);
	b.box(4.6f, 6.2f, -1.4f, 1.4f, 2.4f, 4.2f, 0.2f);
	b.rod({ -6.1f, -4.0f, 4.8f }, { -6.1f, 4.0f, 4.8f }, 0.9f, 8);
	// Bonnet: a sloping lid, dark louvres on the face.
	b.use(yellow);
	b.block({ bay(-0.2f, { { 3.2f, 6.0f }, { 3.3f, 11.6f }, { 2.7f, 12.5f } }), bay(8.8f, { { 2.8f, 5.6f }, { 2.9f, 10.0f }, { 2.3f, 10.8f } }), bay(9.2f, { { 2.6f, 5.8f }, { 2.7f, 9.8f }, { 2.1f, 10.4f } }) });
	const Quad lid = { { -0.2f, 2.7f, 12.5f }, { -0.2f, -2.7f, 12.5f }, { 8.8f, -2.3f, 10.8f }, { 8.8f, 2.3f, 10.8f } };
	plateOn(b, lid.part(0.12f, 0.08f, 0.88f, 0.94f), 0.18f);
	plateOn(b, lid.off(0.18f).part(0.26f, 0.16f, 0.74f, 0.84f), 0.14f);
	b.use(kBlack);
	b.plaque({ 9.15f, 0.0f, 7.9f }, kOnFront, kUp, 4.9f, 3.8f, 0.2f, 0.08f);
	b.use(paint(0.17f, 0.18f, 0.20f, 0.1f));
	row(b, { 0.0f, 0.0f, 0.62f }, 6, [&] { b.box(9.3f, 9.55f, -2.2f, 2.2f, 6.25f, 6.55f, 0.05f); });
	b.use(kLamp, true);
	b.plaque({ 9.3f, 1.75f, 9.35f }, kOnFront, kUp, 0.9f, 0.6f, 0.1f);
	b.use(kGrille, true); // the engine shows at the side
	b.plaque({ 4.2f, 2.95f, 8.0f }, kOnLeft, kUp, Line{ { -4.2f, -1.9f }, { 3.6f, -1.9f }, { 3.6f, 1.6f }, { 0.8f, 1.6f } }, 0.12f);
	b.use(worn, true);
	row(b, { -1.5f, 0.0f, 0.0f }, 4, [&] { b.box(5.6f, 6.3f, 3.0f, 3.3f, 6.4f, 8.2f, 0.08f); });
	b.use(kIron);
	stack(b, { 3.4f, -2.2f, 11.0f }, 13.6f, 15.8f, 0.3f, kIron);
	// The loader: arms with a knee, rams, the bucket.
	b.use(yellow, true);
	arm(b, { 0.0f, 3.95f, 11.6f }, { 7.4f, 3.95f, 9.6f }, 1.3f, 1.1f, 0.6f);
	arm(b, { 7.0f, 3.95f, 10.0f }, { 10.6f, 3.95f, 4.4f }, 1.2f, 1.0f, 0.6f);
	b.use(dark, true);
	b.box(-0.9f, 0.9f, 3.3f, 4.4f, 5.4f, 12.3f, 0.12f); // the posts they turn on
	b.use(kSteel, true);
	b.rod({ 0.4f, 3.95f, 8.2f }, { 5.0f, 3.95f, 9.7f }, 0.28f, 6);
	b.rod({ 6.6f, 3.6f, 10.6f }, { 9.9f, 3.6f, 7.0f }, 0.24f, 6);
	b.use(kUnder, true);
	b.rod({ 0.4f, 3.95f, 8.2f }, { 3.0f, 3.95f, 9.05f }, 0.42f, 6);
	scoop(b, { { 17.3f, 1.3f }, { 14.0f, 0.6f }, { 11.4f, 1.3f }, { 10.4f, 3.2f }, { 10.4f, 5.2f }, { 12.0f, 7.0f } }, 6.6f, 8, unit(V3{ 1.0f, 0.0f, 0.2f }) * 0.9f, worn, steel);
	// The cab: dark frame, blue-grey glass, a yellow roof.
	const Box4 low = { -9.8f, -0.4f, 4.3f, 5.8f, -9.9f, -0.2f, 4.4f, 12.2f }, high = { -9.9f, -0.2f, 4.4f, 12.1f, -8.9f, -1.3f, 3.5f, 17.0f };
	b.use(dark);
	low.draw(b);
	high.draw(b);
	const Tint glass = hit ? kDarkGlass : Tint{ 0.17f, 0.255f, 0.29f, 0.06f }, frame = paint(0.10f, 0.16f, 0.19f, 0.05f, 0.4f);
	pane(b, high.front().part(0.05f, 0.04f, 0.95f, 0.95f), frame, 0.3f, 0.12f, glass);
	pane(b, high.back().part(0.05f, 0.04f, 0.95f, 0.95f), frame, 0.3f, 0.12f, glass);
	b.use(dark, true);
	pane(b, high.left().part(0.05f, 0.04f, 0.57f, 0.95f), frame, 0.3f, 0.12f, glass);
	pane(b, high.left().part(0.6f, 0.04f, 0.95f, 0.95f), frame, 0.3f, 0.12f, glass);
	b.use(yellow);
	b.block({ rectAt(-9.3f, -0.9f, -3.9f, 3.9f, 16.9f), rectAt(-9.2f, -1.0f, -3.8f, 3.8f, 17.5f), rectAt(-8.4f, -1.8f, -3.0f, 3.0f, 17.95f) });
	b.use(kLamp, true);
	b.box(-1.1f, -0.7f, 2.0f, 3.2f, 16.95f, 17.45f, 0.08f);
	b.use(kAmber);
	b.turned({ -8.0f, 2.4f, 17.7f }, { -8.0f, 2.4f, 18.8f }, { { 0.0f, 0.42f }, { 0.8f, 0.4f }, { 1.0f, 0.15f } }, 8);
	b.use(dark, true); // broad wings over the wheels
	mudguard(b, -6.1f, 4.8f, 5.05f, 25.0f, 165.0f, 3.6f, 7.9f, 0.3f, 9);
	b.box(-1.4f, 0.8f, 4.3f, 5.8f, 3.4f, 3.7f, 0.05f);
	b.box(-1.2f, 0.6f, 4.3f, 5.6f, 5.4f, 5.7f, 0.05f);
	b.box(-0.5f, 0.0f, 4.7f, 4.95f, 3.6f, 5.5f);
	// Behind: the feet, the boom, the stick and a narrow bucket.
	b.use(yellow);
	b.box(-11.4f, -9.8f, -2.6f, 2.6f, 4.0f, 9.0f, 0.2f);
	b.use(worn, true);
	arm(b, { -10.7f, 2.3f, 5.0f }, { -11.8f, 4.6f, 2.0f }, 1.0f, 0.8f, 0.7f);
	b.box(-12.8f, -10.8f, 3.8f, 5.4f, 1.6f, 2.0f, 0.1f);
	const V3 foot = { -10.8f, 0.0f, 8.2f }, tip = wreck ? V3{ -20.0f, 0.0f, 16.5f } : V3{ -13.9f, 0.0f, 20.6f }, hand = wreck ? V3{ -20.4f, 0.0f, 7.5f } : V3{ -16.3f, 0.0f, 13.2f };
	b.use(yellow);
	arm(b, foot, tip, 2.0f, 1.3f, 1.7f);
	arm(b, tip + V3{ 0.3f, 0.0f, 0.4f }, hand, 1.5f, 1.0f, 1.1f);
	b.use(kIron);
	for (V3 at : { foot, tip, hand })
		b.rod(at - kLeft * 1.1f, at + kLeft * 1.1f, 0.5f, 8);
	b.use(kSteel); // rams
	b.rod(foot + V3{ -1.2f, 0.0f, 0.6f }, foot + (tip - foot) * 0.62f + V3{ -1.6f, 0.0f, -0.3f }, 0.3f, 6);
	b.rod(tip + (foot - tip) * 0.3f + V3{ -1.3f, 0.0f, 0.0f }, tip + (hand - tip) * 0.55f + V3{ 0.7f, 0.0f, 0.0f }, 0.24f, 6);
	const float hx = hand.x + 16.3f, hz = hand.z - 13.2f;
	scoop(b, { { -13.0f + hx, 14.0f + hz }, { -13.6f + hx, 11.6f + hz }, { -15.2f + hx, 10.1f + hz }, { -17.2f + hx, 10.9f + hz }, { -17.5f + hx, 13.4f + hz } }, 3.2f, 5, unit(V3{ 0.25f, 0.0f, 1.0f }) * 0.8f, worn, steel);

	// (the damaged one's joints are named the other way round)
	const bool turned = b.wear == Damaged;
	const float lift = wreck ? 1.3f : 0.0f;
	const Tint rim = { 0.80f, 0.57f, 0.12f, 0.5f };
	wheels(b, { { "TIREFL", "TIRE01|CHASSIS", 5.4f, 4.2f, 2.65f + lift }, { "TIREFR", turned ? "TIRE02" : "TIRE04|CHASSIS", 5.4f, -4.2f, 2.65f, !wreck } }, [&] { roadWheel(b, 2.6f, 2.1f, 11, rim); });
	wheels(b, { { "TIRERL", turned ? "TIRE03" : "TIRE02|CHASSIS", -6.1f, 5.9f, 4.8f + lift }, { "TIRERR", turned ? "TIRE04" : "TIRE03|CHASSIS", -6.1f, -5.9f, 4.8f + lift } }, [&] { roadWheel(b, 4.8f, 3.9f, 14, rim); });
	b.fit = nullptr;
}

// A small forklift with a caged cab, its forks half raised.
void forklift(Builder &b)
{
	const Tint yellow = paint(0.80f, 0.55f, 0.07f, 0.3f, 0.5f), rusty = paint(0.66f, 0.36f, 0.06f, 0.6f, 0.6f), green = paint(0.33f, 0.50f, 0.52f, 0.22f, 0.5f), steel = paint(0.47f, 0.45f, 0.40f, 0.35f, 0.45f);
	b.on("HULL", "CHASSIS");
	b.use(rusty);
	b.box(-5.8f, 3.4f, -3.6f, 3.6f, 1.6f, 4.9f, 0.2f);
	b.use(yellow);
	b.box(-6.0f, 3.6f, -3.75f, 3.75f, 4.7f, 5.3f, 0.12f);
	b.block({ rectAt(-5.9f, -2.6f, -3.3f, 3.3f, 5.2f), rectAt(-5.6f, -2.8f, -3.1f, 3.1f, 7.3f) }); // the weight behind
	b.block({ rectAt(1.4f, 3.3f, -3.1f, 3.1f, 5.2f), rectAt(1.9f, 3.0f, -2.9f, 2.9f, 7.2f) });
	b.use(yellow, true);
	b.block({ rectAt(-3.0f, 1.8f, 2.9f, 3.3f, 5.2f), rectAt(-3.0f, 2.0f, 2.75f, 3.1f, 7.2f) });
	b.use(kHazard);
	b.box(-6.1f, -5.7f, -3.5f, 3.5f, 2.0f, 3.4f, 0.08f);
	b.use(kGrille);
	b.louvre({ -5.75f, 0.0f, 6.2f }, kOnBack, kUp, 4.0f, 1.3f, 4, 0.12f);
	b.use(kUnder, true); // arches of the wheels, a step
	for (float x : { 1.45f, -3.9f })
		mudguard(b, x, 1.6f, 1.75f, 15.0f, 165.0f, 3.5f, 4.2f, 0.18f, 6);
	b.box(-2.0f, -0.4f, 3.5f, 4.1f, 1.9f, 2.2f, 0.05f);
	b.use({ 0.16f, 0.22f, 0.34f, 0.8f, 0.0f, Smooth }); // seat, wheel, levers
	b.box(-2.7f, -0.8f, -1.1f, 1.1f, 5.6f, 6.6f, 0.25f);
	b.block({ rectAt(-2.9f, -2.2f, -1.1f, 1.1f, 6.4f), rectAt(-3.4f, -2.8f, -0.95f, 0.95f, 8.6f) });
	b.use(kUnder);
	b.rod({ 2.0f, 0.0f, 6.8f }, { 1.0f, 0.0f, 7.9f }, 0.14f, 5);
	b.turned({ 0.98f, 0.0f, 7.85f }, { 0.84f, 0.0f, 8.0f }, { { 0.0f, 0.55f }, { 0.0f, 0.8f }, { 1.0f, 0.8f }, { 1.0f, 0.55f }, { 0.0f, 0.55f } }, 10, false);
	row(b, { 0.0f, 0.45f, 0.0f }, 3, [&] { b.rod({ 2.1f, -1.9f, 7.0f }, { 1.7f, -1.9f, 8.0f }, 0.08f, 4); });
	// The cage: posts, wire between them, a roof with a number.
	const Box4 cage = { -5.4f, 2.9f, 3.05f, 7.2f, -4.5f, 2.2f, 2.75f, 11.7f };
	b.use(green, true);
	{
		const Quad q = cage.left();
		b.rod(q.a, q.d, 0.2f, 5);
		b.rod(q.b, q.c, 0.2f, 5);
		b.rod(q.at(0.0f, 0.03f), q.at(1.0f, 0.03f), 0.16f, 5);
	}
	b.use(green);
	for (const Quad &q : { cage.front(), cage.back() })
		b.rod(q.at(0.0f, 0.03f), q.at(1.0f, 0.03f), 0.16f, 5);
	const Quad l = cage.left(), behind = cage.back();
	for (float s : { 1.0f, -1.0f })
		b.wire({ { l.a.x, l.a.y * s, l.a.z }, { l.b.x, l.b.y * s, l.b.z }, { l.c.x, l.c.y * s, l.c.z }, { l.d.x, l.d.y * s, l.d.z } }, 0.9f, 0.495f, 0.005f);
	b.wire({ behind.a, behind.b, behind.c, behind.d }, 0.65f, 0.495f, 0.005f);
	b.use(yellow);
	b.block({ rectAt(-4.8f, 2.5f, -3.0f, 3.0f, 11.6f), rectAt(-4.8f, 2.5f, -3.0f, 3.0f, 11.9f), rectAt(-4.5f, 2.2f, -2.7f, 2.7f, 12.1f) });
	b.use(kBlack);
	b.stencil({ -1.1f, 0.0f, 12.12f }, kRight, kFore, 1.9f, "H 47");
	b.use(kAmber);
	b.turned({ -4.0f, 2.1f, 12.0f }, { -4.0f, 2.1f, 12.7f }, { { 0.0f, 0.3f }, { 0.8f, 0.28f }, { 1.0f, 0.1f } }, 8);
	b.use(kLamp, true);
	b.turned({ 2.3f, 2.3f, 11.2f }, { 2.75f, 2.3f, 11.15f }, { { 0.0f, 0.3f }, { 1.0f, 0.38f } }, 8);
	// The mast: green posts, steel ones that slide in them, the carriage with its forks.
	b.use(green, true);
	b.beam({ { 1.75f, 1.5f }, { 3.15f, 1.5f }, { 3.15f, 10.2f }, { 1.75f, 10.2f } }, 3.55f, 4.45f, 0.1f);
	b.use(steel, true);
	b.box(4.35f, 5.05f, 1.95f, 2.95f, 2.6f, 11.4f, 0.08f);
	b.use(green);
	for (float z : { 2.0f, 9.2f })
		b.box(3.7f, 4.3f, -1.9f, 1.9f, z, z + 0.8f, 0.08f);
	b.use(kSteel);
	b.rod({ 4.0f, 0.0f, 2.2f }, { 4.0f, 0.0f, 9.6f }, 0.35f, 8);
	b.use(kUnder, true);
	b.rod({ 4.2f, 0.9f, 3.4f }, { 4.2f, 0.9f, 10.0f }, 0.12f, 4); // chains
	b.use(kUnder);
	for (float z : { 3.4f, 5.4f })
		b.box(4.95f, 5.35f, -3.1f, 3.1f, z, z + 0.6f, 0.06f);
	b.use(steel, true);
	b.box(5.3f, 5.7f, 1.8f, 2.8f, 3.0f, 6.4f, 0.06f);
	b.block({ { { 5.3f, 1.8f, 2.95f }, { 5.3f, 2.8f, 2.95f }, { 5.3f, 2.8f, 3.7f }, { 5.3f, 1.8f, 3.7f } }, { { 10.4f, 2.05f, 3.35f }, { 10.4f, 2.55f, 3.35f }, { 10.4f, 2.55f, 3.5f }, { 10.4f, 2.05f, 3.5f } } });
	b.use(kUnder);
	stack(b, { -5.2f, -2.4f, 7.0f }, 8.4f, 10.0f, 0.18f, kIron);
	b.on("WHEELS", "CHASSIS");
	b.stamps.clear();
	for (float x : { 1.45f, -3.9f })
		for (float s : { 1.0f, -1.0f })
			b.stamps.push_back({ b.part, { x, s * 3.85f, 1.6f }, s < 0.0f });
	roadWheel(b, 1.6f, 1.25f, 9, { 0.78f, 0.62f, 0.40f, 0.5f, 0.1f }, false, { 0.18f, 0.16f, 0.13f, 0.95f });
}

// The big one of a port: it lifts containers by their tops with a frame on a tall mast.
void reachStacker(Builder &b)
{
	const Tint white = paint(0.70f, 0.69f, 0.68f, 0.22f, 0.5f), shade = paint(0.50f, 0.49f, 0.485f, 0.25f, 0.55f), black = paint(0.085f, 0.085f, 0.09f, 0.15f, 0.5f), blue = paint(0.08f, 0.16f, 0.30f, 0.15f, 0.5f), redTin = paint(0.42f, 0.13f, 0.10f, 0.2f, 0.5f);
	b.on("HULL", "CHASSIS");
	// Over the front wheels a platform, then the engine, the plinth of the cab, the weight behind.
	b.use(white);
	b.block({ rectAt(12.0f, 19.4f, -4.9f, 4.9f, 7.0f), rectAt(12.0f, 19.4f, -4.9f, 4.9f, 8.3f), rectAt(12.5f, 18.9f, -4.4f, 4.4f, 8.8f) });
	b.box(12.0f, 19.0f, -2.9f, 2.9f, 2.4f, 7.2f, 0.2f);
	b.box(1.8f, 12.2f, -4.1f, 4.1f, 2.2f, 8.0f, 0.3f);
	b.block({ rectAt(-6.8f, 2.4f, -4.1f, 4.1f, 2.2f), rectAt(-6.8f, 2.4f, -4.1f, 4.1f, 8.4f), rectAt(-6.8f, 1.0f, -3.4f, 3.4f, 10.0f) });
	b.block({ rectAt(-15.2f, -6.4f, -4.8f, 4.8f, 2.4f), rectAt(-15.7f, -6.4f, -5.0f, 5.0f, 3.4f), rectAt(-15.7f, -6.4f, -5.0f, 5.0f, 8.4f), rectAt(-15.2f, -6.8f, -4.5f, 4.5f, 9.3f) });
	b.use(shade); // lids and seams
	b.box(13.3f, 18.1f, -3.4f, 3.4f, 8.7f, 9.0f, 0.1f);
	b.box(-14.0f, -8.0f, -3.4f, 3.4f, 9.2f, 9.5f, 0.1f);
	b.use(kGrille);
	b.louvre({ -11.0f, 0.0f, 9.5f }, kRight, kFore, 4.4f, 3.6f, 5, 0.15f);
	b.louvre({ -15.7f, 0.0f, 6.4f }, kOnBack, kUp, 6.0f, 2.6f, 4, 0.18f);
	b.use(redTin);
	b.box(3.2f, 6.8f, -2.3f, 2.3f, 7.9f, 8.7f, 0.15f);
	b.box(8.0f, 11.0f, -1.2f, 1.2f, 7.9f, 8.4f, 0.12f);
	b.use(kIron);
	b.turned({ 5.0f, 2.8f, 7.9f }, { 5.0f, 2.8f, 10.2f }, { { 0.0f, 0.4f }, { 0.9f, 0.4f }, { 1.0f, 0.25f } }, 8);
	b.use(black);
	letters(b, 7.8f, 4.12f, 5.6f, 1.9f, "58");
	for (float s : { 1.0f, -1.0f })
		row(b, { -1.0f, 0.0f, 0.0f }, 4, [&] { b.plaque({ 0.4f, s * 4.1f, 5.4f }, s > 0.0f ? kOnLeft : kFore, kUp, 0.42f, 3.4f, 0.06f); });
	b.use(kRed);
	letters(b, -11.0f, 5.02f, 6.9f, 1.5f, "HAUL");
	b.use(kHazard);
	b.box(-15.95f, -15.6f, -4.6f, 4.6f, 2.5f, 3.6f, 0.08f);
	b.use(kDullTin, true); // steps and a rail up to the cab
	for (float z : { 2.6f, 4.4f, 6.2f })
		b.box(-4.6f, -2.8f, 4.0f, 4.9f, z, z + 0.25f, 0.05f);
	bar(b, { -2.4f, 4.6f, 2.8f }, { -2.4f, 4.1f, 11.0f }, 0.14f);
	b.use(blue);
	b.box(19.3f, 20.3f, -3.9f, 3.9f, 1.0f, 6.8f, 0.12f);
	b.use(kUnder);
	b.rod({ 15.7f, -3.4f, 3.4f }, { 15.7f, 3.4f, 3.4f }, 0.9f, 8);
	b.rod({ -11.0f, -3.4f, 2.6f }, { -11.0f, 3.4f, 2.6f }, 0.6f, 8);
	b.use(black, true);
	mudguard(b, 15.7f, 3.4f, 3.55f, 18.0f, 162.0f, 2.9f, 5.6f, 0.25f, 7);
	b.use(black); // the strut that tilts the mast, striped
	b.box(-0.6f, 1.6f, -0.9f, 0.9f, 8.4f, 10.6f, 0.15f);
	b.box(18.6f, 19.6f, -0.9f, 0.9f, 18.0f, 19.6f, 0.15f);
	const V3 s0 = { 0.8f, 0.0f, 9.9f }, s1 = { 19.2f, 0.0f, 18.8f };
	b.use(white);
	b.rod(s0, s1, 0.62f, 10);
	b.use(black);
	for (const P2 &t : { P2{ 0.36f, 0.56f }, P2{ 0.70f, 0.72f }, P2{ 0.74f, 0.76f } })
		b.rod(s0 + (s1 - s0) * t.x, s0 + (s1 - s0) * t.y, 0.72f, 10);

	b.on("CAB", "WINDOW");
	const Box4 cab = { -6.0f, -0.4f, 3.0f, 9.9f, -5.8f, -1.6f, 2.5f, 15.6f };
	b.use(white);
	cab.draw(b);
	const Tint glass = { 0.12f, 0.17f, 0.17f, 0.06f };
	pane(b, cab.front().part(0.08f, 0.08f, 0.92f, 0.95f), black, 0.18f, 0.08f, glass);
	pane(b, cab.back().part(0.08f, 0.2f, 0.92f, 0.95f), black, 0.18f, 0.08f, glass);
	b.use(white, true);
	pane(b, cab.left().part(0.1f, 0.08f, 0.9f, 0.95f), black, 0.18f, 0.08f, glass);
	b.use(blue);
	b.block({ rectAt(-6.1f, -1.3f, -2.8f, 2.8f, 15.5f), rectAt(-6.1f, -1.3f, -2.8f, 2.8f, 16.0f), rectAt(-5.7f, -1.7f, -2.4f, 2.4f, 16.3f) });
	b.use(kWhite);
	b.stencil({ -3.7f, 0.0f, 16.32f }, kRight, kFore, 1.8f, "8");
	b.use(kAmber);
	b.turned({ -5.4f, 1.8f, 16.1f }, { -5.4f, 1.8f, 17.3f }, { { 0.0f, 0.42f }, { 0.8f, 0.4f }, { 1.0f, 0.15f } }, 8);

	b.on("MAST", "OBJECT01");
	b.use(black, true);
	b.box(19.5f, 20.9f, 3.0f, 4.1f, 7.4f, 40.2f, 0.12f);
	b.box(20.7f, 21.3f, 2.2f, 3.0f, 9.0f, 39.4f, 0.08f);
	b.use(black);
	for (float z : { 7.4f, 13.2f, 19.0f, 24.8f, 30.6f, 35.6f, 39.4f })
		b.box(19.7f, 20.7f, -3.2f, 3.2f, z, z + 0.8f, 0.08f);
	for (float z : { 8.2f, 19.8f, 25.6f, 31.4f })
		for (float s : { 1.0f, -1.0f })
			bar(b, { 20.2f, -3.0f * s, z }, { 20.2f, 3.0f * s, z + 5.0f }, 0.28f);
	b.use(kSteel, true);
	b.rod({ 20.3f, 1.4f, 8.0f }, { 20.3f, 1.4f, 27.5f }, 0.34f, 7);
	b.use(kUnder, true);
	b.rod({ 20.9f, 0.9f, 28.0f }, { 20.9f, 0.9f, 39.6f }, 0.16f, 4);
	// The carriage: two arms, and hung from them the frame that grips a container.
	b.use(black);
	b.box(20.9f, 21.9f, -3.2f, 3.2f, 24.6f, 29.6f, 0.15f);
	b.use(black, true);
	b.box(21.6f, 33.1f, 1.5f, 2.4f, 27.0f, 28.4f, 0.12f);
	b.use(black);
	b.box(32.2f, 33.2f, -2.4f, 2.4f, 27.0f, 28.4f, 0.12f);
	b.box(26.4f, 27.6f, -1.6f, 1.6f, 27.1f, 28.3f, 0.1f);
	b.use(kIron, true);
	for (float x : { 24.4f, 30.4f })
		b.rod({ x, 2.0f, 24.8f }, { x, 2.0f, 27.2f }, 0.3f, 6);
	b.use(white);
	b.box(22.4f, 32.0f, -5.7f, 5.7f, 23.6f, 24.9f, 0.18f);
	b.use(shade);
	b.box(23.6f, 30.8f, -4.4f, 4.4f, 24.8f, 25.1f, 0.1f);
	b.use(white, true);
	for (float x : { 23.9f, 29.9f })
		b.box(x - 0.45f, x + 0.45f, 2.6f, 8.3f, 22.3f, 23.7f, 0.1f);
	b.use(white);
	for (float x : { 22.4f, 32.0f })
		b.box(x - 0.9f, x + 0.9f, -8.7f, 8.7f, 20.6f, 22.4f, 0.15f);
	b.use(white, true);
	b.box(21.6f, 32.8f, 7.6f, 8.8f, 20.6f, 22.4f, 0.15f);
	b.box(21.6f, 32.8f, 2.4f, 3.4f, 20.9f, 22.3f, 0.12f);
	b.use(kHazard, true);
	b.box(21.4f, 33.0f, 8.7f, 8.95f, 20.9f, 22.0f);
	b.use(kIron, true);
	for (float x : { 22.4f, 32.0f })
		b.box(x - 0.4f, x + 0.4f, 7.7f, 8.5f, 19.7f, 20.7f, 0.1f);

	b.on("WHEELS", "CHASSIS");
	const Tint rim = { 0.68f, 0.17f, 0.17f, 0.5f };
	b.stamps = { { b.part, { 15.7f, 4.45f, 3.4f } }, { b.part, { 15.7f, -4.45f, 3.4f }, true } };
	roadWheel(b, 3.4f, 2.2f, 0, rim, true);
	b.stamps = { { b.part, { -11.0f, 4.0f, 2.6f } }, { b.part, { -11.0f, -4.0f, 2.6f }, true } };
	roadWheel(b, 2.6f, 2.0f, 0, rim);
}

// ---- trains -------------------------------------------------------------------------------------

const Tint kSill = { 0.29f, 0.25f, 0.27f, 0.7f, 0.2f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.35f };

// A wheel for rails round the origin, its outer face to the left, its tread on the rail's top.
void railWheel(Builder &b, float r, Tint steel, bool plain = false)
{
	b.tint = steel;
	if (plain)
	{
		b.turned({ 0.0f, -0.5f, 0.0f }, { 0.0f, 0.5f, 0.0f }, { { 0.0f, r * 1.05f }, { 0.28f, r * 1.05f }, { 0.3f, r }, { 1.0f, r * 0.98f }, { 0.8f, 0.0f } }, 10, false);
		return;
	}
	b.turned({ 0.0f, -0.5f, 0.0f }, { 0.0f, 0.5f, 0.0f }, { { 0.0f, r * 1.05f }, { 0.28f, r * 1.05f }, { 0.3f, r }, { 1.0f, r * 0.98f }, { 1.0f, r * 0.78f }, { 0.75f, r * 0.72f }, { 1.05f, 0.0f } }, 12, false);
}
// Bogies: wheels at every x, and between each pair a cast frame with springs.
void bogies(Builder &b, const std::vector<std::vector<float>> &sets, float r, float y, Tint iron, Tint wheel, int part, bool sprung = true)
{
	b.stamps.clear();
	for (const std::vector<float> &set : sets)
		for (float x : set)
			for (float s : { 1.0f, -1.0f })
				b.stamps.push_back({ part, { x, s * y, r }, s < 0.0f });
	railWheel(b, r, wheel, !sprung);
	for (const std::vector<float> &set : sets)
	{
		const float x0 = *std::min_element(set.begin(), set.end()), x1 = *std::max_element(set.begin(), set.end());
		b.use(iron, true);
		Line side = { { x0 - 1.1f, r - 0.7f }, { x0 + 0.9f, r - 0.7f } };
		for (size_t i = 0; i + 1 < set.size(); ++i)
		{
			const float a = x0 + (x1 - x0) * static_cast<float>(i) / static_cast<float>(set.size() - 1u), c = x0 + (x1 - x0) * static_cast<float>(i + 1u) / static_cast<float>(set.size() - 1u);
			side.push_back({ a + (c - a) * 0.4f, r - 1.15f });
			side.push_back({ a + (c - a) * 0.6f, r - 1.15f });
			side.push_back({ c - 0.9f, r - 0.7f });
		}
		side.push_back({ x1 + 1.1f, r - 0.7f });
		side.push_back({ x1 + 1.3f, r + 0.8f });
		side.push_back({ x1 - 0.8f, r + 1.75f });
		side.push_back({ x0 + 0.8f, r + 1.75f });
		side.push_back({ x0 - 1.3f, r + 0.8f });
		b.slab(side, y + 0.62f, y + 1.15f, sprung ? 0.12f : 0.0f);
		b.stamps.clear(); // boxes on the ends of the axles
		for (float x : set)
			for (float s : { 1.0f, -1.0f })
				b.stamps.push_back({ b.part, { x, 0.0f, 0.0f }, s < 0.0f });
		b.box(-0.75f, 0.75f, y + 1.0f, y + 1.5f, r - 0.8f, r + 0.7f, sprung ? 0.18f : 0.0f);
		b.use(kBore, true);
		for (size_t i = 0; i + 1 < set.size(); ++i)
			b.plaque({ (set[i] + set[i + 1]) * 0.5f, y + 1.15f, r + 0.35f }, kOnLeft, kUp, std::fabs(set[i + 1] - set[i]) * 0.34f, 1.6f, 0.03f);
		b.use(iron, true); // springs in the windows
		for (size_t i = 0; sprung && i + 1 < set.size(); ++i)
			row(b, { 0.62f, 0.0f, 0.0f }, 2, [&] { b.turned({ (set[i] + set[i + 1]) * 0.5f - 0.31f, y + 1.1f, r - 0.4f }, { (set[i] + set[i + 1]) * 0.5f - 0.31f, y + 1.1f, r + 1.1f }, { { 0.0f, 0.3f }, { 0.25f, 0.2f }, { 0.5f, 0.3f }, { 0.75f, 0.2f }, { 1.0f, 0.3f } }, 5, false); });
		b.use(iron);
		b.box(x0 - 1.0f, x1 + 1.0f, -y + 0.4f, y - 0.4f, r + 0.3f, r + 1.6f, 0.15f);
	}
}
// What couples: a draught box and a hook like a half-closed hand, at x, to that side.
void coupler(Builder &b, float x, float z, float to, Tint iron)
{
	b.use(iron);
	const float s = to;
	auto span = [&](float a, float c, float w, float z0, float z1, float bevel) { b.box(std::min(x - s * a, x - s * c), std::max(x - s * a, x - s * c), -w, w, z0, z1, bevel); };
	span(3.4f, 1.8f, 1.5f, z - 0.9f, z + 0.9f, 0.15f);
	span(2.0f, 0.9f, 0.55f, z - 0.5f, z + 0.5f, 0.1f);
	const float a = x - s * 1.0f, m = x - s * 0.55f;
	b.box(std::min(a, x), std::max(a, x), 0.35f * s - 0.35f, 0.35f * s + 0.35f, z - 0.75f, z + 0.75f, 0.12f);
	b.box(std::min(a, m), std::max(a, m), -0.9f, 0.9f, z - 0.75f, z + 0.75f, 0.12f);
}
// What every goods wagon stands on.
void wagonBed(Builder &b, float half = 27.3f)
{
	const Tint wheel = { 0.34f, 0.25f, 0.20f, 0.5f, 0.6f };
	b.use(kSill);
	b.box(-23.6f, 23.6f, -1.3f, 1.3f, 3.2f, 4.9f, 0.1f);
	b.use(kBogieRust);
	for (float s : { 1.0f, -1.0f })
	{
		b.box(s > 0.0f ? 21.4f : -24.6f, s > 0.0f ? 24.6f : -21.4f, -5.4f, 5.4f, 4.0f, 5.1f, 0.12f);
		coupler(b, s * half, 3.9f, s, kBogieRust);
	}
	b.use(kSill, true);
	b.box(-10.9f, 10.9f, 4.6f, 5.4f, 2.7f, 5.0f, 0.1f);
	b.use(kBogieRust, true); // air tanks, brake gear
	b.turned({ -6.0f, 3.0f, 2.9f }, { 1.0f, 3.0f, 2.9f }, { { 0.0f, 0.5f }, { 0.08f, 0.9f }, { 0.92f, 0.9f }, { 1.0f, 0.5f } }, 8);
	b.rod({ -13.0f, 1.8f, 2.3f }, { 13.0f, 1.8f, 2.3f }, 0.16f, 5);
	bogies(b, { { 14.6f, 20.0f }, { -20.0f, -14.6f } }, 2.1f, 4.5f, kBogieRust, wheel, b.part);
	b.use(kBogieRust);
}
// A ladder on an end wall that faces along x.
void endLadder(Builder &b, float x, float y, float z0, float z1, float X = 0.0f)
{
	const float s = x > 0.0f ? 1.0f : -1.0f;
	const V3 foot = { x + s * 0.35f, y, z0 }, top = { (X > 0.0f ? s * X : x) + s * 0.35f, y, z1 };
	b.tint = { 0.20f, 0.11f, 0.11f, 0.7f, 0.3f };
	for (float k : { -1.0f, 1.0f })
		b.rod(foot + kLeft * k, top + kLeft * k, 0.16f, 4);
	const int n = static_cast<int>((z1 - z0) / 1.7f);
	row(b, (top - foot) * (1.0f / static_cast<float>(n)), n, [&] { b.rod(foot + kLeft * -1.0f + (top - foot) * (0.5f / static_cast<float>(n)), foot + kLeft + (top - foot) * (0.5f / static_cast<float>(n)), 0.12f, 4); });
}

// Covered goods wagons under the same ribbed roof. kind 1: ribbed along its length; 2: smooth, with
// a door that slides; 3: blue, posts and rails outside.
void boxCar(Builder &b, int kind)
{
	const Tint roof = paint(0.46f, 0.21f, 0.18f, 0.5f, 0.6f), rib = paint(0.70f, 0.52f, 0.47f, 0.42f, 0.6f), wall = kind == 3 ? paint(0.215f, 0.285f, 0.41f, 0.22f, 0.55f) : kind == 2 ? paint(0.70f, 0.44f, 0.31f, 0.4f, 0.6f) : paint(0.46f, 0.20f, 0.17f, 0.5f, 0.65f),
		beam = kind == 3 ? paint(0.33f, 0.41f, 0.54f, 0.2f, 0.5f) : kind == 2 ? paint(0.28f, 0.345f, 0.345f, 0.35f, 0.6f) : paint(0.68f, 0.50f, 0.46f, 0.45f, 0.6f);
	b.on("HULL", "CHASSIS");
	wagonBed(b);
	b.use(wall);
	b.box(-24.8f, 24.8f, -6.5f, 6.5f, 4.9f, 18.8f);
	// The roof: low, ribs along it, a boarded walk down the middle.
	b.use(roof);
	b.block({ bay(-25.1f, { { 6.9f, 18.6f }, { 6.95f, 19.1f }, { 4.0f, 20.0f }, { 0.0f, 20.4f } }), bay(25.1f, { { 6.9f, 18.6f }, { 6.95f, 19.1f }, { 4.0f, 20.0f }, { 0.0f, 20.4f } }) });
	b.use(rib, true);
	for (int i = 0; i < 4; ++i)
	{
		const float y = 2.3f + 1.25f * static_cast<float>(i), z = y > 4.0f ? 20.0f - (y - 4.0f) * 0.305f : 20.4f - y * 0.1f;
		b.box(-25.2f, 25.2f, y - 0.22f, y + 0.22f, z - 0.15f, z + 0.28f, 0.06f);
	}
	b.box(-25.2f, 25.2f, 6.75f, 7.1f, 18.5f, 19.2f, 0.08f);
	b.use(kOldPlank);
	for (float y : { -0.85f, 0.0f, 0.85f })
		b.box(-25.6f, 25.6f, y - 0.36f, y + 0.36f, 20.55f, 20.8f, 0.05f);
	b.use(roof);
	row(b, { 6.2f, 0.0f, 0.0f }, 9, [&] { b.box(-25.0f, -24.6f, -1.5f, 1.5f, 20.2f, 20.56f); });
	b.use(paint(0.74f, 0.74f, 0.70f, 0.2f, 0.5f)); // a cooler on it
	b.box(-20.9f, -14.6f, -2.3f, 2.3f, 20.3f, 21.3f, 0.12f);
	b.use(kGrille);
	b.louvre({ -17.75f, 0.0f, 21.3f }, kRight, kFore, 3.8f, 5.4f, 7, 0.14f);
	b.use(beam, true); // sills and corner posts
	b.box(-25.0f, 25.0f, 6.4f, 6.85f, 4.7f, 5.6f, 0.08f);
	for (float x : { -24.7f, 24.7f })
		b.box(x - 0.45f, x + 0.45f, 6.0f, 6.85f, 4.8f, 18.7f, 0.08f);
	for (float s : { 1.0f, -1.0f })
	{
		const float x = s * 24.8f;
		const V3 right = s > 0.0f ? kOnFront : kOnBack;
		b.use(beam);
		if (kind == 1)
			row(b, { 0.0f, 0.0f, 1.35f }, 9, [&] { b.plaque({ x, 0.0f, 6.9f }, right, kUp, 12.0f, 0.62f, 0.3f, 0.12f); });
		else
		{
			row(b, { 0.0f, 3.9f, 0.0f }, 3, [&] { b.plaque({ x, -3.9f, 12.0f }, right, kUp, 0.55f, 13.2f, 0.35f, 0.08f); });
			if (kind == 3)
				row(b, { 0.0f, 0.0f, 2.2f }, 6, [&] { b.plaque({ x, 0.0f, 6.7f }, right, kUp, 12.0f, 0.42f, 0.26f, 0.06f); });
		}
		b.use(kUnder);
		endLadder(b, x + s * 0.2f, s * 3.4f, 5.2f, 18.6f);
		b.use(kIron); // the hand brake's wheel
		b.turned({ x + s * 0.3f, -s * 3.4f, 15.0f }, { x + s * 0.75f, -s * 3.4f, 15.0f }, { { 0.0f, 0.2f }, { 0.6f, 0.2f }, { 0.6f, 1.05f }, { 1.0f, 1.05f }, { 1.0f, 0.75f }, { 0.75f, 0.2f }, { 1.0f, 0.2f }, { 1.0f, 0.0f } }, 10, false);
	}
	b.use(beam, true);
	if (kind == 1)
	{
		row(b, { 0.0f, 0.0f, 1.35f }, 9, [&] { b.box(-24.3f, 24.3f, 6.4f, 6.85f, 6.55f, 7.2f, 0.12f); });
		b.use(paint(0.62f, 0.60f, 0.56f, 0.4f, 0.7f), true); // a board that says what it carries
		b.box(-21.4f, -10.6f, 6.6f, 7.0f, 10.7f, 14.4f, 0.08f);
		b.use(wall, true);
		for (float x : { -21.6f, -10.4f })
			b.box(x - 0.4f, x + 0.4f, 6.5f, 7.1f, 10.2f, 14.9f, 0.08f);
		b.use({ 0.24f, 0.20f, 0.19f, 0.7f });
		letters(b, -16.0f, 7.02f, 12.55f, 2.0f, "30827");
	}
	else if (kind == 2)
	{
		// Smooth sheets, a frame round the door, its bars and rollers.
		for (float x : { 14.8f, 8.2f })
			b.box(x - 0.2f, x + 0.2f, 6.4f, 6.75f, 5.4f, 17.6f, 0.05f);
		b.box(-20.6f, 21.0f, 6.4f, 6.95f, 16.8f, 17.6f, 0.06f);
		b.box(-20.6f, 21.0f, 6.4f, 6.95f, 5.4f, 6.0f, 0.06f);
		for (float x : { 0.3f, -19.6f })
			b.box(x - 0.4f, x + 0.4f, 6.4f, 7.05f, 5.6f, 17.2f, 0.06f);
		b.use(paint(0.74f, 0.52f, 0.43f, 0.35f, 0.6f), true);
		b.box(-15.8f, -0.6f, 6.5f, 6.8f, 6.0f, 16.8f, 0.08f);
		b.use(kUnder, true);
		for (float x : { -3.0f, -8.0f, -13.4f })
			b.box(x - 0.16f, x + 0.16f, 6.75f, 7.0f, 6.2f, 16.6f);
		b.rod({ -4.0f, 7.0f, 9.0f }, { -9.6f, 7.0f, 7.9f }, 0.17f, 5);
		b.rod({ -15.2f, 7.0f, 9.0f }, { -9.6f, 7.0f, 7.9f }, 0.17f, 5);
		b.turned({ -9.6f, 6.8f, 7.9f }, { -9.6f, 7.2f, 7.9f }, { { 0.0f, 0.55f }, { 1.0f, 0.5f } }, 8);
		for (float z : { 8.4f, 13.4f })
			for (float x : { 22.6f, -18.2f })
				b.box(x - 1.0f, x + 1.0f, 6.45f, 6.95f, z - 0.35f, z + 0.35f, 0.08f);
		b.use({ 0.78f, 0.74f, 0.68f, 0.7f });
		letters(b, 11.5f, 6.52f, 14.6f, 1.5f, "4066");
	}
	else
	{
		row(b, { -6.18f, 0.0f, 0.0f }, 9, [&] { b.box(24.3f, 25.0f, 6.4f, 7.0f, 5.2f, 18.6f, 0.1f); });
		row(b, { 0.0f, 0.0f, 2.2f }, 6, [&] { b.box(-24.6f, 24.6f, 6.4f, 6.78f, 6.5f, 6.95f, 0.08f); });
		b.use({ 0.74f, 0.76f, 0.78f, 0.7f });
		letters(b, 15.5f, 6.52f, 14.4f, 1.5f, "71");
	}
}

// An open hopper, wider at the top, full of coal.
void coalCar(Builder &b)
{
	const Tint steel = paint(0.60f, 0.585f, 0.65f, 0.26f, 0.5f), pale = paint(0.70f, 0.68f, 0.75f, 0.24f, 0.45f);
	b.on("HULL", "CHASSIS");
	wagonBed(b);
	b.use(steel);
	b.loft({ rectAt(-19.2f, 19.2f, -6.2f, 6.2f, 4.9f), rectAt(-24.6f, 24.6f, -7.0f, 7.0f, 18.6f), rectAt(-23.8f, 23.8f, -6.3f, 6.3f, 18.6f), rectAt(-23.2f, 23.2f, -6.2f, 6.2f, 16.6f) }, true, false);
	b.use(pale, true); // rim, posts that lean with the wall, chutes under the floor
	b.box(-25.2f, 25.2f, 6.5f, 7.5f, 18.3f, 19.2f, 0.12f);
	row(b, { -8.35f, 0.0f, 0.0f }, 5, [&] { b.block({ rectAt(16.0f, 17.4f, 6.0f, 6.85f, 4.8f), rectAt(16.0f, 17.4f, 6.8f, 7.6f, 18.5f) }); });
	b.box(-19.4f, 19.4f, 5.9f, 6.7f, 4.6f, 5.7f, 0.1f);
	for (float s : { 1.0f, -1.0f })
	{
		const Quad edge = { { s * 18.6f, 6.0f, 4.8f }, { s * 19.8f, 6.0f, 4.8f }, { s * 25.1f, 6.9f, 18.5f }, { s * 23.7f, 6.9f, 18.5f } };
		b.block({ { edge.a, edge.b, edge.c, edge.d }, { edge.a + kLeft * 0.75f, edge.b + kLeft * 0.75f, edge.c + kLeft * 0.75f, edge.d + kLeft * 0.75f } });
	}
	b.use(pale);
	for (float s : { 1.0f, -1.0f })
	{
		b.box(s * 24.6f - 0.6f, s * 24.6f + 0.6f, -7.4f, 7.4f, 18.3f, 19.2f, 0.12f);
		for (float y : { -3.4f, 3.4f })
			b.block({ rectAt(s * 19.3f - 0.4f, s * 19.3f + 0.4f, y - 0.35f, y + 0.35f, 4.9f), rectAt(s * 24.7f - 0.4f, s * 24.7f + 0.4f, y - 0.35f, y + 0.35f, 18.4f) });
		b.use(kUnder);
		endLadder(b, s * 19.4f, 0.0f, 5.2f, 18.8f, 25.0f);
		b.use(pale);
	}
	b.use(kBogieRust);
	for (float x : { -6.0f, 6.0f })
		b.block({ rectAt(x - 1.6f, x + 1.6f, -3.2f, 3.2f, 2.0f), rectAt(x - 4.0f, x + 4.0f, -4.4f, 4.4f, 5.0f) });
	b.use({ 0.85f, 0.83f, 0.86f, 0.7f });
	letters(b, 4.2f, 6.95f, 14.8f, 2.2f, "58");
	// The coal: a heap with its ridge along the middle, lumps on it.
	const Tint coal = { 0.135f, 0.21f, 0.25f, 0.35f, 0.1f, Stone, 0.03f, 0.05f, 0.06f };
	auto heap = [](float x, float w, float edge, float mid, float seed) {
		Ring r = { { x, w, edge - 2.0f } };
		for (int i = 0; i <= 8; ++i)
		{
			const float t = static_cast<float>(i) / 8.0f, y = w * (1.0f - 2.0f * t);
			r.push_back({ x, y, edge + (mid - edge) * std::pow(std::sin(3.1415927f * t) + 1e-6f, 0.8f) + ((i == 0 || i == 8) ? 0.0f : 0.32f * std::sin(seed + 2.7f * static_cast<float>(i))) });
		}
		r.push_back({ x, -w, edge - 2.0f });
		return r;
	};
	std::vector<Ring> all;
	for (int i = 0; i <= 12; ++i)
	{
		const float t = static_cast<float>(i) / 12.0f, x = -23.9f + 47.8f * t;
		all.push_back(heap(x, 6.4f, 18.1f, 18.3f + 3.0f * std::pow(std::sin(3.1415927f * t) + 1e-6f, 0.7f), 1.9f * static_cast<float>(i)));
	}
	b.use(coal);
	b.loose = true; // (its uneven top would shade itself)
	b.skin(all, true, true, 0.5f);
	b.loose = false;
	for (int kind = 0; kind < 3; ++kind)
	{
		b.use({ 0.22f + 0.06f * static_cast<float>(kind), 0.35f + 0.08f * static_cast<float>(kind), 0.42f + 0.08f * static_cast<float>(kind), 0.25f, 0.1f });
		b.stamps.clear();
		for (int i = kind; i < 48; i += 3)
		{
			const float t = 0.04f + 0.92f * std::fmod(static_cast<float>(i) * 0.618f, 1.0f), s = std::fmod(static_cast<float>(i) * 0.377f + 0.1f, 1.0f), x = -23.9f + 47.8f * t, y = 5.4f * (1.0f - 2.0f * s);
			const float mid = 18.3f + 3.0f * std::pow(std::sin(3.1415927f * t), 0.7f), z = 18.1f + (mid - 18.1f) * std::pow(std::cos(y / 6.4f * 1.5707963f), 0.8f);
			b.stamps.push_back({ b.part, { x, y, z }, (i & 1) != 0 });
		}
		const float k = 0.75f + 0.18f * static_cast<float>(kind);
		b.block({ { { -0.9f * k, -0.5f * k, -0.4f }, { 0.5f * k, -0.8f * k, -0.4f }, { 0.9f * k, 0.3f * k, -0.4f }, { -0.2f * k, 0.8f * k, -0.4f } }, { { -0.4f * k, -0.3f * k, 0.5f * k }, { 0.4f * k, -0.4f * k, 0.45f * k }, { 0.45f * k, 0.2f * k, 0.55f * k }, { -0.1f * k, 0.35f * k, 0.6f * k } } });
	}
}

// A riveted tank with bands round it, a dome and a walk with rails on top.
void tankCar(Builder &b)
{
	const Tint black = { 0.25f, 0.25f, 0.285f, 0.42f, 0.2f, Sheet, 0.0f, 0.0f, 0.0f, 0.0f, 0.25f }, band = paint(0.39f, 0.39f, 0.44f, 0.3f, 0.45f), pale = paint(0.42f, 0.42f, 0.50f, 0.25f, 0.5f);
	const float z = 12.35f, r = 7.9f;
	b.on("HULL", "CHASSIS");
	wagonBed(b);
	b.use(kSill); // saddles
	for (float x : { -17.4f, 17.4f })
		b.block({ rectAt(x - 2.6f, x + 2.6f, -4.8f, 4.8f, 4.6f), rectAt(x - 1.6f, x + 1.6f, -6.6f, 6.6f, 7.8f) });
	b.box(-22.0f, 22.0f, -3.4f, 3.4f, 4.5f, 5.2f, 0.1f);
	b.use(black);
	b.turned({ -27.4f, 0.0f, z }, { 27.4f, 0.0f, z }, { { 0.0f, 0.0f }, { 0.008f, r * 0.42f }, { 0.03f, r * 0.76f }, { 0.062f, r * 0.94f }, { 0.095f, r }, { 0.27f, r }, { 0.43f, r }, { 0.57f, r }, { 0.73f, r }, { 0.905f, r }, { 0.938f, r * 0.94f }, { 0.97f, r * 0.76f }, { 0.992f, r * 0.42f }, { 1.0f, 0.0f } }, 24, false);
	b.use(band);
	for (float x : { -22.6f, -4.3f, 4.0f, 22.6f })
		b.turned({ x - 0.45f, 0.0f, z }, { x + 0.45f, 0.0f, z }, { { 0.0f, r }, { 0.1f, r + 0.28f }, { 0.9f, r + 0.28f }, { 1.0f, r } }, 24, false);
	for (float x : { -13.5f, 13.5f })
		b.turned({ x - 0.18f, 0.0f, z }, { x + 0.18f, 0.0f, z }, { { 0.0f, r }, { 0.1f, r + 0.14f }, { 0.9f, r + 0.14f }, { 1.0f, r } }, 24, false);
	b.use(pale); // the dome with its lid
	b.turned({ -0.15f, 0.0f, 19.3f }, { -0.15f, 0.0f, 22.7f }, { { 0.0f, 4.1f }, { 0.15f, 3.9f }, { 0.62f, 3.9f }, { 0.64f, 4.15f }, { 0.8f, 4.15f }, { 0.95f, 3.4f }, { 1.0f, 1.4f } }, 16);
	b.use(band);
	b.turned({ 1.4f, 0.9f, 22.3f }, { 1.4f, 0.9f, 23.2f }, { { 0.0f, 0.5f }, { 1.0f, 0.4f } }, 8);
	b.box(-2.8f, 1.0f, -1.8f, -1.2f, 22.3f, 22.75f, 0.08f);
	b.use(kDullTin, true); // the walk on both sides of it
	for (float s : { 1.0f, -1.0f })
	{
		const float x0 = s > 0.0f ? 4.3f : -24.0f, x1 = s > 0.0f ? 24.0f : -4.3f;
		b.use(kOldPlank);
		b.box(x0, x1, -1.5f, 1.5f, 20.15f, 20.4f, 0.05f);
		b.use(kDullTin, true);
		b.box(x0, x1, 1.45f, 1.65f, 22.25f, 22.45f);
		b.box(x0, x1, 1.48f, 1.62f, 21.3f, 21.45f);
		row(b, { (x1 - x0) / 6.0f, 0.0f, 0.0f }, 7, [&] { b.box(x0 - 0.12f, x0 + 0.12f, 1.43f, 1.67f, 20.1f, 22.4f); });
	}
	// Ladders: up the right-hand side to the dome, and at each end.
	const Tint iron = { 0.20f, 0.11f, 0.11f, 0.7f, 0.3f };
	b.use(iron, true);
	const Ring way = { { 0.0f, 8.2f, 4.2f }, { 0.0f, 8.4f, 12.3f }, { 0.0f, 7.4f, 16.4f }, { 0.0f, 4.7f, 19.3f } };
	for (size_t i = 0; i + 1 < way.size(); ++i)
		for (float x : { -1.1f, 1.1f })
			b.rod(way[i] + kFore * x, way[i + 1] + kFore * x, 0.17f, 4);
	row(b, { 0.0f, 0.04f, 1.6f }, 5, [&] { b.rod({ -1.1f, 8.22f, 5.0f }, { 1.1f, 8.22f, 5.0f }, 0.12f, 4); });
	row(b, { 0.0f, -0.95f, 1.45f }, 3, [&] { b.rod({ -1.1f, 7.7f, 15.2f }, { 1.1f, 7.7f, 15.2f }, 0.12f, 4); });
	for (float s : { 1.0f, -1.0f })
	{
		b.use(iron);
		const V3 at[3] = { { s * 25.6f, 3.6f * s, 4.6f }, { s * 27.3f, 3.6f * s, 11.0f }, { s * 25.0f, 3.6f * s, 18.6f } };
		for (int i = 0; i < 2; ++i)
		{
			for (float y : { -1.0f, 1.0f })
				b.rod(at[i] + kLeft * y, at[i + 1] + kLeft * y, 0.16f, 4);
			row(b, (at[i + 1] - at[i]) * 0.25f, 4, [&] { b.rod(at[i] + kLeft * -1.0f + (at[i + 1] - at[i]) * 0.12f, at[i] + kLeft + (at[i + 1] - at[i]) * 0.12f, 0.12f, 4); });
		}
	}
	b.use({ 0.74f, 0.72f, 0.70f, 0.7f });
	for (float s : { 1.0f, -1.0f })
		for (int i = 0; i < 2; ++i)
			b.plaque({ 13.5f, s * (r + 0.02f), z + (i ? -1.6f : 1.0f) }, s > 0.0f ? kOnLeft : kFore, kUp, 5.6f - 1.8f * static_cast<float>(i), i ? 0.5f : 1.3f, 0.1f);
}

// The guard's van: red boards, a porch at each end, a lookout on its roof with a fan.
void caboose(Builder &b)
{
	const Tint red = { 0.32f, 0.09f, 0.085f, 0.7f, 0.0f, Wood }, roof = paint(0.50f, 0.15f, 0.125f, 0.42f, 0.6f), edge = paint(0.70f, 0.30f, 0.21f, 0.2f, 0.6f), cream = { 0.76f, 0.66f, 0.55f, 0.75f, 0.0f, Wood }, iron = paint(0.30f, 0.33f, 0.28f, 0.3f, 0.6f), step = paint(0.25f, 0.28f, 0.24f, 0.35f, 0.7f);
	b.on("HULL", "CHASSIS");
	wagonBed(b);
	b.use(red);
	b.box(-16.2f, 16.2f, -6.6f, 6.6f, 4.8f, 16.8f);
	b.use(cream);
	b.box(-16.3f, 16.3f, -6.7f, 6.7f, 12.4f, 16.2f);
	b.use(edge, true); // battens
	b.box(-16.4f, 16.4f, 6.65f, 6.95f, 12.1f, 12.6f, 0.05f);
	b.box(-16.4f, 16.4f, 6.55f, 6.85f, 4.7f, 5.3f, 0.05f);
	b.use(red, true);
	for (float x : { -16.0f, 16.0f })
		b.box(x - 0.35f, x + 0.35f, 6.3f, 6.9f, 4.8f, 16.4f, 0.06f);
	b.use(paint(0.30f, 0.065f, 0.06f, 0.2f, 0.7f), true); // seams of the boards
	row(b, { -2.7f, 0.0f, 0.0f }, 11, [&] { b.box(13.4f, 13.55f, 6.55f, 6.68f, 5.3f, 12.1f); });
	b.use({ 0.74f, 0.64f, 0.55f, 0.7f });
	letters(b, 6.8f, 6.72f, 9.9f, 1.8f, "HP 8036");
	const Tint pale = { 0.22f, 0.25f, 0.30f, 0.1f }, trim = paint(0.17f, 0.16f, 0.18f, 0.1f, 0.6f);
	auto window = [&](V3 at, V3 right, float w, float h) {
		const V3 r = unit(right) * (w * 0.5f), u = kUp * (h * 0.5f), n = unit(cross(right, kUp));
		pane(b, { at - r - u, at + r - u, at + r + u, at - r + u }, trim, 0.28f, 0.16f, pale);
		b.tint = trim;
		b.plaque(at + n * 0.2f, right, kUp, 0.2f, h, 0.1f);
		b.plaque(at + n * 0.2f, right, kUp, w, 0.2f, 0.1f);
	};
	b.use(cream, true);
	row(b, { -23.8f, 0.0f, 0.0f }, 2, [&] { window({ 11.9f, 6.7f, 14.2f }, kOnLeft, 3.3f, 2.7f); });
	// Roofs: a shallow pitch with an eave all round, the lookout's above it.
	auto tent = [&](float x, float w, float low, float high) {
		b.use(roof);
		const Line half = { { w, low }, { w, low + 0.45f }, { 0.0f, high }, }, under = { { w - 0.1f, low - 0.05f } };
		b.block({ bay(-x, half), bay(x, half) });
		b.use(edge, true);
		b.box(-x - 0.1f, x + 0.1f, w - 0.25f, w + 0.15f, low - 0.15f, low + 0.5f, 0.06f);
		const V3 a = { 0.0f, 0.0f, high }, c = { 0.0f, w, low + 0.45f };
		for (float t : { 0.38f, 0.72f }) // rolled seams along it
		{
			const V3 p = a + (c - a) * t;
			b.box(-x, x, p.y - 0.14f, p.y + 0.14f, p.z - 0.1f, p.z + 0.22f);
		}
		b.use(edge);
		b.box(-x - 0.15f, x + 0.15f, -0.45f, 0.45f, high - 0.25f, high + 0.15f, 0.08f);
	};
	tent(21.2f, 8.5f, 16.2f, 19.0f);
	b.use(red);
	b.block({ rectAt(-6.6f, 6.5f, -5.9f, 5.9f, 16.6f), rectAt(-6.6f, 6.5f, -5.9f, 5.9f, 21.6f) });
	b.use(red, true);
	row(b, { -8.7f, 0.0f, 0.0f }, 2, [&] { window({ 4.3f, 5.9f, 19.9f }, kOnLeft, 1.6f, 2.2f); });
	b.use(red);
	for (float s : { 1.0f, -1.0f })
		row(b, { 0.0f, 5.4f * s, 0.0f }, 2, [&] { window({ s > 0.0f ? 6.5f : -6.6f, -2.7f * s, 20.2f }, s > 0.0f ? kOnFront : kOnBack, 2.3f, 1.9f); });
	tent(8.4f, 8.55f, 21.1f, 23.4f);
	b.use(kBlack);
	b.turned({ 3.2f, 0.0f, 22.4f }, { 3.2f, 0.0f, 24.2f }, { { 0.0f, 2.7f }, { 0.8f, 2.7f }, { 0.85f, 2.95f }, { 1.0f, 2.95f }, { 1.0f, 2.5f }, { 0.5f, 2.4f }, { 0.5f, 0.0f } }, 14, false);
	b.use(kIron); // a stove's pipe
	b.turned({ -12.0f, 3.6f, 17.0f }, { -12.0f, 3.6f, 21.0f }, { { 0.0f, 0.5f }, { 0.78f, 0.5f }, { 0.8f, 0.9f }, { 0.95f, 0.8f }, { 1.0f, 0.2f } }, 9);
	// The porches: a floor of tread plate, posts, rails, steps on both sides, doors.
	for (float s : { 1.0f, -1.0f })
	{
		auto slab = [&](float a, float c, float y0, float y1, float z0, float z1, float bevel = 0.0f) { b.box(std::min(a, c) * 1.0f, std::max(a, c), y0, y1, z0, z1, bevel); };
		b.use(step);
		slab(s * 16.0f, s * 21.2f, -7.0f, 7.0f, 4.9f, 5.4f, 0.08f);
		b.use(iron, true);
		slab(s * 20.6f, s * 21.0f, 6.5f, 6.9f, 5.3f, 16.4f, 0.05f);
		slab(s * 20.7f, s * 20.95f, 0.9f, 6.7f, 8.9f, 9.2f);
		slab(s * 20.7f, s * 20.95f, 0.9f, 6.7f, 7.0f, 7.2f);
		row(b, { 0.0f, 1.45f, 0.0f }, 5, [&] { slab(s * 20.73f, s * 20.93f, 0.8f, 1.0f, 5.3f, 9.0f); });
		b.use(step, true);
		for (int i = 0; i < 4; ++i)
		{
			const float k = static_cast<float>(i);
			slab(s * 16.9f, s * 20.6f, 6.9f + 0.72f * k, 7.75f + 0.72f * k, 4.6f - 1.1f * k, 4.85f - 1.1f * k, 0.04f);
		}
		for (float x : { 16.7f, 20.7f })
			b.block({ { { s * x - 0.12f, 6.9f, 3.6f }, { s * x + 0.12f, 6.9f, 3.6f }, { s * x + 0.12f, 6.9f, 5.0f }, { s * x - 0.12f, 6.9f, 5.0f } }, { { s * x - 0.12f, 9.8f, 1.0f }, { s * x + 0.12f, 9.8f, 1.0f }, { s * x + 0.12f, 9.8f, 1.7f }, { s * x - 0.12f, 9.8f, 1.7f } } });
		const V3 right = s > 0.0f ? kOnFront : kOnBack;
		b.use(trim);
		b.plaque({ s * 16.2f, 0.0f, 9.8f }, right, kUp, 3.9f, 8.8f, 0.2f, 0.06f);
		b.use(paint(0.42f, 0.44f, 0.43f, 0.15f, 0.6f));
		b.plaque({ s * 16.4f, 0.0f, 9.7f }, right, kUp, 3.3f, 8.2f, 0.12f, 0.05f);
		b.use(pale);
		b.plaque({ s * 16.52f, 0.0f, 11.3f }, right, kUp, 2.3f, 3.6f, 0.05f);
		b.use(cream);
		for (float y : { -4.4f, 4.4f })
			window({ s * 16.3f, y, 14.2f }, right, 1.8f, 2.0f);
		b.use(kRed); // lamps
		for (float y : { -6.2f, 6.2f })
			b.turned({ s * 21.0f, y, 14.6f }, { s * 21.5f, y, 14.6f }, { { 0.0f, 0.5f }, { 1.0f, 0.45f } }, 8);
	}
	b.on("FAN", "MESH04");
	b.use(kWhiteTin);
	b.turned({ 3.2f, 0.0f, 23.75f }, { 3.2f, 0.0f, 24.25f }, { { 0.0f, 0.5f }, { 1.0f, 0.35f } }, 8);
	for (int i = 0; i < 4; ++i)
	{
		b.aim({ 3.2f, 0.0f, 24.0f }, 0.0f, 90.0f * static_cast<float>(i), 14.0f);
		b.plate({ { 0.3f, -0.25f }, { 2.0f, -0.75f }, { 2.25f, 0.0f }, { 2.0f, 0.75f }, { 0.3f, 0.25f } }, -0.06f, 0.06f);
	}
	b.level();
}

// The big steam engine: a smooth casing over its front half, a red line along it.
void steamEngine(Builder &b)
{
	const Tint shell = { 0.44f, 0.46f, 0.41f, 0.45f, 0.25f, Sheet, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f }, dark = { 0.225f, 0.255f, 0.235f, 0.5f, 0.25f, Sheet, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f }, red = paint(0.78f, 0.06f, 0.045f, 0.05f, 0.4f), white = paint(0.80f, 0.79f, 0.74f, 0.08f, 0.5f), frame = paint(0.12f, 0.165f, 0.175f, 0.2f, 0.6f), blue = paint(0.22f, 0.27f, 0.36f, 0.15f, 0.35f), steel = paint(0.50f, 0.50f, 0.48f, 0.15f, 0.35f);
	b.on("HULL", "NGON02");
	b.use(frame);
	b.box(-37.0f, 31.0f, -4.6f, 4.6f, 5.2f, 9.6f, 0.2f);
	b.box(-20.0f, 28.0f, -3.4f, 3.4f, 3.0f, 5.4f, 0.2f);
	// Boiler, then the casing over its front end down to the nose.
	const Line barrel = { { 6.6f, 9.0f }, { 7.55f, 11.0f }, { 7.6f, 17.4f }, { 6.0f, 20.4f }, { 3.4f, 22.4f }, { 0.0f, 23.0f } };
	auto shrunk = [](const Line &l, float k, float z) { Line o; for (P2 p : l) o.push_back({ p.x * k, z + (p.y - z) * k }); return o; };
	b.use(shell);
	b.skin({ bay(-25.6f, barrel), bay(-13.0f, barrel), bay(-1.0f, barrel), bay(9.0f, barrel) }, true, true, 0.5f);
	const Line hood = { { 7.0f, 9.0f }, { 7.95f, 11.0f }, { 8.0f, 17.8f }, { 6.6f, 21.2f }, { 3.8f, 23.4f }, { 0.0f, 24.0f } };
	b.skin({ bay(8.2f, hood), bay(18.0f, hood), bay(26.6f, hood), bay(30.2f, shrunk(hood, 0.92f, 14.6f)), bay(33.0f, shrunk(hood, 0.70f, 15.2f)), bay(34.4f, shrunk(hood, 0.46f, 15.6f)) }, true, true, 0.5f);
	b.use(dark); // hoops round the boiler, a rim where the casing begins
	for (float x : { -21.0f, -8.0f, 4.0f })
		b.skin({ bay(x - 0.35f, shrunk(barrel, 1.018f, 16.0f)), bay(x + 0.35f, shrunk(barrel, 1.018f, 16.0f)) }, true, true, 0.5f);
	b.skin({ bay(7.9f, shrunk(hood, 1.012f, 16.5f)), bay(8.7f, shrunk(hood, 1.012f, 16.5f)) }, true, true, 0.5f);
	b.use(red, true);
	b.box(-25.6f, 8.3f, 7.5f, 7.74f, 13.2f, 16.0f);
	b.block({ { { 8.3f, 7.9f, 13.2f }, { 8.3f, 8.14f, 13.2f }, { 8.3f, 8.14f, 16.0f }, { 8.3f, 7.9f, 16.0f } }, { { 26.6f, 7.9f, 13.2f }, { 26.6f, 8.14f, 13.2f }, { 26.6f, 8.14f, 16.0f }, { 26.6f, 7.9f, 16.0f } }, { { 30.3f, 7.28f, 13.2f }, { 30.3f, 7.52f, 13.2f }, { 30.3f, 7.52f, 16.0f }, { 30.3f, 7.28f, 16.0f } } });
	b.use(white, true);
	for (float z : { 12.8f, 16.0f })
	{
		b.box(-25.6f, 8.3f, 7.5f, 7.8f, z, z + 0.4f);
		b.block({ { { 8.3f, 7.9f, z }, { 8.3f, 8.2f, z }, { 8.3f, 8.2f, z + 0.4f }, { 8.3f, 7.9f, z + 0.4f } }, { { 26.6f, 7.9f, z }, { 26.6f, 8.2f, z }, { 26.6f, 8.2f, z + 0.4f }, { 26.6f, 7.9f, z + 0.4f } }, { { 30.3f, 7.28f, z }, { 30.3f, 7.58f, z }, { 30.3f, 7.58f, z + 0.4f }, { 30.3f, 7.28f, z + 0.4f } } });
	}
	b.use(steel, true); // a handrail
	b.rod({ -25.0f, 7.3f, 19.0f }, { 7.8f, 7.3f, 19.0f }, 0.16f, 5);
	row(b, { 8.0f, 0.0f, 0.0f }, 5, [&] { b.rod({ -24.6f, 6.6f, 18.9f }, { -24.6f, 7.4f, 19.0f }, 0.13f, 4); });
	// Chimney and domes, louvres before the cab, a bell.
	b.use(dark);
	b.turned({ 19.3f, 0.0f, 22.8f }, { 19.3f, 0.0f, 25.4f }, { { 0.0f, 3.0f }, { 0.35f, 2.2f }, { 0.8f, 1.9f }, { 0.85f, 2.3f }, { 1.0f, 2.3f }, { 1.0f, 1.6f }, { 0.3f, 1.5f } }, 14, false);
	for (float x : { 0.5f, -15.7f })
		b.turned({ x, 0.0f, 21.9f }, { x, 0.0f, 25.2f }, { { 0.0f, 2.8f }, { 0.3f, 2.2f }, { 0.72f, 2.0f }, { 0.76f, 2.3f }, { 1.0f, 2.2f }, { 1.0f, 1.4f }, { 0.4f, 1.3f } }, 12, false);
	b.use(kBore);
	for (float x : { 19.3f, 0.5f, -15.7f })
		b.turned({ x, 0.0f, 23.5f }, { x, 0.0f, 24.3f }, { { 0.0f, 1.5f }, { 1.0f, 1.48f } }, 12);
	b.use(shell);
	row(b, { -1.35f, 0.0f, 0.0f }, 5, [&] { b.skin({ bay(-19.6f, shrunk(barrel, 1.03f, 16.0f)), bay(-20.2f, shrunk(barrel, 1.03f, 16.0f)) }, true, true, 0.5f); });
	b.use(kBronze);
	b.turned({ -7.6f, 0.0f, 23.0f }, { -7.6f, 0.0f, 25.0f }, { { 0.0f, 0.3f }, { 0.25f, 0.3f }, { 0.3f, 1.0f }, { 0.75f, 0.7f }, { 1.0f, 0.15f } }, 10);
	b.rod({ -11.4f, 1.0f, 22.6f }, { -11.4f, 1.0f, 24.8f }, 0.22f, 6);
	// The lamp in its ring, and the plough that clears the rails.
	b.use(kBlack);
	b.turned({ 32.6f, 0.0f, 15.65f }, { 35.4f, 0.0f, 15.65f }, { { 0.0f, 3.7f }, { 0.5f, 3.5f }, { 0.6f, 2.9f }, { 1.0f, 2.8f }, { 1.0f, 2.3f } }, 18, false);
	b.use(kLamp);
	b.turned({ 34.6f, 0.0f, 15.65f }, { 35.7f, 0.0f, 15.65f }, { { 0.0f, 2.45f }, { 0.6f, 2.2f }, { 1.0f, 0.0f } }, 16, false);
	b.use(kChromed);
	b.rod({ 35.4f, -2.4f, 15.65f }, { 35.4f, 2.4f, 15.65f }, 0.12f, 4);
	b.use(frame);
	b.box(29.6f, 32.2f, -7.6f, 7.6f, 7.6f, 9.4f, 0.15f);
	b.use(steel);
	for (int i = -6; i <= 6; ++i)
	{
		const float y = 1.12f * static_cast<float>(i), far = 37.2f - 0.62f * std::fabs(static_cast<float>(i));
		b.block({ { { 31.8f, y * 0.92f - 0.36f, 8.7f }, { 32.6f, y * 0.92f - 0.36f, 8.7f }, { 32.6f, y * 0.92f + 0.36f, 8.7f }, { 31.8f, y * 0.92f + 0.36f, 8.7f } }, { { far - 0.8f, y - 0.36f, 0.9f }, { far, y - 0.36f, 0.9f }, { far, y + 0.36f, 0.9f }, { far - 0.8f, y + 0.36f, 0.9f } } });
	}
	b.use(steel, true);
	b.block({ { { 37.3f, 0.0f, 0.7f }, { 36.4f, 0.0f, 0.7f }, { 32.6f, 7.4f, 0.7f }, { 33.6f, 7.4f, 0.7f } }, { { 37.2f, 0.0f, 1.5f }, { 36.3f, 0.0f, 1.5f }, { 32.5f, 7.4f, 1.5f }, { 33.5f, 7.4f, 1.5f } } });
	// Cylinders and all that moves the wheels.
	b.use(blue, true);
	b.turned({ 31.2f, 8.3f, 7.4f }, { 21.4f, 8.3f, 7.4f }, { { 0.0f, 1.4f }, { 0.02f, 2.3f }, { 0.12f, 2.3f }, { 0.13f, 2.05f }, { 0.87f, 2.05f }, { 0.88f, 2.3f }, { 0.98f, 2.3f }, { 1.0f, 1.4f } }, 14);
	b.turned({ 30.4f, 8.5f, 10.5f }, { 22.2f, 8.5f, 10.5f }, { { 0.0f, 0.7f }, { 0.03f, 1.05f }, { 0.97f, 1.05f }, { 1.0f, 0.7f } }, 12);
	b.use(steel, true);
	b.rod({ 21.6f, 8.3f, 7.4f }, { 14.8f, 8.3f, 7.0f }, 0.35f, 6);
	b.box(13.6f, 16.0f, 7.7f, 8.9f, 6.2f, 7.9f, 0.15f);
	b.box(13.0f, 21.2f, 7.9f, 8.7f, 8.1f, 8.5f, 0.06f);
	arm(b, { 14.8f, 8.15f, 7.0f }, { 0.3f, 8.15f, 5.7f }, 0.9f, 1.1f, 0.45f);
	b.box(-12.0f, 12.0f, 7.35f, 7.85f, 5.2f, 6.2f, 0.12f);
	b.use(steel, true);
	for (float x : { 10.9f, 0.3f, -11.0f })
		b.turned({ x, 7.0f, 5.7f }, { x, 8.5f, 5.7f }, { { 0.0f, 0.75f }, { 0.8f, 0.75f }, { 0.82f, 0.5f }, { 1.0f, 0.5f } }, 8);
	b.use(frame, true); // a running board over the wheels
	b.box(-25.6f, 21.0f, 4.6f, 8.2f, 9.3f, 9.8f, 0.08f);
	b.box(-26.0f, -19.0f, 4.6f, 6.4f, 6.6f, 9.4f, 0.1f);
	// The cab.
	const Tint blind = { 0.52f, 0.42f, 0.32f, 0.8f, 0.0f, Wood };
	b.use(dark);
	b.box(-38.6f, -25.6f, -8.0f, 8.0f, 9.2f, 20.4f);
	auto cabWindow = [&](V3 at, V3 right, float w, float h) {
		const V3 r = unit(right) * (w * 0.5f), u = kUp * (h * 0.5f), n = unit(cross(right, kUp));
		pane(b, { at - r - u, at + r - u, at + r + u, at - r + u }, white, 0.4f, 0.22f, blind);
		b.tint = white;
		b.plaque(at + n * 0.25f, right, kUp, 0.4f, h, 0.12f);
	};
	b.use(dark, true);
	cabWindow({ -32.6f, 8.0f, 14.7f }, kOnLeft, 8.2f, 5.0f);
	b.use(dark);
	cabWindow({ -38.6f, 0.0f, 14.7f }, kOnBack, 8.6f, 5.0f);
	b.use(dark);
	const Line roof = { { 10.5f, 19.0f }, { 10.6f, 19.9f }, { 6.2f, 23.3f }, { 0.0f, 24.3f } };
	b.block({ bay(-39.0f, roof), bay(-24.9f, roof) });
	b.use(shell);
	b.block({ bay(-39.15f, shrunk(roof, 1.01f, 20.0f)), bay(-38.4f, shrunk(roof, 1.01f, 20.0f)) });
	b.block({ bay(-25.5f, shrunk(roof, 1.01f, 20.0f)), bay(-24.75f, shrunk(roof, 1.01f, 20.0f)) });
	b.use(frame);
	b.box(-35.0f, -29.0f, -2.6f, 2.6f, 24.0f, 24.9f, 0.15f);
	b.use(kIron, true); // ladders under the doors
	for (float x : { -34.6f, -31.6f })
		b.rod({ x, 8.1f, 2.6f }, { x, 8.1f, 10.6f }, 0.18f, 4);
	row(b, { 0.0f, 0.0f, 1.5f }, 5, [&] { b.rod({ -34.6f, 8.1f, 3.2f }, { -31.6f, 8.1f, 3.2f }, 0.14f, 4); });
	coupler(b, -39.8f, 3.8f, -1.0f, kBogieRust);
	b.use(kBogieRust);
	b.box(-37.4f, -30.0f, -1.4f, 1.4f, 3.0f, 5.4f, 0.15f);

	// Wheels: three pairs of spoked drivers, small ones before and behind.
	const Tint rim = paint(0.68f, 0.68f, 0.62f, 0.15f, 0.4f), spoke = paint(0.33f, 0.33f, 0.31f, 0.2f, 0.5f);
	const float r = 4.35f;
	b.stamps.clear();
	for (float x : { 10.9f, 0.3f, -11.0f })
		for (float s : { 1.0f, -1.0f })
			b.stamps.push_back({ b.part, { x, s * 6.4f, r }, s < 0.0f });
	b.tint = rim;
	b.turned({ 0.0f, -0.6f, 0.0f }, { 0.0f, 0.6f, 0.0f }, { { 0.0f, r * 0.8f }, { 0.0f, r * 1.03f }, { 0.25f, r * 1.03f }, { 0.28f, r }, { 1.0f, r * 0.99f }, { 1.0f, r * 0.82f }, { 0.7f, r * 0.80f } }, 20, false);
	b.tint = kBore;
	b.turned({ 0.0f, -0.4f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { { 0.0f, r * 0.85f }, { 1.0f, r * 0.85f } }, 16);
	b.tint = spoke;
	b.turned({ 0.0f, -0.5f, 0.0f }, { 0.0f, 0.75f, 0.0f }, { { 0.0f, r * 0.24f }, { 1.0f, r * 0.22f } }, 10);
	for (int i = 0; i < 10; ++i)
	{
		const float a = 0.6283185f * static_cast<float>(i);
		const V3 out = { std::cos(a), 0.0f, std::sin(a) }, over = { -out.z * 0.32f, 0.0f, out.x * 0.32f }, p = out * (r * 0.2f), q = out * (r * 0.83f);
		b.block({ { p - over, p + over, p + over + kLeft * 0.42f, p - over + kLeft * 0.42f }, { q - over * 0.7f, q + over * 0.7f, q + over * 0.7f + kLeft * 0.38f, q - over * 0.7f + kLeft * 0.38f } });
	}
	b.stamps.clear();
	for (float x : { 28.4f, 19.4f, -21.0f, -27.6f })
		for (float s : { 1.0f, -1.0f })
			b.stamps.push_back({ b.part, { x, s * 6.4f, 2.6f }, s < 0.0f });
	railWheel(b, 2.6f, rim);
}

// ---- the train that carries a rocket ------------------------------------------------------------

const Tint kBogieBrown = { 0.20f, 0.155f, 0.135f, 0.75f, 0.2f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.35f }, kWheelBrown = { 0.26f, 0.21f, 0.185f, 0.5f, 0.6f };

// A low wagon with a well in its deck, dx along the train.
void flatWagon(Builder &b, const char *joint, float dx, bool fine)
{
	// (a whole train at once does without the finest edges)
	auto box = [&](float x0, float x1, float y0, float y1, float z0, float z1, float bevel = 0.0f) { b.box(x0, x1, y0, y1, z0, z1, fine ? bevel : 0.0f); };
	const Tint green = paint(0.245f, 0.34f, 0.32f, 0.32f, 0.6f), dark = paint(0.135f, 0.185f, 0.18f, 0.35f, 0.75f), pale = paint(0.36f, 0.47f, 0.445f, 0.25f, 0.6f);
	b.on("FLAT", joint);
	b.use(kBogieBrown);
	box(dx - 27.6f, dx + 27.6f, -3.0f, 3.0f, 2.6f, 4.8f, 0.12f);
	b.use(green);
	b.slab({ { dx - 28.4f, 4.7f }, { dx - 11.0f, 4.7f }, { dx - 10.2f, 2.9f }, { dx + 10.2f, 2.9f }, { dx + 11.0f, 4.7f }, { dx + 28.4f, 4.7f }, { dx + 28.4f, 7.0f }, { dx + 11.4f, 7.0f }, { dx + 9.6f, 4.9f }, { dx - 9.6f, 4.9f }, { dx - 11.4f, 7.0f }, { dx - 28.4f, 7.0f } }, -7.3f, 7.3f, 0.1f);
	b.use(pale, true); // rims along the deck
	for (float s : { 1.0f, -1.0f })
		box(dx + (s > 0.0f ? 11.2f : -28.6f), dx + (s > 0.0f ? 28.6f : -11.2f), 7.0f, 7.7f, 6.1f, 7.6f, 0.1f);
	box(dx - 9.8f, dx + 9.8f, 7.0f, 7.6f, 4.1f, 5.5f, 0.1f);
	b.use(paint(0.62f, 0.50f, 0.20f, 0.35f, 0.7f), true); // a yellow line under them
	for (float s : { 1.0f, -1.0f })
		box(dx + (s > 0.0f ? 11.4f : -28.4f), dx + (s > 0.0f ? 28.4f : -11.4f), 7.2f, 7.5f, 4.75f, 5.15f);
	box(dx - 9.8f, dx + 9.8f, 7.2f, 7.45f, 2.95f, 3.35f);
	b.use(pale);
	for (float s : { 1.0f, -1.0f })
	{
		box(dx + s * 28.35f - 0.35f, dx + s * 28.35f + 0.35f, -7.5f, 7.5f, 4.8f, 7.6f, 0.1f);
		b.use(fine ? dark : green); // ridges across, to keep what stands on it from slipping
		row(b, { s * 1.62f, 0.0f, 0.0f }, 10, [&] { box(dx + s * 12.4f - 0.36f, dx + s * 12.4f + 0.36f, -6.9f, 6.9f, 6.95f, 7.25f); });
		b.use(pale);
	}
	b.use(fine ? dark : green);
	row(b, { 1.62f, 0.0f, 0.0f }, 12, [&] { box(dx - 9.27f, dx - 8.55f, -6.9f, 6.9f, 4.85f, 5.15f); });
	b.use(kIron, true); // rings to lash loads to
	for (float x : { -25.0f, -16.0f, 16.0f, 25.0f })
		box(dx + x - 0.6f, dx + x + 0.6f, 7.6f, 8.0f, 5.4f, 6.4f, 0.1f);
	for (float s : { 1.0f, -1.0f })
		coupler(b, dx + s * 31.6f, 3.9f, s, kBogieBrown);
	bogies(b, { { dx + 14.8f, dx + 21.4f }, { dx - 21.4f, dx - 14.8f } }, 2.3f, 4.6f, kBogieBrown, kWheelBrown, b.part, false);
}
// Its electric engine: rounded at the front, a cream band of windows.
void railCar(Builder &b)
{
	const Tint brown = paint(0.345f, 0.155f, 0.13f, 0.42f, 0.6f), roof = paint(0.44f, 0.20f, 0.165f, 0.5f, 0.65f), cream = paint(0.74f, 0.66f, 0.56f, 0.25f, 0.6f), trim = paint(0.17f, 0.17f, 0.19f, 0.1f, 0.6f);
	const Tint glass = { 0.13f, 0.18f, 0.24f, 0.07f };
	b.on("HULL", "CHASSIS");
	b.use(kSill);
	b.box(66.0f, 98.0f, -5.0f, 5.0f, 2.4f, 4.6f);
	b.box(57.0f, 111.0f, -2.0f, 2.0f, 3.0f, 4.6f);
	// A plan with rounded ends; walls in three bands, then the roof drawn in.
	auto plan = [](float in, float z) {
		Ring r;
		const Line half = { { 57.4f, 0.0f }, { 58.6f, 4.6f }, { 60.4f, 7.4f }, { 107.0f, 7.4f }, { 110.4f, 5.6f }, { 111.8f, 3.0f }, { 112.2f, 0.0f } };
		for (auto p = half.rbegin(); p != half.rend(); ++p)
			r.push_back({ 85.0f + (p->x - 85.0f) * (1.0f - in * 0.05f), std::max(p->y - in, 0.0f), z });
		for (size_t i = 1; i + 1 < half.size(); ++i)
			r.push_back({ 85.0f + (half[i].x - 85.0f) * (1.0f - in * 0.05f), -std::max(half[i].y - in, 0.0f), z });
		return r;
	};
	b.use(brown);
	b.block({ plan(0.15f, 4.2f), plan(0.0f, 5.0f), plan(0.0f, 13.6f) }, true, false);
	b.use(cream);
	b.block({ plan(-0.1f, 13.5f), plan(-0.1f, 18.2f) });
	b.use(brown);
	b.block({ plan(-0.25f, 18.1f), plan(-0.25f, 19.1f), plan(1.0f, 20.6f), plan(3.4f, 21.9f), plan(5.4f, 22.3f) }, true, true);
	b.use(roof, true);
	b.box(61.0f, 107.0f, 1.6f, 2.0f, 21.9f, 22.45f);
	b.use(trim, true);
	b.box(60.6f, 106.8f, 7.35f, 7.62f, 13.1f, 13.6f);
	b.box(60.6f, 106.8f, 7.35f, 7.55f, 5.0f, 5.5f);
	b.use(cream, true); // six windows down each side
	const Quad one = { { 105.4f, 7.48f, 14.3f }, { 101.8f, 7.48f, 14.3f }, { 101.8f, 7.48f, 17.5f }, { 105.4f, 7.48f, 17.5f } };
	row(b, { -7.6f, 0.0f, 0.0f }, 6, [&] { pane(b, one, trim, 0.4f, 0.16f, glass); });
	b.use(trim, true); // louvres and a door between them
	row(b, { -9.6f, 0.0f, 0.0f }, 3, [&] { b.louvre({ 98.0f, 7.4f, 9.4f }, kOnLeft, kUp, 5.4f, 4.6f, 5, 0.18f); });
	b.use(brown, true);
	b.box(63.4f, 67.4f, 7.35f, 7.65f, 5.2f, 13.0f);
	b.use(cream);
	letters(b, 103.8f, 7.45f, 10.2f, 1.9f, "85");
	// Face: two panes, a lamp over them, bars, a buffer beam and a plough.
	auto face = [&](float y0, float y1, float z0, float z1) {
		auto x = [](float y) { return std::fabs(y) > 3.0f ? 111.8f - (std::fabs(y) - 3.0f) * 0.54f : 112.2f - std::fabs(y) * 0.133f; };
		return Quad{ { x(y0) + 0.1f, y0, z0 }, { x(y1) + 0.1f, y1, z0 }, { x(y1) + 0.1f, y1, z1 }, { x(y0) + 0.1f, y0, z1 } };
	};
	b.use(cream, true);
	pane(b, face(0.3f, 2.95f, 14.2f, 17.4f), trim, 0.3f, 0.16f, { 0.11f, 0.25f, 0.28f, 0.06f });
	pane(b, face(3.1f, 5.4f, 14.2f, 17.4f), trim, 0.3f, 0.16f, { 0.11f, 0.25f, 0.28f, 0.06f });
	b.use(kChromed, true);
	for (float z : { 11.8f, 10.4f, 9.0f })
	{
		plateOn(b, face(0.0f, 3.0f, z, z + 0.42f), 0.3f);
		plateOn(b, face(3.0f, 5.4f, z, z + 0.42f), 0.3f);
	}
	b.use(trim);
	b.turned({ 109.0f, 0.0f, 19.8f }, { 112.4f, 0.0f, 19.8f }, { { 0.0f, 1.3f }, { 0.9f, 1.5f }, { 1.0f, 1.5f }, { 1.0f, 1.2f } }, 14, false);
	b.use(kLamp);
	b.turned({ 111.9f, 0.0f, 19.8f }, { 112.7f, 0.0f, 19.8f }, { { 0.0f, 1.3f }, { 0.6f, 1.1f }, { 1.0f, 0.0f } }, 12, false);
	roundLamps(b, 112.0f, 4.0f, 7.4f, 0.7f);
	b.use(kDark);
	b.block({ { { 113.6f, -3.6f, 1.6f }, { 113.6f, 3.6f, 1.6f }, { 110.0f, 7.6f, 1.6f }, { 107.0f, 7.6f, 1.6f }, { 107.0f, -7.6f, 1.6f }, { 110.0f, -7.6f, 1.6f } }, { { 113.8f, -3.8f, 5.6f }, { 113.8f, 3.8f, 5.6f }, { 110.2f, 7.8f, 5.6f }, { 107.0f, 7.8f, 5.6f }, { 107.0f, -7.8f, 5.6f }, { 110.2f, -7.8f, 5.6f } } });
	b.use(cream);
	b.box(113.6f, 114.0f, -3.4f, 3.4f, 4.6f, 5.3f);
	row(b, { 0.0f, 1.3f, 0.0f }, 6, [&] { b.box(113.5f, 113.95f, -3.4f, -3.05f, 1.8f, 4.6f); });
	b.use(kIron, true);
	b.turned({ 113.0f, 2.4f, 6.4f }, { 114.4f, 2.4f, 6.4f }, { { 0.0f, 0.4f }, { 0.7f, 0.4f }, { 0.72f, 0.9f }, { 1.0f, 0.85f } }, 10);
	// On the roof: the fan's drum, two coolers, a pipe.
	b.use(paint(0.24f, 0.11f, 0.095f, 0.3f));
	b.turned({ 94.7f, 0.0f, 21.6f }, { 94.7f, 0.0f, 24.5f }, { { 0.0f, 2.8f }, { 0.8f, 2.8f }, { 0.84f, 3.0f }, { 1.0f, 3.0f }, { 1.0f, 2.5f }, { 0.6f, 2.4f }, { 0.6f, 0.0f } }, 14, false);
	b.use(paint(0.72f, 0.72f, 0.69f, 0.2f, 0.5f));
	for (float x : { 79.6f, 68.9f })
	{
		b.use(paint(0.72f, 0.72f, 0.69f, 0.2f, 0.5f));
		b.box(x - 3.2f, x + 3.2f, -2.3f, 2.3f, 22.0f, 23.6f);
		b.use(kGrille);
		b.louvre({ x, 0.0f, 23.6f }, kRight, kFore, 3.8f, 5.6f, 7, 0.14f);
	}
	b.use(kIron, true); // steps under the doors
	for (float z : { 1.8f, 3.4f })
		b.box(64.2f, 66.6f, 6.6f, 8.0f, z, z + 0.25f);
	coupler(b, 53.0f, 3.9f, -1.0f, kBogieRust);
	b.use(kBogieRust);
	b.box(55.4f, 58.0f, -1.4f, 1.4f, 3.0f, 4.8f);
	bogies(b, { { 100.4f, 105.6f, 110.6f }, { 61.8f, 67.0f, 72.2f } }, 2.1f, 4.6f, kBogieRust, { 0.34f, 0.25f, 0.20f, 0.5f, 0.6f }, b.part, false);
	b.on("PIPE", "STEAM02");
	b.use(kIron);
	b.turned({ 69.2f, 0.0f, 23.4f }, { 69.2f, 0.0f, 24.5f }, { { 0.0f, 0.45f }, { 1.0f, 0.42f } }, 7);
	b.on("FAN", "MESH03");
	b.use(kWhiteTin);
	b.turned({ 94.7f, 0.0f, 24.0f }, { 94.7f, 0.0f, 24.6f }, { { 0.0f, 0.5f }, { 1.0f, 0.35f } }, 8);
	for (int i = 0; i < 4; ++i)
	{
		b.aim({ 94.7f, 0.0f, 24.3f }, 0.0f, 90.0f * static_cast<float>(i) + 20.0f, 14.0f);
		b.plate({ { 0.3f, -0.25f }, { 2.0f, -0.75f }, { 2.3f, 0.0f }, { 2.0f, 0.75f }, { 0.3f, 0.25f } }, -0.06f, 0.06f);
	}
	b.level();
}
// The carrier: a grey underframe on eight pairs of wheels, a yellow beam that raises what lies on it.
void rocketWagon(Builder &b, bool loaded, bool fine)
{
	// (a whole train at once does without the finest edges)
	auto box = [&](float x0, float x1, float y0, float y1, float z0, float z1, float bevel = 0.0f) { b.box(x0, x1, y0, y1, z0, z1, fine ? bevel : 0.0f); };
	const Tint yellow = paint(0.80f, 0.52f, 0.06f, 0.16f, 0.45f), rim = paint(0.92f, 0.67f, 0.14f, 0.12f, 0.45f), grey = paint(0.38f, 0.39f, 0.40f, 0.18f, 0.55f), pale = paint(0.56f, 0.58f, 0.60f, 0.15f, 0.5f), dark = paint(0.19f, 0.20f, 0.21f, 0.2f, 0.6f);
	b.on("BED", "ROCKET_TRANS");
	b.use(dark);
	box(-47.6f, 36.6f, -3.4f, 3.4f, 2.4f, 5.6f, 0.15f);
	for (float s : { 1.0f, -1.0f })
		coupler(b, s > 0.0f ? 42.6f : -53.6f, 4.0f, s, kBogieBrown);
	b.use(kBogieBrown);
	box(35.0f, 39.6f, -1.4f, 1.4f, 3.1f, 4.9f);
	box(-50.6f, -46.0f, -1.4f, 1.4f, 3.1f, 4.9f);
	// The deck, growing wider towards the middle, and the engine house behind with a sloping front.
	b.use(grey);
	b.plate({ { 38.6f, -5.4f }, { 38.6f, 5.4f }, { 6.0f, 8.4f }, { -12.8f, 8.8f }, { -12.8f, -8.8f }, { 6.0f, -8.4f } }, 5.2f, 8.6f, 0.2f);
	b.use(pale, true);
	b.block({ { { 38.8f, 5.2f, 7.9f }, { 38.8f, 5.8f, 7.9f }, { 38.8f, 5.8f, 8.9f }, { 38.8f, 5.2f, 8.9f } }, { { 5.8f, 8.2f, 7.9f }, { 5.8f, 8.8f, 7.9f }, { 5.8f, 8.8f, 8.9f }, { 5.8f, 8.2f, 8.9f } } });
	b.use(grey, true);
	const Line house = { { -48.6f, 5.0f }, { -12.6f, 5.0f }, { -12.6f, 7.8f }, { -23.6f, 12.4f }, { -48.6f, 12.4f } };
	b.slab(house, 4.2f, 8.9f, 0.15f);
	b.use(pale, true); // its edges, lids, three round vents
	bent(b, { { -12.4f, 7.7f }, { -23.6f, 12.35f }, { -48.8f, 12.35f } }, 0.5f, 8.3f, 9.2f);
	box(-48.9f, -48.2f, 8.3f, 9.2f, 5.0f, 12.6f, 0.08f);
	b.use(dark, true);
	b.plaque({ -41.0f, 8.9f, 9.2f }, kOnLeft, kUp, 11.0f, 3.6f, 0.12f, 0.05f);
	b.use(grey, true);
	for (float x : { -38.0f, -44.0f })
		b.plaque({ x, 9.0f, 9.2f }, kOnLeft, kUp, 5.2f, 3.0f, 0.2f, 0.08f);
	b.use(pale, true);
	row(b, { -4.6f, 0.0f, 0.0f }, 3, [&] {
		b.turned({ -21.4f, 8.8f, 8.6f }, { -21.4f, 9.25f, 8.6f }, { { 0.0f, 1.85f }, { 0.7f, 1.85f }, { 1.0f, 1.55f }, { 1.0f, 1.2f }, { 0.5f, 1.2f }, { 0.5f, 0.0f } }, 12, false);
		box(-22.9f, -19.9f, 8.9f, 9.2f, 8.42f, 8.78f);
	});
	b.use(dark, true);
	for (float x : { -28.0f, -41.0f })
		b.plaque({ x, 6.9f, 12.4f }, kFore, kLeft, 7.0f, 1.8f, 0.14f, 0.05f);
	b.use(grey, true); // boxes that hold the pumps, a crane's foot
	box(-7.2f, 5.8f, 4.4f, 10.4f, 7.6f, 14.2f, 0.25f);
	b.use(dark, true);
	b.plaque({ 2.6f, 10.4f, 10.9f }, kOnLeft, kUp, 5.2f, 5.0f, 0.12f, 0.05f);
	b.plaque({ -3.6f, 10.4f, 10.9f }, kOnLeft, kUp, 5.2f, 5.0f, 0.12f, 0.05f);
	b.use(pale, true);
	box(-7.5f, 6.1f, 4.2f, 10.7f, 14.0f, 14.6f, 0.12f);
	b.plaque({ 2.8f, 7.6f, 14.6f }, kFore, kLeft, 3.2f, 3.2f, 0.2f, 0.08f);
	b.use(kSteel, true); // rams that lift the beam
	b.rod({ -16.0f, 4.0f, 9.0f }, { 2.0f, 4.0f, 12.6f }, 0.75f, 8);
	b.rod({ -16.0f, 4.0f, 9.0f }, { -7.0f, 4.0f, 10.8f }, 1.1f, 8);
	// The beam, seen from the side like a long boat; its flanges, plates and hatches.
	b.use(yellow);
	b.slab({ { 51.2f, 12.0f }, { 52.3f, 14.4f }, { 52.3f, 16.0f }, { -64.4f, 15.8f }, { -64.4f, 14.0f }, { -62.0f, 13.2f }, { -40.0f, 12.0f }, { -12.0f, 8.2f }, { 6.0f, 8.2f } }, -3.7f, 3.7f, 0.15f);
	b.use(rim, true);
	box(-64.5f, 52.4f, 3.5f, 4.3f, 15.0f, 16.1f, 0.12f);
	arm(b, { 6.0f, 3.8f, 8.7f }, { 51.0f, 3.8f, 12.4f }, 0.8f, 0.8f, 0.7f);
	arm(b, { -12.0f, 3.8f, 8.7f }, { -40.0f, 3.8f, 12.4f }, 0.8f, 0.8f, 0.7f);
	row(b, { -9.6f, 0.0f, 0.0f }, 5, [&] { box(47.0f, 47.7f, 3.6f, 4.0f, 11.6f, 15.2f); });
	b.use(yellow, true);
	b.use(rim);
	for (float x : { 49.4f, 34.0f, 12.0f, 2.0f, -10.0f, -24.0f, -38.0f, -50.0f })
		box(x - 1.9f, x + 1.9f, -2.2f, 2.2f, 15.7f, 16.2f, 0.12f);
	b.use(dark, true);
	letters(b, 17.0f, 3.76f, 12.9f, 2.2f, "8 05");
	// The saddles: two posts with arms before, a wide cradle behind.
	for (float x : { 42.8f, 22.0f })
	{
		b.use(dark);
		box(x - 2.6f, x + 2.6f, -3.0f, 3.0f, 15.8f, 16.3f, 0.1f);
		box(x - 1.0f, x + 1.0f, -1.5f, 1.5f, 16.0f, 21.4f, 0.15f);
		b.use(kRed);
		for (float z : { 17.4f, 19.6f })
			box(x - 1.06f, x + 1.06f, -1.56f, 1.56f, z, z + 0.4f);
		b.use(kIron, true);
		Line cradle, in;
		Builder::arc(cradle, 0.0f, 26.4f, 5.9f, -92.0f, 14.0f, 8);
		Builder::arc(in, 0.0f, 26.4f, 5.0f, -92.0f, 14.0f, 8);
		cradle.insert(cradle.end(), in.rbegin(), in.rend());
		b.beam(cradle, x - 0.8f, x + 0.8f);
		b.use(pale, true);
		box(x - 1.1f, x + 1.1f, 5.0f, 6.4f, 26.6f, 28.2f, 0.15f);
	}
	b.use(kIron, true);
	b.block({ rectAt(-63.0f, -60.0f, 0.6f, 3.6f, 15.6f), rectAt(-62.8f, -60.2f, 7.0f, 9.0f, 18.4f), rectAt(-62.4f, -60.6f, 9.4f, 10.4f, 22.6f) });
	b.use(pale, true);
	box(-62.7f, -60.3f, 9.2f, 10.6f, 21.0f, 23.4f, 0.15f);
	bogies(b, { { 26.4f, 32.8f }, { -2.6f, 3.8f }, { -15.6f, -9.0f }, { -44.1f, -37.6f } }, 2.2f, 4.6f, kBogieBrown, kWheelBrown, b.part, false);

	// Railed stands beside the beam, and folded legs that steady it.
	b.on("CAGE", "RTRANS_RAILS");
	b.use(rim, true);
	const V3 c[4] = { { -0.8f, 7.6f, 14.6f }, { -13.2f, 7.6f, 14.6f }, { -13.2f, 4.7f, 14.6f }, { -0.8f, 4.7f, 14.6f } };
	box(-13.4f, -0.6f, 4.5f, 7.8f, 14.3f, 14.7f, 0.06f);
	for (int i = 0; i < 3; ++i)
		for (float z : { 3.6f, 7.0f })
			bar(b, c[i] + kUp * z, c[i + 1] + kUp * z, 0.26f);
	row(b, { -3.1f, 0.0f, 0.0f }, 5, [&] { bar(b, c[0], c[0] + kUp * 7.2f, 0.28f); });
	bar(b, c[2], c[2] + kUp * 7.2f, 0.28f);
	b.use(yellow, true);
	box(-8.4f, -2.2f, 5.0f, 7.0f, 14.6f, 17.4f, 0.2f);
	b.use(pale, true);
	for (float z : { 6.6f, 10.6f })
		bar(b, { -32.6f, 12.4f, z }, { -42.4f, 12.4f, z }, 0.34f);
	for (int i = 0; i < 4; ++i)
	{
		const float x = -32.6f - 2.45f * static_cast<float>(i);
		bar(b, { x, 12.4f, (i & 1) ? 10.6f : 6.6f }, { x - 2.45f, 12.4f, (i & 1) ? 6.6f : 10.6f }, 0.26f);
	}
	for (float x : { -32.6f, -42.4f })
	{
		bar(b, { x, 8.8f, 8.6f }, { x, 12.4f, 10.6f }, 0.3f);
		bar(b, { x, 8.8f, 6.6f }, { x, 12.4f, 6.6f }, 0.3f);
	}
	if (!loaded)
		return;

	// The rocket: a white nose with a needle, red rings, four boosters round its tail.
	b.on("ROCKET", "ROCKET_4_TRANS");
	const Tint white = paint(0.80f, 0.80f, 0.80f, 0.08f, 0.35f), sooty = paint(0.52f, 0.52f, 0.525f, 0.15f, 0.45f), black = paint(0.15f, 0.15f, 0.16f, 0.1f, 0.45f), red = paint(0.58f, 0.045f, 0.05f, 0.05f, 0.35f);
	const V3 nose = { 0.0f, 0.0f, 26.4f };
	auto body = [&](float x0, float x1, const Line &radii, Tint tint, int sides = 16) { b.use(tint); b.turned(nose + kFore * x0, nose + kFore * x1, radii, fine ? sides : std::min(sides, 12), false); };
	const float r = 4.75f;
	body(71.0f, 53.6f, { { 0.0f, 0.06f }, { 0.55f, 0.22f }, { 0.56f, 0.4f }, { 1.0f, 0.7f } }, kDark, 8);
	body(54.0f, 45.4f, { { 0.0f, 0.75f }, { 0.35f, 2.4f }, { 0.75f, 4.1f }, { 1.0f, r } }, white);
	body(45.4f, 42.0f, { { 0.0f, r }, { 0.05f, r + 0.12f }, { 0.95f, r + 0.12f }, { 1.0f, r } }, red);
	body(42.0f, 31.0f, { { 0.0f, r }, { 1.0f, r } }, white);
	body(31.0f, 17.8f, { { 0.0f, r }, { 0.02f, r + 0.15f }, { 0.08f, r + 0.15f }, { 0.1f, r }, { 1.0f, r } }, black);
	body(17.8f, 11.2f, { { 0.0f, r }, { 0.04f, r + 0.15f }, { 0.12f, r + 0.15f }, { 0.14f, r }, { 1.0f, r } }, white);
	body(11.2f, -0.9f, { { 0.0f, r }, { 0.02f, r + 0.08f }, { 0.98f, r + 0.08f }, { 1.0f, r } }, red);
	body(-0.9f, -7.0f, { { 0.0f, r }, { 0.08f, r + 0.18f }, { 0.2f, r + 0.18f }, { 0.24f, r }, { 1.0f, r } }, black);
	body(-7.0f, -66.0f, { { 0.0f, r }, { 0.4f, r * 0.98f }, { 1.0f, r * 0.8f } }, sooty);
	b.use(red); // little fins, and struts between them
	for (int i = 0; i < 4; ++i)
	{
		const float a = 0.7853982f + 1.5707963f * static_cast<float>(i);
		const V3 out = { 0.0f, std::cos(a), std::sin(a) }, over = { 0.0f, -std::sin(a) * 1.9f, std::cos(a) * 1.9f }, p = nose + kFore * 29.6f + out * 4.4f, q = nose + kFore * 25.2f + out * 4.4f;
		b.use(red);
		b.block({ { p - over, p + over, q + over, q - over }, { p - over * 0.9f + out * 0.6f, p + over * 0.9f + out * 0.6f, q + over * 0.95f + out * 1.5f, q - over * 0.95f + out * 1.5f } });
	}
	b.use(black);
	for (float x : { 40.6f, 16.2f, -2.4f }) // bolts of the joints
		for (int i = 0; fine && i < 10; ++i)
		{
			const float a = 0.6283185f * static_cast<float>(i);
			const V3 out = { 0.0f, std::cos(a), std::sin(a) };
			if (x > 40.0f || i % 2 == 0)
				b.plaque(nose + kFore * x + out * (r - 0.05f), kFore, cross(out, kFore), 0.9f, 0.9f, 0.16f);
		}
	b.use(red);
	letters(b, 36.6f, r + 0.02f, 26.4f, 1.7f, "508 5");
	// Boosters, standing out at the four corners, thin where they begin.
	const int round = fine ? 12 : 10;
	for (int i = 0; i < 4; ++i)
	{
		const float a = 0.7853982f + 1.5707963f * static_cast<float>(i);
		const V3 out = { 0.0f, std::cos(a), std::sin(a) }, tip = nose + kFore * -15.6f + out * 3.6f, end = nose + kFore * -62.6f + out * 6.6f, tail = end + (end - tip) * (8.2f / 47.0f);
		b.use(sooty);
		b.turned(tip, end, { { 0.0f, 0.15f }, { 0.3f, 1.75f }, { 0.58f, 2.75f } }, round, false);
		b.use(black);
		b.turned(tip, end, { { 0.58f, 2.75f }, { 0.6f, 2.95f }, { 1.0f, 3.75f } }, round, false);
		b.use(red);
		b.turned(end, tail, { { 0.0f, 3.75f }, { 0.06f, 4.0f }, { 1.0f, 4.15f }, { 1.0f, 3.6f }, { 0.75f, 0.0f } }, round, false);
		b.use(kIron); // four nozzles in each
		for (int k = 0; k < 4; ++k)
		{
			const float q = 1.5707963f * static_cast<float>(k) + 0.4f;
			const V3 at = tail + V3{ 0.0f, std::cos(q) * 1.75f, std::sin(q) * 1.75f };
			b.tint = kIron;
			b.turned(at + kFore * 2.4f, at, fine ? Line{ { 0.0f, 0.5f }, { 1.0f, 1.35f } } : Line{ { 0.0f, 0.5f }, { 1.0f, 1.35f }, { 0.75f, 0.0f } }, fine ? 8 : 6, false);
			if (!fine)
				continue;
			b.tint = kBore;
			b.turned(at + kFore * 0.05f, at + kFore * 0.6f, { { 0.0f, 1.12f }, { 1.0f, 0.0f } }, 8, false);
		}
	}
	b.use(kIron); // and those of the middle
	for (int k = 0; k < 4; ++k)
	{
		const float q = 1.5707963f * static_cast<float>(k);
		const V3 at = nose + V3{ -70.2f, std::cos(q) * 1.9f, std::sin(q) * 1.9f };
		b.tint = kIron;
		b.turned(at + kFore * 4.8f, at, { { 0.0f, 0.6f }, { 1.0f, 1.5f } }, 8, false);
		b.tint = kBore;
		b.turned(at + kFore * 0.05f, at + kFore * 0.6f, { { 0.0f, 1.25f }, { 1.0f, 0.0f } }, 8, false);
	}
}
void rocketTrain(Builder &b, bool loaded)
{
	railCar(b);
	flatWagon(b, "ROCKET_TRANS", 23.4f, false);
	b.fit = [](V3 p) { return V3{ p.x - 51.7f, p.y, p.z }; };
	rocketWagon(b, loaded, false);
	b.fit = nullptr;
}

// ---- aeroplanes ---------------------------------------------------------------------------------

V3 mix(V3 a, V3 b, float t) { return a + (b - a) * t; }
// A wing, fin or tailplane from one chord to another, and pieces of it drawn over or behind it.
struct Wing
{
	V3 lead, trail, lead1, trail1, n;
	float t0, t1;
	void slice(Builder &b, float s0, float s1, float from, float to, float grow = 0.0f) const
	{
		b.foil(mix(lead, lead1, s0), mix(trail, trail1, s0), mix(lead, lead1, s1), mix(trail, trail1, s1), n, t0 + (t1 - t0) * s0 + grow, t0 + (t1 - t0) * s1 + grow, from, to);
	}
};
// A body along x out of rounded sections: x, half its width, its top and bottom.
struct Hoop { float x, w, top, low; };
std::vector<Ring> hoops(const std::vector<Hoop> &at, float power, int n)
{
	std::vector<Ring> r;
	for (const Hoop &h : at)
		r.push_back(Builder::oval(h.x, 0.0f, (h.top + h.low) * 0.5f, h.w, (h.top - h.low) * 0.5f, (h.top - h.low) * 0.5f, power, n));
	return r;
}

void airliner(Builder &b)
{
	const bool hit = b.wear != Whole;
	const Tint white = paint(0.86f, 0.86f, 0.88f, 0.0f, 0.25f, Smooth), blue = { 0.03f, 0.24f, 0.62f, 0.25f }, navy = { 0.035f, 0.04f, 0.065f, 0.3f }, metal = { 0.56f, 0.61f, 0.64f, 0.35f, 0.35f }, dark = { 0.21f, 0.225f, 0.24f, 0.4f, 0.3f }, pale = { 0.68f, 0.73f, 0.755f, 0.35f, 0.3f }, violet = { 0.62f, 0.61f, 0.68f, 0.35f };
	b.on("HULL", "CVAIRPLANE");
	const std::vector<Ring> body = hoops({ { 79.8f, 0.4f, 22.3f, 21.5f }, { 78.4f, 2.1f, 24.1f, 20.1f }, { 74.0f, 4.7f, 27.0f, 18.1f }, { 68.0f, 6.6f, 30.6f, 16.7f }, { 61.0f, 7.3f, 32.0f, 16.1f }, { 52.0f, 7.45f, 31.5f, 16.0f }, { 42.0f, 7.45f, 30.4f, 16.0f }, { -28.0f, 7.45f, 30.4f, 16.0f }, { -48.0f, 6.4f, 30.4f, 18.2f }, { -66.0f, 4.4f, 29.8f, 21.2f }, { -79.0f, 2.4f, 28.4f, 23.8f }, { -82.0f, 1.5f, 27.7f, 24.8f } }, 2.0f, 20);
	b.use(white);
	b.skin(body, true, true, 0.9f);
	const float last = static_cast<float>(body.size() - 1u);
	b.use(navy);
	b.over(body, 0.25f, last - 0.02f, 0.565f, 0.935f, 0.05f);
	b.use(blue);
	b.over(body, 0.25f, last - 0.02f, -0.065f, -0.012f, 0.08f);
	b.over(body, 0.25f, last - 0.02f, 0.512f, 0.565f, 0.08f);
	b.use(kDarkGlass); // the pilots' panes
	b.over(body, 2.22f, 2.8f, 0.145f, 0.242f, 0.06f);
	b.over(body, 2.22f, 2.8f, 0.258f, 0.355f, 0.06f);
	b.over(body, 2.55f, 3.05f, 0.075f, 0.137f, 0.06f);
	b.over(body, 2.55f, 3.05f, 0.363f, 0.425f, 0.06f);
	b.use({ 0.10f, 0.115f, 0.14f, 0.12f }, true); // cabin windows, doors with their edges
	row(b, { -2.45f, 0.0f, 0.0f }, 30, [&] { b.plaque({ 42.5f, 7.36f, 24.0f }, kOnLeft, kUp, 1.05f, 1.25f, 0.1f); });
	row(b, { -2.45f, 0.0f, 0.0f }, 3, [&] { b.plaque({ 58.6f, 6.35f, 27.7f }, kOnLeft, { 0.0f, -0.55f, 1.0f }, 0.9f, 1.0f, 0.12f); });
	for (float x : { 50.0f, 20.0f, -10.0f, -36.0f })
	{
		const float y = x < -30.0f ? 6.95f : 7.3f;
		b.use(dark, true);
		b.plaque({ x, y, 24.2f }, kOnLeft, kUp, 3.2f, 5.6f, 0.16f, 0.04f);
		b.use(white, true);
		b.plaque({ x, y + 0.08f, 24.2f }, kOnLeft, kUp, 2.75f, 5.1f, 0.14f, 0.04f);
		b.use(dark, true);
		b.plaque({ x, y + 0.2f, 25.2f }, kOnLeft, kUp, 0.9f, 1.1f, 0.06f);
	}
	b.use(kDark); // a vent at the very end
	b.turned({ -81.6f, 0.0f, 26.2f }, { -83.6f, 0.0f, 26.3f }, { { 0.0f, 1.45f }, { 1.0f, 1.2f }, { 1.0f, 0.9f }, { 0.6f, 0.0f } }, 12, false);

	// Wings: dark leading edges, flaps with gaps, fairings of their tracks; engines below.
	for (float s : { 1.0f, -1.0f })
	{
		const bool torn = hit && s < 0.0f;
		const float cut = 0.80f; // where the damaged one has lost the end of a wing
		const Wing w = { { 16.6f, s * 5.5f, 18.8f }, { -18.4f, s * 5.5f, 19.8f }, { -30.5f, s * 100.6f, 8.9f }, { -43.6f, s * 100.6f, 9.1f }, kUp, 5.2f, 1.3f };
		b.use(pale);
		for (const P2 &f : { P2{ 0.03f, 0.21f }, P2{ 0.22f, 0.385f }, P2{ 0.45f, 0.62f }, P2{ 0.635f, 0.79f } })
			w.slice(b, f.x, f.y, 0.75f, 1.0f, -0.1f);
		for (const P2 &f : { P2{ 0.06f, 0.2f }, P2{ 0.23f, 0.37f }, P2{ 0.5f, 0.6f } }) // spoilers
			w.slice(b, f.x, f.y, 0.60f, 0.70f, 0.14f);
		b.use(metal);
		w.slice(b, 0.0f, cut, 0.14f, 0.73f);
		b.use(dark);
		w.slice(b, 0.0f, cut, 0.0f, 0.145f, 0.05f);
		b.use(metal);
		for (float t : { 0.13f, 0.3f, 0.54f, 0.72f })
		{
			const V3 at = mix(mix(w.lead, w.lead1, t), mix(w.trail, w.trail1, t), 0.86f) - kUp * 0.9f;
			b.skin({ Builder::oval(at.x + 5.0f, at.y, at.z, 0.2f, 0.2f, 0.2f, 2.0f, 8), Builder::oval(at.x + 2.0f, at.y, at.z, 0.7f, 0.8f, 0.8f, 2.0f, 8), Builder::oval(at.x - 2.4f, at.y, at.z, 0.6f, 0.7f, 0.7f, 2.0f, 8), Builder::oval(at.x - 5.2f, at.y, at.z + 0.3f, 0.12f, 0.12f, 0.12f, 2.0f, 8) });
		}
		b.hidden = torn;
		w.slice(b, cut, 1.0f, 0.14f, 0.73f);
		b.use(dark);
		w.slice(b, cut, 1.0f, 0.0f, 0.145f, 0.05f);
		b.use(pale);
		w.slice(b, 0.81f, 0.97f, 0.75f, 1.0f, -0.1f);
		b.use(s > 0.0f ? kRed : Tint{ 0.05f, 0.55f, 0.20f, 0.3f });
		b.box(-32.6f, -31.0f, s * 100.5f - 0.35f, s * 100.5f + 0.35f, 8.7f, 9.2f, 0.1f);
		b.hidden = !torn; // spars stick out of the gap
		b.loose = true;
		b.use(kIron);
		for (float c : { 0.2f, 0.4f, 0.62f })
		{
			const V3 at = mix(mix(w.lead, w.lead1, cut), mix(w.trail, w.trail1, cut), c);
			b.rod(at, at + (w.lead1 - w.lead) * (0.02f + 0.03f * c), 0.35f, 5);
		}
		b.hidden = b.loose = false;
		const V3 e = { 0.0f, s * 44.0f, 9.3f };
		b.use(white);
		b.turned(e, e - kFore * 15.0f, { { 0.06f, 3.2f }, { 0.0f, 3.55f }, { 0.03f, 4.0f }, { 0.2f, 4.3f }, { 0.6f, 4.2f }, { 1.0f, 3.2f }, { 1.0f, 2.8f }, { 0.9f, 2.7f } }, 18, false);
		b.use(metal);
		b.turned(e - kFore * 12.0f, e - kFore * 19.6f, { { 0.0f, 2.6f }, { 0.5f, 2.2f }, { 1.0f, 1.3f }, { 1.0f, 0.9f }, { 0.8f, 0.0f } }, 12, false);
		b.turned(e + kFore * 0.05f, e - kFore * 0.75f, { { 0.0f, 3.5f }, { 0.4f, 3.9f }, { 1.0f, 4.12f } }, 18, false);
		b.use(kBore);
		b.turned(e - kFore * 1.6f, e - kFore * 2.0f, { { 0.0f, 0.0f }, { 0.0f, 3.4f } }, 16, false);
		b.use(dark);
		for (int i = 0; i < 12; ++i) // the fan
		{
			const float a = 0.5235988f * static_cast<float>(i);
			const V3 out = { 0.0f, std::cos(a), std::sin(a) }, over = cross(kFore, out);
			b.plaque(e - kFore * 1.65f + out * 1.95f, unit(over + kFore * 0.5f), out, 0.75f, 2.7f, 0.08f);
		}
		b.use(kChromed);
		b.turned(e - kFore * 1.7f, e - kFore * 0.4f, { { 0.0f, 0.9f }, { 0.6f, 0.6f }, { 1.0f, 0.0f } }, 10, false);
		b.use(blue);
		b.turned(e - kFore * 3.4f, e - kFore * 5.0f, { { 0.0f, 4.33f }, { 0.0f, 4.4f }, { 1.0f, 4.4f }, { 1.0f, 4.33f } }, 18, false);
		b.use(white);
		b.block({ { e + V3{ -1.5f, -0.5f, 4.0f }, e + V3{ -1.5f, 0.5f, 4.0f }, e + V3{ -15.5f, 0.5f, 3.4f }, e + V3{ -15.5f, -0.5f, 3.4f } }, { e + V3{ -4.0f, -0.45f, 6.4f }, e + V3{ -4.0f, 0.45f, 6.4f }, e + V3{ -17.5f, 0.45f, 5.7f }, e + V3{ -17.5f, -0.45f, 5.7f } } });
		// Tailplane.
		const Wing t = { { -61.0f, s * 3.0f, 25.6f }, { -80.0f, s * 2.2f, 26.0f }, { -77.0f, s * 28.0f, 28.3f }, { -82.4f, s * 28.0f, 28.4f }, kUp, 2.2f, 0.7f };
		b.use(violet);
		t.slice(b, 0.0f, 1.0f, 0.12f, 0.70f);
		b.use(dark);
		t.slice(b, 0.0f, 1.0f, 0.0f, 0.125f, 0.04f);
		b.use(pale);
		t.slice(b, 0.1f, 0.95f, 0.72f, 1.0f, -0.05f);
	}
	const Wing fin = { { -51.0f, 0.0f, 28.6f }, { -78.6f, 0.0f, 27.6f }, { -76.6f, 0.0f, 58.4f }, { -83.2f, 0.0f, 58.4f }, kLeft, 2.4f, 0.8f };
	b.use(violet);
	fin.slice(b, 0.0f, 0.7f, 0.0f, 0.70f);
	fin.slice(b, 0.06f, 0.49f, 0.72f, 1.0f, -0.05f);
	fin.slice(b, 0.505f, 0.69f, 0.72f, 1.0f, -0.05f);
	b.hidden = hit;
	fin.slice(b, 0.7f, 1.0f, 0.0f, 0.70f);
	fin.slice(b, 0.705f, 0.97f, 0.72f, 1.0f, -0.05f);
	b.hidden = false;
	b.use(blue); // broad bars across it
	fin.slice(b, 0.42f, 0.58f, 0.02f, 0.69f, 0.12f);
	fin.slice(b, 0.63f, 0.68f, 0.02f, 0.69f, 0.12f);
	b.use(white);
	b.block({ { { -46.0f, -0.4f, 30.2f }, { -46.0f, 0.4f, 30.2f }, { -46.0f, 0.1f, 30.4f }, { -46.0f, -0.1f, 30.4f } }, { { -57.0f, -0.9f, 30.0f }, { -57.0f, 0.9f, 30.0f }, { -57.0f, 0.3f, 34.6f }, { -57.0f, -0.3f, 34.6f } } });

	// It stands on its wheels.
	const Tint leg = { 0.66f, 0.67f, 0.68f, 0.4f, 0.3f };
	b.use(leg);
	b.rod({ 58.0f, 0.0f, 17.0f }, { 58.0f, 0.0f, 2.0f }, 0.55f, 8);
	b.rod({ 62.0f, 0.0f, 16.6f }, { 58.0f, 0.0f, 7.0f }, 0.35f, 6);
	b.use(white, true);
	b.box(56.0f, 62.0f, 1.5f, 1.75f, 12.4f, 16.8f);
	b.use(leg, true);
	b.rod({ -8.0f, 11.0f, 18.5f }, { -8.0f, 11.0f, 2.4f }, 0.8f, 8);
	b.rod({ -7.6f, 6.0f, 17.0f }, { -8.0f, 10.8f, 8.0f }, 0.45f, 6);
	b.box(-11.2f, -4.8f, 10.5f, 11.5f, 1.9f, 2.7f, 0.12f);
	b.use(white, true);
	b.box(-11.0f, -5.0f, 12.2f, 12.45f, 8.0f, 17.0f);
	b.use(kDark);
	b.stamps.clear();
	for (float s : { 1.0f, -1.0f })
	{
		b.stamps.push_back({ b.part, { 58.0f, s * 1.0f, 1.9f }, s < 0.0f });
		for (float x : { -5.4f, -10.6f })
			for (float y : { 9.4f, 12.6f })
				b.stamps.push_back({ b.part, { x, s * y, 2.2f }, (y < 11.0f) != (s < 0.0f) });
	}
	const std::vector<Stamp> all = b.stamps;
	b.tint = kRubber;
	b.turned({ 0.0f, -0.55f, 0.0f }, { 0.0f, 0.65f, 0.0f }, { { 0.0f, 1.0f }, { 0.0f, 1.9f }, { 0.2f, 2.15f }, { 0.8f, 2.15f }, { 1.0f, 1.9f }, { 1.0f, 1.15f } }, 14, false);
	b.stamps = all;
	b.tint = leg;
	b.turned({ 0.0f, 0.2f, 0.0f }, { 0.0f, 0.7f, 0.0f }, { { 1.0f, 1.2f }, { 0.4f, 0.9f }, { 0.9f, 0.4f }, { 1.0f, 0.0f } }, 10, false);
}

// A wheel of a small aeroplane, facing left.
void smallWheel(Builder &b, float r, float w)
{
	b.tint = kRubber;
	b.turned({ 0.0f, -w * 0.5f, 0.0f }, { 0.0f, w * 0.5f, 0.0f }, { { 0.0f, 0.0f }, { 0.0f, r * 0.85f }, { 0.25f, r }, { 0.75f, r }, { 1.0f, r * 0.85f }, { 1.0f, r * 0.55f } }, 14, false);
	b.tint = kWhiteTin;
	b.turned({ 0.0f, 0.0f, 0.0f }, { 0.0f, w * 0.55f, 0.0f }, { { 0.9f, r * 0.57f }, { 0.6f, r * 0.4f }, { 0.95f, r * 0.2f }, { 1.0f, 0.0f } }, 12, false);
}
// Two blades along y round the origin, turning about x, their tips striped.
void blades(Builder &b, V3 at, float r, Tint blade, Tint tip, float bend)
{
	for (float s : { 1.0f, -1.0f })
	{
		auto cut = [&](float t, float w, float thick, float twist) {
			const float c = std::cos(twist), q = std::sin(twist);
			const V3 o = at + V3{ -bend * std::max(t - 0.45f, 0.0f) * r, s * t * r, 0.0f }, u = V3{ -q, 0.0f, s * c } * (w * 0.5f), n = V3{ c, 0.0f, s * q } * (thick * 0.5f);
			return Ring{ o - u - n, o + u - n, o + u + n, o - u + n };
		};
		b.use(blade);
		b.block({ cut(0.08f, 0.6f, 0.4f, 0.9f), cut(0.35f, 1.05f, 0.26f, 0.7f), cut(0.72f, 1.0f, 0.18f, 0.5f) });
		b.use(tip);
		b.block({ cut(0.72f, 1.0f, 0.18f, 0.5f), cut(0.86f, 0.9f, 0.15f, 0.42f) });
		b.use(blade);
		b.block({ cut(0.86f, 0.9f, 0.15f, 0.42f), cut(0.93f, 0.82f, 0.13f, 0.4f) });
		b.use(tip);
		b.block({ cut(0.93f, 0.82f, 0.13f, 0.4f), cut(1.0f, 0.5f, 0.1f, 0.38f) });
	}
}

// It sprays fields: low yellow wings, the pilot high up behind a tank, a pipe with nozzles.
void cropDuster(Builder &b)
{
	const bool hit = b.wear != Whole;
	const Tint yellow = paint(0.88f, 0.60f, 0.08f, 0.06f, 0.4f), orange = paint(0.76f, 0.36f, 0.05f, 0.05f, 0.4f), sky = paint(0.53f, 0.64f, 0.68f, 0.12f, 0.45f), white = paint(0.84f, 0.83f, 0.78f, 0.05f, 0.4f), brown = paint(0.33f, 0.21f, 0.14f, 0.4f, 0.5f);
	b.on("HULL", "CHASSIS");
	const std::vector<Ring> body = hoops({ { 16.0f, 1.1f, 10.7f, 8.4f }, { 14.6f, 1.9f, 11.0f, 6.6f }, { 12.0f, 2.9f, 11.1f, 4.6f }, { 9.5f, 3.4f, 11.0f, 4.0f }, { 5.0f, 3.2f, 10.6f, 3.9f }, { 0.0f, 2.6f, 10.0f, 4.0f }, { -6.0f, 1.95f, 9.3f, 4.1f }, { -12.0f, 1.3f, 8.7f, 4.3f }, { -17.2f, 0.45f, 8.3f, 4.8f } }, 2.7f, 16);
	b.use(yellow);
	b.skin(body, true, true, 0.8f);
	b.use(sky);
	b.over(body, 0.0f, 8.0f, 0.57f, 0.93f, 0.05f);
	b.use(orange);
	b.over(body, 2.0f, 7.9f, -0.065f, -0.02f, 0.06f);
	b.over(body, 2.0f, 7.9f, 0.52f, 0.565f, 0.06f);
	b.use(white);
	b.over(body, 0.6f, 7.9f, -0.012f, 0.012f, 0.06f);
	b.over(body, 0.6f, 7.9f, 0.488f, 0.512f, 0.06f);
	b.use(kGrille, true); // air for the engine, its pipes
	b.box(15.3f, 16.2f, 0.3f, 1.0f, 8.0f, 8.8f, 0.08f);
	b.use(kGrille);
	for (int i = 0; i < 4; ++i)
		for (float a : { 0.07f, 0.35f })
			b.over(body, 1.75f + 0.27f * static_cast<float>(i), 1.86f + 0.27f * static_cast<float>(i), a, a + 0.08f, 0.09f);
	b.use(kIron, true);
	b.rod({ 13.6f, 2.1f, 7.4f }, { 10.6f, 3.6f, 6.6f }, 0.32f, 7);
	b.use(yellow); // the lid of the tank
	b.box(8.3f, 11.4f, -1.3f, 1.3f, 10.8f, 11.25f, 0.12f);
	b.use(kDullTin);
	b.box(9.6f, 10.1f, -1.0f, 1.0f, 11.2f, 11.4f, 0.06f);
	// The cabin.
	const Box4 cab = { -1.0f, 7.3f, 1.95f, 9.7f, 0.5f, 4.9f, 1.35f, 12.9f };
	b.use(yellow);
	cab.draw(b);
	const Tint glass = { 0.13f, 0.20f, 0.29f, 0.05f };
	pane(b, cab.front().part(0.06f, 0.12f, 0.94f, 0.95f), white, 0.14f, 0.07f, glass);
	pane(b, cab.back().part(0.1f, 0.2f, 0.9f, 0.92f), white, 0.14f, 0.07f, glass);
	b.use(yellow, true);
	pane(b, cab.left().part(0.08f, 0.16f, 0.36f, 0.95f), white, 0.14f, 0.07f, glass);
	pane(b, cab.left().part(0.39f, 0.16f, 0.92f, 0.95f), white, 0.14f, 0.07f, glass);
	b.use(white);
	b.block({ rectAt(0.2f, 5.3f, -1.5f, 1.5f, 12.8f), rectAt(0.4f, 5.0f, -1.3f, 1.3f, 13.2f), rectAt(1.0f, 4.4f, -0.8f, 0.8f, 13.4f) });
	b.use(kAmber);
	b.turned({ 1.4f, 0.0f, 13.3f }, { 1.4f, 0.0f, 13.8f }, { { 0.0f, 0.28f }, { 0.7f, 0.24f }, { 1.0f, 0.1f } }, 7);
	// Wings and tail.
	for (float s : { 1.0f, -1.0f })
	{
		const Wing w = { { 11.1f, s * 2.2f, 4.9f }, { 2.0f, s * 2.2f, 5.1f }, { 8.1f, s * 26.4f, 5.7f }, { 2.1f, s * 26.4f, 5.7f }, kUp, 1.5f, 0.8f };
		b.use(yellow);
		w.slice(b, 0.0f, 1.0f, 0.0f, 0.75f);
		w.slice(b, 0.05f, 0.47f, 0.77f, 1.0f, -0.03f);
		w.slice(b, 0.49f, 0.97f, 0.77f, 1.0f, -0.03f);
		b.use(white);
		for (float t : { 0.79f, 0.865f })
		{
			w.slice(b, t, t + 0.045f, 0.0f, 0.75f, 0.07f);
			w.slice(b, t, t + 0.045f, 0.77f, 1.0f, 0.05f);
		}
		b.use(s > 0.0f ? kRed : Tint{ 0.05f, 0.55f, 0.20f, 0.3f });
		b.box(6.6f, 7.4f, s * 26.4f - 0.2f, s * 26.4f + 0.2f, 5.55f, 5.9f, 0.06f);
		const Wing t = { { -11.6f, s * 0.8f, 4.9f }, { -17.2f, s * 0.4f, 5.0f }, { -13.2f, s * 8.2f, 5.0f }, { -17.0f, s * 8.2f, 5.0f }, kUp, 0.7f, 0.4f };
		b.use(yellow);
		t.slice(b, 0.0f, 1.0f, 0.0f, 0.62f);
		t.slice(b, 0.08f, 0.97f, 0.65f, 1.0f, -0.02f);
		b.use(white);
		t.slice(b, 0.76f, 0.88f, 0.0f, 0.62f, 0.05f);
		// Legs, braces, and the pipe behind the wing.
		b.use(kDullTin);
		b.rod({ 10.6f, s * 2.6f, 4.8f }, { 11.4f, s * 3.8f, 1.3f }, 0.3f, 7);
		b.rod({ 8.8f, s * 2.8f, 4.7f }, { 11.2f, s * 3.7f, 1.8f }, 0.16f, 5);
		b.rod({ -4.6f, s * 1.5f, 8.6f }, { -13.4f, s * 5.6f, 5.1f }, 0.1f, 4);
		b.use(brown);
		b.rod({ 1.0f, s * 1.0f, 2.8f }, { 1.0f, s * 24.3f, 2.8f }, 0.32f, 7);
		b.use(kUnder);
		for (float y : { 4.0f, 13.5f, 22.5f })
		{
			b.rod({ 3.0f, s * y, 5.1f }, { 1.0f, s * y, 2.9f }, 0.14f, 5);
			b.rod({ 5.4f, s * y, 5.0f }, { 1.2f, s * y, 2.7f }, 0.1f, 4);
		}
		row(b, { 0.0f, s * 1.9f, 0.0f }, 12, [&] { b.rod({ 0.95f, s * 2.6f, 2.7f }, { 0.4f, s * 2.6f, 2.05f }, 0.15f, 5); });
	}
	const Wing fin = { { -11.6f, 0.0f, 8.2f }, { -16.0f, 0.0f, 8.0f }, { -14.9f, 0.0f, 13.3f }, { -17.0f, 0.0f, 13.3f }, kLeft, 0.6f, 0.35f };
	b.use(white);
	fin.slice(b, 0.0f, 1.0f, 0.0f, 0.98f);
	b.use(yellow);
	b.block({ { { -16.1f, -0.16f, 5.0f }, { -16.1f, 0.16f, 5.0f }, { -17.8f, 0.08f, 5.6f }, { -17.8f, -0.08f, 5.6f } }, { { -17.0f, -0.12f, 13.3f }, { -17.0f, 0.12f, 13.3f }, { -17.9f, 0.06f, 13.0f }, { -17.9f, -0.06f, 13.0f } } });
	b.use(paint(0.36f, 0.12f, 0.08f));
	letters(b, -15.0f, 0.31f, 10.2f, 1.6f, "27");
	b.use(kIron); // a pump under its belly, turned by the wind
	b.turned({ 4.8f, 0.0f, 3.3f }, { 2.0f, 0.0f, 3.2f }, { { 0.0f, 0.25f }, { 0.3f, 0.65f }, { 1.0f, 0.55f } }, 9);
	b.box(4.7f, 4.85f, -1.3f, 1.3f, 3.1f, 3.5f);
	b.box(4.7f, 4.85f, -0.2f, 0.2f, 2.1f, 4.6f);
	b.use(kDullTin);
	b.rod({ -13.8f, 0.0f, 4.7f }, { -14.8f, 0.0f, 1.0f }, 0.22f, 6);
	b.stamps = { { b.part, { 11.5f, 4.3f, 1.15f } }, { b.part, { 11.5f, -4.3f, 1.15f }, true } };
	smallWheel(b, 1.15f, 0.8f);
	b.stamps = { { b.part, { -14.8f, 0.0f, 0.85f } } };
	smallWheel(b, 0.85f, 0.6f);
	b.stamps = { { b.part, { -14.8f, 0.0f, 0.85f }, true } };
	smallWheel(b, 0.85f, 0.6f);

	b.on("PROP", "OBJECT01|CHASSIS");
	b.use(yellow);
	b.turned({ 15.9f, 0.0f, 9.7f }, { 18.4f, 0.0f, 9.7f }, { { 0.0f, 1.0f }, { 0.3f, 0.95f }, { 0.7f, 0.6f }, { 1.0f, 0.0f } }, 12, false);
	blades(b, { 16.9f, 0.0f, 9.7f }, 6.5f, kBlack, kWhite, hit ? 0.9f : 0.0f);
}

// A small sporting plane: wings on top with big figures, a red line that ends in slashes.
void lightPlane(Builder &b)
{
	const bool hit = b.wear != Whole;
	const Tint white = paint(0.86f, 0.86f, 0.85f, 0.0f, 0.3f), red = { 0.74f, 0.075f, 0.06f, 0.3f }, blue = { 0.10f, 0.14f, 0.60f, 0.3f }, glass = { 0.30f, 0.29f, 0.33f, 0.06f };
	b.on("HULL", "CHASSIS");
	const std::vector<Ring> body = hoops({ { 19.6f, 0.8f, 7.6f, 6.0f }, { 18.4f, 1.7f, 8.0f, 5.2f }, { 15.0f, 2.3f, 8.35f, 4.1f }, { 9.7f, 2.85f, 8.7f, 3.4f }, { 4.0f, 2.95f, 8.6f, 3.2f }, { -1.0f, 2.8f, 8.5f, 3.3f }, { -8.0f, 1.9f, 8.1f, 4.3f }, { -15.0f, 1.1f, 7.8f, 5.6f }, { -20.4f, 0.4f, 7.6f, 6.5f } }, 2.7f, 16);
	b.use(white);
	b.skin(body, true, true, 0.8f);
	for (float s : { 1.0f, -1.0f })
	{
		auto line = [&](Tint t, float r0, float r1, float a0, float a1, float out) { b.use(t); b.over(body, r0, r1, s > 0.0f ? a0 : 0.5f - a1, s > 0.0f ? a1 : 0.5f - a0, out); };
		line(red, 0.3f, 3.0f, 0.03f, 0.055f, 0.05f);
		line(blue, 0.3f, 3.0f, 0.0f, 0.016f, 0.05f);
		line(red, 3.0f, 7.45f, -0.005f, 0.055f, 0.05f);
		for (float r : { 6.35f, 6.85f })
		{
			line(kBlack, r, r + 0.09f, -0.005f, 0.055f, 0.08f);
			line(kWhite, r + 0.09f, r + 0.17f, -0.005f, 0.055f, 0.08f);
			line(kBlack, r + 0.17f, r + 0.23f, -0.005f, 0.055f, 0.08f);
		}
		line(kBlack, 1.4f, 2.95f, 0.205f, 0.233f, 0.05f); // a black wedge on the bonnet
	}
	b.use(kGrille, true);
	b.plaque({ 19.1f, 1.0f, 7.0f }, { 0.3f, 1.0f, 0.0f }, kUp, 0.7f, 0.5f, 0.35f);
	b.use(kDark);
	b.box(18.0f, 18.9f, -0.6f, 0.6f, 5.0f, 5.5f, 0.1f);
	// The cabin: glass all round, and over the pilots' heads.
	const Box4 cab = { -7.0f, 10.2f, 2.6f, 8.1f, -1.9f, 6.9f, 2.3f, 11.0f };
	b.use(white);
	cab.draw(b);
	pane(b, cab.front().part(0.04f, 0.14f, 0.96f, 0.96f), kWhite, 0.16f, 0.06f, glass);
	pane(b, cab.back().part(0.06f, 0.12f, 0.94f, 0.96f), kWhite, 0.16f, 0.06f, glass);
	b.use(white, true);
	pane(b, Quad{ { 9.0f, 2.6f, 8.6f }, { 2.7f, 2.6f, 8.6f }, { 2.7f, 2.36f, 10.7f }, { 7.0f, 2.36f, 10.7f } }.off(0.02f), kWhite, 0.14f, 0.06f, glass);
	pane(b, Quad{ { 2.2f, 2.6f, 8.6f }, { -4.6f, 2.6f, 8.6f }, { -1.9f, 2.36f, 10.7f }, { 2.2f, 2.36f, 10.7f } }.off(0.02f), kWhite, 0.14f, 0.06f, glass);
	b.use(white);
	b.block({ rectAt(-1.9f, 7.4f, -2.6f, 2.6f, 10.9f), rectAt(-1.8f, 7.2f, -2.5f, 2.5f, 11.5f) });
	for (float x : { 4.9f, 0.4f })
	{
		b.use(white);
		pane(b, { { x - 1.9f, 2.0f, 11.5f }, { x - 1.9f, -2.0f, 11.5f }, { x + 1.9f, -2.0f, 11.5f }, { x + 1.9f, 2.0f, 11.5f } }, kWhite, 0.14f, 0.06f, glass);
	}
	b.use(kUnder); // seams of the doors, a step
	for (float x : { 3.25f, 4.3f })
		for (float a : { -0.09f, 0.45f })
			b.over(body, x, x + 0.016f, a, a + 0.14f, 0.09f);
	// Wings with their struts.
	for (float s : { 1.0f, -1.0f })
	{
		const Wing w = { { 8.1f, s * 2.3f, 11.0f }, { -0.8f, s * 2.3f, 11.0f }, { 4.0f, s * 23.3f, 11.6f }, { -1.5f, s * 23.3f, 11.6f }, kUp, 1.2f, 0.7f };
		b.use(white);
		w.slice(b, 0.0f, 1.0f, 0.0f, 0.76f);
		w.slice(b, 0.03f, 0.46f, 0.775f, 1.0f, -0.02f);
		b.use(kBlack);
		w.slice(b, 0.48f, 0.97f, 0.775f, 1.0f, -0.02f);
		b.stencil({ 3.55f, s * 7.6f, 11.72f }, { 0.0f, -1.0f, s * -0.02f }, { 1.0f, 0.0f, 0.035f }, 4.0f, "627");
		b.use(s > 0.0f ? kRed : Tint{ 0.05f, 0.55f, 0.20f, 0.3f });
		b.box(2.6f, 3.4f, s * 23.3f - 0.2f, s * 23.3f + 0.2f, 11.45f, 11.8f, 0.06f);
		b.use(white);
		const V3 foot = { 3.4f, s * 2.7f, 4.6f }, top = { 3.2f, s * 12.4f, 11.1f };
		b.block({ { foot + kFore * 0.6f, foot + kUp * 0.14f, foot - kFore * 0.6f, foot - kUp * 0.14f }, { top + kFore * 0.5f, top + kUp * 0.12f, top - kFore * 0.5f, top - kUp * 0.12f } });
		const Wing t = { { -16.6f, s * 0.3f, 7.0f }, { -21.2f, s * 0.2f, 7.0f }, { -18.0f, s * 7.1f, 7.0f }, { -20.6f, s * 7.1f, 7.0f }, kUp, 0.5f, 0.32f };
		b.use(white);
		t.slice(b, 0.0f, 1.0f, 0.0f, 0.6f);
		t.slice(b, 0.06f, 0.97f, 0.63f, 1.0f, -0.02f);
		b.use(red);
		t.slice(b, 0.1f, 0.95f, 0.46f, 0.55f, 0.06f);
		// The main wheels in their spats.
		b.use(white);
		const V3 hip = { 1.9f, s * 2.2f, 3.8f }, ankle = { 1.4f, s * 5.4f, 1.6f };
		b.block({ { hip + kFore * 0.7f, hip + kUp * 0.16f, hip - kFore * 0.7f, hip - kUp * 0.16f }, { ankle + kFore * 0.45f, ankle + kUp * 0.13f, ankle - kFore * 0.45f, ankle - kUp * 0.13f } });
	}
	auto spat = [&](float x, float y, float k) {
		b.use(white);
		b.skin({ Builder::oval(x + 2.3f * k, y, 1.15f * k, 0.12f, 0.15f, 0.15f, 2.0f, 10), Builder::oval(x + 1.4f * k, y, 1.2f * k, 0.6f * k, 0.75f * k, 0.55f * k, 2.0f, 10), Builder::oval(x, y, 1.2f * k, 0.72f * k, 0.95f * k, 0.6f * k, 2.0f, 10), Builder::oval(x - 1.6f * k, y, 1.3f * k, 0.5f * k, 0.6f * k, 0.4f * k, 2.0f, 10), Builder::oval(x - 3.0f * k, y, 1.6f * k, 0.08f, 0.1f, 0.1f, 2.0f, 10) }, true, true, 0.8f);
		b.use(kRubber);
		b.turned({ x, y - 0.32f * k, 0.88f * k }, { x, y + 0.32f * k, 0.88f * k }, { { 0.0f, 0.7f * k }, { 0.25f, 0.88f * k }, { 0.75f, 0.88f * k }, { 1.0f, 0.7f * k } }, 12);
	};
	for (float s : { 1.0f, -1.0f })
		spat(1.2f, s * 5.5f, 1.0f);
	spat(14.6f, 0.0f, 0.95f);
	b.use(kDullTin);
	b.rod({ 14.9f, 0.0f, 4.4f }, { 14.6f, 0.0f, 1.9f }, 0.25f, 7);
	const Wing fin = { { -14.6f, 0.0f, 7.6f }, { -20.6f, 0.0f, 7.3f }, { -21.0f, 0.0f, 12.8f }, { -23.6f, 0.0f, 12.8f }, kLeft, 0.7f, 0.35f };
	b.use(white);
	fin.slice(b, 0.0f, 1.0f, 0.0f, 0.62f);
	fin.slice(b, 0.03f, 0.95f, 0.65f, 1.0f, -0.02f);
	b.use(red);
	fin.slice(b, 0.72f, 0.84f, 0.02f, 0.62f, 0.05f);
	b.use(kAmber);
	b.turned({ -22.0f, 0.0f, 12.8f }, { -22.0f, 0.0f, 13.2f }, { { 0.0f, 0.2f }, { 1.0f, 0.1f } }, 6);
	b.use(kUnder);
	b.rod({ -9.4f, 0.0f, 7.9f }, { -10.8f, 0.0f, 10.4f }, 0.06f, 4);
	b.use(white);
	b.turned({ 19.4f, 0.0f, 6.9f }, { 21.7f, 0.0f, 6.9f }, { { 0.0f, 0.85f }, { 0.4f, 0.75f }, { 0.75f, 0.45f }, { 1.0f, 0.0f } }, 12, false);
	blades(b, { 20.4f, 0.0f, 6.9f }, 4.8f, kBlack, kWhite, hit ? 0.8f : 0.0f);
}

// ---- boats --------------------------------------------------------------------------------------

// One rib of a hull: its left half from the keel up to the deck's edge.
using Rib = std::vector<V3>;
// The hull between two heights of its ribs, closed on top.
void planking(Builder &b, const std::vector<Rib> &ribs, size_t from, size_t to, Tint tint, float crease = 0.5f)
{
	std::vector<Ring> all;
	for (const Rib &r : ribs)
	{
		Ring g(r.begin() + static_cast<std::ptrdiff_t>(from), r.begin() + static_cast<std::ptrdiff_t>(to) + 1);
		for (size_t i = to + 1u; i-- > from;)
			g.push_back({ r[i].x, -r[i].y, r[i].z });
		all.push_back(g);
	}
	b.use(tint);
	b.loose = true; // (its twisted planks would shade themselves)
	b.skin(all, true, true, crease);
	b.loose = false;
}
// A rail that follows the hull at rib height i, on both sides: from in inside it to out outside.
void rubbing(Builder &b, const std::vector<Rib> &ribs, size_t i, float in, float out, float down, float up, Tint tint)
{
	std::vector<Ring> all;
	for (const Rib &r : ribs)
	{
		const V3 p = r[i];
		all.push_back({ { p.x, std::max(p.y - in, 0.0f), p.z - down }, { p.x, p.y + out, p.z - down }, { p.x, p.y + out, p.z + up }, { p.x, std::max(p.y - in, 0.0f), p.z + up } });
	}
	b.use(tint, true);
	b.block(all);
}
// The deck, a little inside the hull's edge.
void decking(Builder &b, const std::vector<Rib> &ribs, float in, float drop, Tint tint)
{
	std::vector<Ring> all;
	for (const Rib &r : ribs)
	{
		const V3 p = r.back();
		const float w = std::max(p.y - in, 0.05f);
		all.push_back({ { p.x, w, p.z - drop - 0.4f }, { p.x, w, p.z - drop }, { p.x, -w, p.z - drop }, { p.x, -w, p.z - drop - 0.4f } });
	}
	b.use(tint);
	b.block(all);
}
// A ring that floats, hung on a wall that faces that way: white with red at its quarters.
void lifeRing(Builder &b, V3 at, V3 out, float r)
{
	out = unit(out);
	const V3 side = unit(cross(kUp, out)), up = cross(out, side);
	b.use(kWhite);
	b.turned(at, at + out * (r * 0.32f), { { 0.0f, r * 0.62f }, { 0.0f, r }, { 1.0f, r * 0.92f }, { 1.0f, r * 0.7f }, { 0.0f, r * 0.62f } }, 10, false);
	b.use(kRed);
	for (int i = 0; i < 4; ++i)
	{
		const V3 q = i == 0 ? side : i == 1 ? up : i == 2 ? side * -1.0f : up * -1.0f;
		b.plaque(at + q * (r * 0.81f), cross(q, out), q, r * 0.36f, r * 0.42f, r * 0.36f);
	}
}
// An old tyre hung over the side to take the knocks.
void fender(Builder &b, V3 at, V3 out, float r)
{
	out = unit(out);
	b.use(kRubber);
	b.turned(at, at + out * (r * 0.6f), { { 0.0f, r }, { 0.6f, r }, { 1.0f, r * 0.8f }, { 1.0f, r * 0.5f }, { 0.0f, r * 0.42f } }, 10, false);
}
// Two posts to make ropes fast to.
void bitts(Builder &b, V3 at, float s, Tint iron)
{
	b.use(iron);
	b.box(at.x - 1.1f * s, at.x + 1.1f * s, at.y - 0.5f * s, at.y + 0.5f * s, at.z, at.z + 0.2f * s);
	row(b, { 1.2f * s, 0.0f, 0.0f }, 2, [&] { b.turned({ at.x - 0.6f * s, at.y, at.z }, { at.x - 0.6f * s, at.y, at.z + 1.4f * s }, { { 0.0f, 0.3f * s }, { 0.75f, 0.3f * s }, { 0.8f, 0.45f * s }, { 1.0f, 0.4f * s } }, 8); });
}

// The same at both ends, so that cars drive on here and off there.
void ferry(Builder &b)
{
	const Tint keel = paint(0.85f, 0.32f, 0.16f, 0.3f, 0.7f), hull = paint(0.17f, 0.46f, 0.27f, 0.16f, 0.5f), lime = paint(0.46f, 0.66f, 0.20f, 0.14f, 0.55f), leaf = paint(0.35f, 0.53f, 0.14f, 0.14f, 0.6f), white = paint(0.82f, 0.83f, 0.82f, 0.05f, 0.5f), roof = paint(0.86f, 0.86f, 0.845f, 0.06f, 0.6f), grey = paint(0.60f, 0.61f, 0.61f, 0.15f, 0.5f), black = paint(0.10f, 0.10f, 0.11f, 0.05f, 0.5f);
	const Tint glass = { 0.055f, 0.095f, 0.14f, 0.06f };
	auto half = [](float x) { const float t = std::fabs(x) / 73.4f; return 24.0f - 11.8f * std::pow(t, 3.2f); };
	auto deck = [](float x) { const float t = std::fabs(x) / 73.4f; return 4.5f + 3.2f * t * t; };
	std::vector<Rib> ribs;
	for (float x : { 73.4f, 66.0f, 55.0f, 40.0f, 22.0f, 0.0f, -22.0f, -40.0f, -55.0f, -66.0f, -73.4f })
	{
		const float w = half(x), z = deck(x);
		ribs.push_back({ { x * 0.86f, w * 0.80f, -14.0f }, { x * 0.90f, w * 0.93f, -9.3f }, { x * 0.96f, w * 1.0f, z - 6.2f }, { x, w + 0.3f, z } });
	}
	b.on("HULL", "CVFERRY01");
	planking(b, ribs, 0, 1, keel);
	planking(b, ribs, 1, 3, hull);
	rubbing(b, ribs, 1, 0.5f, 0.25f, 0.2f, 0.25f, white);
	rubbing(b, ribs, 2, 0.6f, 0.7f, 0.5f, 0.5f, black);
	const Tint brown = { 0.36f, 0.215f, 0.10f, 0.8f, 0.0f, Wood };
	rubbing(b, ribs, 3, 0.9f, 0.6f, 0.7f, 0.5f, brown);
	decking(b, ribs, 0.8f, -0.25f, { 0.55f, 0.36f, 0.185f, 0.8f, 0.0f, Wood });
	for (float s : { 1.0f, -1.0f }) // rubber where it meets the quay, posts for ropes
	{
		b.use(kRubber);
		for (float y : { -9.0f, -3.0f, 3.0f, 9.0f })
			b.box(std::min(s * 73.2f, s * 74.2f), std::max(s * 73.2f, s * 74.2f), y - 1.3f, y + 1.3f, 1.5f, 7.4f, 0.2f);
		for (float y : { -11.6f, 11.6f })
			bitts(b, { s * 70.0f, y, 7.6f }, 1.0f, black);
		b.use(kWhite); // lanes for the cars
		for (float x : { 52.0f, 62.0f })
			b.box(s * x - 2.6f, s * x + 2.6f, -0.25f, 0.25f, deck(x) + 0.2f, deck(x) + 0.95f - 0.6f * (x < 60.0f ? 1.0f : 0.8f));
	}
	// Walls along the car deck: sheets framed in lighter green; between them open to look through.
	const float xs[6] = { 65.0f, 55.0f, 44.0f, 32.0f, 20.0f, 8.8f };
	auto wall = [&](float x) { return std::min(half(x) - 1.6f, 21.0f); };
	for (float e : { 1.0f, -1.0f })
		for (float s : { 1.0f, -1.0f })
		{
			std::vector<Ring> all;
			for (float x : xs)
				all.push_back({ { e * x, s * (wall(x) - 1.0f), deck(x) }, { e * x, s * wall(x), deck(x) }, { e * x, s * wall(x), 26.2f }, { e * x, s * (wall(x) - 1.0f), 26.2f } });
			b.use(leaf);
			b.block(all);
			for (int i = 0; i < 5; ++i)
			{
				const float x0 = e * xs[i], x1 = e * xs[i + 1], y0 = s * wall(xs[i]), y1 = s * wall(xs[i + 1]), z0 = deck(xs[i]), z1 = deck(xs[i + 1]);
				const V3 p = { x0, y0, z0 }, q = { x1, y1, z1 }, P = { x0, y0, 26.0f }, Q = { x1, y1, 26.0f };
				const Quad w = e * s > 0.0f ? Quad{ p, q, Q, P } : Quad{ q, p, P, Q };
				b.use(leaf);
				const bool open = i == 1 || i == 3;
				pane(b, w.part(0.03f, open ? 0.34f : 0.03f, 0.97f, 0.97f), lime, 1.0f, 0.35f, open ? Tint{ 0.055f, 0.085f, 0.035f, 0.5f } : leaf);
				if (open)
				{
					b.use(leaf);
					pane(b, w.part(0.03f, 0.03f, 0.97f, 0.3f), lime, 0.7f, 0.35f, leaf);
				}
			}
			b.use(lime);
			b.box(std::min(e * 64.6f, e * 66.0f), std::max(e * 64.6f, e * 66.0f), std::min(s * (wall(65.0f) - 1.6f), s * (wall(65.0f) + 0.4f)), std::max(s * (wall(65.0f) - 1.6f), s * (wall(65.0f) + 0.4f)), 6.6f, 26.2f, 0.15f);
		}
	b.use(leaf); // the engines' casing in the middle of the car deck
	b.box(-26.0f, 26.0f, -3.4f, 3.4f, 4.5f, 26.2f);
	b.use(lime, true); // stair towers amidships
	b.box(-9.0f, 9.0f, 15.0f, 22.3f, 4.5f, 41.0f, 0.3f);
	b.use(white, true);
	row(b, { 3.5f, 0.0f, 0.0f }, 5, [&] { b.box(-7.6f, -6.4f, 22.2f, 22.7f, 5.2f, 40.5f, 0.1f); });
	b.use(leaf, true);
	b.plaque({ 0.0f, 22.3f, 15.0f }, kOnLeft, kUp, 1.7f, 7.0f, 0.2f, 0.05f);
	// The deck for the passengers: a plan like a lens, pointed at both ends.
	auto lens = [](float in, float z, float k = 1.0f) {
		const Line p = { { 68.8f, 0.0f }, { 61.5f, 11.4f }, { 45.0f, 19.6f }, { 22.0f, 23.8f }, { -22.0f, 23.8f }, { -45.0f, 19.6f }, { -61.5f, 11.4f }, { -68.8f, 0.0f } };
		Ring r;
		for (P2 q : p)
			r.push_back({ q.x * k, std::max(q.y - in, 0.0f), z });
		for (size_t i = p.size() - 1u; --i > 0u;)
			r.push_back({ p[i].x * k, -std::max(p[i].y - in, 0.0f), z });
		return r;
	};
	b.use(leaf);
	b.block({ lens(0.2f, 25.4f), lens(-0.2f, 25.8f), lens(-0.2f, 28.3f) });
	b.use(white);
	b.block({ lens(-0.45f, 28.1f), lens(-0.45f, 28.7f) });
	b.block({ rectAt(-23.0f, 23.0f, -16.6f, 16.6f, 28.4f), rectAt(-23.0f, 23.0f, -16.6f, 16.6f, 43.0f) }, false, false);
	for (float e : { 1.0f, -1.0f })
	{
		auto house = [&](float z, float k) { return Ring{ { e * 68.0f * k, 0.0f, z }, { e * 60.8f * k, 11.1f * k, z }, { e * 44.6f * k, 19.2f * k, z }, { e * 22.0f, 23.2f * k, z }, { e * 22.0f, -23.2f * k, z }, { e * 44.6f * k, -19.2f * k, z }, { e * 60.8f * k, -11.1f * k, z } }; };
		const Ring low = house(28.6f, 1.0f), high = house(43.0f, 0.965f);
		b.use(white);
		b.block({ low, high }, false, false);
		for (float s : { 1.0f, -1.0f })
			for (int i = 0; i < 3; ++i)
			{
				const size_t a = static_cast<size_t>(s > 0.0f ? i : (7 - i) % 7), c = static_cast<size_t>(s > 0.0f ? i + 1 : 6 - i);
				const Quad w = e * s > 0.0f ? Quad{ low[a], low[c], high[c], high[a] } : Quad{ low[c], low[a], high[a], high[c] };
				const int n = i == 0 ? 2 : i == 1 ? 3 : 3;
				for (int k = 0; k < n; ++k)
				{
					const float u0 = 0.07f + 0.88f * static_cast<float>(k) / static_cast<float>(n), u1 = u0 + 0.88f / static_cast<float>(n) - 0.03f;
					b.use(white);
					pane(b, w.part(u0, 0.42f, u1, 0.86f), grey, 0.4f, 0.2f, glass);
				}
				// Life rings along the green edge.
				for (int k = 0; i > 0 && k < 3; ++k)
				{
					const float u = 0.17f + 0.33f * static_cast<float>(k);
					const V3 p = w.at(u, 0.0f), out = { w.out().x, w.out().y, 0.0f };
					lifeRing(b, { p.x + unit(out).x * 0.75f, p.y + unit(out).y * 0.75f, 27.0f }, out, 1.9f);
				}
			}
		for (float s : { 1.0f, -1.0f }) // doors and windows on the balcony
			for (float z : { 31.0f, 36.0f })
				for (float x : { 12.2f, 16.0f, 19.8f })
				{
					const Quad w = s > 0.0f ? Quad{ { e * x + 1.6f, 16.6f, z }, { e * x - 1.6f, 16.6f, z }, { e * x - 1.6f, 16.6f, z + 4.2f }, { e * x + 1.6f, 16.6f, z + 4.2f } } : Quad{ { e * x - 1.6f, -16.6f, z }, { e * x + 1.6f, -16.6f, z }, { e * x + 1.6f, -16.6f, z + 4.2f }, { e * x - 1.6f, -16.6f, z + 4.2f } };
					b.use(white);
					pane(b, w, grey, 0.35f, 0.2f, glass);
				}
	}
	b.use(roof);
	b.block({ lens(-0.2f, 42.8f, 0.965f), lens(-0.3f, 43.3f, 0.965f), lens(0.6f, 43.9f, 0.955f) });
	b.use(grey); // seams and a gutter on the roof
	for (float x : { -34.0f, -12.5f, 12.5f, 28.0f })
		b.box(x - 0.2f, x + 0.2f, -20.0f, 20.0f, 43.8f, 44.05f);
	// The wheelhouse.
	const Box4 house = { 30.8f, 47.4f, 6.9f, 43.8f, 31.2f, 47.0f, 6.7f, 54.6f };
	b.use(white);
	house.draw(b);
	b.use(leaf);
	b.block({ rectAt(30.4f, 47.8f, -7.3f, 7.3f, 43.8f), rectAt(30.5f, 47.7f, -7.2f, 7.2f, 47.0f) });
	b.use(white);
	for (int i = 0; i < 4; ++i)
		pane(b, house.front().part(0.05f + 0.23f * static_cast<float>(i), 0.42f, 0.255f + 0.23f * static_cast<float>(i), 0.86f), grey, 0.3f, 0.2f, glass);
	for (int i = 0; i < 4; ++i)
	{
		b.use(white, true);
		pane(b, house.left().part(0.06f + 0.23f * static_cast<float>(i), 0.42f, 0.25f + 0.23f * static_cast<float>(i), 0.86f), grey, 0.3f, 0.2f, glass);
	}
	b.use(leaf);
	b.plaque({ 30.95f, 0.0f, 48.6f }, kOnBack, kUp, 3.0f, 8.0f, 0.2f, 0.06f);
	b.use(lime);
	b.block({ rectAt(28.8f, 49.4f, -8.4f, 8.4f, 54.4f), rectAt(28.7f, 49.5f, -8.5f, 8.5f, 55.2f), rectAt(30.0f, 48.2f, -7.2f, 7.2f, 55.8f) });
	b.use(grey); // its searchlight and radar
	b.rod({ 49.4f, 0.0f, 55.0f }, { 50.0f, 0.0f, 57.0f }, 0.3f, 6);
	b.turned({ 48.6f, 0.0f, 57.6f }, { 51.2f, 0.0f, 57.2f }, { { 0.0f, 0.9f }, { 0.8f, 1.5f }, { 1.0f, 1.5f } }, 12);
	b.use(kLamp);
	b.turned({ 51.15f, 0.0f, 57.2f }, { 51.5f, 0.0f, 57.15f }, { { 0.0f, 1.3f }, { 1.0f, 0.0f } }, 12, false);
	b.use(kWhiteTin);
	b.rod({ 35.0f, 0.0f, 55.6f }, { 35.0f, 0.0f, 58.4f }, 0.35f, 7);
	b.box(34.6f, 35.4f, -3.2f, 3.2f, 58.2f, 58.9f, 0.12f);
	// The funnel, oval with bands; behind it a long locker.
	auto round = [](float z, float k) { Ring r; for (int i = 0; i < 18; ++i) { const float a = 0.3490659f * static_cast<float>(i); r.push_back({ 6.0f * k * std::cos(a) - 0.12f * (z - 43.8f), 3.6f * k * std::sin(a), z }); } return r; };
	const float cuts[6] = { 43.6f, 46.6f, 49.4f, 51.4f, 54.4f, 57.4f };
	for (int i = 0; i < 5; ++i)
	{
		b.use(i & 1 ? black : white);
		b.skin({ round(cuts[i], i & 1 ? 1.02f : 1.0f), round(cuts[i + 1], i & 1 ? 1.02f : 1.0f) }, true, true, 0.6f);
	}
	b.use(black);
	b.skin({ round(57.2f, 1.06f), round(58.0f, 1.06f) }, true, true, 0.6f);
	b.use(kIron);
	for (float x : { -3.4f, 0.8f })
		b.turned({ x, 0.0f, 57.6f }, { x - 0.2f, 0.0f, 59.4f }, { { 0.0f, 0.8f }, { 1.0f, 0.8f }, { 1.0f, 0.6f }, { 0.6f, 0.0f } }, 9, false);
	b.use(lime);
	b.box(-27.0f, -6.8f, -2.1f, 2.1f, 43.8f, 48.6f, 0.25f);
	b.use(leaf, true);
	row(b, { -4.9f, 0.0f, 0.0f }, 4, [&] { b.plaque({ -9.6f, 2.1f, 46.1f }, kOnLeft, kUp, 4.0f, 3.4f, 0.14f, 0.05f); });
	for (float x : { 30.5f, -30.5f }) // rafts in their boxes
	{
		if (x > 0.0f)
			x = 23.0f;
		b.use(grey, true);
		b.box(x - 5.2f, x + 5.2f, 11.4f, 17.2f, 43.8f, 46.4f, 0.3f);
		b.use(white, true);
		b.box(x - 4.4f, x + 4.4f, 12.2f, 16.4f, 46.3f, 46.8f, 0.15f);
		b.use(kRed, true);
		b.box(x - 1.6f, x + 1.6f, 14.0f, 14.6f, 46.75f, 46.95f);
	}
	// A mast on two stays.
	b.use(kDullTin);
	b.turned({ -46.0f, 0.0f, 43.6f }, { -46.0f, 0.0f, 71.6f }, { { 0.0f, 0.75f }, { 0.55f, 0.6f }, { 0.56f, 0.35f }, { 1.0f, 0.14f } }, 9);
	b.use(kDullTin, true);
	b.rod({ -38.0f, 5.4f, 43.8f }, { -46.0f, 0.2f, 59.0f }, 0.45f, 7);
	b.use(kDullTin);
	b.rod({ -46.0f, -3.4f, 63.0f }, { -46.0f, 3.4f, 63.0f }, 0.2f, 6);
	b.box(-47.2f, -45.0f, -0.8f, 0.8f, 59.6f, 61.4f, 0.2f);
	b.use(kLamp);
	b.turned({ -47.2f, 0.0f, 60.5f }, { -47.7f, 0.0f, 60.5f }, { { 0.0f, 0.8f }, { 1.0f, 0.4f } }, 9);
	b.on("RAILINGS", "RAILINGS01");
	for (float s : { 1.0f, -1.0f })
		for (float e : { 1.0f, -1.0f })
			rails(b, { e * 9.4f, s * 23.4f, 28.6f }, { e * 22.0f, s * 23.4f, 28.6f }, 4.4f, 5, kWhite, 0.2f);
}

// A harbour tug: a sheer that sweeps up to a bow hung with tyres, the bridge well forward.
void tug(Builder &b)
{
	const Tint keel = paint(0.68f, 0.22f, 0.09f, 0.3f, 0.7f), blue = paint(0.06f, 0.25f, 0.62f, 0.2f, 0.45f), white = paint(0.80f, 0.79f, 0.77f, 0.2f, 0.5f), casing = paint(0.68f, 0.67f, 0.655f, 0.3f, 0.55f), slate = paint(0.20f, 0.205f, 0.215f, 0.12f, 0.7f), brown = paint(0.24f, 0.18f, 0.16f, 0.35f, 0.6f), brass = paint(0.62f, 0.52f, 0.33f, 0.12f, 0.45f), grey = paint(0.55f, 0.53f, 0.52f, 0.25f, 0.5f);
	const Tint glass = { 0.17f, 0.19f, 0.25f, 0.06f };
	std::vector<Rib> ribs;
	const float shape[9][4] = { { 26.6f, 0.9f, 9.0f, 21.4f }, { 24.4f, 4.4f, 8.6f, 19.8f }, { 20.4f, 8.6f, 8.0f, 17.0f }, { 15.0f, 11.9f, 7.2f, 13.0f }, { 6.0f, 13.7f, 6.0f, 5.4f }, { -6.0f, 13.8f, 4.5f, -5.6f }, { -15.0f, 12.0f, 3.6f, -14.0f }, { -22.6f, 9.4f, 3.1f, -20.6f }, { -26.4f, 6.2f, 3.0f, -23.0f } };
	for (const auto &s : shape)
	{
		const float w = s[1], z = s[2], f = 0.2f + 0.8f * std::min(w / 12.0f, 1.0f);
		ribs.push_back({ { s[3], w * 0.78f * f, 0.0f }, { s[3] + (s[0] - s[3]) * 0.3f, w * 0.90f, 1.0f }, { s[3] + (s[0] - s[3]) * 0.42f, w * 0.95f, std::min(2.4f, z - 0.8f) }, { s[0], w, z } });
	}
	b.on("HULL", "CHASSIS");
	planking(b, ribs, 0, 2, keel);
	planking(b, ribs, 2, 3, blue);
	rubbing(b, ribs, 3, 0.9f, 0.3f, 0.5f, 0.75f, white);
	b.use(white);
	b.box(-26.7f, -25.7f, -6.4f, 6.4f, 2.5f, 3.75f, 0.08f);
	decking(b, ribs, 0.6f, -0.12f, { 0.42f, 0.32f, 0.235f, 0.85f, 0.0f, Wood });
	// Thick black rubber round the bow, tyres down the sides.
	std::vector<Rib> bow(ribs.begin(), ribs.begin() + 4);
	const Rib &stem = ribs.front();
	bow.insert(bow.begin(), { { stem[0].x, 0.0f, stem[0].z }, { stem[1].x + 0.2f, 0.0f, stem[1].z }, { stem[2].x + 0.3f, 0.0f, stem[2].z }, { stem[3].x + 0.3f, 0.0f, stem[3].z } });
	std::vector<Ring> pad;
	for (const Rib &r : bow)
	{
		const V3 lo = r[1] + (r[3] - r[1]) * 0.12f, hi = r[1] + (r[3] - r[1]) * 0.9f, out = { r[3].y < 6.0f ? 0.9f : 0.3f, r[3].y > 0.0f ? 0.65f : 0.0f, 0.0f };
		pad.push_back({ lo - kLeft * std::min(0.5f, lo.y), lo + out, hi + out, hi - kLeft * std::min(0.5f, hi.y) });
	}
	b.use({ 0.075f, 0.075f, 0.08f, 0.9f }, true);
	b.block(pad);
	b.use(kRubber, true);
	for (int i = 0; i < 3; ++i) // ribs in it
	{
		std::vector<Ring> all;
		const float t = 0.25f + 0.25f * static_cast<float>(i);
		for (const Rib &r : bow)
		{
			const V3 p = r[1] + (r[3] - r[1]) * t, out = { r[3].y < 6.0f ? 1.2f : 0.45f, r[3].y > 0.0f ? 0.95f : 0.0f, 0.0f };
			all.push_back({ p - kUp * 0.4f, p + out - kUp * 0.3f, p + out + kUp * 0.3f, p + kUp * 0.4f });
		}
		b.block(all);
	}
	for (float s : { 1.0f, -1.0f })
		for (const V3 &at : { V3{ 9.4f, 13.0f, 4.2f }, V3{ 2.0f, 13.6f, 3.7f }, V3{ -5.4f, 13.5f, 3.1f }, V3{ -12.0f, 12.3f, 2.5f } })
		{
			fender(b, { at.x, s * (at.y - 0.3f), at.z }, { at.x < -9.0f ? -0.2f : 0.05f, s, 0.0f }, 1.45f);
			b.use(kUnder);
			b.rod({ at.x, s * at.y, at.z + 1.0f }, { at.x, s * (at.y + 0.2f), at.z + 3.0f }, 0.1f, 4);
		}
	// The casing with sloping sides, the engine house, its funnel.
	b.use(casing);
	b.block({ rectAt(-14.4f, 17.2f, -8.6f, 8.6f, 3.0f), rectAt(-13.8f, 15.8f, -7.4f, 7.4f, 9.6f) });
	b.use(white, true);
	b.box(-13.9f, 11.0f, 7.1f, 7.6f, 9.35f, 9.85f, 0.06f);
	b.use(brown);
	b.block({ { { -4.0f, -4.4f, 9.6f }, { -4.0f, 4.4f, 9.6f }, { -12.0f, 3.0f, 9.6f }, { -12.0f, -3.0f, 9.6f } }, { { -4.0f, -4.4f, 15.0f }, { -4.0f, 4.4f, 15.0f }, { -11.6f, 3.0f, 13.4f }, { -11.6f, -3.0f, 13.4f } } });
	b.use(white, true);
	b.plaque({ -8.0f, 3.75f, 11.6f }, { -1.0f, -0.17f, 0.0f }, kUp, 4.6f, 3.0f, 0.2f, 0.06f);
	b.use(kGrille, true);
	b.louvre({ -8.0f, 3.95f, 11.6f }, { -1.0f, -0.17f, 0.0f }, kUp, 3.6f, 2.2f, 4, 0.12f);
	b.use(paint(0.36f, 0.24f, 0.23f, 0.4f, 0.5f));
	b.turned({ -7.8f, 0.0f, 13.4f }, { -8.2f, 0.0f, 20.0f }, { { 0.0f, 1.8f }, { 0.08f, 1.5f }, { 0.68f, 1.5f }, { 0.69f, 1.62f }, { 0.94f, 1.62f }, { 1.0f, 1.5f }, { 1.0f, 1.2f }, { 0.8f, 1.1f }, { 0.8f, 0.0f } }, 14, false);
	b.use(paint(0.74f, 0.54f, 0.12f, 0.15f));
	b.turned({ -7.98f, 0.0f, 16.6f }, { -8.06f, 0.0f, 17.7f }, { { 0.0f, 1.55f }, { 1.0f, 1.55f } }, 14, false);
	// Gear on the decks: a winch astern, bitts, coils of rope, vents.
	b.use(brown);
	b.box(-20.0f, -16.4f, -3.0f, 3.0f, 3.2f, 4.2f, 0.12f);
	b.use(kIron);
	b.turned({ -18.2f, -2.4f, 5.4f }, { -18.2f, 2.4f, 5.4f }, { { 0.0f, 1.6f }, { 0.08f, 1.6f }, { 0.1f, 0.9f }, { 0.9f, 0.9f }, { 0.92f, 1.6f }, { 1.0f, 1.6f } }, 12);
	b.use(kRope);
	b.turned({ -18.2f, -1.9f, 5.4f }, { -18.2f, 1.9f, 5.4f }, { { 0.0f, 1.25f }, { 1.0f, 1.25f } }, 12, false);
	for (float y : { -7.4f, 7.4f })
	{
		bitts(b, { -21.8f, y, 3.2f }, 0.9f, kIron);
		bitts(b, { 19.0f, y * 0.86f, 8.0f }, 0.9f, kIron);
		b.use(kRope);
		b.turned({ -16.6f, y * 1.2f, 3.7f }, { -16.6f, y * 1.2f, 4.5f }, { { 0.0f, 1.2f }, { 0.3f, 1.3f }, { 0.6f, 1.15f }, { 1.0f, 1.1f }, { 1.0f, 0.6f }, { 0.2f, 0.5f } }, 12, false);
	}
	b.use(kIron);
	b.turned({ 25.2f, 0.0f, 8.8f }, { 25.2f, 0.0f, 11.0f }, { { 0.0f, 0.7f }, { 0.7f, 0.7f }, { 0.75f, 0.95f }, { 1.0f, 0.85f } }, 9);
	b.use(white, true); // cowls that catch the wind
	b.turned({ -12.8f, 5.4f, 9.6f }, { -12.8f, 5.4f, 11.8f }, { { 0.0f, 0.45f }, { 1.0f, 0.45f } }, 8);
	b.turned({ -13.2f, 5.4f, 12.2f }, { -12.0f, 5.4f, 12.3f }, { { 0.0f, 0.2f }, { 0.3f, 0.65f }, { 1.0f, 0.85f }, { 1.0f, 0.65f }, { 0.4f, 0.0f } }, 10, false);

	b.on("BRIDGE", "CABIN");
	const Ring low = { { 7.6f, 0.0f, 9.4f }, { 4.8f, 4.6f, 9.4f }, { -4.4f, 4.6f, 9.4f }, { -4.4f, -4.6f, 9.4f }, { 4.8f, -4.6f, 9.4f } }, mid = { { 7.7f, 0.0f, 12.8f }, { 4.85f, 4.65f, 12.8f }, { -4.4f, 4.65f, 12.8f }, { -4.4f, -4.65f, 12.8f }, { 4.85f, -4.65f, 12.8f } }, top = { { 8.5f, 0.0f, 16.4f }, { 5.3f, 4.8f, 16.4f }, { -4.4f, 4.7f, 16.4f }, { -4.4f, -4.7f, 16.4f }, { 5.3f, -4.8f, 16.4f } };
	b.use(white);
	b.block({ low, mid, top });
	auto side = [&](size_t i, size_t j) { return Quad{ mid[i], mid[j], top[j], top[i] }; };
	for (int k = 0; k < 2; ++k)
	{
		const float u = 0.05f + 0.47f * static_cast<float>(k);
		b.use(white);
		pane(b, side(0, 1).part(u, 0.1f, u + 0.43f, 0.88f), grey, 0.22f, 0.14f, glass);
		pane(b, side(4, 0).part(u, 0.1f, u + 0.43f, 0.88f), grey, 0.22f, 0.14f, glass);
		pane(b, side(1, 2).part(k ? 0.42f : 0.06f, 0.12f, k ? 0.7f : 0.39f, 0.86f), grey, 0.22f, 0.14f, glass);
		pane(b, side(3, 4).part(k ? 0.61f : 0.30f, 0.12f, k ? 0.94f : 0.58f, 0.86f), grey, 0.22f, 0.14f, glass);
	}
	b.use(brown, true);
	b.plaque({ -3.0f, 4.64f, 12.2f }, kOnLeft, kUp, 1.9f, 5.2f, 0.16f, 0.05f);
	for (float s : { 1.0f, -1.0f })
		for (float x : { 3.0f, 0.2f })
			lifeRing(b, { x, s * 4.62f, 11.2f }, { 0.0f, s, 0.0f }, 1.1f);
	b.use(slate);
	auto lid = [&](float by, float z) { Ring r = top; for (V3 &p : r) { p.x += p.x > 6.0f ? by * 1.4f : p.x > 0.0f ? by * 0.6f : -by; p.y += p.y > 1.0f ? by : p.y < -1.0f ? -by : 0.0f; p.z = z; } return r; };
	b.block({ lid(0.5f, 16.3f), lid(0.5f, 16.9f), lid(-0.3f, 17.2f) });
	b.use(kDullTin);
	b.turned({ 6.4f, 0.0f, 17.8f }, { 7.8f, 0.0f, 17.7f }, { { 0.0f, 0.5f }, { 0.8f, 0.85f }, { 1.0f, 0.85f } }, 10);
	b.rod({ 6.8f, 0.0f, 17.0f }, { 6.8f, 0.0f, 17.6f }, 0.2f, 5);
	b.use(kLamp);
	b.turned({ 7.75f, 0.0f, 17.7f }, { 8.0f, 0.0f, 17.68f }, { { 0.0f, 0.72f }, { 1.0f, 0.0f } }, 10, false);
	b.use(kRed);
	b.box(3.0f, 3.8f, 4.0f, 4.6f, 17.1f, 17.9f, 0.1f);
	b.use({ 0.05f, 0.55f, 0.20f, 0.3f });
	b.box(3.0f, 3.8f, -4.6f, -4.0f, 17.1f, 17.9f, 0.1f);

	b.on("MAST", "ANTENNAS");
	b.use(grey);
	const V3 feet[3] = { { 1.0f, -0.9f, 17.0f }, { 1.0f, 0.9f, 17.0f }, { -0.8f, 0.0f, 17.0f } }, tips[3] = { { 0.5f, -0.45f, 35.6f }, { 0.5f, 0.45f, 35.6f }, { -0.6f, 0.0f, 35.6f } };
	for (int i = 0; i < 3; ++i)
	{
		bar(b, feet[i], tips[i], 0.14f);
		const int j = (i + 1) % 3;
		for (int k = 0; k < 7; ++k)
		{
			const float t0 = static_cast<float>(k) / 7.0f, t1 = t0 + 1.0f / 7.0f;
			bar(b, mix(feet[i], tips[i], t0), mix(feet[j], tips[j], t1), 0.09f);
		}
	}
	b.rod({ 0.0f, -2.8f, 29.4f }, { 0.0f, 2.8f, 29.4f }, 0.14f, 5);
	b.use(kWhiteTin);
	b.box(0.6f, 1.2f, -2.0f, 2.0f, 24.6f, 25.2f, 0.1f); // radar
	b.rod({ 0.9f, 0.0f, 23.6f }, { 0.9f, 0.0f, 24.7f }, 0.3f, 7);
	b.use(kLamp);
	for (float z : { 27.0f, 31.6f, 35.6f })
		b.turned({ 0.2f, 0.0f, z }, { 0.2f, 0.0f, z + 0.8f }, { { 0.0f, 0.35f }, { 1.0f, 0.25f } }, 7);

	b.on("HATCH", "HAZARD PLATFORM");
	b.use(paint(0.80f, 0.55f, 0.07f, 0.15f));
	b.block({ rectAt(7.9f, 13.0f, -5.7f, 5.7f, 9.2f), rectAt(8.2f, 12.4f, -5.4f, 5.4f, 10.2f) });
	b.use(kHazard);
	b.box(8.5f, 12.1f, -5.1f, 5.1f, 10.15f, 10.4f, 0.06f);

	b.on("MONITOR", "CANNON"); // throws water on fires
	b.use(brass);
	b.turned({ 20.4f, 0.0f, 7.9f }, { 20.4f, 0.0f, 11.6f }, { { 0.0f, 1.4f }, { 0.12f, 1.25f }, { 0.7f, 0.6f }, { 0.78f, 0.85f }, { 1.0f, 0.75f } }, 10);
	b.turned({ 19.4f, 0.0f, 12.0f }, { 24.4f, 0.0f, 13.2f }, { { 0.0f, 0.4f }, { 0.12f, 0.6f }, { 0.3f, 0.5f }, { 0.86f, 0.28f }, { 0.88f, 0.42f }, { 1.0f, 0.4f }, { 1.0f, 0.2f }, { 0.8f, 0.0f } }, 9, false);
	b.use(kRed);
	b.turned({ 19.8f, 0.7f, 11.6f }, { 19.8f, 1.1f, 11.6f }, { { 0.0f, 0.3f }, { 0.3f, 0.75f }, { 0.7f, 0.75f }, { 1.0f, 0.3f } }, 9);

	b.on("RAILS", "RAILS");
	for (float s : { 1.0f, -1.0f })
	{
		rails(b, { -4.8f, s * 7.2f, 9.7f }, { -13.6f, s * 7.2f, 9.7f }, 3.0f, 5, white, 0.13f);
		rails(b, { 3.6f, s * 4.4f, 17.0f }, { -3.6f, s * 4.4f, 17.0f }, 2.8f, 4, white, 0.13f);
	}
	rails(b, { -13.6f, 7.2f, 9.7f }, { -13.6f, -7.2f, 9.7f }, 3.0f, 6, white, 0.13f);
	rails(b, { -3.6f, 4.4f, 17.0f }, { -3.6f, -4.4f, 17.0f }, 2.8f, 4, white, 0.13f);
}

// A fishing boat: high in front, a low deck behind with a drum for the net.
void trawler(Builder &b)
{
	const Tint deep = paint(0.16f, 0.225f, 0.28f, 0.35f, 0.6f), hull = paint(0.165f, 0.27f, 0.37f, 0.5f, 0.55f), pale = paint(0.36f, 0.47f, 0.52f, 0.4f, 0.5f), deck = { 0.45f, 0.53f, 0.54f, 0.75f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f }, white = paint(0.80f, 0.79f, 0.76f, 0.3f, 0.5f), pole = paint(0.17f, 0.16f, 0.165f, 0.45f, 0.6f), grey = paint(0.42f, 0.43f, 0.44f, 0.3f, 0.5f);
	const Tint glass = { 0.075f, 0.10f, 0.13f, 0.06f };
	std::vector<Rib> ribs;
	const float shape[9][3] = { { 25.4f, 0.15f, 17.4f }, { 22.6f, 4.3f, 15.6f }, { 18.0f, 7.8f, 12.8f }, { 11.0f, 9.8f, 8.4f }, { 0.6f, 10.4f, 0.6f }, { -9.0f, 10.3f, -9.0f }, { -18.0f, 9.9f, -17.6f }, { -25.0f, 9.4f, -24.0f }, { -27.6f, 9.0f, -26.4f } };
	for (const auto &s : shape)
	{
		const float w = s[1], f = 0.25f + 0.75f * std::min(w / 9.0f, 1.0f), k = s[2], x = s[0];
		ribs.push_back({ { k, w * 0.66f * f, -1.3f }, { k + (x - k) * 0.3f, w * 0.88f, 1.4f }, { k + (x - k) * 0.6f, w * 0.97f, 5.0f }, { x, w, 9.2f } });
	}
	b.on("HULL", "CHASSIS");
	planking(b, ribs, 0, 2, deep);
	planking(b, ribs, 2, 3, hull);
	rubbing(b, ribs, 2, 0.6f, 0.45f, 0.3f, 0.35f, pale);
	// The forecastle: its sides go on up, its deck lies lower than they reach.
	std::vector<Rib> fore;
	for (size_t i = 0; i < 5; ++i)
	{
		const V3 p = ribs[i].back();
		const float up = i < 1 ? 1.0f : i < 2 ? 0.6f : i < 3 ? 0.25f : 0.0f;
		fore.push_back({ p, p + V3{ i < 4 ? 0.9f - 0.2f * static_cast<float>(i) : 0.0f, 0.25f, 3.2f + up } });
	}
	b.use(hull, true);
	std::vector<Ring> sides;
	for (const Rib &r : fore)
		sides.push_back({ { r[0].x, std::max(r[0].y - 0.6f, 0.0f), r[0].z }, r[0], r[1], { r[1].x, std::max(r[1].y - 0.6f, 0.0f), r[1].z } });
	b.block(sides);
	rubbing(b, fore, 1, 0.8f, 0.3f, 0.15f, 0.45f, pale);
	std::vector<Ring> floor;
	for (const Rib &r : fore)
		floor.push_back({ { r[0].x, std::max(r[0].y - 0.4f, 0.05f), 8.8f }, { r[0].x, std::max(r[0].y - 0.4f, 0.05f), 10.9f }, { r[0].x, -std::max(r[0].y - 0.4f, 0.05f), 10.9f }, { r[0].x, -std::max(r[0].y - 0.4f, 0.05f), 8.8f } });
	b.use(deck);
	b.block(floor);
	b.use(pale);
	b.box(0.3f, 0.9f, -10.3f, 10.3f, 8.8f, 11.1f, 0.1f);
	b.use(grey, true); // steps up to it, posts at its corners
	for (float z : { 9.6f, 10.4f })
		b.box(-0.5f, 0.5f, 6.8f, 8.8f, z - 0.15f, z + 0.1f);
	b.use(pale, true);
	b.turned({ 0.8f, 10.1f, 9.0f }, { 0.8f, 10.1f, 13.6f }, { { 0.0f, 0.5f }, { 0.9f, 0.5f }, { 1.0f, 0.3f } }, 8);
	// Working deck: seams, a hatch, a low wall round it.
	std::vector<Rib> aft(ribs.begin() + 4, ribs.end());
	decking(b, aft, 0.4f, -0.1f, deck);
	rubbing(b, aft, 3, 0.7f, 0.25f, 0.3f, 1.0f, pale);
	b.use(pale);
	b.box(-28.0f, -27.0f, -9.0f, 9.0f, 9.0f, 10.2f, 0.12f);
	b.use(grey);
	b.box(-13.4f, -0.2f, -0.15f, 0.15f, 9.3f, 9.4f);
	for (float x : { -13.4f, -22.8f })
		b.box(x - 0.15f, x + 0.15f, -9.4f, 9.4f, 9.3f, 9.42f);
	b.use(paint(0.38f, 0.30f, 0.22f, 0.4f, 0.7f));
	b.box(-9.6f, -3.6f, -3.4f, 3.4f, 9.2f, 10.7f, 0.2f);
	b.use(paint(0.24f, 0.36f, 0.33f, 0.25f, 0.8f)); // a cover over it, held by battens
	b.box(-9.9f, -3.3f, -3.7f, 3.7f, 10.5f, 10.95f, 0.15f);
	b.use(kOldPlank);
	for (float x : { -8.3f, -6.6f, -4.9f })
		b.box(x - 0.2f, x + 0.2f, -3.75f, 3.75f, 10.9f, 11.1f);
	// Boxes of fish, coils, floats.
	for (int i = 0; i < 4; ++i)
	{
		const float x = -4.6f - 2.7f * static_cast<float>(i % 3), z = i == 3 ? 10.7f : 9.3f;
		b.use(i % 2 ? paint(0.62f, 0.34f, 0.12f, 0.1f) : paint(0.20f, 0.36f, 0.50f, 0.1f));
		b.box(x - 1.2f, x + 1.2f, 6.0f, 8.0f, z, z + 1.4f, 0.1f);
		b.use({ 0.60f, 0.64f, 0.67f, 0.4f, 0.2f });
		b.box(x - 1.0f, x + 1.0f, 6.2f, 7.8f, z + 1.3f, z + 1.45f);
	}
	b.use(kRope);
	b.turned({ -6.0f, -7.0f, 9.3f }, { -6.0f, -7.0f, 10.3f }, { { 0.0f, 1.5f }, { 0.3f, 1.6f }, { 0.6f, 1.4f }, { 1.0f, 1.35f }, { 1.0f, 0.8f }, { 0.2f, 0.7f } }, 12, false);
	b.use(paint(0.80f, 0.33f, 0.08f, 0.05f));
	for (const V3 &at : { V3{ -10.4f, -7.6f, 9.9f }, V3{ -11.7f, -6.6f, 9.8f }, V3{ -11.3f, -8.1f, 9.75f } })
		b.turned(at - kUp * 0.6f, at + kUp * 0.6f, { { 0.0f, 0.2f }, { 0.25f, 0.65f }, { 0.5f, 0.75f }, { 0.75f, 0.65f }, { 1.0f, 0.2f } }, 9);
	// The house: pointed in front, round ports, a lid with an eave, another box on it.
	const Ring low = { { 20.2f, 0.0f, 10.8f }, { 15.8f, 4.9f, 10.8f }, { 4.4f, 4.9f, 10.8f }, { 4.4f, -4.9f, 10.8f }, { 15.8f, -4.9f, 10.8f } };
	auto at = [&](float by, float z) { Ring r = low; for (V3 &p : r) { p.x += p.x > 18.0f ? by * 1.5f : p.x > 10.0f ? by * 0.5f : -by; p.y += p.y > 1.0f ? by : p.y < -1.0f ? -by : 0.0f; p.z = z; } return r; };
	const Ring high = at(-0.15f, 16.2f);
	b.use(white);
	b.block({ low, high });
	b.block({ at(0.8f, 16.1f), at(0.8f, 16.7f), at(-0.1f, 17.05f) });
	b.use(grey);
	b.block({ at(0.12f, 10.8f), at(0.12f, 11.6f) });
	const Quad port = { low[1], low[2], high[2], high[1] }, bowLeft = { low[0], low[1], high[1], high[0] }, bowRight = { low[4], low[0], high[0], high[4] };
	for (const Quad *q : { &bowLeft, &bowRight })
	{
		b.use(white);
		for (float u : { 0.06f, 0.53f })
			pane(b, q->part(u, 0.48f, u + 0.41f, 0.88f), grey, 0.24f, 0.14f, glass);
	}
	for (float u : { 0.14f, 0.40f })
	{
		const V3 c = port.at(u, 0.6f), out = port.out();
		b.use(grey, true);
		b.turned(c, c + out * 0.35f, { { 0.0f, 1.1f }, { 1.0f, 1.0f }, { 1.0f, 0.75f } }, 12, false);
		b.use(glass, true);
		b.turned(c, c + out * 0.2f, { { 0.0f, 0.8f }, { 1.0f, 0.78f } }, 12);
	}
	b.use(paint(0.25f, 0.33f, 0.38f, 0.3f), true);
	b.plaque({ 6.6f, 4.8f, 13.2f }, kOnLeft, kUp, 2.0f, 4.4f, 0.2f, 0.06f);
	b.use(kDullTin, true);
	b.rod({ 8.4f, 5.2f, 13.6f }, { 14.6f, 5.2f, 13.6f }, 0.12f, 5);
	b.use(white);
	b.block({ rectAt(9.0f, 16.0f, -3.4f, 3.4f, 16.9f), rectAt(9.1f, 15.8f, -3.3f, 3.3f, 18.9f), rectAt(9.6f, 15.2f, -2.8f, 2.8f, 19.2f) });
	b.use(kBore, true);
	for (float x : { 11.2f, 13.8f })
		b.plaque({ x, 3.35f, 18.0f }, kOnLeft, kUp, 1.0f, 0.8f, 0.06f);
	lifeRing(b, { 9.0f, 0.0f, 18.0f }, kAft, 0.85f);
	b.use(kDullTin); // lamp, aerials and radar on it
	b.turned({ 16.6f, 0.0f, 17.9f }, { 17.8f, 0.0f, 17.8f }, { { 0.0f, 0.4f }, { 0.8f, 0.7f }, { 1.0f, 0.7f } }, 9);
	b.use(kLamp);
	b.turned({ 17.75f, 0.0f, 17.8f }, { 18.0f, 0.0f, 17.78f }, { { 0.0f, 0.6f }, { 1.0f, 0.0f } }, 9, false);
	b.use(kWhiteTin);
	b.rod({ 10.6f, 0.0f, 19.0f }, { 10.6f, 0.0f, 21.4f }, 0.25f, 6);
	b.box(10.3f, 10.9f, -1.7f, 1.7f, 21.3f, 21.8f, 0.1f);
	b.use(kUnder);
	b.rod({ 14.0f, 2.2f, 19.0f }, { 14.0f, 2.2f, 26.0f }, 0.07f, 4);
	b.use(kIron);
	b.turned({ 6.2f, -2.6f, 16.8f }, { 6.0f, -2.6f, 20.4f }, { { 0.0f, 0.55f }, { 0.9f, 0.55f }, { 1.0f, 0.4f } }, 9);
	// Two tall poles with their rigging.
	const V3 left = { 5.6f, 6.6f, 10.2f }, right = { 5.6f, -6.2f, 10.2f };
	for (const V3 &p : { left, right })
	{
		b.use(pole);
		b.turned(p, p + kUp * 27.8f, { { 0.0f, 0.75f }, { 0.06f, 0.55f }, { 0.5f, 0.48f }, { 1.0f, 0.28f } }, 9);
		b.use(kIron);
		for (float z : { 6.4f, 15.0f, 26.6f })
			b.turned(p + kUp * z, p + kUp * (z + 0.6f), { { 0.0f, 0.68f }, { 1.0f, 0.68f } }, 9);
		b.use(kUnder);
		b.rod(p + kUp * 26.8f, { 24.6f, p.y * 0.12f, 13.6f }, 0.07f, 4);
		b.rod(p + kUp * 26.8f, { -17.4f, p.y > 0.0f ? 2.9f : -2.9f, 22.4f }, 0.07f, 4);
		b.rod(p + kUp * 26.8f, { 1.0f, p.y > 0.0f ? 10.0f : -10.0f, 13.2f }, 0.07f, 4);
	}
	b.use(kIron);
	b.rod(left + kUp * 15.3f, right + kUp * 15.3f, 0.24f, 6);
	b.rod({ 5.6f, 0.2f, 25.4f }, { 5.6f, 0.2f, 23.4f }, 0.1f, 4);
	b.box(5.2f, 6.0f, -0.4f, 0.8f, 22.4f, 23.6f, 0.15f);
	// The drum with the net, between two arms that lean aft.
	const V3 hub = { -18.4f, 0.0f, 13.0f };
	b.use(paint(0.31f, 0.23f, 0.15f, 0.5f, 0.7f));
	b.use(paint(0.31f, 0.23f, 0.15f, 0.5f, 0.7f), true);
	b.turned(hub + kLeft * 1.9f, hub + kLeft * 2.3f, { { 0.0f, 3.5f }, { 0.0f, 3.6f }, { 1.0f, 3.6f }, { 1.0f, 3.1f }, { 0.4f, 2.9f }, { 0.4f, 0.9f }, { 1.0f, 0.8f }, { 1.0f, 0.0f } }, 14, false);
	for (int i = 0; i < 6; ++i)
	{
		const float a = 1.0471976f * static_cast<float>(i);
		const V3 out = { std::cos(a), 0.0f, std::sin(a) };
		b.plaque(hub + kLeft * 2.05f + out * 2.0f, cross(kLeft, out) * -1.0f, out, 0.4f, 2.3f, 0.2f);
	}
	b.use({ 0.20f, 0.34f, 0.29f, 1.0f, 0.0f, Cloth, 0.13f, 0.24f, 0.20f, 0.10f });
	b.turned(hub - kLeft * 1.9f, hub + kLeft * 1.9f, { { 0.0f, 2.6f }, { 0.12f, 2.95f }, { 0.3f, 2.8f }, { 0.5f, 3.05f }, { 0.7f, 2.8f }, { 0.88f, 2.95f }, { 1.0f, 2.6f } }, 14, false);
	b.use(pole, true);
	arm(b, { -20.4f, 2.9f, 9.2f }, { -16.2f, 2.9f, 23.2f }, 1.7f, 0.9f, 0.6f);
	arm(b, { -15.0f, 2.9f, 9.2f }, { -18.0f, 2.9f, 16.0f }, 1.0f, 0.7f, 0.5f);
	b.use(kIron);
	b.rod({ -16.7f, -2.9f, 21.8f }, { -16.7f, 2.9f, 21.8f }, 0.3f, 7);
	b.rod(hub - kLeft * 3.4f, hub + kLeft * 3.4f, 0.5f, 8);
	for (float y : { -7.2f, 7.2f })
		bitts(b, { -25.4f, y, 9.3f }, 0.8f, kIron);
	for (float s : { 1.0f, -1.0f })
		for (const V3 &f : { V3{ 9.0f, 10.0f, 7.4f }, V3{ -4.0f, 10.3f, 7.4f }, V3{ -14.0f, 10.1f, 7.4f } })
			fender(b, { f.x, s * f.y, f.z }, { 0.0f, s, 0.0f }, 1.2f);
	b.use({ 0.74f, 0.74f, 0.70f, 0.7f });
	for (float s : { 1.0f, -1.0f })
	{
		auto on = [&](size_t i, float t) { V3 p = mix(fore[i][0], fore[i][1], t); p.y *= s; return p; };
		const V3 way = s > 0.0f ? on(3, 0.55f) - on(2, 0.55f) : on(2, 0.55f) - on(3, 0.55f), up = on(2, 0.9f) - on(2, 0.1f), out = unit(cross(way, up));
		b.stencil(mix(on(2, 0.55f), on(3, 0.55f), 0.5f) + out * 0.06f, way, up, 1.9f, "PH 37");
	}
}

}

const std::vector<Design> &designsTrucks()
{
	static const std::vector<Design> s_designs = {
		bright(0.80f, { "cvbigrig", {}, {}, {}, bigRig }),
		bright(1.33f, { "cvconvoy1", {}, {}, {}, [](Builder &b) { convoyTruck(b, 0); } }),
		bright(1.06f, { "cvconvoy2", {}, {}, {}, [](Builder &b) { convoyTruck(b, 1); } }),
		bright(0.98f, { "cvconvoy4", {}, {}, {}, [](Builder &b) { convoyTruck(b, 2); } }),
		bright(1.14f, { "cvspplytrk", {}, { "cvspplytrk_d" }, { "cvspplytrk_d1" }, supplyTruck }),
		bright(1.44f, { "cvtoxspplytk", {}, { "cvtoxspplytk_d" }, {}, toxicTruck }),
		bright(1.40f, { "cvfrmrtrk", {}, { "cvfrmrtrk_d" }, {}, [](Builder &b) { slatTruck(b, false); } }),
		bright(1.73f, { "cvchkntrk", {}, { "cvchkntrk_d" }, {}, [](Builder &b) { slatTruck(b, true); } }),
		bright(1.30f, { "cvtractor", {}, { "cvtractor_d" }, {}, tractor }),
		bright(0.99f, { "cvcombine", {}, {}, {}, combine }),
		bright(1.16f, { "cvbackhoe", {}, { "cvbackhoe_d" }, { "cvbackhoe_d1" }, backhoe }),
		bright(1.15f, { "cvfklt", {}, {}, {}, forklift, false, false, 1024u }),
		bright(1.12f, { "cvcargobm", {}, {}, {}, reachStacker }),
		bright(1.06f, { "cvtrneng2", {}, {}, {}, steamEngine }),
		bright(0.88f, { "cvtrncab", {}, {}, {}, caboose }),
		bright(1.00f, { "cvtrncoal", {}, {}, {}, coalCar }),
		bright(1.24f, { "cvtrntank", {}, {}, {}, tankCar }),
		bright(1.20f, { "cvtrnbox01", {}, {}, {}, [](Builder &b) { boxCar(b, 1); } }),
		bright(1.30f, { "cvtrnbox02", {}, {}, {}, [](Builder &b) { boxCar(b, 2); } }),
		bright(1.19f, { "cvtrnbox03", {}, {}, {}, [](Builder &b) { boxCar(b, 3); } }),
		bright(0.90f, { "cvbaikflat", {}, {}, {}, [](Builder &b) { flatWagon(b, "FLATCAR", 0.0f, true); } }),
		bright(1.03f, { "cvbaikrcar", {}, {}, {}, [](Builder &b) { rocketWagon(b, true, true); } }),
		bright(1.29f, { "cvbaiktrans", {}, {}, {}, [](Builder &b) { rocketTrain(b, true); } }),
		bright(1.21f, { "cvbaiktransnr", {}, {}, {}, [](Builder &b) { rocketTrain(b, false); } }),
		bright(0.85f, { "cvairplane", {}, { "cvairplane_d" }, {}, airliner }),
		bright(1.37f, { "cvcdtpln", {}, { "cvcdtpln_d" }, {}, cropDuster }),
		bright(0.96f, { "cvcessna", {}, { "cvcessna_d" }, {}, lightPlane }),
		bright(1.13f, { "cvferry", {}, {}, {}, ferry }),
		bright(0.86f, { "cvtugboat", {}, {}, {}, tug }),
		bright(1.01f, { "cvtrowler", {}, {}, {}, trawler }),
	};
	return s_designs;
}

}
}
}
