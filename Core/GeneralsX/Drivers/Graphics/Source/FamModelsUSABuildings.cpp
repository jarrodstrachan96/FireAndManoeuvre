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

// FILE: FamModelsUSABuildings.cpp ///////////////////////////////////////////////
// Fire & Manoeuvre: the USA's structures; see FamModel.h. A field base put up by engineers: pale
// ribbed boards on cast feet, a band in the team's colour under every roof, the roof's edges
// covered by bowed tin on trusses, felt and machines between them, all on worn slabs.
/////////////////////////////////////////////////////////////////////////////////

// GeneralsX @feature Jarrod Strachan 23/12/2026 New models: the USA's structures.
#include "FamModelKitBuildings.h"

namespace GeneralsX
{
namespace Graphics
{
namespace FamModel
{
namespace
{

void commandCenter(Builder &b)
{
	begin(b);
	b.gives(-24.0f, -30.0f, 21.0f);
	b.gives(4.0f, 2.0f, 17.0f);
	b.gives(-18.0f, 38.0f, 15.0f);
	const float g = 1.0f;
	b.tint = kSlab;
	b.plate({ { -54.0f, -65.0f }, { 42.0f, -65.0f }, { 42.0f, -38.0f }, { 42.0f, 16.0f }, { 42.0f, 64.5f }, { -54.0f, 64.5f } }, 0.0f, g, 0.25f);
	b.plate(rect(41.5f, 54.0f, -37.5f, 15.5f), 0.0f, g + 0.02f, 0.25f);
	// Markings, the way in, the stars before the door.
	b.tint = kPath;
	b.plate(rect(36.5f, 53.5f, -17.0f, -3.0f), g, g + 0.35f, 0.12f);
	b.tint = kDarkLine;
	for (float y : { -5.5f, -10.0f, -14.5f })
		b.star(41.5f, y, g + 0.45f, 1.9f);
	b.tint = kTarmac;
	b.plate(rect(5.0f, 41.5f, 23.5f, 44.5f), g, g + 0.2f, 0.08f);
	b.tint = kYellowLine;
	for (float y : { 47.0f, 18.6f })
		stripe(b, 12.0f, 35.5f, y - 0.8f, y + 0.8f, g + 0.1f);
	outline(b, -31.0f, -8.0f, 49.0f, 62.0f, g + 0.1f, 0.9f);
	hatching(b, 15.4f, 19.0f, -59.0f, -37.0f, g + 0.1f, 1.4f);
	stripe(b, 2.8f, 3.8f, -62.8f, -33.0f, g + 0.1f);
	stripe(b, -19.0f, 2.8f, -62.8f, -61.8f, g + 0.1f);
	stripe(b, -50.2f, -49.2f, -57.0f, -30.0f, g + 0.1f);
	b.tint = kDarkLine;
	for (float y : { 25.0f, 40.5f })
		hatching(b, 6.0f, 40.0f, y, y + 2.6f, g + 0.3f, 0.45f);

	// The main hall.
	hall(b, -43.0f, 29.0f, -30.5f, 9.0f, g, 21.6f);
	for (int side = 0; side < 2; ++side)
		bow(b, -42.0f, 27.5f, side ? -30.0f : 8.5f, side ? -22.0f : 0.5f, 23.4f, 5.2f, 8);
	b.tint = kTrim;
	b.frame(-42.5f, 28.5f, -21.8f, 0.3f, 22.9f, 0.9f, 1.0f);
	b.tint = kTin; b.tint.kind = Smooth;
	truss(b, { 28.2f, -21.0f, 23.6f }, { 28.2f, -0.5f, 23.6f }, { 0.0f, 0.0f, 4.4f }, 6);
	truss(b, { -42.2f, -21.0f, 23.6f }, { -42.2f, -0.5f, 23.6f }, { 0.0f, 0.0f, 4.4f }, 6);
	windows(b, { -43.0f, -1.0f, 13.0f }, kOnBack, { 0.0f, -8.0f, 0.0f }, 4);
	windows(b, { 24.0f, 9.0f, 13.0f }, kOnLeft, { -9.0f, 0.0f, 0.0f }, 3);
	windows(b, { 1.0f, -30.5f, 13.0f }, kFore, { 9.0f, 0.0f, 0.0f }, 3);
	fan(b, { -9.89f, -4.83f, 28.0f }, 3.0f, "FAN01", 4.9f);
	fan(b, { -23.74f, -4.83f, 28.0f }, 3.0f, "FAN03", 4.6f);
	vent(b, 19.0f, -7.0f, 23.0f, 4.8f, 4.8f);
	vent(b, 12.0f, -6.0f, 23.0f, 3.2f, 3.6f, 4);
	b.tint = kWhiteTin;
	for (int i = 0; i < 6; ++i)
		b.box(-28.0f + 6.2f * static_cast<float>(i), -22.2f + 6.2f * static_cast<float>(i), -19.0f, -16.0f, 23.2f, 26.2f, 0.25f);
	cooler(b, -38.0f, -28.0f, -21.0f, -11.0f, 22.8f, 6.8f);
	mast(b, { -35.5f, -13.5f, 29.6f }, 21.5f);
	mast(b, { -30.5f, -18.5f, 29.6f }, 15.0f);
	mast(b, { -12.0f, -19.5f, 23.0f }, 18.0f);
	ladder(b, { -16.5f, 11.2f, g }, { -16.5f, 11.2f, 25.5f }, kOnLeft);
	ladder(b, { -16.5f, 11.2f, 25.5f }, { -16.5f, 5.5f, 29.4f }, kOnLeft);

	// Its porch: steel, between two short bows.
	b.tint = kStone;
	b.box(29.5f, 35.5f, -26.0f, 4.0f, g, 22.6f, 0.3f);
	b.tint = kCast;
	b.loft({ rectAt(28.0f, 37.2f, -27.6f, 5.6f, g - 0.3f), rectAt(28.0f, 36.8f, -27.2f, 5.2f, g + 2.8f), rectAt(28.0f, 36.0f, -26.4f, 4.4f, g + 3.3f) }, false);
	for (int side = 0; side < 2; ++side)
	{
		const float y = side ? -25.8f : 3.8f, in = side ? 5.6f : -5.6f;
		bow(b, 29.0f, 35.6f, y, y + in, 22.6f, 5.0f, 1);
		b.tint = kStone;
		b.box(35.4f, 37.0f, std::min(y, y + in), std::max(y, y + in), g + 3.0f, 21.5f, 0.35f);
		b.louvre({ 37.0f, y + in * 0.5f, 16.5f }, kOnFront, kUp, 2.6f, 3.0f, 4, 0.18f);
		lit(b, { 37.05f, y + in * 0.5f, 11.5f }, kOnFront, kUp, 2.2f, 1.0f);
		b.tint = kFelt;
		vent(b, 32.4f, side ? -14.6f : -8.0f, 22.7f, 2.4f, 2.6f, 4);
	}
	door(b, { 35.5f, -14.2f, g + 0.4f }, kOnFront, 5.6f, 13.0f);
	door(b, { 35.5f, -7.8f, g + 0.4f }, kOnFront, 5.6f, 13.0f);
	b.tint = kHazard;
	b.plaque({ 35.5f, -11.0f, g + 1.4f }, kOnFront, kUp, 13.0f, 0.8f, 1.0f);

	// The hangar and the way over it.
	vault(b, -38.5f, 2.0f, 34.0f, 14.3f, g, 22.3f, 5, kDarkTin);
	arch(b, 1.0f, 6.0f, 34.0f, 14.3f, g, 22.4f, 2.6f);
	arch(b, -43.0f, -38.0f, 34.0f, 14.3f, g, 22.4f, 2.6f);
	b.tint = kBore; // (the door itself moves: garageDoor)
	b.plaque({ 2.0f, 34.0f, 10.0f }, kOnFront, kUp, 25.0f, 18.0f, 0.12f);
	shutter(b, { -38.6f, 34.0f, g }, kOnBack, 22.0f, 17.0f, kWhiteTin);
	b.tint = kDarkTin;
	{
		const V3 up = unit({ 0.0f, -0.55f, 1.0f });
		b.badge({ -18.3f, 47.4f, 14.0f }, kOnLeft, up, 7.6f);
	}
	b.tint = kIron;
	b.box(-43.0f, 6.0f, 33.0f, 33.6f, 25.6f, 26.4f);
	b.box(-43.0f, 6.0f, 37.0f, 37.6f, 25.6f, 26.4f);
	b.grating({ -43.0f, 33.2f, 26.45f }, { 6.0f, 33.2f, 26.45f }, { 6.0f, 37.4f, 26.45f }, { -43.0f, 37.4f, 26.45f });
	railing(b, { -42.8f, 33.3f, 26.4f }, { 5.8f, 33.3f, 26.4f }, 4.2f, 6);
	railing(b, { -42.8f, 37.3f, 26.4f }, { 5.8f, 37.3f, 26.4f }, 4.2f, 6);
	b.tint = kIron;
	for (float x : { -21.8f, -31.4f })
		b.box(x - 0.35f, x + 0.35f, 9.0f, 22.5f, 21.0f, 22.0f);
	b.grating({ -32.0f, 9.8f, 22.1f }, { -21.0f, 9.8f, 22.1f }, { -21.0f, 22.0f, 22.1f }, { -32.0f, 22.0f, 22.1f });
	cooler(b, -31.5f, -21.5f, 11.0f, 19.0f, g, 10.0f);

	// The annex.
	hall(b, -40.5f, -10.0f, -55.5f, -31.0f, g, 16.6f, 2.8f, false);
	window(b, { -10.0f, -52.0f, 10.0f }, kOnFront);
	window(b, { -10.0f, -36.5f, 10.0f }, kOnFront);
	window(b, { -34.0f, -55.5f, 10.0f }, kFore);
	door(b, { -40.5f, -43.0f, g + 0.4f }, kOnBack, 4.4f, 9.6f);
	b.badge({ -25.0f, -55.5f, 10.5f }, kFore, kUp, 4.6f);
	cooler(b, -22.0f, -11.0f, -45.5f, -37.0f, 17.0f, 5.4f);
	cooler(b, -30.5f, -22.4f, -47.0f, -35.0f, 17.0f, 7.0f);
	mast(b, { -26.0f, -38.5f, 24.0f }, 27.0f);
	mast(b, { -26.0f, -43.0f, 24.0f }, 14.0f);

	// The pit the radar rises from when there is one.
	b.tint = kCast;
	{
		auto ring = [&](float grow, float z) { return rectAt(20.5f - grow, 39.5f + grow, -58.5f - grow, -40.0f + grow, z); };
		b.loft({ ring(0.0f, g), ring(-1.6f, 8.4f), ring(-3.2f, 8.4f), ring(-4.6f, g + 0.4f) }, false);
		b.tint = kTarmac;
		++b.shape;
		b.face(ring(-4.6f, g + 0.4f));
		ladder(b, { 19.6f, -49.0f, g }, { 21.7f, -49.0f, 8.8f }, kOnBack);
	}
	// The sign and the flag before the house.
	b.tint = kCast;
	b.slab({ { 44.5f, g }, { 52.5f, g }, { 52.0f, g + 0.8f }, { 45.2f, 11.6f }, { 44.5f, 11.6f } }, -35.0f, -22.0f, 0.3f);
	emblem(b, { 48.75f, -28.5f, 6.5f }, kLeft, { -6.8f, 0.0f, 10.8f }, 5.2f);
	b.tint = kCast;
	b.loft({ rectAt(10.0f, 20.0f, 52.5f, 62.0f, g), rectAt(12.8f, 18.0f, 55.0f, 60.0f, 8.4f) }, false);
	{
		const float at[4] = { 17.2f, 19.6f, 23.4f, 27.4f };
		const float back[4] = { at[0] - 3.0f, at[1] - 0.4f, at[2], at[3] };
		static const char *const joint[3] = { "HOUSECOLOR04", "HOUSECOLOR05", "HOUSECOLOR06" };
		flag(b, 14.4f, 57.5f, 8.2f, 51.0f, 42.2f, 49.8f, back, joint);
	}
	// Girders left over from building it.
	b.tint = kRust;
	bar(b, { -52.5f, -10.0f, g + 0.6f }, { -44.4f, -7.5f, 8.5f }, 0.6f);
	bar(b, { -52.5f, -3.0f, g + 0.6f }, { -44.4f, -5.0f, 7.8f }, 0.6f);
	bar(b, { -46.5f, -12.0f, g + 0.8f }, { -49.2f, -26.5f, g + 0.8f }, 0.8f);
	fence(b, { { 2.6f, 64.0f }, { -53.5f, 64.0f }, { -53.5f, -64.5f }, { -24.0f, -64.5f } }, g);
}


// A roof of slats on two posts before a door, falling away from the wall. At the door's foot.
void canopy(Builder &b, V3 at, V3 right, float w, float out, float z0, float z1)
{
	right = unit(right);
	const V3 away = unit(cross(right, kUp)), r = right * (w * 0.5f), up = { 0.0f, 0.0f, 0.55f };
	b.tint = { 0.33f, 0.345f, 0.235f, 0.8f, 0.0f, Wood };
	const V3 a = at + kUp * z1, c = at + away * out + kUp * z0;
	b.block({ { a - r, a + r, c + r, c - r }, { a - r + up, a + r + up, c + r + up, c - r + up } });
	b.tint = kTrim;
	for (float side : { -0.88f, 0.88f })
	{
		bar(b, c + r * side - away * 0.6f - kUp * z0, c + r * side - away * 0.6f, 0.32f);
		bar(b, a + r * side - kUp * 3.0f, c + r * side - away * 1.0f, 0.2f);
	}
	bar(b, c - r - away * 0.6f - kUp * 0.3f, c + r - away * 0.6f - kUp * 0.3f, 0.28f);
}
// Drawn by us in the frame that has x along the world's y, about a point.
void crosswise(Builder &b, V3 at) { b.aim(at, 0.0f, 90.0f); }

void hut(Builder &b, float x0, float x1, float y0, float y1, float g)
{
	hall(b, x0, x1, y0, y1, g, 16.8f, 3.6f);
	bow(b, x0 + 0.5f, x1 - 0.5f, y1 + 0.3f, y1 - 5.0f, 18.8f, 3.4f, 7);
	bow(b, x0 + 0.5f, x1 - 0.5f, y0 - 0.3f, y0 + 5.0f, 18.8f, 3.4f, 7);
	b.tint = kSteel;
	for (float x : { x0 + 0.5f, x1 - 0.5f })
		truss(b, { x, y0 + 5.0f, 19.0f }, { x, y1 - 5.0f, 19.0f }, { 0.0f, 0.0f, 2.8f }, 4, 0.18f);
	// A gutter pipe down one end.
	b.tint = kDoor;
	const float mid = (y0 + y1) * 0.5f;
	pipe(b, { { x1 + 0.6f, mid - 6.0f, 15.6f }, { x1 + 0.6f, mid + 7.5f, 14.4f }, { x1 + 0.6f, mid + 7.5f, 3.2f } }, 0.4f, 6);
}

void barracks(Builder &b)
{
	begin(b);
	b.gives(20.0f, 28.0f, 17.0f);
	b.gives(-34.0f, 20.0f, 15.0f);
	b.gives(-18.0f, -27.0f, 17.0f);
	const float g = 0.8f;
	b.tint = kSlab;
	b.plate(rect(-55.0f, 55.0f, -44.0f, 44.0f), 0.0f, g, 0.25f);
	b.tint = kPath;
	b.plates = 0.72f;
	b.plate(rect(-32.0f, 54.8f, -2.7f, 3.5f), g, g + 0.3f, 0.1f);
	b.plate(rect(-2.4f, 5.2f, -43.8f, -2.7f), g, g + 0.3f, 0.1f);
	b.plate(rect(-17.5f, -10.0f, -7.0f, -2.7f), g, g + 0.3f, 0.1f);
	b.plate(rect(-17.5f, -10.0f, 3.5f, 8.0f), g, g + 0.3f, 0.1f);
	b.plate(rect(15.6f, 24.0f, 3.5f, 8.0f), g, g + 0.3f, 0.1f);
	b.plates = 1.25f;
	b.tint = kTarmac;
	b.plate(rect(19.0f, 41.0f, -17.4f, -9.2f), g, g + 0.15f, 0.06f);
	b.tint = kYellowLine;
	outline(b, 17.5f, 42.5f, -18.9f, -7.7f, g + 0.1f, 0.6f);

	hut(b, 6.8f, 46.0f, 14.8f, 34.4f, g);
	hut(b, -43.6f, -4.4f, 14.8f, 34.4f, g);
	hut(b, -43.6f, -4.4f, -33.8f, -14.2f, g);
	windows(b, { 41.0f, 34.4f, 11.0f }, kOnLeft, { -9.6f, 0.0f, 0.0f }, 4);
	windows(b, { -9.6f, 34.4f, 11.0f }, kOnLeft, { -9.6f, 0.0f, 0.0f }, 4);
	windows(b, { -38.4f, -33.8f, 11.0f }, kFore, { 9.6f, 0.0f, 0.0f }, 4);
	windows(b, { -43.6f, 29.0f, 11.0f }, kOnBack, { 0.0f, -8.5f, 0.0f }, 2);
	windows(b, { -43.6f, -19.5f, 11.0f }, kOnBack, { 0.0f, -8.5f, 0.0f }, 2);
	windows(b, { 35.0f, 14.8f, 11.0f }, kFore, { 6.0f, 0.0f, 0.0f }, 2);
	windows(b, { 10.0f, 14.8f, 11.0f }, kFore, { 1.0f, 0.0f, 0.0f }, 1);
	windows(b, { -28.0f, 14.8f, 11.0f }, kFore, { 1.0f, 0.0f, 0.0f }, 1);
	windows(b, { -28.0f, -14.2f, 11.0f }, kOnLeft, { 1.0f, 0.0f, 0.0f }, 1);
	for (float x : { 19.8f, -13.9f })
	{
		door(b, { x, 14.8f, g + 0.3f }, kFore, 4.4f, 9.0f);
		canopy(b, { x, 14.8f, g }, kFore, 9.4f, 6.6f, 11.4f, 14.8f);
	}
	door(b, { -13.9f, -14.2f, g + 0.3f }, kOnLeft, 4.4f, 9.0f);
	canopy(b, { -13.9f, -14.2f, g }, kOnLeft, 9.4f, 6.6f, 11.4f, 14.8f);
	// What stands on the roofs.
	fan(b, { 41.4f, 25.5f, 22.0f }, 2.0f, "FAN11", 3.4f);
	fan(b, { -39.6f, 25.3f, 22.0f }, 2.0f, "FAN10", 3.4f);
	fan(b, { -10.7f, -24.4f, 22.0f }, 2.0f, "FAN09", 3.4f);
	vent(b, 23.5f, 24.3f, 18.8f, 8.6f, 4.6f, 5);
	vent(b, 12.0f, 26.6f, 18.8f, 3.0f, 3.4f, 4);
	vent(b, -10.6f, 26.8f, 18.8f, 3.0f, 3.4f, 4);
	b.tint = kWhiteTin;
	for (int i = 0; i < 6; ++i)
		b.box(-40.0f + 4.0f * static_cast<float>(i), -36.3f + 4.0f * static_cast<float>(i), 20.6f, 22.8f, 18.8f, 20.8f, 0.2f);
	for (int i = 0; i < 2; ++i)
		b.box(-30.0f + 3.6f * static_cast<float>(i), -26.8f + 3.6f * static_cast<float>(i), 26.8f, 29.0f, 18.8f, 20.6f, 0.2f);
	for (int i = 0; i < 5; ++i)
		b.box(-33.0f + 4.0f * static_cast<float>(i), -29.3f + 4.0f * static_cast<float>(i), -25.4f, -23.4f, 18.8f, 20.8f, 0.2f);
	cooler(b, -36.2f, -33.0f, -26.0f, -22.8f, 18.8f, 2.6f);
	cooler(b, -42.0f, -38.8f, -26.6f, -23.4f, 18.8f, 2.6f);
	// The covered way between the two at the back.
	b.tint = kTrim;
	for (float x : { -40.4f, -33.2f })
	{
		b.box(x - 0.4f, x + 0.4f, -14.2f, 14.8f, 11.4f, 12.3f);
		for (float y : { -11.0f, -4.6f, 1.8f, 8.2f })
			bar(b, { x, y, g }, { x, y, 11.6f }, 0.34f);
	}
	for (float y : { -12.6f, -6.2f, 0.2f, 6.6f, 13.0f })
		b.box(-40.6f, -33.0f, y - 0.35f, y + 0.35f, 12.0f, 13.0f);
	b.tint = kFelt;
	b.box(-40.2f, -33.4f, -13.8f, 14.4f, 12.2f, 12.6f);
	door(b, { -36.8f, 14.8f, g + 0.3f }, kFore, 4.2f, 8.6f);
	door(b, { -36.8f, -14.2f, g + 0.3f }, kOnLeft, 4.2f, 8.6f);

	// The parade ground: flag, sign, sandbags.
	b.tint = kCast;
	{
		Line hexagon, inner;
		for (int i = 0; i < 6; ++i)
		{
			const float a = 1.0471976f * static_cast<float>(i) + 0.5236f;
			hexagon.push_back({ 38.0f + 6.2f * std::cos(a), -28.6f + 6.2f * std::sin(a) });
			inner.push_back({ 38.0f + 4.4f * std::cos(a), -28.6f + 4.4f * std::sin(a) });
		}
		b.plate(hexagon, g, g + 1.3f, 0.3f);
		b.tint = kPath;
		b.plate(inner, g + 1.2f, g + 1.6f, 0.1f);
	}
	{
		const float at[4] = { 38.6f, 42.8f, 46.7f, 50.2f };
		static const char *const joint[3] = { "HOUSECOLOR04", "HOUSECOLOR05", "HOUSECOLOR06" };
		flag(b, 38.2f, -28.7f, g + 1.6f, 48.6f, 39.6f, 46.4f, at, joint);
	}
	b.tint = { 0.36f, 0.34f, 0.23f, 0.85f, 0.0f, Wood };
	for (float x : { 25.6f, 14.8f })
	{
		b.box(x - 1.0f, x + 1.0f, -33.6f, -31.6f, g, 11.0f, 0.25f);
		b.box(x - 1.3f, x + 1.3f, -33.9f, -31.3f, 11.0f, 11.7f, 0.2f);
	}
	b.box(15.6f, 24.8f, -33.0f, -32.2f, 3.0f, 10.4f, 0.15f);
	emblem(b, { 20.2f, -32.2f, 6.9f }, kOnLeft, kUp, 3.6f);
	emblem(b, { 20.2f, -33.0f, 6.9f }, kFore, kUp, 3.6f);
	bags(b, { 48.6f, -16.0f, g }, { 48.6f, -37.4f, g }, 4);
	bags(b, { 49.4f, -39.2f, g }, { 6.0f, -39.2f, g }, 4);
	fence(b, { { 53.6f, 19.0f }, { 53.6f, 43.0f }, { -54.0f, 43.0f }, { -54.0f, -43.0f }, { -7.0f, -43.0f } }, g);
}

// A tin slope with skylights, along x, from its low edge y0, z0 to y1, z1.
void skylights(Builder &b, float x0, float x1, float y0, float z0, float y1, float z1, int bays, int per)
{
	const float step = (x1 - x0) / static_cast<float>(bays);
	const V3 slope = unit({ 0.0f, y1 - y0, z1 - z0 }), right = y1 > y0 ? kFore : kAft;
	const std::vector<Stamp> was = b.stamps;
	b.stamps.clear();
	for (int i = 0; i < bays; ++i)
		b.stamps.push_back({ b.part, b.turnedTo({ step * static_cast<float>(i), 0.0f, 0.0f }) });
	b.tint = kTin;
	const float e = 0.12f;
	b.block({ { { x0 + e, y0, z0 - 1.1f }, { x0 + step - e, y0, z0 - 1.1f }, { x0 + step - e, y0, z0 }, { x0 + e, y0, z0 } }, { { x0 + e, y1, z1 - 1.1f }, { x0 + step - e, y1, z1 - 1.1f }, { x0 + step - e, y1, z1 }, { x0 + e, y1, z1 } } });
	const float wide = step / static_cast<float>(per);
	for (int k = 0; k < per; ++k)
	{
		const V3 at = { x0 + wide * (static_cast<float>(k) + 0.5f), (y0 + y1) * 0.5f, (z0 + z1) * 0.5f }, out = unit(cross(right, slope));
		const float w = std::min(wide * 0.62f, 4.2f), h = std::min(std::fabs(y1 - y0) * 0.55f, 4.2f);
		b.tint = kTrim;
		b.plaque(at, right, slope, w, h, 0.45f, 0.12f);
		b.tint = kGlass;
		b.plaque(at + out * 0.45f, right, slope, w * 0.7f, h * 0.7f, 0.08f);
		lit(b, at + out * 0.55f, right, slope, w * 0.66f, h * 0.66f);
	}
	b.stamps = was;
}

const Tint kOrange = { 0.62f, 0.27f, 0.07f, 0.6f, 0.0f, Smooth };

void warFactory(Builder &b)
{
	begin(b);
	b.gives(-22.0f, -14.0f, 20.0f);
	b.gives(14.0f, -48.0f, 19.0f);
	b.gives(-14.0f, 42.0f, 13.0f);
	const float g = 1.0f;
	b.tint = kSlab;
	b.plate(rect(-47.0f, 52.5f, -63.5f, 58.0f), 0.0f, g, 0.25f);
	// Before the door: rails and the army's sign on worn concrete; and the repair pad.
	const Tint worn = { 0.56f, 0.555f, 0.53f, 0.85f, 0.0f, Ground };
	b.tint = worn;
	b.plate(rect(36.0f, 52.0f, -46.0f, -15.8f), g, g + 0.2f, 0.06f);
	b.plate(rect(27.0f, 65.6f, 1.0f, 30.0f), 0.0f, g + 0.35f, 0.3f);
	b.tint = kDarkLine;
	for (float y : { -24.4f, -40.8f })
		hatching(b, 38.0f, 51.5f, y, y + 3.0f, g + 0.3f, 0.45f);
	for (float y : { 4.8f, 21.6f })
		hatching(b, 41.0f, 65.0f, y, y + 4.0f, g + 0.45f, 0.45f);
	emblem(b, { 45.2f, -30.8f, g + 0.12f }, kRight, kFore, 5.6f);
	b.tint = kRedLine;
	for (float y : { 1.3f, 26.0f })
	{
		++b.shape;
		for (int i = 0; i < 10; ++i)
		{
			const float x = 29.5f + 3.4f * static_cast<float>(i);
			b.tint = (i & 1) ? kWhiteLine : kRedLine;
			b.face({ { x, y, g + 0.45f }, { x + 3.4f, y, g + 0.45f }, { x + 5.0f, y + 3.6f, g + 0.45f }, { x + 1.6f, y + 3.6f, g + 0.45f } });
		}
	}
	b.tint = kYellowLine;
	outline(b, 38.0f, 57.0f, 9.4f, 20.8f, g + 0.45f, 0.7f);
	outline(b, 29.0f, 50.0f, 30.8f, 53.0f, g + 0.1f, 0.9f);
	hatching(b, 3.0f, 6.0f, 6.0f, 24.0f, g + 0.1f, 1.3f);
	hatching(b, -29.0f, -26.0f, 6.0f, 24.0f, g + 0.1f, 1.3f);
	stripe(b, 36.0f, 52.0f, -13.8f, -12.8f, g + 0.1f);
	stripe(b, 36.0f, 52.0f, -48.8f, -47.8f, g + 0.1f);
	b.tint = kWhiteLine;
	outline(b, 14.6f, 25.6f, 3.6f, 27.6f, g + 0.1f, 0.6f);
	b.tint = { 0.37f, 0.37f, 0.38f, 0.5f, 0.5f, Painted };
	for (float y : { 4.6f, 21.4f })
		b.plate(rect(30.5f, 42.5f, y, y + 4.6f), g + 0.3f, g + 0.75f, 0.12f);

	// The hall: two aisles and the taller nave between, whose door the game moves.
	const float z = 26.2f;
	hall(b, -33.5f, 37.0f, -15.4f, -4.4f, g, z, 4.6f);
	hall(b, -33.5f, 37.0f, -57.4f, -46.4f, g, z, 4.6f);
	b.tint = kClad;
	b.box(-33.4f, 12.0f, -47.0f, -15.0f, g, 28.0f);
	b.tint = kGrille;
	b.plaque({ 12.0f, -30.9f, 13.0f }, kOnFront, kUp, 31.0f, 24.0f, 0.1f);
	b.tint = kStone;
	shutter(b, { 12.1f, -30.9f, g }, kOnFront, 20.0f, 14.0f, kDarkTin);
	lit(b, { 12.3f, -30.9f, 18.5f }, kOnFront, kUp, 26.0f, 1.2f);
	b.tint = kClad; // over the door
	b.box(12.0f, 38.0f, -47.0f, -15.0f, 21.6f, 28.0f);
	b.tint = kHazard;
	b.plaque({ 38.0f, -30.9f, 22.4f }, kOnFront, kUp, 31.0f, 1.3f, 0.3f);
	b.tint = kFelt;
	++b.shape;
	b.face(rectAt(-33.4f, 38.0f, -47.0f, -15.0f, 28.05f));
	b.tint = kTrim;
	for (int i = 0; i < 6; ++i)
		b.box(-30.0f + 10.5f * static_cast<float>(i), -28.4f + 10.5f * static_cast<float>(i), -46.8f, -15.2f, 28.0f, 29.2f, 0.2f);
	for (int side = 0; side < 2; ++side)
	{
		const float y = side ? -57.8f : -4.0f, in = side ? 10.0f : -10.0f;
		bow(b, -33.0f, 36.0f, y, y + in, 28.2f, 6.2f, 7);
		bow(b, 36.4f, 40.8f, y + in * 0.12f, y + in * 0.95f, 26.4f, 5.4f, 1);
		b.tint = kClad;
		b.box(37.0f, 40.2f, std::min(y + in * 0.12f, y + in * 0.95f), std::max(y + in * 0.12f, y + in * 0.95f), g, 25.4f);
		b.tint = kTeam;
		b.box(36.9f, 41.0f, std::min(y + in * 0.02f, y + in), std::max(y + in * 0.02f, y + in), 25.0f, 27.2f, 0.15f);
		b.tint = kCast;
		b.loft({ rectAt(36.0f, 41.8f, std::min(y - in * 0.02f, y + in * 1.02f), std::max(y - in * 0.02f, y + in * 1.02f), g), rectAt(36.0f, 40.8f, std::min(y + in * 0.06f, y + in), std::max(y + in * 0.06f, y + in), g + 4.8f) }, false);
		b.tint = kTrim;
		b.plaque({ 40.2f, y + in * 0.55f, 17.0f }, kOnFront, kUp, 1.8f, 1.4f, 1.0f, 0.2f);
		lit(b, { 41.2f, y + in * 0.55f, 17.0f }, kOnFront, kUp, 1.5f, 1.1f);
	}
	b.tint = kSteel;
	truss(b, { 37.6f, -46.0f, 28.4f }, { 37.6f, -16.0f, 28.4f }, { 0.0f, 0.0f, 4.0f }, 8);
	b.tint = kTin;
	for (float y : { -46.0f, -30.6f })
		b.block({ { { 37.0f, y, 28.0f }, { 40.4f, y, 28.0f }, { 39.6f, y, 30.2f }, { 37.0f, y, 31.4f } }, { { 37.0f, y + 14.8f, 28.0f }, { 40.4f, y + 14.8f, 28.0f }, { 39.6f, y + 14.8f, 30.2f }, { 37.0f, y + 14.8f, 31.4f } } });
	vent(b, 32.5f, -23.0f, 28.1f, 4.0f, 7.4f, 5);
	vent(b, 32.5f, -39.0f, 28.1f, 4.0f, 7.4f, 5);
	// The nave's upper storey.
	b.tint = kClad;
	b.box(-41.6f, 26.5f, -41.5f, -19.8f, 28.0f, 36.6f);
	b.box(-41.6f, -33.0f, -41.5f, -19.8f, g, 28.5f);
	b.tint = kCast;
	b.loft({ rectAt(-42.8f, -33.0f, -42.8f, -18.5f, g), rectAt(-42.2f, -33.0f, -42.2f, -19.2f, g + 5.0f) }, false);
	b.tint = kTrim;
	b.box(-42.2f, 27.2f, -42.2f, -19.1f, 36.0f, 37.0f, 0.2f);
	b.tint = kFelt;
	b.box(-41.8f, 27.0f, -35.6f, -25.6f, 36.6f, 37.8f);
	skylights(b, -42.6f, 28.4f, -17.6f, 36.8f, -25.8f, 39.4f, 6, 2);
	skylights(b, -42.6f, 28.4f, -43.6f, 36.8f, -35.4f, 39.4f, 6, 2);
	fan(b, { 21.4f, -30.3f, 39.9f }, 3.2f, "FAN01", 2.6f);
	fan(b, { -0.4f, -30.3f, 39.9f }, 3.2f, "FAN03", 2.6f);
	vent(b, 12.6f, -30.6f, 37.8f, 4.6f, 4.4f);
	vent(b, -31.0f, -32.0f, 37.8f, 9.0f, 4.4f, 5);
	cooler(b, -23.0f, -18.6f, -33.0f, -28.4f, 37.8f, 1.8f);
	ladder(b, { 30.2f, -1.6f, g }, { 30.2f, -1.6f, 29.0f }, kOnLeft, 4.4f);
	ladder(b, { 30.2f, -1.6f, 29.0f }, { 30.2f, -6.6f, 33.6f }, kOnLeft, 4.4f);
	ladder(b, { -44.6f, -28.0f, g }, { -42.2f, -28.0f, 37.4f }, kOnBack, 4.0f);

	// The store leaning on it.
	hall(b, -24.0f, 4.6f, -4.4f, 3.4f, g, 16.6f, 4.2f, false, { 0.44f, 0.46f, 0.40f, 0.75f, 0.0f, Wall });
	bow(b, -24.0f, 4.6f, 3.8f, -3.0f, 17.4f, 3.8f, 3);
	for (float x : { -18.0f, -4.0f })
	{
		b.tint = kGrille;
		b.plaque({ x, 3.4f, 10.0f }, kOnLeft, kUp, 9.0f, 10.0f, 0.1f);
		b.tint = kTin;
		b.louvre({ x, 3.5f, 10.0f }, kOnLeft, kUp, 9.0f, 10.0f, 6, 0.4f);
	}
	// Where the belts run, let into the ground.
	b.tint = kGrille;
	b.plate(rect(-24.0f, 1.8f, 4.4f, 24.0f), g, g + 0.2f);
	b.tint = kTin;
	for (float x : { -24.0f, -13.0f, -2.0f })
		b.box(x, x + 3.6f, 4.2f, 24.2f, g, g + 1.6f, 0.2f);
	b.tint = kIron;
	for (float y : { 6.0f, 10.0f, 14.0f, 18.0f, 22.0f })
		b.box(-20.4f, -2.0f, y - 0.5f, y + 0.5f, g + 0.2f, g + 1.2f);

	// The power house with its two stacks.
	hall(b, -36.0f, 8.6f, 26.2f, 49.0f, g, 15.2f, 3.6f, false);
	bow(b, -36.0f, 8.6f, 49.4f, 43.4f, 16.0f, 3.6f, 5);
	bow(b, -36.0f, 8.6f, 25.8f, 31.8f, 16.0f, 3.6f, 5);
	b.tint = { 0.41f, 0.395f, 0.325f, 0.6f, 0.0f, Painted };
	b.block({ { { -30.0f, 31.4f, 16.0f }, { 6.8f, 31.4f, 16.0f }, { 6.8f, 31.4f, 18.4f }, { 0.0f, 31.4f, 24.6f }, { -30.0f, 31.4f, 24.6f } }, { { -30.0f, 44.0f, 16.0f }, { 6.8f, 44.0f, 16.0f }, { 6.8f, 44.0f, 18.4f }, { 0.0f, 44.0f, 24.6f }, { -30.0f, 44.0f, 24.6f } } });
	b.tint = kDoor;
	b.louvre({ 3.4f, 37.7f, 21.5f }, kOnFront, { -6.8f, 0.0f, 6.2f }, 10.6f, 7.4f, 7, 0.4f);
	vent(b, -4.8f, 37.7f, 24.6f, 5.6f, 9.6f, 6);
	for (float x : { -13.5f, -23.2f })
	{
		b.tint = kTrim;
		b.turned({ x, 36.4f, 24.0f }, { x, 36.4f, 26.4f }, { { 0.0f, 5.0f }, { 0.6f, 5.0f }, { 1.0f, 4.0f } }, 14);
		b.tint = kWhiteTin;
		b.turned({ x, 36.4f, 26.0f }, { x, 36.4f, 43.0f }, { { 0.0f, 3.9f }, { 0.32f, 3.55f }, { 0.33f, 3.75f }, { 0.36f, 3.75f }, { 0.37f, 3.5f }, { 0.66f, 3.2f }, { 0.67f, 3.4f }, { 0.70f, 3.4f }, { 0.71f, 3.15f }, { 1.0f, 2.85f } }, 14, false);
		b.tint = kTeam;
		b.turned({ x, 36.4f, 42.6f }, { x, 36.4f, 48.0f }, { { 0.0f, 2.8f }, { 0.0f, 3.3f }, { 0.8f, 3.1f }, { 1.0f, 2.9f }, { 1.0f, 2.3f } }, 14, false);
		b.tint = kBore;
		b.turned({ x, 36.4f, 45.0f }, { x, 36.4f, 48.0f }, { { 1.0f, 2.3f }, { 0.0f, 2.1f }, { 0.0f, 0.0f } }, 14, false);
		ladder(b, { x, 40.0f, 25.0f }, { x, 39.5f, 43.5f }, kOnLeft, 1.8f);
		b.tint = kGrille;
		b.turned({ x, 44.0f, 20.4f }, { x, 44.5f, 20.4f }, { { 0.0f, 2.0f }, { 1.0f, 2.0f } }, 14);
	}
	b.tint = kTrim;
	b.louvre({ -6.0f, 49.0f, 9.6f }, kOnLeft, kUp, 17.0f, 8.6f, 5, 0.4f);
	b.louvre({ -25.5f, 49.0f, 9.6f }, kOnLeft, kUp, 17.0f, 8.6f, 5, 0.4f);
	b.louvre({ 8.6f, 37.6f, 9.6f }, kOnFront, kUp, 17.0f, 9.4f, 5, 0.4f);
	b.louvre({ -14.0f, 26.2f, 9.0f }, kFore, kUp, 24.0f, 8.6f, 5, 0.4f);
	b.tint = kIron;
	b.box(-28.0f, -8.0f, 49.6f, 54.0f, g, 5.6f, 0.4f);
	b.tint = kSteel;
	for (float x : { -24.0f, -18.0f, -12.0f })
		pipe(b, { { x, 51.8f, 5.0f }, { x, 51.8f, 12.0f }, { x, 48.0f, 14.0f } }, 1.1f, 8);

	// The steel tower the crane stands on.
	b.tint = kCast;
	b.loft({ rectAt(31.8f, 47.0f, 35.6f, 50.4f, g), rectAt(34.0f, 44.8f, 37.8f, 48.2f, 5.6f) }, false);
	b.tint = { 0.42f, 0.42f, 0.44f, 0.4f, 0.5f, Painted };
	b.loft({ rectAt(34.6f, 43.8f, 38.4f, 47.4f, 5.4f), rectAt(35.8f, 42.8f, 39.4f, 46.6f, 13.2f) }, false);
	b.tint = kTeam;
	b.box(35.4f, 43.2f, 39.0f, 47.0f, 13.0f, 15.8f, 0.2f);
	b.tint = kIron;
	b.box(36.2f, 42.4f, 39.8f, 46.2f, 15.6f, 16.1f, 0.1f);

	crate(b, { 21.0f, 51.5f, g }, 6.0f, 6.0f, 4.4f, 18.0f);
	crate(b, { 16.5f, 45.6f, g }, 7.0f, 5.0f, 4.6f, -14.0f);
	crate(b, { 24.6f, 46.0f, g }, 5.0f, 2.4f, 2.6f, 75.0f, { 0.22f, 0.20f, 0.17f, 0.9f, 0.0f, Wood });
	crate(b, { -35.0f, 12.6f, g }, 4.6f, 4.6f, 4.2f, 4.0f);
	crate(b, { -34.6f, 4.8f, g }, 4.6f, 4.6f, 3.2f, 28.0f, { 0.22f, 0.20f, 0.17f, 0.9f, 0.0f, Wood });
	b.tint = kRust;
	bar(b, { -30.5f, 20.0f, g + 0.7f }, { -28.0f, 6.5f, g + 0.7f }, 0.8f);
	bar(b, { -28.4f, 20.5f, g + 0.7f }, { -31.6f, 6.0f, g + 1.8f }, 0.8f);
	fence(b, { { 11.4f, 57.4f }, { -46.4f, 57.4f }, { -46.4f, -8.0f }, { -46.4f, -62.8f } }, g);
}

// The crane beside the War Factory: its joints swing it, and let down the hook.
void factoryCrane(Builder &b)
{
	begin(b);
	const Tint yellow = { 0.66f, 0.50f, 0.10f, 0.5f, 0.0f, Painted };
	b.on("BASE", "NGON03|LINE10", "NGON03");
	b.tint = { 0.42f, 0.42f, 0.44f, 0.4f, 0.4f, Painted };
	b.turned({ 39.2f, 43.3f, 15.6f }, { 39.2f, 43.3f, 18.0f }, { { 0.0f, 3.2f }, { 0.5f, 3.2f }, { 0.5f, 2.6f }, { 1.0f, 2.6f } }, 14);
	b.box(36.0f, 42.6f, 40.6f, 46.4f, 17.6f, 21.6f, 0.4f);
	b.on("CAB", "NGON20", "NGON20");
	b.tint = kTin;
	b.box(36.4f, 41.8f, 42.4f, 47.8f, 19.0f, 24.0f, 0.5f);
	b.tint = kGlass;
	b.plaque({ 41.8f, 45.0f, 22.2f }, kOnFront, kUp, 3.8f, 2.0f, 0.12f);
	b.plaque({ 36.4f, 45.0f, 22.2f }, kOnBack, kUp, 3.8f, 2.0f, 0.12f);
	b.tint = kTrim;
	b.louvre({ 39.1f, 47.8f, 21.4f }, kOnLeft, kUp, 4.2f, 3.2f, 4, 0.2f);
	b.on("JIB", "CYLINDER61", "CYLINDER61");
	b.tint = yellow;
	b.block({ { { 37.6f, 44.6f, 20.6f }, { 40.2f, 44.6f, 20.6f }, { 40.2f, 45.6f, 24.0f }, { 37.6f, 45.6f, 24.0f } }, { { 38.3f, 21.6f, 32.0f }, { 39.9f, 21.6f, 32.0f }, { 39.9f, 22.0f, 33.8f }, { 38.3f, 22.0f, 33.8f } } });
	b.tint = kIron;
	b.box(38.0f, 40.2f, 20.9f, 22.6f, 31.6f, 34.2f, 0.2f);
	bar(b, { 38.9f, 45.4f, 25.6f }, { 39.1f, 24.0f, 34.6f }, 0.16f);
	b.on("CABLE", "ROPE", "ROPE");
	b.tint = kIron;
	bar(b, { 39.1f, 22.3f, 22.4f }, { 39.1f, 22.3f, 32.0f }, 0.12f);
	b.on("BLOCK", "HOUSECOLOR02", "HOUSECOLOR02");
	b.tint = kTeam;
	b.box(38.0f, 41.8f, 20.6f, 23.8f, 19.6f, 22.8f, 0.5f);
	b.on("CLAW", "HOOK", "HOOK");
	b.tint = kSteel;
	b.slab({ { 40.2f, 19.8f }, { 40.2f, 17.0f }, { 39.4f, 16.2f }, { 39.6f, 14.8f }, { 41.2f, 14.4f }, { 42.0f, 15.8f }, { 41.4f, 15.9f }, { 40.7f, 15.4f }, { 40.5f, 16.2f }, { 41.2f, 17.0f }, { 41.2f, 19.8f } }, 21.8f, 22.8f, 0.12f);
}
// Links on rollers, running along y.
void belt(Builder &b, float x0, float x1, float y0, float y1, float z0, float z1)
{
	b.tint = kIron;
	b.box(x0, x0 + 0.5f, y0, y1, z0, z1 + 0.2f, 0.1f);
	b.box(x1 - 0.5f, x1, y0, y1, z0, z1 + 0.2f, 0.1f);
	const int n = static_cast<int>((y1 - y0) / 2.0f);
	const float step = (y1 - y0) / static_cast<float>(n);
	b.stamps.clear();
	for (int i = 0; i < n; ++i)
		b.stamps.push_back({ b.part, { 0.0f, step * static_cast<float>(i), 0.0f } });
	b.tint = { 0.21f, 0.21f, 0.215f, 0.7f, 0.2f, Smooth };
	b.box(x0 + 0.5f, x1 - 0.5f, y0 + 0.1f, y0 + step - 0.1f, z1 - 0.8f, z1, 0.15f);
	b.use(kIron);
}
void factoryBelts(Builder &b)
{
	begin(b);
	b.on("BODY", "BELT01");
	belt(b, -20.6f, -13.6f, -7.0f, 28.0f, 4.0f, 5.8f);
	belt(b, -8.4f, -1.4f, -7.0f, 28.0f, 4.0f, 5.8f);
}
// The War Factory's door, in three sheets that rise one behind the other.
void factoryDoor(Builder &b)
{
	begin(b);
	const struct { const char *name; float z0, z1; } sheet[3] = { { "DOOR", 14.9f, 21.8f }, { "MESH02", 8.8f, 15.1f }, { "MESH01", 1.6f, 9.0f } };
	for (const auto &s : sheet)
	{
		b.on(s.name, s.name, s.name);
		shutter(b, { 36.8f, -30.9f, s.z0 }, kOnFront, 31.4f, s.z1 - s.z0, kDarkTin);
		b.tint = kIron;
		b.box(36.3f, 36.8f, -46.6f, -15.2f, s.z0, s.z1);
	}
}

void powerPlant(Builder &b)
{
	begin(b);
	b.metre = 0.17f;
	b.gives(-8.0f, 5.0f, 12.0f);
	b.gives(15.0f, 23.0f, 8.0f);
	const float g = 0.8f;
	const Tint brick = { 0.36f, 0.365f, 0.38f, 0.85f, 0.0f, Concrete }, green = { 0.17f, 0.245f, 0.215f, 0.55f, 0.1f, Painted };
	b.tint = kSlab;
	b.plate(rect(-22.8f, 22.6f, -30.0f, 30.0f), 0.0f, g, 0.2f);
	b.tint = kYellowLine;
	outline(b, -21.4f, 7.8f, -12.0f, 29.4f, g + 0.06f, 0.4f);
	outline(b, 10.4f, 21.8f, -8.0f, 2.0f, g + 0.06f, 0.35f);
	// The yard's border, orange and white.
	for (int i = 0; i < 26; ++i)
	{
		b.tint = (i & 1) ? kWhiteLine : Tint{ 0.66f, 0.28f, 0.08f, 0.85f, 0.0f, Marking, 0.43f, 0.40f, 0.34f };
		const float a = static_cast<float>(i);
		if (i < 10)
		{
			for (float x : { 4.2f, -16.8f })
				stripe(b, x, x + 0.8f, -16.4f - 1.18f * a, -15.3f - 1.18f * a, g + 0.06f);
		}
		else
			for (float y : { -15.9f, -27.6f })
				stripe(b, 3.0f - 1.27f * (a - 10.0f), 4.2f - 1.27f * (a - 10.0f), y, y + 0.8f, g + 0.06f);
	}

	// The turbine hall.
	b.tint = kCast;
	b.box(-20.8f, 6.2f, 2.2f, 21.6f, g, g + 1.4f, 0.2f);
	b.tint = kClad;
	b.box(-20.2f, 5.6f, 2.8f, 21.0f, g, 12.4f);
	b.tint = kTeam;
	b.loft({ rectAt(-20.4f, 5.8f, 2.6f, 21.2f, 12.0f), rectAt(-20.9f, 6.3f, 2.1f, 21.7f, 12.2f), rectAt(-20.9f, 6.3f, 2.1f, 21.7f, 13.6f) }, false);
	b.tint = kClad;
	b.box(-14.6f, -0.9f, -3.2f, 19.0f, g, 27.4f);
	b.tint = kTrim;
	b.box(-15.1f, -0.4f, -3.7f, 19.5f, 27.2f, 28.2f, 0.15f);
	b.tint = kFelt;
	b.box(-14.4f, -1.1f, -3.0f, 18.8f, 28.0f, 28.4f);
	b.tint = kTrim;
	b.louvre({ -7.8f, -3.2f, 22.4f }, kFore, kUp, 8.4f, 5.6f, 6, 0.3f);
	// Openings with the machines behind them.
	for (int side = 0; side < 2; ++side)
	{
		const V3 right = side ? kOnBack : kOnFront;
		const float x = side ? -20.2f : 5.6f, o = side ? -1.0f : 1.0f;
		b.tint = kTrim;
		b.plaque({ x, 11.9f, 6.6f }, right, kUp, 16.4f, 9.2f, 0.25f, 0.08f);
		b.tint = kBore;
		b.plaque({ x + o * 0.2f, 11.9f, 6.6f }, right, kUp, 15.4f, 8.2f, 0.08f);
		lit(b, { x + o * 0.22f, 11.9f, 6.6f }, right, kUp, 15.0f, 7.8f);
		for (int i = 0; i < 6; ++i)
		{
			b.tint = (i & 1) ? kSteel : kBronze;
			const float y = 5.4f + 2.6f * static_cast<float>(i);
			b.rod({ x + o * 0.5f, y, 2.6f }, { x + o * 0.5f, y, 10.6f }, (i & 1) ? 0.3f : 0.46f, 8);
		}
		b.tint = kIron;
		bar(b, { x + o * 0.6f, 4.4f, 8.6f }, { x + o * 0.6f, 19.4f, 8.6f }, 0.22f);
		bar(b, { x + o * 0.6f, 4.4f, 4.4f }, { x + o * 0.6f, 19.4f, 4.4f }, 0.22f);
		// The turbine's hood over it, ribbed.
		auto section = [&](float y, float out) {
			Ring r;
			for (int k = 0; k <= 7; ++k)
			{
				const float a = 1.5707963f * static_cast<float>(k) / 7.0f;
				r.push_back({ side ? -14.2f - (6.0f + out) * std::cos(a) : -0.8f + (6.0f + out) * std::cos(a), y, 15.0f + (7.2f + out) * std::sin(a) });
			}
			r.push_back({ side ? -14.2f : -0.8f, y, 13.4f });
			r.push_back({ side ? -20.2f - out : 5.2f + out, y, 13.4f });
			return r;
		};
		b.tint = green;
		b.skin({ section(3.6f, 0.0f), section(19.4f, 0.0f) }, true, true, 0.6f);
		b.tint = kTin; b.tint.kind = Smooth;
		b.stamps.clear();
		for (int i = 0; i < 7; ++i)
			b.stamps.push_back({ b.part, { 0.0f, 2.42f * static_cast<float>(i), 0.0f } });
		b.skin({ section(3.7f, 0.55f), section(3.95f, 0.75f), section(4.55f, 0.75f), section(4.8f, 0.55f) }, true, true, 0.6f);
		b.use(kTin);
		b.box(side ? -21.0f : 4.6f, side ? -19.6f : 6.0f, 3.2f, 19.8f, 13.4f, 14.6f, 0.2f);
	}
	// Two boilers at the side with the duct between them, and their elbows.
	for (float x : { 3.1f, -17.0f })
	{
		b.tint = green;
		b.box(x - 3.3f, x + 3.3f, -8.8f, -3.4f, g, 14.8f, 0.15f);
		b.tint = kTin; b.tint.kind = Smooth;
		for (float z : { 4.6f, 8.6f, 12.6f })
			b.box(x - 3.55f, x + 3.55f, -9.05f, -3.15f, z, z + 0.55f, 0.1f);
		b.aim({ x, -6.1f, 0.0f }, 0.0f);
		b.tint = kTin;
		Ring lid0, lid1;
		for (int k = 0; k <= 8; ++k)
		{
			const float a = 3.1415927f * static_cast<float>(k) / 8.0f;
			lid0.push_back({ -3.7f, 3.1f * std::cos(a), 14.6f + 2.9f * std::sin(a) });
			lid1.push_back({ 3.7f, 3.1f * std::cos(a), 14.6f + 2.9f * std::sin(a) });
		}
		b.skin({ lid0, lid1 }, true, true, 0.6f);
		b.level();
	}
	b.tint = kIron;
	b.box(-13.8f, -0.1f, -6.4f, -3.2f, 11.0f, 14.2f, 0.25f);
	b.tint = kTin; b.tint.kind = Smooth;
	for (float x : { -5.0f, -9.6f })
	{
		pipe(b, { { x, -5.4f, 12.6f }, { x, -8.6f, 12.6f }, { x, -8.6f, g } }, 1.15f, 10);
		b.turned({ x, -8.6f, 5.0f }, { x, -8.6f, 6.0f }, { { 0.0f, 1.5f }, { 1.0f, 1.5f } }, 10);
	}
	for (float x : { 1.6f, -15.4f })
		pipe(b, { { x, 3.0f, 18.4f }, { x, -1.4f, 18.4f }, { x, -4.6f, 16.0f } }, 1.0f, 10);

	// The pump house, its tower with the sign, the ducts.
	b.tint = brick;
	b.box(-15.4f, 0.6f, 21.0f, 29.6f, g, 12.2f, 0.12f);
	b.box(0.6f, 4.4f, 21.6f, 28.6f, g, 7.0f, 0.12f);
	b.tint = kTin;
	b.block({ { { 0.6f, 21.4f, 10.4f }, { 4.8f, 21.4f, 6.8f }, { 0.6f, 21.4f, 6.8f } }, { { 0.6f, 28.8f, 10.4f }, { 4.8f, 28.8f, 6.8f }, { 0.6f, 28.8f, 6.8f } } });
	bow(b, -15.6f, 0.8f, 30.6f, 24.4f, 12.0f, 3.0f, 4);
	b.tint = kFelt;
	b.box(-15.2f, 0.4f, 21.2f, 24.6f, 12.0f, 12.4f);
	b.tint = kTrim;
	b.louvre({ -8.8f, 29.6f, 6.6f }, kOnLeft, kUp, 9.6f, 5.6f, 7, 0.25f);
	b.plaque({ -1.4f, 29.6f, 5.2f }, kOnLeft, kUp, 1.6f, 3.6f, 0.15f, 0.04f);
	b.tint = kRedLine;
	b.plaque({ -1.4f, 29.75f, 6.4f }, kOnLeft, kUp, 1.3f, 0.7f, 0.06f);
	b.tint = kClad;
	b.box(-10.4f, -3.2f, 25.4f, 28.6f, 13.0f, 23.6f, 0.15f);
	b.tint = kTrim;
	b.box(-10.8f, -2.8f, 25.0f, 29.0f, 23.4f, 24.2f, 0.15f);
	emblem(b, { -6.8f, 28.6f, 18.2f }, kOnLeft, kUp, 3.5f);
	b.tint = kTin;
	b.turned({ -6.6f, 25.6f, 19.2f }, { -6.6f, 18.6f, 19.2f }, { { 0.0f, 2.8f }, { 0.3f, 2.8f }, { 0.31f, 3.0f }, { 0.35f, 3.0f }, { 0.36f, 2.8f }, { 0.7f, 2.8f }, { 0.71f, 3.0f }, { 0.75f, 3.0f }, { 0.76f, 2.8f }, { 1.0f, 2.8f } }, 14);
	b.tint = kDarkTin;
	for (float x : { -12.8f, -1.6f })
		b.box(x - 1.4f, x + 1.4f, 24.6f, 27.2f, 12.0f, 16.0f, 0.3f);

	// The chimney.
	b.tint = kCast;
	b.turned({ -16.0f, 25.2f, 0.0f }, { -16.0f, 25.2f, 3.0f }, { { 0.0f, 4.7f }, { 0.6f, 4.7f }, { 1.0f, 4.0f } }, 16);
	b.tint = { 0.66f, 0.65f, 0.64f, 0.8f, 0.0f, Concrete };
	b.turned({ -16.0f, 25.2f, 2.6f }, { -16.0f, 25.2f, 37.4f }, { { 0.0f, 3.8f }, { 0.3f, 3.6f }, { 0.31f, 3.75f }, { 0.33f, 3.75f }, { 0.34f, 3.55f }, { 0.64f, 3.3f }, { 0.65f, 3.45f }, { 0.67f, 3.45f }, { 0.68f, 3.25f }, { 1.0f, 3.0f } }, 18, false);
	b.tint = kTeam;
	b.turned({ -16.0f, 25.2f, 36.8f }, { -16.0f, 25.2f, 42.0f }, { { 0.0f, 3.0f }, { 0.0f, 3.5f }, { 0.55f, 3.4f }, { 1.0f, 3.1f }, { 1.0f, 2.3f } }, 18, false);
	b.tint = kBore;
	b.turned({ -16.0f, 25.2f, 38.4f }, { -16.0f, 25.2f, 42.0f }, { { 1.0f, 2.3f }, { 0.0f, 2.1f }, { 0.0f, 0.0f } }, 18, false);
	ladder(b, { -14.6f, 29.0f, g }, { -14.8f, 28.3f, 37.0f }, kOnLeft, 1.3f);

	// The control house at the front.
	b.tint = brick;
	b.box(10.6f, 21.0f, 16.2f, 29.2f, g, 11.4f, 0.12f);
	b.tint = kCast;
	b.box(10.2f, 21.4f, 15.8f, 29.6f, g, 2.0f, 0.15f);
	b.tint = kFelt;
	b.box(10.4f, 21.2f, 16.0f, 29.4f, 11.2f, 12.0f, 0.1f);
	b.tint = kTin;
	{
		auto section = [&](float x) {
			Ring r;
			for (int k = 0; k <= 8; ++k)
			{
				const float a = 3.1415927f * static_cast<float>(k) / 8.0f;
				r.push_back({ x, 22.8f + 5.2f * std::cos(a), 11.8f + 2.6f * std::sin(a) });
			}
			return r;
		};
		b.skin({ section(11.0f), section(13.4f), section(15.8f), section(18.2f), section(20.6f) }, true, true, 0.6f);
	}
	door(b, { 21.0f, 24.2f, g + 0.8f }, kOnFront, 2.4f, 5.6f);
	b.tint = { 0.80f, 0.56f, 0.10f, 0.6f, 0.0f, Smooth };
	b.plaque({ 21.0f, 24.2f, 9.6f }, kOnFront, kUp, 4.2f, 1.2f, 0.2f, 0.05f);
	b.tint = kBlack;
	b.plaque({ 21.2f, 24.2f, 9.6f }, kOnFront, kUp, 3.2f, 0.4f, 0.05f);
	b.tint = kWhiteTin;
	b.plaque({ 21.0f, 27.6f, 6.0f }, kOnFront, kUp, 1.3f, 3.2f, 0.12f, 0.04f);
	b.tint = kTrim;
	b.louvre({ 15.8f, 29.2f, 6.2f }, kOnLeft, kUp, 8.4f, 5.6f, 7, 0.25f);
	b.louvre({ 15.8f, 16.2f, 6.2f }, kFore, kUp, 8.4f, 5.6f, 7, 0.25f);
	lit(b, { 21.0f, 18.4f, 6.8f }, kOnFront, kUp, 2.6f, 1.6f);

	// From there: duct, transformer, switch box, insulators, and the line out.
	b.tint = kDarkTin;
	b.box(13.4f, 17.6f, 6.4f, 16.4f, g, 5.0f, 0.3f);
	b.tint = kGrille;
	for (float y : { 13.6f, 11.4f })
		b.turned({ 14.8f, y, 5.0f }, { 14.8f, y, 5.3f }, { { 0.0f, 0.95f }, { 1.0f, 0.95f } }, 10);
	b.tint = kDarkTin; b.tint.kind = Smooth;
	for (int i = 0; i < 7; ++i)
		b.box(12.2f, 19.6f, -6.4f + 1.05f * static_cast<float>(i), -5.7f + 1.05f * static_cast<float>(i), g, 8.8f, 0.12f);
	b.box(12.8f, 19.0f, -6.2f, 0.6f, g, 8.2f, 0.2f);
	b.box(13.6f, 18.0f, -8.0f, -6.0f, g, 5.6f, 0.2f);
	b.tint = kWhiteTin;
	pipe(b, { { 16.4f, 6.6f, 3.0f }, { 16.4f, 0.6f, 3.0f } }, 0.8f);
	pipe(b, { { 16.4f, -8.0f, 3.0f }, { 16.4f, -22.4f, 3.0f }, { 12.8f, -22.4f, 3.0f } }, 0.8f);
	pipe(b, { { 14.0f, 11.6f, 2.8f }, { 5.8f, 11.6f, 2.8f } }, 0.8f);
	b.tint = kDarkTin;
	b.box(9.8f, 13.4f, -27.0f, -17.6f, g, 4.8f, 0.25f);
	b.tint = kTrim;
	b.louvre({ 13.4f, -24.6f, 3.0f }, kOnFront, kUp, 3.8f, 2.2f, 4, 0.2f);
	for (float y : { -19.0f, -25.4f })
	{
		b.tint = kTeam;
		b.turned({ 10.6f, y, 4.6f }, { 9.2f, y, 6.2f }, { { 0.0f, 0.95f }, { 0.4f, 0.95f }, { 0.4f, 0.6f }, { 1.0f, 0.6f } }, 8);
		b.tint = kWhiteTin;
		b.turned({ 9.2f, y, 6.2f }, { 7.6f, y, 9.0f }, { { 0.0f, 0.3f }, { 0.15f, 0.55f }, { 0.3f, 0.3f }, { 0.45f, 0.55f }, { 0.6f, 0.3f }, { 0.75f, 0.55f }, { 0.9f, 0.3f }, { 1.0f, 0.3f } }, 8);
		const float far = y > -22.0f ? -18.0f : -28.4f, near = y > -22.0f ? -20.0f : -25.6f;
		b.tint = kIron;
		bar(b, { 7.6f, y, 9.0f }, { -0.6f, near, 18.2f }, 0.3f);
		bar(b, { -0.6f, near, 18.2f }, { -11.6f, near, 18.2f }, 0.3f);
		bar(b, { -11.6f, near, 18.2f }, { -19.6f, far, 25.6f }, 0.3f);
		for (float x : { -0.6f, -11.6f })
		{
			// A lattice mast: orange below, white above.
			b.tint = kStone;
			b.box(x - 0.9f, x + 0.9f, near - 0.9f, near + 0.9f, g, g + 1.4f, 0.12f);
			for (int half = 0; half < 2; ++half)
			{
				b.tint = half ? Tint{ 0.62f, 0.62f, 0.61f, 0.6f, 0.0f, Smooth } : kOrange;
				const float z0 = half ? 9.8f : g + 1.2f, z1 = half ? 18.0f : 9.8f;
				for (float side : { -0.6f, 0.6f })
					truss(b, { x + side, near - 0.6f, z0 }, { x + side, near - 0.6f, z1 }, { 0.0f, 1.2f, 0.0f }, 6, 0.13f);
			}
			b.tint = kIron;
			b.turned({ x, near, 17.6f }, { x, near, 18.9f }, { { 0.0f, 0.4f }, { 0.4f, 0.9f }, { 1.0f, 0.3f } }, 8);
		}
		b.tint = kIron;
		b.box(-20.4f, -19.2f, far - 0.6f, far + 0.6f, g, 25.0f, 0.15f);
	}
	b.tint = kTeam;
	truss(b, { -19.8f, -30.2f, 21.6f }, { -19.8f, -16.4f, 21.6f }, { 0.0f, 0.0f, 2.8f }, 6, 0.4f);
	b.tint = kTeam;
	b.box(-20.3f, -19.3f, -30.4f, -16.2f, 24.0f, 25.0f, 0.15f);
}

// The upgrade: the reactor's lid lifts, and its rods shine below it.
void rods(Builder &b, Tint shine)
{
	begin(b);
	b.metre = 0.17f;
	b.on("LID", "LINE01|LINE01D|LINE01E");
	b.tint = kTin;
	b.box(-13.4f, -2.0f, -4.0f, 18.6f, 28.0f, 30.0f, 0.5f);
	b.tint = { 0.40f, 0.385f, 0.32f, 0.6f, 0.0f, Painted };
	b.block({ { { -11.4f, -1.6f, 30.0f }, { -4.0f, -1.6f, 30.0f }, { -4.0f, 16.0f, 30.0f }, { -11.4f, 16.0f, 30.0f } }, { { -10.8f, 0.4f, 31.8f }, { -4.6f, 0.4f, 31.8f }, { -4.6f, 15.4f, 31.8f }, { -10.8f, 15.4f, 31.8f } } });
	vent(b, -7.7f, 4.4f, 31.8f, 4.4f, 2.4f, 4);
	vent(b, -7.7f, 11.0f, 31.8f, 4.4f, 2.4f, 4);
	b.on("CORE", "LINE01|LINE01D|LINE01E", nullptr, Light);
	b.tint = shine;
	b.stamps.clear();
	for (int i = 0; i < 9; ++i)
		for (int j = 0; j < 5; ++j)
			b.stamps.push_back({ b.part, { 2.2f * static_cast<float>(j), 2.35f * static_cast<float>(i), 0.0f } });
	b.rod({ -12.1f, -2.1f, 24.4f }, { -12.1f, -2.1f, 28.0f }, 0.62f, 6);
	b.use(shine);
}
// The same on a reactor that has been hit: the lid has sunk down askew. Its underside at the four corners.
void sunkenRods(Builder &b, const char *lid, const char *core, float backRight, float frontRight, float frontLeft, float backLeft)
{
	begin(b);
	b.metre = 0.17f;
	const auto under = [&](float x, float y) {
		const float u = (x + 12.4f) / 10.2f, v = (y + 2.7f) / 20.5f;
		return (backRight * (1.0f - u) + frontRight * u) * (1.0f - v) + (backLeft * (1.0f - u) + frontLeft * u) * v;
	};
	const auto slab = [&](float x0, float x1, float y0, float y1, float up) {
		return Ring{ { x0, y0, under(x0, y0) + up }, { x1, y0, under(x1, y0) + up }, { x1, y1, under(x1, y1) + up }, { x0, y1, under(x0, y1) + up } };
	};
	b.on("LID", lid);
	b.tint = kTin;
	b.block({ slab(-12.4f, -2.2f, -2.7f, 17.8f, 0.0f), slab(-12.4f, -2.2f, -2.7f, 17.8f, 1.5f), slab(-11.8f, -2.8f, -2.1f, 17.2f, 2.0f) });
	b.tint = { 0.30f, 0.29f, 0.25f, 0.7f, 0.0f, Painted };
	b.block({ slab(-11.2f, -3.8f, -0.8f, 15.8f, 1.9f), slab(-10.6f, -4.4f, 0.8f, 15.2f, 3.6f) });
	b.tint = kIron;
	for (int i = 0; i < 5; ++i)
		b.block({ slab(-9.8f, -5.2f, 2.2f + 2.6f * static_cast<float>(i), 3.4f + 2.6f * static_cast<float>(i), 3.5f), slab(-9.8f, -5.2f, 2.2f + 2.6f * static_cast<float>(i), 3.4f + 2.6f * static_cast<float>(i), 3.9f) });
	b.on("CORE", core, nullptr, Light);
	b.tint = { 0.06f, 0.52f, 0.58f, 0.9f, 0.0f, Glow };
	for (int i = 0; i < 8; ++i)
		for (int j = 0; j < 4; ++j)
		{
			const float x = -10.7f + 2.4f * static_cast<float>(j), y = -1.0f + 2.4f * static_cast<float>(i);
			b.rod({ x, y, std::min({ backRight, frontRight, frontLeft, backLeft }) - 6.4f }, { x, y, under(x, y) + 0.3f }, 0.62f, 6);
		}
}
void sunkenRodsOne(Builder &b) { sunkenRods(b, "LINE01D", "POWER GLOW01D", 26.2f, 25.2f, 23.6f, 24.6f); }
void sunkenRodsTwo(Builder &b) { sunkenRods(b, "LINE01", "POWER GLOW01", 24.0f, 21.4f, 19.4f, 22.0f); }
void controlRods(Builder &b) { rods(b, { 0.72f, 0.95f, 0.10f, 0.9f, 0.0f, Glow }); }
void controlRodsSW(Builder &b) { rods(b, { 0.12f, 0.86f, 0.95f, 0.9f, 0.0f, Glow }); }

void supplyCenter(Builder &b)
{
	begin(b);
	b.gives(24.0f, 28.0f, 18.0f);
	b.gives(-20.0f, 20.0f, 17.0f);
	b.gives(-18.0f, -34.0f, 14.0f);
	const float g = 0.8f;
	b.tint = kSlab;
	b.plate(rect(-32.0f, 0.2f, -24.0f, 9.0f), 0.0f, g, 0.2f);
	// The pad the helicopters land on.
	b.tint = kTarmac;
	b.plates = 2.2f;
	b.plate(rect(0.0f, 40.0f, -36.6f, 9.6f), 0.0f, g, 0.2f);
	b.plates = 1.25f;
	const float m = g + 0.07f;
	b.tint = kWhiteLine;
	outline(b, 5.2f, 36.0f, -35.8f, 4.4f, m, 0.7f);
	outline(b, 8.6f, 32.6f, -32.4f, 1.0f, m, 0.6f);
	++b.shape;
	for (int i = 0; i < 40; ++i) // red bars between the two lines
	{
		b.tint = kRedLine;
		const float a = static_cast<float>(i);
		if (i < 16)
			for (float x : { 6.0f, 33.3f })
				b.face({ { x, -34.6f + 2.4f * a, m }, { x + 2.5f, -33.6f + 2.4f * a, m }, { x + 2.5f, -32.2f + 2.4f * a, m }, { x, -33.2f + 2.4f * a, m } });
		else if (i < 27)
			for (float y : { -35.0f, 1.7f })
				b.face({ { 8.6f + 2.3f * (a - 16.0f), y, m }, { 10.0f + 2.3f * (a - 16.0f), y, m }, { 9.0f + 2.3f * (a - 16.0f), y + 2.5f, m }, { 7.6f + 2.3f * (a - 16.0f), y + 2.5f, m } });
	}
	b.tint = kYellowLine;
	circle(b, 20.6f, -15.6f, 9.8f, 0.7f, m, 32);
	stripe(b, 20.2f, 21.0f, -31.0f, -27.0f, m);
	stripe(b, 20.2f, 21.0f, -4.0f, 0.2f, m);
	b.tint = kWhiteLine;
	stripe(b, 12.4f, 28.8f, -16.9f, -14.4f, m + 0.02f);
	stripe(b, 19.4f, 21.8f, -23.6f, -16.9f, m + 0.02f);
	stripe(b, 19.4f, 21.8f, -14.4f, -7.8f, m + 0.02f);

	// The long store.
	hall(b, -36.0f, 41.8f, 12.0f, 36.8f, g, 18.8f, 5.6f);
	b.tint = kCast;
	b.loft({ rectAt(-40.0f, 46.0f, 8.6f, 40.2f, 0.0f), rectAt(-38.0f, 43.8f, 10.4f, 38.4f, 5.4f) }, false);
	bow(b, -35.6f, 41.4f, 37.2f, 27.6f, 21.0f, 4.0f, 8);
	bow(b, -35.6f, 41.4f, 11.6f, 21.6f, 21.0f, 4.0f, 8);
	const struct { float x; const char *joint; } fans[3] = { { 37.4f, "FAN05" }, { 7.5f, "FAN06" }, { -25.1f, "FAN08" } };
	for (const auto &f : fans)
	{
		fan(b, { f.x, 24.7f, 25.0f }, 2.1f, f.joint, 4.4f);
		cooler(b, f.x - 6.6f, f.x - 2.8f, 22.5f, 26.9f, 20.9f, 2.6f);
	}
	mast(b, { -20.0f, 23.4f, 21.0f }, 26.0f);
	mast(b, { -20.0f, 26.4f, 21.0f }, 15.0f);
	b.tint = kTrim;
	for (float x : { 28.4f, 13.8f, -6.8f, -21.0f })
		for (float y : { 11.4f, 37.4f })
		{
			b.box(x - 0.7f, x + 0.7f, y - 0.7f, y + 0.7f, 5.2f, 21.6f, 0.2f);
			b.box(x - 1.0f, x + 1.0f, y - 1.2f, y + 1.2f, 21.2f, 22.4f, 0.25f);
		}
	windows(b, { 41.8f, 18.0f, 12.6f }, kOnFront, { 0.0f, 3.9f, 0.0f }, 2);
	windows(b, { 41.8f, 28.0f, 12.6f }, kOnFront, { 0.0f, 3.9f, 0.0f }, 2);
	windows(b, { -36.0f, 20.0f, 12.6f }, kOnBack, { 0.0f, -3.9f, 0.0f }, 2);
	windows(b, { -36.0f, 32.0f, 12.6f }, kOnBack, { 0.0f, -3.9f, 0.0f }, 2);
	auto dock = [&](float x, float wall, float side, float w) {
		const V3 right = side > 0.0f ? kOnLeft : kFore;
		const float out = 3.4f * side;
		b.tint = kStone;
		for (float s : { -1.0f, 1.0f })
			b.box(x + s * w * 0.5f - 1.0f, x + s * w * 0.5f + 1.0f, std::min(wall, wall + out), std::max(wall, wall + out), 0.0f, 13.6f, 0.2f);
		b.box(x - w * 0.5f - 1.6f, x + w * 0.5f + 1.6f, std::min(wall, wall + out * 1.15f), std::max(wall, wall + out * 1.15f), 13.4f, 15.6f, 0.25f);
		shutter(b, { x, wall + out * 0.3f, g }, right, w - 2.0f, 12.6f, kWhiteTin);
		b.tint = kGrille;
		b.box(x - w * 0.5f + 1.0f, x + w * 0.5f - 1.0f, std::min(wall, wall + out * 0.3f), std::max(wall, wall + out * 0.3f), 0.0f, 13.4f);
		lit(b, { x, wall + out * 1.15f, 14.5f }, right, kUp, 2.4f, 0.8f);
	};
	for (float x : { 36.0f, 21.2f, 6.2f })
		dock(x, 10.6f, -1.0f, 10.6f);
	dock(3.8f, 38.2f, 1.0f, 10.6f);
	emblem(b, { 3.8f, 36.8f, 17.4f }, kOnLeft, kUp, 2.9f);

	// The small store: its bows run the other way.
	hall(b, -30.4f, 2.6f, -45.8f, -23.4f, g, 12.4f, 3.6f);
	crosswise(b, { 0.0f, 0.0f, 0.0f }); // (x is the world's y, y its -x)
	skylights(b, -45.4f, -23.8f, -2.6f, 15.0f, 10.0f, 18.2f, 3, 2);
	skylights(b, -45.4f, -23.8f, 30.4f, 15.0f, 17.8f, 18.2f, 3, 2);
	b.tint = kSteel;
	for (float x : { -45.4f, -23.8f })
	{
		truss(b, { x, 10.0f, 14.6f }, { x, 17.8f, 14.6f }, { 0.0f, 0.0f, 3.2f }, 2, 0.2f);
		bar(b, { x, -2.0f, 14.6f }, { x, 10.0f, 14.6f }, 0.2f);
		bar(b, { x, 29.8f, 14.6f }, { x, 17.8f, 14.6f }, 0.2f);
	}
	b.level();
	cooler(b, -16.0f, -12.2f, -44.2f, -39.4f, 14.6f, 2.4f);
	windows(b, { -30.4f, -28.5f, 9.0f }, kOnBack, { 0.0f, -11.0f, 0.0f }, 2);
	windows(b, { -24.0f, -45.8f, 9.0f }, kFore, { 9.0f, 0.0f, 0.0f }, 3);
	door(b, { -14.0f, -23.4f, g + 0.3f }, kOnLeft, 4.0f, 8.0f);
	b.tint = kDoor;
	pipe(b, { { 3.4f, -44.0f, 11.6f }, { 3.4f, -36.0f, 10.4f }, { 3.4f, -36.0f, 3.0f } }, 0.4f, 6);

	// The tank.
	b.tint = kCast;
	b.loft({ rectAt(1.0f, 20.4f, -55.0f, -37.0f, 0.0f), rectAt(2.4f, 19.0f, -53.6f, -38.4f, 3.2f) }, false);
	b.tint = { 0.60f, 0.60f, 0.57f, 0.8f, 0.0f, Concrete };
	b.turned({ 10.6f, -46.2f, 3.0f }, { 10.6f, -46.2f, 21.6f }, { { 0.0f, 8.4f }, { 0.32f, 8.4f }, { 0.33f, 8.6f }, { 0.36f, 8.6f }, { 0.37f, 8.4f }, { 0.68f, 8.4f }, { 0.69f, 8.6f }, { 0.72f, 8.6f }, { 0.73f, 8.4f }, { 1.0f, 8.4f } }, 20, false);
	b.tint = kRust;
	b.turned({ 10.6f, -46.2f, 21.2f }, { 10.6f, -46.2f, 23.6f }, { { 0.0f, 8.4f }, { 0.0f, 9.1f }, { 0.8f, 9.1f }, { 1.0f, 8.8f }, { 1.0f, 8.0f }, { 0.55f, 7.9f } }, 20, false);
	b.tint = { 0.34f, 0.40f, 0.36f, 0.35f, 0.0f, Smooth, 0.55f, 0.58f, 0.55f, 0.22f };
	b.turned({ 10.6f, -46.2f, 20.0f }, { 10.6f, -46.2f, 22.4f }, { { 1.0f, 8.0f }, { 1.0f, 0.0f } }, 20, false);
	ladder(b, { 10.6f, -56.2f, 0.4f }, { 10.6f, -55.6f, 24.4f }, kFore, 2.6f);

	// The yard.
	b.tint = kCast;
	b.box(-11.0f, -0.8f, 0.4f, 8.8f, g, 3.0f, 0.3f);
	cooler(b, -9.6f, -2.2f, 1.6f, 7.6f, 3.0f, 4.0f);
	b.tint = kIron;
	b.turned({ -5.9f, 4.6f, 7.0f }, { -5.9f, 4.6f, 12.2f }, { { 0.0f, 1.8f }, { 0.12f, 1.8f }, { 0.14f, 1.1f }, { 0.86f, 1.1f }, { 0.88f, 1.4f }, { 1.0f, 1.4f }, { 1.0f, 0.9f }, { 0.8f, 0.8f } }, 10);
	b.tint = kClad;
	b.box(-28.0f, -15.2f, 3.4f, 11.6f, g, 7.0f);
	b.tint = kDoor;
	b.block({ { { -28.6f, 2.6f, 6.8f }, { -14.6f, 2.6f, 6.8f }, { -14.6f, 12.0f, 10.2f }, { -28.6f, 12.0f, 10.2f } }, { { -28.6f, 2.6f, 7.4f }, { -14.6f, 2.6f, 7.4f }, { -14.6f, 12.0f, 10.8f }, { -28.6f, 12.0f, 10.8f } } });
	b.stamps.clear();
	for (int i = 0; i < 9; ++i)
		b.stamps.push_back({ b.part, { 1.62f * static_cast<float>(i), 0.0f, 0.0f } });
	bar(b, { -28.0f, 2.8f, 7.6f }, { -28.0f, 11.8f, 10.9f }, 0.3f);
	b.use(kDoor);
	door(b, { -25.0f, 3.4f, g }, kFore, 3.0f, 5.4f);
	b.tint = kGrille;
	b.turned({ -19.0f, 3.4f, 4.4f }, { -19.0f, 3.0f, 4.4f }, { { 0.0f, 1.6f }, { 1.0f, 1.6f } }, 10);
	b.tint = kYellowLine;
	outline(b, -31.0f, -23.8f, -13.6f, -7.2f, m, 0.4f);
	hatching(b, -15.8f, -14.6f, -4.6f, 1.0f, m, 0.8f);
	stripe(b, -6.8f, -0.4f, -10.0f, -9.6f, m);
	stripe(b, -6.8f, -0.4f, -19.6f, -19.2f, m);
	const Tint dark = { 0.22f, 0.20f, 0.17f, 0.9f, 0.0f, Wood };
	crate(b, { -28.6f, -4.0f, g }, 4.6f, 4.6f, 4.4f, 8.0f);
	crate(b, { -28.8f, -21.0f, g }, 3.8f, 3.6f, 3.6f, -5.0f);
	crate(b, { -28.0f, -17.0f, g }, 3.2f, 3.2f, 3.0f, 3.0f, dark);
	crate(b, { -28.4f, 0.6f, g }, 3.2f, 2.8f, 2.4f, 25.0f, dark);
	crate(b, { -12.2f, -21.6f, g }, 1.8f, 1.8f, 1.8f, 40.0f, dark);
	fence(b, { { -36.0f, 8.6f }, { -36.0f, -53.4f }, { 0.0f, -53.4f } }, 0.2f);
}

// The crane that sorts the crates at the Supply Center.
void supplyCrane(Builder &b)
{
	begin(b);
	b.on("HOUSE", "BOX28", "BOX28");
	b.tint = kTrim;
	b.box(-8.0f, -3.4f, 3.0f, 8.2f, 14.0f, 16.8f, 0.2f);
	b.tint = kTin;
	b.louvre({ -3.4f, 5.6f, 15.2f }, kOnFront, kUp, 4.4f, 1.8f, 4, 0.16f);
	b.louvre({ -8.0f, 5.6f, 15.2f }, kOnBack, kUp, 4.4f, 1.8f, 4, 0.16f);
	b.box(-8.4f, -3.0f, 2.6f, 8.6f, 16.6f, 17.4f, 0.25f);
	b.on("JIB", "BOX47", "BOX47");
	b.tint = { 0.68f, 0.31f, 0.08f, 0.55f, 0.0f, Painted };
	b.block({ { { -6.9f, 3.6f, 15.2f }, { -4.3f, 3.6f, 15.2f }, { -4.3f, 3.6f, 17.0f }, { -6.9f, 3.6f, 17.0f } }, { { -6.4f, -4.0f, 15.7f }, { -4.8f, -4.0f, 15.7f }, { -4.8f, -4.0f, 16.9f }, { -6.4f, -4.0f, 16.9f } }, { { -6.1f, -22.8f, 16.0f }, { -5.1f, -22.8f, 16.0f }, { -5.1f, -22.8f, 16.8f }, { -6.1f, -22.8f, 16.8f } } });
	b.on("CABLE", "NGON01", "NGON01");
	b.tint = kIron;
	bar(b, { -5.6f, -9.3f, 13.6f }, { -5.6f, -9.3f, 16.0f }, 0.14f);
	b.on("BLOCK", "HOUSECOLOR03", "HOUSECOLOR03");
	b.tint = kTeam;
	b.turned({ -5.7f, -9.3f, 11.8f }, { -5.7f, -9.3f, 14.6f }, { { 0.0f, 0.8f }, { 0.25f, 1.6f }, { 0.75f, 1.6f }, { 1.0f, 0.7f } }, 10);
	for (int side = 0; side < 2; ++side)
	{
		const float s = side ? 1.0f : -1.0f;
		b.on(side ? "CLAWL" : "CLAWR", side ? "BOX709" : "BOX708", side ? "BOX709" : "BOX708");
		b.tint = kSteel;
		const float y = -9.3f;
		++b.shape;
		b.block({ { { -6.2f, y + s * 0.8f, 12.0f }, { -5.2f, y + s * 0.8f, 12.0f }, { -5.2f, y + s * 1.4f, 12.8f }, { -6.2f, y + s * 1.4f, 12.8f } }, { { -6.2f, y + s * 2.6f, 11.0f }, { -5.2f, y + s * 2.6f, 11.0f }, { -5.2f, y + s * 3.1f, 11.6f }, { -6.2f, y + s * 3.1f, 11.6f } }, { { -6.2f, y + s * 2.5f, 9.4f }, { -5.2f, y + s * 2.5f, 9.4f }, { -5.2f, y + s * 3.1f, 9.2f }, { -6.2f, y + s * 3.1f, 9.2f } }, { { -6.0f, y + s * 1.7f, 8.4f }, { -5.4f, y + s * 1.7f, 8.4f }, { -5.4f, y + s * 2.0f, 8.2f }, { -6.0f, y + s * 2.0f, 8.2f } } });
	}
	const struct { const char *name; V3 at; float w, d, h; } boxes[3] = { { "BOX48", { -5.9f, -9.3f, 7.6f }, 4.8f, 4.0f, 3.6f }, { "BOX02", { -5.9f, -9.3f, 7.6f }, 4.8f, 4.0f, 3.6f }, { "BOX01", { 15.8f, -12.9f, 0.9f }, 7.0f, 7.0f, 3.2f } };
	int nth = 0;
	for (const auto &c : boxes)
	{
		b.variant = nth == 1 ? 2 : 0; // (the first two lie in one place, never both seen)
		b.on(c.name, c.name, c.name);
		crate(b, c.at, c.w, c.d, c.h, 0.0f);
		b.variant = 0;
		++nth;
	}
}
void supplyBelts(Builder &b)
{
	begin(b);
	b.on("BODY", "");
	belt(b, -25.8f, -18.4f, -31.0f, 7.0f, 4.0f, 5.6f);
	belt(b, -8.6f, -1.2f, -38.0f, 0.0f, 4.0f, 5.6f);
}

// The Command Center's radar: a lattice tower, the dish on top turned by the game.
void radar(Builder &b)
{
	begin(b);
	const V3 c = { 30.1f, -49.4f, 0.0f };
	for (int stage = 0; stage < 2; ++stage)
	{
		b.on(stage ? "UPPER" : "BODY", stage ? "TOP INNER" : "BOTTOM TOWER");
		const float r0 = stage ? 3.4f : 4.0f, r1 = stage ? 3.0f : 3.7f, z0 = stage ? 21.0f : 1.2f, z1 = stage ? 41.0f : 21.6f;
		for (int k = 0; k < 4; ++k)
		{
			const float a = 1.5707963f * static_cast<float>(k) + 0.785398f, e = a + 1.5707963f;
			auto at = [&](float angle, float z) { const float r = (r0 + (r1 - r0) * (z - z0) / (z1 - z0)) * 1.35f; return V3{ c.x + r * std::cos(angle), c.y + r * std::sin(angle), z }; };
			b.tint = kWhiteTin;
			bar(b, at(a, z0), at(a, z1), 0.42f);
			const int bays = 4;
			for (int i = 0; i < bays; ++i)
			{
				const float s = z0 + (z1 - z0) * static_cast<float>(i) / static_cast<float>(bays), t = z0 + (z1 - z0) * static_cast<float>(i + 1) / static_cast<float>(bays);
				bar(b, at(a, t), at(e, t), 0.26f);
				bar(b, at(a, s), at(e, t), 0.2f);
				bar(b, at(e, s), at(a, t), 0.2f);
			}
		}
	}
	b.on("SHAFT", "BUILDING");
	b.tint = kDarkTin;
	b.box(c.x - 1.3f, c.x + 1.3f, c.y - 1.3f, c.y + 1.3f, 1.2f, 53.0f, 0.2f);
	b.on("NEST", "CROWS NEST");
	b.tint = kWhiteTin;
	b.loft({ rectAt(c.x - 3.0f, c.x + 3.0f, c.y - 3.0f, c.y + 3.0f, 40.6f), rectAt(c.x - 3.6f, c.x + 3.6f, c.y - 3.6f, c.y + 3.6f, 41.4f), rectAt(c.x - 3.6f, c.x + 3.6f, c.y - 3.6f, c.y + 3.6f, 42.2f) });
	for (float x : { -2.6f, 2.6f })
		for (float y : { -2.6f, 2.6f })
			bar(b, { c.x + x, c.y + y, 42.0f }, { c.x + x * 0.8f, c.y + y * 0.8f, 53.2f }, 0.34f);
	for (float y : { -2.4f, 2.4f })
		truss(b, { c.x - 2.4f, c.y + y, 42.4f }, { c.x - 2.2f, c.y + y, 53.0f }, { 4.7f, 0.0f, 0.0f }, 4, 0.18f);
	for (float x : { -2.4f, 2.4f })
		truss(b, { c.x + x, c.y - 2.4f, 42.4f }, { c.x + x, c.y - 2.2f, 53.0f }, { 0.0f, 4.7f, 0.0f }, 4, 0.18f);
	railing(b, { c.x - 3.4f, c.y - 3.4f, 42.2f }, { c.x + 3.4f, c.y - 3.4f, 42.2f }, 2.4f, 3);
	railing(b, { c.x - 3.4f, c.y + 3.4f, 42.2f }, { c.x + 3.4f, c.y + 3.4f, 42.2f }, 2.4f, 3);
	b.tint = kTin;
	b.box(c.x - 3.4f, c.x + 3.4f, c.y - 3.4f, c.y + 3.4f, 53.0f, 54.2f, 0.3f);
	b.turned({ c.x, c.y, 54.0f }, { c.x, c.y, 58.6f }, { { 0.0f, 2.2f }, { 0.4f, 1.6f }, { 1.0f, 1.6f } }, 12);
	b.on("DISH", "RADARDISH", "RADARDISH");
	// It looks up to the front, as the original's does at rest.
	b.aim({ 30.6f, -49.4f, 58.8f }, 42.0f, 0.0f);
	b.tint = kTeam;
	b.box(-1.6f, 1.6f, -2.2f, 2.2f, -2.0f, 2.0f, 0.4f);
	b.tint = kWhiteTin;
	b.turned({ 1.0f, 0.0f, 0.0f }, { 7.6f, 0.0f, 0.0f }, { { 0.0f, 1.2f }, { 0.1f, 4.4f }, { 0.35f, 8.0f }, { 0.65f, 10.2f }, { 1.0f, 11.8f }, { 1.03f, 11.6f } }, 24, false);
	b.tint = kDish;
	b.turned({ 1.0f, 0.0f, 0.0f }, { 7.6f, 0.0f, 0.0f }, { { 1.03f, 11.6f }, { 0.7f, 10.0f }, { 0.4f, 7.8f }, { 0.16f, 4.2f }, { 0.08f, 0.0f } }, 24, false);
	b.tint = kSteel;
	for (int k = 0; k < 3; ++k)
	{
		const float a = 2.0943951f * static_cast<float>(k);
		bar(b, { 5.0f, 9.0f * std::cos(a), 9.0f * std::sin(a) }, { 14.0f, 0.0f, 0.0f }, 0.16f);
	}
	b.turned({ 13.0f, 0.0f, 0.0f }, { 15.6f, 0.0f, 0.0f }, { { 0.0f, 0.4f }, { 0.3f, 1.0f }, { 1.0f, 0.9f } }, 10);
}
// The Command Center's garage door.
void garageDoor(Builder &b)
{
	begin(b);
	b.on("BODY", "GARAGE DOOR");
	shutter(b, { 2.75f, 34.0f, -20.3f }, kOnFront, 26.6f, 19.6f, kDarkTin);
	b.tint = kIron;
	b.box(2.4f, 2.75f, 20.7f, 47.3f, -20.3f, -0.7f);
}

// Where the helicopters come down: lines, red bars between them, the cross.
void landing(Builder &b, float x0, float x1, float y0, float y1, float z)
{
	b.tint = kWhiteLine;
	outline(b, x0, x1, y0, y1, z, 0.9f);
	outline(b, x0 + 5.2f, x1 - 5.2f, y0 + 5.2f, y1 - 5.2f, z, 0.8f);
	b.tint = kRedLine;
	++b.shape;
	for (float y = y0 + 1.2f; y + 3.2f < y1; y += 3.4f)
		for (float x : { x0 + 1.1f, x1 - 5.0f })
			b.face({ { x, y, z }, { x + 3.9f, y + 1.4f, z }, { x + 3.9f, y + 3.2f, z }, { x, y + 1.8f, z } });
	for (float x = x0 + 6.0f; x + 3.2f < x1 - 5.0f; x += 3.4f)
		for (float y : { y0 + 1.1f, y1 - 5.0f })
			b.face({ { x + 1.4f, y, z }, { x + 3.2f, y, z }, { x + 1.8f, y + 3.9f, z }, { x, y + 3.9f, z } });
	const float x = (x0 + x1) * 0.5f, y = (y0 + y1) * 0.5f, r = std::min(x1 - x0, y1 - y0) * 0.335f;
	b.tint = kYellowLine;
	circle(b, x, y, r, 0.9f, z, 36);
	stripe(b, x0 + 7.0f, x - r - 2.0f, y - 0.5f, y + 0.5f, z);
	stripe(b, x + r + 2.0f, x1 - 7.0f, y - 0.5f, y + 0.5f, z);
	b.tint = kWhiteLine;
	stripe(b, x - r * 0.72f, x + r * 0.72f, y - 2.0f, y + 2.0f, z + 0.02f);
	stripe(b, x - 2.0f, x + 2.0f, y - r * 0.8f, y - 2.0f, z + 0.02f);
	stripe(b, x - 2.0f, x + 2.0f, y + 2.0f, y + r * 0.8f, z + 0.02f);
}

void airfield(Builder &b)
{
	begin(b);
	b.gives(-96.0f, -16.0f, 21.0f);
	b.gives(12.0f, 58.0f, 17.0f);
	b.gives(-86.0f, -56.0f, 15.0f);
	const float g = 0.6f, m = g + 0.08f;
	b.tint = kTarmac;
	b.plates = 2.6f;
	b.plate(rect(-78.0f, 113.0f, -66.6f, 4.6f), 0.0f, g, 0.15f);
	b.plate(rect(-36.4f, 26.4f, 4.5f, 42.0f), 0.0f, g, 0.15f);
	b.plate(rect(35.4f, 98.6f, 16.8f, 67.2f), 0.0f, g, 0.15f);
	b.plates = 1.25f;
	landing(b, 38.0f, 96.4f, 19.0f, 65.0f, m);

	// The runways.
	b.tint = kYellowLine;
	stripe(b, -74.0f, -36.4f, 1.4f, 2.3f, m);
	stripe(b, -36.4f, 26.4f, 1.4f, 2.3f, m);
	stripe(b, 26.4f, 112.0f, 1.4f, 2.3f, m);
	stripe(b, -74.0f, 112.0f, -64.6f, -63.7f, m);
	for (float y : { -28.0f, -34.4f })
	{
		stripe(b, 24.0f, 112.0f, y, y + 0.9f, m);
		stripe(b, -74.0f, -43.0f, y, y + 0.9f, m);
	}
	for (int side = 0; side < 2; ++side)
	{
		const float y0 = side ? -63.4f : -27.0f, y1 = side ? -34.6f : 1.2f;
		stripe(b, 24.8f, 26.0f, y0, y1, m);
		stripe(b, 33.8f, 35.0f, y0, y1, m);
		++b.shape;
		for (float y = y0 + 0.5f; y + 5.0f < y1; y += 3.7f)
			b.face({ { 26.0f, y + 3.0f, m }, { 33.8f, y, m }, { 33.8f, y + 1.9f, m }, { 26.0f, y + 4.9f, m } });
	}
	circle(b, -9.0f, -31.2f, 33.4f, 1.0f, m, 48);
	circle(b, -9.0f, -31.2f, 11.2f, 0.9f, m, 28);
	for (float turn : { 0.0f, 3.1415927f }) // the way round
	{
		auto at = [&](float a, float r) { return V3{ -9.0f + r * std::cos(turn + a), -31.2f + r * std::sin(turn + a), m + 0.02f }; };
		++b.shape;
		for (int i = 0; i < 4; ++i)
			b.face({ at(-0.35f - 0.12f * static_cast<float>(i + 1), 20.6f), at(-0.35f - 0.12f * static_cast<float>(i + 1), 23.0f), at(-0.35f - 0.12f * static_cast<float>(i), 23.0f), at(-0.35f - 0.12f * static_cast<float>(i), 20.6f) });
		b.face({ at(-0.35f, 18.6f), at(-0.35f, 25.0f), at(-0.10f, 21.8f) });
	}
	b.tint = kWhiteLine;
	for (int i = 0; i < 14; ++i)
		if (i % 7 != 6)
			circle(b, -9.0f, -31.2f, 22.3f, 0.9f, m, 2, 0.4488f * static_cast<float>(i), 0.4488f * static_cast<float>(i) + 0.2f);
	for (float y : { -6.2f, -19.6f, -42.0f, -55.8f })
		for (int i = 0; i < 5; ++i)
			stripe(b, 41.0f + 14.0f * static_cast<float>(i), 47.0f + 14.0f * static_cast<float>(i), y - 0.6f, y + 0.6f, m);
	for (float y : { -12.6f, -49.4f })
		stripe(b, -74.0f, -39.0f, y - 0.5f, y + 0.5f, m);
	for (float x : { -34.0f, -4.6f }) // the bays before the hangars
	{
		b.tint = kWhiteLine;
		for (float side : { 0.0f, 1.0f })
		{
			const float e = x + side * 24.0f, d = side > 0.0f ? -1.0f : 1.0f;
			stripe(b, std::min(e, e + d), std::max(e, e + d), 4.6f, 11.4f, m);
			stripe(b, std::min(e + d, e + d * 5.0f), std::max(e + d, e + d * 5.0f), 4.6f, 5.6f, m);
		}
		b.tint = kYellowLine;
		stripe(b, x + 26.6f, x + 27.6f, 2.3f, 38.0f, m);
	}
	stripe(b, -36.0f, -35.0f, 2.3f, 38.0f, m);
	// Kerbs and their lamps.
	b.tint = kCast;
	b.loft({ rectAt(26.4f, 113.0f, 3.3f, 5.7f, 0.0f), rectAt(26.6f, 112.8f, 3.8f, 5.2f, 3.6f) }, false);
	b.loft({ rectAt(-75.0f, -36.4f, 3.3f, 5.7f, 0.0f), rectAt(-74.8f, -36.6f, 3.8f, 5.2f, 3.6f) }, false);
	b.loft({ rectAt(35.0f, 113.0f, -32.6f, -29.8f, 0.0f), rectAt(35.2f, 112.8f, -32.0f, -30.4f, 3.6f) }, false);
	b.loft({ rectAt(-75.0f, 113.0f, -68.2f, -65.8f, 0.0f), rectAt(-74.8f, 112.8f, -67.7f, -66.3f, 3.6f) }, false);
	for (int i = 0; i < 8; ++i)
		for (float y : { 4.5f, -31.2f, -67.0f })
		{
			const V3 at = { 39.0f + 10.2f * static_cast<float>(i), y, 3.5f };
			b.tint = kIron;
			b.box(at.x - 0.5f, at.x + 0.5f, y - 0.5f, y + 0.5f, 3.4f, 4.8f, 0.12f);
			lit(b, { at.x - 0.55f, y, 4.2f }, kOnBack, kUp, 0.8f, 0.9f);
		}

	// The two bowed hangars.
	for (float x : { 10.4f, -21.0f })
	{
		crosswise(b, { 0.0f, 0.0f, 0.0f });
		vault(b, 43.0f, 72.0f, -x, 14.6f, 0.0f, 13.6f, 5, kDarkTin);
		arch(b, 41.4f, 43.4f, -x, 14.6f, 0.0f, 13.6f, 1.1f);
		b.level();
		b.tint = kBore;
		b.plaque({ x, 42.9f, 6.0f }, kFore, kUp, 27.0f, 11.6f, 0.15f);
		b.tint = kWhiteTin;
		b.plaque({ x, 72.0f, 5.0f }, kOnLeft, kUp, 22.0f, 10.0f, 0.15f);
		shutter(b, { x, 72.2f, 0.4f }, kOnLeft, 14.0f, 8.6f, kDarkTin);
	}
	b.tint = kIron;
	for (float x : { 11.0f, -21.6f })
		b.box(x - 1.6f, x + 1.6f, 47.0f, 65.0f, 13.4f, 14.4f, 0.2f);
	for (float y : { 48.4f, 63.4f })
	{
		b.tint = kSteel;
		pipe(b, { { 11.0f, y, 14.4f }, { 11.0f, y, 16.2f }, { -21.6f, y, 16.2f }, { -21.6f, y, 14.4f } }, 0.5f, 8);
		cooler(b, y > 50.0f ? -2.0f : -9.0f, y > 50.0f ? 2.0f : -5.0f, y - 1.1f, y + 1.1f, 15.0f, 2.4f);
	}
	b.grating({ -23.0f, 52.4f, 15.2f }, { 12.4f, 52.4f, 15.2f }, { 12.4f, 55.2f, 15.2f }, { -23.0f, 55.2f, 15.2f });
	b.tint = kIron;
	for (float y : { 52.4f, 55.2f })
		b.box(-23.0f, 12.4f, y - 0.2f, y + 0.2f, 14.6f, 15.3f);
	railing(b, { -23.0f, 52.4f, 15.2f }, { 12.4f, 52.4f, 15.2f }, 2.6f, 7);
	railing(b, { -23.0f, 55.2f, 15.2f }, { 12.4f, 55.2f, 15.2f }, 2.6f, 7);

	// The great hangar.
	hall(b, -111.6f, -77.4f, -65.8f, 1.8f, 0.0f, 23.0f, 4.0f);
	for (float y : { -49.2f, -13.2f })
	{
		b.tint = kBore;
		Line hole;
		for (int k = 0; k <= 10; ++k)
		{
			const float a = 3.1415927f * static_cast<float>(k) / 10.0f;
			hole.push_back({ 13.4f * std::copysign(std::pow(std::fabs(std::cos(a)), 0.8f), std::cos(a)), 17.6f * std::pow(std::sin(a) + 1e-6f, 0.8f) - 1.0f });
		}
		b.plaque({ -77.4f, y, 1.0f }, kOnFront, kUp, hole, 0.25f);
		arch(b, -77.4f, -74.6f, y, 13.4f, 0.0f, 17.6f, 2.0f);
		b.tint = kTrim;
		b.plaque({ -77.4f, y, 20.8f }, kOnFront, kUp, 8.0f, 1.2f, 0.9f, 0.15f);
		lit(b, { -76.5f, y, 20.8f }, kOnFront, kUp, 7.4f, 0.8f);
	}
	bow(b, -111.0f, -78.0f, 1.8f, -5.6f, 25.2f, 3.6f, 3);
	bow(b, -111.0f, -78.0f, -65.8f, -58.4f, 25.2f, 3.6f, 3);
	for (float y : { -16.0f, -47.8f })
	{
		b.tint = kTrim;
		b.box(-110.6f, -78.6f, y - 8.2f, y + 8.2f, 24.6f, 26.0f, 0.15f);
		skylights(b, -111.0f, -78.0f, y - 8.8f, 26.4f, y, 29.6f, 3, 2);
		skylights(b, -111.0f, -78.0f, y + 8.8f, 26.4f, y, 29.6f, 3, 2);
	}
	b.tint = kFelt;
	b.box(-110.6f, -78.6f, -38.6f, -25.2f, 24.4f, 25.6f, 0.15f);
	fan(b, { -84.4f, -30.6f, 27.9f }, 2.2f, "FAN01", 2.6f);
	fan(b, { -91.7f, -30.6f, 27.9f }, 2.2f, "FAN02", 2.6f);
	cooler(b, -100.0f, -96.4f, -32.6f, -28.8f, 25.5f, 2.6f);
	vent(b, -104.6f, -30.6f, 25.5f, 4.0f, 4.4f, 5);
	b.tint = kTin; b.tint.kind = Smooth;
	b.rod({ -76.4f, -66.0f, 26.6f }, { -76.4f, 2.0f, 26.6f }, 1.0f, 10);
	b.tint = kSteel;
	truss(b, { -77.6f, -58.0f, 25.2f }, { -77.6f, -6.0f, 25.2f }, { 0.0f, 0.0f, 3.4f }, 12, 0.2f);
	windows(b, { -111.6f, -5.0f, 13.6f }, kOnBack, { 0.0f, -7.4f, 0.0f }, 2);
	windows(b, { -111.6f, -28.0f, 13.6f }, kOnBack, { 0.0f, -7.4f, 0.0f }, 2);
	windows(b, { -111.6f, -58.0f, 13.6f }, kOnBack, { 0.0f, 1.0f, 0.0f }, 1);
	windows(b, { -106.0f, 1.8f, 13.6f }, kOnLeft, { 10.0f, 0.0f, 0.0f }, 3);
	ladder(b, { -113.4f, -21.6f, 0.0f }, { -113.0f, -21.6f, 26.0f }, kOnBack, 2.8f);
	ladder(b, { -81.0f, -67.8f, 0.0f }, { -81.0f, -67.4f, 26.0f }, kFore, 2.8f);
	b.tint = kStone;
	b.box(-104.6f, -88.6f, -72.8f, -66.4f, 0.0f, 7.6f, 0.4f);
	b.tint = kTrim;
	b.louvre({ -96.6f, -72.8f, 4.0f }, kFore, kUp, 11.0f, 4.2f, 5, 0.25f);
	b.tint = kGlass;
	b.plaque({ -91.0f, -69.6f, 7.6f }, kFore, kLeft, 3.0f, 4.4f, 0.12f);
	fan(b, { -96.8f, -69.6f, 9.2f }, 1.8f, "FAN03", 1.7f);
	fan(b, { -101.1f, -69.6f, 9.2f }, 1.8f, "FAN04", 1.7f);

	// The tower.
	const V3 t = { -75.6f, 30.8f, 0.0f };
	b.tint = kCast;
	b.plate(rect(-84.0f, -65.0f, 21.6f, 39.4f), 0.0f, 2.2f, 0.4f);
	b.tint = kWhiteTin;
	for (float x : { -5.2f, 5.2f })
		for (float y : { -5.2f, 5.2f })
			b.block({ { { t.x + x - 0.9f, t.y + y - 0.9f, 2.0f }, { t.x + x + 0.9f, t.y + y - 0.9f, 2.0f }, { t.x + x + 0.9f, t.y + y + 0.9f, 2.0f }, { t.x + x - 0.9f, t.y + y + 0.9f, 2.0f } }, { { t.x + x * 0.8f - 0.7f, t.y + y * 0.8f - 0.7f, 38.8f }, { t.x + x * 0.8f + 0.7f, t.y + y * 0.8f - 0.7f, 38.8f }, { t.x + x * 0.8f + 0.7f, t.y + y * 0.8f + 0.7f, 38.8f }, { t.x + x * 0.8f - 0.7f, t.y + y * 0.8f + 0.7f, 38.8f } } });
	b.tint = kSteel;
	for (int k = 0; k < 4; ++k)
	{
		const float a = 1.5707963f * static_cast<float>(k) + 0.785398f, e = a + 1.5707963f;
		for (float z : { 13.0f, 25.0f })
		{
			auto at = [&](float angle, float h) { const float r = 7.3f * (1.0f - 0.2f * h / 38.8f); return V3{ t.x + r * std::cos(angle), t.y + r * std::sin(angle), h }; };
			bar(b, at(a, z), at(e, z), 0.32f);
			bar(b, at(a, z), at(e, z + 12.0f), 0.18f);
			bar(b, at(e, z), at(a, z + 12.0f), 0.18f);
		}
	}
	b.tint = kTin; b.tint.kind = Smooth;
	b.box(t.x - 1.4f, t.x + 1.4f, t.y - 1.4f, t.y + 1.4f, 2.0f, 39.0f, 0.2f);
	ladder(b, { -69.4f, 30.8f, 2.2f }, { -70.6f, 30.8f, 39.0f }, kOnFront, 2.4f);
	auto six = [&](float r, float z) {
		Ring ring;
		for (int i = 0; i < 6; ++i)
			ring.push_back({ t.x + r * std::cos(1.0471976f * static_cast<float>(i)), t.y + r * std::sin(1.0471976f * static_cast<float>(i)), z });
		return ring;
	};
	b.tint = kTeam;
	b.loft({ six(7.6f, 38.4f), six(8.4f, 38.8f), six(8.4f, 40.4f), six(7.4f, 40.6f) });
	b.tint = kWhiteTin;
	b.loft({ six(7.2f, 40.4f), six(8.6f, 44.2f), six(8.6f, 44.8f) });
	b.tint = kGlass;
	b.loft({ six(8.2f, 44.6f), six(8.7f, 48.2f) });
	for (int i = 0; i < 6; ++i)
	{
		const float a = 1.0471976f * (static_cast<float>(i) + 0.5f);
		const V3 out = { std::cos(a), std::sin(a), 0.0f }, right = { -std::sin(a), std::cos(a), 0.0f };
		lit(b, t + out * 7.5f + kUp * 46.4f, right, unit(kUp + out * 0.12f), 7.2f, 2.6f);
		b.tint = kWhiteTin;
		const float c = 1.0471976f * static_cast<float>(i);
		bar(b, { t.x + 8.4f * std::cos(c), t.y + 8.4f * std::sin(c), 44.6f }, { t.x + 8.9f * std::cos(c), t.y + 8.9f * std::sin(c), 48.4f }, 0.34f);
	}
	b.tint = kWhiteTin;
	b.loft({ six(9.0f, 48.0f), six(9.6f, 48.4f), six(9.6f, 49.4f), six(8.8f, 49.8f) });
	b.tint = kFelt;
	b.loft({ six(8.6f, 49.7f), six(8.2f, 50.0f) }, false);
	cooler(b, -73.0f, -69.0f, 27.0f, 30.6f, 49.8f, 2.4f);
	cooler(b, -80.6f, -76.4f, 29.6f, 34.4f, 49.8f, 1.9f);
	mast(b, { -70.6f, 28.8f, 52.0f }, 20.4f, 0.28f);
	mast(b, { -77.8f, 32.0f, 51.5f }, 16.0f, 0.24f);

	// Bombs on their rack, and crates.
	b.tint = kRust; b.tint.r = 0.30f; b.tint.g = 0.24f; b.tint.b = 0.21f;
	for (float x : { -44.8f, -53.6f })
	{
		for (float y : { 25.4f, 40.2f })
			b.box(x - 0.8f, x + 0.8f, y - 0.8f, y + 0.8f, 0.0f, 9.0f, 0.15f);
		b.box(x - 0.7f, x + 0.7f, 24.6f, 41.0f, 8.2f, 9.6f, 0.15f);
		b.box(x - 0.7f, x + 0.7f, 24.6f, 41.0f, 3.4f, 4.4f, 0.15f);
		bar(b, { x, 25.4f, 0.4f }, { x, 40.2f, 8.4f }, 0.35f);
	}
	for (float z : { 6.4f, 11.6f })
		for (float y : { 28.4f, 32.8f, 37.2f })
		{
			b.tint = kWhiteTin;
			b.turned({ -57.0f, y, z }, { -42.6f, y, z }, { { 0.0f, 0.7f }, { 0.12f, 1.3f }, { 0.35f, 1.7f }, { 1.0f, 1.7f } }, 10);
			b.tint = kTeam;
			b.turned({ -42.8f, y, z }, { -39.6f, y, z }, { { 0.0f, 1.72f }, { 0.4f, 1.4f }, { 0.8f, 0.7f }, { 1.0f, 0.2f } }, 10);
			b.box(-58.4f, -55.0f, y - 1.9f, y + 1.9f, z - 0.12f, z + 0.12f);
			b.box(-58.4f, -55.0f, y - 0.12f, y + 0.12f, z - 1.9f, z + 1.9f);
		}
	const Tint olive = { 0.30f, 0.33f, 0.20f, 0.8f, 0.0f, Wood };
	crate(b, { -62.0f, 12.4f, 0.0f }, 9.4f, 13.0f, 4.0f, -28.0f, olive);
	crate(b, { -56.6f, 13.6f, 4.0f }, 9.0f, 12.6f, 4.0f, 32.0f, olive);
	fence(b, { { -36.6f, 57.4f }, { -100.0f, 57.4f }, { -100.0f, 4.6f } }, 0.0f, 10.0f);
}
void airfieldDoors(Builder &b, float y)
{
	begin(b);
	const struct { char piece; float z0, z1; } sheet[3] = { { 'C', 0.2f, 6.9f }, { 'B', 6.7f, 13.5f }, { 'A', 13.3f, 17.9f } };
	const bool first = y < -40.0f;
	static const char *const name[2][3] = { { "DOOR01C", "DOOR01B", "DOOR01A" }, { "DOOR02C", "DOOR02B", "DOOR02A" } };
	for (int i = 0; i < 3; ++i)
	{
		const char *const n = name[first ? 0 : 1][i];
		b.on(n, n, n);
		const float w = i == 2 ? 20.0f : i == 1 ? 25.2f : 26.0f;
		b.tint = kIron;
		b.box(-75.9f, -75.5f, y - w * 0.5f, y + w * 0.5f, sheet[i].z0, sheet[i].z1);
		shutter(b, { -75.5f, y, sheet[i].z0 }, kOnFront, w, sheet[i].z1 - sheet[i].z0, kWhiteTin);
	}
}
void airfieldDoorOne(Builder &b) { airfieldDoors(b, -49.2f); }
void airfieldDoorTwo(Builder &b) { airfieldDoors(b, -13.2f); }

// One of the bowed hangars' doors, as it hangs when it is shut.
void bowedDoor(Builder &b)
{
	b.tint = kDarkTin;
	Line shape;
	for (int k = 0; k <= 10; ++k)
	{
		const float a = 3.1415927f * static_cast<float>(k) / 10.0f;
		shape.push_back({ 14.4f * std::copysign(std::pow(std::fabs(std::cos(a)), 0.85f), std::cos(a)), 13.8f * std::pow(std::sin(a) + 1e-6f, 0.85f) });
	}
	b.plaque({ -21.26f, 41.4f, 0.2f }, kFore, kUp, shape, 0.7f, 0.15f);
	b.tint = kTrim;
	for (float x : { -12.0f, -4.0f, 4.0f, 12.0f })
		b.plaque({ -21.26f + x * 0.9f, 40.7f, 5.2f }, kFore, kUp, 0.7f, 9.6f, 0.25f, 0.08f);
	b.plaque({ -21.26f, 40.7f, 1.2f }, kFore, kUp, 27.0f, 0.8f, 0.3f, 0.08f);
	b.plaque({ -21.26f, 40.7f, 8.6f }, kFore, kUp, 23.0f, 0.7f, 0.3f, 0.08f);
	b.tint = kGlass;
	for (float x : { -7.2f, 0.0f, 7.2f })
		b.plaque({ -21.26f + x, 40.7f, 10.2f }, kFore, kUp, 4.0f, 1.6f, 0.12f);
}
struct Pose { V3 x, y, z, at; };
void pose(Builder &b, const Pose &p) { b.ax = p.x; b.ay = p.y; b.az = p.z; b.origin = p.at; }
const Pose kAsDrawn = { { 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, 0.0f } };
Pose lowered(float by) { Pose p = kAsDrawn; p.at.z = -by; return p; }

void hangarDoorOne(Builder &b)
{
	begin(b);
	b.on("BODY", "DOOR03", "DOOR03");
	bowedDoor(b);
}
// (The game's own model of the second one has it rolled up under the roof.)
void hangarDoorTwo(Builder &b)
{
	begin(b);
	b.on("BODY", "DOOR04", "DOOR04");
	pose(b, { { 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, -1.0f }, { 0.0f, 1.0f, 0.0f }, { 31.28f, 57.26f, 48.34f } });
	bowedDoor(b);
}

void strategyCenter(Builder &b)
{
	begin(b);
	b.gives(-34.0f, 18.0f, 16.0f);
	b.gives(40.0f, 22.0f, 13.0f);
	b.gives(14.0f, -2.0f, 12.0f);
	const float g = 0.6f, m = g + 0.08f;
	b.tint = kSlab;
	b.plate(rect(-63.0f, 64.0f, -48.0f, 41.0f), 0.0f, g, 0.25f);
	b.tint = kYellowLine;
	outline(b, 46.6f, 62.4f, 17.2f, 38.4f, m, 0.9f);
	outline(b, -59.5f, -50.5f, -10.0f, 16.6f, m, 0.8f);
	for (float y : { 34.6f, -46.4f })
	{
		outline(b, -44.4f, -21.6f, y, y + 4.8f, m, 0.8f);
		crosswise(b, { 0.0f, 0.0f, 0.0f });
		hatching(b, y + 0.8f, y + 4.0f, 22.4f, 43.6f, m, 1.6f);
		b.level();
	}
	b.tint = kPath;
	b.plates = 0.8f;
	b.plate(rect(46.4f, 63.8f, 6.6f, 15.6f), g, g + 0.35f, 0.12f);
	b.plates = 1.25f;

	// The front house: two bars and a middle with a raised roof.
	hall(b, 7.0f, 38.0f, -6.0f, 27.6f, g, 15.2f, 3.0f, false);
	for (int side = 0; side < 2; ++side)
	{
		const float x0 = side ? -0.2f : 38.0f, x1 = side ? 6.8f : 44.8f;
		hall(b, x0, x1, -8.8f, 30.2f, g, 14.2f, 3.0f);
		crosswise(b, { 0.0f, 0.0f, 0.0f });
		const float in = side ? -5.8f : -38.6f, out = side ? 0.2f : -45.0f; // (its foot outward)
		bow(b, -8.4f, 29.8f, out, in, 16.4f, 4.8f, 4);
		b.level();
	}
	b.tint = kTrim;
	for (int i = 0; i < 4; ++i)
		for (float y : { 23.4f, -5.8f })
			b.box(9.0f + 8.4f * static_cast<float>(i), 10.4f + 8.4f * static_cast<float>(i), y, y + 4.0f, 16.0f, 17.0f, 0.15f);
	b.tint = kClad;
	b.box(9.6f, 35.4f, -1.2f, 23.0f, 15.8f, 19.0f);
	b.tint = kTrim;
	b.frame(9.2f, 35.8f, -1.6f, 23.4f, 18.8f, 0.9f, 0.9f);
	b.tint = kFelt;
	b.box(10.2f, 34.8f, -0.8f, 22.6f, 18.8f, 19.2f);
	cooler(b, 22.4f, 30.6f, 3.0f, 9.4f, 19.0f, 4.4f);
	b.tint = kDarkTin;
	b.box(10.6f, 18.4f, 13.0f, 19.2f, 19.0f, 20.6f, 0.3f);
	b.tint = kGrille;
	b.plaque({ 15.4f, 17.4f, 20.6f }, kFore, kLeft, 2.6f, 2.2f, 0.08f);
	mast(b, { 15.4f, 14.8f, 20.6f }, 20.8f, 0.3f);
	mast(b, { 12.6f, 15.8f, 20.6f }, 14.6f, 0.3f);
	mast(b, { 17.0f, 18.4f, 20.6f }, 7.4f, 0.3f);
	windows(b, { 32.6f, 27.6f, 10.0f }, kOnLeft, { -7.4f, 0.0f, 0.0f }, 4);
	windows(b, { 9.8f, -6.0f, 10.0f }, kFore, { 7.4f, 0.0f, 0.0f }, 4);
	windows(b, { 44.8f, 25.4f, 9.6f }, kOnFront, { 0.0f, 1.0f, 0.0f }, 1);
	windows(b, { 44.8f, -3.0f, 9.6f }, kOnFront, { 0.0f, 1.0f, 0.0f }, 1);
	b.tint = kStone; // the porch
	b.box(44.0f, 47.0f, 4.2f, 6.4f, g, 14.0f, 0.3f);
	b.box(44.0f, 47.0f, 16.0f, 18.2f, g, 14.0f, 0.3f);
	b.box(44.0f, 47.4f, 3.8f, 18.6f, 13.4f, 16.0f, 0.3f);
	door(b, { 44.8f, 8.9f, g + 0.4f }, kOnFront, 4.4f, 10.0f);
	door(b, { 44.8f, 13.5f, g + 0.4f }, kOnFront, 4.4f, 10.0f);
	for (float y : { 22.2f, 0.0f })
	{
		b.tint = kCast;
		b.slab({ { 53.4f, g }, { 61.6f, g }, { 61.0f, g + 2.4f }, { 57.4f, 11.0f }, { 53.4f, 11.6f } }, y - 3.6f, y + 3.6f, 0.3f);
		emblem(b, { 59.4f, y, 6.9f }, kLeft, { -3.6f, 0.0f, 8.6f }, 3.9f);
	}
	// The covered way to the rear house.
	b.tint = kSteel;
	for (float x : { -5.6f, -12.4f })
		for (float y : { 4.4f, 13.8f })
			bar(b, { x, y, g }, { x, y, 15.4f }, 0.45f);
	b.tint = kTrim;
	for (float y : { 3.6f, 14.2f })
		b.box(-17.0f, 0.0f, y - 0.4f, y + 0.8f, 15.2f, 17.0f, 0.15f);
	for (float x : { -16.4f, -11.0f, -5.6f, -0.4f })
		b.box(x - 0.45f, x + 0.45f, 3.6f, 14.8f, 15.8f, 17.4f, 0.12f);
	b.tint = kFelt;
	b.box(-16.6f, 0.0f, 4.2f, 14.2f, 15.6f, 16.2f);
	door(b, { -17.4f, 9.1f, g + 0.4f }, kOnFront, 6.0f, 10.4f);

	// The rear house, its tin going all round the roof.
	hall(b, -48.4f, -17.4f, -33.2f, 26.4f, g, 16.6f, 4.2f);
	b.tint = kTin;
	{
		auto ring = [&](float x, float y, float z) { return rectAt(-32.9f - x, -32.9f + x, -3.4f - y, -3.4f + y, z); };
		b.loft({ ring(15.6f, 29.9f, 18.4f), ring(15.9f, 30.2f, 19.0f), ring(11.8f, 26.1f, 22.6f), ring(11.0f, 25.3f, 22.6f), ring(11.0f, 25.3f, 20.6f) }, false, false);
		b.tint = { 0.40f, 0.40f, 0.43f, 0.5f, 0.3f, Smooth };
		for (int i = 0; i < 6; ++i) // its ribs
			for (float side : { -1.0f, 1.0f })
			{
				const float y = -28.6f + 10.08f * static_cast<float>(i);
				bar(b, { -32.9f + side * 15.9f, y, 19.1f }, { -32.9f + side * 11.8f, y, 22.7f }, 0.36f);
				if (i < 3)
				{
					const float x = -41.4f + 8.5f * static_cast<float>(i);
					bar(b, { x, -3.4f + side * 30.2f, 19.1f }, { x, -3.4f + side * 26.1f, 22.7f }, 0.36f);
				}
			}
	}
	b.tint = kFelt;
	b.box(-43.8f, -22.0f, -28.6f, 21.8f, 20.0f, 20.8f);
	b.tint = kTrim;
	b.frame(-33.8f, -23.6f, -23.0f, 11.6f, 20.7f, 0.9f, 1.6f);
	b.frame(-42.2f, -35.0f, -18.4f, 4.0f, 20.7f, 0.9f, 1.2f);
	for (float y : { -14.2f, -5.6f, 3.0f })
		b.box(-33.2f, -24.2f, y - 0.5f, y + 0.5f, 20.7f, 22.2f, 0.12f);
	b.box(-41.6f, -35.6f, -7.7f, -6.7f, 20.7f, 21.8f, 0.12f);
	fan(b, { -36.4f, 6.9f, 23.0f }, 2.5f, "FAN02", 2.4f);
	fan(b, { -36.4f, -21.8f, 23.0f }, 2.5f, "FAN01", 2.4f);
	cooler(b, -45.0f, -36.8f, 15.8f, 22.4f, 20.8f, 4.2f);
	cooler(b, -47.4f, -42.6f, -18.0f, -9.4f, 20.8f, 3.6f);
	windows(b, { -21.6f, 26.4f, 11.0f }, kOnLeft, { -9.0f, 0.0f, 0.0f }, 3);
	windows(b, { -43.8f, -33.2f, 11.0f }, kFore, { 9.0f, 0.0f, 0.0f }, 3);
	windows(b, { -48.4f, 21.4f, 11.0f }, kOnBack, { 0.0f, -9.9f, 0.0f }, 6);
	windows(b, { -17.4f, 21.4f, 11.0f }, kOnFront, { 0.0f, -31.0f, 0.0f }, 2);
	windows(b, { -17.4f, -17.6f, 11.0f }, kOnFront, { 0.0f, -8.0f, 0.0f }, 2);

	// The pit of the gun, closed by its doors.
	b.tint = kCast;
	{
		auto ring = [&](float grow, float z) { return rectAt(4.8f - grow, 36.8f + grow, -36.2f - grow, -10.6f + grow, z); };
		b.loft({ ring(0.0f, g), ring(-1.4f, 5.6f), ring(-3.5f, 5.6f), ring(-3.6f, g + 0.2f) }, false, false);
		b.tint = kBore;
		++b.shape;
		b.face(ring(-3.5f, g + 0.3f));
		b.tint = kWhiteTin;
		for (float x : { 6.6f, 30.6f })
			for (float y : { -15.8f, -30.8f })
				b.box(x, x + 4.6f, y - 0.5f, y + 0.5f, 5.3f, 6.8f, 0.15f);
	}
	b.tint = kDarkTin;
	b.slab({ { -8.4f, g }, { 4.0f, g }, { 4.0f, 8.4f }, { -3.4f, 8.4f }, { -8.4f, 4.0f } }, -21.2f, -14.4f, 0.3f);
	b.tint = kTrim;
	b.louvre({ -6.0f, -17.8f, 6.3f }, kLeft, unit({ 5.0f, 0.0f, 4.4f }), 5.2f, 5.0f, 5, 0.2f);
	b.tint = kDarkTin; b.tint.kind = Smooth;
	b.box(-1.0f, 2.6f, -30.6f, -21.2f, g, 5.4f, 0.4f);
	pipe(b, { { 2.4f, -27.2f, 3.4f }, { 5.4f, -27.2f, 3.4f }, { 5.8f, -27.2f, 6.4f }, { 9.0f, -27.2f, 6.4f } }, 0.7f, 8);
	for (float y : { -21.9f, -32.6f }) // two huts of bent iron
	{
		vault(b, 43.2f, 53.2f, y, 3.7f, g, 8.4f, 8, kDarkTin);
		b.tint = kBore;
		b.plaque({ 53.2f, y, 3.8f }, kOnFront, kUp, 5.0f, 5.6f, 0.12f);
		lit(b, { 53.35f, y, 6.0f }, kOnFront, kUp, 2.0f, 0.7f);
	}
}

// The Strategy Center's gun: at rest below its doors it points up; up on the roof, forward.
void strategyGun(Builder &b, bool below)
{
	const float down = below ? 41.15f : 0.0f;
	const Pose low = lowered(down);
	const V3 pivot = { 20.47f, -22.45f, 10.5f };
	// Nose up about its trunnions.
	const Pose raised = { { 0.0f, 0.0f, 1.0f }, { 0.0f, 1.0f, 0.0f }, { -1.0f, 0.0f, 0.0f }, { pivot.x + pivot.z, 0.0f, pivot.z - pivot.x - down } };
	const Tint dark = { 0.34f, 0.33f, 0.31f, 0.45f, 0.5f, Painted };
	b.on("TURRET", below ? "GUN TURRET" : "TURRET01");
	pose(b, low);
	b.tint = dark;
	b.turned({ 20.4f, -22.5f, 3.8f }, { 20.4f, -22.5f, 5.6f }, { { 0.0f, 7.4f }, { 0.4f, 7.4f }, { 0.45f, 7.0f }, { 1.0f, 6.4f } }, 16);
	b.block({ { { 14.6f, -26.6f, 5.4f }, { 26.4f, -26.6f, 5.4f }, { 26.4f, -18.2f, 5.4f }, { 14.6f, -18.2f, 5.4f } }, { { 15.8f, -26.0f, 7.4f }, { 24.8f, -26.0f, 7.4f }, { 24.8f, -18.8f, 7.4f }, { 15.8f, -18.8f, 7.4f } } });
	for (float side : { -1.0f, 1.0f })
	{
		const float y0 = -22.45f + side * 3.0f, y1 = -22.45f + side * 4.4f;
		b.tint = dark;
		b.slab({ { 16.8f, 6.6f }, { 24.6f, 6.6f }, { 22.6f, 12.4f }, { 18.6f, 12.4f } }, std::min(y0, y1), std::max(y0, y1), 0.2f);
		b.tint = kBronze;
		b.turned({ pivot.x, y1, pivot.z }, { pivot.x, y1 + side * 1.0f, pivot.z }, { { 0.0f, 1.9f }, { 0.6f, 1.9f }, { 0.65f, 1.2f }, { 1.0f, 1.2f } }, 12);
		b.tint = kTrim;
		b.louvre({ 18.6f, -22.45f + side * 7.0f, 5.2f }, side > 0.0f ? kOnLeft : kFore, kUp, 2.6f, 1.2f, 3, 0.12f);
	}
	b.on("GUN", below ? "GUN" : "TURRETEL");
	pose(b, below ? raised : low);
	const float y = pivot.y;
	b.tint = kBronze;
	b.box(19.0f, 26.6f, y - 2.4f, y + 2.4f, 7.6f, 12.6f, 0.5f);
	b.tint = kSteel;
	b.turned({ 17.6f, y, 11.8f }, { 34.0f, y, 11.8f }, { { 0.0f, 1.8f }, { 0.06f, 2.0f }, { 0.35f, 2.0f }, { 0.36f, 1.75f }, { 0.9f, 1.75f }, { 0.91f, 2.1f }, { 1.0f, 2.1f } }, 14);
	b.tint = dark;
	b.rod({ 26.0f, y, 9.2f }, { 33.6f, y, 9.2f }, 0.8f, 10);
	b.box(31.6f, 33.4f, y - 2.4f, y + 2.4f, 8.4f, 13.6f, 0.4f);
	for (float side : { -1.0f, 1.0f })
		bar(b, { 21.6f, y + side * 2.6f, 10.0f }, { 32.4f, y + side * 2.3f, 9.0f }, 0.28f);
	b.on("TOPBOX", "HOUSECOLOR02");
	pose(b, below ? raised : low);
	b.tint = kTeam;
	b.turned({ 19.2f, y, 15.0f }, { 25.6f, y, 15.0f }, { { 0.0f, 0.9f }, { 0.05f, 1.15f }, { 0.95f, 1.15f }, { 1.0f, 0.9f } }, 10);
	b.tint = kTrim;
	b.box(20.0f, 21.0f, y - 1.0f, y + 1.0f, 13.4f, 14.6f, 0.12f);
	b.box(23.8f, 24.8f, y - 1.0f, y + 1.0f, 13.4f, 14.6f, 0.12f);
	b.on("BARREL", below ? "GUN" : "BARREL01");
	pose(b, below ? raised : low);
	b.tint = kSteel;
	b.turned({ 33.6f, y, 11.8f }, { 44.6f, y, 11.8f }, { { 0.0f, 1.5f }, { 0.28f, 1.42f }, { 0.29f, 1.65f }, { 0.34f, 1.65f }, { 0.35f, 1.36f }, { 0.6f, 1.24f }, { 0.61f, 1.45f }, { 0.65f, 1.45f }, { 0.66f, 1.2f }, { 1.0f, 1.05f } }, 14, false);
	b.tint = kTeam;
	b.turned({ 44.2f, y, 11.8f }, { 47.6f, y, 11.8f }, { { 0.0f, 1.1f }, { 0.0f, 1.55f }, { 0.7f, 1.35f }, { 1.0f, 1.2f }, { 1.0f, 0.8f } }, 14, false);
	b.tint = kBore;
	b.turned({ 46.0f, y, 11.8f }, { 47.6f, y, 11.8f }, { { 1.0f, 0.8f }, { 0.0f, 0.75f }, { 0.0f, 0.0f } }, 14, false);
}
void gunRising(Builder &b)
{
	begin(b);
	b.metre = 0.15f;
	b.on("BODY", "GUN BASE");
	b.tint = kIron;
	b.box(9.6f, 31.2f, -33.0f, -14.8f, -40.2f, -38.4f, 0.3f);
	b.tint = kStone;
	b.plate({ { 13.0f, -27.0f }, { 20.4f, -30.6f }, { 28.0f, -27.0f }, { 28.0f, -18.0f }, { 20.4f, -15.0f }, { 13.0f, -18.0f } }, -38.5f, -37.2f, 0.4f);
	b.tint = kDarkTin;
	b.box(11.0f, 13.0f, -28.0f, -18.0f, -38.5f, -36.0f, 0.3f);
	b.on("SHELLS", "HOUSECOLOR03");
	b.tint = kTeam;
	b.box(28.3f, 30.9f, -30.2f, -28.0f, -38.5f, -34.4f, 0.3f);
	b.tint = kGrille;
	b.plaque({ 30.9f, -29.1f, -35.6f }, kOnFront, kUp, 1.4f, 1.2f, 0.06f);
	strategyGun(b, true);
	for (int i = 0; i < 2; ++i)
	{
		const char *const n = i ? "DOOR01" : "DOOR02";
		b.on(n, n, n);
		const float x0 = i ? 7.4f : 20.5f, x1 = i ? 20.4f : 33.5f;
		b.tint = { 0.30f, 0.325f, 0.27f, 0.5f, 0.2f, Painted };
		b.box(x0, x1, -32.6f, -14.4f, 5.4f, 6.4f, 0.25f);
		b.tint.r *= 0.8f; b.tint.g *= 0.8f; b.tint.b *= 0.8f; b.tint.kind = Smooth;
		for (float y : { -30.0f, -23.5f, -17.0f })
			b.box(x0 + 0.8f, x1 - 0.8f, y - 0.6f, y + 0.6f, 6.3f, 6.8f, 0.12f);
		b.tint = kHazard;
		b.box(i ? x1 - 1.0f : x0, i ? x1 : x0 + 1.0f, -32.4f, -14.6f, 6.3f, 6.6f);
	}
}
void gunUp(Builder &b)
{
	begin(b);
	b.metre = 0.15f;
	b.on("SHELLS", "HOUSECOLOR01");
	b.tint = kTeam;
	b.box(28.3f, 30.9f, -30.2f, -28.0f, 2.6f, 6.8f, 0.3f);
	b.tint = kGrille;
	b.plaque({ 30.9f, -29.1f, 5.4f }, kOnFront, kUp, 1.4f, 1.2f, 0.06f);
	strategyGun(b, false);
}

// Hollow, looking along x from its point, so deep; a feed on three legs before it.
void dish(Builder &b, float r, float deep, float feed)
{
	b.tint = kWhiteTin;
	b.turned({ 0.0f, 0.0f, 0.0f }, { deep, 0.0f, 0.0f }, { { -0.05f, r * 0.12f }, { 0.12f, r * 0.45f }, { 0.45f, r * 0.8f }, { 1.0f, r }, { 1.06f, r * 0.98f } }, 18, false);
	b.tint = kDish;
	b.turned({ 0.0f, 0.0f, 0.0f }, { deep, 0.0f, 0.0f }, { { 1.06f, r * 0.98f }, { 0.55f, r * 0.78f }, { 0.22f, r * 0.43f }, { 0.12f, 0.0f } }, 18, false);
	b.tint = kSteel;
	for (int k = 0; k < 3; ++k)
	{
		const float a = 2.0943951f * static_cast<float>(k);
		bar(b, { deep * 0.8f, r * 0.8f * std::cos(a), r * 0.8f * std::sin(a) }, { feed, 0.0f, 0.0f }, 0.13f);
	}
	b.turned({ feed - 0.6f, 0.0f, 0.0f }, { feed + 0.8f, 0.0f, 0.0f }, { { 0.0f, 0.2f }, { 0.3f, 0.6f }, { 1.0f, 0.5f } }, 8);
}
// What the Strategy Center puts up to look for the enemy: folded away, or up.
void searching(Builder &b, bool folded)
{
	begin(b);
	b.metre = 0.15f;
	const Pose block = lowered(folded ? 49.3f : 0.0f), pole = lowered(folded ? 63.79f : 0.0f), array = lowered(folded ? 50.03f : 0.0f), masts = lowered(folded ? 101.55f : 0.0f);
	const Pose middle = folded ? Pose{ { 0.980f, 0.168f, -0.152f }, { -0.220f, 0.748f, -0.638f }, { 0.0f, 0.658f, 0.763f }, { -4.59f, -18.40f, -73.22f } } : kAsDrawn;
	const Pose right = folded ? Pose{ { 0.556f, 0.819f, 0.167f }, { -0.615f, 0.273f, 0.745f }, { 0.557f, -0.519f, 0.655f }, { -39.86f, 34.14f, -34.53f } } : kAsDrawn;
	const Pose left = folded ? Pose{ { 0.777f, -0.612f, 0.167f }, { 0.316f, 0.594f, 0.745f }, { -0.557f, -0.519f, 0.655f }, { 11.64f, -8.13f, -34.63f } } : kAsDrawn;
	const Pose great = folded ? Pose{ { 1.0f, 0.0f, 0.0f }, { 0.0f, -0.070f, -1.0f }, { 0.0f, 1.0f, -0.070f }, { 0.0f, -27.56f, -59.08f } } : kAsDrawn;
	const Pose little = folded ? Pose{ { 1.0f, 0.0f, 0.0f }, { 0.0f, -0.130f, 0.991f }, { 0.0f, -0.991f, -0.130f }, { 0.0f, 38.67f, -62.82f } } : kAsDrawn;

	b.on("BODY", "ANTENNA ARRAY01");
	pose(b, array);
	b.tint = kClad;
	b.box(-41.2f, -21.6f, -3.9f, 11.2f, 17.2f, 21.8f);
	b.tint = kTin;
	b.loft({ rectAt(-41.4f, -21.4f, -4.1f, 11.4f, 21.6f), rectAt(-38.2f, -24.6f, -0.9f, 8.2f, 26.4f), rectAt(-37.4f, -25.4f, -0.1f, 7.4f, 26.4f), rectAt(-37.4f, -25.4f, -0.1f, 7.4f, 25.4f) }, false, false);
	b.tint = kFelt;
	b.box(-37.6f, -25.2f, -0.3f, 7.6f, 24.6f, 25.6f);
	b.tint = kTrim;
	b.frame(-38.4f, -24.4f, -1.1f, 8.4f, 26.0f, 0.9f, 0.8f);
	b.on("RADARBASE", "RADAR BLOCK");
	pose(b, block);
	b.tint = kClad;
	b.box(-39.3f, -27.3f, -28.0f, -7.4f, 18.6f, 22.6f);
	b.tint = kDarkTin;
	b.box(-39.7f, -26.9f, -28.4f, -7.0f, 22.4f, 23.4f, 0.25f);
	b.tint = kTrim;
	b.louvre({ -32.6f, -24.6f, 23.4f }, kFore, kLeft, 8.6f, 4.2f, 5, 0.2f);
	b.tint = kGrille;
	b.plaque({ -29.4f, -13.0f, 23.4f }, kFore, kLeft, 1.6f, 4.0f, 0.1f);

	b.on("POLE", "RADAR POLE");
	pose(b, pole);
	b.tint = kIron;
	b.turned({ -33.74f, -17.65f, 21.9f }, { -33.74f, -17.65f, 30.2f }, { { 0.0f, 1.1f }, { 0.2f, 0.75f }, { 0.9f, 0.6f }, { 1.0f, 0.9f } }, 10);
	// The radar: a bent grid in three pieces that unfold.
	auto grid = [&](const char *name, const char *bone, const Pose &p, float from, float to) {
		b.on(name, bone);
		pose(b, p);
		// Along its length (from -8.6 to 8.6), and up it; it leans back and turns a little left.
		auto at = [&](float along, float up) {
			const float bend = 0.045f * along * along;
			const V3 x = { 0.976f, -0.219f, 0.0f }, z = { -0.15f, -0.63f, 0.77f }, n = unit(cross(x, z));
			return V3{ -33.65f, -17.81f, 30.6f } + x * along + z * up + n * (-bend - 0.05f * up * up + 0.6f);
		};
		b.tint = kSteel;
		const int n = std::max(static_cast<int>((to - from) / 1.9f + 0.5f), 2);
		for (int k = -2; k <= 2; ++k)
			for (int i = 0; i < n; ++i)
				bar(b, at(from + (to - from) * static_cast<float>(i) / static_cast<float>(n), 1.45f * static_cast<float>(k)), at(from + (to - from) * static_cast<float>(i + 1) / static_cast<float>(n), 1.45f * static_cast<float>(k)), 0.17f);
		for (int i = 0; i <= n; ++i)
			for (int k = -2; k < 2; ++k)
				bar(b, at(from + (to - from) * static_cast<float>(i) / static_cast<float>(n), 1.45f * static_cast<float>(k)), at(from + (to - from) * static_cast<float>(i) / static_cast<float>(n), 1.45f * static_cast<float>(k + 1)), 0.17f);
	};
	grid("GRID", "BOX02", middle, -2.9f, 2.9f);
	b.tint = kTeam;
	b.box(-34.7f, -32.6f, -18.6f, -17.0f, 29.4f, 31.4f, 0.3f);
	grid("GRIDR", "RADAR PEICE01", right, -8.7f, -3.0f);
	grid("GRIDL", "RADAR PEICE02", left, 3.0f, 8.7f);

	b.on("BOXES", "BOXES");
	pose(b, masts);
	b.tint = kDarkTin;
	b.box(-31.0f, -26.4f, 2.0f, 7.0f, 25.4f, 28.6f, 0.3f);
	b.tint = kWhiteTin;
	b.box(-37.2f, -34.4f, 0.4f, 4.6f, 25.4f, 30.6f, 0.3f);
	b.tint = kIron;
	b.rod({ -28.4f, 5.0f, 28.0f }, { -28.4f, 6.4f, 34.0f }, 0.5f, 8);
	b.on("MASTS", "ANTENNA01");
	pose(b, masts);
	mast(b, { -26.6f, 2.2f, 25.4f }, 33.4f, 0.3f);
	b.on("MASTS2", "ANTENNA03");
	pose(b, masts);
	mast(b, { -29.6f, 3.4f, 25.4f }, 41.4f, 0.34f);
	b.on("MASTS3", "ANTENNA02");
	pose(b, masts);
	mast(b, { -29.2f, 0.3f, 25.4f }, 25.4f, 0.28f);
	b.on("MASTS4", "ANTENNA04");
	pose(b, masts);
	b.tint = kSteel;
	for (float y : { 3.2f, 5.6f })
		b.rod({ -36.0f, y, 25.4f }, { -36.0f, y, 43.6f }, 0.24f, 6);
	b.box(-36.4f, -35.6f, 3.0f, 5.8f, 36.0f, 37.0f, 0.1f);

	b.on("DISH", "BIGC01");
	pose(b, great);
	// (Beside the drawn pose, a frame of its own for each dish, looking its way.)
	auto look = [&](V3 at, V3 way) {
		const V3 x = unit(way), y = unit(cross(kUp, x)), z = cross(x, y);
		const V3 o = b.turnedTo(at) + b.origin, ax = b.turnedTo(x), ay = b.turnedTo(y), az = b.turnedTo(z);
		b.ax = ax; b.ay = ay; b.az = az; b.origin = o;
	};
	look({ -28.4f, 6.2f, 34.0f }, { 0.32f, 0.9f, 0.3f });
	dish(b, 5.2f, 2.2f, 5.6f);
	b.on("DISH2", "SMALLO01");
	pose(b, little);
	look({ -36.2f, 1.6f, 36.4f }, { 0.0f, -1.0f, 0.1f });
	dish(b, 3.9f, 1.5f, 3.6f);
}
void radarRising(Builder &b) { searching(b, true); }
void radarUp(Builder &b) { searching(b, false); }

// The rampart that comes up round the Strategy Center when it is held.
void rampart(Builder &b)
{
	begin(b);
	b.on("BODY", "BOX03", "BOX03");
	auto ring = [&](float x0, float x1, float y0, float y1, int rows, float z, float size) {
		b.stamps.assign(1, {});
		bags(b, { x0, y0, z }, { x1, y0, z }, rows, size);
		bags(b, { x1, y1, z }, { x0, y1, z }, rows, size);
		bags(b, { x0, y1, z }, { x0, y0, z }, rows, size);
	};
	ring(-61.4f, 62.4f, -46.4f, 39.4f, 3, -9.0f, 2.0f);
	bags(b, { 62.4f, -46.4f, -9.0f }, { 62.4f, -5.0f, -9.0f }, 3, 2.0f);
	bags(b, { 62.4f, 27.4f, -9.0f }, { 62.4f, 39.4f, -9.0f }, 3, 2.0f);
	b.on("ROOFBAGS", "BOX04", "BOX04");
	bags(b, { -21.8f, -31.0f, -9.0f }, { -21.8f, 24.0f, -9.0f }, 3, 1.7f);
	bags(b, { -43.4f, 24.0f, -9.0f }, { -43.4f, -31.0f, -9.0f }, 3, 1.7f);
	bags(b, { -41.0f, 22.0f, -9.0f }, { -24.0f, 22.0f, -9.0f }, 3, 1.7f);
	bags(b, { -24.0f, -29.0f, -9.0f }, { -41.0f, -29.0f, -9.0f }, 3, 1.7f);
	b.on("WALL", "WALL", "WALL");
	b.tint = kClad;
	const float z0 = -7.0f, z1 = 1.8f;
	b.box(-56.0f, 57.0f, -40.0f, -38.4f, z0, z1);
	b.box(-56.0f, 57.0f, 31.6f, 33.2f, z0, z1);
	b.box(-56.0f, -54.4f, -38.6f, 31.8f, z0, z1);
	b.box(55.4f, 57.0f, -38.6f, -3.6f, z0, z1);
	b.box(55.4f, 57.0f, 19.6f, 31.8f, z0, z1);
	b.tint = kTeam;
	b.box(-56.4f, 57.4f, -40.4f, -38.0f, 1.0f, 2.2f, 0.15f);
	b.box(-56.4f, 57.4f, 31.2f, 33.6f, 1.0f, 2.2f, 0.15f);
	b.box(-56.4f, -54.0f, -38.2f, 31.4f, 1.0f, 2.2f, 0.15f);
	b.box(55.0f, 57.4f, -38.2f, -3.4f, 1.0f, 2.2f, 0.15f);
	b.box(55.0f, 57.4f, 19.4f, 31.4f, 1.0f, 2.2f, 0.15f);
	b.on("GATE", "GATE", "GATE");
	b.tint = kIron;
	b.box(54.4f, 55.6f, 2.8f, 19.4f, -24.0f, -15.2f, 0.25f);
	b.tint = kHazard;
	b.plaque({ 55.6f, 11.1f, -16.4f }, kOnFront, kUp, 15.6f, 1.2f, 0.2f);
	b.tint = kSteel;
	for (float y : { 6.2f, 11.1f, 16.0f })
		b.plaque({ 55.6f, y, -20.4f }, kOnFront, kUp, 3.8f, 5.4f, 0.3f, 0.12f);
}

// The cast ring round a shaft, that the Particle Cannon and the silo have: about x, 0.
void shaftRing(Builder &b, float x, bool coils)
{
	b.tint = kSlab;
	b.turned({ x, 0.0f, 0.0f }, { x, 0.0f, 2.6f }, { { 0.0f, 32.0f }, { 0.45f, 32.0f }, { 1.0f, 30.4f }, { 1.0f, 17.6f } }, 24, false);
	b.tint = { 0.42f, 0.42f, 0.445f, 0.42f, 0.35f, Sheet };
	b.turned({ x, 0.0f, 2.4f }, { x, 0.0f, 13.4f }, { { 0.0f, 25.2f }, { 0.12f, 24.9f }, { 0.55f, 22.4f }, { 0.9f, 19.6f }, { 1.0f, 18.8f }, { 1.0f, 17.4f }, { 0.9f, 17.0f }, { -0.18f, 17.8f } }, 20, false);
	b.tint = kBore;
	{
		Ring floor;
		for (int i = 0; i < 20; ++i)
			floor.push_back({ x + 18.0f * std::cos(0.31415927f * static_cast<float>(i)), 18.0f * std::sin(0.31415927f * static_cast<float>(i)), 0.5f });
		++b.shape;
		b.face(floor);
	}
	b.tint = kTrim;
	for (int i = 0; i < 10; ++i) // ribs over the ring
	{
		const float a = 0.62831853f * static_cast<float>(i);
		auto at = [&](float r, float z) { return V3{ x + r * std::cos(a), r * std::sin(a), z }; };
		b.tint = { 0.33f, 0.33f, 0.35f, 0.5f, 0.35f, Smooth };
		bar(b, at(25.0f, 2.8f), at(22.6f, 8.6f), 0.5f);
		bar(b, at(22.6f, 8.6f), at(18.6f, 13.5f), 0.5f);
	}
	for (int i = 0; i < 5; ++i)
	{
		const float a = 0.62831853f + 1.2566371f * static_cast<float>(i);
		const V3 out = { std::cos(a), std::sin(a), 0.0f };
		auto at = [&](float r, float z) { return V3{ x, 0.0f, z } + out * r; };
		b.tint = kSteel;
		b.turned(at(21.0f, 7.4f), at(25.4f, 7.4f), { { 0.0f, 2.0f }, { 0.2f, 2.0f }, { 0.22f, 2.4f }, { 0.4f, 2.4f }, { 0.42f, 2.0f }, { 0.6f, 2.0f }, { 0.62f, 2.4f }, { 0.8f, 2.4f }, { 0.82f, 1.9f }, { 1.0f, 1.9f } }, 12);
		b.tint = kTeam;
		b.turned(at(25.2f, 7.4f), at(27.0f, 7.4f), { { 0.0f, 2.05f }, { 0.6f, 1.8f }, { 1.0f, 1.0f } }, 12);
		if (coils)
		{
			b.tint = kIron;
			b.turned(at(17.6f, 6.6f), at(16.2f, 6.6f), { { 0.0f, 2.4f }, { 1.0f, 2.2f } }, 10);
			b.tint = kBronze;
			b.turned(at(16.4f, 6.6f), at(11.6f, 6.4f), { { 0.0f, 1.6f }, { 0.12f, 1.6f }, { 0.13f, 1.1f }, { 0.25f, 1.1f }, { 0.26f, 1.4f }, { 0.38f, 1.4f }, { 0.39f, 0.9f }, { 0.51f, 0.9f }, { 0.52f, 1.1f }, { 0.64f, 1.1f }, { 0.65f, 0.6f }, { 1.0f, 0.2f } }, 10);
		}
		else
		{
			b.tint = kDoor;
			b.turned(at(17.4f, 7.0f), at(16.2f, 7.0f), { { 0.0f, 2.3f }, { 0.5f, 2.3f }, { 0.55f, 1.6f }, { 1.0f, 1.4f } }, 10);
			lit(b, at(16.1f, 7.0f), { std::sin(a), -std::cos(a), 0.0f }, kUp, 1.6f, 1.6f);
		}
	}
	// What stands round it.
	for (int i = 0; i < 4; ++i)
	{
		const float a = 1.5707963f * static_cast<float>(i);
		b.tint = kTin; b.tint.kind = Smooth;
		b.louvre({ x + 28.2f * std::cos(a), 28.2f * std::sin(a), 2.6f }, { -std::sin(a), std::cos(a), 0.0f }, { -std::cos(a), -std::sin(a), 0.0f }, 7.4f, 3.4f, 4, 0.22f);
	}
	b.tint = kWhiteLine;
	++b.shape;
	for (int i = 0; i < 7; ++i)
	{
		auto at = [&](float r, float a) { return V3{ x + r * std::cos(a), r * std::sin(a), 2.68f }; };
		const float a = -1.05f + 0.09f * static_cast<float>(i);
		b.face({ at(25.8f, a), at(30.0f, a + 0.05f), at(30.0f, a + 0.095f), at(25.8f, a + 0.045f) });
	}
	const struct { float dx, y; const char *joint; } fans[2] = { { 16.45f, 19.9f, "FAN01" }, { 11.15f, 23.4f, "FAN04" } };
	for (const auto &f : fans)
	{
		b.aim({ x + f.dx, f.y, 0.0f }, 0.0f, 50.0f);
		b.tint = kWhiteTin;
		b.box(-2.7f, 2.7f, -2.7f, 2.7f, 2.4f, 4.0f, 0.3f);
		b.level();
		fan(b, { x + f.dx, f.y, 4.62f }, 2.2f, f.joint, 0.9f);
	}
	b.aim({ x - 17.0f, 22.2f, 0.0f }, 0.0f, 128.0f);
	vent(b, 0.0f, 0.0f, 2.6f, 5.0f, 4.0f, 5);
	b.level();
	b.tint = kIron;
	pipe(b, { { x + 9.0f, -20.6f, 5.0f }, { x + 10.0f, -24.0f, 5.0f }, { x + 10.6f, -26.8f, 5.0f }, { x + 10.6f, -26.8f, 2.4f } }, 0.8f, 8);
	b.tint = kDarkTin; b.tint.kind = Smooth;
	pipe(b, { { x - 9.4f, -24.0f, 3.0f }, { x - 14.0f, -24.6f, 3.0f }, { x - 20.0f, -19.6f, 3.0f } }, 0.6f, 8);
}
// The three leaves over the shaft; turn: how far round from shut, about their own places.
void shaftDoors(Builder &b, float x, const Pose *open)
{
	static const char *const name[3] = { "DOOR03", "DOOR02", "DOOR01" };
	for (int i = 0; i < 3; ++i)
	{
		b.on(name[i], name[i], name[i]);
		if (open)
			pose(b, open[i]);
		const float a0 = 2.0943951f * static_cast<float>(i) + 0.012f, wide = 2.0943951f - 0.024f;
		auto leaf = [&](float r, float in, float z0, float z1, float bevel) {
			const float mid = a0 + wide * 0.5f;
			Line l = { { x + in * 1.15f * std::cos(mid), in * 1.15f * std::sin(mid) } };
			const float e = in / r * 0.95f;
			for (int k = 0; k <= 7; ++k)
			{
				const float a = a0 + e + (wide - 2.0f * e) * static_cast<float>(k) / 7.0f;
				l.push_back({ x + r * std::cos(a), r * std::sin(a) });
			}
			b.plate(l, z0, z1, bevel);
		};
		b.tint = { 0.40f, 0.41f, 0.44f, 0.4f, 0.4f, Painted };
		leaf(18.3f, 0.15f, 0.72f, 1.5f, 0.12f);
		b.tint = { 0.47f, 0.48f, 0.51f, 0.4f, 0.4f, Smooth };
		leaf(15.6f, 2.6f, 1.4f, 1.9f, 0.3f);
	}
}

void particleCannon(Builder &b)
{
	begin(b);
	b.gives(-32.0f, 16.0f, 15.0f);
	b.gives(24.0f, -20.0f, 12.0f);
	b.gives(-24.0f, -18.0f, 11.0f);
	const float g = 0.7f;
	b.tint = kSlab;
	b.plate(rect(-14.4f, 4.0f, -15.4f, 18.4f), 0.0f, g, 0.2f);
	b.plate(rect(-57.0f, -13.0f, 3.6f, 29.6f), 0.0f, g + 0.4f, 0.3f);
	b.tint = kYellowLine;
	outline(b, -18.2f, -6.0f, -2.4f, 1.8f, g + 0.5f, 0.6f);
	hatching(b, -17.0f, -7.0f, -1.8f, 1.6f, g + 0.5f, 0.8f);
	shaftRing(b, 24.64f, true);

	// The control house with its two dishes.
	hall(b, -55.6f, -15.0f, 5.0f, 28.0f, g, 12.0f, 1.6f, false);
	b.tint = kClad;
	for (int side = 0; side < 2; ++side)
	{
		b.box(-55.6f, -15.0f, side ? 5.0f : 26.6f, side ? 6.4f : 28.0f, 12.4f, 15.0f);
		b.box(side ? -55.6f : -16.4f, side ? -54.2f : -15.0f, 6.2f, 26.8f, 12.4f, 15.0f);
	}
	b.tint = kTrim;
	b.frame(-56.0f, -14.6f, 4.6f, 28.4f, 14.7f, 2.0f, 0.6f);
	windows(b, { -19.6f, 28.0f, 8.0f }, kOnLeft, { -20.4f, 0.0f, 0.0f }, 2);
	windows(b, { -50.0f, 28.0f, 8.0f }, kOnLeft, { 1.0f, 0.0f, 0.0f }, 1);
	windows(b, { -55.6f, 23.0f, 8.0f }, kOnBack, { 0.0f, 1.0f, 0.0f }, 1);
	door(b, { -55.6f, 11.4f, g + 0.4f }, kOnBack, 4.4f, 8.8f);
	b.tint = kDoor;
	b.plaque({ -15.0f, 22.4f, 7.2f }, kOnFront, kUp, 7.0f, 7.4f, 0.3f, 0.1f);
	for (float z : { 5.4f, 9.0f })
	{
		b.tint = kGrille;
		b.plaque({ -14.7f, 22.4f, z }, kOnFront, kUp, 3.0f, 2.8f, 0.1f);
	}
	cooler(b, -38.0f, -33.4f, 19.8f, 24.4f, 13.0f, 3.2f);
	vent(b, -36.0f, 10.0f, 13.0f, 5.0f, 4.0f, 5);
	for (float x : { -23.4f, -45.0f })
	{
		b.tint = kStone;
		b.box(x - 1.3f, x + 1.3f, 14.0f, 16.6f, 12.8f, 17.0f, 0.3f);
		b.tint = kTeam;
		b.box(x - 1.7f, x + 1.7f, 13.4f, 17.2f, 15.6f, 17.4f, 0.4f);
		b.aim({ x, 15.3f, 16.4f }, 66.0f, 0.0f);
		b.tint = kWhiteTin;
		b.turned({ 0.0f, 0.0f, 0.0f }, { 6.4f, 0.0f, 0.0f }, { { 0.0f, 1.2f }, { 0.1f, 4.0f }, { 0.4f, 7.4f }, { 1.0f, 9.8f }, { 1.03f, 9.6f } }, 20, false);
		b.tint = kDish;
		b.turned({ 0.0f, 0.0f, 0.0f }, { 6.4f, 0.0f, 0.0f }, { { 1.03f, 9.6f }, { 0.5f, 7.4f }, { 0.18f, 4.0f }, { 0.08f, 0.0f } }, 20, false);
		b.tint = kSteel;
		for (int k = 0; k < 3; ++k)
		{
			const float a = 2.0943951f * static_cast<float>(k);
			bar(b, { 4.6f, 8.0f * std::cos(a), 8.0f * std::sin(a) }, { 11.6f, 0.0f, 0.0f }, 0.2f);
		}
		b.turned({ 10.8f, 0.0f, 0.0f }, { 12.8f, 0.0f, 0.0f }, { { 0.0f, 0.3f }, { 0.3f, 0.8f }, { 1.0f, 0.7f } }, 8);
		b.level();
	}

	// The tower.
	const float x = -28.6f, y = -17.8f;
	b.tint = kCast;
	b.loft({ rectAt(-39.4f, -14.0f, -28.4f, -4.6f, 0.0f), rectAt(-38.4f, -15.0f, -27.4f, -5.6f, 4.0f) }, false);
	b.tint = kYellowLine;
	outline(b, -37.6f, -15.8f, -26.8f, -6.2f, 4.08f, 0.7f);
	b.tint = kClad;
	b.box(x - 5.6f, x + 5.6f, y - 5.6f, y + 5.6f, 4.0f, 27.0f);
	b.tint = kTrim;
	for (float sx : { -5.6f, 5.6f })
		for (float sy : { -5.6f, 5.6f })
			b.box(x + sx - 0.5f, x + sx + 0.5f, y + sy - 0.5f, y + sy + 0.5f, 4.0f, 26.0f, 0.12f);
	door(b, { x + 5.6f, y, 4.0f }, kOnFront, 4.6f, 10.4f);
	door(b, { x - 5.6f, y, 4.0f }, kOnBack, 4.0f, 9.0f);
	auto square = [&](float r, float z) { return rectAt(x - r, x + r, y - r, y + r, z); };
	b.tint = kClad;
	b.loft({ square(5.6f, 26.0f), square(8.4f, 29.6f) }, false, false);
	b.tint = kWhiteTin;
	b.loft({ square(8.4f, 29.4f), square(9.0f, 29.8f), square(9.0f, 34.4f), square(8.2f, 34.8f) });
	b.tint = kGlass;
	b.box(x - 7.9f, x + 7.9f, y - 7.9f, y + 7.9f, 34.6f, 37.4f);
	for (int side = 0; side < 4; ++side)
	{
		const V3 right = side == 0 ? kOnFront : side == 1 ? kOnBack : side == 2 ? kOnLeft : kFore;
		const V3 out = unit(cross(right, kUp));
		for (float s : { -5.2f, 0.0f, 5.2f })
			lit(b, V3{ x, y, 36.0f } + out * 7.92f + right * s, right, kUp, 4.4f, 2.0f);
		b.tint = kWhiteTin;
		for (float s : { -7.8f, -2.6f, 2.6f, 7.8f })
			b.plaque(V3{ x, y, 36.0f } + out * 7.8f + right * s, right, kUp, 0.7f, 3.0f, 0.35f);
	}
	b.tint = kWhiteTin;
	b.loft({ square(8.4f, 37.2f), square(9.0f, 37.6f), square(9.0f, 42.0f), square(8.6f, 42.2f) });
	b.tint = kTeam;
	b.loft({ square(9.0f, 38.8f), square(9.8f, 39.0f), square(9.8f, 40.8f), square(9.0f, 41.0f) }, false, false);
	b.tint = kTin;
	b.loft({ square(9.1f, 42.0f), square(8.8f, 43.0f), square(6.6f, 46.4f), square(5.6f, 47.0f) }, false);
	b.tint = kTrim;
	b.frame(x - 5.8f, x + 5.8f, y - 5.8f, y + 5.8f, 46.8f, 1.0f, 0.8f);
	b.tint = kFelt;
	b.box(x - 4.8f, x + 4.8f, y - 4.8f, y + 4.8f, 46.8f, 47.2f);
	cooler(b, x - 1.9f, x + 1.9f, y - 2.8f, y + 0.6f, 47.0f, 2.2f);
	mast(b, { x + 3.4f, y - 1.6f, 47.0f }, 14.0f, 0.28f);
	mast(b, { x - 3.6f, y + 3.6f, 47.0f }, 13.0f, 0.28f);
	mast(b, { x - 3.6f, y - 3.8f, 47.0f }, 8.6f, 0.24f);

	// What runs from the houses to the ring.
	b.tint = kDarkTin;
	b.box(-15.6f, 3.0f, 10.2f, 13.0f, g, 6.6f, 0.35f);
	b.box(-14.6f, 3.0f, -9.6f, -6.8f, g, 6.6f, 0.35f);
	b.tint = kGrille;
	b.plaque({ -10.4f, 11.6f, 6.6f }, kFore, kLeft, 5.4f, 1.4f, 0.1f);
	b.tint = kSteel;
	pipe(b, { { -12.6f, 9.8f, 4.6f }, { -7.4f, 9.8f, 4.6f }, { -7.4f, 9.8f, 1.4f } }, 0.45f, 8);
	vent(b, -41.6f, -9.4f, 1.2f, 4.4f, 9.0f, 5);
	b.tint = kIron;
	pipe(b, { { -34.0f, -17.8f, 8.0f }, { -41.0f, -17.8f, 8.0f }, { -44.0f, -17.8f, 5.0f }, { -44.0f, -17.8f, 0.4f } }, 0.9f, 8);
	fence(b, { { -12.0f, -15.6f }, { -12.0f, -27.6f }, { -55.4f, -27.6f }, { -55.4f, 3.4f } }, 0.0f, 9.6f);
}
void cannonCore(Builder &b)
{
	begin(b);
	b.metre = 0.15f;
	shaftDoors(b, 24.64f, nullptr);
	b.on("EMITTER", "BEAM EMITTER");
	const float x = 24.64f;
	auto turn = [&](float z0, float z1, const Line &p, int n = 20, bool closed = true) { b.turned({ x, 0.0f, z0 }, { x, 0.0f, z1 }, p, n, closed); };
	b.tint = kTin;
	turn(-33.9f, -28.4f, { { 0.0f, 5.4f }, { 0.55f, 5.4f }, { 0.95f, 4.2f }, { 1.0f, 3.6f } }, 6);
	b.tint = kIron;
	turn(-29.0f, -15.0f, { { 0.0f, 2.3f }, { 0.12f, 2.3f }, { 0.13f, 2.6f }, { 0.17f, 2.6f }, { 0.18f, 2.3f }, { 0.7f, 2.3f }, { 0.71f, 2.6f }, { 0.75f, 2.6f }, { 0.76f, 2.3f }, { 0.86f, 2.3f }, { 0.87f, 2.6f }, { 0.91f, 2.6f }, { 0.92f, 2.3f }, { 1.0f, 2.3f } });
	b.tint = kWhiteTin;
	b.aim({ x, 0.0f, 0.0f }, 0.0f, 45.0f);
	b.box(-2.7f, 2.7f, -2.7f, 2.7f, -25.8f, -20.4f, 0.35f);
	b.tint = kTeam;
	for (float s : { -1.0f, 1.0f })
	{
		b.plaque({ s * 2.7f, 0.0f, -23.1f }, s > 0.0f ? kOnFront : kOnBack, kUp, 3.6f, 3.6f, 0.2f, 0.08f);
		b.plaque({ 0.0f, s * 2.7f, -23.1f }, s > 0.0f ? kOnLeft : kFore, kUp, 3.6f, 3.6f, 0.2f, 0.08f);
	}
	b.level();
	b.tint = kDarkTin; b.tint.kind = Smooth;
	turn(-15.6f, -12.6f, { { 0.0f, 3.2f }, { 0.1f, 4.3f }, { 0.8f, 4.3f }, { 1.0f, 4.8f } });
	b.tint = kWhiteTin;
	turn(-13.0f, -9.8f, { { 0.0f, 4.6f }, { 0.4f, 6.6f }, { 1.0f, 9.4f }, { 1.05f, 9.2f } }, 24, false);
	b.tint = kDish;
	turn(-13.0f, -9.8f, { { 1.05f, 9.2f }, { 0.5f, 6.4f }, { 0.2f, 3.6f }, { 0.16f, 0.0f } }, 24, false);
	b.tint = kBronze;
	turn(-12.8f, -9.6f, { { 0.0f, 1.9f }, { 0.3f, 1.9f }, { 0.6f, 1.5f }, { 0.9f, 0.8f }, { 1.0f, 0.0f } }, 14);
	for (int i = 0; i < 6; ++i)
	{
		const float a = 1.0471976f * static_cast<float>(i);
		bar(b, { x + 8.4f * std::cos(a), 8.4f * std::sin(a), -10.2f }, { x + 1.6f * std::cos(a), 1.6f * std::sin(a), -11.6f }, 0.2f);
	}
}

void silo(Builder &b, bool rocket, bool open)
{
	begin(b);
	b.gives(-20.0f, 14.0f, 12.0f);
	b.gives(16.0f, -18.0f, 12.0f);
	shaftRing(b, 0.0f, false);
	b.tint = kTeam;
	b.turned({ 0.0f, 0.0f, 12.9f }, { 0.0f, 0.0f, 13.9f }, { { 0.0f, 19.6f }, { 0.7f, 19.4f }, { 1.0f, 18.8f }, { 1.0f, 17.2f }, { 0.0f, 17.0f } }, 20, false);
	fence(b, { { -10.0f, 32.6f }, { -32.6f, 32.6f }, { -32.6f, -32.0f }, { 32.6f, -32.0f }, { 32.6f, -4.0f } }, 0.0f, 9.6f);
	static const Pose apart[3] = {
		{ { -0.810f, 0.590f, 0.0f }, { -0.590f, -0.810f, 0.0f }, { 0.0f, 0.0f, 1.0f }, { -3.61f, -10.87f, 0.0f } },
		{ { -0.811f, 0.582f, 0.0f }, { -0.582f, -0.811f, 0.0f }, { 0.0f, 0.0f, 1.0f }, { 10.92f, 2.48f, 0.0f } },
		{ { -0.812f, 0.587f, 0.0f }, { -0.587f, -0.812f, 0.0f }, { 0.0f, 0.0f, 1.0f }, { -7.79f, 8.33f, 0.0f } } };
	shaftDoors(b, 0.0f, open ? apart : nullptr);
	if (!rocket)
		return;
	b.on("ROCKET", "ROCKET", "ROCKET");
	const float x = 0.3f;
	auto turn = [&](float z0, float z1, const Line &p, bool closed = false) { b.turned({ x, 0.0f, z0 }, { x, 0.0f, z1 }, p, 16, closed); };
	b.tint = kWhiteTin;
	turn(-66.0f, -28.0f, { { 0.0f, 3.2f }, { 0.4f, 3.2f }, { 0.41f, 3.4f }, { 0.44f, 3.4f }, { 0.45f, 3.2f }, { 1.0f, 3.2f } });
	b.tint = kTeam;
	turn(-28.4f, -22.0f, { { 0.0f, 3.3f }, { 0.7f, 3.3f }, { 1.0f, 2.6f } });
	b.tint = { 0.24f, 0.245f, 0.26f, 0.5f, 0.2f, Painted };
	turn(-22.2f, -3.4f, { { 0.0f, 2.6f }, { 0.35f, 2.5f }, { 0.36f, 2.7f }, { 0.4f, 2.7f }, { 0.41f, 2.4f }, { 0.7f, 1.7f }, { 0.9f, 0.7f }, { 1.0f, 0.1f } });
	b.tint = kIron;
	turn(-69.6f, -65.6f, { { 0.0f, 2.9f }, { 0.3f, 2.5f }, { 0.8f, 1.7f }, { 1.0f, 3.0f } }, true);
	b.badge({ x + 3.2f, 0.0f, -38.0f }, kOnFront, kUp, 2.6f);
	b.badge({ x - 3.2f, 0.0f, -38.0f }, kOnBack, kUp, 2.6f);
	b.on("FINS", "HOUSECOLOR05|ROCKET", "HOUSECOLOR05");
	b.tint = kTeam;
	for (int i = 0; i < 4; ++i)
	{
		b.aim({ x, 0.0f, 0.0f }, 0.0f, 45.0f + 90.0f * static_cast<float>(i));
		b.slab({ { 3.0f, -68.6f }, { 6.4f, -69.8f }, { 6.4f, -62.0f }, { 3.0f, -52.0f } }, -0.22f, 0.22f, 0.12f);
	}
	b.level();
}
void siloShut(Builder &b) { silo(b, false, false); }
void siloFiring(Builder &b) { silo(b, true, false); }
void siloOpen(Builder &b) { silo(b, false, true); }

void dropZone(Builder &b)
{
	begin(b);
	b.metre = 0.17f;
	b.gives(12.0f, 10.0f, 9.0f);
	b.gives(-14.0f, -10.0f, 9.0f);
	b.tint = kCast;
	b.loft({ rectAt(-29.0f, 29.0f, -29.6f, 29.6f, 0.0f), rectAt(-28.4f, 28.4f, -29.0f, 29.0f, 1.9f) }, false, false);
	b.tint = kTeam;
	b.loft({ rectAt(-28.5f, 28.5f, -29.1f, 29.1f, 1.8f), rectAt(-28.3f, 28.3f, -28.9f, 28.9f, 2.6f), rectAt(-27.2f, 27.2f, -27.8f, 27.8f, 3.0f) }, false, false);
	b.tint = kSlab; b.tint.r = 0.42f; b.tint.g = 0.375f; b.tint.b = 0.35f;
	b.plates = 1.6f;
	++b.shape;
	b.face(rectAt(-27.2f, 27.2f, -27.8f, 27.8f, 2.98f));
	b.plates = 1.25f;
	const float m = 3.06f;
	b.tint = kWhiteLine;
	circle(b, 0.0f, 0.0f, 4.1f, 0.8f, m, 28);
	for (int i = 0; i < 8; ++i)
	{
		const float a = 0.785398f * static_cast<float>(i), from = (i & 1) ? 6.8f : 6.8f, to = (i & 1) ? 30.6f : 15.6f, c = std::cos(a), s = std::sin(a), w = 0.45f;
		++b.shape;
		b.face({ { from * c + w * s, from * s - w * c, m }, { to * c + w * s, to * s - w * c, m }, { to * c - w * s, to * s + w * c, m }, { from * c - w * s, from * s + w * c, m } });
	}
	for (float x : { -24.4f, 23.6f })
		for (float y : { -24.6f, 24.8f })
		{
			b.tint = kStone;
			b.box(x - 0.9f, x + 0.9f, y - 0.9f, y + 0.9f, 2.9f, 3.6f, 0.15f);
			b.rod({ x, y, 3.4f }, { x, y, 7.4f }, 0.4f, 8);
			b.tint = kTrim;
			b.turned({ x, y, 7.2f }, { x, y, 10.0f }, { { 0.0f, 0.6f }, { 0.25f, 1.1f }, { 0.75f, 1.1f }, { 1.0f, 0.5f } }, 8);
			for (int k = 0; k < 4; ++k)
			{
				const float a = 1.5707963f * static_cast<float>(k);
				lit(b, { x + 1.06f * std::cos(a), y + 1.06f * std::sin(a), 8.6f }, { -std::sin(a), std::cos(a), 0.0f }, kUp, 1.0f, 1.1f);
			}
		}
	const Tint green = { 0.27f, 0.345f, 0.24f, 0.8f, 0.0f, Wood }, teal = { 0.19f, 0.265f, 0.23f, 0.8f, 0.0f, Wood };
	const float z = 3.0f;
	crate(b, { -22.6f, -5.2f, z }, 5.0f, 5.0f, 4.0f, 3.0f);
	crate(b, { -22.2f, -11.2f, z }, 5.2f, 6.6f, 5.0f, 4.0f);
	crate(b, { -21.4f, -17.6f, z }, 4.8f, 5.0f, 3.4f, 7.0f);
	crate(b, { -22.4f, -9.2f, 8.0f }, 4.4f, 5.0f, 3.0f, -6.0f);
	crate(b, { 23.4f, -5.2f, z }, 4.0f, 5.4f, 1.8f, 8.0f, green);
	crate(b, { 23.8f, -9.4f, z }, 4.0f, 4.0f, 1.8f, -14.0f, green);
	crate(b, { 23.4f, -14.8f, z }, 4.2f, 5.4f, 1.8f, -34.0f, green);
	crate(b, { -16.0f, 24.0f, z }, 5.6f, 4.0f, 1.8f, 6.0f, green);
	crate(b, { -12.6f, -23.8f, z }, 6.4f, 4.4f, 2.2f, -4.0f, teal);
	crate(b, { -13.4f, -23.8f, z + 2.2f }, 6.0f, 4.4f, 2.0f, 9.0f, teal);
}

// The pale block a launcher stands on. up: how much higher it is, on the wide base.
void pedestal(Builder &b, float up)
{
	b.on("BODY", "CHASSIS");
	if (up > 0.0f)
	{
		b.tint = kSlab;
		b.plate(rect(-10.8f, 12.8f, -11.8f, 11.8f), 0.0f, 1.2f, 0.2f);
		for (float x : { -10.6f, 12.6f })
			for (float y : { -11.6f, 11.6f })
			{
				const float sx = x > 0.0f ? -1.0f : 1.0f, sy = y > 0.0f ? -1.0f : 1.0f;
				b.tint = kClad;
				b.box(std::min(x, x + sx * 6.6f), std::max(x, x + sx * 6.6f), std::min(y, y + sy * 1.6f), std::max(y, y + sy * 1.6f), 1.0f, 3.1f, 0.15f);
				b.box(std::min(x, x + sx * 1.6f), std::max(x, x + sx * 1.6f), std::min(y + sy * 1.4f, y + sy * 6.6f), std::max(y + sy * 1.4f, y + sy * 6.6f), 1.0f, 3.1f, 0.15f);
				b.tint = kHazard;
				b.plaque({ x + sx * 3.4f, y + sy * 0.8f, 3.1f }, kFore, kLeft, 5.6f, 0.9f, 0.08f);
			}
		b.tint = kGrille;
		b.plaque({ 1.0f, -11.8f, 0.6f }, kFore, kUp, 7.4f, 0.6f, 0.1f);
		b.plaque({ 1.0f, 11.8f, 0.6f }, kOnLeft, kUp, 7.4f, 0.6f, 0.1f);
		b.plaque({ 12.8f, 0.0f, 0.6f }, kOnFront, kUp, 7.4f, 0.6f, 0.1f);
	}
	const float z = up > 0.0f ? 1.0f : 0.0f, top = 6.0f + up;
	b.tint = kCast;
	b.plate({ { -6.9f, -5.9f }, { -5.9f, -6.9f }, { 5.9f, -6.9f }, { 6.9f, -5.9f }, { 6.9f, 5.9f }, { 5.9f, 6.9f }, { -5.9f, 6.9f }, { -6.9f, 5.9f } }, z, z + 1.2f, 0.25f);
	b.tint = kClad;
	b.box(-6.6f, 6.6f, -5.6f, 5.6f, z + 1.0f, top);
	b.box(-5.6f, 5.6f, -6.6f, 6.6f, z + 1.0f, top);
	b.tint = kTeam;
	b.loft({ rectAt(-6.9f, 6.9f, -6.9f, 6.9f, top - 0.5f), rectAt(-6.9f, 6.9f, -6.9f, 6.9f, top + 0.2f), rectAt(-5.6f, 5.6f, -5.6f, 5.6f, top + 1.2f) }, true, false);
	b.tint = kIron;
	b.box(-5.5f, 5.5f, -5.5f, 5.5f, top + 0.6f, top + 1.35f, 0.12f);
	b.tint = kStone;
	b.box(-1.8f, 3.2f, -9.2f, -6.4f, z, 4.6f + up, 0.35f);
	b.box(6.4f, 9.2f, -1.8f, 1.6f, z, 3.6f + up, 0.35f);
	b.tint = kGlass;
	for (float x : { -0.4f, 1.8f })
		b.plaque({ x, -9.2f, 3.6f + up }, kFore, kUp, 1.5f, 0.9f, 0.1f);
	lit(b, { 1.8f, -9.32f, 3.6f + up }, kFore, kUp, 1.3f, 0.7f);
	b.plaque({ 9.2f, -0.1f, 2.7f + up }, kOnFront, kUp, 1.8f, 0.8f, 0.1f);
	b.tint = kTrim;
	b.louvre({ 0.7f, -9.2f, 1.6f + z }, kFore, kUp, 3.4f, 1.6f, 4, 0.12f);
	b.tint = kSteel;
	pipe(b, { { 5.4f, 6.4f, 3.4f + up }, { 7.6f, 7.6f, 3.4f + up }, { 8.4f, 4.4f, 2.6f + up }, { 8.0f, 1.2f, 2.6f + up } }, 0.42f, 8);
}
void launcher(Builder &b, float up)
{
	begin(b);
	b.metre = 0.4f;
	b.plates = 0.6f;
	pedestal(b, up);
	b.on("TURRET", "TURRET01", "TURRET01");
	const Tint olive = { 0.27f, 0.285f, 0.20f, 0.5f, 0.1f, Painted };
	const float t = 7.2f + up;
	b.tint = olive;
	b.turned({ 0.0f, 0.0f, t }, { 0.0f, 0.0f, t + 1.4f }, { { 0.0f, 5.0f }, { 0.75f, 5.0f }, { 1.0f, 4.5f } }, 14);
	b.tint = kTrim;
	b.box(-4.6f, -3.6f, -1.6f, 1.6f, t + 1.2f, t + 1.9f, 0.15f);
	b.on("RACK", "TURRETEL", "TURRETEL");
	b.tint = kIron;
	for (float side : { -1.0f, 1.0f })
	{
		b.slab({ { -5.4f, t - 2.4f }, { -4.0f, t - 2.4f }, { -4.6f, t + 3.4f }, { -6.4f, t + 3.4f } }, side * 1.5f - 0.35f, side * 1.5f + 0.35f, 0.1f);
		b.slab({ { -1.0f, t + 0.6f }, { 1.2f, t + 0.6f }, { 4.6f, t + 4.4f }, { 3.6f, t + 5.0f } }, side * 1.5f - 0.35f, side * 1.5f + 0.35f, 0.1f);
	}
	// Four tubes of ribbed boxes, white at the mouths.
	b.stamps.clear();
	for (float y : { -1.68f, 1.68f })
		for (float z : { 0.0f, 2.95f })
			b.stamps.push_back({ b.part, { 0.0f, y, z } });
	const float z = 11.5f + up;
	b.tint = olive;
	b.box(-7.4f, 6.2f, -1.38f, 1.38f, z - 1.3f, z + 1.3f, 0.2f);
	b.tint = { 0.21f, 0.225f, 0.155f, 0.5f, 0.1f, Smooth };
	for (float x : { -5.6f, -2.4f, 1.0f, 3.0f })
		b.box(x - 0.2f, x + 0.2f, -1.5f, 1.5f, z - 1.42f, z + 1.42f, 0.08f);
	b.tint = kWhiteTin;
	b.box(6.1f, 7.1f, -1.42f, 1.42f, z - 1.34f, z + 1.34f, 0.15f);
	b.tint = kBlack;
	b.plaque({ 7.1f, 0.0f, z }, kOnFront, kUp, 2.0f, 1.9f, 0.06f);
	b.tint = kRust;
	b.turned({ 6.9f, 0.0f, z }, { 7.35f, 0.0f, z }, { { 0.0f, 0.62f }, { 0.5f, 0.45f }, { 1.0f, 0.1f } }, 10);
	b.tint = kGrille;
	b.plaque({ -7.4f, 0.0f, z }, kOnBack, kUp, 2.0f, 1.9f, 0.08f);
	b.use(kTeam);
	b.on("BANDS", "HOUSECOLOR02", "HOUSECOLOR02");
	b.tint = kTeam;
	for (float x : { -4.2f, 4.0f })
	{
		for (float side : { -1.0f, 1.0f })
			b.box(x - 0.42f, x + 0.42f, side * 3.3f - 0.22f, side * 3.3f + 0.22f, z - 1.8f, z + 4.6f, 0.08f);
		b.box(x - 0.42f, x + 0.42f, -3.5f, 3.5f, z + 4.4f, z + 4.85f, 0.08f);
		b.box(x - 0.3f, x + 0.3f, -3.2f, 3.2f, z + 1.35f, z + 1.6f);
		b.box(x - 0.42f, x + 0.42f, -3.5f, 3.5f, z - 1.75f, z - 1.4f, 0.08f);
	}
	if (up > 0.0f)
	{
		b.on("CHARGER", "TURRETEL", "TURRETEL");
		b.tint = kTrim;
		for (float side : { -1.0f, 1.0f })
		{
			b.box(-3.4f, 3.2f, side * 4.1f - 0.7f, side * 4.1f + 0.7f, z + 2.2f, z + 3.7f, 0.25f);
			b.tint = { 0.12f, 0.45f, 0.55f, 0.3f, 0.0f, Smooth };
			b.box(-2.6f, 2.4f, side * 4.85f - 0.08f, side * 4.85f + 0.08f, z + 2.7f, z + 3.2f);
			b.tint = kTrim;
		}
	}
}
void patriot(Builder &b) { launcher(b, 0.0f); }
void patriotSW(Builder &b) { launcher(b, 2.0f); }
void laserTurret(Builder &b)
{
	begin(b);
	b.metre = 0.4f;
	b.plates = 0.6f;
	pedestal(b, 2.0f);
	b.on("TURRET", "TURRET01", "TURRET01");
	b.tint = kTrim;
	b.turned({ 0.0f, 0.2f, 9.2f }, { 0.0f, 0.2f, 11.2f }, { { 0.0f, 4.2f }, { 0.75f, 4.2f }, { 0.8f, 3.9f }, { 1.0f, 3.8f } }, 14);
	b.tint = kIron;
	for (int i = 0; i < 4; ++i)
	{
		b.aim({ 0.0f, 0.2f, 0.0f }, 0.0f, 45.0f + 90.0f * static_cast<float>(i));
		b.plaque({ 4.0f, 0.0f, 10.0f }, kOnFront, kUp, 2.0f, 1.2f, 0.25f, 0.08f);
	}
	b.level();
	b.on("YOKE", "TURRETEL", "TURRETEL");
	b.tint = kIron;
	for (float side : { -1.0f, 1.0f })
	{
		const float y = 0.2f + side * 1.6f;
		b.slab({ { 1.2f, 10.8f }, { 3.6f, 10.8f }, { 6.6f, 13.8f }, { 5.4f, 14.6f } }, y - 0.3f, y + 0.3f, 0.1f);
		b.slab({ { -2.8f, 10.8f }, { -1.4f, 10.8f }, { -3.6f, 14.4f }, { -5.0f, 14.4f } }, y - 0.3f, y + 0.3f, 0.1f);
	}
	b.on("BARREL", "BARREL01", "BARREL01");
	auto tube = [&](float x0, float x1, const Line &p, int n = 14) { b.turned({ x0, 0.2f, 14.9f }, { x1, 0.2f, 14.9f }, p, n); };
	const Tint green = { 0.24f, 0.31f, 0.225f, 0.45f, 0.1f, Painted };
	b.tint = green;
	tube(-4.0f, -0.6f, { { 0.0f, 1.2f }, { 0.05f, 1.45f }, { 0.95f, 1.9f }, { 1.0f, 1.7f } });
	b.tint = kWhiteTin;
	tube(-0.8f, 1.9f, { { 0.0f, 1.2f }, { 0.35f, 1.15f }, { 0.36f, 1.3f }, { 0.5f, 1.3f }, { 0.51f, 1.1f }, { 1.0f, 1.0f } });
	b.tint = kBronze;
	for (float x : { 0.6f, 1.8f, 4.8f })
		tube(x, x + 0.7f, { { 0.0f, 1.6f }, { 0.15f, 1.8f }, { 0.85f, 1.8f }, { 1.0f, 1.6f } }, 16);
	b.tint = green;
	tube(2.4f, 11.4f, { { 0.0f, 1.05f }, { 0.28f, 1.0f }, { 0.3f, 1.15f }, { 0.36f, 1.15f }, { 0.38f, 0.95f }, { 1.0f, 0.55f } });
	b.tint = kIron;
	tube(-6.4f, -3.8f, { { 0.0f, 0.5f }, { 0.4f, 0.8f }, { 1.0f, 0.9f } });
	b.on("MUZZLE", "HOUSECOLOR03", "HOUSECOLOR03");
	b.tint = kTeam;
	b.turned({ 11.2f, 0.2f, 14.9f }, { 13.0f, 0.2f, 14.9f }, { { 0.0f, 0.8f }, { 0.05f, 1.8f }, { 0.5f, 1.6f }, { 1.0f, 1.0f }, { 1.0f, 0.6f } }, 12, false);
	b.tint = { 0.65f, 0.16f, 0.10f, 0.2f, 0.0f, Smooth };
	b.turned({ 11.6f, 0.2f, 14.9f }, { 13.0f, 0.2f, 14.9f }, { { 1.0f, 0.6f }, { 0.8f, 0.5f }, { 0.9f, 0.0f } }, 12, false);
	static const char *const fins[3] = { "MESH01", "MESH02", "MESH03" };
	const float angle[3] = { 90.0f, 210.0f, -30.0f };
	for (int i = 0; i < 3; ++i)
	{
		b.on(fins[i], fins[i], fins[i]);
		const float a = angle[i] * 0.0174533f;
		const V3 out = { 0.0f, std::cos(a), std::sin(a) }, side = { 0.0f, -std::sin(a), std::cos(a) }, c = { 0.0f, 0.2f, 14.9f };
		b.tint = kSteel;
		b.block({ { c + V3{ -5.8f, 0.0f, 0.0f } + out * 0.5f - side * 0.7f, c + V3{ -5.8f, 0.0f, 0.0f } + out * 0.5f + side * 0.7f, c + V3{ -7.6f, 0.0f, 0.0f } + out * 0.4f }, { c + V3{ -5.6f, 0.0f, 0.0f } + out * 2.6f - side * 0.12f, c + V3{ -5.6f, 0.0f, 0.0f } + out * 2.6f + side * 0.12f, c + V3{ -6.0f, 0.0f, 0.0f } + out * 2.6f } });
	}
}

void fireBase(Builder &b)
{
	begin(b);
	b.metre = 0.22f;
	b.gives(16.0f, -16.0f, 9.0f);
	b.gives(-18.0f, 10.0f, 9.0f);
	const float g = 0.5f, m = g + 0.07f;
	b.on("BODY", "FIREBASE");
	b.tint = kTarmac;
	b.plate(rect(-26.0f, 26.0f, -26.0f, 26.0f), -0.6f, g);
	b.tint = kYellowLine;
	circle(b, -1.0f, 0.0f, 20.2f, 0.7f, m, 40);
	hatching(b, 21.0f, 23.0f, -8.6f, 8.6f, m, 1.2f);
	b.tint = kWhiteLine;
	for (int i = 0; i < 12; ++i)
		circle(b, -1.0f, 0.0f, 13.4f, 0.6f, m, 2, 0.5236f * static_cast<float>(i), 0.5236f * static_cast<float>(i) + 0.26f);
	// Bags all round, and four walled corners for the crews.
	for (int k = 0; k < 4; ++k)
	{
		const float a = 1.5707963f * static_cast<float>(k), c = std::cos(a), s = std::sin(a);
		auto at = [&](float x, float y, float z) { return V3{ x * c - y * s, x * s + y * c, z }; };
		bags(b, at(25.2f, -26.4f, -0.4f), at(25.2f, 23.6f, -0.4f), 5, 1.12f);
		bags(b, at(23.4f, 10.4f, 0.2f), at(9.6f, 10.4f, 0.2f), 4, 1.12f);
		bags(b, at(10.4f, 12.0f, 0.2f), at(10.4f, 23.4f, 0.2f), 4, 1.12f);
		b.tint = kIron;
		b.plate({ { at(11.6f, 11.6f, 0.0f).x, at(11.6f, 11.6f, 0.0f).y }, { at(23.6f, 11.6f, 0.0f).x, at(23.6f, 11.6f, 0.0f).y }, { at(23.6f, 23.6f, 0.0f).x, at(23.6f, 23.6f, 0.0f).y }, { at(11.6f, 23.6f, 0.0f).x, at(11.6f, 23.6f, 0.0f).y } }, g - 0.2f, g + 0.1f);
		const V3 p = at(25.2f, -24.0f, 4.0f), q = at(25.2f, 24.0f, 4.0f);
		b.mesh(p, q, 2.4f, true);
	}
	b.on("BLOCK", "AN_BLOCK", "AN_BLOCK");
	b.tint = kClad;
	b.box(-9.0f, 6.0f, -6.8f, 6.8f, 0.0f, 6.8f);
	b.tint = kTeam;
	b.loft({ rectAt(-9.2f, 6.2f, -7.0f, 7.0f, 6.2f), rectAt(-9.5f, 6.5f, -7.3f, 7.3f, 6.4f), rectAt(-9.5f, 6.5f, -7.3f, 7.3f, 7.6f), rectAt(-8.2f, 5.2f, -6.0f, 6.0f, 7.8f) }, false, false);
	b.tint = kTrim;
	b.box(-8.3f, 5.3f, -6.1f, 6.1f, 7.2f, 7.7f, 0.1f);
	b.tint = kCast; // slopes with slits all round
	for (int k = 0; k < 4; ++k)
	{
		const float a = 1.5707963f * static_cast<float>(k), half = (k & 1) ? 6.6f : 5.8f, from = (k & 1) ? 6.6f : 7.4f;
		b.aim({ -1.5f, 0.0f, 0.0f }, 0.0f, a * 57.29578f);
		b.tint = kStone;
		b.slab({ { from, 0.2f }, { from + 5.2f, 0.2f }, { from + 4.4f, 1.4f }, { from, 5.2f } }, -half, half, 0.2f);
		b.tint = kBore;
		const V3 up = unit({ -4.4f, 0.0f, 3.8f });
		for (float y : { -half * 0.45f, half * 0.45f })
		{
			b.plaque({ from + 2.0f, y, 3.5f }, kLeft, up, 3.6f, 1.0f, 0.06f);
			lit(b, { from + 2.02f, y, 3.54f }, kLeft, up, 3.2f, 0.6f);
		}
	}
	b.level();
	b.on("TURRET", "TURRET01", "TURRET01");
	const Tint grey = { 0.40f, 0.40f, 0.41f, 0.4f, 0.4f, Painted };
	b.tint = kCast;
	b.turned({ -1.6f, 0.0f, 7.6f }, { -1.6f, 0.0f, 10.2f }, { { 0.0f, 4.9f }, { 0.3f, 4.7f }, { 1.0f, 3.5f } }, 16);
	b.tint = grey;
	b.turned({ -1.6f, 0.0f, 10.0f }, { -1.6f, 0.0f, 11.2f }, { { 0.0f, 3.9f }, { 0.8f, 3.9f }, { 1.0f, 3.5f } }, 14);
	for (float side : { -1.0f, 1.0f })
	{
		b.slab({ { -5.4f, 10.8f }, { 2.6f, 10.8f }, { 1.4f, 17.2f }, { -2.0f, 17.2f } }, side * 3.0f - 0.55f, side * 3.0f + 0.55f, 0.2f);
		b.tint = kBronze;
		b.turned({ -0.4f, side * 3.5f, 15.2f }, { -0.4f, side * 4.4f, 15.2f }, { { 0.0f, 1.6f }, { 0.6f, 1.6f }, { 0.65f, 1.0f }, { 1.0f, 1.0f } }, 12);
		b.tint = grey;
	}
	// The gun, at the height the game's own model has it.
	const V3 pivot = { -0.4f, 0.0f, 15.2f };
	const float raised = 27.3f;
	b.on("CRADLE", "TURRETEL", "TURRETEL");
	b.aim(pivot, raised);
	b.tint = grey;
	b.box(-6.2f, 7.0f, -1.9f, 1.9f, -1.5f, 1.6f, 0.4f);
	b.tint = kSteel;
	b.turned({ -7.0f, 0.0f, 0.2f }, { 14.6f, 0.0f, 0.2f }, { { 0.0f, 1.3f }, { 0.1f, 1.7f }, { 0.3f, 1.7f }, { 0.31f, 1.4f }, { 1.0f, 1.25f } }, 14);
	b.rod({ 2.0f, 0.0f, 2.6f }, { 11.0f, 0.0f, 2.2f }, 0.75f, 10);
	b.tint = grey;
	b.box(12.0f, 14.0f, -2.3f, 2.3f, -1.4f, 1.7f, 0.35f);
	for (float side : { -1.0f, 1.0f })
		bar(b, { -4.4f, side * 2.5f, 0.6f }, { 13.0f, side * 2.1f, -0.4f }, 0.3f);
	b.box(-4.0f, -3.2f, -5.4f, 5.4f, 0.4f, 1.2f, 0.12f);
	b.on("BARREL", "BARREL01", "BARREL01");
	b.aim(pivot, raised);
	b.tint = kSteel;
	b.turned({ 14.0f, 0.0f, 0.2f }, { 27.2f, 0.0f, 0.2f }, { { 0.0f, 1.0f }, { 0.25f, 0.95f }, { 0.26f, 1.1f }, { 0.3f, 1.1f }, { 0.31f, 0.9f }, { 0.6f, 0.86f }, { 0.61f, 1.0f }, { 0.65f, 1.0f }, { 0.66f, 0.82f }, { 1.0f, 0.78f } }, 12, false);
	b.on("BADGE", "HOUSECOLOR03", "HOUSECOLOR03");
	b.aim(pivot, raised);
	b.tint = kTeam;
	b.turned({ 26.8f, 0.0f, 0.2f }, { 30.2f, 0.0f, 0.2f }, { { 0.0f, 0.8f }, { 0.0f, 1.45f }, { 0.8f, 1.25f }, { 1.0f, 1.1f }, { 1.0f, 0.65f } }, 12, false);
	b.tint = kBore;
	b.turned({ 28.4f, 0.0f, 0.2f }, { 30.2f, 0.0f, 0.2f }, { { 1.0f, 0.65f }, { 0.0f, 0.6f }, { 0.0f, 0.0f } }, 12, false);
	b.tint = kTeam;
	b.block({ { { -5.4f, -1.8f, 1.5f }, { 3.4f, -1.8f, 1.5f }, { 3.4f, 1.8f, 1.5f }, { -5.4f, 1.8f, 1.5f } }, { { -4.8f, -1.3f, 3.2f }, { 1.6f, -1.3f, 2.8f }, { 1.6f, 1.3f, 2.8f }, { -4.8f, 1.3f, 3.2f } } });
	for (int i = 0; i < 2; ++i)
	{
		const char *const n = i ? "DOOR01" : "DOOR02";
		b.on(n, n, n);
		b.tint = kIron;
		if (i)
			b.box(-9.6f, -9.1f, -6.2f, 6.2f, 0.6f, 6.0f, 0.12f);
		else
			b.box(6.1f, 6.6f, -6.2f, 6.2f, 0.6f, 6.0f, 0.12f);
	}
}

// The flag over what was taken.
void takenFlag(Builder &b)
{
	begin(b);
	b.metre = 0.4f;
	const struct { const char *joint; P2 from, to; } piece[3] = { { "HOUSECOLOR07", { 14.4f, 57.7f }, { 19.3f, 56.3f } }, { "HOUSECOLOR09", { 19.3f, 56.3f }, { 23.3f, 54.4f } }, { "HOUSECOLOR08", { 23.3f, 54.4f }, { 27.2f, 54.0f } } };
	for (int i = 0; i < 3; ++i)
	{
		b.on(piece[i].joint, piece[i].joint, piece[i].joint);
		const P2 p = piece[i].from, q = piece[i].to;
		b.tint = kTeam;
		b.plate({ { p.x, p.y - 0.08f }, { q.x, q.y - 0.08f }, { q.x, q.y + 0.08f }, { p.x, p.y + 0.08f } }, 31.4f, 39.4f);
		if (i != 1)
			continue;
		const V3 along = unit({ q.x - p.x, q.y - p.y, 0.0f }), mid = { (p.x + q.x) * 0.5f, (p.y + q.y) * 0.5f, 35.4f };
		for (float side : { -1.0f, 1.0f })
		{
			b.tint = kWhite;
			const V3 right = along * side, out = unit(cross(right, kUp));
			++b.shape;
			auto tip = [&](int k) { const float a = 1.5707963f + 0.6283185f * static_cast<float>(k), r = (k & 1) ? 0.76f : 1.95f; return mid + out * 0.14f + right * (r * std::cos(a)) + kUp * (r * std::sin(a)); };
			for (int k = 0; k < 10; ++k)
				b.face({ mid + out * 0.14f, tip(k), tip(k + 1) });
		}
	}
}
void wallPost(Builder &b)
{
	begin(b);
	b.metre = 0.4f;
	b.plates = 0.5f;
	b.tint = kCast;
	b.loft({ rectAt(-3.4f, 3.4f, -3.4f, 3.4f, -2.0f), rectAt(-3.3f, 3.3f, -3.3f, 3.3f, 0.8f), rectAt(-2.6f, 2.6f, -2.6f, 2.6f, 1.2f) }, false);
	b.tint = kClad;
	b.loft({ rectAt(-2.5f, 2.5f, -2.5f, 2.5f, 1.0f), rectAt(-1.5f, 1.5f, -1.5f, 1.5f, 9.0f) }, false, false);
	b.tint = kTeam;
	b.box(-1.8f, 1.8f, -1.8f, 1.8f, 8.8f, 9.8f, 0.2f);
	for (float z : { 3.5f, 5.5f, 7.5f })
		for (float side : { -1.0f, 1.0f })
		{
			const float r = 2.5f - (z - 1.0f) * 0.125f;
			b.tint = kIron;
			b.turned({ side * (r - 0.2f), 0.0f, z }, { side * (r + 0.6f), 0.0f, z }, { { 0.0f, 0.62f }, { 0.7f, 0.62f }, { 1.0f, 0.4f } }, 10);
			b.turned({ 0.0f, side * (r - 0.2f), z }, { 0.0f, side * (r + 0.6f), z }, { { 0.0f, 0.62f }, { 0.7f, 0.62f }, { 1.0f, 0.4f } }, 10);
		}
}
void wallBeams(Builder &b)
{
	begin(b);
	b.metre = 0.4f;
	b.plates = 0.5f;
	b.on("BODY", "BOX01", "BOX01");
	b.tint = kCast;
	b.slab({ { -10.0f, -2.0f }, { 10.0f, -2.0f }, { 10.0f, 1.8f }, { -10.0f, 1.8f } }, -0.9f, 0.9f, 0.25f);
	const struct { const char *joint; float z; } beam[3] = { { "HOUSECOLOR02", 3.5f }, { "HOUSECOLOR03", 5.5f }, { "HOUSECOLOR04", 7.5f } };
	for (const auto &r : beam)
	{
		b.on(r.joint, r.joint, r.joint);
		b.tint = kTeam;
		b.rod({ -10.0f, 0.0f, r.z }, { 10.0f, 0.0f, r.z }, 0.3f, 8);
	}
}
void barrier(Builder &b)
{
	begin(b);
	b.metre = 0.4f;
	b.plates = 0.5f;
	b.on("BODY", "BOX01");
	b.tint = kWhiteTin;
	b.loft({ rectAt(-1.2f, 1.2f, -1.2f, 2.0f, 0.0f), rectAt(-0.8f, 0.8f, -0.8f, 1.6f, 7.2f) }, false);
	b.tint = { 0.70f, 0.10f, 0.06f, 0.4f, 0.0f, Smooth };
	b.turned({ 0.9f, 0.4f, 4.4f }, { 1.3f, 0.4f, 4.4f }, { { 0.0f, 0.6f }, { 1.0f, 0.5f } }, 10);
	b.on("POLE", "OBJECT01");
	b.tint = kHazard;
	b.box(-0.35f, 0.25f, -23.0f, 2.4f, 5.3f, 6.3f, 0.1f);
	b.tint = kWhiteTin;
	b.box(-0.5f, 0.4f, 2.2f, 4.0f, 5.0f, 6.6f, 0.15f);
}

// The carrier: it sails towards -x.
void carrier(Builder &b)
{
	begin(b);
	b.plates = 3.0f;
	b.metre = 0.09f;
	b.on("BODY", "CHASSIS");
	const Tint hull = { 0.44f, 0.435f, 0.40f, 0.6f, 0.1f, Painted }, side = { 0.33f, 0.335f, 0.335f, 0.6f, 0.1f, Painted }, deck = { 0.165f, 0.17f, 0.18f, 0.93f, 0.0f, Ground };
	const float top = 45.0f;
	// Its sides, from the water up; the bow leans out.
	auto section = [&](float x0, float x1, float y0, float y1, float bow, float z) {
		return Ring{ { x0 + bow, (y0 + y1) * 0.5f, z }, { x0 + bow * 0.6f + 34.0f, y0 + 14.0f, z }, { x0 + 92.0f, y0, z }, { x1, y0, z }, { x1, y1, z }, { x0 + 92.0f, y1, z }, { x0 + bow * 0.6f + 34.0f, y1 - 14.0f, z } };
	};
	b.tint = { 0.20f, 0.085f, 0.07f, 0.8f, 0.0f, Painted };
	b.loft({ section(-286.0f, 268.0f, -46.0f, 40.0f, 0.0f, 0.0f), section(-280.0f, 272.0f, -50.0f, 44.0f, 0.0f, 4.6f) }, false, false);
	b.tint = hull;
	b.loft({ section(-280.0f, 272.0f, -50.0f, 44.0f, 0.0f, 4.6f), section(-262.0f, 268.0f, -54.0f, 46.0f, 0.0f, 24.0f), section(-254.0f, 262.0f, -57.0f, 47.0f, 0.0f, 38.0f) }, false, true);
	// The flight deck, its edge and the lift's bay at the stern.
	const Line plan = { { -265.0f, 0.0f }, { -240.0f, -40.0f }, { -225.0f, -45.0f }, { -150.0f, -46.0f }, { -48.0f, -90.0f }, { 120.0f, -93.0f }, { 223.0f, -93.0f }, { 249.0f, -76.0f }, { 262.0f, -56.0f }, { 262.0f, -18.6f }, { 262.0f, 19.4f }, { 249.0f, 37.0f }, { 223.0f, 55.6f }, { -44.0f, 51.0f }, { -93.0f, 47.0f }, { -225.0f, 47.0f }, { -241.0f, 41.0f } };
	Line under;
	for (P2 p : plan)
		under.push_back({ p.x * 0.985f, (p.y + 12.0f) * 0.94f - 12.0f });
	b.tint = side;
	b.loft({ flat(under, top - 9.0f), flat(plan, top - 4.6f), flat(plan, top - 0.6f) }, true, false);
	b.tint = deck;
	b.plates = 3.4f;
	++b.shape;
	b.face(flat({ plan[0], plan[1], plan[2], plan[3], plan[4], plan[5], plan[6], plan[7], plan[8], plan[9], { 216.0f, -18.6f }, { 216.0f, 19.4f }, plan[10], plan[11], plan[12], plan[13], plan[14], plan[15], plan[16] }, top - 0.6f));
	b.plates = 3.0f;
	b.tint = kBore; // the bay
	stripe(b, 216.0f, 262.0f, -18.6f, 19.4f, top - 0.7f);
	b.tint = side;
	b.box(262.0f, 268.0f, -20.6f, 21.4f, 4.0f, 41.0f, 0.5f);
	const float m = top - 0.5f;
	// The edge's pale line, the slanting runway, the catapults.
	b.tint = kWhiteLine; b.tint.r2 = deck.r; b.tint.g2 = deck.g; b.tint.b2 = deck.b;
	const Tint white = b.tint;
	auto line = [&](P2 from, P2 to, float w) {
		const float l = std::hypot(to.x - from.x, to.y - from.y), nx = -(to.y - from.y) / l * w * 0.5f, ny = (to.x - from.x) / l * w * 0.5f;
		++b.shape;
		b.face({ { from.x - nx, from.y - ny, m }, { to.x - nx, to.y - ny, m }, { to.x + nx, to.y + ny, m }, { from.x + nx, from.y + ny, m } });
	};
	line({ -140.0f, -46.0f }, { 250.0f, -23.0f }, 1.2f);
	line({ -50.0f, -85.0f }, { 240.0f, -70.0f }, 1.2f);
	line({ -12.0f, -48.0f }, { 252.0f, -34.0f }, 0.9f);
	line({ -12.0f, -72.0f }, { 250.0f, -58.0f }, 0.9f);
	for (int i = 0; i < 12; ++i)
		line({ -6.0f + 20.0f * static_cast<float>(i), -59.6f + 1.06f * static_cast<float>(i) }, { 5.0f + 20.0f * static_cast<float>(i), -59.0f + 1.06f * static_cast<float>(i) }, 1.0f);
	line({ -90.0f, 25.0f }, { -245.0f, 10.0f }, 1.3f);
	line({ -90.0f, -2.0f }, { -245.0f, -17.0f }, 1.3f);
	line({ -90.0f, 36.0f }, { -240.0f, 23.0f }, 0.8f);
	line({ -90.0f, -14.0f }, { -240.0f, -28.0f }, 0.8f);
	for (int i = 0; i < 9; ++i) // where aircraft stand
	{
		const float x = -58.0f + 26.4f * static_cast<float>(i);
		for (float y : { 30.0f, 0.0f })
		{
			b.tint = white;
			for (float s : { 0.0f, 5.0f, 10.0f, 15.0f })
				stripe(b, x + s, x + s + 1.4f, y, y + 10.4f, m);
		}
	}
	b.tint = kIron;
	for (float x : { 60.0f, 82.0f, 104.0f, 126.0f }) // arresting wires
		bar(b, { x, -72.0f, m + 0.3f }, { x, -40.0f, m + 0.3f }, 0.3f);
	b.tint = kYellowLine; b.tint.r2 = deck.r; b.tint.g2 = deck.g; b.tint.b2 = deck.b;
	outline(b, -43.0f, -35.0f, -80.0f, -44.0f, m, 0.9f);
	crosswise(b, { 0.0f, 0.0f, 0.0f });
	hatching(b, -79.0f, -45.0f, 36.0f, 42.0f, m, 2.6f);
	b.level();
	outline(b, -250.0f, -242.0f, -20.0f, 14.0f, m, 0.9f);
	for (float y : { -10.0f, 28.0f }) // the lifts' wells
	{
		b.tint = kBore;
		stripe(b, -89.0f, -72.0f, y - 9.0f, y + 16.0f, m);
	}
	// The catwalks and platforms along the sides.
	const struct { float x0, x1, y0, y1; } walk[3] = { { 6.0f, 96.0f, -106.0f, -91.0f }, { -106.0f, -46.0f, 48.0f, 62.0f }, { -204.0f, -122.0f, 46.0f, 60.0f } };
	for (const auto &w : walk)
	{
		const bool right = w.y0 < 0.0f;
		const float out = right ? w.y0 : w.y1, in = right ? w.y1 : w.y0, d = right ? 1.0f : -1.0f;
		b.tint = side;
		b.block({ { { w.x0, right ? -54.0f : in, 24.0f }, { w.x1, right ? -54.0f : in, 24.0f }, { w.x1 - 4.0f, in - d * 4.0f, 30.0f }, { w.x0 + 4.0f, in - d * 4.0f, 30.0f } }, { { w.x0, right ? -54.0f : in, 35.0f }, { w.x1, right ? -54.0f : in, 35.0f }, { w.x1 - 8.0f, out, 35.0f }, { w.x0 + 8.0f, out, 35.0f } }, { { w.x0, right ? -54.0f : in, 36.0f }, { w.x1, right ? -54.0f : in, 36.0f }, { w.x1 - 8.0f, out, 36.0f }, { w.x0 + 8.0f, out, 36.0f } } });
		railing(b, { w.x0 + 8.0f, out + d * 0.6f, 36.0f }, { w.x1 - 8.0f, out + d * 0.6f, 36.0f }, 4.0f, 9);
		const float x = (w.x0 + w.x1) * 0.5f, y = (in + out) * 0.5f;
		crate(b, { x - 8.0f, y, 36.0f }, 11.0f, 7.0f, 5.0f, 4.0f, { 0.30f, 0.33f, 0.20f, 0.8f, 0.0f, Wood });
		b.tint = kTeam;
		b.turned({ x + 6.0f, y, 38.4f }, { x + 22.0f, y, 38.4f }, { { 0.0f, 2.0f }, { 0.04f, 2.4f }, { 0.96f, 2.4f }, { 1.0f, 2.0f } }, 10);
	}
	// Its sides: badges, ports, the anchor.
	for (float s : { -1.0f, 1.0f })
	{
		const V3 right = s > 0.0f ? kOnLeft : kFore;
		const float y = s > 0.0f ? 45.6f : -53.6f;
		for (float x : { -168.0f, 92.0f })
		{
			b.tint = hull;
			b.badge({ x, y, 21.0f }, right, unit({ 0.0f, s * 0.12f, 1.0f }), 8.0f);
		}
		for (float x : { -124.0f, -10.0f, 28.0f, 136.0f, 250.0f })
			for (float z : { 15.0f, 19.0f, 23.0f })
			{
				b.tint = kBlack;
				b.plaque({ x, y - s * 0.6f, z }, right, kUp, 6.0f, 1.8f, 0.7f, 0.1f);
			}
		b.tint = kIron;
		b.plaque({ -226.0f, s > 0.0f ? 34.0f : -40.0f, 20.0f }, right, kUp, 5.0f, 8.0f, 6.0f, 0.4f);
	}
	// The island.
	b.tint = hull;
	b.block({ { { 178.0f, 22.0f, 44.0f }, { 226.0f, 22.0f, 44.0f }, { 226.0f, 47.0f, 44.0f }, { 178.0f, 47.0f, 44.0f } }, { { 186.0f, 23.0f, 58.0f }, { 225.0f, 23.0f, 58.0f }, { 225.0f, 46.0f, 58.0f }, { 186.0f, 46.0f, 58.0f } }, { { 194.0f, 24.0f, 72.0f }, { 224.0f, 24.0f, 72.0f }, { 224.0f, 45.0f, 72.0f }, { 194.0f, 45.0f, 72.0f } } });
	b.tint = kTeam;
	b.box(192.0f, 222.0f, 22.8f, 46.2f, 77.0f, 80.0f, 0.4f);
	b.tint = hull;
	b.box(193.0f, 221.0f, 24.0f, 45.0f, 71.0f, 77.4f, 0.4f);
	b.box(196.0f, 218.0f, 26.0f, 43.0f, 79.6f, 85.0f, 0.4f);
	for (int level = 0; level < 2; ++level)
	{
		const float z = level ? 82.6f : 74.6f, x0 = level ? 196.0f : 193.0f, x1 = level ? 218.0f : 221.0f, y0 = level ? 26.0f : 24.0f, y1 = level ? 43.0f : 45.0f;
		const struct { V3 at, right; float w; } face[4] = { { { x0, (y0 + y1) * 0.5f, z }, kOnBack, y1 - y0 - 3.0f }, { { x1, (y0 + y1) * 0.5f, z }, kOnFront, y1 - y0 - 3.0f }, { { (x0 + x1) * 0.5f, y0, z }, kFore, x1 - x0 - 3.0f }, { { (x0 + x1) * 0.5f, y1, z }, kOnLeft, x1 - x0 - 3.0f } };
		for (const auto &f : face)
		{
			b.tint = kGlass;
			b.plaque(f.at, f.right, kUp, f.w, 2.4f, 0.25f);
			lit(b, f.at + unit(cross(f.right, kUp)) * 0.3f, f.right, kUp, f.w * 0.96f, 1.9f);
		}
	}
	b.tint = kWhiteTin;
	b.turned({ 211.0f, 35.0f, 84.0f }, { 211.0f, 35.0f, 104.0f }, { { 0.0f, 2.4f }, { 0.5f, 1.8f }, { 1.0f, 1.2f } }, 10);
	b.tint = kSteel;
	for (float z : { 90.0f, 95.0f, 99.6f })
	{
		bar(b, { 200.0f, 35.0f, z }, { 220.0f, 35.0f, z }, 0.5f);
		bar(b, { 211.0f, 27.0f, z + 0.4f }, { 211.0f, 43.0f, z + 0.4f }, 0.5f);
		mast(b, { 201.0f, 35.0f, z }, 5.0f, 0.3f);
		mast(b, { 219.0f, 35.0f, z }, 4.0f, 0.3f);
	}
	b.tint = kTin;
	b.turned({ 222.4f, 35.0f, 58.0f }, { 222.4f, 35.0f, 82.0f }, { { 0.0f, 4.4f }, { 0.3f, 4.2f }, { 1.0f, 3.4f } }, 12);
	b.on("RADAR", "RADAR", "RADAR");
	b.tint = kSteel;
	b.turned({ 211.0f, 34.0f, 103.0f }, { 211.0f, 34.0f, 106.0f }, { { 0.0f, 1.6f }, { 1.0f, 1.2f } }, 10);
	b.tint = kWhiteTin;
	b.slab({ { 208.4f, 105.0f }, { 210.4f, 105.0f }, { 212.0f, 108.4f }, { 210.4f, 111.8f }, { 208.4f, 111.8f }, { 210.0f, 108.4f } }, 31.6f, 36.4f, 0.2f);
	static const char *const cloth[3] = { "FLAG01A", "FLAG01B", "FLAG01C" };
	const P2 at[4] = { { 199.0f, 19.0f }, { 203.0f, 19.2f }, { 206.0f, 20.0f }, { 208.4f, 22.0f } };
	b.on("BODY", "CHASSIS");
	mast(b, { 199.0f, 19.0f, 71.0f }, 15.0f, 0.4f);
	bar(b, { 199.0f, 19.0f, 71.4f }, { 199.0f, 24.0f, 71.4f }, 0.4f);
	for (int i = 0; i < 3; ++i)
	{
		b.on(cloth[i], cloth[i], cloth[i]);
		b.tint = kTeam;
		b.plate({ { at[i].x, at[i].y - 0.12f }, { at[i + 1].x, at[i + 1].y - 0.12f }, { at[i + 1].x, at[i + 1].y + 0.12f }, { at[i].x, at[i].y + 0.12f } }, 78.8f, 84.8f);
	}
}
void lift(Builder &b, float x0, float x1, float y0, float y1, float z0, float z1)
{
	b.tint = kTrim;
	b.box(x0, x1, y0, y1, z0, z1 - 0.1f, 0.15f);
	b.tint = { 0.26f, 0.265f, 0.28f, 0.8f, 0.1f, Ground };
	stripe(b, x0 + 1.4f, x1 - 1.4f, y0 + 1.4f, y1 - 1.4f, z1);
	b.tint = kHazard;
	outline(b, x0, x1, y0, y1, z1, 1.4f);
}
void deflectorOne(Builder &b)
{
	begin(b);
	b.on("BODY", "PLANEELEV17");
	lift(b, -84.8f, -72.4f, -17.4f, 7.8f, 46.0f, 47.4f);
}
void deflectorTwo(Builder &b)
{
	begin(b);
	b.on("BODY", "PLANEELEV18");
	lift(b, -88.6f, -76.4f, 17.4f, 42.6f, 46.0f, 47.4f);
}
void sternLift(Builder &b)
{
	begin(b);
	b.on("BODY", "PLANEELEV15");
	lift(b, 216.0f, 256.0f, -20.6f, 20.6f, 41.4f, 46.8f);
	// The aircraft it brings up, wings folded back.
	b.on("JET", "AIRPLANE01", "AIRPLANE01");
	const Tint grey = { 0.44f, 0.455f, 0.47f, 0.4f, 0.1f, Painted };
	b.tint = grey;
	auto rib = [&](float x, float w, float h, float z) { return Ring{ { x, -w, z }, { x, -w * 0.6f, z + h * 0.8f }, { x, 0.0f, z + h }, { x, w * 0.6f, z + h * 0.8f }, { x, w, z }, { x, 0.0f, z - h * 0.6f } }; };
	b.skin({ rib(219.2f, 0.1f, 0.1f, 24.9f), rib(215.0f, 1.0f, 0.9f, 25.0f), rib(210.0f, 1.8f, 1.2f, 25.1f), rib(200.0f, 2.3f, 1.2f, 25.1f), rib(194.0f, 1.8f, 1.0f, 25.0f) }, true, true, 0.8f);
	b.plate({ { 208.0f, -1.6f }, { 197.0f, -9.0f }, { 194.4f, -9.0f }, { 196.0f, -1.6f } }, 24.9f, 25.2f, 0.1f);
	b.plate({ { 208.0f, 1.6f }, { 196.0f, 1.6f }, { 194.4f, 8.6f }, { 197.0f, 8.6f } }, 24.9f, 25.2f, 0.1f);
	for (float s : { -1.0f, 1.0f })
		b.slab({ { 199.6f, 25.8f }, { 194.6f, 25.8f }, { 192.6f, 29.0f }, { 194.8f, 29.0f } }, s * 1.8f - 0.12f, s * 1.8f + 0.12f, 0.08f);
	b.tint = kGlass;
	b.skin({ rib(214.0f, 0.2f, 0.2f, 25.9f), rib(212.0f, 0.75f, 0.9f, 25.9f), rib(209.6f, 0.7f, 0.8f, 26.0f), rib(207.6f, 0.2f, 0.2f, 26.1f) }, true, true, 0.8f);
	b.tint = kBore;
	b.turned({ 194.2f, 0.0f, 25.0f }, { 192.6f, 0.0f, 25.0f }, { { 0.0f, 1.0f }, { 1.0f, 0.8f } }, 10);
	b.on("JETTEAM", "HOUSECOLOR01", "HOUSECOLOR01");
	b.tint = kTeam;
	b.plate({ { 199.4f, -7.4f }, { 197.0f, -9.05f }, { 194.35f, -9.05f }, { 194.7f, -7.4f } }, 24.85f, 25.26f, 0.05f);
	b.plate({ { 199.4f, 7.0f }, { 194.7f, 7.0f }, { 194.35f, 8.65f }, { 197.0f, 8.65f } }, 24.85f, 25.26f, 0.05f);
}
// The battleship: it sails towards +x. Its sides from the bow aft: how far out they are at the
// rail and at the water, and how high the rail is.
const float kKeel = -5.8f;
struct Rib { float x, wide, high, footX, foot; };
const Rib kRibs[] = { { 172.7f, 0.5f, 28.4f, 161.0f, 0.3f }, { 160.0f, 4.6f, 26.4f, 150.0f, 1.9f }, { 140.0f, 9.0f, 24.2f, 133.0f, 4.8f }, { 114.0f, 13.6f, 22.2f, 110.0f, 9.0f }, { 82.0f, 18.4f, 20.6f, 80.0f, 14.4f },
	{ 50.0f, 21.6f, 19.6f, 50.0f, 18.8f }, { 0.0f, 22.6f, 19.2f, 0.0f, 20.6f }, { -40.0f, 22.4f, 19.4f, -40.0f, 20.4f }, { -72.0f, 21.4f, 19.9f, -71.0f, 18.8f }, { -110.0f, 17.8f, 20.6f, -104.0f, 14.0f },
	{ -138.0f, 13.0f, 21.0f, -126.0f, 8.6f }, { -158.0f, 7.8f, 21.2f, -138.0f, 4.2f }, { -168.4f, 3.0f, 21.4f, -143.0f, 1.2f } };
const int kRibCount = static_cast<int>(sizeof(kRibs) / sizeof(kRibs[0]));
// How much of the way from the foot out to the rail, that far up.
float flare(float t) { return t < 0.12f ? t * 2.2f : t < 0.6f ? 0.264f + (t - 0.12f) * 0.85f : 0.672f + (t - 0.6f) * 0.82f; }
V3 ribAt(int i, float t, float out = 0.0f)
{
	const Rib &r = kRibs[i];
	return { r.footX + (r.x - r.footX) * t + (i == 0 ? out : i + 1 == kRibCount ? -out : 0.0f), std::max(r.foot + (r.wide - r.foot) * flare(t) + out, 0.05f), r.high * t };
}
Ring waterline(float t, float out = 0.0f, float up = 0.0f)
{
	Ring r;
	for (int i = 0; i < kRibCount; ++i)
		r.push_back(ribAt(i, t, out) + kUp * up);
	for (int i = kRibCount; i-- > 0;)
		r.push_back({ r[static_cast<size_t>(i)].x, -r[static_cast<size_t>(i)].y, r[static_cast<size_t>(i)].z });
	return r;
}
// The place on its left side at x, that far up, and what way it faces.
V3 sideAt(float x, float t, V3 *out = nullptr)
{
	int i = 0;
	while (i + 2 < kRibCount && ribAt(i + 1, t).x > x)
		++i;
	const V3 a = ribAt(i, t), c = ribAt(i + 1, t), p = a + (c - a) * ((x - a.x) / (c.x - a.x));
	if (out)
		*out = unit(cross(c - a, ribAt(i, std::min(t + 0.1f, 1.0f)) - ribAt(i, t)));
	return p;
}
struct ShipDeck { float wide, z; };
ShipDeck shipDeck(float x) { const V3 p = sideAt(x, 1.0f); return { p.y - 0.9f, p.z - 1.5f }; }

struct Ship
{
	Builder &b;
	bool burnt;
	void on(const char *name, const char *bones, const char *follows = nullptr) { b.on(name, bones, follows); b.origin = { 0.0f, kKeel, 0.0f }; }
	void hull() { on("BODY", "CHASSIS"); }
	void both() { b.stamps = { { b.part }, { b.part, { 0.0f, 2.0f * kKeel, 0.0f }, true } }; }
	void one() { b.stamps = { { b.part } }; }
	void shine(V3 at, V3 right, float w, float h)
	{
		const bool was = b.hidden;
		b.hidden = was || burnt;
		lit(b, at, right, kUp, w, h);
		b.hidden = was;
	}
};
// A plan with its corners cut off, by so much in front and behind.
Line cutPlan(float x0, float x1, float w, float front, float aft)
{
	return { { x1, -w + front }, { x1, w - front }, { x1 - front, w }, { x0 + aft, w }, { x0, w - aft }, { x0, -w + aft }, { x0 + aft, -w }, { x1 - front, -w } };
}
Line grown(Line p, float by)
{
	float x0 = 1e9f, x1 = -1e9f;
	for (P2 q : p) { x0 = std::min(x0, q.x); x1 = std::max(x1, q.x); }
	const float m = (x0 + x1) * 0.5f;
	for (P2 &q : p) { q.x += q.x > m ? by : -by; q.y += q.y > 0.0f ? by : -by; }
	return p;
}
const Tint kShipPaint = { 0.52f, 0.512f, 0.465f, 0.55f, 0.05f, Painted }, kShipSide = { 0.35f, 0.35f, 0.335f, 0.6f, 0.08f, Painted }, kShipDeck = { 0.205f, 0.205f, 0.225f, 0.93f, 0.0f, Ground }, kShipEdge = { 0.62f, 0.61f, 0.56f, 0.5f, 0.0f, Smooth };
// One storey: walls, a lip standing out round its roof.
void storey(Builder &b, const Line &plan, float z0, float z1, Tint roof = kShipPaint, float lip = 0.7f, Tint wall = kShipPaint)
{
	const Line edge = grown(plan, lip), in = grown(plan, lip - 1.1f);
	b.tint = wall;
	b.loft({ flat(plan, z0), flat(plan, z1 - 1.3f) }, false, false);
	b.tint = kShipEdge;
	b.loft({ flat(plan, z1 - 1.3f), flat(edge, z1 - 0.8f), flat(edge, z1), flat(in, z1), flat(in, z1 - 0.6f) }, false, false);
	b.tint = roof;
	++b.shape;
	b.face(flat(in, z1 - 0.6f));
}
// A gun house as its joints know it: turned that way about its pivot, its guns at that height.
void gunHouse(Ship &ship, float x, float base, float z, float facing, const char *house, const char *pitch, const char *const barrel[3])
{
	Builder &b = ship.b;
	auto on = [&](const char *name, const std::string &bones, const char *follows = nullptr) { b.on(name, bones, follows); b.aim({ x, kKeel, z }, 0.0f, facing); };
	ship.hull();
	b.tint = kShipSide;
	b.turned({ x, 0.0f, base }, { x, 0.0f, z - 4.9f }, { { 0.0f, 10.4f }, { 0.12f, 10.4f }, { 0.13f, 9.6f }, { 1.0f, 9.4f } }, 28);
	on(house, std::string(house) + "|CHASSIS", house);
	auto ring = [](float x0, float x1, float w, float nose, float up) { return Ring{ { x1, -nose, up }, { x1, nose, up }, { x1 - 6.4f, w, up }, { x0 + 4.0f, w, up }, { x0, w - 3.6f, up }, { x0, -w + 3.6f, up }, { x0 + 4.0f, -w, up }, { x1 - 6.4f, -w, up } }; };
	b.tint = kShipSide;
	b.loft({ ring(-13.4f, 9.6f, 9.4f, 7.4f, -5.0f), ring(-14.8f, 11.4f, 10.8f, 8.2f, -3.2f) }, true, false);
	b.tint = kShipPaint;
	b.loft({ ring(-14.8f, 11.4f, 10.8f, 8.2f, -3.2f), ring(-15.0f, 10.6f, 10.8f, 8.0f, 0.4f), ring(-14.2f, 6.4f, 9.6f, 7.2f, 2.9f) }, false, false);
	b.tint = kShipEdge;
	b.loft({ ring(-14.2f, 6.4f, 9.6f, 7.2f, 2.9f), ring(-13.7f, 5.6f, 9.0f, 6.8f, 3.4f) }, false, false);
	b.tint = kShipPaint;
	++b.shape;
	b.face(ring(-13.7f, 5.6f, 9.0f, 6.8f, 3.4f));
	// The team's: a broad plate across the roof, a panel on each cheek; its badge behind.
	b.tint = kTeam;
	b.box(-3.4f, 3.2f, -7.4f, 7.4f, 3.3f, 3.85f, 0.2f);
	for (float s : { -1.0f, 1.0f })
		b.plaque({ -4.0f, s * 10.7f, -1.3f }, s > 0.0f ? kOnLeft : kFore, kUp, 7.6f, 2.5f, 0.35f, 0.12f);
	b.tint = kBlack;
	b.turned({ -8.6f, 0.0f, 3.3f }, { -8.6f, 0.0f, 3.75f }, { { 0.0f, 3.5f }, { 1.0f, 3.4f } }, 20);
	b.tint = kWhite;
	b.star(-8.6f, 0.0f, 3.82f, 3.0f);
	// Range-finder ears, hatches, sights.
	b.tint = kShipEdge;
	for (float s : { -1.0f, 1.0f })
	{
		b.turned({ -10.0f, s * 9.6f, 0.6f }, { -10.0f, s * 12.4f, 0.6f }, { { 0.0f, 1.5f }, { 0.8f, 1.5f }, { 1.0f, 1.2f } }, 12);
		b.box(-12.4f, -9.8f, s * 6.6f - 1.3f, s * 6.6f + 1.3f, 3.2f, 3.9f, 0.2f);
		b.turned({ 4.0f, s * 5.6f, 3.2f }, { 4.0f, s * 5.6f, 4.7f }, { { 0.0f, 0.9f }, { 0.7f, 0.9f }, { 1.0f, 0.6f } }, 10);
	}
	b.tint = kGlass;
	for (float s : { -1.0f, 1.0f })
		b.turned({ -10.0f, s * 12.4f, 0.6f }, { -10.0f, s * 12.55f, 0.6f }, { { 0.0f, 0.95f }, { 1.0f, 0.95f } }, 12);
	b.tint = kIron;
	for (float s : { -1.0f, 1.0f })
		for (float up : { -2.2f, -0.9f, 0.4f, 1.7f }) // rungs up the back
			bar(b, { -14.9f, s * 3.0f - 0.9f, up }, { -14.9f, s * 3.0f + 0.9f, up }, 0.16f);
	// The guns, each in a bronze sleeve that lifts with them.
	on(pitch, std::string(pitch) + "|" + house + "|CHASSIS", house);
	const float side[3] = { 5.47f, 0.0f, -5.47f };
	const float droop[3] = { -5.0f, 4.0f, -2.5f };
	for (float y : side)
	{
		b.tint = kBronze;
		b.turned({ 6.4f, y, 0.0f }, { 13.4f, y, 0.0f }, { { 0.0f, 2.2f }, { 0.62f, 2.2f }, { 0.68f, 1.9f }, { 1.0f, 1.5f } }, 16);
	}
	for (int i = 0; i < 3; ++i)
	{
		on(barrel[i], std::string(barrel[i]) + "|" + pitch + "|" + house + "|CHASSIS", barrel[i]);
		if (ship.burnt)
			b.aim(b.origin + b.turnedTo({ 9.0f, side[i], 0.0f }), droop[i], facing);
		else
			b.origin = b.origin + b.turnedTo({ 9.0f, side[i], 0.0f });
		const V3 from = { -2.6f, 0.0f, 0.0f }, to = { 24.4f, 0.0f, 0.0f };
		b.tint = kGunmetal;
		b.tint.r = b.tint.g = 0.38f; b.tint.b = 0.40f; b.tint.metal = 0.5f;
		b.turned(from, to, { { 0.0f, 1.25f }, { 0.34f, 1.25f }, { 0.36f, 1.02f }, { 0.60f, 0.98f }, { 0.61f, 1.12f }, { 0.66f, 1.12f }, { 0.67f, 0.88f }, { 0.90f, 0.80f } }, 14, false);
		b.tint = kTeam;
		b.turned(from, to, { { 0.89f, 0.80f }, { 0.90f, 1.12f }, { 0.985f, 1.12f }, { 1.0f, 0.95f } }, 14, false);
		b.tint = kBore;
		b.turned(from, to, { { 1.0f, 0.95f }, { 1.0f, 0.6f }, { 0.97f, 0.0f } }, 14, false);
	}
}
// A small twin mount, a rack of launch cells, a white dome with its own gun.
void smallMount(Ship &ship, V3 at, float facing)
{
	Builder &b = ship.b;
	const V3 mid = b.origin;
	b.aim(mid + at, 0.0f, facing);
	b.tint = kShipSide;
	b.turned({ 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f }, { { 0.0f, 2.9f }, { 1.0f, 2.7f } }, 16);
	b.tint = kShipPaint;
	b.block({ rectAt(-2.7f, 2.6f, -2.3f, 2.3f, 0.9f), rectAt(-2.8f, 2.7f, -2.4f, 2.4f, 2.2f), rectAt(-2.4f, 1.2f, -1.9f, 1.9f, 3.9f) });
	b.tint = kGunmetal;
	for (float s : { -0.9f, 0.9f })
		b.turned({ 1.6f, s, 2.6f }, { 8.0f, s, 3.1f }, { { 0.0f, 0.55f }, { 0.4f, 0.5f }, { 0.41f, 0.32f }, { 0.93f, 0.28f }, { 0.94f, 0.42f }, { 1.0f, 0.42f } }, 8);
	b.level();
	b.origin = mid;
}
void domeGun(Ship &ship, V3 at, float facing)
{
	Builder &b = ship.b;
	const V3 mid = b.origin;
	b.aim(mid + at, 0.0f, facing);
	b.tint = kShipSide;
	b.box(-1.9f, 1.9f, -1.9f, 1.9f, 0.0f, 1.8f, 0.25f);
	b.tint = kWhiteTin;
	b.turned({ 0.0f, 0.0f, 1.7f }, { 0.0f, 0.0f, 7.2f }, { { 0.0f, 1.5f }, { 0.62f, 1.6f }, { 0.8f, 1.4f }, { 0.93f, 0.8f }, { 1.0f, 0.0f } }, 16, false);
	b.tint = kGunmetal;
	b.turned({ 0.8f, 0.0f, 2.9f }, { 5.2f, 0.0f, 3.3f }, { { 0.0f, 0.75f }, { 0.35f, 0.7f }, { 0.36f, 0.42f }, { 1.0f, 0.4f } }, 8);
	b.level();
	b.origin = mid;
}
void windows(Ship &ship, float x, float y, float z, V3 right, float w, float h)
{
	Builder &b = ship.b;
	b.tint = kShipEdge;
	b.plaque({ x, y, z }, right, kUp, w + 0.9f, h + 0.9f, 0.18f);
	b.tint = kGlass;
	b.plaque({ x, y, z }, right, kUp, w, h, 0.3f);
	ship.shine({ x + unit(cross(right, kUp)).x * 0.3f, y + unit(cross(right, kUp)).y * 0.3f, z }, right, w * 0.96f, h * 0.86f);
}

void shipHull(Ship &ship)
{
	Builder &b = ship.b;
	ship.hull();
	b.tint = { 0.24f, 0.10f, 0.08f, 0.8f, 0.0f, Painted };
	b.loft({ waterline(0.0f), waterline(0.12f) }, false, false);
	b.tint = kShipSide;
	b.loft({ waterline(0.12f), waterline(0.36f), waterline(0.6f) }, false, false);
	b.tint = kShipEdge; // a rubbing strake
	b.loft({ waterline(0.6f), waterline(0.61f, 0.7f), waterline(0.655f, 0.7f), waterline(0.67f) }, false, false);
	b.tint = kShipPaint;
	b.loft({ waterline(0.67f), waterline(0.965f) }, false, false);
	b.tint = kShipEdge;
	b.loft({ waterline(0.965f), waterline(0.975f, 0.35f), waterline(1.0f, 0.35f), waterline(1.0f, -0.6f), waterline(1.0f, -0.6f, -1.6f) }, false, false);
	b.tint = kShipDeck;
	++b.shape;
	const Ring rail = waterline(1.0f, -0.55f, -1.5f);
	for (int i = 0; i + 1 < kRibCount; ++i)
	{
		const V3 p = rail[static_cast<size_t>(i)], q = rail[static_cast<size_t>(i + 1)];
		b.face({ p, q, { q.x, -q.y, q.z }, { p.x, -p.y, p.z } });
	}
	// Along each side: the team's colours amidships under the rail, ports, the badge, an anchor.
	ship.on("TEAM", "HOUSECOLOR01|CHASSIS", "HOUSECOLOR01");
	ship.both();
	b.tint = kTeam;
	const float ends[] = { 96.0f, 82.0f, 50.0f, 0.0f, -40.0f, -72.0f, -104.0f };
	++b.shape;
	for (int i = 0; i + 1 < 7; ++i)
	{
		auto at = [&](float x, float t, float o) { V3 n, p = sideAt(x, t, &n); return p + n * o; };
		const float x0 = ends[i], x1 = ends[i + 1];
		b.face({ at(x0, 0.75f, 0.22f), at(x1, 0.75f, 0.22f), at(x1, 0.90f, 0.22f), at(x0, 0.90f, 0.22f) });
	}
	ship.hull();
	ship.both();
	auto fix = [&](float x, float t, float w, float h, float depth, Tint tint) {
		V3 n;
		const V3 p = sideAt(x, t, &n), right = unit(cross(kUp, n));
		b.tint = tint;
		b.plaque(p, right, cross(n, right), w, h, depth, 0.05f);
	};
	for (int i = 0; i < 22; ++i)
	{
		const float x = 122.0f - 10.6f * static_cast<float>(i);
		if (std::fabs(x - 21.0f) < 9.0f)
			continue;
		V3 n;
		const V3 p = sideAt(x, 0.46f, &n);
		b.tint = kShipEdge;
		b.turned(p - n * 0.2f, p + n * 0.25f, { { 0.0f, 0.95f }, { 1.0f, 0.85f } }, 8);
		b.tint = kGlass;
		b.turned(p + n * 0.2f, p + n * 0.32f, { { 0.0f, 0.55f }, { 1.0f, 0.55f } }, 6);
	}
	for (float x : { 64.0f, -22.0f, -86.0f }) // doors in the side
	{
		fix(x, 0.34f, 7.4f, 5.4f, 0.3f, kShipEdge);
		fix(x, 0.34f, 6.4f, 4.4f, 0.42f, kDark);
	}
	fix(144.0f, 0.70f, 3.0f, 3.0f, 0.4f, kShipEdge);
	V3 n;
	V3 p = sideAt(143.6f, 0.56f, &n);
	const V3 r = unit(cross(kUp, n)), u = cross(n, r);
	b.tint = kIron;
	b.plaque(p, r, u, { { -0.5f, -2.2f }, { 0.5f, -2.2f }, { 0.5f, 3.4f }, { -0.5f, 3.4f } }, 0.9f, 0.1f);
	b.plaque(p, r, u, { { 0.0f, -3.4f }, { 3.0f, -1.2f }, { 2.6f, 0.6f }, { 1.8f, -1.2f }, { 0.0f, -2.2f } }, 0.9f, 0.1f);
	b.plaque(p, r, u, { { 0.0f, -3.4f }, { 0.0f, -2.2f }, { -1.8f, -1.2f }, { -2.6f, 0.6f }, { -3.0f, -1.2f } }, 0.9f, 0.1f);
	ship.one();
	for (float s : { -1.0f, 1.0f })
	{
		p = sideAt(21.0f, 0.42f, &n);
		n.y *= s; p.y *= s;
		V3 right = unit(cross(kUp, n));
		b.tint = kShipSide;
		b.badge(p, right, cross(n, right), 5.2f);
		p = sideAt(154.0f, 0.80f, &n);
		n.y *= s; p.y *= s;
		right = unit(cross(kUp, n));
		b.tint = kWhite;
		b.stencil(p + n * 0.12f, right, cross(n, right), 4.6f, "27");
	}
}
void shipDeckGear(Ship &ship)
{
	Builder &b = ship.b;
	ship.hull();
	b.tint = kWhiteLine; b.tint.r2 = kShipDeck.r; b.tint.g2 = kShipDeck.g; b.tint.b2 = kShipDeck.b;
	auto across = [&](float x0, float x1) {
		const ShipDeck d0 = shipDeck(x0), d1 = shipDeck(x1);
		++b.shape;
		b.face({ { x1, d1.wide, d1.z + 0.08f }, { x0, d0.wide, d0.z + 0.08f }, { x0, -d0.wide, d0.z + 0.08f }, { x1, -d1.wide, d1.z + 0.08f } });
	};
	across(128.4f, 131.6f);
	across(120.4f, 123.4f);
	across(-119.6f, -116.4f);
	across(-160.0f, -157.0f);
	// Where a helicopter sets down, aft.
	const float pad = shipDeck(-137.0f).z + 0.25f;
	circle(b, -137.5f, 0.0f, 9.0f, 1.0f, pad);
	for (float s : { -1.0f, 1.0f })
		stripe(b, -141.6f, -133.4f, s * 2.6f - 0.6f, s * 2.6f + 0.6f, pad);
	stripe(b, -138.1f, -136.9f, -2.0f, 2.0f, pad);
	// Forward: the breakwater, the chains and their capstans, hatches.
	const float z = shipDeck(108.0f).z;
	b.tint = kShipPaint;
	for (float s : { -1.0f, 1.0f })
	{
		const V3 a = { 112.0f, 0.0f, z - 0.4f }, e = { 104.0f, s * 11.6f, z - 0.8f };
		b.block({ { a, e, e + V3{ -0.7f, 0.0f, 0.0f }, a + V3{ -0.7f, 0.0f, 0.0f } }, { a + V3{ 0.8f, 0.0f, 3.0f }, e + V3{ 0.8f, 0.0f, 2.8f }, e + V3{ 0.2f, 0.0f, 2.8f }, a + V3{ 0.2f, 0.0f, 3.0f } } });
	}
	for (float s : { -1.0f, 1.0f })
	{
		const float dz = shipDeck(140.0f).z;
		b.tint = kIron;
		b.turned({ 134.6f, s * 3.0f, dz - 0.8f }, { 134.6f, s * 3.0f, dz + 2.4f }, { { 0.0f, 1.7f }, { 0.3f, 1.6f }, { 0.45f, 1.0f }, { 0.7f, 1.0f }, { 0.85f, 1.5f }, { 1.0f, 1.3f } }, 14);
		b.tint = kRust;
		for (int i = 0; i < 6; ++i)
			b.box(136.6f + 1.9f * static_cast<float>(i), 138.0f + 1.9f * static_cast<float>(i), s * 3.0f - 0.36f, s * 3.0f + 0.36f, dz - 0.6f, dz + 0.45f + 0.12f * static_cast<float>(i), 0.1f);
		for (float x : { 150.0f, 118.0f, 92.0f, -84.0f, -112.0f, -150.0f }) // bollards
		{
			const ShipDeck d = shipDeck(x);
			b.tint = kIron;
			for (float o : { -1.1f, 1.1f })
				b.turned({ x + o, s * (d.wide - 1.6f), d.z - 0.2f }, { x + o, s * (d.wide - 1.6f), d.z + 1.9f }, { { 0.0f, 0.6f }, { 0.75f, 0.55f }, { 0.8f, 0.8f }, { 1.0f, 0.7f } }, 7);
		}
		for (float x : { 98.0f, 60.0f, 28.0f, -34.0f, -62.0f, -106.0f }) // vents and lockers
		{
			const ShipDeck d = shipDeck(x);
			const float y = s * (d.wide - 3.0f);
			b.tint = kShipEdge;
			b.turned({ x, y, d.z - 0.2f }, { x, y, d.z + 2.6f }, { { 0.0f, 0.8f }, { 0.6f, 0.8f }, { 0.62f, 1.4f }, { 0.9f, 1.4f }, { 1.0f, 0.8f } }, 9);
			b.tint = kShipPaint;
			b.box(x - 6.0f, x - 2.4f, y - 1.0f, y + 1.0f, d.z - 0.2f, d.z + 1.7f, 0.2f);
		}
	}
	for (float x : { 146.0f, 116.0f, -112.0f })
	{
		const float dz = shipDeck(x).z;
		b.tint = kShipPaint;
		b.box(x - 2.4f, x + 2.4f, -1.9f, 1.9f, dz - 0.3f, dz + 1.0f, 0.25f);
		b.tint = kIron;
		b.turned({ x, 0.0f, dz + 0.9f }, { x, 0.0f, dz + 1.3f }, { { 0.0f, 0.8f }, { 1.0f, 0.7f } }, 12);
	}
	mast(b, { 168.0f, 0.0f, shipDeck(168.0f).z }, 9.0f, 0.24f);
	mast(b, { -161.0f, 0.0f, shipDeck(-161.0f).z }, 10.0f, 0.26f);
	b.tint = kTeam;
	b.slab({ { -168.0f, shipDeck(-161.0f).z + 6.4f }, { -161.2f, shipDeck(-161.0f).z + 6.0f }, { -161.2f, shipDeck(-161.0f).z + 9.8f }, { -168.0f, shipDeck(-161.0f).z + 9.6f } }, -0.12f, 0.12f);
	// Boats on their cradles, abreast of the mast.
	ship.both();
	const float bz = shipDeck(-20.0f).z;
	auto rib = [&](float x, float w, float h) { return Ring{ { x, 17.6f, bz + 1.0f }, { x, 17.6f + w * 0.8f, bz + 1.5f + h * 0.2f }, { x, 17.6f + w, bz + 2.6f + h }, { x, 17.6f - w, bz + 2.6f + h }, { x, 17.6f - w * 0.8f, bz + 1.5f + h * 0.2f } }; };
	b.tint = kDark;
	b.block({ rib(-27.0f, 1.7f, 0.0f), rib(-18.0f, 1.8f, 0.0f), rib(-13.0f, 1.3f, 0.3f), rib(-10.6f, 0.2f, 0.9f) });
	b.tint = kOrange;
	b.rod({ -27.0f, 19.5f, bz + 2.7f }, { -13.4f, 19.2f, bz + 2.8f }, 0.5f, 8);
	b.rod({ -27.0f, 15.7f, bz + 2.7f }, { -13.4f, 16.0f, bz + 2.8f }, 0.5f, 8);
	b.tint = kCanvas;
	b.box(-25.0f, -20.6f, 16.5f, 18.7f, bz + 2.5f, bz + 4.0f, 0.4f);
	b.tint = kIron;
	for (float x : { -24.6f, -14.6f })
	{
		bar(b, { x, 14.6f, bz }, { x, 14.6f, bz + 7.4f }, 0.35f);
		bar(b, { x, 14.6f, bz + 7.4f }, { x, 18.2f, bz + 8.4f }, 0.3f);
		bar(b, { x, 17.9f, bz + 8.3f }, { x, 17.9f, bz + 3.0f }, 0.1f);
	}
	ship.one();
}
void shipHouses(Ship &ship)
{
	Builder &b = ship.b;
	ship.hull();
	const float d = 17.0f;
	// The long deckhouse before the bridge.
	storey(b, cutPlan(-5.0f, 53.0f, 15.6f, 4.0f, 0.4f), d, 27.4f);
	for (float s : { -1.0f, 1.0f })
	{
		const V3 right = s > 0.0f ? kOnLeft : kFore;
		for (int i = 0; i < 5; ++i)
			windows(ship, 43.0f - 9.6f * static_cast<float>(i), s * 15.6f, 23.0f, right, 3.2f, 1.7f);
		smallMount(ship, { 44.6f, s * 11.4f, 26.8f }, s * 24.0f);
		smallMount(ship, { 6.0f, s * 12.0f, 26.8f }, s * 70.0f);
		railing(b, { 38.0f, s * 15.4f, 27.3f }, { 12.0f, s * 15.4f, 27.3f }, 2.6f, 8);
	}
	// The bridge: a neck, then the wheelhouse standing out over it, glass all round the front.
	storey(b, cutPlan(-4.6f, 35.0f, 9.6f, 5.0f, 1.0f), 26.8f, 38.0f, kShipDeck);
	storey(b, cutPlan(15.0f, 38.6f, 11.8f, 6.4f, 1.2f), 37.4f, 45.6f, kShipDeck, 0.9f);
	const float wz = 41.4f;
	windows(ship, 38.6f, 0.0f, wz, kOnFront, 9.6f, 2.6f);
	for (float s : { -1.0f, 1.0f })
	{
		const V3 right = s > 0.0f ? kOnLeft : kFore, corner = s > 0.0f ? unit(V3{ -1.0f, 1.0f, 0.0f }) : unit(V3{ 1.0f, 1.0f, 0.0f });
		windows(ship, 35.4f, s * 8.6f, wz, corner, 7.4f, 2.6f);
		windows(ship, 27.6f, s * 11.8f, wz, right, 7.0f, 2.6f);
		for (float x : { 26.0f, 16.0f, 6.0f })
			windows(ship, x, s * 9.6f, 32.4f, right, 3.0f, 2.0f);
		b.tint = kShipPaint; // wings out over the side
		b.box(18.0f, 25.0f, s * 14.6f - 3.0f, s * 14.6f + 3.0f, 37.0f, 38.0f, 0.2f);
		b.block({ rectAt(20.0f, 23.0f, s * 10.4f - 1.0f, s * 10.4f + 1.0f, 31.0f), rectAt(18.4f, 24.6f, s * 14.4f - 2.8f, s * 14.4f + 2.8f, 37.1f) });
		railing(b, { 18.2f, s * 17.4f, 38.0f }, { 24.8f, s * 17.4f, 38.0f }, 2.6f, 3);
		b.tint = kLamp;
		b.turned({ 21.4f, s * 15.6f, 39.6f }, { 23.0f, s * 15.6f, 39.8f }, { { 0.0f, 0.7f }, { 0.8f, 1.1f }, { 1.0f, 1.0f } }, 12);
	}
	// Behind it the tower: a wide platform, the director's drum, its optics.
	storey(b, cutPlan(-16.0f, 15.0f, 8.6f, 1.4f, 1.4f), 26.8f, 48.6f, kShipDeck, 0.5f);
	storey(b, cutPlan(-12.0f, 16.6f, 9.8f, 5.0f, 2.4f), 48.0f, 52.4f, kShipDeck, 0.8f);
	for (float s : { -1.0f, 1.0f })
		for (float x : { 9.0f, -1.0f, -10.0f })
			windows(ship, x, s * 8.6f, 43.0f, s > 0.0f ? kOnLeft : kFore, 2.6f, 1.8f);
	b.tint = kShipPaint;
	b.turned({ 0.4f, 1.8f, 51.6f }, { 0.4f, 1.8f, 64.0f }, { { 0.0f, 6.6f }, { 0.45f, 5.8f }, { 0.47f, 6.5f }, { 0.55f, 6.5f }, { 0.57f, 5.7f }, { 0.9f, 5.4f }, { 0.92f, 6.0f }, { 1.0f, 5.8f } }, 24);
	for (int i = 0; i < 5; ++i)
	{
		const float a = (-64.0f + 32.0f * static_cast<float>(i)) * 0.0174533f;
		windows(ship, 0.4f + 5.48f * std::cos(a), 1.8f + 5.48f * std::sin(a), 61.0f, { -std::sin(a), std::cos(a), 0.0f }, 2.1f, 1.7f);
	}
	b.tint = kSteel;
	b.turned({ 0.41f, 2.18f, 63.8f }, { 0.41f, 2.18f, 65.6f }, { { 0.0f, 2.0f }, { 0.4f, 1.6f }, { 1.0f, 1.2f } }, 12);
	// Amidships and aft.
	storey(b, cutPlan(-31.0f, -5.2f, 9.8f, 0.4f, 0.4f), 24.2f, 27.6f);
	storey(b, cutPlan(-43.4f, -30.0f, 15.8f, 0.6f, 0.6f), d, 30.0f);
	storey(b, cutPlan(-78.0f, -55.6f, 14.8f, 0.6f, 6.4f), d, 26.0f);
	for (float s : { -1.0f, 1.0f })
	{
		const V3 right = s > 0.0f ? kOnLeft : kFore;
		windows(ship, -36.6f, s * 15.8f, 24.6f, right, 4.0f, 1.9f);
		windows(ship, -62.0f, s * 14.8f, 22.0f, right, 3.4f, 1.8f);
		// Two funnels, side by side, leaning back, black at the lip.
		auto lip = [&](float x, float z, float l, float w) { Ring r; for (int i = 0; i < 16; ++i) { const float a = 0.3926991f * static_cast<float>(i); r.push_back({ x + l * std::cos(a), s * 7.6f + w * std::sin(a), z }); } return r; };
		b.tint = kShipPaint;
		b.block({ lip(-36.0f, 29.0f, 5.0f, 4.0f), lip(-37.6f, 35.4f, 4.5f, 3.5f) }, false, false);
		b.tint = kTeam;
		b.block({ lip(-37.4f, 34.6f, 4.8f, 3.8f), lip(-38.0f, 37.0f, 4.7f, 3.7f) }, true, false);
		b.tint = kBlack;
		b.block({ lip(-38.0f, 37.0f, 4.7f, 3.7f), lip(-38.6f, 39.4f, 4.7f, 3.7f), lip(-38.6f, 39.4f, 4.0f, 3.0f), lip(-38.2f, 37.8f, 3.9f, 2.9f) }, false, false);
		b.tint = kBore;
		b.block({ lip(-38.4f, 37.7f, 4.0f, 3.0f), lip(-38.4f, 37.9f, 4.0f, 3.0f) });
		domeGun(ship, { -59.4f, s * 10.8f, 25.4f }, s * 90.0f);
		domeGun(ship, { 9.0f, s * 6.4f, 51.8f }, s * 40.0f);
	}
	// Launch cells in the roof aft, and what turns above them.
	b.tint = kShipSide;
	b.box(-67.0f, -57.4f, -6.6f, 6.6f, 25.2f, 26.3f, 0.2f);
	b.tint = kShipEdge;
	for (int i = 0; i < 2; ++i)
		for (int k = 0; k < 4; ++k)
			b.box(-66.2f + 4.2f * static_cast<float>(i), -62.6f + 4.2f * static_cast<float>(i), -5.9f + 3.0f * static_cast<float>(k), -3.1f + 3.0f * static_cast<float>(k), 26.2f, 26.7f, 0.15f);
	b.tint = kSteel;
	b.turned({ -68.83f, -0.39f, 25.2f }, { -68.83f, -0.39f, 30.5f }, { { 0.0f, 2.8f }, { 0.35f, 2.4f }, { 0.4f, 1.5f }, { 1.0f, 1.2f } }, 14);
	for (float s : { -1.0f, 1.0f })
	{
		b.tint = kIron;
		b.turned({ -73.4f, s * 8.6f, 25.3f }, { -73.4f, s * 8.6f, 26.8f }, { { 0.0f, 1.6f }, { 0.7f, 1.5f }, { 1.0f, 1.2f } }, 12);
		b.tint = kRed;
		b.turned({ -73.4f, s * 8.6f, 26.7f }, { -73.4f, s * 8.6f, 27.7f }, { { 0.0f, 0.95f }, { 0.6f, 0.9f }, { 1.0f, 0.4f } }, 12);
	}
	// The team's: what fills in between the houses, and the roofs' edges.
	ship.on("TEAM", "HOUSECOLOR01|CHASSIS", "HOUSECOLOR01");
	b.tint = kTeam;
	b.box(-30.4f, -5.0f, -14.0f, 14.0f, d, 24.8f, 0.4f);
	b.box(-55.8f, -43.0f, -12.4f, 12.4f, d, 24.8f, 0.4f);
	b.block({ flat(cutPlan(33.0f, 42.4f, 12.6f, 5.0f, 0.4f), 26.7f), flat(cutPlan(33.0f, 41.6f, 12.0f, 5.0f, 0.4f), 31.0f) });
	b.loft({ flat(cutPlan(14.8f, 38.8f, 12.0f, 6.4f, 1.2f), 37.7f), flat(cutPlan(14.7f, 38.95f, 12.15f, 6.4f, 1.2f), 37.8f), flat(cutPlan(14.7f, 38.95f, 12.15f, 6.4f, 1.2f), 39.3f), flat(cutPlan(14.8f, 38.8f, 12.0f, 6.4f, 1.2f), 39.4f) }, false, false);
	b.box(-29.0f, -20.6f, -8.0f, 8.0f, 26.9f, 28.1f, 0.3f);
}
void shipMasts(Ship &ship)
{
	Builder &b = ship.b;
	// The lattice mast stands on its own joint: a wreck's has come down.
	auto tower = [&](const char *name, const char *bones, const char *follows) { b.on(name, bones, follows); b.aim({ -14.2f, -8.52f, 23.41f }, ship.burnt ? 60.0f : 0.0f); };
	tower("TOWER", "TOWER|CHASSIS", "TOWER");
	auto leg = [](int k, float z) {
		const float t = (z - 18.6f) / 63.4f, fore = 4.6f, aft = -7.4f + 6.6f * t, w = 6.2f - 3.4f * t;
		return V3{ k == 0 || k == 3 ? fore : aft, k < 2 ? w : -w, z - 23.41f };
	};
	b.tint = kShipEdge;
	b.tint.metal = 0.2f;
	for (int k = 0; k < 4; ++k)
		bar(b, leg(k, 24.6f), leg(k, 82.0f), 0.52f);
	const float level[] = { 27.0f, 36.0f, 44.4f, 52.2f, 59.6f, 66.4f, 72.6f, 78.0f, 82.0f };
	for (int i = 0; i < 9; ++i)
		for (int k = 0; k < 4; ++k)
		{
			const int n = (k + 1) % 4;
			bar(b, leg(k, level[i]), leg(n, level[i]), 0.3f);
			if (i < 8)
			{
				bar(b, leg(k, level[i]), leg(n, level[i + 1]), 0.24f);
				bar(b, leg(n, level[i]), leg(k, level[i + 1]), 0.24f);
			}
		}
	b.tint = kShipPaint;
	b.block({ flat({ { 6.0f, -3.6f }, { 6.0f, 3.6f }, { -2.4f, 4.6f }, { -2.4f, -4.6f } }, 58.4f), flat({ { 7.0f, -4.6f }, { 7.0f, 4.6f }, { -3.6f, 6.0f }, { -3.6f, -6.0f } }, 59.8f) });
	b.tint = kTeam;
	b.block({ flat({ { 7.3f, -4.9f }, { 7.3f, 4.9f }, { -3.9f, 6.3f }, { -3.9f, -6.3f } }, 59.0f), flat({ { 7.3f, -4.9f }, { 7.3f, 4.9f }, { -3.9f, 6.3f }, { -3.9f, -6.3f } }, 60.2f) });
	b.tint = kShipEdge;
	bar(b, { 0.8f, -11.0f, 48.0f }, { 0.8f, 11.0f, 48.0f }, 0.4f); // a yard and its aerials
	for (float y : { -10.6f, -6.0f, 6.0f, 10.6f })
		mast(b, { 0.8f, y, 48.0f }, 5.4f, 0.2f);
	mast(b, { -2.6f, 4.6f, 60.0f }, 32.0f, 0.3f);
	mast(b, { -2.6f, -4.6f, 60.0f }, 20.0f, 0.26f);
	b.tint = kSteel;
	b.turned({ 2.3f, 0.46f, 60.0f }, { 2.3f, 0.46f, 64.6f }, { { 0.0f, 1.6f }, { 0.3f, 1.1f }, { 1.0f, 0.8f } }, 12);
	b.tint = kRed;
	b.turned({ -2.6f, 0.0f, 60.1f }, { -2.6f, 0.0f, 61.3f }, { { 0.0f, 0.7f }, { 0.6f, 0.7f }, { 1.0f, 0.3f } }, 10);
	// What turns: the air search on the mast, two bars lower down.
	const bool was = b.hidden;
	b.hidden = was || ship.burnt;
	b.on("RADAR3", "RADAR03|TOWER|CHASSIS", "RADAR03");
	b.origin = { -11.9f, -8.06f, 91.93f };
	auto bow = [](float y, float z) { return V3{ 2.2f - 0.028f * y * y, y, z }; };
	b.tint = kShipEdge;
	const float ys[] = { -7.0f, -4.7f, -2.3f, 0.0f, 2.3f, 4.7f, 7.0f };
	for (float z : { -3.8f, -1.9f, 0.0f, 1.9f, 3.8f })
		for (int i = 0; i < 6; ++i)
			bar(b, bow(ys[i], z), bow(ys[i + 1], z), z == -3.8f || z == 3.8f ? 0.3f : 0.18f);
	for (float y : ys)
		bar(b, bow(y, -3.8f), bow(y, 3.8f), y == -7.0f || y == 7.0f ? 0.3f : 0.18f);
	b.tint = kSteel;
	b.box(-0.9f, 2.0f, -0.9f, 0.9f, -4.0f, -2.2f, 0.2f);
	bar(b, { 0.0f, 0.0f, -2.4f }, { 2.0f, 0.0f, 1.8f }, 0.3f);
	bar(b, { 1.8f, 0.0f, -3.0f }, { 6.0f, 0.0f, -1.6f }, 0.26f);
	b.box(5.4f, 6.4f, -0.8f, 0.8f, -2.2f, -0.8f, 0.15f);
	b.hidden = was;
	const struct { const char *name, *joint; V3 at; bool along; } bars[2] = { { "RADAR2", "RADAR02", { 0.41f, -3.62f, 65.99f }, true }, { "RADAR1", "RADAR01", { -68.83f, -6.19f, 31.02f }, false } };
	for (const auto &r : bars)
	{
		b.on(r.name, std::string(r.joint) + "|CHASSIS", r.joint);
		b.aim(r.at, 0.0f, r.along ? 90.0f : 0.0f);
		b.tint = kWhiteTin;
		b.beam({ { -6.6f, -0.6f }, { 6.6f, -0.6f }, { 6.6f, 0.9f }, { -6.6f, 0.9f } }, -0.5f, 0.6f, 0.2f);
		b.tint = kTeam;
		for (float s : { -1.0f, 1.0f })
			b.box(-0.6f, 0.7f, s * 5.8f - 0.7f, s * 5.8f + 0.7f, -0.7f, 1.0f, 0.1f);
		b.tint = kSteel;
		b.turned({ 0.0f, 0.0f, -0.9f }, { 0.0f, 0.0f, 1.5f }, { { 0.0f, 1.2f }, { 0.8f, 1.0f }, { 1.0f, 0.6f } }, 12);
	}
}
// after: which way the guns aft lie at rest.
void battleship(Builder &b, float after)
{
	begin(b);
	b.metre = 0.11f;
	b.plates = 1.9f;
	b.on("LIGHTS", "CHASSIS", nullptr, Light);
	Ship ship = { b, b.wear == Burnt };
	shipHull(ship);
	shipDeckGear(ship);
	shipHouses(ship);
	static const char *const aft[3] = { "TUR1BARREL01", "TUR1BARREL02", "TUR1BARREL03" }, *const fore[3] = { "TUR2BARREL01", "TUR2BARREL02", "TUR2BARREL03" };
	gunHouse(ship, -93.74f, 18.0f, 28.25f, after, "TURRET01", "TURRETEL01", aft);
	gunHouse(ship, 69.48f, 18.0f, 27.41f, 0.0f, "TURRET02", "TURRETEL02", fore);
	shipMasts(ship);
	b.level();
}
void battleshipAft(Builder &b) { battleship(b, 180.0f); }
void battleshipFore(Builder &b) { battleship(b, 0.0f); }

// The hovercraft that lands tanks: a hall open in front, engines and cabins down its sides, two
// ducted fans behind. Measured as the game shows it, at 0.7 of its model's size.
const float kHoverScale = 1.0f / 0.7f;
// So many places evenly round a plan with its corners cut, going in and out between: lobes.
Ring hoverSkirt(float by, float z, float lobe, int lobes = 56)
{
	const Line plan = { { 23.0f + by, -11.4f - by * 0.4f }, { 23.0f + by, 11.4f + by * 0.4f }, { 17.6f + by * 0.4f, 16.6f + by }, { -24.6f - by * 0.4f, 16.6f + by }, { -26.2f - by, 15.0f + by * 0.4f }, { -26.2f - by, -15.0f - by * 0.4f }, { -24.6f - by * 0.4f, -16.6f - by }, { 17.6f + by * 0.4f, -16.6f - by } };
	float whole = 0.0f;
	for (size_t i = 0; i < plan.size(); ++i)
		whole += std::hypot(plan[(i + 1) % plan.size()].x - plan[i].x, plan[(i + 1) % plan.size()].y - plan[i].y);
	Ring r;
	const int n = lobes * 4;
	size_t side = 0;
	float before = 0.0f;
	for (int k = 0; k < n; ++k)
	{
		const float at = whole * static_cast<float>(k) / static_cast<float>(n);
		float l = std::hypot(plan[(side + 1) % plan.size()].x - plan[side].x, plan[(side + 1) % plan.size()].y - plan[side].y);
		while (side + 1 < plan.size() && at > before + l)
		{
			before += l;
			++side;
			l = std::hypot(plan[(side + 1) % plan.size()].x - plan[side].x, plan[(side + 1) % plan.size()].y - plan[side].y);
		}
		const P2 a = plan[side], c = plan[(side + 1) % plan.size()];
		const float t = (at - before) / l, out = lobe * std::sin(3.14159265f * static_cast<float>(k % 4) / 4.0f), nx = (c.y - a.y) / l, ny = -(c.x - a.x) / l;
		r.push_back({ a.x + (c.x - a.x) * t + nx * out, a.y + (c.y - a.y) * t + ny * out, z });
	}
	return r;
}
Line hoverDeck(float by) { return { { 22.2f + by, -10.9f }, { 22.2f + by, 10.9f }, { 17.2f, 15.8f + by }, { -24.2f, 15.8f + by }, { -25.4f - by, 14.6f }, { -25.4f - by, -14.6f }, { -24.2f, -15.8f - by }, { 17.2f, -15.8f - by } }; }
// The hall's section, its front leaning back the higher up.
Ring hoverHall(float x, float out, float lean)
{
	const P2 half[] = { { 9.0f + out, 3.9f }, { 9.0f + out, 11.2f }, { 6.9f + out * 0.6f, 13.7f + out } };
	Ring r;
	for (const P2 &p : half)
		r.push_back({ x - (p.y - 3.9f) * lean, p.x, p.y });
	for (int i = 2; i >= 0; --i)
		r.push_back({ x - (half[i].y - 3.9f) * lean, -half[i].x, half[i].y });
	return r;
}
void hovercraft(Builder &b)
{
	b.metre = 0.25f;
	b.plates = 1.05f;
	b.fit = [](V3 p) { return p * kHoverScale; };
	b.on("LIGHTS", "CHASSIS", nullptr, Light);
	b.on("BODY", "CHASSIS");
	// The skirt: fingers of black rubber on the water, the grey bag over them, a pale rail.
	b.tint = { 0.15f, 0.155f, 0.165f, 0.8f };
	b.loft({ hoverSkirt(-1.3f, -0.2f, 0.16f), hoverSkirt(-0.45f, 0.9f, 0.34f), hoverSkirt(0.0f, 1.7f, 0.22f) }, false, false);
	b.tint = { 0.27f, 0.285f, 0.31f, 0.75f, 0.0f, Smooth };
	b.loft({ hoverSkirt(0.0f, 1.7f, 0.22f), hoverSkirt(0.1f, 2.5f, 0.0f), hoverSkirt(-0.25f, 3.3f, 0.0f), hoverSkirt(-0.8f, 3.8f, 0.0f) }, false, false);
	b.tint = kShipEdge;
	b.loft({ flat(hoverDeck(0.25f), 3.6f), flat(hoverDeck(0.25f), 4.15f), flat(hoverDeck(-0.35f), 4.15f), flat(hoverDeck(-0.35f), 3.9f) }, false, false);
	b.tint = kShipDeck;
	++b.shape;
	b.face(flat(hoverDeck(-0.35f), 3.9f));
	b.tint = kYellowLine; b.tint.r2 = kShipDeck.r; b.tint.g2 = kShipDeck.g; b.tint.b2 = kShipDeck.b;
	for (float y : { -6.6f, 6.2f })
		stripe(b, -15.0f, 21.6f, y, y + 0.4f, 3.96f);
	// The hall: a shell with its inside, a dark end wall.
	b.tint = kShipPaint;
	const Ring back = hoverHall(-18.0f, 0.0f, 0.0f), front = hoverHall(19.6f, 0.0f, 0.62f), in = hoverHall(19.6f, -0.75f, 0.62f), end = hoverHall(-17.0f, -0.75f, 0.0f);
	auto skinOf = [&](const Ring &a, const Ring &c, bool inside) { // open below
		++b.shape;
		for (size_t i = 0; i + 1 < a.size(); ++i)
		{
			const Ring f = { a[i], c[i], c[i + 1], a[i + 1] };
			b.face(inside ? Ring(f.rbegin(), f.rend()) : f);
		}
	};
	skinOf(front, back, false);
	b.tint = kShipEdge;
	skinOf(in, front, false);
	b.tint = kShipSide;
	skinOf(in, end, true);
	b.tint = kDark;
	++b.shape;
	b.face(Ring(end.begin(), end.end()));
	b.tint = kShipPaint;
	++b.shape;
	b.face(Ring(back.rbegin(), back.rend()));
	b.louvre({ -18.0f, 0.0f, 8.4f }, kOnBack, kUp, 9.0f, 4.6f, 7, 0.2f);
	b.tint = kHazard; // the edge of the way in
	skinOf(hoverHall(19.66f, -0.72f, 0.62f), hoverHall(19.66f, -0.12f, 0.62f), false);
	// Frames over the hall between the team's bands.
	b.tint = kShipEdge;
	for (float x : { 6.6f, 2.8f, -1.0f, -4.8f, -13.6f })
	{
		skinOf(hoverHall(x + 0.3f, 0.28f, 0.0f), hoverHall(x - 0.3f, 0.28f, 0.0f), false);
		skinOf(hoverHall(x + 0.3f, 0.0f, 0.0f), hoverHall(x + 0.3f, 0.28f, 0.0f), false);
		skinOf(hoverHall(x - 0.3f, 0.28f, 0.0f), hoverHall(x - 0.3f, 0.0f, 0.0f), false);
	}
	// On its roof: the star, coolers, hatches, the lamps, aerials.
	b.tint = kBlack;
	b.turned({ 0.9f, 0.0f, 13.4f }, { 0.9f, 0.0f, 14.15f }, { { 0.0f, 4.1f }, { 0.85f, 4.1f }, { 1.0f, 3.95f } }, 28);
	b.tint = kWhite;
	b.star(0.9f, 0.0f, 14.22f, 3.55f);
	b.tint = kShipSide;
	b.box(-16.6f, -14.4f, -4.6f, 4.6f, 13.4f, 14.3f, 0.15f);
	b.louvre({ -15.5f, 0.0f, 14.3f }, kOnTop, kLeft, 1.6f, 8.0f, 9, 0.14f);
	b.tint = kShipEdge;
	for (float s : { -1.0f, 1.0f })
	{
		b.tint = kShipEdge;
		b.box(-13.2f, -11.6f, s * 2.3f - 0.8f, s * 2.3f + 0.8f, 13.5f, 14.0f, 0.12f);
		b.tint = kRed;
		b.turned({ -12.43f, s * 2.3f, 13.9f }, { -12.43f, s * 2.3f, 14.6f }, { { 0.0f, 0.5f }, { 0.6f, 0.46f }, { 1.0f, 0.2f } }, 12);
		b.tint = kShipEdge;
		b.box(-6.6f, -5.4f, s * 4.6f - 1.1f, s * 4.6f + 1.1f, 13.5f, 13.95f, 0.12f);
	}
	// Down each side: the lift engines' houses, their intakes, a nozzle that turns, the drive aft.
	b.use(kShipPaint, true);
	b.plate({ { -4.6f, 8.8f }, { 4.4f, 8.8f }, { 4.4f, 13.6f }, { 3.4f, 14.6f }, { -3.6f, 14.6f }, { -4.6f, 13.6f } }, 3.9f, 9.3f, 0.3f);
	b.plate({ { -13.4f, 8.8f }, { -5.4f, 8.8f }, { -5.4f, 13.4f }, { -6.2f, 14.2f }, { -12.6f, 14.2f }, { -13.4f, 13.4f } }, 3.9f, 8.3f, 0.3f);
	b.louvre({ 0.0f, 14.6f, 6.4f }, kOnLeft, kUp, 5.6f, 2.8f, 6, 0.16f);
	b.louvre({ -9.4f, 14.2f, 6.2f }, kOnLeft, kUp, 4.8f, 2.4f, 5, 0.16f);
	b.tint = kShipEdge;
	b.box(-4.9f, 4.7f, 8.8f, 14.8f, 9.1f, 9.55f, 0.12f);
	b.box(-13.7f, -5.1f, 8.8f, 14.4f, 8.1f, 8.5f, 0.12f);
	b.tint = kGunmetal; // intakes, round, under their caps
	for (float x : { -11.2f, -7.8f })
		b.turned({ x, 11.6f, 8.4f }, { x, 11.6f, 10.0f }, { { 0.0f, 1.3f }, { 0.45f, 1.3f }, { 0.46f, 1.0f }, { 0.6f, 1.0f }, { 0.61f, 1.55f }, { 0.85f, 1.5f }, { 1.0f, 0.9f } }, 14);
	b.tint = kTin; b.tint.kind = Smooth; // the nozzle
	b.turned({ 1.9f, 11.7f, 9.4f }, { 1.9f, 11.7f, 11.3f }, { { 0.0f, 1.7f }, { 0.3f, 1.65f }, { 0.35f, 1.25f }, { 1.0f, 1.25f } }, 16, false);
	b.turned({ 2.6f, 11.7f, 11.9f }, { -1.7f, 11.7f, 12.5f }, { { 0.0f, 0.4f }, { 0.08f, 1.05f }, { 0.25f, 1.4f }, { 0.8f, 1.35f }, { 0.82f, 1.6f }, { 1.0f, 1.55f } }, 16, false);
	b.tint = kBore;
	b.turned({ 2.6f, 11.7f, 11.9f }, { -1.7f, 11.7f, 12.5f }, { { 1.0f, 1.55f }, { 0.96f, 1.2f }, { 0.6f, 0.0f } }, 16, false);
	b.tint = kGunmetal; // pipes to the fans
	b.turned({ -5.0f, 12.6f, 9.3f }, { -17.4f, 12.0f, 10.3f }, { { 0.0f, 0.5f }, { 0.05f, 0.85f }, { 0.5f, 0.85f }, { 0.52f, 0.6f }, { 1.0f, 0.5f } }, 12);
	b.tint = kShipPaint; // what the fans stand on
	b.block({ rectAt(-25.0f, -16.6f, 9.4f, 14.2f, 3.9f), rectAt(-24.2f, -18.6f, 10.4f, 13.2f, 5.9f) });
	b.plate({ { -17.6f, 10.4f }, { -14.6f, 10.4f }, { -14.6f, 13.4f }, { -17.6f, 13.4f } }, 3.9f, 11.4f, 0.3f);
	b.tint = kShipEdge;
	b.box(-17.8f, -14.4f, 10.2f, 13.6f, 11.2f, 11.6f, 0.12f);
	const V3 fan = { -25.2f, 11.77f, 10.55f }, mouthAt = { -20.4f, 11.77f, 10.55f };
	b.tint = kShipSide;
	b.turned(fan, mouthAt, { { 0.0f, 4.72f }, { 0.0f, 5.0f }, { 0.12f, 5.15f }, { 0.8f, 5.2f }, { 0.95f, 5.24f }, { 1.0f, 5.0f }, { 0.97f, 4.78f }, { 0.0f, 4.72f } }, 32, false);
	b.tint = kSteel;
	for (int i = 0; i < 4; ++i)
	{
		const float a = 0.7853982f + 1.5707963f * static_cast<float>(i);
		b.rod({ -20.9f, 11.77f + 0.6f * std::cos(a), 10.55f + 0.6f * std::sin(a) }, { -20.9f, 11.77f + 4.85f * std::cos(a), 10.55f + 4.85f * std::sin(a) }, 0.16f, 6);
	}
	b.tint = kShipEdge; // rudders
	for (float y : { 9.9f, 13.6f })
		b.slab({ { -26.5f, 6.8f }, { -25.0f, 6.4f }, { -25.0f, 14.6f }, { -26.5f, 14.2f } }, y - 0.14f, y + 0.14f, 0.05f);
	for (float x : { 14.0f, 6.4f, -14.0f }) // bollards
	{
		b.tint = kIron;
		b.turned({ x, 15.0f, 3.9f }, { x, 15.0f, 4.9f }, { { 0.0f, 0.32f }, { 0.7f, 0.3f }, { 0.75f, 0.45f }, { 1.0f, 0.4f } }, 8);
	}
	railing(b, { 12.0f, 15.5f, 4.1f }, { -3.6f, 15.5f, 4.1f }, 1.6f, 7);
	b.use(kShipPaint);
	// In front, on the right the wheelhouse, on the left the gun over the stores.
	b.block({ flat({ { 13.8f, -8.8f }, { 6.0f, -8.8f }, { 6.0f, -14.4f }, { 12.6f, -14.4f }, { 13.8f, -13.2f } }, 3.9f), flat({ { 13.8f, -8.8f }, { 6.0f, -8.8f }, { 6.0f, -14.4f }, { 12.6f, -14.4f }, { 13.8f, -13.2f } }, 10.2f) });
	b.block({ flat({ { 14.6f, -8.4f }, { 5.8f, -8.4f }, { 5.8f, -14.8f }, { 13.0f, -14.8f }, { 14.6f, -13.4f } }, 10.2f), flat({ { 13.6f, -8.8f }, { 6.2f, -8.8f }, { 6.2f, -14.2f }, { 12.4f, -14.2f }, { 13.6f, -13.0f } }, 13.0f) });
	b.tint = kShipEdge;
	b.block({ flat({ { 14.2f, -8.4f }, { 5.8f, -8.4f }, { 5.8f, -14.6f }, { 12.8f, -14.6f }, { 14.2f, -13.3f } }, 12.9f), flat({ { 14.2f, -8.4f }, { 5.8f, -8.4f }, { 5.8f, -14.6f }, { 12.8f, -14.6f }, { 14.2f, -13.3f } }, 13.4f) });
	auto pane = [&](V3 at, V3 right, V3 up, float w, float h) {
		b.tint = kGlass;
		b.plaque(at, right, up, w, h, 0.12f);
		if (b.wear != Burnt)
			lit(b, at + unit(cross(right, up)) * 0.12f, right, up, w * 0.94f, h * 0.86f);
	};
	pane({ 14.05f, -11.0f, 11.6f }, kOnFront, { -0.36f, 0.0f, 1.0f }, 4.0f, 1.8f);
	pane({ 10.9f, -14.5f, 11.6f }, kFore, { 0.0f, 0.21f, 1.0f }, 3.4f, 1.8f);
	pane({ 7.6f, -14.5f, 11.6f }, kFore, { 0.0f, 0.21f, 1.0f }, 2.2f, 1.8f);
	b.tint = kDark;
	b.plaque({ 9.0f, -14.4f, 6.7f }, kFore, kUp, 2.2f, 4.4f, 0.12f, 0.03f);
	mast(b, { 7.0f, -9.8f, 13.3f }, 5.0f, 0.12f);
	b.tint = kSteel;
	b.turned({ 9.0f, -11.4f, 13.3f }, { 9.0f, -11.4f, 14.4f }, { { 0.0f, 0.7f }, { 0.5f, 0.5f }, { 1.0f, 0.4f } }, 12);
	b.tint = kWhiteTin;
	b.box(8.5f, 9.5f, -13.6f, -9.2f, 14.3f, 14.9f, 0.12f);
	b.tint = kShipPaint;
	b.plate({ { 6.0f, 8.8f }, { 13.8f, 8.8f }, { 13.8f, 13.2f }, { 12.6f, 14.4f }, { 6.0f, 14.4f } }, 3.9f, 9.0f, 0.3f);
	b.tint = kShipEdge;
	b.plate({ { 5.8f, 8.8f }, { 14.0f, 8.8f }, { 14.0f, 13.3f }, { 12.7f, 14.6f }, { 5.8f, 14.6f } }, 8.8f, 9.3f, 0.1f);
	b.tint = kShipSide;
	b.turned({ 9.8f, 11.6f, 9.2f }, { 9.8f, 11.6f, 10.0f }, { { 0.0f, 2.2f }, { 1.0f, 2.0f } }, 16);
	b.tint = kShipPaint;
	b.block({ rectAt(7.9f, 11.7f, 10.0f, 13.2f, 9.9f), rectAt(7.8f, 11.8f, 9.9f, 13.3f, 10.9f), rectAt(8.2f, 10.6f, 10.4f, 12.8f, 12.2f) });
	b.tint = kBronze;
	b.turned({ 11.0f, 11.6f, 11.2f }, { 12.6f, 11.6f, 11.3f }, { { 0.0f, 0.75f }, { 0.7f, 0.7f }, { 1.0f, 0.45f } }, 12);
	b.tint = kGunmetal;
	for (float s : { -0.32f, 0.32f })
		b.turned({ 12.2f, 11.6f + s, 11.25f }, { 16.4f, 11.6f + s, 11.6f }, { { 0.0f, 0.26f }, { 0.4f, 0.24f }, { 0.41f, 0.16f }, { 0.92f, 0.15f }, { 0.93f, 0.24f }, { 1.0f, 0.23f } }, 8);
	for (float s : { -1.0f, 1.0f }) // its badge, one on each side of the way in
	{
		b.tint = kShipPaint;
		b.badge({ 13.8f, s * 11.2f, 6.9f }, kOnFront, kUp, 1.5f);
		b.tint = kLamp;
		b.turned({ 13.7f, s * 9.6f, 8.6f }, { 14.4f, s * 9.6f, 8.5f }, { { 0.0f, 0.4f }, { 0.8f, 0.5f }, { 1.0f, 0.44f } }, 10);
	}
	// What turns in the ducts.
	for (int k = 0; k < 2; ++k)
	{
		const char *const joint = k ? "FAN02" : "FAN01";
		const V3 mid = { -22.6f, k ? 11.68f : -11.86f, 10.67f };
		b.on(joint, std::string(joint) + "|CHASSIS", joint);
		b.tint = kGunmetal;
		b.turned(mid + V3{ -0.9f, 0.0f, 0.0f }, mid + V3{ 1.9f, 0.0f, 0.0f }, { { 0.0f, 0.2f }, { 0.2f, 0.75f }, { 0.75f, 0.8f }, { 0.95f, 0.45f }, { 1.0f, 0.0f } }, 14);
		for (int i = 0; i < 5; ++i)
		{
			const float a = 1.2566371f * static_cast<float>(i);
			const V3 out = { 0.0f, std::cos(a), std::sin(a) }, across = { 0.0f, -std::sin(a), std::cos(a) };
			auto rib = [&](float r, float half, float twist, float thick) {
				const V3 m = mid + out * r, c = unit(across + V3{ twist, 0.0f, 0.0f }), t = unit(cross(c, out)) * thick;
				return Ring{ m - c * half - t, m + c * half - t, m + c * half + t, m - c * half + t };
			};
			b.tint = kDark;
			b.block({ rib(0.6f, 0.45f, 0.9f, 0.12f), rib(2.2f, 0.85f, 0.6f, 0.09f), rib(3.9f, 0.75f, 0.42f, 0.06f) });
			b.tint = kTeam;
			b.block({ rib(3.9f, 0.76f, 0.42f, 0.065f), rib(4.5f, 0.6f, 0.36f, 0.05f) });
		}
	}
	// The team's: two broad bands over the hall, one round each duct, a line under the wheelhouse.
	b.on("TEAM", "HOUSECOLOR01|CHASSIS", "HOUSECOLOR01");
	b.tint = kTeam;
	for (float x : { 10.4f, -8.9f })
	{
		skinOf(hoverHall(x + 1.35f, 0.34f, 0.0f), hoverHall(x - 1.35f, 0.34f, 0.0f), false);
		skinOf(hoverHall(x + 1.35f, 0.0f, 0.0f), hoverHall(x + 1.35f, 0.34f, 0.0f), false);
		skinOf(hoverHall(x - 1.35f, 0.34f, 0.0f), hoverHall(x - 1.35f, 0.0f, 0.0f), false);
	}
	b.box(5.9f, 12.6f, -14.55f, -14.3f, 9.0f, 9.9f, 0.05f);
	b.box(5.9f, 12.6f, 14.3f, 14.55f, 7.4f, 8.3f, 0.05f);
	b.use(kTeam, true);
	b.turned(fan, mouthAt, { { 0.3f, 5.15f }, { 0.31f, 5.36f }, { 0.74f, 5.38f }, { 0.75f, 5.18f } }, 32, false);
}
// Its ramp lies down before it, on a joint of its own.
void hoverRampOn(Builder &b, const char *joint)
{
	b.metre = 0.25f;
	b.plates = 1.05f;
	b.fit = [](V3 p) { return p * kHoverScale; };
	b.on("RAMP", joint, joint);
	const Line side = { { 20.9f, 4.15f }, { 29.3f, -0.25f }, { 29.55f, 0.0f }, { 21.1f, 4.75f } };
	b.tint = kShipPaint;
	b.slab(side, -7.8f, 7.8f, 0.08f);
	const V3 down = unit(V3{ 8.45f, 0.0f, -4.75f }), up = unit(cross(down, kLeft));
	auto at = [&](float along, float y) { return V3{ 21.1f, y, 4.75f } + down * along; };
	b.tint = kShipSide;
	for (int i = 0; i < 8; ++i) // treads across it
		b.block({ { at(0.9f + static_cast<float>(i), -6.4f), at(1.3f + static_cast<float>(i), -6.4f), at(1.3f + static_cast<float>(i), 6.4f), at(0.9f + static_cast<float>(i), 6.4f) },
			{ at(1.0f + static_cast<float>(i), -6.3f) + up * 0.16f, at(1.2f + static_cast<float>(i), -6.3f) + up * 0.16f, at(1.2f + static_cast<float>(i), 6.3f) + up * 0.16f, at(1.0f + static_cast<float>(i), 6.3f) + up * 0.16f } });
	b.tint = kHazard;
	for (float s : { -1.0f, 1.0f })
		b.block({ { at(0.2f, s * 7.2f - 0.4f), at(9.4f, s * 7.2f - 0.4f), at(9.4f, s * 7.2f + 0.4f), at(0.2f, s * 7.2f + 0.4f) },
			{ at(0.4f, s * 7.2f - 0.3f) + up * 0.4f, at(9.2f, s * 7.2f - 0.3f) + up * 0.4f, at(9.2f, s * 7.2f + 0.3f) + up * 0.4f, at(0.4f, s * 7.2f + 0.3f) + up * 0.4f } });
}
void hoverRamp(Builder &b) { hoverRampOn(b, "CARGODOOROPEN"); }
void hoverRampClosing(Builder &b) { hoverRampOn(b, "CARGODOORCLOSE"); }
}

const std::vector<Design> &designsUSABuildings()
{
	static const std::vector<Design> s_all = {
		bright(1.81f, { "abbtcmdhq", { "abbtcmdhqs", "abbtcmdhql", "abbtcmdhqa" }, {}, {}, commandCenter, false, true, 4096u }),
		bright(1.39f, { "abbtcmdhq_ac", {}, {}, {}, radar, false, true, 1024u }),
		bright(1.87f, { "abbarracks", {}, {}, {}, barracks, false, true, 4096u }),
		bright(1.60f, { "abwarfact", {}, {}, {}, warFactory, false, true, 4096u }),
		bright(1.28f, { "abwarfact_a1", { "abwarfact_a3" }, {}, {}, factoryCrane, false, true, 1024u }),
		bright(1.50f, { "abwarfact_a7", {}, {}, {}, factoryBelts, false, true, 1024u }),
		bright(1.55f, { "abwarfact_a8", {}, {}, {}, factoryDoor, false, true, 1024u }),
		bright(1.80f, { "abpwrplant", {}, {}, {}, powerPlant, false, true, 4096u }),
		bright(1.63f, { "abpwrplant_a1", {}, {}, {}, controlRods, false, true, 1024u }),
		bright(1.86f, { "abpwrplantsw_a1", { "abpwrplants_a1" }, {}, {}, controlRodsSW, false, true, 1024u }),
		bright(1.86f, { "abpwrplants_a1d", {}, {}, {}, sunkenRodsOne, false, true, 1024u }),
		bright(1.45f, { "abpwrplants_a1e", {}, {}, {}, sunkenRodsTwo, false, true, 1024u }),
		bright(1.71f, { "absupplyct", {}, {}, {}, supplyCenter, false, true, 4096u }),
		bright(1.46f, { "absupplyct_a7", { "absupplyct_a8" }, {}, {}, supplyCrane, false, true, 1024u }),
		bright(1.51f, { "absupplyct_a9", {}, {}, {}, supplyBelts, false, true, 1024u }),
		bright(2.23f, { "abbtcmdhq_a7", {}, {}, {}, garageDoor, false, true, 1024u }),
		bright(1.70f, { "abarfrccmd", {}, {}, {}, airfield, false, true, 4096u }),
		bright(1.18f, { "abarfrccmd_a2", {}, {}, {}, airfieldDoorOne, false, true, 1024u }),
		bright(1.19f, { "abarfrccmd_a3", {}, {}, {}, airfieldDoorTwo, false, true, 1024u }),
		bright(1.80f, { "abarfrccmd_a7", {}, {}, {}, hangarDoorOne, false, true, 1024u }),
		bright(2.73f, { "abarfrccmd_a8", {}, {}, {}, hangarDoorTwo, false, true, 1024u }),
		bright(1.85f, { "abstrategy", {}, {}, {}, strategyCenter, false, true, 4096u }),
		bright(1.53f, { "abstrategy_a1", {}, {}, {}, gunRising, false, true, 2048u }),
		bright(1.81f, { "abstrategy_a2", {}, {}, {}, radarRising, false, true, 2048u }),
		bright(1.54f, { "abstrategy_a3", {}, {}, {}, radarUp, false, true, 2048u }),
		bright(2.29f, { "abstrategy_a7", {}, {}, {}, rampart, false, true, 2048u }),
		bright(2.64f, { "abstrategy_a8", {}, {}, {}, gunUp, false, true, 2048u }),
		bright(1.49f, { "absdilink", {}, {}, {}, particleCannon, false, true, 4096u }),
		bright(1.54f, { "absdilink_a1", {}, {}, {}, cannonCore, false, true, 2048u }),
		bright(1.59f, { "abnukesilo", {}, {}, {}, siloShut, false, true, 2048u }),
		bright(1.57f, { "abnukesilo_a2", {}, {}, {}, siloFiring, false, true, 2048u }),
		bright(1.53f, { "abnukesilo_a3", {}, {}, {}, siloOpen, false, true, 2048u }),
		bright(1.63f, { "absupdrop", {}, {}, {}, dropZone, false, true, 2048u }),
		bright(1.80f, { "abpatriot", {}, {}, {}, patriot, false, true, 2048u }),
		bright(1.52f, { "abpatriotsw", {}, {}, {}, patriotSW, false, true, 2048u }),
		bright(1.35f, { "ablasertrt", {}, {}, {}, laserTurret, false, true, 2048u }),
		bright(2.17f, { "abfirebase", {}, {}, {}, fireBase, false, true, 2048u }),
		{ "ocflagusa", {}, {}, {}, takenFlag, false, true, 512u },
		bright(1.90f, { "absecwallx", {}, {}, {}, wallPost, false, true, 1024u }),
		bright(1.37f, { "absecwally", {}, {}, {}, wallBeams, false, true, 1024u }),
		bright(1.27f, { "pmchkpnt02", {}, {}, {}, barrier, false, true, 1024u }),
		bright(1.69f, { "psaircarrier", {}, {}, {}, carrier, false, true, 4096u }),
		bright(1.37f, { "psaircarrier_a1", {}, {}, {}, deflectorOne, false, true, 1024u }),
		bright(1.30f, { "psaircarrier_a2", {}, {}, {}, sternLift, false, true, 2048u }),
		bright(1.38f, { "psaircarrier_a3", {}, {}, {}, deflectorTwo, false, true, 1024u }),
		bright(1.71f, { "avbattlesh", {}, { "avbattlesh_d" }, { "avbattlesh_d1" }, battleshipAft, true, true, 4096u }),
		bright(1.71f, { "avbattship", {}, { "avbattship_d" }, { "avbattship_d1" }, battleshipFore, true, true, 4096u }),
		bright(1.41f, { "avamphib", {}, {}, {}, hovercraft, true, true, 4096u }),
		bright(1.17f, { "avamphib_a", {}, {}, {}, hoverRamp, true, true, 1024u }),
		bright(1.17f, { "avamphib_a1", {}, {}, {}, hoverRampClosing, true, true, 1024u }),
	};
	return s_all;
}

}
}
}
