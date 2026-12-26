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

// FILE: FamModelsCinema.cpp ////////////////////////////////////////////////////////
// Fire & Manoeuvre: what only the campaigns' scenes show: groups of aircraft, satellites over the
// Earth, the big rocket and its pad, lorries, a train falling with its bridge, columns on a bridge;
// see FamModel.h. Most are moved by their joints, so whatever moves by itself is a part of its own.
/////////////////////////////////////////////////////////////////////////////////

// GeneralsX @feature Jarrod Strachan 24/12/2026 New models: what only the campaigns' scenes show.
#include "FamModelKitSoldiers.h"
#include "FamModelKitTowns.h"

namespace GeneralsX
{
namespace Graphics
{
namespace FamModel
{
namespace
{
using Rings = std::vector<Ring>;
const Tint kGreyJet = { 0.47f, 0.51f, 0.505f, 0.42f, 0.1f, Sheet }, kMark = { 0.80f, 0.81f, 0.80f, 0.5f, 0.0f, Smooth }, kHot = { 0.35f, 0.335f, 0.325f, 0.32f, 0.85f }, kCanopy = { 0.045f, 0.055f, 0.07f, 0.05f };
const Tint kOlive = { 0.385f, 0.38f, 0.32f, 0.5f, 0.05f, Sheet }, kOliveBrown = { 0.36f, 0.295f, 0.215f, 0.5f, 0.05f, Sheet }, kSlate = { 0.175f, 0.22f, 0.27f, 0.45f, 0.05f, Sheet };
const Tint kSage = { 0.345f, 0.395f, 0.275f, 0.5f, 0.0f, Sheet }, kStoneSkin = { 0.60f, 0.59f, 0.53f, 0.48f, 0.0f, Sheet }, kWalk = { 0.20f, 0.205f, 0.20f, 0.85f, 0.0f, Smooth };

// One drawing seen in several places at once: each copy is a part of its own on its own joint.
struct Copies
{
	Builder &b;
	std::vector<Stamp> at = {};

	void add(const char *name, const char *joint, V3 move = { 0.0f, 0.0f, 0.0f })
	{
		b.on(name, joint);
		at.push_back({ b.part, move });
	}
	void use(Tint t, bool both = false)
	{
		b.tint = t;
		b.stamps = at;
		if (both)
			for (const Stamp &s : at)
				b.stamps.push_back({ s.part, s.move + b.across * (2.0f * dot(b.middle, b.across)), true, b.across });
	}
};
// Shapes stand there from here on, turned like that; what is on both sides lies either side of its own middle.
void stand(Builder &b, V3 at, float up, float left, float roll)
{
	b.aim(at, up, left, roll);
	b.middle = at;
	b.across = b.ay;
}
void stand(Builder &b, V3 at, V3 along, V3 left)
{
	b.origin = b.middle = at;
	b.ax = unit(along);
	b.az = unit(cross(b.ax, left));
	b.ay = b.across = cross(b.az, b.ax);
}
// An opening: a rim, walls going in, the dark behind.
void mouth(Builder &b, const Ring &rim, V3 in, float deep, float lip, Tint wall)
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
	b.tint = wall;
	b.loft({ r[1], r[2] }, false, false);
	b.tint = kBore;
	++b.shape;
	b.face(r[2]);
	b.tint = was;
}

// ---- The jets that fly in groups: our Raptor, in fewer pieces -----------------------------------------

void jet(Copies &c)
{
	Builder &b = c.b;
	c.use(kGreyJet);
	auto section = [](float x, float w, float up, float down, float z, float flank) {
		Ring r;
		const P2 half[7] = { { 0.0f, up }, { w * 0.45f, up * 0.9f }, { w * 0.78f, up * 0.5f }, { w, flank }, { w * 0.84f, -down * 0.6f }, { w * 0.55f, -down }, { 0.0f, -down } };
		for (int i = 0; i < 7; ++i)
			r.push_back({ x, half[i].x, z + half[i].y });
		for (int i = 5; i > 0; --i)
			r.push_back({ x, -half[i].x, z + half[i].y });
		return r;
	};
	b.skin({ section(19.3f, 0.14f, 0.12f, 0.12f, -0.2f, 0.0f), section(17.0f, 0.85f, 0.62f, 0.55f, -0.13f, 0.0f), section(11.0f, 1.85f, 1.5f, 1.2f, 0.0f, 0.02f), section(4.0f, 2.3f, 1.95f, 1.6f, 0.05f, 0.1f), section(-3.0f, 2.5f, 1.85f, 1.6f, 0.05f, 0.1f), section(-10.5f, 2.5f, 1.35f, 1.3f, 0.05f, 0.0f) });
	auto bow = [](float x, float w, float z, float h) {
		Ring r;
		for (int i = 0; i <= 6; ++i)
		{
			const float a = 0.52359878f * static_cast<float>(i);
			r.push_back({ x, w * std::cos(a), z + h * std::pow(std::max(std::sin(a), 0.0f), 0.85f) });
		}
		return r;
	};
	b.tint = kCanopy;
	b.skin({ bow(13.4f, 0.12f, 1.05f, 0.08f), bow(12.2f, 0.72f, 1.05f, 0.9f), bow(10.2f, 0.98f, 1.25f, 1.48f), bow(7.9f, 0.75f, 1.5f, 1.05f), bow(6.4f, 0.3f, 1.6f, 0.42f) }, true, true, 0.9f);
	c.use(kGreyJet, true); // the engines' trunks
	auto trunk = [](float x, float in, float out, float top, float low) { return Ring{ { x, in, low }, { x, out - 1.15f, low }, { x, out, 0.2f }, { x, out - 1.15f, top }, { x, in, top + 0.38f } }; };
	Ring lip = trunk(7.2f, 2.05f, 3.65f, 0.95f, -1.35f);
	for (size_t i : { size_t(0), size_t(1), size_t(2) })
		lip[i].x -= 0.9f;
	b.skin({ lip, trunk(4.0f, 1.1f, 4.0f, 1.25f, -1.65f), trunk(-3.0f, 1.1f, 4.05f, 1.2f, -1.6f), trunk(-9.6f, 0.9f, 3.1f, 0.95f, -1.25f) }, false, true, 0.6f);
	mouth(b, lip, kAft, 0.6f, 0.2f, kDark);
	b.tint = kHot;
	auto flap = [](float x, float top, float low) { return Ring{ { x, 0.35f, low }, { x, 2.45f, low }, { x, 2.55f, top }, { x, 0.35f, top } }; };
	b.block({ flap(-9.6f, 1.05f, -1.15f), flap(-13.2f, 0.5f, -0.6f) }, true, false);
	mouth(b, flap(-13.2f, 0.5f, -0.6f), kFore, 1.4f, 0.13f, kGunmetal);
	const V3 la = { 4.3f, 3.7f, 0.15f }, ta = { -8.6f, 3.0f, 0.05f }, lb = { -4.7f, 13.05f, -0.25f }, tb = { -7.3f, 13.05f, -0.25f };
	c.use(kGreyJet, true);
	b.foil(la, ta, lb, tb, kUp, 0.95f, 0.22f, 0.11f, 0.80f);
	const V3 sa = { -9.6f, 2.7f, 0.0f }, sb = { -12.4f, 2.4f, 0.0f }, sc = { -13.0f, 9.2f, 0.0f }, sd = { -15.4f, 8.0f, 0.0f };
	b.foil(sa, sb, sa + (sc - sa) * 0.72f, sb + (sd - sb) * 0.72f, kUp, 0.35f, 0.24f, 0.0f, 1.0f, true);
	const V3 lean = { 0.0f, 0.88f, -0.47f }, fa = { -4.4f, 2.7f, 0.9f }, fb = { -11.0f, 2.7f, 0.6f }, fc = { -8.3f, 5.05f, 5.3f }, fd = { -11.6f, 5.05f, 5.2f };
	b.foil(fa, fb, fc, fd, lean, 0.42f, 0.14f, 0.0f, 0.78f, true);
	b.tint = { 0.40f, 0.435f, 0.44f, 0.45f, 0.1f, Sheet };
	b.foil(la + (lb - la) * 0.03f, ta + (tb - ta) * 0.03f, la + (lb - la) * 0.94f, ta + (tb - ta) * 0.94f, kUp, 0.92f, 0.26f, 0.815f, 1.0f);
	b.foil(fa + (fc - fa) * 0.05f, fb + (fd - fb) * 0.05f, fa + (fc - fa) * 0.93f, fb + (fd - fb) * 0.93f, lean, 0.41f, 0.16f, 0.79f, 1.0f, true);
	c.use(kMark, true);
	b.star(-2.9f, 8.0f, 0.4f, 0.8f);
	c.use(kTeam, true);
	b.foil(la, ta, lb, tb, kUp, 1.02f, 0.28f, 0.0f, 0.105f);
	b.foil(sa + (sc - sa) * 0.725f, sb + (sd - sb) * 0.725f, sc, sd, kUp, 0.27f, 0.14f, 0.0f, 1.0f, true);
	c.use(kTeam);
	b.turned({ 19.0f, 0.0f, -0.2f }, { 21.7f, 0.0f, -0.25f }, { { 0.0f, 0.2f }, { 0.35f, 0.1f }, { 1.0f, 0.015f } }, 6);
	b.foil({ -11.0f, 0.0f, 0.55f }, { -13.6f, 0.0f, 0.4f }, { -12.6f, 0.0f, 1.45f }, { -14.4f, 0.0f, 1.35f }, kLeft, 0.2f, 0.12f, 0.0f, 1.0f, true);
}
void jetsInStep(Builder &b)
{
	Copies c{ b };
	const V3 at[7] = { { 5.75f, -0.33f, 0.0f }, { -35.02f, -43.78f, 0.0f }, { -35.07f, 34.35f, 0.0f }, { -95.98f, -71.42f, 0.0f }, { -96.22f, 68.3f, 0.0f }, { -157.15f, 19.17f, 0.0f }, { -157.01f, -19.69f, 0.0f } };
	const char *const joints[7] = { "CHASSIS01", "2CHASSIS01", "3CHASSIS01", "4CHASSIS01", "5CHASSIS01", "6CHASSIS01", "7CHASSIS01" };
	for (int i = 0; i < 7; ++i)
		c.add(joints[i], joints[i], at[i]);
	b.level();
	jet(c);
}
struct Flown { const char *joint; V3 at; float up, left, roll; };
void jetsApart(Builder &b, const std::vector<Flown> &jets)
{
	for (const Flown &f : jets)
	{
		Copies c{ b };
		c.add(f.joint, f.joint);
		stand(b, f.at, f.up, f.left, f.roll);
		jet(c);
	}
}

// ---- The cargo plane: our Hercules, in fewer pieces -------------------------------------------------

// Its nose forward, as it stands on its wheels. whole: with engines turning, wheels, ramp and the team's colour.
void cargoPlane(Builder &b, V3 at, float up, float left, float roll, bool whole)
{
	auto here = [&] { stand(b, at, up, left, roll); b.middle = b.turnedTo({ 0.0f, 0.2f, 0.0f }) + at; };
	b.plates = 2.0f;
	b.on("HULL", "CHASSIS");
	here();
	b.use(kOlive);
	auto tube = [](float x, float w, float low, float top, float p = 3.0f) { return Builder::oval(x, 0.2f, (low + top) * 0.5f, w, (top - low) * 0.5f, (top - low) * 0.5f, p, 24); };
	const Rings shell = { tube(32.4f, 2.6f, 2.0f, 6.8f, 2.2f), tube(30.4f, 4.0f, 1.0f, 8.4f, 2.4f), tube(27.0f, 5.4f, 0.35f, 10.4f, 2.7f), tube(22.0f, 6.0f, 0.1f, 11.1f), tube(5.0f, 6.1f, 0.0f, 11.2f), tube(-14.0f, 6.1f, 0.0f, 11.2f), tube(-27.0f, 5.9f, 0.4f, 11.2f),
		tube(-40.0f, 4.0f, 4.6f, 11.0f, 2.6f), tube(-52.0f, 2.0f, 8.2f, 10.8f, 2.4f), tube(-55.2f, 0.8f, 9.4f, 10.7f, 2.0f) };
	b.skin(shell);
	b.use(kBlack);
	b.skin({ tube(35.9f, 0.4f, 3.9f, 4.7f, 2.0f), tube(35.0f, 1.6f, 2.7f, 5.8f, 2.0f), tube(33.6f, 2.4f, 2.1f, 6.6f, 2.1f), tube(32.5f, 2.66f, 1.95f, 6.85f, 2.2f) });
	b.use(kCanopy);
	for (float a : { 0.115f, 0.185f, 0.255f, 0.325f })
		b.over(shell, 1.15f, 1.85f, a, a + 0.058f, 0.1f);
	b.over(shell, 1.7f, 2.3f, 0.06f, 0.105f, 0.1f);
	b.over(shell, 1.7f, 2.3f, 0.395f, 0.44f, 0.1f);
	b.use(kOlive, true);
	for (float r : { 3.0f, 4.0f, 5.0f }) // frames round the hull
		b.over(shell, r, r + 0.04f, 0.03f, 0.24f, 0.08f);
	b.skin({ Builder::oval(4.0f, 5.8f, 2.0f, 0.6f, 0.7f, 0.9f, 2.4f, 14), Builder::oval(1.0f, 5.9f, 2.2f, 1.7f, 1.9f, 2.0f, 2.8f, 14), Builder::oval(-18.4f, 5.9f, 2.2f, 1.7f, 1.9f, 2.0f, 2.8f, 14), Builder::oval(-21.0f, 5.7f, 2.0f, 0.5f, 0.6f, 0.7f, 2.4f, 14) });
	const V3 la = { 5.2f, 3.2f, 10.6f }, ta = { -8.6f, 3.2f, 10.4f }, lb = { 3.6f, 55.8f, 10.4f }, tb = { -2.6f, 55.8f, 10.4f };
	auto part = [&](float from, float to, float t0, float t1, float c0, float c1) { b.foil(la + (lb - la) * from, ta + (tb - ta) * from, la + (lb - la) * to, ta + (tb - ta) * to, kUp, t0, t1, c0, c1); };
	part(0.0f, 1.0f, 1.9f, 0.7f, 0.0f, 0.78f);
	b.foil({ -44.6f, 1.0f, 10.3f }, { -53.6f, 1.0f, 10.3f }, { -47.0f, 22.0f, 10.3f }, { -52.4f, 22.0f, 10.3f }, kUp, 1.1f, 0.5f, 0.0f, 0.68f);
	b.use(kOliveBrown, true);
	part(0.07f, 0.52f, 1.85f, 1.25f, 0.79f, 1.0f);
	part(0.54f, 0.96f, 1.25f, 0.75f, 0.79f, 1.0f);
	b.foil({ -44.6f, 2.2f, 10.3f }, { -53.6f, 2.2f, 10.3f }, { -47.0f, 21.2f, 10.3f }, { -52.4f, 21.2f, 10.3f }, kUp, 1.1f, 0.5f, 0.69f, 1.0f);
	b.use(kRed, true);
	b.box(0.2f, 1.2f, 55.2f, 55.9f, 10.5f, 10.95f, 0.1f);
	b.use(kCanopy, true);
	for (int i = 0; i < 4; ++i)
		b.turned({ 17.5f - 11.5f * static_cast<float>(i), 5.9f, 7.4f }, { 17.5f - 11.5f * static_cast<float>(i), 6.32f, 7.4f }, { { 0.0f, 0.62f }, { 1.0f, 0.55f } }, 10);
	for (float y : { 13.7f, 28.0f }) // (the discs of the propellers are the game's)
	{
		const float m = 0.2f + y;
		b.use(kOlive, true);
		b.skin({ Builder::oval(11.4f, m, 8.6f, 0.95f, 1.0f, 1.3f, 2.4f, 16), Builder::oval(9.6f, m, 8.6f, 1.35f, 1.35f, 1.75f, 2.4f, 16), Builder::oval(4.0f, m, 8.9f, 1.4f, 1.5f, 1.8f, 2.4f, 16), Builder::oval(-3.0f, m, 9.4f, 1.0f, 1.0f, 1.2f, 2.2f, 16), Builder::oval(-5.4f, m, 9.6f, 0.5f, 0.6f, 0.6f, 2.0f, 16) });
		b.tint = kBore;
		b.plaque({ 11.0f, m, 7.4f }, kOnFront, kUp, { { -0.7f, 0.2f }, { -0.45f, -0.35f }, { 0.45f, -0.35f }, { 0.7f, 0.2f } }, 0.6f);
		b.turned({ -2.5f, m, 8.3f }, { -4.2f, m, 8.4f }, { { 0.0f, 0.42f }, { 1.0f, 0.4f } }, 8);
		b.tint = kSteel;
		b.turned({ 11.4f, m, 8.6f }, { 13.8f, m, 8.6f }, { { 0.0f, 0.95f }, { 0.4f, 0.85f }, { 0.8f, 0.45f }, { 1.0f, 0.05f } }, 12);
	}
	b.use(kOlive);
	b.foil({ -36.4f, 0.2f, 10.4f }, { -53.4f, 0.2f, 10.4f }, { -48.4f, 0.2f, 30.0f }, { -54.4f, 0.2f, 30.0f }, kLeft, 1.5f, 0.7f, 0.0f, 0.7f);
	b.foil({ -24.0f, 0.2f, 10.9f }, { -44.0f, 0.2f, 10.9f }, { -36.6f, 0.2f, 14.6f }, { -44.0f, 0.2f, 14.6f }, kLeft, 0.9f, 0.7f, 0.0f, 1.0f);
	b.use(kOliveBrown);
	b.foil({ -36.4f, 0.2f, 11.4f }, { -53.4f, 0.2f, 11.4f }, { -48.4f, 0.2f, 29.0f }, { -54.4f, 0.2f, 29.0f }, kLeft, 1.45f, 0.7f, 0.71f, 1.0f);
	b.use(kMark);
	for (float s : { 1.0f, -1.0f })
	{
		b.roundel({ -47.4f, 0.2f + s * 0.68f, 20.0f }, { -s, 0.0f, 0.0f }, kUp, 1.5f);
		b.stencil({ -29.4f, 0.2f + s * 6.0f, 7.8f }, { -s, -0.12f, 0.0f }, kUp, 2.0f, "80");
	}
	b.stencil({ 0.6f, -20.4f, 11.72f }, kRight, kFore, 2.8f, "80");
	b.roundel({ 0.6f, 20.6f, 11.72f }, kRight, kFore, 1.6f);
	if (!whole)
		return;
	const char *const joints[4] = { "PROPELLER01", "PROPELLER02", "PROPELLER03", "PROPELLER04" }, *const names[4] = { "BLADES1", "BLADES2", "BLADES3", "BLADES4" };
	const float across[4] = { -13.3f, -27.6f, 13.9f, 28.1f };
	std::vector<Stamp> all;
	for (int i = 0; i < 4; ++i)
	{
		b.on(names[i], joints[i]);
		all.push_back({ b.part, {} });
	}
	here();
	for (int i = 0; i < 4; ++i)
		all[static_cast<size_t>(i)].move = b.turnedTo({ 0.0f, across[i], 0.0f });
	b.stamps = all;
	b.tint = kGunmetal;
	for (int i = 0; i < 4; ++i)
	{
		const float a = 1.5707963f * static_cast<float>(i) + 0.5f, c = std::cos(a), q = std::sin(a);
		for (float f : { 1.0f, -1.0f })
			b.plaque({ 12.0f, c * 3.6f, 8.6f + q * 3.6f }, V3{ 0.45f, -q, c } * f, { 0.0f, c, q }, 0.75f, 6.0f, 0.07f);
	}
	b.on("WHEELS", "CYLINDER12");
	here();
	const float m = 0.1f, r = 1.05f;
	b.tint = kGunmetal;
	b.stamps.clear();
	for (float s : { 1.0f, -1.0f }) // two by two behind one another
		for (float x : { -17.7f, -15.5f, -10.3f, -8.1f })
			b.stamps.push_back({ b.part, b.turnedTo(V3{ x, m + s * 3.35f, 0.12f }), s < 0.0f, b.across });
	for (float s : { 1.0f, -1.0f })
		for (float x : { 21.8f, 24.0f })
			b.stamps.push_back({ b.part, b.turnedTo(V3{ x, m + s * 0.55f, 0.12f }), s < 0.0f, b.across });
	const V3 origin = b.origin; // (a shape turned over is turned about the world's middle, so it is drawn there)
	for (Stamp &s : b.stamps)
		s.move = s.move + origin;
	b.origin = {};
	b.tyre({ 0.0f, 0.0f, 0.0f }, r, 1.0f, 0, kDish);
	b.origin = origin;
	b.use(kGunmetal);
	for (float x : { -16.6f, -9.2f })
		for (float s : { 1.0f, -1.0f })
		{
			b.box(x - 1.6f, x + 1.6f, m + s * 2.2f - 0.25f, m + s * 2.2f + 0.25f, -0.08f, 0.37f, 0.08f);
			b.rod({ x, m + s * 2.2f, 0.1f }, { x, m + s * 2.2f, 4.3f }, 0.32f, 8);
		}
	b.rod({ 22.9f, m, 0.1f }, { 22.9f, m, 4.0f }, 0.3f, 8);
	b.on("RAMP", "DOOR01");
	here();
	b.use(kOlive);
	b.slab({ { -37.6f, 2.5f }, { -28.0f, 0.0f }, { -28.0f, 0.4f }, { -37.6f, 2.9f } }, -2.9f, 3.5f, 0.08f);
	b.use(kGunmetal);
	for (int i = 0; i < 7; ++i)
	{
		const float x = -29.2f - 1.2f * static_cast<float>(i), z = 0.42f - (x + 28.0f) * 0.26f;
		b.rod({ x, -2.5f, z }, { x, 3.1f, z }, 0.12f, 5);
	}
	b.on("TEAM", "HOUSECOLOR01|CHASSIS");
	here();
	b.use(kTeam);
	for (float a : { 0.165f, 0.305f })
	{
		b.over(shell, 3.15f, 3.97f, a, a + 0.03f, 0.1f);
		b.over(shell, 4.75f, 6.0f, a, a + 0.03f, 0.1f);
	}
	b.use(kTeam, true);
	b.box(1.9f, 4.6f, 34.4f, 42.4f, 10.7f, 11.08f, 0.08f);
}

// ---- The bomber: our Spirit ---------------------------------------------------------------------------

void bomberHull(Builder &b, bool open)
{
	b.plates = 2.4f;
	b.use(kSlate, true);
	struct Rib { float y, lead, trail, up, down; };
	const Rib ribs[] = { { 0.0f, 32.2f, -32.6f, 3.2f, 2.8f }, { 8.8f, 23.2f, -20.8f, 2.9f, 2.6f }, { 15.0f, 16.9f, -29.0f, 2.2f, 2.0f }, { 27.4f, 4.2f, -16.6f, 1.2f, 1.1f }, { 45.8f, -14.6f, -33.0f, 0.7f, 0.6f }, { 54.9f, -23.9f, -24.6f, 0.15f, 0.12f } };
	Rings wing;
	for (const Rib &r : ribs)
	{
		Ring o;
		auto at = [&](float c, bool top) { const float h = std::pow(c, 0.6f) * std::pow(1.0f - c, 0.75f) * 1.85f; return V3{ r.lead + (r.trail - r.lead) * c, r.y, (top ? r.up : -r.down) * h + (top ? 0.06f : -0.06f) }; };
		for (int i = 0; i <= 8; ++i)
			o.push_back(at(static_cast<float>(i * i) / 64.0f * 0.995f + 0.002f, true));
		for (int i = 8; i >= 0; --i)
			o.push_back(at(static_cast<float>(i * i) / 64.0f * 0.995f + 0.002f, false));
		wing.push_back(o);
	}
	b.skin(wing, false, true, 1.0f);
	b.use(kSlate);
	auto hump = [](float x, float y, float w, float h) { return Builder::oval(x, y, 0.6f, w, h, 1.0f, 2.2f, 20); };
	const Rings shell = { hump(29.6f, 0.0f, 0.5f, 0.6f), hump(26.0f, 0.0f, 3.3f, 3.1f), hump(20.0f, 0.0f, 5.1f, 5.3f), hump(10.0f, 0.0f, 5.9f, 6.0f), hump(-4.0f, 0.0f, 5.5f, 5.3f), hump(-18.0f, 0.0f, 4.0f, 3.0f), hump(-27.0f, 0.0f, 2.0f, 0.9f) };
	b.skin(shell);
	b.use(kSlate, true);
	b.skin({ hump(11.6f, 10.4f, 2.2f, 2.7f), hump(8.0f, 10.4f, 3.2f, 3.6f), hump(-4.0f, 10.4f, 3.0f, 3.2f), hump(-14.0f, 10.2f, 2.4f, 1.7f), hump(-19.0f, 10.0f, 1.6f, 0.7f) }, false);
	mouth(b, hump(11.6f, 10.4f, 2.2f, 2.7f), kAft, 1.5f, 0.3f, kDark);
	b.use(kBore, true);
	b.plate({ { -14.8f, 8.9f }, { -19.6f, 8.6f }, { -19.6f, 11.4f }, { -14.8f, 11.6f } }, 1.9f, 2.25f, 0.1f);
	b.use(kCanopy, true);
	b.over(shell, 0.95f, 1.45f, 0.165f, 0.242f, 0.12f);
	b.over(shell, 1.12f, 1.7f, 0.09f, 0.152f, 0.12f);
	b.use({ 0.105f, 0.12f, 0.14f, 0.5f, 0.05f, Smooth }, true);
	auto panel = [&](float y0, float y1, float back0, float back1, float wide, float z) { b.plate({ { back0 + wide, y0 }, { back0 + 0.5f, y0 }, { back1 + 0.5f, y1 }, { back1 + wide, y1 } }, -z, z, 0.05f); };
	panel(29.4f, 36.2f, -18.6f, -24.6f, 3.4f, 0.55f);
	panel(37.0f, 43.8f, -25.2f, -31.0f, 3.4f, 0.45f);
	panel(17.0f, 25.4f, -27.0f, -18.6f, 3.4f, 0.92f);
	b.use({ 0.42f, 0.47f, 0.52f, 0.5f, 0.0f, Smooth });
	for (float s : { 1.0f, -1.0f })
		b.roundel({ -6.0f, s * 22.5f, 2.05f }, kRight, kFore, 1.7f);
	b.use(kSlate);
	if (!open)
	{
		b.plate({ { 24.0f, -2.2f }, { 26.5f, 0.0f }, { 24.0f, 2.2f }, { -18.0f, 7.5f }, { -24.0f, 0.0f }, { -18.0f, -7.5f } }, -4.3f, -1.4f, 1.0f, 0.0f);
		return;
	}
	// Its belly, round the bay the bombs hang in.
	const Tint inside = { 0.52f, 0.53f, 0.49f, 0.6f, 0.0f, Sheet };
	const float x0 = -12.0f, x1 = 20.0f, half = 8.6f, low = -4.4f, top = -0.8f;
	for (float s : { 1.0f, -1.0f })
		b.block({ { { x1 + 9.0f, s * 1.5f, -1.0f }, { x0 - 17.0f, s * 1.5f, -1.0f }, { x0 - 12.0f, s * (half + 1.4f), -1.0f }, { x1 + 1.5f, s * (half + 1.4f), -1.0f } }, { { x1 + 1.0f, s * half, low }, { x0 - 3.0f, s * half, low }, { x0 - 3.0f, s * (half + 1.0f), low + 0.2f }, { x1 + 1.0f, s * (half + 1.0f), low + 0.2f } } });
	for (float s : { 1.0f, -1.0f })
	{
		const float x = s > 0.0f ? x1 : x0, far = s > 0.0f ? x1 + 9.5f : x0 - 17.5f;
		b.block({ { { x, -half - 0.6f, low }, { x, half + 0.6f, low }, { x, half + 0.6f, -0.6f }, { x, -half - 0.6f, -0.6f } }, { { far, -1.2f, low + 2.6f }, { far, 1.2f, low + 2.6f }, { far, 1.2f, -0.6f }, { far, -1.2f, -0.6f } } });
	}
	b.tint = inside;
	b.box(x0, x1, -half, half, top - 0.6f, top, 0.0f);
	b.tint = kGunmetal;
	for (int i = 0; i < 9; ++i)
		b.box(x0 + 1.6f + 3.6f * static_cast<float>(i) - 0.25f, x0 + 1.6f + 3.6f * static_cast<float>(i) + 0.25f, -half, half, top - 1.1f, top - 0.5f);
	for (float y : { -3.1f, 0.0f, 3.4f })
		b.box(x0 + 1.0f, x1 - 1.0f, y - 0.3f, y + 0.3f, top - 1.6f, top - 1.0f, 0.1f);
}
const Tint kBombGreen = { 0.30f, 0.33f, 0.22f, 0.5f, 0.0f, Smooth }, kBombRing = { 0.72f, 0.56f, 0.12f, 0.5f, 0.0f, Smooth };
// A bomb lying along x: its tail at 0, ten and a half long.
void bomb(Builder &b)
{
	const V3 a = { 0.0f, 0.0f, 0.0f }, c = { 10.7f, 0.0f, 0.0f };
	b.tint = kBombGreen;
	b.turned(a, c, { { 0.0f, 0.42f }, { 0.06f, 0.5f }, { 0.28f, 0.98f }, { 0.4f, 1.1f }, { 0.72f, 1.1f }, { 0.86f, 0.88f }, { 0.95f, 0.5f }, { 0.96f, 0.0f } }, 10, false);
	b.tint = kBombRing;
	b.turned(a, c, { { 0.76f, 1.0f }, { 0.765f, 1.12f }, { 0.80f, 1.07f }, { 0.81f, 0.9f } }, 10, false);
	b.tint = kGunmetal;
	b.turned(a, c, { { 0.94f, 0.36f }, { 0.985f, 0.3f }, { 1.0f, 0.12f } }, 6);
	for (float x : { 5.0f, 7.0f })
		b.box(x - 0.2f, x + 0.2f, -0.12f, 0.12f, 0.9f, 1.35f);
	b.tint = kBombGreen;
	for (int i = 0; i < 4; ++i)
	{
		const float t = 0.78539816f + 1.5707963f * static_cast<float>(i), y = std::cos(t), z = std::sin(t);
		b.foil({ 2.6f, y * 0.6f, z * 0.6f }, { 0.1f, y * 0.4f, z * 0.4f }, { 1.7f, y * 1.5f, z * 1.5f }, { 0.0f, y * 1.5f, z * 1.5f }, { 0.0f, -z, y }, 0.16f, 0.12f, 0.0f, 1.0f, true);
	}
	b.turned(a, { 1.5f, 0.0f, 0.0f }, { { 0.05f, 1.28f }, { 0.05f, 1.4f }, { 0.95f, 1.4f }, { 0.95f, 1.28f } }, 10, false);
}
void sixBombs(Builder &b, const V3 at[6])
{
	Copies c{ b };
	const char *const joints[6] = { "MESH05", "MESH06", "MESH07", "MESH08", "MESH09", "MESH10" };
	for (int i = 0; i < 6; ++i)
		c.add(joints[i], joints[i], at[i]);
	b.level();
	c.use(kBombGreen);
	bomb(b);
}
void bombsFalling(Builder &b)
{
	const V3 at[6] = { { -63.8f, -27.36f, 0.0f }, { -28.4f, 6.75f, 0.0f }, { -84.1f, 64.29f, 0.0f }, { 59.8f, 66.07f, 0.0f }, { 29.5f, 6.97f, 0.0f }, { 37.5f, -58.46f, 0.0f } };
	sixBombs(b, at);
}

// ---- The Chinook, in fewer pieces -----------------------------------------------------------------------

void chinookCopy(Builder &b)
{
	const V3 at = { 2.29f, 0.16f, 0.24f };
	auto here = [&] { stand(b, at, 0.0f, 0.0f, 0.0f); };
	b.plates = 1.0f;
	b.on("HULL", "CHASSIS2");
	here();
	b.use(kSage);
	auto tube = [](float x, float w, float low, float top) { return Builder::oval(x, 0.0f, (low + top) * 0.5f, w, (top - low) * 0.5f, (top - low) * 0.5f, 3.6f, 20); };
	const Rings shell = { tube(18.6f, 1.5f, 3.4f, 5.6f), tube(17.6f, 2.7f, 2.7f, 7.1f), tube(15.4f, 3.45f, 2.3f, 9.0f), tube(12.8f, 3.8f, 2.15f, 10.1f), tube(9.0f, 3.9f, 2.1f, 10.4f), tube(-6.0f, 3.9f, 2.1f, 10.4f), tube(-13.5f, 3.9f, 2.1f, 10.4f), tube(-18.4f, 3.75f, 4.6f, 10.5f), tube(-22.0f, 3.3f, 7.6f, 10.6f) };
	b.skin(shell);
	for (float r : { 3.6f, 4.5f, 5.9f })
		b.over(shell, r, r + 0.04f, -0.08f, 0.58f, 0.1f);
	b.use(kStoneSkin, true);
	auto tank = [](float x, float w, float low, float top) { return Builder::oval(x, 3.5f, (low + top) * 0.5f, w, (top - low) * 0.5f, (top - low) * 0.5f, 4.4f, 14); };
	b.skin({ tank(12.0f, 0.6f, 2.9f, 4.2f), tank(10.4f, 1.5f, 2.1f, 5.5f), tank(3.0f, 1.62f, 2.0f, 5.8f), tank(-4.6f, 1.5f, 2.1f, 5.6f), tank(-12.0f, 1.62f, 2.0f, 5.8f), tank(-15.0f, 0.6f, 3.2f, 4.9f) });
	auto pylon = [](float z, float x0, float x1, float w, float nose) { return Ring{ { x0, w * 0.35f, z }, { x0 + nose, w, z }, { x1 - nose * 0.6f, w, z }, { x1, w * 0.4f, z }, { x1, -w * 0.4f, z }, { x1 - nose * 0.6f, -w, z }, { x0 + nose, -w, z }, { x0, -w * 0.35f, z } }; };
	b.use(kSage);
	b.block({ pylon(9.4f, 5.6f, 15.0f, 3.0f, 1.8f), pylon(10.9f, 6.3f, 14.2f, 2.6f, 1.6f) }, false);
	b.block({ pylon(9.6f, -22.6f, -10.6f, 3.2f, 2.0f), pylon(11.7f, -22.5f, -11.9f, 2.5f, 1.8f) }, false);
	b.use(kStoneSkin);
	b.block({ pylon(10.9f, 6.5f, 14.0f, 2.45f, 1.5f), pylon(13.2f, 7.4f, 13.3f, 1.8f, 1.2f), pylon(13.5f, 7.9f, 12.9f, 1.4f, 1.0f) }, false);
	b.block({ pylon(11.7f, -22.3f, -12.2f, 2.35f, 1.7f), pylon(12.9f, -22.2f, -12.8f, 2.05f, 1.6f), pylon(15.2f, -21.6f, -13.4f, 1.6f, 1.3f), pylon(15.6f, -21.0f, -14.2f, 1.2f, 1.0f) }, false);
	b.use(kGrille);
	b.plaque({ 13.72f, 0.0f, 12.0f }, kOnFront, { -0.3f, 0.0f, 1.0f }, 1.5f, 1.0f, 0.1f);
	b.plaque({ -12.86f, 0.0f, 13.6f }, kOnFront, { -0.3f, 0.0f, 1.0f }, 1.1f, 1.5f, 0.1f);
	b.use(kWalk, true);
	b.over(shell, 1.02f, 2.62f, 0.06f, 0.2499f, 0.05f);
	b.use(kCanopy, true);
	b.over(shell, 1.12f, 1.92f, 0.172f, 0.246f, 0.1f);
	b.over(shell, 1.98f, 2.45f, 0.165f, 0.243f, 0.1f);
	b.over(shell, 1.15f, 1.85f, 0.078f, 0.162f, 0.1f);
	b.over(shell, 1.92f, 2.5f, 0.078f, 0.155f, 0.1f);
	b.over(shell, 0.3f, 0.95f, 0.86f, 0.95f, 0.08f);
	for (int i = 0; i < 5; ++i)
	{
		const float x = 8.7f - 4.5f * static_cast<float>(i);
		b.tint = kWalk;
		b.turned({ x, 3.7f, 7.9f }, { x, 4.02f, 7.9f }, { { 0.0f, 0.8f }, { 1.0f, 0.7f } }, 12);
		b.tint = kCanopy;
		b.turned({ x, 3.7f, 7.9f }, { x, 4.06f, 7.9f }, { { 0.0f, 0.56f }, { 1.0f, 0.53f } }, 10);
	}
	b.use(kStoneSkin, true);
	b.turned({ -11.4f, 3.75f, 10.85f }, { -20.4f, 3.75f, 10.5f }, { { 0.0f, 0.7f }, { 0.06f, 1.2f }, { 0.8f, 1.32f }, { 1.0f, 1.0f } }, 16, false);
	b.box(-18.6f, -14.6f, 2.0f, 3.4f, 10.2f, 11.2f, 0.2f);
	b.tint = kHot;
	b.turned({ -20.2f, 3.75f, 10.5f }, { -21.8f, 3.9f, 10.6f }, { { 0.0f, 1.0f }, { 1.0f, 0.85f } }, 14, false);
	b.tint = kBore;
	b.turned({ -20.2f, 3.75f, 10.5f }, { -21.8f, 3.9f, 10.6f }, { { 1.0f, 0.85f }, { 0.5f, 0.74f }, { 0.5f, 0.0f } }, 14, false);
	b.turned({ -11.5f, 3.75f, 10.85f }, { -11.3f, 3.75f, 10.85f }, { { 0.0f, 0.66f }, { 1.0f, 0.6f } }, 12);
	const V3 o = b.origin;
	b.origin = {};
	b.stamps = { { b.part, o + V3{ 5.2f, 4.3f, 1.05f }, false }, { b.part, o + V3{ 5.2f, -4.3f, 1.05f }, true }, { b.part, o + V3{ -14.0f, 4.2f, 1.05f }, false }, { b.part, o + V3{ -14.0f, -4.2f, 1.05f }, true } };
	b.tyre({ 0.0f, 0.0f, 0.0f }, 1.12f, 0.95f, 0, kDish);
	b.tint = kGunmetal;
	b.rod({ 0.0f, -0.5f, 0.0f }, { 0.4f, -0.7f, 1.9f }, 0.24f, 6);
	b.origin = o;
	b.use(kWalk, true);
	b.over(shell, 4.1f, 5.9f, 0.2f, 0.222f, 0.05f);
	b.use(kStoneSkin);
	for (float x : { 5.4f, 3.65f, 1.9f, 0.15f, -7.05f, -8.8f })
		b.box(x - 1.6f, x, -0.75f, 0.75f, 10.2f, 10.95f, 0.2f);
	b.tint = kBlack;
	b.turned({ -4.2f, 0.0f, 10.1f }, { -4.2f, 0.0f, 10.72f }, { { 0.0f, 2.42f }, { 0.8f, 2.42f }, { 1.0f, 2.3f } }, 20);
	b.tint = kWhite;
	b.star(-4.2f, 0.0f, 10.78f, 2.1f);
	b.tint = kStoneSkin; // the ramp
	b.plaque({ -18.2f, 0.0f, 4.72f }, kOnBack, { -0.8f, 0.0f, 0.72f }, 5.4f, 5.0f, 0.18f, 0.05f);
	for (float s : { 1.0f, -1.0f })
	{
		b.tint = kBlack;
		b.stencil({ -17.6f, s * 1.92f, 14.0f }, { -s, 0.0f, 0.0f }, { 0.0f, -0.2f * s, 1.0f }, 1.7f, "35");
		b.tint = kMark;
		b.roundel({ -11.6f, s * 3.98f, 8.0f }, { -s, 0.0f, 0.0f }, kUp, 0.85f);
	}
	auto head = [&](const char *name, const char *joint, V3 c) {
		b.on(name, joint);
		b.use(kGunmetal);
		b.turned(c - kUp * 0.8f, c + kUp * 0.1f, { { 0.0f, 0.8f }, { 0.4f, 0.8f }, { 0.45f, 1.45f }, { 0.9f, 1.4f }, { 1.0f, 1.1f } }, 14);
		for (int i = 0; i < 3; ++i)
		{
			const float a = 2.0943951f * static_cast<float>(i);
			const V3 way = { std::cos(a), std::sin(a), 0.0f };
			b.turned(c + way * 0.9f - kUp * 0.2f, c + way * 3.2f, { { 0.0f, 0.4f }, { 0.55f, 0.38f }, { 0.6f, 0.5f }, { 0.75f, 0.5f }, { 1.0f, 0.18f } }, 6);
		}
		b.tint = kStoneSkin;
		b.turned(c + kUp * 0.05f, c + kUp * 0.75f, { { 0.0f, 1.0f }, { 0.4f, 0.9f }, { 0.8f, 0.55f }, { 1.0f, 0.1f } }, 14);
	};
	head("ROTORF", "PROPELLER02", { 13.42f, 0.2f, 14.27f });
	head("ROTORR", "PROPELLER03", { -16.38f, 0.2f, 16.24f });
	b.on("TEAM", "HOUSECOLOR02");
	here();
	b.use(kTeam);
	b.over(shell, 4.05f, 4.22f, -0.03f, 0.53f, 0.12f);
	b.over(shell, 5.1f, 5.42f, -0.03f, 0.53f, 0.12f);
	b.block({ pylon(11.55f, 6.55f, 13.95f, 2.36f, 1.5f), pylon(12.35f, 6.95f, 13.6f, 2.16f, 1.4f) });
	b.block({ pylon(12.0f, -22.5f, -12.2f, 2.42f, 1.75f), pylon(13.0f, -22.4f, -12.7f, 2.16f, 1.65f) });
	b.use(kTeam, true);
	b.over(shell, 4.22f, 5.1f, 0.0f, 0.022f, 0.09f);
	b.turned({ -14.4f, 3.75f, 10.75f }, { -17.6f, 3.75f, 10.62f }, { { 0.0f, 1.3f }, { 0.02f, 1.4f }, { 0.98f, 1.4f }, { 1.0f, 1.31f } }, 16, false);
}

// ---- What falls or is fired ------------------------------------------------------------------------------

// The Comanche's five blades, come off in one piece.
void looseBlades(Builder &b)
{
	const Tint blade = { 0.10f, 0.105f, 0.105f, 0.5f, 0.1f, Sheet };
	b.on("BLADES", "PROPELLER01");
	b.use(kGunmetal);
	b.turned({ 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.1f }, { { 0.0f, 1.3f }, { 0.25f, 1.9f }, { 0.7f, 1.85f }, { 1.0f, 1.0f } }, 10);
	for (int i = 0; i < 5; ++i)
	{
		const float a = 1.2566371f * static_cast<float>(i), c = std::cos(a), s = std::sin(a);
		const V3 way = { c, s, 0.0f }, side = { -s, c, 0.0f };
		auto at = [&](float out, float over, float z) { return way * out + side * over + kUp * z; };
		b.tint = kGunmetal;
		b.turned(at(1.4f, 0.0f, 0.55f), at(4.6f, 0.0f, 0.5f), { { 0.0f, 0.55f }, { 0.6f, 0.5f }, { 0.65f, 0.7f }, { 0.9f, 0.65f }, { 1.0f, 0.3f } }, 6);
		b.tint = blade;
		b.foil(at(3.8f, 0.6f, 0.5f), at(3.8f, -0.75f, 0.4f), at(24.2f, 0.6f, 0.3f), at(24.2f, -0.75f, 0.2f), kUp, 0.3f, 0.2f);
		b.tint = kBombRing;
		b.foil(at(24.2f, 0.6f, 0.3f), at(24.2f, -0.75f, 0.2f), at(26.2f, 0.45f, 0.28f), at(26.2f, -0.75f, 0.2f), kUp, 0.22f, 0.16f);
		b.tint = kSteel;
		b.foil(at(16.0f, 0.62f, 0.38f), at(16.0f, -0.76f, 0.28f), at(17.2f, 0.62f, 0.38f), at(17.2f, -0.76f, 0.28f), kUp, 0.3f, 0.3f);
	}
}
// The howitzer's shell at the head of the streak, which is the game's.
void howitzerShell(Builder &b)
{
	const V3 a = { 66.0f, 0.2f, 0.3f }, c = { 82.0f, 0.2f, 0.3f };
	b.on("SHELL", "PLANE01");
	b.use({ 0.33f, 0.35f, 0.25f, 0.45f, 0.1f, Smooth });
	b.turned(a, c, { { 0.0f, 1.55f }, { 0.12f, 1.9f }, { 0.55f, 1.9f }, { 0.78f, 1.45f }, { 0.94f, 0.7f }, { 0.945f, 0.0f } }, 18, false);
	b.tint = kBronze; // the band that takes the rifling, the fuse
	b.turned(a, c, { { 0.14f, 1.85f }, { 0.145f, 2.05f }, { 0.21f, 2.05f }, { 0.215f, 1.85f } }, 18, false);
	b.turned(a, c, { { 0.94f, 0.68f }, { 0.985f, 0.5f }, { 1.0f, 0.15f } }, 12);
	b.tint = kBombRing;
	b.turned(a, c, { { 0.5f, 1.88f }, { 0.505f, 1.95f }, { 0.55f, 1.95f }, { 0.555f, 1.8f } }, 18, false);
	b.tint = kGunmetal;
	b.turned(a, a - kFore * 0.3f, { { 0.0f, 1.5f }, { 1.0f, 1.1f } }, 14);
}
// The big rocket's load: a capsule that comes down, and three bombs it lets go.
void rocketLoad(Builder &b)
{
	const Tint rust = { 0.60f, 0.285f, 0.05f, 0.42f, 0.1f, Smooth }, amber = { 0.80f, 0.45f, 0.08f, 0.42f, 0.05f, Smooth };
	struct Load { const char *name, *joint; V3 at, way, left; float size; };
	const Load loads[4] = { { "CAPSULE", "CAPSULE", { 11.06f, 0.0f, -2000.0f }, { 0.8f, 0.0f, -0.6f }, { 0.0f, 1.0f, 0.0f }, 2.05f }, { "BOMB1", "BOMB_01", { 66.45f, 30.37f, 281.26f }, { 0.55f, 0.61f, -0.58f }, { -0.4975f, 0.7959f, 0.3653f }, 1.0f },
		{ "BOMB2", "BOMB_02", { 74.97f, -28.24f, 281.26f }, { 0.69f, -0.50f, -0.52f }, { 0.4258f, 0.8657f, -0.2674f }, 1.0f }, { "BOMB3", "BOMB_03", { 74.09f, 0.0f, 304.02f }, { 0.88f, 0.0f, -0.47f }, { 0.0f, 1.0f, 0.0f }, 1.0f } };
	for (const Load &l : loads)
	{
		b.on(l.name, l.joint);
		stand(b, l.at, l.way, l.left);
		const float s = l.size, tail = l.size > 1.5f ? 5.2f : 3.6f, nose = l.size > 1.5f ? 4.9f : 3.7f;
		const V3 a = { -tail, 0.0f, 0.0f }, c = { nose, 0.0f, 0.0f };
		b.tint = rust;
		b.turned(a, c, { { 0.0f, 0.75f * s }, { 0.08f, 1.05f * s }, { 0.22f, 1.35f * s }, { 0.66f, 1.35f * s }, { 0.82f, 1.05f * s }, { 0.94f, 0.55f * s }, { 1.0f, 0.12f * s } }, 16);
		b.tint = amber;
		b.turned(a, c, { { 0.28f, 1.3f * s }, { 0.29f, 1.45f * s }, { 0.36f, 1.45f * s }, { 0.37f, 1.3f * s } }, 16, false);
		b.turned(a, c, { { 0.56f, 1.3f * s }, { 0.57f, 1.45f * s }, { 0.64f, 1.45f * s }, { 0.65f, 1.3f * s } }, 16, false);
		b.tint = kHazard;
		b.turned(a, c, { { 0.40f, 1.34f * s }, { 0.41f, 1.39f * s }, { 0.52f, 1.39f * s }, { 0.53f, 1.34f * s } }, 16, false);
		b.tint = rust;
		for (int i = 0; i < 4; ++i)
		{
			const float t = 0.78539816f + 1.5707963f * static_cast<float>(i), y = std::cos(t) * s, z = std::sin(t) * s;
			b.foil({ -tail * 0.45f, y * 1.2f, z * 1.2f }, { -tail, y * 0.7f, z * 0.7f }, { -tail * 0.72f, y * 1.75f, z * 1.75f }, { -tail, y * 1.75f, z * 1.75f }, { 0.0f, -z, y }, 0.24f * s, 0.16f * s, 0.0f, 1.0f, true);
		}
	}
}

// ---- Far backgrounds: the Earth from above, clouds, ground under a bomber ---------------------------------

float chance(int x, int y)
{
	uint32_t h = static_cast<uint32_t>(x) * 374761393u + static_cast<uint32_t>(y) * 668265263u;
	h = (h ^ (h >> 13)) * 1274126177u;
	return static_cast<float>((h ^ (h >> 16)) & 0xffffu) / 65535.0f;
}
float billows(float x, float y, int octaves = 5)
{
	float sum = 0.0f, size = 0.5f;
	for (int i = 0; i < octaves; ++i, size *= 0.5f)
	{
		const float fx = std::floor(x), fy = std::floor(y), u = (x - fx) * (x - fx) * (3.0f - 2.0f * (x - fx)), v = (y - fy) * (y - fy) * (3.0f - 2.0f * (y - fy));
		const int k = static_cast<int>(fx) + i * 57, l = static_cast<int>(fy) + i * 131;
		const float low = chance(k, l) + (chance(k + 1, l) - chance(k, l)) * u, high = chance(k, l + 1) + (chance(k + 1, l + 1) - chance(k, l + 1)) * u;
		sum += (low + (high - low) * v) * size;
		x = x * 2.03f + 1.7f;
		y = y * 2.03f + 9.2f;
	}
	return sum;
}
float rise(float from, float to, float x)
{
	const float t = std::clamp((x - from) / (to - from), 0.0f, 1.0f);
	return t * t * (3.0f - 2.0f * t);
}
V3 mixed(V3 a, V3 c, float t) { return a + (c - a) * t; }

// A sheet of n rows (along x) of m panes (to the right), its corners coloured one by one. where: of row and pane; metres:
// how large it passes for on the skin, so that it leaves room there for what flies above it.
template <class P, class C> void picture(Builder &b, int n, int m, float metres, P where, C color)
{
	const float metre = b.metre;
	const V3 one = where(0, 0), other = where(n, m);
	b.metre = metres / std::max(std::fabs(other.x - one.x), std::fabs(other.y - one.y));
	b.use({ 0.93f, 0.93f, 0.93f, 0.95f });
	++b.shape;
	auto &list = b.parts[static_cast<size_t>(b.part)].vertices;
	const size_t first = list.size();
	const std::vector<V3> up(4u, kUp);
	const float wide = one.y - other.y;
	for (int i = 0; i < n; ++i)
	{
		const float tall = where(i + 1, 0).x - where(i, 0).x;
		const int mine = b.chart++;
		for (int j = 0; j < m; ++j)
		{
			const Ring pane = { where(i, j), where(i, j + 1), where(i + 1, j + 1), where(i + 1, j) };
			const float x0 = one.y - (pane[0].y + pane[3].y) * 0.5f, x1 = one.y - (pane[1].y + pane[2].y) * 0.5f;
			const std::vector<P2> on = { { x0, 0.0f }, { x1, 0.0f }, { x1, tall }, { x0, tall } };
			const Builder::Band band = { mine, wide, tall, &on, true };
			b.face(pane, &up, &band);
		}
	}
	for (size_t i = first; i < list.size(); ++i)
	{
		const V3 c = color(list[i].position[0], list[i].position[1]);
		const float rgb[3] = { c.x, c.y, c.z };
		for (int k = 0; k < 3; ++k)
			list[i].color[k] = static_cast<uint8_t>(std::clamp(rgb[k], 0.0f, 1.0f) * 255.0f);
	}
	b.metre = metre;
}
struct Field { float x0, x1, y0, y1, z; };
// The edge of the world runs across the field from its lower to its upper end, through three points: how far to the
// right, of the whole; the Earth lies on the right of it.
struct Limb
{
	float s, t, r;
	Limb(float low, float half, float high)
	{
		// (the circle through (0, low), (0.5, half), (1, high))
		const float bx = 0.5f, by = half - low, cx = 1.0f, cy = high - low, d = 2.0f * (bx * cy - by * cx), p = bx * bx + by * by, q = cx * cx + cy * cy;
		s = (cy * p - by * q) / d;
		t = (bx * q - cx * p) / d + low;
		r = std::sqrt(s * s + (t - low) * (t - low));
	}
	float edge(float at) const { return t - std::sqrt(std::max(r * r - (at - s) * (at - s), 0.0f)); }
	float deep(float at, float right) const { return r - std::sqrt((at - s) * (at - s) + (right - t) * (right - t)); }
};
template <class C> void world(Builder &b, const char *joint, const Field &f, const Limb &limb, C ground)
{
	b.on("WORLD", joint);
	const int n = 64, dark = 4, rim = 14, m = 62;
	const float h = f.x1 - f.x0, w = f.y1 - f.y0;
	picture(b, n, m, 34.0f, [&](int i, int j) {
		const float at = static_cast<float>(i) / static_cast<float>(n), e = limb.edge(at), k0 = std::max(e - 0.045f, 0.01f), k1 = std::min(e + 0.06f, 0.99f);
		const float right = j <= dark ? k0 * static_cast<float>(j) / static_cast<float>(dark) : j <= dark + rim ? k0 + (k1 - k0) * static_cast<float>(j - dark) / static_cast<float>(rim) : k1 + (1.0f - k1) * static_cast<float>(j - dark - rim) / static_cast<float>(m - dark - rim);
		return V3{ f.x0 + h * at, f.y1 - w * right, f.z };
	}, [&](float x, float y) {
		const float at = (x - f.x0) / h, right = (f.y1 - y) / w, d = limb.deep(at, right);
		return d < 0.0f ? V3{ 0.012f, 0.013f, 0.018f } + ground(at, right, 0.0f) * std::exp(d * 90.0f) * 0.7f : ground(at, right, d);
	});
	// The stars.
	b.on("STARS", joint);
	for (int k = 0; k < 4; ++k)
	{
		const float size = 0.35f + 0.17f * static_cast<float>(k), tone = 0.42f + 0.16f * static_cast<float>(k);
		b.stamps.clear();
		for (int i = 0; i < 130 - 28 * k; ++i)
		{
			const float at = chance(i, 11 + k), right = chance(i, 71 + k);
			if (limb.deep(at, right) < -0.035f)
				b.stamps.push_back({ b.part, { f.x0 + h * at, f.y1 - w * right, f.z + 0.5f } });
		}
		b.tint = { tone, tone, tone * 1.04f, 0.9f, 0.0f, Glow };
		++b.shape;
		b.face({ { -size, 0.0f, 0.0f }, { 0.0f, -size, 0.0f }, { size, 0.0f, 0.0f }, { 0.0f, size, 0.0f } });
	}
}
// By day over a desert coast; by night with the dawn along its edge.
V3 dayside(float at, float right, float d)
{
	const float x = at * 9.0f, y = right * 9.0f, fine = billows(x * 1.6f, y * 1.6f, 3), broad = billows(x * 0.6f + 3.0f, y * 0.6f, 4), shore = right - 0.44f - 0.10f * std::sin(at * 7.0f + 0.6f) - (billows(x * 1.2f, y * 1.2f + 4.0f) - 0.48f) * 0.5f;
	V3 c = mixed({ 0.045f, 0.115f, 0.235f }, { 0.08f, 0.22f, 0.33f }, rise(-0.12f, 0.0f, shore));
	const V3 sand = mixed({ 0.34f, 0.17f, 0.095f }, { 0.52f, 0.36f, 0.215f }, rise(0.3f, 0.66f, broad * 0.7f + fine * 0.3f));
	c = mixed(c, mixed(sand, { 0.23f, 0.135f, 0.09f }, rise(0.44f, 0.66f, fine) * 0.55f), rise(0.0f, 0.012f, shore));
	const float cover = billows(x * 1.5f + 20.0f, y * 2.2f, 6) + 0.16f * std::exp(-std::fabs(shore + 0.06f) * 9.0f) + 0.10f * rise(0.75f, 1.0f, at) - 0.10f * rise(0.05f, 0.3f, shore);
	c = mixed(c, { 0.80f, 0.82f, 0.86f }, rise(0.56f, 0.72f, cover) * 0.92f);
	return mixed(c, { 0.60f, 0.72f, 0.95f }, 0.95f * std::exp(-d * 38.0f));
}
V3 nightside(float at, float right, float d)
{
	const float x = at * 8.0f, y = right * 8.0f, sun = std::exp(-(at - 0.64f) * (at - 0.64f) * 9.0f); // where it is about to rise
	const float ridge = billows(x * 2.6f + y * 1.4f, y * 1.1f - x * 0.5f, 6), relief = ridge - billows(x * 2.6f + y * 1.4f + 0.16f, y * 1.1f - x * 0.5f - 0.12f, 6);
	const float light = (0.30f + 0.85f * sun) * std::exp(-d * 4.4f) * rise(-0.2f, 0.25f, at);
	const float cover = rise(0.36f, 0.62f, ridge);
	V3 c = mixed({ 0.015f, 0.10f, 0.32f }, { 0.28f, 0.58f, 0.66f }, cover) * (light * 1.25f) * std::clamp(1.0f + relief * 5.0f, 0.25f, 2.0f);
	c = mixed(c, V3{ 0.78f, 0.93f, 1.0f } * std::min(0.35f + sun, 1.0f), std::exp(-std::max(d - 0.01f, 0.0f) * (30.0f - 14.0f * sun)) * (0.22f + 0.72f * sun) * (0.5f + 0.5f * cover));
	return mixed(c, V3{ 0.10f, 0.50f, 0.95f } * (0.45f + 0.6f * sun), std::exp(-d * 120.0f) * 0.9f);
}
// The sky over a sea of clouds: along x from the clouds near by up to the top of the sky.
void skyOverClouds(Builder &b, const char *joint, const Field &f)
{
	const float h = f.x1 - f.x0, w = f.y1 - f.y0;
	const int m = h > w * 0.4f ? 64 : 104, n = h > w * 0.4f ? 49 : 30;
	b.on("SKY", joint);
	picture(b, n, m, 34.0f, [&](int i, int j) { return V3{ f.x0 + h * static_cast<float>(i) / static_cast<float>(n), f.y1 - w * static_cast<float>(j) / static_cast<float>(m), f.z }; }, [&](float x, float y) {
		const float down = (f.x1 - x) / h, horizon = 0.29f;
		if (down < horizon)
		{
			const V3 blue = mixed({ 0.015f, 0.21f, 0.42f }, { 0.07f, 0.55f, 0.90f }, rise(0.0f, horizon, down));
			return mixed(blue, { 0.86f, 0.92f, 0.97f }, rise(horizon - 0.03f, horizon, down) * 0.9f);
		}
		const float near = (down - horizon) / (1.0f - horizon), far = 0.10f + near, u = y / h * 3.4f / far, v = 3.6f * std::log(far), puff = billows(u + 7.0f, v, 4);
		const float lit = std::clamp(0.55f + (puff - billows(u + 7.0f, v + 0.3f, 4)) * 2.6f, 0.0f, 1.0f), body = rise(0.30f, 0.66f, puff);
		V3 c = mixed(mixed({ 0.17f, 0.24f, 0.31f }, { 0.055f, 0.095f, 0.125f }, near), mixed({ 0.93f, 0.95f, 0.98f }, { 0.36f, 0.43f, 0.49f }, near), std::clamp(body * 0.6f + lit * 0.4f, 0.0f, 1.0f));
		return mixed(c, { 0.88f, 0.93f, 0.98f }, std::exp(-near * 16.0f) * 0.85f);
	});
}
// What lies far under the bomber, seen between the clouds, which are the game's.
void farGround(Builder &b, const char *joint, const Field &f, bool snow)
{
	const float h = f.x1 - f.x0, w = f.y1 - f.y0;
	const int n = 92, m = 38;
	b.on("GROUND", joint);
	picture(b, n, m, 30.0f, [&](int i, int j) { return V3{ f.x0 + h * static_cast<float>(i) / static_cast<float>(n), f.y1 - w * static_cast<float>(j) / static_cast<float>(m), f.z }; }, [&](float x, float y) {
		const float a = x / 95.0f + 4.0f, c = y / 95.0f + 9.0f, hills = billows(a, c, 6), slope = std::clamp((hills - billows(a + 0.12f, c + 0.12f, 6)) * 4.0f, -0.35f, 0.35f), woods = rise(0.50f, 0.60f, billows(a * 1.7f + 30.0f, c * 1.7f, 5));
		if (snow)
			return mixed({ 0.90f, 1.0f, 0.985f }, { 0.70f, 0.82f, 0.82f }, std::clamp(woods * 0.5f - slope, 0.0f, 1.0f));
		return mixed({ 0.86f, 0.90f, 0.84f }, { 0.42f, 0.48f, 0.40f }, std::clamp(woods * 0.72f - slope * 0.8f, 0.0f, 1.0f));
	});
}

// ---- Satellites -------------------------------------------------------------------------------------------

// axis: from its dish to its far end; left: along its body's side; hub: the joint of its three wings; tip: of its aerial.
struct Orbit { V3 at, axis, left, hub, tip; };
void satellite(Builder &b, const Orbit &o)
{
	const Tint foil = { 0.62f, 0.60f, 0.55f, 0.35f, 0.4f, Sheet }, gold = { 0.62f, 0.44f, 0.16f, 0.3f, 0.6f, Sheet }, pale = { 0.86f, 0.845f, 0.80f, 0.45f, 0.0f, Smooth }, cell = { 0.225f, 0.185f, 0.37f, 0.25f, 0.2f }, grid = { 0.50f, 0.47f, 0.60f, 0.4f, 0.4f };
	b.plates = 0.8f;
	b.metre = 0.27f;
	b.on("BODY", "CYLINDER01");
	stand(b, o.at, o.axis, o.left);
	b.use(foil);
	b.turned({ -1.6f, 0.0f, 0.0f }, { 5.4f, 0.0f, 0.0f }, { { 0.0f, 2.6f }, { 0.1f, 3.3f }, { 0.8f, 3.3f }, { 0.86f, 2.5f }, { 1.0f, 2.2f } }, 8);
	b.tint = gold;
	for (int i = 0; i < 8; i += 2)
	{
		const float a = 0.78539816f * (static_cast<float>(i) + 0.5f), c = std::cos(a), s = std::sin(a);
		b.plaque({ 1.6f, c * 3.05f, s * 3.05f }, { 0.0f, -s, c }, kFore, 1.7f, 3.4f, 0.25f, 0.06f);
	}
	b.tint = kDark;
	b.turned({ 5.2f, 0.0f, 0.0f }, { 10.2f, 0.0f, 0.0f }, { { 0.0f, 1.7f }, { 0.3f, 1.7f }, { 0.32f, 2.0f }, { 0.75f, 2.0f }, { 0.77f, 1.4f }, { 1.0f, 1.4f } }, 14);
	b.tint = foil;
	b.turned({ 10.0f, 0.0f, 0.0f }, { 14.4f, 0.0f, 0.0f }, { { 0.0f, 1.0f }, { 0.25f, 1.0f }, { 0.26f, 0.55f }, { 1.0f, 0.5f } }, 10);
	b.tint = kGunmetal; // small jets and boxes round its neck
	for (int i = 0; i < 4; ++i)
	{
		const float a = 1.5707963f * static_cast<float>(i) + 0.4f, c = std::cos(a), s = std::sin(a);
		b.turned({ 8.9f, c * 1.8f, s * 1.8f }, { 9.2f, c * 3.4f, s * 3.4f }, { { 0.0f, 0.35f }, { 0.5f, 0.3f }, { 1.0f, 0.55f } }, 8);
	}
	// The dish and the feed on its three legs.
	b.tint = pale;
	b.turned({ -1.4f, 0.0f, 0.0f }, { -5.6f, 0.0f, 0.0f }, { { 0.0f, 2.0f }, { 0.25f, 4.9f }, { 0.6f, 7.4f }, { 0.95f, 8.9f }, { 1.0f, 8.95f }, { 1.0f, 8.6f } }, 28, false);
	b.tint = { 0.70f, 0.69f, 0.66f, 0.5f, 0.0f, Smooth };
	b.turned({ -1.4f, 0.0f, 0.0f }, { -5.6f, 0.0f, 0.0f }, { { 1.0f, 8.6f }, { 0.68f, 7.0f }, { 0.4f, 4.7f }, { 0.2f, 2.0f }, { 0.16f, 0.0f } }, 28, false);
	b.tint = kDark;
	b.turned({ -2.0f, 0.0f, 0.0f }, { -5.6f, 0.0f, 0.0f }, { { 0.24f, 4.42f }, { 0.36f, 5.55f }, { 0.40f, 5.72f }, { 0.28f, 4.55f } }, 28, false);
	b.tint = kSteel;
	for (int i = 0; i < 3; ++i)
	{
		const float a = 2.0943951f * static_cast<float>(i) + 0.3f;
		b.rod({ -4.6f, 6.6f * std::cos(a), 6.6f * std::sin(a) }, { -10.4f, 0.5f * std::cos(a), 0.5f * std::sin(a) }, 0.17f, 5);
	}
	b.turned({ -9.4f, 0.0f, 0.0f }, { -12.4f, 0.0f, 0.0f }, { { 0.0f, 0.5f }, { 0.2f, 1.05f }, { 0.5f, 1.05f }, { 0.55f, 0.5f }, { 1.0f, 0.35f } }, 12);
	// Three wings of cells.
	b.on("WINGS", "OBJECT01");
	stand(b, o.at, o.axis, o.left);
	const float hub = dot(o.hub - o.at, b.ax);
	b.tint = kGunmetal;
	b.turned({ hub - 0.9f, 0.0f, 0.0f }, { hub + 0.9f, 0.0f, 0.0f }, { { 0.0f, 2.3f }, { 0.2f, 2.6f }, { 0.8f, 2.6f }, { 1.0f, 2.3f } }, 12);
	for (int i = 0; i < 3; ++i)
	{
		const float a = (30.0f + 120.0f * static_cast<float>(i)) * 0.0174533f;
		const V3 way = { 0.0f, std::cos(a), std::sin(a) }, over = { 0.0f, -std::sin(a), std::cos(a) }, mid = { hub, 0.0f, 0.0f };
		b.tint = foil;
		b.rod(mid + way * 2.0f, mid + way * 9.0f, 0.42f, 8);
		b.rod(mid + way * 5.0f, mid + way * 9.4f + over * 3.4f, 0.2f, 5);
		b.rod(mid + way * 5.0f, mid + way * 9.4f - over * 3.4f, 0.2f, 5);
		for (float f : { 1.0f, -1.0f }) // both faces: four panels with their cells
			for (int k = 0; k < 4; ++k)
			{
				const V3 c = mid + way * (13.75f + 9.3f * static_cast<float>(k)) + kFore * (f * 0.02f);
				b.tint = grid;
				b.plaque(c, over * f, way, 8.4f, 9.0f, 0.22f, 0.05f);
				b.tint = cell;
				for (int q = 0; q < 6; ++q)
					b.plaque(c + kFore * (f * 0.22f) + over * (q % 2 ? 2.0f : -2.0f) + way * (3.0f * static_cast<float>(q / 2) - 3.0f), over * f, way, 3.4f, 2.5f, 0.12f);
			}
		b.tint = pale;
		b.box(hub - 0.3f, hub + 0.3f, way.y * 46.6f - 0.4f, way.y * 46.6f + 0.4f, way.z * 46.6f - 0.4f, way.z * 46.6f + 0.4f);
	}
	// The aerial at its far end: a cross of rods with a dipole on each.
	b.on("AERIAL", "OBJECT02");
	stand(b, o.at, o.axis, o.left);
	const float end = dot(o.tip - o.at, b.ax);
	b.tint = kGunmetal;
	b.turned({ end - 0.6f, 0.0f, 0.0f }, { end + 1.2f, 0.0f, 0.0f }, { { 0.0f, 0.9f }, { 0.6f, 0.9f }, { 1.0f, 0.4f } }, 10);
	b.tint = kSteel;
	for (V3 way : { kLeft, kUp })
	{
		const V3 mid = { end + 0.2f, 0.0f, 0.0f }, over = cross(way, kFore);
		b.rod(mid - way * 5.3f, mid + way * 5.3f, 0.26f, 6);
		for (float s : { -5.0f, -3.0f, 3.0f, 5.0f })
			b.rod(mid + way * s - over * 1.3f, mid + way * s + over * 1.3f, 0.18f, 5);
	}
}
void satelliteOverDesert(Builder &b)
{
	world(b, "PLANE01", { -314.9f, 318.4f, -352.6f, 280.6f, 4.6f }, { 0.29f, 0.24f, 0.29f }, dayside);
	satellite(b, { { -143.87f, 2.21f, 393.72f }, { 0.10f, 0.19f, 0.98f }, { 0.50f, 0.84f, -0.22f }, { -143.22f, 3.73f, 401.24f }, { -142.42f, 5.10f, 408.06f } });
}
void satelliteAtDawnOne(Builder &b)
{
	world(b, "PLANE01", { -280.1f, 280.1f, -280.1f, 280.1f, 17.1f }, { 0.215f, 0.42f, 0.865f }, nightside);
	satellite(b, { { 153.74f, 45.84f, 112.51f }, { 0.97f, 0.18f, 0.16f }, { -0.14f, 0.97f, -0.21f }, { 161.16f, 47.20f, 113.88f }, { 167.93f, 48.50f, 114.92f } });
}
void satelliteAtDawnTwo(Builder &b)
{
	world(b, "PLANE01", { -277.2f, 356.0f, -352.6f, 280.6f, 4.6f }, { 0.215f, 0.42f, 0.865f }, nightside);
	satellite(b, { { -35.87f, 1.78f, 635.96f }, { 0.71f, -0.16f, 0.69f }, { 0.44f, 0.86f, -0.26f }, { -30.50f, 0.63f, 641.36f }, { -25.47f, -0.41f, 646.11f } });
}

// ---- The big rocket ---------------------------------------------------------------------------------------

struct RocketPaint { Tint white, dark, red; };
const RocketPaint kNewRocket = { { 0.84f, 0.83f, 0.79f, 0.45f, 0.0f, Smooth }, { 0.27f, 0.275f, 0.28f, 0.5f, 0.0f, Smooth }, { 0.60f, 0.045f, 0.04f, 0.42f, 0.0f, Smooth } };
// On its pad, white with frost where the cold fuel is.
const RocketPaint kColdRocket = { { 0.80f, 0.81f, 0.81f, 0.6f, 0.0f, Smooth, 0.69f, 0.70f, 0.71f, 0.9f }, { 0.215f, 0.22f, 0.225f, 0.6f, 0.0f, Smooth, 0.30f, 0.31f, 0.32f, 1.3f }, { 0.55f, 0.05f, 0.04f, 0.5f, 0.0f, Smooth } };

// Along x from its nozzles at 0 to the needle's tip at 141.7, already standing where it belongs.
void rocketHull(Builder &b, const RocketPaint &paint)
{
	const float r = 4.5f;
	auto band = [&](Tint t, float from, float to, float r0, float r1, int sides = 20) {
		b.tint = t;
		b.turned({ from, 0.0f, 0.0f }, { to, 0.0f, 0.0f }, { { 0.0f, r0 }, { 1.0f, r1 } }, sides, false);
	};
	b.plates = 1.6f;
	b.stamps = { { b.part } };
	band(kSteel, 133.0f, 141.7f, 0.42f, 0.10f, 8);
	band(paint.dark, 124.8f, 133.1f, 0.72f, 0.62f, 12);
	band(kGunmetal, 124.2f, 125.4f, 0.95f, 0.95f, 14);
	band(paint.white, 117.2f, 124.4f, r, 0.7f);
	band(paint.red, 110.3f, 117.2f, r, r);
	band(paint.white, 100.3f, 110.3f, r, r);
	band(paint.dark, 90.8f, 100.3f, r, r);
	band(paint.white, 85.3f, 90.8f, r, r);
	band(paint.red, 74.1f, 85.3f, r, r);
	band(paint.dark, 66.6f, 74.1f, r, r);
	band(paint.white, 53.0f, 66.6f, r, r);
	band(paint.dark, 1.2f, 53.0f, 3.0f, r);
	b.tint = kGunmetal; // where its stages meet
	for (float x : { 117.2f, 110.3f, 100.3f, 90.8f, 79.0f, 66.6f, 53.2f })
		b.turned({ x - 0.22f, 0.0f, 0.0f }, { x + 0.22f, 0.0f, 0.0f }, { { 0.0f, r - 0.02f }, { 0.2f, r + 0.14f }, { 0.8f, r + 0.14f }, { 1.0f, r - 0.02f } }, 20, false);
	auto dir = [](float a) { return V3{ 0.0f, std::cos(a), std::sin(a) }; };
	for (int i = 0; i < 4; ++i)
	{
		const float a = 0.78539816f + 1.5707963f * static_cast<float>(i);
		const V3 out = dir(a), side = dir(a + 1.5707963f);
		for (float x : { 106.4f, 88.2f, 62.8f }) // hatches
		{
			b.tint = kGunmetal;
			b.plaque(V3{ x, 0.0f, 0.0f } + out * (r - 0.06f), side, kFore, 1.3f, 2.5f, 0.25f, 0.06f);
			b.tint = kBore;
			b.plaque(V3{ x, 0.0f, 0.0f } + out * (r + 0.19f), side, kFore, 0.7f, 1.6f, 0.05f);
		}
	}
	for (int i = 0; i < 6; ++i) // the flared collar under the capsule
	{
		const float a = 1.0471976f * static_cast<float>(i) + 0.3f;
		const V3 out = dir(a), side = dir(a + 1.5707963f), up = unit(V3{ 1.0f, 0.0f, 0.0f } - out * 0.24f);
		b.tint = paint.red;
		b.plaque(V3{ 97.6f, 0.0f, 0.0f } + out * (r + 0.25f), side, up, { { -1.75f, -2.1f }, { 1.75f, -2.1f }, { 1.45f, 1.9f }, { -1.45f, 1.9f } }, 0.3f, 0.08f);
		b.tint = paint.white;
		b.plaque(V3{ 100.6f, 0.0f, 0.0f } + out * (r - 0.05f), side, kFore, 1.7f, 1.1f, 0.25f, 0.05f);
	}
	// Six boosters: one drawing, thrown over to where the others are.
	const float first = 1.5707963f;
	const V3 d0 = b.turnedTo(dir(first));
	b.stamps = { { b.part } };
	for (int i = 1; i < 6; ++i)
	{
		const V3 way = unit(b.turnedTo(dir(first + 1.0471976f * static_cast<float>(i))) - d0);
		b.stamps.push_back({ b.part, way * (2.0f * dot(b.origin, way)), true, way });
	}
	const V3 out = dir(first), side = dir(first - 1.5707963f), foot = out * 6.4f, tip = V3{ 55.0f, 0.0f, 0.0f } + out * 4.4f;
	const Line shape = { { 0.0f, 3.72f }, { 0.14f, 3.6f }, { 0.33f, 3.25f }, { 0.55f, 2.4f }, { 0.76f, 1.4f }, { 1.0f, 0.12f } };
	auto wide = [&](float t) {
		for (size_t i = 1; i < shape.size(); ++i)
			if (t <= shape[i].x)
				return shape[i - 1u].y + (shape[i].y - shape[i - 1u].y) * (t - shape[i - 1u].x) / (shape[i].x - shape[i - 1u].x);
		return shape.back().y;
	};
	auto piece = [&](Tint t, float from, float to) {
		Line l = { { from, wide(from) } };
		for (P2 p : shape)
			if (p.x > from + 0.01f && p.x < to - 0.01f)
				l.push_back(p);
		l.push_back({ to, wide(to) });
		b.tint = t;
		b.turned(foot, tip, l, 14, false);
	};
	piece(paint.red, 0.0f, 0.14f);
	piece(paint.dark, 0.14f, 0.33f);
	piece(paint.white, 0.33f, 1.0f);
	b.tint = kGunmetal;
	for (float t : { 0.14f, 0.33f, 0.62f })
		b.turned(foot, tip, { { t - 0.004f, wide(t) }, { t - 0.002f, wide(t) + 0.13f }, { t + 0.004f, wide(t) + 0.13f }, { t + 0.006f, wide(t) - 0.02f } }, 14, false);
	b.tint = kBore; // what is behind its four nozzles
	b.turned(foot, foot + kFore * 1.4f, { { 0.0f, 3.72f }, { 1.0f, 3.3f }, { 1.0f, 0.0f } }, 16, false);
	for (float y : { -1.45f, 1.45f })
		for (float z : { -1.45f, 1.45f })
		{
			const V3 c = foot + side * y + out * z;
			b.tint = paint.red;
			b.turned(c + kFore * 1.4f, c, { { 0.0f, 0.7f }, { 1.0f, 1.25f }, { 0.4f, 0.7f } }, 8, false);
			b.tint = kBore;
			b.turned(c + kFore * 1.4f, c, { { 0.4f, 0.72f }, { 0.4f, 0.0f } }, 6, false);
		}
	b.stamps = { { b.part } };
	for (int i = 0; i < 4; ++i) // the middle engine's
	{
		const V3 c = dir(1.5707963f * static_cast<float>(i)) * 1.4f;
		b.tint = paint.red;
		b.turned(c + kFore * 1.4f, c, { { 0.0f, 0.7f }, { 1.0f, 1.2f }, { 1.0f, 0.95f }, { 0.4f, 0.7f } }, 10, false);
	}
	b.tint = kBore;
	b.turned({ 1.3f, 0.0f, 0.0f }, { 1.2f, 0.0f, 0.0f }, { { 0.0f, 3.0f }, { 1.0f, 0.0f } }, 12, false);
}
void rocketAt(Builder &b, V3 at, V3 along, V3 left, const RocketPaint &paint)
{
	b.on("ROCKET", "ROCKET");
	stand(b, at, along, cross(along, left));
	rocketHull(b, paint);
}
void rocketRising(Builder &b)
{
	skyOverClouds(b, "PLANE01", { -277.2f, -3.9f, -1591.4f, 213.4f, 20.8f });
	rocketAt(b, { -134.98f, 88.41f, 68.05f }, { 0.0f, -1.0f, 0.0f }, { 0.985f, 0.0f, 0.174f }, kColdRocket);
}
void rocketHigh(Builder &b)
{
	skyOverClouds(b, "PLANE01", { -427.2f, 821.9f, -1027.9f, 1183.8f, 8.2f });
	rocketAt(b, { 416.55f, 97.65f, 247.31f }, { -0.17f, -0.17f, 0.97f }, { 0.9795f, -0.0289f, 0.1666f }, kColdRocket);
}
void rocketFar(Builder &b) { rocketAt(b, { 0.0f, 6316.2f, 1892.4f }, { 0.0f, -0.966f, -0.259f }, { 0.0f, -0.259f, 0.966f }, kColdRocket); }

// ---- The bombers over their ground ---------------------------------------------------------------------------

void bomberAbove(Builder &b)
{
	farGround(b, "PLANE04", { -158.6f, 967.3f, -221.6f, 219.7f, 0.2f }, false);
	b.on("HULL", "CHASSIS");
	stand(b, { 0.0f, 0.0f, 152.25f }, 0.0f, 0.0f, 0.0f);
	bomberHull(b, false);
}
// Seen from below: it lies on its back in the scene, its bay open under two doors, six bombs in it.
void bomberBelow(Builder &b)
{
	farGround(b, "PLANE03", { -158.6f, 967.3f, -220.4f, 220.9f, 3.8f }, true);
	const V3 at = { 0.35f, -0.55f, 122.69f };
	b.on("HULL", "CHASSIS1");
	stand(b, at, 0.0f, 0.0f, 180.0f);
	bomberHull(b, true);
	const V3 bombs[6] = { { -9.4f, -3.5f, 124.85f }, { -9.4f, -0.39f, 124.85f }, { -9.4f, 2.99f, 124.85f }, { 2.3f, -3.5f, 125.3f }, { 2.3f, -0.39f, 125.3f }, { 2.3f, 2.99f, 125.3f } };
	const V3 order[6] = { bombs[0], bombs[1], bombs[2], bombs[5], bombs[4], bombs[3] };
	sixBombs(b, order);
	for (float s : { 1.0f, -1.0f })
	{
		b.on(s > 0.0f ? "DOORL" : "DOORR", s > 0.0f ? "MESH01" : "OBJECT01");
		b.use(kSlate);
		const float y0 = s > 0.0f ? -0.05f : -8.6f, y1 = s > 0.0f ? 8.4f : -0.05f;
		b.box(-11.6f, 19.4f, y0, y1, 126.9f, 127.4f, 0.12f);
		b.use({ 0.105f, 0.12f, 0.14f, 0.5f, 0.05f, Smooth });
		for (int i = 0; i < 4; ++i)
			b.box(-9.6f + 7.4f * static_cast<float>(i), -4.4f + 7.4f * static_cast<float>(i), y0 + 1.4f, y1 - 1.4f, 127.35f, 127.52f, 0.05f);
	}
}

// ---- Lorries ----------------------------------------------------------------------------------------------

struct Wheel { const char *joint; float x, y, z; };
// One wheel drawn, seen on all these joints, its outer face away from the middle.
void wheels(Builder &b, const std::vector<Wheel> &at, float r, float width, int lugs, Tint hub)
{
	std::vector<Stamp> all;
	for (const Wheel &w : at)
	{
		b.on(w.joint, w.joint);
		all.push_back({ b.part, { w.x, w.y, w.z }, w.y < 0.0f });
	}
	b.stamps = all;
	b.tyre({ 0.0f, 0.0f, 0.0f }, r, width, lugs, hub);
}
// A bow of sheet metal over a wheel: round (x, z), from r0 to r1, from one angle to another.
void wing(Builder &b, float x, float z, float r0, float r1, float from, float to, float y0, float y1, int steps = 8)
{
	Rings all;
	for (int i = 0; i <= steps; ++i)
	{
		const float a = (from + (to - from) * static_cast<float>(i) / static_cast<float>(steps)) * 0.0174533f, c = std::cos(a), s = std::sin(a);
		all.push_back({ { x + c * r0, y0, z + s * r0 }, { x + c * r1, y0, z + s * r1 }, { x + c * r1, y1, z + s * r1 }, { x + c * r0, y1, z + s * r0 } });
	}
	b.block(all);
}
// A drum of ribbed sheet metal lying along x.
void ribbedTank(Builder &b, float x0, float x1, float y, float z, float r, Tint skin)
{
	b.tint = skin;
	Line l = { { 0.0f, r * 0.94f } };
	for (int i = 0; i < 5; ++i)
	{
		const float t = 0.08f + 0.2f * static_cast<float>(i);
		for (P2 p : { P2{ t - 0.03f, r * 0.94f }, P2{ t, r }, P2{ t + 0.03f, r * 0.94f } })
			l.push_back(p);
	}
	l.push_back({ 1.0f, r * 0.94f });
	b.turned({ x0, y, z }, { x1, y, z }, l, 14);
}
// A cab standing over its engine, rounded, with a stripe down its middle and wings of the same colour.
struct Cab { float back, front, half, low, top, wheel, axle, r; };
void cabOver(Builder &b, const Cab &c, Tint paint, Tint trim)
{
	const float l = c.front - c.back, h = c.top - c.low;
	auto at = [&](float t, float wide, float low, float top) { return Builder::oval(c.back + l * t, 0.0f, c.low + h * (low + top) * 0.5f, c.half * wide, h * (top - low) * 0.5f, h * (top - low) * 0.5f, 5.0f, 28); };
	const Rings shell = { at(0.0f, 0.97f, 0.0f, 0.95f), at(0.05f, 1.0f, 0.0f, 1.0f), at(0.42f, 1.0f, 0.0f, 0.98f), at(0.60f, 0.99f, 0.0f, 0.88f), at(0.90f, 0.97f, 0.0f, 0.47f), at(0.97f, 0.94f, 0.02f, 0.40f), at(1.0f, 0.88f, 0.05f, 0.34f) };
	b.use(paint);
	b.skin(shell);
	b.use(kCanopy);
	b.over(shell, 3.1f, 3.92f, 0.125f, 0.244f, 0.12f);
	b.over(shell, 3.1f, 3.92f, 0.256f, 0.375f, 0.12f);
	b.over(shell, 2.25f, 2.75f, 0.14f, 0.21f, 0.1f); // lights in the roof
	b.over(shell, 2.25f, 2.75f, 0.29f, 0.36f, 0.1f);
	b.use(trim);
	b.over(shell, 1.2f, 3.02f, 0.243f, 0.257f, 0.14f);
	b.use(kGunmetal); // wipers
	for (float y : { -0.12f, 0.45f })
		b.rod({ c.back + l * 0.925f, c.half * y, c.low + h * 0.475f }, { c.back + l * 0.81f, c.half * (y + 0.3f), c.low + h * 0.63f }, 0.08f, 4);
	b.use(kCanopy, true); // the door's window and a small one behind
	const float y = c.half * 0.985f - 0.1f;
	auto pane = [&](const Line &shape, float out) { b.plaque({ c.back, y, c.low }, kOnLeft, kUp, shape, out); };
	auto p = [&](float t, float z) { return P2{ -l * t, h * z }; };
	pane({ p(0.80f, 0.50f), p(0.40f, 0.50f), p(0.40f, 0.86f), p(0.56f, 0.86f) }, 0.3f);
	pane({ p(0.30f, 0.52f), p(0.14f, 0.52f), p(0.14f, 0.84f), p(0.30f, 0.84f) }, 0.3f);
	b.tint = kGunmetal;
	pane({ p(0.44f, 0.36f), p(0.36f, 0.36f), p(0.36f, 0.39f), p(0.44f, 0.39f) }, 0.4f);
	pane({ p(0.352f, 0.06f), p(0.343f, 0.06f), p(0.343f, 0.9f), p(0.352f, 0.9f) }, 0.22f);
	b.rod({ c.back + l * 0.72f, c.half * 0.95f, c.low + h * 0.82f }, { c.back + l * 0.84f, c.half * 1.16f, c.low + h * 0.76f }, 0.12f, 5);
	b.box(c.back + l * 0.82f, c.back + l * 0.855f, c.half * 1.07f, c.half * 1.24f, c.low + h * 0.52f, c.low + h * 0.80f, 0.06f);
	b.tint = trim;
	wing(b, c.wheel, c.axle, c.r * 1.12f, c.r * 1.3f, 4.0f, 186.0f, c.half * 0.55f, c.half * 1.06f, 10);
	b.tint = kSteel;
	b.turned({ c.front - 0.5f, c.half * 0.62f, c.low + h * 0.17f }, { c.front + 0.3f, c.half * 0.62f, c.low + h * 0.17f }, { { 0.0f, 1.0f }, { 1.0f, 0.95f }, { 1.0f, 0.75f }, { 0.8f, 0.7f } }, 12, false);
	b.tint = kLamp;
	b.turned({ c.front - 0.5f, c.half * 0.62f, c.low + h * 0.17f }, { c.front + 0.25f, c.half * 0.62f, c.low + h * 0.17f }, { { 0.0f, 0.74f }, { 0.8f, 0.72f }, { 1.0f, 0.4f } }, 10);
	b.use(kSteel);
	b.louvre({ c.front - 0.1f, 0.0f, c.low + h * 0.18f }, kOnFront, kUp, c.half * 0.85f, h * 0.2f, 5, 0.25f);
	b.use(kGunmetal); // air for the engine, up behind the cab
	b.box(c.back - 1.0f, c.back + 0.2f, -c.half * 0.8f, c.half * 0.8f, c.low, c.low + h * 0.62f, 0.15f);
}
void bodyRails(Builder &b, float x0, float x1, float z0, float z1, float y = 2.0f)
{
	b.use(kDark, true);
	b.box(x0, x1, y - 0.4f, y + 0.4f, z0, z1, 0.08f);
	b.use(kDark);
	for (int i = 0; i < 5; ++i)
	{
		const float x = x0 + 1.0f + (x1 - x0 - 2.0f) * 0.25f * static_cast<float>(i);
		b.box(x - 0.3f, x + 0.3f, -y, y, z0 + 0.15f, z1 - 0.15f);
	}
}
void axle(Builder &b, float x, float y, float z)
{
	b.tint = kGunmetal;
	b.rod({ x, -y, z }, { x, y, z }, 0.42f, 8);
	b.turned({ x, -1.1f, z }, { x, 1.1f, z }, { { 0.0f, 0.4f }, { 0.25f, 1.05f }, { 0.75f, 1.05f }, { 1.0f, 0.4f } }, 10);
}

// A tipper, a warhead standing in its body.
void tipperWithBomb(Builder &b)
{
	const Tint green = { 0.165f, 0.33f, 0.175f, 0.38f, 0.05f, Smooth, 0.12f, 0.25f, 0.14f, 1.4f, 0.12f }, body = { 0.29f, 0.45f, 0.26f, 0.5f, 0.05f, Smooth, 0.24f, 0.37f, 0.22f, 1.2f, 0.2f }, red = { 0.42f, 0.075f, 0.055f, 0.42f, 0.0f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.15f };
	const Tint inside = { 0.20f, 0.155f, 0.115f, 0.85f, 0.1f, Scrap, 0.30f, 0.17f, 0.09f };
	b.plates = 1.6f;
	b.on("BODY", "FRONT");
	bodyRails(b, -14.5f, 24.0f, 5.2f, 7.0f);
	b.use(kDark);
	axle(b, 18.5f, 4.0f, 2.8f);
	axle(b, -2.6f, 4.0f, 2.6f);
	axle(b, -9.8f, 4.0f, 2.6f);
	cabOver(b, { 13.0f, 26.6f, 5.9f, 5.0f, 16.6f, 18.5f, 2.8f, 3.3f }, green, red);
	b.use(kDish, true);
	ribbedTank(b, 5.4f, 12.6f, 4.7f, 4.6f, 1.95f, kDish);
	b.tint = kGunmetal;
	for (float x : { 7.2f, 10.8f })
		b.box(x - 0.2f, x + 0.2f, 2.2f, 6.75f, 2.55f, 6.7f, 0.05f);
	b.tint = red; // over the wheels behind
	b.slab({ { -15.0f, 7.4f }, { -14.7f, 7.2f }, { -11.8f, 9.4f }, { 0.4f, 9.4f }, { 2.4f, 7.8f }, { 2.7f, 8.1f }, { 0.6f, 9.8f }, { -11.9f, 9.8f } }, 2.6f, 6.5f);
	b.tint = kBlack;
	b.plaque({ -14.9f, 4.6f, 5.2f }, kOnBack, kUp, 3.4f, 4.2f, 0.12f);
	b.tint = kRed;
	b.plaque({ -14.6f, 2.1f, 6.1f }, kOnBack, kUp, 0.9f, 0.7f, 0.25f);
	// The bar in front.
	b.use(kSteel, true);
	for (int i = 0; i < 4; ++i)
	{
		const float z = 5.0f + 1.05f * static_cast<float>(i), out = 27.0f + 0.15f * static_cast<float>(i);
		b.turned({ out, -0.05f, z }, { out, 4.4f, z }, { { 0.0f, 0.48f }, { 1.0f, 0.48f } }, 8);
		b.turned({ out, 4.4f, z }, { out - 2.1f, 6.7f, z + 0.1f }, { { 0.0f, 0.48f }, { 1.0f, 0.42f } }, 8);
	}
	b.slab({ { 26.0f, 5.0f }, { 27.3f, 4.6f }, { 27.7f, 8.7f }, { 26.6f, 8.7f } }, 2.5f, 3.2f, 0.08f);
	b.box(23.6f, 26.8f, 2.6f, 3.1f, 5.4f, 6.2f);
	// The body: a sloping floor, ribbed sides, a lip over the cab.
	b.use(inside);
	b.slab({ { 9.7f, 9.0f }, { 9.9f, 9.6f }, { -17.8f, 16.1f }, { -18.0f, 15.5f } }, -7.0f, 7.0f);
	b.use(body, true);
	b.slab({ { 9.6f, 8.9f }, { 13.1f, 19.6f }, { -17.9f, 19.6f }, { -17.9f, 15.4f } }, 6.7f, 7.3f, 0.06f);
	b.box(-18.1f, 13.6f, 6.4f, 7.95f, 19.5f, 20.5f, 0.12f);
	for (int i = 0; i < 6; ++i)
	{
		const float x = 9.7f - 5.3f * static_cast<float>(i), z = std::max(9.0f, 9.0f + (9.7f - x) * 0.236f);
		b.box(x - 0.35f, x + 0.35f, 7.2f, 7.8f, z + 0.1f, 19.6f, 0.08f);
	}
	b.plaque({ -4.1f, 7.25f, 12.5f }, { -0.9733f, 0.0f, 0.2296f }, { 0.2296f, 0.0f, 0.9733f }, 28.0f, 0.8f, 0.55f, 0.08f);
	b.use(body);
	b.slab({ { 9.7f, 9.0f }, { 13.3f, 19.8f }, { 12.7f, 19.8f }, { 9.1f, 9.2f } }, -7.0f, 7.0f);
	b.slab({ { 12.6f, 19.6f }, { 16.2f, 20.3f }, { 16.2f, 20.8f }, { 12.6f, 20.5f } }, -7.95f, 7.95f, 0.08f);
	b.box(-18.3f, -17.6f, -7.2f, 7.2f, 15.5f, 20.3f, 0.12f);
	b.use(kGunmetal, true);
	b.rod({ -13.6f, 2.0f, 6.4f }, { -13.6f, 2.0f, 14.6f }, 0.5f, 8); // what it tips on, what lifts it
	b.use(kSteel);
	b.turned({ 7.0f, 0.0f, 6.4f }, { 5.6f, 0.0f, 10.2f }, { { 0.0f, 1.1f }, { 0.6f, 1.1f }, { 0.61f, 0.8f }, { 1.0f, 0.8f } }, 12);
	// The warhead: a cage of white frames, brass and wires behind it, a green cap.
	const V3 foot = { -2.1f, 0.0f, 12.4f }, top = { -2.1f, 0.0f, 23.9f };
	const Tint frame = { 0.72f, 0.73f, 0.68f, 0.45f, 0.05f, Smooth }, brass = { 0.44f, 0.31f, 0.15f, 0.45f, 0.55f };
	b.use(kDark);
	b.turned(foot, top, { { 0.0f, 5.0f }, { 0.75f, 4.15f } }, 8);
	b.tint = green;
	b.turned(foot, top, { { 0.76f, 4.5f }, { 0.80f, 4.55f }, { 0.93f, 4.0f }, { 0.96f, 3.7f }, { 0.96f, 0.0f } }, 8, false);
	b.tint = kSteel;
	b.turned(foot, top, { { 0.95f, 2.7f }, { 1.0f, 2.5f }, { 1.0f, 1.0f }, { 0.97f, 0.9f }, { 0.97f, 0.0f } }, 16, false);
	b.tint = kGunmetal;
	for (int i = 0; i < 6; ++i)
	{
		const float a = 1.0471976f * static_cast<float>(i);
		b.turned(top + V3{ std::cos(a) * 1.75f, std::sin(a) * 1.75f, -0.1f }, top + V3{ std::cos(a) * 1.75f, std::sin(a) * 1.75f, 0.18f }, { { 0.0f, 0.3f }, { 1.0f, 0.28f } }, 6);
	}
	b.tint = frame;
	b.turned(foot, top, { { 0.62f, 4.5f }, { 0.65f, 4.85f }, { 0.75f, 4.75f }, { 0.77f, 4.4f } }, 8, false);
	b.turned(foot, top, { { 0.0f, 5.3f }, { 0.02f, 5.7f }, { 0.16f, 5.6f }, { 0.18f, 5.1f } }, 8, false);
	for (int i = 0; i < 8; ++i)
	{
		const float a = 0.78539816f * static_cast<float>(i), n = a + 0.39269908f;
		const V3 way = { std::cos(a), std::sin(a), 0.0f }, mid = { std::cos(n), std::sin(n), 0.0f }, right = { -std::sin(n), std::cos(n), 0.0f }, up = unit(kUp - mid * 0.105f);
		b.tint = frame;
		b.turned(foot + way * 5.45f + kUp * 1.0f, foot + way * 4.6f + kUp * 8.4f, { { 0.0f, 0.42f }, { 1.0f, 0.38f } }, 5);
		b.tint = brass;
		for (int k = 0; k < 4; ++k) // charges in pairs
			b.plaque(foot + mid * (4.6f - 0.17f * static_cast<float>(k)) + kUp * (2.6f + 1.45f * static_cast<float>(k)), right, up, 2.9f - 0.16f * static_cast<float>(k), 1.05f, 0.3f, 0.15f);
		b.tint = kRed;
		b.plaque(foot + mid * 4.7f + kUp * 3.3f, right, up, 0.18f, 6.0f, 0.42f);
	}
	wheels(b, { { "TIRE01", 18.5f, -4.95f, 2.8f }, { "TIRE02", 18.5f, 4.95f, 2.8f } }, 3.25f, 2.7f, 14, kHub);
	wheels(b, { { "TIRE07", -2.9f, -4.3f, 2.5f }, { "TIRE08", -2.25f, 4.3f, 2.5f }, { "TIRE09", -9.8f, -4.3f, 2.5f }, { "TIRE10", -9.8f, 4.3f, 2.5f } }, 3.0f, 3.5f, 14, kHub);
	b.on("TEAM", "HOUSECOLOR01");
	b.use(kTeam);
	b.slab({ { 12.9f, 16.7f }, { 15.6f, 16.4f }, { 19.0f, 16.6f }, { 18.9f, 16.95f }, { 15.2f, 17.1f }, { 12.9f, 17.4f } }, -5.6f, 5.6f, 0.1f);
	b.on("PLATE", "HOUSECOLOR02");
	b.use(kTeam);
	b.box(27.4f, 27.95f, -1.9f, 1.9f, 5.1f, 7.1f, 0.08f);
}

// Crates on a flat trailer.
void crateLorry(Builder &b)
{
	const Tint teal = { 0.095f, 0.35f, 0.45f, 0.32f, 0.05f, Smooth, 0.08f, 0.30f, 0.39f, 1.6f, 0.1f }, red = { 0.42f, 0.075f, 0.055f, 0.42f, 0.0f, Smooth }, chrome = { 0.60f, 0.61f, 0.62f, 0.25f, 0.9f }, deck = { 0.155f, 0.155f, 0.16f, 0.8f, 0.0f, Wood };
	b.plates = 1.6f;
	b.on("CAB", "CAB");
	bodyRails(b, 9.0f, 33.0f, 3.4f, 5.2f);
	axle(b, 31.35f, 4.2f, 2.5f);
	axle(b, 16.7f, 4.2f, 2.5f);
	axle(b, 10.95f, 4.2f, 2.5f);
	cabOver(b, { 25.4f, 35.8f, 5.6f, 4.0f, 16.2f, 31.35f, 2.5f, 2.6f }, teal, red);
	b.use(teal, true);
	b.box(8.4f, 21.0f, 2.8f, 5.9f, 5.4f, 5.8f, 0.08f);
	ribbedTank(b, 21.4f, 28.0f, 4.4f, 3.3f, 1.75f, chrome);
	b.tint = chrome;
	for (int i = 0; i < 4; ++i) // pipes in a row behind the cab, ribbed
	{
		const float y = 0.75f + 1.35f * static_cast<float>(i);
		Line l = { { 0.0f, 0.5f } };
		for (int k = 0; k < 6; ++k)
			for (P2 q : { P2{ 0.08f, 0.5f }, P2{ 0.10f, 0.68f }, P2{ 0.14f, 0.68f }, P2{ 0.16f, 0.5f } })
				l.push_back({ q.x + 0.14f * static_cast<float>(k), q.y });
		l.push_back({ 1.0f, 0.5f });
		b.turned({ 22.8f, y, 6.0f }, { 23.8f, y, 18.4f + (i == 3 ? 0.5f : 0.0f) }, l, 8);
	}
	b.box(26.0f, 35.0f, 5.35f, 5.8f, 2.9f, 3.9f, 0.1f);
	b.use(chrome);
	b.box(35.4f, 36.4f, -5.7f, 5.7f, 2.3f, 3.9f, 0.2f);
	b.tint = kBlack;
	b.turned({ 13.8f, 0.0f, 5.3f }, { 13.8f, 0.0f, 6.1f }, { { 0.0f, 2.7f }, { 1.0f, 2.6f } }, 14);
	b.on("TEAM", "HOUSECOLOR02");
	b.use(kTeam);
	b.slab({ { 25.3f, 16.3f }, { 29.8f, 16.0f }, { 31.6f, 15.0f }, { 31.7f, 15.4f }, { 29.9f, 16.5f }, { 25.3f, 18.4f } }, -5.2f, 5.2f, 0.12f);
	b.on("TRAILER", "TRAILER");
	b.use(deck);
	b.box(-36.0f, 9.0f, -6.1f, 6.1f, 6.1f, 6.9f, 0.08f);
	b.slab({ { 7.0f, 6.2f }, { 9.6f, 6.2f }, { 12.0f, 8.0f }, { 19.6f, 8.0f }, { 19.6f, 8.8f }, { 10.8f, 8.8f }, { 7.0f, 6.9f } }, -6.1f, 6.1f, 0.0f);
	b.use(kGunmetal, true);
	b.box(-35.8f, 8.0f, 1.7f, 2.5f, 4.6f, 6.1f);
	b.box(-35.9f, 9.0f, 6.05f, 6.35f, 6.2f, 6.95f, 0.06f);
	for (int i = 0; i < 8; ++i)
		b.box(-33.0f + 5.4f * static_cast<float>(i), -32.6f + 5.4f * static_cast<float>(i), 2.4f, 6.0f, 5.5f, 6.1f);
	b.box(4.0f, 4.8f, 3.2f, 4.0f, 1.2f, 6.1f, 0.08f); // what it stands on without a tractor
	b.box(3.6f, 5.2f, 2.9f, 4.3f, 0.7f, 1.2f, 0.05f);
	b.tint = kBlack;
	b.box(-33.6f, -33.4f, 3.4f, 6.0f, 1.0f, 5.8f);
	b.tint = kRed;
	b.plaque({ -36.0f, 4.9f, 5.5f }, kOnBack, kUp, 1.4f, 0.7f, 0.2f);
	b.use(kGunmetal);
	axle(b, -21.9f, 4.2f, 2.5f);
	axle(b, -27.7f, 4.2f, 2.5f);
	b.use({ 0.42f, 0.30f, 0.165f, 0.85f, 0.0f, Wood }); // boards in front of the load
	for (int i = 0; i < 7; ++i)
		b.box(19.0f, 19.45f, -6.1f + 1.75f * static_cast<float>(i), -4.43f + 1.75f * static_cast<float>(i), 8.7f, 18.0f + 0.35f * static_cast<float>((i * 5) % 3), 0.05f);
	b.use(kGunmetal);
	for (float z : { 10.6f, 15.4f })
		b.box(18.7f, 19.05f, -6.2f, 6.2f, z, z + 0.7f, 0.05f);
	b.on("CRATES", "BOXES");
	const Tint wood = { 0.50f, 0.375f, 0.21f, 0.85f, 0.0f, Wood }, batten = { 0.385f, 0.28f, 0.15f, 0.85f, 0.0f, Wood };
	const float x0 = -22.2f, x1 = 6.2f, side = 7.5f, z0 = 7.0f, z1 = 17.2f, long1 = (x1 - x0) * 0.25f, high1 = (z1 - z0) * 0.5f;
	b.use(wood);
	b.box(x0, x1, -side, side, z0, z1, 0.05f);
	b.tint = batten;
	// Frames round every crate: how wide and high it is, its first corner, and the steps to the others.
	auto framed = [&](V3 first, V3 right, V3 up, float w, float h, int n, int m, bool slant) {
		b.stamps.clear();
		for (int i = 0; i < n; ++i)
			for (int k = 0; k < m; ++k)
				b.stamps.push_back({ b.part, right * (w * static_cast<float>(i)) + up * (h * static_cast<float>(k)) });
		const V3 mid = first + right * (w * 0.5f) + up * (h * 0.5f);
		const float e = 0.62f, l = std::sqrt(w * w + h * h);
		for (float s : { 1.0f, -1.0f })
		{
			b.plaque(mid + right * (s * (w - e - 0.08f) * 0.5f), right, up, e, h - 0.08f, 0.22f);
			b.plaque(mid + up * (s * (h - e - 0.08f) * 0.5f), right, up, w - 0.08f - 2.0f * e, e, 0.2f);
		}
		if (slant)
			b.plaque(mid, (right * w + up * h) * (1.0f / l), (up * w - right * h) * (1.0f / l), l - 3.0f * e, e, 0.16f);
	};
	framed({ x1, side, z0 }, kOnLeft, kUp, long1, high1, 4, 2, true);
	framed({ x0, -side, z0 }, kFore, kUp, long1, high1, 4, 2, true);
	framed({ x1, -side, z0 }, kOnFront, kUp, side, high1, 2, 2, true);
	framed({ x0, side, z0 }, kOnBack, kUp, side, high1, 2, 2, true);
	framed({ x0, -side, z1 }, kFore, kLeft, long1, side, 4, 2, false);
	b.use(kDark);
	for (float x : { -15.1f, -1.0f }) // straps over them
	{
		b.box(x - 0.25f, x + 0.25f, -7.8f, 7.8f, 17.3f, 17.6f);
		for (float y : { -7.75f, 7.75f })
			b.box(x - 0.25f, x + 0.25f, y - 0.1f, y + 0.1f, 6.9f, 17.5f);
	}
	wheels(b, { { "TIRE01", 31.35f, -4.75f, 2.5f }, { "TIRE02", 31.35f, 4.85f, 2.5f }, { "TIRE03", 16.7f, -4.75f, 2.5f }, { "TIRE04", 16.7f, 4.85f, 2.5f }, { "TIRE05", 10.95f, -4.75f, 2.5f }, { "TIRE06", 10.95f, 4.85f, 2.5f }, { "TIRE07", -21.9f, -4.75f, 2.5f }, { "TIRE08", -21.9f, 4.85f, 2.5f }, { "TIRE09", -27.7f, -4.75f, 2.5f }, { "TIRE10", -27.7f, 4.85f, 2.5f } }, 2.6f, 2.0f, 0, kDish);
	b.on("REAR", "HOUSECOLOR03");
	b.use(kTeam);
	b.box(-36.5f, -35.8f, -5.8f, 5.8f, 6.0f, 7.0f, 0.1f);
}

// A tractor with its bonnet in front, a long tank behind it.
void tanker(Builder &b, Tint paint, Tint tank, Tint tankTop, bool explosive, const std::vector<Wheel> &at)
{
	const Tint chrome = { 0.60f, 0.61f, 0.62f, 0.25f, 0.9f };
	b.plates = 1.6f;
	b.on("CAB", "CAB");
	bodyRails(b, -3.0f, 20.0f, 2.5f, 4.0f, 1.8f);
	for (float x : { 17.45f, 4.55f, -0.35f })
		axle(b, x, 3.4f, 2.1f);
	b.use(paint);
	auto hood = [](float x, float w, float low, float top) { return Builder::oval(x, 0.0f, (low + top) * 0.5f, w, (top - low) * 0.5f, (top - low) * 0.5f, 4.5f, 24); };
	const Rings bonnet = { hood(13.8f, 3.5f, 3.6f, 8.1f), hood(19.5f, 3.1f, 3.4f, 7.5f), hood(21.3f, 2.9f, 3.2f, 7.1f), hood(21.7f, 2.6f, 3.4f, 6.8f) };
	b.skin(bonnet);
	const Rings cab = { rectAt(9.2f, 14.6f, -4.4f, 4.4f, 3.8f), rectAt(9.2f, 14.6f, -4.4f, 4.4f, 8.1f), rectAt(9.3f, 13.2f, -4.0f, 4.0f, 11.7f), rectAt(9.8f, 12.4f, -3.4f, 3.4f, 12.2f) };
	b.block(cab);
	b.plate({ { 9.0f, -3.9f }, { 14.1f, -3.9f }, { 14.1f, 3.9f }, { 9.0f, 3.9f } }, 11.55f, 11.85f, 0.1f); // the sun shield over the glass
	b.use(paint, true);
	wing(b, 17.45f, 2.1f, 2.7f, 3.15f, 8.0f, 172.0f, 2.6f, 5.15f, 10);
	b.box(9.4f, 14.2f, 4.3f, 5.4f, 2.4f, 2.8f, 0.08f);
	b.use(kCanopy);
	const V3 up = unit({ -1.4f, 0.0f, 3.6f });
	for (float y : { -1.85f, 1.85f })
		b.plaque({ 13.85f, y, 10.0f }, kOnFront, up, 3.3f, 2.7f, 0.12f);
	b.use(kCanopy, true);
	b.plaque({ 11.6f, 4.17f, 10.0f }, kOnLeft, unit({ 0.0f, -0.111f, 1.0f }), { { -1.9f, -1.5f }, { 1.4f, -1.5f }, { 1.4f, 1.2f }, { -1.0f, 1.2f } }, 0.14f);
	b.tint = kGunmetal;
	b.plaque({ 9.95f, 4.38f, 7.4f }, kOnLeft, kUp, 0.7f, 0.3f, 0.2f);
	b.rod({ 14.4f, 4.3f, 8.2f }, { 14.7f, 5.6f, 8.4f }, 0.1f, 5);
	b.rod({ 13.4f, 4.1f, 11.2f }, { 14.7f, 5.6f, 10.6f }, 0.1f, 5);
	b.box(14.55f, 14.85f, 5.2f, 6.0f, 7.9f, 10.9f, 0.05f);
	b.tint = chrome;
	b.box(14.5f, 14.58f, 5.3f, 5.9f, 8.1f, 10.7f);
	b.turned({ 20.9f, 3.9f, 4.4f }, { 21.9f, 3.9f, 4.4f }, { { 0.0f, 0.5f }, { 0.5f, 0.8f }, { 1.0f, 0.8f }, { 1.0f, 0.65f } }, 12, false);
	b.tint = kLamp;
	b.turned({ 20.9f, 3.9f, 4.4f }, { 21.95f, 3.9f, 4.4f }, { { 0.9f, 0.68f }, { 1.0f, 0.4f } }, 10);
	ribbedTank(b, 6.6f, 13.4f, 4.4f, 2.7f, 1.35f, { 0.60f, 0.60f, 0.585f, 0.35f, 0.6f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.2f });
	b.use(chrome);
	b.louvre({ 21.62f, 0.0f, 5.2f }, kOnFront, kUp, 3.9f, 2.9f, 6, 0.3f);
	b.box(21.6f, 22.3f, -5.0f, 5.0f, 1.9f, 3.2f, 0.18f);
	b.turned({ 8.5f, 4.0f, 3.6f }, { 8.5f, 4.0f, 16.4f }, { { 0.0f, 0.42f }, { 0.25f, 0.42f }, { 0.26f, 0.75f }, { 0.62f, 0.75f }, { 0.63f, 0.42f }, { 1.0f, 0.42f } }, 10);
	b.turned({ 13.9f, -2.9f, 7.6f }, { 13.9f, -4.6f, 7.6f }, { { 0.0f, 0.5f }, { 0.2f, 0.95f }, { 0.9f, 0.95f }, { 1.0f, 0.8f } }, 12); // the air filter
	b.tint = kBore;
	b.turned({ 8.5f, 4.0f, 16.2f }, { 8.5f, 4.0f, 16.44f }, { { 0.0f, 0.3f }, { 1.0f, 0.3f } }, 8);
	b.tint = kBlack;
	b.turned({ 2.1f, 0.0f, 4.0f }, { 2.1f, 0.0f, 4.6f }, { { 0.0f, 2.3f }, { 1.0f, 2.2f } }, 14);
	b.use(kDark, true);
	b.box(-3.2f, 7.4f, 2.7f, 5.0f, 4.35f, 4.6f, 0.05f);
	b.tint = kRed;
	b.plaque({ -3.0f, 2.2f, 3.3f }, kOnBack, kUp, 1.2f, 0.6f, 0.2f);
	// The tank.
	b.on("TANK", "TRAILER");
	b.use(tank);
	const float half = 5.75f, z0 = 4.7f, z1 = 7.2f, z2 = 11.4f, z3 = 13.7f;
	auto section = [&](float x, float in) { return Ring{ { x, -2.9f, z0 + in }, { x, 2.9f, z0 + in }, { x, half - in, z1 }, { x, half - in, z2 }, { x, 2.7f, z3 - in }, { x, -2.7f, z3 - in }, { x, -half + in, z2 }, { x, -half + in, z1 } }; };
	b.block({ section(-43.5f, 0.6f), section(-43.0f, 0.0f), section(3.2f, 0.0f), section(3.8f, 0.6f) });
	b.use(tankTop);
	for (float x : { -42.6f, -32.0f, -20.0f, -8.0f, 2.6f }) // bands round it
		b.block({ section(x - 0.35f, -0.12f), section(x + 0.35f, -0.12f) });
	for (float y : { -2.6f, 2.6f })
		b.box(-43.0f, 3.2f, y - 0.18f, y + 0.18f, z3 - 0.1f, z3 + 0.55f, 0.05f);
	b.tint = kGrille;
	b.box(-14.0f, 2.4f, -1.4f, 1.4f, z3 - 0.1f, z3 + 0.12f);
	b.tint = kSteel;
	for (int i = 0; i < 12; ++i)
		b.box(-13.6f + 1.35f * static_cast<float>(i), -13.3f + 1.35f * static_cast<float>(i), -1.4f, 1.4f, z3 + 0.1f, z3 + 0.24f);
	for (float x : { -19.5f, -27.5f, -36.0f }) // its lids
	{
		b.tint = kSteel;
		b.turned({ x, 0.0f, z3 - 0.2f }, { x, 0.0f, z3 + 0.65f }, { { 0.0f, 2.0f }, { 0.5f, 2.0f }, { 0.51f, 1.75f }, { 0.9f, 1.7f }, { 1.0f, 1.3f } }, 16);
		b.tint = kGunmetal;
		b.box(x - 1.9f, x + 1.9f, -0.18f, 0.18f, z3 + 0.6f, z3 + 0.85f, 0.05f);
		b.turned({ x, 0.0f, z3 + 0.6f }, { x, 0.0f, z3 + 1.15f }, { { 0.0f, 0.5f }, { 1.0f, 0.4f } }, 8);
	}
	b.use(kGunmetal, true);
	b.box(-43.0f, 2.8f, 1.5f, 2.3f, 3.4f, 4.9f);
	b.box(-40.4f, -28.4f, 2.6f, 5.2f, 4.6f, 4.85f, 0.05f);
	b.box(-8.0f, -7.2f, 2.6f, 3.4f, 0.9f, 4.8f, 0.06f);
	b.box(-8.4f, -6.8f, 2.3f, 3.7f, 0.5f, 0.95f, 0.05f);
	b.tint = kBlack;
	b.box(-40.6f, -40.4f, 2.8f, 5.2f, 0.8f, 4.6f);
	b.tint = kRed;
	b.plaque({ -43.45f, 4.5f, 8.6f }, kOnBack, kUp, 0.6f, 2.0f, 0.2f, 0.05f);
	b.plaque({ 3.75f, 4.7f, 8.0f }, kOnFront, kUp, 0.5f, 1.4f, 0.2f, 0.05f);
	b.use(kGunmetal);
	axle(b, -32.1f, 3.4f, 2.1f);
	axle(b, -37.0f, 3.4f, 2.1f);
	b.tint = kSteel;
	b.box(-44.2f, -43.2f, -4.6f, 4.6f, 2.3f, 3.1f, 0.1f);
	ladder(b, { -43.6f, 0.0f, 3.2f }, { -43.6f, 0.0f, 14.2f }, kOnBack, 2.2f);
	b.tint = kDark; // its taps, under the middle
	for (float x : { -16.0f, -18.4f, -20.8f })
		b.turned({ x, -2.4f, 4.4f }, { x, -5.2f, 3.6f }, { { 0.0f, 0.6f }, { 0.6f, 0.6f }, { 0.62f, 0.85f }, { 1.0f, 0.85f } }, 10);
	for (float s : { 1.0f, -1.0f })
	{
		const V3 right = { -s, 0.0f, 0.0f }, side = { 0.0f, s * half, 0.0f };
		if (explosive)
		{
			b.use({ 0.155f, 0.185f, 0.185f, 0.5f, 0.0f, Smooth });
			b.plaque(side + V3{ -20.0f, 0.0f, 9.3f }, right, kUp, 43.0f, 3.5f, 0.1f);
			b.use({ 0.72f, 0.56f, 0.10f, 0.5f, 0.0f, Smooth });
			b.stencil(side + V3{ -20.0f, s * 0.12f, 9.3f }, right, kUp, 2.6f, "PLEASE   FLEE");
		}
		else
		{
			b.use({ 0.73f, 0.66f, 0.10f, 0.5f, 0.0f, Smooth, 0.55f, 0.47f, 0.16f, 0.7f });
			b.plaque(side + V3{ -30.0f, 0.0f, 9.3f }, right, kUp, { { -2.6f, -2.0f }, { 2.6f, -2.0f }, { 0.0f, 2.4f } }, 0.1f);
			b.use(kBlack);
			b.plaque(side + V3{ -30.0f, 0.0f, 9.3f }, right, kUp, { { -2.05f, -1.68f }, { 2.05f, -1.68f }, { 0.0f, 1.76f } }, 0.13f);
			b.use({ 0.73f, 0.66f, 0.10f, 0.5f, 0.0f, Smooth });
			b.plaque(side + V3{ -30.0f, 0.0f, 9.0f }, right, kUp, { { 0.0f, 1.2f }, { -0.5f, 0.1f }, { -0.42f, -0.5f }, { 0.0f, -0.75f }, { 0.42f, -0.5f }, { 0.5f, 0.1f } }, 0.17f);
		}
	}
	wheels(b, at, 2.25f, 1.75f, 0, kDish);
}
void greenTanker(Builder &b)
{
	tanker(b, { 0.20f, 0.345f, 0.12f, 0.45f, 0.0f, Smooth, 0.15f, 0.26f, 0.10f, 0.9f, 0.25f }, { 0.52f, 0.46f, 0.385f, 0.6f, 0.05f, Smooth, 0.49f, 0.42f, 0.345f, 1.3f, 0.45f }, { 0.40f, 0.36f, 0.31f, 0.6f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f }, false,
		{ { "TIRE01", 17.45f, -4.2f, 2.1f }, { "TIRE02", 17.45f, 4.0f, 2.1f }, { "TIRE03", 4.55f, -4.2f, 2.1f }, { "TIRE04", 4.55f, 4.0f, 2.1f }, { "TIRE05", -0.35f, -4.2f, 2.1f }, { "TIRE06", -0.35f, 4.0f, 2.1f }, { "TIRE07", -37.05f, 4.0f, 2.1f }, { "TIRE08", -32.15f, -4.2f, 2.1f }, { "TIRE09", -37.05f, -4.2f, 2.1f }, { "TIRE10", -32.15f, 4.0f, 2.1f } });
}
void redTanker(Builder &b)
{
	tanker(b, { 0.42f, 0.085f, 0.055f, 0.42f, 0.0f, Smooth, 0.32f, 0.065f, 0.045f, 0.9f, 0.2f }, { 0.66f, 0.68f, 0.69f, 0.28f, 0.5f, Smooth, 0.56f, 0.58f, 0.60f, 1.5f, 0.1f }, { 0.55f, 0.57f, 0.58f, 0.35f, 0.5f, Smooth }, true,
		{ { "TIRE01", 17.45f, -4.1f, 2.15f }, { "TIRE02", 17.45f, 4.0f, 2.15f }, { "TIRE03", 4.55f, -4.1f, 2.15f }, { "TIRE04", 4.55f, 4.0f, 2.15f }, { "TIRE05", -0.35f, -4.1f, 2.15f }, { "TIRE06", -0.35f, 4.0f, 2.15f }, { "TIRE07", -37.05f, 4.0f, 2.15f }, { "TIRE08", -32.15f, -4.1f, 2.15f }, { "TIRE09", -37.05f, -4.1f, 2.15f }, { "TIRE10", -32.15f, 4.0f, 2.15f } });
}

// A van patched up for a last drive; its front is towards -x.
void patchedBus(Builder &b)
{
	const Tint ochre = { 0.62f, 0.49f, 0.20f, 0.55f, 0.0f, Smooth, 0.50f, 0.37f, 0.15f, 0.8f, 0.45f }, brown = { 0.34f, 0.225f, 0.115f, 0.7f, 0.0f, Smooth, 0.25f, 0.16f, 0.08f, 0.7f, 0.5f }, sand = { 0.66f, 0.58f, 0.36f, 0.55f, 0.0f, Smooth, 0.55f, 0.45f, 0.25f, 0.7f, 0.4f };
	const Tint patch = { 0.44f, 0.43f, 0.33f, 0.5f, 0.35f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f }, brass = { 0.60f, 0.50f, 0.18f, 0.5f, 0.2f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f }, shard = { 0.60f, 0.64f, 0.62f, 0.3f };
	auto here = [&] { b.aim({ 0.0f, 0.0f, 0.0f }, 0.0f, 180.0f); };
	b.on("BODY", "CHASSIS");
	here();
	b.use(kDark);
	b.box(-16.4f, 19.0f, -4.4f, 4.4f, 2.9f, 7.6f, 0.2f);
	b.use(brown);
	b.box(-16.9f, 19.3f, -6.9f, 6.9f, 7.1f, 8.2f, 0.1f);
	b.use(brown, true); // its sides between the wheels
	b.slab({ { -16.3f, 3.2f }, { -9.7f, 3.2f }, { -8.1f, 7.3f }, { -16.8f, 7.3f } }, 4.2f, 6.95f, 0.1f);
	b.slab({ { -2.0f, 3.2f }, { 8.2f, 3.2f }, { 9.8f, 7.3f }, { -3.6f, 7.3f } }, 4.2f, 6.95f, 0.1f);
	b.slab({ { 15.8f, 3.2f }, { 19.2f, 3.4f }, { 19.4f, 7.3f }, { 14.3f, 7.3f } }, 4.2f, 6.95f, 0.1f);
	b.use(sand, true);
	for (float x : { -5.9f, 12.06f })
		b.block({ { { x - 4.0f, 6.6f, 3.4f }, { x - 4.0f, 7.9f, 3.4f }, { x - 3.4f, 7.9f, 3.4f }, { x - 3.4f, 6.6f, 3.4f } }, { { x - 2.5f, 6.6f, 7.4f }, { x - 2.5f, 7.9f, 7.4f }, { x - 2.1f, 7.9f, 6.8f }, { x - 2.1f, 6.6f, 6.8f } }, { { x + 2.5f, 6.6f, 7.4f }, { x + 2.5f, 7.9f, 7.4f }, { x + 2.1f, 7.9f, 6.8f }, { x + 2.1f, 6.6f, 6.8f } }, { { x + 4.0f, 6.6f, 3.4f }, { x + 4.0f, 7.9f, 3.4f }, { x + 3.4f, 7.9f, 3.4f }, { x + 3.4f, 6.6f, 3.4f } } });
	b.use(ochre);
	b.block({ rectAt(-17.0f, 12.6f, -7.0f, 7.0f, 8.1f), rectAt(-16.9f, 12.4f, -7.0f, 7.0f, 9.9f), rectAt(-15.3f, 9.6f, -6.2f, 6.2f, 15.2f), rectAt(-14.9f, 9.0f, -5.7f, 5.7f, 15.6f) });
	b.block({ rectAt(12.2f, 19.4f, -6.9f, 6.9f, 8.1f), { { 12.2f, -6.9f, 9.9f }, { 19.3f, -6.6f, 9.2f }, { 19.3f, 6.6f, 9.2f }, { 12.2f, 6.9f, 9.9f } }, { { 12.2f, -6.2f, 10.4f }, { 18.9f, -5.9f, 9.7f }, { 18.9f, 5.9f, 9.7f }, { 12.2f, 6.2f, 10.4f } } });
	b.use(kDark, true); // a black line and a bright one down its side
	b.box(-17.0f, 12.4f, 6.95f, 7.08f, 9.75f, 10.0f);
	b.tint = { 0.62f, 0.62f, 0.58f, 0.35f, 0.5f };
	b.box(-16.9f, 19.0f, 6.85f, 7.1f, 7.35f, 7.8f, 0.05f);
	const V3 up = unit({ 0.0f, -0.151f, 1.0f });
	auto side = [&](float x, float z) { return V3{ x, 7.0f - (z - 9.9f) * 0.151f, z }; };
	for (float x : { -11.4f, -4.0f, 2.8f }) // windows that have been shot out
	{
		const float w = x > 0.0f ? 5.4f : 6.3f;
		b.tint = sand;
		b.plaque(side(x, 12.75f), kOnLeft, up, { { -w * 0.5f - 0.3f, -2.1f }, { w * 0.5f + 0.3f, -2.1f }, { w * 0.5f + 0.3f, 2.1f }, { -w * 0.5f - 0.3f, 2.1f } }, 0.12f, 0.05f);
		b.tint = kBore;
		b.plaque(side(x, 12.75f), kOnLeft, up, { { -w * 0.5f + 0.4f, -1.75f }, { w * 0.5f - 0.4f, -1.75f }, { w * 0.5f, -1.35f }, { w * 0.5f, 1.35f }, { w * 0.5f - 0.4f, 1.75f }, { -w * 0.5f + 0.4f, 1.75f }, { -w * 0.5f, 1.35f }, { -w * 0.5f, -1.35f } }, 0.16f);
		b.tint = shard;
		const float t = x * 0.37f - std::floor(x * 0.37f), h = w * 0.5f - 0.1f;
		for (const Line &l : { Line{ { -h, -1.6f }, { -h * 0.35f, -1.7f }, { -h * 0.72f, -0.9f + t }, { -h, 0.3f } }, Line{ { h, -0.2f }, { h, 1.6f }, { h * 0.2f, 1.7f }, { h * 0.62f, 0.9f } }, Line{ { h * 0.1f, -1.7f }, { h * 0.75f, -1.7f }, { h * (0.3f + 0.3f * t), -0.9f } }, Line{ { -h * 0.3f, 1.7f }, { -h * 0.95f, 1.6f }, { -h * 0.8f, 1.0f - t * 0.5f } } })
			b.plaque(side(x, 12.75f), kOnLeft, up, l, 0.22f);
	}
	b.tint = kBore; // the driver's
	b.plaque(side(8.4f, 12.6f), kOnLeft, up, { { -3.1f, -2.0f }, { 1.7f, -2.0f }, { 1.7f, 1.9f }, { -0.9f, 1.9f } }, 0.16f);
	b.tint = { 0.24f, 0.24f, 0.23f, 0.7f };
	b.plaque(side(7.9f, 11.9f), kOnLeft, up, 1.7f, 2.6f, 0.2f, 0.05f);
	b.tint = kGunmetal;
	for (float x : { 6.0f, 12.0f })
		b.box(x - 0.06f, x + 0.06f, 6.8f, 7.06f, 3.8f, 9.8f);
	b.box(6.8f, 7.9f, 6.9f, 7.25f, 8.9f, 9.15f, 0.04f);
	b.rod({ 11.6f, 6.5f, 11.0f }, { 12.4f, 7.9f, 11.4f }, 0.12f, 5);
	b.box(12.2f, 12.5f, 7.3f, 8.15f, 10.6f, 12.6f, 0.06f);
	auto plated = [&](V3 at, float turn, float w, float h, Tint t) {
		const V3 r = unit({ -std::cos(turn), 0.0f, std::sin(turn) }), u = unit(cross(kLeft, r));
		b.tint = t;
		b.plaque(at, r, u, w, h, 0.3f, 0.05f);
		b.tint = kGunmetal;
		for (float i : { -1.0f, 1.0f })
			for (float k : { -1.0f, 1.0f })
				b.turned(at + r * (i * (w * 0.5f - 0.6f)) + u * (k * (h * 0.5f - 0.6f)) + kLeft * 0.2f, at + r * (i * (w * 0.5f - 0.6f)) + u * (k * (h * 0.5f - 0.6f)) + kLeft * 0.5f, { { 0.0f, 0.3f }, { 1.0f, 0.22f } }, 6);
	};
	plated({ -12.3f, 6.95f, 7.1f }, 0.0f, 5.6f, 3.4f, brass);
	plated({ -2.9f, 7.0f, 8.3f }, -0.12f, 3.8f, 2.7f, brass);
	plated({ 2.0f, 7.05f, 7.0f }, 0.22f, 6.8f, 3.7f, patch);
	b.use(kBore); // glass at the front, a black hole at the back
	b.plaque({ 11.05f, 0.0f, 12.5f }, kOnFront, unit({ -2.8f, 0.0f, 5.3f }), { { -5.6f, -2.4f }, { 5.6f, -2.4f }, { 5.2f, 2.2f }, { -5.2f, 2.2f } }, 0.16f);
	b.plaque({ -16.05f, 0.0f, 12.7f }, kOnBack, unit({ 1.6f, 0.0f, 5.3f }), { { -5.4f, -1.9f }, { 5.4f, -1.9f }, { 5.1f, 1.9f }, { -5.1f, 1.9f } }, 0.16f);
	b.tint = shard;
	for (const Line &l : { Line{ { -5.3f, -1.8f }, { -2.4f, -1.8f }, { -3.6f, -0.9f }, { -5.2f, 0.4f } }, Line{ { 5.2f, -0.3f }, { 5.0f, 1.8f }, { 1.6f, 1.8f }, { 3.6f, 0.8f } }, Line{ { 0.4f, -1.8f }, { 3.2f, -1.8f }, { 1.6f, -1.1f } } })
		b.plaque({ -16.05f, 0.0f, 12.7f }, kOnBack, unit({ 1.6f, 0.0f, 5.3f }), l, 0.22f);
	for (const Line &l : { Line{ { -5.4f, 0.2f }, { -4.2f, 0.9f }, { -3.4f, 2.1f }, { -5.1f, 2.1f } }, Line{ { 5.4f, -2.2f }, { 5.3f, -0.4f }, { 4.3f, -1.5f }, { 2.6f, -2.2f } } })
		b.plaque({ 11.05f, 0.0f, 12.5f }, kOnFront, unit({ -2.8f, 0.0f, 5.3f }), l, 0.22f);
	b.tint = ochre;
	b.plaque({ 11.05f, 0.0f, 12.5f }, kOnFront, unit({ -2.8f, 0.0f, 5.3f }), 0.5f, 4.6f, 0.3f, 0.05f);
	b.tint = kGunmetal;
	b.plaque({ -17.0f, 0.0f, 6.6f }, kOnBack, kUp, 0.25f, 6.2f, 0.12f); // its two rear doors
	b.tint = kGrille; // slits over the engine
	for (int i = 0; i < 5; ++i)
		b.plaque({ 16.6f, -1.6f + 0.8f * static_cast<float>(i), 9.95f }, kFore, unit({ 0.0f, 1.0f, 0.0f }), 2.6f, 0.4f, 0.12f);
	b.tint = patch;
	b.box(12.7f, 13.4f, -5.0f, 5.0f, 10.2f, 10.7f, 0.08f);
	for (float x : { 4.2f, 7.3f }) // air through the roof
	{
		b.tint = sand;
		b.box(x - 1.1f, x + 1.1f, -2.8f, 2.8f, 15.5f, 16.0f, 0.12f);
		b.tint = kGrille;
		for (int i = 0; i < 6; ++i)
			b.box(x - 0.75f, x + 0.75f, -2.3f + 0.8f * static_cast<float>(i), -1.8f + 0.8f * static_cast<float>(i), 15.95f, 16.06f);
	}
	b.tint = patch;
	b.box(-1.5f, 2.2f, -3.9f, -0.6f, 15.55f, 15.78f, 0.05f);
	b.tint = brass;
	b.box(-3.0f, 1.2f, 0.5f, 3.6f, 15.55f, 15.75f, 0.05f);
	b.tint = kGrille;
	b.louvre({ 19.35f, 0.0f, 7.8f }, kOnFront, kUp, 6.4f, 2.4f, 5, 0.2f);
	b.use(kLamp, true);
	b.turned({ 19.2f, 5.0f, 7.9f }, { 19.7f, 5.0f, 7.9f }, { { 0.0f, 0.95f }, { 0.6f, 0.9f }, { 1.0f, 0.5f } }, 10);
	b.tint = kRed;
	b.plaque({ -16.9f, 5.9f, 7.9f }, kOnBack, kUp, 1.0f, 1.8f, 0.2f, 0.05f);
	// Bumpers of chequered plate, the spare wheel on the one in front.
	b.use(kDish);
	b.box(19.8f, 21.6f, -6.8f, 6.8f, 2.8f, 4.9f, 0.25f);
	b.box(-18.4f, -16.8f, -7.0f, 7.0f, 3.9f, 6.2f, 0.25f);
	b.use(kSteel, true);
	b.rod({ -16.0f, 4.6f, 4.4f }, { -19.0f, 4.6f, 4.3f }, 0.5f, 8);
	b.box(18.8f, 20.2f, 2.6f, 3.4f, 3.4f, 4.4f);
	b.tint = kBore;
	b.turned({ -18.9f, 4.6f, 4.3f }, { -19.04f, 4.6f, 4.3f }, { { 0.0f, 0.36f }, { 1.0f, 0.36f } }, 8);
	b.use(kSteel);
	for (float x : { 11.7f, 12.0f }) // a pipe standing up beside the windscreen
		b.rod({ x, 5.7f, 9.6f }, { x, 5.7f, 12.8f }, 0.22f, 6);
	{
		const Aside aside(b);
		b.aim({ -20.5f, 0.0f, 7.9f }, 0.0f, 90.0f, 0.0f);
		b.tyre({ 0.0f, 0.75f, 0.0f }, 2.9f, 1.9f, 12, kGunmetal);
	}
	wheels(b, { { "TIRE01", -12.06f, -5.9f, 2.6f }, { "TIRE02", -12.06f, 5.8f, 2.6f }, { "TIRE03", 5.9f, -5.9f, 2.6f }, { "TIRE04", 5.9f, 5.8f, 2.6f } }, 2.95f, 2.3f, 16, kWhite);
	for (const char *name : { "OBJECT02", "OBJECT03" })
	{
		b.on(name, name);
		b.use(kGunmetal);
		axle(b, std::string_view(name) == "OBJECT02" ? -11.9f : 6.0f, 4.8f, 2.6f);
	}
	// The spare on the roof, under a net.
	b.on("NET", "PLANE01");
	b.aim({ 8.2f, 0.0f, 15.9f }, 90.0f);
	b.tint = kRubber;
	b.turned({ 0.0f, 0.0f, 0.0f }, { 1.3f, 0.0f, 0.0f }, { { 0.0f, 2.6f }, { 0.2f, 2.9f }, { 0.8f, 2.9f }, { 1.0f, 2.5f }, { 0.9f, 1.6f } }, 18, false);
	b.tint = kDish;
	b.turned({ 0.0f, 0.0f, 0.0f }, { 1.3f, 0.0f, 0.0f }, { { 0.9f, 1.62f }, { 0.5f, 1.3f }, { 0.5f, 0.6f }, { 0.85f, 0.5f }, { 0.85f, 0.0f } }, 16, false);
	b.level();
	b.tint = { 0.56f, 0.30f, 0.12f, 0.9f };
	auto net = [](float u, float v) { const float r = std::min(std::sqrt(u * u + v * v), 1.0f); return V3{ 8.2f + u * 5.7f, v * 3.9f, 15.75f + 1.75f * std::pow(1.0f - r * r, 0.55f) }; };
	for (int i = -3; i <= 3; ++i)
		for (float s : { 1.0f, -1.0f })
		{
			V3 last = {};
			bool any = false;
			for (int k = 0; k <= 8; ++k) // ropes slanting one way and the other
			{
				const float v = -1.0f + 0.25f * static_cast<float>(k), u = static_cast<float>(i) * 0.3f + s * v * 0.45f;
				const V3 p = net(u, v);
				if (any)
					b.turned(last, p, { { 0.0f, 0.13f }, { 1.0f, 0.13f } }, 4, false);
				last = p;
				any = std::fabs(u) < 1.05f;
			}
		}
	b.on("RAILS", "HOUSECOLOR01");
	here();
	b.use(kTeam, true);
	b.box(-14.6f, 6.3f, 4.7f, 5.5f, 15.3f, 16.3f, 0.1f);
	for (int i = 0; i < 5; ++i)
		b.box(-13.8f + 4.7f * static_cast<float>(i), -13.2f + 4.7f * static_cast<float>(i), 5.4f, 6.3f, 14.9f, 15.9f, 0.05f);
	b.slab({ { 12.4f, 8.5f }, { 19.45f, 8.1f }, { 19.45f, 9.2f }, { 12.4f, 9.75f } }, 6.6f, 7.12f, 0.08f);
	b.on("BONNET", "OBJECT01");
	here();
	b.use(kTeam, true);
	b.slab({ { 12.3f, 9.65f }, { 19.3f, 9.0f }, { 19.2f, 9.65f }, { 12.3f, 10.35f } }, 5.5f, 6.95f, 0.1f);
}

// The big rocket on its way, lying on a cradle on a railway wagon.
void rocketWagon(Builder &b)
{
	const Tint yellow = { 0.67f, 0.42f, 0.055f, 0.5f, 0.05f, Smooth, 0.54f, 0.32f, 0.06f, 1.1f, 0.35f }, grey = { 0.36f, 0.385f, 0.40f, 0.5f, 0.2f, Smooth, 0.29f, 0.31f, 0.33f, 1.2f, 0.25f }, iron = { 0.20f, 0.175f, 0.155f, 0.7f, 0.3f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f };
	b.plates = 2.2f;
	b.metre = 0.2f;
	b.on("BODY");
	b.use(grey);
	b.slab({ { -48.0f, 4.9f }, { 38.0f, 4.9f }, { 39.2f, 6.2f }, { 38.4f, 8.6f }, { -48.0f, 8.6f } }, -7.6f, 7.6f, 0.25f);
	b.use(grey, true);
	b.slab({ { -48.4f, 5.4f }, { -11.0f, 5.4f }, { -12.0f, 7.6f }, { -24.0f, 12.6f }, { -40.0f, 12.4f }, { -48.4f, 9.4f } }, 5.4f, 8.8f, 0.3f);
	b.box(-7.0f, 6.6f, 5.2f, 10.6f, 7.2f, 14.6f, 0.2f);
	b.tint = kGunmetal;
	b.slab({ { -46.8f, 6.2f }, { -34.8f, 6.2f }, { -34.8f, 11.6f }, { -39.8f, 11.6f }, { -46.8f, 9.0f } }, 8.7f, 9.0f, 0.05f);
	b.box(-0.3f, 0.0f, 10.5f, 10.75f, 7.6f, 14.2f);
	for (float x : { -3.6f, 3.2f })
		b.plaque({ x, 10.6f, 11.0f }, kOnLeft, kUp, 5.0f, 5.4f, 0.15f, 0.05f);
	for (float x : { -21.0f, -25.4f, -29.8f }) // motors behind round covers
	{
		b.tint = kSteel;
		b.turned({ x, 8.6f, 8.2f }, { x, 9.6f, 8.2f }, { { 0.0f, 1.6f }, { 0.5f, 1.5f }, { 1.0f, 0.8f } }, 10);
	}
	b.tint = yellow;
	b.box(-12.0f, 38.2f, 7.5f, 7.75f, 7.9f, 8.2f);
	// The cradle.
	b.use(yellow);
	b.slab({ { 52.4f, 15.0f }, { 52.8f, 16.6f }, { -63.6f, 16.2f }, { -63.6f, 14.2f }, { -48.0f, 12.4f }, { -14.0f, 8.4f }, { 8.0f, 8.4f }, { 47.0f, 12.6f } }, -5.0f, 5.0f, 0.3f);
	b.use(yellow, true);
	for (int i = 0; i < 9; ++i) // ribs down its sides
	{
		const float x = 45.0f - 6.0f * static_cast<float>(i), low = x > 8.0f ? 8.6f + (x - 8.0f) * 0.108f : 8.6f;
		b.box(x - 0.3f, x + 0.3f, 4.9f, 5.5f, low, 16.4f, 0.05f);
	}
	b.box(-63.6f, 52.6f, 4.6f, 5.8f, 16.0f, 16.9f, 0.15f);
	b.use(kGrille);
	for (int i = 0; i < 11; ++i)
		b.box(-56.0f + 9.6f * static_cast<float>(i), -51.0f + 9.6f * static_cast<float>(i), -2.6f, 2.6f, 16.3f, 16.7f);
	b.use(yellow, true); // platforms with a cage of rails on both sides
	b.box(-13.6f, -0.6f, 5.6f, 14.0f, 14.6f, 15.2f, 0.1f);
	for (float x : { -13.4f, -9.2f, -5.0f, -0.8f })
	{
		b.rod({ x, 13.8f, 15.0f }, { x, 13.8f, 22.2f }, 0.28f, 6);
		b.rod({ x, 6.0f, 14.4f }, { x, 13.6f, 14.4f }, 0.3f, 5);
	}
	for (float z : { 17.2f, 19.7f, 22.1f })
	{
		b.rod({ -13.6f, 13.8f, z }, { -0.6f, 13.8f, z }, 0.24f, 6);
		for (float x : { -13.4f, -0.8f })
			b.rod({ x, 9.6f, z }, { x, 13.8f, z }, 0.24f, 6);
	}
	for (float x : { -13.4f, -0.8f })
		b.rod({ x, 9.6f, 15.0f }, { x, 9.6f, 22.2f }, 0.28f, 6);
	b.box(-13.6f, -0.6f, 13.7f, 13.95f, 15.1f, 16.0f);
	// What holds the rocket.
	const float mid = 26.3f;
	for (P2 at : { P2{ 42.7f, 4.5f }, P2{ 22.2f, 4.5f }, P2{ -61.0f, 9.9f } })
	{
		b.use(iron);
		b.box(at.x - 1.3f, at.x + 1.3f, -2.6f, 2.6f, 16.0f, mid - at.y + 0.6f, 0.2f);
		b.tint = kRed;
		b.box(at.x - 1.4f, at.x + 1.4f, -2.7f, 2.7f, 17.4f, 18.2f, 0.08f);
		b.use(kSteel, true);
		Rings jaw;
		for (int i = 0; i <= 5; ++i)
		{
			const float a = (-90.0f + 23.0f * static_cast<float>(i)) * 0.0174533f, r0 = at.y + 0.05f, r1 = at.y + (i < 4 ? 1.2f : 0.7f), c = std::cos(a), s = std::sin(a);
			jaw.push_back({ { at.x - 1.0f, c * r0, mid + s * r0 }, { at.x + 1.0f, c * r0, mid + s * r0 }, { at.x + 1.0f, c * r1, mid + s * r1 }, { at.x - 1.0f, c * r1, mid + s * r1 } });
		}
		b.block(jaw);
		b.tint = kGunmetal;
		b.rod({ at.x - 1.4f, at.y * 0.72f + 0.7f, mid - at.y * 0.72f - 0.7f }, { at.x + 1.4f, at.y * 0.72f + 0.7f, mid - at.y * 0.72f - 0.7f }, 0.55f, 8);
	}
	// Under the wagon: bogies, wheels, couplings.
	b.use(iron);
	b.box(-46.0f, 36.5f, -3.4f, 3.4f, 1.8f, 5.0f, 0.15f);
	for (P2 g : { P2{ 23.4f, 36.0f }, P2{ -18.6f, 7.2f }, P2{ -46.6f, -34.0f } })
	{
		b.use(iron, true);
		b.box(g.x, g.y, 5.3f, 6.1f, 2.0f, 3.4f, 0.15f);
	}
	b.stamps.clear();
	for (float x : { 33.0f, 26.5f, 4.0f, -2.2f, -9.0f, -15.4f, -37.0f, -43.4f })
	{
		b.stamps.push_back({ b.part, { x, 0.0f, 0.0f } });
		b.stamps.push_back({ b.part, { x, 0.0f, 0.0f }, true });
	}
	b.tint = kRust;
	b.turned({ 0.0f, 4.0f, 1.95f }, { 0.0f, 5.3f, 1.95f }, { { 0.0f, 2.1f }, { 0.25f, 2.1f }, { 0.3f, 1.9f }, { 0.9f, 1.85f }, { 0.9f, 1.4f }, { 0.6f, 1.2f }, { 0.6f, 0.0f } }, 14, false);
	b.tint = iron;
	b.box(-1.0f, 1.0f, 5.2f, 6.5f, 1.1f, 2.9f, 0.2f);
	b.box(-2.2f, -1.4f, 5.4f, 6.3f, 3.0f, 4.8f, 0.1f);
	b.box(1.4f, 2.2f, 5.4f, 6.3f, 3.0f, 4.8f, 0.1f);
	b.use(iron);
	b.rod({ 38.0f, 0.0f, 4.2f }, { 42.4f, 0.0f, 4.2f }, 0.7f, 8);
	b.box(41.6f, 43.4f, -1.1f, 1.1f, 3.2f, 5.2f, 0.25f);
	b.rod({ -48.0f, 0.0f, 4.2f }, { -51.6f, 0.0f, 4.2f }, 0.7f, 8);
	b.box(-52.8f, -51.0f, -1.1f, 1.1f, 3.2f, 5.2f, 0.25f);
	stand(b, { -70.8f, 0.0f, mid }, kFore, kUp);
	rocketHull(b, kNewRocket);
}

// ---- The rocket's pad, and the crane that lifts a statue ---------------------------------------------------

void strut(Builder &b, V3 from, V3 to, float r) { b.turned(from, to, { { 0.0f, r }, { 1.0f, r } }, 4, false); }
// A mast of girders from one ring of corners to another: bars along its corners, round it at every bay, and across
// each side; crossed: both ways across. Of two corners: a flat girder.
void cage(Builder &b, const Ring &from, const Ring &to, int bays, float r, bool crossed = false)
{
	const size_t n = from.size(), sides = n == 2u ? 1u : n;
	auto at = [&](size_t k, int i) { return mixed(from[k % n], to[k % n], static_cast<float>(i) / static_cast<float>(bays)); };
	for (size_t k = 0; k < n; ++k)
		strut(b, from[k], to[k], r);
	for (size_t k = 0; k < sides; ++k)
		for (int i = 0; i <= bays; ++i)
		{
			strut(b, at(k, i), at(k + 1u, i), r * 0.8f);
			if (i == bays)
				continue;
			const bool back = ((static_cast<size_t>(i) + k) & 1u) != 0u;
			if (crossed || !back)
				strut(b, at(k, i), at(k + 1u, i + 1), r * 0.65f);
			if (crossed || back)
				strut(b, at(k + 1u, i), at(k, i + 1), r * 0.65f);
		}
}
// Steps between two strings, with a rail on both sides. from, to: the middle of the first and the last step.
void stairs(Builder &b, V3 from, V3 to, V3 right, float w, int n, Tint iron, Tint tread)
{
	b.tint = iron;
	for (float s : { -0.5f, 0.5f })
	{
		const V3 off = right * (w * s);
		b.block({ { from + off - right * 0.2f - kUp * 0.9f, from + off + right * 0.2f - kUp * 0.9f, from + off + right * 0.2f + kUp * 0.5f, from + off - right * 0.2f + kUp * 0.5f }, { to + off - right * 0.2f - kUp * 0.9f, to + off + right * 0.2f - kUp * 0.9f, to + off + right * 0.2f + kUp * 0.5f, to + off - right * 0.2f + kUp * 0.5f } });
		strut(b, from + off + kUp * 3.6f, to + off + kUp * 3.6f, 0.2f);
		for (int i = 0; i <= 4; ++i)
		{
			const V3 p = mixed(from, to, 0.25f * static_cast<float>(i)) + off;
			strut(b, p, p + kUp * 3.7f, 0.16f);
		}
	}
	const std::vector<Stamp> was = b.stamps;
	b.stamps.clear();
	for (int i = 0; i < n; ++i)
		b.stamps.push_back({ b.part, (to - from) * (static_cast<float>(i) / static_cast<float>(n - 1)) });
	b.tint = tread;
	const V3 way = unit(V3{ to.x - from.x, to.y - from.y, 0.0f });
	b.plaque(from - kUp * 0.1f, way, cross(kUp, way), 1.25f, w - 0.4f, 0.28f);
	b.stamps = was;
}
void hose(Builder &b, const Ring &way, Tint skin, float r = 0.28f)
{
	b.tint = skin;
	Ring round; // its corners smoothed once
	round.push_back(way.front());
	for (size_t i = 0; i + 1u < way.size(); ++i)
	{
		round.push_back(mixed(way[i], way[i + 1u], 0.25f));
		round.push_back(mixed(way[i], way[i + 1u], 0.75f));
	}
	round.push_back(way.back());
	for (size_t i = 0; i + 1u < round.size(); ++i)
		b.turned(round[i], round[i + 1u], { { 0.0f, r }, { 1.0f, r } }, 5, false);
}
void rocketPad(Builder &b)
{
	const Tint beige = { 0.60f, 0.55f, 0.46f, 0.9f, 0.0f, Concrete }, deck = { 0.40f, 0.355f, 0.285f, 0.92f, 0.0f, Ground }, brick = { 0.36f, 0.265f, 0.225f, 0.9f, 0.0f, Brick, 0.44f, 0.41f, 0.36f }, black = { 0.105f, 0.105f, 0.11f, 0.6f, 0.2f }, white = { 0.72f, 0.73f, 0.74f, 0.5f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.2f };
	const Tint silver = { 0.55f, 0.56f, 0.56f, 0.5f, 0.4f }, cabinet = { 0.37f, 0.43f, 0.375f, 0.55f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.25f };
	const V3 mid = { 7.3f, 0.3f, 0.0f };
	begin(b);
	b.metre = 0.2f;
	b.plates = 2.4f;
	b.on("PAD", "LAUNCHPAD");
	b.tint = brick;
	b.loft({ rectAt(-31.6f, 32.4f, -32.0f, 32.0f, 41.8f), rectAt(-31.6f, 32.4f, -32.0f, 32.0f, 47.2f) }, true, false);
	b.tint = beige;
	const Rings lip = { rectAt(-34.8f, 35.0f, -34.8f, 34.8f, 47.0f), rectAt(-34.8f, 35.0f, -34.8f, 34.8f, 51.4f), rectAt(-34.4f, 34.6f, -34.4f, 34.4f, 51.9f), rectAt(-30.4f, 30.6f, -30.4f, 30.4f, 51.9f), rectAt(-30.0f, 30.2f, -30.0f, 30.0f, 49.5f) };
	b.loft(lip, true, false);
	b.tint = deck;
	++b.shape;
	b.face(rectAt(-30.0f, 30.2f, -30.0f, 30.0f, 49.5f));
	b.tint = beige;
	for (float y : { -29.0f, 29.0f }) // two legs; the other side stands on the hill
	{
		b.block({ rectAt(22.0f, 32.0f, y - 5.2f, y + 5.2f, 0.0f), rectAt(22.4f, 31.6f, y - 4.7f, y + 4.7f, 2.0f), rectAt(22.4f, 31.6f, y - 4.7f, y + 4.7f, 38.0f), rectAt(20.6f, 32.0f, y - 5.6f, y + 5.6f, 42.0f) });
		b.tint = black;
		const float s = y > 0.0f ? -1.0f : 1.0f; // braces from it to the slab
		cage(b, { { 24.0f, y + s * 4.6f, 30.0f }, { 24.0f, y + s * 4.6f, 41.6f } }, { { 24.0f, y + s * 16.0f, 40.4f }, { 24.0f, y + s * 16.0f, 41.8f } }, 3, 0.45f);
		cage(b, { { 30.0f, y + s * 4.6f, 30.0f }, { 30.0f, y + s * 4.6f, 41.6f } }, { { 30.0f, y + s * 16.0f, 40.4f }, { 30.0f, y + s * 16.0f, 41.8f } }, 3, 0.45f);
		b.tint = beige;
	}
	b.tint = kDarkLine; // scorched where the fire goes
	b.turned(mid + kUp * 49.45f, mid + kUp * 49.62f, { { 0.0f, 15.5f }, { 1.0f, 15.2f } }, 28);
	b.tint = kYellowLine;
	circle(b, mid.x, mid.y, 17.6f, 0.8f, 49.6f, 32);
	for (float s : { -1.0f, 1.0f })
		hatching(b, -29.0f, 29.2f, s * 27.6f - 1.0f, s * 27.6f + 1.0f, 49.6f, 0.8f);
	b.tint = kGunmetal;
	b.turned(mid + kUp * 49.5f, mid + kUp * 50.4f, { { 0.0f, 12.2f }, { 1.0f, 11.6f }, { 1.0f, 10.4f }, { 0.2f, 10.2f } }, 24, false);
	b.tint = kBore;
	b.turned(mid + kUp * 49.6f, mid + kUp * 49.72f, { { 0.0f, 10.4f }, { 1.0f, 10.4f } }, 24);
	b.tint = kHazard;
	for (int i = 0; i < 6; ++i) // what holds the rocket down
	{
		const float a = 1.0471976f * static_cast<float>(i);
		const V3 out = { std::cos(a), std::sin(a), 0.0f };
		b.plaque(mid + out * 10.5f + kUp * 51.0f, { -out.y, out.x, 0.0f }, kUp, { { -1.0f, -1.3f }, { 1.0f, -1.3f }, { 0.6f, 1.7f }, { -0.6f, 1.7f } }, 1.4f, 0.12f);
	}
	for (float s : { 1.0f, -1.0f }) // two pairs of cabinets with their hoses
	{
		for (float y : { 17.7f, 25.3f })
		{
			b.tint = cabinet;
			b.box(-18.6f, -11.8f, s * y - 1.95f, s * y + 1.95f, 49.5f, 56.2f, 0.15f);
			b.box(-18.9f, -11.5f, s * y - 2.15f, s * y + 2.15f, 56.1f, 56.6f, 0.1f);
			b.tint = kGunmetal;
			b.louvre({ -11.8f, s * y, 53.9f }, kOnFront, kUp, 2.6f, 2.6f, 4, 0.14f);
			b.plaque({ -15.2f, s * y + 1.95f, 52.8f }, kOnLeft, kUp, 0.15f, 5.4f, 0.12f);
			b.plaque({ -15.2f, s * y - 1.95f, 52.8f }, kFore, kUp, 0.15f, 5.4f, 0.12f);
			b.tint = kHazard;
			b.plaque({ -11.8f, s * y, 51.0f }, kOnFront, kUp, 1.6f, 1.2f, 0.12f);
		}
		const float z = 49.8f;
		hose(b, { { -11.8f, s * 25.6f, 51.0f }, { -9.4f, s * 26.0f, z }, { -3.0f, s * 28.6f, z }, { 3.4f, s * 27.6f, z }, { 5.0f, s * 23.0f, z }, { 2.6f, s * 17.0f, z }, { 3.0f, s * 11.0f, z } }, kSealRed);
		hose(b, { { -11.8f, s * 24.8f, 51.4f }, { -8.6f, s * 24.6f, z }, { -3.4f, s * 27.6f, z }, { 2.2f, s * 26.2f, z }, { 3.8f, s * 22.6f, z + 0.3f }, { 1.6f, s * 15.0f, z }, { 1.4f, s * 11.6f, z } }, { 0.10f, 0.13f, 0.52f, 0.6f });
		hose(b, { { -11.8f, s * 17.6f, 51.4f }, { -8.4f, s * 14.8f, z }, { -2.0f, s * 14.6f, z }, { 2.6f, s * 15.6f, z + 0.3f }, { 5.2f, s * 12.0f, z } }, kSealRed);
		hose(b, { { -11.8f, s * 18.4f, 51.0f }, { -10.0f, s * 13.8f, z }, { -4.2f, s * 13.0f, z }, { 1.0f, s * 16.6f, z + 0.3f }, { 5.6f, s * 14.6f, z } }, { 0.10f, 0.13f, 0.52f, 0.6f });
	}
	// Rails round its edge, with a gap for the stairs.
	b.on("RAILS", "LADDER01");
	b.tint = black;
	auto fenced = [&](V3 from, V3 to, int n) {
		for (float z : { 1.6f, 3.4f })
			strut(b, from + kUp * z, to + kUp * z, 0.24f);
		for (int i = 0; i <= n; ++i)
		{
			const V3 p = mixed(from, to, static_cast<float>(i) / static_cast<float>(n));
			strut(b, p - kUp * 0.4f, p + kUp * 3.5f, 0.28f);
		}
	};
	fenced({ -33.6f, -33.4f, 51.9f }, { 33.6f, -33.4f, 51.9f }, 7);
	fenced({ 33.6f, -33.4f, 51.9f }, { 33.6f, 33.6f, 51.9f }, 7);
	fenced({ 33.6f, 33.6f, 51.9f }, { 16.2f, 33.6f, 51.9f }, 2);
	fenced({ 9.2f, 33.6f, 51.9f }, { -33.6f, 33.6f, 51.9f }, 5);
	fenced({ -33.6f, 33.6f, 51.9f }, { -33.6f, -33.4f, 51.9f }, 7);
	// Three towers round the rocket, each with its share of the platforms; they fall back when it goes.
	struct Arm { const char *tower, *stay; float turn; };
	for (const Arm &arm : { Arm{ "LADDER04", "GANTRY01", 180.0f }, Arm{ "LADDER02", "GANTRY02", 60.0f }, Arm{ "LADDER03", "GANTRY03", -60.0f } })
	{
		b.on(arm.tower, arm.tower);
		b.aim(mid, 0.0f, arm.turn);
		b.tint = white;
		for (float y : { -4.6f, 4.6f })
			b.rod({ 13.6f, y, 49.5f }, { 13.6f, y, 151.0f }, 0.75f, 8);
		b.tint = kGunmetal;
		for (float y : { -4.6f, 4.6f })
			b.box(12.4f, 14.8f, y - 1.2f, y + 1.2f, 49.5f, 50.6f, 0.12f);
		b.tint = black;
		cage(b, { { 13.5f, -4.1f, 51.0f }, { 13.5f, 4.1f, 51.0f } }, { { 13.5f, -4.1f, 150.5f }, { 13.5f, 4.1f, 150.5f } }, 11, 0.42f, true);
		for (float z : { 113.4f, 145.6f })
		{
			b.tint = kDarkTin;
			for (float s : { 1.0f, -1.0f })
				b.plate({ { 5.2f, 0.0f }, { 13.6f, 0.0f }, { 13.6f, s * 4.6f }, { 6.0f, s * 10.3f }, { 2.7f, s * 4.7f } }, z - 0.5f, z, 0.0f);
			b.tint = black;
			for (float s : { 1.0f, -1.0f })
			{
				cage(b, { { 13.6f, s * 4.6f, z - 0.4f }, { 13.6f, s * 4.6f, z - 5.4f } }, { { 6.0f, s * 10.3f, z - 0.4f }, { 6.0f, s * 10.3f, z - 5.4f } }, 3, 0.34f);
				strut(b, { 13.6f, s * 4.6f, z + 3.2f }, { 6.0f, s * 10.3f, z + 3.2f }, 0.18f);
				strut(b, { 6.0f, s * 10.3f, z - 0.4f }, { 6.0f, s * 10.3f, z + 3.3f }, 0.18f);
				strut(b, { 3.0f, s * 5.1f, z - 0.7f }, { 6.0f, s * 10.3f, z - 0.7f }, 0.3f);
			}
			b.tint = kHazard;
			for (float s : { 1.0f, -1.0f })
				b.plaque({ 5.7f, s * 2.2f, z - 0.1f }, unit({ -0.5f, s * 1.0f, 0.0f }), unit({ 1.0f, s * 0.5f, 0.0f }), 4.2f, 0.7f, 0.14f);
		}
		if (arm.turn == 60.0f) // the way up
		{
			b.tint = silver;
			for (float y : { 5.6f, 8.0f })
				strut(b, { 10.4f, y, 49.6f }, { 10.4f, y, 117.4f }, 0.24f);
			b.stamps.clear();
			for (int i = 0; i < 22; ++i)
				b.stamps.push_back({ b.part, { 0.0f, 0.0f, 3.0f * static_cast<float>(i) } });
			strut(b, { 10.4f, 5.6f, 51.4f }, { 10.4f, 8.0f, 51.4f }, 0.2f);
		}
		b.on(arm.stay, arm.stay);
		b.aim(mid, 0.0f, arm.turn);
		b.tint = black;
		const float out = arm.turn == 180.0f ? 33.4f : 26.4f, up = arm.turn == 180.0f ? 89.4f : 81.2f, w = arm.turn == 180.0f ? 7.0f : 5.6f;
		cage(b, { { out, w, 49.7f }, { out, -w, 49.7f }, { out - 7.0f, 0.0f, 49.7f } }, { { 14.4f, 4.4f, up }, { 14.4f, -4.4f, up }, { 14.4f, 0.0f, up - 9.0f } }, 5, 0.42f);
		b.tint = kGunmetal;
		for (float y : { -w, w })
			b.box(out - 1.3f, out + 1.3f, y - 1.3f, y + 1.3f, 49.5f, 50.3f, 0.1f);
	}
	// The stairs up to it.
	b.on("STAIRS", "OBJECT03");
	b.use(silver);
	stairs(b, { 12.6f, 35.4f, 51.0f }, { 12.6f, 51.4f, 29.2f }, kFore, 5.6f, 16, silver, kTin);
	stairs(b, { 27.8f, 56.2f, 28.2f }, { 27.8f, 75.4f, 0.6f }, kFore, 5.6f, 20, silver, kTin);
	b.tint = kTin;
	b.box(9.8f, 30.8f, 51.4f, 56.4f, 28.2f, 28.8f, 0.0f);
	b.tint = silver;
	auto rail = [&](V3 from, V3 to) {
		for (float z : { 2.0f, 3.8f })
			strut(b, from + kUp * z, to + kUp * z, 0.18f);
		for (int i = 0; i <= 3; ++i)
			strut(b, mixed(from, to, static_cast<float>(i) / 3.0f), mixed(from, to, static_cast<float>(i) / 3.0f) + kUp * 3.9f, 0.18f);
	};
	rail({ 9.9f, 56.3f, 28.8f }, { 25.0f, 56.3f, 28.8f });
	rail({ 15.4f, 51.5f, 28.8f }, { 30.7f, 51.5f, 28.8f });
	rail({ 9.9f, 51.5f, 28.8f }, { 9.9f, 56.3f, 28.8f });
	rail({ 30.7f, 51.5f, 28.8f }, { 30.7f, 56.3f, 28.8f });
	b.tint = white;
	for (P2 p : { P2{ 10.4f, 55.8f }, P2{ 30.2f, 51.9f } })
		b.rod({ p.x, p.y, 0.0f }, { p.x, p.y, 28.4f }, 0.42f, 8);
	b.on("ROCKET", "ROCKET");
	stand(b, mid + kUp * 49.6f, kUp, kFore);
	rocketHull(b, kColdRocket);
}

// A building crane that has a golden fist with its rifle on the hook, column and all.
void craneWithStatue(Builder &b)
{
	const Tint teal = { 0.235f, 0.37f, 0.38f, 0.55f, 0.15f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f }, blue = { 0.105f, 0.26f, 0.35f, 0.6f, 0.05f, Wall }, box = { 0.50f, 0.47f, 0.37f, 0.5f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.25f }, cable = { 0.05f, 0.05f, 0.05f, 0.7f };
	const Tint stone = { 0.62f, 0.54f, 0.36f, 0.9f, 0.0f, Smooth, 0.52f, 0.42f, 0.25f, 0.8f }, foot = { 0.54f, 0.38f, 0.19f, 0.92f, 0.0f, Smooth, 0.44f, 0.30f, 0.15f, 0.7f }, gold = { 0.80f, 0.55f, 0.13f, 0.34f, 0.45f };
	const V3 along = { 0.196f, 0.9806f, 0.0f }, over = { 0.9806f, -0.196f, 0.0f }; // the jib's way, and across it
	begin(b);
	b.on("BASE", "BOX09");
	b.tint = blue;
	b.box(37.9f, 54.1f, -7.9f, 11.6f, 0.0f, 3.9f, 0.1f);
	b.tint = { 0.13f, 0.30f, 0.39f, 0.6f, 0.05f, Boards };
	b.box(37.7f, 54.3f, -8.1f, 11.8f, 3.8f, 4.3f, 0.08f);
	b.tint = kGunmetal;
	for (float x : { 38.9f, 53.1f })
		for (float y : { -7.0f, 10.7f })
			b.turned({ x, y, 4.2f }, { x, y, 4.9f }, { { 0.0f, 0.7f }, { 0.5f, 0.7f }, { 0.55f, 0.35f }, { 1.0f, 0.35f } }, 8);
	b.on("RING", "CYLINDER01");
	b.tint = { 0.36f, 0.35f, 0.36f, 0.7f, 0.2f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f };
	b.plate(around(46.8f, 1.55f, 6.1f, 8), 4.3f, 6.2f, 0.12f);
	b.tint = kWhiteTin;
	b.turned({ 46.8f, 1.55f, 6.0f }, { 46.8f, 1.55f, 7.0f }, { { 0.0f, 5.8f }, { 0.6f, 5.8f }, { 0.7f, 5.4f }, { 1.0f, 5.3f } }, 24);
	b.tint = kGunmetal;
	for (int i = 0; i < 12; ++i)
	{
		const float a = 0.5235988f * static_cast<float>(i);
		b.turned({ 46.8f + 4.8f * std::cos(a), 1.55f + 4.8f * std::sin(a), 6.9f }, { 46.8f + 4.8f * std::cos(a), 1.55f + 4.8f * std::sin(a), 7.2f }, { { 0.0f, 0.26f }, { 1.0f, 0.22f } }, 6);
	}
	b.on("ENGINE", "BOX70");
	b.tint = box;
	b.box(43.3f, 49.9f, 6.3f, 11.9f, 4.0f, 12.6f, 0.15f);
	b.tint = kTrim;
	b.box(43.0f, 50.2f, 6.0f, 12.2f, 12.4f, 13.1f, 0.12f);
	b.tint = kGrille;
	b.louvre({ 48.2f, 11.9f, 8.4f }, kOnLeft, kUp, 2.2f, 7.0f, 9, 0.15f);
	b.louvre({ 49.9f, 8.0f, 8.4f }, kOnFront, kUp, 2.0f, 7.0f, 9, 0.15f);
	b.tint = kDoor;
	b.plaque({ 45.0f, 11.9f, 8.0f }, kOnLeft, kUp, 2.4f, 6.8f, 0.14f, 0.04f);
	b.tint = kGunmetal;
	b.turned({ 44.8f, 7.6f, 13.0f }, { 44.8f, 7.6f, 15.2f }, { { 0.0f, 0.42f }, { 1.0f, 0.42f } }, 8);
	auto square = [&](V3 at, float half) { return Ring{ at - over * half - along * half, at + over * half - along * half, at + over * half + along * half, at - over * half + along * half }; };
	b.on("FOOT", "BOX07");
	b.tint = teal;
	cage(b, square({ 48.0f, 1.45f, 6.6f }, 3.4f), square({ 48.0f, 1.45f, 20.8f }, 3.4f), 3, 0.34f, true);
	b.on("TOWER", "BOX03");
	b.tint = teal;
	cage(b, square({ 46.25f, 0.55f, 6.6f }, 2.25f), square({ 46.25f, 0.55f, 70.6f }, 2.25f), 14, 0.30f);
	cage(b, square({ 46.25f, 0.55f, 70.6f }, 2.25f), square({ 46.25f, 0.55f, 72.7f }, 0.5f), 1, 0.30f);
	const V3 cab = V3{ 46.25f, 0.55f, 0.0f } + along * 4.2f; // where the driver sits
	b.tint = { 0.60f, 0.55f, 0.40f, 0.5f, 0.05f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.2f };
	auto room = [&](float z, float half) { Ring r = square(cab, half); for (V3 &p : r) p.z = z; return r; };
	b.block({ room(48.0f, 1.7f), room(49.0f, 1.9f), room(52.8f, 1.9f), room(53.2f, 1.6f) });
	b.tint = kCanopy;
	for (V3 out : { along, over, over * -1.0f })
		b.plaque(cab + out * 1.88f + kUp * 51.2f, cross(kUp, out), kUp, 3.0f, 2.2f, 0.1f);
	b.on("JIB", "BOX64");
	b.tint = teal;
	auto jib = [&](float t) { const V3 m = V3{ 49.45f, 12.05f, 0.0f } + along * t; return Ring{ m - over * 2.6f + kUp * 60.4f, m + over * 2.6f + kUp * 60.4f, m + kUp * 55.5f }; };
	cage(b, jib(-36.3f), jib(36.3f), 14, 0.30f);
	b.tint = kGunmetal;
	const V3 tail = V3{ 49.45f, 12.05f, 0.0f } + along * -32.0f; // its counterweights
	for (float s : { -2.4f, 0.0f, 2.4f })
	{
		const V3 m = tail + along * s;
		b.block({ { m - over * 1.9f - along * 0.95f + kUp * 56.4f, m + over * 1.9f - along * 0.95f + kUp * 56.4f, m + over * 1.9f + along * 0.95f + kUp * 56.4f, m - over * 1.9f + along * 0.95f + kUp * 56.4f }, { m - over * 1.9f - along * 0.95f + kUp * 60.0f, m + over * 1.9f - along * 0.95f + kUp * 60.0f, m + over * 1.9f + along * 0.95f + kUp * 60.0f, m - over * 1.9f + along * 0.95f + kUp * 60.0f } });
	}
	b.on("STAY", "BOX65");
	b.tint = cable;
	b.turned({ 46.9f, 2.4f, 72.5f }, { 56.5f, 46.6f, 60.7f }, { { 0.0f, 0.2f }, { 1.0f, 0.2f } }, 5, false);
	b.on("CABLE", "BOX66");
	b.tint = cable;
	b.turned({ 52.2f, 46.7f, 72.2f }, { 58.5f, 47.6f, 47.9f }, { { 0.0f, 0.2f }, { 1.0f, 0.2f } }, 5, false);
	b.on("HOOK", "BOX14");
	b.tint = kBlack;
	b.turned({ 58.3f, 47.6f, 48.6f }, { 59.0f, 47.6f, 46.4f }, { { 0.0f, 0.3f }, { 0.12f, 0.8f }, { 0.85f, 0.8f }, { 1.0f, 0.4f } }, 8);
	hose(b, { { 59.0f, 47.6f, 46.4f }, { 59.2f, 47.6f, 45.3f }, { 60.2f, 47.6f, 45.2f }, { 60.9f, 47.6f, 46.0f }, { 60.8f, 47.6f, 46.8f } }, kBlack, 0.3f);
	// The column, leaning as it hangs.
	b.on("COLUMN", "COLUMN");
	const V3 low = { 68.9f, 43.5f, 19.2f }, high = { 62.7f, 45.6f, 39.8f };
	stand(b, low, unit(high - low), kLeft);
	const float tall = std::sqrt(dot(high - low, high - low));
	b.tint = foot;
	b.turned({ 0.0f, 0.0f, 0.0f }, { 3.9f, 0.0f, 0.0f }, { { 0.0f, 5.0f }, { 0.05f, 5.4f }, { 0.36f, 5.4f }, { 0.40f, 4.7f }, { 0.64f, 4.6f }, { 0.68f, 4.0f }, { 0.9f, 3.8f }, { 1.0f, 3.2f } }, 24);
	b.tint = stone;
	b.turned({ 3.6f, 0.0f, 0.0f }, { tall, 0.0f, 0.0f }, { { 0.0f, 3.1f }, { 0.06f, 2.85f }, { 0.29f, 2.8f }, { 0.295f, 2.65f }, { 0.305f, 2.65f }, { 0.31f, 2.78f }, { 0.52f, 2.74f }, { 0.525f, 2.6f }, { 0.535f, 2.6f }, { 0.54f, 2.72f }, { 0.78f, 2.65f }, { 0.80f, 3.0f }, { 0.84f, 3.15f }, { 0.89f, 3.15f }, { 0.90f, 2.3f }, { 0.985f, 2.0f }, { 1.0f, 1.6f } }, 24);
	b.tint = foot;
	for (int i = 0; i < 16; ++i) // grooves down it
	{
		const float a = 0.39269908f * static_cast<float>(i), c = std::cos(a), s = std::sin(a);
		b.plaque({ 10.2f, 2.70f * c, 2.70f * s }, { 0.0f, -s, c }, kFore, 0.25f, 3.0f, 0.12f);
	}
	for (float s : { 1.0f, -1.0f })
		crest(b, { 14.8f, s * 2.66f, 0.0f }, { 0.0f, 0.0f, s }, kFore, 1.9f, kCrestBrown);
	// The fist and the rifle.
	b.on("FIST", "HAND01");
	b.tint = gold;
	const V3 wrist = { 62.4f, 45.6f, 39.9f }, fist = { 61.1f, 45.45f, 46.3f };
	b.turned(wrist, fist, { { 0.0f, 1.45f }, { 0.12f, 1.4f }, { 0.45f, 1.0f }, { 0.7f, 0.8f }, { 0.85f, 1.05f }, { 1.0f, 1.1f } }, 12);
	const V3 butt = { 58.95f, 53.0f, 41.8f }, muzzle = { 62.3f, 37.6f, 52.3f }, line = unit(muzzle - butt);
	stand(b, fist + unit(fist - wrist) * 0.7f, line, unit(cross(unit(fist - wrist), line)));
	b.box(-1.1f, 1.1f, -1.1f, 1.1f, -1.2f, 0.9f, 0.35f);
	for (int i = 0; i < 4; ++i)
		b.turned({ -0.9f + 0.6f * static_cast<float>(i), -0.9f, 0.75f }, { -0.9f + 0.6f * static_cast<float>(i), 1.25f, 0.35f }, { { 0.0f, 0.26f }, { 0.2f, 0.36f }, { 0.8f, 0.36f }, { 1.0f, 0.2f } }, 7);
	b.turned({ 1.2f, -1.0f, -0.4f }, { 0.2f, -0.4f, 1.1f }, { { 0.0f, 0.4f }, { 0.7f, 0.36f }, { 1.0f, 0.15f } }, 7);
	b.slab({ { -2.4f, -0.55f }, { 3.0f, -0.5f }, { 3.0f, 0.5f }, { -2.4f, 0.65f } }, -0.42f, 0.42f, 0.1f); // the housing
	b.slab({ { -8.0f, -1.7f }, { -7.6f, 0.1f }, { -2.3f, 0.5f }, { -2.3f, -0.35f }, { -4.6f, -0.55f } }, -0.36f, 0.36f, 0.1f); // the butt
	b.slab({ { 3.0f, -0.5f }, { 6.2f, -0.35f }, { 6.2f, 0.4f }, { 3.0f, 0.5f } }, -0.5f, 0.5f, 0.12f);
	b.turned({ 6.0f, 0.0f, 0.05f }, { 11.0f, 0.0f, 0.05f }, { { 0.0f, 0.24f }, { 0.8f, 0.22f }, { 0.82f, 0.34f }, { 1.0f, 0.3f } }, 8);
	b.box(9.6f, 9.9f, -0.12f, 0.12f, 0.2f, 1.0f);
	b.slab({ { 2.4f, -0.4f }, { 1.3f, -0.4f }, { 1.6f, -2.0f }, { 2.7f, -3.5f }, { 3.6f, -3.0f }, { 2.7f, -1.8f } }, -0.3f, 0.3f, 0.08f); // its bent magazine
	b.slab({ { -2.0f, -0.4f }, { -2.9f, -2.0f }, { -2.2f, -2.2f }, { -1.3f, -0.4f } }, -0.3f, 0.3f, 0.06f);
}

// ---- A block of flats ---------------------------------------------------------------------------------------

void flats(Builder &b)
{
	const Tint plaster = { 0.63f, 0.57f, 0.435f, 0.88f, 0.0f, Plaster }, trim = { 0.70f, 0.665f, 0.55f, 0.85f, 0.0f, Smooth }, cornice = { 0.255f, 0.165f, 0.115f, 0.8f, 0.0f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.2f }, tin = { 0.55f, 0.56f, 0.57f, 0.42f, 0.35f, Sheet }, door = { 0.62f, 0.62f, 0.58f, 0.6f, 0.0f, Smooth };
	const float x0 = -20.5f, x1 = 17.9f, y0 = -29.7f, y1 = 30.4f, roof = 65.0f;
	begin(b);
	b.gives(12.0f, 24.0f, 14.0f);
	b.gives(-14.0f, -20.0f, 11.0f);
	b.on("BODY");
	const Line plan = rect(x0, x1, y0, y1);
	walled(b, plan, 0.0f, 67.6f, plaster, { 0.20f, 0.21f, 0.195f, 0.95f, 0.0f, Deck }, trim, 2.6f, 1.6f);
	b.tint = kBlackFrame;
	b.loft({ flat(grown(plan, 0.35f), 65.9f), flat(grown(plan, 0.35f), 66.7f) }, false, false);
	b.tint = kDirtyConcrete;
	b.loft({ flat(grown(plan, 0.6f), 0.0f), flat(grown(plan, 0.45f), 2.0f), flat(grown(plan, 0.05f), 2.4f) }, false, false);
	b.tint = cornice;
	b.loft({ flat(grown(plan, 0.05f), 17.6f), flat(grown(plan, 1.0f), 18.4f), flat(grown(plan, 1.1f), 19.6f), flat(grown(plan, 0.05f), 20.2f) }, false, false);
	// The long sides are the same turned about; so are the short ones, each with a door.
	const Pane tall = { 4.0f, 7.4f, 0, 1, kBlackFrame, { 0.17f, 0.165f, 0.135f, 0.12f }, 0.6f }, small = { 3.0f, 3.9f, 0, 1, kBlackFrame, { 0.17f, 0.165f, 0.135f, 0.12f }, 0.6f };
	const Tint blind = { 0.54f, 0.475f, 0.34f, 0.85f };
	for (Facing f : { Front, Back })
	{
		const WallSide s = sideOf(f, x0, x1, y0, y1);
		const Spots high = { { 7.6f, 57.0f }, { 38.4f, 57.0f }, { 7.6f, 43.0f }, { 38.4f, 43.0f }, { 10.8f, 28.0f }, { 25.2f, 28.0f }, { 38.4f, 28.0f }, { 51.6f, 28.0f }, { 13.2f, 10.6f }, { 38.4f, 10.6f } }, low = { { 51.6f, 58.4f }, { 51.6f, 44.2f }, { 51.6f, 11.6f } };
		glaze(b, s, high, tall, 0x2a9u, f == Front ? 0x16bu : 0x2d2u, blind);
		glaze(b, s, low, small, 0x2u, 0x1u, { 0.42f, 0.16f, 0.08f, 0.85f });
		b.use(tin); // rain from the roof
		const V3 box = s.at(24.4f, 63.2f, 1.3f);
		b.box(box.x - 1.2f, box.x + 1.2f, box.y - 2.4f, box.y + 2.4f, box.z, box.z + 2.2f, 0.12f);
		b.tint = kBore;
		b.box(box.x - 0.9f, box.x + 0.9f, box.y - 2.0f, box.y + 2.0f, box.z + 2.15f, box.z + 2.25f);
		b.tint = { 0.62f, 0.62f, 0.58f, 0.6f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f };
		pipe(b, { s.at(24.0f, 63.4f, 0.9f), s.at(22.6f, 61.4f, 0.9f), s.at(18.0f, 59.6f, 0.9f), s.at(18.0f, 21.0f, 0.9f), s.at(18.0f, 19.4f, 1.7f), s.at(18.0f, 17.6f, 0.9f), s.at(18.0f, 1.0f, 0.9f), s.at(17.2f, 0.3f, 2.0f) }, 0.55f, 8);
		b.tint = kGunmetal;
		for (float z : { 8.0f, 30.0f, 42.0f, 54.0f })
			b.plaque(s.at(18.0f, z), s.right, kUp, 1.7f, 0.5f, 1.5f);
	}
	for (Facing f : { Left, Right })
	{
		const WallSide s = sideOf(f, x0, x1, y0, y1);
		glaze(b, s, { { 20.4f, 57.0f }, { 20.4f, 43.0f }, { 6.2f, 28.0f }, { 16.6f, 28.0f }, { 29.0f, 28.0f }, { 5.6f, 10.4f } }, tall, 0x15u, 0xbu, blind);
		glaze(b, s, { { 31.6f, 58.4f }, { 31.6f, 44.2f } }, small, 0x1u, 0x2u, { 0.42f, 0.16f, 0.08f, 0.85f });
		b.use(cornice);
		b.plaque(s.at(21.6f, 7.6f), s.right, kUp, 11.4f, 15.2f, 0.3f);
		b.tint = trim;
		b.plaque(s.at(21.6f, 14.9f), s.right, kUp, 12.6f, 1.5f, 1.4f, 0.15f);
		b.tint = kDirtyConcrete;
		b.plaque(s.at(21.6f, 0.7f), s.right, kUp, 11.0f, 1.4f, 2.6f, 0.1f);
		for (float a : { 18.9f, 24.3f }) // two white leaves, their glass pasted over with paper
		{
			b.tint = door;
			b.plaque(s.at(a, 7.4f, 0.3f), s.right, kUp, 5.0f, 12.0f, 0.3f, 0.08f);
			b.tint = kPane;
			b.plaque(s.at(a, 9.8f, 0.6f), s.right, kUp, 3.2f, 5.2f, 0.06f);
			lit(b, s.at(a, 9.8f, 0.66f), s.right, kUp, 3.0f, 5.0f);
			b.tint = kCream;
			b.plaque(s.at(a - 0.3f, 10.4f, 0.66f), s.right, unit({ 0.0f, 0.0f, 1.0f }), a > 20.0f ? 1.8f : 1.2f, a > 20.0f ? 2.6f : 1.8f, 0.05f);
			b.tint = kGunmetal;
			b.plaque(s.at(a + (a > 20.0f ? -1.9f : 1.9f), 6.6f, 0.6f), s.right, kUp, 0.35f, 1.6f, 0.35f);
		}
		b.tint = kWhiteTin; // the lamp over it
		b.plaque(s.at(21.6f, 16.6f), s.right, kUp, 1.6f, 0.8f, 1.2f, 0.1f);
		lit(b, s.at(21.6f, 16.0f, 0.7f), s.right, s.out(), 1.4f, 1.0f);
	}
	// On the roof: two coolers under pointed lids with their pipes, two low vents.
	for (float y : { 4.0f, 14.6f })
	{
		b.use(tin);
		b.box(-14.0f, -8.0f, y - 3.0f, y + 3.0f, roof + 0.6f, roof + 4.2f, 0.1f);
		b.block({ rectAt(-14.6f, -7.4f, y - 3.6f, y + 3.6f, roof + 4.2f), rectAt(-11.2f, -10.8f, y - 0.2f, y + 0.2f, roof + 6.1f) });
		b.tint = kGunmetal;
		for (float x : { -13.6f, -8.4f })
			b.box(x - 0.3f, x + 0.3f, y - 2.8f, y + 2.8f, roof, roof + 0.6f);
		b.louvre({ -14.0f, y, roof + 2.4f }, kOnBack, kUp, 5.0f, 2.8f, 5, 0.18f);
		b.louvre({ -11.0f, y - 3.0f, roof + 2.4f }, kFore, kUp, 5.0f, 2.8f, 5, 0.18f);
		b.louvre({ -11.0f, y + 3.0f, roof + 2.4f }, kOnLeft, kUp, 5.0f, 2.8f, 5, 0.18f);
		b.tint = trim;
		pipe(b, { { -8.0f, y, roof + 1.6f }, { -3.6f, y, roof + 1.6f }, { -3.6f, y - 1.8f, roof + 0.7f }, { 5.0f, y - 1.8f, roof + 0.7f }, { 9.0f, y - 4.4f, roof + 0.7f }, { 16.6f, y - 4.4f, roof + 0.7f } }, 0.42f, 6);
	}
	for (P2 p : { P2{ 8.2f, -19.6f }, P2{ -10.6f, -18.6f } })
	{
		b.use(tin);
		b.block({ rectAt(p.x - 3.6f, p.x + 3.6f, p.y - 3.4f, p.y + 3.4f, roof), rectAt(p.x - 2.6f, p.x + 2.6f, p.y - 2.4f, p.y + 2.4f, roof + 2.8f) }, false);
		b.tint = kGrille;
		b.plaque({ p.x, p.y, roof + 2.8f }, kFore, kLeft, 3.8f, 3.4f, 0.12f);
		b.tint = tin;
		b.box(p.x - 0.4f, p.x + 0.4f, p.y - 2.2f, p.y + 2.2f, roof + 2.8f, roof + 3.4f, 0.06f);
	}
	b.tint = tin;
	aerial(b, { 11.0f, 24.0f, roof }, 6.0f);
	b.tint = trim; // the way up to the roof
	b.box(7.0f, 12.0f, -1.0f, 5.0f, roof, roof + 1.4f, 0.1f);
	b.tint = kGreyCase;
	b.box(7.3f, 11.7f, -0.7f, 4.7f, roof + 1.4f, roof + 1.8f, 0.08f);
}

// ---- The state office, held by the army ------------------------------------------------------------------------

// Windows as high as doors in a stone wall: a lintel, a sill, glass; every third may be lit.
void slits(Builder &b, const WallSide &s, const Spots &at, float w, float h)
{
	const V3 o = s.at(at[0].x, at[0].y);
	put(b, s, at);
	b.tint = { 0.24f, 0.235f, 0.22f, 0.85f, 0.0f, Smooth };
	b.plaque(o + kUp * (h * 0.5f + 0.35f), s.right, kUp, w + 1.3f, 0.75f, 0.45f);
	b.tint = { 0.60f, 0.58f, 0.53f, 0.85f, 0.0f, Smooth };
	b.plaque(o - kUp * (h * 0.5f + 0.25f), s.right, kUp, w + 0.9f, 0.5f, 0.5f);
	b.tint = { 0.12f, 0.215f, 0.29f, 0.10f };
	sheet(b, s.at(at[0].x, at[0].y, 0.08f), s.right, kUp, w, h);
	put(b, s, at, 0x92492492u);
	if (!b.stamps.empty())
		lit(b, s.at(at[0].x, at[0].y, 0.1f), s.right, kUp, w * 0.95f, h * 0.95f);
	b.use(b.tint);
}
struct Block { float x0, x1, y0, y1, top; };
void stoneBlock(Builder &b, const Block &k, const std::vector<float> &courses, bool quoins)
{
	const Tint stone = { 0.525f, 0.505f, 0.465f, 0.88f, 0.0f, Stone, 0.31f, 0.295f, 0.265f }, pale = { 0.66f, 0.645f, 0.60f, 0.85f, 0.0f, Concrete }, dark = { 0.30f, 0.29f, 0.27f, 0.85f, 0.0f, Smooth };
	const Line plan = rect(k.x0, k.x1, k.y0, k.y1);
	walled(b, plan, 0.0f, k.top, stone, kGreyRoof, pale, 1.8f, 2.0f);
	b.tint = dark; // a cornice on small brackets
	b.loft({ flat(grown(plan, 0.05f), k.top - 3.6f), flat(grown(plan, 0.7f), k.top - 3.0f), flat(grown(plan, 0.7f), k.top - 2.5f), flat(grown(plan, 0.05f), k.top - 2.4f) }, false, false);
	b.tint = pale;
	b.loft({ flat(grown(plan, 0.1f), k.top - 1.7f), flat(grown(plan, 1.0f), k.top - 1.1f), flat(grown(plan, 1.0f), k.top - 0.7f) }, false, false);
	b.tint = dark;
	for (float z : courses)
		b.loft({ flat(grown(plan, 0.02f), z - 0.3f), flat(grown(plan, 0.4f), z), flat(grown(plan, 0.02f), z + 0.5f) }, false, false);
	b.tint = kDirtyConcrete;
	b.loft({ flat(grown(plan, 0.7f), 0.0f), flat(grown(plan, 0.6f), 1.8f), flat(grown(plan, 0.02f), 2.3f) }, false, false);
	if (!quoins)
		return;
	b.stamps.clear();
	const bool left = k.y1 + k.y0 > 0.0f; // the corners seen from outside first: there the shade is taken
	for (float y : { left ? k.y1 : k.y0, left ? k.y0 : k.y1 })
		for (float x : { k.x0, k.x1 })
			for (int i = 0; i < 8; ++i)
				if (4.0f + 4.8f * static_cast<float>(i) < k.top - 4.5f)
					b.stamps.push_back({ b.part, { x, y, 4.8f * static_cast<float>(i) } });
	b.tint = pale;
	b.box(-1.7f, 1.7f, -1.0f, 1.0f, 2.4f, 4.5f);
	b.box(-1.0f, 1.0f, -1.7f, 1.7f, 4.8f, 6.9f);
	b.use(pale);
}
// Bunting hung along a wall: half rounds of blue, white and red.
void swags(Builder &b, V3 from, V3 right, float w, int n, float z)
{
	const V3 out = unit(cross(right, kUp));
	const float r = w * 0.5f, deep = std::min(r * 0.95f, 4.4f);
	b.stamps.clear();
	for (int i = 0; i < n; ++i)
		b.stamps.push_back({ b.part, right * (w * static_cast<float>(i)) });
	const V3 c = from + right * r;
	auto at = [&](float k, int i) { const float a = 3.14159265f + 0.3926991f * static_cast<float>(i); return V3{ c.x, c.y, z } + right * (std::cos(a) * r * k) + kUp * (std::sin(a) * deep * k) + out * (0.35f * (1.0f - k)); };
	const Tint colors[3] = { { 0.075f, 0.13f, 0.50f, 0.9f }, { 0.80f, 0.80f, 0.77f, 0.9f }, { 0.58f, 0.045f, 0.05f, 0.9f } };
	const float rings[4] = { 0.0f, 0.42f, 0.70f, 1.0f };
	for (int k = 0; k < 3; ++k)
	{
		b.tint = colors[k];
		++b.shape;
		for (int i = 0; i < 8; ++i)
			b.face(k ? Ring{ at(rings[k], i), at(rings[k + 1], i), at(rings[k + 1], i + 1), at(rings[k], i + 1) } : Ring{ at(0.0f, i), at(rings[1], i), at(rings[1], i + 1) });
	}
}
// A cloth in the team's colour, piece by piece on the joints that wave it.
void flagCloth(Builder &b, const std::vector<std::pair<const char *, Ring>> &pieces)
{
	for (const auto &p : pieces)
	{
		b.on(p.first, p.first);
		b.tint = kTeam;
		const Ring &r = p.second; // its near edge, its far edge: from below to above
		const V3 n = unit(cross(r[1] - r[0], r[2] - r[0])) * 0.09f;
		b.block({ { r[0] - n, r[0] + n, r[1] + n, r[1] - n }, { r[2] - n, r[2] + n, r[3] + n, r[3] - n } });
	}
}
void heldOffice(Builder &b)
{
	begin(b);
	b.metre = 0.2f;
	b.on("BODY", "BOX01");
	const std::vector<float> courses = { 17.4f, 30.4f };
	const std::vector<float> rows = { 10.0f, 23.4f, 36.4f };
	stoneBlock(b, { -26.0f, 26.0f, -27.4f, 27.4f, 52.0f }, { 17.4f, 40.6f }, false);
	for (float s : { 1.0f, -1.0f })
	{
		auto side = [&](float x0, float x1, float y0, float y1, float top) { return s > 0.0f ? Block{ x0, x1, y0, y1, top } : Block{ x0, x1, -y1, -y0, top }; };
		stoneBlock(b, side(-36.4f, 36.0f, 27.0f, 66.3f, 43.4f), courses, false);
		stoneBlock(b, side(-10.6f, 10.4f, 65.0f, 82.0f, 44.6f), courses, true);
		for (float t : { 1.0f, -1.0f })
			stoneBlock(b, t > 0.0f ? side(36.4f, 51.2f, 54.4f, 82.0f, 46.6f) : side(-51.2f, -36.4f, 54.4f, 82.0f, 46.6f), courses, true);
		b.tint = kTrim; // a ridge along the lower roof
		b.box(-34.2f, 33.8f, s * 54.2f - 0.6f, s * 54.2f + 0.6f, 41.5f, 43.0f, 0.1f);
	}
	auto w = [](float a, float c) { return std::vector<float>{ a, a + 4.4f, c - 4.4f, c }; };
	for (Facing f : { Front, Back }) // its fronts
	{
		for (float s : { 1.0f, -1.0f })
		{
			slits(b, sideOf(f, -51.2f, 51.2f, s > 0.0f ? 54.4f : -82.0f, s > 0.0f ? 82.0f : -54.4f), grid({ 4.6f, 9.6f, 18.0f, 23.0f }, rows), 2.2f, 8.4f);
			slits(b, sideOf(f, -36.4f, 36.0f, s > 0.0f ? 27.4f : -54.4f, s > 0.0f ? 54.4f : -27.4f), grid(w(4.2f, 22.8f), { 23.4f, 36.4f }), 2.2f, 8.4f);
		}
		const WallSide mid = sideOf(f, -26.0f, 26.0f, -27.4f, 27.4f);
		slits(b, mid, grid({ 3.4f, 8.2f, 14.6f, 19.4f, 25.0f, 29.8f, 35.4f, 40.2f, 46.6f, 51.4f }, { 23.4f }), 2.2f, 9.6f);
		slits(b, mid, grid({ 5.8f, 12.0f, 20.0f, 34.8f, 42.8f, 49.0f }, { 36.0f }), 2.2f, 5.6f);
		b.tint = kBore;
		put(b, mid, grid({ 4.0f, 9.2f, 15.6f, 21.0f, 27.4f, 33.8f, 39.2f, 45.6f, 50.8f }, { 44.8f }));
		b.plaque(mid.at(4.0f, 44.8f), mid.right, kUp, 1.9f, 2.9f, 0.12f);
		b.use(kTrim);
		for (float s : { 1.0f, -1.0f }) // a door into each wing
			door(b, sideOf(f, -36.4f, 36.0f, -40.0f, 40.0f).at(40.0f + s * 40.6f, 0.0f), mid.right, 4.6f, 8.6f);
	}
	for (Facing f : { Left, Right })
	{
		const WallSide end = sideOf(f, -10.6f, 10.4f, -82.0f, 82.0f), wide = sideOf(f, -36.4f, 36.0f, -66.3f, 66.3f), tower = sideOf(f, -51.2f, 51.2f, -82.0f, 82.0f);
		slits(b, end, grid({ 4.6f, 10.5f, 16.4f }, { 23.4f, 36.4f }), 2.2f, 8.4f);
		slits(b, end, { { 4.0f, 9.4f }, { 17.0f, 9.4f } }, 2.2f, 7.4f);
		slits(b, wide, grid({ 5.0f, 9.6f, 15.0f, 19.6f, 52.8f, 57.4f, 62.8f, 67.4f }, rows), 2.2f, 8.4f);
		slits(b, tower, grid({ 4.6f, 9.8f, 92.6f, 97.8f }, rows), 2.2f, 8.4f);
		door(b, end.at(10.5f, 0.0f), end.right, 5.4f, 10.0f, { 0.13f, 0.12f, 0.11f, 0.6f, 0.0f, Smooth });
		canopy(b, end, -1.8f, 22.8f, { { 0.0f, 18.2f }, { 5.6f, 14.8f }, { 5.7f, 13.8f } }, 9, { 0.42f, 0.18f, 0.15f, 0.9f, 0.0f, Smooth }, { 0.36f, 0.15f, 0.125f, 0.9f, 0.0f, Smooth });
		for (float s : { 1.0f, -1.0f }) // what the towers turn inwards
		{
			WallSide in = sideOf(f, -51.2f, 51.2f, -54.4f, 54.4f);
			in.right = in.right * -1.0f;
			in.from = in.from + in.right * (s > 0.0f ? -14.6f : -102.4f);
			slits(b, in, grid({ 4.6f, 9.8f }, rows), 2.2f, 8.4f);
		}
	}
	// On the roofs.
	for (float s : { 1.0f, -1.0f })
	{
		fans(b, { 3.4f, s * 38.4f - 7.5f, 41.6f }, kLeft, 2, 7.5f, 4.6f, kGreyCase);
		duct(b, { -4.4f, s * 38.4f, 41.6f }, { -10.0f, s * 38.4f, 41.6f }, 3.8f, 3.2f, kGreyCase);
		b.use(kTeam);
		b.badge({ -25.6f, s * 40.8f, 41.8f }, kRight, kFore, 6.4f);
	}
	fans(b, { 18.0f, 3.6f, 50.2f }, kLeft, 2, 7.5f, 4.8f, kGreyCase);
	duct(b, { 11.0f, 11.0f, 50.2f }, { 5.2f, 11.0f, 50.2f }, 3.8f, 3.4f, kGreyCase);
	fans(b, { -10.6f, -6.0f, 50.2f }, kLeft, 2, 6.0f, 4.4f, kFanCase);
	duct(b, { -13.6f, 6.0f, 50.2f }, { -13.6f, 9.4f, 50.2f }, 5.4f, 2.8f, kFanCase);
	duct(b, { -13.6f, -6.0f, 50.2f }, { -13.6f, -9.4f, 50.2f }, 5.4f, 2.8f, kFanCase);
	rooflight(b, 12.0f, -14.0f, 50.2f, 9.0f, 7.0f, 2.6f);
	// The bunting.
	b.on("BUNTING", "MESH01");
	swags(b, { -26.9f, 27.0f, 0.0f }, kRight, 10.8f, 5, 51.4f);
	for (float s : { 1.0f, -1.0f })
	{
		swags(b, { -37.3f, s > 0.0f ? 54.4f : -27.4f, 0.0f }, kRight, 9.0f, 3, 42.8f);
		swags(b, { -52.1f, s > 0.0f ? 81.9f : -54.5f, 0.0f }, kRight, 9.13f, 3, 46.0f);
	}
	for (float s : { 1.0f, -1.0f })
	{
		const V3 right = { -s, 0.0f, 0.0f };
		swags(b, { s > 0.0f ? -36.6f : -51.0f, s * 82.9f, 0.0f }, right, 7.2f, 2, 46.0f);
		swags(b, { s > 0.0f ? 10.2f : -10.4f, s * 82.9f, 0.0f }, right, 10.3f, 2, 44.0f);
		swags(b, { s > 0.0f ? -11.2f : -36.2f, s * 67.2f, 0.0f }, right, 8.3f, 3, 42.8f);
	}
	// The stage: blue cloth over it, a roof with the army's sign, a desk to speak from.
	b.on("STAGE", "PLATFORM");
	const Tint blue = { 0.045f, 0.07f, 0.44f, 0.85f, 0.0f, Smooth }, sail = { 0.74f, 0.745f, 0.74f, 0.85f, 0.0f, Smooth };
	b.tint = blue;
	b.block({ rectAt(-46.0f, -26.0f, -15.2f, 15.2f, 0.0f), rectAt(-45.4f, -26.0f, -14.6f, 14.6f, 5.2f) }, false);
	b.tint = { 0.03f, 0.05f, 0.33f, 0.9f, 0.0f, Smooth };
	for (int i = 0; i < 14; ++i) // folds down its front
		b.plaque({ -45.75f, -13.6f + 2.1f * static_cast<float>(i), 2.5f }, kOnBack, unit({ 0.115f, 0.0f, 1.0f }), 0.8f, 4.8f, 0.3f, 0.12f);
	b.tint = blue;
	for (float s : { 1.0f, -1.0f })
		for (int i = 0; i < 4; ++i)
			b.box(-34.0f, -26.0f, std::min(s * 14.6f, s * (21.4f - 1.7f * static_cast<float>(i))), std::max(s * 14.6f, s * (21.4f - 1.7f * static_cast<float>(i))), 1.3f * static_cast<float>(i), 1.3f * static_cast<float>(i + 1));
	b.tint = kGunmetal;
	for (float y : { -12.6f, 12.6f })
	{
		b.rod({ -43.6f, y, 5.0f }, { -43.6f, y, 20.6f }, 0.42f, 8);
		b.rod({ -27.0f, y, 5.0f }, { -27.0f, y, 26.2f }, 0.42f, 8);
	}
	const V3 up = unit({ 18.6f, 0.0f, 5.6f }), flatOn = kRight, mid = { -35.3f, 0.0f, 23.4f };
	b.tint = sail;
	b.plaque(mid, flatOn, up, 27.2f, 19.4f, 0.35f, 0.1f);
	{
		const V3 under = cross(flatOn, up) * -0.02f; // its lower face
		++b.shape;
		b.face({ mid + under - flatOn * 13.6f - up * 9.7f, mid + under - flatOn * 13.6f + up * 9.7f, mid + under + flatOn * 13.6f + up * 9.7f, mid + under + flatOn * 13.6f - up * 9.7f });
	}
	emblem(b, mid + cross(flatOn, up) * 0.35f, flatOn, up, 7.2f);
	const Tint stripes[3] = { { 0.58f, 0.045f, 0.05f, 0.9f, 0.0f, Smooth }, { 0.78f, 0.78f, 0.75f, 0.9f, 0.0f, Smooth }, { 0.075f, 0.13f, 0.50f, 0.9f, 0.0f, Smooth } };
	for (int k = 0; k < 3; ++k) // the hem, striped
	{
		b.stamps.clear();
		for (int i = k; i < 15; i += 3)
			b.stamps.push_back({ b.part, { 0.0f, -1.8f * static_cast<float>(i), 0.0f } });
		b.tint = stripes[k];
		b.box(-44.75f, -44.5f, 11.6f, 13.4f, 18.4f, 20.6f);
		b.use(stripes[k]);
	}
	b.use({ 0.33f, 0.235f, 0.11f, 0.6f, 0.0f, Wood });
	b.box(-39.0f, -36.0f, -1.9f, 1.9f, 5.2f, 10.4f, 0.15f);
	b.box(-39.6f, -35.6f, -2.4f, 2.4f, 10.4f, 11.0f, 0.12f);
	b.star(-37.6f, 0.0f, 11.05f, 0.6f);
	b.tint = kGold;
	b.starOn({ -39.0f, 0.0f, 8.0f }, kOnBack, kUp, 1.2f, 0.12f);
	b.tint = kBlack;
	for (float y : { -0.7f, 0.7f })
		b.rod({ -38.6f, y, 11.0f }, { -37.4f, y * 0.5f, 12.8f }, 0.1f, 5);
	// Poles and flags.
	b.on("POLES");
	b.tint = kBlack;
	for (float y : { -66.6f, 64.8f })
		b.turned({ -49.1f, y, 44.8f }, { -49.1f, y, 54.0f }, { { 0.0f, 0.6f }, { 0.03f, 0.6f }, { 0.035f, 0.26f }, { 0.98f, 0.2f }, { 1.0f, 0.3f } }, 7);
	auto panel = [](V3 a, V3 c, float low0, float top0, float low1, float top1) { return Ring{ { a.x, a.y, low0 }, { a.x, a.y, top0 }, { c.x, c.y, low1 }, { c.x, c.y, top1 } }; };
	flagCloth(b, { { "FLAG01A01", panel({ -49.0f, -66.8f, 0.0f }, { -48.9f, -70.7f, 0.0f }, 47.4f, 53.6f, 46.9f, 53.3f) }, { "FLAG01B01", panel({ -48.9f, -70.7f, 0.0f }, { -49.1f, -74.1f, 0.0f }, 46.9f, 53.3f, 46.3f, 52.8f) }, { "FLAG01C01", panel({ -49.1f, -74.1f, 0.0f }, { -48.6f, -77.4f, 0.0f }, 46.3f, 52.8f, 45.1f, 51.4f) } });
	flagCloth(b, { { "FLAG01A02", panel({ -49.0f, 64.6f, 0.0f }, { -49.0f, 60.8f, 0.0f }, 47.4f, 53.6f, 46.9f, 53.3f) }, { "FLAG01B02", panel({ -49.0f, 60.8f, 0.0f }, { -47.9f, 57.5f, 0.0f }, 46.9f, 53.3f, 46.3f, 52.8f) }, { "FLAG01C02", panel({ -47.9f, 57.5f, 0.0f }, { -45.4f, 55.4f, 0.0f }, 46.3f, 52.8f, 45.1f, 51.4f) } });
	b.on("MAST", "MESH02");
	b.tint = kWhiteTin;
	b.turned({ -22.4f, -0.2f, 50.2f }, { -22.4f, -0.2f, 71.8f }, { { 0.0f, 0.8f }, { 0.03f, 0.8f }, { 0.035f, 0.38f }, { 0.97f, 0.26f }, { 0.975f, 0.5f }, { 1.0f, 0.2f } }, 8);
	const float y[8] = { -0.4f, -2.7f, -4.6f, -6.6f, -8.7f, -10.9f, -13.1f, -16.8f };
	const char *const names[7] = { "FLAG01DD", "FLAG01D01D", "FLAG01D02D", "FLAG01DDD", "FLAG01B0DF", "FLAG01B02DF", "MESH03F" };
	for (int i = 0; i < 7; ++i)
	{
		const float a = 0.04f * static_cast<float>(i), c = 0.04f * static_cast<float>(i + 1);
		flagCloth(b, { { names[i], panel({ -22.45f - a, y[i], 0.0f }, { -22.45f - c, y[i + 1], 0.0f }, 60.4f - a, 70.6f - a, 60.4f - c, 70.6f - c) } });
	}
	b.on("FLAG01DDD", "FLAG01DDD"); // a white star in the middle of it
	b.tint = kWhite;
	for (float s : { 1.0f, -1.0f })
		b.starOn({ -22.6f + s * 0.12f, -7.65f, 65.4f }, { 0.0f, s, 0.0f }, kUp, 1.05f, 0.06f);
}

// ---- The secret laboratory --------------------------------------------------------------------------------------

// apart: every piece on the joint it flies away on when the place is blown up.
void laboratory(Builder &b, bool apart)
{
	const Tint wall = { 0.54f, 0.475f, 0.32f, 0.9f, 0.0f, Brick, 0.38f, 0.33f, 0.22f }, cap = { 0.60f, 0.54f, 0.38f, 0.88f, 0.0f, Concrete }, ledge = { 0.13f, 0.13f, 0.13f, 0.7f, 0.0f, Smooth }, floor = { 0.40f, 0.385f, 0.36f, 0.92f, 0.0f, Concrete }, snow = { 0.74f, 0.76f, 0.80f, 0.95f, 0.0f, Smooth };
	const Tint tiles = { 0.115f, 0.185f, 0.175f, 0.7f, 0.0f, Tiles }, rib = { 0.085f, 0.13f, 0.125f, 0.65f, 0.0f, Smooth }, frame = { 0.56f, 0.55f, 0.56f, 0.5f, 0.1f, Smooth }, glass = { 0.36f, 0.385f, 0.54f, 0.10f }, sill = { 0.60f, 0.58f, 0.52f, 0.6f, 0.0f, Smooth };
	const Tint white = { 0.66f, 0.68f, 0.68f, 0.5f, 0.15f, Smooth, 0.55f, 0.42f, 0.32f, 0.7f, 0.45f }, rusty = { 0.33f, 0.17f, 0.10f, 0.75f, 0.2f, Smooth, 0.25f, 0.13f, 0.08f, 0.8f, 0.8f }, green = { 0.13f, 0.215f, 0.185f, 0.55f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f }, tube = { 0.44f, 0.33f, 0.27f, 0.55f, 0.3f, Smooth, 0.27f, 0.13f, 0.08f, 0.7f, 0.6f };
	const V3 mid = { -1.5f, 9.1f, 0.0f };
	auto piece = [&](const char *joint) {
		if (apart)
			b.on(joint, joint);
		else
			b.on("BODY");
	};
	const Line plan = { { 12.5f, -47.3f }, { 12.5f, -15.7f }, { 22.2f, -10.0f }, { 22.2f, 27.6f }, { 15.3f, 33.7f }, { -39.3f, 33.7f }, { -39.3f, 22.2f }, { -25.0f, 22.2f }, { -25.0f, 2.6f }, { -27.9f, 2.6f }, { -27.9f, -8.6f }, { -24.4f, -8.6f }, { -9.1f, -15.7f }, { -9.1f, -47.3f } };
	const size_t n = plan.size();
	const float low = 11.0f, high = 14.4f; // the roof of the wing with the tanks, and of the rest
	auto roofAt = [&](float y) { return y < -21.0f ? low : high; };
	begin(b);
	if (!apart)
	{
		b.gives(-32.0f, 28.0f, 9.0f);
		b.gives(8.0f, -36.0f, 9.0f);
	}
	piece("RESEARCHLAB0");
	std::vector<WallSide> walls;
	for (size_t i = 0; i < n; ++i)
	{
		const P2 p = plan[i], q = plan[(i + 1u) % n];
		const V3 from = { p.x, p.y, 0.0f }, to = { q.x, q.y, 0.0f }, way = to - from;
		walls.push_back({ from, unit(way), std::sqrt(dot(way, way)) });
		const WallSide &s = walls.back();
		const V3 out = s.out();
		const float z0 = roofAt(p.y), z1 = roofAt(q.y);
		b.tint = wall;
		++b.shape;
		if (z0 == z1)
			b.face({ from, to, to + kUp * z1, from + kUp * z0 });
		else // the wall that steps down with the ramp
		{
			const V3 bend = p.y < q.y ? V3{ p.x, -21.8f, 0.0f } : V3{ q.x, -21.8f, 0.0f };
			b.face(p.y < q.y ? Ring{ from, bend, bend + kUp * z0, from + kUp * z0 } : Ring{ bend, to, to + kUp * z1, bend + kUp * z1 });
			b.face(p.y < q.y ? Ring{ bend, to, to + kUp * z1, bend + kUp * z0 } : Ring{ from, bend, bend + kUp * z1, from + kUp * z0 });
		}
		b.tint = kDirtyConcrete;
		b.block({ { from - out * 0.1f, from + out * 0.6f, from + out * 0.4f + kUp * 1.6f, from - out * 0.1f + kUp * 1.8f }, { to - out * 0.1f, to + out * 0.6f, to + out * 0.4f + kUp * 1.6f, to - out * 0.1f + kUp * 1.8f } });
		b.tint = snow; // drifted against it
		const int steps = std::max(static_cast<int>(s.width / 4.0f), 1);
		Rings drift;
		for (int k = 0; k <= steps; ++k)
		{
			const float a = s.width * static_cast<float>(k) / static_cast<float>(steps), h = 0.5f + 2.0f * chance(static_cast<int>(i) * 31 + k, 5), w = 0.7f + 0.8f * chance(k, static_cast<int>(i) + 9);
			drift.push_back({ s.at(a, 0.0f, -0.05f), s.at(a, 0.0f, w), s.at(a, h * 0.5f, 0.7f), s.at(a, h, 0.12f), s.at(a, h, -0.05f) });
		}
		b.block(drift);
	}
	piece("CONC02"); // the roofs
	b.tint = floor;
	++b.shape;
	b.face(rectAt(-9.1f, 12.5f, -47.3f, -21.8f, low));
	piece("BASECONC");
	b.tint = floor;
	for (const Line &l : { Line{ { 12.5f, -15.7f }, { 22.2f, -10.0f }, { 22.2f, 27.6f }, { 15.3f, 33.7f }, { -25.0f, 33.7f }, { -25.0f, -8.32f }, { -9.1f, -15.7f } }, Line{ { -39.3f, 22.2f }, { -25.0f, 22.2f }, { -25.0f, 33.7f }, { -39.3f, 33.7f } } })
	{
		++b.shape;
		b.face(flat(l, high));
	}
	piece("CONC01");
	b.tint = floor;
	++b.shape;
	b.face(flat({ { -27.9f, -8.6f }, { -24.4f, -8.6f }, { -25.0f, -8.3f }, { -25.0f, 2.6f }, { -27.9f, 2.6f } }, high));
	piece("RESEARCHLAB0");
	b.tint = kTin; // the ramp between them
	++b.shape;
	b.face({ { -9.1f, -21.8f, low }, { 12.5f, -21.8f, low }, { 12.5f, -15.7f, high }, { -9.1f, -15.7f, high } });
	for (int i = 0; i < 6; ++i)
	{
		const float t = (static_cast<float>(i) + 0.5f) / 6.0f, y = -21.8f + 6.1f * t, z = low + (high - low) * t;
		b.turned({ -8.6f, y, z }, { 12.0f, y, z }, { { 0.0f, 0.3f }, { 1.0f, 0.3f } }, 6, false);
	}
	// The parapet, with a dark ledge under it.
	static const char *const rails[14][4] = { { "RAIL17", "RAIL18", "RAIL19", "RAIL20" }, { "RAIL21" }, { "RAIL22", "RAIL23" }, { nullptr }, { nullptr }, { "RAIL14" }, { "RAIL13", "RAIL12" }, { "RAIL11", "RAIL10" }, { "RAIL09" }, { "RAIL08", "RAIL07" }, { "RAIL06" }, { "RAIL05", "RAIL04" }, { "RAIL03", "RAIL02", "RAIL01", "RAIL00" }, { "RAIL16", "RAIL15" } };
	struct Post { const char *joint; float x, y; };
	static const Post posts[15] = { { "POLE00", -9.1f, -47.2f }, { "POLE01", -9.1f, -38.9f }, { "POLE02", -9.1f, -30.5f }, { "POLE03", -9.1f, -22.1f }, { "POLE04", -9.1f, -15.8f }, { "POLE05", -16.9f, -12.2f }, { "POLE06", -24.6f, -8.7f }, { "POLE07", -28.0f, -8.7f }, { "POLE08", -28.0f, -3.2f }, { "POLE09", -28.0f, 2.3f }, { "POLE10", -25.2f, 2.4f }, { "POLE11", -25.0f, 12.3f }, { "POLE12", 1.6f, -47.3f }, { "POLE13", 12.5f, -47.3f }, { "POLE14", 12.5f, -38.9f } };
	for (size_t i = 0; i < n; ++i)
	{
		const WallSide &s = walls[i];
		int count = 0;
		while (count < 4 && rails[i][count])
			++count;
		const int parts = std::max(count, 1);
		for (int k = 0; k < parts; ++k)
		{
			const float a0 = s.width * static_cast<float>(k) / static_cast<float>(parts), a1 = s.width * static_cast<float>(k + 1) / static_cast<float>(parts);
			piece(count ? rails[i][k] : "RESEARCHLAB0");
			const float z0 = roofAt(s.at(a0 + 0.4f, 0.0f).y), z1 = roofAt(s.at(a1 - 0.4f, 0.0f).y);
			auto ring = [&](float a, float z, float u0, float u1, float o0, float o1) { return Ring{ s.at(a, z + u0, o0), s.at(a, z + u0, o1), s.at(a, z + u1, o1), s.at(a, z + u1, o0) }; };
			b.tint = ledge;
			b.block({ ring(a0, z0, -1.0f, -0.2f, -0.2f, 0.55f), ring(a1, z1, -1.0f, -0.2f, -0.2f, 0.55f) });
			b.tint = cap;
			b.block({ ring(a0 + 0.05f, z0, -0.3f, 2.6f, -0.75f, 0.12f), ring(a1 - 0.05f, z1, -0.3f, 2.6f, -0.75f, 0.12f) });
			b.tint = snow;
			b.block({ ring(a0 + 0.8f, z0, 2.55f, 2.85f, -0.7f, 0.0f), ring(a0 + (a1 - a0) * 0.62f, z0 + (z1 - z0) * 0.62f, 2.55f, 2.8f, -0.7f, 0.05f) });
			const V3 post = s.at(a0, 0.0f, -0.32f); // where two meet
			for (const Post &q : posts)
				if ((q.x - post.x) * (q.x - post.x) + (q.y - post.y) * (q.y - post.y) < 9.0f)
					piece(q.joint);
			b.tint = cap;
			b.box(post.x - 0.65f, post.x + 0.65f, post.y - 0.65f, post.y + 0.65f, z0 - 0.4f, z0 + 3.0f, 0.1f);
		}
	}
	// Small barred windows, high up.
	piece("RESEARCHLAB0");
	const Pane pane = { 2.7f, 1.9f, 2, 0, { 0.42f, 0.40f, 0.35f, 0.8f, 0.0f, Smooth }, kPane, 0.35f };
	for (const auto &w : std::vector<std::pair<size_t, Spots>>{ { 0u, { { 4.0f, 7.6f }, { 9.0f, 7.6f }, { 21.8f, 7.6f }, { 26.4f, 7.6f } } }, { 2u, { { 5.0f, 9.4f }, { 30.0f, 9.4f } } }, { 4u, { { 7.0f, 9.4f }, { 10.8f, 9.4f }, { 14.6f, 9.4f }, { 25.4f, 9.4f }, { 31.0f, 9.4f }, { 41.4f, 9.4f }, { 45.2f, 9.4f }, { 49.0f, 9.4f } } }, { 5u, { { 5.6f, 9.4f } } }, { 6u, { { 4.4f, 9.4f }, { 10.4f, 9.4f } } }, { 9u, { { 5.6f, 9.4f } } }, { 11u, { { 5.0f, 9.4f }, { 8.8f, 9.4f }, { 12.6f, 9.4f } } }, { 12u, { { 9.4f, 7.6f }, { 13.0f, 7.6f }, { 22.6f, 7.6f }, { 27.0f, 7.6f } } }, { 13u, { { 7.6f, 7.6f }, { 10.8f, 7.6f }, { 14.0f, 7.6f } } } })
		glaze(b, walls[w.first], w.second, pane, 0x55u);
	piece("GIRDER00");
	for (float z : { 10.8f, 5.0f }) // pipes across the yard
	{
		b.tint = tube;
		b.turned({ -26.2f, 2.4f, z }, { -26.2f, 22.4f, z }, { { 0.0f, 0.62f }, { 0.3f, 0.62f }, { 0.302f, 0.85f }, { 0.34f, 0.85f }, { 0.342f, 0.62f }, { 1.0f, 0.62f } }, 8, false);
	}
	// The round hall: two rings of glass leaning outwards, twelve sides.
	static const char *const lower[12] = { "GLASS16", "GLASS15", "GLASS15", "GLASS14", "GLASS13", "GLASS13", "GLASS12", "GLASS11", "GLASS09", "GLASS09", "GLASS10", "GLASS10" }, *const upper[12] = { "GLASS06", "GLASS05", "GLASS04", "GLASS03", "GLASS03", "GLASS02", "GLASS01", "GLASS01", "GLASS00", "GLASS08", "GLASS07", "GLASS06" };
	static const char *const ring[12] = { "LOWRING03", "LOWRING04", "LOWRING05", "LOWRING05", "LOWRING06", "LOWRING07", "LOWRING00", "LOWRING00", "LOWRING01", "LOWRING02", "LOWRING02", "LOWRING03" }, *const roof[12] = { "ROOF07", "ROOF08", "ROOF08", "ROOF00", "ROOF00", "ROOF03", "ROOF03", "ROOF02", "ROOF04", "ROOF06", "ROOF05", "ROOF05" };
	auto corner = [&](int i, float r, float z) { const float a = 0.5235988f * static_cast<float>(i); return mid + V3{ r * std::cos(a), r * std::sin(a), z }; };
	piece("GLASSLEFTOVER");
	b.tint = sill;
	b.turned(mid + kUp * 14.2f, mid + kUp * 15.6f, { { 0.0f, 17.8f }, { 0.7f, 17.6f }, { 1.0f, 17.0f } }, 12, false);
	b.tint = snow;
	b.turned(mid + kUp * 14.3f, mid + kUp * 15.0f, { { 0.0f, 19.4f }, { 0.4f, 18.6f }, { 1.0f, 17.6f } }, 12, false);
	for (int i = 0; i < 12; ++i)
	{
		auto wallOf = [&](const char *joint, float r0, float r1, float z0, float z1, int panes) {
			piece(joint);
			const V3 a = corner(i, r0, z0), c = corner(i + 1, r0, z0), d = corner(i + 1, r1, z1), e = corner(i, r1, z1), right = unit(c - a), up = unit((d + e) * 0.5f - (a + c) * 0.5f);
			b.tint = glass;
			++b.shape;
			b.face({ a, c, d, e });
			shining(b, { 0.86f, 0.90f, 1.0f }, [&] { const V3 off = cross(right, up) * 0.05f; ++b.shape; b.face({ mixed(a, c, 0.04f) + off, mixed(a, c, 0.96f) + off, mixed(e, d, 0.96f) + off, mixed(e, d, 0.04f) + off }); });
			b.tint = frame;
			const float h = std::sqrt(dot((d + e - a - c) * 0.5f, (d + e - a - c) * 0.5f));
			for (int k = 0; k <= panes; ++k)
				b.plaque(mixed(mixed(a, c, static_cast<float>(k) / static_cast<float>(panes)), mixed(e, d, static_cast<float>(k) / static_cast<float>(panes)), 0.5f), right, up, k == 0 || k == panes ? 0.9f : 0.42f, h, 0.3f);
			b.plaque(mixed(a, c, 0.5f) + up * 0.3f, right, up, std::sqrt(dot(c - a, c - a)), 0.6f, 0.35f);
		};
		wallOf(lower[i], 16.8f, 17.8f, 15.4f, 20.4f, 2);
		wallOf(upper[i], 18.1f, 20.0f, 21.8f, 26.8f, 3);
		piece(ring[i]);
		b.tint = sill;
		const Rings band = { { corner(i, 17.7f, 20.2f), corner(i + 1, 17.7f, 20.2f) }, { corner(i, 18.9f, 20.5f), corner(i + 1, 18.9f, 20.5f) }, { corner(i, 19.1f, 21.6f), corner(i + 1, 19.1f, 21.6f) }, { corner(i, 18.0f, 22.0f), corner(i + 1, 18.0f, 22.0f) } };
		for (size_t k = 0; k + 1u < band.size(); ++k)
			b.face({ band[k][0], band[k][1], band[k + 1u][1], band[k + 1u][0] });
		// The roof over it: a wedge of tiles, a rib on each seam and between them, snow along the rim.
		piece(roof[i]);
		const V3 a = corner(i, 22.3f, 26.9f), c = corner(i + 1, 22.3f, 26.9f), d = corner(i + 1, 3.0f, 31.0f), e = corner(i, 3.0f, 31.0f);
		b.tint = tiles;
		++b.shape;
		b.face({ a, c, d, e });
		b.tint = rib;
		++b.shape;
		b.face({ corner(i + 1, 19.0f, 26.6f), corner(i + 1, 22.3f, 26.4f), corner(i, 22.3f, 26.4f), corner(i, 19.0f, 26.6f) });
		if (apart) // no band in the team's colour there
		{
			b.tint = ledge;
			b.block({ { corner(i, 22.2f, 26.3f), corner(i, 22.55f, 26.3f), corner(i, 22.55f, 27.1f), corner(i, 22.2f, 27.1f) }, { corner(i + 1, 22.2f, 26.3f), corner(i + 1, 22.55f, 26.3f), corner(i + 1, 22.55f, 27.1f), corner(i + 1, 22.2f, 27.1f) } });
		}
		b.tint = rib;
		for (int k = 0; k < 4; ++k)
		{
			const float t = 0.25f * static_cast<float>(k);
			b.turned(mixed(a, c, t) + kUp * 0.05f, mixed(e, d, t) + kUp * 0.05f, { { 0.0f, k ? 0.24f : 0.42f }, { 1.0f, k ? 0.16f : 0.26f } }, 5, false);
		}
		b.tint = snow;
		const V3 lift = unit(cross(c - a, e - a)) * 0.2f;
		auto on = [&](float t, float up) { return mixed(mixed(a, c, t), mixed(e, d, t), up) + lift; };
		const float ends[5] = { 0.36f, 0.24f + 0.16f * chance(i, 5), 0.22f + 0.3f * chance(i, 6), 0.26f + 0.2f * chance(i, 7), 0.36f };
		for (int k = 0; k < 4; ++k)
			b.face({ on(0.25f * static_cast<float>(k), 1.0f - ends[k]), on(0.25f * static_cast<float>(k + 1), 1.0f - ends[k + 1]), on(0.25f * static_cast<float>(k + 1), 1.0f), on(0.25f * static_cast<float>(k), 1.0f) });
		if (i % 3 != 1)
			b.face({ on(0.12f + 0.1f * chance(i, 4), 0.0f), on(0.80f, 0.0f), on(0.62f, 0.07f), on(0.34f, 0.12f) });
	}
	piece("TOP00");
	b.tint = snow;
	b.turned(mid + kUp * 30.6f, mid + kUp * 31.8f, { { 0.0f, 3.9f }, { 0.6f, 3.0f }, { 1.0f, 1.6f } }, 12);
	b.tint = kGreyCase;
	b.turned(mid + kUp * 31.0f, mid + kUp * 35.0f, { { 0.0f, 1.6f }, { 0.3f, 1.6f }, { 0.34f, 1.35f }, { 0.7f, 1.35f }, { 0.74f, 1.65f }, { 0.9f, 1.55f }, { 1.0f, 0.7f } }, 12);
	struct Mast { const char *joint; float x, y, top; };
	for (const Mast &m : { Mast{ "ANT00", 1.5f, 7.8f, 39.2f }, Mast{ "ANT01", 0.5f, 12.2f, 48.7f }, Mast{ "ANT02", -3.2f, 10.5f, 43.3f } })
	{
		piece(m.joint);
		b.tint = rusty;
		b.turned({ m.x, m.y, 30.4f }, { m.x, m.y, m.top }, { { 0.0f, 0.55f }, { 0.04f, 0.55f }, { 0.045f, 0.32f }, { 0.4f, 0.28f }, { 0.41f, 0.14f }, { 1.0f, 0.06f } }, 7);
		b.tint = kGunmetal;
		const float z = 30.4f + (m.top - 30.4f) * 0.62f;
		if (m.top > 45.0f)
			for (float k : { 0.0f, 1.4f, 2.8f })
				b.rod({ m.x, m.y - 1.5f + k * 0.25f, z + k }, { m.x, m.y + 1.5f - k * 0.25f, z + k }, 0.09f, 4);
	}
	b.on("SPINNER", "SPINNER");
	b.tint = kSteel;
	b.rod({ -3.1f, 8.9f, 38.6f }, { -3.1f, 11.9f, 38.6f }, 0.12f, 5);
	b.turned({ -3.1f, 10.4f, 38.3f }, { -3.1f, 10.4f, 39.0f }, { { 0.0f, 0.3f }, { 1.0f, 0.25f } }, 7);
	for (float s : { 1.0f, -1.0f })
		b.turned({ -3.3f - s * 0.1f, 10.4f + s * 1.5f, 38.6f }, { -3.3f + s * 0.5f, 10.4f + s * 1.5f, 38.6f }, { { 0.0f, 0.12f }, { 0.6f, 0.4f }, { 1.0f, 0.42f }, { 1.0f, 0.3f } }, 7);
	// Three tanks and what joins them to the hall.
	struct Tank { const char *joint; float x, y, top; };
	const Tank tanks[3] = { { "TANK00", -3.2f, -39.4f, 22.6f }, { "TANK01", 6.3f, -33.6f, 27.1f }, { "TANK02", -3.2f, -27.8f, 25.4f } };
	for (const Tank &t : tanks)
	{
		piece(t.joint);
		const V3 foot = { t.x, t.y, low }, h = { 0.0f, 0.0f, t.top - 3.0f - low };
		b.tint = rusty;
		b.turned(foot, foot + kUp * 3.2f, { { 0.0f, 4.4f }, { 0.12f, 4.4f }, { 0.16f, 4.05f }, { 1.0f, 4.05f } }, 12, false);
		b.tint = white;
		b.turned(foot + kUp * 3.1f, foot + h, { { 0.0f, 4.05f }, { 0.45f, 4.05f }, { 0.46f, 4.2f }, { 0.5f, 4.2f }, { 0.51f, 4.05f }, { 1.0f, 4.05f } }, 12, false);
		b.turned(foot + h, foot + h + kUp * 2.8f, { { 0.0f, 4.35f }, { 0.12f, 4.35f }, { 0.16f, 4.1f }, { 0.9f, 1.0f }, { 1.0f, 0.9f } }, 12);
		b.tint = kRed;
		b.turned(foot + h + kUp * 2.7f, foot + h + kUp * 3.1f, { { 0.0f, 0.5f }, { 1.0f, 0.4f } }, 6);
		b.tint = kOldIron;
		ladder(b, { t.x + 4.3f, t.y, low + 0.4f }, { t.x + 4.3f, t.y, t.top - 3.2f }, kOnFront, 1.8f);
		if (!apart)
		{
			b.on("TEAM", "HOUSECOLOR00");
			b.tint = kTeam;
			b.turned(foot + h - kUp * 1.5f, foot + h - kUp * 0.1f, { { 0.0f, 4.1f }, { 0.05f, 4.4f }, { 0.95f, 4.4f }, { 1.0f, 4.1f } }, 12, false);
		}
	}
	auto tubed = [&](const char *joint, const Ring &way) {
		piece(joint);
		b.tint = tube;
		pipe(b, way, 0.62f, 8);
	};
	tubed("TUBE00", { { -3.0f, -24.0f, 16.6f }, { -3.0f, -19.0f, 17.6f }, { -2.6f, -11.0f, 18.4f }, { -2.4f, -7.0f, 19.4f } });
	tubed("TUBE01", { { -3.0f, -24.0f, 13.6f }, { -3.0f, -19.0f, 14.9f }, { -2.6f, -11.0f, 16.2f }, { -2.4f, -7.4f, 16.6f } });
	tubed("TUBE02", { { -3.2f, -36.0f, 18.0f }, { -3.2f, -31.2f, 18.0f } });
	tubed("TUBE03", { { -3.2f, -36.0f, 15.1f }, { -3.2f, -31.2f, 15.1f } });
	tubed("TUBE04", { { -0.4f, -29.4f, 21.4f }, { 3.6f, -31.9f, 21.4f } });
	tubed("TUBE05", { { -0.4f, -29.4f, 16.4f }, { 3.6f, -31.9f, 16.4f } });
	tubed("TUBE06", { { -0.6f, -37.9f, 13.6f }, { 3.4f, -35.3f, 13.6f } });
	// Coolers in dark green cases along the walls.
	struct Cooler { const char *joint; float x0, x1, y0, y1; bool alongY; };
	for (const Cooler &c : { Cooler{ "ELECBOX00", -12.6f, -9.0f, -31.8f, -22.5f, true }, Cooler{ "ELECBOX01", 12.4f, 16.5f, -31.8f, -22.5f, true }, Cooler{ "ELECBOX02", -5.6f, 3.7f, 33.4f, 37.0f, false }, Cooler{ "ELECBOX03", -27.0f, -17.8f, 33.4f, 35.6f, false } })
	{
		piece(c.joint);
		b.tint = kDirtyConcrete;
		b.box(c.x0 - 0.3f, c.x1 + 0.3f, c.y0 - 0.3f, c.y1 + 0.3f, 0.0f, 0.6f, 0.08f);
		const V3 m = { (c.x0 + c.x1) * 0.5f, (c.y0 + c.y1) * 0.5f, 0.0f };
		for (float s : { -1.0f, 1.0f })
		{
			const float x0 = c.alongY ? c.x0 : s < 0.0f ? c.x0 : m.x + 0.1f, x1 = c.alongY ? c.x1 : s < 0.0f ? m.x - 0.1f : c.x1, y0 = !c.alongY ? c.y0 : s < 0.0f ? c.y0 : m.y + 0.1f, y1 = !c.alongY ? c.y1 : s < 0.0f ? m.y - 0.1f : c.y1, top = s < 0.0f ? 6.2f : 6.6f;
			b.tint = green;
			b.box(x0, x1, y0, y1, 0.5f, top, 0.15f);
			b.tint = s < 0.0f ? snow : kGreyCase;
			b.box(x0 + 0.3f, x1 - 0.3f, y0 + 0.3f, y1 - 0.3f, top - 0.05f, top + 0.18f, 0.08f);
			const V3 out = c.alongY ? (c.x0 < 0.0f ? kAft : kFore) : kLeft, right = cross(kUp, out), at = { out.x < 0.0f ? x0 : out.x > 0.0f ? x1 : (x0 + x1) * 0.5f, out.y > 0.0f ? y1 : (y0 + y1) * 0.5f, 0.0f };
			b.tint = kGunmetal;
			b.louvre(at + kUp * 4.4f, right, kUp, 3.0f, 2.2f, 4, 0.14f);
			b.plaque(at + kUp * 1.9f, right, kUp, 3.2f, 1.8f, 0.12f, 0.04f);
			b.tint = s < 0.0f ? kRed : kHazard;
			b.plaque(at + kUp * 1.9f, right, kUp, 1.0f, 0.9f, 0.18f);
		}
	}
	piece("RESEARCHLAB0");
	door(b, walls[6].at(12.4f, 0.0f), walls[6].right, 3.2f, 6.6f, kDoorIron);
	shutter(b, walls[7].at(9.8f, 0.0f), walls[7].right, 8.0f, 8.4f);
	if (apart)
		return;
	b.on("TEAM", "HOUSECOLOR00");
	b.tint = kTeam;
	for (int i = 0; i < 12; ++i)
		b.block({ { corner(i, 22.2f, 25.9f), corner(i, 22.75f, 25.9f), corner(i, 22.75f, 27.5f), corner(i, 22.2f, 27.5f) }, { corner(i + 1, 22.2f, 25.9f), corner(i + 1, 22.75f, 25.9f), corner(i + 1, 22.75f, 27.5f), corner(i + 1, 22.2f, 27.5f) } });
}

// ---- The column on the great bridge: our Battlemasters, Overlords and diggers, in fewer pieces -------------------
// All of them drive towards -x; each is drawn once, nose along x, turned about where its first one stands.

const Tint kArmy = { 0.42f, 0.449f, 0.313f, 0.52f, 0.0f, Painted }, kArmyCast = { 0.42f, 0.449f, 0.313f, 0.5f, 0.0f, Smooth, 0.385f, 0.407f, 0.268f, 0.9f }, kArmyPale = { 0.585f, 0.61f, 0.45f, 0.45f, 0.0f, Smooth };
const Tint kArmyTan = { 0.50f, 0.44f, 0.335f, 0.58f, 0.0f, Smooth }, kArmyRed = { 0.60f, 0.045f, 0.04f, 0.42f, 0.0f, Smooth }, kArmyGun = { 0.58f, 0.525f, 0.44f, 0.4f, 0.35f }, kWheelPale = { 0.62f, 0.585f, 0.51f, 0.5f, 0.1f }, kBehind = { 0.085f, 0.078f, 0.068f, 0.85f };

struct Vehicle { const char *hull, *turret, *gun; V3 at; };
// A box without a floor.
void lid(Builder &b, float x0, float x1, float y0, float y1, float z0, float z1, float in = 0.0f)
{
	b.loft({ rectAt(x0, x1, y0, y1, z0), rectAt(x0 + in, x1 - in, y0 + in, y1 - in, z1) }, false, true);
}
// The same without the side that stands against something on its right.
void ledge(Builder &b, float x0, float x1, float y0, float y1, float z0, float z1, float in = 0.0f)
{
	const Ring low = rectAt(x0, x1, y0, y1, z0), top = rectAt(x0 + in, x1 - in, y0, y1 - in, z1);
	++b.shape;
	for (size_t i = 1; i < 4u; ++i)
		b.face({ low[i], low[(i + 1u) % 4u], top[(i + 1u) % 4u], top[i] });
	b.face(top);
}
// Slats before the dark: flat strips, one over the other.
void grating(Builder &b, V3 at, V3 right, V3 up, float w, float h, int n, Tint slats)
{
	const V3 out = unit(cross(right, up));
	b.tint = kBore;
	sheet(b, at, right, up, w, h);
	b.tint = slats;
	for (int i = 0; i < n; ++i)
		sheet(b, at + unit(up) * (h * ((static_cast<float>(i) + 0.5f) / static_cast<float>(n) - 0.5f)) + out * 0.1f, right, up, w * 0.96f, h * 0.5f / static_cast<float>(n));
}
// A flat face of so many corners, seen from the left.
void disc(Builder &b, V3 at, float r, int sides)
{
	Ring q;
	for (int i = 0; i < sides; ++i)
	{
		const float a = -6.2831853f * (static_cast<float>(i) + 0.5f) / static_cast<float>(sides);
		q.push_back({ at.x + r * std::cos(a), at.y, at.z + r * std::sin(a) });
	}
	++b.shape;
	b.face(q);
}
// A star painted on.
void paintedStar(Builder &b, V3 at, V3 right, V3 up, float r)
{
	b.tint = kArmyRed;
	++b.shape;
	for (int i = 0; i < 5; ++i)
	{
		auto tip = [&](float turn, float far) { const float a = 1.2566371f * (static_cast<float>(i) + turn); return at + right * (-std::sin(a) * far) + up * (std::cos(a) * far); };
		b.face({ at, tip(-0.5f, r * 0.4f), tip(0.0f, r), tip(0.5f, r * 0.4f) });
	}
}
// The outside of a track and its outer edge, seen in all those places, with the picture that runs.
void trackBand(Builder &b, const std::vector<Stamp> &at, const Line &way, float inner, float outer, float thick, bool covered)
{
	const size_t n = way.size();
	float whole = 0.0f;
	for (size_t i = 0; i < n; ++i)
	{
		const P2 p = way[i], q = way[(i + 1u) % n];
		whole += std::sqrt((q.x - p.x) * (q.x - p.x) + (q.y - p.y) * (q.y - p.y));
	}
	const float per = std::max(std::round(whole * b.treadPerUnit * static_cast<float>(kTrackLinks)), 1.0f) / static_cast<float>(kTrackLinks) / whole;
	auto normal = [&](size_t i) { const P2 p = way[(i + n - 1u) % n], q = way[(i + 1u) % n]; return unit({ q.y - p.y, 0.0f, p.x - q.x }); };
	b.tint = kPlain;
	for (const Stamp &s : at)
	{
		float run = 0.0f;
		for (size_t i = 0; i < n; ++i)
		{
			const size_t j = (i + 1u) % n;
			const V3 p = { way[i].x, 0.0f, way[i].y }, q = { way[j].x, 0.0f, way[j].y }, ni = normal(i), nj = normal(j), d = q - p;
			const float next = run + std::sqrt(dot(d, d));
			for (int edge = 0; edge < (covered && i == 4u ? 0 : 2); ++edge) // nobody sees what runs under the guards
			{
				const V3 a = { 0.0f, outer, 0.0f }, c = { 0.0f, edge ? outer : inner, 0.0f };
				const V3 corners[4] = { p + a, q + a, q + c - nj * (edge ? thick : 0.0f), p + c - ni * (edge ? thick : 0.0f) }, normals[4] = { edge ? kLeft : ni, edge ? kLeft : nj, edge ? kLeft : nj, edge ? kLeft : ni };
				const float u[4] = { run * per, next * per, next * per, run * per }, v0 = edge ? 0.05f : 0.48f, v1 = edge ? 0.0f : 0.02f;
				uint16_t id[4];
				for (int k = 0; k < 4; ++k)
				{
					V3 w = b.origin + b.turnedTo(corners[k]), m = b.turnedTo(normals[k]);
					if (s.flip)
					{
						w = w - s.across * (2.0f * dot(w, s.across));
						m = m - s.across * (2.0f * dot(m, s.across));
					}
					id[k] = b.vertex(s.part, w + s.move, m, u[k], k < 2 ? v0 : v1);
				}
				for (int k : { 0, 1, 2, 0, 2, 3 })
					b.parts[static_cast<size_t>(s.part)].index.push_back(id[s.flip == (edge == 0) ? 3 - k : k]);
			}
			run = next;
		}
	}
}
Line trackWay(P2 front, P2 rear, float r, float groundFront, float groundRear, float in = 0.0f)
{
	return { { groundRear, in }, { groundFront, in }, { front.x + (r - in) * 0.72f, front.y - (r - in) * 0.72f }, { front.x + r - in, front.y + (r - in) * 0.25f }, { front.x + (r - in) * 0.35f, front.y + r - in }, { rear.x - (r - in) * 0.35f, rear.y + r - in }, { rear.x - r + in, rear.y + (r - in) * 0.25f }, { rear.x - (r - in) * 0.72f, rear.y - (r - in) * 0.72f } };
}
// The same part of every vehicle: hull, turret or gun.
Copies everyOne(Builder &b, const std::vector<Vehicle> &all, const char *Vehicle::*which)
{
	Copies c{ b };
	for (const Vehicle &v : all)
		c.add(v.*which, v.*which, v.at - all[0].at);
	stand(b, all[0].at, 0.0f, 180.0f, 0.0f);
	return c;
}

void battlemasters(Builder &b, const std::vector<Vehicle> &all)
{
	Copies hull = everyOne(b, all, &Vehicle::hull);
	hull.use(kArmy);
	b.slab({ { -11.4f, 1.5f }, { 9.4f, 1.5f }, { 12.5f, 3.9f }, { 8.7f, 7.0f }, { -11.0f, 7.0f }, { -12.2f, 5.2f } }, -5.3f, 5.3f);
	b.tint = kArmyPale;
	lid(b, 8.7f, 10.9f, -3.7f, -0.7f, 5.0f, 6.9f, 0.15f);
	grating(b, { -7.0f, 0.0f, 7.06f }, kLeft, kAft, 8.4f, 5.0f, 3, kArmyPale); // the engine's
	b.tint = kTeam;
	lid(b, -13.1f, -11.4f, -2.4f, 2.4f, 3.6f, 6.5f);
	hull.use(kArmy, true); // guards and the plates hung from them
	ledge(b, -9.4f, 9.5f, 5.2f, 8.1f, 2.4f, 5.9f);
	b.tint = kArmyCast;
	ledge(b, -8.9f, 6.2f, 5.0f, 7.5f, 5.8f, 7.0f, 0.12f);
	b.plaque({ -1.9f, 8.1f, 4.1f }, kOnLeft, kUp, 7.2f, 3.3f, 0.3f);
	paintedStar(b, { 7.4f, 8.16f, 4.2f }, kOnLeft, kUp, 1.3f);
	b.tint = kArmyTan; // mudguards
	for (float s : { 1.0f, -1.0f })
	{
		Rings bow;
		for (P2 p : { P2{ 9.4f, 5.8f }, P2{ 11.6f, 5.5f }, P2{ 13.4f, 3.1f } })
			bow.push_back({ { s > 0.0f ? p.x : 0.4f - p.x, 5.35f, p.y }, { s > 0.0f ? p.x : 0.4f - p.x, 8.25f, p.y }, { s > 0.0f ? p.x : 0.4f - p.x, 8.25f, p.y - 1.3f } });
		for (size_t i = 0; i + 1u < bow.size(); ++i)
			for (size_t k = 0; k < 2u; ++k)
			{
				Ring q = { bow[i][k], bow[i + 1u][k], bow[i + 1u][k + 1u], bow[i][k + 1u] };
				if (s < 0.0f)
					std::reverse(q.begin(), q.end());
				b.face(q);
			}
	}
	b.tint = kTeam;
	ledge(b, 9.4f, 11.2f, 5.35f, 7.75f, 5.4f, 6.9f, 0.1f);
	b.tint = kLamp;
	sheet(b, { 11.24f, 6.85f, 6.2f }, kOnFront, kUp, 1.3f, 0.7f);
	b.tint = kBehind;
	{
		Ring q;
		for (P2 p : trackWay({ 10.9f, 2.75f }, { -10.75f, 2.75f }, 1.3f, 8.1f, -7.7f, 0.2f))
			q.push_back({ p.x, 7.55f, p.y });
		std::reverse(q.begin(), q.end());
		++b.shape;
		b.face(q);
	}
	b.tint = kWheelPale;
	for (float x : { 7.6f, 3.8f, 0.0f, -3.8f, -7.6f })
		disc(b, { x, 7.75f, 1.75f }, 1.4f, 6);
	{
		static const char *const names[21] = { "TRACKS00", "TRACKS01", "TRACKS02", "TRACKS03", "TRACKS04", "TRACKS05", "TRACKS06", "TRACKS07", "TRACKS08", "TRACKS09", "TRACKS10", "TRACKS11", "TRACKS12", "TRACKS13", "TRACKS14", "TRACKS15", "TRACKS16", "TRACKS17", "TRACKS18", "TRACKS19", "TRACKS20" };
		Copies treads{ b };
		for (size_t i = 0; i < all.size(); ++i)
		{
			b.on(names[i], all[i].hull, nullptr, Track);
			treads.at.push_back({ b.part, all[i].at - all[0].at });
		}
		stand(b, all[0].at, 0.0f, 180.0f, 0.0f);
		treads.use(kPlain, true);
		trackBand(b, b.stamps, trackWay({ 10.9f, 2.75f }, { -10.75f, 2.75f }, 1.3f, 8.1f, -7.7f), 5.3f, 7.9f, 0.3f, true);
	}
	Copies turret = everyOne(b, all, &Vehicle::turret);
	turret.use(kArmyCast);
	auto dome = [](float z, float s, float back) {
		Ring r;
		for (int i = 0; i < 8; ++i)
		{
			const float a = 0.7853982f * (static_cast<float>(i) + 0.5f);
			r.push_back({ 1.8f - back + 6.8f * s * std::cos(a), 5.75f * s * std::sin(a), z });
		}
		return r;
	};
	b.skin({ dome(7.1f, 1.0f, 0.0f), dome(9.4f, 0.95f, 0.0f), dome(11.1f, 0.68f, 0.1f), dome(11.75f, 0.32f, 0.3f) }, false, true, 1.0f);
	b.turned({ 1.0f, 2.7f, 10.4f }, { 1.0f, 2.7f, 12.5f }, { { 0.0f, 2.1f }, { 0.8f, 1.9f }, { 1.0f, 0.0f } }, 6, false);
	b.tint = kArmy;
	b.block({ { { 4.6f, 1.6f, 7.8f }, { 4.6f, -1.6f, 7.8f }, { 4.6f, -1.4f, 11.0f }, { 4.6f, 1.4f, 11.0f } }, { { 9.2f, 1.3f, 7.9f }, { 9.2f, -1.3f, 7.9f }, { 9.2f, -1.0f, 10.2f }, { 9.2f, 1.0f, 10.2f } } }, false, true);
	lid(b, 0.3f, 2.1f, -4.55f, -2.95f, 9.6f, 14.6f);
	b.tint = kGunmetal;
	b.turned({ -1.9f, -3.75f, 12.7f }, { 5.0f, -3.75f, 12.7f }, { { 0.0f, 0.7f }, { 1.0f, 1.05f } }, 5);
	turret.use(kTeam, true);
	ledge(b, -2.3f, 1.3f, 4.4f, 7.1f, 7.7f, 9.9f, 0.1f);
	Copies gun = everyOne(b, all, &Vehicle::gun);
	gun.use(kArmyGun);
	const V3 a = { 7.4f, 0.0f, 9.0f }, m = { 24.7f, 0.0f, 9.0f };
	b.turned(a, m, { { 0.1f, 1.15f }, { 1.0f, 0.85f } }, 5, false);
	b.tint = kTeam;
	b.turned(a, m, { { 0.37f, 1.0f }, { 0.375f, 1.45f }, { 0.65f, 1.35f }, { 0.655f, 0.9f } }, 5, false);
	b.tint = kBore;
	sheet(b, { 24.72f, 0.0f, 9.0f }, kOnFront, kUp, 1.1f, 1.1f);
}

struct Overlord { Vehicle v; const char *radar, *treads[4]; };
void overlords(Builder &b, const std::vector<Overlord> &all)
{
	std::vector<Vehicle> those;
	for (const Overlord &o : all)
		those.push_back(o.v);
	Copies hull = everyOne(b, those, &Vehicle::hull);
	hull.use(kArmy);
	b.slab({ { -20.6f, 1.7f }, { 19.0f, 1.7f }, { 21.5f, 4.2f }, { 21.5f, 7.4f }, { -21.9f, 7.4f }, { -21.9f, 3.0f } }, -7.7f, 7.7f);
	b.slab({ { -21.7f, 7.2f }, { 13.6f, 7.2f }, { 13.6f, 8.9f }, { 11.3f, 10.1f }, { -19.9f, 10.1f }, { -21.7f, 8.8f } }, -7.5f, 7.5f);
	auto bow = [](float z, float slope, float in) {
		auto at = [&](float x, float y) { return V3{ x, y, z + (24.0f - x) * slope }; };
		return Ring{ at(12.0f, -7.8f), at(24.0f - in, -7.8f), at(24.0f - in, -6.4f), at(21.9f - in, -2.6f), at(21.9f - in, 2.6f), at(24.0f - in, 6.4f), at(24.0f - in, 7.8f), at(12.0f, 7.8f) };
	};
	b.block({ bow(4.7f, 0.0f, 2.2f), bow(7.9f, 0.11f, 0.0f) }, false);
	b.tint = kArmyCast;
	b.slab({ { 12.6f, 8.4f }, { 21.4f, 7.7f }, { 21.2f, 8.55f }, { 12.6f, 9.6f } }, -2.3f, 2.3f);
	lid(b, 16.0f, 19.4f, 3.4f, 6.4f, 8.2f, 9.2f, 0.5f);
	grating(b, { -21.96f, 0.0f, 5.2f }, kOnBack, kUp, 9.4f, 3.2f, 3, kArmyPale);
	hull.use(kArmy, true);
	for (float x : { 13.4f, -10.6f }) // plates over the tracks
		ledge(b, x - 10.9f, x + 10.9f, 7.0f, 11.1f, 6.7f, 7.5f, 0.1f);
	b.tint = kArmyCast;
	lid(b, 6.0f, 20.6f, 8.0f, 10.4f, 7.4f, 7.9f, 0.1f);
	b.tint = kTeam;
	b.slab({ { -17.6f, 7.4f }, { -8.6f, 7.4f }, { -9.6f, 9.6f }, { -16.6f, 9.6f } }, 7.4f, 10.1f);
	b.tint = kLamp;
	sheet(b, { 24.05f, 7.1f, 7.3f }, kOnFront, kUp, 1.1f, 0.7f);
	b.tint = kBore;
	sheet(b, { -1.9f, 7.6f, 8.8f }, kOnLeft, kUp, 3.7f, 0.9f);
	sheet(b, { 5.6f, 7.6f, 8.8f }, kOnLeft, kUp, 3.7f, 0.9f);
	b.tint = kGunmetal;
	b.turned({ -21.0f, 6.6f, 8.6f }, { -23.6f, 6.6f, 9.1f }, { { 0.0f, 0.65f }, { 1.0f, 0.75f } }, 5);
	const Line way = trackWay({ 8.9f, 4.35f }, { -8.9f, 4.35f }, 1.95f, 5.2f, -5.2f), within = trackWay({ 8.9f, 4.35f }, { -8.9f, 4.35f }, 1.95f, 5.2f, -5.2f, 0.25f);
	for (float x : { 13.1f, -10.8f })
	{
		b.tint = kBehind;
		Ring q;
		for (P2 p : within)
			q.push_back({ x + p.x, 11.35f, p.y });
		std::reverse(q.begin(), q.end());
		++b.shape;
		b.face(q);
		for (P2 p : { P2{ 8.8f, 4.35f }, P2{ 4.3f, 1.95f }, P2{ -4.3f, 1.95f }, P2{ -8.8f, 4.35f } })
		{
			b.tint = kWheelPale;
			disc(b, { x + p.x, 11.55f, p.y }, 1.5f, 6);
			b.tint = kArmyTan;
			disc(b, { x + p.x, 11.65f, p.y }, 0.6f, 4);
		}
	}
	for (size_t k = 0; k < 4u; ++k) // four track units, each on its own joint: front and rear, one side and the other
	{
		Copies treads{ b };
		for (const Overlord &o : all)
		{
			b.on(o.treads[k], o.treads[k], nullptr, Track);
			treads.at.push_back({ b.part, o.v.at - all[0].v.at });
		}
		stand(b, all[0].v.at, 0.0f, 180.0f, 0.0f);
		treads.use(kPlain, true);
		std::vector<Stamp> one;
		for (const Stamp &s : b.stamps)
			if (s.flip == ((k & 1u) != 0u))
				one.push_back(s);
		Line moved = way;
		for (P2 &p : moved)
			p.x += k < 2u ? 13.1f : -10.8f;
		trackBand(b, one, moved, 8.2f, 11.8f, 0.34f, true);
	}
	Copies turret = everyOne(b, those, &Vehicle::turret);
	turret.use(kArmy);
	auto house = [](float z, float in, float stern) {
		return Ring{ { -5.9f - in, -9.6f + in, z }, { -5.9f - in, 9.6f - in, z }, { -16.1f + stern * 0.45f, 9.6f - in, z }, { -23.7f + in + stern, 4.6f - in * 0.5f, z }, { -23.7f + in + stern, -4.6f + in * 0.5f, z }, { -16.1f + stern * 0.45f, -9.6f + in, z } };
	};
	b.block({ house(10.35f, 0.3f, 2.6f), house(13.7f, 0.0f, 0.15f), house(14.35f, 0.5f, 0.1f) }, false);
	auto cut = [](float x, float waist, float top, float z1, float z2) { return Ring{ { x, waist, 10.2f }, { x, waist, z1 }, { x, top, z2 }, { x, -top, z2 }, { x, -waist, z1 }, { x, -waist, 10.2f } }; };
	b.block({ cut(11.0f, 4.3f, 4.0f, 11.7f, 12.1f), cut(7.4f, 4.6f, 3.9f, 12.4f, 13.4f), cut(-2.4f, 4.5f, 3.1f, 12.9f, 17.0f), cut(-4.8f, 4.5f, 3.1f, 12.9f, 16.9f), cut(-7.2f, 4.6f, 3.7f, 12.9f, 14.5f) });
	b.tint = kArmyCast;
	lid(b, -22.7f, -7.4f, -3.3f, 3.3f, 14.3f, 14.62f, 0.1f);
	paintedStar(b, { -11.4f, 0.0f, 14.68f }, kOnTop, kLeft, 2.6f);
	b.tint = kBore;
	sheet(b, { 11.06f, 0.0f, 11.1f }, kOnFront, kUp, 6.4f, 0.9f);
	for (int i = 0; i < 3; ++i)
		sheet(b, { -15.6f - 1.8f * static_cast<float>(i), 0.0f, 14.67f }, kOnTop, kLeft, 0.6f, 4.4f);
	b.tint = kArmyPale;
	for (int i = 0; i < 3; ++i)
		sheet(b, { -8.6f - 1.5f * static_cast<float>(i), 7.0f, 14.4f }, kOnTop, kLeft, 0.7f, 2.4f);
	b.tint = kTeam;
	lid(b, -4.0f, 0.1f, -1.3f, 1.3f, 15.8f, 17.7f, 0.3f);
	turret.use(kArmyTan, true); // the ends of the guns' axle
	b.turned({ -8.9f, 9.5f, 12.35f }, { -8.9f, 10.4f, 12.35f }, { { 0.0f, 1.5f }, { 1.0f, 1.3f }, { 1.0f, 0.0f } }, 6, false);
	b.tint = kBore;
	sheet(b, { -0.6f, 3.9f, 14.95f }, kOnLeft, unit({ 0.0f, -1.4f, 4.1f }), 3.4f, 1.1f);
	Copies radar{ b };
	for (const Overlord &o : all)
		radar.add(o.radar, o.radar, o.v.at - all[0].v.at);
	stand(b, all[0].v.at, 0.0f, 180.0f, 0.0f);
	radar.use(kWheelPale);
	lid(b, -1.8f, -1.2f, -0.3f, 0.3f, 17.6f, 18.6f);
	auto screen = [](float y, float out) { return Ring{ { out - 1.0f, y, 18.1f }, { out - 0.7f, y, 18.1f }, { out - 1.75f, y, 20.5f }, { out - 2.05f, y, 20.5f } }; };
	b.block({ screen(-2.6f, 0.55f), screen(0.0f, 0.0f), screen(2.6f, 0.55f) });
	Copies gun = everyOne(b, those, &Vehicle::gun);
	gun.use(kArmyCast, true);
	const V3 a = { -7.9f, 7.3f, 12.6f }, m = { 32.3f, 7.3f, 12.6f };
	b.turned(a, m, { { 0.0f, 2.0f }, { 0.31f, 2.0f } }, 6, false);
	b.turned(a, m, { { 0.32f, 1.45f }, { 0.86f, 1.15f } }, 6, false);
	b.tint = kTeam;
	b.turned(a, m, { { 0.29f, 2.02f }, { 0.295f, 2.25f }, { 0.32f, 2.25f }, { 0.34f, 1.4f } }, 6, false);
	b.turned(a, m, { { 0.85f, 1.1f }, { 0.855f, 1.65f }, { 1.0f, 1.4f }, { 1.0f, 0.0f } }, 6, false);
	b.tint = kBore;
	sheet(b, { 32.36f, 7.3f, 12.6f }, kOnFront, kUp, 1.5f, 1.5f);
}

struct Digger { const char *hull, *arms, *blade, *treads[2]; V3 at; };
void diggers(Builder &b, const std::vector<Digger> &all)
{
	const Tint plate = { 0.42f, 0.435f, 0.325f, 0.5f, 0.0f, Painted }, deep = { 0.24f, 0.245f, 0.185f, 0.55f, 0.0f, Smooth }, buff = { 0.56f, 0.53f, 0.42f, 0.5f, 0.0f, Smooth }, steel = { 0.40f, 0.38f, 0.35f, 0.34f, 0.7f };
	auto each = [&](const char *Digger::*which) {
		Copies c{ b };
		for (const Digger &d : all)
			c.add(d.*which, d.*which, d.at - all[0].at);
		stand(b, all[0].at, 0.0f, 180.0f, 0.0f);
		return c;
	};
	Copies hull = each(&Digger::hull);
	hull.use(plate);
	b.slab({ { 1.5f, 5.6f }, { 13.1f, 5.6f }, { 14.5f, 6.6f }, { 14.1f, 11.2f }, { 12.9f, 12.0f }, { 1.5f, 12.8f } }, -3.7f, 3.7f);
	b.box(-12.1f, 2.0f, -4.6f, 4.6f, 2.4f, 10.4f);
	b.slab({ { -7.3f, 16.4f }, { 1.9f, 16.4f }, { 1.6f, 17.1f }, { 0.9f, 17.4f }, { -6.5f, 17.4f }, { -7.3f, 17.1f } }, -4.6f, 4.6f);
	b.tint = kCanopy; // the cab's glass between its posts
	b.slab({ { -6.5f, 10.2f }, { 1.1f, 10.2f }, { 0.5f, 16.6f }, { -6.1f, 16.6f } }, -3.9f, 3.9f);
	b.tint = deep;
	grating(b, { 14.42f, 0.0f, 8.7f }, kOnFront, { -0.09f, 0.0f, 1.0f }, 5.4f, 3.6f, 4, plate);
	b.tint = kHazard;
	b.box(-13.2f, -12.0f, -4.6f, 4.6f, 3.0f, 5.0f);
	b.plaque({ -12.1f, 0.0f, 8.2f }, kOnBack, kUp, 7.2f, 1.4f, 0.12f);
	paintedStar(b, { -2.6f, 0.0f, 17.46f }, kRight, kFore, 2.6f);
	b.tint = steel;
	b.turned({ 5.6f, -1.6f, 12.0f }, { 5.6f, -1.6f, 16.6f }, { { 0.0f, 0.5f }, { 0.25f, 0.8f }, { 0.7f, 0.8f }, { 0.72f, 0.45f }, { 1.0f, 0.4f } }, 6);
	b.tint = kTeam;
	b.slab({ { 1.9f, 12.5f }, { 12.5f, 11.8f }, { 12.2f, 12.4f }, { 1.9f, 13.2f } }, -2.7f, 2.7f);
	hull.use(plate, true);
	for (float x : { -6.4f, -2.7f, 1.0f })
		b.slab({ { x - 0.35f, 10.2f }, { x + 0.35f, 10.2f }, { x + 0.35f - 0.07f * x, 16.6f }, { x - 0.35f - 0.07f * x, 16.6f } }, 3.4f, 4.15f);
	ledge(b, -12.0f, 8.0f, 3.7f, 5.6f, 6.8f, 8.9f);
	b.tint = deep;
	grating(b, { 7.3f, 3.76f, 9.6f }, kOnLeft, kUp, 6.0f, 2.4f, 3, plate);
	b.tint = kHazard;
	sheet(b, { -5.2f, 4.66f, 9.6f }, kOnLeft, kUp, 11.0f, 1.3f);
	b.tint = kLamp;
	b.plaque({ 1.95f, 3.3f, 16.4f }, kOnFront, kUp, 1.4f, 0.8f, 0.3f);
	b.tint = kTeam;
	b.slab({ { -10.1f, 2.0f }, { 9.9f, 2.0f }, { 9.9f, 3.4f }, { -10.1f, 3.9f } }, 8.4f, 9.3f);
	const Line way = { { -10.7f, 0.12f }, { 10.7f, 0.12f }, { 12.5f, 0.9f }, { 13.0f, 2.4f }, { 12.2f, 4.0f }, { 10.7f, 4.6f }, { 2.1f, 6.1f }, { -6.0f, 8.0f }, { -8.2f, 7.8f }, { -9.3f, 6.6f }, { -12.6f, 3.2f }, { -12.4f, 1.0f } };
	b.tint = kBehind;
	{
		Ring q;
		for (P2 p : way)
			q.push_back({ p.x * 0.98f, 7.95f, 0.15f + p.y * 0.96f });
		std::reverse(q.begin(), q.end());
		++b.shape;
		b.face(q);
	}
	struct Disc { float x, z, r; };
	for (const Disc &d : { Disc{ -10.7f, 2.25f, 1.8f }, Disc{ 10.7f, 2.25f, 1.8f }, Disc{ -7.1f, 5.8f, 1.85f }, Disc{ -5.0f, 1.6f, 1.25f }, Disc{ -1.4f, 1.6f, 1.25f }, Disc{ 2.2f, 1.6f, 1.25f }, Disc{ 5.8f, 1.6f, 1.25f } })
	{
		b.tint = kWheelPale;
		disc(b, { d.x, 8.1f, d.z }, d.r, 7);
		b.tint = deep;
		disc(b, { d.x, 8.2f, d.z }, d.r * 0.45f, 4);
	}
	for (size_t k = 0; k < 2u; ++k)
	{
		Copies treads{ b };
		for (const Digger &d : all)
		{
			b.on(d.treads[k], d.treads[k], nullptr, Track);
			treads.at.push_back({ b.part, d.at - all[0].at });
		}
		stand(b, all[0].at, 0.0f, 180.0f, 0.0f);
		treads.use(kPlain, true);
		std::vector<Stamp> one;
		for (const Stamp &s : b.stamps)
			if (s.flip == (k == 1u))
				one.push_back(s);
		trackBand(b, one, way, 5.0f, 8.3f, 0.4f, false);
	}
	Copies arms = each(&Digger::arms);
	arms.use(plate, true);
	b.slab({ { 9.5f, 8.9f }, { 10.7f, 8.6f }, { 17.4f, 6.2f }, { 18.0f, 7.6f }, { 11.5f, 11.4f }, { 9.7f, 11.4f } }, 4.1f, 5.2f);
	b.slab({ { 9.3f, 11.0f }, { 11.1f, 11.0f }, { 10.7f, 14.5f }, { 9.5f, 14.5f } }, 4.2f, 5.1f);
	b.tint = kHazard;
	sheet(b, { 13.9f, 5.27f, 8.65f }, unit({ -5.9f, 0.0f, 2.9f }), unit({ 2.9f, 0.0f, 5.9f }), 4.6f, 1.1f);
	b.tint = steel;
	b.rod({ 10.1f, 4.65f, 13.6f }, { 17.5f, 4.65f, 9.6f }, 0.42f, 6);
	Copies blade = each(&Digger::blade);
	blade.use(buff);
	b.slab({ { 21.1f, 2.8f }, { 22.5f, 2.8f }, { 20.9f, 5.0f }, { 20.4f, 7.4f }, { 20.8f, 9.8f }, { 22.1f, 11.9f }, { 21.3f, 12.6f }, { 19.7f, 10.2f }, { 19.2f, 7.4f }, { 19.6f, 4.8f } }, -8.6f, 8.6f);
	b.tint = steel;
	b.slab({ { 21.2f, 2.2f }, { 23.9f, 2.2f }, { 23.9f, 2.5f }, { 22.1f, 3.5f }, { 21.2f, 3.4f } }, -9.0f, 9.0f);
	for (int i = 0; i < 5; ++i)
	{
		const float y = -7.2f + 3.6f * static_cast<float>(i);
		b.block({ { { 23.0f, y - 0.9f, 2.1f }, { 23.0f, y + 0.9f, 2.1f }, { 23.0f, y + 0.9f, 3.0f }, { 23.0f, y - 0.9f, 3.0f } }, { { 26.1f, y - 0.3f, 2.1f }, { 26.1f, y + 0.3f, 2.1f }, { 26.1f, y + 0.3f, 2.3f }, { 26.1f, y - 0.3f, 2.3f } } }, false);
	}
	blade.use(buff, true);
	b.slab({ { 19.3f, 3.2f }, { 23.4f, 2.4f }, { 25.2f, 4.0f }, { 23.4f, 11.6f }, { 20.6f, 12.4f }, { 19.3f, 8.0f } }, 8.5f, 9.4f);
	b.tint = deep;
	b.slab({ { 17.7f, 5.4f }, { 19.9f, 4.4f }, { 19.5f, 7.4f }, { 20.0f, 10.4f }, { 17.9f, 9.8f } }, 4.2f, 5.0f);
}

void columnOnBridge(Builder &b)
{
	battlemasters(b, { { "CHASSIS", "TURRET01", "BARREL01", { -265.2f, -13.3f, 0.0f } }, { "CHASSIS01", "TURRET02", "BARREL02", { -283.5f, 12.9f, 0.0f } }, { "CHASSIS02", "TURRET04", "BARREL04", { -211.7f, 13.1f, 0.0f } }, { "CHASSIS03", "TURRET03", "BARREL03", { -228.9f, -9.8f, 0.0f } },
		{ "CHASSIS04", "TURRET06", "BARREL06", { -179.4f, 10.0f, 0.0f } }, { "CHASSIS05", "TURRET05", "BARREL05", { -161.1f, -9.3f, 0.0f } }, { "CHASSIS11", "TURRET10", "BARREL10", { -320.2f, 1.1f, 0.0f } }, { "CHASSIS12", "TURRET11", "BARREL11", { 153.4f, -8.6f, 0.0f } },
		{ "CHASSIS13", "TURRET12", "BARREL12", { 175.0f, 10.0f, 0.0f } }, { "CHASSIS14", "TURRET13", "BARREL13", { 234.7f, 10.0f, 0.0f } }, { "CHASSIS15", "TURRET14", "BARREL14", { 209.9f, -8.6f, 0.0f } }, { "CHASSIS16", "TURRET15", "BARREL15", { 274.9f, 10.0f, 0.0f } },
		{ "CHASSIS17", "TURRET16", "BARREL16", { 295.6f, -8.6f, 0.0f } }, { "CHASSIS18", "TURRET17", "BARREL17", { 112.0f, 2.1f, 0.0f } }, { "CHASSIS19", "TURRET18", "BARREL18", { 590.6f, -8.6f, 0.0f } }, { "CHASSIS20", "TURRET19", "BARREL19", { 653.6f, 10.0f, 0.0f } },
		{ "CHASSIS21", "TURRET20", "BARREL20", { 689.7f, -2.2f, 0.0f } }, { "CHASSIS22", "TURRET21", "BARREL21", { 637.0f, -8.6f, 0.0f } }, { "CHASSIS23", "TURRET22", "BARREL22", { 725.7f, 14.1f, 0.0f } }, { "CHASSIS24", "TURRET23", "BARREL23", { 759.4f, -13.3f, 1.8f } }, { "CHASSIS25", "TURRET24", "BARREL24", { 547.1f, 2.1f, 0.0f } } });
	overlords(b, { { { "CHASSIS06", "TURRET07", "BARREL07", { -98.7f, -6.3f, 0.0f } }, "RADARDISH01", { "TREADSL01", "TREADSR01", "TREADSL02", "TREADSR02" } }, { { "CHASSIS07", "TURRET08", "BARREL08", { -32.8f, 8.1f, 0.0f } }, "RADARDISH02", { "TREADSL03", "TREADSR03", "TREADSL04", "TREADSR04" } },
		{ { "CHASSIS08", "TURRET09", "BARREL09", { 33.1f, -8.7f, 0.0f } }, "RADARDISH03", { "TREADSL05", "TREADSR05", "TREADSL06", "TREADSR06" } }, { { "CHASSIS26", "TURRET25", "BARREL25", { 360.4f, 0.0f, 0.0f } }, "RADARDISH04", { "TREADSL09", "TREADSR01\t01", "TREADSL10", "TREADSR02\t01" } },
		{ { "CHASSIS27", "TURRET26", "BARREL26", { 426.3f, 9.3f, 0.0f } }, "RADARDISH05", { "TREADSL11", "TREADSR09", "TREADSL12", "TREADSR10" } }, { { "CHASSIS28", "TURRET27", "BARREL27", { 491.9f, -2.4f, 0.0f } }, "RADARDISH06", { "TREADSL13", "TREADSR11", "TREADSL14", "TREADSR12" } } });
	diggers(b, { { "CHASSIS09", "ARMS", "BUCKET", { "TREADSL07", "TREADSR07" }, { -408.2f, 8.2f, 0.0f } }, { "CHASSIS10", "ARMS01", "BUCKET01", { "TREADSL08", "TREADSR08" }, { -461.8f, -6.2f, 0.0f } } });
}

// ---- The soldiers who march over the bridge: our riflemen and rocketeers, in fewer pieces ------------------------
// Each kind is drawn once round the origin, in the pose its skeleton rests in, and seen where every man stands.

const Frame kMarcher = { "NICNSC", 7.93f, { -0.24f, 0.0f, 11.99f }, { -0.20f, 0.0f, 12.63f }, { -0.29f, 1.66f, 11.74f }, { -0.14f, 4.03f, 11.52f }, { 0.19f, 5.88f, 11.37f }, { -0.08f, 0.71f, 7.93f }, { 0.04f, 0.74f, 4.26f }, { -0.34f, 0.75f, 0.88f } };
const Frame kGunner = { "ROC", 7.93f, { -0.60f, 0.0f, 11.88f }, { -0.60f, 0.0f, 12.54f }, { -0.59f, 1.66f, 11.64f }, { -0.37f, 4.12f, 11.41f }, { 0.10f, 6.16f, 11.25f }, { -0.35f, 0.71f, 7.93f }, { -0.15f, 0.74f, 4.22f }, { -0.26f, 0.75f, 0.75f } };
const Tint kJade = printed(cloth(0.225f, 0.283f, 0.170f), 0.180f, 0.240f, 0.125f), kPadded = cloth(0.327f, 0.344f, 0.232f), kPiping = { 0.62f, 0.49f, 0.17f, 0.8f, 0.0f }, kCollar = { 0.50f, 0.085f, 0.065f, 0.8f, 0.0f }, kCrown = { 0.086f, 0.076f, 0.069f, 0.9f, 0.0f };
const Tint kSaddle = leather(0.235f, 0.155f, 0.095f), kPalm = leather(0.12f, 0.095f, 0.075f), kBoot = leather(0.045f, 0.034f, 0.026f), kRifleWood = { 0.47f, 0.265f, 0.11f, 0.55f, 0.0f }, kSkin = { 0.70f, 0.50f, 0.345f, 0.72f, 0.0f }, kDrab = { 0.175f, 0.25f, 0.125f, 0.5f, 0.0f };

struct Man { const char *who; float x, y; };
enum Limbs { Trunk, Head, ArmL, ArmR, LegL, LegR, Gun, HandL, HandR, LimbCount };
const char *partOf(size_t man, int limb)
{
	static const std::vector<std::string> s_names = [] {
		static const char *const limbs[LimbCount] = { "TRUNK", "HEAD", "ARML", "ARMR", "LEGL", "LEGR", "GUN", "HANDL", "HANDR" };
		std::vector<std::string> all;
		for (int i = 0; i < 24 * LimbCount; ++i)
			all.push_back("MAN" + std::to_string(i / LimbCount + 1) + limbs[i % LimbCount]);
		return all;
	}();
	return s_names[man * static_cast<size_t>(LimbCount) + static_cast<size_t>(limb)].c_str();
}
struct Squad
{
	Builder &b;
	const std::vector<Man> &men;
	size_t first; // the number of its first man
	std::vector<Stamp> at = {};

	// This part of every man, on that bone, and beyond a point, that way, on another.
	void add(int limb, const char *bone, const char *beyond = nullptr, V3 point = {}, V3 way = {}, bool flip = false, float soft = 0.6f)
	{
		for (size_t i = 0; i < men.size(); ++i)
		{
			const V3 move = { men[i].x, men[i].y, 0.0f };
			b.on(partOf(first + i, limb), std::string(men[i].who) + bone);
			if (beyond != nullptr)
			{
				const V3 w = { way.x, flip ? -way.y : way.y, way.z }, p = V3{ point.x, flip ? -point.y : point.y, point.z } + move;
				b.parts[static_cast<size_t>(b.part)].bends.push_back({ std::string(men[i].who) + beyond, { w.x, w.y, w.z, dot(p, w) }, soft });
			}
			at.push_back({ b.part, move, flip });
		}
	}
	void begin(int variant)
	{
		at.clear();
		b.variant = variant;
	}
	void use(Tint t)
	{
		b.tint = t;
		b.stamps = at;
	}
};
void marching(Builder &b, const Frame &f, const std::vector<Man> &men, size_t first, bool rockets)
{
	Squad s{ b, men, first };
	b.metre = 0.13f;
	b.plates = 9.0f;
	const float P = f.pelvis, N = f.neck.z, stout = rockets ? 1.08f : 1.04f, x = f.neck.x;
	const Tint legs = rockets ? cloth(0.288f, 0.288f, 0.254f) : cloth(0.339f, 0.353f, 0.285f);
	Dress d = { kJade, kJade, legs, kBoot, kPalm };
	d.boot = 2.6f;
	d.stout = stout;
	b.flesh.reset();
	const Sculpt &m = fleshOf(b, f, &d); // the same bodies as those who fight, their skin laid more coarsely
	s.begin(2);
	s.add(Trunk, "", rockets ? " SPINE1" : " SPINE", { 0.0f, 0.0f, P + 1.2f }, kUp, false, 1.4f);
	s.use(legs);
	{
		std::vector<Cut> all;
		for (float z : { P - 0.85f, P - 0.45f, P, P + 0.45f })
			all.push_back({ spine(f, z), kUp });
		lay(b, m.trunk, m.trunk, all, kFore, 14, 0.0f, true);
	}
	b.tint = kSaddle;
	trunk(b, f, { { P + 0.26f, 1.02f, 1.36f }, { P + 1.02f, 1.07f, 1.42f } }, stout, false, false, 8);
	b.tint = kPadded; // the padded waistcoat, its piping
	trunk(b, f, { { P + 1.12f, 1.12f, 1.42f }, { N - 1.5f, 1.21f, 1.55f }, { N - 0.5f, 1.05f, 1.42f }, { N - 0.05f, 0.70f, 0.85f } }, stout, false, false, 8);
	b.tint = kPiping;
	trunk(b, f, { { P + 0.98f, 1.17f, 1.47f }, { P + 1.26f, 1.20f, 1.50f } }, stout, false, false, 8);
	b.plaque({ x + 1.18f * stout, 0.0f, N - 1.5f }, kOnFront, kUp, 0.24f, 2.3f, 0.12f);
	b.tint = kCollar;
	swathe(b, m.trunk, { x + 0.05f, f.neck.y, 0.0f }, { { N - 0.42f, 0.90f, 1.20f, 0.14f }, { N - 0.12f, 0.88f, 1.0f, 0.12f }, { N + 0.18f, 0.78f, 0.76f, 0.06f, 0.05f }, { N + 0.40f, 0.60f, 0.56f, 0.05f, 0.08f } }, 0.05f, 4.0f, false, 14);
	if (rockets) // a quiver with two spare rockets
	{
		b.tint = kSaddle;
		lid(b, x - 2.15f, x - 1.10f, -1.05f, 1.05f, N - 3.0f, N - 0.9f);
		for (float y : { -0.52f, 0.52f })
		{
			b.tint = kDrab;
			b.turned({ x - 1.68f, y, N - 1.0f }, { x - 1.68f, y, N + 0.55f }, { { 0.0f, 0.36f }, { 1.0f, 0.36f } }, 5, false);
			b.tint = kCollar;
			b.turned({ x - 1.68f, y, N + 0.5f }, { x - 1.68f, y, N + 1.55f }, { { 0.0f, 0.46f }, { 1.0f, 0.0f } }, 5, false);
		}
	}
	else // a pack, his bedroll over it
	{
		b.tint = kSaddle;
		lid(b, x - 2.25f, x - 1.05f, -0.95f, 0.95f, N - 2.75f, N - 0.70f);
		b.tint = kTeamCloth;
		b.turned({ x - 1.74f, -1.55f, N - 0.32f }, { x - 1.74f, 1.55f, N - 0.32f }, { { 0.0f, 0.56f }, { 1.0f, 0.56f } }, 7);
	}
	b.tint = kSaddle; // pouches
	for (float y : { -0.85f, 0.85f })
		lid(b, f.hip.x + 0.6f, f.hip.x + 1.32f, y - 0.36f, y + 0.36f, P - 0.2f, P + 0.72f);

	s.begin(2);
	s.add(Head, " HEAD");
	const float hx = f.head.x + 0.08f, hz = f.head.z;
	auto round = [&](float h, float deep, float wide, float shift, float tilt) {
		Ring r = hoop({ hx + shift, 0.0f, hz + 0.6f + (h - 0.6f) * 0.95f }, kUp, kFore, deep * 0.90f, wide * 0.88f);
		for (V3 &p : r)
			p.z += (p.x - hx - shift) * tilt;
		return r;
	};
	s.use(kSkin);
	{
		const V3 c = { f.head.x + 0.12f, f.neck.y, f.head.z };
		b.skull = c + kUp * 0.64f;
		std::vector<Cut> all;
		for (float z : { -0.34f, -0.14f, 0.06f, 0.23f, 0.42f, 0.60f, 0.76f, 0.92f, 1.15f })
			all.push_back({ c + V3{ z < 0.1f ? 0.10f : 0.0f, 0.0f, z }, kUp });
		lay(b, m.head, m.head, all, kFore, 14, 0.5f);
		b.skull = { 0.0f, 0.0f, 0.0f };
	}
	if (rockets)
	{
		b.tint = kDrab;
		shell(b, f, {}, 14);
		b.tint = kTeamCloth;
		shellBand(b, f, {}, 0.98f, 1.26f, 0.10f, 0.045f);
	}
	else
	{
		b.tint = kCrown;
		b.skin({ round(0.42f, 0.84f, 0.77f, -0.12f, 0.75f), round(1.20f, 0.88f, 0.78f, -0.05f, 0.16f) }, false, false, 1.25f);
		b.tint = kTeamCloth;
		b.skin({ round(1.00f, 0.98f, 0.88f, -0.03f, 0.10f), round(1.78f, 1.10f, 1.00f, -0.05f, 0.12f), round(2.06f, 0.55f, 0.50f, -0.06f, 0.05f) }, false, true, 0.9f);
		b.block({ { { hx + 0.80f, -0.64f, hz + 1.05f }, { hx + 0.80f, 0.64f, hz + 1.05f }, { hx + 0.80f, 0.64f, hz + 1.22f }, { hx + 0.80f, -0.64f, hz + 1.22f } }, { { hx + 1.48f, -0.52f, hz + 0.92f }, { hx + 1.48f, 0.52f, hz + 0.92f }, { hx + 1.48f, 0.52f, hz + 1.02f }, { hx + 1.48f, -0.52f, hz + 1.02f } } }, false);
	}
	b.tint = kCollar;
	sheet(b, rockets ? onShell(f, {}, 0.0f, 1.22f, 0.07f) : V3{ hx + 0.98f, 0.0f, hz + 1.40f }, kOnFront, unit({ -0.1f, 0.0f, 1.0f }), 0.36f, 0.36f);

	// Arms and legs: what is drawn on the left is on the right too.
	const V3 S = f.shoulder, E = f.elbow, W = f.hand, along = unit(W - E);
	s.begin(1);
	if (rockets)
	{
		s.add(ArmL, " L UPPERA", " L FOREAR", E, along);
		s.add(ArmR, " R UPPERA", " R FOREAR", E, along, true);
	}
	else
	{
		s.add(ArmL, " L UPP", " L HAN", W - along * 0.3f, along);
		s.add(ArmR, " R UPP", " R HAN", W - along * 0.3f, along, true);
	}
	s.use(kJade);
	auto sleeve = [&](const std::vector<float> &at, float more) {
		std::vector<Cut> all;
		for (float q : at)
			all.push_back({ q <= 1.0f ? S + (E - S) * q : E + (W - E) * (q - 1.0f), q < 0.9f ? E - S : W - S, more });
		all.front().more = more > 0.0f ? -0.02f : 0.0f;
		all.back().more = more > 0.0f ? -0.02f : 0.04f;
		return all;
	};
	lay(b, m.arm, m.arm, sleeve({ -0.18f, 0.02f, 0.28f, 0.6f, 0.9f, 1.1f, 1.4f, 1.92f }, 0.0f), kUp, 10);
	b.tint = kTeamCloth;
	lay(b, m.arm, m.arm, sleeve({ 0.28f, 0.30f, 0.55f, 0.77f, 0.79f }, 0.065f), kUp, 10);
	if (rockets)
	{
		s.begin(5);
		s.add(HandL, " L HAND");
		s.add(HandR, " R HAND", nullptr, {}, {}, true);
	}
	s.use(kPalm);
	limb(b, W, W + kLeft, kUp, { { -0.40f, 0.42f, 0.44f }, { 0.0f, 0.30f, 0.34f }, { 0.45f, 0.24f, 0.42f }, { 0.95f, 0.22f, 0.40f, -0.12f }, { 1.25f, 0.13f, 0.30f, -0.34f } }, 5, false);

	s.begin(4);
	const V3 H = f.hip, K = f.knee, A = f.foot;
	s.add(LegL, rockets ? " L THIGH" : " L THI", rockets ? " L FOOT" : " L FOO", A + kUp * 0.3f, kUp * -1.0f);
	s.add(LegR, rockets ? " R THIGH" : " R THI", rockets ? " R FOOT" : " R FOO", A + kUp * 0.3f, kUp * -1.0f, true);
	s.use(legs);
	const V3 out = { 0.0f, 0.08f, 0.0f };
	auto shaft = [&](const std::vector<float> &at) {
		std::vector<Cut> all;
		for (float z : at)
			all.push_back({ z > K.z ? H + (K - H) * ((H.z - z) / (H.z - K.z)) + out * 0.7f : K + (A - K) * ((K.z - z) / (K.z - A.z)) + out * 0.7f, kUp * -1.0f });
		return all;
	};
	{
		std::vector<Cut> all = shaft({ P - 0.12f, P - 0.6f, P - 1.5f, P - 2.6f, K.z + 0.3f, K.z - 0.2f, K.z - 0.9f, 2.72f });
		all.front().more = -0.18f;
		all.back().more = 0.05f;
		lay(b, m.leg, m.leg, all, kFore, 11);
	}
	b.tint = kPadded; // leggings
	limb(b, K + out, A + out, kFore, { { 0.32f, 0.76f, 0.68f }, { 0.62f, 0.70f, 0.62f } }, 6, false, false);
	b.tint = kBoot;
	{
		Clay shoe = m.leg;
		shoe.also(m.foot);
		shoe.rough = 0.0f;
		std::vector<Cut> up = shaft({ 2.75f, 2.0f, 1.3f, A.z });
		for (Cut &c : up)
			c.more = 0.05f;
		lay(b, shoe, shoe, up, kFore, 10);
		std::vector<Cut> all;
		for (const auto &[at, z] : { std::pair{ -0.62f, 0.36f }, std::pair{ -0.36f, 0.46f }, std::pair{ 0.25f, 0.44f }, std::pair{ 0.95f, 0.31f }, std::pair{ 1.45f, 0.28f }, std::pair{ 1.72f, 0.26f } })
			all.push_back({ { A.x + at, A.y + 0.04f, z }, kFore });
		lay(b, m.foot, m.foot, all, kUp, 9, 0.0f, true, true);
	}
	if (rockets)
	{
		b.tint = kTeamCloth; // knee pads
		b.block({ { { K.x + 0.40f, K.y - 0.44f, K.z - 0.66f }, { K.x + 0.74f, K.y - 0.3f, K.z - 0.66f }, { K.x + 0.74f, K.y + 0.46f, K.z - 0.66f }, { K.x + 0.40f, K.y + 0.6f, K.z - 0.66f } }, { { K.x + 0.40f, K.y - 0.44f, K.z + 0.55f }, { K.x + 0.86f, K.y - 0.3f, K.z + 0.45f }, { K.x + 0.86f, K.y + 0.46f, K.z + 0.45f }, { K.x + 0.40f, K.y + 0.6f, K.z + 0.55f } } }, false);
	}
}
void riflemenOnBridge(Builder &b)
{
	static const std::vector<Man> men = { { "NICNSC_01", 0.1f, -13.5f }, { "NICNSC_02", -13.7f, -13.5f }, { "NICNSC_03", -26.4f, -12.8f }, { "NICNSC_04", -38.6f, -13.1f }, { "NICNSC_05", -50.5f, -13.1f }, { "NICNSC_09", -98.7f, -12.8f }, { "NICNSC_10", -110.2f, -12.9f }, { "NICNSC_11", -108.8f, 12.2f },
		{ "NICNSC_12", -97.8f, 12.2f }, { "NICNSC_13", -86.7f, 12.2f }, { "NICNSC_14", -75.0f, 12.2f }, { "NICNSC_15", -63.7f, 12.2f }, { "NICNSC_17", -39.1f, 12.2f }, { "NICNSC_18", -26.4f, 12.2f }, { "NICNSC_19", -14.3f, 12.2f }, { "NICNSC_20", 0.1f, 12.2f } };
	marching(b, kMarcher, men, 0u, false);
	std::vector<Stamp> guns;
	b.variant = 3;
	for (size_t i = 0; i < men.size(); ++i)
	{
		b.on(partOf(i, Gun), std::string("BONE-GUN") + (men[i].who + 6));
		guns.push_back({ b.part, { men[i].x, men[i].y, 0.0f } });
	}
	b.stamps = guns;
	b.origin = { -1.65f, -12.49f, 5.96f };
	b.tint = kRifleWood;
	b.slab({ { -2.9f, -0.75f }, { -0.55f, -0.30f }, { -0.55f, 0.20f }, { -2.9f, 0.10f } }, -0.22f, 0.22f);
	b.slab({ { 1.85f, -0.34f }, { 4.6f, -0.26f }, { 4.6f, 0.16f }, { 1.85f, 0.22f } }, -0.26f, 0.26f);
	b.tint = kArms;
	b.slab({ { -0.6f, -0.32f }, { 1.95f, -0.32f }, { 1.95f, 0.36f }, { -0.6f, 0.40f } }, -0.24f, 0.24f);
	b.slab({ { 0.86f, -1.42f }, { 1.46f, -1.46f }, { 1.50f, -0.25f }, { 0.86f, -0.25f } }, -0.17f, 0.17f);
	b.turned({ 4.5f, 0.0f, -0.04f }, { 7.45f, 0.0f, -0.04f }, { { 0.0f, 0.16f }, { 1.0f, 0.19f } }, 5);
	b.level();
}
void rocketeersOnBridge(Builder &b)
{
	static const std::vector<Man> men = { { "ROC_01", 0.05f, 35.8f }, { "ROC_02", -16.45f, 35.8f }, { "ROC_03", -32.95f, 36.0f }, { "ROC_04", -49.15f, 36.1f }, { "ROC_05", -65.85f, 36.5f }, { "ROC_06", -81.85f, 36.7f }, { "ROC_07", -97.95f, 36.8f }, { "ROC_08", -114.05f, 37.1f } };
	marching(b, kGunner, men, 16u, true);
	std::vector<Stamp> guns;
	b.variant = 3;
	for (size_t i = 0; i < men.size(); ++i)
	{
		b.on(partOf(16u + i, Gun), std::string("BONE_ROKT") + (men[i].who + 3));
		guns.push_back({ b.part, { men[i].x, men[i].y, 0.0f } });
	}
	b.stamps = guns;
	b.origin = { -1.96f, -10.38f, 10.68f };
	auto tube = [&](float x0, float x1, const Line &p, int n) { b.turned({ x0, 0.0f, 0.0f }, { x1, 0.0f, 0.0f }, p, n, false); };
	b.tint = kDrab;
	tube(-2.6f, 6.6f, { { 0.0f, 0.62f }, { 1.0f, 0.64f } }, 8);
	b.tint = kTeamCloth;
	tube(-3.5f, -2.5f, { { 0.3f, 0.0f }, { 0.0f, 0.95f }, { 1.0f, 0.66f } }, 7);
	b.tint = kPiping;
	tube(5.6f, 6.5f, { { 0.0f, 0.70f }, { 1.0f, 0.74f } }, 8);
	b.tint = kCollar;
	tube(6.5f, 8.4f, { { 0.0f, 0.72f }, { 0.35f, 0.58f }, { 1.0f, 0.0f } }, 7);
	b.tint = kStock;
	b.slab({ { 0.0f, -1.52f }, { 0.42f, -1.47f }, { 0.62f, -0.5f }, { 0.12f, -0.5f } }, -0.17f, 0.17f);
	b.slab({ { 3.1f, -1.42f }, { 3.5f, -1.42f }, { 3.5f, -0.5f }, { 3.1f, -0.5f } }, -0.17f, 0.17f);
	b.tint = kArms; // the sight, on the left
	b.box(1.2f, 2.5f, 0.55f, 1.20f, 0.28f, 0.90f);
	b.level();
}
void soldiersOnBridge(Builder &b)
{
	riflemenOnBridge(b);
	rocketeersOnBridge(b);
}

// ---- The train that falls with its bridge: an engine, two box cars, a coal car, a caboose ------------------------
// Every girder, plate and vehicle that flies by itself is a part on its own joint.

Tint painted(float r, float g, float b, float rust, float rough = 0.5f, Kind kind = Smooth) { return { r, g, b, rough, 0.1f, kind, 0.0f, 0.0f, 0.0f, 0.0f, rust }; }
const Tint kTruss = { 0.115f, 0.16f, 0.20f, 0.5f, 0.2f, Sheet, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f }, kTrussThin = { 0.13f, 0.175f, 0.215f, 0.5f, 0.2f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.35f }, kBogieIron = { 0.40f, 0.22f, 0.15f, 0.75f, 0.2f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.6f }, kDarkIron = { 0.12f, 0.115f, 0.11f, 0.8f, 0.2f };

// A steel member of box section between two points of a side of the bridge.
void member(Builder &b, V3 from, V3 to, float w, float h)
{
	const V3 along = unit(to - from), side = std::fabs(along.y) > 0.9f ? kFore : kLeft, over = unit(cross(along, side)) * (h * 0.5f), s = side * (w * 0.5f);
	auto ring = [&](V3 p) { return Ring{ p - s - over, p + s - over, p + s + over, p - s + over }; };
	b.block({ ring(from), ring(to) }, false, false);
}
// The plates that hold the members of a side together where they meet.
void gusset(Builder &b, V3 at, float r)
{
	for (float s : { 1.0f, -1.0f })
		b.plaque(at + kLeft * (s * 1.35f), s > 0.0f ? kOnLeft : kFore, kUp, { { -r, -r * 0.5f }, { -r * 0.5f, -r }, { r * 0.5f, -r }, { r, -r * 0.5f }, { r, r * 0.5f }, { r * 0.5f, r }, { -r * 0.5f, r }, { -r, r * 0.5f } }, 0.4f);
}
void trussBridge(Builder &b)
{
	const float right = -16.4f, left = 17.2f;
	struct Node { float x, z; };
	const Node top[11] = { { -201.6f, 0.0f }, { -163.0f, 43.0f }, { -125.0f, 54.0f }, { -86.0f, 60.6f }, { -46.6f, 64.6f }, { -8.4f, 65.8f }, { 29.7f, 64.6f }, { 67.8f, 60.6f }, { 104.0f, 54.0f }, { 142.0f, 43.0f }, { 184.6f, 0.0f } };
	// On which joints the members of each side hang: along the top to the next node, upright, slanting to the next.
	static const char *const chords[2][10] = { { "BOX03", "BOX03", "BOX03", "MESH23", "MESH03", "MESH07", "MESH16", "BOX03", "BOX03", "BOX03" }, { "BOX03", "BOX03", "BOX03", "MESH13", "MESH12", "MESH06", "MESH24", "BOX03", "BOX03", "BOX03" } };
	static const char *const posts[2][11] = { { "BOX03", "BOX03", "BOX03", "MESH23", "MESH02", "MESH09", "MESH17", "BOX03", "BOX03", "BOX03", "BOX03" }, { "BOX03", "BOX03", "BOX03", "MESH23", "MESH14", "MESH10", "MESH18", "BOX03", "BOX03", "BOX03", "BOX03" } };
	static const char *const slants[2][10] = { { "BOX03", "BOX03", "MESH23", "MESH22", "MESH11", "MESH05", "MESH19", "BOX03", "BOX03", "BOX03" }, { "BOX03", "BOX03", "MESH23", "MESH21", "MESH10", "MESH08", "MESH25", "BOX03", "BOX03", "BOX03" } };
	static const char *const portals[11] = { "BOX03", "BOX03", "BOX03", "MESH23", "MESH03", "MESH10", "MESH15", "BOX03", "BOX03", "BOX03", "BOX03" };
	for (int k = 0; k < 2; ++k)
	{
		const float y = k ? left : right;
		for (int i = 0; i < 10; ++i)
		{
			const V3 p = { top[i].x, y, top[i].z }, q = { top[i + 1].x, y, top[i + 1].z };
			b.on(chords[k][i], chords[k][i]);
			b.tint = kTruss;
			member(b, p, q, 3.2f, 2.8f);
			if (i > 0)
				gusset(b, p - kUp * 0.8f, 3.4f);
			if (i > 0 && i < 9)
			{
				b.on(slants[k][i], slants[k][i]);
				b.tint = kTruss;
				const bool falls = (i & 1) != 0; // from the top of this node to the foot of the next, or the other way
				member(b, { p.x, y, falls ? p.z : -1.0f }, { q.x, y, falls ? -1.0f : q.z }, 1.7f, 2.2f);
			}
		}
		for (int i = 1; i < 10; ++i)
		{
			b.on(posts[k][i], posts[k][i]);
			b.tint = kTrussThin;
			member(b, { top[i].x, y, -1.0f }, { top[i].x, y, top[i].z }, 2.0f, 2.0f);
		}
	}
	for (int i = 1; i < 10; ++i) // girders across, high over the track, and crosses between them
	{
		const float x = top[i].x, z = top[i].z;
		b.on(portals[i], portals[i]);
		b.tint = kTrussThin;
		cage(b, { { x, right, z - 8.6f }, { x, right, z - 0.6f } }, { { x, left, z - 8.6f }, { x, left, z - 0.6f } }, 5, 0.6f, true);
		if (i < 9 && i != 5)
		{
			strut(b, { x, right, z }, { top[i + 1].x, left, top[i + 1].z }, 0.55f);
			strut(b, { x, left, z }, { top[i + 1].x, right, top[i + 1].z }, 0.55f);
		}
	}
	// What it stands on: half an arch under each end.
	b.on("BOX03", "BOX03");
	for (float s : { 1.0f, -1.0f })
	{
		auto at = [&](float in, float y, float z) { return V3{ s > 0.0f ? 184.6f - in : -201.6f + in, y, z }; };
		for (float y : { right, left })
		{
			b.tint = kTruss;
			member(b, at(0.0f, y, -96.0f), at(0.0f, y, -3.0f), 3.2f, 4.2f);
			member(b, at(15.0f, y, -96.0f), at(42.0f, y, -40.0f), 2.6f, 2.8f);
			member(b, at(42.0f, y, -40.0f), at(80.0f, y, -18.0f), 2.6f, 2.8f);
			member(b, at(80.0f, y, -18.0f), at(117.0f, y, -4.0f), 2.6f, 2.6f);
			for (float z : { -40.0f, -94.0f })
				member(b, at(0.0f, y, z), at(z < -50.0f ? 15.0f : 42.0f, y, z), 1.8f, 2.0f);
			gusset(b, at(42.0f, y, -40.0f), 3.6f);
			gusset(b, at(80.0f, y, -18.0f), 3.0f);
			b.tint = kTrussThin;
			member(b, at(0.0f, y, -3.0f), at(42.0f, y, -40.0f), 1.5f, 1.8f);
			member(b, at(42.0f, y, -3.0f), at(42.0f, y, -40.0f), 1.8f, 1.8f);
			member(b, at(42.0f, y, -3.0f), at(80.0f, y, -18.0f), 1.4f, 1.6f);
			member(b, at(80.0f, y, -3.0f), at(80.0f, y, -18.0f), 1.6f, 1.6f);
			member(b, at(0.0f, y, -94.0f), at(34.0f, y, -56.0f), 1.2f, 1.4f);
		}
		b.tint = kTrussThin;
		for (P2 p : { P2{ 0.0f, -40.0f }, P2{ 0.0f, -94.0f }, P2{ 15.0f, -94.0f }, P2{ 42.0f, -40.0f }, P2{ 80.0f, -18.0f } })
			member(b, at(p.x, right, p.y), at(p.x, left, p.y), 1.8f, 1.8f);
		for (float z : { -40.0f, -94.0f })
			for (float t : { 1.0f, -1.0f })
				strut(b, at(0.0f, t > 0.0f ? right : left, z), at(0.0f, t > 0.0f ? left : right, z + (z < -50.0f ? 54.0f : 36.0f)), 0.7f);
		for (float t : { 1.0f, -1.0f })
			strut(b, at(42.0f, t > 0.0f ? right : left, -40.0f), at(80.0f, t > 0.0f ? left : right, -18.0f), 0.6f);
	}
	// The deck, in the pieces it breaks into: plates on cross beams, girders along the edges, sleepers, rails.
	struct Piece { const char *joint; float x0, x1; };
	for (const Piece &p : { Piece{ "BOX03", -203.6f, -83.4f }, Piece{ "MESH20", -83.4f, -57.2f }, Piece{ "OBJECT01", -57.2f, -8.4f }, Piece{ "MESH01", -8.4f, 40.4f }, Piece{ "OBJECT02", 40.4f, 66.5f }, Piece{ "BOX03", 66.5f, 186.7f } })
	{
		b.on(p.joint, p.joint);
		b.tint = { 0.38f, 0.385f, 0.375f, 0.85f, 0.1f, Sheet, 0.0f, 0.0f, 0.0f, 0.0f, 0.45f };
		b.box(p.x0, p.x1, -17.4f, 17.9f, -2.2f, -1.2f);
		b.tint = kTruss;
		b.box(p.x0, p.x1, -18.6f, -16.8f, -4.9f, -0.2f);
		b.box(p.x0, p.x1, 17.2f, 19.0f, -4.9f, -0.2f);
		const int beams = std::max(static_cast<int>((p.x1 - p.x0) / 12.0f), 2), sleepers = static_cast<int>((p.x1 - p.x0) / 4.05f);
		b.stamps.clear();
		for (int i = 0; i < beams; ++i)
			b.stamps.push_back({ b.part, { p.x0 + (p.x1 - p.x0) * (static_cast<float>(i) + 0.5f) / static_cast<float>(beams), 0.0f, 0.0f } });
		b.tint = kTrussThin;
		b.box(-0.8f, 0.8f, -16.8f, 17.2f, -4.4f, -2.2f);
		b.stamps.clear();
		for (int i = 0; i < sleepers; ++i)
			b.stamps.push_back({ b.part, { p.x0 + (p.x1 - p.x0) * (static_cast<float>(i) + 0.5f) / static_cast<float>(sleepers), 0.0f, 0.0f } });
		b.tint = { 0.43f, 0.385f, 0.32f, 0.9f, 0.0f, Wood };
		lid(b, -1.15f, 1.15f, -10.4f, 9.8f, -1.2f, -0.75f);
		b.use(painted(0.50f, 0.50f, 0.50f, 0.35f, 0.35f));
		for (float y : { -6.7f, 6.1f })
			lid(b, p.x0, p.x1, y - 0.45f, y + 0.45f, -0.75f, 0.02f, 0.0f);
	}
	// Pipes and stringers that come loose under it.
	struct Loose { const char *joint; V3 from, to; };
	for (const Loose &l : { Loose{ "CYLINDER01", { 52.6f, 15.2f, -2.8f }, { 75.0f, 17.2f, -2.2f } }, Loose{ "CYLINDER02", { 52.9f, -16.0f, -3.6f }, { 75.0f, -16.0f, -2.6f } }, Loose{ "CYLINDER03", { 49.0f, -1.2f, -2.8f }, { 79.0f, 2.8f, -2.4f } }, Loose{ "CYLINDER04", { -59.5f, 2.2f, -2.8f }, { -37.1f, 4.1f, -2.2f } }, Loose{ "CYLINDER05", { -59.6f, -9.2f, -3.2f }, { -37.3f, -11.4f, -2.6f } }, Loose{ "CYLINDER06", { -63.6f, 11.1f, -2.9f }, { -33.4f, 14.3f, -2.4f } } })
	{
		b.on(l.joint, l.joint);
		b.tint = kTrussThin;
		b.turned(l.from, l.to, { { 0.0f, 1.0f }, { 1.0f, 1.0f } }, 8);
	}
}

// A cross-section at x, given by its left half from below upwards (y, z).
Ring bay(float x, const Line &half)
{
	Ring r;
	for (P2 p : half)
		r.push_back({ x, p.x, p.y });
	for (auto p = half.rbegin(); p != half.rend(); ++p)
		if (p->x > 1e-4f)
			r.push_back({ x, -p->x, p->y });
	return r;
}
// Seen at each of these places along x, on both sides: a wheel on the rails.
void railWheels(Builder &b, const std::vector<float> &at, float r, int sides, Tint rim)
{
	b.stamps.clear();
	for (float x : at)
		for (float s : { 1.0f, -1.0f })
			b.stamps.push_back({ b.part, { x, s * 6.4f, r }, s < 0.0f });
	b.tint = rim;
	b.turned({ 0.0f, -0.5f, 0.0f }, { 0.0f, 0.5f, 0.0f }, { { 0.0f, r * 1.05f }, { 0.28f, r * 1.05f }, { 0.3f, r }, { 1.0f, r * 0.98f }, { 1.0f, r * 0.78f }, { 0.75f, r * 0.72f }, { 1.05f, 0.0f } }, sides, false);
	b.use(rim);
}
// What every car rides on: two bogies, a beam, couplers.
void carBed(Builder &b, float half, float bogie)
{
	railWheels(b, { bogie - 3.6f, bogie + 3.6f, -bogie - 3.6f, -bogie + 3.6f }, 2.3f, 10, painted(0.26f, 0.21f, 0.185f, 0.3f));
	for (float x : { bogie, -bogie })
	{
		b.use(kBogieIron, true);
		b.slab({ { x - 4.8f, 1.5f }, { x - 2.0f, 1.2f }, { x + 2.0f, 1.2f }, { x + 4.8f, 1.5f }, { x + 4.9f, 3.3f }, { x + 2.8f, 4.4f }, { x - 2.8f, 4.4f }, { x - 4.9f, 3.3f } }, 7.0f, 7.6f);
		for (float w : { -3.6f, 3.6f })
			b.box(x + w - 0.8f, x + w + 0.8f, 7.5f, 8.1f, 1.5f, 3.0f);
		b.use(kBogieIron);
		b.box(x - 4.4f, x + 4.4f, -6.6f, 6.6f, 2.8f, 4.2f);
	}
	b.box(-half - 2.6f, half + 2.6f, -1.6f, 1.6f, 3.2f, 5.0f);
	for (float s : { 1.0f, -1.0f }) // hooks
		b.box(std::min(s * (half + 2.4f), s * (half + 4.2f)), std::max(s * (half + 2.4f), s * (half + 4.2f)), -0.9f, 0.9f, 3.0f, 4.7f);
}
void boxCarAt(Builder &b, const char *joint, float x)
{
	const Tint wall = painted(0.60f, 0.385f, 0.375f, 0.3f, 0.65f), rib = painted(0.66f, 0.46f, 0.45f, 0.25f, 0.6f), roof = painted(0.60f, 0.38f, 0.36f, 0.3f, 0.6f), sill = painted(0.50f, 0.43f, 0.58f, 0.2f);
	b.on(joint, joint);
	b.aim({ x, -0.6f, 0.0f }, 0.0f);
	b.middle = b.origin;
	carBed(b, 28.4f, 21.0f);
	b.use(wall);
	b.box(-28.6f, 28.6f, -7.0f, 7.0f, 5.6f, 23.0f);
	b.use(roof);
	b.block({ bay(-29.0f, { { 7.5f, 22.6f }, { 7.5f, 23.2f }, { 4.2f, 24.2f }, { 0.0f, 24.6f } }), bay(29.0f, { { 7.5f, 22.6f }, { 7.5f, 23.2f }, { 4.2f, 24.2f }, { 0.0f, 24.6f } }) });
	b.use(rib, true);
	for (float z : { 7.5f, 9.4f, 11.3f, 13.2f, 15.1f, 17.0f, 18.9f, 20.8f })
		b.plaque({ 0.0f, 7.0f, z + 0.5f }, kOnLeft, kUp, 57.0f, 0.8f, 0.3f);
	b.use(sill, true);
	b.box(-28.9f, 28.9f, 6.6f, 7.6f, 5.2f, 6.9f);
	for (float t : { -28.4f, 28.4f })
		b.box(t - 0.5f, t + 0.5f, 6.4f, 7.5f, 5.5f, 22.8f);
	b.use(rib, true);
	for (float y : { 2.6f, 5.0f })
		b.box(-29.1f, 29.1f, y - 0.25f, y + 0.25f, 23.6f, y > 4.0f ? 24.3f : 24.7f);
	b.use(rib);
	for (float s : { 1.0f, -1.0f })
		for (float z : { 7.6f, 10.6f, 13.6f, 16.6f, 19.6f })
			b.plaque({ s * 28.6f, 0.0f, z }, s > 0.0f ? kOnFront : kOnBack, kUp, 12.4f, 0.9f, 0.3f);
	b.use({ 0.40f, 0.29f, 0.17f, 0.9f, 0.0f, Wood }); // a boarded walk, a cooler on it
	b.box(-29.2f, 29.2f, -1.3f, 1.3f, 24.7f, 25.0f);
	b.use(kWhiteTin);
	b.box(-24.0f, -16.8f, -2.6f, 2.6f, 24.6f, 25.8f, 0.1f);
	b.louvre({ -20.4f, 0.0f, 25.8f }, kRight, kFore, 4.2f, 6.0f, 6, 0.14f);
	b.use(painted(0.62f, 0.60f, 0.56f, 0.4f, 0.7f), true); // a board that says what it carries
	b.plaque({ -18.4f, 7.2f, 14.4f }, kOnLeft, kUp, 12.0f, 4.4f, 0.4f, 0.08f);
	b.use({ 0.24f, 0.20f, 0.19f, 0.7f });
	for (float s : { 1.0f, -1.0f })
		b.stencil({ -18.4f, s * 7.64f, 14.4f }, s > 0.0f ? kOnLeft : kFore, kUp, 2.4f, "3082");
	b.use(kDarkIron);
	for (float s : { 1.0f, -1.0f })
	{
		const float e = s * 29.2f;
		for (float y : { 3.0f, 5.4f })
			strut(b, { e, s * y, 5.4f }, { e, s * y, 23.6f }, 0.2f);
		for (int i = 0; i < 9; ++i)
			strut(b, { e, s * 3.0f, 6.6f + 2.0f * static_cast<float>(i) }, { e, s * 5.4f, 6.6f + 2.0f * static_cast<float>(i) }, 0.16f);
	}
}
void coalCarAt(Builder &b, const char *joint, float x)
{
	const Tint steel = painted(0.56f, 0.57f, 0.65f, 0.25f), pale = painted(0.68f, 0.68f, 0.76f, 0.22f), coal = { 0.12f, 0.25f, 0.30f, 0.35f, 0.1f, Stone, 0.03f, 0.06f, 0.075f };
	b.on(joint, joint);
	b.aim({ x, -1.0f, 0.0f }, 0.0f);
	b.middle = b.origin;
	carBed(b, 28.4f, 20.4f);
	b.use(steel);
	b.loft({ rectAt(-23.6f, 23.6f, -6.6f, 6.6f, 5.6f), rectAt(-28.6f, 28.6f, -7.6f, 7.6f, 22.2f), rectAt(-27.8f, 27.8f, -6.9f, 6.9f, 22.2f), rectAt(-27.4f, 27.4f, -6.8f, 6.8f, 20.0f) }, true, false);
	b.use(pale, true);
	b.box(-29.2f, 29.2f, 7.0f, 8.2f, 21.6f, 22.8f, 0.1f);
	b.box(-23.8f, 23.8f, 6.2f, 7.2f, 5.2f, 6.6f);
	for (int i = 0; i < 5; ++i)
	{
		const float t = -20.0f + 10.0f * static_cast<float>(i);
		b.block({ rectAt(t - 0.8f, t + 0.8f, 6.2f, 7.3f, 5.4f), rectAt(t * 1.12f - 0.8f, t * 1.12f + 0.8f, 7.2f, 8.2f, 22.0f) });
	}
	b.use(pale);
	for (float s : { 1.0f, -1.0f })
	{
		b.box(s * 28.6f - 0.7f, s * 28.6f + 0.7f, -8.1f, 8.1f, 21.6f, 22.8f, 0.1f);
		for (float y : { -3.6f, 3.6f })
			b.block({ rectAt(s * 23.7f - 0.4f, s * 23.7f + 0.4f, y - 0.5f, y + 0.5f, 5.6f), rectAt(s * 28.7f - 0.4f, s * 28.7f + 0.4f, y - 0.5f, y + 0.5f, 22.0f) });
	}
	b.use(kBogieIron); // chutes under the floor
	for (float t : { -7.0f, 7.0f })
		b.block({ rectAt(t - 1.8f, t + 1.8f, -3.4f, 3.4f, 2.4f), rectAt(t - 4.6f, t + 4.6f, -4.8f, 4.8f, 5.7f) });
	Rings heap; // the coal: a heap with its ridge along the middle
	for (int i = 0; i <= 11; ++i)
	{
		const float t = static_cast<float>(i) / 11.0f, ridge = 2.9f * std::pow(std::sin(3.1415927f * t) + 1e-5f, 0.7f);
		Ring r = { { -27.6f + 55.2f * t, 7.0f, 19.5f } };
		for (int k = 0; k <= 7; ++k)
		{
			const float u = static_cast<float>(k) / 7.0f, up = std::pow(std::sin(3.1415927f * u) + 1e-5f, 0.8f);
			r.push_back({ -27.6f + 55.2f * t + (k % 7 && i % 11 ? 1.6f * (chance(i, k) - 0.5f) : 0.0f), 7.0f * (1.0f - 2.0f * u), 21.4f + ridge * up + (k % 7 ? 0.8f * (chance(k, i + 40) - 0.5f) : 0.0f) });
		}
		r.push_back({ -27.6f + 55.2f * t, -7.0f, 19.5f });
		heap.push_back(r);
	}
	b.use(coal);
	b.skin(heap, true, true, 0.4f);
	b.use({ 0.20f, 0.40f, 0.47f, 0.25f, 0.1f }); // lumps that glint
	b.stamps.clear();
	for (int i = 0; i < 34; ++i)
	{
		const float t = 0.06f + 0.88f * chance(i, 71), u = 0.12f + 0.76f * chance(i, 72);
		b.stamps.push_back({ b.part, { -27.6f + 55.2f * t, 7.0f * (1.0f - 2.0f * u), 21.5f + 2.9f * std::pow(std::sin(3.1415927f * t), 0.7f) * std::pow(std::sin(3.1415927f * u), 0.8f) } });
	}
	b.block({ { { -1.1f, -0.6f, -0.3f }, { 0.6f, -0.9f, -0.3f }, { 1.0f, 0.4f, -0.3f }, { -0.3f, 0.9f, -0.3f } }, { { -0.5f, -0.4f, 0.7f }, { 0.4f, -0.5f, 0.6f }, { 0.5f, 0.2f, 0.75f }, { -0.2f, 0.4f, 0.8f } } }, false);
	b.use(coal);
}
void cabooseAt(Builder &b, const char *joint, float x)
{
	const Tint red = { 0.36f, 0.09f, 0.085f, 0.7f, 0.0f, Wood }, roof = painted(0.56f, 0.13f, 0.11f, 0.35f), edge = painted(0.70f, 0.24f, 0.18f, 0.2f), cream = { 0.76f, 0.66f, 0.55f, 0.75f, 0.0f, Wood }, iron = painted(0.30f, 0.33f, 0.28f, 0.3f), trim = painted(0.17f, 0.16f, 0.18f, 0.1f);
	b.on(joint, joint);
	b.aim({ x, -0.1f, 0.0f }, 0.0f);
	b.middle = b.origin;
	carBed(b, 24.6f, 20.4f);
	b.use(red);
	b.box(-21.4f, 21.4f, -7.2f, 7.2f, 5.4f, 20.4f);
	b.use(cream);
	b.box(-21.5f, 21.5f, -7.3f, 7.3f, 15.0f, 19.4f);
	b.use(edge, true);
	b.box(-21.6f, 21.6f, 7.2f, 7.6f, 14.6f, 15.2f);
	b.box(-21.6f, 21.6f, 7.1f, 7.5f, 5.2f, 6.0f);
	auto window = [&](V3 at, V3 right, float w, float h, bool sides) {
		b.use(trim, sides);
		b.plaque(at, right, kUp, w, h, 0.25f);
		b.tint = kPane;
		sheet(b, at + unit(cross(right, kUp)) * 0.3f, right, kUp, w - 0.7f, h - 0.7f);
		b.tint = trim;
		b.plaque(at, right, kUp, 0.3f, h, 0.4f);
	};
	for (float t : { -15.0f, 0.0f, 15.0f })
		window({ t, 7.3f, 17.2f }, kOnLeft, 3.6f, 3.0f, true);
	auto tent = [&](float t, float half, float w, float low, float high) { // a shallow roof with an eave all round
		b.use(roof);
		b.block({ bay(t - half, { { w, low }, { w, low + 0.6f }, { 0.0f, high } }), bay(t + half, { { w, low }, { w, low + 0.6f }, { 0.0f, high } }) });
		b.use(edge, true);
		b.box(t - half - 0.1f, t + half + 0.1f, w - 0.3f, w + 0.2f, low - 0.2f, low + 0.7f);
		for (float k : { 0.38f, 0.72f })
			b.block({ { { t - half, w * k - 0.2f, high - (high - low - 0.6f) * k - 0.1f }, { t - half, w * k + 0.2f, high - (high - low - 0.6f) * k - 0.1f }, { t - half, w * k, high - (high - low - 0.6f) * k + 0.35f } }, { { t + half, w * k - 0.2f, high - (high - low - 0.6f) * k - 0.1f }, { t + half, w * k + 0.2f, high - (high - low - 0.6f) * k - 0.1f }, { t + half, w * k, high - (high - low - 0.6f) * k + 0.35f } } });
	};
	tent(0.0f, 25.0f, 9.6f, 19.8f, 22.8f);
	b.use(red); // the lookout
	b.box(-8.6f, 7.4f, -6.4f, 6.4f, 21.0f, 26.4f);
	for (float t : { -5.0f, 4.0f })
		window({ t, 6.4f, 24.6f }, kOnLeft, 2.4f, 2.6f, true);
	for (float y : { -3.0f, 3.0f })
	{
		window({ 7.4f, y, 24.8f }, kOnFront, 2.8f, 2.4f, false);
		window({ -8.6f, y, 24.8f }, kOnBack, 2.8f, 2.4f, false);
	}
	tent(-0.6f, 9.8f, 9.0f, 25.8f, 28.2f);
	b.use(kBlack);
	b.turned({ 3.6f, 0.0f, 27.2f }, { 3.6f, 0.0f, 28.5f }, { { 0.0f, 2.8f }, { 1.0f, 2.9f }, { 1.0f, 2.4f }, { 0.4f, 0.0f } }, 12, false);
	for (float s : { 1.0f, -1.0f }) // porches
	{
		auto slab = [&](float from, float to, float y0, float y1, float z0, float z1) { b.box(std::min(s * from, s * to), std::max(s * from, s * to), y0, y1, z0, z1); };
		b.use(iron);
		slab(21.4f, 25.6f, -8.0f, 8.0f, 5.4f, 6.0f);
		b.use(iron, true);
		slab(25.0f, 25.5f, 7.4f, 7.9f, 6.0f, 20.0f);
		slab(25.1f, 25.4f, 1.4f, 7.6f, 10.0f, 10.4f);
		for (float y : { 1.4f, 3.4f, 5.4f })
			slab(25.1f, 25.4f, y, y + 0.3f, 6.0f, 10.0f);
		for (int i = 0; i < 3; ++i)
			slab(21.8f, 25.2f, 7.8f + 0.9f * static_cast<float>(i), 8.9f + 0.9f * static_cast<float>(i), 4.8f - 1.4f * static_cast<float>(i), 5.1f - 1.4f * static_cast<float>(i));
		b.use(trim);
		b.plaque({ s * 21.5f, 0.0f, 11.0f }, s > 0.0f ? kOnFront : kOnBack, kUp, 4.2f, 9.8f, 0.2f);
		b.tint = kPane;
		b.plaque({ s * 21.7f, 0.0f, 13.0f }, s > 0.0f ? kOnFront : kOnBack, kUp, 2.6f, 4.0f, 0.1f);
	}
	b.on("FAN", "FAN");
	b.use(kWhiteTin);
	for (int i = 0; i < 4; ++i)
	{
		b.aim({ -810.9f, -1.5f, 28.55f }, 0.0f, 90.0f * static_cast<float>(i), 12.0f);
		b.plate({ { 0.2f, -0.3f }, { 2.2f, -0.8f }, { 2.5f, 0.0f }, { 2.2f, 0.8f }, { 0.2f, 0.3f } }, -0.06f, 0.06f);
	}
	b.level();
}
void engineAt(Builder &b, const char *joint, float x)
{
	const Tint shell = { 0.44f, 0.46f, 0.41f, 0.45f, 0.25f, Sheet, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f }, dark = { 0.20f, 0.235f, 0.215f, 0.5f, 0.25f, Sheet, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f }, red = painted(0.78f, 0.06f, 0.045f, 0.05f), frame = painted(0.12f, 0.165f, 0.175f, 0.2f), blue = painted(0.22f, 0.27f, 0.36f, 0.15f), steel = painted(0.50f, 0.50f, 0.48f, 0.15f), white = painted(0.80f, 0.79f, 0.74f, 0.08f);
	b.on(joint, joint);
	b.aim({ x, -0.1f, 0.0f }, 0.0f);
	b.middle = b.origin;
	b.use(frame);
	b.box(-37.0f, 31.0f, -4.6f, 4.6f, 4.0f, 9.6f);
	auto shrunk = [](const Line &l, float k, float z) { Line o; for (P2 p : l) o.push_back({ p.x * k, z + (p.y - z) * k }); return o; };
	const Line barrel = { { 6.6f, 9.0f }, { 7.55f, 11.0f }, { 7.6f, 17.4f }, { 6.0f, 20.4f }, { 3.4f, 22.4f }, { 0.0f, 23.0f } }, hood = { { 7.0f, 9.0f }, { 7.95f, 11.0f }, { 8.0f, 17.8f }, { 6.6f, 21.2f }, { 3.8f, 23.4f }, { 0.0f, 24.0f } };
	b.use(shell);
	b.skin({ bay(-25.6f, barrel), bay(9.0f, barrel) }, true, false, 0.5f);
	b.skin({ bay(8.2f, hood), bay(26.6f, hood), bay(30.2f, shrunk(hood, 0.92f, 14.6f)), bay(33.0f, shrunk(hood, 0.70f, 15.2f)), bay(34.4f, shrunk(hood, 0.46f, 15.6f)) }, true, true, 0.5f);
	b.use(dark);
	for (float t : { -21.0f, -8.0f, 4.0f })
		b.skin({ bay(t - 0.4f, shrunk(barrel, 1.02f, 16.0f)), bay(t + 0.4f, shrunk(barrel, 1.02f, 16.0f)) }, true, true, 0.5f);
	b.use(red, true);
	b.box(-25.6f, 8.3f, 7.4f, 7.8f, 13.0f, 16.2f);
	b.block({ { { 8.3f, 7.8f, 13.0f }, { 8.3f, 8.2f, 13.0f }, { 8.3f, 8.2f, 16.2f }, { 8.3f, 7.8f, 16.2f } }, { { 26.6f, 7.8f, 13.0f }, { 26.6f, 8.2f, 13.0f }, { 26.6f, 8.2f, 16.2f }, { 26.6f, 7.8f, 16.2f } }, { { 30.3f, 7.2f, 13.0f }, { 30.3f, 7.6f, 13.0f }, { 30.3f, 7.6f, 16.2f }, { 30.3f, 7.2f, 16.2f } } });
	b.use(steel, true); // a handrail
	b.rod({ -25.0f, 7.3f, 19.0f }, { 7.8f, 7.3f, 19.0f }, 0.18f, 4);
	b.use(dark); // chimney and domes
	b.turned({ 19.3f, 0.0f, 22.8f }, { 19.3f, 0.0f, 25.2f }, { { 0.0f, 3.0f }, { 0.35f, 2.2f }, { 0.8f, 1.9f }, { 0.85f, 2.3f }, { 1.0f, 2.3f }, { 1.0f, 1.6f } }, 12, false);
	for (float t : { 0.5f, -15.7f })
		b.turned({ t, 0.0f, 21.9f }, { t, 0.0f, 25.2f }, { { 0.0f, 2.8f }, { 0.3f, 2.2f }, { 0.76f, 2.2f }, { 1.0f, 1.4f }, { 1.0f, 0.0f } }, 12, false);
	b.use(kBore);
	b.turned({ 19.3f, 0.0f, 24.0f }, { 19.3f, 0.0f, 25.0f }, { { 0.0f, 1.7f }, { 1.0f, 1.65f } }, 12);
	b.use(kBronze); // a bell
	b.turned({ -7.6f, 0.0f, 22.8f }, { -7.6f, 0.0f, 25.0f }, { { 0.0f, 0.3f }, { 0.3f, 1.0f }, { 0.75f, 0.7f }, { 1.0f, 0.15f } }, 8);
	b.use(frame);
	b.box(29.6f, 32.2f, -7.6f, 7.6f, 7.6f, 9.4f);
	b.use(steel); // the plough that clears the rails
	for (int i = -5; i <= 5; ++i)
	{
		const float y = 1.34f * static_cast<float>(i), far = 37.2f - 0.75f * std::fabs(static_cast<float>(i));
		b.block({ { { 31.8f, y * 0.92f - 0.42f, 8.7f }, { 32.6f, y * 0.92f - 0.42f, 8.7f }, { 32.6f, y * 0.92f + 0.42f, 8.7f }, { 31.8f, y * 0.92f + 0.42f, 8.7f } }, { { far - 0.8f, y - 0.42f, 0.9f }, { far, y - 0.42f, 0.9f }, { far, y + 0.42f, 0.9f }, { far - 0.8f, y + 0.42f, 0.9f } } });
	}
	b.use(steel, true);
	b.block({ { { 37.3f, 0.0f, 0.7f }, { 36.4f, 0.0f, 0.7f }, { 32.6f, 7.4f, 0.7f }, { 33.6f, 7.4f, 0.7f } }, { { 37.2f, 0.0f, 1.5f }, { 36.3f, 0.0f, 1.5f }, { 32.5f, 7.4f, 1.5f }, { 33.5f, 7.4f, 1.5f } } });
	b.use(blue, true); // cylinders and rods
	b.turned({ 31.2f, 8.3f, 7.4f }, { 21.4f, 8.3f, 7.4f }, { { 0.0f, 2.3f }, { 0.12f, 2.3f }, { 0.13f, 2.05f }, { 0.87f, 2.05f }, { 0.88f, 2.3f }, { 1.0f, 2.3f } }, 10);
	b.turned({ 30.4f, 8.5f, 10.5f }, { 22.2f, 8.5f, 10.5f }, { { 0.0f, 1.05f }, { 1.0f, 1.05f } }, 8);
	b.use(steel, true);
	b.rod({ 21.6f, 8.3f, 7.4f }, { 14.8f, 8.3f, 7.0f }, 0.4f, 5);
	b.box(13.6f, 16.0f, 7.7f, 8.9f, 6.2f, 7.9f);
	b.block({ { { 14.8f, 7.9f, 6.5f }, { 14.8f, 8.5f, 6.5f }, { 14.8f, 8.5f, 7.6f }, { 14.8f, 7.9f, 7.6f } }, { { 0.3f, 7.9f, 5.1f }, { 0.3f, 8.5f, 5.1f }, { 0.3f, 8.5f, 6.3f }, { 0.3f, 7.9f, 6.3f } } });
	b.box(-12.0f, 12.0f, 7.35f, 7.85f, 5.2f, 6.2f);
	b.use(frame, true); // a running board over the wheels
	b.box(-25.6f, 21.0f, 4.6f, 8.2f, 9.3f, 9.8f);
	b.use(dark); // the cab
	b.box(-38.6f, -25.6f, -8.0f, 8.0f, 9.2f, 20.4f);
	b.use(white, true);
	b.plaque({ -32.2f, 8.0f, 14.7f }, kOnLeft, kUp, 9.0f, 6.0f, 0.2f);
	b.tint = kPane;
	for (float t : { -34.3f, -30.1f })
		b.plaque({ t, 8.2f, 14.7f }, kOnLeft, kUp, 3.6f, 5.0f, 0.06f);
	b.use(white);
	b.plaque({ -38.6f, 0.0f, 14.7f }, kOnBack, kUp, 9.4f, 6.0f, 0.2f);
	b.tint = kPane;
	for (float y : { -2.2f, 2.2f })
		b.plaque({ -38.8f, y, 14.7f }, kOnBack, kUp, 3.8f, 5.0f, 0.06f);
	const Line roof = { { 10.5f, 19.0f }, { 10.6f, 19.9f }, { 6.2f, 23.3f }, { 0.0f, 24.3f } };
	b.use(dark);
	b.block({ bay(-39.0f, roof), bay(-24.9f, roof) });
	b.box(-35.0f, -29.0f, -2.6f, 2.6f, 24.0f, 24.9f);
	b.use(kBogieIron);
	b.box(-37.4f, -30.0f, -1.4f, 1.4f, 3.0f, 5.4f);
	const Tint rim = painted(0.60f, 0.60f, 0.54f, 0.15f);
	railWheels(b, { 28.4f, 19.4f, -21.0f, -27.6f }, 2.6f, 10, rim);
	railWheels(b, { 10.9f, 0.3f, -11.0f }, 4.35f, 16, rim);
	b.stamps.clear();
	for (float t : { 10.9f, 0.3f, -11.0f }) // the dark between the drivers' spokes
		for (float s : { 1.0f, -1.0f })
			for (int i = 0; i < 8; ++i)
			{
				const float a = 0.7853982f * static_cast<float>(i);
				b.stamps.push_back({ b.part, { t + 2.35f * std::cos(a), s * 6.4f, 4.35f + 2.35f * std::sin(a) }, s < 0.0f });
			}
	b.tint = kBore;
	b.plaque({ 0.0f, 0.42f, 0.0f }, kOnLeft, kUp, { { -0.55f, 0.0f }, { 0.0f, -0.6f }, { 0.55f, 0.0f }, { 0.0f, 0.6f } }, 0.12f);
	b.on("MESH26", "MESH26"); // the hook its train hangs on
	b.use(kBogieIron);
	b.box(-595.2f, -588.0f, -0.6f, 1.2f, 2.8f, 4.4f);
	b.box(-593.8f, -592.0f, -2.6f, 3.2f, 2.8f, 4.4f);
	b.on("MESH28", "MESH28"); // the lamp in its ring
	b.use(kBlack);
	b.turned({ -524.4f, -0.1f, 15.5f }, { -521.6f, -0.1f, 15.5f }, { { 0.0f, 3.6f }, { 0.5f, 3.4f }, { 0.6f, 2.9f }, { 1.0f, 2.8f }, { 1.0f, 2.3f } }, 14, false);
	b.use(kLamp);
	b.turned({ -522.4f, -0.1f, 15.5f }, { -521.4f, -0.1f, 15.5f }, { { 0.0f, 2.4f }, { 0.6f, 2.2f }, { 1.0f, 0.0f } }, 14, false);
}
void trainAndBridge(Builder &b)
{
	begin(b);
	b.metre = 0.2f;
	engineAt(b, "NGON02", -557.0f);
	boxCarAt(b, "BOX110", -626.0f);
	boxCarAt(b, "BOX111", -689.0f);
	coalCarAt(b, "BOX14", -751.6f);
	cabooseAt(b, "BOX32", -814.7f);
	trussBridge(b);
}

// ---- The carrier that breaks in two, eight Raptors on its deck -------------------------------------------------
// Bow and stern are a part each and meet along a jagged tear; its torn edges show only when they come apart.

const float kDeckTop = 47.4f;
const Line kTear = { { -30.0f, -90.3f }, { -4.0f, -84.0f }, { 18.0f, -58.0f }, { 44.0f, -44.0f }, { 70.0f, -22.0f }, { 34.0f, -6.0f }, { 22.0f, 12.0f }, { 31.0f, 32.0f }, { 12.0f, 43.9f } };

// How wide its hull is at a height, how far the bow and the stern reach there.
struct Beam { float right, left, bow, stern; };
Beam beamAt(float z)
{
	const struct { float z; Beam at; } tell[4] = { { 0.0f, { -42.0f, 34.0f, -280.0f, 270.0f } }, { 4.6f, { -45.0f, 37.0f, -276.0f, 270.0f } }, { 26.0f, { -48.0f, 39.0f, -262.0f, 266.0f } }, { 38.0f, { -50.0f, 40.0f, -254.0f, 262.0f } } };
	int i = 0;
	while (i < 2 && z > tell[i + 1].z)
		++i;
	const Beam &a = tell[i].at, &c = tell[i + 1].at;
	const float t = (z - tell[i].z) / (tell[i + 1].z - tell[i].z);
	return { a.right + (c.right - a.right) * t, a.left + (c.left - a.left) * t, a.bow + (c.bow - a.bow) * t, a.stern + (c.stern - a.stern) * t };
}
// The tear through the hull at a height, from its right side to its left.
Ring tearAt(float z)
{
	const Beam w = beamAt(z);
	Ring r;
	for (size_t i = 0; i < kTear.size(); ++i)
		r.push_back({ kTear[i].x * 0.8f + 6.0f * std::sin(0.31f * z + 2.1f * static_cast<float>(i)), w.right + (w.left - w.right) * (kTear[i].y - kTear.front().y) / (kTear.back().y - kTear.front().y), z });
	return r;
}
// Which side of the tear a place on the deck is on.
bool onBow(P2 p)
{
	size_t i = 0;
	while (i + 2u < kTear.size() && p.y > kTear[i + 1u].y)
		++i;
	return p.x < kTear[i].x + (kTear[i + 1u].x - kTear[i].x) * (p.y - kTear[i].y) / (kTear[i + 1u].y - kTear[i].y);
}
// A wall between outlines that lie above each other, from one of their corners to another.
void wall(Builder &b, const Rings &levels, size_t from, size_t to)
{
	for (size_t i = from; i < to; ++i)
		for (size_t k = 0; k + 1u < levels.size(); ++k)
		{
			const Ring &low = levels[k], &high = levels[k + 1u];
			++b.shape;
			b.face({ low[i], low[(i + 1u) % low.size()], high[(i + 1u) % low.size()], high[i] });
		}
}
// A painted line on the deck: each half carries its share.
void deckLine(Builder &b, P2 from, P2 to, float w)
{
	const float l = std::hypot(to.x - from.x, to.y - from.y), nx = -(to.y - from.y) / l * w * 0.5f, ny = (to.x - from.x) / l * w * 0.5f, z = kDeckTop + 0.12f;
	auto at = [&](float t) { return P2{ from.x + (to.x - from.x) * t, from.y + (to.y - from.y) * t }; };
	const int steps = std::max(static_cast<int>(l / 2.0f), 1);
	const Tint was = b.tint;
	float begun = 0.0f;
	for (int i = 1; i <= steps; ++i)
	{
		const float t = static_cast<float>(i) / static_cast<float>(steps);
		const bool here = onBow(at(begun + 0.01f / l));
		if (i < steps && onBow(at(t)) == here)
			continue;
		const P2 p = at(begun), q = at(t);
		b.on(here ? "BOW" : "STERN", here ? "BOW" : "STERN");
		b.tint = was;
		++b.shape;
		b.face({ { p.x - nx, p.y - ny, z }, { q.x - nx, q.y - ny, z }, { q.x + nx, q.y + ny, z }, { p.x + nx, p.y + ny, z } });
		begun = t;
	}
}
// Two lines with rungs between them.
void deckLadder(Builder &b, P2 from, P2 to, float w, float step)
{
	const float l = std::hypot(to.x - from.x, to.y - from.y);
	const P2 along = { (to.x - from.x) / l, (to.y - from.y) / l }, side = { -along.y * w * 0.5f, along.x * w * 0.5f };
	for (float s : { 1.0f, -1.0f })
		deckLine(b, { from.x + side.x * s, from.y + side.y * s }, { to.x + side.x * s, to.y + side.y * s }, 0.6f);
	for (float t = step * 0.5f; t < l; t += step)
	{
		const P2 p = { from.x + along.x * t, from.y + along.y * t };
		deckLine(b, { p.x - side.x, p.y - side.y }, { p.x + side.x, p.y + side.y }, 0.6f);
	}
}
void brokenHull(Builder &b)
{
	const Tint hull = { 0.44f, 0.435f, 0.40f, 0.6f, 0.1f, Painted }, side = { 0.33f, 0.335f, 0.335f, 0.6f, 0.1f, Painted }, deck = { 0.165f, 0.17f, 0.18f, 0.93f, 0.0f, Ground }, red = { 0.20f, 0.085f, 0.07f, 0.8f, 0.0f, Painted }, torn = { 0.055f, 0.05f, 0.048f, 0.9f }, ragged = { 0.24f, 0.17f, 0.125f, 0.7f, 0.3f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f };
	const float bayRight = -14.7f, bayLeft = 21.6f, bayFront = 222.0f, bayFloor = 26.0f;
	const Line bowPlan = { { -48.0f, -90.0f }, { -150.0f, -52.6f }, { -225.0f, -50.0f }, { -240.0f, -43.0f }, { -265.0f, 0.0f }, { -241.0f, 34.0f }, { -225.0f, 38.0f }, { -93.0f, 40.0f }, { -44.0f, 41.6f } }; // from the tear's right end round the bow
	const Line sternPlan = { { 120.0f, -93.0f }, { 223.0f, -93.0f }, { 249.0f, -76.0f }, { 262.0f, -56.0f }, { 262.0f, bayRight }, { bayFront, bayRight }, { bayFront, bayLeft }, { 262.0f, bayLeft }, { 249.0f, 38.0f }, { 223.0f, 55.0f }, { 30.0f, 45.0f } };
	for (bool bow : { true, false })
	{
		b.on(bow ? "BOW" : "STERN", bow ? "BOW" : "STERN");
		// The hull at a height: first the tear, then on round the end of the ship. bay: with the lift's bay cut into the stern.
		auto outline = [&](float z, bool bay) {
			const Beam w = beamAt(z);
			Ring r = tearAt(z);
			if (bow)
				for (V3 p : Ring{ { -190.0f, w.left - 3.0f, z }, { w.bow + 32.0f, w.left - 14.0f, z }, { w.bow, 0.0f, z }, { w.bow + 32.0f, w.right + 12.0f, z }, { -190.0f, w.right, z } })
					r.push_back(p);
			else
			{
				std::reverse(r.begin(), r.end());
				const float in = bay ? bayFront : w.stern;
				for (V3 p : Ring{ { w.stern, w.right, z }, { w.stern, bayRight, z }, { in, bayRight, z }, { in, bayLeft, z }, { w.stern, bayLeft, z }, { w.stern, w.left - 13.0f, z }, { w.stern - 22.0f, w.left + 6.0f, z } })
					r.push_back(p);
			}
			return r;
		};
		const Rings low = { outline(4.6f, false), outline(15.0f, false), outline(bayFloor, false) }, high = { outline(bayFloor, true), outline(38.0f, true) }, foot = { outline(0.0f, false), outline(4.6f, false) };
		const size_t cut = kTear.size() - 1u, all = foot[0].size();
		b.tint = red;
		wall(b, foot, cut, all);
		b.tint = hull;
		wall(b, low, cut, all);
		wall(b, high, cut, all);
		b.tint = side;
		++b.shape;
		b.face(high[1]);
		b.tint = torn;
		wall(b, foot, 0, cut);
		wall(b, low, 0, cut);
		wall(b, high, 0, cut);
		b.tint = ragged; // its decks, torn, stand out into the other half
		for (float z : { 4.6f, 15.0f, 26.0f, 37.0f })
		{
			const Ring t = tearAt(z);
			const float out = bow ? 1.6f : -1.6f;
			for (size_t i = 1; i + 2u < t.size(); ++i)
				b.block({ { t[i], t[i] + kFore * out, t[i] + kFore * out + kUp * 0.9f, t[i] + kUp * 0.9f }, { t[i + 1u], t[i + 1u] + kFore * out, t[i + 1u] + kFore * out + kUp * 0.9f, t[i + 1u] + kUp * 0.9f } });
			for (size_t i = 2; i + 2u < t.size(); i += 2u)
				strut(b, t[i] + V3{ -out, 1.5f, -2.0f }, t[i] + V3{ out * (2.2f + 2.0f * chance(static_cast<int>(i), static_cast<int>(z))), 2.6f, -3.0f }, 0.5f);
		}
		// The flight deck: a slab whose edges lean in downwards.
		Line plan = kTear;
		if (!bow)
			std::reverse(plan.begin(), plan.end());
		if (bow)
			plan.insert(plan.end(), bowPlan.rbegin(), bowPlan.rend());
		else
			plan.insert(plan.end(), sternPlan.begin(), sternPlan.end());
		Line under = plan;
		for (size_t i = 0; i < under.size(); ++i)
			if (bow || i <= cut || i < cut + 6u || i > cut + 9u)
				under[i] = { plan[i].x * (i > cut ? 0.985f : 1.0f), (plan[i].y + 5.0f) * 0.90f - 5.0f };
		const Rings slab = { flat(under, 38.0f), flat(plan, 43.0f), flat(plan, kDeckTop) };
		b.tint = side;
		wall(b, slab, cut, plan.size());
		Ring bottom = slab[0];
		std::reverse(bottom.begin(), bottom.end());
		++b.shape;
		b.face(bottom);
		b.tint = torn;
		wall(b, slab, 0, cut);
		b.tint = deck;
		b.plates = 3.4f;
		++b.shape;
		b.face(slab[2]);
		b.plates = 3.0f;
		// A pale coaming round it, a dark gallery with a rail below.
		for (size_t i = cut; i < plan.size(); ++i)
		{
			const P2 p = plan[i], q = plan[(i + 1u) % plan.size()];
			const float l = std::hypot(q.x - p.x, q.y - p.y);
			const V3 in = { -(q.y - p.y) / l * 1.8f, (q.x - p.x) / l * 1.8f, 0.0f }, a = { p.x, p.y, kDeckTop }, c = { q.x, q.y, kDeckTop };
			b.tint = hull;
			b.block({ { a, a + in, a + in + kUp * 0.7f, a + kUp * 0.7f }, { c, c + in, c + in + kUp * 0.7f, c + kUp * 0.7f } });
			b.tint = kDarkIron;
			const V3 n = in * -0.12f;
			++b.shape;
			b.face({ a + n - kUp * 3.6f, c + n - kUp * 3.6f, c + n - kUp * 1.4f, a + n - kUp * 1.4f });
		}
		// Badges, ports, the anchors.
		for (float s : { -1.0f, 1.0f })
		{
			const V3 right = s > 0.0f ? kOnLeft : kFore;
			auto skin = [&](float z, float x) { return (s > 0.0f ? beamAt(z).left - (x < 0.0f ? 2.6f : -6.0f * (x - 12.0f) / 254.0f) : beamAt(z).right) + s * 0.1f; };
			const float x = bow ? -160.0f : 92.0f;
			b.tint = hull;
			b.badge({ x, skin(15.0f, x) + s * 0.4f, 15.0f }, right, unit({ 0.0f, s * 0.13f, 1.0f }), 7.6f);
			b.tint = kBlack;
			for (float t : bow ? std::vector<float>{ -124.0f, -60.0f } : std::vector<float>{ 60.0f, 136.0f, 190.0f, 250.0f })
				for (float z : { 11.0f, 15.0f, 19.0f })
					b.plaque({ t, skin(z, t) - s * 0.4f, z }, right, kUp, 6.0f, 1.8f, 0.9f);
			if (bow)
			{
				b.tint = kIron;
				b.plaque({ -222.0f, s > 0.0f ? 27.0f : -38.5f, 20.0f }, right, kUp, 5.0f, 8.0f, 5.0f, 0.4f);
			}
		}
	}
	// The stern: two feet at the water, the bay with the hangar's mouth in it.
	b.on("STERN", "STERN");
	b.tint = hull;
	for (float y : { -34.0f, 12.0f })
		b.block({ rectAt(262.0f, 281.6f, y - 12.0f, y + 12.0f, 0.0f), rectAt(262.0f, 280.0f, y - 12.0f, y + 12.0f, 5.0f), rectAt(262.0f, 267.0f, y - 11.0f, y + 11.0f, 25.0f) });
	b.tint = { 0.37f, 0.385f, 0.33f, 0.75f, 0.1f, Sheet };
	b.box(bayFront, 265.0f, bayRight, bayLeft, bayFloor - 0.5f, bayFloor + 0.3f);
	b.tint = { 0.66f, 0.37f, 0.20f, 0.7f };
	b.plaque({ bayFront, (bayRight + bayLeft) * 0.5f, 36.4f }, kOnFront, kUp, 33.0f, 19.6f, 0.4f);
	b.tint = kBore;
	b.plaque({ bayFront + 0.4f, (bayRight + bayLeft) * 0.5f, 36.0f }, kOnFront, kUp, 30.6f, 17.6f, 0.15f);
	b.tint = kBlack;
	for (float z : { 18.0f, 22.0f, 26.0f, 30.0f })
		b.plaque({ beamAt(z).stern - 0.4f, -38.0f, z }, kOnFront, kUp, 6.0f, 1.8f, 0.8f);
	// Catwalks along the sides, what lies on them.
	const struct { const char *part, *cask; float x0, x1, out, in, bottle; } walk[3] = { { "STERN", "HOUSECOLOR10", 10.0f, 100.0f, -106.0f, -90.0f, 43.0f }, { "BOW", "HOUSECOLOR11", -110.0f, -52.0f, 53.0f, 38.0f, -82.0f }, { "BOW", "HOUSECOLOR11", -200.0f, -134.0f, 52.4f, 36.0f, -164.8f } };
	for (const auto &w : walk)
	{
		const bool right = w.out < 0.0f;
		const float d = right ? 1.0f : -1.0f, y = (w.in + w.out) * 0.5f - d * 2.4f, root = right ? -46.0f : 34.0f;
		b.on(w.part, w.part);
		b.tint = side;
		b.block({ { { w.x0, root, 22.0f }, { w.x1, root, 22.0f }, { w.x1 - 4.0f, w.in - d * 4.0f, 29.0f }, { w.x0 + 4.0f, w.in - d * 4.0f, 29.0f } }, { { w.x0, root, 33.0f }, { w.x1, root, 33.0f }, { w.x1 - 8.0f, w.out, 33.0f }, { w.x0 + 8.0f, w.out, 33.0f } }, { { w.x0, root, 34.2f }, { w.x1, root, 34.2f }, { w.x1 - 8.0f, w.out, 34.2f }, { w.x0 + 8.0f, w.out, 34.2f } } });
		b.tint = kSteel;
		for (float z : { 36.0f, 38.0f })
			strut(b, { w.x0 + 8.0f, w.out + d * 0.5f, z }, { w.x1 - 8.0f, w.out + d * 0.5f, z }, 0.18f);
		for (int i = 0; i <= 8; ++i)
		{
			const float x = w.x0 + 8.0f + (w.x1 - w.x0 - 16.0f) * static_cast<float>(i) / 8.0f;
			strut(b, { x, w.out + d * 0.5f, 34.0f }, { x, w.out + d * 0.5f, 38.2f }, 0.2f);
		}
		b.tint = { 0.30f, 0.33f, 0.20f, 0.8f, 0.0f, Wood };
		b.box(w.bottle - 14.0f, w.bottle - 4.0f, y - 3.0f, y + 3.0f, 34.2f, 38.4f, 0.2f);
		b.on(w.cask, w.cask);
		b.tint = kTeam;
		b.turned({ w.bottle, y, 36.8f }, { w.bottle + 14.0f, y, 36.8f }, { { 0.0f, 2.0f }, { 0.04f, 2.5f }, { 0.96f, 2.5f }, { 1.0f, 2.0f } }, 10);
	}
}
// Everything painted on the flight deck.
void deckPaint(Builder &b)
{
	const Tint deck = { 0.165f, 0.17f, 0.18f, 0.93f, 0.0f, Ground };
	auto onDeck = [&](Tint t) { t.r2 = deck.r; t.g2 = deck.g; t.b2 = deck.b; return t; };
	const Tint white = onDeck(kWhiteLine), yellow = onDeck(kYellowLine);
	b.on("BOW", "BOW");
	b.tint = { 0.115f, 0.12f, 0.128f, 0.93f, 0.0f, Ground }; // scorched by what is launched there
	++b.shape;
	b.face({ { -236.0f, -28.0f, kDeckTop + 0.05f }, { -84.0f, -15.0f, kDeckTop + 0.05f }, { -84.0f, 24.0f, kDeckTop + 0.05f }, { -236.0f, 7.0f, kDeckTop + 0.05f } });
	b.tint = white;
	deckLadder(b, { 255.0f, -20.0f }, { -140.0f, -51.0f }, 4.6f, 9.0f);
	deckLadder(b, { 252.0f, -70.0f }, { -42.0f, -84.0f }, 2.6f, 12.0f);
	deckLadder(b, { -86.0f, 31.0f }, { -240.0f, 15.0f }, 3.4f, 8.0f);
	deckLadder(b, { -86.0f, -21.4f }, { -238.0f, -36.0f }, 3.4f, 8.0f);
	deckLine(b, { 253.0f, -34.0f }, { -6.0f, -57.0f }, 1.7f);
	deckLine(b, { 253.0f, -61.0f }, { 20.0f, -75.0f }, 1.7f);
	deckLine(b, { -88.0f, 17.5f }, { -243.0f, 1.4f }, 1.7f);
	deckLine(b, { -88.0f, -9.3f }, { -243.0f, -24.7f }, 1.7f);
	for (int i = 0; i < 9; ++i) // where aircraft stand
	{
		const float x = 145.0f - 26.2f * static_cast<float>(i), y = 0.7f * static_cast<float>(i);
		for (float s : { 0.0f, 5.0f, 10.0f, 15.0f })
		{
			deckLine(b, { x + s, 30.0f - y }, { x + s, 40.0f - y }, 1.5f);
			deckLine(b, { x + s, 2.0f - y }, { x + s, 12.0f - y }, 1.5f);
		}
	}
	for (int i = 0; i < 12; ++i) // a field nobody parks on
	{
		const float x = -54.0f - 5.0f * static_cast<float>(i), end = -76.0f + 1.6f * static_cast<float>(i);
		deckLine(b, { x, -58.0f }, { x, end }, 1.4f);
	}
	deckLine(b, { -52.0f, -57.6f }, { -112.0f, -57.6f }, 0.8f);
	b.tint = yellow;
	for (float x : { -30.6f, -41.0f })
		deckLine(b, { x, -81.0f }, { x, -51.0f }, 1.0f);
	for (int i = 0; i <= 6; ++i)
		deckLine(b, { -41.0f, -81.0f + 5.0f * static_cast<float>(i) }, { -30.6f, -81.0f + 5.0f * static_cast<float>(i) }, 0.9f);
	for (float x : { -238.6f, -243.4f })
		deckLine(b, { x, -36.0f }, { x, 16.0f }, 0.9f);
	for (int i = 0; i <= 8; ++i)
		deckLine(b, { -243.4f, -36.0f + 6.5f * static_cast<float>(i) }, { -238.6f, -36.0f + 6.5f * static_cast<float>(i) }, 0.8f);
	b.on("BOW", "BOW");
	b.tint = kBore; // the wells of the blast shields
	for (P2 p : { P2{ -79.0f, 25.6f }, P2{ -74.4f, -12.0f } })
	{
		++b.shape;
		b.face({ { p.x - 5.6f, p.y - 12.0f, kDeckTop + 0.16f }, { p.x + 5.6f, p.y - 12.0f, kDeckTop + 0.16f }, { p.x + 5.6f, p.y + 12.0f, kDeckTop + 0.16f }, { p.x - 5.6f, p.y + 12.0f, kDeckTop + 0.16f } });
	}
	b.on("STERN", "STERN"); // arresting wires
	b.tint = kIron;
	for (float x : { 96.0f, 118.0f, 188.0f, 206.0f })
		strut(b, { x, -76.0f, kDeckTop + 0.4f }, { x + 2.0f, -34.0f, kDeckTop + 0.4f }, 0.3f);
}
void commandTower(Builder &b)
{
	const Tint hull = { 0.44f, 0.435f, 0.40f, 0.6f, 0.1f, Painted }, plate = { 0.40f, 0.40f, 0.36f, 0.6f, 0.1f, Sheet }, column = { 0.40f, 0.45f, 0.62f, 0.3f, 0.3f, Sheet };
	b.on("CONNINGTOWER", "CONNINGTOWER");
	b.tint = hull;
	b.block({ rectAt(177.0f, 223.4f, 24.0f, 46.0f, kDeckTop - 1.0f), rectAt(180.0f, 223.0f, 24.4f, 45.6f, 57.0f) }, false, true);
	b.block({ rectAt(183.0f, 207.0f, 25.4f, 44.6f, 57.0f), rectAt(181.0f, 207.0f, 24.4f, 45.6f, 62.0f), rectAt(182.0f, 207.0f, 25.0f, 45.0f, 69.0f), rectAt(184.0f, 206.0f, 26.0f, 44.0f, 72.6f) }, false, true);
	b.tint = plate; // low stores beside it
	b.box(182.0f, 200.0f, 13.4f, 23.0f, kDeckTop, 50.6f, 0.3f);
	b.box(178.0f, 196.0f, 46.0f, 52.6f, kDeckTop, 53.0f, 0.3f);
	b.box(173.6f, 180.0f, 27.0f, 43.0f, kDeckTop, 51.0f, 0.3f);
	b.box(186.0f, 194.0f, 30.0f, 40.0f, 72.4f, 74.6f, 0.3f);
	b.tint = kGrille;
	b.louvre({ 190.0f, 13.4f, 49.0f }, kFore, kUp, 12.0f, 2.2f, 4, 0.3f);
	// The bridge's windows, looking all ways; a lower row.
	struct Face { V3 at, right; float w; };
	for (const Face &f : { Face{ { 181.5f, 35.0f, 65.6f }, kOnBack, 18.0f }, Face{ { 194.0f, 24.8f, 65.6f }, kFore, 23.0f }, Face{ { 194.0f, 45.2f, 65.6f }, kOnLeft, 23.0f } })
	{
		const V3 n = unit(cross(f.right, kUp));
		b.tint = kTrim;
		b.plaque(f.at - n * 0.6f, f.right, kUp, f.w, 4.6f, 1.0f);
		for (int i = 0; i < 6; ++i)
			sheet(b, f.at + n * 0.46f + f.right * (f.w * (static_cast<float>(i) - 2.5f) / 6.0f), f.right, kUp, f.w / 6.0f - 0.8f, 3.4f);
	}
	for (float x : { 184.0f, 189.0f, 194.0f, 199.0f })
	{
		sheet(b, { x, 24.0f, 53.0f }, kFore, kUp, 2.6f, 2.0f);
		sheet(b, { x, 46.0f, 55.0f }, kOnLeft, kUp, 2.6f, 1.6f);
	}
	// The round tower with its crown.
	b.tint = column;
	b.turned({ 213.6f, 33.6f, 55.0f }, { 213.6f, 33.6f, 78.0f }, { { 0.0f, 8.4f }, { 0.95f, 7.6f }, { 1.0f, 8.4f } }, 16, false);
	b.tint = kWhiteTin;
	for (int i = 0; i < 8; ++i)
	{
		const float a = 0.7853982f * static_cast<float>(i) + 0.3926991f;
		strut(b, { 213.6f + 8.4f * std::cos(a), 33.6f + 8.4f * std::sin(a), 56.0f }, { 213.6f + 7.7f * std::cos(a), 33.6f + 7.7f * std::sin(a), 77.6f }, 0.5f);
	}
	for (float z : { 63.0f, 70.0f })
		b.turned({ 213.6f, 33.6f, z - 0.3f }, { 213.6f, 33.6f, z + 0.3f }, { { 0.0f, 8.4f }, { 1.0f, 8.4f } }, 16);
	b.tint = hull;
	b.turned({ 213.6f, 33.6f, 78.0f }, { 213.6f, 33.6f, 80.4f }, { { 0.0f, 9.2f }, { 0.3f, 9.9f }, { 1.0f, 9.9f }, { 1.0f, 8.8f }, { 0.6f, 8.6f }, { 0.6f, 0.0f } }, 16, false);
	b.tint = kSteel; // a flagstaff
	strut(b, { 201.0f, 27.0f, 72.0f }, { 201.0f, 27.0f, 84.8f }, 0.35f);
	b.on("HOUSECOLOR09", "HOUSECOLOR09");
	b.tint = kTeam;
	b.block({ rectAt(203.0f, 223.6f, 23.7f, 46.2f, 53.6f), rectAt(203.0f, 223.6f, 23.7f, 46.2f, 56.6f) });
	b.block({ rectAt(182.4f, 207.4f, 24.6f, 45.4f, 69.4f), rectAt(183.4f, 207.0f, 25.2f, 44.8f, 71.6f) });
	b.turned({ 213.6f, 33.6f, 76.4f }, { 213.6f, 33.6f, 78.4f }, { { 0.0f, 8.6f }, { 0.4f, 9.6f }, { 1.0f, 9.6f } }, 16);
	b.plate({ { 201.2f, 26.9f }, { 204.6f, 26.2f }, { 208.0f, 26.9f }, { 208.0f, 27.1f }, { 204.6f, 26.4f }, { 201.2f, 27.1f } }, 79.6f, 84.4f);
	b.on("MAST", "MAST");
	b.tint = kWhiteTin;
	b.turned({ 211.6f, 33.6f, 79.0f }, { 211.6f, 33.6f, 107.6f }, { { 0.0f, 2.2f }, { 0.4f, 1.7f }, { 1.0f, 1.0f } }, 8);
	b.tint = kSteel;
	for (float z : { 88.0f, 93.0f, 98.6f })
	{
		const float in = z > 95.0f ? 5.0f : 0.0f;
		strut(b, { 190.0f + in * 2.0f, 33.6f, z }, { 218.6f, 33.6f, z }, 0.45f);
		strut(b, { 211.6f, 28.4f, z + 0.5f }, { 211.6f, 38.8f, z + 0.5f }, 0.4f);
		strut(b, { 190.4f + in * 2.0f, 33.6f, z - 1.0f }, { 190.4f + in * 2.0f, 33.6f, z + 4.4f }, 0.3f);
		strut(b, { 218.4f, 33.6f, z - 0.6f }, { 218.4f, 33.6f, z + 4.0f }, 0.3f);
		strut(b, { 197.0f + in, 33.6f, z }, { 210.6f, 33.6f, z - 4.0f }, 0.3f);
	}
	b.tint = hull; // its radar
	b.turned({ 209.6f, 33.6f, 108.6f }, { 213.4f, 33.6f, 110.0f }, { { 0.0f, 0.5f }, { 0.35f, 2.2f }, { 1.0f, 4.2f }, { 1.0f, 3.8f }, { 0.5f, 2.0f }, { 0.45f, 0.0f } }, 12, false);
	strut(b, { 212.0f, 33.6f, 109.4f }, { 215.4f, 33.6f, 110.8f }, 0.3f);
	// Under it: a hole in the deck and bent girders, seen when it falls.
	b.on("TOWERHOLE", "TOWERHOLE");
	b.tint = kBore;
	b.plate({ { 178.0f, 27.0f }, { 186.0f, 25.0f }, { 197.0f, 27.5f }, { 208.0f, 25.2f }, { 221.0f, 28.0f }, { 219.0f, 36.0f }, { 221.6f, 43.0f }, { 206.0f, 41.0f }, { 193.0f, 44.0f }, { 180.0f, 41.0f } }, kDeckTop - 0.2f, kDeckTop + 0.5f);
	struct Girder { const char *joint; V3 from, to; };
	for (const Girder &g : { Girder{ "GIRDER", { 187.0f, 42.0f, 46.0f }, { 194.0f, 28.0f, 56.0f } }, Girder{ "GIRDER01", { 200.0f, 40.0f, 39.0f }, { 217.0f, 28.0f, 55.6f } }, Girder{ "GIRDER02", { 206.0f, 39.0f, 41.0f }, { 217.0f, 28.0f, 56.0f } }, Girder{ "GIRDER03", { 191.0f, 28.0f, 43.0f }, { 202.0f, 43.0f, 56.0f } }, Girder{ "GIRDER04", { 182.0f, 27.0f, 20.0f }, { 204.0f, 28.0f, 55.6f } }, Girder{ "GIRDER05", { 196.0f, 28.0f, 31.0f }, { 212.0f, 31.0f, 68.0f } }, Girder{ "GIRDER06", { 187.0f, 27.4f, 27.0f }, { 195.0f, 27.4f, 55.0f } }, Girder{ "GIRDER07", { 214.6f, 28.0f, 39.4f }, { 215.0f, 29.4f, 59.0f } } })
	{
		b.on(g.joint, g.joint);
		b.tint = { 0.24f, 0.17f, 0.125f, 0.7f, 0.3f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f };
		const V3 along = unit(g.to - g.from), out = unit(cross(along, kLeft)) * 1.1f;
		cage(b, { g.from - out, g.from + out }, { g.to - out, g.to + out }, 5, 0.32f, true);
	}
}
void carrierBreaks(Builder &b)
{
	begin(b);
	b.plates = 3.0f;
	b.metre = 0.09f;
	brokenHull(b);
	deckPaint(b);
	commandTower(b);
	// Pieces of plate that are thrown about; they lie inside the hull.
	struct Piece { const char *joint; V3 at; float w, l; };
	for (const Piece &p : { Piece{ "DEBRIS1", { -38.0f, -34.0f, 13.4f }, 13.0f, 9.0f }, Piece{ "DEBRIS2", { -34.0f, -10.9f, 13.4f }, 10.0f, 10.0f }, Piece{ "DEBRIS3", { 83.5f, -28.9f, 13.4f }, 8.0f, 9.0f }, Piece{ "DEBRIS4", { 78.5f, -34.0f, 13.4f }, 16.0f, 11.0f }, Piece{ "DEBRIS5", { 41.8f, 9.3f, 13.4f }, 10.0f, 11.0f }, Piece{ "DEBRIS6", { 117.9f, -34.0f, 13.4f }, 10.0f, 10.0f }, Piece{ "DEBRIS7", { 71.6f, -19.7f, 13.4f }, 8.0f, 16.0f }, Piece{ "DEBRIS8", { 35.4f, -34.0f, 13.4f }, 9.0f, 8.0f } })
	{
		b.on(p.joint, p.joint);
		b.tint = { 0.20f, 0.20f, 0.205f, 0.85f, 0.2f, Sheet };
		const float x = p.w * 0.5f, y = p.l * 0.5f;
		b.plate({ { p.at.x - x, p.at.y - y * 0.6f }, { p.at.x - x * 0.2f, p.at.y - y }, { p.at.x + x, p.at.y - y * 0.4f }, { p.at.x + x * 0.6f, p.at.y + y * 0.2f }, { p.at.x + x * 0.8f, p.at.y + y }, { p.at.x - x * 0.4f, p.at.y + y * 0.7f }, { p.at.x - x * 0.7f, p.at.y + y } }, p.at.z - 0.4f, p.at.z + 0.4f);
	}
	for (const Flown &f : { Flown{ "JET01", { -87.05f, 14.99f, 50.76f }, 0.0f, -174.86f, 0.0f }, Flown{ "JET02", { -107.08f, -19.64f, 50.39f }, 0.0f, 180.0f, 0.0f }, Flown{ "JET03", { 146.47f, 21.23f, 50.41f }, 0.0f, -90.0f, 0.0f }, Flown{ "JET04", { -16.64f, 13.77f, 50.35f }, 0.0f, -170.16f, 0.0f }, Flown{ "JET05", { 104.58f, 10.81f, 52.64f }, 4.59f, -110.62f, 1.72f }, Flown{ "JET06", { 165.44f, -50.1f, 51.82f }, 0.0f, -174.86f, 0.0f }, Flown{ "JET07", { 58.61f, -80.87f, 50.46f }, 0.0f, 165.0f, 0.0f }, Flown{ "JET08", { 59.26f, 10.14f, 50.36f }, 0.0f, -145.2f, 0.0f } })
	{
		Copies c{ b };
		c.add(f.joint, f.joint);
		stand(b, f.at, f.up, f.left, f.roll);
		jet(c);
		const float ground = kDeckTop - f.at.z;
		c.use(kWhiteTin, true); // the legs it stands on
		strut(b, { -3.4f, 2.4f, -1.4f }, { -3.4f, 3.0f, ground + 0.7f }, 0.22f);
		c.use(kWhiteTin);
		strut(b, { 9.6f, 0.0f, -1.0f }, { 9.6f, 0.0f, ground + 0.5f }, 0.2f);
		c.use(kRubber, true);
		b.turned({ -3.4f, 2.8f, ground + 0.75f }, { -3.4f, 3.4f, ground + 0.75f }, { { 0.0f, 0.75f }, { 1.0f, 0.75f } }, 8);
		b.turned({ 9.6f, 0.1f, ground + 0.5f }, { 9.6f, 0.45f, ground + 0.5f }, { { 0.0f, 0.5f }, { 1.0f, 0.5f } }, 8);
	}
	b.level();
}
}

const std::vector<Design> &designsCinema()
{
	static const std::vector<Design> s_designs = {
		bright(1.25f, { "cin_raptor04", {}, {}, {}, jetsInStep, true }),
		bright(1.25f, { "cine_raptors01", {}, {}, {}, [](Builder &b) { jetsApart(b, { { "CHASSIS01", { -40.63f, 19.30f, 14.71f }, 6.32f, 5.77f, -26.93f }, { "CHASSIS03", { 107.27f, -67.11f, 97.03f }, 35.45f, -24.68f, 5.14f }, { "CHASSIS04", { -216.24f, -10.31f, 24.67f }, -12.12f, 0.58f, 0.58f } }); }, true }),
		bright(1.25f, { "cine_raptors02", {}, {}, {}, [](Builder &b) { jetsApart(b, { { "CHASSIS01", { 1969.90f, 639.33f, 662.70f }, 24.83f, 17.43f, -27.40f }, { "CHASSIS02", { 1825.33f, 51.95f, 481.43f }, 12.71f, 2.36f, -5.24f }, { "CHASSIS03", { 2105.95f, -867.96f, 586.83f }, 13.30f, -21.04f, 47.40f } }); }, true }),
		bright(1.25f, { "cine_raptors03", {}, {}, {}, [](Builder &b) { jetsApart(b, { { "CHASSIS01", { 1177.24f, -0.34f, 2.12f }, 0.0f, 180.0f, 0.0f }, { "CHASSIS02", { 1220.58f, -29.53f, 44.68f }, 0.0f, 180.0f, 2.86f }, { "CHASSIS03", { 1220.60f, 31.69f, 44.65f }, 0.0f, 180.0f, 2.86f } }); }, true }),
		bright(1.31f, { "cine_cplane", {}, {}, {}, [](Builder &b) { cargoPlane(b, { -1.09f, 0.20f, 0.93f }, -0.57f, 180.0f, 0.0f, true); }, true }),
		bright(1.31f, { "cine_cplane02", {}, {}, {}, [](Builder &b) { cargoPlane(b, { 1191.70f, -0.17f, 1.67f }, 0.0f, 0.0f, -1.15f, true); }, true }),
		bright(1.31f, { "cine_cplane03", {}, {}, {}, [](Builder &b) { cargoPlane(b, { 5.93f, -0.33f, 0.93f }, 0.0f, 0.0f, -1.15f, true); }, true }),
		bright(1.36f, { "cine_cshadow", {}, {}, {}, [](Builder &b) { cargoPlane(b, { -1.09f, 0.20f, 0.93f }, -0.57f, 180.0f, 0.0f, false); }, true }),
		bright(0.83f, { "cine_b301", {}, {}, {}, bomberAbove, true }),
		bright(1.08f, { "cine_b302", {}, {}, {}, bomberBelow, true }),
		bright(1.08f, { "cine_b303", {}, {}, {}, bombsFalling, true, false, 512u }),
		bright(1.07f, { "cine_chinook", {}, {}, {}, chinookCopy, true }),
		bright(1.03f, { "avcomanche_d2", {}, {}, {}, looseBlades, true, false, 512u }),
		bright(1.3f, { "avspectreshell1", {}, {}, {}, howitzerShell, true, false, 512u }),
		bright(1.85f, { "cv8bombcn", {}, {}, {}, rocketLoad, true, false, 512u }),
		bright(1.05f, { "cine_sat02", {}, {}, {}, satelliteOverDesert, true }),
		bright(1.82f, { "cine_sattelite1", {}, {}, {}, satelliteAtDawnOne, true }),
		bright(1.82f, { "cine_sattelite2", {}, {}, {}, satelliteAtDawnTwo, true }),
		bright(1.3f, { "cine_biak01", {}, {}, {}, rocketRising, true }),
		bright(1.3f, { "cine_biak02", {}, {}, {}, rocketHigh, true }),
		bright(1.25f, { "cine_biak03", {}, {}, {}, rocketFar, true }),
		bright(1.18f, { "nvconvoy", {}, {}, {}, tipperWithBomb }),
		bright(1.3f, { "cine_convnuke", {}, {}, {}, crateLorry, false, true }),
		bright(1.08f, { "cvtankercn", {}, {}, {}, greenTanker, false, true }),
		bright(1.08f, { "cvtankerhd", {}, {}, {}, redTanker, false, true }),
		bright(1.37f, { "cine_bbus", {}, {}, {}, patchedBus, false, true }),
		bright(1.23f, { "cvrcarcine", {}, {}, {}, rocketWagon, false, true }),
		bright(1.01f, { "cine_biak", {}, {}, {}, rocketPad, false, true, 4096u }),
		bright(1.13f, { "cine_akstature", {}, {}, {}, craneWithStatue, false, true }),
		bright(1.3f, { "cine_mh07", {}, {}, {}, flats, false, true }),
		bright(1.20f, { "cbusabldng01", {}, {}, {}, heldOffice, false, true, 4096u }),
		bright(1.3f, { "ubrsrchlb", {}, {}, {}, [](Builder &b) { laboratory(b, false); }, false, true }),
		bright(1.3f, { "ubrsrchlb_a1d", {}, {}, {}, [](Builder &b) { laboratory(b, true); }, false, true }),
		bright(1.17f, { "cmtsingmatanks", {}, {}, {}, columnOnBridge }),
		bright(1.28f, { "inf4brg_skn", {}, {}, {}, soldiersOnBridge, false, false, 1024u, true }),
		bright(1.07f, { "cvtraincrsh", {}, {}, {}, trainAndBridge, false, true, 4096u }),
		bright(1.3f, { "psaircarrier_dt", {}, {}, {}, carrierBreaks, false, true, 4096u }),
	};
	return s_designs;
}

}
}
}
