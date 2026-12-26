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

// FILE: FamModelsNeutralField.cpp ////////////////////////////////////////////////
// Fire & Manoeuvre: bunkers that belong to nobody, and old farm trucks; see FamModel.h.
/////////////////////////////////////////////////////////////////////////////////

// GeneralsX @feature Jarrod Strachan 24/12/2026 New models: bunkers that belong to nobody, and old farm trucks.
#include "FamModelBuilder.h"
#include "FamModelKitBuildings.h"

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
const Tint kOldCast = { 0.62f, 0.61f, 0.575f, 0.9f, 0.0f, Concrete }, kDarkCast = { 0.46f, 0.45f, 0.42f, 0.9f, 0.0f, Concrete }, kSandSlab = { 0.52f, 0.475f, 0.36f, 0.95f, 0.0f, Ground }, kPaleCast = { 0.70f, 0.69f, 0.655f, 0.9f, 0.0f, Ground }, kWarnYellow = { 0.85f, 0.65f, 0.06f, 0.6f, 0.0f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.15f },
	kRedPipe = { 0.42f, 0.19f, 0.14f, 0.7f, 0.2f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f }, kGreenPipe = { 0.27f, 0.29f, 0.17f, 0.7f, 0.2f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f };

// What says that something shines here that nobody sees: three blades round a dot, on yellow.
void rays(Builder &b, V3 at, V3 right, V3 up, float w)
{
	right = unit(right);
	up = unit(up);
	const V3 out = unit(cross(right, up));
	b.tint = kBlack;
	b.plaque(at, right, up, w, w, 0.25f, 0.06f);
	b.tint = kWarnYellow;
	b.plaque(at + out * 0.25f, right, up, w * 0.9f, w * 0.9f, 0.1f);
	b.tint = kRed;
	const V3 o = at + out * 0.36f;
	for (int i = 0; i < 3; ++i)
	{
		Line blade;
		const float m = 90.0f + 120.0f * static_cast<float>(i);
		Builder::arc(blade, 0.0f, 0.0f, w * 0.39f, m - 30.0f, m + 30.0f, 5);
		blade.push_back({ w * 0.12f * std::cos((m + 30.0f) * 0.0174533f), w * 0.12f * std::sin((m + 30.0f) * 0.0174533f) });
		blade.push_back({ w * 0.12f * std::cos((m - 30.0f) * 0.0174533f), w * 0.12f * std::sin((m - 30.0f) * 0.0174533f) });
		b.plaque(o, right, up, blade, 0.1f);
	}
	Line dot;
	Builder::arc(dot, 0.0f, 0.0f, w * 0.075f, 0.0f, 330.0f, 11);
	b.plaque(o, right, up, dot, 0.1f);
}

