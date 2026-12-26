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

// FILE: FamModelsUSA.cpp ////////////////////////////////////////////////////////
// Fire & Manoeuvre: the USA's vehicles. Their style: pale stone-grey armour in riveted plates with
// bright edges, bare or bronze machinery, and the team's colour in whole blocks of its own: muzzles,
// roof bands, bumpers, sills. A white star on a black shield. Drawn in the game's units round the
// joints of the models they stand in for; the Crusader in metres, and stretched to its place.
/////////////////////////////////////////////////////////////////////////////////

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


// ---- the Paladin: larger and lower than the Crusader, skirts over its tracks, a wedge of a turret

void paladin(Builder &b)
{
	const bool wreck = b.wear == Burnt;
	b.plates = 0.95f;
	b.on("HULL", "CHASSIS");
	b.use(kPlain);
	b.slab({ { -14.2f, 1.5f }, { 10.2f, 1.5f }, { 13.0f, 3.4f }, { 13.0f, 4.7f }, { -15.4f, 4.7f } }, -5.7f, 5.7f, 0.2f);
	// The deck, its bow sloping between the two horns.
	b.slab({ { -15.4f, 4.6f }, { 13.2f, 4.6f }, { 13.0f, 5.2f }, { 7.6f, 7.2f }, { -15.6f, 7.2f }, { -16.5f, 5.6f } }, -6.9f, 6.9f, 0.18f);
	b.slab({ { 7.7f, 7.05f }, { 11.4f, 5.68f }, { 11.5f, 5.98f }, { 7.8f, 7.4f } }, -4.9f, -1.9f, 0.12f);
	b.slab({ { 7.7f, 7.05f }, { 11.4f, 5.68f }, { 11.5f, 5.98f }, { 7.8f, 7.4f } }, 1.9f, 4.9f, 0.12f);
	b.plate({ { 7.2f, -1.6f }, { 10.4f, -1.2f }, { 10.4f, 1.2f }, { 7.2f, 1.6f } }, 6.0f, 7.45f, 0.16f, 0.2f); // driver
	b.use(kGlass);
	for (int i = -1; i <= 1; ++i)
		b.box(9.5f, 10.0f, 0.75f * static_cast<float>(i) - 0.28f, 0.75f * static_cast<float>(i) + 0.28f, 7.0f, 7.55f, 0.04f);
	b.use(kPlain, true);
	// Horns: the track guards run forward past the bow.
	b.slab({ { -16.3f, 5.6f }, { -15.2f, 4.2f }, { 13.4f, 4.2f }, { 15.3f, 5.4f }, { 15.3f, 6.5f }, { 12.6f, 7.4f }, { -15.6f, 7.4f } }, 6.7f, 9.3f, 0.16f);
	// Skirts in plates, leaning out to the foot.
	const float skirt[7] = { -15.2f, -10.6f, -5.6f, -0.6f, 4.4f, 9.2f, 13.6f };
	for (int i = 0; i < 6; ++i)
	{
		const float z0 = i == 0 ? 3.5f : 2.55f;
		b.beam({ { 9.55f, z0 }, { 10.0f, z0 }, { 10.42f, 4.4f }, { 9.65f, 7.15f }, { 9.2f, 7.15f }, { 9.75f, 4.4f } }, skirt[i] + 0.06f, skirt[i + 1] - 0.06f, 0.1f);
	}
	b.use(kSteel, true);
	b.plaque({ 13.05f, 3.4f, 4.0f }, kOnFront, kUp, 0.7f, 0.9f, 0.7f, 0.1f);
	b.rod({ -12.0f, 6.6f, 7.55f }, { -5.0f, 6.8f, 7.55f }, 0.11f);
	b.use(kPlain, true);
	b.box(8.0f, 12.0f, 7.2f, 8.9f, 7.3f, 8.0f, 0.14f);
	b.louvre({ -12.6f, 8.0f, 7.4f }, kOnTop, kLeft, 4.4f, 1.6f, 5, 0.18f);
	b.box(-9.4f, -5.4f, 7.2f, 8.9f, 7.3f, 8.05f, 0.14f);
	lamps(b, 15.2f, 8.0f, 5.95f, 1.0f, 0.55f);
	b.use(kPlain);
	b.louvre({ -16.05f, 0.0f, 6.4f }, kOnBack, { 0.5f, 0.0f, 1.0f }, 8.0f, 1.1f, 4, 0.18f);
	b.use(kRed, true);
	b.plaque({ -16.05f, 6.0f, 6.4f }, kOnBack, { 0.5f, 0.0f, 1.0f }, 0.9f, 0.5f, 0.12f);
	b.use(kTeam, true); // along the skirts
	b.beam({ { 10.36f, 4.3f }, { 10.48f, 4.3f }, { 10.12f, 5.72f }, { 9.95f, 5.72f } }, -13.8f, 1.6f, 0.03f);
	b.use(kPlain, true);
	for (int i = 0; i < 6; ++i)
		b.roadWheel(-10.0f + 3.9f * static_cast<float>(i), 9.0f, 1.62f, 1.42f, 1.7f);
	b.roadWheel(12.4f, 9.0f, 2.5f, 1.1f, 1.7f);
	b.roadWheel(-13.4f, 9.0f, 2.5f, 1.1f, 1.7f, true);
	Line way;
	Builder::arc(way, 9.5f, 1.62f, 1.62f, 270.0f, 295.0f, 2);
	Builder::arc(way, 12.4f, 2.5f, 1.32f, 305.0f, 450.0f, 7);
	way.push_back({ 4.0f, 3.72f });
	way.push_back({ -5.0f, 3.72f });
	Builder::arc(way, -13.4f, 2.5f, 1.32f, 90.0f, 235.0f, 7);
	Builder::arc(way, -10.0f, 1.62f, 1.62f, 245.0f, 270.0f, 2);
	b.tracks(way, 6.0f, 8.95f, 0.28f);

	// The turret: a flat wedge, cheeks slanting back from the gun, a long bustle.
	b.hidden = wreck;
	b.on("TURRET", "TURRET01");
	b.use(kPlain);
	auto level = [](float z, float in, float cut) {
		const P2 half[6] = { { 7.6f, 1.9f }, { 2.6f, 6.6f }, { -2.4f, 7.7f }, { -9.6f, 7.7f }, { -14.0f, 6.2f }, { -15.6f, 3.6f } };
		Ring r;
		for (int k = 0; k < 12; ++k)
		{
			const P2 p = half[k < 6 ? 5 - k : k - 6];
			r.push_back({ p.x > 0.0f ? p.x * (1.0f - cut) : p.x * (1.0f - cut * 0.42f), (k < 6 ? -1.0f : 1.0f) * p.y * (1.0f - in), z });
		}
		return r;
	};
	b.loft({ level(7.5f, 0.10f, 0.06f), level(8.3f, 0.0f, 0.0f), level(8.55f, 0.0f, 0.0f), level(11.9f, 0.27f, 0.42f), level(12.25f, 0.33f, 0.5f) });
	// Roof: a raised spine with covers, the commander's hatch, sights.
	b.plate({ { -12.4f, -2.6f }, { 1.6f, -1.8f }, { 1.6f, 1.8f }, { -12.4f, 2.6f } }, 12.1f, 12.85f, 0.16f, 0.2f);
	hatch(b, -3.4f, -3.2f, 12.2f, 1.45f);
	b.box(1.6f, 3.6f, -3.2f, -1.5f, 11.3f, 12.9f, 0.16f);
	b.turned({ 0.6f, 2.7f, 12.0f }, { 0.6f, 2.7f, 13.6f }, { { 0.0f, 0.8f }, { 0.3f, 0.7f }, { 0.35f, 0.55f }, { 0.42f, 0.7f }, { 0.92f, 0.7f }, { 1.0f, 0.5f } }, 14);
	b.use(kGlass);
	b.plaque({ 3.6f, -2.35f, 12.25f }, kOnFront, kUp, 1.2f, 0.8f, 0.07f);
	b.plaque({ 1.25f, 2.7f, 13.2f }, kOnFront, kUp, 0.7f, 0.45f, 0.1f);
	b.use(kPlain, true);
	b.louvre({ -11.2f, 3.9f, 12.12f }, kOnTop, { 0.0f, 1.0f, -0.05f }, 2.6f, 1.6f, 4, 0.2f);
	b.louvre({ -14.55f, 2.3f, 9.9f }, { -0.38f, -0.9f, 0.0f }, { 0.45f, -0.15f, 1.0f }, 2.6f, 2.0f, 5, 0.22f);
	b.use(kGunmetal, true);
	for (int i = 0; i < 4; ++i)
		b.rod({ -9.0f - 0.75f * static_cast<float>(i), 6.0f, 10.4f }, { -8.6f - 0.75f * static_cast<float>(i), 6.9f, 11.3f }, 0.27f, 8);
	b.use(kSteel, true);
	b.rod({ -13.6f, 5.2f, 11.6f }, { -9.0f, 5.9f, 12.35f }, 0.09f, 5);
	b.use(kGunmetal);
	aerial(b, { -13.2f, -4.6f, 11.8f }, { -14.2f, -4.9f, 16.6f });
	// A broad band of the team's right over it.
	b.use(kTeam);
	auto band = [](float x, float out) {
		return Ring{ { x, -7.72f - out, 8.3f }, { x, 7.72f + out, 8.3f }, { x, 7.72f + out, 8.6f }, { x, 5.63f + out, 11.95f }, { x, 5.15f + out, 12.28f + out }, { x, -5.15f - out, 12.28f + out }, { x, -5.63f - out, 11.95f }, { x, -7.72f - out, 8.6f } };
	};
	b.loft({ band(-7.4f, 0.0f), band(-7.3f, 0.1f), band(-4.1f, 0.1f), band(-4.0f, 0.0f) });
	b.use(kPlain, true);
	b.badge({ -0.7f, 6.72f, 9.95f }, { -1.0f, 0.12f, 0.0f }, { 0.0f, -0.6f, 1.0f }, 1.35f);
	b.use(kBronze); // the gun's mount
	b.slab({ { 3.2f, 7.9f }, { 7.0f, 8.1f }, { 8.3f, 9.0f }, { 8.3f, 10.7f }, { 6.8f, 11.4f }, { 3.2f, 11.7f } }, -1.75f, 1.75f, 0.25f);

	const V3 a = { 7.4f, 0.05f, 9.9f }, m = { 31.8f, 0.05f, 10.8f };
	b.on("BARREL", "BARREL01");
	b.use(kBronze);
	b.turned(a, m, { { 0.0f, 1.35f }, { 0.02f, 1.5f }, { 0.07f, 1.5f }, { 0.075f, 1.32f }, { 0.12f, 1.32f }, { 0.125f, 1.55f }, { 0.24f, 1.45f }, { 0.25f, 1.05f } }, 20, false);
	b.use(kPale);
	b.turned(a, m, { { 0.245f, 0.95f }, { 0.44f, 0.88f }, { 0.445f, 1.0f }, { 0.475f, 1.0f }, { 0.48f, 0.84f }, { 0.72f, 0.78f } }, 20, false);
	b.on("MUZZLE", "HOUSECOLOR02|BARREL01");
	b.use(kTeam);
	b.turned(a, m, { { 0.70f, 0.8f }, { 0.71f, 1.3f }, { 0.80f, 1.36f }, { 0.81f, 1.05f }, { 0.835f, 1.05f }, { 0.84f, 1.3f }, { 0.89f, 1.24f }, { 0.90f, 1.0f }, { 0.92f, 1.0f }, { 0.925f, 1.2f }, { 1.0f, 0.95f }, { 1.0f, 0.62f } }, 20, false);
	b.use(kBore);
	b.turned(a, m, { { 1.0f, 0.62f }, { 0.985f, 0.58f }, { 0.985f, 0.0f } }, 20, false);

	// The little dome that shoots missiles down.
	b.on("LASER", "LASER", "LASER");
	b.use(kPlain);
	b.turned({ -10.25f, 0.05f, 12.1f }, { -10.25f, 0.05f, 16.7f }, { { 0.0f, 1.9f }, { 0.16f, 1.75f }, { 0.2f, 1.45f }, { 0.36f, 1.35f }, { 0.38f, 1.65f }, { 0.46f, 1.7f }, { 0.47f, 1.3f }, { 0.72f, 1.3f }, { 0.73f, 1.7f }, { 0.8f, 1.65f }, { 0.94f, 1.0f }, { 1.0f, 0.5f } }, 16);
	b.use(kLens);
	for (int i = 0; i < 8; ++i)
	{
		const float q = 0.785398f * static_cast<float>(i) + 0.39f;
		b.plaque({ -10.25f + 1.28f * std::cos(q), 0.05f + 1.28f * std::sin(q), 14.85f }, { -std::sin(q), std::cos(q), 0.0f }, kUp, 0.72f, 0.95f, 0.08f, 0.02f);
	}
	b.hidden = false;
}

// ---- the Humvee, and what is built on it --------------------------------------------------------

enum Body { FastBack, Ambulance, FlatBed };

