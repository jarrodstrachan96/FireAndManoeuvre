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

// FILE: FamModelsUSAAir.cpp /////////////////////////////////////////////////////
// Fire & Manoeuvre: the aircraft of the USA; see FamModel.h. Each in the paint it is known by (bare
// grey, black, forest green, desert gold), the team's colour on the edges of wings and tails.
// Rotor discs, flames and flashes stay the game's own.
/////////////////////////////////////////////////////////////////////////////////

// GeneralsX @feature Jarrod Strachan 23/12/2026 New models: the USA's aircraft.
#include "FamModelBuilder.h"

namespace GeneralsX
{
namespace Graphics
{
namespace FamModel
{
namespace
{
const Tint kGreyJet = { 0.47f, 0.51f, 0.505f, 0.42f, 0.1f, Sheet }, kPaleJet = { 0.60f, 0.612f, 0.64f, 0.40f, 0.1f, Sheet }, kNightJet = { 0.135f, 0.137f, 0.155f, 0.40f, 0.1f, Sheet };
const Tint kGraphite = { 0.23f, 0.23f, 0.24f, 0.55f, 0.0f, Sheet }, kPanel = { 0.30f, 0.305f, 0.31f, 0.5f, 0.0f, Smooth };
const Tint kMark = { 0.80f, 0.81f, 0.80f, 0.5f, 0.0f, Smooth }, kHot = { 0.35f, 0.335f, 0.325f, 0.32f, 0.85f }, kCanopy = { 0.045f, 0.055f, 0.07f, 0.05f }, kFrame = { 0.16f, 0.17f, 0.17f, 0.45f, 0.0f, Smooth };

using Rings = std::vector<Ring>;

// A nozzle or an engine's mouth: a rim, walls going in, the dark behind. Rings of the opening, the
// first outside; the second goes in by "deep" along "in".
void mouth(Builder &b, const Ring &rim, V3 in, float deep, float lip, Tint wall, Tint end)
{
	const Tint was = b.tint;
	const Ring inner = Builder::inset(rim, lip);
	Ring back;
	for (V3 p : inner)
		back.push_back(p + unit(in) * deep);
	// (its corners seen counter-clockwise from outside)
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
	b.tint = end;
	b.loft({ Builder::inset(r[2], -0.001f), r[2] }, false, true);
	b.tint = was;
}

// A glass hood with its frames: sections given by place, half width, foot, height.
struct Bow { float x, w, z, h; };
void hood(Builder &b, const std::vector<Bow> &bows, const std::vector<size_t> &frames, Tint frame)
{
	const Tint was = b.tint;
	auto ring = [](const Bow &o, float more) {
		Ring r;
		for (int i = 0; i <= 10; ++i)
		{
			const float a = 3.14159265f * static_cast<float>(i) / 10.0f;
			r.push_back({ o.x, (o.w + more) * std::cos(a), o.z + (o.h + more) * std::pow(std::max(std::sin(a), 0.0f), 0.85f) });
		}
		r.push_back({ o.x, -(o.w + more) * 0.5f, o.z - 0.25f });
		r.push_back({ o.x, (o.w + more) * 0.5f, o.z - 0.25f });
		return r;
	};
	Rings glass;
	for (const Bow &o : bows)
		glass.push_back(ring(o, 0.0f));
	b.tint = kCanopy;
	b.skin(glass, true, true, 0.9f);
	b.tint = frame;
	for (size_t f : frames)
	{
		Bow a = bows[f], c = a;
		a.x -= 0.12f;
		c.x += 0.12f;
		b.loft({ ring(a, 0.0f), ring(a, 0.06f), ring(c, 0.06f), ring(c, 0.0f) }, false, false);
	}
	b.tint = was;
}

// ---- the Raptor: chined nose, square intakes, a swept wing, two fins leaning out ------------------

struct JetPaint { Tint body; bool striped; const char *number; };
void raptorBody(Builder &b, const JetPaint &paint)
{
	const bool wreck = b.wear == Burnt;
	b.plates = 0.9f;
	b.on("HULL", "CHASSIS01");
	b.use(paint.body);
	auto section = [](float x, float w, float up, float down, float z, float flank) { // chined: flat flanks meeting in an edge
		Ring r;
		const P2 half[8] = { { 0.0f, up }, { w * 0.32f, up * 0.95f }, { w * 0.6f, up * 0.76f }, { w * 0.8f, up * 0.46f }, { w, flank }, { w * 0.84f, -down * 0.6f }, { w * 0.55f, -down }, { 0.0f, -down } };
		for (int i = 0; i < 8; ++i)
			r.push_back({ x, half[i].x, z + half[i].y });
		for (int i = 6; i > 0; --i)
			r.push_back({ x, -half[i].x, z + half[i].y });
		return r;
	};
	b.skin({ section(19.3f, 0.14f, 0.12f, 0.12f, -0.2f, 0.0f), section(17.4f, 0.75f, 0.55f, 0.48f, -0.15f, 0.0f), section(14.5f, 1.35f, 1.05f, 0.85f, -0.05f, 0.0f), section(11.0f, 1.85f, 1.5f, 1.2f, 0.0f, 0.02f),
		section(8.4f, 2.1f, 1.75f, 1.45f, 0.05f, 0.05f), section(4.0f, 2.3f, 1.95f, 1.6f, 0.05f, 0.1f), section(-3.0f, 2.5f, 1.85f, 1.6f, 0.05f, 0.1f), section(-10.5f, 2.5f, 1.35f, 1.3f, 0.05f, 0.0f) });
	hood(b, { { 13.4f, 0.12f, 1.05f, 0.08f }, { 12.3f, 0.7f, 1.05f, 0.85f }, { 10.9f, 0.98f, 1.2f, 1.42f }, { 9.4f, 0.98f, 1.35f, 1.5f }, { 7.9f, 0.75f, 1.5f, 1.05f }, { 6.4f, 0.3f, 1.6f, 0.42f } }, { 3 }, paint.body);
	b.use(paint.body, true);
	// The intakes stand off the nose and run back into the body.
	auto trunk = [](float x, float in, float out, float top, float low) { return Ring{ { x, in, low }, { x, out - 1.15f, low }, { x, out, 0.12f }, { x, out - 0.12f, 0.42f }, { x, out - 1.15f, top }, { x, in, top + 0.38f } }; };
	Ring lip = trunk(7.2f, 2.05f, 3.65f, 0.95f, -1.35f);
	for (size_t i : { size_t(0), size_t(1), size_t(2) })
		lip[i].x -= 0.9f;
	b.skin({ lip, trunk(4.0f, 1.1f, 4.0f, 1.25f, -1.65f), trunk(-3.0f, 1.1f, 4.05f, 1.2f, -1.6f), trunk(-9.6f, 0.9f, 3.1f, 0.95f, -1.25f) }, false, true, 0.6f);
	mouth(b, lip, kAft, 0.6f, 0.2f, kDark, kBore);
	b.use(kDark, true);
	b.plaque({ 5.4f, 2.9f, 1.235f }, kOnTop, kLeft, 0.9f, 0.55f, 0.05f);
	b.plaque({ 3.6f, 2.9f, 1.255f }, kOnTop, kLeft, 0.7f, 0.4f, 0.05f);
	// Nozzles, flat, with sawn edges.
	b.use(kHot, true);
	auto flap = [](float x, float top, float low) { return Ring{ { x, 0.35f, low }, { x, 2.45f, low }, { x, 2.55f, top }, { x, 0.35f, top } }; };
	b.block({ flap(-9.8f, 1.05f, -1.15f), flap(-12.2f, 0.7f, -0.8f), flap(-13.2f, 0.5f, -0.6f) }, true, false);
	mouth(b, flap(-13.2f, 0.5f, -0.6f), kFore, 1.4f, 0.13f, kGunmetal, kBore);
	b.use(kPanel, true);
	for (int i = 0; i < 3; ++i)
		b.plate({ { -10.0f, 0.5f + 0.68f * static_cast<float>(i) }, { -9.4f, 0.84f + 0.68f * static_cast<float>(i) }, { -10.0f, 1.16f + 0.68f * static_cast<float>(i) } }, 1.0f, 1.12f);
	b.use(paint.body);
	b.skin({ Builder::oval(-9.0f, 0.0f, 0.2f, 0.45f, 0.95f, 0.8f, 2.0f, 12), Builder::oval(-13.0f, 0.0f, 0.1f, 0.34f, 0.5f, 0.5f, 2.0f, 12), Builder::oval(-14.6f, 0.0f, 0.1f, 0.05f, 0.1f, 0.1f, 2.0f, 12) });

	// Wing: the leading edge is the team's, then the skin, then the flaps, each its own piece.
	const V3 up = kUp, la = { 4.3f, 3.7f, 0.15f }, ta = { -8.6f, 3.0f, 0.05f }, lb = { -4.7f, 13.05f, -0.25f }, tb = { -7.3f, 13.05f, -0.25f };
	b.use(paint.body, true);
	b.foil(la, ta, lb, tb, up, 0.95f, 0.22f, 0.11f, 0.80f);
	b.use({ paint.body.r * 0.86f, paint.body.g * 0.86f, paint.body.b * 0.87f, 0.45f, 0.1f, Sheet }, true);
	b.foil(la + (lb - la) * 0.03f, ta + (tb - ta) * 0.03f, la + (lb - la) * 0.47f, ta + (tb - ta) * 0.47f, up, 0.92f, 0.6f, 0.815f, 1.0f);
	b.foil(la + (lb - la) * 0.49f, ta + (tb - ta) * 0.49f, la + (lb - la) * 0.94f, ta + (tb - ta) * 0.94f, up, 0.58f, 0.26f, 0.815f, 1.0f);
	if (paint.striped)
	{
		b.use({ 0.115f, 0.115f, 0.125f, 0.42f, 0.1f, Smooth }, true);
		b.foil(la, ta, lb, tb, up, 1.0f, 0.27f, 0.42f, 0.62f);
		b.use(kRed, true);
		b.foil(la, ta, lb, tb, up, 1.01f, 0.28f, 0.625f, 0.65f);
		b.use({ 0.115f, 0.115f, 0.125f, 0.42f, 0.1f, Smooth });
		b.box(-8.8f, 4.6f, -0.55f, 0.55f, 1.6f, 2.03f, 0.1f);
	}
	// Tailplanes, far back.
	b.use(paint.body, true);
	const V3 sa = { -9.6f, 2.7f, 0.0f }, sb = { -12.4f, 2.4f, 0.0f }, sc = { -13.0f, 9.2f, 0.0f }, sd = { -15.4f, 8.0f, 0.0f };
	b.foil(sa, sb, sa + (sc - sa) * 0.72f, sb + (sd - sb) * 0.72f, up, 0.35f, 0.24f, 0.0f, 1.0f, true);
	// Fins.
	const V3 lean = { 0.0f, 0.88f, -0.47f }, fa = { -4.4f, 2.7f, 0.9f }, fb = { -11.0f, 2.7f, 0.6f }, fc = { -8.3f, 5.05f, 5.3f }, fd = { -11.6f, 5.05f, 5.2f };
	b.hidden = wreck;
	{
		b.foil(fa, fb, fc, fd, lean, 0.42f, 0.14f, 0.0f, 0.78f, true);
		b.use(paint.striped ? Tint{ 0.115f, 0.115f, 0.125f, 0.42f, 0.1f, Smooth } : paint.body, true);
		b.foil(fa + (fc - fa) * 0.05f, fb + (fd - fb) * 0.05f, fa + (fc - fa) * 0.93f, fb + (fd - fb) * 0.93f, lean, 0.41f, 0.16f, 0.79f, 1.0f, true);
		b.use(kMark);
		for (float s : { 1.0f, -1.0f })
			b.stencil({ -8.6f, s * (3.45f + 0.24f), 2.55f }, { -s, 0.0f, 0.0f }, { 0.0f, 0.47f * s, 0.88f }, 1.1f, paint.number);
	}
	b.hidden = false;
	b.use(kMark);
	for (float s : { 1.0f, -1.0f })
		b.roundel({ -2.9f, s * 8.0f, 0.39f }, kRight, kFore, 0.72f);
	b.use(kDark, true);
	b.plaque({ 8.0f, 2.02f, 0.75f }, kOnLeft, { 0.0f, -0.5f, 1.0f }, 0.5f, 0.25f, 0.05f);
	b.use(kRed, true);
	b.box(-6.2f, -5.6f, 12.95f, 13.12f, -0.33f, -0.17f);

	b.on("TEAM", "HOUSECOLOR01|CHASSIS01");
	b.use(kTeam, true);
	b.foil(la, ta, lb, tb, up, 1.02f, 0.28f, 0.0f, 0.105f);
	b.foil(sa + (sc - sa) * 0.725f, sb + (sd - sb) * 0.725f, sc, sd, up, 0.27f, 0.14f, 0.0f, 1.0f, true);
	b.use(kTeam);
	b.turned({ 19.0f, 0.0f, -0.2f }, { 21.7f, 0.0f, -0.25f }, { { 0.0f, 0.2f }, { 0.35f, 0.1f }, { 1.0f, 0.015f } }, 10);
	b.foil({ -11.0f, 0.0f, 0.55f }, { -13.6f, 0.0f, 0.4f }, { -12.6f, 0.0f, 1.45f }, { -14.4f, 0.0f, 1.35f }, kLeft, 0.2f, 0.12f, 0.0f, 1.0f, true);
	b.on("BOMBS", "CHASSIS01"); // in the bay's shadow
	b.use(kDark);
	b.plaque({ 1.0f, 0.0f, -1.57f }, kFore, kRight, 6.5f, 2.2f, 0.05f);
}
void raptor(Builder &b) { raptorBody(b, { kGreyJet, false, "11" }); }
void raptorAirForce(Builder &b)
{
	b.fit = [](V3 p) { return V3{ 0.55f + p.x * 1.095f, p.y * 1.097f, p.z * 1.1f }; };
	raptorBody(b, { { 0.50f, 0.545f, 0.525f, 0.42f, 0.1f, Sheet }, true, "82" });
}

// ---- the Aurora: a long needle on a kinked delta, its engines slung underneath --------------------

void auroraBody(Builder &b, const JetPaint &paint)
{
	const bool wreck = b.wear == Burnt;
	b.plates = 1.0f;
	b.on("HULL", "MESH01");
	b.use(paint.body);
	auto body = [](float x, float z, float w, float up, float down) { return Builder::oval(x, 0.0f, z, w, up, down, 2.3f, 20); };
	b.skin({ body(19.6f, 1.2f, 0.62f, 0.5f, 0.42f), body(16.0f, 1.25f, 1.15f, 0.95f, 0.72f), body(12.0f, 1.3f, 1.5f, 1.25f, 0.95f), body(6.0f, 1.3f, 1.75f, 1.45f, 1.05f), body(-2.0f, 1.3f, 1.85f, 1.45f, 1.05f),
		body(-9.0f, 1.3f, 1.75f, 1.3f, 0.95f), body(-13.5f, 1.3f, 1.35f, 0.95f, 0.75f) });
	b.use(kBlack);
	b.skin({ body(22.0f, 1.18f, 0.2f, 0.18f, 0.16f), body(19.9f, 1.2f, 0.6f, 0.48f, 0.4f) });
	b.use(kRed);
	b.skin({ body(19.92f, 1.2f, 0.62f, 0.5f, 0.42f), body(19.58f, 1.2f, 0.67f, 0.54f, 0.46f) });
	hood(b, { { 16.9f, 0.1f, 1.95f, 0.08f }, { 15.6f, 0.62f, 2.0f, 0.72f }, { 14.2f, 0.8f, 2.15f, 1.12f }, { 12.6f, 0.78f, 2.25f, 1.1f }, { 11.0f, 0.55f, 2.4f, 0.62f }, { 9.6f, 0.2f, 2.5f, 0.24f } }, { 1, 3 }, paint.body);

	// The delta in two pieces, the strake and the wing, its leading edge darker.
	b.use(paint.body, true);
	const V3 a0 = { 18.4f, 1.0f, 1.0f }, a1 = { -4.6f, 1.5f, 0.9f }, k0 = { 2.0f, 6.0f, 0.75f }, k1 = { -5.2f, 6.0f, 0.7f }, t0 = { -7.2f, 16.6f, 0.4f }, t1 = { -8.9f, 13.4f, 0.4f };
	const Tint rim = { paint.body.r * 0.52f, paint.body.g * 0.52f, paint.body.b * 0.54f, 0.45f, 0.1f, Smooth };
	b.foil(a0, a1, k0, k1, kUp, 1.15f, 0.72f, 0.075f, 1.0f, true);
	b.foil(k0, k1, k0 + (t0 - k0) * 0.62f, k1 + (t1 - k1) * 0.62f, kUp, 0.72f, 0.42f, 0.12f, 1.0f, true);
	b.use(rim, true);
	b.foil(a0, a1, k0, k1, kUp, 1.25f, 0.8f, 0.0f, 0.075f, true);
	b.foil(k0, k1, k0 + (t0 - k0) * 0.62f, k1 + (t1 - k1) * 0.62f, kUp, 0.8f, 0.48f, 0.0f, 0.12f, true);
	b.use(kPanel, true); // flaps' joints on the wing
	b.plate({ { -1.4f, 6.4f }, { -3.6f, 6.1f }, { -3.9f, 7.7f }, { -1.9f, 8.1f } }, 1.0f, 1.12f, 0.03f);
	b.plate({ { -2.3f, 8.5f }, { -4.1f, 8.1f }, { -4.5f, 9.6f }, { -2.9f, 10.1f } }, 0.9f, 1.04f, 0.03f);
	b.use(kDark, true);
	b.plate({ { 7.6f, 2.5f }, { 4.2f, 2.5f }, { 4.4f, 3.2f } }, 1.35f, 1.55f, 0.02f);
	b.plaque({ 8.4f, 0.85f, 2.62f }, kOnTop, { 0.0f, 1.0f, -0.35f }, 0.7f, 0.45f, 0.05f);
	// Tail: two planes and two fins.
	const V3 p0 = { -9.8f, 1.9f, 1.1f }, p1 = { -14.6f, 1.6f, 1.1f }, q0 = { -12.0f, 8.0f, 0.8f }, q1 = { -16.4f, 6.2f, 0.8f };
	b.use(paint.body, true);
	b.foil(p0, p1, q0, q1, kUp, 0.4f, 0.16f, 0.0f, 0.62f, true);
	const V3 lean = { 0.0f, 0.93f, -0.36f }, f0 = { -7.4f, 1.55f, 1.9f }, f1 = { -13.8f, 1.35f, 1.7f }, g0 = { -12.6f, 2.7f, 5.0f }, g1 = { -16.2f, 2.7f, 4.95f };
	b.hidden = wreck;
	{
		b.foil(f0, f1, g0, g1, lean, 0.4f, 0.12f, 0.0f, 0.8f, true);
		b.use(rim, true);
		b.foil(f0, f1, g0, g1, lean, 0.38f, 0.12f, 0.81f, 1.0f, true);
		b.use(paint.body.r < 0.3f ? kMark : kFrame);
		for (float s : { 1.0f, -1.0f })
			b.stencil({ -11.9f, s * 2.3f, 3.15f }, { -s, 0.0f, 0.0f }, { 0.0f, 0.36f * s, 0.93f }, 1.0f, paint.number);
	}
	b.hidden = false;
	b.use(kHot, true);
	b.turned({ -12.2f, 0.78f, 1.25f }, { -14.8f, 0.78f, 1.2f }, { { 0.0f, 0.85f }, { 0.4f, 0.86f }, { 1.0f, 0.66f } }, 18, false);
	b.use(kBore, true);
	b.turned({ -12.2f, 0.78f, 1.25f }, { -14.8f, 0.78f, 1.2f }, { { 1.0f, 0.66f }, { 0.98f, 0.55f }, { 0.55f, 0.45f }, { 0.55f, 0.0f } }, 18, false);
	// The engines' trough underneath.
	b.use({ 0.40f, 0.43f, 0.45f, 0.42f, 0.35f, Sheet });
	auto trough = [](float x, float w, float low) { return Ring{ { x, -w, 0.5f }, { x, -w * 0.8f, low }, { x, w * 0.8f, low }, { x, w, 0.5f } }; };
	b.skin({ trough(9.0f, 1.5f, 0.1f), trough(6.8f, 2.0f, -1.5f), trough(1.0f, 2.1f, -2.25f), trough(-3.4f, 1.6f, -1.7f), trough(-5.4f, 1.0f, -0.2f) }, true, true, 0.4f);
	b.use(kMark.r > 0.0f && paint.body.r > 0.3f ? Tint{ 0.46f, 0.48f, 0.52f, 0.5f, 0.0f, Smooth } : kMark);
	for (float s : { 1.0f, -1.0f })
		b.roundel({ -0.6f, s * 4.6f, 1.44f }, kRight, kFore, 0.8f);
	if (paint.striped) // the prototype: a second engine on its back
	{
		b.use(paint.body);
		auto back = [](float x, float w, float h) { return Ring{ { x, -w, 2.2f }, { x, w, 2.2f }, { x, w * 0.72f, 2.2f + h }, { x, -w * 0.72f, 2.2f + h } }; };
		b.loft({ back(-7.0f, 1.0f, 0.35f), back(-4.0f, 1.5f, 1.15f), back(3.2f, 1.5f, 1.25f) }, true, false);
		mouth(b, back(3.2f, 1.5f, 1.25f), kAft, 1.8f, 0.16f, kDark, kBore);
		b.use(kRed);
		b.box(-4.2f, 3.0f, -0.12f, 0.12f, 3.3f, 3.52f, 0.02f);
	}
	b.on("TEAM", "HOUSECOLOR01|MESH01");
	b.use(kTeam, true);
	b.foil(k0 + (t0 - k0) * 0.63f, k1 + (t1 - k1) * 0.63f, t0, t1, kUp, 0.46f, 0.16f, 0.0f, 1.0f, true);
	b.foil(p0, p1, q0, q1, kUp, 0.44f, 0.18f, 0.63f, 1.0f, true);
	b.use(kTeam);
	b.turned({ 21.7f, 0.0f, 1.18f }, { 26.2f, 0.0f, 1.18f }, { { 0.0f, 0.23f }, { 0.4f, 0.1f }, { 1.0f, 0.015f } }, 10);
}
void aurora(Builder &b) { auroraBody(b, { kPaleJet, false, "41" }); }
void auroraSuperweapon(Builder &b) { auroraBody(b, { kNightJet, true, "82" }); }

// ---- the Comanche --------------------------------------------------------------------------------

void comanche(Builder &b)
{
	const bool wreck = b.wear == Burnt;
	const Tint skin = { 0.185f, 0.215f, 0.195f, 0.45f, 0.05f, Sheet };
	b.plates = 0.85f;
	b.on("HULL", "CHASSIS");
	b.use(skin);
	// Faceted: a flank that breaks along one line from nose to tail.
	auto rib = [](float x, float w, float top, float line, float low, float roof) {
		return Ring{ { x, -w * 0.45f, low }, { x, w * 0.45f, low }, { x, w, line }, { x, w * 0.88f, line + (top - line) * 0.45f }, { x, roof, top }, { x, -roof, top }, { x, -w * 0.88f, line + (top - line) * 0.45f }, { x, -w, line } };
	};
	b.block({ rib(15.9f, 0.42f, 1.7f, 1.15f, 0.75f, 0.2f), rib(14.6f, 0.95f, 2.55f, 1.4f, 0.6f, 0.45f), rib(11.4f, 1.5f, 3.5f, 1.85f, 0.55f, 0.75f), rib(7.0f, 1.85f, 5.2f, 2.5f, 0.5f, 0.8f), rib(4.4f, 2.0f, 6.7f, 2.7f, 0.5f, 0.85f),
		rib(1.0f, 2.05f, 6.9f, 2.8f, 0.5f, 0.95f), rib(-6.0f, 2.0f, 6.8f, 2.9f, 0.55f, 0.95f), rib(-10.0f, 1.45f, 6.1f, 3.0f, 1.0f, 0.7f), rib(-18.9f, 0.62f, 4.9f, 3.2f, 2.1f, 0.28f) });
	// Two seats, one above the other, under flat panes.
	b.use(kCanopy, true);
	auto pane = [&](V3 p, V3 q, V3 r, V3 s) { const V3 n = unit(cross(q - p, s - p)) * 0.06f; b.block({ { p - n, q - n, r - n, s - n }, Builder::inset({ p + n, q + n, r + n, s + n }, 0.04f) }); };
	pane({ 11.1f, 1.38f, 2.75f }, { 7.9f, 1.68f, 3.45f }, { 7.7f, 0.9f, 4.85f }, { 11.0f, 0.86f, 3.6f });
	pane({ 7.5f, 1.7f, 3.55f }, { 4.7f, 1.84f, 4.3f }, { 4.6f, 1.0f, 6.45f }, { 7.3f, 0.92f, 5.05f });
	b.use(kCanopy);
	b.block({ { { 13.7f, -0.5f, 2.72f }, { 13.7f, 0.5f, 2.72f }, { 11.5f, 0.72f, 3.45f }, { 11.5f, -0.72f, 3.45f } }, { { 13.6f, -0.45f, 2.92f }, { 13.6f, 0.45f, 2.92f }, { 11.4f, 0.67f, 3.65f }, { 11.4f, -0.67f, 3.65f } } });
	b.block({ { { 11.1f, -0.7f, 3.55f }, { 11.1f, 0.7f, 3.55f }, { 4.9f, 0.8f, 6.45f }, { 4.9f, -0.8f, 6.45f } }, { { 11.0f, -0.64f, 3.75f }, { 11.0f, 0.64f, 3.75f }, { 4.8f, 0.74f, 6.65f }, { 4.8f, -0.74f, 6.65f } } });
	b.use(skin);
	b.slab({ { 7.85f, 4.8f }, { 7.45f, 4.8f }, { 7.3f, 5.35f }, { 7.6f, 5.4f } }, -0.85f, 0.85f, 0.04f);
	// Sensor ball and the gun under the chin.
	b.use(kGunmetal);
	b.turned({ 15.4f, 0.0f, 1.9f }, { 16.5f, 0.0f, 1.75f }, { { 0.0f, 0.4f }, { 0.5f, 0.42f }, { 0.9f, 0.25f }, { 1.0f, 0.0f } }, 14);
	b.turned({ 13.2f, 0.0f, 0.85f }, { 13.2f, 0.0f, 0.1f }, { { 0.0f, 0.75f }, { 0.6f, 0.7f }, { 1.0f, 0.4f } }, 14);
	for (int i = 0; i < 3; ++i)
	{
		const float a = 2.0943951f * static_cast<float>(i);
		b.rod({ 13.4f, 0.13f * std::cos(a), 0.6f + 0.13f * std::sin(a) }, { 17.5f, 0.13f * std::cos(a), 0.6f + 0.13f * std::sin(a) }, 0.085f, 6);
	}
	b.turned({ 15.6f, 0.0f, 0.6f }, { 16.0f, 0.0f, 0.6f }, { { 0.0f, 0.27f }, { 1.0f, 0.27f } }, 12);
	b.use(skin, true);
	// Weapon doors, open: the stub wings.
	b.foil({ 2.9f, 1.7f, 2.3f }, { -0.6f, 1.7f, 2.3f }, { 2.6f, 7.9f, 2.0f }, { 0.1f, 7.9f, 2.0f }, kUp, 0.8f, 0.42f);
	// Air intakes along the flank, exhaust slots along the boom.
	b.slab({ { 1.8f, 5.0f }, { 0.4f, 4.6f }, { -5.6f, 4.6f }, { -6.4f, 5.3f }, { -5.4f, 6.0f }, { 1.4f, 6.0f } }, 1.4f, 2.45f, 0.16f);
	b.use(kBore, true);
	b.plaque({ 1.72f, 1.95f, 5.45f }, kOnFront, { -0.3f, 0.0f, 1.0f }, 0.75f, 0.75f, 0.08f);
	b.use(kGrille, true);
	b.plaque({ -8.0f, 1.82f, 3.6f }, { -1.0f, 0.13f, 0.0f }, kUp, 3.4f, 0.4f, 0.08f);
	b.louvre({ -2.6f, 2.44f, 5.3f }, kOnLeft, kUp, 3.6f, 0.65f, 5, 0.08f);
	b.use(kMark, true);
	b.plaque({ -1.6f, 2.03f, 3.45f }, kOnLeft, kUp, 2.6f, 0.12f, 0.03f);
	b.badge({ 3.1f, 1.99f, 3.75f }, kOnLeft, { 0.0f, -0.07f, 1.0f }, 0.72f);
	b.use(kSteel); // the mast
	b.turned({ 0.0f, 0.0f, 6.8f }, { 0.0f, 0.0f, 9.0f }, { { 0.0f, 0.55f }, { 1.0f, 0.4f } }, 12);
	b.use(skin);
	// The ring of the tail rotor, its fin and tailplane.
	b.hidden = wreck;
	{
		const int n = 16;
		Rings hoop;
		const float cx = -21.95f, cz = 3.45f;
		for (int i = 0; i <= n; ++i)
		{
			const float a = 6.2831853f * static_cast<float>(i) / static_cast<float>(n), c = std::cos(a), s = std::sin(a), out = 3.15f + 0.5f * std::max(s * 0.4f - c * 0.6f, 0.0f);
			hoop.push_back({ { cx + c * 2.35f, -0.42f, cz + s * 2.35f }, { cx + c * out, -0.3f, cz + s * out }, { cx + c * out, 0.3f, cz + s * out }, { cx + c * 2.35f, 0.42f, cz + s * 2.35f } });
		}
		b.skin(hoop, false, false, 0.6f);
		b.use(kGunmetal);
		b.box(cx - 0.12f, cx + 0.12f, -0.1f, 0.1f, cz - 2.4f, cz + 2.4f, 0.03f);
		b.rod({ cx, -0.32f, cz }, { cx, 0.32f, cz }, 0.45f, 12);
		b.use(skin);
		b.foil({ -20.8f, 0.0f, 6.1f }, { -24.6f, 0.0f, 6.0f }, { -23.6f, 0.0f, 9.3f }, { -26.0f, 0.0f, 9.3f }, kLeft, 0.62f, 0.4f, 0.2f, 1.0f);
	}
	b.hidden = false;
	b.hidden = wreck;
	b.on("ROTOR", "PROPELLER01|CHASSIS");
	b.use(kGunmetal);
	b.turned({ 0.0f, -0.12f, 8.9f }, { 0.0f, -0.12f, 10.0f }, { { 0.0f, 0.9f }, { 0.25f, 1.75f }, { 0.55f, 1.65f }, { 0.8f, 0.9f }, { 1.0f, 0.4f } }, 20);
	for (int i = 0; i < 5; ++i)
	{
		const float a = 1.2566371f * static_cast<float>(i);
		b.turned({ 1.3f * std::cos(a), -0.12f + 1.3f * std::sin(a), 9.35f }, { 2.7f * std::cos(a), -0.12f + 2.7f * std::sin(a), 9.4f }, { { 0.0f, 0.26f }, { 0.6f, 0.24f }, { 1.0f, 0.12f } }, 8);
	}
	b.on("FAN", "PROPELLER02|CHASSIS");
	b.use(kSteel);
	for (int i = 0; i < 8; ++i)
	{
		const float a = 0.7853982f * static_cast<float>(i), c = std::cos(a), s = std::sin(a);
		b.plaque({ -21.95f + c * 1.35f, 0.0f, 3.45f + s * 1.35f }, { -s, 0.35f, c }, { c, 0.0f, s }, 0.42f, 1.75f, 0.05f);
		b.plaque({ -21.95f + c * 1.35f, 0.0f, 3.45f + s * 1.35f }, { s, -0.35f, -c }, { c, 0.0f, s }, 0.42f, 1.75f, 0.05f);
	}
	b.on("PODS", "MISSILEUPGRADE|CHASSIS", "MISSILEUPGRADE");
	b.use(kPanel, true);
	for (float y : { 4.55f, 7.05f })
	{
		b.turned({ -1.1f, y, 1.05f }, { 4.3f, y, 1.05f }, { { 0.0f, 0.5f }, { 0.08f, 0.74f }, { 0.96f, 0.74f }, { 1.0f, 0.66f } }, 16);
		b.tint = kBore;
		for (int i = 0; i < 7; ++i)
		{
			const float a = 1.0471976f * static_cast<float>(i), r = i < 6 ? 0.42f : 0.0f;
			b.turned({ 4.28f, y + r * std::cos(a), 1.05f + r * std::sin(a) }, { 4.34f, y + r * std::cos(a), 1.05f + r * std::sin(a) }, { { 0.0f, 0.16f }, { 1.0f, 0.16f } }, 8);
		}
		b.tint = kPanel;
	}
	b.hidden = false;
	b.on("TEAM", "HOUSECOLOR01|CHASSIS");
	b.use(kTeam);
	b.slab({ { 3.1f, 6.75f }, { 2.5f, 8.75f }, { -4.9f, 8.75f }, { -5.5f, 6.65f } }, -1.25f, 1.25f, 0.2f); // the housing of the mast
	b.hidden = wreck;
	b.foil({ -26.2f + 2.35f, 0.0f, 9.42f }, { -26.2f, 0.0f, 9.42f }, { -26.2f + 2.2f, 4.95f, 9.42f }, { -26.2f, 4.95f, 9.42f }, kUp, 0.36f, 0.3f);
	b.foil({ -26.2f + 2.35f, 0.0f, 9.42f }, { -26.2f, 0.0f, 9.42f }, { -26.2f + 2.2f, -4.95f, 9.42f }, { -26.2f, -4.95f, 9.42f }, kUp, 0.36f, 0.3f);
	b.foil({ -20.2f, 0.0f, 5.9f }, { -24.4f, 0.0f, 6.0f }, { -23.45f, 0.0f, 9.3f }, { -26.0f, 0.0f, 9.3f }, kLeft, 0.68f, 0.45f, 0.0f, 0.2f);
	b.hidden = false;
}

// ---- the Chinook ---------------------------------------------------------------------------------

// GeneralsX @tweak Jarrod Strachan 23/12/2026 Seen from above it passed for the game's own: paler, its
// rotor towers, tanks and engines in this side's stone, broad bands and a star across its back.
const Tint kSage = { 0.345f, 0.395f, 0.275f, 0.5f, 0.0f, Sheet }, kStoneSkin = { 0.60f, 0.59f, 0.53f, 0.48f, 0.0f, Sheet }, kWalk = { 0.20f, 0.205f, 0.20f, 0.85f, 0.0f, Smooth };
void chinookBody(Builder &b, bool bunker)
{
	const bool wreck = b.wear == Burnt;
	b.plates = 1.0f;
	b.smokes({ -21.0f, 3.6f, 10.6f }, 0.75f);
	b.smokes({ -21.0f, -3.6f, 10.6f }, 0.75f);
	b.on("HULL", "CHASSIS");
	b.use(kSage);
	auto tube = [](float x, float w, float low, float top) { return Builder::oval(x, 0.0f, (low + top) * 0.5f, w, (top - low) * 0.5f, (top - low) * 0.5f, 3.6f, 24); };
	const Rings shell = { tube(18.6f, 1.5f, 3.4f, 5.6f), tube(17.6f, 2.7f, 2.7f, 7.1f), tube(15.4f, 3.45f, 2.3f, 9.0f), tube(12.8f, 3.8f, 2.15f, 10.1f), tube(9.0f, 3.9f, 2.1f, 10.4f), tube(2.0f, 3.9f, 2.1f, 10.4f), tube(-6.0f, 3.9f, 2.1f, 10.4f),
		tube(-13.5f, 3.9f, 2.1f, 10.4f), tube(-18.4f, 3.75f, 4.6f, 10.5f), tube(-22.0f, 3.3f, 7.6f, 10.6f) };
	b.skin(shell);
	// Frames that stand out round the hull.
	for (float r : { 3.6f, 5.05f, 6.95f })
		b.over(shell, r, r + 0.055f, -0.08f, 0.58f, 0.1f);
	// The tanks along the sides, stepped, ribbed, with caps to fill them by.
	b.use(kStoneSkin, true);
	auto tank = [](float x, float w, float low, float top) { return Builder::oval(x, 3.5f, (low + top) * 0.5f, w, (top - low) * 0.5f, (top - low) * 0.5f, 4.4f, 16); };
	b.skin({ tank(12.0f, 0.6f, 2.9f, 4.2f), tank(10.4f, 1.5f, 2.1f, 5.5f), tank(3.0f, 1.62f, 2.0f, 5.8f), tank(2.4f, 1.5f, 2.1f, 5.6f), tank(-4.6f, 1.5f, 2.1f, 5.6f), tank(-5.2f, 1.62f, 2.0f, 5.8f), tank(-12.0f, 1.62f, 2.0f, 5.8f), tank(-15.0f, 0.6f, 3.2f, 4.9f) });
	b.use(kGunmetal, true);
	for (float x : { 6.4f, -8.6f })
		b.turned({ x, 4.2f, 5.5f }, { x, 4.3f, 6.0f }, { { 0.0f, 0.42f }, { 0.7f, 0.4f }, { 1.0f, 0.3f } }, 10);
	// The towers of the two rotors: green feet, pale heads.
	auto pylon = [](float z, float x0, float x1, float w, float nose) { return Ring{ { x0, w * 0.35f, z }, { x0 + nose, w, z }, { x1 - nose * 0.6f, w, z }, { x1, w * 0.4f, z }, { x1, -w * 0.4f, z }, { x1 - nose * 0.6f, -w, z }, { x0 + nose, -w, z }, { x0, -w * 0.35f, z } }; };
	b.use(kSage);
	b.block({ pylon(9.4f, 5.6f, 15.0f, 3.0f, 1.8f), pylon(10.9f, 6.3f, 14.2f, 2.6f, 1.6f) }, false);
	b.block({ pylon(9.6f, -22.6f, -10.6f, 3.2f, 2.0f), pylon(11.7f, -22.5f, -11.9f, 2.5f, 1.8f) }, false);
	b.use(kStoneSkin);
	b.block({ pylon(10.9f, 6.5f, 14.0f, 2.45f, 1.5f), pylon(11.6f, 6.7f, 13.8f, 2.25f, 1.45f), pylon(13.2f, 7.4f, 13.3f, 1.8f, 1.2f), pylon(13.5f, 7.9f, 12.9f, 1.4f, 1.0f) }, false);
	b.block({ pylon(11.7f, -22.3f, -12.2f, 2.35f, 1.7f), pylon(12.9f, -22.2f, -12.8f, 2.05f, 1.6f), pylon(15.2f, -21.6f, -13.4f, 1.6f, 1.3f), pylon(15.6f, -21.0f, -14.2f, 1.2f, 1.0f) }, false);
	b.use(kGrille); // the coolers' mouths in the towers' faces
	b.plaque({ 13.72f, 0.0f, 12.0f }, kOnFront, { -0.3f, 0.0f, 1.0f }, 1.5f, 1.0f, 0.1f);
	b.plaque({ -12.86f, 0.0f, 13.6f }, kOnFront, { -0.3f, 0.0f, 1.0f }, 1.1f, 1.5f, 0.1f);
	// The flight deck: a dark mask, panes set in it; a turning eye under the chin, the long probe.
	b.use(kWalk, true);
	b.over(shell, 1.02f, 2.62f, 0.06f, 0.2499f, 0.05f);
	b.use(kCanopy, true);
	b.over(shell, 1.12f, 1.92f, 0.172f, 0.246f, 0.1f);
	b.over(shell, 1.98f, 2.45f, 0.165f, 0.243f, 0.1f);
	b.over(shell, 1.15f, 1.85f, 0.078f, 0.162f, 0.1f);
	b.over(shell, 1.92f, 2.5f, 0.078f, 0.155f, 0.1f);
	b.over(shell, 0.3f, 0.95f, 0.86f, 0.95f, 0.08f);
	b.use(kGunmetal);
	b.turned({ 16.6f, 0.0f, 2.9f }, { 16.6f, 0.0f, 1.5f }, { { 0.0f, 0.6f }, { 0.3f, 0.85f }, { 0.75f, 0.8f }, { 1.0f, 0.35f } }, 14);
	b.tint = kLens;
	b.turned({ 17.2f, 0.0f, 2.1f }, { 17.5f, 0.0f, 2.05f }, { { 0.0f, 0.36f }, { 1.0f, 0.34f } }, 10);
	b.tint = kStoneSkin;
	b.turned({ 11.0f, -3.7f, 5.9f }, { 20.0f, -3.7f, 5.4f }, { { 0.0f, 0.2f }, { 0.03f, 0.42f }, { 0.35f, 0.38f }, { 0.4f, 0.2f }, { 0.94f, 0.16f }, { 0.95f, 0.3f }, { 1.0f, 0.26f } }, 10);
	// Windows; a door on each side with its gun.
	b.use(kFrame, true);
	for (int i = 0; i < 5; ++i)
	{
		const float x = 8.7f - 4.5f * static_cast<float>(i);
		if (bunker && i > 0 && i < 4)
			continue;
		b.tint = kFrame;
		b.turned({ x, 3.7f, 7.9f }, { x, 4.02f, 7.9f }, { { 0.0f, 0.8f }, { 0.8f, 0.8f }, { 1.0f, 0.68f } }, 14);
		b.tint = kCanopy;
		b.turned({ x, 3.7f, 7.9f }, { x, 4.06f, 7.9f }, { { 0.0f, 0.56f }, { 1.0f, 0.53f } }, 12);
	}
	b.tint = kWalk;
	b.plaque({ 11.4f, 3.72f, 6.9f }, kOnLeft, kUp, 2.0f, 3.0f, 0.16f, 0.03f);
	b.tint = kGunmetal;
	b.box(11.1f, 11.7f, 3.8f, 4.5f, 6.5f, 7.0f, 0.06f);
	b.turned({ 11.4f, 4.3f, 6.8f }, { 12.9f, 5.9f, 6.5f }, { { 0.0f, 0.16f }, { 0.4f, 0.15f }, { 0.42f, 0.09f }, { 1.0f, 0.08f } }, 7);
	// Engines out beside the rear tower: a finned drum over each mouth.
	b.use(kStoneSkin, true);
	b.turned({ -13.2f, 3.75f, 10.8f }, { -20.4f, 3.75f, 10.5f }, { { 0.0f, 1.0f }, { 0.06f, 1.3f }, { 0.75f, 1.32f }, { 1.0f, 1.0f } }, 18, false);
	b.box(-18.6f, -14.6f, 2.0f, 3.4f, 10.2f, 11.2f, 0.2f);
	b.use(kDark, true);
	Line fins = { { 0.0f, 0.0f }, { 0.02f, 0.7f } };
	for (int i = 0; i < 5; ++i)
	{
		const float t = 0.08f + 0.17f * static_cast<float>(i);
		fins.insert(fins.end(), { { t, 0.95f }, { t + 0.01f, 1.16f }, { t + 0.09f, 1.16f }, { t + 0.1f, 0.95f } });
	}
	b.turned({ -10.9f, 3.75f, 10.88f }, { -13.4f, 3.75f, 10.8f }, fins, 14, false);
	b.use(kHot, true);
	b.turned({ -20.2f, 3.75f, 10.5f }, { -21.8f, 3.9f, 10.6f }, { { 0.0f, 1.0f }, { 1.0f, 0.85f } }, 16, false);
	b.use(kBore, true);
	b.turned({ -20.2f, 3.75f, 10.5f }, { -21.8f, 3.9f, 10.6f }, { { 1.0f, 0.85f }, { 0.5f, 0.74f }, { 0.5f, 0.0f } }, 16, false);
	// Wheels: two pairs in front, one each behind.
	b.stamps = { { b.part, { 5.2f, 4.3f, 1.05f }, false }, { b.part, { 5.2f, -4.3f, 1.05f }, true }, { b.part, { -14.0f, 4.2f, 1.05f }, false }, { b.part, { -14.0f, -4.2f, 1.05f }, true } };
	b.tyre({ 0.0f, 0.0f, 0.0f }, 1.12f, 0.95f, 12, kDish);
	b.tint = kGunmetal;
	b.rod({ 0.0f, -0.5f, 0.0f }, { 0.4f, -0.7f, 1.9f }, 0.24f, 8);
	// Along its back: walks each side of the shaft's ribbed tunnel, the star, hatches, aerials.
	b.use(kWalk, true);
	b.over(shell, 4.1f, 6.9f, 0.2f, 0.222f, 0.05f);
	b.use(kStoneSkin);
	for (int i = 0; i < 4; ++i)
	{
		const float x = 5.4f - 1.75f * static_cast<float>(i);
		b.box(x - 1.6f, x, -0.75f, 0.75f, 10.2f, 10.95f, 0.2f);
	}
	for (int i = 0; i < 2; ++i)
		b.box(-10.4f + 1.75f * static_cast<float>(i), -8.8f + 1.75f * static_cast<float>(i), -0.75f, 0.75f, 10.2f, 10.95f, 0.2f);
	b.tint = kBlack;
	b.turned({ -4.2f, 0.0f, 10.1f }, { -4.2f, 0.0f, 10.72f }, { { 0.0f, 2.42f }, { 0.8f, 2.42f }, { 1.0f, 2.3f } }, 24);
	b.tint = kWhite;
	b.star(-4.2f, 0.0f, 10.78f, 2.1f);
	b.use(kPanel, true);
	b.box(3.6f, 5.0f, 1.5f, 2.6f, 10.0f, 10.55f, 0.12f);
	b.turned({ 0.4f, 2.3f, 10.0f }, { 0.4f, 2.3f, 10.8f }, { { 0.0f, 0.4f }, { 0.6f, 0.4f }, { 1.0f, 0.2f } }, 10);
	b.use(kPanel);
	b.louvre({ -17.5f, 0.0f, 15.62f }, kOnTop, kLeft, 3.0f, 1.3f, 4, 0.12f);
	b.louvre({ 10.3f, 0.0f, 13.52f }, kOnTop, kLeft, 1.6f, 1.2f, 3, 0.08f);
	b.tint = kStoneSkin; // the ramp
	b.plaque({ -18.2f, 0.0f, 4.72f }, kOnBack, { -0.8f, 0.0f, 0.72f }, 5.4f, 5.0f, 0.18f, 0.05f);
	b.tint = kWalk;
	for (float t : { -1.5f, 0.0f, 1.5f })
		b.plaque(V3{ -18.2f, 0.0f, 4.72f } + unit(V3{ -0.8f, 0.0f, 0.72f }) * t, kOnBack, { -0.8f, 0.0f, 0.72f }, 4.6f, 0.2f, 0.26f);
	b.use(kBlack);
	for (float s : { 1.0f, -1.0f })
	{
		b.tint = kBlack;
		b.stencil({ -17.6f, s * 1.92f, 14.0f }, { -s, 0.0f, 0.0f }, { 0.0f, -0.2f * s, 1.0f }, 1.7f, "35");
		if (!bunker)
		{
			b.tint = kMark;
			b.roundel({ -11.6f, s * 3.98f, 8.0f }, { -s, 0.0f, 0.0f }, kUp, 0.85f);
		}
	}

	b.hidden = wreck;
	auto head = [&](const char *name, const char *bones, V3 at) {
		b.on(name, bones);
		b.use(kGunmetal);
		b.turned(at + V3{ 0.0f, 0.0f, -0.8f }, at + V3{ 0.0f, 0.0f, 0.1f }, { { 0.0f, 0.8f }, { 0.4f, 0.8f }, { 0.45f, 1.45f }, { 0.9f, 1.4f }, { 1.0f, 1.1f } }, 18);
		for (int i = 0; i < 3; ++i)
		{
			const float a = 2.0943951f * static_cast<float>(i);
			const V3 way = { std::cos(a), std::sin(a), 0.0f }, off = V3{ -way.y, way.x, 0.0f } * 0.5f;
			b.tint = kGunmetal;
			b.turned(at + way * 0.9f + V3{ 0.0f, 0.0f, -0.2f }, at + way * 3.2f, { { 0.0f, 0.4f }, { 0.55f, 0.38f }, { 0.6f, 0.5f }, { 0.75f, 0.5f }, { 1.0f, 0.18f } }, 8);
			b.tint = kSteel;
			b.rod(at + way * 0.8f + off + V3{ 0.0f, 0.0f, -0.5f }, at + way * 2.1f + off + V3{ 0.0f, 0.0f, -0.1f }, 0.1f, 5);
		}
		b.tint = kStoneSkin;
		b.turned(at + V3{ 0.0f, 0.0f, 0.05f }, at + V3{ 0.0f, 0.0f, 0.75f }, { { 0.0f, 1.0f }, { 0.4f, 0.9f }, { 0.8f, 0.55f }, { 1.0f, 0.1f } }, 16);
	};
	head("ROTORF", "PROPELLER01|CHASSIS", { 11.13f, 0.06f, 14.05f });
	head("ROTORR", "PROPELLER02|CHASSIS", { -18.67f, 0.06f, 16.0f });
	b.hidden = false;

	// The team's: two broad bands over its back, one round each tower and engine, a line down the side.
	b.on("TEAM", "HOUSECOLOR01|CHASSIS");
	b.use(kTeam);
	b.over(shell, 4.05f, 4.42f, -0.03f, 0.53f, 0.12f);
	b.over(shell, 6.18f, 6.48f, -0.03f, 0.53f, 0.12f);
	b.block({ pylon(11.55f, 6.55f, 13.95f, 2.36f, 1.5f), pylon(12.35f, 6.95f, 13.6f, 2.16f, 1.4f) });
	b.block({ pylon(12.0f, -22.5f, -12.2f, 2.42f, 1.75f), pylon(13.0f, -22.4f, -12.7f, 2.16f, 1.65f) });
	b.use(kTeam, true);
	b.over(shell, 4.42f, 6.18f, 0.0f, 0.022f, 0.09f);
	b.turned({ -14.4f, 3.75f, 10.75f }, { -17.6f, 3.75f, 10.62f }, { { 0.0f, 1.3f }, { 0.02f, 1.4f }, { 0.98f, 1.4f }, { 1.0f, 1.31f } }, 18, false);
}
void chinook(Builder &b) { chinookBody(b, false); }
// The air force's: larger, armoured galleries hung on its sides, three guns in each.
void chinookAirForce(Builder &b)
{
	// GeneralsX @bugfix Jarrod Strachan 23/12/2026 The body sat 1 forward of the joints its rotors turn on.
	b.fit = [](V3 p) { return V3{ 1.14f + p.x * 1.203f, p.y * 1.17f, p.z * 1.2f }; };
	chinookBody(b, true);
	b.fit = [](V3 p) { return V3{ 2.2f + p.x * 1.2f, p.y * 1.17f, p.z * 1.2f }; }; // (the galleries hang where the game's do)
	b.on("GALLERY", "BUNKER01|CHASSIS");
	b.hidden = b.wear == Burnt;
	b.plates = 0.8f;
	const Tint plate = { 0.60f, 0.59f, 0.545f, 0.5f, 0.0f, Painted };
	auto wall = [](float x0, float x1, float y0, float y1, float z) { return Ring{ { x0, 3.7f, z }, { x1, 3.7f, z }, { x1, y0, z }, { x1 - 1.4f, y1, z }, { x0 + 1.4f, y1, z }, { x0, y0, z } }; };
	b.use(plate, true);
	b.block({ wall(-10.6f, 1.6f, 4.4f, 4.7f, 1.9f), wall(-11.4f, 2.4f, 4.9f, 5.7f, 2.9f), wall(-11.4f, 2.4f, 5.0f, 5.85f, 5.2f) });
	b.block({ wall(-11.4f, 2.4f, 5.0f, 5.85f, 6.7f), wall(-11.4f, 2.4f, 4.9f, 5.7f, 8.0f), wall(-10.9f, 1.9f, 4.4f, 4.9f, 8.7f) });
	b.use(kBore, true);
	b.block({ wall(-11.0f, 2.0f, 4.7f, 5.2f, 5.1f), wall(-11.0f, 2.0f, 4.7f, 5.2f, 6.8f) });
	b.use(plate, true);
	for (float x : { -11.0f, -7.1f, -2.6f, 1.3f })
		b.box(x, x + 0.8f, 4.6f, 5.6f, 5.1f, 6.8f, 0.08f);
	for (float x : { -8.7f, -4.5f, -0.3f })
	{
		b.tint = kBronze;
		b.turned({ x, 4.9f, 5.95f }, { x, 6.2f, 5.9f }, { { 0.0f, 0.5f }, { 0.8f, 0.46f }, { 1.0f, 0.3f } }, 10);
		b.tint = kGunmetal;
		b.turned({ x, 6.0f, 5.9f }, { x, 8.0f, 5.7f }, { { 0.0f, 0.24f }, { 0.3f, 0.22f }, { 0.32f, 0.14f }, { 0.9f, 0.13f }, { 0.91f, 0.2f }, { 1.0f, 0.19f } }, 8);
		b.tint = plate;
	}
	b.use(plate); // the hoops over its back that hold them
	for (float x : { -10.6f, 1.0f })
	{
		b.beam({ { -4.7f, 8.4f }, { -3.95f, 8.4f }, { -3.95f, 10.3f }, { -3.1f, 10.95f }, { 3.1f, 10.95f }, { 3.95f, 10.3f }, { 3.95f, 8.4f }, { 4.7f, 8.4f }, { 4.7f, 10.6f }, { 3.4f, 11.6f }, { -3.4f, 11.6f }, { -4.7f, 10.6f } }, x, x + 0.8f, 0.08f);
	}
	b.on("GALLERYTEAM", "BUNKER01|CHASSIS");
	b.use(kTeam, true);
	b.block({ wall(-11.5f, 2.5f, 5.05f, 5.92f, 7.0f), wall(-11.5f, 2.5f, 4.98f, 5.82f, 7.7f) });
	b.on("GALLERY", "BUNKER01|CHASSIS");
	for (float s : { 1.0f, -1.0f })
	{
		b.use(plate);
		b.badge({ -4.5f, s * 5.78f, 3.9f }, { -s, 0.0f, 0.0f }, kUp, 1.05f);
	}
	b.hidden = false;
}

// ---- the Warthog ---------------------------------------------------------------------------------

void warthog(Builder &b)
{
	const bool wreck = b.wear == Burnt;
	const Tint camo = { 0.21f, 0.315f, 0.205f, 0.55f, 0.0f, Sheet, 0.115f, 0.185f, 0.12f, 1.0f };
	b.plates = 1.0f;
	b.on("HULL", "CHASSIS");
	b.use(camo);
	auto body = [](float x, float z, float w, float up, float down) { return Builder::oval(x, 0.0f, z, w, up, down, 2.5f, 20); };
	b.skin({ body(17.6f, 0.45f, 0.5f, 0.5f, 0.45f), body(16.6f, 0.6f, 0.95f, 0.85f, 0.85f), body(14.2f, 0.95f, 1.3f, 1.25f, 1.2f), body(10.5f, 1.2f, 1.5f, 1.7f, 1.4f), body(7.5f, 1.35f, 1.55f, 2.1f, 1.45f), body(2.5f, 1.4f, 1.55f, 1.85f, 1.45f),
		body(-4.0f, 1.45f, 1.45f, 1.6f, 1.35f), body(-10.0f, 1.6f, 1.1f, 1.2f, 1.05f), body(-16.0f, 1.9f, 0.7f, 0.75f, 0.7f), body(-18.7f, 2.0f, 0.25f, 0.3f, 0.3f) });
	hood(b, { { 13.6f, 0.25f, 1.9f, 0.1f }, { 12.6f, 0.95f, 1.95f, 1.45f }, { 11.4f, 1.12f, 2.1f, 2.25f }, { 9.8f, 1.12f, 2.35f, 2.2f }, { 8.5f, 0.95f, 2.6f, 1.35f }, { 7.7f, 0.4f, 2.8f, 0.6f } }, { 1, 2, 4 }, kFrame);
	// The gun: seven barrels in a collar.
	b.use(kGunmetal);
	b.turned({ 16.4f, 0.12f, -0.1f }, { 18.3f, 0.12f, -0.1f }, { { 0.0f, 0.62f }, { 0.9f, 0.6f }, { 1.0f, 0.5f } }, 16);
	for (int i = 0; i < 7; ++i)
	{
		const float a = 0.8975979f * static_cast<float>(i);
		b.rod({ 17.8f, 0.12f + 0.31f * std::cos(a), -0.1f + 0.31f * std::sin(a) }, { 20.2f, 0.12f + 0.31f * std::cos(a), -0.1f + 0.31f * std::sin(a) }, 0.115f, 7);
	}
	b.turned({ 19.4f, 0.12f, -0.1f }, { 19.7f, 0.12f, -0.1f }, { { 0.0f, 0.47f }, { 1.0f, 0.47f } }, 14);
	// Teeth and eyes on the nose.
	b.use(kRed, true);
	b.plaque({ 15.2f, 1.17f, 0.35f }, { -1.0f, 0.2f, 0.0f }, { 0.0f, 0.12f, 1.0f }, { { -1.3f, -0.1f }, { -0.2f, -0.4f }, { 1.35f, 0.15f }, { 1.45f, 0.4f }, { -0.1f, 0.12f }, { -1.35f, 0.22f } }, 0.12f);
	b.use(kWhite, true);
	for (int i = 0; i < 6; ++i)
		b.plaque({ 16.25f - 0.42f * static_cast<float>(i), 1.02f + 0.075f * static_cast<float>(i), 0.38f + 0.012f * static_cast<float>(i) }, { -1.0f, 0.2f, 0.0f }, { 0.0f, 0.12f, 1.0f }, { { -0.17f, 0.14f }, { 0.0f, -0.22f }, { 0.17f, 0.14f } }, 0.2f);
	b.plaque({ 15.0f, 1.18f, 1.25f }, { -1.0f, 0.2f, 0.0f }, { 0.0f, -0.3f, 1.0f }, { { -0.35f, -0.05f }, { 0.3f, -0.18f }, { 0.35f, 0.18f } }, 0.12f);
	b.use(kBlack, true);
	b.plaque({ 14.95f, 1.18f, 1.24f }, { -1.0f, 0.2f, 0.0f }, { 0.0f, -0.3f, 1.0f }, 0.15f, 0.17f, 0.17f);
	// Straight wings; the flaps are the team's.
	const V3 la = { 3.2f, 1.2f, 0.55f }, ta = { -3.0f, 1.2f, 0.55f }, lm = { 3.0f, 7.0f, 0.55f }, tm = { -2.9f, 7.0f, 0.55f }, lb = { 2.5f, 22.0f, 1.15f }, tb = { -2.0f, 22.0f, 1.15f };
	b.use(camo, true);
	b.foil(la, ta, lm, tm, kUp, 1.05f, 0.95f);
	b.foil(lm, tm, lb, tb, kUp, 0.95f, 0.5f, 0.0f, 0.78f);
	b.foil(lb - (lb - lm) * 0.1f, tb - (tb - tm) * 0.1f, lb, tb, kUp, 0.55f, 0.5f, 0.785f, 1.0f);
	// Wheel housings.
	b.skin({ Builder::oval(6.2f, 7.0f, 0.1f, 0.2f, 0.2f, 0.2f, 2.0f, 14), Builder::oval(5.0f, 7.0f, 0.05f, 0.85f, 0.75f, 0.85f, 2.4f, 14), Builder::oval(0.6f, 7.0f, 0.0f, 0.9f, 0.75f, 0.95f, 2.4f, 14), Builder::oval(-1.4f, 7.0f, 0.1f, 0.25f, 0.2f, 0.2f, 2.0f, 14) });
	b.use(kRubber, true);
	b.rod({ 2.6f, 6.65f, -0.7f }, { 2.6f, 7.35f, -0.7f }, 0.55f, 14);
	// Two fat engines on the back.
	b.use(camo, true);
	b.rod({ -5.4f, 1.0f, 2.3f }, { -5.4f, 2.6f, 3.0f }, 0.75f, 8);
	b.turned({ -2.6f, 3.6f, 3.6f }, { -9.4f, 3.6f, 3.45f }, { { 0.0f, 1.72f }, { 0.03f, 1.92f }, { 0.12f, 2.08f }, { 0.5f, 2.1f }, { 0.8f, 1.85f }, { 0.86f, 1.65f } }, 24, false);
	b.use(kSteel, true);
	b.turned({ -2.6f, 3.6f, 3.6f }, { -9.4f, 3.6f, 3.45f }, { { 0.16f, 1.6f }, { 0.0f, 1.72f } }, 24, false);
	b.use(kBore, true);
	b.turned({ -4.4f, 3.6f, 3.6f }, { -3.6f, 3.6f, 3.6f }, { { 0.0f, 1.62f }, { 1.0f, 1.6f } }, 20);
	b.use(kGunmetal, true);
	b.turned({ -3.7f, 3.6f, 3.6f }, { -2.8f, 3.6f, 3.6f }, { { 0.0f, 0.62f }, { 0.6f, 0.4f }, { 1.0f, 0.0f } }, 14);
	for (int i = 0; i < 14; ++i)
	{
		const float a = 0.4487990f * static_cast<float>(i), c = std::cos(a), s = std::sin(a);
		b.plaque({ -3.45f, 3.6f + c * 1.05f, 3.6f + s * 1.05f }, { 0.4f, -s, c }, { 0.0f, c, s }, 0.32f, 1.05f, 0.03f);
	}
	b.use(kHot, true);
	b.turned({ -8.2f, 3.6f, 3.48f }, { -9.9f, 3.6f, 3.44f }, { { 0.0f, 1.5f }, { 1.0f, 1.12f } }, 20, false);
	b.turned({ -8.2f, 3.6f, 3.48f }, { -10.5f, 3.6f, 3.44f }, { { 0.4f, 0.72f }, { 1.0f, 0.0f } }, 14, false);
	b.use(kBore, true);
	b.turned({ -8.2f, 3.6f, 3.48f }, { -9.9f, 3.6f, 3.44f }, { { 1.0f, 1.12f }, { 0.6f, 1.0f }, { 0.6f, 0.0f } }, 20, false);
	// Tail: one plane across, a fin on each end.
	const V3 p0 = { -13.2f, 0.0f, 2.0f }, p1 = { -17.6f, 0.0f, 2.0f }, q0 = { -13.4f, 7.3f, 2.0f }, q1 = { -17.6f, 7.3f, 2.0f };
	b.use(camo, true);
	b.foil(p0, p1, q0, q1, kUp, 0.6f, 0.5f, 0.0f, 0.72f);
	b.hidden = wreck;
	{
		b.foil({ -12.6f, 7.35f, 0.2f }, { -18.2f, 7.35f, 0.2f }, { -13.6f, 7.35f, 6.6f }, { -18.4f, 7.35f, 6.6f }, kLeft, 0.5f, 0.34f, 0.0f, 0.7f);
		b.foil({ -12.6f, 7.35f, 0.6f }, { -18.7f, 7.35f, 0.6f }, { -13.6f, 7.35f, 6.1f }, { -19.0f, 7.35f, 6.1f }, kLeft, 0.46f, 0.32f, 0.715f, 1.0f);
	}
	b.hidden = false;
	b.use(kMark);
	for (float s : { 1.0f, -1.0f })
	{
		b.roundel({ 0.8f, s * 12.6f, 1.27f }, kRight, kFore, 0.75f);
		b.hidden = wreck;
			b.stencil({ -14.9f, s * 7.63f, 4.6f }, { -s, 0.0f, 0.0f }, kUp, 1.1f, "57");
		b.hidden = false;
	}
	b.use(kGunmetal, true);
	for (float y : { 10.8f, 14.8f, 18.6f })
		b.slab({ { 2.2f, 0.7f }, { 1.9f, 0.0f + (y - 10.8f) * 0.05f }, { -0.9f, 0.0f + (y - 10.8f) * 0.05f }, { -1.3f, 0.7f } }, y - 0.14f, y + 0.14f, 0.03f);

	static const char *names[6] = { "MISSILE1", "MISSILE2", "MISSILE3", "MISSILE4", "MISSILE5", "MISSILE6" }, *bones[6] = { "MISSILE01", "MISSILE02", "MISSILE03", "MISSILE04", "MISSILE05", "MISSILE06" };
	const V3 at[6] = { { 0.0f, 10.8f, -0.4f }, { 0.0f, -11.0f, -0.4f }, { 0.0f, 14.75f, -0.15f }, { 0.0f, -14.85f, -0.15f }, { 0.0f, 18.65f, 0.15f }, { 0.0f, -18.75f, 0.15f } };
	std::vector<Stamp> all;
	for (int i = 0; i < 6; ++i)
	{
		b.on(names[i], bones[i]);
		all.push_back({ b.part, at[i], false });
	}
	b.stamps = all;
	b.hidden = wreck;
	b.tint = { 0.62f, 0.62f, 0.58f, 0.45f, 0.0f, Smooth };
	b.turned({ -2.8f, 0.0f, 0.0f }, { 5.1f, 0.0f, 0.0f }, { { 0.0f, 0.36f }, { 0.02f, 0.42f }, { 0.76f, 0.42f }, { 0.8f, 0.4f } }, 14, false);
	b.tint = kGunmetal;
	b.turned({ -2.8f, 0.0f, 0.0f }, { 5.1f, 0.0f, 0.0f }, { { 0.8f, 0.4f }, { 0.9f, 0.3f }, { 0.97f, 0.12f }, { 1.0f, 0.0f } }, 14, false);
	b.tint = kTeam;
	b.turned({ -2.8f, 0.0f, 0.0f }, { 5.1f, 0.0f, 0.0f }, { { 0.03f, 0.42f }, { 0.035f, 0.46f }, { 0.13f, 0.46f }, { 0.135f, 0.42f } }, 14, false);
	for (int i = 0; i < 4; ++i)
	{
		const float a = 0.7853982f + 1.5707963f * static_cast<float>(i), c = std::cos(a), s = std::sin(a);
		b.foil({ -1.0f, 0.4f * c, 0.4f * s }, { -2.75f, 0.4f * c, 0.4f * s }, { -2.0f, 1.15f * c, 1.15f * s }, { -2.95f, 1.15f * c, 1.15f * s }, { 0.0f, -s, c }, 0.14f, 0.08f, 0.0f, 1.0f, true);
	}
	b.hidden = false;
	b.on("TEAM", "HOUSECOLOR01|CHASSIS");
	b.use(kTeam, true);
	b.foil(lm, tm, lb - (lb - lm) * 0.105f, tb - (tb - tm) * 0.105f, kUp, 0.98f, 0.58f, 0.785f, 1.0f);
	b.foil(p0 + V3{ 0.0f, 0.9f, 0.0f }, p1 + V3{ 0.0f, 0.9f, 0.0f }, q0 - V3{ 0.0f, 0.3f, 0.0f }, q1 - V3{ 0.0f, 0.3f, 0.0f }, kUp, 0.62f, 0.52f, 0.73f, 1.0f);
}

// ---- the Stealth Fighter: nothing but flat faces --------------------------------------------------

void nighthawk(Builder &b)
{
	b.plates = 1.3f;
	b.on("HULL", "CHASSIS");
	b.use(kGraphite, true);
	const V3 nose = { 19.4f, 0.0f, 0.75f }, apex = { 10.6f, 0.0f, 4.45f }, brow = { 8.4f, 1.35f, 4.2f }, sill = { 10.2f, 2.65f, 1.55f }, hump = { -1.0f, 1.5f, 3.95f }, hip = { 3.0f, 4.4f, 1.85f }, chine = { 7.6f, 4.45f, 0.75f };
	const V3 rootLead = { 2.8f, 6.3f, 0.65f }, back = { -11.4f, 2.7f, 2.35f }, side = { -7.6f, 5.0f, 1.35f }, tail = { -12.6f, 0.0f, 1.95f }, ridge = { -1.0f, 0.0f, 4.1f }, lip = { -10.6f, 3.6f, 0.8f };
	++b.shape;
	// (each facet by its corners, from outside counter-clockwise, on the left)
	auto facet = [&](std::initializer_list<V3> c) {
		Ring r(c);
		V3 n = {};
		for (size_t i = 1; i + 1u < r.size(); ++i)
			n = n + cross(r[i] - r[0], r[i + 1u] - r[0]);
		if (n.z < 0.0f)
			std::reverse(r.begin(), r.end());
		b.face(r);
	};
	facet({ nose, sill, apex });
	facet({ apex, sill, brow });
	facet({ nose, chine, sill });
	facet({ apex, brow, hump, ridge });
	facet({ sill, hip, brow });
	facet({ brow, hip, hump });
	facet({ sill, chine, hip });
	facet({ chine, rootLead, hip });
	facet({ hip, side, hump });
	facet({ hip, rootLead, side });
	facet({ hump, side, back });
	facet({ hump, back, tail, ridge });
	facet({ side, lip, back });
	// Flat underneath.
	Ring floor = { { 19.4f, 0.0f, 0.7f }, { 19.4f, 0.0f, 0.7f }, { 7.6f, 4.45f, 0.55f }, { 2.8f, 6.3f, 0.4f }, { -7.6f, 5.0f, 0.5f }, { -10.6f, 3.6f, 0.55f }, { -12.6f, 0.0f, 0.7f } };
	floor.erase(floor.begin());
	std::reverse(floor.begin(), floor.end());
	b.face(floor);
	b.face({ { 19.4f, 0.0f, 0.7f }, { 7.6f, 4.45f, 0.55f }, chine, nose });
	b.face({ { 7.6f, 4.45f, 0.55f }, { 2.8f, 6.3f, 0.4f }, rootLead, chine });
	b.face({ { 2.8f, 6.3f, 0.4f }, { -7.6f, 5.0f, 0.5f }, side, rootLead });
	b.face({ { -7.6f, 5.0f, 0.5f }, { -10.6f, 3.6f, 0.55f }, lip, side });
	b.face({ { -10.6f, 3.6f, 0.55f }, { -12.6f, 0.0f, 0.7f }, tail, back, lip });
	const V3 la = { 5.2f, 5.0f, 0.68f }, ta = { -8.4f, 4.6f, 0.75f }, lb = { -10.0f, 12.35f, 0.25f }, tb = { -13.0f, 11.9f, 0.25f };
	b.foil(la, ta, lb, tb, kUp, 0.75f, 0.2f, 0.0f, 0.8f, true);
	b.foil(la + (lb - la) * 0.12f, ta + (tb - ta) * 0.12f, la + (lb - la) * 0.55f, ta + (tb - ta) * 0.55f, kUp, 0.7f, 0.45f, 0.81f, 1.0f, true);
	b.foil(la + (lb - la) * 0.57f, ta + (tb - ta) * 0.57f, la + (lb - la) * 0.95f, ta + (tb - ta) * 0.95f, kUp, 0.44f, 0.24f, 0.81f, 1.0f, true);
	b.hidden = b.wear == Burnt;
	{
		const V3 lean = { 0.0f, 0.66f, -0.75f };
		b.foil({ -8.2f, 0.25f, 2.3f }, { -13.2f, 0.25f, 1.95f }, { -15.9f, 2.7f, 4.8f }, { -19.4f, 2.5f, 4.75f }, lean, 0.42f, 0.14f, 0.0f, 0.62f, true);
		b.foil({ -8.2f, 0.25f, 2.3f }, { -13.2f, 0.25f, 1.95f }, { -15.9f, 2.7f, 4.8f }, { -19.4f, 2.5f, 4.75f }, lean, 0.42f, 0.14f, 0.63f, 1.0f, true);
	}
	b.hidden = false;
	// Panes and their dark-gold glint, gridded intakes, the slot of the exhaust.
	const Tint gold = { 0.20f, 0.17f, 0.10f, 0.06f };
	b.use(gold, true);
	auto on = [&](V3 p, V3 q, V3 r, float in) { // a pane within a facet
		V3 n = unit(cross(q - p, r - p));
		if (n.z < 0.0f)
		{
			std::swap(q, r);
			n = n * -1.0f;
		}
		const V3 m = (p + q + r) * (1.0f / 3.0f);
		Ring a = { m + (p - m) * in, m + (q - m) * in, m + (r - m) * in }, c = a;
		for (V3 &v : a) v = v - n * 0.03f;
		for (V3 &v : c) v = v + n * 0.07f;
		b.loft({ a, c }, false);
	};
	on(nose + (apex - nose) * 0.52f + (sill - nose) * 0.0f, nose + (apex - nose) * 0.97f, nose + (sill - nose) * 0.85f + V3{ 0.2f, 0.0f, 0.25f }, 0.8f);
	on(apex, brow, sill, 0.66f);
	b.use(kPanel, true);
	b.plaque({ 7.55f, 3.25f, 2.6f }, { -0.95f, 0.62f, 0.0f }, { -0.35f, -0.75f, 1.0f }, 1.9f, 1.3f, 0.12f, 0.04f);
	b.use(kBore, true);
	for (int i = 0; i < 4; ++i)
		b.plaque(V3{ 7.55f, 3.25f, 2.6f } + unit(V3{ -0.95f, 0.62f, 0.0f }) * (0.42f * static_cast<float>(i) - 0.63f), { -0.95f, 0.62f, 0.0f }, { -0.35f, -0.75f, 1.0f }, 0.3f, 1.05f, 0.16f);
	b.use(kSteel, true);
	b.plaque({ -11.75f, 1.75f, 1.42f }, { -0.555f, -1.0f, 0.0f }, { 0.1f, -0.05f, 1.0f }, 2.9f, 0.85f, 0.14f, 0.03f);
	b.use(kBore, true);
	for (int i = 0; i < 6; ++i)
		b.plaque(V3{ -11.75f, 1.75f, 1.42f } + unit(V3{ -0.555f, -1.0f, 0.0f }) * (0.44f * static_cast<float>(i) - 1.1f), { -0.555f, -1.0f, 0.0f }, { 0.1f, -0.05f, 1.0f }, 0.3f, 0.6f, 0.19f);
	b.use({ 0.5f, 0.5f, 0.5f, 0.5f, 0.0f, Smooth });
	for (float s : { 1.0f, -1.0f })
		b.roundel({ -4.2f, s * 8.0f, 0.86f }, kRight, kFore, 0.62f);
	b.on("TEAM", "HOUSECOLOR01|CHASSIS");
	b.use(kTeam, true);
	// Two bars on the shoulders.
	const V3 n = unit(cross(hip - brow, hump - brow)), out = n.z < 0.0f ? n * -1.0f : n;
	const V3 down = unit(cross(unit(hump - brow), out)) * (dot(cross(unit(hump - brow), out), hip - brow) < 0.0f ? -1.25f : 1.25f);
	auto on2 = [&](float t, float w) { return brow + (hump - brow) * t + down * w; };
	Ring low = { on2(0.06f, 0.08f), on2(0.96f, 0.08f), on2(0.88f, 1.0f), on2(0.2f, 1.0f) }, high = low;
	for (V3 &v : low) v = v - out * 0.04f;
	for (V3 &v : high) v = v + out * 0.13f;
	V3 turn = cross(low[1] - low[0], low[2] - low[0]);
	if (dot(turn, out) < 0.0f)
	{
		std::reverse(low.begin(), low.end());
		std::reverse(high.begin(), high.end());
	}
	b.loft({ low, high });
}

// ---- the stealth bomber: a wing and nothing else ---------------------------------------------------

void spirit(Builder &b)
{
	const Tint slate = { 0.175f, 0.22f, 0.27f, 0.45f, 0.05f, Sheet };
	b.plates = 2.4f;
	b.on("HULL", "CHASSIS");
	b.use(slate, true);
	// Ribs from the middle outwards; the trailing edge runs in and out like a saw.
	struct Rib { float y, lead, trail, z, up, down; };
	const Rib ribs[] = { { 0.0f, 32.2f, -32.6f, 0.0f, 3.2f, 2.8f }, { 8.8f, 23.2f, -20.8f, 0.0f, 2.9f, 2.6f }, { 15.0f, 16.9f, -29.0f, 0.0f, 2.2f, 2.0f }, { 27.4f, 4.2f, -16.6f, 0.0f, 1.2f, 1.1f }, { 45.8f, -14.6f, -33.0f, 0.0f, 0.7f, 0.6f }, { 54.9f, -23.9f, -24.6f, 0.0f, 0.15f, 0.12f } };
	Rings wing;
	for (const Rib &r : ribs)
	{
		Ring o;
		auto at = [&](float c, bool top) { const float h = std::pow(c, 0.6f) * std::pow(1.0f - c, 0.75f) * 1.85f; return V3{ r.lead + (r.trail - r.lead) * c, r.y, r.z + (top ? r.up : -r.down) * h + (top ? 0.06f : -0.06f) }; };
		for (int i = 0; i <= 9; ++i)
			o.push_back(at(static_cast<float>(i * i) / 81.0f * 0.995f + 0.002f, true));
		for (int i = 9; i >= 0; --i)
			o.push_back(at(static_cast<float>(i * i) / 81.0f * 0.995f + 0.002f, false));
		wing.push_back(o);
	}
	b.skin(wing, false, true, 1.0f);
	// The body and the two engine housings beside it.
	b.use(slate);
	auto hump = [](float x, float y, float w, float h) { return Builder::oval(x, y, 0.6f, w, h, 1.0f, 2.2f, 20); };
	const Rings shell = { hump(29.6f, 0.0f, 0.5f, 0.6f), hump(26.0f, 0.0f, 3.3f, 3.1f), hump(20.0f, 0.0f, 5.1f, 5.3f), hump(10.0f, 0.0f, 5.9f, 6.0f), hump(-4.0f, 0.0f, 5.5f, 5.3f), hump(-18.0f, 0.0f, 4.0f, 3.0f), hump(-27.0f, 0.0f, 2.0f, 0.9f) };
	b.skin(shell);
	b.use(slate, true);
	b.skin({ hump(11.6f, 10.4f, 2.2f, 2.7f), hump(8.0f, 10.4f, 3.2f, 3.6f), hump(-4.0f, 10.4f, 3.0f, 3.2f), hump(-14.0f, 10.2f, 2.4f, 1.7f), hump(-19.0f, 10.0f, 1.6f, 0.7f) }, false);
	mouth(b, hump(11.6f, 10.4f, 2.2f, 2.7f), kAft, 1.5f, 0.3f, kDark, kBore);
	b.use(kBore, true);
	b.plate({ { -14.8f, 8.9f }, { -19.6f, 8.6f }, { -19.6f, 11.4f }, { -14.8f, 11.6f } }, 1.9f, 2.25f, 0.1f);
	// Flight deck.
	b.use(kCanopy, true);
	b.over(shell, 0.95f, 1.45f, 0.165f, 0.242f, 0.12f);
	b.over(shell, 1.12f, 1.7f, 0.09f, 0.152f, 0.12f);
	// Elevons, seen as darker panels let into the saw's teeth.
	b.use({ 0.105f, 0.12f, 0.14f, 0.5f, 0.05f, Smooth }, true);
	auto panel = [&](float y0, float y1, float back0, float back1, float wide, float z) {
		b.plate({ { back0 + wide, y0 }, { back0 + 0.5f, y0 }, { back1 + 0.5f, y1 }, { back1 + wide, y1 } }, z - 0.4f, z, 0.05f);
	};
	panel(29.4f, 36.2f, -18.6f, -24.6f, 3.4f, 0.55f);
	panel(37.0f, 43.8f, -25.2f, -31.0f, 3.4f, 0.45f);
	panel(17.0f, 25.4f, -27.0f, -18.6f, 3.4f, 0.92f);
	b.use(kRed, true);
	for (float y : { 6.6f, 13.6f })
		b.plate({ { 13.0f - y * 0.6f, y }, { 11.0f - y * 0.6f, y - 0.5f }, { 11.6f - y * 0.6f, y + 0.6f } }, 2.0f, 4.1f - y * 0.1f);
	b.use({ 0.42f, 0.47f, 0.52f, 0.5f, 0.0f, Smooth });
	for (float s : { 1.0f, -1.0f })
		b.roundel({ -6.0f, s * 22.5f, 2.05f }, kRight, kFore, 1.7f);
	b.over(shell, 2.5f, 2.53f, 0.17f, 0.33f, 0.03f);
	b.over(shell, 3.1f, 3.12f, 0.17f, 0.33f, 0.03f);
}

// ---- the B-52 ------------------------------------------------------------------------------------

void stratofortress(Builder &b)
{
	const bool wreck = b.wear == Burnt;
	const Tint gold = { 0.49f, 0.425f, 0.255f, 0.45f, 0.1f, Sheet }, flap = { 0.42f, 0.365f, 0.22f, 0.5f, 0.1f, Sheet };
	b.plates = 2.6f;
	b.on("HULL", "CHASSIS");
	b.use(gold);
	auto tube = [](float x, float z, float w, float h) { return Builder::oval(x, -0.4f, z, w, h, h, 2.4f, 24); };
	const Rings shell = { tube(47.0f, 5.6f, 1.6f, 1.7f), tube(45.6f, 5.8f, 3.3f, 3.4f), tube(42.0f, 6.4f, 4.7f, 4.8f), tube(35.0f, 6.8f, 5.3f, 5.4f), tube(20.0f, 6.9f, 5.5f, 5.5f), tube(0.0f, 6.9f, 5.5f, 5.5f), tube(-25.0f, 7.0f, 5.3f, 5.2f), tube(-48.0f, 7.4f, 4.0f, 4.1f),
		tube(-64.0f, 7.9f, 2.4f, 2.7f), tube(-68.4f, 8.0f, 1.6f, 1.9f) };
	b.skin(shell);
	b.use(kCanopy);
	b.over(shell, 1.35f, 1.95f, 0.185f, 0.245f, 0.12f);
	b.over(shell, 1.35f, 1.95f, 0.255f, 0.315f, 0.12f);
	b.over(shell, 1.7f, 2.35f, 0.105f, 0.168f, 0.12f);
	b.over(shell, 1.7f, 2.35f, 0.332f, 0.395f, 0.12f);
	b.use(gold);
	for (float s : { 1.0f, -1.0f })
	{
		const float m = -0.4f;
		const V3 la = { 19.0f, m + s * 3.5f, 9.4f }, ta = { -8.4f, m + s * 3.5f, 9.2f }, lb = { -20.4f, m + s * 65.0f, 7.4f }, tb = { -28.8f, m + s * 65.0f, 7.4f };
		auto at = [&](V3 p, V3 q, float t) { return p + (q - p) * t; };
		b.use(gold);
		b.foil(la, ta, lb, tb, kUp, 3.2f, 0.9f, 0.07f, 0.8f);
		b.use(flap);
		b.foil(at(la, lb, 0.05f), at(ta, tb, 0.05f), at(la, lb, 0.36f), at(ta, tb, 0.36f), kUp, 3.1f, 2.3f, 0.81f, 1.0f);
		b.foil(at(la, lb, 0.37f), at(ta, tb, 0.37f), at(la, lb, 0.62f), at(ta, tb, 0.62f), kUp, 2.3f, 1.7f, 0.81f, 1.0f);
		b.foil(at(la, lb, 0.63f), at(ta, tb, 0.63f), at(la, lb, 0.97f), at(ta, tb, 0.97f), kUp, 1.7f, 0.9f, 0.81f, 1.0f);
		// Tailplane.
		b.use(gold);
		b.foil({ -48.5f, m + s * 1.8f, 7.8f }, { -64.0f, m + s * 1.8f, 7.8f }, { -61.0f, m + s * 20.0f, 7.6f }, { -66.4f, m + s * 20.0f, 7.6f }, kUp, 1.3f, 0.5f, 0.0f, 0.7f);
		b.use(flap);
		b.foil({ -48.5f, m + s * 2.8f, 7.8f }, { -64.0f, m + s * 2.8f, 7.8f }, { -61.0f, m + s * 19.6f, 7.6f }, { -66.4f, m + s * 19.6f, 7.6f }, kUp, 1.25f, 0.5f, 0.71f, 1.0f);
		// Four pairs of engines, hung in front of the wing.
		for (int i = 0; i < 2; ++i)
		{
			const float y = m + s * (i ? 40.3f : 20.7f), x = i ? 9.0f : 21.2f;
			b.use(gold);
			b.slab({ { x - 3.5f, 1.8f }, { x - 11.0f, 1.8f }, { x - 17.0f, 7.8f }, { x - 9.0f, 8.6f } }, y - 0.4f, y + 0.4f, 0.12f);
			for (float side : { -1.75f, 1.75f })
			{
				b.use(gold);
				b.turned({ x, y + side, 1.0f }, { x - 12.5f, y + side, 1.0f }, { { 0.0f, 1.45f }, { 0.04f, 1.7f }, { 0.25f, 1.85f }, { 0.7f, 1.6f } }, 18, false);
				b.use(kHot);
				b.turned({ x, y + side, 1.0f }, { x - 12.5f, y + side, 1.0f }, { { 0.7f, 1.6f }, { 0.72f, 1.35f }, { 1.0f, 1.0f } }, 18, false);
				b.use(kBore);
				b.turned({ x, y + side, 1.0f }, { x - 12.5f, y + side, 1.0f }, { { 0.12f, 0.0f }, { 0.12f, 1.35f }, { 0.0f, 1.45f } }, 18, false);
				b.turned({ x, y + side, 1.0f }, { x - 12.5f, y + side, 1.0f }, { { 1.0f, 1.0f }, { 0.92f, 0.8f }, { 0.92f, 0.0f } }, 18, false);
				b.use(kSteel);
				b.turned({ x - 1.4f, y + side, 1.0f }, { x + 0.2f, y + side, 1.0f }, { { 0.0f, 0.62f }, { 1.0f, 0.0f } }, 12, false);
			}
		}
	}
	b.hidden = wreck;
	{
		b.use(gold);
		b.foil({ -50.5f, -0.4f, 10.6f }, { -65.4f, -0.4f, 10.0f }, { -60.6f, -0.4f, 25.2f }, { -67.4f, -0.4f, 25.0f }, kLeft, 1.4f, 0.6f, 0.0f, 0.68f);
		b.use(flap);
		b.foil({ -50.5f, -0.4f, 11.2f }, { -65.4f, -0.4f, 10.8f }, { -60.6f, -0.4f, 24.8f }, { -67.4f, -0.4f, 24.6f }, kLeft, 1.35f, 0.6f, 0.69f, 1.0f);
		b.use(kMark);
		for (float s : { 1.0f, -1.0f })
			b.stencil({ -60.2f, -0.4f + s * 0.62f, 17.6f }, { -s, 0.0f, 0.0f }, kUp, 2.6f, "80");
	}
	b.hidden = false;
	b.use(kMark);
	b.stencil({ -7.2f, -27.4f, 10.6f }, kRight, kFore, 4.4f, "80");
	b.roundel({ -7.2f, 27.0f, 10.6f }, kRight, kFore, 2.3f);
	b.use(kDark); // the bay, the guns in the tail
	b.box(-31.8f, -4.0f, -3.0f, 2.2f, 1.1f, 2.0f, 0.2f);
	b.use(kGunmetal);
	b.rod({ -68.0f, 0.2f, 8.0f }, { -70.4f, 0.2f, 8.0f }, 0.2f, 7);
	b.rod({ -68.0f, -1.0f, 8.0f }, { -70.4f, -1.0f, 8.0f }, 0.2f, 7);
	b.on("TEAM", "HOUSECOLOR01|CHASSIS");
	b.use(kTeam);
	for (float s : { 1.0f, -1.0f })
	{
		b.foil({ 19.0f, -0.4f + s * 3.5f, 9.4f }, { -8.4f, -0.4f + s * 3.5f, 9.2f }, { -20.4f, -0.4f + s * 65.0f, 7.4f }, { -28.8f, -0.4f + s * 65.0f, 7.4f }, kUp, 3.35f, 1.0f, 0.0f, 0.069f);
	}
	for (float a : { -0.035f, 0.465f })
	{
		b.over(shell, 6.35f, 7.0f, a, a + 0.07f, 0.12f);
		b.over(shell, 7.0f, 8.9f, a + 0.012f, a + 0.058f, 0.12f);
	}
}

// ---- the Hercules --------------------------------------------------------------------------------

void hercules(Builder &b)
{
	const bool wreck = b.wear == Burnt;
	const Tint olive = { 0.385f, 0.38f, 0.32f, 0.5f, 0.05f, Sheet }, brown = { 0.36f, 0.295f, 0.215f, 0.5f, 0.05f, Sheet };
	b.plates = 2.0f;
	b.on("HULL", "CHASSIS");
	b.use(olive);
	auto tube = [](float x, float w, float low, float top, float p = 3.0f) { return Builder::oval(x, 0.2f, (low + top) * 0.5f, w, (top - low) * 0.5f, (top - low) * 0.5f, p, 24); };
	const Rings shell = { tube(32.4f, 2.6f, 2.0f, 6.8f, 2.2f), tube(30.4f, 4.0f, 1.0f, 8.4f, 2.4f), tube(27.0f, 5.4f, 0.35f, 10.4f, 2.7f), tube(22.0f, 6.0f, 0.1f, 11.1f), tube(5.0f, 6.1f, 0.0f, 11.2f), tube(-14.0f, 6.1f, 0.0f, 11.2f), tube(-27.0f, 5.9f, 0.4f, 11.2f), tube(-40.0f, 4.0f, 4.6f, 11.0f, 2.6f),
		tube(-52.0f, 2.0f, 8.2f, 10.8f, 2.4f), tube(-55.2f, 0.8f, 9.4f, 10.7f, 2.0f) };
	b.skin(shell);
	b.use(kBlack);
	b.skin({ tube(35.9f, 0.4f, 3.9f, 4.7f, 2.0f), tube(35.0f, 1.6f, 2.7f, 5.8f, 2.0f), tube(33.6f, 2.4f, 2.1f, 6.6f, 2.1f), tube(32.5f, 2.66f, 1.95f, 6.85f, 2.2f) });
	b.use(kCanopy);
	for (float a : { 0.115f, 0.185f, 0.255f, 0.325f })
		b.over(shell, 1.15f, 1.85f, a, a + 0.058f, 0.1f);
	b.over(shell, 1.7f, 2.3f, 0.06f, 0.105f, 0.1f);
	b.over(shell, 1.7f, 2.3f, 0.395f, 0.44f, 0.1f);
	for (float s : { 1.0f, -1.0f })
	{
		const float m = 0.2f;
		b.use(kCanopy);
		for (int i = 0; i < 4; ++i)
			b.turned({ 17.5f - 11.5f * static_cast<float>(i), m + s * 5.7f, 7.4f }, { 17.5f - 11.5f * static_cast<float>(i), m + s * 6.12f, 7.4f }, { { 0.0f, 0.62f }, { 1.0f, 0.55f } }, 12);
		b.use(olive); // the wheels' blisters
		b.skin({ Builder::oval(4.0f, m + s * 5.6f, 2.0f, 0.6f, 0.7f, 0.9f, 2.4f, 16), Builder::oval(1.0f, m + s * 5.7f, 2.2f, 1.7f, 1.9f, 2.0f, 2.8f, 16), Builder::oval(-14.0f, m + s * 5.7f, 2.2f, 1.7f, 1.9f, 2.0f, 2.8f, 16), Builder::oval(-18.0f, m + s * 5.5f, 2.0f, 0.5f, 0.6f, 0.7f, 2.4f, 16) });
		const V3 la = { 5.2f, m + s * 3.0f, 10.6f }, ta = { -8.6f, m + s * 3.0f, 10.4f }, lb = { 3.6f, m + s * 55.6f, 10.4f }, tb = { -2.6f, m + s * 55.6f, 10.4f };
		auto at = [&](V3 p, V3 q, float t) { return p + (q - p) * t; };
		b.foil(la, ta, lb, tb, kUp, 1.9f, 0.7f, 0.0f, 0.78f);
		b.use(brown);
		b.foil(at(la, lb, 0.07f), at(ta, tb, 0.07f), at(la, lb, 0.52f), at(ta, tb, 0.52f), kUp, 1.85f, 1.25f, 0.79f, 1.0f);
		b.foil(at(la, lb, 0.54f), at(ta, tb, 0.54f), at(la, lb, 0.96f), at(ta, tb, 0.96f), kUp, 1.25f, 0.75f, 0.79f, 1.0f);
		b.use(olive);
		b.foil({ -44.6f, m + s * 0.8f, 10.3f }, { -53.6f, m + s * 0.8f, 10.3f }, { -47.0f, m + s * 21.8f, 10.3f }, { -52.4f, m + s * 21.8f, 10.3f }, kUp, 1.1f, 0.5f, 0.0f, 0.68f);
		b.use(brown);
		b.foil({ -44.6f, m + s * 2.0f, 10.3f }, { -53.6f, m + s * 2.0f, 10.3f }, { -47.0f, m + s * 21.0f, 10.3f }, { -52.4f, m + s * 21.0f, 10.3f }, kUp, 1.1f, 0.5f, 0.69f, 1.0f);
		b.use(kRed);
		b.box(0.2f, 1.2f, m + s * 55.4f - 0.35f, m + s * 55.4f + 0.35f, 10.5f, 10.95f, 0.1f);
		for (float y : { 13.7f, 27.9f })
		{
			b.use(olive);
			b.skin({ Builder::oval(11.4f, m + s * y, 8.6f, 0.95f, 1.0f, 1.3f, 2.4f, 18), Builder::oval(9.6f, m + s * y, 8.6f, 1.35f, 1.35f, 1.75f, 2.4f, 18), Builder::oval(4.0f, m + s * y, 8.9f, 1.4f, 1.5f, 1.8f, 2.4f, 18), Builder::oval(-3.0f, m + s * y, 9.4f, 1.0f, 1.0f, 1.2f, 2.2f, 18), Builder::oval(-5.4f, m + s * y, 9.6f, 0.5f, 0.6f, 0.6f, 2.0f, 18) });
			b.use(kBore);
			b.plaque({ 11.0f, m + s * y, 7.4f }, kOnFront, { 0.0f, 0.0f, 1.0f }, { { -0.7f, 0.2f }, { -0.45f, -0.35f }, { 0.45f, -0.35f }, { 0.7f, 0.2f } }, 0.6f);
			b.turned({ -2.5f, m + s * y, 8.3f }, { -4.2f, m + s * y, 8.4f }, { { 0.0f, 0.42f }, { 1.0f, 0.4f } }, 10);
			b.use(kSteel);
			b.turned({ 11.4f, m + s * y, 8.6f }, { 13.8f, m + s * y, 8.6f }, { { 0.0f, 0.95f }, { 0.4f, 0.85f }, { 0.8f, 0.45f }, { 1.0f, 0.05f } }, 16);
			b.use(kGunmetal);
			b.hidden = wreck;
			for (int i = 0; i < 4; ++i) // blades, inside the blur the game draws
			{
				const float a = 1.5707963f * static_cast<float>(i) + 0.5f, c = std::cos(a), q = std::sin(a);
				for (float f : { 1.0f, -1.0f })
					b.plaque({ 12.0f, m + s * y + c * 3.2f, 8.6f + q * 3.2f }, V3{ 0.45f, -q, c } * f, { 0.0f, c, q }, 0.75f, 5.2f, 0.07f);
			}
			b.hidden = false;
		}
	}
	b.hidden = wreck;
	{
		b.use(olive);
		b.foil({ -36.4f, 0.2f, 10.4f }, { -53.4f, 0.2f, 10.4f }, { -48.4f, 0.2f, 30.0f }, { -54.4f, 0.2f, 30.0f }, kLeft, 1.5f, 0.7f, 0.0f, 0.7f);
		b.use(brown);
		b.foil({ -36.4f, 0.2f, 11.4f }, { -53.4f, 0.2f, 11.4f }, { -48.4f, 0.2f, 29.0f }, { -54.4f, 0.2f, 29.0f }, kLeft, 1.45f, 0.7f, 0.71f, 1.0f);
		b.use(kMark);
		for (float s : { 1.0f, -1.0f })
			b.roundel({ -47.4f, 0.2f + s * 0.68f, 20.0f }, { -s, 0.0f, 0.0f }, kUp, 1.5f);
	}
	b.hidden = false;
	b.use(kMark);
	for (float s : { 1.0f, -1.0f })
		b.stencil({ -29.4f, 0.2f + s * 6.0f, 7.8f }, { -s, -0.12f, 0.0f }, kUp, 2.0f, "80");
	b.stencil({ 0.6f, -20.4f, 11.72f }, kRight, kFore, 2.8f, "80");
	b.roundel({ 0.6f, 20.6f, 11.72f }, kRight, kFore, 1.6f);
	b.on("TEAM", "HOUSECOLOR01|CHASSIS");
	b.use(kTeam);
	for (float s : { 1.0f, -1.0f })
	{
		const float a = s > 0.0f ? 0.165f : 0.305f;
		b.over(shell, 3.15f, 3.97f, a, a + 0.03f, 0.1f);
		b.over(shell, 4.75f, 6.0f, a, a + 0.03f, 0.1f);
		b.box(1.9f, 4.6f, 0.2f + s * 38.2f - 4.0f, 0.2f + s * 38.2f + 4.0f, 10.7f, 11.08f, 0.08f);
	}
}

// ---- the gunship ---------------------------------------------------------------------------------

void spectre(Builder &b)
{
	const bool wreck = b.wear == Burnt;
	const Tint camo = { 0.575f, 0.605f, 0.63f, 0.5f, 0.05f, Sheet, 0.235f, 0.295f, 0.255f, 2.6f };
	b.plates = 1.7f;
	b.on("HULL", "CHASIS02");
	b.use(camo);
	auto tube = [](float x, float w, float low, float top, float p = 2.7f) { return Builder::oval(x, 0.1f, (low + top) * 0.5f, w, (top - low) * 0.5f, (top - low) * 0.5f, p, 24); };
	const Rings shell = { tube(39.6f, 1.0f, -3.6f, -1.6f, 2.0f), tube(38.2f, 2.9f, -5.0f, 0.4f, 2.2f), tube(35.0f, 4.6f, -6.2f, 2.8f, 2.4f), tube(30.0f, 5.7f, -6.8f, 5.0f), tube(22.0f, 6.0f, -7.0f, 5.7f), tube(4.0f, 6.1f, -7.0f, 5.8f), tube(-14.0f, 5.9f, -6.8f, 5.8f), tube(-28.0f, 4.7f, -4.0f, 5.7f),
		tube(-40.0f, 3.0f, 0.2f, 5.2f, 2.4f), tube(-47.4f, 1.1f, 2.6f, 4.4f, 2.0f) };
	b.skin(shell);
	b.use(kCanopy);
	for (float a : { 0.15f, 0.22f, 0.29f })
		b.over(shell, 2.15f, 2.85f, a, a + 0.06f, 0.1f);
	b.over(shell, 2.6f, 3.2f, 0.08f, 0.138f, 0.1f);
	b.over(shell, 2.6f, 3.2f, 0.362f, 0.42f, 0.1f);
	b.use(camo, true);
	b.foil({ -32.0f, 1.0f, 3.6f }, { -42.6f, 1.0f, 3.4f }, { -40.4f, 16.4f, 3.0f }, { -46.6f, 16.4f, 3.0f }, kUp, 1.2f, 0.5f);
	// Two jets on its back, under the fin.
	b.rod({ -31.0f, 1.8f, 5.0f }, { -31.0f, 2.2f, 7.6f }, 1.1f, 10);
	b.turned({ -23.4f, 2.45f, 9.1f }, { -41.0f, 2.45f, 9.1f }, { { 0.0f, 2.0f }, { 0.03f, 2.25f }, { 0.2f, 2.45f }, { 0.8f, 2.3f }, { 1.0f, 1.9f } }, 22, false);
	b.use(kBore, true);
	b.turned({ -23.4f, 2.45f, 9.1f }, { -41.0f, 2.45f, 9.1f }, { { 0.12f, 0.0f }, { 0.12f, 1.8f }, { 0.0f, 2.0f } }, 22, false);
	b.use(kSteel, true);
	b.turned({ -25.4f, 2.45f, 9.1f }, { -23.6f, 2.45f, 9.1f }, { { 0.0f, 0.75f }, { 1.0f, 0.0f } }, 12, false);
	b.use(kHot, true);
	b.turned({ -41.0f, 2.45f, 9.1f }, { -44.8f, 2.45f, 9.1f }, { { 0.0f, 1.9f }, { 0.1f, 1.6f }, { 1.0f, 1.35f } }, 20, false);
	b.use(kBore, true);
	b.turned({ -41.0f, 2.45f, 9.1f }, { -44.8f, 2.45f, 9.1f }, { { 1.0f, 1.35f }, { 0.6f, 1.2f }, { 0.6f, 0.0f } }, 20, false);
	b.hidden = wreck;
	{
		b.use(camo);
		b.foil({ -29.0f, 0.1f, 6.0f }, { -44.4f, 0.1f, 5.4f }, { -43.0f, 0.1f, 24.4f }, { -47.4f, 0.1f, 24.2f }, kLeft, 1.4f, 0.55f);
		b.use(kMark);
		for (float s : { 1.0f, -1.0f })
			b.roundel({ -41.2f, 0.1f + s * 0.72f, 17.4f }, { -s, 0.0f, 0.0f }, kUp, 1.2f);
	}
	b.hidden = false;
	b.use(camo, true);
	b.badge({ -19.6f, 5.3f, 0.3f }, { -1.0f, -0.07f, 0.0f }, kUp, 1.5f);
	b.use(kFrame, true);
	for (float x : { 18.4f, -5.4f })
	{
		b.tint = kFrame;
		b.plaque({ x, 5.75f, -4.6f }, kOnLeft, { 0.0f, 0.22f, 1.0f }, 7.0f, 2.8f, 0.35f, 0.08f);
		b.tint = kBore;
		b.plaque({ x + 1.65f, 5.75f, -4.6f }, kOnLeft, { 0.0f, 0.22f, 1.0f }, 2.8f, 2.0f, 0.42f);
		b.plaque({ x - 1.65f, 5.75f, -4.6f }, kOnLeft, { 0.0f, 0.22f, 1.0f }, 2.8f, 2.0f, 0.42f);
	}
	b.use(kRed);
	b.box(-45.6f, -44.6f, -0.3f, 0.5f, 24.1f, 24.8f, 0.1f);
	// Each wing by itself: they hang on joints of their own.
	b.use(camo);
	struct Side { const char *name, *bone; float s; } sides[2] = { { "WINGL", "WING01", 1.0f }, { "WINGR", "WING02", -1.0f } };
	for (const Side &w : sides)
	{
		b.on(w.name, w.bone);
		b.use(camo);
		const float s = w.s;
		b.foil({ 14.3f, s * 5.4f, 4.7f }, { -6.4f, s * 5.4f, 4.4f }, { -20.4f, s * 27.0f, 4.1f }, { -25.8f, s * 24.6f, 4.1f }, kUp, 2.1f, 0.7f, 0.0f, 0.8f);
		b.foil({ 14.3f, s * 5.4f, 4.7f }, { -6.4f, s * 5.4f, 4.4f }, { -20.4f, s * 27.0f, 4.1f }, { -25.8f, s * 24.6f, 4.1f }, kUp, 2.05f, 0.7f, 0.81f, 1.0f);
		b.use(kMark);
		b.roundel({ -8.8f, s * 15.6f, 5.42f }, kRight, kFore, 1.5f);
		b.use(kRed);
		b.box(-20.3f, -19.2f, s * 25.4f - 0.4f, s * 25.4f + 0.4f, 4.1f, 4.75f, 0.1f);
	}
	// The howitzer and the rapid gun beside it, out of the left side.
	b.on("GUNS", "BARREL01|CHASIS02", "BARREL01");
	b.hidden = wreck;
	b.use(kGunmetal);
	b.turned({ -7.1f, 4.3f, -5.1f }, { -7.1f, 13.0f, -5.1f }, { { 0.0f, 1.0f }, { 0.4f, 1.0f }, { 0.45f, 0.75f }, { 1.0f, 0.7f } }, 16, false);
	b.turned({ -3.7f, 4.3f, -5.0f }, { -3.7f, 15.4f, -5.0f }, { { 0.0f, 0.85f }, { 0.45f, 0.85f }, { 0.48f, 0.5f }, { 0.92f, 0.46f }, { 0.93f, 0.6f }, { 1.0f, 0.6f }, { 1.0f, 0.3f }, { 0.95f, 0.0f } }, 14, false);
	b.on("TEAM2", "HOUSECOLOR01|BARREL01|CHASIS02", "HOUSECOLOR01");
	b.use(kTeam);
	b.turned({ -7.1f, 12.9f, -5.1f }, { -7.1f, 20.3f, -5.1f }, { { 0.0f, 0.72f }, { 0.02f, 0.92f }, { 0.6f, 0.86f }, { 0.62f, 1.15f }, { 0.96f, 1.15f }, { 1.0f, 0.95f } }, 16, false);
	b.use(kBore);
	b.turned({ -7.1f, 12.9f, -5.1f }, { -7.1f, 20.3f, -5.1f }, { { 1.0f, 0.95f }, { 1.0f, 0.55f }, { 0.9f, 0.5f }, { 0.9f, 0.0f } }, 16, false);
	b.hidden = false;
	b.on("TEAM", "HOUSECOLOR02|CHASIS02");
	b.use(kTeam);
	b.over(shell, 4.1f, 5.45f, 0.15f, 0.2f, 0.12f);
	b.over(shell, 4.1f, 5.45f, 0.30f, 0.35f, 0.12f);
}

// The bomber's bay: two bent doors, each on its hinge; the transport's ramp.
void bombBay(Builder &b)
{
	const Tint gold = { 0.49f, 0.425f, 0.255f, 0.45f, 0.1f, Sheet }, inside = { 0.30f, 0.27f, 0.18f, 0.6f, 0.1f, Smooth };
	b.plates = 2.6f;
	for (int i = 0; i < 2; ++i)
	{
		const float s = i ? -1.0f : 1.0f;
		b.on(i ? "DOOR2" : "DOOR1", i ? "DOOR02" : "DOOR01");
		const auto across = [&](float x, float in) {
			Ring r;
			for (int k = 0; k <= 8; ++k) // from the hinge down to the middle
			{
				const float a = 0.19634954f * static_cast<float>(k);
				r.push_back({ x, s * (0.2f + (9.0f - in) * std::cos(a)), 6.9f - (6.9f - in) * std::sin(a) });
			}
			return r;
		};
		const auto cut = [&](float x) {
			Ring r = across(x, 0.0f), back = across(x, 0.35f);
			r.insert(r.end(), back.rbegin(), back.rend());
			if (s < 0.0f)
				std::reverse(r.begin(), r.end());
			return r;
		};
		b.use(gold);
		b.block({ cut(-57.8f), cut(-30.8f) });
		b.use(inside);
		for (float x : { -52.0f, -44.3f, -36.6f }) // its ribs
			for (int k = 1; k < 8; ++k)
			{
				const Ring r = across(x, 0.5f);
				b.rod(r[static_cast<size_t>(k)], r[static_cast<size_t>(k) + 1 > 8 ? 8 : static_cast<size_t>(k) + 1], 0.22f, 5);
			}
		b.use(kSteel);
		b.rod({ -57.0f, s * 9.1f, 6.8f }, { -31.6f, s * 9.1f, 6.8f }, 0.2f, 6);
	}
}
void herculesRamp(Builder &b)
{
	b.on("RAMP", "DOOR01");
	b.use({ 0.385f, 0.38f, 0.32f, 0.5f, 0.05f, Sheet });
	b.slab({ { -37.6f, 2.5f }, { -28.0f, 0.0f }, { -28.0f, 0.4f }, { -37.6f, 2.9f } }, -2.9f, 3.5f, 0.08f);
	b.use(kGunmetal);
	for (int i = 0; i < 7; ++i)
	{
		const float x = -29.2f - 1.2f * static_cast<float>(i), z = 0.42f - (x + 28.0f) * 0.26f;
		b.rod({ x, -2.5f, z }, { x, 3.1f, z }, 0.12f, 5);
	}
	b.use(kSteel);
	for (float y : { -2.75f, 3.35f })
		b.rod({ -28.2f, y, 0.5f }, { -37.4f, y, 2.9f }, 0.14f, 6);
}

// What the Spectre fires through its side: the howitzer and the two rotary guns.
void spectreHowitzer(Builder &b)
{
	b.on("GUN", "BARREL01");
	for (float s : { -1.0f, 1.0f }) // one longer than the other, both pointing down
	{
		const float l = s > 0.0f ? 12.2f : 8.8f, k = 0.555f, y = s * 2.0f + 0.1f;
		const V3 from = { 0.0f, y, -0.2f }, to = { l, y, -0.2f - l * k };
		b.use(kGunmetal);
		b.turned(from, to, { { 0.0f, 0.62f }, { 0.3f, 0.62f }, { 0.32f, 0.44f }, { 0.86f, 0.4f }, { 0.87f, 0.6f }, { 0.97f, 0.58f }, { 1.0f, 0.5f }, { 1.0f, 0.3f }, { 0.92f, 0.28f }, { 0.92f, 0.0f } }, 14, false);
		b.use(kSteel);
		b.turned(from + (to - from) * 0.33f, from + (to - from) * 0.6f, { { 0.0f, 0.5f }, { 1.0f, 0.5f } }, 12);
	}
}
void spectreGatling(Builder &b)
{
	for (int i = 0; i < 2; ++i)
	{
		const float x = i ? 17.25f : 19.95f, z = -4.05f;
		b.on(i ? "GUN2" : "GUN1", i ? "BARREL02" : "BARREL01");
		b.use(kGunmetal);
		b.turned({ x, 5.2f, z }, { x, 8.4f, z }, { { 0.0f, 0.62f }, { 0.9f, 0.62f }, { 1.0f, 0.52f } }, 12);
		b.use(kSteel);
		for (int k = 0; k < 6; ++k)
		{
			const float a = 1.0471976f * static_cast<float>(k);
			b.turned({ x + 0.36f * std::cos(a), 8.2f, z + 0.36f * std::sin(a) }, { x + 0.36f * std::cos(a), 14.6f, z + 0.36f * std::sin(a) }, { { 0.0f, 0.13f }, { 1.0f, 0.13f } }, 5);
		}
		b.use(kGunmetal);
		for (float y : { 11.0f, 13.6f })
			b.turned({ x, y, z }, { x, y + 0.4f, z }, { { 0.0f, 0.56f }, { 1.0f, 0.56f } }, 12);
	}
}

void cruiseMissile(Builder &b)
{
	const Tint pale = { 0.72f, 0.74f, 0.74f, 0.4f, 0.1f, Sheet };
	const float z = 130.6f, y = 0.1f;
	b.plates = 1.6f;
	b.on("HULL", "OBJECT04");
	b.use(pale);
	b.turned({ 4.0f, y, z }, { 70.2f, y, z }, { { 0.0f, 2.2f }, { 0.06f, 3.3f }, { 0.94f, 3.3f }, { 0.975f, 2.7f }, { 0.995f, 1.2f }, { 1.0f, 0.0f } }, 24, false);
	b.use(kPanel);
	for (float t : { 0.12f, 0.42f, 0.52f, 0.9f })
		b.turned({ 4.0f, y, z }, { 70.2f, y, z }, { { t, 3.3f }, { t + 0.001f, 3.4f }, { t + 0.012f, 3.4f }, { t + 0.013f, 3.3f } }, 24, false);
	b.use(kHot);
	b.turned({ 5.0f, y, z }, { -1.0f, y, z }, { { 0.0f, 2.2f }, { 1.0f, 1.5f } }, 18, false);
	b.use(kBore);
	b.turned({ 5.0f, y, z }, { -1.0f, y, z }, { { 1.0f, 1.5f }, { 0.8f, 1.2f }, { 0.8f, 0.0f } }, 18, false);
	b.use(pale);
	for (float s : { 1.0f, -1.0f })
		b.foil({ 40.0f, y + s * 3.0f, z }, { 34.0f, y + s * 3.0f, z }, { 36.0f, y + s * 19.5f, z }, { 32.6f, y + s * 19.5f, z }, kUp, 0.9f, 0.4f);
	for (int i = 0; i < 4; ++i)
	{
		const float a = 1.5707963f * static_cast<float>(i), c = std::cos(a), s = std::sin(a);
		b.foil({ 6.6f, y + 2.0f * c, z + 2.0f * s }, { 0.4f, y + 2.0f * c, z + 2.0f * s }, { 1.8f, y + 7.7f * c, z + 7.7f * s }, { -3.2f, y + 7.7f * c, z + 7.7f * s }, { 0.0f, -s, c }, 0.7f, 0.3f);
	}
	b.slab({ { 24.0f, z - 5.4f }, { 24.2f, z - 3.0f }, { 8.0f, z - 2.6f }, { 9.0f, z - 3.8f } }, y - 1.5f, y + 1.5f, 0.3f);
}
}

const std::vector<Design> &designsUSAAir()
{
	static const std::vector<Design> s_all = {
		bright(1.28f, { "avraptor", { "pscarrapt" }, { "avraptor_d", "pscarrapt_d" }, { "avraptor_d1b", "avraptor_d1", "pscarrapt_d1b" }, raptor, true }),
		bright(1.10f, { "avraptorag", {}, { "avraptorag_d" }, {}, raptorAirForce, true }),
		bright(1.37f, { "avaurora", {}, { "avaurora_d" }, { "avaurora_d1" }, aurora, true }),
		bright(1.11f, { "avaurorasw", {}, { "avaurorasw_d" }, {}, auroraSuperweapon, true }),
		bright(1.60f, { "avcomanche", { "avcomancheag" }, { "avcomanche_d", "avcomancheag_d" }, { "avcomanche_d1" }, comanche, true }),
		bright(1.45f, { "avchinook", {}, { "avchinook_d" }, { "avchinook_d1" }, chinook, true }),
		bright(1.45f, { "avchinookag", {}, { "avchinookag_d" }, {}, chinookAirForce, true }),
		bright(1.92f, { "avwarthog", {}, { "avwarthog_d" }, { "avwarthog_d1" }, warthog, true }),
		bright(1.42f, { "avstealth", {}, { "avstealth_d" }, { "avstealth_d1" }, nighthawk, true }),
		bright(1.28f, { "avb3bmbr", {}, { "avb3bmbr_d" }, { "avb3bmbr_d1" }, spirit, true }),
		bright(1.54f, { "avbomber", {}, { "avbomber_d" }, { "avbomber_d1" }, stratofortress, true }),
		bright(1.66f, { "avcargopln", {}, { "avcargopln_d" }, { "avcargopln_d1" }, hercules, true }),
		bright(1.59f, { "avsgunship", {}, { "avsgunship_d" }, { "avsgunship_d1" }, spectre, true }),
		bright(1.54f, { "avbomber_a2u", { "avbomber_a2du" }, {}, {}, bombBay, true, false, 512u }),
		bright(1.66f, { "avcargopln_a2", {}, {}, {}, herculesRamp, true, false, 512u }),
		bright(1.60f, { "avsgunship_ghow", {}, {}, {}, spectreHowitzer, true, false, 512u }),
		bright(1.60f, { "avsgunship_gun", {}, {}, {}, spectreGatling, true, false, 512u }),
		bright(1.50f, { "avcinecmf", { "avcinecma" }, {}, {}, cruiseMissile, true }),
	};
	return s_all;
}

}
}
}
