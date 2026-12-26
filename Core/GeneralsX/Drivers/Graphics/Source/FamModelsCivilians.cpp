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

// FILE: FamModelsCivilians.cpp /////////////////////////////////////////////////////
// Fire & Manoeuvre: the people of the towns and their animals; see FamModel.h.
/////////////////////////////////////////////////////////////////////////////////

// GeneralsX @feature Jarrod Strachan 24/12/2026 New models: the people of the towns and their animals.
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
// Plain cloth: hardly patchy; or faded towards another colour in places.
inline Tint woven(float r, float g, float b) { Tint t = cloth(r, g, b); t.r2 = r * 0.93f; t.g2 = g * 0.93f; t.b2 = b * 0.93f; t.blotch = 0.16f; return t; }
inline Tint faded(Tint one, float r, float g, float b, float size = 0.16f) { return printed(one, (one.r + r) * 0.5f, (one.g + g) * 0.5f, (one.b + b) * 0.5f, size); }
const Tint kPaleSkin = { 0.66f, 0.46f, 0.34f, 0.72f }, kWarmSkin = { 0.62f, 0.42f, 0.28f, 0.72f }, kBrownSkin = { 0.36f, 0.225f, 0.14f, 0.68f }, kDeepSkin = { 0.25f, 0.155f, 0.10f, 0.66f };
const Tint kBlackHair = woven(0.055f, 0.050f, 0.052f), kBrownHair = woven(0.20f, 0.125f, 0.075f), kFairHair = woven(0.62f, 0.47f, 0.20f), kGreyHair = woven(0.36f, 0.34f, 0.32f);
const Tint kDarkLeather = leather(0.075f, 0.052f, 0.038f), kTan = leather(0.36f, 0.24f, 0.13f), kStraw = { 0.60f, 0.54f, 0.35f, 0.9f }, kDarkStraw = { 0.42f, 0.36f, 0.18f, 0.9f };
const Tint kTimber = { 0.36f, 0.23f, 0.13f, 0.75f }, kIron = { 0.16f, 0.155f, 0.15f, 0.55f, 0.5f }, kBrassy = { 0.60f, 0.46f, 0.19f, 0.35f, 0.6f }, kRope = { 0.42f, 0.34f, 0.21f, 0.95f };

float ramped(float x, float a, float b) { const float t = std::clamp((x - a) / (b - a), 0.0f, 1.0f); return t * t * (3.0f - 2.0f * t); }

const Build kWoman = { 0.82f, 0.91f, 0.82f, 1.02f, 0.88f, 0.24f, true }, kLean = { 0.90f, 0.93f, 0.93f, 0.95f, 0.95f }, kSturdy = { 1.05f, 1.03f, 1.12f, 1.05f, 1.04f };

// Skin with the brows and the stubble that go with it.
Tint face(Tint skin) { return skin.kind == Flesh ? skin : flesh(skin.r, skin.g, skin.b, 0.07f, 0.05f, 0.04f, 0.12f); }
struct Clothes
{
	Tint shirt, trousers, shoes, skin;
	float sleeve = 2.0f; // how far down they reach: 0 the shoulder, 1 the elbow, 2 the wrist
	float hem = 0.62f;   // how high above the ground the trousers end
	float flare = 0.0f;  // how much wider they are there
	Feet feet = Shoes;
	float boot = 2.9f;
	float stout = 0.96f;
	Tint hands = { 0.0f, 0.0f, 0.0f }; // gloves; black: none
	bool skirted = false; // a skirt or a coat hides the thighs
	bool jacket = false;  // and something else the shirt
};

// Begins a part of the trunk, which bends at the waist.
void onTrunk(Builder &b, const Frame &f, const char *name)
{
	part(b, name, bone(f, "PELVIS", ""));
	b.bends(bone(f, "SPINE1"), { 0.0f, 0.0f, f.pelvis + 1.2f }, kUp);
}

void figure(Builder &b, const Frame &f, const Clothes &c, const Build &shape = { 0.97f })
{
	const Tint skin = face(c.skin);
	Dress d = { c.shirt, c.shirt, c.trousers, c.shoes, c.hands.r > 0.0f ? c.hands : skin };
	d.skin = skin;
	d.reach = c.sleeve;
	d.bare = c.sleeve < 0.2f;
	d.feet = c.feet;
	d.boot = c.feet == Boots ? c.boot : std::max(c.hem, 0.45f) + 0.14f;
	d.flare = c.flare;
	d.stout = c.stout;
	d.build = shape;
	body(b, f, d);
}

// The place on the shirt at a height and so far to the left, and which way is out; behind: on the back.
struct Spot { V3 at, out; };
Spot onShirt(Builder &b, const Frame &f, float z, float y, bool behind = false, float = 0.96f)
{
	const Clay &on = fleshOf(b, f).trunk;
	const V3 c = spine(f, z) + V3{ 0.0f, y, 0.0f }, way = behind ? kFore * -1.0f : kFore, p = c + way * on.out(c, way);
	return { p, on.normal(p) };
}
// On top of the shoulder.
Spot onShoulder(Builder &b, const Frame &f, float y)
{
	const Clay &on = fleshOf(b, f).trunk;
	const V3 c = { f.neck.x, f.neck.y + y, f.neck.z - 0.55f }, p = c + kUp * on.out(c, kUp);
	return { p, on.normal(p) };
}
// A strap through places, so wide, lying on what is under it.
void strap(Builder &b, const std::vector<Spot> &way, float width, float thick = 0.10f)
{
	std::vector<Ring> rings;
	for (size_t i = 0; i < way.size(); ++i)
	{
		const V3 along = way[std::min(i + 1u, way.size() - 1u)].at - way[i ? i - 1u : 0u].at, side = unit(cross(along, way[i].out)) * (width * 0.5f), in = way[i].at - way[i].out * 0.06f, out = way[i].at + way[i].out * thick;
		rings.push_back({ in - side, in + side, out + side, out - side });
	}
	b.block(rings);
}
// Cloth on the front of the shirt: at each height from y0 to y1.
struct Cut { float z, y0, y1; };
void lying(Builder &b, const Frame &f, const std::vector<Cut> &cuts, float out = 0.07f, bool behind = false, float stout = 0.96f)
{
	std::vector<Ring> rings;
	for (const Cut &c : cuts)
	{
		Ring r;
		const Spot from = onShirt(b, f, c.z, c.y0, behind, stout), mid = onShirt(b, f, c.z, (c.y0 + c.y1) * 0.5f, behind, stout), to = onShirt(b, f, c.z, c.y1, behind, stout);
		const V3 way = { behind ? -1.0f : 1.0f, 0.0f, 0.0f };
		rings.push_back({ from.at - way * 0.15f, from.at + way * out, mid.at + way * out, to.at + way * out, to.at - way * 0.15f });
	}
	b.block(rings);
}
// Straps from the front over the shoulder to the back; crossed: they change sides there.
void braces(Builder &b, const Frame &f, float y, float width, float front, float back, bool crossed)
{
	const float N = f.neck.z;
	for (float s : { -1.0f, 1.0f })
	{
		const float e = crossed ? -s : s;
		strap(b, { onShirt(b, f, front, y * s), onShirt(b, f, N - 1.1f, y * s), onShirt(b, f, N - 0.42f, y * s), onShoulder(b, f, y * s), onShirt(b, f, N - 0.42f, y * s, true), onShirt(b, f, N - 1.4f, y * (s + e) * 0.5f + 0.02f * s, true), onShirt(b, f, back, y * e, true) }, width);
	}
}
// A strap from one shoulder across to the other hip; left: from the left shoulder.
void across(Builder &b, const Frame &f, Tint tint, float width, bool left)
{
	const float N = f.neck.z, P = f.pelvis, s = left ? 1.0f : -1.0f;
	onTrunk(b, f, left ? "STRAPL" : "STRAPR");
	b.tint = tint;
	strap(b, { onShirt(b, f, P + 0.75f, -0.98f * s), onShirt(b, f, P + 1.5f, -0.58f * s), onShirt(b, f, P + 2.3f, -0.12f * s), onShirt(b, f, N - 1.0f, 0.36f * s), onShirt(b, f, N - 0.42f, 0.66f * s), onShoulder(b, f, 0.80f * s), onShirt(b, f, N - 0.42f, 0.66f * s, true), onShirt(b, f, N - 1.0f, 0.36f * s, true), onShirt(b, f, P + 2.3f, -0.12f * s, true), onShirt(b, f, P + 1.5f, -0.58f * s, true), onShirt(b, f, P + 0.75f, -0.98f * s, true) }, width, 0.13f);
}
void buttons(Builder &b, const Frame &f, Tint tint, float z0, float z1, int n, float y = 0.0f, float out = 0.08f)
{
	b.tint = tint;
	for (int i = 0; i < n; ++i)
	{
		const Spot s = onShirt(b, f, z0 + (z1 - z0) * static_cast<float>(i) / static_cast<float>(n - 1), y);
		b.plaque(s.at + s.out * (out - 0.02f), kOnFront, unit(cross(s.out, kLeft)), 0.13f, 0.13f, 0.06f);
	}
}
// Open at the throat: skin or a shirt in a V.
void throat(Builder &b, const Frame &f, Tint tint, float deep, float wide = 0.40f)
{
	const float N = f.neck.z;
	onTrunk(b, f, "THROAT");
	b.tint = tint;
	lying(b, f, { { N - deep, -0.03f, 0.03f }, { N - 0.55f, -wide * 0.62f, wide * 0.62f }, { N - 0.10f, -wide, wide } }, 0.05f);
}
// A collar turned down over the shirt, its points in front.
void collar(Builder &b, const Frame &f, Tint tint, float points = 0.75f)
{
	const float N = f.neck.z;
	onTrunk(b, f, "COLLAR");
	standing(b, f, tint, -0.02f, 0.26f, 0.09f);
	for (float s : { -1.0f, 1.0f })
	{
		const Spot low = onShirt(b, f, N - points, 0.50f * s), high = onShirt(b, f, N - 0.20f, 0.12f * s), out = onShirt(b, f, N - 0.16f, 0.66f * s);
		b.block({ { high.at - high.out * 0.05f, low.at - low.out * 0.05f, out.at - out.out * 0.05f }, { high.at + high.out * 0.07f, low.at + low.out * 0.08f, out.at + out.out * 0.07f } });
	}
}
// What hangs over the trousers, down to z; below the seat each half goes with its leg.
void tails(Builder &b, const Frame &f, Tint tint, float z, float flare = 0.0f, float = 1.0f) { hangsFrom(b, f, tint, f.pelvis + 0.92f, z, flare); }

// A ring round the head, h above its joint: how deep, how wide, moved forward, higher in front by tilt.
Ring round(const Frame &f, float h, float deep, float wide, float shift = 0.0f, float tilt = 0.0f, int n = 12)
{
	const float x = f.head.x + 0.08f + shift;
	Ring r = hoop({ x, f.neck.y, f.head.z + h }, kUp, kFore, deep, wide, n, 2.2f);
	for (V3 &p : r)
		p.z += (p.x - x) * tilt;
	return r;
}
// Long hair or a cloth over the head, open round the face: how low it comes over the brow, at the
// sides and behind; out: how thick it lies; low: how much wider it is at the bottom.
struct Fall { float brow = 1.22f, side = -0.1f, back = -0.5f, out = 0.0f, low = 1.0f, peak = 0.0f; };
void veil(Builder &b, const Frame &f, Tint tint, const Fall &v)
{
	const Fitted fitted(b, f);
	part(b, "HEAD", bone(f, "HEAD"));
	if (v.back < -1.0f || v.side < -1.0f) // the lower end lies on the shoulders
	{
		part(b, "VEIL", bone(f, "HEAD"));
		b.bends(bone(f, "SPINE1"), { 0.0f, 0.0f, f.neck.z + 0.30f }, { 0.0f, 0.0f, -1.0f });
	}
	b.tint = tint;
	const int n = 14;
	const float x0 = f.head.x + 0.04f, z0 = f.head.z;
	auto ring = [&](float up, float size) { // up: 0 at the rim, 1 where the crown begins
		Ring r;
		for (int i = 0; i < n; ++i)
		{
			const float t = 6.2831853f * (static_cast<float>(i) + 0.5f) / static_cast<float>(n), c = std::cos(t), s = std::sin(t);
			const float rim = c > 0.45f ? v.brow : c > -0.2f ? v.side : v.side + (v.back - v.side) * ramped(-c, 0.2f, 0.75f);
			const float h = rim + (1.34f - rim) * up, spread = 1.0f + (v.low - 1.0f) * std::clamp((0.4f - h) / 1.6f, 0.0f, 1.0f);
			const float a = (0.86f + v.out) * spread * size, w = (0.75f + v.out) * spread * size;
			r.push_back({ x0 - 0.06f + std::copysign(std::pow(std::fabs(c), 0.90f), c) * a + (c > 0.45f ? v.peak * (1.0f - up) : 0.0f) - (h < 0.0f && c < 0.0f ? h * (v.back < -1.0f ? -0.13f : 0.10f) : 0.0f), f.neck.y + std::copysign(std::pow(std::fabs(s), 0.90f), s) * w, z0 + h });
		}
		return r;
	};
	b.skin({ ring(0.0f, 0.86f), ring(0.0f, 1.0f), ring(0.35f, 1.02f), ring(0.70f, 1.02f), ring(1.0f, 1.0f), round(f, 1.68f, 0.68f + v.out, 0.58f + v.out, -0.10f, 0.0f, n), round(f, 1.88f + v.out * 0.5f, 0.32f, 0.28f, -0.10f, 0.0f, n) }, false, true, 1.1f);
}
// Wound round the neck and shoulders; low: how far down it comes.
void shawl(Builder &b, const Frame &f, Tint tint, float low, float wide = 0.0f, float high = 0.40f)
{
	part(b, "SHAWL", bone(f, "SPINE1"));
	scarf(b, f, tint, low + 0.15f, high + 0.04f, 0.05f + wide);
}
void beard(Builder &b, const Frame &f, Tint tint, float longer = 0.0f) { whiskers(b, f, tint, longer * 0.6f); }
void lips(Builder &b, const Frame &f, Tint tint)
{
	b.tint = tint;
	b.plaque({ f.head.x + 0.92f, f.neck.y, f.head.z + 0.14f }, kOnFront, kUp, { { -0.17f, 0.0f }, { 0.0f, -0.07f }, { 0.17f, 0.0f }, { 0.06f, 0.07f }, { -0.06f, 0.07f } }, 0.05f);
}
// A wide hat of plaited straw, coming to a point.
void strawHat(Builder &b, const Frame &f, float r = 1.82f, float tilt = 0.03f)
{
	const Fitted fitted(b, f);
	part(b, "HAT", bone(f, "HEAD"));
	const int bands = 4;
	auto at = [&](float k, float drop) { return round(f, 1.10f + 1.36f * (1.0f - k) - drop, r * k + 0.03f, r * k + 0.03f, -0.02f, tilt, 12); };
	for (int i = 0; i < bands; ++i)
	{
		const float outer = 1.0f - static_cast<float>(i) / static_cast<float>(bands), inner = outer - 1.0f / static_cast<float>(bands);
		b.tint = (i & 1) ? kStraw : kDarkStraw;
		b.tint.r *= 1.0f + 0.10f * static_cast<float>(i);
		b.tint.g *= 1.0f + 0.11f * static_cast<float>(i);
		b.tint.b *= 1.0f + 0.16f * static_cast<float>(i);
		b.skin({ at(outer, 0.05f), at(outer, 0.0f), at(inner, 0.0f) }, false, i + 1 == bands, 0.6f);
	}
	b.tint = kDarkStraw; // from below
	b.skin({ at(0.02f, 0.10f), at(1.0f, 0.05f) }, true, false, 0.6f);
	b.tint = kTimber; // the cord under the chin
	for (float s : { -1.0f, 1.0f })
		b.rod({ f.head.x + 0.10f, f.neck.y + s * 0.80f, f.head.z + 1.30f }, { f.head.x + 0.42f, f.neck.y + s * 0.20f, f.head.z - 0.36f }, 0.035f, 4);
}

// A strip of cloth hanging in folds round the body between two angles (0: in front, 90: on the
// left), in three lengths that go with three joints.
struct Row { float z, x, out, side; };
void hanging(Builder &b, const Frame &f, const char *top, const char *low, const std::string &first, const std::string &second, const std::string &third, float from, float to, const Row (&rows)[5], Tint tint, float lift = 0.0f)
{
	const int n = 5, sheet = 12 + static_cast<int>(from * 0.1f); // none throws its shade on the next
	std::vector<Ring> rings;
	for (int k = 0; k < 5; ++k)
	{
		Ring r;
		for (int side = 0; side < 2; ++side)
			for (int i = 0; i <= n; ++i)
			{
				const int at = side ? n - i : i;
				const float a = (from + (to - from) * static_cast<float>(at) / static_cast<float>(n)) * 0.0174533f, in = side ? 0.12f : 0.0f, fold = ((at & 1) ? 0.045f : -0.045f) * static_cast<float>(k);
				r.push_back({ rows[k].x + (rows[k].out + lift + fold - in) * std::cos(a), f.neck.y + (rows[k].side + lift + fold - in) * std::sin(a), rows[k].z });
			}
		rings.push_back(r);
	}
	const V3 down = { 0.0f, 0.0f, -1.0f };
	part(b, top, first);
	b.variant = sheet;
	b.bends(second, { 0.0f, 0.0f, (rows[1].z + rows[2].z) * 0.5f }, down);
	b.tint = tint;
	b.skin({ rings[0], rings[1], rings[2] }, false, false, 0.8f);
	part(b, low, second);
	b.variant = sheet;
	b.bends(third, { 0.0f, 0.0f, (rows[2].z + rows[3].z) * 0.5f }, down);
	b.tint = tint;
	b.skin({ rings[2], rings[3], rings[4] }, false, true, 0.8f);
}

// The carbine of the partisans, or short: a machine pistol. Along x from the grip, its sights up.
void carbine(Builder &b, float muzzle, bool small)
{
	b.tint = small ? kIron : kTimber;
	if (small)
	{
		b.slab({ { -1.7f, -0.42f }, { -1.5f, -0.46f }, { -1.42f, 0.02f }, { -0.3f, 0.02f }, { -0.3f, 0.18f }, { -1.7f, 0.18f } }, -0.09f, 0.09f);
		b.slab({ { 1.05f, -1.15f }, { 1.40f, -1.15f }, { 1.40f, -0.1f }, { 1.05f, -0.1f } }, -0.12f, 0.12f);
	}
	else
		b.slab({ { -2.3f, -0.72f }, { -2.0f, -0.78f }, { -0.4f, -0.34f }, { muzzle * 0.68f, -0.22f }, { muzzle * 0.68f, 0.08f }, { -0.3f, 0.12f }, { -2.3f, -0.02f } }, -0.19f, 0.19f, 0.06f);
	b.tint = kTimber;
	b.slab({ { -0.40f, -0.88f }, { -0.04f, -0.86f }, { 0.20f, -0.12f }, { -0.22f, -0.12f } }, -0.14f, 0.14f);
	b.tint = kIron;
	b.box(-0.4f, small ? 1.9f : 1.7f, -0.19f, 0.19f, -0.12f, 0.32f);
	b.turned({ 1.6f, 0.0f, 0.12f }, { muzzle, 0.0f, 0.12f }, { { 0.0f, small ? 0.17f : 0.13f }, { small ? 0.70f : 0.88f, small ? 0.17f : 0.11f }, { small ? 0.71f : 0.89f, small ? 0.10f : 0.16f }, { 1.0f, small ? 0.10f : 0.15f } }, 5);
	b.box(muzzle - 0.55f, muzzle - 0.42f, -0.05f, 0.05f, 0.18f, 0.50f);
	if (!small)
	{
		b.slab({ { 0.75f, -0.92f }, { 1.20f, -1.00f }, { 1.30f, -0.1f }, { 0.75f, -0.1f } }, -0.12f, 0.12f);
		b.box(0.15f, 0.40f, -0.06f, 0.06f, 0.28f, 0.52f);
	}
}

// Most of them have one skeleton, but for the neck and the head.
Frame grown(const char *who, float neck = -0.58f, float head = -0.56f) { return { who, 7.93f, { neck, 0.0f, 11.99f }, { head, 0.0f, 12.62f }, { neck + 0.02f, 1.66f, 11.74f }, { -0.35f, 4.12f, 11.52f }, { 0.13f, 6.16f, 11.36f }, { -0.35f, 0.71f, 7.93f }, { -0.15f, 0.74f, 4.22f }, { -0.26f, 0.75f, 0.75f } }; }