void humvee(Builder &b, Body body)
{
	b.plates = 1.7f;
	if (b.wear == Burnt)
		b.fit = [](V3 p) { return V3{ p.x, p.y, p.z - 2.45f + 0.05f * p.y }; }; // down on its belly
	const float rear = body == FlatBed ? -12.8f : -10.9f, axle = body == FlatBed ? -9.07f : -7.1f;
	const float belt = 7.3f, roof = 11.7f, lean = 0.19f;
	auto side = [&](float x, float z) { return V3{ x, 6.62f - lean * (z - belt), z }; };
	const V3 upSide = { 0.0f, -lean, 1.0f };
	b.on("HULL", "CHASSIS|CHASSIS01");
	b.use(kDark);
	b.box(rear + 0.8f, 12.4f, -3.9f, 3.9f, 3.0f, 6.3f, 0.2f); // frame
	b.use(kGunmetal, true);
	b.rod({ 10.4f, 0.0f, 3.0f }, { 10.4f, 4.6f, 3.0f }, 0.4f);
	b.rod({ axle, 0.0f, 3.0f }, { axle, 4.6f, 3.0f }, 0.4f);
	b.use(kPlain);
	// Hood, falling to the front, and the face with its grille.
	b.slab({ { 6.6f, 6.0f }, { 13.1f, 5.0f }, { 13.3f, 7.05f }, { 12.6f, 7.55f }, { 6.6f, 8.75f } }, -4.35f, 4.35f, 0.2f);
	b.slab({ { 7.9f, 8.2f }, { 11.6f, 7.6f }, { 11.6f, 7.85f }, { 7.9f, 8.75f } }, -2.2f, 2.2f, 0.12f);
	b.louvre({ 9.75f, 0.0f, 8.33f }, kLeft * -1.0f, { 1.0f, 0.0f, -0.235f }, 3.4f, 2.6f, 6, 0.2f);
	b.use(kGrille);
	for (int i = -3; i <= 3; ++i)
		b.plaque({ 13.2f, 0.72f * static_cast<float>(i), 6.2f }, kOnFront, { 0.1f, 0.0f, 1.0f }, 0.38f, 1.35f, 0.09f);
	b.use(kPlain, true);
	// Fenders over the front wheels.
	b.slab({ { 7.0f, 6.15f }, { 13.1f, 6.15f }, { 13.2f, 6.9f }, { 12.2f, 7.45f }, { 7.0f, 8.3f } }, 4.3f, 6.75f, 0.16f);
	b.slab({ { 5.6f, 4.4f }, { 6.6f, 4.4f }, { 7.7f, 6.2f }, { 5.6f, 7.4f } }, 4.3f, 6.7f, 0.1f);
	lamps(b, 13.15f, 5.4f, 6.62f, 0.95f, 0.72f);
	b.use({ 0.85f, 0.45f, 0.08f, 0.2f }, true);
	b.plaque({ 13.1f, 6.35f, 6.62f }, kOnFront, kUp, 0.4f, 0.4f, 0.12f);
	b.use(kPale); // where it breathes in
	b.turned({ 7.6f, -5.7f, 8.0f }, { 7.6f, -5.7f, 12.0f }, { { 0.0f, 0.55f }, { 0.55f, 0.55f }, { 0.56f, 0.8f }, { 0.94f, 0.8f }, { 1.0f, 0.55f } }, 12);
	// Sides below the belt, between the wheels and over the rear ones.
	b.use(kPlain, true);
	b.slab({ { axle + 3.9f, 3.9f }, { 5.7f, 3.9f }, { 5.7f, belt }, { axle + 3.9f, belt } }, 4.2f, 6.62f, 0.12f);
	b.slab({ { axle + 2.9f, 6.2f }, { axle + 4.0f, 4.3f }, { axle + 4.0f, belt }, { axle + 2.9f, belt } }, 4.2f, 6.6f);
	b.slab({ { rear, 6.1f }, { axle + 3.0f, 6.1f }, { axle + 3.0f, belt }, { rear, belt } }, 4.2f, 6.62f, 0.12f);
	b.slab({ { rear, 4.6f }, { rear + 0.9f, 4.6f }, { rear + 1.3f, 6.2f }, { rear, 6.2f } }, 4.2f, 6.6f);
	b.use(kSteel, true);
	b.rod({ 7.2f, 6.3f, 9.4f }, { 6.8f, 8.0f, 9.7f }, 0.1f, 5);
	b.use(kGunmetal, true);
	b.box(6.55f, 6.95f, 7.4f, 8.5f, 8.9f, 10.3f, 0.1f); // mirrors
	// The team's: bumper, sills, the hood's hind edge.
	b.use(kTeam);
	b.slab({ { 13.2f, 3.5f }, { 14.35f, 3.7f }, { 14.4f, 4.75f }, { 13.2f, 5.0f } }, -4.6f, 4.6f, 0.14f);
	b.slab({ { 6.75f, 8.7f }, { 7.75f, 8.5f }, { 7.8f, 8.66f }, { 6.8f, 8.9f } }, -4.3f, 4.3f, 0.04f);
	b.use(kTeam, true);
	b.box(axle + 4.3f, 5.4f, 6.3f, 7.15f, 3.4f, 4.3f, 0.12f);
	b.use(kGunmetal, true);
	b.plaque({ 14.36f, 2.9f, 4.2f }, kOnFront, kUp, 0.6f, 0.75f, 0.35f, 0.06f);

	// The cab.
	const float back = body == FlatBed ? 0.6f : body == FastBack ? -4.4f : -4.6f;
	b.use(kPlain, true);
	Line cab = { { back, belt }, { 7.0f, belt }, { 7.0f, 7.9f }, { 5.3f, roof }, { back, roof } };
	if (body == FastBack)
		cab = { { -10.9f, belt }, { 7.0f, belt }, { 7.0f, 7.9f }, { 5.3f, roof }, { -4.3f, roof }, { -10.9f, 8.7f } };
	b.leaning(cab, 0.0f, 6.62f, belt, lean, 0.16f);
	auto door = [&](float x0, float x1, float slope) {
		const float mid = (x0 + x1) * 0.5f, w = x1 - x0;
		b.use(kPlain, true);
		b.plaque({ mid, 6.6f, 5.75f }, kOnLeft, kUp, w - 0.15f, 2.9f, 0.14f, 0.06f);
		b.use(kPale, true); // braced with a cross
		b.plaque({ mid, 6.7f, 5.75f }, { -w, 0.0f, 2.4f }, { 2.4f, 0.0f, w }, w * 0.98f, 0.34f, 0.12f, 0.03f);
		b.plaque({ mid, 6.7f, 5.75f }, { -w, 0.0f, -2.4f }, { -2.4f, 0.0f, w }, w * 0.98f, 0.34f, 0.12f, 0.03f);
		b.use(kPlain, true);
		b.plaque(side(mid, 9.4f), kOnLeft, upSide, { { -w * 0.5f + slope, -1.75f }, { w * 0.46f, -1.75f }, { w * 0.46f, 1.75f }, { -w * 0.5f + slope * 2.3f, 1.75f } }, 0.12f, 0.05f);
		b.use(kGlass, true);
		b.plaque(side(mid, 9.4f) + V3{ 0.0f, 0.1f, 0.0f }, kOnLeft, upSide, { { -w * 0.5f + slope * 1.3f + 0.35f, -1.35f }, { w * 0.46f - 0.38f, -1.35f }, { w * 0.46f - 0.38f, 1.35f }, { -w * 0.5f + slope * 2.1f + 0.35f, 1.35f } }, 0.06f);
		b.use(kGunmetal, true);
		b.plaque({ x0 + 0.7f, 6.75f, 6.85f }, kOnLeft, kUp, 0.7f, 0.22f, 0.16f);
	};
	door(1.1f, 6.0f, 0.55f);
	if (body != FlatBed)
		door(-3.9f, 0.9f, 0.0f);
	b.use(kPlain); // the windscreen in two
	b.plaque({ 6.2f, 0.0f, 9.7f }, kOnFront, { -1.7f, 0.0f, 3.8f }, 10.9f, 3.5f, 0.12f, 0.05f);
	b.use(kGlass, true);
	b.plaque({ 6.28f, 2.6f, 9.75f }, kOnFront, { -1.7f, 0.0f, 3.8f }, 4.5f, 2.6f, 0.08f);
	b.use(kGunmetal, true);
	b.plaque({ 6.6f, 2.6f, 9.1f }, { 0.0f, 1.0f, 0.35f }, { -1.7f, 0.0f, 3.8f }, 3.0f, 0.1f, 0.1f);
	b.use(kPlain); // a rib over the roof's front
	b.box(4.3f, 4.8f, -5.4f, 5.4f, roof - 0.05f, roof + 0.2f, 0.06f);
	b.use(kRed, true);
	b.plaque({ rear, 5.7f, 5.4f }, kOnBack, kUp, 0.7f, 0.7f, 0.12f, 0.03f);
	b.use(kGunmetal);
	b.box(rear - 0.35f, rear + 0.1f, -4.6f, 4.6f, 4.1f, 5.0f, 0.08f);
	b.smokes({ rear + 0.6f, -5.0f, 4.2f }, 2.2f);

	if (body == FastBack)
	{
		b.use(kPlain);
		b.slab({ { -10.95f, 4.9f }, { -10.8f, 4.9f }, { -10.8f, 8.6f }, { -10.95f, 8.6f } }, -4.2f, 4.2f);
		b.use(kPlain, true);
		b.box(-3.6f, -3.1f, 1.0f, 5.1f, roof - 0.05f, roof + 0.18f, 0.06f);
		b.box(-3.9f, 3.9f, 4.4f, 4.8f, roof - 0.05f, roof + 0.22f, 0.06f);
		// The sloping back: a window, vents, the team's stripe down each side.
		const V3 down = { 6.6f, 0.0f, 3.0f };
		b.use(kGlass);
		b.plaque({ -6.6f, 0.0f, 10.65f }, kOnBack, down, 4.6f, 1.9f, 0.1f);
		b.use(kPlain);
		b.louvre({ -9.3f, 0.0f, 9.42f }, kOnBack, down, 4.4f, 1.7f, 4, 0.2f);
		b.use(kTeam, true);
		b.plaque({ -7.6f, 4.35f, 10.2f }, kOnBack, down, 1.7f, 6.9f, 0.11f, 0.03f);
		b.plaque({ -10.92f, 4.6f, 7.2f }, kOnBack, kUp, 1.7f, 2.4f, 0.11f, 0.03f);
	}
	else if (body == Ambulance)
	{
		// A house of cloth over a frame behind the cab, marked as the hospital is: white on green, to be told from the other Humvees from above.
		b.use(kCanvas, true);
		b.leaning({ { -11.0f, belt }, { -4.5f, belt }, { -4.5f, 12.0f }, { -10.7f, 12.0f }, { -11.0f, 11.4f } }, 0.0f, 6.66f, belt, 0.12f, 0.35f);
		b.leaning({ { -4.6f, 11.6f }, { 4.4f, 11.6f }, { 4.2f, 12.0f }, { -4.6f, 12.05f } }, 0.0f, 5.95f, 11.6f, 0.4f, 0.2f);
		b.use(kPlain, true);
		b.box(-11.1f, -10.75f, 3.3f, 6.3f, 5.0f, 11.3f, 0.08f);
		auto cross = [&](V3 at, V3 right, V3 up, float r) {
			b.tint = { 0.03f, 0.26f, 0.12f, 0.5f };
			b.plaque(at, right, up, r * 2.0f, r * 2.0f, 0.12f, 0.03f);
			b.tint = kWhite;
			const V3 out = unit(GeneralsX::Graphics::FamModel::cross(right, up)) * 0.1f;
			b.plaque(at + out, right, up, r * 1.5f, r * 0.5f, 0.08f);
			b.plaque(at + out, right, up, r * 0.5f, r * 1.5f, 0.08f);
		};
		b.use(kWhite);
		cross({ -7.4f, 0.0f, 12.02f }, kOnTop, kLeft, 2.9f);
		b.use(kWhite, true);
		cross({ -7.8f, 6.38f, 9.6f }, kOnLeft, { 0.0f, -0.12f, 1.0f }, 1.75f);
		b.use(kTeam); // what it carries behind
		b.box(-12.7f, -11.1f, -6.2f, -3.6f, 5.6f, 8.8f, 0.16f);
		b.use(kSteel);
		b.box(-12.75f, -11.05f, -6.25f, -3.55f, 7.0f, 7.25f, 0.04f);
		hatch(b, 2.6f, 0.0f, 11.9f, 1.3f);
		b.on("DOOR", "BACKDOOR01");
		b.use(kPlain);
		b.box(-11.35f, -11.0f, -3.15f, 3.15f, 5.2f, 10.7f, 0.08f);
		b.use(kGlass, true);
		b.plaque({ -11.35f, 1.5f, 9.3f }, kOnBack, kUp, 1.9f, 1.5f, 0.08f);
		b.use(kSteel);
		b.plaque({ -11.35f, 0.0f, 7.4f }, kOnBack, kUp, 0.25f, 3.0f, 0.2f, 0.04f);
		b.on("GUN", "TURRETEL|TURRET");
		b.use(kGunmetal);
		b.rod({ 2.6f, 0.0f, 12.0f }, { 2.6f, 0.0f, 12.6f }, 0.2f);
		b.box(1.6f, 3.6f, -0.28f, 0.28f, 12.3f, 12.85f, 0.06f);
		b.rod({ 3.5f, 0.0f, 12.6f }, { 6.8f, 0.0f, 12.6f }, 0.12f);
	}
	else
	{
		// A black bed with the ring the launcher turns on.
		b.use(kPlain, true);
		b.box(rear, 0.7f, 5.5f, 6.65f, belt - 0.1f, 8.6f, 0.14f);
		b.use(kPlain);
		b.box(rear, rear + 0.5f, -5.6f, 5.6f, 5.0f, 8.6f, 0.12f);
		b.use(kGrille);
		b.box(rear + 0.4f, 0.8f, -5.5f, 5.5f, belt - 0.2f, 8.2f);
		b.use(kGunmetal);
		b.turned({ -6.5f, 0.0f, 8.1f }, { -6.5f, 0.0f, 8.6f }, { { 0.0f, 4.3f }, { 0.7f, 4.2f }, { 1.0f, 3.9f } }, 28);
		b.use(kTeam, true);
		b.plaque({ rear, 4.6f, 7.0f }, kOnBack, kUp, 1.9f, 2.6f, 0.11f, 0.03f);
		b.use(kPlain);
		hatch(b, 2.6f, -2.6f, roof, 1.3f);
		// The lamp that marks targets, on the cab.
		b.use(kTeam);
		b.turned({ 4.2f, 0.1f, 11.6f }, { 4.2f, 0.1f, 12.4f }, { { 0.0f, 1.0f }, { 1.0f, 0.7f } }, 12);
		b.box(2.6f, 5.0f, -0.7f, 0.9f, 12.2f, 13.6f, 0.2f);
		b.on("SPOT", "BARREL02");
		b.use(kPale);
		b.rod({ 4.8f, 0.1f, 12.4f }, { 7.6f, 0.1f, 12.3f }, 0.36f, 12);
		b.on("SPOTTIP", "HOUSECOLOR02|BARREL02");
		b.use(kTeam);
		b.turned({ 7.5f, 0.1f, 12.3f }, { 9.8f, 0.1f, 12.2f }, { { 0.0f, 0.4f }, { 0.05f, 0.6f }, { 1.0f, 0.42f } }, 12);
		b.use(kLens);
		b.turned({ 9.8f, 0.1f, 12.2f }, { 9.86f, 0.1f, 12.2f }, { { 0.0f, 0.36f }, { 1.0f, 0.3f } }, 12);
	}
	tyres(b, 10.4f, axle, 5.7f, 2.9f, 2.8f, 2.4f, 14, kHub);
}

void humveeGun(Builder &b)
{
	humvee(b, FastBack);
	b.hidden = b.wear == Burnt;
	// The gunner's ring.
	b.on("TURRET", "TURRET", "TURRET");
	b.variant = 1;
	b.use(kPale);
	b.turned({ -1.2f, 0.0f, 11.6f }, { -1.2f, 0.0f, 13.9f }, { { 0.0f, 2.9f }, { 0.12f, 2.9f }, { 0.16f, 2.6f }, { 0.8f, 2.55f }, { 1.0f, 2.2f } }, 24);
	b.use(kBlack);
	b.turned({ -1.2f, 0.0f, 13.88f }, { -1.2f, 0.0f, 13.96f }, { { 0.0f, 1.75f }, { 1.0f, 1.7f } }, 24);
	b.use(kPale);
	b.turned({ -1.2f, 0.0f, 13.9f }, { -1.2f, 0.0f, 14.03f }, { { 0.0f, 1.3f }, { 1.0f, 1.25f } }, 24);
	b.use(kBlack);
	b.star(-1.2f, 0.0f, 14.08f, 1.1f);
	b.use(kGunmetal);
	b.box(0.6f, 2.6f, -0.5f, 0.5f, 12.4f, 13.4f, 0.1f);
	b.box(0.9f, 2.0f, 0.5f, 1.4f, 12.3f, 13.2f, 0.08f);
	b.turned({ 2.5f, 0.0f, 12.95f }, { 6.8f, 0.0f, 12.95f }, { { 0.0f, 0.3f }, { 0.5f, 0.3f }, { 0.52f, 0.2f }, { 1.0f, 0.18f } }, 10);
	b.on("MUZZLE", "HOUSECOLOR02|TURRET", "HOUSECOLOR02");
	b.use(kTeam);
	b.turned({ 6.6f, 0.0f, 12.95f }, { 8.8f, 0.0f, 12.95f }, { { 0.0f, 0.24f }, { 0.04f, 0.42f }, { 0.94f, 0.36f }, { 1.0f, 0.2f }, { 0.9f, 0.16f }, { 0.9f, 0.0f } }, 12, false);
	// The other one, once it has missiles.
	b.on("TURRET2", "TURRETUP01", "TURRETUP01");
	b.variant = 2;
	b.use(kPale);
	b.turned({ -1.2f, 0.0f, 11.6f }, { -1.2f, 0.0f, 13.5f }, { { 0.0f, 2.9f }, { 0.12f, 2.9f }, { 0.16f, 2.6f }, { 0.8f, 2.55f }, { 1.0f, 2.2f } }, 24);
	b.use(kGunmetal);
	b.box(0.6f, 2.6f, -0.5f, 0.5f, 12.4f, 13.4f, 0.1f);
	b.turned({ 2.5f, 0.0f, 12.95f }, { 8.6f, 0.0f, 12.95f }, { { 0.0f, 0.3f }, { 0.4f, 0.3f }, { 0.42f, 0.2f }, { 1.0f, 0.18f } }, 10);
	b.use(kPlain);
	b.box(-4.2f, 3.2f, -4.1f, -1.0f, 13.7f, 17.0f, 0.22f);
	b.box(-1.8f, -0.6f, -2.8f, -1.4f, 13.2f, 13.9f);
	b.box(-2.0f, 1.8f, 0.8f, 2.6f, 13.3f, 15.0f, 0.18f);
	b.use(kGlass);
	b.plaque({ 1.8f, 1.7f, 14.2f }, kOnFront, kUp, 1.2f, 0.9f, 0.07f);
	b.on("TUBES", "HOUSECOLOR03|TURRETUP01", "HOUSECOLOR03");
	b.use(kTeam);
	for (int i = 0; i < 4; ++i)
		b.turned({ 3.0f, -3.3f + 1.5f * static_cast<float>(i & 1), 14.6f + 1.5f * static_cast<float>(i >> 1) }, { 3.7f, -3.3f + 1.5f * static_cast<float>(i & 1), 14.6f + 1.5f * static_cast<float>(i >> 1) }, { { 0.0f, 0.68f }, { 0.8f, 0.68f }, { 1.0f, 0.58f }, { 1.0f, 0.46f }, { 0.4f, 0.44f }, { 0.4f, 0.0f } }, 14, false);
	b.variant = 0;
	b.hidden = false;
}
void humveeAmbulance(Builder &b) { humvee(b, Ambulance); }
void avenger(Builder &b) { humvee(b, FlatBed); }

