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

// FILE: FamModelKitGLA.h ////////////////////////////////////////////////////////
// Fire & Manoeuvre: what the GLA's structures are put together from; see FamModel.h. Mud brick
// under crumbling cream plaster, gilt domes with a spike, striped awnings, roofs of old tiles and
// rusty iron, low stained walls round yards of beaten earth, posts ringed in the team's colour.
// What has been fortified: walls of rough stone, razor wire, planks over the windows.
/////////////////////////////////////////////////////////////////////////////////
#pragma once

#include "FamModelKitBuildings.h"
#include "FamModelKitChina.h" // around(), grown()

// GeneralsX @feature Jarrod Strachan 23/12/2026 New models: the GLA's way of building.
namespace GeneralsX
{
namespace Graphics
{
namespace FamModel
{
const Tint kAdobe = { 0.80f, 0.71f, 0.49f, 0.9f, 0.0f, Plaster, 0.55f, 0.36f, 0.17f, 1.9f }, kAdobeDark = { 0.63f, 0.52f, 0.36f, 0.92f, 0.0f, Plaster, 0.45f, 0.29f, 0.16f, 1.7f }, kStainedWall = { 0.79f, 0.75f, 0.65f, 0.9f, 0.0f, Plaster, 0.52f, 0.40f, 0.20f, 1.3f },
	kMudBrick = { 0.58f, 0.42f, 0.24f, 0.92f, 0.0f, Brick, 0.42f, 0.33f, 0.21f }, kBeaten = { 0.45f, 0.36f, 0.25f, 0.95f, 0.0f, Earth }, kPaving = { 0.50f, 0.42f, 0.30f, 0.93f, 0.0f, Stone, 0.33f, 0.26f, 0.18f }, kRoughStone = { 0.36f, 0.36f, 0.31f, 0.9f, 0.0f, Stone, 0.10f, 0.10f, 0.09f },
	kGilt = { 0.70f, 0.50f, 0.13f, 0.42f, 0.45f, Sheet, 0.50f, 0.36f, 0.16f, 0.9f }, kOldTiles = { 0.47f, 0.33f, 0.18f, 0.85f, 0.0f, Tiles }, kRustyTin = { 0.42f, 0.41f, 0.38f, 0.6f, 0.3f, Scrap, 0.42f, 0.21f, 0.10f }, kTar = { 0.20f, 0.19f, 0.19f, 0.95f, 0.0f, Deck },
	kSackcloth = { 0.55f, 0.34f, 0.15f, 0.95f, 0.0f, Cloth, 0.46f, 0.28f, 0.12f, 0.5f }, kAwningRed = { 0.45f, 0.14f, 0.09f, 0.92f, 0.0f, Cloth, 0.38f, 0.12f, 0.08f, 0.4f }, kAwningPale = { 0.74f, 0.62f, 0.46f, 0.92f, 0.0f, Cloth, 0.64f, 0.52f, 0.38f, 0.4f }, kOldWood = { 0.36f, 0.25f, 0.14f, 0.88f, 0.0f, Wood }, kPole = { 0.34f, 0.27f, 0.12f, 0.85f, 0.0f, Wood },
	kOldIron = { 0.33f, 0.31f, 0.29f, 0.6f, 0.4f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.6f }, kDoorIron = { 0.20f, 0.185f, 0.16f, 0.6f, 0.2f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.35f }, kCrestBrown = { 0.20f, 0.13f, 0.07f, 0.95f, 0.0f, Marking, 0.45f, 0.36f, 0.25f }, kToxin = { 0.40f, 0.85f, 0.10f, 0.5f, 0.0f, Glow };

inline V3 mix3(V3 a, V3 b, float t) { return a + (b - a) * t; }
inline void beginGLA(Builder &b)
{
	b.metre = 0.11f;
	b.plates = 1.25f;
	b.on("BODY");
}
// Walls of mud brick under plaster, leaning in a little, their foot thicker.
inline void adobe(Builder &b, const Line &plan, float z0, float z1, Tint clay = kAdobe)
{
	b.tint = clay;
	const float h = z1 - z0;
	b.loft({ flat(grown(plan, 0.55f), z0 - 0.3f), flat(grown(plan, 0.28f), z0 + h * 0.12f), flat(plan, z1) }, false);
}
// The same with a flat roof of tar behind a parapet with a worn, rounded top; band: the team's colour round it.
inline void housed(Builder &b, const Line &plan, float z0, float z1, bool band = true, Tint clay = kAdobe, Tint roof = kTar)
{
	b.tint = clay;
	const float h = z1 - z0;
	b.loft({ flat(grown(plan, 0.55f), z0 - 0.3f), flat(grown(plan, 0.28f), z0 + h * 0.12f), flat(plan, z1 - 0.4f), flat(grown(plan, -0.4f), z1), flat(grown(plan, -1.0f), z1), flat(grown(plan, -1.3f), z1 - 0.4f), flat(grown(plan, -1.3f), z1 - 2.0f) }, false, false);
	b.tint = roof;
	++b.shape;
	b.face(flat(grown(plan, -1.25f), z1 - 1.7f));
	if (band)
	{
		b.tint = kTeam;
		b.loft({ flat(grown(plan, 0.05f), z1 - 4.4f), flat(grown(plan, 0.42f), z1 - 4.3f), flat(grown(plan, 0.38f), z1 - 2.5f), flat(grown(plan, 0.02f), z1 - 2.4f) }, false, false);
	}
}
// A gilt dome on a drum of masonry, n sides, ending in a spike. z: its foot; tall: drum and dome together, without the spike.
inline void dome(Builder &b, float x, float y, float r, float z, float drum, float tall, int n = 8, float spike = 5.0f, Tint gilt = kGilt)
{
	b.tint = kAdobeDark;
	b.tint.blotch = 0.0f;
	b.loft({ flat(around(x, y, r * 0.95f, n), z), flat(around(x, y, r * 0.95f, n), z + drum) }, false);
	b.tint = kOldWood; // a frieze with studs under its edge
	b.loft({ flat(around(x, y, r * 0.96f, n), z + drum - 1.5f), flat(around(x, y, r * 1.03f, n), z + drum - 1.4f), flat(around(x, y, r * 1.03f, n), z + drum) }, true, false);
	const float h = tall - drum;
	b.tint = gilt;
	b.plates = 0.8f;
	const float up[7] = { 0.0f, 0.06f, 0.30f, 0.55f, 0.76f, 0.90f, 1.0f }, out[7] = { 1.05f, 1.07f, 1.02f, 0.86f, 0.55f, 0.24f, 0.10f };
	std::vector<Ring> rings;
	for (int i = 0; i < 7; ++i)
		rings.push_back(flat(around(x, y, r * out[i], n), z + drum + h * up[i]));
	b.loft(rings, false, true);
	b.plates = 1.25f;
	const Line edge = around(x, y, r * 1.03f, n);
	for (size_t i = 0; i < edge.size(); ++i) // ribs over its corners
		for (int k = 1; k < 5; ++k)
		{
			const V3 p = rings[static_cast<size_t>(k)][i], q = rings[static_cast<size_t>(k) + 1u][i];
			bar(b, p, q, 0.2f);
		}
	b.turned({ x, y, z + tall - 0.2f }, { x, y, z + tall + spike }, { { 0.0f, r * 0.12f }, { 0.12f, r * 0.05f }, { 0.2f, r * 0.10f }, { 0.28f, r * 0.05f }, { 1.0f, 0.04f } }, 8);
	b.tint = kGilt;
	b.tint.kind = Bare;
	for (size_t i = 0; i < edge.size(); ++i)
	{
		const P2 p = edge[i], q = edge[(i + 1) % edge.size()];
		const V3 right = unit(V3{ q.x - p.x, q.y - p.y, 0.0f });
		const float length = std::sqrt((q.x - p.x) * (q.x - p.x) + (q.y - p.y) * (q.y - p.y));
		const int studs = std::max(static_cast<int>(length / 1.5f), 1);
		const std::vector<Stamp> was = b.stamps;
		b.stamps.clear();
		for (int k = 0; k < studs; ++k)
			b.stamps.push_back({ b.part, b.turnedTo(right * (length * static_cast<float>(k) / static_cast<float>(studs))) });
		b.plaque(V3{ p.x, p.y, z + drum - 0.75f } + right * (length * 0.5f / static_cast<float>(studs)), right, kUp, { { -0.42f, 0.0f }, { 0.0f, -0.42f }, { 0.42f, 0.0f }, { 0.0f, 0.42f } }, 0.18f);
		b.stamps = was;
	}
}
// A narrow window in a thick wall: a recess, a lintel of wood; planks: nailed up.
inline void slot(Builder &b, V3 at, V3 right, float w = 1.5f, float h = 3.6f, bool planks = false)
{
	const V3 out = unit(cross(right, kUp)), r = unit(right);
	b.tint = kAdobeDark;
	b.tint.blotch = 0.0f;
	b.plaque(at, right, kUp, w + 0.9f, h + 0.7f, 0.2f, 0.12f);
	b.tint = kBore;
	b.plaque(at + out * 0.2f, right, kUp, w, h, 0.04f);
	lit(b, at + out * 0.22f, right, kUp, w * 0.92f, h * 0.94f);
	b.tint = kOldWood;
	b.plaque(at + kUp * (h * 0.5f + 0.35f), right, kUp, w + 1.8f, 0.7f, 0.45f, 0.1f);
	b.plaque(at + out * 0.22f, right, kUp, 0.2f, h, 0.15f);
	b.plaque(at + out * 0.22f, right, kUp, w, 0.2f, 0.15f);
	const bool was = b.hidden;
	b.hidden = was || !planks;
	for (int i = 0; planks && i < 3; ++i)
	{
		const float a = 0.28f * static_cast<float>(i - 1) + 0.12f;
		const V3 along = unit(r + kUp * a), across = unit(kUp - r * a);
		b.plaque(at + out * (0.4f + 0.12f * static_cast<float>(i)) + kUp * (h * (0.3f - 0.3f * static_cast<float>(i))), along, across, w + 2.2f, 0.8f, 0.16f, 0.05f);
	}
	b.hidden = was;
}
inline void slots(Builder &b, V3 at, V3 right, V3 step, int n, float w = 1.5f, float h = 3.6f, bool planks = false)
{
	const std::vector<Stamp> was = b.stamps;
	b.stamps.clear();
	for (int i = 0; i < n; ++i)
		b.stamps.push_back({ b.part, b.turnedTo(step * static_cast<float>(i)) });
	slot(b, at, right, w, h, planks);
	b.stamps = was;
}
// A pointed arch with two leaves of iron, studded. at: the middle of its foot; h: to the point.
inline void archway(Builder &b, V3 at, V3 right, float w, float h, Tint leaf = kDoorIron)
{
	const V3 out = unit(cross(right, kUp)), r = unit(right);
	auto shape = [&](float g) {
		Line l = { { -w * 0.5f - g, 0.0f }, { w * 0.5f + g, 0.0f }, { w * 0.5f + g, h * 0.55f }, { w * 0.42f + g * 0.9f, h * 0.74f + g * 0.4f }, { w * 0.24f + g * 0.6f, h * 0.90f + g * 0.8f }, { 0.0f, h + g }, { -w * 0.24f - g * 0.6f, h * 0.90f + g * 0.8f }, { -w * 0.42f - g * 0.9f, h * 0.74f + g * 0.4f }, { -w * 0.5f - g, h * 0.55f } };
		return l;
	};
	b.tint = kMudBrick;
	b.plaque(at, right, kUp, shape(1.3f), 0.55f, 0.15f);
	b.tint = kBore;
	b.plaque(at + out * 0.53f, right, kUp, shape(0.0f), 0.05f);
	b.tint = leaf;
	for (float s : { -1.0f, 1.0f })
	{
		Line half = { { s > 0.0f ? 0.1f : -w * 0.47f, 0.2f }, { s > 0.0f ? w * 0.47f : -0.1f, 0.2f } };
		if (s > 0.0f)
			half.insert(half.end(), { { w * 0.47f, h * 0.54f }, { w * 0.39f, h * 0.73f }, { w * 0.22f, h * 0.88f }, { 0.1f, h * 0.96f } });
		else
			half.insert(half.end(), { { -0.1f, h * 0.96f }, { -w * 0.22f, h * 0.88f }, { -w * 0.39f, h * 0.73f }, { -w * 0.47f, h * 0.54f } });
		b.plaque(at + out * 0.57f, right, kUp, half, 0.2f, 0.06f);
	}
	b.tint = kGilt; // straps and rings
	b.tint.kind = Bare;
	for (float s : { -1.0f, 1.0f })
	{
		for (float z : { 0.16f, 0.36f, 0.56f })
			b.plaque(at + out * 0.77f + r * (s * w * 0.25f) + kUp * (h * z), right, kUp, w * 0.38f, 0.32f, 0.1f, 0.04f);
		b.plaque(at + out * 0.77f + r * (s * 0.7f) + kUp * (h * 0.46f), right, kUp, { { -0.4f, 0.0f }, { 0.0f, -0.55f }, { 0.4f, 0.0f }, { 0.0f, 0.4f } }, 0.22f);
	}
}
// Striped cloth hanging out from a wall in three lengths, each on a joint of its own (or on the body: joint null),
// on two poles. way: the points it passes, from the wall outwards (4); right: along the wall.
inline void awning(Builder &b, const V3 way[4], V3 right, float w, const char *const *joint, float ground = 0.8f, int stripes = 7)
{
	right = unit(right);
	{
		const Aside aside(b);
		for (int i = 0; i < 3; ++i)
		{
			if (joint != nullptr)
				b.on(joint[i], joint[i]);
			const V3 d = way[i + 1] - way[i], n = unit(cross(right, d)) * (cross(right, d).z < 0.0f ? -1.0f : 1.0f);
			for (int k = 0; k < stripes; ++k)
			{
				b.tint = (k & 1) ? kAwningPale : kAwningRed;
				const V3 p = way[i] + right * (w * (static_cast<float>(k) / static_cast<float>(stripes) - 0.5f)), q = p + right * (w / static_cast<float>(stripes));
				b.block({ { p, q, q - n * 0.22f, p - n * 0.22f }, { p + d, q + d, q + d - n * 0.22f, p + d - n * 0.22f } });
			}
			if (i == 2) // a border on its edge
			{
				b.tint = { 0.60f, 0.27f, 0.10f, 0.9f, 0.0f, Cloth, 0.52f, 0.23f, 0.09f, 0.4f };
				const V3 e = way[3] - unit(d) * 0.5f;
				b.plaque(e + n * 0.02f, right, unit(d) * -1.0f, w, 0.9f, 0.08f);
				b.plaque(e + n * 0.02f, right * -1.0f, unit(d) * -1.0f, w, 0.9f, 0.08f);
			}
		}
	}
	b.tint = kPole;
	for (float s : { -0.46f, 0.46f })
	{
		const V3 p = mix3(way[2], way[3], 0.4f) + right * (w * s);
		b.turned({ p.x, p.y, ground }, p - kUp * 0.1f, { { 0.0f, 0.5f }, { 1.0f, 0.42f } }, 6);
	}
	bar(b, mix3(way[2], way[3], 0.4f) - right * (w * 0.5f) - kUp * 0.3f, mix3(way[2], way[3], 0.4f) + right * (w * 0.5f) - kUp * 0.3f, 0.26f);
}
// A post of stone with rings of red, wood and the team's colour, a cup on its head.
inline void ringedPost(Builder &b, float x, float y, float z, float h, float r = 1.9f)
{
	auto ring = [&](float k, float at) { return flat(around(x, y, r * k, 6, 15.0f), z + h * at); };
	b.tint = kStainedWall;
	b.tint.blotch = 0.0f;
	b.loft({ ring(1.25f, -0.02f), ring(1.2f, 0.10f), ring(1.0f, 0.14f), ring(0.86f, 0.82f), ring(0.9f, 0.86f), ring(1.5f, 0.97f), ring(1.5f, 1.0f), ring(1.05f, 0.985f) }, false, true);
	auto hoops = [&](float a, float c, float k, Tint t) { b.tint = t; b.loft({ ring(k - 0.06f, a), ring(k + 0.10f, a + 0.006f), ring(k + 0.08f, c - 0.006f), ring(k - 0.08f, c) }, false, false); };
	hoops(0.17f, 0.25f, 0.98f, kTeam);
	hoops(0.56f, 0.64f, 0.92f, kTeam);
	hoops(0.65f, 0.70f, 0.90f, kAwningRed);
	hoops(0.71f, 0.755f, 0.89f, { 0.62f, 0.33f, 0.12f, 0.8f, 0.0f, Smooth });
	hoops(0.765f, 0.81f, 0.88f, kOldWood);
}
// The low wall round a yard, broad at its foot, chipped along the top.
inline void yardWall(Builder &b, const Line &way, float z = 0.0f, float h = 7.6f, float thick = 1.3f)
{
	b.tint = kStainedWall;
	for (size_t i = 0; i + 1 < way.size(); ++i)
	{
		const V3 p = { way[i].x, way[i].y, z }, q = { way[i + 1].x, way[i + 1].y, z }, d = unit(q - p), n = cross(kUp, d);
		const V3 a = p - d * (i > 0 ? thick * 0.8f : 0.0f), c = q + d * (i + 2 < way.size() ? thick * 0.8f : 0.0f);
		const float length = std::sqrt(dot(c - a, c - a));
		const int bays = std::max(static_cast<int>(length / 7.0f), 1);
		std::vector<Ring> rings;
		for (int k = 0; k <= bays; ++k)
		{
			const V3 o = a + d * (length * static_cast<float>(k) / static_cast<float>(bays));
			const float top = h - 0.35f * std::fabs(std::sin(2.3f * static_cast<float>(k) + 1.1f * static_cast<float>(i)));
			rings.push_back({ o - n * (thick * 1.15f) - kUp * 0.2f, o + n * (thick * 1.15f) - kUp * 0.2f, o + n * (thick * 0.72f) + kUp * (top - 0.35f), o + n * (thick * 0.4f) + kUp * top, o - n * (thick * 0.4f) + kUp * top, o - n * (thick * 0.72f) + kUp * (top - 0.35f) });
		}
		b.block(rings);
	}
}
// A roof of old tiles or iron on a wall: from its low edge to its high edge, along right.
inline void leanTo(Builder &b, V3 low, V3 high, V3 right, float w, Tint cover = kOldTiles, float thick = 0.7f)
{
	right = unit(right);
	const V3 up = unit(high - low), n = unit(cross(right, up)), s = n.z < 0.0f ? n * -1.0f : n, a = right * (w * 0.5f);
	b.tint = kOldWood;
	b.block({ { low - a - s * 0.5f, low + a - s * 0.5f, low + a, low - a }, { high - a - s * 0.5f, high + a - s * 0.5f, high + a, high - a } });
	b.tint = cover;
	const V3 o = up * 0.5f;
	b.block({ { low - o - a * 1.02f, low - o + a * 1.02f, low - o + a * 1.02f + s * thick, low - o - a * 1.02f + s * thick }, { high + o - a * 1.02f, high + o + a * 1.02f, high + o + a * 1.02f + s * thick, high + o - a * 1.02f + s * thick } });
}
// Two crossed curved blades in a broken ring, painted on the ground or a wall: the GLA's sign.
inline void crest(Builder &b, V3 at, V3 right, V3 up, float r, Tint paint = kCrestBrown)
{
	const V3 x = unit(right), y = unit(up), o = at + unit(cross(right, up)) * 0.07f;
	b.tint = paint;
	auto p = [&](float a, float q) { return o + x * (r * q * std::cos(a)) + y * (r * q * std::sin(a)); };
	++b.shape;
	for (int side = 0; side < 2; ++side) // the ring, open above and below, thin at its ends
		for (int i = 0; i < 10; ++i)
		{
			const float from = side ? 1.92f : -1.22f, a0 = from + 2.44f * static_cast<float>(i) / 10.0f, a1 = from + 2.44f * static_cast<float>(i + 1) / 10.0f;
			auto wide = [](float t) { return 0.19f * std::sqrt(std::max(std::sin(t * 3.1415927f), 0.02f)); };
			const float w0 = wide(static_cast<float>(i) / 10.0f), w1 = wide(static_cast<float>(i + 1) / 10.0f);
			b.face({ p(a0, 1.0f - w0), p(a0, 1.0f), p(a1, 1.0f), p(a1, 1.0f - w1) });
		}
	for (float s : { -1.0f, 1.0f }) // the blades: curved, the point up and out, a guard and a grip below
	{
		auto on = [&](float u, float v) { return o + x * (s * r * u) + y * (r * v); };
		auto put = [&](Ring q) { if (s < 0.0f) std::reverse(q.begin(), q.end()); b.face(q); };
		const float mid[6][3] = { { -0.36f, -0.44f, 0.075f }, { -0.17f, -0.20f, 0.09f }, { 0.06f, 0.05f, 0.105f }, { 0.28f, 0.34f, 0.10f }, { 0.43f, 0.62f, 0.07f }, { 0.47f, 0.86f, 0.008f } };
		for (int i = 0; i < 5; ++i)
			put({ on(mid[i][0] - mid[i][2], mid[i][1] + mid[i][2]), on(mid[i][0] + mid[i][2], mid[i][1] - mid[i][2]), on(mid[i + 1][0] + mid[i + 1][2], mid[i + 1][1] - mid[i + 1][2]), on(mid[i + 1][0] - mid[i + 1][2], mid[i + 1][1] + mid[i + 1][2]) });
		put({ on(-0.56f, -0.32f), on(-0.24f, -0.58f), on(-0.19f, -0.52f), on(-0.51f, -0.26f) });
		put({ on(-0.62f, -0.64f), on(-0.54f, -0.72f), on(-0.38f, -0.52f), on(-0.46f, -0.44f) });
	}
}
// Rough stones piled up into a wall against something: broad below.
inline void stonework(Builder &b, V3 from, V3 to, float h, float thick = 1.6f)
{
	const V3 d = unit(to - from), n = cross(kUp, d);
	const float length = std::sqrt(dot(to - from, to - from));
	const int bays = std::max(static_cast<int>(length / 5.0f), 1);
	std::vector<Ring> rings;
	for (int k = 0; k <= bays; ++k)
	{
		const V3 o = from + d * (length * static_cast<float>(k) / static_cast<float>(bays));
		const float top = h * (0.90f + 0.10f * std::sin(3.7f * static_cast<float>(k) + from.x)), w = thick * (0.94f + 0.08f * std::sin(2.1f * static_cast<float>(k) + from.y));
		rings.push_back({ o - n * (w * 1.3f) - kUp * 0.2f, o + n * (w * 1.3f) - kUp * 0.2f, o + n * (w * 0.8f) + kUp * (top * 0.75f), o + n * (w * 0.35f) + kUp * top, o - n * (w * 0.35f) + kUp * top, o - n * (w * 0.8f) + kUp * (top * 0.75f) });
	}
	b.tint = kRoughStone;
	b.block(rings);
}
// Razor wire in coils along a way, z: what it lies on.
inline void razorWire(Builder &b, const Ring &way, float size = 3.4f)
{
	for (size_t i = 0; i + 1 < way.size(); ++i)
		b.mesh(way[i], way[i + 1], size, true);
}
// A drum of oil or worse; lid: its colour on top and round its middle.
inline void drum(Builder &b, V3 at, Tint paint, float r = 1.55f, float h = 4.6f)
{
	b.tint = paint;
	if (b.tint.rust <= 0.0f)
		b.tint.rust = 0.45f;
	b.turned(at, at + kUp * h, { { 0.0f, r }, { 0.03f, r * 1.05f }, { 0.06f, r }, { 0.32f, r }, { 0.345f, r * 1.05f }, { 0.37f, r }, { 0.64f, r }, { 0.665f, r * 1.05f }, { 0.69f, r }, { 0.95f, r }, { 0.97f, r * 1.05f }, { 1.0f, r * 1.02f }, { 1.0f, r * 0.9f }, { 0.97f, r * 0.88f } }, 12);
}

}
}
}
