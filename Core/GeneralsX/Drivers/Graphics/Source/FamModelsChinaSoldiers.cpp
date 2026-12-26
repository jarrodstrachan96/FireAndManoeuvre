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

// FILE: FamModelsChinaSoldiers.cpp /////////////////////////////////////////////////
// Fire & Manoeuvre: China's soldiers; see FamModel.h. A people's army in padded green: quilted
// waistcoats piped in yellow, red collars, soft caps and bedrolls in the team's colour. Designs of
// our own, on the joints of the game's skeletons at rest: arms straight out to the sides.
/////////////////////////////////////////////////////////////////////////////////

// GeneralsX @feature Jarrod Strachan 23/12/2026 New models: China's soldiers.
#include "FamModelKitSoldiers.h"

namespace GeneralsX
{
namespace Graphics
{
namespace FamModel
{
namespace
{

const Frame kRifleman = { "NICNSC", 7.93f, { -0.24f, 0.0f, 11.99f }, { -0.20f, 0.0f, 12.63f }, { -0.29f, 1.66f, 11.74f }, { -0.14f, 4.03f, 11.52f }, { 0.19f, 5.88f, 11.37f }, { -0.08f, 0.71f, 7.93f }, { 0.04f, 0.74f, 4.26f }, { -0.34f, 0.75f, 0.88f } };
const Frame kRocketeer = { "AIMSSL", 7.93f, { -0.60f, 0.0f, 11.88f }, { -0.60f, 0.0f, 12.54f }, { -0.59f, 1.66f, 11.64f }, { -0.37f, 4.12f, 11.41f }, { 0.10f, 6.16f, 11.25f }, { -0.35f, 0.71f, 7.93f }, { -0.15f, 0.74f, 4.22f }, { -0.26f, 0.75f, 0.75f } };
const Frame kOperator = { "HCKR", 7.93f, { -0.36f, 0.0f, 11.80f }, { -0.35f, 0.0f, 12.45f }, { -0.35f, 1.69f, 11.80f }, { -0.31f, 4.15f, 11.56f }, { 0.02f, 6.22f, 11.38f }, { -0.35f, 0.71f, 7.93f }, { -0.54f, 0.73f, 4.22f }, { -0.72f, 0.75f, 0.75f } };
const Frame kInfiltrator = { "NIHERO", 7.93f, { -0.41f, 0.0f, 12.00f }, { -0.40f, 0.0f, 12.65f }, { -0.41f, 1.66f, 11.75f }, { -0.23f, 4.32f, 11.53f }, { 0.28f, 6.16f, 11.37f }, { -0.35f, 0.71f, 7.93f }, { -0.18f, 0.73f, 4.38f }, { -0.67f, 0.75f, 0.75f } };
const Frame kCommander = { "NIOFCR", 7.93f, { 0.13f, 0.0f, 11.99f }, { 0.08f, 0.0f, 12.64f }, { 0.15f, 1.66f, 11.74f }, { 0.37f, 4.12f, 11.52f }, { 0.84f, 6.16f, 11.36f }, { 0.36f, 0.71f, 7.93f }, { -0.04f, 0.73f, 3.48f }, { -0.61f, 0.75f, 0.80f } };
const Frame kEnvoy = { "NIAMBSDR", 7.93f, { -0.57f, 0.0f, 11.85f }, { -0.54f, 0.0f, 12.50f }, { -0.55f, 1.66f, 11.60f }, { -0.36f, 4.13f, 11.61f }, { 0.09f, 6.18f, 11.65f }, { -0.35f, 0.71f, 7.93f }, { -0.25f, 0.73f, 4.37f }, { -0.81f, 0.75f, 0.75f } };

const Tint kJade = printed(cloth(0.225f, 0.283f, 0.170f), 0.180f, 0.240f, 0.125f), kPadded = cloth(0.327f, 0.344f, 0.232f), kPiping = { 0.62f, 0.49f, 0.17f, 0.8f, 0.0f }, kCollar = { 0.50f, 0.085f, 0.065f, 0.8f, 0.0f };
const Tint kSaddle = leather(0.235f, 0.155f, 0.095f), kPalm = leather(0.12f, 0.095f, 0.075f), kBoot = leather(0.045f, 0.034f, 0.026f), kWood = { 0.47f, 0.265f, 0.11f, 0.55f, 0.0f }, kSkin = { 0.70f, 0.50f, 0.345f, 0.72f, 0.0f }, kCrown = cloth(0.086f, 0.076f, 0.069f);
const Tint kOlive = { 0.175f, 0.25f, 0.125f, 0.5f, 0.0f };

// A ring round the head, h above its joint: how deep, how wide, moved forward, higher in front by tilt.
Ring round(const Frame &f, float h, float deep, float wide, float shift = 0.0f, float tilt = 0.0f, int n = 12)
{
	const float x = f.head.x + 0.08f + shift;
	Ring r = hoop({ x, f.neck.y, f.head.z + h }, kUp, kFore, deep, wide, n, 2.2f);
	for (V3 &p : r)
		p.z += (p.x - x) * tilt;
	return r;
}
void collar(Builder &b, const Frame &f, Tint color)
{
	part(b, "VEST", bone(f, "SPINE1"));
	scarf(b, f, color, 0.42f, 0.44f, -0.06f);
}
// The padded waistcoat: quilted in rows, piped along its hem and down the front.
void waistcoat(Builder &b, const Frame &f, Tint color, float stout)
{
	const float N = f.neck.z, low = f.pelvis + 1.15f;
	vest(b, f, color, low, stout);
	b.tint = { color.r * 0.80f, color.g * 0.80f, color.b * 0.80f, 0.9f, 0.0f };
	for (float z : { low + 0.80f, low + 1.60f })
		trunk(b, f, { { z, 1.12f, 1.42f }, { z + 0.03f, 1.24f, 1.55f }, { z + 0.11f, 1.24f, 1.55f }, { z + 0.14f, 1.12f, 1.42f } }, stout, true, true);
	b.tint = kPiping;
	trunk(b, f, { { low - 0.10f, 1.05f, 1.32f }, { low - 0.08f, 1.19f, 1.46f }, { low + 0.13f, 1.21f, 1.48f }, { low + 0.15f, 1.05f, 1.32f } }, stout, true, true);
	const Clay &on = fleshOf(b, f).trunk;
	auto lies = [&](float z) { const V3 c = spine(f, z); return c + kFore * (on.out(c, kFore) + 0.10f); };
	ribbon(b, { { lies(low + 0.1f), 0.17f }, { lies(low + 0.6f), 0.15f }, { lies(low + 1.2f), 0.15f }, { lies(N - 1.0f), 0.15f }, { lies(N - 0.45f), 0.15f } }, kFore, 0.09f, 0.0f, 3);
}
// A soft cap: full crown, short peak, flaps tied up at the sides, a small star.
void fieldCap(Builder &b, const Frame &f)
{
	head(b, f, kSkin);
	hair(b, f, kCrown, 0.42f);
	const Fitted fitted(b, f);
	b.tint = kTeamCloth;
	b.skin({ round(f, 1.00f, 0.90f, 0.80f, -0.03f, 0.10f), round(f, 1.04f, 1.00f, 0.90f, -0.03f, 0.10f), round(f, 1.42f, 1.02f, 0.92f, -0.02f, 0.10f), round(f, 1.50f, 1.12f, 1.02f, -0.04f, 0.12f), round(f, 1.86f, 1.02f, 0.92f, -0.06f, 0.12f), round(f, 2.06f, 0.55f, 0.50f, -0.06f, 0.05f) }, true, true, 0.9f);
	const float x = f.head.x + 0.08f, z = f.head.z;
	b.slab({ { x + 0.80f, z + 1.08f }, { x + 1.46f, z + 0.92f }, { x + 1.48f, z + 1.02f }, { x + 0.80f, z + 1.24f } }, -0.64f, 0.64f, 0.04f);
	b.tint = kPadded;
	for (float side : { -1.0f, 1.0f })
		b.plaque({ x - 0.10f, side * 0.90f, z + 1.30f }, side > 0.0f ? kOnLeft : kFore, kUp, 0.92f, 0.62f, 0.12f, 0.04f);
	b.tint = kCollar;
	b.starOn({ x + 0.98f, 0.0f, z + 1.34f }, kOnFront, kUp, 0.24f, 0.08f);
}
void steelHelmet(Builder &b, const Frame &f)
{
	head(b, f, kSkin);
	helmet(b, f, kOlive, false, kOlive);
	b.tint = kTeamCloth; // a cloth band round it
	shellBand(b, f, {}, 0.98f, 1.26f, 0.10f, 0.045f);
	b.tint = kCollar;
	b.starOn(onShell(f, {}, 0.0f, 1.24f, 0.05f), kOnFront, unit(V3{ -0.15f, 0.0f, 1.0f }), 0.24f, 0.08f);
}
// Cloth wound round the shins, above the boots.
void leggings(Builder &b, const Frame &f, Tint color, float boot)
{
	static const char *const name[2] = { "BOOTL", "BOOTR" };
	both(b, f, name, "L CALF", "R CALF", "L FOOT", "R FOOT");
	const float x = f.knee.x * 0.6f + f.foot.x * 0.4f - 0.03f, y = f.knee.y + 0.06f;
	b.tint = color;
	for (int i = 0; i < 2; ++i)
	{
		const float z = boot - 0.42f + 0.40f * static_cast<float>(i);
		limb(b, { x, y, z }, { x, y, z + 0.44f }, kFore, { { 0.0f, 0.56f, 0.50f }, { 0.08f, 0.72f, 0.64f }, { 0.85f, 0.70f, 0.62f }, { 1.0f, 0.56f, 0.50f } });
	}
}
// What every man of the line wears.
void regular(Builder &b, const Frame &f, float stout, bool helmeted, Tint legs)
{
	Dress d = { kJade, kJade, legs, kBoot, kPalm };
	d.boot = 2.6f;
	d.stout = stout;
	d.skin = kSkin;
	body(b, f, d);
	waistcoat(b, f, kPadded, stout);
	collar(b, f, kCollar);
	leggings(b, f, kPadded, 2.6f);
	belt(b, f, kSaddle, stout);
	b.tint = kPiping;
	b.plaque({ f.hip.x + 1.0f * stout, 0.0f, f.pelvis + 0.56f }, kOnFront, kUp, 0.52f, 0.40f, 0.10f, 0.03f);
	armBand(b, f, 0.30f, 0.80f, 0.80f, kTeamCloth);
	armBand(b, f, 1.78f, 1.90f, 0.50f, kPiping);
	if (helmeted)
		steelHelmet(b, f);
	else
		fieldCap(b, f);
}
// A strap or sash from the right shoulder to the left hip, all the way round: how wide, how far out.
void sash(Builder &b, const Frame &f, Tint color, float width, float deep, float)
{
	part(b, "VEST", bone(f, "SPINE1"));
	slung(b, f, color, width, false, deep > 1.3f ? 0.13f : 0.05f);
}
// A bag or box hung on the belt, closed on every side: at an angle round the hips, as pouch().
void bag(Builder &b, const Frame &f, float angle, float z0, float z1, float w, float deep, float out, Tint color)
{
	const float a = angle * 0.0174533f, c = std::cos(a), s = std::sin(a);
	part(b, "PACKBAG", bone(f, "PELVIS", "")); // throws no shade on the thighs, which share one skin
	b.aim({ f.hip.x + 0.92f * out * c, 1.28f * out * s, 0.0f }, 0.0f, std::atan2(s, c * 1.25f) / 0.0174533f);
	b.tint = color;
	b.box(-0.30f, deep, -w * 0.5f, w * 0.5f, z0, z1, 0.09f);
	b.tint.r *= 0.8f; b.tint.g *= 0.8f; b.tint.b *= 0.8f;
	b.box(deep - 0.30f, deep + 0.05f, -w * 0.52f, w * 0.52f, z0 + (z1 - z0) * 0.5f, z1 + 0.04f, 0.04f);
	b.level();
}
// A bedroll across the shoulders in the team's colour, a square pack below it.
void bedroll(Builder &b, const Frame &f)
{
	const float N = f.neck.z, x = f.neck.x - 1.72f;
	part(b, "VEST", bone(f, "SPINE1"));
	b.tint = kSaddle;
	b.box(x - 0.55f, x + 0.65f, -0.95f, 0.95f, N - 2.75f, N - 0.70f, 0.18f);
	b.tint = kOlive;
	b.box(x - 0.68f, x + 0.60f, -0.70f, 0.70f, N - 2.45f, N - 1.55f, 0.14f);
	b.tint = kTeamCloth;
	b.turned({ x - 0.02f, -1.55f, N - 0.32f }, { x - 0.02f, 1.55f, N - 0.32f }, { { 0.0f, 0.30f }, { 0.03f, 0.56f }, { 0.97f, 0.56f }, { 1.0f, 0.30f } }, 10);
	b.tint = kSaddle;
	for (float y : { -0.80f, 0.80f })
		b.turned({ x - 0.02f, y - 0.10f, N - 0.32f }, { x - 0.02f, y + 0.10f, N - 0.32f }, { { 0.0f, 0.60f }, { 1.0f, 0.60f } }, 10);
}
// The flag he puts up on what he has taken.
void flagpole(Builder &b)
{
	b.level();
	static const char *const pole[3] = { "BIGPOLE02", "BIGPOLE03", "BIGPOLE01" }, *const flag[3] = { "FLAG01AN", "FLAG01BN", "FLAG01CN" };
	const float height[4] = { 1.5f, 9.1f, 14.9f, 25.8f };
	for (int i = 0; i < 3; ++i)
	{
		part(b, pole[i], pole[i], pole[i]);
		b.tint = kPiping;
		b.turned({ 0.0f, 17.1f, height[i] }, { 0.0f, 17.17f, height[i + 1] }, { { 0.0f, 0.18f - 0.03f * static_cast<float>(i) }, { 1.0f, 0.15f - 0.03f * static_cast<float>(i) } }, 8);
	}
	part(b, "FLAGBASE", "BOX01", "BOX01");
	b.tint = { 0.40f, 0.41f, 0.37f, 0.8f };
	b.box(-1.6f, 1.5f, 15.6f, 18.55f, 0.2f, 0.9f, 0.2f);
	b.turned({ 0.0f, 17.1f, 0.8f }, { 0.0f, 17.1f, 1.7f }, { { 0.0f, 1.0f }, { 0.6f, 0.75f }, { 1.0f, 0.35f } }, 10);
	const P2 at[4] = { { -0.14f, 17.3f }, { -2.8f, 17.5f }, { -5.05f, 16.8f }, { -6.85f, 15.4f } };
	const float low[4] = { 21.4f, 21.3f, 20.9f, 20.2f }, high[4] = { 25.6f, 25.45f, 25.0f, 24.5f };
	for (int i = 0; i < 3; ++i)
	{
		part(b, flag[i], flag[i], flag[i]);
		const P2 p = at[i], q = at[i + 1];
		const V3 n = unit(cross({ q.x - p.x, q.y - p.y, 0.0f }, kUp)) * 0.05f;
		auto strip = [&](float from, float to, float thick) {
			const float zp0 = low[i] + (high[i] - low[i]) * from, zp1 = low[i] + (high[i] - low[i]) * to, zq0 = low[i + 1] + (high[i + 1] - low[i + 1]) * from, zq1 = low[i + 1] + (high[i + 1] - low[i + 1]) * to;
			const V3 m = n * thick;
			b.block({ { V3{ p.x, p.y, zp0 } - m, V3{ q.x, q.y, zq0 } - m, V3{ q.x, q.y, zq0 } + m, V3{ p.x, p.y, zp0 } + m }, { V3{ p.x, p.y, zp1 } - m, V3{ q.x, q.y, zq1 } - m, V3{ q.x, q.y, zq1 } + m, V3{ p.x, p.y, zp1 } + m } });
		};
		b.tint = kTeamCloth;
		strip(0.0f, 1.0f, 1.0f);
		b.tint = kPiping;
		strip(0.06f, 0.16f, 1.8f);
	}
}

void rifleman(Builder &b)
{
	const Frame &f = kRifleman;
	regular(b, f, 1.04f, false, cloth(0.339f, 0.353f, 0.285f));
	bedroll(b, f);
	part(b, "BELT", bone(f, "PELVIS", ""));
	for (float a : { 38.0f, 72.0f, -38.0f, -72.0f })
		pouch(b, f, a, 7.75f, 8.65f, 0.62f, 0.30f, 1.06f, kSaddle);
	bag(b, f, 180.0f, 7.45f, 8.55f, 1.05f, 0.46f, 1.02f, kOlive);
	// His rifle: wood fore and aft, a straight magazine, a hood over the sights.
	part(b, "GUN", "BONE-GUN");
	b.origin = { -1.65f, -12.49f, 5.96f };
	b.tint = kWood;
	b.slab({ { -2.9f, -0.72f }, { -2.55f, -0.78f }, { -0.55f, -0.30f }, { -0.55f, 0.20f }, { -2.9f, 0.10f } }, -0.21f, 0.21f, 0.07f);
	b.slab({ { 1.85f, -0.34f }, { 4.6f, -0.26f }, { 4.6f, 0.16f }, { 1.85f, 0.22f } }, -0.26f, 0.26f, 0.08f);
	b.slab({ { -0.52f, -1.12f }, { -0.08f, -1.08f }, { 0.20f, -0.25f }, { -0.30f, -0.25f } }, -0.16f, 0.16f, 0.05f);
	b.tint = kArms;
	b.slab({ { -0.6f, -0.32f }, { 1.95f, -0.32f }, { 1.95f, 0.30f }, { 1.5f, 0.44f }, { -0.6f, 0.38f } }, -0.23f, 0.23f, 0.06f);
	b.slab({ { 0.86f, -1.42f }, { 1.46f, -1.46f }, { 1.50f, -0.25f }, { 0.86f, -0.25f } }, -0.17f, 0.17f, 0.05f);
	b.turned({ 4.5f, 0.0f, -0.04f }, { 7.45f, 0.0f, -0.04f }, { { 0.0f, 0.15f }, { 0.78f, 0.13f }, { 0.79f, 0.21f }, { 1.0f, 0.19f } }, 8);
	b.box(6.3f, 6.5f, -0.08f, 0.08f, 0.0f, 0.56f, 0.02f);
	b.box(0.9f, 1.3f, -0.12f, 0.12f, 0.36f, 0.66f, 0.03f);
	b.tint = kTeamCloth;
	b.box(3.2f, 3.8f, -0.30f, 0.30f, -0.36f, 0.24f, 0.05f);
	part(b, "GUNBLADE", "BONE-GUN", "BAYONETTE");
	b.origin = { -1.65f, -12.49f, 5.96f };
	b.tint = kSteel;
	b.slab({ { 6.6f, -0.42f }, { 9.6f, -0.32f }, { 10.4f, -0.20f }, { 9.6f, -0.16f }, { 6.6f, -0.16f } }, -0.06f, 0.06f, 0.02f);
	flagpole(b);
}

// A rotary gun fed by a belt from the drum on his back.
void heavyGunner(Builder &b)
{
	const Frame &f = kRifleman;
	regular(b, f, 1.14f, true, cloth(0.245f, 0.238f, 0.190f));
	const float N = f.neck.z, x = f.neck.x;
	part(b, "VEST", bone(f, "SPINE1"));
	b.tint = kOlive; // the drum in its frame
	b.turned({ x - 2.05f, -1.15f, N - 1.55f }, { x - 2.05f, 1.15f, N - 1.55f }, { { 0.0f, 0.85f }, { 0.04f, 1.05f }, { 0.96f, 1.05f }, { 1.0f, 0.85f } }, 14);
	b.tint = kTeamCloth;
	for (float side : { -1.0f, 1.0f })
		b.turned({ x - 2.05f, side * 1.12f, N - 1.55f }, { x - 2.05f, side * 1.32f, N - 1.55f }, { { 0.0f, 0.78f }, { 0.5f, 0.74f }, { 1.0f, 0.30f } }, 12);
	b.tint = kArms;
	b.box(x - 1.50f, x - 1.10f, -1.0f, 1.0f, N - 2.7f, N - 0.35f, 0.08f);
	b.tint = kPiping; // cartridges across the chest
	for (int i = 0; i < 6; ++i)
	{
		const float t = static_cast<float>(i) / 5.0f, y = -0.95f + 1.9f * t;
		b.plaque({ x + 1.40f - 0.34f * y * y, y, N - 2.35f + 1.35f * t }, unit(V3{ -0.6f * y, 1.0f, 0.0f }), unit(V3{ 0.0f, -0.45f, 1.0f }), 0.17f, 0.62f, 0.16f, 0.03f);
	}
	armBand(b, f, -0.18f, 0.26f, 0.98f, kOlive);
	kneePads(b, f, kSaddle);
	part(b, "GUN", "BONE-GUN");
	b.origin = { -1.65f, -12.49f, 5.96f };
	b.tint = kOlive;
	b.slab({ { -1.6f, -0.62f }, { 1.6f, -0.62f }, { 2.1f, -0.30f }, { 2.1f, 0.45f }, { 1.6f, 0.68f }, { -1.2f, 0.68f }, { -1.6f, 0.35f } }, -0.55f, 0.55f, 0.14f);
	b.tint = kTeamCloth;
	b.box(-0.9f, 0.5f, -0.60f, 0.60f, -0.18f, 0.24f, 0.05f);
	b.tint = kArms;
	for (int i = 0; i < 6; ++i)
	{
		const float a = 1.0471976f * static_cast<float>(i);
		b.rod({ 2.0f, 0.36f * std::cos(a), -0.08f + 0.36f * std::sin(a) }, { 7.35f, 0.36f * std::cos(a), -0.08f + 0.36f * std::sin(a) }, 0.145f, 5);
	}
	for (float at : { 2.1f, 4.5f, 6.6f })
		b.turned({ at, 0.0f, -0.08f }, { at + 0.34f, 0.0f, -0.08f }, { { 0.0f, 0.58f }, { 1.0f, 0.58f } }, 12);
	b.tint = kStock;
	b.slab({ { -0.35f, -1.55f }, { 0.08f, -1.55f }, { 0.25f, -0.5f }, { -0.22f, -0.5f } }, -0.16f, 0.16f, 0.05f);
	b.box(1.0f, 1.3f, -0.14f, 0.14f, 0.6f, 1.25f, 0.04f);
	b.box(0.5f, 2.3f, -0.17f, 0.17f, 1.15f, 1.45f, 0.06f);
	b.tint = kPiping;
	b.box(0.3f, 1.3f, 0.5f, 1.0f, -0.35f, 0.25f, 0.06f);
}

void rocketeer(Builder &b)
{
	const Frame &f = kRocketeer;
	regular(b, f, 1.08f, true, cloth(0.288f, 0.288f, 0.254f));
	const float N = f.neck.z, x = f.neck.x;
	part(b, "VEST", bone(f, "SPINE1"));
	b.tint = kSaddle; // a quiver with two spare rockets
	b.box(x - 2.15f, x - 1.10f, -1.05f, 1.05f, N - 3.0f, N - 0.9f, 0.20f);
	for (float y : { -0.52f, 0.52f })
	{
		b.tint = kOlive;
		b.turned({ x - 1.68f, y, N - 1.3f }, { x - 1.68f, y, N + 0.55f }, { { 0.0f, 0.36f }, { 1.0f, 0.36f } }, 10);
		b.tint = kCollar;
		b.turned({ x - 1.68f, y, N + 0.5f }, { x - 1.68f, y, N + 1.55f }, { { 0.0f, 0.43f }, { 0.35f, 0.40f }, { 1.0f, 0.08f } }, 10);
	}
	kneePads(b, f, kTeamCloth);
	part(b, "BELT", bone(f, "PELVIS", ""));
	for (float a : { 50.0f, 90.0f, -50.0f, -90.0f })
		pouch(b, f, a, 7.7f, 8.6f, 0.62f, 0.30f, 1.10f, kSaddle);
	// The launcher: a ribbed green tube with a flared tail, the head of the rocket out of its mouth.
	part(b, "GUN", "BONE_GUN");
	b.origin = { -1.96f, -10.38f, 10.86f };
	auto tube = [&](float x0, float x1, const Line &p, bool closed = true) { b.turned({ x0, 0.0f, -0.18f }, { x1, 0.0f, -0.18f }, p, 12, closed); };
	b.tint = kOlive;
	tube(-2.6f, 6.6f, { { 0.0f, 0.62f }, { 0.28f, 0.62f }, { 0.285f, 0.72f }, { 0.31f, 0.72f }, { 0.315f, 0.62f }, { 0.60f, 0.62f }, { 0.605f, 0.72f }, { 0.63f, 0.72f }, { 0.635f, 0.62f }, { 0.93f, 0.62f }, { 0.935f, 0.76f }, { 1.0f, 0.76f } });
	b.tint = kTeamCloth;
	tube(-3.5f, -2.5f, { { 0.0f, 0.55f }, { 0.0f, 0.95f }, { 0.75f, 0.70f }, { 1.0f, 0.66f } }, false);
	b.tint = kBore;
	tube(-2.7f, -3.5f, { { 0.0f, 0.0f }, { 0.0f, 0.50f }, { 1.0f, 0.55f } }, false);
	b.tint = kPiping;
	tube(5.2f, 5.6f, { { 0.0f, 0.67f }, { 1.0f, 0.67f } });
	b.tint = kCollar;
	tube(6.5f, 8.4f, { { 0.0f, 0.60f }, { 0.35f, 0.58f }, { 0.75f, 0.34f }, { 1.0f, 0.06f } });
	b.tint = kStock;
	b.slab({ { 0.0f, -1.70f }, { 0.42f, -1.65f }, { 0.62f, -0.75f }, { 0.12f, -0.75f } }, -0.17f, 0.17f, 0.05f);
	b.slab({ { 3.1f, -1.60f }, { 3.5f, -1.60f }, { 3.5f, -0.75f }, { 3.1f, -0.75f } }, -0.17f, 0.17f, 0.05f);
	b.slab({ { -1.6f, -1.05f }, { -0.2f, -1.05f }, { -0.2f, -0.65f }, { -1.6f, -0.65f } }, -0.40f, 0.40f, 0.10f);
	b.tint = kArms; // the sight, on the left
	b.box(1.2f, 2.5f, 0.60f, 1.20f, 0.10f, 0.72f, 0.09f);
	b.tint = kLens;
	b.plaque({ 2.5f, 0.90f, 0.41f }, kOnFront, kUp, 0.38f, 0.38f, 0.05f);
}

// The signals people. grey: the plain-clothes branch, in a buttoned coat.
void signaller(Builder &b, const Frame &f, bool grey)
{
	const Tint shirt = grey ? cloth(0.421f, 0.427f, 0.407f) : kJade, over = grey ? cloth(0.332f, 0.343f, 0.332f) : kPadded, legs = grey ? cloth(0.270f, 0.270f, 0.270f) : cloth(0.430f, 0.416f, 0.328f);
	Dress d = { shirt, shirt, legs, kBoot, kSkin };
	d.boot = 1.9f;
	d.skin = kSkin;
	d.rolled = !grey;
	body(b, f, d);
	waistcoat(b, f, over, 0.98f);
	collar(b, f, kCollar);
	belt(b, f, kSaddle, 1.0f);
	for (float a : { 55.0f, -55.0f })
		pouch(b, f, a, 7.75f, 8.65f, 0.75f, 0.34f, 1.04f, kSaddle);
	armBand(b, f, 0.28f, 0.80f, 0.80f, kTeamCloth);
	const float N = f.neck.z, x = f.neck.x;
	// The set on his back, dials outwards, a carrying rack round it.
	part(b, "VEST", bone(f, "SPINE1"));
	b.tint = kOlive;
	b.box(x - 2.30f, x - 1.05f, -1.15f, 1.15f, N - 3.1f, N - 0.25f, 0.14f);
	b.tint = kTeamCloth;
	b.box(x - 2.38f, x - 1.02f, -1.20f, 1.20f, N - 0.75f, N - 0.10f, 0.12f);
	b.tint = kArms;
	b.plaque({ x - 2.30f, 0.0f, N - 1.35f }, kOnBack, kUp, 1.7f, 0.85f, 0.08f, 0.04f);
	b.tint = kPiping;
	for (float y : { -0.5f, 0.0f, 0.5f })
		b.turned({ x - 2.34f, y, N - 1.35f }, { x - 2.52f, y, N - 1.35f }, { { 0.0f, 0.18f }, { 1.0f, 0.15f } }, 8);
	head(b, f, kSkin);
	hair(b, f, kCrown, 0.50f);
	const float hx = f.head.x + 0.08f, z = f.head.z;
	if (grey)
	{
		const Fitted fitted(b, f);
		b.tint = kTeamCloth; // a flat cap
		b.skin({ round(f, 1.12f, 0.92f, 0.80f, 0.0f, 0.05f), round(f, 1.20f, 1.12f, 0.98f, 0.08f, 0.0f), round(f, 1.52f, 1.10f, 0.98f, 0.04f, -0.10f), round(f, 1.86f, 0.60f, 0.55f, -0.05f, -0.10f) }, true, true, 0.9f);
	}
	{
	const Fitted fitted(b, f);
	// Earphones, and glasses against the glare of the screen.
	b.tint = kTeamCloth;
	for (float side : { -1.0f, 1.0f })
		b.turned({ hx - 0.02f, side * 0.68f, z + 0.66f }, { hx - 0.02f, side * 1.02f, z + 0.66f }, { { 0.0f, 0.42f }, { 0.7f, 0.42f }, { 1.0f, 0.28f } }, 10);
	b.tint = kArms;
	std::vector<Ring> band;
	for (int i = 0; i <= 6; ++i)
	{
		const float a = 3.1415927f * static_cast<float>(i) / 6.0f, c = std::cos(a), s = std::sin(a);
		const V3 o = { 0.0f, 0.90f * c, z + 0.75f + (grey ? 1.24f : 1.18f) * s }, out = { 0.0f, 0.10f * c, 0.10f * s };
		band.push_back({ V3{ hx - 0.16f, 0.0f, 0.0f } + o - out, V3{ hx + 0.12f, 0.0f, 0.0f } + o - out, V3{ hx + 0.12f, 0.0f, 0.0f } + o + out, V3{ hx - 0.16f, 0.0f, 0.0f } + o + out });
	}
	b.block(band);
	}
	glasses(b, f, kLens, kArms, 1.1f);
	// The mast in two lengths, cross-pieces at its top.
	part(b, "MASTA", "BONE_ANT_BOT|ANTENNA 2");
	b.tint = kArms;
	b.rod({ x - 1.45f, 1.05f, 11.2f }, { x - 1.45f, 1.18f, 14.7f }, 0.12f, 6);
	part(b, "MASTB", "BONE_ANT_TOP|ANTENNA 1");
	b.tint = kPiping;
	b.rod({ x - 1.45f, 1.18f, 14.6f }, { x - 1.45f, 1.36f, 17.9f }, 0.085f, 6);
	b.tint = kArms;
	b.rod({ x - 1.45f, 0.45f, 17.1f }, { x - 1.45f, 2.2f, 17.1f }, 0.06f, 4);
	b.rod({ x - 1.45f, 0.75f, 16.5f }, { x - 1.45f, 1.85f, 16.5f }, 0.06f, 4);
	part(b, "MASTLAMP", "BONE_TOLIGHT|MESH02");
	b.tint = { 0.95f, 0.16f, 0.06f, 0.25f };
	b.turned({ x - 1.45f, 1.36f, 17.85f }, { x - 1.45f, 1.37f, 18.2f }, { { 0.0f, 0.12f }, { 0.5f, 0.17f }, { 1.0f, 0.06f } }, 8);
	// The computer, held level; its lid hinges on the far side.
	part(b, "CASE", "BONE_CASE_MAIN|SUITCASE");
	b.tint = kOlive;
	b.box(-1.65f, 3.75f, -10.40f, -7.65f, 10.34f, 11.12f, 0.12f);
	b.tint = kArms;
	b.box(-1.25f, 3.35f, -9.75f, -7.95f, 11.10f, 11.18f, 0.03f);
	for (float at : { -1.35f, 3.45f })
		b.box(at - 0.14f, at + 0.14f, -7.72f, -7.50f, 10.6f, 10.95f, 0.03f);
	part(b, "CASELID", "BONE_CASE_LID|SUITCASE LID|SUITCASE");
	b.tint = kOlive;
	b.box(-1.65f, 3.75f, -10.40f, -7.65f, 11.26f, 11.52f, 0.08f);
	b.tint = kTeamCloth;
	b.box(-0.9f, 3.0f, -9.75f, -8.30f, 11.50f, 11.58f, 0.03f);
	b.tint = kLens; // the screen, inside
	b.plate({ { -1.2f, -10.05f }, { 3.3f, -10.05f }, { 3.3f, -8.0f }, { -1.2f, -8.0f } }, 11.22f, 11.27f);
}
// A dish on three legs, set up beside whoever works with it.
void dish(Builder &b, const char *joint, V3 at)
{
	part(b, "SATDISH", joint, "SATCOM");
	b.origin = at;
	b.tint = kArms;
	for (int i = 0; i < 3; ++i)
	{
		const float a = 2.0943951f * static_cast<float>(i) + 0.5f;
		b.rod({ 0.0f, 0.0f, 0.75f }, { 0.85f * std::cos(a), 0.85f * std::sin(a), -0.35f }, 0.08f, 5);
	}
	b.tint = kOlive;
	b.turned({ 0.0f, 0.0f, 0.6f }, { 0.45f, 0.0f, 1.5f }, { { 0.0f, 0.25f }, { 0.25f, 0.45f }, { 0.75f, 1.30f }, { 1.0f, 1.55f }, { 1.0f, 1.40f }, { 0.75f, 1.12f }, { 0.35f, 0.4f }, { 0.35f, 0.0f } }, 14, false);
	b.tint = kTeamCloth;
	b.turned({ 0.22f, 0.0f, 1.05f }, { 0.72f, 0.0f, 2.05f }, { { 0.0f, 0.08f }, { 0.75f, 0.07f }, { 0.76f, 0.2f }, { 1.0f, 0.16f } }, 8);
}
void operatorInField(Builder &b)
{
	signaller(b, kOperator, false);
	dish(b, "BONE_SATCOM", { -4.01f, -4.01f, 13.93f });
}
// This one has no skeleton: all of him hangs on one joint.
void operatorInGrey(Builder &b)
{
	signaller(b, kOperator, true);
	for (Part &p : b.parts)
		if (p.bones.compare(0, 4, "HCKR") == 0)
		{
			p.bones = "HACKER";
			p.second.clear();
			p.bends.clear();
		}
}

// The infiltrator: a courier's cropped jacket, midnight blue, a long scarf, dark cropped hair.
void infiltrator(Builder &b)
{
	const Frame &f = kInfiltrator;
	const Tint night = cloth(0.075f, 0.105f, 0.235f), slate = cloth(0.095f, 0.125f, 0.215f), tan = leather(0.34f, 0.24f, 0.145f);
	Dress d = { night, night, slate, kBoot, tan };
	d.boot = 3.5f;
	d.stout = 0.90f;
	d.skin = kSkin;
	body(b, f, d);
	const float N = f.neck.z, x = f.neck.x;
	vest(b, f, night, 9.75f, 0.90f);
	b.tint = kPiping; // a slanting fastening, and the hem
	trunk(b, f, { { 9.66f, 0.98f, 1.24f }, { 9.68f, 1.17f, 1.44f }, { 9.84f, 1.18f, 1.45f }, { 9.86f, 0.98f, 1.24f } }, 0.90f);
	{
		const Clay &on = fleshOf(b, f).trunk;
		auto lies = [&](float z, float y) { const V3 c = spine(f, z), way = unit(V3{ 1.0f, y, 0.0f }); return c + way * (on.out(c, way) + 0.07f); };
		ribbon(b, { { lies(9.9f, -0.45f), 0.14f }, { lies(10.3f, -0.18f), 0.14f }, { lies(10.7f, 0.10f), 0.14f }, { lies(N - 0.85f, 0.38f), 0.14f } }, kFore, 0.07f, 0.0f, 3);
	}
	scarf(b, f, kTeamCloth, 0.45f, 0.46f, 0.02f); // twice round the neck, its end down the back
	ribbon(b, { { { x - 0.80f, 0.45f, N + 0.10f }, 0.70f }, { { x - 1.02f, 0.52f, N - 0.5f }, 0.78f }, { { x - 1.12f, 0.60f, N - 1.3f }, 0.84f }, { { x - 1.10f, 0.68f, N - 2.1f }, 0.80f }, { { x - 1.05f, 0.75f, N - 2.8f }, 0.74f } }, { -1.0f, 0.1f, 0.0f }, 0.08f, 0.07f);
	b.tint = tan; // a flat satchel low on the back
	b.box(x - 1.62f, x - 0.92f, -1.05f, 0.25f, 8.95f, 10.35f, 0.14f);
	belt(b, f, tan, 0.92f);
	for (float a : { 65.0f, 115.0f, -65.0f })
		pouch(b, f, a, 7.65f, 8.45f, 0.60f, 0.28f, 0.98f, tan);
	kneePads(b, f, night);
	armBand(b, f, 1.42f, 1.72f, 0.56f, kTeamCloth);
	head(b, f, kSkin);
	hair(b, f, cloth(0.080f, 0.070f, 0.075f), 0.18f);
	b.tint = tan; // driving goggles pushed up
	browGoggles(b, f, tan, kLens);
	// The slim case on the right, a lid over a keyboard.
	part(b, "CASE", "BONE_CASE", "CASE");
	b.tint = { 0.62f, 0.63f, 0.65f, 0.35f, 0.5f };
	b.box(-2.55f, 2.75f, -9.90f, -7.05f, 11.02f, 11.62f, 0.12f);
	b.tint = kArms;
	b.box(-2.1f, 2.3f, -9.4f, -7.5f, 11.60f, 11.68f, 0.03f);
	part(b, "CASELID", "BONE_CASELID", "CASELID");
	b.tint = kTeamCloth;
	b.box(-2.55f, 2.75f, -9.90f, -7.05f, 11.78f, 12.02f, 0.08f);
	b.tint = kLens;
	b.plate({ { -2.1f, -9.55f }, { 2.3f, -9.55f }, { 2.3f, -7.4f }, { -2.1f, -7.4f } }, 11.74f, 11.79f);
	dish(b, "BONE_COMSAT", { -1.04f, -4.10f, 11.37f });
}

// Skirts of a coat: open in front, down to z.
void skirts(Builder &b, const Frame &f, Tint color, float z, float flare) { hangsFrom(b, f, color, f.pelvis + 0.92f, z, flare, 9.0f); }
void commander(Builder &b)
{
	const Frame &f = kCommander;
	const Tint coat = cloth(0.211f, 0.252f, 0.167f), dark = cloth(0.237f, 0.237f, 0.196f);
	Dress d = { coat, coat, dark, kBoot, kPalm };
	d.boot = 3.3f;
	d.stout = 1.06f;
	d.skin = kSkin;
	body(b, f, d);
	const float N = f.neck.z, x = f.neck.x, P = f.pelvis;
	skirts(b, f, coat, 3.7f, 0.35f);
	belt(b, f, kSaddle, 1.10f);
	b.tint = kPiping;
	b.plaque({ f.hip.x + 1.12f, 0.0f, P + 0.56f }, kOnFront, kUp, 0.56f, 0.44f, 0.10f, 0.03f);
	part(b, "BELT", bone(f, "PELVIS", ""));
	bag(b, f, 75.0f, 7.3f, 8.7f, 0.95f, 0.45f, 1.10f, kSaddle);
	collar(b, f, kCollar);
	part(b, "VEST", bone(f, "SPINE1"));
	{
	const Fitted fitted(b, f);
	const V3 lean = unit(V3{ -0.10f, 0.0f, 1.0f });
	b.tint = kPadded; // broad lapels
	for (float side : { -1.0f, 1.0f })
		b.plaque({ x + 1.02f, side * 0.48f, N - 1.05f }, unit(V3{ -0.35f * side, 1.0f, 0.0f }), lean, side > 0.0f ? Line{ { -0.35f, -0.95f }, { 0.32f, 0.10f }, { 0.20f, 0.85f }, { -0.18f, 0.85f } } : Line{ { 0.35f, -0.95f }, { 0.18f, 0.85f }, { -0.20f, 0.85f }, { -0.32f, 0.10f } }, 0.20f, 0.04f);
	b.tint = kPiping;
	for (float side : { -1.0f, 1.0f })
		for (float z : { N - 2.85f, N - 2.25f })
			b.plaque({ x + 1.08f, side * 0.42f, z }, kOnFront, kUp, 0.22f, 0.22f, 0.14f, 0.04f);
	}
	sash(b, f, kSaddle, 0.30f, 1.24f, 1.94f);
	part(b, "VEST", bone(f, "SPINE1"));
	epaulettes(b, f, kTeamCloth, 0.80f, 1.66f, 0.34f, 0.07f);
	epaulettes(b, f, kPiping, 0.92f, 1.56f, 0.09f, 0.12f);
	armBand(b, f, 0.42f, 0.82f, 0.80f, kTeamCloth);
	armBand(b, f, 1.76f, 1.84f, 0.54f, kCollar);
	head(b, f, kSkin);
	hair(b, f, kCrown, 0.45f);
	{
	const Fitted fitted(b, f);
	b.tint = kCollar; // the peaked cap: red band, wide crown in the team's colour
	b.skin({ round(f, 1.02f, 0.88f, 0.80f, 0.0f, 0.10f), round(f, 1.06f, 0.97f, 0.89f, 0.0f, 0.10f), round(f, 1.38f, 0.98f, 0.90f, 0.0f, 0.12f), round(f, 1.42f, 0.90f, 0.82f, 0.0f, 0.12f) }, true, true, 0.9f);
	b.tint = kTeamCloth;
	b.skin({ round(f, 1.38f, 0.94f, 0.86f, 0.0f, 0.12f), round(f, 1.62f, 1.38f, 1.30f, 0.0f, 0.16f), round(f, 1.80f, 1.36f, 1.28f, -0.02f, 0.18f), round(f, 2.02f, 0.80f, 0.74f, -0.04f, 0.18f), round(f, 2.05f, 0.22f, 0.20f, -0.04f, 0.18f) }, true, true, 0.9f);
	const float hx = f.head.x + 0.08f, z = f.head.z;
	b.tint = kBlack;
	b.slab({ { hx + 0.80f, z + 1.12f }, { hx + 1.32f, z + 1.02f }, { hx + 1.32f, z + 1.10f }, { hx + 0.80f, z + 1.26f } }, -0.60f, 0.60f, 0.03f);
	b.tint = kPiping;
	b.starOn({ hx + 0.99f, 0.0f, z + 1.36f }, kOnFront, kUp, 0.28f, 0.12f);
	}
	part(b, "GUN", "BONE_GUN");
	b.origin = { 1.42f, -6.74f, 11.0f };
	b.ax = { 0.0f, -1.0f, 0.0f }; b.ay = { 0.0f, 0.0f, -1.0f }; b.az = { 1.0f, 0.0f, 0.0f };
	pistol(b);
	b.tint = kArms;
	b.turned({ 1.3f, 0.0f, 0.17f }, { 1.85f, 0.0f, 0.17f }, { { 0.0f, 0.09f }, { 1.0f, 0.09f } }, 8);
}
// The envoy, in a buttoned tunic suit with a sash of the team's colour.
void envoy(Builder &b)
{
	const Frame &f = kEnvoy;
	const Tint suit = cloth(0.389f, 0.369f, 0.301f);
	Dress d = { suit, suit, cloth(0.301f, 0.284f, 0.237f), leather(0.16f, 0.10f, 0.07f), kSkin };
	d.boot = 1.2f;
	d.skin = kSkin;
	body(b, f, d);
	const float P = f.pelvis, N = f.neck.z, x = f.neck.x;
	hangsFrom(b, f, suit, P + 0.92f, P - 1.1f, 0.0f, 0.0f, 0.05f, "SKIRT", 0.02f);
	part(b, "VEST", bone(f, "SPINE1"));
	standing(b, f, suit, -0.10f, 0.34f, 0.08f);
	{
	const Fitted fitted(b, f);
	b.tint = kPiping;
	for (int i = 0; i < 4; ++i)
		b.plaque({ x + 0.98f - 0.02f * static_cast<float>(i == 3 ? 6 : i), 0.0f, N - 2.6f + 0.66f * static_cast<float>(i) }, kOnFront, kUp, 0.20f, 0.20f, 0.14f, 0.04f);
	b.tint = suit;
	b.tint.r *= 0.8f; b.tint.g *= 0.8f; b.tint.b *= 0.8f;
	for (float side : { -1.0f, 1.0f })
		b.plaque({ x + 0.92f, side * 0.78f, N - 1.35f }, unit(V3{ -0.45f * side, 1.0f, 0.0f }), kUp, 0.66f, 0.70f, 0.14f, 0.04f);
	}
	sash(b, f, kTeamCloth, 0.62f, 1.16f, 1.86f);
	armBand(b, f, 1.70f, 1.86f, 0.52f, kTeamCloth);
	head(b, f, kSkin);
	hair(b, f, cloth(0.420f, 0.420f, 0.427f), 0.42f);
	glasses(b, f, kGlass, kPiping);
}
}

const std::vector<Design> &designsChinaSoldiers()
{
	static const std::vector<Design> s_designs = {
		bright(2.18f, { "nicnsc_skn", { "nicnsc_f_skn" }, {}, {}, rifleman, false, false, 1024u, true }),
		bright(2.85f, { "nicnsci_skn", {}, {}, {}, heavyGunner, false, false, 1024u, true }),
		bright(2.30f, { "nimsst_skn", {}, {}, {}, rocketeer, false, false, 1024u, true }),
		bright(2.00f, { "nihckr_skn", {}, {}, {}, operatorInField, false, false, 1024u, true }),
		bright(1.95f, { "nihacker", {}, {}, {}, operatorInGrey, false, false, 1024u, true }),
		bright(1.92f, { "nihero_skn", {}, {}, {}, infiltrator, false, false, 1024u, true }),
		bright(2.40f, { "niofcr_skn", {}, {}, {}, commander, false, false, 1024u, true }),
		bright(1.44f, { "niambsdr_skn", {}, {}, {}, envoy, false, false, 1024u, true }),
	};
	return s_designs;
}

}
}
}
