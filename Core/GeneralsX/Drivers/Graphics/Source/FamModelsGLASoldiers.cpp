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

// FILE: FamModelsGLASoldiers.cpp ///////////////////////////////////////////////////
// Fire & Manoeuvre: the GLA's soldiers; see FamModel.h. Nobody was issued anything: sun-bleached
// shirts, waistcoats, patched trousers and work clothes, each man's own, with scarves, sashes and
// wraps in the team's colour. Designs of our own, on the joints of the game's skeletons at rest:
// arms straight out to the sides.
/////////////////////////////////////////////////////////////////////////////////

// GeneralsX @feature Jarrod Strachan 23/12/2026 New models: the GLA's soldiers.
#include "FamModelKitSoldiers.h"

namespace GeneralsX
{
namespace Graphics
{
namespace FamModel
{
namespace
{

const Frame kRebel = { "REPGRD", 7.93f, { -0.58f, 0.0f, 11.99f }, { -0.30f, 0.0f, 12.58f }, { -0.56f, 1.66f, 11.74f }, { -0.35f, 4.12f, 11.52f }, { 0.13f, 6.16f, 11.36f }, { -0.35f, 0.71f, 7.93f }, { -0.15f, 0.74f, 4.22f }, { -0.26f, 0.75f, 0.75f } };
const Frame kRocketMan = { "UISMSD", 7.93f, { -0.58f, 0.0f, 11.99f }, { -0.34f, 0.0f, 12.60f }, { -0.56f, 1.66f, 11.74f }, { -0.35f, 4.12f, 11.52f }, { 0.13f, 6.16f, 11.36f }, { -0.35f, 0.71f, 7.93f }, { -0.15f, 0.74f, 4.22f }, { -0.26f, 0.75f, 0.75f } };
const Frame kDefender = { "UITUNF", 7.93f, { -0.58f, 0.0f, 11.99f }, { -0.34f, 0.0f, 12.60f }, { -0.56f, 1.66f, 11.74f }, { -0.35f, 4.12f, 11.52f }, { 0.13f, 6.16f, 11.36f }, { -0.35f, 0.71f, 7.93f }, { -0.15f, 0.74f, 4.22f }, { -0.26f, 0.75f, 0.75f } };
const Frame kBomber = { "UITRST", 7.93f, { -0.24f, 0.0f, 11.63f }, { -0.22f, 0.0f, 12.28f }, { -0.27f, 1.66f, 11.38f }, { -0.26f, 4.32f, 11.16f }, { 0.18f, 6.36f, 10.98f }, { -0.35f, 0.71f, 7.93f }, { -0.16f, 0.80f, 4.22f }, { -0.46f, 0.88f, 0.76f } };
const Frame kMarksman = { "UIHERO", 7.93f, { -0.55f, 0.0f, 11.61f }, { -0.53f, 0.0f, 11.97f }, { -0.54f, 1.66f, 11.36f }, { -0.32f, 4.12f, 11.14f }, { 0.15f, 6.16f, 10.98f }, { -0.35f, 0.71f, 7.93f }, { -0.15f, 0.74f, 4.22f }, { -0.26f, 0.75f, 0.75f } };
const Frame kWorker = { "UIWRKR", 7.93f, { -0.78f, 0.0f, 11.97f }, { -0.78f, 0.0f, 12.62f }, { -0.67f, 1.61f, 11.98f }, { -0.43f, 3.34f, 11.80f }, { 0.18f, 5.12f, 11.67f }, { -0.35f, 0.71f, 7.93f }, { -0.37f, 0.74f, 4.22f }, { -0.76f, 0.76f, 0.75f } };
const Frame kHijacker = { "UIHJCK", 7.93f, { -0.56f, 0.0f, 11.70f }, { -0.34f, 0.0f, 12.26f }, { -0.54f, 1.66f, 11.45f }, { -0.33f, 4.12f, 11.23f }, { 0.15f, 6.16f, 11.07f }, { -0.35f, 0.71f, 7.93f }, { -0.14f, 0.74f, 3.99f }, { -0.24f, 0.75f, 0.75f } };
const Frame kGunner = { "UITECH", 7.93f, { -0.63f, 0.0f, 11.99f }, { -0.39f, 0.0f, 12.60f }, { -0.61f, 1.66f, 11.74f }, { -0.34f, 4.43f, 11.52f }, { 0.12f, 6.31f, 11.36f }, { -0.40f, 0.72f, 7.93f }, { -0.20f, 0.74f, 4.22f }, { -0.30f, 0.76f, 0.75f } };
const Frame kPoisoned = { "CIBURN", 7.93f, { -0.52f, 0.0f, 11.95f }, { -0.50f, 0.0f, 12.25f }, { -0.52f, 1.69f, 11.71f }, { -0.31f, 4.15f, 11.48f }, { 0.17f, 6.18f, 11.33f }, { -0.35f, 0.71f, 7.93f }, { -0.15f, 0.74f, 4.22f }, { -0.26f, 0.75f, 0.75f } };
// Four of the five in the crowd are of one size, the second is smaller.
Frame inCrowd(const char *who) { return { who, 7.59f, { -0.57f, 0.0f, 11.48f }, { -0.63f, 0.0f, 12.10f }, { -0.56f, 1.59f, 11.24f }, { -0.36f, 3.58f, 11.24f }, { 0.01f, 5.55f, 11.23f }, { -0.35f, 0.68f, 7.59f }, { -0.01f, 0.79f, 4.23f }, { -0.27f, 0.89f, 0.71f } }; }
const Frame kCrowdB = { "UIMOB02", 7.28f, { -0.49f, 0.0f, 10.95f }, { -0.54f, 0.0f, 11.55f }, { -0.47f, 1.55f, 10.87f }, { -0.53f, 3.30f, 10.82f }, { -0.14f, 5.31f, 10.76f }, { 0.07f, 0.66f, 7.28f }, { 0.28f, 0.75f, 3.37f }, { -0.31f, 0.85f, 0.68f } };

const Tint kOchre = printed(cloth(0.398f, 0.320f, 0.208f), 0.37f, 0.265f, 0.130f), kSand = cloth(0.450f, 0.402f, 0.324f), kBrick = cloth(0.277f, 0.179f, 0.145f), kStone = cloth(0.247f, 0.240f, 0.227f), kChalk = cloth(0.542f, 0.525f, 0.484f);
const Tint kSoot = cloth(0.085f, 0.082f, 0.086f), kAsh = cloth(0.150f, 0.146f, 0.146f), kMustard = cloth(0.46f, 0.345f, 0.085f);
const Tint kHide = leather(0.225f, 0.140f, 0.085f), kBoot = leather(0.050f, 0.036f, 0.026f), kStrap = leather(0.22f, 0.135f, 0.08f), kShells = { 0.58f, 0.43f, 0.17f, 0.35f, 0.6f }, kTimber = { 0.32f, 0.195f, 0.10f, 0.55f, 0.0f };
const Tint kSkin = { 0.62f, 0.415f, 0.28f, 0.72f, 0.0f }, kHair = cloth(0.094f, 0.077f, 0.067f), kToxin = { 0.28f, 0.56f, 0.14f, 0.25f, 0.0f }, kRusty = { 0.44f, 0.36f, 0.27f, 0.55f, 0.4f, Bare, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f };

// A ring round the head, h above its joint: how deep, how wide, moved forward, higher in front by tilt.
Ring round(const Frame &f, float h, float deep, float wide, float shift = 0.0f, float tilt = 0.0f, int n = 12)
{
	const float x = f.head.x + 0.08f + shift;
	Ring r = hoop({ x, f.neck.y, f.head.z + h }, kUp, kFore, deep, wide, n, 2.2f);
	for (V3 &p : r)
		p.z += (p.x - x) * tilt;
	return r;
}
// A scarf thrown round the neck and shoulders.
void neckerchief(Builder &b, const Frame &f, Tint color)
{
	const float N = f.neck.z;
	part(b, "VEST", bone(f, "SPINE1"));
	scarf(b, f, color, 0.85f, 0.40f, 0.03f);
	const Clay &on = fleshOf(b, f).trunk; // its corner on the chest
	auto lies = [&](float z) { const V3 c = spine(f, z); return c + kFore * (on.out(c, kFore) + 0.08f); };
	ribbon(b, { { lies(N - 0.85f), 1.25f }, { lies(N - 1.15f), 0.92f }, { lies(N - 1.45f), 0.52f }, { lies(N - 1.72f), 0.12f } }, kFore, 0.06f, 0.03f);
}
// A cloth wound round the head, its loose end down the back; or only round the brow (low: false).
void headwrap(Builder &b, const Frame &f, Tint color, bool full = true)
{
	head(b, f, kSkin);
	hair(b, f, kHair, 0.40f);
	turban(b, f, color, full ? 0.17f : 0.13f, full);
	const V3 h = f.head;
	const float z = h.z + (full ? 0.82f : 1.05f), w = full ? 1.0f : 0.34f;
	ribbon(b, { { { h.x - 0.72f, h.y, z }, 0.7f * w + 0.1f }, { { h.x - 0.86f, h.y - 0.02f, z - 0.45f }, 1.0f * w + 0.1f }, { { h.x - 0.98f, h.y - 0.05f, z - 0.95f }, 1.05f * w + 0.1f }, { { h.x - 1.12f, h.y - 0.08f, z - 1.45f }, 0.85f * w }, { { h.x - 1.20f, h.y - 0.10f, z - 1.85f }, 0.4f * w } }, { -1.0f, 0.0f, 0.0f }, 0.07f, 0.06f);
}
// The lower half of the face behind a cloth.
void facecloth(Builder &b, const Frame &f, Tint color)
{
	part(b, "HEAD", bone(f, "HEAD"));
	b.tint = color;
	roundHead(b, f, { { { 0.0f, 0.0f, -0.42f }, kUp, -0.02f }, { { 0.0f, 0.0f, -0.22f }, kUp, 0.06f }, { { 0.0f, 0.0f, 0.02f }, kUp, 0.05f }, { { 0.0f, 0.0f, 0.24f }, unit(V3{ 0.12f, 0.0f, 1.0f }), 0.07f }, { { 0.0f, 0.0f, 0.42f }, unit(V3{ 0.16f, 0.0f, 1.0f }), 0.05f }, { { 0.0f, 0.0f, 0.60f }, unit(V3{ 0.10f, 0.0f, 1.0f }), 0.04f }, { { 0.0f, 0.0f, 0.62f }, unit(V3{ 0.10f, 0.0f, 1.0f }), -0.05f } });
}
void beard(Builder &b, const Frame &f, Tint color) { whiskers(b, f, color); }
// A sash or strap from one shoulder to the other hip, all the way round; left: from the left shoulder.
void sash(Builder &b, const Frame &f, Tint color, float width, float deep, float, bool left = false)
{
	part(b, "VEST", bone(f, "SPINE1"));
	slung(b, f, color, width, left, deep > 1.3f ? 0.13f : 0.05f);
}
// A belt of cartridges worn the same way.
void bandolier(Builder &b, const Frame &f, float deep, float wide, bool left = false)
{
	sash(b, f, kStrap, 0.46f, deep, wide, left);
	const Slant s = slanting(f, left);
	const Clay &on = fleshOf(b, f).trunk;
	const V3 along = unit(cross(s.way, kFore));
	b.tint = kShells;
	for (int i = -4; i <= 4; ++i)
	{
		const float a = static_cast<float>(i) * 0.24f;
		const V3 way = kFore * std::cos(a) + along * std::sin(a), at = s.c + way * (on.out(s.c, way) + (deep > 1.3f ? 0.21f : 0.13f));
		b.turned(at - s.way * 0.24f, at + s.way * 0.27f, { { 0.0f, 0.085f }, { 0.62f, 0.085f }, { 0.72f, 0.055f }, { 1.0f, 0.02f } }, 7);
	}
}
// A piece of cloth lying on the chest from z0 to z1: half as wide as w, so far out of the trunk's middle.
void front(Builder &b, const Frame &f, float z0, float z1, float w0, float w1, float out0, float, Tint color)
{
	part(b, "VEST", bone(f, "SPINE1"));
	b.tint = color;
	apron(b, f, z0, z1, w0, w1, out0 > 1.2f ? 0.12f : 0.05f);
}
// The tails of a shirt or tunic over the trousers, down to z.
void shirtTails(Builder &b, const Frame &f, Tint color, float z, float flare = 0.0f) { hangsFrom(b, f, color, f.pelvis + 0.92f, z, flare); }
// Loose trousers, full over the shins and tied above the boots.
void baggy(Builder &b, const Frame &f, Tint color, float boot)
{
	static const char *const shin[2] = { "SHINL", "SHINR" };
	both(b, f, shin, "L CALF", "R CALF", "L THIGH", "R THIGH");
	b.tint = color;
	const V3 k = f.knee + V3{ 0.0f, 0.06f, 0.0f }, a = { f.knee.x * 0.45f + f.foot.x * 0.55f, f.foot.y + 0.06f, boot - 0.1f };
	limb(b, k, a, kFore, { { 0.02f, 0.62f, 0.56f }, { 0.45f, 0.78f, 0.70f }, { 0.86f, 0.80f, 0.72f }, { 1.0f, 0.50f, 0.46f } });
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
void satchel(Builder &b, const Frame &f, float angle, Tint color) { bag(b, f, angle, f.pelvis - 1.25f, f.pelvis + 0.45f, 1.45f, 0.62f, 1.10f, color); }
void flagpole(Builder &b)
{
	b.level();
	static const char *const pole[3] = { "BIGPOLE02", "BIGPOLE03", "BIGPOLE01" }, *const flag[3] = { "FLAG01AN", "FLAG01BN", "FLAG01CN" };
	const float height[4] = { 1.5f, 9.1f, 14.9f, 25.8f };
	for (int i = 0; i < 3; ++i)
	{
		part(b, pole[i], pole[i], pole[i]);
		b.tint = kTimber;
		b.turned({ -0.05f, 17.1f, height[i] }, { -0.05f, 17.17f, height[i + 1] }, { { 0.0f, 0.20f - 0.03f * static_cast<float>(i) }, { 1.0f, 0.17f - 0.03f * static_cast<float>(i) } }, 7);
	}
	part(b, "FLAGBASE", "BOX01", "BOX01"); // stones heaped round its foot
	b.tint = { 0.52f, 0.47f, 0.38f, 0.9f };
	for (int i = 0; i < 5; ++i)
	{
		const float a = 1.2566371f * static_cast<float>(i) + 0.2f, r = 0.98f, s = 0.46f + 0.08f * static_cast<float>(i % 3);
		const V3 c = { -0.1f + r * std::cos(a), 17.1f + r * std::sin(a), 0.42f };
		b.turned(c - kUp * 0.40f, c + kUp * (s + 0.1f), { { 0.0f, s * 0.9f }, { 0.4f, s * 1.1f }, { 1.0f, s * 0.45f } }, 5);
	}
	b.turned({ -0.05f, 17.1f, 0.2f }, { -0.05f, 17.1f, 1.7f }, { { 0.0f, 0.8f }, { 0.6f, 0.62f }, { 1.0f, 0.28f } }, 7);
	const P2 at[4] = { { -0.2f, 17.3f }, { -2.85f, 17.5f }, { -5.1f, 16.8f }, { -6.9f, 15.4f } };
	const float low[4] = { 21.4f, 21.6f, 21.0f, 20.9f }, high[4] = { 25.6f, 25.4f, 25.0f, 24.3f };
	for (int i = 0; i < 3; ++i)
	{
		part(b, flag[i], flag[i], flag[i]);
		const P2 p = at[i], q = at[i + 1];
		const V3 n = unit(cross({ q.x - p.x, q.y - p.y, 0.0f }, kUp)) * 0.05f;
		b.tint = kTeamCloth;
		b.block({ { V3{ p.x, p.y, low[i] } - n, V3{ q.x, q.y, low[i + 1] } - n, V3{ q.x, q.y, low[i + 1] } + n, V3{ p.x, p.y, low[i] } + n }, { V3{ p.x, p.y, high[i] } - n, V3{ q.x, q.y, high[i + 1] } - n, V3{ q.x, q.y, high[i + 1] } + n, V3{ p.x, p.y, high[i] } + n } });
	}
}

// Shapes are drawn along the line of the right arm: x away from the body, z to the front.
void alongArm(Builder &b, V3 at)
{
	b.origin = at;
	b.ax = { 0.0f, -1.0f, 0.0f }; b.ay = { 0.0f, 0.0f, -1.0f }; b.az = { 1.0f, 0.0f, 0.0f };
}
// An old automatic rifle: wooden stock, curved magazine, a rag tied round it. Along x from the grip, sights up.
void oldRifle(Builder &b, float muzzle, bool rag = true)
{
	b.tint = kTimber;
	b.slab({ { -2.5f, -0.80f }, { -2.2f, -0.86f }, { -0.5f, -0.28f }, { -0.5f, 0.22f }, { -2.5f, 0.06f } }, -0.19f, 0.19f, 0.06f);
	b.slab({ { -0.50f, -1.05f }, { -0.10f, -1.02f }, { 0.18f, -0.22f }, { -0.28f, -0.22f } }, -0.15f, 0.15f, 0.05f);
	b.slab({ { 1.75f, -0.32f }, { 3.7f, -0.24f }, { 3.7f, 0.10f }, { 1.75f, 0.12f } }, -0.24f, 0.24f, 0.07f);
	b.tint = kArms;
	b.slab({ { -0.55f, -0.28f }, { 1.8f, -0.28f }, { 1.8f, 0.28f }, { 1.3f, 0.40f }, { -0.55f, 0.32f } }, -0.21f, 0.21f, 0.05f);
	b.slab({ { 1.15f, -1.30f }, { 1.62f, -1.52f }, { 1.90f, -1.40f }, { 1.52f, -0.85f }, { 1.40f, -0.22f }, { 0.80f, -0.22f }, { 0.90f, -0.85f } }, -0.15f, 0.15f, 0.04f);
	b.turned({ 1.7f, 0.0f, 0.24f }, { 4.0f, 0.0f, 0.24f }, { { 0.0f, 0.12f }, { 1.0f, 0.12f } }, 6);
	b.turned({ 3.6f, 0.0f, -0.04f }, { muzzle, 0.0f, -0.04f }, { { 0.0f, 0.14f }, { 0.85f, 0.12f }, { 0.86f, 0.18f }, { 1.0f, 0.17f } }, 8);
	b.box(muzzle - 0.75f, muzzle - 0.58f, -0.06f, 0.06f, 0.0f, 0.48f, 0.02f);
	if (rag)
	{
		b.tint = kTeamCloth;
		b.turned({ 2.35f, 0.0f, -0.05f }, { 2.95f, 0.0f, -0.05f }, { { 0.0f, 0.33f }, { 0.5f, 0.38f }, { 1.0f, 0.33f } }, 8);
	}
}
// What sprays instead: a lance with a small flask under it, green in its window.
void sprayer(Builder &b, float muzzle)
{
	b.tint = kStrap;
	b.slab({ { -0.45f, -1.05f }, { -0.05f, -1.02f }, { 0.22f, -0.22f }, { -0.25f, -0.22f } }, -0.15f, 0.15f, 0.05f);
	b.tint = kRusty;
	b.turned({ -1.6f, 0.0f, 0.0f }, { 2.6f, 0.0f, 0.0f }, { { 0.0f, 0.26f }, { 0.05f, 0.40f }, { 0.92f, 0.40f }, { 1.0f, 0.24f } }, 8);
	b.tint = kToxin;
	b.turned({ 0.4f, 0.0f, 0.0f }, { 1.5f, 0.0f, 0.0f }, { { 0.0f, 0.44f }, { 1.0f, 0.44f } }, 8);
	b.turned({ 1.0f, 0.0f, -0.40f }, { 1.0f, 0.0f, -1.45f }, { { 0.0f, 0.2f }, { 0.2f, 0.42f }, { 0.9f, 0.42f }, { 1.0f, 0.25f } }, 8);
	b.tint = kArms;
	b.turned({ 2.5f, 0.0f, 0.0f }, { muzzle, 0.0f, 0.0f }, { { 0.0f, 0.17f }, { 0.80f, 0.15f }, { 0.81f, 0.24f }, { 1.0f, 0.36f } }, 8);
	b.tint = kTeamCloth;
	b.turned({ 3.0f, 0.0f, 0.0f }, { 3.7f, 0.0f, 0.0f }, { { 0.0f, 0.24f }, { 0.5f, 0.30f }, { 1.0f, 0.24f } }, 8);
}
// Two flasks of poison on the back, tied into a wooden frame.
void flasks(Builder &b, const Frame &f)
{
	const Fitted fitted(b, f);
	const float N = f.neck.z, x = f.neck.x - 1.85f;
	part(b, "VEST", bone(f, "SPINE1"));
	b.tint = kTimber;
	for (float z : { N - 2.75f, N - 0.75f })
		b.box(x + 0.35f, x + 0.75f, -1.25f, 1.25f, z, z + 0.30f, 0.04f);
	for (float y : { -0.62f, 0.62f })
	{
		b.tint = kToxin;
		b.turned({ x, y, N - 3.0f }, { x, y, N + 0.10f }, { { 0.0f, 0.38f }, { 0.08f, 0.62f }, { 0.85f, 0.62f }, { 1.0f, 0.28f } }, 7);
		b.tint = kTeamCloth;
		b.turned({ x, y, N - 1.75f }, { x, y, N - 1.05f }, { { 0.0f, 0.67f }, { 1.0f, 0.67f } }, 8);
		b.tint = kArms;
		b.turned({ x, y, N + 0.05f }, { x, y, N + 0.42f }, { { 0.0f, 0.20f }, { 1.0f, 0.14f } }, 4);
	}
}
// A breathing mask with one round window for each eye.
void breather(Builder &b, const Frame &f)
{
	const Fitted fitted(b, f);
	const float x = f.head.x + 0.08f, z = f.head.z;
	b.tint = kStrap;
	b.block({ { { x + 0.50f, -0.44f, z - 0.22f }, { x + 1.06f, -0.26f, z - 0.10f }, { x + 1.06f, 0.26f, z - 0.10f }, { x + 0.50f, 0.44f, z - 0.22f } }, { { x + 0.50f, -0.72f, z + 0.55f }, { x + 1.16f, -0.42f, z + 0.55f }, { x + 1.16f, 0.42f, z + 0.55f }, { x + 0.50f, 0.72f, z + 0.55f } }, { { x + 0.50f, -0.66f, z + 1.02f }, { x + 1.06f, -0.42f, z + 1.02f }, { x + 1.06f, 0.42f, z + 1.02f }, { x + 0.50f, 0.66f, z + 1.02f } } });
	b.tint = kToxin;
	for (float y : { -0.32f, 0.32f })
		b.turned({ x + 1.06f, y, z + 0.74f }, { x + 1.22f, y, z + 0.74f }, { { 0.0f, 0.22f }, { 1.0f, 0.19f } }, 6);
	b.tint = kRusty;
	b.turned({ x + 0.95f, 0.0f, z + 0.12f }, { x + 1.50f, 0.0f, z }, { { 0.0f, 0.24f }, { 0.4f, 0.32f }, { 1.0f, 0.30f } }, 8);
}

// The rebel: a tunic of sacking under a padded waistcoat, a wrap on his head, cartridges across him.
void rebelBase(Builder &b, Tint shirt, Tint waistcoat, bool masked)
{
	const Frame &f = kRebel;
	Dress d = { shirt, shirt, kSoot, kBoot, kSkin };
	d.boot = 1.9f;
	d.stout = 1.04f;
	d.skin = kSkin;
	d.rolled = true;
	body(b, f, d);
	shirtTails(b, f, shirt, 6.4f, 0.08f);
	baggy(b, f, kSoot, 1.9f);
	kneePads(b, f, kTeamCloth);
	vest(b, f, waistcoat, 9.1f, 1.02f);
	b.tint = kMustard; // the hem of the waistcoat
	trunk(b, f, { { 8.86f, 1.10f, 1.52f }, { 8.88f, 1.34f, 1.78f }, { 9.12f, 1.34f, 1.78f }, { 9.14f, 1.10f, 1.52f } }, 1.0f);
	bandolier(b, f, 1.32f, 2.10f);
	belt(b, f, kTeamCloth, 1.16f);
	satchel(b, f, 100.0f, kHide);
	neckerchief(b, f, kTeamCloth);
	armBand(b, f, 0.94f, 1.06f, 0.62f, kTeamCloth);
	if (!masked)
		armBand(b, f, 1.66f, 1.92f, 0.52f, kMustard);
	headwrap(b, f, kTeamCloth);
	if (masked)
		breather(b, f);
}
void rebel(Builder &b)
{
	rebelBase(b, kAsh, kSoot, false);
	beard(b, kRebel, kHair);
	part(b, "GUN", "BONE-GUN");
	alongArm(b, { 0.78f, -6.90f, 11.60f });
	oldRifle(b, 7.2f);
	flagpole(b);
}
void toxinRebel(Builder &b)
{
	rebelBase(b, kAsh, cloth(0.115f, 0.135f, 0.085f), true);
	flasks(b, kRebel);
	part(b, "GUN", "BONE-GUN");
	alongArm(b, { 0.78f, -6.90f, 11.60f });
	sprayer(b, 7.2f);
	flagpole(b);
}

// The rocket man: a boiler suit with its sleeves torn off, a big frame of rockets behind him.
void rocketMan(Builder &b)
{
	const Frame &f = kRocketMan;
	const Tint suit = kAsh;
	Dress d = { suit, suit, suit, kBoot, kStrap };
	d.boot = 2.5f;
	d.stout = 1.08f;
	d.skin = kSkin;
	d.rolled = true;
	body(b, f, d);
	vest(b, f, kStone, 8.95f, 1.08f);
	belt(b, f, kHide, 1.10f);
	for (float a : { 40.0f, -40.0f, 80.0f, -80.0f })
		pouch(b, f, a, 7.6f, 8.6f, 0.70f, 0.36f, 1.12f, kHide);
	kneePads(b, f, kTeamCloth);
	neckerchief(b, f, kTeamCloth);
	armBand(b, f, 0.35f, 0.85f, 0.82f, kTeamCloth);
	const float N = f.neck.z, x = f.neck.x;
	part(b, "VEST", bone(f, "SPINE1"));
	b.tint = kTimber;
	b.box(x - 2.35f, x - 1.25f, -1.10f, 1.10f, N - 3.2f, N - 1.5f, 0.12f);
	for (float y : { -0.68f, 0.0f, 0.68f })
	{
		b.tint = kRusty;
		b.turned({ x - 1.80f, y, N - 1.6f }, { x - 1.80f, y, N - 0.1f }, { { 0.0f, 0.20f }, { 1.0f, 0.20f } }, 8);
		b.tint = kShells;
		b.turned({ x - 1.80f, y, N - 0.15f }, { x - 1.80f, y, N + 0.95f }, { { 0.0f, 0.16f }, { 0.3f, 0.32f }, { 1.0f, 0.06f } }, 8);
	}
	headwrap(b, f, kTeamCloth);
	facecloth(b, f, kSoot);
	// The launcher on his shoulder: a square rack of two tubes welded from pipe, one over the other.
	part(b, "GUN", "BONE-GUN");
	b.origin = { -0.36f, -2.21f, 13.05f };
	for (float z : { 0.52f, -0.42f })
	{
		b.tint = kRusty;
		b.turned({ -5.6f, 0.0f, z }, { 4.6f, 0.0f, z }, { { 0.0f, 0.56f }, { 0.04f, 0.46f }, { 0.95f, 0.46f }, { 0.96f, 0.54f }, { 1.0f, 0.54f } }, 12);
		b.tint = kShells;
		b.turned({ 4.55f, 0.0f, z }, { 5.9f, 0.0f, z }, { { 0.0f, 0.42f }, { 0.3f, 0.40f }, { 1.0f, 0.06f } }, 10);
	}
	b.tint = kArms;
	for (float at : { -3.9f, -0.6f, 2.8f })
		b.box(at, at + 0.36f, -0.62f, 0.62f, -1.02f, 1.12f, 0.08f);
	b.tint = kTeamCloth;
	b.box(-2.9f, -1.5f, -0.54f, 0.54f, -0.96f, 1.06f, 0.12f);
	b.tint = kTimber;
	b.slab({ { 1.2f, -2.1f }, { 1.6f, -2.05f }, { 1.8f, -0.8f }, { 1.3f, -0.8f } }, -0.16f, 0.16f, 0.05f);
	b.slab({ { 3.2f, -1.9f }, { 3.6f, -1.9f }, { 3.6f, -0.8f }, { 3.2f, -0.8f } }, -0.16f, 0.16f, 0.05f);
	b.tint = kArms;
	b.box(1.4f, 2.4f, 0.56f, 0.98f, 0.5f, 1.2f, 0.07f);
}

// The bomber: a long pale shirt, charges in canvas round his body and a plunger in the hand.
void bomber(Builder &b)
{
	const Frame &f = kBomber;
	Dress d = { kStone, kStone, kAsh, kBoot, kSkin };
	d.boot = 1.3f;
	d.skin = kSkin;
	body(b, f, d);
	shirtTails(b, f, kStone, 6.1f, 0.10f);
	const Tint canvas = cloth(0.16f, 0.14f, 0.11f), charge = { 0.56f, 0.10f, 0.065f, 0.5f, 0.0f };
	vest(b, f, canvas, 8.6f, 1.06f);
	part(b, "VEST", bone(f, "SPINE1"));
	for (int i = 0; i < 10; ++i) // sticks all round
	{
		const float a = 6.2831853f * (static_cast<float>(i) + 0.5f) / 10.0f, c = std::cos(a), s = std::sin(a);
		const V3 m = spine(f, 9.6f), way = { c, s, 0.0f }, at = m + way * (fleshOf(b, f).trunk.out(m, way) + 0.30f) - kUp * 0.85f;
		b.tint = charge;
		b.turned(at, at + kUp * 1.75f, { { 0.0f, 0.17f }, { 0.03f, 0.21f }, { 0.97f, 0.21f }, { 1.0f, 0.15f } }, 10);
		b.tint = kArms; // its wire
		b.rod(at + kUp * 1.74f, at + kUp * 2.0f - way * 0.12f, 0.03f, 4);
	}
	b.tint = kArms;
for (float z : { 9.22f, 9.98f })
		trunk(b, f, { { z, 1.24f, 1.60f }, { z + 0.01f, 1.60f, 1.90f }, { z + 0.15f, 1.60f, 1.90f }, { z + 0.16f, 1.24f, 1.60f } }, 1.0f);
	b.tint = kShells; // the clock
	b.turned({ f.neck.x + 1.15f, 0.0f, 9.62f }, { f.neck.x + 1.52f, 0.0f, 9.62f }, { { 0.0f, 0.44f }, { 0.8f, 0.44f }, { 1.0f, 0.36f } }, 12);
	belt(b, f, kTeamCloth, 1.18f);
	armBand(b, f, 0.35f, 0.75f, 0.80f, kTeamCloth);
	neckerchief(b, f, kTeamCloth);
	facecloth(b, f, kSoot);
	headwrap(b, f, kTeamCloth, false);
	static const char *const hand[2] = { "HANDL", "HANDR" };
	both(b, f, hand, "L HAND", "R HAND");
	b.stamps.pop_back(); // only in the left hand
	b.tint = kArms;
	b.turned({ 0.62f, 6.95f, 10.55f }, { 0.62f, 6.95f, 11.65f }, { { 0.0f, 0.22f }, { 1.0f, 0.22f } }, 8);
	b.tint = charge;
	b.turned({ 0.62f, 6.95f, 11.65f }, { 0.62f, 6.95f, 11.95f }, { { 0.0f, 0.15f }, { 1.0f, 0.18f } }, 8);
}

// Those who hold the tunnels: earth-brown digging clothes, a miner's lamp, a pipe with one great rocket.
void digger(Builder &b, bool toxin)
{
	const Frame &f = kDefender;
	const Tint shirt = toxin ? cloth(0.33f, 0.34f, 0.15f) : kMustard, legs = kAsh;
	Dress d = { shirt, shirt, legs, kBoot, kStrap };
	d.boot = 2.9f;
	d.stout = 1.06f;
	d.skin = kSkin;
	body(b, f, d);
	vest(b, f, kSoot, 9.0f, 1.04f);
	sash(b, f, kTeamCloth, 0.80f, 1.42f, 2.12f, true);
	belt(b, f, kHide, 1.10f);
	satchel(b, f, 95.0f, kHide);
	bag(b, f, -60.0f, 7.5f, 8.6f, 0.8f, 0.4f, 1.12f, kHide);
	kneePads(b, f, kHide);
	armBand(b, f, 0.30f, 0.72f, 0.82f, kTeamCloth);
	armBand(b, f, 1.60f, 1.86f, 0.55f, kTeamCloth);
	if (toxin)
	{
		flasks(b, f);
		headwrap(b, f, kTeamCloth);
		breather(b, f);
	}
	else
	{
		// A coil of rope and a spade on his back.
		part(b, "VEST", bone(f, "SPINE1"));
		b.tint = kSand;
		b.turned({ -2.0f, 0.0f, 10.3f }, { -1.6f, 0.0f, 10.3f }, { { 0.0f, 0.60f }, { 0.0f, 1.10f }, { 1.0f, 1.10f }, { 1.0f, 0.60f }, { 0.0f, 0.60f } }, 12, false);
		b.tint = kTimber;
		b.rod({ -2.15f, 0.9f, 8.2f }, { -2.15f, -0.9f, 12.6f }, 0.11f, 6);
		b.tint = kRusty;
		b.plaque({ -2.1f, -1.05f, 13.0f }, kOnBack, unit(V3{ 0.0f, -0.38f, 0.92f }), { { -0.45f, -0.6f }, { 0.45f, -0.6f }, { 0.42f, 0.4f }, { 0.0f, 0.85f }, { -0.42f, 0.4f } }, 0.10f, 0.03f);
		headwrap(b, f, kTeamCloth);
		beard(b, f, kHair);
		b.tint = kRusty; // the lamp
		const float x = f.head.x + 0.08f, z = f.head.z;
		b.turned({ x + 0.95f, 0.0f, z + 1.55f }, { x + 1.35f, 0.0f, z + 1.58f }, { { 0.0f, 0.22f }, { 1.0f, 0.34f } }, 10);
		b.tint = kLamp;
		b.turned({ x + 1.33f, 0.0f, z + 1.58f }, { x + 1.40f, 0.0f, z + 1.585f }, { { 0.0f, 0.27f }, { 1.0f, 0.24f } }, 10);
	}
	part(b, "GUN", "BONE-GUN");
	b.origin = { -2.45f, -2.19f, 13.31f };
	const float z = -0.22f;
	b.tint = kTimber; // wood where the cheek lies, metal before and behind
	b.turned({ 0.6f, 0.0f, z }, { 4.4f, 0.0f, z }, { { 0.0f, 0.34f }, { 0.04f, 0.48f }, { 0.96f, 0.48f }, { 1.0f, 0.34f } }, 10);
	b.tint = kRusty;
	b.turned({ -3.6f, 0.0f, z }, { 8.0f, 0.0f, z }, { { 0.0f, 0.78f }, { 0.12f, 0.34f }, { 0.97f, 0.34f }, { 0.975f, 0.42f }, { 1.0f, 0.42f } }, 10);
	b.tint = kTeamCloth;
	b.turned({ -1.6f, 0.0f, z }, { -0.4f, 0.0f, z }, { { 0.0f, 0.38f }, { 0.5f, 0.46f }, { 1.0f, 0.38f } }, 8);
	b.tint = kArms;
	b.slab({ { 4.3f, -1.6f }, { 4.7f, -1.55f }, { 4.95f, -0.5f }, { 4.45f, -0.5f } }, -0.16f, 0.16f, 0.05f);
	b.slab({ { 6.0f, -1.5f }, { 6.4f, -1.5f }, { 6.4f, -0.5f }, { 6.0f, -0.5f } }, -0.16f, 0.16f, 0.05f);
	b.box(5.0f, 5.3f, -0.10f, 0.10f, 0.05f, 0.85f, 0.03f);
	part(b, "GUNROCKET", "BONE_WARHEAD", "WARHEAD");
	b.tint = toxin ? kToxin : kShells;
	b.turned({ 5.2f, -2.24f, 13.09f }, { 9.3f, -2.24f, 13.09f }, { { 0.0f, 0.24f }, { 0.22f, 0.26f }, { 0.36f, 0.80f }, { 0.62f, 0.74f }, { 0.94f, 0.16f }, { 1.0f, 0.05f } }, 12);
	b.tint = kBrick;
	b.turned({ 6.75f, -2.24f, 13.09f }, { 7.05f, -2.24f, 13.09f }, { { 0.0f, 0.83f }, { 1.0f, 0.82f } }, 12);
}
void tunnelDefender(Builder &b) { digger(b, false); }
void toxinDefender(Builder &b) { digger(b, true); }

// The marksman: a drover's pale coat in three tails, a wide straw hat with a band, a long scarf that
// streams behind him; the coat and the scarf go with the joints the game moves as cloth.
void marksman(Builder &b)
{
	const Frame &f = kMarksman;
	const Tint coat = printed(cloth(0.235f, 0.150f, 0.090f), 0.19f, 0.115f, 0.065f), shirt = cloth(0.235f, 0.250f, 0.215f), felt = printed(cloth(0.150f, 0.105f, 0.070f), 0.12f, 0.085f, 0.055f, 0.05f);
	Dress d = { shirt, coat, cloth(0.232f, 0.212f, 0.192f), kBoot, kStrap };
	d.boot = 3.4f;
	d.skin = kSkin;
	body(b, f, d);
	vest(b, f, coat, 8.7f, 1.02f);
	front(b, f, 8.75f, f.neck.z - 0.75f, 0.32f, 0.46f, 1.24f, 1.32f, shirt); // open in front
	bandolier(b, f, 1.38f, 1.92f, true);
	belt(b, f, kHide, 1.16f);
	b.tint = kShells;
	b.plaque({ f.hip.x + 1.18f, 0.0f, f.pelvis + 0.56f }, kOnFront, kUp, 0.5f, 0.42f, 0.10f, 0.03f);
	bag(b, f, 70.0f, 7.4f, 8.6f, 0.8f, 0.4f, 1.14f, kHide);
	neckerchief(b, f, kTeamCloth);
	armBand(b, f, 0.40f, 0.80f, 0.80f, kTeamCloth);
	armBand(b, f, 1.55f, 1.82f, 0.56f, kHide);
	// Each tail in two lengths, each bending into the next joint.
	const struct { const char *top, *end, *a, *b; V3 p, q; float w; } tails[3] = { { "TAILLA", "TAILLB", "BONE_CLOTH_06", "BONE_CLOTH_01", { -2.01f, 1.31f, 5.44f }, { -3.10f, 1.36f, 2.26f }, 0.72f }, { "TAILMA", "TAILMB", "BONE_CLOTH_05", "BONE_CLOTH_02", { -2.33f, 0.0f, 5.97f }, { -3.85f, 0.0f, 3.00f }, 0.80f }, { "TAILRA", "TAILRB", "BONE_CLOTH_04", "BONE_CLOTH_03", { -1.75f, -1.36f, 5.27f }, { -2.92f, -1.19f, 2.16f }, 0.72f } };
	for (const auto &t : tails)
	{
		const V3 top = { -1.30f, t.p.y * 0.78f, 8.30f }, tip = t.q + (t.q - t.p) * 0.32f;
		const V3 back = { -1.0f, 0.0f, 0.35f };
		part(b, t.top, bone(f, "PELVIS", ""));
		b.bends(t.a, (top + t.p) * 0.5f, unit(t.p - top));
		b.tint = coat;
		ribbon(b, { { top, t.w * 1.6f }, { top + (t.p - top) * 0.25f, t.w * 1.75f }, { (top + t.p) * 0.5f, t.w * 1.85f }, { top + (t.p - top) * 0.75f, t.w * 1.95f }, { t.p, t.w * 2.0f } }, back, 0.09f, 0.06f, 9);
		part(b, t.end, t.a);
		b.bends(t.b, (t.p + t.q) * 0.5f, unit(t.q - t.p));
		b.tint = coat;
		ribbon(b, { { t.p, t.w * 2.0f }, { t.p + (t.q - t.p) * 0.33f, t.w * 2.05f }, { t.p + (t.q - t.p) * 0.66f, t.w * 2.12f }, { t.q, t.w * 2.2f } }, back, 0.09f, 0.08f, 9);
		b.tint = kTeamCloth; // a hem in the team's colour
		ribbon(b, { { t.q, t.w * 2.2f }, { (t.q + tip) * 0.5f, t.w * 2.25f }, { tip, t.w * 2.25f } }, back, 0.10f, 0.08f, 9);
	}
	const V3 s0 = { -1.35f, 0.80f, 11.85f }, s1 = { -3.00f, 1.18f, 12.22f }, s2 = { -4.90f, 1.18f, 12.41f }, s3 = { -6.43f, 1.18f, 12.59f };
	auto strip = [&](V3 p, V3 q, float w0, float w1) {
		b.tint = kTeamCloth;
		const V3 m = (p + q) * 0.5f;
		ribbon(b, { { p, w0 * 2.0f }, { (p + m) * 0.5f, w0 * 1.5f + w1 * 0.5f }, { m, w0 + w1 }, { (m + q) * 0.5f, w0 * 0.5f + w1 * 1.5f }, { q, w1 * 2.0f } }, kUp, 0.07f, 0.08f, 7);
	};
	part(b, "SCARFA", bone(f, "SPINE1"));
	b.bends("BONE_CLOTH_07", (s0 + s1) * 0.5f, unit(s1 - s0));
	strip(s0, s1, 0.40f, 0.48f);
	part(b, "SCARFB", "BONE_CLOTH_07");
	b.bends("BONE_CLOTH_08", (s1 + s2) * 0.5f, unit(s2 - s1));
	strip(s1, s2, 0.48f, 0.52f);
	part(b, "SCARFC", "BONE_CLOTH_08");
	b.bends("BONE_CLOTH_09", (s2 + s3) * 0.5f, unit(s3 - s2));
	strip(s2, s3, 0.52f, 0.42f);
	head(b, f, kSkin);
	facecloth(b, f, kTeamCloth);
	hair(b, f, cloth(0.394f, 0.381f, 0.360f), 0.05f);
	{
	const Fitted fitted(b, f);
	b.tint = felt;
	b.skin({ round(f, 1.12f, 0.80f, 0.74f, -0.03f, 0.06f), round(f, 1.10f, 2.02f, 1.86f, -0.03f, 0.06f, 12), round(f, 1.22f, 2.00f, 1.84f, -0.03f, 0.06f), round(f, 1.30f, 1.00f, 0.90f, -0.03f, 0.06f), round(f, 1.95f, 0.84f, 0.74f, -0.05f, 0.04f), round(f, 2.12f, 0.42f, 0.36f, -0.05f, 0.0f) }, true, true, 0.7f);
	b.tint = kTeamCloth;
	b.skin({ round(f, 1.27f, 0.92f, 0.82f, -0.03f, 0.06f), round(f, 1.29f, 1.06f, 0.96f, -0.03f, 0.06f), round(f, 1.58f, 1.00f, 0.90f, -0.04f, 0.05f), round(f, 1.60f, 0.86f, 0.76f, -0.04f, 0.05f) }, true, true, 0.9f);
	}
	// The long rifle: walnut to the muzzle, brass bands, a slender telescope.
	part(b, "GUN", "BONE-GUN");
	b.origin = { -0.94f, -12.49f, 6.09f };
	b.tint = kTimber;
	b.slab({ { -3.0f, -0.95f }, { -2.6f, -1.02f }, { -0.4f, -0.52f }, { 0.4f, -0.46f }, { 5.6f, -0.40f }, { 5.6f, -0.08f }, { 0.4f, 0.10f }, { -0.4f, 0.02f }, { -3.0f, -0.10f } }, -0.24f, 0.24f, 0.08f);
	b.tint = kArms;
	b.box(0.2f, 2.1f, -0.20f, 0.20f, -0.10f, 0.36f, 0.05f);
	b.turned({ 2.0f, 0.0f, 0.06f }, { 9.0f, 0.0f, 0.06f }, { { 0.0f, 0.18f }, { 0.94f, 0.13f }, { 0.945f, 0.20f }, { 1.0f, 0.20f } }, 8);
	b.rod({ 0.9f, 0.0f, 0.12f }, { 0.75f, -0.55f, -0.12f }, 0.08f, 5);
	b.turned({ -0.2f, 0.0f, 0.72f }, { 3.2f, 0.0f, 0.72f }, { { 0.0f, 0.21f }, { 0.15f, 0.21f }, { 0.17f, 0.14f }, { 0.78f, 0.14f }, { 0.82f, 0.24f }, { 1.0f, 0.24f } }, 8);
	for (float at : { 0.6f, 1.8f })
		b.box(at, at + 0.2f, -0.08f, 0.08f, 0.3f, 0.64f);
	b.slab({ { 0.35f, -1.0f }, { 1.05f, -1.0f }, { 1.05f, -0.4f }, { 0.35f, -0.4f } }, -0.05f, 0.05f, 0.02f);
	b.tint = kShells;
	for (float at : { 3.2f, 5.2f })
		b.box(at, at + 0.22f, -0.28f, 0.28f, -0.44f, 0.28f, 0.05f);
	b.tint = kTeamCloth;
	b.box(-2.2f, -1.3f, -0.30f, 0.30f, -0.95f, 0.06f, 0.07f);
}

// The worker: blue trousers held by braces, a striped shirt, his tools; a hod for what he carries.
void worker(Builder &b)
{
	const Frame &f = kWorker;
	const Tint blue = cloth(0.211f, 0.306f, 0.476f), shirt = printed(cloth(0.696f, 0.642f, 0.540f), 0.60f, 0.50f, 0.36f);
	Dress d = { shirt, shirt, blue, kBoot, kSkin };
	d.boot = 2.9f;
	d.barefoot = true;
	d.skin = kSkin;
	d.rolled = true;
	body(b, f, d);
	belt(b, f, kHide, 1.06f);
	for (float a : { 60.0f, -60.0f, 120.0f })
		bag(b, f, a, 7.3f, 8.5f, 0.85f, 0.42f, 1.04f, kHide);
	b.tint = kTimber; // a hammer in his belt
	b.rod({ -0.25f, -1.72f, 6.6f }, { -0.25f, -1.72f, 8.9f }, 0.10f, 6);
	b.tint = kSteel;
	b.box(-0.75f, 0.30f, -1.90f, -1.54f, 8.75f, 9.12f, 0.06f);
	part(b, "VEST", bone(f, "SPINE1"));
	b.tint = blue; // the bib and its braces
	front(b, f, 8.95f, 10.75f, 0.80f, 0.68f, 1.10f, 1.22f, blue);
	for (float y : { -0.62f, 0.62f })
	{
		b.tint = blue;
		strap(b, f, y, 2.0f, 176.0f, 0.28f, 0.04f, 0.05f);
	}
	neckerchief(b, f, kTeamCloth);
	armBand(b, f, 0.88f, 1.04f, 0.64f, kTeamCloth);
	kneePads(b, f, kTeamCloth);
	headwrap(b, f, kTeamCloth);
	beard(b, f, kHair);
	// A long mallet, its head at the top.
	part(b, "GUN", "BONE-GUN");
	b.tint = kTimber;
	b.turned({ 1.50f, -5.62f, 0.4f }, { 1.80f, -5.62f, 9.2f }, { { 0.0f, 0.17f }, { 1.0f, 0.21f } }, 8);
	b.tint = kRusty;
	b.box(0.35f, 3.25f, -6.12f, -5.12f, 8.7f, 10.0f, 0.18f);
	b.tint = kTeamCloth;
	b.box(1.45f, 2.15f, -6.18f, -5.06f, 8.64f, 10.06f, 0.05f);
	// What finds mines: a ring at the end of a pole, a box with its needle half way up.
	part(b, "GUNFINDER", "BONE_MINED", "MINED_SKIN");
	b.tint = kTimber;
	b.turned({ -5.4f, 9.53f, 9.4f }, { 0.9f, 9.53f, 0.9f }, { { 0.0f, 0.15f }, { 1.0f, 0.15f } }, 7);
	b.tint = kTeamCloth;
	b.turned({ 1.3f, 9.53f, 0.35f }, { 1.3f, 9.53f, 0.75f }, { { 0.0f, 1.05f }, { 0.0f, 1.45f }, { 1.0f, 1.45f }, { 1.0f, 1.05f }, { 0.0f, 1.05f } }, 14, false);
	b.box(0.0f, 2.6f, 9.38f, 9.68f, 0.48f, 0.72f, 0.04f);
	b.tint = kTeamCloth;
	b.box(-3.6f, -2.2f, 8.95f, 10.1f, 5.7f, 6.9f, 0.14f);
	b.tint = kShells;
	b.plaque({ -2.9f, 9.53f, 6.9f }, kOnTop, kLeft, 0.8f, 0.6f, 0.08f, 0.03f);
	// A steel crate of supplies, strapped.
	part(b, "CASE", "BONE_BOX", "BOX");
	b.tint = { 0.33f, 0.36f, 0.33f, 0.5f, 0.4f, Painted };
	b.box(7.6f, 11.1f, -2.4f, 2.1f, 7.5f, 10.7f, 0.10f);
	b.tint = kGunmetal;
	for (float z : { 7.7f, 9.9f })
		b.box(7.48f, 11.22f, -2.52f, 2.22f, z, z + 0.6f, 0.06f);
	b.tint = kTeamCloth;
	b.box(8.9f, 9.8f, -2.56f, 2.26f, 7.42f, 10.8f, 0.05f);
}

// The hijacker: a mechanic in oily overalls, goggles on his brow, wires and a slim rod on his pack.
void hijacker(Builder &b)
{
	const Frame &f = kHijacker;
	const Tint overall = printed(cloth(0.496f, 0.489f, 0.455f), 0.36f, 0.34f, 0.30f, 0.14f);
	Dress d = { overall, overall, overall, kBoot, kStrap };
	d.boot = 2.2f;
	d.skin = kSkin;
	d.rolled = true;
	body(b, f, d);
	const float N = f.neck.z, x = f.neck.x;
	vest(b, f, kChalk, 9.0f, 1.0f);
	belt(b, f, kTeamCloth, 1.08f);
	for (float a : { 50.0f, -50.0f })
		bag(b, f, a, 7.4f, 8.5f, 0.8f, 0.4f, 1.06f, kHide);
	kneePads(b, f, kHide);
	part(b, "VEST", bone(f, "SPINE1"));
	b.tint = kHide; // the pack, a roll of tools strapped on top
	b.box(x - 2.25f, x - 1.05f, -1.15f, 1.15f, N - 2.9f, N - 0.55f, 0.24f);
	b.tint = kTeamCloth;
	b.turned({ x - 1.60f, -1.30f, N - 0.20f }, { x - 1.60f, 1.30f, N - 0.20f }, { { 0.0f, 0.25f }, { 0.04f, 0.46f }, { 0.96f, 0.46f }, { 1.0f, 0.25f } }, 10);
	b.tint = kShells; // a coil of wire
	b.turned({ x - 2.45f, -0.35f, N - 1.75f }, { x - 2.20f, -0.35f, N - 1.75f }, { { 0.0f, 0.36f }, { 0.0f, 0.66f }, { 1.0f, 0.66f }, { 1.0f, 0.36f }, { 0.0f, 0.36f } }, 12, false);
	part(b, "MAST", "BONE_ANTENABOT");
	b.bends("BONE_ANTENATOP", { -1.08f, 1.37f, 13.2f }, kUp);
	b.tint = kArms;
	b.turned({ -1.08f, 1.37f, 10.6f }, { -1.08f, 1.37f, 13.2f }, { { 0.0f, 0.13f }, { 1.0f, 0.10f } }, 6);
	b.turned({ -1.08f, 1.37f, 13.2f }, { -1.08f, 1.37f, 16.2f }, { { 0.0f, 0.10f }, { 0.93f, 0.05f }, { 0.94f, 0.15f }, { 1.0f, 0.13f } }, 6);
	armBand(b, f, 0.35f, 0.80f, 0.80f, kTeamCloth);
	armBand(b, f, 1.60f, 1.86f, 0.55f, kTeamCloth);
	headwrap(b, f, kTeamCloth);
	facecloth(b, f, kHide);
	browGoggles(b, f, kStrap, kLens, 0.13f);
}

// The saboteur: a night watchman's quilted jacket, a woollen cap, a box of charges and cutters.
void saboteur(Builder &b)
{
	const Frame &f = kWorker;
	const Tint jacket = kAsh, legs = kAsh;
	Dress d = { jacket, jacket, legs, kBoot, kStrap };
	d.boot = 2.6f;
	d.skin = kSkin;
	body(b, f, d);
	const float N = f.neck.z, x = f.neck.x;
	vest(b, f, cloth(0.145f, 0.165f, 0.105f), 9.1f, 1.02f);
	sash(b, f, kHide, 0.42f, 1.40f, 2.10f, true);
	belt(b, f, kHide, 1.08f);
	for (float a : { 35.0f, -35.0f, 75.0f, -75.0f })
		pouch(b, f, a, 7.5f, 8.6f, 0.68f, 0.36f, 1.08f, kHide);
	kneePads(b, f, kTeamCloth);
	armBand(b, f, 0.36f, 0.92f, 0.84f, kTeamCloth);
	armBand(b, f, 1.45f, 1.85f, 0.58f, kTeamCloth);
	part(b, "VEST", bone(f, "SPINE1"));
	b.tint = kRusty; // the box on his back, a warning strip round it
	b.box(x - 2.35f, x - 1.10f, -1.20f, 1.20f, N - 3.0f, N - 0.7f, 0.12f);
	b.tint = kHazard;
	b.box(x - 2.42f, x - 1.10f, -1.26f, 1.26f, N - 2.2f, N - 1.6f, 0.03f);
	b.tint = kTeamCloth;
	b.box(x - 2.40f, x - 1.05f, -1.24f, 1.24f, N - 0.85f, N - 0.45f, 0.10f);
	b.tint = kBrick; // cutters stuck through its straps, their handles up
	for (float side : { -1.0f, 1.0f })
		b.rod({ x - 1.75f, 0.10f * side, N - 0.5f }, { x - 1.75f, 0.45f * side, N + 1.1f }, 0.12f, 6);
	neckerchief(b, f, kStone);
	head(b, f, kSkin);
	beard(b, f, kHair);
	const Fitted fitted(b, f);
	b.tint = kTeamCloth; // the cap, turned up
	b.skin({ round(f, 0.62f, 0.84f, 0.76f, -0.08f, 0.30f), round(f, 0.66f, 1.02f, 0.92f, -0.08f, 0.30f), round(f, 1.10f, 1.02f, 0.92f, -0.06f, 0.22f), round(f, 1.14f, 0.90f, 0.80f, -0.06f, 0.20f), round(f, 1.62f, 0.78f, 0.68f, -0.06f, 0.10f), round(f, 2.00f, 0.36f, 0.32f, -0.06f, 0.0f) }, true, true, 0.8f);
}

// The crowd: five neighbours, no two dressed alike. Each has all the weapons; the game shows one.
void crowdWeapons(Builder &b, V3 rifle, V3 bottle, bool pistolToo, bool stone)
{
	part(b, "GUNRIFLE", "BONE-AK47", "AK47");
	alongArm(b, rifle);
	oldRifle(b, 6.7f, false);
	part(b, "GUNBOTTLE", "BONE_BOTTLE", "FIREBOMB_01");
	b.origin = bottle;
	b.tint = { 0.22f, 0.46f, 0.20f, 0.15f, 0.0f };
	b.turned({ -0.8f, 0.0f, 0.0f }, { 1.9f, 0.0f, 0.0f }, { { 0.0f, 0.42f }, { 0.04f, 0.50f }, { 0.55f, 0.50f }, { 0.75f, 0.20f }, { 1.0f, 0.20f } }, 10);
	b.tint = kChalk; // the rag in its neck
	b.turned({ 1.8f, 0.0f, 0.0f }, { 2.9f, 0.0f, 0.12f }, { { 0.0f, 0.17f }, { 0.5f, 0.28f }, { 1.0f, 0.07f } }, 6);
	if (pistolToo)
	{
		part(b, "GUNPISTOL", "BONE_GUN", "PISTOL_01");
		b.origin = { 0.68f, 6.31f, 10.87f };
		b.ax = { 0.0f, 0.92f, -0.39f }; b.az = { 1.0f, 0.0f, 0.0f }; b.ay = cross(b.az, b.ax);
		pistol(b);
	}
	if (stone)
	{
		part(b, "GUNSTONE", "BONE_ROCK", "ROCK_01");
		b.tint = { 0.56f, 0.51f, 0.43f, 0.95f, 0.0f };
		b.turned({ -0.24f, -5.85f, 9.6f }, { -0.10f, -5.25f, 10.5f }, { { 0.0f, 0.30f }, { 0.3f, 0.60f }, { 0.7f, 0.54f }, { 1.0f, 0.22f } }, 7);
	}
}
void neighbour(Builder &b, const Frame &f, const Tint &shirt, const Tint &legs, float tails, bool rolled, float stout = 1.0f)
{
	Dress d = { shirt, shirt, legs, kBoot, kSkin };
	d.boot = 1.3f;
	d.stout = stout;
	d.skin = kSkin;
	d.rolled = rolled;
	body(b, f, d);
	if (tails > 0.0f)
		shirtTails(b, f, shirt, tails, 0.10f);
}
void crowdA(Builder &b) // a baker: long brown tunic, white apron
{
	const Frame f = inCrowd("UIMOB01");
	neighbour(b, f, cloth(0.460f, 0.351f, 0.249f), kStone, 5.4f, true, 1.10f);
	front(b, f, 8.5f, 10.5f, 0.90f, 0.72f, 1.14f, 1.26f, kChalk);
	belt(b, f, kTeamCloth, 1.20f);
	armBand(b, f, 0.35f, 0.80f, 0.82f, kTeamCloth);
	head(b, f, kSkin);
	hair(b, f, kHair, 0.42f);
	beard(b, f, kHair);
	{
	const Fitted fitted(b, f);
	b.tint = kTeamCloth; // a low round cap
	b.skin({ round(f, 1.16f, 0.80f, 0.70f, -0.06f, 0.06f), round(f, 1.18f, 0.96f, 0.85f, -0.06f, 0.06f), round(f, 1.88f, 0.90f, 0.79f, -0.06f, 0.04f), round(f, 1.98f, 0.70f, 0.60f, -0.06f, 0.0f) }, true, true, 0.7f);
	}
	crowdWeapons(b, { 0.0f, -4.74f, 7.42f }, { -1.49f, -6.80f, 3.96f }, true, false);
}
void crowdB(Builder &b) // a schoolboy grown tall: football stripes, sleeves pushed up
{
	const Frame &f = kCrowdB;
	neighbour(b, f, kChalk, cloth(0.290f, 0.338f, 0.420f), 0.0f, true);
	part(b, "TRUNKBAND", bone(f, "SPINE1"));
	for (float z : { 8.75f, 9.55f, 10.25f })
	{
		b.tint = kTeamCloth;
		trunk(b, f, { { z, 0.94f, 1.24f }, { z + 0.02f, 1.10f, 1.42f + (z > 9.0f ? 0.16f : 0.0f) }, { z + 0.34f, 1.12f, 1.44f + (z > 9.0f ? 0.16f : 0.0f) }, { z + 0.36f, 0.94f, 1.24f } }, 1.0f);
	}
	belt(b, f, kHide, 1.0f);
	armBand(b, f, 0.50f, 0.80f, 0.76f, kTeamCloth);
	head(b, f, kSkin);
	hair(b, f, kHair, 0.30f);
	crowdWeapons(b, { 0.0f, -4.82f, 4.60f }, { 0.0f, -4.82f, 4.60f }, false, true);
}
void crowdC(Builder &b) // a shopkeeper: grey tunic, embroidered waistcoat, a full wrap
{
	const Frame f = inCrowd("UIMOB03");
	neighbour(b, f, cloth(0.556f, 0.549f, 0.522f), cloth(0.496f, 0.489f, 0.462f), 4.9f, false);
	vest(b, f, kBrick, 8.6f, 1.02f);
	b.tint = kShells;
	trunk(b, f, { { 8.52f, 1.0f, 1.3f }, { 8.54f, 1.20f, 1.46f }, { 8.74f, 1.21f, 1.47f }, { 8.76f, 1.0f, 1.3f } }, 1.0f);
	sash(b, f, kTeamCloth, 0.62f, 1.38f, 2.00f);
	headwrap(b, f, kTeamCloth);
	beard(b, f, cloth(0.445f, 0.431f, 0.418f));
	crowdWeapons(b, { 0.0f, -4.74f, 7.42f }, { -1.49f, -6.80f, 3.96f }, true, false);
}
void crowdD(Builder &b) // a farmer: rust-red shirt, straw-coloured sash, a scarf over head and shoulders
{
	const Frame f = inCrowd("UIMOB04");
	neighbour(b, f, cloth(0.492f, 0.288f, 0.206f), cloth(0.418f, 0.364f, 0.289f), 6.2f, true, 1.04f);
	baggy(b, f, cloth(0.418f, 0.364f, 0.289f), 1.3f);
	belt(b, f, kSand, 1.16f);
	neckerchief(b, f, kTeamCloth);
	headwrap(b, f, kTeamCloth);
	armBand(b, f, 1.62f, 1.84f, 0.54f, kTeamCloth);
	crowdWeapons(b, { 0.0f, -4.74f, 7.42f }, { -1.49f, -6.80f, 3.96f }, true, true);
}
void crowdE(Builder &b) // a driver: olive jacket over a pale shirt, a flat cap
{
	const Frame f = inCrowd("UIMOB05");
	neighbour(b, f, cloth(0.437f, 0.423f, 0.294f), cloth(0.345f, 0.304f, 0.270f), 6.4f, false);
	front(b, f, 8.45f, 10.7f, 0.26f, 0.46f, 1.04f, 1.14f, kChalk);
	neckerchief(b, f, kTeamCloth);
	armBand(b, f, 0.35f, 0.75f, 0.80f, kTeamCloth);
	head(b, f, kSkin);
	hair(b, f, kHair, 0.42f);
	{
	const Fitted fitted(b, f);
	b.tint = kTeamCloth;
	b.skin({ round(f, 1.12f, 0.90f, 0.78f, 0.0f, 0.05f), round(f, 1.20f, 1.12f, 0.98f, 0.10f, 0.0f), round(f, 1.50f, 1.12f, 0.98f, 0.05f, -0.10f), round(f, 1.86f, 0.60f, 0.55f, -0.05f, -0.10f) }, true, true, 0.9f);
	}
	crowdWeapons(b, { 0.0f, -4.74f, 7.42f }, { -1.49f, -6.80f, 3.96f }, true, false);
}

// The man at the gun of a pickup, dust goggles and all; the gun he has depends on what was salvaged.
void gunner(Builder &b)
{
	const Frame &f = kGunner;
	const Tint shirt = kSand;
	Dress d = { shirt, shirt, cloth(0.284f, 0.243f, 0.196f), kBoot, kStrap };
	d.boot = 2.4f;
	d.stout = 1.04f;
	d.skin = kSkin;
	body(b, f, d);
	vest(b, f, kBrick, 9.0f, 1.04f);
	bandolier(b, f, 1.34f, 2.10f);
	belt(b, f, kTeamCloth, 1.14f);
	kneePads(b, f, kHide);
	armBand(b, f, 0.35f, 0.80f, 0.82f, kTeamCloth);
	armBand(b, f, 1.55f, 1.84f, 0.56f, kHide);
	neckerchief(b, f, kTeamCloth);
	headwrap(b, f, kTeamCloth);
	facecloth(b, f, kChalk);
	b.tint = kGlass;
	b.skin({ round(f, 0.56f, 0.80f, 0.68f, 0.02f), round(f, 0.60f, 1.00f, 0.78f, 0.04f), round(f, 0.96f, 1.00f, 0.76f, 0.04f), round(f, 1.00f, 0.80f, 0.66f, 0.02f) }, true, true, 0.9f);
	for (Part &p : b.parts) // the game takes him away from his gun
		p.follows = "UITECH-SKN";
	// The post: a drum brake for its foot, pipe above.
	part(b, "GUNPOST", "TUR_POLE", "TUR_POLE");
	b.tint = kRusty;
	b.turned({ -8.35f, 0.0f, 3.4f }, { -8.35f, 0.0f, 4.4f }, { { 0.0f, 1.55f }, { 0.6f, 1.55f }, { 1.0f, 0.9f } }, 8);
	b.turned({ -8.35f, 0.0f, 4.2f }, { -8.35f, 0.0f, 11.6f }, { { 0.0f, 0.52f }, { 0.55f, 0.52f }, { 0.56f, 0.38f }, { 1.0f, 0.38f } }, 8);
	b.tint = kTeamCloth;
	b.turned({ -8.35f, 0.0f, 7.4f }, { -8.35f, 0.0f, 8.3f }, { { 0.0f, 0.57f }, { 0.5f, 0.64f }, { 1.0f, 0.57f } }, 8);
	auto mount = [&](const char *name, const char *follows) {
		part(b, name, "DUM-TUR", follows);
		b.aim({ -8.45f, 0.0f, 12.05f }, 0.0f, 180.0f); // it points the other way
		b.tint = kRusty;
		b.box(-0.55f, 0.75f, -0.62f, 0.62f, -0.95f, -0.45f, 0.06f);
		b.tint = kArms;
	};
	mount("GUNLIGHT", "20CAL"); // a machine gun with a jacketed barrel
	b.slab({ { -2.1f, -0.42f }, { 1.6f, -0.42f }, { 1.6f, 0.42f }, { -1.6f, 0.48f }, { -2.1f, 0.25f } }, -0.36f, 0.36f, 0.08f);
	b.turned({ 1.5f, 0.0f, 0.05f }, { 5.2f, 0.0f, 0.05f }, { { 0.0f, 0.34f }, { 1.0f, 0.32f } }, 8);
	b.turned({ 5.1f, 0.0f, 0.05f }, { 8.2f, 0.0f, 0.05f }, { { 0.0f, 0.16f }, { 0.88f, 0.15f }, { 0.89f, 0.26f }, { 1.0f, 0.30f } }, 8);
	b.tint = kGrille;
	for (float at : { 2.0f, 2.9f, 3.8f })
		b.box(at, at + 0.5f, -0.36f, 0.36f, -0.05f, 0.17f);
	b.tint = kTimber;
	for (float y : { -0.28f, 0.28f })
		b.rod({ -2.45f, y, -0.45f }, { -2.45f, y, 0.45f }, 0.12f, 6);
	b.tint = kShells;
	b.box(-0.3f, 0.7f, 0.36f, 1.05f, -0.55f, 0.35f, 0.06f);
	mount("GUNHEAVY", "50CAL"); // two heavier ones on either side of it, behind a plate of scrap
	for (float y : { -0.86f, 0.86f })
	{
		b.tint = kArms;
		b.box(-2.2f, 2.2f, y - 0.34f, y + 0.34f, -0.42f, 0.55f, 0.07f);
		b.turned({ 2.1f, y, 0.05f }, { 10.1f, y, 0.05f }, { { 0.0f, 0.30f }, { 0.35f, 0.28f }, { 0.36f, 0.19f }, { 0.88f, 0.17f }, { 0.89f, 0.30f }, { 1.0f, 0.30f } }, 8);
	}
	b.tint = kRusty;
	b.plaque({ 1.75f, 0.0f, 0.75f }, kOnFront, kUp, { { -1.55f, -1.6f }, { 1.55f, -1.6f }, { 1.55f, 0.6f }, { 1.0f, 1.6f }, { -1.0f, 1.6f }, { -1.55f, 0.6f } }, 0.16f, 0.04f);
	b.tint = kTeamCloth;
	b.plaque({ 1.92f, 0.0f, 1.45f }, kOnFront, kUp, 1.5f, 0.45f, 0.05f);
	mount("GUNROCKETS", "RPG"); // a bundle of three tubes over it
	for (int i = 0; i < 3; ++i)
	{
		const float a = 1.5707963f + 2.0943951f * static_cast<float>(i), y = 0.55f * std::cos(a), z = 1.32f + 0.55f * std::sin(a);
		b.tint = kRusty;
		b.turned({ -4.2f, y, z }, { 6.2f, y, z }, { { 0.0f, 0.62f }, { 0.08f, 0.46f }, { 0.96f, 0.46f }, { 0.965f, 0.54f }, { 1.0f, 0.54f } }, 8);
		b.tint = kShells;
		b.turned({ 6.1f, y, z }, { 8.4f, y, z }, { { 0.0f, 0.42f }, { 0.35f, 0.44f }, { 1.0f, 0.06f } }, 7);
	}
	b.tint = kTeamCloth;
	b.turned({ 0.8f, 0.0f, 1.32f }, { 1.9f, 0.0f, 1.32f }, { { 0.0f, 1.05f }, { 1.0f, 1.05f } }, 8);
}

// Someone the poison has caught: ordinary clothes, all of it stained: green, or as better poisons are
// blue or purple.
struct Stain { float r, g, b; };
const Stain kGreenStain = { 0.33f, 0.52f, 0.20f }, kBlueStain = { 0.14f, 0.46f, 0.62f }, kPurpleStain = { 0.50f, 0.16f, 0.56f };
Tint stained(float r, float g, float b, const Stain &s, float k = 1.0f) { return printed(cloth(r * 0.8f + s.r * 0.2f, g * 0.8f + s.g * 0.2f, b * 0.8f + s.b * 0.2f), s.r * k, s.g * k, s.b * k, 0.08f); }
void poisoned(Builder &b, const Stain &s)
{
	const Frame &f = kPoisoned;
	const Tint shirt = stained(0.52f, 0.48f, 0.41f, s), legs = stained(0.37f, 0.33f, 0.32f, s, 0.83f);
	Dress d = { shirt, shirt, legs, kHide, { 0.40f + s.r * 0.45f, 0.30f + s.g * 0.45f, 0.20f + s.b * 0.45f, 0.6f, 0.0f } };
	d.boot = 1.5f;
	d.skin = d.glove;
	d.rolled = true;
	body(b, f, d);
	shirtTails(b, f, shirt, 6.6f);
	head(b, f, d.skin);
	hair(b, f, cloth(0.10f + s.r * 0.2f, 0.10f + s.g * 0.2f, 0.08f + s.b * 0.2f), 0.40f);
	for (Part &p : b.parts) // its spine is one joint
	{
		std::vector<std::string *> all = { &p.bones, &p.second };
		for (Part::Bend &bend : p.bends)
			all.push_back(&bend.bones);
		for (std::string *names : all)
			if (const size_t at = names->find("CIBURN SPINE1"); at != std::string::npos)
				names->replace(at, 13, "CIBURN SPINE");
	}
}
void poisonedGreen(Builder &b) { poisoned(b, kGreenStain); }
void poisonedBlue(Builder &b) { poisoned(b, kBlueStain); }
void poisonedPurple(Builder &b) { poisoned(b, kPurpleStain); }
// The same for a bomber: his long shirt and headcloth.
void bomberPoisoned(Builder &b, const Stain &s)
{
	const Frame &f = kBomber;
	const Tint shirt = stained(0.50f, 0.47f, 0.41f, s);
	Dress d = { shirt, shirt, stained(0.17f, 0.16f, 0.16f, s, 0.7f), kBoot, { 0.38f + s.r * 0.45f, 0.28f + s.g * 0.45f, 0.19f + s.b * 0.45f, 0.6f, 0.0f } };
	d.boot = 1.3f;
	d.skin = d.glove;
	body(b, f, d);
	shirtTails(b, f, shirt, 6.1f, 0.10f);
	vest(b, f, cloth(0.16f, 0.14f, 0.11f), 8.6f, 1.06f);
	facecloth(b, f, kSoot);
	headwrap(b, f, stained(0.30f, 0.28f, 0.26f, s), false);
}
void bomberGreen(Builder &b) { bomberPoisoned(b, kGreenStain); }
void bomberBlue(Builder &b) { bomberPoisoned(b, kBlueStain); }
void bomberPurple(Builder &b) { bomberPoisoned(b, kPurpleStain); }
// Someone whose clothes are on fire: scorched black, glowing where it still burns.
void burning(Builder &b)
{
	const Frame &f = kPoisoned;
	const Tint shirt = printed(cloth(0.27f, 0.125f, 0.055f), 0.085f, 0.062f, 0.05f, 0.09f), legs = printed(cloth(0.19f, 0.10f, 0.05f), 0.07f, 0.055f, 0.045f, 0.09f);
	Dress d = { shirt, shirt, legs, kSoot, { 0.17f, 0.105f, 0.075f, 0.8f, 0.0f } };
	d.skin = d.glove;
	body(b, f, d);
	shirtTails(b, f, shirt, 6.6f);
	head(b, f, d.skin);
	hair(b, f, cloth(0.05f, 0.043f, 0.04f), 0.40f);
}
}

const std::vector<Design> &designsGLASoldiers()
{
	static const std::vector<Design> s_designs = {
		bright(1.82f, { "uirgrd_skn", { "uirgrd_f_skn" }, {}, {}, rebel, false, false, 1024u, true }),
		bright(1.52f, { "uirgrdtox_skn", { "uirgrdtoxf_skn" }, {}, {}, toxinRebel, false, false, 1024u, true }),
		bright(2.85f, { "uismsd_skn", {}, {}, {}, rocketMan, false, false, 1024u, true }),
		bright(1.50f, { "uitrst_skn", { "uiter_local_skn" }, {}, {}, bomber, false, false, 1024u, true }),
		bright(2.42f, { "uitunf_skn", { "uitunf_skn2" }, {}, {}, tunnelDefender, false, false, 1024u, true }),
		bright(2.45f, { "uitunftox_skn", {}, {}, {}, toxinDefender, false, false, 1024u, true }),
		bright(2.54f, { "uihero_skn", {}, {}, {}, marksman, false, false, 1024u, true }),
		bright(1.76f, { "uiwrkr_skn", {}, {}, {}, worker, false, false, 1024u, true }),
		bright(2.09f, { "uihjck_skn", {}, {}, {}, hijacker, false, false, 1024u, true }),
		bright(2.40f, { "uisabotr_skn", {}, {}, {}, saboteur, false, false, 1024u, true }),
		bright(1.72f, { "uimob01_skn", {}, {}, {}, crowdA, false, false, 1024u, true }),
		bright(1.58f, { "uimob02_skn", {}, {}, {}, crowdB, false, false, 1024u, true }),
		bright(1.64f, { "uimob03_skn", {}, {}, {}, crowdC, false, false, 1024u, true }),
		bright(1.76f, { "uimob04_skn", {}, {}, {}, crowdD, false, false, 1024u, true }),
		bright(1.66f, { "uimob05_skn", {}, {}, {}, crowdE, false, false, 1024u, true }),
		bright(1.71f, { "uitech_skn", {}, {}, {}, gunner, false, false, 1024u, true }),
		bright(1.50f, { "citoxdth_skn", {}, {}, {}, poisonedGreen, false, false, 1024u, true }),
		bright(1.95f, { "citoxdth_sknb", {}, {}, {}, poisonedBlue, false, false, 1024u, true }),
		bright(1.40f, { "citoxdth_sknp", {}, {}, {}, poisonedPurple, false, false, 1024u, true }),
		bright(1.64f, { "uitrst_skng", {}, {}, {}, bomberGreen, false, false, 1024u, true }),
		bright(1.82f, { "uitrst_sknb", {}, {}, {}, bomberBlue, false, false, 1024u, true }),
		bright(1.55f, { "uitrst_sknp", {}, {}, {}, bomberPurple, false, false, 1024u, true }),
		bright(2.13f, { "ciburn_skn", {}, {}, {}, burning, false, false, 1024u, true }),
	};
	return s_designs;
}

}
}
}