// A town in America: a young woman in blue, a headscarf tied over her hair.
void blueWoman(Builder &b)
{
	const Frame f = grown("CIAFEM01", -0.58f, -0.36f);
	const Tint blue = faded(woven(0.105f, 0.27f, 0.42f), 0.085f, 0.22f, 0.36f), navy = woven(0.050f, 0.070f, 0.23f), red = { 0.52f, 0.06f, 0.06f, 0.4f };
	Clothes c = { blue, navy, red, kPaleSkin };
	c.sleeve = 0.56f;
	c.hem = 3.35f;
	c.flare = 0.13f;
	c.skirted = true;
	figure(b, f, c, kWoman);
	throat(b, f, kPaleSkin, 1.15f, 0.46f);
	tails(b, f, navy, f.pelvis - 1.0f, 0.02f);
	belt(b, f, red, 0.92f);
	b.tint = kWhite;
	b.plaque({ f.hip.x + 0.90f, 0.0f, f.pelvis + 0.56f }, kOnFront, kUp, 0.44f, 0.40f, 0.12f, 0.03f);
	static const char *const thigh[2] = { "THIGHL", "THIGHR" };
	both(b, f, thigh, "L THIGH", "R THIGH"); // a pale seam down the front
	b.tint = woven(0.36f, 0.46f, 0.62f);
	strap(b, { { { 0.40f, 1.00f, 6.6f }, kFore }, { { 0.46f, 0.94f, 5.4f }, kFore }, { { 0.44f, 0.86f, 4.2f }, kFore } }, 0.13f, 0.05f);
	head(b, f, kPaleSkin);
	lips(b, f, red);
	veil(b, f, kBrownHair, { 1.14f, 0.05f, -0.55f, 0.02f, 0.95f });
	b.tint = navy; // the headscarf, its band and the knot behind
	b.skin({ round(f, 1.06f, 0.80f, 0.72f, -0.06f, 0.22f), round(f, 1.06f, 0.98f, 0.87f, -0.06f, 0.22f), round(f, 1.46f, 0.92f, 0.81f, -0.08f, 0.14f), round(f, 1.86f, 0.62f, 0.54f, -0.10f), round(f, 1.99f, 0.24f, 0.20f, -0.10f) }, true, true, 1.0f);
	b.tint = red;
	b.skin({ round(f, 1.12f, 0.84f, 0.75f, -0.06f, 0.22f), round(f, 1.13f, 1.01f, 0.90f, -0.06f, 0.22f), round(f, 1.36f, 0.99f, 0.88f, -0.07f, 0.20f), round(f, 1.37f, 0.82f, 0.72f, -0.07f, 0.20f) }, false, false, 1.0f);
	b.tint = navy;
	b.block({ { { f.head.x - 0.85f, -0.16f, f.head.z + 0.90f }, { f.head.x - 0.85f, 0.16f, f.head.z + 0.90f }, { f.head.x - 1.02f, 0.10f, f.head.z + 0.95f }, { f.head.x - 1.02f, -0.10f, f.head.z + 0.95f } }, { { f.head.x - 0.98f, -0.34f, f.head.z + 0.05f }, { f.head.x - 0.98f, 0.34f, f.head.z + 0.05f }, { f.head.x - 1.10f, 0.30f, f.head.z + 0.05f }, { f.head.x - 1.10f, -0.30f, f.head.z + 0.05f } } });
}
// A young man in a white shirt and jeans, his fair hair over his ears.
void fairMan(Builder &b)
{
	const Frame f = grown("CIAMAN01");
	const Tint tee = woven(0.54f, 0.53f, 0.52f), jeans = faded(woven(0.040f, 0.110f, 0.155f), 0.065f, 0.16f, 0.21f, 0.16f);
	Clothes c = { tee, jeans, kTan, kPaleSkin };
	c.sleeve = 0.55f;
	c.flare = 0.05f;
	figure(b, f, c);
	tails(b, f, tee, f.pelvis - 0.50f, 0.10f, 1.0f);
	onTrunk(b, f, "COLLAR"); // the round neck
	b.tint = woven(0.45f, 0.44f, 0.43f);
	b.skin({ hoop({ f.neck.x, 0.0f, 11.88f }, kUp, kFore, 0.80f, 0.98f, 10), hoop({ f.neck.x, 0.0f, 12.06f }, kUp, kFore, 0.72f, 0.80f, 10), hoop({ f.neck.x, 0.0f, 12.08f }, kUp, kFore, 0.52f, 0.54f, 10) }, false, false, 1.0f);
	part(b, "HIPS", bone(f, "PELVIS", ""));
	b.tint = woven(0.075f, 0.18f, 0.245f); // the pockets behind
	for (float s : { -1.0f, 1.0f })
		b.plaque({ f.hip.x - 0.98f, 0.62f * s, f.pelvis - 0.62f }, kOnBack, kUp, { { -0.32f, -0.22f }, { 0.0f, -0.36f }, { 0.32f, -0.22f }, { 0.32f, 0.34f }, { -0.32f, 0.34f } }, 0.10f, 0.03f);
	head(b, f, kPaleSkin);
	veil(b, f, kFairHair, { 1.16f, 0.22f, -0.42f, 0.04f, 1.0f, 0.08f });
}
// The farmer: a cream shirt with its sleeves turned up, blue overalls, a hoe.
void overallsFarmer(Builder &b)
{
	const Frame f = { "CIEFMR1", 7.93f, { -0.81f, 0.0f, 11.97f }, { -0.82f, 0.0f, 12.62f }, { -0.78f, 1.66f, 11.72f }, { -0.56f, 4.12f, 11.50f }, { -0.09f, 6.16f, 11.34f }, { -0.35f, 0.71f, 7.93f }, { -0.15f, 0.74f, 4.22f }, { -0.25f, 0.75f, 0.81f } };
	const Tint shirt = woven(0.60f, 0.55f, 0.41f), denim = faded(woven(0.075f, 0.22f, 0.325f), 0.10f, 0.275f, 0.39f, 0.16f), seam = woven(0.05f, 0.155f, 0.235f);
	Clothes c = { shirt, denim, kTan, kPaleSkin };
	c.sleeve = 1.32f;
	c.feet = Shoes;
	c.flare = 0.07f;
	c.stout = 1.02f;
	figure(b, f, c, kSturdy);
	collar(b, f, shirt);
	onTrunk(b, f, "BIB");
	b.tint = denim;
	lying(b, f, { { 8.25f, -1.12f, 1.12f }, { 9.1f, -1.02f, 1.02f }, { 10.55f, -0.82f, 0.82f }, { 10.68f, -0.80f, 0.80f } }, 0.16f, false, 1.02f);
	lying(b, f, { { 8.25f, -1.10f, 1.10f }, { 9.2f, -0.72f, 0.72f }, { 9.9f, -0.30f, 0.30f } }, 0.14f, true, 1.02f);
	braces(b, f, 0.66f, 0.30f, 10.4f, 9.4f, true);
	b.tint = seam; // the pocket on the bib
	lying(b, f, { { 9.45f, -0.48f, 0.48f }, { 10.2f, -0.50f, 0.50f } }, 0.22f, false, 1.02f);
	buttons(b, f, kBrassy, 10.5f, 10.5f, 2, 0.66f, 0.30f);
	buttons(b, f, kBrassy, 10.5f, 10.5f, 2, -0.66f, 0.30f);
	belt(b, f, seam, 1.02f);
	static const char *const thigh[2] = { "THIGHL", "THIGHR" };
	both(b, f, thigh, "L THIGH", "R THIGH");
	b.tint = seam;
	b.box(-0.75f, 0.05f, 1.36f, 1.56f, 5.9f, 7.0f, 0.05f);
	head(b, f, kPaleSkin);
	hair(b, f, kBrownHair, 0.42f);
	b.fit = nullptr;
	part(b, "GUN", "BONE-GUN"); // the hoe
	b.tint = kTimber;
	b.turned({ 0.24f, 9.09f, 4.7f }, { 0.08f, 9.03f, 14.5f }, { { 0.0f, 0.15f }, { 0.4f, 0.17f }, { 1.0f, 0.15f } }, 8);
	b.tint = kIron;
	b.turned({ 0.10f, 9.03f, 13.7f }, { 0.08f, 9.03f, 14.75f }, { { 0.0f, 0.20f }, { 1.0f, 0.26f } }, 8);
	b.rod({ 0.1f, 9.03f, 14.45f }, { 1.05f, 9.03f, 14.45f }, 0.11f, 6);
	b.tint = kSteel;
	b.block({ { { 0.95f, 8.45f, 14.62f }, { 1.08f, 8.45f, 14.62f }, { 1.08f, 9.61f, 14.62f }, { 0.95f, 9.61f, 14.62f } }, { { 1.10f, 8.22f, 13.35f }, { 1.16f, 8.22f, 13.35f }, { 1.16f, 9.84f, 13.35f }, { 1.10f, 9.84f, 13.35f } } });
}
// A man who sleeps outside: a long coat patched at the elbow, a woollen scarf, a full beard.
void homeless(Builder &b)
{
	const Frame f = grown("CIHMLS1", -0.58f, -0.61f);
	const Tint coat = faded(woven(0.37f, 0.32f, 0.225f), 0.30f, 0.255f, 0.175f, 0.13f), shirt = woven(0.27f, 0.185f, 0.30f), green = faded(woven(0.08f, 0.205f, 0.105f), 0.06f, 0.15f, 0.08f, 0.12f);
	Clothes c = { coat, green, leather(0.20f, 0.115f, 0.065f), kPaleSkin };
	c.flare = 0.06f;
	c.hands = woven(0.17f, 0.165f, 0.17f);
	c.stout = 1.04f;
	c.skirted = true;
	figure(b, f, c);
	tails(b, f, coat, 5.1f, 0.12f, 1.03f);
	onTrunk(b, f, "OPEN");
	b.tint = shirt;
	lying(b, f, { { 7.6f, -0.24f, 0.24f }, { 9.4f, -0.26f, 0.26f }, { 11.3f, -0.42f, 0.42f }, { 11.75f, -0.40f, 0.40f } }, 0.10f, false, 1.04f);
	b.tint = woven(0.27f, 0.23f, 0.16f); // the lapels, a pocket, a patch
	for (float s : { -1.0f, 1.0f })
		strap(b, { onShirt(b, f, 9.0f, 0.36f * s, false, 1.04f), onShirt(b, f, 10.4f, 0.50f * s, false, 1.04f), onShirt(b, f, 11.5f, 0.74f * s, false, 1.04f) }, 0.44f, 0.14f);
	b.tint = kDarkLeather;
	buttons(b, f, kDarkLeather, 8.4f, 9.2f, 2, 0.44f, 0.12f);
	static const char *const thigh[2] = { "THIGHL", "THIGHR" };
	both(b, f, thigh, "L THIGH", "R THIGH"); // a patch near the hem
	b.stamps.pop_back();
	b.tint = woven(0.22f, 0.25f, 0.26f);
	strap(b, { { { 0.78f, 0.92f, 6.6f }, unit(V3{ 1.0f, 0.25f, 0.0f }) }, { { 0.86f, 0.95f, 5.7f }, unit(V3{ 1.0f, 0.25f, 0.0f }) } }, 0.75f, 0.10f);
	part(b, "SKIRT", bone(f, "PELVIS", ""));
	b.tint = kRope; // a cord for a belt
	trunk(b, f, { { 8.55f, 0.90f, 1.20f }, { 8.58f, 1.02f, 1.34f }, { 8.74f, 1.02f, 1.33f }, { 8.77f, 0.90f, 1.18f } }, 1.03f);
	b.rod({ 0.72f, 0.12f, 8.6f }, { 0.86f, 0.28f, 7.5f }, 0.07f, 5);
	static const char *const fore[2] = { "FOREL", "FORER" };
	both(b, f, fore, "L FOREARM", "R FOREARM", "L UPPERARM", "R UPPERARM");
	b.tint = woven(0.22f, 0.17f, 0.12f);
	limb(b, f.elbow, f.hand, kUp, { { -0.06f, 0.45f, 0.45f }, { -0.03f, 0.62f, 0.62f }, { 0.20f, 0.60f, 0.59f }, { 0.23f, 0.46f, 0.46f }  }, 8, false, false);
	shawl(b, f, woven(0.25f, 0.105f, 0.085f), 0.55f, -0.10f, 0.44f);
	head(b, f, kPaleSkin);
	veil(b, f, faded(kBrownHair, 0.26f, 0.19f, 0.13f), { 0.95f, -0.15f, -0.75f, 0.06f, 1.15f });
	beard(b, f, faded(kBrownHair, 0.28f, 0.21f, 0.15f), 0.45f);
	b.tint = woven(0.165f, 0.18f, 0.20f); // a knitted cap
	b.skin({ round(f, 0.98f, 0.86f, 0.78f, -0.06f, 0.18f), round(f, 0.99f, 1.02f, 0.92f, -0.06f, 0.18f), round(f, 1.32f, 1.02f, 0.91f, -0.07f, 0.16f), round(f, 1.35f, 0.92f, 0.82f, -0.07f, 0.16f), round(f, 1.78f, 0.74f, 0.66f, -0.10f, 0.05f), round(f, 2.04f, 0.30f, 0.27f, -0.12f) }, true, true, 0.8f);
}

// A city in China: a woman in a red blouse and wide brown trousers, a bag on her shoulder.
void redBlouse(Builder &b)
{
	const Frame f = { "CINFCV1", 7.59f, { -0.36f, 0.0f, 11.45f }, { -0.30f, 0.0f, 11.96f }, { -0.50f, 1.32f, 11.30f }, { -0.25f, 3.33f, 11.30f }, { 0.17f, 5.10f, 11.30f }, { 0.02f, 0.68f, 7.59f }, { -0.22f, 0.80f, 3.82f }, { -0.43f, 0.89f, 0.73f } };
	const Tint red = faded(woven(0.55f, 0.085f, 0.080f), 0.46f, 0.065f, 0.065f), brown = faded(woven(0.225f, 0.140f, 0.065f), 0.185f, 0.112f, 0.052f, 0.18f), white = woven(0.62f, 0.52f, 0.50f);
	Clothes c = { red, brown, kDarkLeather, kPaleSkin };
	c.sleeve = 0.52f;
	c.flare = 0.26f;
	c.hem = 0.55f;
	figure(b, f, c, kWoman);
	part(b, "BELT", bone(f, "PELVIS", "")); // the hem of the blouse
	b.tint = red;
	trunk(b, f, { { 6.92f, 1.02f, 1.42f }, { 6.96f, 1.18f, 1.60f }, { 7.6f, 1.08f, 1.50f }, { 8.3f, 0.95f, 1.21f }, { 8.55f, 0.80f, 1.04f } }, 1.0f);
	throat(b, f, kPaleSkin, 0.95f, 0.36f);
	collar(b, f, white, 0.80f);
	onTrunk(b, f, "FRONT");
	b.tint = white;
	lying(b, f, { { 7.2f, -0.10f, 0.10f }, { 8.2f, -0.10f, 0.10f }, { 9.0f, -0.10f, 0.10f }, { 9.7f, -0.10f, 0.10f }, { 10.1f, -0.10f, 0.10f }, { 10.45f, -0.10f, 0.10f } }, 0.13f);
	buttons(b, f, kDarkLeather, 8.4f, 10.2f, 4, 0.0f, 0.16f);
	static const char *const upper[2] = { "ARML", "ARMR" };
	both(b, f, upper, "L UPPERARM", "R UPPERARM"); // white cuffs
	b.tint = white;
	limb(b, f.shoulder, f.elbow, kUp, { { 0.44f, 0.66f, 0.64f }, { 0.45f, 0.86f, 0.83f }, { 0.54f, 0.86f, 0.83f }, { 0.55f, 0.66f, 0.64f } }, 8, false, false);
	b.fit = nullptr;
	part(b, "PACKSTRAP", "BPURSE_01");
	b.bends("BPURSE_02", { 0.0f, 0.0f, 9.9f }, { 0.0f, 0.0f, -1.0f });
	b.tint = kDarkLeather;
	const V3 out = { 0.0f, -1.0f, 0.0f };
	strap(b, { { { 0.10f, -1.62f, 8.1f }, out }, { { 0.18f, -1.34f, 10.3f }, out }, { { 0.10f, -1.20f, 11.5f }, unit(V3{ 0.4f, -0.4f, 1.0f }) }, { { -0.44f, -1.14f, 11.92f }, kUp }, { { -0.98f, -1.20f, 11.5f }, unit(V3{ -0.4f, -0.4f, 1.0f }) }, { { -1.05f, -1.34f, 10.3f }, out }, { { -0.98f, -1.62f, 8.1f }, out } }, 0.16f, 0.07f);
	part(b, "PACKBAG", "BPURSE_02");
	b.tint = leather(0.21f, 0.075f, 0.050f);
	b.slab({ { -1.20f, 6.62f }, { 0.32f, 6.62f }, { 0.42f, 7.2f }, { 0.22f, 8.05f }, { -1.10f, 8.05f }, { -1.30f, 7.2f } }, -2.06f, -1.42f, 0.08f);
	b.tint = leather(0.155f, 0.052f, 0.036f);
	b.slab({ { -1.18f, 7.35f }, { -0.44f, 7.15f }, { 0.30f, 7.35f }, { 0.26f, 8.12f }, { -1.14f, 8.12f } }, -2.14f, -1.38f, 0.04f);
	b.tint = kBrassy;
	b.box(-0.54f, -0.34f, -2.20f, -2.10f, 7.18f, 7.42f, 0.03f);
	head(b, f, kPaleSkin);
	lips(b, f, { 0.46f, 0.13f, 0.11f, 0.5f });
	veil(b, f, kBlackHair, { 1.10f, -0.16f, -0.46f, 0.11f, 1.04f, -0.02f });
}
// A man in a pale green shirt, turned up at the elbows.
void greenShirt(Builder &b)
{
	const Frame f = { "CINMC01", 7.59f, { -0.44f, 0.0f, 11.45f }, { -0.47f, 0.0f, 11.97f }, { -0.18f, 1.56f, 11.27f }, { -0.07f, 3.64f, 11.29f }, { 0.43f, 5.69f, 11.31f }, { 0.01f, 0.68f, 7.59f }, { 0.01f, 0.80f, 3.82f }, { -0.61f, 0.89f, 0.77f } };
	const Tint shirt = faded(woven(0.335f, 0.505f, 0.44f), 0.29f, 0.45f, 0.39f), grey = faded(woven(0.185f, 0.225f, 0.29f), 0.23f, 0.27f, 0.34f, 0.18f);
	Clothes c = { shirt, grey, leather(0.045f, 0.033f, 0.028f), kPaleSkin };
	c.sleeve = 1.16f;
	c.flare = 0.10f;
	figure(b, f, c);
	onTrunk(b, f, "THROAT");
	throat(b, f, kPaleSkin, 0.80f, 0.40f);
	collar(b, f, woven(0.52f, 0.56f, 0.53f), 0.85f);
	onTrunk(b, f, "FRONT");
	b.tint = woven(0.28f, 0.43f, 0.37f);
	lying(b, f, { { 8.3f, -0.10f, 0.10f }, { 9.4f, -0.10f, 0.10f }, { 10.65f, -0.10f, 0.10f } }, 0.06f);
	lying(b, f, { { 9.55f, 0.42f, 1.02f }, { 10.25f, 0.42f, 1.04f } }, 0.10f);
	b.tint = kWhite; // a pen in the pocket
	const Spot pen = onShirt(b, f, 10.25f, 0.88f);
	b.rod(pen.at + pen.out * 0.08f - kUp * 0.3f, pen.at + pen.out * 0.08f + kUp * 0.18f, 0.045f, 5);
	buttons(b, f, kWhite, 8.5f, 10.4f, 5, 0.0f, 0.09f);
	belt(b, f, kDarkLeather, 0.97f);
	b.tint = kSteel;
	b.plaque({ f.hip.x + 0.93f, 0.0f, f.pelvis + 0.56f }, kOnFront, kUp, 0.46f, 0.44f, 0.12f, 0.03f);
	head(b, f, kPaleSkin);
	hair(b, f, kBlackHair, 0.34f);
Clay quiff; // combed up and back from the brow
	quiff.add(f.head + V3{ 0.62f, -0.26f, 1.36f }, f.head + V3{ 0.58f, 0.28f, 1.38f }, 0.19f, 0.21f, 0.2f);
	quiff.add(f.head + V3{ 0.40f, 0.0f, 1.45f }, f.head + V3{ -0.20f, 0.0f, 1.42f }, 0.28f, 0.30f, 0.3f, kLeft, 1.5f);
	quiff.rough = 0.03f;
	lay(b, quiff, quiff, cuts(f.head + V3{ 0.80f, 0.0f, 1.38f }, f.head + V3{ -0.45f, 0.0f, 1.42f }, { 0.02f, 0.1f, 0.25f, 0.45f, 0.65f, 0.85f, 0.98f }), kUp, 14, 0.0f, true, true);
}