// What turns on the Avenger's bed: the gunner's pod between two pairs of laser tubes.
void avengerTurret(Builder &b)
{
	b.on("POD", "TURRET01");
	b.use(kPale);
	auto ring = [](float z, float x0, float x1, float w, float nose) {
		return Ring{ { x0, -w, z }, { x1 - nose, -w, z }, { x1, -w * 0.45f, z }, { x1, w * 0.45f, z }, { x1 - nose, w, z }, { x0, w, z } };
	};
	b.loft({ ring(0.0f, -3.4f, 3.2f, 2.5f, 1.6f), ring(0.9f, -3.9f, 3.9f, 2.75f, 1.7f), ring(3.6f, -3.9f, 3.9f, 2.75f, 1.7f), ring(5.7f, -3.4f, 1.4f, 2.2f, 1.0f), ring(6.0f, -3.1f, 1.0f, 1.9f, 0.9f) });
	b.use(kPlain);
	b.louvre({ -1.0f, 0.0f, 6.0f }, kOnTop, kLeft, 3.2f, 2.4f, 5, 0.18f);
	b.use(kGrille);
	for (int i = -1; i <= 2; ++i)
		b.plaque({ 3.92f, 0.62f * (static_cast<float>(i) - 0.5f), 2.5f }, kOnFront, kUp, 0.3f, 1.2f, 0.08f);
	b.use(kGlass);
	b.plaque({ 2.66f, 0.0f, 4.65f }, kOnFront, { -2.5f, 0.0f, 2.1f }, { { -1.0f, -1.0f }, { 1.0f, -1.0f }, { 1.5f, 1.0f }, { -1.5f, 1.0f } }, 0.12f, 0.03f);
	b.use(kGlass, true);
	b.plaque({ 0.4f, 2.5f, 4.6f }, kOnLeft, { 0.0f, -0.55f, 2.1f }, 2.2f, 1.3f, 0.1f, 0.02f);
	b.use(kSteel, true); // rails behind
	for (float z : { 1.0f, 3.8f })
		b.rod({ -3.9f, 1.9f, z }, { -5.3f, 1.9f, z }, 0.14f, 5);
	b.rod({ -5.3f, 1.9f, 0.8f }, { -5.3f, 1.9f, 4.0f }, 0.14f, 5);
	b.rod({ -5.3f, 0.0f, 3.8f }, { -5.3f, 1.9f, 3.8f }, 0.14f, 5);
	b.on("ARMS", "HOUSECOLOR04|HOUSECOLOR02_TU|TURRETEL01");
	b.use(kTeam, true);
	b.turned({ -0.6f, 2.6f, 4.05f }, { -0.6f, 5.7f, 4.05f }, { { 0.0f, 1.2f }, { 0.2f, 1.7f }, { 0.75f, 1.7f }, { 0.85f, 1.3f }, { 1.0f, 1.1f } }, 16);
	b.on("TUBES", "BARREL01|BARREL|TURRETEL01");
	b.use(kPale, true);
	b.turned({ -1.2f, 4.35f, 4.0f }, { 5.0f, 4.35f, 4.0f }, { { 0.0f, 1.0f }, { 0.25f, 1.0f }, { 0.26f, 0.8f }, { 0.52f, 0.8f }, { 0.53f, 0.9f }, { 0.6f, 0.9f }, { 0.61f, 0.7f }, { 1.0f, 0.65f } }, 18);
	b.use(kBronze, true);
	b.turned({ -4.2f, 4.35f, 4.0f }, { -1.0f, 4.35f, 4.0f }, { { 0.0f, 0.85f }, { 0.1f, 1.08f }, { 0.3f, 1.08f }, { 0.32f, 0.95f }, { 0.6f, 0.95f }, { 0.62f, 1.08f }, { 1.0f, 1.08f } }, 18);
	b.on("TIPS", "HOUSECOLOR03|BARREL01|BARREL|TURRETEL01");
	b.use(kTeam, true);
	b.turned({ 4.6f, 4.35f, 4.0f }, { 8.3f, 4.35f, 4.0f }, { { 0.0f, 0.7f }, { 0.02f, 1.02f }, { 0.5f, 0.95f }, { 0.51f, 0.78f }, { 0.58f, 0.78f }, { 0.59f, 0.92f }, { 1.0f, 0.75f }, { 1.0f, 0.55f } }, 18, false);
	b.use(kLens, true);
	b.turned({ 8.15f, 4.35f, 4.0f }, { 8.2f, 4.35f, 4.0f }, { { 0.0f, 0.55f }, { 1.0f, 0.0f } }, 18, false);
}

// ---- the dozer ----------------------------------------------------------------------------------

void dozer(Builder &b)
{
	const bool wreck = b.wear == Burnt;
	if (wreck)
		b.fit = [](V3 p) { return V3{ p.x, p.y, p.z - 1.9f + 0.07f * p.y }; };
	b.on("HULL", "CHASSIS");
	b.use(kDark);
	b.box(-18.6f, 1.6f, -4.0f, 4.0f, 2.4f, 7.8f, 0.3f);
	b.use(kGunmetal, true);
	b.rod({ -1.6f, 0.0f, 3.35f }, { -1.6f, 5.0f, 3.35f }, 0.6f, 8);
	b.rod({ -14.5f, 0.0f, 3.35f }, { -14.5f, 5.0f, 3.35f }, 0.6f, 8);
	// Its body: a square engine house, broad wings over the wheels marked in black and yellow.
	b.use(kPlain);
	b.box(-18.4f, -3.8f, -3.7f, 3.7f, 7.6f, 11.2f, 0.25f);
	b.slab({ { -17.6f, 11.0f }, { -9.8f, 11.0f }, { -9.8f, 11.9f }, { -16.8f, 11.9f } }, -3.1f, 3.1f, 0.2f);
	b.slab({ { 1.4f, 2.6f }, { 5.6f, 3.0f }, { 7.0f, 4.0f }, { 5.4f, 6.6f }, { 1.4f, 7.8f } }, -2.5f, 2.5f, 0.2f);
	b.use(kPlain, true);
	b.box(-10.4f, -5.7f, 3.8f, 8.2f, 2.8f, 8.1f, 0.25f); // tanks between the wheels
	b.box(-18.2f, -4.6f, 3.6f, 8.6f, 7.9f, 8.5f, 0.12f);
	b.louvre({ -11.2f, 3.7f, 9.9f }, kOnLeft, kUp, 12.0f, 1.5f, 1, 0.12f);
	b.use(kPale, true);
	for (int i = 0; i < 9; ++i)
		b.plaque({ -5.6f - 1.4f * static_cast<float>(i), 3.75f, 9.9f }, kOnLeft, kUp, 0.35f, 1.5f, 0.2f, 0.04f);
	b.use(kHazard, true);
	b.plaque({ -8.3f, 6.7f, 8.5f }, kOnTop, kLeft, 6.4f, 3.2f, 0.1f);
	b.plaque({ -14.4f, 7.5f, 8.5f }, kOnTop, kLeft, 5.2f, 1.7f, 0.1f);
	b.use(kPlain, true);
	b.badge({ -8.0f, 8.22f, 5.6f }, kOnLeft, kUp, 1.35f);
	b.use(kPlain);
	b.louvre({ -15.0f, 0.0f, 11.9f }, kOnTop, kLeft, 2.6f, 4.6f, 5, 0.25f);
	b.louvre({ -18.4f, 0.0f, 9.5f }, kOnBack, kUp, 5.6f, 2.2f, 5, 0.22f);
	b.use(kGunmetal);
	b.box(-20.2f, -19.0f, -7.8f, 7.8f, 3.6f, 5.2f, 0.12f); // the step behind
	b.box(-19.2f, -18.2f, -3.0f, 3.0f, 3.4f, 5.4f, 0.1f);
	b.use(kSteel, true);
	for (int i = 0; i < 6; ++i)
		b.plaque({ -19.6f, 0.7f + 1.3f * static_cast<float>(i), 5.2f }, kOnTop, kLeft, 0.9f, 0.7f, 0.1f);
	for (float x : { -11.3f, -13.4f })
	{
		b.use(kSteel);
		const float top = x > -12.0f ? 16.0f : 14.8f;
		b.turned({ x, -1.3f, 11.5f }, { x, -1.3f, top }, { { 0.0f, 0.42f }, { 0.1f, 0.42f }, { 0.12f, 0.32f }, { 1.0f, 0.32f }, { 1.0f, 0.22f }, { 0.94f, 0.2f }, { 0.94f, 0.0f } }, 10, false);
		b.smokes({ x, -1.3f, top }, 1.5f);
	}
	// The cab stands high in front.
	b.use(kPlain);
	b.box(-3.9f, 1.6f, -3.4f, 3.4f, 7.7f, 10.6f, 0.2f);
	b.plate({ { -4.2f, -3.7f }, { 2.0f, -3.7f }, { 2.0f, 3.7f }, { -4.2f, 3.7f } }, 14.9f, 15.7f, 0.25f, 0.1f);
	b.louvre({ -1.1f, 0.0f, 15.7f }, kOnTop, kLeft, 3.0f, 4.8f, 1, 0.1f);
	for (int i = -3; i <= 3; ++i)
		b.box(-2.5f, 0.3f, 0.68f * static_cast<float>(i) - 0.14f, 0.68f * static_cast<float>(i) + 0.14f, 15.6f, 15.95f, 0.05f);
	b.use(kGlass);
	b.box(-3.6f, 1.3f, -3.1f, 3.1f, 10.4f, 15.0f);
	b.use(kPlain, true);
	for (float x : { -3.9f, -1.5f, 1.15f }) // posts
		b.box(x, x + 0.5f, 2.9f, 3.4f, 10.4f, 15.1f, 0.08f);
	b.use(kPlain);
	for (float y : { -1.3f, 0.9f })
		b.box(1.2f, 1.6f, y, y + 0.4f, 10.4f, 15.1f, 0.08f);
	lamps(b, 1.65f, 2.4f, 9.6f, 0.9f, 0.9f);
	b.use({ 0.9f, 0.42f, 0.05f, 0.2f });
	b.turned({ -3.2f, 0.0f, 15.6f }, { -3.2f, 0.0f, 16.7f }, { { 0.0f, 0.5f }, { 0.75f, 0.48f }, { 1.0f, 0.25f } }, 12);
	b.use(kGunmetal, true); // steps to the door
	for (float z : { 4.0f, 5.6f })
		b.box(-5.6f, -4.5f, 4.0f, 7.6f, z, z + 0.25f);

	b.on("TEAM1", "HOUSECOLOR01|CHASSIS");
	b.use(kTeam);
	b.slab({ { -9.4f, 11.0f }, { -4.1f, 11.0f }, { -4.1f, 14.1f }, { -5.6f, 14.1f }, { -9.4f, 11.9f } }, -3.1f, 3.1f, 0.22f);
	b.on("TEAM2", "HOUSECOLOR02|CHASSIS");
	b.use(kTeam, true);
	b.box(-17.1f, -11.5f, 3.7f, 5.4f, 8.45f, 9.7f, 0.18f);

	b.hidden = false;
	b.on("ARMS", "ARMS|CHASSIS");
	b.use(kPlain, true); // two bent arms with their rams
	b.slab({ { 1.8f, 4.6f }, { 3.6f, 4.3f }, { 6.6f, 11.6f }, { 5.0f, 12.9f } }, 2.5f, 3.6f, 0.15f);
	b.slab({ { 5.2f, 11.9f }, { 6.6f, 11.4f }, { 11.4f, 10.6f }, { 11.6f, 11.9f }, { 6.4f, 13.8f }, { 5.0f, 13.0f } }, 2.5f, 3.6f, 0.15f);
	b.use(kHazard, true);
	b.plaque({ 4.15f, 3.62f, 8.4f }, { -3.1f, 0.0f, -7.6f }, { -7.6f, 0.0f, 3.1f }, 7.0f, 1.2f, 0.08f);
	b.use(kSteel, true);
	b.rod({ 3.0f, 1.9f, 6.2f }, { 9.8f, 1.9f, 9.6f }, 0.26f, 10);
	b.use(kGunmetal, true);
	b.rod({ 2.4f, 1.9f, 5.9f }, { 6.4f, 1.9f, 7.9f }, 0.45f, 10);
	b.rod({ 11.3f, 2.2f, 11.2f }, { 11.3f, 3.9f, 11.2f }, 0.55f, 10);
	b.use(kPlain);
	b.rod({ 5.9f, -2.6f, 11.4f }, { 5.9f, 2.6f, 11.4f }, 0.45f, 8);
	b.on("TEAM3", "HOUSECOLOR03|ARMS");
	b.use(kTeam);
	b.slab({ { 4.7f, 12.0f }, { 6.2f, 11.5f }, { 6.9f, 12.6f }, { 5.3f, 13.2f } }, -2.6f, 2.6f, 0.1f);

	b.hidden = wreck;
	b.on("BUCKET", "BUCKET");
	b.use({ 0.54f, 0.51f, 0.45f, 0.5f, 0.15f, Smooth });
	const float w = 6.0f, t = 0.45f;
	// Its back and floor, a plate folded twice, and the two cheeks.
	b.slab({ { 11.7f, 9.0f }, { 12.2f, 9.0f }, { 14.6f, 15.5f }, { 14.0f, 15.8f } }, -w, w, 0.1f);
	b.slab({ { 11.7f, 9.0f }, { 13.2f, 7.0f }, { 13.5f, 7.5f }, { 12.2f, 9.3f } }, -w, w, 0.1f);
	b.slab({ { 13.2f, 7.0f }, { 20.0f, 6.2f }, { 20.0f, 6.6f }, { 13.5f, 7.6f } }, -w, w, 0.08f);
	b.use({ 0.54f, 0.51f, 0.45f, 0.5f, 0.15f, Smooth }, true);
	b.slab({ { 11.9f, 9.0f }, { 13.3f, 7.1f }, { 19.6f, 6.4f }, { 18.6f, 9.4f }, { 14.4f, 15.5f } }, w - t, w + 0.05f, 0.08f);
	b.use(kSteel); // teeth
	for (int i = 0; i < 6; ++i)
	{
		const float y = -5.4f + 2.16f * static_cast<float>(i);
		b.slab({ { 19.4f, 6.0f }, { 20.8f, 6.15f }, { 20.8f, 6.3f }, { 19.4f, 6.8f } }, y - 0.45f, y + 0.45f, 0.06f);
	}
	b.use(kGunmetal, true);
	b.slab({ { 11.0f, 10.4f }, { 12.4f, 9.6f }, { 13.4f, 12.0f }, { 11.4f, 12.0f } }, 1.5f, 2.2f, 0.08f);
	b.hidden = false;
	tyres(b, -1.58f, -14.5f, 7.15f, 3.35f, 3.35f, 5.4f, 13, kHub);
}

// ---- tracked carriers ---------------------------------------------------------------------------

// Wheels and tracks standing bare.
void running(Builder &b, float front, float rear, float r, int wheels, float y, float width, float top, float end)
{
	b.use(kPlain, true);
	const float x0 = rear + end * 1.9f + r * 0.4f, x1 = front - end * 1.9f - r * 0.4f;
	for (int i = 0; i < wheels; ++i)
		b.roadWheel(x0 + (x1 - x0) * static_cast<float>(i) / static_cast<float>(wheels - 1), y, r + 0.3f, r, width * 0.7f);
	const float ez = top - end - 0.3f;
	b.roadWheel(front - end - 0.3f, y, ez, end, width * 0.7f);
	b.roadWheel(rear + end + 0.3f, y, ez, end, width * 0.7f, true);
	Line way;
	Builder::arc(way, x1, r + 0.3f, r + 0.28f, 270.0f, 300.0f, 2);
	Builder::arc(way, front - end - 0.3f, ez, end + 0.28f, 310.0f, 450.0f, 8);
	for (int i = 1; i <= 3; ++i)
		way.push_back({ front + (rear - front) * static_cast<float>(i) * 0.25f, top - ((i & 1) ? 0.08f : 0.0f) });
	Builder::arc(way, rear + end + 0.3f, ez, end + 0.28f, 90.0f, 230.0f, 8);
	Builder::arc(way, x0, r + 0.3f, r + 0.28f, 240.0f, 270.0f, 2);
	b.tracks(way, y - width, y + 0.05f, 0.26f);
}

