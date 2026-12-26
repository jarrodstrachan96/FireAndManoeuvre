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

// FILE: FamModelsNeutralDepots.cpp ///////////////////////////////////////////////
// Fire & Manoeuvre: where supplies are fetched, and works that supply others; see FamModel.h.
/////////////////////////////////////////////////////////////////////////////////

// GeneralsX @feature Jarrod Strachan 24/12/2026 New models: the places supplies are fetched from.
#include "FamModelBuilder.h"
#include "FamModelKitBuildings.h"

#include <cmath>

namespace GeneralsX
{
namespace Graphics
{
namespace FamModel
{
namespace
{
// ---- the supplies: crates, cases, drums and shipping containers -----------------------------------

// The game takes them away one after another, so each is a part of its own; those of one kind share
// their place on the skin.
enum Sort : uint8_t { Braced, Slatted, Nailed, Ribbed, Case, Tin, Latticed, Drum, Red, Blue, Yellow, Violet };
struct Kind { Sort sort; float l, w, h; };
struct Load { int kind; const char *part; float x, y, z, turn; }; // the middle of its underside; turned to the left, degrees

const Tint kPine = { 0.70f, 0.59f, 0.37f, 0.85f, 0.0f, Wood }, kPineDark = { 0.56f, 0.46f, 0.275f, 0.88f, 0.0f, Wood }, kOak = { 0.56f, 0.45f, 0.26f, 0.85f, 0.0f, Wood }, kOakDark = { 0.385f, 0.305f, 0.175f, 0.88f, 0.0f, Wood },
	kTeak = { 0.455f, 0.31f, 0.155f, 0.85f, 0.0f, Wood }, kTeakDark = { 0.33f, 0.215f, 0.105f, 0.88f, 0.0f, Wood }, kLeaf = { 0.37f, 0.495f, 0.32f, 0.6f, 0.0f, Bare, 0.0f, 0.0f, 0.0f, 0.0f, 0.2f }, kLeafDark = { 0.235f, 0.36f, 0.205f, 0.65f, 0.0f, Bare, 0.0f, 0.0f, 0.0f, 0.0f, 0.2f },
	kCase = { 0.43f, 0.505f, 0.455f, 0.45f, 0.15f }, kCaseDark = { 0.355f, 0.42f, 0.38f, 0.5f, 0.15f }, kSage = { 0.60f, 0.60f, 0.40f, 0.85f, 0.0f, Wood }, kSageDark = { 0.40f, 0.41f, 0.235f, 0.88f, 0.0f, Wood },
	kDrumTeal = { 0.35f, 0.51f, 0.445f, 0.5f, 0.1f, Bare, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f }, kGap = { 0.085f, 0.07f, 0.045f, 0.9f }, kStencil = { 0.80f, 0.79f, 0.74f, 0.7f, 0.0f, Bare }, kStripe = { 0.80f, 0.56f, 0.10f, 0.6f, 0.0f, Smooth };

struct Face { V3 at, right, up; float w, h; };
// The five sides of a box standing on the ground that are seen: front, back, left, right, top.
std::vector<Face> sidesOf(float l, float w, float h)
{
	return { { { l * 0.5f, 0.0f, h * 0.5f }, kOnFront, kUp, w, h }, { { -l * 0.5f, 0.0f, h * 0.5f }, kOnBack, kUp, w, h }, { { 0.0f, w * 0.5f, h * 0.5f }, kOnLeft, kUp, l, h }, { { 0.0f, -w * 0.5f, h * 0.5f }, kFore, kUp, l, h }, { { 0.0f, 0.0f, h }, kOnTop, kLeft, l, w } };
}
// One side as a frame of rails round a panel that lies deeper, of so many boards side by side (0: open).
void framed(Builder &b, const Face &f, float rail, float deep, Tint frame, Tint panel, int pieces = 1)
{
	const V3 out = unit(cross(f.right, f.up));
	auto ring = [&](float in, float d) { const V3 r = f.right * (f.w * 0.5f - in), u = f.up * (f.h * 0.5f - in), o = f.at - out * d; return Ring{ o - r - u, o + r - u, o + r + u, o - r + u }; };
	const Ring edge = ring(0.0f, 0.0f), rim = ring(rail, 0.0f), low = ring(rail, deep);
	b.tint = frame;
	for (size_t i = 0; i < 4; ++i)
	{
		const size_t j = (i + 1) % 4;
		b.face({ edge[i], edge[j], rim[j], rim[i] });
		if (i != 2 || out.z > 0.5f) // (from above nobody sees the underside of the upper rail)
			b.face({ rim[i], rim[j], low[j], low[i] });
	}
	auto strip = [&](float s, float t, V3 in) { b.face({ low[0] + (low[1] - low[0]) * s + in, low[0] + (low[1] - low[0]) * t + in, low[3] + (low[2] - low[3]) * t + in, low[3] + (low[2] - low[3]) * s + in }); };
	b.tint = pieces > 1 ? kGap : panel;
	if (pieces > 0)
		strip(0.0f, 1.0f, { 0.0f, 0.0f, 0.0f });
	b.tint = panel;
	const float step = 1.0f / static_cast<float>(pieces);
	for (int i = 0; i < pieces && pieces > 1; ++i)
		strip(step * (static_cast<float>(i) + 0.08f), step * (static_cast<float>(i) + 0.92f), out * 0.1f);
}
// A batten without ends, lying on a side: its middle, which way it runs, how long, wide and thick.
void batten(Builder &b, V3 at, V3 along, V3 across, float l, float w, float thick)
{
	const V3 out = unit(cross(along, across)) * thick, a = along * (l * 0.5f), c = across * (w * 0.5f);
	++b.shape;
	b.face({ at - a - c + out, at + a - c + out, at + a + c + out, at - a + c + out });
	b.face({ at - a - c, at + a - c, at + a - c + out, at - a - c + out });
	b.face({ at - a + c + out, at + a + c + out, at + a + c, at - a + c });
}
// Something painted on: only its face.
void patch(Builder &b, V3 at, V3 right, V3 up, float w, float h)
{
	const V3 r = right * (w * 0.5f), u = up * (h * 0.5f), o = at + unit(cross(right, up)) * 0.05f;
	++b.shape;
	b.face({ o - r - u, o + r - u, o + r + u, o - r + u });
}
// Two boards crossed on such a panel.
void crossed(Builder &b, const Face &f, float rail, float deep, float wide, bool thin)
{
	const V3 out = unit(cross(f.right, f.up));
	const float x = f.w * 0.5f - rail, y = f.h * 0.5f - rail, l = 2.0f * std::sqrt(x * x + y * y);
	for (float s : { -1.0f, 1.0f })
	{
		const V3 along = (f.right * x + f.up * (y * s)) * (2.0f / l);
		const float thick = deep * (s > 0.0f ? 0.92f : 0.7f);
		if (thin)
			patch(b, f.at - out * (deep - thick), along, cross(out, along), l - wide * 1.1f, wide);
		else
			batten(b, f.at - out * deep, along, cross(out, along), l - wide * 1.1f, wide, thick);
	}
}
void bracedCrate(Builder &b, float l, float w, float h, Tint board, Tint panel, bool everywhere)
{
	const float rail = everywhere ? 0.55f : 0.85f, deep = 0.3f;
	const std::vector<Face> sides = sidesOf(l, w, h);
	++b.shape;
	for (size_t i = 0; i < sides.size(); ++i)
		framed(b, sides[i], rail, deep, board, panel, everywhere ? 3 : i == 4 ? 5 : 4);
	b.tint = board;
	for (size_t i = everywhere ? 0 : 4; i < sides.size(); ++i)
		crossed(b, sides[i], rail, deep, everywhere ? 0.45f : 0.85f, i < 4);
}
void slattedCrate(Builder &b, float l, float w, float h)
{
	++b.shape;
	for (const Face &f : sidesOf(l, w, h))
		framed(b, f, f.up.z > 0.5f ? 0.7f : 0.9f, 0.32f, kOak, kOakDark, f.up.z < 0.5f || std::fabs(f.right.x) > 0.5f ? 5 : 4);
}
// Boards this way and that, held by two iron straps; a label on it.
void nailedCrate(Builder &b, float l, float w, float h)
{
	++b.shape;
	for (const Face &f : sidesOf(l, w, h))
	{
		const V3 r = f.right * (f.w * 0.5f), u = f.up * (f.h * 0.5f);
		for (int i = 0; i < 4; ++i)
		{
			const V3 c = f.at + r * ((i & 1) ? 0.0f : -1.0f) + u * ((i & 2) ? 0.0f : -1.0f);
			b.tint = i == 1 || i == 2 ? kTeak : kTeakDark;
			b.face({ c, c + r, c + r + u, c + u });
		}
	}
	for (const Face &f : sidesOf(l, w, h))
	{
		b.tint = kTeakDark;
		batten(b, f.at, f.up, f.right * -1.0f, f.h + 0.3f, 0.55f, 0.18f);
		batten(b, f.at, f.right, f.up, f.w + 0.3f, 0.5f, 0.13f);
	}
	const Face top = { { 0.0f, 0.0f, h }, kOnTop, kLeft, l, w }, side = { { 0.0f, -w * 0.5f, h * 0.5f }, kFore, kUp, l, h };
	for (const Face &f : { top, side })
	{
		const V3 o = f.at - f.right * (f.w * 0.27f) + f.up * (f.h * 0.2f);
		b.tint = { 0.80f, 0.77f, 0.70f, 0.8f };
		patch(b, o, f.right, f.up, l * 0.2f, l * 0.13f);
		b.tint = { 0.56f, 0.16f, 0.09f, 0.7f };
		patch(b, o + unit(cross(f.right, f.up)) * 0.04f + f.up * (l * 0.02f), f.right, f.up, l * 0.16f, l * 0.05f);
	}
}
void ribbedCrate(Builder &b, float l, float w, float h)
{
	++b.shape;
	const std::vector<Face> sides = sidesOf(l, w, h);
	for (const Face &f : sides)
		framed(b, f, 0.5f, 0.3f, kLeaf, kLeafDark);
	for (size_t i = 0; i < sides.size(); ++i) // battens: along it on top, level on its sides
	{
		const Face &f = sides[i];
		const V3 out = unit(cross(f.right, f.up));
		b.tint = kLeaf;
		const int n = i == 4 ? 4 : 3;
		for (int k = 0; k < n; ++k)
			batten(b, f.at - out * 0.3f + f.up * ((f.h - 1.0f) * ((static_cast<float>(k) + 0.5f) / static_cast<float>(n) - 0.5f)), f.right, f.up, f.w - 1.0f, 0.62f, 0.24f);
	}
}
// A steel case: a grip and two yellow stripes on every side.
void steelCase(Builder &b, float l, float w, float h, bool lid)
{
	const float s = h / 7.4f, rail = 0.75f * s;
	const std::vector<Face> sides = sidesOf(l, w, h);
	const Tint rusty = { 0.47f, 0.40f, 0.40f, 0.6f, 0.2f, Bare, 0.42f, 0.22f, 0.14f, 0.09f, 0.4f };
	++b.shape;
	for (size_t i = 0; i < sides.size(); ++i)
		framed(b, sides[i], rail, 0.35f * s, lid && i == 4 ? rusty : kCase, lid && i == 4 ? rusty : kCaseDark);
	for (size_t i = 0; i < (lid ? 4u : 5u); ++i)
	{
		const Face &f = sides[i];
		const V3 out = unit(cross(f.right, f.up)), o = f.at - out * (0.35f * s);
		b.tint = { 0.05f, 0.055f, 0.055f, 0.6f };
		patch(b, o + f.up * (h * 0.09f), f.right, f.up, h * 0.30f, h * 0.25f);
		b.tint = kCase;
		batten(b, o + f.up * (h * 0.045f), f.right, f.up, h * 0.22f, h * 0.075f, 0.32f * s);
		b.tint = kStripe;
		for (float k : { 0.0f, 1.0f })
			patch(b, o + f.right * (h * 0.04f * (1.0f + k)) - f.up * (h * (0.17f + 0.085f * k)), f.right, f.up, h * 0.44f, h * 0.05f);
	}
}
void steelDrum(Builder &b, float d, float h)
{
	const float r = d * 0.5f;
	const int around = 8;
	b.tint = kDrumTeal;
	b.turned({ 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, h }, { { 0.0f, r * 0.95f }, { 0.31f, r * 0.93f }, { 0.335f, r }, { 0.36f, r * 0.93f }, { 0.63f, r * 0.93f }, { 0.655f, r }, { 0.68f, r * 0.93f }, { 0.955f, r * 0.93f }, { 1.0f, r }, { 0.965f, r * 0.86f } }, around, false);
	Ring lid;
	for (int i = 0; i < around; ++i)
	{
		const float a = 6.2831853f * static_cast<float>(i) / static_cast<float>(around);
		lid.push_back({ r * 0.88f * std::cos(a), r * 0.88f * std::sin(a), h * 0.965f });
	}
	++b.shape;
	b.face(lid);
	b.tint = kBlack;
	patch(b, { r * 0.5f, 0.0f, h * 0.966f }, kOnTop, kLeft, r * 0.26f, r * 0.26f);
	patch(b, { -r * 0.15f, 0.0f, h * 0.966f }, kOnTop, kLeft, r * 0.13f, r * 0.8f);
}
// A shipping container: ribbed walls and roof inside a frame of girders, two doors in front. number: painted on its sides.
void container(Builder &b, float l, float w, float h, Tint paint, const char *number)
{
	const float rail = 0.6f, deep = 0.36f;
	const std::vector<Stamp> places = b.stamps;
	Tint dark = paint;
	dark.r *= 0.86f; dark.g *= 0.86f; dark.b *= 0.86f;
	dark.r2 *= 0.86f; dark.g2 *= 0.86f; dark.b2 *= 0.86f;
	const std::vector<Face> sides = sidesOf(l, w, h);
	++b.shape;
	for (size_t i = 0; i < sides.size(); ++i)
		framed(b, sides[i], rail, deep, paint, dark, i == 0 ? 1 : 0);
	for (size_t i = 1; i < sides.size(); ++i)
	{
		const Face &f = sides[i];
		const V3 out = unit(cross(f.right, f.up));
		const float wide = f.w - rail * 2.0f, tall = f.h - rail * 2.0f;
		const int n = std::max(static_cast<int>(wide / 3.6f), 2);
		const float step = wide / static_cast<float>(n);
		int from = 0, count = n;
		b.stamps = places;
		if (number != nullptr && (i == 2 || i == 3)) // its front end stays flat, for the number
		{
			const int flat = static_cast<int>(std::ceil(h * 1.15f / step));
			count = n - flat;
			from = i == 2 ? flat : 0;
			const V3 at = f.at + f.right * ((i == 2 ? -0.5f : 0.5f) * (wide - step * static_cast<float>(flat)));
			b.tint = paint;
			batten(b, at - out * deep, kUp, f.right * -1.0f, tall, step * static_cast<float>(flat), deep - 0.03f);
			b.tint = kStencil;
			b.stencil(at + out * 0.05f, f.right, kUp, h * 0.36f, number);
		}
		b.stamps.clear();
		for (const Stamp &s : places)
			for (int k = 0; k < count; ++k)
				b.stamps.push_back({ s.part, s.move + b.turnedTo(f.right * (step * static_cast<float>(from + (k + count / 2) % count))), s.flip, s.across }); // (the first in the middle, where the light is even)
		const V3 o = f.at - out * deep + f.right * (step * 0.68f - wide * 0.5f), u = f.up * (tall * 0.5f), r = f.right * (step * 0.32f), t = f.right * (step * 0.18f), d = out * (deep - 0.03f);
		++b.shape; // a valley and a rib
		b.tint = dark;
		b.face({ o - r - f.right * (step * 0.36f) - u, o - r - u, o - r + u, o - r - f.right * (step * 0.36f) + u });
		b.tint = paint;
		b.face({ o - r - u, o - t - u + d, o - t + u + d, o - r + u });
		b.face({ o - t - u + d, o + t - u + d, o + t + u + d, o - t + u + d });
		b.face({ o + t - u + d, o + r - u, o + r + u, o + t + u + d });
	}
	b.stamps = places;
	const Face &front = sides[0];
	const V3 o = front.at - kFore * deep;
	b.tint = kGap;
	patch(b, o, front.right, kUp, 0.3f, h - rail * 2.0f);
	b.tint = { 0.60f, 0.60f, 0.58f, 0.45f, 0.5f };
	for (float s : { -1.0f, 1.0f })
	{
		for (float k : { 0.12f, 0.35f })
			batten(b, o + front.right * (s * w * k), kUp, front.right * -1.0f, h - rail * 2.0f, 0.3f, 0.36f);
		batten(b, o + front.right * (s * w * 0.235f) - kUp * (h * 0.06f), front.right, kUp, w * 0.22f, 0.36f, 0.42f);
	}
}
// s: how large all of it is, against that on the dock.
void lay(Builder &b, const std::vector<Kind> &kinds, const std::vector<Load> &loads, float s = 1.0f)
{
	for (size_t k = 0; k < kinds.size(); ++k)
	{
		std::vector<Stamp> places;
		float turn = 0.0f;
		for (const Load &load : loads)
		{
			if (load.kind != static_cast<int>(k))
				continue;
			b.on(load.part, load.part, load.part);
			if (places.empty()) // the first is drawn as it lies: its shade is that of all, and numbers read the right way
				turn = load.turn;
			Stamp at = { b.part, { load.x, load.y, load.z } };
			if (load.turn != turn) // mirrored across this line it lies the other way: they are alike on both sides
			{
				const float a = (load.turn + turn - 180.0f) * 0.5f * 0.0174533f;
				at.flip = true;
				at.across = { std::cos(a), std::sin(a), 0.0f };
			}
			places.push_back(at);
		}
		if (places.empty())
			continue;
		b.stamps = places;
		b.variant = static_cast<int>(k) + 1; // what is taken away must leave no shade on the others
		b.aim({ 0.0f, 0.0f, 0.0f }, 0.0f, turn);
		const Kind &kind = kinds[k];
		const float l = kind.l * s, w = kind.w * s, h = kind.h * s;
		switch (kind.sort)
		{
		case Braced: bracedCrate(b, l, w, h, kPine, kPineDark, false); break;
		case Latticed: bracedCrate(b, l, w, h, kSage, kSageDark, true); break;
		case Slatted: slattedCrate(b, l, w, h); break;
		case Nailed: nailedCrate(b, l, w, h); break;
		case Ribbed: ribbedCrate(b, l, w, h); break;
		case Case: steelCase(b, l, w, h, false); break;
		case Tin: steelCase(b, l, w, h, true); break;
		case Drum: steelDrum(b, l, h); break;
		case Red: container(b, l, w, h, { 0.58f, 0.28f, 0.215f, 0.55f, 0.0f, Bare, 0.0f, 0.0f, 0.0f, 0.0f, 0.34f }, "417"); break;
		case Blue: container(b, l, w, h, { 0.25f, 0.40f, 0.47f, 0.55f, 0.0f, Bare, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f }, "714"); break;
		case Yellow: container(b, l, w, h, { 0.70f, 0.64f, 0.31f, 0.6f, 0.0f, Bare, 0.55f, 0.51f, 0.25f, 0.3f, 0.3f }, nullptr); break;
		case Violet: container(b, l, w, h, { 0.385f, 0.38f, 0.53f, 0.55f, 0.0f, Bare, 0.0f, 0.0f, 0.0f, 0.0f, 0.46f }, "121"); break;
		}
		b.level();
	}
	b.variant = 0;
}

const float kDockTop = 5.2f, kLow = 6.0f, kRedTop = 10.2f, kYellowTop = 9.4f;

void dockSupplies(Builder &b)
{
	begin(b);
	const std::vector<Kind> kinds = { { Braced, 10.3f, 7.5f, 6.3f }, { Braced, 7.5f, 7.5f, 7.9f }, { Slatted, 10.2f, 7.5f, 6.3f }, { Slatted, 7.9f, 6.0f, 4.7f }, { Nailed, 10.0f, 7.5f, 5.5f }, { Ribbed, 10.2f, 7.6f, 6.3f },
		{ Case, 7.5f, 7.6f, 7.4f }, { Tin, 5.3f, 4.3f, 3.7f }, { Latticed, 7.9f, 6.4f, 4.4f }, { Drum, 4.4f, 4.4f, 7.0f },
		{ Red, 37.7f, 11.8f, kLow }, { Red, 32.1f, 11.8f, kRedTop }, { Blue, 35.8f, 12.0f, kLow }, { Blue, 39.0f, 11.4f, kLow }, { Yellow, 21.6f, 9.1f, kYellowTop }, { Violet, 17.5f, 10.3f, 7.3f } };
	const float g = kDockTop, low = g + kLow, box = g + 6.3f;
	const std::vector<Load> loads = {
		{ 0, "SUP49", 33.6f, -44.4f, g, 0.0f }, { 0, "SUP25", 4.3f, 35.7f, g, 0.0f }, { 0, "SUP26", -22.4f, -33.8f, g, 0.0f }, { 0, "SUP28", 19.3f, -7.2f, low, 0.0f }, { 0, "SUP33", 5.3f, -36.3f, g, 0.0f },
		{ 0, "SUP50", -23.1f, 46.5f, g, 0.0f }, { 0, "SUP53", 33.1f, -6.5f, g, 0.0f }, { 0, "SUP60", -33.6f, 24.0f, g, 90.0f }, { 0, "SUP04", 4.0f, -16.7f, g, 85.0f }, { 0, "SUP14", -24.8f, -3.5f, g, 85.0f }, { 0, "SUP63", 32.4f, -18.6f, g, 83.0f },
		{ 1, "SUP47", -34.5f, 45.0f, g, 0.0f }, { 1, "SUP62", -34.5f, -14.8f, g, 0.0f },
		{ 2, "SUP59", -33.8f, -45.7f, g, 0.0f }, { 2, "SUP12", -9.1f, -27.7f, g, 0.0f }, { 2, "SUP21", -9.1f, 15.1f, low, 0.0f }, { 2, "SUP36", 19.2f, 30.2f, low, 0.0f }, { 2, "SUP54", -35.0f, 34.0f, g, 0.0f }, { 2, "SUP24", 18.9f, -17.6f, low, 90.0f }, { 2, "SUP34", -22.9f, 9.8f, g, 90.0f }, { 2, "SUP61", -14.7f, -43.9f, g, 90.0f },
		{ 3, "SUP30", -23.2f, -16.0f, g + 7.3f, 0.0f },
		{ 4, "SUP32", -9.6f, 24.5f, low, 0.0f }, { 4, "SUP64", 4.5f, 46.0f, g, 0.0f }, { 4, "SUP35", 18.1f, -28.3f, low, -2.0f }, { 4, "SUP48", -22.6f, -44.3f, g, 92.0f },
		{ 5, "SUP62", -10.3f, 43.0f, low, 0.0f }, { 5, "SUP51", 18.4f, -43.4f, g, 94.0f }, { 5, "SUP19", -22.8f, 21.9f, g, 94.0f }, { 5, "SUP63", -34.4f, -2.4f, g, 90.0f },
		{ 6, "SUP43", 33.8f, 17.2f, g, 0.0f }, { 6, "SUP05", 3.7f, 19.6f, g, 0.0f }, { 6, "SUP41", -4.0f, -45.8f, g, 0.0f }, { 6, "SUP45", -34.2f, 10.9f, g, 0.0f }, { 6, "SUP63", 22.7f, 45.6f, g, 0.0f }, { 6, "SUP61", -34.2f, 34.6f, box, 0.0f }, { 6, "SUP11", 17.9f, 1.1f, low, -4.0f }, { 6, "SUP18", 5.1f, -27.2f, g, 4.0f },
		{ 7, "SUP58", 33.5f, -5.8f, box, 0.0f }, { 7, "SUP55", -22.6f, 47.1f, box, 0.0f }, { 7, "SUP38", 4.8f, -37.0f, box, 0.0f }, { 7, "SUP10", -10.9f, 3.7f, g + kRedTop, 0.0f },
		{ 8, "SUP61", 32.9f, 31.7f, g + kYellowTop, 0.0f }, { 8, "SUP03", 6.5f, 8.0f, g + kYellowTop, 0.0f }, { 8, "SUP07", -7.8f, -4.5f, g + kRedTop, 90.0f }, { 8, "SUP62", 34.4f, 7.2f, g, 90.0f }, { 8, "SUP08", 4.8f, 28.0f, g, 5.0f },
		{ 9, "SUP20", -13.6f, -35.4f, g, 20.0f }, { 9, "SUP13", -19.5f, 31.5f, g, 110.0f }, { 9, "SUP16", -20.3f, 36.6f, g, 60.0f }, { 9, "SUP23", -25.8f, 30.5f, g, 5.0f }, { 9, "SUP27", -30.9f, -28.5f, g, 140.0f }, { 9, "SUP29", 29.1f, 1.7f, g, 200.0f }, { 9, "SUP31", 28.1f, -37.7f, g, 80.0f }, { 9, "SUP37", -26.1f, 38.4f, g, 95.0f }, { 9, "SUP39", 3.8f, -45.2f, g, 40.0f },
		{ 9, "SUP40", 30.4f, 47.6f, g, 210.0f }, { 9, "SUP42", -32.8f, -36.4f, g, 150.0f }, { 9, "SUP44", 31.3f, -30.6f, g, 350.0f }, { 9, "SUP52", -34.4f, -24.1f, g, 130.0f }, { 9, "SUP56", 35.9f, -35.7f, g, 170.0f }, { 9, "SUP57", 15.3f, 45.5f, g, 30.0f }, { 9, "SUP62", 35.2f, -27.6f, g, 300.0f }, { 9, "SUP64", 9.7f, -47.4f, g, 160.0f }, { 9, "SUP64", -36.0f, -32.2f, g, 15.0f },
		{ 10, "SUP09", 19.4f, 20.6f, g, 90.0f }, { 11, "SUP02", -9.1f, -5.9f, g, 90.0f }, { 12, "SUP06", 19.1f, -16.05f, g, -90.0f }, { 13, "SUP17", -9.1f, 29.75f, g, 90.0f },
		{ 14, "SUP46", 33.1f, 33.7f, g, 90.0f }, { 14, "SUP01", 6.3f, 3.1f, g, 90.0f }, { 15, "SUP15", 18.7f, 15.4f, low, -90.0f }, { 15, "SUP22", -22.9f, -18.8f, g, -90.0f } };
	lay(b, kinds, loads);
}
void yardSupplies(Builder &b)
{
	begin(b);
	const float s = 0.945f, g = 0.6f, low = g + kLow * s, box = g + 6.3f * s;
	const std::vector<Kind> kinds = { { Braced, 10.3f, 7.5f, 6.3f }, { Braced, 7.5f, 7.5f, 7.9f }, { Slatted, 10.2f, 7.5f, 6.3f }, { Nailed, 10.0f, 7.5f, 5.5f }, { Ribbed, 10.2f, 7.6f, 6.3f }, { Case, 7.5f, 7.6f, 7.4f }, { Tin, 5.3f, 4.3f, 3.7f }, { Latticed, 7.9f, 6.4f, 4.4f }, { Drum, 4.4f, 4.4f, 7.0f },
		{ Red, 37.6f, 11.8f, kLow }, { Red, 32.1f, 11.7f, kRedTop }, { Blue, 39.0f, 11.4f, kLow }, { Blue, 35.6f, 12.0f, kLow }, { Yellow, 21.6f, 9.1f, kYellowTop }, { Violet, 17.4f, 10.2f, 7.3f } };
	const std::vector<Load> loads = {
		{ 0, "SUP01", -19.3f, 3.0f, g, 0.0f }, { 0, "SUP16", -27.5f, 26.7f, g, 90.0f }, { 0, "SUP29", 30.5f, 27.6f, g, 90.0f }, { 0, "SUP30", 10.1f, 40.8f, low, 90.0f }, { 0, "SUP24", 20.3f, 26.7f, g, -5.0f }, { 1, "SUP06", 17.3f, 2.2f, g, 0.0f },
		{ 2, "SUP31", 20.0f, 40.5f, low, 0.0f }, { 2, "SUP04", -28.7f, 1.7f, g, 90.0f }, { 2, "SUP11", -4.6f, 14.1f, low, 90.0f }, { 2, "SUP22", -25.1f, 40.8f, low, 90.0f },
		{ 3, "SUP10", -13.4f, 13.5f, low, 90.0f }, { 3, "SUP33", 30.6f, 39.7f, low, 92.0f }, { 4, "SUP05", 5.5f, 2.3f, g, 0.0f }, { 4, "SUP07", -31.0f, 13.2f, low, 90.0f },
		{ 5, "SUP03", -6.9f, 2.4f, g, 0.0f }, { 5, "SUP28", 39.4f, 18.9f, g, 0.0f }, { 5, "SUP18", -15.2f, 26.1f, g, 0.0f }, { 5, "SUP02", -29.3f, 2.6f, box, 0.0f }, { 5, "SUP25", 2.3f, 39.5f, low, -4.0f },
		{ 6, "SUP27", 31.1f, 27.2f, box, 90.0f }, { 7, "SUP14", 7.6f, 15.3f, g + kRedTop * s, 0.0f }, { 7, "SUP19", -4.3f, 28.8f, g + kYellowTop * s, 90.0f },
		{ 8, "SUP34", 41.0f, 36.8f, g, 50.0f }, { 8, "SUP32", 39.3f, 30.6f, g, 140.0f }, { 8, "SUP08", 31.2f, -2.4f, g, 10.0f }, { 8, "SUP09", 35.3f, 0.9f, g, 70.0f }, { 8, "SUP13", 38.9f, -3.9f, g, 200.0f }, { 8, "SUP15", 41.8f, 0.3f, g, 30.0f }, { 8, "SUP20", 41.8f, 5.1f, g, 100.0f },
		{ 9, "SUP26", -16.05f, 40.9f, g, 180.0f }, { 10, "SUP17", 15.3f, 14.0f, g, 0.0f }, { 11, "SUP12", -18.5f, 14.0f, g, 180.0f }, { 12, "SUP35", 18.45f, 40.6f, g, 0.0f }, { 13, "SUP21", 0.4f, 28.6f, g, 0.0f }, { 14, "SUP23", -11.2f, 40.2f, low, 0.0f } };
	lay(b, kinds, loads, s);
}
void smallPile(Builder &b)
{
	begin(b);
	const float g = 0.0f;
	const std::vector<Kind> kinds = { { Braced, 9.6f, 6.8f, 5.9f }, { Braced, 5.75f, 5.75f, 5.9f }, { Slatted, 7.7f, 5.7f, 4.9f }, { Nailed, 7.0f, 5.5f, 4.1f }, { Ribbed, 7.5f, 5.6f, 4.8f }, { Case, 7.1f, 7.2f, 7.0f }, { Tin, 4.85f, 3.95f, 3.4f }, { Drum, 4.2f, 4.2f, 6.6f } };
	lay(b, kinds, { { 0, "SUP08", 0.0f, 0.95f, g, -18.0f }, { 1, "SUP01", -8.2f, -4.5f, g, -15.0f }, { 2, "SUP05", 6.3f, 6.05f, g, -26.0f }, { 3, "SUP06", -4.4f, 8.9f, g, 11.0f }, { 4, "SUP03", 7.4f, -4.1f, g, 58.0f }, { 5, "SUP02", -0.7f, -7.7f, g, 1.0f }, { 6, "SUP07", -0.65f, 0.55f, g + 5.9f, -18.0f }, { 7, "SUP04", -8.1f, 2.25f, g, 40.0f } });
}

// ---- the supply dock ------------------------------------------------------------------------------

// Shines in this colour, on what it is fixed to.
void shine(Builder &b, V3 at, V3 right, V3 up, float w, float h, V3 color)
{
	const Aside aside(b);
	const V3 ax = b.ax, ay = b.ay, az = b.az, origin = b.origin;
	const bool rooted = b.rooted, was = b.hidden;
	b.on("LIGHTS", "", nullptr, Light);
	b.rooted = rooted;
	b.ax = ax; b.ay = ay; b.az = az; b.origin = origin;
	b.tint = { color.x, color.y, color.z, 0.9f, 0.0f, Glow };
	b.hidden = was || (b.wear == Damaged && (b.chart & 1)) || b.wear == Ruined;
	const V3 r = unit(right) * (w * 0.5f), u = unit(up) * (h * 0.5f), o = at + unit(cross(right, up)) * 0.05f;
	++b.shape;
	b.face({ o - r - u, o + r - u, o + r + u, o - r + u });
	b.hidden = was;
}
const Tint kPostIron = { 0.165f, 0.155f, 0.15f, 0.6f, 0.4f, Bare, 0.0f, 0.0f, 0.0f, 0.0f, 0.42f }, kLampTin = { 0.62f, 0.64f, 0.67f, 0.4f, 0.3f, Smooth };
// A tall iron post with a pair of floodlights below its top that look at a place on the ground.
void floodlight(Builder &b, V3 foot, V3 top, V3 at)
{
	const bool rooted = b.rooted;
	b.rooted = false; // it falls over as a whole
	const V3 d = top - foot, up = unit(d);
	const float h = std::sqrt(dot(d, d)), w = 1.05f;
	b.origin = foot;
	b.az = up;
	b.ax = unit(V3{ at.x > foot.x ? 1.0f : -1.0f, 0.0f, 0.0f } - up * (up.x * (at.x > foot.x ? 1.0f : -1.0f)));
	b.ay = cross(b.az, b.ax);
	b.tint = kPostIron;
	b.box(-w, w, -w, w, 0.0f, h, 0.18f);
	b.box(-w - 0.75f, w + 0.75f, -w - 0.75f, w + 0.75f, 0.0f, 0.6f, 0.15f);
	for (float z : { 0.36f, 0.68f, 0.985f })
		b.box(-w - 0.2f, w + 0.2f, -w - 0.2f, w + 0.2f, h * z - 0.45f, h * z + 0.45f, 0.1f);
	b.tint = kGunmetal;
	b.box(w - 0.1f, w + 0.35f, -0.35f, 0.35f, h * 0.05f, h * 0.9f); // its cable
	const V3 middle = foot + up * (h * 0.915f), look = unit(at - middle), side = unit(cross(kUp, look));
	b.origin = middle;
	b.ax = look; b.ay = side; b.az = cross(look, side);
	b.tint = kPostIron;
	b.box(0.6f, 2.0f, -0.4f, 0.4f, -0.4f, 0.4f);
	b.box(1.5f, 2.2f, -2.9f, 2.9f, -0.4f, 0.4f, 0.1f);
	for (float y : { -1.75f, 1.75f })
	{
		b.tint = kLampTin;
		auto ring = [&](float x, float r) { return Ring{ { x, y - r, -r }, { x, y + r, -r }, { x, y + r, r }, { x, y - r, r } }; };
		b.block({ ring(1.7f, 0.75f), ring(2.6f, 1.1f), ring(3.9f, 1.5f), ring(4.2f, 1.5f) });
		b.tint = kLamp;
		b.plaque({ 4.2f, y, 0.0f }, kOnFront, kUp, 2.5f, 2.5f, 0.06f);
		shine(b, { 4.26f, y, 0.0f }, kOnFront, kUp, 2.4f, 2.4f, { 1.0f, 0.90f, 0.66f });
	}
	b.level();
	b.rooted = rooted;
}
void dock(Builder &b)
{
	begin(b);
	b.gives(47.0f, -27.0f, 9.0f);
	b.gives(-47.0f, 8.0f, 8.0f);
	b.gives(-20.0f, 57.0f, 8.0f);
	const float hx = 46.1f, hy = 55.9f, top = kDockTop, in = 0.9f;
	const Tint wall = { 0.17f, 0.17f, 0.175f, 0.6f, 0.3f, Bare, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f }, bright = { 0.62f, 0.62f, 0.62f, 0.45f, 0.4f, Bare, 0.0f, 0.0f, 0.0f, 0.0f, 0.25f }, rim = { 0.68f, 0.62f, 0.53f, 0.85f, 0.0f, Concrete };
	const Tint white = { 0.76f, 0.73f, 0.67f, 0.7f, 0.0f, Marking, 0.56f, 0.49f, 0.41f }, orange = { 0.66f, 0.20f, 0.06f, 0.7f, 0.0f, Marking, 0.50f, 0.26f, 0.15f };
	// Its walls: iron bays between bumpers, under a rim of concrete.
	b.tint = wall;
	b.box(-hx + in, hx - in, -hy + in, hy - in, 0.0f, top - 0.2f);
	b.tint = rim;
	b.frame(-hx, hx, -hy, hy, top - 1.1f, 2.0f, 1.1f);
	for (int side = 0; side < 4; ++side)
	{
		const bool ends = side < 2; // front and back
		const float s = (side & 1) ? -1.0f : 1.0f, along = ends ? hy : hx;
		const int n = ends ? 6 : 5;
		const float step = (along * 2.0f - 3.2f) / static_cast<float>(n);
		const V3 right = ends ? (s > 0.0f ? kOnFront : kOnBack) : (s > 0.0f ? kOnLeft : kFore), out = cross(right, kUp), first = out * ((ends ? hx : hy) - in) - right * (along - 1.6f);
		auto row = [&](int count) { b.stamps.clear(); for (int i = 0; i < count; ++i) b.stamps.push_back({ b.part, right * (step * static_cast<float>(i)) }); };
		row(n);
		b.tint = bright;
		const V3 m = first + right * (step * 0.5f) + kUp * 2.05f;
		const float w = step - 5.2f;
		for (float k : { -1.0f, 1.0f })
		{
			b.plaque(m + right * (k * w * 0.5f), right, kUp, 0.55f, 3.7f, 0.5f, 0.1f);
			b.plaque(m + kUp * (k * 1.65f), right, kUp, w, 0.45f, 0.45f, 0.1f);
		}
		b.tint = { 0.27f, 0.27f, 0.28f, 0.5f, 0.4f, Smooth };
		b.louvre(m, right, kUp, w - 0.8f, 2.7f, 4, 0.2f);
		row(n + 1);
		for (float k : { -1.0f, 1.0f })
		{
			const V3 p = first + right * (k * 0.95f) + out * 0.15f;
			b.tint = bright;
			b.turned(p, p + kUp * 4.0f, { { 0.0f, 0.75f }, { 1.0f, 0.75f } }, 8, false);
		}
	}
	b.use(rim);
	// The ground: slabs, stained, and the stripes round them.
	const float ix = hx - 2.0f, iy = hy - 2.0f, band = 2.4f;
	b.tint = { 0.52f, 0.44f, 0.375f, 0.9f, 0.0f, Ground, 0.455f, 0.38f, 0.32f, 1.3f };
	b.plates = 2.1f;
	++b.shape;
	b.face(rectAt(-ix, ix, -iy, iy, top - 0.05f));
	b.plates = 1.25f;
	b.tint = white;
	outline(b, -ix, ix, -iy, iy, top + 0.06f, band);
	b.tint = orange;
	{
		const float pitch = 3.0f, wide = 1.5f, lean = band * 0.75f;
		b.stamps.clear(); // (the first far from the posts, whose shade it would hand on)
		const int across = static_cast<int>((ix * 2.0f - wide - lean - 0.8f) / pitch), along = static_cast<int>((iy * 2.0f - band * 2.0f - wide - lean) / pitch);
		for (int i = 0; i <= across; ++i)
			for (float y : { 0.0f, iy * 2.0f - band })
				b.stamps.push_back({ b.part, { -ix + 0.4f + pitch * static_cast<float>((i + across / 2) % (across + 1)), y - iy, 0.0f } });
		++b.shape;
		b.face({ { 0.0f, 0.0f, top + 0.12f }, { wide, 0.0f, top + 0.12f }, { wide + lean, band, top + 0.12f }, { lean, band, top + 0.12f } });
		b.stamps.clear();
		for (int i = 0; i <= along; ++i)
			for (float x : { 0.0f, ix * 2.0f - band })
				b.stamps.push_back({ b.part, { x - ix, -iy + band + 0.2f + pitch * static_cast<float>((i + along / 2) % (along + 1)), 0.0f } });
		++b.shape;
		b.face({ { 0.0f, 0.0f, top + 0.12f }, { band, lean, top + 0.12f }, { band, lean + wide, top + 0.12f }, { 0.0f, wide, top + 0.12f } });
		b.use(orange);
	}
	// Four posts light it; when it is about to fall three of them lean.
	const bool falls = b.wear == Ruined;
	const V3 foot[4] = { { 44.6f, 54.4f, top - 0.2f }, { -44.6f, 54.4f, top - 0.2f }, { 44.6f, -54.4f, top - 0.2f }, { -44.6f, -54.4f, top - 0.2f } }, fallen[4] = { { 30.0f, 63.0f, 40.0f }, { -44.6f, 54.4f, 44.3f }, { 25.6f, -59.2f, 39.3f }, { -33.2f, -38.0f, 39.0f } };
	for (int i = 0; i < 4; ++i)
		floodlight(b, foot[i], falls ? fallen[i] : V3{ foot[i].x, foot[i].y, 44.3f }, { foot[i].x * 0.45f, foot[i].y * 0.5f, top });
	// A lamp post in the middle, striped.
	const V3 pole = { -0.6f, -0.4f, top - 0.1f };
	for (int i = 0; i < 6; ++i)
	{
		b.tint = (i & 1) ? kStencil : kPostIron;
		const float z = 2.3f * static_cast<float>(i);
		b.turned(pole + kUp * z, pole + kUp * (z + 2.3f), { { 0.0f, 0.6f }, { 1.0f, 0.6f } }, 8, false);
	}
	b.tint = kPostIron;
	b.turned(pole, pole + kUp * 0.7f, { { 0.0f, 1.3f }, { 0.6f, 1.3f }, { 1.0f, 0.6f } }, 8);
	b.tint = kLampTin;
	b.turned(pole + kUp * 13.6f, pole + kUp * 16.4f, { { 0.0f, 0.7f }, { 0.1f, 1.05f }, { 0.75f, 1.05f }, { 0.8f, 1.35f }, { 1.0f, 0.5f } }, 8);
	b.tint = kLamp;
	b.turned(pole + kUp * 14.2f, pole + kUp * 15.5f, { { 0.0f, 1.12f }, { 1.0f, 1.12f } }, 8, false);
}
// Two warning lamps on its edge that wink.
void dockLamps(Builder &b)
{
	begin(b);
	const char *joint[2] = { "REDLIGHT03", "REDLIGHT07" }, *lens[2] = { "LAMP1", "LAMP2" };
	const V3 at[2] = { { 45.1f, -50.0f, kDockTop }, { -45.1f, 50.0f, kDockTop } };
	for (int i = 0; i < 2; ++i)
	{
		b.on(joint[i], joint[i]);
		b.tint = kGunmetal;
		b.turned(at[i] - kUp * 0.1f, at[i] + kUp * 0.5f, { { 0.0f, 0.95f }, { 0.6f, 0.95f }, { 1.0f, 0.75f } }, 10);
		b.tint = kRed;
		b.turned(at[i] + kUp * 0.45f, at[i] + kUp * 1.65f, { { 0.0f, 0.66f }, { 0.6f, 0.64f }, { 0.9f, 0.36f }, { 1.0f, 0.0f } }, 10, false);
		b.on(lens[i], joint[i], nullptr, Light);
		b.tint = { 0.95f, 0.10f, 0.05f, 0.9f, 0.0f, Glow };
		b.turned(at[i] + kUp * 0.45f, at[i] + kUp * 1.7f, { { 0.0f, 0.7f }, { 0.6f, 0.68f }, { 0.9f, 0.4f }, { 1.0f, 0.0f } }, 10, false);
	}
}

// ---- what the houses below share ------------------------------------------------------------------

// A window of so many panes across and high, in a frame with a sill; at: its middle, on the wall.
void paned(Builder &b, V3 at, V3 right, float w, float h, int across, int high, Tint frame)
{
	const V3 out = unit(cross(right, kUp));
	b.tint = frame;
	b.plaque(at, right, kUp, w + 0.9f, h + 0.9f, 0.35f, 0.1f);
	b.tint = kGlass;
	patch(b, at + out * 0.33f, right, kUp, w, h);
	lit(b, at + out * 0.35f, right, kUp, w, h);
	b.tint = frame;
	for (int i = 1; i < across; ++i)
		patch(b, at + out * 0.45f + unit(right) * (w * (static_cast<float>(i) / static_cast<float>(across) - 0.5f)), right, kUp, 0.24f, h);
	for (int i = 1; i < high; ++i)
		patch(b, at + out * 0.47f + kUp * (h * (static_cast<float>(i) / static_cast<float>(high) - 0.5f)), right, kUp, w, 0.24f);
	b.plaque(at - kUp * (h * 0.5f + 0.5f), right, kUp, w + 1.5f, 0.45f, 0.75f, 0.08f);
}
// The same in several places, each so far from the first.
void row(Builder &b, V3 step, int n) { b.stamps.clear(); for (int i = 0; i < n; ++i) b.stamps.push_back({ b.part, b.turnedTo(step * static_cast<float>(i)) }); }
// A door of slats that rolls up; at: the middle of its foot. (The first slat drawn is one half way
// up: its shade is that of all.)
void rolled(Builder &b, V3 at, V3 right, float w, float h, Tint slat)
{
	const int n = std::max(static_cast<int>(h / 1.3f), 3);
	const float step = h / static_cast<float>(n);
	b.stamps.clear();
	for (int i = 0; i < n; ++i)
		b.stamps.push_back({ b.part, kUp * (step * static_cast<float>((i + n / 2) % n - n / 2)) });
	const V3 out = unit(cross(right, kUp)), m = at + kUp * (step * (static_cast<float>(n / 2) + 0.5f)), r = right * (w * 0.5f), low = kUp * (step * 0.5f), mid = kUp * (step * 0.12f);
	b.tint = slat;
	++b.shape;
	b.face({ m - r - low + out * 0.08f, m + r - low + out * 0.08f, m + r - mid + out * 0.5f, m - r - mid + out * 0.5f });
	b.face({ m - r - mid + out * 0.5f, m + r - mid + out * 0.5f, m + r + mid + out * 0.5f, m - r + mid + out * 0.5f });
	b.face({ m - r + mid + out * 0.5f, m + r + mid + out * 0.5f, m + r + low + out * 0.08f, m - r + low + out * 0.08f });
	b.use(slat);
}
// Corrugated iron on a slope: its corners along the foot, then along the top; sheets so many up and
// across, of several colours, each of so many ribs.
void corrugated(Builder &b, const Ring &top, int high, int across, int ribs, const std::vector<Tint> &paints, int seed)
{
	const V3 along = top[1] - top[0], rise = top[3] - top[0], out = unit(cross(along, rise));
	Tint under = paints[0];
	under.r *= 0.72f; under.g *= 0.72f; under.b *= 0.72f;
	under.kind = Bare;
	b.tint = under;
	Ring low = top;
	for (V3 &p : low)
		p.z -= 0.45f;
	b.block({ low, top }, true, false); // open above: the sheets close it
	const V3 step = along * (1.0f / static_cast<float>(across * ribs)), up = rise * (1.0f / static_cast<float>(high));
	const V3 r = step * 0.37f, t = step * 0.17f, d = out * 0.34f, lap = up * 0.02f, edge = r + step * 0.26f;
	for (size_t kind = 0; kind < paints.size(); ++kind)
	{
		std::vector<Stamp> places;
		V3 first = {};
		for (int i = 0; i < high; ++i)
			for (int k = 0; k < across; ++k)
			{
				const int c = k * 7 + i * 11 + seed + (k * i + seed) % 3 * 5;
				if (static_cast<size_t>(c % 11 < 6 ? 0 : 1 + c % static_cast<int>(paints.size() - 1)) != kind)
					continue;
				for (int n = 0; n < ribs; ++n)
				{
					const V3 at = top[0] + up * static_cast<float>(i) + step * (static_cast<float>(k * ribs + n) + 0.63f) + out * (0.02f + 0.03f * static_cast<float>(i));
					if (places.empty())
						first = at;
					places.push_back({ b.part, at - first });
				}
			}
		if (places.empty())
			continue;
		b.stamps = places;
		b.tint = paints[kind];
		const V3 a = first - lap, c = first + up;
		++b.shape;
		b.face({ a - edge, a - r, c - r, c - edge });
		b.face({ a - r, a - t + d, c - t + d, c - r });
		b.face({ a - t + d, a + t + d, c + t + d, c - t + d });
		b.face({ a + t + d, a + r, c + r, c + t + d });
		b.face({ a - r, a + r, a + t + d, a - t + d });
	}
	b.use(under);
}
// Wire on posts between two points, a rail along its top.
void wired(Builder &b, V3 from, V3 to, float h)
{
	const V3 d = to - from;
	const int n = std::max(static_cast<int>(std::lround(std::sqrt(dot(d, d)) / 10.0f)), 1);
	b.tint = kSteel;
	const V3 step = d * (1.0f / static_cast<float>(n));
	b.stamps.clear(); // (the first drawn is one in the middle, whose shade is that of all)
	for (int i = 0; i <= n; ++i)
		b.stamps.push_back({ b.part, step * static_cast<float>((i + n / 2) % (n + 1) - n / 2) });
	const V3 foot = from + step * static_cast<float>(n / 2);
	b.turned(foot, foot + kUp * (h + 0.6f), { { 0.0f, 0.36f }, { 0.97f, 0.36f }, { 1.0f, 0.18f } }, 6);
	b.use(kSteel);
	bar(b, from + kUp * h, to + kUp * h, 0.18f);
	bar(b, from + kUp * 0.7f, to + kUp * 0.7f, 0.14f);
	b.mesh(from + kUp * 0.1f, to + kUp * 0.1f, h);
}
// What is there only while soldiers are in it: hidden otherwise, and without a shade.
struct Manned
{
	Builder &b;
	bool hidden, loose;
	explicit Manned(Builder &of) : b(of), hidden(of.hidden), loose(of.loose) { b.hidden = hidden || !b.manned; b.loose = true; }
	~Manned() { b.hidden = hidden; b.loose = loose; }
	Manned(const Manned &) = delete;
	Manned &operator=(const Manned &) = delete;
};

// ---- the supply warehouse -------------------------------------------------------------------------

void warehouse(Builder &b)
{
	begin(b);
	b.gives(-1.0f, -50.0f, 13.0f);
	b.gives(-31.0f, -17.0f, 10.0f);
	b.gives(50.0f, 46.0f, 7.0f);
	const Tint rim = { 0.68f, 0.62f, 0.54f, 0.85f, 0.0f, Concrete }, siding = { 0.235f, 0.275f, 0.245f, 0.7f, 0.1f, Wall, 0.315f, 0.345f, 0.31f, 0.45f, 0.25f }, tin = { 0.39f, 0.43f, 0.475f, 0.5f, 0.3f, Bare, 0.0f, 0.0f, 0.0f, 0.0f, 0.32f }, white = { 0.72f, 0.70f, 0.65f, 0.75f, 0.0f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.2f },
		pale = { 0.70f, 0.69f, 0.65f, 0.85f, 0.0f, Concrete }, inside = { 0.42f, 0.42f, 0.40f, 0.85f, 0.0f, Concrete };
	const float g = 0.6f, x0 = -38.5f, x1 = 11.5f, y0 = -57.3f, y1 = -10.0f, eaves = 21.0f, ridge = 30.2f, mid = -13.2f, gate0 = -49.0f, gate1 = -30.6f, gateTop = 16.7f;
	// The yard's slab, and under the house.
	b.tint = rim;
	b.plate({ { -41.6f, -59.9f }, { 17.2f, -59.9f }, { 17.2f, -12.8f }, { 51.0f, -12.8f }, { 51.0f, 51.5f }, { -41.6f, 51.5f } }, -0.4f, g, 0.12f);
	b.plates = 2.1f;
	b.tint = { 0.52f, 0.44f, 0.375f, 0.9f, 0.0f, Ground, 0.445f, 0.365f, 0.30f, 1.4f };
	stripe(b, -37.4f, 47.7f, -8.8f, 48.0f, g + 0.04f);
	b.plates = 1.25f;
	// Walls: a gate through it front and back.
	b.tint = siding;
	++b.shape;
	for (float x : { x0, x1 })
	{
		const bool front = x > 0.0f;
		const float from[3] = { y0, gate1, gate0 }, to[3] = { gate0, y1, gate1 }, low[3] = { g, g, gateTop };
		for (int i = 0; i < 3; ++i)
		{
			const V3 a = { x, from[i], low[i] }, c = { x, to[i], eaves };
			b.face(front ? Ring{ a, { x, to[i], low[i] }, c, { x, from[i], eaves } } : Ring{ { x, to[i], low[i] }, a, { x, from[i], eaves }, c });
		}
	}
	b.face({ { x1, y1, g }, { x0, y1, g }, { x0, y1, eaves }, { mid, y1, ridge - 0.5f }, { x1, y1, eaves } });
	b.face({ { x0, y0, g }, { x1, y0, g }, { x1, y0, eaves }, { mid, y0, ridge - 0.5f }, { x0, y0, eaves } });
	b.tint = inside;
	++b.shape;
	b.face({ { x1, gate0, g }, { x0, gate0, g }, { x0, gate0, gateTop }, { x1, gate0, gateTop } });
	b.face({ { x0, gate1, g }, { x1, gate1, g }, { x1, gate1, gateTop }, { x0, gate1, gateTop } });
	b.face({ { x0, gate0, gateTop }, { x0, gate1, gateTop }, { x1, gate1, gateTop }, { x1, gate0, gateTop } });
	b.tint = { 0.44f, 0.42f, 0.39f, 0.9f, 0.0f, Ground };
	stripe(b, x0 - 2.0f, x1 + 4.6f, gate0, gate1, g + 0.04f);
	b.tint = kYellowLine;
	for (float y : { gate0 + 1.6f, gate1 - 2.2f })
		stripe(b, x0 - 1.5f, x1 + 4.2f, y, y + 0.6f, g + 0.09f);
	b.tint = kIron; // girders along the passage
	for (float x : { -31.0f, -22.0f, -13.0f, -4.0f, 5.0f })
		for (float y : { gate0 + 0.3f, gate1 - 0.3f })
			b.box(x - 0.5f, x + 0.5f, y - 0.35f, y + 0.35f, g, gateTop);
	for (float s : { -1.0f, 1.0f }) // the cast frames of the gate
	{
		const float a = s > 0.0f ? x1 - 0.4f : x0 - 2.7f, c = s > 0.0f ? x1 + 3.2f : x0 + 0.4f;
		b.tint = pale;
		b.box(a, c, gate0 - 1.9f, gate0, g, gateTop, 0.2f);
		b.box(a, c, gate1, gate1 + 1.9f, g, gateTop, 0.2f);
		b.box(a - 0.15f, c + 0.15f, gate0 - 2.3f, gate1 + 2.3f, gateTop, gateTop + 2.1f, 0.25f);
		const V3 right = s > 0.0f ? kOnFront : kOnBack;
		b.tint = kHazard;
		for (float y : { gate0 - 0.95f, gate1 + 0.95f })
			b.plaque({ s > 0.0f ? c : a, y, g + 2.4f }, right, kUp, 1.9f, 4.4f, 0.12f);
	}
	// Corner boards, a cast foot, gutters with their pipes.
	b.tint = { 0.165f, 0.19f, 0.175f, 0.7f, 0.1f };
	for (float x : { x0, x1 })
		for (float y : { y0, y1 })
			b.box(x - 0.55f, x + 0.55f, y - 0.55f, y + 0.55f, g, eaves + 0.2f, 0.12f);
	b.tint = kCast;
	for (float x : { x0, x1 })
	{
		b.box(x - 0.5f, x + 0.5f, y0, gate0 - 1.8f, g, g + 1.8f, 0.15f);
		b.box(x - 0.5f, x + 0.5f, gate1 + 1.8f, y1, g, g + 1.8f, 0.15f);
	}
	b.box(x0, x1, y0 - 0.5f, y0 + 0.5f, g, g + 1.8f, 0.15f);
	b.tint = kTin;
	b.tint.kind = Smooth;
	for (float s : { -1.0f, 1.0f })
	{
		const float x = s > 0.0f ? x1 + 1.5f : x0 - 1.5f;
		b.rod({ x, y0 - 0.8f, eaves - 0.55f }, { x, y1 + 0.8f, eaves - 0.55f }, 0.5f, 6);
		const float at = s > 0.0f ? x1 + 0.6f : x0 - 0.6f;
		for (float y : { y0 + 1.4f, y1 - 1.6f })
		{
			b.rod({ at, y, g }, { at, y, eaves - 1.6f }, 0.36f, 6);
			b.rod({ at, y, eaves - 1.8f }, { x, y, eaves - 0.6f }, 0.36f, 6);
		}
	}
	// The roof of old corrugated iron, some sheets of it newer.
	const float out = 2.0f, drop = (ridge - eaves) / (x1 - mid) * out, over = 1.3f;
	const std::vector<Tint> sheets = { tin, { 0.445f, 0.49f, 0.53f, 0.45f, 0.35f, Bare, 0.0f, 0.0f, 0.0f, 0.0f, 0.2f }, { 0.36f, 0.265f, 0.195f, 0.75f, 0.1f, Bare, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f }, { 0.415f, 0.395f, 0.31f, 0.6f, 0.2f, Bare, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f } };
	const float low = eaves + 0.55f - drop;
	corrugated(b, { { x1 + out, y0 - over, low }, { x1 + out, y1 + over, low }, { mid, y1 + over, ridge }, { mid, y0 - over, ridge } }, 3, 9, 4, sheets, 10);
	corrugated(b, { { x0 - out, y1 + over, low }, { x0 - out, y0 - over, low }, { mid, y0 - over, ridge }, { mid, y1 + over, ridge } }, 3, 9, 4, sheets, 8);
	// Skylights along the ridge, on both sides of a tower.
	const float m0 = -18.4f, m1 = -8.0f, lean = 34.4f;
	const Tint gable = { 0.215f, 0.25f, 0.225f, 0.7f, 0.1f, Wall };
	for (int i = 0; i < 2; ++i)
	{
		const float a = i == 0 ? -31.2f : y0, c = i == 0 ? y1 : -49.4f;
		b.tint = gable;
		b.beam({ { a, 26.5f }, { c, 26.5f }, { c, lean }, { a, lean } }, m0, m1);
		b.tint = tin;
		for (float s : { -1.0f, 1.0f })
		{
			const float x = s > 0.0f ? m1 + 1.2f : m0 - 1.2f;
			const float from = a - (i ? 1.0f : 0.0f), to = c + (i ? 0.0f : 1.0f);
			corrugated(b, s > 0.0f ? Ring{ { x, from, lean - 0.2f }, { x, to, lean - 0.2f }, { mid, to, 36.9f }, { mid, from, 36.9f } } : Ring{ { x, to, lean - 0.2f }, { x, from, lean - 0.2f }, { mid, from, 36.9f }, { mid, to, 36.9f } }, 1, i ? 2 : 4, 4, sheets, i ? 2 : 5);
			const int n = i == 0 ? 3 : 1;
			const float first = i == 0 ? a + 4.0f : (a + c) * 0.5f;
			const V3 right = s > 0.0f ? kOnFront : kOnBack;
			row(b, { 0.0f, 6.6f, 0.0f }, n);
			paned(b, { s > 0.0f ? m1 : m0, first, 31.4f }, right, 4.8f, 3.6f, 4, 2, white);
			b.use(tin);
		}
		b.tint = gable;
		const float y = i == 0 ? c : a;
		++b.shape;
		b.face(i == 0 ? Ring{ { m1, y, lean }, { m0, y, lean }, { mid, y, 36.7f } } : Ring{ { m0, y, lean }, { m1, y, lean }, { mid, y, 36.7f } });
		paned(b, { mid, y, 32.2f }, i == 0 ? kOnLeft : kFore, 3.4f, 3.0f, 2, 2, white);
	}
	const float t0 = -21.4f, t1 = -5.0f, u0 = -49.6f, u1 = -31.0f, tall = 39.0f, floor = 36.2f;
	b.tint = siding;
	b.loft({ rectAt(t0, t1, u0, u1, 25.0f), rectAt(t0, t1, u0, u1, tall - 1.0f) }, false, false);
	b.tint = white;
	b.frame(t0 - 0.35f, t1 + 0.35f, u0 - 0.35f, u1 + 0.35f, tall - 1.1f, 1.6f, 1.1f);
	b.tint = gable;
	b.frame(t0 + 0.05f, t1 - 0.05f, u0 + 0.05f, u1 - 0.05f, floor, 1.1f, tall - 1.05f - floor);
	b.tint = kFelt;
	++b.shape;
	b.face(rectAt(t0, t1, u0, u1, floor));
	cooler(b, -18.0f, -11.5f, -46.5f, -40.0f, floor, 2.6f);
	b.tint = kTrim;
	b.box(-12.0f, -8.0f, -37.5f, -33.6f, floor, floor + 0.9f, 0.2f);
	for (float s : { -1.0f, 1.0f })
	{
		row(b, { 0.0f, 8.2f, 0.0f }, 2);
		paned(b, { s > 0.0f ? t1 : t0, u0 + 5.2f, 33.4f }, s > 0.0f ? kOnFront : kOnBack, 5.6f, 6.2f, 4, 3, white);
		row(b, { 7.4f, 0.0f, 0.0f }, 2);
		paned(b, { t0 + 4.5f, s > 0.0f ? u1 : u0, 35.6f }, s > 0.0f ? kOnLeft : kFore, 4.8f, 1.8f, 3, 1, white);
		b.use(white);
	}
	// Chimneys, and a tall mast.
	b.tint = kPostIron;
	b.turned({ -17.0f, -21.0f, 28.0f }, { -17.0f, -21.0f, 42.0f }, { { 0.0f, 0.75f }, { 0.86f, 0.75f }, { 0.87f, 1.2f }, { 1.0f, 0.3f } }, 8);
	b.turned({ -11.3f, -54.5f, 28.0f }, { -11.3f, -54.5f, 41.0f }, { { 0.0f, 0.75f }, { 0.86f, 0.75f }, { 0.87f, 1.2f }, { 1.0f, 0.3f } }, 8);
	b.turned({ -12.0f, -12.4f, 26.0f }, { -12.0f, -12.4f, 51.8f }, { { 0.0f, 0.62f }, { 0.55f, 0.55f }, { 0.56f, 0.4f }, { 1.0f, 0.22f } }, 6);
	// Doors for people beside the gates; windows round the back of the house.
	const Tint brown = { 0.40f, 0.235f, 0.13f, 0.7f, 0.0f, Wood };
	for (float s : { -1.0f, 1.0f })
	{
		const float x = s > 0.0f ? x1 : x0;
		const V3 right = s > 0.0f ? kOnFront : kOnBack;
		door(b, { x, -20.5f, g }, right, 4.6f, 8.8f, brown);
		b.tint = kPlank;
		b.plaque({ x, -20.5f, g + 13.4f }, right, kUp, 5.6f, 1.8f, 0.3f, 0.08f); // a bare board over it
		b.tint = kIron;
		b.box(s > 0.0f ? x : x - 2.6f, s > 0.0f ? x + 2.6f : x, -23.6f, -17.4f, g, g + 0.5f, 0.12f);
		b.tint = kTrim;
		b.plaque({ x, -13.8f, g + 6.0f }, right, kUp, 2.6f, 3.6f, 1.0f, 0.15f); // fuses
	}
	row(b, { 10.8f, 0.0f, 0.0f }, 4);
	paned(b, { -30.0f, y0, 11.0f }, kFore, 6.4f, 4.6f, 4, 2, white);
	b.use(white);
	ladder(b, { -35.8f, y0 - 0.7f, g }, { -35.8f, y0 - 0.7f, 22.0f }, kFore);
	// The loading bay on the yard.
	b.tint = siding;
	b.box(-27.5f, 1.0f, y1, -4.6f, g, 17.0f);
	b.tint = tin;
	corrugated(b, { { 2.0f, -3.4f, 17.1f }, { -28.5f, -3.4f, 17.1f }, { -28.5f, y1, 19.4f }, { 2.0f, y1, 19.4f } }, 1, 6, 4, sheets, 6);
	rolled(b, { -12.2f, -4.6f, g }, kOnLeft, 19.4f, 14.8f, { 0.60f, 0.61f, 0.625f, 0.45f, 0.35f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.35f });
	b.tint = white;
	for (float x : { -22.6f, -1.9f })
		b.box(x - 0.7f, x + 0.7f, -4.8f, -4.0f, g, 16.2f, 0.12f);
	b.box(-23.3f, -1.2f, -4.8f, -3.9f, 15.3f, 16.6f, 0.12f);
	lit(b, { -12.2f, -3.9f, 15.95f }, kOnLeft, kUp, 6.0f, 0.5f);
	b.tint = kYellowLine;
	outline(b, -23.0f, -1.5f, -3.4f, 0.4f, g + 0.09f, 0.6f);
	// The fence and its lights.
	const float f0 = -38.5f, f1 = 48.9f, f2 = 49.2f;
	wired(b, { 14.6f, y1, g }, { f1, y1, g }, 13.0f);
	wired(b, { f1, y1, g }, { f1, f2, g }, 13.0f);
	wired(b, { f1, f2, g }, { f0, f2, g }, 13.0f);
	wired(b, { f0, f2, g }, { f0, y1 + 1.0f, g }, 13.0f);
	const bool falls = b.wear == Ruined;
	floodlight(b, { 48.3f, 49.6f, g }, falls ? V3{ 39.0f, 58.0f, 34.0f } : V3{ 48.3f, 49.6f, 36.0f }, { 20.0f, 25.0f, g });
	floodlight(b, { 48.3f, -10.4f, g }, { 48.3f, -10.4f, 36.0f }, { 22.0f, 12.0f, g });
	floodlight(b, { -38.6f, 49.6f, g }, { -38.6f, 49.6f, 36.0f }, { -12.0f, 26.0f, g });
}

// ---- the valve station ----------------------------------------------------------------------------

// A fan in the front wall; its rotor turns about x, on one of the game's joints.
void wallFan(Builder &b, V3 at, float r, const char *joint)
{
	b.tint = kWhiteTin;
	b.turned(at - kFore * 0.6f, at + kFore * 2.2f, { { 0.0f, r * 1.2f }, { 0.4f, r * 1.2f }, { 0.45f, r * 1.05f }, { 0.94f, r * 1.05f }, { 1.0f, r * 1.12f }, { 1.0f, r * 0.96f }, { 0.4f, r * 0.94f } }, 14, false);
	b.tint = kBore;
	Ring back;
	for (int i = 0; i < 14; ++i)
		back.push_back(at + V3{ 0.6f, r * std::cos(0.448799f * static_cast<float>(i)), r * std::sin(0.448799f * static_cast<float>(i)) });
	++b.shape;
	b.face(back);
	const Aside aside(b);
	if (b.wear == Whole || b.polys)
		b.on(joint, joint);
	b.tint = kTin;
	b.tint.kind = Smooth;
	b.turned(at + kFore * 0.9f, at + kFore * 2.0f, { { 0.0f, r * 0.24f }, { 0.75f, r * 0.24f }, { 1.0f, r * 0.12f } }, 8);
	++b.shape;
	for (int i = 0; i < 4; ++i)
	{
		const float a = 1.5707963f * static_cast<float>(i) + 0.4f;
		auto p = [&](float t, float k, float x) { return at + V3{ x, r * k * std::cos(a + t), r * k * std::sin(a + t) }; };
		b.face({ p(-0.42f, 0.2f, 1.1f), p(-0.40f, 0.86f, 1.0f), p(0.0f, 0.92f, 1.25f), p(0.40f, 0.86f, 1.5f), p(0.42f, 0.2f, 1.5f) });
	}
}
// Part of a pipe that is wrapped: brown, with bands of blue. a, c: its ends.
void sleeve(Builder &b, V3 a, V3 c, float r, int bands)
{
	const V3 d = (c - a) * (1.0f / static_cast<float>(bands));
	b.tint = { 0.30f, 0.285f, 0.205f, 0.7f, 0.1f, Smooth, 0.21f, 0.30f, 0.28f, 0.35f, 0.3f };
	b.turned(a, c, { { 0.0f, r }, { 1.0f, r } }, 12);
	b.tint = { 0.25f, 0.40f, 0.47f, 0.5f, 0.2f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.2f };
	row(b, d, bands + 1);
	const V3 t = unit(d) * 0.55f;
	b.turned(a - t, a + t, { { 0.0f, r * 1.08f }, { 1.0f, r * 1.08f } }, 12);
	b.use(b.tint);
}
void valveStation(Builder &b)
{
	begin(b);
	b.gives(-34.0f, 14.0f, 13.0f);
	b.gives(6.0f, -20.0f, 10.0f);
	const float x0 = -42.5f, x1 = 8.5f, y0 = -24.5f, y1 = 20.5f, floor = 24.4f, top = 27.0f;
	const Tint wall = { 0.475f, 0.505f, 0.55f, 0.85f, 0.0f, Plaster }, brown = { 0.44f, 0.385f, 0.305f, 0.9f, 0.0f, Concrete }, white = { 0.75f, 0.745f, 0.72f, 0.85f, 0.0f, Concrete }, roof = { 0.36f, 0.31f, 0.245f, 0.95f, 0.0f, Ground, 0.295f, 0.25f, 0.20f, 1.0f }, chrome = { 0.60f, 0.62f, 0.67f, 0.22f, 0.7f };
	b.tint = brown;
	b.box(x0 - 1.6f, x1 + 0.9f, y0 - 1.6f, y1 + 1.6f, -0.5f, 6.0f, 0.35f);
	b.tint = wall;
	b.box(x0, x1, y0, y1, 5.5f, 22.4f);
	b.tint = white;
	b.frame(x0 - 1.5f, x1 + 4.2f, y0 - 2.2f, y1 + 2.2f, 21.5f, 1.8f, top - 21.5f);
	b.tint = kCast;
	++b.shape; // under the overhang of its front
	b.face({ { x1, y0, 21.9f }, { x1, y1, 21.9f }, { x1 + 3.0f, y1, 21.9f }, { x1 + 3.0f, y0, 21.9f } });
	b.plates = 2.4f;
	b.tint = roof;
	stripe(b, x0 - 0.5f, x1 + 3.0f, y0 - 1.0f, y1 + 1.0f, floor);
	b.plates = 1.25f;
	// On the roof: two raised decks, coolers, vents, a hatch, conduits.
	for (float x : { -7.2f, -41.2f })
	{
		const float w = x > -20.0f ? 15.6f : 12.4f;
		b.tint = white;
		b.frame(x, x + w, 2.0f, 20.2f, floor, 0.95f, 1.5f);
		b.tint = { 0.40f, 0.345f, 0.275f, 0.95f, 0.0f, Ground, 0.31f, 0.265f, 0.21f, 0.8f };
		stripe(b, x + 0.5f, x + w - 0.5f, 2.5f, 19.7f, floor + 0.9f);
	}
	const Tint slats = { 0.40f, 0.405f, 0.42f, 0.45f, 0.4f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.25f };
	const V3 machine[4] = { { 3.1f, -5.3f, floor }, { -11.8f, 10.7f, floor }, { -18.2f, 10.7f, floor }, { -24.6f, 10.7f, floor } };
	b.stamps.clear();
	for (V3 at : machine)
		b.stamps.push_back({ b.part, at - machine[0] });
	{
		const V3 m = machine[0];
		b.tint = slats;
		b.box(m.x - 2.7f, m.x + 2.7f, m.y - 2.2f, m.y + 2.2f, m.z, m.z + 3.0f, 0.25f);
		b.tint = kWhiteTin;
		const std::vector<Stamp> all = b.stamps;
		std::vector<Stamp> ribs;
		for (const Stamp &s : all)
			for (int i = 0; i < 5; ++i)
				ribs.push_back({ s.part, s.move + V3{ 1.15f * static_cast<float>(i), 0.0f, 0.0f } });
		b.stamps = ribs;
		b.tint = { 0.50f, 0.505f, 0.52f, 0.4f, 0.4f };
		b.box(m.x - 2.5f, m.x - 2.1f, m.y - 2.45f, m.y + 2.45f, m.z + 0.3f, m.z + 3.3f);
	}
	b.use(white);
	b.stamps.clear();
	for (float x : { -7.2f, -35.5f })
		for (float y : { -1.6f, -8.6f })
			b.stamps.push_back({ b.part, { x + 7.2f, y + 1.6f, 0.0f } });
	b.tint = white;
	b.box(-9.7f, -4.7f, -3.4f, 0.2f, floor, floor + 1.0f, 0.2f);
	b.tint = kWhiteTin;
	b.louvre({ -7.2f, -1.6f, floor + 1.0f }, kLeft, kAft, 2.5f, 3.9f, 6, 0.25f);
	b.use(white);
	b.tint = { 0.36f, 0.39f, 0.46f, 0.5f, 0.2f, Smooth };
	b.box(-27.0f, -21.8f, -18.9f, -14.9f, floor, floor + 1.5f, 0.25f);
	b.tint = kGrille;
	b.louvre({ -24.4f, -16.9f, floor + 1.5f }, kLeft, kAft, 2.8f, 3.8f, 5, 0.2f);
	b.tint = { 0.55f, 0.47f, 0.32f, 0.8f, 0.0f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.2f };
	b.box(-40.6f, -35.0f, -20.0f, -14.8f, floor, floor + 1.4f, 0.25f);
	b.tint = kIron;
	bar(b, { -39.8f, -17.4f, floor + 1.55f }, { -35.8f, -17.4f, floor + 1.55f }, 0.2f);
	b.tint = kTin;
	b.tint.kind = Smooth;
	for (float y : { -5.2f, -12.4f })
		b.rod({ x0 + 1.5f, y, floor + 0.35f }, { y > -6.0f ? 0.2f : x1 + 1.0f, y, floor + 0.35f }, 0.3f, 6);
	// Its sides: windows, a buttress and ribs.
	for (float s : { -1.0f, 1.0f })
	{
		const V3 right = s > 0.0f ? kOnLeft : kFore;
		const float y = s > 0.0f ? y1 : y0;
		b.stamps.clear();
		for (int i = 0; i < 4; ++i)
			for (int k = 0; k < 2; ++k)
				b.stamps.push_back({ b.part, { -5.45f * static_cast<float>(i), 0.0f, -7.0f * static_cast<float>(k) } });
		paned(b, { 4.9f, y, 17.6f }, right, 2.9f, 2.7f, 2, 2, kTrim);
		b.use(brown);
		auto rib = [&](float x, float w, float deep, float z) {
			b.block({ { { x - w, y - s * 0.3f, -0.3f }, { x + w, y - s * 0.3f, -0.3f }, { x + w, y + s * (deep + 0.6f), -0.3f }, { x - w, y + s * (deep + 0.6f), -0.3f } },
				{ { x - w, y - s * 0.3f, z }, { x + w, y - s * 0.3f, z }, { x + w, y + s * deep, z }, { x - w, y + s * deep, z } } });
		};
		rib(-22.7f, 2.6f, 3.6f, 24.6f);
		b.tint = brown;
		for (float x : { -28.6f, -32.8f, -37.0f, -41.2f })
			rib(x, 0.65f, 1.6f, 21.6f);
	}
	b.tint = brown;
	b.box(x0 - 3.6f, x0 + 0.5f, -4.8f, 0.7f, -0.3f, 24.4f, 0.25f);
	b.tint = wall;
	door(b, { x0 - 1.6f, 10.0f, 0.0f }, kOnBack, 4.8f, 9.2f, { 0.30f, 0.36f, 0.40f, 0.6f, 0.0f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f });
	paned(b, { x0, -14.0f, 14.6f }, kOnBack, 6.0f, 3.4f, 3, 2, kTrim);
	ladder(b, { x0 - 2.4f, 17.0f, 0.0f }, { x0 - 2.4f, 17.0f, 28.4f }, kOnBack);
	// A wrapped main along the foot of the right side.
	b.tint = chrome;
	b.rod({ 6.0f, y0 - 3.6f, 3.0f }, { -40.0f, y0 - 3.6f, 3.0f }, 1.3f, 10);
	sleeve(b, { 3.0f, y0 - 3.6f, 3.0f }, { -8.0f, y0 - 3.6f, 3.0f }, 1.85f, 3);
	sleeve(b, { -29.0f, y0 - 3.6f, 3.0f }, { -38.0f, y0 - 3.6f, 3.0f }, 1.85f, 2);
	b.tint = chrome;
	for (float x : { 6.0f, -40.0f })
		b.rod({ x, y0 - 3.6f, 3.0f }, { x, y0 - 0.8f, 3.0f }, 1.3f, 10);
	// The front: three fans, two buttresses that widen upwards, hoods over the drains.
	const char *joint[3] = { "FAN05", "FAN04", "FAN03" };
	const float fans[3] = { 10.5f, -2.0f, -14.6f };
	for (int i = 0; i < 3; ++i)
		wallFan(b, { x1, fans[i], 16.8f }, 3.05f, joint[i]);
	for (float y : { 4.4f, -8.4f })
	{
		b.tint = brown;
		b.slab({ { x1 - 0.5f, -0.3f }, { x1 + 3.4f, -0.3f }, { x1 + 2.6f, 8.0f }, { x1 + 3.4f, 22.6f }, { x1 - 0.5f, 22.6f } }, y - 2.5f, y + 2.5f, 0.25f);
	}
	for (float y : { 15.3f, 5.6f, -8.9f, -18.5f })
	{
		b.tint = slats;
		b.slab({ { x1 + 0.4f, -0.3f }, { 16.4f, -0.3f }, { 16.4f, 1.2f }, { x1 + 0.4f, 6.8f } }, y - 2.4f, y + 2.4f, 0.15f);
		b.tint = kTin;
		b.tint.kind = Smooth;
		b.louvre({ 12.75f, y, 3.92f }, kLeft, unit(V3{ -7.5f, 0.0f, 5.6f }), 4.0f, 7.6f, 6, 0.4f);
	}
	// Three mains come out, turn at a valve and run away over trestles.
	const V3 bend[3] = { { 39.5f, -14.1f, 10.4f }, { 32.5f, -1.7f, 10.4f }, { 25.5f, 10.7f, 10.4f } };
	const float r = 1.65f, end = 38.4f;
	for (int i = 0; i < 3; ++i)
	{
		const V3 e = bend[i], from = { x1 - 0.2f, e.y, e.z };
		const float run = e.x - x1, away = 24.3f - e.y;
		b.tint = chrome;
		b.rod(from, e, r, 12);
		b.rod(e, { e.x, end - 2.0f, e.z }, r, 12);
		sleeve(b, { x1 + 0.6f, e.y, e.z }, { x1 + 2.0f + run * 0.10f, e.y, e.z }, 2.15f, 1);
		sleeve(b, { x1 + run * 0.42f, e.y, e.z }, { x1 + run * 0.72f, e.y, e.z }, 2.15f, 2);
		sleeve(b, { e.x, e.y + 2.8f, e.z }, { e.x, e.y + 2.8f + away * 0.52f, e.z }, 2.15f, i == 0 ? 3 : i == 1 ? 2 : 1);
		sleeve(b, { e.x, 24.6f, e.z }, { e.x, end, e.z }, 3.0f, 2);
		// The valve, white, a red wheel on it.
		b.tint = { 0.80f, 0.80f, 0.78f, 0.45f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.12f };
		b.turned(e - kUp * 2.2f, e + kUp * 2.0f, { { 0.0f, 1.2f }, { 0.12f, 2.0f }, { 0.88f, 2.0f }, { 1.0f, 1.1f } }, 12);
		b.rod(e - kFore * 5.2f, e, 1.95f, 12);
		b.tint = kSteel;
		b.rod(e, e + kUp * 3.3f, 0.35f, 6);
		b.tint = { 0.62f, 0.07f, 0.05f, 0.4f, 0.0f, Smooth };
		const V3 hub = e + kUp * 3.0f;
		b.turned(hub, hub + kUp * 0.5f, { { 0.0f, 2.3f }, { 1.0f, 2.3f }, { 1.0f, 1.75f }, { 0.0f, 1.75f }, { 0.0f, 2.3f } }, 12, false);
		b.box(hub.x - 2.0f, hub.x + 2.0f, hub.y - 0.28f, hub.y + 0.28f, hub.z + 0.05f, hub.z + 0.42f);
		b.box(hub.x - 0.28f, hub.x + 0.28f, hub.y - 2.0f, hub.y + 2.0f, hub.z + 0.05f, hub.z + 0.42f);
		// Its trestle.
		b.tint = kIron;
		const float a = e.y - 1.0f, length = 36.0f - a;
		const int bays = std::max(static_cast<int>(std::lround(length / 12.4f)) * 2, 2);
		b.stamps = { { b.part }, { b.part, { 3.0f, 0.0f, 0.0f } } };
		truss(b, { e.x - 1.5f, a, 2.6f }, { e.x - 1.5f, 36.0f, 2.6f }, kUp * 5.0f, bays, 0.3f);
		const std::vector<Stamp> two = b.stamps;
		b.stamps.clear();
		for (const Stamp &s : two)
			for (int k = 0; k <= bays; k += 2)
				b.stamps.push_back({ s.part, s.move + V3{ 0.0f, length * static_cast<float>(k) / static_cast<float>(bays), 0.0f } });
		bar(b, { e.x - 1.5f, a, -7.7f }, { e.x - 1.5f, a, 8.2f }, 0.42f);
		b.stamps.clear();
		for (int k = 0; k <= bays; ++k)
			b.stamps.push_back({ b.part, { 0.0f, length * static_cast<float>(k) / static_cast<float>(bays), 0.0f } });
		bar(b, { e.x - 1.7f, a, 8.0f }, { e.x + 1.7f, a, 8.0f }, 0.4f);
		b.use(kIron);
		b.grating({ e.x + 1.5f, a, 7.6f }, { e.x + 1.5f, 36.0f, 7.6f }, { e.x - 1.5f, 36.0f, 7.6f }, { e.x - 1.5f, a, 7.6f });
	}
	// Held by soldiers: a strip of their colour round it, lamps on its corners and valves.
	{
		const Manned manned(b);
		b.tint = kTeam;
		b.loft({ rectAt(x0 - 1.8f, x1 + 4.5f, y0 - 2.5f, y1 + 2.5f, 22.6f), rectAt(x0 - 1.8f, x1 + 4.5f, y0 - 2.5f, y1 + 2.5f, 24.8f) }, false, false);
		for (float x : { x0 - 0.6f, x1 + 3.3f })
			for (float y : { y0 - 1.3f, y1 + 1.3f })
			{
				b.tint = kGunmetal;
				b.box(x - 0.6f, x + 0.6f, y - 0.6f, y + 0.6f, top, top + 0.7f, 0.1f);
				b.tint = kRed;
				b.box(x - 0.4f, x + 0.4f, y - 0.4f, y + 0.4f, top + 0.7f, top + 1.6f, 0.1f);
			}
	}
}

// ---- the shack ------------------------------------------------------------------------------------

void shack(Builder &b)
{
	begin(b);
	b.gives(-6.0f, 9.0f, 6.0f);
	b.gives(7.0f, -6.0f, 5.0f);
	const Tint board = { 0.43f, 0.425f, 0.405f, 0.9f, 0.0f, Wood }, dark = { 0.225f, 0.235f, 0.24f, 0.9f, 0.0f, Wood }, fresh = { 0.55f, 0.47f, 0.36f, 0.9f, 0.0f, Wood }, post = { 0.52f, 0.49f, 0.43f, 0.9f, 0.0f, Wood }, tin = { 0.52f, 0.495f, 0.435f, 0.5f, 0.3f, Bare, 0.0f, 0.0f, 0.0f, 0.0f, 0.25f };
	const float deck = 3.1f, hx = 7.9f, hy = 7.3f, wall = 17.0f, ridge = 22.8f;
	// The deck: planks on a frame of beams.
	b.tint = dark;
	b.box(-9.3f, 9.3f, -13.4f, 13.4f, -0.3f, deck - 0.6f);
	b.tint = fresh;
	for (float s : { -1.0f, 1.0f })
	{
		b.box(-10.0f, 10.0f, s * 13.7f - 0.45f, s * 13.7f + 0.45f, 0.9f, deck - 0.35f, 0.1f);
		b.box(s * 9.6f - 0.45f, s * 9.6f + 0.45f, -13.3f, 13.3f, 0.9f, deck - 0.35f, 0.1f);
	}
	{
		const int n = 13;
		const float step = 20.4f / static_cast<float>(n);
		const Tint kinds[3] = { { 0.36f, 0.36f, 0.35f, 0.9f, 0.0f, Wood }, { 0.41f, 0.40f, 0.375f, 0.9f, 0.0f, Wood }, { 0.325f, 0.33f, 0.33f, 0.9f, 0.0f, Wood } };
		for (int k = 0; k < 3; ++k)
		{
			b.stamps.clear();
			for (int i = k; i < n; i += 3)
				b.stamps.push_back({ b.part, { step * static_cast<float>(i - k), 0.0f, 0.0f } });
			b.tint = kinds[k];
			const float x = -10.2f + step * static_cast<float>(k);
			b.box(x + 0.07f, x + step - 0.07f, -14.1f, 14.1f, deck - 0.4f, deck);
		}
		b.use(board);
	}
	for (float s : { -1.0f, 1.0f }) // steps
	{
		b.tint = fresh;
		for (int i = 0; i < 2; ++i)
		{
			const float z = 2.0f - 1.0f * static_cast<float>(i), y = s * (14.9f + 1.5f * static_cast<float>(i));
			b.box(-3.0f, 3.0f, y - 0.85f, y + 0.85f, z - 0.4f, z, 0.06f);
		}
		b.tint = dark;
		for (float x : { -2.7f, 2.7f })
			b.box(x - 0.2f, x + 0.2f, s > 0.0f ? 14.0f : -17.0f, s > 0.0f ? 17.0f : -14.0f, -0.3f, 0.6f);
	}
	// The house, of upright boards with laths over the joints.
	b.tint = board;
	++b.shape;
	for (float s : { -1.0f, 1.0f })
	{
		const float x = s * hx;
		b.face(s > 0.0f ? Ring{ { x, -hy, deck }, { x, hy, deck }, { x, hy, wall }, { x, 0.0f, ridge }, { x, -hy, wall } } : Ring{ { x, hy, deck }, { x, -hy, deck }, { x, -hy, wall }, { x, 0.0f, ridge }, { x, hy, wall } });
		const float y = s * hy;
		for (int i = 0; i < 2; ++i)
		{
			const float a = s > 0.0f ? hx - hx * static_cast<float>(i) : -hx + hx * static_cast<float>(i), c = a - s * hx;
			b.face({ { a, y, deck }, { c, y, deck }, { c, y, wall }, { a, y, wall } });
		}
	}
	const Tint lath = { 0.36f, 0.36f, 0.35f, 0.9f, 0.0f, Wood };
	for (float s : { -1.0f, 1.0f })
	{
		const V3 end = s > 0.0f ? kOnFront : kOnBack, side = s > 0.0f ? kOnLeft : kFore;
		b.tint = lath;
		for (float y : { -5.6f, -3.7f, 3.7f, 5.6f })
			b.plaque({ s * hx, y, (deck + wall + (hy - std::fabs(y)) * 0.75f) * 0.5f }, end, kUp, 0.4f, wall + (hy - std::fabs(y)) * 0.75f - deck, 0.18f);
		for (float x : { -6.9f, -2.7f, 2.7f, 6.9f })
			b.plaque({ x, s * hy, (deck + wall) * 0.5f }, side, kUp, 0.4f, wall - deck, 0.18f);
		b.tint = dark; // a sill, and boards on the corners
		b.plaque({ s * hx, 0.0f, deck + 0.8f }, end, kUp, hy * 2.0f + 0.5f, 1.6f, 0.3f);
		b.plaque({ 0.0f, s * hy, deck + 0.8f }, side, kUp, hx * 2.0f + 0.5f, 1.6f, 0.3f);
		b.tint = post;
		for (float y : { -hy, hy })
			b.box(s * hx - 0.45f, s * hx + 0.45f, y - 0.45f, y + 0.45f, deck, wall + 0.1f, 0.08f);
		// A window in the gable; a door between two windows under the porch.
		paned(b, { s * hx, 0.0f, 10.8f }, end, 5.0f, 5.6f, 3, 3, post);
		b.tint = post;
		b.plaque({ s * hx, 0.0f, 14.5f }, end, kUp, 7.0f, 0.7f, 0.7f, 0.08f);
		b.plaque({ 0.0f, s * hy, deck + 5.1f }, side, kUp, 5.0f, 10.2f, 0.4f, 0.1f);
		b.tint = { 0.34f, 0.20f, 0.115f, 0.8f, 0.0f, Wood };
		b.plaque({ 0.0f, s * hy, deck + 4.7f }, side, kUp, 3.9f, 9.2f, 0.62f, 0.1f);
		b.plaque({ 0.0f, s * (hy + 0.6f), deck + 2.4f }, side, kUp, 2.6f, 3.0f, 0.16f, 0.06f);
		paned(b, { 0.0f, s * (hy + 0.55f), deck + 6.6f }, side, 2.4f, 3.2f, 2, 2, { 0.34f, 0.20f, 0.115f, 0.8f, 0.0f, Wood });
		b.tint = kSteel;
		b.plaque({ 1.55f, s * (hy + 0.6f), deck + 4.4f }, side, kUp, 0.35f, 0.6f, 0.35f);
		b.stamps = { { b.part }, { b.part, { 9.6f, 0.0f, 0.0f } } };
		paned(b, { -4.8f, s * hy, 10.6f }, side, 2.5f, 4.4f, 2, 3, post);
		b.use({ 0.40f, 0.27f, 0.15f, 0.98f, 0.0f, Cloth }); // the mat
		b.box(-2.2f, 2.2f, s * 10.6f - 1.2f, s * 10.6f + 1.2f, deck, deck + 0.18f);
	}
	// Posts of the porches, a beam on them.
	for (float s : { -1.0f, 1.0f })
	{
		b.use(post);
		row(b, { -6.05f, 0.0f, 0.0f }, 4);
		b.box(8.55f, 9.65f, s * 13.5f - 0.5f, s * 13.5f + 0.5f, deck, 14.2f, 0.1f);
		b.use(post);
		b.box(-10.0f, 10.0f, s * 13.5f - 0.35f, s * 13.5f + 0.35f, 13.4f, 14.4f, 0.08f);
	}
	// The roof: pale corrugated iron, breaking to a flatter slope over the porches.
	const float rx = 10.4f;
	const std::vector<Tint> sheets = { tin, { 0.58f, 0.565f, 0.52f, 0.45f, 0.3f, Bare, 0.0f, 0.0f, 0.0f, 0.0f, 0.12f }, { 0.415f, 0.345f, 0.275f, 0.65f, 0.2f, Bare, 0.0f, 0.0f, 0.0f, 0.0f, 0.32f }, { 0.475f, 0.47f, 0.44f, 0.5f, 0.3f, Bare, 0.0f, 0.0f, 0.0f, 0.0f, 0.2f } };
	for (float s : { -1.0f, 1.0f })
	{
		auto at = [&](float x, float y, float z) { return V3{ -s * x, s * y, z }; };
		const float bend = wall + 0.75f;
		corrugated(b, { at(-rx, 17.0f, 13.8f), at(rx, 17.0f, 13.8f), at(rx, hy, bend), at(-rx, hy, bend) }, 1, 5, 3, sheets, s > 0.0f ? 7 : 2);
		corrugated(b, { at(-rx, hy, bend), at(rx, hy, bend), at(rx, 0.0f, ridge + 0.7f), at(-rx, 0.0f, ridge + 0.7f) }, 1, 5, 3, sheets, s > 0.0f ? 4 : 9);
	}
	{
		b.tint = { 0.50f, 0.485f, 0.44f, 0.55f, 0.3f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.25f };
		b.beam({ { -0.8f, ridge + 0.4f }, { 0.0f, ridge + 0.8f }, { 0.8f, ridge + 0.4f }, { 0.0f, ridge + 1.2f } }, -rx - 0.15f, rx + 0.15f);
	}
	for (float s : { -1.0f, 1.0f }) // boards along the gables
		for (float t : { -1.0f, 1.0f })
		{
			b.tint = { 0.40f, 0.34f, 0.27f, 0.9f, 0.0f, Wood };
			const float x = s * 9.75f;
			b.block({ { { x - 0.25f, t * 0.05f, ridge - 0.9f }, { x + 0.25f, t * 0.05f, ridge - 0.9f }, { x + 0.25f, t * 0.05f, ridge + 0.4f }, { x - 0.25f, t * 0.05f, ridge + 0.4f } }, { { x - 0.25f, t * 7.6f, wall - 0.9f }, { x + 0.25f, t * 7.6f, wall - 0.9f }, { x + 0.25f, t * 7.6f, wall + 0.4f }, { x - 0.25f, t * 7.6f, wall + 0.4f } } });
		}
	// Its chimney of tin, bent; a barrel for the rain, a box.
	b.tint = { 0.56f, 0.59f, 0.62f, 0.4f, 0.5f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.2f };
	pipe(b, { { 7.4f, -5.0f, 18.5f }, { 7.4f, -5.0f, 21.6f }, { 8.4f, -5.7f, 23.4f }, { 8.4f, -5.7f, 26.0f } }, 0.62f, 8);
	b.turned({ 8.4f, -5.7f, 25.4f }, { 8.4f, -5.7f, 27.0f }, { { 0.0f, 0.62f }, { 0.35f, 0.62f }, { 0.4f, 1.15f }, { 1.0f, 0.1f } }, 8);
	b.tint = { 0.37f, 0.27f, 0.17f, 0.85f, 0.0f, Wood };
	b.turned({ 7.4f, 11.2f, deck }, { 7.4f, 11.2f, deck + 4.2f }, { { 0.0f, 1.25f }, { 0.25f, 1.55f }, { 0.75f, 1.55f }, { 1.0f, 1.3f } }, 10);
	b.tint = kIron;
	for (float z : { 0.9f, 3.0f })
		b.turned({ 7.4f, 11.2f, deck + z }, { 7.4f, 11.2f, deck + z + 0.35f }, { { 0.0f, 1.62f }, { 1.0f, 1.62f } }, 10, false);
	crate(b, { -7.2f, -11.0f, deck }, 3.4f, 2.6f, 2.2f, 8.0f);
	// Held by soldiers: sandbags, planks over the windows, their colour on the eaves, their flag.
	{
		const Manned manned(b);
		for (float s : { -1.0f, 1.0f })
		{
			bags(b, { s * 11.4f, -13.5f, -0.1f }, { s * 11.4f, 13.5f, -0.1f }, 5);
			bags(b, { 3.6f, s * 12.6f, deck }, { 9.0f, s * 12.6f, deck }, 4, 0.9f);
			bags(b, { -9.0f, s * 12.6f, deck }, { -3.6f, s * 12.6f, deck }, 4, 0.9f);
			b.use(kPlank);
			for (float z : { 9.2f, 12.0f })
				b.plaque({ s * (hx + 0.55f), 0.0f, z }, s > 0.0f ? kOnFront : kOnBack, unit(V3{ 0.0f, z > 10.0f ? 0.12f : -0.09f, 1.0f }), 7.0f, 1.1f, 0.25f);
			b.tint = kTeam;
			b.box(-rx - 0.1f, rx + 0.1f, s * 17.1f - 0.25f, s * 17.1f + 0.25f, 12.7f, 14.2f);
			for (float t : { -1.0f, 1.0f })
			{
				const float x = s * 10.45f;
				b.block({ { { x - 0.2f, t * 0.05f, ridge - 0.7f }, { x + 0.2f, t * 0.05f, ridge - 0.7f }, { x + 0.2f, t * 0.05f, ridge + 0.75f }, { x - 0.2f, t * 0.05f, ridge + 0.75f } }, { { x - 0.2f, t * 7.4f, wall - 0.75f }, { x + 0.2f, t * 7.4f, wall - 0.75f }, { x + 0.2f, t * 7.4f, wall + 0.75f }, { x - 0.2f, t * 7.4f, wall + 0.75f } } });
			}
		}
		b.tint = kWhiteTin;
		b.turned({ 3.8f, -2.9f, 19.0f }, { 3.8f, -2.9f, 48.4f }, { { 0.0f, 0.42f }, { 0.98f, 0.28f }, { 0.98f, 0.5f }, { 1.0f, 0.2f } }, 8);
		const char *cloth[3] = { "HOUSECOLOR04", "HOUSECOLOR02", "HOUSECOLOR03" };
		const P2 way[4] = { { 3.8f, -2.9f }, { 2.4f, 2.2f }, { 2.1f, 6.9f }, { 1.5f, 11.2f } };
		const Aside aside(b);
		for (int i = 0; i < 3; ++i)
		{
			b.on(cloth[i], cloth[i]);
			b.tint = kTeam;
			const V3 a = { way[i].x, way[i].y, 38.7f }, c = { way[i + 1].x, way[i + 1].y, 38.7f }, up = kUp * 8.9f, n = unit(cross(c - a, kUp)) * 0.08f;
			++b.shape;
			b.face({ a + n, c + n, c + n + up, a + n + up });
			++b.shape;
			b.face({ c - n, a - n, a - n + up, c - n + up });
		}
	}
}

// ---- the bunker for chemicals ---------------------------------------------------------------------

// A warning of our own: three drops on black in a ring of poisonous yellow.
void warning(Builder &b, V3 at, V3 right, V3 up, float r)
{
	const V3 out = unit(cross(right, up));
	auto disc = [&](float q) { Line l; for (int i = 0; i < 20; ++i) l.push_back({ q * std::cos(0.3141593f * static_cast<float>(i)), q * std::sin(0.3141593f * static_cast<float>(i)) }); return l; };
	const Tint yellow = { 0.66f, 0.74f, 0.14f, 0.6f, 0.0f, Smooth };
	b.tint = yellow;
	b.plaque(at, right, up, disc(r), 0.14f);
	b.tint = { 0.055f, 0.06f, 0.05f, 0.7f };
	b.plaque(at + out * 0.14f, right, up, disc(r * 0.88f), 0.06f);
	b.tint = yellow;
	for (int k = 0; k < 3; ++k)
	{
		const float x = r * 0.36f * static_cast<float>(k - 1), y = k == 1 ? r * 0.18f : -r * 0.30f, q = r * 0.21f;
		Line drop;
		for (int i = 0; i <= 10; ++i)
		{
			const float a = 3.403f + 0.2873f * static_cast<float>(i); // its round belly
			drop.push_back({ x + q * std::cos(a), y + q * std::sin(a) });
		}
		drop.push_back({ x + q * 0.55f, y + q * 0.75f });
		drop.push_back({ x, y + q * 2.1f });
		drop.push_back({ x - q * 0.55f, y + q * 0.75f });
		b.plaque(at + out * 0.2f, right, up, drop, 0.06f);
	}
}
void chemicalBunker(Builder &b)
{
	begin(b);
	b.gives(20.0f, 22.0f, 12.0f);
	b.gives(-12.0f, -11.0f, 9.0f);
	const Tint wall = { 0.55f, 0.545f, 0.52f, 0.9f, 0.0f, Concrete }, roof = { 0.61f, 0.595f, 0.545f, 0.9f, 0.0f, Concrete }, foot = { 0.35f, 0.31f, 0.245f, 0.95f, 0.0f, Concrete }, tin = { 0.52f, 0.53f, 0.54f, 0.4f, 0.4f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.2f };
	const float x0 = -25.6f, x1 = 23.8f, inner = 21.4f, wing = -4.0f, high = 22.6f, gate0 = -8.5f, gate1 = 12.5f, gateTop = 13.2f;
	// Its body: walls that lean out at the sides, a wing on the left at the back.
	b.tint = wall;
	b.beam({ { -19.0f, -0.4f }, { 19.0f, -0.4f }, { 19.0f, high }, { -19.0f, high } }, x0, inner);
	b.beam({ { -19.0f, -0.4f }, { gate0, -0.4f }, { gate0, high }, { -19.0f, high } }, inner, x1);
	b.beam({ { gate1, -0.4f }, { 19.0f, -0.4f }, { 19.0f, high }, { gate1, high } }, inner, x1);
	b.beam({ { gate0, gateTop }, { gate1, gateTop }, { gate1, high }, { gate0, high } }, inner, x1);
	b.beam({ { 19.0f, -0.4f }, { 32.2f, -0.4f }, { 32.0f, 0.8f }, { 19.4f, high }, { 19.0f, high } }, wing, x1);
	for (float from : { 18.4f, x0 })
		b.beam({ { -19.0f, -0.4f }, { -19.0f, high }, { -19.4f, high }, { -32.0f, 0.8f }, { -32.2f, -0.4f } }, from, from > 0.0f ? x1 : -8.6f);
	b.beam({ { 19.0f, -0.4f }, { 38.6f, -0.4f }, { 38.6f, 15.6f }, { 19.0f, 22.8f } }, x0, wing);
	// A darker foot, wet from the ground.
	b.tint = foot;
	b.box(x1 - 0.5f, x1 + 0.7f, gate1 + 1.2f, 32.8f, -0.4f, 1.9f, 0.3f);
	b.box(x1 - 0.5f, x1 + 0.7f, -32.8f, gate0 - 1.2f, -0.4f, 1.9f, 0.3f);
	b.box(wing + 0.3f, x1 + 0.7f, 31.2f, 32.8f, -0.4f, 1.9f, 0.3f);
	b.box(x0 - 0.7f, x0 + 0.5f, -32.8f, 39.2f, -0.4f, 1.9f, 0.3f);
	b.box(x0 - 0.7f, -8.0f, -32.8f, -31.2f, -0.4f, 1.9f, 0.3f);
	b.box(wing - 0.5f, wing + 0.7f, 31.2f, 39.2f, -0.4f, 1.9f, 0.3f);
	// Ribs on the leaning walls.
	b.tint = roof;
	{
		const V3 a = { 0.0f, 32.0f, 0.8f }, c = { 0.0f, 19.4f, high }, up = unit(c - a);
		const float l = std::sqrt(dot(c - a, c - a));
		for (float x : { 22.6f, 13.8f, 5.0f, -2.8f })
			b.plaque(V3{ x, 0.0f, 0.0f } + (a + c) * 0.5f, kOnLeft, up, 1.5f, l, 0.55f, 0.15f);
		const V3 d = { 0.0f, -32.0f, 0.8f }, e = { 0.0f, -19.4f, high };
		for (float x : { 21.1f, -9.8f, -17.1f, -24.4f })
			b.plaque(V3{ x, 0.0f, 0.0f } + (d + e) * 0.5f, kFore, unit(e - d), 1.5f, l, 0.55f, 0.15f);
	}
	// The strip of its owner's colour under the roof, following the wing down.
	const float o = 1.6f, strip = 1.7f;
	b.tint = kTeam;
	b.block({ rectAt(x0 - o, x1 + o, -19.4f - o, 19.4f + o, 20.9f), rectAt(x0 - o, x1 + o, -19.4f - o, 19.4f + o, 20.9f + strip) });
	auto sloped = [&](float a, float c, float y, float z, float end, float low, float thick, float bevel) {
		b.block({ { { a, y, z - thick }, { c, y, z - thick }, { c, y, z - bevel }, { a, y, z - bevel } }, { { a, end, low - thick }, { c, end, low - thick }, { c, end, low - bevel }, { a, end, low - bevel } } });
	};
	sloped(x0 - o, wing + o, 20.0f, 22.6f, 38.6f + o, 15.4f, strip, 0.0f);
	b.tint = roof;
	b.box(x0 - 0.7f, x1 + 0.7f, -19.9f, 19.9f, 22.5f, 24.7f, 0.35f);
	sloped(x0 - 0.7f, wing + 0.7f, 19.6f, 24.5f, 39.4f, 17.2f, 1.95f, 0.0f);
	// On the roof: the joints of its slabs, the warning, vents.
	b.tint = { 0.40f, 0.385f, 0.345f, 0.95f, 0.0f, Marking, 0.58f, 0.565f, 0.525f };
	for (float x : { -13.8f, 11.6f })
		stripe(b, x - 0.2f, x + 0.2f, -19.4f, 19.4f, 24.74f);
	stripe(b, x0, x1, 9.4f, 9.8f, 24.74f);
	warning(b, { -1.0f, -0.6f, 24.7f }, kRight, kFore, 5.6f);
	for (float y : { -13.6f, 14.4f })
	{
		b.tint = tin;
		b.turned({ 17.6f, y, 24.5f }, { 17.6f, y, 27.4f }, { { 0.0f, 1.0f }, { 0.55f, 1.0f }, { 0.56f, 1.7f }, { 0.8f, 1.6f }, { 1.0f, 0.4f } }, 10);
	}
	vent(b, -20.0f, -13.4f, 24.7f, 6.0f, 4.6f);
	b.tint = kIron;
	b.box(-22.6f, -18.0f, 12.2f, 16.8f, 24.6f, 25.5f, 0.2f);
	// The gate: rolls up; its lower part yellow. Beside it a lamp and the warning.
	rolled(b, { inner, 2.0f, 0.0f }, kOnFront, gate1 - gate0, gateTop, { 0.36f, 0.565f, 0.57f, 0.55f, 0.05f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.25f });
	b.tint = { 0.68f, 0.46f, 0.12f, 0.6f, 0.0f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f };
	b.plaque({ inner, 2.0f, 2.0f }, kOnFront, kUp, gate1 - gate0, 4.0f, 0.75f, 0.15f);
	b.tint = tin;
	for (float y : { gate0 - 0.5f, gate1 + 0.5f })
		b.box(x1 - 0.6f, x1 + 0.45f, y - 0.6f, y + 0.6f, -0.3f, gateTop + 0.6f, 0.12f);
	b.box(x1 - 0.6f, x1 + 0.45f, gate0 - 1.1f, gate1 + 1.1f, gateTop - 0.1f, gateTop + 1.2f, 0.12f);
	b.tint = kTrim;
	b.plaque({ x1, 2.0f, 16.6f }, kOnFront, kUp, 6.0f, 1.2f, 1.1f, 0.15f);
	lit(b, { x1 + 1.1f, 2.0f, 16.6f }, kOnFront, kUp, 5.4f, 0.8f);
	warning(b, { x1, 17.6f, 11.0f }, kOnFront, kUp, 2.8f);
	warning(b, { x0, 31.0f, 11.4f }, kOnBack, kUp, 2.8f);
	b.tint = { 0.42f, 0.40f, 0.365f, 0.9f, 0.0f, Ground };
	b.box(x1, x1 + 3.4f, gate0 - 1.4f, gate1 + 1.4f, -0.4f, 0.25f, 0.1f);
	// The door for people in the wing, between two blocks.
	b.tint = wall;
	b.box(-9.6f, wing + 0.2f, 38.0f, 40.4f, -0.4f, 14.6f, 0.2f);
	b.box(x0 - 0.2f, -20.4f, 38.0f, 40.4f, -0.4f, 14.6f, 0.2f);
	door(b, { -15.0f, 38.6f, 0.0f }, kOnLeft, 6.6f, 11.4f, { 0.66f, 0.68f, 0.69f, 0.5f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.22f });
	// Two tanks in the bay on the right, piped into the wall.
	for (float x : { 11.4f, -1.6f })
	{
		const V3 at = { x, -28.0f, 0.0f };
		b.tint = kCast;
		b.turned(at - kUp * 0.4f, at + kUp * 0.9f, { { 0.0f, 5.7f }, { 0.8f, 5.7f }, { 1.0f, 5.4f } }, 16);
		b.tint = { 0.40f, 0.365f, 0.29f, 0.7f, 0.05f, Smooth, 0.36f, 0.42f, 0.25f, 0.7f, 0.25f };
		b.turned(at + kUp * 0.8f, at + kUp * 14.4f, { { 0.0f, 4.9f }, { 0.24f, 4.9f }, { 0.25f, 5.2f }, { 0.28f, 5.2f }, { 0.29f, 4.9f }, { 0.44f, 4.9f }, { 0.45f, 5.2f }, { 0.48f, 5.2f }, { 0.49f, 4.9f }, { 0.96f, 4.9f }, { 1.0f, 4.6f } }, 16);
		b.tint = { 0.66f, 0.64f, 0.58f, 0.7f, 0.0f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.2f };
		b.turned(at + kUp * 10.6f, at + kUp * 12.2f, { { 0.0f, 5.0f }, { 1.0f, 5.0f } }, 16, false);
		b.tint = { 0.075f, 0.075f, 0.075f, 0.8f };
		b.turned(at + kUp * 14.3f, at + kUp * 15.2f, { { 0.0f, 5.1f }, { 0.4f, 5.1f }, { 1.0f, 4.2f } }, 16);
		b.tint = tin;
		b.turned(at + kUp * 15.0f, at + kUp * 16.2f, { { 0.0f, 1.8f }, { 0.4f, 1.8f }, { 1.0f, 0.9f } }, 10);
		pipe(b, { at + kUp * 15.6f, at + kUp * 18.4f, { x, -18.8f, 18.4f } }, 0.8f, 8);
		b.plaque({ x, -19.0f, 18.4f }, kFore, kUp, 2.8f, 2.8f, 0.4f, 0.1f);
	}
	b.tint = tin;
	b.rod({ 7.0f, -28.0f, 4.0f }, { 2.6f, -28.0f, 4.0f }, 0.9f, 8);
	b.rod({ 4.9f, -28.0f, 4.0f }, { 4.9f, -18.8f, 4.0f }, 0.8f, 8);
	b.turned({ 4.9f, -24.0f, 4.0f }, { 4.9f, -23.0f, 4.0f }, { { 0.0f, 1.3f }, { 1.0f, 1.3f } }, 8);
	// Two pipes bent down into the ground behind it.
	for (float y : { 10.8f, 5.2f })
	{
		b.tint = tin;
		pipe(b, { { x0 + 0.2f, y, 11.4f }, { -31.6f, y, 11.4f }, { -31.6f, y, 1.0f } }, 0.95f, 8);
		b.turned({ -31.6f, y, -0.3f }, { -31.6f, y, 3.0f }, { { 0.0f, 2.1f }, { 0.35f, 2.1f }, { 1.0f, 1.0f } }, 10);
		b.plaque({ x0, y, 11.4f }, kOnBack, kUp, 3.0f, 3.0f, 0.4f, 0.1f);
	}
	ladder(b, { x0 - 0.9f, -10.0f, 0.0f }, { x0 - 0.9f, -10.0f, 20.8f }, kOnBack);
	paned(b, { x0, -2.0f, 15.0f }, kOnBack, 6.4f, 1.8f, 3, 1, kTrim);
}
}

const std::vector<Design> &designsNeutralDepots()
{
	static const std::vector<Design> s_designs = {
		bright(1.09f, { "zbsupplydk", {}, {}, {}, dock, false, true, 4096u }),
		bright(1.0f, { "zbsupplydk_a1", {}, {}, {}, dockLamps, false, true, 1024u }),
		bright(1.01f, { "zbsupplydk_b", {}, {}, {}, dockSupplies, false, true, 2048u }),
		bright(1.08f, { "zbsupplywh_b", {}, {}, {}, yardSupplies, false, true, 2048u }),
		bright(0.94f, { "zbsmalpile", {}, {}, {}, smallPile, false, true, 1024u }),
		bright(1.14f, { "zbsupplywh", {}, {}, {}, warehouse, false, true, 4096u }),
		bright(1.32f, { "zbvalvstat", {}, {}, {}, valveStation, false, true, 4096u }),
		bright(1.36f, { "cbnshack", {}, {}, {}, shack, false, true, 2048u }),
		bright(1.12f, { "cbchembunk", {}, {}, {}, chemicalBunker, false, true, 4096u }),
	};
	return s_designs;
}

}
}
}