// Africa: a man in a pale quilted jacket, a striped knitted cap, a red scarf whose end blows behind him.
void quiltedJacket(Builder &b)
{
	const Frame f = { "CISCIV02", 7.93f, { -0.36f, 0.0f, 12.0f }, { -0.35f, 0.0f, 12.65f }, { -0.35f, 1.69f, 11.86f }, { -0.27f, 4.15f, 11.79f }, { 0.12f, 6.11f, 11.60f }, { -0.35f, 0.71f, 7.93f }, { -0.18f, 0.81f, 4.22f }, { -0.26f, 0.90f, 0.75f } };
	const Tint jacket = faded(woven(0.50f, 0.49f, 0.48f), 0.44f, 0.43f, 0.43f, 0.14f), green = woven(0.045f, 0.225f, 0.125f), olive = woven(0.165f, 0.205f, 0.13f), red = faded(woven(0.50f, 0.055f, 0.050f), 0.40f, 0.04f, 0.04f), grey = woven(0.40f, 0.40f, 0.39f), brick = woven(0.32f, 0.075f, 0.055f);
	Clothes c = { olive, grey, leather(0.60f, 0.175f, 0.045f), kDeepSkin };
	c.feet = Boots;
	c.boot = 1.75f;
	c.stout = 1.04f;
	c.jacket = true;
	c.skirted = true;
	figure(b, f, c);
	static const char *const thigh[2] = { "THIGHL", "THIGHR" }, *const shin[2] = { "SHINL", "SHINR" }, *const upper[2] = { "ARML", "ARMR" };
	both(b, f, thigh, "L THIGH", "R THIGH"); // breeches to below the knee
	b.tint = green;
	limb(b, f.hip + V3{ 0.0f, 0.10f, 0.0f }, f.knee, kFore, { { -0.06f, 0.70f, 0.56f }, { 0.08f, 0.86f, 0.68f }, { 0.60f, 0.86f, 0.74f }, { 1.02f, 0.72f, 0.66f }, { 1.08f, 0.50f, 0.46f }  }, 8, false, false);
	both(b, f, shin, "L CALF", "R CALF", "L THIGH", "R THIGH");
	limb(b, f.knee, f.foot, kFore, { { -0.08f, 0.58f, 0.54f }, { 0.04f, 0.74f, 0.67f }, { 0.28f, 0.70f, 0.64f, -0.03f }, { 0.30f, 0.46f, 0.42f, -0.03f }  }, 8, false, false);
	onTrunk(b, f, "JACKET");
	b.tint = jacket;
	trunk(b, f, { { 6.98f, 1.04f, 1.42f }, { 7.02f, 1.24f, 1.66f }, { 8.0f, 1.20f, 1.58f }, { 8.95f, 1.08f, 1.38f }, { 10.05f, 1.16f, 1.46f }, { 10.85f, 1.22f, 1.62f }, { 11.45f, 1.10f, 1.62f }, { 11.88f, 0.84f, 1.20f }, { 12.05f, 0.60f, 0.72f } }, 1.0f, true, true);
	b.tint = brick; // the hem in two stripes, the seams between the quilts, the zip
	trunk(b, f, { { 6.94f, 1.1f, 1.5f }, { 6.95f, 1.30f, 1.72f }, { 7.22f, 1.29f, 1.71f }, { 7.23f, 1.1f, 1.5f } }, 1.0f, false, false);
	trunk(b, f, { { 7.44f, 1.1f, 1.45f }, { 7.45f, 1.28f, 1.68f }, { 7.62f, 1.27f, 1.67f }, { 7.63f, 1.1f, 1.45f } }, 1.0f, false, false);
	b.tint = woven(0.36f, 0.35f, 0.35f);
	for (float z : { 8.45f, 9.35f, 10.25f })
		trunk(b, f, { { z, 0.95f, 1.24f }, { z + 0.05f, 1.17f + (z - 8.45f) * 0.03f, 1.46f + (z - 8.45f) * 0.05f }, { z + 0.10f, 0.95f, 1.24f } }, 1.0f, false, false);
	b.tint = kIron;
	b.block({ { { 0.55f, -0.07f, 7.0f }, { 0.86f, -0.07f, 7.0f }, { 0.86f, 0.07f, 7.0f }, { 0.55f, 0.07f, 7.0f } }, { { 0.55f, -0.07f, 9.0f }, { 0.79f, -0.07f, 9.0f }, { 0.79f, 0.07f, 9.0f }, { 0.55f, 0.07f, 9.0f } }, { { 0.55f, -0.07f, 10.9f }, { 0.91f, -0.07f, 10.9f }, { 0.91f, 0.07f, 10.9f }, { 0.55f, 0.07f, 10.9f } } });
	both(b, f, upper, "L UPPERARM", "R UPPERARM"); // its sleeves end above the elbow
	b.tint = jacket;
	limb(b, f.shoulder, f.elbow, kUp, { { -0.32f, 0.32f, 0.34f }, { -0.19f, 0.62f, 0.64f }, { 0.0f, 0.94f, 0.92f }, { 0.36f, 0.92f, 0.90f }, { 0.74f, 0.86f, 0.84f }, { 0.75f, 0.60f, 0.58f } });
	b.tint = brick;
	limb(b, f.shoulder, f.elbow, kUp, { { 0.66f, 0.70f, 0.68f }, { 0.665f, 0.91f, 0.89f }, { 0.76f, 0.90f, 0.88f }, { 0.765f, 0.62f, 0.60f }  }, 8, false, false);
	shawl(b, f, red, 0.72f, 0.06f, 0.55f);
	ribbon(b, { { onShirt(b, f, 11.3f, 0.20f).at + kFore * 0.12f, 0.75f }, { onShirt(b, f, 10.8f, 0.26f).at + kFore * 0.14f, 0.78f }, { onShirt(b, f, 10.3f, 0.30f).at + kFore * 0.13f, 0.76f }, { onShirt(b, f, 9.9f, 0.32f).at + kFore * 0.13f, 0.70f } }, kFore, 0.08f, 0.04f);
	const V3 s0 = { -1.15f, 1.00f, 11.75f }, s1 = { -2.28f, 1.29f, 12.45f }, s2 = { -4.34f, 1.38f, 12.70f }, s3 = { -5.3f, 1.40f, 12.62f };
	part(b, "SCARFA", bone(f, "SPINE1"));
	b.bends("BONE_SCARF2", (s0 + s1) * 0.5f, unit(s1 - s0));
	b.tint = red;
	ribbon(b, { { s0, 0.72f }, { (s0 + s1) * 0.5f, 0.78f }, { s1, 0.84f } }, kUp, 0.08f, 0.07f);
	part(b, "SCARFB", "BONE_SCARF2");
	b.bends("BONE_SCARF1", (s1 + s2) * 0.5f, unit(s2 - s1));
	b.tint = red;
	ribbon(b, { { s1, 0.84f }, { s1 + (s2 - s1) * 0.33f, 0.90f }, { s1 + (s2 - s1) * 0.66f, 0.94f }, { s2, 0.96f }, { s3, 0.90f } }, kUp, 0.08f, 0.07f);
	b.tint = grey;
	ribbon(b, { { s3, 0.90f }, { s3 + V3{ -0.35f, 0.0f, -0.05f }, 0.94f } }, kUp, 0.09f, 0.07f);
	head(b, f, kDeepSkin);
	hair(b, f, kBlackHair, 0.40f);
	const struct { float z, r; Tint tint; } bands[4] = { { 0.82f, 1.02f, brick }, { 1.04f, 1.03f, { 0.60f, 0.42f, 0.09f, 0.92f, 0.0f, Cloth, 0.52f, 0.36f, 0.08f, 0.1f } }, { 1.26f, 1.02f, green }, { 1.54f, 0.98f, woven(0.36f, 0.50f, 0.36f) } };
	for (int i = 0; i < 4; ++i) // the cap
	{
		const float z0 = bands[i].z, z1 = i < 3 ? bands[i + 1].z : 1.92f, r = bands[i].r, t = 0.30f - 0.08f * static_cast<float>(i), q = i < 3 ? 1.0f : 0.82f;
		b.tint = bands[i].tint;
		b.skin({ round(f, z0, r - 0.16f, r - 0.26f, -0.05f, t), round(f, z0 + 0.01f, r, r - 0.10f, -0.05f, t), round(f, z1, r * q, (r - 0.10f) * q, -0.05f, std::max(t - 0.08f, 0.0f)), round(f, z1 + 0.05f, r * q - 0.2f, r * q - 0.30f, -0.05f, 0.0f) }, false, i == 3, 0.7f);
	}
}
// A man in a long green shirt over white trousers, a flat round cap.
void greenTunic(Builder &b)
{
	const Frame f = { "CISTV01", 7.50f, { -0.60f, 0.0f, 11.72f }, { -0.40f, 0.0f, 12.36f }, { -0.58f, 1.57f, 11.48f }, { -0.37f, 3.73f, 11.57f }, { -0.02f, 5.57f, 11.63f }, { -0.35f, 0.67f, 7.50f }, { -0.18f, 0.76f, 3.98f }, { -0.26f, 0.83f, 0.70f } };
	const Tint green = faded(woven(0.085f, 0.225f, 0.115f), 0.065f, 0.18f, 0.09f), white = faded(woven(0.56f, 0.55f, 0.55f), 0.50f, 0.49f, 0.49f), thread = woven(0.50f, 0.46f, 0.26f);
	Clothes c = { green, white, leather(0.27f, 0.155f, 0.075f), kBrownSkin };
	c.sleeve = 0.72f;
	c.flare = 0.12f;
	c.hem = 0.80f;
	c.feet = Sandals;
	c.skirted = true;
	figure(b, f, c, kLean);
	tails(b, f, green, 5.75f, 0.08f, 0.96f);
	throat(b, f, kBrownSkin, 0.70f, 0.24f);
	onTrunk(b, f, "FRONT"); // embroidery round the neck and down the front
	b.tint = thread;
	for (float s : { -1.0f, 1.0f })
		strap(b, { onShirt(b, f, 10.1f, 0.14f * s), onShirt(b, f, 11.1f, 0.26f * s), onShirt(b, f, 11.55f, 0.52f * s) }, 0.13f, 0.09f);
	strap(b, { onShirt(b, f, 9.3f, 0.0f), onShirt(b, f, 10.15f, 0.0f) }, 0.34f, 0.08f);
	static const char *const upper[2] = { "ARML", "ARMR" };
	both(b, f, upper, "L UPPERARM", "R UPPERARM");
	b.tint = thread;
	limb(b, f.shoulder, f.elbow, kUp, { { 0.66f, 0.62f, 0.60f }, { 0.665f, 0.84f, 0.81f }, { 0.73f, 0.84f, 0.81f }, { 0.735f, 0.62f, 0.60f }  }, 8, false, false);
	head(b, f, kBrownSkin);
	hair(b, f, kBlackHair, 0.42f);
	b.tint = green;
	b.skin({ round(f, 1.12f, 0.80f, 0.70f, -0.06f, 0.08f), round(f, 1.13f, 0.97f, 0.86f, -0.06f, 0.08f), round(f, 1.88f, 0.92f, 0.81f, -0.07f, 0.03f), round(f, 1.97f, 0.76f, 0.66f, -0.07f) }, true, true, 0.7f);
	b.tint = thread;
	b.skin({ round(f, 1.18f, 0.80f, 0.70f, -0.06f, 0.08f), round(f, 1.19f, 1.00f, 0.89f, -0.06f, 0.08f), round(f, 1.32f, 0.99f, 0.88f, -0.06f, 0.08f), round(f, 1.33f, 0.80f, 0.70f, -0.06f, 0.08f) }, true, true, 0.7f);
}
// The long skirts of a dress or robe over two trouser legs, in panels on the joints of the cloth.
void skirts(Builder &b, const Frame &f, Tint front, Tint back, bool middle)
{
	const float P = f.pelvis;
	const Row rows[5] = { { P + 0.45f, f.hip.x + 0.02f, 0.96f, 1.24f }, { P - 1.6f, -0.45f, 1.26f, 1.60f }, { 4.15f, -0.66f, middle ? 1.62f : 1.50f, middle ? 1.95f : 1.85f }, { 2.0f, -0.88f, middle ? 1.98f : 1.76f, middle ? 2.30f : 2.05f }, { 0.55f, -1.02f, middle ? 2.24f : 1.94f, middle ? 2.55f : 2.20f } };
	const std::string pelvis = bone(f, "PELVIS", "");
	hanging(b, f, "DRESSBA", "DRESSBB", pelvis, "BONE05_DRESS", "BONE02_DRESS", 142.0f, 218.0f, rows, back);
	hanging(b, f, "DRESSLA", "DRESSLB", pelvis, "BONE04_DRESS", "BONE01_DRESS", 72.0f, 150.0f, rows, back, 0.07f);
	hanging(b, f, "DRESSRA", "DRESSRB", pelvis, "BONE06_DRESS", "BONE03_DRESS", 210.0f, 288.0f, rows, back, 0.07f);
	hanging(b, f, "DRESSLFA", "DRESSLFB", pelvis, bone(f, "L THIGH"), bone(f, "L CALF"), middle ? 4.0f : -6.0f, 80.0f, rows, front, 0.02f);
	hanging(b, f, "DRESSRFA", "DRESSRFB", pelvis, bone(f, "R THIGH"), bone(f, "R CALF"), 280.0f, middle ? 356.0f : 357.0f, rows, front, middle ? 0.02f : -0.05f);
	if (middle)
		hanging(b, f, "DRESSMA", "DRESSMB", pelvis, "BONE07_DRESS", "BONE07_DRESS", -26.0f, 26.0f, rows, front, 0.12f);
}
Frame robed(const char *who, float head) { return { who, 7.41f, { -0.19f, 0.0f, 10.87f }, { head, 0.0f, 11.48f }, { -0.21f, 1.61f, 10.64f }, { -0.21f, 3.81f, 10.71f }, { 0.03f, 5.85f, 10.77f }, { -0.35f, 0.69f, 7.41f }, { 0.0f, 0.92f, 3.83f }, { 0.0f, 1.12f, 0.83f } }; }
// A woman in a long rose dress, a green shawl over one shoulder, a white headscarf.
void roseDress(Builder &b)
{
	const Frame f = robed("CIUFC01", -0.12f);
	const Tint rose = faded(woven(0.47f, 0.225f, 0.20f), 0.41f, 0.165f, 0.155f, 0.22f), wine = faded(woven(0.37f, 0.095f, 0.090f), 0.30f, 0.07f, 0.07f, 0.22f), green = faded(woven(0.235f, 0.46f, 0.205f), 0.17f, 0.37f, 0.15f, 0.20f), white = faded(woven(0.62f, 0.60f, 0.59f), 0.55f, 0.53f, 0.53f);
	Clothes c = { rose, wine, kDarkLeather, kBrownSkin };
	c.sleeve = 1.30f;
	c.flare = 0.10f;
	c.skirted = true;
	figure(b, f, c, { 0.90f, 0.95f, 0.90f, 1.0f, 0.94f, 0.18f });
	b.fit = nullptr;
	skirts(b, f, rose, wine, true);
	belt(b, f, kDarkLeather, 1.04f);
	shawl(b, f, green, 1.05f, 0.10f, 0.10f);
	const std::string spine = bone(f, "SPINE1"), pelvis = bone(f, "PELVIS", "");
	const Row behind[5] = { { 10.35f, -0.26f, 1.22f, 1.66f }, { 9.0f, -0.30f, 1.22f, 1.52f }, { 7.4f, -0.42f, 1.30f, 1.62f }, { 5.8f, -0.58f, 1.56f, 1.86f }, { 4.1f, -0.74f, 1.84f, 2.08f } };
	hanging(b, f, "SHAWLBA", "SHAWLBB", spine, pelvis, "BONE05_DRESS", 118.0f, 238.0f, behind, green, 0.03f);
	hanging(b, f, "SHAWLFA", "SHAWLFB", spine, pelvis, bone(f, "L THIGH"), 24.0f, 96.0f, behind, green, 0.10f);
	head(b, f, kBrownSkin);
	lips(b, f, { 0.34f, 0.12f, 0.10f, 0.5f });
	shawl(b, f, white, 0.45f, -0.16f, 0.62f);
	veil(b, f, white, { 1.18f, -0.45f, -1.75f, 0.13f, 1.42f });
}
// A man in a blue robe and a turquoise cloak, a wound turban.
void blueRobe(Builder &b)
{
	const Frame f = robed("CIUMC01", -0.21f);
	const Tint robe = faded(woven(0.105f, 0.19f, 0.255f), 0.08f, 0.215f, 0.20f, 0.24f), cloak = faded(woven(0.155f, 0.41f, 0.50f), 0.115f, 0.32f, 0.42f, 0.22f), cream = woven(0.56f, 0.52f, 0.38f), red = woven(0.42f, 0.07f, 0.055f);
	Clothes c = { cloak, robe, kDarkLeather, kBrownSkin };
	c.sleeve = 1.12f;
	c.flare = 0.06f;
	c.skirted = true;
	figure(b, f, c);
	b.fit = nullptr;
	skirts(b, f, robe, robe, false);
	onTrunk(b, f, "FRONT");
	b.tint = robe;
	lying(b, f, { { 7.2f, -0.62f, 0.62f }, { 8.8f, -0.60f, 0.60f }, { 10.3f, -0.34f, 0.34f } }, 0.10f);
	b.tint = red; // the shirt under it
	lying(b, f, { { 9.7f, -0.05f, 0.05f }, { 10.4f, -0.34f, 0.34f }, { 10.8f, -0.38f, 0.38f } }, 0.14f);
	belt(b, f, woven(0.30f, 0.26f, 0.15f), 1.06f);
	shawl(b, f, cloak, 1.35f, 0.08f, 0.22f);
	const std::string spine = bone(f, "SPINE1"), pelvis = bone(f, "PELVIS", "");
	const Row behind[5] = { { 10.30f, -0.26f, 1.24f, 1.68f }, { 9.0f, -0.32f, 1.26f, 1.62f }, { 7.4f, -0.46f, 1.36f, 1.74f }, { 5.4f, -0.62f, 1.58f, 1.96f }, { 2.9f, -0.86f, 1.80f, 2.14f } };
	hanging(b, f, "CLOAKBA", "CLOAKBB", spine, pelvis, "BONE05_DRESS", 135.0f, 225.0f, behind, cloak, 0.05f);
	hanging(b, f, "CLOAKLA", "CLOAKLB", spine, pelvis, "BONE04_DRESS", 66.0f, 142.0f, behind, cloak, 0.13f);
	hanging(b, f, "CLOAKRA", "CLOAKRB", spine, pelvis, "BONE06_DRESS", 218.0f, 294.0f, behind, cloak, 0.13f);
	head(b, f, kBrownSkin);
	beard(b, f, kGreyHair, 0.15f);
	hair(b, f, kGreyHair, 0.40f);
	b.tint = cream;
	b.skin({ round(f, 0.98f, 0.82f, 0.74f, -0.06f, 0.20f), round(f, 1.0f, 1.04f, 0.94f, -0.06f, 0.20f), round(f, 1.40f, 1.12f, 1.02f, -0.07f, 0.12f), round(f, 1.86f, 0.90f, 0.80f, -0.08f), round(f, 2.06f, 0.42f, 0.36f, -0.08f) }, true, true, 1.0f);
	for (float s : { -1.0f, 1.0f }) // two turns of it
	{
		const V3 way = unit(V3{ -0.12f, s * 0.30f, 1.0f }), m = { f.head.x + 0.01f, 0.0f, f.head.z + 1.36f };
		const float r = s > 0.0f ? 1.20f : 1.15f;
		b.skin({ hoop(m - way * 0.24f, way, kFore, r - 0.20f, r - 0.30f, 10), hoop(m, way, kFore, r + 0.02f, r - 0.08f, 10), hoop(m + way * 0.26f, way, kFore, r - 0.22f, r - 0.32f, 10) }, false, false, 0.7f);
	}
}
// A woman in a violet coat over a pink skirt, a long grey headscarf.
void violetCoat(Builder &b)
{
	const Frame f = grown("CIUMC3", -0.58f, -0.45f);
	const Tint violet = faded(woven(0.155f, 0.155f, 0.335f), 0.125f, 0.125f, 0.28f, 0.20f), pink = faded(woven(0.52f, 0.315f, 0.47f), 0.46f, 0.265f, 0.41f, 0.20f), grey = faded(woven(0.42f, 0.415f, 0.40f), 0.36f, 0.355f, 0.35f, 0.2f), white = woven(0.55f, 0.54f, 0.54f);
	Clothes c = { violet, woven(0.13f, 0.095f, 0.05f), leather(0.155f, 0.105f, 0.05f), kDeepSkin };
	c.sleeve = 0.74f;
	c.feet = Boots;
	c.boot = 2.7f;
	c.skirted = true;
	figure(b, f, c, { 0.90f, 0.94f, 0.88f, 1.0f, 0.94f, 0.18f });
	static const char *const upper[2] = { "ARML", "ARMR" }, *const fore[2] = { "FOREL", "FORER" };
	both(b, f, upper, "L UPPERARM", "R UPPERARM"); // white sleeves come out of the short violet ones
	b.tint = white;
	limb(b, f.shoulder, f.elbow, kUp, { { 0.60f, 0.50f, 0.50f }, { 0.66f, 0.70f, 0.67f }, { 1.02f, 0.62f, 0.62f }, { 1.08f, 0.50f, 0.50f }  }, 8, false, false);
	both(b, f, fore, "L FOREARM", "R FOREARM", "L UPPERARM", "R UPPERARM");
	bend(b, f, (f.elbow + f.hand) * 0.5f, unit(f.hand - f.elbow), "L FOREARM", "R FOREARM", "L HAND", "R HAND");
	b.tint = white;
	limb(b, f.elbow, f.hand, kUp, { { -0.06f, 0.52f, 0.52f }, { 0.04f, 0.63f, 0.62f }, { 0.34f, 0.60f, 0.59f }, { 0.35f, 0.42f, 0.42f }  }, 8, false, false);
	tails(b, f, pink, 3.35f, 0.02f, 0.94f);
	tails(b, f, violet, 4.75f, 0.16f, 1.04f);
	onTrunk(b, f, "OPEN"); // open in front over the skirt
	b.tint = pink;
	lying(b, f, { { 6.65f, -0.56f, 0.56f }, { 7.9f, -0.42f, 0.42f }, { 8.9f, -0.24f, 0.24f } }, 0.36f);
	static const char *const thigh[2] = { "THIGHL", "THIGHR" };
	both(b, f, thigh, "L THIGH", "R THIGH");
	b.tint = pink;
	strap(b, { { { 0.86f, 0.40f, 6.9f }, kFore }, { { 0.98f, 0.44f, 5.8f }, kFore }, { { 1.10f, 0.48f, 4.7f }, kFore } }, 0.75f, 0.08f);
	onTrunk(b, f, "OPEN");
	b.tint = woven(0.10f, 0.10f, 0.22f);
	for (float s : { -1.0f, 1.0f })
		strap(b, { { { 0.86f, 0.62f * s, 6.6f }, kFore }, { { 0.76f, 0.46f * s, 7.9f }, kFore }, onShirt(b, f, 9.0f, 0.26f * s), onShirt(b, f, 10.6f, 0.30f * s) }, 0.16f, 0.14f);
	belt(b, f, woven(0.095f, 0.09f, 0.12f), 0.99f);
	head(b, f, kDeepSkin);
	lips(b, f, { 0.25f, 0.09f, 0.08f, 0.5f });
	shawl(b, f, grey, 0.60f, -0.10f, 0.60f);
	b.tint = grey; // its end, in front
	strap(b, { onShirt(b, f, 11.6f, 0.34f), onShirt(b, f, 10.6f, 0.42f), onShirt(b, f, 9.4f, 0.44f) }, 0.70f, 0.26f);
	veil(b, f, grey, { 1.18f, -0.42f, -2.75f, 0.12f, 1.34f });
}