void tomahawk(Builder &b)
{
	const bool wreck = b.wear == Burnt;
	b.on("HULL", "CHASSIS");
	b.use(kDark);
	b.box(-9.6f, 7.4f, -4.2f, 4.2f, 1.2f, 4.0f, 0.2f);
	b.use(kPlain);
	b.slab({ { -9.8f, 3.2f }, { 7.0f, 3.0f }, { 9.4f, 3.7f }, { 9.2f, 4.6f }, { 4.4f, 5.9f }, { -9.8f, 5.9f } }, -4.3f, 4.3f, 0.2f);
	b.louvre({ 6.6f, 0.0f, 5.32f }, kLeft * -1.0f, { 1.0f, 0.0f, -0.27f }, 3.0f, 2.2f, 5, 0.22f);
	b.box(-9.0f, 2.8f, -3.5f, 3.5f, 5.8f, 6.25f, 0.12f);
	b.use(kPlain, true);
	// The two track guards run far out in front, cut to a slant.
	b.slab({ { -10.0f, 2.7f }, { 11.4f, 2.7f }, { 13.9f, 4.0f }, { 13.7f, 4.35f }, { 6.8f, 5.7f }, { -10.2f, 5.7f } }, 4.1f, 7.4f, 0.2f);
	for (int i = 0; i < 4; ++i)
		b.slab({ { -9.8f + 4.7f * static_cast<float>(i), 2.5f }, { -5.3f + 4.7f * static_cast<float>(i), 2.5f }, { -5.3f + 4.7f * static_cast<float>(i), 4.7f }, { -9.8f + 4.7f * static_cast<float>(i), 4.7f } }, 7.3f, 7.62f, 0.1f);
	b.box(1.2f, 5.6f, 5.0f, 7.0f, 5.6f, 6.1f, 0.12f);
	b.box(-6.2f, -1.0f, 5.0f, 7.0f, 5.6f, 6.0f, 0.12f);
	lamps(b, 13.6f, 5.7f, 4.0f, 0.9f, 0.4f);
	b.use(kGunmetal, true); // legs folded behind
	b.slab({ { -10.7f, 1.2f }, { -10.0f, 1.2f }, { -9.8f, 4.4f }, { -10.5f, 4.4f } }, 1.8f, 2.8f, 0.08f);
	b.box(-11.6f, -9.8f, 1.6f, 3.0f, 0.9f, 1.35f, 0.08f);
	b.use(kSteel, true);
	b.rod({ -9.0f, 7.1f, 5.95f }, { 0.0f, 7.1f, 5.95f }, 0.1f, 5);
	b.on("TEAM", "HOUSECOLOR01|CHASSIS");
	b.use(kTeam, true);
	b.slab({ { 6.9f, 5.62f }, { 10.0f, 5.05f }, { 10.0f, 5.18f }, { 6.9f, 5.8f } }, 4.7f, 6.8f, 0.04f);
	b.use(kTeam);
	b.box(-10.25f, -9.75f, -3.8f, 3.8f, 1.6f, 4.9f, 0.14f);
	b.on("HULL", "CHASSIS");
	running(b, 12.0f, -9.8f, 1.15f, 6, 7.0f, 2.5f, 3.1f, 1.0f);

	b.hidden = wreck;
	b.on("TURRET", "TURRET");
	b.use(kPlain);
	b.turned({ -2.3f, 1.25f, 6.1f }, { -2.3f, 1.25f, 6.7f }, { { 0.0f, 3.6f }, { 1.0f, 3.4f } }, 24);
	// The control house beside the missile, its corners cut.
	b.beam({ { -0.6f, 6.6f }, { 6.6f, 6.6f }, { 7.9f, 7.6f }, { 7.9f, 9.7f }, { 6.8f, 11.2f }, { 1.4f, 11.2f }, { -0.6f, 11.2f } }, -8.6f, 2.0f, 0.25f);
	b.slab({ { 1.8f, 6.7f }, { 3.6f, 7.2f }, { 3.9f, 8.4f }, { 2.6f, 10.6f }, { 1.8f, 10.9f } }, 0.4f, 7.0f, 0.2f);
	b.louvre({ -6.9f, 4.0f, 11.2f }, kOnTop, kLeft, 1.8f, 4.0f, 1, 0.1f);
	for (int i = -4; i <= 4; ++i)
		b.box(-7.7f, -6.1f, 4.0f + 0.42f * static_cast<float>(i) - 0.09f, 4.0f + 0.42f * static_cast<float>(i) + 0.09f, 11.15f, 11.4f, 0.03f);
	hatch(b, 0.0f, 5.0f, 11.2f, 1.2f);
	b.use(kGlass);
	b.plaque({ 3.35f, 3.7f, 9.35f }, kOnFront, { -1.3f, 0.0f, 2.2f }, 4.2f, 1.1f, 0.1f);
	b.use(kPlain); // the cheek the cradle turns on
	b.slab({ { -9.0f, 6.6f }, { 1.4f, 6.6f }, { 3.6f, 8.4f }, { 2.4f, 10.0f }, { -3.6f, 12.7f }, { -9.0f, 12.7f } }, -0.85f, -0.35f, 0.12f);
	b.on("TEAM2", "HOUSECOLOR02|TURRET");
	b.use(kTeam);
	b.box(-4.4f, -1.5f, 7.8f, 8.9f, 7.4f, 9.6f, 0.16f);
	b.on("RADAR", "RADAR|TURRET");
	b.use(kPlain);
	b.turned({ -3.0f, 5.8f, 11.1f }, { -3.0f, 5.8f, 11.9f }, { { 0.0f, 0.9f }, { 1.0f, 0.6f } }, 12);
	b.use(kPlain);
	b.box(-3.9f, -2.1f, 4.5f, 7.1f, 11.8f, 14.4f, 0.22f);
	b.use(kGunmetal);
	b.turned({ -2.15f, 5.8f, 13.1f }, { -1.7f, 5.8f, 13.1f }, { { 0.0f, 1.05f }, { 0.9f, 1.05f }, { 1.0f, 0.95f }, { 0.3f, 0.6f }, { 0.1f, 0.0f } }, 18, false);
	b.use(kLens);
	b.turned({ -2.0f, 5.8f, 13.1f }, { -1.72f, 5.8f, 13.1f }, { { 0.0f, 0.55f }, { 0.7f, 0.4f }, { 1.0f, 0.0f } }, 14, false);
	b.on("CRADLE", "TURRETEL|TURRET");
	b.use(kPlain);
	b.beam({ { -6.5f, 7.7f }, { -1.1f, 7.7f }, { -1.1f, 8.3f }, { -6.5f, 8.3f } }, -12.2f, 5.0f, 0.14f);
	b.beam({ { -6.7f, 7.7f }, { -6.2f, 7.7f }, { -6.2f, 9.6f }, { -6.7f, 9.6f } }, -11.6f, 4.4f, 0.1f);
	b.use(kGunmetal);
	for (float x : { -9.6f, -3.6f, 2.6f })
		b.beam({ { -5.3f, 8.2f }, { -2.4f, 8.2f }, { -2.9f, 10.2f }, { -3.5f, 9.75f }, { -4.2f, 9.75f }, { -4.8f, 10.2f } }, x, x + 0.8f);
	// The missile: gone once it has been fired.
	b.on("MISSILE", "MISSILE|TURRETEL", "MISSILE");
	const V3 tail = { -12.0f, -3.86f, 11.3f }, tip = { 12.4f, -3.86f, 11.3f };
	b.use(kPale);
	b.turned(tail, tip, { { 0.0f, 0.75f }, { 0.04f, 0.95f }, { 0.09f, 1.32f }, { 0.095f, 1.4f }, { 0.11f, 1.4f }, { 0.115f, 1.32f }, { 0.34f, 1.32f }, { 0.345f, 1.4f }, { 0.36f, 1.4f }, { 0.365f, 1.32f }, { 0.62f, 1.32f }, { 0.625f, 1.4f }, { 0.64f, 1.4f }, { 0.645f, 1.32f }, { 0.84f, 1.32f }, { 0.91f, 1.15f }, { 0.96f, 0.8f }, { 0.99f, 0.35f }, { 1.0f, 0.0f } }, 20);
	b.use(kBore);
	b.turned(tail - V3{ 0.02f, 0.0f, 0.0f }, tail + V3{ 0.5f, 0.0f, 0.0f }, { { 0.0f, 0.6f }, { 1.0f, 0.4f }, { 1.0f, 0.0f } }, 14, false);
	b.use(kPale);
	b.slab({ { -4.4f, 9.6f }, { -2.0f, 9.6f }, { -1.4f, 10.2f }, { -4.6f, 10.2f } }, -4.5f, -3.2f, 0.1f);
	b.use(kTeam); // wings and tail
	b.plate({ { -4.2f, -6.5f }, { -2.4f, -6.5f }, { 1.6f, -5.0f }, { 1.6f, -2.72f }, { -2.4f, -1.3f }, { -4.2f, -1.3f } }, 11.15f, 11.42f, 0.05f);
	for (int i = 0; i < 4; ++i)
	{
		b.aim({ 0.0f, -3.86f, 11.3f }, 0.0f, 0.0f, 45.0f + 90.0f * static_cast<float>(i));
		b.slab({ { -11.8f, 1.0f }, { -9.4f, 1.0f }, { -10.2f, 2.9f }, { -11.8f, 2.9f } }, -0.12f, 0.12f, 0.03f);
	}
	b.level();
	b.hidden = false;
}

void microwave(Builder &b)
{
	const bool wreck = b.wear == Burnt;
	const float cy = -0.75f; // the original stands a little to the right
	b.on("HULL", "BOX01|CHASSIS");
	auto shift = [&](float x, float z) { b.origin = { x, cy, z }; b.middle = { 0.0f, cy, 0.0f }; };
	shift(0.0f, 0.0f);
	b.use(kDark);
	b.box(-12.4f, 11.4f, -4.4f, 4.4f, 1.0f, 4.0f, 0.2f);
	b.use(kPlain);
	// A flat boat of a hull, its flanks sloping out over the tracks and in to the deck.
	auto rim = [](float z, float w, float x0, float x1) {
		return Ring{ { x0, -w + 2.2f, z }, { x0 + 2.4f, -w, z }, { x1 - 3.4f, -w, z }, { x1, -w + 3.0f, z }, { x1, w - 3.0f, z }, { x1 - 3.4f, w, z }, { x0 + 2.4f, w, z }, { x0, w - 2.2f, z } };
	};
	b.loft({ rim(3.9f, 7.4f, -13.4f, 13.4f), rim(4.9f, 8.25f, -14.2f, 14.5f), rim(5.4f, 8.25f, -14.2f, 14.3f), rim(7.3f, 6.7f, -12.4f, 11.6f), rim(7.5f, 6.4f, -12.0f, 11.2f) });
	b.use(kPlain, true);
	b.box(6.0f, 9.6f, 0.6f, 4.8f, 7.4f, 7.75f, 0.12f);
	b.box(-11.4f, -7.4f, 0.4f, 5.0f, 7.4f, 7.8f, 0.12f);
	b.beam({ { 6.4f, 4.3f }, { 8.1f, 4.3f }, { 8.7f, 5.2f }, { 7.9f, 6.8f }, { 6.4f, 7.0f } }, -11.9f, -5.2f, 0.2f); // fuel at the hind corners
	lamps(b, 13.3f, 3.6f, 5.7f, 1.0f, 0.6f);
	b.use(kPlain);
	b.slab({ { 2.4f, 7.4f }, { 6.4f, 7.4f }, { 5.6f, 8.6f }, { 2.4f, 9.2f } }, -4.0f, 4.0f, 0.18f);
	b.louvre({ 6.0f, 2.0f, 8.0f }, kOnFront, { -0.8f, 0.0f, 1.2f }, 3.4f, 1.0f, 1, 0.1f);
	b.louvre({ 6.0f, -2.0f, 8.0f }, kOnFront, { -0.8f, 0.0f, 1.2f }, 3.4f, 1.0f, 1, 0.1f);
	b.use(kPlain, true);
	for (int i = 0; i < 6; ++i)
		b.plaque({ 6.02f, 0.55f + 0.58f * static_cast<float>(i), 8.0f }, kOnFront, { -0.8f, 0.0f, 1.2f }, 0.16f, 1.05f, 0.2f);
	b.use(kTeam, true); // blocks on the bow and the flanks, a lip behind
	b.slab({ { 9.9f, 7.45f }, { 11.0f, 7.45f }, { 12.4f, 7.0f }, { 12.4f, 7.25f }, { 11.0f, 7.95f }, { 9.9f, 7.95f } }, 1.0f, 4.4f, 0.08f);
	b.slab({ { 2.0f, 4.9f }, { 4.9f, 4.9f }, { 4.4f, 7.7f }, { 2.5f, 7.7f } }, 6.4f, 8.6f, 0.22f);
	b.use(kTeam);
	b.beam({ { -6.6f, 4.55f }, { 6.6f, 4.55f }, { 6.2f, 5.8f }, { -6.2f, 5.8f } }, -14.55f, -13.4f, 0.16f);
	b.use(kPlain, true);
	b.badge({ -1.6f, 7.62f, 6.25f }, kOnLeft, { 0.0f, -0.8f, 1.0f }, 0.95f);
	b.level();
	b.on("HULL2", "");
	shift(0.0f, 0.0f);
	b.use(kPlain, true);
	running(b, 12.9f, -13.2f, 1.35f, 6, 7.35f, 3.2f, 4.3f, 1.45f);

	b.hidden = wreck;
	b.on("DISH", "BOX01|CHASSIS");
	shift(-2.0f, 0.0f);
	b.use(kPlain);
	// The pan: eight-sided, white inside; its lid stands up behind it.
	auto oct = [](float z, float r, float cut) {
		return Ring{ { -r, -r * cut, z }, { -r * cut, -r, z }, { r * cut, -r, z }, { r, -r * cut, z }, { r, r * cut, z }, { r * cut, r, z }, { -r * cut, r, z }, { -r, r * cut, z } };
	};
	b.loft({ oct(7.4f, 4.9f, 0.6f), oct(9.6f, 5.3f, 0.6f), oct(10.4f, 5.0f, 0.6f), oct(10.5f, 4.3f, 0.6f), oct(10.15f, 4.2f, 0.6f) }, true, false);
	b.use({ 0.80f, 0.80f, 0.84f, 0.25f });
	b.plate({ { -4.2f, -2.5f }, { -2.5f, -4.2f }, { 2.5f, -4.2f }, { 4.2f, -2.5f }, { 4.2f, 2.5f }, { 2.5f, 4.2f }, { -2.5f, 4.2f }, { -4.2f, 2.5f } }, 9.9f, 10.2f);
	b.use(kSteel);
	b.turned({ 0.0f, 0.0f, 10.2f }, { 0.0f, 0.0f, 10.9f }, { { 0.0f, 0.9f }, { 0.5f, 0.6f }, { 1.0f, 0.3f } }, 14);
	b.use(kPlain, true);
	b.slab({ { -7.6f, 7.3f }, { -3.6f, 7.3f }, { -4.8f, 10.9f }, { -7.0f, 10.9f } }, 1.6f, 3.4f, 0.16f);
	b.louvre({ -5.6f, 3.4f, 9.0f }, kOnLeft, kUp, 1.8f, 2.4f, 4, 0.14f);
	b.use(kTeam, true);
	b.slab({ { -4.2f, 7.8f }, { 2.8f, 7.8f }, { 2.4f, 10.7f }, { -1.6f, 10.7f } }, 4.7f, 5.75f, 0.2f);
	b.aim({ -6.5f, cy, 10.2f }, -9.0f); // the lid, leaning back a little
	b.use(kPlain);
	const Line eight = { { -4.4f, 1.6f }, { -2.7f, 0.0f }, { 2.7f, 0.0f }, { 4.4f, 1.6f }, { 4.4f, 5.7f }, { 2.7f, 7.3f }, { -2.7f, 7.3f }, { -4.4f, 5.7f } };
	auto lid = [&](float x, float k) { Ring r; for (P2 p : eight) r.push_back({ x, p.x * k, 3.65f + (p.y - 3.65f) * k }); return r; };
	b.loft({ lid(-1.6f, 0.72f), lid(-1.1f, 0.96f), lid(0.4f, 1.0f), lid(0.55f, 0.97f), lid(0.55f, 0.86f), lid(0.2f, 0.84f) }, true, false);
	b.use({ 0.80f, 0.80f, 0.84f, 0.25f });
	b.beam({ { -3.7f, 2.1f }, { -2.2f, 0.7f }, { 2.2f, 0.7f }, { 3.7f, 2.1f }, { 3.7f, 5.2f }, { 2.2f, 6.6f }, { -2.2f, 6.6f }, { -3.7f, 5.2f } }, 0.1f, 0.25f);
	b.use(kGunmetal);
	b.plaque({ -1.6f, 0.0f, 3.0f }, kOnBack, kUp, 1.6f, 3.4f, 0.5f, 0.12f);
	b.plaque({ -1.6f, -1.9f, 4.4f }, kOnBack, kUp, 0.8f, 0.8f, 0.3f, 0.08f);
	b.level();
	b.hidden = false;
}

// ---- the sentry drone: a small tracked chassis with a camera's eye --------------------------------

