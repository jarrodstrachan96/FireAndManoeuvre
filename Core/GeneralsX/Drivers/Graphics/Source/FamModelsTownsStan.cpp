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

// FILE: FamModelsTownsStan.cpp /////////////////////////////////////////////////////
// Fire & Manoeuvre: the towns of central Asia; see FamModel.h. Cream and ochre plaster stained by
// the wind, arched windows with leaves of wood, domes of gilt and mosaic, faded awnings, the heavy
// stone of the old ministries, and one modern hotel of brick and violet glass.
/////////////////////////////////////////////////////////////////////////////////

// GeneralsX @feature Jarrod Strachan 24/12/2026 New models: the towns of central Asia.
#include "FamModelKitTowns.h"

namespace GeneralsX
{
namespace Graphics
{
namespace FamModel
{
namespace
{
const Tint kTrimStone = { 0.72f, 0.70f, 0.64f, 0.85f, 0.0f, Plaster },
	kDarkPane = { 0.075f, 0.085f, 0.10f, 0.12f }, kBluePane = { 0.12f, 0.20f, 0.29f, 0.10f }, kLeafWood = { 0.43f, 0.305f, 0.155f, 0.85f, 0.0f, Wood }, kRoofDust = { 0.385f, 0.37f, 0.335f, 0.95f, 0.0f, Deck }, kRoofTar = { 0.225f, 0.215f, 0.215f, 0.95f, 0.0f, Deck }, kRoofBrown = { 0.30f, 0.265f, 0.22f, 0.95f, 0.0f, Deck },
	kBlueBrick = { 0.20f, 0.215f, 0.40f, 0.8f, 0.0f, Brick, 0.13f, 0.14f, 0.24f }, kFrieze = { 0.30f, 0.37f, 0.47f, 0.6f, 0.0f, Plaster }, kWarmGilt = { 0.60f, 0.49f, 0.23f, 0.45f, 0.3f, Smooth, 0.50f, 0.36f, 0.16f, 1.3f }, kWroughtIron = { 0.095f, 0.095f, 0.105f, 0.55f, 0.0f, Plaster }, kPlainBrass = { 0.74f, 0.55f, 0.20f, 0.35f, 0.6f };
const V3 kWarmLamp = { 1.0f, 0.84f, 0.48f };

Tint shaded(Tint t, float k) { t.r *= k; t.g *= k; t.b *= k; t.r2 *= k; t.g2 *= k; t.b2 *= k; return t; }
WallSide wallOf(V3 from, V3 to) { const V3 d = to - from; return { from, unit(d), std::sqrt(dot(d, d)) }; }
WallSide sideOf(Facing f, const float box[4]) { return sideOf(f, box[0], box[1], box[2], box[3]); }
Line planOf(const float box[4]) { return rect(box[0], box[1], box[2], box[3]); }

// ---- Pieces ----

// The outline of an opening with a round head, from the middle of its foot: w wide, h to the crown, the head so high; larger by g.
Line archOf(float w, float h, float head, float g = 0.0f, int n = 6)
{
	Line l = { { -w * 0.5f - g, 0.0f }, { w * 0.5f + g, 0.0f } };
	for (int i = 0; i <= n; ++i)
	{
		const float a = 3.1415927f * static_cast<float>(i) / static_cast<float>(n);
		l.push_back({ (w * 0.5f + g) * std::cos(a), h - head + (head + g) * std::sin(a) });
	}
	return l;
}
void pane(Builder &b, V3 at, V3 right, const Line &shape)
{
	Ring r;
	for (P2 p : shape)
		r.push_back(at + right * p.x + kUp * p.y);
	++b.shape;
	b.face(r);
}
// Arched windows of one kind; at: the middles of their feet. leaves: at which of them wooden shutters are closed.
struct Arch { float w, h, head; int posts = 1, rails = 1; Tint stone = kTrimStone, glass = kDarkPane, frame = kBlackFrame; float band = 0.75f; bool sill = true, key = false; };
void arches(Builder &b, const WallSide &s, const Spots &at, const Arch &a, uint32_t lamps = kAll, uint32_t leaves = 0u, Tint wood = kLeafWood)
{
	const V3 o = s.at(at[0].x, at[0].y), out = s.out();
	put(b, s, at);
	b.tint = a.stone;
	b.plaque(o, s.right, kUp, archOf(a.w, a.h, a.head, a.band), 0.35f);
	if (a.sill)
		b.plaque(o - kUp * 0.3f, s.right, kUp, a.w + a.band * 2.0f + 0.7f, 0.7f, 0.85f);
	if (a.key)
		b.plaque(o + kUp * (a.h + a.band * 0.4f), s.right, kUp, { { -0.55f, -0.9f }, { 0.55f, -0.9f }, { 0.85f, 1.1f }, { -0.85f, 1.1f } }, 0.7f);
	b.tint = a.glass;
	pane(b, o + out * 0.39f, s.right, archOf(a.w, a.h, a.head));
	b.tint = a.frame;
	for (int i = 1; i <= a.posts; ++i)
	{
		const float x = a.w * (static_cast<float>(i) / static_cast<float>(a.posts + 1) - 0.5f);
		b.plaque(o + out * 0.36f + s.right * x + kUp * (a.h * 0.48f), s.right, kUp, 0.32f, a.h * 0.96f - (a.posts > 1 ? a.head * 0.3f : 0.0f), 0.2f);
	}
	for (int i = 1; i <= a.rails; ++i)
		b.plaque(o + out * 0.36f + kUp * ((a.h - a.head) * static_cast<float>(i) / static_cast<float>(a.rails)), s.right, kUp, a.w, 0.32f, 0.18f);
	if (leaves != 0u)
	{
		put(b, s, at, leaves);
		if (!b.stamps.empty())
		{
			b.tint = wood;
			b.plaque(o + out * 0.36f, s.right, kUp, archOf(a.w * 0.96f, a.h * 0.97f, a.head * 0.96f), 0.34f);
			b.tint = shaded(wood, 0.6f);
			b.plaque(o + out * 0.7f + kUp * (a.h * 0.47f), s.right, kUp, 0.28f, a.h * 0.92f, 0.08f);
			for (float z : { 0.2f, 0.62f })
				b.plaque(o + out * 0.7f + kUp * (a.h * z), s.right, kUp, a.w * 0.9f, 0.42f, 0.1f);
		}
	}
	put(b, s, at, lamps & ~leaves);
	if (!b.stamps.empty())
		shining(b, kWarmLamp, [&] { pane(b, o + out * 0.45f, s.right, archOf(a.w * 0.97f, a.h * 0.98f, a.head * 0.97f)); });
	b.use(b.tint);
}
// Straight windows in a surround of stone; hood: 0 none, 1 a ledge above, 2 a small gable above.
void dressed(Builder &b, const WallSide &s, const Spots &at, const Pane &p, Tint stone, int hood, uint32_t lamps = kAll, uint32_t blinds = 0u, Tint blind = kBlind)
{
	const V3 o = s.at(at[0].x, at[0].y);
	put(b, s, at);
	b.tint = stone;
	b.plaque(o, s.right, kUp, p.w + 2.2f, p.h + 1.9f, 0.28f);
	if (hood == 1)
		b.plaque(o + kUp * (p.h * 0.5f + 1.3f), s.right, kUp, p.w + 3.2f, 0.8f, 1.0f);
	if (hood == 2)
		b.plaque(o + kUp * (p.h * 0.5f + 0.9f), s.right, kUp, { { -p.w * 0.5f - 1.7f, 0.0f }, { p.w * 0.5f + 1.7f, 0.0f }, { p.w * 0.5f + 1.7f, 0.5f }, { 0.0f, 2.0f }, { -p.w * 0.5f - 1.7f, 0.5f } }, 0.95f);
	WallSide on = s;
	on.from = s.at(0.0f, 0.0f, 0.26f);
	glaze(b, on, at, p, lamps, blinds, blind);
}
// Cut stones up a corner, long and short in turn; sx, sy: which way it points.
void quoins(Builder &b, float x, float y, float sx, float sy, float z0, float z1, Tint stone, float size = 1.0f)
{
	const int n = std::max(static_cast<int>((z1 - z0) / (4.2f * size) + 0.5f), 1);
	const float h = (z1 - z0) / static_cast<float>(2 * n);
	for (int k = 0; k < 2; ++k)
	{
		b.stamps.clear(); // (the one in the middle first: what lies round that one shades them all)
		for (int i = 0; i < n; ++i)
			b.stamps.push_back({ b.part, b.turnedTo(kUp * (h * 2.0f * static_cast<float>((i + n / 2) % n - n / 2))) });
		b.tint = shaded(stone, k ? 1.0f : 0.93f);
		const float a = (k ? 3.7f : 2.2f) * size, c = (k ? 2.2f : 3.7f) * size, o = 0.32f;
		b.box(std::min(x + sx * o, x - sx * a), std::max(x + sx * o, x - sx * a), std::min(y + sy * o, y - sy * c), std::max(y + sy * o, y - sy * c), z0 + h * (static_cast<float>(k + n / 2 * 2) + 0.05f), z0 + h * (static_cast<float>(k + n / 2 * 2) + 0.95f));
	}
	b.use(stone);
}
void quoins(Builder &b, const float box[4], float z0, float z1, Tint stone, float size = 1.0f, uint32_t which = 15u)
{
	for (int i = 0; i < 4; ++i)
		if ((which >> i) & 1u)
			quoins(b, i & 1 ? box[1] : box[0], i & 2 ? box[3] : box[2], i & 1 ? 1.0f : -1.0f, i & 2 ? 1.0f : -1.0f, z0, z1, stone, size);
}
// A moulded ledge round a building, its lower edge at z.
void ledge(Builder &b, const Line &plan, float z, float h, float out, Tint stone)
{
	b.tint = stone;
	b.loft({ flat(grown(plan, out), z + h * 0.6f), flat(grown(plan, out), z + h), flat(grown(plan, -0.1f), z + h + 0.1f) }, false, false);
	b.loft({ flat(plan, z - 0.1f), flat(grown(plan, out * 0.45f), z + h * 0.3f), flat(grown(plan, out), z + h * 0.62f) }, false, false);
}
// Blocks under a ledge, along a wall.
void dentils(Builder &b, const WallSide &s, float z, float size, float off = 0.0f, float ends = 1.0f)
{
	const int n = std::max(static_cast<int>((s.width - ends * 2.0f) / (size * 2.6f)), 2);
	const float step = (s.width - ends * 2.0f) / static_cast<float>(n - 1);
	repeat(b, s.right * step, n);
	b.plaque(s.at(ends, z, off), s.right, kUp, size, size * 1.1f, size * 0.7f);
	b.use(b.tint);
}
// The foot of a building, wider and darker.
void footing(Builder &b, const Line &plan, float h, Tint stone, float out = 0.5f)
{
	b.tint = stone;
	b.loft({ flat(grown(plan, out), -0.3f), flat(grown(plan, out), h), flat(grown(plan, -0.1f), h + out) }, false, false);
}
void blockOf(Builder &b, const float box[4], float z0, float z1, Tint wall, Tint roof, Tint cap, float sink = 1.8f, float thick = 1.2f) { walled(b, planOf(box), z0, z1, wall, roof, cap, sink, thick); }
void stick(Builder &b, V3 from, V3 to, float r) { b.turned(from, to, { { 0.0f, r }, { 1.0f, r } }, 3, false); }
// A railing with upright bars.
void balusters(Builder &b, V3 from, V3 to, float h, float every, Tint iron, float r = 0.11f, int postsEach = 6)
{
	b.tint = iron;
	const V3 d = to - from;
	const int n = std::max(static_cast<int>(std::sqrt(dot(d, d)) / every + 0.5f), 1);
	for (float z : { 0.12f, 1.0f })
		bar(b, from + kUp * (h * z), to + kUp * (h * z), r * 1.6f);
	b.stamps.clear();
	std::vector<Stamp> posts;
	for (int i = 0; i <= n; ++i)
		(i % postsEach == 0 || i == n ? posts : b.stamps).push_back({ b.part, b.turnedTo(d * (static_cast<float>(i) / static_cast<float>(n))) });
	if (!b.stamps.empty())
		stick(b, from + kUp * (h * 0.12f), from + kUp * h, r);
	b.stamps = posts;
	bar(b, from, from + kUp * (h * 1.04f), r * 1.9f);
	b.use(iron);
}
// Small balconies of iron before windows; at: the middle of their floors.
void balconies(Builder &b, const WallSide &s, const Spots &at, float w, float reach, float h, Tint iron, Tint slab)
{
	const V3 o = s.at(at[0].x, at[0].y), out = s.out();
	put(b, s, at);
	b.tint = slab;
	b.plaque(o - kUp * 0.35f, s.right, kUp, w + 0.5f, 0.7f, reach + 0.3f);
	b.tint = iron;
	for (float k : { -0.36f, 0.36f })
		bar(b, o + s.right * (w * k) - kUp * 2.2f, o + s.right * (w * k) + out * (reach * 0.8f) - kUp * 0.5f, 0.17f);
	for (float z : { 0.5f, h })
	{
		bar(b, o + s.right * (-w * 0.5f) + out * reach + kUp * z, o + s.right * (w * 0.5f) + out * reach + kUp * z, 0.16f);
		for (float k : { -0.5f, 0.5f })
			bar(b, o + s.right * (w * k) + kUp * z, o + s.right * (w * k) + out * reach + kUp * z, 0.16f);
	}
	const int n = std::max(static_cast<int>(w / 1.25f), 2), m = std::max(static_cast<int>(reach / 1.25f), 1);
	const std::vector<Stamp> each = b.stamps;
	b.stamps.clear();
	for (const Stamp &t : each)
	{
		for (int i = 0; i <= n; ++i)
			b.stamps.push_back({ t.part, t.move + b.turnedTo(s.right * (w * static_cast<float>(i) / static_cast<float>(n))) });
		for (int i = 0; i < m; ++i)
			for (float k : { 0.0f, w })
				b.stamps.push_back({ t.part, t.move + b.turnedTo(s.right * k - out * (reach * static_cast<float>(i + 1) / static_cast<float>(m + 1))) });
	}
	stick(b, o - s.right * (w * 0.5f) + out * reach, o - s.right * (w * 0.5f) + out * reach + kUp * h, 0.12f);
	b.use(iron);
}
// An awning in one cloth between a0 and a1, from the wall at z0 down to its hem at z1; bands of another colour lie across it (from, to: 0..1 of its way).
struct Across { float from, to; Tint cloth; };
void spread(Builder &b, const WallSide &s, float a0, float a1, float z0, float z1, float reach, Tint cloth, const std::vector<Across> &bands = {}, float hem = 1.2f)
{
	auto at = [&](float a, float t, float up = 0.0f) { return s.at(a, z0 + (z1 - z0) * t + up, 0.15f + reach * t); };
	auto length = [&](float t0, float t1, Tint c) {
		b.tint = c;
		++b.shape;
		b.face({ at(a0, t1), at(a1, t1), at(a1, t0), at(a0, t0) });
		b.face({ at(a0, t0, -0.22f), at(a1, t0, -0.22f), at(a1, t1, -0.22f), at(a0, t1, -0.22f) });
	};
	float t = 0.0f;
	for (const Across &k : bands)
	{
		if (k.from > t + 0.001f)
			length(t, k.from, cloth);
		length(k.from, k.to, k.cloth);
		t = k.to;
	}
	if (t < 0.999f)
		length(t, 1.0f, cloth);
	b.tint = cloth;
	const V3 low = kUp * -hem, out = s.out();
	b.block({ { at(a0, 1.0f) + low, at(a1, 1.0f) + low, at(a1, 1.0f) + low - out * 0.2f, at(a0, 1.0f) + low - out * 0.2f }, { at(a0, 1.0f), at(a1, 1.0f), at(a1, 1.0f) - out * 0.2f, at(a0, 1.0f) - out * 0.2f } });
	for (float a : { a0, a1 })
	{
		const Ring cheek = { at(a, 0.0f), at(a, 1.0f), s.at(a, z1, 0.1f) };
		++b.shape;
		b.face(cheek);
		b.face(Ring(cheek.rbegin(), cheek.rend()));
	}
	b.tint = kIron;
	for (float a : { a0 + 0.25f, a1 - 0.25f })
		bar(b, s.at(a, z1 + 0.15f, 0.1f), s.at(a, z1 + 0.15f, reach), 0.14f);
}
// A roof with four slopes from its eaves (x0, x1, y0, y1) up to a ridge or a flat top; ridges: tiles over its edges.
void hipped(Builder &b, const float eave[4], const float top[4], float z, float h, Tint cover, float thick = 0.8f, bool ridges = true)
{
	const Ring e = rectAt(eave[0], eave[1], eave[2], eave[3], z + thick), t = rectAt(top[0], top[1], top[2], top[3], z + h);
	b.tint = kOldWood;
	b.loft({ rectAt(eave[0], eave[1], eave[2], eave[3], z), e }, true, false);
	b.tint = cover;
	++b.shape;
	auto near = [](V3 p, V3 q) { return dot(p - q, p - q) < 0.01f; };
	for (size_t i = 0; i < 4u; ++i)
	{
		const size_t j = (i + 1u) % 4u;
		Ring r = { e[i], e[j], t[j] };
		if (!near(t[i], t[j]))
			r.push_back(t[i]);
		b.face(r);
	}
	if (top[1] - top[0] > 0.1f && top[3] - top[2] > 0.1f)
		b.face(t);
	if (!ridges)
		return;
	b.tint = shaded(cover, 0.82f);
	b.tint.kind = Plaster;
	for (size_t i = 0; i < 4u; ++i)
	{
		b.turned(e[i], t[i], { { 0.0f, 0.45f }, { 1.0f, 0.45f } }, 5, false);
		if (!near(t[i], t[(i + 1u) % 4u]) && (i < 2u || (top[1] - top[0] > 0.1f && top[3] - top[2] > 0.1f)))
			b.turned(t[i], t[(i + 1u) % 4u], { { 0.0f, 0.45f }, { 1.0f, 0.45f } }, 5, false);
	}
}
// A roof with two slopes; its ridge runs along x or along y. Gives the gables too, set back under it, on walls that stand in by over.
void gabled(Builder &b, const float eave[4], float z, float h, bool alongX, Tint cover, Tint wall, float over = 1.2f, float thick = 0.7f)
{
	const float mx = (eave[0] + eave[1]) * 0.5f, my = (eave[2] + eave[3]) * 0.5f;
	const float half = alongX ? (eave[3] - eave[2]) * 0.5f : (eave[1] - eave[0]) * 0.5f, length = alongX ? eave[1] - eave[0] : eave[3] - eave[2];
	for (float s : { -1.0f, 1.0f })
	{
		const V3 out = alongX ? V3{ 0.0f, s, 0.0f } : V3{ s, 0.0f, 0.0f }, top = { mx, my, z + h };
		leanTo(b, top + out * half - kUp * h, top, cross(kUp, out), length, cover, thick);
		const V3 end = alongX ? V3{ s, 0.0f, 0.0f } : V3{ 0.0f, s, 0.0f };
		b.tint = wall;
		b.plaque(V3{ mx, my, z } + end * (length * 0.5f - over - 0.6f), cross(kUp, end), kUp, { { -half + 0.6f, -0.4f }, { half - 0.6f, -0.4f }, { 0.0f, h - 0.45f } }, 0.6f);
	}
	b.tint = shaded(cover, 0.82f);
	b.tint.kind = Plaster;
	const V3 way = alongX ? kFore : kLeft, top = { mx, my, z + h + thick };
	b.turned(top - way * (length * 0.5f), top + way * (length * 0.5f), { { 0.0f, 0.5f }, { 1.0f, 0.5f } }, 6);
}
// A dome: r wide at its foot, h high; tip: how far its crown is drawn out into a point (0..1); ribs: so many, over it.
void shell(Builder &b, V3 foot, float r, float h, int sides, Tint skin, float tip = 0.12f, int ribs = 0)
{
	const int n = 7;
	auto radius = [&](float t) { const float a = t * 1.5707963f; return r * (std::cos(a) * (1.0f - tip * t) + 0.09f * std::sin(t * 3.1415927f)); };
	Line radii;
	for (int i = 0; i <= n; ++i)
	{
		const float t = static_cast<float>(i) / static_cast<float>(n);
		radii.push_back({ std::sin(t * 1.5707963f) * (1.0f - tip) + tip * t, std::max(radius(t), 0.05f) });
	}
	std::vector<Ring> rings;
	for (P2 p : radii)
		rings.push_back(flat(around(foot.x, foot.y, p.y, sides), foot.z + p.x * h));
	b.tint = skin;
	b.skin(rings, false, true, 0.8f);
	b.tint = shaded(skin, 0.80f);
	b.tint.kind = Plaster;
	for (int i = 0; i < ribs; ++i)
	{
		const float a = 6.2831853f * static_cast<float>(i) / static_cast<float>(ribs);
		auto at = [&](int k) { const P2 p = radii[static_cast<size_t>(k)]; return foot + V3{ p.y * std::cos(a), p.y * std::sin(a), p.x * h }; };
		for (int k = 0; k + 2 < n; ++k)
			stick(b, at(k), at(k + 1), r * 0.014f + 0.05f);
	}
}
void finial(Builder &b, V3 at, float h, float r)
{
	b.tint = kPlainBrass;
	b.turned(at - kUp * 0.3f, at + kUp * h, { { 0.0f, r * 0.7f }, { 0.12f, r * 0.35f }, { 0.22f, r * 0.8f }, { 0.36f, r }, { 0.5f, r * 0.7f }, { 0.56f, r * 0.25f }, { 0.66f, r * 0.42f }, { 0.74f, r * 0.2f }, { 1.0f, 0.03f } }, 8);
}
// Diamonds of tile in a row on a wall.
void diamonds(Builder &b, const WallSide &s, float z, float a0, float a1, float size, Tint tile, float off = 0.05f)
{
	const int n = std::max(static_cast<int>((a1 - a0) / (size * 1.25f)), 1);
	const float step = (a1 - a0) / static_cast<float>(n);
	repeat(b, s.right * step, n);
	b.tint = tile;
	const V3 o = s.at(a0 + step * 0.5f, z, off), x = s.right * (size * 0.5f), y = kUp * (size * 0.5f);
	++b.shape;
	b.face({ o - y, o + x, o + y, o - x });
	b.use(tile);
}
// A ventilator that the wind turns: its pipe on one joint of the game's, its head on another.
void whirler(Builder &b, V3 at, float r, const char *pipe, const char *head)
{
	const bool turns = b.wear == Whole || b.polys; // (when the place was hit it stands still)
	if (turns)
		b.on(pipe, pipe);
	b.tint = kGreyCase;
	b.turned(at - kUp * 0.4f, at + kUp * (r * 1.4f), { { 0.0f, r * 0.95f }, { 0.2f, r * 0.95f }, { 0.25f, r * 0.62f }, { 1.0f, r * 0.62f } }, 10);
	if (turns)
		b.on(head, head);
	const V3 o = at + kUp * (r * 1.25f);
	b.tint = kBore;
	b.turned(o, o + kUp * (r * 1.8f), { { 0.0f, r * 0.6f }, { 0.35f, r * 0.86f }, { 0.65f, r * 0.84f }, { 1.0f, r * 0.3f } }, 10, false);
	b.tint = { 0.44f, 0.44f, 0.45f, 0.5f, 0.2f, Smooth };
	const float wide[4] = { 0.66f, 1.02f, 0.98f, 0.45f }, up[4] = { 0.02f, 0.6f, 1.2f, 1.72f };
	for (int i = 0; i < 12; ++i)
	{
		++b.shape;
		auto p = [&](int k, float t) { const float a = 0.5235988f * static_cast<float>(i) + t + 0.12f * static_cast<float>(k); return o + V3{ r * wide[k] * std::cos(a), r * wide[k] * std::sin(a), r * up[k] }; };
		for (int k = 0; k < 3; ++k)
			b.face({ p(k, 0.0f), p(k, 0.27f), p(k + 1, 0.27f), p(k + 1, 0.0f) });
	}
	b.turned(o + kUp * (r * 1.66f), o + kUp * (r * 1.95f), { { 0.0f, r * 0.55f }, { 0.6f, r * 0.45f }, { 1.0f, r * 0.08f } }, 10);
	b.on("BODY");
}
// Water stains and cracks are the painter's; this is where a wall was mended in another plaster.
void mended(Builder &b, const WallSide &s, const Spots &at, float size, Tint plaster)
{
	put(b, s, at);
	b.tint = plaster;
	static const Line rim = { { -2.4f, -1.9f }, { 0.4f, -2.3f }, { 2.6f, -1.4f }, { 2.2f, 0.6f }, { 2.9f, 2.0f }, { 0.2f, 2.4f }, { -1.4f, 1.7f }, { -2.8f, 1.2f } };
	Line shape;
	for (P2 p : rim)
		shape.push_back({ p.x * size, p.y * size });
	b.plaque(s.at(at[0].x, at[0].y), s.right, kUp, shape, 0.12f);
	b.use(plaster);
}
// A pipe that takes the rain off a roof.
void downpipe(Builder &b, const WallSide &s, float a, float z0, float z1, Tint tin = { 0.36f, 0.34f, 0.31f, 0.6f, 0.2f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f })
{
	b.tint = tin;
	b.rod(s.at(a, z0, 0.65f), s.at(a, z1, 0.65f), 0.42f, 6);
	b.box(s.at(a, z1, 0.65f).x - 0.8f, s.at(a, z1, 0.65f).x + 0.8f, s.at(a, z1, 0.65f).y - 0.8f, s.at(a, z1, 0.65f).y + 0.8f, z1 - 0.2f, z1 + 1.1f);
	bar(b, s.at(a, z0 + 0.2f, 0.65f), s.at(a, z0 - 0.5f, 1.5f), 0.42f);
}
// Washing between two posts; from and to: their feet.
void clothesline(Builder &b, V3 from, V3 to)
{
	b.tint = kIron;
	for (V3 p : { from, to })
		bar(b, p, p + kUp * 5.8f, 0.2f);
	washing(b, from + kUp * 5.4f, to + kUp * 5.4f, 6);
}
// Steps of stone, solid below: from the middle of the lowest edge to the middle of the uppermost.
void stairs(Builder &b, V3 from, V3 to, float wide, int n, Tint stone)
{
	const V3 d = to - from, level = { d.x / static_cast<float>(n), d.y / static_cast<float>(n), 0.0f }, over = unit(cross(kUp, level)) * (wide * 0.5f), rise = kUp * (d.z / static_cast<float>(n));
	b.tint = stone;
	++b.shape;
	for (int i = 0; i < n; ++i)
	{
		const V3 p = from + (level + rise) * static_cast<float>(i);
		b.face({ p + over, p - over, p - over + rise, p + over + rise });
		b.face({ p + over + rise, p - over + rise, p - over + rise + level, p + over + rise + level });
	}
	for (float s : { -1.0f, 1.0f })
	{
		Ring side = { from + over * s, to + over * s, { to.x + over.x * s, to.y + over.y * s, from.z } };
		if (s > 0.0f)
			std::reverse(side.begin(), side.end());
		b.face(side);
		const V3 o = over * s, t = over * (s * 0.12f);
		b.block({ { from + o - t - kUp * 0.3f, from + o + t - kUp * 0.3f, from + o + t + kUp * 1.3f, from + o - t + kUp * 1.3f }, { to + o - t - kUp * 0.3f, to + o + t - kUp * 0.3f, to + o + t + kUp * 1.3f, to + o - t + kUp * 1.3f } });
	}
}
// Writing of these towns: letters of straight strokes that say nothing. seed: which of them.
void script(Builder &b, V3 at, V3 right, float w, float h, uint32_t seed, int letters)
{
	static const std::vector<Stroke> forms[9] = {
		{ { -0.34f, -0.45f, -0.34f, 0.45f }, { -0.34f, 0.40f, 0.34f, 0.40f }, { 0.34f, 0.45f, 0.34f, 0.12f } }, { { -0.36f, -0.45f, -0.36f, 0.45f }, { 0.30f, -0.45f, 0.30f, 0.45f }, { -0.36f, 0.40f, 0.30f, 0.40f } },
		{ { -0.38f, 0.45f, -0.38f, -0.40f }, { 0.0f, 0.45f, 0.0f, -0.40f }, { 0.38f, 0.45f, 0.38f, -0.40f }, { -0.38f, -0.40f, 0.42f, -0.40f } }, { { -0.34f, -0.45f, -0.34f, 0.45f }, { -0.34f, -0.38f, 0.32f, 0.38f }, { 0.34f, -0.45f, 0.34f, 0.45f } },
		{ { -0.32f, 0.45f, -0.32f, 0.02f }, { -0.32f, 0.02f, 0.32f, 0.02f }, { 0.32f, 0.45f, 0.32f, -0.45f } }, { { 0.0f, 0.45f, 0.0f, -0.45f }, { -0.40f, 0.42f, 0.40f, -0.42f }, { -0.40f, -0.42f, 0.40f, 0.42f } },
		{ { -0.38f, -0.45f, -0.06f, 0.40f }, { -0.10f, 0.40f, 0.34f, 0.40f }, { 0.34f, 0.45f, 0.34f, -0.45f } }, { { -0.30f, 0.40f, 0.26f, 0.40f }, { 0.30f, 0.42f, 0.30f, -0.42f }, { -0.30f, -0.40f, 0.26f, -0.40f }, { -0.06f, 0.0f, 0.30f, 0.0f } },
		{ { -0.32f, 0.45f, -0.32f, -0.45f }, { -0.32f, 0.02f, 0.34f, 0.45f }, { -0.32f, 0.02f, 0.34f, -0.45f } },
	};
	const float each = w / static_cast<float>(letters), tall = h, wide = std::min(each * 0.80f, h * 0.9f);
	const V3 out = unit(cross(right, kUp));
	++b.shape;
	for (int i = 0; i < letters; ++i)
	{
		seed = seed * 1664525u + 1013904223u;
		const V3 c = at + unit(right) * (each * (static_cast<float>(i) + 0.5f) - w * 0.5f);
		for (const Stroke &k : forms[(seed >> 16) % 9u])
		{
			const V3 p = c + unit(right) * (k.x0 * wide) + kUp * (k.y0 * tall), q = c + unit(right) * (k.x1 * wide) + kUp * (k.y1 * tall), over = unit(cross(out, unit(q - p))) * (h * 0.075f);
			b.face({ p - over, q - over, q + over, p + over });
		}
	}
}
// A board with such writing; at night its letters shine, or all of it, or nothing.
struct Placard { float w, h; Tint field, edge, ink; uint32_t seed; int letters; Shines shines = Lantern; int lines = 1; };
void placard(Builder &b, V3 at, V3 right, const Placard &p)
{
	const V3 out = unit(cross(right, kUp)), o = at + out * 0.66f;
	b.tint = p.edge;
	b.plaque(at, right, kUp, p.w, p.h, 0.55f);
	const float rim = std::min(std::min(p.w, p.h) * 0.08f, 0.6f), w = p.w - rim * 2.0f, h = (p.h - rim * 2.0f) / static_cast<float>(p.lines);
	b.tint = p.field;
	b.plaque(at + out * 0.53f, right, kUp, w, p.h - rim * 2.0f, 0.08f);
	auto letters = [&](float up) {
		for (int i = 0; i < p.lines; ++i)
			script(b, o + out * up + kUp * (h * (static_cast<float>(p.lines - 1) * 0.5f - static_cast<float>(i))), right, w * 0.92f, h * 0.66f, p.seed + static_cast<uint32_t>(i) * 7u, p.letters);
	};
	b.tint = p.ink;
	letters(0.0f);
	auto strong = [](const Tint &t) { const float k = 1.0f / std::max({ t.r, t.g, t.b, 0.25f }); return V3{ t.r * k, t.g * k, t.b * k }; };
	if (p.shines == Lantern)
		shining(b, strong(p.field) * 0.85f, [&] { sheet(b, o + out * 0.05f, right, kUp, w, p.h - rim * 2.0f); });
	if (p.shines != Dead)
		shining(b, p.shines == Neon ? strong(p.ink) : V3{ p.ink.r, p.ink.g, p.ink.b }, [&] { letters(0.1f); });
}
// One that stands out from a wall, read from both sides.
void outboard(Builder &b, V3 at, V3 way, const Placard &p)
{
	placard(b, at, unit(way), p);
	placard(b, at, unit(way) * -1.0f, p);
	b.tint = kScaffold;
	for (float z : { -0.32f, 0.32f })
		bar(b, at + kUp * (p.h * z) - unit(way) * (p.w * 0.5f + 1.4f), at + kUp * (p.h * z) - unit(way) * (p.w * 0.45f), 0.2f);
}
const Tint kPebbles = { 0.40f, 0.36f, 0.29f, 0.96f, 0.0f, Earth }, kCanTin = { 0.42f, 0.41f, 0.38f, 0.7f, 0.0f, Plaster }, kChest = { 0.40f, 0.30f, 0.18f, 0.9f, 0.0f, Boards };
// Their flag where the original gives its pole no joint of its own: foot and top of the pole, the cloth below the top.
void flagOnMast(Builder &b, V3 foot, float top)
{
	const ByMen men(b);
	const Aside aside(b);
	b.tint = kWhiteTin;
	b.turned(foot, { foot.x, foot.y, top }, { { 0.0f, 0.6f }, { 0.06f, 0.6f }, { 0.065f, 0.34f }, { 0.985f, 0.24f }, { 0.985f, 0.45f }, { 1.0f, 0.2f } }, 6);
	static const char *const joint[3] = { "HOUSECOLOR04", "HOUSECOLOR02", "HOUSECOLOR03" };
	const float y[4] = { 0.0f, 5.1f, 9.8f, 14.1f }, x[4] = { 0.05f, -1.45f, -1.75f, -2.3f }, low[4] = { 9.7f, 9.7f, 9.7f, 9.6f }, high[4] = { 0.7f, 0.8f, 1.1f, 1.4f };
	for (int i = 0; i < 3; ++i)
	{
		b.on(joint[i], joint[i]);
		b.tint = kTeam;
		auto ring = [&](int k) { const V3 p = { foot.x + x[k], foot.y + y[k], top }, t = { 0.1f, 0.0f, 0.0f }; return Ring{ p - t - kUp * low[k], p + t - kUp * low[k], p + t - kUp * high[k], p - t - kUp * high[k] }; };
		b.block({ ring(i), ring(i + 1) });
	}
}
// A cooler with a fan or two and a duct from it, as they stand on the roofs of the ministries.
void plant(Builder &b, V3 at, V3 along, float size)
{
	fans(b, at, along, 2, size, size * 0.72f, kGreyCase);
	const V3 over = cross(kUp, unit(along)), from = at + along * size + over * size;
	duct(b, from, from + over * (size * 1.6f), size * 0.55f, size * 0.42f, kGreyCase);
}

// ---- The buildings ----

// The town hall with four towers: a gallery of arches round a court, in it a hall of blue brick under three gilt domes.
void domedHall(Builder &b)
{
	begin(b);
	b.gives(48.0f, 46.0f, 26.0f);
	b.gives(-50.0f, -44.0f, 24.0f);
	b.gives(6.0f, 20.0f, 17.0f);
	const Tint stone = { 0.70f, 0.64f, 0.55f, 0.9f, 0.0f, Plaster }, white = { 0.80f, 0.79f, 0.75f, 0.85f, 0.0f, Plaster }, shaft = { 0.72f, 0.67f, 0.58f, 0.9f, 0.0f, Brick, 0.50f, 0.45f, 0.38f }, sooty = { 0.40f, 0.35f, 0.29f, 0.92f, 0.0f, Plaster };
	const float outer[4] = { -58.3f, 58.3f, -58.3f, 58.3f }, inner[4] = { -47.6f, 47.6f, -47.6f, 47.6f };
	const Line out = planOf(outer), in = planOf(inner);
	// The gallery: its walls, its roof between two white kerbs.
	b.tint = stone;
	b.loft({ flat(out, -0.3f), flat(out, 28.6f) }, false, false);
	b.loft({ flat(in, 29.4f), flat(in, 0.0f) }, false, false);
	footing(b, out, 2.4f, sooty, 0.6f);
	{
		ledge(b, out, 27.6f, 2.4f, 1.3f, white);
	}
	b.tint = kRoofDust;
	b.loft({ flat(grown(out, -0.6f), 29.6f), flat(grown(in, 0.6f), 29.6f) }, false, false);
	b.tint = white;
	b.loft({ flat(grown(out, 0.9f), 29.7f), flat(grown(out, 0.9f), 31.0f), flat(grown(out, -1.0f), 31.0f), flat(grown(out, -1.0f), 29.5f) }, false, false);
	b.loft({ flat(grown(in, 1.2f), 29.5f), flat(grown(in, 1.2f), 31.0f), flat(grown(in, -0.4f), 31.0f), flat(grown(in, -0.4f), 28.6f) }, false, false);
	b.tint = { 0.47f, 0.43f, 0.36f, 0.92f, 0.0f, Ground }; // the court
	stripe(b, -47.6f, 47.6f, -47.6f, 47.6f, 0.35f);
	const Arch open = { 7.4f, 18.4f, 3.7f, 3, 2, white, { 0.055f, 0.055f, 0.06f, 0.3f }, { 0.20f, 0.18f, 0.15f, 0.7f, 0.0f, Plaster }, 1.0f, false, true };
	for (int i = 0; i < 4; ++i)
	{
		const WallSide s = sideOf(static_cast<Facing>(i), outer);
		const bool gate = i == Right;
		const std::vector<float> across = gate ? std::vector<float>{ 5.8f, 16.6f, 28.0f, 88.6f, 100.0f, 110.8f } : std::vector<float>{ 5.8f, 16.6f, 28.0f, 46.8f, 58.3f, 69.8f, 88.6f, 100.0f, 110.8f };
		const Spots at = grid(across, { 2.6f });
		arches(b, s, at, open, i & 1 ? 0x0a5u : 0x152u, i & 1 ? 0x092u : 0x049u, { 0.33f, 0.235f, 0.14f, 0.85f, 0.0f, Wood });
		const Spots low = grid(across, { 4.6f });
		put(b, s, low, i & 1 ? 0x16du : 0x1b6u);
		b.tint = stone; // a parapet in the open ones
		b.plaque(s.at(low[0].x, low[0].y, 0.3f), s.right, kUp, 7.2f, 4.2f, 0.4f);
		b.use(stone);
		const Spots flatOnes = gate ? Spots{ { 37.4f, 8.0f }, { 37.4f, 18.0f }, { 79.2f, 8.0f }, { 79.2f, 18.0f } } : grid({ 37.4f, 79.2f }, { 8.0f, 18.0f });
		put(b, s, flatOnes); // carved panels between
		b.tint = white;
		b.plaque(s.at(flatOnes[0].x, flatOnes[0].y), s.right, kUp, 5.2f, 8.4f, 0.4f);
		b.tint = { 0.27f, 0.25f, 0.19f, 0.85f, 0.0f, Plaster };
		b.plaque(s.at(flatOnes[0].x, flatOnes[0].y, 0.38f), s.right, kUp, 3.8f, 7.0f, 0.06f);
		b.tint = { 0.52f, 0.47f, 0.33f, 0.85f, 0.0f, Plaster };
		for (float z : { -1.7f, 1.7f })
			b.plaque(s.at(flatOnes[0].x, flatOnes[0].y + z, 0.42f), s.right, kUp, { { 0.0f, -1.5f }, { 1.5f, 0.0f }, { 0.0f, 1.5f }, { -1.5f, 0.0f } }, 0.2f);
		b.use(white);
		nailed(b, s, grid(across, { 12.0f }), 7.6f, 15.0f, i & 1 ? 0x024u : 0x082u);
		// The same from the court.
		const WallSide c = wallOf(i == Front ? V3{ inner[1], inner[3], 0.0f } : i == Left ? V3{ inner[0], inner[3], 0.0f } : i == Back ? V3{ inner[0], inner[2], 0.0f } : V3{ inner[1], inner[2], 0.0f }, i == Front ? V3{ inner[1], inner[2], 0.0f } : i == Left ? V3{ inner[1], inner[3], 0.0f } : i == Back ? V3{ inner[0], inner[3], 0.0f } : V3{ inner[0], inner[2], 0.0f });
		const std::vector<float> seen = gate ? std::vector<float>{ 6.0f, 17.0f, 28.0f, 67.2f, 78.2f, 89.2f } : std::vector<float>{ 6.0f, 17.0f, 28.0f, 39.0f, 50.0f, 61.0f, 72.0f, 83.0f };
		Arch plain = open;
		plain.posts = 1; plain.rails = 1; plain.key = false;
		arches(b, c, grid(seen, { 2.0f }), plain, 0x2au);
	}
	// The gate on the right: a white frame higher than the gallery, two leaves of old bronze deep in it.
	const float gx = 14.0f, gy0 = -61.6f, gy1 = -44.8f;
	const Tint bronze = { 0.115f, 0.16f, 0.165f, 0.5f, 0.35f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.2f };
	b.tint = white;
	for (float x : { -1.0f, 1.0f })
	{
		b.box(std::min(x * gx, x * 10.2f), std::max(x * gx, x * 10.2f), gy0, gy1, -0.3f, 30.0f);
		for (float y : { gy0, gy1 })
			b.box(x * 12.1f - 2.5f, x * 12.1f + 2.5f, y - 0.6f, y + 0.6f, 0.0f, 3.0f, 0.2f);
	}
	const float gate[4] = { -gx, gx, gy0, gy1 };
	walled(b, planOf(gate), 28.0f, 37.0f, white, kRoofDust, white, 1.6f, 1.2f);
	ledge(b, planOf(gate), 30.0f, 1.6f, 0.9f, white);
	for (float s : { -1.0f, 1.0f })
	{
		const V3 right = s < 0.0f ? kFore : kAft;
		const float y = s < 0.0f ? gy0 : gy1;
		b.tint = kFrieze;
		b.plaque({ 0.0f, y, 33.3f }, right, kUp, 25.0f, 3.0f, 0.25f);
		diamonds(b, { { s < 0.0f ? -12.4f : 12.4f, y, 0.0f }, right, 24.8f }, 33.3f, 0.0f, 24.8f, 2.2f, white, 0.3f);
	}
	for (float y : { -59.2f, -47.6f })
	{
		b.tint = bronze;
		b.box(-10.4f, 10.4f, y, y + 1.0f, 0.0f, 28.4f);
	}
	for (float s : { -1.0f, 1.0f })
	{
		const V3 right = s < 0.0f ? kFore : kAft;
		const float y = s < 0.0f ? -59.2f : -46.6f;
		repeat(b, { 0.0f, 0.0f, 6.4f }, 4);
		b.tint = shaded(bronze, 1.5f);
		for (float x : { -7.4f, -2.6f, 2.6f, 7.4f })
			b.plaque({ x, y, 4.2f }, right, kUp, 3.8f, 5.2f, 0.25f, 0.12f);
		b.use(kPlainBrass);
		for (float x : { -0.8f, 0.8f })
			b.plaque({ x, y, 12.0f }, right, kUp, 0.4f, 2.4f, 0.6f);
	}
	lit(b, { 0.0f, gy0 + 2.0f, 27.9f }, kFore, kLeft, 5.0f, 2.0f);

	// The hall: blue brick below, pale stone above.
	const float low[4] = { -33.0f, 33.0f, -5.0f, 44.0f }, high[4] = { -27.5f, 27.5f, -12.0f, 35.5f };
	walled(b, planOf(low), 0.0f, 34.6f, kBlueBrick, kRoofDust, white, 1.4f, 1.3f);
	walled(b, planOf(high), 32.0f, 46.2f, stone, kRoofDust, white, 1.6f, 1.3f);
	ledge(b, planOf(high), 42.0f, 1.5f, 0.8f, white);
	footing(b, planOf(low), 2.0f, white, 0.5f);
	const Arch twin = { 5.2f, 15.0f, 2.6f, 1, 2, white, kBluePane, { 0.72f, 0.70f, 0.64f, 0.8f, 0.0f, Plaster }, 1.5f, true, true };
	arches(b, sideOf(Front, low), grid({ 6.0f, 16.0f, 26.0f, 36.0f, 45.0f }, { 12.0f }), twin, 0x15u);
	arches(b, sideOf(Back, low), grid({ 4.0f, 13.0f, 23.0f, 33.0f, 43.0f }, { 12.0f }), twin, 0x0au);
	arches(b, sideOf(Left, low), grid({ 6.0f, 15.0f, 24.0f, 33.0f, 42.0f, 51.0f, 60.0f }, { 12.0f }), twin, 0x2du);
	for (int i = 0; i < 4; ++i)
	{
		const WallSide s = sideOf(static_cast<Facing>(i), high);
		glaze(b, s, grid({ s.width * 0.2f, s.width * 0.4f, s.width * 0.6f, s.width * 0.8f }, { 38.4f }), { 2.4f, 2.4f, 1, 0, white, kDarkPane, 0.2f }, 0x5u);
	}
	for (float x : { -1.0f, 1.0f })
	{
		const float side[4] = { x > 0.0f ? 12.2f : -44.0f, x > 0.0f ? 44.0f : -12.2f, -34.2f, -3.0f };
		walled(b, planOf(side), 0.0f, 38.0f, kBlueBrick, kRoofDust, white, 1.3f, 1.3f);
		footing(b, planOf(side), 2.0f, white, 0.5f);
		ledge(b, planOf(side), 33.4f, 1.0f, 0.6f, white);
		arches(b, sideOf(Right, side), grid({ 7.0f, 15.9f, 24.8f }, { 12.0f }), twin, x > 0.0f ? 0x2u : 0x5u);
		arches(b, sideOf(x > 0.0f ? Front : Back, side), grid({ 7.0f, 15.6f, 24.2f }, { 12.0f }), twin, x > 0.0f ? 0x4u : 0x1u);
	}
	const float link[4] = { -12.6f, 12.6f, -25.0f, -5.0f }; // between them the door of the hall
	walled(b, planOf(link), 0.0f, 34.2f, white, kRoofDust, white, 1.2f, 1.2f);
	b.tint = kFrieze;
	b.plaque({ 0.0f, -25.0f, 28.8f }, kFore, kUp, 22.0f, 4.0f, 0.3f);
	diamonds(b, { { -11.0f, -25.0f, 0.0f }, kFore, 22.0f }, 28.8f, 0.0f, 22.0f, 3.0f, white, 0.36f);
	b.tint = kBore;
	b.plaque({ 0.0f, -25.0f, 0.3f }, kFore, kUp, archOf(15.0f, 25.0f, 7.5f, 0.0f, 10), 0.12f);
	b.tint = bronze;
	for (float x : { -1.0f, 1.0f })
		b.plaque({ x * 3.6f, -25.1f, 8.6f }, kFore, kUp, 6.4f, 16.6f, 0.4f, 0.2f);
	shining(b, kWarmLamp, [&] { pane(b, { 0.0f, -25.2f, 17.4f }, kFore, archOf(14.0f, 7.4f, 7.0f, 0.0f, 10)); });

	// The domes, each on a drum of tiles.
	b.on("TOWERS"); // (a part of its own: they are large)
	auto dome = [&](V3 at, float r, float drum, float h, int ribs) {
		b.tint = kFrieze;
		b.loft({ flat(around(at.x, at.y, r * 1.02f, 12), at.z), flat(around(at.x, at.y, r * 0.99f, 12), at.z + drum) }, false, false);
		b.tint = white;
		b.loft({ flat(around(at.x, at.y, r * 1.06f, 12), at.z - 0.1f), flat(around(at.x, at.y, r * 1.06f, 12), at.z + drum * 0.16f), flat(around(at.x, at.y, r * 1.0f, 12), at.z + drum * 0.2f) }, false, false);
		b.loft({ flat(around(at.x, at.y, r * 1.0f, 12), at.z + drum * 0.78f), flat(around(at.x, at.y, r * 1.07f, 12), at.z + drum * 0.84f), flat(around(at.x, at.y, r * 1.07f, 12), at.z + drum), flat(around(at.x, at.y, r * 0.9f, 12), at.z + drum + 0.1f) }, false, false);
		const Line edge = around(at.x, at.y, r * 1.005f, 12);
		for (size_t i = 0; i < edge.size(); ++i)
		{
			const P2 p = edge[i], q = edge[(i + 1u) % edge.size()];
			const WallSide s = wallOf({ p.x, p.y, 0.0f }, { q.x, q.y, 0.0f });
			diamonds(b, s, at.z + drum * 0.5f, 0.0f, s.width, drum * 0.42f, white, 0.12f);
		}
		shell(b, at + kUp * drum, r * 0.97f, h, 20, kWarmGilt, 0.10f, ribs);
	};
	dome({ 0.0f, 12.0f, 44.4f }, 16.6f, 6.6f, 10.2f, 10);
	finial(b, { 0.0f, 12.0f, 61.0f }, 5.6f, 1.2f);
	for (float x : { -28.4f, 28.4f })
	{
		dome({ x, -18.4f, 36.6f }, 11.6f, 4.6f, 8.4f, 8);
		finial(b, { x, -18.4f, 49.4f }, 4.2f, 0.9f);
	}
	// The towers: a round walk with a white kerb near the top, a band of blue tiles, a pointed crown of gilt.
	for (float x : { -63.6f, 63.6f })
		for (float y : { -63.6f, 63.6f })
		{
			b.tint = white;
			b.turned({ x, y, -0.3f }, { x, y, 5.2f }, { { 0.0f, 6.6f }, { 0.5f, 6.6f }, { 0.6f, 5.8f }, { 1.0f, 5.2f } }, 12, false);
			b.tint = shaft;
			b.turned({ x, y, 4.6f }, { x, y, 52.6f }, { { 0.0f, 5.3f }, { 1.0f, 4.7f } }, 12, false);
			b.tint = white;
			for (float z : { 18.0f, 33.0f })
				b.turned({ x, y, z }, { x, y, z + 1.4f }, { { 0.0f, 4.9f }, { 0.2f, 5.5f }, { 0.8f, 5.5f }, { 1.0f, 4.9f } }, 12, false);
			b.turned({ x, y, 52.0f }, { x, y, 58.6f }, { { 0.0f, 4.7f }, { 0.12f, 5.4f }, { 0.4f, 6.4f }, { 0.62f, 8.6f }, { 0.68f, 9.0f }, { 1.0f, 9.0f }, { 1.0f, 7.9f }, { 0.78f, 7.8f }, { 0.77f, 3.0f } }, 12, false);
			b.tint = shaft;
			b.turned({ x, y, 57.0f }, { x, y, 70.0f }, { { 0.0f, 4.5f }, { 1.0f, 4.3f } }, 12, false);
			b.tint = { 0.20f, 0.215f, 0.47f, 0.6f, 0.0f, Plaster };
			b.turned({ x, y, 61.8f }, { x, y, 65.4f }, { { 0.0f, 4.4f }, { 0.05f, 4.7f }, { 0.95f, 4.7f }, { 1.0f, 4.4f } }, 12, false);
			b.tint = white;
			b.turned({ x, y, 68.8f }, { x, y, 70.2f }, { { 0.0f, 4.4f }, { 0.3f, 5.1f }, { 1.0f, 5.1f }, { 1.0f, 4.0f } }, 12, false);
			b.tint = kWarmGilt;
			b.turned({ x, y, 70.0f }, { x, y, 78.5f }, { { 0.0f, 4.4f }, { 0.1f, 4.8f }, { 0.24f, 4.7f }, { 0.42f, 3.7f }, { 0.6f, 2.3f }, { 0.78f, 1.0f }, { 0.9f, 0.4f }, { 1.0f, 0.05f } }, 12, false);
			b.tint = kBore;
			for (V3 way : { V3{ 1.0f, 0.0f, 0.0f }, V3{ 0.0f, 1.0f, 0.0f }, V3{ -1.0f, 0.0f, 0.0f }, V3{ 0.0f, -1.0f, 0.0f } })
				b.plaque(V3{ x, y, 24.0f } + way * 4.85f, cross(kUp, way), kUp, 0.9f, 3.6f, 0.2f);
		}

	teamBand(b, grown(out, 0.2f), 24.4f, 2.4f, 1.5f);
	for (float x : { -63.6f, 63.6f })
		for (float y : { -63.6f, 63.6f })
			teamBand(b, around(x, y, 4.9f, 12), 40.0f, 2.8f, 0.9f);
	for (float s : { -1.0f, 1.0f })
	{
		for (float y : { -34.0f, 34.0f })
		{
			sandbags(b, { s * 63.0f, y - 10.0f, 0.0f }, { s * 63.0f, y + 10.0f, 0.0f }, 2, 2.1f);
			coils(b, { { s * 56.0f, y - 14.0f, 30.8f }, { s * 56.0f, y + 14.0f, 30.8f } }, 4.2f);
		}
		sandbags(b, { s * 34.0f - 10.0f, 62.0f, 0.0f }, { s * 34.0f + 10.0f, 62.0f, 0.0f }, 2, 2.1f);
		sandbags(b, { s * 34.0f - 10.0f, -62.0f, 0.0f }, { s * 34.0f + 10.0f, -62.0f, 0.0f }, 2, 2.1f);
		coils(b, { { s * 28.0f - 14.0f, 56.0f, 30.8f }, { s * 28.0f + 14.0f, 56.0f, 30.8f } }, 4.2f);
		coils(b, { { s * 36.0f - 14.0f, -56.0f, 30.8f }, { s * 36.0f + 14.0f, -56.0f, 30.8f } }, 4.2f);
		sandbags(b, { s * 23.0f, 6.0f, 44.7f }, { s * 23.0f, 24.0f, 44.7f }, 2, 2.1f);
	}
	flagOfTheirs(b, { -0.9f, 32.8f, 42.3f });
}

// The old town hall: buttered plaster under roofs of brown tiles, a tower with a dome of mosaic, a small one behind, a porch of arches.
void tiledHall(Builder &b)
{
	begin(b);
	b.gives(43.0f, 50.0f, 24.0f);
	b.gives(-42.0f, 4.0f, 22.0f);
	b.gives(4.0f, 30.0f, 15.0f);
	const Tint wall = { 0.75f, 0.66f, 0.50f, 0.9f, 0.0f, Plaster, 0.50f, 0.40f, 0.30f, 2.7f }, foot = { 0.52f, 0.47f, 0.37f, 0.92f, 0.0f, Plaster }, white = { 0.80f, 0.77f, 0.70f, 0.85f, 0.0f, Plaster }, tiles = { 0.29f, 0.19f, 0.14f, 0.85f, 0.0f, Tiles }, lace = { 0.27f, 0.27f, 0.26f, 0.3f };
	const float hall[4] = { -42.6f, 42.6f, -15.8f, 57.6f }, wing[4] = { -36.4f, 36.4f, -41.2f, -15.8f };
	b.tint = wall;
	b.loft({ flat(planOf(hall), 0.0f), flat(planOf(hall), 41.6f) }, false, false);
	b.loft({ flat(planOf(wing), 0.0f), flat(planOf(wing), 36.6f) }, false, false);
	for (const float *w : { hall, wing })
	{
		footing(b, planOf(w), 10.6f, foot, 0.8f);
		b.tint = { 0.24f, 0.215f, 0.18f, 0.9f, 0.0f, Plaster };
		b.loft({ flat(grown(planOf(w), 0.5f), 11.2f), flat(grown(planOf(w), 0.5f), 12.3f), flat(planOf(w), 12.4f) }, false, false);
	}
	const float eaves[4] = { -44.8f, 44.8f, -16.6f, 59.0f };
	gabled(b, eaves, 40.6f, 11.0f, false, tiles, wall, 1.6f, 0.9f);
	const float wingEave[4] = { -38.6f, 38.6f, -43.2f, -14.0f }, wingTop[4] = { -14.0f, 14.0f, -19.0f, -14.0f };
	hipped(b, wingEave, wingTop, 36.0f, 11.6f, tiles, 0.9f);
	b.tint = kOldWood; // rafters under the long eaves
	for (float s : { -1.0f, 1.0f })
	{
		repeat(b, { 0.0f, 4.6f, 0.0f }, 16);
		b.box(s > 0.0f ? 42.4f : -44.4f, s > 0.0f ? 44.4f : -42.4f, -14.6f, -13.8f, 39.6f, 40.5f);
		b.use(kOldWood);
	}
	const WallSide left = sideOf(Left, hall), front = sideOf(Front, hall), back = sideOf(Back, hall);
	const Pane small = { 3.4f, 5.6f, 1, 1, white, lace, 0.5f };
	auto pairs = [&](const WallSide &s, const Spots &at, uint32_t lamps) {
		dressed(b, s, at, small, white, 0, lamps);
		nailed(b, s, at, 3.6f, 5.6f, 0x52u);
	};
	Spots upper;
	for (float x : { 28.4f, 20.6f, 13.0f, 3.8f, -4.0f, -13.4f, -21.2f, -29.2f })
		upper.push_back({ 42.6f - x, 31.0f });
	pairs(left, upper, 0xa6u);
	const Arch grand = { 9.0f, 17.4f, 4.5f, 3, 3, white, { 0.40f, 0.41f, 0.47f, 0.14f }, white, 1.3f, true, false };
	const Tint oak = { 0.33f, 0.15f, 0.08f, 0.6f, 0.0f, Wood };
	for (int i = 0; i < 2; ++i) // the two long sides, alike
	{
		const WallSide &s = i ? back : front;
		auto a = [&](float y) { return i ? 57.6f - y : y + 15.8f; };
		WallSide proud = s; // (the foot of the wall stands out: they go through it)
		proud.from = s.at(0.0f, 0.0f, 0.85f);
		put(b, s, { { a(-7.4f), 1.0f }, { a(5.8f), 1.0f }, { a(48.4f), 1.0f } });
		b.tint = white;
		b.plaque(s.at(a(-7.4f), 1.0f), s.right, kUp, archOf(9.0f, 18.8f, 4.5f, 1.9f, 8), 0.95f);
		arches(b, proud, { { a(-7.4f), 2.4f }, { a(5.8f), 2.4f }, { a(48.4f), 2.4f } }, grand, i ? 0x6u : 0x3u);
		nailed(b, proud, { { a(-7.4f), 10.0f }, { a(5.8f), 10.0f }, { a(48.4f), 10.0f } }, 9.0f, 15.0f, i ? 0x1u : 0x4u);
		pairs(s, { { a(-11.0f), 32.0f }, { a(-3.6f), 32.0f }, { a(3.8f), 32.0f }, { a(11.4f), 32.0f }, { a(44.6f), 32.0f }, { a(52.4f), 32.0f } }, i ? 0x15u : 0x2au);
		// A bay with a tall blind arch over the door, its own small roof.
		const float x0 = i ? -46.0f : 42.0f, x1 = i ? -42.0f : 46.0f;
		b.tint = wall;
		b.box(x0, x1, 21.4f, 38.4f, 0.0f, 41.0f);
		const float bay[4] = { x0, x1, 21.4f, 38.4f };
		footing(b, planOf(bay), 10.6f, foot, 0.4f);
		const WallSide face = i ? wallOf({ -46.0f, 38.4f, 0.0f }, { -46.0f, 21.4f, 0.0f }) : wallOf({ 46.0f, 21.4f, 0.0f }, { 46.0f, 38.4f, 0.0f });
		b.tint = white;
		b.plaque(face.at(8.5f, 12.4f), face.right, kUp, archOf(12.0f, 28.6f, 6.0f, 1.0f, 10), 0.4f);
		b.tint = shaded(wall, 0.92f);
		b.plaque(face.at(8.5f, 12.4f, 0.36f), face.right, kUp, archOf(11.4f, 28.0f, 5.7f, 0.0f, 10), 0.1f);
		b.tint = kFrieze; // a rosette of tiles in it
		b.plaque(face.at(8.5f, 30.5f, 0.4f), face.right, kUp, around(0.0f, 0.0f, 3.0f, 12), 0.25f);
		b.tint = white;
		b.plaque(face.at(8.5f, 30.5f, 0.6f), face.right, kUp, around(0.0f, 0.0f, 1.9f, 4), 0.16f);
		b.plaque(face.at(8.5f, 30.5f, 0.6f), face.right, kUp, around(0.0f, 0.0f, 1.9f, 4, 45.0f), 0.22f);
		b.tint = { 0.52f, 0.37f, 0.17f, 0.6f, 0.0f, Plaster };
		b.plaque(face.at(8.5f, 30.5f, 0.8f), face.right, kUp, around(0.0f, 0.0f, 1.0f, 8), 0.1f);
		b.tint = kBore;
		b.plaque(face.at(8.5f, 5.0f, 0.3f), face.right, kUp, 9.6f, 10.0f, 0.3f);
		b.tint = oak;
		for (float k : { -2.2f, 2.2f })
			b.plaque(face.at(8.5f + k, 4.9f, 0.5f), face.right, kUp, 4.2f, 9.4f, 0.3f, 0.12f);
		b.tint = kPlainBrass;
		for (float k : { -0.6f, 0.6f })
			b.plaque(face.at(8.5f + k, 5.0f, 0.8f), face.right, kUp, 0.3f, 1.2f, 0.3f);
		b.tint = white;
		b.plaque(face.at(8.5f, 11.0f, 0.2f), face.right, kUp, 12.6f, 1.2f, 1.4f, 0.2f);
		lit(b, face.at(8.5f, 10.2f, 1.0f), face.right, kUp, 2.0f, 0.5f);
		const float peak = 47.8f, depth = i ? -48.0f : 48.0f, reach = i ? 25.0f : -25.0f;
		for (float k : { -1.0f, 1.0f }) // two slopes that die into the great roof
		{
			b.tint = tiles;
			++b.shape;
			const float y = 29.9f + k * 9.4f;
			Ring r = { { depth, y, 41.0f }, { depth, 29.9f, peak }, { depth + reach, 29.9f, peak + 0.4f }, { i ? -43.0f : 43.0f, y, 42.2f } };
			if ((k > 0.0f) != (i != 0))
				std::reverse(r.begin(), r.end());
			b.face(r);
			b.tint = kOldWood;
			bar(b, { depth, y, 40.8f }, { depth, 29.9f, peak - 0.2f }, 0.42f);
		}
		b.tint = wall;
		b.plaque(face.at(8.5f, 40.6f, -0.6f), face.right, kUp, { { -8.5f, 0.0f }, { 8.5f, 0.0f }, { 0.0f, 6.6f } }, 0.6f);
		b.tint = shaded(tiles, 0.82f);
		b.tint.kind = Smooth;
		b.turned({ depth, 29.9f, peak + 0.2f }, { depth + reach, 29.9f, peak + 0.6f }, { { 0.0f, 0.5f }, { 1.0f, 0.5f } }, 5);
	}
	// The low wing behind: two rows of little arched windows.
	const Arch little = { 2.7f, 5.4f, 1.35f, 1, 1, white, lace, kBlackFrame, 0.7f, true, false };
	arches(b, sideOf(Front, wing), grid({ 6.4f, 18.0f }, { 28.0f, 17.0f }), little, 0x6u);
	arches(b, sideOf(Back, wing), grid({ 7.4f, 19.0f }, { 28.0f, 17.0f }), little, 0x9u);
	arches(b, sideOf(Right, wing), { { 7.0f, 28.0f }, { 18.0f, 28.0f }, { 54.8f, 28.0f }, { 65.8f, 28.0f }, { 7.0f, 17.0f }, { 18.0f, 17.0f }, { 54.8f, 17.0f }, { 65.8f, 17.0f } }, little, 0xa5u);

	// The great tower.
	const float tower[4] = { -17.0f, 17.0f, 16.8f, 50.8f };
	b.tint = wall;
	b.loft({ flat(planOf(tower), 44.0f), flat(planOf(tower), 69.0f) }, false, false);
	b.tint = { 0.24f, 0.215f, 0.18f, 0.9f, 0.0f, Plaster };
	b.loft({ flat(planOf(tower), 54.0f), flat(grown(planOf(tower), 0.5f), 54.1f), flat(grown(planOf(tower), 0.5f), 55.1f), flat(planOf(tower), 55.2f) }, false, false);
	Arch bell = little;
	bell.w = 3.4f; bell.h = 6.2f; bell.head = 1.7f; bell.band = 0.9f;
	for (int i = 0; i < 4; ++i)
	{
		const WallSide s = sideOf(static_cast<Facing>(i), tower);
		arches(b, s, grid({ 8.4f, 17.0f, 25.6f }, { 58.6f }), bell, i & 1 ? 0x5u : 0x2u);
	}
	const float towerEave[4] = { -19.2f, 19.2f, 14.6f, 53.0f }, towerTop[4] = { -12.6f, 12.6f, 21.2f, 46.4f };
	hipped(b, towerEave, towerTop, 68.4f, 5.8f, tiles, 0.9f);
	b.tint = tiles;
	b.loft({ flat(around(0.0f, 33.8f, 13.8f, 12), 73.0f), flat(around(0.0f, 33.8f, 13.6f, 12), 75.0f) }, false, true);
	const V3 crown = { 0.0f, 33.8f, 74.6f };
	const Tint mosaic = { 0.80f, 0.78f, 0.74f, 0.5f, 0.0f, Plaster };
	shell(b, crown, 12.8f, 9.6f, 20, mosaic, 0.02f);
	const Tint chips[3] = { { 0.30f, 0.35f, 0.47f, 0.5f, 0.0f, Plaster }, { 0.55f, 0.43f, 0.27f, 0.5f, 0.0f, Plaster }, { 0.46f, 0.27f, 0.23f, 0.5f, 0.0f, Plaster } };
	for (int kind = 0; kind < 3; ++kind) // small tiles in three colours all over it
	{
		b.tint = chips[kind];
		++b.shape;
		for (int row = 0; row < 8; ++row)
		{
			const int n = 42 - row * 4;
			for (int i = 0; i < n; ++i)
			{
				if ((i * 7 + row * 5) % 3 != kind)
					continue;
				auto on = [&](float u, float v) {
					const float a = 6.2831853f * (static_cast<float>(i) + (row & 1 ? 0.5f : 0.0f) + u) / static_cast<float>(n), t = 0.06f + 0.095f * static_cast<float>(row) + v, e = t * 1.5707963f;
					const float r = 12.8f * (std::cos(e) * (1.0f - 0.02f * t) + 0.09f * std::sin(t * 3.1415927f)) + 0.1f;
					return crown + V3{ r * std::cos(a), r * std::sin(a), 9.6f * (std::sin(e) * 0.98f + 0.02f * t) + 0.12f };
				};
				b.face({ on(0.0f, -0.034f), on(0.28f, 0.0f), on(0.0f, 0.034f), on(-0.28f, 0.0f) });
			}
		}
	}
	// A lantern on a dome: four openings, a pointed cap of tiles.
	auto lantern = [&](float x, float y, float z, float w, float h, float over, float cap) {
		b.tint = wall;
		const float box[4] = { x - w, x + w, y - w, y + w };
		b.loft({ flat(planOf(box), z), flat(planOf(box), z + h) }, false, false);
		b.tint = white;
		b.loft({ flat(grown(planOf(box), 0.35f), z), flat(grown(planOf(box), 0.35f), z + 0.8f), flat(planOf(box), z + 0.9f) }, false, false);
		for (int i = 0; i < 4; ++i)
		{
			const WallSide s = sideOf(static_cast<Facing>(i), box);
			b.tint = white;
			b.plaque(s.at(w, z + 1.3f), s.right, kUp, archOf(w * 0.72f, h - 2.0f, w * 0.36f, 0.35f), 0.2f);
			b.tint = kBore;
			b.plaque(s.at(w, z + 1.3f, 0.18f), s.right, kUp, archOf(w * 0.72f, h - 2.0f, w * 0.36f), 0.06f);
		}
		const float eave[4] = { x - w - over, x + w + over, y - w - over, y + w + over }, top[4] = { x, x, y, y };
		hipped(b, eave, top, z + h - 0.2f, cap, tiles, 0.5f, false);
	};
	lantern(0.0f, 33.8f, 83.0f, 4.2f, 7.6f, 1.5f, 10.4f);
	finial(b, { 0.0f, 33.8f, 100.4f }, 2.8f, 0.5f);

	// A narrow nave across the wing, higher than its roof, and the small tower on it.
	const float nave[4] = { -9.4f, 9.4f, -41.4f, 6.0f };
	b.tint = wall;
	b.loft({ flat(planOf(nave), 30.0f), flat(planOf(nave), 54.6f) }, false, false);
	const float naveEave[4] = { -11.2f, 11.2f, -43.6f, 7.0f };
	gabled(b, naveEave, 53.8f, 7.6f, false, tiles, wall, 2.0f, 0.8f);
	Arch tall = little;
	tall.w = 6.4f; tall.h = 11.0f; tall.head = 3.2f; tall.band = 1.0f; tall.posts = 2; tall.rails = 2;
	arches(b, sideOf(Right, nave), { { 9.4f, 42.4f } }, tall, 1u);
	arches(b, sideOf(Front, nave), { { 5.6f, 42.4f } }, tall, 1u);
	arches(b, sideOf(Back, nave), { { 41.8f, 42.4f } }, tall, 0u);
	const float spire[4] = { -9.2f, 9.2f, -24.0f, -5.6f };
	b.tint = wall;
	b.loft({ flat(planOf(spire), 50.0f), flat(planOf(spire), 65.0f) }, false, false);
	const float spireEave[4] = { -11.2f, 11.2f, -26.0f, -3.6f }, spireTop[4] = { -6.0f, 6.0f, -20.8f, -8.8f };
	hipped(b, spireEave, spireTop, 64.6f, 4.6f, tiles, 0.7f);
	b.tint = wall;
	b.loft({ flat(around(0.0f, -14.8f, 6.0f, 8), 67.0f), flat(around(0.0f, -14.8f, 6.0f, 8), 73.6f) }, false, false);
	const Line ring = around(0.0f, -14.8f, 6.0f, 8);
	for (size_t i = 0; i < ring.size(); ++i)
	{
		const P2 p = ring[i], q = ring[(i + 1u) % ring.size()];
		glaze(b, wallOf({ p.x, p.y, 0.0f }, { q.x, q.y, 0.0f }), { { 2.5f, 71.4f } }, { 2.2f, 2.4f, 1, 0, white, lace, 0.0f }, i % 3u == 0u ? 1u : 0u);
	}
	b.tint = tiles;
	b.loft({ flat(around(0.0f, -14.8f, 7.9f, 8), 73.2f), flat(around(0.0f, -14.8f, 7.9f, 8), 73.9f), flat(around(0.0f, -14.8f, 5.8f, 8), 77.4f), flat(around(0.0f, -14.8f, 3.4f, 8), 79.6f) }, true, true);
	lantern(0.0f, -14.8f, 79.0f, 2.9f, 6.6f, 1.4f, 8.6f);
	finial(b, { 0.0f, -14.8f, 93.6f }, 2.4f, 0.45f);

	// The porch: three arches on square posts.
	const float py0 = -64.6f, py1 = -41.0f, springs = 16.0f;
	auto bridge = [&](V3 from, V3 to, float inset, bool open) { // a wall with an arch cut out of it
		const V3 d = unit(to - from), out = cross(d, kUp);
		const float length = std::sqrt(dot(to - from, to - from)), r = length * 0.5f - inset;
		b.tint = wall;
		for (int k = 0; k < 2; ++k)
		{
			const V3 o = (from + to) * 0.5f + out * (k ? -1.4f : 0.0f), x = k ? d * -1.0f : d;
			++b.shape;
			for (int i = 0; i < 10; ++i) // strips from the arch up to the eaves
			{
				const float a0 = 3.1415927f * static_cast<float>(i) / 10.0f, a1 = 3.1415927f * static_cast<float>(i + 1) / 10.0f;
				const float u0 = r * std::cos(a0), u1 = r * std::cos(a1), v0 = springs + 7.0f * std::sin(a0), v1 = springs + 7.0f * std::sin(a1);
				b.face({ o + x * u1 + kUp * v1, o + x * u0 + kUp * v0, o + x * u0 + kUp * 25.4f, o + x * u1 + kUp * 25.4f });
			}
			for (float s : { -1.0f, 1.0f })
			{
				Ring post = { o + x * (s * length * 0.5f), o + x * (s * r), o + x * (s * r) + kUp * 25.4f, o + x * (s * length * 0.5f) + kUp * 25.4f };
				if (s > 0.0f)
					std::reverse(post.begin(), post.end());
				b.face(post);
			}
		}
		b.tint = white;
		++b.shape;
		for (int i = 0; i < 10; ++i) // its inside
		{
			auto p = [&](int k, float in) { const float a = 3.1415927f * static_cast<float>(k) / 10.0f; return (from + to) * 0.5f + d * (r * std::cos(a)) + kUp * (springs + 7.0f * std::sin(a)) - out * in; };
			b.face({ p(i, 0.0f), p(i, 1.4f), p(i + 1, 1.4f), p(i + 1, 0.0f) });
		}
		for (float s : { -1.0f, 1.0f })
		{
			const V3 at = (from + to) * 0.5f + d * (s * r);
			Ring side = { at - out * 1.4f, at, at + kUp * springs, at - out * 1.4f + kUp * springs };
			if (s > 0.0f)
				std::reverse(side.begin(), side.end());
			b.face(side);
		}
		if (open)
		{
			b.tint = white;
			b.plaque((from + to) * 0.5f + kUp * (springs + 6.6f), d, kUp, { { -0.8f, 0.0f }, { 0.8f, 0.0f }, { 1.2f, 2.6f }, { -1.2f, 2.6f } }, 0.5f);
		}
	};
	bridge({ -8.7f, py0, 0.0f }, { 8.7f, py0, 0.0f }, 2.6f, true);
	bridge({ 8.7f, py0, 0.0f }, { 8.7f, py1, 0.0f }, 4.6f, true);
	bridge({ -8.7f, py1, 0.0f }, { -8.7f, py0, 0.0f }, 4.6f, true);
	for (float x : { -1.0f, 1.0f })
	{
		b.tint = foot;
		b.box(x * 7.3f - 1.8f, x * 7.3f + 1.8f, py0 - 0.4f, py0 + 3.0f, -0.3f, 7.6f, 0.2f);
		b.tint = white;
		b.box(x * 7.3f - 1.7f, x * 7.3f + 1.7f, py0 - 0.3f, py0 + 2.9f, 15.2f, 16.3f, 0.15f);
	}
	const float porchEave[4] = { -10.4f, 10.4f, -66.5f, -41.0f }, porchTop[4] = { -0.02f, 0.02f, -57.0f, -41.0f };
	hipped(b, porchEave, porchTop, 25.0f, 6.6f, tiles, 0.8f);
	b.tint = kPaving;
	b.box(-9.6f, 9.6f, -65.6f, -41.0f, -0.3f, 0.7f, 0.15f);
	door(b, { 0.0f, -42.0f, 0.7f }, kFore, 7.0f, 11.0f, oak);

	teamBand(b, planOf(hall), 24.4f, 2.6f, 1.5f);
	teamBand(b, planOf(tower), 65.0f, 2.6f, 1.6f);
	for (float s : { -1.0f, 1.0f })
	{
		sandbags(b, { s * 48.0f, -12.0f, 0.0f }, { s * 48.0f, 14.0f, 0.0f });
		sandbags(b, { s * 48.0f, 42.0f, 0.0f }, { s * 48.0f, 56.0f, 0.0f });
		sandbags(b, { s * 25.0f - 13.0f, 61.6f, 0.0f }, { s * 25.0f + 13.0f, 61.6f, 0.0f });
		sandbags(b, { s * 25.0f - 11.0f, -45.4f, 0.0f }, { s * 25.0f + 11.0f, -45.4f, 0.0f });
		coils(b, { { s * 51.6f, -10.0f, 0.2f }, { s * 51.6f, 16.0f, 0.2f } });
	}
	coils(b, { { -40.0f, 65.6f, 0.2f }, { 40.0f, 65.6f, 0.2f } });
	flagOfTheirs(b, { -0.2f, -34.5f, 63.6f });
}

// The flats round a yard: white plaster in six blocks of three heights, wooden shutters, a small gilt dome over the front.
void yardFlats(Builder &b)
{
	begin(b);
	b.gives(46.0f, 24.0f, 20.0f);
	b.gives(-46.0f, -18.0f, 19.0f);
	b.gives(-12.0f, 20.0f, 13.0f);
	const Tint wall = { 0.77f, 0.73f, 0.64f, 0.9f, 0.0f, Plaster, 0.46f, 0.40f, 0.33f, 2.4f }, roof = { 0.36f, 0.365f, 0.325f, 0.95f, 0.0f, Deck }, cap = { 0.66f, 0.63f, 0.55f, 0.88f, 0.0f, Plaster }, foot = { 0.47f, 0.43f, 0.36f, 0.92f, 0.0f, Plaster }, brick = { 0.36f, 0.27f, 0.20f, 0.85f, 0.0f, Brick, 0.55f, 0.50f, 0.42f };
	const float ahead[4] = { 19.0f, 49.0f, -23.0f, 27.0f }, behind[4] = { -50.7f, -20.5f, -23.0f, 27.0f }, gateway[4] = { -20.0f, 19.0f, 22.5f, 36.5f }, middle[4] = { -11.0f, 19.0f, 2.0f, 22.5f }, low[4] = { -20.5f, 19.0f, -17.5f, 2.0f }, tall[4] = { -42.0f, -11.0f, 2.0f, 22.5f };
	blockOf(b, gateway, 0.0f, 37.2f, wall, roof, cap, 1.6f, 1.2f);
	blockOf(b, middle, 0.0f, 45.0f, wall, roof, cap, 1.8f, 1.2f);
	blockOf(b, low, 0.0f, 36.4f, wall, roof, cap, 1.8f, 1.2f);
	blockOf(b, ahead, 0.0f, 45.6f, wall, roof, cap, 1.8f, 1.3f);
	blockOf(b, behind, 0.0f, 45.6f, wall, roof, cap, 1.8f, 1.3f);
	blockOf(b, tall, 30.0f, 57.0f, wall, roof, cap, 1.8f, 1.2f);
	for (const float *box : { ahead, behind, gateway, low })
		footing(b, planOf(box), 2.6f, foot);
	b.tint = cap;
	for (const float *box : { ahead, behind }) // a thin course under the upper floor
		b.loft({ flat(planOf(box), 31.0f), flat(grown(planOf(box), 0.45f), 31.1f), flat(grown(planOf(box), 0.45f), 31.9f), flat(planOf(box), 32.0f) }, false, false);
	const Arch window = { 5.0f, 6.6f, 1.9f, 1, 1, { 0.62f, 0.57f, 0.47f, 0.88f, 0.0f, Plaster }, kDarkPane, { 0.36f, 0.24f, 0.13f, 0.8f, 0.0f, Wood }, 0.75f, true, false };
	const WallSide faces[4] = { sideOf(Front, ahead), sideOf(Back, behind), sideOf(Left, ahead), sideOf(Left, behind) };
	arches(b, faces[0], grid({ 7.0f, 18.6f, 31.0f, 43.0f }, { 34.2f, 22.4f }), window, 0x46u, 0x21u);
	arches(b, faces[1], grid({ 7.0f, 18.6f, 31.0f, 43.0f }, { 34.2f, 22.4f }), window, 0x29u, 0x44u);
	arches(b, faces[0], grid({ 7.0f, 43.0f }, { 10.8f }), window, 0x1u, 0x2u);
	arches(b, faces[1], grid({ 7.0f, 43.0f }, { 10.8f }), window, 0x2u, 0x1u);
	arches(b, faces[2], grid({ 5.8f, 15.4f, 24.8f }, { 34.2f, 22.4f, 10.8f }), window, 0x062u, 0x098u);
	arches(b, faces[3], { { 6.0f, 34.2f }, { 15.8f, 34.2f }, { 25.2f, 34.2f }, { 6.0f, 22.4f }, { 15.8f, 22.4f }, { 25.2f, 22.4f }, { 6.0f, 10.8f }, { 25.2f, 10.8f } }, window, 0x092u, 0x021u);
	nailed(b, faces[0], grid({ 7.0f, 18.6f, 31.0f, 43.0f }, { 37.4f, 25.6f }), 5.2f, 6.6f, 0x44u);
	nailed(b, faces[2], grid({ 5.8f, 15.4f, 24.8f }, { 37.4f, 25.6f }), 5.2f, 6.6f, 0x22u);
	const WallSide lane = sideOf(Left, gateway);
	arches(b, lane, { { 4.6f, 26.8f }, { 15.0f, 26.8f }, { 25.4f, 26.8f }, { 35.6f, 26.8f }, { 4.6f, 15.8f }, { 15.0f, 15.8f }, { 25.4f, 15.8f }, { 35.6f, 15.8f } }, window, 0x4au, 0x24u);
	arches(b, sideOf(Left, tall), grid({ 6.0f, 15.4f, 24.8f }, { 47.0f }), window, 0x2u, 0x1u);
	arches(b, sideOf(Right, tall), grid({ 6.2f, 15.6f, 25.0f }, { 47.0f }), window, 0x5u);
	arches(b, sideOf(Right, low), { { 7.0f, 25.6f }, { 19.6f, 25.6f }, { 32.0f, 25.6f }, { 7.0f, 14.4f }, { 34.0f, 14.4f } }, window, 0x0au, 0x11u);
	arches(b, sideOf(Right, behind), grid({ 7.0f, 23.0f }, { 34.2f, 22.4f, 10.8f }), window, 0x09u, 0x12u);
	arches(b, sideOf(Right, ahead), grid({ 7.0f, 23.0f }, { 34.2f }), window, 0x2u);
	// Doors under round heads, each up a step; a lamp over it.
	const Tint oak = { 0.31f, 0.20f, 0.11f, 0.8f, 0.0f, Wood };
	auto entrance = [&](const WallSide &s, float a, float z, float w, float h) {
		b.tint = brick;
		b.plaque(s.at(a, z), s.right, kUp, archOf(w, h, w * 0.5f, 1.5f, 8), 0.55f);
		b.tint = kBore;
		b.plaque(s.at(a, z, 0.5f), s.right, kUp, archOf(w, h, w * 0.5f, 0.0f, 8), 0.1f);
		b.tint = oak;
		b.plaque(s.at(a, z + (h - w * 0.5f) * 0.5f, 0.56f), s.right, kUp, w * 0.92f, h - w * 0.5f, 0.3f);
		b.tint = shaded(oak, 0.6f);
		b.plaque(s.at(a, z + (h - w * 0.5f) * 0.5f, 0.84f), s.right, kUp, 0.3f, h - w * 0.5f, 0.06f);
		b.tint = kPlainBrass;
		b.plaque(s.at(a + 0.8f, z + h * 0.35f, 0.84f), s.right, kUp, 0.35f, 1.0f, 0.3f);
		if (z < 1.0f)
		{
			b.tint = kTrimStone;
			b.block({ { s.at(a - w * 0.7f, -0.3f, 0.0f), s.at(a + w * 0.7f, -0.3f, 0.0f), s.at(a + w * 0.7f, 0.6f, 0.0f), s.at(a - w * 0.7f, 0.6f, 0.0f) }, { s.at(a - w * 0.7f, -0.3f, 2.4f), s.at(a + w * 0.7f, -0.3f, 2.4f), s.at(a + w * 0.7f, 0.6f, 2.4f), s.at(a - w * 0.7f, 0.6f, 2.4f) } });
		}
		lit(b, s.at(a, z + h + 2.4f, 0.5f), s.right, kUp, 1.2f, 0.9f);
	};
	entrance(faces[0], 25.0f, 0.3f, 7.0f, 12.4f);
	entrance(faces[1], 25.0f, 0.3f, 7.0f, 12.4f);
	entrance(faces[3], 15.8f, 0.3f, 6.4f, 12.0f);
	// The gates into the yard: an arch of brick, dark within, an iron grille.
	auto gate = [&](const WallSide &s, float m) {
		b.tint = brick;
		b.plaque(s.at(m, -0.3f), s.right, kUp, archOf(13.6f, 12.8f, 5.6f, 2.0f, 10), 0.7f);
		b.tint = kBore;
		b.plaque(s.at(m, -0.2f, 0.62f), s.right, kUp, archOf(13.6f, 12.8f, 5.6f, 0.0f, 10), 0.12f);
		b.tint = kWroughtIron;
		for (int i = 0; i < 9; ++i)
		{
			const float x = -6.0f + 1.5f * static_cast<float>(i);
			bar(b, s.at(m + x, 0.2f, 1.0f), s.at(m + x, 7.0f + 5.2f * std::sqrt(std::max(1.0f - x * x / 46.0f, 0.0f)), 1.0f), 0.17f);
		}
		for (float z : { 0.8f, 7.0f })
			bar(b, s.at(m - 6.6f, z, 1.0f), s.at(m + 6.6f, z, 1.0f), 0.24f);
	};
	gate(lane, 19.0f);
	gate(sideOf(Right, low), 21.0f);
	// The dome over the front block.
	b.tint = cap;
	b.loft({ flat(around(34.0f, 2.0f, 12.0f, 16), 43.4f), flat(around(34.0f, 2.0f, 12.0f, 16), 45.0f), flat(around(34.0f, 2.0f, 11.2f, 16), 45.4f) }, false, true);
	shell(b, { 34.0f, 2.0f, 45.0f }, 10.6f, 6.2f, 20, kWarmGilt, 0.06f, 10);
	finial(b, { 34.0f, 2.0f, 51.0f }, 2.6f, 0.7f);
	// A walk on two arches from the low roof to the tall block, stairs up to the middle roof.
	b.tint = wall;
	b.box(-19.6f, -11.6f, -4.0f, 2.2f, 34.2f, 42.4f, 0.1f);
	b.tint = cap;
	b.box(-20.2f, -11.2f, -4.5f, 2.2f, 42.2f, 43.0f, 0.15f);
	const WallSide hut = { { -19.6f, -4.0f, 0.0f }, kFore, 8.0f };
	entrance(hut, 4.0f, 34.8f, 3.8f, 6.4f);
	stairs(b, { 6.0f, -3.2f, 34.8f }, { 15.0f, -3.2f, 43.4f }, 4.4f, 9, kTrimStone);
	b.tint = kTrimStone;
	b.box(15.0f, 18.8f, -5.4f, 2.2f, 34.0f, 43.4f, 0.1f);
	balusters(b, { 6.0f, -5.6f, 35.0f }, { 15.0f, -5.6f, 43.4f }, 3.4f, 1.1f, kWroughtIron);
	balusters(b, { 15.0f, -5.4f, 43.4f }, { 18.6f, -5.4f, 43.4f }, 3.4f, 0.9f, kWroughtIron);
	// The iron stairs on the right.
	const WallSide yard = sideOf(Right, ahead);
	const Tint iron = { 0.20f, 0.18f, 0.165f, 0.75f, 0.2f, Smooth };
	landing(b, yard, 18.0f, 28.6f, 20.6f, 3.6f, iron);
	flight(b, yard, 3.0f, 0.0f, 18.2f, 20.6f, 0.5f, 3.0f, iron);
	entrance(sideOf(Right, ahead), 23.0f, 21.0f, 4.6f, 8.6f);
	arches(b, sideOf(Right, ahead), grid({ 7.0f }, { 23.6f, 9.6f }), window, 0x2u);

	// On the roofs: what people keep there.
	aircons(b, faces[0], grid({ 12.8f, 37.2f }, { 24.4f }));
	aircons(b, sideOf(Right, behind), { { 15.0f, 24.0f }, { 15.0f, 36.0f } });
	vent(b, -36.0f, -14.0f, 43.8f, 1.8f, 3.4f);
	cooler(b, -32.0f, -28.0f, 14.6f, 18.2f, 55.2f, 3.0f);
	tank(b, -36.0f, 8.0f, 55.2f, 2.8f, 6.0f, 1.6f, kCanTin);
	saucer(b, V3{ -16.0f, 6.0f, 55.2f } + kUp * 3.1f, { -0.94f, -0.34f, 0.0f }, 2.6f);
	aerial(b, { -20.0f, 18.0f, 55.2f }, 6.0f, { 0.87f, 0.50f, 0.0f });
	aerial(b, { 24.0f, -18.0f, 43.8f }, 6.0f, { 0.17f, 0.98f, 0.0f });
	clothesline(b, { -4.0f, 6.0f, 43.2f }, { 14.0f, 6.0f, 43.2f });
	rooflight(b, 4.0f, 15.0f, 43.2f, 5.0f, 5.0f, 2.2f);
	vent(b, 12.0f, 29.0f, 35.6f, 1.4f, 2.6f);
	b.tint = kChest;
	b.box(-14.0f, -10.0f, 27.0f, 31.0f, 35.5f, 38.2f, 0.2f);
	duct(b, { 13.0f, -12.0f, 36.2f }, { -8.0f, -12.0f, 36.2f }, 2.0f, 1.8f);
	downpipe(b, faces[0], 1.6f, 1.0f, 43.0f);
	downpipe(b, faces[1], 48.4f, 1.0f, 43.0f);
	downpipe(b, lane, 38.0f, 1.0f, 34.6f);
	whirler(b, { -40.5f, -10.2f, 43.8f }, 2.3f, "SPIN VENT", "SPIN");

	teamBand(b, planOf(ahead), 19.0f, 2.4f, 1.0f);
	teamBand(b, planOf(behind), 19.0f, 2.4f, 1.0f);
	sandbags(b, { 53.0f, -14.0f, 0.0f }, { 53.0f, -4.0f, 0.0f });
	sandbags(b, { 53.0f, 9.0f, 0.0f }, { 53.0f, 24.0f, 0.0f });
	sandbags(b, { -54.0f, -18.0f, 0.0f }, { -54.0f, -3.0f, 0.0f });
	sandbags(b, { -54.0f, 8.0f, 0.0f }, { -54.0f, 22.0f, 0.0f });
	sandbags(b, { 24.0f, 31.0f, 0.0f }, { 44.0f, 31.0f, 0.0f });
	coils(b, { { -18.0f, 35.0f, 37.0f }, { 18.0f, 35.0f, 37.0f } }, 2.8f);
	coils(b, { { 47.0f, -20.0f, 45.8f }, { 47.0f, 25.0f, 45.8f } }, 2.8f);
	flagOfTheirs(b, { 34.3f, 2.5f, 48.9f });
}

// The flats with shops below: ochre stone, pairs of tall windows on iron balconies, four red awnings on each side.
void balconyFlats(Builder &b)
{
	begin(b);
	b.gives(24.0f, 18.0f, 13.0f);
	b.gives(-22.0f, -16.0f, 12.0f);
	const Tint wall = { 0.66f, 0.565f, 0.41f, 0.9f, 0.0f, Plaster, 0.40f, 0.31f, 0.22f, 2.6f }, lowWall = { 0.55f, 0.48f, 0.36f, 0.92f, 0.0f, Plaster }, stone = { 0.64f, 0.58f, 0.46f, 0.88f, 0.0f, Plaster }, red = { 0.34f, 0.14f, 0.115f, 0.95f, 0.0f, Plaster };
	const float ahead[4] = { 0.0f, 25.0f, -20.7f, 20.7f }, behind[4] = { -25.0f, 0.0f, -10.6f, 20.4f }, base[4] = { -25.2f, 25.2f, -22.6f, 22.4f };
	const Line lower = { { -25.0f, -22.6f }, { -0.4f, -22.6f }, { -0.4f, -20.9f }, { 25.2f, -20.9f }, { 25.2f, 20.9f }, { -0.4f, 20.9f }, { -0.4f, 22.4f }, { -25.0f, 22.4f } };
	walled(b, planOf(base), 0.0f, 18.9f, lowWall, kPebbles, stone, 1.0f, 1.0f);
	const float annexL[4] = { -25.2f, -0.4f, 14.0f, 22.4f }, annexR[4] = { -25.2f, -0.4f, -22.6f, -10.0f };
	blockOf(b, annexL, 17.0f, 22.2f, wall, kPebbles, stone, 1.2f, 1.0f);
	blockOf(b, annexR, 17.0f, 22.2f, wall, kPebbles, stone, 1.2f, 1.0f);
	blockOf(b, ahead, 17.0f, 45.2f, wall, kPebbles, stone, 3.2f, 1.4f);
	blockOf(b, behind, 17.0f, 45.2f, wall, kPebbles, stone, 3.2f, 1.4f);
	footing(b, planOf(base), 1.8f, { 0.40f, 0.36f, 0.29f, 0.92f, 0.0f, Plaster });
	ledge(b, planOf(base), 19.0f, 1.5f, 0.9f, stone);
	ledge(b, planOf(ahead), 40.2f, 1.5f, 1.0f, stone);
	ledge(b, planOf(behind), 40.2f, 1.5f, 1.0f, stone);
	quoins(b, ahead, 21.0f, 40.0f, stone, 0.75f);
	quoins(b, behind, 21.0f, 40.0f, stone, 0.75f, 5u);
	const Arch window = { 2.6f, 7.0f, 1.3f, 1, 2, stone, kDarkPane, { 0.55f, 0.50f, 0.40f, 0.8f, 0.0f, Plaster }, 0.6f, false, false };
	for (int k = 0; k < 2; ++k)
	{
		const WallSide a = sideOf(k ? Right : Left, ahead), c = sideOf(k ? Right : Left, behind);
		auto across = [&](float x) { return k ? x : 25.0f - x; };
		auto back = [&](float x) { return k ? x + 25.0f : -x; };
		Spots pairs, floors, rears, rearFloors;
		for (float z : { 31.4f, 21.6f })
			for (float x : { 19.4f, 6.2f })
			{
				pairs.push_back({ across(x) - 1.9f, z });
				pairs.push_back({ across(x) + 1.9f, z });
				floors.push_back({ across(x), z - 0.4f });
			}
		for (float x : { -5.4f, -19.4f })
		{
			rears.push_back({ back(x) - 1.9f, 31.4f });
			rears.push_back({ back(x) + 1.9f, 31.4f });
			rearFloors.push_back({ back(x), 31.0f });
		}
		arches(b, a, pairs, window, k ? 0x5au : 0x36u);
		arches(b, c, rears, window, k ? 0x3u : 0xcu);
		balconies(b, a, floors, 9.0f, 2.9f, 3.4f, kWroughtIron, lowWall);
		balconies(b, c, rearFloors, 9.0f, 2.9f, 3.4f, kWroughtIron, lowWall);
		nailed(b, a, { { across(19.4f), 35.0f }, { across(6.2f), 25.0f } }, 6.0f, 6.4f, k ? 0x1u : 0x3u);
		door(b, c.at(back(-12.4f), 20.8f), c.right, 3.4f, 7.0f, { 0.29f, 0.19f, 0.11f, 0.8f, 0.0f, Wood });
		const WallSide street = sideOf(k ? Right : Left, base);
		auto along = [&](float x) { return k ? x + 25.2f : 25.2f - x; };
		const float shops[4] = { 18.7f, 6.3f, -6.2f, -18.7f };
		for (int i = 0; i < 4; ++i)
		{
			const float m = along(shops[i]);
			b.tint = stone; // a pier each side
			for (float e : { -6.0f, 6.0f })
				b.plaque(street.at(m + e, 8.0f), street.right, kUp, 1.0f, 16.0f, 0.5f);
			if (i == 1 || i == 2)
				shop(b, street, m - 5.0f, m + 5.0f, 0.4f, 9.6f, 3, i == 1 ? 2 : 0, { 0.24f, 0.17f, 0.11f, 0.75f, 0.0f, Wood }, i == 1 ? kWarmLamp : V3{ 0.0f, 0.0f, 0.0f }, kDarkPane);
			else
				shutter(b, street.at(m, 0.3f), street.right, 9.6f, 9.6f, { 0.35f, 0.35f, 0.34f, 0.8f, 0.0f, Plaster });
			spread(b, street, m - 5.4f, m + 5.4f, 12.4f, 8.4f, 4.6f, red, {}, 1.2f);
			b.tint = i & 1 ? Tint{ 0.42f, 0.38f, 0.28f, 0.8f, 0.0f, Plaster } : Tint{ 0.24f, 0.30f, 0.27f, 0.8f, 0.0f, Plaster };
			b.plaque(street.at(m, 14.6f), street.right, kUp, 9.8f, 2.6f, 0.4f, 0.1f);
			b.tint = { 0.70f, 0.66f, 0.55f, 0.7f, 0.0f, Plaster };
			script(b, street.at(m, 14.6f, 0.46f), street.right, 8.4f, 1.5f, static_cast<uint32_t>(17 + i * 5 + k), i & 1 ? 5 : 7);
		}
		const WallSide annex = sideOf(k ? Right : Left, base);
		glaze(b, annex, { { along(-19.6f), 17.2f }, { along(-5.2f), 17.2f } }, { 3.4f, 1.8f, 1, 0, stone, kDarkPane, 0.4f }, k ? 1u : 2u);
	}
	// The street front: two rows of small windows, a painted-over wall below; the back the same.
	const Pane small = { 3.0f, 4.6f, 1, 1, { 0.45f, 0.38f, 0.27f, 0.8f, 0.0f, Wood }, kDarkPane, 0.4f };
	dressed(b, sideOf(Front, ahead), grid({ 8.0f, 20.7f, 33.4f }, { 35.4f, 26.6f }), small, stone, 1, 0x2au, 0x05u);
	dressed(b, sideOf(Back, behind), grid({ 6.4f, 15.5f, 24.6f }, { 35.4f, 26.6f }), small, stone, 1, 0x11u, 0x20u);
	const WallSide front = sideOf(Front, base), rear = sideOf(Back, base);
	mended(b, front, { { 34.0f, 10.0f } }, 1.3f, { 0.52f, 0.46f, 0.36f, 0.9f, 0.0f, Plaster });
	door(b, front.at(22.6f, 0.0f), front.right, 5.0f, 9.6f, { 0.27f, 0.17f, 0.10f, 0.8f, 0.0f, Wood });
	b.tint = stone;
	b.plaque(front.at(22.6f, 11.6f), front.right, kUp, 8.0f, 1.0f, 2.2f, 0.15f);
	lit(b, front.at(22.6f, 10.8f, 1.1f), front.right, kUp, 1.8f, 0.5f);
	door(b, rear.at(14.0f, 0.0f), rear.right, 4.4f, 9.0f, { 0.30f, 0.30f, 0.28f, 0.7f, 0.0f, Plaster });
	b.tint = kGreyCase;
	b.plaque(rear.at(30.0f, 5.0f), rear.right, kUp, 4.0f, 5.0f, 1.2f, 0.15f);
	for (float a : { 28.8f, 31.2f })
		b.rod(rear.at(a, 7.4f, 0.6f), rear.at(a, 18.6f, 0.6f), 0.25f, 5);
	downpipe(b, sideOf(Front, ahead), 2.4f, 21.0f, 42.0f);
	downpipe(b, sideOf(Back, behind), 1.8f, 21.0f, 42.0f);
	downpipe(b, sideOf(Back, behind), 29.2f, 21.0f, 42.0f);
	aircons(b, sideOf(Front, ahead), { { 14.4f, 25.6f }, { 27.0f, 34.2f } });
	// On the roofs, each in its high kerb.
	b.tint = wall;
	b.box(-3.6f, 3.0f, 6.0f, 13.0f, 41.8f, 47.4f, 0.1f);
	b.tint = stone;
	b.box(-4.0f, 3.4f, 5.6f, 13.4f, 47.2f, 47.9f, 0.12f);
	door(b, { 3.0f, 9.5f, 42.0f }, kLeft, 2.8f, 4.6f, { 0.29f, 0.19f, 0.11f, 0.8f, 0.0f, Wood });
	fans(b, { 14.0f, -12.0f, 42.0f }, kFore, 2, 4.4f, 3.0f);
	vent(b, 20.0f, 14.0f, 42.0f, 1.3f, 2.8f);
	vent(b, 10.0f, 16.0f, 42.0f, 1.0f, 2.2f);
	tank(b, -16.0f, 12.0f, 42.0f, 2.6f, 5.0f, 1.2f, kCanTin);
	rooflight(b, -14.0f, -2.0f, 42.0f, 6.0f, 5.0f, 2.0f);
	saucer(b, V3{ -21.0f, 3.0f, 42.0f } + kUp * 2.4f, { -0.94f, 0.34f, 0.0f }, 2.0f);
	aerial(b, { 3.0f, -16.0f, 42.0f }, 6.0f, { 0.77f, 0.64f, 0.0f });
	clothesline(b, { -22.0f, -16.4f, 21.0f }, { -4.0f, -16.4f, 21.0f });
	b.tint = kChest;
	b.box(-20.0f, -17.0f, 15.5f, 18.0f, 20.9f, 23.0f, 0.15f);

	teamBand(b, planOf(ahead), 29.6f, 1.6f, 0.5f);
	teamBand(b, planOf(behind), 29.6f, 1.6f, 0.5f);
	sandbags(b, { 29.0f, -18.0f, 0.0f }, { 29.0f, -6.0f, 0.0f });
	sandbags(b, { 29.0f, 6.0f, 0.0f }, { 29.0f, 18.0f, 0.0f });
	sandbags(b, { -29.0f, -8.0f, 0.0f }, { -29.0f, 16.0f, 0.0f });
	coils(b, { { 23.8f, -18.0f, 45.4f }, { 23.8f, 18.0f, 45.4f } }, 2.6f);
	coils(b, { { -23.8f, -9.0f, 45.4f }, { -23.8f, 18.0f, 45.4f } }, 2.6f);
	flagOfTheirs(b, { 13.0f, 0.1f, 42.2f });
}

// The old hotel: cracked white plaster under a parapet of olive stone, green doors, tall windows to the street.
void oldHotel(Builder &b)
{
	begin(b);
	b.gives(35.0f, 20.0f, 16.0f);
	b.gives(-34.0f, -14.0f, 17.0f);
	const Tint wall = { 0.80f, 0.775f, 0.70f, 0.9f, 0.0f, Plaster, 0.50f, 0.42f, 0.33f, 2.3f }, olive = { 0.32f, 0.31f, 0.255f, 0.9f, 0.0f, Stone, 0.22f, 0.21f, 0.17f }, roof = { 0.27f, 0.275f, 0.275f, 0.95f, 0.0f, Deck }, green = { 0.33f, 0.335f, 0.17f, 0.75f, 0.0f, Wood }, stone = { 0.66f, 0.62f, 0.52f, 0.88f, 0.0f, Plaster };
	const float ahead[4] = { 0.0f, 36.0f, -7.3f, 22.5f }, low[4] = { 0.0f, 35.0f, -18.4f, -7.3f }, behind[4] = { -36.0f, 0.0f, -19.5f, 28.6f };
	blockOf(b, ahead, 0.0f, 48.2f, wall, roof, olive, 2.2f, 1.5f);
	blockOf(b, low, 0.0f, 37.4f, wall, roof, olive, 1.8f, 1.2f);
	blockOf(b, behind, 0.0f, 48.2f, wall, roof, olive, 2.2f, 1.5f);
	for (const float *box : { ahead, behind })
	{
		b.tint = olive;
		b.loft({ flat(planOf(box), 44.0f), flat(grown(planOf(box), 0.3f), 44.1f), flat(grown(planOf(box), 0.3f), 47.0f) }, false, false);
		ledge(b, planOf(box), 43.0f, 1.3f, 0.9f, stone);
		footing(b, planOf(box), 2.8f, { 0.44f, 0.41f, 0.34f, 0.92f, 0.0f, Plaster });
	}
	footing(b, planOf(low), 2.8f, { 0.44f, 0.41f, 0.34f, 0.92f, 0.0f, Plaster });
	ledge(b, planOf(low), 33.2f, 1.1f, 0.7f, stone);
	// The side with the entrances.
	const WallSide left = sideOf(Left, ahead), leftRear = sideOf(Left, behind), right = sideOf(Right, behind), rightLow = sideOf(Right, low), rightUp = sideOf(Right, ahead);
	const Pane wide = { 6.0f, 4.6f, 2, 0, { 0.42f, 0.43f, 0.27f, 0.75f, 0.0f, Wood }, kDarkPane, 0.4f };
	dressed(b, left, { { 6.0f, 36.6f }, { 17.0f, 36.6f }, { 28.4f, 36.6f }, { 6.0f, 22.0f }, { 28.4f, 22.0f } }, wide, stone, 1, 0x12u, 0x8u, { 0.44f, 0.43f, 0.34f, 0.85f, 0.0f, Plaster });
	dressed(b, leftRear, grid({ 6.5f, 18.0f, 30.0f }, { 36.6f, 22.0f }), wide, stone, 1, 0x29u, 0x10u, { 0.44f, 0.43f, 0.34f, 0.85f, 0.0f, Plaster });
	nailed(b, left, { { 6.0f, 36.6f }, { 28.4f, 22.0f } }, 6.0f, 4.6f, 0x2u);
	auto entrance = [&](const WallSide &s, float a, float w, float h) {
		b.tint = stone;
		b.plaque(s.at(a, h * 0.5f), s.right, kUp, w + 2.6f, h + 1.6f, 0.45f);
		b.plaque(s.at(a, h + 1.6f), s.right, kUp, w + 4.0f, 1.0f, 2.0f, 0.2f);
		b.tint = green;
		for (float e : { -0.25f, 0.25f })
			b.plaque(s.at(a + w * e, h * 0.5f, 0.42f), s.right, kUp, w * 0.48f, h - 0.6f, 0.3f);
		b.tint = shaded(green, 0.7f);
		for (float e : { -0.25f, 0.25f })
			for (float z : { 0.27f, 0.72f })
				b.plaque(s.at(a + w * e, h * z, 0.7f), s.right, kUp, w * 0.32f, h * 0.36f, 0.12f, 0.06f);
		b.tint = kPlainBrass;
		b.plaque(s.at(a + 0.6f, h * 0.45f, 0.7f), s.right, kUp, 0.35f, 0.9f, 0.4f);
		b.tint = kTrimStone;
		b.block({ { s.at(a - w * 0.8f, -0.3f), s.at(a + w * 0.8f, -0.3f), s.at(a + w * 0.8f, 0.5f), s.at(a - w * 0.8f, 0.5f) }, { s.at(a - w * 0.8f, -0.3f, 2.6f), s.at(a + w * 0.8f, -0.3f, 2.6f), s.at(a + w * 0.8f, 0.5f, 2.6f), s.at(a - w * 0.8f, 0.5f, 2.6f) } });
		lit(b, s.at(a, h + 0.9f, 1.2f), s.right, kUp, 1.8f, 0.5f);
	};
	entrance(left, 18.0f, 6.0f, 12.0f);
	entrance(leftRear, 9.0f, 6.0f, 12.0f);
	entrance(leftRear, 26.0f, 6.0f, 12.0f);
	const Pane streetLevel = { 5.0f, 5.6f, 1, 1, { 0.42f, 0.43f, 0.27f, 0.75f, 0.0f, Wood }, kDarkPane, 0.4f };
	dressed(b, left, { { 6.0f, 8.0f }, { 29.6f, 8.0f } }, streetLevel, stone, 1, 0x1u);
	outboard(b, left.at(11.8f, 26.4f, 4.8f), left.out(), { 6.6f, 9.0f, { 0.13f, 0.18f, 0.15f, 0.7f, 0.0f, Plaster }, { 0.42f, 0.37f, 0.24f, 0.6f, 0.0f, Plaster }, { 0.76f, 0.66f, 0.42f, 0.7f, 0.0f, Plaster }, 41u, 3, Neon, 2 });
	// The street: tall narrow windows with leaves of slats folded back.
	const Pane tall = { 3.0f, 8.6f, 1, 2, { 0.42f, 0.43f, 0.27f, 0.75f, 0.0f, Wood }, kDarkPane, 0.4f };
	auto folded = [&](const WallSide &s, const Spots &at, uint32_t lamps, uint32_t blinds) {
		dressed(b, s, at, tall, stone, 1, lamps, blinds);
		put(b, s, at);
		for (float e : { -1.0f, 1.0f })
		{
			b.tint = green;
			b.plaque(s.at(at[0].x + e * 3.5f, at[0].y, 0.3f), s.right, kUp, 2.0f, 8.6f, 0.3f);
			b.tint = shaded(green, 0.65f);
			for (float z : { -2.2f, 2.0f })
				b.plaque(s.at(at[0].x + e * 3.5f, at[0].y + z, 0.6f), s.right, kUp, 1.4f, 3.4f, 0.08f);
		}
		b.use(green);
	};
	folded(right, grid({ 7.0f, 18.0f, 29.0f }, { 35.4f, 21.4f }), 0x12u, 0x20u);
	folded(rightLow, grid({ 7.0f, 17.5f, 28.0f }, { 24.4f }), 0x4u, 0x1u);
	entrance(right, 10.0f, 5.0f, 10.4f);
	entrance(right, 26.0f, 5.0f, 10.4f);
	entrance(rightLow, 17.5f, 5.0f, 10.4f);
	dressed(b, rightUp, { { 11.0f, 40.4f }, { 25.0f, 40.4f } }, { 4.0f, 3.4f, 1, 0, { 0.42f, 0.43f, 0.27f, 0.75f, 0.0f, Wood }, kDarkPane, 0.3f }, stone, 0, 0x1u);
	dressed(b, rightLow, { { 6.0f, 8.0f }, { 29.4f, 8.0f } }, streetLevel, stone, 1, 0x2u);
	// The ends are blank, mended many times; an old advertisement has nearly gone.
	const WallSide front = sideOf(Front, ahead), rear = sideOf(Back, behind);
	mended(b, front, { { 7.0f, 12.0f } }, 1.5f, { 0.72f, 0.69f, 0.61f, 0.9f, 0.0f, Plaster });
	mended(b, rear, { { 38.0f, 12.0f } }, 1.7f, { 0.72f, 0.69f, 0.61f, 0.9f, 0.0f, Plaster });
	b.tint = { 0.62f, 0.60f, 0.53f, 0.9f, 0.0f, Plaster };
	b.plaque(front.at(14.9f, 23.0f), front.right, kUp, 18.0f, 9.0f, 0.1f);
	b.tint = { 0.34f, 0.40f, 0.42f, 0.9f, 0.0f, Plaster };
	script(b, front.at(14.9f, 24.6f, 0.14f), front.right, 15.0f, 3.0f, 5u, 6);
	b.tint = { 0.52f, 0.31f, 0.21f, 0.9f, 0.0f, Plaster };
	script(b, front.at(14.9f, 20.6f, 0.14f), front.right, 13.0f, 1.6f, 23u, 9);
	aircons(b, rear, { { 14.0f, 20.0f }, { 34.0f, 28.0f } });
	aircons(b, right, { { 13.0f, 28.4f }, { 24.0f, 28.4f } });
	downpipe(b, left, 1.6f, 1.0f, 41.6f);
	downpipe(b, leftRear, 35.0f, 1.0f, 41.6f);
	downpipe(b, front, 27.4f, 1.0f, 41.6f);
	downpipe(b, rear, 2.0f, 1.0f, 41.6f);
	// The roofs.
	b.tint = wall;
	b.box(-8.0f, -0.6f, 4.0f, 13.0f, 45.6f, 53.0f, 0.1f);
	b.tint = olive;
	b.box(-8.5f, -0.2f, 3.5f, 13.5f, 52.8f, 53.6f, 0.15f);
	door(b, { -8.0f, 8.5f, 46.1f }, kOnBack, 3.4f, 5.6f, green);
	tank(b, -28.0f, -11.0f, 46.0f, 3.4f, 6.6f, 2.0f, kCanTin);
	fans(b, { 14.0f, 14.0f, 46.0f }, kFore, 2, 5.0f, 3.4f);
	cooler(b, 24.6f, 29.4f, -2.0f, 2.0f, 46.0f, 3.6f);
	rooflight(b, -26.0f, 16.0f, 46.0f, 9.0f, 6.0f, 2.4f);
	vent(b, -14.0f, 24.0f, 46.0f, 1.6f, 3.0f);
	vent(b, 6.0f, -1.0f, 46.0f, 1.2f, 2.4f);
	vent(b, 28.0f, -13.0f, 35.6f, 1.4f, 2.8f);
	duct(b, { 6.0f, -13.0f, 36.2f }, { 22.0f, -13.0f, 36.2f }, 2.4f, 2.0f);
	saucer(b, V3{ -14.0f, -12.0f, 46.0f } + kUp * 3.1f, { -0.87f, -0.50f, 0.0f }, 2.6f);
	aerial(b, { 32.0f, 18.0f, 46.0f }, 6.6f, { 0.94f, 0.34f, 0.0f });
	aerial(b, { -33.0f, 25.0f, 46.0f }, 6.0f, { 0.34f, 0.94f, 0.0f });
	clothesline(b, { -32.0f, 5.0f, 46.0f }, { -14.0f, 5.0f, 46.0f });

	teamBand(b, planOf(ahead), 28.6f, 2.4f, 0.6f);
	teamBand(b, planOf(behind), 28.6f, 2.4f, 0.6f);
	sandbags(b, { 40.0f, -4.0f, 0.0f }, { 40.0f, 20.0f, 0.0f });
	sandbags(b, { -40.0f, -14.0f, 0.0f }, { -40.0f, 10.0f, 0.0f });
	sandbags(b, { -34.0f, -23.4f, 0.0f }, { -18.0f, -23.4f, 0.0f });
	coils(b, { { 34.4f, -5.0f, 48.4f }, { 34.4f, 20.0f, 48.4f } }, 2.8f);
	coils(b, { { -34.4f, -17.0f, 48.4f }, { -34.4f, 26.0f, 48.4f } }, 2.8f);
	flagOfTheirs(b, { 0.0f, 1.5f, 47.7f });
}

// The shop on the corner: glass below, a slab of stone that runs round it like a brim, a leaning roof over the rooms upstairs.
void brimShop(Builder &b)
{
	begin(b);
	b.gives(15.0f, -8.0f, 11.0f);
	b.gives(-13.0f, 10.0f, 10.0f);
	const Tint wall = { 0.72f, 0.665f, 0.60f, 0.9f, 0.0f, Plaster, 0.50f, 0.40f, 0.31f, 1.9f }, cap = { 0.56f, 0.53f, 0.47f, 0.88f, 0.0f, Plaster }, edge = { 0.46f, 0.385f, 0.29f, 0.9f, 0.0f, Concrete }, grey = { 0.38f, 0.37f, 0.36f, 0.85f, 0.0f, Plaster }, teal = { 0.33f, 0.43f, 0.43f, 0.75f, 0.0f, Plaster }, wine = { 0.27f, 0.13f, 0.12f, 0.75f, 0.0f, Wood }, red = { 0.40f, 0.10f, 0.08f, 0.6f, 0.0f, Plaster };
	const Line lower = { { 16.2f, 15.6f }, { 0.8f, 15.6f }, { 0.8f, 9.0f }, { -15.6f, 9.0f }, { -15.6f, -13.4f }, { 3.4f, -13.4f }, { 13.0f, -7.9f }, { 16.5f, 3.0f } };
	const Line upper = { { 16.7f, 16.0f }, { 0.5f, 16.0f }, { 0.5f, 11.0f }, { -16.0f, 11.0f }, { -16.0f, -13.9f }, { 3.8f, -13.9f }, { 13.4f, -8.2f }, { 17.1f, 3.0f } };
	const Line brim = { { 17.6f, 16.6f }, { -16.6f, 16.6f }, { -16.6f, -18.0f }, { -15.4f, -19.0f }, { 5.2f, -19.0f }, { 16.0f, -12.8f }, { 17.6f, -10.6f } };
	auto sides = [](const Line &plan) { std::vector<WallSide> s; for (size_t i = 0; i < plan.size(); ++i) { const P2 p = plan[i], q = plan[(i + 1u) % plan.size()]; s.push_back(wallOf({ p.x, p.y, 0.0f }, { q.x, q.y, 0.0f })); } return s; };
	b.tint = wall;
	b.loft({ flat(lower, -0.3f), flat(lower, 14.2f) }, false, false);
	footing(b, lower, 1.6f, { 0.24f, 0.22f, 0.20f, 0.9f, 0.0f, Concrete }, 0.3f);
	b.tint = edge;
	b.loft({ flat(grown(brim, -0.5f), 14.0f), flat(brim, 14.5f), flat(brim, 16.4f), flat(grown(brim, -0.9f), 16.5f) }, true, false);
	b.tint = kPebbles;
	++b.shape;
	b.face(flat(grown(brim, -0.9f), 16.45f));
	// The upper floor under a roof that falls towards the yard.
	auto at = [](const Line &plan, float up) { Ring r; for (P2 p : plan) r.push_back({ p.x, p.y, 31.9f - 0.183f * p.y + up }); return r; };
	b.tint = wall;
	b.loft({ flat(upper, 16.4f), at(upper, -0.8f) }, false, false);
	b.tint = grey;
	b.loft({ flat(upper, 22.4f), flat(grown(upper, 0.35f), 22.5f), flat(grown(upper, 0.35f), 23.5f), flat(upper, 23.6f) }, false, false);
	b.tint = cap;
	b.loft({ at(upper, -0.9f), at(grown(upper, 0.45f), -0.8f), at(grown(upper, 0.45f), 0.0f), at(grown(upper, -1.1f), 0.0f), at(grown(upper, -1.1f), -1.4f) }, false, false);
	b.tint = kRoofDust;
	++b.shape;
	b.face(at(grown(upper, -1.1f), -1.4f));
	const std::vector<WallSide> street = sides(lower), rooms = sides(upper);
	// Glass on four sides, posts painted red between.
	const V3 cool = { 0.90f, 0.92f, 0.80f }, none = { 0.0f, 0.0f, 0.0f };
	shop(b, street[3], 2.2f, 19.0f, 1.6f, 11.4f, 5, 3, kBlackFrame, none, kDarkPane);
	shop(b, street[4], 1.0f, 18.2f, 1.6f, 11.4f, 5, 2, kBlackFrame, cool, kDarkPane);
	shop(b, street[5], 0.8f, street[5].width - 0.8f, 1.6f, 11.4f, 3, 1, kBlackFrame, cool, kDarkPane);
	shop(b, street[6], 0.8f, street[6].width - 0.8f, 1.6f, 11.4f, 3, -1, kBlackFrame, none, kDarkPane);
	shop(b, street[7], 0.8f, 9.4f, 1.6f, 11.4f, 3, -1, kBlackFrame, cool, kDarkPane);
	b.tint = red;
	for (size_t i = 4u; i < 8u; ++i)
		b.plaque(street[i].at(0.0f, 7.0f), street[i].right, kUp, 0.9f, 13.4f, 0.55f);
	const std::vector<std::pair<int, float>> goods = { { 4, 4.0f }, { 4, 14.6f }, { 5, 9.0f }, { 6, 3.6f }, { 7, 5.0f } };
	for (size_t i = 0; i < goods.size(); ++i) // bills stuck on the panes
	{
		const WallSide &s = street[static_cast<size_t>(goods[i].first)];
		b.tint = i & 1u ? Tint{ 0.62f, 0.52f, 0.26f, 0.9f, 0.0f, Plaster } : Tint{ 0.60f, 0.58f, 0.52f, 0.9f, 0.0f, Plaster };
		b.plaque(s.at(goods[i].second, 4.6f + 0.6f * static_cast<float>(i % 3u), 0.5f), s.right, kUp, 1.7f, 2.3f, 0.08f);
	}
	placard(b, street[4].at(9.6f, 12.7f, 0.2f), street[4].right, { 13.0f, 2.0f, { 0.38f, 0.10f, 0.08f, 0.7f, 0.0f, Plaster }, grey, { 0.78f, 0.73f, 0.60f, 0.7f, 0.0f, Plaster }, 91u, 9 });
	placard(b, street[7].at(5.0f, 12.7f, 0.2f), street[7].right, { 8.4f, 2.0f, { 0.12f, 0.25f, 0.30f, 0.7f, 0.0f, Plaster }, grey, { 0.78f, 0.73f, 0.60f, 0.7f, 0.0f, Plaster }, 14u, 6, Dead });
	// The yard: a roller shutter, a door in the recess behind a white fence.
	shutter(b, street[0].at(8.0f, 0.2f), street[0].right, 12.6f, 12.4f, { 0.38f, 0.42f, 0.46f, 0.7f, 0.0f, Plaster });
	door(b, street[2].at(7.6f, 0.4f), street[2].right, 5.2f, 9.4f, teal);
	glaze(b, street[2], { { 13.4f, 7.4f } }, { 3.4f, 4.4f, 1, 1, wine, kDarkPane, 0.5f }, 1u);
	b.tint = { 0.68f, 0.67f, 0.63f, 0.8f, 0.0f, Wood };
	for (float z : { 2.0f, 4.6f })
		b.box(-14.6f, 0.4f, 14.5f, 14.9f, z, z + 0.45f);
	repeat(b, { 1.5f, 0.0f, 0.0f }, 11);
	b.box(-14.7f, -13.9f, 14.3f, 14.6f, 0.0f, 5.6f, 0.12f);
	b.use(b.tint);
	repeat(b, { 0.0f, 1.45f, 0.0f }, 4);
	b.box(-14.7f, -14.4f, 9.6f, 10.4f, 0.0f, 5.6f, 0.12f);
	b.use(b.tint);
	crate(b, { -11.6f, 11.6f, 0.0f }, 3.0f, 2.6f, 2.4f, 12.0f);
	drum(b, { -2.0f, 10.8f, 0.0f }, { 0.28f, 0.34f, 0.36f, 0.7f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f });
	// Upstairs.
	const Pane sash = { 3.8f, 6.4f, 0, 1, { 0.20f, 0.17f, 0.15f, 0.8f, 0.0f, Plaster }, kDarkPane, 0.6f };
	dressed(b, rooms[0], { { 8.6f, 20.8f } }, sash, cap, 0, 1u);
	door(b, rooms[2].at(6.4f, 16.6f), rooms[2].right, 4.8f, 8.2f, teal);
	spread(b, rooms[2], 0.8f, 12.6f, 28.2f, 25.4f, 4.2f, { 0.40f, 0.44f, 0.34f, 0.95f, 0.0f, Plaster }, {}, 0.9f);
	const Pane framed = { 4.0f, 6.2f, 1, 1, wine, kDarkPane, 0.6f };
	dressed(b, rooms[3], { { 7.0f, 25.0f }, { 18.0f, 25.0f } }, framed, cap, 0, 2u);
	dressed(b, rooms[4], { { 5.2f, 25.4f }, { 14.6f, 25.4f } }, framed, cap, 0, 1u, 2u);
	dressed(b, rooms[6], { { 5.6f, 25.0f } }, framed, cap, 0, 1u);
	const Tint ochre = { 0.47f, 0.38f, 0.19f, 0.95f, 0.0f, Plaster }, faded = { 0.55f, 0.48f, 0.30f, 0.95f, 0.0f, Plaster };
	for (float a : { 5.2f, 14.6f })
		canopy(b, rooms[4], a - 3.4f, a + 3.4f, sloping(30.4f, 2.8f, 3.8f), 5, ochre, faded);
	nailed(b, rooms[3], { { 7.0f, 25.0f } }, 4.0f, 6.2f, 1u);
	aircons(b, rooms[3], { { 12.6f, 20.6f } });
	aircons(b, rooms[7], { { 6.0f, 19.8f } });
	glaze(b, rooms[7], { { 6.4f, 26.0f } }, { 3.4f, 3.0f, 1, 0, wine, kDarkPane, 0.5f }, 0u);
	downpipe(b, rooms[4], 19.0f, 16.6f, 31.6f);
	// On the roof and the brim.
	fans(b, { -6.0f, -9.0f, 31.6f }, kFore, 2, 4.0f, 3.0f);
	vent(b, -10.0f, 3.0f, 30.2f, 1.2f, 2.4f);
	vent(b, 10.0f, 7.0f, 29.6f, 1.0f, 2.0f);
	aerial(b, { 11.0f, -4.0f, 30.8f }, 5.0f);
	saucer(b, { -12.0f, -9.0f, 34.2f }, { -0.7f, -0.7f, 0.0f }, 1.9f);
	vent(b, 9.0f, -14.6f, 16.5f, 1.0f, 2.0f);
	lit(b, street[0].at(8.0f, 13.6f, 0.5f), street[0].right, kUp, 2.2f, 0.5f);

	teamBand(b, brim, 14.6f, 1.6f, 0.4f);
	sandbags(b, { 21.0f, -6.0f, 0.0f }, { 21.0f, 10.0f, 0.0f });
	sandbags(b, { -12.0f, -20.4f, 0.0f }, { 2.0f, -20.4f, 0.0f });
	coils(b, { { -15.0f, -16.6f, 16.6f }, { 4.4f, -16.6f, 16.6f }, { 14.0f, -11.0f, 16.6f } }, 2.4f);
	flagOfTheirs(b, { 0.0f, -0.3f, 30.7f });
}

// The café on a table of concrete: two leaning houses side by side on a terrace, hardly anything below.
void terraceShop(Builder &b)
{
	begin(b);
	b.gives(14.0f, 13.0f, 11.0f);
	b.gives(-13.0f, -12.0f, 11.0f);
	const Tint wall = { 0.60f, 0.545f, 0.42f, 0.9f, 0.0f, Concrete, 0.50f, 0.425f, 0.295f, 0.9f }, pale = { 0.60f, 0.57f, 0.50f, 0.9f, 0.0f, Concrete, 0.52f, 0.475f, 0.385f, 1.0f }, darkFoot = { 0.17f, 0.17f, 0.17f, 0.9f, 0.0f, Concrete }, rim = { 0.33f, 0.27f, 0.21f, 0.9f, 0.0f, Plaster }, lilac = { 0.33f, 0.31f, 0.40f, 0.12f };
	const float table[4] = { -16.7f, 16.7f, -17.5f, 17.3f }, below[2][4] = { { 0.0f, 13.6f, -3.6f, 11.0f }, { -13.6f, 0.0f, -11.0f, 3.6f } };
	for (const float (&box)[4] : below)
	{
		b.tint = wall;
		b.loft({ flat(planOf(box), -0.3f), flat(planOf(box), 11.9f) }, false, false);
		footing(b, planOf(box), 3.0f, darkFoot, 0.3f);
	}
	// The table, its own drip edge, a paved top.
	b.tint = pale;
	b.loft({ flat(grown(planOf(table), -0.8f), 11.4f), flat(planOf(table), 12.0f), flat(planOf(table), 17.0f), flat(grown(planOf(table), -1.6f), 17.1f) }, true, false);
	b.tint = { 0.44f, 0.38f, 0.27f, 0.92f, 0.0f, Deck };
	++b.shape;
	b.face(flat(grown(planOf(table), -1.6f), 17.05f));
	for (float x : { -14.4f, 14.4f }) // thin posts carry its corners
		for (float y : { -15.0f, 14.8f })
		{
			b.tint = pale;
			b.rod({ x, y, -0.3f }, { x, y, 11.8f }, 0.8f, 8);
			b.tint = darkFoot;
			b.box(x - 1.3f, x + 1.3f, y - 1.3f, y + 1.3f, -0.3f, 1.0f, 0.15f);
		}
	const Pane curtained = { 7.6f, 7.0f, 2, 1, kBlackFrame, lilac, 0.0f };
	const WallSide lf = sideOf(Front, below[0]), ll = sideOf(Left, below[0]), rb = sideOf(Back, below[1]), rr = sideOf(Right, below[1]), fr = sideOf(Right, below[0]), bl = sideOf(Left, below[1]);
	glaze(b, lf, { { 7.3f, 7.2f } }, curtained, 1u, 0u);
	glaze(b, ll, { { 6.8f, 7.2f } }, curtained, 1u);
	glaze(b, rb, { { 7.3f, 7.2f } }, curtained, 1u);
	glaze(b, fr, { { 6.8f, 7.2f } }, curtained, 0u);
	shop(b, bl, 1.4f, 12.2f, 0.3f, 11.0f, 3, 1, kBlackFrame, { 1.0f, 0.86f, 0.60f }, lilac);
	shop(b, rr, 1.4f, 12.2f, 0.3f, 11.0f, 3, 0, kBlackFrame, { 1.0f, 0.86f, 0.60f }, lilac);
	// The two houses: walls and a roof bent once along its fall.
	auto house = [&](float x0, float x1, const Line &fall, const Tint &skin) { // fall: (y, z), from the left to the right
		const size_t n = fall.size();
		b.tint = skin;
		++b.shape;
		for (float s : { -1.0f, 1.0f })
		{
			const float x = s > 0.0f ? x1 : x0;
			Ring side = { { x, fall.back().x, 17.0f }, { x, fall.front().x, 17.0f } };
			for (P2 p : fall)
				side.push_back({ x, p.x, p.y - 0.6f });
			if (s < 0.0f)
				std::reverse(side.begin(), side.end());
			b.face(side);
		}
		b.face({ { x1, fall[0].x, 17.0f }, { x0, fall[0].x, 17.0f }, { x0, fall[0].x, fall[0].y - 0.6f }, { x1, fall[0].x, fall[0].y - 0.6f } });
		b.face({ { x0, fall[n - 1].x, 17.0f }, { x1, fall[n - 1].x, 17.0f }, { x1, fall[n - 1].x, fall[n - 1].y - 0.6f }, { x0, fall[n - 1].x, fall[n - 1].y - 0.6f } });
		for (size_t i = 0; i + 1 < n; ++i)
		{
			const P2 p = fall[i], q = fall[i + 1];
			auto ring = [&](P2 at, float g, float z0, float z1) { return Ring{ { x0 - g, at.x, at.y + z0 }, { x1 + g, at.x, at.y + z0 }, { x1 + g, at.x, at.y + z1 }, { x0 - g, at.x, at.y + z1 } }; };
			P2 a = p, c = q;
			if (i == 0) a.x += 0.6f;
			if (i + 2 == n) c.x -= 0.6f;
			b.tint = rim;
			b.block({ ring(c, 0.4f, -0.9f, 0.0f), ring(a, 0.4f, -0.9f, 0.0f) });
			b.tint = kRoofBrown;
			++b.shape;
			b.face({ { x0 + 0.5f, c.x, c.y + 0.12f }, { x1 - 0.5f, c.x, c.y + 0.12f }, { x1 - 0.5f, a.x, a.y + 0.12f }, { x0 + 0.5f, a.x, a.y + 0.12f } });
		}
	};
	house(0.2f, 16.0f, { { 13.4f, 36.4f }, { -2.0f, 41.0f }, { -16.2f, 39.0f } }, wall);
	house(-16.0f, -0.2f, { { 8.6f, 36.0f }, { 1.0f, 38.2f }, { -13.4f, 36.6f } }, wall);
	// The second one's roof runs out over the terrace.
	b.tint = wall;
	b.block({ { { -16.2f, 8.4f, 32.2f }, { -0.1f, 8.4f, 32.2f }, { -0.1f, 8.4f, 36.2f }, { -16.2f, 8.4f, 36.2f } }, { { -16.2f, 16.0f, 30.4f }, { -0.1f, 16.0f, 30.4f }, { -0.1f, 16.0f, 33.6f }, { -16.2f, 16.0f, 33.6f } } });
	b.tint = kRoofBrown;
	++b.shape;
	b.face({ { -16.2f, 16.0f, 33.72f }, { -16.2f, 8.4f, 36.32f }, { -0.1f, 8.4f, 36.32f }, { -0.1f, 16.0f, 33.72f } });
	b.tint = rim;
	b.box(-16.4f, 0.0f, 15.8f, 16.4f, 32.8f, 34.0f, 0.1f);
	b.tint = kBlackFrame;
	b.rod({ -15.4f, 15.0f, 17.0f }, { -15.4f, 15.0f, 31.0f }, 0.35f, 6);
	const float a4[4] = { 0.2f, 16.0f, -16.2f, 13.4f }, b4[4] = { -16.0f, -0.2f, -13.4f, 8.6f };
	const WallSide af = sideOf(Front, a4), al = sideOf(Left, a4), ar = sideOf(Right, a4), bb = sideOf(Back, b4), br = sideOf(Right, b4), bi = sideOf(Left, b4);
	shop(b, bi, 2.2f, 14.6f, 17.4f, 30.6f, 3, 1, kBlackFrame, { 1.0f, 0.82f, 0.52f }, kDarkPane);
	glaze(b, al, { { 8.0f, 25.0f } }, { 11.6f, 7.4f, 2, 1, kBlackFrame, lilac, 0.6f }, 1u);
	glaze(b, af, { { 22.6f, 25.0f } }, { 9.4f, 7.4f, 1, 1, kBlackFrame, kDarkPane, 0.6f }, 1u);
	b.louvre(af.at(6.0f, 29.0f), af.right, kUp, 5.6f, 3.2f, 4, 0.4f);
	glaze(b, bb, { { 11.0f, 25.0f } }, { 7.6f, 8.0f, 2, 1, kBlackFrame, lilac, 0.6f }, 1u);
	b.louvre(bb.at(18.0f, 31.6f), bb.right, kUp, 4.4f, 3.0f, 4, 0.4f);
	b.louvre(ar.at(11.4f, 30.6f), ar.right, kUp, 5.4f, 5.6f, 6, 0.4f);
	glaze(b, ar, { { 5.0f, 26.0f } }, { 4.0f, 4.4f, 1, 1, kBlackFrame, kDarkPane, 0.5f }, 0u);
	glaze(b, br, { { 11.6f, 24.2f } }, { 5.4f, 6.4f, 1, 1, kBlackFrame, lilac, 0.6f }, 1u);
	door(b, br.at(4.2f, 17.2f), br.right, 3.8f, 8.0f, { 0.26f, 0.24f, 0.22f, 0.8f, 0.0f, Plaster });
	leanTo(b, br.at(4.2f, 27.2f, 4.2f), br.at(4.2f, 30.6f, 0.0f), br.right, 7.6f, { 0.47f, 0.46f, 0.43f, 0.7f, 0.1f, Sheet, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f }, 0.35f);
	aircons(b, ar, { { 5.4f, 21.0f } });
	aircons(b, bb, { { 4.4f, 27.0f } });
	b.tint = shaded(wall, 0.72f); // the joints of the boards the concrete was poured between
	for (const WallSide *s : { &af, &bb })
		for (float z : { 20.6f, 33.4f })
			b.plaque(s->at(s->width * 0.5f, z), s->right, kUp, s->width, 0.18f, 0.06f);
	// The sign on the table's edge, the railing round it.
	const WallSide edge = sideOf(Left, table);
	placard(b, edge.at(25.2f, 14.6f), edge.right, { 9.4f, 4.0f, { 0.47f, 0.07f, 0.06f, 0.7f, 0.0f, Plaster }, { 0.60f, 0.57f, 0.50f, 0.8f, 0.0f, Plaster }, { 0.80f, 0.78f, 0.70f, 0.7f, 0.0f, Plaster }, 33u, 5, Lantern, 2 });
	const Line round = grown(planOf(table), -1.5f);
	for (size_t i = 0; i < 4u; ++i)
	{
		const P2 p = round[i], q = round[(i + 1u) % 4u];
		b.tint = kWroughtIron;
		b.tint.kind = Plaster;
		const Tint iron = b.tint;
		for (float z : { 18.4f, 19.8f, 21.2f })
			bar(b, { p.x, p.y, z }, { q.x, q.y, z }, 0.18f);
		repeat(b, V3{ q.x - p.x, q.y - p.y, 0.0f } * (1.0f / 6.0f), 6);
		b.box(p.x - 0.35f, p.x + 0.35f, p.y - 0.35f, p.y + 0.35f, 17.0f, 22.4f);
		b.use(iron);
		b.box(std::min(p.x, q.x) - 0.3f, std::max(p.x, q.x) + 0.3f, std::min(p.y, q.y) - 0.3f, std::max(p.y, q.y) + 0.3f, 22.2f, 22.8f);
	}
	// Tables under the overhang.
	for (float x : { -11.6f, -5.0f })
	{
		b.tint = { 0.60f, 0.57f, 0.50f, 0.7f, 0.0f, Plaster };
		b.turned({ x, 12.4f, 17.1f }, { x, 12.4f, 20.2f }, { { 0.0f, 0.9f }, { 0.08f, 0.25f }, { 0.88f, 0.25f }, { 0.9f, 1.7f }, { 1.0f, 1.7f } }, 10);
		b.tint = kChest;
		for (float s : { -1.0f, 1.0f })
		{
			b.box(x + s * 2.6f - 0.7f, x + s * 2.6f + 0.7f, 11.7f, 13.1f, 17.1f, 18.9f, 0.1f);
			b.box(x + s * 3.2f - 0.12f, x + s * 3.2f + 0.12f, 11.7f, 13.1f, 18.8f, 21.0f);
		}
	}
	// On the roofs: pots joined by pipes, a slab of glass.
	auto pots = [&](V3 p, V3 q) {
		b.tint = rim;
		for (V3 c : { p, q })
			b.box(c.x - 1.3f, c.x + 1.3f, c.y - 1.3f, c.y + 1.3f, c.z - 1.0f, c.z + 1.5f, 0.2f);
		b.tint = kGreyCase;
		for (V3 c : { p, q })
			b.turned(c + kUp * 1.4f, c + kUp * 3.2f, { { 0.0f, 0.6f }, { 0.6f, 0.6f }, { 0.62f, 1.0f }, { 1.0f, 0.2f } }, 8);
		b.rod(p + kUp * 0.7f, q + kUp * 0.7f, 0.4f, 6);
	};
	pots({ 4.6f, -8.0f, 40.4f }, { 11.4f, -8.0f, 40.4f });
	pots({ -11.0f, -7.0f, 37.6f }, { -5.0f, -7.0f, 37.6f });
	pots({ -11.0f, 4.0f, 37.6f }, { -11.0f, -0.6f, 38.2f });
	b.tint = pale;
	b.block({ { { 5.0f, -1.6f, 40.6f }, { 12.4f, -1.6f, 40.6f }, { 12.4f, -1.6f, 41.8f }, { 5.0f, -1.6f, 41.8f } }, { { 5.0f, 5.4f, 38.4f }, { 12.4f, 5.4f, 38.4f }, { 12.4f, 5.4f, 39.8f }, { 5.0f, 5.4f, 39.8f } } });
	b.tint = kBluePane;
	const Ring sky = { { 6.0f, 4.6f, 40.2f }, { 6.0f, -0.8f, 41.7f }, { 11.4f, -0.8f, 41.7f }, { 11.4f, 4.6f, 40.2f } };
	++b.shape;
	b.face(sky);
	shining(b, kWarmLamp, [&] { Ring up = sky; for (V3 &p : up) p.z += 0.08f; ++b.shape; b.face(up); });

	teamBand(b, planOf(table), 12.4f, 1.6f, 0.4f);
	sandbags(b, { 14.4f, -13.0f, 17.1f }, { 14.4f, 13.0f, 17.1f }, 2);
	sandbags(b, { -14.6f, -13.0f, 17.1f }, { -14.6f, 6.0f, 17.1f }, 2);
	sandbags(b, { 18.6f, -4.0f, 0.0f }, { 18.6f, 11.0f, 0.0f });
	coils(b, { { 1.0f, 17.0f, 22.8f }, { 16.4f, 17.0f, 22.8f } }, 2.4f);
	flagOfTheirs(b, { 7.5f, 0.0f, 40.5f });
}

// A shop of painted brick in two heights, cloth over its windows, diamonds woven into the awnings of the side street.
struct Bazaar { Tint brick, mortarless, awning, sign, signInk; float flag; uint32_t seed; };
void bazaarShop(Builder &b, const Bazaar &k)
{
	begin(b);
	b.gives(15.0f, 18.0f, 11.0f);
	b.gives(-14.0f, -17.0f, 10.0f);
	const Tint cap = { 0.32f, 0.25f, 0.185f, 0.88f, 0.0f, Plaster }, stone = { 0.63f, 0.59f, 0.50f, 0.88f, 0.0f, Plaster }, roof = { 0.355f, 0.33f, 0.295f, 0.95f, 0.0f, Deck }, teal = { 0.23f, 0.35f, 0.36f, 0.95f, 0.0f, Plaster }, stripeRed = { 0.42f, 0.15f, 0.11f, 0.95f, 0.0f, Plaster }, brown = { 0.27f, 0.18f, 0.12f, 0.8f, 0.0f, Wood };
	const float high[4] = { -16.6f, 16.6f, 0.0f, 21.0f }, low[4] = { -16.6f, 16.6f, -20.7f, 0.0f };
	b.tint = k.brick;
	b.loft({ flat(planOf(high), -0.3f), flat(planOf(high), 42.6f) }, false, false);
	b.loft({ flat(planOf(low), -0.3f), flat(planOf(low), 35.4f) }, false, false);
	b.tint = roof;
	stripe(b, -16.0f, 16.0f, 0.6f, 20.4f, 42.5f);
	stripe(b, -16.0f, 16.0f, -20.1f, 0.0f, 35.3f);
	for (const float *box : { high, low })
	{
		footing(b, planOf(box), 2.2f, { 0.40f, 0.36f, 0.30f, 0.92f, 0.0f, Plaster }, 0.4f);
		// End walls that curve up over the roof, capped with brown stone.
		const float top = box == high ? 42.6f : 35.4f, y0 = box[2], y1 = box[3], rise = 2.6f;
		for (float x : { -16.6f, 15.4f })
		{
			Line curve;
			const int n = 8;
			for (int i = 0; i <= n; ++i)
			{
				const float t = static_cast<float>(i) / static_cast<float>(n);
				curve.push_back({ y0 + (y1 - y0) * t, top + 0.6f + rise * std::sin(t * 3.1415927f) * (0.75f + 0.25f * std::sin(t * 3.1415927f)) });
			}
			b.tint = k.brick;
			++b.shape;
			for (int s = 0; s < 2; ++s)
			{
				Ring face = { { x + 1.2f * static_cast<float>(s), y0, top - 0.6f }, { x + 1.2f * static_cast<float>(s), y1, top - 0.6f } };
				for (int i = n; i >= 0; --i)
					face.push_back({ x + 1.2f * static_cast<float>(s), curve[static_cast<size_t>(i)].x, curve[static_cast<size_t>(i)].y });
				if (s == 0)
					std::reverse(face.begin(), face.end());
				b.face(face);
			}
			b.tint = cap;
			std::vector<Ring> way;
			for (P2 p : curve)
				way.push_back({ { x - 0.35f, p.x, p.y - 0.3f }, { x - 0.35f, p.x, p.y + 0.6f }, { x + 1.55f, p.x, p.y + 0.6f }, { x + 1.55f, p.x, p.y - 0.3f } });
			b.loft(way, true, true);
		}
		b.tint = cap;
		b.box(-15.4f, 15.4f, y1 - (box == high ? 1.0f : 0.0f) - 0.2f, y1 + 0.3f, top - 0.6f, top + 1.1f, 0.12f);
		b.box(-15.4f, 15.4f, y0 - 0.3f, y0 + 1.0f, top - 0.6f, top + 1.1f, 0.12f);
	}
	const WallSide front = sideOf(Left, high), back = sideOf(Right, low), step = { { -16.6f, 0.0f, 0.0f }, kFore, 33.2f };
	auto a = [](float x) { return 16.6f - x; };
	// Windows behind grilles.
	const Pane sash = { 4.0f, 6.0f, 1, 2, brown, kDarkPane, 0.0f };
	auto grilles = [&](const WallSide &s, const Spots &at, uint32_t lamps) {
		dressed(b, s, at, sash, stone, 1, lamps);
		put(b, s, at);
		b.tint = kWroughtIron;
		const V3 o = s.at(at[0].x, at[0].y, 0.9f);
		for (float x : { -1.5f, -0.5f, 0.5f, 1.5f })
			stick(b, o + s.right * x - kUp * 3.2f, o + s.right * x + kUp * 3.2f, 0.1f);
		b.use(kWroughtIron);
	};
	grilles(front, { { a(12.3f), 28.5f }, { a(5.7f), 28.5f }, { a(-5.5f), 28.5f }, { a(-12.0f), 28.5f } }, 0x5u);
	grilles(back, { { 6.6f, 26.4f }, { 16.6f, 26.4f }, { 26.6f, 26.4f } }, 0x2u);
	glaze(b, step, { { 9.0f, 39.0f }, { 24.0f, 39.0f } }, { 4.0f, 2.6f, 1, 0, brown, kDarkPane, 0.3f }, 1u);
	nailed(b, front, { { a(-12.0f), 28.5f } }, 4.0f, 6.0f, 1u);
	for (float x : { 9.0f, -8.8f }) // small awnings over each pair
		spread(b, front, a(x) - 5.8f, a(x) + 5.8f, 35.2f, 33.2f, 2.8f, teal, {}, 0.8f);
	// The shop below: glass, a brown door, the great awning with its two stripes.
	const V3 gold = { 1.0f, 0.86f, 0.56f };
	shop(b, front, a(14.4f), a(-1.6f), 2.2f, 12.4f, 4, -1, brown, gold, kPane);
	shop(b, front, a(-6.4f), a(-14.2f), 2.2f, 12.4f, 2, -1, brown, gold, kPane);
	door(b, front.at(a(-4.0f), 0.0f), front.right, 4.0f, 11.0f, brown);
	b.tint = kPaving;
	b.box(-6.6f, -1.4f, 21.0f, 23.0f, -0.3f, 0.6f, 0.12f);
	spread(b, front, a(6.5f), a(-13.4f), 19.4f, 13.4f, 5.2f, teal, { { 0.24f, 0.38f, stripeRed }, { 0.62f, 0.76f, stripeRed } }, 1.4f);
	b.tint = stone;
	b.plaque(front.at(a(-3.5f), 21.6f), front.right, kUp, 20.0f, 2.4f, 0.35f, 0.08f);
	b.tint = cap;
	script(b, front.at(a(-3.5f), 21.6f, 0.4f), front.right, 17.0f, 1.4f, k.seed + 3u, 11);
	outboard(b, front.at(a(11.8f), 16.4f, 3.0f), front.out(), { 4.2f, 6.6f, k.sign, stone, k.signInk, k.seed, 2, Lantern, 2 });
	b.tint = shaded(kPlainBrass, 0.6f);
	b.plaque(front.at(a(-1.0f), 6.0f, 0.1f), front.right, kUp, 1.2f, 1.8f, 0.2f);
	// The side street: two awnings with diamonds, a door, tins of oil.
	shop(b, back, 2.2f, 8.6f, 2.2f, 11.4f, 2, -1, brown, gold, kPane);
	shop(b, back, 12.4f, 21.6f, 2.2f, 11.4f, 3, -1, brown, gold, kPane);
	door(b, back.at(26.6f, 0.0f), back.right, 4.2f, 10.4f, brown);
	auto woven = [&](float a0, float a1, float z0, float z1, float reach) {
		spread(b, back, a0, a1, z0, z1, reach, k.awning, {}, 1.4f);
		const V3 down = unit(back.at(0.0f, z1, reach) - back.at(0.0f, z0, 0.0f)), side = back.right, out = unit(cross(side, down * -1.0f));
		const float length = std::sqrt(reach * reach + (z0 - z1) * (z0 - z1));
		const int n = std::max(static_cast<int>((a1 - a0) / 3.4f), 1);
		const float each = (a1 - a0) / static_cast<float>(n);
		for (int kind = 0; kind < 2; ++kind)
		{
			b.tint = kind ? Tint{ 0.55f, 0.42f, 0.20f, 0.95f, 0.0f, Plaster } : Tint{ 0.17f, 0.24f, 0.42f, 0.95f, 0.0f, Plaster };
			++b.shape;
			for (int i = 0; i < n; ++i)
				for (int row = 0; row < 2; ++row)
				{
					const V3 c = back.at(a0 + each * (static_cast<float>(i) + 0.5f), z0, 0.15f) + down * (length * (0.3f + 0.42f * static_cast<float>(row))) + out * (0.08f + 0.05f * static_cast<float>(kind));
					const float g = kind ? 0.5f : 1.0f;
					b.face({ c + down * (length * 0.17f * g), c + side * (each * 0.36f * g), c - down * (length * 0.17f * g), c - side * (each * 0.36f * g) });
				}
		}
	};
	woven(1.2f, 9.4f, 18.4f, 13.0f, 6.8f);
	woven(11.0f, 31.6f, 18.4f, 13.4f, 5.0f);
	// The ends have one grille each and old lettering.
	for (int i = 0; i < 2; ++i)
	{
		const WallSide end = i ? sideOf(Back, high) : sideOf(Front, high), rest = i ? sideOf(Back, low) : sideOf(Front, low);
		b.louvre(end.at(10.5f, 36.0f), end.right, kUp, 5.0f, 3.4f, 5, 0.4f);
		b.louvre(rest.at(10.0f, 29.0f), rest.right, kUp, 4.0f, 3.0f, 4, 0.4f);
		b.tint = k.mortarless;
		b.plaque(end.at(10.5f, 24.0f), end.right, kUp, 15.0f, 7.6f, 0.1f);
		b.tint = shaded(k.sign, 1.2f);
		b.tint.kind = Smooth;
		script(b, end.at(10.5f, 25.4f, 0.14f), end.right, 12.4f, 2.6f, k.seed + 11u + static_cast<uint32_t>(i), 6);
		b.tint = cap;
		script(b, end.at(10.5f, 21.9f, 0.14f), end.right, 10.4f, 1.3f, k.seed + 19u + static_cast<uint32_t>(i), 9);
		downpipe(b, rest, i ? 1.6f : 18.8f, 0.6f, 33.6f);
		aircons(b, rest, { { 10.0f, 21.0f } });
		mended(b, rest, { { 11.0f, 10.0f } }, 1.1f, shaded(k.brick, 0.92f));
	}
	// The roofs.
	b.tint = kGreyCase;
	b.box(3.0f, 12.0f, 7.0f, 15.0f, 42.4f, 43.6f, 0.15f);
	b.tint = { 0.56f, 0.52f, 0.40f, 0.3f };
	b.box(3.7f, 11.3f, 7.7f, 14.3f, 43.5f, 43.9f, 0.1f);
	shining(b, kWarmLamp, [&] { stripe(b, 3.8f, 11.2f, 7.8f, 14.2f, 43.98f); });
	b.tint = kGreyCase;
	for (float x : { -4.0f, -9.0f })
	{
		b.box(x - 1.2f, x + 1.2f, 12.8f, 15.2f, 42.4f, 44.0f, 0.15f);
		b.turned({ x, 14.0f, 43.9f }, { x, 14.0f, 46.4f }, { { 0.0f, 0.6f }, { 0.6f, 0.6f }, { 0.62f, 1.1f }, { 1.0f, 0.2f } }, 8);
	}
	b.rod({ -4.0f, 14.0f, 43.2f }, { 3.0f, 14.0f, 43.2f }, 0.4f, 6);
	b.rod({ -9.0f, 14.0f, 43.2f }, { -9.0f, 4.0f, 43.2f }, 0.4f, 6);
	fans(b, { -11.0f, -13.0f, 35.4f }, kFore, 2, 4.4f, 3.0f);
	tank(b, 9.0f, -10.0f, 35.4f, 2.4f, 4.6f, 1.2f, kCanTin);
	aerial(b, { 13.6f, 17.0f, 42.5f }, 5.4f);
	vent(b, 1.0f, -15.0f, 35.4f, 1.2f, 2.4f);
	clothesline(b, { -13.0f, -4.0f, 35.4f }, { 3.0f, -4.0f, 35.4f });

	teamBand(b, planOf(high), 23.6f, 1.6f, 0.6f);
	sandbags(b, { 20.0f, 2.0f, 0.0f }, { 20.0f, 18.0f, 0.0f });
	sandbags(b, { -20.0f, -14.0f, 0.0f }, { -20.0f, 4.0f, 0.0f });
	coils(b, { { -15.0f, 20.4f, 43.8f }, { 15.0f, 20.4f, 43.8f } }, 2.4f);
	coils(b, { { -15.0f, -20.2f, 36.6f }, { 15.0f, -20.2f, 36.6f } }, 2.4f);
	flagOfTheirs(b, { 0.0f, k.flag + 1.2f, 42.6f });
}

// The merchant's house: thick yellow walls, timber rooms on top, panels of red arches round a yard one climbs up to.
void archHouse(Builder &b)
{
	begin(b);
	b.gives(18.0f, 17.0f, 11.0f);
	b.gives(-10.0f, -8.0f, 11.0f);
	const Tint wall = { 0.71f, 0.645f, 0.43f, 0.9f, 0.0f, Plaster, 0.46f, 0.36f, 0.17f, 2.0f }, cream = { 0.72f, 0.67f, 0.52f, 0.88f, 0.0f, Plaster }, planks = { 0.27f, 0.195f, 0.115f, 0.88f, 0.0f, Boards }, beam = { 0.20f, 0.145f, 0.09f, 0.88f, 0.0f, Wood }, orange = { 0.50f, 0.225f, 0.12f, 0.85f, 0.0f, Plaster }, clay = { 0.40f, 0.12f, 0.085f, 0.85f, 0.0f, Plaster }, roof = { 0.20f, 0.195f, 0.19f, 0.95f, 0.0f, Deck }, lilac = { 0.27f, 0.26f, 0.32f, 0.14f };
	const float house[4] = { -12.0f, 19.4f, -11.6f, 19.4f }, annex[4] = { 3.0f, 17.4f, -19.4f, -11.0f }, rooms[4] = { 4.0f, 19.2f, -10.8f, 19.2f }, back[4] = { -11.8f, 4.0f, -10.8f, 19.0f };
	blockOf(b, annex, -0.3f, 22.4f, wall, roof, cream, 1.0f, 0.9f);
	b.tint = wall;
	b.loft({ flat(planOf(house), -0.3f), flat(planOf(house), 24.0f) }, false, false);
	footing(b, planOf(house), 2.4f, { 0.44f, 0.35f, 0.18f, 0.92f, 0.0f, Plaster }, 0.4f);
	b.tint = orange;
	b.loft({ flat(planOf(house), 23.6f), flat(grown(planOf(house), 0.9f), 24.0f), flat(grown(planOf(house), 0.9f), 25.2f), flat(grown(planOf(house), -0.6f), 25.4f) }, false, true);
	// A frieze of red arches in cream tracery on a wall.
	auto panels = [&](const WallSide &s, float z, float h, float a0, float a1, float off = 0.0f) {
		const int n = std::max(static_cast<int>((a1 - a0) / (h * 0.86f) + 0.5f), 1);
		const float each = (a1 - a0) / static_cast<float>(n);
		b.tint = { 0.29f, 0.25f, 0.13f, 0.88f, 0.0f, Plaster };
		b.plaque(s.at((a0 + a1) * 0.5f, z + h * 0.5f, off), s.right, kUp, a1 - a0, h, 0.14f);
		repeat(b, s.right * each, n);
		const V3 o = s.at(a0 + each * 0.5f, z + h * 0.1f, off + 0.12f);
		const float w = each * 0.36f;
		b.tint = cream;
		b.plaque(o, s.right, kUp, { { -w - 0.55f, -0.1f }, { w + 0.55f, -0.1f }, { w + 0.55f, h * 0.42f }, { 0.0f, h * 0.9f }, { -w - 0.55f, h * 0.42f } }, 0.3f);
		b.tint = clay;
		b.plaque(o + s.out() * 0.28f, s.right, kUp, { { -w, 0.35f }, { w, 0.35f }, { w, h * 0.36f }, { w * 0.45f, h * 0.60f }, { 0.0f, h * 0.70f }, { -w * 0.45f, h * 0.60f }, { -w, h * 0.36f } }, 0.1f);
		b.tint = cream;
		b.plaque(o + s.out() * 0.36f + kUp * (h * 0.33f), s.right, kUp, around(0.0f, 0.0f, h * 0.09f, 6), 0.12f);
		b.use(cream);
	};
	// Upstairs: a house of planks in front, behind it the low hall with the frieze.
	blockOf(b, back, 25.2f, 33.4f, cream, roof, cream, 1.0f, 0.8f);
	panels(sideOf(Back, back), 26.0f, 5.6f, 1.0f, 28.8f);
	panels(sideOf(Left, back), 26.0f, 5.6f, 0.6f, 15.0f);
	panels(sideOf(Right, back), 26.0f, 5.6f, 0.8f, 15.2f);
	blockOf(b, rooms, 25.2f, 39.4f, planks, roof, beam, 1.0f, 0.8f);
	b.tint = beam;
	for (int i = 0; i < 4; ++i) // its posts and beams
	{
		const WallSide s = sideOf(static_cast<Facing>(i), rooms);
		for (float a : { 0.5f, s.width - 0.5f })
			b.plaque(s.at(a, 32.0f), s.right, kUp, 1.0f, 13.4f, 0.35f);
		if (i == Back)
			continue;
		for (float z : { 25.9f, 37.8f })
			b.plaque(s.at(s.width * 0.5f, z), s.right, kUp, s.width, 0.9f, 0.3f);
	}
	const Pane sash = { 5.6f, 5.2f, 1, 1, { 0.60f, 0.56f, 0.46f, 0.85f, 0.0f, Plaster }, lilac, 0.5f };
	const WallSide face = sideOf(Front, rooms), left = sideOf(Left, rooms), right = sideOf(Right, rooms);
	dressed(b, face, { { 8.0f, 32.0f }, { 22.0f, 32.0f } }, sash, beam, 1, 1u, 2u);
	const Pane slim = { 3.4f, 7.2f, 0, 0, beam, kDarkPane, 0.4f };
	for (const WallSide *s : { &left, &right })
	{
		dressed(b, *s, { { 4.4f, 32.0f }, { 10.8f, 32.0f } }, slim, beam, 1, s == &left ? 1u : 2u);
		put(b, *s, { { 4.4f, 32.0f }, { 10.8f, 32.0f } });
		b.tint = kWroughtIron;
		for (float x : { -1.0f, 0.0f, 1.0f })
			stick(b, s->at(4.4f + x, 28.4f, 0.8f), s->at(4.4f + x, 35.6f, 0.8f), 0.11f);
		b.use(kWroughtIron);
	}
	nailed(b, face, { { 22.0f, 32.0f } }, 5.6f, 5.2f);
	// The front: a window, the big door for carts, a sign over both.
	const WallSide front = sideOf(Front, house), side = sideOf(Left, house);
	dressed(b, front, { { 24.4f, 13.0f } }, { 6.2f, 7.4f, 2, 1, cream, lilac, 0.6f }, cream, 1, 1u);
	dressed(b, sideOf(Front, annex), { { 4.6f, 12.4f } }, { 3.6f, 5.0f, 1, 1, cream, lilac, 0.5f }, cream, 0, 1u);
	b.louvre(sideOf(Front, annex).at(4.4f, 18.6f), kLeft, kUp, 4.2f, 2.0f, 3, 0.35f);
	b.tint = beam;
	b.plaque(front.at(11.4f, 7.6f), front.right, kUp, 10.8f, 15.6f, 0.4f);
	b.tint = kBore;
	b.plaque(front.at(11.4f, 7.2f, 0.36f), front.right, kUp, 9.4f, 14.4f, 0.1f);
	b.tint = { 0.36f, 0.20f, 0.09f, 0.85f, 0.0f, Wood };
	for (float x : { -2.35f, 2.35f })
		b.plaque(front.at(11.4f + x, 6.4f, 0.42f), front.right, kUp, 4.5f, 12.8f, 0.3f);
	b.tint = kWroughtIron;
	for (float x : { -2.35f, 2.35f })
		for (float z : { 2.6f, 10.4f })
			b.plaque(front.at(11.4f + x, z, 0.7f), front.right, kUp, 4.2f, 0.6f, 0.12f);
	b.plaque(front.at(11.9f, 6.4f, 0.7f), front.right, kUp, 0.4f, 1.8f, 0.4f);
	b.tint = kPaving;
	b.box(19.4f, 22.6f, -7.0f, 6.6f, -0.3f, 0.5f, 0.12f);
	placard(b, front.at(15.6f, 20.0f), front.right, { 19.0f, 4.4f, { 0.60f, 0.57f, 0.48f, 0.8f, 0.0f, Plaster }, { 0.17f, 0.30f, 0.20f, 0.8f, 0.0f, Plaster }, { 0.45f, 0.11f, 0.08f, 0.8f, 0.0f, Plaster }, 77u, 9, Lantern, 1 });
	dressed(b, side, { { 6.4f, 12.0f } }, { 5.2f, 7.4f, 1, 1, cream, lilac, 0.6f }, cream, 1, 0u);
	b.louvre(side.at(19.4f, 19.0f), side.right, kUp, 4.4f, 2.4f, 3, 0.35f);
	downpipe(b, side, 21.4f, 0.6f, 22.4f);
	aircons(b, side, { { 13.0f, 15.0f } });
	// The yard behind: its floor is a man's height and a half up, a wall round it, higher on the left.
	const float yard[4] = { -20.6f, -11.8f, -19.2f, 19.2f }, strip[4] = { -12.0f, 3.2f, -19.2f, -11.4f };
	b.tint = wall;
	b.loft({ flat(planOf(yard), -0.3f), flat(planOf(yard), 8.4f) }, false, false);
	b.loft({ flat(planOf(strip), -0.3f), flat(planOf(strip), 8.4f) }, false, false);
	b.tint = kPaving;
	stripe(b, -20.0f, -12.0f, -18.8f, 18.8f, 8.4f);
	stripe(b, -12.0f, 3.0f, -18.8f, -11.6f, 8.4f);
	auto parapet = [&](float x0, float x1, float y0, float y1, float top) {
		b.tint = cream;
		b.box(x0, x1, y0, y1, 0.0f, top);
		b.tint = orange;
		b.box(x0 - 0.35f, x1 + 0.35f, y0 - 0.35f, y1 + 0.35f, top - 0.1f, top + 0.9f, 0.15f);
	};
	parapet(-20.8f, -19.6f, -9.6f, 18.4f, 15.0f);
	parapet(-18.0f, 3.0f, -19.4f, -18.2f, 15.0f);
	parapet(-20.8f, -12.0f, 18.2f, 19.4f, 23.4f);
	panels({ { -20.8f, 18.4f, 0.0f }, kOnBack, 28.0f }, 8.8f, 5.6f, 0.6f, 27.4f);
	panels({ { -18.0f, -19.4f, 0.0f }, kFore, 21.0f }, 8.8f, 5.6f, 0.4f, 20.6f);
	b.tint = shaded(wall, 0.75f);
	b.plaque({ -20.8f, 0.0f, 8.0f }, kOnBack, kUp, 38.0f, 0.7f, 0.3f);
	b.plaque({ -9.0f, -19.4f, 8.0f }, kFore, kUp, 24.0f, 0.7f, 0.3f);
	// The gate at its corner with a low arch, steps down to the street.
	b.tint = cream;
	for (float y : { -18.9f, -10.3f })
		b.box(-21.2f, -19.4f, y - 0.8f, y + 0.8f, 0.0f, 17.6f);
	b.tint = orange;
	for (int i = 0; i < 6; ++i)
	{
		auto on = [&](int k, float r) { const float a = 3.1415927f * static_cast<float>(k) / 6.0f; return V3{ -21.3f, -14.6f + (4.2f + r) * std::cos(a), 17.0f + (1.4f + r) * std::sin(a) }; };
		const V3 deep = { 2.0f, 0.0f, 0.0f };
		b.block({ { on(i + 1, 0.0f), on(i, 0.0f), on(i, 1.4f), on(i + 1, 1.4f) }, { on(i + 1, 0.0f) + deep, on(i, 0.0f) + deep, on(i, 1.4f) + deep, on(i + 1, 1.4f) + deep } });
	}
	stairs(b, { -30.4f, -14.6f, 0.0f }, { -20.8f, -14.6f, 8.4f }, 7.0f, 8, { 0.55f, 0.53f, 0.47f, 0.9f, 0.0f, Concrete });
	// What opens on the yard: a dark hall, a red door, jars and boxes.
	const WallSide inner = sideOf(Back, house);
	b.tint = beam;
	b.plaque(inner.at(10.0f, 15.0f), inner.right, kUp, 12.4f, 13.6f, 0.4f);
	b.tint = kBore;
	b.plaque(inner.at(10.0f, 14.6f, 0.36f), inner.right, kUp, 10.8f, 12.4f, 0.1f);
	shining(b, kWarmLamp * 0.8f, [&] { sheet(b, inner.at(10.0f, 14.6f, 0.52f), inner.right, kUp, 10.4f, 12.0f); });
	b.tint = kLeafWood;
	for (float x : { -4.6f, 4.6f })
		b.plaque(inner.at(10.0f + x, 14.4f, 0.5f), inner.right, kUp, 1.8f, 11.8f, 0.3f);
	glaze(b, inner, { { 23.0f, 16.0f } }, { 4.0f, 5.0f, 1, 1, cream, kDarkPane, 0.6f }, 1u);
	door(b, { 3.0f, -15.0f, 8.5f }, kOnBack, 4.4f, 8.6f, { 0.31f, 0.10f, 0.08f, 0.8f, 0.0f, Wood });
	const Tint jar = { 0.44f, 0.26f, 0.15f, 0.85f, 0.0f, Plaster };
	for (int i = 0; i < 4; ++i)
	{
		const V3 at = { -17.6f + 0.6f * static_cast<float>(i & 1), 15.6f - 3.0f * static_cast<float>(i), 8.4f };
		b.tint = shaded(jar, 0.85f + 0.1f * static_cast<float>(i));
		b.turned(at, at + kUp * 3.4f, { { 0.0f, 0.7f }, { 0.35f, 1.25f }, { 0.6f, 1.1f }, { 0.82f, 0.5f }, { 1.0f, 0.75f } }, 8);
	}
	crate(b, { -9.0f, -15.4f, 8.4f }, 2.8f, 2.4f, 2.2f, 18.0f);
	crate(b, { -5.4f, -16.4f, 8.4f }, 2.2f, 2.2f, 2.0f, -8.0f);
	// Roof lights like small tents, a cooler with ducts both ways.
	for (float y : { -5.0f, 3.8f, 12.6f })
	{
		b.tint = kLeafWood;
		b.box(-6.6f, 1.2f, y - 1.9f, y + 1.9f, 32.3f, 33.1f, 0.1f);
		for (float s : { -1.0f, 1.0f })
		{
			const float x0 = -2.7f + s * 3.6f;
			Ring pane = { { x0, y - 1.6f, 33.1f }, { x0, y + 1.6f, 33.1f }, { -2.7f, y + 1.6f, 35.6f }, { -2.7f, y - 1.6f, 35.6f } };
			if (s < 0.0f)
				std::reverse(pane.begin(), pane.end());
			b.tint = lilac;
			++b.shape;
			b.face(pane);
			shining(b, kWarmLamp, [&] { Ring up = pane; for (V3 &p : up) { p.z += 0.06f; p.x += s * 0.05f; } ++b.shape; b.face(up); });
			b.tint = beam;
			for (float e : { -1.6f, 0.0f, 1.6f })
				bar(b, { x0, y + e, 33.1f }, { -2.7f, y + e, 35.7f }, 0.16f);
			b.tint = kLeafWood;
			b.plaque({ -2.7f, y + s * 1.6f, 33.1f }, { s > 0.0f ? -1.0f : 1.0f, 0.0f, 0.0f }, kUp, { { -3.6f, 0.0f }, { 3.6f, 0.0f }, { 0.0f, 2.5f } }, 0.15f);
		}
	}
	fans(b, { 9.8f, -7.6f, 38.4f }, kFore, 2, 4.4f, 3.0f, kGreyCase);
	vent(b, 14.0f, 13.0f, 38.5f, 1.2f, 2.4f);
	aerial(b, { 6.0f, 16.0f, 38.4f }, 5.0f);
	saucer(b, { -9.0f, -8.0f, 34.6f }, { -0.8f, -0.6f, 0.0f }, 1.9f);

	teamBand(b, planOf(house), 21.0f, 1.6f, 0.6f);
	sandbags(b, { 24.0f, 8.0f, 0.0f }, { 24.0f, 19.0f, 0.0f });
	sandbags(b, { 24.0f, -18.0f, 0.0f }, { 24.0f, -8.0f, 0.0f });
	sandbags(b, { -24.0f, -6.0f, 0.0f }, { -24.0f, 16.0f, 0.0f });
	coils(b, { { 18.4f, -10.0f, 39.6f }, { 18.4f, 18.4f, 39.6f } }, 2.4f);
	coils(b, { { -20.2f, -8.0f, 15.8f }, { -20.2f, 17.0f, 15.8f } }, 2.4f);
	flagOfTheirs(b, { 14.5f, 3.0f, 38.5f });
}

// The café in the grand manner: grey-cream stone, a carved gable, blue shutters, a roof of teal scales; tables on the pavement.
void grandCafe(Builder &b)
{
	begin(b);
	b.gives(14.0f, 18.0f, 10.0f);
	b.gives(-14.0f, -10.0f, 9.0f);
	const Tint wall = { 0.66f, 0.635f, 0.565f, 0.88f, 0.0f, Plaster }, trim = { 0.67f, 0.645f, 0.57f, 0.85f, 0.0f, Plaster }, shade = { 0.36f, 0.34f, 0.29f, 0.88f, 0.0f, Plaster }, scales = { 0.23f, 0.33f, 0.36f, 0.6f, 0.0f, Tiles }, blue = { 0.13f, 0.18f, 0.27f, 0.75f, 0.0f, Plaster }, lilac = { 0.32f, 0.30f, 0.37f, 0.13f }, red = { 0.36f, 0.075f, 0.055f, 0.7f, 0.0f, Plaster }, ochre = { 0.46f, 0.32f, 0.12f, 0.75f, 0.0f, Plaster }, green = { 0.10f, 0.19f, 0.09f, 0.95f, 0.0f, Plaster };
	const float body[4] = { -14.4f, 14.4f, -12.4f, 20.6f };
	const Line plan = planOf(body);
	b.tint = wall;
	b.loft({ flat(plan, -0.3f), flat(plan, 45.0f) }, false, false);
	footing(b, plan, 1.6f, shade, 0.3f);
	ledge(b, plan, 11.4f, 1.3f, 0.9f, trim);
	ledge(b, plan, 21.0f, 1.3f, 0.8f, trim);
	ledge(b, plan, 32.4f, 1.0f, 0.7f, trim);
	ledge(b, plan, 44.0f, 2.4f, 1.5f, trim);
	for (int i = 0; i < 4; ++i)
	{
		b.tint = trim;
		dentils(b, sideOf(static_cast<Facing>(i), body), 43.4f, 0.8f, 0.0f, 0.8f);
	}
	quoins(b, body, 22.6f, 43.0f, trim, 0.62f);
	quoins(b, body, 12.8f, 21.0f, trim, 0.62f);
	// The roof: slopes of scales left and right of a flat, gables of carved stone at both ends.
	const float z0 = 46.4f, z1 = 51.8f;
	for (float s : { -1.0f, 1.0f })
	{
		Ring slope = { { s * 14.8f, -11.6f, z0 }, { s * 14.8f, 19.8f, z0 }, { s * 7.6f, 19.8f, z1 }, { s * 7.6f, -11.6f, z1 } };
		if (s < 0.0f)
			std::reverse(slope.begin(), slope.end());
		b.tint = scales;
		++b.shape;
		b.face(slope);
		b.tint = { 0.33f, 0.36f, 0.36f, 0.6f, 0.1f, Smooth };
		b.box(s * 7.6f - 0.5f, s * 7.6f + 0.5f, -11.6f, 19.8f, z1 - 0.3f, z1 + 0.7f, 0.12f);
		b.box(s * 14.7f - 0.6f, s * 14.7f + 0.6f, -12.0f, 20.2f, z0 - 0.1f, z0 + 0.6f, 0.1f);
	}
	b.tint = kRoofTar;
	stripe(b, -7.2f, 7.2f, -11.6f, 19.8f, z1 - 0.2f);
	auto gable = [&](float y, float s, float h, float w) { // s: which way it looks
		const V3 right = { -s, 0.0f, 0.0f }, o = { 0.0f, y, z0 - 0.2f };
		b.tint = trim;
		b.plaque(o - V3{ 0.0f, s * 1.6f, 0.0f }, right, kUp, { { -w, 0.0f }, { w, 0.0f }, { w, h * 0.24f }, { w * 0.52f, h * 0.78f }, { w * 0.26f, h }, { -w * 0.26f, h }, { -w * 0.52f, h * 0.78f }, { -w, h * 0.24f } }, 1.8f);
		b.tint = shade;
		b.plaque(o + V3{ 0.0f, s * 0.16f, 0.0f }, right, kUp, { { -w * 0.86f, 0.9f }, { w * 0.86f, 0.9f }, { w * 0.46f, h * 0.70f }, { w * 0.24f, h * 0.88f }, { -w * 0.24f, h * 0.88f }, { -w * 0.46f, h * 0.70f } }, 0.12f);
		b.tint = trim;
		const Line edge = { { -w - 0.6f, h * 0.24f }, { -w * 0.52f, h * 0.80f }, { -w * 0.26f, h * 1.02f }, { w * 0.26f, h * 1.02f }, { w * 0.52f, h * 0.80f }, { w + 0.6f, h * 0.24f } };
		for (size_t i = 0; i + 1u < edge.size(); ++i)
		{
			auto ring = [&](P2 p) { const V3 c = o + right * p.x + kUp * p.y; return Ring{ c - V3{ 0.0f, s * 1.9f, 0.4f }, c + V3{ 0.0f, s * 0.9f, -0.4f }, c + V3{ 0.0f, s * 0.9f, 0.6f }, c + V3{ 0.0f, -s * 1.9f, 0.6f } }; };
			b.block(s > 0.0f ? std::vector<Ring>{ ring(edge[i]), ring(edge[i + 1u]) } : std::vector<Ring>{ ring(edge[i + 1u]), ring(edge[i]) });
		}
		// A shell in the middle, scrolls of leaves beside it.
		const V3 c = o + V3{ 0.0f, s * 0.26f, 0.0f } + kUp * (h * 0.36f);
		for (int i = 0; i < 7; ++i)
		{
			const float a = 0.35f + 0.407f * static_cast<float>(i), r = h * 0.36f;
			b.plaque(c, right, kUp, { { 0.0f, 0.0f }, { r * std::cos(a - 0.17f), r * std::sin(a - 0.17f) }, { r * 1.12f * std::cos(a), r * 1.12f * std::sin(a) }, { r * std::cos(a + 0.17f), r * std::sin(a + 0.17f) } }, 0.35f);
		}
		b.plaque(c, right, kUp, around(0.0f, 0.0f, h * 0.12f, 8), 0.55f);
		for (float e : { -1.0f, 1.0f })
			for (int i = 0; i < 4; ++i)
			{
				const float x = e * w * (0.30f + 0.14f * static_cast<float>(i)), y0 = 0.2f + h * (0.10f - 0.045f * static_cast<float>(i));
				Line leaf = { { x - e * 0.2f, y0 - h * 0.16f }, { x + e * h * 0.16f, y0 - h * 0.05f }, { x + e * h * 0.20f, y0 + h * 0.13f }, { x + e * h * 0.02f, y0 + h * 0.05f } };
				if (e < 0.0f)
					std::reverse(leaf.begin(), leaf.end());
				b.plaque(c - kUp * (h * 0.06f), right, kUp, leaf, 0.3f);
			}
	};
	gable(20.0f, 1.0f, 9.4f, 14.4f);
	gable(-11.8f, -1.0f, 5.6f, 10.0f);
	// Its windows, floor by floor.
	const Pane tall = { 3.2f, 7.4f, 1, 2, { 0.62f, 0.60f, 0.53f, 0.8f, 0.0f, Plaster }, kDarkPane, 0.0f }, low = { 3.0f, 4.6f, 1, 1, { 0.62f, 0.60f, 0.53f, 0.8f, 0.0f, Plaster }, kDarkPane, 0.4f };
	auto shutters = [&](const WallSide &s, const Spots &at, float w, float h) {
		put(b, s, at);
		for (float e : { -1.0f, 1.0f })
		{
			b.tint = blue;
			b.plaque(s.at(at[0].x + e * (w * 0.5f + 1.3f), at[0].y, 0.34f), s.right, kUp, 1.7f, h, 0.3f);
			b.tint = shaded(blue, 1.7f);
			for (int i = 0; i < 4; ++i)
				b.plaque(s.at(at[0].x + e * (w * 0.5f + 1.3f), at[0].y + h * (0.24f * static_cast<float>(i) - 0.36f), 0.64f), s.right, kUp, 1.3f, 0.3f, 0.1f);
		}
		b.use(blue);
	};
	for (int i = 0; i < 4; ++i)
	{
		const WallSide s = sideOf(static_cast<Facing>(i), body);
		const bool narrow = i & 1;
		const Spots upper = narrow ? Spots{ { 6.8f, 38.4f }, { 22.0f, 38.4f } } : Spots{ { 6.0f, 38.4f }, { 16.5f, 38.4f }, { 27.0f, 38.4f } };
		const Spots middle = narrow ? Spots{ { 6.8f, 27.6f }, { 22.0f, 27.6f } } : Spots{ { 6.0f, 27.6f }, { 16.5f, 27.6f }, { 27.0f, 27.6f } };
		dressed(b, s, upper, tall, trim, 1, 0x5u >> (i & 1), i == Back ? 2u : 0u);
		dressed(b, s, middle, low, trim, 0, i & 1 ? 0x1u : 0x6u, i == Front ? 1u : 0u);
		Spots floors;
		for (P2 p : upper)
			floors.push_back({ p.x, 34.2f });
		balconies(b, s, floors, 5.6f, 1.4f, 2.6f, kWroughtIron, trim);
		if (i == Left)
		{
			shutters(s, upper, 3.2f, 7.4f);
			shutters(s, middle, 3.0f, 4.6f);
		}
		// Round-headed windows over the shops, a fan of cut stones round each.
		const Spots heads = narrow ? Spots{ { 6.8f, 13.6f }, { 22.0f, 13.6f } } : Spots{ { 6.2f, 13.6f }, { 26.8f, 13.6f } };
		put(b, s, heads);
		b.tint = trim;
		const V3 o = s.at(heads[0].x, 14.4f);
		for (int k = 0; k < 7; ++k)
		{
			const float a = 3.1415927f * (static_cast<float>(k) + 0.06f) / 7.0f, c = 3.1415927f * (static_cast<float>(k) + 0.94f) / 7.0f, r0 = 2.8f, r1 = k & 1 ? 4.5f : 5.3f;
			b.plaque(o, s.right, kUp, { { r0 * std::cos(a), r0 * std::sin(a) }, { r1 * std::cos(a), r1 * std::sin(a) }, { r1 * std::cos(c), r1 * std::sin(c) }, { r0 * std::cos(c), r0 * std::sin(c) } }, 0.5f);
		}
		b.use(trim);
		Arch round = { 5.6f, 4.4f, 2.8f, 2, 1, trim, lilac, { 0.62f, 0.60f, 0.53f, 0.8f, 0.0f, Plaster }, 0.2f, true, false };
		arches(b, s, heads, round, i & 1 ? 1u : 2u);
	}
	// Ground floor: two shops on the left side, great panes at front and back, the café on the right.
	const WallSide left = sideOf(Left, body), right = sideOf(Right, body);
	const V3 gold = { 1.0f, 0.84f, 0.52f };
	shop(b, left, 1.0f, 13.6f, 0.6f, 9.0f, 3, 1, red, gold, kPane);
	shop(b, left, 15.2f, 27.8f, 0.6f, 9.0f, 3, 0, ochre, gold, lilac);
	placard(b, left.at(7.3f, 10.3f, 0.2f), left.right, { 12.6f, 2.2f, red, ochre, { 0.76f, 0.70f, 0.52f, 0.7f, 0.0f, Plaster }, 3u, 7 });
	placard(b, left.at(21.5f, 10.3f, 0.2f), left.right, { 12.6f, 2.2f, { 0.55f, 0.50f, 0.38f, 0.8f, 0.0f, Plaster }, ochre, red, 29u, 6 });
	for (int i : { static_cast<int>(Front), static_cast<int>(Back) })
	{
		const WallSide s = sideOf(static_cast<Facing>(i), body);
		shop(b, s, 3.0f, 30.0f, 1.4f, 10.4f, 6, -1, kBlackFrame, i == Front ? gold : gold * 0.7f, lilac);
		b.tint = { 0.62f, 0.59f, 0.52f, 0.8f, 0.0f, Plaster }; // gilt letters on the glass
		script(b, s.at(16.5f, 7.6f, 0.75f), s.right, 20.0f, 1.8f, i == Front ? 3u : 12u, 9);
	}
	b.tint = kIron; // a round sign on a bracket, painted in three colours
	bar(b, left.at(14.4f, 17.6f, 0.0f), left.at(14.4f, 17.6f, 4.4f), 0.18f);
	bar(b, left.at(14.4f, 19.4f, 0.0f), left.at(14.4f, 17.6f, 3.6f), 0.12f);
	const V3 disc = left.at(14.4f, 15.2f, 2.8f);
	b.tint = ochre;
	b.turned(disc - left.right * 0.25f, disc + left.right * 0.25f, { { 0.0f, 2.1f }, { 1.0f, 2.1f } }, 14);
	for (float s : { -1.0f, 1.0f })
	{
		b.tint = { 0.16f, 0.30f, 0.17f, 0.7f, 0.0f, Plaster };
		b.turned(disc + left.right * (s * 0.24f), disc + left.right * (s * 0.32f), { { 0.0f, 1.7f }, { 1.0f, 1.7f } }, 12);
		b.tint = red;
		b.turned(disc + left.right * (s * 0.30f), disc + left.right * (s * 0.40f), { { 0.0f, 0.9f }, { 1.0f, 0.9f } }, 10);
	}
	shop(b, right, 1.2f, 13.6f, 0.6f, 9.6f, 3, 1, kBlackFrame, gold, kDarkPane);
	shop(b, right, 15.6f, 27.4f, 0.6f, 9.6f, 3, 0, kBlackFrame, gold, kDarkPane);
	canopy(b, right, 15.0f, 27.0f, barrel(12.4f, 4.2f, 4.0f), 6, green, shaded(green, 1.25f));
	b.tint = { 0.66f, 0.60f, 0.42f, 0.8f, 0.0f, Plaster };
	script(b, right.at(21.0f, 7.7f, 4.12f), right.right, 9.0f, 0.8f, 55u, 8);
	b.tint = { 0.12f, 0.12f, 0.125f, 0.7f, 0.0f, Plaster }; // the bill of fare
	b.plaque(right.at(14.6f, 5.4f, 0.4f), right.right, kUp, 1.5f, 3.4f, 0.3f);
	// Tables under white cloths, chairs of bent iron.
	auto table = [&](float x, float y, float turn, float chairs) {
		const float c = std::cos(turn), s = std::sin(turn);
		const V3 u = { c, s, 0.0f }, v = { -s, c, 0.0f }, o = { x, y, 0.0f };
		auto ring = [&](float r, float z) { return Ring{ o - u * r - v * r + kUp * z, o + u * r - v * r + kUp * z, o + u * r + v * r + kUp * z, o - u * r + v * r + kUp * z }; };
		b.tint = { 0.66f, 0.645f, 0.60f, 0.95f, 0.0f, Plaster };
		b.loft({ ring(1.95f, 0.9f), ring(1.75f, 3.3f) }, false, true);
		b.tint = { 0.48f, 0.42f, 0.30f, 0.5f, 0.0f, Plaster };
		for (float k : { -0.8f, 0.8f })
			b.turned(o + u * k + kUp * 3.3f, o + u * k + kUp * 3.45f, { { 0.0f, 0.55f }, { 1.0f, 0.6f } }, 8);
		b.tint = kWroughtIron;
		for (float k : { -1.0f, 1.0f })
		{
			if (k * chairs < 0.0f)
				continue;
			const V3 p = o + v * (k * 3.3f);
			b.block({ { p - u * 0.8f - v * 0.8f + kUp * 1.8f, p + u * 0.8f - v * 0.8f + kUp * 1.8f, p + u * 0.8f + v * 0.8f + kUp * 1.8f, p - u * 0.8f + v * 0.8f + kUp * 1.8f }, { p - u * 0.8f - v * 0.8f + kUp * 2.1f, p + u * 0.8f - v * 0.8f + kUp * 2.1f, p + u * 0.8f + v * 0.8f + kUp * 2.1f, p - u * 0.8f + v * 0.8f + kUp * 2.1f } });
			for (float e : { -0.7f, 0.7f })
			{
				bar(b, p + u * e - v * (k * 0.7f), p + u * e - v * (k * 0.7f) + kUp * 1.9f, 0.12f);
				bar(b, p + u * e + v * (k * 0.7f), p + u * e + v * (k * 0.9f) + kUp * 4.2f, 0.12f);
			}
			for (float z : { 3.1f, 4.1f })
				bar(b, p - u * 0.7f + v * (k * 0.85f) + kUp * z, p + u * 0.7f + v * (k * 0.85f) + kUp * z, 0.12f);
		}
	};
	table(6.2f, -17.0f, 0.75f, 0.0f);
	table(-4.4f, -16.0f, 0.0f, 0.0f);
	fans(b, { -3.6f, -3.6f, z1 - 0.2f }, kLeft, 2, 3.9f, 3.0f, kGreyCase);
	duct(b, { 0.0f, 5.0f, z1 - 0.2f }, { 0.0f, 14.6f, z1 - 0.2f }, 1.8f, 1.8f, kGreyCase);
	vent(b, 4.4f, 11.0f, z1 - 0.1f, 1.0f, 2.0f);
	downpipe(b, sideOf(Front, body), 31.6f, 0.6f, 42.6f, { 0.42f, 0.41f, 0.38f, 0.7f, 0.0f, Plaster });
	downpipe(b, sideOf(Back, body), 1.4f, 0.6f, 42.6f, { 0.42f, 0.41f, 0.38f, 0.7f, 0.0f, Plaster });

	teamBand(b, plan, 22.8f, 1.5f, 0.5f);
	sandbags(b, { 18.0f, -8.0f, 0.0f }, { 18.0f, 16.0f, 0.0f });
	sandbags(b, { -18.0f, -8.0f, 0.0f }, { -18.0f, 16.0f, 0.0f });
	coils(b, ringOf(grown(plan, 1.0f), 46.8f), 2.0f);
	flagOfTheirs(b, { 0.0f, 0.0f, z1 });
}

// The inn of rough stone: two heights with a railed roof each, iron walks over the lane, a ribbed awning.
void stoneInn(Builder &b)
{
	begin(b);
	b.gives(15.0f, -14.0f, 11.0f);
	b.gives(-14.0f, 12.0f, 10.0f);
	const Tint wall = { 0.57f, 0.475f, 0.33f, 0.92f, 0.0f, Stone, 0.42f, 0.34f, 0.23f }, stone = { 0.66f, 0.60f, 0.48f, 0.88f, 0.0f, Plaster }, rail = { 0.40f, 0.395f, 0.38f, 0.65f, 0.2f, Plaster }, blueFrame = { 0.36f, 0.40f, 0.44f, 0.8f, 0.0f, Plaster }, bluish = { 0.16f, 0.20f, 0.26f, 0.12f }, brown = { 0.28f, 0.13f, 0.10f, 0.8f, 0.0f, Wood }, beige = { 0.50f, 0.455f, 0.31f, 0.95f, 0.0f, Plaster }, beige2 = { 0.44f, 0.395f, 0.26f, 0.95f, 0.0f, Plaster }, roof = { 0.47f, 0.45f, 0.36f, 0.95f, 0.0f, Deck };
	const float main[4] = { -16.4f, 16.4f, -17.0f, 9.0f }, low[4] = { -16.4f, 16.4f, 9.0f, 16.4f };
	b.tint = wall;
	b.loft({ flat(planOf(main), -0.3f), flat(planOf(main), 48.4f) }, false, false);
	b.loft({ flat(planOf(low), -0.3f), flat(planOf(low), 33.4f) }, false, false);
	for (const float *box : { main, low })
	{
		const float top = box == main ? 48.4f : 33.4f;
		footing(b, planOf(box), 1.8f, { 0.36f, 0.31f, 0.24f, 0.92f, 0.0f, Stone, 0.22f, 0.19f, 0.15f }, 0.4f);
		b.tint = stone;
		b.loft({ flat(planOf(box), top - 0.8f), flat(grown(planOf(box), 0.6f), top - 0.4f), flat(grown(planOf(box), 0.6f), top + 0.6f), flat(grown(planOf(box), -1.0f), top + 0.6f), flat(grown(planOf(box), -1.0f), top) }, false, false);
		b.tint = box == main ? roof : kRoofBrown;
		++b.shape;
		b.face(flat(grown(planOf(box), -1.0f), top + 0.02f));
	}
	quoins(b, main, 2.0f, 47.4f, stone, 0.8f, 3u);
	quoins(b, main, 35.0f, 47.4f, stone, 0.8f, 12u);
	quoins(b, low, 2.0f, 32.4f, stone, 0.8f, 12u);
	// The railings.
	auto fenced = [&](const float box[4], float z, bool open) {
		const Line r = grown(planOf(box), -1.4f);
		for (size_t i = 0; i < 4u; ++i)
		{
			const P2 p = r[i], q = r[(i + 1u) % 4u];
			if (open && p.y < 11.0f && q.y < 11.0f)
				continue;
			balusters(b, { p.x, p.y, z }, { q.x, q.y, z }, 4.4f, 1.15f, rail, 0.1f, 6);
		}
	};
	fenced(main, 48.4f, false);
	fenced(low, 33.4f, true);
	const WallSide left = sideOf(Left, low), upper = sideOf(Left, main), right = sideOf(Right, main), front = sideOf(Front, main), back = sideOf(Back, main);
	const Arch square = { 4.4f, 6.0f, 0.8f, 1, 1, stone, bluish, blueFrame, 1.0f, true, true };
	arches(b, left, { { 9.9f, 20.0f }, { 22.9f, 20.0f }, { 10.0f, 4.6f } }, square, 0x6u);
	arches(b, upper, { { 22.4f, 38.2f } }, square, 1u);
	door(b, upper.at(10.4f, 34.0f), upper.right, 4.4f, 8.4f, { 0.22f, 0.24f, 0.27f, 0.8f, 0.0f, Plaster });
	b.tint = stone;
	b.plaque(left.at(20.2f, 6.0f), left.right, kUp, 6.8f, 12.4f, 0.35f);
	b.plaque(left.at(20.2f, 12.6f), left.right, kUp, 8.0f, 0.9f, 1.8f, 0.15f);
	door(b, left.at(20.2f, 0.3f), left.right, 5.0f, 10.4f, brown);
	b.tint = kPaving;
	b.box(-7.4f, -0.2f, 16.4f, 19.0f, -0.3f, 0.5f, 0.12f);
	lit(b, left.at(20.2f, 11.8f, 1.2f), left.right, kUp, 1.8f, 0.5f);
	outboard(b, left.at(3.6f, 13.6f, 2.9f), left.out(), { 3.8f, 5.0f, { 0.58f, 0.54f, 0.43f, 0.8f, 0.0f, Plaster }, brown, { 0.40f, 0.10f, 0.08f, 0.8f, 0.0f, Plaster }, 8u, 3, Lantern, 3 });
	// Narrow windows on both ends.
	const Arch narrow = { 2.8f, 6.0f, 0.7f, 1, 1, stone, bluish, blueFrame, 0.8f, true, false };
	arches(b, front, { { 5.0f, 38.6f }, { 14.0f, 38.6f }, { 5.0f, 23.6f }, { 14.0f, 23.6f }, { 5.0f, 8.0f }, { 14.0f, 8.0f } }, narrow, 0x26u);
	arches(b, back, { { 12.0f, 38.6f }, { 21.0f, 38.6f }, { 12.0f, 23.6f }, { 21.0f, 23.6f }, { 12.0f, 8.0f }, { 21.0f, 8.0f } }, narrow, 0x19u);
	arches(b, sideOf(Front, low), { { 3.8f, 23.6f }, { 3.8f, 8.0f } }, narrow, 1u);
	arches(b, sideOf(Back, low), { { 3.6f, 23.6f }, { 3.6f, 8.0f } }, narrow, 2u);
	nailed(b, front, { { 14.0f, 26.6f } }, 3.0f, 6.0f);
	// The lane: tall windows in pairs, walks of iron before them, below them the awning.
	const Arch grand = { 3.8f, 9.0f, 1.9f, 1, 3, stone, bluish, blueFrame, 0.9f, false, false };
	arches(b, right, { { 13.9f, 34.0f }, { 18.9f, 34.0f }, { 13.9f, 20.6f }, { 18.9f, 20.6f } }, grand, 0x9u);
	arches(b, right, { { 4.6f, 36.0f }, { 28.2f, 36.0f }, { 28.2f, 22.6f } }, narrow, 1u);
	const Tint iron = { 0.085f, 0.085f, 0.09f, 0.6f, 0.0f, Plaster };
	landing(b, right, 5.6f, 27.2f, 32.6f, 4.0f, iron);
	landing(b, right, 5.6f, 27.2f, 19.2f, 4.0f, iron);
	flight(b, right, 25.0f, 19.4f, 9.0f, 32.6f, 0.5f, 1.8f, iron);
	placard(b, right.at(5.0f, 27.4f), right.right, { 5.4f, 5.0f, { 0.075f, 0.075f, 0.08f, 0.6f, 0.0f, Plaster }, brown, { 0.62f, 0.55f, 0.38f, 0.8f, 0.0f, Plaster }, 47u, 4, Neon, 2 });
	shop(b, right, 4.2f, 28.6f, 0.6f, 9.6f, 6, 2, brown, { 1.0f, 0.84f, 0.52f }, kDarkPane);
	canopy(b, right, 3.6f, 29.2f, sloping(13.6f, 4.0f, 4.4f), 10, beige, beige2);
	// On the roof: two pale hatches, three pots.
	b.tint = { 0.60f, 0.585f, 0.52f, 0.88f, 0.0f, Concrete };
	b.box(4.0f, 13.0f, -13.8f, -4.0f, 48.3f, 49.8f, 0.2f);
	b.box(-13.0f, -7.0f, -13.8f, 1.6f, 48.3f, 49.4f, 0.2f);
	b.tint = kDarkPane;
	for (float x : { 5.4f, 9.2f })
		b.box(x, x + 2.6f, -12.2f, -5.6f, 49.7f, 50.0f, 0.08f);
	shining(b, kWarmLamp, [&] { for (float x : { 5.4f, 9.2f }) stripe(b, x + 0.1f, x + 2.5f, -12.1f, -5.7f, 50.08f); });
	b.tint = kGreyCase;
	for (float x : { 5.0f, 8.6f, 12.2f })
		b.turned({ x, 2.0f, 48.3f }, { x, 2.0f, 51.0f }, { { 0.0f, 1.3f }, { 0.2f, 1.2f }, { 0.3f, 0.7f }, { 0.65f, 0.7f }, { 0.66f, 1.2f }, { 1.0f, 0.2f } }, 8);
	aerial(b, { -12.0f, 5.6f, 48.4f }, 5.2f);
	downpipe(b, front, 24.6f, 34.4f, 46.4f);
	downpipe(b, back, 1.6f, 34.4f, 46.4f);

	teamBand(b, planOf(main), 43.4f, 1.6f, 0.9f);
	sandbags(b, { 20.0f, -14.0f, 0.0f }, { 20.0f, 4.0f, 0.0f });
	sandbags(b, { -20.0f, -14.0f, 0.0f }, { -20.0f, 12.0f, 0.0f });
	sandbags(b, { -12.0f, 14.0f, 33.5f }, { 12.0f, 14.0f, 33.5f }, 2);
	coils(b, { { -13.0f, 7.0f, 48.6f }, { 13.0f, 7.0f, 48.6f } }, 2.4f);
	flagOfTheirs(b, { 0.0f, -3.5f, 48.4f });
}

// The old school: white plaster under a steep roof of shingles, dormers, a tower with a bell-shaped hat, steps to a double door.
void schoolHouse(Builder &b)
{
	begin(b);
	b.gives(11.0f, -13.0f, 9.0f);
	b.gives(-6.0f, 12.0f, 8.0f);
	const Tint wall = { 0.735f, 0.72f, 0.675f, 0.9f, 0.0f, Plaster, 0.50f, 0.42f, 0.33f, 2.6f }, trim = { 0.76f, 0.74f, 0.68f, 0.85f, 0.0f, Plaster }, shingles = { 0.245f, 0.195f, 0.185f, 0.9f, 0.0f, Tiles }, oak = { 0.36f, 0.18f, 0.07f, 0.7f, 0.0f, Wood }, slate = { 0.10f, 0.105f, 0.12f, 0.7f, 0.0f, Plaster }, violet = { 0.31f, 0.31f, 0.37f, 0.12f };
	const float body[4] = { -7.2f, 12.2f, -13.9f, 13.9f };
	b.tint = wall;
	b.loft({ flat(planOf(body), -0.3f), flat(planOf(body), 19.0f) }, false, false);
	footing(b, planOf(body), 1.4f, { 0.36f, 0.33f, 0.27f, 0.92f, 0.0f, Stone, 0.22f, 0.20f, 0.17f }, 0.25f);
	ledge(b, planOf(body), 18.0f, 1.8f, 0.9f, trim);
	const float eaves[4] = { -8.6f, 13.6f, -14.9f, 14.9f };
	gabled(b, eaves, 18.7f, 10.8f, false, shingles, wall, 1.0f, 0.55f);
	const Pane low = { 3.3f, 5.0f, 0, 1, slate, violet, 0.0f }, high = { 3.0f, 4.0f, 0, 1, slate, violet, 0.0f };
	const WallSide sides[4] = { sideOf(Front, body), sideOf(Left, body), sideOf(Back, body), sideOf(Right, body) };
	dressed(b, sides[0], { { 4.0f, 7.8f }, { 23.8f, 7.8f } }, low, trim, 0, 1u);
	dressed(b, sides[0], { { 4.0f, 15.0f }, { 9.8f, 15.0f }, { 18.0f, 15.0f }, { 23.8f, 15.0f } }, high, trim, 0, 0x6u);
	dressed(b, sides[2], { { 4.4f, 7.8f }, { 13.9f, 7.8f }, { 23.4f, 7.8f } }, low, trim, 0, 2u);
	dressed(b, sides[2], { { 3.8f, 15.0f }, { 10.6f, 15.0f }, { 17.2f, 15.0f }, { 24.0f, 15.0f } }, high, trim, 0, 0x9u);
	for (int i : { 1, 3 })
	{
		dressed(b, sides[i], { { 5.4f, 7.8f }, { 14.0f, 7.8f } }, low, trim, 0, i == 1 ? 1u : 2u);
		dressed(b, sides[i], { { 3.8f, 15.0f }, { 9.7f, 15.0f }, { 15.6f, 15.0f } }, high, trim, 0, i == 1 ? 4u : 2u);
		// In the gable a half-round of carving: a sun over an open book.
		const WallSide &s = sides[i];
		const V3 o = s.at(9.7f, 20.8f, 0.4f);
		b.tint = trim;
		b.plaque(o, s.right, kUp, archOf(7.4f, 4.2f, 3.7f, 0.45f, 10), 0.3f);
		b.tint = { 0.34f, 0.345f, 0.27f, 0.85f, 0.0f, Plaster };
		b.plaque(o + s.out() * 0.28f, s.right, kUp, archOf(6.6f, 3.7f, 3.3f, 0.0f, 10), 0.08f);
		b.tint = { 0.60f, 0.58f, 0.48f, 0.85f, 0.0f, Plaster };
		const V3 c = o + s.out() * 0.34f + kUp * 1.35f;
		for (int k = 0; k < 7; ++k)
		{
			const float a = 0.3f + 0.4236f * static_cast<float>(k);
			b.plaque(c, s.right, kUp, { { 0.9f * std::cos(a - 0.15f), 0.9f * std::sin(a - 0.15f) }, { 2.0f * std::cos(a), 2.0f * std::sin(a) }, { 0.9f * std::cos(a + 0.15f), 0.9f * std::sin(a + 0.15f) } }, 0.2f);
		}
		b.plaque(c, s.right, kUp, around(0.0f, 0.0f, 0.75f, 8), 0.28f);
		b.plaque(c, s.right, kUp, { { -2.4f, -1.1f }, { -0.1f, -1.35f }, { -0.1f, -0.45f }, { -2.4f, -0.2f } }, 0.24f);
		b.plaque(c, s.right, kUp, { { 0.1f, -1.35f }, { 2.4f, -1.1f }, { 2.4f, -0.2f }, { 0.1f, -0.45f } }, 0.24f);
	}
	// The door, deep in a white frame, a porch light, the steps.
	const WallSide &front = sides[0];
	b.tint = trim;
	b.plaque(front.at(13.9f, 7.6f), front.right, kUp, 9.6f, 10.6f, 0.5f);
	b.plaque(front.at(13.9f, 13.1f), front.right, kUp, 10.8f, 0.9f, 1.4f, 0.15f);
	b.tint = kBore;
	b.plaque(front.at(13.9f, 7.4f, 0.46f), front.right, kUp, 7.6f, 9.4f, 0.06f);
	b.tint = oak;
	for (float x : { -1.85f, 1.85f })
		b.plaque(front.at(13.9f + x, 6.6f, 0.5f), front.right, kUp, 3.5f, 7.6f, 0.3f);
	b.tint = shaded(oak, 0.65f);
	for (float x : { -1.85f, 1.85f })
		b.plaque(front.at(13.9f + x, 4.6f, 0.8f), front.right, kUp, 2.5f, 2.6f, 0.08f);
	b.tint = violet;
	for (float x : { -1.85f, 1.85f })
		b.plaque(front.at(13.9f + x, 8.0f, 0.8f), front.right, kUp, 2.5f, 2.8f, 0.08f);
	shining(b, kWarmLamp, [&] { for (float x : { -1.85f, 1.85f }) sheet(b, front.at(13.9f + x, 8.0f, 0.94f), front.right, kUp, 2.4f, 2.7f); });
	b.tint = kPlainBrass;
	for (float x : { -0.45f, 0.45f })
		b.plaque(front.at(13.9f + x, 6.2f, 0.8f), front.right, kUp, 0.25f, 0.9f, 0.3f);
	placard(b, front.at(13.9f, 11.4f, 0.4f), front.right, { 7.6f, 1.5f, { 0.14f, 0.20f, 0.18f, 0.7f, 0.0f, Plaster }, trim, { 0.66f, 0.60f, 0.42f, 0.8f, 0.0f, Plaster }, 19u, 8, Dead });
	b.tint = { 0.56f, 0.54f, 0.48f, 0.9f, 0.0f, Concrete };
	++b.shape;
	for (int i = 0; i < 5; ++i)
		b.box(12.0f, 15.8f - 0.72f * static_cast<float>(i), -4.2f, 4.2f, 0.56f * static_cast<float>(i) - (i ? 0.0f : 0.3f), 0.56f * static_cast<float>(i + 1));
	for (float y : { -4.6f, 4.6f })
	{
		b.tint = trim;
		b.box(12.2f, 15.4f, y - 0.4f, y + 0.4f, -0.3f, 3.6f, 0.12f);
		b.tint = kIron;
		b.rod({ 15.0f, y, 3.6f }, { 15.0f, y, 6.0f }, 0.14f, 5);
		b.tint = { 0.70f, 0.70f, 0.64f, 0.35f };
		b.turned({ 15.0f, y, 5.9f }, { 15.0f, y, 7.1f }, { { 0.0f, 0.2f }, { 0.3f, 0.6f }, { 0.7f, 0.6f }, { 1.0f, 0.1f } }, 8);
	}
	// Dormers.
	for (float x : { 1.0f, -1.0f })
		for (float y : { -8.8f, 8.8f })
		{
			const V3 out = { x, 0.0f, 0.0f }, right = cross(kUp, out);
			const V3 o = { 2.5f + x * 8.5f, y, 21.4f };
			b.tint = wall;
			b.block({ { o - right * 1.4f - out * 4.4f, o + right * 1.4f - out * 4.4f, o + right * 1.4f - out * 4.4f + kUp * 2.8f, o - right * 1.4f - out * 4.4f + kUp * 2.8f }, { o - right * 1.4f, o + right * 1.4f, o + right * 1.4f + kUp * 2.8f, o - right * 1.4f + kUp * 2.8f } }, false, true);
			b.plaque(o + kUp * 2.7f - out * 0.3f, right, kUp, { { -1.6f, 0.0f }, { 1.6f, 0.0f }, { 0.0f, 1.6f } }, 0.3f);
			glaze(b, { o - right * 1.4f - kUp * o.z, right, 2.8f }, { { 1.4f, 22.9f } }, { 1.5f, 1.7f, 1, 0, slate, violet, 0.0f }, x * y > 0.0f ? 1u : 0u);
			for (float s : { -1.0f, 1.0f })
				leanTo(b, o + right * (s * 2.0f) + kUp * 2.6f - out * 2.2f, o + kUp * 4.5f - out * 2.2f, cross(kUp, right * s), 5.4f, shingles, 0.3f);
		}
	// The tower and its hat.
	const float tower[4] = { -0.9f, 6.7f, -3.8f, 3.8f };
	b.tint = wall;
	b.loft({ flat(planOf(tower), 24.0f), flat(planOf(tower), 37.0f) }, false, false);
	ledge(b, planOf(tower), 35.8f, 1.2f, 0.5f, trim);
	for (int i = 0; i < 4; ++i)
		dressed(b, sideOf(static_cast<Facing>(i), tower), { { 3.8f, 33.0f } }, { 2.6f, 4.2f, 0, 1, slate, violet, 0.0f }, trim, 0, i & 1 ? 0u : 1u);
	auto square = [](float r, float z) { return rectAt(2.9f - r, 2.9f + r, -r, r, z); };
	b.tint = kOldWood;
	b.loft({ square(5.9f, 36.5f), square(5.9f, 37.0f) }, true, false);
	b.tint = shingles;
	b.loft({ square(6.0f, 36.9f), square(4.2f, 38.6f) }, false, false);
	b.loft({ square(4.2f, 38.6f), square(3.7f, 41.6f) }, false, false);
	b.loft({ square(4.1f, 41.4f), square(0.1f, 44.2f) }, false, true);
	b.tint = kPlainBrass;
	b.turned({ 2.9f, 0.0f, 43.9f }, { 2.9f, 0.0f, 46.0f }, { { 0.0f, 0.3f }, { 0.35f, 0.12f }, { 0.5f, 0.35f }, { 0.65f, 0.12f }, { 1.0f, 0.02f } }, 6);
	downpipe(b, front, 0.8f, 0.4f, 17.4f);
	downpipe(b, sides[2], 27.0f, 0.4f, 17.4f);
	b.tint = { 0.34f, 0.20f, 0.14f, 0.9f, 0.0f, Brick, 0.24f, 0.21f, 0.18f };
	b.box(-3.8f, -1.6f, -11.2f, -9.0f, 21.0f, 30.4f, 0.1f);
	b.tint = trim;
	b.box(-4.1f, -1.3f, -11.5f, -8.7f, 30.2f, 31.0f, 0.12f);

	teamBand(b, planOf(body), 11.0f, 1.2f, 0.4f);
	sandbags(b, { 17.4f, -12.0f, 0.0f }, { 17.4f, -5.0f, 0.0f }, 3, 1.2f);
	sandbags(b, { 17.4f, 5.0f, 0.0f }, { 17.4f, 12.0f, 0.0f }, 3, 1.2f);
	sandbags(b, { -10.0f, -12.0f, 0.0f }, { -10.0f, 12.0f, 0.0f }, 3, 1.2f);
	coils(b, { { 15.0f, 15.6f, 0.1f }, { -8.0f, 16.0f, 0.1f } }, 2.0f);
	flagOfTheirs(b, { 6.0f, 9.6f, 16.4f });
}

// The petrol station: three flat houses of ochre stone, a canopy on two lattice posts, old pumps on kerbs.
void fuelStop(Builder &b)
{
	begin(b);
	b.gives(34.0f, 10.0f, 11.0f);
	b.gives(-20.0f, -14.0f, 13.0f);
	const Tint wall = { 0.62f, 0.54f, 0.36f, 0.9f, 0.0f, Plaster, 0.42f, 0.34f, 0.22f, 2.2f }, low = { 0.33f, 0.235f, 0.135f, 0.9f, 0.0f, Brick, 0.20f, 0.145f, 0.09f }, cap = { 0.62f, 0.56f, 0.42f, 0.88f, 0.0f, Plaster }, roof = { 0.36f, 0.345f, 0.24f, 0.95f, 0.0f, Deck }, white = { 0.60f, 0.585f, 0.53f, 0.8f, 0.0f, Plaster }, green = { 0.22f, 0.29f, 0.24f, 0.75f, 0.0f, Plaster }, rusty = { 0.40f, 0.20f, 0.12f, 0.75f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.7f };
	const float small[4] = { 24.6f, 41.4f, -4.0f, 12.0f }, middle[4] = { 7.4f, 24.6f, -8.7f, 20.0f }, main[4] = { -24.2f, 7.4f, -20.0f, 14.3f };
	blockOf(b, small, 0.0f, 16.2f, wall, roof, cap, 0.9f, 1.0f);
	blockOf(b, middle, 0.0f, 18.2f, wall, roof, cap, 0.9f, 1.0f);
	blockOf(b, main, 0.0f, 21.2f, wall, roof, cap, 0.9f, 1.2f);
	for (const float *box : { small, middle, main })
	{
		b.tint = low;
		b.loft({ flat(grown(planOf(box), 0.35f), -0.3f), flat(grown(planOf(box), 0.35f), 5.4f) }, false, false);
		b.tint = { 0.17f, 0.13f, 0.09f, 0.9f, 0.0f, Plaster };
		b.loft({ flat(grown(planOf(box), 0.35f), 5.4f), flat(grown(planOf(box), 0.7f), 5.5f), flat(grown(planOf(box), 0.7f), 6.2f), flat(planOf(box), 6.4f) }, false, false);
	}
	const V3 tube = { 0.88f, 0.94f, 0.84f };
	auto show = [&](const WallSide &s, float a, float z, float w, float h, bool lamp) { // a wide pane with goods and bills behind it
		b.tint = white;
		b.plaque(s.at(a, z), s.right, kUp, w + 1.4f, h + 1.4f, 0.4f);
		b.plaque(s.at(a, z - h * 0.5f - 0.7f), s.right, kUp, w + 2.2f, 0.7f, 1.0f, 0.12f);
		b.tint = kDarkPane;
		b.plaque(s.at(a, z, 0.37f), s.right, kUp, w, h, 0.06f);
		static const Tint goods[4] = { { 0.21f, 0.095f, 0.07f, 0.9f }, { 0.27f, 0.23f, 0.14f, 0.9f }, { 0.11f, 0.16f, 0.17f, 0.9f }, { 0.26f, 0.25f, 0.22f, 0.9f } };
		const int n = static_cast<int>(w / 1.7f);
		for (int i = 0; i < n; ++i)
		{
			const float tall = h * (0.26f + 0.10f * static_cast<float>((i * 5) % 3));
			b.tint = goods[(i * 3 + 1) % 4];
			b.plaque(s.at(a - w * 0.5f + (static_cast<float>(i) + 0.5f) * w / static_cast<float>(n), z - h * 0.5f + tall * 0.5f + 0.2f, 0.42f), s.right, kUp, w / static_cast<float>(n) * 0.72f, tall, 0.05f);
		}
		if (lamp)
			shining(b, tube, [&] { sheet(b, s.at(a, z + h * 0.18f, 0.5f), s.right, kUp, w * 0.98f, h * 0.62f); });
		b.tint = white;
		b.plaque(s.at(a, z, 0.42f), s.right, kUp, 0.3f, h, 0.14f);
	};
	const WallSide fs = sideOf(Front, small), ls = sideOf(Left, small), lm = sideOf(Left, middle), ll = sideOf(Left, main), ba = sideOf(Back, main), rm = sideOf(Right, main), rs = sideOf(Right, small), fm = sideOf(Front, middle), fa = sideOf(Front, main);
	show(fs, 8.0f, 10.4f, 11.0f, 6.4f, true);
	show(ls, 8.4f, 10.4f, 12.0f, 6.4f, true);
	show(lm, 8.6f, 11.4f, 11.4f, 5.6f, false);
	show(ll, 22.4f, 13.4f, 12.0f, 5.8f, true);
	show(fm, 23.6f, 11.4f, 5.4f, 5.6f, false);
	show(ba, 9.0f, 13.2f, 8.4f, 5.8f, false);
	show(ba, 23.0f, 13.2f, 8.4f, 5.8f, true);
	show(rm, 9.0f, 13.2f, 9.0f, 5.8f, true);
	show(fa, 4.8f, 13.4f, 6.4f, 5.0f, false);
	for (int i = 0; i < 2; ++i) // doors with glass above
	{
		const WallSide &s = i ? rm : ll;
		const float a = i ? 21.0f : 7.4f;
		b.tint = shaded(green, 0.7f);
		b.plaque(s.at(a, 7.0f), s.right, kUp, 8.6f, 14.4f, 0.9f);
		door(b, s.at(a, 0.3f, 0.86f), s.right, 6.6f, 12.4f, green);
		b.tint = kPane;
		b.plaque(s.at(a, 9.2f, 1.6f), s.right, kUp, 4.4f, 5.0f, 0.1f);
		shining(b, tube, [&] { sheet(b, s.at(a, 9.2f, 1.78f), s.right, kUp, 4.2f, 4.8f); });
		b.tint = green;
		b.plaque(s.at(a, 9.2f, 1.68f), s.right, kUp, 0.4f, 5.0f, 0.1f);
		b.plaque(s.at(a, 9.2f, 1.68f), s.right, kUp, 4.4f, 0.4f, 0.1f);
		b.tint = kPaving;
		b.block({ { s.at(a - 5.0f, -0.3f), s.at(a + 5.0f, -0.3f), s.at(a + 5.0f, 0.4f), s.at(a - 5.0f, 0.4f) }, { s.at(a - 5.0f, -0.3f, 3.0f), s.at(a + 5.0f, -0.3f, 3.0f), s.at(a + 5.0f, 0.4f, 3.0f), s.at(a - 5.0f, 0.4f, 3.0f) } });
	}
	shutter(b, rs.at(8.4f, 0.2f), rs.right, 11.0f, 12.0f, { 0.40f, 0.40f, 0.36f, 0.75f, 0.0f, Plaster });
	b.tint = kBore;
	b.plaque(ba.at(28.6f, 3.6f, 0.3f), ba.right, kUp, 4.0f, 2.2f, 0.2f);
	placard(b, ll.at(20.4f, 18.6f, 0.1f), ll.right, { 16.0f, 2.6f, { 0.42f, 0.11f, 0.07f, 0.8f, 0.0f, Plaster }, white, { 0.74f, 0.70f, 0.58f, 0.8f, 0.0f, Plaster }, 101u, 9 });
	aircons(b, lm, { { 15.4f, 14.0f } });
	aircons(b, ba, { { 16.0f, 11.4f } });
	downpipe(b, ba, 33.0f, 0.6f, 18.8f);
	downpipe(b, fs, 15.0f, 0.6f, 13.6f);
	// The canopy: a thin box with a red band, lamps below, on two posts of lattice.
	const float cover[4] = { -10.0f, 31.0f, -40.4f, -20.2f };
	b.tint = shaded(cap, 0.85f);
	b.loft({ flat(grown(planOf(cover), -0.6f), 17.2f), flat(planOf(cover), 17.6f), flat(planOf(cover), 20.2f), flat(grown(planOf(cover), -0.9f), 20.2f), flat(grown(planOf(cover), -0.9f), 19.5f) }, true, false);
	b.tint = roof;
	++b.shape;
	b.face(flat(grown(planOf(cover), -0.9f), 19.5f));
	b.tint = { 0.45f, 0.13f, 0.08f, 0.8f, 0.0f, Plaster };
	b.loft({ flat(grown(planOf(cover), 0.15f), 18.3f), flat(grown(planOf(cover), 0.15f), 19.4f) }, true, true);
	b.tint = kGreyCase;
	b.box(9.6f, 10.6f, -39.4f, -21.2f, 19.5f, 20.0f, 0.1f);
	for (float x : { 0.0f, 20.0f })
	{
		b.tint = { 0.70f, 0.70f, 0.64f, 0.35f };
		b.box(x - 4.0f, x + 4.0f, -31.4f, -29.6f, 16.9f, 17.4f);
		shining(b, tube, [&] { b.box(x - 3.9f, x + 3.9f, -31.3f, -29.7f, 16.8f, 16.9f); });
	}
	for (float x : { -1.0f, 21.6f })
	{
		b.tint = { 0.50f, 0.49f, 0.45f, 0.7f, 0.1f, Smooth };
		for (float y : { -31.8f, -30.2f })
			truss(b, { x - 0.8f, y, 0.4f }, { x - 0.8f, y, 17.2f }, { 1.6f, 0.0f, 0.0f }, 6, 0.2f);
	}
	// Two pumps on their kerbs, hoses at their sides.
	for (float x : { 2.6f, 26.0f })
	{
		b.tint = { 0.58f, 0.565f, 0.51f, 0.92f, 0.0f, Concrete };
		b.plate(rect(x - 7.4f, x + 5.4f, -34.0f, -28.0f), -0.3f, 0.8f, 0.25f);
		b.tint = rusty;
		b.box(x - 1.7f, x + 1.7f, -32.4f, -29.6f, 0.7f, 8.6f, 0.2f);
		b.tint = shaded(rusty, 0.6f);
		b.box(x - 1.9f, x + 1.9f, -32.6f, -29.4f, 8.4f, 9.3f, 0.2f);
		for (float s : { -1.0f, 1.0f })
		{
			const V3 right = { -s, 0.0f, 0.0f }, out = { 0.0f, s, 0.0f }, o = { x, -31.0f + s * 1.4f, 0.0f };
			b.tint = { 0.68f, 0.65f, 0.55f, 0.7f, 0.0f, Plaster };
			b.plaque(o + kUp * 6.8f, right, kUp, 2.5f, 1.8f, 0.15f);
			b.tint = kBore;
			b.plaque(o + kUp * 7.1f + out * 0.14f, right, kUp, 1.9f, 0.7f, 0.06f);
			b.tint = { 0.62f, 0.58f, 0.46f, 0.8f, 0.0f, Plaster };
			script(b, o + kUp * 3.6f + out * 0.05f, right, 2.4f, 0.9f, 5u, 3);
			shining(b, tube, [&] { sheet(b, o + kUp * 6.3f + out * 0.18f, right, kUp, 2.2f, 0.7f); });
			b.tint = kRubber;
			const V3 h = { x + s * 1.75f, -31.0f, 0.0f };
			const V3 way[5] = { h + kUp * 6.4f, h + V3{ s * 0.7f, 0.5f, 4.6f }, h + V3{ s * 0.9f, 0.7f, 2.4f }, h + V3{ s * 0.7f, -0.3f, 1.9f }, h + V3{ s * 0.3f, -0.8f, 5.2f } };
			for (int i = 0; i < 4; ++i)
				b.rod(way[i], way[i + 1], 0.17f, 5);
			b.tint = kSteel;
			b.box(h.x - 0.25f, h.x + 0.25f, h.y - 1.3f, h.y - 0.5f, 5.0f, 6.2f);
		}
	}
	// Barrels, tyres, a crate by the wall.
	drum(b, { -20.4f, 17.2f, 0.0f }, { 0.35f, 0.15f, 0.09f, 0.75f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.6f });
	drum(b, { -16.8f, 17.6f, 0.0f }, { 0.18f, 0.27f, 0.30f, 0.75f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f });
	crate(b, { 11.4f, -11.4f, 0.0f }, 3.2f, 2.8f, 2.6f, 9.0f);
	b.tint = kRubber;
	for (int i = 0; i < 3; ++i)
		b.turned({ 17.0f, -11.8f, 1.1f * static_cast<float>(i) }, { 17.0f, -11.8f, 1.1f * static_cast<float>(i + 1) }, { { 0.0f, 1.0f }, { 0.05f, 1.6f }, { 0.25f, 1.9f }, { 0.75f, 1.9f }, { 0.95f, 1.6f }, { 1.0f, 1.0f } }, 12);
	// On the roofs.
	fans(b, { 0.0f, 2.0f, 20.3f }, kOnBack, 2, 4.6f, 3.2f, kGreyCase);
	fans(b, { 12.0f, 13.0f, 17.3f }, kFore, 1, 6.4f, 3.4f, kGreyCase);
	duct(b, { -0.6f, -4.0f, 20.3f }, { -8.6f, -4.0f, 20.3f }, 2.6f, 2.0f, kGreyCase);
	duct(b, { 15.4f, 8.0f, 17.3f }, { 15.4f, 0.0f, 17.3f }, 2.6f, 2.0f, kGreyCase);
	whirler(b, { -14.3f, 1.8f, 20.3f }, 2.5f, "SPIN VENT01", "SPIN01");
	rooflight(b, -16.0f, -11.0f, 20.3f, 5.0f, 5.0f, 2.0f);
	vent(b, 33.0f, 6.0f, 15.4f, 1.2f, 2.4f);
	aerial(b, { 4.0f, 11.6f, 20.3f }, 5.6f);

	teamBand(b, planOf(main), 17.4f, 1.6f, 0.9f);
	sandbags(b, { 45.4f, -3.0f, 0.0f }, { 45.4f, 11.0f, 0.0f });
	sandbags(b, { -28.0f, -16.0f, 0.0f }, { -28.0f, 10.0f, 0.0f });
	sandbags(b, { -22.0f, 12.6f, 20.4f }, { 5.0f, 12.6f, 20.4f }, 2);
	coils(b, { { -8.0f, -39.4f, 20.2f }, { 29.0f, -39.4f, 20.2f } }, 2.4f);
	flagOfTheirs(b, { 9.1f, -30.8f, 19.6f });
}

// The ministry of the old days: four corner towers with quoins and carved shields, a high square hall between low wings.
void grandMinistry(Builder &b)
{
	begin(b);
	b.gives(30.0f, 70.0f, 19.0f);
	b.gives(-28.0f, -62.0f, 20.0f);
	b.gives(22.0f, -8.0f, 18.0f);
	const Tint wall = { 0.52f, 0.485f, 0.425f, 0.9f, 0.0f, Brick, 0.40f, 0.37f, 0.32f }, stone = { 0.58f, 0.56f, 0.515f, 0.88f, 0.0f, Plaster }, foot = { 0.34f, 0.28f, 0.215f, 0.92f, 0.0f, Brick, 0.24f, 0.20f, 0.155f }, roof = { 0.235f, 0.215f, 0.17f, 0.95f, 0.0f, Earth }, carved = { 0.23f, 0.215f, 0.18f, 0.8f, 0.0f, Plaster }, pale = { 0.58f, 0.575f, 0.55f, 0.8f, 0.0f, Plaster }, glass = { 0.13f, 0.16f, 0.20f, 0.12f }, oak = { 0.31f, 0.13f, 0.08f, 0.75f, 0.0f, Wood }, teal = { 0.20f, 0.29f, 0.32f, 0.95f, 0.0f, Plaster };
	const float hall[4] = { -25.0f, 25.0f, -25.2f, 25.2f };
	blockOf(b, hall, 20.0f, 61.4f, wall, roof, stone, 1.6f, 1.6f);
	ledge(b, planOf(hall), 57.6f, 1.6f, 1.1f, stone);
	ledge(b, planOf(hall), 49.4f, 1.2f, 0.8f, stone);
	const Pane slot = { 1.9f, 4.0f, 0, 0, carved, kDarkPane, 0.0f };
	for (int i = 0; i < 4; ++i)
	{
		const WallSide s = sideOf(static_cast<Facing>(i), hall);
		Spots at;
		for (int k = 0; k < 8; ++k)
			at.push_back({ s.width * (0.5f + 0.112f * (static_cast<float>(k) - 3.5f)), 54.0f });
		glaze(b, s, at, slot, i & 1 ? 0x24u : 0x92u);
	}
	quoins(b, hall, 30.0f, 57.0f, stone);
	// Bays along both long sides, two deep, with flat roofs.
	const Pane sash = { 4.6f, 7.4f, 1, 1, pale, glass, 0.6f };
	for (float x : { -1.0f, 1.0f })
	{
		const float bays[2][4] = { { x > 0.0f ? 20.0f : -26.5f, x > 0.0f ? 26.5f : -20.0f, -47.5f, 47.5f }, { x > 0.0f ? 20.0f : -33.4f, x > 0.0f ? 33.4f : -20.0f, -23.6f, 23.6f } };
		blockOf(b, bays[0], -0.3f, 28.4f, wall, roof, stone, 1.0f, 1.0f);
		blockOf(b, bays[1], -0.3f, 26.2f, wall, roof, stone, 1.0f, 1.0f);
		for (const float (&bay)[4] : bays)
		{
			footing(b, planOf(bay), 11.6f, foot, 0.4f);
			ledge(b, planOf(bay), 11.8f, 1.1f, 0.8f, stone);
			ledge(b, planOf(bay), 23.4f, 1.0f, 0.7f, stone);
		}
		quoins(b, bays[1], 13.0f, 23.4f, stone, 0.9f, x > 0.0f ? 10u : 5u);
		quoins(b, bays[0], 13.0f, 23.4f, stone, 0.9f, x > 0.0f ? 10u : 5u);
		const WallSide outer = sideOf(x > 0.0f ? Front : Back, bays[1]), wide = sideOf(x > 0.0f ? Front : Back, bays[0]), above = sideOf(x > 0.0f ? Front : Back, hall);
		dressed(b, outer, grid({ 6.4f, 15.0f, 23.6f, 32.2f, 40.8f }, { 18.0f }), sash, stone, 2, x > 0.0f ? 0x0au : 0x11u, 0x04u);
		dressed(b, wide, grid({ 5.0f, 12.0f, 19.0f, 76.0f, 83.0f, 90.0f }, { 18.0f }), sash, stone, 2, x > 0.0f ? 0x21u : 0x0cu);
		dressed(b, above, grid({ 7.0f, 16.0f, 25.2f, 34.4f, 43.4f }, { 37.0f }), sash, stone, 2, x > 0.0f ? 0x14u : 0x0au);
		nailed(b, outer, { { 40.8f, 18.0f } }, 4.6f, 7.4f, x > 0.0f ? 1u : 0u);
		// In the brown foot small doors and gratings.
		door(b, outer.at(23.6f, 0.0f, 0.4f), outer.right, 5.0f, 9.6f, oak);
		for (float a : { 6.0f, 14.0f, 33.0f, 41.0f })
			b.louvre(outer.at(a, 5.0f, 0.4f), outer.right, kUp, 4.0f, 2.6f, 3, 0.35f);
		for (float a : { 10.0f, 85.0f })
			b.louvre(wide.at(a, 5.0f, 0.4f), wide.right, kUp, 4.0f, 2.6f, 3, 0.35f);
		downpipe(b, outer, 1.4f, 0.6f, 24.0f);
		aircons(b, wide, { { 8.5f, 25.4f } });
	}
	for (float y : { -1.0f, 1.0f })
	{
		// A wing with a low roof of two slopes, from the hall to the end.
		const float wing[4] = { -20.8f, 20.8f, y > 0.0f ? 24.0f : -64.4f, y > 0.0f ? 64.4f : -24.0f };
		b.tint = wall;
		b.loft({ flat(planOf(wing), -0.3f), flat(planOf(wing), 40.2f) }, false, false);
		footing(b, planOf(wing), 11.6f, foot, 0.4f);
		const float eave[4] = { -21.8f, 21.8f, wing[2], wing[3] };
		gabled(b, eave, 39.6f, 3.6f, false, roof, wall, 0.2f, 0.8f);
		b.tint = stone;
		for (float x : { -21.4f, 21.4f })
			b.box(x - 0.8f, x + 0.8f, wing[2], wing[3], 39.6f, 41.0f, 0.15f);
		// The end: doors under an awning, windows, a row of twin arches, a carved band.
		const float face[4] = { -23.4f, 23.4f, y > 0.0f ? 64.0f : -75.2f, y > 0.0f ? 75.2f : -64.0f };
		blockOf(b, face, -0.3f, 47.8f, wall, roof, stone, 1.6f, 1.4f);
		ledge(b, planOf(face), 41.8f, 1.8f, 1.0f, stone);
		ledge(b, planOf(face), 24.6f, 1.0f, 0.7f, stone);
		const WallSide s = sideOf(y > 0.0f ? Left : Right, face);
		b.tint = foot;
		b.plaque(s.at(23.4f, 5.6f), s.right, kUp, 46.0f, 12.0f, 0.35f);
		const float doors[4] = { 7.2f, 18.0f, 28.8f, 39.6f };
		for (float a : doors)
		{
			b.tint = stone;
			b.plaque(s.at(a, 0.3f, 0.3f), s.right, kUp, archOf(8.6f, 10.0f, 2.0f, 0.7f, 6), 0.5f);
			b.tint = oak;
			for (float e : { -2.0f, 2.0f })
				b.plaque(s.at(a + e, 4.4f, 0.76f), s.right, kUp, 3.8f, 8.0f, 0.3f, 0.1f);
			b.tint = kBore;
			b.plaque(s.at(a, 8.5f, 0.76f), s.right, kUp, 7.8f, 0.4f, 0.1f);
			b.tint = kPlainBrass;
			for (float e : { -0.5f, 0.5f })
				b.plaque(s.at(a + e, 4.4f, 1.04f), s.right, kUp, 0.3f, 1.6f, 0.35f);
			lit(b, s.at(a, 9.4f, 0.8f), s.right, kUp, 5.6f, 0.9f);
		}
		b.tint = { 0.50f, 0.48f, 0.43f, 0.9f, 0.0f, Concrete };
		for (int k = 0; k < 2; ++k)
		{
			const float reach = 5.0f - 2.0f * static_cast<float>(k), z = 0.5f * static_cast<float>(k + 1);
			b.block({ { s.at(1.4f, -0.3f), s.at(45.4f, -0.3f), s.at(45.4f, z), s.at(1.4f, z) }, { s.at(1.4f, -0.3f, reach), s.at(45.4f, -0.3f, reach), s.at(45.4f, z, reach), s.at(1.4f, z, reach) } });
		}
		canopy(b, s, 0.6f, 46.2f, sloping(14.0f, 3.0f, 4.6f), 12, teal, shaded(teal, 0.85f));
		dressed(b, s, grid({ 4.6f, 14.0f, 23.4f, 32.8f, 42.2f }, { 19.0f }), sash, stone, 2, y > 0.0f ? 0x0du : 0x12u, y > 0.0f ? 0x02u : 0x08u);
		Spots twins;
		for (float a : { 4.6f, 14.0f, 23.4f, 32.8f, 42.2f })
			for (float e : { -1.8f, 1.8f })
				twins.push_back({ a + e, 28.0f });
		arches(b, s, twins, { 2.7f, 5.6f, 1.35f, 1, 1, stone, glass, pale, 0.6f, true, false }, y > 0.0f ? 0x0ccu : 0x303u);
		b.tint = stone;
		dentils(b, s, 41.4f, 0.9f, 0.0f, 1.2f);
		placard(b, s.at(23.4f, 38.2f), s.right, { 30.0f, 3.2f, carved, stone, { 0.60f, 0.56f, 0.44f, 0.8f, 0.0f, Plaster }, y > 0.0f ? 88u : 21u, 14, Dead });
		// The towers at its corners.
		for (float x : { -1.0f, 1.0f })
		{
			const float tower[4] = { x > 0.0f ? 23.0f : -37.0f, x > 0.0f ? 37.0f : -23.0f, y > 0.0f ? 64.3f : -78.2f, y > 0.0f ? 78.2f : -64.3f };
			blockOf(b, tower, -0.3f, 49.4f, wall, roof, stone, 1.4f, 1.4f);
			footing(b, planOf(tower), 12.0f, foot, 0.3f);
			ledge(b, planOf(tower), 45.4f, 1.6f, 1.0f, stone);
			ledge(b, planOf(tower), 12.2f, 1.0f, 0.6f, stone);
			quoins(b, tower, 13.6f, 45.2f, stone, 1.05f);
			const WallSide outward[2] = { sideOf(x > 0.0f ? Front : Back, tower), s.out().y > 0.0f ? sideOf(Left, tower) : sideOf(Right, tower) };
			for (const WallSide &t : outward)
			{
				// A shield hung with ribbons, a wheel of rays above.
				const float m = t.width * 0.5f;
				b.tint = carved;
				b.plaque(t.at(m, 37.4f), t.right, kUp, { { 0.0f, -3.6f }, { 2.2f, -1.6f }, { 2.4f, 2.0f }, { 0.0f, 2.8f }, { -2.4f, 2.0f }, { -2.2f, -1.6f } }, 0.6f, 0.2f);
				b.plaque(t.at(m, 42.0f), t.right, kUp, around(0.0f, 0.0f, 1.5f, 8), 0.6f, 0.2f);
				for (float e : { -1.0f, 1.0f })
				{
					Line ribbon = { { e * 2.2f, 1.6f }, { e * 3.8f, -0.4f }, { e * 3.0f, -4.8f }, { e * 2.2f, -3.4f }, { e * 2.7f, -0.6f } };
					if (e > 0.0f)
						std::reverse(ribbon.begin(), ribbon.end());
					b.plaque(t.at(m, 37.4f), t.right, kUp, ribbon, 0.4f);
				}
				b.tint = stone;
				b.plaque(t.at(m, 37.6f, 0.56f), t.right, kUp, { { 0.0f, -1.9f }, { 1.3f, 0.0f }, { 0.0f, 1.9f }, { -1.3f, 0.0f } }, 0.25f);
				glaze(b, t, { { m, 21.0f } }, { 2.6f, 6.0f, 0, 1, stone, glass, 0.6f }, x * y > 0.0f ? 1u : 0u);
			}
		}
		sandbags(b, { -20.0f, y * 84.0f, 0.0f }, { -4.0f, y * 84.0f, 0.0f });
		sandbags(b, { 4.0f, y * 84.0f, 0.0f }, { 20.0f, y * 84.0f, 0.0f });
		coils(b, { { -21.0f, y * 74.0f, 48.0f }, { 21.0f, y * 74.0f, 48.0f } }, 3.2f);
		sandbags(b, { 38.0f, y * 30.0f - 12.0f, 0.0f }, { 38.0f, y * 30.0f + 12.0f, 0.0f });
		sandbags(b, { -38.0f, y * 30.0f - 12.0f, 0.0f }, { -38.0f, y * 30.0f + 12.0f, 0.0f });
	}
	// On the high roof.
	plant(b, { -20.0f, 4.0f, 59.8f }, kFore, 5.0f);
	plant(b, { -10.0f, -10.0f, 59.8f }, kOnBack, 5.0f);
	b.tint = wall;
	b.box(6.0f, 16.0f, 8.0f, 18.0f, 59.6f, 67.0f, 0.1f);
	b.tint = stone;
	b.box(5.4f, 16.6f, 7.4f, 18.6f, 66.8f, 67.8f, 0.2f);
	door(b, { 6.0f, 13.0f, 60.0f }, kOnBack, 3.6f, 6.0f, oak);
	vent(b, 14.0f, -12.0f, 59.9f, 1.8f, 3.6f);
	vent(b, 6.0f, -18.0f, 59.9f, 1.8f, 3.6f);
	aerial(b, { 19.0f, 0.0f, 59.8f }, 8.0f);
	rooflight(b, 0.0f, 46.0f, 43.4f, 7.0f, 7.0f, 3.0f);
	rooflight(b, 0.0f, -46.0f, 43.4f, 7.0f, 7.0f, 3.0f);

	teamBand(b, planOf(hall), 45.2f, 2.6f, 0.9f);
	coils(b, { { 24.0f, -24.0f, 61.6f }, { 24.0f, 24.0f, 61.6f } }, 3.2f);
	coils(b, { { -24.0f, -24.0f, 61.6f }, { -24.0f, 24.0f, 61.6f } }, 3.2f);
	flagOfTheirs(b, { -0.5f, -9.5f, 59.8f });
}

// The ministry of many windows: rough grey stone with white quoins, towers at the corners, three rows of tall blue panes.
void windowMinistry(Builder &b)
{
	begin(b);
	b.gives(44.0f, 68.0f, 19.0f);
	b.gives(-42.0f, -60.0f, 20.0f);
	b.gives(-24.0f, 10.0f, 17.0f);
	const Tint wall = { 0.46f, 0.445f, 0.415f, 0.9f, 0.0f, Brick, 0.34f, 0.325f, 0.30f }, stone = { 0.58f, 0.57f, 0.54f, 0.88f, 0.0f, Plaster }, brownish = { 0.39f, 0.345f, 0.285f, 0.92f, 0.0f, Brick, 0.28f, 0.25f, 0.21f }, roof = { 0.33f, 0.345f, 0.345f, 0.95f, 0.0f, Deck }, frame = { 0.36f, 0.37f, 0.37f, 0.8f, 0.0f, Plaster }, blue = { 0.10f, 0.16f, 0.21f, 0.10f }, wine = { 0.20f, 0.105f, 0.085f, 0.95f, 0.0f, Plaster }, oak = { 0.20f, 0.125f, 0.085f, 0.8f, 0.0f, Wood };
	const float hall[4] = { -26.2f, 26.2f, -27.6f, 27.6f };
	const Pane tall = { 2.5f, 8.6f, 0, 1, frame, blue, 0.0f };
	auto floors = [&](const float box[4], float top) { // two ledges, a cornice with blocks under it
		ledge(b, planOf(box), 13.7f, 1.2f, 0.8f, stone);
		ledge(b, planOf(box), 27.2f, 1.2f, 0.8f, stone);
		{
			ledge(b, planOf(box), top, 1.6f, 1.2f, stone);
		}
		b.tint = { 0.34f, 0.32f, 0.285f, 0.92f, 0.0f, Stone, 0.23f, 0.215f, 0.19f };
		b.loft({ flat(grown(planOf(box), 0.5f), -0.3f), flat(grown(planOf(box), 0.5f), 2.0f), flat(planOf(box), 2.4f) }, false, false);
	};
	auto windows = [&](const WallSide &s, const std::vector<float> &across, uint32_t lamps, uint32_t blinds) {
		glaze(b, s, grid(across, { 34.4f, 21.0f, 7.8f }), tall, lamps, blinds, { 0.40f, 0.42f, 0.42f, 0.85f, 0.0f, Plaster });
	};
	// The hall in the middle, its lower walls blank and brown, small slots under the roof.
	blockOf(b, hall, -0.3f, 52.2f, wall, roof, stone, 1.6f, 1.6f);
	floors(hall, 47.8f);
	quoins(b, hall, 42.6f, 47.6f, stone, 1.2f);
	for (int i = 0; i < 4; ++i)
	{
		const WallSide s = sideOf(static_cast<Facing>(i), hall);
		Spots at;
		for (int k = 0; k < 8; ++k)
			at.push_back({ s.width * (0.5f + 0.11f * (static_cast<float>(k) - 3.5f)), 45.0f });
		glaze(b, s, at, { 1.9f, 3.6f, 0, 0, frame, kDarkPane, 0.0f }, i & 1 ? 0x42u : 0x18u);
	}
	for (int i : { static_cast<int>(Front), static_cast<int>(Back) })
	{
		const WallSide s = sideOf(static_cast<Facing>(i), hall);
		b.tint = brownish;
		b.plaque(s.at(27.6f, 6.8f), s.right, kUp, 55.0f, 13.8f, 0.3f);
		std::vector<float> across;
		for (int k = 0; k < 9; ++k)
			across.push_back(5.2f + 5.6f * static_cast<float>(k));
		glaze(b, s, grid(across, { 34.4f, 21.0f }), tall, i == Front ? 0x8a4c21u : 0x4186d2u, i == Front ? 0x100810u : 0x020400u, { 0.40f, 0.42f, 0.42f, 0.85f, 0.0f, Plaster });
		door(b, s.at(27.6f, 0.0f, 0.3f), s.right, 5.4f, 9.6f, oak);
		b.tint = stone;
		b.plaque(s.at(27.6f, 11.4f, 0.3f), s.right, kUp, 8.6f, 1.0f, 2.4f, 0.2f);
		lit(b, s.at(27.6f, 10.6f, 1.4f), s.right, kUp, 2.0f, 0.5f);
		for (float a : { 10.0f, 18.0f, 37.0f, 45.0f })
			b.louvre(s.at(a, 5.4f, 0.3f), s.right, kUp, 4.4f, 2.8f, 3, 0.4f);
		downpipe(b, s, 2.0f, 2.4f, 44.0f);
	}
	for (float y : { -1.0f, 1.0f })
	{
		auto placed = [&](float x0, float x1, float y0, float y1, float out[4]) { out[0] = x0; out[1] = x1; out[2] = y > 0.0f ? y0 : -y1; out[3] = y > 0.0f ? y1 : -y0; };
		float wing[4], bay[4];
		placed(-36.6f, 36.6f, 27.3f, 66.4f, wing);
		placed(-10.6f, 10.6f, 60.0f, 81.4f, bay);
		blockOf(b, wing, -0.3f, 43.2f, wall, roof, stone, 1.6f, 1.6f);
		blockOf(b, bay, -0.3f, 43.0f, wall, roof, stone, 1.4f, 1.4f);
		floors(wing, 38.8f);
		floors(bay, 38.8f);
		quoins(b, wing, 2.6f, 38.6f, stone, 1.4f);
		quoins(b, bay, 2.6f, 38.6f, stone, 1.4f, y > 0.0f ? 12u : 3u);
		const Facing end = y > 0.0f ? Left : Right;
		windows(sideOf(end, wing), { 17.2f, 21.6f, 51.6f, 56.0f }, y > 0.0f ? 0x4a2u : 0x915u, 0x040u);
		windows(sideOf(end, bay), { 5.0f, 10.6f, 16.2f }, y > 0.0f ? 0x05au : 0x02du, 0x001u);
		windows(sideOf(Front, wing), { 6.0f, 11.6f, 26.4f }, y > 0.0f ? 0x1251u : 0x0a86u, 0x0008u);
		windows(sideOf(Back, wing), { 12.6f, 27.4f, 33.0f }, y > 0.0f ? 0x0c22u : 0x2491u, 0x0100u);
		for (int i : { static_cast<int>(Front), static_cast<int>(Back) })
		{
			windows(sideOf(static_cast<Facing>(i), bay), { 5.0f, 9.4f }, i == Front ? 0x09u : 0x12u, 0u);
			const WallSide s = sideOf(static_cast<Facing>(i), wing);
			door(b, s.at(19.0f, 0.0f, 0.3f), s.right, 4.4f, 9.0f, oak);
			b.tint = stone;
			b.plaque(s.at(19.0f, 11.0f), s.right, kUp, 6.8f, 0.9f, 1.6f, 0.15f);
		}
		// The entrance at the end: steps, a dark door between two lamps, a steep red awning.
		const WallSide s = sideOf(end, bay);
		b.tint = kBore;
		b.plaque(s.at(10.6f, 5.4f, 0.4f), s.right, kUp, 6.8f, 10.6f, 0.7f);
		b.tint = oak;
		for (float e : { -1.6f, 1.6f })
			b.plaque(s.at(10.6f + e, 4.8f, 1.06f), s.right, kUp, 3.0f, 9.0f, 0.3f, 0.12f);
		b.tint = kPlainBrass;
		for (float e : { -0.4f, 0.4f })
			b.plaque(s.at(10.6f + e, 4.8f, 1.34f), s.right, kUp, 0.3f, 1.6f, 0.35f);
		b.tint = { 0.50f, 0.48f, 0.43f, 0.9f, 0.0f, Concrete };
		b.block({ { s.at(4.6f, -0.3f), s.at(16.6f, -0.3f), s.at(16.6f, 0.6f), s.at(4.6f, 0.6f) }, { s.at(4.6f, -0.3f, 5.0f), s.at(16.6f, -0.3f, 5.0f), s.at(16.6f, 0.6f, 5.0f), s.at(4.6f, 0.6f, 5.0f) } });
		WallSide proud = s;
		proud.from = s.at(0.0f, 0.0f, 0.8f);
		canopy(b, proud, -1.4f, 22.6f, sloping(14.4f, 3.6f, 4.4f), 6, wine, shaded(wine, 0.86f));
		for (float a : { 5.6f, 15.6f })
			lit(b, s.at(a, 9.8f, 0.9f), s.right, kUp, 0.9f, 1.4f);
		placard(b, s.at(10.6f, 40.8f, -0.4f), s.right, { 15.0f, 3.0f, { 0.17f, 0.165f, 0.155f, 0.8f, 0.0f, Plaster }, stone, { 0.60f, 0.56f, 0.44f, 0.8f, 0.0f, Plaster }, y > 0.0f ? 31u : 62u, 9, Dead });
		// The corner towers.
		for (float x : { -1.0f, 1.0f })
		{
			float tower[4];
			placed(x > 0.0f ? 36.9f : -51.0f, x > 0.0f ? 51.0f : -36.9f, 54.8f, 81.2f, tower);
			blockOf(b, tower, -0.3f, 43.0f, wall, roof, stone, 1.4f, 1.4f);
			floors(tower, 38.8f);
			quoins(b, tower, 2.6f, 38.6f, stone, 1.4f);
			const uint32_t some = x * y > 0.0f ? 0x0c5u : 0x11au;
			windows(sideOf(end, tower), { 5.0f, 9.2f }, some & 0x3fu, 0u);
			windows(sideOf(y > 0.0f ? Right : Left, tower), { 5.0f, 9.2f }, some >> 3, 0x02u);
			windows(sideOf(x > 0.0f ? Front : Back, tower), { 6.4f, 13.2f, 20.0f }, some, 0x020u);
			windows(sideOf(x > 0.0f ? Back : Front, tower), { y * x > 0.0f ? 6.4f : 15.6f, y * x > 0.0f ? 10.8f : 20.0f }, some >> 2, 0u);
			vent(b, tower[0] + 7.0f, (tower[2] + tower[3]) * 0.5f, 41.8f, 1.8f, 3.6f);
		}
		plant(b, { -8.0f, y * 45.0f, 41.7f }, kFore, 5.0f);
		rooflight(b, 22.0f, y * 48.0f, 41.7f, 7.0f, 7.0f, 3.0f);
		rooflight(b, -24.0f, y * 48.0f, 41.7f, 7.0f, 7.0f, 3.0f);
		for (float x : { -1.0f, 1.0f })
		{
			sandbags(b, { x * 24.0f - 8.0f, y * 71.0f, 0.0f }, { x * 24.0f + 8.0f, y * 71.0f, 0.0f });
			sandbags(b, { x * 41.0f, y * 41.0f - 8.0f, 0.0f }, { x * 41.0f, y * 41.0f + 8.0f, 0.0f });
			coils(b, { { x * 35.0f, y * 30.0f, 43.4f }, { x * 35.0f, y * 54.0f, 43.4f } }, 3.2f);
		}
		teamBand(b, planOf(wing), 29.6f, 1.3f, 0.7f);
	}
	plant(b, { -10.0f, 0.0f, 50.7f }, kFore, 5.6f);
	plant(b, { 6.0f, 12.0f, 50.7f }, kLeft, 5.6f);
	vent(b, 16.0f, -12.0f, 50.7f, 2.0f, 4.0f);
	rooflight(b, -14.0f, -16.0f, 50.6f, 8.0f, 8.0f, 3.2f);
	aerial(b, { 20.0f, 20.0f, 50.6f }, 8.0f);
	saucer(b, { -20.0f, 20.0f, 54.0f }, { -0.7f, 0.7f, 0.0f }, 2.8f);

	teamBand(b, planOf(hall), 40.8f, 1.8f, 0.8f);
	coils(b, { { 25.0f, -25.0f, 52.4f }, { 25.0f, 25.0f, 52.4f } }, 3.2f);
	coils(b, { { -25.0f, -25.0f, 52.4f }, { -25.0f, 25.0f, 52.4f } }, 3.2f);
	flagOfTheirs(b, { 22.0f, -29.0f, 42.3f });
}

// The palace hotel: two long wings and a cross-piece of white stone under ribbed metal roofs, a portico with a gable and wide steps.
void palace(Builder &b)
{
	begin(b);
	b.gives(70.0f, 60.0f, 24.0f);
	b.gives(-66.0f, -20.0f, 24.0f);
	b.gives(14.0f, -62.0f, 18.0f);
	const Tint wall = { 0.69f, 0.675f, 0.62f, 0.9f, 0.0f, Plaster }, white = { 0.76f, 0.75f, 0.70f, 0.85f, 0.0f, Plaster }, base = { 0.55f, 0.53f, 0.47f, 0.9f, 0.0f, Concrete }, metal = { 0.44f, 0.445f, 0.40f, 0.7f, 0.1f, Plaster }, flatRoof = { 0.235f, 0.24f, 0.235f, 0.95f, 0.0f, Deck }, lilac = { 0.215f, 0.205f, 0.26f, 0.12f }, frame = { 0.62f, 0.605f, 0.56f, 0.8f, 0.0f, Plaster }, oak = { 0.17f, 0.11f, 0.075f, 0.8f, 0.0f, Wood };
	const float wings[2][4] = { { 33.0f, 75.0f, -45.0f, 85.0f }, { -72.0f, -30.0f, -45.0f, 85.0f } }, cross[4] = { -32.0f, 35.0f, -45.0f, -13.0f };
	auto storeys = [&](const float box[4]) {
		b.tint = wall;
		b.loft({ flat(planOf(box), 8.0f), flat(planOf(box), 31.4f) }, false, false);
		b.tint = base; // heavy blocks below, a dark joint between two courses
		b.loft({ flat(grown(planOf(box), 0.8f), -0.3f), flat(grown(planOf(box), 0.8f), 8.7f) }, false, false);
		{
			b.tint = shaded(base, 0.45f);
			for (float z : { 2.8f, 5.8f })
				b.loft({ flat(grown(planOf(box), 0.85f), z), flat(grown(planOf(box), 0.85f), z + 0.3f) }, false, false);
		}
		ledge(b, planOf(box), 8.6f, 1.0f, 1.2f, white);
		{
			ledge(b, planOf(box), 21.6f, 0.9f, 0.7f, white);
		}
		ledge(b, planOf(box), 29.8f, 2.4f, 1.6f, white);
	};
	const Pane lower = { 3.2f, 6.0f, 1, 1, frame, lilac, 0.0f }, upper = { 3.2f, 4.6f, 1, 1, frame, lilac, 0.0f }, cellar = { 2.6f, 1.6f, 0, 0, frame, kDarkPane, 0.0f };
	auto rows = [&](const WallSide &s, const std::vector<float> &across, uint32_t lamps, uint32_t blinds) {
		dressed(b, s, grid(across, { 15.0f }), lower, white, 1, lamps, blinds);
		dressed(b, s, grid(across, { 26.2f }), upper, white, 0, lamps >> 3, blinds << 2);
	};
	auto spaced = [](float from, float to, int n) { std::vector<float> a; for (int i = 0; i < n; ++i) a.push_back(from + (to - from) * static_cast<float>(i) / static_cast<float>(n - 1)); return a; };
	storeys(cross);
	for (const float (&wing)[4] : wings)
		storeys(wing);
	// The roofs: metal in long sheets, a rib at every seam.
	auto roofed = [&](const float eave[4], const float top[4], bool alongX) {
		hipped(b, eave, top, 32.0f, 8.6f, metal, 0.6f, true);
		const float from = alongX ? eave[0] : eave[2], to = alongX ? eave[1] : eave[3];
		const int n = static_cast<int>((to - from) / 4.4f);
		for (float s : { -1.0f, 1.0f })
		{
			const float edge = alongX ? (s > 0.0f ? eave[3] : eave[2]) : (s > 0.0f ? eave[1] : eave[0]), ridge = alongX ? top[2] : top[0];
			b.tint = shaded(metal, 0.72f);
			const V3 p = alongX ? V3{ 0.0f, edge, 32.8f } : V3{ edge, 0.0f, 32.8f }, q = alongX ? V3{ 0.0f, ridge, 40.8f } : V3{ ridge, 0.0f, 40.8f };
			std::vector<Stamp> ribs[2];
			for (int i = 1; i < n; ++i)
			{
				const float a = from + (to - from) * static_cast<float>(i) / static_cast<float>(n);
				if (a > (alongX ? top[0] : top[2]) && a < (alongX ? top[1] : top[3]))
					ribs[i & 1].push_back({ b.part, b.turnedTo(alongX ? V3{ a, 0.0f, 0.0f } : V3{ 0.0f, a, 0.0f }) });
			}
			b.stamps = ribs[0];
			stick(b, p, q, 0.3f);
			b.stamps = ribs[1];
			stick(b, p, q, 0.3f);
			b.use(metal);
		}
	};
	const float crossEave[4] = { -52.0f, 54.0f, -46.4f, -11.6f }, crossTop[4] = { -51.0f, 54.0f, -29.0f, -28.98f };
	roofed(crossEave, crossTop, true);
	for (const float (&wing)[4] : wings)
	{
		const float m = (wing[0] + wing[1]) * 0.5f, eave[4] = { wing[0] - 1.4f, wing[1] + 1.4f, wing[2] - 1.4f, wing[3] + 1.0f }, top[4] = { m, m + 0.02f, -26.0f, wing[3] + 1.0f };
		roofed(eave, top, false);
		b.tint = white; // the gable at the far end, a round window in it
		b.plaque({ m, wing[3] + 1.0f, 32.2f }, kAft, kUp, { { -22.4f, 0.0f }, { 22.4f, 0.0f }, { 22.4f, 1.0f }, { 0.0f, 9.4f }, { -22.4f, 1.0f } }, 0.6f);
		b.tint = shaded(wall, 0.85f);
		b.plaque({ m, wing[3] + 1.5f, 32.2f }, kAft, kUp, { { -17.0f, 1.0f }, { 17.0f, 1.0f }, { 0.0f, 7.6f } }, 0.16f);
		b.tint = white;
		b.plaque({ m, wing[3] + 1.6f, 35.4f }, kAft, kUp, around(0.0f, 0.0f, 1.9f, 10), 0.4f);
		b.tint = lilac;
		b.plaque({ m, wing[3] + 1.9f, 35.4f }, kAft, kUp, around(0.0f, 0.0f, 1.3f, 10), 0.16f);
		const bool right = wing[0] > 0.0f;
		const WallSide outer = sideOf(right ? Front : Back, wing), inner = sideOf(right ? Back : Front, wing), end = sideOf(Left, wing), rear = sideOf(Right, wing);
		auto a = [&](float y) { return right ? y + 45.0f : 85.0f - y; };
		std::vector<float> across;
		for (float y : { -39.0f, -31.0f, -20.0f, -12.0f, -3.6f, 4.6f, 14.6f, 23.0f, 31.4f, 40.0f, 50.6f, 58.8f, 67.2f, 75.6f })
			across.push_back(a(y));
		rows(outer, across, right ? 0x2a94u : 0x1529u, right ? 0x0102u : 0x0840u);
		glaze(b, outer, grid({ a(-35.0f), a(18.8f), a(27.2f), a(35.6f) }, { 5.0f }), cellar, 0x2u);
		across.clear();
		for (float y : { -5.6f, 3.6f, 12.8f, 22.0f, 31.2f, 40.4f, 49.6f, 58.8f, 68.0f, 77.2f })
			across.push_back(right ? 85.0f - y : y + 45.0f);
		rows(inner, across, right ? 0x0d2u : 0x329u, 0x010u);
		rows(end, spaced(5.0f, 37.0f, 5), right ? 0x12u : 0x09u, right ? 0x4u : 0u);
		rows(rear, spaced(5.0f, 37.0f, 5), right ? 0x05u : 0x14u, 0u);
		for (const WallSide *s : { &end, &inner })
			door(b, s->at(s == &end ? (right ? 33.0f : 9.0f) : (right ? 60.0f : 70.0f), 0.0f, 0.85f), s->right, 4.6f, 7.8f, oak);
		// Two porticos on the outer side, each on five slim columns.
		for (float y : { -7.8f, 63.0f })
		{
			const float s = right ? 1.0f : -1.0f, x0 = right ? 75.0f : -72.0f, x1 = right ? 89.0f : -89.0f;
			const float slab[4] = { std::min(x0 - s * 6.0f, x1), std::max(x0 - s * 6.0f, x1), y - 16.8f, y + 16.8f };
			blockOf(b, slab, 32.6f, 42.8f, white, flatRoof, white, 1.6f, 2.2f);
			b.tint = shaded(white, 0.7f);
			++b.shape;
			b.face({ { slab[0], slab[3], 32.6f }, { slab[1], slab[3], 32.6f }, { slab[1], slab[2], 32.6f }, { slab[0], slab[2], 32.6f } });
			ledge(b, planOf(slab), 38.6f, 1.4f, 1.0f, white);
			b.tint = base;
			for (int k = 0; k < 2; ++k)
			{
				const float in = 1.6f * static_cast<float>(k);
				b.box(std::min(x0, x1 + s * (0.5f - in)), std::max(x0, x1 + s * (0.5f - in)), y - 17.4f + in, y + 17.4f - in, 0.9f * static_cast<float>(k) - 0.3f, 0.9f * static_cast<float>(k + 1), 0.0f);
			}
			repeat(b, { 0.0f, 7.4f, 0.0f }, 5);
			b.tint = white;
			const V3 foot = { x1 - s * 2.4f, y - 14.8f, 1.8f };
			b.turned(foot, foot + kUp * 30.9f, { { 0.0f, 1.9f }, { 0.07f, 1.9f }, { 0.095f, 1.35f }, { 0.925f, 1.05f }, { 0.95f, 1.8f }, { 1.0f, 1.9f } }, 8, false);
			b.use(oak);
			door(b, outer.at(a(y), 1.8f, 0.85f), outer.right, 5.0f, 9.6f, oak);
			lit(b, { x0 + s * 7.0f, y, 32.5f }, kLeft, kFore, 8.0f, 2.0f);
			vent(b, x1 - s * 7.0f, y - 6.0f, 41.3f, 2.0f, 4.0f);
			fans(b, { x1 - s * 8.0f - 2.5f, y + 2.0f, 41.2f }, kFore, 1, 5.0f, 2.6f, kGreyCase);
		}
		vent(b, m + 9.0f, 30.0f, 37.0f, 1.8f, 3.6f);
	}
	const WallSide yard = sideOf(Left, cross);
	rows(yard, spaced(7.0f, 60.0f, 7), 0x35u, 0x08u);
	door(b, yard.at(33.5f, 0.0f, 0.85f), yard.right, 6.0f, 7.8f, oak);
	b.tint = white;
	b.plaque(yard.at(33.5f, 8.6f), yard.right, kUp, 9.6f, 1.0f, 2.6f, 0.2f);
	b.on("PORTICO"); // (a part of its own: they are large)
	// The great portico: a platform of five steps, columns before the doors, a flat roof behind a gable.
	b.tint = { 0.60f, 0.59f, 0.545f, 0.9f, 0.0f, Concrete };
	for (int k = 0; k < 5; ++k)
	{
		const float in = 1.9f * static_cast<float>(k), z = 0.85f * static_cast<float>(k);
		b.loft({ rectAt(-44.5f + in, 47.6f - in, -85.2f + in, -45.0f, k ? z : -0.3f), rectAt(-44.5f + in, 47.6f - in, -85.2f + in, -45.0f, z + 0.85f) }, false, true);
	}
	const float porch[4] = { -30.6f, 34.2f, -74.0f, -23.6f };
	blockOf(b, porch, 36.4f, 49.0f, white, flatRoof, white, 3.6f, 2.4f);
	b.tint = shaded(white, 0.7f);
	++b.shape;
	b.face({ { porch[0], porch[3], 36.4f }, { porch[1], porch[3], 36.4f }, { porch[1], porch[2], 36.4f }, { porch[0], porch[2], 36.4f } });
	ledge(b, planOf(porch), 38.8f, 1.2f, 0.7f, white);
	ledge(b, planOf(porch), 44.6f, 1.8f, 1.5f, white);
	b.tint = white;
	for (int i : { static_cast<int>(Front), static_cast<int>(Back), static_cast<int>(Right) })
		dentils(b, sideOf(static_cast<Facing>(i), porch), 43.8f, 1.3f, 0.0f, 1.0f);
	const V3 peak = { 1.8f, porch[2] - 0.4f, 46.4f };
	b.tint = white;
	b.plaque(peak + V3{ 0.0f, 3.4f, 0.0f }, kFore, kUp, { { -33.4f, 0.0f }, { 33.4f, 0.0f }, { 33.4f, 1.4f }, { 0.0f, 11.0f }, { -33.4f, 1.4f } }, 3.4f);
	b.tint = shaded(wall, 0.8f);
	b.plaque(peak, kFore, kUp, { { -26.0f, 1.2f }, { 26.0f, 1.2f }, { 0.0f, 8.8f } }, 0.16f);
	b.tint = white;
	for (float s : { -1.0f, 1.0f }) // its raking ledges
	{
		auto ring = [&](V3 p) { return Ring{ p + V3{ 0.0f, 3.6f, 0.0f }, p + V3{ 0.0f, -1.3f, 0.0f }, p + V3{ 0.0f, -1.3f, 1.3f }, p + V3{ 0.0f, 3.6f, 1.3f } }; };
		const Ring lowEnd = ring(peak + V3{ s * 34.4f, 0.0f, 0.9f }), highEnd = ring(peak + V3{ 0.0f, 0.0f, 10.8f });
		b.block(s > 0.0f ? std::vector<Ring>{ highEnd, lowEnd } : std::vector<Ring>{ lowEnd, highEnd });
		Line garland = { { s * 4.6f, 1.9f }, { s * 9.0f, 1.8f }, { s * 14.0f, 2.2f }, { s * 9.4f, 4.0f }, { s * 5.4f, 5.0f } };
		if (s < 0.0f)
			std::reverse(garland.begin(), garland.end());
		b.plaque(peak - V3{ 0.0f, 0.1f, 0.0f }, kFore, kUp, garland, 0.5f, 0.2f);
	}
	b.plaque(peak + kUp * 4.4f - V3{ 0.0f, 0.1f, 0.0f }, kFore, kUp, around(0.0f, 0.0f, 3.1f, 12), 0.6f, 0.2f);
	b.tint = kPlainBrass;
	b.plaque(peak + kUp * 4.4f - V3{ 0.0f, 0.7f, 0.0f }, kFore, kUp, around(0.0f, 0.0f, 1.8f, 8), 0.3f, 0.15f);
	b.tint = shaded(wall, 0.45f);
	script(b, V3{ 1.8f, porch[2] - 0.1f, 41.9f }, kFore, 44.0f, 2.4f, 71u, 15);
	std::vector<V3> feet;
	for (int i = 0; i < 7; ++i)
		feet.push_back({ -27.6f + 9.8f * static_cast<float>(i), -71.0f, 4.2f });
	for (float x : { -27.6f, 31.2f })
		for (float y : { -61.6f, -52.4f })
			feet.push_back({ x, y, 4.2f });
	b.stamps.clear();
	for (V3 p : feet)
		b.stamps.push_back({ b.part, b.turnedTo(p) });
	b.tint = white;
	b.turned({ 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 32.3f }, { { 0.0f, 2.6f }, { 0.07f, 2.6f }, { 0.11f, 1.9f }, { 0.9f, 1.5f }, { 0.94f, 2.3f }, { 1.0f, 2.6f } }, 10, false);
	b.use(white);
	b.tint = wall; // the wall behind it, three tall doors
	b.box(-28.0f, 31.6f, -48.0f, -44.0f, 3.0f, 36.6f);
	const WallSide porchWall = wallOf({ -28.0f, -48.0f, 0.0f }, { 31.6f, -48.0f, 0.0f });
	arches(b, porchWall, grid({ 13.0f, 29.8f, 46.6f }, { 4.3f }), { 7.6f, 17.0f, 3.8f, 1, 2, white, { 0.20f, 0.19f, 0.22f, 0.12f }, oak, 1.0f, false, true }, 0x7u);
	dressed(b, porchWall, grid({ 13.0f, 29.8f, 46.6f }, { 28.6f }), { 4.6f, 5.0f, 1, 1, frame, lilac, 0.6f }, white, 1, 0x2u);
	lit(b, { 1.8f, -60.0f, 36.3f }, kLeft, kFore, 20.0f, 4.0f);
	// The chimney in the yard, fluted, a collar at its head.
	const Tint shaft = { 0.44f, 0.425f, 0.38f, 0.9f, 0.0f, Concrete };
	b.tint = shaft;
	b.loft({ flat(around(33.0f, 9.0f, 3.6f, 8), -0.3f), flat(around(33.0f, 9.0f, 3.6f, 8), 9.0f), flat(around(33.0f, 9.0f, 2.9f, 8), 10.0f), flat(around(33.0f, 9.0f, 2.4f, 8), 70.0f) }, false, false);
	b.tint = white;
	for (float z : { 40.0f, 68.0f })
		b.loft({ flat(around(33.0f, 9.0f, 2.4f, 8), z), flat(around(33.0f, 9.0f, 3.2f, 8), z + 0.8f), flat(around(33.0f, 9.0f, 3.2f, 8), z + 2.2f), flat(around(33.0f, 9.0f, 2.3f, 8), z + 2.8f) }, false, false);
	b.tint = shaft;
	b.loft({ flat(around(33.0f, 9.0f, 2.5f, 8), 70.4f), flat(around(33.0f, 9.0f, 2.7f, 8), 74.7f), flat(around(33.0f, 9.0f, 1.9f, 8), 74.7f), flat(around(33.0f, 9.0f, 1.9f, 8), 72.0f) }, false, false);
	b.tint = kBore;
	b.plate(around(33.0f, 9.0f, 1.95f, 8), 71.8f, 72.4f);
	// On the great flat roof.
	plant(b, { 4.0f, -58.0f, 45.4f }, kFore, 5.6f);
	plant(b, { 6.0f, -40.0f, 45.4f }, kFore, 5.6f);
	vent(b, -14.0f, -64.0f, 45.5f, 2.0f, 4.0f);
	vent(b, -20.0f, -64.0f, 45.5f, 2.0f, 4.0f);
	rooflight(b, -16.0f, -44.0f, 45.4f, 14.0f, 10.0f, 3.6f);

	teamBand(b, planOf(porch), 39.8f, 3.0f, 1.1f);
	for (float s : { -1.0f, 1.0f })
	{
		sandbags(b, { 1.8f + s * 24.0f - 12.0f, -77.0f, 4.2f }, { 1.8f + s * 24.0f + 12.0f, -77.0f, 4.2f }, 2, 2.1f);
		sandbags(b, { 1.5f + s * 91.0f, 14.0f, 0.0f }, { 1.5f + s * 91.0f, 40.0f, 0.0f }, 2, 2.1f);
		sandbags(b, { 1.5f + s * 53.0f - 14.0f, 89.0f, 0.0f }, { 1.5f + s * 53.0f + 14.0f, 89.0f, 0.0f }, 2, 2.1f);
		coils(b, { { 1.8f + s * 31.0f, -66.0f, 49.2f }, { 1.8f + s * 31.0f, -30.0f, 49.2f } }, 3.8f);
		coils(b, { { 1.5f + s * 94.0f, 12.0f, 0.2f }, { 1.5f + s * 94.0f, 44.0f, 0.2f } }, 3.6f);
	}
	flagOfTheirs(b, { 23.5f, -39.7f, 45.4f });
}

// The modern hotel: a tower of brown brick with shafts of violet glass up its sides, a low wing through it, a white podium, a glass roof over the drive.
void glassHotel(Builder &b)
{
	begin(b);
	b.gives(58.0f, 22.0f, 24.0f);
	b.gives(-60.0f, -22.0f, 22.0f);
	b.gives(4.0f, -56.0f, 19.0f);
	const Tint brick = { 0.265f, 0.185f, 0.14f, 0.88f, 0.0f, Plaster }, lowBrick = { 0.28f, 0.195f, 0.15f, 0.88f, 0.0f, Plaster }, dark = { 0.14f, 0.085f, 0.065f, 0.85f, 0.0f, Plaster }, white = { 0.68f, 0.69f, 0.69f, 0.7f, 0.0f, Plaster }, violet = { 0.37f, 0.35f, 0.52f, 0.12f }, pale = { 0.52f, 0.47f, 0.45f, 0.7f, 0.0f, Plaster }, seam = { 0.40f, 0.375f, 0.50f, 0.5f, 0.0f, Plaster }, gravel = { 0.30f, 0.285f, 0.225f, 0.96f, 0.0f, Earth }, clear = { 0.36f, 0.35f, 0.41f, 0.10f }, frame = { 0.42f, 0.36f, 0.33f, 0.8f, 0.0f, Plaster };
	const float tower[4] = { -30.0f, 30.0f, -30.0f, 30.0f }, crown[4] = { -25.0f, 25.0f, -25.0f, 25.0f }, podium[4] = { -40.0f, 40.0f, -59.6f, 59.6f };
	blockOf(b, podium, -0.3f, 17.4f, white, gravel, white, 1.5f, 1.4f);
	blockOf(b, tower, 40.0f, 121.4f, brick, gravel, dark, 1.5f, 1.6f);
	blockOf(b, crown, 119.0f, 149.8f, brick, gravel, dark, 3.2f, 1.8f);
	// The wing: brown above, a white grid of glass below; its ends notched for the glass shafts and the drive.
	const Line wing = { { 70.0f, -30.0f }, { 70.0f, -11.0f }, { 60.0f, -11.0f }, { 60.0f, 11.0f }, { 70.0f, 11.0f }, { 70.0f, 30.0f }, { -70.0f, 30.0f }, { -70.0f, 11.0f }, { -60.0f, 11.0f }, { -60.0f, -11.0f }, { -70.0f, -11.0f }, { -70.0f, -30.0f } };
	walled(b, wing, 25.0f, 50.0f, lowBrick, gravel, dark, 3.6f, 1.6f);
	b.tint = kDarkPane;
	b.loft({ flat(grown(wing, -0.4f), -0.3f), flat(grown(wing, -0.4f), 25.0f) }, false, false);
	b.tint = white;
	b.loft({ flat(grown(wing, 0.3f), 24.2f), flat(grown(wing, 0.5f), 24.4f), flat(grown(wing, 0.5f), 26.2f), flat(wing, 26.4f) }, true, false);
	b.loft({ flat(grown(wing, 0.3f), -0.3f), flat(grown(wing, 0.3f), 1.8f), flat(grown(wing, -0.4f), 1.9f) }, false, false);
	auto lobby = [&](const WallSide &s, float a0, float a1, uint32_t lamps, bool foot = true) { // panes in a white grid
		const int n = std::max(static_cast<int>((a1 - a0) / 6.4f + 0.5f), 1);
		const float each = (a1 - a0) / static_cast<float>(n);
		Spots at;
		for (float z : { 18.4f, 7.0f })
			for (int i = 0; i < n && (foot || z > 10.0f); ++i)
				at.push_back({ a0 + each * (static_cast<float>(i) + 0.5f), z });
		glaze(b, s, at, { each - 0.6f, 10.6f, 1, 0, white, clear, 0.0f }, lamps);
	};
	const WallSide front[2] = { wallOf({ 70.0f, -30.0f, 0.0f }, { 70.0f, -11.0f, 0.0f }), wallOf({ 70.0f, 11.0f, 0.0f }, { 70.0f, 30.0f, 0.0f }) }, rear[2] = { wallOf({ -70.0f, 30.0f, 0.0f }, { -70.0f, 11.0f, 0.0f }), wallOf({ -70.0f, -11.0f, 0.0f }, { -70.0f, -30.0f, 0.0f }) }, deep[2] = { wallOf({ 60.0f, -11.0f, 0.0f }, { 60.0f, 11.0f, 0.0f }), wallOf({ -60.0f, 11.0f, 0.0f }, { -60.0f, -11.0f, 0.0f }) };
	const Pane room = { 2.8f, 4.6f, 0, 0, frame, clear, 0.0f };
	for (int k = 0; k < 2; ++k)
	{
		for (const WallSide *s : { &front[k], &rear[k] })
		{
			lobby(*s, 0.5f, 18.5f, k ? 0x15u : 0x2bu);
			glaze(b, *s, grid({ 5.0f, 14.0f }, { 42.6f, 35.8f, 29.6f }), room, k ? 0x0bu : 0x26u);
		}
		lobby(deep[k], 5.0f, 17.0f, 0xfu);
		const WallSide side = sideOf(k ? Right : Left, -70.0f, 70.0f, -30.0f, 30.0f);
		for (int e = 0; e < 2; ++e)
		{
			const float a0 = e ? 111.0f : 0.6f;
			lobby(side, a0, a0 + 28.4f, k ? 0x1a6u : 0x2cdu);
			glaze(b, side, grid({ a0 + 4.2f, a0 + 11.0f, a0 + 17.8f, a0 + 24.6f }, { 42.6f, 35.8f, 29.6f }), room, e ? 0x52au : 0x895u, e ? 0x010u : 0x200u);
		}
		lobby(side, 30.0f, 110.0f, 0x2a5u, false);
		// The tower's rooms: five to a floor between the shafts, a course of stone every third floor.
		const WallSide face = sideOf(k ? Right : Left, tower), high = sideOf(k ? Right : Left, crown);
		Spots rooms;
		for (int f = 0; f < 10; ++f)
			for (int i = 0; i < 5; ++i)
				rooms.push_back({ 30.0f + 6.2f * static_cast<float>(i - 2), 52.0f + 7.1f * static_cast<float>(f) });
		glaze(b, face, Spots(rooms.begin(), rooms.begin() + 25), room, k ? 0x0ca2c91u : 0x1452a34u, k ? 0x0100402u : 0x0088100u);
		glaze(b, face, Spots(rooms.begin() + 25, rooms.end()), room, k ? 0x12c4865u : 0x0a9130au, k ? 0x0010008u : 0x1000420u);
		glaze(b, high, grid({ 16.0f, 25.0f, 34.0f }, { 142.0f, 133.6f, 125.4f }), { 3.4f, 5.4f, 1, 0, frame, kDarkPane, 0.6f }, k ? 0x0a4u : 0x152u);
		const WallSide wide = sideOf(k ? Back : Front, tower), top = sideOf(k ? Back : Front, crown);
		glaze(b, wide, grid({ 3.6f, 22.6f, 37.4f, 56.4f }, { 115.6f, 107.6f, 99.6f, 91.6f, 83.6f, 75.6f, 67.6f, 59.6f }), room, k ? 0x4a92c625u : 0x91264d8au, k ? 0x01000200u : 0x00080010u);
		glaze(b, top, grid({ 9.0f, 41.0f }, { 142.0f, 133.6f, 125.4f }), { 3.4f, 5.4f, 1, 0, frame, kDarkPane, 0.6f }, k ? 0x09u : 0x24u);
	}
	b.tint = dark;
	for (float z : { 55.4f, 76.8f, 98.1f })
		b.loft({ flat(grown(planOf(tower), 0.45f), z), flat(grown(planOf(tower), 0.45f), z + 0.8f), flat(planOf(tower), z + 1.0f) }, false, false);
	b.on("SHAFTS"); // (a part of its own: they are large)
	// The shafts of glass, eight-sided, ringed at every floor, a pale cap.
	auto shaft = [&](float x, float y, float z0, float z1, uint32_t lamps) {
		const Line plan = around(x, y, 5.2f, 8);
		const int n = std::max(static_cast<int>((z1 - z0 - 5.0f) / 11.0f + 0.5f), 1);
		const float each = (z1 - z0 - 5.0f) / static_cast<float>(n);
		b.stamps.clear(); // floor by floor, from the middle on: there the first is not in the shade of the ground
		for (int i = 0; i < n; ++i)
			b.stamps.push_back({ b.part, b.turnedTo(kUp * (each * static_cast<float>((i + n / 2) % n))) });
		b.tint = violet;
		b.loft({ flat(plan, z0 + 0.7f), flat(plan, z0 + each) }, false, false);
		b.tint = seam;
		b.loft({ flat(grown(plan, 0.4f), z0), flat(plan, z0 + 0.8f) }, false, false);
		{
			b.stamps.clear();
			for (P2 p : plan)
				b.stamps.push_back({ b.part, b.turnedTo(V3{ p.x - plan[0].x, p.y - plan[0].y, 0.0f }) });
			b.turned({ plan[0].x, plan[0].y, z0 }, { plan[0].x, plan[0].y, z1 - 5.0f }, { { 0.0f, 0.2f }, { 1.0f, 0.2f } }, 4, false);
		}
		b.use(pale);
		b.loft({ flat(plan, z1 - 5.1f), flat(grown(plan, 0.5f), z1 - 4.7f), flat(grown(plan, 0.5f), z1 - 2.0f), flat(grown(plan, -2.6f), z1) }, false, true);
		for (int i = 0; i < n; ++i)
			if ((lamps >> i) & 1u)
				shining(b, V3{ 0.62f, 0.52f, 1.0f }, [&] { b.loft({ flat(grown(plan, 0.08f), z0 + each * static_cast<float>(i) + 1.0f), flat(grown(plan, 0.08f), z0 + each * static_cast<float>(i + 1) - 0.2f) }, false, false); });
	};
	int which = 0;
	for (float x : { -1.0f, 1.0f })
	{
		for (float y : { -1.0f, 1.0f })
		{
			shaft(x * 69.6f, y * 15.3f, -0.1f, 51.5f, 0x15u << (which & 1));
			shaft(x * 30.0f, y * 14.9f, 46.0f, 121.8f, 0x6du >> (which & 1));
			shaft(x * 22.0f, y * 29.8f, 15.8f, 153.0f, 0x2d6bu >> (which & 3));
			++which;
		}
		shaft(x * 30.0f, 0.2f, 46.0f, 152.8f, x > 0.0f ? 0x5b5u : 0xad6u);
	}
	// The podium: bands in its white walls, cubes at the corners, a dark entrance between them on both sides.
	for (float y : { -1.0f, 1.0f })
	{
		const V3 out = { 0.0f, y, 0.0f }, right = cross(kUp, out);
		for (float x : { -1.0f, 1.0f })
		{
			const float cube[4] = { std::min(x * 10.0f, x * 30.0f), std::max(x * 10.0f, x * 30.0f), std::min(y * 49.5f, y * 69.6f), std::max(y * 49.5f, y * 69.6f) };
			blockOf(b, cube, -0.3f, 25.8f, white, gravel, white, 1.2f, 1.2f);
			b.tint = { 0.33f, 0.34f, 0.35f, 0.7f, 0.0f, Plaster }; // joints between its slabs
			for (float z : { 8.4f, 16.8f })
				b.loft({ flat(grown(planOf(cube), 0.05f), z), flat(grown(planOf(cube), 0.05f), z + 0.3f) }, false, false);
			glaze(b, wallOf({ x * 20.0f - right.x * 10.0f, y * 69.6f, 0.0f }, { x * 20.0f + right.x * 10.0f, y * 69.6f, 0.0f }), { { 10.0f, 12.6f } }, { 12.0f, 7.0f, 3, 0, kGreyCase, kDarkPane, 0.0f }, x * y > 0.0f ? 1u : 0u);
			vent(b, x * 20.0f, y * 59.6f, 24.7f, 2.4f, 5.0f);
		}
		const WallSide between = wallOf(V3{ 0.0f, y * 59.6f, 0.0f } - right * 10.0f, V3{ 0.0f, y * 59.6f, 0.0f } + right * 10.0f);
		b.tint = { 0.12f, 0.27f, 0.29f, 0.4f, 0.0f, Plaster };
		b.plaque(between.at(10.0f, 6.6f), right, kUp, 14.6f, 13.6f, 0.4f);
		shop(b, between, 3.6f, 16.4f, 0.4f, 12.4f, 4, 1, kBlackFrame, { 1.0f, 0.93f, 0.75f }, kDarkPane);
		b.tint = kGreyCase; // a thin roof over the doors
		b.box(-9.8f, 9.8f, std::min(y * 59.6f, y * 67.0f), std::max(y * 59.6f, y * 67.0f), 13.4f, 14.4f, 0.15f);
		lit(b, { 0.0f, y * 63.4f, 13.35f }, kLeft, kFore, 12.0f, 2.0f);
		placard(b, V3{ 0.0f, y * 66.9f, 16.0f }, right, { 17.0f, 3.0f, violet, pale, { 0.78f, 0.75f, 0.80f, 0.6f, 0.0f, Plaster }, 65u, 7, Neon });
		b.tint = { 0.52f, 0.51f, 0.48f, 0.9f, 0.0f, Concrete };
		b.box(-10.0f, 10.0f, std::min(y * 59.6f, y * 69.8f), std::max(y * 59.6f, y * 69.8f), -0.3f, 0.4f, 0.1f);
		for (float x : { -34.6f, 34.6f }) // planters on the terrace
		{
			b.tint = pale;
			b.box(x - 2.4f, x + 2.4f, std::min(y * 38.0f, y * 54.0f), std::max(y * 38.0f, y * 54.0f), 15.8f, 18.0f, 0.2f);
			b.tint = { 0.115f, 0.165f, 0.065f, 0.95f, 0.0f, Earth };
			b.box(x - 1.9f, x + 1.9f, std::min(y * 38.6f, y * 53.4f), std::max(y * 38.6f, y * 53.4f), 17.8f, 19.4f, 0.5f);
		}
		rooflight(b, 0.0f, y * 45.0f, 15.9f, 14.0f, 9.0f, 3.6f);
	}
	// The roof over the drive: a gable of violet glass on beams and two posts.
	const float x0 = 60.0f, x1 = 115.0f;
	for (float s : { -1.0f, 1.0f })
	{
		Ring slope = { { x0, s * 18.0f, 25.4f }, { x1, s * 18.0f, 25.4f }, { x1, 0.0f, 39.6f }, { x0, 0.0f, 39.6f } };
		if (s > 0.0f)
			std::reverse(slope.begin(), slope.end());
		b.tint = { 0.26f, 0.215f, 0.36f, 0.12f };
		++b.shape;
		b.face(slope);
		Ring under(slope.rbegin(), slope.rend());
		for (V3 &p : under)
			p.z -= 0.2f;
		b.face(under);
		b.tint = seam;
		repeat(b, { (x1 - x0) / 8.0f, 0.0f, 0.0f }, 9);
		bar(b, { x0, s * 18.0f, 25.4f }, { x0, 0.0f, 39.6f }, 0.34f);
		b.use(seam);
		for (float t : { 0.0f, 0.34f, 0.67f })
			bar(b, { x0, s * 18.0f * (1.0f - t), 25.4f + 14.2f * t }, { x1, s * 18.0f * (1.0f - t), 25.4f + 14.2f * t }, t > 0.0f ? 0.24f : 0.6f);
		b.tint = dark;
		b.rod({ 111.6f, s * 15.7f, 1.6f }, { 111.6f, s * 15.7f, 27.0f }, 0.8f, 8);
		b.tint = pale;
		b.box(109.9f, 113.3f, s * 15.7f - 1.7f, s * 15.7f + 1.7f, 1.6f, 4.2f, 0.25f);
		for (float x : { 74.0f, 92.0f })
			lit(b, { x, s * 8.0f, 32.6f - 0.4f }, kLeft * s, unit(V3{ 0.0f, 0.0f, 1.0f }), 3.0f, 0.8f);
	}
	b.tint = dark;
	b.box(111.0f, 112.2f, -16.0f, 16.0f, 25.6f, 27.2f);
	b.tint = seam;
	bar(b, { x0, 0.0f, 39.7f }, { x1 + 0.4f, 0.0f, 39.7f }, 0.6f);
	b.tint = { 0.56f, 0.54f, 0.50f, 0.9f, 0.0f, Concrete };
	b.plate(rect(107.6f, 115.8f, -18.6f, 18.6f), -0.3f, 2.0f, 0.4f);
	for (float y : { -12.6f, 0.0f, 12.6f }) // shrubs in tubs
	{
		b.tint = pale;
		b.turned({ 111.6f, y, 1.9f }, { 111.6f, y, 4.4f }, { { 0.0f, 1.2f }, { 1.0f, 1.7f } }, 8);
		b.tint = { 0.10f, 0.155f, 0.06f, 0.95f, 0.0f, Earth };
		b.turned({ 111.6f, y, 4.2f }, { 111.6f, y, 9.0f }, { { 0.0f, 0.5f }, { 0.2f, 1.9f }, { 0.6f, 1.5f }, { 1.0f, 0.1f } }, 7);
	}
	// On the roofs: the white house of the lifts with its long skylight, machines, a mast with a red lamp.
	const float lifts[4] = { -16.3f, 16.3f, -5.8f, 5.8f };
	b.tint = white;
	b.loft({ flat(planOf(lifts), 146.4f), flat(planOf(lifts), 155.4f) }, false, true);
	b.loft({ flat(grown(planOf(lifts), 0.5f), 154.4f), flat(grown(planOf(lifts), 0.5f), 155.8f) }, true, true);
	b.tint = violet;
	b.box(-13.0f, 13.0f, -3.6f, 3.6f, 155.6f, 156.5f, 0.2f);
	shining(b, kWarmLamp, [&] { stripe(b, -12.7f, 12.7f, -3.3f, 3.3f, 156.56f); });
	b.tint = white;
	for (int i = 1; i < 6; ++i)
		b.box(-13.0f + 4.333f * static_cast<float>(i) - 0.2f, -13.0f + 4.333f * static_cast<float>(i) + 0.2f, -3.7f, 3.7f, 156.3f, 156.8f);
	b.louvre({ 16.3f, 0.0f, 150.6f }, kLeft, kUp, 6.0f, 4.4f, 4, 0.4f);
	b.louvre({ -16.3f, 0.0f, 150.6f }, kOnBack, kUp, 6.0f, 4.4f, 4, 0.4f);
	fans(b, { -10.0f, -19.0f, 146.6f }, kFore, 3, 6.4f, 4.2f, kGreyCase);
	fans(b, { 4.0f, 11.0f, 146.6f }, kFore, 2, 6.0f, 4.0f, kGreyCase);
	aerial(b, { 18.0f, -14.0f, 146.6f }, 11.0f);
	saucer(b, { -10.0f, 14.0f, 151.0f }, { -0.7f, 0.7f, 0.0f }, 3.4f);
	for (float s : { -1.0f, 1.0f })
	{
		plant(b, { s * 48.0f - 6.0f, -20.0f, 46.5f }, kFore, 6.0f);
		rooflight(b, s * 48.0f, 14.0f, 46.4f, 14.0f, 9.0f, 3.4f);
		vent(b, s * 40.0f, 0.0f, 46.5f, 2.4f, 5.0f);
	}

	teamBand(b, planOf(tower), 113.0f, 5.0f, 0.9f);
	teamBand(b, grown(planOf(crown), 0.0f), 138.0f, 4.0f, 0.9f);
	for (float y : { -1.0f, 1.0f })
	{
		coils(b, { { -14.0f, y * 24.0f, 150.0f }, { 14.0f, y * 24.0f, 150.0f } }, 4.2f);
		for (float x : { -1.0f, 1.0f })
		{
			sandbags(b, { x * 38.0f, y * 34.0f, 17.4f }, { x * 38.0f, y * 46.0f, 17.4f }, 2, 2.1f);
			sandbags(b, { x * 54.0f - 10.0f, y * 34.0f, 0.0f }, { x * 54.0f + 10.0f, y * 34.0f, 0.0f }, 2, 2.1f);
			sandbags(b, { x * 74.0f, y * 24.0f - 7.0f, 0.0f }, { x * 74.0f, y * 24.0f + 7.0f, 0.0f }, 2, 2.1f);
		}
		sandbags(b, { -12.0f, y * 74.0f, 0.0f }, { 12.0f, y * 74.0f, 0.0f }, 2, 2.1f);
	}
	flagOnMast(b, { -17.4f, 19.0f, 146.4f }, 191.6f);
}

// The seat of the government: stone and a wall of dark glass that climbs in steps, a round porch with a carved band, a lattice mast on the roof.
void governmentHouse(Builder &b)
{
	begin(b);
	b.gives(50.0f, 34.0f, 22.0f);
	b.gives(-50.0f, 0.0f, 22.0f);
	b.gives(6.0f, -20.0f, 17.0f);
	const Tint wall = { 0.56f, 0.52f, 0.485f, 0.9f, 0.0f, Plaster }, white = { 0.62f, 0.60f, 0.57f, 0.85f, 0.0f, Plaster }, carved = { 0.47f, 0.45f, 0.42f, 0.88f, 0.0f, Plaster }, roof = { 0.25f, 0.235f, 0.22f, 0.95f, 0.0f, Deck }, teal = { 0.075f, 0.135f, 0.145f, 0.10f }, mullion = { 0.055f, 0.085f, 0.09f, 0.6f, 0.0f, Plaster }, steel = { 0.55f, 0.54f, 0.49f, 0.6f, 0.1f, Plaster }, mint = { 0.55f, 0.62f, 0.58f, 0.7f, 0.0f, Plaster }, tin = { 0.35f, 0.355f, 0.29f, 0.8f, 0.1f, Plaster };
	const float body[4] = { -60.0f, 57.0f, -14.0f, 44.0f };
	const Line plan = planOf(body);
	b.tint = wall;
	b.loft({ flat(plan, -0.3f), flat(plan, 51.0f) }, false, false);
	footing(b, plan, 1.6f, { 0.30f, 0.28f, 0.26f, 0.9f, 0.0f, Concrete }, 0.4f);
	ledge(b, plan, 48.4f, 1.2f, 0.7f, white);
	ledge(b, plan, 51.0f, 3.0f, 1.8f, white);
	b.tint = roof;
	stripe(b, -58.0f, 55.0f, -12.0f, 42.0f, 53.4f);
	b.tint = white;
	b.loft({ flat(grown(plan, 0.6f), 53.6f), flat(grown(plan, 1.0f), 54.2f), flat(grown(plan, 1.0f), 57.0f), flat(grown(plan, -2.0f), 57.0f), flat(grown(plan, -2.0f), 53.4f) }, false, false);
	b.tint = white;
	for (int i = 0; i < 4; ++i)
		dentils(b, sideOf(static_cast<Facing>(i), body), 52.2f, 1.3f, 0.4f, 1.6f);
	const WallSide left = sideOf(Left, body), right = sideOf(Right, body), front = sideOf(Front, body), back = sideOf(Back, body);
	const V3 office = { 1.0f, 0.93f, 0.55f };
	// The wall of glass: columns of panes, each as high as the steps allow.
	auto curtain = [&](const WallSide &s, float middle, uint32_t seed, float top) {
		const float each = 6.6f, storey = 6.4f;
		auto height = [&](int i) { const int k = std::abs(2 * i - 11); return std::min(k > 9 ? 30.4f : k > 6 ? 41.0f : 46.8f, top); };
		std::vector<Stamp> lamps[2], paler;
		for (int i = 0; i < 12; ++i)
		{
			const float a = middle + each * (static_cast<float>(i) - 5.5f), h = height(i);
			b.tint = teal;
			b.plaque(s.at(a, h * 0.5f + 0.6f), s.right, kUp, each, h, 0.35f);
			for (int f = 0; static_cast<float>(f + 1) * storey < h; ++f)
			{
				seed = seed * 1664525u + 1013904223u;
				const uint32_t throwOf = (seed >> 17) % 9u;
				if (throwOf % 3u == 0u)
					paler.push_back({ b.part, b.turnedTo(s.right * a + kUp * (storey * (static_cast<float>(f) + 0.5f) + 0.9f)) });
				if (throwOf < 4u)
					lamps[throwOf & 1u].push_back({ b.part, b.turnedTo(s.right * a + kUp * (storey * (static_cast<float>(f) + 0.5f) + 0.9f)) });
			}
		}
		for (int i = 0; i <= 12; ++i)
		{
			const float h = std::max(i > 0 ? height(i - 1) : 0.0f, i < 12 ? height(i) : 0.0f), a = middle + each * (static_cast<float>(i) - 6.0f);
			b.tint = mullion;
			b.plaque(s.at(a, h * 0.5f + 0.6f, 0.3f), s.right, kUp, 1.5f, h, 0.7f);
		}
		b.tint = { 0.14f, 0.215f, 0.23f, 0.10f };
		b.stamps = paler;
		sheet(b, s.at(0.0f, 0.0f, 0.38f), s.right, kUp, each - 1.6f, 5.8f);
		b.use({ 0.33f, 0.38f, 0.39f, 0.5f, 0.0f, Plaster });
		for (int f = 1; f < 8; ++f) // a rail at every floor
		{
			const float z = storey * static_cast<float>(f) + 0.6f;
			int first = 0;
			while (first < 6 && height(first) < z)
				++first;
			if (first < 6)
				sheet(b, s.at(middle, z, 0.6f), s.right, kUp, each * static_cast<float>(12 - 2 * first), 0.45f);
		}
		b.tint = carved;
		for (float e : { -1.0f, 1.0f }) // stone round its steps
		{
			b.plaque(s.at(middle + e * (each * 6.0f + 0.6f), 15.6f), s.right, kUp, 1.2f, 31.6f, 0.9f);
			b.plaque(s.at(middle + e * each * 5.5f, 31.6f), s.right, kUp, each + 2.4f, 1.2f, 0.9f);
			if (top > 41.0f)
			{
				b.plaque(s.at(middle + e * (each * 5.0f + 0.6f), 36.4f), s.right, kUp, 1.2f, 10.6f, 0.9f);
				b.plaque(s.at(middle + e * each * 4.0f, 42.2f), s.right, kUp, each * 2.0f + 2.4f, 1.2f, 0.9f);
				b.plaque(s.at(middle + e * (each * 3.0f + 0.6f), 45.0f), s.right, kUp, 1.2f, 6.0f, 0.9f);
			}
		}
		for (int k = 0; k < 2; ++k)
			if (!lamps[k].empty())
			{
				b.stamps = lamps[k];
				shining(b, k ? office : V3{ 0.80f, 0.90f, 0.62f }, [&] { sheet(b, s.at(0.0f, 0.0f, 0.42f), s.right, kUp, each - 1.7f, k ? 5.2f : 4.2f); });
				b.use(teal);
			}
	};
	curtain(left, 57.0f, 11u, 46.8f);
	curtain(right, 60.0f, 47u, 46.8f);
	// Square windows in the stone, glass at the corners.
	const Pane square = { 3.6f, 3.6f, 0, 0, white, kDarkPane, 0.0f };
	for (int k = 0; k < 2; ++k)
	{
		const WallSide &s = k ? right : left, &end = k ? back : front;
		const float m = k ? 60.0f : 57.0f;
		glaze(b, s, { { m - 34.0f, 45.4f }, { m - 27.0f, 45.4f }, { m + 27.0f, 45.4f }, { m + 34.0f, 45.4f }, { m - 41.0f, 45.4f }, { m + 41.0f, 45.4f }, { m - 48.0f, 45.4f }, { m + 48.0f, 45.4f }, { m - 38.0f, 35.8f }, { m + 38.0f, 35.8f }, { m - 45.0f, 35.8f }, { m + 45.0f, 35.8f } }, square, k ? 0x2d5u : 0x9abu);
		glaze(b, s, { { m - 46.0f, 24.0f }, { m + 46.0f, 24.0f }, { m - 46.0f, 12.6f }, { m + 46.0f, 12.6f } }, square, k ? 0x6u : 0x9u);
		glaze(b, end, { { 16.0f, 44.0f }, { 24.0f, 44.0f }, { 32.0f, 44.0f }, { 42.0f, 44.0f }, { 16.0f, 34.0f }, { 24.0f, 34.0f }, { 40.0f, 34.0f }, { 13.0f, 23.6f }, { 27.0f, 24.6f }, { 34.0f, 23.6f }, { 18.0f, 12.0f }, { 26.0f, 12.0f }, { 42.0f, 12.0f } }, square, k ? 0x0ab3u : 0x154du);
	}
	for (float x : { body[0], body[1] })
		for (float y : { body[2], body[3] })
		{
			const float sx = x > 0.0f ? 1.0f : -1.0f, sy = y > 0.0f ? 1.0f : -1.0f;
			b.tint = teal;
			b.box(std::min(x + sx * 0.25f, x - sx * 5.0f), std::max(x + sx * 0.25f, x - sx * 5.0f), std::min(y + sy * 0.25f, y - sy * 5.0f), std::max(y + sy * 0.25f, y - sy * 5.0f), 1.0f, 38.6f);
			b.tint = mullion;
			for (int f = 0; f <= 6; ++f)
			{
				const float z = 0.8f + 6.3f * static_cast<float>(f);
				b.box(std::min(x + sx * 0.55f, x - sx * 5.3f), std::max(x + sx * 0.55f, x - sx * 5.3f), std::min(y + sy * 0.55f, y - sy * 5.3f), std::max(y + sy * 0.55f, y - sy * 5.3f), z, z + 0.7f);
				if (f < 6 && ((f * 5 + (sx > 0.0f ? 1 : 0) + (sy > 0.0f ? 2 : 0)) % 3) != 0)
					shining(b, office, [&] { b.box(std::min(x + sx * 0.33f, x - sx * 4.9f), std::max(x + sx * 0.33f, x - sx * 4.9f), std::min(y + sy * 0.33f, y - sy * 4.9f), std::max(y + sy * 0.33f, y - sy * 4.9f), z + 0.8f, z + 6.1f); });
			}
			for (int k = 0; k < 2; ++k)
				b.box(k ? x + sx * 0.1f - 0.5f : x - sx * 5.0f - 0.4f, k ? x + sx * 0.1f + 0.5f : x - sx * 5.0f + 0.4f, k ? y - sy * 5.0f - 0.4f : y + sy * 0.1f - 0.5f, k ? y - sy * 5.0f + 0.4f : y + sy * 0.1f + 0.5f, 1.0f, 39.0f);
		}
	// The attic over the entrance, arches carved in its face.
	const float attic[4] = { -28.0f, 26.0f, -17.6f, -11.4f };
	b.tint = carved;
	b.loft({ flat(planOf(attic), 44.0f), flat(planOf(attic), 62.0f) }, true, false);
	b.tint = white;
	b.loft({ flat(planOf(attic), 61.0f), flat(grown(planOf(attic), 1.2f), 62.0f), flat(grown(planOf(attic), 1.2f), 64.0f), flat(grown(planOf(attic), -1.2f), 64.0f), flat(grown(planOf(attic), -1.2f), 63.2f) }, false, true);
	const WallSide brow = sideOf(Right, attic);
	repeat(b, { 7.7f, 0.0f, 0.0f }, 7);
	b.tint = white;
	b.plaque(brow.at(3.9f, 46.0f), brow.right, kUp, archOf(6.6f, 9.0f, 3.3f, 0.0f, 8), 0.4f);
	b.tint = carved;
	b.plaque(brow.at(3.9f, 46.0f, 0.36f), brow.right, kUp, archOf(4.8f, 7.6f, 2.4f, 0.0f, 8), 0.12f);
	b.tint = white;
	b.plaque(brow.at(3.9f, 49.4f, 0.44f), brow.right, kUp, around(0.0f, 0.0f, 1.3f, 8), 0.3f);
	b.use(white);
	script(b, brow.at(27.0f, 58.0f, 0.1f), brow.right, 40.0f, 2.4f, 201u, 13);
	b.tint = kPlainBrass;
	script(b, brow.at(27.0f, 58.0f, 0.18f), brow.right, 40.0f, 2.2f, 201u, 13);
	// The round porch: glass between piers, a carved band, a white roof with dark beams on it.
	const float px = -0.6f, py = -14.0f;
	auto half = [&](float r, float z, float drop = 0.0f) { Ring ring; for (int i = 0; i <= 12; ++i) { const float a = 3.1415927f * (1.0f + static_cast<float>(i) / 12.0f); ring.push_back({ px + r * std::cos(a), py - drop + (r * 1.04f) * std::sin(a), z }); } return ring; };
	b.tint = { 0.46f, 0.445f, 0.42f, 0.9f, 0.0f, Concrete };
	for (int k = 0; k < 4; ++k)
		b.loft({ half(25.6f - 1.2f * static_cast<float>(k), k ? 0.7f * static_cast<float>(k) : -0.3f), half(25.6f - 1.2f * static_cast<float>(k), 0.7f * static_cast<float>(k + 1)) }, false, true);
	b.tint = kDarkPane;
	b.loft({ half(20.4f, 2.6f), half(20.4f, 14.2f) }, false, false);
	const Ring wallRing = half(20.4f, 0.0f);
	for (size_t i = 0; i + 1u < wallRing.size(); ++i)
	{
		const WallSide s = wallOf(wallRing[i], wallRing[i + 1u]);
		const bool glass = i >= 2u && i <= 9u;
		b.tint = white;
		b.plaque(s.at(0.0f, 8.4f, -0.4f), s.right, kUp, 1.8f, 11.8f, 1.4f, 0.15f);
		if (!glass)
		{
			b.tint = wall;
			b.plaque(s.at(s.width * 0.5f, 8.4f), s.right, kUp, s.width, 11.6f, 0.3f);
			continue;
		}
		shining(b, office, [&] { sheet(b, s.at(s.width * 0.5f, 8.2f, 0.12f), s.right, kUp, s.width * 0.8f, 10.4f); });
		b.tint = { 0.42f, 0.35f, 0.18f, 0.5f, 0.2f, Plaster };
		b.plaque(s.at(s.width * 0.5f, 8.4f), s.right, kUp, 0.5f, 11.4f, 0.3f);
		b.plaque(s.at(s.width * 0.5f, 10.8f), s.right, kUp, s.width * 0.86f, 0.5f, 0.3f);
	}
	b.tint = carved;
	b.loft({ half(21.0f, 14.0f), half(23.4f, 14.6f), half(23.4f, 20.4f) }, true, false);
	b.tint = white;
	b.loft({ half(23.4f, 14.5f), half(24.0f, 14.7f), half(24.0f, 15.5f), half(23.4f, 15.6f) }, false, false);
	b.loft({ half(23.4f, 20.0f), half(24.8f, 20.8f), half(24.8f, 22.2f), half(23.4f, 22.2f), half(23.4f, 21.4f) }, false, true);
	const Ring band = half(23.4f, 0.0f);
	for (size_t i = 0; i + 1u < band.size(); ++i)
	{
		const WallSide s = wallOf(band[i], band[i + 1u]);
		b.tint = white;
		for (float a : { 0.27f, 0.73f })
			b.plaque(s.at(s.width * a, 17.8f), s.right, kUp, { { 0.0f, -1.7f }, { 1.3f, 0.0f }, { 0.0f, 1.7f }, { -1.3f, 0.0f } }, 0.4f, 0.15f);
	}
	const Tint beam = { 0.055f, 0.06f, 0.075f, 0.6f, 0.0f, Plaster };
	b.tint = beam;
	b.box(-22.0f, 21.0f, -28.4f, -26.4f, 28.0f, 30.0f, 0.15f);
	for (float x : { -21.0f, 20.0f })
		b.box(x - 1.0f, x + 1.0f, -28.4f, -14.0f, 28.0f, 30.0f, 0.15f);
	repeat(b, { 6.0f, 0.0f, 0.0f }, 7);
	b.box(-19.4f, -17.6f, -28.3f, -26.5f, 21.4f, 28.1f);
	b.use(beam);
	repeat(b, { 5.2f, 0.0f, 0.0f }, 8);
	b.box(-19.0f, -18.0f, -27.0f, -14.0f, 28.4f, 29.4f);
	b.use(beam);
	// On the roof: the tin house of the lifts, the louvred machine, pipes between them, three roof lights.
	const float lifts[4] = { 29.0f, 47.0f, -6.0f, 12.0f }, machine[4] = { -51.0f, -32.6f, 15.0f, 34.0f };
	b.tint = wall;
	b.loft({ flat(planOf(lifts), 53.3f), flat(planOf(lifts), 62.0f) }, false, false);
	b.tint = tin;
	b.loft({ flat(grown(planOf(lifts), 0.9f), 61.6f), flat(grown(planOf(lifts), 0.9f), 62.8f) }, true, true);
	repeat(b, { 1.8f, 0.0f, 0.0f }, 10);
	b.box(29.6f, 30.1f, -6.8f, 12.8f, 62.7f, 63.1f);
	b.use(tin);
	door(b, { 38.0f, 12.0f, 53.5f }, kAft, 4.4f, 7.4f, { 0.25f, 0.27f, 0.28f, 0.7f, 0.0f, Plaster });
	b.louvre({ 29.0f, 3.0f, 58.0f }, kOnBack, kUp, 8.0f, 4.0f, 4, 0.4f);
	b.tint = mint;
	b.loft({ flat(planOf(machine), 53.3f), flat(planOf(machine), 60.6f), flat(grown(planOf(machine), 0.6f), 60.8f), flat(grown(planOf(machine), 0.6f), 62.2f) }, false, true);
	for (float y : { 17.4f, 23.2f, 29.0f })
	{
		b.tint = kBore;
		stripe(b, -48.8f, -34.8f, y - 1.0f, y + 3.4f, 62.3f);
		b.tint = shaded(mint, 0.7f);
		repeat(b, { 1.75f, 0.0f, 0.0f }, 8);
		b.block({ { { -48.6f, y - 1.0f, 62.2f }, { -48.3f, y - 1.0f, 62.2f }, { -47.5f, y - 1.0f, 63.0f }, { -47.8f, y - 1.0f, 63.0f } }, { { -48.6f, y + 3.4f, 62.2f }, { -48.3f, y + 3.4f, 62.2f }, { -47.5f, y + 3.4f, 63.0f }, { -47.8f, y + 3.4f, 63.0f } } });
		b.use(mint);
	}
	for (float o : { 0.0f, 2.6f })
	{
		b.tint = steel;
		pipe(b, { { 30.0f, 0.6f - o, 54.6f }, { -26.0f, 0.6f - o, 54.6f }, { -26.0f - o, 9.4f, 54.6f }, { -38.0f - o * 2.0f, 9.4f, 54.6f }, { -38.0f - o * 2.0f, 16.0f, 54.6f } }, 0.55f, 5);
	}
	for (float x : { 5.4f, -5.6f, -16.8f })
		rooflight(b, x, 30.6f, 53.4f, 8.0f, 8.0f, 3.0f);
	// The lattice mast, its aerials beside it.
	const float mx = 27.4f, my = 28.0f, mz0 = 53.3f, mz1 = 86.0f;
	b.tint = steel;
	auto corner = [&](int c, float t) { const float r = 3.4f * (1.0f - t) + 0.35f * t; return V3{ mx + ((c == 0 || c == 3) ? r : -r), my + (c < 2 ? r : -r), mz0 + (mz1 - mz0) * t }; };
	for (int c = 0; c < 4; ++c)
	{
		bar(b, corner(c, 0.0f), corner(c, 1.0f), 0.34f);
		for (int k = 0; k < 7; ++k)
		{
			const float t0 = 1.0f - std::pow(0.76f, static_cast<float>(k)), t1 = k == 6 ? 0.96f : 1.0f - std::pow(0.76f, static_cast<float>(k + 1));
			bar(b, corner(c, t0), corner((c + 1) % 4, t1), 0.2f);
			bar(b, corner((c + 1) % 4, t0), corner(c, t1), 0.2f);
			bar(b, corner(c, t1), corner((c + 1) % 4, t1), 0.2f);
		}
	}
	for (P2 p : { P2{ 34.0f, 34.0f }, P2{ 32.0f, 36.0f } })
		b.turned({ p.x, p.y, 53.4f }, { p.x, p.y, p.x > 33.0f ? 92.2f : 77.0f }, { { 0.0f, 0.5f }, { 0.04f, 0.5f }, { 0.05f, 0.26f }, { 1.0f, 0.12f } }, 5);
	b.tint = { 0.45f, 0.07f, 0.05f, 0.5f };
	b.turned({ mx, my, mz1 - 0.2f }, { mx, my, mz1 + 1.4f }, { { 0.0f, 0.5f }, { 0.5f, 0.6f }, { 1.0f, 0.1f } }, 6);
	shining(b, { 1.0f, 0.12f, 0.08f }, [&] { b.turned({ mx, my, mz1 }, { mx, my, mz1 + 1.5f }, { { 0.0f, 0.62f }, { 0.5f, 0.72f }, { 1.0f, 0.1f } }, 6); });
	// A pennant of the house on the attic, one plain colour.
	b.tint = white;
	b.rod({ -1.8f, -14.5f, 63.4f }, { -1.8f, -14.5f, 74.8f }, 0.25f, 6);
	b.tint = { 0.11f, 0.32f, 0.37f, 0.95f, 0.0f, Plaster };
	b.block({ { { -1.7f, -14.6f, 69.6f }, { -1.7f, -14.4f, 69.6f }, { -1.7f, -14.4f, 74.2f }, { -1.7f, -14.6f, 74.2f } }, { { 3.4f, -14.0f, 69.6f }, { 3.4f, -13.8f, 69.6f }, { 3.4f, -13.8f, 70.0f }, { 3.4f, -14.0f, 70.0f } } });

	teamBand(b, plan, 46.6f, 1.8f, 1.2f);
	for (float s : { -1.0f, 1.0f })
	{
		sandbags(b, { s * 42.0f - 12.0f, 49.0f, 0.0f }, { s * 42.0f + 12.0f, 49.0f, 0.0f });
		sandbags(b, { s * 42.0f - 12.0f, -19.0f, 0.0f }, { s * 42.0f + 12.0f, -19.0f, 0.0f });
		sandbags(b, { s * 62.0f - 1.5f, 2.0f, 0.0f }, { s * 62.0f - 1.5f, 28.0f, 0.0f });
		coils(b, { { s * 57.0f - 1.5f, -12.0f, 57.2f }, { s * 57.0f - 1.5f, 42.0f, 57.2f } }, 3.4f);
	}
	coils(b, { { -56.0f, 43.0f, 57.2f }, { 48.0f, 43.0f, 57.2f } }, 3.4f);
	flagOnMast(b, { 53.5f, 37.8f, 53.4f }, 80.5f);
}

// The ground they stand on: a slab with a kerb, grass or tiles in it, paths to the doors.
struct Plot
{
	float x0, x1, y0, y1; // the whole of it
	float rim; // how wide the kerb
	Tint kerb;
};
const Tint kLawn = { 0.265f, 0.265f, 0.165f, 0.97f, 0.0f, Earth, 0.36f, 0.33f, 0.20f }, kGreyKerb = { 0.42f, 0.425f, 0.43f, 0.93f, 0.0f, Concrete }, kSandKerb = { 0.46f, 0.385f, 0.24f, 0.93f, 0.0f, Concrete }, kBrownKerb = { 0.34f, 0.255f, 0.155f, 0.93f, 0.0f, Concrete };
uint32_t dice(uint32_t &seed) { seed = seed * 1664525u + 1013904223u; return seed >> 12; }
float between(uint32_t &seed, float low, float high) { return low + (high - low) * static_cast<float>(dice(seed) % 1000u) / 999.0f; }

// The kerb, cut into stones by dark joints, and what lies within it.
void bed(Builder &b, const Plot &p, Tint within, float top)
{
	const Line outer = rect(p.x0, p.x1, p.y0, p.y1), inner = rect(p.x0 + p.rim, p.x1 - p.rim, p.y0 + p.rim, p.y1 - p.rim);
	const float high = b.wear == Razed ? 1.55f : 1.8f; // (what is higher than 1.6 is crushed there: so narrow an edge would fold)
	b.tint = p.kerb;
	b.loft({ flat(outer, -0.3f), flat(outer, high - 0.2f), flat(grown(outer, -0.2f), high), flat(inner, high), flat(inner, std::min(top, high) - 0.1f) }, false, false);
	b.tint = within;
	stripe(b, p.x0 + p.rim, p.x1 - p.rim, p.y0 + p.rim, p.y1 - p.rim, top);
	b.tint = shaded(p.kerb, 0.42f);
	for (int k = 0; k < 2; ++k)
	{
		const float from = k ? p.y0 : p.x0, to = k ? p.y1 : p.x1;
		const int n = std::max(static_cast<int>((to - from) / 7.5f), 2);
		const float each = (to - from) / static_cast<float>(n);
		b.stamps.clear();
		for (int i = 1; i < n; ++i)
			for (int e = 0; e < 2; ++e)
			{
				const float a = from + each * static_cast<float>(i);
				b.stamps.push_back({ b.part, b.turnedTo(k ? V3{ e ? p.x1 - p.rim : p.x0, a, 0.0f } : V3{ a, e ? p.y1 - p.rim : p.y0, 0.0f }) });
			}
		if (k)
			stripe(b, 0.1f, p.rim, -0.09f, 0.09f, high + 0.06f);
		else
			stripe(b, -0.09f, 0.09f, 0.1f, p.rim, high + 0.06f);
		b.use(b.tint);
	}
}
// Tufts of grass, more along the kerbs; each three blades wide.
void tufts(Builder &b, const Plot &p, int n, float top, uint32_t seed)
{
	const Tint greens[3] = { { 0.17f, 0.22f, 0.07f, 0.97f, 0.0f, Plaster }, { 0.27f, 0.27f, 0.12f, 0.97f, 0.0f, Plaster }, { 0.36f, 0.32f, 0.17f, 0.97f, 0.0f, Plaster } };
	std::vector<Stamp> at[3];
	for (int i = 0; i < n; ++i)
	{
		float x = between(seed, p.x0 + p.rim + 1.0f, p.x1 - p.rim - 1.0f), y = between(seed, p.y0 + p.rim + 1.0f, p.y1 - p.rim - 1.0f);
		const uint32_t edge = dice(seed) % 6u;
		if (edge == 0u)
			x = p.x0 + p.rim + 0.5f;
		else if (edge == 1u)
			x = p.x1 - p.rim - 0.5f;
		else if (edge == 2u)
			y = p.y0 + p.rim + 0.5f;
		else if (edge == 3u)
			y = p.y1 - p.rim - 0.5f;
		at[dice(seed) % 3u].push_back({ b.part, b.turnedTo(V3{ x, y, top }) });
	}
	for (int k = 0; k < 3; ++k)
		if (!at[k].empty())
		{
			b.stamps = at[k];
			b.tint = greens[k];
			for (V3 way : { V3{ 0.5f, 0.1f, 0.0f }, V3{ -0.3f, 0.45f, 0.0f }, V3{ -0.2f, -0.5f, 0.0f } })
			{
				const V3 across = { -way.y * 0.7f, way.x * 0.7f, 0.0f }, tip = way * 1.9f + kUp * (0.85f + 0.12f * static_cast<float>(k));
				b.face({ way * 0.4f - across, way * 0.4f + across, tip });
				b.face({ way * 0.4f + across, way * 0.4f - across, tip });
			}
			b.use(b.tint);
		}
}
// Worn places: bare earth or thicker grass, never round.
void worn(Builder &b, const Plot &p, int n, float top, uint32_t seed)
{
	const float size = std::min(p.x1 - p.x0, p.y1 - p.y0) * 0.085f;
	for (int i = 0; i < n; ++i)
	{
		const float x = between(seed, p.x0 + p.rim + size * 1.7f, p.x1 - p.rim - size * 1.7f), y = between(seed, p.y0 + p.rim + size * 1.7f, p.y1 - p.rim - size * 1.7f), turn = between(seed, 0.0f, 3.0f);
		Ring ring;
		for (int k = 0; k < 15; ++k)
		{
			const float a = 6.2831853f * static_cast<float>(k) / 15.0f, r = size * between(seed, 0.55f, 1.15f), u = 1.45f * r * std::cos(a), v = r * std::sin(a);
			ring.push_back({ x + u * std::cos(turn) - v * std::sin(turn), y + u * std::sin(turn) + v * std::cos(turn), top + 0.05f + 0.03f * static_cast<float>(i % 3) });
		}
		b.tint = i % 3 == 0 ? Tint{ 0.305f, 0.28f, 0.175f, 0.97f, 0.0f, Earth } : i % 3 == 1 ? Tint{ 0.235f, 0.245f, 0.125f, 0.97f, 0.0f, Earth } : Tint{ 0.285f, 0.275f, 0.165f, 0.97f, 0.0f, Earth };
		++b.shape;
		b.face(ring);
	}
}
// A path of cast slabs, a little proud of the grass.
void pathOf(Builder &b, float x0, float x1, float y0, float y1, float top, Tint slab)
{
	const bool along = x1 - x0 > y1 - y0;
	const float from = along ? x0 : y0, to = along ? x1 : y1;
	const int n = std::max(static_cast<int>((to - from) / 6.8f + 0.5f), 1);
	const float each = (to - from) / static_cast<float>(n);
	b.tint = { 0.15f, 0.145f, 0.11f, 0.97f, 0.0f, Earth };
	stripe(b, x0 - 0.3f, x1 + 0.3f, y0 - 0.3f, y1 + 0.3f, top - 0.32f);
	b.tint = slab;
	repeat(b, along ? V3{ each, 0.0f, 0.0f } : V3{ 0.0f, each, 0.0f }, n);
	const Line plan = along ? rect(x0 + 0.14f, x0 + each - 0.14f, y0, y1) : rect(x0, x1, y0 + 0.14f, y0 + each - 0.14f);
	b.loft({ flat(plan, top - 0.5f), flat(plan, top - 0.1f), flat(grown(plan, -0.14f), top) }, false, true);
	b.use(slab);
}
// A path of broken stones fitted together, in four tones.
void brokenPath(Builder &b, float x0, float x1, float y0, float y1, float top, uint32_t seed)
{
	const Tint stones[4] = { { 0.51f, 0.425f, 0.30f, 0.9f, 0.0f, Concrete }, { 0.45f, 0.36f, 0.25f, 0.9f, 0.0f, Concrete }, { 0.55f, 0.48f, 0.36f, 0.9f, 0.0f, Concrete }, { 0.41f, 0.43f, 0.43f, 0.9f, 0.0f, Concrete } };
	b.tint = { 0.20f, 0.16f, 0.105f, 0.97f, 0.0f, Earth };
	b.box(x0, x1, y0, y1, 1.4f, top - 0.12f);
	const int nx = 3, ny = 6;
	P2 knot[4][7];
	for (int i = 0; i <= nx; ++i)
		for (int j = 0; j <= ny; ++j)
			knot[i][j] = { x0 + (x1 - x0) * (static_cast<float>(i) + (i > 0 && i < nx ? between(seed, -0.3f, 0.3f) : 0.0f)) / 3.0f, y0 + (y1 - y0) * (static_cast<float>(j) + (j > 0 && j < ny ? between(seed, -0.3f, 0.3f) : 0.0f)) / 6.0f };
	for (int i = 0; i < nx; ++i)
		for (int j = 0; j < ny; ++j)
		{
			const uint32_t which = dice(seed);
			const Line stone = grown({ knot[i][j], knot[i + 1][j], knot[i + 1][j + 1], knot[i][j + 1] }, -0.16f);
			b.tint = stones[which % 7u < 3u ? 0u : which % 7u < 5u ? 1u : which % 7u == 5u ? 2u : 3u];
			++b.shape;
			b.face(flat(stone, top - 0.01f * static_cast<float>(which % 4u)));
		}
}
// A grate over a drain, its frame flush.
void grate(Builder &b, float x, float y, float top)
{
	b.tint = { 0.13f, 0.125f, 0.12f, 0.7f, 0.0f, Plaster };
	b.box(x - 1.5f, x + 1.5f, y - 1.5f, y + 1.5f, top - 0.4f, top + 0.12f);
	b.tint = kBore;
	stripe(b, x - 1.15f, x + 1.15f, y - 1.15f, y + 1.15f, top + 0.17f);
	b.tint = { 0.20f, 0.19f, 0.18f, 0.6f, 0.0f, Plaster };
	repeat(b, { 0.55f, 0.0f, 0.0f }, 4);
	b.box(x - 0.93f, x - 0.70f, y - 1.2f, y + 1.2f, top + 0.05f, top + 0.24f);
	b.use(b.tint);
}
const Tint kPathSlab = { 0.43f, 0.435f, 0.44f, 0.93f, 0.0f, Concrete };

// Round the hall with the domes: lawn, a path right across, one to its door.
void hallLawn(Builder &b)
{
	begin(b);
	const Plot p = { -54.5f, 54.9f, -78.2f, 64.3f, 1.8f, kGreyKerb };
	bed(b, p, kLawn, 1.8f);
	worn(b, p, 9, 1.8f, 11u);
	pathOf(b, p.x0 + p.rim, p.x1 - p.rim, 28.0f, 34.3f, 2.4f, kPathSlab);
	pathOf(b, -3.4f, 3.3f, p.y0 + p.rim, -37.8f, 2.4f, kPathSlab);
	grate(b, 48.0f, 24.0f, 1.9f);
	grate(b, -9.0f, -70.0f, 1.9f);
	tufts(b, p, 44, 1.8f, 5u);
}
// Round the flats in the yard: lawn and six short paths.
void yardLawn(Builder &b)
{
	begin(b);
	const Plot p = { -57.8f, 57.0f, -34.3f, 44.3f, 1.6f, kGreyKerb };
	bed(b, p, kLawn, 1.8f);
	worn(b, p, 8, 1.8f, 29u);
	pathOf(b, 39.6f, p.x1 - p.rim, 14.0f, 19.8f, 2.4f, kPathSlab);
	pathOf(b, p.x0 + p.rim, -37.6f, 14.0f, 19.8f, 2.4f, kPathSlab);
	pathOf(b, 26.0f, 30.8f, p.y0 + p.rim, -14.8f, 2.4f, kPathSlab);
	pathOf(b, -4.0f, 4.3f, p.y0 + p.rim, -14.8f, 2.4f, kPathSlab);
	pathOf(b, -4.0f, 4.3f, 24.9f, p.y1 - p.rim, 2.4f, kPathSlab);
	pathOf(b, -30.2f, -25.7f, 24.9f, p.y1 - p.rim, 2.4f, kPathSlab);
	grate(b, 34.6f, -29.0f, 1.9f);
	grate(b, -34.0f, 39.0f, 1.9f);
	tufts(b, p, 40, 1.8f, 17u);
}
// Round the flats with the balconies: only lawn, worn along the walls.
void smallLawn(Builder &b)
{
	begin(b);
	const Plot p = { -29.6f, 29.1f, -31.5f, 31.4f, 1.5f, kGreyKerb };
	bed(b, p, kLawn, 1.8f);
	worn(b, p, 9, 1.8f, 41u);
	grate(b, 24.0f, 25.0f, 1.9f);
	tufts(b, p, 36, 1.8f, 23u);
}
// Round the old hotel: lawn within brown stone, six paths of broken stone.
void hotelLawn(Builder &b)
{
	begin(b);
	const Plot p = { -40.5f, 40.7f, -31.7f, 40.0f, 1.5f, kBrownKerb };
	bed(b, p, kLawn, 1.8f);
	worn(b, p, 8, 1.8f, 53u);
	const float left[3][2] = { { 15.2f, 22.1f }, { -12.5f, -6.2f }, { -29.7f, -23.0f } }, right[3][2] = { { 23.5f, 30.0f }, { -13.0f, -6.5f }, { -31.4f, -24.5f } };
	for (int k = 0; k < 3; ++k)
	{
		brokenPath(b, left[k][0], left[k][1], 20.5f, p.y1 - p.rim, 2.4f, 61u + static_cast<uint32_t>(k));
		brokenPath(b, right[k][0], right[k][1], p.y0 + p.rim, -12.5f, 2.4f, 71u + static_cast<uint32_t>(k));
	}
	grate(b, 35.0f, 35.0f, 1.9f);
	tufts(b, p, 36, 1.8f, 31u);
}
// A floor of painted tiles in sandy joints: three glazes, a lozenge on each, some broken out.
void tiled(Builder &b, const Plot &p, int nx, int ny, const Tint glaze[3], Tint lozenge, P2 open, uint32_t seed)
{
	bed(b, p, { 0.42f, 0.355f, 0.235f, 0.95f, 0.0f, Concrete }, 1.62f);
	const float dx = (p.x1 - p.x0 - 2.0f * p.rim) / static_cast<float>(nx), dy = (p.y1 - p.y0 - 2.0f * p.rim) / static_cast<float>(ny), hx = dx * 0.5f - 0.24f, hy = dy * 0.5f - 0.24f;
	std::vector<Stamp> at[3], all;
	// (the shade is taken from the first of them: one with nothing on it)
	auto inOpen = [&](std::vector<Stamp> &list) {
		auto far = [&](const Stamp &s) { return std::fabs(s.move.x - open.x) + std::fabs(s.move.y - open.y); };
		std::swap(list.front(), *std::min_element(list.begin(), list.end(), [&](const Stamp &p, const Stamp &q) { return far(p) < far(q); }));
	};
	for (int i = 0; i < nx; ++i)
		for (int j = 0; j < ny; ++j)
		{
			const uint32_t how = dice(seed) % 24u;
			if (how == 0u)
				continue;
			const Stamp here = { b.part, b.turnedTo(V3{ p.x0 + p.rim + dx * (static_cast<float>(i) + 0.5f), p.y0 + p.rim + dy * (static_cast<float>(j) + 0.5f), 0.0f }) };
			at[how < 3u ? 2 : (i + j) & 1].push_back(here);
			if (how > 2u)
				all.push_back(here);
		}
	for (int k = 0; k < 3; ++k)
	{
		if (at[k].empty())
			continue;
		inOpen(at[k]);
		b.stamps = at[k];
		b.tint = glaze[k];
		stripe(b, -hx, hx, -hy, hy, 1.76f);
	}
	inOpen(all);
	b.stamps = all;
	b.tint = lozenge;
	++b.shape;
	b.face({ { 0.0f, -hy * 0.74f, 1.84f }, { hx * 0.74f, 0.0f, 1.84f }, { 0.0f, hy * 0.74f, 1.84f }, { -hx * 0.74f, 0.0f, 1.84f } });
	b.use(lozenge);
}
void blueCourt(Builder &b)
{
	begin(b);
	const Plot p = { -16.0f, 23.0f, -24.6f, 16.6f, 1.4f, kGreyKerb };
	const Tint glaze[3] = { { 0.17f, 0.23f, 0.31f, 0.6f, 0.0f, Plaster }, { 0.22f, 0.28f, 0.345f, 0.6f, 0.0f, Plaster }, { 0.27f, 0.235f, 0.19f, 0.8f, 0.0f, Plaster } };
	tiled(b, p, 10, 10, glaze, { 0.42f, 0.40f, 0.31f, 0.7f, 0.0f, Plaster }, { 2.0f, 4.0f }, 7u);
	// A path laid askew over them to the door.
	b.tint = kPathSlab;
	const P2 from[2] = { { 19.4f, -23.8f }, { 11.5f, -23.8f } }, to[2] = { { 11.1f, -7.5f }, { 4.5f, -11.9f } };
	for (int k = 0; k < 4; ++k)
	{
		auto on = [&](int side, float t) { return P2{ from[side].x + (to[side].x - from[side].x) * t, from[side].y + (to[side].y - from[side].y) * t }; };
		const float t0 = 0.25f * static_cast<float>(k) + 0.008f, t1 = 0.25f * static_cast<float>(k + 1) - 0.008f;
		const Line slab = { on(1, t0), on(0, t0), on(0, t1), on(1, t1) };
		b.loft({ flat(slab, 1.6f), flat(slab, 2.3f), flat(grown(slab, -0.14f), 2.4f) }, false, true);
	}
	grate(b, -12.0f, 12.0f, 1.8f);
	tufts(b, p, 14, 1.65f, 3u);
}
void sandCourt(Builder &b)
{
	begin(b);
	const Plot p = { -16.5f, 16.5f, -24.6f, 23.1f, 1.5f, kSandKerb };
	const Tint glaze[3] = { { 0.17f, 0.215f, 0.32f, 0.6f, 0.0f, Plaster }, { 0.215f, 0.26f, 0.355f, 0.6f, 0.0f, Plaster }, { 0.29f, 0.24f, 0.17f, 0.8f, 0.0f, Plaster } };
	tiled(b, p, 8, 12, glaze, { 0.46f, 0.40f, 0.27f, 0.7f, 0.0f, Plaster }, { -6.0f, 6.0f }, 19u);
	pathOf(b, 6.2f, 12.4f, -23.4f, -2.4f, 2.4f, shaded(kSandKerb, 1.08f));
	grate(b, -12.4f, -20.0f, 1.8f);
	tufts(b, p, 14, 1.65f, 13u);
}
void tealCourt(Builder &b)
{
	begin(b);
	const Plot p = { -17.2f, 17.2f, -29.2f, 27.9f, 1.6f, kSandKerb };
	const Tint glaze[3] = { { 0.155f, 0.27f, 0.255f, 0.6f, 0.0f, Plaster }, { 0.20f, 0.315f, 0.29f, 0.6f, 0.0f, Plaster }, { 0.29f, 0.19f, 0.20f, 0.8f, 0.0f, Plaster } };
	tiled(b, p, 7, 12, glaze, { 0.45f, 0.40f, 0.27f, 0.7f, 0.0f, Plaster }, { 5.0f, -4.0f }, 37u);
	pathOf(b, -11.8f, -7.9f, -28.0f, -7.2f, 2.4f, shaded(kSandKerb, 1.08f));
	grate(b, 13.0f, 23.0f, 1.8f);
	tufts(b, p, 14, 1.65f, 43u);
}
}

const std::vector<Design> &designsTownsStan()
{
	static const std::vector<Design> s_designs = {
		bright(1.40f, { "cbmectdrl1", {}, {}, {}, domedHall, false, true, 2048u }),
		bright(1.47f, { "cbmectdrl2", {}, {}, {}, tiledHall, false, true, 2048u }),
		bright(1.40f, { "cbtaprtmn1", {}, {}, {}, yardFlats, false, true, 2048u }),
		bright(1.40f, { "cbtaprtmn2", {}, {}, {}, balconyFlats, false, true, 2048u }),
		bright(1.40f, { "cbthotel01", {}, {}, {}, oldHotel, false, true, 2048u }),
		bright(1.40f, { "cbtconvst1", {}, {}, {}, brimShop, false, true, 1024u }),
		bright(1.47f, { "cbtconvst2", {}, {}, {}, terraceShop, false, true, 1024u }),
		bright(1.75f, { "cbtsmlrtl03", {}, {}, {}, [](Builder &b) { bazaarShop(b, { { 0.62f, 0.555f, 0.50f, 0.88f, 0.0f, Brick, 0.43f, 0.38f, 0.33f }, { 0.60f, 0.56f, 0.49f, 0.9f, 0.0f, Plaster }, { 0.44f, 0.43f, 0.48f, 0.95f, 0.0f, Plaster }, { 0.13f, 0.30f, 0.32f, 0.7f, 0.0f, Plaster }, { 0.72f, 0.68f, 0.55f, 0.7f, 0.0f, Plaster }, 3.8f, 61u }); }, false, true, 1024u }),
		bright(1.67f, { "cbtsmlrtl1", {}, {}, {}, [](Builder &b) { bazaarShop(b, { { 0.56f, 0.44f, 0.27f, 0.88f, 0.0f, Brick, 0.38f, 0.30f, 0.19f }, { 0.57f, 0.49f, 0.35f, 0.9f, 0.0f, Plaster }, { 0.25f, 0.34f, 0.17f, 0.95f, 0.0f, Plaster }, { 0.44f, 0.09f, 0.07f, 0.7f, 0.0f, Plaster }, { 0.78f, 0.74f, 0.64f, 0.7f, 0.0f, Plaster }, 1.8f, 7u }); }, false, true, 1024u }),
		bright(1.62f, { "cbtsmlrtl2", {}, {}, {}, archHouse, false, true, 2048u }),
		bright(1.25f, { "cbtrestrn1", {}, {}, {}, grandCafe, false, true, 1024u }),
		bright(1.36f, { "cbtrestrn2", {}, {}, {}, stoneInn, false, true, 2048u }),
		bright(1.61f, { "cbtschlhs", {}, {}, {}, schoolHouse, false, true, 1024u }),
		bright(1.54f, { "cbtgasstn", {}, {}, {}, fuelStop, false, true, 2048u }),
		bright(1.16f, { "cbtsvtofc1", {}, {}, {}, grandMinistry, false, true, 4096u }),
		bright(1.25f, { "cbtsvtofc2", {}, {}, {}, windowMinistry, false, true, 4096u }),
		bright(1.32f, { "cbthotel02", {}, {}, {}, palace, false, true, 4096u }),
		bright(1.51f, { "cbthotel03", {}, {}, {}, glassHotel, false, true, 4096u }),
		bright(1.25f, { "cmtgovbuil", {}, {}, {}, governmentHouse, false, true, 2048u }),
		bright(1.55f, { "cbmectdrl02_tr", {}, {}, {}, hallLawn, false, true, 1024u }),
		bright(1.53f, { "cbtaprtmn1_tr", {}, {}, {}, yardLawn, false, true, 1024u }),
		bright(1.55f, { "cbtaprtmn2_tr", {}, {}, {}, smallLawn, false, true, 1024u }),
		bright(1.60f, { "cbthotel01_tr", {}, {}, {}, hotelLawn, false, true, 1024u }),
		bright(1.51f, { "cbtconvst1_tr", {}, {}, {}, blueCourt, false, true, 1024u }),
		bright(1.62f, { "cbtconvst2_tr", {}, {}, {}, sandCourt, false, true, 1024u }),
		bright(1.62f, { "cbtsmlrtl03_tr", {}, {}, {}, tealCourt, false, true, 1024u }),
	};
	return s_designs;
}

}
}
}
