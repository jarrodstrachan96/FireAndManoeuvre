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

// FILE: FamModelsNeutralTowns.cpp //////////////////////////////////////////////////
// Fire & Manoeuvre: the towns' buildings; see FamModel.h.
/////////////////////////////////////////////////////////////////////////////////

// GeneralsX @feature Jarrod Strachan 23/12/2026 New models: the towns' buildings.
#include "FamModelKitTowns.h"

namespace GeneralsX
{
namespace Graphics
{
namespace FamModel
{
namespace
{
// ---- The buildings ----

// A shop on a corner with three floors above it: cream walls between two ledges, striped awnings, a sign on the roof.
void cornerStore(Builder &b)
{
	begin(b);
	b.gives(32.0f, 30.0f, 20.0f);
	b.gives(-31.0f, -29.0f, 18.0f);
	b.gives(-4.0f, 32.0f, 14.0f);
	const float x0 = -21.0f, x1 = 24.1f, y0 = -21.4f, y1 = 23.9f;
	const Line plan = rect(x0, x1, y0, y1);
	const Tint below = { 0.40f, 0.345f, 0.27f, 0.9f, 0.0f, Concrete }, wall = { 0.56f, 0.49f, 0.385f, 0.88f, 0.0f, Concrete }, pale = { 0.72f, 0.68f, 0.60f, 0.85f, 0.0f, Concrete }, granite = { 0.33f, 0.25f, 0.24f, 0.85f, 0.0f, Concrete };
	b.tint = granite;
	b.loft({ flat(grown(plan, 0.8f), -0.3f), flat(grown(plan, 0.8f), 1.5f), flat(plan, 1.9f) }, false, false);
	b.tint = below;
	b.loft({ flat(plan, -0.3f), flat(plan, 11.0f) }, false, false);
	b.tint = granite;
	b.loft({ flat(plan, 10.6f), flat(grown(plan, 1.8f), 11.1f), flat(grown(plan, 2.2f), 15.3f) }, false, false);
	b.tint = kCream;
	b.loft({ flat(grown(plan, 2.2f), 15.2f), flat(grown(plan, 2.8f), 15.3f), flat(grown(plan, 2.8f), 16.1f), flat(plan, 16.6f) }, false, false);
	b.tint = wall;
	b.loft({ flat(plan, 16.0f), flat(plan, 46.5f) }, false, false);
	b.tint = pale; // pillars at the corners and between the windows
	for (float x : { x0, x1 })
		for (float y : { y0, y1 })
			b.box(x - (x > 0.0f ? 3.0f : 0.9f), x + (x > 0.0f ? 0.9f : 3.0f), y - (y > 0.0f ? 3.0f : 0.9f), y + (y > 0.0f ? 0.9f : 3.0f), 16.3f, 46.0f);
	b.tint = wall;
	for (float z : { 26.4f, 37.4f })
		b.loft({ flat(plan, z - 0.7f), flat(grown(plan, 0.45f), z - 0.6f), flat(grown(plan, 0.45f), z + 0.6f), flat(plan, z + 0.7f) }, false, false);
	for (int i = 0; i < 4; ++i)
	{
		const WallSide s = sideOf(static_cast<Facing>(i), x0, x1, y0, y1);
		b.tint = pale;
		b.plaque(s.at(s.width * 0.5f, 31.2f), s.right, kUp, 4.4f, 29.8f, 0.9f);
		const Spots at = grid({ 12.0f, s.width - 12.0f }, { 21.3f, 32.0f, 42.0f });
		glaze(b, s, at, { 13.4f, 6.4f, 0, 0 }, i == 0 ? 0x2bu : i == 1 ? 0x36u : i == 2 ? 0x15u : 0x3au);
		put(b, s, at);
		b.tint = kBlind; // the large pane between two casements
		sheet(b, s.at(at[0].x, at[0].y - 0.2f, 0.36f), s.right, kUp, 7.4f, 5.2f);
		b.tint = kBlackFrame;
		for (float k : { -1.0f, 1.0f })
		{
			b.plaque(s.at(at[0].x + 4.0f * k, at[0].y, 0.3f), s.right, kUp, 0.5f, 6.4f, 0.28f);
			b.plaque(s.at(at[0].x + 5.4f * k, at[0].y + 0.9f, 0.3f), s.right, kUp, 2.5f, 0.4f, 0.24f);
		}
		nailed(b, s, at, 13.4f, 6.4f, i & 1 ? 0x25u : 0x1au);
		b.use(kBlackFrame);
		repeat(b, s.right * (s.width * 0.5f), 2);
		b.plaque(s.at(s.width * 0.25f, 53.8f, 0.3f), s.right, kUp, 14.0f, 0.9f, 0.12f);
		b.tint = { 0.40f, 0.33f, 0.25f, 0.8f, 0.0f, Plaster };
		b.stamps.clear();
		for (int k = 0; k < 10; ++k)
			b.stamps.push_back({ b.part, s.right * (2.9f * static_cast<float>(k) + (k > 4 ? s.width * 0.5f - 14.5f : 0.0f)) });
		b.plaque(s.at(s.width * 0.25f - 5.8f, 51.0f, 0.3f), s.right, kUp, { { -0.85f, 0.0f }, { 0.0f, -0.85f }, { 0.85f, 0.0f }, { 0.0f, 0.85f } }, 0.22f);
		b.use(pale);
	}
	b.tint = kCream; // the cornice, and the wall round the roof
	b.loft({ flat(plan, 45.6f), flat(grown(plan, 1.7f), 46.1f), flat(grown(plan, 3.2f), 46.7f), flat(grown(plan, 3.4f), 47.7f), flat(grown(plan, 0.3f), 48.3f) }, false, false);
	walled(b, grown(plan, 0.3f), 48.0f, 56.6f, pale, kBrownRoof, kCream, 1.5f, 1.4f);

	// At the street: windows of the shop, doors, awnings over the back and the right.
	const WallSide front = sideOf(Front, x0, x1, y0, y1), left = sideOf(Left, x0, x1, y0, y1), back = sideOf(Back, x0, x1, y0, y1), right = sideOf(Right, x0, x1, y0, y1);
	const Tint brownDoor = { 0.36f, 0.16f, 0.09f, 0.6f, 0.0f, Wood };
	const V3 warm = { 1.0f, 0.84f, 0.42f };
	shop(b, left, 4.0f, 20.0f, 2.2f, 10.2f, 4, -1, kBlackFrame, warm);
	shop(b, left, 25.0f, 41.0f, 2.2f, 10.2f, 4, 1, kBlackFrame, warm);
	glaze(b, front, { { 7.6f, 6.6f } }, { 8.0f, 5.6f, 2, 0 });
	glaze(b, front, { { 34.6f, 6.6f } }, { 13.4f, 6.0f, 3, 0 });
	door(b, front.at(20.6f, 0.0f), front.right, 6.4f, 9.0f, brownDoor);
	shop(b, back, 11.0f, 27.0f, 1.8f, 9.6f, 4, 2, kBlackFrame, warm);
	glaze(b, back, { { 6.0f, 6.6f }, { 36.0f, 6.6f } }, { 6.0f, 5.6f, 1, 0 });
	shop(b, right, 4.0f, 21.0f, 1.8f, 9.6f, 4, 3, kBlackFrame, warm);
	shop(b, right, 24.0f, 41.0f, 1.8f, 9.6f, 4, 0, kBlackFrame, warm);
	const Tint cloth = { 0.76f, 0.73f, 0.66f, 0.92f }, wine = { 0.44f, 0.15f, 0.185f, 0.92f }, ochre = { 0.47f, 0.34f, 0.155f, 0.92f };
	canopy(b, back, 10.5f, 27.5f, sloping(14.6f, 5.4f, 7.7f, 2.0f), 11, wine, cloth);
	canopy(b, right, 3.6f, 21.4f, sloping(14.6f, 5.4f, 7.7f, 2.0f), 11, ochre, cloth);
	canopy(b, right, 23.8f, 41.4f, sloping(14.6f, 5.4f, 7.7f, 2.0f), 11, wine, cloth);
	hungOut(b, { 29.0f, -3.4f, 18.6f }, kFore, { 4.6f, 4.0f, { 0.52f, 0.25f, 0.12f, 0.6f, 0.0f, Plaster }, { 0.68f, 0.58f, 0.40f, 0.6f, 0.0f, Plaster }, { 0.84f, 0.80f, 0.66f, 0.6f }, "WZ", Lantern, 0.3f });
	hungOut(b, { -24.0f, 25.4f, 8.6f }, kAft, { 4.2f, 2.6f, { 0.55f, 0.53f, 0.42f, 0.6f, 0.0f, Plaster }, kScaffold, { 0.16f, 0.15f, 0.12f, 0.6f }, "TC", Dead, 0.25f });

	// On the roof.
	fans(b, { 18.4f, 10.6f, 55.0f }, kAft, 2, 6.8f, 4.6f, kGreyCase);
	duct(b, { 11.0f, 4.0f, 55.0f }, { 11.0f, -6.0f, 55.0f }, 4.2f, 3.0f, { 0.36f, 0.32f, 0.27f, 0.5f, 0.2f, Sheet });
	{
		const Tint brown = { 0.15f, 0.095f, 0.08f, 0.7f, 0.0f, Plaster }, bone = { 0.70f, 0.64f, 0.52f, 0.6f };
		board(b, { 1.2f, -20.6f, 58.6f }, kFore, kUp, { 35.0f, 7.2f, brown, { 0.34f, 0.22f, 0.15f, 0.7f, 0.0f, Plaster }, bone, "WBZTOWX", Lantern, 0.7f });
		b.tint = brown;
		b.plaque({ 1.2f, -20.6f, 58.6f }, kAft, kUp, 35.0f, 7.2f, 0.4f);
		b.tint = kIron;
		for (float x : { -12.0f, 1.2f, 14.4f })
			bar(b, { x, -20.4f, 61.0f }, { x, -15.4f, 55.2f }, 0.26f);
	}
	b.tint = { 0.34f, 0.29f, 0.25f, 0.6f, 0.3f, Plaster, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f }; // gutters along two sides
	for (float x : { x0 - 1.0f, x1 + 1.0f })
	{
		b.turned({ x, y0 + 0.4f, 54.6f }, { x, y1 - 0.4f, 54.6f }, { { 0.0f, 0.85f }, { 1.0f, 0.85f } }, 8);
		for (float y : { y0 + 2.0f, y1 - 2.0f })
			b.turned({ x, y, 54.6f }, { x, y, 48.0f }, { { 0.0f, 0.55f }, { 1.0f, 0.55f } }, 6, false);
	}
	const float vx = -7.9f, vy = -10.7f; // the wind turns the ventilator's head
	b.tint = kGreyCase;
	b.turned({ vx, vy, 54.8f }, { vx, vy, 59.4f }, { { 0.0f, 2.6f }, { 0.16f, 2.6f }, { 0.2f, 1.9f }, { 1.0f, 1.9f } }, 10);
	{
		const Aside aside(b);
		if (b.wear == Whole || b.polys)
			b.on("SPIN", "SPIN");
		b.tint = kBore;
		b.turned({ vx, vy, 59.0f }, { vx, vy, 64.0f }, { { 0.0f, 1.8f }, { 0.35f, 2.7f }, { 0.65f, 2.6f }, { 1.0f, 1.0f } }, 10, false);
		b.tint = { 0.62f, 0.62f, 0.60f, 0.45f, 0.3f, Smooth };
		const float r[4] = { 2.2f, 3.35f, 3.2f, 1.5f }, z[4] = { 59.1f, 60.7f, 62.4f, 63.8f };
		for (int i = 0; i < 12; ++i)
		{
			++b.shape;
			auto p = [&](int k, float t) { const float a = 0.5235988f * static_cast<float>(i) + t + 0.12f * static_cast<float>(k); return V3{ vx + r[k] * std::cos(a), vy + r[k] * std::sin(a), z[k] }; };
			for (int k = 0; k < 3; ++k)
				b.face({ p(k, 0.0f), p(k, 0.27f), p(k + 1, 0.27f), p(k + 1, 0.0f) });
		}
		b.turned({ vx, vy, 63.6f }, { vx, vy, 64.4f }, { { 0.0f, 1.9f }, { 0.6f, 1.6f }, { 1.0f, 0.3f } }, 10);
	}

	teamBand(b, grown(plan, 0.7f), 54.9f, 1.9f, 1.8f);
	coils(b, ringOf(grown(plan, 2.4f), 47.6f));
	coils(b, { { x1 + 3.4f, y0, 0.2f }, { x1 + 3.4f, y1 + 3.0f, 0.2f }, { x0, y1 + 3.0f, 0.2f } });
	coils(b, { { x0 - 2.6f, y1, 0.2f }, { x0 - 2.6f, y0, 0.2f } });
	sandbags(b, { -13.0f, 20.0f, 55.0f }, { 18.0f, 20.0f, 55.0f });
	sandbags(b, { -17.6f, -8.0f, 55.0f }, { -17.6f, 13.0f, 55.0f });
	sandbags(b, { -3.0f, -17.0f, 55.0f }, { 19.0f, -17.0f, 55.0f });
	sandbags(b, { -14.0f, y0 - 3.6f, 0.0f }, { 16.0f, y0 - 3.6f, 0.0f });
	nailed(b, front, { { 7.6f, 6.6f }, { 34.6f, 6.6f } }, 10.0f, 6.0f);
	nailed(b, left, { { 12.0f, 6.6f }, { 33.0f, 6.6f } }, 15.0f, 7.6f);
	flagOfTheirs(b, { 11.4f, 3.2f, 57.2f });
}

// A tower of flats: ribbons of concrete with trays at the corners, deep shaded balconies, a tall strip of the owner's colour up each side.
void highrise(Builder &b)
{
	begin(b);
	b.gives(30.0f, 39.0f, 22.0f);
	b.gives(-29.0f, -38.0f, 20.0f);
	b.gives(29.0f, -10.0f, 15.0f);
	const float x = 21.7f, y = 30.8f, dx = 17.6f, dy = 26.6f;
	const Line plan = rect(-x, x, -y, y), core = rect(-dx, dx, -dy, dy);
	const Tint dirty = { 0.55f, 0.505f, 0.435f, 0.9f, 0.0f, Concrete }, white = { 0.66f, 0.64f, 0.60f, 0.88f, 0.0f, Concrete }, shade = { 0.15f, 0.15f, 0.16f, 0.9f, 0.0f, Plaster }, glass = { 0.45f, 0.51f, 0.60f, 0.12f };
	b.tint = shade;
	b.loft({ flat(core, 11.0f), flat(core, 71.0f) }, false, false);
	const float slabs[5] = { 12.2f, 23.8f, 35.3f, 46.9f, 58.5f };
	for (int i = 0; i < 5; ++i) // floor over floor
	{
		const float z = slabs[i];
		b.tint = i > 2 ? dirty : white;
		b.loft({ flat(grown(plan, -4.0f), z), flat(plan, z), flat(plan, z + 5.2f), flat(grown(plan, -0.8f), z + 5.2f), flat(grown(plan, -0.8f), z + 0.8f), flat(grown(plan, -4.4f), z + 0.8f) }, false, false);
	}
	const WallSide side[4] = { sideOf(Front, -x, x, -y, y), sideOf(Left, -x, x, -y, y), sideOf(Back, -x, x, -y, y), sideOf(Right, -x, x, -y, y) };
	const WallSide deep[4] = { sideOf(Front, -dx, dx, -dy, dy), sideOf(Left, -dx, dx, -dy, dy), sideOf(Back, -dx, dx, -dy, dy), sideOf(Right, -dx, dx, -dy, dy) };
	const float tall = 6.5f;
	for (float sx : { -1.0f, 1.0f }) // the glazed rooms at the corners, one drawn, five floors of it
		for (float sy : { -1.0f, 1.0f })
		{
			repeat(b, { 0.0f, 0.0f, 11.575f }, 5);
			b.tint = glass;
			const float ax = sx > 0.0f ? x - 8.2f : -x + 0.3f, bx = sx > 0.0f ? x - 0.3f : -x + 8.2f, ay = sy > 0.0f ? y - 9.4f : -y + 0.3f, by = sy > 0.0f ? y - 0.3f : -y + 9.4f;
			b.loft({ rectAt(ax, bx, ay, by, 17.0f), rectAt(ax, bx, ay, by, 17.4f + tall) }, false, false);
			b.tint = kWhiteFrame;
			const WallSide f = side[sx > 0.0f ? 0 : 2], g = side[sy > 0.0f ? 1 : 3];
			for (float k : { 0.45f, 4.6f, 9.1f })
				b.plaque({ f.at(0.0f, 0.0f).x - f.out().x * 0.3f, sy * (y - k), 20.6f }, f.right, kUp, 0.5f, 6.35f, 0.25f);
			for (float k : { 0.45f, 4.1f, 7.9f })
				b.plaque({ sx * (x - k), g.at(0.0f, 0.0f).y - g.out().y * 0.3f, 20.6f }, g.right, kUp, 0.5f, 6.35f, 0.25f);
			b.use(glass);
			for (int i = 0; i < 5; ++i)
				if ((i * 3 + (sx > 0.0f ? 1 : 0) + (sy > 0.0f ? 2 : 0)) % 4 != 0)
				{
					const float z = slabs[i] + 5.2f + tall * 0.5f;
					lit(b, { f.at(0.0f, 0.0f).x - f.out().x * 0.28f, sy * (y - 4.9f), z }, f.right, kUp, 8.0f, tall * 0.92f);
					lit(b, { sx * (x - 4.3f), g.at(0.0f, 0.0f).y - g.out().y * 0.28f, z }, g.right, kUp, 6.8f, tall * 0.92f);
				}
		}
	for (int i = 0; i < 4; ++i) // behind the balconies: doors, washing; a rail of glass
	{
		const WallSide s = side[i], d = deep[i];
		const float w = s.width, m = d.width * 0.5f, open = (i & 1) ? 16.4f - 8.4f : 21.0f - 9.6f + 0.6f;
		const Spots doors = grid({ m - open * 0.62f - 3.2f, m + open * 0.62f + 3.2f }, { 20.6f, 32.2f, 43.7f, 55.3f, 66.9f });
		glaze(b, d, doors, { open * 0.62f, 5.8f, 1, 0, kWhiteFrame, kPane, 0.0f }, i & 1 ? 0x2d3u : 0x1b6u, 0x155u);
		b.tint = { 0.30f, 0.36f, 0.42f, 0.13f };
		const Spots rail = grid({ w * 0.5f }, { 18.4f, 30.0f, 41.5f, 53.1f, 64.7f });
		put(b, s, rail);
		b.plaque(s.at(rail[0].x, rail[0].y, -0.7f), s.right, kUp, w - ((i & 1) ? 17.0f : 19.4f), 2.0f, 0.2f);
		b.tint = kSteel;
		const bool hidden = b.hidden;
		b.hidden = hidden || b.wear != Whole; // (its handrail goes with the first hit)
		b.plaque(s.at(rail[0].x, rail[0].y + 1.1f, -0.8f), s.right, kUp, w - ((i & 1) ? 17.0f : 19.4f), 0.3f, 0.4f);
		b.hidden = hidden;
		b.use(white);
		aircons(b, s, { { w * 0.5f - 7.6f, 27.0f }, { w * 0.5f + 8.0f, 38.4f }, { w * 0.5f - 8.6f, 50.0f }, { w * 0.5f + 6.8f, 61.4f } });
		for (int k = 0; k < 2; ++k)
			washing(b, s.at(w * 0.5f + (((i + k) & 1) ? 5.0f : -11.2f), k ? 46.4f : 58.0f, -1.4f), s.at(w * 0.5f + (((i + k) & 1) ? 11.2f : -5.0f), k ? 46.4f : 58.0f, -1.4f), 4);
		// The street: shutters and shops behind the pillars.
		b.tint = { 0.22f, 0.20f, 0.17f, 0.9f, 0.0f, Concrete };
		b.plaque(s.at(w * 0.5f, 5.9f, -1.5f), s.right, kUp, w - 3.0f, 12.4f, 0.4f);
		WallSide inner = s;
		inner.from = s.at(0.0f, 0.0f, -1.1f);
		const float half = w * 0.5f - 5.6f;
		shop(b, inner, 2.4f, 2.4f + half * 0.62f, 0.6f, 9.6f, 3, 1, { 0.42f, 0.33f, 0.12f, 0.6f, 0.0f, Plaster });
		shop(b, inner, w - 2.4f - half * 0.62f, w - 2.4f, 0.6f, 9.6f, 3, 0, { 0.42f, 0.33f, 0.12f, 0.6f, 0.0f, Plaster });
		shutter(b, inner.at(2.4f + half * 0.82f, 0.0f), s.right, half * 0.32f, 9.0f, { 0.36f, 0.37f, 0.34f, 0.6f, 0.0f, Plaster, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f });
		shutter(b, inner.at(w - 2.4f - half * 0.82f, 0.0f), s.right, half * 0.32f, 9.0f, { 0.44f, 0.30f, 0.14f, 0.6f, 0.0f, Plaster, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f });
		nailed(b, inner, { { 2.4f + half * 0.31f, 5.4f }, { w - 2.4f - half * 0.31f, 5.4f } }, half * 0.6f, 7.0f);
		nailed(b, s, grid({ 4.8f, w - 4.8f }, { 20.8f, 32.4f, 43.8f, 55.4f, 67.0f }), 5.0f, 5.4f, i & 1 ? 0x2d6u : 0x33au);
	}
	b.tint = white;
	for (float sx : { -1.0f, 1.0f })
		for (float sy : { -1.0f, 1.0f })
		{
			b.box(sx * x - (sx > 0.0f ? 2.2f : 0.0f), sx * x + (sx > 0.0f ? 0.0f : 2.2f), sy * y - (sy > 0.0f ? 2.2f : 0.0f), sy * y + (sy > 0.0f ? 0.0f : 2.2f), 0.0f, 12.6f);
			for (float z : { 11.8f, 35.0f, 58.2f }) // trays round the corners
			{
				const float ax = sx > 0.0f ? 11.6f : -26.8f, ay = sy > 0.0f ? 13.0f : -36.0f;
				tray(b, rect(ax, ax + 15.2f, ay, ay + 23.0f), z, 5.6f, z > 50.0f ? dirty : white, kGravel, 0.9f, 0.3f);
			}
		}
	// Pots with green in some of the trays.
	const Tint pot = { 0.40f, 0.23f, 0.16f, 0.8f }, leaf = { 0.17f, 0.22f, 0.12f, 0.95f, 0.0f, Earth };
	for (P2 p : { P2{ 24.4f, 17.0f }, P2{ 24.4f, 33.0f }, P2{ 14.6f, 33.6f }, P2{ -24.4f, -20.0f }, P2{ -15.0f, -33.4f } })
	{
		b.use(pot);
		b.stamps = { { b.part }, { b.part, { 0.0f, 0.0f, 23.2f } } };
		b.turned({ p.x, p.y, 12.6f }, { p.x, p.y, 15.2f }, { { 0.0f, 0.9f }, { 1.0f, 1.3f } }, 6);
		b.tint = leaf;
		b.turned({ p.x, p.y, 15.0f }, { p.x, p.y, 19.4f }, { { 0.0f, 0.8f }, { 0.3f, 1.9f }, { 0.7f, 1.6f }, { 1.0f, 0.3f } }, 6);
		b.use(pot);
	}
	// The roof: a dirty parapet, the lower roof, the tiled house of the machines.
	b.tint = shade;
	b.loft({ flat(core, 70.0f), flat(plan, 70.1f) }, false, false);
	walled(b, plan, 70.1f, 75.4f, dirty, kGravel, dirty, 3.0f, 1.3f);
	const Line house = rect(-15.8f, 15.8f, -20.4f, 20.4f);
	walled(b, house, 72.0f, 79.2f, { 0.62f, 0.62f, 0.58f, 0.6f, 0.0f, Concrete }, kGravel, { 0.40f, 0.41f, 0.40f, 0.8f, 0.0f, Plaster }, 0.9f, 1.0f);
	for (int i = 0; i < 4; ++i)
	{
		const WallSide s = sideOf(static_cast<Facing>(i), -15.8f, 15.8f, -20.4f, 20.4f);
		glaze(b, s, grid((i & 1) ? std::vector<float>{ 6.0f, 15.8f, 25.0f } : std::vector<float>{ 5.0f, 9.4f, 21.0f, 34.0f }, { 76.4f }), { 3.2f, 1.2f, 1, 0, kBlackFrame, kPane, 0.0f });
	}
	aerial(b, { 11.0f, -15.0f, 78.3f }, 6.4f);
	aerial(b, { -12.0f, -16.6f, 78.3f }, 5.0f, kFore);
	saucer(b, { 18.6f, 24.0f, 75.4f }, { 1.0f, 0.6f, 0.0f }, 2.6f);
	saucer(b, { -18.4f, 8.0f, 75.4f }, { 0.6f, 1.0f, 0.0f }, 2.2f);

	{
		// The strips: the owner's; soldiers cover them with white and show their own colour round the top.
		const float was[3] = { b.team[0], b.team[1], b.team[2] };
		if (b.manned)
			b.team[0] = 0.62f, b.team[1] = 0.62f, b.team[2] = 0.58f;
		b.plates = 0.42f;
		b.tint = kTeam;
		for (float s : { -1.0f, 1.0f })
		{
			b.box(s > 0.0f ? x - 1.0f : -23.2f, s > 0.0f ? 23.2f : 1.0f - x, -3.9f, 3.9f, -0.2f, 75.6f);
			b.box(-3.9f, 3.9f, s > 0.0f ? y - 1.0f : -32.6f, s > 0.0f ? 32.6f : 1.0f - y, -0.2f, 75.6f);
			const bool hidden = b.hidden;
			b.hidden = hidden || b.wear != Whole; // (off a building that is hit, they fall first)
			for (float k : { -1.0f, 1.0f }) // tiles
			{
				repeat(b, { 0.0f, 0.0f, 5.4f }, 14);
				b.plaque({ s * 23.2f, k * 1.95f, 2.7f }, s > 0.0f ? kOnFront : kOnBack, kUp, 3.7f, 5.1f, 0.3f);
				b.plaque({ k * 1.95f, s * 32.6f, 2.7f }, s > 0.0f ? kOnLeft : kFore, kUp, 3.7f, 5.1f, 0.3f);
				b.use(b.tint);
			}
			b.hidden = hidden;
		}
		b.plates = 1.25f;
		std::copy(was, was + 3, b.team);
	}
	teamBand(b, grown(plan, 0.4f), 69.4f, 2.4f, 2.3f);
	sandbags(b, { -9.0f, 14.0f, 78.4f }, { -9.0f, -14.0f, 78.4f }, 2);
	sandbags(b, { 9.6f, 12.0f, 78.4f }, { 9.6f, -12.0f, 78.4f }, 2);
	sandbags(b, { -14.0f, 26.0f, 72.5f }, { 14.0f, 26.0f, 72.5f }, 2);
	sandbags(b, { -14.0f, -26.0f, 72.5f }, { 14.0f, -26.0f, 72.5f }, 2);
	coils(b, { { 18.2f, -18.0f, 72.5f }, { 18.2f, 18.0f, 72.5f } });
	coils(b, { { -18.2f, -18.0f, 72.5f }, { -18.2f, 18.0f, 72.5f } });
	coils(b, { { 8.0f, 17.8f, 79.0f }, { -8.0f, 17.8f, 79.0f } });
	coils(b, { { 8.0f, -17.8f, 79.0f }, { -8.0f, -17.8f, 79.0f } });
	for (float s : { -1.0f, 1.0f })
	{
		sandbags(b, { s * 25.0f, -27.0f, 0.0f }, { s * 25.0f, -9.0f, 0.0f });
		sandbags(b, { s * 25.0f, 9.0f, 0.0f }, { s * 25.0f, 27.0f, 0.0f });
		coils(b, { { 19.0f, s * 34.0f, 0.2f }, { 6.0f, s * 34.0f, 0.2f } });
		coils(b, { { -6.0f, s * 34.0f, 0.2f }, { -19.0f, s * 34.0f, 0.2f } });
	}
	flagOfTheirs(b, { 1.2f, 0.0f, 78.0f });
}

// A narrow block of flats: four long balconies in front, crumbling grey plaster, canopies of red tiles.
void apartments(Builder &b)
{
	begin(b);
	b.gives(28.0f, 24.0f, 19.0f);
	b.gives(-27.0f, -23.0f, 18.0f);
	const float x0 = -18.2f, x1 = 21.8f, y0 = -17.6f, y1 = 17.6f, top = 70.4f;
	const Line plan = rect(x0, x1, y0, y1);
	const Tint plaster = { 0.62f, 0.60f, 0.56f, 0.9f, 0.0f, Plaster }, ribbed = { 0.46f, 0.44f, 0.40f, 0.9f, 0.0f, Wall }, sand = { 0.53f, 0.49f, 0.415f, 0.88f, 0.0f, Concrete };
	walled(b, plan, -0.3f, top, plaster, { 0.46f, 0.42f, 0.345f, 0.95f, 0.0f, Deck }, sand, 1.7f, 1.5f);
	const WallSide front = sideOf(Front, x0, x1, y0, y1), left = sideOf(Left, x0, x1, y0, y1), back = sideOf(Back, x0, x1, y0, y1), right = sideOf(Right, x0, x1, y0, y1);
	b.tint = { 0.30f, 0.28f, 0.26f, 0.9f, 0.0f, Concrete };
	b.loft({ flat(grown(plan, 0.5f), -0.3f), flat(grown(plan, 0.5f), 1.5f), flat(plan, 1.8f) }, false, false);

	// In front.
	const Tint aluminium = { 0.44f, 0.45f, 0.46f, 0.5f, 0.1f, Plaster };
	const Spots rooms = grid({ 5.0f, 13.4f, 21.8f, 30.2f }, { 33.4f, 43.8f, 54.2f, 64.6f });
	glaze(b, front, rooms, { 7.0f, 6.4f, 1, 0, aluminium, kLilacPane, 0.0f }, 0xb6d5u, 0x4a21u);
	for (int i = 0; i < 4; ++i)
	{
		const float z = 25.8f + 10.4f * static_cast<float>(i);
		tray(b, rect(x1 - 0.5f, 26.2f, y0 + 0.1f, y1 - 0.1f), z, 4.5f, ribbed, kDirtyConcrete, 0.7f);
	}
	washing(b, { 25.0f, -14.0f, 45.6f }, { 25.0f, -3.0f, 45.6f }, 5);
	washing(b, { 25.0f, 3.6f, 35.2f }, { 25.0f, 14.0f, 35.2f }, 5);
	washing(b, { 25.0f, 4.0f, 66.4f }, { 25.0f, 12.0f, 66.4f }, 4);
	b.tint = kScaffold;
	for (P2 p : { P2{ -14.2f, 40.6f }, P2{ -2.8f, 40.6f }, P2{ 3.4f, 30.2f }, P2{ 14.2f, 30.2f }, P2{ 3.8f, 61.4f }, P2{ 12.2f, 61.4f } })
		bar(b, { 25.0f, p.x, p.y }, { 25.0f, p.x, p.y + 5.2f }, 0.12f);
	leanTo(b, front.at(17.6f, 17.4f, 6.4f), front.at(17.6f, 24.6f, 0.2f), front.right, 36.4f, kRedTiles, 0.8f);
	shop(b, front, 1.6f, 33.6f, 0.8f, 12.0f, 8, 3, { 0.42f, 0.34f, 0.36f, 0.6f, 0.0f, Plaster }, { 1.0f, 0.86f, 0.80f }, { 0.44f, 0.34f, 0.40f, 0.14f });
	const Tint cherry = { 0.52f, 0.09f, 0.22f, 0.6f, 0.0f, Plaster }, bottle = { 0.09f, 0.33f, 0.24f, 0.6f, 0.0f, Plaster }, cream = { 0.80f, 0.76f, 0.64f, 0.6f, 0.0f, Plaster }, navy = { 0.08f, 0.12f, 0.40f, 0.6f, 0.0f, Plaster }, yellow = { 0.76f, 0.58f, 0.12f, 0.6f, 0.0f, Plaster };
	board(b, front.at(9.6f, 14.6f, 0.2f), front.right, kUp, { 16.0f, 3.4f, cherry, cream, cream, "BTOZ" });
	board(b, front.at(26.6f, 14.6f, 0.2f), front.right, kUp, { 16.0f, 3.4f, bottle, cream, cream, "CWFH" });

	// Its sides: small windows here and there, two doors of teal.
	const Spots some = { { 4.6f, 64.0f }, { 21.4f, 64.0f }, { 36.0f, 64.0f }, { 22.2f, 51.0f }, { 36.0f, 51.6f }, { 18.4f, 38.4f }, { 13.0f, 26.6f }, { 34.8f, 27.0f }, { 4.8f, 15.8f }, { 34.8f, 15.4f } };
	Spots other;
	for (P2 p : some)
		other.push_back({ 40.0f - p.x, p.y });
	const Tint teal = { 0.17f, 0.265f, 0.275f, 0.6f, 0.0f, Plaster, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f };
	for (int i = 0; i < 2; ++i)
	{
		const WallSide s = i ? right : left;
		const Spots &at = i ? other : some;
		glaze(b, s, at, { 4.0f, 6.4f, 0, 1, kBlackFrame, i ? kLilacPane : kPane, 0.8f }, i ? 0x2a6u : 0x152u, 0x0c9u);
		nailed(b, s, at, 4.0f, 6.4f, i ? 0x1c9u : 0x2b4u);
		aircons(b, s, { { at[3].x, 46.0f }, { at[6].x, 21.6f }, { at[2].x, 58.8f } });
		const Spots bare = { { 7.4f, 57.6f }, { 33.4f, 60.0f }, { 5.0f, 36.6f }, { 31.6f, 38.6f }, { 6.0f, 22.4f }, { 24.0f, 21.0f }, { 33.6f, 45.6f }, { 17.4f, 58.8f } };
		bareBricks(b, s, bare);
		door(b, s.at(i ? 29.0f : 12.0f, 0.0f), s.right, 5.0f, 9.0f, teal);
		door(b, s.at(i ? 14.0f : 27.0f, 0.0f), s.right, 6.0f, 9.6f, teal);
		b.tint = { 0.34f, 0.32f, 0.30f, 0.7f, 0.2f, Plaster, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f };
		pipe(b, { s.at(i ? 11.0f : 28.6f, 69.0f, 0.6f), s.at(i ? 11.0f : 28.6f, 11.0f, 0.6f) }, 0.45f, 6);
	}
	// The back: windows in pairs, canopies of tiles over some, a shuttered shop.
	const Spots behind = { { 5.0f, 64.0f }, { 13.4f, 63.2f }, { 28.0f, 64.0f }, { 5.0f, 55.0f }, { 20.0f, 53.0f }, { 30.0f, 53.0f }, { 5.0f, 45.2f }, { 13.4f, 45.2f }, { 30.0f, 43.0f }, { 5.0f, 35.4f }, { 20.0f, 35.0f }, { 30.0f, 33.4f }, { 5.0f, 26.0f }, { 13.4f, 26.0f }, { 22.0f, 25.4f }, { 30.0f, 24.6f } };
	glaze(b, back, behind, { 7.0f, 4.8f, 1, 0, aluminium, kLilacPane }, 0x5a35u, 0x8512u);
	nailed(b, back, behind, 7.0f, 4.8f, 0x24a4u);
	for (P2 p : { P2{ 5.0f, 67.6f }, P2{ 30.0f, 46.6f }, P2{ 20.0f, 39.0f }, P2{ 22.0f, 29.2f } })
		leanTo(b, back.at(p.x, p.y - 2.8f, 4.2f), back.at(p.x, p.y + 0.4f, 0.1f), back.right, 9.6f, kRedTiles, 0.6f);
	aircons(b, back, { { 14.0f, 58.6f }, { 28.0f, 59.0f }, { 14.0f, 40.4f }, { 13.0f, 21.4f } });
	b.tint = kBlackFrame;
	b.plaque(back.at(17.6f, 8.6f), back.right, kUp, 32.0f, 17.4f, 0.4f);
	board(b, back.at(17.6f, 15.0f, 0.4f), back.right, kUp, { 24.0f, 3.6f, yellow, kBlackFrame, navy, "ZBTXO" });
	for (float a : { 4.0f, 31.2f })
		board(b, back.at(a, 8.4f, 0.4f), back.right, kUp, { 3.8f, 14.0f, navy, cream, { 0.80f, 0.30f, 0.14f, 0.6f }, "CFW" });
	WallSide inner = back;
	inner.from = back.at(0.0f, 0.0f, 0.4f);
	shutter(b, inner.at(12.0f, 0.4f), back.right, 10.6f, 11.6f, { 0.24f, 0.25f, 0.27f, 0.6f, 0.0f, Plaster, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f });
	shutter(b, inner.at(23.6f, 0.4f), back.right, 10.6f, 11.6f, { 0.24f, 0.25f, 0.27f, 0.6f, 0.0f, Plaster, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f });

	// The roof.
	const float r = top - 1.7f;
	b.tint = sand;
	b.box(1.2f, 2.4f, y0 + 1.6f, y1 - 1.6f, r - 0.1f, r + 0.7f);
	rooflight(b, 14.0f, -4.2f, r, 5.4f, 5.6f, 1.6f);
	rooflight(b, 14.0f, -11.0f, r, 5.4f, 5.6f, 1.6f);
	fans(b, { 11.0f, 6.6f, r }, kAft, 3, 4.4f, 3.0f);
	b.tint = kGreyCase; // a machine under a grating
	b.box(-8.4f, -1.2f, -7.0f, 4.2f, r, r + 2.6f);
	b.louvre({ -4.8f, -1.4f, r + 2.6f }, kLeft, kAft, 10.4f, 6.2f, 7, 0.4f);
	tank(b, -12.0f, 11.4f, r, 3.0f, 5.4f, 2.4f, { 0.32f, 0.335f, 0.34f, 0.6f, 0.0f, Plaster, 0.0f, 0.0f, 0.0f, 0.0f, 0.6f });
	aerial(b, { -13.6f, -12.0f, r }, 8.4f);
	aerial(b, { 6.6f, -14.0f, r }, 6.6f, kFore);

	teamBand(b, plan, 65.9f, 2.0f, 2.0f);
	sandbags(b, { -14.4f, 7.0f, r }, { -14.4f, -10.0f, r });
	sandbags(b, { x1 + 5.0f, -14.0f, 0.0f }, { x1 + 5.0f, 14.0f, 0.0f });
	sandbags(b, { -14.0f, y1 + 2.6f, 0.0f }, { 16.0f, y1 + 2.6f, 0.0f });
	sandbags(b, { -14.0f, y0 - 2.6f, 0.0f }, { 16.0f, y0 - 2.6f, 0.0f });
	coils(b, { { x0 - 3.0f, -14.0f, 0.2f }, { x0 - 3.0f, 16.0f, 0.2f } });
	coils(b, { { 18.0f, 3.0f, r }, { 18.0f, 14.0f, r } });
	coils(b, { { 8.0f, 14.0f, r }, { -8.0f, 14.0f, r } });
	coils(b, { { 8.0f, -13.4f, r }, { -8.0f, -13.4f, r } });
	flagOfTheirs(b, { 1.2f, 0.0f, 68.6f });
}

// A hotel: yellow, its front sloping back above rows of balconies, large red letters on the roof.
void hotel(Builder &b)
{
	begin(b);
	b.gives(-29.0f, 24.0f, 20.0f);
	b.gives(28.0f, -24.0f, 18.0f);
	b.gives(-6.0f, -26.0f, 14.0f);
	const float x0 = -22.4f, x1 = 25.0f, y0 = -18.4f, y1 = 18.4f, foot = 55.6f, high = 73.4f, low = 68.6f, ridge = 13.0f, step = -6.0f;
	const Tint yellow = { 0.70f, 0.685f, 0.50f, 0.85f, 0.0f, Smooth }, rim = { 0.73f, 0.715f, 0.56f, 0.8f, 0.0f, Smooth }, bitumen = { 0.225f, 0.20f, 0.175f, 0.95f, 0.0f, Deck };
	b.tint = yellow;
	b.slab({ { step, -0.3f }, { x1, -0.3f }, { x1, foot }, { ridge, high }, { step, high } }, y0, y1);
	b.slab({ { x0, -0.3f }, { step, -0.3f }, { step, low }, { x0, low } }, y0, y1);
	for (float s : { -1.0f, 1.0f }) // a broad pillar in each flank, and a foot
		b.box(ridge - 3.4f, ridge + 0.6f, s > 0.0f ? y1 - 0.3f : y0 - 0.5f, s > 0.0f ? y1 + 0.5f : y0 + 0.3f, 0.0f, high - 1.0f);
	b.tint = { 0.40f, 0.37f, 0.28f, 0.9f, 0.0f, Concrete };
	b.loft({ flat(rect(x0 - 0.5f, x1 + 0.5f, y0 - 0.5f, y1 + 0.5f), -0.3f), flat(rect(x0 - 0.5f, x1 + 0.5f, y0 - 0.5f, y1 + 0.5f), 1.6f), flat(rect(x0, x1, y0, y1), 1.9f) }, false, false);
	b.tint = rim;
	b.frame(step, ridge, y0, y1, high - 0.1f, 1.1f, 1.2f);
	b.frame(x0, step - 0.4f, y0, y1, low - 0.1f, 1.1f, 1.2f);
	b.tint = bitumen;
	stripe(b, step + 1.0f, ridge - 1.0f, y0 + 1.0f, y1 - 1.0f, high + 0.12f);
	stripe(b, x0 + 1.0f, step - 1.2f, y0 + 1.0f, y1 - 1.0f, low + 0.12f);

	const WallSide front = sideOf(Front, x0, x1, y0, y1), left = sideOf(Left, x0, x1, y0, y1), back = sideOf(Back, x0, x1, y0, y1), right = sideOf(Right, x0, x1, y0, y1);
	const float w = y1 - y0;
	for (int i = 0; i < 2; ++i) // rows of rooms behind balconies, to the front and the back
	{
		const WallSide s = i ? back : front;
		const float reach = i ? 2.0f : 2.3f;
		b.tint = kBlackFrame;
		const Spots rows = grid({ w * 0.5f }, { 18.6f, 27.2f, 35.8f, 44.4f, 53.0f });
		put(b, s, rows);
		b.plaque(s.at(w * 0.5f, rows[0].y), s.right, kUp, w - 1.8f, 4.8f, 0.12f);
		b.use(kBlackFrame);
		const Spots panes = grid({ 4.7f, 11.55f, 18.4f, 25.25f, 32.1f }, { 18.6f, 27.2f, 35.8f, 44.4f, 53.0f });
		glaze(b, s, panes, { 6.2f, 4.2f, 1, 0, { 0.30f, 0.31f, 0.36f, 0.5f, 0.1f, Plaster }, kLilacPane, 0.0f }, i ? 0x0f5a9c6u : 0x15cd2b7u, i ? 0x0412804u : 0x1022410u);
		nailed(b, s, panes, 6.2f, 4.2f, i ? 0x0011284u : 0x0012842u);
		repeat(b, { 0.0f, 0.0f, 8.6f }, 5);
		b.tint = yellow;
		const float a = i ? x0 - reach : x1 - 0.4f, c = i ? x0 + 0.4f : x1 + reach;
		const Line plan = rect(a, c, y0 + 0.3f, y1 - 0.3f);
		b.loft({ flat(plan, 11.8f), flat(plan, 16.0f) }, true, false);
		b.tint = rim;
		b.loft({ flat(plan, 15.9f), flat(grown(plan, 0.25f), 16.0f), flat(grown(plan, 0.25f), 16.8f), flat(grown(plan, -0.55f), 16.8f), flat(grown(plan, -0.55f), 13.0f) }, false, false);
		b.tint = kDirtyConcrete;
		++b.shape;
		b.face(flat(grown(plan, -0.5f), 13.1f));
		b.use(yellow);
	}
	{
		// Bands of glass down the slope.
		const V3 up = unit(V3{ ridge - x1, 0.0f, high - foot }), n = unit(cross(kOnFront, up)), mid = V3{ (ridge + x1) * 0.5f, 0.0f, (high + foot) * 0.5f };
		repeat(b, { 0.0f, 7.0f, 0.0f }, 5);
		const V3 o = mid + V3{ 0.0f, -14.0f, 0.0f };
		b.tint = rim;
		b.plaque(o, kOnFront, up, 4.8f, 18.6f, 0.35f);
		b.tint = { 0.27f, 0.275f, 0.29f, 0.10f };
		sheet(b, o + n * 0.4f, kOnFront, up, 3.8f, 17.4f);
		lit(b, o + n * 0.42f, kOnFront, up, 3.7f, 17.2f);
		b.tint = { 0.52f, 0.58f, 0.60f, 0.5f, 0.1f, Plaster };
		for (int k = -2; k <= 2; ++k)
			b.plaque(o + up * (2.9f * static_cast<float>(k)) + n * 0.35f, kOnFront, up, 3.8f, 0.4f, 0.25f);
		b.use(rim);
	}
	const Tint green = { 0.12f, 0.24f, 0.13f, 0.6f, 0.0f, Plaster };
	for (int i = 0; i < 2; ++i)
	{
		const WallSide s = i ? right : left;
		Spots at = { { 5.6f, 50.8f }, { 5.6f, 37.0f }, { 5.6f, 23.4f }, { 5.6f, 9.8f }, { 40.4f, 60.2f }, { 32.0f, 46.4f }, { 24.2f, 32.0f }, { 24.2f, 15.2f } };
		if (i)
			for (P2 &p : at)
				p.x = s.width - p.x;
		glaze(b, s, at, { 4.2f, 6.2f, 0, 1, { 0.46f, 0.48f, 0.48f, 0.5f, 0.1f, Plaster }, kPane, 0.7f }, i ? 0x6eu : 0xb9u, i ? 0x5bu : 0xb6u, { 0.60f, 0.585f, 0.56f, 0.85f });
		nailed(b, s, at, 4.2f, 6.2f, i ? 0xa4u : 0x52u);
		door(b, s.at(i ? 11.6f : 35.8f, 0.0f), s.right, 8.0f, 11.0f, green);
		aircons(b, s, { { at[5].x, 40.6f }, { at[6].x, 26.4f } });
	}
	// The way in, under a canopy of teal tiles.
	leanTo(b, front.at(w * 0.5f, 6.8f, 3.2f), front.at(w * 0.5f, 12.0f, 0.2f), front.right, w + 0.4f, kTealTiles, 0.7f);
	shop(b, front, 1.6f, w - 1.6f, 0.8f, 7.6f, 9, 4, { 0.34f, 0.31f, 0.24f, 0.6f, 0.0f, Plaster }, { 1.0f, 0.88f, 0.60f });
	const Tint blue = { 0.24f, 0.25f, 0.38f, 0.6f, 0.0f, Plaster, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f };
	for (float a : { 10.6f, w - 10.6f })
	{
		b.tint = blue;
		b.plaque(back.at(a, 6.0f), back.right, kUp, 15.0f, 10.4f, 0.35f);
		b.tint = kLilacPane;
		sheet(b, back.at(a, 6.0f, 0.38f), back.right, kUp, 14.0f, 9.4f);
		b.tint = blue;
		repeat(b, back.right * 2.8f, 6);
		b.plaque(back.at(a - 7.0f, 6.0f, 0.35f), back.right, kUp, 0.4f, 9.4f, 0.25f);
		repeat(b, kUp * 2.3f, 4);
		b.plaque(back.at(a, 2.6f, 0.35f), back.right, kUp, 14.0f, 0.4f, 0.25f);
		b.use(blue);
		lit(b, back.at(a, 6.0f, 0.42f), back.right, kUp, 13.8f, 9.2f);
	}

	// On the roofs.
	rooflight(b, 7.0f, 9.2f, high, 4.6f, 3.4f, 2.0f);
	rooflight(b, 7.0f, 12.6f, high, 4.6f, 3.4f, 2.0f);
	b.tint = kGreyCase;
	b.box(-1.6f, 4.6f, -14.0f, -3.4f, high, high + 2.0f);
	b.louvre({ 1.5f, -8.7f, high + 2.0f }, kLeft, kAft, 9.8f, 5.2f, 7, 0.4f);
	for (float x : { -13.4f, -17.2f })
		vent(b, x, 7.0f, low, 2.4f, 7.6f, 4);
	aerial(b, { -20.0f, -15.0f, low }, 8.0f);
	{
		// The name: four letters as tall as a man, on a frame that holds them up.
		const Aside aside(b);
		b.on("SIGN", "SIGN");
		const Tint red = { 0.62f, 0.07f, 0.03f, 0.55f, 0.0f, Plaster }, dark = { 0.16f, 0.02f, 0.02f, 0.7f, 0.0f, Plaster };
		for (int i = 0; i < 4; ++i)
		{
			const V3 at = { 11.2f, -11.7f + 8.0f * static_cast<float>(i), 78.0f };
			struct Beam { float x0, y0, x1, y1; };
			static const std::vector<Beam> letters[4] = {
				{ { -0.46f, 0.10f, 0.0f, 0.46f }, { 0.0f, 0.46f, 0.46f, 0.10f }, { -0.26f, 0.08f, 0.26f, 0.08f }, { 0.0f, 0.08f, 0.0f, -0.42f }, { -0.42f, -0.42f, 0.42f, -0.42f }, { -0.32f, -0.16f, 0.32f, -0.16f } },
				{ { -0.38f, 0.44f, -0.38f, -0.44f }, { -0.38f, 0.40f, -0.04f, 0.40f }, { -0.04f, 0.40f, -0.04f, -0.10f }, { -0.38f, -0.10f, -0.04f, -0.10f }, { 0.22f, 0.44f, 0.22f, -0.40f }, { 0.22f, 0.20f, 0.46f, 0.20f }, { 0.22f, -0.40f, 0.46f, -0.28f } },
				{ { -0.42f, 0.34f, 0.42f, 0.34f }, { 0.0f, 0.48f, 0.0f, 0.34f }, { 0.0f, 0.24f, -0.42f, -0.10f }, { 0.0f, 0.24f, 0.42f, -0.10f }, { -0.24f, -0.12f, 0.24f, -0.12f }, { -0.24f, -0.12f, -0.24f, -0.44f }, { 0.24f, -0.12f, 0.24f, -0.44f }, { -0.24f, -0.44f, 0.24f, -0.44f } },
				{ { -0.30f, 0.46f, -0.30f, -0.46f }, { -0.46f, 0.18f, -0.12f, 0.18f }, { 0.02f, 0.36f, 0.46f, 0.36f }, { 0.24f, 0.46f, 0.24f, -0.08f }, { 0.02f, 0.06f, 0.46f, 0.06f }, { 0.24f, -0.08f, 0.0f, -0.44f }, { 0.24f, -0.08f, 0.46f, -0.44f } } };
			const float k = 8.4f;
			for (const Beam &m : letters[i])
			{
				const V3 p = at + V3{ 0.0f, m.x0 * k, m.y0 * k }, q = at + V3{ 0.0f, m.x1 * k, m.y1 * k }, way = unit(q - p), over = cross(kFore, way), mid = (p + q) * 0.5f;
				const float l = std::sqrt(dot(q - p, q - p));
				b.tint = red;
				b.plaque(mid, over * -1.0f, way, 0.86f, l + 0.6f, 0.4f);
				b.tint = dark;
				b.plaque(mid, over, way, 0.86f, l + 0.6f, 0.4f);
				shining(b, { 1.0f, 0.16f, 0.06f }, [&] { sheet(b, mid + V3{ 0.48f, 0.0f, 0.0f }, over * -1.0f, way, 0.7f, l + 0.5f); });
			}
		}
		b.tint = kScaffold;
		for (float z : { 74.6f, 80.8f })
			bar(b, { 10.5f, -16.0f, z }, { 10.5f, 16.0f, z }, 0.22f);
		for (float y : { -15.4f, -5.2f, 5.2f, 15.4f })
		{
			bar(b, { 10.5f, y, high }, { 10.5f, y, 81.0f }, 0.22f);
			bar(b, { 10.5f, y, 80.6f }, { 6.6f, y, high }, 0.2f);
		}
	}

	teamBand(b, rect(x0, x1, y0, y1), 55.6f, 2.2f, 2.8f);
	sandbags(b, { -19.6f, -13.0f, low }, { -19.6f, 13.0f, low });
	sandbags(b, { x1 + 5.6f, -14.0f, 0.0f }, { x1 + 5.6f, 14.0f, 0.0f });
	sandbags(b, { x0 - 3.6f, -14.0f, 0.0f }, { x0 - 3.6f, 14.0f, 0.0f });
	sandbags(b, { -20.0f, y1 + 2.8f, 0.0f }, { 14.0f, y1 + 2.8f, 0.0f });
	sandbags(b, { -20.0f, y0 - 2.8f, 0.0f }, { 14.0f, y0 - 2.8f, 0.0f });
	for (float s : { -1.0f, 1.0f })
	{
		coils(b, { { 7.0f, s * 16.8f, high }, { -5.0f, s * 16.8f, high } });
		coils(b, { { -8.0f, s * 16.8f, low }, { -20.0f, s * 16.8f, low } });
	}
	flagOfTheirs(b, { -1.6f, -0.5f, 73.0f });
}

// A narrow shop house between black piers: a leaning sign under the roof, a wall of signs and glass, orange banners, a tower of posters on top.
void shopHouse(Builder &b)
{
	begin(b);
	b.gives(-26.0f, 20.0f, 18.0f);
	b.gives(-4.0f, -22.0f, 14.0f);
	const float x0 = -19.6f, x1 = 21.6f, y0 = -13.8f, y1 = 13.8f, top = 47.2f;
	const Line plan = rect(x0, x1, y0, y1);
	const Tint grey = { 0.52f, 0.54f, 0.54f, 0.9f, 0.0f, Plaster }, black = { 0.10f, 0.10f, 0.105f, 0.85f, 0.0f, Concrete }, brown = { 0.21f, 0.18f, 0.15f, 0.8f, 0.0f, Plaster };
	walled(b, plan, -0.3f, top, grey, { 0.37f, 0.335f, 0.29f, 0.95f, 0.0f, Deck }, brown, 1.5f, 1.2f);
	b.tint = black;
	for (float x : { x0, x1 }) // piers of black blocks
		for (float y : { y0, y1 })
		{
			const float ax = x > 0.0f ? x - 3.2f : x - 0.7f, ay = y > 0.0f ? y - 3.2f : y - 0.7f;
			b.box(ax, ax + 3.9f, ay, ay + 3.9f, -0.3f, top - 1.0f);
			repeat(b, { 0.0f, 0.0f, 5.8f }, 8);
			b.box(ax - 0.3f, ax + 4.2f, ay - 0.3f, ay + 4.2f, 0.4f, 5.3f, 0.35f);
			b.use(black);
		}
	const WallSide front = sideOf(Front, x0, x1, y0, y1), left = sideOf(Left, x0, x1, y0, y1), back = sideOf(Back, x0, x1, y0, y1), right = sideOf(Right, x0, x1, y0, y1);
	const float w = y1 - y0, m = w * 0.5f;

	// The front, from the street up.
	const Tint rose = { 0.46f, 0.34f, 0.44f, 0.13f }, magenta = { 0.52f, 0.05f, 0.32f, 0.6f, 0.0f, Plaster }, turquoise = { 0.18f, 0.44f, 0.46f, 0.6f, 0.0f, Plaster }, ultramarine = { 0.05f, 0.09f, 0.56f, 0.6f }, ivory = { 0.76f, 0.70f, 0.58f, 0.6f, 0.0f, Plaster }, orange = { 0.68f, 0.25f, 0.06f, 0.7f, 0.0f, Plaster };
	b.tint = { 0.24f, 0.24f, 0.25f, 0.8f, 0.0f, Plaster };
	b.plaque(front.at(m, 23.0f), front.right, kUp, w - 6.0f, 46.0f, 0.4f);
	WallSide face = front;
	face.from = front.at(0.0f, 0.0f, 0.4f);
	shop(b, face, 3.8f, w - 3.8f, 0.6f, 11.0f, 5, 2, kWhiteFrame, { 1.0f, 0.62f, 0.88f }, rose);
	board(b, face.at(m, 16.8f), front.right, kUp, { w - 6.4f, 9.6f, turquoise, magenta, ultramarine, "BTOB", Lantern, 1.4f });
	glaze(b, face, grid({ 8.4f, 19.2f }, { 25.6f, 34.8f }), { 9.4f, 6.0f, 2, 1, { 0.27f, 0.28f, 0.28f, 0.6f, 0.0f, Plaster }, { 0.46f, 0.50f, 0.51f, 0.12f }, 0.3f }, kAll, 0x4u);
	board(b, face.at(8.6f, 30.2f), front.right, kUp, { 9.8f, 2.7f, { 0.14f, 0.15f, 0.13f, 0.7f, 0.0f, Plaster }, kWhiteFrame, { 0.80f, 0.72f, 0.16f, 0.6f }, "OBTB", Neon });
	board(b, face.at(19.2f, 30.2f), front.right, kUp, { 9.4f, 2.7f, ivory, kWhiteFrame, { 0.72f, 0.05f, 0.04f, 0.6f }, "XWX" });
	{
		const V3 lean = unit(V3{ 0.16f, 0.0f, 1.0f });
		board(b, front.at(m, 43.4f, 1.0f), front.right, lean, { w - 1.2f, 9.8f, ivory, black, { 0.74f, 0.22f, 0.05f, 0.6f }, "gFC", Lantern, 1.0f });
		b.tint = black;
		b.plaque(front.at(m, 43.4f, 1.0f), front.right * -1.0f, lean, w - 1.2f, 9.8f, 0.8f);
		for (float a : { 4.0f, m, w - 4.0f })
			bar(b, front.at(a, 46.4f, -1.0f), front.at(a, 47.4f, 1.6f), 0.3f);
	}
	const float by[3] = { -13.4f, 0.6f, 13.6f }, bz[3] = { 34.4f, 26.0f, 16.4f }, bh[3] = { 8.0f, 9.4f, 10.4f };
	for (int i = 0; i < 3; ++i) // banners, one below the other
	{
		b.tint = magenta;
		b.box(21.7f, 26.2f, by[i] - 0.12f, by[i] + 0.12f, bz[i] - bh[i] * 0.5f, bz[i] + bh[i] * 0.5f);
		const V3 at = { 24.05f, by[i], bz[i] };
		for (V3 r : { kFore, kAft })
		{
			b.tint = orange;
			b.plaque(at, r, kUp, 3.7f, bh[i] - 0.8f, 0.2f);
			b.tint = { 0.80f, 0.46f, 0.12f, 0.6f };
			const V3 out = unit(cross(r, kUp));
			const char *text = i == 0 ? "ZO" : i == 1 ? "FZO" : "OFZ";
			writing(b, at + out * 0.2f, r, kUp, 3.0f, bh[i] - 2.4f, text);
			shining(b, { 0.85f, 0.26f, 0.05f }, [&] { sheet(b, at + out * 0.26f, r, kUp, 3.5f, bh[i] - 1.0f); });
			shining(b, { 1.0f, 0.75f, 0.25f }, [&] { writing(b, at + out * 0.34f, r, kUp, 3.0f, bh[i] - 2.4f, text); });
		}
		b.tint = kScaffold;
		for (float z : { -0.5f, 0.5f })
			bar(b, { 20.6f, by[i], bz[i] + bh[i] * z }, { 26.4f, by[i], bz[i] + bh[i] * z }, 0.2f);
	}

	// Its flanks: three rows of sashes, all of six or two and two.
	const Spots sashes = { { 8.6f, 38.8f }, { 13.8f, 38.8f }, { 19.2f, 38.8f }, { 23.8f, 38.8f }, { 29.0f, 38.8f }, { 34.2f, 38.8f }, { 8.6f, 24.6f }, { 13.8f, 24.6f }, { 29.0f, 24.6f }, { 34.2f, 24.6f }, { 8.6f, 11.4f }, { 13.8f, 11.4f }, { 19.2f, 11.4f }, { 23.8f, 11.4f }, { 29.0f, 11.4f }, { 34.2f, 11.4f } };
	for (int i = 0; i < 2; ++i)
	{
		const WallSide s = i ? right : left;
		glaze(b, s, sashes, { 3.3f, 5.8f, 0, 1, kWhiteFrame, kPane, 0.6f }, i ? 0x9d56u : 0xb64du, 0x5189u);
		nailed(b, s, sashes, 3.3f, 5.8f, i ? 0x4a32u : 0x2694u);
	}
	aircons(b, left, { { 21.4f, 24.8f }, { 11.2f, 32.6f }, { 31.6f, 18.4f } });

	// The way down on the right: two landings, two flights of iron steps, a ladder to the roof.
	const Tint iron = { 0.36f, 0.37f, 0.37f, 0.6f, 0.4f, Plaster, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f };
	landing(b, right, 22.0f, 33.8f, 31.6f, 5.6f, iron);
	landing(b, right, 4.0f, 30.0f, 16.2f, 5.6f, iron);
	flight(b, right, 6.6f, 16.2f, 22.4f, 31.6f, 2.6f, 2.8f, iron);
	flight(b, right, 6.6f, 0.4f, 22.4f, 16.2f, 2.6f, 2.8f, iron);
	ladder(b, right.at(31.6f, 31.6f, 0.9f), right.at(31.6f, 49.2f, 0.9f), right.right, 2.6f);

	// The back: blue tiles, rose glass, one more sign.
	const Tint blueTile = { 0.255f, 0.325f, 0.42f, 0.35f, 0.0f, Painted };
	b.tint = blueTile;
	b.plates = 0.75f;
	b.plaque(back.at(m, 36.4f), back.right, kUp, w - 6.0f, 19.0f, 0.45f);
	b.plates = 1.25f;
	WallSide rear = back;
	rear.from = back.at(0.0f, 0.0f, 0.45f);
	glaze(b, rear, grid({ 6.2f, 11.2f, 16.4f, 21.4f }, { 36.4f }), { 3.4f, 6.4f, 0, 1, kWhiteFrame, kPane, 0.6f }, 0xbu, 0x5u);
	nailed(b, rear, grid({ 6.2f, 11.2f, 16.4f, 21.4f }, { 36.4f }), 3.4f, 6.4f, 0x6u);
	glaze(b, back, grid({ 8.5f, 19.1f }, { 23.4f }), { 9.6f, 6.4f, 0, 0, kBlackFrame, rose, 0.0f });
	board(b, back.at(m, 15.6f), back.right, kUp, { w - 6.6f, 7.0f, { 0.66f, 0.64f, 0.36f, 0.6f, 0.0f, Plaster }, { 0.10f, 0.34f, 0.17f, 0.6f, 0.0f, Plaster }, { 0.60f, 0.07f, 0.05f, 0.6f }, "OBTWB", Lantern, 1.0f });
	b.tint = { 0.66f, 0.50f, 0.10f, 0.6f, 0.0f, Plaster };
	b.plaque(back.at(m, 10.9f), back.right, kUp, 14.0f, 1.4f, 0.5f);
	shutter(b, back.at(7.0f, 0.3f), back.right, 6.4f, 9.6f, kWhiteTin);
	shop(b, back, 11.0f, w - 3.8f, 0.6f, 9.8f, 3, 1, kWhiteFrame, { 1.0f, 0.70f, 0.85f }, rose);

	// On the roof: three walls of posters on trestles, open to the back.
	const Tint violet = { 0.115f, 0.075f, 0.22f, 0.6f, 0.0f, Plaster }, lime = { 0.56f, 0.62f, 0.22f, 0.5f, 0.0f, Plaster }, plum = { 0.20f, 0.03f, 0.26f, 0.6f, 0.0f, Plaster }, tin = { 0.44f, 0.45f, 0.46f, 0.55f, 0.2f, Scrap, 0.31f, 0.28f, 0.25f };
	const float cx = 15.0f, cz = 54.2f, r = 7.3f, tall = 13.8f;
	for (Facing f : { Front, Left, Right })
	{
		const WallSide s = sideOf(f, cx - r, cx + r, -r, r);
		const V3 c = s.at(r, cz), out = s.out();
		b.tint = lime;
		b.plaque(c, s.right, kUp, r * 2.0f, tall, 0.4f);
		b.tint = tin;
		b.plaque(c, s.right * -1.0f, kUp, r * 2.0f, tall, 0.25f);
		auto poster = [&](float up, bool glow) {
			const V3 o = c + out * (0.42f + up), a = s.right, u = kUp;
			auto p = [&](float h, float v, float d) { return o + a * (h * r) + u * (v * tall * 0.5f) + out * d; };
			Ring disc;
			for (P2 q : around(0.0f, 0.0f, 0.74f, 14))
				disc.push_back(p(q.x, q.y, 0.05f));
			++b.shape;
			if (!glow)
				b.tint = { 0.045f, 0.03f, 0.09f, 0.6f };
			if (!glow)
				b.face(disc);
			if (!glow)
				b.tint = { 0.78f, 0.75f, 0.60f, 0.6f };
			b.face({ p(-0.93f, -0.92f, 0.1f), p(-0.52f, -0.92f, 0.1f), p(0.93f, 0.50f, 0.1f), p(0.93f, 0.92f, 0.1f), p(0.56f, 0.92f, 0.1f), p(-0.93f, -0.50f, 0.1f) });
		};
		b.tint = violet;
		b.plaque(c + out * 0.4f, s.right, kUp, r * 2.0f - 1.1f, tall - 1.1f, 0.06f);
		shining(b, { 0.30f, 0.18f, 0.55f }, [&] { sheet(b, c + out * 0.49f, s.right, kUp, r * 2.0f - 1.2f, tall - 1.2f); });
		poster(0.1f, false);
		shining(b, { 0.95f, 0.90f, 0.62f }, [&] { poster(0.18f, true); });
		const V3 way = unit(s.right * 1.0f + kUp * 0.92f), over = unit(cross(out, way));
		b.tint = plum; // three marks written across it
		const char *const marks[3] = { "Z", "X", "W" };
		for (int i = 0; i < 3; ++i)
		{
			const V3 at = c + out * 0.66f + way * (4.7f * static_cast<float>(i - 1));
			glyph(b, at, way, over, 4.0f, marks[i][0]);
			shining(b, { 0.35f, 0.02f, 0.45f }, [&] { glyph(b, at + out * 0.1f, way, over, 4.0f, marks[i][0]); });
		}
	}
	b.tint = kWhiteTin;
	const V3 c1 = { cx + r, r, 61.0f }, c2 = { cx + r, -r, 61.0f }, c3 = { cx - r, -r, 61.0f }, c4 = { cx - r, r, 61.0f };
	bar(b, c1, c3, 0.42f);
	bar(b, c2, c4, 0.42f);
	bar(b, c3, c4, 0.36f);
	bar(b, c3, { cx - r, r, 47.0f }, 0.42f);
	bar(b, c4, { cx - r + 3.0f, 0.0f, 46.6f }, 0.36f);
	b.tint = kScaffold;
	for (V3 p : { c1, c2, c3, c4 })
		bar(b, { p.x, p.y, 45.8f }, p, 0.36f);
	const float z = top - 1.5f;
	b.tint = kDirtyConcrete; // the stairs' hutch, a hatch of glass in it
	b.box(-6.0f, 5.6f, 0.6f, 7.4f, z, z + 3.9f, 0.3f);
	b.tint = kGreyCase;
	b.plaque({ -2.0f, 4.0f, z + 3.9f }, kFore, kLeft, 6.0f, 4.8f, 0.5f, 0.15f);
	b.tint = kPane;
	sheet(b, { -2.0f, 4.0f, z + 4.44f }, kFore, kLeft, 5.0f, 3.8f);
	lit(b, { -2.0f, 4.0f, z + 4.45f }, kFore, kLeft, 4.9f, 3.7f);
	vent(b, 3.6f, -8.2f, z, 3.0f, 3.0f, 3);
	fans(b, { -11.6f, -9.8f, z }, kLeft, 3, 4.0f, 4.0f, kGreyCase);
	duct(b, { -11.4f, -5.0f, z }, { -1.0f, -5.0f, z }, 3.4f, 3.0f, kWhiteTin);

	teamBand(b, grown(plan, 0.6f), 46.0f, 1.9f, 1.9f);
	sandbags(b, { -10.0f, y0 + 2.6f, z }, { 6.0f, y0 + 2.6f, z });
	sandbags(b, { -12.0f, y1 - 2.6f, z }, { 6.6f, y1 - 2.6f, z });
	sandbags(b, { -17.0f, -9.0f, z }, { -17.0f, 9.0f, z });
	sandbags(b, { x1 + 7.0f, -10.0f, 0.0f }, { x1 + 7.0f, 10.0f, 0.0f });
	sandbags(b, { x0 - 2.6f, -11.0f, 0.0f }, { x0 - 2.6f, 11.0f, 0.0f });
	coils(b, { { 18.0f, y1 + 2.4f, 0.2f }, { -18.0f, y1 + 2.4f, 0.2f } });
	coils(b, { { 18.0f, y0 - 2.4f, 0.2f }, { 5.0f, y0 - 7.0f, 0.2f } });
	flagOfTheirs(b, { 0.0f, -1.8f, 46.5f });
}

// A department store on a corner: a wall of teal glass on one side, ribbons of windows, awnings in orange and green round the corner, fire escapes behind.
void cornerMarket(Builder &b)
{
	begin(b);
	b.gives(-35.0f, 23.0f, 18.0f);
	b.gives(4.0f, -27.0f, 16.0f);
	b.gives(28.0f, 14.0f, 13.0f);
	const float x0 = -29.8f, x1 = 18.6f, y0 = -15.2f, y1 = 14.6f, top = 46.8f;
	const Line plan = rect(x0, x1, y0, y1);
	const Tint concrete = { 0.40f, 0.38f, 0.35f, 0.9f, 0.0f, Concrete }, charcoal = { 0.24f, 0.25f, 0.24f, 0.85f, 0.0f, Plaster };
	walled(b, plan, -0.3f, top, concrete, kGreyRoof, charcoal, 1.8f, 1.6f);
	const WallSide front = sideOf(Front, x0, x1, y0, y1), left = sideOf(Left, x0, x1, y0, y1), back = sideOf(Back, x0, x1, y0, y1), right = sideOf(Right, x0, x1, y0, y1);
	b.tint = { 0.52f, 0.47f, 0.40f, 0.88f, 0.0f, Concrete };
	for (float z : { 11.6f, 21.8f })
		b.loft({ flat(plan, z - 0.6f), flat(grown(plan, 0.6f), z - 0.4f), flat(grown(plan, 0.6f), z + 0.4f), flat(plan, z + 0.6f) }, false, false);

	// The left: four storeys of glass, ribbons under them, the market below.
	b.tint = kGreenFrame;
	b.plaque(left.at(24.2f, 33.8f), left.right, kUp, 47.6f, 22.0f, 0.5f);
	static const Tint panes[3] = { { 0.37f, 0.49f, 0.475f, 0.10f }, { 0.215f, 0.32f, 0.295f, 0.10f }, { 0.53f, 0.62f, 0.60f, 0.12f } };
	for (int k = 0; k < 3; ++k)
	{
		Spots some;
		for (int i = 0; i < 44; ++i)
			if ((i * 7 + i / 11 * 3 + i / 5) % 5 % 3 == k)
				some.push_back({ 0.6f + 4.32f * (static_cast<float>(i % 11) + 0.5f), 23.4f + 5.3f * (static_cast<float>(i / 11) + 0.5f) });
		b.stamps.clear();
		for (P2 p : some)
			b.stamps.push_back({ b.part, left.right * (p.x - some[0].x) + kUp * (p.y - some[0].y) });
		b.tint = panes[k];
		sheet(b, left.at(some[0].x, some[0].y, 0.55f), left.right, kUp, 3.9f, 4.85f);
		if (k != 1)
		{
			if (b.stamps.size() > 9u)
				b.stamps.resize(b.stamps.size() - 7u);
			shining(b, k ? V3{ 0.80f, 1.0f, 0.92f } : V3{ 1.0f, 0.92f, 0.66f }, [&] { sheet(b, left.at(some[0].x, some[0].y, 0.62f), left.right, kUp, 3.8f, 4.7f); });
		}
	}
	b.tint = kGreenFrame;
	repeat(b, left.right * 4.32f, 12);
	b.plaque(left.at(0.6f, 33.8f, 0.5f), left.right, kUp, 0.36f, 21.4f, 0.35f);
	repeat(b, kUp * 5.3f, 5);
	b.plaque(left.at(24.2f, 23.2f, 0.5f), left.right, kUp, 47.4f, 0.4f, 0.45f);
	b.use(kGreenFrame);
	nailed(b, left, grid({ 7.0f, 17.0f, 28.0f, 40.0f }, { 28.0f, 39.0f }), 9.0f, 7.0f, 0xb5u);
	glaze(b, left, { { 10.2f, 16.6f }, { 36.0f, 16.6f } }, { 18.6f, 5.0f, 5, 0, kGreenFrame, kPane, 0.5f }, 0x1u);
	shop(b, left, 1.0f, 19.4f, 0.8f, 9.0f, 5, 2, { 0.46f, 0.50f, 0.42f, 0.6f, 0.0f, Plaster }, { 1.0f, 0.96f, 0.80f });
	shutter(b, left.at(25.2f, 0.4f), left.right, 7.6f, 9.6f, { 0.62f, 0.62f, 0.60f });
	shutter(b, left.at(43.4f, 0.4f), left.right, 7.6f, 9.6f, { 0.62f, 0.62f, 0.60f });
	glaze(b, left, { { 34.4f, 5.6f } }, { 8.8f, 9.6f, 1, 1, kWhiteFrame, { 0.26f, 0.10f, 0.08f, 0.13f }, 0.0f });

	// The front.
	glaze(b, front, grid({ 5.6f, 14.8f, 24.0f }, { 41.0f }), { 8.0f, 5.4f, 1, 1, kGreenFrame, { 0.20f, 0.14f, 0.19f, 0.12f } }, 0x5u, 0x2u);
	glaze(b, front, { { 4.6f, 33.4f }, { 10.4f, 32.8f } }, { 3.0f, 5.0f, 0, 1, kWhiteFrame, kPane, 0.6f });
	glaze(b, front, { { 10.4f, 26.4f } }, { 18.0f, 4.6f, 5, 0, kGreenFrame, kTealPane, 0.4f });
	glaze(b, front, { { 23.4f, 28.8f } }, { 8.6f, 8.6f, 2, 2, kGreenFrame, kTealPane, 0.4f });
	glaze(b, front, { { 14.6f, 16.6f } }, { 24.4f, 4.8f, 6, 0, kBlackFrame, kPane, 0.4f }, 0u);
	door(b, front.at(4.6f, 0.0f), front.right, 5.0f, 8.6f, { 0.32f, 0.31f, 0.28f, 0.6f, 0.0f, Plaster, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f });
	shop(b, front, 10.4f, 28.8f, 0.8f, 9.0f, 5, 1, { 0.46f, 0.50f, 0.42f, 0.6f, 0.0f, Plaster }, { 1.0f, 0.96f, 0.80f });
	const Tint tangerine = { 0.62f, 0.35f, 0.08f, 0.92f }, bottle = { 0.12f, 0.27f, 0.13f, 0.92f };
	canopy(b, front, 9.4f, 30.0f, sloping(12.6f, 3.6f, 4.4f), 13, tangerine, bottle);
	canopy(b, left, -0.2f, 20.4f, sloping(12.6f, 3.6f, 4.4f), 13, bottle, tangerine);
	nailed(b, front, { { 5.6f, 41.0f }, { 23.6f, 41.0f }, { 14.6f, 41.0f }, { 23.4f, 28.8f }, { 8.0f, 26.4f } }, 7.6f, 6.0f);

	// The right: odd windows, a green barrel of an awning.
	const Spots big = { { 5.6f, 39.6f }, { 17.6f, 41.0f }, { 29.6f, 39.0f }, { 42.0f, 41.0f }, { 11.0f, 30.4f }, { 25.0f, 31.0f }, { 37.0f, 29.6f } }, wide = { { 9.0f, 18.0f }, { 26.0f, 17.4f }, { 41.4f, 18.0f } };
	glaze(b, right, big, { 7.6f, 5.8f, 1, 1, kGreenFrame, kTealPane, 0.6f }, 0x2du, 0x12u);
	glaze(b, right, wide, { 12.6f, 5.4f, 3, 0, kGreenFrame, kPane, 0.5f }, 0x2u);
	nailed(b, right, big, 7.6f, 5.8f, 0x55u);
	nailed(b, right, wide, 12.0f, 5.4f, 0x5u);
	const Tint grass = { 0.06f, 0.24f, 0.05f, 0.9f }, moss = { 0.045f, 0.185f, 0.04f, 0.9f };
	canopy(b, right, 11.6f, 44.6f, barrel(13.6f, 6.4f, 4.8f), 16, grass, moss);
	shop(b, right, 12.4f, 43.6f, 0.8f, 7.6f, 7, 3, { 0.42f, 0.40f, 0.36f, 0.6f, 0.0f, Plaster });
	const Tint navy = { 0.06f, 0.10f, 0.42f, 0.6f, 0.0f, Plaster }, paper = { 0.74f, 0.73f, 0.68f, 0.6f, 0.0f, Plaster }, scarlet = { 0.64f, 0.045f, 0.05f, 0.6f, 0.0f, Plaster }, ink = { 0.05f, 0.05f, 0.055f, 0.6f, 0.0f, Plaster }, amber = { 0.74f, 0.54f, 0.10f, 0.6f, 0.0f, Plaster };
	board(b, right.at(5.0f, 7.4f), right.right, kUp, { 5.0f, 5.4f, navy, amber, amber, "Z" });
	aircons(b, right, { { 17.0f, 36.0f }, { 31.0f, 26.0f }, { 45.0f, 35.4f } });

	// The back: the way down in zigzag past every floor.
	const Tint iron = { 0.30f, 0.31f, 0.31f, 0.6f, 0.3f, Plaster, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f };
	const float floors[4] = { 10.6f, 20.0f, 29.4f, 38.8f };
	glaze(b, back, grid({ 5.0f, 24.8f }, { 14.6f, 24.0f, 33.4f, 42.4f }), { 5.0f, 5.0f, 1, 0, kGreenFrame, kPane, 0.4f }, 0x36u, 0x81u);
	for (int i = 0; i < 4; ++i)
	{
		landing(b, back, 6.6f, 23.4f, floors[i], 3.0f, iron);
		const float from = i ? floors[i - 1] : 0.3f;
		flight(b, back, i & 1 ? 9.0f : 20.8f, from, i & 1 ? 20.8f : 9.0f, floors[i], 0.7f, 2.0f, iron);
	}
	door(b, back.at(26.0f, 0.0f), back.right, 4.4f, 8.4f, { 0.22f, 0.24f, 0.24f, 0.6f, 0.0f, Plaster, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f });

	// Signs that stand out from the corners.
	hungOut(b, { 22.6f, y0 + 0.4f, 35.4f }, kFore, { 6.0f, 23.0f, paper, scarlet, ink, "gFOT", Lantern, 0.4f });
	hungOut(b, { 24.4f, y0 + 0.4f, 16.6f }, kFore, { 11.0f, 10.0f, ink, kScaffold, { 0.85f, 0.05f, 0.03f, 0.6f }, "CB", Neon, 0.4f });
	hungOut(b, { 17.8f, y1 + 3.6f, 35.8f }, kLeft, { 5.6f, 9.0f, navy, paper, { 0.76f, 0.40f, 0.10f, 0.6f }, "BO", Lantern, 0.4f });
	hungOut(b, { 17.8f, y1 + 3.6f, 23.4f }, kLeft, { 5.6f, 15.0f, scarlet, paper, paper, "gXT", Lantern, 0.4f });
	hungOut(b, { 17.8f, y1 + 3.2f, 13.6f }, kLeft, { 4.6f, 4.2f, amber, ink, ink, "Z", Lantern, 0.4f });

	// On the roof: the great sign on its trestle, coolers and their ducts.
	const float z = top - 1.8f;
	const Tint butter = { 0.76f, 0.66f, 0.24f, 0.5f, 0.0f, Plaster };
	b.tint = butter;
	b.box(12.9f, 15.7f, -9.0f, 8.4f, 50.6f, 59.6f, 0.25f);
	board(b, { 15.6f, -0.3f, 55.1f }, kOnFront, kUp, { 15.6f, 7.6f, paper, butter, scarlet, "mTFC", Lantern, 0.3f });
	board(b, { 13.0f, -0.3f, 55.1f }, kOnBack, kUp, { 15.6f, 7.6f, paper, butter, scarlet, "mTFC", Lantern, 0.3f });
	b.tint = kScaffold;
	for (float y : { -5.4f, 4.4f })
	{
		bar(b, { 14.4f, y, z }, { 14.4f, y, 51.0f }, 0.36f);
		bar(b, { 7.4f, y, z }, { 13.6f, y, 51.0f }, 0.36f);
		bar(b, { 7.4f, y, z + 0.4f }, { 14.4f, y, z + 0.4f }, 0.3f);
	}
	bar(b, { 14.4f, -5.4f, z }, { 14.4f, 4.4f, 50.8f }, 0.24f);
	bar(b, { 14.4f, 4.4f, z }, { 14.4f, -5.4f, 50.8f }, 0.24f);
	bar(b, { 8.0f, -5.4f, z + 0.5f }, { 13.0f, 4.4f, 50.2f }, 0.24f);
	bar(b, { 8.0f, 4.4f, z + 0.5f }, { 13.0f, -5.4f, 50.2f }, 0.24f);
	fans(b, { -15.4f, -7.0f, z }, kFore, 3, 3.7f, 4.2f);
	b.level();
	duct(b, { -7.8f, -6.8f, z }, { -7.8f, 1.6f, z }, 2.8f, 2.8f);
	fans(b, { -22.0f, -1.0f, z }, kLeft, 3, 3.7f, 4.2f);
	duct(b, { -21.6f, 6.2f, z }, { -11.6f, 6.2f, z }, 2.8f, 2.8f);
	aerial(b, { -26.0f, -11.0f, z }, 8.0f);

	teamBand(b, plan, 44.4f, 2.0f, 2.3f);
	coils(b, ringOf(grown(plan, -0.6f), top - 0.2f));
	for (float s : { -1.0f, 1.0f })
	{
		const float y = s > 0.0f ? y1 + 6.4f : y0 - 5.4f;
		sandbags(b, { 13.0f, y, 0.0f }, { -2.0f, y, 0.0f });
		sandbags(b, { -12.0f, y, 0.0f }, { -27.0f, y, 0.0f });
	}
	sandbags(b, { x1 + 7.6f, -8.0f, 0.0f }, { x1 + 7.6f, 12.0f, 0.0f });
	sandbags(b, { x0 - 5.4f, -9.0f, 0.0f }, { x0 - 5.4f, 9.0f, 0.0f });
	flagOfTheirs(b, { 5.5f, 0.0f, 44.8f });
}

// A low house of shops in worn red plaster, hung with signs on every side.
void signHouse(Builder &b)
{
	begin(b);
	b.gives(-25.0f, -25.0f, 18.0f);
	b.gives(25.0f, 22.0f, 16.0f);
	const float x0 = -18.4f, x1 = 18.4f, y0 = -15.2f, y1 = 14.6f, top = 35.0f;
	const Line plan = rect(x0, x1, y0, y1);
	const Tint red = { 0.48f, 0.30f, 0.265f, 0.9f, 0.0f, Plaster, 0.39f, 0.235f, 0.205f, 0.45f }, charcoal = { 0.20f, 0.20f, 0.21f, 0.85f, 0.0f, Plaster };
	walled(b, plan, -0.3f, top, red, { 0.36f, 0.33f, 0.35f, 0.95f, 0.0f, Deck }, charcoal, 2.0f, 1.5f);
	const WallSide front = sideOf(Front, x0, x1, y0, y1), left = sideOf(Left, x0, x1, y0, y1), back = sideOf(Back, x0, x1, y0, y1), right = sideOf(Right, x0, x1, y0, y1);
	b.tint = { 0.43f, 0.27f, 0.24f, 0.88f, 0.0f, Concrete };
	for (float z : { 12.6f, 23.2f })
		b.loft({ flat(plan, z - 0.6f), flat(grown(plan, 0.5f), z - 0.4f), flat(grown(plan, 0.5f), z + 0.4f), flat(plan, z + 0.6f) }, false, false);
	const float w = y1 - y0, l = x1 - x0;
	glaze(b, front, grid({ 5.4f, 14.9f, 24.4f }, { 17.4f, 28.4f }), { 9.0f, 5.4f, 3, 1, kGreenFrame, { 0.20f, 0.22f, 0.24f, 0.10f }, 0.6f }, 0x2au, 0x11u);
	glaze(b, left, grid({ 4.4f, 11.4f, 18.4f, 25.4f, 32.4f }, { 28.4f }), { 6.3f, 5.6f, 1, 1, kGreenFrame, { 0.30f, 0.31f, 0.31f, 0.12f }, 0.6f }, 0x16u, 0x9u);
	glaze(b, left, grid({ 10.2f, 26.8f }, { 17.4f }), { 15.8f, 5.0f, 5, 0, kGreenFrame, kPane, 0.5f }, 0x1u);
	glaze(b, right, grid({ 5.6f, 14.4f, 23.2f, 32.0f }, { 28.4f }), { 7.4f, 5.4f, 2, 1, kWhiteFrame, kPane, 0.6f }, 0x5u, 0x8u);
	glaze(b, right, grid({ 9.0f, 27.6f }, { 18.4f }), { 14.0f, 5.0f, 4, 0, kWhiteFrame, kPane, 0.5f }, 0x2u);
	const Spots few = grid({ 7.4f, 22.6f }, { 9.2f, 18.2f, 28.4f });
	glaze(b, back, few, { 4.2f, 5.0f, 1, 1, kGreenFrame, { 0.19f, 0.22f, 0.15f, 0.12f }, 0.7f }, 0x19u, 0x4u);
	aircons(b, back, { { 15.0f, 20.0f }, { 14.4f, 29.0f }, { 26.8f, 23.6f } });
	nailed(b, front, grid({ 5.4f, 14.9f, 24.4f }, { 17.4f, 28.4f }), 8.0f, 5.4f, 0x35u);
	nailed(b, left, grid({ 7.0f, 18.0f, 29.0f }, { 17.4f, 28.4f }), 8.0f, 5.4f, 0x2bu);
	nailed(b, right, grid({ 6.0f, 18.0f, 30.0f }, { 18.4f, 28.4f }), 8.0f, 5.4f, 0x35u);
	nailed(b, back, few, 4.2f, 5.0f, 0x26u);
	door(b, back.at(14.8f, 0.0f), back.right, 5.6f, 9.4f, { 0.30f, 0.32f, 0.30f, 0.6f, 0.0f, Plaster, 0.0f, 0.0f, 0.0f, 0.0f, 0.35f });

	// The street.
	shop(b, front, 12.0f, w - 1.6f, 0.8f, 9.6f, 4, 1, kWhiteFrame, { 0.86f, 1.0f, 0.90f }, { 0.12f, 0.19f, 0.15f, 0.10f });
	shutter(b, front.at(6.4f, 0.4f), front.right, 9.4f, 9.6f, { 0.62f, 0.63f, 0.62f });
	shop(b, left, 2.0f, 16.6f, 0.8f, 8.2f, 4, 1, kGreenFrame, { 1.0f, 0.96f, 0.80f });
	shop(b, left, 20.2f, 34.8f, 0.8f, 8.2f, 4, 2, kGreenFrame, { 1.0f, 0.96f, 0.80f });
	shop(b, right, 3.0f, l - 3.0f, 0.8f, 7.6f, 7, 3, kWhiteFrame);
	const Tint sky = { 0.09f, 0.32f, 0.42f, 0.92f }, corn = { 0.62f, 0.48f, 0.17f, 0.92f }, lilac = { 0.62f, 0.36f, 0.60f, 0.92f }, mauve = { 0.47f, 0.24f, 0.47f, 0.92f };
	canopy(b, left, 1.0f, 17.4f, sloping(12.0f, 3.6f, 4.8f), 13, sky, corn);
	canopy(b, left, 19.2f, 35.8f, sloping(12.0f, 3.6f, 4.8f), 13, sky, corn);
	canopy(b, right, 1.6f, l - 1.6f, barrel(12.0f, 5.0f, 4.0f), 27, lilac, mauve);

	// Signs, everywhere.
	const Tint ink = { 0.035f, 0.035f, 0.04f, 0.6f, 0.0f, Plaster }, paper = { 0.74f, 0.73f, 0.68f, 0.6f, 0.0f, Plaster }, scarlet = { 0.64f, 0.04f, 0.05f, 0.6f, 0.0f, Plaster }, cobalt = { 0.09f, 0.10f, 0.50f, 0.6f, 0.0f, Plaster }, navy = { 0.05f, 0.09f, 0.18f, 0.6f, 0.0f, Plaster }, sun = { 0.80f, 0.68f, 0.10f, 0.6f, 0.0f, Plaster }, pink = { 0.72f, 0.36f, 0.62f, 0.6f, 0.0f, Plaster }, neon = { 0.10f, 0.80f, 0.10f, 0.6f, 0.0f, Plaster }, bottle = { 0.05f, 0.29f, 0.15f, 0.6f, 0.0f, Plaster }, haze = { 0.45f, 0.60f, 0.55f, 0.6f, 0.0f, Plaster };
	board(b, front.at(17.4f, 12.4f), front.right, kUp, { 13.0f, 4.6f, pink, paper, paper, "OHX", Lantern, 1.0f });
	board(b, right.at(15.0f, 13.8f), right.right, kUp, { 18.0f, 3.6f, bottle, paper, paper, "FCTO", Lantern, 0.8f });
	hungOut(b, { 21.6f, y0 + 0.4f, 26.4f }, kFore, { 5.0f, 17.6f, navy, paper, sun, "mBF", Lantern, 0.4f });
	hungOut(b, { 23.8f, y0 + 0.4f, 13.4f }, kFore, { 9.0f, 5.4f, sun, ink, ink, "ZB", Lantern, 0.4f });
	hungOut(b, { x0 + 0.5f, y1 + 3.4f, 27.4f }, kLeft, { 5.2f, 14.6f, scarlet, paper, paper, "FXB", Lantern, 0.4f });
	hungOut(b, { x0 + 0.5f, y1 + 3.4f, 17.2f }, kLeft, { 5.2f, 5.2f, cobalt, ink, { 0.80f, 0.34f, 0.14f, 0.6f }, "WO", Lantern, 0.4f });
	hungOut(b, { x0 + 0.5f, y1 + 3.4f, 11.6f }, kLeft, { 5.2f, 5.2f, ink, bottle, neon, "T", Neon, 0.4f });
	const float z = top - 2.0f;
	struct Hoarding { Facing side; float at, wide; Board face; };
	const Hoarding hoardings[4] = {
		{ Front, 13.6f, 17.4f, { 17.4f, 11.6f, scarlet, paper, cobalt, "TBO", Lantern, 0.5f } },
		{ Left, 18.6f, 23.4f, { 23.4f, 11.6f, ink, kScaffold, neon, "HFZB", Neon, 0.5f } },
		{ Back, 14.4f, 17.4f, { 17.4f, 8.2f, navy, { 0.66f, 0.24f, 0.08f, 0.6f, 0.0f, Plaster }, paper, "XCH", Lantern, 0.5f } },
		{ Right, 18.4f, 23.4f, { 23.4f, 11.6f, haze, cobalt, { 0.05f, 0.09f, 0.30f, 0.6f }, "HTFO", Lantern, 0.5f } } };
	for (const Hoarding &h : hoardings)
	{
		const WallSide s = sideOf(h.side, x0, x1, y0, y1);
		const float mid = h.face.h * 0.5f + 34.4f;
		board(b, s.at(h.at, mid, 0.2f), s.right, kUp, h.face);
		b.tint = { 0.28f, 0.29f, 0.32f, 0.6f, 0.2f, Scrap, 0.23f, 0.21f, 0.20f };
		b.plaque(s.at(h.at, 40.2f, 0.2f), s.right * -1.0f, kUp, h.wide, 11.6f, 0.4f);
		if (h.side == Back || h.side == Right) // a second strip of another colour
		{
			const bool rear = h.side == Back;
			const float up = rear ? 44.3f : 36.2f, off = rear ? 0.2f : 0.8f;
			b.tint = rear ? Tint{ 0.66f, 0.24f, 0.08f, 0.6f, 0.0f, Plaster } : Tint{ 0.24f, 0.56f, 0.10f, 0.6f, 0.0f, Plaster };
			b.plaque(s.at(h.at, up, off), s.right, kUp, h.wide - (rear ? 0.0f : 1.4f), 3.0f, 0.5f);
			b.tint = rear ? paper : navy;
			writing(b, s.at(h.at, up, off + 0.5f), s.right, kUp, h.wide - 1.4f, 2.7f, "WZOTXW");
			shining(b, rear ? V3{ 1.0f, 0.80f, 0.55f } : V3{ 0.45f, 1.0f, 0.25f }, [&] { writing(b, s.at(h.at, up, off + 0.58f), s.right, kUp, h.wide - 1.4f, 2.7f, "WZOTXW"); });
		}
		b.tint = kScaffold;
		for (float k : { -0.46f, 0.46f })
		{
			bar(b, s.at(h.at + h.wide * k, 45.4f, -0.3f), s.at(h.at + h.wide * k, z, -7.4f), 0.26f);
			bar(b, s.at(h.at + h.wide * k, 46.0f, -0.4f), s.at(h.at + h.wide * k, z, -0.9f), 0.3f);
		}
	}
	fans(b, { 9.4f, -7.0f, z }, kAft, 3, 3.0f, 3.2f);
	fans(b, { -1.0f, -7.0f, z }, kAft, 3, 3.0f, 3.2f);
	b.tint = { 0.46f, 0.45f, 0.41f, 0.9f, 0.0f, Plaster }; // the stairs' hutch
	b.box(-14.0f, -4.8f, -2.6f, 4.4f, z, z + 6.8f);
	b.tint = { 0.50f, 0.49f, 0.45f, 0.9f, 0.0f, Concrete };
	b.box(-14.6f, -4.2f, -3.2f, 5.0f, z + 6.8f, z + 7.5f, 0.15f);
	b.tint = kPane;
	b.plaque({ -4.8f, 0.9f, z + 2.9f }, kOnFront, kUp, 3.0f, 5.6f, 0.2f);

	teamBand(b, plan, 32.6f, 2.0f, 2.4f);
	coils(b, ringOf(grown(plan, 1.8f), 34.6f));
	sandbags(b, { x1 + 5.0f, -13.0f, 0.0f }, { x1 + 5.0f, 12.0f, 0.0f });
	sandbags(b, { x0 - 2.8f, -12.0f, 0.0f }, { x0 - 2.8f, 12.0f, 0.0f });
	for (float s : { -1.0f, 1.0f })
	{
		const float y = s > 0.0f ? y1 + 6.0f : y0 - 5.0f;
		sandbags(b, { 17.0f, y, 0.0f }, { 2.0f, y, 0.0f });
		sandbags(b, { -2.0f, y, 0.0f }, { -17.0f, y, 0.0f });
	}
}

// A hut of bent iron sheets, no two the same colour: a porch in front, a stove's pipe.
void ironHut(Builder &b)
{
	begin(b);
	b.gives(8.0f, 4.0f, 11.0f);
	b.gives(-12.0f, -4.0f, 10.0f);
	const float half = 13.3f, tall = 13.4f, x0 = -19.8f;
	auto section = [&](float x, float out, int n = 16) {
		Ring r;
		for (int k = 0; k <= n; ++k)
		{
			const float a = 3.1415927f * static_cast<float>(k) / static_cast<float>(n), c = std::cos(a);
			r.push_back({ x, (half + out) * std::copysign(std::pow(std::fabs(c), 0.80f), c), (tall + out) * std::pow(std::sin(a) + 1e-6f, 0.86f) });
		}
		return r;
	};
	// Sheets of a few ribs each, no two next to each other of one colour, their grooves nearly black.
	static const Tint sheets[6] = { { 0.40f, 0.52f, 0.51f, 0.6f, 0.0f, Plaster, 0.0f, 0.0f, 0.0f, 0.0f, 0.42f }, { 0.60f, 0.585f, 0.55f, 0.6f, 0.0f, Plaster, 0.0f, 0.0f, 0.0f, 0.0f, 0.50f }, { 0.44f, 0.32f, 0.26f, 0.7f, 0.0f, Plaster, 0.0f, 0.0f, 0.0f, 0.0f, 0.72f },
		{ 0.66f, 0.66f, 0.635f, 0.55f, 0.0f, Plaster, 0.0f, 0.0f, 0.0f, 0.0f, 0.38f }, { 0.33f, 0.45f, 0.45f, 0.6f, 0.0f, Plaster, 0.0f, 0.0f, 0.0f, 0.0f, 0.48f }, { 0.55f, 0.49f, 0.44f, 0.65f, 0.0f, Plaster, 0.0f, 0.0f, 0.0f, 0.0f, 0.62f } };
	static const char *const laid = "3512334015313340043512303540";
	const int ribs = 28;
	const float rib = 39.2f / static_cast<float>(ribs);
	b.tint = { 0.065f, 0.095f, 0.095f, 0.8f, 0.0f, Plaster };
	{
		std::vector<Ring> grooves = { section(x0, -0.35f), section(x0 + 39.2f, -0.35f) };
		Builder::orient(grooves);
		b.loft(grooves, false, false);
	}
	for (int kind = 0; kind < 6; ++kind)
	{
		int first = -1;
		b.stamps.clear();
		for (int i = 0; i < ribs; ++i)
			if (laid[i] - '0' == kind)
			{
				first = first < 0 ? i : first;
				b.stamps.push_back({ b.part, { rib * static_cast<float>(i - first), 0.0f, 0.0f } });
			}
		const float x = x0 + rib * static_cast<float>(first);
		b.tint = sheets[kind];
		std::vector<Ring> ridge = { section(x + rib * 0.10f, -0.36f), section(x + rib * 0.24f, 0.12f), section(x + rib * 0.62f, 0.12f), section(x + rib * 0.76f, -0.36f) };
		Builder::orient(ridge);
		b.loft(ridge, false, false);
	}
	b.use(sheets[0]);
	// The ends, set back under the roof; ribs lying across them, and the roof's own underside.
	b.tint = { 0.12f, 0.15f, 0.15f, 0.8f, 0.0f, Plaster };
	{
		std::vector<Ring> under = { section(-19.9f, -0.6f), section(19.4f, -0.6f) };
		Builder::orient(under);
		for (Ring &r : under)
			std::reverse(r.begin(), r.end());
		b.loft(under, false, false);
	}
	for (float s : { -1.0f, 1.0f })
	{
		const float x = s > 0.0f ? 17.0f : -17.4f;
		const V3 right = s > 0.0f ? kOnFront : kOnBack;
		Line wall;
		for (V3 p : section(0.0f, -0.6f))
			wall.push_back({ p.y * s, p.z });
		if (s < 0.0f)
			std::reverse(wall.begin(), wall.end());
		b.tint = { 0.05f, 0.07f, 0.075f, 0.8f, 0.0f, Plaster };
		b.plaque({ x, 0.0f, 0.0f }, right, kUp, wall, 0.1f);
		b.tint = { 0.27f, 0.36f, 0.365f, 0.65f, 0.0f, Plaster, 0.0f, 0.0f, 0.0f, 0.0f, 0.55f };
		for (int k = 0; k < 9; ++k)
		{
			const float z = 0.6f + 1.4f * static_cast<float>(k), y = (half - 0.7f) * std::pow(std::cos(std::asin(std::min(std::pow((z + 0.6f) / tall, 1.0f / 0.86f), 1.0f))), 0.80f);
			b.plaque({ x + s * 0.1f, 0.0f, z }, right, kUp, y * 2.0f, 0.72f, 0.3f);
		}
		b.tint = sheets[s > 0.0f ? 3 : 0]; // the edge of the last sheet
		std::vector<Ring> hoop = { section(s * 19.6f - 0.25f, -0.62f), section(s * 19.6f - 0.25f, 0.16f), section(s * 19.6f + 0.25f, 0.16f), section(s * 19.6f + 0.25f, -0.62f) };
		++b.shape;
		for (size_t k = 0; k + 1 < hoop[0].size(); ++k)
			for (size_t j = 0; j + 1 < hoop.size(); ++j)
			{
				Ring q = { hoop[j][k], hoop[j + 1][k], hoop[j + 1][k + 1], hoop[j][k + 1] };
				const V3 c = (q[0] + q[1] + q[2] + q[3]) * 0.25f, n = cross(q[1] - q[0], q[2] - q[0]), away = j == 1 ? V3{ 0.0f, c.y, c.z } : V3{ j == 0 ? -1.0f : 1.0f, 0.0f, 0.0f };
				if (dot(n, away) < 0.0f)
					std::reverse(q.begin(), q.end());
				b.face(q);
			}
	}
	auto on = [&](float x, float a) { // a point of the roof, that angle up from the ground on the left; and the way it faces
		const float c = std::cos(a), s = std::sin(a);
		return V3{ x, half * std::copysign(std::pow(std::fabs(c), 0.80f), c), tall * std::pow(s + 1e-6f, 0.86f) };
	};
	b.loose = true; // (what lies on the ribs would shade every rib of the same kind)
	auto patch = [&](float x, float a, float w, float h, Tint tin) { // nailed on, its ribs across the others
		const V3 at = on(x, a), up = unit(on(x, a + 0.06f) - on(x, a - 0.06f)), right = kAft, out = unit(cross(right, up));
		b.tint = { tin.r * 0.25f, tin.g * 0.25f, tin.b * 0.25f, 0.8f, 0.0f, Plaster };
		b.plaque(at - out * 0.1f, right, up, w, h, 0.6f);
		b.tint = { tin.r * 1.12f, tin.g * 1.12f, tin.b * 1.12f, tin.rough, 0.0f, Plaster, 0.0f, 0.0f, 0.0f, 0.0f, tin.rust };
		const int n = std::max(static_cast<int>(h / 1.3f), 2);
		repeat(b, up * (h / static_cast<float>(n)), n);
		b.plaque(at + out * 0.5f - up * (h * 0.5f - h * 0.5f / static_cast<float>(n)), right, up, w, h * 0.55f / static_cast<float>(n), 0.32f);
		b.use(tin);
	};
	patch(12.4f, 0.82f, 8.2f, 5.0f, sheets[3]);
	patch(-10.2f, 1.45f, 8.4f, 6.6f, sheets[1]);
	patch(-0.8f, 2.35f, 8.6f, 4.6f, sheets[0]);
	const Spots places = { { 4.0f, 0.62f }, { -5.2f, 0.62f }, { -14.9f, 0.62f }, { 7.8f, 2.52f }, { -13.4f, 2.52f } };
	for (P2 p : places) // windows that lie in the curve, dark behind their bars
	{
		const V3 at = on(p.x, p.y), up = unit(p.y < 1.57f ? on(p.x, p.y + 0.1f) - on(p.x, p.y - 0.1f) : on(p.x, p.y - 0.1f) - on(p.x, p.y + 0.1f)), right = p.y < 1.57f ? kOnLeft : kFore, out = unit(cross(right, up)), o = at + out * 0.75f;
		b.tint = { 0.19f, 0.20f, 0.20f, 0.6f, 0.0f, Plaster, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f };
		b.plaque(o - out * 1.6f, right, up, 4.8f, 6.4f, 1.6f);
		b.plaque(o - up * 3.3f - out * 0.6f, right, up, 5.6f, 0.7f, 1.2f);
		b.plaque(o + up * 3.2f - out * 0.6f, right, up, 5.4f, 0.6f, 1.0f);
		b.tint = { 0.075f, 0.085f, 0.10f, 0.10f };
		sheet(b, o + out * 0.05f, right, up, 3.5f, 5.0f);
		lit(b, o + out * 0.08f, right, up, 3.4f, 4.9f);
		b.tint = kIron;
		b.plaque(o + up * 0.6f, right, up, 3.5f, 0.35f, 0.3f);
		b.plaque(o, right, up, 0.35f, 5.0f, 0.3f);
		const ByMen men(b);
		b.tint = kNailed;
		for (float k : { -1.0f, 1.0f })
			b.plaque(o + out * (0.4f + 0.1f * k), unit(right + up * (0.95f * k)), unit(up - right * (0.95f * k)), 6.6f, 1.2f, 0.2f);
	}
	// The porch.
	const Tint ribbed = { 0.085f, 0.11f, 0.11f, 0.7f, 0.0f, Plaster }, frame = { 0.13f, 0.19f, 0.19f, 0.6f, 0.0f, Plaster };
	b.tint = ribbed;
	b.box(16.8f, 22.0f, -3.9f, -3.3f, -0.1f, 7.4f);
	b.box(16.8f, 22.0f, 3.3f, 3.9f, -0.1f, 7.4f);
	b.block({ { { 16.6f, -4.5f, 7.6f }, { 16.6f, 4.5f, 7.6f }, { 16.6f, 4.5f, 8.8f }, { 16.6f, -4.5f, 8.8f } }, { { 22.6f, -4.5f, 7.1f }, { 22.6f, 4.5f, 7.1f }, { 22.6f, 4.5f, 7.6f }, { 22.6f, -4.5f, 7.6f } } });
	for (float s : { -1.0f, 1.0f }) // its ribs
	{
		b.tint = sheets[s > 0.0f ? 0 : 5];
		repeat(b, { 0.0f, 0.0f, 1.2f }, 6);
		b.plaque({ 19.2f, s * 3.9f, 0.9f }, s > 0.0f ? kOnLeft : kFore, kUp, 5.2f, 0.7f, 0.25f);
		b.use(ribbed);
	}
	b.tint = sheets[1];
	repeat(b, { 0.0f, 1.24f, 0.0f }, 7);
	b.block({ { { 16.6f, -4.1f, 8.7f }, { 16.6f, -3.4f, 8.7f }, { 16.6f, -3.4f, 9.05f }, { 16.6f, -4.1f, 9.05f } }, { { 22.65f, -4.1f, 7.5f }, { 22.65f, -3.4f, 7.5f }, { 22.65f, -3.4f, 7.85f }, { 22.65f, -4.1f, 7.85f } } });
	b.use(ribbed);
	b.tint = frame;
	for (float y : { -3.6f, 3.6f })
		b.box(21.7f, 22.3f, y - 0.45f, y + 0.45f, -0.1f, 7.4f);
	b.box(21.7f, 22.3f, -4.0f, 4.0f, 6.6f, 7.4f);
	b.tint = { 0.36f, 0.34f, 0.29f, 0.95f, 0.0f, Earth };
	b.box(17.0f, 22.2f, -3.3f, 3.3f, 0.0f, 0.4f);
	door(b, { 17.4f, 0.0f, 0.3f }, kOnFront, 4.6f, 5.6f, { 0.26f, 0.30f, 0.28f, 0.6f, 0.0f, Plaster, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f });
	// The stove's pipe.
	b.tint = { 0.24f, 0.225f, 0.20f, 0.7f, 0.0f, Plaster, 0.0f, 0.0f, 0.0f, 0.0f, 0.55f };
	b.turned({ -10.2f, 0.4f, 12.6f }, { -10.2f, 0.4f, 18.2f }, { { 0.0f, 2.1f }, { 0.24f, 2.0f }, { 0.26f, 1.45f }, { 0.74f, 1.45f }, { 0.74f, 1.95f }, { 0.78f, 1.95f }, { 1.0f, 0.25f } }, 10);
	b.smokes({ -10.2f, 0.4f, 17.4f }, 3.0f);
	b.loose = false;

	{
		const ByMen men(b); // hoops of their colour at both ends
		b.tint = kTeam;
		for (float s : { -1.0f, 1.0f })
		{
			std::vector<Ring> hoop = { section(s * 18.6f - 2.3f, 0.2f), section(s * 18.6f - 2.3f, 0.8f), section(s * 18.6f + 2.3f, 0.8f), section(s * 18.6f + 2.3f, 0.2f) };
			Builder::orient(hoop);
			++b.shape;
			for (size_t k = 0; k + 1 < hoop[0].size(); ++k)
				for (size_t j = 0; j + 1 < hoop.size(); ++j)
				{
					Ring q = { hoop[j][k], hoop[j + 1][k], hoop[j + 1][k + 1], hoop[j][k + 1] };
					const V3 c = (q[0] + q[1] + q[2] + q[3]) * 0.25f, n = cross(q[1] - q[0], q[2] - q[0]), away = j == 1 ? V3{ 0.0f, c.y, c.z } : V3{ c.x - s * 18.6f, 0.0f, 0.0f };
					if (dot(n, away) < 0.0f)
						std::reverse(q.begin(), q.end());
					b.face(q);
				}
		}
	}
	sandbags(b, { 26.6f, -7.0f, 0.0f }, { 26.6f, 7.0f, 0.0f }, 3, 1.4f);
	coils(b, { { -21.0f, 16.4f, 0.1f }, { 21.0f, 16.4f, 0.1f } }, 3.6f);
	coils(b, { { 21.0f, -16.4f, 0.1f }, { -21.0f, -16.4f, 0.1f } }, 3.6f);
	coils(b, { { -22.4f, -12.0f, 0.1f }, { -22.4f, 12.0f, 0.1f } }, 3.6f);
	flagOfTheirs(b, { 0.0f, 0.0f, 12.6f });
}

// A watchtower of grey stone, eight-sided: a gallery round a lit room, a slate roof, a searchlight on the rail.
void watchtower(Builder &b)
{
	begin(b);
	b.gives(19.0f, -12.0f, 20.0f);
	auto eight = [](float r) { return around(0.0f, 0.0f, r, 8); };
	const Tint stone = { 0.36f, 0.34f, 0.305f, 0.9f, 0.0f, Brick, 0.215f, 0.20f, 0.18f }, slate = { 0.285f, 0.275f, 0.265f, 0.85f, 0.0f, Brick, 0.19f, 0.185f, 0.18f }, block = { 0.27f, 0.26f, 0.24f, 0.88f, 0.0f, Plaster }, wood = { 0.17f, 0.165f, 0.16f, 0.8f, 0.0f, Plaster };
	b.tint = block;
	b.loft({ flat(eight(8.0f), -0.3f), flat(eight(8.0f), 1.2f), flat(eight(7.5f), 1.7f) }, false, false);
	b.tint = stone;
	b.loft({ flat(eight(7.6f), 0.0f), flat(eight(7.0f), 18.0f), flat(eight(6.6f), 38.0f) }, false, false);
	for (int i = 0; i < 8; ++i) // here and there a stone stands out
	{
		const float a = 0.7853982f * static_cast<float>(i);
		const V3 out = { std::cos(a), std::sin(a), 0.0f }, right = { -out.y, out.x, 0.0f };
		if (i != 6) // (the door is there)
			roughStones(b, out * 7.22f + kUp * 10.0f, right, out * -0.0333f + kUp, 5.2f, 15.0f, 9, stone, 0.72f);
		if ((i & 1) == 0) // (windows in the others)
			roughStones(b, out * 6.81f + kUp * 25.4f, right, out * -0.02f + kUp, 4.8f, 13.4f, 8, stone, 0.72f);
	}
	for (int i = 0; i < 8; ++i) // the brackets of the gallery
	{
		const float a = 0.7853982f * (static_cast<float>(i) + 0.5f);
		const V3 out = { std::cos(a), std::sin(a), 0.0f }, over = V3{ -out.y, out.x, 0.0f } * 0.55f;
		auto at = [&](float r, float z) { return out * r + kUp * z; };
		b.tint = wood;
		b.block({ { at(6.8f, 32.6f) - over, at(7.6f, 32.6f) - over, at(12.2f, 37.6f) - over, at(6.8f, 37.6f) - over }, { at(6.8f, 32.6f) + over, at(7.6f, 32.6f) + over, at(12.2f, 37.6f) + over, at(6.8f, 37.6f) + over } });
	}
	b.tint = slate;
	b.loft({ flat(eight(6.4f), 36.8f), flat(eight(11.6f), 37.4f), flat(eight(11.7f), 38.5f) }, false, true);
	b.tint = wood;
	b.loft({ flat(eight(11.6f), 37.2f), flat(eight(12.1f), 37.3f), flat(eight(12.1f), 38.7f), flat(eight(11.6f), 38.8f) }, false, false);
	// The room.
	b.tint = block;
	b.loft({ flat(eight(6.8f), 38.4f), flat(eight(6.8f), 39.8f), flat(eight(6.3f), 39.9f) }, false, false);
	b.tint = { 0.72f, 0.72f, 0.70f, 0.14f };
	b.loft({ flat(eight(6.3f), 39.6f), flat(eight(6.3f), 48.6f) }, false, false);
	shining(b, { 1.0f, 0.90f, 0.52f }, [&] { b.loft({ flat(eight(6.38f), 39.8f), flat(eight(6.38f), 48.4f) }, false, false); });
	const Line posts = eight(6.45f);
	for (size_t i = 0; i < posts.size(); ++i)
	{
		const P2 p = posts[i], q = posts[(i + 1u) % posts.size()];
		b.tint = wood;
		b.rod({ p.x, p.y, 38.4f }, { p.x, p.y, 48.8f }, 0.42f, 6);
		bar(b, { p.x, p.y, 45.2f }, { q.x, q.y, 45.2f }, 0.2f);
	}
	// The rail: eight sides of four bars.
	const Line rail = eight(11.7f);
	for (size_t i = 0; i < rail.size(); ++i)
	{
		const P2 p = rail[i], q = rail[(i + 1u) % rail.size()];
		b.tint = kScaffold;
		b.rod({ p.x, p.y, 38.4f }, { p.x, p.y, 43.8f }, 0.34f, 6);
		for (int k = 0; k < 4; ++k)
		{
			const float z = 39.5f + 1.2f * static_cast<float>(k);
			b.tint = k == 3 ? kIron : kScaffold;
			bar(b, { p.x, p.y, z + (k == 3 ? 0.2f : 0.0f) }, { q.x, q.y, z + (k == 3 ? 0.2f : 0.0f) }, k == 3 ? 0.26f : 0.17f);
		}
	}
	// The roof, its slates in nine courses that overlap.
	b.tint = wood;
	b.loft({ flat(eight(6.0f), 47.2f), flat(eight(12.2f), 47.4f), flat(eight(12.3f), 47.9f) }, false, false);
	{
		const float top = 55.3f, foot = 47.8f, wide = 12.4f;
		for (int k = 0; k < 9; ++k)
		{
			const float u = static_cast<float>(k) / 9.0f, v = static_cast<float>(k + 1) / 9.0f;
			b.tint = slate;
			const float shade = 1.0f - 0.07f * static_cast<float>((k * 2) % 3);
			b.tint.r *= shade; b.tint.g *= shade; b.tint.b *= shade;
			const float r0 = wide * (1.0f - u), r1 = std::max(wide * (1.0f - v), 0.3f), z0 = foot + (top - foot) * u, z1 = foot + (top - foot) * v;
			b.loft({ flat(eight(r0 - 0.3f), z0 - 0.1f), flat(eight(r0 + 0.08f), z0), flat(eight(r0 + 0.06f), z0 + 0.3f), flat(eight(r1), z1 + 0.1f) }, false, k == 8);
		}
		b.tint = { 0.29f, 0.285f, 0.27f, 0.8f, 0.0f, Plaster }; // stones along the edge
		b.loft({ flat(eight(wide - 0.1f), foot - 0.35f), flat(eight(wide + 0.45f), foot - 0.25f), flat(eight(wide + 0.45f), foot + 0.55f), flat(eight(wide - 0.5f), foot + 0.85f) }, false, false);
		b.tint = kIron;
		b.turned({ 0.0f, 0.0f, 55.0f }, { 0.0f, 0.0f, 56.6f }, { { 0.0f, 0.8f }, { 0.35f, 0.5f }, { 0.4f, 0.75f }, { 0.7f, 0.6f }, { 1.0f, 0.05f } }, 8);
	}
	// Windows half way up, a door at the back.
	for (int i = 0; i < 4; ++i)
	{
		const float a = 0.7853982f * static_cast<float>(i * 2 + 1);
		const V3 out = { std::cos(a), std::sin(a), 0.0f }, right = { -out.y, out.x, 0.0f }, at = out * 6.75f + kUp * 24.2f;
		b.tint = { 0.13f, 0.135f, 0.145f, 0.6f, 0.0f, Plaster };
		b.plaque(at - out * 0.4f, right, kUp, 3.3f, 8.2f, 0.8f);
		b.tint = block;
		b.plaque(at - kUp * 4.4f - out * 0.3f, right, kUp, 4.0f, 0.7f, 1.3f);
		b.plaque(at + kUp * 4.5f - out * 0.3f, right, kUp, 4.0f, 0.9f, 1.0f);
		b.tint = { 0.42f, 0.47f, 0.52f, 0.10f };
		sheet(b, at + out * 0.43f, right, kUp, 2.5f, 7.4f);
		lit(b, at + out * 0.44f, right, kUp, 2.4f, 7.2f);
		b.tint = { 0.13f, 0.135f, 0.145f, 0.6f, 0.0f, Plaster };
		b.plaque(at + out * 0.4f, right, kUp, 0.26f, 7.4f, 0.2f);
		for (float z : { -1.9f, 0.0f, 1.9f })
			b.plaque(at + out * 0.4f + kUp * z, right, kUp, 2.5f, 0.26f, 0.2f);
		const ByMen men(b);
		b.tint = kNailed;
		for (float k : { -0.9f, 0.1f, 1.0f })
			b.plaque(at + out * 0.6f + right * k, unit(right + kUp * (0.10f * k)), unit(kUp - right * (0.10f * k)), 0.75f, 7.6f, 0.2f);
	}
	door(b, { 0.0f, -7.55f, 0.6f }, kFore, 4.4f, 8.6f, { 0.30f, 0.14f, 0.10f, 0.65f, 0.0f, Wood });
	b.tint = block;
	b.box(-3.4f, 3.4f, -10.4f, -7.4f, 0.0f, 0.7f, 0.15f);
	{
		// The searchlight.
		b.loose = true;
		const V3 at = { 5.4f, 12.4f, 42.6f }, to = unit(V3{ 0.16f, 1.0f, -0.12f });
		b.tint = { 0.17f, 0.17f, 0.185f, 0.5f, 0.0f, Plaster };
		b.turned(at - to * 1.6f, at + to * 3.0f, { { 0.0f, 0.9f }, { 0.1f, 1.7f }, { 0.36f, 1.9f }, { 0.38f, 2.05f }, { 0.44f, 2.05f }, { 0.46f, 1.95f }, { 0.94f, 2.1f }, { 0.95f, 2.3f }, { 1.0f, 2.3f }, { 1.0f, 1.9f }, { 0.93f, 1.85f } }, 14, false);
		b.tint = { 0.86f, 0.84f, 0.56f, 0.12f };
		b.turned(at + to * 2.3f, at + to * 2.8f, { { 0.0f, 1.86f }, { 0.5f, 1.86f }, { 1.0f, 0.0f } }, 14, false);
		const V3 side = unit(cross(to, kUp)), up = cross(side, to);
		shining(b, { 1.0f, 0.95f, 0.72f }, [&] { ++b.shape; Ring disc; for (P2 p : around(0.0f, 0.0f, 1.8f, 10)) disc.push_back(at + to * 2.95f + side * -p.x + up * p.y); b.face(disc); });
		b.tint = kIron;
		b.rod({ 5.0f, 11.4f, 40.0f }, at, 0.4f, 6);
		b.loose = false;
	}

	{
		const ByMen men(b);
		b.tint = kTeam;
		b.loft({ flat(eight(12.2f), 47.0f), flat(eight(13.5f), 47.1f), flat(eight(13.5f), 48.5f), flat(eight(12.0f), 48.8f) }, true, false);
	}
	coils(b, { { 9.0f, -6.0f, 49.3f }, { 9.0f, 6.0f, 49.3f }, { 6.0f, 9.0f, 49.3f }, { -6.0f, 9.0f, 49.3f }, { -9.0f, 6.0f, 49.3f }, { -9.0f, -6.0f, 49.3f }, { -6.0f, -9.0f, 49.3f }, { 6.0f, -9.0f, 49.3f }, { 9.0f, -6.0f, 49.3f } }, 3.2f);
	const float r = 12.4f;
	for (float s : { -1.0f, 1.0f })
	{
		sandbags(b, { s * r, -r, 0.0f }, { s * r, r, 0.0f }, 3, 1.5f);
		sandbags(b, { -r + 2.6f, s * r, 0.0f }, { r - 2.6f, s * r, 0.0f }, 3, 1.5f);
	}
	coils(b, ringOf(rect(-r, r, -r, r), 3.6f), 3.2f);
	flagOfTheirs(b, { 0.0f, 0.0f, 54.4f });
}

// Sheets of iron nailed over holes in a wall: where, how wide and high, how far turned.
struct Scraps { float a, z, w, h, tilt; int tint; };
void scraps(Builder &b, const WallSide &s, const std::vector<Scraps> &all)
{
	static const Tint tins[4] = { { 0.34f, 0.335f, 0.32f, 0.6f, 0.0f, Scrap, 0.28f, 0.245f, 0.21f }, { 0.20f, 0.21f, 0.21f, 0.6f, 0.0f, Scrap, 0.17f, 0.155f, 0.14f }, { 0.42f, 0.39f, 0.32f, 0.7f, 0.0f, Scrap, 0.31f, 0.27f, 0.20f }, { 0.27f, 0.245f, 0.22f, 0.75f, 0.0f, Scrap, 0.24f, 0.16f, 0.12f } };
	for (const Scraps &p : all)
	{
		const V3 right = unit(s.right + kUp * p.tilt), up = unit(kUp - s.right * p.tilt), o = s.at(p.a, p.z);
		b.tint = tins[p.tint];
		b.plaque(o, right, up, p.w, p.h, 0.32f + 0.05f * static_cast<float>(p.tint));
		b.tint = kIron;
		b.stamps.clear();
		for (float i : { -0.42f, 0.42f })
			for (float k : { -0.42f, 0.42f })
				b.stamps.push_back({ b.part, right * (p.w * i) + up * (p.h * k) });
		b.plaque(o + s.out() * 0.3f, right, up, 0.36f, 0.36f, 0.35f);
		b.use(kIron);
	}
}

// A warehouse on the quay: tall boards bleached and mossy, two sliding doors, a flat roof of riveted plates.
void plankStore(Builder &b)
{
	begin(b);
	b.gives(-6.0f, -8.0f, 14.0f);
	b.gives(10.0f, 16.0f, 12.0f);
	const float rx0 = -25.4f, rx1 = 19.7f, ry0 = -24.6f, ry1 = 28.2f, x0 = -20.4f, x1 = 16.6f, y0 = -21.6f, y1 = 25.2f, roof = 25.6f;
	const Tint boards = { 0.47f, 0.41f, 0.315f, 0.9f, 0.0f, Wood }, mossy = { 0.345f, 0.325f, 0.235f, 0.9f, 0.0f, Wood }, slats = { 0.50f, 0.45f, 0.35f, 0.9f, 0.0f, Wall }, plates = { 0.175f, 0.17f, 0.155f, 0.7f, 0.0f, Deck, 0.135f, 0.165f, 0.17f, 0.9f, 0.45f }, edge = { 0.13f, 0.19f, 0.21f, 0.55f, 0.0f, Plaster, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f }, dark = { 0.13f, 0.12f, 0.10f, 0.9f, 0.0f, Wood };
	b.tint = dark;
	b.box(x0, x1, y0, y1, -0.3f, 21.0f);
	const WallSide front = sideOf(Front, x0, x1, y0, y1), left = sideOf(Left, x0, x1, y0, y1), back = sideOf(Back, x0, x1, y0, y1), right = sideOf(Right, x0, x1, y0, y1);
	for (const WallSide &s : { front, left, back, right }) // boards, each a little longer or further out than the next
	{
		const float wide = 2.62f;
		const int n = static_cast<int>(s.width / wide);
		const float step = s.width / static_cast<float>(n);
		for (int kind = 0; kind < 4; ++kind)
		{
			b.stamps.clear();
			for (int i = 0; i < n; ++i)
				if ((i * 7 + i / 3) % 4 == kind)
					b.stamps.push_back({ b.part, s.right * (step * static_cast<float>(i)) });
			b.tint = kind == 2 ? mossy : boards;
			const float shade = 0.84f + 0.11f * static_cast<float>(kind), low = 0.15f * static_cast<float>(kind);
			b.tint.r *= shade; b.tint.g *= shade; b.tint.b *= shade;
			b.plaque(s.at(step * 0.5f, 10.3f + low * 0.5f), s.right, kUp, step * 0.95f, 20.9f - low, 0.25f + 0.09f * static_cast<float>(kind));
		}
		b.tint = kIron; // the heads of their nails
		repeat(b, s.right * step, n);
		b.plaque(s.at(step * 0.5f, 17.6f, 0.2f), s.right, kUp, 0.55f, 0.55f, 0.45f);
		b.use(dark);
	}
	// The roof's skirt of slats, its edge, the plates with their straps.
	b.tint = slats;
	b.loft({ rectAt(x0 + 1.0f, x1 - 1.0f, y0 + 1.0f, y1 - 1.0f, 19.9f), rectAt(rx0 + 0.6f, rx1 - 0.6f, ry0 + 0.6f, ry1 - 0.6f, 19.6f), rectAt(rx0 + 0.6f, rx1 - 0.6f, ry0 + 0.6f, ry1 - 0.6f, 24.6f) }, false, false);
	b.tint = edge;
	b.loft({ rectAt(rx0 + 0.4f, rx1 - 0.4f, ry0 + 0.4f, ry1 - 0.4f, 24.2f), rectAt(rx0, rx1, ry0, ry1, 24.3f), rectAt(rx0, rx1, ry0, ry1, roof), rectAt(rx0 + 0.7f, rx1 - 0.7f, ry0 + 0.7f, ry1 - 0.7f, roof + 0.25f) }, false, false);
	b.tint = plates;
	stripe(b, rx0 + 0.6f, rx1 - 0.6f, ry0 + 0.6f, ry1 - 0.6f, roof + 0.2f);
	b.tint = { 0.215f, 0.21f, 0.19f, 0.7f, 0.0f, Plaster, 0.0f, 0.0f, 0.0f, 0.0f, 0.6f };
	const float mx = (rx0 + rx1) * 0.5f, my = (ry0 + ry1) * 0.5f, w = rx1 - rx0, d = ry1 - ry0;
	const V3 across[5] = { { rx1 - 2.2f, my, 0.0f }, { rx0 + 2.2f, my, 0.0f }, { 4.6f, my, 0.0f }, { -10.8f, my, 0.0f }, { 0.0f, 0.0f, 0.0f } }, along[3] = { { mx, ry0 + 2.2f, 0.0f }, { mx, ry1 - 2.2f, 0.0f }, { mx, my, 0.0f } };
	for (int i = 0; i < 4; ++i)
		b.plaque(across[i] + kUp * (roof + 0.2f), kFore, kLeft, 1.9f, d - 1.8f, 0.22f);
	for (const V3 &p : along)
		b.plaque(p + kUp * (roof + 0.2f), kFore, kLeft, w - 1.8f, 1.9f, 0.27f);
	b.tint = { 0.06f, 0.06f, 0.058f, 0.7f, 0.0f, Plaster };
	for (int i = 0; i < 4; ++i) // rivets, large enough to be seen
	{
		repeat(b, { 0.0f, 3.0f, 0.0f }, 17);
		b.plaque({ across[i].x, ry0 + 2.4f, roof + 0.4f }, kFore, kLeft, 0.7f, 0.7f, 0.22f);
	}
	for (const V3 &p : along)
	{
		repeat(b, { 3.0f, 0.0f, 0.0f }, 14);
		b.plaque({ rx0 + 3.0f, p.y, roof + 0.45f }, kFore, kLeft, 0.7f, 0.7f, 0.22f);
	}
	b.use(plates);

	// The left: two doors that slide on a rail, a board over them, a ladder to the roof.
	const Tint door_ = { 0.52f, 0.42f, 0.28f, 0.9f, 0.0f, Wood }, brace = { 0.36f, 0.29f, 0.19f, 0.88f, 0.0f, Wood };
	for (float a : { 11.6f, 25.0f })
	{
		b.tint = door_;
		b.plaque(left.at(a, 9.6f, 0.4f), left.right, kUp, 13.0f, 18.4f, 0.5f);
		b.tint = brace;
		for (float z : { 1.4f, 9.6f, 17.8f })
			b.plaque(left.at(a, z, 0.9f), left.right, kUp, 12.6f, 1.2f, 0.3f);
		for (float k : { -5.9f, 5.9f })
			b.plaque(left.at(a + k, 9.6f, 0.9f), left.right, kUp, 1.1f, 18.0f, 0.28f);
		const V3 slant = unit(left.right * (a < 20.0f ? 11.0f : -11.0f) + kUp * 7.4f);
		b.plaque(left.at(a, 5.5f, 0.9f), slant, unit(cross(left.out(), slant)), 13.4f, 1.0f, 0.24f);
	}
	b.tint = kOldIron;
	b.plaque(left.at(18.3f, 19.3f, 0.4f), left.right, kUp, 29.0f, 0.9f, 1.1f);
	for (float a : { 17.4f, 19.2f })
		b.plaque(left.at(a, 8.6f, 1.2f), left.right, kUp, 0.4f, 3.4f, 0.5f);
	const Tint chalk = { 0.58f, 0.57f, 0.52f, 0.7f, 0.0f, Plaster, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f }, warning = { 0.46f, 0.11f, 0.08f, 0.6f, 0.0f, Plaster };
	board(b, { -1.2f, ry1 - 0.5f, 22.2f }, kOnLeft, kUp, { 14.0f, 5.0f, chalk, { 0.20f, 0.30f, 0.24f, 0.6f, 0.0f, Plaster }, { 0.24f, 0.26f, 0.25f, 0.7f }, "BZTOW", Dead, 0.9f });
	board(b, left.at(8.4f, 10.8f, 1.2f), left.right, kUp, { 3.6f, 2.2f, kWhite, kIron, kBlack, "WW", Dead, 0.15f });
	board(b, left.at(24.0f, 13.2f, 1.2f), left.right, kUp, { 3.6f, 2.4f, warning, kIron, kWhite, "XZ", Dead, 0.15f });
	ladder(b, left.at(2.0f, 7.0f, 1.5f), { 14.6f, ry1 + 0.9f, 28.2f }, left.right, 2.6f);
	b.tint = kIron;
	board(b, front.at(29.4f, 13.4f, 0.4f), front.right, kUp, { 4.4f, 5.0f, warning, kWhiteTin, kWhite, "XT", Dead, 0.2f });
	board(b, right.at(23.4f, 13.4f, 0.4f), right.right, kUp, { 4.4f, 5.0f, warning, kWhiteTin, kWhite, "XT", Dead, 0.2f });
	shining(b, { 1.0f, 0.80f, 0.40f }, [&] { // light through the chinks of the doors
		b.box(-1.9f, -1.6f, y1 + 0.95f, y1 + 1.0f, 0.8f, 18.4f);
		sheet(b, left.at(18.3f, 0.5f, 1.0f), left.right, kUp, 24.0f, 0.5f);
	});
	// Timber stacked behind it.
	const Tint fresh = { 0.52f, 0.325f, 0.145f, 0.75f, 0.0f, Wood };
	for (int i = 0; i < 9; ++i)
	{
		const float k = static_cast<float>(i % 3), z = 0.3f + 1.75f * static_cast<float>(i / 3), shift = 1.3f * static_cast<float>((i * 5) % 4);
		b.tint = fresh;
		const float shade = 0.82f + 0.09f * static_cast<float>((i * 7) % 4);
		b.tint.r *= shade; b.tint.g *= shade; b.tint.b *= shade;
		b.box(-25.6f + 1.65f * k, -24.1f + 1.65f * k, -21.0f + shift, 7.0f + shift * 1.4f, z, z + 1.55f, 0.12f);
	}
	b.tint = brace;
	for (float y : { -15.0f, 1.0f })
		b.box(-26.0f, -20.6f, y, y + 0.9f, 0.0f, 0.4f);
	for (int i = 0; i < 4; ++i)
	{
		b.tint = fresh;
		b.box(-25.0f + 1.5f * static_cast<float>(i % 2), -23.6f + 1.5f * static_cast<float>(i % 2), -20.4f, -9.0f, 5.7f + 1.45f * static_cast<float>(i / 2), 7.05f + 1.45f * static_cast<float>(i / 2), 0.12f);
	}

	// On the roof: a ventilator, two red hatches with bars, three grilles, holes with boards over them.
	b.tint = { 0.34f, 0.365f, 0.38f, 0.55f, 0.0f, Plaster, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f };
	b.turned({ 11.3f, 20.5f, roof }, { 11.3f, 20.5f, 32.4f }, { { 0.0f, 2.9f }, { 0.05f, 2.4f }, { 0.44f, 2.4f }, { 0.46f, 2.6f }, { 0.52f, 2.6f }, { 0.54f, 2.4f }, { 1.0f, 2.4f } }, 8);
	b.tint = kBore;
	for (int i = 0; i < 8; i += 2)
	{
		const float a = 0.7853982f * static_cast<float>(i);
		const V3 out = { std::cos(a), std::sin(a), 0.0f };
		b.plaque(V3{ 11.3f, 20.5f, 30.6f } + out * 2.2f, { -out.y, out.x, 0.0f }, kUp, 1.2f, 1.7f, 0.1f);
	}
	b.tint = edge;
	b.turned({ 11.3f, 20.5f, 32.2f }, { 11.3f, 20.5f, 33.8f }, { { 0.0f, 3.0f }, { 0.2f, 3.0f }, { 1.0f, 0.3f } }, 8);
	const Tint brick = { 0.36f, 0.145f, 0.115f, 0.7f, 0.0f, Plaster, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f };
	for (P2 p : { P2{ 10.9f, -5.6f }, P2{ -9.7f, 20.2f } })
	{
		b.tint = brick;
		b.box(p.x - 3.2f, p.x + 3.2f, p.y - 4.5f, p.y + 4.5f, roof, roof + 1.9f, 0.15f);
		b.tint = kWhiteTin;
		b.frame(p.x - 3.0f, p.x + 3.0f, p.y - 4.3f, p.y + 4.3f, roof + 1.85f, 0.45f, 0.35f);
		b.tint = kGrille;
		b.plaque({ p.x, p.y, roof + 1.9f }, kFore, kLeft, 5.0f, 7.6f, 0.05f);
		b.tint = { 0.25f, 0.165f, 0.145f, 0.7f, 0.0f, Plaster };
		repeat(b, { 0.0f, 1.26f, 0.0f }, 6);
		b.plaque({ p.x, p.y - 3.15f, roof + 1.9f }, kFore, kLeft, 5.0f, 0.6f, 0.3f);
		b.use(brick);
	}
	for (float y : { 12.0f, 1.9f, -8.2f })
	{
		b.tint = kWhiteTin;
		b.frame(-5.8f, -1.0f, y - 2.4f, y + 2.4f, roof + 0.2f, 0.55f, 0.6f);
		b.tint = { 0.05f, 0.09f, 0.10f, 0.5f };
		stripe(b, -5.4f, -1.4f, y - 2.0f, y + 2.0f, roof + 0.3f);
		b.tint = kWhiteTin;
		repeat(b, { 0.9f, 0.0f, 0.0f }, 4);
		b.plaque({ -4.75f, y, roof + 0.3f }, kFore, kLeft, 0.34f, 4.2f, 0.32f);
		b.use(kWhiteTin);
	}
	for (int i = 0; i < 2; ++i)
	{
		const V3 at = i ? V3{ -16.2f, 11.6f, roof + 0.3f } : V3{ 13.0f, -18.0f, roof + 0.3f };
		b.tint = kBore;
		++b.shape;
		Ring hole;
		for (int k = 0; k < 9; ++k)
		{
			const float a = 0.6981317f * static_cast<float>(k), q = 3.6f + 1.3f * std::sin(2.6f * static_cast<float>(k) + static_cast<float>(i));
			hole.push_back(at + V3{ q * 0.8f * std::cos(a), q * 1.1f * std::sin(a), 0.22f });
		}
		b.face(hole);
		b.tint = { 0.34f, 0.24f, 0.17f, 0.88f, 0.0f, Wood };
		const float turn = i ? 0.22f : 0.5f;
		for (int k = 0; k < 3; ++k)
		{
			const V3 way = unit(V3{ -turn - 0.08f * static_cast<float>(k), 1.0f, 0.0f });
			b.plaque(at + V3{ 1.75f * static_cast<float>(k - 1), 0.0f, 0.15f }, cross(way, kUp), way, 1.55f, 9.0f - 0.8f * static_cast<float>(k), 0.4f);
		}
	}

	teamBand(b, rect(rx0 + 0.3f, rx1 - 0.3f, ry0 + 0.3f, ry1 - 0.3f), 22.4f, 2.0f, 2.3f);
	sandbags(b, { -21.8f, -19.0f, roof + 0.2f }, { -21.8f, 7.0f, roof + 0.2f }, 4, 1.7f);
	sandbags(b, { 11.0f, y1 + 5.2f, 0.0f }, { -15.0f, y1 + 5.2f, 0.0f });
	sandbags(b, { 11.0f, y0 - 4.2f, 0.0f }, { -15.0f, y0 - 4.2f, 0.0f });
	coils(b, { { 17.6f, 2.0f, roof + 0.2f }, { 17.6f, 15.0f, roof + 0.2f } });
	coils(b, { { 6.0f, ry1 - 3.0f, roof + 0.2f }, { -4.0f, ry1 - 3.0f, roof + 0.2f } });
	coils(b, { { 13.0f, ry0 + 2.6f, roof + 0.2f }, { -14.0f, ry0 + 2.6f, roof + 0.2f } });
	coils(b, { { -22.4f, 24.0f, roof + 0.2f }, { -22.4f, 12.0f, roof + 0.2f } });
	coils(b, { { x1 + 2.4f, -14.0f, 0.2f }, { x1 + 2.4f, 18.0f, 0.2f } });
	coils(b, { { x0 - 2.0f, 23.0f, 0.2f }, { x0 - 2.0f, 12.0f, 0.2f } });
	flagOfTheirs(b, { -16.8f, -14.9f, 24.6f });
}

// A long shed of grey ribbed iron by the water, patched all over, its roof of dark boards bent down at the back.
void ironStore(Builder &b)
{
	begin(b);
	b.gives(18.0f, -8.0f, 14.0f);
	b.gives(-20.0f, 8.0f, 15.0f);
	b.gives(2.0f, 18.0f, 9.0f);
	const float x0 = -38.0f, x1 = 38.0f, y = 20.6f, bend = -11.8f, zf = 28.4f, zb = 29.4f, zr = 24.0f;
	const Tint clad = { 0.30f, 0.305f, 0.31f, 0.6f, 0.0f, Plaster, 0.0f, 0.0f, 0.0f, 0.0f, 0.24f }, rib = { 0.44f, 0.445f, 0.45f, 0.55f, 0.0f, Plaster, 0.0f, 0.0f, 0.0f, 0.0f, 0.30f }, deck = { 0.165f, 0.135f, 0.115f, 0.88f, 0.0f, Boards }, lip = { 0.13f, 0.10f, 0.085f, 0.8f, 0.0f, Wood };
	auto roofAt = [&](float x) { return x > bend ? zb + (zf - zb) * (x - bend) / (x1 - bend) : zb + (zr - zb) * (bend - x) / (bend - x0); };
	b.tint = clad;
	b.slab({ { x0, -0.3f }, { x1, -0.3f }, { x1, zf }, { bend, zb }, { x0, zr } }, -y, y);
	const WallSide front = sideOf(Front, x0, x1, -y, y), left = sideOf(Left, x0, x1, -y, y), back = sideOf(Back, x0, x1, -y, y), right = sideOf(Right, x0, x1, -y, y);
	b.tint = rib;
	const float step = 1.52f;
	for (int i = 0; i < 2; ++i) // the ribs of the walls
	{
		const WallSide &s = i ? back : front;
		const float h = i ? zr : zf;
		repeat(b, s.right * step, 27);
		b.plaque(s.at(0.84f, h * 0.5f), s.right, kUp, 0.78f, h, 0.34f);
	}
	b.use(rib);
	for (float side : { -1.0f, 1.0f })
		for (int part = 0; part < 7; ++part) // lengths of the same height, as the roof falls
		{
			const int from = part < 1 ? 0 : 32 + (part - 1) * 3, to = part < 1 ? 32 : from + 3;
			if (from >= 50)
				break;
			const WallSide &s = side > 0.0f ? left : right;
			const float xa = x1 - step * (static_cast<float>(from) + 0.5f), h = std::min(roofAt(x1 - step * static_cast<float>(from)), roofAt(x1 - step * static_cast<float>(std::min(to, 50)))) - 0.1f;
			b.stamps.clear();
			for (int i = from; i < std::min(to, 50); ++i)
				b.stamps.push_back({ b.part, { -step * static_cast<float>(i - from), 0.0f, 0.0f } });
			b.plaque({ xa, side * y, h * 0.5f }, s.right, kUp, 0.78f, h, 0.34f);
			b.use(rib);
		}
	b.tint = { 0.28f, 0.26f, 0.24f, 0.9f, 0.0f, Concrete };
	b.loft({ rectAt(x0 - 0.8f, x1 + 0.8f, -y - 0.8f, y + 0.8f, -0.3f), rectAt(x0 - 0.8f, x1 + 0.8f, -y - 0.8f, y + 0.8f, 1.2f), rectAt(x0, x1, -y, y, 1.5f) }, false, false);
	// The roof: two slopes of boards, their edges.
	const float o = 0.95f;
	b.tint = lip;
	b.slab({ { x0 - o, zr - 0.6f }, { bend, zb - 0.4f }, { x1 + o, zf - 0.4f }, { x1 + o, zf + 0.7f }, { bend, zb + 0.75f }, { x0 - o, zr + 0.55f } }, -y - o, y + o);
	b.tint = deck;
	++b.shape;
	b.face({ { bend, -y - o + 0.3f, zb + 0.85f }, { x1 + o - 0.3f, -y - o + 0.3f, zf + 0.8f }, { x1 + o - 0.3f, y + o - 0.3f, zf + 0.8f }, { bend, y + o - 0.3f, zb + 0.85f } });
	b.face({ { x0 - o + 0.3f, -y - o + 0.3f, zr + 0.65f }, { bend, -y - o + 0.3f, zb + 0.85f }, { bend, y + o - 0.3f, zb + 0.85f }, { x0 - o + 0.3f, y + o - 0.3f, zr + 0.65f } });
	for (int k = 0; k < 2; ++k) // laths that hold the boards down, some darker
	{
		b.stamps.clear();
		for (int i = k; i < 9; i += 2)
		{
			const float x = -33.0f + 8.4f * static_cast<float>(i);
			b.stamps.push_back({ b.part, { x + 33.0f - 8.4f * static_cast<float>(k), 0.0f, roofAt(x) - roofAt(-33.0f + 8.4f * static_cast<float>(k)) } });
		}
		b.tint = { 0.12f + 0.06f * static_cast<float>(k), 0.10f + 0.048f * static_cast<float>(k), 0.085f + 0.04f * static_cast<float>(k), 0.85f, 0.0f, Wood };
		b.plaque({ -33.0f + 8.4f * static_cast<float>(k), 0.0f, roofAt(-33.0f + 8.4f * static_cast<float>(k)) + 0.75f }, kFore, kLeft, 0.8f, (y + o) * 2.0f - 1.2f, 0.3f);
	}
	b.use(deck);
	// A light in it, and boards nailed over the holes.
	const float lz = roofAt(26.6f) + 0.7f;
	b.tint = kDarkTin; b.tint.kind = Plaster;
	b.box(22.4f, 30.8f, -4.8f, 4.8f, lz - 0.4f, lz + 1.5f, 0.2f);
	b.tint = { 0.24f, 0.27f, 0.265f, 0.12f };
	for (float s : { -1.0f, 1.0f })
	{
		sheet(b, { 26.6f, s * 2.1f, lz + 1.54f }, kFore, kLeft, 7.0f, 3.7f);
		lit(b, { 26.6f, s * 2.1f, lz + 1.55f }, kFore, kLeft, 6.8f, 3.6f);
	}
	b.tint = kWhiteTin;
	b.frame(22.9f, 30.3f, -4.3f, 4.3f, lz + 1.45f, 0.4f, 0.3f);
	b.box(23.0f, 30.2f, -0.25f, 0.25f, lz + 1.45f, lz + 1.75f);
	const Tint moss = { 0.27f, 0.235f, 0.155f, 0.88f, 0.0f, Wood }, slate = { 0.19f, 0.19f, 0.17f, 0.88f, 0.0f, Wood };
	struct Plank { float x, y, turn, w, l; bool mossy; };
	for (const Plank &p : { Plank{ 18.0f, 14.6f, 0.18f, 3.0f, 17.0f, true }, Plank{ 21.0f, 15.8f, 0.12f, 2.8f, 16.0f, true }, Plank{ 17.4f, 16.6f, -0.62f, 3.0f, 12.0f, false }, Plank{ 14.6f, 14.8f, -0.55f, 2.8f, 11.0f, false }, Plank{ -26.0f, -13.0f, 0.24f, 2.8f, 13.0f, false }, Plank{ -23.0f, -14.0f, 0.18f, 2.8f, 12.0f, true } })
	{
		const float slope = p.x > bend ? (zf - zb) / (x1 - bend) : (zb - zr) / (bend - x0);
		const V3 fore = unit(V3{ 1.0f, 0.0f, slope }), way = unit(fore * std::cos(p.turn) + kLeft * std::sin(p.turn)), n = unit(cross(fore, kLeft));
		b.tint = p.mossy ? moss : slate;
		b.plaque({ p.x, p.y, roofAt(p.x) + (p.mossy ? 0.75f : 1.0f) }, unit(cross(way, n)), way, p.w, p.l, 0.45f);
	}

	b.loose = true; // (what hangs on the walls would shade every rib alike)
	// Windows in the front, the back and half the flanks.
	const Pane small = { 4.0f, 3.9f, 1, 1, kWhiteFrame, { 0.14f, 0.225f, 0.28f, 0.10f }, 0.6f };
	WallSide f = front, l = left, k = back, r = right;
	for (WallSide *s : { &f, &l, &k, &r })
		s->from = s->at(0.0f, 0.0f, 0.3f);
	const Spots ends = grid({ 11.0f, 28.6f }, { 9.4f, 19.6f }), flank = grid({ 11.4f, 24.6f }, { 9.4f, 19.6f }), far = { { 51.4f, 9.4f }, { 64.6f, 9.4f }, { 51.4f, 17.6f }, { 64.6f, 17.4f } };
	glaze(b, f, ends, small, 0xeu);
	glaze(b, k, ends, small, 0x7u);
	glaze(b, l, flank, small, 0xdu);
	glaze(b, r, far, small, 0xbu);
	auto crossed = [&](const WallSide &s, const Spots &at) {
		const ByMen men(b);
		put(b, s, at);
		b.tint = kNailed;
		for (float t : { -1.0f, 1.0f })
			b.plaque(s.at(at[0].x, at[0].y, 0.7f + 0.12f * t), unit(s.right + kUp * t), unit(kUp - s.right * t), 7.0f, 1.4f, 0.2f);
		b.use(kNailed);
	};
	crossed(f, ends);
	crossed(k, ends);
	crossed(l, flank);
	crossed(r, far);
	// Doors: one of iron over a loading step on either side, two teal leaves on the right.
	const Tint yellow = { 0.72f, 0.54f, 0.08f, 0.6f, 0.0f, Plaster }, warning = { 0.50f, 0.10f, 0.08f, 0.6f, 0.0f, Plaster };
	for (int i = 0; i < 2; ++i)
	{
		const WallSide &s = i ? r : l;
		const float a = i ? 32.0f : 44.0f;
		b.tint = kBlackFrame;
		b.plaque(s.at(a, 7.0f), s.right, kUp, 9.4f, 11.2f, 0.45f);
		b.tint = { 0.46f, 0.48f, 0.49f, 0.5f, 0.0f, Plaster, 0.0f, 0.0f, 0.0f, 0.0f, 0.42f };
		b.plaque(s.at(a, 7.4f, 0.45f), s.right, kUp, 8.2f, 9.8f, 0.3f);
		b.tint = kBore;
		b.plaque(s.at(a - 0.2f, 8.4f, 0.75f), s.right, kUp, 2.0f, 1.3f, 0.12f);
		b.tint = kCast;
		b.plaque(s.at(a, 1.0f, -0.3f), s.right, kUp, 9.6f, 2.2f, 3.2f, 0.2f);
		b.tint = kRubber;
		for (float k : { -3.6f, 0.0f, 3.6f })
			b.plaque(s.at(a + k, 1.2f, 2.9f), s.right, kUp, 1.2f, 1.4f, 0.4f);
		board(b, s.at(a, 14.6f, 0.1f), s.right, kUp, { 4.6f, 3.4f, yellow, kBlackFrame, kBlack, "XZ", Dead, 0.25f });
	}
	const Tint teal = { 0.07f, 0.24f, 0.30f, 0.6f, 0.0f, Plaster, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f };
	for (float a : { 14.6f, 18.8f })
		door(b, r.at(a, 0.4f), right.right, 4.0f, 9.0f, teal);
	board(b, l.at(65.0f, 14.4f, 0.1f), left.right, kUp, { 5.0f, 3.2f, kWhite, kIron, warning, "TX", Dead, 0.2f });
	board(b, r.at(16.7f, 13.4f, 0.1f), right.right, kUp, { 5.0f, 3.2f, kWhite, kIron, warning, "TX", Dead, 0.2f });
	scraps(b, l, { { 3.4f, 19.0f, 6.0f, 12.0f, 0.0f, 1 }, { 3.4f, 9.4f, 5.4f, 5.0f, 0.0f, 0 }, { 18.2f, 4.2f, 8.4f, 6.0f, -0.12f, 2 }, { 33.0f, 3.6f, 6.6f, 5.6f, 0.02f, 0 }, { 45.4f, 22.0f, 5.0f, 9.4f, 0.4f, 1 }, { 57.6f, 18.4f, 7.0f, 6.4f, -0.06f, 3 }, { 57.0f, 3.2f, 5.0f, 5.4f, 0.0f, 2 }, { 71.4f, 4.0f, 7.4f, 5.0f, 0.4f, 1 }, { 30.8f, 24.0f, 6.0f, 3.6f, 0.03f, 3 } });
	scraps(b, f, { { 36.0f, 17.0f, 6.0f, 15.0f, 0.0f, 1 }, { 18.6f, 4.0f, 9.0f, 5.6f, -0.05f, 2 }, { 4.6f, 5.0f, 5.6f, 6.4f, 0.0f, 1 }, { 20.4f, 16.0f, 4.4f, 5.0f, 0.1f, 0 } });
	scraps(b, k, { { 5.0f, 12.0f, 6.0f, 15.0f, 0.0f, 1 }, { 20.0f, 3.8f, 9.6f, 5.4f, 0.12f, 0 }, { 36.4f, 4.6f, 6.0f, 6.6f, 0.0f, 3 } });
	scraps(b, r, { { 5.4f, 8.0f, 8.0f, 9.0f, 0.35f, 0 }, { 31.0f, 22.0f, 7.0f, 6.4f, -0.1f, 1 }, { 41.6f, 5.0f, 6.4f, 6.0f, 0.0f, 2 }, { 43.0f, 18.0f, 6.0f, 8.0f, 0.3f, 0 }, { 72.0f, 14.0f, 5.6f, 12.0f, 0.0f, 1 }, { 58.0f, 23.0f, 8.0f, 4.0f, 0.04f, 3 } });
	b.tint = { 0.40f, 0.42f, 0.46f, 0.5f, 0.3f, Plaster, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f }; // pipes at the corners
	for (float x : { x0 - 0.7f, x1 + 0.7f })
		for (float s : { -y + 1.2f, y - 1.2f })
			b.turned({ x, s, 0.0f }, { x, s, (x > 0.0f ? zf : zr) - 0.3f }, { { 0.0f, 0.75f }, { 0.94f, 0.75f }, { 0.95f, 1.2f }, { 1.0f, 1.2f } }, 8);
	b.loose = false;

	{
		const ByMen men(b); // their colour along the eaves
		b.tint = kTeam;
		for (float s : { -1.0f, 1.0f })
		{
			const float a = s > 0.0f ? y + 0.8f : -y - 2.4f, c = s > 0.0f ? y + 2.4f : -y - 0.8f;
			b.slab({ { x0 - 2.3f, zr - 1.2f }, { bend, zb - 1.1f }, { x1 + 2.3f, zf - 1.1f }, { x1 + 2.3f, zf + 0.5f }, { bend, zb + 0.5f }, { x0 - 2.3f, zr + 0.4f } }, a, c);
		}
		b.box(x1 + 0.8f, x1 + 2.4f, -y - 1.0f, y + 1.0f, zf - 1.1f, zf + 0.5f);
		b.box(x0 - 2.4f, x0 - 0.8f, -y - 1.0f, y + 1.0f, zr - 1.2f, zr + 0.4f);
		b.tint = kNailed;
		for (float q : { -2.6f, 0.0f, 2.6f })
			b.plaque({ 26.6f, q, lz + 1.8f }, unit(V3{ 1.0f, 0.18f * q, 0.0f }), unit(V3{ -0.18f * q, 1.0f, 0.0f }), 9.0f, 1.5f, 0.25f);
	}
	const float rz = roofAt(16.0f) + 0.7f;
	sandbags(b, { 0.0f, -9.0f, rz }, { 0.0f, 9.0f, rz });
	sandbags(b, { 6.0f, -12.0f, rz }, { 30.0f, -12.0f, rz });
	sandbags(b, { 6.0f, 11.4f, rz }, { 30.0f, 11.4f, rz });
	coils(b, { { -6.0f, -16.4f, rz }, { 35.6f, -16.4f, rz - 0.4f }, { 35.6f, 16.4f, rz - 0.4f }, { -6.0f, 16.4f, rz }, { -6.0f, -16.4f, rz } });
	sandbags(b, { 3.0f, y + 6.0f, 0.0f }, { -15.0f, y + 6.0f, 0.0f });
	sandbags(b, { 2.0f, -y - 3.0f, 0.0f }, { -34.0f, -y - 3.0f, 0.0f });
	coils(b, { { 36.0f, y + 3.4f, 0.2f }, { 8.0f, y + 3.4f, 0.2f } });
	coils(b, { { 36.0f, -y - 3.0f, 0.2f }, { 8.0f, -y - 3.0f, 0.2f } });
	flagOfTheirs(b, { 9.9f, 0.0f, 28.8f });
}

// The mouth of a railway tunnel: an arch of brick between two battered buttresses, before a block of blue-grey stone that goes back into the hill.
void tunnel(Builder &b)
{
	begin(b);
	const float z0 = -24.7f, face = 6.6f, mid = -0.6f, open = 16.0f, springs = 15.0f, crown = 30.0f, top = 47.6f;
	const Tint rubble = { 0.255f, 0.27f, 0.29f, 0.9f, 0.0f, Stone, 0.10f, 0.11f, 0.125f }, brick = { 0.20f, 0.225f, 0.26f, 0.85f, 0.0f, Brick, 0.52f, 0.55f, 0.59f }, cap = { 0.31f, 0.335f, 0.365f, 0.85f, 0.0f, Concrete }, lining = { 0.155f, 0.165f, 0.19f, 0.92f, 0.0f, Brick, 0.09f, 0.095f, 0.11f };
	b.plates = 2.6f;
	// The block: wide and high in front, less behind.
	auto width = [](float x) { return 27.6f - 5.0f * (6.6f - x) / 63.7f; };
	auto high = [](float x) { return 46.4f - 7.0f * (6.6f - x) / 63.7f; };
	b.tint = rubble;
	const float cuts[4] = { 6.6f, -14.0f, -36.0f, -57.1f };
	++b.shape;
	for (int i = 0; i < 3; ++i)
	{
		const float a = cuts[i], c = cuts[i + 1];
		for (float s : { -1.0f, 1.0f })
		{
			Ring wall = { { a, mid + s * (width(a) + 0.6f), z0 }, { c, mid + s * (width(c) + 0.6f), z0 }, { c, mid + s * width(c), high(c) }, { a, mid + s * width(a), high(a) } };
			if (s < 0.0f)
				std::reverse(wall.begin(), wall.end());
			b.face(wall);
		}
		b.face({ { c, mid - width(c), high(c) }, { a, mid - width(a), high(a) }, { a, mid + width(a), high(a) }, { c, mid + width(c), high(c) } });
	}
	const float e = cuts[3];
	b.face({ { e, mid + width(e) + 0.6f, z0 }, { e, mid - width(e) - 0.6f, z0 }, { e, mid - width(e), high(e) }, { e, mid + width(e), high(e) } });
	for (float s : { -1.0f, 1.0f }) // stones of all sizes stand out of it
	{
		const V3 along = unit(V3{ cuts[0] - e, s * (width(cuts[0]) - width(e)), 0.0f }), right = along * -s, lean = unit(V3{ 0.0f, -s * 0.6f / 68.0f, 1.0f });
		const float x = -25.0f;
		roughStones(b, { x, mid + s * (width(x) + 0.28f), 8.6f }, right, lean, 60.0f, 63.0f, 120, rubble, 1.5f);
	}
	const V3 falls = unit(V3{ cuts[0] - e, 0.0f, high(cuts[0]) - high(e) });
	roughStones(b, { -25.0f, mid, high(-25.0f) }, kLeft, falls * -1.0f, 41.0f, 59.0f, 84, rubble, 1.5f);
	roughStones(b, { e, mid, 6.6f }, kOnBack, kUp, 42.0f, 60.0f, 72, rubble, 1.5f);
	b.tint = cap; // copings along its edges
	for (float s : { -1.0f, 1.0f })
		for (int i = 0; i < 3; ++i)
		{
			const float a = cuts[i], c = cuts[i + 1];
			auto ring = [&](float x) { const V3 p = { x, mid + s * width(x), high(x) }; return Ring{ p + V3{ 0.0f, -1.5f, -0.5f }, p + V3{ 0.0f, 1.5f, -0.5f }, p + V3{ 0.0f, 1.3f, 0.8f }, p + V3{ 0.0f, -1.3f, 0.8f } }; };
			b.block({ ring(a), ring(c) });
		}
	// The front, the arch cut out of it.
	const int n = 14;
	auto arc = [&](int i, float grow) { const float a = 3.1415927f * static_cast<float>(i) / static_cast<float>(n); return P2{ mid + (open + grow) * std::cos(a), springs + (crown - springs + grow) * std::sin(a) }; };
	b.tint = brick;
	for (float s : { -1.0f, 1.0f })
	{
		Ring half;
		for (int i = 0; i <= n / 2; ++i)
		{
			const P2 p = arc(s > 0.0f ? n / 2 - i : n / 2 + i, 0.0f);
			half.push_back({ face, p.x, p.y });
		}
		half.push_back({ face, mid + s * open, z0 });
		half.push_back({ face, mid + s * 28.0f, z0 });
		half.push_back({ face, mid + s * 28.0f, top });
		half.push_back({ face, mid, top });
		if (s < 0.0f)
			std::reverse(half.begin(), half.end());
		++b.shape;
		b.face(half);
	}
	// Inside: brick, darker and darker.
	const float in[4] = { face, -6.0f, -17.0f, -30.0f };
	for (int k = 0; k < 3; ++k)
	{
		b.tint = lining;
		const float dim = k == 0 ? 1.0f : k == 1 ? 0.45f : 0.14f;
		b.tint.r *= dim; b.tint.g *= dim; b.tint.b *= dim; b.tint.r2 *= dim; b.tint.g2 *= dim; b.tint.b2 *= dim;
		++b.shape;
		for (int i = 0; i < n; ++i)
		{
			const P2 p = arc(i, 0.0f), q = arc(i + 1, 0.0f);
			b.face({ { in[k], q.x, q.y }, { in[k + 1], q.x, q.y }, { in[k + 1], p.x, p.y }, { in[k], p.x, p.y } });
		}
		for (float s : { -1.0f, 1.0f })
		{
			Ring wall = { { in[k], mid + s * open, z0 }, { in[k + 1], mid + s * open, z0 }, { in[k + 1], mid + s * open, springs }, { in[k], mid + s * open, springs } };
			if (s > 0.0f)
				std::reverse(wall.begin(), wall.end());
			b.face(wall);
		}
	}
	b.tint = kBore;
	b.tint.r = b.tint.g = b.tint.b = 0.008f;
	{
		Ring end = { { in[3], mid - open, z0 }, { in[3], mid + open, z0 } };
		for (int i = 0; i <= n; ++i)
			end.push_back({ in[3], arc(i, 0.0f).x, arc(i, 0.0f).y });
		++b.shape;
		b.face(end);
	}
	// The arch of cut blocks, every other one longer, a key at the crown.
	for (int i = 0; i < n + 1; ++i)
	{
		auto at = [&](float t, float grow) { const float a = 3.1415927f * t / static_cast<float>(n + 1); return V3{ face, mid + (open + grow) * std::cos(a), springs + (crown - springs + grow) * std::sin(a) }; };
		const float t = static_cast<float>(i) + 0.04f, u = static_cast<float>(i) + 0.96f, out = i == n / 2 ? 4.6f : 3.6f, deep = i == n / 2 ? 2.0f : (i & 1) ? 1.2f : 1.4f;
		const V3 d = { deep, 0.0f, 0.0f };
		b.tint = cap;
		const float shade = 0.86f + 0.07f * static_cast<float>((i * 3) % 4);
		b.tint.r *= shade; b.tint.g *= shade; b.tint.b *= shade;
		b.block({ { at(t, -0.3f), at(t, out), at(u, out), at(u, -0.3f) }, { at(t, -0.3f) + d, at(t, out) + d, at(u, out) + d, at(u, -0.3f) + d } });
	}
	b.tint = cap; // a string course and the wall's coping between the buttresses
	b.box(face - 0.4f, face + 1.8f, mid - 17.4f, mid + 17.4f, 38.4f, 39.6f, 0.2f);
	b.box(face - 2.2f, face + 2.8f, mid - 17.4f, mid + 17.4f, top - 0.3f, top + 2.0f, 0.3f);
	// The buttresses: broadest at knee height, leaning back as they rise, a cap of three stones.
	for (float s : { -1.0f, 1.0f })
	{
		auto ring = [&](float x, float inner, float outer, float z) {
			const float a = mid + s * inner, c = mid + s * outer;
			return s > 0.0f ? Ring{ { face - 0.6f, a, z }, { x, a, z }, { x, c, z }, { face - 0.6f, c, z } } : Ring{ { face - 0.6f, c, z }, { x, c, z }, { x, a, z }, { face - 0.6f, a, z } };
		};
		b.tint = brick;
		b.loft({ ring(16.6f, 16.9f, 28.0f, z0), ring(19.2f, 16.7f, 28.4f, 0.4f) }, false, false);
		b.loft({ ring(19.2f, 16.7f, 28.4f, 2.2f), ring(14.2f, 17.6f, 27.0f, 46.0f) }, false, false);
		b.tint = cap;
		b.loft({ ring(19.2f, 16.7f, 28.4f, 0.2f), ring(19.9f, 16.2f, 28.9f, 0.6f), ring(19.9f, 16.2f, 28.9f, 2.0f), ring(19.1f, 16.7f, 28.4f, 2.4f) }, false, false);
		b.loft({ ring(14.6f, 17.6f, 27.0f, 45.8f), ring(16.2f, 16.6f, 28.2f, 46.4f), ring(16.2f, 16.6f, 28.2f, 48.4f), ring(14.8f, 17.4f, 27.2f, 49.0f) }, false, true);
		b.loft({ ring(14.4f, 17.8f, 26.8f, 48.9f), ring(14.0f, 18.2f, 26.4f, 51.4f), ring(12.6f, 19.4f, 25.2f, 52.4f) }, false, true);
	}
}
}

const std::vector<Design> &designsNeutralTowns()
{
	static const std::vector<Design> s_designs = {
		bright(1.42f, { "cbcnvstr01", {}, {}, {}, cornerStore, false, true }),
		bright(1.54f, { "cbmogdis01", {}, {}, {}, highrise, false, true, 4096u }),
		bright(1.55f, { "cbnapart01", {}, {}, {}, apartments, false, true }),
		bright(1.47f, { "cbnhotel01", {}, {}, {}, hotel, false, true, 4096u }),
		bright(1.47f, { "cbnretal01", {}, {}, {}, shopHouse, false, true }),
		bright(1.37f, { "cbnretal03", {}, {}, {}, cornerMarket, false, true }),
		bright(1.32f, { "cbnretal04", {}, {}, {}, signHouse, false, true }),
		bright(1.43f, { "cbquonset1", {}, {}, {}, ironHut, false, true }),
		bright(1.23f, { "cbtower2", {}, {}, {}, watchtower, false, true }),
		bright(1.20f, { "cbwfrwhrs2", {}, {}, {}, plankStore, false, true }),
		bright(1.09f, { "cbwrfwhrs1", {}, {}, {}, ironStore, false, true }),
		bright(1.23f, { "cbtraintnl", {}, {}, {}, tunnel, false, true }),
	};
	return s_designs;
}

}
}
}