void sentry(Builder &b)
{
	const bool wreck = b.wear == Burnt;
	b.on("HULL", "CHASSIS");
	b.use(kPlain);
	b.slab({ { -5.2f, 1.6f }, { 5.4f, 1.6f }, { 6.6f, 3.0f }, { 5.8f, 4.6f }, { -5.6f, 4.8f } }, -2.8f, 2.8f, 0.2f);
	b.use(kGrille);
	b.slab({ { 6.0f, 2.4f }, { 6.5f, 2.9f }, { 5.85f, 4.3f }, { 5.4f, 4.4f } }, -2.0f, 2.0f);
	b.use(kPlain, true);
	b.slab({ { -6.4f, 4.3f }, { 5.6f, 4.3f }, { 7.0f, 3.6f }, { 7.0f, 4.0f }, { 5.6f, 5.0f }, { -6.4f, 5.0f } }, 2.7f, 6.3f, 0.14f);
	b.slab({ { -6.6f, 3.3f }, { -6.2f, 3.3f }, { -5.8f, 5.0f }, { -6.4f, 5.0f } }, 2.9f, 6.2f, 0.06f);
	b.use(kPale, true);
	b.turned({ 4.9f, 4.5f, 4.8f }, { 4.9f, 4.5f, 6.2f }, { { 0.0f, 0.8f }, { 0.6f, 0.8f }, { 0.9f, 0.5f }, { 1.0f, 0.1f } }, 14);
	b.use(kGunmetal, true);
	b.box(-5.4f, -2.6f, 3.3f, 5.9f, 4.95f, 5.4f, 0.1f);
	b.on("TEAM", "HOUSECOLOR02|CHASSIS");
	b.use(kTeam, true);
	b.box(-0.7f, 3.1f, 2.9f, 6.45f, 4.85f, 5.25f, 0.1f);
	b.on("HULL2", "");
	running(b, 7.7f, -6.1f, 1.05f, 5, 5.85f, 3.0f, 4.0f, 1.3f);

	b.on("TURRET", "TURRET01");
	b.use(kPlain);
	b.turned({ -2.6f, 0.0f, 4.9f }, { -2.6f, 0.0f, 5.8f }, { { 0.0f, 2.8f }, { 1.0f, 2.6f } }, 20);
	b.plate({ { -9.6f, -3.2f }, { -7.8f, -4.1f }, { -1.4f, -3.4f }, { 1.4f, -2.0f }, { 1.4f, 2.0f }, { -1.4f, 3.4f }, { -7.8f, 4.1f }, { -9.6f, 3.2f } }, 5.6f, 6.5f, 0.16f);
	b.use(kPlain, true); // two horns hold the eye
	b.slab({ { -6.4f, 6.4f }, { -1.4f, 6.4f }, { -2.4f, 9.4f }, { -5.2f, 9.4f } }, 2.3f, 3.2f, 0.14f);
	b.slab({ { -5.1f, 9.3f }, { -2.5f, 9.3f }, { -2.7f, 12.4f }, { -3.4f, 13.0f }, { -4.4f, 13.0f }, { -5.0f, 12.4f } }, 2.35f, 3.0f, 0.12f);
	b.badge({ -3.9f, 3.22f, 7.8f }, kOnLeft, kUp, 0.95f);
	b.use(kPale);
	b.turned({ -6.6f, 0.0f, 11.3f }, { 0.4f, 0.0f, 11.3f }, { { 0.0f, 0.9f }, { 0.08f, 1.5f }, { 0.25f, 1.75f }, { 0.55f, 1.8f }, { 0.56f, 2.0f }, { 0.94f, 2.05f }, { 1.0f, 1.9f }, { 1.0f, 1.6f }, { 0.92f, 1.55f } }, 24, false);
	b.use(kGunmetal);
	b.turned({ -6.65f, 0.0f, 11.3f }, { -6.3f, 0.0f, 11.3f }, { { 0.0f, 0.0f }, { 0.0f, 0.75f }, { 1.0f, 0.95f } }, 16, false);
	b.use(kLamp);
	b.turned({ -0.3f, 0.0f, 11.3f }, { 0.25f, 0.0f, 11.3f }, { { 0.0f, 1.58f }, { 0.4f, 1.2f }, { 0.8f, 0.7f }, { 1.0f, 0.0f } }, 24, false);
	b.use(kGunmetal, true);
	b.rod({ -3.7f, 1.6f, 11.3f }, { -3.7f, 3.3f, 11.3f }, 0.5f, 12);
	b.use(kSteel); // a guard behind
	for (float z : { 7.0f, 7.9f, 8.8f })
	{
		b.rod({ -10.0f, -2.6f, z }, { -10.0f, 2.6f, z }, 0.14f, 5);
		b.use(kSteel, true);
		b.rod({ -10.0f, 2.6f, z }, { -9.0f, 4.2f, z }, 0.14f, 5);
		b.use(kSteel);
	}
	b.use(kSteel, true);
	b.rod({ -10.0f, 2.6f, 6.3f }, { -10.0f, 2.6f, 9.2f }, 0.14f, 5);
	b.on("TEAM2", "HOUSECOLOR01|TURRET01");
	b.use(kTeam);
	b.box(-9.0f, -6.3f, -2.4f, 2.4f, 6.4f, 7.4f, 0.16f);
	b.use(kTeam, true);
	b.rod({ -5.6f, 1.7f, 7.0f }, { -6.0f, 1.2f, 10.2f }, 0.2f, 8);
	b.on("WHIP", "HOUSECOLOR03|TURRET01");
	b.use(kGunmetal); // the aerial, bent by its own weight
	const V3 bow[6] = { { -5.0f, 3.1f, 6.2f }, { -5.4f, 3.15f, 9.4f }, { -6.2f, 3.2f, 12.4f }, { -7.4f, 3.2f, 15.2f }, { -9.0f, 3.2f, 17.6f }, { -10.8f, 3.2f, 19.4f } };
	for (int i = 0; i < 5; ++i)
		b.turned(bow[i], bow[i + 1], { { 0.0f, 0.2f - 0.025f * static_cast<float>(i) }, { 1.0f, 0.175f - 0.025f * static_cast<float>(i) } }, 5);
	// The gun, when it has been given one.
	b.hidden = wreck;
	b.on("GUN", "TURRETUP09", "TURRETUP09");
	b.use(kPlain);
	b.box(-5.0f, 1.8f, -1.2f, 1.2f, 6.7f, 10.0f, 0.22f);
	b.use(kGunmetal);
	b.box(1.6f, 3.6f, -0.8f, 0.8f, 8.0f, 9.6f, 0.14f);
	b.turned({ 3.4f, 0.0f, 8.9f }, { 10.6f, 0.0f, 8.9f }, { { 0.0f, 0.62f }, { 0.4f, 0.62f }, { 0.42f, 0.42f }, { 1.0f, 0.38f } }, 14);
	b.on("MUZZLE", "HOUSECOLOR04|TURRETUP09", "TURRETUP09");
	b.use(kTeam);
	b.turned({ 10.2f, 0.0f, 8.9f }, { 14.1f, 0.0f, 8.9f }, { { 0.0f, 0.4f }, { 0.02f, 0.74f }, { 0.4f, 0.74f }, { 0.41f, 0.55f }, { 0.5f, 0.55f }, { 0.51f, 0.72f }, { 1.0f, 0.55f }, { 1.0f, 0.36f }, { 0.9f, 0.3f }, { 0.9f, 0.0f } }, 16, false);
	b.hidden = false;
}

// ---- small helpers on the ground -----------------------------------------------------------------

// A gun on two bare tracks, a box of louvres on either side of it.
void guardianDrone(Builder &b)
{
	const Tint tan = { 0.40f, 0.33f, 0.25f, 0.55f, 0.0f, Painted }, dark = { 0.27f, 0.22f, 0.17f, 0.6f, 0.0f, Smooth };
	b.plates = 0.9f;
	b.on("HULL", "CHASSIS");
	b.use(tan);
	b.slab({ { -4.6f, 1.2f }, { 4.4f, 1.2f }, { 5.4f, 2.6f }, { 4.6f, 4.7f }, { -4.4f, 4.7f }, { -5.2f, 2.6f } }, -2.7f, 2.7f, 0.18f);
	b.stencil({ 5.0f, -0.9f, 2.5f }, kLeft, { -0.35f, 0.0f, 1.0f }, 1.3f, "A4");
	b.use(dark);
	b.louvre({ -5.05f, 0.0f, 3.1f }, kRight, { 0.38f, 0.0f, 1.0f }, 3.6f, 2.0f, 5, 0.16f);
	running(b, 6.3f, -6.3f, 0.95f, 6, 5.3f, 2.3f, 4.0f, 0.85f);
	b.on("TEAM", "HOUSECOLOR01|CHASSIS");
	b.use(kTeam, true); // the guards over the tracks
	b.slab({ { -6.8f, 1.6f }, { -6.5f, 1.5f }, { -3.1f, 4.2f }, { 3.9f, 4.2f }, { 3.9f, 4.55f }, { -3.3f, 4.55f } }, 2.7f, 5.35f, 0.08f);

	b.hidden = b.wear == Burnt;
	b.on("TURRET", "TURRET");
	b.use(dark);
	b.turned({ -0.8f, 0.8f, 4.6f }, { -0.8f, 0.8f, 5.4f }, { { 0.0f, 2.5f }, { 1.0f, 2.3f } }, 20);
	b.use(tan);
	b.slab({ { -3.0f, 5.3f }, { 2.0f, 5.3f }, { 2.6f, 6.1f }, { 1.6f, 6.6f }, { -3.0f, 6.6f } }, -1.4f, 3.0f, 0.12f);
	b.slab({ { -3.2f, 6.5f }, { 0.6f, 6.5f }, { 1.4f, 7.2f }, { 0.4f, 9.6f }, { -2.4f, 9.9f }, { -3.2f, 9.2f } }, -0.5f, 2.2f, 0.16f);
	for (float side : { -1.0f, 1.0f }) // the two boxes
	{
		const float y0 = side > 0.0f ? 3.0f : -3.5f, y1 = side > 0.0f ? 5.2f : -1.5f, out = side > 0.0f ? y1 : y0;
		b.use(tan);
		b.slab({ { -3.4f, 5.9f }, { -0.2f, 5.7f }, { 1.4f, 6.6f }, { 1.4f, 9.6f }, { 0.2f, 11.1f }, { -3.0f, 11.1f }, { -4.3f, 9.8f }, { -4.3f, 7.2f } }, y0, y1, 0.16f);
		b.use(dark);
		b.louvre({ -1.5f, out, 9.8f }, side > 0.0f ? kOnLeft : kFore, kUp, 3.6f, 1.7f, 4, 0.14f);
		b.use(kGunmetal); // a fan
		b.turned({ -1.5f, out - side * 0.1f, 7.5f }, { -1.5f, out + side * 0.2f, 7.5f }, { { 0.0f, 1.45f }, { 0.8f, 1.45f }, { 1.0f, 1.25f }, { 0.9f, 1.1f }, { 0.4f, 1.0f }, { 0.4f, 0.35f }, { 1.0f, 0.3f }, { 1.0f, 0.0f } }, 18, false);
		b.use(kPale); // its lamp and eye
		b.turned({ 1.3f, (y0 + y1) * 0.5f, 8.9f }, { 1.75f, (y0 + y1) * 0.5f, 8.9f }, { { 0.0f, 0.72f }, { 1.0f, 0.62f } }, 14);
		b.use(kLamp);
		b.turned({ 1.7f, (y0 + y1) * 0.5f, 8.9f }, { 1.82f, (y0 + y1) * 0.5f, 8.9f }, { { 0.0f, 0.5f }, { 1.0f, 0.44f } }, 14);
		b.use(dark);
		b.louvre({ 1.4f, (y0 + y1) * 0.5f, 7.4f }, kOnFront, kUp, 1.4f, 1.1f, 3, 0.1f);
	}
	b.use(tan);
	b.box(-2.6f, -0.8f, -1.7f, 3.2f, 7.2f, 8.4f, 0.1f);
	b.badge({ -1.2f, 0.85f, 9.82f }, kRight, kFore, 0.62f);
	// Four short barrels in a ring, behind a bent shield; or, once it is better, one long.
	for (int one = 0; one < 2; ++one)
	{
		b.on(one ? "GUN2" : "GUN", one ? "TURRETUP01" : "BARREL01", one ? "TURRETUP01" : "BARREL01");
		b.variant = one + 1;
		const float y = 0.65f, z = 7.6f;
		b.use(kGunmetal);
		b.turned({ -6.0f, y, z }, { -2.6f, y, z }, { { 0.0f, 0.75f }, { 0.06f, 0.95f }, { 0.3f, 0.95f }, { 0.32f, 0.8f }, { 1.0f, 0.8f } }, 14);
		b.turned({ 0.6f, y, z }, { 4.0f, y, z }, { { 0.0f, 0.95f }, { 0.55f, 0.95f }, { 0.57f, 0.8f }, { 1.0f, 0.78f } }, 14);
		b.use(kSteel);
		if (one)
			b.turned({ 3.9f, y, z }, { 13.8f, y, z }, { { 0.0f, 0.5f }, { 0.6f, 0.42f }, { 0.62f, 0.6f }, { 0.68f, 0.6f }, { 0.7f, 0.4f }, { 0.93f, 0.38f }, { 0.94f, 0.55f }, { 1.0f, 0.52f }, { 1.0f, 0.34f }, { 0.96f, 0.3f }, { 0.96f, 0.0f } }, 14, false);
		else
		{
			for (int i = 0; i < 5; ++i)
			{
				const float a = 1.2566371f * static_cast<float>(i);
				b.turned({ 3.8f, y + 0.46f * std::cos(a), z + 0.46f * std::sin(a) }, { 8.1f, y + 0.46f * std::cos(a), z + 0.46f * std::sin(a) }, { { 0.0f, 0.2f }, { 1.0f, 0.2f }, { 1.0f, 0.12f }, { 0.95f, 0.0f } }, 7, false);
			}
			b.use(kGunmetal);
			b.turned({ 6.6f, y, z }, { 7.1f, y, z }, { { 0.0f, 0.74f }, { 1.0f, 0.74f } }, 14);
		}
		b.use(tan);
		auto shield = [&](float up) { return Ring{ { 2.6f, y - 2.4f, z + up - 0.6f }, { 3.7f, y - 1.2f, z + up }, { 3.7f, y + 1.2f, z + up }, { 2.6f, y + 2.4f, z + up - 0.6f }, { 2.4f, y + 2.4f, z + up - 0.6f }, { 3.4f, y + 1.1f, z + up }, { 3.4f, y - 1.1f, z + up }, { 2.4f, y - 2.4f, z + up - 0.6f } }; };
		b.block({ shield(0.85f), shield(1.25f) });
	}
	b.variant = 0;
	b.hidden = false;
}