// A bunker let into a slope, that looks out over it: a slit all round its front, a deep foot under it.
void hillBunker(Builder &b)
{
	begin(b);
	b.gives(10.0f, 5.0f, 9.0f);
	b.gives(-6.0f, -7.0f, 8.0f);
	auto plan = [](float front, float side, float back) { return Line{ { front, -side * 0.44f }, { front, side * 0.40f }, { front - 7.1f, side }, { back, side }, { back, -side }, { front - 7.1f, -side } }; };
	b.tint = kDarkCast;
	b.loft({ flat({ { 18.4f, -5.4f }, { 18.4f, 4.9f }, { 11.3f, 12.2f }, { 10.6f, 12.2f }, { 10.6f, -12.2f }, { 11.3f, -12.2f } }, -31.0f), flat(plan(18.4f, 12.2f, -11.8f), 0.4f) }, false, false);
	b.tint = kOldCast;
	b.loft({ flat(plan(18.7f, 12.5f, -12.3f), 0.2f), flat(plan(18.7f, 12.5f, -12.3f), 1.6f), flat(plan(17.2f, 10.9f, -12.3f), 4.6f) }, false);
	b.tint = kBore; // the dark behind the slit, and posts in it
	b.plate(plan(14.6f, 8.6f, 2.0f), 4.5f, 7.4f);
	b.tint = kDarkCast;
	for (P2 at : { P2{ 15.2f, 0.0f }, P2{ 11.2f, 8.4f }, P2{ 11.2f, -8.4f } })
		b.box(at.x - 0.7f, at.x + 0.7f, at.y - 0.7f, at.y + 0.7f, 4.5f, 7.4f, 0.1f);
	b.tint = kOldCast;
	b.box(-12.3f, 2.4f, -10.5f, 10.5f, 4.4f, 7.4f);
	b.loft({ flat(plan(16.6f, 10.4f, -12.0f), 7.0f), flat(plan(17.6f, 11.4f, -12.4f), 7.3f), flat(plan(17.6f, 11.4f, -12.4f), 9.1f), flat(plan(15.9f, 9.6f, -11.0f), 10.8f) });
	b.tint = kPaleCast; // a slab on the roof, and a hatch in it
	b.plate(plan(14.6f, 8.6f, -10.0f), 10.7f, 11.0f, 0.1f);
	b.tint = kGunmetal;
	b.turned({ -6.6f, 0.0f, 10.9f }, { -6.6f, 0.0f, 11.8f }, { { 0.0f, 2.1f }, { 0.4f, 2.1f }, { 0.5f, 1.8f }, { 1.0f, 1.5f } }, 14);
	b.tint = kDarkCast; // joints of the boards it was cast in
	for (float x : { -8.2f, -2.6f, 3.0f })
		for (float s : { -1.0f, 1.0f })
			b.plaque({ x, s * 11.42f, 8.2f }, s > 0.0f ? kAft : kFore, kUp, 0.35f, 1.7f, 0.12f);
	// A trench with walls leads to its door.
	b.tint = kOldCast;
	for (float s : { -1.0f, 1.0f })
	{
		b.box(-18.6f, -12.0f, s * 7.2f - 0.95f, s * 7.2f + 0.95f, -0.8f, 8.0f, 0.18f);
		b.box(-19.4f, -17.4f, s > 0.0f ? 2.1f : -8.15f, s > 0.0f ? 8.15f : -2.1f, -0.8f, 8.0f, 0.18f);
		b.slab({ { -29.7f, -0.8f }, { -19.0f, -0.8f }, { -19.0f, 8.0f }, { -20.2f, 7.8f }, { -29.7f, 1.0f } }, s * 3.0f - 0.9f, s * 3.0f + 0.9f, 0.15f);
	}
	b.tint = kDarkCast;
	b.box(-18.0f, -12.2f, -6.3f, 6.3f, -0.6f, 0.2f);
	b.box(-29.4f, -17.0f, -2.1f, 2.1f, -0.6f, 0.15f);
	door(b, { -12.35f, 0.0f, 0.3f }, kOnBack, 4.4f, 5.8f, { 0.24f, 0.33f, 0.36f, 0.5f, 0.2f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f });
	// The engine's house at its side, and two aerials.
	b.tint = kOldCast;
	b.block({ rectAt(-10.4f, -2.2f, -15.9f, -11.0f, -5.0f), rectAt(-10.4f, -2.2f, -15.9f, -11.0f, 3.6f), rectAt(-10.0f, -2.6f, -14.0f, -11.0f, 5.4f) });
	b.tint = kTrim;
	b.louvre({ -6.3f, -15.95f, 0.8f }, kFore, kUp, 5.4f, 3.6f, 5, 0.3f);
	mast(b, { -5.0f, -12.6f, 5.2f }, 18.4f, 0.34f);
	mast(b, { -8.4f, -12.6f, 5.2f }, 20.6f, 0.34f);

	b.hidden = !b.manned;
	b.tint = kTeam; // their colour round the roof, sacks and wire on it, guns in the slit, the flag
	b.loft({ flat(plan(17.5f, 11.3f, -12.3f), 7.7f), flat(plan(17.95f, 11.75f, -12.7f), 7.75f), flat(plan(17.95f, 11.75f, -12.7f), 8.85f), flat(plan(17.5f, 11.3f, -12.3f), 8.9f) }, false, false);
	bags(b, { 11.8f, -6.0f, 10.9f }, { 11.8f, 6.2f, 10.9f }, 3, 1.1f);
	bags(b, { -9.6f, -6.0f, 10.9f }, { -9.6f, 6.0f, 10.9f }, 3, 1.1f);
	bags(b, { -13.6f, -6.2f, 0.1f }, { -13.6f, -3.0f, 0.1f }, 3, 1.1f);
	bags(b, { -30.8f, -6.0f, 0.0f }, { -30.8f, 6.0f, 0.0f }, 3, 1.1f);
	for (float s : { -7.2f, 7.2f })
		b.mesh({ -7.6f, s, 10.9f }, { 9.6f, s, 10.9f }, 3.2f, true);
	b.tint = kGunmetal;
	for (const V3 &g : { V3{ 0.0f, -2.6f, 0.0f }, V3{ 0.0f, 2.4f, 0.0f }, V3{ -40.0f, -7.2f, 0.0f }, V3{ 40.0f, 7.2f, 0.0f } })
	{
		b.aim({ 13.2f - std::fabs(g.x) * 0.07f, g.y, 5.7f }, 0.0f, g.x);
		b.box(-1.0f, 1.6f, -0.35f, 0.35f, -0.4f, 0.45f, 0.08f);
		b.turned({ 1.4f, 0.0f, 0.0f }, { 6.6f, 0.0f, 0.0f }, { { 0.0f, 0.36f }, { 0.4f, 0.34f }, { 0.41f, 0.18f }, { 0.88f, 0.17f }, { 0.89f, 0.28f }, { 1.0f, 0.28f } }, 8);
	}
	b.level();
	b.tint = kWhiteTin;
	b.turned({ 0.0f, 0.0f, 10.9f }, { 0.0f, 0.0f, 39.5f }, { { 0.0f, 0.8f }, { 0.03f, 0.8f }, { 0.04f, 0.34f }, { 0.97f, 0.24f }, { 0.975f, 0.45f }, { 1.0f, 0.2f } }, 7);
	b.tint = kTeam;
	auto cloth = [](float y, float x, float low, float high) { return Ring{ { x - 0.08f, y, low }, { x + 0.08f, y, low }, { x + 0.08f, y, high }, { x - 0.08f, y, high } }; };
	b.block({ cloth(0.3f, 0.0f, 30.0f, 38.6f), cloth(5.0f, 0.7f, 29.8f, 38.5f), cloth(9.8f, -0.5f, 30.0f, 38.4f), cloth(14.1f, 0.2f, 29.9f, 38.1f) });
	b.hidden = false;
}

