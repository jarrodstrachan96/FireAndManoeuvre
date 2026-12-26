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

// FILE: FamModelsChinaAir.cpp //////////////////////////////////////////////////////
// Fire & Manoeuvre: China's aircraft and support vehicles; see FamModel.h. Worn khaki over dusty
// buff, a little ochre on hubs and rams, red stars. Layout and the placing of the team's colour keep each unit
// recognisable; shapes in detail, emblems and painting are our own, drawn round the joints the game moves; rotor and propeller blurs, lamps' beams and flames stay the game's.
/////////////////////////////////////////////////////////////////////////////////

// GeneralsX @feature Jarrod Strachan 23/12/2026 New models: China's aircraft and support vehicles.
#include "FamModelKitChina.h"
#include "FamModelKitVehicles.h"

namespace GeneralsX
{
namespace Graphics
{
namespace FamModel
{
namespace
{
using Rings = std::vector<Ring>;
const Tint kMoss = { 0.315f, 0.325f, 0.24f, 0.5f, 0.05f, Sheet }, kDeepMoss = { 0.215f, 0.22f, 0.16f, 0.5f, 0.05f, Sheet }, kBuff = { 0.41f, 0.40f, 0.295f, 0.5f, 0.05f, Sheet };
const Tint kPlate = { 0.32f, 0.33f, 0.245f, 0.5f, 0.0f, Painted }, kPlateDark = { 0.215f, 0.22f, 0.165f, 0.55f, 0.0f, Smooth }, kBuffPaint = { 0.53f, 0.50f, 0.40f, 0.5f, 0.0f, Smooth };
const Tint kOchre = { 0.74f, 0.47f, 0.13f, 0.45f, 0.0f, Smooth }, kStarRed = { 0.66f, 0.055f, 0.04f, 0.42f, 0.0f, Smooth }, kPane = { 0.05f, 0.075f, 0.085f, 0.06f };
const Tint kDust = { 0.72f, 0.695f, 0.63f, 0.45f, 0.05f, Sheet }, kDustGrey = { 0.54f, 0.52f, 0.465f, 0.5f, 0.05f, Sheet }, kInk = { 0.028f, 0.033f, 0.042f, 0.4f, 0.0f, Smooth };
const Tint kScorched = { 0.36f, 0.33f, 0.30f, 0.34f, 0.8f }, kSeam = { 0.13f, 0.14f, 0.12f, 0.5f, 0.0f, Smooth }, kTimber = { 0.52f, 0.39f, 0.23f, 0.85f, 0.0f, Wood };

// An opening in something: a rim, walls going in by deep along in, the dark behind.
void opening(Builder &b, const Ring &rim, V3 in, float deep, float lip)
{
	const Tint was = b.tint;
	const Ring inner = Builder::inset(rim, lip);
	Ring back;
	for (V3 p : inner)
		back.push_back(p + unit(in) * deep);
	V3 n = {};
	for (size_t i = 1; i + 1u < rim.size(); ++i)
		n = n + cross(rim[i] - rim[0], rim[i + 1u] - rim[0]);
	Rings r = { rim, inner, back };
	if (dot(n, in) > 0.0f)
		for (Ring &q : r)
			std::reverse(q.begin(), q.end());
	b.loft({ r[0], r[1] }, false, false);
	b.tint = kDark;
	b.loft({ r[1], r[2] }, false, false);
	b.tint = kBore;
	b.face(r[2]);
	b.tint = was;
}
// A star in red on a disc of buff.
void redStar(Builder &b, V3 at, V3 right, V3 up, float r, bool disc = true)
{
	const Tint was = b.tint;
	const V3 out = unit(cross(right, up));
	if (disc)
	{
		Line round;
		for (int i = 0; i < 20; ++i)
			round.push_back({ r * 1.22f * std::cos(0.3141593f * static_cast<float>(i)), r * 1.22f * std::sin(0.3141593f * static_cast<float>(i)) });
		b.tint = kBuffPaint;
		b.plaque(at, right, up, round, 0.08f);
	}
	b.tint = kStarRed;
	b.starOn(at + out * (disc ? 0.07f : 0.0f), right, up, r, 0.09f);
	b.tint = was;
}
// The warning sign for radiation: three blades round a dot.
void trefoil(Builder &b, V3 at, V3 right, V3 up, float r)
{
	auto on = [r](float a, float k) { return P2{ r * k * std::cos(a), r * k * std::sin(a) }; };
	for (int i = 0; i < 3; ++i)
	{
		const float a = 1.5707963f + 2.0943951f * static_cast<float>(i);
		b.plaque(at, right, up, Line{ on(a - 0.52f, 0.32f), on(a - 0.52f, 1.0f), on(a - 0.18f, 1.0f), on(a + 0.18f, 1.0f), on(a + 0.52f, 1.0f), on(a + 0.52f, 0.32f) }, 0.09f);
	}
	Line dot;
	for (int i = 0; i < 10; ++i)
		dot.push_back(on(0.6283185f * static_cast<float>(i), 0.2f));
	b.plaque(at, right, up, dot, 0.09f);
}
V3 between(V3 a, V3 c, float t) { return a + (c - a) * t; }

// ---- the Shrike: a strike jet with a kinked delta, foreplanes and two fins leaning outwards --------------------

void shrikeBody(Builder &b, bool nuclear)
{
	const bool wreck = b.wear == Burnt;
	if (wreck)
		b.fit = [](V3 p) { return V3{ p.x, p.y, p.z - 0.15f + 0.05f * p.y }; };
	const Tint top = kDust, second = kDustGrey;
	b.plates = 0.95f;
	b.on("HULL", "CHASSIS");
	b.use(top);
	auto rib = [](float x, float z, float w, float up, float down) { return Builder::oval(x, 0.0f, z, w, up, down, 2.3f, 20); };
	const Rings shell = { rib(14.3f, 1.95f, 0.80f, 0.66f, 0.62f), rib(11.6f, 2.05f, 1.15f, 1.0f, 0.9f), rib(8.4f, 2.15f, 1.4f, 1.35f, 1.05f), rib(4.0f, 2.2f, 1.6f, 1.55f, 1.15f), rib(-3.0f, 2.2f, 1.95f, 1.5f, 1.2f), rib(-9.0f, 2.0f, 1.95f, 1.25f, 1.05f), rib(-12.4f, 1.8f, 1.65f, 1.0f, 0.9f) };
	b.skin(shell);
	b.use(kInk); // a black nose
	b.skin({ rib(17.3f, 1.86f, 0.06f, 0.05f, 0.05f), rib(16.6f, 1.88f, 0.34f, 0.28f, 0.28f), rib(15.4f, 1.91f, 0.64f, 0.52f, 0.5f), rib(14.25f, 1.95f, 0.82f, 0.68f, 0.64f) });
	b.use(kDustGrey); // the belly
	b.over(shell, 0.2f, 5.6f, 0.60f, 0.90f, 0.06f);
	// Two seats under one long hood, a dark strip before it against the glare.
	b.use(kSeam);
	b.over(shell, 0.05f, 0.95f, 0.16f, 0.34f, 0.05f);
	auto hood = [](float x, float w, float z, float h, float more) {
		Ring r;
		for (int i = 0; i <= 10; ++i)
		{
			const float a = 0.314159265f * static_cast<float>(i);
			r.push_back({ x, (w + more) * std::cos(a), z + (h + more) * std::sin(a) });
		}
		r.push_back({ x, 0.0f, z - 0.4f });
		return r;
	};
	b.use(kPane);
	b.skin({ hood(11.9f, 0.16f, 2.75f, 0.12f, 0.0f), hood(10.6f, 0.78f, 2.85f, 0.95f, 0.0f), hood(8.6f, 0.95f, 3.0f, 1.42f, 0.0f), hood(6.2f, 0.92f, 3.1f, 1.38f, 0.0f), hood(3.6f, 0.62f, 3.2f, 0.85f, 0.0f), hood(2.0f, 0.2f, 3.25f, 0.4f, 0.0f) }, true, true, 0.9f);
	b.use(top);
	for (float x : { 10.55f, 7.4f, 4.6f })
	{
		const float w = x > 10.0f ? 0.79f : x > 7.0f ? 0.94f : 0.74f, z = x > 10.0f ? 2.85f : x > 7.0f ? 3.05f : 3.16f, h = x > 10.0f ? 0.97f : x > 7.0f ? 1.41f : 1.08f;
		b.loft({ hood(x - 0.13f, w, z, h, 0.0f), hood(x - 0.13f, w, z, h, 0.09f), hood(x + 0.13f, w, z, h, 0.09f), hood(x + 0.13f, w, z, h, 0.0f) }, false, false);
	}
	// Square intakes under the foreplanes, raked back.
	b.use(top, true);
	auto trunk = [](float x, float in, float out, float low, float high) { return Ring{ { x, in, low }, { x, out - 0.35f, low }, { x, out, low + 0.4f }, { x, out, high - 0.4f }, { x, out - 0.35f, high }, { x, in, high } }; };
	Ring lip = trunk(6.6f, 1.55f, 3.1f, 0.95f, 2.85f);
	for (V3 &p : lip)
		p.x += (p.z - 1.0f) * 0.75f;
	b.skin({ lip, trunk(2.0f, 1.2f, 3.2f, 0.9f, 2.9f), trunk(-5.0f, 1.2f, 3.05f, 1.0f, 2.75f), trunk(-10.6f, 1.0f, 2.1f, 1.2f, 2.4f) }, false, true, 0.6f);
	opening(b, lip, kAft, 1.2f, 0.16f);
	b.use(kStarRed, true);
	b.plaque({ 3.9f, 3.17f, 1.9f }, kOnLeft, kUp, 0.35f, 1.5f, 0.05f);
	// Its wing: a long inner delta, a sharper kink outside, flaps of the lighter paint.
	const V3 a0 = { 5.4f, 2.4f, 1.95f }, a1 = { -10.8f, 1.7f, 1.95f }, k0 = { -2.4f, 6.6f, 2.0f }, k1 = { -10.9f, 6.6f, 2.0f }, t0 = { -8.0f, 11.6f, 2.2f }, t1 = { -10.7f, 11.6f, 2.2f };
	auto outer = [&](Tint tint) { // the wing's outer half: in a wreck only the left one is left
		b.use(tint, true);
		if (wreck)
			b.stamps.pop_back();
	};
	b.use(top, true);
	b.foil(a0, a1, k0, k1, kUp, 1.05f, 0.6f, 0.0f, 0.82f);
	outer(top);
	b.foil(k0, k1, between(k0, t0, 0.66f), between(k1, t1, 0.66f), kUp, 0.6f, 0.36f, 0.0f, 0.78f);
	b.use(kDustGrey, true);
	b.foil(between(a0, k0, 0.1f), between(a1, k1, 0.1f), between(a0, k0, 0.97f), between(a1, k1, 0.97f), kUp, 1.02f, 0.62f, 0.83f, 1.0f);
	outer(kDustGrey);
	b.foil(between(k0, t0, 0.03f), between(k1, t1, 0.03f), between(k0, t0, 0.64f), between(k1, t1, 0.64f), kUp, 0.62f, 0.37f, 0.79f, 1.0f);
	b.use(second, true); // a dark splinter across it
	b.foil(between(a0, k0, 0.58f), between(a1, k1, 0.58f), between(a0, k0, 0.93f), between(a1, k1, 0.93f), kUp, 0.84f, 0.67f, 0.16f, 0.46f);
	b.use(top, true);
	b.foil({ 9.2f, 1.5f, 3.0f }, { 6.0f, 1.6f, 3.0f }, { 6.5f, 4.9f, 3.15f }, { 5.1f, 4.9f, 3.15f }, kUp, 0.3f, 0.14f, 0.0f, 1.0f, true);
	outer(kInk); // black ends
	b.foil(between(k0, t0, 0.67f), between(k1, t1, 0.67f), t0, t1, kUp, 0.38f, 0.16f);
	// Rails for its missiles where the game launches them.
	b.use(kSeam, true);
	for (float y : { 4.9f, 5.9f })
		b.slab({ { -7.0f, 1.25f }, { -2.6f, 1.25f }, { -3.2f, 1.9f }, { -6.4f, 1.9f } }, y - 0.12f, y + 0.12f, 0.03f);
	b.use(kBuffPaint, true);
	for (float y : { 4.9f, 5.9f })
		b.turned({ -7.4f, y, 1.0f }, { -1.6f, y, 1.0f }, { { 0.0f, 0.2f }, { 0.03f, 0.27f }, { 0.8f, 0.27f }, { 0.94f, 0.17f }, { 1.0f, 0.02f } }, 10);
	// Two nozzles side by side.
	for (float s : { 1.0f, -1.0f })
	{
		b.use(kScorched);
		b.turned({ -11.8f, s * 0.8f, 1.75f }, { -15.2f, s * 0.78f, 1.7f }, { { 0.0f, 0.82f }, { 0.3f, 0.95f }, { 0.34f, 0.88f }, { 0.62f, 0.86f }, { 0.66f, 0.78f }, { 1.0f, 0.62f } }, 18, false);
		b.use(kBore);
		b.turned({ -11.8f, s * 0.8f, 1.75f }, { -15.2f, s * 0.78f, 1.7f }, { { 1.0f, 0.62f }, { 0.97f, 0.52f }, { 0.6f, 0.4f }, { 0.6f, 0.0f } }, 18, false);
	}
	b.use(second, true); // keels
	b.foil({ -8.2f, 1.5f, 1.1f }, { -13.0f, 1.4f, 1.1f }, { -10.8f, 2.1f, 0.2f }, { -13.4f, 2.0f, 0.2f }, { 0.0f, 0.8f, 0.6f }, 0.24f, 0.12f, 0.0f, 1.0f, true);
	const V3 lean = { 0.0f, 0.90f, -0.44f }, f0 = { -4.8f, 1.7f, 2.9f }, f1 = { -13.4f, 1.6f, 2.5f }, g0 = { -11.8f, 3.6f, 6.7f }, g1 = { -15.6f, 3.6f, 6.7f };
	b.hidden = wreck;
	b.use(top, true);
	b.foil(f0, f1, between(f0, g0, 0.84f), between(f1, g1, 0.84f), lean, 0.55f, 0.24f, 0.0f, 0.74f);
	b.use(kInk, true);
	b.foil(between(f0, g0, 0.85f), between(f1, g1, 0.85f), g0, g1, lean, 0.25f, 0.14f);
	b.use(nuclear ? kStarRed : kInk, true);
	const V3 mark = { -10.6f, 2.68f, 4.4f }, finUp = { 0.0f, 0.44f, 0.90f };
	if (nuclear)
		trefoil(b, mark, kOnLeft, finUp, 0.75f);
	else
		b.starOn(mark, kOnLeft, finUp, 0.75f, 0.09f);
	b.hidden = false;
	if (nuclear) // one heavy bomb under its belly, banded in black and yellow
	{
		b.use(kBuffPaint);
		b.turned({ -6.4f, 0.0f, 0.75f }, { 5.4f, 0.0f, 0.75f }, { { 0.0f, 0.1f }, { 0.1f, 0.4f }, { 0.3f, 0.62f }, { 0.75f, 0.62f }, { 0.9f, 0.42f }, { 1.0f, 0.05f } }, 16);
		b.use(kHazard);
		b.turned({ -1.6f, 0.0f, 0.75f }, { 1.0f, 0.0f, 0.75f }, { { 0.0f, 0.62f }, { 0.02f, 0.68f }, { 0.98f, 0.68f }, { 1.0f, 0.62f } }, 16);
	}

	b.on("TEAM", "HOUSECOLOR01|CHASSIS"); // a sign on each wing, the back, the fins' rear edges
	outer(kTeam);
	if (nuclear)
		trefoil(b, { -7.6f, 7.5f, 2.34f }, kRight, kFore, 1.45f);
	else
		b.starOn({ -7.6f, 7.5f, 2.34f }, kRight, kFore, 1.5f, 0.09f);
	b.use(kTeam);
	b.over(shell, 3.3f, 5.95f, 0.205f, 0.295f, 0.1f);
	b.hidden = wreck;
	b.use(kTeam, true);
	b.foil(between(f0, g0, 0.04f), between(f1, g1, 0.04f), between(f0, g0, 0.84f), between(f1, g1, 0.84f), lean, 0.6f, 0.3f, 0.75f, 1.0f);
	b.hidden = false;
}
void shrike(Builder &b) { shrikeBody(b, false); }
void shrikeNuclear(Builder &b) { shrikeBody(b, true); }

// ---- the Yak: a heavy helicopter with a glazed nose and two rotors on one mast --------------

void yak(Builder &b)
{
	const bool wreck = b.wear == Burnt;
	if (wreck)
		b.fit = [](V3 p) { return V3{ p.x - 3.0f, p.y * 0.98f + 0.12f * (p.z - 6.0f), p.z - 1.2f - 0.12f * p.y }; };
	b.plates = 1.5f;
	b.on("HULL", "CHASSIS|HULL");
	b.use(kMoss);
	auto tube = [](float x, float w, float low, float top, float p = 3.4f) { return Builder::oval(x, 0.0f, (low + top) * 0.5f, w, (top - low) * 0.5f, (top - low) * 0.5f, p, 24); };
	const Rings shell = { tube(26.4f, 2.6f, 3.9f, 8.2f, 2.6f), tube(25.0f, 4.4f, 2.5f, 10.0f, 2.8f), tube(21.5f, 5.9f, 1.4f, 11.9f), tube(15.0f, 6.6f, 0.9f, 13.2f), tube(4.0f, 6.8f, 0.8f, 13.6f), tube(-14.0f, 6.7f, 0.8f, 13.6f), tube(-22.0f, 5.4f, 3.6f, 13.4f), tube(-30.0f, 3.1f, 7.6f, 13.0f, 2.8f), tube(-41.6f, 1.7f, 9.8f, 12.9f, 2.4f) };
	b.skin(shell);
	b.use(kBuff);
	b.over(shell, 1.0f, 6.0f, 0.56f, 0.94f, 0.08f);
	b.use(kDeepMoss); // frames standing out
	for (float r : { 3.3f, 4.75f, 5.6f })
		b.over(shell, r, r + 0.05f, -0.05f, 0.55f, 0.16f);
	// The nose: a dark mask with six panes, two more under the chin.
	b.use(kSeam);
	b.over(shell, 0.25f, 2.15f, 0.02f, 0.48f, 0.08f);
	b.use(kPane, true);
	b.over(shell, 0.45f, 1.9f, 0.175f, 0.243f, 0.16f);
	b.over(shell, 0.45f, 1.9f, 0.105f, 0.165f, 0.16f);
	b.over(shell, 0.6f, 1.9f, 0.04f, 0.095f, 0.16f);
	b.over(shell, 0.35f, 0.95f, 0.84f, 0.93f, 0.14f);
	auto house = [](float z, float x0, float x1, float w, float cut) { return Ring{ { x0, -w, z }, { x1 - cut, -w, z }, { x1, -w + cut, z }, { x1, w - cut, z }, { x1 - cut, w, z }, { x0, w, z } }; };
	// Two engines beside the mast, breathing through round mouths with pale lips.
	b.use(kDeepMoss);
	b.block({ house(13.0f, -14.0f, 5.4f, 5.4f, 1.6f), house(14.6f, -13.0f, 4.6f, 4.9f, 1.4f), house(15.2f, -12.0f, 3.8f, 4.2f, 1.2f) });
	b.use(kMoss, true);
	b.turned({ 5.2f, 3.5f, 15.6f }, { -13.4f, 3.7f, 15.2f }, { { 0.0f, 1.35f }, { 0.06f, 1.75f }, { 0.55f, 1.8f }, { 0.8f, 1.5f }, { 0.82f, 1.25f }, { 1.0f, 1.1f } }, 18, false);
	b.use(kBuffPaint, true);
	b.turned({ 5.3f, 3.5f, 15.6f }, { 4.6f, 3.5f, 15.6f }, { { 0.0f, 1.1f }, { 0.05f, 1.4f }, { 1.0f, 1.62f } }, 18, false);
	b.use(kBore, true);
	b.turned({ 4.0f, 3.5f, 15.6f }, { 5.3f, 3.5f, 15.6f }, { { 1.0f, 1.12f }, { 0.2f, 0.9f }, { 0.0f, 0.0f } }, 18, false);
	b.turned({ -12.0f, 3.7f, 15.2f }, { -13.4f, 3.7f, 15.2f }, { { 1.0f, 1.1f }, { 0.6f, 0.9f }, { 0.0f, 0.0f } }, 16, false);
	b.smokes({ -13.8f, 3.7f, 15.2f }, 1.6f);
	b.smokes({ -13.8f, -3.7f, 15.2f }, 1.6f);
	b.use(kDeepMoss);
	b.block({ house(14.8f, -5.6f, 4.6f, 1.9f, 1.0f), house(17.2f, -3.8f, 2.6f, 1.5f, 0.9f) });
	// Wheels out on thin struts.
	b.use(kGunmetal, true);
	b.rod({ -13.0f, 5.4f, 6.4f }, { -13.0f, 10.4f, 2.6f }, 0.5f, 8);
	b.rod({ -8.4f, 5.4f, 3.0f }, { -13.0f, 10.4f, 2.4f }, 0.36f, 8);
	b.rod({ -17.4f, 5.2f, 3.4f }, { -13.0f, 10.4f, 2.4f }, 0.36f, 8);
	b.turned({ -13.0f, 10.4f, 5.6f }, { -13.0f, 10.4f, 1.6f }, { { 0.0f, 0.55f }, { 0.55f, 0.55f }, { 0.58f, 0.38f }, { 1.0f, 0.38f } }, 10);
	b.tyre({ -13.0f, 11.4f, 1.7f }, 2.3f, 1.5f, 10, kBuffPaint);
	b.use(kGunmetal);
	b.rod({ 17.4f, 0.0f, 2.6f }, { 17.4f, 0.0f, 0.9f }, 0.45f, 8);
	b.use(kGunmetal, true);
	b.tyre({ 17.4f, 0.85f, 0.9f }, 1.5f, 0.8f, 8, kBuffPaint);
	// Round windows; a sliding door; the ramp behind with its warning stripes.
	b.use(kSeam, true);
	for (float x : { -1.4f, -5.4f, -9.4f, -13.4f })
	{
		b.tint = kDeepMoss;
		b.turned({ x, 6.5f, 9.0f }, { x, 7.0f, 9.0f }, { { 0.0f, 1.05f }, { 0.8f, 1.05f }, { 1.0f, 0.9f } }, 14);
		b.tint = kPane;
		b.turned({ x, 6.5f, 9.0f }, { x, 7.06f, 9.0f }, { { 0.0f, 0.72f }, { 1.0f, 0.68f } }, 12);
	}
	b.tint = kDeepMoss;
	b.plaque({ 7.0f, 6.68f, 7.0f }, kOnLeft, kUp, 5.4f, 7.4f, 0.22f, 0.08f);
	b.tint = kPane;
	b.plaque({ 7.0f, 6.88f, 8.7f }, kOnLeft, kUp, 2.6f, 1.9f, 0.1f);
	b.use(kDeepMoss);
	b.plaque({ -18.4f, 0.0f, 2.35f }, kOnBack, { -8.0f, 0.0f, 2.8f }, 7.6f, 7.0f, 0.3f, 0.08f);
	b.use(kHazard);
	b.plaque({ -20.8f, 0.0f, 3.25f }, kOnBack, { -8.0f, 0.0f, 2.8f }, 7.4f, 1.2f, 0.4f);
	b.use(kMoss, true);
	redStar(b, { -18.2f, 6.1f, 8.3f }, { -1.0f, -0.16f, 0.0f }, kUp, 1.9f);

	// The tail: a level plane, a fin standing on each end of it, a strut under each half.
	const V3 h0 = { -35.6f, 1.0f, 12.3f }, h1 = { -42.6f, 1.0f, 12.3f }, i0 = { -37.4f, 10.2f, 12.7f }, i1 = { -42.4f, 10.2f, 12.7f }, f0 = { -36.4f, 10.2f, 9.6f }, f1 = { -42.6f, 10.2f, 10.2f }, g0 = { -40.2f, 10.2f, 18.0f }, g1 = { -43.9f, 10.2f, 18.0f };
	b.hidden = wreck;
	b.use(kMoss, true);
	b.foil(h0, h1, i0, i1, kUp, 1.0f, 0.7f, 0.0f, 0.72f);
	b.tint = kBuffPaint;
	b.foil(f0, f1, g0, g1, kLeft, 0.75f, 0.4f, 0.0f, 0.70f);
	b.use(kBuff, true);
	b.foil(between(h0, i0, 0.12f), between(h1, i1, 0.12f), between(h0, i0, 0.9f), between(h1, i1, 0.9f), kUp, 1.0f, 0.7f, 0.73f, 1.0f);
	b.use(kGunmetal, true);
	b.rod({ -36.6f, 1.2f, 10.0f }, { -39.4f, 7.0f, 12.3f }, 0.25f, 6);
	redStar(b, { -39.4f, 10.5f, 13.0f }, kOnLeft, kUp, 1.35f, false);
	b.hidden = false;

	b.on("TEAM", "HOUSECOLOR01|CHASSIS|HULL"); // a stripe along each shoulder, the fins' rear edges
	b.use(kTeam);
	b.over(shell, 3.1f, 4.9f, 0.065f, 0.105f, 0.16f);
	b.over(shell, 3.1f, 4.9f, 0.395f, 0.435f, 0.16f);
	b.hidden = wreck;
	b.use(kTeam, true);
	b.foil(f0, f1, g0, g1, kLeft, 0.85f, 0.46f, 0.71f, 1.0f);
	b.hidden = false;

	// Two rotors on one mast, turning against each other: here only their heads.
	auto rotor = [&](const char *name, const char *joint, V3 at, float turn, float foot) {
		b.on(name, joint);
		b.use(kGunmetal);
		b.turned(at - kUp * foot, at + kUp * 0.7f, { { 0.0f, 0.62f }, { 0.55f, 0.62f }, { 0.6f, 1.5f }, { 0.85f, 1.5f }, { 1.0f, 0.9f } }, 16);
		for (int i = 0; i < 3; ++i)
		{
			const float a = (turn + 120.0f * static_cast<float>(i)) * 0.0174533f;
			const V3 way = { std::cos(a), std::sin(a), 0.0f };
			b.tint = kScorched;
			b.turned(at + way * 1.1f, at + way * 5.4f, { { 0.0f, 0.55f }, { 0.4f, 0.5f }, { 0.45f, 0.68f }, { 0.6f, 0.68f }, { 0.65f, 0.4f }, { 1.0f, 0.25f } }, 8);
			b.tint = kOchre;
			b.turned(at + way * 3.0f, at + way * 3.7f, { { 0.0f, 0.72f }, { 1.0f, 0.72f } }, 8);
		}
	};
	rotor("ROTORLOW", "PROPELLER01", { -0.8f, -0.1f, 19.5f }, 30.0f, 3.1f);
	rotor("ROTORTOP", "PROPELLER02", { -0.6f, -0.2f, 23.6f }, 90.0f, 3.4f);
	// A light gun under the nose.
	b.on("CHINGUN", "MINIGUN");
	b.use(kDeepMoss);
	b.turned({ 26.2f, 0.0f, 5.4f }, { 26.2f, 0.0f, 3.2f }, { { 0.0f, 0.6f }, { 0.4f, 0.95f }, { 1.0f, 0.7f } }, 12);
	b.use(kGunmetal);
	for (int i = 0; i < 4; ++i)
	{
		const float a = 1.5707963f * static_cast<float>(i);
		b.rod({ 26.2f, 0.2f * std::cos(a), 3.2f + 0.2f * std::sin(a) }, { 28.6f, 0.2f * std::cos(a), 2.2f + 0.2f * std::sin(a) }, 0.12f, 6);
	}
	b.on("BOMBWING", "BOMBWING", "BOMBWING"); // stub wings with a canister each, when it carries them
	b.use(kMoss, true);
	b.foil({ -5.0f, 6.4f, 9.2f }, { -13.6f, 6.4f, 9.2f }, { -6.8f, 15.6f, 9.0f }, { -12.2f, 15.6f, 9.0f }, kUp, 0.9f, 0.6f);
	b.use(kDeepMoss, true);
	b.turned({ -13.0f, 13.4f, 7.4f }, { -5.0f, 13.4f, 7.4f }, { { 0.0f, 0.2f }, { 0.15f, 0.9f }, { 0.8f, 0.9f }, { 1.0f, 0.1f } }, 14);
	b.hidden = false;
}

// Galleries on its flanks for soldiers to fire from.
void yakGalleries(Builder &b)
{
	b.on("GALLERY", "BUNKER01");
	b.use(kPlate, true);
	b.beam({ { 6.0f, 3.2f }, { 8.2f, 3.6f }, { 9.0f, 4.8f }, { 9.0f, 9.6f }, { 8.3f, 11.0f }, { 6.0f, 11.6f } }, 1.0f, 12.3f, 0.25f);
	b.use(kBore, true);
	for (float x : { 3.3f, 6.65f, 10.0f })
	{
		b.tint = kPlateDark;
		b.plaque({ x, 9.0f, 7.9f }, kOnLeft, kUp, 2.7f, 1.9f, 0.32f, 0.1f);
		b.tint = kBore;
		b.plaque({ x, 9.3f, 7.9f }, kOnLeft, kUp, 1.9f, 0.8f, 0.06f);
	}
	b.tint = kBag; // sandbags along the top
	for (int i = 0; i < 5; ++i)
		b.turned({ 1.4f + 2.15f * static_cast<float>(i), 7.9f, 11.6f }, { 3.4f + 2.15f * static_cast<float>(i), 7.9f, 11.6f }, { { 0.0f, 0.4f }, { 0.15f, 0.72f }, { 0.85f, 0.72f }, { 1.0f, 0.4f } }, 8);
	b.tint = kGunmetal;
	b.plate({ { 2.0f, 7.4f }, { 11.3f, 7.4f }, { 11.3f, 9.3f }, { 2.0f, 9.3f } }, 3.2f, 3.6f, 0.06f); // a step along its foot
	b.tint = kTeam;
	b.plaque({ 6.65f, 9.0f, 5.6f }, kOnLeft, kUp, 10.2f, 1.1f, 0.18f, 0.06f);
}

// Two rotary guns slung under the chin.
void yakGuns(Builder &b)
{
	b.on("NECK", "TURRET01");
	b.use(kPlate);
	b.turned({ 23.4f, 0.0f, 5.7f }, { 23.4f, 0.0f, -0.6f }, { { 0.0f, 1.9f }, { 0.12f, 1.9f }, { 0.2f, 1.2f }, { 0.75f, 1.1f }, { 0.8f, 1.6f }, { 1.0f, 1.5f } }, 16);
	b.on("YOKE", "TURRETEL");
	b.use(kPlateDark);
	b.slab({ { 21.8f, -1.2f }, { 24.6f, -1.8f }, { 25.2f, 0.6f }, { 22.6f, 1.6f } }, -3.6f, 3.6f, 0.2f);
	b.use(kPlate, true);
	b.slab({ { 21.4f, -1.4f }, { 24.4f, -2.4f }, { 25.6f, 0.2f }, { 23.0f, 2.3f }, { 21.6f, 1.6f } }, 3.2f, 4.0f, 0.12f);
	b.use(kOchre);
	b.rod({ 23.4f, -4.1f, 0.1f }, { 23.4f, 4.1f, 0.1f }, 0.45f, 10);
	const char *guns[2] = { "BARRELR", "BARRELL" }, *joints[2] = { "BARREL01", "BARREL02" }, *rings[2] = { "RINGR", "RINGL" }, *colours[2] = { "HOUSECOLORUP01", "HOUSECOLORUP02" };
	for (int k = 0; k < 2; ++k)
	{
		const V3 at = { 22.2f, k ? 2.17f : -2.08f, -0.1f };
		b.on(guns[k], joints[k]);
		b.aim(at, -21.7f);
		b.use(kGunmetal);
		b.turned({ 1.6f, 0.0f, 0.0f }, { 3.6f, 0.0f, 0.0f }, { { 0.0f, 0.7f }, { 0.1f, 0.85f }, { 0.9f, 0.85f }, { 1.0f, 0.6f } }, 14);
		for (int i = 0; i < 6; ++i)
		{
			const float a = 1.0471976f * static_cast<float>(i);
			b.turned({ 3.4f, 0.5f * std::cos(a), 0.5f * std::sin(a) }, { 7.9f, 0.5f * std::cos(a), 0.5f * std::sin(a) }, { { 0.0f, 0.17f }, { 0.9f, 0.15f }, { 0.91f, 0.21f }, { 1.0f, 0.21f } }, 6);
		}
		b.tint = kScorched;
		b.turned({ 5.0f, 0.0f, 0.0f }, { 5.4f, 0.0f, 0.0f }, { { 0.0f, 0.72f }, { 1.0f, 0.72f } }, 14);
		b.on(rings[k], colours[k]);
		b.aim(at, -21.7f);
		b.use(kTeam);
		b.turned({ 6.3f, 0.0f, 0.0f }, { 7.0f, 0.0f, 0.0f }, { { 0.0f, 0.74f }, { 0.1f, 0.82f }, { 0.9f, 0.82f }, { 1.0f, 0.74f } }, 14);
	}
	b.level();
}

// Loudspeakers on brackets at both sides: horns to the front, the side and the back.
void yakSpeakers(Builder &b)
{
	for (int k = 0; k < 2; ++k)
	{
		const float s = k ? -1.0f : 1.0f;
		b.on(k ? "SPEAKERR" : "SPEAKERL", k ? "SPEAKERUP02" : "SPEAKERUP01");
		b.use(kGunmetal);
		b.rod({ 0.0f, s * 6.6f, 4.2f }, { 0.0f, s * 9.8f, 4.2f }, 0.4f, 8);
		b.box(-1.0f, 1.0f, std::min(s * 8.6f, s * 10.8f), std::max(s * 8.6f, s * 10.8f), 2.9f, 5.7f, 0.15f);
		auto horn = [&](V3 way) {
			const V3 at = { 0.0f, s * 10.2f, 4.2f }, tip = at + way;
			b.tint = kDustGrey;
			b.turned(at, tip, { { 0.0f, 0.45f }, { 0.35f, 0.6f }, { 0.7f, 1.1f }, { 0.94f, 1.85f }, { 1.0f, 1.9f } }, 16, false);
			b.tint = kPlateDark;
			b.turned(at, tip, { { 1.0f, 1.9f }, { 1.02f, 1.78f }, { 0.98f, 1.66f } }, 16, false);
			b.tint = kBore;
			b.turned(at, tip, { { 0.98f, 1.66f }, { 0.75f, 0.9f }, { 0.6f, 0.0f } }, 16, false);
		};
		horn({ 4.2f, 0.0f, 0.0f });
		horn({ -4.2f, 0.0f, 0.0f });
		horn({ 0.0f, s * 2.9f, 0.0f });
		b.tint = kTeam;
		b.box(-1.15f, 1.15f, std::min(s * 8.4f, s * 11.0f), std::max(s * 8.4f, s * 11.0f), 5.6f, 6.2f, 0.12f);
	}
}

// A rotor torn off: one blade whole, one snapped, the third gone at the root.
void yakRotor(Builder &b)
{
	b.on("ROTOR", "PROPELLER02");
	b.use(kGunmetal);
	b.turned({ 0.0f, 0.0f, -0.7f }, { 0.0f, 0.0f, 0.9f }, { { 0.0f, 0.7f }, { 0.3f, 1.5f }, { 0.75f, 1.5f }, { 1.0f, 0.7f } }, 14);
	for (float s : { 1.0f, -1.0f })
	{
		b.tint = kScorched;
		b.turned({ 0.0f, s * 1.0f, 0.1f }, { 0.0f, s * 4.6f, 0.1f }, { { 0.0f, 0.55f }, { 0.5f, 0.65f }, { 1.0f, 0.3f } }, 8);
	}
	b.turned({ -0.8f, 0.0f, 0.1f }, { -2.8f, 0.0f, 0.2f }, { { 0.0f, 0.55f }, { 1.0f, 0.35f } }, 8);
	b.tint = kSeam;
	b.foil({ 1.3f, 4.0f, 0.1f }, { -1.3f, 4.0f, 0.1f }, { 1.3f, 33.6f, 0.0f }, { -1.3f, 33.6f, 0.0f }, kUp, 0.45f, 0.35f);
	b.foil({ 1.3f, -4.0f, 0.1f }, { -1.3f, -4.0f, 0.1f }, { 1.0f, -13.2f, 0.5f }, { -1.2f, -11.4f, 0.3f }, kUp, 0.45f, 0.35f);
	b.tint = kOchre;
	b.foil({ 1.3f, 33.7f, 0.0f }, { -1.3f, 33.7f, 0.0f }, { 1.0f, 37.0f, 0.0f }, { -1.2f, 37.0f, 0.0f }, kUp, 0.36f, 0.3f);
}

// ---- the Pelican: a deep-bellied transport with four propellers ------------------------------------

void pelican(Builder &b)
{
	const bool wreck = b.wear == Burnt;
	if (wreck)
		b.fit = [](V3 p) { return V3{ p.x, p.y, p.z + 0.02f * p.y }; };
	const float m = 0.7f; // the original stands a little to the left
	b.plates = 2.2f;
	b.on("HULL", "CHASSIS");
	b.use(kMoss);
	auto tube = [m](float x, float w, float low, float top, float p = 2.7f) { return Builder::oval(x, m, (low + top) * 0.5f, w, (top - low) * 0.5f, (top - low) * 0.5f, p, 24); };
	const Rings shell = { tube(40.0f, 1.6f, 4.4f, 7.6f, 2.0f), tube(37.4f, 3.6f, 2.4f, 9.6f, 2.2f), tube(33.0f, 5.2f, 0.8f, 12.0f, 2.5f), tube(27.0f, 5.9f, 0.2f, 13.4f), tube(10.0f, 6.1f, 0.1f, 13.6f), tube(-10.0f, 6.1f, 0.1f, 13.6f), tube(-20.4f, 6.0f, 0.3f, 13.6f), tube(-31.0f, 4.9f, 3.9f, 13.4f), tube(-44.0f, 2.7f, 8.0f, 12.6f, 2.4f), tube(-53.6f, 0.7f, 10.6f, 12.0f, 2.0f) };
	b.skin(shell);
	b.use(kBuff);
	b.over(shell, 1.0f, 7.4f, 0.57f, 0.93f, 0.1f);
	b.use(kDeepMoss);
	const Rings glass = { tube(41.5f, 0.4f, 5.5f, 6.5f, 2.0f), tube(41.0f, 1.0f, 5.0f, 7.0f, 2.0f), tube(39.95f, 1.7f, 4.3f, 7.7f, 2.0f) };
	b.tint = kPane;
	b.skin(glass);
	b.tint = kDeepMoss;
	for (float a : { 0.0f, 0.125f, 0.25f, 0.375f, 0.5f, 0.625f, 0.75f, 0.875f })
		b.over(glass, 0.6f, 2.0f, a - 0.014f, a + 0.014f, 0.09f);
	b.use(kSeam); // the flight deck: a mask, panes in it, and a glazed chin
	b.over(shell, 1.12f, 2.35f, 0.07f, 0.43f, 0.08f);
	b.use(kPane);
	for (float a : { 0.095f, 0.165f, 0.2575f, 0.34f })
		b.over(shell, 1.3f, 2.1f, a, a + (a < 0.1f || a > 0.3f ? 0.055f : 0.077f), 0.18f);
	b.over(shell, 0.3f, 1.35f, 0.66f, 0.745f, 0.18f);
	b.over(shell, 0.3f, 1.35f, 0.755f, 0.84f, 0.18f);
	b.use(kMoss); // the ramp's frame, and the dark hold over it
	b.slab({ { -30.5f, 3.85f }, { -20.4f, 0.45f }, { -19.0f, 0.4f }, { -19.0f, 3.6f }, { -30.5f, 6.4f } }, m - 5.0f, m + 5.0f, 0.12f);
	b.use(kBore);
	b.plaque({ -25.4f, m, 2.13f }, kOnBack, { -10.1f, 0.0f, 3.4f }, 8.6f, 9.6f, 0.03f);
	for (float s : { 1.0f, -1.0f })
	{
		auto y = [&](float d) { return m + s * d; };
		for (int i = 0; i < 5; ++i)
		{
			const float x = 24.0f - 9.5f * static_cast<float>(i);
			b.use(kDeepMoss);
			b.turned({ x, y(5.6f), 8.6f }, { x, y(6.2f), 8.6f }, { { 0.0f, 1.0f }, { 0.8f, 1.0f }, { 1.0f, 0.85f } }, 14);
			b.use(kPane);
			b.turned({ x, y(5.6f), 8.6f }, { x, y(6.26f), 8.6f }, { { 0.0f, 0.68f }, { 1.0f, 0.65f } }, 12);
		}
		b.use(kMoss); // blisters over the wheels
		b.skin({ Builder::oval(8.4f, y(5.4f), 2.4f, 0.6f, 0.8f, 1.0f, 2.4f, 16), Builder::oval(5.0f, y(5.8f), 2.5f, 2.2f, 2.2f, 2.3f, 2.8f, 16), Builder::oval(-10.0f, y(5.8f), 2.5f, 2.2f, 2.2f, 2.3f, 2.8f, 16), Builder::oval(-15.0f, y(5.4f), 2.4f, 0.6f, 0.8f, 1.0f, 2.4f, 16) });
		// The wing leaves the shoulders, dips to the engines and runs level from there.
		const V3 a0 = { 8.6f, y(3.4f), 12.6f }, a1 = { -11.0f, y(3.4f), 12.2f }, k0 = { 7.4f, y(19.2f), 9.6f }, k1 = { -10.4f, y(19.2f), 9.4f }, t0 = { -3.6f, y(54.6f), 9.2f }, t1 = { -10.0f, y(54.6f), 9.1f };
		b.use(kMoss);
		b.foil(a0, a1, k0, k1, kUp, 2.0f, 1.7f, 0.0f, 0.8f);
		b.hidden = wreck; // torn off outside the inner engines
		b.foil(k0, k1, t0, t1, kUp, 1.7f, 0.7f, 0.0f, 0.8f);
		b.hidden = false;
		b.use(kBuff);
		b.foil(between(a0, k0, 0.2f), between(a1, k1, 0.2f), between(a0, k0, 0.97f), between(a1, k1, 0.97f), kUp, 1.95f, 1.7f, 0.81f, 1.0f);
		b.hidden = wreck;
		b.foil(between(k0, t0, 0.02f), between(k1, t1, 0.02f), between(k0, t0, 0.5f), between(k1, t1, 0.5f), kUp, 1.7f, 1.2f, 0.81f, 1.0f);
		b.foil(between(k0, t0, 0.52f), between(k1, t1, 0.52f), between(k0, t0, 0.97f), between(k1, t1, 0.97f), kUp, 1.2f, 0.72f, 0.81f, 1.0f);
		b.use(kRed); // a lamp on its end
		b.box(-7.8f, -5.6f, y(54.5f) - 0.4f, y(54.5f) + 0.4f, 9.0f, 9.7f, 0.12f);
		b.hidden = false;
		for (int e = 0; e < 2; ++e)
		{
			const float x = e ? 11.8f : 15.7f, d = e ? 33.65f : 19.2f, z = e ? 7.65f : 8.05f;
			b.hidden = wreck && e;
			b.use(kMoss);
			b.skin({ Builder::oval(x - 1.4f, y(d), z, 1.25f, 1.25f, 1.45f, 2.3f, 18), Builder::oval(x - 3.6f, y(d), z, 1.8f, 1.8f, 2.1f, 2.4f, 18), Builder::oval(x - 10.0f, y(d), z + 0.3f, 1.8f, 1.8f, 1.9f, 2.4f, 18), Builder::oval(x - 20.0f, y(d), z + 1.0f, 1.1f, 1.1f, 1.2f, 2.2f, 18), Builder::oval(x - 25.0f, y(d), z + 1.4f, 0.3f, 0.3f, 0.3f, 2.0f, 18) });
			b.use(kScorched);
			b.turned({ x - 5.0f, y(d + 1.7f), z - 0.4f }, { x - 9.0f, y(d + 2.4f), z - 0.4f }, { { 0.0f, 0.5f }, { 1.0f, 0.55f }, { 1.0f, 0.4f }, { 0.9f, 0.0f } }, 10, false);
			b.use(kBore);
			b.plaque({ x - 1.75f, y(d), z - 1.75f }, kOnFront, { 0.35f, 0.0f, 1.0f }, 1.9f, 0.8f, 0.5f, 0.1f);
			b.use(kBuffPaint);
			b.turned({ x - 1.5f, y(d), z }, { x + 1.8f, y(d), z }, { { 0.0f, 1.2f }, { 0.4f, 1.1f }, { 0.8f, 0.6f }, { 1.0f, 0.05f } }, 16);
			b.hidden = wreck;
			b.use(kSeam);
			for (int i = 0; i < 4; ++i) // short of the blur the game draws
			{
				const float a = 1.5707963f * static_cast<float>(i) + 0.4f, c = std::cos(a), q = std::sin(a);
				for (float f : { 1.0f, -1.0f })
					b.plaque({ x, y(d) + c * 3.4f, z + q * 3.4f }, V3{ 0.5f, -q, c } * f, { 0.0f, c, q }, 0.9f, 5.4f, 0.08f);
			}
			b.hidden = false;
		}
		b.use(kMoss); // the tailplane
		const V3 h0 = { -42.6f, y(1.6f), 11.0f }, h1 = { -52.4f, y(1.2f), 11.0f }, i0 = { -46.8f, y(20.0f), 11.6f }, i1 = { -52.2f, y(20.0f), 11.6f };
		b.foil(h0, h1, i0, i1, kUp, 1.1f, 0.5f, 0.0f, 0.72f);
		b.use(kBuff);
		b.foil(between(h0, i0, 0.06f), between(h1, i1, 0.06f), between(h0, i0, 0.96f), between(h1, i1, 0.96f), kUp, 1.1f, 0.5f, 0.73f, 1.0f);
	}
	const V3 f0 = { -31.0f, m, 12.6f }, f1 = { -52.6f, m, 11.6f }, g0 = { -46.0f, m, 27.4f }, g1 = { -53.6f, m, 27.4f };
	b.hidden = wreck;
	b.use(kMoss);
	b.foil(f0, f1, g0, g1, kLeft, 1.5f, 0.5f, 0.0f, 0.72f);
	b.use(kBuff);
	b.foil(between(f0, g0, 0.08f), between(f1, g1, 0.08f), between(f0, g0, 0.95f), between(f1, g1, 0.95f), kLeft, 1.45f, 0.55f, 0.73f, 1.0f);
	b.hidden = false;
	// Red seals with a star before the wing and on it.
	b.use(kMoss);
	for (float s : { 1.0f, -1.0f })
		seal(b, { 18.6f, m + s * 5.98f, 5.2f }, { -s, 0.0f, 0.0f }, kUp, 2.0f, kStarRed, kGold);
	b.hidden = wreck;
	seal(b, { -1.4f, m + 28.0f, 10.75f }, kRight, kFore, 2.6f, kStarRed, kGold);
	seal(b, { -1.4f, m - 28.0f, 10.75f }, kRight, kFore, 2.6f, kStarRed, kGold);
	b.hidden = false;

	b.on("TEAM", "HOUSECOLOR01|CHASSIS"); // a belt behind the wing, a wedge near each wing's end
	b.use(kTeam);
	b.over(shell, 5.15f, 5.6f, -0.07f, 0.57f, 0.18f);
	b.hidden = wreck;
	for (float s : { 1.0f, -1.0f })
	{
		const V3 k0 = { 7.4f, m + s * 19.2f, 9.6f }, k1 = { -10.4f, m + s * 19.2f, 9.4f }, t0 = { -3.6f, m + s * 54.6f, 9.2f }, t1 = { -10.0f, m + s * 54.6f, 9.1f };
		auto top = [&](float t, float c) { const V3 p = between(between(k0, t0, t), between(k1, t1, t), c); return P2{ m + s * 47.0f - p.y, p.x }; };
		Line wedge = { top(0.66f, 0.1f), top(0.92f, 0.1f), top(0.92f, 0.74f) };
		if (s < 0.0f)
			std::reverse(wedge.begin(), wedge.end());
		b.plaque({ 0.0f, m + s * 47.0f, 9.5f }, { 0.0f, -1.0f, s * 0.014f }, kFore, wedge, 0.3f);
	}
	b.hidden = false;
}
// The ramp under its tail, hinged in front.
void pelicanRamp(Builder &b)
{
	b.on("RAMP", "DOOR01");
	b.use(kBuff);
	b.slab({ { -30.5f, 3.35f }, { -20.7f, 0.0f }, { -20.5f, 0.35f }, { -30.4f, 3.75f } }, -4.3f, 4.9f, 0.08f);
	b.use(kDeepMoss);
	const V3 way = unit(V3{ -9.8f, 0.0f, 3.4f });
	for (int i = 0; i < 5; ++i)
		b.plaque(V3{ -21.8f, 0.3f, 0.36f } + way * (1.75f * static_cast<float>(i)), kOnBack, way, 8.6f, 0.4f, 0.24f, 0.05f);
	b.use(kHazard);
	b.plaque({ -29.8f, 0.3f, 3.1f }, kOnBack, way, 9.0f, 0.9f, 0.3f);
}

// ---- the Anvil: a carpet bomber, long and slim, its engines slung in pairs, one tall fin ------------

void anvil(Builder &b)
{
	const bool wreck = b.wear == Burnt;
	const float m = -0.4f;
	b.plates = 2.6f;
	b.on("HULL", "CHASSIS");
	b.use(kMoss);
	auto tube = [m](float x, float w, float low, float top, float p = 2.6f) { return Builder::oval(x, m, (low + top) * 0.5f, w, (top - low) * 0.5f, (top - low) * 0.5f, p, 24); };
	const Rings shell = { tube(48.8f, 2.3f, 5.0f, 9.4f, 2.0f), tube(45.0f, 3.8f, 3.6f, 11.4f, 2.2f), tube(37.0f, 4.6f, 2.6f, 12.7f), tube(24.0f, 4.9f, 2.3f, 13.0f), tube(-10.0f, 4.9f, 2.2f, 13.0f), tube(-34.0f, 4.7f, 2.8f, 12.8f), tube(-54.0f, 3.0f, 5.8f, 12.2f), tube(-66.0f, 1.5f, 7.4f, 10.6f, 2.1f) };
	b.skin(shell);
	b.use(kPane); // a nose of glass in frames, a gunner's one behind
	const Rings glass = { tube(52.6f, 0.4f, 6.7f, 7.6f, 2.0f), tube(51.8f, 1.3f, 5.8f, 8.5f, 2.0f), tube(50.4f, 1.95f, 5.2f, 9.1f, 2.0f), tube(48.7f, 2.32f, 4.95f, 9.45f, 2.0f) };
	b.skin(glass);
	b.use(kDeepMoss);
	for (float a : { 0.0f, 0.125f, 0.25f, 0.375f, 0.5f, 0.625f, 0.75f, 0.875f })
		b.over(glass, 0.6f, 3.0f, a - 0.012f, a + 0.012f, 0.09f);
	b.over(glass, 1.9f, 2.15f, 0.0f, 0.5f, 0.1f);
	b.over(glass, 1.9f, 2.15f, 0.5f, 1.0f, 0.1f);
	b.use(kPane);
	b.turned({ -65.6f, m, 9.0f }, { -68.6f, m, 9.0f }, { { 0.0f, 1.5f }, { 0.5f, 1.3f }, { 1.0f, 0.3f } }, 14);
	b.use(kSeam);
	b.over(shell, 1.05f, 1.8f, 0.09f, 0.41f, 0.08f);
	b.use(kPane);
	for (float a : { 0.105f, 0.178f, 0.256f, 0.327f })
		b.over(shell, 1.18f, 1.66f, a, a + 0.066f, 0.18f);
	b.use(kBuff);
	b.over(shell, 0.2f, 3.35f, 0.58f, 0.92f, 0.1f);
	b.over(shell, 5.05f, 7.0f, 0.58f, 0.92f, 0.1f);
	b.use(kMoss); // a spine
	b.slab({ { -37.6f, 11.9f }, { 23.0f, 12.4f }, { 19.0f, 13.9f }, { -33.0f, 13.9f } }, m - 1.1f, m + 1.1f, 0.35f);
	b.use(kBore); // the bay, over its two doors
	b.box(-31.6f, -14.8f, m - 4.6f, m + 4.6f, 3.0f, 4.4f);
	for (float s : { 1.0f, -1.0f })
	{
		auto y = [&](float d) { return m + s * d; };
		const V3 a0 = { 19.0f, y(4.6f), 5.6f }, a1 = { -13.6f, y(4.6f), 5.6f }, k0 = { 6.0f, y(22.0f), 6.0f }, k1 = { -16.4f, y(22.0f), 6.0f }, t0 = { -22.6f, y(64.8f), 7.1f }, t1 = { -32.0f, y(64.8f), 7.1f };
		b.use(kMoss);
		b.foil(a0, a1, k0, k1, kUp, 2.6f, 2.0f, 0.0f, 0.8f);
		b.hidden = wreck; // torn off outside the inner engines
		b.foil(k0, k1, t0, t1, kUp, 2.0f, 0.8f, 0.0f, 0.8f);
		b.hidden = false;
		b.use(kBuff);
		b.foil(between(a0, k0, 0.1f), between(a1, k1, 0.1f), between(a0, k0, 0.97f), between(a1, k1, 0.97f), kUp, 2.6f, 2.0f, 0.81f, 1.0f);
		b.hidden = wreck;
		b.foil(between(k0, t0, 0.02f), between(k1, t1, 0.02f), between(k0, t0, 0.46f), between(k1, t1, 0.46f), kUp, 2.0f, 1.45f, 0.81f, 1.0f);
		b.foil(between(k0, t0, 0.48f), between(k1, t1, 0.48f), between(k0, t0, 0.96f), between(k1, t1, 0.96f), kUp, 1.45f, 0.85f, 0.81f, 1.0f);
		b.use(kDeepMoss);
		b.foil(between(k0, t0, 0.36f), between(k1, t1, 0.36f), between(k0, t0, 0.54f), between(k1, t1, 0.54f), kUp, 1.65f, 1.42f, 0.2f, 0.78f);
		b.use(kDeepMoss); // fences on the wing
		for (float t : { 0.30f, 0.62f })
		{
			const V3 p = between(k0, t0, t), q = between(k1, t1, t);
			b.slab({ { q.x + 3.0f, p.z + 0.2f }, { p.x - 0.6f, p.z + 0.2f }, { p.x - 1.6f, p.z + 2.0f }, { q.x + 4.0f, p.z + 1.6f } }, p.y - 0.16f, p.y + 0.16f, 0.04f);
		}
		for (int e = 0; e < 2; ++e)
		{
			const float x = e ? -4.8f : 7.0f, d = e ? 40.2f : 20.7f, z = 1.9f, top = e ? 6.4f : 5.9f;
			b.hidden = wreck && e;
			for (float side : { -1.9f, 1.9f }) // two side by side
			{
				const float o = y(d + side);
				b.use(kMoss);
				b.turned({ x + 5.2f, o, z }, { x - 9.0f, o, z }, { { 0.0f, 1.4f }, { 0.08f, 1.75f }, { 0.55f, 1.8f }, { 0.85f, 1.4f }, { 1.0f, 1.1f } }, 16, false);
				b.use(kBuffPaint);
				b.turned({ x + 5.4f, o, z }, { x + 4.6f, o, z }, { { 0.0f, 1.28f }, { 0.1f, 1.48f }, { 1.0f, 1.64f } }, 16, false);
				b.use(kBore);
				b.turned({ x + 3.4f, o, z }, { x + 5.4f, o, z }, { { 1.0f, 1.3f }, { 0.0f, 1.1f }, { 0.0f, 0.0f } }, 16, false);
				b.use(kScorched);
				b.turned({ x - 8.6f, o, z }, { x - 10.6f, o, z }, { { 0.0f, 1.1f }, { 1.0f, 0.75f }, { 0.9f, 0.55f }, { 0.4f, 0.0f } }, 14, false);
				b.turned({ x + 4.8f, o, z }, { x + 3.2f, o, z }, { { 0.0f, 0.05f }, { 0.5f, 0.45f }, { 1.0f, 0.6f } }, 12);
			}
			b.use(kMoss);
			b.box(x - 6.0f, x + 1.6f, y(d) - 0.7f, y(d) + 0.7f, z - 0.6f, z + 0.9f, 0.15f);
			b.slab({ { x - 6.0f, z + 0.7f }, { x + 1.6f, z + 0.7f }, { x - 2.0f, top }, { x - 9.0f, top } }, y(d) - 0.45f, y(d) + 0.45f, 0.1f);
		}
		b.hidden = wreck;
		seal(b, { -7.4f, y(27.0f), 7.2f }, kRight, kFore, 3.2f, kStarRed, kGold);
		b.hidden = false;
		// The level tail.
		const V3 h0 = { -51.6f, y(2.0f), 11.0f }, h1 = { -63.4f, y(1.4f), 11.0f }, i0 = { -56.8f, y(21.0f), 12.4f }, i1 = { -64.8f, y(21.0f), 12.4f };
		b.use(kMoss);
		b.foil(h0, h1, i0, i1, kUp, 1.3f, 0.8f, 0.0f, 0.72f);
		b.use(kBuff);
		b.foil(between(h0, i0, 0.05f), between(h1, i1, 0.05f), between(h0, i0, 0.95f), between(h1, i1, 0.95f), kUp, 1.3f, 0.8f, 0.73f, 1.0f);
	}
	const V3 f0 = { -44.0f, m, 11.6f }, f1 = { -64.6f, m, 10.4f }, g0 = { -61.0f, m, 25.0f }, g1 = { -67.8f, m, 25.0f };
	b.hidden = wreck;
	b.use(kMoss);
	b.foil(f0, f1, g0, g1, kLeft, 1.4f, 0.5f, 0.0f, 0.74f);
	b.use(kBuff);
	b.foil(between(f0, g0, 0.08f), between(f1, g1, 0.08f), between(f0, g0, 0.95f), between(f1, g1, 0.95f), kLeft, 1.4f, 0.55f, 0.75f, 1.0f);
	for (float s : { 1.0f, -1.0f })
	{
		b.use(kMoss);
		redStar(b, { -57.4f, m + s * 0.55f, 17.0f }, { -s, 0.0f, 0.0f }, kUp, 1.9f, false);
	}
	b.hidden = false;

	b.on("TEAM", "HOUSECOLOR01|CHASSIS");
	b.use(kTeam);
	b.over(shell, 5.15f, 6.7f, -0.04f, 0.13f, 0.16f); // the rear body's flanks
	b.over(shell, 5.15f, 6.7f, 0.37f, 0.54f, 0.16f);
	for (float s : { 1.0f, -1.0f })
	{
		auto y = [&](float d) { return m + s * d; };
		const V3 a0 = { 19.0f, y(4.6f), 5.6f }, a1 = { -13.6f, y(4.6f), 5.6f }, k0 = { 6.0f, y(22.0f), 6.0f }, k1 = { -16.4f, y(22.0f), 6.0f }, t0 = { -22.6f, y(64.8f), 7.1f }, t1 = { -32.0f, y(64.8f), 7.1f };
		const V3 out = { 0.35f, 0.0f, 0.0f }; // the wings' leading edges
		b.foil(between(a0, k0, 0.04f) + out, between(a1, k1, 0.04f), k0 + out, k1, kUp, 2.75f, 2.15f, 0.0f, 0.1f);
		b.hidden = wreck;
		b.foil(k0 + out, k1, between(k0, t0, 0.97f) + out, between(k1, t1, 0.97f), kUp, 2.15f, 0.95f, 0.0f, 0.13f);
		b.hidden = false;
	}
	// The bay's doors, each hung on its outer edge.
	for (int k = 0; k < 2; ++k)
	{
		const float s = k ? -1.0f : 1.0f;
		b.on(k ? "DOORR" : "DOORL", k ? "DOOR02" : "DOOR01");
		b.use(kBuff);
		const float y0 = k ? -0.25f : 0.1f, y1 = s * 5.8f;
		auto end = [&](float x) { return Ring{ { x, y1, 4.35f }, { x, y0, 0.1f }, { x, y0, 0.55f }, { x, y1, 4.75f } }; };
		b.block({ end(-31.9f), end(-14.6f) });
		b.use(kDeepMoss);
		const V3 down = unit(V3{ 0.0f, y0 - y1, -4.25f }), middle = { 0.0f, (y0 + y1) * 0.5f, 2.22f };
		for (float x : { -30.6f, -23.2f, -15.9f })
			b.plaque(middle + V3{ x, 0.0f, 0.0f }, V3{ -s, 0.0f, 0.0f }, down * -1.0f, 0.7f, 6.4f, 0.25f, 0.05f);
	}
}

// ---- the Mule: a supply truck with a snub cab and a deep staked bed -------------------------------

void mule(Builder &b)
{
	const bool wreck = b.wear == Burnt;
	if (wreck)
		b.fit = [](V3 p) { return V3{ p.x, p.y, p.z - 0.9f - 0.05f * p.y + 0.02f * p.x }; };
	b.on("HULL", "NVSSUPPLYTK");
	b.use(kDark, true);
	b.box(-16.8f, 14.6f, 1.7f, 2.9f, 2.7f, 4.6f, 0.1f);
	b.use(kGunmetal);
	for (float x : { 10.0f, -6.3f, -12.3f })
	{
		b.rod({ x, -5.4f, 2.6f }, { x, 5.4f, 2.6f }, 0.5f, 8);
		b.turned({ x - 1.2f, 0.0f, 2.6f }, { x + 1.2f, 0.0f, 2.6f }, { { 0.0f, 0.5f }, { 0.3f, 1.1f }, { 0.7f, 1.1f }, { 1.0f, 0.5f } }, 12);
	}
	// A snub cab, its brow leaning out over the panes.
	b.use(kPlate);
	b.slab({ { 5.6f, 4.4f }, { 14.6f, 4.4f }, { 16.0f, 5.0f }, { 16.0f, 8.6f }, { 14.9f, 9.6f }, { 5.6f, 9.6f } }, -6.6f, 6.6f, 0.7f);
	b.slab({ { 5.6f, 12.4f }, { 14.4f, 12.4f }, { 14.8f, 12.8f }, { 14.0f, 13.7f }, { 12.4f, 14.2f }, { 7.2f, 14.2f }, { 5.6f, 13.5f } }, -6.4f, 6.4f, 0.75f);
	b.use(kPane);
	b.slab({ { 6.0f, 9.4f }, { 14.6f, 9.4f }, { 13.9f, 12.6f }, { 6.0f, 12.6f } }, -6.0f, 6.0f, 0.1f);
	b.use(kPlate, true);
	b.slab({ { 5.6f, 9.4f }, { 6.8f, 9.4f }, { 6.8f, 12.6f }, { 5.6f, 12.6f } }, 5.2f, 6.35f, 0.1f);
	b.slab({ { 10.2f, 9.4f }, { 10.9f, 9.4f }, { 10.8f, 12.6f }, { 10.1f, 12.6f } }, 5.7f, 6.3f, 0.08f);
	b.slab({ { 14.1f, 9.4f }, { 14.95f, 9.4f }, { 14.25f, 12.6f }, { 13.4f, 12.6f } }, 5.3f, 6.2f, 0.08f);
	b.use(kPlate);
	b.slab({ { 14.4f, 9.4f }, { 14.9f, 9.4f }, { 14.2f, 12.6f }, { 13.7f, 12.6f } }, -0.3f, 0.3f, 0.08f);
	b.box(5.0f, 5.8f, -6.2f, 6.2f, 5.0f, 12.8f, 0.15f);
	b.use(kPlate, true); // arches over the front wheels
	b.slab({ { 5.8f, 3.2f }, { 6.9f, 3.2f }, { 7.7f, 5.4f }, { 12.3f, 5.4f }, { 13.2f, 3.2f }, { 15.4f, 3.2f }, { 15.6f, 5.2f }, { 13.2f, 6.7f }, { 7.0f, 6.7f }, { 5.8f, 5.6f } }, 5.0f, 7.5f, 0.2f);
	b.use(kPlateDark); // the grille: a broad mouth with a star in it
	b.plaque({ 16.0f, 0.0f, 6.9f }, kOnFront, kUp, 5.0f, 2.6f, 0.2f, 0.08f);
	b.use(kGrille);
	for (int i = 0; i < 4; ++i)
		b.plaque({ 16.2f, 0.0f, 6.0f + 0.6f * static_cast<float>(i) }, kOnFront, kUp, 4.6f, 0.26f, 0.12f);
	redStar(b, { 16.25f, 0.0f, 6.9f }, kOnFront, kUp, 1.0f);
	b.use(kPlateDark);
	b.slab({ { 15.4f, 2.6f }, { 17.2f, 2.8f }, { 17.2f, 4.3f }, { 15.4f, 4.5f } }, -7.2f, 7.2f, 0.25f);
	b.use(kHazard, true);
	b.plaque({ 17.2f, 4.9f, 3.55f }, kOnFront, kUp, 4.0f, 1.0f, 0.06f);
	lamps(b, 16.0f, 4.6f, 7.2f, 1.5f, 1.3f);
	b.use(kSeam, true); // mirrors, steps, a spare wheel behind the cab
	b.box(13.6f, 13.9f, 6.6f, 7.9f, 10.0f, 12.2f, 0.06f);
	b.box(8.4f, 11.4f, 6.4f, 7.5f, 4.2f, 4.5f, 0.05f);
	for (float s : { 1.0f, -1.0f })
	{
		b.use(kScorched);
		b.turned({ 4.7f, s * 5.5f, 5.0f }, { 4.7f, s * 5.5f, 15.8f }, { { 0.0f, 0.4f }, { 0.25f, 0.4f }, { 0.27f, 0.72f }, { 0.72f, 0.72f }, { 0.74f, 0.42f }, { 1.0f, 0.42f }, { 1.0f, 0.3f }, { 0.97f, 0.0f } }, 12, false);
		b.smokes({ 4.7f, s * 5.5f, 15.8f }, 1.0f);
	}
	// The bed: planks on a frame, posts at the sides with boards between them.
	b.use(kPlateDark);
	b.box(-17.0f, 3.6f, -7.0f, 7.0f, 5.5f, 6.4f, 0.15f);
	b.use(kTimber);
	for (int i = 0; i < 7; ++i)
		b.box(-16.8f, 3.4f, -6.55f + 1.9f * static_cast<float>(i), -4.85f + 1.9f * static_cast<float>(i), 6.35f, 6.65f, 0.06f);
	b.hidden = wreck;
	b.use(kTimber, true);
	b.box(-16.8f, 3.4f, 6.75f, 7.15f, 6.9f, 8.3f, 0.08f);
	b.box(-16.8f, 3.4f, 6.75f, 7.15f, 8.6f, 9.9f, 0.08f);
	b.use(kPlateDark, true);
	for (int i = 0; i < 6; ++i)
		b.box(-17.0f + 4.0f * static_cast<float>(i), -16.4f + 4.0f * static_cast<float>(i), 6.6f, 7.45f, 5.6f, 11.8f, 0.1f);
	b.use(kTimber);
	b.box(-17.1f, -16.7f, -6.4f, 6.4f, 6.9f, 9.9f, 0.08f);
	b.box(3.1f, 3.6f, -6.8f, 6.8f, 6.4f, 11.6f, 0.1f);
	b.hidden = false;
	b.use(kPlateDark, true); // guards over the rear wheels
	b.slab({ { -16.4f, 4.3f }, { -15.7f, 3.9f }, { -14.6f, 5.3f }, { -4.0f, 5.3f }, { -2.9f, 3.9f }, { -2.2f, 4.3f }, { -3.6f, 5.75f }, { -15.0f, 5.75f } }, 4.0f, 7.3f, 0.1f);

	b.on("TANKS", "HOUSECOLOR02|NVSSUPPLYTK");
	b.use(kPlate, true);
	b.turned({ -1.2f, 5.9f, 3.4f }, { 5.0f, 5.9f, 3.4f }, { { 0.0f, 0.9f }, { 0.04f, 1.35f }, { 0.96f, 1.35f }, { 1.0f, 0.9f } }, 14);
	b.use(kTeam, true);
	b.turned({ 0.6f, 5.9f, 3.4f }, { 3.2f, 5.9f, 3.4f }, { { 0.0f, 1.35f }, { 0.02f, 1.46f }, { 0.98f, 1.46f }, { 1.0f, 1.35f } }, 14, false);

	b.on("TEAM", "HOUSECOLOR01|NVSSUPPLYTK"); // the side boards' top rails
	b.hidden = wreck;
	b.use(kTeam, true);
	b.box(-17.2f, 3.6f, 6.7f, 7.55f, 10.4f, 11.6f, 0.12f);
	b.hidden = false;

	// What it brings: crates, sacks and drums. Only seen when it carries them.
	b.hidden = wreck;
	b.on("LOAD", "CARGO01|NVSSUPPLYTK", "CARGO01");
	b.use(kTimber);
	b.box(-15.8f, -10.6f, -6.0f, -0.6f, 6.6f, 11.6f, 0.2f);
	b.box(-9.8f, -4.0f, 0.2f, 6.2f, 6.6f, 12.4f, 0.2f);
	b.box(-3.0f, 2.4f, -6.0f, 0.4f, 6.6f, 11.0f, 0.2f);
	b.use(kPlateDark);
	b.box(-13.8f, -12.8f, -6.15f, -0.45f, 6.6f, 11.75f, 0.06f);
	b.box(-7.4f, -6.4f, 0.05f, 6.35f, 6.6f, 12.55f, 0.06f);
	b.box(-0.8f, 0.2f, -6.15f, 0.55f, 6.6f, 11.15f, 0.06f);
	redStar(b, { -13.0f, -3.3f, 11.76f }, kRight, kFore, 1.5f);
	redStar(b, { -6.9f, 3.2f, 12.56f }, kRight, kFore, 1.7f);
	b.use(kBag);
	for (int i = 0; i < 3; ++i)
		b.turned({ -9.4f + 0.2f * static_cast<float>(i), -5.6f + 0.2f * static_cast<float>(i), 7.6f + 1.5f * static_cast<float>(i) }, { -4.0f - 0.2f * static_cast<float>(i), -1.0f, 7.6f + 1.5f * static_cast<float>(i) }, { { 0.0f, 0.4f }, { 0.12f, 1.15f }, { 0.88f, 1.15f }, { 1.0f, 0.4f } }, 10);
	b.use(kPlateDark);
	for (float x : { -14.4f, -11.6f })
		b.turned({ x, 3.6f, 6.6f }, { x, 3.6f, 10.8f }, { { 0.0f, 1.3f }, { 0.3f, 1.3f }, { 0.33f, 1.42f }, { 0.36f, 1.3f }, { 0.64f, 1.3f }, { 0.67f, 1.42f }, { 0.7f, 1.3f }, { 1.0f, 1.3f } }, 14);
	b.turned({ 0.8f, 3.6f, 6.6f }, { 0.8f, 3.6f, 10.8f }, { { 0.0f, 1.3f }, { 0.3f, 1.3f }, { 0.33f, 1.42f }, { 0.36f, 1.3f }, { 0.64f, 1.3f }, { 0.67f, 1.42f }, { 0.7f, 1.3f }, { 1.0f, 1.3f } }, 14);
	b.hidden = false;

	const char *names[6] = { "WHEEL1", "WHEEL2", "WHEEL3", "WHEEL4", "WHEEL5", "WHEEL6" }, *bones[6] = { "TIRE01", "TIRE02", "TIRE03|NVSSUPPLYTK", "TIRE04", "TIRE05", "TIRE06" };
	const float at[3] = { 10.0f, -6.3f, -12.3f };
	std::vector<Stamp> wheels;
	for (int i = 0; i < 6; ++i)
	{
		b.on(names[i], bones[i]);
		if (!(wreck && (i == 2 || i == 5)))
			wheels.push_back({ b.part, { at[i / 2], (i & 1) ? -5.8f : 5.8f, 2.6f }, (i & 1) != 0 });
	}
	b.stamps = wheels;
	b.tyre({ 0.0f, 0.0f, 0.0f }, 2.55f, 2.5f, 11, kOchre);
}

// ---- the Ox: a dozer on three-cornered tracks, its cab behind, a tall curved blade ----------------

void oxBody(Builder &b)
{
	const bool wreck = b.wear == Burnt;
	if (wreck)
		b.fit = [](V3 p) { return V3{ p.x + 6.0f, p.y - 0.5f, p.z - 2.5f - 0.05f * p.y }; };
	b.on("HULL", "CHASSIS");
	b.use(kDark);
	b.box(-18.0f, 5.6f, -5.0f, 5.0f, 2.0f, 6.0f, 0.3f);
	// A long bonnet in front, louvred, with a broad face.
	b.use(kPlate);
	b.slab({ { -5.0f, 5.6f }, { 6.6f, 5.6f }, { 8.0f, 6.6f }, { 7.6f, 11.2f }, { 6.4f, 12.0f }, { -5.0f, 12.8f } }, -3.7f, 3.7f, 0.35f);
	b.use(kPlateDark);
	b.plaque({ 7.85f, 0.0f, 8.7f }, kOnFront, { -0.09f, 0.0f, 1.0f }, 5.4f, 3.6f, 0.2f, 0.08f);
	b.use(kGrille);
	for (int i = -3; i <= 3; ++i)
		b.plaque({ 8.05f, 0.72f * static_cast<float>(i), 8.7f }, kOnFront, { -0.09f, 0.0f, 1.0f }, 0.3f, 3.2f, 0.12f);
	b.use(kPlateDark, true);
	b.louvre({ 0.8f, 3.72f, 9.2f }, kOnLeft, kUp, 7.0f, 2.8f, 5, 0.14f);
	b.use(kScorched);
	b.turned({ -0.9f, -1.0f, 12.0f }, { -0.9f, -1.0f, 18.4f }, { { 0.0f, 0.55f }, { 0.2f, 0.55f }, { 0.22f, 0.85f }, { 0.6f, 0.85f }, { 0.62f, 0.5f }, { 1.0f, 0.5f }, { 1.0f, 0.36f }, { 0.95f, 0.0f } }, 12, false);
	b.smokes({ -0.9f, -1.0f, 18.4f }, 1.4f);
	b.use(kPlateDark);
	b.turned({ 3.6f, 1.2f, 11.8f }, { 3.6f, 1.2f, 13.6f }, { { 0.0f, 0.5f }, { 0.4f, 0.5f }, { 0.45f, 0.95f }, { 0.9f, 0.95f }, { 1.0f, 0.6f } }, 12);
	// The cab: posts and glass under a roof that stands out all round.
	b.use(kPlate);
	b.box(-13.6f, -4.8f, -4.4f, 4.4f, 5.8f, 10.4f, 0.3f);
	b.use(kPane);
	b.slab({ { -13.0f, 10.2f }, { -5.4f, 10.2f }, { -6.0f, 17.0f }, { -12.6f, 17.0f } }, -3.9f, 3.9f, 0.1f);
	b.use(kPlate, true);
	b.slab({ { -13.4f, 10.2f }, { -12.6f, 10.2f }, { -12.2f, 17.1f }, { -13.0f, 17.1f } }, 3.4f, 4.25f, 0.1f);
	b.slab({ { -5.8f, 10.2f }, { -5.0f, 10.2f }, { -5.6f, 17.1f }, { -6.4f, 17.1f } }, 3.4f, 4.25f, 0.1f);
	b.slab({ { -9.6f, 10.2f }, { -8.9f, 10.2f }, { -8.9f, 17.1f }, { -9.6f, 17.1f } }, 3.6f, 4.2f, 0.08f);
	b.use(kPlate);
	b.slab({ { -13.8f, 16.8f }, { -4.6f, 16.8f }, { -4.9f, 17.5f }, { -5.6f, 17.9f }, { -13.0f, 17.9f }, { -13.8f, 17.5f } }, -4.6f, 4.6f, 0.2f);
	b.use(kGunmetal, true);
	b.box(-4.9f, -4.0f, 2.4f, 4.2f, 15.8f, 16.8f, 0.12f);
	b.use(kLamp, true);
	b.plaque({ -4.0f, 3.3f, 16.3f }, kOnFront, kUp, 1.4f, 0.7f, 0.1f, 0.03f);
	b.use(kOchre);
	b.turned({ -12.2f, 3.2f, 17.8f }, { -12.2f, 3.2f, 18.7f }, { { 0.0f, 0.6f }, { 0.7f, 0.56f }, { 1.0f, 0.3f } }, 12);
	// Tank and winch behind, a step in warning stripes.
	b.use(kPlate);
	b.beam({ { -3.8f, 5.8f }, { 3.8f, 5.8f }, { 4.4f, 6.6f }, { 4.4f, 10.0f }, { 3.6f, 10.8f }, { -3.6f, 10.8f }, { -4.4f, 10.0f }, { -4.4f, 6.6f } }, -18.6f, -13.4f, 0.3f);
	b.use(kHazard);
	b.box(-19.8f, -18.4f, -4.6f, 4.6f, 3.0f, 5.0f, 0.12f);
	b.plaque({ -18.62f, 0.0f, 8.2f }, kOnBack, kUp, 7.2f, 1.2f, 0.12f);
	b.use(kPlate, true); // narrow guards inside the tracks
	b.slab({ { -18.6f, 8.4f }, { -14.4f, 8.6f }, { 1.6f, 6.6f }, { 6.4f, 5.6f }, { 6.4f, 6.1f }, { 1.8f, 7.2f }, { -14.2f, 9.2f }, { -18.8f, 9.0f } }, 4.2f, 5.6f, 0.12f);
	b.use(kHazard, true); // stripes along the bonnet's sides
	b.plaque({ 0.9f, 3.7f, 6.75f }, kOnLeft, kUp, 9.6f, 1.4f, 0.14f);
	b.use(kPlate);
	redStar(b, { -9.0f, 0.0f, 17.9f }, kRight, kFore, 2.4f, false);
	// The running gear: a driving wheel high up behind, idlers at both ends on the ground.
	for (float x : { -11.6f, -8.0f, -4.4f, -0.8f })
		b.roadWheel(x, 8.0f, 1.65f, 1.3f, 2.6f);
	b.roadWheel(-17.2f, 8.0f, 2.3f, 1.9f, 2.6f);
	b.roadWheel(4.2f, 8.0f, 2.3f, 1.9f, 2.6f);
	b.roadWheel(-13.6f, 8.0f, 5.9f, 1.95f, 2.6f, true);
	b.use(kPlateDark, true);
	b.slab({ { -16.2f, 2.0f }, { 3.4f, 2.0f }, { 3.0f, 3.4f }, { -10.8f, 4.8f }, { -14.8f, 4.6f } }, 5.4f, 7.2f, 0.15f);
	Line way;
	Builder::arc(way, 4.2f, 2.3f, 2.15f, 270.0f, 432.0f, 8);
	way.push_back({ -4.4f, 6.1f });
	Builder::arc(way, -13.6f, 5.9f, 2.2f, 76.0f, 158.0f, 5);
	Builder::arc(way, -17.2f, 2.3f, 2.15f, 158.0f, 270.0f, 6);
	b.tracks(way, 5.0f, 8.5f, 0.32f);

	b.on("TEAM", "HOUSECOLOR01|CHASSIS");
	b.use(kTeam); // the bonnet's top, a beam along each track's frame
	b.slab({ { -4.6f, 12.6f }, { 6.0f, 11.85f }, { 5.7f, 12.4f }, { -4.6f, 13.15f } }, -2.7f, 2.7f, 0.15f);
	b.use(kTeam, true);
	b.slab({ { -16.6f, 2.0f }, { 3.4f, 2.0f }, { 3.4f, 3.4f }, { -16.6f, 3.9f } }, 8.7f, 9.5f, 0.14f);

	b.on("ARMS", "ARMS|CHASSIS");
	b.use(kPlate, true); // arms on the bonnet's flanks, with their rams
	b.slab({ { 3.0f, 8.9f }, { 4.2f, 8.6f }, { 10.9f, 6.2f }, { 11.5f, 7.6f }, { 5.0f, 11.4f }, { 3.2f, 11.4f } }, 4.1f, 5.2f, 0.15f);
	b.use(kHazard, true);
	b.plaque({ 7.4f, 5.2f, 8.65f }, { -5.9f, 0.0f, 2.9f }, { 2.9f, 0.0f, 5.9f }, 4.6f, 1.1f, 0.1f);
	b.use(kSteel, true);
	b.rod({ 3.6f, 4.65f, 13.6f }, { 11.0f, 4.65f, 9.6f }, 0.3f, 10);
	b.use(kOchre, true);
	b.rod({ 3.4f, 4.65f, 13.7f }, { 7.4f, 4.65f, 11.55f }, 0.55f, 10);
	b.use(kGunmetal, true);
	b.slab({ { 2.8f, 11.0f }, { 4.6f, 11.0f }, { 4.2f, 14.5f }, { 3.0f, 14.5f } }, 4.2f, 5.1f, 0.12f);
	b.rod({ 3.8f, 3.4f, 10.1f }, { 3.8f, 5.5f, 10.1f }, 0.7f, 10);

	b.hidden = wreck;
	b.on("BLADE", "BUCKET"); // hollow in front, wings at its ends, a lip of bare steel
	b.use(kBuffPaint);
	b.slab({ { 14.6f, 2.8f }, { 16.0f, 2.8f }, { 14.4f, 5.0f }, { 13.9f, 7.4f }, { 14.3f, 9.8f }, { 15.6f, 11.9f }, { 14.8f, 12.3f }, { 13.2f, 10.2f }, { 12.7f, 7.4f }, { 13.1f, 4.8f } }, -8.6f, 8.6f, 0.12f);
	b.use(kBuffPaint, true);
	b.plate({ { 13.0f, 8.4f }, { 14.1f, 8.4f }, { 18.6f, 9.0f }, { 18.6f, 9.5f }, { 13.0f, 9.4f } }, 3.0f, 11.4f, 0.12f);
	b.use(kSteel);
	b.slab({ { 14.7f, 2.2f }, { 17.4f, 2.2f }, { 17.4f, 2.5f }, { 15.6f, 3.5f }, { 14.7f, 3.4f } }, -9.0f, 9.0f, 0.06f);
	b.use(kScorched);
	for (int i = 0; i < 8; ++i)
	{
		const float y = -7.7f + 2.2f * static_cast<float>(i);
		b.slab({ { 16.4f, 2.1f }, { 19.6f, 2.0f }, { 19.6f, 2.25f }, { 17.6f, 3.0f }, { 16.4f, 3.1f } }, y - 0.55f, y + 0.55f, 0.08f);
	}
	b.use(kBuffPaint);
	b.slab({ { 14.6f, 11.4f }, { 15.4f, 11.2f }, { 16.2f, 12.3f }, { 15.3f, 12.8f } }, -8.8f, 8.8f, 0.08f);
	b.use(kPlateDark, true);
	for (float y : { 1.2f, 4.25f })
		b.slab({ { 11.2f, 5.4f }, { 13.4f, 4.4f }, { 13.0f, 7.4f }, { 13.5f, 10.4f }, { 11.4f, 9.8f } }, y, y + 0.8f, 0.08f);
	b.use(kGunmetal);
	b.rod({ 11.7f, -6.6f, 7.4f }, { 11.7f, 6.6f, 7.4f }, 0.5f, 10);
	b.hidden = false;
}

// ---- the Mammoth: a gun too long for any road, carried between two tractors -----------------------

// It has two dozen wheels: simple ones. at: the middle of the outer face.
void bogieWheel(Builder &b, V3 at, float r, bool bare)
{
	const V3 in = at - kLeft * 2.6f;
	b.tint = bare ? kSteel : kRubber;
	b.turned(in, at, { { 0.0f, r }, { 1.0f, r }, { 1.0f, r * 0.76f } }, 14, false);
	b.tint = kOchre;
	b.turned(in, at, { { 1.0f, r * 0.76f }, { 0.86f, r * 0.55f }, { 1.05f, r * 0.3f }, { 1.05f, 0.0f } }, 14, false);
}
// The gun itself lies along x from its trunnion at the origin.
void mammothTube(Builder &b)
{
	b.use(kPlate);
	b.turned({ 6.0f, 0.0f, 0.0f }, { 30.0f, 0.0f, 0.0f }, { { 0.0f, 2.0f }, { 0.02f, 2.15f }, { 0.38f, 2.0f }, { 0.4f, 1.7f }, { 1.0f, 1.35f } }, 18);
	b.tint = kPlateDark;
	for (float x : { 9.0f, 11.4f, 13.8f })
		b.turned({ x, 0.0f, 0.0f }, { x + 0.8f, 0.0f, 0.0f }, { { 0.0f, 2.05f }, { 0.1f, 2.4f }, { 0.9f, 2.4f }, { 1.0f, 2.05f } }, 18);
	b.tint = kPlateDark;
	b.turned({ 28.6f, 0.0f, 0.0f }, { 30.2f, 0.0f, 0.0f }, { { 0.0f, 1.4f }, { 0.1f, 1.8f }, { 1.0f, 1.8f } }, 18);
	b.tint = kGunmetal; // a brake with two rows of ports
	b.turned({ 30.1f, 0.0f, 0.0f }, { 35.2f, 0.0f, 0.0f }, { { 0.0f, 1.75f }, { 0.05f, 2.5f }, { 0.95f, 2.5f }, { 1.0f, 2.2f }, { 1.0f, 1.25f } }, 18, false);
	b.tint = kBore;
	b.turned({ 30.1f, 0.0f, 0.0f }, { 35.2f, 0.0f, 0.0f }, { { 1.0f, 1.25f }, { 0.5f, 1.1f }, { 0.5f, 0.0f } }, 18, false);
	for (float s : { 1.0f, -1.0f })
		for (float x : { 31.6f, 33.7f })
			b.plaque({ x, s * 2.42f, 0.0f }, { -s, 0.0f, 0.0f }, kUp, 0.9f, 2.3f, 0.1f);
}
// The cradle with its rams and breech.
void mammothCradle(Builder &b)
{
	b.use(kPlate);
	b.box(-3.4f, 9.0f, -2.7f, 2.7f, -2.9f, -1.5f, 0.2f);
	b.box(-4.2f, 1.6f, -2.9f, 2.9f, -2.6f, 2.8f, 0.35f);
	b.use(kPlateDark);
	b.box(-5.2f, -4.0f, -2.2f, 2.2f, -2.0f, 2.2f, 0.25f);
	b.use(kOchre);
	b.rod({ 0.0f, -5.0f, 0.0f }, { 0.0f, 5.0f, 0.0f }, 1.0f, 14);
	b.use(kPlateDark, true);
	b.turned({ 0.6f, 2.5f, 2.6f }, { 9.6f, 2.5f, 2.6f }, { { 0.0f, 0.75f }, { 0.6f, 0.75f }, { 0.62f, 0.5f }, { 1.0f, 0.5f } }, 12);
	b.use(kSteel, true);
	b.rod({ 6.0f, 2.5f, 2.6f }, { 12.6f, 2.5f, 2.6f }, 0.32f, 8);
	b.use(kPlateDark, true);
	b.box(12.0f, 13.0f, 1.4f, 3.1f, 1.4f, 3.1f, 0.12f);
}
// One half of the turntable: the cheeks behind, or the platform in front.
void mammothCheeks(Builder &b, float dx)
{
	b.use(kPlate);
	b.plate({ { -16.6f + dx, -5.6f }, { -14.0f + dx, -8.0f }, { -2.6f + dx, -8.0f }, { -2.6f + dx, 8.0f }, { -14.0f + dx, 8.0f }, { -16.6f + dx, 5.6f } }, 7.3f, 9.2f, 0.2f);
	b.use(kPlate, true);
	b.slab({ { -16.0f + dx, 9.0f }, { -4.0f + dx, 9.0f }, { -9.0f + dx, 15.6f }, { -10.4f + dx, 16.2f }, { -12.8f + dx, 16.2f }, { -14.4f + dx, 15.2f } }, 5.1f, 6.7f, 0.25f);
	b.use(kPlateDark, true);
	b.turned({ -11.8f + dx, 8.3f, 13.0f }, { -11.8f + dx, 8.9f, 13.0f }, { { 0.0f, 1.9f }, { 0.6f, 1.9f }, { 1.0f, 1.4f } }, 16);
	b.use(kPlate, true); // armoured boxes outside them, with vents
	b.slab({ { -16.2f + dx, 9.0f }, { -2.8f + dx, 9.0f }, { -2.8f + dx, 11.6f }, { -5.6f + dx, 15.5f }, { -13.8f + dx, 15.5f }, { -16.2f + dx, 13.4f } }, 5.0f, 8.4f, 0.3f);
	b.use(kPlateDark, true);
	b.louvre({ -6.4f + dx, 8.42f, 11.0f }, kOnLeft, kUp, 5.2f, 2.6f, 5, 0.16f);
	b.louvre({ -9.8f + dx, 6.7f, 15.52f }, kOnTop, kLeft, 5.0f, 2.2f, 4, 0.14f);
}
void mammothPlatform(Builder &b, float dx)
{
	b.use(kPlate);
	b.plate({ { -2.3f + dx, -8.0f }, { 8.6f + dx, -8.0f }, { 12.0f + dx, -5.0f }, { 12.0f + dx, 5.0f }, { 8.6f + dx, 8.0f }, { -2.3f + dx, 8.0f } }, 7.3f, 9.2f, 0.2f);
	b.use(kPlate, true);
	b.slab({ { -1.8f + dx, 9.0f }, { 7.0f + dx, 9.0f }, { 7.0f + dx, 11.4f }, { 5.4f + dx, 14.2f }, { -0.4f + dx, 14.2f }, { -1.8f + dx, 12.6f } }, 5.7f, 8.3f, 0.3f);
	b.use(kPlateDark, true);
	b.louvre({ 2.4f + dx, 8.32f, 11.4f }, kOnLeft, kUp, 5.6f, 2.4f, 5, 0.14f);
	b.use(kHazard, true);
	b.plaque({ 8.8f + dx, 4.6f, 9.2f }, kOnTop, kLeft, 1.2f, 4.6f, 0.08f);
	b.use(kPlateDark);
	b.plaque({ 12.0f + dx, 0.0f, 8.3f }, kOnFront, kUp, 9.0f, 1.2f, 0.2f, 0.06f);
}

void mammoth(Builder &b)
{
	const bool wreck = b.wear == Burnt;
	if (wreck)
		b.fit = [](V3 p) { return V3{ p.x, p.y, p.z - 1.6f + 0.05f * p.y - 0.0022f * (900.0f - p.x * p.x) * 0.6f }; };
	b.on("HULL", "CHASSIS");
	// Two tractors joined by a deck that hangs low between them.
	b.use(kDark);
	b.box(-29.0f, 28.6f, -5.0f, 5.0f, 3.0f, 5.6f, 0.3f);
	b.use(kPlate);
	b.beam({ { -5.2f, 4.6f }, { 5.2f, 4.6f }, { 6.2f, 5.6f }, { 6.2f, 6.8f }, { 5.6f, 7.2f }, { -5.6f, 7.2f }, { -6.2f, 6.8f }, { -6.2f, 5.6f } }, -21.6f, 19.6f, 0.2f);
	b.use(kPlateDark);
	b.turned({ -2.4f, 0.0f, 6.9f }, { -2.4f, 0.0f, 7.5f }, { { 0.0f, 6.0f }, { 1.0f, 5.8f } }, 24);
	// The front cab: low, wide, three flat panes under a brow.
	b.use(kPlate);
	b.slab({ { 19.4f, 5.0f }, { 28.8f, 5.0f }, { 30.6f, 6.8f }, { 30.2f, 9.8f }, { 28.8f, 11.0f }, { 19.4f, 11.0f } }, -7.4f, 7.4f, 0.4f);
	b.slab({ { 19.4f, 10.8f }, { 28.4f, 10.8f }, { 26.8f, 14.4f }, { 25.6f, 15.0f }, { 20.6f, 15.0f }, { 19.4f, 14.0f } }, -6.6f, 6.6f, 0.35f);
	b.use(kPane);
	for (float y : { -4.1f, 0.0f, 4.1f })
		b.plaque({ 27.7f, y, 12.6f }, kOnFront, { -1.6f, 0.0f, 3.6f }, 3.5f, 2.5f, 0.14f, 0.05f);
	b.use(kPane, true);
	b.plaque({ 23.8f, 6.62f, 12.8f }, kOnLeft, kUp, 4.4f, 2.0f, 0.14f, 0.05f);
	b.use(kPlateDark);
	b.plaque({ 30.35f, 0.0f, 7.9f }, kOnFront, { -0.13f, 0.0f, 1.0f }, 6.0f, 2.2f, 0.2f, 0.06f);
	redStar(b, { 30.55f, 0.0f, 7.9f }, kOnFront, { -0.13f, 0.0f, 1.0f }, 1.1f);
	lamps(b, 30.0f, 5.3f, 9.0f, 1.8f, 1.2f);
	b.use(kPlateDark);
	b.box(29.2f, 30.7f, -7.6f, 7.6f, 4.0f, 5.4f, 0.2f);
	b.use(kScorched);
	b.turned({ 20.4f, -4.4f, 13.6f }, { 20.4f, -4.4f, 16.2f }, { { 0.0f, 0.6f }, { 0.2f, 0.85f }, { 0.7f, 0.85f }, { 0.72f, 0.55f }, { 1.0f, 0.55f }, { 0.96f, 0.0f } }, 12, false);
	b.smokes({ 20.4f, -4.4f, 16.0f }, 1.3f);
	hatch(b, 22.8f, 2.6f, 15.0f, 1.4f);
	// The rear engine house, louvred.
	b.use(kPlate);
	b.slab({ { -29.8f, 5.2f }, { -23.4f, 5.2f }, { -23.4f, 10.4f }, { -28.6f, 11.4f }, { -30.2f, 9.6f } }, -7.0f, 7.0f, 0.35f);
	b.use(kPlateDark, true);
	b.louvre({ -26.4f, 7.02f, 7.9f }, kOnLeft, kUp, 4.6f, 3.0f, 5, 0.16f);
	b.use(kPlateDark);
	b.louvre({ -30.02f, 0.0f, 7.4f }, kOnBack, { -0.08f, 0.0f, 1.0f }, 8.0f, 2.8f, 5, 0.18f);
	b.use(kScorched, true);
	b.turned({ -27.4f, 4.6f, 10.6f }, { -27.4f, 4.6f, 13.4f }, { { 0.0f, 0.6f }, { 0.25f, 0.85f }, { 0.75f, 0.85f }, { 0.8f, 0.5f }, { 1.0f, 0.5f }, { 0.95f, 0.0f } }, 12, false);
	b.smokes({ -27.4f, 4.6f, 13.4f }, 1.2f);
	b.smokes({ -27.4f, -4.6f, 13.4f }, 1.2f);
	// Four pairs of tracks, each on its own bogie, under one guard.
	const float bogies[2] = { 12.9f, -10.6f };
	for (float x : bogies)
	{
		b.use(kPlate, true);
		b.slab({ { x - 11.0f, 4.9f }, { x + 11.0f, 4.9f }, { x + 10.4f, 5.9f }, { x + 8.6f, 6.3f }, { x - 8.6f, 6.3f }, { x - 10.4f, 5.9f } }, 5.8f, 10.2f, 0.18f);
		redStar(b, { x + 6.0f, 8.0f, 6.3f }, kRight, kFore, 1.2f, false);
		b.use(kPlateDark, true);
		b.slab({ { x - 7.4f, 1.8f }, { x + 7.4f, 1.8f }, { x + 5.0f, 3.8f }, { x - 5.0f, 3.8f } }, 7.0f, 8.8f, 0.12f);
		for (int i = 0; i < 4; ++i)
			bogieWheel(b, { x - 5.4f + 3.6f * static_cast<float>(i), 9.8f, 1.75f }, 1.35f, false);
		bogieWheel(b, { x + 9.0f, 9.8f, 2.6f }, 1.45f, true);
		bogieWheel(b, { x - 9.0f, 9.8f, 2.6f }, 1.45f, true);
		Line way;
		Builder::arc(way, x + 6.0f, 1.8f, 1.6f, 270.0f, 300.0f, 2);
		Builder::arc(way, x + 9.0f, 2.6f, 1.72f, 315.0f, 450.0f, 7);
		way.push_back({ x, 4.2f });
		Builder::arc(way, x - 9.0f, 2.6f, 1.72f, 90.0f, 225.0f, 7);
		Builder::arc(way, x - 6.0f, 1.8f, 1.6f, 240.0f, 270.0f, 2);
		b.tracks(way, 6.8f, 10.2f, 0.3f);
		b.on("HULL", "CHASSIS");
	}

	b.on("TEAM", "HOUSECOLOR05|CHASSIS"); // a stripe over cab and engine house
	b.use(kTeam);
	b.slab({ { 20.4f, 14.9f }, { 25.7f, 14.9f }, { 25.4f, 15.4f }, { 20.8f, 15.4f } }, -3.6f, 1.0f, 0.1f);
	b.plaque({ -26.0f, 0.0f, 10.92f }, kOnTop, kLeft, 3.6f, 0.01f + 7.4f, 0.4f, 0.1f);

	// Four legs, swung out and let down when it stands to fire.
	const struct { const char *arm, *armJoint, *leg, *legJoint, *toes[3], *toeJoints[3]; float x, s; } legs[4] = {
		{ "LEGARM1", "ARM01", "LEG1", "HOUSECOLOR01", { "TOE1", "TOE2", "TOE3" }, { "TOE01", "TOE02", "TOE03" }, 11.0f, -1.0f }, { "LEGARM2", "ARM02", "LEG2", "HOUSECOLOR02", { "TOE5", "TOE4", "TOE6" }, { "TOE05", "TOE04", "TOE06" }, -11.0f, -1.0f },
		{ "LEGARM3", "ARM03", "LEG3", "HOUSECOLOR03", { "TOE7", "TOE8", "TOE9" }, { "TOE07", "TOE08", "TOE09" }, 11.0f, 1.0f }, { "LEGARM4", "ARM04", "LEG4", "HOUSECOLOR04", { "TOE10", "TOE11", "TOE12" }, { "TOE10", "TOE11", "TOE12" }, -11.0f, 1.0f } };
	b.hidden = wreck;
	for (int i = 0; i < 4; ++i)
	{
		const auto &l = legs[i];
		const float y = l.s * 11.7f;
		b.on(l.arm, l.armJoint);
		b.use(kPlateDark);
		b.box(l.x - 0.9f, l.x + 0.9f, std::min(0.0f, l.s * 12.6f), std::max(0.0f, l.s * 12.6f), 6.35f, 7.05f, 0.1f);
		b.on(l.leg, l.legJoint);
		b.use(kTeam);
		b.turned({ l.x, y, 13.4f }, { l.x, y, 6.6f }, { { 0.0f, 0.7f }, { 0.05f, 1.15f }, { 0.95f, 1.15f }, { 1.0f, 0.9f } }, 14);
		b.use(kPlateDark);
		b.turned({ l.x, y, 12.4f }, { l.x, y, 11.6f }, { { 0.0f, 1.28f }, { 1.0f, 1.28f } }, 14);
		b.use(kSteel);
		b.rod({ l.x, y, 7.0f }, { l.x, y, 5.0f }, 0.6f, 10);
		b.use(kGunmetal);
		b.turned({ l.x, y, 5.6f }, { l.x, y, 5.0f }, { { 0.0f, 0.7f }, { 1.0f, 1.0f } }, 10);
		// Three toes, folded down round the foot: one outwards, two along the hull.
		const V3 side = l.s > 0.0f ? kLeft : kRight, toward[4][3] = { { side, kAft, kFore }, { kAft, side, kFore }, { side, kFore, kAft }, { side, kFore, kAft } };
		for (int k = 0; k < 3; ++k)
		{
			const V3 w = toward[i][k];
			b.on(l.toes[k], l.toeJoints[k]);
			b.use(kGunmetal);
			const V3 at = V3{ l.x, y, 4.3f } + w * 0.98f;
			b.plaque(at, cross(kUp, w), kUp, 1.7f, 2.2f, 0.25f, 0.08f);
		}
	}
	b.hidden = false;

	// In a wreck only the road form is left, the gun fallen askew across the deck.
	auto shown = [wreck](const char *part) { return wreck ? nullptr : part; };
	// For the road: the turntable in two halves, moved apart, the gun lying over both.
	b.on("BACKHALF", "TURRETBACK|CHASSIS", shown("TURRETBACK"));
	mammothCheeks(b, -5.9f);
	b.hidden = wreck;
	b.on("FRONTHALF", "TURRETFRONT|CHASSIS", shown("TURRETFRONT"));
	mammothPlatform(b, 5.5f);
	b.use(kPlateDark, true); // rests for the rams
	b.slab({ { 9.4f, 11.6f }, { 11.6f, 11.6f }, { 11.2f, 13.4f }, { 9.8f, 13.4f } }, 4.8f, 6.0f, 0.1f);
	b.hidden = false;
	auto lay = [&]() { wreck ? b.aim({ -16.4f, 0.6f, 12.4f }, -7.0f, -11.0f, 9.0f) : b.aim({ -17.4f, 0.0f, 13.3f }, 0.0f); };
	b.on("CRADLEROAD", "ELEVATIONBARREL|CHASSIS", shown("ELEVATIONBARREL"));
	lay();
	mammothCradle(b);
	b.hidden = wreck;
	b.on("RAMSROAD", "LIFTERS|CHASSIS", shown("LIFTERS"));
	b.use(kSteel, true);
	b.rod({ -2.2f, 4.9f, 13.2f }, { 8.0f, 4.9f, 13.2f }, 0.4f, 10);
	b.rod({ -1.8f, 1.2f, 13.2f }, { -1.8f, 5.4f, 13.2f }, 0.55f, 10);
	b.use(kBuffPaint, true);
	b.rod({ 5.6f, 4.9f, 13.2f }, { 13.8f, 4.9f, 13.2f }, 0.65f, 10);
	b.hidden = false;
	b.on("GUNROAD", "GUNBARREL|CHASSIS", shown("GUNBARREL"));
	lay();
	mammothTube(b);
	// Standing to fire: one turntable, the gun raised.
	b.hidden = wreck;
	b.on("TURRET", "TURRET01", "TURRET01");
	mammothCheeks(b, 0.0f);
	mammothPlatform(b, 0.0f);
	b.on("CRADLE", "TURRETEL", "TURRETEL");
	b.aim({ -11.5f, 0.0f, 13.3f }, 34.9f);
	mammothCradle(b);
	b.level();
	b.use(kOchre, true);
	b.rod({ 3.6f, 4.0f, 9.4f }, { 0.0f, 3.2f, 13.6f }, 0.65f, 10);
	b.use(kSteel, true);
	b.rod({ 0.4f, 3.3f, 13.1f }, { -4.0f, 2.2f, 18.3f }, 0.42f, 10);
	b.on("GUN", "BARREL01", "BARREL01");
	b.aim({ -11.5f, 0.0f, 13.3f }, 34.9f);
	mammothTube(b);
	b.level();
	b.hidden = false;
}
// Its shell.
void mammothShell(Builder &b)
{
	b.on("SHELL", "BOX01");
	b.use(kBuffPaint);
	b.turned({ -1.8f, 0.0f, 0.0f }, { 3.4f, 0.0f, 0.0f }, { { 0.0f, 0.36f }, { 0.04f, 0.46f }, { 0.55f, 0.46f }, { 0.75f, 0.38f }, { 0.92f, 0.18f }, { 1.0f, 0.02f } }, 14);
	b.use(kGunmetal);
	b.turned({ -1.3f, 0.0f, 0.0f }, { -1.0f, 0.0f, 0.0f }, { { 0.0f, 0.5f }, { 1.0f, 0.5f } }, 14);
	b.use(kStarRed);
	b.turned({ 0.5f, 0.0f, 0.0f }, { 0.9f, 0.0f, 0.0f }, { { 0.0f, 0.49f }, { 1.0f, 0.49f } }, 14);
}

// ---- the Owl: a listening truck: a cab, a tall box behind it, a fan of slats on the roof --------------

// The roof's fan. at: its hinge; up: how far it is swung; the sheet lies along x from there.
void owlFan(Builder &b, V3 at, float up)
{
	b.on("FANFOOT", "TURRET01");
	b.use(kPlateDark);
	b.turned({ -16.5f, -0.1f, 14.4f }, { -16.5f, -0.1f, 15.5f }, { { 0.0f, 1.6f }, { 0.5f, 1.6f }, { 1.0f, 1.0f } }, 16);
	b.on("FANARM", "LINE27");
	b.aim(at, up > 0.0f ? 40.0f : 0.0f);
	b.use(kPlate);
	for (float s : { 1.0f, -1.0f })
		b.slab({ { -0.9f, -1.0f }, { 1.2f, -1.0f }, { 1.9f, -0.2f }, { 0.6f, 0.75f }, { -0.7f, 0.6f } }, s * 2.1f - 0.3f, s * 2.1f + 0.3f, 0.08f);
	b.use(kOchre);
	b.rod({ 0.0f, -2.7f, 0.0f }, { 0.0f, 2.7f, 0.0f }, 0.4f, 10);
	b.on("FAN", "BOX31");
	b.aim(at, up);
	b.use(kPlateDark); // ribs behind, slats before them, the outer ones shorter
	for (float y : { -5.6f, 0.0f, 5.6f })
		b.slab({ { 0.4f, 0.35f }, { 9.0f, 0.35f }, { 8.0f, 0.95f }, { 1.4f, 0.95f } }, y - 0.22f, y + 0.22f, 0.05f);
	b.use(kDustGrey);
	for (int i = 0; i < 9; ++i)
	{
		const float k = static_cast<float>(i) / 8.0f, half = 5.4f + 3.1f * std::sin(3.1415927f * k), x = 0.8f + 1.05f * static_cast<float>(i), dip = 0.5f * (1.0f - 4.0f * (k - 0.5f) * (k - 0.5f));
		b.box(x - 0.46f, x + 0.46f, -half, half, 0.1f + dip * 0.4f, 0.4f + dip * 0.4f, 0.06f);
	}
	b.tint = kStarRed;
	b.starOn({ 7.2f, 0.0f, 0.2f }, kLeft, kFore, 1.5f, 0.12f);
	b.use(kGunmetal);
	b.rod({ 5.0f, 0.0f, 0.3f }, { 5.0f, 0.0f, -1.5f }, 0.2f, 6);
	b.turned({ 5.0f, 0.0f, -1.1f }, { 5.0f, 0.0f, -1.9f }, { { 0.0f, 0.35f }, { 0.4f, 0.75f }, { 1.0f, 0.75f } }, 10);
	b.on("FANTEAM", "HOUSECOLOR03");
	b.aim(at, up);
	b.use(kTeam);
	b.box(2.6f, 8.2f, -2.4f, 2.4f, 0.75f, 1.3f, 0.15f);
	b.level();
}
// An eye over the cab, turning by itself, and the two legs that steady it.
void owlGear(Builder &b, bool stands)
{
	b.on("EYE", "SMALLDISH");
	b.use(kPlateDark);
	b.turned({ 13.6f, 0.1f, 13.6f }, { 13.6f, 0.1f, 14.6f }, { { 0.0f, 0.7f }, { 1.0f, 0.4f } }, 12);
	b.use(kGunmetal);
	b.turned({ 13.9f, 0.1f, 15.4f }, { 15.0f, 0.1f, 15.4f }, { { 0.0f, 0.5f }, { 0.6f, 0.45f }, { 1.0f, 0.12f } }, 10);
	b.on("EYETEAM", "HOUSECOLOR01");
	b.use(kTeam);
	b.turned({ 13.1f, 0.1f, 15.4f }, { 14.4f, 0.1f, 15.4f }, { { 0.0f, 0.0f }, { 0.0f, 0.7f }, { 0.3f, 1.4f }, { 1.0f, 2.0f }, { 0.96f, 1.8f }, { 0.45f, 1.0f }, { 0.4f, 0.0f } }, 18, false);
	for (int k = 0; k < 2; ++k)
	{
		const float s = k ? 1.0f : -1.0f;
		const V3 hip = { 0.3f, s * 4.7f, 3.6f };
		b.on(k ? "LEGARML" : "LEGARMR", k ? "ARM06" : "ARM05");
		b.aim(hip, 0.0f, stands ? s * 45.0f : 0.0f);
		b.use(kPlateDark);
		b.box(-0.8f, 8.2f, -0.6f, 0.6f, -0.4f, 0.4f, 0.1f);
		const float drop = stands ? -2.55f : 0.0f;
		auto place = [&](const char *name, const char *bone) { b.on(name, bone); b.aim(hip + kUp * drop, 0.0f, stands ? s * 45.0f : 0.0f); };
		place(k ? "LEGL" : "LEGR", k ? "HOUSECOLOR05" : "HOUSECOLOR04");
		b.use(kTeam);
		b.turned({ 7.3f, 0.0f, 3.3f }, { 7.3f, 0.0f, 0.4f }, { { 0.0f, 0.5f }, { 0.08f, 0.72f }, { 1.0f, 0.72f } }, 12);
		b.use(kSteel);
		b.rod({ 7.3f, 0.0f, 0.6f }, { 7.3f, 0.0f, -0.8f }, 0.4f, 8);
		const char *toes[6] = { "TOE13", "TOE14", "TOE15", "TOE16", "TOE17", "TOE18" };
		for (int i = 0; i < 3; ++i)
		{
			// Left: fore, inside, outside. Right: inside, fore, outside.
			const int way = k ? (i == 0 ? 0 : i == 1 ? 2 : 1) : (i == 0 ? 1 : i == 1 ? 0 : 2);
			const char *name = toes[k * 3 + i];
			place(name, name);
			b.use(kGunmetal);
			const V3 w = way == 0 ? kFore : way == 1 ? kLeft : kRight, side = cross(kUp, w);
			if (stands)
			{
				const V3 c = V3{ 7.3f, 0.0f, -0.92f } + w * 0.95f;
				b.block({ { c - side * 0.6f - w * 0.8f - kUp * 0.13f, c + side * 0.6f - w * 0.8f - kUp * 0.13f, c + side * 0.8f + w * 0.8f - kUp * 0.13f, c - side * 0.8f + w * 0.8f - kUp * 0.13f },
					{ c - side * 0.6f - w * 0.8f + kUp * 0.13f, c + side * 0.6f - w * 0.8f + kUp * 0.13f, c + side * 0.8f + w * 0.8f + kUp * 0.13f, c - side * 0.8f + w * 0.8f + kUp * 0.13f } });
			}
			else
				b.plaque(V3{ 7.3f, 0.0f, -1.45f } + w * 0.6f, side, kUp, 1.2f, 1.4f, 0.16f, 0.04f);
		}
	}
	b.level();
}
void owlFolded(Builder &b)
{
	owlGear(b, false);
	owlFan(b, { -16.4f, -0.1f, 16.3f }, 0.0f);
}
void owlRaised(Builder &b)
{
	owlGear(b, true);
	owlFan(b, { -16.4f, -0.1f, 16.4f }, 135.0f);
}

void owl(Builder &b)
{
	const bool wreck = b.wear == Burnt;
	if (wreck)
		b.fit = [](V3 p) { return V3{ p.x, p.y, p.z - 1.2f - 0.06f * p.y }; };
	b.on("HULL", "CHASSIS");
	b.use(kDark);
	b.box(-18.0f, 16.6f, -3.4f, 3.4f, 1.6f, 4.4f, 0.25f);
	// A tall square box, lower behind, and a cab standing clear of it.
	b.use(kPlate);
	auto rib = [](float x, float w, float low, float belt, float top) { return Ring{ { x, -w, low }, { x, w, low }, { x, w + 0.25f, belt }, { x, w - 0.75f, top - 0.6f }, { x, w - 1.6f, top }, { x, -w + 1.6f, top }, { x, -w + 0.75f, top - 0.6f }, { x, -w - 0.25f, belt } }; };
	b.beam({ { -5.4f, 3.4f }, { 5.4f, 3.4f }, { 5.4f, 13.9f }, { 4.9f, 14.4f }, { -4.9f, 14.4f }, { -5.4f, 13.9f } }, -19.2f, -4.8f, 0.3f);
	b.beam({ { -5.4f, 3.4f }, { 5.4f, 3.4f }, { 5.4f, 16.8f }, { 4.9f, 17.3f }, { -4.9f, 17.3f }, { -5.4f, 16.8f } }, -4.9f, 8.2f, 0.3f);
	b.block({ rib(9.5f, 4.9f, 3.0f, 8.2f, 13.2f), rib(10.2f, 5.2f, 3.0f, 8.2f, 13.6f), rib(13.6f, 5.2f, 3.0f, 8.2f, 13.6f), rib(16.0f, 5.0f, 3.0f, 8.0f, 9.2f), rib(18.2f, 4.7f, 3.0f, 7.0f, 8.6f), rib(18.7f, 4.4f, 3.3f, 6.4f, 7.9f) });
	b.use(kPane); // the windscreen, split, and the cab's side panes
	for (float s : { 1.0f, -1.0f })
		b.plaque({ 14.8f, s * 1.75f, 11.4f }, kOnFront, { -2.4f, 0.0f, 4.4f }, 2.9f, 3.3f, 0.14f, 0.04f);
	b.use(kPane, true);
	b.plaque({ 12.2f, 5.0f, 10.9f }, kOnLeft, { 0.0f, -0.17f, 1.0f }, 3.0f, 2.6f, 0.2f, 0.05f);
	for (float x : { -17.0f, -12.7f, -3.4f, 1.3f, 6.5f }) // where the men inside fire from
	{
		b.tint = kPlateDark;
		b.plaque({ x, 5.4f, 11.8f }, kOnLeft, kUp, 2.9f, 2.4f, 0.25f, 0.1f);
		b.tint = kPane;
		b.plaque({ x, 5.64f, 11.8f }, kOnLeft, kUp, 2.1f, 1.5f, 0.08f);
		b.tint = kPlateDark;
		b.plaque({ x, 5.4f, 13.2f }, kOnLeft, kUp, 3.0f, 0.3f, 0.6f, 0.06f);
	}
	b.use(kPlateDark, true); // a door and its steps in the gap between the windows
	b.plaque({ -8.1f, 5.35f, 8.9f }, kOnLeft, kUp, 3.2f, 7.4f, 0.24f, 0.08f);
	b.box(-9.6f, -6.6f, 5.2f, 6.1f, 3.6f, 3.9f, 0.06f);
	b.use(kPlateDark);
	b.plaque({ -19.22f, 0.4f, 8.6f }, kOnBack, kUp, 4.6f, 7.6f, 0.2f, 0.08f);
	b.use(kGrille);
	b.plaque({ 18.62f, 0.0f, 5.3f }, kOnFront, kUp, 4.4f, 1.9f, 0.1f);
	b.use(kPlateDark);
	for (int i = -3; i <= 3; ++i)
		b.plaque({ 18.7f, 0.62f * static_cast<float>(i), 5.3f }, kOnFront, kUp, 0.24f, 1.9f, 0.16f);
	redStar(b, { 17.1f, 0.0f, 8.92f }, kOnFront, { -2.2f, 0.0f, 0.6f }, 0.72f);
	lamps(b, 18.55f, 3.4f, 5.4f, 1.1f, 1.0f);
	b.use(kPlateDark);
	b.box(18.0f, 19.1f, -5.3f, 5.3f, 2.2f, 3.6f, 0.2f);
	// Vents along the tall roof's front edge and in its rear face, a round hatch on the lower roof.
	b.use(kPlateDark);
	b.louvre({ 6.5f, 0.0f, 17.32f }, kOnTop, kLeft, 1.9f, 8.6f, 7, 0.14f);
	b.louvre({ 8.22f, 0.0f, 15.6f }, kOnFront, kUp, 8.6f, 1.6f, 4, 0.14f);
	b.louvre({ -4.92f, 0.0f, 15.9f }, kOnBack, kUp, 8.0f, 1.5f, 4, 0.14f);
	hatch(b, -16.5f, 0.0f, 14.4f, 2.1f);
	b.use(kPlateDark, true); // frames on the sides
	b.plaque({ -10.4f, 5.4f, 8.6f }, kOnLeft, kUp, 0.6f, 10.2f, 0.3f, 0.08f);
	for (float x : { -4.9f, 3.8f })
		b.plaque({ x, 5.4f, 10.0f }, kOnLeft, kUp, 0.6f, 13.0f, 0.3f, 0.08f);
	b.smokes({ -18.8f, 0.0f, 13.0f }, 2.0f);
	b.use(kPlate, true);
	redStar(b, { -14.6f, 5.4f, 8.6f }, kOnLeft, kUp, 1.9f, false);

	b.on("TEAM", "HOUSECOLOR02|CHASSIS"); // arches over the wheels
	b.use(kTeam, true);
	for (float x : { 13.1f, -10.3f })
		b.slab({ { x - 3.9f, 2.4f }, { x - 2.8f, 2.4f }, { x - 1.7f, 4.75f }, { x + 1.7f, 4.75f }, { x + 2.8f, 2.4f }, { x + 3.9f, 2.4f }, { x + 2.3f, 5.9f }, { x - 2.3f, 5.9f } }, 4.6f, 6.05f, 0.1f);

	tyres(b, 13.1f, -10.3f, 4.75f, 2.3f, 2.2f, 1.9f, 10, kOchre);
}
// A corner of its house, thrown clear.
void owlScrap(Builder &b)
{
	b.on("SCRAP", "CHASSIS");
	b.aim({ 1.0f, -0.1f, 1.4f }, 14.0f, 20.0f, 6.0f);
	b.use(kPlate);
	b.slab({ { -4.6f, -4.0f }, { 4.2f, -4.0f }, { 3.4f, -1.0f }, { 4.4f, 1.6f }, { 1.2f, 3.4f }, { 0.4f, 6.2f }, { -4.6f, 6.8f } }, 3.4f, 4.0f, 0.1f);
	b.plate({ { -4.6f, -4.0f }, { 3.0f, -4.4f }, { 4.4f, -1.0f }, { 3.4f, 4.0f }, { -4.6f, 4.0f } }, -4.0f, -3.4f, 0.1f);
	b.box(-4.8f, -4.2f, -3.6f, 4.0f, -4.0f, 3.8f, 0.1f);
	b.use(kBore);
	b.plaque({ -1.8f, 4.0f, 3.2f }, kOnLeft, kUp, 2.4f, 1.8f, 0.08f);
	b.use(kGunmetal);
	b.rod({ -2.0f, -3.4f, -3.2f }, { 1.6f, 1.8f, 1.6f }, 0.3f, 6);
	b.use(kTeam);
	b.plaque({ -0.8f, 4.0f, -1.6f }, kOnLeft, kUp, 6.0f, 1.4f, 0.16f, 0.05f);
	b.level();
}
}

const std::vector<Design> &designsChinaAir()
{
	static const std::vector<Design> s_designs = {
		bright(1.53f, { "nvmig", {}, { "nvmig_d" }, { "nvmig_d1" }, shrike, true }),
		bright(1.45f, { "nvmign", {}, { "nvmign_d" }, {}, shrikeNuclear, true }),
		bright(2.13f, { "nvhelix", {}, { "nvhelix_d" }, { "nvhelix_d2" }, yak, true }),
		bright(2.25f, { "nvhelix_b", {}, { "nvhelix_bd" }, {}, yakGalleries, true, false, 1024u }),
		bright(2.10f, { "nvhelix_g", {}, { "nvhelix_gd" }, {}, yakGuns, true, false, 1024u }),
		bright(2.70f, { "nvhelix_s", {}, { "nvhelix_sd" }, {}, yakSpeakers, true, false, 1024u }),
		bright(2.04f, { "nvhelix_prop", {}, {}, {}, yakRotor, true, false, 1024u }),
		bright(1.78f, { "nvcargopln", {}, { "nvcargopln_d" }, { "nvcargopln_d1" }, pelican, true }),
		bright(1.44f, { "nvcargopln_a2", {}, {}, {}, pelicanRamp, true, false, 512u }),
		bright(1.62f, { "nvcbomber", {}, { "nvcbomber_d" }, { "nvcbomber_d1" }, anvil, true }),
		bright(1.80f, { "nvssupplytk", {}, { "nvssupplytk_d" }, { "nvssupplytk_d1" }, mule }),
		bright(2.43f, { "nvconstdoz_a", {}, { "nvconstdoz_ad" }, { "nvconstdoz_d1" }, oxBody }),
		bright(2.17f, { "nvnukecn", {}, { "nvnukecn_d" }, { "nvnukecn_d1" }, mammoth }),
		bright(0.48f, { "nvnukecn_b", {}, {}, {}, mammothShell, true, false, 512u }),
		bright(2.15f, { "nvloutpost", {}, { "nvloutpost_d" }, { "nvloutpost_d1" }, owl }),
		bright(1.80f, { "nvloutpost_a", { "nvloutpost_c" }, { "nvloutpost_ad", "nvloutpost_cd" }, {}, owlFolded, false, false, 1024u }),
		bright(2.22f, { "nvloutpost_b", {}, { "nvloutpost_bd" }, {}, owlRaised, false, false, 1024u }),
		bright(1.46f, { "nvloutpost_d3", {}, {}, {}, owlScrap, false, false, 512u }),
	};
	return s_designs;
}

}
}
}
