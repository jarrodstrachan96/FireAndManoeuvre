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

// FILE: FamModelsTownsIndustry.cpp /////////////////////////////////////////////////
// Fire & Manoeuvre: works, plants and what the Soviets left; see FamModel.h.
/////////////////////////////////////////////////////////////////////////////////

// GeneralsX @feature Jarrod Strachan 24/12/2026 New models: works, plants and what the Soviets left.
#include "FamModelKitTowns.h"

namespace GeneralsX
{
namespace Graphics
{
namespace FamModel
{
namespace
{
const Tint kGrimy = { 0.47f, 0.45f, 0.405f, 0.9f, 0.0f, Concrete }, kStained = { 0.60f, 0.575f, 0.52f, 0.9f, 0.0f, Plaster }, kRoofDirt = { 0.40f, 0.39f, 0.36f, 0.95f, 0.0f, Concrete }, kMossRoof = { 0.285f, 0.26f, 0.21f, 0.95f, 0.0f, Concrete },
	kBlueDoor = { 0.165f, 0.22f, 0.29f, 0.6f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.35f }, kRustBrown = { 0.33f, 0.20f, 0.135f, 0.8f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f }, kCrateGreen = { 0.255f, 0.275f, 0.175f, 0.85f, 0.0f, Wood }, kCrateWood = { 0.48f, 0.36f, 0.20f, 0.85f, 0.0f, Wood },
	kHandrail = { 0.23f, 0.24f, 0.235f, 0.55f, 0.4f, Bare, 0.0f, 0.0f, 0.0f, 0.0f, 0.45f }, kYellowPipe = { 0.66f, 0.49f, 0.09f, 0.5f, 0.0f, Bare, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f }, kGreyPipe = { 0.42f, 0.44f, 0.45f, 0.45f, 0.3f, Bare, 0.0f, 0.0f, 0.0f, 0.0f, 0.35f }, kDarkPipe = { 0.24f, 0.245f, 0.255f, 0.5f, 0.3f, Bare, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f },
	kValveRed = { 0.55f, 0.09f, 0.06f, 0.5f }, kInside = { 0.30f, 0.30f, 0.285f, 0.9f, 0.0f, Wall }, kFloor = { 0.36f, 0.35f, 0.325f, 0.9f, 0.0f, Ground };
const Tint kStackSeam = { 0.30f, 0.30f, 0.28f, 0.85f, 0.0f, Plaster };
const V3 kHallLight = { 0.62f, 0.52f, 0.33f };

// ---- What the works are put together from ----

V3 onRing(float x, float y, float z, float r, float degrees) { return { x + r * std::cos(degrees * 0.0174533f), y + r * std::sin(degrees * 0.0174533f), z }; }
void tube(Builder &b, V3 from, V3 to, float r) { b.turned(from, to, { { 0.0f, r }, { 1.0f, r } }, 4, false); }
// A beam with a square section: w across, d the other way.
void strut(Builder &b, V3 from, V3 to, float w, float d)
{
	const V3 a = unit(to - from), side = std::fabs(a.z) > 0.95f ? kLeft : unit(cross(kUp, a)), over = cross(a, side);
	auto ring = [&](V3 at) { return Ring{ at - side * (w * 0.5f) - over * (d * 0.5f), at + side * (w * 0.5f) - over * (d * 0.5f), at + side * (w * 0.5f) + over * (d * 0.5f), at - side * (w * 0.5f) + over * (d * 0.5f) }; };
	b.block({ ring(from), ring(to) });
}
// A railing along a way of any shape: a rail on top, one half way up, a post about every bay.
void handrail(Builder &b, const Ring &way, float h = 3.4f, Tint iron = kHandrail, float bay = 5.0f, float r = 0.19f)
{
	b.use(iron);
	for (size_t i = 0; i + 1 < way.size(); ++i)
		for (float z : { 0.5f, 1.0f })
			tube(b, way[i] + kUp * (h * z), way[i + 1] + kUp * (h * z), r);
	b.stamps.clear();
	for (size_t i = 0; i + 1 < way.size(); ++i)
	{
		const V3 d = way[i + 1] - way[i];
		const int n = std::max(static_cast<int>(std::lround(std::sqrt(dot(d, d)) / bay)), 1);
		for (int k = 0; k < n + (i + 2 == way.size() ? 1 : 0); ++k)
			b.stamps.push_back({ b.part, b.turnedTo(way[i] - way[0] + d * (static_cast<float>(k) / static_cast<float>(n))) });
	}
	bar(b, way[0], way[0] + kUp * (h * 1.03f), r * 1.15f);
	b.use(iron);
}
// A ladder of thin iron: two rails, a rung every step.
void rungs(Builder &b, V3 foot, V3 top, V3 right, float w)
{
	b.use(kIron);
	for (float k : { -0.5f, 0.5f })
		tube(b, foot + right * (w * k), top + right * (w * k), 0.22f);
	const V3 d = top - foot;
	const int n = std::max(static_cast<int>(std::sqrt(dot(d, d)) / 2.2f), 2);
	const V3 step = d * (1.0f / static_cast<float>(n));
	repeat(b, step, n);
	tube(b, foot + step * 0.5f - right * (w * 0.5f), foot + step * 0.5f + right * (w * 0.5f), 0.17f);
	b.use(kIron);
}
// A ladder up a wall inside a cage of hoops. out: away from the wall.
void cagedLadder(Builder &b, V3 foot, V3 top, V3 out, float w = 2.2f, bool cage = true)
{
	const V3 right = unit(cross(kUp, out));
	rungs(b, foot, top, right, w);
	b.use(kHandrail);
	if (!cage)
		return;
	const float tall = top.z - foot.z;
	const int n = std::max(static_cast<int>(tall / 6.0f), 2);
	auto hoop = [&](int k) { const float a = 3.1415927f * static_cast<float>(k) / 4.0f; return right * (w * 0.72f * std::cos(a)) + out * (w * 1.05f * std::sin(a)); };
	const V3 low = foot + kUp * std::min(tall * 0.15f, 5.0f), step = (top - low) * (1.0f / static_cast<float>(n));
	repeat(b, step, n + 1);
	for (int k = 0; k < 4; ++k)
		tube(b, low + hoop(k), low + hoop(k + 1), 0.16f);
	b.use(kHandrail);
	for (int k : { 1, 3 })
		tube(b, low + hoop(k), top + hoop(k), 0.15f);
}
// A deck of gratings in a frame of iron.
void deck(Builder &b, float x0, float x1, float y0, float y1, float z)
{
	b.grating({ x0, y0, z }, { x1, y0, z }, { x1, y1, z }, { x0, y1, z });
	b.use(kHandrail);
	b.frame(x0, x1, y0, y1, z - 0.55f, 0.4f, 0.65f);
}
// A roof with a ridge along x, or along y: its two slopes, boards under their edges, a cap on the ridge. mid: where across it the ridge runs.
void pitched(Builder &b, float x0, float x1, float y0, float y1, float eaves, float ridge, bool alongX, Tint cover, Tint trim, float mid = 0.5f, float thick = 0.9f)
{
	auto p = [&](float along, float over, float z) { return alongX ? V3{ x0 + (x1 - x0) * along, y0 + (y1 - y0) * over, z } : V3{ x0 + (x1 - x0) * over, y0 + (y1 - y0) * along, z }; };
	auto end = [&](float a) { return Ring{ p(a, 0.0f, eaves), p(a, mid, ridge), p(a, 1.0f, eaves), p(a, 1.0f, eaves + thick), p(a, mid, ridge + thick), p(a, 0.0f, eaves + thick) }; };
	b.tint = trim;
	b.block({ end(0.0f), end(1.0f) });
	b.tint = cover;
	const float in = 0.012f, up = thick + 0.07f;
	for (int side = 0; side < 2; ++side)
	{
		const float e = side ? 1.0f : 0.0f, k = side ? 1.0f - in : in;
		const float z = eaves + (ridge - eaves) * std::fabs(k - e) / std::fabs(mid - e);
		Ring r = { p(in, k, z + up), p(1.0f - in, k, z + up), p(1.0f - in, mid, ridge + up), p(in, mid, ridge + up) };
		if (cross(r[1] - r[0], r[2] - r[0]).z < 0.0f)
			std::reverse(r.begin(), r.end());
		++b.shape;
		b.face(r);
	}
	b.tint = trim;
	const float half = 1.1f / (alongX ? y1 - y0 : x1 - x0), drop = (ridge - eaves) * half / 0.5f;
	auto cap = [&](float a) { return Ring{ p(a, mid - half, ridge + thick - drop), p(a, mid, ridge + thick - 0.1f), p(a, mid + half, ridge + thick - drop), p(a, mid + half, ridge + thick - drop + 0.4f), p(a, mid, ridge + thick + 0.5f), p(a, mid - half, ridge + thick - drop + 0.4f) }; };
	b.block({ cap(-0.003f), cap(1.003f) });
}
// Walls with a gable at both ends; the ridge as above. open: the end towards +x (+y) is left out, a wall with a gate stands there.
void gabled(Builder &b, float x0, float x1, float y0, float y1, float eaves, float ridge, bool alongX, Tint wall, float mid = 0.5f, bool open = false, float z0 = -0.2f)
{
	b.tint = wall;
	auto p = [&](float along, float over, float z) { return alongX ? V3{ x0 + (x1 - x0) * along, y0 + (y1 - y0) * over, z } : V3{ x0 + (x1 - x0) * over, y0 + (y1 - y0) * along, z }; };
	auto end = [&](float a) { return Ring{ p(a, 0.0f, z0), p(a, 1.0f, z0), p(a, 1.0f, eaves), p(a, mid, ridge), p(a, 0.0f, eaves) }; };
	b.block({ end(0.0f), end(1.0f) }, true, !open);
}
// A wall drawn as a shape: how far to the right, how high, counter-clockwise.
void wallShape(Builder &b, const WallSide &s, const Line &shape, float off = 0.0f)
{
	Ring r;
	for (P2 p : shape)
		r.push_back(s.at(p.x, p.y, off));
	++b.shape;
	b.face(r);
}
// A wall with a gate in it, from a0 to a1, h high; peak: where a gable's tip is, if it has one.
void gateWall(Builder &b, const WallSide &s, float z0, float z1, float a0, float a1, float h, P2 peak = { -1.0f, 0.0f })
{
	Line l = { { 0.0f, z0 }, { a0, z0 }, { a0, h }, { a1, h }, { a1, z0 }, { s.width, z0 }, { s.width, z1 } };
	if (peak.x >= 0.0f)
		l.push_back(peak);
	l.push_back({ 0.0f, z1 });
	wallShape(b, s, l);
}
// What one sees through a gate: floor, ceiling, back and sides of the room behind it, and light on them by night.
void inside(Builder &b, const WallSide &s, float a0, float a1, float z0, float z1, float deep, Tint wall = kInside, Tint floor = kFloor, V3 light = kHallLight)
{
	auto quad = [&](V3 p, V3 q, V3 r, V3 t) { ++b.shape; b.face({ p, q, r, t }); };
	auto back = [&](float o) { quad(s.at(a0, z0, -deep + o), s.at(a1, z0, -deep + o), s.at(a1, z1, -deep + o), s.at(a0, z1, -deep + o)); };
	auto ground = [&](float o) { quad(s.at(a0, z0 + o, 0.0f), s.at(a1, z0 + o, 0.0f), s.at(a1, z0 + o, -deep), s.at(a0, z0 + o, -deep)); };
	b.tint = wall;
	back(0.0f);
	quad(s.at(a0, z0, 0.0f), s.at(a0, z0, -deep), s.at(a0, z1, -deep), s.at(a0, z1, 0.0f));
	quad(s.at(a1, z0, -deep), s.at(a1, z0, 0.0f), s.at(a1, z1, 0.0f), s.at(a1, z1, -deep));
	quad(s.at(a0, z1, -deep), s.at(a1, z1, -deep), s.at(a1, z1, 0.0f), s.at(a0, z1, 0.0f));
	b.tint = floor;
	ground(0.0f);
	shining(b, light, [&] { back(0.1f); });
	shining(b, light * 0.8f, [&] { ground(0.1f); });
}
// Drums standing at these places.
void drumsAt(Builder &b, const std::vector<V3> &at, Tint paint, float r = 1.6f, float h = 5.0f)
{
	b.stamps.clear();
	for (V3 p : at)
		b.stamps.push_back({ b.part, b.turnedTo(p - at[0]) });
	b.tint = paint;
	b.turned(at[0], at[0] + kUp * h, { { 0.0f, r }, { 0.31f, r }, { 0.345f, r * 1.06f }, { 0.38f, r }, { 0.63f, r }, { 0.665f, r * 1.06f }, { 0.70f, r }, { 1.0f, r * 1.02f }, { 1.0f, r * 0.9f }, { 0.97f, r * 0.88f } }, 9);
	b.use(paint);
}
const Tint kDrumBlue = { 0.14f, 0.23f, 0.33f, 0.5f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.45f }, kDrumRed = { 0.42f, 0.11f, 0.07f, 0.5f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.45f }, kDrumBrown = { 0.30f, 0.21f, 0.15f, 0.7f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.6f };
// A pallet with crates on it, or sacks.
void pallet(Builder &b, V3 at, float turn, bool sacks = false)
{
	b.aim(at, 0.0f, turn);
	b.use(kCrateWood);
	b.box(-4.0f, 4.0f, -3.4f, 3.4f, 0.5f, 0.9f);
	repeat(b, { 0.0f, 2.9f, 0.0f }, 3);
	b.box(-4.0f, 4.0f, -3.3f, -2.6f, 0.0f, 0.55f);
	b.use(sacks ? kSackcloth : kCrateGreen);
	for (int i = 0; i < 4; ++i)
	{
		const float x = (i & 1) ? 0.1f : -3.8f, y = (i & 2) ? 0.1f : -3.2f, h = i == 2 ? 6.4f : i == 1 ? 3.4f : 4.4f;
		b.box(x, x + 3.6f, y, y + 3.0f, 0.9f, 0.9f + h * (sacks ? 0.75f : 1.0f), sacks ? 0.7f : 0.12f);
	}
	b.level();
}
// A small aircraft on its three wheels, wings on top. at: under its middle.
void lightPlane(Builder &b, V3 at, float turn, float size, Tint skin, Tint stripe_)
{
	b.aim(at, 0.0f, turn);
	const float k = size;
	auto rib = [&](float x, float z, float w, float h) { return Builder::oval(x * k, 0.0f, z * k, w * k, h * k, h * k, 2.6f, 10); };
	b.use(skin);
	b.skin({ rib(7.4f, 4.4f, 0.5f, 0.6f), rib(7.0f, 4.4f, 1.1f, 1.1f), rib(3.8f, 4.6f, 1.45f, 1.5f), rib(2.6f, 5.0f, 1.5f, 2.0f), rib(-1.0f, 5.0f, 1.45f, 1.95f), rib(-3.0f, 4.8f, 1.1f, 1.4f), rib(-10.0f, 5.1f, 0.3f, 0.6f) });
	b.foil({ 2.6f * k, 0.0f, 7.0f * k }, { -1.0f * k, 0.0f, 7.0f * k }, { 2.2f * k, 13.0f * k, 7.5f * k }, { -0.5f * k, 13.0f * k, 7.5f * k }, kUp, 0.55f * k, 0.3f * k);
	b.foil({ 2.2f * k, -13.0f * k, 7.5f * k }, { -0.5f * k, -13.0f * k, 7.5f * k }, { 2.6f * k, 0.0f, 7.0f * k }, { -1.0f * k, 0.0f, 7.0f * k }, kUp, 0.3f * k, 0.55f * k);
	b.plate({ { -10.4f * k, -4.2f * k }, { -8.0f * k, -3.6f * k }, { -7.4f * k, 0.0f }, { -8.0f * k, 3.6f * k }, { -10.4f * k, 4.2f * k } }, 5.2f * k, 5.5f * k);
	b.tint = stripe_;
	b.slab({ { -10.6f * k, 5.4f * k }, { -7.6f * k, 5.4f * k }, { -9.6f * k, 9.4f * k }, { -11.2f * k, 9.4f * k } }, -0.16f * k, 0.16f * k);
	b.tint = kGlass;
	b.beam({ { -1.2f * k, 5.6f * k }, { 1.2f * k, 5.6f * k }, { 1.0f * k, 6.75f * k }, { -1.0f * k, 6.75f * k } }, 1.4f * k, 3.7f * k);
	b.box(-1.0f * k, 1.4f * k, -1.55f * k, 1.55f * k, 5.6f * k, 6.6f * k);
	b.tint = kBlack;
	b.turned({ 7.3f * k, 0.0f, 4.4f * k }, { 8.4f * k, 0.0f, 4.4f * k }, { { 0.0f, 0.6f * k }, { 1.0f, 0.1f * k } }, 8);
	b.box(7.6f * k, 7.9f * k, -0.3f * k, 0.3f * k, 1.2f * k, 7.6f * k);
	b.use(skin, true);
	b.tint = kIron;
	bar(b, { 0.6f * k, 1.2f * k, 3.4f * k }, { 0.4f * k, 3.4f * k, 1.0f * k }, 0.22f * k);
	bar(b, { 1.0f * k, 1.4f * k, 4.0f * k }, { 1.0f * k, 7.0f * k, 7.1f * k }, 0.16f * k);
	b.tint = kRubber;
	b.turned({ 0.4f * k, 3.2f * k, 1.0f * k }, { 0.4f * k, 3.9f * k, 1.0f * k }, { { 0.0f, 1.0f * k }, { 1.0f, 1.0f * k } }, 10);
	b.use(kRubber);
	b.turned({ 5.6f * k, -0.3f * k, 1.0f * k }, { 5.6f * k, 0.3f * k, 1.0f * k }, { { 0.0f, 1.0f * k }, { 1.0f, 1.0f * k } }, 10);
	b.tint = kIron;
	bar(b, { 5.6f * k, 0.0f, 1.0f * k }, { 5.4f * k, 0.0f, 3.6f * k }, 0.2f * k);
	b.use(skin);
	b.level();
}
// A light that the game blinks, or does not: only the lens, and the socket it sits in on the body. lens: a name of ours.
void signalLight(Builder &b, const char *joint, const char *lens, V3 at, V3 out, float r, V3 color)
{
	const Aside aside(b);
	b.on("BODY");
	b.tint = kGunmetal;
	b.turned(at - out * (r * 0.3f), at + out * (r * 0.4f), { { 0.0f, r * 1.4f }, { 0.7f, r * 1.3f }, { 1.0f, r * 1.05f } }, 10);
	b.tint = { color.x * 0.7f, color.y * 0.7f, color.z * 0.7f, 0.2f };
	b.turned(at + out * (r * 0.3f), at + out * (r * 1.1f), { { 0.0f, r }, { 0.6f, r * 0.8f }, { 1.0f, 0.0f } }, 10, false);
	b.on(lens, joint, joint, Light);
	b.tint = { color.x, color.y, color.z, 0.9f, 0.0f, Glow };
	b.turned(at + out * (r * 0.35f), at + out * (r * 1.25f), { { 0.0f, r * 1.1f }, { 0.6f, r * 0.9f }, { 1.0f, 0.0f } }, 10, false);
}
// Streaks of rust or dirt that have run down a wall from these spots.
void runs(Builder &b, const WallSide &s, const Spots &at, float w, float h, Tint paint = { 0.44f, 0.24f, 0.12f, 0.9f, 0.0f, Marking, 0.55f, 0.50f, 0.42f })
{
	put(b, s, at);
	b.tint = paint;
	const V3 o = s.at(at[0].x, at[0].y, 0.07f);
	Ring r;
	for (P2 p : { P2{ -0.5f, 0.0f }, P2{ -0.38f, -0.55f }, P2{ -0.22f, -0.4f }, P2{ -0.05f, -1.0f }, P2{ 0.12f, -0.5f }, P2{ 0.3f, -0.72f }, P2{ 0.5f, 0.0f } })
		r.push_back(o + s.right * (p.x * w) + kUp * (p.y * h));
	++b.shape;
	b.face(r);
	b.use(paint);
}
// Something scrawled on a wall in the towns' invented signs.
void scrawl(Builder &b, const WallSide &s, float a, float z, float size, const char *text, Tint paint)
{
	b.tint = paint;
	for (int i = 0; text[i] != '\0'; ++i)
	{
		const float t = 0.22f * std::sin(1.9f * static_cast<float>(i) + a);
		glyph(b, s.at(a + size * 0.82f * static_cast<float>(i), z + size * 0.18f * std::sin(2.7f * static_cast<float>(i)), 0.06f), unit(s.right + kUp * t), unit(kUp - s.right * t), size, text[i]);
	}
}

// ---- Airports ----

const Tint kPaleFrame = { 0.52f, 0.60f, 0.645f, 0.5f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.2f }, kTinRoof = { 0.50f, 0.505f, 0.485f, 0.55f, 0.2f, Wall }, kPaleClad = { 0.595f, 0.59f, 0.57f, 0.75f, 0.0f, Wall }, kAirfieldGrey = { 0.33f, 0.36f, 0.35f, 0.8f, 0.0f, Deck };

// A small civil airfield: a hall, the counters, the garage with the tower on it.
void airport(Builder &b)
{
	begin(b);
	b.gives(40.0f, 70.0f, 24.0f);
	b.gives(-32.0f, 0.0f, 20.0f);
	b.gives(30.0f, -60.0f, 16.0f);
	const Tint wall = { 0.555f, 0.53f, 0.49f, 0.9f, 0.0f, Plaster, 0.45f, 0.40f, 0.35f, 2.4f }, pale = { 0.60f, 0.595f, 0.58f, 0.9f, 0.0f, Plaster }, edge = { 0.17f, 0.16f, 0.145f, 0.8f, 0.0f, Smooth };
	struct Block { float x0, x1, y0, y1, z; Tint wall, roof; };
	const Block hall = { -41.4f, 41.4f, 28.2f, 92.6f, 30.6f, wall, kMossRoof }, desks = { -33.0f, 35.2f, -40.0f, 28.4f, 17.4f, pale, kRoofDirt }, garage = { -32.6f, 34.8f, -94.0f, -39.8f, 14.6f, pale, kRoofDirt };
	for (const Block &k : { hall, desks, garage })
	{
		const float o = k.z > 30.0f ? 2.0f : 1.0f;
		b.tint = kGrimy;
		b.loft({ rectAt(k.x0 - 0.5f, k.x1 + 0.5f, k.y0 - 0.5f, k.y1 + 0.5f, -0.3f), rectAt(k.x0 - 0.5f, k.x1 + 0.5f, k.y0 - 0.5f, k.y1 + 0.5f, 2.0f), rectAt(k.x0, k.x1, k.y0, k.y1, 2.3f) }, false, false);
		b.tint = edge;
		b.loft({ rectAt(k.x0, k.x1, k.y0, k.y1, k.z - 1.6f), rectAt(k.x0 - o, k.x1 + o, k.y0 - o, k.y1 + o, k.z - 1.4f), rectAt(k.x0 - o, k.x1 + o, k.y0 - o, k.y1 + o, k.z + 0.3f), rectAt(k.x0 - o + 0.9f, k.x1 + o - 0.9f, k.y0 - o + 0.9f, k.y1 + o - 0.9f, k.z + 0.3f), rectAt(k.x0 - o + 0.9f, k.x1 + o - 0.9f, k.y0 - o + 0.9f, k.y1 + o - 0.9f, k.z - 0.2f) }, false, false);
		b.tint = k.roof;
		stripe(b, k.x0 - o + 0.8f, k.x1 + o - 0.8f, k.y0 - o + 0.8f, k.y1 + o - 0.8f, k.z - 0.1f);
	}
	auto side = [](const Block &k, Facing f) { return sideOf(f, k.x0, k.x1, k.y0, k.y1); };
	b.tint = wall;
	b.loft({ rectAt(hall.x0, hall.x1, hall.y0, hall.y1, -0.2f), rectAt(hall.x0, hall.x1, hall.y0, hall.y1, 29.4f) }, false, false);
	b.tint = pale;
	b.loft({ rectAt(desks.x0, desks.x1, desks.y0, desks.y1, -0.2f), rectAt(desks.x0, desks.x1, desks.y0, desks.y1, 16.2f) }, false, false);
	const WallSide gFront = side(garage, Front), gBack = side(garage, Back), gRight = side(garage, Right), dFront = side(desks, Front), dBack = side(desks, Back), hFront = side(hall, Front), hBack = side(hall, Back), hLeft = side(hall, Left), hRight = side(hall, Right);
	wallShape(b, gRight, { { 0.0f, -0.2f }, { gRight.width, -0.2f }, { gRight.width, 13.4f }, { 0.0f, 13.4f } });
	gateWall(b, gFront, -0.2f, 13.4f, 36.0f, 48.0f, 9.4f);
	gateWall(b, gBack, -0.2f, 13.4f, 8.0f, 32.0f, 9.8f);
	inside(b, gFront, 36.0f, 48.0f, 0.1f, 9.4f, 16.0f);
	inside(b, gBack, 8.0f, 32.0f, 0.1f, 9.8f, 24.0f);
	pallet(b, { -20.0f, -52.0f, 0.2f }, 14.0f);
	pallet(b, { -18.0f, -66.0f, 0.2f }, -8.0f, true);
	drumsAt(b, { { 24.0f, -46.0f, 0.2f }, { 23.4f, -49.6f, 0.2f }, { 20.4f, -47.4f, 0.2f } }, kDrumBlue);
	b.use(kHazard);
	for (const WallSide &s : { gBack })
		b.plaque(s.at(20.0f, 10.4f), s.right, kUp, 25.4f, 1.2f, 0.4f);

	// The hall: windows high up along the front and the back, ventilators in the gables, what someone sprayed on it.
	Spots high;
	for (int i = 0; i < 8; ++i)
		high.push_back({ 6.6f + 7.3f * static_cast<float>(i), 24.2f });
	for (const WallSide &s : { hFront, hBack })
	{
		glaze(b, s, high, { 5.6f, 3.4f, 0, 0, kStained, kPane, 0.5f }, 0xb6u, 0x12u);
		runs(b, s, { { 13.9f, 21.6f }, { 42.8f, 21.6f } }, 4.6f, 9.0f, { 0.30f, 0.27f, 0.22f, 0.9f, 0.0f, Marking, 0.52f, 0.49f, 0.44f });
		b.tint = kTrim;
		b.louvre(s.at(30.0f, 12.0f), s.right, kUp, 4.6f, 4.0f, 4, 0.4f);
		board(b, s.at(40.0f, 13.6f), s.right, kUp, { 4.2f, 3.4f, { 0.72f, 0.70f, 0.66f }, { 0.42f, 0.11f, 0.08f }, { 0.50f, 0.08f, 0.06f }, "TX", Dead, 0.25f });
	}
	for (const WallSide &s : { hLeft, hRight })
		for (float a : { 11.5f, 71.0f })
		{
			b.tint = kGrimy;
			b.plaque(s.at(a, 22.6f), s.right, kUp, 9.8f, 7.6f, 0.3f);
			b.tint = kBore;
			b.plaque(s.at(a, 22.6f, 0.3f), s.right, kUp, 8.8f, 6.6f, 0.03f);
			b.tint = kTrim;
			repeat(b, s.right * 1.72f, 5);
			b.plaque(s.at(a - 3.44f, 22.6f, 0.3f), s.right, kUp, 0.75f, 6.6f, 0.4f);
			b.use(kTrim);
		}
	scrawl(b, hLeft, 32.0f, 14.6f, 8.0f, "ZOWX", { 0.16f, 0.36f, 0.50f, 0.9f, 0.0f, Marking, 0.36f, 0.45f, 0.50f });
	scrawl(b, hLeft, 37.0f, 7.6f, 6.6f, "XTB", { 0.30f, 0.22f, 0.44f, 0.9f, 0.0f, Marking, 0.42f, 0.38f, 0.46f });
	scrawl(b, hLeft, 52.0f, 18.6f, 3.6f, "FZO", { 0.42f, 0.13f, 0.14f, 0.9f, 0.0f, Marking, 0.50f, 0.36f, 0.33f });

	// Counters and garage: strips of windows in white frames, blue doors under porches, lamps, boards.
	const Tint blue = { 0.17f, 0.33f, 0.44f, 0.6f, 0.0f, Smooth };
	auto strip = [&](const WallSide &s, float a, float z, int n) {
		Spots at;
		for (int i = 0; i < n; ++i)
			at.push_back({ a + 3.5f * static_cast<float>(i), z });
		b.tint = kWhiteTin;
		b.plaque(s.at(a + 1.75f * static_cast<float>(n - 1), z), s.right, kUp, 3.5f * static_cast<float>(n) + 1.4f, 6.0f, 0.35f);
		WallSide face = s;
		face.from = s.at(0.0f, 0.0f, 0.3f);
		glaze(b, face, at, { 2.5f, 4.2f, 0, 1, kWhiteTin, kPane, 0.0f }, 0x5bu, 0x24u);
	};
	strip(dFront, 34.0f, 9.0f, 7);
	strip(dFront, 7.0f, 9.0f, 3);
	strip(dBack, 8.0f, 9.0f, 7);
	strip(dBack, 40.0f, 9.0f, 3);
	strip(gFront, 6.0f, 8.4f, 7);
	strip(gRight, 26.0f, 8.4f, 8);
	strip(gRight, 14.0f, 8.4f, 3);
	auto porch = [&](const WallSide &s, float a) {
		door(b, s.at(a, 0.0f), s.right, 4.2f, 8.4f, blue);
		b.tint = kGrimy;
		b.plaque(s.at(a, 10.8f), s.right, kUp, 8.0f, 0.9f, 4.2f);
		for (float o : { -3.6f, 3.6f })
			b.plaque(s.at(a + o, 5.3f), s.right, kUp, 0.7f, 10.8f, 3.6f);
	};
	porch(dFront, 25.0f);
	porch(dBack, 60.0f);
	door(b, gRight.at(6.0f, 0.0f), gRight.right, 4.2f, 8.4f, blue);
	board(b, gFront.at(30.4f, 7.4f), gFront.right, kUp, { 5.4f, 3.2f, { 0.62f, 0.60f, 0.55f }, kIron, { 0.50f, 0.08f, 0.06f }, "WXB", Lantern, 0.3f });
	for (const WallSide &s : { dFront, dBack, gRight })
		aircons(b, s, { { s.width - 4.6f, 12.6f } });

	// On the roofs.
	auto block = [&](float x, float y, float z, float w, float d, float h) {
		b.tint = kRustBrown;
		b.box(x - w, x + w, y - d, y + d, z, z + h, 0.3f);
		b.box(x - w * 0.8f, x + w * 0.8f, y + d, y + d * 2.0f, z, z + h * 0.62f, 0.3f);
		b.tint = kGrille;
		b.louvre({ x + w, y, z + h * 0.5f }, kOnFront, kUp, d * 1.5f, h * 0.6f, 4, 0.2f);
		b.tint = kIron;
		b.louvre({ x, y, z + h }, kFore, kLeft, w * 1.3f, d * 1.4f, 4, 0.2f);
	};
	block(16.0f, 32.2f, 30.4f, 5.4f, 3.0f, 5.4f);
	block(-22.0f, -10.4f, 17.2f, 3.2f, 4.4f, 5.0f);
	fans(b, { 4.0f, 41.6f, 30.4f }, kAft, 2, 7.0f, 3.2f, kCream);
	fans(b, { -10.0f, 41.6f, 30.4f }, kAft, 2, 7.0f, 3.2f, kCream);
	fans(b, { 13.0f, 11.0f, 17.2f }, kAft, 1, 9.0f, 3.4f);
	duct(b, { 9.0f, 20.0f, 17.2f }, { 9.0f, 14.0f, 17.2f }, 5.0f, 2.6f, kFanCase);
	fans(b, { 25.0f, -46.0f, 14.4f }, kRight, 2, 6.4f, 3.0f);
	rooflight(b, -16.4f, -61.0f, 14.4f, 5.4f, 3.4f, 1.6f);
	rooflight(b, -16.4f, -65.4f, 14.4f, 5.4f, 3.4f, 1.6f);
	vent(b, -15.0f, 12.4f, 17.2f, 6.6f, 5.4f);
	vent(b, -15.6f, -86.6f, 14.4f, 6.0f, 5.2f);
	b.tint = kGreyCase;
	for (float x : { -9.0f, -15.6f })
		b.turned({ x, -50.6f, 14.4f }, { x, -50.6f, 17.6f }, { { 0.0f, 2.2f }, { 0.7f, 2.2f }, { 0.72f, 2.8f }, { 1.0f, 1.0f } }, 12);
	b.tint = kGrimy; // the raised part of the counters' roof
	b.frame(-9.4f, 34.6f, -4.6f, 27.0f, 17.2f, 0.7f, 1.0f);

	// The tower: a frame of pale blue iron with glass, a dark collar, the cab leaning out under its slab.
	const float tx0 = -7.6f, tx1 = 26.0f, ty0 = -96.4f, ty1 = -68.4f;
	b.tint = kGrimy;
	b.loft({ rectAt(tx0 - 0.4f, tx1 + 0.4f, ty0 - 0.4f, ty1 + 0.4f, 0.0f), rectAt(tx0 - 0.4f, tx1 + 0.4f, ty0 - 0.4f, ty1 + 0.4f, 22.6f), rectAt(tx0, tx1, ty0, ty1, 23.0f) }, false, false);
	b.tint = kPaleFrame;
	b.loft({ rectAt(tx0, tx1, ty0, ty1, 22.8f), rectAt(tx0, tx1, ty0, ty1, 48.6f) }, false, false);
	b.tint = kGrimy;
	b.loft({ rectAt(tx0, tx1, ty0, ty1, 48.0f), rectAt(tx0 - 0.6f, tx1 + 0.6f, ty0 - 0.6f, ty1 + 0.6f, 48.2f), rectAt(tx0 - 0.6f, tx1 + 0.6f, ty0 - 0.6f, ty1 + 0.6f, 49.6f) }, false, false);
	b.tint = kRoofDirt;
	stripe(b, tx0 - 0.5f, tx1 + 0.5f, ty0 - 0.5f, ty1 + 0.5f, 49.6f);
	for (int i = 0; i < 4; ++i)
	{
		const WallSide s = sideOf(static_cast<Facing>(i), tx0, tx1, ty0, ty1);
		const int n = 4;
		const float step = s.width / static_cast<float>(n);
		std::vector<float> across;
		for (int k = 0; k < n; ++k)
			across.push_back(step * (static_cast<float>(k) + 0.5f));
		const Spots all = grid(across, { 26.8f, 35.4f, 43.8f });
		glaze(b, s, all, { step - 1.7f, 6.6f, 0, 1, kPaleFrame, { 0.21f, 0.27f, 0.30f, 0.08f }, 0.0f }, 0x5a7u >> i, 0x384u, { 0.58f, 0.57f, 0.53f, 0.9f });
		b.tint = kPaleFrame;
		repeat(b, s.right * step, n + 1);
		b.plaque(s.at(0.0f, 35.6f), s.right, kUp, 1.2f, 25.6f, 0.75f);
		b.use(kPaleFrame);
	}
	const float cx = 13.6f, cy = -84.6f;
	auto cab = [&](float half, float z) { return rectAt(cx - half, cx + half, cy - half, cy + half, z); };
	b.tint = kGrimy;
	b.loft({ cab(9.4f, 49.4f), cab(9.4f, 52.4f), cab(9.9f, 52.6f), cab(9.9f, 53.2f) }, false, false);
	b.tint = { 0.10f, 0.125f, 0.15f, 0.08f };
	b.loft({ cab(9.6f, 53.0f), cab(11.2f, 58.4f) }, false, false);
	shining(b, { 0.62f, 0.90f, 0.72f }, [&] { b.loft({ cab(9.75f, 53.4f), cab(11.2f, 58.0f) }, false, false); });
	b.tint = kGrimy;
	b.loft({ cab(11.2f, 58.2f), cab(12.2f, 58.4f), cab(12.4f, 61.0f), cab(11.4f, 61.0f), cab(11.4f, 60.4f) }, false, false);
	b.tint = kRoofDirt;
	stripe(b, cx - 11.5f, cx + 11.5f, cy - 11.5f, cy + 11.5f, 60.5f);
	b.tint = kScaffold; // posts of the leaning glass
	for (int side_ = 0; side_ < 4; ++side_)
		for (int k = 0; k < 4; ++k)
		{
			const float t = static_cast<float>(k) / 4.0f * 2.0f - 1.0f;
			auto on = [&](float h, float z) { const P2 q = side_ == 0 ? P2{ h, h * t } : side_ == 1 ? P2{ -h * t, h } : side_ == 2 ? P2{ -h, -h * t } : P2{ h * t, -h }; return V3{ cx + q.x, cy + q.y, z }; };
			bar(b, on(9.8f, 53.0f), on(11.3f, 58.4f), 0.28f);
		}
	b.tint = { 0.78f, 0.76f, 0.70f, 0.5f }; // a clock, a warning
	for (V3 r : { kOnFront, kOnBack })
	{
		const V3 out = unit(cross(r, kUp)), o = V3{ cx, cy, 51.0f } + out * 9.4f;
		b.tint = { 0.78f, 0.76f, 0.70f, 0.5f };
		b.turned(o - out * 0.1f, o + out * 0.35f, { { 0.0f, 1.5f }, { 1.0f, 1.5f } }, 12);
		b.tint = kBlack;
		bar(b, o + out * 0.4f, o + out * 0.4f + kUp * 1.2f, 0.12f);
		bar(b, o + out * 0.4f, o + out * 0.4f + unit(r) * 0.8f, 0.12f);
	}
	b.tint = kHazard;
	for (V3 r : { kOnLeft, kFore })
		b.plaque(V3{ cx, cy, 51.0f } + unit(cross(r, kUp)) * 9.4f, r, kUp, { { -1.4f, -1.1f }, { 1.4f, -1.1f }, { 0.0f, 1.3f } }, 0.2f);
	b.tint = kCream;
	b.box(cx - 3.0f, cx + 3.0f, cy - 3.6f, cy + 3.6f, 60.4f, 62.4f, 0.4f);
	b.tint = kGrille;
	b.louvre({ cx, cy, 62.4f }, kFore, kLeft, 4.4f, 5.4f, 4, 0.2f);
	handrail(b, { { tx1, cy + 11.6f, 49.6f }, { tx1, ty1, 49.6f }, { tx0, ty1, 49.6f }, { tx0, ty0, 49.6f }, { cx - 11.0f, ty0, 49.6f } }, 2.8f);
	aerial(b, { -3.4f, -72.0f, 49.6f }, 9.0f);
	cagedLadder(b, { tx0 - 1.0f, -82.0f, 14.6f }, { tx0 - 1.0f, -82.0f, 52.0f }, kAft);

	teamBand(b, rect(hall.x0 - 2.0f, hall.x1 + 2.0f, hall.y0, hall.y1 + 2.0f), 28.6f, 2.2f);
	teamBand(b, { { cx - 12.3f, cy - 12.3f }, { cx + 12.3f, cy - 12.3f }, { cx + 12.3f, cy + 12.3f }, { cx - 12.3f, cy + 12.3f } }, 58.8f, 2.0f, 0.8f);
	teamBand(b, rect(garage.x0 - 1.0f, garage.x1 + 1.0f, garage.y0 - 1.0f, desks.y0), 12.8f, 1.9f, 1.0f);
	sandbags(b, { 37.0f, 44.0f, 30.5f }, { 37.0f, 76.0f, 30.5f }, 4);
	sandbags(b, { -36.0f, 44.0f, 30.5f }, { -36.0f, 76.0f, 30.5f }, 4);
	sandbags(b, { 30.0f, -2.0f, 17.2f }, { 30.0f, 25.0f, 17.2f }, 4);
	sandbags(b, { -29.0f, -2.0f, 17.2f }, { -29.0f, 24.0f, 17.2f }, 4);
	sandbags(b, { 0.0f, 89.0f, 30.5f }, { 30.0f, 89.0f, 30.5f }, 4);
	coils(b, { { 44.6f, 31.0f, 0.2f }, { 44.6f, 90.0f, 0.2f } });
	coils(b, { { 38.0f, 96.0f, 0.2f }, { -38.0f, 96.0f, 0.2f } });
	coils(b, { { 39.0f, -94.0f, 0.2f }, { 39.0f, -66.0f, 0.2f } });
	coils(b, { { 33.0f, -98.6f, 0.2f }, { -14.0f, -98.6f, 0.2f } });
	flagOfTheirs(b, { 0.0f, 63.5f, 32.2f });
}

// The large airport hall of iron: two pairs of wings under roofs that swing up, blue gates between them, a tower like a bud.
void ironAirport(Builder &b)
{
	begin(b);
	b.gives(40.0f, 72.0f, 17.0f);
	b.gives(-40.0f, -46.0f, 17.0f);
	const float y0 = -79.8f, y1 = 97.4f, half = 28.4f, wing = 42.6f, low = 25.4f, top = 33.0f;
	const Tint girder = { 0.52f, 0.515f, 0.49f, 0.7f, 0.0f, Smooth };
	b.tint = kPaleClad;
	for (int i = 0; i < 4; ++i) // (its walls are only seen where no wing stands before them)
	{
		const bool end = i & 1;
		const WallSide s = sideOf(static_cast<Facing>(i), -half, half, end ? y0 : -21.0f, end ? y1 : 38.4f);
		wallShape(b, s, { { 0.0f, -0.3f }, { s.width, -0.3f }, { s.width, low }, { 0.0f, low } });
	}
	struct Span { float a, c; };
	const Span spans[2] = { { 38.0f, 97.4f }, { -79.8f, -20.6f } };
	auto roofAt = [&](float t) { return P2{ half - 1.0f + 20.0f * t, low - 0.4f + 5.2f * t * t + 0.8f * t }; }; // across x: swings up
	for (int side = 0; side < 2; ++side)
	{
		const float s = side ? -1.0f : 1.0f;
		for (const Span &w : spans)
		{
			const float xa = std::min(s * (half - 1.0f), s * wing), xb = std::max(s * (half - 1.0f), s * wing);
			b.tint = kPaleClad;
			b.loft({ rectAt(xa, xb, w.a, w.c, -0.3f), rectAt(xa, xb, w.a, w.c, 25.0f) }, false, false);
			for (float y : { w.a, w.c }) // the wall under the swing of the roof
			{
				Ring r;
				for (int i = 0; i <= 4; ++i)
				{
					const P2 p = roofAt(0.78f * static_cast<float>(i) / 4.0f);
					r.push_back({ s * p.x, y, p.y });
				}
				r.push_back({ s * wing, y, 24.6f });
				r.push_back({ s * (half - 1.0f), y, 24.6f });
				if ((cross(r[0] - r[5], r[4] - r[5]).y < 0.0f) != (y == w.a))
					std::reverse(r.begin(), r.end());
				++b.shape;
				b.face(r);
			}
			wallShape(b, side ? sideOf(Back, -wing, 0.0f, w.a, w.c) : sideOf(Front, 0.0f, wing, w.a, w.c), { { 0.0f, 24.6f }, { w.c - w.a, 24.6f }, { w.c - w.a, 28.7f }, { 0.0f, 28.7f } });
			b.tint = kTinRoof;
			std::vector<Ring> over;
			for (float y : { w.a - 0.9f, w.c + 0.9f })
			{
				Ring r;
				for (int i = 0; i <= 3; ++i)
					r.push_back({ s * roofAt(static_cast<float>(i) / 3.0f).x, y, roofAt(static_cast<float>(i) / 3.0f).y + 0.9f });
				r.push_back({ s * roofAt(1.0f).x, y, roofAt(1.0f).y });
				r.push_back({ s * roofAt(0.5f).x, y, roofAt(0.5f).y });
				over.push_back(r);
			}
			b.block(over);
			// Its walls: posts, rails, two rows of windows.
			const WallSide out = side ? sideOf(Back, -wing, 0.0f, w.a, w.c) : sideOf(Front, 0.0f, wing, w.a, w.c);
			b.tint = girder;
			repeat(b, out.right * ((out.width - 1.6f) / 3.0f), 4);
			b.plaque(out.at(0.8f, 12.2f), out.right, kUp, 1.6f, 23.0f, 0.7f);
			b.use(girder);
			for (float z : { 12.4f, 24.0f })
				b.plaque(out.at(out.width * 0.5f, z), out.right, kUp, out.width + 0.6f, 1.3f, 0.55f);
			Spots at;
			for (float z : { 8.0f, 19.4f })
				for (int bay = 0; bay < 3; ++bay)
					if (bay != 1 || z > 10.0f)
						at.push_back({ out.width * (static_cast<float>(bay) + 0.5f) / 3.0f, z });
			glaze(b, out, at, { 14.4f, 4.4f, 2, 0, girder, { 0.20f, 0.29f, 0.33f, 0.09f }, 0.0f }, side ? 0x16u : 0x1bu);
			shutter(b, out.at(out.width * 0.5f, 0.2f, 0.1f), out.right, 13.0f, 10.4f, kGreyCase);
			for (float y : { w.a, w.c }) // the narrow ends
			{
				const WallSide end = y == w.c ? WallSide{ { std::max(s * half, s * wing), y, 0.0f }, kOnLeft, wing - half } : WallSide{ { std::min(s * half, s * wing), y, 0.0f }, kFore, wing - half };
				glaze(b, end, { { 7.1f, 8.0f }, { 7.1f, 19.4f } }, { 10.4f, 4.4f, 1, 0, girder, { 0.20f, 0.29f, 0.33f, 0.09f }, 0.0f }, y > 0.0f ? 1u : 2u);
				b.tint = girder;
				b.plaque(end.at(7.1f, 12.4f), end.right, kUp, 14.2f, 1.3f, 0.5f);
			}
		}
		// The gate between them: four leaves, one pushed aside, the sign with its two lights.
		const WallSide gate = side ? sideOf(Back, -half, half, -20.6f, 38.0f) : sideOf(Front, -half, half, -20.6f, 38.0f);
		b.tint = kBore;
		sheet(b, gate.at(29.3f, 10.8f, 0.1f), gate.right, kUp, 57.0f, 21.4f);
		for (int i = 0; i < 4; ++i)
		{
			const V3 c = gate.at(7.4f + 14.6f * static_cast<float>(i), 10.6f, i & 1 ? 0.8f : 0.15f);
			b.tint = kBlueDoor;
			b.plaque(c, gate.right, kUp, 14.4f, 21.0f, 0.6f);
			b.tint = { 0.115f, 0.165f, 0.245f, 0.6f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f };
			for (float z : { -9.8f, 0.0f, 9.8f })
				b.plaque(c + kUp * z + gate.out() * 0.6f, gate.right, kUp, 12.4f, 0.9f, 0.3f);
			for (float a : { -6.7f, 6.7f })
				b.plaque(c + gate.right * a + gate.out() * 0.6f, gate.right, kUp, 0.9f, 20.6f, 0.3f);
		}
		b.tint = kIron;
		b.plaque(gate.at(29.3f, 21.8f), gate.right, kUp, 58.0f, 1.0f, 1.8f);
		b.tint = kBlueDoor;
		const float mid = side ? 7.4f : 7.9f; // where along y the lights sit
		b.plaque({ s * (half + 0.2f), mid, 26.4f }, gate.right, kUp, 13.4f, 4.8f, 2.2f, 0.3f);
	}
	signalLight(b, "LIGHTR", "LENSR", { 30.6f, 5.2f, 26.9f }, kFore, 1.5f, { 1.0f, 0.12f, 0.08f });
	signalLight(b, "LIGHTG", "LENSG", { 30.6f, 10.8f, 26.9f }, kFore, 1.5f, { 0.15f, 1.0f, 0.30f });
	signalLight(b, "LIGHTR01", "LENSR01", { -30.6f, 10.5f, 26.9f }, kAft, 1.5f, { 1.0f, 0.12f, 0.08f });
	signalLight(b, "LIGHTG01", "LENSG01", { -30.6f, 4.9f, 26.9f }, kAft, 1.5f, { 0.15f, 1.0f, 0.30f });

	// The middle: slopes of ribbed iron, a flat top of plates, girders open at both ends.
	auto section = [&](float y, float k) { return Ring{ { -half - 0.8f, y, low - 0.6f + k }, { -18.2f, y, top - 0.8f + k }, { 18.2f, y, top - 0.8f + k }, { half + 0.8f, y, low - 0.6f + k }, { half + 0.8f, y, low - 1.4f }, { -half - 0.8f, y, low - 1.4f } }; };
	b.tint = kTinRoof;
	{
		const Ring a = section(y0 + 1.4f, 0.8f), c = section(y1 - 1.4f, 0.8f);
		++b.shape;
		b.face({ a[1], c[1], c[0], a[0] });
		b.face({ a[3], c[3], c[2], a[2] });
		for (float s : { -1.0f, 1.0f })
			sheet(b, { s * a[4].x, 8.7f, low - 0.6f }, s > 0.0f ? kOnFront : kOnBack, kUp, 58.6f, 1.6f);
	}
	b.tint = kAirfieldGrey;
	stripe(b, -18.4f, 18.4f, y0 - 0.6f, y1 + 0.6f, top + 0.12f);
	b.tint = girder;
	for (float x : { -17.6f, 17.6f }) // a lit gutter along both sides of the top
	{
		stripe(b, x - 2.6f, x + 2.6f, y0 - 0.8f, y1 + 0.8f, top + 0.7f);
		sheet(b, { x + (x > 0.0f ? 2.6f : -2.6f), (y0 + y1) * 0.5f, top + 0.2f }, x > 0.0f ? kOnFront : kOnBack, kUp, y1 - y0 + 1.6f, 1.0f);
		b.tint = kGreyCase;
		repeat(b, { 0.0f, 14.6f, 0.0f }, 13);
		b.box(x - 3.0f, x + 3.0f, y0 - 0.4f, y0 + 0.6f, top + 0.2f, top + 1.1f);
		b.use(girder);
	}
	for (float s : { -1.0f, 1.0f }) // small lights in the slopes
	{
		const V3 up = unit(V3{ -s * 10.2f, 0.0f, 7.6f }), right = { 0.0f, s, 0.0f }, o = { s * 24.2f, -63.0f, 29.05f };
		b.stamps.clear();
		for (float y : { 0.0f, 28.0f, 57.0f, 84.4f, 112.0f, 145.0f })
			b.stamps.push_back({ b.part, { 0.0f, y, 0.0f } });
		b.tint = kWhiteTin;
		b.plaque(o, right, up, 9.0f, 4.2f, 0.45f, 0.1f);
		b.tint = { 0.36f, 0.44f, 0.48f, 0.08f };
		sheet(b, o + unit(cross(right, up)) * 0.5f, right, up, 7.6f, 2.8f);
		lit(b, o + unit(cross(right, up)) * 0.5f, right, up, 7.4f, 2.6f);
		b.use(girder);
	}
	for (float y : { 66.0f, 7.4f, -52.0f }) // on top: a long ventilator each on its machine deck
	{
		b.tint = kGunmetal;
		b.box(-9.6f, 9.6f, y - 20.0f, y + 20.0f, top + 0.1f, top + 0.7f);
		b.tint = kTinRoof;
		b.loft({ rectAt(-5.4f, 5.4f, y - 11.8f, y + 11.8f, top + 0.6f), rectAt(-4.4f, 4.4f, y - 11.8f, y + 11.8f, top + 4.4f), rectAt(-3.2f, 3.2f, y - 11.0f, y + 11.0f, top + 5.4f) }, false);
		for (float x : { -5.0f, 5.0f })
			b.louvre({ x, y, top + 2.4f }, x > 0.0f ? kOnFront : kOnBack, unit(V3{ -x * 0.05f, 0.0f, 1.0f }), 20.0f, 2.2f, 2, 0.35f);
		b.tint = kGreyPipe;
		for (float x : { -7.2f, 7.2f })
			tube(b, { x, y - 18.0f, top + 1.3f }, { x, y + 18.0f, top + 1.3f }, 0.6f);
		b.tint = kWhiteTin;
		b.box(-2.2f, 2.2f, y - 17.4f, y - 13.4f, top + 0.6f, top + 2.6f, 0.2f);
		b.box(-2.2f, 2.2f, y + 13.4f, y + 17.4f, top + 0.6f, top + 2.6f, 0.2f);
	}
	for (float y : { y0, y1 }) // the ends: girders, two blue leaves below
	{
		const V3 r = y > 0.0f ? kOnLeft : kFore, out = unit(cross(r, kUp)), o = { 0.0f, y, 0.0f };
		b.tint = kBore;
		b.plaque(o + kUp * 29.0f - out * 1.4f, r, kUp, { { -27.0f, -3.8f }, { 27.0f, -3.8f }, { 18.0f, 3.6f }, { -18.0f, 3.6f } }, 0.1f);
		b.tint = girder;
		strut(b, o + r * -28.4f + kUp * 25.0f, o + r * 28.4f + kUp * 25.0f, 1.6f, 1.5f);
		strut(b, o + r * -18.4f + kUp * 32.6f, o + r * 18.4f + kUp * 32.6f, 1.4f, 1.2f);
		for (float k : { -1.0f, 1.0f })
			strut(b, o + r * (28.0f * k) + kUp * 25.0f, o + r * (18.4f * k) + kUp * 32.6f, 1.2f, 1.0f);
		for (int i = -2; i <= 2; ++i)
		{
			const float a = 9.2f * static_cast<float>(i);
			strut(b, o + r * a + kUp * 32.4f, o + r * (a - 4.6f) + kUp * 25.4f, 0.9f, 0.8f);
			strut(b, o + r * a + kUp * 32.4f, o + r * (a + 4.6f) + kUp * 25.4f, 0.9f, 0.8f);
		}
		if (y > 0.0f)
		{
			for (float k : { -1.0f, 1.0f })
			{
				const V3 c = o + r * (12.0f * k) + kUp * 11.0f;
				b.tint = kBlueDoor;
				b.plaque(c, r, kUp, 23.4f, 22.0f, 0.7f);
				b.tint = { 0.115f, 0.165f, 0.245f, 0.6f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f };
				for (float z : { -10.2f, 0.0f, 10.2f })
					b.plaque(c + kUp * z + out * 0.7f, r, kUp, 23.0f, 1.0f, 0.3f);
				for (float a : { -11.0f, 0.0f, 11.0f })
					b.plaque(c + r * a + out * 0.7f, r, kUp, 1.0f, 21.4f, 0.3f);
			}
			b.tint = girder;
			for (float k : { -1.0f, 1.0f })
				b.plaque(o + r * (26.0f * k) + kUp * 12.4f, r, kUp, 3.6f, 24.8f, 0.9f);
		}
	}

	// The tower: four shells of concrete that swell towards the top, glass between them, a crown, a cab, two masts.
	const float tx = 0.0f, ty = -86.6f;
	const Tint shell = { 0.58f, 0.56f, 0.50f, 0.85f, 0.0f, Plaster }, dark = { 0.095f, 0.115f, 0.145f, 0.10f };
	struct Lift { float z, r; };
	const Lift lifts[7] = { { -0.2f, 9.2f }, { 26.0f, 7.8f }, { 56.0f, 7.8f }, { 70.0f, 11.0f }, { 88.0f, 11.0f }, { 97.0f, 8.8f }, { 103.0f, 7.2f } };
	b.tint = dark;
	std::vector<Ring> core;
	for (const Lift &l : lifts)
		core.push_back(flat(around(tx, ty, l.r * 0.74f, 4, 45.0f), l.z));
	b.loft(core, false, true);
	shining(b, { 0.55f, 0.72f, 0.80f }, [&] {
		for (int i = 0; i < 4; ++i)
		{
			const float a = 90.0f * static_cast<float>(i);
			const V3 out = onRing(0.0f, 0.0f, 0.0f, 1.0f, a), r = unit(cross(kUp, out));
			sheet(b, V3{ tx, ty, 79.0f } + out * 8.95f, r, kUp, 3.4f, 15.0f);
			sheet(b, V3{ tx, ty, 98.4f } + out * 7.2f, r, kUp, 2.6f, 3.4f);
		}
	});
	b.tint = kWhiteTin;
	for (int i = 0; i < 4; ++i)
	{
		const float a = 90.0f * static_cast<float>(i);
		const V3 out = onRing(0.0f, 0.0f, 0.0f, 1.0f, a), r = unit(cross(kUp, out));
		b.plaque(V3{ tx, ty, 79.0f } + out * 8.5f, r, kUp, 4.8f, 17.4f, 0.3f, 0.1f);
		b.tint = { 0.40f, 0.48f, 0.54f, 0.08f };
		sheet(b, V3{ tx, ty, 79.0f } + out * 8.85f, r, kUp, 3.6f, 15.6f);
		sheet(b, V3{ tx, ty, 98.4f } + out * 7.1f, r, kUp, 2.8f, 3.6f);
		b.tint = kIron;
		for (float z : { 69.0f, 62.0f, 50.0f, 36.0f, 20.0f })
			sheet(b, V3{ tx, ty, z } + out * (z > 60.0f ? 8.3f : 6.9f), r, kUp, 6.6f, 0.9f);
		b.tint = kWhiteTin;
	}
	b.tint = shell;
	for (int i = 0; i < 4; ++i)
	{
		const float a = 45.0f + 90.0f * static_cast<float>(i);
		std::vector<Ring> fin;
		for (const Lift &l : lifts)
			fin.push_back({ onRing(tx, ty, l.z, l.r * 0.78f, a - 27.0f), onRing(tx, ty, l.z, l.r * 1.02f, a - 24.0f), onRing(tx, ty, l.z, l.r * 1.08f, a), onRing(tx, ty, l.z, l.r * 1.02f, a + 24.0f), onRing(tx, ty, l.z, l.r * 0.78f, a + 27.0f) });
		b.skin(fin, false, true, 0.5f);
	}
	auto drumOf = [&](float r0, float r1, float z0, float z1) { b.loft({ flat(around(tx, ty, r0, 8, 22.5f), z0), flat(around(tx, ty, r1, 8, 22.5f), z1) }, true, true); };
	b.tint = shell;
	drumOf(7.0f, 7.6f, 102.4f, 104.0f);
	b.tint = { 0.13f, 0.13f, 0.13f, 0.8f };
	drumOf(6.6f, 6.6f, 104.0f, 106.0f);
	b.tint = shell;
	for (int i = 0; i < 16; ++i)
	{
		const float a = 22.5f * static_cast<float>(i);
		const V3 out = onRing(0.0f, 0.0f, 0.0f, 1.0f, a);
		b.plaque(V3{ tx, ty, 105.0f } + out * 6.0f, unit(cross(kUp, out)), kUp, 1.2f, 2.2f, 1.0f);
	}
	drumOf(7.7f, 7.3f, 106.0f, 107.0f);
	b.tint = dark;
	drumOf(5.0f, 5.4f, 107.0f, 111.0f);
	shining(b, { 0.60f, 0.90f, 0.75f }, [&] { b.loft({ flat(around(tx, ty, 5.15f, 8, 22.5f), 107.4f), flat(around(tx, ty, 5.5f, 8, 22.5f), 110.8f) }, false, false); });
	b.tint = kWhiteTin;
	for (int i = 0; i < 8; ++i)
		bar(b, onRing(tx, ty, 107.0f, 5.1f, 22.5f + 45.0f * static_cast<float>(i)), onRing(tx, ty, 111.0f, 5.5f, 22.5f + 45.0f * static_cast<float>(i)), 0.28f);
	b.tint = kAirfieldGrey;
	b.loft({ flat(around(tx, ty, 5.8f, 8, 22.5f), 110.8f), flat(around(tx, ty, 5.8f, 8, 22.5f), 111.6f), flat(around(tx, ty, 3.0f, 8, 22.5f), 113.0f) }, true, true);
	b.tint = kIron;
	b.turned({ -0.3f, -86.0f, 112.6f }, { -0.3f, -86.0f, 135.0f }, { { 0.0f, 0.6f }, { 0.3f, 0.45f }, { 0.3f, 0.3f }, { 1.0f, 0.18f } }, 6);
	b.turned({ 3.4f, -86.0f, 111.4f }, { 3.4f, -86.0f, 120.0f }, { { 0.0f, 0.45f }, { 1.0f, 0.2f } }, 6);
	signalLight(b, "REDLIGHT05", "MAST05", { -0.3f, -86.0f, 135.2f }, kUp, 0.9f, { 1.0f, 0.12f, 0.08f });
	signalLight(b, "REDLIGHT06", "MAST06", { 3.4f, -86.0f, 120.2f }, kUp, 0.7f, { 0.15f, 1.0f, 0.45f });

	for (const Span &w : spans)
		for (float s : { -1.0f, 1.0f })
		{
			const ByMen men(b);
			b.tint = kTeam;
			const float y = (w.a + w.c) * 0.5f, l = w.c - w.a + 2.4f;
			sheet(b, { s * 48.6f, y, 31.4f }, s > 0.0f ? kOnFront : kOnBack, kUp, l, 2.4f);
			sheet(b, { s * 47.4f, y, 32.6f }, kLeft, kFore * -1.0f, l, 2.4f);
			for (float k : { -1.0f, 1.0f })
				sheet(b, { s * 47.4f, y + k * l * 0.5f, 31.4f }, k > 0.0f ? kOnLeft : kFore, kUp, 2.4f, 2.4f);
		}
	teamBand(b, around(tx, ty, 7.8f, 8, 22.5f), 102.4f, 2.0f, 0.9f);
	for (float x : { -12.0f, 12.0f })
	{
		sandbags(b, { x, -40.0f, top + 0.6f }, { x, -16.0f, top + 0.6f });
		sandbags(b, { x, 22.0f, top + 0.6f }, { x, 46.0f, top + 0.6f });
	}
	sandbags(b, { 47.0f, 42.0f, 0.0f }, { 47.0f, 62.0f, 0.0f });
	sandbags(b, { -46.0f, 20.0f, 0.0f }, { -46.0f, 40.0f, 0.0f });
	coils(b, { { 47.6f, 66.0f, 0.2f }, { 47.6f, 97.0f, 0.2f } });
	coils(b, { { -47.6f, 50.0f, 0.2f }, { -47.6f, 96.0f, 0.2f } });
	coils(b, { { 47.6f, -78.0f, 0.2f }, { 47.6f, -24.0f, 0.2f } });
	coils(b, { { 17.6f, 54.0f, top + 0.6f }, { 17.6f, 95.0f, top + 0.6f } });
	flagOfTheirs(b, { 0.0f, -23.5f, 32.8f });
}

// ---- Hangars ----

// A tall hall of ribbed iron in two steps, painted mint, its roofs blue; the gate stands open.
void stepHangar(Builder &b)
{
	begin(b);
	b.gives(-46.0f, 40.0f, 20.0f);
	b.gives(46.0f, -40.0f, 18.0f);
	const Tint mint = { 0.55f, 0.59f, 0.53f, 0.75f, 0.0f, Wall }, blue = { 0.18f, 0.197f, 0.265f, 0.6f, 0.1f, Wall, 0.163f, 0.178f, 0.24f, 2.6f }, lip = { 0.33f, 0.35f, 0.42f, 0.55f, 0.0f, Plaster };
	const float y0 = -50.4f, y1 = 61.4f, mid = 0.49f;
	// From the back: the low hall, the middle one, the high front; beside them the annex.
	gabled(b, -50.6f, 7.0f, y0, y1, 28.2f, 32.4f, true, mint, mid);
	pitched(b, -53.0f, 6.0f, y0 - 1.0f, y1 + 2.6f, 28.0f, 32.6f, true, blue, lip, mid, 0.8f);
	gabled(b, 6.0f, 40.0f, y0, y1, 37.2f, 41.6f, true, mint, mid);
	pitched(b, 4.0f, 39.0f, y0 - 1.6f, y1 + 2.6f, 37.0f, 41.8f, true, blue, lip, mid, 0.8f);
	gabled(b, 38.0f, 50.4f, y0, y1, 42.0f, 46.4f, true, mint, mid, true);
	pitched(b, 36.6f, 52.3f, y0 - 1.6f, y1 + 2.6f, 41.8f, 46.8f, true, blue, lip, mid, 0.8f);
	b.tint = mint;
	b.loft({ rectAt(-50.4f, 46.4f, -73.4f, y0 + 1.0f, -0.2f), rectAt(-50.4f, 46.4f, -73.4f, y0 + 1.0f, 26.4f) }, false, false);
	b.tint = lip;
	b.block({ { { -53.0f, -76.0f, 25.8f }, { 48.6f, -76.0f, 25.8f }, { 48.6f, y0 - 0.4f, 27.2f }, { -53.0f, y0 - 0.4f, 27.2f } }, { { -53.0f, -76.0f, 26.7f }, { 48.6f, -76.0f, 26.7f }, { 48.6f, y0 - 0.4f, 28.1f }, { -53.0f, y0 - 0.4f, 28.1f } } });
	b.tint = blue;
	++b.shape;
	b.face({ { -52.2f, -75.2f, 26.85f }, { 47.8f, -75.2f, 26.85f }, { 47.8f, y0 - 0.4f, 28.2f }, { -52.2f, y0 - 0.4f, 28.2f } });

	// The front: a wide gate, four leaves on a rail, the middle open; behind it a small aircraft.
	const WallSide front = sideOf(Front, -50.6f, 50.4f, y0, y1), back = sideOf(Back, -50.6f, 50.4f, y0, y1), left = sideOf(Left, -50.6f, 50.4f, y0, y1), annexR = sideOf(Right, -50.4f, 46.4f, -73.4f, y0), annexF = sideOf(Front, -50.4f, 46.4f, -73.4f, y0), annexB = sideOf(Back, -50.4f, 46.4f, -73.4f, y0);
	b.tint = mint;
	gateWall(b, front, -0.2f, 42.0f, 44.0f, 64.0f, 31.0f, { front.width * mid, 46.4f });
	inside(b, front, 44.0f, 64.0f, 0.1f, 31.0f, 46.0f);
	lightPlane(b, { 38.6f, 3.6f, 0.2f }, 0.0f, 1.3f, { 0.62f, 0.60f, 0.55f, 0.45f, 0.1f, Smooth }, kDrumRed);
	drumsAt(b, { { 47.6f, 11.4f, 0.2f }, { 44.0f, 11.8f, 0.2f }, { 47.4f, -4.4f, 0.2f } }, kDrumBrown);
	b.use({ 0.21f, 0.10f, 0.085f, 0.7f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f });
	b.plaque(front.at(54.0f, 32.2f), front.right, kUp, 88.0f, 1.6f, 1.8f);
	for (int i = 0; i < 4; ++i)
	{
		const float a = i < 2 ? 18.0f + 17.2f * static_cast<float>(i) : 72.8f + 17.2f * static_cast<float>(i - 2);
		const V3 c = front.at(a, 15.8f, i == 1 || i == 2 ? 0.9f : 0.2f);
		b.tint = { 0.60f, 0.62f, 0.555f, 0.75f, 0.0f, Wall };
		b.plaque(c, front.right, kUp, 17.0f, 31.0f, 0.6f);
		b.tint = { 0.21f, 0.10f, 0.085f, 0.7f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f };
		b.plaque(c + front.right * (i < 2 ? 8.1f : -8.1f) + front.out() * 0.6f, front.right, kUp, 1.3f, 31.0f, 0.5f);
		b.tint = kGreyCase;
		b.plaque(c + front.out() * 0.6f - kUp * 7.6f, front.right, kUp, 6.4f, 5.0f, 0.3f);
		b.tint = kPane;
		sheet(b, c + front.out() * 0.93f - kUp * 7.6f, front.right, kUp, 5.2f, 3.8f);
		lit(b, c + front.out() * 0.94f - kUp * 7.6f, front.right, kUp, 5.0f, 3.6f);
	}
	b.tint = kWhiteLine;
	stripe(b, 50.8f, 52.2f, -6.0f, 13.6f, 0.12f);
	Spots lamps;
	for (float a : { 26.4f, 54.0f, 81.6f })
		lamps.push_back({ a, 35.4f });
	put(b, front, lamps);
	b.tint = kIron;
	b.plaque(front.at(26.4f, 35.4f), front.right, kUp, 2.0f, 1.0f, 2.2f, 0.2f);
	lit(b, front.at(26.4f, 35.4f, 2.2f), front.right, kUp, 1.8f, 0.8f);

	// Windows, most with rust below; the annex has offices and its own shutter.
	const Pane sash = { 5.0f, 7.4f, 0, 2, { 0.36f, 0.38f, 0.35f, 0.6f, 0.0f, Plaster }, kPane, 0.5f }, small = { 5.2f, 3.4f, 1, 0, { 0.36f, 0.38f, 0.35f, 0.6f, 0.0f, Plaster }, kPane, 0.4f };
	const Spots low = { { 55.6f, 19.6f }, { 65.2f, 19.6f }, { 72.8f, 19.6f }, { 82.6f, 19.6f }, { 90.6f, 19.6f } };
	auto rusty = [&](const WallSide &s, const Spots &at, const Pane &p, uint32_t lamps_, float run) {
		glaze(b, s, at, p, lamps_, 0x10u);
		Spots below;
		for (P2 q : at)
			below.push_back({ q.x, q.y - p.h * 0.5f - 0.8f });
		runs(b, s, below, p.w * 0.9f, run);
	};
	rusty(left, low, sash, 0x15u, 6.0f);
	rusty(left, { { 20.6f, 31.6f }, { 34.4f, 31.6f } }, small, 0x1u, 6.4f);
	rusty(back, { { 12.0f, 19.0f }, { 20.0f, 19.0f }, { 41.0f, 19.0f }, { 49.0f, 19.0f }, { 70.0f, 19.0f }, { 78.0f, 19.0f }, { 99.0f, 19.0f }, { 107.0f, 19.0f } }, sash, 0x4au, 6.0f);
	rusty(annexR, { { 14.0f, 18.6f }, { 21.4f, 18.6f }, { 33.0f, 18.6f }, { 40.4f, 18.6f }, { 78.0f, 18.6f }, { 85.4f, 18.6f } }, sash, 0x12u, 6.0f);
	{
		WallSide upper = back; // over the roof of the back hall
		upper.from.x = 6.0f;
		glaze(b, upper, { { 14.0f, 35.6f }, { 33.0f, 36.6f }, { 55.0f, 37.4f }, { 77.0f, 36.6f }, { 96.0f, 35.4f } }, { 3.4f, 4.2f, 0, 1, { 0.36f, 0.38f, 0.35f, 0.6f, 0.0f, Plaster }, kPane, 0.4f }, 0x12u);
	}
	const Tint pale = { 0.62f, 0.63f, 0.60f, 0.6f, 0.0f, Plaster };
	glaze(b, annexF, { { 11.6f, 18.6f } }, { 18.6f, 8.4f, 5, 1, pale, { 0.24f, 0.33f, 0.40f, 0.09f }, 0.6f }, kAll);
	glaze(b, annexF, { { 6.4f, 6.4f } }, { 8.0f, 8.0f, 1, 1, pale, kPane, 0.6f }, 0u);
	door(b, annexF.at(17.6f, 0.0f), annexF.right, 5.4f, 9.6f, kGreyCase);
	b.tint = pale;
	b.plaque(annexF.at(11.6f, 12.6f), annexF.right, kUp, 21.6f, 1.6f, 0.9f);
	shutter(b, annexR.at(60.0f, 0.2f, 0.1f), annexR.right, 12.0f, 12.0f, kGreyCase);
	door(b, annexB.at(12.0f, 0.0f), annexB.right, 4.4f, 9.0f, kDoor);
	for (const WallSide &s : { left, back })
	{
		b.tint = kTrim;
		b.louvre(s.at(s.width * 0.8f, 3.6f, 0.1f), s.right, kUp, 5.6f, 4.0f, 4, 0.4f);
	}

	// The fire escape on the left: four flights, from landing to landing.
	const Tint iron = { 0.30f, 0.30f, 0.28f, 0.6f, 0.4f, Plaster, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f };
	for (int i = 0; i < 4; ++i)
	{
		const float z = 7.4f * static_cast<float>(i + 1);
		landing(b, left, 43.2f, 54.6f, z, 3.6f, iron);
		flight(b, left, i & 1 ? 52.0f : 45.8f, z - 7.2f, i & 1 ? 45.8f : 52.0f, z, 1.0f, 2.0f, iron);
	}

	// On the roofs: two long lights of glass in iron, coolers, hoods.
	for (float y : { 25.4f, -17.2f })
	{
		const float z = 32.4f - 4.4f * std::fabs(y - 4.4f) / 56.0f + 0.7f;
		auto ring = [&](float x, float up) { return Ring{ { x, y - 5.6f, z - 0.6f + up }, { x, y, z + 3.0f + up }, { x, y + 5.6f, z - 0.6f + up } }; };
		b.tint = { 0.115f, 0.25f, 0.33f, 0.6f, 0.0f, Plaster };
		b.frame(-33.2f, -10.4f, y - 5.8f, y + 5.8f, z - 1.0f, 0.8f, 1.6f);
		b.tint = { 0.30f, 0.38f, 0.40f, 0.10f };
		b.block({ ring(-33.0f, 0.0f), ring(-10.6f, 0.0f) });
		shining(b, { 1.0f, 0.90f, 0.62f }, [&] { b.block({ ring(-32.9f, 0.12f), ring(-10.7f, 0.12f) }, false, false); });
		b.tint = { 0.115f, 0.25f, 0.33f, 0.6f, 0.0f, Plaster };
		repeat(b, { 3.72f, 0.0f, 0.0f }, 7);
		for (float k : { -1.0f, 1.0f })
			bar(b, { -33.0f, y + 5.7f * k, z - 0.4f }, { -33.0f, y, z + 3.2f }, 0.26f);
		b.use(iron);
		b.tint = { 0.115f, 0.25f, 0.33f, 0.6f, 0.0f, Plaster };
		bar(b, { -33.2f, y, z + 3.2f }, { -10.4f, y, z + 3.2f }, 0.28f);
	}
	for (float x : { -48.0f, -7.0f })
	{
		fans(b, { x + 9.0f, -68.0f, 26.9f }, kLeft, 2, 4.8f, 3.6f, kFanCase);
		duct(b, { x + 7.0f, -58.4f, 27.4f }, { x + 7.0f, -55.4f, 27.4f }, 5.0f, 2.8f, kCream);
		duct(b, { x + 7.0f, -68.0f, 26.8f }, { x + 7.0f, -70.6f, 26.8f }, 5.0f, 2.8f, kCream);
	}
	b.tint = lip;
	const V3 hoods[6] = { { -40.0f, 40.0f, 30.4f }, { -40.0f, -32.0f, 30.2f }, { 22.0f, 40.0f, 39.6f }, { 22.0f, -32.0f, 39.4f }, { 44.6f, 40.0f, 44.4f }, { 44.6f, -32.0f, 44.2f } };
	b.stamps.clear();
	for (V3 p : hoods)
		b.stamps.push_back({ b.part, p - hoods[0] });
	b.turned(hoods[0], hoods[0] + kUp * 4.0f, { { 0.0f, 1.0f }, { 0.55f, 1.0f }, { 0.56f, 1.9f }, { 0.75f, 1.9f }, { 1.0f, 0.3f } }, 10);
	b.use(kIron);
	for (float x : { -50.0f, 5.0f }) // rain pipes
		b.rod({ x, y1 + 0.7f, 0.0f }, { x, y1 + 0.7f, x > 0.0f ? 37.0f : 28.0f }, 0.45f, 6);

	teamBand(b, rect(38.0f, 51.6f, y0 - 1.2f, y1 + 2.2f), 39.4f, 2.4f);
	teamBand(b, rect(-52.4f, 47.8f, -75.4f, y0), 24.2f, 2.2f, 1.1f);
	sandbags(b, { 44.0f, 20.0f, 45.6f }, { 44.0f, 50.0f, 43.6f }, 4);
	sandbags(b, { 44.0f, -14.0f, 45.8f }, { 44.0f, -46.0f, 43.4f }, 4);
	sandbags(b, { 54.0f, -44.0f, 0.0f }, { 54.0f, -14.0f, 0.0f }, 4);
	sandbags(b, { -53.6f, -48.0f, 0.0f }, { -53.6f, 0.0f, 0.0f }, 4);
	sandbags(b, { 0.0f, -76.0f, 0.0f }, { 30.0f, -76.0f, 0.0f }, 4);
	coils(b, { { -49.0f, 60.0f, 28.9f }, { -8.0f, 60.0f, 28.9f } });
	coils(b, { { 8.0f, 60.0f, 38.0f }, { 36.0f, 60.0f, 38.0f } });
	coils(b, { { 46.0f, -73.0f, 27.0f }, { -50.0f, -73.0f, 27.0f } });
	nailed(b, left, low, 5.0f, 7.4f, 0x1au);
	nailed(b, annexF, { { 11.6f, 18.6f } }, 15.0f, 7.0f);
	flagOfTheirs(b, { 10.2f, 6.2f, 42.2f });
}

// A hangar under a net: ribs and iron sheet, grey tarpaulins over both mouths, the office beside it, its fuel tank.
void shroudedHangar(Builder &b)
{
	begin(b);
	b.gives(56.0f, 20.0f, 18.0f);
	b.gives(-50.0f, 40.0f, 18.0f);
	const Tint sheetIron = { 0.50f, 0.51f, 0.47f, 0.7f, 0.1f, Scrap, 0.42f, 0.40f, 0.35f }, canvas = { 0.31f, 0.31f, 0.30f, 0.95f, 0.0f, Cloth, 0.265f, 0.265f, 0.255f, 1.4f }, rib = { 0.235f, 0.165f, 0.115f, 0.8f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f }, office = { 0.48f, 0.485f, 0.455f, 0.8f, 0.0f, Plaster }, teal = { 0.13f, 0.215f, 0.235f, 0.09f };
	const float cx = 19.4f, ya = -55.4f, yb = 65.4f;
	auto hoop = [&](float y, float g) { return Ring{ { cx - 41.4f - g, y, -0.2f }, { cx + 41.4f + g, y, -0.2f }, { cx + 18.6f + g * 0.8f, y, 37.4f + g * 0.6f }, { cx + 10.0f + g * 0.4f, y, 43.0f + g }, { cx, y, 45.4f + g }, { cx - 10.0f - g * 0.4f, y, 43.0f + g }, { cx - 18.6f - g * 0.8f, y, 37.4f + g * 0.6f } }; };
	b.tint = sheetIron;
	b.block({ hoop(ya, 0.0f), hoop(yb, 0.0f) });
	// The net over the crown, tied down on ribs.
	const Tint net = { 0.205f, 0.185f, 0.15f, 0.95f, 0.0f, Cloth, 0.345f, 0.325f, 0.28f, 0.42f };
	auto crown = [&](float y, float g, float slack) { return Ring{ { cx + 20.2f, y, 34.6f }, { cx + 18.6f + g, y, 37.4f + g }, { cx + 10.0f + g * 0.5f, y, 43.0f + g - slack }, { cx, y, 45.4f + g - slack }, { cx - 10.0f - g * 0.5f, y, 43.0f + g - slack }, { cx - 18.6f - g, y, 37.4f + g }, { cx - 20.2f, y, 34.6f } }; };
	b.tint = net;
	std::vector<Ring> cover;
	for (int i = 0; i <= 6; ++i)
		cover.push_back(crown(ya + 1.0f + (yb - ya - 2.0f) * static_cast<float>(i) / 6.0f, 0.9f, i & 1 ? 0.45f : 0.0f));
	b.block(cover, false, false);
	b.tint = rib;
	for (float y : { ya + 0.6f, -16.0f, 25.0f, yb - 0.6f })
		b.block({ crown(y - 0.9f, 1.7f, 0.0f), crown(y + 0.9f, 1.7f, 0.0f) });
	for (float k : { -1.0f, 1.0f }) // gutters along the net, laths, a strip of windows
	{
		b.tint = rib;
		strut(b, { cx + 20.4f * k, ya, 35.0f }, { cx + 20.4f * k, yb, 35.0f }, 1.2f, 1.2f);
		const V3 up = unit(V3{ -22.8f * k, 0.0f, 37.6f }), right = { 0.0f, k, 0.0f }, out = unit(cross(right, up));
		auto on = [&](float y, float z) { return V3{ cx + k * (41.4f - 22.8f * z / 37.6f), y, z }; };
		b.tint = kGreyCase;
		for (float y : { ya + 1.0f, yb - 1.0f })
			b.plaque(on(y, 17.0f), right, up, 2.4f, 42.0f, 0.5f);
		b.tint = { 0.22f, 0.22f, 0.205f, 0.7f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f };
		b.plaque(on(5.0f, 26.4f) , right, unit(up + out * 0.5f), 108.0f, 4.4f, 0.6f);
		b.tint = kWhiteFrame;
		b.plaque(on(-13.6f, 13.0f), right, up, 64.0f, 4.4f, 0.4f);
		const V3 o = on(-13.6f, 13.0f) + out * 0.42f;
		b.tint = teal;
		sheet(b, o, right, up, 62.6f, 3.2f);
		lit(b, o, right, up, 62.0f, 3.0f);
		b.tint = kWhiteFrame;
		repeat(b, { 0.0f, 7.8f, 0.0f }, 7);
		b.plaque(on(-37.0f, 13.0f) + out * 0.3f, right, up, 0.5f, 3.4f, 0.35f);
		b.use(net);
		b.plaque(on(-13.6f, 19.6f), right, up, 64.0f, 4.6f, 0.35f); // a net rolled up
		b.tint = { 0.235f, 0.165f, 0.115f, 0.9f };
		repeat(b, { 0.0f, 10.4f, 0.0f }, 7);
		b.plaque(on(-44.8f, 19.6f) + out * 0.3f, right, up, 0.6f, 5.6f, 0.25f);
		b.use(rib);
	}
	// The tarpaulins: over a frame, pegged to the ground, a seam up the middle.
	for (float k : { -1.0f, 1.0f })
	{
		const float y = k > 0.0f ? yb : ya;
		auto hang = [&](float along, float half, float shoulder, float z, float peak) {
			const float s = y + k * along;
			return Ring{ { cx + half, s, -0.2f }, { cx + half * 0.82f + shoulder * 0.22f, s, z * 0.5f }, { cx + shoulder, s, z }, { cx + shoulder * 0.5f, s, z + (peak - z) * 0.8f }, { cx, s, peak }, { cx - shoulder * 0.5f, s, z + (peak - z) * 0.8f }, { cx - shoulder, s, z }, { cx - half * 0.82f - shoulder * 0.22f, s, z * 0.5f }, { cx - half, s, -0.2f } };
		};
		std::vector<Ring> cloth = { hang(-4.0f, 44.4f, 20.6f, 39.6f, 48.0f), hang(8.0f, 44.0f, 20.0f, 38.6f, 46.4f), hang(21.0f, 43.0f, 18.4f, 27.4f, 33.6f), hang(34.0f, 41.0f, 17.0f, 14.6f, 18.6f), hang(46.6f, 19.0f, 9.0f, 0.4f, 0.8f) };
		b.tint = canvas;
		b.block(cloth, false, true);
		b.tint = { 0.40f, 0.40f, 0.385f, 0.95f, 0.0f, Cloth, 0.36f, 0.36f, 0.345f, 1.0f }; // the seam, and cords across
		for (size_t i = 0; i + 1 < cloth.size(); ++i)
			strut(b, cloth[i][4], cloth[i + 1][4], 1.5f, 0.9f);
		b.tint = kPole;
		for (size_t i = 1; i + 1 < cloth.size(); ++i)
			for (size_t p : { size_t(0), size_t(1), size_t(2), size_t(3), size_t(4), size_t(5), size_t(6), size_t(7) })
				tube(b, cloth[i][p] + kUp * 0.1f, cloth[i][p + 1] + kUp * 0.1f, 0.26f);
		b.tint = kIron; // pegs, sandbags on the hem
		for (size_t i = 0; i < cloth.size(); ++i)
			for (size_t p : { size_t(0), size_t(8) })
			{
				const V3 foot = cloth[i][p], away = { p ? -2.4f : 2.4f, 0.0f, 0.0f };
				bar(b, foot + away + kUp * 0.1f, foot + away * 0.4f + kUp * 1.8f, 0.24f);
			}
		b.tint = kBag;
		for (int i = 0; i < 6; ++i)
		{
			const float t = 0.12f + 0.15f * static_cast<float>(i), sgn = i & 1 ? 1.0f : -1.0f;
			const V3 p = { cx + sgn * (43.6f - 4.0f * t), y + k * (34.0f * t), 0.0f };
			b.box(p.x - 1.0f, p.x + 1.0f, p.y - 1.9f, p.y + 1.9f, 0.0f, 1.3f, 0.45f);
		}
	}
	// On the crown: a ventilator in a patch of bare sheets, an aerial. Ladders over it, front and back.
	b.tint = { 0.46f, 0.51f, 0.53f, 0.35f, 0.3f, Sheet };
	for (float k : { -1.0f, 1.0f })
		b.plaque({ cx + 4.9f * k, 3.6f, 45.6f }, { 0.0f, k, 0.0f }, unit(V3{ -10.0f * k, 0.0f, 2.4f }), 25.0f, 9.0f, 0.2f);
	b.tint = kDrumBrown;
	b.turned({ cx, 8.0f, 44.6f }, { cx, 8.0f, 50.4f }, { { 0.0f, 2.4f }, { 0.35f, 2.4f }, { 0.36f, 3.7f }, { 0.5f, 3.9f }, { 0.94f, 3.9f }, { 1.0f, 3.2f }, { 1.0f, 2.8f }, { 0.8f, 2.7f } }, 12, false);
	b.tint = kGrille;
	b.turned({ cx, 8.0f, 49.0f }, { cx, 8.0f, 49.4f }, { { 0.0f, 2.8f }, { 1.0f, 2.8f } }, 10);
	aerial(b, { cx + 4.0f, 27.0f, 44.0f }, 7.0f, kFore);
	ladder(b, { cx + 43.0f, 28.0f, 0.0f }, { cx + 19.8f, 28.0f, 39.6f }, kLeft, 3.4f);
	ladder(b, { cx - 43.0f, -7.6f, 0.0f }, { cx - 19.8f, -7.6f, 39.6f }, kLeft, 3.4f);
	ladder(b, { cx + 19.8f, 28.0f, 39.6f }, { cx + 6.0f, 28.0f, 46.4f }, kLeft, 3.4f);
	ladder(b, { cx - 19.8f, -7.6f, 39.6f }, { cx - 6.0f, -7.6f, 46.4f }, kLeft, 3.4f);

	// The office: a long low house of iron with rounded shoulders, a storey of glass on it.
	const float ox0 = -74.4f, ox1 = -14.0f, oy0 = 21.4f, oy1 = 61.0f;
	b.tint = office;
	auto shoulders = [&](float x0, float x1, float y0, float y1, float z0, float z1, float r) { b.loft({ rectAt(x0, x1, y0, y1, z0), rectAt(x0, x1, y0, y1, z1 - r), rectAt(x0 + r * 0.3f, x1 - r * 0.3f, y0 + r * 0.3f, y1 - r * 0.3f, z1 - r * 0.3f), rectAt(x0 + r, x1 - r, y0 + r, y1 - r, z1) }, false, true); };
	shoulders(ox0, ox1, oy0, oy1, -0.2f, 20.4f, 3.0f);
	shoulders(ox0 + 10.4f, ox1 - 4.0f, oy0 + 4.6f, oy1 - 4.6f, 20.0f, 32.0f, 2.0f);
	b.tint = kTinRoof;
	stripe(b, ox0 + 12.6f, ox1 - 6.2f, oy0 + 6.8f, oy1 - 6.8f, 32.1f);
	const WallSide oBack = sideOf(Back, ox0, ox1, oy0, oy1), oLeft = sideOf(Left, ox0, ox1, oy0, oy1), oRight = sideOf(Right, ox0, ox1, oy0, oy1), uBack = sideOf(Back, ox0 + 10.4f, ox1 - 4.0f, oy0 + 4.6f, oy1 - 4.6f), uLeft = sideOf(Left, ox0 + 10.4f, ox1 - 4.0f, oy0 + 4.6f, oy1 - 4.6f), uRight = sideOf(Right, ox0 + 10.4f, ox1 - 4.0f, oy0 + 4.6f, oy1 - 4.6f), uFront = sideOf(Front, ox0 + 10.4f, ox1 - 4.0f, oy0 + 4.6f, oy1 - 4.6f);
	glaze(b, oBack, { { 12.6f, 7.4f } }, { 21.0f, 7.4f, 6, 1, office, teal, 0.5f });
	door(b, oBack.at(31.6f, 0.0f), oBack.right, 5.0f, 9.4f, kGreyCase);
	for (const WallSide &s : { oLeft, oRight })
	{
		glaze(b, s, { { s.right.x > 0.0f ? 27.0f : 33.4f, 7.0f } }, { 46.0f, 6.6f, 11, 1, office, teal, 0.5f });
		b.tint = rib;
		b.plaque(s.at(30.0f, 14.4f), s.right, kUp, 44.0f, 3.0f, 0.3f);
		b.tint = kFanCase;
		repeat(b, s.right * 7.2f, 6);
		b.plaque(s.at(12.0f, 14.4f, 0.3f), s.right, kUp, 5.4f, 1.6f, 0.25f);
		b.use(office);
	}
	for (const WallSide &s : { uLeft, uRight })
		glaze(b, s, { { s.width * 0.5f, 25.4f } }, { 39.0f, 5.4f, 9, 0, office, teal, 0.5f }, s.right.x > 0.0f ? 0u : 1u);
	for (const WallSide &s : { uBack, uFront })
		glaze(b, s, { { s.width * 0.5f, 25.4f } }, { 25.0f, 5.4f, 6, 0, office, teal, 0.5f });
	b.tint = kDrumBrown;
	b.box(-37.4f, -32.4f, 28.6f, 33.6f, 31.8f, 36.4f, 0.3f);
	b.tint = kGrille;
	b.louvre({ -32.4f, 31.1f, 34.2f }, kOnFront, kUp, 3.6f, 3.0f, 3, 0.2f);
	b.louvre({ -34.9f, 33.6f, 34.2f }, kOnLeft, kUp, 3.6f, 3.0f, 3, 0.2f);
	b.tint = kDrumBrown;
	b.turned({ -50.0f, 49.0f, 31.6f }, { -50.0f, 49.0f, 36.6f }, { { 0.0f, 0.8f }, { 0.8f, 0.8f }, { 0.8f, 1.2f }, { 1.0f, 1.0f } }, 8);
	// The tank on its cradles, rust all over; its pipe; two old boilers in the corner.
	const Tint eaten = { 0.53f, 0.44f, 0.34f, 0.8f, 0.0f, Smooth, 0.36f, 0.195f, 0.115f, 0.3f, 0.6f };
	b.tint = eaten;
	b.turned({ 66.0f, -24.0f, 17.0f }, { 66.0f, 12.0f, 17.0f }, { { 0.0f, 3.4f }, { 0.05f, 6.4f }, { 0.1f, 7.6f }, { 0.36f, 7.6f }, { 0.36f, 7.9f }, { 0.38f, 7.9f }, { 0.38f, 7.6f }, { 0.62f, 7.6f }, { 0.62f, 7.9f }, { 0.64f, 7.9f }, { 0.64f, 7.6f }, { 0.9f, 7.6f }, { 0.95f, 6.4f }, { 1.0f, 3.4f } }, 18);
	b.tint = kGrimy;
	for (float y : { -18.0f, 6.0f })
		b.block({ { { 59.0f, y - 1.6f, -0.2f }, { 73.0f, y - 1.6f, -0.2f }, { 73.0f, y + 1.6f, -0.2f }, { 59.0f, y + 1.6f, -0.2f } }, { { 61.0f, y - 1.6f, 11.6f }, { 71.0f, y - 1.6f, 11.6f }, { 71.0f, y + 1.6f, 11.6f }, { 61.0f, y + 1.6f, 11.6f } } });
	b.tint = kDarkPipe;
	pipe(b, { { 66.0f, -6.0f, 24.0f }, { 66.0f, -6.0f, 27.6f }, { 54.0f, -6.0f, 27.6f }, { 46.0f, -6.0f, 24.6f } }, 0.7f, 8);
	pipe(b, { { 66.0f, -12.0f, 9.8f }, { 66.0f, -12.0f, 2.0f }, { 56.0f, -12.0f, 2.0f } }, 0.6f, 8);
	b.tint = kValveRed;
	b.turned({ 66.0f, -14.0f, 4.4f }, { 66.0f, -12.8f, 4.4f }, { { 0.0f, 1.3f }, { 0.5f, 1.3f }, { 0.52f, 0.3f }, { 1.0f, 0.3f } }, 10);
	for (P2 p : { P2{ -27.0f, 16.2f }, P2{ -35.6f, 15.8f } })
	{
		b.tint = kDrumBrown;
		b.turned({ p.x, p.y, 0.0f }, { p.x, p.y, 14.2f }, { { 0.0f, 3.2f }, { 0.3f, 3.2f }, { 0.31f, 3.5f }, { 0.35f, 3.5f }, { 0.36f, 3.2f }, { 0.94f, 3.2f }, { 0.94f, 3.7f }, { 1.0f, 3.7f }, { 1.0f, 2.8f }, { 0.96f, 2.7f } }, 10, false);
		b.tint = kGrille;
		b.turned({ p.x, p.y, 13.2f }, { p.x, p.y, 13.6f }, { { 0.0f, 2.8f }, { 1.0f, 2.8f } }, 10);
	}

	{
		const ByMen men(b);
		b.tint = kTeam;
		for (float k : { -1.0f, 1.0f })
			b.box(std::min(cx + 20.2f * k, cx + 22.4f * k), std::max(cx + 20.2f * k, cx + 22.4f * k), ya, yb, 32.6f, 35.0f);
	}
	teamBand(b, rect(ox0 + 10.2f, ox1 - 3.8f, oy0 + 4.4f, oy1 - 4.4f), 28.6f, 1.7f, 0.7f);
	sandbags(b, { -58.0f, 27.6f, 32.0f }, { -30.0f, 27.6f, 32.0f });
	sandbags(b, { -62.0f, 29.0f, 32.0f }, { -62.0f, 53.0f, 32.0f });
	sandbags(b, { -77.6f, 24.0f, 0.0f }, { -77.6f, 58.0f, 0.0f });
	sandbags(b, { -40.0f, oy1 + 2.4f, 0.0f }, { -72.0f, oy1 + 2.4f, 0.0f });
	coils(b, { { -54.0f, 53.6f, 32.0f }, { -26.0f, 53.6f, 32.0f } });
	coils(b, { { 64.0f, -52.0f, 0.2f }, { 64.0f, -28.0f, 0.2f } });
	coils(b, { { 64.0f, 32.0f, 0.2f }, { 64.0f, 60.0f, 0.2f } });
	coils(b, { { cx - 43.0f, -52.0f, 0.2f }, { cx - 43.0f, -12.0f, 0.2f } });
	flagOfTheirs(b, { -44.6f, 39.9f, 32.6f });
}

// A tidy army hangar: a bowed roof over a gate of four blue leaves, flat wings with a rounded cornice on both sides.
void bowHangar(Builder &b)
{
	begin(b);
	b.gives(44.0f, 52.0f, 18.0f);
	b.gives(-30.0f, -50.0f, 18.0f);
	const Tint girder = { 0.58f, 0.585f, 0.55f, 0.7f, 0.0f, Smooth }, cast = { 0.48f, 0.475f, 0.435f, 0.88f, 0.0f, Concrete };
	const float half = 40.0f, x0 = -39.0f, x1 = 52.6f;
	// The nave: a gate at each end, room behind the front one.
	const WallSide front = sideOf(Front, x0, x1, -half, half), back = sideOf(Back, -55.4f, x1, -half, half);
	b.tint = kPaleClad;
	gateWall(b, front, -0.2f, 31.6f, 40.0f, 58.6f, 26.0f);
	inside(b, front, 40.0f, 58.6f, 0.1f, 26.0f, 50.0f);
	lightPlane(b, { 41.0f, 9.4f, 0.2f }, 6.0f, 1.2f, { 0.50f, 0.53f, 0.50f, 0.5f, 0.1f, Smooth }, kBlueDoor);
	pallet(b, { 10.0f, 4.0f, 0.2f }, 20.0f);
	b.use(kPaleClad);
	b.loft({ { { -55.4f, -half, -0.2f }, { x0 + 1.0f, -half, -0.2f }, { x0 + 1.0f, half, -0.2f }, { -55.4f, half, -0.2f } }, { { -55.4f, -half, 28.6f }, { x0 + 1.0f, -half, 28.6f }, { x0 + 1.0f, half, 28.6f }, { -55.4f, half, 28.6f } } }, false, false);
	// The vault: ribbed iron between two girders shaped like a bow.
	auto section = [&](float x, float g) {
		Ring r;
		for (int i = 0; i <= 10; ++i)
		{
			const float y = half * (1.0f - 0.2f * static_cast<float>(i)), t = y / half;
			r.push_back({ x, y * (1.0f + 0.01f * g), 33.0f + 13.4f * (1.0f - t * t) + g });
		}
		r.push_back({ x, -half, 31.0f });
		r.push_back({ x, half, 31.0f });
		return r;
	};
	b.tint = kTinRoof;
	{
		std::vector<Ring> hood = { section(x0 + 0.6f, 0.0f), section(x1 - 5.0f, 0.0f) };
		b.skin(hood, false, false, 0.7f);
	}
	for (float x : { x0, x1 - 5.0f })
	{
		b.tint = { 0.45f, 0.49f, 0.45f, 0.7f, 0.0f, Smooth };
		b.skin({ section(x - 0.7f, 0.5f), section(x + 0.9f, 0.5f) }, false, false, 0.6f);
		const float f = x > 0.0f ? x + 0.6f : x - 0.4f, o = x > 0.0f ? 1.0f : -1.0f;
		const V3 r = x > 0.0f ? kOnFront : kOnBack;
		Line rim;
		for (int i = 0; i <= 10; ++i)
		{
			const float y = half * 0.96f * (1.0f - 0.2f * static_cast<float>(i)), t = y / half;
			rim.push_back({ -y * (x > 0.0f ? -1.0f : 1.0f), 32.0f + 13.2f * (1.0f - t * t) });
		}
		if (x < 0.0f)
			std::reverse(rim.begin(), rim.end());
		std::reverse(rim.begin(), rim.end());
		b.tint = kBore;
		Ring dark;
		for (P2 p : rim)
			dark.push_back({ f, x > 0.0f ? p.x : -p.x, p.y });
		if (cross(dark[1] - dark[0], dark[5] - dark[0]).x * o < 0.0f)
			std::reverse(dark.begin(), dark.end());
		++b.shape;
		b.face(dark);
		b.tint = girder;
		auto arch_ = [&](float y, float z) { const float t = y / half; return V3{ f + o * 0.5f, y, z + (13.0f * (1.0f - t * t)) }; };
		for (int i = 0; i < 10; ++i)
			strut(b, arch_(half * (-0.97f + 0.194f * static_cast<float>(i)), 32.8f), arch_(half * (-0.97f + 0.194f * static_cast<float>(i + 1)), 32.8f), 1.5f, 1.4f);
		for (int i = -2; i <= 2; ++i)
		{
			const float y = 13.4f * static_cast<float>(i);
			strut(b, { f + o * 0.5f, y, 32.0f }, arch_(y, 32.4f), i == 0 ? 2.0f : 1.2f, 1.1f);
			if (i != 0)
				strut(b, { f + o * 0.4f, y, 32.4f }, arch_(y - (i > 0 ? 13.0f : -13.0f), 32.2f), 1.1f, 0.9f);
			strut(b, { f + o * 0.4f, y, 32.4f }, arch_(y + (i > 0 ? 9.0f : i < 0 ? -9.0f : 0.0f), 32.2f), 1.0f, 0.9f);
		}
		b.plaque({ f, 0.0f, 32.2f }, r, kUp, half * 1.96f, 1.8f, 1.2f);
	}
	for (int i = 0; i < 4; ++i) // two rows of lights in the vault
		for (float k : { -1.0f, 1.0f })
		{
			const float y = 20.8f * k, t = y / half, x = -26.0f + 20.6f * static_cast<float>(i);
			const V3 up = unit(V3{ 0.0f, -k, 26.8f * std::fabs(t) / half }), right = { k > 0.0f ? -1.0f : 1.0f, 0.0f, 0.0f }, o = { x, y, 33.0f + 13.4f * (1.0f - t * t) + 0.05f };
			b.tint = girder;
			b.plaque(o, right, up, 6.4f, 9.8f, 0.7f, 0.15f);
			b.tint = { 0.52f, 0.43f, 0.34f, 0.12f };
			const V3 n = unit(cross(right, up));
			sheet(b, o + n * 0.72f, right, up, 4.8f, 8.2f);
			lit(b, o + n * 0.72f, right, up, 4.6f, 8.0f);
			b.tint = girder;
			b.plaque(o + n * 0.7f, right, up, 0.5f, 8.2f, 0.25f);
		}
	// The gates.
	auto leaf = [&](V3 c, V3 right, float w, float h) {
		const V3 out = unit(cross(right, kUp));
		b.tint = kBlueDoor;
		b.plaque(c, right, kUp, w, h, 0.7f);
		b.tint = { 0.11f, 0.15f, 0.205f, 0.6f, 0.0f, Plaster, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f };
		for (float a : { -0.5f, 0.5f })
			b.plaque(c + right * (a * (w - 1.0f)) + out * 0.7f, right, kUp, 1.0f, h, 0.35f);
		for (float z : { -0.47f, -0.16f, 0.15f, 0.47f })
			b.plaque(c + kUp * (z * h) + out * 0.7f, right, kUp, w - 2.0f, 0.8f, 0.3f);
	};
	leaf(front.at(11.0f, 13.2f, 0.2f), front.right, 19.0f, 26.0f);
	leaf(front.at(30.4f, 13.2f, 0.9f), front.right, 19.0f, 26.0f);
	leaf(front.at(68.4f, 13.2f, 0.2f), front.right, 19.6f, 26.0f);
	for (int i = 0; i < 4; ++i)
		leaf(back.at(10.8f + 19.4f * static_cast<float>(i), 13.2f, i & 1 ? 0.7f : 0.1f), back.right, 19.0f, 26.0f);
	b.tint = cast;
	auto beamAt = [&](float xa, float xb, float ya, float yb) { b.box(xa, xb, ya, yb, 26.4f, 31.8f, 0.5f); };
	beamAt(48.0f, 55.4f, -half - 0.6f, half + 0.6f);
	b.tint = kHazard;
	for (float a : { 38.6f, 60.0f })
		b.plaque(front.at(a, 13.0f), front.right, kUp, 2.0f, 26.0f, 0.5f);
	b.tint = girder; // the sign with its two lamps
	b.box(53.6f, 55.4f, -8.4f, 8.0f, 27.6f, 35.8f, 0.25f);
	b.tint = { 0.16f, 0.14f, 0.13f, 0.7f, 0.0f, Plaster };
	b.plaque({ 55.4f, -0.2f, 31.7f }, kOnFront, kUp, 14.4f, 6.4f, 0.15f);
	b.tint = cast;
	b.box(50.0f, 57.0f, -9.0f, 8.6f, 35.6f, 36.6f, 0.3f);
	signalLight(b, "LIGHTR", "LENSR", { 55.5f, -3.0f, 31.7f }, kFore, 1.9f, { 1.0f, 0.12f, 0.08f });
	signalLight(b, "LIGHTG", "LENSG", { 55.5f, 2.6f, 31.7f }, kFore, 1.9f, { 0.15f, 1.0f, 0.30f });
	// Behind: the lower house, its roof bowed down to the gate, girders at its sides.
	b.tint = cast;
	{
		std::vector<Ring> hood;
		for (float y : { -half - 0.8f, half + 0.8f })
			hood.push_back({ { -38.0f, y, 34.0f }, { -44.0f, y, 34.0f }, { -51.0f, y, 32.2f }, { -56.4f, y, 28.6f }, { -56.4f, y, 26.8f }, { -38.0f, y, 26.8f } });
		b.block(hood);
		b.tint = kStackSeam;
		repeat(b, { 0.0f, 10.2f, 0.0f }, 9);
		b.block({ { { -38.4f, -40.9f, 34.3f }, { -44.1f, -40.9f, 34.3f }, { -51.2f, -40.9f, 32.5f }, { -56.7f, -40.9f, 28.8f }, { -56.7f, -40.9f, 27.6f }, { -38.4f, -40.9f, 27.6f } }, { { -38.4f, -40.4f, 34.3f }, { -44.1f, -40.4f, 34.3f }, { -51.2f, -40.4f, 32.5f }, { -56.7f, -40.4f, 28.8f }, { -56.7f, -40.4f, 27.6f }, { -38.4f, -40.4f, 27.6f } } });
		b.use(girder);
	}
	const Pane pane = { 2.2f, 3.6f, 1, 0, girder, { 0.20f, 0.27f, 0.31f, 0.10f }, 0.7f };
	for (Facing f : { Left, Right })
	{
		const WallSide s = sideOf(f, -55.4f, x0, -half, half);
		glaze(b, s, grid({ 5.0f, 11.4f }, { 10.4f, 23.4f }), pane, 0x6u);
		b.tint = girder;
		b.plaque(s.at(8.2f, 14.6f), s.right, kUp, 16.4f, 1.2f, 0.5f);
	}
	// The wings: ribbed walls in white frames, small windows, the cornice bowed outwards.
	for (float k : { -1.0f, 1.0f })
	{
		const float ya = std::min(k * half, k * 61.0f), yb = std::max(k * half, k * 61.0f);
		b.tint = kPaleClad;
		b.loft({ rectAt(x0, x1, ya, yb, -0.2f), rectAt(x0, x1, ya, yb, 27.0f) }, false, false);
		b.tint = kGrimy;
		b.loft({ rectAt(x0 - 0.5f, x1 + 0.5f, ya - 0.5f, yb + 0.5f, -0.2f), rectAt(x0 - 0.5f, x1 + 0.5f, ya - 0.5f, yb + 0.5f, 1.4f), rectAt(x0, x1, ya, yb, 1.8f) }, false, false);
		b.tint = cast;
		const float ia = k > 0.0f ? ya : ya - 5.0f, ib = k > 0.0f ? yb + 5.0f : yb;
		auto rim = [&](float g, float z) { return rectAt(x0 - g * 0.5f, x1 + g * 0.55f, k > 0.0f ? ya : ya - g, k > 0.0f ? yb + g : yb, z); };
		b.loft({ rim(0.0f, 26.6f), rim(2.6f, 27.4f), rim(4.6f, 29.4f), rim(5.0f, 31.2f), rim(4.0f, 32.8f), rim(1.6f, 33.4f), rim(-2.6f, 33.2f) }, false, false);
		b.tint = kAirfieldGrey;
		b.tint.r = 0.40f; b.tint.g = 0.41f; b.tint.b = 0.385f;
		stripe(b, x0 + 1.0f, x1 - 1.0f, k > 0.0f ? ya : ya + 2.4f, k > 0.0f ? yb - 2.4f : yb, 33.25f);
		b.tint = kStackSeam;
		repeat(b, { 7.4f, 0.0f, 0.0f }, 13);
		b.box(x0 + 1.4f, x0 + 1.8f, k > 0.0f ? yb - 2.2f : ia + 0.9f, k > 0.0f ? ib - 0.9f : ya + 2.2f, 32.4f, 33.5f);
		b.use(girder);
		const WallSide out = k > 0.0f ? sideOf(Left, x0, x1, ya, yb) : sideOf(Right, x0, x1, ya, yb), fr = sideOf(Front, x0, x1, ya, yb), bk = sideOf(Back, x0, x1, ya, yb);
		for (float a : { 0.7f, 11.6f, 46.0f, 81.0f, out.width - 0.7f })
			b.plaque(out.at(a, 13.4f), out.right, kUp, 1.5f, 26.8f, 0.6f);
		b.plaque(out.at(out.width * 0.5f, 14.4f), out.right, kUp, out.width, 1.3f, 0.5f);
		glaze(b, out, grid({ 5.4f, 28.0f, 34.0f, 40.0f, 52.0f, 58.0f, 64.0f, 86.4f }, { 9.6f, 22.4f }), pane, k > 0.0f ? 0x5a93u : 0x8c2du, 0x2040u);
		for (const WallSide &s : { fr, bk })
		{
			b.tint = girder;
			b.plaque(s.at(s.width * 0.5f, 14.4f), s.right, kUp, s.width, 1.3f, 0.5f);
			for (float a : { 0.7f, s.width - 0.7f })
				b.plaque(s.at(a, 13.4f), s.right, kUp, 1.5f, 26.8f, 0.6f);
			glaze(b, s, grid({ 6.2f, 14.0f }, { 9.6f, 22.4f }), pane, k > 0.0f ? 0x9u : 0x2u);
		}
		// On them: two long ventilators, a round one, a floodlight at the front corner.
		const float m = 50.6f * k;
		for (float x : { 35.6f, -25.4f })
		{
			b.tint = kGunmetal;
			b.box(x - 7.8f, x + 7.8f, m - 3.4f, m + 3.4f, 33.2f, 33.9f, 0.15f);
			b.tint = kGreyCase;
			b.box(x - 6.0f, x + 6.0f, m - 1.6f, m + 1.6f, 33.8f, 36.0f, 0.3f);
			b.tint = { 0.30f, 0.36f, 0.30f, 0.6f, 0.1f, Smooth };
			b.louvre({ x, m, 36.0f }, kFore, kLeft, 11.0f, 2.2f, 6, 0.3f);
		}
		b.tint = { 0.40f, 0.40f, 0.42f, 0.4f, 0.5f, Smooth };
		b.turned({ 17.0f, m, 33.0f }, { 17.0f, m, 41.0f }, { { 0.0f, 3.2f }, { 0.45f, 3.2f }, { 0.5f, 2.5f }, { 0.6f, 2.5f }, { 0.62f, 3.0f }, { 0.86f, 2.8f }, { 0.88f, 1.4f }, { 1.0f, 1.2f } }, 12);
		const char *const name = k > 0.0f ? "FLOODPOSTR" : "FLOODPOSTL";
		const Aside aside(b);
		b.on(name, name);
		b.tint = kIron;
		b.turned({ 48.6f, 50.7f * k, 33.0f }, { 48.6f, 50.7f * k, 36.6f }, { { 0.0f, 0.9f }, { 0.1f, 0.4f }, { 1.0f, 0.4f } }, 6);
		b.aim({ 49.2f, 50.7f * k, 37.2f }, -18.0f, 0.0f);
		b.box(-1.0f, 1.2f, -1.6f, 1.6f, -1.2f, 1.2f, 0.3f);
		b.tint = kLamp;
		b.plaque({ 1.2f, 0.0f, 0.0f }, kOnFront, kUp, 2.6f, 1.8f, 0.08f);
		lit(b, { 1.3f, 0.0f, 0.0f }, kOnFront, kUp, 2.6f, 1.8f);
		b.level();
	}

	for (float k : { -1.0f, 1.0f })
	{
		const float ya = std::min(k * (half + 0.5f), k * 61.0f), yb = std::max(k * (half + 0.5f), k * 61.0f);
		teamBand(b, k > 0.0f ? rect(x0 - 2.0f, x1 + 2.0f, ya, yb + 4.4f) : rect(x0 - 2.0f, x1 + 2.0f, ya - 4.4f, yb), 29.4f, 2.0f, 1.0f);
		sandbags(b, { -10.0f, 58.4f * k, 33.3f }, { 23.0f, 58.4f * k, 33.3f });
		sandbags(b, { 56.4f, 32.0f * k, 0.0f }, { 56.4f, 60.0f * k, 0.0f });
		sandbags(b, { -8.0f, 66.4f * k, 0.0f }, { 24.0f, 66.4f * k, 0.0f });
		coils(b, { { -36.0f, 62.4f * k, 33.3f }, { 50.0f, 62.4f * k, 33.3f } });
		coils(b, { { 26.0f, 66.4f * k, 0.2f }, { 50.0f, 66.4f * k, 0.2f } });
	}
	sandbags(b, { -59.0f, 15.0f, 0.0f }, { -59.0f, 39.0f, 0.0f });
	coils(b, { { -59.4f, -38.0f, 0.2f }, { -59.4f, 12.0f, 0.2f } });
	flagOfTheirs(b, { 0.0f, 0.1f, 46.8f });
}

const Tint kBunkerClay = { 0.575f, 0.575f, 0.47f, 0.92f, 0.0f, Concrete }, kBunkerDark = { 0.42f, 0.395f, 0.285f, 0.92f, 0.0f, Plaster }, kFlagstones = { 0.56f, 0.55f, 0.47f, 0.9f, 0.0f, Ground };
// A leaf of iron sheet in a frame with a cross of flat bars. at: the middle of its foot.
void crossedLeaf(Builder &b, V3 at, V3 right, float w, float h, Tint iron, Tint cross_)
{
	const V3 out = unit(cross(right, kUp)), c = at + kUp * (h * 0.5f);
	b.tint = iron;
	b.plaque(c, right, kUp, w, h, 0.35f);
	b.plaque(c, right * -1.0f, kUp, w, h, 0.35f);
	b.tint = cross_;
	for (V3 r : { right, right * -1.0f })
	{
		const V3 o = c + unit(cross(r, kUp)) * 0.35f;
		for (float k : { -1.0f, 1.0f })
		{
			b.plaque(o + r * (k * (w - 0.7f) * 0.5f), r, kUp, 0.7f, h, 0.25f);
			b.plaque(o + kUp * (k * (h - 0.7f) * 0.5f), r, kUp, w, 0.7f, 0.25f);
			const V3 way = unit(r * (w - 1.0f) + kUp * (k * (h - 1.0f)));
			b.plaque(o, way, cross(unit(cross(r, kUp)), way), std::sqrt((w - 1.0f) * (w - 1.0f) + (h - 1.0f) * (h - 1.0f)), 0.6f, 0.2f);
		}
	}
	(void)out;
}
// A shelter of clay under a barrel vault, open in front, a porch at its side, a screen behind the back door.
void vaultShelter(Builder &b)
{
	begin(b);
	b.gives(-32.0f, -18.0f, 13.0f);
	b.gives(14.0f, 20.0f, 11.0f);
	const float x0 = -35.0f, x1 = 35.0f;
	auto section = [&](float x, float half, float h, float g) {
		Ring r;
		for (int i = 0; i <= 12; ++i)
		{
			const float a = 3.1415927f * static_cast<float>(i) / 12.0f;
			r.push_back({ x, (half + g) * std::copysign(std::pow(std::fabs(std::cos(a)), 0.78f), std::cos(a)), (h + g) * std::pow(std::sin(a) + 1e-6f, 0.72f) });
		}
		return r;
	};
	b.tint = kBunkerClay; // rounded where it ends
	{
		std::vector<Ring> hood = { section(x0, 20.8f, 20.6f, 0.0f), section(x0 + 1.6f, 21.7f, 21.7f, 0.0f), section(x0 + 4.0f, 22.0f, 22.1f, 0.0f), section(-12.0f, 22.0f, 22.1f, 0.0f), section(12.0f, 22.0f, 22.1f, 0.0f), section(x1 - 3.0f, 22.0f, 22.1f, 0.0f), section(x1 - 0.6f, 21.6f, 21.6f, 0.0f), section(x1, 20.8f, 20.8f, 0.0f) };
		b.skin(hood, true, false, 0.7f);
	}
	auto mouth = [&](float x, float half, float h, float thick, float in, Tint dark) { // the thickness of the shell, and the dark within
		const Ring outer = section(x, half, h, 0.0f), inner = section(x, half - thick, h - thick, 0.0f), deep = section(x - in, half - thick, h - thick, 0.0f);
		const bool was = b.loose;
		b.loose = true; // (or it would darken the outside, where that is rounded)
		b.tint = kBunkerDark;
		++b.shape;
		for (size_t i = 0; i + 1 < outer.size(); ++i)
		{
			b.face({ outer[i], outer[i + 1], inner[i + 1], inner[i] });
			b.face({ inner[i], inner[i + 1], deep[i + 1], deep[i] });
		}
		b.tint = dark;
		++b.shape;
		b.face(deep);
		b.loose = was;
	};
	mouth(x1, 20.8f, 20.8f, 3.0f, 60.0f, { 0.30f, 0.285f, 0.21f, 0.9f, 0.0f, Plaster });
	b.tint = kFlagstones; // the floor runs out in front
	b.plate({ { -26.0f, -17.6f }, { 41.0f, -17.6f }, { 49.0f, -12.0f }, { 49.0f, 12.0f }, { 41.0f, 17.6f }, { -26.0f, 17.6f } }, -0.2f, 0.5f, 0.2f);
	shining(b, kHallLight, [&] { stripe(b, -25.0f, 34.0f, -16.4f, 16.4f, 0.62f); });
	b.tint = { 0.20f, 0.19f, 0.16f, 0.95f, 0.0f, Marking, 0.50f, 0.49f, 0.42f }; // oil on it
	for (float y : { -5.0f, 4.0f })
		stripe(b, 6.0f, 46.0f, y - 1.2f, y + 1.2f, 0.6f);
	b.loose = true;
	pallet(b, { 23.0f, -11.4f, 0.5f }, 4.0f);
	pallet(b, { 12.0f, 10.8f, 0.5f }, -12.0f, true);
	drumsAt(b, { { 30.6f, 13.6f, 0.5f }, { 27.0f, 14.0f, 0.5f }, { 28.6f, 10.6f, 0.5f }, { 31.0f, -14.0f, 0.5f } }, kDrumRed);
	b.loose = false;
	b.tint = kBunkerDark; // ribs and seams of the shell, patches
	for (float x : { -20.0f, 0.0f, 20.0f })
		b.skin({ section(x - 0.7f, 22.0f, 22.1f, 0.28f), section(x + 0.7f, 22.0f, 22.1f, 0.28f) }, false, false, 0.6f);
	b.tint = kGrimy;
	for (float k : { -1.0f, 1.0f })
		b.box(x0 + 1.0f, x1 - 1.0f, std::min(k * 21.0f, k * 22.6f), std::max(k * 21.0f, k * 22.6f), -0.2f, 2.0f, 0.3f);
	// The porch on the left with two doors.
	b.tint = kBunkerClay;
	b.block({ { { -27.4f, 21.8f, -0.2f }, { -14.6f, 21.8f, -0.2f }, { -14.6f, 19.8f, 13.0f }, { -27.4f, 19.8f, 13.0f } }, { { -26.6f, 31.0f, -0.2f }, { -15.2f, 31.0f, -0.2f }, { -15.2f, 31.0f, 9.0f }, { -26.6f, 31.0f, 9.0f } } });
	const Tint ice = { 0.46f, 0.56f, 0.56f, 0.6f, 0.0f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.35f }, teal = { 0.14f, 0.24f, 0.25f, 0.6f, 0.0f, Plaster };
	crossedLeaf(b, { -23.3f, 31.2f, 0.2f }, kOnLeft, 4.6f, 7.4f, ice, teal);
	crossedLeaf(b, { -18.4f, 31.2f, 0.2f }, kOnLeft, 4.6f, 7.4f, ice, teal);
	b.tint = kIron;
	b.box(-22.0f, -19.8f, 31.0f, 32.6f, 8.2f, 9.0f, 0.15f);
	lit(b, { -20.9f, 32.62f, 8.6f }, kOnLeft, kUp, 1.8f, 0.6f);
	// Behind: a low passage, a wall round the corner that keeps the blast out.
	b.tint = kBunkerClay;
	auto small = [&](float x) { Ring r = section(x, 6.4f, 9.2f, 0.0f); return r; };
	b.skin({ small(-41.4f), small(x0 + 2.0f) }, false, false, 0.7f);
	{
		const Ring a = section(-41.4f, 6.4f, 9.2f, 0.0f), c = section(-41.4f, 5.2f, 8.0f, 0.0f), d = section(-37.0f, 5.2f, 8.0f, 0.0f);
		b.tint = kBunkerDark;
		++b.shape;
		for (size_t i = 0; i + 1 < a.size(); ++i)
		{
			b.face({ a[i + 1], a[i], c[i], c[i + 1] });
			b.face({ c[i + 1], c[i], d[i], d[i + 1] });
		}
		b.tint = kBore;
		++b.shape;
		b.face(Ring(d.rbegin(), d.rend()));
	}
	b.tint = kBunkerClay;
	b.box(-48.8f, -46.8f, -9.6f, 11.0f, -0.2f, 9.2f, 0.25f);
	b.box(-47.0f, -36.0f, -11.2f, -9.2f, -0.2f, 9.2f, 0.25f);
	b.tint = kGreyCase;
	b.turned({ -10.0f, 0.0f, 21.6f }, { -10.0f, 0.0f, 25.0f }, { { 0.0f, 1.0f }, { 0.6f, 1.0f }, { 0.62f, 1.9f }, { 0.8f, 1.9f }, { 1.0f, 0.4f } }, 8);
	b.turned({ 14.0f, 0.0f, 21.6f }, { 14.0f, 0.0f, 25.0f }, { { 0.0f, 1.0f }, { 0.6f, 1.0f }, { 0.62f, 1.9f }, { 0.8f, 1.9f }, { 1.0f, 0.4f } }, 8);

	{
		const ByMen men(b);
		b.tint = kTeam;
		b.skin({ section(x1 - 5.4f, 22.0f, 22.1f, 0.5f), section(x1 - 2.4f, 22.0f, 22.1f, 0.5f) }, false, false, 0.6f);
		b.skin({ section(x0 + 4.4f, 22.0f, 22.1f, 0.5f), section(x0 + 7.4f, 22.0f, 22.1f, 0.5f) }, false, false, 0.6f);
	}
	sandbags(b, { 38.0f, -21.0f, 0.4f }, { 38.0f, -7.0f, 0.4f });
	sandbags(b, { 38.0f, 7.0f, 0.4f }, { 38.0f, 22.0f, 0.4f });
	sandbags(b, { -9.0f, 25.0f, 0.0f }, { 12.0f, 25.0f, 0.0f });
	sandbags(b, { -41.4f, -8.0f, 0.0f }, { -41.4f, 10.0f, 0.0f }, 2);
	coils(b, { { -46.0f, 13.0f, 0.2f }, { -36.0f, 13.0f, 0.2f } });
	coils(b, { { -9.0f, 33.6f, 0.2f }, { 30.0f, 33.6f, 0.2f } });
	flagOfTheirs(b, { -19.5f, 22.1f, 13.6f });
}
// The other kind, cast with straight flanks; its four leaves stand open.
void slantShelter(Builder &b)
{
	begin(b);
	b.gives(-18.0f, 24.0f, 12.0f);
	b.gives(12.0f, -24.0f, 11.0f);
	const float x0 = -22.4f, x1 = 22.0f, foot = 35.0f, top = 19.4f, h = 24.4f;
	auto end = [&](float x, float g, float down) { return Ring{ { x, -foot + g, -0.2f }, { x, foot - g, -0.2f }, { x, top - g * 0.6f, h - down }, { x, -top + g * 0.6f, h - down } }; };
	b.tint = kBunkerClay;
	b.block({ end(x0, 0.0f, 0.0f), end(x1, 0.0f, 0.0f) }, true, false);
	const Ring outer = end(x1, 0.0f, 0.0f), inner = end(x1, 7.0f, 5.6f), deep = end(x1 - 36.0f, 7.0f, 5.6f);
	b.tint = kBunkerClay;
	++b.shape;
	for (size_t i = 1; i < 4; ++i)
		b.face({ outer[i], outer[(i + 1) % 4], inner[(i + 1) % 4], inner[i] });
	b.tint = { 0.34f, 0.32f, 0.24f, 0.9f, 0.0f, Plaster };
	++b.shape;
	for (size_t i = 1; i < 4; ++i)
		b.face({ inner[i], inner[(i + 1) % 4], deep[(i + 1) % 4], deep[i] });
	++b.shape;
	b.face(deep);
	b.tint = kFlagstones;
	b.plate({ { -14.0f, -27.6f }, { x1, -27.6f }, { x1 + 0.6f, -34.0f }, { 35.0f, -24.0f }, { 35.0f, 24.0f }, { x1 + 0.6f, 34.0f }, { x1, 27.6f }, { -14.0f, 27.6f } }, -0.2f, 0.5f, 0.2f);
	shining(b, kHallLight, [&] { stripe(b, -13.0f, 21.0f, -26.0f, 26.0f, 0.62f); });
	b.tint = { 0.22f, 0.21f, 0.18f, 0.95f, 0.0f, Marking, 0.50f, 0.49f, 0.42f };
	for (float y : { -10.0f, -3.4f, 5.0f, 11.6f })
		stripe(b, 4.0f, 34.0f, y - 1.3f, y + 1.3f, 0.6f);
	b.tint = kBunkerDark; // the joints of its casting, standing out
	for (float x : { -11.0f, 0.4f, 11.6f })
		b.block({ { { x - 0.5f, -foot - 0.1f, -0.2f }, { x - 0.5f, foot + 0.1f, -0.2f }, { x - 0.5f, top + 0.15f, h + 0.25f }, { x - 0.5f, -top - 0.15f, h + 0.25f } }, { { x + 0.5f, -foot - 0.1f, -0.2f }, { x + 0.5f, foot + 0.1f, -0.2f }, { x + 0.5f, top + 0.15f, h + 0.25f }, { x + 0.5f, -top - 0.15f, h + 0.25f } } });
	b.tint = kGrimy;
	for (float k : { -1.0f, 1.0f })
		b.box(x0 - 0.4f, x1 - 0.2f, std::min(k * 33.4f, k * 36.0f), std::max(k * 33.4f, k * 36.0f), -0.2f, 1.8f, 0.3f);
	const Tint sheetIron = { 0.46f, 0.47f, 0.52f, 0.55f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.45f }, black = { 0.10f, 0.10f, 0.115f, 0.6f, 0.0f, Plaster };
	for (float k : { -1.0f, 1.0f })
	{
		crossedLeaf(b, { x1 + 1.0f, 19.4f * k, 0.6f }, kOnFront, 9.6f, 18.2f, sheetIron, black);
		crossedLeaf(b, { x1 + 1.4f, 28.4f * k, 0.6f }, kOnFront, 7.6f, 9.4f, sheetIron, black);
	}
	b.tint = kIron; // the rail they hang on
	b.box(x1 + 0.2f, x1 + 1.8f, -25.0f, 25.0f, 18.7f, 19.8f, 0.15f);
	for (float y : { -9.0f, 9.0f })
	{
		b.tint = kIron;
		b.box(x1 - 0.2f, x1 + 1.6f, y - 1.0f, y + 1.0f, 21.4f, 22.6f, 0.2f);
		lit(b, { x1 + 1.62f, y, 22.0f }, kOnFront, kUp, 1.8f, 0.9f);
	}
	pallet(b, { -4.0f, -19.0f, 0.5f }, 6.0f);
	pallet(b, { -8.0f, 18.0f, 0.5f }, -16.0f, true);
	drumsAt(b, { { 8.0f, 22.0f, 0.5f }, { 4.4f, 22.6f, 0.5f }, { 6.0f, 19.0f, 0.5f } }, kDrumBrown);
	vent(b, -12.0f, 8.0f, h - 0.1f, 6.0f, 5.0f);
	b.tint = kGreyCase;
	for (float y : { -9.0f, -3.0f })
		b.turned({ -14.0f, y, h - 0.2f }, { -14.0f, y, h + 3.4f }, { { 0.0f, 1.0f }, { 0.6f, 1.0f }, { 0.62f, 1.9f }, { 0.8f, 1.9f }, { 1.0f, 0.4f } }, 8);

	teamBand(b, rect(x0 - 0.2f, x1 + 0.2f, -top - 0.4f, top + 0.4f), h - 1.6f, 2.0f, 0.7f);
	sandbags(b, { 19.0f, -12.0f, h }, { 19.0f, 13.0f, h });
	sandbags(b, { -19.0f, -12.0f, h }, { -19.0f, 13.0f, h });
	sandbags(b, { -13.0f, 17.0f, h }, { 13.0f, 17.0f, h });
	sandbags(b, { -13.0f, -17.0f, h }, { 13.0f, -17.0f, h });
	sandbags(b, { 26.4f, -34.0f, 0.4f }, { 26.4f, -10.0f, 0.4f });
	sandbags(b, { 26.4f, 8.0f, 0.4f }, { 26.4f, 33.0f, 0.4f });
	flagOfTheirs(b, { 0.3f, -0.9f, 24.4f });
}

// A garage of the old town: rough stone and arches below, green plaster and tall sashes above, a frieze of tiles.
void archGarage(Builder &b)
{
	begin(b);
	b.gives(20.0f, -14.0f, 11.0f);
	b.gives(-18.0f, 26.0f, 11.0f);
	const float x0 = -19.0f, x1 = 19.2f, y0 = -14.8f, y1 = 29.2f, top = 32.0f;
	const Line plan = rect(x0, x1, y0, y1);
	const Tint rough = { 0.60f, 0.54f, 0.36f, 0.92f, 0.0f, Stone, 0.24f, 0.21f, 0.14f }, green = { 0.20f, 0.38f, 0.215f, 0.85f, 0.0f, Plaster, 0.30f, 0.27f, 0.21f, 1.0f }, bone = { 0.60f, 0.575f, 0.53f, 0.9f, 0.0f, Plaster }, dressed = { 0.60f, 0.52f, 0.29f, 0.85f, 0.0f, Plaster }, cream = { 0.66f, 0.63f, 0.51f, 0.8f, 0.0f, Plaster }, maroon = { 0.36f, 0.06f, 0.075f, 0.6f, 0.0f, Plaster }, straw = { 0.78f, 0.66f, 0.29f, 0.6f, 0.0f, Plaster };
	const WallSide front = sideOf(Front, x0, x1, y0, y1), left = sideOf(Left, x0, x1, y0, y1), back = sideOf(Back, x0, x1, y0, y1), right = sideOf(Right, x0, x1, y0, y1);
	b.tint = rough;
	gateWall(b, front, -0.2f, 15.0f, 27.0f, 40.4f, 9.4f);
	for (const WallSide &s : { left, back })
		wallShape(b, s, { { 0.0f, -0.2f }, { s.width, -0.2f }, { s.width, 15.0f }, { 0.0f, 15.0f } });
	b.tint = green;
	for (const WallSide &s : { front, left, back })
		wallShape(b, s, { { 0.0f, 14.6f }, { s.width, 14.6f }, { s.width, 27.8f }, { 0.0f, 27.8f } });
	b.tint = bone;
	wallShape(b, right, { { 0.0f, -0.2f }, { right.width, -0.2f }, { right.width, 28.0f }, { 0.0f, 28.0f } });
	runs(b, right, { { 27.4f, 27.6f }, { 35.4f, 27.6f }, { 5.4f, 27.6f } }, 3.4f, 17.0f, { 0.42f, 0.27f, 0.15f, 0.9f, 0.0f, Marking, 0.55f, 0.52f, 0.46f });
	b.tint = bone; // corner posts, the beam over the windows, a white moulding between the storeys
	for (float x : { x0, x1 })
		for (float y : { y0, y1 })
			b.box(x - (x > 0.0f ? 1.6f : 0.6f), x + (x > 0.0f ? 0.6f : 1.6f), y - (y > 0.0f ? 1.6f : 0.6f), y + (y > 0.0f ? 0.6f : 1.6f), -0.2f, 28.4f);
	b.loft({ flat(plan, 25.8f), flat(grown(plan, 0.6f), 26.0f), flat(grown(plan, 0.6f), 28.4f) }, false, false);
	b.tint = kWhiteFrame;
	for (const WallSide &s : { front, left, back })
		b.plaque(s.at(s.width * 0.5f, 14.8f), s.right, kUp, s.width - 3.0f, 1.0f, 0.7f, 0.15f);
	// The frieze: tiles set cornerwise, a pale square in each; cream coping; the sunk roof.
	b.tint = cream;
	b.loft({ flat(plan, 28.0f), flat(grown(plan, 0.7f), 28.2f), flat(grown(plan, 0.7f), top - 0.4f), flat(grown(plan, 1.0f), top - 0.3f), flat(grown(plan, 1.0f), top + 0.3f), flat(grown(plan, -1.2f), top + 0.3f), flat(grown(plan, -1.2f), top - 3.0f) }, false, false);
	b.tint = kMossRoof;
	stripe(b, x0 + 1.1f, x1 - 1.1f, y0 + 1.1f, y1 - 1.1f, top - 2.9f);
	for (int i = 0; i < 4; ++i)
	{
		const WallSide s = sideOf(static_cast<Facing>(i), x0, x1, y0, y1), in = { s.at(s.width, 0.0f, -1.2f), s.right * -1.0f, s.width };
		const int n = static_cast<int>(std::lround(s.width / 3.3f));
		const float step = s.width / static_cast<float>(n);
		for (int k = 0; k < 2; ++k)
		{
			const WallSide &w = k ? in : s;
			const float z = k ? top - 1.2f : top - 2.1f, o = k ? 0.0f : 0.7f, size = k ? 0.62f : 1.0f;
			repeat(b, w.right * step, n);
			b.tint = maroon;
			b.plaque(w.at(step * 0.5f, z, o), w.right, kUp, { { -1.6f, -0.7f * size }, { -0.7f, -1.6f * size }, { 0.7f, -1.6f * size }, { 1.6f, -0.7f * size }, { 1.6f, 0.7f * size }, { 0.7f, 1.6f * size }, { -0.7f, 1.6f * size }, { -1.6f, 0.7f * size } }, 0.15f);
			b.tint = straw;
			b.plaque(w.at(step * 0.5f, z, o + 0.15f), w.right, kUp, 1.5f, 1.4f * size, 0.1f);
		}
		b.use(cream);
	}
	// Arches: walled up on two sides, two shutters in front, one half open.
	auto arches = [&](const WallSide &s, int n) {
		const float bay = (s.width - 3.2f) / static_cast<float>(n), w = bay * 0.5f - 1.6f;
		repeat(b, s.right * bay, n);
		const V3 o = s.at(1.6f + bay * 0.5f, 0.0f);
		Line hole = { { -w, 0.0f }, { w, 0.0f } }, rim = { { w, 0.0f }, { w + 1.5f, 0.0f } };
		for (int k = 0; k <= 8; ++k)
		{
			const float a = 3.1415927f * static_cast<float>(k) / 8.0f;
			hole.push_back({ w * std::cos(a), 7.6f + 4.6f * std::sin(a) });
			rim.push_back({ (w + 1.5f) * std::cos(a), 7.6f + 6.0f * std::sin(a) });
		}
		rim.push_back({ -w - 1.5f, 0.0f });
		rim.push_back({ -w, 0.0f });
		for (int k = 8; k >= 0; --k)
			rim.push_back(hole[static_cast<size_t>(k) + 2u]);
		b.tint = { 0.44f, 0.40f, 0.29f, 0.92f, 0.0f, Stone, 0.13f, 0.12f, 0.085f };
		Ring dark;
		for (P2 p : hole)
			dark.push_back(o + s.right * p.x + kUp * p.y + s.out() * 0.08f);
		++b.shape;
		b.face(dark);
		b.tint = dressed;
		b.plaque(o, s.right, kUp, rim, 0.75f);
		b.plaque(o + kUp * 13.0f + s.out() * 0.7f, s.right, kUp, { { -0.8f, -1.2f }, { 0.8f, -1.2f }, { 1.2f, 1.0f }, { -1.2f, 1.0f } }, 0.35f);
		b.plaque(o + kUp * 7.6f + s.right * (w + 0.8f) + s.out() * 0.7f, s.right, kUp, 2.0f, 0.9f, 0.3f);
		b.plaque(o + kUp * 7.6f - s.right * (w + 0.8f) + s.out() * 0.7f, s.right, kUp, 2.0f, 0.9f, 0.3f);
		b.use(dressed);
	};
	arches(left, 3);
	arches(back, 4);
	inside(b, front, 27.0f, 40.4f, 0.1f, 9.4f, 22.0f, { 0.42f, 0.40f, 0.35f, 0.9f, 0.0f, Plaster });
	drumsAt(b, { { 15.6f, 14.8f, 0.2f }, { 12.0f, 14.6f, 0.2f } }, kDrumBlue);
	pallet(b, { 11.0f, 20.4f, 0.2f }, 16.0f);
	b.use(kBlackFrame);
	for (float a : { 33.7f, 14.0f })
	{
		const float w = a < 20.0f ? 19.4f : 13.8f;
		b.tint = kBlackFrame;
		b.plaque(front.at(a, 11.4f), front.right, kUp, w + 1.0f, 2.4f, 0.9f);
	}
	shutter(b, front.at(14.0f, 0.1f, 0.1f), front.right, 18.0f, 10.4f, kGreyCase);
	b.tint = kGreyCase; // the other, rolled up most of the way
	repeat(b, kUp * 1.15f, 2);
	b.plaque(front.at(33.7f, 8.7f, 0.05f), front.right, kUp, 13.2f, 1.0f, 0.35f, 0.1f);
	b.use(green);
	// Tall windows of many panes, a lantern of light behind some.
	const Pane sash = { 8.0f, 7.6f, 4, 1, kWhiteFrame, { 0.115f, 0.115f, 0.125f, 0.10f }, 0.5f };
	const Spots fSash = { { 8.6f, 20.4f }, { 22.0f, 20.4f }, { 35.4f, 20.4f } }, lSash = { { 6.8f, 20.4f }, { 19.1f, 20.4f }, { 31.4f, 20.4f } };
	glaze(b, front, fSash, sash, 0x5u, 0x2u);
	glaze(b, left, lSash, sash, 0x3u, 0x4u);
	glaze(b, back, fSash, sash, 0x6u, 0x1u);
	nailed(b, front, fSash, 8.0f, 7.6f, 0x3u);
	nailed(b, left, lSash, 8.0f, 7.6f, 0x6u);
	b.tint = { 0.40f, 0.08f, 0.06f, 0.7f, 0.0f, Plaster }; // pots of flowers and an old notice
	b.plaque(front.at(41.6f, 17.4f), front.right, kUp, 1.6f, 2.6f, 0.25f);
	b.plaque(left.at(36.0f, 17.0f), left.right, kUp, 1.4f, 2.4f, 0.25f);
	// The lean-to at the right: green boards, a roof of rusting iron, a small door.
	const float sx0 = -14.8f, sx1 = 3.6f, sy = -29.8f;
	b.tint = { 0.17f, 0.30f, 0.18f, 0.85f, 0.0f, Plaster, 0.23f, 0.23f, 0.17f, 1.0f };
	b.block({ { { sx0, y0 + 1.0f, -0.2f }, { sx1, y0 + 1.0f, -0.2f }, { sx1, y0 + 1.0f, 17.0f }, { sx0, y0 + 1.0f, 17.0f } }, { { sx0, sy, -0.2f }, { sx1, sy, -0.2f }, { sx1, sy, 9.6f }, { sx0, sy, 9.6f } } });
	leanTo(b, { -5.6f, sy - 0.9f, 9.2f }, { -5.6f, y0 - 0.1f, 17.4f }, kFore, 20.0f, { 0.44f, 0.45f, 0.42f, 0.6f, 0.2f, Scrap, 0.30f, 0.20f, 0.14f }, 0.5f);
	door(b, { -5.6f, sy, 0.0f }, kFore, 3.6f, 7.0f, { 0.12f, 0.115f, 0.16f, 0.7f, 0.0f, Wood });
	drumsAt(b, { { 6.4f, -18.0f, 0.0f }, { 6.2f, -21.8f, 0.0f } }, kDrumBrown);
	// The hut on the roof.
	b.tint = { 0.62f, 0.63f, 0.60f, 0.9f, 0.0f, Plaster, 0.27f, 0.28f, 0.27f, 0.7f };
	b.box(-15.4f, -3.4f, 13.4f, 24.0f, 28.8f, 38.0f, 0.3f);
	b.tint = kWhiteFrame;
	b.box(-15.9f, -2.9f, 12.9f, 24.5f, 28.8f, 30.2f, 0.2f);
	b.tint = kGrille;
	b.louvre({ -11.4f, 20.4f, 38.0f }, kFore, kLeft, 5.0f, 4.8f, 5, 0.25f);
	door(b, { -3.4f, 18.8f, 30.0f }, kOnFront, 3.0f, 6.0f, kGreyCase);
	fans(b, { 14.0f, -9.0f, 29.1f }, kLeft, 2, 4.2f, 3.0f, kGreyCase);

	teamBand(b, grown(plan, 0.6f), 26.0f, 1.9f, 1.0f);
	const float z = top - 2.9f;
	sandbags(b, { 14.6f, 2.0f, z }, { 14.6f, 24.0f, z });
	sandbags(b, { -10.0f, -11.4f, z }, { 9.0f, -11.4f, z });
	sandbags(b, { x1 + 3.4f, 4.0f, 0.0f }, { x1 + 3.4f, 28.0f, 0.0f });
	sandbags(b, { -16.0f, y1 + 2.4f, 0.0f }, { 15.0f, y1 + 2.4f, 0.0f });
	sandbags(b, { x0 - 2.4f, -8.0f, 0.0f }, { x0 - 2.4f, 24.0f, 0.0f });
	coils(b, ringOf(grown(plan, -0.2f), top + 0.3f), 3.4f);
	flagOfTheirs(b, { -3.4f, 17.0f, 38.4f });
}

// ---- Warehouses, a barn, and stern houses of the state ----

// The top of a house of any plan: a moulded cornice from z0 to z1, its coping, the roof sunk behind it.
void crowned(Builder &b, const Line &plan, float z0, float z1, float out, float in, Tint trim, Tint roof, float sink = 2.0f)
{
	b.tint = trim;
	const float h = z1 - z0;
	b.loft({ flat(plan, z0), flat(grown(plan, out * 0.45f), z0 + h * 0.4f), flat(grown(plan, out), z0 + h * 0.58f), flat(grown(plan, out), z1), flat(grown(plan, -in), z1), flat(grown(plan, -in), z1 - sink) }, false, false);
	b.tint = roof;
	++b.shape;
	b.face(flat(grown(plan, -in), z1 - sink));
}
// A band round a house, thick by out.
void course(Builder &b, const Line &plan, float z0, float z1, float out, Tint stone)
{
	b.tint = stone;
	b.loft({ flat(plan, z0), flat(grown(plan, out), z0 + 0.05f), flat(grown(plan, out), z1 - 0.05f), flat(plan, z1) }, false, false);
}
// The outline of a window with a round head: w wide, h high to the spring, the head rising by rise. (from its foot)
Line rounded(float w, float h, float rise, int n = 6)
{
	Line l = { { -w * 0.5f, 0.0f }, { w * 0.5f, 0.0f } };
	for (int i = 0; i <= n; ++i)
	{
		const float a = 3.1415927f * static_cast<float>(i) / static_cast<float>(n);
		l.push_back({ w * 0.5f * std::cos(a), h + rise * std::sin(a) });
	}
	return l;
}
struct Arched { float w, h, rise, rim; int posts; Tint stone, glass; };
// Windows with round heads in a frame of stone. The points are their feet.
void archedWindows(Builder &b, const WallSide &s, const Spots &at, const Arched &a, uint32_t lamps)
{
	const V3 o = s.at(at[0].x, at[0].y), out = s.out();
	put(b, s, at);
	b.tint = a.stone;
	b.plaque(o - kUp * (a.rim * 0.4f), s.right, kUp, rounded(a.w + a.rim * 2.0f, a.h + a.rim * 0.4f, a.rise + a.rim), 0.5f);
	b.plaque(o - kUp * (a.rim * 0.5f), s.right, kUp, a.w + a.rim * 2.8f, a.rim * 0.9f, 0.95f);
	b.tint = a.glass;
	b.plaque(o + out * 0.5f, s.right, kUp, rounded(a.w, a.h, a.rise), 0.04f);
	b.tint = a.stone;
	for (int i = 1; i <= a.posts; ++i)
		b.plaque(o + out * 0.54f + kUp * ((a.h + a.rise * 0.8f) * 0.5f) + s.right * (a.w * (static_cast<float>(i) / static_cast<float>(a.posts + 1) - 0.5f)), s.right, kUp, 0.4f, a.h + a.rise * 0.8f, 0.2f);
	put(b, s, at, lamps);
	if (!b.stamps.empty())
		lit(b, o + out * 0.56f + kUp * (a.h * 0.5f), s.right, kUp, a.w * 0.96f, a.h * 0.97f);
	b.use(a.stone);
}

const Tint kOchreBrick = { 0.47f, 0.325f, 0.125f, 0.85f, 0.0f, Brick, 0.30f, 0.19f, 0.075f }, kYellowStone = { 0.55f, 0.465f, 0.25f, 0.85f, 0.0f, Concrete }, kPier = { 0.225f, 0.145f, 0.085f, 0.85f, 0.0f, Brick, 0.14f, 0.09f, 0.055f }, kDressed = { 0.76f, 0.66f, 0.42f, 0.8f, 0.0f, Plaster }, kCoping = { 0.505f, 0.51f, 0.50f, 0.85f, 0.0f, Concrete }, kAshRoof = { 0.44f, 0.41f, 0.39f, 0.95f, 0.0f, Concrete }, kLilac = { 0.33f, 0.325f, 0.41f, 0.12f };
// An old mill of ochre brick, piers between its bays, triple windows in pale stone; a tall front and a lower house behind.
void oldMill(Builder &b)
{
	begin(b);
	b.gives(50.0f, -14.0f, 19.0f);
	b.gives(-50.0f, 10.0f, 19.0f);
	const Line tall = rect(4.6f, 64.4f, -24.4f, 32.2f), low = rect(-69.6f, 5.6f, -24.4f, 20.2f);
	b.tint = kOchreBrick;
	b.loft({ flat(tall, -0.2f), flat(tall, 48.4f) }, false, false);
	b.loft({ flat(low, -0.2f), flat(low, 36.8f) }, false, false);
	crowned(b, tall, 47.6f, 52.0f, 1.6f, 3.4f, kCoping, kAshRoof);
	crowned(b, rect(-69.6f, 3.2f, -24.4f, 20.2f), 36.2f, 40.6f, 1.6f, 3.4f, kCoping, kAshRoof);
	for (const Line &p : { tall, low }) // the plinth, sloping on top
	{
		b.tint = kCoping;
		b.loft({ flat(grown(p, 1.6f), -0.2f), flat(grown(p, 1.6f), 5.4f), flat(grown(p, 1.2f), 6.0f), flat(p, 6.4f) }, false, false);
	}
	course(b, low, 32.0f, 36.4f, 0.35f, kYellowStone);
	const WallSide front = sideOf(Front, 4.6f, 64.4f, -24.4f, 32.2f), left = sideOf(Left, 4.6f, 64.4f, -24.4f, 32.2f), right = sideOf(Right, 4.6f, 64.4f, -24.4f, 32.2f), lLeft = sideOf(Left, -69.6f, 4.6f, -24.4f, 20.2f), lRight = sideOf(Right, -69.6f, 4.6f, -24.4f, 20.2f), lBack = sideOf(Back, -69.6f, 4.6f, -24.4f, 20.2f);
	// Corner stones and the piers between the bays, in pairs.
	auto piers = [&](const WallSide &s, int bays, float top) {
		b.tint = kYellowStone;
		for (float a : { 1.4f, s.width - 1.4f })
			b.plaque(s.at(a, 6.0f + (top - 6.0f) * 0.5f), s.right, kUp, 2.8f, top - 6.0f, 0.7f);
		const float bay = (s.width - 4.0f) / static_cast<float>(bays);
		Spots at;
		for (int i = 0; i <= bays; ++i)
			for (float k : { -1.5f, 1.5f })
				if ((i > 0 || k > 0.0f) && (i < bays || k < 0.0f))
					at.push_back({ 2.0f + bay * static_cast<float>(i) + k * (i > 0 && i < bays ? 1.0f : 1.6f), 6.0f + (top - 7.0f) * 0.5f });
		put(b, s, at);
		b.tint = kPier;
		b.plaque(s.at(at[0].x, at[0].y), s.right, kUp, 1.7f, top - 7.0f, 0.9f);
		b.use(kPier);
	};
	const Pane triple = { 9.4f, 6.4f, 2, 0, kDressed, kLilac, 0.5f };
	auto bays = [&](const WallSide &s, int n, const std::vector<float> &up, uint32_t lamps, uint32_t blinds, int skip = -1) {
		const float bay = (s.width - 4.0f) / static_cast<float>(n);
		Spots at;
		for (float z : up)
			for (int i = 0; i < n; ++i)
				if (i != skip)
					at.push_back({ 2.0f + bay * (static_cast<float>(i) + 0.5f), z });
		glaze(b, s, at, triple, lamps, blinds, { 0.45f, 0.40f, 0.44f, 0.85f });
		return at;
	};
	auto hoods = [&](const WallSide &s, int n, float z, int skip = -1) { // shallow arches of stone over the third row
		const float bay = (s.width - 4.0f) / static_cast<float>(n);
		Spots at;
		for (int i = 0; i < n; ++i)
			if (i != skip)
				at.push_back({ 2.0f + bay * (static_cast<float>(i) + 0.5f), z });
		put(b, s, at);
		b.tint = kDressed;
		Line l;
		for (int i = 0; i <= 5; ++i)
		{
			const float t = -1.0f + 0.4f * static_cast<float>(i);
			l.push_back({ 6.3f * t, 1.9f * (1.0f - t * t) - 0.9f });
		}
		for (int i = 5; i >= 0; --i)
		{
			const float t = -1.0f + 0.4f * static_cast<float>(i);
			l.push_back({ 6.3f * t, 1.9f * (1.0f - t * t) + 0.5f });
		}
		const V3 o = s.at(at[0].x, at[0].y);
		b.plaque(o, s.right, kUp, l, 0.8f);
		b.plaque(o + kUp * 1.9f + s.out() * 0.6f, s.right, kUp, { { -0.7f, -1.3f }, { 0.7f, -1.3f }, { 1.0f, 0.7f }, { -1.0f, 0.7f } }, 0.5f);
		b.use(kDressed);
	};
	piers(left, 3, 47.8f);
	piers(front, 3, 47.8f);
	piers(right, 3, 47.8f);
	piers(lLeft, 4, 32.4f);
	piers(lRight, 4, 32.4f);
	piers(lBack, 3, 32.4f);
	const Spots leftAt = bays(left, 3, { 12.4f, 23.6f, 33.6f, 43.4f }, 0x2a5u, 0x112u), backAt = bays(lBack, 3, { 13.8f, 25.0f }, 0x11u, 0x4u), lowAt = bays(lLeft, 4, { 13.8f, 25.0f }, 0x4du, 0x20u);
	bays(right, 3, { 12.4f, 23.6f, 33.6f, 43.4f }, 0x91u, 0x44u);
	bays(lRight, 4, { 13.8f, 25.0f }, 0x32u, 0x8u);
	const Spots frontAt = bays(front, 3, { 12.4f, 23.6f, 33.6f, 43.4f }, 0x59u, 0x80u, 1);
	hoods(left, 3, 38.2f);
	hoods(right, 3, 38.2f);
	hoods(front, 3, 38.2f, 1);
	// In the middle of the front: one tall window under a pointed head, a low one below it.
	{
		const float a = front.width * 0.5f;
		glaze(b, front, { { a, 12.4f } }, triple, 1u);
		glaze(b, front, { { a, 26.0f } }, { 9.4f, 11.6f, 2, 1, kDressed, kLilac, 0.6f }, 1u);
		const V3 o = front.at(a, 34.6f);
		b.tint = kDressed;
		b.plaque(o, front.right, kUp, { { -6.4f, 0.0f }, { 6.4f, 0.0f }, { 6.4f, 5.4f }, { 3.6f, 9.4f }, { 0.0f, 11.6f }, { -3.6f, 9.4f }, { -6.4f, 5.4f } }, 0.6f);
		b.tint = kPier;
		b.plaque(o + front.out() * 0.6f + kUp * 0.7f, front.right, kUp, { { -5.2f, 0.0f }, { 5.2f, 0.0f }, { 5.2f, 5.0f }, { 2.9f, 8.3f }, { 0.0f, 10.0f }, { -2.9f, 8.3f }, { -5.2f, 5.0f } }, 0.05f);
		b.tint = kDressed;
		b.plaque(o + front.out() * 0.62f + kUp * 1.0f, front.right, kUp, rounded(8.6f, 3.0f, 4.2f), 0.4f);
		b.tint = kLilac;
		b.plaque(o + front.out() * 1.0f + kUp * 1.4f, front.right, kUp, rounded(7.2f, 2.8f, 3.4f), 0.05f);
		b.tint = kDressed;
		repeat(b, front.right * 2.4f, 2);
		b.plaque(o + front.out() * 1.03f + kUp * 3.8f - front.right * 1.2f, front.right, kUp, 0.4f, 5.0f, 0.2f);
		b.use(kDressed);
	}
	// The way in: a porch of concrete with a steel door under a stone arch.
	b.tint = kCoping;
	b.box(29.4f, 42.8f, 31.0f, 37.6f, -0.2f, 13.6f, 0.25f);
	b.box(28.8f, 43.4f, 31.0f, 38.6f, 13.2f, 14.6f, 0.25f);
	{
		const V3 o = { 36.1f, 37.6f, 0.0f };
		b.tint = kDressed;
		b.plaque(o, kOnLeft, kUp, rounded(10.0f, 8.8f, 3.0f), 0.5f);
		b.tint = kBore;
		b.plaque(o + kLeft * 0.5f, kOnLeft, kUp, rounded(8.2f, 8.6f, 2.0f), 0.04f);
		b.tint = { 0.20f, 0.33f, 0.36f, 0.55f, 0.1f, Smooth };
		for (float k : { -1.0f, 1.0f })
		{
			b.plaque(o + kLeft * 0.5f + kFore * (k * 1.85f) + kUp * 4.5f, kOnLeft, kUp, 3.5f, 9.0f, 0.3f);
			b.tint = kPane;
			b.plaque(o + kLeft * 0.8f + kFore * (k * 1.85f) + kUp * 6.6f, kOnLeft, kUp, 1.2f, 2.2f, 0.05f);
			b.tint = { 0.20f, 0.33f, 0.36f, 0.55f, 0.1f, Smooth };
		}
		b.tint = kIron;
		b.box(34.6f, 37.6f, 37.8f, 39.4f, 12.2f, 13.0f, 0.2f);
		lit(b, { 36.1f, 39.42f, 12.6f }, kOnLeft, kUp, 2.6f, 0.6f);
	}
	// On the roofs: two lights of blue glass, pots, coolers, a hood, a grating.
	for (float x : { 39.2f, 18.8f })
	{
		rooflight(b, x, 3.8f, 50.0f, 11.4f, 23.0f, 3.6f);
		b.tint = { 0.40f, 0.11f, 0.07f, 0.7f, 0.0f, Plaster };
		b.frame(x - 6.3f, x + 6.3f, -8.3f, 15.9f, 49.8f, 0.7f, 1.0f);
	}
	b.tint = { 0.24f, 0.25f, 0.23f, 0.6f, 0.2f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f };
	b.stamps.clear();
	for (P2 p : { P2{ 54.8f, 21.7f }, P2{ 54.8f, 9.8f }, P2{ 54.8f, -1.9f }, P2{ 54.8f, -13.4f }, P2{ -4.2f, -1.9f }, P2{ -4.2f, -13.4f } })
		b.stamps.push_back({ b.part, { p.x - 54.8f, p.y - 21.7f, p.x > 0.0f ? 0.0f : -11.4f } });
	b.turned({ 54.8f, 21.7f, 49.8f }, { 54.8f, 21.7f, 55.2f }, { { 0.0f, 0.8f }, { 0.8f, 0.8f }, { 0.81f, 1.1f }, { 1.0f, 1.1f }, { 1.0f, 0.75f }, { 0.9f, 0.7f } }, 8, false);
	b.use(kIron);
	fans(b, { 38.0f, -14.6f, 49.9f }, kFore, 2, 4.4f, 3.2f, kGreyCase);
	b.tint = kWhiteTin;
	b.box(-14.4f, -10.6f, -9.0f, -5.0f, 38.4f, 40.0f, 0.2f);
	b.block({ rectAt(-15.4f, -9.6f, -10.0f, -4.0f, 40.2f), rectAt(-13.4f, -11.6f, -8.0f, -6.0f, 42.2f) });
	vent(b, -57.6f, -10.2f, 38.5f, 13.0f, 9.0f, 8);
	// Its chimney of tin: out of a window, round the cornice; a rusty flue in the corner behind.
	const Tint tin = { 0.52f, 0.53f, 0.56f, 0.45f, 0.4f, Sheet };
	b.tint = tin;
	auto quad = [](float x, float y, float z, float w) { return rectAt(x - w, x + w, y - w, y + w, z); };
	b.box(-40.0f, -36.2f, 19.0f, 25.8f, 22.4f, 26.4f, 0.2f);
	b.loft({ quad(-38.1f, 23.9f, 23.0f, 1.9f), quad(-38.1f, 23.9f, 30.6f, 1.9f), quad(-33.8f, 23.9f, 34.8f, 1.9f), quad(-33.8f, 23.9f, 46.2f, 1.9f) }, false, false);
	b.tint = kIron;
	for (float z : { 30.4f, 34.8f, 45.4f })
		b.box(z < 33.0f ? -40.3f : -36.0f, z < 33.0f ? -35.9f : -31.6f, 21.7f, 26.1f, z, z + 0.7f);
	b.tint = kBore;
	stripe(b, -35.5f, -32.1f, 22.2f, 25.6f, 46.15f);
	b.tint = kDarkPipe;
	b.turned({ 4.0f, -27.0f, 0.0f }, { 4.0f, -27.0f, 55.2f }, { { 0.0f, 1.9f }, { 0.04f, 1.9f }, { 0.041f, 1.4f }, { 0.5f, 1.4f }, { 0.5f, 1.7f }, { 0.515f, 1.7f }, { 0.515f, 1.4f }, { 0.95f, 1.4f }, { 0.951f, 1.9f }, { 1.0f, 1.9f }, { 1.0f, 1.3f }, { 0.97f, 1.2f } }, 8, false);

	teamBand(b, grown(tall, 0.7f), 47.4f, 2.1f, 1.2f);
	teamBand(b, grown(rect(-69.6f, 2.6f, -24.4f, 20.2f), 0.7f), 36.0f, 2.1f, 1.2f);
	sandbags(b, { 21.0f, 25.0f, 50.0f }, { 50.0f, 25.0f, 50.0f });
	sandbags(b, { 21.0f, -18.4f, 50.0f }, { 50.0f, -18.4f, 50.0f });
	sandbags(b, { -62.0f, -14.0f, 38.6f }, { -62.0f, 10.0f, 38.6f });
	sandbags(b, { -58.0f, 13.6f, 38.6f }, { -6.0f, 13.6f, 38.6f });
	sandbags(b, { 45.0f, 36.8f, 0.0f }, { 64.0f, 36.8f, 0.0f });
	sandbags(b, { 8.0f, 36.8f, 0.0f }, { 27.0f, 36.8f, 0.0f });
	coils(b, { { 62.4f, -20.0f, 52.0f }, { 62.4f, 28.0f, 52.0f } });
	coils(b, { { -68.0f, -20.0f, 40.6f }, { -68.0f, 16.0f, 40.6f } });
	coils(b, { { 69.0f, -20.0f, 0.2f }, { 69.0f, 28.0f, 0.2f } });
	coils(b, { { -70.0f, 24.6f, 0.2f }, { -2.0f, 24.6f, 0.2f } });
	nailed(b, front, frontAt, 9.0f, 6.0f, 0x13u);
	nailed(b, left, leftAt, 9.0f, 6.0f, 0x105u);
	nailed(b, lLeft, lowAt, 9.0f, 6.0f, 0x9u);
	nailed(b, lBack, backAt, 9.0f, 6.0f, 0x5u);
	flagOfTheirs(b, { 31.3f, 0.0f, 50.0f });
}

const Tint kSalmon = { 0.61f, 0.40f, 0.295f, 0.85f, 0.0f, Brick, 0.47f, 0.30f, 0.215f }, kGreenPane = { 0.20f, 0.235f, 0.20f, 0.11f }, kTorpedo = { 0.27f, 0.32f, 0.29f, 0.6f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.35f };
// A cooler as high as it is wide: a fan in front, slats at the sides, a roof like a tent. at: the middle of its foot.
void hutCooler(Builder &b, V3 at, float w, float h, V3 way)
{
	const float k = w * 0.5f;
	b.tint = kTorpedo;
	b.box(at.x - k, at.x + k, at.y - k, at.y + k, at.z, at.z + h * 0.84f, 0.2f);
	b.loft({ rectAt(at.x - k - 0.4f, at.x + k + 0.4f, at.y - k - 0.4f, at.y + k + 0.4f, at.z + h * 0.82f), rectAt(at.x - k - 0.4f, at.x + k + 0.4f, at.y - k - 0.4f, at.y + k + 0.4f, at.z + h * 0.87f), rectAt(at.x - 0.4f, at.x + 0.4f, at.y - 0.4f, at.y + 0.4f, at.z + h) }, false);
	const V3 r = unit(cross(kUp, way)), o = at + way * k + kUp * (h * 0.42f);
	b.tint = kScaffold;
	b.turned(o, o + way * 0.5f, { { 0.0f, w * 0.4f }, { 1.0f, w * 0.4f }, { 1.0f, w * 0.34f }, { 0.3f, w * 0.33f } }, 12, false);
	b.tint = kDarkTin;
	b.stamps.clear();
	for (int i = 0; i < 4; ++i)
	{
		const float a = 1.5708f * static_cast<float>(i) + 0.3f;
		b.stamps = { { b.part, {} } };
		const V3 d = r * std::cos(a) + kUp * std::sin(a);
		b.plaque(o + d * (w * 0.17f) + way * 0.1f, d, cross(way, d), w * 0.3f, w * 0.15f, 0.15f);
	}
	b.tint = kGrille;
	for (V3 side : { r, r * -1.0f })
		b.louvre(at + side * k + kUp * (h * 0.42f), unit(cross(kUp, side)), kUp, w * 0.8f, h * 0.62f, 5, 0.3f);
}
// A box of tin with a pointed lid on a roof.
void tinHood(Builder &b, V3 at, float w, float h)
{
	const float k = w * 0.5f;
	b.tint = kWhiteTin;
	b.box(at.x - k, at.x + k, at.y - k, at.y + k, at.z, at.z + h * 0.6f, 0.15f);
	b.loft({ rectAt(at.x - k - 0.3f, at.x + k + 0.3f, at.y - k - 0.3f, at.y + k + 0.3f, at.z + h * 0.6f), rectAt(at.x - 0.4f, at.x + 0.4f, at.y - 0.4f, at.y + 0.4f, at.z + h) }, false);
}
void stubs(Builder &b, const std::vector<V3> &at, float r, float h)
{
	b.stamps.clear();
	for (V3 p : at)
		b.stamps.push_back({ b.part, p - at[0] });
	b.tint = kGreyPipe;
	b.turned(at[0], at[0] + kUp * h, { { 0.0f, r }, { 0.86f, r }, { 0.87f, r * 1.3f }, { 1.0f, r * 1.3f }, { 1.0f, r * 0.9f } }, 8);
	b.use(b.tint);
}
// Works of salmon brick, five floors of small steel windows; a loading dock at the side with two gates.
void brickWorks(Builder &b)
{
	begin(b);
	b.gives(40.0f, 24.0f, 18.0f);
	b.gives(-44.0f, -20.0f, 18.0f);
	const Tint cap = { 0.68f, 0.63f, 0.49f, 0.85f, 0.0f, Concrete }, roof = { 0.52f, 0.49f, 0.45f, 0.95f, 0.0f, Concrete }, trim = { 0.66f, 0.42f, 0.305f, 0.85f, 0.0f, Plaster }, wet = { 0.40f, 0.32f, 0.21f, 0.95f, 0.0f, Concrete };
	const Line head = rect(7.2f, 58.4f, -31.8f, 32.4f), tail = rect(-58.4f, 8.0f, -29.4f, 14.6f);
	b.tint = kSalmon;
	b.loft({ flat(head, -0.2f), flat(head, 45.6f) }, false, false);
	b.loft({ flat(tail, -0.2f), flat(tail, 42.4f) }, false, false);
	crowned(b, head, 44.4f, 48.2f, 1.3f, 1.4f, cap, roof, 3.4f);
	crowned(b, rect(-58.4f, 5.8f, -29.4f, 14.6f), 41.4f, 45.0f, 1.3f, 1.4f, cap, roof, 3.4f);
	for (const Line &p : { head, tail })
		course(b, p, -0.2f, 2.4f, 0.5f, wet);
	const WallSide front = sideOf(Front, 7.2f, 58.4f, -31.8f, 32.4f), left = sideOf(Left, 7.2f, 58.4f, -31.8f, 32.4f), right = sideOf(Right, 7.2f, 58.4f, -31.8f, 32.4f), step = sideOf(Back, 7.2f, 58.4f, -31.8f, 32.4f), tLeft = sideOf(Left, -58.4f, 7.2f, -29.4f, 14.6f), tRight = sideOf(Right, -58.4f, 7.2f, -29.4f, 14.6f), tBack = sideOf(Back, -58.4f, 7.2f, -29.4f, 14.6f);
	for (const WallSide &s : { front, left, right, tLeft, tRight, tBack }) // flat piers at the corners
	{
		b.tint = trim;
		repeat(b, s.right * (s.width - 3.0f), 2);
		b.plaque(s.at(1.5f, 23.0f), s.right, kUp, 2.6f, 41.0f, 0.5f);
		b.use(trim);
	}
	const Pane steel = { 4.8f, 4.8f, 1, 1, { 0.075f, 0.08f, 0.07f, 0.6f, 0.0f, Plaster }, kGreenPane, 0.0f }, high = { 4.8f, 6.0f, 1, 1, steel.frame, kGreenPane, 0.0f };
	auto across = [](const WallSide &s, int n) {
		std::vector<float> a;
		for (int i = 0; i < n; ++i)
			a.push_back(6.6f + (s.width - 13.2f) * static_cast<float>(i) / static_cast<float>(n - 1));
		return a;
	};
	const Tint dull = { 0.36f, 0.36f, 0.31f, 0.8f };
	auto floors = [&](const WallSide &s, int n, float drop, uint32_t lamps, uint32_t blinds) {
		glaze(b, s, grid(across(s, n), { 23.4f - drop * 0.4f, 32.4f - drop * 0.8f, 41.0f - drop }), steel, lamps, blinds, dull);
		glaze(b, s, grid(across(s, n), { 6.8f, 15.2f }), high, lamps >> 3, blinds << 2, dull);
	};
	floors(front, 8, 0.0f, 0x8241c4u, 0x050810u);
	floors(left, 5, 0.0f, 0x1a45u, 0x4108u);
	floors(right, 5, 0.0f, 0x2512u, 0x0890u);
	floors(tRight, 8, 1.6f, 0x412c21u, 0x200480u);
	floors(tBack, 5, 1.6f, 0x1229u, 0x4002u);
	glaze(b, step, { { 58.0f, 32.4f }, { 58.0f, 23.4f } }, steel, 1u);
	std::vector<float> all;
	for (float x : { -1.6f, -8.7f, -15.6f, -22.5f, -29.3f, -36.2f, -43.1f, -50.1f })
		all.push_back(tLeft.from.x - x);
	glaze(b, tLeft, grid(all, { 23.0f, 31.2f, 39.4f }), steel, 0x30a451u, 0x041002u, dull);
	glaze(b, tLeft, grid({ all[4], all[5], all[6], all[7] }, { 9.0f, 16.0f }), { 4.8f, 5.0f, 1, 1, steel.frame, kGreenPane, 0.0f }, 0x5au, 0x80u, dull);
	// The dock along the left with its two gates of glass and tin, a ramp at the end.
	b.tint = kSlab;
	b.plate({ { -37.0f, 14.0f }, { 7.4f, 14.0f }, { 7.4f, 27.6f }, { -37.0f, 27.6f } }, -0.2f, 5.0f, 0.3f);
	b.block({ { { -37.0f, 14.0f, -0.2f }, { -37.0f, 27.6f, -0.2f }, { -37.0f, 27.6f, 5.0f }, { -37.0f, 14.0f, 5.0f } }, { { -50.0f, 14.0f, -0.2f }, { -50.0f, 27.6f, -0.2f }, { -50.0f, 27.6f, 0.1f }, { -50.0f, 14.0f, 0.1f } } });
	b.tint = kHazard;
	b.box(-24.6f, 0.8f, 27.0f, 28.0f, 3.9f, 5.15f, 0.1f);
	b.tint = kScaffold;
	for (float x : { -21.0f, -14.0f, -7.0f, 0.0f })
		b.box(x - 1.0f, x + 1.0f, 27.6f, 28.8f, 1.0f, 3.6f, 0.3f);
	const float ga = tLeft.from.x + 11.9f;
	b.tint = trim;
	b.plaque(tLeft.at(ga, 12.6f), tLeft.right, kUp, 25.4f, 15.6f, 0.7f, 0.15f);
	for (float a : { ga - 6.2f, ga + 6.2f })
	{
		b.tint = kGreyCase;
		b.plaque(tLeft.at(a, 11.8f, 0.7f), tLeft.right, kUp, 10.4f, 13.4f, 0.1f);
		b.tint = { 0.30f, 0.285f, 0.33f, 0.12f };
		sheet(b, tLeft.at(a, 12.4f, 0.84f), tLeft.right, kUp, 9.4f, 5.6f);
		lit(b, tLeft.at(a, 12.4f, 0.85f), tLeft.right, kUp, 9.2f, 5.4f);
		b.tint = kGreyCase;
		repeat(b, kUp * 2.7f, 5);
		b.plaque(tLeft.at(a, 6.6f, 0.8f), tLeft.right, kUp, 10.2f, 0.4f, 0.3f);
		repeat(b, tLeft.right * 3.3f, 2);
		b.plaque(tLeft.at(a - 1.65f, 12.4f, 0.8f), tLeft.right, kUp, 0.35f, 5.6f, 0.3f);
		b.use(kGreyCase);
	}
	{
		const Tint orange = { 0.70f, 0.215f, 0.045f, 0.6f, 0.0f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f }; // a skip for rubbish, crates
		b.tint = orange;
		b.block({ rectAt(-21.6f, -14.8f, 17.2f, 20.6f, 5.2f), rectAt(-22.0f, -14.4f, 16.8f, 21.4f, 9.4f) });
		b.tint = kTorpedo;
		b.block({ { { -22.2f, 16.6f, 9.4f }, { -14.2f, 16.6f, 9.4f }, { -14.2f, 21.8f, 9.4f }, { -22.2f, 21.8f, 9.4f } }, { { -22.2f, 16.6f, 11.4f }, { -14.2f, 16.6f, 11.4f }, { -14.2f, 21.6f, 9.9f }, { -22.2f, 21.6f, 9.9f } } });
		b.tint = orange;
		repeat(b, { 1.7f, 0.0f, 0.0f }, 4);
		b.box(-20.9f, -20.5f, 21.0f, 21.7f, 5.8f, 9.0f);
		b.use(orange);
	}
	crate(b, { -25.4f, 18.6f, 5.0f }, 4.2f, 3.8f, 3.2f, 0.06f, kCrateWood);
	crate(b, { -24.9f, 18.4f, 8.2f }, 2.6f, 2.6f, 2.8f, 0.3f, kCrateWood);
	pallet(b, { -32.0f, 19.6f, 5.0f }, 4.0f);
	hutCooler(b, { 4.4f, 18.6f, 9.8f }, 4.6f, 5.0f, kLeft);
	b.tint = kCast;
	b.box(1.0f, 7.4f, 15.0f, 21.8f, 9.0f, 9.9f, 0.15f);
	// A small way in on the right under a slab; a rain pipe at the front corner.
	b.tint = kCast;
	b.box(-6.0f, 5.0f, -36.0f, -29.2f, 10.4f, 11.6f, 0.2f);
	b.box(-6.4f, 5.4f, -36.0f, -29.2f, -0.2f, 1.0f, 0.2f);
	door(b, tRight.at(58.0f, 1.0f), tRight.right, 6.0f, 8.6f, kTorpedo);
	lit(b, { -0.4f, -31.0f, 10.3f }, kFore, kLeft * -1.0f, 3.0f, 1.2f);
	b.tint = kGreyPipe;
	b.rod({ 57.4f, -33.0f, 0.0f }, { 57.4f, -33.0f, 46.0f }, 1.0f, 8);
	for (float z : { 8.0f, 20.0f, 32.0f, 43.0f })
		b.box(56.1f, 58.7f, -34.2f, -31.6f, z, z + 0.8f);
	// The house on the roof, coolers, hoods, stubs of pipe.
	const Line hut = rect(32.4f, 47.4f, -30.0f, 30.4f);
	b.tint = kSalmon;
	b.loft({ flat(hut, 44.6f), flat(hut, 55.6f) }, false, false);
	course(b, hut, 54.6f, 56.2f, 0.5f, trim);
	b.tint = roof;
	++b.shape;
	b.face(flat(grown(hut, 0.1f), 56.15f));
	for (const WallSide &s : { sideOf(Front, 32.4f, 47.4f, -30.0f, 30.4f), sideOf(Back, 32.4f, 47.4f, -30.0f, 30.4f) })
	{
		door(b, s.at(30.0f, 44.8f), s.right, 5.0f, 8.0f, kGreyCase);
		b.tint = kBlackFrame;
		b.plaque(s.at(30.0f, 53.6f), s.right, kUp, 6.4f, 1.0f, 0.8f);
		repeat(b, s.right * 48.0f, 2);
		b.louvre(s.at(6.0f, 48.6f, 0.1f), s.right, kUp, 4.6f, 2.8f, 3, 0.3f);
		b.use(trim);
	}
	hutCooler(b, { 40.6f, 21.4f, 56.1f }, 7.6f, 6.6f, kLeft);
	tinHood(b, { 40.8f, -20.0f, 56.1f }, 6.2f, 3.8f);
	tinHood(b, { 27.0f, -23.6f, 44.8f }, 6.4f, 5.6f);
	hutCooler(b, { -8.0f, 3.4f, 41.6f }, 8.8f, 9.6f, kLeft);
	tinHood(b, { -16.6f, 2.4f, 41.6f }, 6.4f, 5.6f);
	tinHood(b, { -41.0f, -21.6f, 41.6f }, 6.4f, 6.0f);
	hutCooler(b, { -50.0f, -20.6f, 41.6f }, 8.8f, 9.8f, kAft);
	stubs(b, { { -21.4f, 1.6f, 41.6f }, { -49.4f, 7.8f, 41.6f }, { -54.4f, -1.0f, 41.6f }, { 46.0f, 13.4f, 56.1f } }, 1.0f, 7.4f);
	runs(b, front, { { 20.0f, 44.0f }, { 47.0f, 44.0f } }, 4.0f, 9.0f, { 0.24f, 0.17f, 0.12f, 0.9f, 0.0f, Marking, 0.50f, 0.30f, 0.20f });

	teamBand(b, grown(head, 0.6f), 43.4f, 1.9f, 1.0f);
	teamBand(b, grown(rect(-58.4f, 5.2f, -29.4f, 14.6f), 0.6f), 40.4f, 1.9f, 1.0f);
	sandbags(b, { 53.0f, -26.0f, 44.8f }, { 53.0f, -4.0f, 44.8f }, 4);
	sandbags(b, { 53.0f, 4.0f, 44.8f }, { 53.0f, 27.0f, 44.8f }, 4);
	sandbags(b, { 13.0f, 4.0f, 44.8f }, { 13.0f, 28.0f, 44.8f }, 4);
	sandbags(b, { -48.0f, 10.6f, 41.6f }, { -26.0f, 10.6f, 41.6f }, 4);
	sandbags(b, { -34.0f, -25.4f, 41.6f }, { -4.0f, -25.4f, 41.6f }, 4);
	sandbags(b, { -12.0f, 25.6f, 5.0f }, { 5.0f, 25.6f, 5.0f });
	coils(b, { { 11.0f, 36.0f, 0.2f }, { 55.0f, 36.0f, 0.2f } });
	coils(b, { { 61.6f, -26.0f, 0.2f }, { 61.6f, 28.0f, 0.2f } });
	coils(b, { { -61.6f, -28.0f, 0.2f }, { -61.6f, 14.0f, 0.2f } });
	coils(b, { { -57.6f, 14.2f, 45.0f }, { -4.0f, 14.2f, 45.0f } });
	coils(b, { { 57.6f, -28.0f, 48.2f }, { 57.6f, 28.0f, 48.2f } });
	nailed(b, front, grid(across(front, 8), { 6.8f, 15.2f }), 5.0f, 6.6f, 0x1932u);
	nailed(b, left, grid(across(left, 5), { 6.8f, 15.2f }), 5.0f, 6.6f, 0x95u);
	flagOfTheirs(b, { 22.4f, 0.0f, 44.8f });
}

// A barn of old boards under grey shingles, white trim, its doors open at both ends; a tiled silo at the corner.
void barnAndSilo(Builder &b)
{
	begin(b);
	b.gives(16.0f, -20.0f, 10.0f);
	b.gives(0.0f, 6.0f, 9.0f);
	const Tint boards = { 0.42f, 0.315f, 0.17f, 0.9f, 0.0f, Boards }, white = { 0.68f, 0.655f, 0.60f, 0.8f, 0.0f, Plaster, 0.42f, 0.35f, 0.26f, 0.35f }, shingle = { 0.42f, 0.44f, 0.445f, 0.8f, 0.0f, Tiles }, tile = { 0.70f, 0.645f, 0.61f, 0.8f, 0.0f, Brick, 0.56f, 0.50f, 0.47f };
	const float x0 = -2.0f, x1 = 21.4f, y0 = -24.4f, y1 = 12.6f, mid = 9.7f, eaves = 27.0f, ridge = 38.0f;
	const WallSide gable[2] = { sideOf(Left, x0, x1, y0, y1), sideOf(Right, x0, x1, y0, y1) }, side[2] = { sideOf(Front, x0, x1, y0, y1), sideOf(Back, x0, x1, y0, y1) };
	b.tint = boards;
	for (const WallSide &s : side)
		wallShape(b, s, { { 0.0f, -0.2f }, { s.width, -0.2f }, { s.width, eaves }, { 0.0f, eaves } });
	for (int i = 0; i < 2; ++i)
	{
		const WallSide &s = gable[i];
		const float peak = i ? mid - x0 : x1 - mid, a0 = peak - 5.0f, a1 = peak + 5.0f;
		b.tint = boards;
		wallShape(b, s, { { 0.0f, -0.2f }, { a0, -0.2f }, { a0, 14.0f }, { a1, 14.0f }, { a1, -0.2f }, { s.width, -0.2f }, { s.width, eaves }, { peak, ridge }, { 0.0f, eaves } });
		const V3 out = s.out();
		b.tint = white; // corner boards, the beam under the loft, the frame of the gate
		for (float a : { 0.8f, s.width - 0.8f })
			b.plaque(s.at(a, 13.4f), s.right, kUp, 1.7f, 27.0f, 0.5f);
		b.plaque(s.at(s.width * 0.5f, 25.4f), s.right, kUp, s.width, 1.1f, 0.5f);
		b.plaque(s.at(peak, 14.5f), s.right, kUp, 12.8f, 1.0f, 0.7f);
		for (float a : { a0 - 0.5f, a1 + 0.5f })
			b.plaque(s.at(a, 7.0f), s.right, kUp, 0.9f, 14.0f, 0.5f);
		for (float k : { -1.0f, 1.0f }) // the leaves, folded back against the wall
		{
			const V3 c = s.at(peak + k * 7.6f, 7.2f, 0.6f);
			b.tint = boards;
			b.plaque(c, s.right, kUp, 4.8f, 13.6f, 0.5f);
			b.tint = white;
			for (float q : { -1.0f, 1.0f })
			{
				b.plaque(c + s.right * (q * 2.1f) + out * 0.5f, s.right, kUp, 0.7f, 13.6f, 0.25f);
				b.plaque(c + kUp * (q * 6.5f) + out * 0.5f, s.right, kUp, 4.8f, 0.7f, 0.25f);
				const V3 way = unit(s.right * 3.6f + kUp * (q * 12.4f));
				b.plaque(c + out * 0.5f, way, cross(out, way), 12.8f, 0.65f, 0.2f);
			}
		}
		for (float k : { -1.0f, 1.0f }) // shutters of the hayloft
		{
			const V3 c = s.at(peak + k * 2.3f, 20.0f, 0.1f);
			b.tint = { 0.48f, 0.37f, 0.20f, 0.9f, 0.0f, Boards, 0.26f, 0.18f, 0.09f, 0.5f };
			b.plaque(c, s.right, kUp, 4.3f, 4.6f, 0.4f);
			b.tint = white;
			for (float q : { -1.0f, 1.0f })
			{
				b.plaque(c + s.right * (q * 1.9f) + out * 0.4f, s.right, kUp, 0.55f, 4.6f, 0.25f);
				b.plaque(c + kUp * (q * 2.05f) + out * 0.4f, s.right, kUp, 4.3f, 0.55f, 0.25f);
				const V3 way = unit(s.right * 3.4f + kUp * (q * 3.8f));
				b.plaque(c + out * 0.4f, way, cross(out, way), 4.9f, 0.5f, 0.2f);
			}
		}
		glaze(b, s, { { peak, 29.2f } }, { 3.2f, 3.0f, 2, 2, white, kPane, 0.3f }, i ? 0u : 1u);
	}
	for (const WallSide &s : side) // pairs of shutters under the eaves
		for (float a : { s.width * 0.26f, s.width * 0.74f })
			for (float k : { -1.0f, 1.0f })
			{
				const V3 c = s.at(a + k * 2.4f, 22.6f, 0.1f), out = s.out();
				b.tint = boards;
				b.plaque(c, s.right, kUp, 4.4f, 5.0f, 0.4f);
				b.tint = white;
				for (float q : { -1.0f, 1.0f })
				{
					b.plaque(c + s.right * (q * 1.95f) + out * 0.4f, s.right, kUp, 0.55f, 5.0f, 0.25f);
					b.plaque(c + kUp * (q * 2.2f) + out * 0.4f, s.right, kUp, 4.4f, 0.55f, 0.25f);
					const V3 way = unit(s.right * 3.4f + kUp * (q * 4.0f));
					b.plaque(c + out * 0.4f, way, cross(out, way), 5.2f, 0.5f, 0.2f);
				}
			}
	b.tint = white;
	for (const WallSide &s : side)
		for (float a : { 0.8f, s.width - 0.8f })
			b.plaque(s.at(a, 13.4f), s.right, kUp, 1.7f, 27.0f, 0.5f);
	// Inside: a floor of planks, straw, bales, posts.
	b.tint = { 0.30f, 0.205f, 0.105f, 0.9f, 0.0f, Wood };
	b.plate(rect(x0 + 0.2f, x1 - 0.2f, y0 + 0.1f, y1 - 0.1f), -0.2f, 0.6f, 0.0f);
	b.tint = { 0.26f, 0.18f, 0.09f, 0.9f, 0.0f, Boards };
	for (const WallSide &s : side)
	{
		const WallSide in = { s.at(s.width, 0.0f, -0.6f), s.right * -1.0f, s.width };
		sheet(b, in.at(in.width * 0.5f, 13.0f), in.right, kUp, in.width, 26.0f);
	}
	const Tint straw = { 0.62f, 0.47f, 0.18f, 0.95f, 0.0f, Cloth };
	b.tint = straw;
	b.box(x1 - 6.0f, x1 - 1.4f, 2.0f, 9.0f, 0.6f, 4.0f, 0.5f);
	b.box(x1 - 5.6f, x1 - 1.6f, 3.0f, 8.0f, 4.0f, 7.2f, 0.5f);
	b.box(x0 + 1.4f, x0 + 5.6f, -21.0f, -14.0f, 0.6f, 4.2f, 0.5f);
	b.box(x0 + 1.2f, x0 + 5.2f, -5.0f, 6.0f, 0.6f, 3.8f, 0.5f);
	shining(b, kHallLight, [&] { stripe(b, x0 + 2.0f, x1 - 2.0f, y0 + 1.0f, y1 - 1.0f, 0.64f); });
	// The roof, its ridge a little long at both ends; gutters.
	b.tint = shingle;
	for (float k : { -1.0f, 1.0f })
	{
		const float ex = k > 0.0f ? x1 + 1.7f : x0 - 1.7f, ez = eaves - 1.4f;
		const Ring top = { { ex, y0 - 0.8f, ez + 0.9f }, { ex, y1 + 0.8f, ez + 0.9f }, { mid, y1 + 1.7f, ridge + 1.0f }, { mid, y0 - 1.7f, ridge + 1.0f } };
		Ring under = top;
		for (V3 &p : under)
			p.z -= 0.9f;
		b.block({ under, top });
		b.tint = kRustBrown;
		b.box(k > 0.0f ? ex - 0.2f : ex - 1.3f, k > 0.0f ? ex + 1.3f : ex + 0.2f, y0 - 0.6f, y1 + 0.6f, ez - 0.6f, ez + 0.6f, 0.2f);
		b.rod({ ex + k * 0.5f, y0 + 0.4f, 0.0f }, { ex + k * 0.5f, y0 + 0.4f, ez }, 0.4f, 6);
		b.tint = shingle;
	}
	b.tint = { 0.33f, 0.345f, 0.35f, 0.75f, 0.0f, Smooth };
	b.box(mid - 0.7f, mid + 0.7f, y0 - 1.7f, y1 + 1.7f, ridge + 0.5f, ridge + 1.4f, 0.3f);
	for (float y : { 3.6f, -15.4f }) // four dormers
		for (float k : { -1.0f, 1.0f })
		{
			const float fx = mid + k * 10.4f, bx = mid + k * 3.4f;
			auto box = [&](float x) { return Ring{ { x, y - 2.0f, 26.6f }, { x, y + 2.0f, 26.6f }, { x, y + 2.0f, 31.0f }, { x, y, 33.0f }, { x, y - 2.0f, 31.0f } }; };
			b.tint = boards;
			b.block({ box(bx), box(fx) });
			for (float q : { -1.0f, 1.0f })
			{
				b.tint = shingle;
				const Ring top = { { fx + k * 0.6f, y + q * 2.6f, 30.7f }, { bx, y + q * 2.6f, 30.7f }, { bx, y, 33.8f }, { fx + k * 0.6f, y, 33.8f } };
				Ring under = top;
				for (V3 &p : under)
					p.z -= 0.6f;
				b.block({ under, top });
			}
			const WallSide face = { { fx, y - 2.0f * k, 0.0f }, { 0.0f, k, 0.0f }, 4.0f };
			glaze(b, face, { { 2.0f, 29.6f } }, { 2.4f, 2.6f, 2, 2, white, kPane, 0.2f }, y > 0.0f ? 1u : 0u);
		}
	// The chimney, a weather vane.
	b.tint = { 0.62f, 0.56f, 0.52f, 0.9f, 0.0f, Plaster, 0.45f, 0.32f, 0.25f, 0.7f };
	b.box(4.2f, 7.4f, 8.0f, 11.2f, 30.0f, 39.6f, 0.1f);
	b.box(3.8f, 7.8f, 7.6f, 11.6f, 38.6f, 39.4f, 0.1f);
	b.tint = kBore;
	b.box(4.6f, 7.0f, 8.4f, 10.8f, 39.4f, 39.9f);
	b.tint = kScaffold;
	b.rod({ mid, -19.0f, ridge + 1.0f }, { mid, -19.0f, ridge + 5.0f }, 0.18f, 5);
	bar(b, { mid, -21.0f, ridge + 4.4f }, { mid, -17.0f, ridge + 4.4f }, 0.14f);
	b.plaque({ mid, -17.6f, ridge + 4.4f }, kOnFront, kUp, { { -0.2f, -0.9f }, { 1.4f, 0.0f }, { -0.2f, 0.9f } }, 0.12f);
	b.plaque({ mid, -17.6f, ridge + 4.4f }, kOnBack, kUp, { { -1.4f, 0.0f }, { 0.2f, -0.9f }, { 0.2f, 0.9f } }, 0.12f);
	// The silo: eight sides of tiles on hoops, a domed hat.
	const float sx = -15.8f, sy = 19.0f;
	b.tint = tile;
	b.loft({ flat(around(sx, sy, 6.8f, 8, 22.5f), -0.2f), flat(around(sx, sy, 6.8f, 8, 22.5f), 37.6f) }, false, false);
	b.tint = { 0.30f, 0.225f, 0.175f, 0.95f, 0.0f, Concrete };
	b.loft({ flat(around(sx, sy, 7.1f, 8, 22.5f), -0.2f), flat(around(sx, sy, 7.1f, 8, 22.5f), 2.8f), flat(around(sx, sy, 6.7f, 8, 22.5f), 3.2f) }, false, false);
	b.tint = kRustBrown;
	for (float z : { 8.0f, 14.0f, 20.0f, 26.0f, 32.0f })
		b.loft({ flat(around(sx, sy, 6.8f, 8, 22.5f), z), flat(around(sx, sy, 7.05f, 8, 22.5f), z + 0.02f), flat(around(sx, sy, 7.05f, 8, 22.5f), z + 0.5f), flat(around(sx, sy, 6.8f, 8, 22.5f), z + 0.52f) }, false, false);
	b.tint = shingle;
	b.loft({ flat(around(sx, sy, 7.7f, 8, 22.5f), 36.9f), flat(around(sx, sy, 7.7f, 8, 22.5f), 37.5f), flat(around(sx, sy, 4.7f, 8, 22.5f), 39.4f), flat(around(sx, sy, 4.5f, 8, 22.5f), 43.2f), flat(around(sx, sy, 2.6f, 8, 22.5f), 45.8f), flat(around(sx, sy, 0.3f, 8, 22.5f), 47.4f) }, true, true);
	ladder(b, { sx + 8.0f, sy, 1.0f }, { sx + 8.0f, sy, 37.0f }, kLeft, 2.0f);
	b.tint = boards;
	for (float z : { 10.6f, 23.0f })
		b.plaque({ sx, sy + 6.8f, z }, kOnLeft, kUp, 3.0f, 3.6f, 0.4f);
	b.tint = kGreyPipe; // the chute to the barn
	pipe(b, { { sx + 3.0f, sy - 6.0f, 34.0f }, { sx + 8.0f, sy - 8.6f, 33.0f }, { x0 + 1.0f, sy - 9.0f, 29.0f } }, 0.9f, 8);

	teamBand(b, around(sx, sy, 6.8f, 8, 22.5f), 34.4f, 2.0f, 0.5f);
	{
		const ByMen men(b);
		b.tint = kTeam;
		for (float k : { -1.0f, 1.0f })
			b.box(k > 0.0f ? x1 + 1.4f : x0 - 3.2f, k > 0.0f ? x1 + 3.2f : x0 - 1.4f, y0 - 0.8f, y1 + 0.8f, 24.8f, 26.6f);
	}
	sandbags(b, { 0.0f, 16.6f, 0.0f }, { 20.0f, 16.6f, 0.0f });
	sandbags(b, { 0.0f, -28.0f, 0.0f }, { 20.0f, -28.0f, 0.0f });
	sandbags(b, { 24.8f, -20.0f, 0.0f }, { 24.8f, 8.0f, 0.0f });
	coils(b, { { x1 + 1.4f, -23.0f, 26.6f }, { x1 + 1.4f, 11.0f, 26.6f } });
	coils(b, { { x0 - 1.4f, -23.0f, 26.6f }, { x0 - 1.4f, 11.0f, 26.6f } });
	flagOfTheirs(b, { 9.3f, -6.2f, 38.6f });
}

const Tint kPalaceStone = { 0.52f, 0.42f, 0.265f, 0.85f, 0.0f, Stone, 0.29f, 0.22f, 0.13f }, kPalaceCream = { 0.68f, 0.61f, 0.465f, 0.8f, 0.0f, Plaster }, kPalaceBrown = { 0.40f, 0.255f, 0.13f, 0.85f, 0.0f, Plaster }, kColumn = { 0.40f, 0.375f, 0.37f, 0.8f, 0.0f, Concrete };
// A little palace of the old days on the plan of a comb: arches above, coloured glass below, grey columns, a lantern storey.
void combPalace(Builder &b)
{
	begin(b);
	b.gives(35.0f, 2.0f, 13.0f);
	b.gives(-22.0f, 8.0f, 13.0f);
	const Line plan = { { -41.0f, -13.4f }, { -28.6f, -13.4f }, { -28.6f, 0.4f }, { -13.6f, 0.4f }, { -13.6f, -13.4f }, { 13.6f, -13.4f }, { 13.6f, 0.4f }, { 28.6f, 0.4f }, { 28.6f, -13.4f }, { 41.0f, -13.4f }, { 41.0f, 13.4f }, { -41.0f, 13.4f } };
	const Tint roof = { 0.58f, 0.55f, 0.49f, 0.95f, 0.0f, Concrete }, brick = { 0.42f, 0.13f, 0.055f, 0.8f, 0.0f, Plaster }, stained = { 0.125f, 0.215f, 0.255f, 0.10f }, sky = { 0.30f, 0.36f, 0.45f, 0.10f };
	b.tint = kPalaceStone;
	b.loft({ flat(plan, -0.2f), flat(plan, 31.0f) }, false, false);
	course(b, plan, -0.2f, 2.2f, 0.9f, kPalaceCream);
	course(b, plan, 2.2f, 3.0f, 0.6f, brick);
	course(b, plan, 3.0f, 4.6f, 0.5f, kPalaceCream);
	course(b, plan, 14.4f, 15.2f, 1.6f, kPalaceBrown);
	course(b, plan, 15.2f, 16.2f, 1.2f, kPalaceCream);
	course(b, plan, 27.6f, 30.6f, 0.5f, kPalaceCream);
	crowned(b, plan, 30.4f, 33.4f, 2.0f, 0.4f, kPalaceBrown, roof, 1.8f);
	b.tint = kPalaceCream;
	b.loft({ flat(grown(plan, 1.7f), 33.35f), flat(grown(plan, 1.7f), 33.7f), flat(grown(plan, -0.2f), 33.7f), flat(grown(plan, -0.2f), 33.35f) }, false, false);
	// Its sides, bay by bay.
	const float in = 14.0f;
	const WallSide left = sideOf(Left, -41.0f, 41.0f, -13.4f, 13.4f), front = sideOf(Front, -41.0f, 41.0f, -13.4f, 13.4f), back = sideOf(Back, -41.0f, 41.0f, -13.4f, 13.4f);
	struct Bays { WallSide s; std::vector<float> at; uint32_t lamps; };
	std::vector<Bays> all = { { left, {}, 0x1a5u }, { front, { 5.8f, 13.4f, 21.0f }, 0x5u }, { back, { 5.8f, 13.4f, 21.0f }, 0x3u },
		{ { { -13.6f, -13.4f, 0.0f }, kFore, 27.2f }, { 5.4f, 13.6f, 21.8f }, 0x5u }, { { { 28.6f, -13.4f, 0.0f }, kFore, 12.4f }, { 6.2f }, 1u }, { { { -41.0f, -13.4f, 0.0f }, kFore, 12.4f }, { 6.2f }, 0u },
		{ { { 13.6f, 0.4f, 0.0f }, kFore, 15.0f }, { 7.5f }, 0u }, { { { -28.6f, 0.4f, 0.0f }, kFore, 15.0f }, { 7.5f }, 1u } };
	for (int bay = 0; bay < 3; ++bay)
		for (float k : { -7.6f, 0.0f, 7.6f })
			all[0].at.push_back(41.0f + 27.6f * static_cast<float>(bay - 1) + k);
	for (const WallSide &s : { WallSide{ { 13.6f, -13.4f, 0.0f }, kLeft, in - 0.2f }, WallSide{ { -28.6f, -13.4f, 0.0f }, kLeft, in - 0.2f }, WallSide{ { -13.6f, 0.4f, 0.0f }, kLeft * -1.0f, in - 0.2f }, WallSide{ { 28.6f, 0.4f, 0.0f }, kLeft * -1.0f, in - 0.2f } })
		all.push_back({ s, { 6.9f }, 1u });
	for (size_t i = 0; i < all.size(); ++i)
	{
		const Bays &w = all[i];
		Spots up, low, foot;
		for (float a : w.at)
		{
			up.push_back({ a, 20.8f });
			if (i != 3 || a != 13.6f)
				low.push_back({ a, 6.0f });
			foot.push_back({ a, 18.4f });
		}
		archedWindows(b, w.s, up, { 4.2f, 3.2f, 2.2f, 0.9f, 1, kPalaceCream, sky }, w.lamps);
		put(b, w.s, up);
		b.tint = kPalaceCream; // a panel under each, a keystone over it
		b.plaque(w.s.at(up[0].x, 18.3f), w.s.right, kUp, 5.8f, 3.8f, 0.35f);
		b.tint = brick;
		b.plaque(w.s.at(up[0].x, 18.0f, 0.35f), w.s.right, kUp, 3.0f, 1.6f, 0.2f);
		b.tint = kPalaceCream;
		b.plaque(w.s.at(up[0].x, 27.0f), w.s.right, kUp, { { -0.6f, -1.0f }, { 0.6f, -1.0f }, { 0.9f, 0.9f }, { -0.9f, 0.9f } }, 0.95f);
		archedWindows(b, w.s, low, { 4.0f, 5.6f, 1.4f, 0.7f, 1, kPalaceCream, stained }, ~w.lamps & 0x1ffu);
		put(b, w.s, low);
		b.tint = { 0.17f, 0.19f, 0.25f, 0.5f, 0.0f, Plaster }; // lead between the panes
		for (float z : { 1.4f, 2.8f, 4.2f })
			b.plaque(w.s.at(low[0].x, 6.0f + z, 0.54f), w.s.right, kUp, 4.0f, 0.22f, 0.1f);
		b.use(kPalaceStone);
	}
	b.tint = kPalaceStone;
	// Columns at the corners and between the bays.
	b.stamps.clear();
	for (P2 p : { P2{ 41.2f, 13.6f }, P2{ 13.8f, 13.6f }, P2{ -13.8f, 13.6f }, P2{ -41.2f, 13.6f }, P2{ 41.2f, -13.6f }, P2{ 28.4f, -13.6f }, P2{ 13.8f, -13.6f }, P2{ -13.8f, -13.6f }, P2{ -28.4f, -13.6f }, P2{ -41.2f, -13.6f } })
		b.stamps.push_back({ b.part, { p.x - 41.2f, p.y - 13.6f, 0.0f } });
	b.tint = kColumn;
	b.turned({ 41.2f, 13.6f, -0.2f }, { 41.2f, 13.6f, 30.6f }, { { 0.0f, 2.0f }, { 0.12f, 2.0f }, { 0.13f, 1.4f }, { 0.41f, 1.4f }, { 0.42f, 1.8f }, { 0.52f, 1.8f }, { 0.53f, 1.4f }, { 0.88f, 1.4f }, { 0.94f, 2.0f }, { 1.0f, 2.0f } }, 8);
	b.use(kColumn);
	door(b, { 0.0f, -13.4f, 0.2f }, kFore, 5.6f, 11.0f, { 0.48f, 0.27f, 0.07f, 0.6f, 0.0f, Wood });
	b.tint = kPalaceCream;
	b.box(-4.4f, 4.4f, -16.0f, -13.0f, -0.2f, 0.9f, 0.15f);
	// The storey on top: rubble in cream corners, narrow windows of coloured glass.
	const Line top = rect(-11.6f, 11.6f, -11.0f, 11.4f);
	b.tint = { 0.56f, 0.455f, 0.29f, 0.85f, 0.0f, Stone, 0.36f, 0.275f, 0.17f };
	b.loft({ flat(top, 31.4f), flat(top, 40.4f) }, false, false);
	b.tint = kPalaceCream;
	for (float x : { -11.0f, 11.0f })
		for (float y : { -10.4f, 10.8f })
			b.box(x - 1.1f, x + 1.1f, y - 1.1f, y + 1.1f, 31.4f, 40.0f, 0.2f);
	crowned(b, top, 39.6f, 41.9f, 0.9f, 1.0f, kPalaceCream, roof, 0.7f);
	for (int i = 0; i < 4; ++i)
	{
		const WallSide s = sideOf(static_cast<Facing>(i), -11.6f, 11.6f, -11.0f, 11.4f);
		archedWindows(b, s, { { s.width * 0.5f - 7.6f, 34.2f }, { s.width * 0.5f - 1.15f, 34.2f }, { s.width * 0.5f + 1.15f, 34.2f }, { s.width * 0.5f + 7.6f, 34.2f } }, { 1.6f, 3.2f, 0.9f, 0.5f, 0, kPalaceCream, stained }, i & 1 ? 0x6u : 0x9u);
	}
	// Three round lights on each wing in a tray of stone.
	for (float k : { -1.0f, 1.0f })
	{
		const float x = 34.8f * k;
		b.tint = kStone;
		b.box(x - 3.8f, x + 3.8f, -7.2f, 7.2f, 31.4f, 33.0f, 0.2f);
		b.tint = { 0.30f, 0.21f, 0.115f, 0.7f, 0.0f, Plaster };
		b.box(x - 3.2f, x + 3.2f, -6.6f, 6.6f, 32.9f, 33.4f, 0.1f);
		b.tint = kPalaceCream;
		repeat(b, { 0.0f, 4.2f, 0.0f }, 3);
		b.turned({ x, -4.2f, 33.3f }, { x, -4.2f, 34.1f }, { { 0.0f, 1.9f }, { 1.0f, 1.9f }, { 1.0f, 1.4f }, { 0.7f, 1.3f } }, 10, false);
		b.tint = { 0.52f, 0.60f, 0.60f, 0.12f };
		b.turned({ x, -4.2f, 33.4f }, { x, -4.2f, 34.3f }, { { 0.0f, 1.3f }, { 0.6f, 1.3f }, { 1.0f, 0.3f } }, 8);
		b.use(kStone);
	}

	teamBand(b, grown(plan, 0.6f), 28.6f, 1.9f, 1.0f);
	sandbags(b, { 30.0f, 10.0f, 31.6f }, { 40.0f, 10.0f, 31.6f });
	sandbags(b, { -40.0f, 10.0f, 31.6f }, { -30.0f, 10.0f, 31.6f });
	sandbags(b, { 9.4f, -8.0f, 41.2f }, { 9.4f, 9.0f, 41.2f });
	sandbags(b, { -9.4f, -8.0f, 41.2f }, { -9.4f, 9.0f, 41.2f });
	sandbags(b, { -14.0f, 17.0f, 0.0f }, { 14.0f, 17.0f, 0.0f });
	sandbags(b, { 45.4f, -13.0f, 0.0f }, { 45.4f, 13.0f, 0.0f });
	sandbags(b, { -45.4f, -13.0f, 0.0f }, { -45.4f, 13.0f, 0.0f });
	coils(b, { { 20.0f, 17.6f, 0.2f }, { 42.0f, 17.6f, 0.2f } });
	coils(b, { { -42.0f, 17.6f, 0.2f }, { -20.0f, 17.6f, 0.2f } });
	coils(b, { { 42.0f, -12.0f, 33.6f }, { 42.0f, 13.0f, 33.6f } });
	coils(b, { { -42.0f, -12.0f, 33.6f }, { -42.0f, 13.0f, 33.6f } });
	flagOfTheirs(b, { 5.6f, -5.8f, 41.2f });
}

// A stone frame round a tall window of a state building: hood on brackets, a sill, two leaves. at: the middle of its foot.
void statelyWindow(Builder &b, const WallSide &s, const Spots &at, float w, float h, Tint stone, Tint glass, uint32_t lamps)
{
	const V3 o = s.at(at[0].x, at[0].y), out = s.out();
	put(b, s, at);
	b.tint = stone;
	b.plaque(o + kUp * (h * 0.5f), s.right, kUp, w + 5.6f, h + 1.0f, 0.5f);
	b.plaque(o + kUp * (h + 0.9f), s.right, kUp, w + 7.6f, 1.6f, 1.7f, 0.2f);
	b.plaque(o - kUp * 0.6f, s.right, kUp, w + 7.0f, 1.3f, 1.4f, 0.2f);
	for (float k : { -1.0f, 1.0f })
	{
		b.plaque(o + s.right * (k * (w * 0.5f + 1.7f)) + kUp * (h * 0.5f) + out * 0.5f, s.right, kUp, 1.3f, h, 0.6f);
		b.plaque(o + s.right * (k * (w * 0.5f + 1.7f)) - kUp * 2.2f, s.right, kUp, 1.2f, 2.0f, 0.9f);
	}
	b.tint = glass;
	sheet(b, o + kUp * (h * 0.44f) + out * 0.54f, s.right, kUp, w, h * 0.84f);
	b.tint = kWhiteFrame;
	b.plaque(o + kUp * (h * 0.44f) + out * 0.54f, s.right, kUp, 0.5f, h * 0.84f, 0.25f);
	b.plaque(o + kUp * (h * 0.62f) + out * 0.54f, s.right, kUp, w, 0.45f, 0.25f);
	b.tint = kIron; // a low grille before it
	b.plaque(o + kUp * 1.9f + out * 0.9f, s.right, kUp, w + 1.0f, 0.3f, 0.2f);
	b.plaque(o + kUp * 0.9f + out * 0.9f, s.right, kUp, w + 1.0f, 0.3f, 0.2f);
	put(b, s, at, lamps);
	if (!b.stamps.empty())
		lit(b, o + kUp * (h * 0.44f) + out * 0.56f, s.right, kUp, w * 0.94f, h * 0.82f);
	b.use(stone);
}
// A stern house of a ministry: two heavy wings, tall blind recesses, a terrace with stairs and balustrades between them.
void ministry(Builder &b)
{
	begin(b);
	b.gives(-38.0f, 18.0f, 18.0f);
	b.gives(40.0f, -20.0f, 16.0f);
	const Tint wall = { 0.485f, 0.485f, 0.395f, 0.88f, 0.0f, Concrete }, base = { 0.33f, 0.29f, 0.25f, 0.9f, 0.0f, Stone, 0.23f, 0.20f, 0.17f }, trim = { 0.445f, 0.415f, 0.35f, 0.85f, 0.0f, Plaster }, pale = { 0.62f, 0.58f, 0.49f, 0.8f, 0.0f, Plaster }, tarred = { 0.235f, 0.235f, 0.215f, 0.95f, 0.0f, Concrete }, mauve = { 0.255f, 0.245f, 0.32f, 0.11f }, sand = { 0.60f, 0.44f, 0.27f, 0.7f, 0.0f, Ground }, recess = { 0.20f, 0.195f, 0.18f, 0.9f, 0.0f, Plaster };
	const Line plan = { { -48.6f, -34.4f }, { -26.8f, -34.4f }, { -26.8f, -10.0f }, { 26.8f, -10.0f }, { 26.8f, -34.4f }, { 48.6f, -34.4f }, { 48.6f, 30.8f }, { 26.8f, 30.8f }, { 26.8f, 18.8f }, { -26.8f, 18.8f }, { -26.8f, 30.8f }, { -48.6f, 30.8f } };
	b.tint = wall;
	b.loft({ flat(plan, -0.2f), flat(plan, 66.4f) }, false, false);
	b.tint = base;
	b.loft({ flat(grown(plan, 0.8f), -0.2f), flat(grown(plan, 0.8f), 6.6f) }, false, false);
	course(b, plan, 6.5f, 8.6f, 1.0f, trim);
	crowned(b, plan, 64.4f, 69.6f, 1.8f, 0.7f, pale, tarred, 3.2f);
	b.tint = trim; // teeth under the cornice
	const WallSide sides[4] = { sideOf(Front, -48.6f, 48.6f, -34.4f, 30.8f), sideOf(Back, -48.6f, 48.6f, -34.4f, 30.8f), WallSide{ { 48.6f, 30.8f, 0.0f }, kFore * -1.0f, 21.8f }, WallSide{ { -26.8f, 30.8f, 0.0f }, kFore * -1.0f, 21.8f } };
	for (const WallSide &s : sides)
	{
		const int n = static_cast<int>(s.width / 2.7f);
		repeat(b, s.right * (s.width / static_cast<float>(n)), n);
		b.plaque(s.at(s.width / static_cast<float>(n) * 0.5f, 65.6f, 0.4f), s.right, kUp, 1.2f, 1.2f, 0.8f);
		b.use(trim);
	}
	const Pane sash = { 4.4f, 7.8f, 0, 1, pale, mauve, 0.7f };
	auto carved = [&](const WallSide &s, const Spots &at) { // a panel of leaves in low relief
		const V3 o = s.at(at[0].x, at[0].y);
		put(b, s, at);
		b.tint = trim;
		b.plaque(o, s.right, kUp, 4.6f, 6.6f, 0.3f);
		b.tint = pale;
		for (float k : { -1.0f, 1.0f })
			for (float z : { -1.7f, 0.1f, 1.9f })
				b.plaque(o + s.right * (k * 0.95f) + kUp * z + s.out() * 0.3f, unit(s.right + kUp * (0.7f * k)), unit(kUp - s.right * (0.7f * k)), 1.7f, 0.75f, 0.3f);
		b.plaque(o + s.out() * 0.3f, s.right, kUp, 0.5f, 5.6f, 0.35f);
		b.use(trim);
	};
	auto dark = [&](const WallSide &s, const std::vector<float> &at) { // tall slots between the windows, a rib beside each
		b.tint = recess;
		for (float a : at)
			sheet(b, s.at(a, 36.0f, 0.06f), s.right, kUp, 1.7f, 54.0f);
		b.tint = wall;
		for (float a : at)
			b.plaque(s.at(a + 1.5f, 36.0f), s.right, kUp, 1.2f, 54.0f, 0.8f);
	};
	const std::vector<float> floors = { 18.0f, 32.6f, 47.0f };
	for (int i = 0; i < 2; ++i) // the long outer sides
	{
		const WallSide &s = sides[i];
		const Spots at = grid({ 7.0f, 20.6f, 32.6f, 44.6f, 58.2f }, floors);
		glaze(b, s, at, sash, i ? 0x1294u : 0x4a35u, i ? 0x101u : 0x480u);
		carved(s, { { 20.6f, 57.4f }, { 32.6f, 57.4f }, { 44.6f, 57.4f } });
		dark(s, { 15.6f, 26.8f, 38.8f, 50.2f });
		b.tint = trim;
		repeat(b, s.right * 51.2f, 2);
		b.plaque(s.at(7.0f, 58.6f), s.right, kUp, 2.4f, 7.0f, 0.3f);
		b.use(trim);
	}
	// The narrow ends of the wings: three stately windows one above the other, the top one double under an arch.
	for (const WallSide &s : { sides[2], sides[3], WallSide{ { -48.6f, -34.4f, 0.0f }, kFore, 21.8f }, WallSide{ { 26.8f, -34.4f, 0.0f }, kFore, 21.8f } })
	{
		const float a = 10.9f;
		statelyWindow(b, s, { { a, 18.4f }, { a, 38.0f } }, 5.4f, 11.6f, trim, { 0.42f, 0.41f, 0.43f, 0.12f }, s.from.y > 0.0f ? 1u : 2u);
		const V3 o = s.at(a, 53.0f);
		b.tint = trim;
		b.plaque(o + kUp * 5.0f, s.right, kUp, 11.4f, 11.6f, 0.6f);
		b.plaque(o + kUp * 11.2f, s.right, kUp, 12.4f, 1.0f, 1.2f, 0.2f);
		b.tint = pale;
		b.plaque(o + s.out() * 0.6f, s.right, kUp, rounded(10.0f, 5.0f, 4.6f, 8), 0.5f);
		b.tint = trim;
		b.plaque(o + s.out() * 1.1f + kUp * 0.4f, s.right, kUp, rounded(8.6f, 4.6f, 4.0f, 8), 0.1f);
		for (float k : { -2.0f, 2.0f })
		{
			b.tint = { 0.42f, 0.41f, 0.43f, 0.12f };
			b.plaque(o + s.out() * 1.2f + s.right * k + kUp * 0.4f, s.right, kUp, rounded(3.0f, 4.0f, 1.6f), 0.05f);
			b.tint = pale;
			b.plaque(o + s.out() * 1.24f + s.right * k + kUp * 2.9f, s.right, kUp, 0.35f, 5.0f, 0.15f);
		}
		lit(b, o + s.out() * 1.28f + s.right * -2.0f + kUp * 2.4f, s.right, kUp, 2.8f, 4.0f);
		b.tint = pale;
		b.box(std::min(s.at(4.6f, 0.0f).x, s.at(17.2f, 0.0f).x), std::max(s.at(4.6f, 0.0f).x, s.at(17.2f, 0.0f).x), s.from.y > 0.0f ? 30.4f : -36.0f, s.from.y > 0.0f ? 32.4f : -34.0f, 51.4f, 52.8f, 0.2f);
	}
	// The middle at the back street: windows between slots under a string course.
	const WallSide mid = { { 26.8f, 18.8f, 0.0f }, kFore * -1.0f, 53.6f };
	glaze(b, mid, grid({ 16.4f, 26.8f, 37.2f, 3.4f, 50.2f }, floors), sash, 0x2c9u, 0x1010u);
	carved(mid, { { 16.4f, 57.4f }, { 26.8f, 57.4f }, { 37.2f, 57.4f } });
	b.tint = recess;
	for (float a : { 11.4f, 21.6f, 32.0f, 42.4f })
		sheet(b, mid.at(a, 36.0f, 0.06f), mid.right, kUp, 2.2f, 54.0f);
	b.tint = pale;
	b.plaque(mid.at(26.8f, 52.6f), mid.right, kUp, 53.6f, 1.1f, 1.1f);
	// The inner sides of the wings.
	for (const WallSide &s : { WallSide{ { 26.8f, 18.8f, 0.0f }, kLeft, 12.0f }, WallSide{ { -26.8f, 30.8f, 0.0f }, kLeft * -1.0f, 12.0f } })
		glaze(b, s, grid({ 6.0f }, { 18.0f, 32.6f, 47.0f }), sash, 0x2u);
	for (const WallSide &s : { WallSide{ { 26.8f, -10.0f, 0.0f }, kLeft * -1.0f, 24.4f }, WallSide{ { -26.8f, -34.4f, 0.0f }, kLeft, 24.4f } })
		glaze(b, s, grid({ s.right.y < 0.0f ? 19.0f : 5.4f }, { 32.6f, 47.0f, 58.6f }), sash, 0x5u);

	// The court: a lower house between the wings, a terrace on it and one before it, railings of stone, stairs.
	const float lowDeck = 15.4f, highDeck = 46.0f;
	b.tint = wall;
	b.box(-27.4f, 27.4f, -21.0f, -9.0f, -0.2f, highDeck - 0.6f);
	b.box(-27.4f, 27.4f, -30.6f, -20.0f, -0.2f, lowDeck - 0.6f);
	b.tint = sand;
	stripe(b, -26.8f, 26.8f, -21.2f, -10.0f, highDeck - 0.5f);
	stripe(b, -26.8f, 26.8f, -30.8f, -20.0f, lowDeck - 0.5f);
	const WallSide court = { { -26.8f, -21.0f, 0.0f }, kFore, 53.6f }, attic = { { -26.8f, -10.0f, 0.0f }, kFore, 53.6f }, foot = { { -26.8f, -30.6f, 0.0f }, kFore, 53.6f };
	const std::vector<float> five = { 8.4f, 17.6f, 26.8f, 36.0f, 45.2f };
	glaze(b, court, grid(five, { 36.6f, 22.4f }), { 5.0f, 9.4f, 1, 1, pale, mauve, 0.5f }, 0x156u, 0x201u);
	b.tint = trim; // half columns between them, the beam between the floors
	repeat(b, court.right * 9.2f, 6);
	b.plaque(court.at(3.8f, 30.0f), court.right, kUp, 1.8f, 30.0f, 1.0f, 0.3f);
	b.use(pale);
	b.plaque(court.at(26.8f, 29.4f), court.right, kUp, 53.6f, 1.6f, 1.5f);
	b.plaque(court.at(26.8f, 45.0f), court.right, kUp, 53.6f, 1.8f, 1.7f);
	Spots arcade;
	for (float a : five)
	{
		arcade.push_back({ a - 2.3f, 47.4f });
		arcade.push_back({ a + 2.3f, 47.4f });
	}
	archedWindows(b, attic, arcade, { 3.2f, 6.6f, 1.7f, 0.7f, 0, trim, mauve }, 0x18cu);
	b.tint = base;
	b.box(-27.0f, 27.0f, -31.4f, -30.0f, -0.2f, 7.2f);
	b.tint = recess;
	for (float a : { 7.4f, 46.2f })
		b.plaque(foot.at(a, 6.4f), foot.right, kUp, rounded(5.0f, 3.0f, 2.0f), 0.1f);
	auto balustrade = [&](V3 from, V3 to) {
		const V3 way = to - from;
		const float l = std::sqrt(dot(way, way));
		b.tint = pale;
		strut(b, from + kUp * 3.2f, to + kUp * 3.2f, 1.1f, 0.7f);
		strut(b, from + kUp * 0.3f, to + kUp * 0.3f, 1.1f, 0.6f);
		const int n = std::max(static_cast<int>(l / 1.9f), 2);
		repeat(b, way * (1.0f / static_cast<float>(n)), n);
		const V3 p = from + way * (0.5f / static_cast<float>(n));
		b.box(p.x - 0.35f, p.x + 0.35f, p.y - 0.35f, p.y + 0.35f, p.z + 0.5f, p.z + 2.9f);
		b.use(pale);
	};
	balustrade({ -26.6f, -20.6f, highDeck - 0.5f }, { 26.6f, -20.6f, highDeck - 0.5f });
	balustrade({ -26.6f, -30.2f, lowDeck - 0.5f }, { -13.0f, -30.2f, lowDeck - 0.5f });
	balustrade({ 13.0f, -30.2f, lowDeck - 0.5f }, { 26.6f, -30.2f, lowDeck - 0.5f });
	b.tint = { 0.47f, 0.375f, 0.30f, 0.85f, 0.0f, Concrete };
	const int steps = 10;
	for (int i = 0; i < steps; ++i) // the stairs, wider with every step
	{
		const float t = static_cast<float>(i) / static_cast<float>(steps), w = 11.6f + 9.0f * t * t, y = -30.6f - 18.4f * t, z = (lowDeck - 0.6f) * (1.0f - t);
		b.box(-w, w, y - 1.9f, y + 0.6f, -0.2f, z);
	}
	for (float k : { -1.0f, 1.0f })
	{
		b.tint = trim;
		b.box(std::min(k * 11.4f, k * 13.6f), std::max(k * 11.4f, k * 13.6f), -32.6f, -29.4f, -0.2f, lowDeck + 3.6f, 0.3f);
		b.box(std::min(k * 20.4f, k * 22.4f), std::max(k * 20.4f, k * 22.4f), -49.6f, -46.4f, -0.2f, 5.0f, 0.3f);
		for (float z : { lowDeck + 3.6f, 5.0f })
		{
			const float x = z > 6.0f ? 12.5f * k : 21.4f * k, y = z > 6.0f ? -31.0f : -48.0f;
			b.tint = kScaffold;
			b.rod({ x, y, z }, { x, y, z + 4.4f }, 0.35f, 6);
			b.tint = { 0.72f, 0.69f, 0.58f, 0.3f };
			b.turned({ x, y, z + 4.2f }, { x, y, z + 6.8f }, { { 0.0f, 0.5f }, { 0.3f, 1.2f }, { 0.7f, 1.2f }, { 1.0f, 0.4f } }, 8);
			shining(b, { 1.0f, 0.90f, 0.62f }, [&] { b.turned({ x, y, z + 4.3f }, { x, y, z + 6.7f }, { { 0.0f, 0.55f }, { 0.3f, 1.25f }, { 0.7f, 1.25f }, { 1.0f, 0.4f } }, 8); });
		}
	}
	// On the roof: a light of small panes, two machine boxes with their ducts.
	b.tint = kBlueTin;
	b.box(-8.8f, 8.8f, -4.4f, 4.4f, 66.2f, 68.4f, 0.1f);
	b.tint = { 0.36f, 0.29f, 0.22f, 0.12f };
	stripe(b, -8.2f, 8.2f, -3.8f, 3.8f, 68.45f);
	shining(b, { 1.0f, 0.90f, 0.62f }, [&] { stripe(b, -8.0f, 8.0f, -3.6f, 3.6f, 68.48f); });
	b.tint = kScaffold;
	for (float y : { -1.3f, 1.3f })
		b.box(-8.4f, 8.4f, y - 0.2f, y + 0.2f, 68.4f, 68.8f);
	repeat(b, { 2.4f, 0.0f, 0.0f }, 6);
	b.box(-6.2f, -5.8f, -4.0f, 4.0f, 68.4f, 68.8f);
	for (float x : { -36.8f, 36.8f })
	{
		fans(b, { x, -0.6f, 66.4f }, kLeft, 2, 4.8f, 4.2f, kFanCase);
		for (float k : { -1.0f, 1.0f })
			duct(b, { x + k * 2.4f, 1.8f, 68.0f }, { x + k * 7.4f, 1.8f, 66.6f }, 4.6f, 2.8f, kFanCase);
	}
	aerial(b, { -43.0f, 24.0f, 66.4f }, 8.0f, kFore);

	teamBand(b, grown(plan, 0.8f), 62.4f, 2.3f, 0.9f);
	const float z = 66.4f;
	sandbags(b, { 30.0f, 27.0f, z }, { 45.0f, 27.0f, z });
	sandbags(b, { -45.0f, 27.0f, z }, { -30.0f, 27.0f, z });
	sandbags(b, { 45.0f, -28.0f, z }, { 45.0f, 14.0f, z }, 4);
	sandbags(b, { -45.0f, -28.0f, z }, { -45.0f, 14.0f, z }, 4);
	sandbags(b, { -12.0f, -52.6f, 0.0f }, { 12.0f, -52.6f, 0.0f });
	sandbags(b, { -20.0f, 23.0f, 0.0f }, { 20.0f, 23.0f, 0.0f });
	coils(b, { { 52.6f, -30.0f, 0.2f }, { 52.6f, 28.0f, 0.2f } });
	coils(b, { { -52.6f, -30.0f, 0.2f }, { -52.6f, 28.0f, 0.2f } });
	flagOfTheirs(b, { 11.1f, 2.9f, 66.4f });
}

// The house of the radio: a tall middle under a plain dome of sheets, low wings, dishes on their roofs.
void radioHouse(Builder &b)
{
	begin(b);
	b.gives(46.0f, 12.0f, 18.0f);
	b.gives(-46.0f, -10.0f, 18.0f);
	const Tint stone = { 0.47f, 0.345f, 0.235f, 0.88f, 0.0f, Concrete }, gold = { 0.57f, 0.505f, 0.365f, 0.8f, 0.0f, Plaster }, pale = { 0.64f, 0.575f, 0.46f, 0.8f, 0.0f, Plaster }, trim = { 0.33f, 0.215f, 0.14f, 0.85f, 0.0f, Plaster }, roof = { 0.335f, 0.285f, 0.22f, 0.95f, 0.0f, Concrete }, milk = { 0.40f, 0.45f, 0.45f, 0.11f };
	const Line core = rect(-23.4f, 23.4f, -31.4f, 29.8f), fore = rect(22.0f, 62.6f, -26.2f, 23.6f), aft = rect(-60.4f, -22.0f, -26.2f, 23.6f);
	for (const Line &p : { core, fore, aft })
	{
		const bool high = p[0].y < -30.0f;
		b.tint = stone;
		b.loft({ flat(p, -0.2f), flat(p, high ? 56.0f : 43.6f) }, false, false);
		course(b, p, -0.2f, 3.0f, 0.9f, { 0.36f, 0.31f, 0.25f, 0.9f, 0.0f, Concrete });
		if (high)
		{
			crowned(b, p, 54.6f, 59.0f, 1.8f, 2.6f, pale, roof, 1.4f);
			b.tint = pale;
			b.frame(-17.4f, 17.4f, -25.4f, 23.8f, 57.5f, 0.5f, 0.8f);
		}
		else
		{
			crowned(b, p, 43.0f, 47.0f, 1.5f, 1.8f, pale, roof, 2.4f);
		}
	}
	const WallSide fFront = sideOf(Front, 22.0f, 62.6f, -26.2f, 23.6f), fLeft = sideOf(Left, 23.4f, 62.6f, -26.2f, 23.6f), fRight = sideOf(Right, 23.4f, 62.6f, -26.2f, 23.6f), aBack = sideOf(Back, -60.4f, -22.0f, -26.2f, 23.6f), aLeft = sideOf(Left, -60.4f, -23.4f, -26.2f, 23.6f), aRight = sideOf(Right, -60.4f, -23.4f, -26.2f, 23.6f), cLeft = sideOf(Left, -23.4f, 23.4f, -31.4f, 29.8f), cRight = sideOf(Right, -23.4f, 23.4f, -31.4f, 29.8f), cFront = sideOf(Front, -23.4f, 23.4f, -31.4f, 29.8f), cBack = sideOf(Back, -23.4f, 23.4f, -31.4f, 29.8f);
	// The wings: pairs of windows in dark frames, a white sill, shallow arches over the ground floor, piers.
	auto wing = [&](const WallSide &s, uint32_t lamps) {
		const float q = s.width * 0.25f, mid0 = q + 0.6f, mid1 = s.width - q - 0.6f;
		Spots bays;
		for (float z : { 8.6f, 22.8f, 35.0f })
			for (float a : { mid0, mid1 })
				bays.push_back({ a, z });
		put(b, s, bays);
		const V3 o = s.at(bays[0].x, bays[0].y);
		b.tint = trim;
		sheet(b, o + s.out() * 0.35f, s.right, kUp, 13.0f, 9.2f);
		b.tint = pale;
		b.plaque(o - kUp * 4.6f, s.right, kUp, 14.0f, 0.9f, 1.0f);
		b.tint = stone;
		b.plaque(o + kUp * 4.9f, s.right, kUp, 13.4f, 0.9f, 0.9f);
		Spots panes;
		for (P2 p : bays)
			for (float k : { -3.0f, 3.0f })
				panes.push_back({ p.x + k, p.y });
		glaze(b, { s.at(0.0f, 0.0f, 0.36f), s.right, s.width }, panes, { 4.4f, 7.2f, 0, 1, kBlackFrame, milk, 0.0f }, lamps, lamps << 5 & 0xfffu, { 0.52f, 0.52f, 0.46f, 0.8f });
		b.tint = trim;
		repeat(b, s.right * (mid1 - mid0), 2);
		Line l;
		for (int i = 0; i <= 5; ++i)
		{
			const float t = -1.0f + 0.4f * static_cast<float>(i);
			l.push_back({ 7.4f * t, 2.0f * (1.0f - t * t) });
		}
		for (int i = 5; i >= 0; --i)
		{
			const float t = -1.0f + 0.4f * static_cast<float>(i);
			l.push_back({ 7.4f * t, 2.0f * (1.0f - t * t) + 0.9f });
		}
		b.plaque(s.at(mid0, 13.8f), s.right, kUp, l, 0.7f);
		b.use(pale);
		b.plaque(s.at(s.width * 0.5f, 22.0f), s.right, kUp, 3.0f, 37.0f, 0.7f);
		b.tint = gold;
		for (float a : { 1.8f, s.width - 1.8f })
			b.plaque(s.at(a, 21.6f), s.right, kUp, 3.0f, 37.4f, 0.9f);
		return panes;
	};
	const Spots fPanes = wing(fFront, 0x2d4u);
	wing(aBack, 0x192u);
	const Spots lPanes = wing(fLeft, 0x0c9u);
	wing(aLeft, 0x431u);
	wing(fRight, 0x224u);
	wing(aRight, 0x118u);
	// The middle: two towers of wide windows between golden piers.
	for (const WallSide &s : { cLeft, cRight })
	{
		glaze(b, s, grid({ 11.8f, 35.0f }, { 9.6f, 25.0f, 42.0f }), { 14.6f, 10.8f, 1, 1, pale, { 0.36f, 0.425f, 0.42f, 0.10f }, 0.6f }, 0x19u, 0x4u, { 0.50f, 0.50f, 0.45f, 0.8f });
		b.tint = gold;
		for (float a : { 2.2f, s.width - 2.2f })
			b.plaque(s.at(a, 27.4f), s.right, kUp, 4.0f, 53.0f, 1.3f);
		for (float a : { 20.6f, 26.2f })
			b.plaque(s.at(a, 27.4f), s.right, kUp, 2.2f, 53.0f, 0.8f);
		b.tint = trim;
		sheet(b, s.at(23.4f, 27.4f, 0.1f), s.right, kUp, 3.6f, 53.0f);
		repeat(b, s.right * 23.2f, 2);
		b.plaque(s.at(11.8f, 51.8f), s.right, kUp, { { -7.2f, -1.4f }, { 7.2f, -1.4f }, { 4.6f, 1.2f }, { 0.0f, 2.0f }, { -4.6f, 1.2f } }, 0.4f);
		b.use(gold);
	}
	for (const WallSide &s : { cFront, cBack }) // over the roofs of the wings
	{
		glaze(b, s, { { 15.4f, 50.6f }, { 25.0f, 50.6f }, { 36.4f, 50.6f }, { 46.0f, 50.6f } }, { 7.4f, 3.0f, 1, 0, trim, milk, 0.0f }, 0x5u);
	}
	// A slab over the ways in on the right, on posts.
	auto slab = [&](float x0, float x1, float y0, float y1, float z) {
		b.tint = kStone;
		b.box(x0, x1, y0, y1, z - 1.4f, z, 0.2f);
		b.tint = pale;
		b.box(x0 - 0.6f, x1 + 0.6f, y0 - 0.6f, y1, z, z + 1.0f, 0.2f);
	};
	slab(25.6f, 58.6f, -29.6f, -25.6f, 17.4f);
	slab(-56.6f, -25.6f, -29.6f, -25.6f, 17.4f);
	slab(-20.8f, 20.8f, -36.0f, -30.6f, 18.4f);
	b.tint = kStone;
	repeat(b, { 9.6f, 0.0f, 0.0f }, 5);
	b.box(-20.0f, -18.4f, -35.4f, -33.8f, -0.2f, 17.4f);
	b.use(kStone);
	b.box(-18.0f, 18.0f, -36.4f, -31.0f, -0.2f, 0.8f, 0.2f);
	for (float x : { -11.8f, 11.8f })
	{
		door(b, { x, -31.4f, 0.8f }, kFore, 8.4f, 9.4f, { 0.36f, 0.22f, 0.09f, 0.6f, 0.0f, Wood });
		lit(b, { x, -33.4f, 16.9f }, kFore, kLeft, 5.0f, 1.6f);
	}
	// The dome: ribs and sheets on a drum with a gilded rim.
	const Tint sheets = { 0.55f, 0.51f, 0.39f, 0.6f, 0.1f, Tiles };
	const float dy = -0.8f;
	b.tint = pale;
	b.turned({ 0.0f, dy, 57.4f }, { 0.0f, dy, 62.0f }, { { 0.0f, 14.6f }, { 0.4f, 14.6f }, { 0.41f, 14.0f }, { 0.7f, 14.0f }, { 0.75f, 14.9f }, { 1.0f, 14.9f }, { 1.0f, 13.6f } }, 12, false);
	b.tint = sheets;
	b.loft({ flat(around(0.0f, dy, 13.6f, 12, 15.0f), 61.6f), flat(around(0.0f, dy, 12.4f, 12, 15.0f), 66.0f), flat(around(0.0f, dy, 8.8f, 12, 15.0f), 70.4f), flat(around(0.0f, dy, 4.4f, 12, 15.0f), 72.4f), flat(around(0.0f, dy, 0.5f, 12, 15.0f), 73.2f) }, false, true);
	b.tint = { 0.36f, 0.32f, 0.235f, 0.6f, 0.1f, Smooth };
	b.stamps.clear();
	for (int i = 0; i < 12; ++i)
	{
		b.stamps = { { b.part, {} } };
		const float a = 30.0f * static_cast<float>(i) + 15.0f;
		const V3 p[5] = { onRing(0.0f, dy, 61.6f, 14.1f, a), onRing(0.0f, dy, 66.0f, 12.85f, a), onRing(0.0f, dy, 70.4f, 9.1f, a), onRing(0.0f, dy, 72.4f, 4.6f, a), onRing(0.0f, dy, 73.3f, 0.6f, a) };
		for (int k = 0; k < 4; ++k)
			tube(b, p[k], p[k + 1], 0.28f);
	}
	b.tint = kIron;
	b.turned({ 0.0f, dy, 73.0f }, { 0.0f, dy, 78.4f }, { { 0.0f, 0.9f }, { 0.12f, 0.9f }, { 0.13f, 0.25f }, { 1.0f, 0.12f } }, 6);
	// The dishes, rods, a cabin of cables.
	const Tint dishTin = { 0.36f, 0.35f, 0.40f, 0.5f, 0.3f, Sheet };
	struct Dish { V3 at, way; float r; };
	for (const Dish &d : { Dish{ { 38.0f, -2.6f, 44.4f }, { 0.5f, 0.62f, 0.62f }, 9.0f }, Dish{ { 56.4f, -0.6f, 44.4f }, { 0.62f, 0.5f, 0.5f }, 5.4f }, Dish{ { -36.6f, -2.4f, 44.4f }, { -0.45f, 0.5f, 0.74f }, 6.4f } })
	{
		const V3 way = unit(d.way), hub = d.at + kUp * (d.r * 0.95f);
		b.tint = kGreyPipe;
		b.turned(d.at, hub, { { 0.0f, d.r * 0.24f }, { 0.08f, d.r * 0.24f }, { 1.0f, d.r * 0.06f } }, 8);
		b.box(d.at.x - d.r * 0.3f, d.at.x + d.r * 0.3f, d.at.y - d.r * 0.3f, d.at.y + d.r * 0.3f, d.at.z, d.at.z + 0.8f, 0.2f);
		b.tint = dishTin;
		b.turned(hub - way * (d.r * 0.08f), hub + way * (d.r * 0.42f), { { 0.0f, 0.4f }, { 0.12f, d.r * 0.5f }, { 0.42f, d.r * 0.8f }, { 1.0f, d.r }, { 1.0f, d.r * 0.96f }, { 0.5f, d.r * 0.78f }, { 0.22f, d.r * 0.46f }, { 0.12f, 0.2f } }, 12, false);
		const V3 focus = hub + way * (d.r * 0.95f), u = unit(cross(way, kUp)), v = cross(u, way);
		b.tint = kScaffold;
		for (int i = 0; i < 3; ++i)
		{
			const float a = 2.0944f * static_cast<float>(i) + 0.5f;
			tube(b, hub + way * (d.r * 0.36f) + u * (std::cos(a) * d.r * 0.92f) + v * (std::sin(a) * d.r * 0.92f), focus, 0.2f);
		}
		b.tint = kDrumRed;
		b.turned(focus - way * 0.7f, focus + way * 0.9f, { { 0.0f, 0.5f }, { 0.3f, 0.8f }, { 1.0f, 0.6f } }, 6);
	}
	b.tint = kIron;
	for (P2 p : { P2{ 59.0f, 19.8f }, P2{ 59.0f, -22.4f }, P2{ -57.0f, 19.8f }, P2{ -57.0f, -22.4f }, P2{ -53.0f, 16.0f } })
		b.turned({ p.x, p.y, 44.4f }, { p.x, p.y, 54.0f }, { { 0.0f, 0.4f }, { 0.4f, 0.3f }, { 1.0f, 0.12f } }, 5);
	hutCooler(b, { -50.0f, -16.0f, 44.5f }, 5.4f, 4.6f, kFore);

	teamBand(b, grown(core, 0.8f), 52.6f, 2.0f, 1.1f);
	teamBand(b, rect(24.6f, 63.4f, -27.0f, 24.4f), 42.4f, 1.8f, 1.1f);
	teamBand(b, rect(-61.2f, -24.6f, -27.0f, 24.4f), 42.4f, 1.8f, 1.1f);
	sandbags(b, { 57.0f, 6.0f, 44.6f }, { 57.0f, 20.0f, 44.6f });
	sandbags(b, { 30.0f, 19.4f, 44.6f }, { 52.0f, 19.4f, 44.6f });
	sandbags(b, { -55.6f, -14.0f, 44.6f }, { -55.6f, 14.0f, 44.6f });
	sandbags(b, { 19.0f, -20.0f, 57.6f }, { 19.0f, 18.0f, 57.6f }, 4);
	sandbags(b, { -14.0f, -41.0f, 0.0f }, { 14.0f, -41.0f, 0.0f });
	sandbags(b, { 66.6f, -20.0f, 0.0f }, { 66.6f, 18.0f, 0.0f });
	coils(b, { { 26.0f, 28.0f, 0.2f }, { 60.0f, 28.0f, 0.2f } });
	coils(b, { { -58.0f, 28.0f, 0.2f }, { -26.0f, 28.0f, 0.2f } });
	coils(b, { { -64.0f, -24.0f, 0.2f }, { -64.0f, 21.0f, 0.2f } });
	nailed(b, fFront, fPanes, 4.4f, 7.2f, 0x00bu);
	nailed(b, fLeft, lPanes, 4.4f, 7.2f, 0x006u);
	flagOfTheirs(b, { 0.1f, -1.2f, 72.6f });
}

// ---- Works and their pipes ----

// While it lives, what is drawn stays straight when the building around it sags: what stands on its own feet, away from where that gives way.
struct Firm
{
	Builder &b;
	bool was;
	explicit Firm(Builder &of) : b(of), was(of.rooted) { b.rooted = false; }
	~Firm() { b.rooted = was; }
	Firm(const Firm &) = delete;
	Firm &operator=(const Firm &) = delete;
};

const Tint kTankSeam = { 0.30f, 0.29f, 0.27f, 0.6f, 0.2f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.7f }, kWorksBrick = { 0.50f, 0.305f, 0.20f, 0.88f, 0.0f, Brick, 0.38f, 0.21f, 0.135f }, kGravelRoof = { 0.37f, 0.33f, 0.25f, 0.95f, 0.0f, Concrete }, kStackStone = { 0.56f, 0.55f, 0.51f, 0.85f, 0.0f, Concrete }, kStackRed = { 0.46f, 0.135f, 0.10f, 0.7f, 0.0f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f };
// Their colour round a long house: one strip.
void colours(Builder &b, const Line &plan, float z, float tall = 1.9f, float out = 0.5f)
{
	const ByMen men(b);
	b.tint = kTeam;
	b.loft({ flat(grown(plan, out), z), flat(grown(plan, out), z + tall) }, false, false);
}
// The walls of a long house, a plain coping on them, the roof sunk behind it.
void capped(Builder &b, const Line &plan, float z0, float z1, Tint wall, Tint roof, Tint cap, float sink = 1.6f, float thick = 1.2f)
{
	b.tint = wall;
	b.loft({ flat(plan, z0), flat(plan, z1 - 1.2f) }, false, false);
	b.tint = cap;
	b.loft({ flat(grown(plan, 0.3f), z1 - 1.4f), flat(grown(plan, 0.3f), z1), flat(grown(plan, -thick), z1), flat(grown(plan, -thick), z1 - sink) }, false, false);
	b.tint = roof;
	++b.shape;
	b.face(flat(grown(plan, -thick), z1 - sink));
}
// One of the n sides of something round.
WallSide facet(float x, float y, float r, int n, float turn, int i)
{
	const Line l = around(x, y, r, n, turn);
	const P2 p = l[static_cast<size_t>(i % n)], q = l[static_cast<size_t>((i + 1) % n)];
	const V3 d = { q.x - p.x, q.y - p.y, 0.0f };
	return { { p.x, p.y, 0.0f }, unit(d), std::sqrt(dot(d, d)) };
}
// A hand wheel on its stem.
void valve(Builder &b, V3 at, V3 out, float r = 0.9f)
{
	const Firm firm(b);
	b.tint = kDarkPipe;
	b.turned(at - out * 0.4f, at + out * 1.6f, { { 0.0f, r * 0.75f }, { 0.4f, r * 0.75f }, { 0.42f, r * 0.25f }, { 1.0f, r * 0.2f } }, 6);
	b.tint = kValveRed;
	b.turned(at + out * 1.5f, at + out * 1.85f, { { 0.0f, r }, { 1.0f, r }, { 1.0f, r * 0.62f }, { 0.0f, r * 0.62f } }, 8, false);
	const V3 side = unit(cross(std::fabs(out.z) > 0.9f ? kFore : kUp, out));
	strut(b, at + out * 1.65f - side * (r * 0.8f), at + out * 1.65f + side * (r * 0.8f), r * 0.24f, r * 0.24f);
}
// A pipe in lengths, flanges where they meet.
void flanged(Builder &b, const Ring &way, float r, Tint paint, float length = 14.0f)
{
	const Firm firm(b);
	b.use(paint);
	pipe(b, way, r, r > 1.2f ? 8 : 6);
	for (size_t i = 0; i + 1 < way.size(); ++i)
	{
		const V3 d = way[i + 1] - way[i], u = unit(d);
		const int n = static_cast<int>(std::sqrt(dot(d, d)) / length);
		if (n < 1)
			continue;
		const V3 step = d * (1.0f / static_cast<float>(n));
		repeat(b, step, n);
		b.turned(way[i] + step * 0.5f - u * 0.3f, way[i] + step * 0.5f + u * 0.3f, { { 0.0f, r * 1.4f }, { 1.0f, r * 1.4f } }, 6);
		b.use(paint);
	}
}
struct Lane { float off, up, r; Tint paint; };
// Pipes side by side from one place to another, on stands of iron that reach the ground.
void rack(Builder &b, V3 from, V3 to, const std::vector<Lane> &lanes, int stands, float ground = 0.0f)
{
	const Firm firm(b);
	const V3 way = to - from, over = unit(cross(kUp, way));
	float lo = 1.0e9f, hi = -1.0e9f, low = 1.0e9f;
	for (const Lane &l : lanes)
	{
		flanged(b, { from + over * l.off + kUp * l.up, to + over * l.off + kUp * l.up }, l.r, l.paint);
		lo = std::min(lo, l.off - l.r);
		hi = std::max(hi, l.off + l.r);
		low = std::min(low, l.up - l.r);
	}
	b.use(kHandrail);
	for (int i = 0; i < stands; ++i)
	{
		const V3 c = from + way * ((static_cast<float>(i) + 0.5f) / static_cast<float>(stands)) + kUp * low;
		strut(b, c + over * (lo - 0.6f), c + over * (hi + 0.6f), 0.8f, 0.8f);
		for (float k : { lo, hi })
			strut(b, { c.x + over.x * k, c.y + over.y * k, ground }, c + over * k, 0.8f, 0.8f);
	}
}
// A tank standing upright: its shell, the bands round it, a low cone with a lid in the middle. seams: how high the bands are.
void vessel(Builder &b, float x, float y, float r, int n, float turn, float z0, float z1, float tip, Tint skin, const std::vector<float> &seams, float lid = 0.36f)
{
	b.tint = skin;
	b.loft({ flat(around(x, y, r, n, turn), z0), flat(around(x, y, r, n, turn), z1), flat(around(x, y, r * lid, n, turn), z1 + (tip - z1) * 0.8f) }, false, false);
	b.tint = kTankSeam;
	for (float z : seams)
		b.loft({ flat(around(x, y, r, n, turn), z - 0.05f), flat(around(x, y, r + 0.3f, n, turn), z), flat(around(x, y, r + 0.3f, n, turn), z + 0.7f), flat(around(x, y, r, n, turn), z + 0.75f) }, false, false);
	b.loft({ flat(around(x, y, r, n, turn), z1 - 0.4f), flat(around(x, y, r + 0.4f, n, turn), z1 - 0.3f), flat(around(x, y, r + 0.4f, n, turn), z1 + 0.35f), flat(around(x, y, r - 0.4f, n, turn), z1 + 0.45f) }, false, false);
	const float base = z1 + (tip - z1) * 0.8f;
	b.tint = kGreyPipe;
	b.turned({ x, y, base - 0.6f }, { x, y, tip }, { { 0.0f, r * lid + 0.2f }, { 0.55f, r * lid + 0.2f }, { 0.7f, r * lid * 0.8f }, { 0.72f, r * lid * 0.4f }, { 1.0f, r * lid * 0.34f } }, 12);
}
// Rust and soot that have run down a tank from under its rim: thin streaks of all lengths on every side.
void rusted(Builder &b, float x, float y, float r, int n, float turn, float z, float h)
{
	const Tint paint = { 0.48f, 0.355f, 0.255f, 0.9f, 0.0f, Marking, 0.57f, 0.50f, 0.42f }, soot = { 0.36f, 0.335f, 0.30f, 0.9f, 0.0f, Marking, 0.50f, 0.48f, 0.44f };
	static const float streaks[9][3] = { { 0.06f, 0.05f, 0.5f }, { 0.14f, 0.09f, 1.0f }, { 0.22f, 0.04f, 0.35f }, { 0.37f, 0.06f, 0.7f }, { 0.45f, 0.04f, 0.3f }, { 0.58f, 0.10f, 1.25f }, { 0.67f, 0.05f, 0.55f }, { 0.81f, 0.07f, 0.85f }, { 0.92f, 0.04f, 0.4f } };
	for (int i = 0; i < n; ++i)
	{
		const WallSide s = facet(x, y, r, n, turn, i);
		b.tint = i % 3 == 2 ? soot : paint;
		++b.shape;
		for (int k = i % 2; k < 9; k += n > 12 ? 3 : 1 + (i + k) % 2)
		{
			const float *t = streaks[k], c = t[0] * s.width, w = t[1] * s.width * 0.5f, l = t[2] * h * (0.75f + 0.25f * std::sin(2.1f * static_cast<float>(i + k)));
			b.face({ s.at(c - w, z, 0.07f), s.at(c - w * 0.55f, z - l * 0.6f, 0.07f), s.at(c, z - l, 0.07f), s.at(c + w * 0.4f, z - l * 0.7f, 0.07f), s.at(c + w, z, 0.07f) });
		}
	}
}
// A stack of masonry or iron: bands of paint round it (from, to, as parts of its height), a sooty rim.
void stack(Builder &b, float x, float y, float z0, float z1, float r0, float r1, int n, Tint paint, const Line &bands = {}, Tint band = kStackRed)
{
	auto at = [&](float t, float out) { return flat(around(x, y, r0 + (r1 - r0) * t + out, n, n == 4 ? 45.0f : 0.0f), z0 + (z1 - z0) * t); };
	const float rim = 1.6f / (z1 - z0);
	b.tint = paint;
	b.loft({ at(0.0f, 0.0f), at(1.0f, 0.0f) }, false, false);
	b.tint = band;
	for (P2 k : bands)
		b.loft({ at(k.x, 0.0f), at(k.x + 0.001f, 0.12f), at(k.y - 0.001f, 0.12f), at(k.y, 0.0f) }, false, false);
	b.tint = kTankSeam;
	b.loft({ at(1.0f - rim * 1.2f, 0.0f), at(1.0f - rim, 0.35f), at(1.0f, 0.35f), at(1.0f, -r1 * 0.3f), at(1.0f - rim, -r1 * 0.3f) }, false, false);
	b.tint = kBore;
	++b.shape;
	b.face(at(1.0f - rim * 0.9f, -r1 * 0.3f));
	b.smokes({ x, y, z1 }, r1 * 3.0f);
}
// A tower of angle iron: four legs, rings and crossed bars between them. top: how far they stand from the middle up there.
void lattice(Builder &b, float cx, float cy, float half, float z0, float z1, int bays, float r, Tint iron, float top = -1.0f)
{
	if (top < 0.0f)
		top = half;
	auto corner = [&](int i, float t) { const float h = half + (top - half) * t; return V3{ cx + ((i == 0 || i == 3) ? h : -h), cy + (i < 2 ? h : -h), z0 + (z1 - z0) * t }; };
	b.use(iron);
	for (int i = 0; i < 4; ++i)
	{
		strut(b, corner(i, 0.0f), corner(i, 1.0f), r * 2.6f, r * 2.6f);
		for (int k = 0; k <= bays; ++k)
		{
			const float t = static_cast<float>(k) / static_cast<float>(bays), u = static_cast<float>(k + 1) / static_cast<float>(bays);
			tube(b, corner(i, t), corner((i + 1) % 4, t), r);
			if (k == bays)
				continue;
			tube(b, corner(i, t), corner((i + 1) % 4, u), r * 0.85f);
			tube(b, corner((i + 1) % 4, t), corner(i, u), r * 0.85f);
		}
	}
}
// A walk of gratings round a tank between two bearings, a railing on its outer edge.
void ringWalk(Builder &b, float x, float y, float z, float r0, float r1, float a0, float a1, int n)
{
	Ring outer;
	for (int i = 0; i <= n; ++i)
		outer.push_back(onRing(x, y, z, r1, a0 + (a1 - a0) * static_cast<float>(i) / static_cast<float>(n)));
	for (int i = 0; i < n; ++i)
	{
		const float p = a0 + (a1 - a0) * static_cast<float>(i) / static_cast<float>(n), q = a0 + (a1 - a0) * static_cast<float>(i + 1) / static_cast<float>(n);
		b.grating(onRing(x, y, z, r0, p), onRing(x, y, z, r1, p), onRing(x, y, z, r1, q), onRing(x, y, z, r0, q));
		b.use(kHandrail);
		tube(b, outer[static_cast<size_t>(i)] - kUp * 0.3f, outer[static_cast<size_t>(i) + 1u] - kUp * 0.3f, 0.35f);
		strut(b, onRing(x, y, z - 4.0f, r0, p), onRing(x, y, z - 0.3f, r1, p), 0.4f, 0.4f);
	}
	handrail(b, outer, 3.4f);
}
// A walk between two places at one height, a railing on both sides.
void gangway(Builder &b, V3 from, V3 to, float w)
{
	const V3 over = unit(cross(kUp, to - from)) * (w * 0.5f);
	b.grating(from - over, to - over, to + over, from + over);
	b.use(kHandrail);
	for (float k : { -1.0f, 1.0f })
	{
		strut(b, from + over * k - kUp * 0.5f, to + over * k - kUp * 0.5f, 0.35f, 0.9f);
		handrail(b, { from + over * k, to + over * k }, 3.6f, kHandrail, 6.0f);
	}
}

// Two houses of brick, three rusty tanks between them joined high up by walks of gratings; stairs lead from the roofs to the tanks.
void chemicalWorks(Builder &b)
{
	begin(b);
	b.gives(28.0f, 24.0f, 13.0f);
	b.gives(-24.0f, 60.0f, 16.0f);
	b.gives(-26.0f, -52.0f, 13.0f);
	const Tint rusty = { 0.70f, 0.63f, 0.53f, 0.6f, 0.05f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f }, lower = { 0.42f, 0.355f, 0.37f, 0.65f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.6f }, mold = { 0.41f, 0.37f, 0.32f, 0.8f, 0.0f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.8f }, pale = { 0.62f, 0.67f, 0.69f, 0.85f, 0.0f, Concrete }, orange = { 0.64f, 0.47f, 0.27f, 0.85f, 0.0f, Concrete }, teal = { 0.27f, 0.36f, 0.355f, 0.6f, 0.05f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f };
	const float at[3][2] = { { 27.4f, 24.3f }, { 27.4f, -35.0f }, { -3.0f, -5.6f } };
	for (int i = 0; i < 3; ++i)
	{
		const float x = at[i][0], y = at[i][1], r = 11.8f;
		auto ring = [&](float z, float k) { return flat(around(x, y, r * k, 12, 15.0f), z); };
		b.tint = kGrimy;
		b.loft({ ring(-0.3f, 1.1f), ring(1.2f, 1.1f), ring(1.4f, 1.0f) }, false, false);
		b.tint = lower;
		b.loft({ ring(0.0f, 1.0f), ring(25.0f, 1.0f) }, false, false);
		b.tint = mold;
		b.loft({ ring(25.0f, 1.0f), ring(43.0f, 1.0f) }, false, false);
		b.tint = rusty;
		b.loft({ ring(43.0f, 1.0f), ring(56.0f, 1.0f), ring(65.0f, 0.62f), ring(66.5f, 0.32f) }, false, false);
		b.tint = kTankSeam;
		b.loft({ ring(64.6f, 0.62f), ring(64.8f, 0.68f), ring(65.8f, 0.66f), ring(66.0f, 0.5f) }, false, false);
		for (float z : { 13.0f, 21.6f, 43.0f, 55.8f })
		{
			b.tint = z < 22.0f ? pale : kTankSeam;
			b.loft({ ring(z, 1.0f), ring(z + 0.1f, 1.035f), ring(z + 1.0f, 1.035f), ring(z + 1.1f, 1.0f) }, false, false);
		}
		rusted(b, x, y, r, 12, 15.0f, 55.4f, 10.0f);
		b.tint = kRustBrown;
		b.rod({ x, y, 65.0f }, { x, y, 72.0f }, 1.6f, 8);
		b.use(kRustBrown);
		for (float px : { -4.4f, 4.4f })
			for (float py : { -4.4f, 4.4f })
				strut(b, { x + px, y + py, 63.0f }, { x + px * 1.2f, y + py * 1.2f, 71.8f }, 0.9f, 0.9f);
		deck(b, x - 6.2f, x + 6.2f, y - 6.2f, y + 6.2f, 72.2f);
		const float out = i == 2 ? -1.0f : 1.0f, lx = x + out * (r + 1.2f);
		cagedLadder(b, { lx, y, 0.6f }, { lx, y, 57.0f }, { out, 0.0f, 0.0f }, 3.0f, false);
		rungs(b, { lx, y, 57.0f }, { x + out * 6.4f, y, 72.0f }, kLeft, 3.0f);
		b.use(kHandrail);
		tube(b, { lx, y - 1.4f, 57.0f }, { x + out * 7.0f, y - 1.4f, 75.4f }, 0.2f);
		tube(b, { lx, y + 1.4f, 57.0f }, { x + out * 7.0f, y + 1.4f, 75.4f }, 0.2f);
		b.tint = kCream; // the thin pipe down its side
		const V3 p = onRing(x, y, 0.0f, r + 0.7f, i == 2 ? 80.0f : 35.0f);
		tube(b, p, p + kUp * 55.0f, 0.55f);
	}
	// The deck where the walks meet, on its four legs; the thick rusty pipes below.
	deck(b, 23.4f, 35.4f, -11.6f, 0.4f, 72.2f);
	b.use(kRustBrown);
	for (float x : { 24.4f, 34.4f })
		for (float y : { -10.6f, -0.6f })
			strut(b, { x, y, 40.0f }, { x, y, 72.0f }, 1.0f, 1.0f);
	for (float x : { 22.4f, 33.6f })
	{
		b.tint = { 0.52f, 0.37f, 0.27f, 0.7f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.7f };
		b.rod({ x, 14.0f, 41.0f }, { x, -24.6f, 41.0f }, 1.5f, 8);
		b.use(b.tint);
		b.turned({ x, 2.0f, 41.0f }, { x, 3.0f, 41.0f }, { { 0.0f, 2.1f }, { 1.0f, 2.1f } }, 8);
		b.turned({ x, -14.0f, 41.0f }, { x, -13.0f, 41.0f }, { { 0.0f, 2.1f }, { 1.0f, 2.1f } }, 8);
	}
	gangway(b, { 28.6f, 18.0f, 72.2f }, { 28.6f, 0.4f, 72.2f }, 5.6f);
	gangway(b, { 28.6f, -11.6f, 72.2f }, { 28.6f, -28.8f, 72.2f }, 5.6f);
	gangway(b, { 23.4f, -5.6f, 72.2f }, { 3.2f, -5.6f, 72.2f }, 5.6f);
	auto edge = [&](V3 a, V3 c) { handrail(b, { a, c }, 4.0f, kHandrail, 6.0f); };
	for (int i = 0; i < 2; ++i)
	{
		const float x = 27.4f, y = at[i][1], q = i ? -1.0f : 1.0f;
		edge({ x - 6.2f, y - 6.2f, 72.2f }, { x - 6.2f, y + 6.2f, 72.2f });
		edge({ x + 6.2f, y - 6.2f, 72.2f }, { x + 6.2f, y - 1.6f, 72.2f });
		edge({ x + 6.2f, y + 1.6f, 72.2f }, { x + 6.2f, y + 6.2f, 72.2f });
		edge({ x - 6.2f, y + 6.2f * q, 72.2f }, { x + 6.2f, y + 6.2f * q, 72.2f });
	}
	edge({ -9.2f, -11.8f, 72.2f }, { 3.2f, -11.8f, 72.2f });
	edge({ -9.2f, 0.6f, 72.2f }, { 3.2f, 0.6f, 72.2f });
	edge({ -9.2f, -11.8f, 72.2f }, { -9.2f, -7.2f, 72.2f });
	edge({ -9.2f, -4.0f, 72.2f }, { -9.2f, 0.6f, 72.2f });
	edge({ 35.4f, -11.6f, 72.2f }, { 35.4f, 0.4f, 72.2f });
	// The houses.
	struct House { float x0, x1, y0, y1; Tint cap; };
	const House big = { -38.0f, 9.6f, 13.2f, 79.2f, pale }, small = { -35.4f, 0.4f, -60.0f, -25.6f, orange };
	for (const House &h : { big, small })
	{
		capped(b, rect(h.x0, h.x1, h.y0, h.y1), -0.2f, 40.0f, kWorksBrick, kGravelRoof, h.cap, 3.4f, 1.6f);
		b.tint = kGrimy;
		b.loft({ rectAt(h.x0 - 0.5f, h.x1 + 0.5f, h.y0 - 0.5f, h.y1 + 0.5f, -0.3f), rectAt(h.x0 - 0.5f, h.x1 + 0.5f, h.y0 - 0.5f, h.y1 + 0.5f, 1.6f), rectAt(h.x0, h.x1, h.y0, h.y1, 1.8f) }, false, false);
	}
	auto side = [](const House &h, Facing f) { return sideOf(f, h.x0, h.x1, h.y0, h.y1); };
	const WallSide bf = side(big, Front), bl = side(big, Left), bb = side(big, Back), sf = side(small, Front), sl = side(small, Left), sb = side(small, Back), sr = side(small, Right);
	auto way = [&](const WallSide &s, float a, float z) {
		b.tint = kStained;
		b.plaque(s.at(a, z + 7.0f), s.right, kUp, 8.6f, 14.4f, 0.35f);
		door(b, s.at(a, z, 0.3f), s.right, 7.0f, 13.0f, teal);
		b.tint = kStained;
		b.plaque(s.at(a + 0.3f, z + 9.6f, 0.95f), s.right, kUp, 2.4f, 1.8f, 0.1f);
		b.tint = { 0.95f, 0.72f, 0.40f, 0.3f };
		b.plaque(s.at(a, z + 16.0f), s.right, kUp, 1.6f, 1.2f, 1.4f, 0.2f);
		shining(b, { 1.0f, 0.80f, 0.45f }, [&] { b.plaque(s.at(a, z + 16.0f, 0.2f), s.right, kUp, 1.8f, 1.0f, 1.3f); });
	};
	const Pane barred = { 7.0f, 4.4f, 5, 1, { 0.20f, 0.20f, 0.19f, 0.6f, 0.0f, Plaster }, kPane, 0.4f }, wide = { 13.0f, 4.4f, 9, 1, barred.frame, kPane, 0.4f };
	way(bf, 33.0f, 0.0f);
	way(bb, 34.0f, 0.0f);
	way(bl, 26.0f, 0.0f);
	way(sf, 7.0f, 0.0f);
	way(sf, 27.0f, 0.0f);
	way(sl, 26.0f, 22.4f);
	way(sr, 10.0f, 22.4f);
	way(sb, 24.0f, 0.0f);
	glaze(b, bf, { { 14.0f, 28.0f }, { 53.0f, 28.0f } }, barred, 1u);
	glaze(b, bf, { { 33.0f, 28.0f } }, wide);
	glaze(b, bb, { { 14.0f, 28.0f }, { 54.0f, 28.0f } }, barred, 2u);
	glaze(b, bb, { { 34.0f, 28.0f } }, wide, 0u);
	glaze(b, bl, { { 12.0f, 28.0f }, { 23.0f, 28.0f }, { 34.0f, 28.0f } }, barred, 5u);
	glaze(b, sf, { { 7.0f, 28.0f }, { 27.0f, 28.0f } }, barred, 2u);
	glaze(b, sb, { { 7.0f, 28.0f }, { 17.0f, 28.0f }, { 27.0f, 28.0f } }, barred, 4u);
	glaze(b, sr, { { 27.0f, 28.0f } }, barred);
	b.tint = kGreyCase; // grilles of the cellar
	for (const WallSide &s : { bl, bf, sb, sr })
		b.louvre(s.at(s.width * 0.16f, 3.4f), s.right, kUp, 6.4f, 3.0f, 3, 0.4f);
	for (const WallSide &s : { bf, bb, bl, sf, sb })
		runs(b, s, { { s.width * 0.22f, 38.0f }, { s.width * 0.71f, 38.0f } }, 5.0f, 13.0f, { 0.20f, 0.13f, 0.10f, 0.9f, 0.0f, Marking, 0.38f, 0.22f, 0.15f });
	board(b, bf.at(52.0f, 9.0f), bf.right, kUp, { 7.0f, 4.6f, { 0.66f, 0.52f, 0.13f }, kIron, { 0.09f, 0.08f, 0.07f }, "XZ", Dead, 0.3f });
	board(b, bb.at(18.0f, 9.0f), bb.right, kUp, { 7.0f, 4.6f, { 0.66f, 0.52f, 0.13f }, kIron, { 0.09f, 0.08f, 0.07f }, "XO", Dead, 0.3f });
	// Rain pipes with a hopper under the parapet.
	auto spout = [&](const WallSide &s, float a) {
		b.tint = pale;
		b.plaque(s.at(a, 38.6f), s.right, kUp, 4.0f, 3.0f, 2.0f, 0.2f);
		const Firm firm(b);
		b.tint = kStained;
		pipe(b, { s.at(a, 37.4f, 1.0f), s.at(a, 3.0f, 1.0f), s.at(a, 1.0f, 2.8f) }, 0.6f, 6);
		repeat(b, kUp * 11.0f, 3);
		b.plaque(s.at(a, 8.0f), s.right, kUp, 2.0f, 0.6f, 1.7f);
		b.use(kStained);
	};
	spout(bf, 63.0f);
	spout(bl, 45.0f);
	spout(sb, 3.0f);
	spout(sr, 32.6f);
	// On the roofs: pyramids of tin with their pipes, boxes with lids.
	auto hood = [&](float x, float y, float tx, float ty) {
		tinHood(b, { x, y, 36.6f }, 6.4f, 4.8f);
		b.tint = kGrille;
		b.louvre({ x, y - 3.2f, 38.0f }, kFore, kUp, 5.0f, 2.0f, 3, 0.2f);
		b.louvre({ x + 3.2f, y, 38.0f }, kLeft, kUp, 5.0f, 2.0f, 3, 0.2f);
		b.tint = kGreyPipe;
		pipe(b, { { x - 2.0f, y, 37.8f }, { tx, y, 37.8f }, { tx, ty, 37.8f } }, 0.5f, 6);
	};
	hood(-13.4f, 66.0f, -36.0f, 66.4f);
	hood(-13.4f, 55.4f, -36.0f, 55.0f);
	hood(-13.4f, -52.6f, -27.0f, -57.6f);
	auto box = [&](float x, float y) {
		b.tint = kGreyCase;
		b.box(x - 3.4f, x + 3.4f, y - 3.2f, y + 3.2f, 36.6f, 38.6f, 0.2f);
		b.tint = kStained;
		b.box(x - 1.0f, x + 3.6f, y - 3.4f, y + 1.0f, 38.6f, 39.9f, 0.2f);
		b.tint = kDarkPipe;
		b.box(x - 3.6f, x - 1.6f, y - 2.6f, y + 3.0f, 38.6f, 40.6f, 0.2f);
		b.rod({ x + 1.6f, y + 2.2f, 38.6f }, { x + 1.6f, y + 2.2f, 41.0f }, 0.7f, 6);
	};
	box(-6.0f, 37.6f);
	box(-24.4f, 29.6f);
	box(-24.4f, -40.4f);
	// From the roofs up to the tanks: a flight of stairs, then a walk half way round.
	for (int i = 0; i < 2; ++i)
	{
		const float y = at[i][1], q = i ? -1.0f : 1.0f;
		const WallSide up = { { -9.6f, y + 2.2f, 0.0f }, kFore, 20.0f };
		flight(b, up, 0.0f, 37.0f, 15.0f, 49.0f, 0.0f, 4.4f, kHandrail);
		gangway(b, { 5.0f, y, 49.0f }, { 15.4f, y, 49.0f }, 4.4f);
		ringWalk(b, 27.4f, y, 49.0f, 11.9f, 16.2f, q > 0.0f ? 104.0f : 180.0f, q > 0.0f ? 180.0f : 256.0f, 5);
	}
	// The landings on both sides of the small house, each with its stairs.
	auto climb = [&](const WallSide &s, float a0, float a1, float turn) {
		landing(b, s, a0, a1, 22.4f, 5.6f, kHandrail);
		handrail(b, { s.at(a0, 22.4f, 5.4f), s.at(a1, 22.4f, 5.4f) }, 3.8f);
		flight(b, s, turn > 0.0f ? a1 : a0, 22.4f, (turn > 0.0f ? a1 : a0) - turn * 19.0f, 0.4f, 5.6f, 3.6f, kHandrail);
	};
	climb(sr, 2.0f, 34.0f, 1.0f);
	climb(sl, 2.0f, 34.0f, -1.0f);
	// Below: pipes between the tanks and into the houses, valves.
	rack(b, { 24.0f, 12.6f, 6.0f }, { 24.0f, -23.4f, 6.0f }, { { -3.0f, 0.0f, 0.9f, kYellowPipe }, { 0.0f, 0.0f, 1.2f, kGreyPipe }, { 2.8f, 0.0f, 0.7f, kRustBrown } }, 3);
	flanged(b, { { 9.4f, -5.6f, 7.0f }, { 18.0f, -5.6f, 7.0f }, { 24.0f, -5.6f, 7.0f } }, 1.1f, kGreyPipe, 7.0f);
	flanged(b, { { -12.0f, -14.0f, 5.0f }, { -12.0f, -26.0f, 5.0f } }, 1.0f, kYellowPipe, 7.0f);
	flanged(b, { { -8.0f, 5.0f, 5.0f }, { -8.0f, 13.6f, 5.0f } }, 1.0f, kGreyPipe, 6.0f);
	valve(b, { 13.6f, -5.6f, 8.0f }, kUp, 1.3f);
	valve(b, { 27.0f, -7.0f, 7.0f }, kUp, 1.2f);
	valve(b, { -12.0f, -20.0f, 6.0f }, kUp, 1.2f);
	drumsAt(b, { { 14.0f, 40.0f, 0.0f }, { 13.8f, 43.6f, 0.0f }, { 17.0f, 41.8f, 0.0f } }, kDrumBlue);

	colours(b, rect(big.x0, big.x1, big.y0, big.y1), 34.6f, 2.0f, 1.0f);
	colours(b, rect(small.x0, small.x1, small.y0, small.y1), 34.6f, 2.0f, 1.0f);
	sandbags(b, { 5.0f, 45.0f, 36.6f }, { 5.0f, 76.0f, 36.6f });
	sandbags(b, { 5.0f, 17.0f, 36.6f }, { 5.0f, 42.0f, 36.6f });
	sandbags(b, { -32.0f, 74.0f, 36.6f }, { -6.0f, 74.0f, 36.6f });
	sandbags(b, { -34.0f, 18.0f, 36.6f }, { -34.0f, 48.0f, 36.6f });
	sandbags(b, { -31.0f, -31.0f, 36.6f }, { -12.0f, -31.0f, 36.6f });
	sandbags(b, { -4.0f, -56.0f, 36.6f }, { -4.0f, -38.0f, 36.6f });
	sandbags(b, { 12.6f, 48.0f, 0.0f }, { 12.6f, 72.0f, 0.0f });
	sandbags(b, { -40.0f, 60.0f, 0.0f }, { -40.0f, 74.0f, 0.0f });
	sandbags(b, { -34.0f, 81.6f, 0.0f }, { -20.0f, 81.6f, 0.0f });
	coils(b, { { -36.8f, 14.4f, 40.0f }, { -36.8f, 78.0f, 40.0f } });
	coils(b, { { -34.2f, -58.8f, 40.0f }, { -34.2f, -27.0f, 40.0f } });
	nailed(b, bf, { { 14.0f, 28.0f }, { 53.0f, 28.0f } }, 7.0f, 4.4f);
	nailed(b, bl, { { 12.0f, 28.0f }, { 34.0f, 28.0f } }, 7.0f, 4.4f);
	{
		const ByMen men(b); // their flag flies the other way here
		const Aside aside(b);
		b.on("FLAGPOLE", "FLAGPOLE");
		b.tint = kWhiteTin;
		b.turned({ -18.3f, 49.4f, 34.6f }, { -18.3f, 49.4f, 64.0f }, { { 0.0f, 0.5f }, { 0.08f, 0.5f }, { 0.085f, 0.3f }, { 0.985f, 0.24f }, { 0.985f, 0.45f }, { 1.0f, 0.2f } }, 6);
		static const char *const joint[3] = { "HOUSECOLOR02", "HOUSECOLOR03", "HOUSECOLOR04" };
		const V3 foot[4] = { { -18.3f, 49.3f, 53.0f }, { -21.1f, 43.6f, 52.0f }, { -22.0f, 39.5f, 50.6f }, { -20.6f, 35.0f, 50.0f } };
		for (int i = 0; i < 3; ++i)
		{
			b.on(joint[i], std::string(joint[i]) + "|FLAGPOLE");
			b.tint = kTeam;
			auto ring = [&](V3 p) { const V3 t = { 0.1f, 0.0f, 0.0f }; return Ring{ p + t, p - t, p - t + kUp * 9.2f, p + t + kUp * 9.2f }; };
			b.block({ ring(foot[i]), ring(foot[i + 1]) });
		}
	}
}

// A long shed under a roof of bent sheets, a flat hall behind it with two tall columns; two broad tanks, pipes to them, two stacks.
void gasWorks(Builder &b)
{
	begin(b);
	b.gives(43.0f, -62.0f, 24.0f);
	b.gives(-30.0f, 44.0f, 14.0f);
	b.gives(16.0f, 22.0f, 14.0f);
	const Tint wall = { 0.43f, 0.345f, 0.265f, 0.9f, 0.0f, Plaster, 0.35f, 0.27f, 0.205f, 1.2f }, tin = { 0.42f, 0.42f, 0.44f, 0.5f, 0.25f, Wall }, white = { 0.64f, 0.635f, 0.595f, 0.55f, 0.05f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f }, plate = { 0.29f, 0.35f, 0.36f, 0.6f, 0.2f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.45f }, frameIron = { 0.46f, 0.42f, 0.33f, 0.6f, 0.2f, Bare, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f }, sheetRoof = { 0.46f, 0.475f, 0.48f, 0.7f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f };
	// The shed; its roof steeper towards the tanks, with a strip of panes under the ridge.
	const float y0 = 33.6f, y1 = 51.6f, ym = 43.4f;
	const WallSide left = { { 60.0f, y1, 0.0f }, kAft, 120.0f }, right = { { -60.0f, y0, 0.0f }, kFore, 120.0f }, ends[2] = { { { 60.0f, y0, 0.0f }, kLeft, y1 - y0 }, { { -60.0f, y1, 0.0f }, kRight, y1 - y0 } };
	b.tint = wall;
	wallShape(b, left, { { 0.0f, -0.2f }, { 120.0f, -0.2f }, { 120.0f, 21.6f }, { 0.0f, 21.6f } });
	wallShape(b, right, { { 0.0f, -0.2f }, { 120.0f, -0.2f }, { 120.0f, 22.6f }, { 0.0f, 22.6f } });
	for (int i = 0; i < 2; ++i)
	{
		const float peak = i ? y1 - ym : ym - y0;
		wallShape(b, ends[i], { { 0.0f, -0.2f }, { 18.0f, -0.2f }, { 18.0f, i ? 22.6f : 21.6f }, { peak, 31.0f }, { 0.0f, i ? 21.6f : 22.6f } });
	}
	b.tint = tin;
	auto slope = [&](float ya, float za, float yb, float zb, float x0, float x1) { ++b.shape; Ring r = { { x0, ya, za }, { x1, ya, za }, { x1, yb, zb }, { x0, yb, zb } }; if (cross(r[1] - r[0], r[2] - r[0]).z < 0.0f) std::reverse(r.begin(), r.end()); b.face(r); };
	slope(y1 + 1.4f, 20.6f, ym, 31.6f, -60.8f, 60.8f);
	slope(y0 - 1.0f, 22.6f, ym - 4.6f, 27.4f, -60.8f, 60.8f);
	b.tint = kPane; // the panes and their bars
	wallShape(b, { { -60.0f, ym - 4.6f, 0.0f }, kFore, 120.0f }, { { 0.0f, 27.3f }, { 120.0f, 27.3f }, { 120.0f, 31.2f }, { 0.0f, 31.2f } });
	shining(b, { 0.75f, 0.70f, 0.45f }, [&] { for (int i = 0; i < 6; ++i) sheet(b, { -50.0f + 20.0f * static_cast<float>(i), ym - 4.72f, 29.2f }, kFore, kUp, 17.0f, 3.0f); });
	b.tint = frameIron;
	repeat(b, { 7.5f, 0.0f, 0.0f }, 17);
	b.box(-60.3f, -59.7f, ym - 5.0f, ym - 4.5f, 27.2f, 31.2f);
	b.use(tin);
	stripe(b, -60.8f, 60.8f, ym - 5.2f, ym + 0.4f, 31.7f);
	b.tint = kTankSeam;
	stripe(b, -60.8f, 60.8f, y1 + 1.2f, y1 + 2.0f, 20.9f);
	sheet(b, { 0.0f, y1 + 2.0f, 20.3f }, kAft, kUp, 121.6f, 1.2f);
	repeat(b, { 6.0f, 0.0f, 0.0f }, 21); // ribs on the roof
	b.block({ { { -60.2f, y1 + 1.4f, 20.6f }, { -59.6f, y1 + 1.4f, 20.6f }, { -59.6f, y1 + 1.4f, 21.0f }, { -60.2f, y1 + 1.4f, 21.0f } }, { { -60.2f, ym, 31.6f }, { -59.6f, ym, 31.6f }, { -59.6f, ym, 32.0f }, { -60.2f, ym, 32.0f } } }, false, false);
	b.use(tin);
	b.tint = kGrimy;
	b.loft({ rectAt(-60.5f, 60.5f, y0 - 0.5f, y1 + 0.5f, -0.2f), rectAt(-60.5f, 60.5f, y0 - 0.5f, y1 + 0.5f, 1.8f), rectAt(-60.0f, 60.0f, y0, y1, 2.0f) }, false, false);
	// Its long wall: doors, windows, meters, and the pipes that run over it.
	const Tint door_ = { 0.27f, 0.17f, 0.125f, 0.7f, 0.0f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f };
	for (float a : { 24.0f, 73.0f, 100.0f })
		door(b, left.at(a, 0.0f), kAft, 4.6f, 9.0f, door_);
	for (const WallSide &s : ends)
		door(b, s.at(5.0f, 0.0f), s.right, 4.6f, 9.0f, door_);
	const Pane small = { 5.0f, 5.4f, 2, 2, kBlackFrame, kGreenPane, 0.3f };
	glaze(b, left, { { 34.0f, 7.6f }, { 41.4f, 7.6f }, { 86.0f, 7.6f }, { 111.0f, 7.6f } }, small, 0x5u);
	glaze(b, ends[0], { { 13.0f, 8.0f } }, small);
	glaze(b, ends[1], { { 13.0f, 8.0f } }, small);
	b.tint = kStained;
	for (float a : { 13.6f, 84.0f, 104.0f })
	{
		b.plaque(left.at(a, 14.4f), kAft, kUp, 4.6f, 3.6f, 1.2f, 0.2f);
		b.plaque(left.at(a + 0.6f, 14.6f, 1.2f), kAft, kUp, 2.0f, 1.6f, 0.2f);
	}
	board(b, left.at(92.4f, 8.6f), kAft, kUp, { 4.6f, 3.2f, { 0.66f, 0.52f, 0.13f }, kIron, { 0.09f, 0.08f, 0.07f }, "XF", Dead, 0.3f });
	auto along = [&](const Line &way, float r, Tint paint, float off) { Ring p; for (P2 q : way) p.push_back(left.at(q.x, q.y, off)); b.use(paint); pipe(b, p, r, 6); };
	along({ { 5.0f, 2.0f }, { 5.0f, 17.0f }, { 11.0f, 17.0f }, { 11.0f, 20.4f } }, 0.9f, kGreyPipe, 1.4f);
	along({ { 47.0f, 0.4f }, { 47.0f, 17.4f }, { 66.0f, 17.4f }, { 66.0f, 5.0f }, { 50.6f, 5.0f }, { 50.6f, 13.0f }, { 62.0f, 13.0f } }, 0.9f, kGreyPipe, 1.4f);
	along({ { 70.0f, 0.4f }, { 70.0f, 12.0f }, { 79.0f, 12.0f }, { 79.0f, 4.0f }, { 95.6f, 4.0f }, { 95.6f, 19.6f } }, 0.75f, kYellowPipe, 1.3f);
	along({ { 28.4f, 0.4f }, { 28.4f, 20.0f } }, 0.6f, kRustBrown, 1.0f);
	along({ { 106.6f, 0.4f }, { 106.6f, 20.0f } }, 0.6f, kRustBrown, 1.0f);
	for (P2 v : { P2{ 47.0f, 10.0f }, P2{ 66.0f, 11.0f }, P2{ 95.6f, 12.0f } })
		valve(b, left.at(v.x, v.y, 1.6f), kLeft, 1.2f);
	runs(b, left, { { 18.0f, 20.0f }, { 58.0f, 11.6f }, { 90.0f, 20.0f }, { 116.0f, 20.0f } }, 5.0f, 9.0f, { 0.13f, 0.10f, 0.085f, 0.9f, 0.0f, Marking, 0.27f, 0.21f, 0.16f });
	// Two stacks through its roof.
	for (float x : { 58.0f, 44.0f })
	{
		stack(b, x, 45.6f, 27.0f, 103.0f, 2.9f, 1.9f, 10, kStackStone, { { 0.52f, 0.61f }, { 0.82f, 0.90f } });
		b.tint = kTankSeam;
		b.loft({ flat(around(x, 45.6f, 3.6f, 10), 26.0f), flat(around(x, 45.6f, 3.6f, 10), 31.4f), flat(around(x, 45.6f, 2.8f, 10), 31.8f) }, false, false);
	}
	// The flat hall.
	const Line hall = rect(-50.0f, 25.4f, 0.8f, 34.0f);
	capped(b, hall, -0.2f, 17.6f, wall, sheetRoof, kDirtyConcrete, 1.4f, 1.0f);
	b.tint = kTankSeam;
	repeat(b, { 12.4f, 0.0f, 0.0f }, 6);
	b.box(-37.8f, -37.4f, 2.0f, 33.0f, 16.2f, 16.6f);
	b.use(kTankSeam);
	const WallSide hr = sideOf(Right, -50.0f, 25.4f, 0.8f, 34.0f), hf = sideOf(Front, -50.0f, 25.4f, 0.8f, 34.0f), hb = sideOf(Back, -50.0f, 25.4f, 0.8f, 34.0f);
	glaze(b, hr, { { 22.0f, 10.0f }, { 32.0f, 10.0f }, { 52.0f, 10.0f }, { 62.0f, 10.0f } }, { 6.0f, 4.4f, 2, 1, kBlackFrame, kGreenPane, 0.4f }, 0x6u);
	shutter(b, hf.at(16.0f, 0.0f), hf.right, 9.0f, 10.4f, kGreyCase);
	shutter(b, hb.at(12.0f, 0.0f), hb.right, 9.0f, 10.4f, kGreyCase);
	for (float x : { 17.0f, 8.4f }) // ducts from the shed
	{
		b.tint = kWhiteTin;
		b.rod({ x, 44.0f, 27.0f }, { x, 30.0f, 19.4f }, 2.1f, 10);
		b.rod({ x, 30.6f, 20.4f }, { x, 30.0f, 15.8f }, 2.1f, 10);
		b.use(kTankSeam);
		b.turned({ x, 36.6f, 22.98f }, { x, 35.7f, 22.49f }, { { 0.0f, 2.5f }, { 1.0f, 2.5f } }, 10);
	}
	vent(b, 14.0f, 9.0f, 16.0f, 6.0f, 4.4f);
	// Two columns: a boiler of blue iron with pipes up its sides, a tower of angle iron round the pipe above it, decks.
	for (int i = 0; i < 2; ++i)
	{
		const Firm firm(b);
		const float x = i ? -53.6f : -14.4f, y = i ? -7.0f : 25.0f, base = i ? 0.0f : 16.0f, top = i ? 56.0f : 52.0f;
		b.tint = plate;
		b.box(x - 7.6f, x + 7.6f, y - 7.6f, y + 7.6f, base, top, 0.7f);
		for (int f = 0; f < 4; ++f)
		{
			const WallSide s = sideOf(static_cast<Facing>(f), x - 7.6f, x + 7.6f, y - 7.6f, y + 7.6f);
			b.tint = kGreyPipe;
			b.use(kGreyPipe);
			for (float a : { 2.4f, 5.0f })
				pipe(b, { s.at(a, base + 1.0f, 1.0f), s.at(a, top - 6.0f + a, 1.0f), s.at(a, top - 6.0f + a, -1.0f) }, 0.75f, 6);
			b.use(f & 1 ? kYellowPipe : kRustBrown);
			pipe(b, { s.at(12.4f, base + 1.0f, 0.9f), s.at(12.4f, top + 1.0f, 0.9f), s.at(12.4f, top + 1.0f, -3.0f) }, 0.6f, 6);
			b.tint = kTankSeam;
			for (float z : { base + 10.0f, top - 9.0f })
				b.plaque(s.at(7.6f, z), s.right, kUp, 15.4f, 0.9f, 2.0f);
			b.tint = kStained;
			b.plaque(s.at(8.8f, (base + top) * 0.5f), s.right, kUp, 3.6f, 9.0f, 0.4f, 0.2f);
		}
		valve(b, { x + 7.8f, y + 5.0f, base + 17.0f }, kFore, 1.1f);
		b.tint = kRustBrown;
		b.rod({ x, y, top - 0.4f }, { x, y, 101.0f }, 2.0f, 8);
		b.use(kGreyPipe);
		for (float k : { -1.0f, 1.0f })
			tube(b, { x + k * 3.0f, y + 2.6f, top }, { x + k * 3.0f, y + 2.6f, 98.0f }, 0.6f);
		lattice(b, x, y, 4.9f, top - 0.6f, 103.0f, 5, 0.34f, frameIron);
		b.tint = kStained;
		b.box(x - 5.2f, x + 5.2f, y - 5.2f, y + 5.2f, 102.0f, 102.7f);
		b.tint = kGreyPipe;
		b.turned({ x, y, 102.6f }, { x, y, 104.0f }, { { 0.0f, 2.6f }, { 1.0f, 2.6f }, { 1.0f, 1.4f }, { 0.7f, 1.4f } }, 8, false);
		auto platform = [&](float z, float wx, float wy) {
			deck(b, x - wx, x + wx, y - wy, y + wy, z);
			handrail(b, { { x - wx, y - wy, z }, { x + wx, y - wy, z }, { x + wx, y + wy, z }, { x - wx, y + wy, z }, { x - wx, y - wy, z } }, 3.2f, kHandrail, 7.0f);
		};
		platform(top + 0.2f, 8.6f, 8.6f);
		platform(i ? 76.0f : 85.6f, i ? 6.8f : 12.0f, i ? 11.0f : 6.8f);
		platform(i ? 87.0f : 70.0f, i ? 9.4f : 6.8f, 6.8f);
		if (i)
			platform(26.0f, 10.0f, 12.0f);
		rungs(b, { x + 5.6f, y - 3.0f, top }, { x + 5.6f, y - 3.0f, 102.0f }, kLeft, 2.0f);
		cagedLadder(b, { x - 8.8f, y - 4.0f, i ? 0.0f : 16.4f }, { x - 8.8f, y - 4.0f, top }, kAft, 2.4f, false);
	}
	// Two broad tanks, their tops ribbed; the pipe that comes to the middle in its housing.
	for (float x : { 43.0f, -43.0f })
	{
		const float y = -62.4f, r = 33.4f;
		b.tint = kGrimy;
		b.loft({ flat(around(x, y, r + 0.8f, 20, 9.0f), -0.2f), flat(around(x, y, r + 0.8f, 20, 9.0f), 1.0f), flat(around(x, y, r, 20, 9.0f), 1.1f) }, false, false);
		vessel(b, x, y, r, 20, 9.0f, 0.0f, 20.8f, 26.0f, white, { 7.0f, 14.0f }, 0.17f);
		rusted(b, x, y, r, 20, 9.0f, 20.0f, 9.0f);
		b.tint = kTankSeam; // ribs
		for (float a : { 215.0f, 250.0f, 305.0f, 340.0f, 20.0f, 160.0f })
			strut(b, onRing(x, y, 25.0f, 6.4f, a), onRing(x, y, 21.2f, 32.6f, a), 0.7f, 0.5f);
		b.tint = kGreyCase;
		b.box(x - 7.4f, x + 7.4f, -52.6f, -27.4f, 21.0f, 25.2f, 0.8f);
		b.tint = kTankSeam;
		b.box(x - 7.8f, x + 7.8f, -31.0f, -29.6f, 20.8f, 25.6f, 0.2f);
		b.louvre({ x, -48.0f, 25.2f }, kFore, kLeft, 9.0f, 5.0f, 3, 0.4f);
		b.tint = kDarkPipe;
		b.turned({ x, y, 24.6f }, { x, y, 27.0f }, { { 0.0f, 4.6f }, { 0.5f, 4.6f }, { 0.55f, 3.0f }, { 1.0f, 3.0f } }, 14);
		pipe(b, { onRing(x, y, 24.0f, 16.0f, 300.0f), onRing(x, y, 25.6f, 16.0f, 300.0f), onRing(x, y, 23.6f, 24.0f, 306.0f), onRing(x, y, 22.6f, 24.0f, 306.0f) }, 0.7f, 6);
		b.tint = kTankSeam;
		const V3 hatch = onRing(x, y, 21.9f, 27.0f, 240.0f);
		b.turned(hatch, hatch + kUp * 1.0f, { { 0.0f, 1.8f }, { 1.0f, 1.8f } }, 10);
		rungs(b, { x + (x > 0.0f ? 34.4f : -34.4f), y, 0.6f }, { x + (x > 0.0f ? 34.4f : -34.4f), y, 21.0f }, kLeft, 2.4f);
	}
	// The pipes to them, on stands; a field of pipes in between.
	const std::vector<Lane> four = { { -3.8f, 0.0f, 0.9f, kGreyPipe }, { -1.4f, 0.0f, 1.0f, kYellowPipe }, { 1.4f, 0.0f, 1.3f, kGreyPipe }, { 4.0f, 0.0f, 0.7f, kRustBrown } }, high = { { -2.6f, 0.0f, 0.8f, kDarkPipe }, { 0.0f, 0.0f, 0.8f, kGreyPipe }, { 2.6f, 0.0f, 0.8f, kYellowPipe } };
	for (float x : { 42.4f, -42.0f })
	{
		rack(b, { x, x > 0.0f ? 33.8f : 1.0f, 8.6f }, { x, -30.0f, 8.6f }, four, x > 0.0f ? 5 : 3);
		rack(b, { x, x > 0.0f ? 33.8f : 1.0f, 16.0f }, { x, -30.0f, 16.0f }, high, x > 0.0f ? 5 : 3);
	}
	rack(b, { 37.6f, -8.0f, 8.6f }, { -37.4f, -8.0f, 8.6f }, { { -4.0f, 0.0f, 0.9f, kGreyPipe }, { 0.0f, 0.0f, 1.0f, kYellowPipe }, { 3.4f, 0.0f, 0.8f, kDarkPipe } }, 5);
	rack(b, { 37.6f, -20.6f, 8.6f }, { -37.4f, -20.6f, 8.6f }, { { -4.0f, 0.0f, 1.3f, kGreyPipe }, { 0.0f, 0.0f, 0.9f, kDarkPipe }, { 3.0f, 0.0f, 0.8f, kRustBrown } }, 5);
	for (float x : { 24.0f, 6.0f, -18.0f })
	{
		flanged(b, { { x, -24.8f, 11.0f }, { x, -3.6f, 11.0f } }, 0.9f, x > 0.0f ? kGreyPipe : kYellowPipe, 9.0f);
		valve(b, { x, -14.0f, 11.8f }, kUp, 1.3f);
	}
	b.tint = kGreyCase; // a pump on its block
	b.box(12.0f, 20.0f, -17.0f, -11.0f, 0.0f, 3.0f, 0.3f);
	b.rod({ 13.0f, -14.0f, 5.4f }, { 19.0f, -14.0f, 5.4f }, 2.4f, 10);

	colours(b, rect(-60.4f, 60.4f, y0, y1), 18.4f, 1.6f, 1.6f);
	{
		const ByMen men(b);
		b.tint = kTeam;
		for (float x : { 43.0f, -43.0f })
			b.loft({ flat(around(x, -62.4f, 33.4f, 20, 9.0f), 17.4f), flat(around(x, -62.4f, 33.9f, 20, 9.0f), 17.5f), flat(around(x, -62.4f, 33.9f, 20, 9.0f), 19.2f), flat(around(x, -62.4f, 33.4f, 20, 9.0f), 19.3f) }, false, false);
	}
	for (float x : { 21.0f, -40.0f, -10.0f, 32.0f })
		sandbags(b, { x - 12.0f, x == 21.0f || x == -40.0f ? 55.4f : 55.0f, 0.0f }, { x + 9.0f, 55.0f, 0.0f });
	sandbags(b, { 62.0f, 37.0f, 0.0f }, { 62.0f, 53.0f, 0.0f });
	sandbags(b, { -62.0f, 37.0f, 0.0f }, { -62.0f, 53.0f, 0.0f });
	sandbags(b, { -46.0f, 6.0f, 16.2f }, { -46.0f, 32.0f, 16.2f });
	sandbags(b, { 21.4f, 8.0f, 16.2f }, { 21.4f, 30.0f, 16.2f });
	for (float k : { 1.0f, -1.0f })
	{
		coils(b, { { k * 50.0f, -99.0f, 0.2f }, { k * 74.0f, -86.0f, 0.2f }, { k * 79.0f, -54.0f, 0.2f }, { k * 62.0f, -26.0f, 0.2f } });
		coils(b, { { k * 17.0f, -93.0f, 0.2f }, { k * 46.0f, -99.0f, 0.2f } });
	}
	coils(b, { { -34.0f, 4.0f, 17.0f }, { 20.0f, 4.0f, 17.0f } });
	flagOfTheirs(b, { 9.4f, 45.9f, 32.0f });
}

// Two long houses of brick with a tall chimney on the second, three tanks of water behind them, pipes from one to the next.
void waterWorks(Builder &b)
{
	begin(b);
	b.gives(70.0f, -40.0f, 14.0f);
	b.gives(-66.0f, 4.0f, 15.0f);
	b.gives(0.0f, 20.0f, 12.0f);
	const Tint brick = { 0.59f, 0.40f, 0.26f, 0.88f, 0.0f, Brick, 0.47f, 0.295f, 0.18f }, cap = { 0.42f, 0.42f, 0.36f, 0.9f, 0.0f, Concrete }, roof = { 0.33f, 0.345f, 0.355f, 0.95f, 0.0f, Concrete }, wet = { 0.40f, 0.50f, 0.48f, 0.9f, 0.0f, Plaster, 0.50f, 0.42f, 0.32f, 0.6f }, ochre = { 0.54f, 0.38f, 0.19f, 0.88f, 0.0f, Brick, 0.42f, 0.27f, 0.12f }, block = { 0.55f, 0.53f, 0.40f, 0.9f, 0.0f, Concrete }, water = { 0.66f, 0.625f, 0.575f, 0.6f, 0.05f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.45f }, pane = { 0.36f, 0.34f, 0.40f, 0.12f };
	const Line front = rect(53.0f, 86.4f, -63.6f, 69.4f), back = rect(-15.4f, 18.0f, -63.6f, 69.4f);
	for (const Line &p : { front, back })
	{
		capped(b, p, -0.2f, 25.4f, brick, roof, cap, 2.6f, 2.4f);
		b.tint = wet;
		b.loft({ flat(grown(p, 0.3f), -0.2f), flat(grown(p, 0.3f), 2.6f) }, false, false);
	}
	auto side = [&](const Line &p, Facing f) { return sideOf(f, p[0].x, p[1].x, p[0].y, p[2].y); };
	const WallSide ff = side(front, Front), fl = side(front, Left), fr = side(front, Right), fb = side(front, Back), sf = side(back, Front), sl = side(back, Left), sr = side(back, Right), sb = side(back, Back);
	auto works = [&](const WallSide &s, const Spots &at, uint32_t lamps) {
		put(b, s, at);
		b.tint = cap;
		b.plaque(s.at(at[0].x, at[0].y), s.right, kUp, 20.4f, 11.0f, 0.45f);
		b.plaque(s.at(at[0].x, at[0].y - 5.9f), s.right, kUp, 21.6f, 1.0f, 1.2f);
		b.use(cap);
		WallSide in = s;
		in.from = s.at(0.0f, 0.0f, 0.2f);
		glaze(b, in, at, { 18.6f, 9.0f, 5, 2, { 0.21f, 0.22f, 0.20f, 0.6f, 0.0f, Plaster }, pane, 0.0f }, lamps);
	};
	works(ff, { { 16.0f, 12.0f }, { 45.0f, 12.0f }, { 88.0f, 12.0f } }, 2u);
	works(fl, { { 16.7f, 12.0f } }, 1u);
	works(sl, { { 16.7f, 12.0f } }, 0u);
	works(fr, { { 16.7f, 12.0f } }, 1u);
	works(sb, { { 30.0f, 12.0f }, { 104.0f, 12.0f } }, 1u);
	auto gate = [&](const WallSide &s, float a) {
		b.tint = cap;
		b.plaque(s.at(a, 8.2f), s.right, kUp, 15.4f, 17.0f, 1.6f, 0.2f);
		door(b, s.at(a - 3.1f, 0.0f, 1.5f), s.right, 6.0f, 14.0f, kBlueDoor);
		door(b, s.at(a + 3.1f, 0.0f, 1.5f), s.right, 6.0f, 14.0f, kBlueDoor);
		b.tint = { 0.95f, 0.72f, 0.40f, 0.3f };
		b.plaque(s.at(a, 18.4f), s.right, kUp, 2.2f, 1.2f, 1.6f, 0.2f);
		shining(b, { 1.0f, 0.80f, 0.45f }, [&] { b.plaque(s.at(a, 18.4f, 0.2f), s.right, kUp, 2.4f, 1.0f, 1.5f); });
	};
	gate(ff, 122.0f);
	gate(sr, 16.4f);
	board(b, ff.at(106.0f, 12.0f), ff.right, kUp, { 9.0f, 5.0f, { 0.16f, 0.31f, 0.42f }, kStained, { 0.72f, 0.74f, 0.70f }, "WTW", Lantern, 0.3f });
	for (const WallSide &s : { ff, fb, sf, sb })
		runs(b, s, { { s.width * 0.23f, 23.8f }, { s.width * 0.60f, 23.8f }, { s.width * 0.92f, 23.8f } }, 6.0f, 9.0f, { 0.26f, 0.18f, 0.13f, 0.9f, 0.0f, Marking, 0.42f, 0.28f, 0.19f });
	// On the first roof a raised strip with three short stacks; on the second the block that carries the chimney, two stacks.
	capped(b, rect(63.0f, 76.4f, -30.0f, 36.4f), 22.6f, 28.8f, cap, roof, cap, 1.2f, 1.4f);
	for (float y : { 28.4f, 18.4f, -21.8f })
		stack(b, 69.6f, y, 27.4f, 38.4f, 1.35f, 1.1f, 8, ochre);
	vent(b, 58.4f, 50.0f, 22.8f, 5.0f, 7.0f);
	vent(b, 58.4f, -46.0f, 22.8f, 5.0f, 7.0f);
	capped(b, rect(-9.0f, 11.0f, 14.4f, 45.6f), 22.6f, 39.6f, block, roof, cap, 1.0f, 1.6f);
	const WallSide house = sideOf(Front, -9.0f, 11.0f, 14.4f, 45.6f), rear = sideOf(Back, -9.0f, 11.0f, 14.4f, 45.6f);
	door(b, house.at(6.0f, 22.8f), house.right, 4.4f, 8.6f, kBlueDoor);
	for (const WallSide &s : { house, rear })
	{
		b.tint = kGrille;
		b.louvre(s.at(20.0f, 31.0f), s.right, kUp, 9.0f, 5.0f, 5, 0.4f);
		runs(b, s, { { 11.6f, 37.6f }, { 28.0f, 37.6f } }, 3.6f, 8.0f, { 0.30f, 0.28f, 0.19f, 0.9f, 0.0f, Marking, 0.46f, 0.44f, 0.33f });
	}
	stack(b, 1.0f, 32.4f, 38.6f, 123.6f, 5.0f, 3.5f, 12, ochre, { { 0.90f, 0.995f }, { 0.0f, 0.06f } }, { 0.27f, 0.155f, 0.10f, 0.8f, 0.0f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f });
	b.tint = kRustBrown; // hoops, a ladder
	for (float t : { 0.2f, 0.4f, 0.6f, 0.78f })
	{
		const float r = 5.0f - 1.5f * t, z = 38.6f + 85.0f * t;
		b.loft({ flat(around(1.0f, 32.4f, r, 12), z), flat(around(1.0f, 32.4f, r + 0.3f, 12), z + 0.05f), flat(around(1.0f, 32.4f, r + 0.3f, 12), z + 0.8f), flat(around(1.0f, 32.4f, r, 12), z + 0.85f) }, false, false);
	}
	rungs(b, { 6.6f, 32.4f, 39.0f }, { 5.1f, 32.4f, 121.0f }, kLeft, 2.0f);
	for (float x : { 10.4f, -7.0f })
	{
		stack(b, x, -52.8f, 22.8f, 70.0f, 3.0f, 2.0f, 10, ochre, { { 0.90f, 0.99f }, { 0.0f, 0.07f } }, { 0.27f, 0.155f, 0.10f, 0.8f, 0.0f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f });
		b.tint = kRustBrown;
		b.loft({ flat(around(x, -52.8f, 2.6f, 10), 46.0f), flat(around(x, -52.8f, 2.85f, 10), 46.1f), flat(around(x, -52.8f, 2.85f, 10), 46.8f), flat(around(x, -52.8f, 2.6f, 10), 46.9f) }, false, false);
	}
	fans(b, { 6.0f, -14.0f, 22.8f }, kLeft, 2, 6.4f, 3.4f, kGreyCase);
	// The tanks.
	const float ys[3] = { 55.6f, 4.4f, -47.0f }, lids[3][2] = { { 8.0f, -4.0f }, { 9.6f, 6.0f }, { 0.0f, 9.0f } };
	for (int i = 0; i < 3; ++i)
	{
		const float x = -66.4f, y = ys[i], r = 19.0f;
		const bool was = b.rooted;
		b.rooted = i == 1; // only the one in the middle gives way
		b.tint = kGrimy;
		b.loft({ flat(around(x, y, r + 0.9f, 14, 6.0f), -0.2f), flat(around(x, y, r + 0.9f, 14, 6.0f), 1.6f), flat(around(x, y, r, 14, 6.0f), 1.8f) }, false, false);
		b.tint = water;
		b.loft({ flat(around(x, y, r, 14, 6.0f), 0.0f), flat(around(x, y, r, 14, 6.0f), 51.0f), flat(around(x, y, 2.0f, 14, 6.0f), 52.4f) }, false, true);
		b.tint = kTankSeam;
		for (float z : { 13.0f, 26.0f, 39.0f })
			b.loft({ flat(around(x, y, r, 14, 6.0f), z), flat(around(x, y, r + 0.25f, 14, 6.0f), z + 0.05f), flat(around(x, y, r + 0.25f, 14, 6.0f), z + 0.55f), flat(around(x, y, r, 14, 6.0f), z + 0.6f) }, false, false);
		b.loft({ flat(around(x, y, r, 14, 6.0f), 50.4f), flat(around(x, y, r + 0.45f, 14, 6.0f), 50.5f), flat(around(x, y, r + 0.45f, 14, 6.0f), 51.5f), flat(around(x, y, r - 0.5f, 14, 6.0f), 51.6f) }, false, false);
		rusted(b, x, y, r, 14, 6.0f, 50.2f, 20.0f);
		const V3 lid = { x + lids[i][0], y + lids[i][1], 51.6f };
		b.tint = kWhiteTin;
		b.turned(lid, lid + kUp * 1.3f, { { 0.0f, 4.4f }, { 0.6f, 4.4f }, { 1.0f, 3.9f } }, 14);
		b.tint = kIron;
		b.stamps.clear();
		for (int k = 0; k < 10; ++k)
			b.stamps.push_back({ b.part, onRing(lid.x, lid.y, 0.0f, 3.9f, 36.0f * static_cast<float>(k)) - onRing(lid.x, lid.y, 0.0f, 3.9f, 0.0f) });
		b.turned(onRing(lid.x, lid.y, 52.6f, 3.9f, 0.0f), onRing(lid.x, lid.y, 53.2f, 3.9f, 0.0f), { { 0.0f, 0.35f }, { 1.0f, 0.35f } }, 5);
		b.use(kIron);
		b.tint = kGreyPipe;
		b.turned({ x - 7.0f, y - 5.0f, 51.8f }, { x - 7.0f, y - 5.0f, 54.0f }, { { 0.0f, 0.9f }, { 0.6f, 0.9f }, { 0.62f, 1.6f }, { 1.0f, 0.6f } }, 8);
		b.rooted = was;
	}
	{
		const Firm firm(b);
		cagedLadder(b, { -46.2f, 55.6f, 1.0f }, { -46.2f, 55.6f, 53.0f }, kFore, 2.8f);
		gangway(b, { -66.4f, 37.0f, 52.6f }, { -66.4f, 23.0f, 52.6f }, 4.4f);
		gangway(b, { -66.4f, -14.2f, 52.6f }, { -66.4f, -28.4f, 52.6f }, 4.4f);
	}
	// Pipes: between the houses, from the chimney's block to the tanks, and the long rack behind.
	const std::vector<Lane> pair = { { -3.6f, 0.0f, 1.5f, kGreyPipe }, { 0.4f, 0.0f, 0.8f, kDarkPipe }, { 3.4f, 0.0f, 1.2f, kGreyPipe } };
	for (float y : { 44.8f, -46.0f })
	{
		rack(b, { 53.2f, y, 8.0f }, { 17.8f, y, 8.0f }, pair, 3);
		rack(b, { 53.2f, y, 17.0f }, { 17.8f, y, 17.0f }, { { -3.0f, 0.0f, 0.8f, kDarkPipe }, { 1.4f, 0.0f, 0.8f, kGreyPipe } }, 3);
	}
	rack(b, { -15.0f, 30.0f, 10.0f }, { -72.0f, 30.0f, 10.0f }, { { -8.0f, 0.0f, 1.0f, kDarkPipe }, { -4.0f, 0.0f, 2.0f, kGreyPipe }, { 0.4f, 0.0f, 1.1f, kGreyPipe }, { 4.0f, 0.0f, 1.6f, kGreyPipe } }, 4);
	rack(b, { -8.6f, 30.0f, 32.0f }, { -50.0f, 30.0f, 32.0f }, { { -5.0f, 0.0f, 0.9f, kGreyPipe }, { 0.0f, 0.0f, 1.3f, kGreyPipe }, { 4.4f, 0.0f, 0.8f, kDarkPipe } }, 3);
	flanged(b, { { -30.0f, 26.0f, 10.0f }, { -30.0f, 26.0f, 22.0f }, { -30.0f, 26.0f, 32.0f } }, 1.0f, kGreyPipe, 8.0f);
	flanged(b, { { -42.0f, 34.0f, 10.0f }, { -42.0f, 34.0f, 32.0f } }, 1.0f, kDarkPipe, 8.0f);
	rack(b, { -15.0f, -47.0f, 12.0f }, { -48.0f, -47.0f, 12.0f }, { { -5.0f, 0.0f, 1.3f, kGreyPipe }, { 4.6f, 0.0f, 0.8f, kDarkPipe } }, 3);
	for (V3 v : { V3{ -24.0f, 34.0f, 12.0f }, V3{ -56.0f, 34.0f, 12.0f }, V3{ 34.0f, 41.2f, 9.6f }, V3{ 34.0f, -49.6f, 9.6f }, V3{ -30.0f, -52.0f, 13.4f } })
		valve(b, v, kUp, 1.5f);
	const V3 r0 = { -90.0f, 68.0f, 0.0f }, r1 = { -90.0f, -62.0f, 0.0f };
	rack(b, r0 + kUp * 6.0f, r1 + kUp * 6.0f, { { -3.4f, 0.0f, 1.4f, kGreyPipe }, { 0.0f, 0.0f, 0.9f, kDarkPipe }, { 3.0f, 0.0f, 1.0f, kGreyPipe } }, 7);
	rack(b, r0 + kUp * 16.0f, r1 + kUp * 16.0f, { { -2.6f, 0.0f, 0.8f, kDarkPipe }, { 0.6f, 0.0f, 1.5f, kGreyPipe }, { 3.6f, 0.0f, 0.7f, kGreyPipe } }, 7);
	rack(b, r0 + kUp * 27.0f, r1 + kUp * 27.0f, { { -1.6f, 0.0f, 0.8f, kGreyPipe }, { 1.4f, 0.0f, 0.8f, kDarkPipe } }, 7);
	for (float y : ys)
	{
		flanged(b, { { -90.0f, y, 27.0f }, { -90.0f, y, 34.0f }, { -84.6f, y, 34.0f } }, 1.0f, kGreyPipe, 20.0f);
		flanged(b, { { -90.0f, y + 6.0f, 16.0f }, { -84.0f, y + 6.0f, 16.0f } }, 1.3f, kGreyPipe, 20.0f);
		valve(b, { -89.0f, y + 6.0f, 17.4f }, kUp, 1.5f);
	}

	colours(b, front, 21.6f, 1.9f, 0.9f);
	colours(b, back, 21.6f, 1.9f, 0.9f);
	sandbags(b, { -10.0f, 65.4f, 22.8f }, { 13.0f, 65.4f, 22.8f });
	sandbags(b, { 58.0f, -59.6f, 22.8f }, { 78.0f, -59.6f, 22.8f });
	sandbags(b, { 82.4f, 38.0f, 22.8f }, { 82.4f, 62.0f, 22.8f });
	sandbags(b, { 82.4f, -57.0f, 22.8f }, { 82.4f, -33.0f, 22.8f });
	sandbags(b, { 89.4f, -20.0f, 0.0f }, { 89.4f, 22.0f, 0.0f });
	sandbags(b, { 20.0f, -66.8f, 0.0f }, { 50.0f, -66.8f, 0.0f });
	coils(b, { { 22.0f, 69.0f, 0.2f }, { 50.0f, 69.0f, 0.2f } });
	coils(b, { { -50.0f, -60.6f, 5.0f }, { -14.0f, -60.6f, 5.0f } });
	coils(b, { { -97.0f, 70.0f, 0.2f }, { -97.0f, -66.0f, 0.2f } });
	coils(b, { { 88.6f, -64.0f, 0.2f }, { 88.6f, -24.0f, 0.2f } });
	nailed(b, ff, { { 16.0f, 12.0f }, { 88.0f, 12.0f } }, 18.6f, 9.0f);
	flagOfTheirs(b, { -67.8f, 5.5f, 52.0f });
}

// An oil refinery: two long houses, a tall boiler house caged in pipes with three chimneys, two tanks, pipes over everything.
void oilRefinery(Builder &b)
{
	begin(b);
	b.gives(48.0f, 14.0f, 16.0f);
	b.gives(2.0f, -44.0f, 15.0f);
	b.gives(1.0f, 52.8f, 13.0f);
	const Tint wall = { 0.53f, 0.47f, 0.36f, 0.9f, 0.0f, Plaster, 0.38f, 0.30f, 0.20f, 1.1f }, stone = { 0.36f, 0.27f, 0.18f, 0.9f, 0.0f, Brick, 0.27f, 0.20f, 0.13f }, cap = { 0.58f, 0.50f, 0.37f, 0.85f, 0.0f, Concrete }, roof = { 0.27f, 0.295f, 0.275f, 0.95f, 0.0f, Concrete }, bluePipe = { 0.20f, 0.25f, 0.29f, 0.5f, 0.2f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f }, orange = { 0.37f, 0.225f, 0.135f, 0.6f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.6f }, shell = { 0.60f, 0.61f, 0.60f, 0.5f, 0.05f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.7f }, yellow = { 0.52f, 0.42f, 0.08f, 0.5f, 0.0f, Bare, 0.0f, 0.0f, 0.0f, 0.0f, 0.35f };
	const Line front = rect(36.4f, 59.6f, -45.4f, 47.6f), back = rect(-9.8f, 13.0f, -70.4f, 22.6f);
	for (const Line &p : { front, back })
	{
		capped(b, p, 5.0f, 20.0f, wall, roof, cap, 1.8f, 1.0f);
		b.tint = stone;
		b.loft({ flat(grown(p, 0.35f), -0.2f), flat(grown(p, 0.35f), 5.4f), flat(p, 5.6f) }, false, false);
	}
	auto side = [&](const Line &p, Facing f) { return sideOf(f, p[0].x, p[1].x, p[0].y, p[2].y); };
	auto dress = [&](const Line &p, bool lamps) {
		for (Facing f : { Front, Back })
		{
			const WallSide s = side(p, f);
			for (float a : { 16.0f, 47.0f, 78.0f })
			{
				b.tint = cap;
				b.plaque(s.at(a, 6.0f), s.right, kUp, 8.6f, 12.2f, 0.6f);
				for (float k : { -1.8f, 1.8f })
					door(b, s.at(a + k, 0.0f, 0.5f), s.right, 3.5f, 10.4f, kGreyCase);
			}
			glaze(b, s, { { 30.0f, 12.6f }, { 62.0f, 12.6f }, { 88.0f, 12.6f } }, { 6.0f, 3.6f, 3, 0, kBlackFrame, kPane, 0.4f }, lamps ? 5u : 2u);
			runs(b, s, { { 7.0f, 18.4f }, { 39.0f, 18.4f }, { 70.0f, 18.4f } }, 6.0f, 9.0f, { 0.24f, 0.18f, 0.12f, 0.9f, 0.0f, Marking, 0.40f, 0.34f, 0.25f });
		}
		for (Facing f : { Left, Right })
		{
			const WallSide s = side(p, f);
			b.tint = kGrille;
			b.louvre(s.at(11.0f, 13.4f), s.right, kUp, 5.6f, 3.6f, 4, 0.4f);
			b.tint = kGreyPipe;
			pipe(b, { s.at(3.4f, 0.0f, 1.0f), s.at(3.4f, 8.0f, 1.0f), s.at(8.4f, 8.0f, 1.0f), s.at(8.4f, 0.0f, 1.0f) }, 0.5f, 6);
			b.box(s.at(5.9f, 0.0f, 0.0f).x - 1.2f, s.at(5.9f, 0.0f, 0.0f).x + 1.2f, std::min(s.at(0.0f, 0.0f, 0.0f).y, s.at(0.0f, 0.0f, 2.0f).y), std::max(s.at(0.0f, 0.0f, 0.0f).y, s.at(0.0f, 0.0f, 2.0f).y), 1.0f, 5.0f, 0.2f);
		}
	};
	dress(front, true);
	dress(back, false);
	board(b, side(front, Front).at(31.4f, 7.6f), kLeft, kUp, { 5.6f, 3.6f, { 0.64f, 0.51f, 0.10f }, kIron, { 0.09f, 0.08f, 0.07f }, "ZX", Dead, 0.3f });
	board(b, side(back, Front).at(63.0f, 7.0f), kLeft, kUp, { 5.6f, 3.6f, { 0.64f, 0.51f, 0.10f }, kIron, { 0.09f, 0.08f, 0.07f }, "XC", Dead, 0.3f });
	capped(b, rect(44.4f, 53.0f, -22.4f, 24.6f), 18.0f, 24.0f, cap, roof, cap, 0.8f, 0.8f);
	stubs(b, { { 48.8f, 19.0f, 23.2f }, { 48.8f, 7.0f, 23.2f }, { 48.8f, -5.0f, 23.2f }, { 48.8f, -16.6f, 23.2f } }, 0.8f, 6.6f);
	for (float y : { 11.0f, -1.2f })
		stack(b, 7.0f, y, 18.2f, 39.0f, 1.9f, 1.7f, 8, kStackStone);
	{
		const Firm firm(b); // thin pipes at the ends of the houses
		b.use(kGreyPipe);
		for (V3 p : { V3{ 39.6f, 49.4f, 0.0f }, V3{ 5.0f, -72.0f, 0.0f } })
			b.turned(p, p + kUp * 22.0f, { { 0.0f, 0.9f }, { 0.93f, 0.9f }, { 0.94f, 1.3f }, { 1.0f, 1.3f }, { 1.0f, 0.8f } }, 6);
		b.turned({ -57.6f, 53.0f, 0.0f }, { -57.6f, 53.0f, 62.0f }, { { 0.0f, 1.2f }, { 0.97f, 1.1f }, { 0.975f, 1.6f }, { 1.0f, 1.6f }, { 1.0f, 1.0f } }, 6);
	}
	fans(b, { -5.0f, -30.0f, 18.2f }, kLeft, 2, 6.0f, 3.2f, kGreyCase);
	vent(b, 6.0f, -56.0f, 18.2f, 6.0f, 6.0f);
	// The boiler house: a block of stained plaster between two cages of pipes, louvres under its roof.
	const float x0 = -56.6f, x1 = -31.6f, y0 = -10.0f, y1 = 46.6f;
	b.tint = wall;
	b.loft({ rectAt(x0, x1, y0, y1, 13.0f), rectAt(x0, x1, y0, y1, 48.4f) }, false, false);
	b.tint = stone;
	b.loft({ rectAt(x0 - 0.3f, x1 + 0.3f, y0 - 0.3f, y1 + 0.3f, -0.2f), rectAt(x0 - 0.3f, x1 + 0.3f, y0 - 0.3f, y1 + 0.3f, 13.4f) }, false, false);
	b.tint = roof;
	stripe(b, x0, x1, y0, y1, 48.4f);
	b.tint = kBore; // dark between the pipes
	sheet(b, { x1 + 0.1f, (y0 + y1) * 0.5f, 31.0f }, kLeft, kUp, y1 - y0, 34.0f);
	sheet(b, { x0 - 0.4f, (y0 + y1) * 0.5f, 22.0f }, kRight, kUp, 47.0f, 42.0f);
	for (Facing f : { Left, Right })
	{
		const WallSide s = sideOf(f, x0, x1, y0, y1);
		b.tint = kGrille;
		for (float a : { 4.6f, 12.4f, 20.2f })
			b.louvre(s.at(a, 43.4f), s.right, kUp, 6.4f, 4.0f, 4, 0.5f);
		runs(b, s, { { 6.0f, 40.6f }, { 19.0f, 40.6f } }, 6.0f, 18.0f, { 0.30f, 0.22f, 0.14f, 0.9f, 0.0f, Marking, 0.46f, 0.40f, 0.30f });
		b.use(kDarkPipe);
		for (float z : { 4.0f, 7.0f, 10.0f })
		{
			b.tint = z == 7.0f ? yellow : z == 4.0f ? bluePipe : orange;
			b.use(b.tint);
			pipe(b, { s.at(0.0f, z, 1.4f), s.at(s.width, z, 1.4f) }, z == 7.0f ? 1.2f : 0.8f, 6);
		}
	}
	// A cage: a grid of beams, and pipes that turn their corners inside it. o: its corner, u and v its two ways, w times h.
	auto cage = [&](V3 o, V3 u, V3 v, float w, float h, int seed) {
		const Firm firm(b);
		const V3 n = unit(cross(u, v));
		auto p = [&](float s, float t, float out) { return o + u * (w * s) + v * (h * t) + n * out; };
		b.use(bluePipe);
		for (float k : { 0.0f, 1.0f })
		{
			strut(b, p(k, 0.0f, 0.0f), p(k, 1.0f, 0.0f), 1.5f, 1.5f);
			strut(b, p(0.0f, k, 0.0f), p(1.0f, k, 0.0f), 1.5f, 1.5f);
		}
		strut(b, p(0.5f, 0.0f, 0.0f), p(0.5f, 1.0f, 0.0f), 1.2f, 1.2f);
		for (float t : { 0.5f })
			strut(b, p(0.0f, t, -0.6f), p(1.0f, t, -0.6f), 0.7f, 0.7f);
		static const float ways[7][5] = { { 0.08f, 0.0f, 0.86f, 0.62f, 1.0f }, { 0.16f, 0.0f, 0.44f, 0.90f, 1.0f }, { 0.28f, 1.0f, 0.24f, 0.70f, 0.0f }, { 0.36f, 0.0f, 0.74f, 0.94f, 0.0f }, { 0.56f, 1.0f, 0.55f, 0.80f, 0.0f }, { 0.42f, 1.0f, 0.12f, 0.86f, 1.0f }, { 0.22f, 0.0f, 0.93f, 0.48f, 0.0f } };
		const Tint paints[7] = { yellow, kGreyPipe, orange, bluePipe, kDarkPipe, kGreyPipe, bluePipe };
		for (int i = 0; i < 7; ++i)
		{
			const float *k = ways[(i + seed) % 7];
			const float out = -0.4f + 0.5f * static_cast<float>(i % 3);
			b.use(paints[i]);
			pipe(b, { p(k[0], k[1], out), p(k[0], k[2], out), p(k[3], k[2], out), p(k[3], k[4], out) }, i == 0 ? 1.1f : i < 4 ? 0.8f : 0.55f, i < 4 ? 6 : 4);
		}
		valve(b, p(ways[seed % 7][0], 0.4f, 0.6f), n, 1.4f);
	};
	cage({ x1 + 2.6f, y0 - 0.6f, 13.0f }, kLeft, kUp, 28.0f, 37.0f, 0);
	cage({ x1 + 2.6f, y0 + 29.4f, 13.0f }, kLeft, kUp, 28.0f, 37.0f, 3);
	cage({ x0 - 1.0f, y0 - 2.0f, 50.2f }, kFore, kLeft, 28.8f, 60.0f, 2);
	cage({ x0 - 6.4f, y1 - 1.4f, 0.4f }, kRight, kUp, 47.0f, 42.0f, 5);
	cage({ -46.4f, -69.6f, 22.4f }, kFore, kLeft, 36.0f, 57.0f, 1);
	cage({ -42.6f, -60.4f, 31.6f }, kFore, kLeft, 21.0f, 43.0f, 4);
	{
		const Firm firm(b);
		b.use(bluePipe);
		for (P2 p : { P2{ -45.6f, -69.0f }, P2{ -11.2f, -69.0f }, P2{ -45.6f, -13.4f }, P2{ -11.2f, -13.4f }, P2{ -28.0f, -69.0f }, P2{ -11.2f, -41.0f } })
			strut(b, { p.x, p.y, 0.0f }, { p.x, p.y, 22.4f }, 1.4f, 1.4f);
		for (P2 p : { P2{ -42.0f, -59.8f }, P2{ -22.2f, -59.8f }, P2{ -42.0f, -18.0f }, P2{ -22.2f, -18.0f } })
			strut(b, { p.x, p.y, 22.4f }, { p.x, p.y, 31.6f }, 1.1f, 1.1f);
		b.tint = kGrimy; // machines under the pipes
		b.box(-30.0f, -14.0f, -62.0f, -46.0f, -0.2f, 9.0f, 0.4f);
		b.tint = bluePipe;
		b.rod({ -22.0f, -40.0f, 8.0f }, { -22.0f, -20.0f, 8.0f }, 5.0f, 12);
		b.rod({ -33.0f, -36.0f, 6.0f }, { -33.0f, -18.0f, 6.0f }, 3.6f, 10);
		b.tint = kGrimy;
		for (float y : { -36.0f, -24.0f })
			b.box(-37.0f, -16.0f, y - 1.0f, y + 1.0f, -0.2f, 4.0f, 0.2f);
	}
	for (float y : { 41.0f, 21.4f, 2.0f }) // the chimneys, square, banded red
	{
		stack(b, -45.0f, y, 48.0f, 95.4f, 3.5f, 1.8f, 4, kStackStone, { { 0.48f, 0.57f }, { 0.80f, 0.90f } }, { 0.40f, 0.17f, 0.15f, 0.8f, 0.0f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f });
		b.tint = kIron;
		b.frame(-48.8f, -41.2f, y - 3.8f, y + 3.8f, 50.6f, 0.8f, 0.8f);
	}
	b.tint = kGreyPipe;
	b.turned({ -48.0f, -5.4f, 48.4f }, { -48.0f, -5.4f, 66.0f }, { { 0.0f, 1.0f }, { 0.93f, 1.0f }, { 0.94f, 1.4f }, { 1.0f, 1.4f }, { 1.0f, 0.8f } }, 8);
	// Two tanks, rusty round their rims.
	for (int i = 0; i < 2; ++i)
	{
		const float x = i ? -51.6f : 1.0f, y = i ? -34.6f : 52.8f, top = i ? 36.4f : 34.4f;
		const bool was = b.rooted;
		b.rooted = i == 0; // the one behind stays
		vessel(b, x, y, 14.6f, 10, 0.0f, 0.0f, top, top + 3.8f, shell, { 11.0f, 22.0f }, 0.2f);
		rusted(b, x, y, 14.6f, 10, 0.0f, top - 0.6f, 13.0f);
		b.tint = { 0.24f, 0.165f, 0.12f, 0.8f, 0.0f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.7f };
		b.loft({ flat(around(x, y, 14.75f, 10), -0.2f), flat(around(x, y, 14.75f, 10), 3.4f), flat(around(x, y, 14.6f, 10), 5.0f) }, false, false);
		b.tint = kGreyCase; // the box over its pipe, thin pipes from the middle
		const float a = i ? 200.0f : 240.0f;
		const V3 p = onRing(x, y, top + 2.4f, 3.0f, a), q = onRing(x, y, top + 0.6f, 14.0f, a), over = unit(cross(kUp, q - p)) * 2.0f;
		auto ring = [&](V3 c) { return Ring{ c - over - kUp * 1.0f, c + over - kUp * 1.0f, c + over + kUp * 1.0f, c - over + kUp * 1.0f }; };
		b.block({ ring(p), ring(q) });
		b.use(bluePipe);
		for (float k : { 60.0f, 85.0f, 110.0f })
			tube(b, onRing(x, y, top + 3.4f, 2.4f, a + k + 60.0f), onRing(x, y, top + 0.6f, 13.6f, a + k + 60.0f), 0.45f);
		const V3 foot = onRing(x, y, 0.4f, 15.6f, i ? 270.0f : 90.0f), out = unit(V3{ foot.x - x, foot.y - y, 0.0f });
		cagedLadder(b, foot, foot + kUp * (top - 0.4f), out, 2.2f, false);
		b.rooted = was;
	}
	// Racks of pipes from house to house.
	const std::vector<Lane> four = { { -3.6f, 0.0f, 0.8f, bluePipe }, { -1.0f, 0.0f, 1.2f, yellow }, { 1.8f, 0.0f, 0.7f, kGreyPipe }, { 3.8f, 0.0f, 0.7f, orange } }, two = { { -3.2f, 0.0f, 0.7f, kDarkPipe }, { 0.6f, 0.0f, 0.9f, bluePipe }, { 3.2f, 0.0f, 0.6f, kGreyPipe } };
	for (float y : { 42.0f, 9.0f, -33.6f })
	{
		rack(b, { 36.8f, y, 7.0f }, { y > 30.0f ? 12.0f : 12.8f, y, 7.0f }, four, 2);
		rack(b, { 36.8f, y, 14.4f }, { 12.8f, y, 14.4f }, two, 2);
	}
	rack(b, { 2.0f, 39.0f, 7.0f }, { 2.0f, 22.4f, 7.0f }, four, 2);
	rack(b, { 2.0f, 39.0f, 14.4f }, { 2.0f, 22.4f, 14.4f }, two, 2);
	for (float y : { 42.6f, 10.0f })
	{
		rack(b, { y > 30.0f ? -9.0f : -9.6f, y, 7.0f }, { -31.4f, y, 7.0f }, four, 2);
		rack(b, { y > 30.0f ? -9.0f : -9.6f, y, 14.4f }, { -29.4f, y, 14.4f }, two, 2);
	}
	for (V3 v : { V3{ 24.0f, 43.0f, 8.4f }, V3{ 28.0f, 8.0f, 8.4f }, V3{ 24.0f, -32.6f, 8.4f }, V3{ 1.0f, 30.0f, 8.4f }, V3{ -20.0f, 9.0f, 8.4f } })
		valve(b, v, kUp, 1.4f);
	drumsAt(b, { { 26.0f, 26.0f, 0.0f }, { 26.4f, 22.4f, 0.0f }, { 22.8f, 24.0f, 0.0f }, { 23.0f, -12.0f, 0.0f } }, kDrumRed);

	colours(b, front, 16.4f);
	colours(b, back, 16.4f);
	sandbags(b, { 57.0f, 16.0f, 18.2f }, { 57.0f, 44.0f, 18.2f });
	sandbags(b, { 57.0f, -42.0f, 18.2f }, { 57.0f, -4.0f, 18.2f });
	sandbags(b, { 39.0f, 44.8f, 18.2f }, { 55.0f, 44.8f, 18.2f });
	sandbags(b, { 39.0f, -42.8f, 18.2f }, { 55.0f, -42.8f, 18.2f });
	sandbags(b, { 9.6f, -63.0f, 18.2f }, { 9.6f, -34.0f, 18.2f });
	sandbags(b, { -6.8f, -64.0f, 18.2f }, { -6.8f, -36.0f, 18.2f });
	sandbags(b, { -6.0f, 19.6f, 18.2f }, { 10.0f, 19.6f, 18.2f });
	sandbags(b, { 62.0f, -8.0f, 0.0f }, { 62.0f, 20.0f, 0.0f });
	sandbags(b, { 28.0f, -56.0f, 0.0f }, { 58.0f, -48.0f, 0.0f });
	coils(b, { { 14.0f, 63.0f, 0.2f }, { 54.0f, 51.0f, 0.2f } });
	coils(b, { { -66.6f, -7.0f, 0.2f }, { -66.6f, 48.0f, 0.2f } });
	coils(b, { { -56.0f, -52.0f, 0.2f }, { -18.0f, -70.0f, 0.2f } });
	coils(b, { { -56.0f, 56.0f, 0.2f }, { -15.0f, 62.0f, 0.2f } });
	nailed(b, side(front, Front), { { 30.0f, 12.6f }, { 62.0f, 12.6f }, { 88.0f, 12.6f } }, 6.0f, 3.6f);
	flagOfTheirs(b, { -0.5f, 53.4f, 38.0f });
}

const Tint kOilWhite = { 0.67f, 0.68f, 0.675f, 0.55f, 0.05f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f }, kOilyEarth = { 0.46f, 0.39f, 0.275f, 0.95f, 0.0f, Earth, 0.31f, 0.255f, 0.175f, 0.5f }, kHose = { 0.17f, 0.17f, 0.175f, 0.6f, 0.2f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f };
// A ribbed hose of tin as thick as a barrel: rings all along it.
void ribbed(Builder &b, const Ring &way, float r)
{
	b.use(kHose);
	pipe(b, way, r, 8);
	for (size_t i = 0; i + 1 < way.size(); ++i)
	{
		const V3 d = way[i + 1] - way[i], u = unit(d);
		const int n = std::max(static_cast<int>(std::sqrt(dot(d, d)) / 1.8f), 1);
		const V3 step = d * (1.0f / static_cast<float>(n));
		repeat(b, step, n);
		b.turned(way[i] + step * 0.5f - u * 0.35f, way[i] + step * 0.5f + u * 0.35f, { { 0.0f, r }, { 0.2f, r * 1.18f }, { 0.8f, r * 1.18f }, { 1.0f, r } }, 8, false);
		b.use(kHose);
	}
}
// Two eight-sided tanks side by side, their cones with a dark lid; bridge: a walk of gratings from lid to lid. Their ladder stands behind when there is none.
void twinTanks(Builder &b, float cy, float z0, bool bridge, bool behind)
{
	const float r = 17.2f, eaves = 31.4f;
	for (float x : { 17.4f, -17.4f })
	{
		b.tint = kGrimy;
		b.loft({ flat(around(x, cy, r + 0.5f, 8, 22.5f), z0 - 0.2f), flat(around(x, cy, r + 0.5f, 8, 22.5f), z0 + 1.2f), flat(around(x, cy, r, 8, 22.5f), z0 + 1.4f) }, false, false);
		vessel(b, x, cy, r, 8, 22.5f, z0, eaves, 35.0f, kOilWhite, { 9.6f, 22.6f }, 0.32f);
		b.tint = { 0.27f, 0.26f, 0.25f, 0.9f, 0.0f, Marking, 0.52f, 0.51f, 0.48f }; // oily dirt round the foot
		b.loft({ flat(around(x, cy, r + 0.12f, 8, 22.5f), z0 + 1.2f), flat(around(x, cy, r + 0.12f, 8, 22.5f), z0 + 5.4f) }, false, false);
		rusted(b, x, cy, r, 8, 22.5f, eaves - 0.5f, 7.6f);
		b.tint = { 0.47f, 0.29f, 0.17f, 0.9f, 0.0f, Marking, 0.62f, 0.55f, 0.47f }; // rust that runs down the cone from its lid
		for (float a : { 22.0f, 100.0f, 163.0f, 245.0f, 292.0f })
		{
			auto on = [&](float k, float turn) { return onRing(x, cy, 31.6f + 2.9f * (1.0f - (k - 0.32f) / 0.68f) + 0.12f, r * k, a + turn); };
			++b.shape;
			b.face({ on(0.36f, -3.5f), on(0.60f, -1.6f), on(0.92f, -0.6f), on(0.94f, 0.4f), on(0.70f, 1.8f), on(0.36f, 3.5f) });
			++b.shape;
			b.face({ on(0.36f, 9.0f), on(0.62f, 8.2f), on(0.66f, 8.8f), on(0.36f, 13.0f) });
		}
	}
	if (bridge)
	{
		gangway(b, { -16.6f, cy, 35.6f }, { 17.4f, cy, 35.6f }, 3.4f);
		b.use(kIron);
		for (float x : { -14.0f, 14.6f })
			strut(b, { x, cy - 2.0f, 35.0f }, { x, cy + 2.0f, 35.0f }, 0.6f, 0.8f);
	}
	const V3 foot = behind ? V3{ -17.4f + 3.0f, cy - r - 1.2f, z0 } : V3{ 17.4f + r * 0.75f, cy + r * 0.75f, z0 };
	cagedLadder(b, foot, foot + kUp * (eaves + 1.0f - z0), behind ? kRight : unit(V3{ 1.0f, 1.0f, 0.0f }), 2.8f, false);
	valve(b, { 17.4f, cy + r, z0 + 4.0f }, kLeft, 1.3f);
	valve(b, { -17.4f, cy - r, z0 + 4.0f }, kRight, 1.3f);
}
// Under them a low heap of earth with a rim, stained by oil.
void oilyGround(Builder &b, const Line &plan, float h)
{
	b.tint = kOilyEarth;
	b.loft({ flat(plan, -0.3f), flat(grown(plan, -1.6f), h * 0.7f), flat(grown(plan, -4.0f), h) }, false, true);
}
void oilTanks(Builder &b, bool bridge)
{
	begin(b);
	b.gives(17.0f, 4.0f, 14.0f);
	b.gives(-20.0f, -6.0f, 12.0f);
	oilyGround(b, { { -32.0f, -20.0f }, { 32.0f, -20.0f }, { 40.0f, -12.0f }, { 40.0f, 12.0f }, { 32.0f, 20.0f }, { -32.0f, 20.0f }, { -40.0f, 12.0f }, { -40.0f, -12.0f } }, 0.8f);
	twinTanks(b, 0.0f, 0.4f, bridge, !bridge);
	ribbed(b, { { 1.6f, 14.8f, 0.0f }, { 1.6f, 11.0f, 5.6f }, { 3.6f, 7.0f, 7.4f } }, 1.3f);
	ribbed(b, { { -2.6f, 15.6f, 0.0f }, { -2.6f, 11.6f, 5.6f }, { -4.4f, 7.4f, 7.4f } }, 1.3f);
	ribbed(b, { { 0.0f, -16.0f, 0.0f }, { 0.0f, -12.0f, 6.0f }, { -3.0f, -7.0f, 8.0f } }, 1.6f);
	b.tint = { 0.13f, 0.11f, 0.09f, 0.35f, 0.0f, Marking, 0.33f, 0.27f, 0.18f }; // puddles of oil
	for (P2 p : { P2{ 0.0f, 17.2f }, P2{ 1.0f, -17.4f } })
	{
		Ring r;
		for (int i = 0; i < 11; ++i)
		{
			const V3 q = onRing(p.x, p.y, 0.86f, 2.0f + 0.7f * std::sin(2.3f * static_cast<float>(i)), 32.7f * static_cast<float>(i));
			r.push_back({ p.x + (q.x - p.x) * 2.2f, q.y * 0.86f + p.y * 0.14f, q.z });
		}
		++b.shape;
		b.face(r);
	}
	drumsAt(b, { { 35.6f, -12.0f, 0.7f }, { 34.0f, -15.4f, 0.7f } }, kDrumRed);
}
void bridgedTanks(Builder &b) { oilTanks(b, true); }
void plainTanks(Builder &b) { oilTanks(b, false); }

// A fuel depot: the two tanks, two long pale cylinders lying behind them, a hut of grey stone with a cooler on its roof.
void fuelDepot(Builder &b)
{
	begin(b);
	b.gives(18.0f, 20.0f, 14.0f);
	b.gives(-24.0f, -18.0f, 10.0f);
	const Tint pale = { 0.69f, 0.70f, 0.47f, 0.5f, 0.0f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f }, stone = { 0.44f, 0.435f, 0.42f, 0.9f, 0.0f, Brick, 0.36f, 0.355f, 0.34f }, end = { 0.37f, 0.40f, 0.36f, 0.6f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f };
	oilyGround(b, { { -38.6f, -39.9f }, { 22.0f, -39.9f }, { 38.6f, -24.0f }, { 38.6f, 39.3f }, { -38.6f, 39.3f } }, 0.7f);
	twinTanks(b, 21.0f, 0.4f, true, false);
	for (float x : { 21.4f, 8.8f }) // the cylinders on their cradles
	{
		b.tint = pale;
		b.turned({ x, 4.4f, 9.0f }, { x, -27.0f, 9.0f }, { { 0.0f, 3.6f }, { 0.05f, 5.6f }, { 0.09f, 6.2f }, { 0.91f, 6.2f }, { 0.95f, 5.6f }, { 1.0f, 3.6f } }, 12);
		b.tint = kTankSeam;
		b.use(kTankSeam);
		for (float y : { -2.0f, -11.4f, -20.6f })
			b.turned({ x, y, 9.0f }, { x, y - 0.7f, 9.0f }, { { 0.0f, 6.4f }, { 1.0f, 6.4f } }, 12);
		b.tint = kGrimy;
		for (float y : { -4.6f, -19.0f })
			b.box(x - 5.2f, x + 5.2f, y - 1.4f, y + 1.4f, 0.4f, 5.4f, 0.2f);
		b.tint = kGreyPipe;
		b.turned({ x, -6.4f, 14.9f }, { x, -6.4f, 16.4f }, { { 0.0f, 1.7f }, { 0.7f, 1.7f }, { 0.75f, 2.0f }, { 1.0f, 2.0f } }, 10);
		runs(b, { { x + 6.25f, 4.0f, 0.0f }, kRight, 30.0f }, { { 4.0f, 9.6f }, { 22.0f, 9.6f } }, 3.0f, 4.0f);
	}
	b.tint = end; // the pumps at their ends under a sloping plate
	b.block({ { { 2.6f, -26.6f, 0.4f }, { 27.6f, -26.6f, 0.4f }, { 27.6f, -26.6f, 11.6f }, { 2.6f, -26.6f, 11.6f } }, { { 2.6f, -33.0f, 0.4f }, { 27.6f, -33.0f, 0.4f }, { 27.6f, -33.0f, 5.8f }, { 2.6f, -33.0f, 5.8f } } });
	const WallSide pumps = { { 2.6f, -33.0f, 0.0f }, kFore, 25.0f };
	for (float a : { 3.8f, 9.6f, 15.4f, 21.2f })
	{
		b.tint = kGrille;
		b.turned(pumps.at(a, 3.2f, -0.2f), pumps.at(a, 3.2f, 0.4f), { { 0.0f, 2.1f }, { 1.0f, 2.1f }, { 1.0f, 1.7f }, { 0.3f, 1.7f } }, 10, false);
		b.tint = kSteel;
		b.turned(pumps.at(a, 3.2f, -0.1f), pumps.at(a, 3.2f, 0.3f), { { 0.0f, 0.8f }, { 1.0f, 0.5f } }, 8);
	}
	b.use(kIron);
	for (float x : { 6.8f, 11.0f, 15.2f, 19.4f, 23.6f })
		strut(b, { x, -26.9f, 11.5f }, { x, -32.8f, 6.1f }, 0.4f, 0.3f);
	ribbed(b, { { 27.0f, -4.0f, 8.0f }, { 31.0f, -4.0f, 5.0f }, { 33.6f, -4.0f, 0.4f } }, 1.4f);
	ribbed(b, { { 27.0f, -10.0f, 8.0f }, { 31.0f, -10.0f, 5.0f }, { 33.6f, -10.0f, 0.4f } }, 1.4f);
	ribbed(b, { { 9.0f, 6.0f, 21.0f }, { 9.0f, -10.0f, 18.6f }, { 9.0f, -13.4f, 13.0f } }, 1.9f);
	ribbed(b, { { 5.0f, -29.6f, 3.6f }, { -11.4f, -29.6f, 3.6f } }, 1.9f);
	// The hut on its paving.
	b.tint = { 0.46f, 0.50f, 0.42f, 0.9f, 0.0f, Tiles };
	b.box(-37.6f, 0.2f, -37.0f, -0.6f, 0.0f, 1.0f);
	const Line hut = rect(-36.0f, -11.4f, -35.4f, -2.0f);
	b.tint = stone;
	b.loft({ flat(hut, 0.4f), flat(hut, 14.8f) }, false, false);
	crowned(b, hut, 14.2f, 15.8f, 0.5f, 1.2f, { 0.68f, 0.655f, 0.60f, 0.85f, 0.0f, Concrete }, { 0.36f, 0.235f, 0.17f, 0.95f, 0.0f, Tiles }, 1.4f);
	const WallSide hb = sideOf(Back, -36.0f, -11.4f, -35.4f, -2.0f), hl = sideOf(Left, -36.0f, -11.4f, -35.4f, -2.0f), hf = sideOf(Front, -36.0f, -11.4f, -35.4f, -2.0f), hr = sideOf(Right, -36.0f, -11.4f, -35.4f, -2.0f);
	door(b, hb.at(6.4f, 1.0f), hb.right, 5.4f, 8.8f, { 0.30f, 0.33f, 0.37f, 0.6f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f });
	glaze(b, hb, { { 17.0f, 8.4f }, { 26.0f, 8.4f } }, { 4.4f, 4.0f, 1, 1, kBlackFrame, kPane, 0.5f }, 1u);
	glaze(b, hl, { { 8.0f, 8.4f }, { 17.0f, 8.4f } }, { 4.4f, 4.0f, 1, 1, kBlackFrame, kPane, 0.5f }, 2u);
	glaze(b, hr, { { 12.0f, 8.4f } }, { 4.4f, 4.0f, 1, 1, kBlackFrame, kPane, 0.5f });
	board(b, hf.at(22.0f, 8.4f), hf.right, kUp, { 6.0f, 4.0f, { 0.66f, 0.52f, 0.13f }, kIron, { 0.09f, 0.08f, 0.07f }, "ZX", Dead, 0.3f });
	fans(b, { -24.4f, -20.0f, 14.4f }, kLeft, 2, 6.6f, 4.0f, kGreyCase);
	aerial(b, { -33.0f, -31.0f, 14.4f }, 8.0f);
	lit(b, hb.at(6.4f, 11.2f, 0.2f), hb.right, kUp, 2.2f, 1.0f);
	drumsAt(b, { { -34.0f, 3.6f, 0.6f }, { -30.6f, 2.8f, 0.6f }, { -33.0f, 6.8f, 0.6f } }, kDrumRed);
	b.tint = { 0.13f, 0.11f, 0.09f, 0.35f, 0.0f, Marking, 0.33f, 0.27f, 0.18f };
	++b.shape;
	b.face({ { 31.6f, -14.0f, 0.75f }, { 35.6f, -11.0f, 0.75f }, { 34.8f, -6.0f, 0.75f }, { 36.0f, -2.0f, 0.75f }, { 32.6f, 0.0f, 0.75f }, { 31.0f, -5.0f, 0.75f }, { 29.8f, -10.0f, 0.75f } });

	teamBand(b, hut, 12.2f, 1.7f, 0.5f);
	{
		const ByMen men(b);
		b.tint = kTeam;
		for (float x : { 17.4f, -17.4f })
			b.loft({ flat(around(x, 21.0f, 17.6f, 8, 22.5f), 28.8f), flat(around(x, 21.0f, 17.6f, 8, 22.5f), 30.6f) }, false, false);
	}
	sandbags(b, { -34.0f, -38.0f, 0.4f }, { -14.0f, -38.0f, 0.4f });
	sandbags(b, { -37.4f, -28.0f, 0.4f }, { -37.4f, -4.0f, 0.4f });
	sandbags(b, { -33.0f, -23.0f, 14.4f }, { -33.0f, -11.0f, 14.4f });
	sandbags(b, { 10.0f, 8.0f, 32.6f }, { 25.0f, 8.0f, 32.6f });
	sandbags(b, { 10.0f, 33.6f, 32.6f }, { 25.0f, 33.6f, 32.6f });
	sandbags(b, { -25.0f, 33.6f, 32.6f }, { -11.0f, 33.6f, 32.6f });
	sandbags(b, { -31.0f, 14.0f, 32.4f }, { -31.0f, 28.0f, 32.4f });
	sandbags(b, { 30.4f, 14.0f, 32.4f }, { 30.4f, 28.0f, 32.4f });
	nailed(b, hb, { { 17.0f, 8.4f }, { 26.0f, 8.4f } }, 4.4f, 4.0f);
	flagOfTheirs(b, { 16.8f, 19.9f, 34.0f });
}

// An outpost in the desert: a hangar with sloping sides, a stone hut, a sun roof, a mast painted red and cream, all inside a low wall.
void outpost(Builder &b)
{
	begin(b);
	b.gives(-14.0f, 24.0f, 12.0f);
	b.gives(-8.0f, -26.0f, 8.0f);
	const Tint mud = { 0.66f, 0.60f, 0.52f, 0.92f, 0.0f, Plaster, 0.50f, 0.36f, 0.22f, 1.0f }, top = { 0.47f, 0.30f, 0.13f, 0.9f, 0.0f, Earth }, yard = { 0.58f, 0.575f, 0.555f, 0.9f, 0.0f, Ground }, shell = { 0.50f, 0.50f, 0.49f, 0.9f, 0.0f, Concrete }, tiles = { 0.53f, 0.36f, 0.29f, 0.85f, 0.0f, Tiles }, red = { 0.36f, 0.075f, 0.05f, 0.6f, 0.05f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.35f }, cream = { 0.66f, 0.62f, 0.46f, 0.6f, 0.05f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.35f };
	b.tint = yard;
	b.box(-32.6f, 32.6f, -38.6f, 38.6f, -0.3f, 0.6f);
	b.tint = tiles;
	b.box(3.0f, 31.2f, 26.2f, 36.8f, 0.5f, 0.85f);
	b.box(3.0f, 16.0f, -15.8f, -4.8f, 0.5f, 0.85f);
	auto wall = [&](float x0, float x1, float y0, float y1) {
		b.tint = mud;
		b.box(x0, x1, y0, y1, -0.3f, 4.8f, 0.2f);
		b.tint = top;
		b.box(x0 - 0.25f, x1 + 0.25f, y0 - 0.25f, y1 + 0.25f, 4.6f, 5.5f, 0.3f);
	};
	wall(-33.0f, 33.0f, 37.4f, 39.0f);
	wall(-33.0f, 33.0f, -39.0f, -37.4f);
	wall(-33.0f, -31.4f, -37.2f, 37.2f);
	wall(31.4f, 33.0f, 26.0f, 37.2f);
	wall(31.4f, 33.0f, -37.2f, -5.8f);
	for (float y : { 26.0f, -5.8f }) // posts of the gateway
	{
		b.tint = mud;
		b.box(30.8f, 33.4f, y - 1.3f, y + 1.3f, -0.3f, 7.4f, 0.3f);
		b.tint = top;
		b.box(30.5f, 33.7f, y - 1.6f, y + 1.6f, 7.2f, 8.2f, 0.3f);
	}
	// The hangar.
	const float x0 = -31.0f, x1 = 2.6f, lo = -15.8f, hi = 36.8f, tl = 0.4f, th = 21.4f, h = 22.0f;
	const WallSide face = { { x1, lo, 0.0f }, kLeft, hi - lo };
	const float w = hi - lo, g0 = 14.4f, g1 = 39.0f, gh = 15.4f;
	b.tint = shell;
	auto quad = [&](V3 p, V3 q, V3 r, V3 s) { ++b.shape; b.face({ p, q, r, s }); };
	quad({ x1, hi, 0.0f }, { x0, hi, 0.0f }, { x0, th, h }, { x1, th, h });
	quad({ x0, lo, 0.0f }, { x1, lo, 0.0f }, { x1, tl, h }, { x0, tl, h });
	quad({ x0, tl, h }, { x1, tl, h }, { x1, th, h }, { x0, th, h });
	quad({ x0, hi, 0.0f }, { x0, lo, 0.0f }, { x0, tl, h }, { x0, th, h });
	wallShape(b, face, { { 0.0f, 0.0f }, { g0, 0.0f }, { g0, gh }, { g1, gh }, { g1, 0.0f }, { w, 0.0f }, { th - lo, h }, { tl - lo, h } });
	b.tint = kGrimy; // edges cast thicker, seams of the casting
	for (float x : { x1 - 0.8f, -20.0f, -9.0f })
	{
		auto rib = [&](float y, float z, V3 n) { return Ring{ V3{ x - 0.5f, y, z }, V3{ x + 0.9f, y, z }, V3{ x + 0.9f, y, z } + n, V3{ x - 0.5f, y, z } + n }; };
		b.block({ rib(lo, 0.0f, { 0.0f, -0.5f, 0.3f }), rib(tl, h, { 0.0f, -0.4f, 0.5f }), rib(th, h, { 0.0f, 0.4f, 0.5f }), rib(hi, 0.0f, { 0.0f, 0.5f, 0.3f }) }, true, true);
	}
	inside(b, face, g0, g1, 0.7f, gh, 26.0f);
	crate(b, { -14.0f, 6.0f, 0.7f }, 5.0f, 4.6f, 4.2f, 0.2f, kCrateGreen);
	crate(b, { -14.4f, 12.4f, 0.7f }, 4.6f, 4.6f, 3.8f, -0.1f, kCrateWood);
	drumsAt(b, { { -5.0f, 20.6f, 0.7f }, { -8.6f, 20.4f, 0.7f }, { -6.6f, 17.4f, 0.7f } }, kDrumBrown);
	const Tint leafPaint = { 0.54f, 0.56f, 0.58f, 0.6f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f };
	for (float k : { 0.0f, 1.0f }) // its two gates, open, braced across
	{
		const float y = lo + (k > 0.0f ? g1 : g0), q = k > 0.0f ? 1.0f : -1.0f;
		const V3 hinge = { x1 + 0.3f, y, 0.8f }, out = unit(V3{ 0.80f, q * 0.60f, 0.0f });
		const V3 way = k > 0.0f ? out * -1.0f : out, mid = hinge + out * 5.6f + kUp * 7.2f;
		for (float f : { 1.0f, -1.0f })
		{
			const V3 r = way * f, n = unit(cross(r, kUp));
			b.tint = leafPaint;
			b.plaque(mid + n * 0.05f, r, kUp, 11.0f, 14.0f, 0.3f);
			b.tint = kBlueDoor;
			for (float e : { -1.0f, 1.0f })
			{
				b.plaque(mid + n * 0.35f + r * (e * 5.1f), r, kUp, 0.8f, 14.0f, 0.2f);
				b.plaque(mid + n * 0.35f + kUp * (e * 6.6f), r, kUp, 11.0f, 0.8f, 0.2f);
				const V3 d = unit(r * 10.0f + kUp * (e * 13.0f));
				b.plaque(mid + n * 0.35f, d, cross(n, d), 16.0f, 0.6f, 0.15f);
			}
		}
	}
	b.tint = kGreyCase;
	door(b, face.at(43.6f, 0.6f), kLeft, 3.6f, 7.4f, kBlueDoor);
	glaze(b, face, { { 26.7f, 18.4f } }, { 7.0f, 2.4f, 3, 0, kBlackFrame, kPane, 0.3f });
	lit(b, face.at(11.6f, 13.0f, 0.3f), kLeft, kUp, 1.6f, 1.6f);
	vent(b, -8.0f, 6.0f, h, 5.0f, 4.0f);
	b.tint = kRustBrown;
	b.turned({ -24.0f, 14.0f, h - 0.4f }, { -24.0f, 14.0f, h + 4.0f }, { { 0.0f, 1.2f }, { 0.7f, 1.2f }, { 0.72f, 2.0f }, { 1.0f, 0.4f } }, 8);
	// The hut of field stone, a white parapet with teeth.
	const Line hut = rect(-16.8f, -0.6f, -36.4f, -8.4f);
	b.tint = kFieldStone;
	b.loft({ flat(hut, 0.4f), flat(hut, 9.4f) }, false, false);
	crowned(b, hut, 9.0f, 12.2f, 0.5f, 1.4f, { 0.62f, 0.61f, 0.58f, 0.85f, 0.0f, Concrete }, { 0.45f, 0.27f, 0.17f, 0.95f, 0.0f, Tiles }, 1.4f);
	b.tint = kGrille;
	for (Facing f : { Front, Left, Right, Back })
	{
		const WallSide s = sideOf(f, -17.2f, -0.2f, -36.8f, -8.0f);
		const int n = static_cast<int>(s.width / 2.2f);
		repeat(b, s.right * 2.2f, n);
		sheet(b, s.at(s.width * 0.5f - 1.1f * static_cast<float>(n - 1), 11.4f, 0.12f), s.right, kUp, 0.9f, 0.9f);
		b.use(kGrille);
	}
	const WallSide hf = sideOf(Front, -16.8f, -0.6f, -36.4f, -8.4f), hr = sideOf(Right, -16.8f, -0.6f, -36.4f, -8.4f);
	door(b, hf.at(22.6f, 0.6f), hf.right, 3.6f, 7.0f, { 0.12f, 0.20f, 0.40f, 0.6f });
	glaze(b, hf, { { 17.0f, 5.6f }, { 5.0f, 5.6f } }, { 2.8f, 2.8f, 1, 1, { 0.12f, 0.20f, 0.40f, 0.6f, 0.0f, Plaster }, kPane, 0.4f }, 1u);
	glaze(b, hr, { { 8.0f, 5.6f } }, { 2.8f, 2.8f, 1, 1, { 0.12f, 0.20f, 0.40f, 0.6f, 0.0f, Plaster }, kPane, 0.4f }, 1u);
	saucer(b, { -13.0f, -32.0f, 11.0f }, unit(V3{ 0.6f, -0.6f, 0.0f }), 2.4f);
	tank(b, -4.6f, -31.6f, 10.8f, 2.4f, 3.4f, 1.6f, kDrumBlue);
	// The sun roof on two posts, a bench of crates under it.
	const Tint straw = { 0.52f, 0.36f, 0.12f, 0.9f, 0.0f, Boards };
	b.use(straw);
	leanTo(b, { 14.4f, -29.4f, 7.6f }, { -0.4f, -29.4f, 11.2f }, kLeft, 11.6f, straw, 0.6f);
	b.tint = kOldWood;
	for (float y : { -34.4f, -24.4f })
		b.rod({ 13.4f, y, 0.4f }, { 13.4f, y, 7.8f }, 0.5f, 6);
	repeat(b, { 0.0f, 2.8f, 0.0f }, 5);
	strut(b, { 14.8f, -35.0f, 8.1f }, { -0.4f, -35.0f, 11.8f }, 0.5f, 0.5f);
	b.use(kOldWood);
	crate(b, { 5.0f, -32.0f, 0.6f }, 3.6f, 3.6f, 3.0f, 0.1f, kCrateWood);
	crate(b, { 9.0f, -31.4f, 0.6f }, 2.8f, 2.8f, 2.4f, 0.5f, kCrateGreen);
	drumsAt(b, { { 25.0f, -33.6f, 0.6f }, { 28.4f, -33.0f, 0.6f }, { 27.0f, -29.8f, 0.6f } }, kDrumRed);
	for (float k : { 0.0f, 1.0f }) // tyres against the wall
		b.tyre({ 21.0f - 3.6f * k, -36.0f, 2.4f + 0.2f * k }, 1.9f, 1.4f, 10, kRustBrown);
	b.stamps.clear();
	b.use(red);
	// The mast.
	const float mx = -24.7f, my = -26.9f;
	{
		const Firm firm(b);
		b.tint = kGrimy;
		b.box(mx - 7.0f, mx + 6.4f, my - 7.0f, my + 7.0f, 0.4f, 1.6f, 0.2f);
		lattice(b, mx, my, 5.6f, 1.4f, 22.0f, 3, 0.36f, red);
		lattice(b, mx, my, 5.6f, 22.0f, 42.0f, 3, 0.36f, cream);
		lattice(b, mx, my, 5.6f, 42.0f, 62.0f, 3, 0.36f, red);
		lattice(b, mx, my, 5.6f, 62.0f, 78.4f, 2, 0.36f, cream, 0.7f);
		b.tint = { 0.66f, 0.66f, 0.65f, 0.4f, 0.3f };
		b.turned({ mx, my, 74.0f }, { mx, my, 115.3f }, { { 0.0f, 0.9f }, { 0.4f, 0.75f }, { 0.41f, 0.5f }, { 0.75f, 0.4f }, { 0.76f, 0.24f }, { 1.0f, 0.08f } }, 8);
		b.tint = kGreyCase; // cable, drums of the relays, lamps for aircraft
		rungs(b, { mx + 5.9f, my, 1.6f }, { mx + 5.9f, my, 62.0f }, kLeft, 2.0f);
		b.tint = kWhiteTin;
		b.turned({ mx + 5.6f, my + 2.4f, 53.0f }, { mx + 7.6f, my + 2.4f, 53.0f }, { { 0.0f, 2.0f }, { 0.8f, 2.0f }, { 1.0f, 1.6f } }, 10);
		b.turned({ mx - 2.4f, my + 5.6f, 45.0f }, { mx - 2.4f, my + 7.4f, 45.0f }, { { 0.0f, 1.7f }, { 0.8f, 1.7f }, { 1.0f, 1.3f } }, 10);
		b.tint = kRed;
		b.turned({ mx, my, 78.4f }, { mx, my, 80.2f }, { { 0.0f, 0.9f }, { 0.8f, 0.9f }, { 1.0f, 0.4f } }, 8);
	}
	shining(b, { 1.0f, 0.16f, 0.08f }, [&] { b.turned({ mx, my, 78.5f }, { mx, my, 80.4f }, { { 0.0f, 1.0f }, { 0.8f, 1.0f }, { 1.0f, 0.4f } }, 8); });

	{
		const ByMen men(b);
		b.tint = kTeam;
		b.loft({ flat(grown(rect(x0, x1, tl, th), 0.7f), h - 2.4f), flat(grown(rect(x0, x1, tl, th), 0.5f), h - 0.6f) }, false, false);
	}
	teamBand(b, hut, 8.4f, 1.6f, 1.1f);
	sandbags(b, { -27.0f, 2.4f, h }, { -4.0f, 2.4f, h });
	sandbags(b, { -27.0f, 19.4f, h }, { -4.0f, 19.4f, h });
	sandbags(b, { 0.4f, 4.0f, h }, { 0.4f, 18.0f, h });
	sandbags(b, { -28.8f, 5.0f, h }, { -28.8f, 17.0f, h });
	sandbags(b, { 34.8f, -10.0f, 0.0f }, { 34.8f, 8.0f, 0.0f });
	sandbags(b, { 34.8f, 12.0f, 0.0f }, { 34.8f, 28.0f, 0.0f });
	sandbags(b, { 5.6f, -7.0f, 0.6f }, { 5.6f, -1.0f, 0.6f });
	coils(b, { { 37.4f, -12.0f, 0.2f }, { 37.4f, 30.0f, 0.2f } });
	coils(b, { { -32.2f, -36.0f, 5.4f }, { -32.2f, 36.0f, 5.4f } }, 3.2f);
	flagOfTheirs(b, { -14.5f, 10.1f, h });
}

// The works for fireworks: three floors of stained plaster, the upper two standing out over the street; signs of light on the roof and at the corner.
void fireworksFactory(Builder &b)
{
	begin(b);
	b.gives(18.0f, 4.0f, 14.0f);
	b.gives(-20.0f, -6.0f, 12.0f);
	const Tint wall = { 0.60f, 0.51f, 0.44f, 0.9f, 0.0f, Plaster, 0.45f, 0.36f, 0.30f, 0.9f }, ledge = { 0.28f, 0.245f, 0.22f, 0.85f, 0.0f, Smooth }, cap = { 0.58f, 0.57f, 0.55f, 0.85f, 0.0f, Concrete }, roof = { 0.235f, 0.18f, 0.155f, 0.95f, 0.0f, Deck, 0.33f, 0.265f, 0.24f, 0.9f }, sheetTin = { 0.50f, 0.36f, 0.17f, 0.7f, 0.1f, Wall }, signGreen = { 0.075f, 0.08f, 0.055f, 0.7f, 0.0f, Plaster };
	const Line low = rect(-35.0f, 31.6f, -13.0f, 16.0f), high = rect(-35.0f, 35.0f, -16.2f, 16.6f);
	b.tint = wall;
	b.loft({ flat(low, -0.2f), flat(low, 11.4f) }, false, false);
	b.loft({ flat(high, 12.2f), flat(high, 31.6f) }, false, false);
	b.tint = ledge;
	b.loft({ flat(low, 10.8f), flat(grown(high, 0.5f), 11.0f), flat(grown(high, 0.5f), 12.2f), flat(high, 12.6f) }, false, false);
	b.tint = kGrimy;
	b.loft({ flat(grown(low, 0.4f), -0.3f), flat(grown(low, 0.4f), 1.4f), flat(low, 1.6f) }, false, false);
	crowned(b, high, 30.6f, 32.9f, 0.5f, 1.7f, cap, roof, 1.9f);
	const WallSide hf = sideOf(Front, -35.0f, 35.0f, -16.2f, 16.6f), hl = sideOf(Left, -35.0f, 35.0f, -16.2f, 16.6f), hr = sideOf(Right, -35.0f, 35.0f, -16.2f, 16.6f), hb = sideOf(Back, -35.0f, 35.0f, -16.2f, 16.6f);
	const WallSide lf = sideOf(Front, -35.0f, 31.6f, -13.0f, 16.0f), ll = sideOf(Left, -35.0f, 31.6f, -13.0f, 16.0f), lr = sideOf(Right, -35.0f, 31.6f, -13.0f, 16.0f), lb = sideOf(Back, -35.0f, 31.6f, -13.0f, 16.0f);
	const Tint frame = { 0.55f, 0.57f, 0.58f, 0.6f, 0.0f, Plaster }, glass = { 0.31f, 0.36f, 0.39f, 0.12f };
	const Pane big = { 11.0f, 6.2f, 3, 1, frame, glass, 0.6f }, flatOnes = { 10.6f, 2.9f, 3, 1, frame, glass, 0.4f }, end = { 9.6f, 6.2f, 3, 1, frame, glass, 0.6f };
	const std::vector<float> three = { 14.0f, 34.6f, 55.8f };
	const Tint curtain = { 0.46f, 0.42f, 0.38f, 0.9f };
	auto rim = [&](const WallSide &s, const Spots &at, const Pane &p) { put(b, s, at); b.tint = ledge; b.plaque(s.at(at[0].x, at[0].y), s.right, kUp, p.w + 2.0f, p.h + 2.0f, 0.12f); b.use(ledge); };
	for (const WallSide &s : { hl, hr })
	{
		rim(s, grid(three, { 17.4f, 26.4f }), big);
		glaze(b, s, grid(three, { 17.4f, 26.4f }), big, s.right.x < 0.0f ? 0x2au : 0x15u, 0x12u, curtain);
	}
	for (const WallSide &s : { hf, hb })
	{
		rim(s, grid({ 9.4f, 23.4f }, { 17.4f, 26.4f }), end);
		glaze(b, s, grid({ 9.4f, 23.4f }, { 17.4f, 26.4f }), end, s.right.y > 0.0f ? 0x9u : 0x6u, 0x4u, curtain);
	}
	glaze(b, ll, { { 10.4f, 6.4f }, { 31.0f, 6.4f }, { 52.4f, 6.4f } }, flatOnes, 5u);
	glaze(b, lr, { { 9.0f, 6.4f }, { 54.0f, 6.4f } }, flatOnes, 1u);
	shutter(b, lr.at(27.4f, 0.0f), lr.right, 8.6f, 9.4f, { 0.24f, 0.33f, 0.36f, 0.6f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f });
	shutter(b, lf.at(14.0f, 0.0f), lf.right, 8.6f, 9.4f, { 0.24f, 0.33f, 0.36f, 0.6f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f });
	board(b, ll.at(40.8f, 6.4f), ll.right, kUp, { 4.4f, 3.0f, { 0.70f, 0.67f, 0.60f }, { 0.50f, 0.12f, 0.08f }, { 0.55f, 0.08f, 0.05f }, "XB", Dead, 0.25f });
	board(b, lf.at(4.4f, 7.2f), lf.right, kUp, { 5.6f, 3.4f, { 0.66f, 0.70f, 0.71f }, kIron, { 0.10f, 0.22f, 0.42f }, "TCF", Dead, 0.25f });
	board(b, lf.at(24.4f, 7.2f), lf.right, kUp, { 5.6f, 3.4f, { 0.66f, 0.68f, 0.60f }, { 0.50f, 0.12f, 0.08f }, { 0.35f, 0.32f, 0.26f }, "XOX", Dead, 0.25f });
	board(b, lb.at(4.6f, 7.6f), lb.right, kUp, { 5.6f, 3.4f, { 0.66f, 0.70f, 0.71f }, kIron, { 0.10f, 0.22f, 0.42f }, "TCF", Dead, 0.25f });
	auto cool = [&](const WallSide &s, const Spots &at) { // coolers in pairs under their little roofs
		put(b, s, at);
		const V3 o = s.at(at[0].x, at[0].y), out = s.out();
		b.tint = kGreyCase;
		b.plaque(o, s.right, kUp, 5.8f, 3.5f, 2.9f, 0.15f);
		b.tint = kRustBrown;
		b.plaque(o + kUp * 1.9f, s.right, kUp, 6.4f, 0.4f, 3.5f);
		b.tint = kGrille;
		for (float k : { -1.0f, 1.0f })
			b.louvre(o + out * 2.9f + s.right * (k * 1.55f), s.right, kUp, 2.2f, 2.6f, 4, 0.15f);
		b.tint = kIron;
		for (float k : { -1.0f, 1.0f })
			b.plaque(o - kUp * 2.0f + s.right * (k * 2.4f), s.right, kUp, 0.4f, 0.6f, 2.8f);
		b.use(kGreyCase);
	};
	cool(hl, { { 12.8f, 15.8f }, { 34.6f, 15.8f }, { 55.2f, 15.8f } });
	cool(hr, { { 14.4f, 25.0f }, { 36.2f, 25.0f }, { 56.8f, 25.0f } });
	for (const WallSide &s : { hl, hr, hf })
		runs(b, s, { { 6.0f, 30.4f }, { s.width * 0.71f, 30.4f } }, 4.0f, 8.0f, { 0.33f, 0.27f, 0.23f, 0.9f, 0.0f, Marking, 0.52f, 0.44f, 0.38f });
	b.tint = kGreyPipe;
	b.rod(hl.at(24.4f, 1.0f, 0.9f), hl.at(24.4f, 31.0f, 0.9f), 0.45f, 6);
	b.rod(hr.at(46.8f, 11.0f, 0.9f), hr.at(46.8f, 31.0f, 0.9f), 0.45f, 6);
	// The shed behind, under a roof of rusty sheets.
	{
		const float sx = -43.0f, sy0 = -9.4f, sy1 = 4.8f;
		b.tint = wall;
		b.block({ { { -34.8f, sy0, -0.2f }, { -34.8f, sy1, -0.2f }, { -34.8f, sy1, 11.6f }, { -34.8f, sy0, 11.6f } }, { { sx, sy0, -0.2f }, { sx, sy1, -0.2f }, { sx, sy1, 8.4f }, { sx, sy0, 8.4f } } }, false, true);
		b.use(sheetTin);
		leanTo(b, { sx - 0.4f, (sy0 + sy1) * 0.5f, 8.4f }, { -34.6f, (sy0 + sy1) * 0.5f, 11.7f }, kLeft, sy1 - sy0 + 1.2f, sheetTin, 0.5f);
		const WallSide s = { { sx, sy1, 0.0f }, kRight, sy1 - sy0 };
		board(b, s.at(4.0f, 5.6f), s.right, kUp, { 3.6f, 2.6f, { 0.52f, 0.09f, 0.06f }, kStained, { 0.75f, 0.72f, 0.66f }, "XZ", Dead, 0.2f });
		door(b, s.at(10.4f, 0.0f), s.right, 3.4f, 7.0f, kDoorIron);
		crate(b, { -39.0f, 8.0f, 0.0f }, 4.0f, 4.0f, 3.4f, 0.1f, kCrateWood);
		crate(b, { -39.4f, 8.0f, 3.4f }, 2.8f, 2.8f, 2.6f, 0.4f, kCrateWood);
	}
	// The great sign: a frame on the parapet, a rocket that bursts, the name in tubes of light.
	{
		const float sx = -32.0f, y0 = -13.8f, y1 = 13.8f, z0 = 33.4f, z1 = 44.9f, ym = 0.0f, zm = (z0 + z1) * 0.5f;
		b.tint = signGreen;
		b.box(sx - 1.2f, sx + 0.2f, y0, y1, z0, z1, 0.15f);
		b.tint = { 0.14f, 0.15f, 0.105f, 0.6f, 0.05f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f };
		for (float z : { z0 + 0.5f, zm, z1 - 0.5f })
			b.plaque({ sx + 0.2f, ym, z }, kLeft, kUp, y1 - y0, 0.9f, 0.5f);
		repeat(b, { 0.0f, 9.0f, 0.0f }, 4);
		b.plaque({ sx + 0.2f, -13.4f, zm }, kLeft, kUp, 0.8f, z1 - z0, 0.5f);
		b.use(kIron);
		for (float y : { -11.0f, 0.0f, 11.0f })
			bar(b, { sx + 0.3f, y, 42.0f }, { sx + 7.0f, y, 31.4f }, 0.3f);
		const V3 at = { sx - 1.2f, 0.0f, 0.0f };
		const Tint tubes = { 0.92f, 0.13f, 0.09f, 0.3f }, white = { 0.86f, 0.85f, 0.95f, 0.3f };
		auto name = [&](float out) { writing(b, { at.x - out, -4.4f, 41.0f }, kRight, kUp, 16.0f, 5.0f, "OXHB"); writing(b, { at.x - out, -4.4f, 36.2f }, kRight, kUp, 15.0f, 2.2f, "TCFXWZH"); };
		b.tint = tubes;
		name(0.1f);
		shining(b, { 1.0f, 0.14f, 0.09f }, [&] { name(0.2f); });
		// The rocket, on the joint that the game lets blink.
		auto spark = [&](float out) {
			++b.shape;
			for (int i = 0; i < 12; ++i)
			{
				const float a = 0.5235988f * static_cast<float>(i) + 0.2f, r0 = 2.4f, r1 = (i & 1) ? 4.0f : 5.1f;
				auto p = [&](float r, float t) { return V3{ at.x - out, 8.6f - r * std::cos(a + t) * 0.95f, 40.0f + r * std::sin(a + t) }; };
				b.face({ p(r0, -0.07f), p(r1, -0.02f), p(r1, 0.02f), p(r0, 0.07f) });
			}
		};
		auto shaft = [&](float out) {
			++b.shape;
			auto p = [&](float a, float z) { return V3{ at.x - out, 8.6f - a, z }; };
			b.face({ p(-1.1f, 35.6f), p(-0.75f, 35.6f), p(-0.75f, 41.0f), p(-1.1f, 41.0f) });
			b.face({ p(0.75f, 35.6f), p(1.1f, 35.6f), p(1.1f, 41.0f), p(0.75f, 41.0f) });
			b.face({ p(-1.1f, 35.2f), p(1.1f, 35.2f), p(1.1f, 35.6f), p(-1.1f, 35.6f) });
			b.face({ p(-1.1f, 38.0f), p(1.1f, 38.6f), p(1.1f, 39.0f), p(-1.1f, 38.4f) });
			b.face({ p(-1.3f, 41.0f), p(1.3f, 41.0f), p(0.0f, 43.4f) });
		};
		b.tint = white;
		spark(0.1f);
		b.tint = tubes;
		shaft(0.12f);
		shining(b, { 0.80f, 0.78f, 1.0f }, [&] { spark(0.2f); });
		shining(b, { 1.0f, 0.20f, 0.12f }, [&] { shaft(0.22f); });
		hungOut(b, { sx - 0.6f, -17.8f, 21.0f }, kRight, { 3.6f, 21.4f, signGreen, signGreen, { 0.98f, 0.66f, 0.26f }, "OXHB", Neon, 0.35f });
	}
	// Two ventilators that the wind turns, on their joints.
	const char *const spin[2] = { "SPIN01", "SPIN02" };
	for (int i = 0; i < 2; ++i)
	{
		const float x = 21.15f, y = i ? 7.6f : -6.4f;
		b.tint = kWhiteTin;
		b.turned({ x, y, 30.9f }, { x, y, 34.0f }, { { 0.0f, 1.6f }, { 0.1f, 1.6f }, { 0.12f, 1.15f }, { 1.0f, 1.15f } }, 10);
		const Aside aside(b);
		b.on(spin[i], spin[i]);
		b.tint = kIron;
		b.turned({ x, y, 34.0f }, { x, y, 36.8f }, { { 0.0f, 1.2f }, { 0.5f, 1.5f }, { 1.0f, 1.0f } }, 8, false);
		b.tint = kTin;
		b.tint.kind = Smooth;
		b.turned({ x, y, 36.6f }, { x, y, 37.3f }, { { 0.0f, 1.45f }, { 0.4f, 1.3f }, { 1.0f, 0.3f } }, 12);
		b.turned({ x, y, 33.8f }, { x, y, 34.1f }, { { 0.0f, 1.45f }, { 1.0f, 1.5f } }, 12);
		++b.shape;
		for (int k = 0; k < 12; ++k)
		{
			auto p = [&](float a, float r, float z) { return onRing(x, y, z, r, 30.0f * static_cast<float>(k) + a); };
			b.face({ p(0.0f, 1.45f, 34.0f), p(17.0f, 2.0f, 35.3f), p(17.0f, 1.45f, 36.7f), p(0.0f, 1.4f, 36.7f) });
		}
	}
	vent(b, -14.0f, 6.0f, 31.0f, 5.0f, 4.0f);
	fans(b, { -4.0f, -11.0f, 31.0f }, kFore, 2, 5.0f, 2.8f, kGreyCase);
	aerial(b, { 30.0f, 12.0f, 31.0f }, 7.0f);

	teamBand(b, high, 28.8f, 1.5f, 0.8f);
	sandbags(b, { 5.0f, -13.0f, 31.0f }, { 30.0f, -13.0f, 31.0f });
	sandbags(b, { 5.0f, 13.2f, 31.0f }, { 30.0f, 13.2f, 31.0f });
	sandbags(b, { -28.0f, 13.2f, 31.0f }, { -6.0f, 13.2f, 31.0f });
	sandbags(b, { -28.0f, -13.0f, 31.0f }, { -6.0f, -13.0f, 31.0f });
	sandbags(b, { -14.0f, -15.4f, 0.0f }, { -6.0f, -15.4f, 0.0f });
	sandbags(b, { 2.0f, -15.4f, 0.0f }, { 16.0f, -15.4f, 0.0f });
	coils(b, { { -28.0f, 19.4f, 0.2f }, { 27.0f, 19.4f, 0.2f } });
	coils(b, { { 36.6f, -11.0f, 0.2f }, { 36.6f, 15.0f, 0.2f } });
	coils(b, { { 34.2f, -14.0f, 32.9f }, { 34.2f, 14.0f, 32.9f } }, 3.4f);
	nailed(b, hl, grid(three, { 17.4f, 26.4f }), 11.0f, 6.2f, 0x9u);
	nailed(b, hr, grid(three, { 17.4f, 26.4f }), 11.0f, 6.2f, 0x4u);
	flagOfTheirs(b, { 0.0f, 0.0f, 31.0f });
}

// ---- Towers ----

// One shape set into a wall, or onto it, at these spots.
void inlay(Builder &b, const WallSide &s, const Spots &at, const Line &shape, Tint paint, float off = 0.0f, float depth = 0.12f)
{
	put(b, s, at);
	b.tint = paint;
	b.plaque(s.at(at[0].x, at[0].y, off), s.right, kUp, shape, depth);
	b.use(paint);
}
Line lozenge(float w, float h) { return { { 0.0f, -h * 0.5f }, { w * 0.5f, 0.0f }, { 0.0f, h * 0.5f }, { -w * 0.5f, 0.0f } }; }
// n spots above each other.
Spots column(float across, float z0, float z1, int n)
{
	Spots at;
	for (int i = 0; i < n; ++i)
		at.push_back({ across, z0 + (z1 - z0) * (n > 1 ? static_cast<float>(i) / static_cast<float>(n - 1) : 0.0f) });
	return at;
}
// The outline of an opening under a pointed arch, from its foot: h high to the spring, the point higher by rise.
Line pointed(float w, float h, float rise)
{
	return { { -w * 0.5f, 0.0f }, { w * 0.5f, 0.0f }, { w * 0.5f, h }, { w * 0.42f, h + rise * 0.45f }, { w * 0.24f, h + rise * 0.8f }, { 0.0f, h + rise }, { -w * 0.24f, h + rise * 0.8f }, { -w * 0.42f, h + rise * 0.45f }, { -w * 0.5f, h } };
}
// Rings of something with corners round one middle, from below upwards: how far out its sides are, how high.
void tiers(Builder &b, int n, float turn, const Line &rings, Tint skin, bool lid = false)
{
	b.tint = skin;
	std::vector<Ring> all;
	for (P2 p : rings)
		all.push_back(flat(around(0.0f, 0.0f, p.x, n, turn), p.y));
	b.loft(all, false, lid);
}
// Sandbags in a ring with a way in.
void bagRing(Builder &b, float r, int n, float turn, float z, int gap, int rows = 3)
{
	const Line l = around(0.0f, 0.0f, r, n, turn);
	for (int i = 0; i < n; ++i)
		if (i != gap)
		{
			const P2 p = l[static_cast<size_t>(i)], q = l[static_cast<size_t>((i + 1) % n)];
			const V3 d = { q.x - p.x, q.y - p.y, 0.0f };
			sandbags(b, V3{ p.x, p.y, z } + d * 0.08f, V3{ p.x, p.y, z } + d * 0.92f, rows);
		}
}

// Six sides of blue tiles, an arcade under a wide eave, a ribbed dome.
void tiledTower(Builder &b)
{
	begin(b);
	b.gives(5.0f, 4.0f, 5.0f);
	const Tint deep = { 0.075f, 0.12f, 0.36f, 0.45f, 0.0f, Plaster }, blue = { 0.14f, 0.32f, 0.60f, 0.45f, 0.0f, Plaster }, pale = { 0.50f, 0.56f, 0.72f, 0.5f, 0.0f, Plaster }, white = { 0.72f, 0.74f, 0.76f, 0.5f, 0.0f, Plaster }, teal = { 0.13f, 0.34f, 0.35f, 0.45f, 0.0f, Plaster }, cream = { 0.72f, 0.57f, 0.36f, 0.6f, 0.0f, Plaster }, violet = { 0.26f, 0.255f, 0.385f, 0.7f, 0.0f, Plaster }, foot = { 0.255f, 0.225f, 0.20f, 0.9f, 0.0f, Plaster }, orange = { 0.52f, 0.20f, 0.06f, 0.5f, 0.0f, Plaster }, mosaic = { 0.38f, 0.56f, 0.55f, 0.5f, 0.0f, Plaster }, gold = { 0.62f, 0.47f, 0.17f, 0.5f, 0.0f, Plaster };
	const float r = 6.0f, t = 30.0f;
	tiers(b, 6, t, { { 6.3f, -0.2f }, { 6.3f, 1.6f }, { r, 2.0f }, { r, 6.0f } }, foot);
	tiers(b, 6, t, { { r, 6.0f }, { r, 24.0f } }, violet);
	tiers(b, 6, t, { { r, 24.0f }, { r, 65.0f } }, blue);
	const Line shaft = around(0.0f, 0.0f, r, 6, t);
	course(b, shaft, 11.0f, 11.6f, 0.3f, cream);
	course(b, shaft, 23.4f, 24.1f, 0.35f, cream);
	course(b, shaft, 31.0f, 31.8f, 0.35f, cream);
	for (int i = 0; i < 6; ++i)
	{
		const WallSide s = facet(0.0f, 0.0f, r, 6, t, i);
		const float w = s.width, m = w * 0.5f;
		for (float a : { 0.62f, w - 0.62f }) // a string of beads down both edges
		{
			b.tint = pale;
			b.plaque(s.at(a, 38.4f), s.right, kUp, 1.0f, 52.8f, 0.14f);
			inlay(b, s, column(a, 13.6f, 63.0f, 14), lozenge(0.85f, 2.3f), white, 0.14f);
			inlay(b, s, column(a, 15.5f, 61.1f, 13), lozenge(0.6f, 1.1f), deep, 0.14f);
		}
		inlay(b, s, column(m, 36.4f, 60.4f, 4), lozenge(4.4f, 7.4f), deep); // the great lozenges, one in the other
		inlay(b, s, column(m, 36.4f, 60.4f, 4), lozenge(3.3f, 5.5f), pale, 0.12f);
		inlay(b, s, column(m, 36.4f, 60.4f, 4), lozenge(2.4f, 4.0f), blue, 0.24f);
		inlay(b, s, column(m, 36.4f, 60.4f, 4), lozenge(1.0f, 1.8f), white, 0.36f);
		for (float a : { m - 1.7f, m + 1.7f })
			inlay(b, s, column(a, 40.4f, 56.4f, 3), lozenge(1.1f, 2.4f), teal);
		inlay(b, s, column(m, 40.4f, 56.4f, 3), lozenge(0.8f, 1.0f), gold);
		for (float a : { m - 1.2f, m + 1.2f })
		{
			b.tint = deep;
			b.plaque(s.at(a, 25.2f), s.right, kUp, pointed(1.8f, 3.4f, 1.4f), 0.12f);
			b.tint = gold;
			b.plaque(s.at(a, 27.2f, 0.12f), s.right, kUp, lozenge(0.7f, 1.4f), 0.1f);
		}
		b.tint = cream; // the pale panel lower down
		b.plaque(s.at(m, 17.5f), s.right, kUp, 4.2f, 10.0f, 0.14f);
		b.tint = blue;
		b.plaque(s.at(m, 17.5f, 0.14f), s.right, kUp, 3.4f, 9.2f, 0.1f);
		inlay(b, s, { { m - 0.8f, 15.4f }, { m + 0.8f, 15.4f }, { m - 0.8f, 19.6f }, { m + 0.8f, 19.6f } }, lozenge(1.1f, 3.4f), gold, 0.24f);
		b.tint = foot;
		b.plaque(s.at(m, 2.2f), s.right, kUp, pointed(3.8f, 5.0f, 2.6f), 0.16f);
		b.tint = violet;
		b.plaque(s.at(m, 2.8f, 0.16f), s.right, kUp, pointed(2.8f, 4.2f, 2.0f), 0.08f);
	}
	runs(b, facet(0.0f, 0.0f, r, 6, t, 1), { { 3.6f, 13.0f }, { 2.0f, 9.4f } }, 2.6f, 9.0f, { 0.25f, 0.21f, 0.17f, 0.9f, 0.0f, Marking, 0.30f, 0.27f, 0.32f });
	runs(b, facet(0.0f, 0.0f, r, 6, t, 5), { { 3.2f, 11.4f } }, 3.0f, 8.0f, { 0.25f, 0.21f, 0.17f, 0.9f, 0.0f, Marking, 0.30f, 0.27f, 0.32f });
	// The gallery.
	tiers(b, 6, t, { { r, 62.8f }, { 6.9f, 64.4f }, { 7.9f, 64.9f }, { 8.1f, 64.9f }, { 8.1f, 67.4f } }, { 0.25f, 0.50f, 0.58f, 0.5f, 0.0f, Plaster });
	tiers(b, 6, t, { { 8.1f, 67.2f }, { 8.3f, 67.3f }, { 8.3f, 67.8f }, { 7.6f, 67.8f }, { 7.6f, 67.3f } }, cream);
	tiers(b, 6, t, { { 7.7f, 67.3f }, { 5.9f, 67.35f } }, violet);
	tiers(b, 6, t, { { 5.7f, 67.2f }, { 5.7f, 77.2f } }, mosaic);
	const Line drum = around(0.0f, 0.0f, 5.7f, 6, t);
	course(b, drum, 75.2f, 75.8f, 0.25f, cream);
	// The eave, tile by tile in two colours.
	tiers(b, 6, t, { { 5.7f, 76.0f }, { 7.9f, 76.9f }, { 8.1f, 76.9f }, { 8.1f, 79.6f } }, deep);
	tiers(b, 6, t, { { 8.1f, 79.4f }, { 8.35f, 79.5f }, { 8.35f, 79.9f }, { 7.9f, 79.95f } }, cream);
	tiers(b, 6, t, { { 7.95f, 79.93f }, { 6.6f, 80.1f } }, pale);
	for (int i = 0; i < 6; ++i)
	{
		const WallSide g = facet(0.0f, 0.0f, 8.1f, 6, t, i), s = facet(0.0f, 0.0f, 5.7f, 6, t, i);
		Spots squares, eave;
		for (int k = 0; k < 6; ++k)
			squares.push_back({ g.width * (static_cast<float>(k) + 0.5f) / 6.0f, 66.1f });
		inlay(b, g, squares, { { -0.55f, -0.75f }, { 0.55f, -0.75f }, { 0.55f, 0.75f }, { -0.55f, 0.75f } }, { 0.10f, 0.26f, 0.62f, 0.4f, 0.0f, Plaster });
		if (i & 1)
		{
			b.tint = teal;
			b.plaque(g.at(g.width * 0.5f, 78.25f), g.right, kUp, g.width - 0.5f, 2.3f, 0.1f);
		}
		for (int k = 0; k < 3; ++k)
			eave.push_back({ g.width * (static_cast<float>(k) + 0.5f) / 3.0f, 78.25f });
		inlay(b, g, eave, lozenge(2.7f, 2.2f), cream, 0.1f);
		inlay(b, g, eave, lozenge(1.9f, 1.5f), (i & 1) ? teal : deep, 0.22f);
		inlay(b, g, eave, lozenge(0.7f, 0.6f), white, 0.34f);
		const float m = s.width * 0.5f;
		b.tint = cream;
		b.plaque(s.at(m, 67.4f), s.right, kUp, pointed(3.9f, 4.0f, 2.9f), 0.35f);
		b.tint = kBore;
		b.plaque(s.at(m, 67.4f, 0.35f), s.right, kUp, pointed(3.0f, 3.9f, 2.3f), 0.03f);
		lit(b, s.at(m, 69.4f, 0.37f), s.right, kUp, 2.8f, 3.6f);
		for (float a : { 0.7f, s.width - 0.7f })
			inlay(b, s, column(a, 68.6f, 74.2f, 5), lozenge(0.75f, 0.95f), cream);
	}
	// The dome in bands, ribs over its corners, a plain spire.
	const Line dome_ = { { 7.0f, 80.0f }, { 6.85f, 80.9f }, { 6.6f, 81.9f }, { 6.05f, 83.3f }, { 5.7f, 84.0f }, { 4.7f, 85.7f }, { 3.1f, 87.2f }, { 1.0f, 88.3f } };
	const Tint bands[7] = { { 0.17f, 0.13f, 0.48f, 0.45f, 0.0f, Plaster }, orange, teal, white, teal, { 0.16f, 0.30f, 0.38f, 0.45f, 0.0f, Plaster }, teal };
	for (size_t k = 0; k + 1 < dome_.size(); ++k)
		tiers(b, 8, 0.0f, { dome_[k], dome_[k + 1] }, bands[k], k == 6);
	b.use({ 0.43f, 0.25f, 0.11f, 0.5f, 0.0f, Plaster });
	for (int i = 0; i < 8; ++i)
		for (size_t k = 0; k + 1 < dome_.size(); ++k)
		{
			const float turn = 22.5f + 45.0f * static_cast<float>(i), c = 1.0f / std::cos(0.3926991f);
			strut(b, onRing(0.0f, 0.0f, dome_[k].y, dome_[k].x * c, turn), onRing(0.0f, 0.0f, dome_[k + 1].y, dome_[k + 1].x * c, turn), 0.75f, 0.5f);
		}
	b.tint = { 0.24f, 0.47f, 0.50f, 0.4f, 0.1f, Plaster };
	b.turned({ 0.0f, 0.0f, 87.9f }, { 0.0f, 0.0f, 97.2f }, { { 0.0f, 1.3f }, { 0.08f, 1.0f }, { 0.4f, 0.62f }, { 0.42f, 0.8f }, { 0.46f, 0.55f }, { 1.0f, 0.06f } }, 8);

	teamBand(b, shaft, 60.6f, 1.9f, 0.6f);
	bagRing(b, 12.0f, 6, t, 0.0f, 0);
	coils(b, ringOf(around(0.0f, 0.0f, 15.6f, 6, t), 0.2f));
	coils(b, ringOf(around(0.0f, 0.0f, 7.6f, 6, t), 67.6f), 3.0f);
	flagOfTheirs(b, { 0.0f, 3.6f, 81.4f });
}

// A hut of mouldy boards on four legs, a lamp on its roof.
void woodTower(Builder &b)
{
	begin(b);
	b.gives(6.0f, 6.0f, 6.0f);
	const Tint pole = { 0.34f, 0.245f, 0.155f, 0.9f, 0.0f, Wood }, boards = { 0.375f, 0.265f, 0.15f, 0.9f, 0.0f, Wood }, mould = { 0.125f, 0.115f, 0.075f, 0.95f, 0.0f, Wood }, fresh = { 0.55f, 0.40f, 0.215f, 0.9f, 0.0f, Wood }, slate = { 0.115f, 0.15f, 0.165f, 0.75f, 0.0f, Tiles }, rim = { 0.62f, 0.53f, 0.38f, 0.85f, 0.0f, Wood };
	const float lo = 9.0f, hi = 6.6f, top = 16.0f;
	b.use(pole);
	for (float x : { -1.0f, 1.0f })
		for (float y : { -1.0f, 1.0f })
		{
			b.tint = pole;
			b.rod({ x * lo, y * lo, -0.4f }, { x * hi, y * hi, top }, 0.55f, 7);
			b.tint = kGrimy;
			b.turned({ x * lo, y * lo, -0.3f }, { x * lo, y * lo, 0.7f }, { { 0.0f, 1.3f }, { 0.7f, 1.2f }, { 1.0f, 0.8f } }, 7);
		}
	b.tint = pole; // a brace on every side, a tie half way up
	b.rod({ 9.1f, -8.7f, 0.8f }, { 6.9f, 6.2f, 15.4f }, 0.42f, 6);
	b.rod({ -9.1f, 8.7f, 0.8f }, { -6.9f, -6.2f, 15.4f }, 0.42f, 6);
	b.rod({ 8.7f, 9.1f, 0.8f }, { -6.2f, 6.9f, 15.4f }, 0.42f, 6);
	b.rod({ -8.7f, -9.1f, 0.8f }, { 6.2f, -6.9f, 15.4f }, 0.42f, 6);
	const float t = 7.9f;
	for (float k : { -1.0f, 1.0f })
	{
		b.rod({ k * t, -t - 0.4f, 7.6f }, { k * t, t + 0.4f, 7.6f }, 0.32f, 6);
		b.rod({ -t - 0.4f, k * t, 7.2f }, { t + 0.4f, k * t, 7.2f }, 0.32f, 6);
	}
	// The ladder to its hatch.
	const V3 foot = { -4.6f, 0.0f, 0.2f }, head = { 1.0f, 0.0f, 16.0f };
	b.use(fresh);
	for (float y : { -1.3f, 1.3f })
		strut(b, foot + kLeft * y, head + kLeft * y, 0.35f, 0.7f);
	repeat(b, (head - foot) * (1.0f / 9.0f), 8);
	b.box(-4.6f, -3.6f, -1.2f, 1.2f, 1.7f, 2.0f);
	// The hut: a sill of pale beams, planks of three ages, a window on every side.
	b.use(kOldWood);
	b.box(-7.0f, 7.0f, -7.0f, 7.0f, 15.6f, 16.2f);
	b.tint = rim;
	b.loft({ rectAt(-7.5f, 7.5f, -7.5f, 7.5f, 15.9f), rectAt(-7.5f, 7.5f, -7.5f, 7.5f, 16.9f), rectAt(-7.1f, 7.1f, -7.1f, 7.1f, 17.0f) }, false, false);
	b.tint = kOldWood;
	b.loft({ rectAt(-7.0f, 7.0f, -7.0f, 7.0f, 16.6f), rectAt(-7.0f, 7.0f, -7.0f, 7.0f, 30.2f) }, false, false);
	for (int i = 0; i < 4; ++i)
	{
		const WallSide s = sideOf(static_cast<Facing>(i), -7.0f, 7.0f, -7.0f, 7.0f);
		Spots by[3];
		for (int k = 0; k < 12; ++k)
			by[(k * 5 + i * 3 + k / 4) % 3].push_back({ 0.58f + 1.167f * static_cast<float>(k), 23.4f });
		const Tint age[3] = { boards, mould, { 0.31f, 0.205f, 0.10f, 0.9f, 0.0f, Wood } };
		for (int k = 0; k < 3; ++k)
			inlay(b, s, by[k], { { -0.52f, -6.4f - 0.12f * static_cast<float>(k) }, { 0.52f, -6.4f - 0.12f * static_cast<float>(k) }, { 0.52f, 6.6f }, { -0.52f, 6.6f } }, age[k], 0.0f, 0.22f + 0.07f * static_cast<float>(k));
		WallSide face = s;
		face.from = s.at(0.0f, 0.0f, 0.3f);
		glaze(b, face, { { 7.0f, 25.2f } }, { 2.2f, 4.4f, 0, 1, { 0.58f, 0.50f, 0.42f, 0.8f, 0.0f, Wood }, kPane, 0.5f }, 1u);
		b.tint = mould;
		b.plaque(face.at(7.0f, 28.0f), s.right, kUp, 3.6f, 0.5f, 0.7f);
		b.tint = fresh; // planks nailed over it where it leaked
		b.plaque(face.at(i & 1 ? 11.0f : 3.0f, 19.6f + static_cast<float>(i)), unit(s.right + kUp * 0.06f), kUp, 4.2f, 0.9f, 0.2f);
	}
	b.tint = kOldWood;
	b.loft({ rectAt(-7.0f, 7.0f, -7.0f, 7.0f, 29.4f), rectAt(-8.2f, 8.2f, -8.2f, 8.2f, 29.5f), rectAt(-8.2f, 8.2f, -8.2f, 8.2f, 29.9f) }, false, false);
	b.tint = slate;
	b.loft({ rectAt(-8.4f, 8.4f, -8.4f, 8.4f, 29.8f), rectAt(-8.4f, 8.4f, -8.4f, 8.4f, 30.1f), rectAt(-0.3f, 0.3f, -0.3f, 0.3f, 33.4f) }, false, true);
	b.tint = { 0.11f, 0.145f, 0.16f, 0.6f, 0.1f, Plaster };
	for (float x : { -1.0f, 1.0f })
		for (float y : { -1.0f, 1.0f })
			b.rod({ x * 8.3f, y * 8.3f, 30.1f }, { 0.0f, 0.0f, 33.5f }, 0.28f, 5);
	// The lamp in its drum, on a pole.
	b.tint = pole;
	b.turned({ -0.1f, 0.0f, 32.8f }, { -0.1f, 0.0f, 39.7f }, { { 0.0f, 0.4f }, { 0.55f, 0.35f }, { 0.56f, 0.16f }, { 1.0f, 0.08f } }, 6);
	const V3 back = { 0.2f, 0.0f, 35.2f }, front = { 3.7f, 0.0f, 35.2f };
	b.tint = { 0.19f, 0.19f, 0.205f, 0.5f, 0.3f, Bare, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f };
	b.turned(back, front, { { 0.0f, 1.7f }, { 0.06f, 2.15f }, { 0.28f, 2.15f }, { 0.31f, 2.3f }, { 0.36f, 2.3f }, { 0.39f, 2.15f }, { 0.68f, 2.15f }, { 0.71f, 2.3f }, { 0.76f, 2.3f }, { 0.79f, 2.15f }, { 0.94f, 2.15f }, { 0.95f, 2.4f }, { 1.0f, 2.4f }, { 1.0f, 2.0f }, { 0.93f, 1.95f } }, 14, false);
	b.tint = { 0.46f, 0.48f, 0.50f, 0.15f, 0.2f };
	b.plaque(back + kFore * 3.2f, kOnFront, kUp, around(0.0f, 0.0f, 1.95f, 12), 0.04f);
	b.tint = kGunmetal;
	b.turned(back + kFore * 3.2f, back + kFore * 3.42f, { { 0.0f, 0.55f }, { 1.0f, 0.4f } }, 8);
	shining(b, { 1.0f, 0.95f, 0.72f }, [&] { b.plaque(back + kFore * 3.25f, kOnFront, kUp, around(0.0f, 0.0f, 1.9f, 12), 0.03f); });

	teamBand(b, rect(-7.2f, 7.2f, -7.2f, 7.2f), 27.4f, 1.6f, 0.5f);
	bagRing(b, 11.4f, 4, 0.0f, 0.0f, 2);
	coils(b, ringOf(rect(-7.9f, 7.9f, -7.9f, 7.9f), 28.9f), 3.0f);
	flagOfTheirs(b, { -1.2f, -0.1f, 23.3f });
}

// A round lookout: a carved foot, a plain white shaft, an open deck under a roof in three scalloped tiers.
void scallopedTower(Builder &b)
{
	begin(b);
	b.gives(8.0f, 5.0f, 6.0f);
	const Tint ochre = { 0.30f, 0.255f, 0.18f, 0.85f, 0.0f, Plaster }, relief = { 0.46f, 0.40f, 0.285f, 0.85f, 0.0f, Plaster }, groove = { 0.17f, 0.125f, 0.08f, 0.9f, 0.0f, Plaster }, teal = { 0.165f, 0.25f, 0.265f, 0.7f, 0.0f, Plaster }, shaft = { 0.63f, 0.64f, 0.65f, 0.85f, 0.0f, Plaster }, shaftUp = { 0.58f, 0.565f, 0.52f, 0.85f, 0.0f, Plaster }, post = { 0.10f, 0.10f, 0.095f, 0.6f, 0.1f, Plaster }, pale = { 0.56f, 0.61f, 0.655f, 0.75f, 0.0f, Plaster }, sea = { 0.115f, 0.19f, 0.275f, 0.65f, 0.0f, Plaster }, black = { 0.03f, 0.05f, 0.075f, 0.6f, 0.0f, Plaster };
	const float t = 22.5f;
	auto carved = [&](float r, float z0, float z1) { // a drum with a panel in relief on every side
		tiers(b, 8, t, { { r, z0 }, { r, z1 } }, ochre);
		const Line plan = around(0.0f, 0.0f, r, 8, t);
		course(b, plan, z0, z0 + 0.8f, 0.35f, relief);
		course(b, plan, z1 - 0.9f, z1, 0.4f, relief);
		const float h = z1 - z0 - 2.4f, mid = (z0 + z1) * 0.5f;
		for (int i = 0; i < 8; ++i)
		{
			const WallSide s = facet(0.0f, 0.0f, r, 8, t, i);
			const float m = s.width * 0.5f;
			b.tint = relief;
			b.plaque(s.at(m, mid), s.right, kUp, s.width - 1.0f, h + 0.7f, 0.2f);
			b.tint = groove;
			b.plaque(s.at(m, mid, 0.2f), s.right, kUp, s.width - 1.7f, h, 0.02f);
			b.tint = relief;
			for (float k : { -1.0f, 1.0f })
			{
				b.plaque(s.at(m + k * s.width * 0.2f, mid, 0.22f), s.right, kUp, around(0.0f, 0.0f, h * 0.38f, 8), 0.25f, 0.12f);
				b.plaque(s.at(m + k * s.width * 0.2f, mid, 0.47f), s.right, kUp, lozenge(h * 0.36f, h * 0.36f), 0.12f);
			}
			b.plaque(s.at(m, mid, 0.22f), s.right, kUp, 0.5f, h, 0.25f);
		}
	};
	carved(9.9f, -0.2f, 9.0f);
	tiers(b, 8, t, { { 9.9f, 8.9f }, { 10.1f, 9.0f }, { 10.0f, 9.5f }, { 7.6f, 12.2f } }, teal);
	tiers(b, 8, t, { { 7.6f, 12.1f }, { 7.7f, 12.3f }, { 7.5f, 13.0f }, { 6.2f, 13.2f } }, relief);
	const Tint seam = { 0.36f, 0.35f, 0.33f, 0.85f, 0.0f, Plaster };
	auto round = [&](float z0, float z1, Tint skin, float r0 = 6.35f, float r1 = 6.35f) {
		b.tint = skin;
		b.turned({ 0.0f, 0.0f, z0 }, { 0.0f, 0.0f, z1 }, { { 0.0f, r0 }, { 1.0f, r1 } }, 18, false);
	};
	auto streaked = [&](float z0, float z1, Tint skin) { // rain has run down it
		for (int tone = 0; tone < 4; ++tone)
		{
			const float k = 0.84f + 0.065f * static_cast<float>(tone);
			b.tint = { skin.r * k, skin.g * k * (0.99f - 0.01f * static_cast<float>(3 - tone)), skin.b * k * (0.94f + 0.02f * static_cast<float>(tone)), 0.88f, 0.0f, Plaster };
			++b.shape;
			for (int i = 0; i < 24; ++i)
				if ((i * 7 + i / 5 + static_cast<int>(z0)) % 4 == tone)
				{
					const float p = 15.0f * static_cast<float>(i), q = p + 15.0f;
					b.face({ onRing(0.0f, 0.0f, z0, 6.4f, p), onRing(0.0f, 0.0f, z0, 6.4f, q), onRing(0.0f, 0.0f, z1, 6.4f, q), onRing(0.0f, 0.0f, z1, 6.4f, p) });
				}
		}
	};
	streaked(12.6f, 30.9f, shaft);
	streaked(30.9f, 49.0f, shaft);
	round(48.9f, 49.4f, seam, 6.42f, 6.42f);
	streaked(49.3f, 68.4f, shaftUp);
	round(30.8f, 31.1f, seam, 6.41f, 6.41f);
	round(68.3f, 68.9f, seam, 6.6f, 6.6f);
	round(68.8f, 74.0f, { 0.50f, 0.485f, 0.44f, 0.85f, 0.0f, Plaster }, 6.5f, 9.4f);
	carved(9.9f, 73.8f, 81.8f);
	tiers(b, 8, t, { { 10.2f, 81.6f }, { 10.3f, 81.8f }, { 10.2f, 83.2f }, { 9.2f, 83.2f }, { 9.0f, 79.6f } }, teal);
	tiers(b, 8, t, { { 9.05f, 79.6f }, { 0.4f, 79.65f } }, { 0.50f, 0.465f, 0.39f, 0.9f, 0.0f, Tiles }, true);
	for (int i = 0; i < 8; ++i)
	{
		const V3 at = onRing(0.0f, 0.0f, 0.0f, 10.1f, 45.0f * static_cast<float>(i));
		b.tint = post;
		b.rod(at + kUp * 83.0f, at + kUp * 94.6f, 0.42f, 6);
		b.tint = pale;
		b.turned(at + kUp * 83.1f, at + kUp * 84.4f, { { 0.0f, 0.75f }, { 0.6f, 0.7f }, { 1.0f, 0.5f } }, 6);
		b.turned(at + kUp * 92.8f, at + kUp * 94.4f, { { 0.0f, 0.5f }, { 0.4f, 0.7f }, { 1.0f, 0.8f } }, 6);
	}
	// The roof: every tier ends in scallops, white over a black edge, blue where the next one shades it.
	struct Tier { float r0, z0, r1, z1, drop; };
	const Tier tier[3] = { { 11.6f, 95.0f, 8.9f, 98.9f, 1.0f }, { 9.6f, 98.6f, 7.6f, 102.4f, 1.1f }, { 8.2f, 102.4f, 5.4f, 106.6f, 1.2f } };
	for (const Tier &k : tier)
	{
		const int n = 48;
		auto edge = [&](int i, float out, float up) {
			const float a = 7.5f * static_cast<float>(i), wave = std::fabs(std::sin(a * 4.0f * 0.0174533f));
			return onRing(0.0f, 0.0f, k.z0 - k.drop * wave + up, (k.r0 + out) * (1.0f + 0.035f * wave), a);
		};
		auto at = [&](int i, float f) { return onRing(0.0f, 0.0f, k.z0 + (k.z1 - k.z0) * f, k.r0 + (k.r1 - k.r0) * (f + 0.12f * std::sin(3.14159f * f) * -1.0f), 7.5f * static_cast<float>(i)); };
		auto quad = [&](V3 p, V3 q, V3 r, V3 s) { b.face({ p, q, r }); b.face({ p, r, s }); };
		b.tint = black;
		++b.shape;
		for (int i = 0; i < n; ++i)
			quad(edge(i, -0.9f, 0.15f), edge(i + 1, -0.9f, 0.15f), edge(i + 1, 0.0f, 0.0f), edge(i, 0.0f, 0.0f));
		++b.shape;
		for (int i = 0; i < n; ++i)
			quad(edge(i, 0.0f, 0.0f), edge(i + 1, 0.0f, 0.0f), edge(i + 1, -0.05f, 0.35f), edge(i, -0.05f, 0.35f));
		const int slant = &k == tier ? 1 : 0;
		for (int tone = 0; tone < 2; ++tone) // strokes of white and blue
		{
			b.tint = tone ? pale : slant ? sea : Tint{ 0.40f, 0.46f, 0.52f, 0.7f, 0.0f, Plaster };
			++b.shape;
			for (int i = tone; i < n; i += 2)
				quad(edge(i, -0.05f, 0.35f), edge(i + 1, -0.05f, 0.35f), at(i + 1 + slant, 0.42f), at(i + slant, 0.42f));
		}
		b.tint = { 0.27f, 0.355f, 0.44f, 0.7f, 0.0f, Plaster };
		++b.shape;
		for (int i = 0; i < n; i += 2)
			b.face({ at(i, 0.42f), at(i + 2, 0.42f), at(i + 2, 0.75f), at(i, 0.75f) });
		b.tint = sea;
		++b.shape;
		for (int i = 0; i < n; i += 2)
			b.face({ at(i, 0.75f), at(i + 2, 0.75f), at(i + 2, 1.05f), at(i, 1.05f) });
	}
	b.tint = post; // boards under the roof
	b.turned({ 0.0f, 0.0f, 94.4f }, { 0.0f, 0.0f, 94.9f }, { { 0.0f, 10.9f }, { 1.0f, 10.9f } }, 16);
	b.tint = pale;
	b.turned({ 0.0f, 0.0f, 106.3f }, { 0.0f, 0.0f, 107.0f }, { { 0.0f, 5.5f }, { 0.5f, 5.7f }, { 1.0f, 5.4f } }, 20, false);
	b.tint = { 0.075f, 0.13f, 0.155f, 0.5f, 0.1f, Plaster };
	b.turned({ 0.0f, 0.0f, 106.8f }, { 0.0f, 0.0f, 108.2f }, { { 0.0f, 5.2f }, { 0.55f, 3.4f }, { 1.0f, 0.9f } }, 16);
	b.on("PEEK", "PEEK");
	b.use(kWhiteTin);
	b.turned({ 0.0f, 0.0f, 107.4f }, { 0.0f, 0.0f, 127.6f }, { { 0.0f, 0.95f }, { 0.36f, 0.72f }, { 0.365f, 0.55f }, { 0.62f, 0.42f }, { 0.625f, 0.28f }, { 1.0f, 0.06f } }, 8);
	b.on("BODY");
	shining(b, { 1.0f, 0.86f, 0.55f }, [&] { b.turned({ 0.0f, 0.0f, 92.8f }, { 0.0f, 0.0f, 94.4f }, { { 0.0f, 0.5f }, { 0.4f, 1.3f }, { 1.0f, 1.3f } }, 8); });
	b.tint = kGunmetal;
	b.turned({ 0.0f, 0.0f, 93.6f }, { 0.0f, 0.0f, 94.6f }, { { 0.0f, 1.5f }, { 1.0f, 0.8f } }, 8);
	{
		const Aside aside(b);
		b.on("LADDER", "LADDER");
		rungs(b, { 10.4f, -4.15f, 0.2f }, { 10.4f, -4.15f, 84.6f }, kLeft, 2.9f);
		b.use(kIron);
		for (float z : { 22.0f, 40.0f, 58.0f }) // stays to the shaft
			tube(b, { 10.4f, -4.15f, z }, { 5.2f, -3.3f, z }, 0.18f);
	}

	teamBand(b, around(0.0f, 0.0f, 9.9f, 8, t), 78.4f, 1.9f, 0.7f);
	teamBand(b, around(0.0f, 0.0f, 9.9f, 8, t), 6.2f, 1.9f, 0.7f);
	bagRing(b, 13.6f, 8, t, 0.0f, 0);
	flagOfTheirs(b, { 0.0f, 1.9f, 107.2f });
}

// Six sides of field stone, two galleries, a neck like a bottle's.
void bottleTower(Builder &b)
{
	begin(b);
	b.gives(5.0f, 3.5f, 4.4f);
	const Tint stone = { 0.51f, 0.415f, 0.27f, 0.9f, 0.0f, Brick, 0.36f, 0.27f, 0.165f }, dressed = { 0.58f, 0.475f, 0.31f, 0.85f, 0.0f, Plaster }, dark = { 0.24f, 0.165f, 0.09f, 0.9f, 0.0f, Plaster }, bronze = { 0.32f, 0.36f, 0.26f, 0.6f, 0.2f, Plaster }, green = { 0.13f, 0.34f, 0.26f, 0.35f, 0.2f, Plaster };
	const float t = 30.0f, r = 5.1f, r2 = 4.05f, r3 = 3.2f;
	tiers(b, 6, t, { { r + 0.3f, -0.2f }, { r + 0.25f, 1.6f }, { r, 2.0f }, { r, 40.6f } }, stone);
	tiers(b, 6, t, { { r, 40.0f }, { 5.7f, 40.4f }, { 5.7f, 41.4f }, { 5.45f, 41.6f }, { 5.6f, 42.4f }, { 6.0f, 42.8f }, { 6.0f, 44.0f }, { 5.85f, 44.2f }, { 5.85f, 44.9f }, { 5.3f, 44.9f } }, dressed);
	tiers(b, 6, t, { { 5.4f, 44.7f }, { r2 - 0.2f, 44.75f } }, { 0.33f, 0.28f, 0.20f, 0.95f, 0.0f, Tiles });
	tiers(b, 6, t, { { r2, 44.6f }, { r2, 63.6f } }, stone);
	const Line upper = around(0.0f, 0.0f, r2, 6, t);
	course(b, upper, 44.8f, 46.0f, 0.3f, dressed);
	course(b, upper, 62.4f, 63.1f, 0.35f, dressed);
	tiers(b, 6, t, { { r2, 63.5f }, { 4.35f, 63.8f }, { 4.4f, 65.2f }, { 4.85f, 65.5f }, { 4.9f, 66.8f }, { 5.3f, 67.1f }, { 5.35f, 68.4f }, { 5.2f, 68.5f }, { r3 - 0.2f, 68.5f } }, dressed);
	tiers(b, 6, t, { { r3, 68.4f }, { r3, 76.0f } }, stone);
	tiers(b, 6, t, { { r3, 75.6f }, { 3.6f, 76.2f }, { 3.75f, 76.4f }, { 3.75f, 77.2f }, { 3.4f, 77.4f } }, dressed, true);
	for (int i = 0; i < 6; ++i)
	{
		const WallSide s = facet(0.0f, 0.0f, r, 6, t, i), u = facet(0.0f, 0.0f, r2, 6, t, i), g = facet(0.0f, 0.0f, 5.45f, 6, t, i), d = facet(0.0f, 0.0f, r3, 6, t, i);
		roughStones(b, s.at(s.width * 0.5f, 21.0f, -0.25f), s.right, kUp, s.width - 0.2f, 37.0f, 30, { 0.46f, 0.37f, 0.235f }, 0.5f);
		// Teeth round the first gallery, some gone.
		b.tint = dressed;
		b.plaque(g.at(g.width * 0.5f, 45.6f, -0.1f), g.right, kUp, g.width, 1.4f, 0.55f);
		const float step = g.width / 3.0f;
		const uint32_t there = i == 1 ? 5u : i == 4 ? 3u : 7u;
		const Spots teeth = { { step * 0.5f, 47.2f }, { step * 1.5f, 47.2f }, { step * 2.5f, 47.2f } }, caps = { { step * 0.5f, 49.0f }, { step * 1.5f, 49.0f }, { step * 2.5f, 49.0f } };
		put(b, g, teeth, there);
		b.plaque(g.at(teeth[0].x, 47.2f, -0.05f), g.right, kUp, 1.5f, 2.0f, 0.45f);
		put(b, g, caps, there & ~(i & 1 ? 2u : 0u));
		b.plaque(g.at(caps[0].x, 48.9f, -0.05f), g.right, kUp, { { -0.55f, -0.75f }, { 0.55f, -0.75f }, { 0.55f, 0.1f }, { 0.0f, 0.8f }, { -0.55f, 0.1f } }, 0.45f);
		// A tall slit on every side.
		b.use(dressed);
		const float m = u.width * 0.5f;
		b.plaque(u.at(m, 49.6f), u.right, kUp, pointed(2.5f, 10.4f, 1.7f), 0.3f);
		b.tint = kBore;
		b.plaque(u.at(m, 50.3f, 0.3f), u.right, kUp, pointed(1.3f, 9.4f, 1.1f), 0.03f);
		if (i % 2 == 0)
			lit(b, u.at(m, 55.2f, 0.32f), u.right, kUp, 1.15f, 8.6f);
		// Honeycombs under the second gallery.
		for (int k = 0; k < 3; ++k)
		{
			const WallSide c = facet(0.0f, 0.0f, 4.4f + 0.48f * static_cast<float>(k), 6, t, i);
			Spots cells;
			for (int q = 0; q < 5 - (k & 1); ++q)
				cells.push_back({ c.width * (static_cast<float>(q) + 0.5f) / static_cast<float>(5 - (k & 1)), 63.95f + 1.6f * static_cast<float>(k) });
			inlay(b, c, cells, pointed(0.72f, 0.5f, 0.6f), dark, 0.02f, 0.05f);
		}
		b.tint = dressed; // niches in the drum
		b.plaque(d.at(d.width * 0.5f, 69.0f), d.right, kUp, { { -1.3f, 0.0f }, { 1.3f, 0.0f }, { 1.3f, 3.4f }, { 0.0f, 6.2f }, { -1.3f, 3.4f } }, 0.25f);
		b.tint = dark;
		b.plaque(d.at(d.width * 0.5f, 69.0f, 0.25f), d.right, kUp, { { -0.85f, 0.0f }, { 0.85f, 0.0f }, { 0.85f, 3.1f }, { 0.0f, 5.1f }, { -0.85f, 3.1f } }, 0.04f);
		// The railing of the second one, gone green.
		const WallSide v = facet(0.0f, 0.0f, 5.0f, 6, t, i);
		b.tint = bronze;
		tube(b, v.at(0.0f, 72.0f), v.at(v.width, 72.0f), 0.2f);
		tube(b, v.at(0.0f, 69.3f), v.at(v.width, 69.3f), 0.18f);
		repeat(b, v.right * (v.width / 6.0f), 5);
		tube(b, v.at(v.width / 6.0f, 68.5f), v.at(v.width / 6.0f, 72.0f), 0.13f);
		b.use({ 0.21f, 0.235f, 0.185f, 0.7f, 0.1f, Plaster });
		const V3 p = v.at(0.0f, 0.0f);
		b.box(p.x - 0.38f, p.x + 0.38f, p.y - 0.38f, p.y + 0.38f, 68.4f, 72.8f, 0.1f);
	}
	// The neck, the fluted bulb, a ball of green glaze.
	const Tint bricks = { 0.53f, 0.42f, 0.27f, 0.85f, 0.0f, Brick, 0.41f, 0.29f, 0.175f };
	auto round = [&](const Line &way, Tint skin, bool lid = false) { // how wide, how high
		std::vector<Ring> all;
		for (P2 p : way)
			all.push_back(flat(around(0.0f, 0.0f, p.x, 14), p.y));
		b.tint = skin;
		b.skin(all, false, lid, 0.6f);
	};
	round({ { 3.3f, 77.2f }, { 2.95f, 78.2f }, { 2.2f, 80.0f }, { 1.65f, 82.0f }, { 1.4f, 84.0f }, { 1.5f, 85.6f } }, bricks);
	round({ { 1.5f, 85.4f }, { 1.85f, 85.6f }, { 1.85f, 86.2f }, { 1.6f, 86.3f } }, dressed);
	round({ { 1.6f, 86.2f }, { 2.3f, 87.0f }, { 2.6f, 88.4f } }, { 0.34f, 0.235f, 0.13f, 0.85f, 0.0f, Plaster });
	b.tint = dressed;
	for (int i = 0; i < 12; ++i)
		strut(b, onRing(0.0f, 0.0f, 86.3f, 1.75f, 30.0f * static_cast<float>(i)), onRing(0.0f, 0.0f, 88.5f, 2.68f, 30.0f * static_cast<float>(i)), 0.4f, 0.3f);
	round({ { 2.6f, 88.3f }, { 2.95f, 88.4f }, { 2.95f, 88.9f }, { 2.75f, 89.0f } }, dressed);
	round({ { 2.75f, 88.9f }, { 2.6f, 89.9f }, { 2.1f, 90.9f }, { 1.3f, 91.7f }, { 0.95f, 92.0f }, { 0.95f, 92.8f } }, bricks, true);
	b.tint = green;
	b.turned({ 0.0f, 0.0f, 92.6f }, { 0.0f, 0.0f, 94.7f }, { { 0.0f, 0.35f }, { 0.15f, 0.35f }, { 0.3f, 0.75f }, { 0.55f, 0.88f }, { 0.8f, 0.65f }, { 1.0f, 0.1f } }, 10);

	teamBand(b, around(0.0f, 0.0f, r, 6, t), 37.6f, 1.9f, 0.7f);
	teamBand(b, upper, 60.8f, 1.6f, 0.6f);
	bagRing(b, 8.4f, 6, t, 0.0f, 0);
	flagOfTheirs(b, { 0.0f, 0.0f, 94.0f });
}

const Tint kGoldStone = { 0.515f, 0.415f, 0.23f, 0.9f, 0.0f, Brick, 0.42f, 0.325f, 0.175f }, kGoldTrim = { 0.62f, 0.53f, 0.34f, 0.85f, 0.0f, Plaster };

// A square tower of golden stone: piers at its corners, a carved panel, twin arches with shutters under a frieze in red, a cabin with a spire of lead.
void archesTower(Builder &b)
{
	begin(b);
	b.gives(8.0f, 7.0f, 7.0f);
	const Tint shutter = { 0.185f, 0.105f, 0.075f, 0.8f, 0.0f, Wood }, slat = { 0.11f, 0.06f, 0.045f, 0.8f, 0.0f, Plaster }, red = { 0.40f, 0.215f, 0.185f, 0.8f, 0.0f, Plaster }, grey = { 0.40f, 0.385f, 0.41f, 0.8f, 0.0f, Plaster }, white = { 0.60f, 0.57f, 0.52f, 0.8f, 0.0f, Plaster }, carved = { 0.375f, 0.285f, 0.155f, 0.9f, 0.0f, Plaster }, deep = { 0.20f, 0.135f, 0.07f, 0.9f, 0.0f, Plaster }, lead = { 0.185f, 0.19f, 0.185f, 0.55f, 0.2f, Plaster }, roof = { 0.27f, 0.245f, 0.205f, 0.95f, 0.0f, Tiles };
	const float h = 10.0f, core = 9.0f;
	b.tint = kGoldStone;
	b.loft({ rectAt(-core, core, -core, core, -0.2f), rectAt(-core, core, -core, core, 35.8f) }, false, false);
	for (float x : { -1.0f, 1.0f })
		for (float y : { -1.0f, 1.0f })
		{
			b.tint = kGoldStone;
			const float x0 = std::min(x * h, x * 5.6f), x1 = std::max(x * h, x * 5.6f), y0 = std::min(y * h, y * 5.6f), y1 = std::max(y * h, y * 5.6f);
			b.loft({ rectAt(x0, x1, y0, y1, -0.2f), rectAt(x0, x1, y0, y1, 35.8f) }, false, false);
			b.tint = kGoldTrim;
			b.loft({ rectAt(x0 - 0.25f, x1 + 0.25f, y0 - 0.25f, y1 + 0.25f, -0.2f), rectAt(x0 - 0.25f, x1 + 0.25f, y0 - 0.25f, y1 + 0.25f, 1.6f), rectAt(x0, x1, y0, y1, 1.9f) }, false, false);
		}
	b.tint = kGoldTrim; // the ledge
	b.loft({ rectAt(-h, h, -h, h, 34.4f), rectAt(-10.6f, 10.6f, -10.6f, 10.6f, 35.0f), rectAt(-10.8f, 10.8f, -10.8f, 10.8f, 35.4f), rectAt(-11.6f, 11.6f, -11.6f, 11.6f, 35.6f), rectAt(-11.6f, 11.6f, -11.6f, 11.6f, 36.4f), rectAt(-9.4f, 9.4f, -9.4f, 9.4f, 36.7f) }, false, false);
	b.tint = kGoldStone;
	b.loft({ rectAt(-9.4f, 9.4f, -9.4f, 9.4f, 36.0f), rectAt(-9.4f, 9.4f, -9.4f, 9.4f, 55.6f) }, false, false);
	b.tint = red;
	b.loft({ rectAt(-9.4f, 9.4f, -9.4f, 9.4f, 54.8f), rectAt(-10.0f, 10.0f, -10.0f, 10.0f, 55.2f), rectAt(-10.0f, 10.0f, -10.0f, 10.0f, 56.6f), rectAt(-9.0f, 9.0f, -9.0f, 9.0f, 56.6f), rectAt(-9.0f, 9.0f, -9.0f, 9.0f, 55.4f) }, false, false);
	b.tint = roof;
	stripe(b, -9.1f, 9.1f, -9.1f, 9.1f, 55.5f);
	for (int i = 0; i < 4; ++i)
	{
		const WallSide s = sideOf(static_cast<Facing>(i), -core, core, -core, core), u = sideOf(static_cast<Facing>(i), -9.4f, 9.4f, -9.4f, 9.4f), p = sideOf(static_cast<Facing>(i), -10.0f, 10.0f, -10.0f, 10.0f), c = sideOf(static_cast<Facing>(i), -4.7f, 4.7f, -4.7f, 4.7f);
		const float m = s.width * 0.5f, um = u.width * 0.5f;
		// The door between two columns.
		b.tint = kGoldTrim;
		b.plaque(s.at(m, 0.0f), s.right, kUp, pointed(6.4f, 7.6f, 4.0f), 0.4f);
		b.tint = shutter;
		b.plaque(s.at(m, 0.2f, 0.4f), s.right, kUp, pointed(4.4f, 6.8f, 3.2f), 0.06f);
		inlay(b, s, grid({ m - 1.05f, m + 1.05f }, { 1.8f, 4.4f, 7.0f }), { { -0.8f, -1.0f }, { 0.8f, -1.0f }, { 0.8f, 1.0f }, { -0.8f, 1.0f } }, slat, 0.46f, 0.16f);
		b.tint = kGoldTrim;
		b.plaque(s.at(m, 12.6f), s.right, kUp, 10.2f, 1.2f, 1.0f);
		put(b, s, { { m - 4.1f, 0.0f }, { m + 4.1f, 0.0f } });
		b.tint = white;
		b.turned(s.at(m - 4.1f, 0.0f, 0.5f), s.at(m - 4.1f, 12.1f, 0.5f), { { 0.0f, 0.95f }, { 0.08f, 0.95f }, { 0.1f, 0.6f }, { 0.84f, 0.55f }, { 0.87f, 0.9f }, { 1.0f, 1.05f } }, 8);
		b.use(grey);
		// The carved panel: a grey border with studs, a sheet of cut stone inside it.
		b.plaque(s.at(m, 24.4f), s.right, kUp, 10.6f, 19.6f, 0.5f);
		b.tint = kGoldTrim;
		b.plaque(s.at(m, 24.4f, 0.5f), s.right, kUp, 7.8f, 16.6f, 0.2f);
		b.tint = deep;
		b.plaque(s.at(m, 24.4f, 0.7f), s.right, kUp, 6.8f, 15.6f, 0.03f);
		for (float a : { m - 4.6f, m + 4.6f })
		{
			inlay(b, s, column(a, 15.8f, 33.0f, 9), lozenge(1.0f, 1.5f), white, 0.5f);
			inlay(b, s, column(a, 16.9f, 31.9f, 8), lozenge(0.6f, 0.6f), red, 0.5f);
		}
		inlay(b, s, { { m - 2.4f, 33.4f }, { m, 33.4f }, { m + 2.4f, 33.4f }, { m - 2.4f, 15.4f }, { m, 15.4f }, { m + 2.4f, 15.4f } }, lozenge(1.7f, 0.9f), white, 0.5f);
		inlay(b, s, grid({ m - 2.2f, m, m + 2.2f }, { 18.4f, 21.4f, 24.4f, 27.4f, 30.4f }), lozenge(2.1f, 2.9f), kGoldTrim, 0.73f, 0.14f);
		inlay(b, s, grid({ m - 2.2f, m, m + 2.2f }, { 18.4f, 21.4f, 24.4f, 27.4f, 30.4f }), lozenge(1.1f, 1.6f), carved, 0.87f, 0.05f);
		inlay(b, s, grid({ m - 1.1f, m + 1.1f }, { 19.9f, 22.9f, 25.9f, 28.9f }), lozenge(1.0f, 1.3f), kGoldTrim, 0.73f, 0.14f);
		// The twin arches: shutters, a horseshoe of stones over each, three columns.
		b.tint = kGoldTrim;
		for (float e : { -1.0f, 1.0f })
			b.plaque(u.at(um + e * 8.6f, 45.4f), u.right, kUp, 1.0f, 17.6f, 0.5f);
		b.plaque(u.at(um, 37.2f), u.right, kUp, 18.2f, 1.4f, 0.6f);
		b.plaque(u.at(um, 53.8f), u.right, kUp, 18.2f, 0.9f, 0.6f);
		b.tint = red; // the field over the arches, white tiles in it
		b.plaque(u.at(um, 50.3f), u.right, kUp, 16.2f, 6.2f, 0.2f);
		inlay(b, u, column(um, 49.0f, 52.4f, 3), lozenge(1.1f, 1.2f), white, 0.2f);
		for (float e : { -1.0f, 1.0f })
		{
			inlay(b, u, column(um + e * 7.3f, 49.0f, 52.4f, 3), lozenge(1.1f, 1.2f), white, 0.2f);
			inlay(b, u, { { um + e * 1.6f, 52.5f }, { um + e * 5.8f, 52.5f }, { um + e * 1.0f, 50.8f }, { um + e * 6.6f, 50.8f } }, lozenge(0.8f, 0.9f), white, 0.2f);
		}
		const Spots two = { { um - 3.75f, 46.6f }, { um + 3.75f, 46.6f } };
		put(b, u, two);
		const V3 o = u.at(two[0].x, two[0].y), out = u.out();
		b.tint = kGoldTrim;
		b.plaque(o + out * 0.1f, u.right, kUp, around(0.0f, 0.0f, 3.5f, 16), 0.3f);
		b.tint = shutter;
		b.plaque(o + out * 0.4f, u.right, kUp, around(0.0f, 0.0f, 2.6f, 14), 0.05f);
		b.plaque(o - kUp * 4.7f + out * 0.36f, u.right, kUp, 4.8f, 7.8f, 0.07f);
		b.tint = kGoldTrim;
		for (int k = 0; k < 9; ++k) // its stones
		{
			const float a = (-18.0f + 27.0f * static_cast<float>(k)) * 0.0174533f, w = 9.5f * 0.0174533f;
			auto q = [&](float r, float at) { return P2{ r * std::cos(at), r * std::sin(at) }; };
			b.plaque(o + out * 0.4f, u.right, kUp, { q(2.6f, a - w), q(3.4f, a - w), q(3.4f, a + w), q(2.6f, a + w) }, 0.3f);
		}
		b.tint = slat;
		b.plaque(o - kUp * 2.6f + out * 0.44f, u.right, kUp, 0.22f, 11.8f, 0.05f);
		for (int k = 0; k < 5; ++k)
			b.plaque(o + kUp * (1.4f - 2.2f * static_cast<float>(k)) + out * 0.44f, u.right, kUp, 4.0f, 0.3f, 0.14f);
		put(b, u, two, i & 1 ? 1u : 2u);
		shining(b, { 0.95f, 0.62f, 0.28f }, [&] { b.plaque(o - kUp * 2.0f + out * 0.52f, u.right, kUp, 1.0f, 8.4f, 0.02f); });
		put(b, u, { { um - 6.9f, 38.0f }, { um, 38.0f }, { um + 6.9f, 38.0f } });
		b.tint = white;
		b.turned(u.at(um - 6.9f, 37.9f, 0.6f), u.at(um - 6.9f, 46.0f, 0.6f), { { 0.0f, 0.8f }, { 0.1f, 0.8f }, { 0.13f, 0.5f }, { 0.78f, 0.45f }, { 0.82f, 0.8f }, { 1.0f, 0.95f } }, 8);
		// Teeth on the parapet, red and white in turn.
		Spots odd, even;
		for (int k = 0; k < 10; ++k)
			((k & 1) ? odd : even).push_back({ 1.0f + 2.0f * static_cast<float>(k), 57.2f });
		const Line tooth = { { -0.75f, -0.8f }, { 0.75f, -0.8f }, { 0.75f, 0.2f }, { 0.0f, 0.8f }, { -0.75f, 0.2f } };
		inlay(b, p, odd, tooth, red, -0.7f, 0.65f);
		inlay(b, p, even, tooth, white, -0.7f, 0.65f);
		inlay(b, p, odd, lozenge(0.9f, 0.9f), white, 0.0f, 0.06f);
		// The cabin's arched doors.
		b.tint = kGoldTrim;
		b.plaque(c.at(4.7f, 55.6f), c.right, kUp, rounded(4.6f, 4.8f, 2.6f, 8), 0.35f);
		b.tint = { 0.33f, 0.215f, 0.10f, 0.85f, 0.0f, Boards };
		b.plaque(c.at(4.7f, 55.6f, 0.35f), c.right, kUp, rounded(3.3f, 4.6f, 1.8f, 8), 0.05f);
		b.tint = deep;
		b.plaque(c.at(4.7f, 58.8f, 0.4f), c.right, kUp, 0.25f, 6.4f, 0.1f);
		b.plaque(c.at(4.7f, 60.2f, 0.4f), c.right, kUp, 3.3f, 0.3f, 0.1f);
	}
	b.tint = kGoldStone;
	b.loft({ rectAt(-4.7f, 4.7f, -4.7f, 4.7f, 55.4f), rectAt(-4.7f, 4.7f, -4.7f, 4.7f, 67.4f) }, false, false);
	b.tint = kGoldTrim;
	b.loft({ rectAt(-4.7f, 4.7f, -4.7f, 4.7f, 66.8f), rectAt(-5.1f, 5.1f, -5.1f, 5.1f, 67.1f), rectAt(-5.1f, 5.1f, -5.1f, 5.1f, 68.1f), rectAt(-3.8f, 3.8f, -3.8f, 3.8f, 68.2f) }, false, false);
	const float q[5] = { 3.9f, 2.9f, 2.05f, 1.35f, 0.8f }, z[5] = { 68.1f, 70.0f, 72.1f, 74.5f, 76.7f };
	std::vector<Ring> spire;
	for (int k = 0; k < 5; ++k)
		spire.push_back(rectAt(-q[k], q[k], -q[k], q[k], z[k]));
	b.tint = lead;
	b.loft(spire, false, true);
	b.tint = { 0.25f, 0.255f, 0.25f, 0.5f, 0.2f, Plaster };
	for (float x : { -1.0f, 1.0f })
		for (float y : { -1.0f, 1.0f })
			for (int k = 0; k < 4; ++k)
				bar(b, { x * q[k], y * q[k], z[k] }, { x * q[k + 1], y * q[k + 1], z[k + 1] }, 0.2f);
	runs(b, sideOf(Front, -h, h, -h, h), { { 2.0f, 34.0f }, { 17.6f, 34.0f } }, 2.4f, 13.0f, { 0.33f, 0.26f, 0.155f, 0.9f, 0.0f, Marking, 0.42f, 0.34f, 0.20f });

	teamBand(b, rect(-9.4f, 9.4f, -9.4f, 9.4f), 53.0f, 1.9f, 1.0f);
	bagRing(b, 11.6f, 4, 0.0f, 0.0f, 2);
	bagRing(b, 7.6f, 4, 0.0f, 55.5f, 1, 2);
	coils(b, ringOf(rect(-10.2f, 10.2f, -10.2f, 10.2f), 57.2f), 3.2f);
	flagOfTheirs(b, { 0.0f, 0.0f, 70.4f });
}

// A square tower covered in cut stone, a band of tiles below its coping, a white cabin on top.
void carvedTower(Builder &b)
{
	begin(b);
	b.gives(6.0f, 5.5f, 5.4f);
	const Tint sand = { 0.60f, 0.475f, 0.345f, 0.88f, 0.0f, Plaster }, ochre = { 0.51f, 0.335f, 0.175f, 0.9f, 0.0f, Plaster }, brown = { 0.33f, 0.205f, 0.12f, 0.9f, 0.0f, Plaster }, rose = { 0.66f, 0.56f, 0.455f, 0.85f, 0.0f, Plaster }, teal = { 0.075f, 0.245f, 0.215f, 0.6f, 0.0f, Plaster }, glaze_ = { 0.27f, 0.36f, 0.42f, 0.5f, 0.0f, Plaster }, pale = { 0.55f, 0.58f, 0.62f, 0.5f, 0.0f, Plaster }, cream = { 0.70f, 0.635f, 0.49f, 0.8f, 0.0f, Plaster }, white = { 0.72f, 0.715f, 0.70f, 0.85f, 0.0f, Plaster };
	const float h = 7.0f;
	auto trunk = [&](float z0, float z1, Tint skin) {
		b.tint = skin;
		b.loft({ rectAt(-h, h, -h, h, z0), rectAt(-h, h, -h, h, z1) }, false, false);
	};
	b.tint = ochre;
	b.loft({ rectAt(-7.2f, 7.2f, -7.2f, 7.2f, -0.2f), rectAt(-7.2f, 7.2f, -7.2f, 7.2f, 2.4f), rectAt(-h, h, -h, h, 2.7f) }, false, false);
	trunk(2.0f, 14.0f, ochre);
	trunk(14.0f, 27.0f, { 0.56f, 0.40f, 0.255f, 0.9f, 0.0f, Plaster });
	trunk(27.0f, 42.6f, sand);
	trunk(42.4f, 48.4f, glaze_);
	b.tint = cream;
	b.loft({ rectAt(-h, h, -h, h, 48.0f), rectAt(-7.35f, 7.35f, -7.35f, 7.35f, 48.3f), rectAt(-7.35f, 7.35f, -7.35f, 7.35f, 50.0f), rectAt(-5.9f, 5.9f, -5.9f, 5.9f, 50.0f), rectAt(-5.9f, 5.9f, -5.9f, 5.9f, 48.6f) }, false, false);
	b.tint = { 0.40f, 0.43f, 0.45f, 0.8f, 0.0f, Tiles };
	stripe(b, -6.0f, 6.0f, -6.0f, 6.0f, 48.7f);
	const Line tower = rect(-h, h, -h, h);
	course(b, tower, 41.6f, 42.5f, 0.25f, rose);
	for (int i = 0; i < 4; ++i)
	{
		const WallSide s = sideOf(static_cast<Facing>(i), -h, h, -h, h);
		const float m = h, z0 = i == Left ? 13.4f : 7.0f;
		b.tint = rose; // the frame round the cut stone
		for (float a : { 1.0f, 13.0f })
			b.plaque(s.at(a, (z0 + 41.6f) * 0.5f), s.right, kUp, 1.2f, 41.6f - z0, 0.22f);
		b.plaque(s.at(m, z0), s.right, kUp, 13.2f, 1.0f, 0.24f);
		const int n = static_cast<int>((40.0f - z0) / 2.6f);
		for (float a : { 1.0f, 13.0f })
			inlay(b, s, column(a, z0 + 2.0f, 40.4f, n), lozenge(0.75f, 1.6f), brown, 0.22f, 0.06f);
		// A pointed arch at the head, tiles in its corners.
		b.tint = brown;
		b.plaque(s.at(m, 33.4f), s.right, kUp, pointed(9.4f, 2.6f, 5.0f), 0.1f);
		b.tint = rose;
		b.plaque(s.at(m, 33.4f, 0.1f), s.right, kUp, pointed(8.0f, 2.4f, 4.0f), 0.1f);
		b.tint = teal;
		for (float e : { -1.0f, 1.0f })
		{
			Line corner = { { e * 5.0f, 37.6f }, { e * 5.0f, 41.2f }, { e * 1.6f, 41.2f } };
			if (e < 0.0f)
				std::reverse(corner.begin(), corner.end());
			b.plaque(s.at(m, 0.0f), s.right, kUp, corner, 0.14f);
			b.plaque(s.at(m + e * 1.5f, 35.2f, 0.2f), s.right, kUp, lozenge(1.5f, 2.2f), 0.08f);
		}
		b.tint = brown;
		b.plaque(s.at(m, 36.6f, 0.2f), s.right, kUp, lozenge(2.0f, 1.8f), 0.08f);
		// The cut stone: rosettes and lozenges, their ground left dark.
		const float low = z0 + 1.6f;
		const int rows = static_cast<int>((33.0f - low) / 5.2f);
		const float step = (33.0f - low) / static_cast<float>(rows);
		b.tint = brown;
		b.plaque(s.at(m, (low + 33.0f) * 0.5f), s.right, kUp, 9.6f, 32.6f - low, 0.06f);
		std::vector<float> middles, between;
		for (int k = 0; k < rows; ++k)
		{
			middles.push_back(low + step * (static_cast<float>(k) + 0.5f));
			if (k > 0)
				between.push_back(low + step * static_cast<float>(k));
		}
		const Tint cut = { 0.62f, 0.475f, 0.335f, 0.88f, 0.0f, Plaster };
		inlay(b, s, grid({ m }, middles), around(0.0f, 0.0f, 2.0f, 8), cut, 0.06f, 0.16f);
		inlay(b, s, grid({ m }, middles), around(0.0f, 0.0f, 1.35f, 8), brown, 0.22f, 0.02f);
		inlay(b, s, grid({ m }, middles), lozenge(1.7f, 1.7f), cut, 0.24f, 0.08f);
		inlay(b, s, grid({ m - 3.6f, m + 3.6f }, middles), lozenge(1.9f, 3.9f), cut, 0.06f, 0.16f);
		inlay(b, s, grid({ m - 3.6f, m + 3.6f }, middles), lozenge(0.8f, 1.7f), brown, 0.22f, 0.02f);
		inlay(b, s, grid({ m - 2.1f, m + 2.1f }, between), lozenge(2.4f, 1.9f), cut, 0.06f, 0.16f);
		inlay(b, s, grid({ m }, between), lozenge(1.1f, 1.3f), cut, 0.06f, 0.16f);
		inlay(b, s, grid({ m - 4.3f, m + 4.3f }, between), lozenge(0.9f, 1.3f), cut, 0.06f, 0.16f);
		// The band of tiles.
		inlay(b, s, grid({ 1.4f, 4.2f, 7.0f, 9.8f, 12.6f }, { 45.4f }), lozenge(2.6f, 5.0f), pale);
		inlay(b, s, grid({ 1.4f, 4.2f, 7.0f, 9.8f, 12.6f }, { 45.4f }), lozenge(1.7f, 3.3f), teal, 0.12f);
		inlay(b, s, grid({ 1.4f, 4.2f, 7.0f, 9.8f, 12.6f }, { 45.4f }), lozenge(0.7f, 1.3f), pale, 0.24f);
		inlay(b, s, grid({ 2.8f, 5.6f, 8.4f, 11.2f }, { 43.6f, 47.2f }), lozenge(1.3f, 1.5f), teal);
		// The cabin's lattices under a frieze of black teeth.
		const WallSide c = sideOf(static_cast<Facing>(i), -4.2f, 4.2f, -4.2f, 4.2f);
		b.tint = white;
		b.plaque(c.at(4.2f, 53.2f), c.right, kUp, 5.2f, 7.6f, 0.2f);
		b.tint = kBore;
		b.plaque(c.at(4.2f, 53.2f, 0.2f), c.right, kUp, 4.2f, 6.8f, 0.02f);
		shining(b, { 0.95f, 0.74f, 0.42f }, [&] { b.plaque(c.at(4.2f, 53.2f, 0.22f), c.right, kUp, 3.8f, 6.4f, 0.02f); });
		inlay(b, c, grid({ 2.85f, 4.2f, 5.55f }, { 50.9f, 53.2f, 55.5f }), lozenge(1.15f, 2.0f), white, 0.26f, 0.12f);
		inlay(b, c, grid({ 3.52f, 4.88f }, { 52.05f, 54.35f }), lozenge(0.55f, 0.95f), white, 0.26f, 0.12f);
		inlay(b, c, grid({ 0.9f, 2.0f, 3.1f, 4.2f, 5.3f, 6.4f, 7.5f }, { 58.0f }), { { -0.38f, 0.8f }, { 0.0f, -0.9f }, { 0.38f, 0.8f } }, { 0.10f, 0.105f, 0.12f, 0.7f, 0.0f, Plaster });
	}
	b.tint = white;
	b.loft({ rectAt(-4.2f, 4.2f, -4.2f, 4.2f, 48.4f), rectAt(-4.2f, 4.2f, -4.2f, 4.2f, 59.0f) }, false, false);
	b.loft({ rectAt(-4.2f, 4.2f, -4.2f, 4.2f, 58.9f), rectAt(-4.55f, 4.55f, -4.55f, 4.55f, 59.0f), rectAt(-4.55f, 4.55f, -4.55f, 4.55f, 59.4f), rectAt(-0.3f, 0.3f, -0.3f, 0.3f, 62.1f) }, false, true);
	// The porch.
	const WallSide l = sideOf(Left, -h, h, -h, h);
	auto quad = [&](const Line &shape, float off) { b.plaque(l.at(h, 0.0f), l.right, kUp, shape, off); };
	b.tint = ochre;
	quad({ { -4.9f, 0.0f }, { 4.9f, 0.0f }, { 4.9f, 8.6f }, { 3.4f, 9.9f }, { 0.0f, 11.6f }, { -3.4f, 9.9f }, { -4.9f, 8.6f } }, 1.5f);
	b.tint = rose;
	b.plaque(l.at(h, 0.0f, 1.5f), l.right, kUp, { { -4.4f, 0.0f }, { 4.4f, 0.0f }, { 4.4f, 8.3f }, { 3.1f, 9.4f }, { 0.0f, 10.9f }, { -3.1f, 9.4f }, { -4.4f, 8.3f } }, 0.15f);
	b.tint = brown;
	b.plaque(l.at(h, 0.0f, 1.65f), l.right, kUp, pointed(6.0f, 6.2f, 2.4f), 0.03f);
	const Tint leaf = { 0.10f, 0.255f, 0.28f, 0.75f, 0.0f, Boards };
	b.tint = leaf;
	b.plaque(l.at(h, 0.1f, 1.68f), l.right, kUp, pointed(5.2f, 5.9f, 1.9f), 0.06f);
	b.tint = { 0.05f, 0.13f, 0.145f, 0.7f, 0.0f, Plaster };
	b.plaque(l.at(h, 3.9f, 1.74f), l.right, kUp, 0.25f, 7.2f, 0.08f);
	inlay(b, l, grid({ h - 1.9f, h - 0.8f, h + 0.8f, h + 1.9f }, { 1.4f, 3.4f, 5.4f }), lozenge(0.35f, 0.35f), kGilt, 1.74f, 0.15f);
	for (float e : { -1.0f, 1.0f })
		inlay(b, l, column(h + e * 3.7f, 1.4f, 7.6f, 4), lozenge(0.8f, 1.3f), brown, 1.65f, 0.05f);
	b.tint = kFlagstones;
	b.box(-3.6f, 3.6f, 8.6f, 10.4f, 0.0f, 0.5f, 0.1f);

	teamBand(b, tower, 46.0f, 1.9f, 0.7f);
	bagRing(b, 9.6f, 4, 0.0f, 0.0f, 1);
	flagOfTheirs(b, { 0.0f, 0.0f, 57.7f });
}

// A square trunk drawn over with lozenges, on a foot with eight sides; above a gallery a little turret turned the same way.
void lozengeTower(Builder &b)
{
	begin(b);
	b.gives(6.0f, 4.5f, 5.0f);
	const Tint sand = { 0.60f, 0.475f, 0.265f, 0.88f, 0.0f, Plaster }, light = { 0.66f, 0.545f, 0.325f, 0.88f, 0.0f, Plaster }, brown = { 0.165f, 0.12f, 0.075f, 0.9f, 0.0f, Plaster }, rust = { 0.335f, 0.155f, 0.085f, 0.9f, 0.0f, Plaster }, foot = { 0.50f, 0.43f, 0.265f, 0.9f, 0.0f, Plaster };
	const float t = 21.4f, turn = 66.4f, r = 4.45f, base = 7.6f;
	// The foot: dark arches all round, a row of little openings above them.
	tiers(b, 8, t, { { base + 0.25f, -0.2f }, { base + 0.25f, 1.2f }, { base, 1.5f }, { base, 22.0f } }, foot);
	const Line around_ = around(0.0f, 0.0f, base, 8, t);
	course(b, around_, 12.6f, 13.3f, 0.25f, light);
	course(b, around_, 17.6f, 18.3f, 0.25f, light);
	course(b, around_, 20.8f, 22.2f, 0.35f, light);
	tiers(b, 8, t, { { base + 0.1f, 22.1f }, { 5.0f, 23.4f }, { 3.4f, 23.5f } }, sand);
	for (int i = 0; i < 8; ++i)
	{
		const WallSide s = facet(0.0f, 0.0f, base, 8, t, i);
		const float m = s.width * 0.5f;
		b.tint = light;
		b.plaque(s.at(m, 0.0f), s.right, kUp, rounded(4.0f, 9.4f, 2.0f, 8), 0.3f);
		b.tint = kBore;
		b.plaque(s.at(m, 0.0f, 0.3f), s.right, kUp, rounded(2.9f, 9.2f, 1.45f, 8), 0.03f);
		if (i % 3 == 0)
			lit(b, s.at(m, 5.0f, 0.34f), s.right, kUp, 2.6f, 8.4f);
		for (float a : { 0.75f, s.width - 0.75f })
			inlay(b, s, column(a, 2.4f, 11.2f, 5), lozenge(0.7f, 1.4f), brown, 0.0f, 0.08f);
		inlay(b, s, { { m - 1.8f, 15.4f }, { m, 15.4f }, { m + 1.8f, 15.4f } }, { { -0.6f, -1.3f }, { 0.6f, -1.3f }, { 0.6f, 1.3f }, { -0.6f, 1.3f } }, kBore, 0.0f, 0.05f);
		inlay(b, s, { { m - 2.4f, 19.5f }, { m - 0.8f, 19.5f }, { m + 0.8f, 19.5f }, { m + 2.4f, 19.5f } }, lozenge(1.1f, 1.7f), rust, 0.0f, 0.08f);
	}
	// The trunk.
	tiers(b, 4, turn, { { r, 23.0f }, { r, 73.2f } }, sand);
	const Line trunk = around(0.0f, 0.0f, r, 4, turn);
	for (int i = 0; i < 4; ++i)
	{
		const WallSide s = facet(0.0f, 0.0f, r, 4, turn, i);
		const float w = s.width, m = w * 0.5f, z0 = 28.4f, z1 = 67.8f;
		const int n = 5;
		const float step = (z1 - z0) / static_cast<float>(n - 1), k = step * 0.94f;
		// Lozenges one in the other, halves of them at both edges between.
		const Spots at = column(m, z0, z1, n);
		const float wide[6] = { 7.4f, 6.1f, 4.7f, 3.5f, 2.2f, 1.1f };
		for (int q = 0; q < 6; ++q)
			inlay(b, s, at, lozenge(wide[q], k * wide[q] / wide[0]), q & 1 ? light : q == 2 ? rust : brown, 0.05f * static_cast<float>(q), 0.05f);
		const Spots halves = column(0.0f, z0 + step * 0.5f, z1 - step * 0.5f, n - 1);
		for (int q = 0; q < 5; ++q)
		{
			const float a = wide[q] * 0.5f, up = k * wide[q] / wide[0] * 0.5f;
			const Tint paint = q & 1 ? light : q == 2 ? rust : brown;
			Spots right = halves;
			for (P2 &p : right)
				p.x = w;
			inlay(b, s, halves, { { 0.0f, -up }, { a, 0.0f }, { 0.0f, up } }, paint, 0.05f * static_cast<float>(q), 0.05f);
			inlay(b, s, right, { { 0.0f, up }, { -a, 0.0f }, { 0.0f, -up } }, paint, 0.05f * static_cast<float>(q), 0.05f);
		}
	}
	// It widens from four sides to eight, a parapet on that.
	Line square;
	for (int i = 0; i < 4; ++i)
		for (float e : { -3.0f, 3.0f })
		{
			const V3 p = onRing(0.0f, 0.0f, 0.0f, r / std::cos(0.7853982f), t + 90.0f * static_cast<float>(i) + e);
			square.push_back({ p.x, p.y });
		}
	const Line eight = around(0.0f, 0.0f, 6.0f, 8, t);
	b.tint = brown;
	b.loft({ flat(grown(trunk, 0.15f), 71.8f), flat(grown(trunk, 0.15f), 73.4f) }, false, false);
	b.tint = foot;
	b.loft({ flat(square, 73.0f), flat(eight, 78.6f) }, false, false);
	tiers(b, 8, t, { { 6.0f, 78.4f }, { 6.35f, 78.8f }, { 6.35f, 81.4f } }, sand);
	tiers(b, 8, t, { { 6.35f, 81.2f }, { 6.6f, 81.4f }, { 6.6f, 82.0f }, { 5.7f, 82.0f }, { 5.7f, 80.6f } }, light);
	tiers(b, 8, t, { { 5.8f, 80.7f }, { 2.6f, 80.75f } }, { 0.36f, 0.31f, 0.225f, 0.95f, 0.0f, Tiles });
	for (int i = 0; i < 8; ++i)
	{
		const WallSide s = facet(0.0f, 0.0f, 6.35f, 8, t, i);
		Spots at;
		for (int k = 0; k < 5; ++k)
			at.push_back({ s.width * (static_cast<float>(k) + 0.5f) / 5.0f, 80.1f });
		inlay(b, s, at, lozenge(0.85f, 1.7f), i & 1 ? rust : brown, 0.0f, 0.08f);
	}
	// The turret.
	const float c = 3.45f;
	tiers(b, 4, turn, { { c, 80.6f }, { c, 94.6f } }, sand);
	tiers(b, 4, turn, { { c, 94.2f }, { c + 0.3f, 94.4f }, { c + 0.3f, 95.0f }, { 0.12f, 100.0f } }, light, true);
	for (int i = 0; i < 4; ++i)
	{
		const WallSide s = facet(0.0f, 0.0f, c, 4, turn, i);
		const float w = s.width, m = w * 0.5f;
		b.tint = light;
		b.plaque(s.at(m, 80.7f), s.right, kUp, rounded(3.4f, 5.0f, 1.7f, 8), 0.2f);
		b.tint = kBore;
		b.plaque(s.at(m, 80.7f, 0.2f), s.right, kUp, rounded(2.5f, 4.9f, 1.25f, 8), 0.03f);
		lit(b, s.at(m, 83.2f, 0.24f), s.right, kUp, 2.3f, 4.6f);
		for (float a : { 0.55f, w - 0.55f })
			inlay(b, s, column(a, 82.2f, 93.0f, 6), lozenge(0.65f, 1.5f), rust, 0.0f, 0.06f);
		inlay(b, s, grid({ m - 1.7f, m, m + 1.7f }, { 88.6f, 91.0f }), lozenge(1.35f, 1.9f), brown, 0.0f, 0.06f);
		inlay(b, s, grid({ m - 1.7f, m, m + 1.7f }, { 88.6f, 91.0f }), lozenge(0.6f, 0.85f), light, 0.06f, 0.05f);
		inlay(b, s, { { m - 1.8f, 92.7f }, { m - 0.6f, 92.7f }, { m + 0.6f, 92.7f }, { m + 1.8f, 92.7f } }, rounded(0.6f, 0.7f, 0.3f, 4), brown, 0.0f, 0.05f);
		// Lozenges on the slope of its roof.
		const V3 out = s.out(), up = unit(kUp * 5.0f - out * 3.6f);
		auto on = [&](float a, float v) { return s.at(m + a, 95.0f, 0.3f) + up * v; };
		for (int q = 0; q < 3; ++q)
		{
			b.tint = q & 1 ? light : q ? rust : brown;
			b.plaque(on(0.0f, 2.5f) + unit(cross(s.right, up)) * (0.05f * static_cast<float>(q)), s.right, up, lozenge(2.6f - 0.8f * static_cast<float>(q), 3.3f - 1.0f * static_cast<float>(q)), 0.05f);
		}
		b.tint = brown;
		for (float e : { -1.0f, 1.0f })
			b.plaque(on(e * 2.1f, 0.95f), s.right, up, lozenge(1.2f, 1.4f), 0.05f);
	}
	b.tint = kGilt;
	b.turned({ 0.0f, 0.0f, 99.5f }, { 0.0f, 0.0f, 100.9f }, { { 0.0f, 0.2f }, { 0.3f, 0.25f }, { 0.6f, 0.45f }, { 0.85f, 0.35f }, { 1.0f, 0.05f } }, 8);

	teamBand(b, around(0.0f, 0.0f, 6.3f, 8, t), 78.9f, 1.8f, 0.5f);
	bagRing(b, 10.6f, 8, t, 0.0f, 1);
	flagOfTheirs(b, { 0.0f, 0.0f, 92.9f });
}

// ---- Tents ----

// Plain cloth, lying in folds.
Tint woven(float r, float g, float b) { return { r, g, b, 0.95f, 0.0f, Cloth, r * 0.93f, g * 0.92f, b * 0.90f, 0.5f }; }

// A line through these points, closed, made round: n more between two of them.
Ring eased(const Ring &way, int n)
{
	Ring out;
	const size_t m = way.size();
	for (size_t i = 0; i < m; ++i)
	{
		const V3 a = way[(i + m - 1) % m], p = way[i], q = way[(i + 1) % m], c = way[(i + 2) % m];
		for (int k = 0; k < n; ++k)
		{
			const float t = static_cast<float>(k) / static_cast<float>(n), tt = t * t, ttt = tt * t;
			out.push_back((p * 2.0f + (q - a) * t + (a * 2.0f - p * 5.0f + q * 4.0f - c) * tt + (p * 3.0f - a - q * 3.0f + c) * ttt) * 0.5f);
		}
	}
	return out;
}
// The place on a cloth between two of its rings, and which way it faces there.
V3 onCloth(const std::vector<Ring> &cloth, size_t r, size_t i, float f, V3 &out)
{
	const size_t j = (i + 1) % cloth[r].size();
	const V3 a = cloth[r][i], c = cloth[r][j], d = cloth[r + 1][j], e = cloth[r + 1][i];
	out = unit(cross(d - a, e - c));
	const V3 low = (a + c) * 0.5f, high = (d + e) * 0.5f;
	return low + (high - low) * f;
}
// A patch sewn on a cloth, stitches round it.
void sewn(Builder &b, const std::vector<Ring> &cloth, size_t r, size_t i, float f, float w, float h, float turn, Tint paint)
{
	V3 out;
	const V3 at = onCloth(cloth, r, i, f, out), side = unit(cross(kUp, out)), up = cross(out, side);
	const float c = std::cos(turn), s = std::sin(turn);
	const V3 right = side * c + up * s, over = up * c - side * s;
	b.tint = { paint.r * 0.6f, paint.g * 0.6f, paint.b * 0.6f, 0.95f, 0.0f, Plaster };
	b.plaque(at - out * 0.1f, right, over, w + 0.45f, h + 0.45f, 0.24f);
	b.tint = paint;
	b.plaque(at + out * 0.14f, right, over, w, h, 0.05f);
}
// A hole burnt into it.
void burnt(Builder &b, const std::vector<Ring> &cloth, size_t r, size_t i, float f, float size)
{
	V3 out;
	const V3 at = onCloth(cloth, r, i, f, out), side = unit(cross(kUp, out)), up = cross(out, side);
	static const Line rim = { { 0.9f, -0.4f }, { 0.75f, 0.35f }, { 0.45f, 0.5f }, { 0.2f, 1.1f }, { -0.35f, 0.75f }, { -0.7f, 0.8f }, { -0.85f, 0.0f }, { -0.6f, -0.65f }, { 0.0f, -0.7f }, { 0.25f, -1.05f } };
	b.tint = { 0.14f, 0.07f, 0.045f, 0.95f, 0.0f, Marking, 0.30f, 0.20f, 0.13f };
	Ring hole;
	for (P2 p : rim)
		hole.push_back(at + out * 0.12f + side * (p.x * size) + up * (p.y * size));
	++b.shape;
	b.face(hole);
}
// A jar of clay by the door. r: at its belly.
void jar(Builder &b, float x, float y, float r)
{
	b.tint = { 0.42f, 0.235f, 0.14f, 0.8f, 0.0f, Plaster };
	b.turned({ x, y, 0.0f }, { x, y, r * 2.2f }, { { 0.0f, r * 0.6f }, { 0.4f, r }, { 0.75f, r * 0.6f }, { 0.9f, r * 0.52f }, { 1.0f, r * 0.75f }, { 1.0f, r * 0.5f }, { 0.93f, r * 0.4f } }, 9);
}
// A rope from a tent to its peg.
void guyed(Builder &b, V3 from, V3 to)
{
	const Firm firm(b);
	b.tint = { 0.50f, 0.42f, 0.27f, 0.95f, 0.0f, Plaster };
	tube(b, from, to, 0.13f);
	b.tint = kOldWood;
	const V3 lean = unit(V3{ to.x - from.x, to.y - from.y, 0.0f });
	b.rod(to - kUp * 0.3f - lean * 0.2f, to + kUp * 1.0f + lean * 0.5f, 0.2f, 5);
}

const Tint kRope = { 0.27f, 0.205f, 0.14f, 0.95f, 0.0f, Plaster };

// A round tent of felt under ropes, the wheel in its crown half covered.
void feltTent(Builder &b)
{
	begin(b);
	b.gives(6.0f, 7.0f, 9.0f);
	b.gives(-7.0f, -4.0f, 6.0f);
	const Tint felt = woven(0.66f, 0.585f, 0.485f), wall = woven(0.58f, 0.49f, 0.375f), band = woven(0.36f, 0.265f, 0.18f), red = { 0.36f, 0.12f, 0.08f, 0.8f, 0.0f, Plaster }, flap = woven(0.225f, 0.145f, 0.10f);
	auto round = [&](const Line &way, Tint skin, int n = 36) { // how far out, how high
		std::vector<Ring> all;
		for (P2 p : way)
			all.push_back(flat(around(0.0f, 0.0f, p.x, n), p.y));
		b.tint = skin;
		b.skin(all, false, false, 0.6f);
	};
	round({ { 16.0f, -0.1f }, { 16.0f, 1.0f }, { 15.8f, 1.1f } }, band);
	round({ { 15.7f, 0.9f }, { 15.9f, 3.0f }, { 15.8f, 5.2f }, { 16.0f, 7.6f } }, wall);
	round({ { 16.1f, 4.6f }, { 16.2f, 4.8f }, { 16.2f, 5.4f }, { 16.1f, 5.6f } }, kRope);
	round({ { 16.1f, 7.0f }, { 16.55f, 7.2f }, { 16.3f, 7.9f }, { 13.8f, 10.2f }, { 11.0f, 11.9f }, { 8.0f, 13.4f }, { 5.6f, 14.3f } }, felt);
	// Straps down the wall, ropes crossed over the roof, loops where they are tied.
	for (int i = 0; i < 12; ++i)
	{
		const float a = 15.0f + 30.0f * static_cast<float>(i);
		b.tint = band;
		strut(b, onRing(0.0f, 0.0f, 0.2f, 16.1f, a), onRing(0.0f, 0.0f, 7.4f, 16.25f, a), 0.7f, 0.3f);
		b.tint = kRope;
		for (float s : { -1.0f, 1.0f })
		{
			const V3 way[4] = { onRing(0.0f, 0.0f, 7.7f, 16.5f, a), onRing(0.0f, 0.0f, 10.35f, 13.85f, a + s * 11.0f), onRing(0.0f, 0.0f, 12.0f, 11.05f, a + s * 21.0f), onRing(0.0f, 0.0f, 13.5f, 8.05f, a + s * 30.0f) };
			for (int k = 0; k < 3; ++k)
				strut(b, way[k], way[k + 1], 0.38f, 0.3f);
		}
	}
	for (int i = 0; i < 4; ++i)
	{
		const float a = 45.0f + 90.0f * static_cast<float>(i);
		const V3 out = unit(onRing(0.0f, 0.0f, 0.0f, 0.56f, a) + kUp * 0.83f), at = onRing(0.0f, 0.0f, 11.05f, 12.4f, a), side = unit(cross(kUp, out));
		b.tint = kRope;
		b.plaque(at - out * 0.1f, side, cross(out, side), 2.6f, 2.6f, 0.3f);
		b.tint = felt;
		b.plaque(at + out * 0.2f, side, cross(out, side), 1.9f, 1.9f, 0.05f);
	}
	// The crown: a red wheel over the dark, a flap of felt drawn over its other half.
	round({ { 6.0f, 14.0f }, { 6.0f, 14.7f }, { 5.1f, 14.9f }, { 5.1f, 14.0f } }, red, 20);
	b.tint = kBore;
	++b.shape;
	b.face(flat(around(0.0f, 0.0f, 5.3f, 20), 14.35f));
	shining(b, { 1.0f, 0.60f, 0.25f }, [&] { b.face(flat(around(0.0f, 0.0f, 5.0f, 20), 14.4f)); });
	b.tint = red;
	for (int i = 0; i < 4; ++i)
	{
		const float a = 45.0f * static_cast<float>(i);
		strut(b, onRing(0.0f, 0.0f, 14.8f, 5.4f, a), onRing(0.0f, 0.0f, 15.5f, 0.0f, a), 0.4f, 0.35f);
		strut(b, onRing(0.0f, 0.0f, 14.8f, 5.4f, a + 180.0f), onRing(0.0f, 0.0f, 15.5f, 0.0f, a), 0.4f, 0.35f);
	}
	std::vector<Ring> cover; // folds of it, its tails tied down before and behind
	for (int k = 0; k <= 8; ++k)
	{
		const float x = -10.4f + 2.6f * static_cast<float>(k), f = std::max(1.0f - (x * x) / 112.0f, 0.02f), w = 6.6f * std::sqrt(f), z = 14.4f - 0.53f * std::max(std::fabs(x) - 5.0f, 0.0f);
		Ring r;
		for (int i = 0; i < 6; ++i)
		{
			const float t = static_cast<float>(i) / 5.0f, bulge = std::sin(3.1415927f * t);
			r.push_back({ x, -0.4f + w * t, z + bulge * (1.6f * f + 0.3f) + (i & 1 ? 0.35f * f : 0.0f) + 0.7f * f });
		}
		r.push_back({ x, w * 0.5f, z - 0.8f });
		cover.push_back(r);
	}
	b.tint = flap;
	b.skin(cover, true, true, 0.9f);
	b.tint = red;
	for (int k = 0; k < 8; ++k)
		bar(b, cover[static_cast<size_t>(k)][5], cover[static_cast<size_t>(k) + 1u][5], 0.2f);
	// The door with its yellow lintel, a rug hung out beside it.
	const WallSide s = { { -8.0f, -16.0f, 0.0f }, kFore, 16.0f };
	b.tint = kCrateWood;
	b.plaque(s.at(8.0f, 3.5f, -0.4f), s.right, kUp, 6.6f, 7.4f, 0.8f);
	b.tint = kBore;
	b.plaque(s.at(8.0f, 3.3f, 0.4f), s.right, kUp, 5.2f, 6.4f, 0.03f);
	lit(b, s.at(8.0f, 3.3f, 0.45f), s.right, kUp, 4.6f, 5.8f);
	b.tint = { 0.62f, 0.43f, 0.10f, 0.8f, 0.0f, Wood };
	b.plaque(s.at(8.0f, 6.9f, 0.3f), s.right, kUp, 7.6f, 1.0f, 0.6f, 0.1f);
	b.tint = flap; // its curtain, drawn aside
	b.plaque(s.at(6.2f, 3.3f, 0.45f), s.right, kUp, { { -0.9f, -3.2f }, { 0.2f, -3.2f }, { 0.5f, -0.4f }, { 1.5f, 3.2f }, { -0.9f, 3.2f } }, 0.25f);
	const V3 out = unit(onRing(0.0f, 0.0f, 0.0f, 1.0f, 240.0f)), side = unit(cross(kUp, out)), at = onRing(0.0f, 0.0f, 4.0f, 16.3f, 240.0f);
	b.tint = { 0.29f, 0.075f, 0.065f, 0.95f, 0.0f, Plaster };
	b.plaque(at, side, kUp, 4.4f, 5.4f, 0.25f);
	b.tint = { 0.12f, 0.075f, 0.085f, 0.95f, 0.0f, Plaster };
	for (float z : { -1.7f, 0.0f, 1.7f })
		b.plaque(at + out * 0.25f + kUp * z, side, kUp, { { -2.0f, -0.35f }, { 0.0f, -0.75f }, { 2.0f, -0.35f }, { 2.0f, 0.15f }, { 0.0f, -0.25f }, { -2.0f, 0.15f } }, 0.05f);
	b.tint = kCrateWood;
	crate(b, { 7.6f, -17.4f, 0.0f }, 2.6f, 2.2f, 2.0f, 0.4f, kCrateWood);

	teamBand(b, around(0.0f, 0.0f, 16.2f, 18), 5.8f, 1.5f, 0.35f);
	sandbags(b, { -7.4f, -18.6f, 0.0f }, { 7.6f, -18.6f, 0.0f });
	const Ring wire = flat(around(0.0f, 0.0f, 18.6f, 8), 0.1f);
	coils(b, { wire[7], wire[0], wire[1], wire[2], wire[3], wire[4], wire[5] }, 3.0f);
	flagOfTheirs(b, { 0.0f, 0.0f, 3.3f });
}

// A brown tent with six sides, its canopy hanging in bows between the poles; washing under the eaves.
void patchedTent(Builder &b)
{
	begin(b);
	b.gives(7.0f, 7.0f, 9.0f);
	b.gives(-10.0f, -5.0f, 6.0f);
	const Tint canopy = woven(0.37f, 0.285f, 0.215f), skirt = woven(0.27f, 0.20f, 0.15f), seam = { 0.44f, 0.355f, 0.275f, 0.95f, 0.0f, Plaster };
	const int per = 8, n = 48;
	auto ring = [&](float k, float z, float bow) { // k: how much of the ground plan; bow: how far it hangs between the corners
		Ring r;
		for (int i = 0; i < n; ++i)
		{
			const int side = i / per;
			const float t = static_cast<float>(i % per) / static_cast<float>(per), a0 = 60.0f * static_cast<float>(side), a1 = a0 + 60.0f;
			const V3 p = onRing(0.0f, 0.0f, 0.0f, 19.2f, a0), q = onRing(0.0f, 0.0f, 0.0f, 19.2f, a1);
			const V3 at = p + (q - p) * t;
			r.push_back({ at.x * k, at.y * k * 0.955f, z - bow * 4.0f * t * (1.0f - t) });
		}
		return r;
	};
	const std::vector<Ring> walls_ = { ring(1.0f, 0.0f, 0.0f), ring(0.93f, 3.0f, -0.2f), ring(0.86f, 6.0f, -0.1f), ring(0.80f, 9.0f, 1.0f) };
	b.tint = skirt;
	b.skin(walls_, false, false, 0.9f);
	const std::vector<Ring> roof = { ring(0.78f, 8.1f, 1.4f), ring(0.845f, 8.0f, 1.4f), ring(0.83f, 9.1f, 1.4f), ring(0.60f, 11.0f, 0.9f), ring(0.36f, 13.0f, 0.6f), ring(0.15f, 15.0f, 0.2f), ring(0.02f, 16.3f, 0.0f) };
	b.tint = canopy;
	b.skin(roof, false, true, 0.9f);
	b.tint = seam;
	for (int i = 0; i < 6; ++i) // seams over the poles, the poles' heads, folds of the skirt
	{
		const size_t c = static_cast<size_t>(i * per);
		for (size_t r = 2; r + 2 < roof.size(); ++r)
			strut(b, roof[r][c] + kUp * 0.12f, roof[r + 1][c] + kUp * 0.12f, 0.4f, 0.22f);
		strut(b, walls_[0][c], walls_[2][c] + kUp * 1.6f, 0.7f, 0.5f);
	}
	for (size_t i = 0; i < static_cast<size_t>(n); i += 2)
		tube(b, roof[1][i], roof[1][(i + 2) % static_cast<size_t>(n)], 0.24f);
	b.tint = kOldWood;
	b.turned({ 0.0f, 0.0f, 16.0f }, { 0.0f, 0.0f, 16.9f }, { { 0.0f, 0.6f }, { 0.6f, 0.45f }, { 1.0f, 0.1f } }, 6);
	// Patches of whatever there was, over the two sides at the front.
	const Tint cloths[5] = { woven(0.45f, 0.25f, 0.145f), woven(0.37f, 0.335f, 0.335f), woven(0.46f, 0.31f, 0.20f), woven(0.42f, 0.38f, 0.40f), woven(0.33f, 0.23f, 0.17f) };
	int next = 0;
	for (size_t side : { size_t(40), size_t(0) })
		for (size_t r = 0; r < 2; ++r)
			for (size_t k = 1; k < 8; k += 3)
			{
				sewn(b, walls_, r, side + k, 0.5f, 5.4f - 0.4f * static_cast<float>(r), 2.7f, 0.10f * static_cast<float>((next % 3) - 1), cloths[static_cast<size_t>(next * 3 % 5)]);
				++next;
			}
	for (size_t i : { size_t(41), size_t(46), size_t(1), size_t(5) })
		sewn(b, roof, 2, i, 0.45f, 5.0f, 2.8f, i > 40 ? 0.1f : -0.08f, cloths[i % 4]);
	sewn(b, roof, 3, 20, 0.5f, 2.6f, 2.2f, 0.2f, cloths[4]);
	sewn(b, roof, 3, 35, 0.5f, 3.0f, 2.0f, -0.15f, cloths[0]);
	burnt(b, walls_, 1, 14, 0.7f, 0.9f);
	burnt(b, walls_, 1, 6, 0.4f, 0.7f);
	burnt(b, walls_, 1, 20, 0.8f, 0.7f);
	// The way in.
	V3 out;
	const V3 mid = onCloth(walls_, 1, 35, 1.0f, out), right = unit(cross(kUp, out)), up = cross(out, right), foot = mid - up * (mid.z / up.z) + out * 0.2f;
	b.tint = kBore;
	b.plaque(foot, right, up, { { -3.2f, 0.0f }, { 3.4f, 0.0f }, { 2.2f, 4.4f }, { 0.6f, 7.4f }, { -0.8f, 7.2f }, { -2.4f, 4.0f } }, 0.03f);
	shining(b, { 0.95f, 0.55f, 0.22f }, [&] { b.plaque(foot + out * 0.04f, right, up, { { -2.8f, 0.2f }, { 3.0f, 0.2f }, { 1.9f, 4.2f }, { 0.5f, 6.8f }, { -0.6f, 6.6f }, { -2.0f, 3.8f } }, 0.02f); });
	b.tint = canopy; // the cloth of it thrown back to both sides
	for (float e : { -1.0f, 1.0f })
	{
		Line fold = { { e * 2.6f, 0.0f }, { e * 5.4f, 0.0f }, { e * 4.6f, 3.0f }, { e * 0.5f, 7.8f }, { e * 1.9f, 4.0f } };
		if (e < 0.0f)
			std::reverse(fold.begin(), fold.end());
		b.plaque(foot, right, up, fold, 0.5f, 0.15f);
	}
	// Washing under the eaves.
	washing(b, { 8.6f, 15.4f, 7.4f }, { -7.6f, 15.4f, 7.2f }, 6);
	washing(b, { -10.6f, 12.4f, 7.2f }, { -15.6f, 3.4f, 7.2f }, 4);
	washing(b, { -15.6f, -3.6f, 7.2f }, { -10.8f, -12.0f, 7.2f }, 3);
	crate(b, { 8.4f, -17.0f, 0.0f }, 2.6f, 2.4f, 2.2f, 0.3f, kCrateWood);
	jar(b, 11.2f, -16.4f, 1.15f);

	{
		const ByMen men(b);
		std::vector<Ring> strip = { ring(0.855f, 6.7f, 1.4f), ring(0.875f, 6.7f, 1.4f), ring(0.872f, 8.2f, 1.4f), ring(0.85f, 8.3f, 1.4f) };
		b.tint = kTeam;
		b.skin(strip, false, false, 0.6f);
	}
	sandbags(b, { -10.0f, -18.0f, 0.0f }, { -3.4f, -18.0f, 0.0f });
	sandbags(b, { 3.4f, -18.0f, 0.0f }, { 10.0f, -18.0f, 0.0f });
	coils(b, { { 11.4f, -17.0f, 0.1f }, { 20.8f, -0.4f, 0.1f }, { 11.4f, 17.0f, 0.1f }, { -11.4f, 17.0f, 0.1f }, { -20.8f, -0.4f, 0.1f }, { -11.4f, -17.0f, 0.1f } }, 3.0f);
	flagOfTheirs(b, { 0.0f, 0.0f, 2.5f });
}

// A square tent of grey-green canvas, drawn up to one pole, open on its right.
void peakTent(Builder &b)
{
	begin(b);
	b.gives(5.0f, 5.0f, 7.0f);
	const Tint canvas = woven(0.42f, 0.455f, 0.375f), side = woven(0.41f, 0.34f, 0.155f), rib = { 0.30f, 0.19f, 0.075f, 0.95f, 0.0f, Plaster }, seam = { 0.47f, 0.50f, 0.42f, 0.95f, 0.0f, Plaster };
	const int per = 10, n = 40;
	auto ring = [&](float half, float z, float drop, float in) { // drop, in: how far it hangs and is drawn in between the corners
		Ring r;
		for (int i = 0; i < n; ++i)
		{
			const float t = static_cast<float>(i % per) / static_cast<float>(per), mid = 4.0f * t * (1.0f - t), a = -45.0f + 90.0f * static_cast<float>(i / per);
			const V3 p = onRing(0.0f, 0.0f, 0.0f, half * 1.41421f, a), q = onRing(0.0f, 0.0f, 0.0f, half * 1.41421f, a + 90.0f), at = p + (q - p) * t;
			r.push_back({ at.x * (1.0f - in * mid), at.y * (1.0f - in * mid), z - drop * mid });
		}
		return r;
	};
	const std::vector<Ring> walls_ = { ring(13.7f, 0.0f, 0.0f, 0.02f), ring(13.4f, 2.0f, 0.5f, 0.05f), ring(13.4f, 5.4f, 2.0f, 0.07f) };
	b.tint = side;
	b.skin(walls_, false, false, 0.7f);
	const std::vector<Ring> roof = { ring(13.2f, 4.8f, 2.0f, 0.05f), ring(13.9f, 4.9f, 2.1f, 0.05f), ring(13.8f, 5.7f, 2.1f, 0.05f), ring(10.4f, 6.4f, 1.3f, 0.10f), ring(7.4f, 7.9f, 0.7f, 0.11f), ring(4.6f, 10.2f, 0.3f, 0.10f), ring(2.2f, 12.7f, 0.1f, 0.06f), ring(0.7f, 13.8f, 0.0f, 0.0f) };
	b.tint = canvas;
	b.skin(roof, false, true, 0.8f);
	b.tint = seam;
	for (int i = 0; i < 4; ++i)
	{
		const size_t c = static_cast<size_t>(i * per);
		for (size_t r = 2; r + 1 < roof.size(); ++r)
			strut(b, roof[r][c] + kUp * 0.1f, roof[r + 1][c] + kUp * 0.1f, 0.36f, 0.22f);
	}
	for (size_t i = 0; i < static_cast<size_t>(n); i += 2)
		tube(b, roof[1][i], roof[1][(i + 2) % static_cast<size_t>(n)], 0.2f);
	b.tint = rib;
	for (size_t i = 0; i < static_cast<size_t>(n); i += 3) // folds and laths of the walls
		if (i < 32 || i > 36)
			strut(b, walls_[0][i], walls_[2][i], i % 10 == 0 ? 0.7f : 0.35f, 0.4f);
	b.tint = { 0.50f, 0.47f, 0.44f, 0.9f, 0.0f, Cloth };
	b.turned({ 0.0f, 0.0f, 13.1f }, { 0.0f, 0.0f, 14.1f }, { { 0.0f, 1.7f }, { 0.6f, 1.2f }, { 1.0f, 0.3f } }, 8);
	burnt(b, roof, 4, 5, 0.4f, 1.3f);
	burnt(b, walls_, 1, 3, 0.3f, 0.9f);
	burnt(b, walls_, 1, 13, 0.3f, 0.8f);
	sewn(b, roof, 3, 14, 0.5f, 3.4f, 2.6f, 0.2f, { 0.36f, 0.35f, 0.24f, 0.95f, 0.0f, Plaster });
	sewn(b, roof, 4, 24, 0.4f, 2.8f, 2.4f, -0.2f, { 0.47f, 0.42f, 0.29f, 0.95f, 0.0f, Plaster });
	// Its open side: the dark, folds of canvas hanging from high up to both hands.
	const Tint dark = woven(0.27f, 0.285f, 0.235f);
	auto open = [&](V3 foot, V3 up, const Line &dark_, const Line &light, float high, float spread0, float spread1) {
		const V3 right = kFore, out = cross(right, up);
		b.tint = kBore;
		b.plaque(foot, right, up, dark_, 0.04f);
		shining(b, { 0.95f, 0.62f, 0.28f }, [&] { b.plaque(foot + out * 0.05f, right, up, light, 0.02f); });
		for (float e : { -1.0f, 1.0f })
			for (int k = 0; k < 4; ++k)
			{
				const float f0 = static_cast<float>(k) * 0.24f, f1 = f0 + 0.32f, low = 3.4f;
				auto x = [&](float f, float spread) { return e * (low * spread + f * 5.2f * spread); };
				Line fold = { { x(f0, spread0), 0.0f }, { x(f1, spread0), 0.0f }, { x(f1, spread1), high }, { x(f0, spread1), high } };
				if (e < 0.0f)
					std::reverse(fold.begin(), fold.end());
				b.tint = k & 1 ? canvas : dark;
				b.plaque(foot, right, up, fold, 0.7f - 0.13f * static_cast<float>(k), 0.18f);
			}
	};
	open({ 0.0f, -13.9f, 0.0f }, kUp, { { -4.0f, 0.0f }, { 4.0f, 0.0f }, { 3.4f, 4.6f }, { -3.4f, 4.6f } }, { { -3.4f, 0.2f }, { 3.4f, 0.2f }, { 3.0f, 4.4f }, { -3.0f, 4.4f } }, 4.7f, 1.05f, 0.92f);
	open({ 0.0f, -14.2f, 4.5f }, unit(V3{ 0.0f, 10.4f, 6.6f }), { { -3.4f, 0.0f }, { 3.4f, 0.0f }, { 0.6f, 11.0f }, { -0.6f, 11.0f } }, { { -2.9f, 0.1f }, { 2.9f, 0.1f }, { 0.5f, 10.4f }, { -0.5f, 10.4f } }, 11.8f, 0.92f, 0.12f);
	guyed(b, { 13.7f, 13.7f, 5.5f }, { 18.6f, 17.4f, 0.0f });
	guyed(b, { -13.7f, 13.7f, 5.5f }, { -18.6f, 17.4f, 0.0f });
	guyed(b, { 13.7f, -13.7f, 5.5f }, { 18.6f, -16.4f, 0.0f });
	guyed(b, { -13.7f, -13.7f, 5.5f }, { -18.6f, -16.4f, 0.0f });
	crate(b, { 8.6f, -15.4f, 0.0f }, 2.8f, 2.2f, 2.0f, 0.2f, kCrateGreen);
	crate(b, { 8.4f, -15.4f, 2.0f }, 2.2f, 1.8f, 1.6f, -0.2f, kCrateWood);

	{
		const ByMen men(b);
		std::vector<Ring> strip = { ring(13.9f, 4.4f, 2.0f, 0.05f), ring(14.2f, 4.4f, 2.0f, 0.05f), ring(14.1f, 5.8f, 2.0f, 0.05f), ring(13.8f, 5.9f, 2.0f, 0.05f) };
		b.tint = kTeam;
		b.skin(strip, false, false, 0.6f);
	}
	sandbags(b, { -10.0f, -16.2f, 0.0f }, { -3.6f, -16.2f, 0.0f });
	sandbags(b, { 3.4f, -17.4f, 0.0f }, { 10.0f, -17.4f, 0.0f });
	coils(b, { { 15.6f, -11.0f, 0.1f }, { 15.6f, 15.4f, 0.1f }, { -15.6f, 15.4f, 0.1f }, { -15.6f, -11.0f, 0.1f } }, 3.0f);
	flagOfTheirs(b, { 0.0f, 0.0f, -0.9f });
}

// A long pale tent on two rows of poles, its skirts pegged out in points.
void longTent(Builder &b)
{
	begin(b);
	b.gives(28.0f, 4.0f, 12.0f);
	b.gives(-14.0f, -3.0f, 12.0f);
	const Tint canvas = woven(0.655f, 0.60f, 0.50f), skirt = woven(0.43f, 0.40f, 0.34f), seam = { 0.49f, 0.41f, 0.29f, 0.95f, 0.0f, Plaster };
	// The hem on the ground, the poles' heads, the ridge: one point each for one of the others.
	const Ring hem = { { 49.0f, 18.0f, 0.0f }, { 38.0f, 13.0f, 0.0f }, { 29.0f, 15.0f, 0.0f }, { 22.0f, 25.0f, 0.0f }, { 14.0f, 14.6f, 0.0f }, { 3.0f, 15.6f, 0.0f }, { -5.0f, 14.6f, 0.0f }, { -14.0f, 25.2f, 0.0f }, { -22.0f, 16.0f, 0.0f }, { -36.0f, 19.0f, 0.0f }, { -34.0f, 8.0f, 0.0f }, { -41.6f, 0.0f, 0.0f }, { -34.6f, -9.0f, 0.0f }, { -36.0f, -19.0f, 0.0f }, { -22.0f, -17.0f, 0.0f }, { -10.0f, -18.6f, 0.0f }, { 2.0f, -14.6f, 0.0f }, { 14.0f, -18.0f, 0.0f }, { 27.0f, -17.4f, 0.0f }, { 38.0f, -18.6f, 0.0f }, { 50.0f, -24.0f, 0.0f }, { 45.6f, -8.0f, 0.0f }, { 45.6f, 6.0f, 0.0f } };
	const Ring heads = { { 40.6f, 9.4f, 10.4f }, { 34.0f, 10.0f, 9.0f }, { 28.0f, 10.4f, 9.6f }, { 21.0f, 11.6f, 9.8f }, { 13.0f, 10.0f, 8.6f }, { 3.0f, 8.4f, 7.8f }, { -5.0f, 9.8f, 8.6f }, { -13.0f, 11.6f, 9.8f }, { -20.0f, 10.2f, 9.2f }, { -29.0f, 9.0f, 9.6f }, { -31.0f, 4.0f, 9.0f }, { -32.4f, 0.0f, 9.6f }, { -31.0f, -4.6f, 9.0f }, { -29.0f, -10.4f, 9.4f }, { -20.0f, -12.4f, 9.4f }, { -9.0f, -12.6f, 9.4f }, { 2.0f, -10.4f, 7.9f }, { 14.0f, -12.2f, 9.2f }, { 25.0f, -12.8f, 9.6f }, { 35.0f, -13.0f, 9.4f }, { 41.4f, -13.0f, 10.6f }, { 41.6f, -5.0f, 9.6f }, { 41.4f, 3.0f, 9.6f } };
	const Ring crest = { { 37.0f, 0.5f, 11.8f }, { 33.0f, 0.6f, 12.8f }, { 27.6f, 0.6f, 13.7f }, { 20.0f, 0.6f, 13.5f }, { 12.0f, 0.5f, 12.0f }, { 3.4f, 0.4f, 9.6f }, { -4.6f, 0.5f, 12.0f }, { -11.0f, 0.6f, 13.5f }, { -18.0f, 0.6f, 13.4f }, { -23.0f, 0.5f, 12.3f }, { -25.4f, 0.2f, 11.6f }, { -26.0f, -1.0f, 11.4f }, { -25.4f, -2.2f, 11.6f }, { -23.0f, -2.5f, 12.3f }, { -18.0f, -2.6f, 13.4f }, { -8.0f, -2.6f, 13.2f }, { 3.4f, -2.4f, 9.6f }, { 13.0f, -2.6f, 12.3f }, { 24.0f, -2.6f, 13.8f }, { 32.0f, -2.6f, 13.0f }, { 37.0f, -2.5f, 11.8f }, { 38.0f, -1.6f, 11.5f }, { 38.0f, -0.4f, 11.5f } };
	const int fine = 3;
	auto between = [](const Ring &a, const Ring &c, float t, float sag) { Ring r; for (size_t i = 0; i < a.size(); ++i) r.push_back(a[i] + (c[i] - a[i]) * t - kUp * sag); return r; };
	const Ring h0 = eased(hem, fine), h1 = eased(heads, fine), h2 = eased(crest, fine);
	Ring h = h0;
	for (V3 &p : h)
		p.z = 0.0f;
	const std::vector<Ring> sides = { h, between(h, h1, 0.35f, 0.9f), between(h, h1, 0.7f, 0.7f), h1 }, top = { between(h, h1, 0.96f, 0.0f), h1, between(h1, h2, 0.35f, 0.5f), between(h1, h2, 0.7f, 0.35f), h2 };
	b.tint = skirt;
	b.skin(sides, false, false, 1.0f);
	b.tint = canvas;
	b.skin(top, false, true, 1.0f);
	b.tint = seam;
	const size_t all = h1.size();
	for (size_t i = 0; i < all; ++i) // a rope in the hem of the roof
		if (i % 2 == 0)
			tube(b, h1[i] + kUp * 0.1f, h1[(i + 2) % all] + kUp * 0.1f, 0.2f);
	for (size_t i = 0; i < all; i += 6) // seams from the poles to the ridge
		for (size_t r = 1; r + 1 < top.size(); ++r)
			strut(b, top[r][i] + kUp * 0.08f, top[r + 1][i] + kUp * 0.08f, 0.3f, 0.2f);
	b.tint = kOldWood; // the poles' heads
	for (size_t i = 0; i < heads.size(); ++i)
		if (heads[i].z > 9.5f)
			b.turned(heads[i] - kUp * 0.3f, heads[i] + kUp * 0.9f, { { 0.0f, 0.5f }, { 0.6f, 0.4f }, { 1.0f, 0.1f } }, 6);
	const Tint cloths[4] = { woven(0.46f, 0.31f, 0.175f), woven(0.31f, 0.275f, 0.17f), woven(0.43f, 0.31f, 0.265f), woven(0.50f, 0.37f, 0.23f) };
	struct Sewn { size_t ring, at; float f, w, h, turn; size_t cloth; };
	for (const Sewn &p : { Sewn{ 2, 5, 0.4f, 6.4f, 3.0f, 0.4f, 0 }, { 1, 10, 0.5f, 3.4f, 5.0f, 0.1f, 3 }, { 2, 13, 0.4f, 5.6f, 2.6f, -0.2f, 2 }, { 1, 19, 0.5f, 6.2f, 2.8f, 0.3f, 0 }, { 2, 24, 0.5f, 6.0f, 3.6f, 0.15f, 1 }, { 1, 24, 0.6f, 5.6f, 3.0f, 0.1f, 0 }, { 2, 42, 0.5f, 5.4f, 3.0f, 0.2f, 1 }, { 1, 43, 0.6f, 4.8f, 2.8f, -0.1f, 0 }, { 1, 54, 0.5f, 5.0f, 2.8f, 0.1f, 2 }, { 2, 57, 0.5f, 4.6f, 3.0f, 0.5f, 3 }, { 2, 51, 0.5f, 5.8f, 2.4f, 0.0f, 0 } })
		sewn(b, top, p.ring, p.at, p.f, p.w, p.h, p.turn, cloths[p.cloth]);
	for (size_t i : { size_t(3), size_t(12), size_t(18), size_t(25), size_t(38), size_t(55), size_t(64), size_t(67) })
		burnt(b, sides, 1, i, 0.6f, 1.2f);
	// Two rugs hung over the poles on its right, a way in between them.
	auto rug = [&](size_t i) {
		V3 out;
		const V3 at = onCloth(sides, 1, i, 0.75f, out), right = unit(cross(kUp, out)), up = cross(out, right);
		b.tint = { 0.075f, 0.105f, 0.105f, 0.95f, 0.0f, Plaster };
		b.plaque(at + out * 0.1f, right, up, 4.8f, 7.4f, 0.4f);
		const Tint dyes[3] = { { 0.35f, 0.42f, 0.36f, 0.95f, 0.0f, Plaster }, { 0.35f, 0.075f, 0.055f, 0.95f, 0.0f, Plaster }, { 0.12f, 0.235f, 0.235f, 0.95f, 0.0f, Plaster } };
		for (int k = 0; k < 4; ++k)
		{
			const float z = -2.6f + 1.6f * static_cast<float>(k);
			b.tint = dyes[k % 3];
			b.plaque(at + out * 0.5f, right, up, { { -2.0f, z + 0.7f }, { 0.0f, z - 0.5f }, { 2.0f, z + 0.7f }, { 2.0f, z + 1.35f }, { 0.0f, z + 0.25f }, { -2.0f, z + 1.35f } }, 0.05f);
		}
	};
	rug(46);
	rug(51);
	{
		V3 out;
		const V3 at = onCloth(sides, 0, 48, 0.0f, out), right = unit(cross(kUp, out)), up = cross(out, right);
		b.tint = kBore;
		b.plaque(at + out * 0.9f, right, up, { { -2.6f, 0.0f }, { 2.6f, 0.0f }, { 1.8f, 3.4f }, { 0.4f, 6.6f }, { -0.6f, 6.4f }, { -1.8f, 3.4f } }, 0.04f);
		shining(b, { 0.95f, 0.62f, 0.28f }, [&] { b.plaque(at + out * 0.96f, right, up, { { -2.2f, 0.2f }, { 2.2f, 0.2f }, { 1.5f, 3.3f }, { 0.3f, 6.0f }, { -0.4f, 5.8f }, { -1.5f, 3.3f } }, 0.02f); });
	}
	for (float x : { 41.4f, 25.0f, -9.0f, -29.0f })
	{
		const float y = x > 40.0f || x < -28.0f ? -12.0f : -12.8f;
		guyed(b, { x, y, 9.8f }, { x + 4.0f, -25.6f, 0.0f });
		guyed(b, { x, y, 9.8f }, { x - 3.6f, -25.0f, 0.0f });
	}
	for (float x : { 40.6f, 21.0f, -13.0f, -29.0f })
		guyed(b, { x, x < -28.0f ? 9.0f : x > 40.0f ? 9.4f : 11.6f, 9.8f }, { x - 3.0f, 24.6f, 0.0f });

	{
		const ByMen men(b);
		std::vector<Ring> strip = { between(h, h1, 0.72f, 0.5f), between(h, h1, 0.70f, 0.4f), between(h, h1, 0.88f, -0.1f), between(h, h1, 0.92f, 0.1f) };
		for (V3 &p : strip[1])
			p = p + unit(V3{ p.x * 0.3f, p.y, 0.0f }) * 0.5f;
		for (V3 &p : strip[2])
			p = p + unit(V3{ p.x * 0.3f, p.y, 0.0f }) * 0.5f;
		b.tint = kTeam;
		b.skin(strip, false, false, 0.8f);
	}
	sandbags(b, { -13.0f, -21.0f, 0.0f }, { -4.0f, -19.6f, 0.0f });
	sandbags(b, { 7.0f, -18.4f, 0.0f }, { 18.0f, -20.6f, 0.0f });
	coils(b, { { 18.0f, 6.4f, 11.2f }, { 2.0f, 5.4f, 8.6f } }, 3.0f);
	coils(b, { { 27.6f, -9.0f, 11.6f }, { 27.6f, 2.0f, 13.6f } }, 3.0f);
	coils(b, { { -23.0f, -8.0f, 10.8f }, { -23.0f, 6.0f, 11.6f } }, 3.0f);
	flagOfTheirs(b, { 0.0f, 0.0f, -1.2f });
}

// ---- Huts under thatch ----

const Tint kThatch = { 0.60f, 0.44f, 0.23f, 0.95f, 0.0f, Plaster }, kThatchDark = { 0.29f, 0.185f, 0.08f, 0.95f, 0.0f, Plaster }, kCane = { 0.31f, 0.155f, 0.085f, 0.8f, 0.0f, Wood }, kMat = { 0.565f, 0.49f, 0.305f, 0.95f, 0.0f, Boards }, kHutPost = { 0.24f, 0.225f, 0.20f, 0.95f, 0.0f, Wood };
// A roof of thatch round a ridge along y. half: of the ridge; along: how far it reaches past its ends for what it does to the sides; square: 2 is round, more has corners; way: from the eaves up, how far out and how high.
struct Thatch { float half, along, square; Line way; int courses, ends, sides; Tint straw, shade; };
void thatched(Builder &b, const Thatch &t)
{
	struct Dir { float x, y, s; };
	std::vector<Dir> dirs; // the two edges of every bundle, all the way round
	auto bent = [&](float v) { return std::copysign(std::pow(std::fabs(v), 2.0f / t.square), v); };
	for (float s : { 1.0f, -1.0f })
	{
		for (int i = 0; i < t.ends; ++i)
		{
			const float a = 3.1415927f * static_cast<float>(i) / static_cast<float>(t.ends) + (s > 0.0f ? 0.0f : 3.1415927f);
			dirs.push_back({ bent(std::cos(a)), bent(std::sin(a)), s });
		}
		for (int i = 0; i < t.sides; ++i)
			dirs.push_back({ -s, 0.0f, s * (1.0f - 2.0f * static_cast<float>(i) / static_cast<float>(t.sides)) });
	}
	const size_t n = dirs.size();
	auto place = [&](float f) { // on the way up, 0..1
		const float k = std::min(f, 1.0f) * static_cast<float>(t.way.size() - 1);
		const size_t i = std::min(static_cast<size_t>(k), t.way.size() - 2u);
		const float part = k - static_cast<float>(i);
		return P2{ t.way[i].x + (t.way[i + 1].x - t.way[i].x) * part, t.way[i].y + (t.way[i + 1].y - t.way[i].y) * part };
	};
	auto at = [&](size_t i, float f, float out, float down) { // out: off the roof; down: past its place
		const P2 p = place(f), q = place(std::min(f, 0.98f) + 0.02f), o = place(std::min(f, 0.98f));
		const float dx = o.x - q.x, dz = o.y - q.y, l = std::max(std::sqrt(dx * dx + dz * dz), 1e-4f);
		const float d = std::max(p.x + dx / l * down - dz / l * out, 0.03f), z = p.y + dz / l * down + dx / l * out;
		const Dir &w = dirs[i % n];
		return V3{ d * w.x, t.half * w.s + d * t.along * w.y, z };
	};
	auto part = [](float x) { return x - std::floor(x); };
	for (int k = 0; k < t.courses; ++k)
	{
		const float f0 = static_cast<float>(k) / static_cast<float>(t.courses), f1 = static_cast<float>(k + 1) / static_cast<float>(t.courses), thick = k ? 0.35f : 0.6f;
		auto lot = [&](size_t i) { return part(0.618034f * static_cast<float>(i * 3 + static_cast<size_t>(k) * 7) + 0.37f * static_cast<float>((i * i) % 11)); };
		Ring under, edge;
		for (size_t i = 0; i < n; ++i)
		{
			under.push_back(at(i, f0 + 0.06f, -0.35f, 0.0f));
			edge.push_back(at(i, f0, thick - 0.1f, 0.35f));
		}
		b.tint = t.shade;
		b.skin({ under, edge }, false, false, 0.4f);
		for (int tone = 0; tone < 4; ++tone) // bundle by bundle in four tones
		{
			const float light = 0.70f + 0.13f * static_cast<float>(tone);
			b.tint = { t.straw.r * light, t.straw.g * light, t.straw.b * light, 0.95f, 0.0f, Plaster };
			const int chart = b.chart++;
			const float wide = 0.9f, tall = 5.0f, all = wide * static_cast<float>(n) * 0.25f;
			int nth = 0;
			++b.shape;
			for (size_t i = 0; i < n; ++i)
				if (static_cast<int>(lot(i) * 3.999f) == tone)
				{
					const float down = 0.2f + 1.5f * lot(i + 5), up = std::min(f1 + 0.05f, 1.0f), slant = 0.8f * (lot(i + 9) - 0.5f);
					const Ring strip = { at(i, f0, thick, down - slant), at(i + 1, f0, thick, down + slant), at(i + 1, up, 0.05f, 0.0f), at(i, up, 0.05f, 0.0f) };
					const V3 own = unit(cross(strip[1] - strip[0], strip[3] - strip[0]));
					const std::vector<V3> round = { own, own, own, own };
					const float x = std::fmod(wide * static_cast<float>(nth++), std::max(all - wide, wide));
					const std::vector<P2> on = { { x, 0.0f }, { x + wide, 0.0f }, { x + wide, tall }, { x, tall } };
					const Builder::Band band = { chart, all, tall, &on, true };
					b.face(strip, &round, &band);
				}
		}
	}
	{
		const ByMen men(b); // their colour, a cloth laid round it above the eaves
		Ring low, high;
		for (size_t i = 0; i < n; i += 2)
		{
			low.push_back(at(i, 0.06f, 0.95f, 0.0f));
			high.push_back(at(i, 0.06f, 0.95f, -1.7f));
		}
		b.tint = kTeam;
		b.skin({ low, high }, false, false, 0.9f);
	}
	// Bundles laid over the ridge and tied down.
	const P2 top = t.way.back();
	const Tint roll = { t.straw.r * 0.85f, t.straw.g * 0.85f, t.straw.b * 0.85f, 0.95f, 0.0f, Plaster };
	if (t.half > 1.0f)
	{
		b.use(roll);
		b.turned({ 0.0f, -t.half - 0.7f, top.y }, { 0.0f, t.half + 0.7f, top.y }, { { 0.0f, 0.5f }, { 0.02f, 0.8f }, { 0.98f, 0.8f }, { 1.0f, 0.5f } }, 8);
		const int ties = std::max(static_cast<int>(t.half / 1.3f), 4);
		b.use(kRope);
		repeat(b, { 0.0f, 2.0f * t.half / static_cast<float>(ties), 0.0f }, ties + 1);
		b.turned({ 0.0f, -t.half - 0.15f, top.y }, { 0.0f, -t.half + 0.15f, top.y }, { { 0.0f, 0.95f }, { 1.0f, 0.95f } }, 8);
		b.use(kRope);
	}
	else
	{
		b.tint = roll;
		b.turned({ 0.0f, 0.0f, top.y - 1.4f }, { 0.0f, 0.0f, top.y + 0.6f }, { { 0.0f, 1.9f }, { 0.4f, 1.0f }, { 0.6f, 0.8f }, { 1.0f, 0.4f } }, 10);
		b.tint = kRope;
		b.turned({ 0.0f, 0.0f, top.y - 0.3f }, { 0.0f, 0.0f, top.y + 0.05f }, { { 0.0f, 1.0f }, { 1.0f, 1.0f } }, 10, false);
	}
}
// A wall of mats in a frame of cane, crossed at its ends. gap: the bay that is left open for a door, or none.
void caneWall(Builder &b, const WallSide &s, float z0, float z1, int bays, int gap = -1, bool crossed = true)
{
	const float step = s.width / static_cast<float>(bays), mid = z0 + (z1 - z0) * 0.48f, r = 0.34f;
	for (int i = 0; i < bays; ++i)
	{
		b.tint = i == gap ? kBore : Tint{ kMat.r * (i & 1 ? 0.9f : 1.0f), kMat.g * (i & 1 ? 0.9f : 1.0f), kMat.b * (i & 1 ? 0.86f : 1.0f), 0.95f, 0.0f, Boards };
		wallShape(b, s, { { step * static_cast<float>(i), z0 }, { step * static_cast<float>(i + 1), z0 }, { step * static_cast<float>(i + 1), z1 }, { step * static_cast<float>(i), z1 } });
		if (i == gap)
			lit(b, s.at(step * (static_cast<float>(i) + 0.5f), (z0 + z1) * 0.5f, 0.05f), s.right, kUp, step * 0.9f, (z1 - z0) * 0.94f);
	}
	b.use(kCane);
	repeat(b, s.right * step, bays + 1);
	b.rod(s.at(0.0f, z0, 0.1f), s.at(0.0f, z1, 0.1f), r * 1.2f, 6);
	b.use(kCane);
	for (float z : { z0 + 0.3f, z1 - 0.3f })
		b.rod(s.at(0.0f, z, 0.15f), s.at(s.width, z, 0.15f), r, 6);
	if (gap < 0)
		b.rod(s.at(0.0f, mid, 0.2f), s.at(s.width, mid, 0.2f), r, 6);
	else
	{
		if (gap > 0)
			b.rod(s.at(0.0f, mid, 0.2f), s.at(step * static_cast<float>(gap), mid, 0.2f), r, 6);
		if (gap + 1 < bays)
			b.rod(s.at(step * static_cast<float>(gap + 1), mid, 0.2f), s.at(s.width, mid, 0.2f), r, 6);
	}
	if (crossed)
	{
		b.rod(s.at(0.2f, mid, 0.12f), s.at(step, z1 - 0.3f, 0.12f), r * 0.75f, 6);
		b.rod(s.at(0.2f, mid, 0.12f), s.at(step, z0 + 0.3f, 0.12f), r * 0.75f, 6);
		b.rod(s.at(s.width - 0.2f, mid, 0.12f), s.at(s.width - step, z1 - 0.3f, 0.12f), r * 0.75f, 6);
		b.rod(s.at(s.width - 0.2f, mid, 0.12f), s.at(s.width - step, z0 + 0.3f, 0.12f), r * 0.75f, 6);
	}
}
// A torch of cane with a basket of pitch on it, on the joint the game knows.
void torch(Builder &b, const char *joint, float x, float y, float h)
{
	const Aside aside(b);
	const Firm firm(b);
	b.on(joint, joint);
	b.tint = { 0.56f, 0.34f, 0.17f, 0.85f, 0.0f, Plaster };
	Line rings = { { 0.0f, 0.42f } };
	for (float f : { 0.2f, 0.42f, 0.64f })
		rings.insert(rings.end(), { { f, 0.42f }, { f + 0.008f, 0.56f }, { f + 0.022f, 0.56f }, { f + 0.03f, 0.42f } });
	rings.push_back({ 0.84f, 0.40f });
	b.turned({ x, y, -0.2f }, { x, y, h }, rings, 7);
	b.tint = { 0.40f, 0.25f, 0.13f, 0.95f, 0.0f, Plaster };
	b.turned({ x, y, h * 0.77f }, { x, y, h }, { { 0.0f, 1.15f }, { 0.12f, 1.05f }, { 0.75f, 0.55f }, { 1.0f, 0.75f }, { 1.0f, 0.5f }, { 0.9f, 0.4f } }, 8);
	shining(b, { 1.0f, 0.52f, 0.10f }, [&] { b.turned({ x, y, h * 0.96f }, { x + 0.2f, y, h + 3.4f }, { { 0.0f, 0.5f }, { 0.25f, 0.8f }, { 0.55f, 0.5f }, { 1.0f, 0.03f } }, 7); });
}
// A stove's pipe with a kink in it, on its joint.
void stovePipe(Builder &b, const char *joint, V3 foot, V3 kink, V3 top)
{
	const Aside aside(b);
	if (joint)
		b.on(joint, joint);
	b.tint = { 0.50f, 0.52f, 0.54f, 0.4f, 0.4f, Bare, 0.0f, 0.0f, 0.0f, 0.0f, 0.35f };
	pipe(b, { foot, foot + kUp * ((kink.z - foot.z) * 0.6f), kink, { top.x, top.y, top.z } }, 0.5f, 8);
	b.tint = kBlack;
	b.turned(top - kUp * 0.3f, top + kUp * 0.4f, { { 0.0f, 0.62f }, { 1.0f, 0.62f }, { 1.0f, 0.4f } }, 8);
}

// A long house on thick posts, open under a deep yellow roof.
void stiltHouse(Builder &b)
{
	begin(b);
	b.gives(6.0f, 16.0f, 11.0f);
	b.gives(-8.0f, -14.0f, 9.0f);
	const Tint yellow = { 0.74f, 0.565f, 0.22f, 0.95f, 0.0f, Plaster }, frame = { 0.57f, 0.53f, 0.45f, 0.9f, 0.0f, Wood }, weave = { 0.29f, 0.195f, 0.115f, 0.95f, 0.0f, Scrap, 0.40f, 0.30f, 0.18f, 0.5f };
	const float w = 14.4f, l = 29.0f, z0 = 3.0f, sill = 6.9f, z1 = 12.5f;
	b.tint = kOldWood;
	b.box(-w, w, -l, l, z0 - 0.7f, z0, 0.1f);
	for (int i = 0; i < 4; ++i)
	{
		const WallSide s = sideOf(static_cast<Facing>(i), -w, w, -l, l);
		const int bays = i & 1 ? 2 : 4;
		const float step = s.width / static_cast<float>(bays);
		b.tint = weave;
		wallShape(b, s, { { 0.0f, z0 }, { s.width, z0 }, { s.width, sill }, { 0.0f, sill } });
		b.tint = kBore;
		wallShape(b, s, { { 0.0f, sill }, { s.width, sill }, { s.width, z1 }, { 0.0f, z1 } }, -0.6f);
		b.tint = frame;
		b.plaque(s.at(s.width * 0.5f, sill), s.right, kUp, s.width + 0.6f, 0.7f, 0.6f);
		b.plaque(s.at(s.width * 0.5f, z0 + 0.35f), s.right, kUp, s.width + 0.6f, 0.7f, 0.4f);
		repeat(b, s.right * step, bays + 1);
		b.plaque(s.at(0.0f, (z0 + z1) * 0.5f), s.right, kUp, 0.8f, z1 - z0, 0.45f);
		repeat(b, s.right * step, bays);
		b.tint = kMat; // a mat hangs in half of every opening
		b.plaque(s.at(step * 0.18f, 10.6f, -0.3f), s.right, kUp, step * 0.24f, 7.0f, 0.2f);
		const bool door = i == Front;
		b.stamps.clear();
		for (int k = 0; k < bays; ++k)
			if (k != 1)
				b.stamps.push_back({ b.part, b.turnedTo(s.right * (step * static_cast<float>(k))) });
		shining(b, { 1.0f, 0.78f, 0.36f }, [&] { b.plaque(s.at(step * 0.62f, 9.6f, -0.5f), s.right, kUp, step * 0.6f, 4.6f, 0.03f); });
		b.use(frame);
		if (door)
		{
			b.tint = kBore;
			b.plaque(s.at(step * 1.5f, 5.0f), s.right, kUp, 4.4f, 4.4f, 0.08f);
			for (int k = 0; k < 3; ++k)
			{
				b.tint = kPlank;
				const V3 p = s.at(step * 1.5f, 0.0f, 0.8f + 1.3f * static_cast<float>(k));
				b.box(p.x - 0.7f, p.x + 0.7f, p.y - 2.4f, p.y + 2.4f, 0.0f, 2.3f - 0.8f * static_cast<float>(k), 0.1f);
			}
		}
	}
	for (float x : { -1.0f, 1.0f }) // the posts, ropes round their feet
		for (float y : { -24.0f, -8.0f, 8.0f, 24.0f })
		{
			b.tint = kHutPost;
			b.turned({ x * 15.6f, y, -0.3f }, { x * 15.6f, y, 12.8f }, { { 0.0f, 1.25f }, { 0.5f, 1.1f }, { 1.0f, 1.05f } }, 8, false);
			b.tint = { 0.47f, 0.37f, 0.20f, 0.95f, 0.0f, Plaster };
			b.turned({ x * 15.6f, y, 2.4f }, { x * 15.6f, y, 3.1f }, { { 0.0f, 1.3f }, { 0.5f, 1.4f }, { 1.0f, 1.3f } }, 8, false);
		}
	for (float y : { -1.0f, 1.0f })
		for (float x : { -11.4f, 0.0f, 11.4f })
		{
			b.tint = kHutPost;
			b.turned({ x, y * 30.4f, -0.3f }, { x, y * 30.4f, 12.6f }, { { 0.0f, 1.25f }, { 0.5f, 1.1f }, { 1.0f, 1.05f } }, 8, false);
			b.tint = { 0.47f, 0.37f, 0.20f, 0.95f, 0.0f, Plaster };
			b.turned({ x, y * 30.4f, 2.4f }, { x, y * 30.4f, 3.1f }, { { 0.0f, 1.3f }, { 0.5f, 1.4f }, { 1.0f, 1.3f } }, 8, false);
		}
	thatched(b, { 14.5f, 1.02f, 2.7f, { { 19.4f, 12.3f }, { 15.9f, 15.2f }, { 12.4f, 18.6f }, { 8.8f, 21.8f }, { 5.0f, 24.0f }, { 1.2f, 25.0f } }, 5, 44, 38, yellow, { 0.36f, 0.24f, 0.07f, 0.95f, 0.0f, Plaster } });
	stovePipe(b, nullptr, { 10.4f, -22.0f, 17.4f }, { 10.4f, -21.0f, 21.4f }, { 10.4f, -21.0f, 24.8f });
	torch(b, "PMTORCH01", 22.8f, 12.4f, 18.4f);
	torch(b, "PMTORCH03", 22.8f, -12.3f, 18.4f);
	jar(b, 18.6f, 5.0f, 1.35f);

	sandbags(b, { 17.8f, -16.0f, 0.0f }, { 17.8f, -4.0f, 0.0f });
	sandbags(b, { 17.8f, 8.0f, 0.0f }, { 17.8f, 16.6f, 0.0f });
	sandbags(b, { -14.0f, 33.0f, 0.0f }, { 14.0f, 33.0f, 0.0f });
	sandbags(b, { -14.0f, -33.0f, 0.0f }, { 14.0f, -33.0f, 0.0f });
	coils(b, { { -18.6f, -22.0f, 0.1f }, { -18.6f, 23.0f, 0.1f } }, 3.2f);
	coils(b, { { -13.0f, -21.0f, 18.4f }, { -13.0f, 22.0f, 18.4f } }, 3.2f);
	flagOfTheirs(b, { -0.4f, -11.4f, 18.2f });
}

// A small hut of cane and mats.
void caneHut(Builder &b)
{
	begin(b);
	b.gives(3.0f, 6.0f, 6.0f);
	const float w = 6.9f, l = 11.6f, top = 8.6f;
	caneWall(b, sideOf(Front, -w, w, -l, l), 0.0f, top, 5);
	caneWall(b, sideOf(Back, -w, w, -l, l), 0.0f, top, 5, 2);
	caneWall(b, sideOf(Left, -w, w, -l, l), 0.0f, top, 4);
	caneWall(b, sideOf(Right, -w, w, -l, l), 0.0f, top, 4);
	const WallSide f = sideOf(Front, -w, w, -l, l), k = sideOf(Back, -w, w, -l, l);
	b.tint = kMat; // the door's mat, drawn aside
	b.plaque(k.at(12.6f, 4.2f, 0.4f), k.right, kUp, 2.0f, 7.6f, 0.25f);
	b.tint = kBore;
	b.plaque(f.at(11.6f, 5.9f), f.right, kUp, 3.4f, 2.4f, 0.1f);
	lit(b, f.at(11.6f, 5.9f, 0.12f), f.right, kUp, 3.0f, 2.0f);
	thatched(b, { 8.4f, 0.62f, 3.6f, { { 8.6f, 7.7f }, { 7.0f, 9.4f }, { 5.2f, 11.4f }, { 3.0f, 13.7f }, { 0.8f, 15.4f } }, 4, 30, 22, kThatch, kThatchDark });
	torch(b, "PMTORCH01", -9.2f, 5.9f, 11.8f);
	jar(b, -8.0f, -5.4f, 1.1f);

	sandbags(b, { -9.6f, -14.0f, 0.0f }, { -9.6f, -3.0f, 0.0f });
	sandbags(b, { -9.6f, 8.0f, 0.0f }, { -9.6f, 14.0f, 0.0f });
	coils(b, { { 9.0f, 14.4f, 0.1f }, { 9.0f, -14.4f, 0.1f }, { -7.0f, -14.4f, 0.1f } }, 3.0f);
	coils(b, { { -7.0f, 14.4f, 0.1f }, { 9.0f, 14.4f, 0.1f } }, 3.0f);
	flagOfTheirs(b, { 0.0f, -7.0f, 4.8f });
}

// A round hut of cane and mats, a stove's pipe through its roof.
void roundHut(Builder &b)
{
	begin(b);
	b.gives(5.0f, 5.0f, 8.0f);
	for (int i = 0; i < 12; ++i)
	{
		const WallSide s = facet(0.0f, 0.0f, 12.2f, 12, 0.0f, i);
		caneWall(b, s, 0.0f, 10.4f, 1, i == 9 ? 0 : -1, false);
		if (i % 3 == 1) // some sides are braced
		{
			b.tint = kCane;
			b.rod(s.at(0.2f, 5.0f, 0.12f), s.at(s.width, 10.0f, 0.12f), 0.26f, 6);
			b.rod(s.at(0.2f, 5.0f, 0.12f), s.at(s.width, 0.3f, 0.12f), 0.26f, 6);
		}
		if (i == 1 || i == 6)
		{
			b.tint = kBore;
			b.plaque(s.at(s.width * 0.5f, 7.2f), s.right, kUp, 3.4f, 2.6f, 0.1f);
			lit(b, s.at(s.width * 0.5f, 7.2f, 0.12f), s.right, kUp, 3.0f, 2.2f);
		}
	}
	const WallSide d = facet(0.0f, 0.0f, 12.2f, 12, 0.0f, 9);
	b.tint = kMat;
	b.plaque(d.at(5.6f, 4.8f, 0.4f), d.right, kUp, 1.8f, 9.0f, 0.25f);
	thatched(b, { 0.0f, 1.0f, 2.0f, { { 15.9f, 9.4f }, { 12.8f, 12.2f }, { 9.6f, 14.8f }, { 6.0f, 17.9f }, { 2.8f, 20.4f }, { 0.8f, 21.6f } }, 5, 52, 0, { 0.58f, 0.435f, 0.245f, 0.95f, 0.0f, Plaster }, kThatchDark });
	stovePipe(b, "PIPE", { 8.4f, -5.0f, 14.2f }, { 8.4f, -3.7f, 18.4f }, { 8.4f, -3.7f, 21.0f });
	jar(b, 5.8f, -13.4f, 1.2f);

	sandbags(b, { -14.6f, -14.0f, 0.0f }, { -4.0f, -14.0f, 0.0f });
	sandbags(b, { 7.8f, -14.0f, 0.0f }, { 14.6f, -14.0f, 0.0f });
	coils(b, { { 14.4f, -11.0f, 0.1f }, { 14.4f, 8.0f, 0.1f }, { 8.0f, 15.0f, 0.1f }, { -8.0f, 15.0f, 0.1f }, { -14.4f, 8.0f, 0.1f }, { -14.4f, -11.0f, 0.1f } }, 3.2f);
	flagOfTheirs(b, { 0.0f, -0.4f, 13.6f });
}

// A long hut on a platform of stone, grey posts round it.
void longHut(Builder &b)
{
	begin(b);
	b.gives(4.0f, 14.0f, 9.0f);
	b.gives(-5.0f, -14.0f, 8.0f);
	const float w = 8.6f, l = 20.6f, z0 = 1.6f, top = 10.6f;
	b.tint = kFieldStone;
	b.loft({ rectAt(-11.4f, 11.4f, -23.6f, 23.6f, -0.2f), rectAt(-11.4f, 11.4f, -23.6f, 23.6f, 1.3f) }, false, false);
	b.tint = { 0.37f, 0.32f, 0.25f, 0.95f, 0.0f, Ground };
	b.loft({ rectAt(-11.6f, 11.6f, -23.8f, 23.8f, 1.0f), rectAt(-11.6f, 11.6f, -23.8f, 23.8f, 1.6f) }, false, true);
	const WallSide f = sideOf(Front, -w, w, -l, l), g = sideOf(Left, -w, w, -l, l), r = sideOf(Right, -w, w, -l, l);
	caneWall(b, f, z0, top, 7, 3);
	caneWall(b, sideOf(Back, -w, w, -l, l), z0, top, 7);
	caneWall(b, g, z0, top, 4);
	caneWall(b, r, z0, top, 4);
	b.tint = { 0.27f, 0.17f, 0.085f, 0.85f, 0.0f, Boards }; // a door of planks, half open
	b.plaque(f.at(18.8f, 5.9f, 0.3f), unit(V3{ 0.35f, 1.0f, 0.0f }), kUp, 3.4f, 8.2f, 0.3f);
	for (const WallSide &s : { g, r }) // a hatch with its shutter propped up
	{
		b.tint = kBore;
		b.plaque(s.at(8.6f, 7.8f), s.right, kUp, 5.6f, 3.4f, 0.1f);
		lit(b, s.at(8.6f, 7.8f, 0.12f), s.right, kUp, 5.2f, 3.0f);
		b.tint = { 0.40f, 0.30f, 0.12f, 0.9f, 0.0f, Boards };
		const V3 out = s.out(), down = unit(kUp * -0.8f + out * 0.6f);
		b.plaque(s.at(8.6f, 9.6f, 0.3f) + down * 1.5f, s.right, down * -1.0f, 6.0f, 3.0f, 0.25f);
	}
	for (float x : { -1.0f, 1.0f })
		for (float y : { -21.8f, -7.4f, 7.4f, 21.8f })
		{
			b.tint = { 0.30f, 0.305f, 0.32f, 0.95f, 0.0f, Stone, 0.20f, 0.20f, 0.215f };
			b.turned({ x * 10.2f, y, 1.4f }, { x * 10.2f, y, 11.6f }, { { 0.0f, 1.1f }, { 1.0f, 0.95f } }, 8, false);
			b.tint = kCane;
			b.turned({ x * 10.2f, y, 10.2f }, { x * 10.2f, y, 10.9f }, { { 0.0f, 1.15f }, { 1.0f, 1.15f } }, 8, false);
		}
	thatched(b, { 18.6f, 0.62f, 3.6f, { { 13.8f, 9.6f }, { 11.4f, 12.0f }, { 8.4f, 14.8f }, { 4.8f, 18.0f }, { 1.0f, 20.3f } }, 5, 34, 40, { 0.53f, 0.375f, 0.185f, 0.95f, 0.0f, Plaster }, { 0.24f, 0.15f, 0.065f, 0.95f, 0.0f, Plaster } });
	torch(b, "PMTORCH01", 20.0f, 15.2f, 14.7f);
	torch(b, "PMTORCH03", 20.0f, -15.3f, 14.7f);
	crate(b, { 13.2f, -9.0f, 0.0f }, 2.6f, 2.4f, 2.2f, 0.3f, kCrateWood);

	sandbags(b, { 13.4f, -17.0f, 0.0f }, { 13.4f, -5.0f, 0.0f });
	sandbags(b, { 13.4f, 5.0f, 0.0f }, { 13.4f, 16.0f, 0.0f });
	coils(b, { { 13.0f, 25.4f, 0.1f }, { -13.6f, 25.4f, 0.1f }, { -13.6f, -25.4f, 0.1f }, { 13.0f, -25.4f, 0.1f } }, 3.2f);
	flagOfTheirs(b, { 0.0f, -11.8f, 9.8f });
}

// ---- The ground some of them stand on ----

// From where to where a line across a plan runs; false: it misses it.
bool across(const Line &plan, P2 from, P2 way, float &t0, float &t1)
{
	t0 = -1.0e9f;
	t1 = 1.0e9f;
	for (size_t i = 0; i < plan.size(); ++i)
	{
		const P2 p = plan[i], q = plan[(i + 1) % plan.size()];
		const float nx = q.y - p.y, ny = p.x - q.x, d = (p.x - from.x) * nx + (p.y - from.y) * ny, v = way.x * nx + way.y * ny;
		if (std::fabs(v) < 1e-5f)
		{
			if (d < 0.0f)
				return false;
		}
		else if (v > 0.0f)
			t1 = std::min(t1, d / v);
		else
			t0 = std::max(t0, d / v);
	}
	return t1 > t0;
}
bool within(const Line &plan, P2 at)
{
	for (size_t i = 0; i < plan.size(); ++i)
	{
		const P2 p = plan[i], q = plan[(i + 1) % plan.size()];
		if ((q.x - p.x) * (at.y - p.y) - (q.y - p.y) * (at.x - p.x) < 0.0f)
			return false;
	}
	return true;
}
// Strips let into the ground, side by side: turned by so many degrees, a step apart.
void joints(Builder &b, const Line &plan, float z, float step, float turn, float wide, Tint paint, float raised = 0.05f)
{
	const float a = turn * 0.0174533f;
	const P2 way = { std::cos(a), std::sin(a) }, over = { -way.y, way.x };
	b.tint = paint;
	for (int k = -20; k <= 20; ++k)
	{
		const P2 from = { over.x * step * (static_cast<float>(k) + 0.5f), over.y * step * (static_cast<float>(k) + 0.5f) };
		float t0, t1;
		if (!across(plan, from, way, t0, t1) || t1 - t0 < 1.0f)
			continue;
		const V3 p = { from.x + way.x * t0, from.y + way.y * t0, z + raised }, q = { from.x + way.x * t1, from.y + way.y * t1, z + raised }, s = { over.x * wide * 0.5f, over.y * wide * 0.5f, 0.0f };
		++b.shape;
		b.face({ p - s, q - s, q + s, p + s });
	}
}
// A kerb of stone round a bed that lies a little lower.
void kerbed(Builder &b, const Line &plan, float wide, float top, Tint kerb, Tint bed)
{
	b.tint = kerb;
	const Line in = grown(plan, -wide);
	b.loft({ flat(plan, -0.3f), flat(plan, top - 0.3f), flat(grown(plan, -0.25f), top), flat(in, top), flat(in, top - 0.3f) }, false, false);
	b.tint = bed;
	++b.shape;
	b.face(flat(in, top - 0.25f));
}
// A blot on the ground.
void blot(Builder &b, float x, float y, float z, float size, Tint paint, float seed)
{
	Ring r;
	for (int i = 0; i < 10; ++i)
	{
		const float a = 0.6283185f * static_cast<float>(i), k = size * (0.72f + 0.28f * std::sin(a * 3.0f + seed) * std::cos(a * 2.0f - seed));
		r.push_back({ x + 1.35f * k * std::cos(a), y + k * std::sin(a), z });
	}
	b.tint = paint;
	++b.shape;
	b.face(r);
}
// Tufts of grass and weeds that have come up at these places.
void weeds(Builder &b, const std::vector<V3> &at, float size, Tint green = { 0.33f, 0.36f, 0.16f, 0.95f, 0.0f, Plaster })
{
	const Firm firm(b);
	const bool was = b.loose;
	b.loose = true;
	b.stamps.clear();
	for (V3 p : at)
		b.stamps.push_back({ b.part, b.turnedTo(p - at[0]) });
	b.tint = green;
	for (int i = 0; i < 5; ++i)
	{
		const float a = 1.2566f * static_cast<float>(i);
		b.turned(at[0] + V3{ 0.25f * size * std::cos(a), 0.25f * size * std::sin(a), -0.1f }, at[0] + V3{ 0.8f * size * std::cos(a), 0.8f * size * std::sin(a), size * (0.8f + 0.12f * static_cast<float>(i)) }, { { 0.0f, 0.2f * size }, { 0.5f, 0.15f * size }, { 1.0f, 0.02f } }, 3);
	}
	b.use(green);
	b.loose = was;
}
// The iron grid of a drain.
void drain(Builder &b, float x, float y, float z)
{
	b.tint = kGunmetal;
	b.box(x - 2.0f, x + 2.0f, y - 1.5f, y + 1.5f, z - 0.2f, z + 0.1f);
	b.tint = kBore;
	repeat(b, { 0.75f, 0.0f, 0.0f }, 5);
	sheet(b, { x - 1.5f, y, z + 0.13f }, kFore, kLeft, 0.35f, 2.3f);
	b.use(kGunmetal);
}
struct Tiled { Line plan; float rim; Tint edge, field, line, dark, pale; float step, turn; };
// Tiles in a frame of stone, a figure in each.
void tiledGround(Builder &b, const Tiled &g)
{
	begin(b);
	b.gives(g.plan[0].x * 0.6f, g.plan[0].y * 0.6f, 5.0f);
	const float top = 1.8f, bed = top - 0.25f;
	kerbed(b, g.plan, g.rim, top, g.edge, g.field);
	const Line in = grown(g.plan, -g.rim), inner = grown(in, -0.45f);
	b.tint = { 0.05f, 0.05f, 0.06f, 0.8f, 0.0f, Plaster };
	b.loft({ flat(in, bed + 0.06f), flat(inner, bed + 0.06f) }, false, false);
	joints(b, inner, bed, g.step, g.turn, 0.45f, g.line);
	joints(b, inner, bed, g.step, g.turn + 90.0f, 0.45f, g.line, 0.07f);
	std::vector<V3> even, odd;
	const float a = g.turn * 0.0174533f, room = g.step * 0.45f;
	const Line fits = grown(inner, -room);
	for (int i = -10; i <= 10; ++i)
		for (int k = -10; k <= 10; ++k)
		{
			const float u = g.step * static_cast<float>(i), v = g.step * static_cast<float>(k);
			const P2 p = { u * std::cos(a) - v * std::sin(a), u * std::sin(a) + v * std::cos(a) };
			if (within(fits, p))
				(((i + k) & 1) ? odd : even).push_back({ p.x, p.y, bed + 0.02f });
		}
	auto figure = [&](const std::vector<V3> &at, Tint one, Tint two, float size) {
		b.stamps.clear();
		for (V3 p : at)
			b.stamps.push_back({ b.part, b.turnedTo(p - at[0]) });
		const V3 right = { std::cos(a), std::sin(a), 0.0f }, up = { -std::sin(a), std::cos(a), 0.0f };
		auto shape = [&](float k, float z, Tint paint) {
			b.tint = paint;
			++b.shape;
			b.face({ at[0] - up * k + kUp * z, at[0] + right * k + kUp * z, at[0] + up * k + kUp * z, at[0] - right * k + kUp * z });
		};
		shape(size, 0.04f, one);
		shape(size * 0.55f, 0.07f, two);
		b.use(one);
	};
	figure(even, g.dark, g.pale, g.step * 0.42f);
	figure(odd, g.pale, g.dark, g.step * 0.34f);
	const P2 c = g.plan[1], d = g.plan[4 % g.plan.size()], e = in[2];
	weeds(b, { { c.x * 0.96f, c.y * 0.96f, 0.1f }, { d.x * 0.95f, d.y * 0.95f, 0.1f }, { e.x * 0.96f, e.y * 0.96f, bed } }, 0.8f);
}
const Tint kTileBlue = { 0.19f, 0.25f, 0.365f, 0.6f, 0.0f, Plaster }, kTileLine = { 0.285f, 0.35f, 0.49f, 0.6f, 0.0f, Plaster }, kTileDark = { 0.10f, 0.13f, 0.215f, 0.6f, 0.0f, Plaster };
void orangeCourt(Builder &b) { tiledGround(b, { around(0.0f, 0.0f, 13.8f, 8), 2.4f, { 0.42f, 0.28f, 0.18f, 0.9f, 0.0f, Concrete }, kTileBlue, kTileLine, { 0.23f, 0.145f, 0.17f, 0.6f, 0.0f, Plaster }, kTileLine, 2.9f, 0.0f }); }
void greyCourt(Builder &b) { tiledGround(b, { around(0.0f, 0.0f, 17.8f, 8, 22.5f), 2.7f, { 0.345f, 0.345f, 0.35f, 0.9f, 0.0f, Concrete }, kTileBlue, kTileLine, kTileDark, { 0.36f, 0.43f, 0.53f, 0.6f, 0.0f, Plaster }, 3.4f, 45.0f }); }
void sandCourt(Builder &b) { tiledGround(b, { around(0.0f, 0.0f, 11.0f, 8, 22.5f), 1.7f, { 0.36f, 0.31f, 0.20f, 0.9f, 0.0f, Concrete }, kTileBlue, kTileLine, kTileDark, { 0.36f, 0.43f, 0.53f, 0.6f, 0.0f, Plaster }, 2.4f, 38.0f }); }
void yellowCourt(Builder &b) { tiledGround(b, { around(0.0f, 0.0f, 13.77f, 8, 22.5f), 2.2f, { 0.46f, 0.39f, 0.215f, 0.9f, 0.0f, Concrete }, { 0.235f, 0.30f, 0.275f, 0.6f, 0.0f, Plaster }, { 0.47f, 0.43f, 0.24f, 0.7f, 0.0f, Plaster }, { 0.11f, 0.165f, 0.16f, 0.6f, 0.0f, Plaster }, { 0.36f, 0.385f, 0.34f, 0.6f, 0.0f, Plaster }, 2.7f, 45.0f }); }
void porchCourt(Builder &b)
{
	const Tint stone = { 0.43f, 0.285f, 0.175f, 0.9f, 0.0f, Concrete };
	tiledGround(b, { { { -12.3f, -10.1f }, { 11.1f, -10.1f }, { 11.1f, 18.7f }, { -12.3f, 18.7f } }, 1.5f, stone, { 0.225f, 0.28f, 0.33f, 0.6f, 0.0f, Plaster }, { 0.45f, 0.41f, 0.24f, 0.7f, 0.0f, Plaster }, { 0.095f, 0.125f, 0.17f, 0.6f, 0.0f, Plaster }, { 0.36f, 0.41f, 0.44f, 0.6f, 0.0f, Plaster }, 2.4f, 0.0f });
	b.tint = stone; // the walk to the porch
	b.box(-2.7f, 2.2f, 0.7f, 17.9f, 1.4f, 2.3f, 0.1f);
	joints(b, { { -2.5f, 0.9f }, { 2.0f, 0.9f }, { 2.0f, 17.7f }, { -2.5f, 17.7f } }, 2.3f, 3.4f, 0.0f, 0.2f, { 0.25f, 0.15f, 0.085f, 0.9f, 0.0f, Plaster }, 0.02f);
}
// The yard of a works: concrete cast in fields, a drain, oil, weeds in the joints; a ramp to the door.
void concreteYard(Builder &b, float x0, float x1, float y0, float y1, const Line &ramp)
{
	begin(b);
	b.gives(x0 * 0.7f, y0 * 0.6f, 14.0f);
	b.gives(x1 * 0.75f, y1 * 0.7f, 12.0f);
	const Line plan = rect(x0, x1, y0, y1);
	const float bed = 1.55f;
	kerbed(b, plan, 1.3f, 1.8f, { 0.50f, 0.50f, 0.49f, 0.9f, 0.0f, Concrete }, { 0.345f, 0.35f, 0.345f, 0.92f, 0.0f, Concrete });
	const Line in = grown(plan, -1.4f);
	const Tint joint = { 0.20f, 0.20f, 0.195f, 0.95f, 0.0f, Plaster }, pale = { 0.40f, 0.405f, 0.395f, 0.92f, 0.0f, Concrete };
	b.tint = pale; // fields cast later than the others
	for (P2 p : { P2{ x1 - 18.0f, y0 + 2.4f }, P2{ x0 + 4.0f, y1 - 16.0f }, P2{ -8.0f, y1 - 15.0f } })
	{
		++b.shape;
		b.face({ { p.x, p.y, bed + 0.03f }, { p.x + 13.6f, p.y, bed + 0.03f }, { p.x + 13.6f, p.y + 12.0f, bed + 0.03f }, { p.x, p.y + 12.0f, bed + 0.03f } });
	}
	joints(b, in, bed, 13.6f, 90.0f, 0.35f, joint);
	joints(b, in, bed, 13.6f, 0.0f, 0.35f, joint);
	const Tint oil = { 0.15f, 0.145f, 0.14f, 0.7f, 0.0f, Marking, 0.24f, 0.24f, 0.235f }, dust = { 0.40f, 0.37f, 0.32f, 0.95f, 0.0f, Marking, 0.36f, 0.355f, 0.34f };
	blot(b, x1 - 12.0f, y0 + 9.0f, bed + 0.08f, 3.6f, oil, 0.4f);
	blot(b, x0 + 9.0f, y0 + 6.0f, bed + 0.08f, 2.8f, oil, 2.1f);
	blot(b, x0 + 8.0f, y1 - 9.0f, bed + 0.09f, 4.4f, dust, 1.2f);
	blot(b, x1 - 7.0f, y1 - 6.0f, bed + 0.09f, 3.4f, oil, 3.3f);
	b.tint = kHazard;
	for (float k : { 0.0f, 1.0f }) // where lorries stop
		b.box(x1 - 6.0f, x1 - 5.2f, y0 + 4.0f + 14.0f * k, y0 + 14.0f + 14.0f * k, bed - 0.1f, bed + 0.06f);
	drain(b, x1 - 10.0f, y1 - 14.0f, bed);
	drain(b, x0 + 14.0f, y0 + 3.6f, bed);
	b.tint = { 0.52f, 0.525f, 0.51f, 0.9f, 0.0f, Concrete };
	b.plate(ramp, 0.0f, 2.35f, 0.2f);
	b.tint = joint;
	repeat(b, { (ramp[2].x - ramp[0].x) / 5.0f, 0.0f, 0.0f }, 4);
	sheet(b, { ramp[0].x + (ramp[2].x - ramp[0].x) / 5.0f, (ramp[0].y + ramp[2].y) * 0.5f, 2.38f }, kFore, kLeft, 0.25f, ramp[2].y - ramp[0].y - 1.4f);
	b.use(joint);
	weeds(b, { { x0 + 0.4f, y0 * 0.4f, 0.4f }, { x1 - 0.5f, y0 * 0.7f, 0.4f }, { x0 + 20.0f, y1 - 0.4f, 0.4f }, { x1 * 0.4f, y0 + 0.4f, 0.4f }, { x0 + 1.6f, y1 - 14.0f, bed }, { x1 - 1.8f, y1 - 3.0f, bed } }, 1.4f);
}
void millYard(Builder &b) { concreteYard(b, -78.1f, 73.0f, -34.6f, 48.3f, { { 33.1f, 33.1f }, { 39.7f, 33.1f }, { 39.7f, 47.8f }, { 33.1f, 47.8f } }); }
void brickYard(Builder &b) { concreteYard(b, -65.3f, 73.0f, -41.8f, 40.8f, { { -7.2f, -41.3f }, { -0.7f, -41.3f }, { -0.7f, -26.6f }, { -7.2f, -26.6f } }); }
// A lawn in a kerb, trodden bare in places.
void lawn(Builder &b, float x0, float x1, float y0, float y1, Tint grass, Tint bald, Tint kerb, Tint tuft)
{
	begin(b);
	b.gives(x0 * 0.7f, y1 * 0.6f, 13.0f);
	b.gives(x1 * 0.7f, y0 * 0.7f, 12.0f);
	const float bed = 1.55f;
	kerbed(b, rect(x0, x1, y0, y1), 1.2f, 1.8f, kerb, grass);
	const Tint worn = { bald.r, bald.g, bald.b, 0.95f, 0.0f, Marking, (bald.r + grass.r) * 0.5f, (bald.g + grass.g) * 0.5f, (bald.b + grass.b) * 0.5f };
	const Tint lush = { grass.r * 0.8f, grass.g * 0.84f, grass.b * 0.78f, 0.95f, 0.0f, Earth, grass.r * 0.9f, grass.g * 0.92f, grass.b * 0.88f, 0.8f };
	for (int i = 0; i < 12; ++i)
	{
		const float u = 0.754878f * static_cast<float>(i) + 0.2f, v = 0.56984f * static_cast<float>(i) + 0.6f, fx = u - std::floor(u), fy = v - std::floor(v);
		blot(b, x0 + 9.0f + (x1 - x0 - 18.0f) * fx, y0 + 7.0f + (y1 - y0 - 14.0f) * fy, bed + 0.03f + 0.004f * static_cast<float>(i), 4.0f + 1.2f * static_cast<float>(i % 3), i % 3 ? lush : worn, static_cast<float>(i));
	}
	std::vector<V3> tufts;
	for (int i = 0; i < 26; ++i)
	{
		const float u = 0.618034f * static_cast<float>(i) + 0.1f, v = 0.41421f * static_cast<float>(i) + 0.3f;
		tufts.push_back({ x0 + 3.0f + (x1 - x0 - 6.0f) * (u - std::floor(u)), y0 + 3.0f + (y1 - y0 - 6.0f) * (v - std::floor(v)), bed });
	}
	weeds(b, tufts, 1.1f, tuft);
	drain(b, x1 - 6.0f, y1 - 5.0f, bed + 0.1f);
}
void ministryLawn(Builder &b)
{
	lawn(b, -55.6f, 56.0f, -54.2f, 40.0f, { 0.275f, 0.325f, 0.155f, 0.95f, 0.0f, Earth, 0.235f, 0.28f, 0.13f, 0.6f }, { 0.36f, 0.32f, 0.19f }, { 0.52f, 0.53f, 0.51f, 0.9f, 0.0f, Concrete }, { 0.27f, 0.34f, 0.13f, 0.95f, 0.0f, Plaster });
	b.tint = { 0.42f, 0.265f, 0.185f, 0.9f, 0.0f, Tiles }; // the paving before the steps
	b.box(-21.7f, 21.7f, -53.3f, -45.9f, 1.2f, 2.0f, 0.1f);
	b.tint = { 0.50f, 0.43f, 0.36f, 0.9f, 0.0f, Concrete };
	b.frame(-21.7f, 21.7f, -53.3f, -45.9f, 1.95f, 0.6f, 0.12f);
}
void radioLawn(Builder &b)
{
	const Tint stone = { 0.42f, 0.425f, 0.41f, 0.9f, 0.0f, Concrete };
	lawn(b, -68.7f, 69.6f, -43.1f, 41.5f, { 0.355f, 0.345f, 0.205f, 0.95f, 0.0f, Earth, 0.305f, 0.295f, 0.17f, 0.6f }, { 0.42f, 0.355f, 0.235f }, stone, { 0.38f, 0.375f, 0.19f, 0.95f, 0.0f, Plaster });
	for (float x : { -13.0f, 13.2f }) // two paths of slabs
	{
		b.use(stone);
		repeat(b, { 0.0f, 4.65f, 0.0f }, 4);
		b.box(x - 2.8f, x + 2.8f, -42.5f, -38.1f, 1.2f, 2.35f, 0.12f);
		b.use(stone);
	}
}
}

const std::vector<Design> &designsTownsIndustry()
{
	static const std::vector<Design> s_designs = {
		bright(1.04f, { "cbairport", {}, {}, {}, airport, false, true, 4096u }),
		bright(1.13f, { "cbairport2", {}, {}, {}, ironAirport, false, true, 4096u }),
		bright(1.3f, { "cbhangar1", {}, {}, {}, stepHangar, false, true }),
		bright(1.09f, { "cbhangr02", {}, {}, {}, shroudedHangar, false, true, 4096u }),
		bright(1.08f, { "cbhangr03", {}, {}, {}, bowHangar, false, true }),
		bright(1.38f, { "cbthanger1", {}, {}, {}, vaultShelter, false, true }),
		bright(1.3f, { "cbthanger2", {}, {}, {}, slantShelter, false, true }),
		bright(1.17f, { "cbvhanger1", {}, {}, {}, archGarage, false, true }),
		bright(1.16f, { "cbindwhs01", {}, {}, {}, oldMill, false, true }),
		bright(1.35f, { "cbindwhs02", {}, {}, {}, brickWorks, false, true }),
		bright(1.21f, { "cbbrnshed", {}, {}, {}, barnAndSilo, false, true }),
		bright(1.25f, { "cbsovbld2", {}, {}, {}, combPalace, false, true }),
		bright(1.39f, { "cbsovbldg", {}, {}, {}, ministry, false, true }),
		bright(1.3f, { "cbsovrdio", {}, {}, {}, radioHouse, false, true }),
		bright(1.43f, { "cbchemfact", {}, {}, {}, chemicalWorks, false, true }),
		bright(1.25f, { "cbgasfacl", {}, {}, {}, gasWorks, false, true, 4096u }),
		bright(1.35f, { "cbh2oplnt", {}, {}, {}, waterWorks, false, true, 4096u }),
		bright(0.96f, { "cboilrfny", {}, {}, {}, oilRefinery, false, true }),
		bright(1.52f, { "cbtoildepo", {}, {}, {}, fuelDepot, false, true }),
		bright(1.39f, { "cbtoiltnk1", {}, {}, {}, bridgedTanks, false, true }),
		bright(1.39f, { "cbtoiltnk2", {}, {}, {}, plainTanks, false, true }),
		bright(1.44f, { "cbtoutpost", {}, {}, {}, outpost, false, true }),
		bright(1.00f, { "cbfwfctry", {}, {}, {}, fireworksFactory, false, true }),
		bright(1.14f, { "cbtaltower", {}, {}, {}, tiledTower, false, true }),
		bright(1.14f, { "cbtower", {}, {}, {}, woodTower, false, true, 1024u }),
		bright(1.3f, { "cbtower01", {}, {}, {}, scallopedTower, false, true }),
		bright(1.12f, { "cbtower02", {}, {}, {}, bottleTower, false, true }),
		bright(1.22f, { "cbtower03", {}, {}, {}, archesTower, false, true }),
		bright(1.35f, { "cbtower04", {}, {}, {}, carvedTower, false, true }),
		bright(1.3f, { "cbtower05", {}, {}, {}, lozengeTower, false, true }),
		bright(1.96f, { "cbttent01", {}, {}, {}, feltTent, false, true, 1024u }),
		bright(1.61f, { "cbttent02", {}, {}, {}, patchedTent, false, true, 1024u }),
		bright(1.23f, { "cbttent03", {}, {}, {}, peakTent, false, true, 1024u }),
		bright(1.20f, { "cbttent04", {}, {}, {}, longTent, false, true }),
		bright(1.64f, { "cbgrashut1", {}, {}, {}, stiltHouse, false, true }),
		bright(1.44f, { "cbgrashut2", {}, {}, {}, caneHut, false, true, 1024u }),
		bright(1.56f, { "cbgrashut3", {}, {}, {}, roundHut, false, true, 1024u }),
		bright(1.46f, { "cbgrashut4", {}, {}, {}, longHut, false, true }),
		bright(1.37f, { "cbtaltower_tr", {}, {}, {}, orangeCourt, false, true, 1024u }),
		bright(1.3f, { "cbtower01_tr", {}, {}, {}, greyCourt, false, true, 1024u }),
		bright(1.35f, { "cbtower02_tr", {}, {}, {}, sandCourt, false, true, 1024u }),
		bright(1.60f, { "cbtower04_tr", {}, {}, {}, porchCourt, false, true, 1024u }),
		bright(1.48f, { "cbtower05_tr", {}, {}, {}, yellowCourt, false, true, 1024u }),
		bright(1.52f, { "cbindwhs01_tr", {}, {}, {}, millYard, false, true, 1024u }),
		bright(1.53f, { "cbindwhs02_tr", {}, {}, {}, brickYard, false, true, 1024u }),
		bright(1.68f, { "cbsovbldg_tr", {}, {}, {}, ministryLawn, false, true, 1024u }),
		bright(1.37f, { "cbsovrdio_tr", {}, {}, {}, radioLawn, false, true, 1024u }),
	};
	return s_designs;
}

}
}
}