// The peacekeeper: a plain pale blue helmet, a dark uniform with green webbing, tall rubber boots.
void peacekeeper(Builder &b)
{
	const Frame f = { "CIUN", 7.93f, { -0.23f, 0.0f, 11.99f }, { -0.24f, 0.0f, 12.62f }, { -0.21f, 1.66f, 11.75f }, { -0.04f, 4.01f, 11.54f }, { 0.48f, 6.16f, 11.36f }, { -0.03f, 0.71f, 7.93f }, { 0.18f, 0.74f, 4.22f }, { 0.07f, 0.75f, 0.75f } };
	const Tint grey = faded(woven(0.095f, 0.10f, 0.115f), 0.13f, 0.135f, 0.15f, 0.12f), green = woven(0.10f, 0.36f, 0.13f), pale = woven(0.50f, 0.52f, 0.53f), blue = { 0.31f, 0.49f, 0.60f, 0.6f }, rubber = { 0.055f, 0.21f, 0.19f, 0.45f };
	Clothes c = { grey, grey, rubber, kWarmSkin };
	c.sleeve = 1.24f;
	c.feet = Boots;
	c.boot = 3.3f;
	c.hands = pale;
	c.stout = 1.02f;
	c.jacket = true;
	figure(b, f, c);
	static const char *const boot[2] = { "BOOTL", "BOOTR" }, *const upper[2] = { "ARML", "ARMR" };
	both(b, f, boot, "L CALF", "R CALF", "L FOOT", "R FOOT"); // pale rings at the knees and the elbows
	b.tint = pale;
	limb(b, f.knee + V3{ 0.0f, 0.06f, 0.0f }, f.foot, kFore, { { 0.18f, 0.54f, 0.50f, -0.05f }, { 0.185f, 0.74f, 0.67f, -0.05f }, { 0.31f, 0.73f, 0.66f, -0.05f }, { 0.315f, 0.54f, 0.50f, -0.05f }  }, 8, false, false);
	both(b, f, upper, "L UPPERARM", "R UPPERARM");
	limb(b, f.shoulder, f.elbow, kUp, { { 0.62f, 0.60f, 0.58f }, { 0.63f, 0.75f, 0.72f }, { 0.82f, 0.72f, 0.70f }, { 0.83f, 0.58f, 0.56f }  }, 8, false, false);
	onTrunk(b, f, "TRUNK");
	b.tint = grey;
	trunk(b, f, { { 8.35f, 0.90f, 1.20f }, { 9.4f, 0.90f, 1.17f } }, 1.02f, false, false);
	vest(b, f, faded(woven(0.125f, 0.13f, 0.145f), 0.10f, 0.105f, 0.12f), 9.05f, 1.0f);
	b.tint = green; // webbing: over the shoulders, down the sides, round the waist
	for (float s : { -1.0f, 1.0f })
		strap(b, f, 0.70f * s, -48.0f, 228.0f, 0.30f, 0.14f, 0.05f);
	trunk(b, f, { { 9.0f, 1.0f, 1.3f }, { 9.02f, 1.18f, 1.45f }, { 9.32f, 1.20f, 1.48f }, { 9.34f, 1.0f, 1.3f } }, 1.0f);
	b.tint = kBrassy;
	for (float z : { 9.75f, 10.35f, 10.95f })
		b.box(0.86f, 1.12f, -0.09f, 0.09f, z, z + 0.18f);
	belt(b, f, pale, 1.06f);
	for (float a : { 42.0f, -42.0f, 115.0f, -115.0f })
		pouch(b, f, a, 7.55f, 8.6f, 0.72f, 0.36f, 1.08f, grey);
	head(b, f, kWarmSkin);
	hair(b, f, kBrownHair, 0.40f);
	helmet(b, f, blue, false, blue);
	b.tint = { 0.37f, 0.55f, 0.66f, 0.65f }; // a rim, and the seam of its cover
	b.skin({ round(f, 0.52f, 0.90f, 0.84f, -0.08f, 0.48f), round(f, 0.61f, 1.12f, 1.06f, -0.07f, 0.45f), round(f, 0.70f, 0.90f, 0.84f, -0.07f, 0.42f) }, false, false, 0.9f);
	b.fit = nullptr;
	part(b, "GUN", "BONE-GUN");
	b.origin = { 0.62f, -12.50f, 5.72f };
	b.tint = kStock;
	b.slab({ { -2.2f, -0.62f }, { -1.95f, -0.66f }, { -0.5f, -0.16f }, { -0.5f, 0.30f }, { -2.2f, 0.30f } }, -0.17f, 0.17f, 0.06f);
	b.slab({ { -0.42f, -0.98f }, { -0.02f, -0.92f }, { 0.22f, -0.15f }, { -0.26f, -0.15f } }, -0.14f, 0.14f, 0.05f);
	b.slab({ { 0.95f, -1.10f }, { 1.38f, -1.18f }, { 1.30f, -0.15f }, { 0.74f, -0.15f } }, -0.13f, 0.13f, 0.04f);
	b.slab({ { 1.75f, -0.24f }, { 4.0f, -0.20f }, { 4.0f, 0.28f }, { 1.75f, 0.32f } }, -0.23f, 0.23f, 0.08f);
	b.tint = kArms;
	b.slab({ { -0.6f, -0.20f }, { 1.8f, -0.20f }, { 1.8f, 0.32f }, { 1.5f, 0.38f }, { -0.6f, 0.38f } }, -0.20f, 0.20f, 0.05f);
	b.turned({ 3.8f, 0.0f, 0.10f }, { 5.7f, 0.0f, 0.10f }, { { 0.0f, 0.11f }, { 0.72f, 0.10f }, { 0.73f, 0.16f }, { 1.0f, 0.15f } }, 8);
	b.slab({ { -0.3f, 0.36f }, { 0.0f, 0.68f }, { 1.4f, 0.68f }, { 1.7f, 0.30f } }, -0.07f, 0.07f, 0.03f);
}

// The farmers of the rice fields: straw hats, sandals, trousers rolled up.
Frame inField(const char *who) { return { who, 7.59f, { -0.57f, 0.0f, 11.48f }, { -0.61f, 0.0f, 12.06f }, { -0.56f, 1.59f, 11.24f }, { -0.36f, 3.58f, 11.24f }, { 0.01f, 5.55f, 11.23f }, { -0.35f, 0.68f, 7.59f }, { -0.19f, 0.80f, 3.82f }, { -0.26f, 0.89f, 0.72f } }; }
struct Hand { Tint shirt, trousers, trim, skin, hair; float hem; const Build *build; };
void fieldHand(Builder &b, const Frame &f, const Hand &h)
{
	Clothes c = { h.shirt, h.trousers, kDarkLeather, h.skin };
	c.sleeve = 0.60f;
	c.hem = h.hem;
	c.flare = 0.08f;
	c.feet = Sandals;
	figure(b, f, c, *h.build);
	tails(b, f, h.shirt, f.pelvis - 0.55f, 0.08f, 1.0f);
	throat(b, f, h.skin, 0.85f, 0.28f);
	onTrunk(b, f, "FRONT");
	b.tint = h.shirt;
	b.tint.r *= 0.82f; b.tint.g *= 0.82f; b.tint.b *= 0.82f;
	lying(b, f, { { f.pelvis + 0.5f, -0.08f, 0.08f }, { f.pelvis + 1.6f, -0.08f, 0.08f }, { f.neck.z - 0.85f, -0.08f, 0.08f } }, 0.06f);
	buttons(b, f, kTimber, f.pelvis + 0.8f, f.neck.z - 1.0f, 4, 0.0f, 0.09f);
	static const char *const upper[2] = { "ARML", "ARMR" }, *const shin[2] = { "SHINL", "SHINR" };
	both(b, f, upper, "L UPPERARM", "R UPPERARM");
	b.tint = h.trim;
	limb(b, f.shoulder, f.elbow, kUp, { { 0.50f, 0.64f, 0.62f }, { 0.51f, 0.85f, 0.82f }, { 0.61f, 0.85f, 0.82f }, { 0.62f, 0.64f, 0.62f }  }, 8, false, false);
	both(b, f, shin, "L CALF", "R CALF", "L THIGH", "R THIGH"); // turned up
	b.tint = h.trousers;
	b.tint.r *= 1.3f; b.tint.g *= 1.3f; b.tint.b *= 1.3f;
	const float t = (f.knee.z - h.hem) / (f.knee.z - f.foot.z);
	limb(b, f.knee + V3{ 0.0f, 0.06f, 0.0f }, f.foot + V3{ 0.0f, 0.06f, 0.0f }, kFore, { { t - 0.16f, 0.52f, 0.48f, -0.03f }, { t - 0.15f, 0.72f, 0.67f, -0.03f }, { t + 0.02f, 0.72f, 0.67f, -0.03f }, { t + 0.03f, 0.50f, 0.45f, -0.03f } });
	head(b, f, h.skin);
	hair(b, f, h.hair, 0.25f);
	strawHat(b, f);
}
// A bucket of staves with water in it, its top at the middle given.
void bucket(Builder &b, V3 top)
{
	const float deep = 3.5f;
	b.metre = 0.10f;
	b.tint = { 0.40f, 0.275f, 0.15f, 0.8f, 0.0f, Wood };
	b.turned(top - kUp * deep, top, { { 0.0f, 1.28f }, { 1.0f, 1.66f }, { 1.0f, 1.48f }, { 0.86f, 1.42f } }, 10, false);
	b.turned(top - kUp * (deep - 0.12f), top - kUp * deep, { { 0.0f, 1.26f }, { 1.0f, 1.26f } }, 10);
	b.tint = kIron;
	for (float at : { 0.14f, 0.72f })
		b.turned(top - kUp * (deep * (1.0f - at)), top - kUp * (deep * (0.90f - at)), { { 0.0f, 1.28f + 0.38f * at }, { 0.5f, 1.38f + 0.38f * at }, { 1.0f, 1.30f + 0.38f * at } }, 10, false);
	b.tint = { 0.075f, 0.30f, 0.40f, 0.08f };
	b.turned(top - kUp * 0.6f, top - kUp * 0.48f, { { 1.0f, 1.46f }, { 1.0f, 0.0f } }, 10, false);
	b.tint = kTimber;
	b.box(top.x - 0.16f, top.x + 0.16f, top.y - 1.60f, top.y + 1.60f, top.z - 0.12f, top.z + 0.10f, 0.04f);
	b.metre = 0.13f;
}
void waterCarrier(Builder &b)
{
	const Frame f = inField("CIUFRM01");
	fieldHand(b, f, { faded(woven(0.58f, 0.555f, 0.51f), 0.51f, 0.48f, 0.45f), faded(woven(0.045f, 0.215f, 0.095f), 0.035f, 0.17f, 0.075f), woven(0.05f, 0.23f, 0.11f), kWarmSkin, kBlackHair, 2.7f, &kLean });
	b.fit = nullptr;
	part(b, "GUNYOKE", "BONE_BCK_YOKE");
	b.tint = kTimber;
	const V3 bar[5] = { { -0.80f, 7.72f, 10.98f }, { -0.92f, 3.8f, 10.92f }, { -0.95f, -0.1f, 10.80f }, { -0.92f, -4.0f, 10.92f }, { -0.80f, -8.10f, 10.98f } };
	std::vector<Ring> rings;
	for (int i = 0; i < 5; ++i)
		rings.push_back(hoop(bar[i], kRight, kUp, i % 4 ? 0.20f : 0.14f, i % 4 ? 0.30f : 0.20f, 6));
	b.skin(rings, true, true, 1.0f);
	b.tint = kBrassy;
	for (float y : { 7.44f, -7.90f })
		b.turned({ -0.80f, y - 0.10f, 10.97f }, { -0.80f, y + 0.10f, 10.97f }, { { 0.0f, 0.28f }, { 1.0f, 0.28f } }, 6);
	const struct { const char *cord, *pail, *rope, *hang; float y; } sides[2] = { { "GUNCORDL", "GUNPAILL", "BONE_BCK_ROPE_L", "BN_BCK_BKET_L", 7.42f }, { "GUNCORDR", "GUNPAILR", "BONE_BCK_ROPE_R", "BN_BCK_BKET_R", -7.92f } };
	for (const auto &s : sides)
	{
		const V3 top = { -0.78f, s.y, 7.30f };
		part(b, s.cord, s.rope);
		b.bends(s.hang, { 0.0f, 0.0f, 9.0f }, { 0.0f, 0.0f, -1.0f });
		b.tint = kRope;
		b.turned({ -0.78f, s.y, 11.0f }, top, { { 0.0f, 0.075f }, { 1.0f, 0.075f } }, 5);
		part(b, s.pail, s.hang);
		bucket(b, top);
	}
}
// A sack of seed at the hip on a broad strap over the shoulder.
void seedBag(Builder &b, const Frame &f, float side, Tint sack, bool straight)
{
	b.fit = nullptr;
	const float x = -0.48f;
	if (straight)
	{
		onTrunk(b, f, "STRAPL");
		b.tint = kDarkLeather;
		// Close over the chest and the back, standing off below, where the shirt hangs out.
		std::vector<Spot> all = { { { 0.62f, 1.72f * side, f.pelvis - 0.1f }, unit(V3{ 0.8f, side * 0.6f, 0.0f }) } };
		auto over = [&](float at, bool behind) {
			Spot s = onShirt(b, f, f.pelvis + 0.9f + (f.neck.z - 0.45f - f.pelvis - 0.9f) * at, side * (1.0f - 0.14f * at), behind);
			s.at = s.at + s.out * (0.06f + 0.30f * (1.0f - at) * (1.0f - at));
			all.push_back(s);
		};
		for (float at : { 0.0f, 0.2f, 0.4f, 0.6f, 0.8f, 1.0f })
			over(at, false);
		all.push_back(onShoulder(b, f, 0.90f * side));
		for (float at : { 1.0f, 0.8f, 0.6f, 0.4f, 0.2f, 0.0f })
			over(at, true);
		all.push_back({ { -1.45f, 1.72f * side, f.pelvis - 0.1f }, unit(V3{ -0.8f, side * 0.6f, 0.0f }) });
		strap(b, all, 0.36f, 0.13f);
	}
	else
		across(b, f, kDarkLeather, 0.36f, side < 0.0f);
	part(b, "PACKSEED", "BONE_BAG_01");
	b.bends("BONE_BAG_02", { 0.0f, 0.0f, 5.75f }, { 0.0f, 0.0f, -1.0f });
	b.tint = sack;
	auto ring = [&](float z, float a, float w, float y) { return hoop({ x, y * side, z }, kUp, kFore, a, w, 12, 2.6f); };
	b.skin({ ring(3.95f, 0.55f, 0.34f, 2.55f), ring(4.25f, 0.92f, 0.62f, 2.50f), ring(5.3f, 1.14f, 0.82f, 2.42f), ring(6.4f, 1.22f, 0.86f, 2.34f), ring(7.2f, 1.24f, 0.86f, 2.28f), ring(7.24f, 1.12f, 0.75f, 2.28f), ring(6.95f, 1.08f, 0.72f, 2.28f) }, true, false, 1.0f);
	b.tint = { 0.56f, 0.43f, 0.14f, 0.9f, 0.0f, Bare, 0.44f, 0.31f, 0.08f, 0.03f };
	b.skin({ ring(6.95f, 1.12f, 0.75f, 2.28f), ring(7.12f, 0.92f, 0.60f, 2.28f), ring(7.34f, 0.40f, 0.26f, 2.28f) }, false, true, 1.0f);
	b.tint = kRope;
	b.skin({ ring(6.78f, 1.10f, 0.74f, 2.31f), ring(6.80f, 1.29f, 0.92f, 2.31f), ring(6.96f, 1.29f, 0.92f, 2.30f), ring(6.98f, 1.10f, 0.74f, 2.30f) }, false, false, 1.0f);
}
void planter(Builder &b)
{
	const Frame f = inField("CIUFRM03");
	fieldHand(b, f, { faded(woven(0.56f, 0.53f, 0.465f), 0.49f, 0.455f, 0.395f), faded(woven(0.045f, 0.155f, 0.155f), 0.035f, 0.12f, 0.12f), woven(0.06f, 0.26f, 0.13f), kWarmSkin, kGreyHair, 2.2f, &kSturdy });
	beard(b, f, kGreyHair, 0.05f);
	seedBag(b, f, -1.0f, faded(woven(0.215f, 0.125f, 0.065f), 0.18f, 0.10f, 0.05f), false);
}
void sower(Builder &b)
{
	const Frame f = inField("CIUFRM03");
	fieldHand(b, f, { faded(woven(0.56f, 0.52f, 0.49f), 0.49f, 0.45f, 0.43f), faded(woven(0.045f, 0.095f, 0.165f), 0.035f, 0.075f, 0.135f), woven(0.10f, 0.125f, 0.23f), kWarmSkin, kBlackHair, 1.9f, &kLean });
	seedBag(b, f, 1.0f, faded(woven(0.255f, 0.150f, 0.105f), 0.21f, 0.12f, 0.08f), true);
	part(b, "SHAWL", bone(f, "SPINE1")); // a towel round the neck
	b.tint = woven(0.42f, 0.16f, 0.13f);
	b.skin({ hoop({ f.neck.x, 0.0f, 11.30f }, kUp, kFore, 0.86f, 1.02f, 10), hoop({ f.neck.x, 0.0f, 11.38f }, kUp, kFore, 1.00f, 1.14f, 10), hoop({ f.neck.x + 0.03f, 0.0f, 11.74f }, kUp, kFore, 0.86f, 0.86f, 10), hoop({ f.neck.x + 0.03f, 0.0f, 11.76f }, kUp, kFore, 0.60f, 0.60f, 10) }, false, false, 1.0f);
}

