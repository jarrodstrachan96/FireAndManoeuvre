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

// FILE: FamModelsUSASoldiers.cpp ////////////////////////////////////////////////
// Fire & Manoeuvre: the USA's soldiers; see FamModel.h. Sturdy figures with large hands, boots and
// helmets, each trade in colours of its own, the team's colour on vests, pads and gear. Drawn as
// the game's skeletons stand at rest: arms straight out to the sides, what they carry beside them.
/////////////////////////////////////////////////////////////////////////////////

// GeneralsX @feature Jarrod Strachan 23/12/2026 New models: the USA's soldiers.
#include "FamModelKitSoldiers.h"

#include <tuple>

namespace GeneralsX
{
namespace Graphics
{
namespace FamModel
{
namespace
{

const Frame kRanger = { "AIRNGR", 7.55f, { -0.60f, 0.0f, 11.45f }, { -0.67f, 0.0f, 12.03f }, { -0.55f, 1.59f, 11.18f }, { -0.22f, 3.72f, 11.10f }, { -0.01f, 5.34f, 11.00f }, { -0.35f, 0.68f, 7.55f }, { -0.05f, 0.68f, 4.22f }, { -0.26f, 0.66f, 0.71f } };
const Frame kPathfinder = { "AIPFDR", 7.59f, { -0.57f, 0.0f, 11.47f }, { -0.63f, 0.0f, 12.09f }, { -0.56f, 1.59f, 11.23f }, { -0.15f, 3.95f, 11.23f }, { 0.25f, 6.01f, 11.22f }, { -0.35f, 0.68f, 7.59f }, { -0.08f, 0.70f, 4.12f }, { -0.26f, 0.72f, 0.71f } };
const Frame kBurton = { "AIHERO1", 8.10f, { -0.42f, 0.0f, 12.11f }, { -0.46f, 0.0f, 12.77f }, { -0.42f, 1.70f, 11.85f }, { -0.23f, 4.41f, 11.63f }, { 0.20f, 6.30f, 11.46f }, { -0.09f, 0.73f, 8.10f }, { 0.12f, 0.75f, 4.31f }, { 0.01f, 0.77f, 0.76f } };
const Frame kDefender = { "NITHNT", 7.93f, { -0.60f, 0.0f, 11.88f }, { -0.63f, 0.0f, 12.54f }, { -0.59f, 1.66f, 11.64f }, { -0.37f, 4.12f, 11.41f }, { 0.12f, 6.15f, 11.25f }, { -0.35f, 0.71f, 7.93f }, { -0.15f, 0.74f, 4.22f }, { -0.26f, 0.75f, 0.75f } };
const Frame kPilot = { "RPILOT", 7.01f, { -0.56f, -0.10f, 10.60f }, { -0.34f, -0.10f, 11.13f }, { -0.54f, 1.42f, 10.38f }, { -0.44f, 3.72f, 10.26f }, { 0.04f, 5.42f, 10.20f }, { -0.35f, 0.70f, 7.01f }, { -0.42f, 0.72f, 3.72f }, { -0.70f, 0.76f, 0.81f } };
const Frame kOfficer = { "AIOFCR", 7.93f, { -0.10f, 0.0f, 11.99f }, { 0.04f, 0.0f, 12.60f }, { -0.08f, 1.66f, 11.74f }, { 0.13f, 4.12f, 11.52f }, { 0.61f, 6.16f, 11.36f }, { 0.13f, 0.71f, 7.93f }, { 0.25f, 0.73f, 4.36f }, { -0.49f, 0.75f, 0.77f } };
const Frame kGuard = { "AISSRV", 7.93f, { -0.04f, 0.0f, 11.99f }, { -0.05f, 0.0f, 12.64f }, { -0.02f, 1.66f, 11.74f }, { 0.20f, 4.12f, 11.52f }, { 0.67f, 6.16f, 11.36f }, { 0.19f, 0.71f, 7.93f }, { 0.25f, 0.73f, 4.40f }, { -0.34f, 0.75f, 0.76f } };
const Frame kTech = { "UITECH", 7.93f, { -0.70f, 0.0f, 11.97f }, { -0.83f, 0.0f, 12.40f }, { -0.65f, 1.66f, 11.73f }, { -0.50f, 4.13f, 11.49f }, { -0.17f, 6.18f, 11.32f }, { -0.35f, 0.71f, 7.93f }, { -0.42f, 0.74f, 4.21f }, { -0.64f, 0.75f, 0.75f } };

void ranger(Builder &b)
{
	const Frame &f = kRanger;
	const Tint teal = printed(cloth(0.155f, 0.335f, 0.37f), 0.105f, 0.235f, 0.275f), brown = leather(0.24f, 0.13f, 0.085f);
	Dress d = { teal, teal, teal, brown, brown };
	d.rolled = true;
	body(b, f, d);
	vest(b, f, kTeamCloth, 9.15f, 1.0f);
	const Tint pack = leather(0.33f, 0.21f, 0.15f);
	part(b, "VEST", bone(f, "SPINE1"));
	for (float a : { -34.0f, 0.0f, 34.0f })
		pouch(b, f, a, 9.2f, 10.0f, 0.62f, 0.26f, 1.26f, pack);
	b.tint = pack; // a small pack
	b.box(-2.35f, -1.45f, -0.95f, 0.95f, 9.3f, 11.2f, 0.22f);
	b.tint = kTeamCloth;
	b.box(-2.25f, -1.45f, -1.0f, 1.0f, 11.0f, 11.42f, 0.16f);
	b.tint = kArms;
	b.rod({ -1.9f, 0.7f, 11.3f }, { -2.0f, 0.75f, 14.2f }, 0.045f, 4);
	belt(b, f, leather(0.20f, 0.12f, 0.085f), 1.0f);
	for (float a : { 40.0f, 75.0f, 110.0f, 150.0f, -40.0f, -80.0f, -120.0f })
		pouch(b, f, a, 7.35f, 8.15f, 0.55f, 0.26f, 1.02f, pack);
	armBand(b, f, 0.42f, 0.78f, 0.78f, cloth(0.50f, 0.51f, 0.53f));
	const Tint cuff = cloth(0.62f, 0.58f, 0.47f);
	static const char *const boot[2] = { "BOOTL", "BOOTR" };
	both(b, f, boot, "L CALF", "R CALF", "L FOOT", "R FOOT");
	b.tint = cuff;
	limb(b, { -0.12f, 0.74f, 3.15f }, { -0.12f, 0.74f, 2.75f }, kFore, { { 0.0f, 0.60f, 0.54f }, { 0.1f, 0.70f, 0.64f }, { 0.9f, 0.70f, 0.64f }, { 1.0f, 0.60f, 0.54f } });
	kneePads(b, f, leather(0.12f, 0.20f, 0.23f));
	head(b, f, kFace);
	helmet(b, f, { 0.47f, 0.48f, 0.49f, 0.6f, 0.0f }, true, leather(0.12f, 0.25f, 0.28f));
	// The rifle carries on the line of the arm, its sights to the front.
	part(b, "GUN", "BONE-GUN");
	b.origin = { 0.81f, -5.68f, 10.99f };
	b.ax = { 0.0f, -1.0f, 0.0f }; b.ay = { 0.0f, 0.0f, -1.0f }; b.az = { 1.0f, 0.0f, 0.0f };
	rifle(b, 7.1f, true);
	// The flag he puts up on what he has taken.
	b.level();
	static const char *const pole[3] = { "BIGPOLE02", "BIGPOLE03", "BIGPOLE01" }, *const flag[3] = { "FLAG01AN", "FLAG01BN", "FLAG01CN" };
	const float height[4] = { 1.5f, 9.1f, 14.9f, 25.8f };
	for (int i = 0; i < 3; ++i)
	{
		part(b, pole[i], pole[i], pole[i]);
		b.tint = kWhite;
		b.turned({ 0.0f, 17.1f, height[i] }, { 0.0f, 17.17f, height[i + 1] }, { { 0.0f, 0.17f - 0.03f * static_cast<float>(i) }, { 1.0f, 0.15f - 0.03f * static_cast<float>(i) } }, 8);
	}
	part(b, "FLAGBASE", "BOX01", "BOX01");
	b.tint = { 0.42f, 0.42f, 0.41f, 0.8f };
	b.box(-1.6f, 1.4f, 15.6f, 18.55f, 0.2f, 1.0f, 0.2f);
	b.box(-0.9f, 0.7f, 16.3f, 17.85f, 0.9f, 1.6f, 0.2f);
	const struct { P2 a, b; float z0, z1; } cloths[3] = { { { -0.14f, 17.3f }, { -2.8f, 17.5f }, 21.4f, 25.6f }, { { -2.8f, 17.5f }, { -5.05f, 16.8f }, 21.2f, 25.3f }, { { -5.05f, 16.8f }, { -6.85f, 15.4f }, 20.3f, 24.7f } };
	for (int i = 0; i < 3; ++i)
	{
		part(b, flag[i], flag[i], flag[i]);
		b.tint = kTeamCloth;
		const auto &c = cloths[i];
		const V3 n = unit(cross({ c.b.x - c.a.x, c.b.y - c.a.y, 0.0f }, kUp)) * 0.05f;
		b.block({ { V3{ c.a.x, c.a.y, c.z0 } - n, V3{ c.b.x, c.b.y, c.z0 } - n, V3{ c.b.x, c.b.y, c.z0 } + n, V3{ c.a.x, c.a.y, c.z0 } + n }, { V3{ c.a.x, c.a.y, c.z1 } - n, V3{ c.b.x, c.b.y, c.z1 } - n, V3{ c.b.x, c.b.y, c.z1 } + n, V3{ c.a.x, c.a.y, c.z1 } + n } });
	}
}

// A strip of rags hanging from a point: way it leans, how long and wide.
void rag(Builder &b, V3 at, V3 out, float length, float w, Tint color)
{
	const V3 o = unit(out), side = unit(cross(kUp, o));
	const V3 down = unit(o * 0.34f - kUp);
	b.tint = color;
	const V3 mid = at + down * (length * 0.55f) + o * 0.05f, tip = at + down * length;
	b.block({ { at - side * w * 0.5f, at + side * w * 0.5f, at - o * 0.12f }, { mid - side * w * 0.46f, mid + side * w * 0.42f, mid - o * 0.1f }, { tip - side * w * 0.12f, tip + side * w * 0.08f, tip - o * 0.05f } });
}
void pathfinder(Builder &b)
{
	const Frame &f = kPathfinder;
	const Tint green = printed(cloth(0.235f, 0.27f, 0.085f), 0.13f, 0.165f, 0.055f, 0.08f), light = printed(cloth(0.36f, 0.40f, 0.10f), 0.23f, 0.28f, 0.075f, 0.07f), dark = printed(cloth(0.14f, 0.17f, 0.065f), 0.09f, 0.11f, 0.05f, 0.08f);
	Dress d = { green, green, green, leather(0.17f, 0.145f, 0.075f), leather(0.20f, 0.17f, 0.10f) };
	d.stout = 1.06f;
	body(b, f, d);
	const Tint shades[3] = { green, light, dark };
	uint32_t seed = 11u;
	auto any = [&](float from, float to) { seed = seed * 1664525u + 1013904223u; return from + (to - from) * static_cast<float>((seed >> 12) & 0xffffu) / 65535.0f; };
	// Rags in rows, over one another, on the back, chest and hips; the lowest hang to the knees.
	const struct { const char *part, *joint, *other; float z, depth, width, length; int n; } rows[] = {
		{ "RAGSA", "SPINE1", nullptr, 11.35f, 0.95f, 1.45f, 1.9f, 13 }, { "RAGSA", "SPINE1", nullptr, 10.5f, 1.14f, 1.66f, 2.0f, 14 }, { "RAGSA", "SPINE1", nullptr, 9.6f, 1.16f, 1.58f, 2.2f, 13 },
		{ "RAGSB", "PELVIS", "", 8.5f, 1.06f, 1.42f, 2.7f, 13 }, { "RAGSB", "PELVIS", "", 7.9f, 1.10f, 1.52f, 3.8f, 12 } };
	for (const auto &r : rows)
	{
		part(b, r.part, bone(f, r.joint, r.other));
		const float start = any(0.0f, 1.0f);
		for (int i = 0; i < r.n; ++i)
		{
			const float a = 6.2831853f * (static_cast<float>(i) + start) / static_cast<float>(r.n), c = std::cos(a), s = std::sin(a);
			const float behind = c < 0.0f ? 1.18f : 0.86f; // longest at the back, out of the legs' way in front
			rag(b, { -0.45f + r.depth * c, r.width * s, r.z + any(-0.15f, 0.15f) }, { c, s * 0.8f, 0.0f }, r.length * behind * any(0.85f, 1.15f), any(0.6f, 0.95f), shades[(i + static_cast<int>(r.z)) % 3]);
		}
	}
	static const char *const upper[2] = { "ARML", "ARMR" }, *const fore[2] = { "FOREL", "FORER" };
	both(b, f, upper, "L UPPERARM", "R UPPERARM");
	for (int i = 0; i < 5; ++i)
		for (float side : { -1.0f, 1.0f })
			rag(b, { -0.40f + side * 0.52f, 1.6f + 0.55f * static_cast<float>(i), 11.42f }, { side, 0.12f, 0.0f }, any(1.5f, 2.2f), any(0.5f, 0.7f), shades[(i + (side > 0.0f ? 1 : 0)) % 3]);
	(void)fore;
	// The hood, wide in front of the face.
	head(b, f, flesh(0.40f, 0.33f, 0.21f, 0.10f, 0.08f, 0.05f, 0.4f));
	b.tint = green;
	auto at = [&](float h, float a, float w, float shift, float tilt) {
		Ring r = hoop({ -0.62f + shift, 0.0f, 12.09f + h }, kUp, kFore, a, w, 10, 2.2f);
		for (V3 &p : r)
			p.z += (p.x + 0.62f - shift) * tilt;
		return r;
	};
	{
	const Fitted fitted(b, f);
	b.skin({ at(-0.35f, 1.0f, 1.12f, -0.35f, 0.25f), at(0.35f, 1.06f, 1.06f, -0.20f, 0.62f), at(1.0f, 1.20f, 1.0f, 0.05f, 0.18f), at(1.55f, 1.02f, 0.86f, 0.0f, 0.10f), at(1.95f, 0.62f, 0.52f, -0.05f, 0.0f), at(2.1f, 0.2f, 0.2f, -0.05f, 0.0f) }, false, true, 1.2f);
	for (int i = 0; i < 14; ++i)
	{
		const float a = 6.2831853f * (static_cast<float>(i) + 0.3f) / 14.0f, c = std::cos(a), s = std::sin(a);
		rag(b, { -0.6f + 0.95f * c, 0.86f * s, 13.25f + 0.14f * c }, { c, s, 0.0f }, c > 0.75f ? 0.55f : any(1.3f, 2.1f), any(0.45f, 0.62f), shades[i % 3]);
	}
	}
	// A long rifle, wrapped in the team's colour.
	part(b, "GUN", "BONE-GUN");
	b.origin = { -1.06f, -10.95f, 12.36f };
	b.tint = kTeamCloth;
	b.slab({ { -1.6f, -0.70f }, { -1.25f, -0.74f }, { -0.1f, -0.24f }, { 3.4f, -0.24f }, { 3.4f, 0.30f }, { -1.6f, 0.34f } }, -0.24f, 0.24f, 0.09f);
	b.tint = kStock;
	b.slab({ { 0.0f, -1.0f }, { 0.4f, -0.94f }, { 0.62f, -0.2f }, { 0.12f, -0.2f } }, -0.14f, 0.14f, 0.05f);
	b.box(1.2f, 1.75f, -0.13f, 0.13f, -0.85f, -0.2f, 0.04f);
	b.tint = kArms;
	b.turned({ 3.3f, 0.0f, 0.04f }, { 7.3f, 0.0f, 0.04f }, { { 0.0f, 0.18f }, { 0.65f, 0.15f }, { 0.66f, 0.25f }, { 1.0f, 0.25f } }, 8);
	b.tint = { 0.60f, 0.60f, 0.62f, 0.4f, 0.6f };
	b.turned({ 5.9f, 0.0f, 0.04f }, { 6.1f, 0.0f, 0.04f }, { { 0.0f, 0.27f }, { 1.0f, 0.27f } }, 8);
	b.tint = kArms;
	b.turned({ 0.1f, 0.0f, 0.74f }, { 2.7f, 0.0f, 0.74f }, { { 0.0f, 0.22f }, { 0.2f, 0.22f }, { 0.22f, 0.15f }, { 0.7f, 0.15f }, { 0.76f, 0.26f }, { 1.0f, 0.26f } }, 8);
	b.box(0.7f, 0.95f, -0.08f, 0.08f, 0.25f, 0.62f);
	b.box(1.7f, 1.95f, -0.08f, 0.08f, 0.25f, 0.62f);
	for (float side : { -1.0f, 1.0f })
		b.rod({ 3.2f, side * 0.15f, -0.2f }, { 4.6f, side * 0.3f, -0.26f }, 0.05f, 4);
}

void burton(Builder &b)
{
	const Frame &f = kBurton;
	const Tint green = printed(cloth(0.20f, 0.29f, 0.135f), 0.125f, 0.185f, 0.085f), brown = leather(0.17f, 0.11f, 0.08f), tan = leather(0.33f, 0.26f, 0.14f);
	const Tint skin = flesh(0.62f, 0.425f, 0.305f, 0.24f, 0.15f, 0.08f, 0.35f);
	Dress d = { skin, skin, green, tan, skin };
	d.bare = true;
	d.stout = 1.07f;
	d.skin = skin;
	body(b, f, d);
	part(b, "VEST", bone(f, "SPINE1"));
	b.tint = brown; // a vest without sleeves
{
		std::vector<Cut> all;
		const float N = f.neck.z;
		for (float z : { 9.50f, 9.54f, 9.95f, 10.4f, 10.85f, 11.3f, N - 0.42f, N - 0.22f })
			all.push_back({ spine(f, z), kUp, z < 9.52f ? -0.04f : z > N - 0.3f ? 0.03f : 0.085f });
		const Clay &on = fleshOf(b, f).trunk;
		lay(b, on, on, all, kFore, 24);
	}
	standing(b, f, brown, -0.24f, 0.02f, 0.07f);
	for (float a : { -40.0f, 40.0f })
		pouch(b, f, a, 9.8f, 10.8f, 0.72f, 0.26f, 1.2f, tan);
	b.tint = tan;
	strap(b, f, 0.82f, 0.0f, 70.0f, 0.36f, 0.09f, 0.07f);
	belt(b, f, { 0.62f, 0.61f, 0.56f, 0.7f, 0.0f }, 1.05f);
	b.tint = kSteel;
	b.plaque({ 0.92f, 0.0f, 8.66f }, kOnFront, kUp, 0.46f, 0.34f, 0.08f);
	for (float a : { 62.0f, 110.0f, -62.0f, -110.0f, 180.0f })
		pouch(b, f, a, 7.95f, 8.75f, 0.62f, 0.26f, 1.04f, brown);
	kneePads(b, f, kTeamCloth);
	armBand(b, f, 1.72f, 1.93f, 0.50f, kTeamCloth);
	head(b, f, skin);
	hair(b, f, cloth(0.33f, 0.21f, 0.11f), 0.55f);
	turban(b, f, kTeamCloth, 0.12f, false); // a band round his brow, knotted behind
	{
		const V3 h = f.head + V3{ -0.66f, 0.0f, 0.98f };
		ribbon(b, { { h, 0.22f }, { h + V3{ -0.16f, -0.08f, -0.35f }, 0.30f }, { h + V3{ -0.30f, -0.14f, -0.75f }, 0.24f } }, { -1.0f, 0.2f, 0.0f }, 0.05f, 0.04f);
	}
	// The charges on his back.
	part(b, "PACK", "BONE_BOMBPACK");
	b.origin = { 0.67f, 10.99f, 9.16f };
	const Tint pack = leather(0.13f, 0.27f, 0.19f);
	b.tint = pack;
	b.box(-0.70f, 0.70f, -0.92f, 0.92f, -1.1f, 1.1f, 0.22f);
	b.tint = kArms;
	for (float side : { -1.0f, 1.0f })
	{
		b.plaque({ side * 0.70f, 0.0f, 0.25f }, side > 0.0f ? kOnFront : kOnBack, kUp, 0.9f, 0.6f, 0.10f, 0.04f);
		b.box(-0.74f, 0.74f, side * 0.55f - 0.12f, side * 0.55f + 0.12f, -1.13f, 1.13f, 0.03f);
	}
	b.tint = { 0.85f, 0.12f, 0.05f, 0.4f };
	for (float side : { -1.0f, 1.0f })
		b.plaque({ side * 0.80f, 0.0f, 0.32f }, side > 0.0f ? kOnFront : kOnBack, kUp, 0.5f, 0.2f, 0.04f);
	// His knife, seen when he uses it.
	part(b, "KNIFE", "BONE_KNIFE", "KNIFE");
	b.origin = { 1.03f, 16.32f, 6.05f };
	b.tint = kArms;
	b.box(-0.55f, 0.45f, -0.10f, 0.10f, -0.15f, 0.13f, 0.05f);
	b.box(0.45f, 0.55f, -0.13f, 0.13f, -0.26f, 0.26f, 0.03f);
	b.tint = kSteel;
	b.slab({ { 0.55f, -0.16f }, { 1.75f, -0.14f }, { 2.25f, 0.10f }, { 0.55f, 0.13f } }, -0.035f, 0.035f, 0.02f);
	// A heavy automatic rifle.
	part(b, "GUN", "BONE_GUN");
	b.origin = { -1.48f, -12.49f, 6.0f };
	b.tint = kStock;
	b.slab({ { -0.9f, -0.95f }, { -0.55f, -1.0f }, { 1.0f, -0.30f }, { 1.0f, 0.42f }, { -0.9f, 0.42f } }, -0.22f, 0.22f, 0.08f);
	b.tint = kArms;
	b.slab({ { 0.8f, -0.42f }, { 5.0f, -0.42f }, { 5.6f, -0.05f }, { 5.6f, 0.52f }, { 0.8f, 0.62f } }, -0.32f, 0.32f, 0.10f);
	b.tint = kStock;
	b.slab({ { 1.2f, -1.32f }, { 1.6f, -1.25f }, { 1.85f, -0.36f }, { 1.35f, -0.36f } }, -0.15f, 0.15f, 0.05f);
	b.slab({ { 3.0f, -2.35f }, { 3.7f, -2.5f }, { 3.55f, -0.36f }, { 2.7f, -0.36f } }, -0.22f, 0.22f, 0.07f);
	b.tint = kArms;
	b.turned({ 5.5f, 0.0f, 0.12f }, { 8.2f, 0.0f, 0.12f }, { { 0.0f, 0.26f }, { 0.1f, 0.18f }, { 0.68f, 0.17f }, { 0.7f, 0.26f }, { 1.0f, 0.25f } }, 8);
	b.turned({ 4.2f, 0.0f, -0.55f }, { 6.4f, 0.0f, -0.55f }, { { 0.0f, 0.24f }, { 1.0f, 0.22f } }, 8);
	b.turned({ 1.3f, 0.0f, 0.98f }, { 3.8f, 0.0f, 0.98f }, { { 0.0f, 0.22f }, { 0.2f, 0.22f }, { 0.22f, 0.16f }, { 0.7f, 0.16f }, { 0.76f, 0.28f }, { 1.0f, 0.28f } }, 8);
	b.box(1.9f, 2.9f, -0.12f, 0.12f, 0.55f, 0.88f, 0.03f);
	for (float x : { 4.4f, 4.8f, 5.2f })
	{
		b.tint = kGrille;
		b.box(x - 0.1f, x + 0.1f, -0.34f, 0.34f, 0.1f, 0.3f);
	}
}

void missileDefender(Builder &b)
{
	const Frame &f = kDefender;
	const Tint olive = printed(cloth(0.225f, 0.27f, 0.13f), 0.135f, 0.165f, 0.085f), brown = leather(0.21f, 0.135f, 0.085f);
	Dress d = { olive, olive, olive, leather(0.20f, 0.155f, 0.095f), leather(0.14f, 0.15f, 0.10f) };
	body(b, f, d);
	vest(b, f, printed(cloth(0.155f, 0.18f, 0.105f), 0.11f, 0.125f, 0.075f), 9.45f, 1.0f);
	for (float a : { -36.0f, 0.0f, 36.0f })
		pouch(b, f, a, 9.6f, 10.4f, 0.62f, 0.26f, 1.26f, brown);
	part(b, "VEST", bone(f, "SPINE1"));
	b.tint = brown; // his pack
	b.box(-2.6f, -1.45f, -1.05f, 1.05f, 9.1f, 11.2f, 0.25f);
	b.tint = kTeamCloth;
	b.box(-2.66f, -1.42f, -1.10f, 1.10f, 11.0f, 11.65f, 0.22f);
	b.tint = kStock;
	for (float y : { -0.55f, 0.55f })
		b.box(-2.68f, -1.5f, y - 0.1f, y + 0.1f, 9.3f, 11.2f, 0.03f);
	belt(b, f, leather(0.12f, 0.10f, 0.07f), 1.0f);
	for (float a : { 45.0f, 90.0f, 135.0f, -45.0f })
		pouch(b, f, a, 7.75f, 8.55f, 0.6f, 0.26f, 1.02f, brown);
	pouch(b, f, -118.0f, 6.7f, 8.4f, 1.3f, 0.7f, 1.0f, leather(0.27f, 0.16f, 0.10f));
	kneePads(b, f, kTeamCloth);
	armBand(b, f, 1.70f, 1.92f, 0.52f, kTeamCloth);
	head(b, f, kFace);
	helmet(b, f, { 0.30f, 0.31f, 0.295f, 0.6f, 0.0f }, true, leather(0.13f, 0.15f, 0.09f));
	// The launcher: red at the mouth, the team's colour behind, its sight on the left.
	part(b, "GUN", "BONE_GUN");
	b.origin = { -1.96f, -10.38f, 10.80f };
	auto tube = [&](float x0, float x1, const Line &p, bool closed = true) { b.turned({ x0, 0.0f, 0.0f }, { x1, 0.0f, 0.0f }, p, 12, closed); };
	b.tint = kArms;
	tube(0.2f, 6.3f, { { 0.0f, 0.60f }, { 0.3f, 0.60f }, { 0.31f, 0.68f }, { 0.36f, 0.68f }, { 0.37f, 0.60f }, { 0.8f, 0.60f }, { 0.81f, 0.68f }, { 0.86f, 0.68f }, { 0.87f, 0.6f }, { 1.0f, 0.60f } });
	b.tint = { 0.66f, 0.075f, 0.05f, 0.45f, 0.0f };
	tube(6.2f, 8.15f, { { 0.0f, 0.62f }, { 0.04f, 0.72f }, { 0.95f, 0.72f }, { 1.0f, 0.66f }, { 1.0f, 0.52f } }, false);
	b.tint = kBore;
	tube(7.4f, 8.15f, { { 1.0f, 0.52f }, { 0.0f, 0.5f }, { 0.0f, 0.0f } }, false);
	b.tint = kTeamCloth;
	tube(-1.25f, 0.3f, { { 0.0f, 0.54f }, { 0.0f, 0.74f }, { 0.9f, 0.70f }, { 1.0f, 0.62f } }, false);
	b.tint = kBore;
	tube(-1.25f, -0.5f, { { 0.0f, 0.0f }, { 1.0f, 0.0f } }, false);
	b.turned({ -0.8f, 0.0f, 0.0f }, { -1.25f, 0.0f, 0.0f }, { { 0.0f, 0.0f }, { 0.0f, 0.5f }, { 1.0f, 0.54f } }, 12, false);
	b.tint = kArms;
	b.slab({ { 5.0f, -0.55f }, { 5.9f, -0.35f }, { 6.1f, 0.85f }, { 4.8f, 0.85f } }, 0.55f, 1.25f, 0.08f);
	b.tint = { 0.85f, 0.16f, 0.05f, 0.25f };
	b.plaque({ 4.87f, 0.9f, 0.40f }, kOnBack, unit({ -0.14f, 0.0f, 1.0f }), 0.46f, 0.6f, 0.06f);
	b.tint = kStock;
	b.slab({ { 2.6f, -1.35f }, { 3.0f, -1.3f }, { 3.2f, -0.5f }, { 2.75f, -0.5f } }, -0.15f, 0.15f, 0.05f);
	b.slab({ { 5.3f, -1.35f }, { 5.7f, -1.35f }, { 5.7f, -0.5f }, { 5.3f, -0.5f } }, 0.0f, 0.3f, 0.05f);
	b.slab({ { 1.0f, -0.95f }, { 2.3f, -0.95f }, { 2.3f, -0.5f }, { 1.0f, -0.5f } }, -0.32f, 0.32f, 0.1f);
}

void pilot(Builder &b)
{
	const Frame &f = kPilot;
	const Tint teal = cloth(0.115f, 0.30f, 0.33f), black = leather(0.085f, 0.085f, 0.09f), pale = cloth(0.60f, 0.61f, 0.62f);
	Dress d = { teal, kTeamCloth, kTeamCloth, black, black };
	d.boot = 2.2f;
	body(b, f, d);
	vest(b, f, leather(0.19f, 0.20f, 0.21f), 8.5f, 0.98f);
	b.tint = pale;
	{ const Fitted fitted(b, f); b.block({ { { 0.50f, -0.32f, 8.6f }, { 0.72f, -0.32f, 8.6f }, { 0.72f, 0.12f, 8.6f }, { 0.50f, 0.12f, 8.6f } }, { { 0.56f, -0.42f, 9.9f }, { 0.76f, -0.42f, 9.9f }, { 0.76f, 0.22f, 9.9f }, { 0.56f, 0.22f, 9.9f } } }); }
	b.tint = black; // his parachute
	b.block({ { { -1.45f, -1.15f, 8.2f }, { -1.45f, 0.95f, 8.2f }, { -1.95f, 0.8f, 8.3f }, { -1.95f, -1.0f, 8.3f } }, { { -1.3f, -1.35f, 9.9f }, { -1.3f, 1.15f, 9.9f }, { -2.75f, 0.95f, 9.7f }, { -2.75f, -1.15f, 9.7f } }, { { -1.1f, -1.15f, 10.6f }, { -1.1f, 0.95f, 10.6f }, { -1.7f, 0.8f, 10.7f }, { -1.7f, -1.0f, 10.7f } } });
	b.tint = { 0.40f, 0.41f, 0.43f, 0.5f, 0.3f };
	for (float y : { -0.65f, 0.45f })
		b.plaque({ -2.42f, y, 9.0f }, kOnBack, unit({ -0.5f, 0.0f, 1.0f }), 0.24f, 1.5f, 0.12f, 0.03f);
	belt(b, f, black, 1.0f);
	part(b, "BELT", bone(f, "PELVIS", ""));
	b.tint = { 0.6f, 0.08f, 0.05f, 0.5f };
	b.plaque({ 0.68f, -0.1f, 7.56f }, kOnFront, kUp, 0.34f, 0.3f, 0.08f);
	static const char *const thigh[2] = { "THIGHL", "THIGHR" }, *const shin[2] = { "SHINL", "SHINR" };
	both(b, f, thigh, "L THIGH", "R THIGH"); // pale stripes down the front, a holster
	b.tint = pale;
	b.block({ { { 0.42f, 0.60f, 6.3f }, { 0.58f, 0.60f, 6.3f }, { 0.58f, 1.02f, 6.3f }, { 0.42f, 1.02f, 6.3f } }, { { 0.05f, 0.62f, 4.1f }, { 0.24f, 0.62f, 4.1f }, { 0.24f, 0.98f, 4.1f }, { 0.05f, 0.98f, 4.1f } } });
	b.tint = black;
	b.box(-0.95f, 0.15f, 1.38f, 1.78f, 4.9f, 6.6f, 0.12f);
	b.tint = { 0.6f, 0.08f, 0.05f, 0.5f };
	b.plaque({ -0.4f, 1.78f, 6.0f }, kOnLeft, kUp, 0.5f, 0.2f, 0.04f);
	both(b, f, shin, "L CALF", "R CALF", "L THIGH", "R THIGH");
	armBand(b, f, 0.62f, 0.94f, 0.68f, teal);
	head(b, f, kFace);
	// A white helmet, its visor down, the mask below.
	const float x = f.head.x, z = f.head.z, y = f.neck.y;
	Shell s;
	s.deep = 0.94f; s.wide = 0.88f; s.high = 0.86f; s.front = 1.04f; s.side = 0.12f; s.rear = 0.06f;
	b.tint = { 0.78f, 0.79f, 0.80f, 0.3f, 0.0f };
	shell(b, f, s);
	auto across = [&](float z0, float z1, float a, float off) {
		std::vector<Ring> rings;
		for (int i = 0; i <= 10; ++i)
		{
			const float u = static_cast<float>(i) / 5.0f - 1.0f, less = std::pow(std::fabs(u), 3.0f) * (z1 - z0) * 0.30f;
			rings.push_back({ onShell(f, s, u * a, z0 + less, off - 0.10f), onShell(f, s, u * a, z0 + less, off), onShell(f, s, u * a, (z0 + z1) * 0.5f, off + 0.03f), onShell(f, s, u * a, z1 - less, off), onShell(f, s, u * a, z1 - less, off - 0.10f) });
		}
		b.skin(rings, true, true, 0.9f);
	};
	b.tint = kGlass;
	across(0.60f, 1.24f, 1.18f, 0.045f);
	b.tint = kTeamCloth;
	{
		std::vector<Ring> crest; // a broad stripe over the top
		for (int i = 0; i <= 10; ++i)
		{
			const float t = 0.42f + 2.3f * static_cast<float>(i) / 10.0f, c = std::cos(t), h = std::sin(t);
			const V3 m = { x + 0.07f + 0.94f * c, y, z + 1.0f + 0.86f * h }, o = unit(V3{ c, 0.0f, h });
			crest.push_back({ m - o * 0.06f - kLeft * 0.2f, m - o * 0.06f + kLeft * 0.2f, m + o * 0.03f + kLeft * 0.2f, m + o * 0.05f, m + o * 0.03f - kLeft * 0.2f });
		}
		b.skin(crest, true, true, 0.7f);
	}
	b.tint = kStock; // the mask
	{
		std::vector<Ring> rings;
		for (const auto &[at, w, h] : { std::tuple{ 0.42f, 0.40f, 0.34f }, std::tuple{ 0.66f, 0.36f, 0.30f }, std::tuple{ 0.86f, 0.25f, 0.23f }, std::tuple{ 0.95f, 0.14f, 0.14f } })
			rings.push_back(hoop({ x + 0.12f + at, y, z + 0.24f }, kFore, kLeft, w, h, 8, 2.4f));
		b.skin(rings, false, true, 1.0f);
	}
	chinStrap(b, f, kStock, 0.4f);
	b.turned({ x + 1.0f, y, z + 0.15f }, { x + 0.7f, y + 0.5f, z - 0.75f }, { { 0.0f, 0.13f }, { 1.0f, 0.12f } }, 6);
}

// Those in suits. The jacket hangs a little below the hips.
void suited(Builder &b, const Frame &f, const Tint &jacket, const Tint &trousers, const Tint &glove)
{
	Dress d = { jacket, jacket, trousers, leather(0.05f, 0.05f, 0.055f), glove };
	d.boot = 1.25f;
	d.stout = 0.99f;
	body(b, f, d);
	hangsFrom(b, f, jacket, f.pelvis + 0.92f, f.pelvis - 0.92f, 0.0f, 0.0f, 0.05f, "SKIRT", 0.02f);
}
void darkSuit(Builder &b, const Frame &f)
{
	const Tint jacket = cloth(0.075f, 0.08f, 0.10f), hands = kFace;
	suited(b, f, jacket, cloth(0.17f, 0.17f, 0.185f), hands);
	const float N = f.neck.z, x = f.neck.x;
	armBand(b, f, 1.76f, 1.84f, 0.45f, { 0.85f, 0.85f, 0.85f, 0.8f, 0.0f });
	part(b, "VEST", bone(f, "SPINE1"));
	const Fitted fitted(b, f);
	const V3 lean = unit({ -0.34f, 0.0f, 1.0f });
	b.tint = { 0.88f, 0.88f, 0.88f, 0.8f, 0.0f };
	b.plaque({ x + 1.03f, 0.0f, N - 1.1f }, kOnFront, lean, { { 0.0f, -0.95f }, { 0.50f, 0.95f }, { -0.50f, 0.95f } }, 0.10f);
	standing(b, f, b.tint, -0.06f, 0.24f, 0.05f);
	b.tint = { 0.05f, 0.05f, 0.07f, 0.6f, 0.0f };
	b.plaque({ x + 1.12f, 0.0f, N - 1.1f }, kOnFront, lean, { { 0.0f, -0.9f }, { 0.15f, -0.65f }, { 0.08f, 0.95f }, { -0.08f, 0.95f }, { -0.15f, -0.65f } }, 0.10f);
	b.tint = kTeamCloth; // a handkerchief
	b.plaque({ x + 0.98f, 0.82f, N - 1.0f }, unit({ -0.5f, 1.0f, 0.0f }), lean, 0.36f, 0.24f, 0.08f);
	head(b, f, kFace);
	hair(b, f, cloth(0.13f, 0.095f, 0.06f), 0.35f);
	glasses(b, f, kBlack, kArms, 1.12f);
}
void agent(Builder &b)
{
	darkSuit(b, kOfficer);
	part(b, "GUN", "BONE_GUN");
	b.origin = { 1.05f, -12.17f, 11.13f };
	pistol(b);
}
void bodyguard(Builder &b)
{
	darkSuit(b, kGuard);
	part(b, "CASE", "BONE_CASE_MAIN", "SUITCASE");
	b.tint = kTeamCloth;
	b.box(-1.55f, 3.69f, -10.45f, -6.95f, 10.86f, 11.44f, 0.12f);
	b.tint = kArms;
	b.box(0.55f, 1.59f, -7.0f, -6.6f, 11.3f, 11.5f, 0.05f);
	part(b, "CASELID", "BONE_CASE_LID|BONE_CASE_MAIN", "SUITCASE LID");
	b.tint = kTeamCloth;
	b.box(-1.55f, 3.69f, -10.45f, -6.95f, 11.46f, 12.0f, 0.12f);
	b.tint = kSteel;
	for (float x : { -0.7f, 2.84f })
		b.box(x - 0.18f, x + 0.18f, -7.0f, -6.86f, 11.3f, 11.6f);
}
void officer(Builder &b)
{
	const Frame &f = kOfficer;
	const Tint blue = cloth(0.075f, 0.08f, 0.125f), red = { 0.62f, 0.06f, 0.05f, 0.8f, 0.0f }, white = { 0.86f, 0.86f, 0.85f, 0.6f, 0.0f }, gold = { 0.80f, 0.62f, 0.22f, 0.35f, 0.7f };
	suited(b, f, blue, cloth(0.155f, 0.16f, 0.235f), white);
	const float P = f.pelvis, N = f.neck.z, x = f.neck.x;
	armBand(b, f, 1.58f, 1.63f, 0.50f, red);
	armBand(b, f, 1.72f, 1.77f, 0.48f, red);
	hangsFrom(b, f, red, P - 0.76f, P - 0.96f, 0.0f, 0.0f, 0.10f, "HEM", 0.02f);
	belt(b, f, white, 1.0f);
	b.tint = gold;
	b.plaque({ 1.10f, 0.0f, P + 0.56f }, kOnFront, kUp, 0.5f, 0.42f, 0.08f);
	part(b, "VEST", bone(f, "SPINE1"));
	b.tint = red;
	const Fitted fitted(b, f);
	const V3 lean = unit({ -0.12f, 0.0f, 1.0f });
	b.plaque({ x + 1.0f, 0.0f, N - 1.55f }, kOnFront, lean, 0.12f, 2.5f, 0.22f);
	standing(b, f, red, -0.06f, 0.32f, 0.06f);
	b.tint = gold;
	for (int i = 0; i < 4; ++i)
		b.plaque({ x + 1.22f - 0.06f * static_cast<float>(i), 0.0f, N - 2.4f + 0.5f * static_cast<float>(i) }, kOnFront, lean, 0.2f, 0.2f, 0.06f);
	epaulettes(b, f, kTeamCloth);
	const struct { float y, z; const Tint *t; } ribbons[4] = { { 0.72f, -0.95f, &red }, { 0.98f, -0.95f, &gold }, { 0.72f, -1.15f, &gold }, { 0.98f, -1.15f, &kTeamCloth } };
	for (const auto &r : ribbons)
	{
		b.tint = *r.t;
		b.plaque({ x + 1.0f, r.y, N + r.z }, unit({ -0.45f, 1.0f, 0.0f }), kUp, 0.24f, 0.17f, 0.08f);
	}
	head(b, f, kFace);
	hair(b, f, cloth(0.10f, 0.075f, 0.05f), 0.45f);
	const float hx = f.head.x + 0.08f, z = f.head.z;
	{
	const Fitted onHead(b, f);
	auto at = [&](float h, float a, float shift, float tilt) {
		Ring r = hoop({ hx + shift, 0.0f, z + h }, kUp, kFore, a, a * 0.92f, 12, 2.1f);
		for (V3 &p : r)
			p.z += (p.x - hx - shift) * tilt;
		return r;
	};
	b.tint = blue;
	b.skin({ at(1.0f, 0.88f, 0.0f, 0.10f), at(1.05f, 0.94f, 0.0f, 0.10f), at(1.36f, 0.95f, 0.0f, 0.12f), at(1.40f, 0.9f, 0.0f, 0.12f) }, true, true, 1.0f);
	b.tint = white;
	b.skin({ at(1.36f, 0.92f, 0.0f, 0.12f), at(1.62f, 1.24f, -0.02f, 0.16f), at(1.80f, 1.20f, -0.04f, 0.20f), at(1.98f, 0.7f, -0.05f, 0.2f), at(2.0f, 0.2f, -0.05f, 0.2f) }, true, true, 0.9f);
	b.tint = kBlack;
	b.slab({ { hx + 0.80f, z + 1.02f }, { hx + 1.42f, z + 0.86f }, { hx + 1.42f, z + 0.93f }, { hx + 0.80f, z + 1.14f } }, -0.62f, 0.62f, 0.03f);
	b.tint = gold;
	b.plaque({ hx + 1.05f, 0.0f, z + 1.52f }, kOnFront, unit({ 0.5f, 0.0f, 1.0f }), 0.34f, 0.34f, 0.1f);
	}
	part(b, "GUN", "BONE_GUN");
	b.origin = { 1.05f, -12.17f, 11.13f };
	pistol(b);
}
void biohazard(Builder &b)
{
	const Frame &f = kTech;
	const Tint orange = cloth(0.72f, 0.385f, 0.075f), rust = cloth(0.52f, 0.235f, 0.07f), black = leather(0.08f, 0.08f, 0.085f);
	Dress d = { orange, orange, orange, black, rust };
	d.stout = 1.08f;
	d.boot = 1.9f;
	body(b, f, d);
	belt(b, f, { 0.80f, 0.79f, 0.75f, 0.7f, 0.0f }, 1.06f);
	kneePads(b, f, kTeamCloth);
	armBand(b, f, 0.02f, 0.40f, 0.90f, kTeamCloth);
	armBand(b, f, 1.55f, 1.80f, 0.54f, kTeamCloth);
	part(b, "VEST", bone(f, "SPINE1"));
	b.tint = kHazard; // the tank on his back
	b.tint.r = 0.80f; b.tint.g = 0.64f; b.tint.b = 0.08f; b.tint.kind = Bare;
	for (float y : { -0.62f, 0.62f })
	{
		b.turned({ -2.35f, y, 8.9f }, { -2.35f, y, 11.9f }, { { 0.0f, 0.35f }, { 0.08f, 0.62f }, { 0.88f, 0.62f }, { 1.0f, 0.3f } }, 10);
		const Tint was = b.tint;
		b.tint = kStock;
		for (float z : { 9.5f, 11.0f })
			b.turned({ -2.35f, y, z }, { -2.35f, y, z + 0.28f }, { { 0.0f, 0.65f }, { 1.0f, 0.65f } }, 10);
		b.tint = kSteel;
		b.turned({ -2.35f, y, 11.85f }, { -2.35f, y, 12.25f }, { { 0.0f, 0.18f }, { 0.6f, 0.18f }, { 1.0f, 0.1f } }, 6);
		b.tint = was;
	}
	b.tint = kStock;
	b.box(-1.85f, -1.45f, -0.95f, 0.95f, 9.2f, 11.6f, 0.1f);
	for (float y : { -0.7f, 0.7f })
		strap(b, f, y, -10.0f, 170.0f, 0.32f, 0.03f, 0.06f);
	head(b, f, kFace);
	const float x = f.head.x + 0.05f, z = f.head.z;
	b.tint = orange; // hood and mask
roundHead(b, f, { { { -0.12f, 0.0f, -0.75f }, kUp, 0.34f }, { { -0.10f, 0.0f, -0.50f }, kUp, 0.30f }, { { -0.08f, 0.0f, -0.20f }, kUp, 0.17f }, { { -0.06f, 0.0f, 0.15f }, kUp, 0.15f }, { { -0.05f, 0.0f, 0.50f }, kUp, 0.15f }, { { -0.05f, 0.0f, 0.85f }, kUp, 0.15f }, { { -0.05f, 0.0f, 1.15f }, kUp, 0.15f }, { { -0.05f, 0.0f, 1.40f }, kUp, 0.15f }, { { -0.05f, 0.0f, 1.58f }, kUp, 0.15f } }, true, 24);
	{
	const Fitted fitted(b, f);
	b.tint = { 0.80f, 0.80f, 0.79f, 0.45f, 0.0f };
	b.block({ { { x + 0.6f, -0.42f, z - 0.25f }, { x + 1.12f, -0.26f, z - 0.15f }, { x + 1.12f, 0.26f, z - 0.15f }, { x + 0.6f, 0.42f, z - 0.25f } }, { { x + 0.7f, -0.74f, z + 0.5f }, { x + 1.24f, -0.42f, z + 0.5f }, { x + 1.24f, 0.42f, z + 0.5f }, { x + 0.7f, 0.74f, z + 0.5f } }, { { x + 0.7f, -0.72f, z + 1.12f }, { x + 1.16f, -0.42f, z + 1.15f }, { x + 1.16f, 0.42f, z + 1.15f }, { x + 0.7f, 0.72f, z + 1.12f } } });
	b.tint = kGlass;
	for (float side : { -1.0f, 1.0f })
		b.plaque({ x + 1.10f, side * 0.36f, z + 0.78f }, unit({ -side * 0.55f * side, 1.0f * 1.0f, 0.0f }), kUp, 0.48f, 0.42f, 0.10f, 0.05f);
	b.tint = kStock;
	b.turned({ x + 0.95f, 0.0f, z + 0.12f }, { x + 1.55f, 0.0f, z - 0.02f }, { { 0.0f, 0.24f }, { 0.4f, 0.32f }, { 1.0f, 0.30f } }, 10);
	}
	// The sprayer.
	part(b, "GUN", "BIOGUNBONE", "BIOGUN");
	b.origin = { -3.05f, -5.86f, 1.49f };
	const Tint grey = { 0.44f, 0.45f, 0.47f, 0.4f, 0.4f };
	b.tint = grey;
	b.turned({ 0.0f, 0.0f, 0.0f }, { 6.2f, 0.0f, 0.0f }, { { 0.0f, 0.42f }, { 0.04f, 0.62f }, { 0.55f, 0.66f }, { 0.56f, 0.74f }, { 0.62f, 0.74f }, { 0.63f, 0.66f }, { 0.96f, 0.62f }, { 1.0f, 0.4f } }, 12);
	b.tint = kArms;
	b.turned({ 6.0f, 0.0f, 0.0f }, { 9.4f, 0.0f, 0.0f }, { { 0.0f, 0.36f }, { 0.4f, 0.32f }, { 1.0f, 0.32f } }, 10);
	b.tint = kTeamCloth;
	b.turned({ 9.2f, 0.0f, 0.0f }, { 12.0f, 0.0f, 0.0f }, { { 0.0f, 0.34f }, { 0.05f, 0.42f }, { 0.85f, 0.46f }, { 1.0f, 0.54f }, { 1.0f, 0.3f } }, 10, false);
	b.tint = kBore;
	b.turned({ 11.2f, 0.0f, 0.0f }, { 12.0f, 0.0f, 0.0f }, { { 1.0f, 0.3f }, { 0.0f, 0.28f }, { 0.0f, 0.0f } }, 10, false);
	b.tint = kStock;
	b.slab({ { 1.4f, -1.4f }, { 1.8f, -1.3f }, { 2.1f, -0.5f }, { 1.6f, -0.5f } }, -0.15f, 0.15f, 0.05f);
	b.box(4.6f, 5.0f, -0.15f, 0.15f, 0.5f, 1.3f, 0.05f);
	b.box(3.9f, 5.7f, -0.13f, 0.13f, 1.2f, 1.45f, 0.05f);
	b.tint = { 0.80f, 0.64f, 0.08f, 0.5f, 0.0f };
	b.turned({ 2.6f, 0.0f, -0.85f }, { 5.4f, 0.0f, -0.85f }, { { 0.0f, 0.2f }, { 0.08f, 0.36f }, { 0.92f, 0.36f }, { 1.0f, 0.2f } }, 10);
}
}

const std::vector<Design> &designsUSASoldiers()
{
	// GeneralsX @tweak Jarrod Strachan 23/12/2026 A fifth brighter than the originals: they are small, and dark against the ground.
	static const std::vector<Design> s_designs = {
		bright(2.28f, { "airngr_skn", { "airngr_f_skn" }, {}, {}, ranger, false, false, 1024u, true }),
		bright(2.71f, { "aipfdr_skn", {}, {}, {}, pathfinder, false, false, 1024u, true }),
		bright(1.68f, { "aihero_skn", {}, {}, {}, burton, false, false, 1024u, true }),
		bright(2.30f, { "nithnt_skn", {}, {}, {}, missileDefender, false, false, 1024u, true }),
		bright(2.88f, { "airplt_skn", {}, {}, {}, pilot, false, false, 1024u, true }),
		bright(2.06f, { "aiciaoff_skn", {}, {}, {}, agent, false, false, 1024u, true }),
		bright(1.62f, { "aissrv_skn", {}, {}, {}, bodyguard, false, false, 1024u, true }),
		bright(1.52f, { "aiofcr_skn", {}, {}, {}, officer, false, false, 1024u, true }),
		bright(1.69f, { "aitech_skn", {}, {}, {}, biohazard, false, false, 1024u, true }),
	};
	return s_designs;
}

}
}
}
