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


// FILE: FamModelsGLA.cpp ///////////////////////////////////////////////////////////
// Fire & Manoeuvre: the GLA's vehicles; see FamModel.h.
// Old civilian and surplus machines under one coat of dusty khaki: riveted plates, stains, rust at
// the edges, bare grey pipe and ribbed iron; the team's colour on roofs, muzzles, drums and strips.
/////////////////////////////////////////////////////////////////////////////////

// GeneralsX @feature Jarrod Strachan 23/12/2026 New models: the GLA's vehicles.
#include "FamModelKitGLA.h"
#include "FamModelKitVehicles.h"

namespace GeneralsX
{
namespace Graphics
{
namespace FamModel
{
namespace
{
// ---- shared -------------------------------------------------------------------------------------

const Tint kKhaki = { 0.44f, 0.375f, 0.24f, 0.7f, 0.0f, Painted, 0.0f, 0.0f, 0.0f, 0.0f, 0.74f }, kKhakiDark = { 0.33f, 0.275f, 0.175f, 0.75f, 0.0f, Painted, 0.0f, 0.0f, 0.0f, 0.0f, 0.74f }, kKhakiSmooth = { 0.44f, 0.375f, 0.24f, 0.7f, 0.0f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.70f },
	kSaloon = { 0.455f, 0.375f, 0.225f, 0.65f, 0.0f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.76f }, kSaloonLow = { 0.34f, 0.245f, 0.135f, 0.7f, 0.0f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.78f }, kTrim = { 0.56f, 0.54f, 0.48f, 0.5f, 0.0f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.30f },
	kBarePipe = { 0.36f, 0.36f, 0.37f, 0.5f, 0.4f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.34f }, kRustIron = { 0.31f, 0.26f, 0.21f, 0.8f, 0.3f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.70f }, kRibSheet = { 0.46f, 0.455f, 0.45f, 0.55f, 0.35f, Scrap, 0.36f, 0.25f, 0.16f },
	kBedWood = { 0.27f, 0.185f, 0.115f, 0.9f, 0.0f, Wood }, kBagCloth = { 0.50f, 0.42f, 0.28f, 0.95f, 0.0f, Cloth, 0.44f, 0.36f, 0.23f, 0.5f }, kTeamWorn = { 0.97f, 0.97f, 0.97f, 0.5f, 0.0f, TeamPaint, 0.0f, 0.0f, 0.0f, 0.0f, 0.22f },
	kDirtyGlass = { 0.045f, 0.055f, 0.055f, 0.15f }, kSoot = { 0.06f, 0.057f, 0.052f, 0.85f }, kPaleHub = { 0.48f, 0.465f, 0.43f, 0.5f, 0.3f }, kTanHub = { 0.45f, 0.36f, 0.27f, 0.6f, 0.1f }, kRedWire = { 0.34f, 0.04f, 0.03f, 0.6f };

struct Axle { const char *joint; float x, y; };
// Any number of wheels, each on its joint; a wreck keeps one.
void wheels(Builder &b, const std::vector<Axle> &at, float z, float r, float width, int lugs, Tint hub)
{
	std::vector<Stamp> all;
	for (const Axle &a : at)
	{
		b.on(a.joint, a.joint);
		all.push_back({ b.part, { a.x, a.y, z }, a.y < 0.0f });
	}
	if (b.wear == Burnt)
		all = { all[1] };
	b.stamps = all;
	b.tyre({ 0.0f, 0.0f, 0.0f }, r, width, lugs, hub);
}
// A wreck sits on its belly, leaning.
void settle(Builder &b, float drop, float lean)
{
	if (b.wear == Burnt)
		b.fit = [=](V3 p) { return V3{ p.x, p.y, std::max(p.z - drop + lean * p.y, -0.6f) }; };
}
// n bolts in a row, on whichever sides the thing they hold is drawn.
void studs(Builder &b, V3 from, V3 to, V3 out, int n, float r = 0.15f)
{
	const Aside aside(b);
	const std::vector<Stamp> was = b.stamps;
	b.stamps.clear();
	for (const Stamp &s : was)
		for (int i = 0; i < n; ++i)
		{
			const V3 d = (to - from) * (n > 1 ? static_cast<float>(i) / static_cast<float>(n - 1) : 0.0f);
			b.stamps.push_back({ s.part, (s.flip ? V3{ d.x, -d.y, d.z } : d) + s.move, s.flip });
		}
	b.tint = kKhakiDark;
	b.tint.kind = Bare;
	const V3 x = unit(to - from), up = unit(cross(out, x));
	b.plaque(from, x, up, { { -r, -r * 0.6f }, { 0.0f, -r * 1.1f }, { r, -r * 0.6f }, { r, r * 0.6f }, { 0.0f, r * 1.1f }, { -r, r * 0.6f } }, r * 0.6f);
}
// A plate bolted over something, never quite straight.
void patch(Builder &b, V3 at, V3 right, V3 up, float w, float h, Tint paint = kKhaki, float askew = 0.06f)
{
	const V3 r = unit(right), u = unit(up), x = unit(r + u * askew), y = unit(u - r * askew), out = unit(cross(r, u));
	b.tint = paint;
	b.plaque(at, x, y, { { -w * 0.5f, -h * 0.46f }, { w * 0.5f, -h * 0.5f }, { w * 0.47f, h * 0.5f }, { -w * 0.5f, h * 0.47f } }, 0.18f, 0.05f);
	for (float s : { -0.38f, 0.38f })
		studs(b, at + out * 0.18f - x * (w * 0.4f) + y * (h * s), at + out * 0.18f + x * (w * 0.4f) + y * (h * s), out, 2);
}
void can(Builder &b, float x, float y, float z, Tint paint = kKhakiSmooth)
{
	b.tint = paint;
	b.box(x - 0.75f, x + 0.75f, y - 0.36f, y + 0.36f, z, z + 1.9f, 0.12f);
	b.tint = kGunmetal;
	b.box(x - 0.45f, x + 0.35f, y - 0.1f, y + 0.1f, z + 1.9f, z + 2.15f);
}
void sack(Builder &b, V3 at, float l, float w, float h, float turn = 0.0f)
{
	const Aside aside(b);
	b.tint = kBagCloth;
	b.aim(at, 0.0f, turn);
	b.skin({ Builder::oval(-l * 0.5f, 0.0f, h * 0.45f, w * 0.30f, h * 0.25f, h * 0.25f, 2.6f, 10), Builder::oval(-l * 0.36f, 0.0f, h * 0.48f, w * 0.5f, h * 0.5f, h * 0.48f, 2.6f, 10), Builder::oval(l * 0.36f, 0.0f, h * 0.48f, w * 0.5f, h * 0.5f, h * 0.48f, 2.6f, 10), Builder::oval(l * 0.5f, 0.0f, h * 0.45f, w * 0.30f, h * 0.25f, h * 0.25f, 2.6f, 10) });
}
// A spare wheel lying flat, or against something: along its axle.
void spare(Builder &b, V3 at, V3 axle, float r)
{
	const V3 n = unit(axle);
	b.tint = kRubber;
	b.turned(at, at + n * (r * 0.55f), { { 0.0f, r * 0.85f }, { 0.12f, r }, { 0.34f, r }, { 0.38f, r * 0.94f }, { 0.62f, r * 0.94f }, { 0.66f, r }, { 0.88f, r }, { 1.0f, r * 0.85f }, { 1.0f, r * 0.6f }, { 0.7f, r * 0.55f } }, 18);
	b.tint = kPaleHub;
	b.turned(at, at + n * (r * 0.52f), { { 0.0f, r * 0.55f }, { 0.82f, r * 0.52f }, { 0.83f, r * 0.24f }, { 1.0f, r * 0.18f } }, 14);
}
// Bars welded over an opening.
void bars(Builder &b, V3 at, V3 right, V3 up, float w, float h, int n, float r = 0.13f, Tint metal = kRustIron)
{
	const V3 x = unit(right), y = unit(up), out = unit(cross(x, y)) * 0.28f;
	b.tint = metal;
	for (int i = 0; i < n; ++i)
	{
		const V3 p = at + out + x * (w * ((static_cast<float>(i) + 0.5f) / static_cast<float>(n) - 0.5f));
		b.rod(p - y * (h * 0.5f), p + y * (h * 0.5f), r, 5);
	}
	for (float s : { -0.42f, 0.42f })
		b.rod(at + out + y * (h * s) - x * (w * 0.5f), at + out + y * (h * s) + x * (w * 0.5f), r, 5);
}
// An upright exhaust: a pierced sleeve below, bare pipe above.
void stack(Builder &b, V3 foot, float h, float r)
{
	b.tint = kBarePipe;
	b.turned(foot, foot + kUp * h, { { 0.0f, r }, { 1.0f, r }, { 1.0f, r * 0.72f }, { 0.94f, 0.0f } }, 12, false);
	b.tint = kKhakiSmooth;
	b.turned(foot, foot + kUp * (h * 0.52f), { { 0.0f, r * 1.5f }, { 1.0f, r * 1.5f }, { 1.0f, r } }, 12, false);
	b.tint = kSoot;
	for (float z : { 0.14f, 0.30f, 0.44f })
		for (V3 way : { kLeft, kRight, kFore, kAft })
			b.plaque(foot + way * (r * 1.44f) + kUp * (h * z), cross(kUp, way), kUp, r * 0.8f, h * 0.075f, r * 0.12f);
}
// An oil drum with two hoops, a bung in its lid.
void keg(Builder &b, V3 a, V3 c, float r, Tint paint, int sides = 14)
{
	b.tint = paint;
	b.turned(a, c, { { 0.0f, r * 0.94f }, { 0.03f, r }, { 0.31f, r }, { 0.33f, r * 1.05f }, { 0.36f, r }, { 0.64f, r }, { 0.67f, r * 1.05f }, { 0.69f, r }, { 0.97f, r }, { 1.0f, r * 0.96f }, { 1.0f, r * 0.88f }, { 0.985f, r * 0.86f } }, sides);
}
// A barrel from a to m; the last part of it a pierced brake.
void gun(Builder &b, V3 a, V3 m, float r, float brake, Tint metal, Tint end, int sides = 12)
{
	b.tint = metal;
	b.turned(a, m, { { 0.0f, r * 1.35f }, { 0.12f, r * 1.3f }, { 0.13f, r }, { 1.0f - brake, r * 0.9f } }, sides, false);
	b.tint = end;
	b.turned(a, m, { { 1.0f - brake - 0.005f, r * 0.8f }, { 1.0f - brake, r * 1.5f }, { 0.985f, r * 1.5f }, { 1.0f, r * 1.35f }, { 1.0f, r * 0.75f } }, sides, false);
	b.tint = kBore;
	b.turned(a, m, { { 1.0f, r * 0.76f }, { 0.97f, 0.0f } }, sides, false);
}
// Slots cut through a brake that lies along x: n on each side, and on top.
void slots(Builder &b, float x0, float x1, float y, float z, float r, int n)
{
	b.tint = kSoot;
	for (int i = 0; i < n; ++i)
	{
		const float step = (x1 - x0) / static_cast<float>(n), x = x0 + step * (static_cast<float>(i) + 0.5f);
		b.plaque({ x, y + r * 0.96f, z }, kOnLeft, kUp, step * 0.5f, r * 0.7f, r * 0.08f);
		b.plaque({ x, y - r * 0.96f, z }, kFore, kUp, step * 0.5f, r * 0.7f, r * 0.08f);
		b.plaque({ x, y, z + r * 0.96f }, kOnTop, kLeft, step * 0.5f, r * 0.7f, r * 0.08f);
	}
}
void lampPair(Builder &b, float x, float y, float z, float r)
{
	b.use(kGunmetal, true);
	b.turned({ x - r, y, z }, { x, y, z }, { { 0.0f, r * 0.5f }, { 0.6f, r }, { 1.0f, r } }, 12);
	b.use(kLamp, true);
	b.turned({ x, y, z }, { x + 0.08f, y, z }, { { 0.0f, r * 0.85f }, { 1.0f, r * 0.7f } }, 12);
}
// Glass in a face given by its corners: lower left, lower right, upper right, upper left as seen
// from outside; bullet holes in it.
void glaze(Builder &b, V3 p0, V3 p1, V3 p2, V3 p3, float margin, int holes = 0)
{
	const V3 c = (p0 + p1 + p2 + p3) * 0.25f, x = unit(p1 - p0), n = unit(cross(x, p3 - p0)), y = cross(n, x);
	Line shape;
	float w = 0.0f, h = 0.0f;
	for (V3 p : { p0, p1, p2, p3 })
	{
		const V3 q = p - c;
		shape.push_back({ dot(q, x), dot(q, y) });
		w = std::max(w, std::fabs(shape.back().x));
		h = std::max(h, std::fabs(shape.back().y));
	}
	for (P2 &p : shape)
		p = { p.x * (1.0f - margin / w), p.y * (1.0f - margin / h) };
	b.tint = kSoot; // its rubber seal
	Line seal = shape;
	for (P2 &p : seal)
		p = { p.x * (1.0f + 0.12f / w), p.y * (1.0f + 0.12f / h) };
	b.plaque(c, x, y, seal, 0.07f);
	b.tint = kDirtyGlass;
	b.plaque(c, x, y, shape, 0.13f);
	const float at[5][2] = { { 0.42f, 0.30f }, { -0.36f, -0.18f }, { 0.12f, -0.36f }, { -0.52f, 0.34f }, { 0.60f, -0.22f } };
	for (int i = 0; i < holes; ++i)
	{
		const V3 o = c + n * 0.13f + x * (w * at[i][0] * 0.9f) + y * (h * at[i][1]);
		b.tint = { 0.27f, 0.29f, 0.28f, 0.4f };
		b.plaque(o, x, y, { { -0.30f, -0.12f }, { -0.10f, -0.14f }, { 0.0f, -0.30f }, { 0.12f, -0.13f }, { 0.27f, -0.05f }, { 0.15f, 0.08f }, { 0.20f, 0.25f }, { 0.0f, 0.15f }, { -0.16f, 0.27f }, { -0.14f, 0.05f } }, 0.03f);
		b.tint = kBore;
		b.plaque(o + n * 0.03f, x, y, 0.17f, 0.17f, 0.02f);
	}
}
// The upper half of a cab, leaning in on all sides, glazed; its roof in the team's colour.
struct Cab { float rear, front, half, z, rearTop, frontTop, halfTop, top; };
void cabin(Builder &b, const Cab &c, Tint paint, int holes)
{
	b.use(paint);
	b.block({ rectAt(c.rear, c.front, -c.half, c.half, c.z), rectAt(c.rearTop, c.frontTop, -c.halfTop, c.halfTop, c.top) });
	glaze(b, { c.front, -c.half, c.z }, { c.front, c.half, c.z }, { c.frontTop, c.halfTop, c.top }, { c.frontTop, -c.halfTop, c.top }, 0.42f, holes);
	glaze(b, { c.rear, c.half, c.z }, { c.rear, -c.half, c.z }, { c.rearTop, -c.halfTop, c.top }, { c.rearTop, c.halfTop, c.top }, 0.55f, std::min(holes, 3));
	b.use(paint, true);
	glaze(b, { c.front, c.half, c.z }, { c.rear, c.half, c.z }, { c.rearTop, c.halfTop, c.top }, { c.frontTop, c.halfTop, c.top }, 0.50f, std::min(holes, 2));
}
void teamRoof(Builder &b, float x0, float x1, float half, float z)
{
	b.use(kTeamWorn);
	b.box(x0, x1, -half, half, z - 0.1f, z + 0.28f, 0.14f);
}
// The lower edge of a car's side from its tail to its nose, cut out round the wheels.
Line sill(float tail, float nose, float z, const std::vector<float> &axles, float hub, float r)
{
	Line way = { { tail, z } };
	const float half = std::acos(std::clamp((z - hub) / r, -1.0f, 1.0f)) * 57.29578f;
	for (float x : axles)
		Builder::arc(way, x, hub, r, 90.0f + half, 90.0f - half, 8);
	way.push_back({ nose, z });
	return way;
}
// A lip round a wheel's opening.
void archLip(Builder &b, float x, float z, float r, float y, Tint paint)
{
	Line lip;
	Builder::arc(lip, x, z, r + 0.42f, 8.0f, 172.0f, 8);
	Builder::arc(lip, x, z, r - 0.05f, 172.0f, 8.0f, 8);
	b.use(paint, true);
	b.slab(lip, y - 0.3f, y + 0.2f);
}
// A wide window smashed in: what glass is left stands round a ragged dark hole.
void smashed(Builder &b, V3 at, V3 right, V3 up, float w, float h, float turn)
{
	b.tint = kSoot;
	b.plaque(at, right, up, w + 0.3f, h + 0.3f, 0.05f);
	b.tint = { 0.21f, 0.23f, 0.22f, 0.25f };
	b.plaque(at, right, up, w, h, 0.09f);
	Line hole;
	for (int i = 0; i < 22; ++i)
	{
		const float q = 0.2856f * static_cast<float>(i), c = std::cos(q), s = std::sin(q), k = (i & 1 ? 0.80f : 0.93f) + 0.07f * std::sin(turn + 2.3f * static_cast<float>(i));
		const float box = 1.0f / std::max(std::fabs(c), std::fabs(s)); // out to the frame
		hole.push_back({ w * 0.5f * c * box * k, h * 0.5f * s * box * k });
	}
	b.tint = kBore;
	b.plaque(at, right, up, hole, 0.12f);
}
// Road wheels in a row and the tracks round them, a sprocket in front.
void crawl(Builder &b, float front, float rear, float r, int n, float y, float width, float top, float end, float nose)
{
	b.use(kTanHub, true);
	const float x0 = rear + end * 1.7f, x1 = front - nose * 1.35f, ez = top - end - 0.28f, nz = top - nose - 0.28f;
	auto clear = [&](float big, float z) { return std::sqrt(std::max((big + r) * (big + r) - (z - r - 0.3f) * (z - r - 0.3f), 0.0f)) + 0.15f; }; // so that no wheel stands in another
	const float first = std::min(x1, front - nose - 0.28f - clear(nose, nz)), last = std::max(x0, rear + end + 0.28f + clear(end, ez));
	for (int i = 0; i < n; ++i)
		b.roadWheel(last + (first - last) * static_cast<float>(i) / static_cast<float>(n - 1), y, r + 0.3f, r, width * 0.7f);
	b.roadWheel(front - nose - 0.28f, y, nz, nose, width * 0.7f, true);
	b.roadWheel(rear + end + 0.28f, y, ez, end, width * 0.7f);
	if (nose > 2.0f) // a large one shows its rim, and the holes in it
	{
		const float x = front - nose - 0.28f;
		b.use(kTanHub, true);
		b.turned({ x, y - 0.1f, nz }, { x, y + 0.12f, nz }, { { 0.0f, nose * 0.86f }, { 1.0f, nose * 0.82f }, { 1.0f, nose * 0.62f }, { 0.3f, nose * 0.58f }, { 0.3f, nose * 0.26f }, { 1.0f, nose * 0.22f } }, 18);
		b.use(kSoot, true);
		for (int i = 0; i < 6; ++i)
		{
			const float q = 1.0471976f * static_cast<float>(i);
			b.turned({ x + nose * 0.42f * std::cos(q), y - 0.1f, nz + nose * 0.42f * std::sin(q) }, { x + nose * 0.42f * std::cos(q), y - 0.02f, nz + nose * 0.42f * std::sin(q) }, { { 0.0f, nose * 0.11f }, { 1.0f, nose * 0.11f } }, 7);
		}
	}
	Line way;
	Builder::arc(way, x1, r + 0.3f, r + 0.28f, 270.0f, 298.0f, 2);
	Builder::arc(way, front - nose - 0.28f, nz, nose + 0.28f, 312.0f, 450.0f, 7);
	way.push_back({ (front + rear) * 0.5f, top - 0.12f });
	Builder::arc(way, rear + end + 0.28f, ez, end + 0.28f, 90.0f, 228.0f, 7);
	Builder::arc(way, x0, r + 0.3f, r + 0.28f, 242.0f, 270.0f, 2);
	b.tracks(way, y - width, y + 0.05f, 0.26f);
}
// A plan with cut corners.
Line cut(float x0, float x1, float half, float c)
{
	return { { x0 + c, -half }, { x1 - c, -half }, { x1, -half + c }, { x1, half - c }, { x1 - c, half }, { x0 + c, half }, { x0, half - c }, { x0, -half + c } };
}

// ---- the light tank ------------------------------------------------------------------------------

void lightTank(Builder &b)
{
	settle(b, 1.3f, 0.05f);
	b.plates = 1.0f;
	b.on("HULL", "CHASSIS");
	b.use(kKhakiDark);
	b.box(-13.2f, 10.6f, -5.6f, 5.6f, 1.7f, 5.4f, 0.2f);
	b.use(kKhaki); // a sloped bow, bolted along its seams
	b.block({ rectAt(3.0f, 11.6f, -5.6f, 5.6f, 2.4f), rectAt(3.0f, 12.6f, -5.6f, 5.6f, 5.0f), rectAt(3.0f, 9.0f, -5.4f, 5.4f, 7.2f) });
	b.block({ rectAt(-13.4f, 4.0f, -5.7f, 5.7f, 5.2f), rectAt(-13.0f, 6.4f, -5.7f, 5.7f, 7.1f) });
	studs(b, { 12.3f, -5.0f, 5.3f }, { 12.3f, 5.0f, 5.3f }, { 0.6f, 0.0f, 0.8f }, 9);
	studs(b, { 9.3f, -4.9f, 7.05f }, { 9.3f, 4.9f, 7.05f }, { 0.5f, 0.0f, 0.8f }, 9);
	// The fighting room: eight riveted faces, slits to look through.
	auto ring = [](float x0, float x1, float half, float c, float z) { return flat(cut(x0, x1, half, c), z); };
	b.use(kKhaki);
	b.block({ ring(-5.0f, 6.6f, 5.6f, 2.0f, 6.8f), ring(-5.0f, 6.4f, 5.5f, 2.0f, 7.5f), ring(-4.0f, 4.4f, 4.1f, 1.7f, 10.0f) });
	const V3 lean = unit(V3{ 0.0f, -1.4f, 2.5f });
	b.use(kKhakiDark, true);
	b.plaque({ 0.4f, 4.8f, 8.75f }, kOnLeft, lean, 5.0f, 1.5f, 0.14f, 0.05f);
	b.use(kSoot, true);
	b.plaque({ 0.4f, 4.93f, 8.8f }, kOnLeft, lean, 4.0f, 0.75f, 0.06f);
	studs(b, { 3.4f, 5.35f, 7.8f }, { -2.6f, 5.35f, 7.8f }, { 0.0f, 0.87f, 0.49f }, 7);
	studs(b, { 2.6f, 4.28f, 9.72f }, { -2.2f, 4.28f, 9.72f }, { 0.0f, 0.87f, 0.49f }, 6);
	b.use(kKhakiDark);
	b.plaque({ 5.4f, 2.4f, 8.75f }, kOnFront, { -2.0f, 0.0f, 2.5f }, 2.0f, 1.3f, 0.14f, 0.05f);
	b.use(kSoot);
	b.plaque({ 5.5f, 2.4f, 8.84f }, kOnFront, { -2.0f, 0.0f, 2.5f }, 1.3f, 0.65f, 0.06f);
	// The engine's hump, a grille to one side, its lid in the team's colour.
	b.use(kKhaki);
	b.block({ rectAt(-12.6f, -4.0f, -3.4f, 3.4f, 6.9f), rectAt(-12.4f, -4.0f, -3.4f, 3.4f, 8.9f), rectAt(-11.8f, -4.0f, -2.6f, 2.6f, 9.6f) });
	b.use(kTeamWorn);
	b.box(-10.6f, -5.0f, -2.2f, 0.4f, 9.5f, 9.85f, 0.08f);
	b.use(kSoot);
	for (int i = 0; i < 5; ++i)
		b.plaque({ -10.0f + 1.1f * static_cast<float>(i), -0.9f, 9.85f }, kOnTop, kLeft, 0.36f, 1.7f, 0.05f);
	b.use(kKhakiDark);
	b.louvre({ -8.2f, 4.55f, 7.1f }, kOnTop, kLeft, 4.8f, 1.7f, 5, 0.24f);
	b.use(kPlain);
	stack(b, { -12.6f, 4.4f, 5.4f }, 4.1f, 0.42f);
	stack(b, { -13.4f, 2.9f, 5.4f }, 4.1f, 0.42f);
	b.use(kKhakiDark);
	b.box(-13.9f, -12.0f, 2.3f, 5.0f, 5.0f, 5.5f, 0.08f);
	b.use(kTeamWorn); // a chest hung on its tail
	b.slab({ { -14.5f, 3.2f }, { -13.1f, 3.2f }, { -13.1f, 5.7f }, { -14.2f, 5.7f } }, -4.6f, -0.6f, 0.15f);
	// Guards; skirts of three plates, no two hung alike.
	b.use(kKhaki, true);
	b.box(-7.6f, 9.6f, 5.6f, 8.1f, 6.42f, 6.78f, 0.06f);
	b.use(kTeamWorn, true);
	b.box(5.6f, 8.9f, 5.7f, 8.0f, 6.76f, 7.04f, 0.06f);
	b.use(kKhaki, true);
	const float foot[3] = { 1.7f, 1.5f, 1.9f };
	for (int i = 0; i < 3; ++i)
	{
		const float x = 5.0f - 4.1f * static_cast<float>(i);
		b.box(x - 3.9f, x, 8.12f, 8.42f, foot[i], 6.7f, 0.06f);
		studs(b, { x - 0.5f, 8.42f, 6.2f }, { x - 3.4f, 8.42f, 6.2f }, kLeft, 3);
		studs(b, { x - 0.5f, 8.42f, foot[i] + 0.5f }, { x - 3.4f, 8.42f, foot[i] + 0.5f }, kLeft, 2);
	}
	// The ram: a rail in the team's colour under bare posts, a pipe tied across them.
	b.use(kKhakiDark);
	b.box(12.7f, 13.6f, -5.3f, 5.3f, 1.5f, 2.4f, 0.1f);
	b.use(kTeamWorn);
	b.box(12.6f, 13.3f, -5.0f, 5.0f, 2.5f, 4.0f, 0.1f);
	b.use(kRustIron, true);
	b.box(10.8f, 12.8f, 3.4f, 4.1f, 2.0f, 2.9f, 0.05f);
	b.use(kBarePipe);
	for (float y : { -4.4f, 0.0f, 4.4f })
		b.rod({ 13.85f, y, 1.4f }, { 13.85f, y, 6.9f }, 0.36f, 9);
	b.turned({ 14.1f, -5.5f, 6.0f }, { 14.1f, 5.5f, 6.3f }, { { 0.0f, 0.3f }, { 1.0f, 0.3f } }, 8);
	b.use(kPlain); // what the crew has tied on
	sack(b, { -6.4f, -6.9f, 6.78f }, 3.0f, 1.9f, 1.2f, 4.0f);
	can(b, 0.8f, -6.9f, 6.78f);
	can(b, 2.6f, -6.9f, 6.78f, kRustIron);
	crawl(b, 11.7f, -14.6f, 1.45f, 5, 8.05f, 2.2f, 6.2f, 1.7f, 2.55f);

	b.hidden = b.wear == Burnt;
	b.on("RACKRING", "TURRET"); // what everything on top turns on
	b.use(kKhakiDark);
	b.turned({ -0.4f, 0.1f, 9.8f }, { -0.4f, 0.1f, 10.4f }, { { 0.0f, 3.7f }, { 1.0f, 3.5f } }, 20);
	for (int up = 0; up < 2; ++up)
	{
		const float k = up ? 1.14f : 1.0f, top = up ? 13.7f : 13.1f;
		b.variant = up + 1;
		b.on(up ? "HOUSEB" : "HOUSEA", up ? "TURRETUP01" : "TURRET01", up ? "TURRETUP01" : "TURRET01");
		auto at = [&](std::vector<P2> plan, float s, float z) { Ring r; for (P2 p : plan) r.push_back({ -0.2f + p.x * k * s, 0.1f + p.y * k * s, z }); return r; };
		const std::vector<P2> plan = { { 3.3f, -1.5f }, { 3.3f, 1.5f }, { 1.0f, 3.4f }, { -2.4f, 3.4f }, { -3.7f, 1.8f }, { -3.7f, -1.8f }, { -2.4f, -3.4f }, { 1.0f, -3.4f } };
		b.use(kKhaki);
		b.block({ at(plan, 1.0f, 10.2f), at(plan, 0.98f, 10.7f), at(plan, 0.64f, top) });
		b.use(kKhaki, true);
		const V3 out = { 0.0f, 0.9f, 0.43f };
		for (int row = 0; row < 2; ++row)
			studs(b, { (row ? 0.4f : 0.7f) * k, 0.1f + (row ? 2.42f : 3.16f) * k, row ? top - 0.35f : 11.0f }, { (row ? -1.6f : -2.3f) * k, 0.1f + (row ? 2.42f : 3.16f) * k, row ? top - 0.35f : 11.0f }, out, 4);
		b.use(kTeamWorn); // a strip over the roof, the cupola standing on it
		b.box(-2.7f * k, 2.0f * k, -1.1f, 1.3f, top - 0.05f, top + 0.16f, 0.06f);
		b.use(kKhakiSmooth);
		hatch(b, -0.9f, 0.1f, top + 0.1f, 1.15f);
		b.use(kKhakiDark); // the mantlet
		b.box(1.9f, up ? 4.4f : 3.7f, -1.2f, 1.4f, 10.75f, up ? 12.9f : 12.4f, 0.25f);
		if (up) // more plates bolted round it
		{
			b.use(kKhaki, true);
			patch(b, { -0.9f, 3.62f, 11.9f }, kOnLeft, { 0.0f, -0.42f, 0.9f }, 3.4f, 2.0f, kKhakiDark);
		}
		aerial(b, { -2.4f, 1.8f, top - 0.6f }, { -3.2f, 2.1f, 16.9f });
		b.on(up ? "GUNB" : "GUNA", up ? "BARREL02" : "BARREL01", up ? "BARREL02" : "BARREL01");
		b.use(kPlain);
		const V3 a = { 3.2f, 0.1f, up ? 11.9f : 11.6f }, m = { up ? 14.5f : 12.0f, 0.1f, a.z };
		const float r = up ? 0.68f : 0.52f;
		gun(b, a, m, r, 0.36f, kKhakiSmooth, kTeamWorn);
		slots(b, a.x + (m.x - a.x) * 0.68f, m.x - 0.3f, a.y, a.z, r * 1.5f, 3);
	}
	b.variant = 0;
	// A white rocket on a rail at each side, once it has been given them.
	for (int k = 0; k < 2; ++k)
	{
		const float y = k ? 3.9f : -3.7f, in = k ? 2.2f : -2.0f;
		b.on(k ? "RAILL" : "RAILR", k ? "MISSLERACK02" : "MISSLERACK01", k ? "MISSLERACK02" : "MISSLERACK01");
		b.use(kRustIron);
		b.rod({ -1.6f, in, 12.0f }, { -1.6f, y, 12.9f }, 0.28f, 6);
		b.rod({ 0.0f, in, 12.2f }, { 0.0f, y, 14.2f }, 0.28f, 6);
		b.use(kKhakiDark);
		const V3 n = unit(V3{ -0.64f, 0.0f, 0.77f }) * 0.3f, h = { 0.0f, 0.24f, 0.0f }, low = { -2.4f, y, 12.1f }, high = { 1.2f, y, 15.0f };
		b.block({ { low - h - n, low + h - n, low + h + n, low - h + n }, { high - h - n, high + h - n, high + h + n, high - h + n } });
		b.on(k ? "ROCKETL" : "ROCKETR", k ? "WEAPONA02" : "WEAPONA01", k ? "WEAPONA02" : "WEAPONA01");
		b.use(kWhite);
		const V3 tail = V3{ -4.1f, y, 11.6f } + n * 2.6f, nose = V3{ 2.0f, y, 16.5f } + n * 1.0f, way = unit(nose - tail);
		b.turned(tail, nose, { { 0.0f, 0.36f }, { 0.03f, 0.56f }, { 0.72f, 0.56f }, { 0.88f, 0.36f }, { 1.0f, 0.04f } }, 12);
		b.use(kTeamWorn);
		b.turned(tail, nose, { { 0.60f, 0.5f }, { 0.605f, 0.63f }, { 0.68f, 0.63f }, { 0.685f, 0.5f } }, 12, false);
		for (int i = 0; i < 4; ++i)
		{
			const float q = 0.785398f + 1.5707963f * static_cast<float>(i);
			const V3 o = kLeft * std::cos(q) + cross(way, kLeft) * std::sin(q), t = cross(way, o) * 0.07f, p = tail + way * 0.2f + o * 0.4f;
			b.block({ { p - t, p + way * 2.4f - t, p + way * 0.5f + o * 0.95f - t, p - way * 0.3f + o * 0.95f - t }, { p + t, p + way * 2.4f + t, p + way * 0.5f + o * 0.95f + t, p - way * 0.3f + o * 0.95f + t } });
		}
	}
	b.hidden = false;
}

// ---- the heavy tank ------------------------------------------------------------------------------

void heavyTank(Builder &b)
{
	settle(b, 1.1f, -0.04f);
	b.plates = 1.2f;
	b.on("HULL", "CHASSIS");
	b.use(kKhakiDark);
	b.box(-12.0f, 13.0f, -6.0f, 6.0f, 1.2f, 4.6f, 0.2f);
	b.use(kKhaki);
	b.slab({ { -6.0f, 4.4f }, { 12.4f, 4.4f }, { 14.6f, 5.4f }, { 12.6f, 7.0f }, { -6.0f, 7.0f } }, -6.0f, 6.0f, 0.2f);
	// The raised stern, cut away below, a railing of pipe round it.
	b.slab({ { -17.6f, 5.9f }, { -12.2f, 2.8f }, { -5.6f, 2.8f }, { -5.6f, 7.1f }, { -17.6f, 7.5f } }, -5.6f, 5.6f, 0.2f);
	b.use(kKhakiDark);
	b.louvre({ -11.4f, 0.0f, 7.28f }, kOnTop, kLeft, 5.6f, 6.4f, 9, 0.3f);
	b.use(kBarePipe, true);
	const float rail = 11.2f;
	b.rod({ -7.6f, 5.1f, 7.0f }, { -9.6f, 5.1f, rail }, 0.3f, 8);
	b.rod({ -9.6f, 5.1f, rail }, { -17.2f, 5.1f, rail }, 0.3f, 8);
	b.rod({ -17.2f, 5.1f, 7.3f }, { -17.2f, 5.1f, rail }, 0.3f, 8);
	b.rod({ -13.2f, 5.1f, 7.3f }, { -13.2f, 5.1f, rail }, 0.24f, 8);
	b.use(kBarePipe);
	b.rod({ -17.2f, -5.1f, rail }, { -17.2f, 5.1f, rail }, 0.3f, 8);
	b.rod({ -17.2f, 0.0f, 7.3f }, { -17.2f, 0.0f, rail }, 0.24f, 8);
	stack(b, { -11.0f, -7.0f, 5.0f }, 9.0f, 0.62f);
	b.tint = kKhakiDark;
	b.box(-12.0f, -10.0f, -8.0f, -5.4f, 4.6f, 5.2f, 0.08f);
	b.use(kTeamWorn, true); // two pads behind the turret
	b.box(-6.2f, -1.0f, 1.3f, 4.9f, 6.9f, 8.3f, 0.3f);
	b.use(kRibSheet);
	b.box(-4.6f, 1.4f, -0.9f, 0.9f, 6.95f, 7.15f, 0.04f);
	// Broad guards: plates and lengths of ribbed iron in turn, lids on them.
	b.use(kKhaki, true);
	b.box(-12.6f, 13.4f, 6.0f, 10.7f, 4.7f, 5.2f, 0.1f);
	b.box(-0.6f, 5.0f, 6.4f, 10.2f, 5.15f, 5.6f, 0.12f);
	b.box(-11.6f, -7.6f, 6.6f, 10.0f, 5.15f, 5.7f, 0.12f);
	b.use(kRibSheet, true);
	b.box(5.6f, 11.6f, 6.4f, 10.2f, 5.15f, 5.45f, 0.05f);
	b.box(-7.0f, -1.2f, 6.4f, 10.2f, 5.15f, 5.45f, 0.05f);
	b.use(kBarePipe, true);
	b.box(1.2f, 3.2f, 7.4f, 9.0f, 5.55f, 5.75f, 0.05f);
	b.use(kKhaki, true);
	const float low[4] = { 1.5f, 1.2f, 1.7f, 1.3f };
	for (int i = 0; i < 4; ++i) // skirts
	{
		const float x = 12.4f - 4.3f * static_cast<float>(i);
		b.slab({ { x - 4.0f, low[i] + 0.3f }, { x - 0.3f, low[i] }, { x, 5.1f }, { x - 4.1f, 5.1f } }, 10.6f, 10.95f, 0.06f);
		studs(b, { x - 0.6f, 10.95f, 4.6f }, { x - 3.5f, 10.95f, 4.6f }, kLeft, 3, 0.18f);
	}
	// A ribbed beam across the bow, two slanting shields over it.
	b.use(kRibSheet);
	b.box(16.4f, 17.6f, -8.6f, 8.6f, 2.4f, 3.6f, 0.12f);
	b.use(kRustIron, true);
	b.box(12.4f, 16.6f, 3.0f, 3.8f, 2.6f, 3.4f, 0.06f);
	b.use(kTeamWorn, true);
	b.slab({ { 16.9f, 3.4f }, { 17.4f, 3.7f }, { 13.8f, 8.0f }, { 13.2f, 7.7f } }, 2.2f, 5.0f, 0.06f);
	b.use(kPlain);
	sack(b, { -9.6f, 8.2f, 5.7f }, 3.4f, 2.4f, 1.5f, 6.0f);
	spare(b, { 2.2f, -8.3f, 5.75f }, kUp, 1.8f);
	lampPair(b, 14.2f, 4.9f, 5.9f, 0.55f);
	crawl(b, 13.7f, -12.0f, 1.35f, 7, 10.35f, 4.2f, 4.5f, 1.55f, 1.55f);

	// Three turrets for what it has picked up, each broader and with more hung round it.
	b.hidden = b.wear == Burnt;
	struct House { const char *part, *joint; float x, r, top; };
	const House house[3] = { { "HOUSEA", "TURRET", 6.3f, 4.1f, 12.4f }, { "HOUSEB", "TURRETUP01", 7.0f, 4.7f, 12.7f }, { "HOUSEC", "TURRETUP02", 5.2f, 5.3f, 13.0f } };
	for (int i = 0; i < 3; ++i)
	{
		const House &h = house[i];
		b.variant = i + 1;
		b.on(h.part, h.joint, h.joint);
		b.use(kKhakiDark);
		b.turned({ h.x, 0.0f, 6.9f }, { h.x, 0.0f, 7.4f }, { { 0.0f, h.r + 0.7f }, { 1.0f, h.r + 0.6f } }, 18);
		b.use(kKhaki); // a drum of ten plates under a flat lid
		b.block({ flat(around(h.x, 0.0f, h.r, 10, 0.314f), 7.3f), flat(around(h.x, 0.0f, h.r * 0.90f, 10, 0.314f), h.top - 0.5f), flat(around(h.x, 0.0f, h.r * 0.84f, 10, 0.314f), h.top) });
		studs(b, { h.x - 2.6f, -1.6f, h.top }, { h.x + 2.6f, -1.6f, h.top }, kUp, 4, 0.22f);
		b.use(kKhakiDark);
		b.block({ flat(around(h.x - 0.6f, 0.4f, 1.6f, 8, 0.39f), h.top - 0.05f), flat(around(h.x - 0.6f, 0.4f, 1.4f, 8, 0.39f), h.top + 1.1f) });
		b.use(kSoot);
		b.turned({ h.x - 0.6f, 0.4f, h.top + 1.1f }, { h.x - 0.6f, 0.4f, h.top + 1.18f }, { { 0.0f, 0.9f }, { 1.0f, 0.85f } }, 12);
		b.use(kBarePipe);
		bars(b, { h.x - h.r * 0.90f, 0.0f, 9.8f }, kOnBack, kUp, 2.6f, 2.2f, 5, 0.12f, kBarePipe);
		// The shield before it, in the team's colour, bent back at its sides.
		const float face = i == 0 ? 12.4f : i == 1 ? 13.3f : 12.3f, half = i == 0 ? 3.4f : i == 1 ? 4.4f : 5.6f, top = i == 0 ? 11.8f : 11.9f;
		b.use(kKhakiDark);
		b.box(h.x + h.r * 0.6f, face, -1.5f, 1.5f, 8.3f, 11.2f, 0.25f);
		b.use(kTeamWorn);
		b.plate({ { face - 1.8f, -half - 0.9f }, { face, -half + 0.6f }, { face + 0.7f, -half + 0.6f }, { face + 0.7f, half - 0.6f }, { face, half - 0.6f }, { face - 1.8f, half + 0.9f }, { face - 2.2f, half + 0.6f }, { face - 0.1f, half - 1.0f }, { face - 0.1f, -half + 1.0f }, { face - 2.2f, -half - 0.6f } }, 7.6f, top);
		if (i > 0)
		{
			b.use(kKhaki, true); // plates stood off its flanks
			b.box(h.x - 3.4f, h.x + 2.6f, h.r + 0.9f, h.r + 1.25f, 7.6f, 11.4f, 0.08f);
			studs(b, { h.x + 2.0f, h.r + 1.25f, 10.8f }, { h.x - 2.8f, h.r + 1.25f, 10.8f }, kLeft, 4, 0.18f);
			b.use(kRustIron, true);
			b.rod({ h.x - 2.0f, h.r * 0.8f, 9.4f }, { h.x - 2.0f, h.r + 1.0f, 9.4f }, 0.22f, 5);
			b.rod({ h.x + 1.4f, h.r * 0.8f, 9.4f }, { h.x + 1.4f, h.r + 1.0f, 9.4f }, 0.22f, 5);
		}
		if (i == 2) // a rack behind, loaded
		{
			b.use(kBarePipe);
			for (float z : { 8.4f, 10.4f })
				b.rod({ h.x - h.r - 3.2f, -4.0f, z }, { h.x - h.r - 3.2f, 4.0f, z }, 0.2f, 6);
			b.use(kBarePipe, true);
			for (float z : { 8.4f, 10.4f })
				b.rod({ h.x - h.r - 3.2f, 4.0f, z }, { h.x - h.r + 1.6f, 4.0f, z }, 0.2f, 6);
			b.rod({ h.x - h.r - 3.2f, 4.0f, 8.4f }, { h.x - h.r - 3.2f, 4.0f, 10.4f }, 0.2f, 6);
			b.use(kKhakiDark);
			b.box(h.x - h.r - 3.2f, h.x - h.r + 1.4f, -4.0f, 4.0f, 8.1f, 8.4f, 0.05f);
			b.use(kPlain);
			sack(b, { h.x - h.r - 1.2f, 2.0f, 8.4f }, 3.4f, 3.0f, 1.9f);
			sack(b, { h.x - h.r - 1.2f, -1.6f, 8.4f }, 3.4f, 3.0f, 1.8f, 8.0f);
		}
		b.use(kPlain);
		aerial(b, { h.x - h.r * 0.5f, h.r * 0.55f, h.top }, { h.x - h.r * 0.5f - 1.0f, h.r * 0.6f, h.top + 3.0f });
	}
	auto barrel = [&](const char *part, const char *joint, int variant, V3 a, V3 m, float r) {
		b.variant = variant;
		b.on(part, joint, joint);
		b.use(kPlain);
		gun(b, a, m, r, 0.25f, kBarePipe, kTeamWorn, 9);
		slots(b, a.x + (m.x - a.x) * 0.78f, m.x - 0.4f, a.y, a.z, r * 1.5f, 3);
		b.tint = kKhakiSmooth; // a collar where it leaves the shield
		b.turned(a, m, { { 0.0f, r * 1.9f }, { 0.06f, r * 1.9f }, { 0.09f, r * 1.4f }, { 0.09f, r } }, 12, false);
	};
	barrel("GUNA", "BARREL01", 1, { 12.8f, 0.0f, 9.9f }, { 31.6f, 0.0f, 9.9f }, 0.66f);
	barrel("GUNB", "BARRELUP0101", 2, { 13.7f, 0.3f, 9.6f }, { 38.8f, 0.3f, 9.6f }, 0.95f);
	barrel("GUNC", "BARRELUP0201", 3, { 12.7f, -3.55f, 8.9f }, { 36.8f, -3.55f, 8.9f }, 0.88f);
	barrel("GUND", "BARRELUP0202", 3, { 12.7f, 3.5f, 8.9f }, { 36.8f, 3.5f, 8.9f }, 0.88f);
	b.variant = 0;
	b.hidden = false;
}

// ---- the quad cannon: a pickup in front, tracks behind -----------------------------------------------

void quadCannon(Builder &b)
{
	settle(b, 1.5f, 0.05f);
	b.plates = 1.2f;
	b.on("HULL", "CHASSIS");
	b.use(kRustIron);
	b.box(-15.6f, 17.6f, -3.6f, 3.6f, 2.6f, 5.4f, 0.2f);
	// The car: a square bonnet, wings standing over the wheels, a cab.
	b.use(kSaloonLow, true);
	Line side = sill(4.4f, 18.6f, 3.0f, { 15.0f }, 2.35f, 2.85f);
	side.insert(side.end(), { { 18.9f, 5.3f }, { 4.4f, 5.3f } });
	b.slab(side, 0.4f, 6.7f, 0.08f);
	b.use(kSaloon);
	b.slab({ { 4.4f, 5.2f }, { 18.9f, 5.2f }, { 18.6f, 7.2f }, { 17.6f, 7.7f }, { 11.4f, 8.2f }, { 4.4f, 8.2f } }, -6.5f, 6.5f, 0.3f);
	b.use(kTrim, true); // a worn bright line along its side
	b.box(4.6f, 18.4f, 6.45f, 6.62f, 5.55f, 5.95f, 0.03f);
	archLip(b, 15.0f, 2.35f, 2.85f, 6.7f, kSaloon);
	b.use(kKhakiDark);
	b.plaque({ 14.8f, 2.6f, 7.98f }, kOnTop, { 0.0f, 1.0f, 0.0f }, 2.2f, 1.2f, 0.12f, 0.04f);
	b.plaque({ 14.2f, -2.4f, 8.02f }, kOnTop, { 0.0f, 1.0f, 0.0f }, 2.0f, 1.2f, 0.12f, 0.04f);
	b.use(kSoot);
	for (int i = 0; i < 6; ++i)
		b.plaque({ 11.7f, -4.4f + 1.75f * static_cast<float>(i), 8.17f }, kOnTop, kLeft, 0.5f, 1.35f, 0.08f);
	const Cab cab = { 4.5f, 11.4f, 6.3f, 8.1f, 4.9f, 9.7f, 5.1f, 10.9f };
	cabin(b, cab, kSaloon, 3);
	teamRoof(b, 4.8f, 9.8f, 5.1f, 10.9f);
	b.use(kTrim);
	b.louvre({ 18.8f, 0.0f, 6.0f }, kOnFront, kUp, 8.0f, 1.7f, 5, 0.28f);
	lampPair(b, 19.0f, 5.2f, 6.1f, 0.7f);
	b.use(kRubber); // bumpers cut from old tyres
	b.box(18.8f, 19.9f, -7.6f, 7.6f, 2.9f, 4.6f, 0.2f);
	for (int i = 0; i < 9; ++i)
		b.box(19.8f, 20.0f, -7.0f + 1.65f * static_cast<float>(i), -6.2f + 1.65f * static_cast<float>(i), 3.1f, 4.4f, 0.04f);
	// The bed: dark planks on iron, bare of any wall.
	b.use(kBedWood);
	for (int i = 0; i < 7; ++i)
		b.box(-16.6f, 4.3f, -7.7f + 2.21f * static_cast<float>(i), -5.56f + 2.21f * static_cast<float>(i), 5.7f, 6.3f + 0.05f * static_cast<float>(i & 1), 0.05f);
	b.use(kRustIron);
	b.box(-16.4f, 4.4f, -7.4f, 7.4f, 5.2f, 5.75f, 0.06f);
	b.use(kRubber);
	b.box(-17.1f, -16.5f, -7.9f, 7.9f, 4.7f, 6.2f, 0.12f);
	b.use(kPlain);
	can(b, 2.8f, -6.8f, 6.35f);
	can(b, 1.0f, -6.8f, 6.35f, kRustIron);
	sack(b, { 2.6f, 5.8f, 6.35f }, 2.8f, 2.2f, 1.3f, 80.0f);
	crawl(b, 5.5f, -15.2f, 1.25f, 5, 8.0f, 3.1f, 4.7f, 1.35f, 1.35f);
	wheels(b, { { "TIRE01", 15.0f, 6.25f }, { "TIRE02", 15.0f, -6.25f } }, 2.3f, 2.3f, 2.2f, 9, kTanHub);

	b.hidden = b.wear != Burnt; // the mount, thrown down on the bed of a wreck
	b.on("HULL", "CHASSIS");
	b.use(kKhakiDark);
	b.block({ rectAt(-9.6f, -0.6f, -3.0f, 3.0f, 6.0f), rectAt(-8.4f, -1.0f, -2.0f, 2.6f, 9.2f) });
	b.use(kKhakiSmooth);
	b.slab({ { -13.6f, 6.2f }, { -7.8f, 6.4f }, { -8.4f, 9.8f }, { -13.8f, 9.2f } }, -6.6f, -4.2f, 0.16f);
	gun(b, { -8.0f, -5.0f, 8.8f }, { 4.4f, -2.8f, 7.2f }, 0.34f, 0.1f, kBarePipe, kSoot);
	gun(b, { -8.0f, -5.8f, 7.6f }, { 3.2f, -6.4f, 6.7f }, 0.34f, 0.1f, kBarePipe, kSoot);
	b.hidden = b.wear == Burnt;
	struct Mount { const char *turn, *lift, *base, *cradle; float wide, lo, hi, box0, box1, muzzle, jacket; };
	const Mount mount[3] = { { "TURRET", "TURRETEL", "MOUNTA", "CRADLEA", 3.85f, 12.5f, 14.7f, -10.4f, -5.2f, 7.8f, 0.86f }, { "TURRETUP01", "TURRETEL01", "MOUNTB", "CRADLEB", 5.1f, 12.2f, 15.9f, -13.4f, -5.6f, 9.4f, 1.3f }, { "TURRETUP02", "TURRETEL02", "MOUNTC", "CRADLEC", 5.1f, 12.2f, 15.9f, -13.4f, -5.6f, 9.4f, 1.45f } };
	for (int i = 0; i < 3; ++i)
	{
		const Mount &t = mount[i];
		const float mid = (t.lo + t.hi) * 0.5f;
		b.variant = i + 1;
		b.on(t.base, t.turn, t.turn);
		b.use(kRustIron);
		b.turned({ -4.4f, 0.0f, 6.3f }, { -4.4f, 0.0f, 6.9f }, { { 0.0f, 4.3f }, { 1.0f, 4.1f } }, 18);
		b.use(kKhakiDark); // a trough on it, the seat inside
		b.slab({ { -8.0f, 6.8f }, { 1.6f, 6.8f }, { 2.2f, 10.6f }, { -9.4f, 10.6f } }, -t.wide + 1.4f, t.wide - 1.4f, 0.2f);
		b.use(kBarePipe);
		b.slab({ { -9.0f, 10.5f }, { -3.2f, 10.5f }, { -3.2f, 11.1f }, { -7.6f, 11.4f }, { -8.8f, 15.0f }, { -9.6f, 15.0f } }, -1.4f, 1.4f, 0.12f);
		if (i > 0) // bent pipes over the gunner
		{
			b.use(kKhakiSmooth, true);
			const float y = t.wide - 0.2f;
			b.rod({ -10.8f, y, 17.6f }, { -10.8f, y, 20.6f }, 0.42f, 8);
			b.rod({ -10.8f, y, 20.6f }, { -8.2f, y - 0.3f, 20.6f }, 0.42f, 8);
			b.rod({ -8.2f, y - 0.3f, 20.6f }, { -5.4f, y - 0.6f, 17.6f }, 0.42f, 8);
			b.use(kKhakiSmooth);
			b.rod({ -10.8f, -y, 20.4f }, { -10.8f, y, 20.4f }, 0.3f, 8);
		}
		b.on(t.cradle, t.lift, t.turn);
		b.use(kBarePipe);
		b.rod({ -6.0f, -t.wide, mid }, { -6.0f, t.wide, mid }, 0.6f, 10);
		b.use({ 0.25f, 0.285f, 0.32f, 0.6f, 0.35f, Scrap, 0.215f, 0.24f, 0.265f }, true); // the breeches in bins of ribbed iron, ammunition slung outside
		b.box(t.box0, t.box1, t.wide - 1.05f, t.wide + 1.05f, t.lo - 1.3f, t.hi + 1.3f, 0.12f);
		b.use(kKhakiDark, true);
		b.box(t.box0 - 0.1f, t.box1 + 0.1f, t.wide - 1.15f, t.wide + 1.15f, t.hi + 1.25f, t.hi + 1.6f);
		b.box(t.box0 - 0.15f, t.box0 + 0.25f, t.wide - 1.2f, t.wide + 1.2f, t.lo - 1.4f, t.hi + 1.6f);
		b.use(kSaloonLow, true);
		b.box(t.box0 + 0.7f, t.box1 - (i ? 3.0f : 1.6f), t.wide + 1.0f, t.wide + (i ? 2.7f : 1.6f), t.lo - 0.9f, t.hi + 0.3f, 0.16f);
		b.use(kKhakiSmooth, true); // yellow jackets round the guns, a plate tying them together
		for (float z : { t.lo, t.hi })
			b.turned({ t.box1 - 0.1f, t.wide, z }, { i ? 0.2f : -1.4f, t.wide, z }, { { 0.0f, t.jacket }, { 0.9f, t.jacket }, { 1.0f, 0.4f } }, 10, false);
		b.box(i ? 3.0f : 1.6f, i ? 3.9f : 2.3f, t.wide - 0.85f, t.wide + 0.85f, t.lo - 0.9f, t.hi + 0.9f, 0.1f);
		if (i == 2) // a second pair of bins, and team paint on the jackets
		{
			b.use(kKhaki, true);
			b.box(-12.6f, -7.4f, t.wide - 2.6f, t.wide - 1.0f, t.lo - 0.9f, t.hi - 0.6f);
			b.use(kTeamWorn, true);
			for (float z : { t.lo, t.hi })
				b.turned({ t.box1, t.wide, z }, { 0.2f, t.wide, z }, { { 0.42f, t.jacket }, { 0.43f, t.jacket + 0.12f }, { 0.68f, t.jacket + 0.12f }, { 0.69f, t.jacket } }, 10, false);
		}
		const char *const names[3][4] = { { "BARREL01", "BARREL02", "BARREL03", "BARREL04" }, { "BARRELUP0101", "BARRELUP0102", "BARRELUP0103", "BARRELUP0104" }, { "BARRELUP0201", "BARRELUP0202", "BARRELUP0203", "BARRELUP0204" } };
		std::vector<Stamp> four;
		for (int k = 0; k < 4; ++k)
		{
			b.on(names[i][k], names[i][k], names[i][k]);
			const bool above = i == 0 ? k == 0 || k == 2 : k == 0 || k == 3; // (the third is the upper one only on the first mount)
			four.push_back({ b.part, { 0.0f, k < 2 ? t.wide : -t.wide, above ? t.hi : t.lo } });
		}
		b.stamps = four;
		gun(b, { -2.2f, 0.0f, 0.0f }, { t.muzzle, 0.0f, 0.0f }, i ? 0.42f : 0.36f, 0.12f, kBarePipe, kSoot, 8);
	}
	b.on("SIGHT", "RADARDISH01", "RADARDISH01"); // the gunner's sight: a frame of wire
	b.use(kBarePipe);
	const V3 tilt = unit(V3{ 0.34f, 0.0f, 1.0f }), foot = { -9.2f, 0.0f, 19.4f };
	for (int i = 0; i < 6; ++i)
		b.rod(foot + kLeft * (-3.2f + 1.28f * static_cast<float>(i)), foot + kLeft * (-3.2f + 1.28f * static_cast<float>(i)) + tilt * 3.4f, i % 5 ? 0.1f : 0.2f, 5);
	for (int i = 0; i < 4; ++i)
		b.rod(foot + kLeft * -3.2f + tilt * (1.13f * static_cast<float>(i)), foot + kLeft * 3.2f + tilt * (1.13f * static_cast<float>(i)), i % 3 ? 0.1f : 0.2f, 5);
	b.on("SIGHTPOST", "TURRETUP02", "TURRETUP02");
	b.use(kRustIron);
	b.rod({ -9.4f, 0.0f, 14.6f }, { -9.2f, 0.0f, 19.5f }, 0.26f, 6);
	b.variant = 0;
	b.hidden = false;
}

// ---- the missile launcher -------------------------------------------------------------------------------

void missileLauncher(Builder &b)
{
	const Tint casing = { 0.40f, 0.415f, 0.345f, 0.45f, 0.35f, Sheet, 0.35f, 0.355f, 0.285f, 1.2f, 0.18f };
	settle(b, 2.2f, 0.03f);
	b.plates = 1.2f;
	b.on("HULL", "CHASSIS");
	b.use(kKhakiDark);
	b.box(-25.0f, 26.0f, -3.4f, 3.4f, 3.6f, 7.2f, 0.25f);
	b.use(kGunmetal, true);
	for (float x : { 17.7f, 7.7f, -7.6f, -17.5f })
		b.rod({ x, 0.0f, 3.0f }, { x, 5.0f, 3.0f }, 0.5f);
	// Two cabs, the missile's nose lying between them.
	b.use(kKhaki, true);
	b.slab({ { 19.0f, 5.6f }, { 21.6f, 3.4f }, { 28.2f, 3.4f }, { 28.8f, 5.0f }, { 28.7f, 9.0f }, { 27.7f, 13.4f }, { 27.0f, 13.9f }, { 19.0f, 13.9f } }, 3.2f, 7.9f, 0.22f);
	glaze(b, { 28.62f, 3.4f, 9.2f }, { 28.62f, 7.7f, 9.2f }, { 27.68f, 7.7f, 13.4f }, { 27.68f, 3.4f, 13.4f }, 0.45f, 1);
	b.tint = kKhaki;
	b.plaque({ 24.2f, 7.9f, 8.6f }, kOnLeft, kUp, { { -3.0f, -3.6f }, { 1.6f, -3.6f }, { 1.6f, 4.4f }, { -2.6f, 4.4f } }, 0.1f, 0.03f);
	glaze(b, { 26.8f, 8.0f, 9.4f }, { 23.0f, 8.0f, 9.4f }, { 23.0f, 8.0f, 12.9f }, { 26.4f, 8.0f, 12.9f }, 0.3f, 1);
	b.use(kGunmetal, true);
	b.box(23.0f, 24.0f, 8.0f, 8.2f, 8.2f, 8.5f, 0.03f);
	studs(b, { 26.6f, 4.0f, 13.9f }, { 20.0f, 4.0f, 13.9f }, kUp, 5, 0.2f);
	studs(b, { 20.0f, 7.1f, 13.9f }, { 26.6f, 7.1f, 13.9f }, kUp, 5, 0.2f);
	b.use(kKhaki); // the low front between them
	b.box(24.6f, 28.4f, -3.3f, 3.3f, 3.6f, 8.2f, 0.2f);
	b.use(kKhakiDark);
	b.louvre({ 28.4f, 0.0f, 5.9f }, kOnFront, kUp, 5.6f, 3.2f, 6, 0.3f);
	b.box(28.3f, 29.2f, -7.9f, 7.9f, 2.6f, 3.9f, 0.15f);
	lampPair(b, 28.95f, 6.7f, 6.6f, 0.62f);
	lampPair(b, 28.95f, 5.0f, 6.6f, 0.62f);
	b.use(kPlain);
	stack(b, { 20.3f, 5.8f, 13.2f }, 3.8f, 0.55f);
	// Along the sides: a strip of the team's, then lockers, crates on the tail.
	b.use(kKhaki, true);
	b.box(-25.6f, 19.4f, 3.2f, 7.3f, 6.5f, 7.3f, 0.12f);
	b.use(kTeamWorn, true);
	b.box(6.8f, 18.8f, 6.7f, 7.45f, 7.1f, 9.8f, 0.12f);
	b.use(kKhaki, true);
	b.box(7.0f, 18.6f, 3.4f, 6.8f, 7.2f, 10.0f, 0.18f);
	for (int i = 0; i < 4; ++i)
	{
		const float x = 6.3f - 4.7f * static_cast<float>(i);
		b.box(x - 4.4f, x, 3.4f, 7.5f, 7.2f, 10.5f - 0.35f * static_cast<float>(i & 1), 0.2f);
		studs(b, { x - 0.6f, 7.5f, 9.6f }, { x - 3.8f, 7.5f, 9.6f }, kLeft, 2, 0.18f);
	}
	b.box(-3.6f, 3.6f, 4.0f, 7.4f, 2.4f, 6.6f, 0.2f);
	b.use(kSoot, true);
	for (int i = 0; i < 5; ++i)
		b.plaque({ -2.0f + 1.0f * static_cast<float>(i), 7.4f, 4.4f }, kOnLeft, kUp, 0.4f, 1.6f, 0.05f);
	b.use(kTeamWorn, true);
	b.box(-16.8f, -13.6f, 3.6f, 7.0f, 7.2f, 9.9f, 0.4f);
	b.use(kRibSheet, true);
	b.box(-25.4f, -13.0f, 3.4f, 7.5f, 7.25f, 7.5f, 0.05f);
	b.use({ 0.50f, 0.455f, 0.345f, 0.7f, 0.0f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f }, true); // pale crates
	b.box(-24.6f, -17.4f, 3.9f, 7.1f, 7.5f, 10.9f, 0.14f);
	b.use(kKhakiDark, true);
	b.box(-24.7f, -17.3f, 3.8f, 7.2f, 9.9f, 10.2f, 0.04f);
	b.box(-21.4f, -20.6f, 3.8f, 7.2f, 7.5f, 11.0f, 0.04f);
	b.use(kKhaki);
	b.box(-25.9f, -24.8f, -7.6f, 7.6f, 3.6f, 7.2f, 0.18f);
	b.louvre({ -25.9f, 0.0f, 5.4f }, kOnBack, kUp, 6.0f, 2.6f, 5, 0.25f);
	b.use(kLamp, true);
	b.plaque({ -25.9f, 5.8f, 5.6f }, kOnBack, kUp, 1.0f, 1.0f, 0.12f, 0.05f);
	b.use(kKhakiDark, true); // the hinge
	b.box(-24.6f, -21.8f, 1.2f, 2.2f, 7.0f, 9.6f, 0.12f);
	wheels(b, { { "TIRE01", 17.7f, 5.85f }, { "TIRE05", 17.7f, -5.85f }, { "TIRE02", 7.7f, 5.85f }, { "TIRE06", 7.7f, -5.85f }, { "TIRE03", -7.6f, 5.85f }, { "TIRE07", -7.6f, -5.85f }, { "TIRE04", -17.5f, 5.85f }, { "TIRE08", -17.5f, -5.85f } }, 3.05f, 3.1f, 2.3f, 9, kPaleHub);

	b.hidden = b.wear != Burnt; // of the missile a wreck has half a length left, and the ramp bent
	b.use(casing);
	b.turned({ -19.0f, -0.8f, 9.4f }, { -5.0f, 1.8f, 9.2f }, { { 0.0f, 1.3f }, { 0.03f, 1.8f }, { 0.9f, 1.8f }, { 1.0f, 1.5f }, { 0.94f, 1.4f }, { 0.8f, 0.0f } }, 14);
	b.use(kRustIron);
	b.rod({ -22.6f, -2.8f, 7.6f }, { 2.0f, -3.0f, 9.4f }, 0.42f, 5);
	b.rod({ 2.0f, -3.0f, 9.4f }, { 11.0f, -1.2f, 7.6f }, 0.42f, 5);
	b.hidden = b.wear == Burnt;
	struct Load { const char *base, *lift, *load, *pin, *ramp, *missile; float r, nose; };
	const Load kind[3] = { { "TURRET", "TURRETEL", "WEAPONA01", "PINA", "RAMPA", "ROCKETA", 1.9f, 23.8f }, { "TURRETUP01", "TURRETEL01", "WEAPONB01", "PINB", "RAMPB", "ROCKETB", 2.1f, 23.8f }, { "TURRETUP02", "TURRETEL02", "WEAPONC01", "PINC", "RAMPC", "ROCKETC", 2.3f, 29.8f } };
	for (int i = 0; i < 3; ++i)
	{
		const Load &k = kind[i];
		const float r = k.r, z = 11.9f;
		b.variant = i + 1;
		b.on(k.pin, k.base, k.base);
		b.use(kBarePipe);
		b.rod({ -23.2f, -1.6f, 9.4f }, { -23.2f, 1.6f, 9.4f }, 0.5f, 10);
		// The ramp: a trough with a stop at its foot; hoops hold the missile in it.
		b.on(k.ramp, k.lift, k.base);
		b.use(kKhakiDark);
		b.box(-23.4f, 9.0f, -1.7f, 1.7f, 9.0f, 9.7f, 0.12f);
		b.use(kKhaki, true);
		b.slab({ { -22.6f, 9.1f }, { 8.8f, 9.1f }, { 8.2f, 10.6f }, { -22.6f, 10.6f } }, 1.75f, 2.15f, 0.06f);
		b.use(kKhaki);
		b.block({ flat(cut(-23.6f, -22.9f, 2.6f, 0.2f), 9.0f), flat(cut(-23.6f, -22.9f, 2.6f, 0.2f), 13.4f), flat(cut(-23.6f, -22.9f, 1.5f, 0.2f), 15.0f) });
		for (int n = 0; n < (i ? 2 : 1); ++n)
		{
			const float x = i == 0 ? -4.6f : n ? -0.4f : -9.4f;
			const V3 a = { x - 1.9f, 0.0f, z }, m = { x + 1.9f, 0.0f, z };
			b.use(kSoot); // ribbed rubber, edged in the team's colour
			b.turned(a, m, { { 0.10f, r + 1.0f }, { 0.30f, r + 1.0f }, { 0.34f, r + 0.75f }, { 0.38f, r + 1.0f }, { 0.60f, r + 1.0f }, { 0.64f, r + 0.75f }, { 0.68f, r + 1.0f }, { 0.90f, r + 1.0f } }, 14, false);
			b.use(kTeamWorn);
			for (float e : { 0.0f, 0.86f })
				b.turned(a, m, { { e, r + 0.05f }, { e, r + 1.25f }, { e + 0.14f, r + 1.25f }, { e + 0.14f, r + 0.05f } }, 14, false);
		}
		if (i == 2) // plates bolted along it
		{
			b.use(kKhaki, true);
			b.box(-20.6f, -13.0f, r + 0.35f, r + 0.7f, 9.6f, 13.8f, 0.06f);
			b.box(2.6f, 8.8f, r + 0.35f, r + 0.7f, 9.6f, 13.6f, 0.06f);
			b.use(kRustIron, true);
			b.box(-18.0f, -17.2f, 1.8f, r + 0.5f, 9.4f, 10.2f, 0.05f);
			b.box(5.0f, 5.8f, 1.8f, r + 0.5f, 9.4f, 10.2f, 0.05f);
		}
		b.on(k.missile, k.load, k.load);
		const V3 a = { -22.2f, 0.0f, z }, m = { k.nose, 0.0f, z };
		const float cone = (k.nose - 9.0f + 22.2f) / (k.nose + 22.2f);
		b.use(casing);
		b.turned(a, m, { { 0.0f, r * 0.7f }, { 0.01f, r * 0.94f }, { cone * 0.30f, r * 0.94f }, { cone * 0.31f, r }, { cone * 0.62f, r }, { cone * 0.63f, r * 0.95f }, { cone, r * 0.95f } }, 16, false);
		for (int s = 0; s < 6; ++s) // ribs along it
		{
			const float q = 0.5236f + 1.0472f * static_cast<float>(s);
			const V3 o = { 0.0f, std::cos(q), std::sin(q) }, t = cross(kFore, o) * 0.16f, c = { 0.0f, 0.0f, z };
			auto at = [&](float x, float d, float side) { return V3{ x, 0.0f, 0.0f } + c + o * d + t * side; };
			const float x1 = k.nose - 10.0f;
			b.block({ { at(-21.4f, r * 0.8f, -1.0f), at(-21.4f, r * 0.8f, 1.0f), at(-21.4f, r + 0.22f, 1.0f), at(-21.4f, r + 0.22f, -1.0f) }, { at(x1, r * 0.8f, -1.0f), at(x1, r * 0.8f, 1.0f), at(x1, r + 0.16f, 1.0f), at(x1, r + 0.16f, -1.0f) } });
		}
		b.use(kSoot);
		b.turned(a, m, { { 0.0f, r * 0.72f }, { 0.02f, 0.0f } }, 16, false);
		b.use(kTeamWorn);
		b.turned(a, m, { { cone - 0.004f, r * 0.9f }, { cone, r }, { cone + (1.0f - cone) * 0.4f, r * 0.74f }, { cone + (1.0f - cone) * 0.8f, r * 0.28f }, { 1.0f, 0.03f } }, 16, false);
		for (int n = 0; n < 4; ++n) // fins, crosswise
		{
			const float q = 0.785398f + 1.5707963f * static_cast<float>(n);
			const V3 o = { 0.0f, std::cos(q), std::sin(q) }, t = { 0.0f, -std::sin(q), std::cos(q) }, c = { 0.0f, 0.0f, z };
			auto at = [&](float x, float d, float side) { return V3{ x, 0.0f, 0.0f } + c + o * d + t * side; };
			b.block({ { at(-21.8f, r * 0.9f, 0.14f), at(-14.6f, r * 0.9f, 0.14f), at(-18.6f, r + 1.05f, 0.09f), at(-21.8f, r + 1.05f, 0.09f) }, { at(-21.8f, r * 0.9f, -0.14f), at(-14.6f, r * 0.9f, -0.14f), at(-18.6f, r + 1.05f, -0.09f), at(-21.8f, r + 1.05f, -0.09f) } });
		}
	}
	b.variant = 0;
	b.hidden = false;
}

// ---- the toxin tractor --------------------------------------------------------------------------------------

void toxinTractor(Builder &b)
{
	settle(b, 1.8f, 0.05f);
	b.plates = 0.9f;
	b.on("HULL", "CHASSIS");
	b.use(kKhakiDark);
	b.box(-12.0f, 10.6f, -1.7f, 1.7f, 3.4f, 5.6f, 0.2f);
	b.use(kGunmetal, true);
	b.rod({ -7.6f, 0.0f, 5.2f }, { -7.6f, 6.6f, 5.2f }, 0.75f, 10);
	b.rod({ 9.8f, 0.0f, 2.8f }, { 9.8f, 4.6f, 2.8f }, 0.4f, 8);
	// A long narrow bonnet, round on top, falling a little forward; upright bars for a face.
	b.use(kKhakiSmooth);
	b.block({ { { 0.4f, -2.2f, 5.0f }, { 0.4f, 2.2f, 5.0f }, { 0.4f, 2.2f, 10.0f }, { 0.4f, 1.3f, 11.2f }, { 0.4f, -1.3f, 11.2f }, { 0.4f, -2.2f, 10.0f } }, { { 11.4f, -1.9f, 4.4f }, { 11.4f, 1.9f, 4.4f }, { 11.4f, 1.9f, 8.6f }, { 11.4f, 1.1f, 9.9f }, { 11.4f, -1.1f, 9.9f }, { 11.4f, -1.9f, 8.6f } }, { { 12.3f, -1.5f, 4.6f }, { 12.3f, 1.5f, 4.6f }, { 12.3f, 1.5f, 8.2f }, { 12.3f, 0.8f, 9.0f }, { 12.3f, -0.8f, 9.0f }, { 12.3f, -1.5f, 8.2f } } });
	b.use(kSoot);
	b.plaque({ 12.3f, 0.0f, 6.6f }, kOnFront, kUp, { { -1.3f, -1.8f }, { 1.3f, -1.8f }, { 1.3f, 1.5f }, { 0.7f, 2.1f }, { -0.7f, 2.1f }, { -1.3f, 1.5f } }, 0.06f);
	b.use(kKhaki);
	for (int i = 0; i < 5; ++i)
		b.box(12.3f, 12.62f, -1.36f + 0.6f * static_cast<float>(i), -1.04f + 0.6f * static_cast<float>(i), 4.6f, 8.6f, 0.06f);
	b.use(kSoot, true); // the engine shows through its side
	b.plaque({ 8.4f, 2.0f, 6.6f }, kOnLeft, kUp, 3.6f, 2.8f, 0.05f);
	b.use(kBarePipe, true);
	for (int i = 0; i < 3; ++i)
		b.rod({ 9.6f - 1.2f * static_cast<float>(i), 1.9f, 7.4f }, { 9.4f - 1.2f * static_cast<float>(i), 2.4f, 5.6f }, 0.26f, 6);
	b.use(kKhakiDark);
	b.box(11.0f, 12.8f, -1.6f, 1.6f, 3.0f, 4.7f, 0.2f);
	b.turned({ 8.6f, 0.0f, 10.2f }, { 8.6f, 0.0f, 10.75f }, { { 0.0f, 0.55f }, { 1.0f, 0.45f } }, 10);
	// The cab: a little house, its roof standing out all round with spikes at the corners.
	b.use(kKhaki);
	b.box(-8.4f, 0.7f, -3.9f, 3.9f, 5.4f, 15.4f, 0.2f);
	b.box(-9.0f, 1.3f, -4.4f, 4.4f, 15.3f, 16.0f, 0.12f);
	b.use(kKhaki, true);
	studs(b, { 0.2f, 3.9f, 14.9f }, { -7.8f, 3.9f, 14.9f }, kLeft, 8);
	studs(b, { 0.2f, 3.9f, 11.0f }, { -7.8f, 3.9f, 11.0f }, kLeft, 8);
	for (float x : { -6.3f, -1.7f })
		glaze(b, { x + 1.8f, 3.9f, 11.6f }, { x - 1.8f, 3.9f, 11.6f }, { x - 1.8f, 3.9f, 14.2f }, { x + 1.8f, 3.9f, 14.2f }, 0.15f);
	b.use(kKhaki);
	studs(b, { 0.7f, -3.3f, 14.9f }, { 0.7f, 3.3f, 14.9f }, kFore, 7);
	glaze(b, { 0.7f, -3.0f, 11.8f }, { 0.7f, 3.0f, 11.8f }, { 0.7f, 3.0f, 14.3f }, { 0.7f, -3.0f, 14.3f }, 0.15f, 2);
	glaze(b, { -8.4f, 3.0f, 12.4f }, { -8.4f, -3.0f, 12.4f }, { -8.4f, -3.0f, 14.3f }, { -8.4f, 3.0f, 14.3f }, 0.15f);
	b.use(kKhakiSmooth, true);
	b.turned({ 1.0f, 4.1f, 15.8f }, { 2.7f, 5.9f, 16.1f }, { { 0.0f, 0.75f }, { 0.35f, 0.55f }, { 1.0f, 0.06f } }, 6);
	b.turned({ -8.7f, 4.1f, 15.8f }, { -9.9f, 5.9f, 16.1f }, { { 0.0f, 0.75f }, { 0.35f, 0.55f }, { 1.0f, 0.06f } }, 6);
	// Angular guards over the great wheels.
	b.use(kKhaki, true);
	b.slab({ { -0.2f, 5.4f }, { 0.4f, 5.6f }, { -3.6f, 12.1f }, { -11.8f, 12.1f }, { -11.8f, 11.7f }, { -3.9f, 11.6f } }, 3.8f, 7.4f, 0.0f);
	b.box(-2.2f, 6.0f, 2.0f, 7.2f, 3.7f, 4.2f, 0.08f);
	b.use(kKhaki);
	b.box(-13.2f, -8.2f, -2.6f, 2.6f, 4.2f, 9.8f, 0.25f);
	b.use(kKhakiDark);
	b.louvre({ -13.2f, 0.0f, 7.0f }, kOnBack, kUp, 3.4f, 3.4f, 5, 0.2f);
	// Drums of the stuff in the team's colour: one at each side of the bonnet, one behind.
	b.use(kPlain, true);
	keg(b, { 3.0f, 4.7f, 4.2f }, { 3.0f, 4.7f, 11.4f }, 2.65f, kTeamWorn, 18);
	b.use(kKhakiSmooth, true);
	b.turned({ 3.0f, 4.7f, 11.25f }, { 3.0f, 4.7f, 11.55f }, { { 0.0f, 2.3f }, { 1.0f, 2.2f } }, 18);
	b.use(kPlain);
	keg(b, { -10.8f, 0.0f, 9.8f }, { -10.8f, 0.0f, 15.4f }, 2.45f, kTeamWorn, 18);
	b.use(kKhakiSmooth);
	b.turned({ -10.8f, 0.0f, 15.25f }, { -10.8f, 0.0f, 15.6f }, { { 0.0f, 2.15f }, { 1.0f, 2.05f } }, 18);
	b.use(kSoot);
	b.turned({ -10.8f, 0.0f, 15.6f }, { -10.8f, 0.0f, 15.75f }, { { 0.0f, 0.55f }, { 1.0f, 0.45f } }, 8);
	b.use(kBarePipe, true); // hoses from the drums into the cab
	b.rod({ 3.0f, 4.7f, 11.4f }, { 3.0f, 4.5f, 12.4f }, 0.3f, 8);
	b.rod({ 3.0f, 4.5f, 12.4f }, { 1.6f, 3.4f, 12.5f }, 0.3f, 8);
	b.rod({ 1.6f, 3.4f, 12.5f }, { 0.6f, 3.2f, 11.3f }, 0.3f, 8);
	wheels(b, { { "TIRE03", -7.6f, 7.5f }, { "TIRE04", -7.6f, -7.5f } }, 5.35f, 5.35f, 2.3f, 16, kTanHub);
	wheels(b, { { "TIRE01", 9.8f, 5.1f }, { "TIRE02", 9.8f, -5.1f } }, 2.7f, 2.7f, 1.6f, 10, kTanHub);

	b.hidden = b.wear == Burnt;
	struct Spray { const char *turn, *lift, *pump, *jet; float wide, top, z, end; };
	const Spray spray[3] = { { "TURRET", "TURRETEL", "PUMPA", "JETA", 2.7f, 18.7f, 17.5f, 6.7f }, { "TURRETUP01", "TURRETEL01", "PUMPB", "JETB", 3.1f, 19.1f, 17.7f, 9.6f }, { "TURRETUP02", "TURRETEL02", "PUMPC", "JETC", 3.2f, 19.4f, 17.9f, 10.6f } };
	for (int i = 0; i < 3; ++i)
	{
		const Spray &s = spray[i];
		b.variant = i + 1;
		b.on(s.pump, s.turn, s.turn);
		b.use(kKhakiDark);
		b.turned({ -3.9f, 0.0f, 16.0f }, { -3.9f, 0.0f, 16.5f }, { { 0.0f, s.wide }, { 1.0f, s.wide } }, 18);
		b.use(kKhaki);
		b.block({ flat(cut(-6.9f, -0.9f, s.wide, 1.2f), 16.4f), flat(cut(-6.9f, -0.9f, s.wide, 1.2f), 17.3f), flat(cut(-6.1f, -1.9f, s.wide * 0.72f, 1.0f), s.top) });
		studs(b, { -5.4f, -0.9f, s.top }, { -2.6f, -0.9f, s.top }, kUp, 3);
		studs(b, { -5.4f, 0.9f, s.top }, { -2.6f, 0.9f, s.top }, kUp, 3);
		if (i == 2) // flasks slung at its sides
		{
			b.use(kPlain, true);
			keg(b, { -7.6f, 4.8f, 17.8f }, { -1.4f, 4.8f, 17.8f }, 1.4f, kTeamWorn, 12);
			b.use(kRustIron, true);
			b.box(-5.6f, -4.8f, 2.6f, 4.8f, 16.4f, 16.9f, 0.05f);
			b.box(-3.6f, -2.8f, 2.6f, 4.8f, 16.4f, 16.9f, 0.05f);
		}
		b.on(s.jet, s.lift, s.turn);
		for (int k = 0; k < (i == 2 ? 2 : 1); ++k) // lengths of pale pipe, each wider than the last
		{
			const float y = i == 2 ? (k ? 1.35f : -1.35f) : 0.0f, r = i == 1 ? 1.05f : 0.78f;
			const V3 a = { -1.6f, y, s.z }, m = { s.end, y, s.z };
			b.use({ 0.62f, 0.60f, 0.55f, 0.5f, 0.0f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f });
			b.turned(a, m, { { 0.0f, r * 0.7f }, { 0.28f, r * 0.7f }, { 0.31f, r * 0.82f }, { 0.60f, r * 0.82f }, { 0.63f, r * 0.95f }, { 1.0f, r * 1.0f }, { 1.0f, r * 0.8f } }, 12, false);
			b.use(kKhakiDark);
			for (float q : { 0.27f, 0.59f, 0.93f })
				b.turned(a, m, { { q, r * 0.6f }, { q, r * 1.12f }, { q + 0.04f, r * 1.12f }, { q + 0.04f, r * 0.6f } }, 12, false);
			b.use(kToxin); // its mouth
			b.turned(a, m, { { 0.985f, r * 0.8f }, { 0.97f, 0.0f } }, 12, false);
		}
	}
	b.variant = 0;
	b.hidden = false;
}

// ---- the radar van -------------------------------------------------------------------------------------------

void radarVan(Builder &b)
{
	settle(b, 1.7f, 0.05f);
	b.plates = 1.3f;
	b.on("HULL", "CHASSIS");
	b.use(kRustIron);
	b.box(-14.4f, 13.4f, -4.2f, 4.2f, 1.9f, 4.0f, 0.2f);
	// One box from end to end, its face sloping back above the lamps.
	b.use(kKhakiDark, true);
	Line side = sill(-14.7f, 14.2f, 2.7f, { -8.6f, 9.5f }, 2.25f, 2.85f);
	side.insert(side.end(), { { 14.5f, 5.6f }, { -14.8f, 5.6f } });
	b.slab(side, 0.4f, 6.2f, 0.06f);
	b.use(kKhaki);
	b.block({ rectAt(-14.8f, 14.5f, -6.2f, 6.2f, 5.55f), rectAt(-14.8f, 14.3f, -6.2f, 6.2f, 7.4f), rectAt(-14.0f, 11.2f, -5.3f, 5.3f, 11.9f) });
	b.use(kTrim, true);
	b.box(-14.6f, 14.2f, 6.18f, 6.32f, 6.1f, 6.4f, 0.03f);
	archLip(b, 9.5f, 2.25f, 2.85f, 6.2f, kKhakiDark);
	archLip(b, -8.6f, 2.25f, 2.85f, 6.2f, kKhakiDark);
	const V3 lean = { 0.0f, -0.9f, 4.5f };
	b.use(kKhaki);
	glaze(b, { 14.25f, -6.0f, 7.5f }, { 14.25f, 6.0f, 7.5f }, { 11.25f, 5.2f, 11.85f }, { 11.25f, -5.2f, 11.85f }, 0.5f, 2);
	b.use(kKhakiDark); // its post
	b.block({ { { 14.35f, -0.16f, 7.5f }, { 14.35f, 0.16f, 7.5f }, { 14.1f, 0.16f, 7.5f }, { 14.1f, -0.16f, 7.5f } }, { { 11.4f, -0.16f, 11.9f }, { 11.4f, 0.16f, 11.9f }, { 11.1f, 0.16f, 11.9f }, { 11.1f, -0.16f, 11.9f } } });
	b.use(kKhaki, true);
	glaze(b, { 12.6f, 6.15f, 7.6f }, { 8.2f, 6.15f, 7.6f }, { 8.2f, 5.38f, 11.5f }, { 10.4f, 5.38f, 11.5f }, 0.35f);
	for (float x : { -6.6f, -10.6f }) // slits behind
	{
		b.use(kKhakiDark, true);
		b.plaque({ x, 5.75f, 9.7f }, kOnLeft, lean, 3.0f, 1.9f, 0.14f, 0.05f);
		b.use(kSoot, true);
		b.plaque({ x, 5.88f, 9.73f }, kOnLeft, lean, 2.3f, 1.15f, 0.06f);
	}
	b.use(kKhakiDark, true);
	for (float x : { 6.8f, 2.4f, -2.0f }) // seams of its panels, straps of iron
		b.plaque({ x, 5.78f, 9.6f }, kOnLeft, lean, 0.3f, 4.2f, 0.12f);
	b.use(kKhakiDark);
	for (float y : { -2.7f, 2.7f })
		b.plaque({ -14.42f, y, 9.6f }, kOnBack, { 0.8f, 0.0f, 4.5f }, 3.6f, 1.9f, 0.14f, 0.05f);
	b.use(kSoot);
	for (float y : { -2.7f, 2.7f })
		b.plaque({ -14.55f, y, 9.65f }, kOnBack, { 0.8f, 0.0f, 4.5f }, 2.8f, 1.15f, 0.06f);
	b.use(kTrim); // a pale grille between the lamps
	b.louvre({ 14.45f, 0.0f, 6.0f }, kOnFront, kUp, 6.6f, 2.2f, 7, 0.24f);
	lampPair(b, 14.75f, 4.7f, 6.1f, 0.62f);
	b.use(kRubber); // bumpers of old tyres
	b.box(14.3f, 15.3f, -6.4f, 6.4f, 2.4f, 4.4f, 0.2f);
	b.box(-15.2f, -14.5f, -6.4f, 6.4f, 2.4f, 4.4f, 0.2f);
	for (int i = 0; i < 8; ++i)
	{
		b.box(15.2f, 15.4f, -5.9f + 1.6f * static_cast<float>(i), -5.2f + 1.6f * static_cast<float>(i), 2.6f, 4.2f, 0.04f);
		b.box(-15.35f, -15.15f, -5.9f + 1.6f * static_cast<float>(i), -5.2f + 1.6f * static_cast<float>(i), 2.6f, 4.2f, 0.04f);
	}
	b.use(kTeamWorn);
	b.box(-1.6f, 4.8f, -4.7f, 4.7f, 11.8f, 12.15f, 0.08f);
	b.use(kKhaki, true);
	b.slab({ { 5.8f, 11.8f }, { 8.0f, 11.8f }, { 7.6f, 12.9f }, { 5.8f, 13.1f } }, 1.8f, 4.2f, 0.1f);
	b.use(kSoot, true);
	b.plaque({ 7.8f, 3.0f, 12.35f }, kOnFront, { -0.36f, 0.0f, 1.0f }, 1.7f, 0.5f, 0.05f);
	// Behind: a deckhouse with crates of wood and iron on it, a tank of something.
	b.use(kKhakiDark);
	b.block({ rectAt(-13.4f, -3.2f, -4.7f, 4.7f, 11.7f), rectAt(-13.0f, -3.4f, -4.4f, 4.4f, 14.4f) });
	b.use(kPlain);
	crate(b, { -5.6f, 1.6f, 14.4f }, 2.8f, 3.8f, 1.9f, 4.0f, kBedWood);
	b.use(kKhaki);
	b.box(-6.6f, -4.0f, -3.8f, -1.0f, 14.3f, 15.6f, 0.12f);
	b.box(-9.0f, -7.4f, 1.6f, 4.0f, 14.3f, 15.2f, 0.1f);
	b.use(kPlain);
	keg(b, { -11.3f, 3.0f, 14.2f }, { -11.3f, 3.0f, 17.0f }, 1.25f, kBarePipe, 12);
	b.use(kPlain);
	sack(b, { -8.6f, 2.9f, 15.2f }, 2.4f, 1.6f, 1.0f, 70.0f);
	wheels(b, { { "TIRE01", 9.5f, 5.15f }, { "TIRE04", 9.5f, -5.15f }, { "TIRE02", -8.6f, 5.15f }, { "TIRE03", -8.6f, -5.15f } }, 2.25f, 2.3f, 1.8f, 12, kPaleHub);

	b.hidden = b.wear == Burnt;
	b.on("ARRAY", "RADAR"); // turns over the cab: a curved grid, laid back
	b.use(kBarePipe);
	b.turned({ 8.3f, 0.1f, 11.8f }, { 8.3f, 0.1f, 16.4f }, { { 0.0f, 0.8f }, { 0.1f, 0.5f }, { 1.0f, 0.42f } }, 10);
	auto grid = [](float u, float v) { return V3{ 7.6f + 2.4f * v * 0.9f + 0.045f * u * u, 0.1f + u, 14.3f + 5.3f * v }; };
	const float edge[7] = { -4.8f, -3.2f, -1.6f, 0.0f, 1.6f, 3.2f, 4.8f };
	for (int i = 0; i < 7; ++i)
	{
		const float in = (i == 0 || i == 6) ? 0.22f : 0.0f;
		b.rod(grid(edge[i], in), grid(edge[i], 1.0f - in), 0.15f, 5);
	}
	for (int k = 0; k < 6; ++k)
	{
		const float v = 0.2f * static_cast<float>(k);
		const int from = (k == 0 || k == 5) ? 1 : 0;
		for (int i = from; i < 6 - from; ++i)
		{
			const V3 p = grid(edge[i], v), q = grid(edge[i + 1], v), w = V3{ 0.0f, 0.0f, (k == 0 || k == 5) ? 0.2f : 0.28f }, d = { 0.12f, 0.0f, 0.0f };
			b.block({ { p - w - d, p - w + d, p + w + d, p + w - d }, { q - w - d, q - w + d, q + w + d, q + w - d } });
		}
	}
	for (float s : { -4.8f, 4.8f })
		for (float v : { 0.22f, 0.78f })
			b.rod(grid(s, v), grid(s * 0.667f, v > 0.5f ? 1.0f : 0.0f), 0.15f, 5);
	b.on("MAST", "RADARUPGRADE", "RADARUPGRADE"); // a lattice, narrowing upwards
	b.use(kRustIron);
	const V3 low[4] = { { -11.8f, -3.4f, 12.0f }, { -7.7f, -3.4f, 12.0f }, { -7.7f, 0.7f, 12.0f }, { -11.8f, 0.7f, 12.0f } }, high[4] = { { -10.7f, -2.3f, 21.5f }, { -8.8f, -2.3f, 21.5f }, { -8.8f, -0.4f, 21.5f }, { -10.7f, -0.4f, 21.5f } };
	for (int i = 0; i < 4; ++i)
	{
		const int j = (i + 1) & 3;
		b.rod(low[i], high[i], 0.22f, 5);
		for (int k = 0; k < 4; ++k)
		{
			const float t = 0.25f * static_cast<float>(k), u = t + 0.25f;
			b.rod(mix3(low[i], high[i], t), mix3(low[j], high[j], u), 0.12f, 4);
			b.rod(mix3(low[i], high[i], u), mix3(low[j], high[j], u), 0.12f, 4);
		}
	}
	b.on("DISH", "RADARPIECE01", "RADARPIECE01"); // two studded drums on one axle
	const float dy = -1.3f, dz = 23.45f;
	b.use(kBarePipe);
	b.turned({ -10.6f, dy, 21.3f }, { -10.6f, dy, 23.0f }, { { 0.0f, 0.9f }, { 1.0f, 0.6f } }, 10);
	b.turned({ -10.4f, dy, dz }, { -9.0f, dy, dz }, { { 0.0f, 0.6f }, { 1.0f, 0.6f } }, 12);
	for (float x : { -12.9f, -8.2f })
	{
		b.use({ 0.42f, 0.42f, 0.41f, 0.5f, 0.35f, Painted, 0.0f, 0.0f, 0.0f, 0.0f, 0.25f });
		b.turned({ x, dy, dz }, { x + 1.7f, dy, dz }, { { 0.0f, 2.3f }, { 0.08f, 2.72f }, { 0.92f, 2.72f }, { 1.0f, 2.3f }, { 1.0f, 1.0f }, { 0.8f, 0.9f } }, 16);
		b.use(kSoot);
		for (int k = 0; k < 8; ++k)
		{
			const float q = 0.3927f + 0.785398f * static_cast<float>(k);
			const V3 o = { 0.0f, std::cos(q), std::sin(q) };
			b.plaque(V3{ x + 0.85f, dy, dz } + o * 2.55f, cross(kFore, o), kFore, 0.55f, 0.7f, 0.2f);
			for (int f = 0; f < 2; ++f)
				b.plaque(V3{ f ? x + 1.7f : x, dy, dz } + o * 1.7f, f ? kOnFront : kOnBack, kUp, 0.42f, 0.42f, 0.09f);
		}
	}
	b.on("FEED", "RADARPIECE02", "RADARPIECE02"); // the axle that runs through both
	b.use(kKhakiSmooth);
	b.turned({ -11.2f, dy, dz }, { -8.2f, dy, dz }, { { 0.0f, 0.95f }, { 0.2f, 0.95f }, { 0.22f, 0.7f }, { 0.78f, 0.7f }, { 0.8f, 0.95f }, { 1.0f, 0.95f } }, 12);
	b.hidden = false;
}

// ---- the rocket buggy, and what it shoots ------------------------------------------------------------------------

void rocketBuggy(Builder &b)
{
	settle(b, 1.7f, 0.06f);
	b.plates = 0.9f;
	b.on("HULL", "CHASSIS");
	b.use(kRustIron);
	b.box(-8.8f, 8.8f, -1.7f, 1.7f, 2.9f, 4.4f, 0.12f);
	b.use(kGunmetal, true);
	b.rod({ 6.7f, 0.0f, 2.8f }, { 6.7f, 4.4f, 2.5f }, 0.32f, 6);
	b.rod({ -6.5f, 0.0f, 2.8f }, { -6.5f, 4.4f, 2.5f }, 0.36f, 6);
	b.rod({ 6.7f, 3.4f, 2.7f }, { 6.4f, 2.0f, 5.4f }, 0.3f, 8);
	b.rod({ -6.5f, 3.4f, 2.7f }, { -6.2f, 2.4f, 5.4f }, 0.34f, 8);
	// The cabin: closed all round, wider at the belt than above and below.
	b.use(kKhaki);
	auto shell = [](float x0, float x1, float half, float nose, float z) { return Ring{ { x0, -half * 0.86f, z }, { x0 + 1.6f, -half, z }, { x1 - 2.4f, -half, z }, { x1, -nose, z }, { x1, nose, z }, { x1 - 2.4f, half, z }, { x0 + 1.6f, half, z }, { x0, half * 0.86f, z } }; };
	b.block({ shell(-4.0f, 5.0f, 3.2f, 2.2f, 3.5f), shell(-4.3f, 5.4f, 3.8f, 2.6f, 5.7f), shell(-4.2f, 5.4f, 3.8f, 2.6f, 6.1f), shell(-2.7f, 4.3f, 2.7f, 1.9f, 9.5f) });
	b.use(kKhaki, true);
	const V3 wall = { 0.0f, -1.1f, 3.4f };
	for (float x : { 1.5f, -1.2f })
	{
		b.tint = kKhakiDark;
		b.plaque({ x, 3.28f, 7.7f }, kOnLeft, wall, 2.3f, 1.8f, 0.10f, 0.03f);
		b.tint = kDirtyGlass;
		b.plaque({ x, 3.38f, 7.73f }, kOnLeft, wall, 1.7f, 1.2f, 0.06f);
	}
	studs(b, { 2.6f, 3.72f, 5.0f }, { -2.4f, 3.72f, 5.0f }, kLeft, 6, 0.13f);
	b.use(kSoot, true);
	b.plaque({ 4.3f, 2.72f, 7.7f }, { -0.88f, 0.47f, 0.0f }, { 0.1f, -0.3f, 1.0f }, 1.0f, 0.9f, 0.1f);
	b.use(kTeamWorn, true); // the team's along the edges of the roof
	b.block({ { { -2.6f, 1.5f, 9.4f }, { -1.2f, 2.75f, 9.4f }, { -1.2f, 2.75f, 9.72f }, { -2.6f, 1.5f, 9.72f } }, { { 4.1f, 1.2f, 9.4f }, { 2.2f, 2.75f, 9.4f }, { 2.2f, 2.75f, 9.72f }, { 4.1f, 1.2f, 9.72f } } });
	b.use(kKhakiDark); // a pierced plate for a sunroof
	b.box(-2.0f, 2.2f, -1.4f, 1.4f, 9.45f, 9.85f, 0.08f);
	b.use(kSoot);
	for (int i = 0; i < 16; ++i)
		b.turned({ -1.45f + 1.0f * static_cast<float>(i % 4), -0.96f + 0.64f * static_cast<float>(i / 4), 9.84f }, { -1.45f + 1.0f * static_cast<float>(i % 4), -0.96f + 0.64f * static_cast<float>(i / 4), 9.9f }, { { 0.0f, 0.2f }, { 1.0f, 0.18f } }, 7);
	// The long dark slope of its nose, a chain laid round the edges.
	b.use(kDark);
	b.block({ { { 4.8f, -2.6f, 4.9f }, { 4.8f, 2.6f, 4.9f }, { 4.4f, 1.9f, 9.2f }, { 4.4f, -1.9f, 9.2f } }, { { 10.0f, -1.3f, 5.3f }, { 10.0f, 1.3f, 5.3f }, { 9.9f, 1.25f, 5.9f }, { 9.9f, -1.25f, 5.9f } } });
	b.use(kDirtyGlass);
	b.plaque({ 7.0f, 0.0f, 7.72f }, kOnFront, { -5.5f, 0.0f, 3.3f }, { { -1.2f, -2.6f }, { 1.2f, -2.6f }, { 1.6f, 2.6f }, { -1.6f, 2.6f } }, 0.1f);
	b.use(kRustIron, true);
	b.tint.r = b.tint.g = b.tint.b = 0.30f;
	auto chain = [&](V3 from, V3 to, int n) {
		const V3 d = (to - from) * (1.0f / static_cast<float>(n));
		for (int i = 0; i < n; ++i)
			b.turned(from + d * (static_cast<float>(i) + 0.08f), from + d * (static_cast<float>(i) + 0.92f), { { 0.0f, 0.12f }, { 0.25f, (i & 1) ? 0.26f : 0.2f }, { 0.75f, (i & 1) ? 0.26f : 0.2f }, { 1.0f, 0.12f } }, 6);
	};
	chain({ 9.95f, 1.3f, 5.95f }, { 4.45f, 1.95f, 9.3f }, 9);
	chain({ 10.0f, 1.35f, 5.25f }, { 4.9f, 2.7f, 4.95f }, 8);
	chain({ 4.95f, 2.7f, 5.0f }, { 4.5f, 2.0f, 9.2f }, 6);
	b.use(kTeamWorn);
	b.slab({ { 9.9f, 4.7f }, { 10.8f, 5.0f }, { 10.8f, 6.0f }, { 9.9f, 6.2f } }, -3.0f, 3.0f, 0.12f);
	// The searchlight on the roof's edge.
	const V3 lamp = { 2.6f, 0.0f, 11.6f }, front = { 4.1f, 0.0f, 11.8f };
	b.use(kBarePipe);
	b.turned(lamp - kFore * 1.5f, front, { { 0.0f, 0.12f }, { 0.35f, 1.0f }, { 0.75f, 1.75f }, { 0.96f, 1.85f }, { 1.0f, 1.75f } }, 18, false);
	b.use(kLamp);
	b.turned(lamp, front, { { 0.94f, 1.62f }, { 0.99f, 1.0f }, { 1.02f, 0.0f } }, 18, false);
	b.use(kRustIron, true);
	b.rod({ 2.9f, 1.0f, 9.6f }, { 2.9f, 1.5f, 10.9f }, 0.18f, 6);
	// Behind: a flat deck, the team's boxes on either side of it, a grille.
	b.use(kKhaki);
	b.slab({ { -9.7f, 5.2f }, { -3.8f, 4.4f }, { -3.8f, 6.9f }, { -9.7f, 6.7f } }, -3.1f, 3.1f, 0.12f);
	b.use(kTeamWorn, true);
	b.box(-8.7f, -4.3f, 3.0f, 4.2f, 5.6f, 7.3f, 0.2f);
	b.use(kKhakiDark);
	b.louvre({ -9.7f, 0.0f, 5.95f }, kOnBack, kUp, 4.6f, 1.0f, 3, 0.2f);
	b.use(kRustIron, true);
	b.turned({ -8.6f, 2.0f, 4.4f }, { -10.6f, 2.3f, 4.8f }, { { 0.0f, 0.3f }, { 1.0f, 0.36f }, { 1.0f, 0.22f }, { 0.9f, 0.0f } }, 8, false);
	wheels(b, { { "TIRE01", 6.7f, 5.25f }, { "TIRE02", 6.7f, -5.25f }, { "TIRE03", -6.5f, 5.25f }, { "TIRE04", -6.5f, -5.25f } }, 2.5f, 2.45f, 2.8f, 12, kPaleHub);

	b.hidden = b.wear == Burnt;
	// Round pods of six about a seventh, set side by side, their mouths up.
	auto pods = [&](const std::vector<V3> &mouths, float r, float length, int sides) {
		const std::vector<Stamp> was = b.stamps;
		const V3 first = mouths[0];
		b.stamps.clear();
		for (V3 m : mouths)
			b.stamps.push_back({ b.part, m - first });
		b.aim(first, 20.0f);
		b.tint = { 0.30f, 0.285f, 0.275f, 0.6f, 0.3f, Smooth, 0.235f, 0.20f, 0.175f, 1.4f, 0.5f };
		b.turned({ -length, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { { 0.0f, r * 0.9f }, { 0.02f, r }, { 1.0f, r }, { 1.0f, r * 0.94f }, { 0.96f, r * 0.92f }, { 0.96f, 0.0f } }, sides, false);
		b.turned({ -length, 0.0f, 0.0f }, { -length + 0.1f, 0.0f, 0.0f }, { { 0.0f, 0.0f }, { 0.0f, r * 0.9f } }, sides, false);
		b.tint = kRustIron;
		for (float x : { -0.24f, -0.78f })
			b.turned({ length * x - 0.15f, 0.0f, 0.0f }, { length * x + 0.15f, 0.0f, 0.0f }, { { 0.0f, r * 0.95f }, { 0.0f, r * 1.07f }, { 1.0f, r * 1.07f }, { 1.0f, r * 0.95f } }, sides, false);
		const std::vector<Stamp> at = b.stamps;
		b.stamps.clear();
		for (const Stamp &s : at)
			for (int i = 0; i < 7; ++i)
			{
				const float q = 1.0471976f * static_cast<float>(i), d = i == 6 ? 0.0f : r * 0.62f;
				b.stamps.push_back({ s.part, s.move + b.turnedTo({ 0.0f, d * std::cos(q), d * std::sin(q) }) });
			}
		b.tint = kBore; // the holes, red points in them
		b.turned({ -length * 0.04f, 0.0f, 0.0f }, { -length * 0.04f + 0.05f, 0.0f, 0.0f }, { { 0.0f, r * 0.27f }, { 1.0f, r * 0.27f }, { 1.0f, 0.0f } }, 7, false);
		b.turned({ -length + 0.05f, 0.0f, 0.0f }, { -length - 0.05f, 0.0f, 0.0f }, { { 0.0f, r * 0.24f }, { 1.0f, r * 0.24f }, { 1.0f, 0.0f } }, 7, false);
		b.tint = { 0.42f, 0.05f, 0.035f, 0.5f };
		b.turned({ -length * 0.04f, 0.0f, 0.0f }, { 0.1f, 0.0f, 0.0f }, { { 0.0f, r * 0.19f }, { 1.0f, 0.03f } }, 5, false);
		b.stamps = was;
		b.level();
	};
	b.variant = 1;
	b.on("PODS", "TURRET", "TURRET");
	b.use(kRustIron);
	b.block({ rectAt(-8.0f, -5.2f, -1.6f, 1.6f, 6.6f), rectAt(-7.2f, -6.0f, -0.9f, 0.9f, 9.3f) });
	b.box(-7.3f, -5.9f, -4.4f, 4.4f, 8.5f, 9.2f, 0.12f);
	pods({ { -3.6f, -3.35f, 11.4f }, { -3.6f, 0.0f, 11.9f }, { -3.6f, 3.35f, 11.4f } }, 1.55f, 6.4f, 14);
	b.variant = 2; // five of them, two over three
	b.on("PODSUP", "TURRETUP01", "TURRETUP01");
	b.use(kRustIron);
	b.block({ rectAt(-8.0f, -5.2f, -1.6f, 1.6f, 6.6f), rectAt(-7.2f, -6.0f, -0.9f, 0.9f, 9.3f) });
	b.box(-7.3f, -5.9f, -5.6f, 5.6f, 8.0f, 8.7f, 0.12f);
	b.use(kRustIron, true);
	b.rod({ -7.2f, 2.4f, 8.6f }, { -7.6f, 2.4f, 12.4f }, 0.3f, 6);
	pods({ { -3.4f, -4.7f, 11.0f }, { -3.4f, 0.0f, 11.0f }, { -3.4f, 4.7f, 11.0f } }, 1.75f, 6.8f, 12);
	pods({ { -4.2f, -2.3f, 14.5f }, { -4.2f, 2.3f, 14.5f } }, 1.75f, 6.8f, 12);
	b.use(kTeamWorn);
	b.box(-8.6f, -6.4f, -4.4f, 4.4f, 14.8f, 15.2f, 0.08f);
	b.variant = 0;
	b.hidden = false;
}

void buggyRocket(Builder &b)
{
	b.plates = 0.3f;
	b.on("BODY", "UVROCKBUG_M");
	b.use({ 0.56f, 0.54f, 0.48f, 0.5f, 0.0f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.25f });
	b.turned({ -2.35f, 0.0f, 0.0f }, { 2.2f, 0.0f, 0.0f }, { { 0.0f, 0.2f }, { 0.03f, 0.36f }, { 0.60f, 0.36f }, { 0.61f, 0.42f }, { 0.66f, 0.42f }, { 0.67f, 0.36f }, { 1.0f, 0.36f } }, 10);
	b.use(kKhakiSmooth);
	for (int i = 0; i < 4; ++i)
	{
		const float q = 0.785398f + 1.5707963f * static_cast<float>(i);
		const V3 o = { 0.0f, std::cos(q), std::sin(q) }, n = { 0.0f, -std::sin(q) * 0.05f, std::cos(q) * 0.05f };
		auto at = [&](float x, float d) { return V3{ x, 0.0f, 0.0f } + o * d; };
		b.block({ { at(-2.35f, 0.28f) + n, at(-0.7f, 0.28f) + n, at(-1.7f, 0.76f) + n, at(-2.35f, 0.76f) + n }, { at(-2.35f, 0.28f) - n, at(-0.7f, 0.28f) - n, at(-1.7f, 0.76f) - n, at(-2.35f, 0.76f) - n } });
	}
	b.on("TIP", "HOUSECOLOR01");
	b.use(kTeamWorn);
	b.turned({ 2.1f, 0.0f, 0.0f }, { 3.2f, 0.0f, 0.0f }, { { 0.0f, 0.38f }, { 0.4f, 0.3f }, { 1.0f, 0.02f } }, 10);
}

// ---- the bomb truck: a tipper ----------------------------------------------------------------------------------------

void bombTruck(Builder &b)
{
	settle(b, 1.9f, -0.04f);
	b.plates = 1.2f;
	b.on("HULL", "CHASSIS");
	b.use(kRustIron);
	b.box(-20.0f, 17.4f, -3.0f, 3.0f, 3.4f, 5.6f, 0.2f);
	b.use(kGunmetal, true);
	for (float x : { 10.8f, -7.3f, -13.8f })
		b.rod({ x, 0.0f, 2.7f }, { x, 5.6f, 2.7f }, 0.45f);
	// The bonnet, a face of four heavy bars, round wings.
	b.use(kKhaki);
	b.block({ { { 7.6f, -4.3f, 5.0f }, { 7.6f, 4.3f, 5.0f }, { 7.6f, 4.1f, 10.0f }, { 7.6f, 3.2f, 10.9f }, { 7.6f, -3.2f, 10.9f }, { 7.6f, -4.1f, 10.0f } }, { { 15.9f, -3.5f, 5.0f }, { 15.9f, 3.5f, 5.0f }, { 15.9f, 3.4f, 8.6f }, { 15.9f, 2.7f, 9.5f }, { 15.9f, -2.7f, 9.5f }, { 15.9f, -3.4f, 8.6f } } });
	b.use(kKhakiSmooth);
	b.louvre({ 15.9f, 0.0f, 7.1f }, kOnFront, kUp, 5.8f, 3.6f, 4, 0.5f);
	const V3 slope = unit(V3{ -8.3f, 0.0f, 1.4f });
	b.use(kTeamWorn);
	b.plaque({ 12.2f, 0.0f, 10.12f }, kLeft, slope, 3.8f, 5.0f, 0.16f, 0.04f);
	crest(b, V3{ 12.2f, 0.0f, 10.12f } + cross(kLeft, slope) * 0.17f, kLeft, slope, 1.55f, kSoot);
	b.use(kKhaki, true);
	b.slab({ { 6.4f, 4.6f }, { 7.4f, 4.6f }, { 8.2f, 6.0f }, { 9.6f, 6.6f }, { 12.0f, 6.6f }, { 13.4f, 6.0f }, { 14.6f, 4.4f }, { 15.8f, 4.4f }, { 15.4f, 6.4f }, { 13.8f, 7.8f }, { 12.4f, 8.2f }, { 9.0f, 8.2f }, { 6.4f, 7.2f } }, 3.6f, 7.8f, 0.14f);
	lampPair(b, 16.0f, 5.4f, 6.6f, 0.8f);
	b.use(kBarePipe, true);
	b.turned({ 9.4f, 5.0f, 8.0f }, { 9.4f, 5.0f, 12.2f }, { { 0.0f, 0.75f }, { 0.55f, 0.75f }, { 0.58f, 0.45f }, { 1.0f, 0.45f }, { 1.0f, 0.3f }, { 0.94f, 0.0f } }, 12, false);
	// The ram: two pierced leaves meeting in a point.
	b.use({ 0.36f, 0.335f, 0.28f, 0.65f, 0.25f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.55f }, true);
	const V3 c0 = { 20.6f, 0.0f, 1.8f }, c1 = { 19.3f, 0.0f, 5.6f }, e0 = { 17.4f, 7.2f, 2.2f }, e1 = { 16.3f, 6.8f, 6.0f }, back = { -0.5f, 0.0f, 0.0f };
	b.block({ { c0 + back, c0, c1, c1 + back }, { e0 + back, e0, e1, e1 + back } });
	b.use(kSoot, true);
	const V3 across = unit(e0 - c0), high = unit(cross(cross(across, c1 - c0), across));
	for (int row = 0; row < 2; ++row)
		for (int i = 0; i < 6; ++i)
		{
			const float u = (static_cast<float>(i) + 0.6f + 0.3f * static_cast<float>(row)) / 6.6f, v = row ? 0.70f : 0.30f;
			const V3 p = mix3(mix3(c0, e0, u), mix3(c1, e1, u), v);
			b.plaque(p, across, high, { { -0.42f, 0.0f }, { -0.3f, -0.3f }, { 0.0f, -0.42f }, { 0.3f, -0.3f }, { 0.42f, 0.0f }, { 0.3f, 0.3f }, { 0.0f, 0.42f }, { -0.3f, 0.3f } }, 0.05f);
		}
	b.use(kRustIron, true);
	b.rod({ 14.8f, 2.4f, 4.4f }, { 18.6f, 2.4f, 3.6f }, 0.45f, 6);
	// The cab.
	b.use(kKhaki);
	b.slab({ { 1.4f, 4.6f }, { 8.2f, 4.6f }, { 8.4f, 10.2f }, { 7.4f, 13.9f }, { 6.8f, 14.3f }, { 1.4f, 14.3f } }, -5.7f, 5.7f, 0.25f);
	glaze(b, { 8.4f, -5.5f, 10.3f }, { 8.4f, 5.5f, 10.3f }, { 7.42f, 5.5f, 13.9f }, { 7.42f, -5.5f, 13.9f }, 0.5f, 2);
	b.use(kKhaki, true);
	b.plaque({ 4.9f, 5.7f, 9.2f }, kOnLeft, kUp, { { -2.7f, -4.0f }, { 2.4f, -4.0f }, { 2.4f, 4.6f }, { -1.9f, 4.6f }, { -2.7f, 1.6f } }, 0.12f, 0.04f);
	glaze(b, { 7.2f, 5.82f, 10.4f }, { 3.0f, 5.82f, 10.4f }, { 3.0f, 5.82f, 13.5f }, { 6.6f, 5.82f, 13.5f }, 0.3f, 1);
	b.use(kGunmetal, true);
	b.box(3.2f, 4.2f, 5.8f, 6.0f, 9.0f, 9.3f, 0.03f);
	b.use(kBarePipe, true); // mirrors, steps, the tanks in the team's colour
	b.box(7.6f, 7.9f, 6.3f, 7.2f, 10.8f, 13.0f, 0.06f);
	b.rod({ 7.6f, 5.6f, 12.6f }, { 7.7f, 6.5f, 12.6f }, 0.1f, 4);
	b.box(1.6f, 5.2f, 5.0f, 7.2f, 2.4f, 3.0f, 0.08f);
	b.box(1.6f, 2.0f, 5.0f, 7.2f, 2.6f, 5.2f, 0.05f);
	b.box(4.8f, 5.2f, 5.0f, 7.2f, 2.6f, 5.2f, 0.05f);
	b.use(kTeamWorn, true);
	b.turned({ -4.0f, 5.4f, 4.4f }, { 1.0f, 5.4f, 4.4f }, { { 0.0f, 1.6f }, { 0.05f, 1.95f }, { 0.29f, 1.95f }, { 0.32f, 2.08f }, { 0.35f, 1.95f }, { 0.65f, 1.95f }, { 0.68f, 2.08f }, { 0.71f, 1.95f }, { 0.95f, 1.95f }, { 1.0f, 1.6f } }, 12);
	// The tipper's body: ribbed sides, a headboard rising over the cab with a visor.
	b.use(kKhakiDark);
	b.box(-19.8f, 0.6f, -5.2f, 5.2f, 5.6f, 7.6f, 0.15f);
	b.use(kKhaki);
	b.box(-20.6f, 1.0f, -6.9f, 6.9f, 7.4f, 8.4f, 0.12f);
	b.use(kKhaki, true);
	b.slab({ { -20.7f, 7.5f }, { 0.6f, 7.5f }, { 1.6f, 9.4f }, { 1.6f, 15.3f }, { 0.4f, 15.3f }, { -3.4f, 11.5f }, { -20.9f, 11.2f } }, 6.6f, 7.2f, 0.08f);
	b.box(-20.9f, -3.2f, 6.4f, 7.55f, 11.0f, 11.6f, 0.12f);
	for (int i = 0; i < 9; ++i)
		b.box(-19.9f + 2.1f * static_cast<float>(i), -19.2f + 2.1f * static_cast<float>(i), 7.15f, 7.5f, 7.7f, 11.1f, 0.06f);
	b.use(kKhaki);
	b.box(0.9f, 1.7f, -6.7f, 6.7f, 7.6f, 15.3f, 0.08f);
	b.slab({ { 0.6f, 14.9f }, { 5.6f, 15.1f }, { 5.6f, 15.6f }, { 0.6f, 15.6f } }, -7.2f, 7.2f, 0.12f);
	b.box(-20.9f, -20.2f, -6.8f, 6.8f, 7.5f, 11.1f, 0.1f);
	b.box(-21.1f, -20.1f, -7.3f, 7.3f, 11.0f, 11.5f, 0.1f);
	b.louvre({ -20.9f, 0.0f, 9.2f }, kOnBack, kUp, 10.6f, 1.2f, 1, 0.2f);
	b.use(kTeamWorn);
	b.box(1.9f, 4.3f, -6.9f, 6.9f, 15.5f, 15.85f, 0.06f);
	studs(b, { 0.9f, -4.6f, 13.4f }, { 0.9f, 4.6f, 13.4f }, kAft, 6, 0.2f);
	b.use(kKhakiDark); // the tail's guard
	b.box(-20.8f, -20.1f, -6.6f, 6.6f, 3.6f, 5.2f, 0.12f);
	b.use(kRed, true);
	b.plaque({ -20.8f, 5.6f, 4.4f }, kOnBack, kUp, 1.0f, 0.7f, 0.1f, 0.03f);
	b.use(kPlain, true);
	patch(b, { -1.6f, 7.2f, 9.4f }, kOnLeft, kUp, 2.0f, 2.6f, kTrim, 0.03f);
	wheels(b, { { "TIRE01", 10.8f, 6.75f }, { "TIRE02", 10.8f, -6.75f }, { "TIRE03", -7.3f, 6.75f }, { "TIRE04", -7.3f, -6.75f }, { "TIRE05", -13.8f, 6.75f }, { "TIRE06", -13.8f, -6.75f } }, 2.65f, 2.6f, 2.2f, 9, kTanHub);

	// Its load: charges wired together; then with flasks of poison, with more powder, with both.
	b.hidden = b.wear == Burnt;
	const char *const joint[4] = { "BOMBLOAD01", "BOMBLOAD02", "BOMBLOAD03", "BOMBLOAD04" }, *const part[4] = { "LOADA", "LOADB", "LOADC", "LOADD" };
	const V3 drums[5] = { { -18.0f, 4.2f, 0.0f }, { -13.4f, -4.3f, 0.0f }, { -18.2f, -4.0f, 0.0f }, { -3.0f, 4.2f, 0.0f }, { -3.2f, -4.2f, 0.0f } };
	for (int i = 0; i < 4; ++i)
	{
		const bool gas = i == 1 || i == 3, powder = i == 2 || i == 3;
		b.variant = i + 1;
		b.on(part[i], joint[i], joint[i]);
		b.use(kSoot);
		b.box(-20.2f, 0.9f, -6.6f, 6.6f, 8.2f, 9.9f);
		std::vector<Stamp> five;
		for (V3 d : drums)
			five.push_back({ b.part, d });
		b.stamps = five;
		b.tint = kBarePipe;
		b.turned({ 0.0f, 0.0f, 9.6f }, { 0.0f, 0.0f, 11.5f }, { { 0.0f, 1.95f }, { 1.0f, 1.9f } }, 12);
		b.tint = kKhakiDark;
		b.turned({ 0.0f, 0.0f, 11.4f }, { 0.0f, 0.0f, 11.75f }, { { 0.0f, 1.2f }, { 1.0f, 1.1f } }, 8);
		b.use(kPlain); // boxes of it between them
		b.tint = kPlank;
		b.box(-15.0f, -8.8f, -1.5f, 1.5f, 9.6f, 11.9f);
		b.box(-10.8f, -8.0f, 2.6f, 5.8f, 9.6f, 11.4f);
		b.box(-9.6f, -6.4f, -5.8f, -2.6f, 9.6f, 11.3f);
		b.box(-6.4f, -2.2f, -1.4f, 1.4f, 9.6f, 11.6f);
		b.box(-14.8f, -12.4f, 3.0f, 5.8f, 9.6f, 11.0f);
		b.tint = kRustIron;
		for (float x : { -13.8f, -10.4f, -5.6f, -3.4f })
			b.box(x, x + 0.4f, -1.6f, 1.6f, 9.6f, x < -8.0f ? 12.02f : 11.72f);
		b.tint = kRedWire; // sticks in bundles
		std::vector<Stamp> sticks;
		for (V3 at : { V3{ -16.0f, 1.0f, 0.0f }, V3{ -7.4f, 3.2f, 0.0f }, V3{ -12.0f, -3.0f, 0.0f }, V3{ -1.2f, 1.6f, 0.0f } })
			for (int k = 0; k < 3; ++k)
				sticks.push_back({ b.part, at + kLeft * (0.62f * static_cast<float>(k)) });
		b.stamps = sticks;
		b.rod({ 0.0f, 0.0f, 10.4f }, { 0.4f, 0.0f, 12.3f }, 0.3f, 5);
		b.use(kRedWire);
		const V3 lead[8] = { { -18.0f, 4.2f, 11.8f }, { -15.8f, 1.6f, 12.2f }, { -13.4f, -4.3f, 11.8f }, { -11.6f, 0.0f, 12.3f }, { -7.2f, 3.8f, 12.2f }, { -3.2f, -4.2f, 11.8f }, { -3.0f, 4.2f, 11.8f }, { -1.0f, 2.2f, 12.1f } };
		for (int k = 0; k + 1 < 8; ++k)
			b.rod(lead[k], lead[k + 1], 0.14f, 4);
		b.tint = kGunmetal; // the clock
		b.box(-12.6f, -10.8f, -0.8f, 0.8f, 11.9f, 12.8f);
		b.tint = kRed;
		b.box(-12.0f, -11.4f, -0.3f, 0.3f, 12.8f, 13.0f);
		if (gas)
		{
			b.use(kPlain, true);
			keg(b, { -19.6f, 1.9f, 12.0f }, { -14.4f, 1.9f, 12.0f }, 1.25f, kToxin, 12);
			b.use(kRustIron);
			b.box(-18.6f, -18.0f, -3.2f, 3.2f, 12.1f, 13.35f, 0.05f);
			b.box(-16.0f, -15.4f, -3.2f, 3.2f, 12.1f, 13.35f, 0.05f);
		}
		if (powder)
		{
			b.use(kTeamWorn, true);
			b.box(-9.4f, -5.6f, 2.0f, 5.4f, 11.2f, 13.3f, 0.14f);
			b.use(kRustIron, true);
			b.box(-7.8f, -7.2f, 1.9f, 5.5f, 11.2f, 13.42f, 0.04f);
		}
	}
	b.variant = 0;
	b.hidden = false;
}

// ---- the battle bus: a long off-roader, battered and patched -----------------------------------------------------------

void busBody(Builder &b, bool upgrades)
{
	settle(b, 1.9f, 0.04f);
	b.plates = 1.5f;
	b.on("HULL", "CHASSIS");
	b.use(kRustIron);
	b.box(-19.6f, 15.0f, -4.4f, 4.4f, 2.4f, 4.6f, 0.2f);
	b.use(kGunmetal, true);
	b.rod({ 8.6f, 0.0f, 2.7f }, { 8.6f, 5.0f, 2.7f }, 0.45f);
	b.rod({ -9.2f, 0.0f, 2.7f }, { -9.2f, 5.0f, 2.7f }, 0.45f);
	Line low = sill(-20.4f, 15.6f, 3.4f, { -9.2f, 8.6f }, 2.7f, 3.35f);
	low.insert(low.end(), { { 16.0f, 7.1f }, { -20.7f, 7.1f } });
	b.use(kSaloonLow, true);
	b.slab(low, 0.4f, 7.0f, 0.06f);
	b.use(kKhaki);
	b.slab({ { -20.7f, 7.0f }, { 16.0f, 7.0f }, { 15.8f, 8.9f }, { 15.0f, 9.5f }, { 8.2f, 10.2f }, { -20.6f, 10.2f } }, -7.0f, 7.0f, 0.3f);
	b.block({ rectAt(-20.6f, 8.4f, -6.9f, 6.9f, 10.1f), rectAt(-19.4f, 5.6f, -5.7f, 5.7f, 15.4f), rectAt(-18.6f, 4.8f, -5.0f, 5.0f, 16.0f) });
	b.use(kTrim, true); // a worn bright line, dark on either side
	b.box(-20.4f, 15.6f, 6.96f, 7.12f, 7.5f, 7.95f, 0.03f);
	b.use(kSoot, true);
	b.box(-20.4f, 15.6f, 6.96f, 7.08f, 7.2f, 7.45f, 0.02f);
	archLip(b, 8.6f, 2.7f, 3.35f, 7.0f, kSaloon);
	archLip(b, -9.2f, 2.7f, 3.35f, 7.0f, kSaloon);
	// Windows: the door's, three long ones smashed in, the windscreen plated over but for a slit.
	const V3 lean = { 0.0f, -1.2f, 5.3f };
	auto wall = [](float z) { return 6.9f - 1.2f * (z - 10.1f) / 5.3f; };
	b.use(kKhaki, true);
	glaze(b, { 7.1f, wall(10.5f), 10.5f }, { 3.4f, wall(10.5f), 10.5f }, { 3.4f, wall(15.0f), 15.0f }, { 5.2f, wall(15.0f), 15.0f }, 0.2f, 1);
	for (int i = 0; i < 3; ++i)
	{
		const V3 at = { -0.6f - 7.0f * static_cast<float>(i), wall(12.7f) + 0.02f, 12.7f };
		b.tint = kKhakiDark;
		b.plaque(at, kOnLeft, lean, 6.4f, 4.5f, 0.08f, 0.03f);
		smashed(b, at + unit(cross(kOnLeft, lean)) * 0.08f, kOnLeft, lean, 5.7f, 3.8f, static_cast<float>(i) * 1.7f);
	}
	b.use(kKhaki);
	smashed(b, { -20.0f, 0.0f, 12.7f }, kOnBack, { 1.2f, 0.0f, 5.3f }, 10.4f, 3.8f, 0.8f);
	const V3 screen = { -2.8f, 0.0f, 5.3f };
	b.use(kKhakiDark);
	b.plaque({ 7.0f, 0.0f, 12.75f }, kOnFront, screen, { { -6.0f, -2.6f }, { 6.0f, -2.6f }, { 5.4f, 2.6f }, { -5.4f, 2.6f } }, 0.16f, 0.05f);
	b.use(kSoot);
	b.plaque({ 7.15f, 0.0f, 12.85f }, kOnFront, screen, 8.6f, 1.6f, 0.08f);
	studs(b, { 6.05f, -4.8f, 14.8f }, { 6.05f, 4.8f, 14.8f }, { 0.88f, 0.0f, 0.47f }, 7, 0.18f);
	studs(b, { 8.1f, -5.2f, 10.9f }, { 8.1f, 5.2f, 10.9f }, { 0.88f, 0.0f, 0.47f }, 7, 0.18f);
	b.use(kPlain, true); // plates screwed on where it was holed
	patch(b, { -2.6f, 7.02f, 7.1f }, kOnLeft, kUp, 6.8f, 3.4f, kKhakiDark, -0.05f);
	patch(b, { -5.2f, 7.2f, 8.4f }, kOnLeft, kUp, 3.2f, 2.2f, kKhaki, 0.14f);
	patch(b, { -16.2f, 7.02f, 6.9f }, kOnLeft, kUp, 5.4f, 3.2f, kSaloon, 0.02f);
	b.use(kPlain);
	patch(b, { -20.7f, -2.8f, 7.4f }, kOnBack, kUp, 3.6f, 2.0f, kKhaki, 0.5f);
	patch(b, { 11.6f, 0.0f, 9.84f }, kOnTop, kLeft, 3.6f, 4.8f, kKhakiDark, 0.03f);
	b.use(kSoot);
	for (int i = 0; i < 4; ++i)
		b.plaque({ 10.7f + 0.6f * static_cast<float>(i), 0.0f, 10.03f - 0.02f * static_cast<float>(i) }, kOnTop, kLeft, 0.26f, 2.8f, 0.05f);
	b.use(kTeamWorn, true); // along the bonnet's shoulders, and rails on the roof
	b.slab({ { 8.6f, 8.3f }, { 15.75f, 8.2f }, { 15.4f, 9.4f }, { 8.6f, 10.2f } }, 6.6f, 7.2f, 0.06f);
	b.box(-18.1f, 2.7f, 3.5f, 4.5f, 15.85f, 16.4f, 0.1f);
	b.use(kKhakiDark);
	for (float x : { 2.6f, -1.4f })
		b.louvre({ x, 0.0f, 16.0f }, kOnTop, kLeft, 2.6f, 5.0f, 5, 0.24f);
	// A spare on the roof, held down by a net of straps.
	b.use(kPlain);
	spare(b, { -11.4f, 0.0f, 15.8f }, kUp, 2.5f);
	sack(b, { -7.4f, 1.0f, 16.0f }, 3.4f, 2.6f, 1.0f, 60.0f);
	b.use({ 0.27f, 0.135f, 0.06f, 0.85f, 0.0f, Cloth, 0.23f, 0.115f, 0.05f, 0.5f });
	for (int i = 0; i < 5; ++i)
	{
		const float x = -17.0f + 2.8f * static_cast<float>(i), top = 17.2f - 0.12f * std::fabs(static_cast<float>(i) - 2.0f);
		b.beam({ { -3.8f, 16.05f }, { -3.6f, 16.05f }, { -2.2f, top }, { 2.2f, top }, { 3.6f, 16.05f }, { 3.8f, 16.05f }, { 2.4f, top + 0.16f }, { -2.4f, top + 0.16f } }, x, x + 0.8f);
	}
	for (float y : { -2.2f, -0.4f, 1.4f })
		b.box(-17.2f, -5.2f, y, y + 0.7f, 17.28f, 17.42f, 0.03f);
	// Fore and aft.
	b.use(kTrim);
	b.louvre({ 15.9f, 0.0f, 7.8f }, kOnFront, kUp, 7.2f, 1.8f, 5, 0.24f);
	lampPair(b, 16.2f, 5.6f, 7.9f, 0.75f);
	b.use(kRubber); // tread for bumpers, a wheel on the front one
	b.block({ { { 15.4f, -7.2f, 3.0f }, { 16.4f, -7.2f, 3.0f }, { 16.4f, -7.2f, 5.0f }, { 15.4f, -7.2f, 5.0f } }, { { 16.0f, -4.6f, 3.0f }, { 18.4f, -4.6f, 3.0f }, { 18.4f, -4.6f, 5.0f }, { 16.0f, -4.6f, 5.0f } }, { { 16.0f, 4.6f, 3.0f }, { 18.4f, 4.6f, 3.0f }, { 18.4f, 4.6f, 5.0f }, { 16.0f, 4.6f, 5.0f } }, { { 15.4f, 7.2f, 3.0f }, { 16.4f, 7.2f, 3.0f }, { 16.4f, 7.2f, 5.0f }, { 15.4f, 7.2f, 5.0f } } });
	b.box(-20.95f, -20.3f, -6.9f, 6.9f, 3.0f, 4.8f, 0.14f);
	for (int i = 0; i < 9; ++i)
	{
		b.box(18.35f, 18.6f, -4.3f + 1.0f * static_cast<float>(i), -3.8f + 1.0f * static_cast<float>(i), 3.2f, 4.8f, 0.04f);
		b.box(-21.1f, -20.9f, -6.2f + 1.45f * static_cast<float>(i), -5.5f + 1.45f * static_cast<float>(i), 3.2f, 4.6f, 0.04f);
	}
	b.use(kPlain);
	spare(b, { 16.7f, 0.0f, 7.9f }, { 1.0f, 0.0f, 0.12f }, 2.8f);
	b.use(kRustIron, true);
	b.rod({ -18.6f, 4.8f, 3.0f }, { -21.0f, 4.8f, 2.8f }, 0.4f, 8);
	b.use(kGunmetal, true);
	b.box(7.2f, 7.6f, 7.0f, 8.1f, 10.4f, 12.0f, 0.08f);
	wheels(b, { { "TIRE01", 8.7f, 5.8f }, { "TIRE04", 8.7f, -5.8f }, { "TIRE02", -9.2f, 5.8f }, { "TIRE03", -9.2f, -5.8f } }, 2.7f, 2.7f, 2.2f, 12, kPaleHub);
	if (!upgrades)
		return;
	b.hidden = b.wear == Burnt;
	b.on("SKIRTS", "BUSUP01", "BUSUP01"); // plates hung along the sides
	for (int i = 0; i < 4; ++i)
	{
		const float x = -20.0f + 7.1f * static_cast<float>(i), top = 9.8f - 0.4f * static_cast<float>(i & 1);
		b.use(i == 1 ? kRibSheet : (i & 1) ? kKhakiDark : kKhaki, true);
		b.box(x, x + 6.8f, 7.5f, 7.85f, 2.9f + 0.3f * static_cast<float>(i & 1), top, 0.08f);
		studs(b, { x + 6.1f, 7.85f, top - 0.6f }, { x + 0.7f, 7.85f, top - 0.6f }, kLeft, 4, 0.2f);
	}
	b.on("RAM", "BUSUP02", "BUSUP02"); // a wedge before the nose
	b.use(kKhakiDark, true);
	b.block({ { { 19.6f, 0.0f, 3.2f }, { 21.4f, 0.0f, 3.2f }, { 20.2f, 0.0f, 9.6f }, { 19.6f, 0.0f, 9.6f } }, { { 15.8f, 8.1f, 3.6f }, { 16.8f, 8.1f, 3.6f }, { 16.2f, 8.1f, 8.8f }, { 15.8f, 8.1f, 8.8f } } });
	b.use(kTeamWorn, true);
	b.rod({ 21.1f, 0.0f, 6.6f }, { 16.7f, 8.1f, 6.3f }, 0.42f, 6);
	b.use(kRustIron, true);
	b.rod({ 16.0f, 3.4f, 4.0f }, { 18.6f, 3.4f, 4.4f }, 0.4f, 6);
	b.hidden = false;
}
void battleBus(Builder &b) { busBody(b, true); }
void battleBusFine(Builder &b) { busBody(b, false); }

// ---- the motorcycle, and what is tied to it ------------------------------------------------------------------------------

enum Pack { Unladen, Charge, Guns, Tube };
void bike(Builder &b, Pack pack)
{
	const float y = -0.4f;
	b.plates = 0.6f;
	b.on("FRAME", "CHASIS");
	b.use(kRustIron);
	b.rod({ 5.6f, y, 9.0f }, { 3.6f, y, 4.4f }, 0.26f, 6);
	b.rod({ 3.6f, y, 4.4f }, { -2.4f, y, 3.9f }, 0.26f, 6);
	b.rod({ -2.4f, y, 3.9f }, { -3.4f, y, 7.4f }, 0.26f, 6);
	b.use(kGunmetal); // the engine: a crankcase, a cylinder leaning forward with fins
	b.box(-2.3f, 1.9f, y - 0.95f, y + 0.95f, 3.8f, 5.9f, 0.3f);
	b.use(kBarePipe);
	b.turned({ 0.6f, y, 5.4f }, { 1.9f, y, 8.4f }, { { 0.0f, 0.9f }, { 0.1f, 0.9f }, { 0.12f, 1.2f }, { 0.2f, 1.2f }, { 0.22f, 0.85f }, { 0.32f, 0.85f }, { 0.34f, 1.2f }, { 0.42f, 1.2f }, { 0.44f, 0.85f }, { 0.54f, 0.85f }, { 0.56f, 1.2f }, { 0.64f, 1.2f }, { 0.66f, 0.8f }, { 1.0f, 0.7f } }, 14);
	for (float s : { -1.0f, 1.0f })
		b.turned({ -1.0f, y + s * 0.9f, 4.9f }, { -1.0f, y + s * 1.2f, 4.9f }, { { 0.0f, 0.8f }, { 0.7f, 0.8f }, { 1.0f, 0.55f } }, 12);
	b.rod({ 2.2f, y - 0.6f, 6.6f }, { 2.9f, y - 1.0f, 4.6f }, 0.26f, 8);
	b.rod({ 2.9f, y - 1.0f, 4.6f }, { -2.4f, y - 1.2f, 4.4f }, 0.26f, 8);
	b.rod({ -2.4f, y - 1.2f, 4.4f }, { -4.6f, y - 1.0f, 7.0f }, 0.28f, 8);
	// Slim khaki panels: over the tank and down in front of the engine, up under the tail.
	b.use(kKhaki);
	b.block({ { { 5.4f, y - 0.7f, 8.4f }, { 5.4f, y + 0.7f, 8.4f }, { 5.6f, y + 0.5f, 10.3f }, { 5.6f, y - 0.5f, 10.3f } }, { { 3.0f, y - 1.5f, 7.6f }, { 3.0f, y + 1.5f, 7.6f }, { 3.2f, y + 0.9f, 10.5f }, { 3.2f, y - 0.9f, 10.5f } }, { { -0.4f, y - 1.1f, 6.9f }, { -0.4f, y + 1.1f, 6.9f }, { -0.4f, y + 0.8f, 8.5f }, { -0.4f, y - 0.8f, 8.5f } }, { { -3.4f, y - 0.8f, 6.7f }, { -3.4f, y + 0.8f, 6.7f }, { -3.4f, y + 0.7f, 7.7f }, { -3.4f, y - 0.7f, 7.7f } } });
	for (float s : { -1.0f, 1.0f })
	{
		b.use(kKhaki);
		b.slab({ { 2.6f, 4.8f }, { 3.3f, 4.6f }, { 5.4f, 7.2f }, { 5.6f, 8.7f }, { 3.4f, 8.2f } }, y + s * 1.25f - 0.14f, y + s * 1.25f + 0.14f, 0.05f);
		b.slab({ { -7.8f, 8.7f }, { -3.2f, 6.9f }, { -3.0f, 7.7f }, { -5.0f, 8.8f }, { -8.0f, 9.3f } }, y + s * 0.75f - 0.1f, y + s * 0.75f + 0.1f);
	}
	studs(b, { 4.6f, y + 1.38f, 7.4f }, { 3.3f, y + 1.38f, 5.6f }, kLeft, 3, 0.1f);
	b.use({ 0.21f, 0.21f, 0.225f, 0.85f, 0.0f, Smooth }); // one long grey seat from the tank to the tail
	b.skin({ Builder::oval(5.0f, y, 10.35f, 0.55f, 0.35f, 0.3f, 2.8f, 12), Builder::oval(3.2f, y, 10.35f, 0.9f, 0.55f, 0.4f, 2.8f, 12), Builder::oval(1.2f, y, 9.3f, 0.95f, 0.5f, 0.6f, 2.8f, 12), Builder::oval(-1.0f, y, 8.3f, 1.0f, 0.5f, 0.6f, 2.8f, 12), Builder::oval(-3.2f, y, 8.2f, 1.05f, 0.5f, 0.6f, 2.8f, 12), Builder::oval(-5.6f, y, 9.0f, 1.0f, 0.45f, 0.5f, 2.8f, 12), Builder::oval(-7.4f, y, 9.45f, 0.75f, 0.3f, 0.35f, 2.8f, 12) });
	b.use(kTeamWorn); // the hind guard, twin silencers under it
	b.slab({ { -8.2f, 7.9f }, { -4.6f, 6.9f }, { -4.6f, 8.6f }, { -7.2f, 9.75f }, { -8.5f, 9.7f } }, y - 0.62f, y + 0.62f, 0.12f);
	b.plaque({ -7.9f, y, 9.72f }, kLeft, { -0.98f, 0.0f, 0.1f }, 1.9f, 1.5f, 0.14f, 0.04f);
	for (float s : { -0.95f, 0.95f })
	{
		b.tint = kTeamWorn;
		b.turned({ -4.4f, y + s, 6.9f }, { -8.3f, y + s * 1.25f, 7.7f }, { { 0.0f, 0.3f }, { 0.12f, 0.5f }, { 0.92f, 0.55f }, { 1.0f, 0.45f } }, 10);
		b.tint = kSoot;
		b.turned({ -8.3f, y + s * 1.25f, 7.7f }, { -8.55f, y + s * 1.27f, 7.75f }, { { 0.0f, 0.34f }, { 1.0f, 0.32f } }, 8);
	}
	if (pack == Guns)
	{
		b.on("GUNS", "MACHINEGUNS", "MACHINEGUNS");
		for (float side : { 2.3f, -2.4f })
		{
			b.use(kGunmetal);
			b.box(2.6f, 6.2f, y + side - 0.45f, y + side + 0.45f, 9.2f, 10.4f, 0.12f);
			gun(b, { 6.0f, y + side, 9.8f }, { 10.3f, y + side, 9.8f }, 0.26f, 0.12f, kGunmetal, kSoot);
			b.tint = kKhakiSmooth;
			b.box(2.8f, 5.0f, y + side - 0.6f, y + side + 0.6f, 7.2f, 9.2f, 0.1f);
		}
		b.use(kRustIron);
		b.rod({ 4.4f, y - 2.4f, 9.5f }, { 4.4f, y + 2.3f, 9.5f }, 0.22f, 6);
	}
	if (pack == Tube)
	{
		b.on("TUBE", "BOX08", "BOX08"); // a launcher slung on the right
		const V3 a = { 0.5f, -4.2f, 5.2f }, m = { 7.8f, -4.2f, 5.9f };
		b.use(kBarePipe);
		b.turned(a, m, { { 0.0f, 0.0f }, { 0.02f, 0.9f }, { 0.0f, 1.25f }, { 0.12f, 0.95f }, { 0.60f, 0.95f } }, 14, false);
		b.use(kSoot);
		b.turned(a, m, { { 0.18f, 0.9f }, { 0.185f, 1.08f }, { 0.42f, 1.08f }, { 0.425f, 0.9f } }, 14, false);
		b.use(kTeamWorn);
		b.turned(a, m, { { 0.595f, 0.9f }, { 0.60f, 1.15f }, { 1.0f, 1.15f }, { 1.0f, 0.85f }, { 0.92f, 0.0f } }, 14, false);
		b.use(kRustIron);
		b.rod({ 1.6f, y - 0.8f, 5.0f }, { 1.6f, -3.5f, 5.3f }, 0.24f, 6);
		b.rod({ 4.2f, y - 1.2f, 7.0f }, { 4.2f, -3.6f, 5.8f }, 0.24f, 6);
	}
	b.on("FORK", "HANDLEBAR");
	for (float s : { -0.85f, 0.85f })
	{
		b.use(kPaleHub);
		b.rod({ 9.0f, y + s, 3.3f }, { 7.4f, y + s, 7.2f }, 0.3f, 8);
		b.use(kGunmetal);
		b.turned({ 7.5f, y + s, 6.9f }, { 6.2f, y + s, 10.2f }, { { 0.0f, 0.4f }, { 0.1f, 0.28f }, { 0.2f, 0.4f }, { 0.3f, 0.28f }, { 0.4f, 0.4f }, { 0.5f, 0.26f }, { 1.0f, 0.26f } }, 8);
	}
	b.use(kKhaki); // a square lamp in a khaki mask, a beak over the wheel
	b.slab({ { 6.2f, 8.4f }, { 7.4f, 8.5f }, { 7.9f, 10.6f }, { 7.1f, 11.2f }, { 6.0f, 11.0f } }, y - 1.05f, y + 1.05f, 0.14f);
	b.block({ { { 5.9f, y - 0.65f, 7.5f }, { 5.9f, y + 0.65f, 7.5f }, { 5.9f, y + 0.5f, 7.9f }, { 5.9f, y - 0.5f, 7.9f } }, { { 8.6f, y - 0.75f, 7.5f }, { 8.6f, y + 0.75f, 7.5f }, { 8.6f, y + 0.5f, 7.95f }, { 8.6f, y - 0.5f, 7.95f } }, { { 11.6f, y - 0.35f, 6.8f }, { 11.6f, y + 0.35f, 6.8f }, { 11.6f, y + 0.25f, 7.0f }, { 11.6f, y - 0.25f, 7.0f } } });
	b.use(kTeamWorn);
	b.block({ { { 6.6f, y - 0.36f, 7.85f }, { 6.6f, y + 0.36f, 7.85f }, { 6.6f, y + 0.36f, 8.05f }, { 6.6f, y - 0.36f, 8.05f } }, { { 8.6f, y - 0.36f, 7.9f }, { 8.6f, y + 0.36f, 7.9f }, { 8.6f, y + 0.36f, 8.1f }, { 8.6f, y - 0.36f, 8.1f } }, { { 11.3f, y - 0.2f, 6.98f }, { 11.3f, y + 0.2f, 6.98f }, { 11.3f, y + 0.2f, 7.16f }, { 11.3f, y - 0.2f, 7.16f } } });
	b.use(kLamp);
	b.plaque({ 7.66f, y, 9.5f }, kOnFront, { 0.5f, 0.0f, 2.1f }, 1.4f, 1.2f, 0.1f, 0.03f);
	b.use(kGunmetal);
	b.block({ { { 5.6f, y - 2.6f, 11.1f }, { 6.5f, y - 2.4f, 10.9f }, { 6.5f, y - 2.4f, 11.6f }, { 5.6f, y - 2.6f, 11.7f } }, { { 5.9f, y - 0.8f, 10.4f }, { 7.2f, y - 0.8f, 10.6f }, { 7.2f, y - 0.8f, 11.7f }, { 5.9f, y - 0.8f, 11.4f } }, { { 5.9f, y + 0.8f, 10.4f }, { 7.2f, y + 0.8f, 10.6f }, { 7.2f, y + 0.8f, 11.7f }, { 5.9f, y + 0.8f, 11.4f } }, { { 5.6f, y + 2.6f, 11.1f }, { 6.5f, y + 2.4f, 10.9f }, { 6.5f, y + 2.4f, 11.6f }, { 5.6f, y + 2.6f, 11.7f } } });
	b.rod({ 6.0f, y - 2.4f, 11.3f }, { 5.6f, y - 4.2f, 11.6f }, 0.2f, 6);
	b.rod({ 6.0f, y + 2.4f, 11.3f }, { 5.6f, y + 4.2f, 11.6f }, 0.2f, 6);
	b.use(kTeamWorn);
	b.rod({ 5.85f, y - 3.0f, 11.4f }, { 5.5f, y - 4.75f, 11.75f }, 0.36f, 8);
	b.rod({ 5.85f, y + 3.0f, 11.4f }, { 5.5f, y + 4.75f, 11.75f }, 0.36f, 8);
	b.hidden = b.wear == Burnt;
	if (pack == Charge)
	{
		b.on("CHARGE", "BOMBBIKE", "BOMBBIKE");
		b.use(kPlain);
		for (float s : { -1.7f, 0.0f, 1.7f })
			keg(b, { 9.2f, y + s, 11.1f }, { 9.2f, y + s, 13.4f }, 0.76f, kKhakiDark, 12);
		b.tint = kRedWire;
		b.box(8.6f, 9.8f, y - 2.6f, y + 2.6f, 11.9f, 12.4f, 0.06f);
		for (float s : { -0.85f, 0.85f })
			b.rod({ 6.1f, y + s, 10.5f }, { 9.0f, y + s, 11.9f }, 0.2f, 6);
	}
	b.hidden = false;
	auto wheel = [&](const char *joint, float x) {
		b.on(joint, joint);
		if (b.wear == Burnt && x > 0.0f)
			return;
		b.use(kRubber);
		b.tyre({ x, y, 3.35f }, 3.2f, 1.15f, 16, kPaleHub);
		b.tint = kPaleHub; // (a tyre has its wheel on one side only)
		b.turned({ x, y - 0.55f, 3.35f }, { x, y - 0.9f, 3.35f }, { { 0.0f, 2.0f }, { 0.35f, 1.9f }, { 0.4f, 0.7f }, { 1.0f, 0.5f } }, 16);
		b.tint = kGunmetal;
		for (int k = 0; k < 8; ++k)
		{
			const float q = 0.785398f * static_cast<float>(k);
			b.rod({ x + 1.35f * std::cos(q), y - 0.6f, 3.35f + 1.35f * std::sin(q) }, { x + 1.35f * std::cos(q), y - 0.76f, 3.35f + 1.35f * std::sin(q) }, 0.2f, 6);
		}
	};
	wheel("TIRE01", 9.0f);
	b.on("SPRING", "SHOCK");
	b.use(kPaleHub);
	for (float s : { -0.85f, 0.85f })
		b.block({ { { -0.6f, y + s - 0.16f, 4.8f }, { -0.6f, y + s + 0.16f, 4.8f }, { -0.6f, y + s + 0.16f, 5.7f }, { -0.6f, y + s - 0.16f, 5.7f } }, { { -5.6f, y + s - 0.16f, 3.0f }, { -5.6f, y + s + 0.16f, 3.0f }, { -5.6f, y + s + 0.16f, 3.6f }, { -5.6f, y + s - 0.16f, 3.6f } } });
	b.use(kGunmetal);
	b.turned({ -2.2f, y, 4.7f }, { -3.0f, y, 7.2f }, { { 0.0f, 0.35f }, { 0.2f, 0.35f }, { 0.22f, 0.55f }, { 0.8f, 0.55f }, { 0.82f, 0.35f }, { 1.0f, 0.35f } }, 10);
	wheel("TIRE00", -5.3f);
}
void bikeCharge(Builder &b) { bike(b, Charge); }
void bikePlain(Builder &b) { bike(b, Unladen); }
void bikeGuns(Builder &b) { bike(b, Guns); }
void bikeTube(Builder &b) { bike(b, Tube); }

// ---- three cars off the street ---------------------------------------------------------------------------------------------

struct Car { float tail, cab, screen, nose, half, belt, face, bed, rear, front, hub; };
// What they have in common: a two-coloured body with a bright line round it, a bonnet, an open
// bed with a ribbed floor.
void carBody(Builder &b, const Car &c)
{
	const float mid = 5.35f, r = c.hub + 0.75f;
	b.plates = 1.4f;
	b.on("HULL", "CHASSIS");
	b.use(kRustIron);
	b.box(c.tail + 0.6f, c.nose - 0.6f, -c.half + 2.2f, c.half - 2.2f, 1.7f, 3.4f, 0.15f);
	b.use(kGunmetal, true);
	for (float x : { c.front, c.rear })
		b.rod({ x, 0.0f, c.hub }, { x, c.half - 0.8f, c.hub }, 0.35f);
	Line low = sill(c.tail, c.nose, 2.6f, { c.rear, c.front }, c.hub, r);
	low.insert(low.end(), { { c.nose + 0.1f, mid }, { c.tail, mid } });
	b.use(kSaloonLow, true);
	b.slab(low, 0.4f, c.half, 0.06f);
	b.use(kSaloon);
	b.slab({ { c.cab, mid - 0.05f }, { c.nose + 0.1f, mid - 0.05f }, { c.nose, c.face - 0.5f }, { c.nose - 0.5f, c.face }, { c.screen, c.belt }, { c.cab, c.belt } }, -c.half, c.half, 0.24f);
	b.use(kSaloon, true); // the bed's sides
	b.slab({ { c.tail, mid - 0.05f }, { c.cab + 0.1f, mid - 0.05f }, { c.cab + 0.1f, c.bed }, { c.tail, c.bed } }, c.half - 0.55f, c.half, 0.12f);
	b.use(kSaloonLow);
	b.box(c.cab - 0.15f, c.cab + 0.1f, -c.half + 0.5f, c.half - 0.5f, mid, c.belt, 0.02f);
	const int ribs = 11;
	for (int i = 0; i < ribs; ++i) // its floor
	{
		const float w = (2.0f * c.half - 1.3f) / static_cast<float>(ribs), y = -c.half + 0.65f + w * static_cast<float>(i);
		b.use({ 0.27f, 0.265f, 0.26f, 0.6f, 0.3f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f });
		b.box(c.tail + 0.05f, c.cab - 0.2f, y, y + w * 0.62f, mid - 0.1f, mid + 0.22f, 0.06f);
		b.use(kRustIron);
		b.box(c.tail + 0.05f, c.cab - 0.2f, y + w * 0.62f, y + w, mid - 0.1f, mid + 0.06f);
	}
	b.use(kSoot, true); // a bright line between two dark ones, broken where the doors are
	b.box(c.tail + 0.1f, c.nose - 0.1f, c.half - 0.04f, c.half + 0.05f, 5.15f, 5.95f, 0.02f);
	b.use(kTrim, true);
	b.box(c.tail + 0.1f, c.cab - 0.4f, c.half - 0.04f, c.half + 0.12f, 5.35f, 5.75f, 0.04f);
	b.box(c.cab, c.nose - 0.1f, c.half - 0.04f, c.half + 0.12f, 5.35f, 5.75f, 0.04f);
	b.use(kSoot, true); // the doors
	b.box(c.cab + 0.35f, c.cab + 0.47f, c.half - 0.02f, c.half + 0.04f, 2.9f, c.belt - 0.1f);
	b.box(c.screen + 0.2f, c.screen + 0.32f, c.half - 0.02f, c.half + 0.04f, 3.4f, c.belt - 0.1f);
	b.use(kBarePipe, true);
	b.box(c.cab + 0.9f, c.cab + 1.9f, c.half, c.half + 0.2f, 6.5f, 6.75f, 0.04f);
	archLip(b, c.front, c.hub, r, c.half, kSaloonLow);
	archLip(b, c.rear, c.hub, r, c.half, kSaloonLow);
	// The bonnet: rusted vents under the windscreen, a bright strip, plasters.
	const V3 fall = { c.screen - c.nose + 0.5f, 0.0f, c.belt - c.face };
	auto on = [&](float t, float y) { return V3{ c.screen - fall.x * t, y, c.belt - fall.z * t - 0.02f }; };
	b.use(kRustIron);
	for (int i = 0; i < 6; ++i)
		b.plaque(on(0.12f, (static_cast<float>(i) - 2.5f) * c.half * 0.29f), kLeft, fall, c.half * 0.23f, 0.75f, 0.07f, 0.02f);
	b.use(kTrim);
	b.plaque(on(0.60f, 0.0f), kLeft, fall, 0.3f, (c.nose - c.screen) * 0.66f, 0.06f, 0.02f);
	b.use(kPlain);
	patch(b, on(0.45f, -c.half * 0.5f), kLeft, fall, 2.0f, 1.3f, kTrim, 0.1f);
	patch(b, on(0.70f, c.half * 0.55f), kLeft, fall, 1.9f, 1.4f, kKhakiSmooth, -0.05f);
	b.use(kPlain, true);
	patch(b, { c.rear + 4.2f, c.half + 0.05f, 4.1f }, kOnLeft, kUp, 2.6f, 1.6f, kKhakiSmooth, 0.05f);
	b.use(kBarePipe);
	b.louvre({ c.nose, 0.0f, 4.9f }, kOnFront, kUp, c.half * 1.15f, 1.7f, 5, 0.22f);
	b.use(kSoot, true);
	b.plaque({ c.nose + 0.03f, c.half * 0.79f, 4.9f }, kOnFront, kUp, c.half * 0.36f, 1.8f, 0.1f, 0.03f);
	lampPair(b, c.nose + 0.35f, c.half * 0.79f, 4.95f, 0.66f);
	b.use(kRed, true);
	b.plaque({ c.tail, c.half - 0.3f, 4.4f }, kOnBack, kUp, 0.5f, 1.1f, 0.12f, 0.03f);
}
void treads(Builder &b, float x0, float x1, float half, float z0, float z1) // a bumper cut from a tyre
{
	b.use(kRubber);
	b.box(x0, x1, -half, half, z0, z1, 0.14f);
	const int n = 9;
	for (int i = 0; i < n; ++i)
	{
		const float y = -half + 0.2f + (2.0f * half - 0.4f) * static_cast<float>(i) / static_cast<float>(n);
		b.box(x0 - 0.1f, x1 + 0.1f, y, y + half * 0.11f, z0 + 0.2f, z1 - 0.2f, 0.03f);
	}
}
// The board that closes the bed, let down on two chains.
void tailboard(Builder &b, const Car &c, float to, float z, Tint inside)
{
	b.use(kSaloon);
	b.block({ { { c.tail, -c.half + 0.5f, 5.0f }, { c.tail, c.half - 0.5f, 5.0f }, { c.tail, c.half - 0.5f, 5.4f }, { c.tail, -c.half + 0.5f, 5.4f } }, { { to, -c.half + 0.5f, z }, { to, c.half - 0.5f, z }, { to, c.half - 0.5f, z + 0.4f }, { to, -c.half + 0.5f, z + 0.4f } } });
	b.use(inside);
	b.plaque({ (c.tail + to) * 0.5f, 0.0f, (5.4f + z + 0.4f) * 0.5f }, kLeft, unit(V3{ to - c.tail, 0.0f, z - 5.0f }), c.half * 1.5f, std::fabs(to - c.tail) * 0.66f, 0.06f);
	b.use(kGunmetal, true);
	b.rod({ c.tail + 0.2f, c.half - 0.4f, c.bed - 0.3f }, { to + 0.4f, c.half - 0.6f, z + 0.3f }, 0.09f, 4);
}

void offRoader(Builder &b)
{
	settle(b, 1.4f, 0.05f);
	const Car c = { -10.0f, -1.8f, 3.9f, 11.4f, 5.7f, 7.8f, 7.2f, 7.8f, -7.0f, 8.3f, 2.25f };
	carBody(b, c);
	cabin(b, { -1.7f, 4.1f, 5.4f, 7.7f, -1.5f, 2.5f, 4.7f, 10.5f }, kSaloon, 4);
	teamRoof(b, -1.6f, 2.6f, 4.75f, 10.5f);
	b.use(kPlain); // the spare lies on its bonnet
	spare(b, { 7.6f, 0.0f, 7.5f }, kUp, 2.9f);
	b.use(kGunmetal);
	b.box(11.5f, 12.7f, -6.0f, 6.0f, 2.7f, 4.2f, 0.12f);
	b.box(-11.6f, -10.0f, -5.4f, -1.4f, 2.4f, 3.7f, 0.1f);
	b.box(-11.6f, -10.0f, 1.4f, 5.4f, 2.4f, 3.7f, 0.1f);
	b.use(kKhakiDark, true); // rails on the bed's sides
	b.box(-9.2f, -2.0f, 5.05f, 5.6f, 7.7f, 8.15f, 0.08f);
	tailboard(b, c, -14.3f, 6.2f, kSoot);
	b.use(kPlain);
	can(b, -3.4f, 3.6f, 5.55f);
	sack(b, { -7.0f, -2.8f, 5.55f }, 3.2f, 2.0f, 1.1f, 20.0f);
	wheels(b, { { "TIRE01", 8.3f, 5.2f }, { "TIRE02", 8.3f, -5.2f }, { "TIRE03", -7.0f, 5.2f }, { "TIRE04", -7.0f, -5.2f } }, 2.2f, 2.25f, 1.9f, 12, kBarePipe);
}

void pickup(Builder &b)
{
	settle(b, 1.2f, 0.05f);
	const Car c = { -14.6f, -1.6f, 5.1f, 14.2f, 5.7f, 7.4f, 6.9f, 7.4f, -7.4f, 9.9f, 2.0f };
	carBody(b, c);
	cabin(b, { -1.3f, 5.3f, 5.4f, 7.3f, -0.8f, 3.6f, 4.4f, 9.55f }, kSaloon, 5);
	teamRoof(b, -0.9f, 3.7f, 4.45f, 9.55f);
	treads(b, 14.2f, 15.1f, 5.7f, 2.5f, 4.0f);
	b.use(kRubber, true);
	b.box(-15.6f, -14.6f, 2.6f, 5.6f, 2.4f, 4.0f, 0.12f);
	b.use(kGunmetal); // a gate of square pipe, spikes on it
	for (float z : { 3.0f, 7.9f })
		b.box(15.3f, 15.75f, -5.7f, 5.7f, z, z + 0.45f, 0.05f);
	b.use(kGunmetal, true);
	for (float y : { 2.2f, 5.3f })
	{
		b.box(15.25f, 15.85f, y - 0.26f, y + 0.26f, 2.2f, 9.0f, 0.05f);
		for (float z : { 3.5f, 7.4f })
			b.turned({ 15.7f, y, z }, { 19.2f, y + 0.3f, z - 0.3f }, { { 0.0f, 0.3f }, { 1.0f, 0.02f } }, 6);
		b.rod({ 15.4f, y, 7.9f }, { 12.4f, y, 6.8f }, 0.14f, 5);
	}
	tailboard(b, c, -17.9f, 5.3f, kRustIron);
	b.use(kPlain);
	spare(b, { -4.0f, -2.6f, 5.55f }, kUp, 1.9f);
	wheels(b, { { "TIRE01", 9.9f, 5.2f }, { "TIRE02", 9.9f, -5.2f }, { "TIRE03", -7.4f, 5.2f }, { "TIRE04", -7.4f, -5.2f } }, 1.95f, 1.95f, 1.5f, 14, kPaleHub);
}

void cutVan(Builder &b)
{
	settle(b, 1.4f, 0.05f);
	const Car c = { -12.6f, 0.2f, 8.8f, 13.0f, 6.4f, 7.1f, 6.4f, 7.1f, -7.6f, 10.4f, 2.15f };
	carBody(b, c);
	b.use(kSaloon); // the cab, as wide as the load behind
	b.block({ rectAt(0.2f, 9.0f, -6.3f, 6.3f, 7.0f), rectAt(0.2f, 6.4f, -5.5f, 5.5f, 9.6f) });
	glaze(b, { 9.0f, -6.3f, 7.0f }, { 9.0f, 6.3f, 7.0f }, { 6.4f, 5.5f, 9.6f }, { 6.4f, -5.5f, 9.6f }, 0.42f, 4);
	b.use(kSaloon, true);
	glaze(b, { 8.4f, 6.3f, 7.1f }, { 4.4f, 6.3f, 7.1f }, { 4.4f, 5.5f, 9.6f }, { 6.2f, 5.5f, 9.6f }, 0.34f, 1);
	teamRoof(b, 0.2f, 6.5f, 5.6f, 9.6f);
	b.use(kSaloon, true); // its sides, all that is left behind
	b.block({ { { -12.6f, 5.8f, 7.0f }, { -12.6f, 6.36f, 7.0f }, { -12.2f, 5.56f, 9.7f }, { -12.2f, 5.0f, 9.7f } }, { { 0.3f, 5.8f, 7.0f }, { 0.3f, 6.36f, 7.0f }, { 0.3f, 5.56f, 9.7f }, { 0.3f, 5.0f, 9.7f } } });
	b.use(kSaloonLow, true); // the cut, ragged
	Line torn = { { -12.2f, 9.4f }, { 0.3f, 9.4f } };
	for (int i = 0; i < 14; ++i)
		torn.push_back({ 0.2f - 0.95f * static_cast<float>(i), 9.68f + ((i & 1) ? 0.24f : 0.0f) + 0.10f * std::sin(static_cast<float>(i) * 1.9f) });
	b.slab(torn, 5.0f, 5.62f);
	const V3 lean = { 0.0f, -0.8f, 3.2f };
	b.use(kKhakiSmooth, true);
	for (float x : { -1.9f, -6.2f, -10.3f })
		b.plaque({ x, 5.95f, 8.35f }, kOnLeft, lean, 3.7f, 2.0f, 0.1f, 0.04f);
	b.use(kPlain, true);
	patch(b, { -9.6f, 6.02f, 8.4f }, kOnLeft, lean, 1.2f, 1.4f, kTrim);
	b.use(kSaloonLow); // the back wall, halfway up
	b.box(-12.7f, -12.2f, -5.9f, 5.9f, 5.2f, 6.9f, 0.06f);
	treads(b, -13.8f, -12.7f, 6.7f, 2.3f, 4.2f);
	treads(b, 13.1f, 14.1f, 6.7f, 2.3f, 4.2f);
	b.use(kPlain);
	spare(b, { -12.7f, 2.6f, 5.9f }, kAft, 2.1f);
	sack(b, { -2.6f, 3.0f, 5.55f }, 3.4f, 2.0f, 1.2f, 85.0f);
	sack(b, { -2.4f, -2.4f, 5.55f }, 3.4f, 2.0f, 1.2f, 96.0f);
	wheels(b, { { "TIRE01", 10.4f, 6.05f }, { "TIRE02", 10.4f, -6.05f }, { "TIRE03", -7.6f, 6.05f }, { "TIRE04", -7.6f, -6.05f } }, 2.1f, 2.1f, 1.7f, 14, kPaleHub);
}

// ---- the cargo aeroplane --------------------------------------------------------------------------------------------------------

void cargoPlane(Builder &b)
{
	const Tint skin = { 0.44f, 0.38f, 0.235f, 0.65f, 0.1f, Sheet, 0.41f, 0.35f, 0.21f, 1.6f, 0.35f }, panel = { 0.175f, 0.16f, 0.12f, 0.7f, 0.1f, Sheet, 0.165f, 0.15f, 0.11f, 1.6f, 0.20f }, wing = { 0.255f, 0.21f, 0.13f, 0.7f, 0.1f, Sheet, 0.235f, 0.19f, 0.115f, 1.6f, 0.35f };
	b.plates = 1.8f;
	b.on("HULL", "CHASSIS");
	// Straight as a pipe, flat on top; the tail only rises underneath.
	auto hoop = [](float x, float half, float top, float low) { const float z = (top + low) * 0.5f; return Builder::oval(x, 0.0f, z, half, top - z, z - low, 2.7f); };
	const std::vector<Ring> body = { hoop(36.8f, 0.7f, 6.4f, 5.0f), hoop(35.9f, 2.4f, 8.2f, 3.2f), hoop(33.8f, 3.8f, 9.6f, 1.8f), hoop(31.0f, 4.4f, 10.3f, 1.1f), hoop(27.4f, 4.6f, 10.5f, 0.8f), hoop(17.6f, 4.6f, 10.5f, 0.7f), hoop(16.4f, 4.6f, 10.5f, 0.7f), hoop(-2.0f, 4.6f, 10.5f, 0.7f), hoop(-3.2f, 4.6f, 10.5f, 0.7f), hoop(-20.0f, 4.5f, 10.5f, 1.2f), hoop(-34.0f, 3.1f, 10.6f, 4.8f), hoop(-48.0f, 1.9f, 10.6f, 7.0f), hoop(-52.6f, 1.2f, 10.2f, 7.6f) };
	b.use(skin);
	b.skin(body);
	b.use(panel); // a dark walk along its back
	b.over(body, 4.1f, 4.98f, 0.17f, 0.33f, 0.09f);
	b.over(body, 6.08f, 6.92f, 0.17f, 0.33f, 0.09f);
	b.over(body, 8.08f, 10.8f, 0.17f, 0.33f, 0.09f);
	b.use(kDirtyGlass); // a nose all of panes, behind bars of the skin
	b.tint = { 0.27f, 0.23f, 0.22f, 0.12f, 0.1f };
	for (int r = 0; r < 4; ++r)
		for (int i = 0; i < 12; ++i)
			if (r < 3 || (i > 0 && i < 5))
				b.over(body, static_cast<float>(r) + (r ? 0.07f : 0.35f), static_cast<float>(r) + 0.93f, static_cast<float>(i) / 12.0f + 0.008f, static_cast<float>(i + 1) / 12.0f - 0.008f, 0.07f);
	b.use(kTeamWorn); // two bands
	for (float r : { 5.0f, 7.0f })
	{
		b.over(body, r, r + 1.0f, 0.0f, 0.5f, 0.12f);
		b.over(body, r, r + 1.0f, 0.5f, 0.999f, 0.12f);
	}
	b.over(body, 9.0f, 9.56f, 0.93f, 0.999f, 0.10f); // a strip on each side
	b.over(body, 9.0f, 9.56f, 0.0f, 0.07f, 0.10f);
	b.over(body, 9.0f, 9.56f, 0.43f, 0.57f, 0.10f);
	b.use(kSoot, true); // windows
	for (float x : { 24.6f, 13.6f, -12.6f, -15.0f })
		b.plaque({ x, 4.55f, 7.2f }, kOnLeft, kUp, 1.4f, 1.5f, 0.12f, 0.03f);
	b.use(panel, true); // the door it is loaded by
	b.plaque({ 20.4f, 4.5f, 5.6f }, kOnLeft, kUp, 3.2f, 5.0f, 0.12f, 0.03f);
	b.use(skin); // a keel along the belly, plated
	b.block({ rectAt(-17.0f, 21.0f, -4.0f, 4.0f, 0.0f), rectAt(-18.0f, 23.0f, -4.3f, 4.3f, 3.0f) });
	b.use(kKhakiDark, true);
	for (int i = 0; i < 5; ++i)
		b.plaque({ 18.0f - 7.4f * static_cast<float>(i), 4.18f, 1.6f }, kOnLeft, { 0.0f, 0.1f, 1.0f }, 5.6f, 1.7f, 0.12f, 0.04f);
	// Wings swept back, lifting a little; darker panels let into them, a lamp at each root.
	const V3 up = { 0.0f, 0.0f, 1.0f }, l0 = { 14.7f, 3.4f, 8.6f }, t0 = { -8.4f, 3.4f, 8.4f }, l1 = { -7.8f, 47.0f, 11.2f }, t1 = { -15.6f, 47.0f, 11.1f };
	auto lead = [&](float t) { return mix3(l0, l1, t); };
	auto trail = [&](float t) { return mix3(t0, t1, t); };
	b.use(wing, true);
	b.foil(l0, t0, lead(0.94f), trail(0.94f), up, 2.2f, 0.8f);
	b.foil(lead(0.94f), trail(0.94f), l1 + V3{ -2.6f, 0.0f, 0.0f }, t1 + V3{ 1.0f, 0.0f, 0.0f }, up, 0.8f, 0.4f);
	b.use(panel, true); // flaps, and a strip of tar cloth forward
	auto strip = [&](float a, float c, float from, float to, float out) {
		auto at = [&](float t, float u, float d) { return mix3(lead(t), trail(t), u) + up * ((2.2f + (0.8f - 2.2f) * t / 0.94f) * 0.5f * (1.0f - std::fabs(u - 0.4f) * 1.1f) + d); };
		b.block({ { at(a, from, -0.5f), at(a, to, -0.5f), at(a, to, out), at(a, from, out) }, { at(c, from, -0.5f), at(c, to, -0.5f), at(c, to, out), at(c, from, out) } });
	};
	strip(0.10f, 0.46f, 0.72f, 0.86f, 0.12f);
	strip(0.50f, 0.90f, 0.72f, 0.86f, 0.12f);
	strip(0.62f, 0.92f, 0.10f, 0.20f, 0.12f);
	b.use(kKhakiSmooth, true); // plasters
	strip(0.20f, 0.24f, 0.36f, 0.48f, 0.10f);
	strip(0.42f, 0.46f, 0.40f, 0.54f, 0.10f);
	strip(0.74f, 0.77f, 0.36f, 0.52f, 0.10f);
	b.use(kKhakiDark, true);
	b.turned({ 7.0f, 8.8f, 9.6f }, { 7.0f, 8.8f, 10.25f }, { { 0.0f, 1.0f }, { 1.0f, 0.9f } }, 12);
	b.use(kRed, true);
	b.turned({ 7.0f, 8.8f, 10.25f }, { 7.0f, 8.8f, 10.55f }, { { 0.0f, 0.7f }, { 1.0f, 0.4f } }, 10);
	// Engines in long cowls under the leading edge.
	const V3 shaft[2] = { { 14.4f, 14.3f, 6.7f }, { 7.0f, 28.5f, 7.2f } };
	for (int i = 0; i < 2; ++i)
	{
		const V3 a = shaft[i] + V3{ -0.4f, 0.0f, 0.0f }, e = shaft[i] + V3{ -13.6f, 0.0f, i ? 2.2f : 1.6f };
		b.use(skin, true);
		b.turned(a, e, { { 0.0f, 1.1f }, { 0.03f, 1.75f }, { 0.10f, 2.1f }, { 0.50f, 2.1f }, { 0.78f, 1.3f }, { 1.0f, 0.3f } }, 14);
		b.use(kSoot, true);
		b.turned(a, e, { { -0.005f, 1.0f }, { 0.0f, 0.9f } }, 14);
		for (float s : { -1.0f, 1.0f })
			b.plaque(shaft[i] + V3{ -4.2f, 2.04f * s, 0.6f }, s > 0.0f ? kOnLeft : kFore, kUp, 1.7f, 1.0f, 0.12f, 0.03f);
		b.use(panel, true);
		b.box(shaft[i].x - 9.0f, shaft[i].x - 3.4f, shaft[i].y - 0.6f, shaft[i].y + 0.6f, 7.4f, i ? 10.2f : 9.4f, 0.15f);
	}
	// The tailplane, and one tall fin with their mark.
	b.use(wing, true);
	b.foil({ -35.3f, 1.4f, 9.2f }, { -46.6f, 1.4f, 9.2f }, { -40.4f, 17.6f, 9.6f }, { -45.6f, 17.6f, 9.6f }, up, 1.1f, 0.5f);
	b.use(panel, true);
	b.foil({ -43.9f, 2.4f, 9.35f }, { -45.2f, 2.4f, 9.35f }, { -44.0f, 15.6f, 9.7f }, { -45.0f, 15.6f, 9.7f }, up, 1.0f, 0.7f);
	const V3 f0 = { -34.4f, 0.0f, 10.0f }, f1 = { -47.8f, 0.0f, 10.0f }, f2 = { -39.9f, 0.0f, 22.7f }, f3 = { -46.0f, 0.0f, 22.7f };
	b.use(wing);
	b.foil(f0, f1, f2, f3, kLeft, 1.2f, 0.7f);
	b.use(panel);
	b.foil(mix3(mix3(f0, f2, 0.12f), mix3(f1, f3, 0.12f), 0.80f), mix3(mix3(f0, f2, 0.12f), mix3(f1, f3, 0.12f), 0.92f), mix3(mix3(f0, f2, 0.9f), mix3(f1, f3, 0.9f), 0.78f), mix3(mix3(f0, f2, 0.9f), mix3(f1, f3, 0.9f), 0.92f), kLeft, 0.95f, 0.7f);
	const Tint chalk = { 0.80f, 0.79f, 0.74f, 0.6f };
	crest(b, { -41.6f, 0.52f, 16.0f }, kOnLeft, kUp, 2.5f, chalk);
	crest(b, { -41.6f, -0.52f, 16.0f }, kFore, kUp, 2.5f, chalk);
	b.use(kGunmetal);
	b.rod({ 21.0f, 0.0f, 10.4f }, { 20.2f, 0.0f, 13.2f }, 0.12f, 5);
	b.rod({ 12.0f, 0.0f, 10.4f }, { 11.2f, 0.0f, 13.6f }, 0.12f, 5);
	const char *const joint[4] = { "PROPELLER01", "PROPELLER02", "PROPELLER03", "PROPELLER04" };
	const V3 hub[4] = { { 7.0f, -28.8f, 7.2f }, { 14.4f, -14.6f, 6.8f }, { 14.4f, 14.0f, 6.6f }, { 7.0f, 28.2f, 7.2f } };
	std::vector<Stamp> four;
	for (int i = 0; i < 4; ++i)
	{
		b.on(joint[i], joint[i]);
		four.push_back({ b.part, hub[i] });
	}
	b.stamps = four;
	b.tint = kKhakiDark;
	b.turned({ -0.4f, 0.0f, 0.0f }, { 1.8f, 0.0f, 0.0f }, { { 0.0f, 1.0f }, { 0.5f, 0.85f }, { 1.0f, 0.1f } }, 12);
	b.tint = kGunmetal;
	for (int i = 0; i < 4; ++i)
	{
		const float q = 1.5707963f * static_cast<float>(i);
		const V3 o = { 0.0f, std::cos(q), std::sin(q) }, n = { 0.0f, -std::sin(q), std::cos(q) };
		b.block({ { o * 0.7f + n * 0.35f + V3{ 0.45f, 0.0f, 0.0f }, o * 0.7f - n * 0.35f + V3{ 0.15f, 0.0f, 0.0f }, o * 0.7f - n * 0.35f, o * 0.7f + n * 0.35f + V3{ 0.3f, 0.0f, 0.0f } }, { o * 6.6f + n * 0.5f + V3{ 0.4f, 0.0f, 0.0f }, o * 6.6f - n * 0.5f + V3{ 0.2f, 0.0f, 0.0f }, o * 6.6f - n * 0.5f + V3{ 0.05f, 0.0f, 0.0f }, o * 6.6f + n * 0.5f + V3{ 0.25f, 0.0f, 0.0f } } });
	}
}
// The leaves of its belly, on their hinges.
void bellyDoors(Builder &b)
{
	b.plates = 1.4f;
	for (int k = 0; k < 2; ++k)
	{
		const float s = k ? -1.0f : 1.0f;
		b.on(k ? "LEAFR" : "LEAFL", k ? "DOOR02" : "DOOR01");
		b.use(kKhaki);
		b.box(-20.8f, -2.7f, std::min(0.05f * s, 6.2f * s), std::max(0.05f * s, 6.2f * s), 0.0f, 0.28f, 0.05f);
		b.use(kRustIron);
		for (int i = 0; i < 5; ++i)
			b.box(-20.0f + 3.9f * static_cast<float>(i), -19.4f + 3.9f * static_cast<float>(i), std::min(0.3f * s, 5.9f * s), std::max(0.3f * s, 5.9f * s), 0.26f, 0.55f, 0.04f);
		b.box(-20.6f, -2.9f, std::min(5.5f * s, 6.1f * s), std::max(5.5f * s, 6.1f * s), 0.26f, 0.6f, 0.04f);
	}
}

// ---- a lorry with its drums, only ever seen burnt out ----------------------------------------------------------------------------

void burntLorry(Builder &b)
{
	const Tint black = { 0.10f, 0.09f, 0.08f, 0.9f, 0.2f, Smooth, 0.14f, 0.11f, 0.085f, 1.2f, 0.5f }, scorched = { 0.20f, 0.17f, 0.125f, 0.9f, 0.1f, Smooth, 0.10f, 0.085f, 0.07f, 2.0f, 0.6f };
	b.plates = 1.3f;
	b.on("HULL", "CHASSIS");
	b.fit = [](V3 p) { return V3{ p.x, p.y, std::max(p.z - 1.1f + 0.07f * p.y, -0.8f) }; };
	b.use(black);
	b.box(-19.0f, 14.0f, -3.0f, 3.0f, 2.2f, 4.2f, 0.2f);
	b.use(scorched); // a blunt cab, its roof pressed in
	b.slab({ { 4.4f, 3.6f }, { 14.4f, 3.6f }, { 14.9f, 7.6f }, { 13.6f, 12.0f }, { 9.6f, 12.4f }, { 4.4f, 13.6f } }, -6.6f, 6.6f, 0.3f);
	b.use(black);
	smashed(b, { 14.25f, 0.0f, 9.9f }, kOnFront, { -1.3f, 0.0f, 4.4f }, 11.0f, 3.4f, 0.6f);
	b.use(black, true);
	smashed(b, { 10.4f, 6.6f, 9.6f }, kOnLeft, kUp, 4.4f, 3.0f, 2.0f);
	b.use(black);
	b.louvre({ 14.75f, 0.0f, 6.0f }, kOnFront, kUp, 6.4f, 2.4f, 5, 0.3f);
	b.box(14.4f, 15.0f, -6.8f, 6.8f, 3.2f, 4.4f, 0.12f);
	b.box(-19.4f, 3.8f, -6.8f, 6.8f, 4.2f, 4.9f, 0.1f);
	b.use(scorched, true);
	for (int i = 0; i < 5; ++i)
		b.box(-18.8f + 5.0f * static_cast<float>(i), -18.2f + 5.0f * static_cast<float>(i), 6.4f, 6.8f, 4.8f, 8.4f - 1.1f * static_cast<float>(i & 1), 0.06f);
	auto wheel = [&](const char *joint, float x, float y) {
		b.on(joint, joint);
		b.use(black);
		b.turned({ x, y - 1.1f, 2.9f }, { x, y + 1.1f, 2.9f }, { { 0.0f, 0.0f }, { 0.0f, 1.5f }, { 0.0f, 2.5f }, { 0.2f, 2.7f }, { 0.8f, 2.7f }, { 1.0f, 2.5f }, { 1.0f, 1.5f }, { 0.7f, 1.3f }, { 0.7f, 0.0f } }, 16, false);
	};
	wheel("TIRE02", 8.4f, -6.6f);
	wheel("TIRE04", -12.8f, -6.6f);
	b.fit = nullptr;
	b.on("TIRE01", "TIRE01"); // one lies where it fell
	b.use(black);
	b.turned({ 8.4f, 5.4f, 0.0f }, { 8.4f, 5.4f, 2.0f }, { { 0.0f, 2.5f }, { 0.2f, 2.7f }, { 0.8f, 2.7f }, { 1.0f, 2.5f }, { 1.0f, 1.5f }, { 0.8f, 1.3f }, { 0.8f, 0.0f } }, 16);
	// Its drums, still in a heap on the bed, or rolled off to the left.
	b.on("DRUMS", "BOX04");
	b.use(kPlain);
	keg(b, { -18.0f, -4.4f, 6.0f }, { -10.0f, -4.4f, 6.1f }, 2.1f, scorched);
	keg(b, { -17.6f, -0.1f, 6.3f }, { -9.6f, 0.1f, 6.4f }, 2.1f, black);
	keg(b, { -9.0f, -4.2f, 6.1f }, { -1.0f, -4.4f, 6.0f }, 2.1f, black);
	keg(b, { -8.6f, 0.0f, 6.4f }, { -0.6f, -0.1f, 6.4f }, 2.1f, scorched);
	keg(b, { -16.6f, -2.2f, 9.9f }, { -8.6f, -2.0f, 9.9f }, 2.1f, scorched);
	keg(b, { -7.4f, -2.4f, 9.8f }, { 0.6f, -1.8f, 9.9f }, 2.1f, scorched);
	keg(b, { -13.8f, 7.6f, 2.1f }, { -6.4f, 10.4f, 2.1f }, 2.1f, scorched);
	keg(b, { -5.0f, 8.4f, 2.1f }, { 2.6f, 9.4f, 2.1f }, 2.1f, black);
	keg(b, { -10.4f, 16.0f, 2.1f }, { -4.4f, 19.0f, 2.1f }, 2.1f, scorched);
	b.use(black); // the frame that held them
	for (float y : { 4.4f, 7.4f })
		b.rod({ -16.0f, y, 0.4f + (7.4f - y) * 1.5f }, { 3.4f, y, 0.4f + (7.4f - y) * 1.5f }, 0.25f, 5);
	for (int i = 0; i < 6; ++i)
		b.rod({ -15.0f + 3.4f * static_cast<float>(i), 4.4f, 4.9f }, { -15.0f + 3.4f * static_cast<float>(i), 7.4f, 0.4f }, 0.2f, 5);
}
}

const std::vector<Design> &designsGLA()
{
	static const std::vector<Design> s_designs = {
		bright(2.25f, { "uvlitetank", {}, { "uvlitetank_d" }, { "uvlitetank_d1" }, lightTank }),
		bright(2.00f, { "uvmarauder", {}, { "uvmarauder_d" }, { "uvmarauder_d1" }, heavyTank }),
		bright(2.20f, { "uvquadcann", {}, { "uvquadcann_d" }, { "uvquadcann_d1" }, quadCannon }),
		bright(2.30f, { "uvscudlchr", { "uvscudlchrhd" }, { "uvscudlchr_d" }, { "uvscudlchr_d1" }, missileLauncher }),
		bright(2.35f, { "uvtoxintrk", {}, { "uvtoxintrk_d" }, { "uvtoxintrk_d1" }, toxinTractor }),
		bright(2.25f, { "uvradarvan", {}, { "uvradarvan_d" }, { "uvradarvan_d1" }, radarVan }),
		bright(2.60f, { "uvrockbug", {}, { "uvrockbug_d" }, { "uvrockbug_d1" }, rocketBuggy }),
		bright(2.00f, { "uvrockbug_m", {}, {}, {}, buggyRocket, true, false, 512u }),
		bright(2.45f, { "uvbmbtruk", {}, { "uvbmbtruk_d" }, { "uvbmbtruk_d1" }, bombTruck }),
		bright(2.50f, { "uvbattbus", {}, { "uvbattbus_d" }, { "uvbattbus_d1" }, battleBus }),
		bright(2.30f, { "uvbattbushd", {}, {}, {}, battleBusFine }),
		bright(2.60f, { "uvcombike", { "uvcombike_a1", "uvcombike_a2" }, { "uvcombike_d", "uvcombike_a1d", "uvcombike_a2d" }, { "uvcombike_d1" }, bikeCharge }),
		bright(2.55f, { "uvcombike_f", {}, { "uvcombike_df" }, {}, bikePlain }),
		bright(2.60f, { "uvcombikeg", {}, { "uvcombikeg_d" }, {}, bikeGuns }),
		bright(2.60f, { "uvcombiketn", { "uvcombiketn_a1", "uvcombiketn_a2" }, { "uvcombiketn_d", "uvcombiketn_a1d", "uvcombiketn_a2d" }, {}, bikeTube }),
		bright(2.10f, { "uvtechjeep", {}, { "uvtechjeep_d" }, { "uvtechjeep_d1" }, offRoader }),
		bright(2.00f, { "uvtechtrck", {}, { "uvtechtrck_d" }, { "uvtechtrck_d1" }, pickup }),
		bright(2.05f, { "uvtechvan", {}, { "uvtechvan_d" }, { "uvtechvan_d1" }, cutVan }),
		bright(2.40f, { "uvcargopln", {}, { "uvcargopln_d" }, { "uvcargopln_d1" }, cargoPlane, true }),
		bright(2.28f, { "uvcargopln_a2", {}, {}, {}, bellyDoors, true, false, 1024u }),
		bright(2.65f, { "cvtoxspplytk_d1", {}, {}, {}, burntLorry }),
	};
	return s_designs;
}

}
}
}