// The partisans: town coats and shawls, with hoods, sashes or a tunic in the colour of those they side with.
void boots(Clothes &c, float high) { c.feet = Boots; c.boot = high; }
void hoodedGunman(Builder &b)
{
	const Frame f = { "UIPART", 7.93f, { -0.58f, 0.0f, 11.99f }, { -0.60f, 0.0f, 12.62f }, { -0.56f, 1.66f, 11.74f }, { -0.35f, 4.12f, 11.52f }, { 0.13f, 6.16f, 11.36f }, { -0.35f, 0.71f, 7.93f }, { -0.30f, 0.71f, 3.54f }, { -0.93f, 0.70f, 0.76f } };
	const Tint coat = faded(woven(0.120f, 0.117f, 0.112f), 0.155f, 0.15f, 0.14f, 0.16f), dark = woven(0.060f, 0.058f, 0.060f), gold = woven(0.36f, 0.27f, 0.12f);
	Clothes c = { coat, woven(0.055f, 0.060f, 0.125f), leather(0.055f, 0.055f, 0.095f), kPaleSkin };
	boots(c, 2.9f);
	c.stout = 1.02f;
	c.skirted = true;
	figure(b, f, c);
	tails(b, f, coat, 3.15f, 0.16f, 1.04f);
	onTrunk(b, f, "OPEN");
	b.tint = dark;
	lying(b, f, { { 7.0f, -0.20f, 0.20f }, { 8.6f, -0.18f, 0.18f }, { 10.6f, -0.22f, 0.22f } }, 0.20f, false, 1.02f);
	belt(b, f, gold, 1.10f);
	static const char *const upper[2] = { "ARML", "ARMR" }, *const fore[2] = { "FOREL", "FORER" };
	both(b, f, upper, "L UPPERARM", "R UPPERARM"); // a cape over the shoulders with a gold edge
	b.tint = coat;
	limb(b, f.shoulder, f.elbow, kUp, { { -0.32f, 0.32f, 0.34f }, { -0.19f, 0.62f, 0.64f }, { 0.0f, 0.92f, 0.90f }, { 0.52f, 0.94f, 0.92f }, { 0.53f, 0.60f, 0.58f } });
	b.tint = gold;
	limb(b, f.shoulder, f.elbow, kUp, { { 0.44f, 0.70f, 0.68f }, { 0.445f, 0.97f, 0.95f }, { 0.54f, 0.98f, 0.96f }, { 0.545f, 0.70f, 0.68f }  }, 8, false, false);
	both(b, f, fore, "L FOREARM", "R FOREARM", "L UPPERARM", "R UPPERARM");
	bend(b, f, (f.elbow + f.hand) * 0.5f, unit(f.hand - f.elbow), "L FOREARM", "R FOREARM", "L HAND", "R HAND");
	for (float at : { 0.62f, 0.80f })
		limb(b, f.elbow, f.hand, kUp, { { at, 0.34f, 0.35f }, { at + 0.04f, 0.53f, 0.54f }, { at + 0.08f, 0.34f, 0.35f }  }, 8, false, false);
	shawl(b, f, kTeamCloth, 0.78f, 0.02f, 0.60f);
	b.block({ { { 0.40f, -0.78f, 11.3f }, { 0.78f, -0.60f, 11.3f }, { 0.78f, 0.60f, 11.3f }, { 0.40f, 0.78f, 11.3f } }, { { 0.36f, -0.10f, 9.3f }, { 0.68f, -0.08f, 9.3f }, { 0.68f, 0.08f, 9.3f }, { 0.36f, 0.10f, 9.3f } } });
	b.block({ { { -1.60f, -0.70f, 11.4f }, { -1.60f, 0.70f, 11.4f }, { -1.90f, 0.55f, 11.4f }, { -1.90f, -0.55f, 11.4f } }, { { -1.40f, -0.14f, 8.9f }, { -1.40f, 0.14f, 8.9f }, { -1.62f, 0.12f, 8.9f }, { -1.62f, -0.12f, 8.9f } } });
	head(b, f, kPaleSkin);
	b.tint = kTeamCloth; // over his nose and mouth
	b.skin({ round(f, -0.42f, 0.64f, 0.62f, 0.10f), round(f, -0.20f, 0.84f, 0.74f, 0.08f), round(f, 0.44f, 0.98f, 0.77f, 0.04f), round(f, 0.54f, 0.78f, 0.62f, 0.02f) }, true, true, 1.0f);
	veil(b, f, kTeamCloth, { 1.24f, -0.10f, -0.55f, 0.15f, 1.10f, 0.26f });
	b.block({ { { f.head.x - 0.40f, -0.40f, f.head.z + 1.80f }, { f.head.x + 0.30f, -0.34f, f.head.z + 1.86f }, { f.head.x + 0.30f, 0.34f, f.head.z + 1.86f }, { f.head.x - 0.40f, 0.40f, f.head.z + 1.80f } }, { { f.head.x - 0.62f, -0.12f, f.head.z + 2.22f }, { f.head.x - 0.30f, -0.10f, f.head.z + 2.24f }, { f.head.x - 0.30f, 0.10f, f.head.z + 2.24f }, { f.head.x - 0.62f, 0.12f, f.head.z + 2.22f } } });
	b.fit = nullptr;
	const struct { const char *name, *bone; V3 at; } guns[2] = { { "GUNR", "BONE-GUN01", { 1.75f, -8.54f, 11.42f } }, { "GUNL", "BONE-GUN02", { 1.78f, 9.10f, 11.41f } } };
	for (const auto &g : guns)
	{
		part(b, g.name, g.bone);
		b.origin = g.at;
		carbine(b, 3.2f, true);
	}
}
void sashedRifleman(Builder &b)
{
	const Frame f = { "UIPRTSN2", 7.93f, { -0.31f, 0.0f, 12.0f }, { -0.24f, 0.0f, 12.62f }, { -0.32f, 1.66f, 11.75f }, { -0.26f, 4.32f, 11.53f }, { 0.17f, 6.18f, 11.37f }, { -0.35f, 0.71f, 7.93f }, { -0.15f, 0.74f, 4.22f }, { -0.26f, 0.75f, 0.75f } };
	const Tint coat = faded(woven(0.135f, 0.150f, 0.130f), 0.105f, 0.12f, 0.10f, 0.16f), wine = faded(woven(0.235f, 0.045f, 0.045f), 0.19f, 0.035f, 0.035f), grey = woven(0.42f, 0.42f, 0.43f), dark = woven(0.055f, 0.050f, 0.065f);
	Clothes c = { kTeamCloth, woven(0.13f, 0.18f, 0.205f), leather(0.155f, 0.225f, 0.255f), kPaleSkin };
	boots(c, 3.5f);
	c.stout = 1.0f;
	c.skirted = true;
	c.jacket = true;
	figure(b, f, c);
	tails(b, f, wine, 4.05f, 0.10f, 1.03f);
	onTrunk(b, f, "WAISTCOAT");
	b.tint = coat;
	trunk(b, f, { { 8.35f, 0.90f, 1.18f }, { 8.4f, 1.00f, 1.28f }, { 8.95f, 0.98f, 1.24f }, { 10.05f, 1.07f, 1.40f }, { 10.85f, 1.15f, 1.62f }, { 11.46f, 1.05f, 1.68f }, { 11.90f, 0.78f, 1.20f }, { 12.05f, 0.58f, 0.70f } }, 1.0f);
	b.tint = grey; // a pale edge down the front
	lying(b, f, { { 8.4f, -0.09f, 0.09f }, { 9.6f, -0.09f, 0.09f }, { 11.2f, -0.10f, 0.10f } }, 0.18f, false, 1.0f);
	b.tint = coat; // three broad strips over the skirt
	part(b, "SKIRT", bone(f, "PELVIS", ""));
	for (float a : { 28.0f, -28.0f, 95.0f, -95.0f, 152.0f, -152.0f })
	{
		const float r = a * 0.0174533f, x = std::cos(r), y = std::sin(r);
		const V3 o = unit({ x * 1.3f, y, 0.0f });
		strap(b, { { { f.hip.x + 1.02f * x, 1.32f * y, 8.5f }, o }, { { f.hip.x + 1.10f * x, 1.46f * y, 7.8f }, o }, { { f.hip.x + 1.14f * x, 1.60f * y, 6.6f }, o } }, 0.72f, 0.12f);
	}
	b.tint = kTeamCloth;
	belt(b, f, kTeamCloth, 1.16f);
	b.block({ { { 0.40f, 0.55f, 8.6f }, { 0.94f, 0.40f, 8.6f }, { 0.80f, 0.95f, 8.6f }, { 0.35f, 0.95f, 8.6f } }, { { 0.50f, 0.62f, 6.7f }, { 1.02f, 0.55f, 6.7f }, { 0.90f, 1.12f, 6.7f }, { 0.45f, 1.12f, 6.7f } } });
	static const char *const upper[2] = { "ARML", "ARMR" }, *const fore[2] = { "FOREL", "FORER" };
	both(b, f, upper, "L UPPERARM", "R UPPERARM");
	b.tint = coat;
	limb(b, f.shoulder, f.elbow, kUp, { { -0.32f, 0.32f, 0.34f }, { -0.19f, 0.60f, 0.62f }, { 0.0f, 0.88f, 0.86f }, { 0.26f, 0.90f, 0.88f }, { 0.27f, 0.60f, 0.58f } });
	b.tint = dark; // dark rings round the sleeves
	limb(b, f.shoulder, f.elbow, kUp, { { 0.60f, 0.48f, 0.46f }, { 0.64f, 0.72f, 0.69f }, { 0.675f, 0.48f, 0.46f }  }, 8, false, false);
	both(b, f, fore, "L FOREARM", "R FOREARM", "L UPPERARM", "R UPPERARM");
	bend(b, f, (f.elbow + f.hand) * 0.5f, unit(f.hand - f.elbow), "L FOREARM", "R FOREARM", "L HAND", "R HAND");
	for (float at : { 0.24f, 0.78f })
		limb(b, f.elbow, f.hand, kUp, { { at, 0.36f, 0.36f }, { at + 0.04f, 0.61f - 0.16f * at, 0.61f - 0.14f * at }, { at + 0.08f, 0.34f, 0.34f }  }, 8, false, false);
	shawl(b, f, grey, 0.80f, 0.02f, 0.58f);
	b.block({ { { -1.42f, -0.74f, 11.4f }, { -1.42f, 0.74f, 11.4f }, { -1.72f, 0.58f, 11.4f }, { -1.72f, -0.58f, 11.4f } }, { { -1.16f, -0.12f, 9.2f }, { -1.16f, 0.12f, 9.2f }, { -1.42f, 0.12f, 9.2f }, { -1.42f, -0.12f, 9.2f } } });
	head(b, f, kPaleSkin);
	b.tint = dark;
	b.skin({ round(f, -0.42f, 0.64f, 0.62f, 0.10f), round(f, -0.20f, 0.84f, 0.74f, 0.08f), round(f, 0.44f, 0.98f, 0.77f, 0.04f), round(f, 0.54f, 0.78f, 0.62f, 0.02f) }, true, true, 1.0f);
	veil(b, f, grey, { 1.24f, -0.10f, -0.55f, 0.13f, 1.10f, 0.22f });
	b.fit = nullptr;
	part(b, "GUN", "BONE-GUN");
	b.origin = { -0.72f, -12.50f, 5.78f };
	carbine(b, 5.6f, false);
}
void partisanWoman(Builder &b)
{
	const Frame f = { "UIPRTSN3", 7.93f, { -0.58f, 0.0f, 11.99f }, { -0.54f, 0.0f, 12.50f }, { -0.56f, 1.66f, 11.74f }, { -0.35f, 4.12f, 11.52f }, { 0.13f, 6.16f, 11.36f }, { -0.35f, 0.71f, 7.93f }, { -0.61f, 0.73f, 3.90f }, { -1.00f, 0.75f, 0.77f } };
	const Tint grey = faded(woven(0.44f, 0.43f, 0.43f), 0.38f, 0.37f, 0.37f), rust = faded(woven(0.365f, 0.150f, 0.095f), 0.30f, 0.115f, 0.07f, 0.18f), gold = leather(0.54f, 0.38f, 0.075f), brown = leather(0.155f, 0.125f, 0.105f);
	Clothes c = { grey, woven(0.135f, 0.115f, 0.10f), brown, kPaleSkin };
	boots(c, 3.4f);
	c.hands = gold;
	c.stout = 0.98f;
	c.skirted = true;
	c.jacket = true;
	figure(b, f, c, { 0.86f, 0.94f, 0.80f, 1.02f, 0.90f, 0.24f });
	tails(b, f, rust, 3.95f, 0.16f, 0.95f);
	hangsFrom(b, f, kTeamCloth, f.pelvis + 0.92f, 6.45f, 0.18f, 0.0f, 0.15f);
	onTrunk(b, f, "TUNIC");
	b.tint = kTeamCloth;
	trunk(b, f, { { 8.35f, 0.92f, 1.22f }, { 8.4f, 1.02f, 1.32f }, { 8.95f, 0.96f, 1.24f }, { 10.05f, 1.06f, 1.38f }, { 10.85f, 1.14f, 1.60f }, { 11.46f, 1.04f, 1.66f }, { 11.90f, 0.78f, 1.20f }, { 12.05f, 0.58f, 0.70f } }, 1.0f);
	belt(b, f, gold, 1.02f);
	pouch(b, f, -75.0f, 7.3f, 8.5f, 0.95f, 0.42f, 1.12f, brown);
	static const char *const upper[2] = { "ARML", "ARMR" }, *const fore[2] = { "FOREL", "FORER" };
	both(b, f, upper, "L UPPERARM", "R UPPERARM");
	b.tint = kTeamCloth;
	limb(b, f.shoulder, f.elbow, kUp, { { -0.32f, 0.32f, 0.34f }, { -0.19f, 0.62f, 0.64f }, { 0.0f, 0.94f, 0.92f }, { 0.34f, 0.96f, 0.94f }, { 0.35f, 0.60f, 0.58f } });
	both(b, f, fore, "L FOREARM", "R FOREARM", "L UPPERARM", "R UPPERARM");
	bend(b, f, (f.elbow + f.hand) * 0.5f, unit(f.hand - f.elbow), "L FOREARM", "R FOREARM", "L HAND", "R HAND");
	b.tint = gold;
	limb(b, f.elbow, f.hand, kUp, { { 0.62f, 0.40f, 0.42f }, { 0.625f, 0.64f, 0.64f }, { 0.96f, 0.46f, 0.48f }, { 0.97f, 0.34f, 0.36f }  }, 8, false, false);
	shawl(b, f, kTeamCloth, 0.62f, -0.02f, 0.30f);
	head(b, f, kPaleSkin);
	lips(b, f, { 0.48f, 0.09f, 0.08f, 0.5f });
	veil(b, f, faded(kBrownHair, 0.16f, 0.10f, 0.06f), { 1.12f, -0.30f, -1.95f, 0.07f, 1.24f });
	b.fit = nullptr;
	part(b, "GUN", "BONE-GUN");
	b.origin = { 1.32f, -12.50f, 5.70f };
	carbine(b, 5.3f, false);
}

// Animals: a skin drawn over many joints. A rib is a ring between its upper and its lower (or its
// front and its back) edge, so far out to each side, on one of the joints in turn; paint: what is
// between it and the next.
struct Rib { V3 top, low; float wide; int joint; int paint; };
Ring ringOf(const Rib &r, int n, float power = 2.25f)
{
	const V3 c = (r.top + r.low) * 0.5f, up = (r.top - r.low) * 0.5f;
	Ring ring;
	for (int i = 0; i < n; ++i)
	{
		const float t = 6.2831853f * static_cast<float>(i) / static_cast<float>(n), x = std::cos(t), y = std::sin(t);
		ring.push_back(c + up * std::copysign(std::pow(std::fabs(x), 2.0f / power), x) + kLeft * (std::copysign(std::pow(std::fabs(y), 2.0f / power), y) * r.wide));
	}
	return ring;
}
using Extra = std::function<void(int, const std::vector<Ring> &)>;
// Each part bends between two joints and shares its last ring with the next one. more: draws what
// lies on the skin of each part (0: the one of the first two joints), from its rings.
void flesh(Builder &b, const char *const *names, const std::vector<std::string> &joints, const std::vector<Rib> &ribs, const std::vector<Tint> &paints, int n, const Extra &more = nullptr)
{
	auto across = [&](const Rib &r) { return unit(cross(kLeft, r.top - r.low)); };
	auto placed = [&](V3 p) { return b.bent(p); };
	size_t from = 0;
	for (int k = 0; from + 1u < ribs.size(); ++k)
	{
		const int joint = ribs[from].joint;
		size_t last = from, to = from;
		while (last + 1u < ribs.size() && ribs[last + 1u].joint == joint)
			++last;
		to = last;
		while (to + 1u < ribs.size() && ribs[to + 1u].joint == joint + 1)
			++to;
		part(b, names[k], joints[static_cast<size_t>(joint)]);
		if (std::string_view(names[k]).substr(0, 3) == "LEG")
			b.variant = 6; // it swings out from under the body, which would show its shade
		if (to > last)
		{
			const V3 a = (ribs[last].top + ribs[last].low) * 0.5f, c = (ribs[last + 1u].top + ribs[last + 1u].low) * 0.5f, at = (a + c) * 0.5f;
			V3 way = across(ribs[last]) + across(ribs[last + 1u]);
			if (dot(way, c - a) < 0.0f)
				way = way * -1.0f;
			b.bends(joints[static_cast<size_t>(joint + 1)], placed(at), unit(placed(at + unit(way) * 0.1f) - placed(at)));
		}
		std::vector<Ring> rings;
		for (size_t i = from; i <= to; ++i)
			rings.push_back(ringOf(ribs[i], n));
		for (size_t i = from; i < to;)
		{
			size_t j = i + 1u;
			while (j < to && ribs[j].paint == ribs[i].paint)
				++j;
			b.tint = paints[static_cast<size_t>(ribs[i].paint)];
			b.skin(std::vector<Ring>(rings.begin() + static_cast<long>(i - from), rings.begin() + static_cast<long>(j - from + 1u)), i == 0u, j + 1u == ribs.size(), 1.3f);
			i = j;
		}
		if (more)
			more(k, rings);
		from = to;
	}
}
// Where the parts of a skin meet they are lit alike, so that no seam shows.
void weld(Builder &b, size_t from)
{
	std::vector<Vertex *> all;
	for (size_t i = from; i < b.parts.size(); ++i)
		for (Vertex &v : b.parts[i].vertices)
			all.push_back(&v);
	auto key = [](const Vertex *v, int k) { return std::lround(v->position[k] * 500.0f); };
	auto less = [&](const Vertex *x, const Vertex *y) { return std::make_tuple(key(x, 0), key(x, 1), key(x, 2)) < std::make_tuple(key(y, 0), key(y, 1), key(y, 2)); };
	std::sort(all.begin(), all.end(), less);
	for (size_t i = 0; i < all.size();)
	{
		size_t j = i + 1u;
		while (j < all.size() && !less(all[i], all[j]))
			++j;
		std::vector<V3> now;
		for (size_t p = i; p < j; ++p)
		{
			V3 sum = {};
			const V3 own = { all[p]->normal[0], all[p]->normal[1], all[p]->normal[2] };
			for (size_t q = i; q < j; ++q)
			{
				const V3 other = { all[q]->normal[0], all[q]->normal[1], all[q]->normal[2] };
				if (dot(own, other) > 0.55f)
					sum = sum + other;
			}
			now.push_back(unit(sum));
		}
		for (size_t p = i; p < j; ++p)
		{
			const V3 v = now[p - i];
			all[p]->normal[0] = v.x; all[p]->normal[1] = v.y; all[p]->normal[2] = v.z;
		}
		i = j;
	}
}
// A leg from its first joint to the hoof. Each place: between which joints and how far on, how thick
// to the front, to the back, to the sides. sock: the paint from that place on.
struct Shank { int joint; float at, front, back, side; };
void leg(Builder &b, const char *const names[3], const std::vector<std::string> &joints, const V3 (&j)[4], const std::vector<Shank> &shanks, float hoof, const std::vector<Tint> &paints, size_t sock)
{
	const V3 ground = { j[3].x + hoof * 0.55f, j[3].y, 0.0f };
	std::vector<Rib> ribs;
	for (size_t i = 0; i < shanks.size(); ++i)
	{
		const Shank &s = shanks[i];
		const V3 a = j[s.joint], c = s.joint < 3 ? j[s.joint + 1] : ground, before = s.joint > 0 ? a - j[s.joint - 1] : c - a, after = s.joint < 2 ? j[s.joint + 2] - c : c - a;
		V3 way = unit(c - a);
		way = unit(way + (s.at < 0.3f ? unit(before) : s.at > 0.7f ? unit(after) : way) * 0.7f);
		way.y = 0.0f;
		const V3 fore = unit(cross(kLeft, way) * -1.0f), at = a + (c - a) * s.at, f = fore.x < 0.0f ? fore * -1.0f : fore;
		ribs.push_back({ at + f * s.front, at - f * s.back, s.side, s.joint, i >= sock ? 1 : 0 });
	}
	flesh(b, names, joints, ribs, paints, 8);
	b.tint = paints[2];
	auto ring = [&](float z, float front, float back, float w) { return ringOf({ { ground.x + front, j[3].y, z }, { ground.x - back, j[3].y, z }, w, 0, 0 }, 8, 2.6f); };
	b.skin({ ring(hoof * 0.62f, hoof * 0.42f, hoof * 0.72f, hoof * 0.50f), ring(0.0f, hoof * 0.78f, hoof * 0.66f, hoof * 0.60f) }, true, true, 0.8f);
}
// A tapering thing through places: a horn, a tail.
void tapering(Builder &b, const std::vector<V3> &at, const std::vector<float> &r, int n = 6)
{
	std::vector<Ring> rings;
	for (size_t i = 0; i < at.size(); ++i)
		rings.push_back(hoop(at[i], at[std::min(i + 1u, at.size() - 1u)] - at[i ? i - 1u : 0u], kUp, r[i], r[i], n, 2.0f));
	b.skin(rings, true, true, 1.3f);
}
// A patch over the top of a skin, so far down to each side (0.25: half way) at places along its rings.
void cape(Builder &b, const std::vector<Ring> &rings, const Line &places, float out)
{
	std::vector<Ring> strips;
	const float n = static_cast<float>(rings[0].size());
	for (P2 place : places)
	{
		const size_t i = std::min(static_cast<size_t>(place.x), rings.size() - 2u);
		const float t = place.x - static_cast<float>(i);
		Ring over, under;
		for (int k = -5; k <= 5; ++k) // every corner of the skin on the way
		{
			const float a = std::clamp(static_cast<float>(k) / n, -place.y, place.y), q = (a - std::floor(a)) * n;
			const size_t j = static_cast<size_t>(q) % rings[0].size(), m = (j + 1u) % rings[0].size();
			auto on = [&](const Ring &r) { return r[j] + (r[m] - r[j]) * (q - std::floor(q)); };
			const V3 at = on(rings[i]) + (on(rings[i + 1u]) - on(rings[i])) * t, away = { 0.0f, std::sin(6.2831853f * a), std::cos(6.2831853f * a) };
			over.push_back(at + away * out);
			under.insert(under.begin(), at - away * 0.08f);
		}
		over.insert(over.end(), under.begin(), under.end());
		strips.push_back(over);
	}
	b.skin(strips, true, true, 0.9f);
}
// A strap all the way round a skin.
void girdle(Builder &b, const std::vector<Ring> &rings, float r0, float r1, float out)
{
	auto at = [&](float r, float by) {
		const size_t i = std::min(static_cast<size_t>(r), rings.size() - 2u);
		const float t = r - static_cast<float>(i);
		Ring ring;
		V3 middle = {};
		for (size_t k = 0; k < rings[i].size(); ++k)
		{
			ring.push_back(rings[i][k] + (rings[i + 1u][k] - rings[i][k]) * t);
			middle = middle + ring.back() * (1.0f / static_cast<float>(rings[i].size()));
		}
		for (V3 &p : ring)
			p = p + unit(p - middle) * by;
		return ring;
	};
	b.skin({ at(r0, -0.05f), at(r0, out), at(r1, out), at(r1, -0.05f) }, false, false, 0.7f);
}
const Tint kDarkHoof = { 0.060f, 0.052f, 0.048f, 0.6f };
Tint hide(float r, float g, float b, float r2, float g2, float b2, float size = 0.45f) { return { r, g, b, 0.80f, 0.0f, Bare, r2, g2, b2, size }; }