// A buggy without a driver: a tall red bottle of gas in front, the welding arm folded before it.
void repairDrone(Builder &b)
{
	b.plates = 0.8f;
	b.on("HULL", "CHASSIS");
	b.use(kPlain);
	b.slab({ { -7.4f, 3.7f }, { 4.4f, 1.9f }, { 4.7f, 2.2f }, { -0.9f, 5.95f }, { -5.9f, 6.0f }, { -7.6f, 3.9f } }, -1.75f, 1.75f, 0.14f);
	b.use(kPlain, true);
	b.slab({ { -6.4f, 3.2f }, { -0.3f, 3.2f }, { -1.6f, 4.75f }, { -5.5f, 4.75f } }, 1.7f, 4.2f, 0.2f);
	b.use(kDark);
	b.box(-6.6f, 5.6f, -1.3f, 1.3f, 1.5f, 3.2f, 0.12f);
	b.use(kGrille, true); // slots in its back
	b.box(-5.8f, -3.2f, 0.45f, 1.15f, 5.9f, 6.08f);
	b.use(kPale, true);
	for (float x : { 6.2f, -6.5f }) // its axles
	{
		b.rod({ x, 0.0f, 2.35f }, { x, 5.6f, 2.35f }, 0.42f, 10);
		b.turned({ x, 1.9f, 2.35f }, { x, 2.6f, 2.35f }, { { 0.0f, 1.0f }, { 0.2f, 1.2f }, { 0.8f, 1.2f }, { 1.0f, 1.0f } }, 14);
	}
	b.turned({ 5.4f, 2.95f, 1.75f }, { -0.2f, 2.95f, 2.9f }, { { 0.0f, 0.62f }, { 0.28f, 0.62f }, { 0.3f, 0.5f }, { 0.34f, 0.5f }, { 0.36f, 0.68f }, { 0.66f, 0.68f }, { 0.68f, 0.5f }, { 0.72f, 0.5f }, { 0.74f, 0.62f }, { 1.0f, 0.62f } }, 12);
	b.use(kPale); // the tower
	b.block({ { { 0.8f, -1.6f, 4.6f }, { 4.5f, -1.6f, 2.2f }, { 4.5f, 1.6f, 2.2f }, { 0.8f, 1.6f, 4.6f } }, { { 1.3f, -1.0f, 10.6f }, { 3.2f, -1.0f, 10.6f }, { 3.2f, 1.0f, 10.6f }, { 1.3f, 1.0f, 10.6f } } });
	b.use(kGunmetal, true);
	b.turned({ 2.5f, 0.95f, 9.7f }, { 2.5f, 1.35f, 9.7f }, { { 0.0f, 0.55f }, { 0.8f, 0.55f }, { 1.0f, 0.4f } }, 12);

	b.on("BOTTLE", "TURRET01|CHASSIS");
	b.use(kRed);
	b.turned({ 4.6f, 0.0f, 4.1f }, { 2.7f, 0.0f, 12.2f }, { { 0.0f, 0.7f }, { 0.04f, 0.95f }, { 0.8f, 0.95f }, { 0.87f, 0.8f }, { 0.9f, 0.45f }, { 1.0f, 0.45f } }, 16);
	b.use(kSteel);
	b.turned({ 2.74f, 0.0f, 12.0f }, { 2.6f, 0.0f, 12.6f }, { { 0.0f, 0.5f }, { 0.6f, 0.5f }, { 1.0f, 0.3f } }, 10);
	b.use(kGunmetal);
	b.turned({ 4.0f, 0.0f, 6.6f }, { 3.9f, 0.0f, 7.0f }, { { 0.0f, 1.05f }, { 1.0f, 1.05f } }, 16);
	b.on("ARM", "ARM01|TURRET01|CHASSIS");
	b.use(kPale);
	b.slab({ { 3.8f, 6.2f }, { 4.4f, 5.6f }, { 5.2f, 8.4f }, { 4.6f, 8.9f } }, -0.6f, 0.6f, 0.1f);
	b.on("TORCH", "BARREL01|ARM01|TURRET01|CHASSIS");
	b.use(kPale); // hangs from the tower's top down to the ground in front
	b.slab({ { 6.25f, 6.5f }, { 7.75f, 7.4f }, { 4.75f, 11.9f }, { 2.75f, 10.7f } }, -1.05f, 1.05f, 0.22f);
	b.use(kGunmetal);
	for (float t : { 0.32f, 0.62f })
	{
		const V3 p = { 7.0f - 3.1f * t, 0.0f, 6.9f + 4.5f * t };
		b.aim(p, 124.0f);
		b.box(-0.22f, 0.22f, -1.12f, 1.12f, -1.0f, 1.0f, 0.06f);
		b.level();
	}
	b.use(kSteel);
	b.turned({ 6.8f, 0.0f, 7.2f }, { 9.9f, 0.0f, 2.3f }, { { 0.0f, 0.48f }, { 0.35f, 0.48f }, { 0.36f, 0.34f }, { 0.85f, 0.3f }, { 0.87f, 0.42f }, { 0.95f, 0.38f }, { 1.0f, 0.12f } }, 12);

	b.on("TEAM", "HOUSECOLOR01|CHASSIS");
	b.use(kTeam);
	b.block({ { { 6.6f, -1.9f, 1.8f }, { 9.1f, -1.35f, 1.8f }, { 9.1f, 1.35f, 1.8f }, { 6.6f, 1.9f, 1.8f } }, { { 5.9f, -1.9f, 4.4f }, { 7.5f, -1.35f, 4.4f }, { 7.5f, 1.35f, 4.4f }, { 5.9f, 1.9f, 4.4f } } });
	b.block({ { { -7.6f, -1.2f, 4.4f }, { -6.1f, -1.2f, 5.7f }, { -6.1f, 1.2f, 5.7f }, { -7.6f, 1.2f, 4.4f } }, { { -8.0f, -0.4f, 5.6f }, { -6.5f, -1.0f, 6.4f }, { -6.5f, 1.0f, 6.4f }, { -8.0f, 0.4f, 5.6f } } });
	b.use(kTeam, true);
	b.slab({ { -3.0f, 1.8f }, { -0.3f, 1.8f }, { -0.3f, 3.3f }, { -3.6f, 3.3f } }, 1.6f, 4.0f, 0.12f);
	b.on("WHIP", "ANTENNA|CHASSIS");
	b.use(kGunmetal);
	b.turned({ -7.8f, 0.0f, 5.5f }, { -8.5f, 0.0f, 6.0f }, { { 0.0f, 0.34f }, { 1.0f, 0.24f } }, 8);
	b.use(kWhite);
	b.rod({ -8.4f, 0.0f, 5.95f }, { -13.7f, 0.0f, 9.8f }, 0.16f, 6);
	tyres(b, 6.2f, -6.5f, 7.6f, 2.35f, 2.35f, 2.1f, 14, kHub);
}

// Six wheels, a blunt cab, a windowless cell of riveted steel.
void prisonTruck(Builder &b)
{
	b.on("HULL", "CHASSIS");
	b.use(kDark);
	b.box(-19.0f, 17.0f, -3.6f, 3.6f, 2.6f, 5.4f, 0.2f);
	b.use(kPlain);
	b.slab({ { 7.4f, 4.6f }, { 18.6f, 3.4f }, { 19.9f, 5.0f }, { 19.6f, 8.6f }, { 18.4f, 9.9f }, { 16.2f, 14.3f }, { 7.4f, 14.3f } }, -6.8f, 6.8f, 0.3f);
	b.slab({ { 18.4f, 1.6f }, { 20.1f, 2.0f }, { 20.1f, 4.4f }, { 18.4f, 4.8f } }, -6.6f, 6.6f, 0.2f);
	b.use(kGrille);
	for (int i = -3; i <= 3; ++i)
		b.plaque({ 19.75f, 1.0f * static_cast<float>(i), 6.6f }, kOnFront, { -0.08f, 0.0f, 1.0f }, 0.55f, 2.2f, 0.1f);
	lamps(b, 19.75f, 5.3f, 6.6f, 1.6f, 1.2f);
	b.use(kGlass, true);
	b.plaque({ 17.3f, 3.1f, 12.1f }, kOnFront, { -0.5f, 0.0f, 1.0f }, 5.2f, 2.6f, 0.08f);
	b.plaque({ 13.9f, 6.8f, 11.9f }, kOnLeft, kUp, { { -2.6f, -1.3f }, { 1.6f, -1.3f }, { 1.6f, 1.3f }, { -1.4f, 1.3f } }, 0.08f);
	b.plaque({ 9.6f, 6.8f, 11.9f }, kOnLeft, kUp, 2.8f, 2.6f, 0.08f);
	b.use(kPale, true);
	b.plaque({ 13.6f, 6.8f, 7.9f }, kOnLeft, kUp, 4.2f, 4.0f, 0.16f, 0.08f);
	b.box(15.6f, 16.2f, 7.2f, 8.3f, 10.0f, 12.4f, 0.12f);
	b.use(kPale);
	b.plaque({ 11.5f, 0.0f, 14.3f }, kRight, kFore, 9.6f, 6.0f, 0.2f, 0.1f);
	b.use(kPlain);
	hatch(b, 10.6f, 0.0f, 14.5f, 2.1f);
	// The cell, its upper edges cut.
	const float up = 11.9f;
	auto cell = [&](float x, float in, float top) { return Ring{ { x, -8.2f, 6.0f }, { x, 8.2f, 6.0f }, { x, 8.2f, up }, { x, 5.6f - in, top }, { x, -5.6f + in, top }, { x, -8.2f, up } }; };
	b.use(kPlain);
	b.block({ cell(-19.8f, 0.4f, 15.2f), cell(-12.4f, 0.0f, 15.6f) });
	b.block({ cell(-9.6f, 0.0f, 16.5f), cell(3.2f, 0.0f, 16.5f), cell(6.4f, 1.8f, 13.2f) });
	b.use(kPale);
	b.plaque({ -2.6f, 0.0f, 16.5f }, kRight, kFore, 7.6f, 7.4f, 0.22f, 0.12f);
	b.use(kDark);
	b.louvre({ -2.6f, 1.8f, 16.72f }, kRight, kFore, 2.6f, 5.0f, 6, 0.2f);
	b.louvre({ -2.6f, -1.8f, 16.72f }, kRight, kFore, 2.6f, 5.0f, 6, 0.2f);
	b.use(kPale, true);
	for (float x : { -17.6f, -14.4f })
		b.turned({ x, 3.4f, 15.3f }, { x, 3.4f, 15.95f }, { { 0.0f, 0.75f }, { 0.7f, 0.75f }, { 1.0f, 0.5f } }, 12);
	b.use(kBlack, true); // slits to breathe through
	for (int i = 0; i < 4; ++i)
		b.plaque({ -7.6f + 3.2f * static_cast<float>(i), 8.2f, 9.2f }, kOnLeft, kUp, 0.8f, 3.0f, 0.06f);
	b.badge({ -16.4f, 8.2f, 9.3f }, kOnLeft, kUp, 1.5f);
	b.use(kPlain, true);
	b.box(-20.0f, 6.0f, 5.0f, 8.4f, 5.7f, 6.3f, 0.12f); // over the wheels
	b.box(-20.4f, -19.4f, 4.6f, 8.4f, 2.4f, 5.8f, 0.14f);
	b.on("DOOR", "DOOR|CHASSIS");
	b.use(kPale);
	b.plaque({ -19.8f, 0.0f, 8.4f }, kOnBack, kUp, 4.4f, 7.0f, 0.24f, 0.1f);
	b.use(kGrille);
	b.plaque({ -20.04f, 0.0f, 10.4f }, kOnBack, kUp, 2.4f, 1.3f, 0.06f);
	b.on("TEAM", "HOUSECOLOR01|CHASSIS");
	b.use(kTeam);
	auto band = [&](float x) { return Ring{ { x, -8.5f, 5.9f }, { x, 8.5f, 5.9f }, { x, 8.5f, up + 0.1f }, { x, 5.8f, 16.62f }, { x, -5.8f, 16.62f }, { x, -8.5f, up + 0.1f } }; };
	b.block({ band(-12.5f), band(-9.5f) });
	b.use(kTeam, true);
	b.slab({ { 8.0f, 5.6f }, { 15.0f, 5.6f }, { 14.2f, 7.4f }, { 8.8f, 7.4f } }, 6.6f, 7.7f, 0.16f);
	b.slab({ { 2.0f, 2.4f }, { 6.2f, 2.4f }, { 6.6f, 5.4f }, { 1.6f, 5.4f } }, 5.0f, 7.8f, 0.2f);
	const char *names[6] = { "WHEEL1", "WHEEL2", "WHEEL3", "WHEEL4", "WHEEL5", "WHEEL6" }, *bones[6] = { "TIRE01", "TIRE02", "TIRE03", "TIRE04", "TIRE05", "TIRE06" };
	const float x[6] = { 11.5f, 11.5f, -4.7f, -12.0f, -4.7f, -12.0f };
	std::vector<Stamp> all;
	for (int i = 0; i < 6; ++i)
	{
		const bool right = i == 1 || i > 3;
		b.on(names[i], bones[i]);
		all.push_back({ b.part, { x[i], right ? -7.5f : 7.5f, 3.05f }, right });
	}
	b.stamps = all;
	b.tyre({ 0.0f, 0.0f, 0.0f }, 3.05f, 2.4f, 13, kHub);
}

// ---- the small ones that fly --------------------------------------------------------------------

void battleDrone(Builder &b)
{
	b.on("HULL", "CHASSIS");
	b.use(kPale);
	const V3 a = { 0.0f, 0.0f, 0.9f }, t = { 0.0f, 0.0f, 9.0f };
	b.turned(a, t, { { 0.0f, 0.5f }, { 0.03f, 1.0f }, { 0.1f, 1.5f }, { 0.16f, 1.6f }, { 0.17f, 1.0f }, { 0.30f, 1.05f }, { 0.31f, 1.9f }, { 0.34f, 2.0f }, { 0.60f, 2.5f }, { 0.62f, 2.7f }, { 0.76f, 3.6f }, { 0.82f, 3.9f }, { 0.90f, 3.85f }, { 0.96f, 3.3f }, { 0.985f, 2.5f }, { 0.96f, 2.1f }, { 0.90f, 1.95f } }, 28, false);
	b.use(kGrille);
	b.turned({ 0.0f, 0.0f, 8.0f }, { 0.0f, 0.0f, 8.3f }, { { 0.0f, 2.05f }, { 1.0f, 0.0f } }, 24, false);
	b.use(kPale);
	for (int i = 0; i < 8; ++i) // jets round the waist, dark marks round the rim
	{
		const float q = 0.785398f * static_cast<float>(i) + 0.39f, c = std::cos(q), s = std::sin(q);
		b.use(kSteel);
		b.turned({ 2.0f * c, 2.0f * s, 4.8f }, { 2.95f * c, 2.95f * s, 4.4f }, { { 0.0f, 0.55f }, { 1.0f, 0.34f }, { 1.0f, 0.24f }, { 0.7f, 0.2f }, { 0.7f, 0.0f } }, 10, false);
		b.use(kBlack);
		b.plaque({ 3.86f * c, 3.86f * s, 7.85f }, { -s, c, 0.0f }, kUp, 0.55f, 0.5f, 0.07f);
	}
	b.on("GUN", "TURRETEL01|CHASSIS");
	b.use(kGunmetal);
	b.box(1.2f, 4.0f, -0.62f, 0.62f, 1.2f, 2.5f, 0.14f);
	b.use(kSteel);
	b.turned({ 3.9f, 0.0f, 1.9f }, { 6.8f, 0.0f, 1.9f }, { { 0.0f, 0.34f }, { 0.3f, 0.34f }, { 0.31f, 0.26f }, { 0.9f, 0.26f }, { 0.91f, 0.34f }, { 1.0f, 0.34f } }, 12);
	b.on("PODS", "HOUSECOLOR02|TURRETEL01|CHASSIS");
	b.use(kTeam, true);
	b.aim({ -0.15f, 1.75f, 2.1f }, 52.0f);
	b.box(-1.05f, 1.05f, -0.4f, 0.4f, -0.45f, 0.45f, 0.1f);
	b.level();
	b.on("FAN", "FAN|CHASSIS");
	b.use(kPale);
	for (int i = 0; i < 4; ++i)
	{
		b.aim({ 0.0f, 0.0f, 8.75f }, 0.0f, 90.0f * static_cast<float>(i), 14.0f);
		b.box(0.4f, 1.75f, -0.42f, 0.42f, -0.05f, 0.06f, 0.02f);
	}
	b.level();
	b.on("CAP", "HOUSECOLOR01|CHASSIS");
	b.use(kTeam);
	b.turned({ 0.0f, 0.0f, 8.5f }, { 0.0f, 0.0f, 10.2f }, { { 0.0f, 0.6f }, { 0.35f, 0.62f }, { 0.7f, 0.36f }, { 1.0f, 0.0f } }, 14);
}