// Where warheads are kept: a battered hall with three buried tanks behind it, a rail round its roof.
void atomBunker(Builder &b)
{
	begin(b);
	b.gives(6.0f, 22.0f, 17.0f);
	b.gives(0.0f, -34.0f, 14.0f);
	b.tint = kSandSlab;
	b.plate({ { -47.2f, -57.0f }, { -38.0f, -66.6f }, { 38.0f, -66.6f }, { 47.2f, -57.0f }, { 47.2f, 58.0f }, { 38.0f, 67.4f }, { -38.0f, 67.4f }, { -47.2f, 58.0f } }, -1.6f, 0.7f, 0.4f);
	b.tint = kDarkCast;
	b.plate(rect(-43.0f, 42.0f, -23.0f, 58.6f), 0.6f, 1.5f, 0.3f);
	b.tint = kOldCast;
	b.loft({ rectAt(-41.3f, 40.4f, -21.0f, 56.7f, 1.2f), rectAt(-28.7f, 27.4f, -9.6f, 45.4f, 20.0f), rectAt(-28.2f, 26.9f, -9.1f, 44.9f, 20.9f) }, false);
	b.tint = kDarkCast; // ribs down its slopes
	b.stamps.clear();
	for (float y : { -7.0f, 11.0f, 43.4f })
		b.stamps.push_back({ b.part, { 0.0f, y, 0.0f } });
	for (float s : { -1.0f, 1.0f })
	{
		const float foot = s > 0.0f ? 41.6f : -42.5f, head = s > 0.0f ? 27.5f : -28.8f;
		b.block({ { { foot, -1.0f, 1.2f }, { foot - s * 2.5f, -1.0f, 1.2f }, { foot - s * 2.5f, 1.0f, 1.2f }, { foot, 1.0f, 1.2f } }, { { head + s * 0.8f, -1.0f, 21.3f }, { head - s * 1.7f, -1.0f, 21.3f }, { head - s * 1.7f, 1.0f, 21.3f }, { head + s * 0.8f, 1.0f, 21.3f } } });
	}
	b.use(kPaleCast);
	b.box(-25.6f, 24.4f, -6.6f, 42.4f, 20.8f, 21.2f, 0.08f);
	b.tint = kOldCast; // a parapet, and the shaft it breathes through
	b.frame(-28.4f, 27.1f, -9.3f, 45.1f, 20.8f, 1.8f, 0.9f);
	b.box(-24.6f, -8.8f, 19.8f, 40.0f, 21.0f, 22.6f, 0.3f);
	vent(b, -16.7f, 29.9f, 22.6f, 12.4f, 15.0f, 7);
	// The porch.
	b.tint = kOldCast;
	b.block({ rectAt(30.0f, 43.2f, 18.8f, 43.0f, 0.8f), rectAt(24.0f, 42.6f, 18.8f, 43.0f, 14.2f), rectAt(24.0f, 41.4f, 20.0f, 41.8f, 15.4f) });
	b.tint = kDarkCast;
	b.box(42.6f, 44.4f, 21.2f, 40.6f, 11.6f, 13.2f, 0.2f);
	shutter(b, { 43.0f, 30.9f, 0.9f }, kOnFront, 13.0f, 10.4f, { 0.52f, 0.545f, 0.56f, 0.5f, 0.2f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f });
	const V3 slope = { -13.0f, 0.0f, 18.8f }, back = { 12.6f, 0.0f, 18.8f };
	rays(b, { 33.6f, 3.3f, 11.0f }, kOnFront, slope, 13.4f);
	rays(b, { -34.75f, 29.0f, 11.0f }, kOnBack, back, 13.4f);
	// The tanks, half in the ground.
	b.tint = kOldCast;
	for (float x : { 18.4f, -1.0f, -20.4f })
	{
		b.aim({ x, -9.0f, 0.4f }, 0.0f, -90.0f);
		auto hoop = [](float l, float w, float h) {
			Ring r;
			for (int k = 0; k <= 12; ++k)
			{
				const float a = 3.1415927f * static_cast<float>(k) / 12.0f;
				r.push_back({ l, w * std::cos(a), h * std::pow(std::sin(a) + 1e-6f, 0.85f) });
			}
			return r;
		};
		b.tint = kOldCast;
		b.skin({ hoop(-4.0f, 9.0f, 16.6f), hoop(6.0f, 9.0f, 16.2f), hoop(22.0f, 9.0f, 14.6f), hoop(36.0f, 8.4f, 11.8f), hoop(45.0f, 6.6f, 8.0f), hoop(50.6f, 4.4f, 3.4f) }, true, true, 0.7f);
		b.tint = kDarkCast;
		for (float l : { 7.0f, 20.0f, 33.0f })
		{
			const float w = l > 30.0f ? 8.7f : 9.25f, h = l > 30.0f ? 12.75f : l > 10.0f ? 15.05f : 16.4f;
			b.skin({ hoop(l, w, h), hoop(l + 1.1f, w, h - 0.12f) }, true, true, 0.7f);
		}
		b.tint = kGunmetal;
		b.turned({ 13.0f, 0.0f, 14.6f }, { 13.0f, 0.0f, 17.4f }, { { 0.0f, 1.5f }, { 0.7f, 1.5f }, { 0.72f, 2.0f }, { 1.0f, 1.4f } }, 10);
	}
	b.level();
	// Rails: green round the tanks, red round the roof, with small round signs.
	auto rails = [&](const Line &way, float z, float h, Tint paint, float gap) {
		for (size_t i = 0; i + 1 < way.size(); ++i)
		{
			const V3 from = { way[i].x, way[i].y, z }, to = { way[i + 1].x, way[i + 1].y, z }, d = to - from;
			b.use(paint);
			truss(b, from + kUp * 0.4f, to + kUp * 0.4f, kUp * (h - 0.4f), std::max(static_cast<int>(std::lround(std::sqrt(dot(d, d)) / gap)), 1), 0.32f);
		}
	};
	rails({ { 31.6f, -20.0f }, { 31.6f, -63.0f }, { -33.0f, -63.0f }, { -33.0f, -20.0f } }, 0.7f, 8.0f, kGreenPipe, 7.0f);
	const Line edge = { { 27.0f, -9.2f }, { 27.0f, 45.0f }, { -28.3f, 45.0f }, { -28.3f, -9.2f }, { 27.0f, -9.2f } };
	rails(edge, 21.4f, 5.6f, kRedPipe, 7.0f);
	for (size_t i = 0; i + 1 < edge.size(); ++i)
		for (float t : { 0.25f, 0.75f })
		{
			const V3 a = { edge[i].x, edge[i].y, 24.4f }, d = { edge[i + 1].x - edge[i].x, edge[i + 1].y - edge[i].y, 0.0f }, right = unit(d), out = unit(cross(right, kUp));
			Line disc, inner;
			Builder::arc(disc, 0.0f, 0.0f, 1.9f, 0.0f, 330.0f, 11);
			Builder::arc(inner, 0.0f, 0.0f, 1.25f, 0.0f, 330.0f, 11);
			const V3 at = a + d * t + out * 0.35f;
			b.tint = kWarnYellow;
			b.plaque(at, right, kUp, disc, 0.3f);
			b.tint = kBlack;
			b.plaque(at + out * 0.3f, right, kUp, inner, 0.1f);
		}
	// A cooling tank at its end.
	b.tint = kWhiteTin; b.tint.rust = 0.3f;
	b.turned({ -18.9f, 58.6f, 0.4f }, { -18.9f, 58.6f, 20.6f }, { { 0.0f, 8.2f }, { 0.06f, 8.2f }, { 0.07f, 7.5f }, { 0.84f, 7.5f }, { 1.0f, 4.6f } }, 14);
	b.tint = kTrim;
	for (float z : { 6.0f, 12.0f })
		b.turned({ -18.9f, 58.6f, z }, { -18.9f, 58.6f, z + 0.7f }, { { 0.0f, 7.7f }, { 1.0f, 7.7f } }, 14);
	b.tint = kSteel;
	pipe(b, { { -18.9f, 53.0f, 15.0f }, { -18.9f, 46.4f, 15.0f } }, 1.3f);
	fan(b, { -18.9f, 58.0f, 23.4f }, 3.5f, "FAN01", 3.0f);
}