// The ox: a hump, a black cape over the shoulders, a white face. Two of the game's skeletons.
struct OxBones { std::string pelvis, spine, middle, shoulders, neck, head, tail[3], leg[4][4]; V3 joint[4][4], tailAt[4]; float size; };
void ox(Builder &b, const OxBones &o)
{
	const Tint coat = hide(0.445f, 0.312f, 0.245f, 0.42f, 0.287f, 0.221f, 0.16f), black = hide(0.052f, 0.050f, 0.044f, 0.075f, 0.065f, 0.052f, 0.2f), white = hide(0.60f, 0.565f, 0.52f, 0.50f, 0.43f, 0.38f, 0.25f), nose = { 0.36f, 0.27f, 0.245f, 0.45f };
	const std::vector<Tint> paints = { coat, black, white, nose };
	static const char *const names[5] = { "RUMP", "BACK", "SHOULDERS", "OXNECK", "OXHEAD" };
	static const std::vector<Rib> ribs = {
		{ { -6.85f, 0.0f, 8.25f }, { -7.15f, 0.0f, 6.6f }, 0.85f, 0, 0 }, { { -6.35f, 0.0f, 8.75f }, { -7.05f, 0.0f, 5.5f }, 1.65f, 0, 0 }, { { -5.2f, 0.0f, 9.15f }, { -5.8f, 0.0f, 4.6f }, 2.30f, 0, 0 }, { { -4.0f, 0.0f, 9.3f }, { -4.2f, 0.0f, 4.0f }, 2.28f, 0, 0 },
		{ { -2.6f, 0.0f, 9.0f }, { -2.8f, 0.0f, 3.65f }, 2.12f, 1, 0 }, { { -1.2f, 0.0f, 8.85f }, { -1.2f, 0.0f, 3.35f }, 2.22f, 2, 0 }, { { 0.6f, 0.0f, 9.25f }, { 0.6f, 0.0f, 3.2f }, 2.40f, 2, 0 },
		{ { 1.8f, 0.0f, 10.0f }, { 2.1f, 0.0f, 3.2f }, 2.48f, 3, 0 }, { { 2.75f, 0.0f, 10.45f }, { 3.3f, 0.0f, 3.7f }, 2.35f, 3, 0 }, { { 3.7f, 0.0f, 10.1f }, { 4.7f, 0.0f, 4.6f }, 1.88f, 3, 0 },
		{ { 4.35f, 0.0f, 9.7f }, { 5.6f, 0.0f, 5.75f }, 1.32f, 4, 1 }, { { 4.95f, 0.0f, 9.85f }, { 6.0f, 0.0f, 6.6f }, 1.02f, 4, 1 },
		{ { 5.9f, 0.0f, 10.2f }, { 6.5f, 0.0f, 6.5f }, 0.96f, 5, 2 }, { { 6.75f, 0.0f, 9.55f }, { 7.25f, 0.0f, 6.25f }, 0.92f, 5, 2 }, { { 7.75f, 0.0f, 8.35f }, { 8.0f, 0.0f, 6.15f }, 0.68f, 5, 2 }, { { 8.55f, 0.0f, 7.5f }, { 8.4f, 0.0f, 6.2f }, 0.60f, 5, 3 }, { { 8.95f, 0.0f, 7.1f }, { 8.65f, 0.0f, 6.4f }, 0.46f, 5, 3 },
	};
	flesh(b, names, { o.pelvis, o.spine, o.middle, o.shoulders, o.neck, o.head }, ribs, paints, 14, [&](int k, const std::vector<Ring> &rings) {
		b.tint = black;
		if (k == 2) // the cape, in a point down each side
			cape(b, rings, { { 0.0f, 0.015f }, { 0.45f, 0.085f }, { 1.0f, 0.15f }, { 1.5f, 0.21f }, { 2.0f, 0.29f }, { 2.4f, 0.21f }, { 3.0f, 0.165f } }, 0.05f);
		else if (k == 3)
			cape(b, rings, { { 0.0f, 0.165f }, { 1.0f, 0.13f } }, 0.05f);
	});
	part(b, "OXFACE", o.head);
	for (float s : { -1.0f, 1.0f })
	{
		b.tint = black; // round the eye, the cheek
		b.skin({ hoop({ 6.65f, s * 0.70f, 8.55f }, { 0.35f, s, 0.25f }, kUp, 0.62f, 0.50f, 8), hoop({ 6.80f, s * 0.86f, 8.58f }, { 0.35f, s, 0.25f }, kUp, 0.46f, 0.36f, 8) }, false, true, 0.6f);
		b.skin({ hoop({ 6.35f, s * 0.60f, 7.35f }, { 0.1f, s, -0.1f }, kUp, 0.85f, 0.62f, 8), hoop({ 6.45f, s * 0.94f, 7.45f }, { 0.1f, s, -0.1f }, kUp, 0.62f, 0.42f, 8) }, false, true, 0.6f);
		b.tint = { 0.10f, 0.06f, 0.04f, 0.10f };
		b.skin({ hoop({ 6.85f, s * 0.80f, 8.66f }, { 0.35f, s, 0.2f }, kUp, 0.19f, 0.21f, 6), hoop({ 6.90f, s * 0.96f, 8.68f }, { 0.35f, s, 0.2f }, kUp, 0.10f, 0.12f, 6) }, false, true, 1.3f);
		b.tint = kBlack; // a nostril
		b.plaque({ 8.86f, s * 0.24f, 6.98f }, unit(V3{ -0.1f, 1.0f, 0.0f }), unit(V3{ -0.35f, 0.0f, 1.0f }), 0.16f, 0.22f, 0.05f);
		b.tint = { 0.50f, 0.32f, 0.12f, 0.45f, 0.0f, Bare, 0.33f, 0.19f, 0.07f, 0.12f }; // horns
		tapering(b, { { 6.15f, s * 0.45f, 9.75f }, { 6.65f, s * 1.10f, 9.85f }, { 7.45f, s * 1.75f, 9.85f }, { 8.05f, s * 2.20f, 10.20f }, { 8.40f, s * 2.45f, 10.75f } }, { 0.36f, 0.34f, 0.27f, 0.17f, 0.04f });
		b.tint = black; // ears, hanging out
		b.block({ { { 5.75f, s * 0.80f, 9.25f }, { 6.20f, s * 0.80f, 9.35f }, { 6.05f, s * 0.80f, 8.95f } }, { { 5.45f, s * 1.45f, 9.20f }, { 6.05f, s * 1.45f, 9.25f }, { 5.85f, s * 1.40f, 8.72f } }, { { 5.45f, s * 2.10f, 8.85f }, { 5.65f, s * 2.10f, 8.85f }, { 5.55f, s * 2.05f, 8.75f } } });
	}
	const std::function<V3(V3)> fit = b.fit;
	b.fit = nullptr;
	const float k = o.size;
	const std::vector<Tint> legs = { coat, hide(0.375f, 0.24f, 0.17f, 0.35f, 0.22f, 0.155f, 0.10f), kDarkHoof };
	static const char *const parts[4][3] = { { "LEGFLA", "LEGFLB", "LEGFLC" }, { "LEGFRA", "LEGFRB", "LEGFRC" }, { "LEGBLA", "LEGBLB", "LEGBLC" }, { "LEGBRA", "LEGBRB", "LEGBRC" } };
	for (int i = 0; i < 4; ++i)
	{
		const std::vector<std::string> joints(o.leg[i], o.leg[i] + 4);
		std::vector<Shank> shanks = i < 2 ? std::vector<Shank>{ { 0, -0.25f, 0.65f, 0.7f, 0.60f }, { 0, 0.35f, 0.92f, 0.92f, 0.84f }, { 0, 0.78f, 0.86f, 0.86f, 0.78f }, { 1, 0.15f, 0.70f, 0.70f, 0.62f }, { 1, 0.75f, 0.48f, 0.50f, 0.45f }, { 2, 0.10f, 0.46f, 0.44f, 0.44f }, { 2, 0.65f, 0.36f, 0.40f, 0.36f }, { 3, 0.15f, 0.42f, 0.46f, 0.42f }, { 3, 0.60f, 0.40f, 0.50f, 0.40f } }
			: std::vector<Shank>{ { 0, -0.1f, 0.9f, 0.8f, 0.85f }, { 0, 0.42f, 1.42f, 1.30f, 1.14f }, { 0, 0.85f, 1.10f, 1.10f, 0.82f }, { 1, 0.30f, 0.80f, 0.82f, 0.58f }, { 1, 0.80f, 0.52f, 0.55f, 0.44f }, { 2, 0.15f, 0.44f, 0.46f, 0.40f }, { 2, 0.70f, 0.36f, 0.38f, 0.35f }, { 3, 0.15f, 0.42f, 0.44f, 0.42f }, { 3, 0.60f, 0.40f, 0.50f, 0.40f } };
		for (Shank &s : shanks)
			s.front *= k, s.back *= k, s.side *= k;
		leg(b, parts[i], joints, o.joint[i], shanks, 0.82f * k, legs, 5u);
	}
	static const char *const tail[2] = { "TAILA", "TAILB" };
	const V3 *t = o.tailAt;
	auto rib = [&](V3 p, float r, int joint, int paint) { return Rib{ p + V3{ 0.7f, 0.0f, 0.3f } * (r * k), p - V3{ 0.7f, 0.0f, 0.3f } * (r * k), r * k, joint, paint }; };
	flesh(b, tail, { o.tail[0], o.tail[1], o.tail[2] }, { rib(t[0] + V3{ 0.35f * k, 0.0f, 0.5f * k }, 0.34f, 0, 0), rib(t[0] + (t[1] - t[0]) * 0.7f, 0.22f, 0, 0), rib(t[1] + (t[2] - t[1]) * 0.2f, 0.17f, 1, 0), rib(t[1] + (t[2] - t[1]) * 0.85f, 0.14f, 1, 0), rib(t[2] + (t[3] - t[2]) * 0.15f, 0.16f, 2, 1), rib(t[2] + (t[3] - t[2]) * 0.55f, 0.36f, 2, 1), rib(t[3], 0.06f, 2, 1) }, { coat, black }, 6);
	b.fit = fit;
}
void loneOx(Builder &b)
{
	b.metre = 0.14f;
	b.plates = 9.0f;
	const OxBones o = { "CVOX PELVIS", "CVOX SPINE", "CVOX SPINE1", "CVOX SPINE2", "CVOX NECK", "CVOX HEAD", { "CVOX TAIL", "CVOX TAIL1", "CVOX TAIL2" },
		{ { "CVOX L CLAVICLE", "CVOX L UPPERARM", "CVOX L FOREARM", "CVOX L HAND" }, { "CVOX R CLAVICLE", "CVOX R UPPERARM", "CVOX R FOREARM", "CVOX R HAND" }, { "CVOX L THIGH", "CVOX L CALF", "CVOX L HORSELIN", "CVOX L FOOT" }, { "CVOX R THIGH", "CVOX R CALF", "CVOX R HORSELIN", "CVOX R FOOT" } },
		{ { { 3.02f, 1.13f, 5.58f }, { 2.94f, 1.13f, 3.92f }, { 3.20f, 1.17f, 2.06f }, { 3.19f, 1.19f, 0.87f } }, { { 3.02f, -1.13f, 5.58f }, { 2.94f, -1.13f, 3.92f }, { 3.20f, -1.17f, 2.06f }, { 3.19f, -1.19f, 0.87f } }, { { -5.66f, 1.05f, 6.12f }, { -5.93f, 1.05f, 3.59f }, { -6.89f, 1.05f, 2.12f }, { -6.61f, 1.05f, 0.79f } }, { { -5.66f, -1.05f, 6.12f }, { -5.93f, -1.05f, 3.59f }, { -6.89f, -1.05f, 2.12f }, { -6.61f, -1.05f, 0.79f } } },
		{ { -6.35f, 0.0f, 7.80f }, { -7.40f, 0.0f, 6.67f }, { -7.85f, 0.0f, 4.94f }, { -9.06f, 0.0f, 2.49f } }, 1.0f };
	ox(b, o);
	weld(b, 0u);
}
// The same before a wooden plough: a yoke on its neck, ropes to the beam.
void ploughOx(Builder &b)
{
	b.metre = 0.14f;
	b.plates = 9.0f;
	b.fit = [](V3 p) { return V3{ p.x * 0.80f + 11.25f, p.y * 0.79f, p.z * 0.78f }; };
	const OxBones o = { "CVOXPL BK PLVIS", "CVOXPL SPINE BK", "CVOXPL SPINE MD", "CVOXPL SPINE FR", "CVOXPL NECK", "CVOXPL HEAD", { "CVOXPL TAIL01", "CVOXPL TAIL02", "CVOXPL TAIL03" },
		{ { "CVOXPL FR L HIP", "CVOXPL FR L THI", "CVOXPL FR L ANK", "CVOXPL FR L HOF" }, { "CVOXPL FR R HIP", "CVOXPL FR R THI", "CVOXPL FR R ANK", "CVOXPL FR R HOF" }, { "CVOXPL BK L HIP", "CVOXPL BK L THI", "CVOXPL BK L ANK", "CVOXPL BK L HOF" }, { "CVOXPL BK R HIP", "CVOXPL BK R THI", "CVOXPL BK R ANK", "CVOXPL BK R HOF" } },
		{ { { 14.1f, 0.95f, 5.2f }, { 14.03f, 1.02f, 3.8f }, { 13.98f, 1.02f, 2.27f }, { 13.83f, 1.02f, 1.0f } }, { { 14.1f, -0.9f, 5.2f }, { 14.17f, -0.9f, 3.76f }, { 14.87f, -0.9f, 2.13f }, { 15.23f, -0.9f, 1.0f } }, { { 6.55f, 0.88f, 5.7f }, { 6.6f, 0.95f, 4.1f }, { 5.25f, 0.98f, 2.40f }, { 5.70f, 1.0f, 1.07f } }, { { 6.5f, -0.88f, 5.7f }, { 6.05f, -0.95f, 4.1f }, { 3.95f, -0.86f, 2.46f }, { 3.92f, -0.86f, 1.06f } } },
		{ { 5.95f, 0.0f, 6.55f }, { 4.45f, -0.25f, 6.0f }, { 3.75f, -0.5f, 4.70f }, { 3.35f, 0.1f, 2.6f } }, 0.79f };
	ox(b, o);
	weld(b, 0u);
	b.fit = nullptr;
	const Tint oak = { 0.27f, 0.165f, 0.095f, 0.82f, 0.0f, Wood }, pale = { 0.37f, 0.25f, 0.17f, 0.8f, 0.0f, Wood };
	part(b, "YOKE", "CVOXPL SPINE FR");
	b.tint = oak;
	b.block({ { { 14.35f, -2.25f, 7.75f }, { 14.75f, -2.25f, 7.75f }, { 14.75f, -2.25f, 8.1f }, { 14.35f, -2.25f, 8.1f } }, { { 14.30f, -0.9f, 7.95f }, { 14.80f, -0.9f, 7.95f }, { 14.80f, -0.9f, 8.45f }, { 14.30f, -0.9f, 8.45f } }, { { 14.30f, 0.9f, 7.95f }, { 14.80f, 0.9f, 7.95f }, { 14.80f, 0.9f, 8.45f }, { 14.30f, 0.9f, 8.45f } }, { { 14.35f, 2.25f, 7.75f }, { 14.75f, 2.25f, 7.75f }, { 14.75f, 2.25f, 8.1f }, { 14.35f, 2.25f, 8.1f } } });
	b.tint = kRope; // round the neck, below
	b.skin({ ringOf({ { 14.45f, 0.0f, 8.15f }, { 15.55f, 0.0f, 4.45f }, 1.45f, 0, 0 }, 12), ringOf({ { 14.68f, 0.0f, 8.15f }, { 15.78f, 0.0f, 4.55f }, 1.40f, 0, 0 }, 12) }, false, false, 1.0f);
	static const char *const ropes[2] = { "ROPEL", "ROPER" };
	for (int i = 0; i < 2; ++i)
	{
		const float s = i ? -1.0f : 1.0f;
		part(b, ropes[i], "CVOXPL_MAINRT");
		b.bends("CVOXPL SPINE MD", { 6.5f, 0.0f, 0.0f }, { 1.0f, 0.0f, 0.0f });
		b.tint = kRope;
		tapering(b, { { 3.0f, 0.18f * s, 3.75f }, { 6.0f, 1.95f * s, 5.2f }, { 10.0f, 2.02f * s, 6.4f }, { 14.5f, 2.05f * s, 7.9f } }, { 0.09f, 0.09f, 0.09f, 0.09f }, 5);
	}
	part(b, "PLOUGH", "CVOXPL_MAINRT");
	b.tint = oak; // the beam, thickest over the post
	std::vector<Ring> beam;
	for (V3 p : { V3{ 3.1f, 0.24f, 3.62f }, V3{ -1.0f, 0.30f, 3.70f }, V3{ -4.0f, 0.40f, 3.80f }, V3{ -5.7f, 0.44f, 3.86f }, V3{ -7.5f, 0.38f, 3.80f }, V3{ -9.9f, 0.24f, 3.70f } })
	{
		const float up = p.y * 0.95f;
		beam.push_back({ { p.x, -p.y, p.z - up }, { p.x, p.y, p.z - up }, { p.x, p.y * 1.0f, p.z + up * 0.5f }, { p.x, p.y * 0.5f, p.z + up }, { p.x, -p.y * 0.5f, p.z + up }, { p.x, -p.y, p.z + up * 0.5f } });
	}
	b.block(beam);
	b.tint = kIron;
	b.box(2.82f, 3.28f, -0.32f, 0.32f, 3.05f, 3.98f, 0.05f);
	b.rod({ 3.28f, 0.0f, 3.6f }, { 3.62f, 0.0f, 3.6f }, 0.12f, 6);
	for (float x : { -5.0f, -6.45f })
		b.box(x - 0.14f, x + 0.14f, -0.48f, 0.48f, 3.36f, 4.30f, 0.03f);
	b.tint = pale;
	b.box(-5.98f, -5.46f, -0.26f, 0.26f, 1.2f, 3.6f, 0.05f);
	b.tint = kSteel; // the share
	b.block({ { { -6.4f, -0.30f, 1.55f }, { -6.4f, 0.30f, 1.55f }, { -6.4f, 0.0f, 0.4f } }, { { -5.2f, -0.55f, 1.95f }, { -5.2f, 0.55f, 1.95f }, { -5.2f, 0.0f, 0.4f } }, { { -3.4f, -0.05f, 0.95f }, { -3.4f, 0.05f, 0.95f }, { -3.4f, 0.0f, 0.75f } } });
	for (float s : { -1.0f, 1.0f })
	{
		b.tint = pale; // the rails and the grips
		b.block({ hoop({ -7.0f, 0.92f * s, 1.15f }, { -5.8f, 0.0f, 4.0f }, kUp, 0.19f, 0.17f, 4), hoop({ -12.7f, 1.02f * s, 5.02f }, { -5.8f, 0.0f, 4.0f }, kUp, 0.19f, 0.17f, 4) });
		b.tint = oak;
		tapering(b, { { -12.4f, 1.02f * s, 4.75f }, { -13.3f, 1.02f * s, 5.45f }, { -14.3f, 1.02f * s, 5.52f }, { -15.2f, 1.02f * s, 4.95f } }, { 0.24f, 0.30f, 0.25f, 0.18f }, 6);
	}
	b.tint = pale;
	for (float t : { 0.18f, 0.40f, 0.62f, 0.84f })
		b.rod({ -7.0f - 5.7f * t, -0.95f, 1.15f + 3.87f * t }, { -7.0f - 5.7f * t, 0.95f, 1.15f + 3.87f * t }, 0.11f, 5);
	b.tint = { 0.170f, 0.090f, 0.050f, 0.95f, 0.0f, Bare, 0.13f, 0.068f, 0.036f, 0.12f }; // the earth it turns over
	auto heap = [&](float z, float r) {
		Ring g;
		for (int i = 0; i < 12; ++i)
		{
			const float a = 0.5235988f * static_cast<float>(i), q = r * (1.0f + 0.12f * std::sin(static_cast<float>(i) * 2.4f + z * 2.0f));
			g.push_back({ -5.8f + 2.3f * q * std::cos(a), 2.0f * q * std::sin(a), z });
		}
		return g;
	};
	b.skin({ heap(0.0f, 1.0f), heap(0.45f, 0.86f), heap(1.1f, 0.58f), heap(1.65f, 0.28f) }, false, true, 1.0f);
	b.tint = { 0.40f, 0.34f, 0.09f, 0.95f };
	for (int i = 0; i < 16; ++i) // stubble in it
	{
		const float a = 0.39f * static_cast<float>(i) + 0.2f, r = 0.80f + 0.16f * static_cast<float>(i % 3), z = 0.55f - 0.30f * static_cast<float>(i % 3);
		const V3 at = { -5.8f + 2.2f * r * std::cos(a), 1.9f * r * std::sin(a), std::max(z, 0.02f) }, to = at + V3{ 0.42f * std::cos(a), 0.42f * std::sin(a), 0.50f }, w = { -0.09f * std::sin(a), 0.09f * std::cos(a), 0.0f };
		b.block({ { at - w, at + w, at + V3{ 0.0f, 0.0f, 0.12f } }, { to - w * 0.3f, to + w * 0.3f, to + V3{ 0.0f, 0.0f, 0.04f } } });
	}
}