// Long straight wings, a bulging nose, legs of a tail pointing down, the propeller pushing. spy:
// the one a general sends, with bars in the team's colour over its wings.
void glider(Builder &b, bool spy)
{
	const bool wreck = b.wear == Burnt;
	auto put = [&](const char *name, const char *bones) {
		b.on(name, bones);
		// The game holds the general's one aslant.
		if (spy)
		{
			b.origin = { 4.51f, 6.16f, 1.30f };
			b.ax = unit({ -0.81f, 0.59f, 0.0f });
			b.az = unit({ -0.15f, -0.21f, 0.97f });
			b.ay = unit(cross(b.az, b.ax));
			b.ax = cross(b.ay, b.az);
			b.middle = b.origin;
			b.across = b.ay;
		}
	};
	put("HULL", "CHASSIS");
	b.use(kPale);
	auto oval = [](float x, float w, float z0, float z1) {
		Ring r;
		for (int i = 0; i < 12; ++i)
		{
			const float q = 0.5235988f * static_cast<float>(i), s = std::sin(q);
			r.push_back({ x, w * std::cos(q), (z0 + z1) * 0.5f + (z1 - z0) * 0.5f * s });
		}
		return r;
	};
	b.loft({ oval(-5.1f, 0.22f, 1.15f, 1.65f), oval(-4.8f, 0.34f, 1.0f, 1.8f), oval(-1.0f, 0.42f, 0.95f, 1.85f), oval(0.6f, 0.46f, 0.9f, 1.95f), oval(2.0f, 0.60f, 0.85f, 2.1f), oval(3.2f, 0.66f, 0.85f, 2.15f), oval(4.0f, 0.52f, 0.95f, 1.95f), oval(4.45f, 0.26f, 1.15f, 1.65f), oval(4.6f, 0.05f, 1.35f, 1.45f) });
	b.slab({ { -1.3f, 1.7f }, { 0.8f, 1.8f }, { 0.4f, 2.25f }, { -0.9f, 2.25f } }, -0.32f, 0.32f, 0.08f);
	b.slab({ { -4.9f, 1.6f }, { -3.6f, 1.7f }, { -3.9f, 2.0f }, { -4.9f, 1.95f } }, -0.2f, 0.2f, 0.05f);
	b.use(kPale, true);
	auto rib = [](float y, float x0, float x1, float z, float t) { return Ring{ { x0, y, z }, { x0 + (x1 - x0) * 0.55f, y, z + t }, { x1, y, z + t * 0.4f }, { x0 + (x1 - x0) * 0.6f, y, z - t * 0.5f } }; };
	b.loft({ rib(0.3f, -0.95f, 0.75f, 1.45f, 0.20f), rib(3.0f, -0.72f, 0.55f, 1.48f, 0.15f), rib(6.35f, -0.45f, 0.35f, 1.55f, 0.08f) });
	b.slab({ { -4.8f, 1.3f }, { -3.7f, 1.3f }, { -4.2f, 1.45f }, { -4.8f, 1.45f } }, 0.0f, 0.3f);
	b.loft({ rib(0.2f, -4.8f, -3.7f, 1.35f, 0.12f), [] { Ring r = { { -4.9f, 1.9f, 0.2f }, { -4.55f, 1.95f, 0.26f }, { -4.2f, 1.9f, 0.2f }, { -4.55f, 1.85f, 0.14f } }; return r; }() });
	b.use(kBlack, true);
	b.plaque({ -0.1f, 5.9f, 1.64f }, kOnTop, kLeft, 0.6f, 0.14f, 0.02f);
	b.plaque({ -0.15f, 1.15f, 1.67f }, kOnTop, kLeft, 1.3f, 0.12f, 0.02f);
	b.plaque({ 0.0f, 3.1f, 1.62f }, kOnTop, kLeft, 0.45f, 0.24f, 0.02f);
	b.use(kGlass);
	b.plaque({ 3.3f, 0.0f, 2.13f }, kOnTop, kLeft, 0.7f, 0.34f, 0.04f);
	b.use(kGunmetal); // the camera under its chin
	b.turned({ 3.9f, 0.0f, 1.0f }, { 3.9f, 0.0f, 0.2f }, { { 0.0f, 0.3f }, { 0.4f, 0.42f }, { 0.75f, 0.38f }, { 1.0f, 0.15f } }, 14);
	b.use(kLens);
	b.plaque({ 4.26f, 0.0f, 0.58f }, kOnFront, kUp, 0.24f, 0.24f, 0.05f);
	put("TEAM", "HOUSECOLOR01|CHASSIS");
	b.use(kTeam);
	b.box(-3.7f, -1.2f, -0.2f, 0.2f, 1.76f, 1.92f, 0.04f);
	if (spy)
	{
		b.use(kTeam, true);
		b.loft({ rib(3.5f, -0.70f, 0.53f, 1.5f, 0.165f), rib(5.4f, -0.55f, 0.43f, 1.54f, 0.125f) });
	}
	b.hidden = wreck;
	put("PROP", "PROPELLER|CHASSIS");
	b.use(kSteel);
	b.turned({ -5.0f, 0.0f, 1.4f }, { -5.8f, 0.0f, 1.4f }, { { 0.0f, 0.24f }, { 0.6f, 0.22f }, { 1.0f, 0.04f } }, 12);
	const V3 x = b.ax, y = b.ay, z = b.az, o = b.origin;
	for (int i = 0; i < 4; ++i)
	{
		const float q = 1.5707963f * static_cast<float>(i) + 0.4f;
		b.origin = o + x * -5.4f + z * 1.4f;
		b.ay = y * std::cos(q) + z * std::sin(q);
		b.az = z * std::cos(q) - y * std::sin(q);
		b.ax = x;
		b.plaque({ 0.0f, 0.62f, 0.0f }, { -0.55f, 0.0f, 0.83f }, kLeft, 0.3f, 0.95f, 0.04f);
		b.plaque({ 0.0f, 0.62f, 0.0f }, { 0.55f, 0.0f, -0.83f }, kLeft, 0.3f, 0.95f, 0.04f);
	}
	b.level();
	b.hidden = false;
}
void scoutDrone(Builder &b) { glider(b, false); }
void spyDrone(Builder &b) { glider(b, true); }

// A dark arrowhead with its tips turned up.
void hellfireDrone(Builder &b)
{
	const Tint slate = { 0.36f, 0.385f, 0.375f, 0.45f, 0.1f, Painted };
	b.on("HULL", "CHASSIS");
	b.use(slate, true);
	auto rib = [](float y, float x0, float x1, float z, float t) { return Ring{ { x0, y, z }, { x0 + (x1 - x0) * 0.6f, y, z + t }, { x1, y, z }, { x0 + (x1 - x0) * 0.6f, y, z - t } }; };
	b.loft({ rib(0.4f, -3.0f, 4.4f, 0.2f, 0.42f), rib(3.4f, -3.6f, 1.1f, 0.05f, 0.26f), rib(6.2f, -4.2f, -2.0f, -0.12f, 0.1f) });
	b.loft({ rib(6.15f, -4.2f, -2.0f, -0.12f, 0.1f), [] { Ring r = { { -4.9f, 6.75f, 0.95f }, { -4.5f, 6.68f, 0.95f }, { -3.9f, 6.75f, 0.95f }, { -4.5f, 6.82f, 0.95f } }; return r; }() });
	b.use(slate);
	b.turned({ -3.4f, 0.0f, 0.35f }, { 4.9f, 0.0f, 0.2f }, { { 0.0f, 0.62f }, { 0.05f, 0.7f }, { 0.55f, 0.74f }, { 0.8f, 0.58f }, { 0.94f, 0.26f }, { 1.0f, 0.0f } }, 18, false);
	b.slab({ { -3.0f, 0.9f }, { -0.6f, 0.95f }, { -2.2f, 2.2f }, { -3.2f, 2.2f } }, -0.09f, 0.09f, 0.03f);
	b.use(kGlass);
	b.turned({ 1.7f, 0.0f, 0.62f }, { 3.9f, 0.0f, 0.44f }, { { 0.0f, 0.0f }, { 0.3f, 0.32f }, { 0.7f, 0.28f }, { 1.0f, 0.0f } }, 12, false);
	b.use({ 1.0f, 0.55f, 0.12f, 0.3f });
	b.turned({ -3.05f, 0.0f, 0.35f }, { -3.4f, 0.0f, 0.35f }, { { 1.0f, 0.6f }, { 0.2f, 0.45f }, { 0.0f, 0.0f } }, 16, false);
	b.use(slate, true);
	b.badge({ -1.6f, 2.0f, 0.36f }, kRight, kFore, 0.62f);
	b.use(kGunmetal, true); // what it fires
	b.rod({ -1.6f, 2.3f, -0.42f }, { 1.4f, 2.3f, -0.42f }, 0.16f, 8);
	b.on("TEAM", "HOUSECOLOR01|CHASSIS");
	b.use(kTeam, true);
	auto bar = [](float x, float y, float z) { return Ring{ { x - 0.28f, y, z - 0.05f }, { x - 0.28f, y, z + 0.06f }, { x + 0.28f, y, z + 0.04f }, { x + 0.28f, y, z - 0.05f } }; };
	b.loft({ bar(1.2f, 1.7f, 0.46f), bar(-2.3f, 5.2f, 0.16f) });
}

// ---- the Crusader -------------------------------------------------------------------------------

const float kWheelX[6] = { -2.2f, -1.3f, -0.4f, 0.5f, 1.4f, 2.3f };

void crusaderHull(Builder &b)
{
	// A narrow body, so that the tracks lie bare on both sides, seen from above too.
	b.on("HULL", "CHASSIS");
	b.use(kPlain);
	b.slab({ { -3.3f, 0.42f }, { 2.95f, 0.42f }, { 3.72f, 0.84f }, { 3.72f, 1.04f }, { -3.6f, 1.04f } }, -1.1f, 1.1f, 0.05f);
	b.slab({ { -3.0f, 1.03f }, { 3.7f, 1.03f }, { 3.78f, 1.09f }, { 1.95f, 1.4f }, { -3.0f, 1.4f } }, -1.27f, 1.27f, 0.05f);
	// The engine's housing: higher, wider, hanging over the back.
	b.slab({ { -3.95f, 0.86f }, { -2.2f, 1.04f }, { -1.95f, 1.5f }, { -3.86f, 1.5f } }, -1.5f, 1.5f, 0.06f);
	b.slab({ { -4.02f, 0.94f }, { -3.92f, 0.94f }, { -3.86f, 1.4f }, { -3.95f, 1.4f } }, -0.55f, 0.55f, 0.03f);
	// Bricks of extra armour in two rows on the front slope, the driver's hood between them.
	for (int row = 0; row < 2; ++row)
		for (int i = 0; i < 4; ++i)
		{
			if (row == 0 && (i == 1 || i == 2))
				continue;
			const float x0 = 2.06f + 0.78f * static_cast<float>(row), x1 = x0 + 0.7f, y0 = -1.2f + 0.605f * static_cast<float>(i);
			const float z0 = 1.385f - 0.169f * (x0 - 2.0f), z1 = 1.385f - 0.169f * (x1 - 2.0f);
			b.slab({ { x0, z0 - 0.03f }, { x1, z1 - 0.03f }, { x1, z1 + 0.075f }, { x0, z0 + 0.075f } }, y0, y0 + 0.57f, 0.03f);
		}
	b.plate({ { 1.86f, -0.44f }, { 2.72f, -0.34f }, { 2.72f, 0.34f }, { 1.86f, 0.44f } }, 1.2f, 1.47f, 0.04f, 0.05f);
	b.on("HULL", "CHASSIS");
	b.use(kPlain, true);
	// Boxes along the sides, a guard over each end of the track.
	b.box(0.62f, 1.66f, 1.22f, 1.46f, 1.08f, 1.35f, 0.035f);
	b.box(-0.5f, 0.54f, 1.22f, 1.46f, 1.08f, 1.35f, 0.035f);
	b.box(-1.62f, -0.58f, 1.22f, 1.46f, 1.08f, 1.35f, 0.035f);
	b.slab({ { 2.7f, 1.03f }, { 3.32f, 1.03f }, { 3.72f, 0.84f }, { 3.74f, 0.9f }, { 3.36f, 1.1f }, { 2.7f, 1.1f } }, 1.12f, 1.68f, 0.02f);

	// Grilles in the deck, exhausts, lamps, tow points, cable, tools.
	b.on("HULL", "CHASSIS");
	b.use(kGrille);
	b.box(-3.3f, -2.42f, -0.36f, 0.36f, 1.495f, 1.51f);
	b.tint = kSteel;
	for (int i = 0; i < 8; ++i)
		b.box(-3.26f + 0.107f * static_cast<float>(i), -3.215f + 0.107f * static_cast<float>(i), -0.34f, 0.34f, 1.508f, 1.54f);
	b.tint = kGlass;
	for (int i = -1; i <= 1; ++i)
		b.box(2.53f - 0.05f * std::fabs(static_cast<float>(i)), 2.64f - 0.05f * std::fabs(static_cast<float>(i)), 0.21f * static_cast<float>(i) - 0.08f, 0.21f * static_cast<float>(i) + 0.08f, 1.38f, 1.485f, 0.01f);
	b.on("HULL", "CHASSIS");
	b.use(kGrille, true);
	b.box(-3.5f, -2.36f, 0.62f, 1.1f, 1.495f, 1.51f);
	b.tint = kSteel;
	for (int i = 0; i < 5; ++i)
		b.box(-3.48f, -2.38f, 0.65f + 0.095f * static_cast<float>(i), 0.69f + 0.095f * static_cast<float>(i), 1.508f, 1.535f);
	b.tint = kGunmetal;
	b.turned({ -4.06f, 1.0f, 1.18f }, { -3.8f, 1.0f, 1.18f }, { { 0.0f, 0.13f }, { 1.0f, 0.15f } }, 10);
	b.tint = kSteel;
	b.box(3.68f, 3.86f, 0.62f, 0.74f, 0.66f, 0.84f, 0.02f);
	b.rod({ -1.5f, 1.12f, 1.42f }, { 1.5f, 1.16f, 1.42f }, 0.024f);
	b.tint = kGunmetal;
	b.box(3.12f, 3.36f, 1.2f, 1.5f, 1.08f, 1.26f, 0.02f);
	b.tint = kLamp;
	b.box(3.35f, 3.38f, 1.23f, 1.47f, 1.11f, 1.23f);
	b.tint = { 0.6f, 0.06f, 0.04f, 0.2f };
	b.box(-3.93f, -3.88f, 1.28f, 1.42f, 1.3f, 1.4f);

	// Large bare wheels: rubber tyre, dish, hub. Idler in front, sprocket behind.
	auto wheel = [&](float x, float z, float r, float y, bool sprocket) {
		b.on("HULL", "CHASSIS");
	b.use(kRubber, true);
		if (!sprocket)
			b.turned({ x, y - 0.42f, z }, { x, y, z }, { { 0.0f, r * 0.7f }, { 0.0f, r }, { 0.92f, r }, { 1.0f, r * 0.95f }, { 1.0f, r * 0.76f } }, 22, false);
		b.tint = sprocket ? kSteel : kDish;
		b.turned({ x, y - 0.42f, z }, { x, y, z }, { { 1.0f, r * (sprocket ? 0.98f : 0.77f) }, { 0.9f, r * 0.66f }, { 0.82f, r * 0.42f }, { 1.02f, r * 0.34f }, { 1.1f, r * 0.26f }, { 1.1f, 0.0f } }, sprocket ? 14 : 22, false);
	};
	for (float x : kWheelX)
		wheel(x, 0.43f, 0.38f, 1.68f, false);
	wheel(3.2f, 0.66f, 0.29f, 1.68f, false);
	wheel(-2.95f, 0.64f, 0.31f, 1.68f, true);

	// The team's piping: round the engine deck, down its corners, along the lip of the bow.
	b.on("HULL", "CHASSIS");
	b.use(kTeam);
	b.frame(-3.82f, -2.04f, -1.44f, 1.44f, 1.49f, 0.085f, 0.045f);
	b.slab({ { 3.66f, 1.075f }, { 3.8f, 1.05f }, { 3.81f, 1.11f }, { 3.67f, 1.145f } }, -1.24f, 1.24f, 0.012f);
	b.on("HULL", "CHASSIS");
	b.use(kTeam, true);
	b.slab({ { -3.97f, 0.9f }, { -3.88f, 0.9f }, { -3.8f, 1.52f }, { -3.89f, 1.52f } }, 1.39f, 1.515f, 0.012f);
}