// Another: slabs leaning on each other, a gate for lorries, two drums let into its flank.
void slabBunker(Builder &b)
{
	begin(b);
	b.gives(4.0f, 4.0f, 14.0f);
	b.gives(-24.0f, 24.0f, 9.0f);
	const Tint cast = { 0.60f, 0.585f, 0.54f, 0.9f, 0.0f, Concrete };
	b.tint = cast;
	// The hall: high in the middle, its flanks sloping to the ground; notched on the right for the drums.
	b.beam({ { -18.6f, 0.0f }, { 32.0f, 0.0f }, { 19.0f, 20.4f }, { 1.0f, 24.4f }, { -18.6f, 21.6f } }, -26.4f, 25.0f, 0.25f);
	for (const P2 &x : { P2{ 19.2f, 25.0f }, P2{ -26.4f, -8.4f } })
		b.beam({ { -32.0f, 0.0f }, { -18.4f, 0.0f }, { -18.4f, 21.6f } }, x.x, x.y, 0.15f);
	b.tint = kPaleCast;
	b.block({ { { -25.8f, -17.6f, 21.7f }, { 24.4f, -17.6f, 21.7f }, { 24.4f, 1.0f, 24.35f }, { -25.8f, 1.0f, 24.35f } }, { { -25.8f, -17.6f, 22.0f }, { 24.4f, -17.6f, 22.0f }, { 24.4f, 1.0f, 24.65f }, { -25.8f, 1.0f, 24.65f } } });
	b.block({ { { -25.8f, 1.0f, 24.35f }, { 24.4f, 1.0f, 24.35f }, { 24.4f, 18.4f, 20.5f }, { -25.8f, 18.4f, 20.5f } }, { { -25.8f, 1.0f, 24.65f }, { 24.4f, 1.0f, 24.65f }, { 24.4f, 18.4f, 20.8f }, { -25.8f, 18.4f, 20.8f } } });
	b.tint = kDarkCast; // ribs over it
	b.stamps.clear();
	for (float x : { -25.6f, -9.0f, 7.8f, 24.0f })
		b.stamps.push_back({ b.part, { x, 0.0f, 0.0f } });
	b.beam({ { -19.0f, 21.4f }, { 1.0f, 24.5f }, { 19.4f, 20.4f }, { 20.0f, 21.2f }, { 1.0f, 25.4f }, { -19.0f, 22.4f } }, -0.9f, 0.9f);
	b.use(cast);
	// The lower wing on the left, with a door.
	b.block({ rectAt(-35.1f, -3.8f, 14.0f, 37.6f, 0.0f), rectAt(-35.1f, -3.8f, 14.0f, 37.6f, 15.6f), rectAt(-34.4f, -4.5f, 14.0f, 24.0f, 20.6f) });
	b.tint = kDarkCast;
	b.box(-35.5f, -3.4f, 36.9f, 38.4f, 14.8f, 16.2f, 0.15f);
	b.tint = cast;
	for (float x : { -34.6f, -4.3f })
		b.box(x - 1.6f, x + 1.6f, 36.6f, 39.4f, 0.0f, 14.9f, 0.2f);
	door(b, { -15.8f, 37.6f, 0.0f }, kOnLeft, 8.0f, 12.0f, { 0.56f, 0.57f, 0.565f, 0.5f, 0.2f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.35f });
	// The gate.
	b.tint = kDarkCast;
	b.box(24.8f, 26.4f, -16.0f, 8.4f, 14.6f, 17.0f, 0.2f);
	for (float y : { -15.4f, 7.8f })
		b.box(24.8f, 26.4f, y - 1.2f, y + 1.2f, 0.0f, 15.0f, 0.2f);
	shutter(b, { 25.05f, -3.8f, 0.0f }, kOnFront, 21.0f, 14.6f, { 0.62f, 0.88f, 0.89f, 0.6f, 0.0f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f });
	b.tint = kHazard;
	b.box(25.4f, 26.0f, -14.0f, 6.4f, 0.1f, 3.2f, 0.08f);
	rays(b, { 25.05f, 13.6f, 8.6f }, kOnFront, kUp, 6.8f);
	rays(b, { 0.0f, -6.0f, 23.65f }, kLeft, V3{ -1.0f, 0.0f, 0.0f }, 10.0f);
	// The drums, and pipes that join them to the hall.
	for (float x : { 13.2f, -2.6f })
	{
		b.tint = { 0.34f, 0.36f, 0.27f, 0.6f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.45f };
		b.turned({ x, -29.0f, 0.0f }, { x, -29.0f, 17.6f }, { { 0.0f, 5.2f }, { 0.04f, 5.5f }, { 0.96f, 5.5f }, { 1.0f, 5.0f } }, 16);
		b.tint = kTrim; b.tint.rust = 0.4f;
		for (float z : { 3.6f, 8.6f, 13.6f })
			b.turned({ x, -29.0f, z }, { x, -29.0f, z + 0.8f }, { { 0.0f, 5.75f }, { 1.0f, 5.75f } }, 16);
		b.tint = kBlack;
		b.turned({ x, -29.0f, 17.4f }, { x, -29.0f, 17.8f }, { { 0.0f, 4.6f }, { 1.0f, 4.5f } }, 16);
		b.tint = kSteel;
		pipe(b, { { x, -29.0f, 17.6f }, { x, -29.0f, 20.2f }, { x, -18.0f, 20.2f } }, 0.95f);
	}
	b.tint = kDarkCast;
	b.box(-8.4f, 19.2f, -34.6f, -18.4f, -0.6f, 0.5f, 0.15f);
	b.tint = kSteel; // two pipes behind
	for (float y : { 11.0f, 5.4f })
	{
		pipe(b, { { -26.0f, y, 9.6f }, { -31.6f, y, 9.6f }, { -31.6f, y, 5.2f } }, 1.15f);
		b.turned({ -31.6f, y, 5.4f }, { -31.6f, y, 4.0f }, { { 0.0f, 1.15f }, { 0.4f, 1.7f }, { 1.0f, 1.8f } }, 10, false);
	}
}