// A chestnut horse with white socks before a two-wheeled cart.
void horse(Builder &b)
{
	const Tint coat = hide(0.33f, 0.135f, 0.055f, 0.305f, 0.12f, 0.048f, 0.2f), dark = hide(0.062f, 0.042f, 0.036f, 0.09f, 0.05f, 0.036f, 0.2f), muzzle = hide(0.155f, 0.090f, 0.066f, 0.11f, 0.065f, 0.05f, 0.2f), white = hide(0.64f, 0.62f, 0.58f, 0.55f, 0.52f, 0.47f, 0.2f), bridle = leather(0.115f, 0.060f, 0.036f), harness = leather(0.215f, 0.120f, 0.070f);
	static const char *const names[6] = { "RUMP", "LOINS", "SADDLE", "WITHERS", "CREST", "HORSEHEAD" };
	static const std::vector<Rib> ribs = {
		{ { -2.72f, 0.0f, 9.75f }, { -2.98f, 0.0f, 8.0f }, 0.40f, 0, 0 }, { { -2.45f, 0.0f, 10.2f }, { -2.95f, 0.0f, 7.1f }, 0.98f, 0, 0 }, { { -1.6f, 0.0f, 10.65f }, { -2.2f, 0.0f, 6.9f }, 1.38f, 0, 0 }, { { -0.4f, 0.0f, 10.85f }, { -0.6f, 0.0f, 7.0f }, 1.46f, 0, 0 },
		{ { 1.0f, 0.0f, 10.6f }, { 0.7f, 0.0f, 6.35f }, 1.44f, 1, 0 }, { { 2.2f, 0.0f, 10.4f }, { 2.0f, 0.0f, 6.2f }, 1.50f, 2, 0 }, { { 3.5f, 0.0f, 10.36f }, { 3.6f, 0.0f, 6.2f }, 1.52f, 3, 0 }, { { 4.8f, 0.0f, 10.95f }, { 5.4f, 0.0f, 6.35f }, 1.42f, 3, 0 }, { { 5.45f, 0.0f, 11.3f }, { 6.9f, 0.0f, 7.2f }, 1.16f, 3, 0 },
		{ { 6.1f, 0.0f, 11.7f }, { 7.3f, 0.0f, 8.5f }, 0.84f, 4, 0 }, { { 7.1f, 0.0f, 12.15f }, { 8.05f, 0.0f, 9.6f }, 0.62f, 5, 0 }, { { 8.35f, 0.0f, 12.62f }, { 8.75f, 0.0f, 10.4f }, 0.52f, 5, 0 },
		{ { 9.55f, 0.0f, 12.88f }, { 9.15f, 0.0f, 10.35f }, 0.55f, 6, 0 }, { { 10.3f, 0.0f, 12.35f }, { 9.85f, 0.0f, 10.3f }, 0.58f, 6, 0 }, { { 11.1f, 0.0f, 11.2f }, { 10.55f, 0.0f, 9.75f }, 0.42f, 6, 0 }, { { 11.55f, 0.0f, 10.5f }, { 11.0f, 0.0f, 9.35f }, 0.42f, 6, 1 }, { { 11.8f, 0.0f, 9.95f }, { 11.4f, 0.0f, 9.1f }, 0.34f, 6, 1 },
	};
	const Tint blue = { 0.055f, 0.090f, 0.135f, 0.95f, 0.0f, Bare, 0.075f, 0.125f, 0.18f, 0.12f }, fringe = woven(0.34f, 0.38f, 0.42f);
	flesh(b, names, { "CVHRSE BK PLVIS", "CVHRSE SPINE BK", "CVHRSE SPINE MD", "CVHRSE SPINE FR", "CVHRSE NECK 01", "CVHRSE NECK 02", "CVHRSE HEAD" }, ribs, { coat, muzzle }, 12, [&](int k, const std::vector<Ring> &rings) {
		if (k == 1 || k == 2) // the blanket, a pale fringe round it, the girth
		{
			const float r0 = k == 1 ? 0.55f : 0.0f, r1 = k == 1 ? 1.0f : 2.15f;
			b.tint = fringe;
			b.over(rings, r0, r1, -0.275f, 0.275f, 0.05f);
			b.tint = blue;
			b.over(rings, k == 1 ? 0.66f : 0.0f, k == 1 ? 1.0f : 2.05f, -0.262f, 0.262f, 0.09f);
			if (k == 2)
			{
				b.tint = harness;
				girdle(b, rings, 1.42f, 1.60f, 0.15f);
			}
		}
		else if (k > 2 && k < 5) // the mane
		{
			b.tint = dark;
			b.over(rings, 0.0f, static_cast<float>(rings.size() - 1u), -0.075f, 0.055f, 0.10f);
		}
		else if (k == 5)
		{
			b.tint = dark;
			b.over(rings, 0.0f, 1.25f, -0.06f, 0.06f, 0.10f);
			b.tint = bridle;
			girdle(b, rings, 1.62f, 1.78f, 0.05f);
			girdle(b, rings, 3.1f, 3.32f, 0.05f);
			b.over(rings, 1.7f, 3.2f, 0.235f, 0.265f, 0.05f);
			b.over(rings, 1.7f, 3.2f, 0.735f, 0.765f, 0.05f);
		}
	});
	part(b, "HORSEFACE", "CVHRSE HEAD");
	for (float s : { -1.0f, 1.0f })
	{
		b.tint = { 0.045f, 0.028f, 0.022f, 0.08f };
		b.skin({ hoop({ 10.35f, s * 0.44f, 11.72f }, { 0.35f, s, 0.2f }, kUp, 0.17f, 0.20f, 6), hoop({ 10.40f, s * 0.60f, 11.74f }, { 0.35f, s, 0.2f }, kUp, 0.09f, 0.11f, 6) }, false, true, 1.3f);
		b.tint = kBlack;
		b.plaque({ 11.68f, s * 0.25f, 9.86f }, unit(V3{ -0.35f * s, 1.0f, 0.0f }), unit(V3{ -0.4f, 0.0f, 1.0f }), 0.12f, 0.24f, 0.05f);
		b.tint = kBrassy;
		b.plaque({ 11.08f, s * 0.46f, 9.95f }, s > 0.0f ? kOnLeft : kFore, kUp, 0.24f, 0.24f, 0.05f);
	}
	static const char *const ears[2] = { "EARL", "EARR" };
	for (int i = 0; i < 2; ++i)
	{
		const float s = i ? -1.0f : 1.0f;
		part(b, ears[i], i ? "CVHRSE EAR RIG" : "CVHRSE EAR LEF");
		b.tint = coat;
		b.block({ hoop({ 9.85f, 0.32f * s, 12.62f }, { 0.1f, 0.15f * s, 1.0f }, kFore, 0.16f, 0.17f, 5), hoop({ 9.90f, 0.40f * s, 13.05f }, { 0.1f, 0.15f * s, 1.0f }, kFore, 0.15f, 0.19f, 5), hoop({ 9.98f, 0.44f * s, 13.52f }, { 0.1f, 0.15f * s, 1.0f }, kFore, 0.02f, 0.03f, 5) });
	}
	const std::vector<Tint> front = { coat, white, { 0.40f, 0.34f, 0.27f, 0.6f } };
	static const char *const parts[4][3] = { { "LEGFLA", "LEGFLB", "LEGFLC" }, { "LEGFRA", "LEGFRB", "LEGFRC" }, { "LEGBLA", "LEGBLB", "LEGBLC" }, { "LEGBRA", "LEGBRB", "LEGBRC" } };
	for (int i = 0; i < 4; ++i)
	{
		const std::string who = std::string(i < 2 ? "CVHRSE FR " : "CVHRSE BK ") + (i & 1 ? "R " : "L ");
		const float y = i & 1 ? -0.72f : 0.72f;
		const V3 fore[4] = { { 6.05f, y, 7.6f }, { 5.72f, y, 5.91f }, { 5.38f, y, 3.19f }, { 5.47f, y, 1.03f } }, hind[4] = { { -1.55f, y, 8.2f }, { -1.15f, y, 5.75f }, { -2.88f, y, 3.52f }, { -2.78f, y, 1.03f } };
		leg(b, parts[i], { who + "HIP", who + "THI", who + "ANK", who + "HOF" }, i < 2 ? fore : hind, i < 2 ? std::vector<Shank>{ { 0, 0.0f, 0.55f, 0.7f, 0.50f }, { 0, 0.72f, 0.80f, 0.82f, 0.62f }, { 1, 0.12f, 0.58f, 0.60f, 0.46f }, { 1, 0.80f, 0.36f, 0.38f, 0.34f }, { 2, 0.06f, 0.36f, 0.33f, 0.33f }, { 2, 0.28f, 0.27f, 0.30f, 0.26f }, { 2, 0.85f, 0.27f, 0.32f, 0.27f }, { 3, 0.12f, 0.34f, 0.38f, 0.32f }, { 3, 0.62f, 0.34f, 0.42f, 0.32f } }
				: std::vector<Shank>{ { 0, 0.0f, 0.9f, 0.9f, 0.55f }, { 0, 0.45f, 1.30f, 1.33f, 0.74f }, { 0, 0.85f, 1.00f, 1.10f, 0.58f }, { 1, 0.30f, 0.66f, 0.72f, 0.46f }, { 1, 0.85f, 0.38f, 0.46f, 0.34f }, { 2, 0.10f, 0.35f, 0.40f, 0.32f }, { 2, 0.30f, 0.28f, 0.32f, 0.26f }, { 2, 0.85f, 0.28f, 0.33f, 0.27f }, { 3, 0.12f, 0.34f, 0.38f, 0.32f }, { 3, 0.62f, 0.34f, 0.42f, 0.32f } }, 0.78f, front, 5u);
	}
	static const char *const tail[1] = { "TAIL" };
	auto rib = [](V3 p, float r, int joint) { return Rib{ p + V3{ r, 0.0f, r * 0.35f }, p - V3{ r, 0.0f, r * 0.35f }, r * 0.85f, joint, 0 }; };
	flesh(b, tail, { "CVOXPL TAIL01", "CVOXPL TAIL02" }, { rib({ -2.45f, 0.0f, 9.95f }, 0.17f, 0), rib({ -3.0f, 0.0f, 9.3f }, 0.25f, 0), rib({ -3.25f, 0.0f, 8.0f }, 0.32f, 0), rib({ -3.42f, 0.0f, 6.7f }, 0.36f, 1), rib({ -3.62f, 0.0f, 5.5f }, 0.28f, 1), rib({ -3.75f, 0.0f, 4.7f }, 0.08f, 1) }, { dark }, 8);
	part(b, "HARNESS", "CVHRSE SPINE FR"); // round the breast
	b.tint = harness;
	for (float s : { -1.0f, 1.0f })
		strap(b, { { { 4.25f, 1.58f * s, 8.75f }, kLeft * s }, { { 5.6f, 1.46f * s, 8.25f }, kLeft * s }, { { 6.6f, 1.08f * s, 7.90f }, unit(V3{ 0.6f, s, 0.0f }) }, { { 7.12f, 0.50f * s, 7.75f }, unit(V3{ 1.0f, 0.5f * s, 0.0f }) }, { { 7.22f, 0.0f, 7.72f }, kFore } }, 0.46f, 0.10f);
}
void horseCart(Builder &b)
{
	b.metre = 0.14f;
	b.plates = 9.0f;
	horse(b);
	weld(b, 0u);
	const Tint plank = { 0.080f, 0.084f, 0.070f, 0.8f, 0.0f, Wood }, edge = { 0.050f, 0.052f, 0.045f, 0.75f, 0.0f, Wood }, board = { 0.36f, 0.20f, 0.085f, 0.85f, 0.0f, Wood }, spoke = { 0.44f, 0.31f, 0.125f, 0.7f, 0.0f, Wood }, red = { 0.34f, 0.055f, 0.045f, 0.6f }, petal = { 0.52f, 0.36f, 0.22f, 0.6f };
	static const char *const shafts[2] = { "SHAFTL", "SHAFTR" };
	for (int i = 0; i < 2; ++i)
	{
		const float s = i ? -1.0f : 1.0f;
		part(b, shafts[i], "CVHRSE_MAINRT");
		b.bends("CVHRSE SPINE FR", { 1.4f, 0.0f, 0.0f }, { 1.0f, 0.0f, 0.0f });
		b.tint = { 0.215f, 0.150f, 0.095f, 0.75f, 0.0f, Wood };
		auto cut = [&](V3 p, float r) { return Ring{ p + V3{ 0.0f, -r * 0.7f, -r }, p + V3{ 0.0f, r * 0.7f, -r }, p + V3{ 0.0f, r * 0.7f, r }, p + V3{ 0.0f, -r * 0.7f, r } }; };
		b.block({ cut({ 4.7f, 1.80f * s, 8.85f }, 0.16f), cut({ 2.0f, 1.95f * s, 8.35f }, 0.20f), cut({ -1.5f, 2.55f * s, 7.45f }, 0.22f), cut({ -5.2f, 3.35f * s, 6.35f }, 0.24f) });
		b.tint = kIron;
		b.box(4.08f, 4.40f, 1.80f * s - 0.18f, 1.80f * s + 0.18f, 8.55f, 9.0f);
	}
	part(b, "CART", "CVHRSE_MAINRT");
	b.tint = edge;
	b.box(-16.4f, -4.0f, -4.65f, 4.65f, 5.75f, 6.20f, 0.06f);
	b.tint = board; // the floor
	for (int i = 0; i < 6; ++i)
		b.box(-15.3f, -4.9f, -4.25f + 1.42f * i, -2.90f + 1.42f * i, 6.18f, 6.42f + 0.03f * static_cast<float>(i & 1));
	b.tint = plank;
	for (int row = 0; row < 3; ++row) // three planks on each side
	{
		const float z = 6.25f + 1.44f * static_cast<float>(row);
		for (float s : { -1.0f, 1.0f })
			b.box(-15.6f, -4.6f, s * 4.42f - 0.17f, s * 4.42f + 0.17f, z, z + 1.38f, 0.04f);
		b.box(-4.92f, -4.58f, -4.25f, 4.25f, z, z + 1.38f, 0.04f);
		b.box(-15.62f, -15.28f, -4.25f, 4.25f, z, z + 1.38f, 0.04f);
	}
	b.tint = edge;
	for (float s : { -1.0f, 1.0f })
	{
		b.box(-15.8f, -4.4f, s * 4.42f - 0.26f, s * 4.42f + 0.26f, 10.52f, 10.76f, 0.05f);
		for (float x : { -15.62f, -11.9f, -8.3f, -4.62f })
			b.box(x - 0.20f, x + 0.20f, s * 4.42f - 0.27f, s * 4.42f + 0.27f, 6.0f, 10.55f, 0.03f);
	}
	for (float x : { -4.75f, -15.45f })
		b.box(x - 0.26f, x + 0.26f, -4.2f, 4.2f, 10.52f, 10.76f, 0.05f);
	b.tint = kSteel; // bolts
	for (float s : { -1.0f, 1.0f })
		for (float x : { -15.62f, -11.9f, -8.3f, -4.62f })
			for (float z : { 7.0f, 9.8f })
				b.plaque({ x, s * 4.68f, z }, s > 0.0f ? kOnLeft : kFore, kUp, 0.20f, 0.20f, 0.09f);
	for (float y : { -3.15f, -1.05f, 1.05f, 3.15f }) // painted flowers in front, behind and inside
		for (const auto &[x, front] : { std::pair<float, bool>{ -4.58f, true }, { -4.92f, false }, { -15.62f, false }, { -15.28f, true } })
		{
			const V3 at = { x, y, 7.85f }, right = front ? kOnFront : kOnBack;
			b.tint = red;
			b.plaque(at, right, kUp, 1.30f, 1.30f, 0.05f);
			b.tint = petal;
			b.plaque(at, unit(right + kUp), unit(kUp - right), 0.62f, 0.62f, 0.08f);
			b.tint = red;
			b.plaque(at, right, kUp, 0.30f, 0.30f, 0.11f);
		}
	b.tint = edge;
	b.rod({ -10.2f, -5.0f, 5.14f }, { -10.2f, 5.0f, 5.14f }, 0.30f, 8);
	for (float s : { -1.0f, 1.0f })
		b.box(-10.6f, -9.8f, s * 3.6f - 0.25f, s * 3.6f + 0.25f, 5.1f, 5.8f);
	static const char *const wheels[2] = { "WHEELL", "WHEELR" };
	for (int i = 0; i < 2; ++i)
	{
		const V3 hub = { -10.2f, i ? -5.25f : 5.25f, 5.14f }, y = kLeft;
		part(b, wheels[i], i ? "TIRE01|CVHRSE TIP RIG" : "TIRE02");
		b.tint = spoke;
		b.turned(hub - y * 0.26f, hub + y * 0.26f, { { 0.0f, 4.48f }, { 0.0f, 5.08f }, { 1.0f, 5.08f }, { 1.0f, 4.48f }, { 0.0f, 4.48f } }, 28, false);
		for (int k = 0; k < 14; ++k)
		{
			const float a = 0.4487990f * static_cast<float>(k);
			const V3 out = { std::cos(a), 0.0f, std::sin(a) }, side = { -out.z, 0.0f, out.x };
			auto cut = [&](float r, float w) { return Ring{ hub + out * r - side * w - y * 0.13f, hub + out * r + side * w - y * 0.13f, hub + out * r + side * w + y * 0.13f, hub + out * r - side * w + y * 0.13f }; };
			b.block({ cut(0.6f, 0.17f), cut(4.6f, 0.14f) }, false, false);
		}
		b.turned(hub - y * 0.55f, hub + y * 0.55f, { { 0.0f, 0.66f }, { 0.25f, 0.92f }, { 0.75f, 0.92f }, { 1.0f, 0.66f } }, 12);
		b.tint = kIron;
		b.turned(hub - y * 0.20f, hub + y * 0.20f, { { 0.0f, 5.05f }, { 0.0f, 5.14f }, { 1.0f, 5.14f }, { 1.0f, 5.05f } }, 28, false);
		b.turned(hub - y * 0.72f, hub + y * 0.72f, { { 0.0f, 0.34f }, { 1.0f, 0.34f } }, 8);
	}
}