void crusaderTurret(Builder &b)
{
	b.on("TURRET", "TURRET");
	b.use(kPlain);
	// The shell: undercut at the foot, widest a little above, drawn in to the roof.
	auto level = [](float z, float in, float nose) {
		const P2 half[6] = { { 1.55f + nose, 0.42f }, { 1.12f + nose * 0.6f, 1.12f }, { -0.45f, 1.4f }, { -1.75f, 1.3f }, { -2.42f, 1.02f }, { -2.5f, 0.6f } };
		Ring r;
		for (int i = 5; i >= 0; --i)
			r.push_back({ half[i].x * (1.0f - in * 0.35f), -half[i].y * (1.0f - in), z });
		for (int i = 0; i < 6; ++i)
			r.push_back({ half[i].x * (1.0f - in * 0.35f), half[i].y * (1.0f - in), z });
		return r;
	};
	b.loft({ level(1.42f, 0.16f, -0.25f), level(1.56f, 0.0f, 0.1f), level(1.62f, 0.0f, 0.1f), level(2.17f, 0.2f, -0.5f), level(2.23f, 0.24f, -0.56f) });
	b.on("TURRET", "TURRET");
	b.use(kPlain, true);
	// Two slabs of armour on each cheek, standing off the shell.
	auto wedge = [&](std::pair<float, float> a, std::pair<float, float> c) {
		const float dx = c.first - a.first, dy = c.second - a.second, l = std::sqrt(dx * dx + dy * dy);
		const float nx = dy / l * -1.0f, ny = dx / l;
		auto ring = [&](float out0, float out1, float z0, float z1, float t) {
			const std::pair<float, float> p = { a.first + dx * t, a.second + dy * t };
			return Ring{ { p.first - nx * out0, p.second - ny * out0, z0 }, { p.first - nx * 0.02f, p.second - ny * 0.02f, z0 - 0.02f },
				{ p.first + nx * 0.28f, p.second + ny * 0.28f, z1 }, { p.first - nx * out1, p.second - ny * out1, z1 - 0.03f } };
		};
		b.loft({ ring(0.24f, 0.0f, 1.56f, 2.13f, 0.03f), ring(0.30f, 0.04f, 1.55f, 2.16f, 0.07f), ring(0.30f, 0.04f, 1.55f, 2.16f, 0.93f), ring(0.24f, 0.0f, 1.56f, 2.13f, 0.97f) });
	};
	wedge({ 1.66f, 0.46f }, { 1.2f, 1.12f });
	wedge({ 1.14f, 1.14f }, { 0.8f, 1.21f });
	// The long round pods down its sides, banded, that give this side's tank its outline.
	b.turned({ -1.72f, 1.36f, 1.8f }, { 0.52f, 1.36f, 1.8f }, { { 0.0f, 0.13f }, { 0.04f, 0.22f }, { 0.2f, 0.22f }, { 0.205f, 0.245f }, { 0.25f, 0.245f }, { 0.255f, 0.22f },
		{ 0.7f, 0.22f }, { 0.705f, 0.245f }, { 0.75f, 0.245f }, { 0.755f, 0.22f }, { 0.93f, 0.22f }, { 1.0f, 0.12f } }, 18);
	b.box(-2.2f, -1.78f, 1.02f, 1.34f, 1.62f, 2.0f, 0.03f);

	// Roof: commander's cupola, the other hatch, the gunner's sight, the round-looking sight.
	b.on("TURRET", "TURRET");
	b.use(kPlain);
	b.turned({ -0.45f, -0.5f, 2.2f }, { -0.45f, -0.5f, 2.42f }, { { 0.0f, 0.46f }, { 0.75f, 0.44f }, { 1.0f, 0.35f } }, 20);
	b.turned({ -0.45f, -0.5f, 2.42f }, { -0.45f, -0.5f, 2.49f }, { { 0.0f, 0.28f }, { 0.7f, 0.27f }, { 1.0f, 0.2f } }, 12);
	b.turned({ -0.5f, 0.5f, 2.2f }, { -0.5f, 0.5f, 2.3f }, { { 0.0f, 0.38f }, { 0.7f, 0.37f }, { 1.0f, 0.3f } }, 14);
	b.box(0.1f, 0.5f, -0.78f, -0.36f, 2.18f, 2.5f, 0.045f);
	b.turned({ 0.2f, 0.5f, 2.2f }, { 0.2f, 0.5f, 2.6f }, { { 0.0f, 0.2f }, { 0.3f, 0.18f }, { 0.35f, 0.14f }, { 0.4f, 0.18f }, { 0.92f, 0.18f }, { 1.0f, 0.12f } }, 12);

	// The gun's mount, bare bronze between the pale plates.
	b.on("TURRET", "TURRET");
	b.use(kBronze);
	b.slab({ { 0.9f, 1.55f }, { 1.72f, 1.58f }, { 1.92f, 1.74f }, { 1.92f, 1.99f }, { 1.6f, 2.15f }, { 0.8f, 2.2f } }, -0.38f, 0.38f, 0.06f);
	b.turned({ 1.85f, 0.0f, 1.86f }, { 2.12f, 0.0f, 1.86f }, { { 0.0f, 0.27f }, { 0.7f, 0.25f }, { 1.0f, 0.18f } }, 14);
	b.tint = kGlass;
	b.slab({ { 0.495f, 2.26f }, { 0.515f, 2.26f }, { 0.515f, 2.45f }, { 0.495f, 2.45f } }, -0.72f, -0.42f, 0.0f);
	b.box(0.365f, 0.395f, 0.41f, 0.59f, 2.41f, 2.53f);
	for (int i = 0; i < 8; ++i)
	{
		const float a = 0.7854f * static_cast<float>(i) + 0.39f, x = -0.45f + 0.41f * std::cos(a), y = -0.5f + 0.41f * std::sin(a);
		b.turned({ x, y, 2.35f }, { x, y, 2.44f }, { { 0.0f, 0.075f }, { 1.0f, 0.06f } }, 4);
	}
	b.tint = kGunmetal; // the commander's machine gun
	b.rod({ -0.1f, -0.5f, 2.4f }, { -0.1f, -0.5f, 2.62f }, 0.055f);
	b.box(-0.38f, 0.18f, -0.57f, -0.43f, 2.6f, 2.75f, 0.015f);
	b.rod({ 0.16f, -0.5f, 2.68f }, { 1.05f, -0.5f, 2.68f }, 0.034f);
	b.box(-0.12f, 0.12f, -0.76f, -0.58f, 2.55f, 2.73f, 0.01f);
	b.on("TURRET", "TURRET");
	b.use(kGunmetal, true);
	for (int i = 0; i < 4; ++i) // smoke launchers behind the pods
	{
		const float x = -1.86f - 0.2f * static_cast<float>(i % 2), z = 2.0f + 0.12f * static_cast<float>(i / 2);
		b.rod({ x, 1.14f, z }, { x + 0.14f, 1.36f, z + 0.14f }, 0.06f, 7);
	}
	b.rod({ -2.3f, 0.9f, 2.1f }, { -2.42f, 0.93f, 3.2f }, 0.02f, 4);
	b.turned({ -2.3f, 0.9f, 2.05f }, { -2.3f, 0.9f, 2.28f }, { { 0.0f, 0.065f }, { 1.0f, 0.045f } }, 6);
	// The rack behind and what the crew carries in it.
	b.on("TURRET", "TURRET");
	b.use(kSteel);
	for (float z : { 1.68f, 2.02f })
	{
		b.rod({ -2.92f, -0.96f, z }, { -2.92f, 0.96f, z }, 0.026f, 4);
		b.use(b.tint, true);
		b.rod({ -2.3f, 1.0f, z }, { -2.92f, 0.96f, z }, 0.026f, 4);
		b.use(b.tint);
	}
	for (int i = 0; i < 5; ++i)
		b.rod({ -2.92f, -0.96f + 0.48f * static_cast<float>(i), 1.64f }, { -2.92f, -0.96f + 0.48f * static_cast<float>(i), 2.04f }, 0.024f, 4);
	b.box(-2.9f, -2.4f, -0.94f, 0.94f, 1.6f, 1.64f);
	b.tint = kCanvas;
	b.turned({ -2.7f, -0.86f, 1.84f }, { -2.7f, 0.1f, 1.84f }, { { 0.0f, 0.12f }, { 0.05f, 0.18f }, { 0.95f, 0.18f }, { 1.0f, 0.12f } }, 10);
	b.tint = { 0.40f, 0.42f, 0.30f, 0.6f, 0.0f, Painted };
	b.box(-2.88f, -2.5f, 0.18f, 0.88f, 1.64f, 1.98f, 0.035f);

	// The team's: a whole plate of the roof, and the line round the turret's face behind the gun.
	b.on("TURRET", "TURRET");
	b.use(kTeam);
	b.box(-1.98f, -1.2f, -0.6f, 0.6f, 2.19f, 2.285f, 0.035f);
	auto rib = [](float x, float out) {
		return Ring{ { x, -1.235f - out, 1.52f }, { x, 1.235f + out, 1.52f }, { x, 1.235f + out, 1.64f }, { x - 0.05f, 0.955f + out, 2.235f + out }, { x - 0.05f, -0.955f - out, 2.235f + out }, { x, -1.235f - out, 1.64f } };
	};
	b.loft({ rib(0.6f, 0.0f), rib(0.62f, 0.022f), rib(0.71f, 0.022f), rib(0.73f, 0.0f) });
	// Its badge: a white star on black, on the second hatch.
	b.on("TURRET", "TURRET");
	b.use({ 0.07f, 0.07f, 0.08f, 0.45f });
	b.turned({ -0.5f, 0.5f, 2.3f }, { -0.5f, 0.5f, 2.32f }, { { 0.0f, 0.27f }, { 1.0f, 0.26f } }, 14);
	b.tint = kWhite;
	b.star(-0.5f, 0.5f, 2.332f, 0.23f);
}

void crusaderGun(Builder &b, bool burnt)
{
	const float drop = burnt ? -0.55f : 0.0f;
	const V3 a = { 1.6f, 0.0f, 1.86f }, m = { 5.6f, 0.0f, 1.86f + drop };
	auto at = [&](float t) { return a + (m - a) * t; };
	b.on("BARREL", "BARREL01|TURRET");
	b.use(kPlain);
	b.turned(a, m, { { 0.0f, 0.2f }, { 0.12f, 0.19f }, { 0.14f, 0.145f }, { 0.3f, 0.14f }, { 0.305f, 0.158f }, { 0.325f, 0.158f }, { 0.33f, 0.135f },
		{ 0.46f, 0.13f }, { 0.48f, 0.19f }, { 0.60f, 0.185f }, { 0.62f, 0.125f }, { 0.76f, 0.12f }, { 0.765f, 0.138f }, { 0.785f, 0.138f }, { 0.79f, 0.115f }, { 0.89f, 0.11f } }, 20, false);
	// The muzzle brake is the team's.
	b.on("BARREL", "BARREL01|TURRET");
	b.use(kTeam);
	b.turned(a, m, { { 0.875f, 0.11f }, { 0.88f, 0.2f }, { 0.915f, 0.21f }, { 0.92f, 0.15f }, { 0.94f, 0.15f }, { 0.945f, 0.215f }, { 0.985f, 0.215f }, { 1.0f, 0.18f } }, 20, false);
	b.on("BARREL", "BARREL01|TURRET");
	b.use(kBore);
	b.turned(a, m, { { 1.0f, 0.18f }, { 1.0f, 0.085f }, { 0.985f, 0.08f }, { 0.985f, 0.0f } }, 20, false);
	b.turned(at(0.919f), at(0.941f), { { 0.0f, 0.153f }, { 1.0f, 0.153f } }, 20, false);
}

// The laser: a squat, finned housing in place of the barrel, its lens deep in a team-coloured rim.
void crusaderLaser(Builder &b, bool burnt)
{
	const float drop = burnt ? -0.35f : 0.0f;
	const V3 a = { 1.6f, 0.0f, 1.86f }, m = { 5.6f, 0.0f, 1.86f + drop };
	b.on("BARREL", "BARREL01|TURRET");
	b.use(kPlain);
	b.turned(a, m, { { 0.0f, 0.24f }, { 0.1f, 0.30f }, { 0.36f, 0.30f }, { 0.40f, 0.25f } }, 20, false);
	b.on("BARREL", "BARREL01|TURRET");
	b.use(kGunmetal);
	Line fins = { { 0.38f, 0.2f } };
	for (int i = 0; i < 6; ++i)
	{
		const float t = 0.42f + 0.055f * static_cast<float>(i);
		fins.insert(fins.end(), { { t, 0.2f }, { t + 0.004f, 0.31f }, { t + 0.026f, 0.31f }, { t + 0.03f, 0.2f } });
	}
	fins.push_back({ 0.76f, 0.2f });
	b.turned(a, m, fins, 20, false);
	b.on("BARREL", "BARREL01|TURRET");
	b.use(kSteel, true);
	b.rod(a + (m - a) * 0.12f + V3{ 0.0f, 0.24f, 0.2f }, a + (m - a) * 0.86f + V3{ 0.0f, 0.2f, 0.16f }, 0.04f, 8);
	b.on("BARREL", "BARREL01|TURRET");
	b.use(kPlain);
	b.turned(a, m, { { 0.75f, 0.24f }, { 0.77f, 0.29f }, { 0.88f, 0.29f }, { 0.89f, 0.27f } }, 20, false);
	b.on("BARREL", "BARREL01|TURRET");
	b.use(kTeam);
	b.turned(a, m, { { 0.88f, 0.27f }, { 0.89f, 0.33f }, { 0.985f, 0.33f }, { 1.0f, 0.30f }, { 1.0f, 0.24f } }, 20, false);
	b.on("BARREL", "BARREL01|TURRET");
	b.use(kBore);
	b.turned(a, m, { { 1.0f, 0.24f }, { 0.95f, 0.2f } }, 20, false);
	b.on("BARREL", "BARREL01|TURRET");
	b.use(burnt ? kBore : kLens);
	b.turned(a, m, { { 0.95f, 0.2f }, { 0.965f, 0.12f }, { 0.97f, 0.0f } }, 20, false);
}

// The tank these were drawn as is 7.9 metres long; the game's has other proportions.
struct Stance { float deck, turret, roof, turretRear, turretFront, turretHalfWidth, muzzle, gun; };
void crusader(Builder &b, const Stance &s, bool laser)
{
	b.metre = 1.0f;
	b.plates = 0.62f;
	b.fit = [&b, s, laser](V3 p) {
		const float sx = 29.0f / 7.9f, sy = 8.62f / 1.83f;
		const char *name = b.parts[static_cast<size_t>(b.part)].name;
		if (name[0] == 'H' || std::string_view(name).starts_with("TREADS"))
			return V3{ -0.8f + p.x * sx, p.y * sy, p.z * s.deck / 1.4f };
		// The turret between deck and roof, round its ring; the gun out to where the muzzle was.
		if (name[0] == 'B')
		{
			// (as long as its mount is where that covers it, so the shade there stays covered)
			const float r = (sx + sy) * (laser ? 0.42f : 0.5f), along = (s.turretFront - s.turret) / 2.0f, out = s.turret + 2.45f * along;
			return V3{ p.x < 2.45f ? s.turret + p.x * along : out + (p.x - 2.45f) * (s.muzzle - out) / 3.15f, p.y * r, s.gun + (p.z - 1.86f) * r };
		}
		return V3{ s.turret + p.x * (p.x > 0.0f ? (s.turretFront - s.turret) / 2.0f : (s.turret - s.turretRear) / 2.6f), p.y * s.turretHalfWidth / 1.55f, s.deck + (p.z - 1.4f) * (s.roof - s.deck) / 0.86f };
	};
	b.smokes({ -4.05f, 1.0f, 1.2f }, 0.42f);
	b.smokes({ -4.05f, -1.0f, 1.2f }, 0.42f);
	crusaderHull(b);
	crusaderTurret(b);
	if (laser)
		crusaderLaser(b, b.wear == Burnt);
	else
		crusaderGun(b, b.wear == Burnt);
	Line way;
	Builder::arc(way, 2.3f, 0.43f, 0.435f, 270.0f, 300.0f, 2);
	Builder::arc(way, 3.2f, 0.66f, 0.345f, 310.0f, 450.0f, 8);
	for (int i = 0; i <= 4; ++i)
		way.push_back({ 2.3f - static_cast<float>(i) * 1.15f, 0.99f - ((i & 1) ? 0.03f : 0.0f) });
	Builder::arc(way, -2.95f, 0.64f, 0.365f, 90.0f, 232.0f, 8);
	Builder::arc(way, -2.2f, 0.43f, 0.435f, 240.0f, 270.0f, 2);
	b.tracks(way, 1.13f, 1.69f, 0.075f);
}
void crusaderTank(Builder &b) { crusader(b, { 6.4f, 0.5f, 10.6f, -8.6f, 8.0f, 7.2f, 29.1f, 8.65f }, false); }
void laserTank(Builder &b) { crusader(b, { 6.9f, -2.0f, 12.7f, -11.2f, 5.6f, 7.2f, 10.6f, 10.0f }, true); }
}

const std::vector<Design> &designsUSA()
{
	static const std::vector<Design> s_all = {
		bright(1.76f, { "avleopard", {}, { "avleopard_d" }, { "avleopard_d1" }, crusaderTank }),
		bright(1.41f, { "avlasertnk", {}, { "avlasertnk_d" }, { "avlasertnk_d1" }, laserTank }),
		bright(1.63f, { "avpaladin", {}, { "avpaladin_d" }, { "avpaladin_d1" }, paladin }),
		bright(2.11f, { "avhummer", {}, { "avhummer_d" }, { "avhummer_d1" }, humveeGun }),
		bright(2.20f, { "avambulance", {}, { "avambulance_d" }, { "avambulance_d1" }, humveeAmbulance }),
		bright(2.33f, { "avavnger", {}, { "avavnger_d" }, { "avavnger_d1" }, avenger }),
		bright(1.79f, { "avavnger_g", {}, { "avavnger_gd" }, {}, avengerTurret }),
		bright(1.26f, { "avtomahawk", {}, { "avtomahawk_d" }, { "avtomahawk_d1" }, tomahawk }),
		bright(1.37f, { "avthundrblt", {}, { "avthundrblt_d" }, { "avthundrblt_d1" }, microwave }),
		bright(1.77f, { "avconstdoz_a", { "avconstdoz" }, { "avconstdoz_ad" }, { "avconstdoz_d1" }, dozer }),
		bright(2.57f, { "avsentry", {}, { "avsentry_d" }, { "avsentry_d1" }, sentry }),
		bright(1.38f, { "avbattledr", {}, { "avbattledr_d" }, { "avbattledr_d1" }, battleDrone, true }),
		bright(1.28f, { "avscoutdr", {}, { "avscoutdr_d" }, { "avscoutdr_d1" }, scoutDrone, true }),
		bright(1.33f, { "avspydrone", {}, {}, {}, spyDrone, true }),
		bright(1.84f, { "avguarddr", {}, { "avguarddr_d" }, {}, guardianDrone }),
		bright(1.58f, { "avrepairdr", {}, { "avrepairdr_d" }, {}, repairDrone }),
		bright(2.21f, { "avpowtruck", {}, { "avpowtruck_d" }, {}, prisonTruck }),
		bright(1.45f, { "avhelldrone", {}, { "avhelldrone_d" }, {}, hellfireDrone, true }),
	};
	return s_all;
}

}
}
}
