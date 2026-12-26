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

// FILE: FamModelsGLABase.cpp ///////////////////////////////////////////////////////
// Fire & Manoeuvre: the GLA's base: command, production, supply; see FamModel.h.
/////////////////////////////////////////////////////////////////////////////////

// GeneralsX @feature Jarrod Strachan 23/12/2026 New models: the GLA's base: command, production, supply.
#include "FamModelKitGLA.h"

namespace GeneralsX
{
namespace Graphics
{
namespace FamModel
{
namespace
{
const Tint kGreenWood = { 0.26f, 0.33f, 0.19f, 0.8f, 0.0f, Wood }, kDarkWood = { 0.24f, 0.16f, 0.10f, 0.85f, 0.0f, Wood }, kGreyTin = { 0.40f, 0.41f, 0.41f, 0.55f, 0.35f, Scrap, 0.31f, 0.27f, 0.23f }, kGloom = { 0.075f, 0.06f, 0.042f, 0.95f, 0.0f, Smooth }, kFaience = { 0.21f, 0.34f, 0.42f, 0.4f, 0.0f, Smooth }, kChalk = { 0.80f, 0.78f, 0.70f, 0.85f, 0.0f, Smooth },
	kTrunk = { 0.22f, 0.36f, 0.31f, 0.55f, 0.1f, Smooth }, kTile = { 0.62f, 0.66f, 0.66f, 0.5f, 0.0f, Smooth }, kOrange = { 0.80f, 0.32f, 0.05f, 0.6f, 0.0f, Cloth, 0.72f, 0.26f, 0.04f, 0.3f }, kApple = { 0.50f, 0.09f, 0.07f, 0.5f, 0.0f, Cloth, 0.46f, 0.20f, 0.08f, 0.3f }, kDome = { 0.50f, 0.335f, 0.115f, 0.40f, 0.45f, Sheet, 0.30f, 0.19f, 0.08f, 1.4f }, kBrownCloth = { 0.41f, 0.265f, 0.135f, 0.95f, 0.0f, Cloth, 0.32f, 0.20f, 0.10f, 0.6f }, kLemon = { 0.78f, 0.55f, 0.12f, 0.6f, 0.0f, Cloth, 0.72f, 0.46f, 0.10f, 0.3f };

// Small lozenges in a row round a plan, their middle at height z.
void studs(Builder &b, const Line &plan, float z, float size, float step, Tint tint)
{
	const std::vector<Stamp> was = b.stamps;
	b.tint = tint;
	for (size_t i = 0; i < plan.size(); ++i)
	{
		const P2 p = plan[i], q = plan[(i + 1u) % plan.size()];
		const V3 d = { q.x - p.x, q.y - p.y, 0.0f }, right = unit(d);
		const float length = std::sqrt(dot(d, d));
		const int n = std::max(static_cast<int>(length / step), 1);
		b.stamps.clear();
		for (int k = 0; k < n; ++k)
			b.stamps.push_back({ b.part, b.turnedTo(d * (static_cast<float>(k) / static_cast<float>(n))) });
		b.plaque(V3{ p.x, p.y, z } + d * (0.5f / static_cast<float>(n)), right, kUp, { { -size, 0.0f }, { 0.0f, -size }, { size, 0.0f }, { 0.0f, size } }, 0.2f);
	}
	b.stamps = was;
}
// A band standing out from walls all round, from z0 to z1.
void course(Builder &b, const Line &plan, float z0, float z1, float out, Tint tint)
{
	b.tint = tint;
	b.loft({ flat(grown(plan, -0.1f), z0 - 0.5f), flat(grown(plan, out), z0), flat(grown(plan, out), z1), flat(grown(plan, -0.1f), z1 + 0.35f) }, false, false);
}
// The same along one wall only: from and to at its lower edge, seen from outside from left to right.
void strip(Builder &b, V3 from, V3 to, float h, Tint tint = kTeam)
{
	b.tint = tint;
	b.plaque((from + to) * 0.5f + kUp * (h * 0.5f), to - from, kUp, std::sqrt(dot(to - from, to - from)), h, 0.45f, 0.08f);
}
// A wall with a way through it, from its foot at 0.2 to top. at: the middle of the opening, on the
// outer face; left, reach: how far the wall goes on either side; arch: the opening's head from the
// left jamb to the right one. In pieces that are nowhere hollow, as the shade is worked out for those.
void gatedWall(Builder &b, V3 at, V3 right, float left, float reach, float top, float thick, const Line &arch, Tint clay = kAdobe)
{
	const V3 out = unit(cross(right, kUp)), r = unit(right);
	const float low = 0.2f;
	auto p = [&](float x, float z, float deep) { return at + r * x + kUp * z - out * deep; };
	b.tint = clay;
	++b.shape;
	for (float deep : { 0.0f, thick })
	{
		if (deep > 0.0f)
			b.tint = kGloom;
		auto quad = [&](V3 q0, V3 q1, V3 q2, V3 q3) { if (deep > 0.0f) b.face({ q3, q2, q1, q0 }); else b.face({ q0, q1, q2, q3 }); };
		quad(p(-left, low, deep), p(arch.front().x, low, deep), p(arch.front().x, top, deep), p(-left, top, deep));
		quad(p(arch.back().x, low, deep), p(reach, low, deep), p(reach, top, deep), p(arch.back().x, top, deep));
		for (size_t i = 0; i + 1u < arch.size(); ++i)
			quad(p(arch[i].x, arch[i].y, deep), p(arch[i + 1u].x, arch[i + 1u].y, deep), p(arch[i + 1u].x, top, deep), p(arch[i].x, top, deep));
	}
	b.tint = clay; // its ends, and the inside of the opening
	const float x0 = arch.front().x, x1 = arch.back().x;
	b.face({ p(-left, low, thick), p(-left, low, 0.0f), p(-left, top, 0.0f), p(-left, top, thick) });
	b.face({ p(reach, low, 0.0f), p(reach, low, thick), p(reach, top, thick), p(reach, top, 0.0f) });
	b.face({ p(x0, low, 0.0f), p(x0, low, thick), p(x0, arch.front().y, thick), p(x0, arch.front().y, 0.0f) });
	b.face({ p(x1, low, thick), p(x1, low, 0.0f), p(x1, arch.back().y, 0.0f), p(x1, arch.back().y, thick) });
	for (size_t i = 0; i + 1u < arch.size(); ++i)
		b.face({ p(arch[i].x, arch[i].y, 0.0f), p(arch[i].x, arch[i].y, thick), p(arch[i + 1u].x, arch[i + 1u].y, thick), p(arch[i + 1u].x, arch[i + 1u].y, 0.0f) });
}
// The gloom inside a hall one can look into: its floor and three walls. from, to: its corners.
void gloom(Builder &b, V3 from, V3 to)
{
	b.tint = kGloom;
	b.box(from.x, to.x, from.y, to.y, from.z, from.z + 0.2f);
	const V3 m = (from + to) * 0.5f;
	b.plaque({ from.x, m.y, m.z }, kOnFront, kUp, to.y - from.y, to.z - from.z, 0.1f);
	b.plaque({ m.x, to.y, m.z }, kFore, kUp, to.x - from.x, to.z - from.z, 0.1f);
	b.plaque({ m.x, from.y, m.z }, kOnLeft, kUp, to.x - from.x, to.z - from.z, 0.1f);
}
// A cooler of dented grey metal on a roof.
void airUnit(Builder &b, float x0, float x1, float y0, float y1, float z, float h)
{
	const Tint grey = { 0.40f, 0.41f, 0.42f, 0.5f, 0.3f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.35f };
	const float x = (x0 + x1) * 0.5f, y = (y0 + y1) * 0.5f, m = z + h * 0.55f;
	b.tint = kOldIron;
	b.box(x0 + 0.4f, x1 - 0.4f, y0 + 0.4f, y1 - 0.4f, z - 0.2f, z + 0.5f);
	b.tint = grey;
	b.box(x0, x1, y0, y1, z + 0.4f, z + h, 0.25f);
	b.louvre({ x1, y, m }, kOnFront, kUp, (y1 - y0) * 0.76f, h * 0.55f, 4, 0.2f);
	b.louvre({ x0, y, m }, kOnBack, kUp, (y1 - y0) * 0.76f, h * 0.55f, 4, 0.2f);
	b.louvre({ x, y1, m }, kOnLeft, kUp, (x1 - x0) * 0.76f, h * 0.55f, 4, 0.2f);
	b.louvre({ x, y0, m }, kFore, kUp, (x1 - x0) * 0.76f, h * 0.55f, 4, 0.2f);
	b.louvre({ x + (x1 - x0) * 0.16f, y, z + h }, kFore, kLeft, (x1 - x0) * 0.5f, (y1 - y0) * 0.74f, 5, 0.22f);
}
// What closes a hall above: a parapet, a flat roof sunk behind it (in pieces, if the plan is hollow).
void parapet(Builder &b, const Line &plan, float z0, float z1, const std::vector<Line> &floors, float floor, Tint clay = kAdobe)
{
	b.tint = clay;
	b.loft({ flat(plan, z0), flat(plan, z1 - 0.4f), flat(grown(plan, -0.4f), z1), flat(grown(plan, -1.2f), z1), flat(grown(plan, -1.5f), z1 - 0.4f), flat(grown(plan, -1.5f), floor - 0.2f) }, false, false);
	b.tint = kTar;
	++b.shape;
	for (const Line &l : floors)
		b.face(flat(l, floor));
}
// The great domes: a drum with six sides and a studded frieze, a broad ring in the team's colour,
// the gilt dome growing round as it rises, a white collar and an iron spike. r: to a side of the drum.
void bandedDome(Builder &b, float x, float y, float r, float z, float drum, float tall, float spike, float turn = 0.0f)
{
	const Line six = around(x, y, r, 6, turn);
	b.tint = kAdobeDark;
	b.tint.blotch = 0.0f;
	b.loft({ flat(grown(six, r * 0.03f), z), flat(six, z + drum * 0.2f), flat(six, z + drum) }, false);
	const float h = std::min(drum * 0.3f, 1.9f), low = z + drum - h - 0.35f;
	course(b, six, low, low + h, 0.3f, kDarkWood);
	Tint stud = kGilt;
	stud.kind = Bare;
	studs(b, grown(six, 0.3f), low + h * 0.5f, h * 0.36f, h * 1.25f, stud);
	const float wide = r * 0.09f, band = r * 0.13f;
	b.tint = kTeam;
	b.loft({ flat(grown(six, 0.1f), z + drum - 0.4f), flat(grown(six, wide), z + drum), flat(grown(six, wide * 1.08f), z + drum + band), flat(grown(six, wide * 0.3f), z + drum + band + 0.15f) }, false, false);
	const float foot = z + drum + band * 0.6f, rise = z + tall - foot;
	b.tint = kDarkWood; // the ledge it stands on
	++b.shape;
	b.face(flat(grown(six, wide * 0.6f), foot));
	const float up[8] = { 0.0f, 0.08f, 0.30f, 0.52f, 0.71f, 0.86f, 0.96f, 1.0f }, out[8] = { 1.0f, 1.03f, 0.98f, 0.84f, 0.63f, 0.39f, 0.19f, 0.12f };
	std::vector<Ring> rings;
	for (int i = 0; i < 8; ++i)
		rings.push_back(flat(around(x, y, r * 1.04f * out[i], 12, turn), foot + rise * up[i]));
	b.tint = kDome;
	b.plates = 0.8f;
	b.skin(rings, false, true, 0.35f);
	b.plates = 1.25f;
	b.tint = { 0.47f, 0.31f, 0.09f, 0.42f, 0.5f };
	for (size_t i = 0; i < 12u; ++i)
		for (size_t k = 1; k < ((i & 1u) ? 6u : 4u); ++k)
			bar(b, rings[k][i], rings[k + 1u][i], (i & 1u) ? r * 0.02f : r * 0.011f);
	const float top = foot + rise;
	b.tint = kChalk;
	b.turned({ x, y, top - 0.3f }, { x, y, top + r * 0.12f }, { { 0.0f, r * 0.17f }, { 0.4f, r * 0.18f }, { 0.7f, r * 0.12f }, { 1.0f, r * 0.10f } }, 8);
	b.tint = { 0.13f, 0.15f, 0.19f, 0.4f, 0.6f };
	b.turned({ x, y, top + r * 0.1f }, { x, y, top + spike }, { { 0.0f, r * 0.13f }, { 0.12f, r * 0.085f }, { 0.2f, r * 0.11f }, { 0.28f, r * 0.06f }, { 1.0f, 0.06f } }, 8);
}
// Boards nailed across an opening, w by h, at its middle.
void boarded(Builder &b, V3 at, V3 right, float w, float h)
{
	const V3 out = unit(cross(right, kUp)), r = unit(right);
	b.tint = kOldWood;
	const float slope[3] = { 0.22f, -0.30f, 0.10f };
	for (int i = 0; i < 3; ++i)
	{
		const V3 along = unit(r + kUp * slope[i]), across = unit(kUp - r * slope[i]);
		b.plaque(at + out * (0.1f + 0.3f * static_cast<float>(i)) + kUp * (h * (0.30f - 0.30f * static_cast<float>(i))), along, across, w + 2.6f, std::min(h * 0.17f, 1.7f), 0.3f, 0.06f);
	}
}
// A dark way in with a frame of timber; at: the middle of its foot.
void mouth(Builder &b, V3 at, V3 right, float w, float h)
{
	const V3 out = unit(cross(right, kUp)), r = unit(right);
	b.tint = kBore;
	b.plaque(at + kUp * (h * 0.5f), right, kUp, w, h, 0.12f);
	b.tint = kOldWood;
	for (float s : { -1.0f, 1.0f })
		b.plaque(at + r * (s * (w * 0.5f + 0.3f)) + kUp * (h * 0.5f), right, kUp, 1.0f, h, 0.5f, 0.1f);
	b.plaque(at + kUp * (h + 0.45f) + out * 0.02f, right, kUp, w + 3.2f, 1.1f, 0.7f, 0.12f);
}
// A tall pointed window with a lattice of wood.
void lancet(Builder &b, V3 at, V3 right, float w, float h, bool planks)
{
	const V3 out = unit(cross(right, kUp));
	auto shape = [&](float g) { return Line{ { -w * 0.5f - g, -h * 0.5f - g }, { w * 0.5f + g, -h * 0.5f - g }, { w * 0.5f + g, h * 0.28f }, { w * 0.3f + g * 0.6f, h * 0.41f }, { 0.0f, h * 0.5f + g * 1.4f }, { -w * 0.3f - g * 0.6f, h * 0.41f }, { -w * 0.5f - g, h * 0.28f } }; };
	b.tint = kMudBrick;
	b.plaque(at, right, kUp, shape(0.6f), 0.35f, 0.1f);
	b.tint = kBore;
	b.plaque(at + out * 0.33f, right, kUp, shape(0.0f), 0.05f);
	lit(b, at + out * 0.36f - kUp * (h * 0.1f), right, kUp, w * 0.9f, h * 0.74f);
	b.tint = { 0.40f, 0.18f, 0.09f, 0.85f, 0.0f, Wood };
	b.plaque(at + out * 0.36f - kUp * (h * 0.02f), right, kUp, 0.22f, h * 0.94f, 0.16f);
	for (float z : { -0.32f, -0.12f, 0.08f, 0.26f })
		b.plaque(at + out * 0.36f + kUp * (h * z), right, kUp, w, 0.22f, 0.16f);
	if (planks)
		boarded(b, at + out * 0.3f, right, w + 0.6f, h * 0.7f);
}
// A chest as tall as a man: boards, a frame round every side, a brace across it.
void chest(Builder &b, V3 at, float w, float d, float h, float turn, Tint wood)
{
	b.aim(at, 0.0f, turn);
	b.tint = wood;
	b.box(-w * 0.5f, w * 0.5f, -d * 0.5f, d * 0.5f, 0.0f, h);
	wood.r *= 0.66f; wood.g *= 0.66f; wood.b *= 0.66f;
	b.tint = wood;
	auto side = [&](V3 o, V3 right, V3 up, float l, float t) {
		const float e = std::min(std::min(w, d), h) * 0.11f;
		for (float s : { -1.0f, 1.0f })
		{
			b.plaque(o + right * (s * (l - e) * 0.5f), right, up, e, t, 0.24f);
			b.plaque(o + up * (s * (t - e) * 0.5f), right, up, l - e * 2.0f, e, 0.22f);
		}
		b.plaque(o, right, up, { { -l * 0.5f + e, -t * 0.5f + e }, { -l * 0.5f + e * 2.2f, -t * 0.5f + e }, { l * 0.5f - e, t * 0.5f - e }, { l * 0.5f - e * 2.2f, t * 0.5f - e } }, 0.16f);
	};
	side({ w * 0.5f, 0.0f, h * 0.5f }, kOnFront, kUp, d, h);
	side({ -w * 0.5f, 0.0f, h * 0.5f }, kOnBack, kUp, d, h);
	side({ 0.0f, d * 0.5f, h * 0.5f }, kOnLeft, kUp, w, h);
	side({ 0.0f, -d * 0.5f, h * 0.5f }, kFore, kUp, w, h);
	side({ 0.0f, 0.0f, h }, kFore, kLeft, w, d);
	b.level();
}
// Fruit heaped in a tray that leans forwards.
void fruit(Builder &b, V3 at, float lean, float turn, Tint skin, float w = 5.2f, float d = 4.0f)
{
	b.aim(at, lean, turn);
	b.tint = kGreenWood;
	b.box(-d * 0.5f, d * 0.5f, -w * 0.5f, w * 0.5f, 0.0f, 1.3f);
	for (float s : { -1.0f, 1.0f })
	{
		b.box(s * d * 0.5f - 0.2f, s * d * 0.5f + 0.2f, -w * 0.5f - 0.2f, w * 0.5f + 0.2f, 0.1f, 1.9f);
		b.box(-d * 0.5f, d * 0.5f, s * w * 0.5f - 0.2f, s * w * 0.5f + 0.2f, 0.1f, 1.9f);
	}
	const std::vector<Stamp> was = b.stamps;
	b.stamps.clear();
	for (int i = 0; i < 3; ++i)
		for (int k = 0; k < 4; ++k)
			b.stamps.push_back({ b.part, b.turnedTo({ (d - 0.9f) * (static_cast<float>(i) - 1.0f) / 3.0f, (w - 0.9f) * (static_cast<float>(k) - 1.5f) / 4.0f + ((i & 1) ? 0.2f : -0.1f), (i + k) % 2 ? 0.0f : 0.35f }) });
	b.tint = skin;
	b.turned({ 0.0f, 0.0f, 0.9f }, { 0.0f, 0.0f, 2.4f }, { { 0.3f, 0.6f }, { 0.6f, 0.74f }, { 0.88f, 0.45f }, { 1.0f, 0.0f } }, 6, false);
	b.stamps = was;
	b.level();
}
// Rifles leaning in a rack, so many side by side along y before it is turned.
void rifles(Builder &b, V3 at, float turn, int n)
{
	b.aim(at, 0.0f, turn);
	const float half = static_cast<float>(n) * 0.8f;
	b.tint = kOldWood;
	for (float s : { -1.0f, 1.0f })
	{
		bar(b, { -1.4f, s * (half + 0.4f), 0.0f }, { 0.0f, s * (half + 0.4f), 5.6f }, 0.3f);
		bar(b, { 1.6f, s * (half + 0.4f), 0.0f }, { 0.0f, s * (half + 0.4f), 5.6f }, 0.3f);
	}
	bar(b, { 0.3f, -half - 0.8f, 5.0f }, { 0.3f, half + 0.8f, 5.0f }, 0.28f);
	bar(b, { 1.4f, -half - 0.4f, 1.0f }, { 1.4f, half + 0.4f, 1.0f }, 0.28f);
	const std::vector<Stamp> was = b.stamps;
	b.stamps.clear();
	for (int i = 0; i < n; ++i)
		b.stamps.push_back({ b.part, b.turnedTo({ 0.0f, 1.6f * static_cast<float>(i) - half + 0.8f, 0.0f }) });
	b.tint = { 0.30f, 0.15f, 0.07f, 0.6f, 0.0f, Smooth };
	b.slab({ { 2.3f, 0.3f }, { 3.2f, 0.5f }, { 2.3f, 2.8f }, { 1.8f, 2.6f } }, -0.24f, 0.24f);
	b.tint = kGunmetal;
	b.slab({ { 1.7f, 2.4f }, { 2.4f, 2.6f }, { 1.7f, 4.6f }, { 1.2f, 4.4f } }, -0.3f, 0.3f);
	b.slab({ { 2.1f, 3.4f }, { 3.2f, 3.0f }, { 3.3f, 3.6f }, { 2.0f, 4.1f } }, -0.2f, 0.2f); // magazine
	bar(b, { 1.5f, 0.0f, 4.4f }, { 0.4f, 0.0f, 7.6f }, 0.17f);
	b.stamps = was;
	b.level();
}
// The well: a ring of brick, water, a bucket on a gallows. joint: what the game moves the water with.
void well(Builder &b, float x, float y, float g, const char *joint)
{
	const Line ring = around(x, y, 3.6f, 6, 30.0f), rim = around(x, y, 4.1f, 6, 30.0f), hole = around(x, y, 2.8f, 6, 30.0f);
	b.tint = kMudBrick;
	b.loft({ flat(around(x, y, 3.9f, 6, 30.0f), g - 0.2f), flat(ring, 4.4f) }, false, false);
	b.tint = { 0.52f, 0.22f, 0.12f, 0.85f, 0.0f, Brick, 0.75f, 0.60f, 0.40f };
	b.loft({ flat(rim, 4.2f), flat(rim, 5.0f), flat(hole, 5.0f), flat(hole, 2.6f) }, true, false);
	{
		const Aside aside(b);
		if (joint != nullptr)
			b.on(joint, joint);
		b.tint = { 0.06f, 0.16f, 0.24f, 0.08f };
		++b.shape;
		b.face(flat(around(x, y, 2.85f, 6, 30.0f), 3.4f));
	}
	b.tint = kPole;
	b.box(x - 4.9f, x - 4.0f, y - 1.2f, y - 0.3f, g, 9.6f);
	b.box(x - 5.1f, x + 0.5f, y - 1.1f, y - 0.4f, 9.0f, 9.7f);
	bar(b, { x - 0.1f, y - 0.7f, 9.0f }, { x - 0.1f, y - 0.7f, 5.6f }, 0.08f);
	b.tint = kOldIron;
	b.turned({ x - 0.1f, y - 0.7f, 4.4f }, { x - 0.1f, y - 0.7f, 5.8f }, { { 0.0f, 0.5f }, { 1.0f, 0.7f } }, 8);
}
// Two crosses of planks with a beam between them and wire on it, to close a way. joint: the game's own for it.
void barricade(Builder &b, V3 at, float turn, float length, const char *joint)
{
	const Aside aside(b);
	b.on(joint, joint);
	b.aim(at, 0.0f, turn);
	b.tint = { 0.42f, 0.34f, 0.24f, 0.9f, 0.0f, Wood };
	const V3 step = { 0.0f, length, 0.0f };
	b.stamps = { { b.part }, { b.part, b.turnedTo(step) } };
	const float y = -length * 0.5f;
	b.slab({ { -2.9f, 0.0f }, { -1.7f, 0.0f }, { 2.9f, 6.9f }, { 1.7f, 6.9f } }, y - 0.35f, y + 0.35f);
	b.slab({ { 2.9f, 0.0f }, { -1.7f, 6.9f }, { -2.9f, 6.9f }, { 1.7f, 0.0f } }, y + 0.36f, y + 1.06f);
	b.use(b.tint);
	b.rod({ 0.0f, y - 1.6f, 3.9f }, { 0.0f, -y + 1.9f, 3.9f }, 0.5f);
	b.mesh({ 0.0f, y, 2.4f }, { 0.0f, -y, 2.4f }, 4.2f, true);
}
// Sackcloth stretched between four posts, in four lengths along y, each on its joint; it hangs down in the middle.
void canopy(Builder &b, const char *const joint[4], float x0, float x1, const float y[5], const float z[5], float sag)
{
	const Aside aside(b);
	for (int i = 0; i < 4; ++i)
	{
		b.on(joint[i], joint[i]);
		b.tint = kBrownCloth;
		std::vector<Ring> rings;
		for (int k = 0; k <= 4; ++k)
		{
			const float t = static_cast<float>(k) / 4.0f, x = x0 + (x1 - x0) * t, down = sag * 4.0f * t * (1.0f - t);
			auto lower = [&](int j) { return z[j] - down * (j == 0 || j == 4 ? 0.55f : 1.0f); };
			rings.push_back({ { x, y[i], lower(i) }, { x, y[i + 1], lower(i + 1) }, { x, y[i + 1], lower(i + 1) + 0.28f }, { x, y[i], lower(i) + 0.28f } });
		}
		b.block(rings);
	}
}
// A flag of the team's on a pole, its cloth in three lengths on the game's joints. at: where they begin and the last ends.
void pennant(Builder &b, V3 pole, float top, const char *const joint[3], const V3 at[4], float h)
{
	b.tint = kChalk;
	b.turned(pole, { pole.x, pole.y, top }, { { 0.0f, 0.45f }, { 0.97f, 0.32f }, { 0.97f, 0.6f }, { 1.0f, 0.3f } }, 8);
	const Aside aside(b);
	for (int i = 0; i < 3; ++i)
	{
		b.on(joint[i], joint[i]);
		b.tint = kTeam;
		auto edge = [&](V3 p) { return Ring{ { p.x, p.y - 0.12f, p.z }, { p.x, p.y + 0.12f, p.z }, { p.x, p.y + 0.12f, p.z + h }, { p.x, p.y - 0.12f, p.z + h } }; };
		b.block({ edge(at[i]), edge(at[i + 1]) });
	}
}
// The GLA's sign printed on cloth that hangs in three lengths, each on its joint: cut where they
// meet. way: the cloth's middle; across: its other direction; at: how far along the sign's middle
// is; lies: how the sign's right and up run along and across; out: the side it is seen from.
void printed(Builder &b, const V3 way[4], V3 across, const char *const joint[3], float at, float r, const float lies[4], V3 out, float lift, Tint paint)
{
	std::vector<Part> none;
	std::vector<Poly> sign;
	Builder draft{ none };
	draft.metre = 1.0f;
	draft.polys = &sign;
	draft.on("SIGN");
	crest(draft, { 0.0f, 0.0f, 0.0f }, kFore, kLeft, r);
	const Aside aside(b);
	across = unit(across);
	float from = 0.0f;
	for (int i = 0; i < 3; ++i)
	{
		const V3 d = way[i + 1] - way[i], along = unit(d);
		const float to = from + std::sqrt(dot(d, d));
		const V3 n = unit(cross(along, across)), face = dot(n, out) < 0.0f ? n * -1.0f : n;
		if (joint != nullptr)
			b.on(joint[i], joint[i]);
		b.tint = paint;
		++b.shape;
		for (const Poly &p : sign)
		{
			Line l;
			for (V3 c : p.at)
				l.push_back({ at + c.x * lies[0] + c.y * lies[1], c.x * lies[2] + c.y * lies[3] });
			for (int end = 0; end < 2 && !l.empty(); ++end)
			{
				auto inside = [&](P2 q) { return end ? to - q.x : q.x - from; };
				Line cut;
				for (size_t k = 0; k < l.size(); ++k)
				{
					const P2 a = l[k], c = l[(k + 1u) % l.size()];
					const float u = inside(a), v = inside(c);
					if (u >= 0.0f)
						cut.push_back(a);
					if ((u > 0.0f && v < 0.0f) || (u < 0.0f && v > 0.0f))
						cut.push_back({ a.x + (c.x - a.x) * u / (u - v), a.y + (c.y - a.y) * u / (u - v) });
				}
				l = cut;
			}
			if (l.size() < 3u)
				continue;
			Ring ring;
			for (P2 q : l)
				ring.push_back(way[i] + along * (q.x - from) + across * q.y + face * lift);
			if (dot(cross(ring[1] - ring[0], ring[2] - ring[0]), face) < 0.0f)
				std::reverse(ring.begin(), ring.end());
			b.face(ring);
		}
		from = to;
	}
}
// Sackcloth with the GLA's sign on it, from a wall out over two poles, in three lengths.
void signedCloth(Builder &b, const V3 way[4], V3 right, float w, const char *const joint[3], float ground, float at, float r)
{
	right = unit(right);
	{
		const Aside aside(b);
		for (int i = 0; i < 3; ++i)
		{
			b.on(joint[i], joint[i]);
			const V3 d = way[i + 1] - way[i], c = cross(right, d), n = unit(c) * (c.z < 0.0f ? -1.0f : 1.0f), half = right * (w * 0.5f);
			b.tint = kSackcloth;
			b.block({ { way[i] - half, way[i] + half, way[i] + half - n * 0.25f, way[i] - half - n * 0.25f }, { way[i + 1] - half, way[i + 1] + half, way[i + 1] + half - n * 0.25f, way[i + 1] - half - n * 0.25f } });
			if (i == 2)
			{
				b.tint = { 0.40f, 0.21f, 0.09f, 0.95f, 0.0f, Cloth, 0.34f, 0.18f, 0.08f, 0.4f };
				b.block({ { way[3] - half - unit(d) * 0.9f + n * 0.12f, way[3] + half - unit(d) * 0.9f + n * 0.12f, way[3] + half - unit(d) * 0.9f - n * 0.36f, way[3] - half - unit(d) * 0.9f - n * 0.36f }, { way[3] - half + n * 0.12f, way[3] + half + n * 0.12f, way[3] + half - n * 0.36f, way[3] - half - n * 0.36f } });
			}
		}
	}
	const float lies[4] = { 0.0f, -1.0f, 1.0f, 0.0f };
	printed(b, way, right, joint, at, r, lies, kUp, 0.08f, { 0.80f, 0.72f, 0.52f, 0.95f, 0.0f, Smooth });
	b.tint = kPole;
	for (float s : { -0.45f, 0.45f })
	{
		const V3 p = mix3(way[2], way[3], 0.6f) + right * (w * s);
		b.turned({ p.x, p.y, ground }, p - kUp * 0.1f, { { 0.0f, 0.6f }, { 1.0f, 0.5f } }, 6);
	}
	bar(b, mix3(way[2], way[3], 0.6f) - right * (w * 0.48f) - kUp * 0.4f, mix3(way[2], way[3], 0.6f) + right * (w * 0.48f) - kUp * 0.4f, 0.3f);
}
// A painted board over a door: a frame, the sign, a few strokes of a brush.
void board(Builder &b, V3 at, V3 right, float w, float h)
{
	const V3 out = unit(cross(right, kUp)), r = unit(right);
	b.tint = kDarkWood;
	b.plaque(at, right, kUp, w, h, 0.7f, 0.12f);
	b.plaque(at, right * -1.0f, kUp, w, h, 0.06f); // its back
	b.tint = kChalk;
	b.plaque(at + out * 0.66f, right, kUp, w - 1.2f, h - 1.1f, 0.1f);
	crest(b, at + out * 0.74f - r * (w * 0.5f - h * 0.55f), right, kUp, h * 0.32f);
	b.tint = kCrestBrown;
	b.tint.kind = Smooth;
	const float x = -w * 0.5f + h * 1.15f, run = w - h * 1.15f - 1.2f;
	b.plaque(at + out * 0.75f + r * (x + run * 0.5f) + kUp * (h * 0.14f), right, kUp, { { -run * 0.5f, -0.25f }, { run * 0.5f, -0.1f }, { run * 0.5f, 0.3f }, { run * 0.1f, 0.2f }, { -run * 0.5f, 0.35f } }, 0.06f);
	b.plaque(at + out * 0.75f + r * (x + run * 0.42f) - kUp * (h * 0.18f), right, kUp, { { -run * 0.42f, -0.2f }, { run * 0.42f, -0.25f }, { run * 0.42f, 0.1f }, { -run * 0.42f, 0.25f } }, 0.06f);
}
// A chimney of plastered brick with a slate on it.
void chimney(Builder &b, float x, float y, float z0, float z1, float w, float turn = 0.0f)
{
	b.aim({ x, y, 0.0f }, 0.0f, turn);
	b.tint = kStainedWall;
	b.box(-w * 0.5f, w * 0.5f, -w * 0.5f, w * 0.5f, z0, z1 - 0.9f, 0.12f);
	b.tint = kBore;
	b.box(-w * 0.36f, w * 0.36f, -w * 0.36f, w * 0.36f, z1 - 0.9f, z1 - 0.4f);
	b.tint = kOldIron;
	b.box(-w * 0.6f, w * 0.6f, -w * 0.6f, w * 0.6f, z1 - 0.4f, z1, 0.1f);
	b.level();
}

void barracks(Builder &b, bool fortified)
{
	beginGLA(b);
	b.gives(-12.0f, -2.0f, 15.0f);
	b.gives(-24.0f, 34.0f, 13.0f);
	b.gives(24.0f, -30.0f, 12.0f);
	const float g = 0.6f;
	b.tint = kPaving;
	b.plate(rect(-35.0f, 34.5f, -41.5f, 41.8f), 0.0f, g, 0.15f);
	b.tint = kBeaten;
	b.plate({ { 6.0f, -9.0f }, { 36.4f, -7.4f }, { 36.4f, 7.4f }, { 4.0f, 11.0f } }, g - 0.2f, g + 0.12f, 0.1f);
	crest(b, { 17.0f, 1.8f, g + 0.1f }, kRight, kFore, 13.0f);
	yardWall(b, { { 34.6f, 8.6f }, { 34.6f, 42.0f }, { -35.2f, 42.0f }, { -35.2f, -41.8f }, { 34.6f, -41.8f }, { 34.6f, -8.6f } });
	ringedPost(b, 35.4f, 8.8f, 0.0f, 16.0f, 2.2f);
	ringedPost(b, 35.4f, -8.8f, 0.0f, 16.0f, 2.2f);

	// The hall: a cross of rooms under one roof, the dome on it.
	const Line plan = { { -34.0f, 13.2f }, { -34.0f, -13.6f }, { -25.2f, -13.6f }, { -25.2f, -14.6f }, { -14.2f, -14.6f }, { -14.2f, -13.0f }, { -2.4f, -13.0f }, { -2.4f, 12.2f } };
	housed(b, plan, g, 19.4f);
	housed(b, rect(-25.2f, -15.6f, 11.0f, 25.0f), g, 18.0f);
	dome(b, -13.6f, 0.0f, 8.0f, 17.6f, 6.4f, 13.4f, 6, 6.4f);
	archway(b, { -2.4f, 0.0f, g }, kOnFront, 7.6f, 11.6f);
	slots(b, { -2.4f, 8.4f, 9.6f }, kOnFront, { 0.0f, -17.0f, 0.0f }, 2, 1.7f, 4.2f, fortified);
	slots(b, { -34.0f, 6.0f, 9.6f }, kOnBack, { 0.0f, -12.0f, 0.0f }, 2, 1.7f, 4.2f, fortified);
	slots(b, { -29.6f, -13.6f, 9.6f }, kFore, { 21.2f, 0.0f, 0.0f }, 2, 1.7f, 4.2f, fortified);
	slot(b, { -20.4f, 25.0f, 9.0f }, kOnLeft, 1.7f, 4.2f, fortified);
	{
		static const char *const one[3] = { "TARP01", "TARP02", "TARP03" }, *const two[3] = { "TARP04", "TARP05", "TARP06" };
		const V3 a[4] = { { -15.2f, 19.0f, 16.4f }, { -7.6f, 19.0f, 11.6f }, { -3.8f, 19.0f, 10.4f }, { -0.6f, 19.0f, 10.1f } }, c[4] = { { 23.2f, -20.8f, 11.5f }, { 23.2f, -17.1f, 9.3f }, { 23.2f, -14.8f, 8.6f }, { 23.2f, -12.5f, 8.4f } };
		awning(b, a, kLeft, 10.8f, one, g);
		awning(b, c, kFore, 13.6f, two, g);
	}
	// A house with a roof of tiles, at the back on the left.
	adobe(b, rect(-35.0f, -9.6f, 29.8f, 42.0f), g, 14.8f);
	leanTo(b, { -22.3f, 42.6f, 14.7f }, { -22.3f, 29.2f, 15.8f }, kFore, 26.4f);
	slot(b, { -15.0f, 29.8f, 9.0f }, kFore, 1.6f, 3.8f, fortified);
	slot(b, { -9.6f, 36.0f, 9.0f }, kOnFront, 1.6f, 3.8f, fortified);
	b.tint = kStainedWall;
	b.box(-32.6f, -30.6f, 37.6f, 39.6f, 14.8f, 19.0f, 0.15f);
	b.tint = kOldIron;
	b.box(-33.0f, -30.2f, 37.2f, 40.0f, 19.0f, 19.4f, 0.1f);
	// Another by the gate, a room upstairs.
	adobe(b, rect(15.4f, 30.2f, -39.4f, -21.0f), g, 12.4f);
	leanTo(b, { 14.8f, -30.2f, 12.2f }, { 30.8f, -30.2f, 13.4f }, kLeft, 19.2f);
	adobe(b, rect(17.6f, 28.4f, -29.2f, -22.6f), 12.6f, 16.4f);
	leanTo(b, { 23.0f, -21.8f, 16.2f }, { 23.0f, -30.0f, 17.4f }, kFore, 12.2f, kRustyTin, 0.4f);
	b.tint = kOldWood;
	b.plaque({ 20.0f, -21.0f, 4.6f }, kOnLeft, kUp, 3.6f, 7.6f, 0.4f, 0.1f);
	slots(b, { 26.4f, -21.0f, 7.0f }, kOnLeft, { 0.0f, 0.0f, 0.0f }, 1, 1.4f, 3.0f, fortified);
	slots(b, { 15.2f, -26.0f, 7.0f }, kOnBack, { 0.0f, -8.4f, 0.0f }, 2, 1.4f, 3.0f, fortified);
	slots(b, { 30.4f, -26.0f, 7.0f }, kOnFront, { 0.0f, -8.4f, 0.0f }, 2, 1.4f, 3.0f, fortified);
	// An open shed under rusty iron.
	adobe(b, rect(-33.6f, -7.6f, -41.2f, -39.4f), g, 14.0f, kAdobeDark);
	adobe(b, rect(-33.6f, -32.0f, -41.2f, -30.6f), g, 13.0f, kAdobeDark);
	b.tint = kPole;
	for (float x : { -8.4f, -20.0f })
		b.turned({ x, -31.0f, g }, { x, -31.0f, 13.2f }, { { 0.0f, 0.6f }, { 1.0f, 0.5f } }, 6);
	leanTo(b, { -20.4f, -29.6f, 12.9f }, { -20.4f, -41.6f, 15.0f }, kFore, 27.4f, kRustyTin, 0.4f);
	b.tint = kOldWood; // benches and racks in it
	b.box(-18.0f, -10.8f, -31.6f, -28.8f, 3.6f, 4.3f, 0.1f);
	b.box(-28.2f, -21.0f, -31.2f, -28.4f, 3.6f, 4.3f, 0.1f);
	for (float x : { -17.4f, -11.4f, -27.6f, -21.6f })
		b.box(x - 0.35f, x + 0.35f, -31.0f, -29.2f, g, 3.7f);
	crate(b, { -12.0f, -36.0f, g }, 5.0f, 4.0f, 3.4f, 8.0f, kOldWood);
	drum(b, { -28.0f, -36.6f, g }, { 0.40f, 0.20f, 0.12f, 0.6f, 0.1f, Smooth });
	drum(b, { -24.4f, -36.0f, g }, { 0.20f, 0.27f, 0.30f, 0.6f, 0.1f, Smooth });
	// The tent by the gate, its cloth in the wind.
	b.tint = kPole;
	{
		static const char *const name[4] = { "POLE02", "POLE03", "POLE04", "POLE05" }, *const cloth[4] = { "FLOWTARP01", "FLOWTARP02", "FLOWTARP03", "FLOWTARP04" };
		const P2 at[4] = { { 16.6f, 36.8f }, { 30.1f, 37.0f }, { 16.6f, 22.9f }, { 30.1f, 23.2f } };
		const Aside aside(b);
		for (int i = 0; i < 4; ++i)
		{
			b.on(name[i], name[i]);
			b.tint = kPole;
			b.turned({ at[i].x, at[i].y, g }, { at[i].x, at[i].y, 16.2f }, { { 0.0f, 0.8f }, { 1.0f, 0.62f } }, 6);
		}
		const float y[5] = { 21.8f, 25.9f, 30.2f, 34.2f, 38.4f }, z[5] = { 16.4f, 17.6f, 17.2f, 16.6f, 15.8f };
		for (int i = 0; i < 4; ++i)
		{
			b.on(cloth[i], cloth[i]);
			b.tint = kSackcloth;
			b.block({ { { 14.8f, y[i], z[i] }, { 32.4f, y[i], z[i] + 0.4f }, { 32.4f, y[i], z[i] + 0.65f }, { 14.8f, y[i], z[i] + 0.25f } }, { { 14.8f, y[i + 1], z[i + 1] }, { 32.4f, y[i + 1], z[i + 1] + 0.4f }, { 32.4f, y[i + 1], z[i + 1] + 0.65f }, { 14.8f, y[i + 1], z[i + 1] + 0.25f } } });
		}
	}
	const Tint green = { 0.26f, 0.33f, 0.19f, 0.8f, 0.0f, Wood };
	crate(b, { 24.0f, 30.6f, g }, 4.6f, 3.4f, 2.6f, 14.0f, green);
	crate(b, { 24.4f, 30.2f, g + 2.6f }, 4.2f, 3.0f, 2.2f, -12.0f, green);
	crate(b, { 20.0f, 34.0f, g }, 4.6f, 3.4f, 2.6f, 80.0f, green);
	well(b, 8.3f, -14.4f, g, "WELL");
	// Things that lie about.
	crate(b, { -1.8f, 33.6f, g }, 4.8f, 3.4f, 3.0f, 62.0f);
	crate(b, { 4.6f, -36.6f, g }, 3.2f, 3.2f, 3.0f, 40.0f);
	crate(b, { -30.8f, -18.0f, g }, 3.6f, 4.0f, 3.2f, 4.0f);
	adobe(b, rect(-4.6f, 0.6f, -39.2f, -33.4f), g, 5.4f);
	b.tint = kOldIron;
	b.box(-5.0f, 1.0f, -39.6f, -33.0f, 5.4f, 5.9f, 0.1f);
	for (float y : { -30.4f, -28.9f })
		b.turned({ -2.0f, y, g }, { -2.0f, y, 3.2f }, { { 0.0f, 0.4f }, { 0.25f, 0.8f }, { 0.6f, 0.7f }, { 0.85f, 0.3f }, { 1.0f, 0.42f } }, 8);

	if (!fortified)
		return;
	const float o = 38.0f, w = 44.6f; // stones heaped against the walls, wire on them and on the roofs
	stonework(b, { 37.0f, 12.0f, 0.0f }, { 37.0f, w, 0.0f }, 4.8f);
	stonework(b, { 37.0f, w - 0.6f, 0.0f }, { -o, w - 0.6f, 0.0f }, 4.8f);
	stonework(b, { -o + 0.4f, w, 0.0f }, { -o + 0.4f, -w, 0.0f }, 4.8f);
	stonework(b, { -o, -w + 0.6f, 0.0f }, { 37.0f, -w + 0.6f, 0.0f }, 4.8f);
	stonework(b, { 37.0f, -w, 0.0f }, { 37.0f, -12.0f, 0.0f }, 4.8f);
	stonework(b, { 41.6f, 18.0f, 0.0f }, { 41.6f, 7.0f, 0.0f }, 4.2f);
	stonework(b, { 41.6f, -7.0f, 0.0f }, { 41.6f, -18.0f, 0.0f }, 4.2f);
	stonework(b, { -35.0f, 41.4f, 15.0f }, { -10.0f, 41.4f, 15.0f }, 3.6f, 1.0f);
	stonework(b, { -34.4f, 30.4f, 15.6f }, { -34.4f, 41.4f, 15.0f }, 3.6f, 1.0f);
	stonework(b, { -33.0f, -41.0f, 15.0f }, { -8.0f, -41.0f, 15.0f }, 3.4f, 1.0f);
	stonework(b, { -33.4f, -41.0f, 14.6f }, { -33.4f, -31.0f, 13.2f }, 3.4f, 1.0f);
	razorWire(b, { { 34.6f, 12.0f, 7.0f }, { 34.6f, 42.0f, 7.0f }, { -35.2f, 42.0f, 7.0f }, { -35.2f, -41.8f, 7.0f }, { 34.6f, -41.8f, 7.0f }, { 34.6f, -12.0f, 7.0f } });
	barricade(b, { 17.6f, 15.6f, g }, 64.0f, 7.0f, "1BARICADEX01");
	barricade(b, { 18.6f, -9.6f, g }, 60.0f, 7.0f, "1BARICADEX01");
	razorWire(b, { { -3.0f, 11.6f, 19.0f }, { -3.0f, -12.4f, 19.0f }, { -33.4f, -13.0f, 19.0f }, { -33.4f, 12.6f, 19.0f }, { -3.0f, 11.6f, 19.0f } });
}
void barracks(Builder &b) { barracks(b, false); }
void barracksFortified(Builder &b) { barracks(b, true); }

// What each general has painted before his gate, in the team's colour on black, seen from the gate. r: its reach.
void generalsSign(Builder &b, char general, V3 at, float r)
{
	const V3 x = kLeft, y = kAft;
	const Tint black = { 0.05f, 0.05f, 0.05f, 0.95f, 0.0f, Smooth };
	auto p = [&](float a, float q, float z) { return at + x * (r * q * std::cos(a)) + y * (r * q * std::sin(a)) + kUp * z; };
	auto sector = [&](float a0, float a1, float q0, float q1, float z, int n) {
		++b.shape;
		for (int i = 0; i < n; ++i)
		{
			const float s = a0 + (a1 - a0) * static_cast<float>(i) / static_cast<float>(n), t = a0 + (a1 - a0) * static_cast<float>(i + 1) / static_cast<float>(n);
			if (q0 <= 0.0f)
				b.face({ p(s, 0.0f, z), p(s, q1, z), p(t, q1, z) });
			else
				b.face({ p(s, q0, z), p(s, q1, z), p(t, q1, z), p(t, q0, z) });
		}
	};
	auto shape = [&](const Line &l, float z) { Ring ring; for (P2 q : l) ring.push_back(at + x * (r * q.x) + y * (r * q.y) + kUp * z); ++b.shape; b.face(ring); };
	const float third = 2.0943951f, up = 1.5707963f;
	auto both = [&](auto &&draw) { b.tint = black; draw(0.0f, 0.045f); b.tint = kTeam; draw(0.08f, 0.0f); }; // the black shows round the colour
	if (general == 'c') // toxins: three drops run together in a ring that has burst
	{
		both([&](float z, float o) {
			for (int i = 0; i < 3; ++i)
			{
				const float a = up + third * static_cast<float>(i), c = std::cos(a), s = std::sin(a);
				sector(a - third * 0.5f + 0.2f - o, a + third * 0.5f - 0.2f + o, 0.82f - o, 0.96f + o, z, 9);
				Line drop;
				for (int k = 0; k <= 10; ++k)
				{
					const float t = -2.45f + 4.9f * static_cast<float>(k) / 10.0f, u = 0.50f + (0.20f + o) * std::cos(t), v = (0.20f + o) * std::sin(t);
					drop.push_back({ u * c - v * s, u * s + v * c });
				}
				drop.push_back({ (0.05f - o) * c, (0.05f - o) * s });
				shape(drop, z);
			}
		});
		b.tint = black;
		sector(0.0f, 6.2831853f, 0.0f, 0.10f, 0.14f, 10);
	}
	else if (general == 'd') // demolition: a round bomb, its fuse burning, before a blast
	{
		both([&](float z, float o) {
			Line blast;
			for (int i = 0; i < 20; ++i)
			{
				const float a = up + 0.3141593f * static_cast<float>(i), q = (i & 1 ? 0.70f : 0.97f) + o * 1.4f;
				blast.push_back({ q * std::cos(a), q * std::sin(a) });
			}
			shape(blast, z);
		});
		b.tint = black;
		sector(0.0f, 6.2831853f, 0.0f, 0.50f, 0.15f, 18);
		shape({ { 0.22f, 0.36f }, { 0.44f, 0.22f }, { 0.56f, 0.42f }, { 0.34f, 0.56f } }, 0.16f);
		shape({ { 0.42f, 0.48f }, { 0.49f, 0.44f }, { 0.60f, 0.60f }, { 0.54f, 0.64f } }, 0.17f);
		b.tint = kTeam;
		sector(1.9f, 2.9f, 0.30f, 0.40f, 0.21f, 6); // the light on it
	}
	else // stealth: rings with gaps, and an eye that is shut
	{
		both([&](float z, float o) {
			for (int i = 0; i < 4; ++i)
			{
				const float a = up * static_cast<float>(i) + 0.7853982f;
				sector(a - 0.62f - o, a + 0.62f + o, 0.80f - o, 0.96f + o, z, 8);
			}
			Line lid;
			for (int k = 0; k <= 8; ++k)
			{
				const float t = 3.45f + 2.52f * static_cast<float>(k) / 8.0f;
				lid.push_back({ (0.62f + o) * std::cos(t), 0.36f + (0.66f + o) * std::sin(t) });
			}
			for (int k = 8; k >= 0; --k)
			{
				const float t = 3.45f + 2.52f * static_cast<float>(k) / 8.0f;
				lid.push_back({ (0.62f + o) * std::cos(t) * 0.94f, 0.36f + (0.40f - o) * std::sin(t) });
			}
			shape(lid, z);
			for (int i = -2; i <= 2; ++i) // lashes
			{
				const float a = -up + 0.42f * static_cast<float>(i), w = 0.045f + o * 0.7f, c = std::cos(a), s = std::sin(a), q0 = 0.36f, q1 = 0.60f + o;
				shape({ { q0 * c + w * s, q0 * s - w * c }, { q1 * c + w * s, q1 * s - w * c }, { q1 * c - w * s, q1 * s + w * c }, { q0 * c - w * s, q0 * s + w * c } }, z + 0.02f);
			}
		});
	}
}

// One of the corner towers of the command centre, open above, with loopholes on its outer sides.
void cornerTower(Builder &b, float x0, float x1, float y0, float y1, float g, bool planks)
{
	const Line plan = rect(x0, x1, y0, y1);
	housed(b, plan, g, 22.4f, false, kAdobe, kPaving);
	course(b, plan, 19.0f, 20.1f, 0.4f, kMudBrick);
	const float x = (x0 + x1) * 0.5f, y = (y0 + y1) * 0.5f, out = x > 0.0f ? 1.0f : -1.0f, side = y > 0.0f ? 1.0f : -1.0f;
	const std::vector<Stamp> was = b.stamps;
	b.stamps.clear();
	for (float s : { 0.0f, 1.0f })
		for (float t : { 0.0f, 1.0f })
			b.stamps.push_back({ b.part, { (x1 - x0 - 2.0f) * s, (y1 - y0 - 2.0f) * t, 0.0f } });
	b.tint = kAdobe;
	b.tint.blotch = 0.0f;
	b.plate(rect(x0 - 0.4f, x0 + 2.4f, y0 - 0.4f, y0 + 2.4f), g, 26.2f, 0.2f);
	b.tint = kMudBrick;
	b.plate(rect(x0 - 0.75f, x0 + 2.75f, y0 - 0.75f, y0 + 2.75f), 26.0f, 27.0f, 0.2f);
	b.stamps = was;
	slots(b, { out > 0.0f ? x1 : x0, y - 5.0f, 11.6f }, out > 0.0f ? kOnFront : kOnBack, { 0.0f, 10.0f, 0.0f }, 2, 1.7f, 4.6f, planks);
	slots(b, { x - 5.0f, side > 0.0f ? y1 : y0, 11.6f }, side > 0.0f ? kOnLeft : kFore, { 10.0f, 0.0f, 0.0f }, 2, 1.7f, 4.6f, planks);
	slots(b, { out > 0.0f ? x0 : x1, y + side * 4.0f, 11.6f }, out > 0.0f ? kOnBack : kOnFront, { 0.0f, 0.0f, 0.0f }, 1, 1.7f, 4.6f, planks);
}

void command(Builder &b, bool fortified, char general)
{
	beginGLA(b);
	b.gives(-20.0f, -20.0f, 19.0f);
	b.gives(46.0f, -46.0f, 15.0f);
	b.gives(-38.0f, 46.0f, 13.0f);
	const float g = 0.6f;
	b.tint = kPaving;
	b.plate(rect(-47.0f, 54.0f, -53.0f, 53.0f), 0.0f, g, 0.15f);
	b.tint = kBeaten;
	b.plate({ { 22.0f, -7.0f }, { 54.4f, -13.0f }, { 54.4f, 13.0f }, { 22.0f, 7.0f } }, g - 0.2f, g + 0.12f, 0.1f);
	const float h = 9.4f;
	yardWall(b, { { 53.4f, 14.4f }, { 53.4f, 37.0f } }, 0.0f, h);
	yardWall(b, { { 36.0f, 52.0f }, { -29.0f, 52.0f } }, 0.0f, h);
	yardWall(b, { { -46.0f, 37.0f }, { -46.0f, -37.0f } }, 0.0f, h);
	yardWall(b, { { -29.0f, -52.0f }, { 36.0f, -52.0f } }, 0.0f, h);
	yardWall(b, { { 53.4f, -37.0f }, { 53.4f, -14.4f } }, 0.0f, h);
	ringedPost(b, 54.9f, 14.6f, 0.0f, 18.0f, 2.4f);
	ringedPost(b, 54.9f, -14.6f, 0.0f, 18.0f, 2.4f);

	// The great hall under its dome.
	const Line hall = rect(-29.8f, 23.8f, -26.6f, 26.9f);
	b.tint = kAdobe;
	b.loft({ flat(grown(hall, 0.55f), g - 0.3f), flat(grown(hall, 0.28f), 3.8f), flat(hall, 27.0f), flat(grown(hall, -0.4f), 27.4f), flat(grown(hall, -1.3f), 27.4f), flat(grown(hall, -1.3f), 25.4f) }, false, false);
	b.tint = kTar;
	++b.shape;
	b.face(flat(grown(hall, -1.25f), 25.7f));
	course(b, hall, 24.0f, 25.1f, 0.45f, kMudBrick);
	b.tint = kAdobe; // buttresses on its corners
	b.tint.blotch = 0.0f;
	bandedDome(b, -3.5f, 0.0f, 19.6f, 25.4f, 7.4f, 25.6f, 16.6f);
	{
		const V3 at = { 23.8f, 0.0f, g };
		b.tint = kDarkWood; // the gate: a studded field round the arch, a pier on each side
		b.plaque(at + kUp * 9.6f, kOnFront, kUp, 14.6f, 19.2f, 0.5f, 0.1f);
		Tint stud = kGilt;
		stud.kind = Bare;
		b.tint = stud;
		const std::vector<Stamp> was = b.stamps;
		b.stamps.clear();
		for (int i = 0; i < 7; ++i)
			b.stamps.push_back({ b.part, { 0.0f, 2.0f * static_cast<float>(i) - 6.0f, 17.6f } });
		for (int i = 0; i < 7; ++i)
			for (float s : { -6.2f, 6.2f })
				b.stamps.push_back({ b.part, { 0.0f, s, 2.2f + 2.2f * static_cast<float>(i) } });
		b.plaque({ 24.3f, 0.0f, g }, kOnFront, kUp, { { -0.75f, 0.0f }, { 0.0f, -0.75f }, { 0.75f, 0.0f }, { 0.0f, 0.75f } }, 0.25f);
		b.stamps = was;
		archway(b, at + kFore * 0.45f, kOnFront, 8.4f, 14.6f, { 0.25f, 0.17f, 0.09f, 0.8f, 0.0f, Wood });
		for (float s : { -8.6f, 8.6f })
		{
			b.tint = kAdobe;
			b.tint.blotch = 0.0f;
			b.box(23.5f, 25.9f, s - 1.4f, s + 1.4f, g - 0.2f, 21.0f, 0.2f);
			b.tint = kMudBrick;
			b.box(23.4f, 26.3f, s - 1.8f, s + 1.8f, 21.0f, 22.0f, 0.15f);
		}
	}
	slots(b, { 23.8f, -17.6f, 12.6f }, kOnFront, { 0.0f, 35.2f, 0.0f }, 2, 2.2f, 5.4f, fortified);
	slots(b, { 13.0f, -26.6f, 12.6f }, kFore, { -27.0f, 0.0f, 0.0f }, 2, 2.2f, 5.4f, fortified);
	slots(b, { -29.8f, 16.5f, 12.6f }, kOnBack, { 0.0f, -33.0f, 0.0f }, 2, 2.2f, 5.4f, fortified);
	{
		const std::vector<Stamp> was = b.stamps;
		b.stamps.clear();
		for (int i = 0; i < 3; ++i)
			b.stamps.push_back({ b.part, { -14.2f * static_cast<float>(i), 0.0f, 0.0f } });
		const V3 at = { 11.2f, 26.9f, g };
		b.tint = kDarkWood;
		b.plaque(at + kUp * 6.2f, kOnLeft, kUp, 10.0f, 12.4f, 0.4f, 0.1f);
		archway(b, at + kLeft * 0.36f, kOnLeft, 6.4f, 10.4f, { 0.30f, 0.17f, 0.08f, 0.8f, 0.0f, Wood });
		if (fortified)
			boarded(b, at + kLeft * 1.2f + kUp * 6.0f, kOnLeft, 7.4f, 8.6f);
		b.stamps = was;
	}
	{
		const V3 way[4] = { { -29.9f, 0.0f, 15.8f }, { -35.4f, 0.0f, 12.6f }, { -40.6f, 0.0f, 11.0f }, { -44.4f, 0.0f, 10.3f } };
		static const char *const one[3] = { "OBJECT04", "OBJECT04", "OBJECT04" };
		awning(b, way, kLeft, 13.8f, one, g);
	}
	chimney(b, 18.4f, -21.4f, 25.0f, 29.6f, 2.4f);
	b.tint = kOldWood; // the way up to the roof
	b.box(12.6f, 18.4f, 19.0f, 24.0f, 25.4f, 26.5f, 0.15f);
	ladder(b, { 15.4f, 19.0f, 25.6f }, { 15.4f, 14.4f, 32.6f }, kFore, 2.0f);

	// The towers: cloth over three of them, the wireless on the fourth.
	cornerTower(b, 35.6f, 55.8f, 36.4f, 56.6f, g, fortified);
	cornerTower(b, 35.6f, 55.8f, -56.6f, -36.4f, g, fortified);
	cornerTower(b, -48.6f, -28.4f, -56.6f, -36.4f, g, fortified);
	cornerTower(b, -48.6f, -28.4f, 36.4f, 56.6f, g, fortified);
	mouth(b, { 45.7f, 36.4f, g }, kFore, 8.4f, 10.6f);
	mouth(b, { 45.7f, -36.4f, g }, kOnLeft, 8.4f, 10.6f);
	archway(b, { -38.5f, 36.4f, g }, kFore, 5.4f, 9.4f, { 0.30f, 0.17f, 0.08f, 0.8f, 0.0f, Wood });
	archway(b, { -38.5f, -36.4f, g }, kOnLeft, 5.4f, 9.4f, { 0.30f, 0.17f, 0.08f, 0.8f, 0.0f, Wood });
	{
		static const char *const left[4] = { "PLANE23", "MESH21", "MESH23", "MESH22" }, *const right[4] = { "FLOWTARP01", "FLOWTARP02", "FLOWTARP03", "FLOWTARP04" }, *const rear[4] = { "PLANE24", "MESH24", "MESH25", "MESH26" };
		const float yl[5] = { 38.0f, 43.2f, 47.6f, 51.4f, 55.4f }, yr[5] = { -55.4f, -50.4f, -45.9f, -42.3f, -37.8f }, zl[5] = { 25.9f, 26.4f, 26.7f, 26.4f, 25.9f };
		canopy(b, left, 36.8f, 54.6f, yl, zl, 1.7f);
		canopy(b, right, 36.8f, 54.6f, yr, zl, 1.7f);
		canopy(b, rear, -47.4f, -29.6f, yr, zl, 1.7f);
		static const char *const fl[3] = { "HOUSECOLOR04", "HOUSECOLOR05", "HOUSECOLOR06" }, *const fr[3] = { "HOUSECOLOR15", "HOUSECOLOR13", "HOUSECOLOR14" }, *const rr[3] = { "HOUSECOLOR10", "HOUSECOLOR12", "HOUSECOLOR11" };
		const V3 a[4] = { { 55.5f, 56.4f, 31.3f }, { 60.0f, 56.4f, 31.3f }, { 63.9f, 57.2f, 31.4f }, { 67.4f, 58.3f, 31.6f } }, c[4] = { { 55.2f, -55.4f, 31.3f }, { 59.7f, -55.4f, 31.3f }, { 63.6f, -56.2f, 31.4f }, { 67.2f, -56.7f, 31.6f } }, d[4] = { { -47.9f, -55.4f, 31.3f }, { -43.4f, -55.4f, 31.3f }, { -39.5f, -56.5f, 31.4f }, { -35.9f, -57.2f, 31.6f } };
		pennant(b, { 55.2f, 56.0f, 26.8f }, 40.6f, fl, a, 7.6f);
		pennant(b, { 54.9f, -55.4f, 26.8f }, 40.6f, fr, c, 7.6f);
		pennant(b, { -48.1f, -55.4f, 26.8f }, 40.6f, rr, d, 7.6f);
	}
	{
		const Tint paint = { 0.17f, 0.26f, 0.17f, 0.6f, 0.0f, Painted };
		b.tint = paint; // the set in its case, dials and a lamp on it
		b.box(-42.6f, -35.6f, 41.2f, 50.8f, 20.9f, 24.8f, 0.25f);
		b.tint = kGreenWood;
		for (float y : { 43.4f, 48.6f })
			b.box(-43.0f, -35.2f, y - 0.5f, y + 0.5f, 20.9f, 25.1f, 0.1f);
		b.tint = kBlack;
		b.plaque({ -35.6f, 46.0f, 23.0f }, kOnFront, kUp, 3.6f, 2.6f, 0.2f, 0.05f);
		lit(b, { -35.4f, 46.6f, 23.4f }, kOnFront, kUp, 1.6f, 0.8f);
		const Tint mast = { 0.17f, 0.18f, 0.20f, 0.5f, 0.5f };
		b.tint = mast;
		b.turned({ -38.3f, 50.0f, 24.0f }, { -38.3f, 50.0f, 42.5f }, { { 0.0f, 0.75f }, { 0.08f, 0.45f }, { 0.6f, 0.38f }, { 0.61f, 0.26f }, { 1.0f, 0.12f } }, 6);
		const Aside aside(b);
		b.on("OBJECT02", "OBJECT02");
		b.tint = mast;
		b.turned({ -40.6f, 46.8f, 24.4f }, { -40.6f, 46.8f, 58.1f }, { { 0.0f, 1.0f }, { 0.05f, 0.62f }, { 0.5f, 0.52f }, { 0.51f, 0.36f }, { 0.75f, 0.30f }, { 0.76f, 0.2f }, { 1.0f, 0.1f } }, 6);
		bar(b, { -44.0f, 43.4f, 42.7f }, { -37.2f, 50.2f, 42.7f }, 0.36f);
		bar(b, { -44.0f, 50.2f, 42.7f }, { -37.2f, 43.4f, 42.7f }, 0.36f);
		bar(b, { -42.8f, 44.6f, 47.6f }, { -38.4f, 49.0f, 47.6f }, 0.26f);
		bar(b, { -42.8f, 49.0f, 47.6f }, { -38.4f, 44.6f, 47.6f }, 0.26f);
	}

	// The yard: chests, a rack of rifles, a place for the fire.
	chest(b, { 29.4f, -18.4f, g }, 7.4f, 8.0f, 7.6f, 0.0f, kGreenWood);
	chest(b, { 28.9f, -18.0f, g + 7.8f }, 6.6f, 6.8f, 6.0f, 9.0f, kGreenWood);
	chest(b, { 22.4f, -45.6f, g }, 7.6f, 7.6f, 6.6f, 12.0f, kGreenWood);
	chest(b, { -7.6f, -46.2f, g }, 8.2f, 7.6f, 6.6f, 0.0f, kGreenWood);
	drum(b, { 2.0f, -47.4f, g }, { 0.40f, 0.20f, 0.12f, 0.6f, 0.1f, Smooth }, 1.9f, 5.8f);
	drum(b, { 6.6f, -46.6f, g }, { 0.20f, 0.27f, 0.30f, 0.6f, 0.1f, Smooth }, 1.9f, 5.8f);
	rifles(b, { -23.0f, 43.6f, g }, 90.0f, 5);
	b.tint = { 0.09f, 0.08f, 0.07f, 0.95f, 0.0f, Earth };
	b.plate(around(6.7f, 40.4f, 3.4f, 10), g - 0.1f, g + 0.16f);
	b.tint = { 0.42f, 0.42f, 0.40f, 0.9f, 0.0f, Smooth };
	for (int i = 0; i < 9; ++i)
	{
		const float a = 0.698f * static_cast<float>(i);
		b.aim({ 6.7f + 4.0f * std::cos(a), 40.4f + 4.0f * std::sin(a), g }, 0.0f, a * 57.3f + 11.0f * static_cast<float>(i % 3));
		b.plate({ { -0.9f, -1.2f }, { 0.8f, -1.3f }, { 1.0f, 0.9f }, { -0.7f, 1.2f } }, -0.1f, 1.2f + 0.2f * static_cast<float>(i % 2), 0.35f, 0.2f);
	}
	b.level();
	b.tint = { 0.16f, 0.11f, 0.08f, 0.95f, 0.0f, Wood };
	b.rod({ 4.2f, 39.4f, g + 0.5f }, { 9.0f, 41.6f, g + 0.7f }, 0.55f);
	b.rod({ 6.0f, 43.0f, g + 0.6f }, { 7.6f, 38.0f, g + 1.1f }, 0.5f);
	crate(b, { -36.6f, -20.0f, g }, 5.0f, 4.0f, 3.6f, 14.0f, kOldWood);
	crate(b, { -36.4f, -14.6f, g }, 3.6f, 3.6f, 3.0f, -20.0f, kOldWood);

	if (general != '\0')
	{
		const Aside aside(b);
		b.on("PLANE01", "PLANE01");
		generalsSign(b, general, { 40.2f, 0.0f, g + 0.2f }, 11.4f);
	}
	if (!fortified)
		return;
	const float o = 58.6f, back = -51.4f; // stones round it all, two wings before the gate
	stonework(b, { o, 59.6f, 0.0f }, { o, 34.0f, 0.0f }, 5.4f, 1.9f);
	stonework(b, { 57.2f, 35.0f, 0.0f }, { 57.2f, 18.4f, 0.0f }, 4.6f, 1.6f);
	stonework(b, { 59.4f, 36.0f, 0.0f }, { 65.6f, 17.4f, 0.0f }, 4.4f, 1.6f);
	stonework(b, { o, -34.0f, 0.0f }, { o, -59.6f, 0.0f }, 5.4f, 1.9f);
	stonework(b, { 57.2f, -18.4f, 0.0f }, { 57.2f, -35.0f, 0.0f }, 4.6f, 1.6f);
	stonework(b, { 65.6f, -17.4f, 0.0f }, { 59.4f, -36.0f, 0.0f }, 4.4f, 1.6f);
	stonework(b, { o + 0.4f, 58.6f, 0.0f }, { back - 0.4f, 58.6f, 0.0f }, 5.4f, 1.9f);
	stonework(b, { back, 59.4f, 0.0f }, { back, -59.4f, 0.0f }, 5.4f, 1.9f);
	stonework(b, { back - 0.4f, -58.6f, 0.0f }, { o + 0.4f, -58.6f, 0.0f }, 5.4f, 1.9f);
	const float top = 27.0f; // and on the roof, round the dome
	stonework(b, { 22.6f, 26.4f, top }, { 22.6f, -26.2f, top }, 4.0f, 1.8f);
	stonework(b, { -28.6f, -26.2f, top }, { -28.6f, 26.4f, top }, 4.0f, 1.8f);
	stonework(b, { 23.4f, 25.6f, top }, { -29.4f, 25.6f, top }, 4.0f, 1.8f);
	stonework(b, { -29.4f, -25.4f, top }, { 23.4f, -25.4f, top }, 4.0f, 1.8f);
	razorWire(b, { { 22.6f, 25.6f, 30.2f }, { 22.6f, -25.4f, 30.2f }, { -28.6f, -25.4f, 30.2f }, { -28.6f, 25.6f, 30.2f }, { 22.6f, 25.6f, 30.2f } }, 4.2f);
	razorWire(b, { { 53.4f, 17.0f, 8.6f }, { 53.4f, 35.6f, 8.6f } }, 4.0f);
	razorWire(b, { { 53.4f, -17.0f, 8.6f }, { 53.4f, -35.6f, 8.6f } }, 4.0f);
	razorWire(b, { { 35.4f, 52.0f, 8.6f }, { -28.2f, 52.0f, 8.6f } }, 4.0f);
	razorWire(b, { { 35.4f, -52.0f, 8.6f }, { -28.2f, -52.0f, 8.6f } }, 4.0f);
	razorWire(b, { { -46.0f, 36.2f, 8.6f }, { -46.0f, -36.2f, 8.6f } }, 4.0f);
	for (float x : { -48.0f, 36.2f })
		for (float y : { -56.0f, 37.0f })
			razorWire(b, { { x, y, 22.2f }, { x + 19.0f, y, 22.2f }, { x + 19.0f, y + 19.0f, 22.2f }, { x, y + 19.0f, 22.2f }, { x, y, 22.2f } }, 3.2f);
	barricade(b, { 42.6f, -23.0f, g }, 28.0f, 8.0f, "1BARICADEX01");
	barricade(b, { 38.0f, 28.0f, g }, -36.0f, 8.0f, "1BARICADEX01");
}
void commandCentre(Builder &b) { command(b, false, '\0'); }
void commandToxin(Builder &b) { command(b, false, 'c'); }
void commandDemolition(Builder &b) { command(b, false, 'd'); }
void commandStealth(Builder &b) { command(b, false, 's'); }
void commandFortified(Builder &b) { command(b, true, '\0'); }
void commandToxinFortified(Builder &b) { command(b, true, 'c'); }
void commandDemolitionFortified(Builder &b) { command(b, true, 'd'); }
void commandStealthFortified(Builder &b) { command(b, true, 's'); }

// The arms dealer: a hall one drives into, a stall of weapons under the sign by the road.
void armsDealer(Builder &b, bool fortified)
{
	beginGLA(b);
	b.gives(-20.0f, -22.0f, 17.0f);
	b.gives(-8.0f, 42.0f, 14.0f);
	b.gives(28.0f, 28.0f, 12.0f);
	const float g = 0.5f;
	b.tint = kPaving;
	b.plate(rect(-39.6f, 38.0f, -53.0f, 55.0f), 0.0f, g, 0.15f);
	b.tint = kBeaten;
	b.plate({ { 7.0f, -27.4f }, { 38.8f, -28.6f }, { 38.8f, 2.6f }, { 7.0f, 1.2f } }, g - 0.2f, g + 0.12f, 0.1f);
	yardWall(b, { { 37.4f, 54.6f }, { -39.2f, 54.6f }, { -39.2f, -52.7f }, { 37.4f, -52.7f } }, 0.0f, 6.8f);
	ringedPost(b, 37.9f, 54.6f, 0.0f, 16.0f, 2.0f);
	ringedPost(b, 37.9f, -52.5f, 0.0f, 16.0f, 2.0f);

	// The hall, hollow, its gate as wide as a tank; a wing on its left.
	const float x0 = -34.2f, x1 = 8.1f, y0 = -31.6f, y1 = 5.6f, y2 = 27.5f, x2 = -15.7f, eaves = 21.7f;
	b.tint = kAdobe;
	gatedWall(b, { x1, -13.05f, 0.0f }, kOnFront, -13.05f - y0, y1 + 13.05f, eaves, 2.2f, { { -14.5f, 21.2f }, { 14.5f, 21.2f } });
	b.box(x0, x1 - 2.2f, y0, y0 + 2.2f, 0.2f, eaves);
	b.box(x2 - 2.2f, x1 - 2.2f, y1 - 2.2f, y1, 0.2f, eaves);
	b.box(x0, x0 + 2.2f, y0 + 2.2f, y1, 0.2f, eaves);
	b.box(x0, x2, y1, y2, 0.2f, eaves);
	gloom(b, { x0 + 2.2f, y0 + 2.2f, g }, { x1 - 2.2f, y1 - 2.2f, 21.2f });
	b.tint = kOldWood; // beams under its roof, posts of the gate
	for (float x : { -26.0f, -15.0f, -4.0f })
		b.box(x - 0.6f, x + 0.6f, y0 + 2.0f, y1 - 2.0f, 19.8f, 21.2f);
	for (float y : { -28.1f, 2.0f })
		b.box(x1 - 2.4f, x1 + 0.35f, y - 0.6f, y + 0.6f, 0.2f, 21.6f, 0.1f);
	b.box(x1 - 2.3f, x1 + 0.45f, -28.8f, 2.7f, 21.1f, 22.1f, 0.12f);
	b.tint = kTar;
	b.box(x0 + 1.5f, x1 - 1.5f, y0 + 1.5f, y1 - 1.5f, 21.1f, 21.5f);
	parapet(b, { { x0, y0 }, { x1, y0 }, { x1, y1 }, { x2, y1 }, { x2, y2 }, { x0, y2 } }, eaves, 24.2f, { rect(x0 + 1.4f, x1 - 1.4f, y0 + 1.4f, y1 - 1.4f), rect(x0 + 1.4f, x2 - 1.4f, y1 - 1.4f, y2 - 1.4f) }, 22.0f);
	const float band = 18.7f, tall = 2.8f;
	strip(b, { x1, y0 - 0.4f, band }, { x1, -28.8f, band }, tall);
	strip(b, { x1, 2.7f, band }, { x1, y1 + 0.4f, band }, tall);
	strip(b, { x1 + 0.4f, y1, band }, { x2 + 0.4f, y1, band }, tall);
	strip(b, { x2, y1 + 0.4f, band }, { x2, y2 + 0.4f, band }, tall);
	strip(b, { x2 + 0.4f, y2, band }, { x0 - 0.4f, y2, band }, tall);
	strip(b, { x0, y2 + 0.4f, band }, { x0, y0 - 0.4f, band }, tall);
	strip(b, { x0 - 0.4f, y0, band }, { x1 + 0.4f, y0, band }, tall);
	board(b, { x1 + 0.3f, -19.6f, 24.2f }, kOnFront, 11.6f, 4.6f);
	board(b, { x1 + 0.3f, -6.4f, 23.8f }, kOnFront, 11.6f, 4.6f);
	slots(b, { -3.4f, y1, 11.6f }, kOnLeft, { 0.0f, 0.0f, 0.0f }, 1, 1.9f, 4.8f, fortified);
	slots(b, { x2, 22.6f, 11.6f }, kOnFront, { 0.0f, 0.0f, 0.0f }, 1, 1.9f, 4.8f, fortified);
	slots(b, { -25.0f, y2, 11.6f }, kOnLeft, { 0.0f, 0.0f, 0.0f }, 1, 1.9f, 4.8f, fortified);
	slots(b, { x0, 18.0f, 11.6f }, kOnBack, { 0.0f, -34.0f, 0.0f }, 2, 1.9f, 4.8f, fortified);
	slots(b, { -6.0f, y0, 11.6f }, kFore, { -20.0f, 0.0f, 0.0f }, 2, 1.9f, 4.8f, fortified);
	// A room on its roof under grey iron, with a cooler and its ducts, a chimney.
	adobe(b, rect(-27.0f, -2.6f, -23.6f, -3.8f), 22.0f, 25.7f);
	slots(b, { -2.6f, -18.6f, 24.0f }, kOnFront, { 0.0f, 10.0f, 0.0f }, 2, 1.7f, 2.2f, fortified);
	slots(b, { -9.0f, -3.8f, 24.0f }, kOnLeft, { -11.0f, 0.0f, 0.0f }, 2, 1.7f, 2.2f, fortified);
	leanTo(b, { -0.6f, -13.7f, 25.5f }, { -28.4f, -13.7f, 26.4f }, kLeft, 23.6f, kGreyTin, 0.5f);
	airUnit(b, -18.0f, -11.0f, -11.2f, -5.4f, 26.3f, 3.6f);
	b.tint = kTeam;
	b.box(-15.8f, -12.9f, -19.6f, -11.2f, 26.2f, 28.9f, 0.2f);
	b.box(-15.8f, -5.6f, -20.8f, -17.9f, 26.2f, 28.9f, 0.2f);
	b.tint = kOldIron;
	for (float x : { -12.4f, -9.2f, -6.0f })
		b.box(x - 0.2f, x + 0.2f, -21.0f, -17.7f, 26.2f, 29.1f, 0.05f);
	b.box(-16.0f, -12.7f, -14.6f, -14.2f, 26.2f, 29.1f, 0.05f);
	chimney(b, -22.4f, -20.2f, 26.0f, 31.0f, 2.6f, 45.0f);
	b.tint = kAdobeDark;
	b.box(-28.8f, -22.6f, 16.8f, 23.0f, 21.8f, 25.6f, 0.2f);
	vent(b, -25.7f, 19.9f, 25.6f, 5.6f, 5.6f);
	{
		static const char *const one[3] = { "TARP01", "TARP02", "TARP03" }, *const two[3] = { "MESH09", "MESH10", "MESH11" };
		const V3 a[4] = { { -15.4f, 15.75f, 20.6f }, { -9.4f, 15.75f, 16.7f }, { -6.0f, 15.75f, 15.5f }, { -3.3f, 15.75f, 15.1f } }, c[4] = { { -12.3f, -31.8f, 18.7f }, { -12.3f, -35.1f, 17.6f }, { -12.3f, -38.6f, 16.8f }, { -12.3f, -41.2f, 16.6f } };
		awning(b, a, kLeft, 13.9f, fortified ? nullptr : one, g);
		awning(b, c, kFore, 41.0f, fortified ? nullptr : two, g, 19);
	}

	// The store on the left, tiles on it.
	b.tint = kAdobe;
	b.beam({ { 32.4f, 0.2f }, { 50.8f, 0.2f }, { 50.8f, 11.6f }, { 32.4f, 16.0f } }, -26.4f, 13.6f);
	leanTo(b, { -6.4f, 52.0f, 11.4f }, { -6.4f, 31.4f, 16.4f }, kFore, 41.6f, kOldTiles, 0.8f);
	slots(b, { 13.6f, 41.6f, 7.4f }, kOnFront, { 0.0f, 0.0f, 0.0f }, 1, 1.9f, 4.4f, fortified);
	slots(b, { 6.0f, 50.8f, 7.6f }, kOnLeft, { -22.0f, 0.0f, 0.0f }, 2, 1.7f, 3.6f, fortified);
	slots(b, { -26.4f, 41.6f, 7.4f }, kOnBack, { 0.0f, 0.0f, 0.0f }, 1, 1.9f, 4.4f, fortified);
	b.tint = kOldWood;
	b.plaque({ 2.0f, 32.4f, 5.2f }, kFore, kUp, 5.0f, 9.4f, 0.4f, 0.1f);
	slots(b, { 10.0f, 32.4f, 8.0f }, kFore, { -21.0f, 0.0f, 0.0f }, 2, 1.7f, 3.8f, fortified);

	// The watchman's house by the road.
	const Line house = rect(19.2f, 34.6f, -49.4f, -29.6f);
	housed(b, house, g, 14.6f, false);
	course(b, house, 11.0f, 12.8f, 0.35f, kFaience);
	studs(b, grown(house, 0.35f), 11.9f, 0.6f, 1.9f, kTile);
	b.tint = kDarkWood;
	b.plaque({ 34.6f, -37.8f, 5.4f }, kOnFront, kUp, 4.4f, 9.6f, 0.5f, 0.1f);
	b.tint = kGilt;
	b.plaque({ 35.1f, -36.4f, 5.2f }, kOnFront, kUp, 0.5f, 0.9f, 0.25f, 0.05f);
	if (fortified)
		boarded(b, { 35.1f, -37.8f, 6.0f }, kOnFront, 4.4f, 7.4f);
	slots(b, { 34.6f, -45.0f, 7.0f }, kOnFront, { 0.0f, 12.4f, 0.0f }, 2, 1.4f, 3.4f, fortified);
	slots(b, { 23.0f, -29.6f, 7.0f }, kOnLeft, { 7.6f, 0.0f, 0.0f }, 2, 1.4f, 3.4f, fortified);
	slots(b, { 23.0f, -49.4f, 7.0f }, kFore, { 7.6f, 0.0f, 0.0f }, 2, 1.4f, 3.4f, fortified);
	slots(b, { 19.2f, -34.6f, 7.0f }, kOnBack, { 0.0f, -9.6f, 0.0f }, 2, 1.4f, 3.4f, fortified);
	board(b, { 34.7f, -42.4f, 15.6f }, kOnFront, 10.6f, 4.0f);
	b.tint = kTeam;
	b.box(22.4f, 25.8f, -47.2f, -36.6f, 12.6f, 15.9f, 0.2f);
	b.tint = kOldIron;
	for (float y : { -44.6f, -41.9f, -39.2f })
		b.box(22.2f, 26.0f, y - 0.2f, y + 0.2f, 12.6f, 16.1f, 0.05f);

	// The stall: two slopes of iron with the GLA's sign on posts, and what is for sale.
	const V3 ridge = { 28.2f, 26.8f, 18.2f };
	leanTo(b, { 35.8f, 26.8f, 12.6f }, ridge, kLeft, 36.4f, kGreyTin, 0.5f);
	leanTo(b, { 20.6f, 26.8f, 12.6f }, ridge, kLeft, 36.4f, kGreyTin, 0.5f);
	b.tint = kOldIron;
	b.rod({ 28.2f, 8.2f, 18.6f }, { 28.2f, 45.4f, 18.6f }, 0.6f);
	const Tint pale = { 0.82f, 0.80f, 0.72f, 0.9f, 0.0f, Smooth };
	for (float y : { 17.4f, 36.0f })
	{
		const V3 up = unit(V3{ -7.6f, 0.0f, 5.6f }), back = unit(V3{ 7.6f, 0.0f, 5.6f }), n = { 0.593f, 0.0f, 0.805f }, m = { -0.593f, 0.0f, 0.805f };
		crest(b, mix3({ 35.8f, y, 12.6f }, { 28.2f, y, 18.2f }, 0.48f) + n * 0.52f, kLeft, up, 3.9f, pale);
		crest(b, mix3({ 20.6f, y, 12.6f }, { 28.2f, y, 18.2f }, 0.48f) + m * 0.52f, kRight, back, 3.9f, pale);
	}
	b.tint = kPole;
	for (float y : { 9.6f, 44.0f })
	{
		for (float x : { 21.8f, 34.6f })
			b.turned({ x, y, g }, { x, y, 13.0f }, { { 0.0f, 0.75f }, { 1.0f, 0.6f } }, 6);
		bar(b, { 21.0f, y, 12.5f }, { 35.4f, y, 12.5f }, 0.5f);
		bar(b, { 28.2f, y, 12.5f }, { 28.2f, y, 17.8f }, 0.42f);
		bar(b, { 24.6f, y, 12.5f }, { 28.2f, y, 17.6f }, 0.3f);
		bar(b, { 31.8f, y, 12.5f }, { 28.2f, y, 17.6f }, 0.3f);
	}
	for (float x : { 21.8f, 34.6f })
		bar(b, { x, 9.6f, 12.4f }, { x, 44.0f, 12.4f }, 0.4f);
	chest(b, { 28.6f, 14.4f, g }, 8.0f, 6.6f, 5.2f, 0.0f, kGreenWood);
	for (float y : { 12.6f, 14.5f, 16.4f }) // rockets on it
	{
		b.tint = kChalk;
		b.turned({ 24.4f, y, g + 6.2f }, { 32.4f, y, g + 6.2f }, { { 0.0f, 0.5f }, { 0.04f, 0.72f }, { 0.76f, 0.72f }, { 0.9f, 0.5f }, { 1.0f, 0.05f } }, 8);
		b.tint = kAwningRed;
		b.tint.kind = Smooth;
		b.turned({ 29.4f, y, g + 6.2f }, { 30.0f, y, g + 6.2f }, { { 0.0f, 0.78f }, { 1.0f, 0.78f } }, 8);
		b.tint = kGunmetal;
		b.box(24.5f, 26.4f, y - 0.12f, y + 0.12f, g + 5.4f, g + 7.5f);
		b.box(24.5f, 26.4f, y - 0.95f, y + 0.95f, g + 6.1f, g + 6.3f);
	}
	rifles(b, { 30.6f, 23.0f, g }, 0.0f, 5);
	chest(b, { 25.6f, 31.6f, g }, 6.0f, 8.6f, 5.6f, 0.0f, kGreenWood);
	crate(b, { 31.8f, 30.2f, g }, 3.6f, 3.6f, 3.2f, 8.0f, kGreenWood);
	crate(b, { 32.2f, 34.8f, g }, 3.6f, 3.6f, 3.2f, -10.0f, kGreenWood);
	rifles(b, { 30.6f, 40.4f, g }, 0.0f, 4);

	// Behind and beside the hall.
	chest(b, { -7.6f, -38.6f, g }, 10.0f, 7.0f, 6.8f, 0.0f, kGreenWood);
	crate(b, { -4.0f, -45.0f, g }, 4.4f, 3.8f, 3.6f, 0.0f, kGreenWood);
	crate(b, { -10.2f, -45.4f, g }, 4.4f, 3.8f, 3.6f, 6.0f, kGreenWood);
	drum(b, { 3.4f, -37.0f, g }, { 0.40f, 0.20f, 0.12f, 0.6f, 0.1f, Smooth }, 1.9f, 5.8f);
	drum(b, { 4.0f, -41.4f, g }, { 0.20f, 0.27f, 0.30f, 0.6f, 0.1f, Smooth }, 1.9f, 5.8f);
	well(b, -25.9f, -43.6f, g, fortified ? nullptr : "WELL01");
	drum(b, { -30.6f, 33.0f, g }, { 0.40f, 0.20f, 0.12f, 0.6f, 0.1f, Smooth }, 1.9f, 5.8f);
	for (float x : { 0.0f, 1.3f, 2.6f }) // tyres by the hall
	{
		b.tint = kRubber;
		b.turned({ 2.4f + x * 0.2f, 9.6f, g + 1.1f * x }, { 2.4f + x * 0.2f, 9.6f, g + 1.1f * x + 1.4f }, { { 0.0f, 1.6f }, { 0.0f, 2.3f }, { 0.25f, 2.7f }, { 0.75f, 2.7f }, { 1.0f, 2.3f }, { 1.0f, 1.6f }, { 0.4f, 1.5f } }, 12, false);
	}

	if (!fortified)
		return;
	const float l = 58.2f, r = -56.4f, back = -41.6f;
	stonework(b, { 41.0f, l, 0.0f }, { back - 1.0f, l, 0.0f }, 4.6f, 1.7f);
	stonework(b, { back, l + 0.6f, 0.0f }, { back, r - 0.6f, 0.0f }, 4.6f, 1.7f);
	stonework(b, { back - 1.0f, r, 0.0f }, { 41.0f, r, 0.0f }, 4.6f, 1.7f);
	stonework(b, { 42.4f, 60.0f, 0.0f }, { 42.4f, 6.0f, 0.0f }, 4.2f, 1.7f);
	stonework(b, { 42.4f, -30.0f, 0.0f }, { 42.4f, -58.0f, 0.0f }, 4.2f, 1.7f);
	stonework(b, { 40.6f, 60.6f, 0.0f }, { 50.0f, 60.6f, 0.0f }, 3.8f, 1.5f);
	const float top = 23.8f; // round the roof of the hall, the house and the store
	stonework(b, { 7.0f, 5.4f, top }, { 7.0f, y0 + 0.2f, top }, 4.6f, 1.8f);
	stonework(b, { x0 + 1.2f, y0 + 0.2f, top }, { x0 + 1.2f, 5.4f, top }, 4.6f, 1.8f);
	stonework(b, { 7.8f, 4.6f, top }, { x0 + 0.4f, 4.6f, top }, 4.6f, 1.8f);
	stonework(b, { x0 + 0.4f, y0 + 1.0f, top }, { 7.8f, y0 + 1.0f, top }, 4.6f, 1.8f);
	razorWire(b, { { 7.0f, 4.6f, 27.6f }, { 7.0f, y0 + 1.0f, 27.6f }, { x0 + 1.2f, y0 + 1.0f, 27.6f }, { x0 + 1.2f, 4.6f, 27.6f }, { 7.0f, 4.6f, 27.6f } }, 4.2f);
	stonework(b, { 33.6f, -29.8f, 14.3f }, { 33.6f, -49.2f, 14.3f }, 3.0f, 1.3f);
	stonework(b, { 20.2f, -49.2f, 14.3f }, { 20.2f, -29.8f, 14.3f }, 3.0f, 1.3f);
	stonework(b, { 34.4f, -30.6f, 14.3f }, { 19.4f, -30.6f, 14.3f }, 3.0f, 1.3f);
	stonework(b, { 19.4f, -48.4f, 14.3f }, { 34.4f, -48.4f, 14.3f }, 3.0f, 1.3f);
	stonework(b, { 14.0f, 50.6f, 12.2f }, { -26.8f, 50.6f, 12.2f }, 3.2f, 1.2f);
	stonework(b, { -26.0f, 51.0f, 12.0f }, { -26.0f, 32.0f, 16.8f }, 3.2f, 1.2f);
	razorWire(b, { { 36.0f, 54.6f, 6.2f }, { -39.2f, 54.6f, 6.2f }, { -39.2f, -52.7f, 6.2f }, { 36.0f, -52.7f, 6.2f } }, 3.8f);
	razorWire(b, { { 42.4f, 58.0f, 3.8f }, { 42.4f, 7.0f, 3.8f } }, 3.8f);
	razorWire(b, { { 42.4f, -31.0f, 3.8f }, { 42.4f, -57.0f, 3.8f } }, 3.8f);
	barricade(b, { 35.0f, 4.2f, g }, 74.0f, 7.0f, "1BARICADEX01");
	barricade(b, { 16.4f, 4.2f, g }, 100.0f, 6.0f, "1BARICADEX01");
}
void armsDealer(Builder &b) { armsDealer(b, false); }
void armsDealerFortified(Builder &b) { armsDealer(b, true); }

// The two leaves of its gate.
void armsGate(Builder &b)
{
	beginGLA(b);
	const Tint plank = { 0.40f, 0.18f, 0.09f, 0.85f, 0.0f, Wood }, rail = { 0.27f, 0.15f, 0.09f, 0.85f, 0.0f, Wood };
	static const char *const leaf[2] = { "DOOR02", "DOOR" };
	const float y0[2] = { -27.4f, -13.0f }, y1[2] = { -13.15f, 1.3f };
	for (int i = 0; i < 2; ++i)
	{
		b.on(leaf[i], leaf[i]);
		const float a = y0[i], c = y1[i], m = (a + c) * 0.5f, w = c - a;
		b.tint = plank;
		for (int k = 0; k < 6; ++k) // planks, one short of the others here and there
		{
			const float from = a + w * static_cast<float>(k) / 6.0f;
			b.box(7.45f, 7.95f, from + 0.06f, from + w / 6.0f - 0.06f, 0.35f + 0.12f * static_cast<float>((k * 2 + i) % 3), 15.4f, 0.06f);
		}
		b.tint = kBore;
		b.box(7.6f, 7.8f, a + 0.6f, c - 0.6f, 15.4f, 20.0f);
		b.tint = rail;
		b.box(7.3f, 8.15f, a, c, 20.0f, 21.1f, 0.08f);
		b.box(7.3f, 8.15f, a, c, 14.8f, 15.8f, 0.08f);
		b.box(7.3f, 8.15f, a, a + 1.0f, 0.2f, 20.0f, 0.08f);
		b.box(7.3f, 8.15f, c - 1.0f, c, 0.2f, 20.0f, 0.08f);
		b.tint = kOldIron;
		for (float side : { -1.0f, 1.0f })
		{
			const float x = side > 0.0f ? 7.95f : 7.45f;
			const V3 right = side > 0.0f ? kOnFront : kOnBack;
			for (float z : { 3.4f, 11.4f })
				b.plaque({ x, m, z }, right, kUp, w - 1.6f, 1.0f, 0.22f, 0.05f);
			b.plaque({ x, m, 7.4f }, right, kUp, { { -w * 0.42f, -3.6f }, { -w * 0.42f + 1.3f, -3.6f }, { w * 0.42f, 3.6f }, { w * 0.42f - 1.3f, 3.6f } }, 0.16f);
			for (int k = 0; k < 6; ++k) // the bars of its window
				b.plaque({ side > 0.0f ? 7.8f : 7.6f, a + 1.9f + (w - 3.8f) * static_cast<float>(k) / 5.0f, 17.9f }, right, kUp, 0.35f, 4.2f, 0.2f);
			b.plaque({ side > 0.0f ? 7.8f : 7.6f, m, 17.9f }, right, kUp, w - 2.0f, 0.35f, 0.26f);
		}
		b.tint = kGilt;
		b.turned({ 8.0f, i ? a + 2.0f : c - 2.0f, 9.4f }, { 8.6f, i ? a + 2.0f : c - 2.0f, 9.4f }, { { 0.0f, 0.3f }, { 0.5f, 0.75f }, { 1.0f, 0.6f } }, 8);
	}
}

// A rug with a pointed fringe, on a wall or a tent: at its middle.
void rug(Builder &b, V3 at, V3 right, V3 up, float w, float h)
{
	const V3 out = unit(cross(right, up));
	const Tint wine = { 0.26f, 0.09f, 0.09f, 0.95f, 0.0f, Cloth, 0.20f, 0.06f, 0.07f, 0.4f }, ochre = { 0.66f, 0.36f, 0.12f, 0.95f, 0.0f, Cloth, 0.56f, 0.29f, 0.10f, 0.4f };
	Line edge = { { -w * 0.5f, -h * 0.5f } };
	for (int i = 0; i < 5; ++i)
	{
		edge.push_back({ w * (-0.5f + (static_cast<float>(i) + 0.5f) * 0.2f), -h * 0.5f - 1.7f });
		edge.push_back({ w * (-0.5f + static_cast<float>(i + 1) * 0.2f), -h * 0.5f });
	}
	edge.push_back({ w * 0.5f, h * 0.5f });
	edge.push_back({ -w * 0.5f, h * 0.5f });
	b.tint = wine;
	b.plaque(at, right, up, edge, 0.3f);
	b.tint = ochre;
	b.plaque(at + out * 0.28f, right, up, w * 0.86f, h * 0.84f, 0.1f);
	b.tint = wine;
	b.plaque(at + out * 0.36f, right, up, w * 0.76f, h * 0.72f, 0.1f);
	auto round = [&](float k) { Line l; for (int i = 0; i < 12; ++i) { const float a = 0.5235988f * static_cast<float>(i); l.push_back({ w * 0.33f * k * std::cos(a), h * 0.33f * k * std::sin(a) }); } return l; };
	b.tint = ochre;
	b.plaque(at + out * 0.44f, right, up, round(1.0f), 0.1f);
	b.tint = { 0.72f, 0.60f, 0.42f, 0.95f, 0.0f, Smooth };
	b.plaque(at + out * 0.52f, right, up, { { -w * 0.15f, 0.0f }, { 0.0f, -h * 0.22f }, { w * 0.15f, 0.0f }, { 0.0f, h * 0.22f } }, 0.1f);
	b.tint = wine;
	b.plaque(at + out * 0.60f, right, up, { { -w * 0.07f, 0.0f }, { 0.0f, -h * 0.11f }, { w * 0.07f, 0.0f }, { 0.0f, h * 0.11f } }, 0.08f);
}
// A carpet over a rope, in three lengths on the game's joints; way: y and z from the rope down.
void carpet(Builder &b, float x0, float x1, const P2 way[4], const char *const joint[3], Tint border, Tint field)
{
	const Aside aside(b);
	for (int i = 0; i < 3; ++i)
	{
		b.on(joint[i], joint[i]);
		const V3 p = { 0.0f, way[i].x, way[i].y }, q = { 0.0f, way[i + 1].x, way[i + 1].y }, n = unit(cross(kFore, q - p)) * 0.13f, along = unit(p - q), mid = (p + q) * 0.5f + kFore * ((x0 + x1) * 0.5f);
		const float length = std::sqrt(dot(q - p, q - p)), w = x1 - x0;
		b.tint = border;
		b.block({ { p + kFore * x0 - n, p + kFore * x1 - n, p + kFore * x1 + n, p + kFore * x0 + n }, { q + kFore * x0 - n, q + kFore * x1 - n, q + kFore * x1 + n, q + kFore * x0 + n } });
		const float top = i == 0 ? length * 0.5f - 0.9f : length * 0.5f, low = i == 2 ? -length * 0.5f + 0.9f : -length * 0.5f, half = w * 0.5f - 0.8f;
		for (float side : { -1.0f, 1.0f })
		{
			const V3 right = side > 0.0f ? kFore : kAft, out = unit(cross(right, along));
			b.tint = field;
			b.plaque(mid + out * 0.13f, right, along, { { -half, low }, { half, low }, { half, top }, { -half, top } }, 0.06f);
			b.tint = border;
			if (i == 1)
				b.plaque(mid + out * 0.18f, right, along, { { -half * 0.55f, 0.0f }, { 0.0f, -length * 0.42f }, { half * 0.55f, 0.0f }, { 0.0f, length * 0.42f } }, 0.05f);
		}
	}
}

// The black market: a tower on four arches among stalls, a tent, a gallery and two houses.
void blackMarket(Builder &b, bool fortified)
{
	beginGLA(b);
	b.gives(13.0f, -7.4f, 14.0f);
	b.gives(24.0f, 22.0f, 14.0f);
	b.gives(-23.0f, -24.0f, 13.0f);
	const float g = 1.2f;
	b.tint = kPaving;
	{
		const Line plan = { { -34.4f, -34.6f }, { 11.6f, -34.6f }, { 11.6f, -6.8f }, { 32.6f, -6.8f }, { 32.6f, 10.6f }, { 34.6f, 10.6f }, { 34.6f, 34.4f }, { 11.6f, 34.4f }, { 11.6f, 22.0f }, { -5.2f, 22.0f }, { -5.2f, 34.6f }, { -34.4f, 34.6f } };
		b.loft({ flat(plan, 0.0f), flat(plan, g) }, false, false);
		for (const Line &l : { rect(-34.4f, 11.6f, -34.6f, 22.0f), rect(-34.4f, -5.2f, 22.0f, 34.6f), rect(11.6f, 32.6f, -6.8f, 10.6f), rect(11.6f, 34.6f, 10.6f, 34.4f) })
			b.face(flat(l, g));
	}

	// The tower: one walks through under it.
	const float cx = 4.25f, cy = 1.45f, w = 7.45f, thick = 2.4f, x0 = cx - w, x1 = cx + w, y0 = cy - w, y1 = cy + w;
	const Line arch = { { -4.0f, 8.8f }, { -3.4f, 11.4f }, { -1.9f, 13.4f }, { 0.0f, 14.6f }, { 1.9f, 13.4f }, { 3.4f, 11.4f }, { 4.0f, 8.8f } };
	gatedWall(b, { cx, y1, 0.0f }, kOnLeft, w, w, 19.6f, thick, arch);
	gatedWall(b, { cx, y0, 0.0f }, kFore, w, w, 19.6f, thick, arch);
	gatedWall(b, { x1, cy, 0.0f }, kOnFront, w - thick, w - thick, 19.6f, thick, arch);
	gatedWall(b, { x0, cy, 0.0f }, kOnBack, w - thick, w - thick, 19.6f, thick, arch);
	b.tint = kAdobe;
	const Line tower = rect(x0, x1, y0, y1);
	b.box(x0 + 0.3f, x1 - 0.3f, y0 + 0.3f, y1 - 0.3f, 17.6f, 19.6f);
	b.loft({ flat(tower, 19.6f), flat(tower, 32.2f) }, false, false);
	b.tint = kStainedWall;
	b.tint.blotch = 0.0f;
	b.loft({ flat(tower, 33.4f), flat(tower, 37.6f) }, false, false);
	b.tint = kAdobe;
	b.loft({ flat(tower, 38.8f), flat(tower, 41.4f), flat(grown(tower, -0.4f), 41.8f), flat(grown(tower, -1.1f), 41.8f), flat(grown(tower, -1.4f), 41.4f), flat(grown(tower, -1.4f), 39.6f) }, false, false);
	b.tint = kStainedWall;
	++b.shape;
	b.face(flat(grown(tower, -1.3f), 40.0f));
	for (float z : { 32.2f, 37.6f })
	{
		course(b, tower, z, z + 1.4f, 0.35f, kFaience);
		studs(b, grown(tower, 0.35f), z + 0.7f, 0.55f, 1.5f, kTile);
	}
	course(b, tower, 31.7f, 32.1f, 0.5f, kDarkWood);
	course(b, tower, 39.1f, 41.1f, 0.75f, kTeam);
	bandedDome(b, cx, cy, 5.7f, 40.0f, 3.9f, 9.6f, 4.2f, 30.0f);
	{
		const V3 at[4] = { { x1, cy, 0.0f }, { cx, y1, 0.0f }, { x0, cy, 0.0f }, { cx, y0, 0.0f } }, right[4] = { kOnFront, kOnLeft, kOnBack, kFore };
		for (int i = 0; i < 4; ++i)
		{
			const V3 out = unit(cross(right[i], kUp)), r = right[i];
			lancet(b, at[i] + kUp * 26.2f, r, 1.7f, 9.4f, fortified);
			b.tint = kBore; // an opening in the plaster, its shutter propped up; or pulled to
			b.plaque(at[i] + kUp * 35.3f, r, kUp, 4.0f, 3.6f, 0.1f);
			lit(b, at[i] + kUp * 35.3f + out * 0.1f, r, kUp, 3.6f, 3.2f);
			b.tint = kOldWood;
			const V3 hinge = at[i] + kUp * 37.4f + out * 0.3f, low = hinge + (fortified ? out * 0.5f - kUp * 4.0f : out * 3.0f - kUp * 2.7f), n = unit(cross(r, low - hinge)) * 0.2f;
			b.block({ { hinge - r * 2.3f - n, hinge + r * 2.3f - n, hinge + r * 2.3f + n, hinge - r * 2.3f + n }, { low - r * 2.3f - n, low + r * 2.3f - n, low + r * 2.3f + n, low - r * 2.3f + n } });
			if (!fortified)
				for (float s : { -2.0f, 2.0f })
					bar(b, at[i] + kUp * 33.6f + r * s + out * 0.2f, low + r * s, 0.13f);
		}
	}
	{
		static const char *const front[3] = { "MESH32", "MESH31", "MESH30" }, *const left[3] = { "MESH33", "MESH34", "MESH35" }, *const right[3] = { "MESH39", "MESH40", "MESH41" }, *const shop[3] = { "MESH26", "MESH24", "MESH25" };
		const V3 a[4] = { { 11.9f, 1.15f, 19.4f }, { 16.2f, 1.15f, 16.9f }, { 19.8f, 1.15f, 16.0f }, { 22.4f, 1.15f, 15.6f } }, c[4] = { { 4.35f, 9.0f, 19.4f }, { 4.35f, 13.4f, 16.9f }, { 4.35f, 17.0f, 16.0f }, { 4.35f, 19.6f, 15.4f } }, d[4] = { { 4.2f, -6.1f, 19.4f }, { 4.2f, -10.4f, 16.9f }, { 4.2f, -13.9f, 15.9f }, { 4.2f, -16.6f, 15.6f } }, e[4] = { { -15.6f, -23.9f, 17.0f }, { -10.4f, -23.9f, 15.2f }, { -6.9f, -23.9f, 14.0f }, { -4.6f, -23.9f, 13.2f } };
		awning(b, a, kLeft, 13.9f, front, g);
		awning(b, c, kFore, 13.9f, left, g);
		awning(b, d, kFore, 13.8f, right, g);
		awning(b, e, kLeft, 13.9f, shop, g);
	}

	// The house in front, on the left, under a roof of grey iron.
	const Line house = rect(12.8f, 33.4f, 11.8f, 32.4f);
	adobe(b, house, g, 16.4f);
	course(b, house, 13.6f, 16.0f, 0.5f, kTeam);
	leanTo(b, { 23.1f, 33.9f, 16.7f }, { 23.1f, 10.3f, 18.2f }, kFore, 23.4f, kGreyTin, 0.5f);
	chimney(b, 28.6f, 26.4f, 16.8f, 22.6f, 2.9f, 45.0f);
	slots(b, { 33.4f, 17.0f, 9.0f }, kOnFront, { 0.0f, 10.4f, 0.0f }, 2, 1.5f, 4.4f, fortified);
	slots(b, { 28.4f, 32.4f, 9.0f }, kOnLeft, { -10.8f, 0.0f, 0.0f }, 2, 1.5f, 4.4f, fortified);
	b.tint = kDarkWood;
	b.plaque({ 12.8f, 25.4f, g + 4.6f }, kOnBack, kUp, 4.6f, 9.2f, 0.45f, 0.1f);
	{
		const Aside aside(b);
		b.on("MESH22", "MESH22");
		board(b, { 23.4f, 11.5f, 11.4f }, kFore, 12.4f, 3.6f);
	}

	// The tent, open to the yard, its curtains tied back.
	{
		const V3 foot[4] = { { -14.4f, 34.0f, g }, { -32.2f, 34.0f, g }, { -32.2f, 13.6f, g }, { -14.4f, 13.6f, g } }, eave[4] = { { -16.0f, 32.0f, 17.4f }, { -30.4f, 32.0f, 17.4f }, { -30.4f, 14.9f, 17.4f }, { -16.0f, 14.9f, 17.4f } };
		const Tint cloth = { 0.45f, 0.31f, 0.22f, 0.95f, 0.0f, Cloth, 0.37f, 0.25f, 0.17f, 0.7f }, curtain = { 0.46f, 0.22f, 0.14f, 0.95f, 0.0f, Cloth, 0.38f, 0.17f, 0.11f, 0.4f };
		b.tint = cloth;
		for (int i = 0; i < 3; ++i)
		{
			const V3 p = foot[i], q = foot[i + 1], s = eave[i + 1], t = eave[i], n = unit(cross(q - p, t - p)) * 0.4f, m = mix3(mix3(p, q, 0.5f), mix3(t, s, 0.5f), 0.5f) * 1.0f - n * 0.9f;
			b.block({ { p, q, s, t }, { p - n, q - n, s - n, t - n } }, true, true);
			const V3 right = unit(q - p), up = unit(mix3(t, s, 0.5f) - mix3(p, q, 0.5f)); // a rug on each side
			rug(b, m + n * 2.3f + up * 2.4f, right, up, i == 1 ? 8.6f : 7.4f, 7.6f);
			b.tint = cloth;
		}
		b.tint = curtain;
		for (float s : { -1.0f, 1.0f })
		{
			const float y = s > 0.0f ? 33.2f : 14.0f, in = -s;
			auto fold = [&](float z, float from, float to, float x) { return Ring{ { x - 0.5f, y + in * from, z }, { x + 0.6f, y + in * (from * 0.6f + to * 0.4f), z }, { x - 0.1f, y + in * to, z }, { x - 0.9f, y + in * (from * 0.4f + to * 0.6f), z } }; };
			b.skin({ fold(g, -0.6f, 3.6f, -14.4f), fold(7.0f, 0.0f, 2.2f, -14.9f), fold(9.0f, 0.2f, 2.4f, -15.1f), fold(13.0f, 0.4f, 6.0f, -15.5f), fold(16.8f, 0.6f, 9.0f, -15.9f) }, true, true, 0.6f);
		}
		b.tint = { 0.66f, 0.42f, 0.12f, 0.95f, 0.0f, Cloth, 0.56f, 0.34f, 0.10f, 0.3f };
		for (float y : { 32.0f, 15.2f })
			b.box(-15.7f, -14.2f, y - 1.25f, y + 1.25f, 7.7f, 8.3f, 0.1f);
		auto ring = [&](float k, float z) { const float mx = -23.2f, my = 23.45f; return rectAt(mx - 7.7f * k, mx + 7.7f * k, my - 9.05f * k, my + 9.05f * k, z); };
		b.tint = cloth;
		b.skin({ ring(1.0f, 17.8f), ring(0.66f, 19.4f), ring(0.34f, 21.1f), ring(0.08f, 23.0f), ring(0.0f, 23.4f) }, true, false, 0.5f);
		b.tint = kPole;
		b.turned({ -23.2f, 23.45f, 23.0f }, { -23.2f, 23.45f, 25.0f }, { { 0.0f, 0.4f }, { 0.6f, 0.3f }, { 0.6f, 0.6f }, { 1.0f, 0.1f } }, 6);
		const Line eaves = rect(-30.6f, -15.8f, 14.7f, 32.2f);
		course(b, eaves, 15.4f, 17.5f, 0.45f, kTeam);
	}
	fruit(b, { -19.4f, 17.6f, g + 2.6f }, 0.0f, 0.0f, kOrange, 4.4f, 4.4f);
	crate(b, { -19.4f, 17.6f, g }, 4.0f, 4.0f, 2.5f, 0.0f, kOldWood);
	fruit(b, { -18.4f, 23.6f, g + 2.4f }, -14.0f, 0.0f, kLemon, 6.0f, 5.0f);
	fruit(b, { -18.4f, 30.0f, g + 2.4f }, -14.0f, 0.0f, kApple, 5.0f, 5.0f);
	b.tint = kOldWood;
	b.box(-20.8f, -16.2f, 20.6f, 32.4f, g, g + 2.4f, 0.1f);

	// The gallery between the tent and the house behind.
	b.tint = kAdobe;
	b.tint.blotch = 0.0f;
	for (float y : { 11.6f, 0.0f, -11.6f })
		for (float x : { -28.0f, -18.6f })
		{
			b.box(x - 1.3f, x + 1.3f, y - 1.3f, y + 1.3f, g - 0.2f, 15.0f, 0.2f);
			for (float s : { -1.0f, 1.0f })
				b.beam(s > 0.0f ? Line{ { y + 1.2f, 9.6f }, { y + 4.6f, 14.9f }, { y + 1.2f, 14.9f } } : Line{ { y - 1.2f, 9.6f }, { y - 1.2f, 14.9f }, { y - 4.6f, 14.9f } }, x - 0.9f, x + 0.9f);
		}
	b.tint = kOldWood;
	for (float x : { -28.0f, -18.6f })
		b.box(x - 0.9f, x + 0.9f, -14.4f, 14.4f, 14.8f, 15.8f);
	leanTo(b, { -30.6f, 0.1f, 15.7f }, { -16.4f, 0.1f, 17.0f }, kLeft, 28.8f, kGreyTin, 0.5f);
	drum(b, { -31.6f, 1.0f, g }, kTrunk, 2.3f, 6.6f);
	drum(b, { -24.4f, -6.0f, g }, { 0.40f, 0.20f, 0.12f, 0.6f, 0.1f, Smooth }, 2.0f, 6.0f);
	crate(b, { -23.0f, 6.0f, g }, 5.0f, 5.0f, 4.0f, 10.0f, kOldWood);

	// The house behind, on the right: four stout corners, cloth between them.
	const Line den = rect(-31.0f, -15.8f, -32.6f, -15.4f);
	housed(b, den, g, 17.0f, false);
	course(b, den, 13.8f, 16.0f, 0.4f, kTeam);
	{
		const std::vector<Stamp> was = b.stamps;
		b.stamps.clear();
		for (float x : { -31.0f, -15.8f })
			for (float y : { -32.6f, -15.4f })
				b.stamps.push_back({ b.part, { x, y, 0.0f } });
		b.tint = kAdobe;
		b.plate({ { -1.7f, -1.7f }, { 1.7f, -1.7f }, { 1.7f, 1.7f }, { -1.7f, 1.7f } }, g, 23.0f, 0.2f);
		b.tint = kMudBrick;
		b.plate({ { -2.0f, -2.0f }, { 2.0f, -2.0f }, { 2.0f, 2.0f }, { -2.0f, 2.0f } }, 22.8f, 23.8f, 0.2f);
		b.stamps = was;
		static const char *const top[4] = { "PLANE22", "MESH18", "MESH19", "MESH20" };
		const float y[5] = { -32.6f, -28.2f, -23.9f, -19.6f, -15.4f }, z[5] = { 22.6f, 22.4f, 22.2f, 22.3f, 22.5f };
		canopy(b, top, -31.4f, -15.4f, y, z, 1.9f);
	}
	archway(b, { -15.8f, -24.0f, g }, kOnFront, 5.6f, 10.6f, { 0.30f, 0.17f, 0.08f, 0.8f, 0.0f, Wood });
	if (fortified)
		boarded(b, { -14.8f, -24.0f, 7.0f }, kOnFront, 6.0f, 8.0f);
	slots(b, { -31.0f, -20.0f, 8.4f }, kOnBack, { 0.0f, -8.0f, 0.0f }, 2, 1.5f, 3.8f, fortified);
	slots(b, { -27.0f, -32.6f, 8.4f }, kFore, { 7.0f, 0.0f, 0.0f }, 2, 1.5f, 3.8f, fortified);

	// The fruit stall and an army's trunk beside it.
	{
		b.aim({ 4.6f, -21.4f, g }, 0.0f, -38.0f);
		b.tint = kOldWood;
		b.beam({ { -6.2f, 0.0f }, { 6.2f, 0.0f }, { 6.2f, 3.2f }, { -6.2f, 3.2f } }, -2.4f, 1.6f);
		b.level();
		const float a = -38.0f * 0.0174533f;
		const V3 along = { -std::sin(a), std::cos(a), 0.0f };
		const Tint goods[3] = { kLemon, kApple, kOrange };
		for (int i = 0; i < 3; ++i)
			fruit(b, V3{ 4.4f, -21.3f, g + 4.0f } + along * (4.4f * static_cast<float>(i - 1)), -24.0f, -38.0f, goods[i], 4.2f, 5.6f);
		fruit(b, { 9.6f, -17.0f, g }, 0.0f, 20.0f, kOrange, 4.0f, 3.6f);
	}
	b.aim({ -3.2f, -25.2f, g }, 0.0f, 12.0f);
	b.tint = kTrunk;
	b.box(-2.6f, 2.6f, -2.4f, 2.4f, 0.0f, 5.4f, 0.3f);
	b.tint = { 0.14f, 0.24f, 0.21f, 0.5f, 0.2f, Smooth };
	for (float z : { 0.6f, 4.0f })
		b.box(-2.8f, 2.8f, -2.6f, 2.6f, z, z + 0.7f, 0.1f);
	b.level();

	// The rope from the house to the tent, two carpets on it.
	{
		const Aside aside(b);
		b.on("LINECLOTHES", "LINECLOTHES");
		b.tint = { 0.52f, 0.46f, 0.36f, 0.9f, 0.0f, Smooth };
		const V3 way[7] = { { 13.6f, 30.0f, 13.7f }, { 8.8f, 30.5f, 12.2f }, { 3.2f, 31.0f, 11.5f }, { -2.4f, 31.5f, 11.2f }, { -8.8f, 31.9f, 11.4f }, { -13.0f, 32.2f, 12.3f }, { -16.6f, 32.4f, 13.7f } };
		for (int i = 0; i < 6; ++i)
			bar(b, way[i], way[i + 1], 0.36f);
	}
	{
		static const char *const one[3] = { "BANNERB04", "BANNERB05", "BANNERB06" }, *const two[3] = { "BANNERB01", "BANNERB02", "BANNERB03" };
		const P2 a[4] = { { 30.8f, 12.0f }, { 31.8f, 8.5f }, { 32.4f, 5.3f }, { 32.1f, 2.0f } }, c[4] = { { 31.7f, 11.6f }, { 32.5f, 8.9f }, { 33.8f, 6.7f }, { 35.1f, 4.4f } };
		carpet(b, 3.4f, 8.7f, a, one, { 0.42f, 0.13f, 0.17f, 0.95f, 0.0f, Cloth, 0.34f, 0.10f, 0.14f, 0.3f }, { 0.20f, 0.33f, 0.36f, 0.95f, 0.0f, Cloth, 0.16f, 0.27f, 0.30f, 0.3f });
		carpet(b, -8.6f, -4.4f, c, two, { 0.60f, 0.46f, 0.24f, 0.95f, 0.0f, Cloth, 0.50f, 0.38f, 0.19f, 0.3f }, { 0.27f, 0.16f, 0.12f, 0.95f, 0.0f, Cloth, 0.21f, 0.12f, 0.09f, 0.3f });
	}

	if (!fortified)
		return;
	stonework(b, { 37.6f, 39.2f, 0.0f }, { -37.6f, 39.2f, 0.0f }, 4.2f, 1.7f);
	stonework(b, { -37.6f, 39.8f, 0.0f }, { -37.6f, -37.8f, 0.0f }, 4.2f, 1.7f);
	stonework(b, { -38.2f, -37.4f, 0.0f }, { 14.0f, -37.4f, 0.0f }, 4.2f, 1.7f);
	stonework(b, { 38.0f, 38.6f, 0.0f }, { 41.4f, 14.0f, 0.0f }, 4.2f, 1.7f);
	stonework(b, { 38.6f, 13.0f, 0.0f }, { 35.4f, -7.0f, 0.0f }, 4.2f, 1.7f);
	razorWire(b, { { 36.6f, 39.2f, 3.8f }, { -37.6f, 39.2f, 3.8f }, { -37.6f, -37.4f, 3.8f }, { 13.0f, -37.4f, 3.8f } }, 4.2f);
	razorWire(b, { { 38.0f, 38.0f, 3.8f }, { 41.2f, 14.6f, 3.8f } }, 4.2f);
	razorWire(b, { { 38.4f, 12.4f, 3.8f }, { 35.6f, -6.4f, 3.8f } }, 4.2f);
	barricade(b, { 24.6f, -14.6f, 0.0f }, 44.0f, 11.0f, "BARICADEX01");
	barricade(b, { 18.4f, -29.6f, 0.0f }, 20.0f, 9.0f, "BARICADEX01");
}
void blackMarket(Builder &b) { blackMarket(b, false); }
void blackMarketFortified(Builder &b) { blackMarket(b, true); }

// The supply stash: a store one walks through, a domed tower, a tank, a tall post where goods are left.
void supplyStash(Builder &b, bool fortified)
{
	beginGLA(b);
	b.gives(30.0f, 39.6f, 17.0f);
	b.gives(-8.0f, -8.0f, 16.0f);
	b.gives(-20.0f, -32.0f, 10.0f);
	const float g = 0.5f;
	b.tint = kBeaten;
	{
		const Line plan = { { -31.0f, -23.0f }, { -28.6f, -23.0f }, { -28.6f, -42.0f }, { 5.0f, -42.0f }, { 5.0f, -30.0f }, { 24.6f, -30.0f }, { 24.6f, -21.4f }, { 31.0f, -21.4f }, { 31.0f, 40.0f }, { -31.0f, 40.0f } };
		b.loft({ flat(plan, 0.0f), flat(plan, g) }, false, false);
		for (const Line &l : { rect(-31.0f, 24.6f, -21.4f, 40.0f), rect(24.6f, 31.0f, -21.4f, 40.0f), rect(-31.0f, -28.6f, -23.0f, -21.4f), rect(-28.6f, 5.0f, -42.0f, -21.4f), rect(5.0f, 24.6f, -30.0f, -21.4f) })
			b.face(flat(l, g));
	}
	b.tint = kPaving;
	b.plate({ { 22.0f, -21.0f }, { 30.6f, -21.0f }, { 30.6f, 17.4f }, { 22.0f, 17.4f } }, g - 0.2f, g + 0.14f, 0.1f);
	b.plate({ { -9.0f, 11.0f }, { 9.6f, 11.0f }, { 9.6f, 32.0f }, { -9.0f, 32.0f } }, g - 0.2f, g + 0.14f, 0.1f);
	b.plate({ { -27.8f, -41.4f }, { 4.4f, -41.4f }, { 4.4f, -19.6f }, { -27.8f, -19.6f } }, g - 0.2f, g + 0.14f, 0.1f);
	yardWall(b, { { 29.0f, 40.2f }, { -30.2f, 40.2f }, { -30.2f, -25.6f } }, 0.0f, 9.6f);

	// The store, hollow: in at the front, out on the right.
	const float x0 = -15.9f, x1 = 22.6f, y0 = -19.9f, y1 = 11.3f, eaves = 23.0f, thick = 2.0f;
	auto gate = [](float half) { return Line{ { -half, 9.4f }, { -half * 0.8f, 12.0f }, { -half * 0.42f, 13.7f }, { 0.0f, 14.6f }, { half * 0.42f, 13.7f }, { half * 0.8f, 12.0f }, { half, 9.4f } }; };
	gatedWall(b, { x1, -3.4f, 0.0f }, kOnFront, -3.4f - y0, y1 + 3.4f, eaves, thick, gate(5.4f));
	gatedWall(b, { 4.2f, y0, 0.0f }, kFore, 4.2f - x0, x1 - thick - 4.2f, eaves, thick, gate(5.0f));
	b.tint = kAdobe;
	b.box(x0, x0 + thick, y0 + thick, y1, 0.2f, eaves);
	b.box(x0 + thick, x1 - thick, y1 - thick, y1, 0.2f, eaves);
	b.tint = kMudBrick; // the arches' stones
	auto surround = [&](V3 at, V3 right, float half) {
		const V3 r = unit(right);
		for (float s : { -1.0f, 1.0f })
			b.plaque(at + r * (s * (half + 0.7f)) + kUp * 4.7f, right, kUp, 1.5f, 9.4f, 0.4f, 0.1f);
		const Line inner = gate(half);
		auto outer = [&](size_t i) { const float k = 1.0f + 1.5f / half; return P2{ inner[i].x * k, 9.4f + (inner[i].y - 9.4f) * (1.0f + 1.5f / 5.2f) }; };
		for (size_t i = 0; i < 6u; ++i)
			b.plaque(at, right, kUp, { inner[i + 1u], outer(i + 1u), outer(i), inner[i] }, 0.4f);
	};
	surround({ x1, -3.4f, 0.0f }, kOnFront, 5.4f);
	surround({ 4.2f, y0, 0.0f }, kFore, 5.0f);
	b.tint = kTar;
	b.box(x0 + 1.0f, x1 - 1.0f, y0 + 1.0f, y1 - 1.0f, 20.6f, 21.2f);
	b.tint = kGloom; // dark inside
	b.box(x0 + thick, x1 - thick, y0 + thick, y1 - thick, g, g + 0.3f);
	b.plaque({ x0 + thick, (y0 + y1) * 0.5f, 10.5f }, kOnFront, kUp, y1 - y0 - thick * 2.0f, 20.0f, 0.1f);
	b.plaque({ (x0 + x1) * 0.5f, y1 - thick, 10.5f }, kFore, kUp, x1 - x0 - thick * 2.0f, 20.0f, 0.1f);
	b.tint = kOldWood;
	for (float x : { -8.0f, 2.0f, 12.0f })
		b.box(x - 0.6f, x + 0.6f, y0 + 1.0f, y1 - 1.0f, 19.4f, 20.8f);
	crate(b, { -9.0f, 4.6f, g }, 7.0f, 6.0f, 6.0f, 0.0f, kOldWood); // what is stored in it
	crate(b, { -9.0f, -10.0f, g }, 6.0f, 6.0f, 5.0f, 8.0f, kGreenWood);
	const Line store = rect(x0, x1, y0, y1);
	Tint upper = kAdobe;
	upper.blotch = 0.0f;
	parapet(b, store, eaves, 27.0f, { rect(x0 + 1.4f, x1 - 1.4f, y0 + 1.4f, y1 - 1.4f) }, 23.2f, upper);
	course(b, store, 20.9f, 22.9f, 0.75f, kTeam);
	course(b, store, 25.0f, 26.4f, 0.35f, kDarkWood);
	Tint stud = kGilt;
	stud.kind = Bare;
	studs(b, grown(store, 0.35f), 25.7f, 0.5f, 1.8f, stud);
	slots(b, { x1, 6.6f, 8.6f }, kOnFront, { 0.0f, 0.0f, 0.0f }, 1, 1.9f, 4.4f, fortified);
	slots(b, { 17.4f, y1, 8.6f }, kOnLeft, { -28.0f, 0.0f, 0.0f }, 2, 1.9f, 4.4f, fortified);
	slots(b, { x0, 5.0f, 9.0f }, kOnBack, { 0.0f, -17.0f, 0.0f }, 2, 1.9f, 4.4f, fortified);
	slots(b, { -10.0f, y0, 9.0f }, kFore, { 24.6f, 0.0f, 0.0f }, 2, 1.9f, 4.4f, fortified);
	b.tint = kDarkWood; // a door under the cloth at the side
	b.plaque({ 1.0f, y1, g + 5.0f }, kOnLeft, kUp, 6.0f, 10.0f, 0.45f, 0.1f);
	chest(b, { 13.0f, -9.8f, 23.2f }, 7.0f, 9.6f, 6.2f, 0.0f, kGreenWood);
	airUnit(b, 3.4f, 9.6f, 0.8f, 7.6f, 23.2f, 4.2f);
	airUnit(b, -12.8f, -6.8f, 0.8f, 7.6f, 23.2f, 4.2f);
	b.tint = kOldIron;
	b.tint.rust = 0.9f;
	for (float y : { 3.0f, 5.8f })
		b.rod({ -7.2f, y, 24.8f }, { 3.8f, y, 24.8f }, 0.75f, 8);
	chimney(b, -10.6f, -14.8f, 23.0f, 28.6f, 2.2f, 45.0f);

	// The tower and its dome.
	const Line tower = rect(9.2f, 28.6f, 17.4f, 38.2f);
	adobe(b, tower, g, 27.0f);
	b.tint = { 0.34f, 0.24f, 0.12f, 0.85f, 0.0f, Boards };
	b.plate(grown(tower, 0.6f), 26.8f, 27.7f, 0.15f);
	bandedDome(b, 18.7f, 27.8f, 8.2f, 27.6f, 2.8f, 10.4f, 5.8f, 30.0f);
	slots(b, { 28.6f, 26.0f, 14.4f }, kOnFront, { 0.0f, 0.0f, 0.0f }, 1, 2.6f, 5.4f, fortified);
	slots(b, { 24.4f, 38.2f, 14.6f }, kOnLeft, { -11.0f, 0.0f, 0.0f }, 2, 1.5f, 6.2f, fortified);
	slots(b, { 9.2f, 33.0f, 14.6f }, kOnBack, { 0.0f, 0.0f, 0.0f }, 1, 1.5f, 6.2f, fortified);
	slots(b, { 25.0f, 17.4f, 14.4f }, kFore, { 0.0f, 0.0f, 0.0f }, 1, 1.9f, 4.6f, fortified);

	{
		static const char *const front[3] = { "TARP01", "TARP02", "TARP03" }, *const side[3] = { "OBJECT03", "OBJECT03", "OBJECT03" };
		const V3 a[4] = { { 23.2f, -4.2f, 21.2f }, { 30.9f, -4.2f, 16.8f }, { 37.1f, -4.2f, 15.4f }, { 41.2f, -4.2f, 14.8f } }, c[4] = { { 1.0f, 11.8f, 19.9f }, { 1.0f, 18.6f, 16.0f }, { 1.0f, 25.2f, 14.2f }, { 1.0f, 30.9f, 13.4f } };
		signedCloth(b, a, kLeft, 17.8f, front, 0.0f, 10.4f, 6.6f);
		signedCloth(b, c, kAft, 16.9f, side, g, 10.8f, 6.4f);
	}

	// The tall post, papers pasted on it.
	ringedPost(b, 30.6f, -34.0f, 0.0f, 31.0f, 2.9f);
	b.tint = { 0.78f, 0.68f, 0.16f, 0.9f, 0.0f, Smooth };
	for (int i = 0; i < 3; ++i)
	{
		const float a = (60.0f * static_cast<float>(i) - 45.0f) * 0.0174533f;
		const V3 out = { std::cos(a), std::sin(a), 0.03f }, right = unit(cross(kUp, out)), up = unit(cross(out, right));
		b.plaque(V3{ 30.6f, -34.0f, 10.4f + 1.6f * static_cast<float>(i % 2) } + unit(out) * 2.68f, right, up, 1.7f, 2.4f, 0.14f);
	}

	// The tank and the shed it stands by.
	b.tint = kWhiteTin;
	b.tint.rust = 0.75f;
	b.turned({ -3.2f, -32.0f, g }, { -3.2f, -32.0f, 11.6f }, { { 0.0f, 5.8f }, { 0.06f, 5.8f }, { 0.07f, 6.0f }, { 0.12f, 6.0f }, { 0.13f, 5.8f }, { 0.48f, 5.8f }, { 0.49f, 6.0f }, { 0.54f, 6.0f }, { 0.55f, 5.8f }, { 0.88f, 5.8f }, { 0.89f, 6.0f }, { 0.94f, 5.9f }, { 1.0f, 1.0f } }, 18);
	b.tint = kRed;
	b.turned({ -3.2f, -32.0f, 11.4f }, { -3.2f, -32.0f, 12.6f }, { { 0.0f, 1.2f }, { 0.7f, 1.2f }, { 1.0f, 0.7f } }, 10);
	b.tint = kOldIron;
	pipe(b, { { -8.4f, -32.0f, 9.0f }, { -13.4f, -32.0f, 9.0f } }, 0.9f, 8);
	adobe(b, rect(-26.4f, -12.8f, -38.8f, -26.0f), g, 13.8f, kAdobeDark);
	leanTo(b, { -19.6f, -39.4f, 13.4f }, { -19.6f, -25.2f, 14.6f }, kFore, 15.0f, kGreyTin, 0.5f);
	b.tint = kDarkWood;
	b.plaque({ -18.4f, -38.8f, g + 4.8f }, kFore, kUp, 5.0f, 9.6f, 0.45f, 0.1f);
	if (fortified)
	{
		boarded(b, { -18.4f, -39.2f, 6.0f }, kFore, 5.0f, 7.0f);
		boarded(b, { 9.8f, y0 - 0.4f, 7.0f }, kFore, 1.0f, 8.0f);
	}

	// Goods: what has come in, what goes out.
	const Tint grey = { 0.30f, 0.37f, 0.38f, 0.55f, 0.15f, Smooth };
	chest(b, { 33.4f, 22.6f, 0.0f }, 6.8f, 7.0f, 7.4f, 0.0f, grey);
	drum(b, { 32.4f, 31.0f, 0.0f }, kTrunk, 2.3f, 6.6f);
	chest(b, { 29.0f, -19.6f, 0.0f }, 7.0f, 7.0f, 7.4f, 34.0f, { 0.46f, 0.37f, 0.22f, 0.88f, 0.0f, Wood });
	chest(b, { 20.6f, -26.4f, 0.0f }, 7.2f, 9.4f, 6.8f, 0.0f, kOldWood);
	drum(b, { 19.0f, -34.4f, 0.0f }, kTrunk, 2.3f, 6.6f);
	chest(b, { -16.0f, 33.6f, g }, 7.4f, 9.6f, 5.8f, -18.0f, kGreenWood);
	chest(b, { -25.0f, 33.6f, g }, 7.0f, 9.6f, 5.8f, 0.0f, kGreenWood);
	chest(b, { -21.6f, 23.4f, g }, 9.4f, 7.0f, 6.6f, 0.0f, kOldWood);
	drum(b, { -20.0f, 15.0f, g }, { 0.40f, 0.20f, 0.12f, 0.6f, 0.1f, Smooth }, 2.0f, 6.0f);

	if (!fortified)
		return;
	const float back = -34.8f, left = 44.2f, right = -44.2f;
	stonework(b, { 40.0f, left, 0.0f }, { back - 0.8f, left, 0.0f }, 4.6f, 1.7f);
	stonework(b, { back, left + 0.6f, 0.0f }, { back, right - 0.6f, 0.0f }, 4.6f, 1.7f);
	stonework(b, { back - 0.8f, right, 0.0f }, { 10.0f, right, 0.0f }, 4.6f, 1.7f);
	stonework(b, { 39.4f, left + 0.8f, 0.0f }, { 41.2f, 16.0f, 0.0f }, 4.6f, 1.7f);
	razorWire(b, { { 39.0f, left, 4.2f }, { back, left, 4.2f }, { back, right, 4.2f }, { 9.4f, right, 4.2f } }, 4.2f);
	razorWire(b, { { 39.6f, left - 0.6f, 4.2f }, { 41.0f, 16.8f, 4.2f } }, 4.2f);
	razorWire(b, { { x1 - 0.8f, y1 - 0.8f, 26.8f }, { x1 - 0.8f, y0 + 0.8f, 26.8f }, { x0 + 0.8f, y0 + 0.8f, 26.8f }, { x0 + 0.8f, y1 - 0.8f, 26.8f }, { x1 - 0.8f, y1 - 0.8f, 26.8f } }, 4.0f);
	razorWire(b, { { 28.4f, 38.0f, 27.6f }, { 28.4f, 17.6f, 27.6f }, { 9.4f, 17.6f, 27.6f }, { 9.4f, 38.0f, 27.6f }, { 28.4f, 38.0f, 27.6f } }, 3.6f);
	const float nest = 23.1f; // a nest of stones on the store's roof
	stonework(b, { 4.6f, -1.6f, nest }, { 4.6f, -18.0f, nest }, 5.4f, 1.6f);
	stonework(b, { -7.4f, -18.0f, nest }, { -7.4f, -1.6f, nest }, 5.4f, 1.6f);
	stonework(b, { 5.2f, -2.2f, nest }, { -8.0f, -2.2f, nest }, 5.4f, 1.6f);
	stonework(b, { -8.0f, -17.4f, nest }, { 5.2f, -17.4f, nest }, 5.4f, 1.6f);
	for (float y : { -38.6f, -26.2f })
		stonework(b, { -12.4f, y, y < -30.0f ? 13.8f : 14.8f }, { -26.8f, y, y < -30.0f ? 13.8f : 14.8f }, 3.4f, 1.2f);
	stonework(b, { -13.0f, -26.0f, 14.6f }, { -13.0f, -38.8f, 13.7f }, 3.4f, 1.2f);
	stonework(b, { -26.2f, -38.8f, 13.7f }, { -26.2f, -26.0f, 14.6f }, 3.4f, 1.2f);
	barricade(b, { 37.4f, 13.4f, 0.0f }, 16.0f, 6.0f, "1BARICADEX01");
	barricade(b, { 24.6f, -39.4f, 0.0f }, 62.0f, 7.0f, "1BARICADEX01");
	barricade(b, { 13.6f, -39.4f, 0.0f }, 100.0f, 5.0f, "1BARICADEX01");
}
void supplyStash(Builder &b) { supplyStash(b, false); }
void supplyStashFortified(Builder &b) { supplyStash(b, true); }

// A vane broken off a wind engine, tumbling: a trough of patched tin, its tip in the team's colour.
void windVane(Builder &b)
{
	beginGLA(b);
	b.plates = 0.4f;
	const V3 a = { -0.4f, -5.4f, 5.2f }, c = { 0.6f, 3.4f, -3.2f }, tip = { 0.9f, 5.0f, -4.7f }, along = unit(c - a), flat0 = unit(cross(along, kFore)), across = unit(cross(flat0, along));
	auto rib = [&](V3 at, float half, float twist, float thick) {
		const float t = twist * 0.0174533f;
		const V3 u = flat0 * std::cos(t) + across * std::sin(t), n = unit(cross(along, u));
		return Ring{ at - u * half - n * (half * 0.30f), at - n * thick, at + u * half - n * (half * 0.30f), at + u * (half * 0.97f) - n * (half * 0.30f - thick * 0.7f), at + n * thick, at - u * (half * 0.97f) - n * (half * 0.30f - thick * 0.7f) };
	};
	b.on("MESH01", "MESH01");
	b.tint = { 0.62f, 0.58f, 0.49f, 0.6f, 0.2f, Sheet, 0.46f, 0.36f, 0.26f, 0.13f, 0.6f };
	const float half[5] = { 1.5f, 1.8f, 2.1f, 2.35f, 2.5f };
	std::vector<Ring> rings;
	for (int i = 0; i < 5; ++i)
		rings.push_back(rib(mix3(a, c, static_cast<float>(i) / 4.0f), half[i], 26.0f - 9.0f * static_cast<float>(i), 0.12f));
	b.block(rings);
	b.tint = kOldIron; // its spar, snapped off, and three ribs
	b.rod(a - along * 1.0f, c + along * 1.2f, 0.26f, 8);
	for (int i = 1; i < 5; ++i)
		b.block({ rib(mix3(a, c, static_cast<float>(i) / 4.0f) - along * 0.14f, half[i] * 1.03f, 26.0f - 9.0f * static_cast<float>(i), 0.26f), rib(mix3(a, c, static_cast<float>(i) / 4.0f) + along * 0.14f, half[i] * 1.03f, 26.0f - 9.0f * static_cast<float>(i), 0.26f) });
	b.on("HOUSECOLOR01", "HOUSECOLOR01");
	b.tint = kTeam;
	b.block({ rib(c + along * 0.1f, 2.54f, -10.0f, 0.14f), rib(tip, 2.6f, -14.0f, 0.14f) });
}

// The flag they raise over what they have taken.
void takenFlagGLA(Builder &b)
{
	beginGLA(b);
	static const char *const joint[3] = { "HOUSECOLOR07", "HOUSECOLOR09", "HOUSECOLOR08" };
	const V3 at[4] = { { -47.9f, -55.5f, 41.2f }, { -43.0f, -56.8f, 41.2f }, { -39.0f, -58.6f, 41.3f }, { -34.9f, -59.2f, 41.6f } };
	{
		const Aside aside(b);
		b.on("OBJECT35", "OBJECT35");
		b.tint = kChalk;
		b.turned({ -48.2f, -55.4f, 40.6f }, { -48.2f, -55.4f, 51.0f }, { { 0.0f, 0.42f }, { 0.93f, 0.34f }, { 0.93f, 0.62f }, { 0.97f, 0.62f }, { 1.0f, 0.2f } }, 10);
		for (int i = 0; i < 3; ++i)
		{
			b.on(joint[i], joint[i]);
			b.tint = kTeam;
			auto edge = [&](V3 p) { return Ring{ { p.x, p.y - 0.12f, p.z }, { p.x, p.y + 0.12f, p.z }, { p.x, p.y + 0.12f, p.z + 8.2f }, { p.x, p.y - 0.12f, p.z + 8.2f } }; };
			b.block({ edge(at[i]), edge(at[i + 1]) });
		}
	}
	const V3 middle = kUp * 4.1f, way[4] = { at[0] + middle, at[1] + middle, at[2] + middle, at[3] + middle };
	const Tint ink = { 0.06f, 0.06f, 0.05f, 0.95f, 0.0f, Smooth };
	const float right[4] = { 1.0f, 0.0f, 0.0f, 1.0f }, left[4] = { -1.0f, 0.0f, 0.0f, 1.0f };
	printed(b, way, kUp, joint, 6.7f, 3.5f, right, kRight, 0.18f, ink);
	printed(b, way, kUp, joint, 6.7f, 3.5f, left, kLeft, 0.18f, ink);
}
}

const std::vector<Design> &designsGLABase()
{
	static const std::vector<Design> s_designs = {
		bright(1.80f, { "ubbarracks", {}, {}, {}, barracks, false, true, 4096u }),
		bright(1.89f, { "ubbarrkseg", {}, {}, {}, barracksFortified, false, true, 4096u }),
		bright(1.86f, { "ubcmdhq", {}, {}, {}, commandCentre, false, true, 4096u }),
		bright(1.86f, { "ubcmdhqc", {}, {}, {}, commandToxin, false, true, 4096u }),
		bright(1.86f, { "ubcmdhqd", {}, {}, {}, commandDemolition, false, true, 4096u }),
		bright(1.86f, { "ubcmdhqs", {}, {}, {}, commandStealth, false, true, 4096u }),
		bright(1.98f, { "ubcmdhqeg", {}, {}, {}, commandFortified, false, true, 4096u }),
		bright(1.98f, { "ubcmdhqce", {}, {}, {}, commandToxinFortified, false, true, 4096u }),
		bright(1.98f, { "ubcmdhqde", {}, {}, {}, commandDemolitionFortified, false, true, 4096u }),
		bright(1.98f, { "ubcmdhqse", {}, {}, {}, commandStealthFortified, false, true, 4096u }),
		bright(1.91f, { "ubarmdeal", {}, {}, {}, armsDealer, false, true, 4096u }),
		bright(2.01f, { "ubarmdleg", {}, {}, {}, armsDealerFortified, false, true, 4096u }),
		bright(1.74f, { "ubarmdeal_a7", {}, {}, {}, armsGate, false, true, 1024u }),
		bright(1.80f, { "ubblackmkt", {}, {}, {}, blackMarket, false, true, 4096u }),
		bright(1.89f, { "ubblkmkteg", {}, {}, {}, blackMarketFortified, false, true, 4096u }),
		bright(1.76f, { "ubsupply", {}, {}, {}, supplyStash, false, true, 4096u }),
		bright(1.86f, { "ubspplyeg", {}, {}, {}, supplyStashFortified, false, true, 4096u }),
		bright(1.74f, { "ubpwrplant_d1", {}, {}, {}, windVane, true, false, 512u }),
		bright(1.65f, { "ocflaggla", {}, {}, {}, takenFlagGLA, false, true, 512u }),
	};
	return s_designs;
}

}
}
}