// A spoked wheel with a tyre.
void cycleWheel(Builder &b, V3 hub, float r, float width, Tint wall, int spokes)
{
	const V3 y = kLeft * (width * 0.5f);
	b.tint = { 0.045f, 0.045f, 0.048f, 0.85f };
	b.turned(hub - y, hub + y, { { 0.12f, r * 0.80f }, { 0.0f, r * 0.90f }, { 0.22f, r }, { 0.78f, r }, { 1.0f, r * 0.90f }, { 0.88f, r * 0.80f } }, 20, false);
	b.tint = wall;
	b.turned(hub - y * 0.92f, hub + y * 0.92f, { { 0.0f, r * 0.66f }, { 0.0f, r * 0.85f }, { 1.0f, r * 0.85f }, { 1.0f, r * 0.66f }, { 0.0f, r * 0.66f } }, 20, false);
	b.tint = kSteel;
	for (int k = 0; k < spokes; ++k)
	{
		const float a = 6.2831853f * static_cast<float>(k) / static_cast<float>(spokes);
		const V3 out = { std::cos(a), 0.0f, std::sin(a) }, side = V3{ -out.z, 0.0f, out.x } * (r * (spokes > 6 ? 0.022f : 0.09f)), d = y * 0.3f;
		b.block({ { hub + out * (r * 0.1f) - side - d, hub + out * (r * 0.1f) + side - d, hub + out * (r * 0.1f) + side + d, hub + out * (r * 0.1f) - side + d }, { hub + out * (r * 0.7f) - side - d, hub + out * (r * 0.7f) + side - d, hub + out * (r * 0.7f) + side + d, hub + out * (r * 0.7f) - side + d } }, false, false);
	}
	b.turned(hub - y * 1.15f, hub + y * 1.15f, { { 0.0f, r * 0.10f }, { 0.2f, r * 0.20f }, { 0.8f, r * 0.20f }, { 1.0f, r * 0.10f } }, 8);
}
// The drivers stand in front; the game seats them.
Frame atWheel(const char *who) { return { who, 7.18f, { 13.72f, 0.0f, 10.83f }, { 13.72f, 0.0f, 11.38f }, { 13.72f, 1.52f, 10.60f }, { 13.88f, 3.90f, 10.60f }, { 14.34f, 5.55f, 10.49f }, { 13.72f, 0.64f, 7.18f }, { 14.02f, 0.64f, 3.40f }, { 13.81f, 0.63f, 0.74f } }; }
void rickshaw(Builder &b)
{
	const Frame f = atWheel("CVRKSH");
	fieldHand(b, f, { faded(woven(0.56f, 0.53f, 0.50f), 0.49f, 0.46f, 0.44f), faded(woven(0.045f, 0.12f, 0.125f), 0.035f, 0.095f, 0.10f), woven(0.06f, 0.26f, 0.14f), kWarmSkin, kBlackHair, 2.0f, &kLean });
	across(b, f, kDarkLeather, 0.40f, true);
	b.fit = nullptr;
	b.metre = 0.14f;
	const Tint yellow = { 0.62f, 0.385f, 0.045f, 0.45f, 0.0f, Bare, 0.585f, 0.355f, 0.040f, 0.12f }, cream = { 0.52f, 0.48f, 0.36f, 0.5f }, hood = { 0.255f, 0.075f, 0.040f, 0.85f, 0.0f, Cloth, 0.268f, 0.085f, 0.042f, 0.10f }, pleat = { 0.150f, 0.040f, 0.026f, 0.85f }, mat = { 0.060f, 0.060f, 0.062f, 0.85f }, chrome = { 0.58f, 0.58f, 0.57f, 0.22f, 0.85f }, cushion = { 0.40f, 0.070f, 0.050f, 0.8f }, thread = { 0.50f, 0.36f, 0.22f, 0.8f };
	part(b, "BODY", "CHASSIS");
	b.tint = yellow; // the nose, under the handlebars down to the floor
	std::vector<Ring> nose;
	for (const Rib &r : { Rib{ { 9.65f, 0.0f, 5.0f }, { 9.55f, 0.0f, 4.55f }, 0.16f, 0, 0 }, Rib{ { 8.9f, 0.0f, 5.9f }, { 8.75f, 0.0f, 4.75f }, 0.55f, 0, 0 }, Rib{ { 7.6f, 0.0f, 7.0f }, { 7.0f, 0.0f, 4.1f }, 0.95f, 0, 0 }, Rib{ { 6.3f, 0.0f, 5.85f }, { 5.7f, 0.0f, 2.7f }, 1.15f, 0, 0 }, Rib{ { 4.7f, 0.0f, 4.85f }, { 4.4f, 0.0f, 1.75f }, 1.30f, 0, 0 }, Rib{ { 2.9f, 0.0f, 4.5f }, { 3.1f, 0.0f, 1.65f }, 1.30f, 0, 0 } })
		nose.push_back(ringOf(r, 12, 3.0f));
	b.skin(nose, true, true, 0.9f);
	b.block({ { { 4.9f, -1.0f, 1.7f }, { 4.9f, 1.0f, 1.7f }, { 4.9f, 1.0f, 2.3f }, { 4.9f, -1.0f, 2.3f } }, { { -0.4f, -4.3f, 0.95f }, { -0.4f, 4.3f, 0.95f }, { -0.4f, 4.3f, 1.95f }, { -0.4f, -4.3f, 1.95f } }, { { -7.4f, -4.3f, 1.15f }, { -7.4f, 4.3f, 1.15f }, { -7.4f, 4.3f, 1.95f }, { -7.4f, -4.3f, 1.95f } } });
	b.tint = cream;
	for (float s : { -1.0f, 1.0f }) // an edge along the floor
		b.block({ { { 4.8f, s * 1.0f, 1.62f }, { 4.8f, s * 1.14f, 1.62f }, { 4.8f, s * 1.14f, 1.9f }, { 4.8f, s * 1.0f, 1.9f } }, { { -0.4f, s * 4.28f, 0.86f }, { -0.4f, s * 4.46f, 0.86f }, { -0.4f, s * 4.46f, 1.2f }, { -0.4f, s * 4.28f, 1.2f } } });
	b.tint = mat;
	b.block({ { { 2.8f, -1.35f, 2.05f }, { 2.8f, 1.35f, 2.05f }, { 2.8f, 1.35f, 2.24f }, { 2.8f, -1.35f, 2.24f } }, { { -0.2f, -3.3f, 1.85f }, { -0.2f, 3.3f, 1.85f }, { -0.2f, 3.3f, 2.06f }, { -0.2f, -3.3f, 2.06f } } });
	for (int i = 0; i < 6; ++i)
	{
		const float x = 0.05f + 0.45f * static_cast<float>(i), w = 3.0f - 0.65f * x;
		b.box(x, x + 0.18f, -w, w, 2.0f, 2.16f + 0.05f * x);
	}
	b.box(2.35f, 4.75f, -1.05f, 1.05f, 4.45f, 5.02f, 0.16f); // the driver's seat
	b.tint = yellow; // the sides of the cab, cut out over the wheels
	const V3 rear = { -4.27f, 3.66f, 2.14f };
	for (float s : { -1.0f, 1.0f })
	{
		std::vector<Ring> side;
		for (float x : { -0.30f, -1.72f, -1.80f, -2.35f, -3.2f, -4.27f, -5.35f, -6.2f, -6.75f, -6.83f, -7.95f })
		{
			const float d = x - rear.x, low = std::fabs(d) < 2.52f ? rear.z + std::sqrt(6.35f - d * d) : 1.0f, top = 6.45f - 0.55f * ramped(x, -1.6f, -0.2f), out = 4.10f + 0.34f * ramped(low, 0.0f, 3.0f);
			side.push_back({ { x, s * 3.62f, low }, { x, s * out, low }, { x, s * 4.42f, std::max(low + 0.3f, 3.6f) }, { x, s * 4.16f, top }, { x, s * 3.62f, top } });
		}
		b.block(side);
		b.tint = cream; // the wheel arches
		std::vector<Ring> arch;
		for (int i = 0; i <= 8; ++i)
		{
			const float a = 3.1415927f * (0.98f - 0.96f * static_cast<float>(i) / 8.0f), c = std::cos(a), z = std::sin(a);
			auto at = [&](float r, float y) { return V3{ rear.x + r * c, s * y, rear.z + r * z }; };
			arch.push_back({ at(2.36f, 4.0f), at(2.36f, 4.62f), at(2.74f, 4.56f), at(2.74f, 4.0f) });
		}
		b.block(arch);
		b.tint = yellow;
	}
	b.block({ { { -7.55f, -4.0f, 1.1f }, { -7.55f, 4.0f, 1.1f }, { -7.98f, 4.0f, 1.1f }, { -7.98f, -4.0f, 1.1f } }, { { -7.25f, -3.9f, 6.45f }, { -7.25f, 3.9f, 6.45f }, { -7.62f, 3.9f, 6.45f }, { -7.62f, -3.9f, 6.45f } } });
	b.box(-1.05f, -0.45f, -3.7f, 3.7f, 1.9f, 4.55f, 0.12f);
	b.tint = cream;
	b.box(-8.22f, -7.85f, -4.35f, 4.35f, 0.92f, 1.42f, 0.10f);
	b.tint = kRed;
	for (float y : { -3.0f, 3.0f })
	{
		b.tint = cream;
		b.plaque({ -7.82f, y, 3.1f }, kOnBack, unit(V3{ 0.067f, 0.0f, 1.0f }), 0.95f, 0.95f, 0.10f, 0.05f);
		b.tint = kRed;
		b.plaque({ -7.90f, y, 3.1f }, kOnBack, unit(V3{ 0.067f, 0.0f, 1.0f }), 0.60f, 0.60f, 0.10f, 0.05f);
	}
	b.tint = cushion; // the seat for two, its back
	b.box(-4.7f, -0.62f, -3.55f, 3.55f, 4.45f, 5.15f, 0.20f);
	b.block({ { { -4.4f, -3.5f, 4.9f }, { -4.4f, 3.5f, 4.9f }, { -5.1f, 3.5f, 4.9f }, { -5.1f, -3.5f, 4.9f } }, { { -5.2f, -3.4f, 8.6f }, { -5.2f, 3.4f, 8.6f }, { -5.8f, 3.4f, 8.6f }, { -5.8f, -3.4f, 8.6f } } });
	b.tint = thread; // woven squares
	for (int i = 0; i < 6; ++i)
		for (int k = 0; k < 3; ++k)
			if ((i + k) % 2 == 0)
				b.plaque({ -1.35f - 1.15f * static_cast<float>(k), -2.75f + 1.1f * static_cast<float>(i), 5.15f }, kOnTop, unit(cross(kUp, kOnTop)), 0.62f, 0.62f, 0.03f);
	// The folding hood: cloth over bows, creased from where it hangs.
	const Line shape = { { -1.3f, 6.3f }, { 1.85f, 11.1f }, { 1.6f, 11.65f }, { -0.9f, 12.45f }, { -3.4f, 12.75f }, { -6.0f, 12.15f }, { -8.05f, 10.95f }, { -8.2f, 10.4f }, { -6.7f, 6.3f } };
	for (float s : { -1.0f, 1.0f })
	{
		b.tint = hood;
		b.slab(shape, s > 0.0f ? 3.50f : -3.68f, s > 0.0f ? 3.68f : -3.50f);
		b.tint = pleat;
		for (int i = 0; i < 6; ++i)
		{
			const float t = static_cast<float>(i) / 5.0f;
			const V3 low = { -1.9f - 4.2f * t, s * 3.67f, 6.4f }, top = i == 0 ? V3{ 0.7f, s * 3.67f, 11.75f } : i == 1 ? V3{ -1.2f, s * 3.67f, 12.2f } : i == 2 ? V3{ -3.0f, s * 3.67f, 12.5f } : i == 3 ? V3{ -4.8f, s * 3.67f, 12.2f } : i == 4 ? V3{ -6.4f, s * 3.67f, 11.75f } : V3{ -7.8f, s * 3.67f, 10.7f };
			b.block({ { low - V3{ 0.05f, 0.0f, 0.0f }, low + V3{ 0.05f, 0.0f, 0.0f }, low + V3{ 0.0f, s * 0.05f, 0.0f } }, { top - V3{ 0.20f, 0.0f, 0.0f }, top + V3{ 0.20f, 0.0f, 0.0f }, top + V3{ 0.0f, s * 0.14f, 0.0f } } });
		}
	}
	b.tint = hood;
	std::vector<Ring> roof;
	for (size_t i = 1; i + 1u < shape.size(); ++i)
	{
		const P2 p = shape[i], c = { -3.2f, 9.6f };
		const float l = std::sqrt((p.x - c.x) * (p.x - c.x) + (p.y - c.y) * (p.y - c.y)), ux = (p.x - c.x) / l, uz = (p.y - c.y) / l;
		auto at = [&](float r, float y) { return V3{ p.x + ux * r, y, p.y + uz * r }; };
		roof.push_back({ at(-0.12f, -3.72f), at(-0.12f, 3.72f), at(0.02f, 3.72f), at(0.12f, 2.9f), at(0.12f, -2.9f), at(0.02f, -3.72f) });
	}
	b.block(roof);
	b.block({ { { -8.2f, -3.66f, 10.45f }, { -8.2f, 3.66f, 10.45f }, { -7.95f, 3.66f, 10.45f }, { -7.95f, -3.66f, 10.45f } }, { { -6.85f, -3.66f, 6.3f }, { -6.85f, 3.66f, 6.3f }, { -6.6f, 3.66f, 6.3f }, { -6.6f, -3.66f, 6.3f } } });
	const Tint seam = { 0.44f, 0.36f, 0.27f, 0.85f }; // pale piping
	b.tint = seam;
	for (float s : { -1.0f, 1.0f })
	{
		b.rod({ -1.3f, 3.6f * s, 6.35f }, { 1.85f, 3.6f * s, 11.2f }, 0.11f, 5);
		b.rod({ -8.22f, 3.6f * s, 10.45f }, { -6.85f, 3.6f * s, 6.35f }, 0.10f, 5);
	}
	b.rod({ 1.85f, -3.7f, 11.2f }, { 1.85f, 3.7f, 11.2f }, 0.13f, 5);
	b.rod({ -8.22f, -3.7f, 10.6f }, { -8.22f, 3.7f, 10.6f }, 0.11f, 5);
	Line window;
	for (int i = 0; i < 12; ++i)
		window.push_back({ 1.55f * std::cos(0.5235988f * static_cast<float>(i)), 0.52f * std::sin(0.5235988f * static_cast<float>(i)) });
	b.plaque({ -7.62f, 0.0f, 8.62f }, kOnBack, unit(V3{ -0.325f, 0.0f, 1.0f }), window, 0.07f);
	b.tint = kBlack;
	for (P2 &p : window)
		p = { p.x * 0.86f, p.y * 0.72f };
	b.plaque({ -7.66f, 0.0f, 8.62f }, kOnBack, unit(V3{ -0.325f, 0.0f, 1.0f }), window, 0.08f);
	b.tint = chrome; // the fork, the bars, the lamp
	for (float s : { -1.0f, 1.0f })
	{
		b.rod({ 8.78f, 0.52f * s, 2.37f }, { 7.75f, 0.52f * s, 5.4f }, 0.13f, 6);
		b.rod({ 7.35f, 0.0f, 7.55f }, { 7.25f, 1.4f * s, 7.95f }, 0.10f, 6);
		b.rod({ 7.25f, 1.4f * s, 7.95f }, { 7.05f, 3.0f * s, 8.05f }, 0.10f, 6);
		b.tint = { 0.045f, 0.050f, 0.095f, 0.8f };
		b.rod({ 7.07f, 2.85f * s, 8.04f }, { 6.95f, 3.72f * s, 8.08f }, 0.17f, 6);
		b.tint = chrome;
	}
	b.rod({ 7.6f, 0.0f, 6.6f }, { 7.3f, 0.0f, 7.7f }, 0.20f, 6);
	b.turned({ 7.75f, 0.0f, 6.95f }, { 8.75f, 0.0f, 6.95f }, { { 0.0f, 0.28f }, { 0.35f, 0.56f }, { 0.85f, 0.66f }, { 1.0f, 0.62f } }, 12);
	b.tint = kLamp;
	b.turned({ 8.72f, 0.0f, 6.95f }, { 8.86f, 0.0f, 6.95f }, { { 0.0f, 0.54f }, { 1.0f, 0.38f } }, 12);
	b.tint = kWhite;
	b.turned({ 7.2f, 0.0f, 7.62f }, { 7.05f, 0.0f, 7.86f }, { { 0.0f, 0.42f }, { 1.0f, 0.42f } }, 10);
	const Tint wall = { 0.56f, 0.53f, 0.45f, 0.6f };
	part(b, "TYREF", "TIRE01");
	cycleWheel(b, { 8.78f, 0.0f, 2.37f }, 2.15f, 0.70f, wall, 10);
	part(b, "TYRESR", "TIRE02");
	for (float s : { -1.0f, 1.0f })
		cycleWheel(b, { rear.x, rear.y * s, rear.z }, 2.0f, 0.70f, wall, 10);
	b.tint = kIron;
	b.rod({ rear.x, -3.4f, rear.z }, { rear.x, 3.4f, rear.z }, 0.16f, 6);
}
void scooter(Builder &b)
{
	const Frame f = atWheel("CVSCTR");
	fieldHand(b, f, { faded(woven(0.55f, 0.51f, 0.48f), 0.47f, 0.43f, 0.41f), faded(woven(0.05f, 0.125f, 0.115f), 0.04f, 0.10f, 0.09f), woven(0.11f, 0.30f, 0.16f), kWarmSkin, kBlackHair, 2.4f, &kSturdy });
	across(b, f, kDarkLeather, 0.36f, true);
	b.fit = nullptr;
	b.metre = 0.14f;
	const Tint maroon = { 0.235f, 0.052f, 0.075f, 0.32f }, grey = { 0.42f, 0.41f, 0.42f, 0.6f }, dark = { 0.075f, 0.072f, 0.076f, 0.6f, 0.3f }, seat = { 0.52f, 0.51f, 0.52f, 0.7f }, chrome = { 0.58f, 0.58f, 0.57f, 0.22f, 0.85f };
	auto shell = [&](const std::vector<Rib> &ribs, int n, float power, float crease) {
		std::vector<Ring> rings;
		for (const Rib &r : ribs)
			rings.push_back(ringOf(r, n, power));
		b.skin(rings, true, true, crease);
	};
	part(b, "SCOOTER", "CHASSIS");
	b.tint = maroon;
	shell({ { { 1.62f, 0.0f, 8.12f }, { 0.75f, 0.0f, 7.72f }, 0.42f, 0, 0 }, { { 1.78f, 0.0f, 7.5f }, { 0.92f, 0.0f, 7.2f }, 0.66f, 0, 0 }, { { 2.45f, 0.0f, 5.7f }, { 1.45f, 0.0f, 5.5f }, 0.80f, 0, 0 }, { { 3.15f, 0.0f, 3.95f }, { 1.75f, 0.0f, 3.7f }, 0.95f, 0, 0 }, { { 3.0f, 0.0f, 2.95f }, { 1.45f, 0.0f, 2.1f }, 0.90f, 0, 0 } }, 10, 3.2f, 0.8f); // the column and the shield
	shell({ { { 4.72f, 0.0f, 3.02f }, { 4.62f, 0.0f, 2.78f }, 0.20f, 0, 0 }, { { 4.0f, 0.0f, 3.42f }, { 4.05f, 0.0f, 2.72f }, 0.50f, 0, 0 }, { { 3.0f, 0.0f, 3.75f }, { 3.0f, 0.0f, 2.76f }, 0.72f, 0, 0 }, { { 2.0f, 0.0f, 3.3f }, { 2.0f, 0.0f, 2.1f }, 0.72f, 0, 0 } }, 10, 3.0f, 0.9f); // the mudguard
	shell({ { { -0.95f, 0.0f, 5.2f }, { -1.15f, 0.0f, 2.2f }, 0.70f, 0, 0 }, { { -1.6f, 0.0f, 5.45f }, { -1.7f, 0.0f, 2.3f }, 1.05f, 0, 0 }, { { -2.9f, 0.0f, 5.55f }, { -2.9f, 0.0f, 2.85f }, 1.26f, 0, 0 }, { { -4.2f, 0.0f, 5.45f }, { -4.2f, 0.0f, 3.25f }, 1.10f, 0, 0 }, { { -5.35f, 0.0f, 4.95f }, { -5.25f, 0.0f, 3.75f }, 0.62f, 0, 0 } }, 12, 2.6f, 0.9f); // over the engine
	b.block({ { { -4.7f, -0.42f, 3.6f }, { -4.7f, 0.42f, 3.6f }, { -4.95f, 0.42f, 3.7f }, { -4.95f, -0.42f, 3.7f } }, { { -5.1f, -0.42f, 2.0f }, { -5.1f, 0.42f, 2.0f }, { -5.3f, 0.42f, 2.0f }, { -5.3f, -0.42f, 2.0f } } });
	b.tint = seat;
	shell({ { { -0.72f, 0.0f, 5.95f }, { -0.82f, 0.0f, 5.35f }, 0.60f, 0, 0 }, { { -1.4f, 0.0f, 6.15f }, { -1.4f, 0.0f, 5.3f }, 0.92f, 0, 0 }, { { -2.6f, 0.0f, 6.10f }, { -2.6f, 0.0f, 5.3f }, 1.02f, 0, 0 }, { { -3.6f, 0.0f, 6.40f }, { -3.6f, 0.0f, 5.35f }, 0.96f, 0, 0 }, { { -4.35f, 0.0f, 6.05f }, { -4.35f, 0.0f, 5.35f }, 0.60f, 0, 0 } }, 10, 3.0f, 0.9f);
	b.tint = grey; // where the feet rest
	b.block({ { { 1.95f, -0.85f, 1.45f }, { 1.95f, 0.85f, 1.45f }, { 1.95f, 0.85f, 2.32f }, { 1.95f, -0.85f, 2.32f } }, { { 1.2f, -1.12f, 1.25f }, { 1.2f, 1.12f, 1.25f }, { 1.2f, 1.12f, 2.32f }, { 1.2f, -1.12f, 2.32f } }, { { -1.3f, -1.12f, 1.25f }, { -1.3f, 1.12f, 1.25f }, { -1.3f, 1.12f, 2.32f }, { -1.3f, -1.12f, 2.32f } }, { { -2.6f, -1.0f, 1.65f }, { -2.6f, 1.0f, 1.65f }, { -2.6f, 1.0f, 2.7f }, { -2.6f, -1.0f, 2.7f } } });
	b.tint = dark;
	for (float y : { -0.72f, -0.24f, 0.24f, 0.72f })
		b.box(-0.9f, 1.3f, y - 0.10f, y + 0.10f, 2.30f, 2.38f);
	b.box(-3.9f, -2.0f, -0.62f, 0.62f, 1.05f, 2.9f, 0.15f); // the engine
	b.turned({ -2.3f, -0.95f, 1.55f }, { -5.35f, -0.95f, 2.0f }, { { 0.0f, 0.12f }, { 0.3f, 0.14f }, { 0.36f, 0.32f }, { 0.94f, 0.34f }, { 1.0f, 0.18f } }, 10);
	b.tint = chrome;
	b.rod({ -3.75f, 0.72f, 1.5f }, { -4.6f, 0.80f, 3.6f }, 0.12f, 6);
	for (float s : { -1.0f, 1.0f })
	{
		b.rod({ 3.37f, 0.42f * s, 1.35f }, { 2.75f, 0.42f * s, 3.1f }, 0.11f, 6);
		b.tint = maroon;
		b.block({ { { 0.85f, 0.35f * s, 7.62f }, { 1.40f, 0.35f * s, 7.62f }, { 1.35f, 0.35f * s, 8.0f }, { 0.85f, 0.35f * s, 8.02f } }, { { 0.55f, 1.22f * s, 7.70f }, { 0.86f, 1.22f * s, 7.70f }, { 0.84f, 1.22f * s, 7.92f }, { 0.55f, 1.22f * s, 7.92f } } });
		b.tint = dark;
		b.rod({ 0.70f, 1.15f * s, 7.81f }, { 0.52f, 2.06f * s, 7.81f }, 0.15f, 7);
		b.tint = chrome;
		b.rod({ 1.0f, 0.75f * s, 7.9f }, { 0.92f, 1.0f * s, 8.75f }, 0.045f, 4);
		b.plaque({ 0.90f, 1.05f * s, 8.95f }, kOnBack, kUp, 0.52f, 0.34f, 0.08f, 0.03f);
		b.tint = { 0.70f, 0.30f, 0.06f, 0.2f };
		b.plaque({ 2.62f, 0.66f * s, 5.25f }, unit(V3{ -s * 0.45f, 1.0f, 0.0f }), unit(V3{ -0.35f, 0.0f, 1.0f }), 0.24f, 0.36f, 0.16f, 0.03f);
		b.tint = chrome;
	}
	b.tint = kLamp;
	b.plaque({ 1.70f, 0.0f, 7.82f }, kOnFront, unit(V3{ -0.30f, 0.0f, 1.0f }), { { -0.36f, 0.18f }, { 0.0f, -0.24f }, { 0.36f, 0.18f }, { 0.20f, 0.26f }, { -0.20f, 0.26f } }, 0.10f, 0.02f);
	b.tint = kRed;
	b.plaque({ -5.34f, 0.0f, 4.45f }, kOnBack, unit(V3{ -0.08f, 0.0f, 1.0f }), 0.72f, 0.34f, 0.12f, 0.03f);
	cycleWheel(b, { 3.37f, 0.0f, 1.35f }, 1.25f, 0.58f, chrome, 5);
	cycleWheel(b, { -3.70f, 0.0f, 1.30f }, 1.22f, 0.64f, chrome, 5);
}
}

const std::vector<Design> &designsCivilians()
{
	static const std::vector<Design> s_designs = {
		bright(1.32f, { "ciafem01_skn", {}, {}, {}, blueWoman, false, false, 1024u, true }),
		bright(0.87f, { "ciaman01_skn", {}, {}, {}, fairMan, false, false, 1024u, true }),
		bright(1.17f, { "ciefmr1_skn", {}, {}, {}, overallsFarmer, false, false, 1024u, true }),
		bright(1.37f, { "cihmlss01_skn", {}, {}, {}, homeless, false, false, 1024u, true }),
		bright(1.00f, { "cinfciv01_skn", {}, {}, {}, redBlouse, false, false, 1024u, true }),
		bright(1.12f, { "cinmciv01_skn", {}, {}, {}, greenShirt, false, false, 1024u, true }),
		bright(1.55f, { "cisciv02_skn", {}, {}, {}, quiltedJacket, false, false, 1024u, true }),
		bright(1.93f, { "cistv01_skn", {}, {}, {}, greenTunic, false, false, 1024u, true }),
		bright(1.92f, { "ciuc01_skn", {}, {}, {}, roseDress, false, false, 1024u, true }),
		bright(1.55f, { "ciumc01_skn", {}, {}, {}, blueRobe, false, false, 1024u, true }),
		bright(1.46f, { "ciumc3s_skn", {}, {}, {}, violetCoat, false, false, 1024u, true }),
		bright(1.80f, { "ciunsl_skn", {}, {}, {}, peacekeeper, false, false, 1024u, true }),
		bright(1.34f, { "ciufrm1_skn", {}, {}, {}, waterCarrier, false, false, 1024u, true }),
		bright(1.22f, { "ciufrm2_skn", {}, {}, {}, planter, false, false, 1024u, true }),
		bright(1.30f, { "ciufrm3_skn", {}, {}, {}, sower, false, false, 1024u, true }),
		bright(1.32f, { "uipart_skn", {}, {}, {}, hoodedGunman, false, false, 1024u, true }),
		bright(1.42f, { "uipart2_skn", {}, {}, {}, sashedRifleman, false, false, 1024u, true }),
		bright(1.72f, { "uiprtsn3_skn", {}, {}, {}, partisanWoman, false, false, 1024u, true }),
		bright(1.39f, { "ciox_skn", {}, {}, {}, loneOx, false, false, 1024u, true }),
		bright(1.47f, { "cvoxpl_skn", {}, {}, {}, ploughOx, false, false, 1024u, true }),
		bright(1.74f, { "cvhrse_skn", {}, {}, {}, horseCart, false, false, 2048u, true }),
		bright(1.82f, { "cvrksh_skn", {}, {}, {}, rickshaw, false, false, 2048u, true }),
		bright(1.29f, { "cvsctr_skn", {}, {}, {}, scooter, false, false, 1024u, true }),
	};
	return s_designs;
}

}
}
}