// ---- an old farm truck --------------------------------------------------------------------------

// Round wings and a long bonnet, planks round its bed. scrap: the same a little larger, black with a red
// bed, and what somebody threw away on it.
void farmTruck(Builder &b, bool scrap)
{
	const float grow = scrap ? 1.07f : 1.0f;
	const bool hit = b.wear != Whole; // planks are gone
	if (scrap)
		b.fit = [=](V3 p) { return p * grow; };
	b.plates = 3.0f;
	const Tint paint = scrap ? Tint{ 0.13f, 0.135f, 0.145f, 0.45f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.42f } : Tint{ 0.33f, 0.25f, 0.215f, 0.6f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.62f };
	const Tint chrome = { 0.60f, 0.59f, 0.57f, 0.35f, 0.7f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.35f }, bed = scrap ? Tint{ 0.52f, 0.17f, 0.12f, 0.7f, 0.0f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f } : Tint{ 0.30f, 0.20f, 0.135f, 0.85f, 0.0f, Wood }, frame = { 0.13f, 0.12f, 0.11f, 0.8f, 0.2f };
	b.on("HULL", "CHASSIS|CHASSIS01");
	b.use(frame, true);
	b.box(-14.6f, 14.4f, 1.6f, 2.5f, 3.1f, 4.5f, 0.08f);
	b.use(frame);
	for (float x : { 9.85f, -8.25f })
		b.rod({ x, -5.4f, 2.55f }, { x, 5.4f, 2.55f }, 0.42f, 8);
	b.turned({ -8.25f, 0.0f, 1.7f }, { -8.25f, 0.0f, 3.5f }, { { 0.0f, 0.5f }, { 0.3f, 1.05f }, { 0.7f, 1.05f }, { 1.0f, 0.5f } }, 10);
	// The bonnet, round on top, narrower at the nose.
	auto section = [](float x, float w, float low, float top) {
		return Ring{ { x, -w, low }, { x, w, low }, { x, w, top - 1.7f }, { x, w * 0.88f, top - 0.75f }, { x, w * 0.55f, top - 0.14f }, { x, 0.0f, top }, { x, -w * 0.55f, top - 0.14f }, { x, -w * 0.88f, top - 0.75f }, { x, -w, top - 1.7f } };
	};
	b.use(paint);
	b.skin({ section(7.2f, 4.3f, 4.2f, 9.5f), section(10.6f, 3.9f, 4.2f, 9.2f), section(13.9f, 3.1f, 4.2f, 8.5f), section(14.8f, 2.7f, 4.4f, 7.7f) }, true, true, 0.7f);
	b.use(chrome); // a rib along it, bars down its face
	b.block({ { { 7.6f, -0.12f, 9.3f }, { 7.6f, 0.12f, 9.3f }, { 7.6f, 0.12f, 9.72f }, { 7.6f, -0.12f, 9.72f } }, { { 14.2f, -0.12f, 8.1f }, { 14.2f, 0.12f, 8.1f }, { 14.2f, 0.12f, 8.6f }, { 14.2f, -0.12f, 8.6f } } });
	b.use(kGrille);
	b.plaque({ 14.8f, 0.0f, 5.9f }, kOnFront, kUp, 4.4f, 2.7f, 0.08f);
	b.use(chrome);
	b.stamps.clear();
	for (int i = -3; i <= 3; ++i)
		b.stamps.push_back({ b.part, b.turnedTo({ 0.0f, 0.62f * static_cast<float>(i), 0.0f }) });
	b.box(14.8f, 15.1f, -0.13f, 0.13f, 4.6f, 7.2f, 0.04f);
	b.use(chrome); // the bumper
	b.beam({ { -7.3f, 2.8f }, { 7.3f, 2.8f }, { 7.3f, 4.2f }, { -7.3f, 4.2f } }, 15.3f, 15.95f, 0.14f);
	b.use(frame, true);
	b.box(13.6f, 15.4f, 1.8f, 2.4f, 3.2f, 3.9f);
	// Wings over the front wheels, running out into the step.
	b.use(paint, true);
	Line wing;
	Builder::arc(wing, 9.85f, 2.7f, 3.15f, 8.0f, 172.0f, 9);
	std::reverse(wing.begin(), wing.end());
	Line outer;
	Builder::arc(outer, 9.95f, 2.7f, 4.35f, 6.0f, 174.0f, 11);
	Line whole = outer;
	whole.insert(whole.end(), wing.begin(), wing.end());
	b.slab(whole, 3.4f, 7.1f, 0.22f);
	b.box(3.4f, 6.4f, 4.6f, 7.0f, 2.6f, 3.2f, 0.1f);
	b.use(chrome, true); // lamps on them
	b.turned({ 12.2f, 4.9f, 7.5f }, { 14.5f, 4.9f, 7.4f }, { { 0.0f, 0.2f }, { 0.35f, 0.66f }, { 0.85f, 0.86f }, { 1.0f, 0.86f } }, 12);
	b.use(kLamp, true);
	b.turned({ 14.45f, 4.9f, 7.4f }, { 14.7f, 4.9f, 7.4f }, { { 0.0f, 0.74f }, { 1.0f, 0.6f } }, 12);
	b.use(kRed, true);
	b.box(-15.95f, -15.7f, 5.4f, 6.4f, 5.0f, 5.8f, 0.05f);
	// The cab.
	b.use(paint);
	b.block({ rectAt(3.3f, 7.9f, -5.7f, 5.7f, 3.4f), rectAt(3.3f, 8.0f, -5.8f, 5.8f, 9.4f) });
	b.block({ rectAt(3.3f, 7.9f, -5.7f, 5.7f, 9.35f), rectAt(3.5f, 6.9f, -5.0f, 5.0f, 12.0f), rectAt(3.9f, 6.3f, -4.3f, 4.3f, 12.7f) });
	b.use(kGlass);
	const V3 rake = unit(V3{ -1.0f, 0.0f, 2.6f });
	for (float s : { -1.0f, 1.0f })
		b.plaque({ 7.42f, s * 2.45f, 10.65f }, kOnFront, rake, 4.3f, 2.0f, 0.1f);
	b.plaque({ 3.4f, 0.0f, 10.6f }, kOnBack, kUp, 5.6f, 1.5f, 0.1f);
	b.use(kGlass, true);
	const V3 in = unit(V3{ 0.0f, -0.7f, 2.65f });
	b.plaque({ 5.5f, 5.4f, 10.6f }, kOnLeft, in, 2.7f, 1.9f, 0.1f);
	b.use(chrome, true);
	b.plaque({ 4.3f, 5.8f, 8.5f }, kOnLeft, kUp, 0.7f, 0.22f, 0.25f);
	b.rod({ 7.9f, 5.7f, 9.6f }, { 8.3f, 6.9f, 10.6f }, 0.1f, 5);
	b.box(8.1f, 8.5f, 6.4f, 7.5f, 10.0f, 11.8f, 0.06f);
	// The bed.
	b.use(bed);
	b.box(-16.0f, 3.1f, -7.7f, 7.7f, 5.7f, 7.2f, 0.12f);
	b.use({ 0.42f, 0.455f, 0.475f, 0.55f, 0.4f, Sheet, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f });
	b.box(-15.5f, 2.6f, -6.9f, 6.9f, 7.15f, 7.4f);
	b.use(frame, true); // flaps behind the wheels, a rail under the floor
	b.box(-12.3f, -12.0f, 4.9f, 7.3f, 1.4f, 5.7f, 0.05f);
	b.box(-15.4f, 2.8f, 3.0f, 3.7f, 4.4f, 5.8f);
	const Tint planks[3] = { { 0.36f, 0.245f, 0.18f, 0.9f, 0.0f, Wood }, { 0.27f, 0.18f, 0.135f, 0.9f, 0.0f, Wood }, { 0.41f, 0.30f, 0.23f, 0.9f, 0.0f, Wood } };
	for (int kind = 0; kind < 3; ++kind)
	{
		const float top = 12.9f - 0.45f * static_cast<float>((kind * 2) % 3);
		b.use(planks[kind]);
		b.stamps.clear();
		for (int i = kind; i < 13; i += 3)
			for (float side : { -1.0f, 1.0f })
				if (!hit || (i * 5 + (side > 0.0f ? 2 : 0)) % 7 > 2)
					b.stamps.push_back({ b.part, { -14.8f + 1.4f * static_cast<float>(i), side * 7.15f, 0.0f } });
		b.box(-0.6f, 0.6f, -0.16f, 0.16f, 7.1f, top, 0.05f);
		b.use(planks[kind]);
		b.stamps.clear();
		for (int i = kind; i < 10; i += 3)
			b.stamps.push_back({ b.part, { 0.0f, -6.2f + 1.38f * static_cast<float>(i), 0.0f } });
		b.box(2.5f, 2.85f, -0.6f, 0.6f, 7.1f, top, 0.05f);
	}
	b.use(planks[2], true);
	for (float z : { 8.4f, 11.6f })
		b.box(-15.5f, 2.9f, 7.3f, 7.65f, z, z + 0.75f, 0.06f);
	b.block({ { { -1.4f, 7.6f, 8.6f }, { -0.5f, 7.6f, 8.6f }, { -0.5f, 7.85f, 8.6f }, { -1.4f, 7.85f, 8.6f } }, { { -6.9f, 7.6f, 12.0f }, { -6.0f, 7.6f, 12.0f }, { -6.0f, 7.85f, 12.0f }, { -6.9f, 7.85f, 12.0f } } });
	b.block({ { { -8.0f, 7.6f, 8.6f }, { -7.1f, 7.6f, 8.6f }, { -7.1f, 7.85f, 8.6f }, { -8.0f, 7.85f, 8.6f } }, { { -13.5f, 7.6f, 12.0f }, { -12.6f, 7.6f, 12.0f }, { -12.6f, 7.85f, 12.0f }, { -13.5f, 7.85f, 12.0f } } });
	b.use(planks[2]);
	for (float z : { 8.4f, 11.6f })
		b.box(2.85f, 3.15f, -7.3f, 7.3f, z, z + 0.75f, 0.06f);
	b.use(frame, true); // irons that hold the sides
	for (float x : { -15.4f, -9.2f, -3.0f, 2.6f })
		b.box(x - 0.18f, x + 0.18f, 7.65f, 7.9f, 5.9f, 12.6f);

	b.on("WHEELS", "WHEELS|WHEELS01|CHASSIS|CHASSIS01");
	std::vector<Stamp> all;
	for (float x : { 9.85f, -8.25f })
		for (float side : { 1.0f, -1.0f })
			all.push_back({ b.part, { x, side * 7.0f, 2.55f }, side < 0.0f });
	b.stamps = all;
	b.tyre({ 0.0f, 0.0f, 0.0f }, 2.55f, 1.9f, 14, { 0.62f, 0.60f, 0.56f, 0.5f, 0.3f });

	if (scrap)
	{
		b.on("LOAD", "TRASH|TRASH01|CHASSIS|CHASSIS01");
		b.tint = { 0.66f, 0.17f, 0.13f, 0.5f, 0.0f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.25f }; // a shop's sign
		b.aim({ -2.4f, 1.6f, 11.2f }, 14.0f, 4.0f);
		b.box(-4.0f, 4.0f, -4.6f, 4.6f, -0.35f, 0.35f, 0.1f);
		b.tint = kWhite;
		b.stencil({ 0.0f, 0.0f, 0.37f }, kRight, kFore, 3.0f, "SALE");
		b.tint = { 0.44f, 0.33f, 0.21f, 0.9f, 0.0f, Wood }; // boxes under it
		b.level();
		b.box(-5.6f, 0.4f, -2.6f, 4.6f, 7.4f, 10.0f, 0.1f);
		b.tint = kSteel; // a cage, and a lamp post that sticks out behind
		const V3 c[4] = { { -14.4f, -6.0f, 7.5f }, { -7.0f, -6.0f, 7.5f }, { -7.0f, 1.2f, 7.5f }, { -14.4f, 1.2f, 7.5f } };
		for (int i = 0; i < 4; ++i)
		{
			const V3 p = c[i], q = c[(i + 1) % 4];
			b.tint = kSteel;
			bar(b, p, p + kUp * 7.0f, 0.2f);
			for (float z : { 0.1f, 3.5f, 7.0f })
				bar(b, p + kUp * z, q + kUp * z, 0.17f);
			b.stamps.clear();
			for (int k = 1; k < 9; ++k)
				b.stamps.push_back({ b.part, (q - p) * (static_cast<float>(k) / 9.0f) });
			bar(b, p, p + kUp * 7.0f, 0.09f);
			b.stamps = { { b.part } };
		}
		for (int k = 1; k < 9; ++k)
			bar(b, { -14.4f + 0.82f * static_cast<float>(k), -6.0f, 14.5f }, { -14.4f + 0.82f * static_cast<float>(k), 1.2f, 14.5f }, 0.1f);
		b.tint = { 0.52f, 0.56f, 0.58f, 0.45f, 0.5f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f };
		b.turned({ -4.4f, 5.6f, 8.2f }, { -19.6f, 3.4f, 7.9f }, { { 0.0f, 0.5f }, { 0.9f, 0.42f }, { 0.91f, 0.75f }, { 1.0f, 0.75f } }, 10);
	}
	b.fit = nullptr;
}
void farmTruckBrown(Builder &b) { farmTruck(b, false); }
void farmTruckBlack(Builder &b) { farmTruck(b, true); }
}

const std::vector<Design> &designsNeutralField()
{
	static const std::vector<Design> s_designs = {
		bright(1.45f, { "cbbunker01", {}, {}, {}, hillBunker, false, true, 2048u }),
		bright(1.20f, { "cbnukebunk2", {}, {}, {}, atomBunker, false, true, 4096u }),
		bright(1.12f, { "cbnukebunk", {}, {}, {}, slabBunker, false, true, 2048u }),
		bright(1.20f, { "cvtruck", {}, { "cvtruck_d" }, {}, farmTruckBrown }),
		bright(1.35f, { "cvtruck02", {}, { "cvtruck02_d" }, {}, farmTruckBlack }),
	};
	return s_designs;
}

}
}
}
