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

// FILE: FamModelsNeutral.cpp ///////////////////////////////////////////////////////
// Fire & Manoeuvre: what belongs to nobody: machines of use to all, vehicles and things that lie about; see FamModel.h.
/////////////////////////////////////////////////////////////////////////////////

// GeneralsX @feature Jarrod Strachan 23/12/2026 New models: what belongs to nobody: machines of use to all, vehicles and things that lie about.
#include "FamModelBuilder.h"
#include "FamModelKitBuildings.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <initializer_list>
#include <iterator>

namespace GeneralsX
{
namespace Graphics
{
namespace FamModel
{
namespace
{
// ---- what several of them are put together from -------------------------------------------------

const Tint kDrumGreen = { 0.27f, 0.45f, 0.38f, 0.55f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.35f }, kMast = { 0.105f, 0.105f, 0.115f, 0.5f, 0.3f }, kGusset = { 0.45f, 0.45f, 0.48f, 0.5f, 0.3f }, kGirder = { 0.72f, 0.71f, 0.70f, 0.45f, 0.3f },
	kPump = { 0.74f, 0.63f, 0.34f, 0.5f, 0.0f, Painted, 0.0f, 0.0f, 0.0f, 0.0f, 0.24f }, kPumpDark = { 0.40f, 0.345f, 0.19f, 0.55f, 0.0f, Painted, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f }, kSand = { 0.68f, 0.615f, 0.50f, 0.9f, 0.0f, Ground },
	kFlags = { 0.35f, 0.355f, 0.31f, 0.9f, 0.0f, Ground }, kTread = { 0.42f, 0.42f, 0.45f, 0.45f, 0.4f, Sheet }, kCream = { 0.70f, 0.635f, 0.52f, 0.85f, 0.0f, Concrete }, kMudWall = { 0.60f, 0.51f, 0.39f, 0.9f, 0.0f, Concrete },
	kSack = { 0.71f, 0.70f, 0.60f, 0.95f, 0.0f, Cloth, 0.63f, 0.60f, 0.48f, 0.4f }, kSackShade = { 0.17f, 0.13f, 0.09f, 0.95f, 0.0f, Earth }, kSpilt = { 0.62f, 0.50f, 0.30f, 0.95f, 0.0f, Earth };

// A beam with a square section between two points: w across, d the other way.
void strut(Builder &b, V3 from, V3 to, float w, float d)
{
	const V3 a = unit(to - from), side = std::fabs(a.z) > 0.95f ? kLeft : unit(cross(kUp, a)), over = cross(a, side);
	auto ring = [&](V3 at) { return Ring{ at - side * (w * 0.5f) - over * (d * 0.5f), at + side * (w * 0.5f) - over * (d * 0.5f), at + side * (w * 0.5f) + over * (d * 0.5f), at - side * (w * 0.5f) + over * (d * 0.5f) }; };
	b.block({ ring(from), ring(to) });
}
Line round(float x, float y, float r, int n, float turn = 0.0f)
{
	Line plan;
	for (int i = 0; i < n; ++i)
	{
		const float a = (turn + 360.0f * static_cast<float>(i) / static_cast<float>(n)) * 0.0174533f;
		plan.push_back({ x + r * std::cos(a), y + r * std::sin(a) });
	}
	return plan;
}
// Steel drums, all alike, standing at these places.
void drums(Builder &b, const std::vector<V3> &at, float r, float h, Tint paint, Tint lid, int sides = 14)
{
	const std::vector<Stamp> was = b.stamps;
	const bool rooted = b.rooted;
	b.stamps.clear();
	for (V3 p : at) // they go down with what they stand on, but keep their shape
		b.stamps.push_back({ b.part, b.ruin > 0.0f ? b.sagged(p) : p });
	b.rooted = false;
	b.tint = paint;
	Line side = { { 0.0f, r * 0.95f }, { 0.0f, r }, { 0.035f, r } };
	for (float rib : { 0.33f, 0.66f })
		for (P2 p : { P2{ -0.045f, 0.93f }, P2{ -0.018f, 1.0f }, P2{ 0.018f, 1.0f }, P2{ 0.045f, 0.93f } })
			side.push_back({ rib + p.x, r * p.y });
	side.insert(side.begin() + 3, { 0.05f, r * 0.93f });
	for (P2 p : { P2{ 0.95f, 0.93f }, P2{ 0.965f, 1.0f }, P2{ 1.0f, 1.0f }, P2{ 1.0f, 0.9f } })
		side.push_back({ p.x, r * p.y });
	b.turned({ 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, h }, side, sides, false);
	b.tint = lid;
	b.turned({ 0.0f, 0.0f, h * 0.97f }, { 0.0f, 0.0f, h }, { { 1.0f, r * 0.9f }, { 0.0f, r * 0.89f }, { 0.0f, 0.0f } }, sides, false);
	b.tint = kGunmetal;
	b.turned({ r * 0.55f, 0.0f, h * 0.96f }, { r * 0.55f, 0.0f, h * 1.005f }, { { 0.0f, r * 0.15f }, { 1.0f, r * 0.13f } }, 7);
	b.stamps = was;
	b.rooted = rooted;
}

// Sandbags: where each lies (the middle of its underside) and how far it is turned, in degrees: its
// left side is the one that is seen.
struct Sack { V3 at; float turn; };
void sacks(Builder &b, const std::vector<Sack> &all, float l, float w, float h)
{
	std::vector<float> turns;
	for (const Sack &s : all)
		if (std::find(turns.begin(), turns.end(), s.turn) == turns.end())
			turns.push_back(s.turn);
	b.tint = kSack;
	b.loose = true; // one stands for many: none may lie in its neighbours' shade
	for (float turn : turns)
	{
		b.aim({ 0.0f, 0.0f, 0.0f }, 0.0f, turn);
		for (int kind = 0; kind < 3; ++kind)
		{
			b.stamps.clear();
			for (size_t i = 0; i < all.size(); ++i)
				if (all[i].turn == turn && static_cast<int>(i % 3u) == kind)
					b.stamps.push_back({ b.part, all[i].at });
			if (b.stamps.empty())
				continue; // what lies nowhere has no skin
			std::sort(b.stamps.begin(), b.stamps.end(), [](const Stamp &p, const Stamp &q) { return p.move.z > q.move.z; }); // the shade is that of the first
			const float k = static_cast<float>(kind - 1), a = 0.10f * w * k, tall = h * (1.0f + 0.06f * k);
			auto ring = [&](float x, float size, float y) {
				const float e = w * 0.5f * size, z = h * 0.42f * (1.0f - size);
				return Ring{ { x, y - e * 0.72f, z }, { x, y + e * 0.72f, z }, { x, y + e, z + h * 0.42f * size }, { x, y + e * 0.56f, z + tall * size }, { x, y - e * 0.56f, z + tall * size }, { x, y - e, z + h * 0.42f * size } };
			};
			b.skin({ ring(-l * 0.5f, 0.55f, -a), ring(-l * 0.30f, 1.0f, 0.0f), ring(l * 0.30f, 1.0f, a), ring(l * 0.5f, 0.60f, a) }, true, true, 1.35f);
		}
	}
	b.loose = false;
	b.level();
	b.use(kSack);
}
// Even numbers between 0 and 1 for one of them: the same every time.
float chance(int seed, int nth)
{
	uint32_t h = static_cast<uint32_t>(seed) * 73856093u ^ static_cast<uint32_t>(nth) * 19349663u;
	h = (h ^ (h >> 13)) * 1274126177u;
	return static_cast<float>((h ^ (h >> 16)) & 0xFFFFu) / 65535.0f;
}
// Those that were blown off lie about; the lower ones stay.
std::vector<Sack> scattered(const Builder &b, const std::vector<Sack> &all, float h)
{
	const float left = b.wear == Ruined ? 0.6f : b.wear == Damaged ? 1.7f : 99.0f;
	std::vector<Sack> now;
	for (size_t i = 0; i < all.size(); ++i)
	{
		Sack s = all[i];
		const float row = s.at.z / h + 0.9f * chance(7, static_cast<int>(i));
		if (row > left)
		{
			const float a = 6.2831853f * chance(3, static_cast<int>(i)), q = 1.35f + 0.5f * chance(5, static_cast<int>(i));
			if (chance(9, static_cast<int>(i)) > 0.45f)
				continue;
			s.at = { s.at.x * q + 2.0f * std::cos(a), s.at.y * q + 2.5f * std::sin(a), 0.0f };
		}
		now.push_back(s);
	}
	return now;
}

// ---- the oil derrick ----------------------------------------------------------------------------

const float kTowerX = -11.1f, kTowerY = 8.5f, kPumpY = -13.8f;

void derrickTower(Builder &b, float g)
{
	auto half = [](float z) { return 8.2f - 4.0f * (z - 0.9f) / 40.0f; };
	auto corner = [&](int i, float z) { const float h = half(z); return V3{ kTowerX + (i == 0 || i == 3 ? h : -h), kTowerY + (i < 2 ? h : -h), z }; };
	const float level[5] = { 1.5f, 10.2f, 20.4f, 30.5f, 40.0f };
	// The floor under it: a plate, the turntable, valves on the pipe that goes down.
	b.tint = kTread;
	b.box(kTowerX - 7.6f, kTowerX + 7.6f, kTowerY - 7.6f, kTowerY + 7.6f, g - 0.1f, g + 0.55f, 0.1f);
	b.tint = kGunmetal;
	b.turned({ kTowerX, kTowerY, g + 0.5f }, { kTowerX, kTowerY, g + 1.5f }, { { 0.0f, 3.0f }, { 0.6f, 3.0f }, { 1.0f, 2.5f } }, 16);
	b.tint = { 0.45f, 0.13f, 0.08f, 0.5f, 0.1f, Smooth };
	b.turned({ kTowerX, kTowerY, g + 1.4f }, { kTowerX, kTowerY, g + 6.4f }, { { 0.0f, 1.9f }, { 0.1f, 1.9f }, { 0.12f, 1.4f }, { 0.4f, 1.4f }, { 0.42f, 2.0f }, { 0.55f, 2.0f }, { 0.57f, 1.4f }, { 0.86f, 1.4f }, { 0.88f, 1.8f }, { 1.0f, 1.8f } }, 12);
	b.rod({ kTowerX, kTowerY - 3.3f, g + 3.9f }, { kTowerX, kTowerY + 3.3f, g + 3.9f }, 0.7f, 8);
	b.tint = { 0.30f, 0.30f, 0.32f, 0.4f, 0.6f };
	b.turned({ kTowerX, kTowerY, g + 6.0f }, { kTowerX, kTowerY, 49.5f }, { { 0.0f, 0.85f }, { 0.24f, 0.85f }, { 0.245f, 1.1f }, { 0.27f, 1.1f }, { 0.275f, 0.85f }, { 0.5f, 0.85f }, { 0.505f, 1.1f }, { 0.53f, 1.1f }, { 0.535f, 0.85f }, { 0.76f, 0.85f }, { 0.765f, 1.1f }, { 0.79f, 1.1f }, { 0.795f, 0.85f }, { 0.985f, 0.85f }, { 0.985f, 1.0f }, { 1.0f, 1.0f } }, 10);
	// Four legs, what braces them, plates where they meet.
	b.tint = kMast;
	for (int i = 0; i < 4; ++i)
	{
		const V3 foot = corner(i, g);
		std::vector<Ring> leg; // in lengths, so that it can buckle
		for (float z : { g, 10.2f, 18.0f, 22.0f, 26.0f, 41.2f })
		{
			const V3 p = corner(i, z);
			leg.push_back(rectAt(p.x - 0.58f, p.x + 0.58f, p.y - 0.58f, p.y + 0.58f, z));
		}
		b.block(leg);
		b.box(foot.x - 1.2f, foot.x + 1.2f, foot.y - 1.2f, foot.y + 1.2f, g, g + 0.9f, 0.15f);
	}
	for (int i = 0; i < 4; ++i)
	{
		const int j = (i + 1) % 4;
		const V3 out = i == 0 ? kLeft : i == 1 ? kAft : i == 2 ? kRight : kFore;
		for (int k = 0; k < 5; ++k)
		{
			const V3 p = corner(i, level[k]), q = corner(j, level[k]);
			b.tint = kMast;
			strut(b, p, q, 0.75f, 0.95f);
			b.tint = kGusset;
			const V3 lean = unit(corner(i, 41.0f) - corner(i, 1.0f) + corner(j, 41.0f) - corner(j, 1.0f)), right = unit(q - p);
			for (V3 at : { p + (q - p) * 0.06f, q + (p - q) * 0.06f })
				b.plaque(at + out * 0.5f, right, lean, 1.5f, 2.4f, 0.16f, 0.05f);
			if (k == 4)
				continue;
			const V3 r = corner(i, level[k + 1]), s = corner(j, level[k + 1]);
			b.tint = kMast;
			strut(b, p, s, 0.65f, 0.8f);
			strut(b, q + out * 0.12f, r + out * 0.12f, 0.65f, 0.8f);
			const float t = half(level[k]) / (half(level[k]) + half(level[k + 1]));
			const V3 m = p + (s - p) * t + out * 0.55f;
			b.tint = kGusset;
			const V3 d = unit(right + lean), e = unit(lean - right);
			b.plaque(m, d, e, 2.5f, 2.5f, 0.2f, 0.07f);
		}
	}
	// The way up, behind.
	ladder(b, corner(1, 1.0f) * 0.5f + corner(2, 1.0f) * 0.5f + kAft * 1.0f, corner(1, 41.0f) * 0.5f + corner(2, 41.0f) * 0.5f + kAft * 1.0f, kRight, 1.9f);
	// The stage on top with what the cable runs over.
	const float t = 41.2f, h = 4.75f;
	b.tint = kMast;
	for (float side : { -1.0f, 1.0f })
	{
		b.box(kTowerX - h, kTowerX + h, kTowerY + side * h - 0.4f, kTowerY + side * h + 0.4f, t - 0.45f, t + 0.45f);
		b.box(kTowerX + side * h - 0.4f, kTowerX + side * h + 0.4f, kTowerY - h, kTowerY + h, t - 0.44f, t + 0.44f);
		b.box(kTowerX - h, kTowerX + h, kTowerY + side * 1.9f - 0.45f, kTowerY + side * 1.9f + 0.45f, t - 0.3f, t + 0.9f);
	}
	b.tint = { 0.22f, 0.22f, 0.23f, 0.6f, 0.3f };
	for (int i = -3; i <= 3; ++i)
	{
		const float at = 1.35f * static_cast<float>(i);
		b.box(kTowerX + at - 0.2f, kTowerX + at + 0.2f, kTowerY - h, kTowerY + h, t + 0.05f, t + 0.35f);
		b.box(kTowerX - h, kTowerX + h, kTowerY + at - 0.2f, kTowerY + at + 0.2f, t + 0.1f, t + 0.4f);
	}
	b.tint = kGusset;
	for (float x : { -2.6f, 2.6f })
		b.turned({ kTowerX + x, kTowerY - 0.5f, t + 1.7f }, { kTowerX + x, kTowerY + 0.5f, t + 1.7f }, { { 0.0f, 1.5f }, { 0.25f, 1.5f }, { 0.4f, 1.15f }, { 0.6f, 1.15f }, { 0.75f, 1.5f }, { 1.0f, 1.5f } }, 14);
	const V3 a = { kTowerX + h, kTowerY + h, t }, c = { kTowerX - h, kTowerY + h, t }, d = { kTowerX - h, kTowerY - h, t }, e = { kTowerX + h, kTowerY - h, t };
	for (const auto &[from, to] : { std::pair{ a, c }, std::pair{ c, d }, std::pair{ d, e }, std::pair{ e, a } })
	{
		railing(b, from, to, 3.8f, 3);
		b.tint = kGusset;
		const V3 m = (from + to) * 0.5f + kUp * 3.3f;
		bar(b, from + kUp * 0.4f, m, 0.17f);
		bar(b, to + kUp * 0.4f, m, 0.17f);
	}
}
void derrickDeck(Builder &b, float g)
{
	const float z = 6.4f, x0 = -2.4f, x1 = 16.8f, x2 = -9.6f, y0 = -3.1f, y1 = 20.8f;
	b.tint = kMast;
	for (float y : { y0, 0.3f, 8.9f, 17.4f, y1 })
		b.box(y == 8.9f ? x0 : x2, x1, y - 0.35f, y + 0.35f, z - 0.95f, z - 0.05f);
	for (float x : { x1, 7.2f, x0 })
		b.box(x - 0.35f, x + 0.35f, y0, y1, z - 0.9f, z - 0.06f);
	for (float y : { -1.4f, 19.1f })
		b.box(x2 - 0.3f, x2 + 0.3f, y - 1.7f, y + 1.7f, z - 0.9f, z - 0.06f);
	for (float x : { x0 + 0.5f, 7.2f, x1 })
		for (float y : { y0, y1 })
		{
			const float in = y > 0.0f ? -1.0f : 1.0f;
			b.box(x - 0.55f, x + 0.55f, y - 0.55f, y + 0.55f, g, z - 0.1f, 0.1f);
			strut(b, { x, y + in * 0.2f, z - 3.2f }, { x, y + in * 2.4f, z - 0.7f }, 0.4f, 0.4f);
			if (x < x1)
				strut(b, { x, y, z - 3.2f }, { x + 2.4f, y, z - 0.7f }, 0.4f, 0.4f);
			if (x > x0 + 1.0f)
				strut(b, { x, y, z - 3.2f }, { x - 2.4f, y, z - 0.7f }, 0.4f, 0.4f);
		}
	for (float y : { y0, y1 })
	{
		b.box(x2 - 0.5f, x2 + 0.5f, y - 0.5f, y + 0.5f, g, z - 0.1f, 0.1f);
		strut(b, { x2, y, g + 1.7f }, { x1, y, g + 1.7f }, 0.3f, 0.3f);
	}
	b.tint = { 0.15f, 0.14f, 0.13f, 0.6f, 0.3f }; // a floor of bars to see through
	const float gap = 1.71f;
	auto bars = [&](float ax0, float ax1, float ay0, float ay1) {
		std::vector<Stamp> across, along;
		for (float x = ax0; x < ax1 + 0.1f; x += gap)
			across.push_back({ b.part, { x, 0.0f, 0.0f } });
		for (float y = ay0; y < ay1 + 0.1f; y += gap)
			along.push_back({ b.part, { 0.0f, y, 0.0f } });
		b.stamps = across;
		b.box(-0.23f, 0.23f, ay0, ay1, z - 0.35f, z);
		b.stamps = along;
		b.box(ax0, ax1, -0.23f, 0.23f, z - 0.3f, z + 0.05f);
		b.use(b.tint);
	};
	bars(x0, x1, y0, y1);
	bars(x2, x0 - gap, y0, y0 + 2.0f * gap);
	bars(x2, x0 - gap, y1 - 2.0f * gap, y1);
	railing(b, { x1, y1, z }, { x2, y1, z }, 6.2f, 6);
	railing(b, { x1, 11.9f, z }, { x1, y1, z }, 6.2f, 3);
	railing(b, { x1, y0, z }, { x1, 4.5f, z }, 6.2f, 3);
	railing(b, { x2, y0, z }, { x1, y0, z }, 6.2f, 6);
	b.tint = kTin; b.tint.kind = Smooth;
	for (float y : { y0, y1 })
		for (float x : { x2, 5.0f })
			bar(b, { x, y, z }, { x + (x < 0.0f ? 5.0f : 4.0f), y, z + 3.4f }, 0.17f);
	// Steps down in front.
	b.tint = kMast;
	for (float y : { 4.7f, 11.7f })
		strut(b, { 21.3f, y, g }, { 16.9f, y, z - 0.2f }, 0.35f, 0.9f);
	b.tint = kTread;
	for (int i = 0; i < 5; ++i)
	{
		const float t = (static_cast<float>(i) + 0.6f) / 5.4f;
		b.box(20.3f - 4.4f * t, 22.0f - 4.4f * t, 4.8f, 11.6f, g + (z - g) * t - 0.3f, g + (z - g) * t, 0.08f);
	}
	b.tint = kTin; b.tint.kind = Smooth;
	for (float y : { 4.7f, 11.7f })
		for (float up : { 3.0f, 5.4f })
			bar(b, { 21.3f, y, g + up }, { 16.9f, y, z + up }, 0.17f);
	for (float y : { 4.7f, 11.7f })
		bar(b, { 21.3f, y, g }, { 21.3f, y, g + 5.5f }, 0.2f);
}
void derrickPump(Builder &b, float g)
{
	// What stands still: the wellhead, three legs, the engine.
	b.tint = kPump;
	b.box(12.9f, 19.2f, kPumpY - 3.1f, kPumpY + 3.1f, g - 0.1f, g + 1.9f, 0.3f);
	b.tint = kGunmetal;
	for (float x : { 13.9f, 18.2f })
		for (float y : { -2.1f, 2.1f })
			b.turned({ x, kPumpY + y, g + 1.8f }, { x, kPumpY + y, g + 2.35f }, { { 0.0f, 0.5f }, { 1.0f, 0.4f } }, 6);
	b.tint = kPump;
	b.turned({ 16.8f, kPumpY, g + 1.7f }, { 16.8f, kPumpY, g + 3.9f }, { { 0.0f, 2.2f }, { 0.5f, 2.2f }, { 0.54f, 1.4f }, { 0.8f, 1.4f }, { 0.82f, 1.2f }, { 1.0f, 1.2f }, { 1.0f, 0.75f } }, 8, false);
	b.tint = kBore;
	b.plate(round(16.8f, kPumpY, 1.0f, 10), g + 3.3f, g + 3.6f);
	b.tint = { 0.30f, 0.30f, 0.31f, 0.5f, 0.4f, Smooth }; // where the oil goes
	pipe(b, { { 16.8f, kPumpY + 1.0f, g + 2.9f }, { 16.8f, -8.4f, g + 2.9f }, { 16.8f, -8.4f, g + 0.7f }, { 4.0f, -8.4f, g + 0.7f }, { 4.0f, -5.4f, g + 0.7f }, { -1.0f, -5.4f, g + 0.7f }, { -1.0f, -5.4f, g - 0.3f } }, 0.5f, 8);

	b.tint = kPump;
	strut(b, { 6.0f, kPumpY, g }, { 1.0f, kPumpY, 15.2f }, 1.9f, 1.4f);
	for (float side : { -1.0f, 1.0f })
	{
		strut(b, { -6.0f, kPumpY + side * 5.9f, g }, { 0.0f, kPumpY + side * 1.2f, 15.0f }, 1.4f, 1.8f);
		b.box(-7.4f, -4.7f, kPumpY + side * 5.9f - 1.3f, kPumpY + side * 5.9f + 1.3f, g - 0.1f, g + 0.7f, 0.15f);
		strut(b, { -3.6f, kPumpY + side * 4.0f, 6.9f }, { 4.1f, kPumpY + side * 0.4f, 6.9f }, 0.7f, 0.7f);
	}
	strut(b, { -3.6f, kPumpY - 4.0f, 6.9f }, { -3.6f, kPumpY + 4.0f, 6.9f }, 0.7f, 0.7f);
	b.box(4.6f, 7.4f, kPumpY - 1.6f, kPumpY + 1.6f, g - 0.1f, g + 0.7f, 0.15f);
	b.box(-1.9f, 2.7f, kPumpY - 2.2f, kPumpY + 2.2f, 14.0f, 15.6f, 0.25f);

	b.tint = kPumpDark;
	b.box(-17.5f, -9.4f, kPumpY - 3.2f, kPumpY + 3.2f, g - 0.1f, 5.3f, 0.3f);
	b.tint = kPump;
	b.box(-17.7f, -9.2f, kPumpY - 3.4f, kPumpY + 3.4f, 5.1f, 5.7f, 0.15f);
	b.plate({ { -15.9f, kPumpY - 2.5f }, { -11.0f, kPumpY - 2.5f }, { -11.0f, kPumpY + 2.5f }, { -15.9f, kPumpY + 2.5f } }, 5.6f, 8.0f, 0.3f, 0.5f);
	b.tint = kPumpDark;
	b.louvre({ -17.5f, kPumpY, 3.2f }, kOnBack, kUp, 4.8f, 2.8f, 5, 0.25f);
	b.louvre({ -9.4f, kPumpY, 3.2f }, kOnFront, kUp, 4.8f, 2.8f, 5, 0.25f);
	b.tint = kGunmetal;
	b.turned({ -10.9f, kPumpY - 1.4f, 5.6f }, { -10.9f, kPumpY - 1.4f, 9.8f }, { { 0.0f, 0.4f }, { 0.4f, 0.4f }, { 0.42f, 0.6f }, { 0.85f, 0.6f }, { 0.87f, 0.35f }, { 1.0f, 0.35f } }, 8);
	b.rod({ -13.8f, kPumpY - 5.2f, 7.2f }, { -13.8f, kPumpY + 5.2f, 7.2f }, 0.75f, 10);

	const Aside aside(b);
	// The two cranks with their weights.
	b.on("HAMMERS", "HAMMERS");
	const Line fan = { { -17.6f, 8.2f }, { -17.0f, 6.0f }, { -14.9f, 4.95f }, { -12.4f, 4.95f }, { -10.3f, 6.1f }, { -9.75f, 8.2f }, { -11.3f, 10.6f }, { -12.6f, 11.9f }, { -14.6f, 12.05f }, { -16.2f, 10.8f } };
	for (float side : { -1.0f, 1.0f })
	{
		const float y = -13.65f + side * 4.55f, out = y + side * 0.85f;
		const V3 right = side > 0.0f ? kOnLeft : kFore;
		b.tint = kPump;
		b.slab(fan, y - 0.75f, y + 0.75f, 0.2f);
		b.tint = kPumpDark;
		b.plaque({ -13.7f, out - side * 0.1f, 6.7f }, right, kUp, { { -3.0f, 0.3f }, { -2.4f, -0.9f }, { -0.9f, -1.35f }, { 0.9f, -1.35f }, { 2.4f, -0.9f }, { 3.0f, 0.3f } }, 0.3f, 0.12f);
		b.tint = kGunmetal;
		b.turned({ -13.8f, y - side * 0.7f, 7.6f }, { -13.8f, out + side * 0.3f, 7.6f }, { { 0.0f, 0.95f }, { 0.85f, 0.95f }, { 1.0f, 0.7f } }, 10);
		b.turned({ -13.8f, y - side * 0.7f, 10.4f }, { -13.8f, out + side * 0.2f, 10.4f }, { { 0.0f, 0.75f }, { 0.85f, 0.75f }, { 1.0f, 0.5f } }, 10);
	}
	// Rods in sleeves between them and the beam.
	b.on("SLEEVES", "CYLINDER06");
	for (float y : { -17.1f, -10.3f })
	{
		b.tint = { 0.22f, 0.32f, 0.31f, 0.4f, 0.3f, Smooth };
		b.turned({ -13.7f, y, 9.6f }, { -13.7f, y, 18.0f }, { { 0.0f, 0.95f }, { 0.12f, 0.95f }, { 0.13f, 0.75f }, { 0.55f, 0.75f }, { 0.56f, 0.95f }, { 0.68f, 0.95f }, { 0.69f, 0.75f }, { 0.92f, 0.75f }, { 0.93f, 0.98f }, { 1.0f, 0.98f } }, 12);
	}
	b.on("RODS", "CYLINDER02");
	b.tint = kSteel;
	for (float y : { -17.1f, -10.3f })
		b.turned({ -13.6f, y, 12.0f }, { -13.6f, y, 20.3f }, { { 0.0f, 0.5f }, { 0.86f, 0.5f }, { 0.87f, 0.85f }, { 1.0f, 0.85f } }, 10);
	// The beam that nods: an iron girder with the horse's head in front.
	b.on("BEAM", "OILDERRICK");
	b.aim({ 0.4f, kPumpY, 17.1f }, -8.4f);
	b.tint = kPump;
	b.box(-14.6f, 13.2f, -1.3f, 1.3f, 1.35f, 1.8f, 0.08f);
	b.box(-14.6f, 13.2f, -1.3f, 1.3f, -1.6f, -1.15f, 0.08f);
	b.box(-14.5f, 13.0f, -0.55f, 0.55f, -1.2f, 1.4f);
	b.tint = kPumpDark;
	for (int i = 0; i < 7; ++i)
		if (i != 3 && i != 4)
			b.box(-12.4f + 3.9f * static_cast<float>(i) - 0.15f, -12.4f + 3.9f * static_cast<float>(i) + 0.15f, -1.2f, 1.2f, -1.2f, 1.4f);
	b.tint = kPump;
	b.box(-15.4f, -11.6f, -1.75f, 1.75f, -2.3f, 2.2f, 0.25f);
	b.level();
	b.box(-15.0f, -12.2f, -18.6f, -8.9f, 18.9f, 21.1f, 0.3f);
	b.box(-1.5f, 2.3f, kPumpY - 2.3f, kPumpY + 2.3f, 15.7f, 19.1f, 0.3f);
	b.turned({ 0.4f, -18.7f, 17.1f }, { 0.4f, -9.2f, 17.1f }, { { 0.0f, 1.55f }, { 0.04f, 1.75f }, { 0.18f, 1.75f }, { 0.2f, 1.45f }, { 0.8f, 1.45f }, { 0.82f, 1.75f }, { 0.96f, 1.75f }, { 1.0f, 1.55f } }, 12);
	b.tint = kGunmetal;
	b.turned({ 0.4f, -18.8f, 17.1f }, { 0.4f, -9.1f, 17.1f }, { { 0.0f, 1.2f }, { 1.0f, 1.2f } }, 12);
	b.tint = kPump;
	b.slab({ { 13.4f, 10.2f }, { 15.3f, 11.5f }, { 16.7f, 14.6f }, { 17.25f, 18.6f }, { 15.1f, 20.8f }, { 12.6f, 19.9f }, { 11.6f, 14.5f }, { 12.1f, 11.2f } }, -15.35f, -12.25f, 0.25f);
	b.tint = kPumpDark;
	for (float side : { -1.0f, 1.0f })
		b.plaque({ 14.4f, kPumpY + side * 1.55f, 15.9f }, side > 0.0f ? kOnLeft : kFore, kUp, side > 0.0f ? Line{ { -1.6f, 1.9f }, { -1.1f, -1.5f }, { 0.6f, -3.3f }, { 1.4f, -2.8f }, { 1.6f, 2.6f }, { -0.4f, 3.1f } } : Line{ { -1.4f, -2.8f }, { -0.6f, -3.3f }, { 1.1f, -1.5f }, { 1.6f, 1.9f }, { 0.4f, 3.1f }, { -1.6f, 2.6f } }, 0.16f, 0.06f);
	// The team's: the head's crest and the beam's hind end.
	b.on("TEAM", "HOUSECOLOR01");
	b.tint = kTeam;
	b.slab({ { 16.4f, 17.0f }, { 17.45f, 17.0f }, { 17.55f, 18.8f }, { 15.15f, 21.25f }, { 12.2f, 20.15f }, { 12.0f, 18.4f } }, -15.55f, -12.05f, 0.12f);
	b.aim({ 0.4f, kPumpY, 17.1f }, -8.4f);
	b.box(-15.6f, -9.4f, -1.95f, 1.95f, 1.0f, 2.75f, 0.2f);
	b.level();
	b.on("CABLE", "CABLE");
	b.tint = kSteel;
	b.turned({ 16.8f, kPumpY, -8.6f }, { 16.8f, kPumpY, 18.3f }, { { 0.0f, 0.42f }, { 0.66f, 0.42f }, { 0.665f, 0.8f }, { 0.70f, 0.8f }, { 0.705f, 0.3f }, { 1.0f, 0.3f } }, 8);
}
void derrick(Builder &b)
{
	begin(b);
	b.gives(7.0f, 11.0f, 11.0f);
	b.gives(-19.0f, 19.5f, 6.0f);
	const float g = 0.9f;
	b.tint = kSand;
	b.plates = 1.7f;
	b.plate(rect(-22.9f, 22.9f, -22.0f, 22.0f), 0.0f, g, 0.35f);
	b.plates = 0.62f;
	b.tint = kFlags;
	b.box(-19.2f, 20.5f, -20.2f, -7.1f, g - 0.2f, g + 0.14f);
	b.plates = 1.25f;
	// The tower does not sink in: it buckles half way up and leans over.
	const float bend = b.wear == Ruined ? 1.0f : b.wear == Damaged ? 0.12f : 0.0f;
	b.smokes({ kTowerX - 2.0f, kTowerY + 3.0f, 22.0f }, 15.0f);
	b.rooted = false;
	if (bend > 0.0f)
		b.fit = [bend](V3 p) {
			const float up = std::max(p.z - 21.0f, 0.0f), q = (p.z - 21.0f) / 5.0f, in = 1.0f - 0.24f * bend * std::exp(-q * q);
			return V3{ kTowerX + (p.x - kTowerX) * in - bend * up * 0.30f, kTowerY + (p.y - kTowerY) * in + bend * up * 0.20f, p.z - bend * up * (0.10f + 0.035f * (p.y - kTowerY) / 8.0f) };
		};
	derrickTower(b, g);
	b.fit = nullptr;
	b.rooted = true;
	derrickDeck(b, g);
	derrickPump(b, g);
	drums(b, { { 18.7f, 2.3f, g }, { -12.2f, 19.3f, g }, { 5.6f, 14.8f, 6.4f }, { 1.5f, 17.9f, 6.4f }, { 0.3f, 5.5f, 6.4f } }, 2.1f, 6.6f, kDrumGreen, kDrumGreen);
	b.tint = kWhiteTin;
	b.turned({ 18.45f, 16.9f, g }, { 18.45f, 16.9f, 31.2f }, { { 0.0f, 0.85f }, { 0.02f, 0.85f }, { 0.025f, 0.42f }, { 0.985f, 0.3f }, { 0.985f, 0.5f }, { 1.0f, 0.2f } }, 8);
}
// The four warning lamps on the stage: they are only there while it works.
void derrickLamps(Builder &b)
{
	begin(b);
	const char *joint[4] = { "REDLIGHT01", "REDLIGHT02", "REDLIGHT03", "REDLIGHT04" }, *lens[4] = { "LAMP1", "LAMP2", "LAMP3", "LAMP4" };
	const V3 at[4] = { { -6.5f, 3.8f, 45.0f }, { -15.7f, 3.8f, 45.0f }, { -6.5f, 13.1f, 45.0f }, { -15.7f, 13.1f, 45.0f } };
	for (int i = 0; i < 4; ++i)
	{
		b.on(joint[i], joint[i]);
		b.tint = kGunmetal;
		b.turned(at[i] - kUp * 0.4f, at[i] + kUp * 0.25f, { { 0.0f, 0.55f }, { 0.4f, 0.8f }, { 1.0f, 0.8f } }, 10);
		b.on(lens[i], joint[i], nullptr, Light);
		b.tint = { 0.95f, 0.10f, 0.05f, 0.9f, 0.0f, Glow };
		b.turned(at[i] + kUp * 0.2f, at[i] + kUp * 1.5f, { { 0.0f, 0.62f }, { 0.6f, 0.6f }, { 0.9f, 0.35f }, { 1.0f, 0.0f } }, 10, false);
	}
}
// What flies from the pole of whoever holds such a place: a yellow cloth with a spanner, black dashes
// round its edge, and the team's streamer below.
void holdersFlag(Builder &b)
{
	begin(b);
	struct Strip { const char *part, *joint; V3 from, to; float low0, high0, low1, high1; };
	auto sheet = [&](const Strip &s, float out) {
		const V3 n = unit(cross(kUp, s.to - s.from)) * out;
		auto end = [&](V3 p, float low, float high) { return Ring{ V3{ p.x, p.y, low } - n, V3{ p.x, p.y, low } + n, V3{ p.x, p.y, high } + n, V3{ p.x, p.y, high } - n }; };
		b.block({ end(s.from, s.low0, s.high0), end(s.to, s.low1, s.high1) });
	};
	const V3 a = { 18.4f, 16.6f, 0.0f }, c = { 16.9f, 12.7f, 0.0f }, d = { 16.2f, 9.1f, 0.0f }, e = { 17.4f, 5.8f, 0.0f };
	const Strip cloth[3] = { { "FLAG01A", "FLAG01A", a, c, 23.7f, 30.7f, 23.4f, 30.6f }, { "FLAG01B", "FLAG01B", c, d, 23.4f, 30.6f, 22.4f, 30.0f }, { "FLAG01C", "FLAG01C", d, e, 22.4f, 30.0f, 21.7f, 28.8f } };
	const Tint yellow = { 0.82f, 0.64f, 0.05f, 0.9f, 0.0f, Cloth, 0.76f, 0.59f, 0.045f, 0.5f }, black = { 0.06f, 0.055f, 0.05f, 0.9f };
	Line spanner; // one half of it, then the same turned round; it lies aslant
	for (float way : { 1.0f, -1.0f })
		for (P2 p : { P2{ 0.30f, 1.2f }, P2{ 0.80f, 1.6f }, P2{ 0.88f, 2.3f }, P2{ 0.42f, 2.7f }, P2{ 0.36f, 1.95f }, P2{ -0.36f, 1.95f }, P2{ -0.42f, 2.7f }, P2{ -0.88f, 2.3f }, P2{ -0.80f, 1.6f }, P2{ -0.30f, 1.2f } })
			spanner.push_back({ way * (p.x * 0.92f - p.y * 0.39f), way * (p.y * 0.92f + p.x * 0.39f) });
	for (int i = 0; i < 3; ++i)
	{
		const Strip &s = cloth[i];
		b.on(s.part, s.joint);
		b.tint = yellow;
		sheet(s, 0.07f);
		b.tint = black;
		const float edge = 0.6f;
		auto patch = [&](float t0, float t1, float k0, float k1) { // a piece of the strip: along it, up it
			auto up = [&](float t, float k) { const float low = s.low0 + (s.low1 - s.low0) * t, high = s.high0 + (s.high1 - s.high0) * t; return low + (high - low) * k; };
			const V3 along = s.to - s.from;
			sheet({ s.part, s.joint, s.from + along * t0, s.from + along * t1, up(t0, k0), up(t0, k1), up(t1, k0), up(t1, k1) }, 0.12f);
		};
		const float rim = edge / 7.2f;
		for (int k = 0; k < 4; ++k)
		{
			const float t = 0.25f * static_cast<float>(k) + 0.06f;
			patch(t, t + 0.13f, 0.0f, rim);
			patch(t, t + 0.13f, 1.0f - rim, 1.0f);
		}
		for (int k = 0; k < 5 && i != 1; ++k)
		{
			const float z = 0.13f + 0.165f * static_cast<float>(k);
			patch(i == 0 ? 0.0f : 0.83f, i == 0 ? 0.17f : 1.0f, z, z + 0.08f);
		}
		if (i == 1)
			for (float side : { -1.0f, 1.0f })
			{
				const V3 along = unit(s.to - s.from), n = unit(cross(kUp, along)) * side;
				b.plaque((s.from + s.to) * 0.5f + V3{ 0.0f, 0.0f, 26.6f } + n * 0.09f, cross(kUp, n), kUp, spanner, 0.05f);
			}
	}
	const Strip band[3] = { { "HOUSECOLOR04", "HOUSECOLOR04", a, { 17.9f, 12.4f, 0.0f }, 14.7f, 21.9f, 14.7f, 21.8f }, { "HOUSECOLOR02", "HOUSECOLOR02", { 17.9f, 12.4f, 0.0f }, { 16.1f, 9.2f, 0.0f }, 14.7f, 21.8f, 14.8f, 21.4f }, { "HOUSECOLOR03", "HOUSECOLOR03", { 16.1f, 9.2f, 0.0f }, { 14.0f, 6.5f, 0.0f }, 14.8f, 21.4f, 14.9f, 21.2f } };
	for (const Strip &s : band)
	{
		b.on(s.part, s.joint);
		b.tint = kTeam;
		sheet(s, 0.08f);
	}
}

// ---- the artillery platform ---------------------------------------------------------------------

Line hexagon(float r) { return round(0.0f, 0.0f, r, 6, 30.0f); }

void artilleryPlatform(Builder &b)
{
	begin(b);
	b.gives(15.0f, 15.0f, 9.0f);
	b.gives(-14.0f, -15.0f, 9.0f);
	const float g = 0.6f;
	b.tint = { 0.40f, 0.34f, 0.26f, 0.95f, 0.0f, Ground };
	b.plates = 2.0f;
	b.box(-22.0f, 22.0f, -22.0f, 22.0f, 0.0f, g);
	b.plates = 1.25f;
	// Sandbags all round: two courses along, one across on top, on a bank of earth.
	b.tint = kSackShade;
	for (float side : { -1.0f, 1.0f })
	{
		b.box(-21.6f, 21.6f, side > 0.0f ? 19.8f : -21.6f, side > 0.0f ? 21.6f : -19.8f, 0.0f, 3.4f);
		b.box(side > 0.0f ? 19.8f : -21.6f, side > 0.0f ? 21.6f : -19.8f, -19.8f, 19.8f, 0.0f, 3.39f);
	}
	{
		std::vector<Sack> along, across;
		const float l = 3.9f;
		for (int side = 0; side < 4; ++side)
		{
			const bool x = side < 2;
			const float s = (side & 1) ? 1.0f : -1.0f;
			for (int row = 0; row < 2; ++row)
				for (int i = 0; i < 11; ++i)
				{
					const float t = -20.0f + l * 1.02f * static_cast<float>(i) + (row ? 0.4f : 0.0f), out = s * (21.75f - 0.55f * static_cast<float>(row));
					along.push_back({ x ? V3{ t, out, 1.6f * static_cast<float>(row) } : V3{ out, t, 1.6f * static_cast<float>(row) }, (x ? 0.0f : -90.0f) + (s > 0.0f ? 0.0f : 180.0f) });
				}
			for (int i = 0; i < 18; ++i)
			{
				const float t = -20.6f + 2.42f * static_cast<float>(i);
				if (!x && (i == 0 || i == 17))
					continue;
				across.push_back({ x ? V3{ t, s * 20.6f, 3.1f } : V3{ s * 20.6f, t, 3.1f }, x ? 90.0f : 0.0f });
			}
		}
		sacks(b, along, l * 1.1f, 2.5f, 1.95f);
		sacks(b, across, 3.5f, 2.6f, 1.75f);
	}
	// The tower: six sides, steel plates below, a skirt of them over the gallery, cast walls behind girders.
	b.tint = { 0.29f, 0.30f, 0.27f, 0.6f, 0.2f, Painted, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f };
	b.loft({ flat(hexagon(17.3f), 0.0f), flat(hexagon(17.3f), 5.0f) }, false, false);
	b.tint = kMudWall;
	b.loft({ flat(hexagon(17.5f), 3.6f), flat(hexagon(18.2f), 4.0f), flat(hexagon(18.2f), 7.0f), flat(hexagon(17.4f), 7.4f) }, false, false);
	b.tint = { 0.27f, 0.26f, 0.225f, 0.6f, 0.2f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f };
	b.loft({ flat(hexagon(18.9f), 6.9f), flat(hexagon(18.9f), 7.3f), flat(hexagon(13.6f), 11.4f) }, false, false);
	b.tint = kMudWall;
	b.loft({ flat(hexagon(13.2f), 11.0f), flat(hexagon(13.2f), 26.0f) }, false, false);
	b.tint = kCream;
	b.loft({ flat(hexagon(13.1f), 25.7f), flat(hexagon(14.8f), 26.2f), flat(hexagon(14.8f), 27.7f), flat(hexagon(14.5f), 28.0f), flat(hexagon(12.9f), 28.0f), flat(hexagon(12.6f), 27.7f), flat(hexagon(12.6f), 24.4f) }, false, false);
	b.tint = { 0.27f, 0.22f, 0.17f, 0.95f, 0.0f, Ground };
	++b.shape;
	b.face(flat(hexagon(12.8f), 24.5f));
	for (int i = 0; i < 6; ++i)
	{
		const float turn = 60.0f * static_cast<float>(i);
		b.aim({ 0.0f, 0.0f, 0.0f }, 0.0f, turn);
		const float lower = 17.3f * 0.866f, skirt0 = 18.9f * 0.866f, skirt1 = 13.6f * 0.866f, wall = 13.2f * 0.866f, face = wall + 1.05f;
		// Below: slits with lids, or the way in.
		if (i == 3)
			door(b, { lower, 0.0f, g }, kOnFront, 4.4f, 3.0f, kIron);
		else
			for (float y : { -4.0f, 4.0f })
			{
				b.tint = kIron;
				b.plaque({ lower, y, 2.4f }, kOnFront, kUp, 4.2f, 1.5f, 0.3f, 0.1f);
				b.tint = kBore;
				b.plaque({ lower + 0.3f, y, 2.4f }, kOnFront, kUp, 3.4f, 0.8f, 0.05f);
				lit(b, { lower + 0.36f, y, 2.4f }, kOnFront, kUp, 3.2f, 0.6f);
			}
		const V3 down = { skirt1 - skirt0, 0.0f, 4.1f };
		b.tint = { 0.22f, 0.215f, 0.19f, 0.6f, 0.3f }; // straps over the skirt
		b.stamps.clear();
		for (int k = -3; k <= 3; ++k)
			b.stamps.push_back({ b.part, b.turnedTo({ 0.0f, 2.1f * static_cast<float>(k), 0.0f }) });
		b.plaque({ (skirt0 + skirt1) * 0.5f, 0.0f, 9.35f }, kOnFront, down, 0.3f, 5.4f, 0.16f, 0.05f);
		b.use(kGirder);
		// The girders.
		for (float z : { 15.4f, 17.3f, 18.4f, 23.6f, 25.4f })
			b.box(face - 0.24f, face + 0.24f, -6.3f, 6.3f, z - 0.24f, z + 0.24f);
		b.box(face - 0.22f, face + 0.22f, -0.24f, 0.24f, 11.4f, 25.3f);
		b.tint = { 0.30f, 0.30f, 0.31f, 0.5f, 0.3f };
		for (float side : { -1.0f, 1.0f })
		{
			strut(b, { face, 0.0f, 23.5f }, { face, side * 6.3f, 18.6f }, 0.4f, 0.5f);
			strut(b, { face, 0.0f, 15.2f }, { face, side * 5.4f, 11.6f }, 0.4f, 0.5f);
		}
		// The post on the corner.
		b.aim({ 0.0f, 0.0f, 0.0f }, 0.0f, turn + 30.0f);
		b.tint = { 0.56f, 0.49f, 0.38f, 0.88f, 0.0f, Concrete };
		b.slab({ { 17.0f, 0.2f }, { 19.3f, 0.2f }, { 19.3f, 7.6f }, { 15.4f, 11.7f }, { 15.4f, 29.0f }, { 14.3f, 29.4f }, { 13.4f, 29.4f }, { 13.4f, 10.9f }, { 17.0f, 7.2f } }, -0.75f, 0.75f, 0.18f);
	}
	b.level();
	// The gun's own footing in the pit, a ring of shells round it.
	b.tint = kMudWall;
	b.turned({ 0.0f, 0.0f, 24.3f }, { 0.0f, 0.0f, 26.7f }, { { 0.0f, 6.6f }, { 0.8f, 6.3f }, { 1.0f, 6.0f } }, 12);
	b.stamps.clear();
	for (int i = 0; i < 7; ++i)
		b.stamps.push_back({ b.part, { -8.6f + 0.1f * static_cast<float>(i), -4.2f + 1.4f * static_cast<float>(i), 24.5f } });
	b.tint = kBronze;
	b.turned({ 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 3.0f }, { { 0.0f, 0.55f }, { 0.62f, 0.55f }, { 0.8f, 0.42f }, { 1.0f, 0.05f } }, 8);
	b.use(kTread);
	// Behind: a ramp of chequer plate.
	b.box(-19.4f, -8.0f, 6.0f, 17.4f, 0.4f, 1.5f, 0.15f);
	b.tint = { 0.66f, 0.66f, 0.70f, 0.4f, 0.4f };
	for (int way = 0; way < 2; ++way)
	{
		b.stamps.clear();
		for (int i = 0; i < 9; ++i)
			for (int k = 0; k < 9; ++k)
				if (((i + k) & 1) == way)
					b.stamps.push_back({ b.part, { -18.9f + 1.3f * static_cast<float>(i), 6.5f + 1.3f * static_cast<float>(k), 1.5f } });
		b.plaque({ 0.0f, 0.0f, 0.0f }, way ? V3{ 1.0f, 1.0f, 0.0f } : V3{ 1.0f, -1.0f, 0.0f }, way ? V3{ -1.0f, 1.0f, 0.0f } : V3{ 1.0f, 1.0f, 0.0f }, { { -0.68f, 0.0f }, { 0.0f, -0.2f }, { 0.68f, 0.0f }, { 0.0f, 0.2f } }, 0.1f);
	}
	b.use(kMast);
	b.tint = kMast;
	b.box(-19.6f, -7.8f, 17.2f, 17.7f, 0.4f, 1.7f, 0.1f);
	b.box(-19.7f, -19.2f, 6.0f, 17.6f, 0.4f, 1.7f, 0.1f);
	drums(b, { { 16.2f, 12.6f, g }, { 11.7f, 16.4f, g }, { 17.0f, -15.8f, g }, { -11.5f, -16.4f, g } }, 2.05f, 6.0f, kDrumGreen, kDrumGreen);
	b.tint = kCream;
	b.turned({ 18.45f, 16.9f, g }, { 18.45f, 16.9f, 31.2f }, { { 0.0f, 0.95f }, { 0.03f, 0.95f }, { 0.035f, 0.5f }, { 0.985f, 0.38f }, { 0.985f, 0.55f }, { 1.0f, 0.2f } }, 8);

	// The team's cloth over the parapet.
	b.on("TEAM", "HOUSECOLOR01");
	b.tint = kTeam;
	b.aim({ 0.0f, 0.0f, 0.0f }, 0.0f, -60.0f);
	{
		const float in = 12.6f * 0.866f, out = 14.8f * 0.866f;
		b.slab({ { in - 0.45f, 25.2f }, { in - 0.05f, 25.2f }, { in + 0.1f, 28.05f }, { out - 0.1f, 28.05f }, { out + 0.05f, 25.6f }, { out + 0.35f, 23.4f }, { out + 0.75f, 23.4f }, { out + 0.5f, 26.6f }, { out + 0.4f, 28.55f }, { in - 0.3f, 28.55f } }, 0.6f, 5.6f);
	}
	b.level();

	// The mounting.
	b.on("TURRET", "TURRET01");
	const Tint pale = { 0.60f, 0.585f, 0.54f, 0.45f, 0.15f, Painted, 0.0f, 0.0f, 0.0f, 0.0f, 0.2f }, bright = { 0.66f, 0.65f, 0.63f, 0.35f, 0.5f, Smooth };
	b.tint = pale;
	b.loft({ flat(round(0.1f, 0.0f, 7.5f, 6, 30.0f), 26.8f), flat(round(0.1f, 0.0f, 7.5f, 6, 30.0f), 27.6f), flat(round(0.1f, 0.0f, 6.6f, 6, 30.0f), 28.5f) });
	for (float side : { -1.0f, 1.0f })
	{
		const float y = side * 3.65f;
		const V3 right = side > 0.0f ? kOnLeft : kFore;
		b.tint = pale;
		b.slab({ { -4.4f, 28.3f }, { 4.4f, 28.3f }, { 4.0f, 29.8f }, { 2.4f, 31.8f }, { 1.9f, 34.6f }, { 0.9f, 35.4f }, { -0.8f, 35.4f }, { -1.7f, 34.6f }, { -2.3f, 31.6f } }, y - 0.75f, y + 0.75f, 0.2f);
		b.box(-4.6f, -0.2f, std::min(side * 4.4f, side * 6.3f), std::max(side * 4.4f, side * 6.3f), 28.0f, 30.4f, 0.2f);
		b.tint = kIron;
		b.louvre({ -2.4f, side * 6.3f, 29.2f }, right, kUp, 3.4f, 1.6f, 4, 0.2f);
		b.tint = kGunmetal;
		b.turned({ 0.2f, side * 4.2f, 33.3f }, { 0.2f, side * 5.5f, 33.3f }, { { 0.0f, 1.75f }, { 0.4f, 1.75f }, { 0.45f, 1.2f }, { 1.0f, 1.0f } }, 12);
		b.turned({ 3.4f, side * 5.0f, 30.8f }, { 3.4f, side * 5.4f, 30.8f }, { { 0.0f, 1.1f }, { 0.5f, 1.1f }, { 1.0f, 0.95f } }, 12);
		b.rod({ 3.4f, side * 4.2f, 30.8f }, { 3.4f, side * 5.6f, 30.8f }, 0.2f, 6);
	}
	// The gun, its cradle, sight and recoil gear.
	b.on("GUN", "TURRETEL");
	b.aim({ 0.2f, 0.1f, 33.4f }, 3.4f);
	b.tint = bright;
	b.turned({ -6.2f, 0.0f, 0.3f }, { 11.0f, 0.0f, 0.3f }, { { 0.0f, 1.9f }, { 0.02f, 2.25f }, { 0.1f, 2.3f }, { 0.34f, 2.3f }, { 0.36f, 1.95f }, { 0.62f, 1.75f }, { 0.63f, 1.45f }, { 0.78f, 1.4f }, { 0.785f, 2.1f }, { 0.83f, 2.1f }, { 0.835f, 1.35f }, { 1.0f, 1.3f } }, 18);
	b.tint = kGunmetal;
	b.turned({ -6.5f, 0.0f, 0.3f }, { -6.0f, 0.0f, 0.3f }, { { 0.0f, 1.2f }, { 0.4f, 1.5f }, { 1.0f, 1.5f } }, 12);
	b.box(-6.7f, -6.3f, -1.3f, -0.8f, -0.4f, 1.6f, 0.08f);
	b.tint = pale;
	b.box(-3.6f, 3.0f, -2.9f, 2.9f, -1.9f, -0.6f, 0.25f);
	b.tint = kGunmetal;
	b.turned({ -1.5f, 0.0f, -2.0f }, { 8.6f, 0.0f, -1.7f }, { { 0.0f, 0.8f }, { 0.62f, 0.8f }, { 0.63f, 0.5f }, { 1.0f, 0.5f } }, 10);
	b.box(7.0f, 7.9f, -0.55f, 0.55f, -2.3f, -0.6f, 0.1f);
	b.box(-1.0f, 1.2f, -2.9f, -1.8f, 0.9f, 2.6f, 0.15f);
	b.on("SIGHT", "HOUSECOLOR02");
	b.aim({ 0.2f, 0.1f, 33.4f }, 3.4f);
	b.tint = kTeam;
	b.turned({ -1.6f, 0.35f, 3.55f }, { 5.5f, 0.35f, 3.45f }, { { 0.0f, 0.85f }, { 0.04f, 1.12f }, { 0.96f, 1.12f }, { 1.0f, 0.9f }, { 0.97f, 0.7f } }, 12, false);
	b.tint = kGlass;
	b.turned({ -1.6f, 0.35f, 3.55f }, { 5.5f, 0.35f, 3.45f }, { { 0.015f, 0.86f }, { 0.985f, 0.8f } }, 12);
	b.on("BARREL", "BARREL01");
	b.aim({ 0.2f, 0.1f, 33.4f }, 3.4f);
	b.tint = bright;
	b.turned({ 9.0f, 0.0f, 0.3f }, { 24.6f, 0.0f, 0.3f }, { { 0.0f, 1.15f }, { 0.45f, 0.98f }, { 0.455f, 1.06f }, { 0.5f, 1.06f }, { 0.505f, 0.95f }, { 0.72f, 0.88f }, { 0.725f, 0.98f }, { 0.77f, 0.98f }, { 0.775f, 0.85f }, { 1.0f, 0.8f } }, 16);
	b.tint = kGunmetal;
	b.turned({ 16.0f, 0.0f, 0.3f }, { 16.7f, 0.0f, 0.3f }, { { 0.0f, 1.1f }, { 1.0f, 1.1f } }, 16);
	b.turned({ 20.3f, 0.0f, 0.3f }, { 20.9f, 0.0f, 0.3f }, { { 0.0f, 1.02f }, { 1.0f, 1.02f } }, 16);
	b.on("MUZZLE", "HOUSECOLOR04|BARREL01");
	b.aim({ 0.2f, 0.1f, 33.4f }, 3.4f);
	b.tint = kTeam;
	b.turned({ 23.4f, 0.0f, 0.3f }, { 27.0f, 0.0f, 0.3f }, { { 0.0f, 0.85f }, { 0.04f, 1.35f }, { 0.4f, 1.4f }, { 0.42f, 1.15f }, { 0.58f, 1.15f }, { 0.6f, 1.4f }, { 0.92f, 1.35f }, { 1.0f, 1.1f }, { 1.0f, 0.8f }, { 0.6f, 0.7f } }, 14, false);
	b.tint = kBore;
	b.turned({ 25.4f, 0.0f, 0.3f }, { 25.6f, 0.0f, 0.3f }, { { 0.0f, 0.78f }, { 1.0f, 0.0f } }, 12, false);
}

// ---- cars ---------------------------------------------------------------------------------------

const Tint kTrimBlack = { 0.085f, 0.085f, 0.09f, 0.65f }, kChrome = { 0.70f, 0.70f, 0.72f, 0.22f, 0.7f }, kAlloy = { 0.86f, 0.86f, 0.89f, 0.35f, 0.15f }, kTailRed = { 0.60f, 0.04f, 0.03f, 0.15f }, kAmber = { 0.92f, 0.48f, 0.05f, 0.2f },
	kPlate = { 0.80f, 0.80f, 0.76f, 0.5f }, kBroken = { 0.015f, 0.015f, 0.02f, 0.8f };

// Flattened: what a tank did to it. Which end, or all of it.
enum Crush { Sound, Front, Back, All };

struct Car
{
	const char *joint;
	float nose, tail, half;                  // from bumper to bumper; half its width
	float sill, belt, roof;                  // heights of its underside, its waist, its roof
	float front, rear, wheel;                // the axles, the wheels' radius
	Line top;                                // the body's upper edge between the bumpers, from the nose to the tail
	float screen0, screen1, back1, back0;    // the windscreen's foot and top, the rear window's top and foot
	float pillar, last;                      // between the doors; behind the side windows
	Tint paint, lids, roofPaint, doors, hub; // lids: over the engine and the boot
	bool four;                               // doors
	Tint bumper;
	bool grille = true;                      // or just a slit under round lamps
	float post = 0.34f;                      // between the side windows
	bool frail = false;                      // if it was hit, all its windows are gone
};
V3 crushed(V3 p, Crush how, const Car &c)
{
	const float span = c.nose - c.tail;
	float k = 0.0f;
	if (how == Front)
		k = 0.54f * std::clamp((p.x - (c.tail + span * 0.26f)) / (span * 0.74f), 0.0f, 1.0f);
	if (how == Back)
		k = 0.54f * std::clamp(((c.nose - span * 0.32f) - p.x) / (span * 0.68f), 0.0f, 1.0f);
	if (how == All)
		k = 0.56f + 0.03f * std::sin(p.x * 0.6f);
	const float dent = p.z > c.belt + 0.2f ? 0.0f : k * 0.35f * std::sin(p.x * 1.3f + p.y * 0.9f) * std::clamp(p.z / c.belt, 0.0f, 1.0f);
	return { p.x + k * 0.5f * std::sin(p.y * 0.7f + p.z), p.y * (1.0f + 0.32f * k), p.z * (1.0f - k) + dent };
}
// A wheel, its outer face to the left at m.y + half its width, with five spokes.
void wheel(Builder &b, V3 m, float r, float width, Tint hub)
{
	b.tyre(m, r / 0.945f, width, 0, kTrimBlack);
	b.tint = hub;
	b.turned({ m.x, m.y + width * 0.34f, m.z }, { m.x, m.y + width * 0.5f, m.z }, { { 0.0f, r * 0.64f }, { 1.0f, r * 0.68f }, { 1.0f, r * 0.60f }, { 0.0f, r * 0.56f } }, 18, false);
	b.tint = { hub.r * 0.55f, hub.g * 0.55f, hub.b * 0.55f, 0.5f };
	b.turned({ m.x, m.y + width * 0.3f, m.z }, { m.x, m.y + width * 0.37f, m.z }, { { 0.0f, r * 0.6f }, { 1.0f, r * 0.6f } }, 14);
	b.tint = hub;
	for (int i = 0; i < 5; ++i)
	{
		const float a = 1.2566371f * static_cast<float>(i) + 0.3f;
		strut(b, { m.x, m.y + width * 0.42f, m.z }, { m.x + r * 0.6f * std::cos(a), m.y + width * 0.42f, m.z + r * 0.6f * std::sin(a) }, width * 0.12f, r * 0.17f);
	}
	b.turned({ m.x, m.y + width * 0.3f, m.z }, { m.x, m.y + width * 0.52f, m.z }, { { 0.0f, r * 0.2f }, { 0.8f, r * 0.18f }, { 1.0f, r * 0.1f } }, 10);
}
void car(Builder &b, const Car &c, Crush how)
{
	b.metre = 0.32f;
	b.fit = [c, how](V3 p) {
		const float half = (c.nose - c.tail) * 0.5f, t = std::clamp((std::fabs(p.x - (c.nose + c.tail) * 0.5f) / half - 0.60f) / 0.4f, 0.0f, 1.0f);
		p.y *= 1.0f - 0.10f * t * t;
		return how == Sound ? p : crushed(p, how, c);
	};
	const std::string joint = how == Sound ? c.joint : "";
	const float h = c.half, r = c.wheel, arch = r * 1.2f, lean = 0.30f, flank = h - 0.12f, waist = h - 0.32f;
	const Tint glass = kGlass, gone = c.frail && how == Back ? Tint{ 0.60f, 0.60f, 0.63f, 0.4f, 0.0f, Marking, 0.40f, 0.40f, 0.44f } : kBroken; // clouded with cracks, or out
	const bool front = how == Front || how == All, back = how == Back || how == All, hit = c.frail && how != Sound;
	b.on("BODY", joint);
	const Tint lids = c.lids, scraped = { lids.r * 0.95f, lids.g * 0.95f, lids.b * 0.95f, 0.5f, 0.0f, Marking, lids.r * 0.3f, lids.g * 0.3f, lids.b * 0.32f };
	if (how != Sound) // sheet metal thrown up in folds
		for (int end = 0; end < 2; ++end)
		{
			if (!(end ? back : front))
				continue;
			const float x0 = end ? c.tail + 0.8f : c.screen0 + 0.3f, x1 = end ? c.back0 - 0.3f : c.nose - 0.8f;
			b.use(scraped);
			for (int i = 0; i < 5; ++i)
			{
				const float x = x0 + (x1 - x0) * (static_cast<float>(i) + 0.5f) / 5.0f, a = h * (0.35f + 0.5f * chance(21, i)), e = h * (0.35f + 0.5f * chance(22, i)), s = 0.9f * (chance(23, i) - 0.5f);
				float z = c.belt;
				for (size_t k = 0; k + 1 < c.top.size(); ++k)
					if (x <= c.top[k].x && x >= c.top[k + 1].x)
						z = c.top[k].y + (c.top[k + 1].y - c.top[k].y) * (x - c.top[k].x) / (c.top[k + 1].x - c.top[k].x);
				const float tall = 0.45f + 0.5f * chance(24, i);
				b.block({ { { x - 0.5f - s, -a, z - 0.2f }, { x + 0.5f - s, -a, z - 0.2f }, { x - s, -a + 0.2f, z + 0.1f } }, { { x - 0.6f, 0.4f * s, z - 0.2f }, { x + 0.6f, 0.4f * s, z - 0.2f }, { x + 0.2f, 0.4f * s, z + tall } }, { { x - 0.5f + s, e, z - 0.2f }, { x + 0.5f + s, e, z - 0.2f }, { x + s, e - 0.2f, z + 0.1f } } });
			}
		}
	// The middle, narrower than the flanks, so that lids and wings part along a seam.
	Line whole = { { c.tail + 0.25f, c.sill + 0.5f }, { c.nose - 0.35f, c.sill + 0.5f } };
	for (P2 p : c.top)
		whole.push_back(p);
	b.use(lids);
	b.slab(whole, -h + 1.35f, h - 1.35f, 0.14f);
	b.use(c.paint, true);
	Line side = { { c.tail + 0.5f, c.sill + 0.3f }, { c.rear - arch, c.sill } };
	Builder::arc(side, c.rear, c.wheel, arch, 170.0f, 10.0f, 9);
	side.push_back({ c.rear + arch, c.sill });
	side.push_back({ c.front - arch, c.sill });
	Builder::arc(side, c.front, c.wheel, arch, 170.0f, 10.0f, 9);
	side.push_back({ c.nose - 1.0f, c.sill + 0.3f });
	for (size_t i = 0; i < c.top.size(); ++i)
		side.push_back({ std::clamp(c.top[i].x, c.tail + 0.4f, c.nose - 0.7f), c.top[i].y - 0.16f });
	b.slab(side, h - 1.38f, flank, 0.2f);
	b.use(kBore);
	for (float x : { c.front, c.rear }) // the wells behind the wheels
		b.slab({ { x - arch * 0.95f, c.sill + 0.5f }, { x + arch * 0.95f, c.sill + 0.5f }, { x + arch * 0.7f, r + arch * 0.75f }, { x - arch * 0.7f, r + arch * 0.75f } }, -h + 1.3f, h - 1.3f);
	b.use(kTrimBlack, true);
	b.box(c.rear + arch, c.front - arch, h - 0.6f, h, c.sill - 0.12f, c.sill + 0.38f, 0.08f);
	if (how == Sound)
		b.box(c.rear + arch, c.front - arch, h - 0.5f, h + 0.05f, (c.sill + c.belt) * 0.5f - 0.32f, (c.sill + c.belt) * 0.5f - 0.02f, 0.06f); // a strip against knocks
	// Bumpers.
	const float bump = c.top.front().y;
	for (int end = 0; end < 2; ++end)
	{
		const float s = end ? -1.0f : 1.0f, x = end ? c.tail : c.nose;
		auto at = [&](float in, float y) { return P2{ x - s * in, y }; };
		Line plan = { at(2.0f, -h - 0.03f), at(0.7f, -h * 0.94f), at(0.0f, -h * 0.55f), at(0.0f, h * 0.55f), at(0.7f, h * 0.94f), at(2.0f, h + 0.03f) };
		if (end)
			std::reverse(plan.begin(), plan.end());
		b.use(c.bumper);
		b.plate(plan, c.sill - 0.05f, c.sill + 1.35f, 0.16f);
		b.use(kTrimBlack);
		b.plaque({ x + s * 0.0f, 0.0f, c.sill + 0.45f }, end ? kOnBack : kOnFront, kUp, h * 0.95f, 0.42f, 0.05f);
		b.use(kPlate);
		b.plaque({ x + s * 0.01f, 0.0f, c.sill + (end ? 1.75f : 0.98f) }, end ? kOnBack : kOnFront, kUp, 2.4f, 0.55f, end ? 0.12f : 0.07f, 0.02f);
	}
	// Its face: lamps at the corners, slats between.
	const float brow = bump + 0.1f, mid = (c.sill + 1.3f + brow) * 0.5f, tall = std::max(brow - c.sill - 1.45f, 0.75f);
	if (c.grille)
	{
		b.use(kTrimBlack);
		b.plaque({ c.nose - 0.36f, 0.0f, mid + 0.05f }, kOnFront, kUp, h * 0.86f, tall, 0.12f, 0.04f);
		b.use(kChrome);
		for (int i = -5; i <= 5; ++i)
			b.plaque({ c.nose - 0.26f, h * 0.075f * static_cast<float>(i), mid + 0.05f }, kOnFront, kUp, 0.1f, tall * 0.8f, 0.07f);
		b.plaque({ c.nose - 0.3f, 0.0f, mid + tall * 0.5f }, kOnFront, kUp, h * 0.88f, 0.12f, 0.14f);
		b.use(kTrimBlack, true);
		b.plaque({ c.nose - 0.40f, h * 0.66f, mid + 0.08f }, kOnFront, kUp, h * 0.42f, tall * 0.98f, 0.16f, 0.05f);
		b.use(front ? kBroken : Tint{ 0.66f, 0.72f, 0.75f, 0.08f }, true);
		b.plaque({ c.nose - 0.26f, h * 0.60f, mid + 0.08f }, kOnFront, kUp, h * 0.20f, tall * 0.78f, 0.09f, 0.04f);
		b.plaque({ c.nose - 0.26f, h * 0.79f, mid + 0.08f }, kOnFront, kUp, h * 0.13f, tall * 0.66f, 0.09f, 0.04f);
		b.plaque({ c.nose - 1.1f, h - 0.36f, mid + 0.08f }, unit(V3{ -1.0f, 0.35f, 0.0f }), kUp, 0.9f, tall * 0.8f, 0.26f, 0.08f);
	}
	else
	{
		b.use(kTrimBlack);
		b.plaque({ c.nose - 0.36f, 0.0f, mid - 0.1f }, kOnFront, kUp, h * 1.7f, tall * 0.5f, 0.08f);
		const V3 lie = unit(V3{ -1.0f, 0.0f, 0.9f });
		b.use(kTrimBlack, true); // two round lamps lying in the corners of the bonnet
		b.turned({ c.nose - 1.5f, h * 0.70f, bump - 0.08f }, { c.nose - 0.62f, h * 0.70f, bump - 0.1f }, { { 0.0f, 0.55f }, { 1.0f, 0.55f }, { 1.0f, 0.45f } }, 12);
		b.use({ 0.66f, 0.72f, 0.75f, 0.08f }, true);
		b.turned({ c.nose - 1.5f, h * 0.70f, bump - 0.08f }, { c.nose - 0.54f, h * 0.70f, bump - 0.1f }, { { 0.0f, 0.43f }, { 0.9f, 0.43f }, { 1.0f, 0.33f } }, 12);
		b.use(kTrimBlack);
		for (float y : { -1.2f, 1.2f })
			b.plaque({ c.nose - 1.5f, y, bump + 0.4f }, kOnFront, lie, 0.9f, 0.3f, 0.05f);
	}
	b.use(kAmber, true);
	b.plaque({ c.nose - 2.0f, h - 0.2f, mid }, kOnLeft, kUp, 0.55f, tall * 0.5f, 0.16f, 0.04f);
	// Behind: red lamps, a seam under the lid, the exhaust.
	const float hip = c.top.back().y, stern = (c.sill + 1.3f + hip) * 0.5f, high = std::max(hip - c.sill - 1.5f, 0.8f);
	if (!c.grille)
	{
		b.use(kTrimBlack);
		b.plaque({ c.tail + 0.26f, 0.0f, stern }, kOnBack, kUp, h * 1.86f, high * 0.95f, 0.1f);
	}
	b.use(back ? Tint{ 0.22f, 0.03f, 0.03f, 0.6f } : kTailRed, true);
	b.plaque({ c.tail + 0.26f, h * 0.70f, stern }, kOnBack, kUp, h * 0.40f, high * 0.8f, 0.16f, 0.05f);
	b.plaque({ c.tail + 0.95f, h - 0.3f, stern }, unit(V3{ -1.0f, -0.35f, 0.0f }), kUp, 0.9f, high * 0.78f, 0.28f, 0.06f);
	b.use(kPlate, true);
	b.plaque({ c.tail + 0.1f, h * 0.60f, stern - high * 0.1f }, kOnBack, kUp, h * 0.12f, high * 0.36f, 0.05f);
	b.use(kGunmetal);
	b.turned({ c.tail + 1.0f, -h * 0.55f, c.sill + 0.02f }, { c.tail - 0.12f, -h * 0.55f, c.sill + 0.02f }, { { 0.0f, 0.22f }, { 1.0f, 0.22f }, { 1.0f, 0.14f }, { 0.8f, 0.0f } }, 8, false);

	// The cab.
	b.use(c.roofPaint, true);
	const float foot = c.belt - 0.3f;
	b.leaning({ { c.back0, foot }, { c.screen0, foot }, { c.screen1, c.roof }, { c.back1, c.roof } }, 0.0f, waist, c.belt, lean, 0.2f);
	b.use(c.roofPaint);
	b.plate({ { c.back1 + 0.35f, -waist + 1.6f }, { c.screen1 - 0.35f, -waist + 1.6f }, { c.screen1 - 0.35f, waist - 1.6f }, { c.back1 + 0.35f, waist - 1.6f } }, c.roof - 0.1f, c.roof + 0.13f, 0.1f);
	const float scale = std::sqrt(1.0f + lean * lean);
	const V3 upSide = { 0.0f, -lean, 1.0f };
	auto edge = [&](float x0, float x1, float z) { return x0 + (x1 - x0) * (z - foot) / (c.roof - foot); };
	auto pane = [&](const Line &seen, Tint tint, float out, float depth) { // drawn as x, z from the right
		float x = 0.0f, z = 0.0f;
		for (P2 p : seen) { x += p.x / static_cast<float>(seen.size()); z += p.y / static_cast<float>(seen.size()); }
		Line shape;
		for (auto p = seen.rbegin(); p != seen.rend(); ++p)
			shape.push_back({ x - p->x, (p->y - z) * scale });
		b.use(tint, true);
		b.plaque(V3{ x, waist - lean * (z - c.belt), z } + unit(V3{ 0.0f, 1.0f, lean }) * out, kOnLeft, upSide, shape, depth, 0.02f);
	};
	const float low = c.belt + 0.12f, top = c.roof - 0.42f;
	const float f0 = edge(c.screen0, c.screen1, low) - 0.75f, f1 = edge(c.screen0, c.screen1, top) - 0.55f, l0 = std::max(edge(c.back0, c.back1, low) + 0.9f, c.last), l1 = std::max(edge(c.back0, c.back1, top) + 0.6f, c.last + 0.7f);
	b.stamps.clear();
	pane({ { l0 - 0.18f, low - 0.13f }, { f0 + 0.32f, low - 0.13f }, { f1 + 0.12f, top + 0.13f }, { l1 - 0.12f, top + 0.13f } }, kTrimBlack, 0.0f, 0.05f);
	pane({ { c.pillar + c.post * 0.5f, low }, { f0, low }, { f1, top }, { c.pillar + c.post * 0.5f, top } }, front || hit ? gone : glass, 0.05f, 0.05f);
	pane({ { l0, low }, { c.pillar - c.post * 0.5f, low }, { c.pillar - c.post * 0.5f, top }, { l1, top } }, back ? gone : glass, 0.05f, 0.05f);
	if (c.four)
		pane({ { l0 + 1.15f, low }, { l0 + 1.3f, low }, { l0 + 1.3f + (l1 - l0) * 0.6f, top }, { l0 + 1.15f + (l1 - l0) * 0.6f, top } }, kTrimBlack, 0.1f, 0.04f);
	auto screen = [&](float x0, float x1, V3 right, bool broken) {
		const float z0 = c.belt + 0.05f, z1 = c.roof - 0.25f, a = edge(x0, x1, z0), e = edge(x0, x1, z1), w0 = waist - 0.6f, w1 = waist - lean * (z1 - c.belt) - 0.5f;
		const V3 up = { e - a, 0.0f, z1 - z0 }, at = { (a + e) * 0.5f, 0.0f, (z0 + z1) * 0.5f };
		const float half = std::sqrt(dot(up, up)) * 0.5f;
		b.use(kTrimBlack);
		b.plaque(at, right, up, { { -w0 - 0.15f, -half }, { w0 + 0.15f, -half }, { w1 + 0.15f, half }, { -w1 - 0.15f, half } }, 0.05f);
		b.use(broken ? gone : glass);
		b.plaque(at + unit(cross(right, up)) * 0.05f, right, up, { { -w0, -half + 0.15f }, { w0, -half + 0.15f }, { w1, half - 0.15f }, { -w1, half - 0.15f } }, 0.05f, 0.02f);
		// What is left of a pane, or how the light lies on a whole one.
		b.use(broken ? Tint{ 0.55f, 0.60f, 0.62f, 0.3f } : Tint{ 0.13f, 0.20f, 0.27f, 0.07f });
		const float q = w0 * 0.5f;
		if (broken)
			for (float s : { -1.0f, 1.0f })
				b.plaque(at + unit(cross(right, up)) * 0.10f, right, up, s < 0.0f ? Line{ { -w0 + 0.1f, -half + 0.2f }, { -q, -half + 0.2f }, { -w0 * 0.86f, -half * 0.1f } } : Line{ { q * 0.7f, -half + 0.2f }, { w0 - 0.1f, -half + 0.2f }, { w0 * 0.72f, -half * 0.3f } }, 0.02f);
		else
			for (float s : { 0.0f, 1.0f })
				b.plaque(at + unit(cross(right, up)) * 0.10f, right, up, { { -q + s * q * 1.1f, -half + 0.2f }, { -q + 0.7f + s * q * 1.1f, -half + 0.2f }, { q * 0.2f + 0.4f + s * q, half - 0.25f }, { q * 0.2f - 0.2f + s * q, half - 0.25f } }, 0.015f);
	};
	screen(c.screen0, c.screen1, kOnFront, front || hit);
	screen(c.back0, c.back1, kOnBack, back || hit);
	b.use(kTrimBlack); // wipers
	b.rod({ c.screen0 - 0.05f, 0.2f, c.belt + 0.18f }, { c.screen0 - 0.55f, 2.2f, c.belt + 0.55f }, 0.06f, 4);
	b.rod({ c.screen0 - 0.05f, -2.0f, c.belt + 0.18f }, { c.screen0 - 0.55f, 0.0f, c.belt + 0.55f }, 0.06f, 4);
	// Doors, their handles, mirrors.
	const float d0 = c.four ? c.rear + arch * 0.75f : c.pillar - 1.2f, d1 = c.screen0 - 0.6f, up = c.belt - 0.35f, down = c.sill + 0.5f;
	auto leaf = [&](float x0, float x1) {
		b.use(c.doors, true);
		b.plaque({ (x0 + x1) * 0.5f, flank - 0.02f, (up + down) * 0.5f }, kOnLeft, kUp, x1 - x0 - 0.1f, up - down, 0.07f, 0.04f);
		b.use(kTrimBlack, true);
		b.plaque({ x0 + 0.75f, flank + 0.05f, up - 0.55f }, kOnLeft, kUp, 0.85f, 0.22f, 0.12f, 0.03f);
	};
	if (c.four)
	{
		leaf(c.pillar, d1);
		leaf(d0, c.pillar);
	}
	else
		leaf(d0, d1);
	b.use(c.roofPaint, true);
	b.box(c.screen0 - 1.25f, c.screen0 - 0.65f, waist - 0.05f, h + 0.55f, c.belt + 0.05f, c.belt + 0.62f, 0.12f);
}
// Its wheels: on joints of their own, or part of the body. Where it was run over they stick out flat.
void rollers(Builder &b, const Car &c, Crush how, bool jointed, float width)
{
	const float y = c.half - width * 0.5f + 0.06f;
	b.fit = nullptr;
	if (jointed)
	{
		const char *names[4] = { "WHEEL1", "WHEEL2", "WHEEL3", "WHEEL4" }, *bones[4] = { "TIRE01", "TIRE04", "TIRE03", "TIRE05" };
		std::vector<Stamp> all;
		for (int i = 0; i < 4; ++i)
		{
			b.on(names[i], bones[i]);
			all.push_back({ b.part, { i < 2 ? c.front : c.rear, (i & 1) ? -y : y, c.wheel }, (i & 1) != 0 });
		}
		b.stamps = all;
		wheel(b, { 0.0f, 0.0f, 0.0f }, c.wheel, width, c.hub);
		return;
	}
	const bool flat[2] = { how == Front || how == All, how == Back || how == All };
	b.stamps.clear();
	for (int i = 0; i < 4; ++i)
		if (!flat[i / 2])
			b.stamps.push_back({ b.part, { i < 2 ? c.front : c.rear, (i & 1) ? -y : y, c.wheel }, (i & 1) != 0 });
	if (!b.stamps.empty())
		wheel(b, { 0.0f, 0.0f, 0.0f }, c.wheel, width, c.hub);
	if (how == Sound)
		return;
	const float reach = c.half + (c.frail ? -0.6f : 0.1f);
	b.fit = [c, how](V3 p) { return crushed(p, how, c); }; // pressed flat, leaning out
	b.aim({ 0.0f, 0.0f, 0.0f }, 0.0f, 0.0f, 24.0f);
	b.stamps.clear();
	for (int i = 0; i < 4; ++i)
		if (flat[i / 2])
			b.stamps.push_back({ b.part, { i < 2 ? c.front : c.rear, (i & 1) ? -reach : reach, c.wheel }, (i & 1) != 0 });
	wheel(b, { 0.0f, 0.0f, 0.0f }, c.wheel, width, c.hub);
	b.level();
	b.fit = nullptr;
}

const Tint kEstateWhite = { 0.80f, 0.82f, 0.83f, 0.28f }, kStripeBlue = { 0.13f, 0.29f, 0.55f, 0.3f }, kSignalRed = { 0.82f, 0.21f, 0.10f, 0.28f }, kSlate = { 0.27f, 0.35f, 0.38f, 0.22f, 0.15f },
	kPoliceBlue = { 0.085f, 0.24f, 0.38f, 0.3f }, kPoliceWhite = { 0.78f, 0.78f, 0.76f, 0.3f };

// An estate car, white, with two blue stripes from end to end.
void estate(Builder &b)
{
	const Car c = { "BOX02|CHASSIS", 12.3f, -12.3f, 4.7f, 1.35f, 5.35f, 8.45f, 7.5f, -7.4f, 1.9f, { { 12.0f, 3.9f }, { 11.2f, 4.45f }, { 5.9f, 5.35f }, { -11.8f, 5.35f }, { -12.05f, 4.6f } },
		6.2f, 2.3f, -9.7f, -12.0f, -0.9f, -10.4f, kEstateWhite, kEstateWhite, kEstateWhite, kEstateWhite, kAlloy, true, kEstateWhite };
	car(b, c, Sound);
	for (float y : { -1.15f, 1.15f })
	{
		b.use(kStripeBlue);
		b.plaque({ -3.7f, y, c.roof + 0.13f }, kOnTop, kLeft, 11.0f, 1.15f, 0.05f);
	}
	const V3 fall = unit(V3{ -5.3f, 0.0f, 0.9f });
	b.use(kStripeBlue);
	for (float y : { -1.15f, 1.15f })
	{
		b.plaque({ 8.5f, y, 4.93f }, kOnFront, fall, 1.15f, 5.2f, 0.04f);
		b.plaque({ c.tail + 0.24f, y, 3.9f }, kOnBack, kUp, 1.15f, 1.3f, 0.05f);
	}
	b.use(kGunmetal, true); // rails on the roof
	b.box(-9.2f, 1.6f, 3.0f, 3.25f, c.roof + 0.05f, c.roof + 0.42f, 0.06f);
	b.use(kStripeBlue, true); // the firm's mark: a ring and a bar
	b.plaque({ -10.3f, 4.58f, 4.4f }, kOnLeft, kUp, 1.1f, 1.1f, 0.05f);
	b.use(kEstateWhite, true);
	b.plaque({ -10.3f, 4.63f, 4.4f }, kOnLeft, kUp, 0.55f, 0.3f, 0.05f);
	rollers(b, c, Sound, false, 1.5f);
}
// A small sports car of the seventies, orange red, low in front, its back falling away.
void coupe(Builder &b)
{
	const Car c = { "BOX02", 12.1f, -12.2f, 3.95f, 1.3f, 5.05f, 7.95f, 7.1f, -7.6f, 1.75f, { { 11.8f, 3.1f }, { 10.9f, 3.65f }, { 4.6f, 5.05f }, { -8.0f, 5.35f }, { -11.7f, 5.0f }, { -12.0f, 4.0f } },
		4.8f, 0.7f, -5.7f, -11.4f, -3.4f, -8.4f, kSignalRed, kSignalRed, kSignalRed, kSignalRed, { 0.92f, 0.94f, 0.98f, 0.3f, 0.1f }, false, kTrimBlack, false, 1.0f };
	car(b, c, Sound);
	const V3 fall = unit(V3{ -6.3f, 0.0f, 1.4f });
	b.use({ kSignalRed.r * 0.8f, kSignalRed.g * 0.8f, kSignalRed.b * 0.8f, 0.3f }, true); // the bonnet's bulge and vents
	b.plaque({ 7.4f, 1.25f, 4.46f }, kOnFront, fall, 1.0f, 3.6f, 0.2f, 0.1f);
	b.use(kTrimBlack, true);
	b.plaque({ 7.4f, 2.05f, 4.45f }, kOnFront, fall, 0.45f, 1.8f, 0.07f, 0.02f);
	rollers(b, c, Sound, false, 1.35f);
}
// A long dark saloon with much chrome.
void luxuryCar(Builder &b, Crush how)
{
	const Car c = { "CHASSIS", 12.1f, -12.1f, 4.75f, 1.35f, 5.1f, 7.95f, 8.3f, -7.3f, 1.95f, { { 11.8f, 3.95f }, { 11.0f, 4.45f }, { 4.6f, 5.1f }, { -8.3f, 5.35f }, { -11.7f, 5.1f }, { -11.95f, 4.4f } },
		4.7f, 1.2f, -5.5f, -8.6f, -1.5f, -6.4f, kSlate, kSlate, kSlate, kSlate, { 0.98f, 0.90f, 0.66f, 0.3f, 0.1f }, true, kSlate };
	car(b, c, how);
	b.use(kChrome, true);
	b.box(-6.6f, 3.6f, 4.32f, 4.52f, 5.02f, 5.16f, 0.03f); // bright lines along the waist and the flanks
	b.box(-5.0f, 6.0f, 4.7f, 4.84f, 2.02f, 2.16f, 0.03f);
	b.use(kChrome);
	b.box(11.5f, 11.95f, -2.2f, 2.2f, 4.05f, 4.25f, 0.05f);
	b.use({ kSlate.r * 0.75f, kSlate.g * 0.75f, kSlate.b * 0.75f, 0.25f, 0.1f });
	b.plaque({ 8.0f, 0.0f, 4.78f }, kOnFront, unit(V3{ -6.4f, 0.0f, 0.65f }), 0.25f, 5.8f, 0.05f); // the bonnet's middle crease
	b.plaque({ -1.9f, 0.0f, c.roof + 0.13f }, kOnTop, kLeft, 2.2f, 2.6f, 0.04f);
	rollers(b, c, how, false, 1.5f);
}
void luxury(Builder &b) { luxuryCar(b, Sound); }
void luxuryFront(Builder &b) { luxuryCar(b, Front); }
void luxuryRear(Builder &b) { luxuryCar(b, Back); }

// The police's: white, blue at both ends, lights across the roof.
void policeCar(Builder &b, Crush how)
{
	const Car c = { "CXPOLICECAR003", 12.7f, -12.7f, 4.9f, 1.35f, 5.15f, 8.05f, 8.4f, -7.7f, 1.8f, { { 12.4f, 3.7f }, { 11.4f, 4.3f }, { 5.2f, 5.15f }, { -8.4f, 5.4f }, { -12.2f, 5.15f }, { -12.5f, 4.4f } },
		5.3f, 1.7f, -5.0f, -8.9f, -1.1f, -6.3f, kPoliceBlue, kPoliceBlue, kPoliceWhite, kPoliceWhite, kAlloy, true, kPoliceBlue, true, 0.34f, true };
	car(b, c, how);
	// The lights.
	b.use(kTrimBlack);
	b.box(-0.9f, 0.9f, -2.9f, 2.9f, 8.05f, 8.42f, 0.08f);
	const Tint glow[5] = { { 0.10f, 0.28f, 0.75f, 0.12f }, { 0.78f, 0.80f, 0.80f, 0.15f }, { 0.92f, 0.55f, 0.06f, 0.15f }, { 0.78f, 0.80f, 0.80f, 0.15f }, { 0.75f, 0.05f, 0.04f, 0.12f } };
	const float across[6] = { -2.85f, -1.45f, -0.7f, 0.7f, 1.45f, 2.85f };
	for (int i = 0; i < 5; ++i)
	{
		b.use(glow[i]);
		b.box(-0.8f, 0.8f, across[i] + 0.03f, across[i + 1] - 0.03f, 8.4f, 9.3f, 0.16f);
	}
	// On the doors a shield of our own: a gold disc with a star.
	b.use({ 0.72f, 0.50f, 0.10f, 0.4f, 0.2f }, true);
	b.plaque({ 2.6f, 4.86f, 4.02f }, kOnLeft, kUp, round(0.0f, 0.0f, 0.74f, 12), 0.05f, 0.02f);
	b.use(kPoliceBlue, true);
	b.starOn({ 2.6f, 4.91f, 4.02f }, kOnLeft, kUp, 0.56f, 0.04f);
	b.use(kPoliceBlue, true);
	b.box(-5.4f, 5.0f, 4.7f, 4.88f, 2.05f, 2.35f, 0.03f);
	b.use(kGunmetal); // an aerial
	b.rod({ -9.6f, 2.6f, 5.4f }, { -10.3f, 2.6f, 9.2f }, 0.07f, 4);
	rollers(b, c, how, how == Sound, 1.55f);
}
void police(Builder &b) { policeCar(b, Sound); }
void policeFront(Builder &b) { policeCar(b, Front); }
void policeRear(Builder &b) { policeCar(b, Back); }
void policeFlat(Builder &b) { policeCar(b, All); }

// ---- the ambulance ------------------------------------------------------------------------------

void ambulance(Builder &b)
{
	b.metre = 0.32f;
	const Tint white = { 0.86f, 0.85f, 0.82f, 0.35f }, cab = { 0.86f, 0.85f, 0.82f, 0.35f, 0.0f, Smooth }, red = { 0.56f, 0.05f, 0.04f, 0.35f };
	const float y = 5.35f, w = 6.15f, front = 8.3f, rear = -8.8f, r = 2.25f;
	b.on("BODY", "CHASSIS");
	b.use(kTrimBlack);
	b.box(-14.0f, 13.0f, -3.9f, 3.9f, 1.7f, 3.4f, 0.2f);
	// The cab: a short bonnet, a sloping screen.
	b.use(cab);
	b.slab({ { 4.0f, 2.7f }, { 13.5f, 3.0f }, { 13.8f, 5.8f }, { 13.1f, 6.35f }, { 11.0f, 6.8f }, { 4.0f, 6.8f } }, -y + 1.3f, y - 1.3f, 0.18f);
	b.use(cab, true);
	{
		Line side = { { 4.0f, 2.3f } };
		side.push_back({ front - 2.9f, 2.3f });
		Builder::arc(side, front, r, 2.75f, 172.0f, 8.0f, 9);
		for (P2 p : { P2{ 13.2f, 2.8f }, P2{ 13.45f, 5.7f }, P2{ 12.8f, 6.2f }, P2{ 11.0f, 6.65f }, P2{ 4.0f, 6.65f } })
			side.push_back(p);
		b.slab(side, y - 1.35f, y, 0.2f);
		b.leaning({ { 4.0f, 6.5f }, { 11.2f, 6.5f }, { 8.9f, 10.4f }, { 4.0f, 10.6f } }, 0.0f, y - 0.1f, 6.6f, 0.2f, 0.25f);
	}
	b.use(kBore);
	for (float x : { front, rear })
		b.slab({ { x - 2.6f, 2.4f }, { x + 2.6f, 2.4f }, { x + 1.9f, 4.8f }, { x - 1.9f, 4.8f } }, -y + 1.2f, y - 1.2f);
	const V3 slope = { -2.3f, 0.0f, 3.9f }, lay = unit(cross(kOnFront, slope));
	b.use(kTrimBlack);
	b.plaque({ 10.05f, 0.0f, 8.45f }, kOnFront, slope, { { -4.75f, -1.85f }, { 4.75f, -1.85f }, { 4.15f, 1.85f }, { -4.15f, 1.85f } }, 0.06f);
	b.use(kGlass);
	b.plaque(V3{ 10.05f, 0.0f, 8.45f } + lay * 0.06f, kOnFront, slope, { { -4.55f, -1.65f }, { 4.55f, -1.65f }, { 3.95f, 1.65f }, { -3.95f, 1.65f } }, 0.05f, 0.02f);
	b.use({ 0.13f, 0.20f, 0.27f, 0.07f });
	for (float s : { -2.2f, 1.2f })
		b.plaque(V3{ 10.05f, s, 8.45f } + lay * 0.11f, kOnFront, slope, { { -0.8f, -1.6f }, { 0.4f, -1.6f }, { 1.6f, 1.6f }, { 0.6f, 1.6f } }, 0.02f);
	const V3 upSide = { 0.0f, -0.2f, 1.0f };
	b.use(kTrimBlack, true);
	b.plaque({ 7.2f, y - 0.42f, 8.35f }, kOnLeft, upSide, { { -3.05f, -1.35f }, { 2.0f, -1.35f }, { 2.0f, 1.4f }, { -1.55f, 1.4f } }, 0.06f, 0.02f);
	b.use(kGlass, true);
	b.plaque({ 7.2f, y - 0.36f, 8.35f }, kOnLeft, upSide, { { -2.75f, -1.2f }, { 1.8f, -1.2f }, { 1.8f, 1.25f }, { -1.4f, 1.25f } }, 0.05f, 0.02f);
	b.use(white, true);
	b.plaque({ 7.4f, y - 0.03f, 4.9f }, kOnLeft, kUp, { { -2.4f, 0.3f }, { -1.2f, -2.0f }, { 2.6f, -2.0f }, { 2.6f, 1.45f }, { -2.4f, 1.45f } }, 0.07f, 0.03f);
	b.use(kTrimBlack, true);
	b.plaque({ 5.8f, y + 0.04f, 5.8f }, kOnLeft, kUp, 0.9f, 0.25f, 0.12f, 0.03f);
	b.use(kGunmetal, true); // mirrors on stalks
	b.rod({ 9.6f, y - 0.2f, 7.0f }, { 9.7f, y + 0.9f, 7.4f }, 0.1f, 5);
	b.box(9.4f, 9.8f, y + 0.6f, y + 1.15f, 7.0f, 8.6f, 0.1f);
	b.use(kChrome); // the grille, the bumper
	b.plate({ { 12.6f, -5.6f }, { 14.4f, -5.2f }, { 14.8f, -3.2f }, { 14.8f, 3.2f }, { 14.4f, 5.2f }, { 12.6f, 5.6f } }, 2.3f, 3.6f, 0.2f);
	b.use(kTrimBlack);
	b.plaque({ 13.72f, 0.0f, 4.75f }, kOnFront, kUp, 5.6f, 1.5f, 0.1f, 0.03f);
	b.use(kChrome);
	for (int i = 0; i < 3; ++i)
		b.plaque({ 13.8f, 0.0f, 4.3f + 0.45f * static_cast<float>(i) }, kOnFront, kUp, 5.4f, 0.14f, 0.09f);
	b.use(kGunmetal, true);
	b.plaque({ 13.5f, 3.85f, 4.75f }, kOnFront, kUp, 1.9f, 1.6f, 0.2f, 0.06f);
	b.use(kLamp, true);
	b.plaque({ 13.7f, 3.65f, 4.75f }, kOnFront, kUp, 1.2f, 1.2f, 0.12f, 0.05f);
	b.use(kAmber, true);
	b.plaque({ 13.68f, 4.55f, 4.75f }, kOnFront, kUp, 0.4f, 1.2f, 0.12f, 0.04f);
	b.use(red, true); // two red lamps in the grille
	b.plaque({ 13.82f, 1.9f, 5.65f }, kOnFront, kUp, 0.7f, 0.5f, 0.15f, 0.05f);

	// The box behind, broader and higher than the cab.
	b.use(white);
	b.slab({ { -14.1f, 4.6f }, { 4.4f, 4.6f }, { 4.4f, 12.35f }, { 4.0f, 12.7f }, { -13.8f, 12.7f }, { -14.1f, 12.4f } }, -w, w, 0.25f);
	b.use(white, true);
	{
		Line side = { { -14.1f, 2.4f }, { rear - 2.9f, 2.4f } };
		Builder::arc(side, rear, r, 2.75f, 172.0f, 8.0f, 9);
		side.push_back({ rear + 2.9f, 2.4f });
		side.push_back({ 4.4f, 2.4f });
		side.push_back({ 4.4f, 5.4f });
		side.push_back({ -14.1f, 5.4f });
		b.slab(side, w - 1.4f, w - 0.01f, 0.12f);
	}
	b.use({ 0.62f, 0.60f, 0.55f, 0.4f, 0.1f, Smooth }); // a rim round its roof
	b.frame(-14.15f, 4.45f, -w - 0.05f, w + 0.05f, 12.55f, 0.5f, 0.32f);
	// The red band right round, white lines in it; at the hind end it climbs to the roof.
	b.use(red, true);
	b.box(-14.12f, 4.42f, w - 0.1f, w + 0.05f, 5.0f, 6.9f, 0.02f);
	b.box(rear + 2.95f, 4.4f, w - 0.1f, w + 0.04f, 2.5f, 4.4f, 0.02f);
	b.plaque({ 0.0f, w - 0.01f, 0.0f }, kOnLeft, kUp, { { 11.6f, 6.85f }, { 14.1f, 6.85f }, { 14.1f, 12.3f }, { 13.0f, 12.3f } }, 0.06f);
	b.box(4.5f, 13.2f, y - 0.05f, y + 0.09f, 5.05f, 5.5f, 0.02f);
	b.box(4.5f, 13.2f, y - 0.05f, y + 0.09f, 4.35f, 4.75f, 0.02f);
	b.box(4.5f, 5.5f, y - 0.05f, y + 0.09f, 2.5f, 4.0f, 0.02f);
	b.use(white, true);
	for (float z : { 5.45f, 6.2f })
		b.box(-14.13f, 4.43f, w - 0.1f, w + 0.09f, z, z + 0.24f, 0.02f);
	// Windows, lockers, lamps at the corners.
	auto light = [&](V3 at, V3 right, float ww, float hh) {
		const V3 out = unit(cross(right, kUp));
		b.tint = { 0.62f, 0.60f, 0.55f, 0.4f, 0.1f, Smooth };
		b.plaque(at, right, kUp, ww + 0.4f, hh + 0.4f, 0.09f, 0.03f);
		b.tint = kGlass;
		b.plaque(at + out * 0.09f, right, kUp, ww, hh, 0.05f, 0.02f);
	};
	b.use(white, true);
	light({ -1.0f, w, 9.0f }, kOnLeft, 1.9f, 2.0f);
	light({ -7.6f, w, 8.9f }, kOnLeft, 3.6f, 1.6f);
	b.use({ 0.45f, 0.44f, 0.41f, 0.5f, 0.0f, Smooth }, true); // the side door's seam
	for (float x : { 0.6f, -2.6f })
		b.plaque({ x, w + 0.01f, 9.1f }, kOnLeft, kUp, 0.12f, 6.0f, 0.03f);
	b.use(kTrimBlack, true);
	b.plaque({ -2.2f, w + 0.02f, 7.5f }, kOnLeft, kUp, 0.3f, 0.8f, 0.12f, 0.03f);
	const Tint lamp = { 0.78f, 0.06f, 0.04f, 0.15f };
	b.use(lamp, true);
	b.plaque({ 3.2f, w, 11.6f }, kOnLeft, kUp, 1.2f, 0.8f, 0.2f, 0.06f);
	b.plaque({ -12.0f, w, 11.6f }, kOnLeft, kUp, 1.2f, 0.8f, 0.24f, 0.06f);
	b.plaque({ 4.4f, 5.0f, 11.5f }, kOnFront, kUp, 1.4f, 0.8f, 0.2f, 0.06f);
	b.use(kAmber, true);
	b.plaque({ -3.6f, w, 11.7f }, kOnLeft, kUp, 1.0f, 0.6f, 0.2f, 0.05f);
	b.plaque({ 4.4f, 2.4f, 11.6f }, kOnFront, kUp, 1.2f, 0.7f, 0.2f, 0.05f);
	// Behind: two doors with windows, a step.
	b.use(red);
	b.plaque({ -14.1f, 0.0f, 5.95f }, kOnBack, kUp, w * 2.0f - 0.2f, 1.9f, 0.06f);
	// The doors are off: within, a stretcher between bottles.
	b.use(kTrimBlack);
	b.plaque({ -14.13f, 0.0f, 7.3f }, kOnBack, kUp, 6.6f, 6.8f, 0.08f, 0.02f);
	b.use(kBore);
	b.plaque({ -14.2f, 0.0f, 7.5f }, kOnBack, kUp, 5.8f, 6.0f, 0.05f);
	b.use({ 0.78f, 0.77f, 0.72f, 0.7f });
	b.box(-14.6f, -14.2f, -1.15f, 1.15f, 5.2f, 5.9f, 0.1f);
	b.box(-14.5f, -14.2f, -0.8f, 0.8f, 5.9f, 8.6f, 0.12f);
	b.use({ 0.80f, 0.62f, 0.12f, 0.4f }, true);
	b.turned({ -14.4f, 1.9f, 5.2f }, { -14.4f, 1.9f, 8.6f }, { { 0.0f, 0.42f }, { 0.8f, 0.42f }, { 0.95f, 0.2f }, { 1.0f, 0.2f } }, 8);
	b.use(kSteel);
	for (float z : { 4.9f, 8.9f })
		b.box(-14.5f, -14.2f, -2.8f, 2.8f, z, z + 0.25f, 0.05f);
	b.use(kTrimBlack, true); // vents and a plate below
	b.plaque({ -14.12f, 1.4f, 3.4f }, kOnBack, kUp, 0.8f, 0.6f, 0.05f);
	b.use(kPlate);
	b.plaque({ -14.12f, 0.0f, 3.4f }, kOnBack, kUp, 1.7f, 0.6f, 0.05f);
	b.use(lamp, true);
	b.plaque({ -14.1f, 5.1f, 11.5f }, kOnBack, kUp, 1.3f, 0.8f, 0.2f, 0.06f);
	b.plaque({ -14.1f, 5.2f, 4.0f }, kOnBack, kUp, 1.1f, 0.9f, 0.2f, 0.06f);
	b.use(kAmber, true);
	b.plaque({ -14.1f, 5.2f, 8.0f }, kOnBack, kUp, 1.1f, 0.8f, 0.2f, 0.06f);
	b.use(kSteel);
	b.box(-14.8f, -13.9f, -5.9f, 5.9f, 1.9f, 2.7f, 0.12f);
	// The cross on the roof.
	b.use({ 0.66f, 0.05f, 0.04f, 0.4f, 0.0f, Smooth });
	b.plaque({ -4.8f, 0.0f, 12.7f }, kOnTop, kLeft, { { -3.1f, -1.05f }, { -1.05f, -1.05f }, { -1.05f, -3.1f }, { 1.05f, -3.1f }, { 1.05f, -1.05f }, { 3.1f, -1.05f }, { 3.1f, 1.05f }, { 1.05f, 1.05f }, { 1.05f, 3.1f }, { -1.05f, 3.1f }, { -1.05f, 1.05f }, { -3.1f, 1.05f } }, 0.06f);
	b.stamps = { { b.part, { front, y - 0.72f, r } }, { b.part, { rear, w - 0.95f, r } }, { b.part, { front, -y + 0.72f, r }, true }, { b.part, { rear, -w + 0.95f, r }, true } };
	b.tyre({ 0.0f, 0.0f, 0.0f }, r, 1.7f, 18, { 0.66f, 0.65f, 0.60f, 0.4f, 0.2f });
}

// ---- wrecks -------------------------------------------------------------------------------------

// What a fire left of an army's car: on its nose, one wheel still on.
void humveeHulk(Builder &b)
{
	b.plates = 1.7f;
	b.metre = 0.2f;
	b.fit = [](V3 p) { // nose down, leaning over
		const float s = 0.165f, c = 0.986f, x = p.x + 7.0f, z = p.z - 3.0f;
		return V3{ x * c + z * s - 7.0f, p.y, z * c - x * s + 3.0f + 0.03f * p.y };
	};
	const float belt = 7.0f, roof = 11.4f, rear = -10.4f, axle = -6.8f, lean = 0.15f;
	auto side = [&](float x, float z) { return V3{ x, 6.6f - lean * (z - belt), z }; };
	const Tint scorched = { 0.055f, 0.062f, 0.075f, 0.45f, 0.0f, Marking, 0.10f, 0.11f, 0.13f }, sooty = { 0.115f, 0.115f, 0.117f, 0.5f, 0.0f, Marking, 0.175f, 0.172f, 0.168f }, sand = { 0.62f, 0.57f, 0.43f, 0.6f, 0.0f, Marking, 0.20f, 0.18f, 0.13f }, pale = { 0.44f, 0.45f, 0.47f, 0.5f };
	b.on("HULL", "CHASSIS");
	b.use(kDark);
	b.box(rear + 0.6f, 12.0f, -3.9f, 3.9f, 3.1f, 6.2f, 0.2f);
	b.use(kGunmetal);
	b.rod({ axle, -5.6f, 3.0f }, { axle, 5.6f, 3.0f }, 0.45f);
	b.rod({ 10.0f, -4.6f, 3.9f }, { 10.0f, 4.4f, 3.7f }, 0.45f);
	b.use(sooty); // the bonnet, sprung and holed
	b.slab({ { 6.6f, 5.8f }, { 12.9f, 4.9f }, { 13.1f, 6.8f }, { 12.4f, 7.4f }, { 6.6f, 8.5f } }, -4.3f, 4.3f, 0.2f);
	b.louvre({ 9.7f, 0.0f, 8.0f }, kLeft * -1.0f, { 1.0f, 0.0f, -0.2f }, 4.2f, 3.0f, 5, 0.25f);
	b.use(kBore);
	for (int i = -3; i <= 3; ++i)
		b.plaque({ 13.0f, 0.75f * static_cast<float>(i), 6.0f }, kOnFront, { 0.1f, 0.0f, 1.0f }, 0.4f, 1.4f, 0.09f);
	b.use(sooty, true);
	b.block({ { { 7.0f, 4.25f, 5.2f }, { 7.0f, 6.7f, 5.2f }, { 7.0f, 6.7f, 7.3f }, { 7.0f, 4.25f, 8.3f } }, { { 11.6f, 4.25f, 5.0f }, { 11.6f, 6.6f, 5.0f }, { 11.6f, 6.6f, 6.5f }, { 11.6f, 4.25f, 7.4f } }, { { 13.05f, 4.25f, 5.0f }, { 13.05f, 5.9f, 5.0f }, { 13.05f, 5.9f, 6.2f }, { 13.05f, 4.25f, 6.8f } } });
	b.slab({ { 5.6f, 4.2f }, { 6.6f, 4.2f }, { 7.7f, 6.0f }, { 5.6f, 7.2f } }, 4.25f, 6.65f, 0.1f);
	b.use(kBore, true); // sockets of the lamps
	b.plaque({ 13.05f, 5.05f, 5.75f }, kOnFront, kUp, round(0.0f, 0.0f, 0.55f, 10), 0.1f);
	b.use(sooty);
	b.slab({ { 11.8f, 3.9f }, { 13.6f, 4.0f }, { 13.65f, 4.9f }, { 11.8f, 5.2f } }, -4.4f, 4.4f, 0.14f);
	b.use(sooty, true); // the flanks
	b.slab({ { axle + 3.8f, 3.8f }, { 5.7f, 3.8f }, { 5.7f, belt }, { axle + 3.8f, belt } }, 4.2f, 6.6f, 0.12f);
	b.slab({ { rear, 4.6f }, { rear + 0.9f, 4.6f }, { rear + 1.3f, 6.0f }, { axle + 2.9f, 6.0f }, { axle + 3.9f, 4.3f }, { axle + 3.9f, belt }, { rear, belt } }, 4.2f, 6.6f, 0.1f);
	// The cab's shell: empty windows, the back a black hole.
	b.use(scorched, true);
	b.leaning({ { rear, belt - 0.2f }, { 6.7f, belt - 0.2f }, { 5.2f, roof }, { rear, roof } }, 0.0f, 6.6f, belt, lean, 0.18f);
	const V3 upSide = { 0.0f, -lean, 1.0f };
	auto door = [&](float x0, float x1, bool open) {
		const float mid = (x0 + x1) * 0.5f, w = x1 - x0;
		b.use(sand, true);
		b.plaque({ mid, 6.58f, 5.5f }, kOnLeft, kUp, w - 0.15f, 2.9f, 0.14f, 0.06f);
		b.use({ 0.80f, 0.76f, 0.62f, 0.5f }, true);
		b.plaque({ mid, 6.7f, 5.5f }, { -w, 0.0f, 2.4f }, { 2.4f, 0.0f, w }, w * 0.98f, 0.4f, 0.14f, 0.03f);
		b.plaque({ mid, 6.7f, 5.5f }, { -w, 0.0f, -2.4f }, { -2.4f, 0.0f, w }, w * 0.98f, 0.4f, 0.14f, 0.03f);
		b.use(pale, true);
		b.plaque(side(mid, 9.1f), kOnLeft, upSide, w * 0.94f, 3.5f, 0.14f, 0.06f);
		b.use(kBore, true);
		b.plaque(side(mid, 9.1f) + V3{ 0.0f, 0.13f, 0.0f }, kOnLeft, upSide, open ? Line{ { -w * 0.38f, -1.3f }, { w * 0.1f, -1.3f }, { w * 0.2f, -0.6f }, { w * 0.38f, -0.9f }, { w * 0.38f, 1.3f }, { -w * 0.38f, 1.3f } } : Line{ { -w * 0.38f, -0.7f }, { -w * 0.1f, -1.3f }, { w * 0.38f, -1.3f }, { w * 0.38f, 1.3f }, { -w * 0.38f, 1.3f } }, 0.05f);
	};
	door(1.2f, 5.9f, true);
	door(-3.7f, 1.0f, false);
	b.use(scorched, true);
	b.plaque(side(-7.2f, 9.2f), kOnLeft, upSide, 5.4f, 3.2f, 0.12f, 0.08f);
	b.use(sooty);
	b.plaque({ 6.0f, 0.0f, 9.35f }, kOnFront, { -1.5f, 0.0f, 3.8f }, 11.0f, 3.7f, 0.12f, 0.05f);
	b.use(kBore, true);
	b.plaque({ 6.1f, 2.6f, 9.4f }, kOnFront, { -1.5f, 0.0f, 3.8f }, { { -2.2f, -1.2f }, { 1.6f, -1.2f }, { 2.2f, -0.5f }, { 2.2f, 1.2f }, { -2.2f, 1.2f } }, 0.06f);
	b.use(kBore);
	b.plaque({ rear, 0.0f, 7.7f }, kOnBack, kUp, { { -3.6f, -2.6f }, { 3.6f, -2.6f }, { 3.6f, 2.5f }, { 2.0f, 2.9f }, { -3.4f, 2.7f } }, 0.1f);
	b.use(scorched); // the gunner's hatch, shut
	b.turned({ 1.4f, 0.0f, roof - 0.1f }, { 1.4f, 0.0f, roof + 0.4f }, { { 0.0f, 2.1f }, { 0.6f, 2.05f }, { 1.0f, 1.8f }, { 1.0f, 1.5f }, { 0.4f, 1.45f } }, 18, false);
	b.use({ 0.07f, 0.075f, 0.085f, 0.45f, 0.2f });
	b.turned({ 1.4f, 0.0f, roof - 0.1f }, { 1.4f, 0.0f, roof + 0.25f }, { { 0.0f, 1.5f }, { 1.0f, 1.42f } }, 16);
	b.use(kBore);
	for (int i = 0; i < 5; ++i)
		b.plaque({ 1.4f + 0.85f * std::cos(1.2566f * static_cast<float>(i)), 0.85f * std::sin(1.2566f * static_cast<float>(i)), roof + 0.25f }, kOnTop, kLeft, round(0.0f, 0.0f, 0.26f, 8), 0.03f);
	b.use(sooty);
	b.aim({ 0.0f, 0.0f, 0.0f }, 0.0f, 0.0f, -14.0f);
	b.stamps = { { b.part, { axle, 7.0f, 2.6f } } };
	b.tyre({ 0.0f, 0.0f, 0.0f }, 3.1f, 2.4f, 16, pale);
	b.level();
	b.fit = nullptr;
}

// The hull of a heavy tank, burnt out long ago: the turret is gone, a track lies unrolled before it,
// wheels all about.
void heavyHulk(Builder &b)
{
	b.plates = 1.5f;
	b.metre = 0.15f;
	const Tint plate = { 0.17f, 0.11f, 0.07f, 0.6f, 0.0f, Marking, 0.05f, 0.038f, 0.03f }, scorched = { 0.035f, 0.03f, 0.027f, 0.35f, 0.0f, Marking, 0.24f, 0.20f, 0.15f }, brass = { 0.74f, 0.58f, 0.28f, 0.45f, 0.1f }, dull = { 0.44f, 0.31f, 0.12f, 0.5f, 0.0f, Marking, 0.22f, 0.14f, 0.055f }, links = { 0.085f, 0.085f, 0.095f, 0.55f, 0.2f }, ribs = { 0.20f, 0.20f, 0.215f, 0.5f, 0.3f };
	b.on("HULL", "CHASSIS");
	b.use(kDark);
	b.box(-13.6f, 11.6f, -4.7f, 4.7f, 1.0f, 3.6f, 0.2f);
	b.use(plate); // the hull: a stepped deck, a long flat nose split down the middle
	b.slab({ { -13.0f, 2.2f }, { 10.4f, 2.2f }, { 10.4f, 5.4f }, { 7.0f, 6.1f }, { -10.6f, 6.1f }, { -15.2f, 5.0f }, { -15.2f, 4.2f } }, -4.8f, 4.8f, 0.22f);
	b.slab({ { 9.0f, 2.6f }, { 12.0f, 3.0f }, { 13.1f, 4.1f }, { 9.0f, 4.9f } }, -1.5f, 1.5f, 0.15f);
	b.use(plate, true);
	b.slab({ { 9.0f, 2.2f }, { 12.4f, 2.4f }, { 15.4f, 4.1f }, { 15.4f, 4.75f }, { 8.6f, 5.95f } }, 1.55f, 4.8f, 0.2f);
	b.use(scorched, true);
	b.plaque({ 11.4f, 3.2f, 5.47f }, kOnFront, { -7.0f, 0.0f, 1.24f }, { { -1.3f, -2.6f }, { 1.2f, -2.9f }, { 1.4f, 1.5f }, { 0.2f, 2.6f }, { -1.4f, 1.8f } }, 0.16f, 0.06f);
	b.use(plate);
	b.plaque({ 8.4f, 0.3f, 5.85f }, kOnFront, { -7.0f, 0.0f, 1.3f }, 3.0f, 2.4f, 0.14f, 0.05f);
	// Teeth to tow by, a torn hatch.
	b.use(kGunmetal, true);
	b.box(14.0f, 15.0f, 2.8f, 3.5f, 3.4f, 4.4f, 0.12f);
	b.use(scorched);
	b.turned({ 8.3f, 1.2f, 5.75f }, { 8.45f, 1.2f, 6.2f }, { { 0.0f, 1.15f }, { 0.8f, 1.1f }, { 1.0f, 0.9f } }, 12);
	// Where the turret sat: a rim round a black pit, its teeth, bent iron in it.
	b.use(scorched);
	b.turned({ -1.0f, 0.0f, 5.9f }, { -1.0f, 0.0f, 7.0f }, { { 0.0f, 5.5f }, { 0.55f, 5.5f }, { 1.0f, 5.2f }, { 1.0f, 4.55f }, { 0.3f, 4.45f } }, 6, false);
	b.use({ 0.20f, 0.13f, 0.08f, 0.6f, 0.0f, Marking, 0.05f, 0.04f, 0.03f });
	b.turned({ -1.0f, 0.0f, 6.1f }, { -1.0f, 0.0f, 6.18f }, { { 0.0f, 4.6f }, { 1.0f, 4.55f } }, 6);
	b.use(kGunmetal); // what is left of the floor that turned with it
	b.turned({ -1.0f, 0.0f, 6.1f }, { -1.0f, 0.0f, 6.45f }, { { 0.0f, 1.5f }, { 1.0f, 1.3f }, { 1.0f, 0.9f }, { 0.4f, 0.9f } }, 12, false);
	b.use(dull);
	strut(b, { -3.9f, -1.6f, 6.3f }, { 1.6f, 2.4f, 6.75f }, 0.55f, 0.3f);
	strut(b, { 1.8f, -2.6f, 6.3f }, { 0.2f, -0.6f, 6.6f }, 0.4f, 0.3f);
	// Behind: the engine's house, its lids gone.
	b.use(plate);
	b.slab({ { -14.6f, 5.0f }, { -6.4f, 5.9f }, { -6.4f, 6.7f }, { -11.8f, 6.7f }, { -14.6f, 5.7f } }, -2.1f, 2.1f, 0.18f);
	b.use(kBore, true);
	b.plaque({ -8.9f, 1.0f, 6.7f }, kOnTop, kLeft, { { -1.9f, -0.7f }, { 1.6f, -0.8f }, { 1.9f, 0.5f }, { 0.4f, 0.8f }, { -1.7f, 0.6f } }, 0.05f);
	b.use(kIron);
	for (int i = 0; i < 5; ++i)
		b.box(-10.6f + 0.8f * static_cast<float>(i), -10.4f + 0.8f * static_cast<float>(i), -1.8f, 1.8f, 6.7f, 6.86f);
	b.use(scorched, true);
	b.louvre({ -11.5f, 3.5f, 5.86f }, kOnBack, { 4.6f, 0.0f, 1.1f }, 1.9f, 3.4f, 5, 0.2f);
	b.use(kGunmetal, true);
	b.turned({ -14.2f, 3.4f, 4.0f }, { -15.6f, 3.4f, 4.2f }, { { 0.0f, 0.55f }, { 1.0f, 0.55f }, { 1.0f, 0.4f }, { 0.6f, 0.0f } }, 10, false);
	// What is left of the guards over the tracks: one is bent up.
	b.use(plate, true);
	b.slab({ { -2.4f, 5.55f }, { 3.4f, 5.55f }, { 3.6f, 5.8f }, { -2.4f, 5.8f } }, 4.6f, 7.0f, 0.06f);
	b.use(plate);
	b.slab({ { 4.4f, 5.6f }, { 7.6f, 5.9f }, { 11.2f, 6.9f }, { 11.0f, 7.1f }, { 7.5f, 6.15f }, { 4.4f, 5.85f } }, -8.9f, -4.7f, 0.05f);
	b.use(scorched);
	b.slab({ { -13.6f, 5.7f }, { -6.0f, 5.55f }, { -6.0f, 5.8f }, { -13.5f, 6.0f } }, -8.3f, -4.7f, 0.05f);
	// The running gear.
	b.use(kDark, true);
	b.box(-11.0f, 9.2f, 4.6f, 5.7f, 1.6f, 4.7f, 0.15f);
	for (int i = 0; i < 7; ++i)
	{
		const float x = -9.4f + 2.95f * static_cast<float>(i);
		b.use(dull, true);
		if (i == 6)
			b.use(dull);
		b.turned({ x, 5.6f, 1.55f }, { x, 7.9f, 1.55f }, { { 0.0f, 1.3f }, { 0.06f, 1.45f }, { 0.94f, 1.45f }, { 1.0f, 1.25f } }, 14);
		b.tint = brass;
		b.turned({ x, 7.7f, 1.55f }, { x, 8.1f, 1.55f }, { { 0.0f, 1.3f }, { 0.6f, 1.3f }, { 0.5f, 0.95f }, { 0.5f, 0.6f }, { 0.9f, 0.5f }, { 1.0f, 0.4f } }, 12);
	}
	b.use(brass, true);
	b.turned({ -12.7f, 5.4f, 4.0f }, { -12.7f, 8.0f, 4.0f }, { { 0.0f, 1.45f }, { 0.9f, 1.45f }, { 0.85f, 0.9f }, { 1.0f, 0.5f } }, 14);
	for (int i = 0; i < 3; ++i)
		b.turned({ -7.0f + 5.6f * static_cast<float>(i), 5.6f, 4.35f }, { -7.0f + 5.6f * static_cast<float>(i), 7.6f, 4.35f }, { { 0.0f, 0.62f }, { 1.0f, 0.62f } }, 10);
	b.use(brass);
	b.turned({ 11.4f, -8.0f, 3.4f }, { 11.4f, -5.4f, 3.4f }, { { 0.0f, 0.6f }, { 0.1f, 1.3f }, { 1.0f, 1.3f } }, 14);
	// Wheels that came off.
	struct Lost { V3 at; float up, left; };
	for (const Lost &w : { Lost{ { 12.6f, 9.8f, 1.35f }, 14.0f, 100.0f }, Lost{ { 9.6f, 10.4f, 1.2f }, -12.0f, 82.0f }, Lost{ { 19.4f, 2.0f, 0.9f }, 28.0f, 38.0f }, Lost{ { 16.2f, -4.6f, 1.1f }, 30.0f, -40.0f }, Lost{ { -0.5f, -11.6f, 1.0f }, 34.0f, 55.0f }, Lost{ { 5.2f, -9.8f, 1.3f }, 8.0f, 84.0f }, Lost{ { -6.3f, 9.5f, 1.3f }, -10.0f, 97.0f } })
	{
		b.aim(w.at, w.up, w.left);
		b.use(dull);
		b.turned({ -1.0f, 0.0f, 0.0f }, { 1.0f, 0.0f, 0.0f }, { { 0.0f, 1.15f }, { 0.08f, 1.35f }, { 0.92f, 1.35f }, { 1.0f, 1.15f } }, 12);
		b.tint = brass;
		b.turned({ -1.2f, 0.0f, 0.0f }, { 1.2f, 0.0f, 0.0f }, { { 0.0f, 0.4f }, { 0.08f, 0.5f }, { 0.08f, 1.15f }, { 0.92f, 1.15f }, { 0.92f, 0.5f }, { 1.0f, 0.4f } }, 12);
	}
	b.level();
	// The track that ran off, its links flat on the ground.
	b.stamps.clear();
	for (int i = 0; i < 13; ++i)
		b.stamps.push_back({ b.part, { 9.4f + 1.0f * static_cast<float>(i), 0.12f * std::sin(static_cast<float>(i) * 0.7f), 0.03f * static_cast<float>(i % 3) + std::max(0.0f, 2.2f - 0.75f * static_cast<float>(i)) } });
	b.tint = links;
	b.box(-0.45f, 0.45f, 5.1f, 6.6f, 0.0f, 0.32f, 0.06f);
	b.box(-0.45f, 0.45f, 6.85f, 8.35f, 0.0f, 0.32f, 0.06f);
	b.tint = ribs;
	b.box(-0.2f, 0.2f, 5.1f, 8.35f, 0.3f, 0.5f, 0.04f);
	b.box(-0.3f, 0.3f, 6.45f, 7.0f, 0.1f, 0.75f, 0.08f);
	// Those still on: a belt of links, rusted fast.
	Line way;
	Builder::arc(way, -12.7f, 4.0f, 1.6f, 90.0f, 225.0f, 5);
	Builder::arc(way, -9.4f, 1.55f, 1.55f, 240.0f, 270.0f, 2);
	Builder::arc(way, 8.3f, 1.55f, 1.55f, 270.0f, 310.0f, 2);
	Builder::arc(way, 11.4f, 3.4f, 1.45f, 310.0f, 450.0f, 5);
	for (P2 p : { P2{ 8.0f, 5.2f }, P2{ 2.0f, 5.05f }, P2{ -5.0f, 5.1f } })
		way.push_back(p);
	float gone = 0.0f; // how far the last rib lies behind
	for (size_t i = 0; i < way.size(); ++i)
	{
		const P2 p = way[i], q = way[(i + 1) % way.size()];
		const V3 a = { p.x, 6.72f, p.y }, d = V3{ q.x, 6.72f, q.y } - a, along = unit(d), out = { along.z, 0.0f, -along.x };
		const float l = std::sqrt(dot(d, d));
		b.use(links, true);
		b.plaque(a + d * 0.5f, unit(cross(kLeft, out)), kLeft, l + 0.12f, 3.25f, 0.28f);
		b.plaque(a + d * 0.5f, unit(cross(kLeft, out * -1.0f)), kLeft, l + 0.12f, 3.25f, 0.05f);
		b.use(ribs, true);
		for (; gone < l; gone += 0.95f)
			for (float y : { -0.86f, 0.86f })
				b.plaque(a + along * gone + out * 0.28f + kLeft * y, unit(cross(kLeft, out)), kLeft, 0.42f, 1.4f, 0.12f);
		gone -= l;
	}
}

// ---- the junk -----------------------------------------------------------------------------------

void junk(Builder &b)
{
	b.metre = 0.16f;
	b.plates = 1.6f;
	const Tint tarred = { 0.115f, 0.085f, 0.075f, 0.7f, 0.0f, Wood }, bottom = { 0.42f, 0.29f, 0.15f, 0.8f, 0.0f, Wood }, trim = { 0.42f, 0.10f, 0.10f, 0.6f }, deck = { 0.46f, 0.25f, 0.12f, 0.85f, 0.0f, Wood }, mast = { 0.42f, 0.21f, 0.19f, 0.7f },
		thatch = { 0.34f, 0.29f, 0.23f, 0.9f, 0.0f, Wood }, sail = { 0.86f, 0.55f, 0.49f, 0.95f, 0.0f, Cloth, 0.86f, 0.55f, 0.49f, 0.8f }, wall = { 0.47f, 0.43f, 0.36f, 0.85f, 0.0f, Wood };
	b.on("HULL", "CHASSIS");
	// The hull: stations from the stem to the stern: x, half as wide at the rail, at the water, the
	// rail's height, the keel's.
	struct Station { float x, rail, water, high, keel; };
	const Station at[] = { { 40.6f, 0.35f, 0.2f, 14.2f, 12.4f }, { 37.0f, 2.3f, 0.9f, 12.9f, 7.2f }, { 32.5f, 4.5f, 2.3f, 12.2f, 1.4f }, { 26.0f, 7.4f, 5.0f, 11.5f, 1.0f }, { 20.0f, 9.7f, 7.4f, 10.9f, 1.0f }, { 11.0f, 11.6f, 9.4f, 10.3f, 1.0f }, { 2.0f, 12.3f, 10.2f, 10.5f, 1.0f }, { -8.0f, 12.1f, 9.8f, 11.7f, 1.0f }, { -17.0f, 11.3f, 8.6f, 13.6f, 1.2f }, { -24.0f, 10.2f, 6.6f, 15.6f, 6.6f }, { -31.0f, 9.0f, 5.6f, 17.6f, 11.8f } };
	auto ring = [](const Station &s, int from, float out) { // from the rail down round the keel
		const float w = s.high - s.keel, k = std::min(s.keel + 3.6f, s.keel + w * 0.55f);
		Ring r;
		if (from == 0)
			r = { { s.x, -s.rail - out, s.high }, { s.x, -s.water - (s.rail - s.water) * 0.45f - out, k }, { s.x, s.water + (s.rail - s.water) * 0.45f + out, k }, { s.x, s.rail + out, s.high } };
		else
			r = { { s.x, -s.water - (s.rail - s.water) * 0.45f, k }, { s.x, -s.water, s.keel + w * 0.16f }, { s.x, -s.water * 0.55f, s.keel }, { s.x, s.water * 0.55f, s.keel }, { s.x, s.water, s.keel + w * 0.16f }, { s.x, s.water + (s.rail - s.water) * 0.45f, k } };
		return r;
	};
	b.use(tarred, true); // strakes above, one side, twice
	for (int part = 0; part < 2; ++part)
		for (size_t i = 0; i + 1 < std::size(at); ++i)
		{
			const Ring p = ring(at[i], 0, 0.0f), q = ring(at[i + 1], 0, 0.0f);
			const V3 in = { 0.0f, part ? 0.8f : 0.0f, 0.0f };
			if (part == 0)
				b.face({ p[3], q[3], q[2], p[2] });
			else
				b.face({ q[3] - in, p[3] - in, p[2] - in, q[2] - in });
			++b.shape;
		}
	b.use(bottom);
	{
		std::vector<Ring> low;
		for (const Station &s : at)
			low.push_back(ring(s, 1, 0.0f));
		b.skin(low, true, true, 0.5f);
	}
	b.use(trim, true); // red along the rail and the wales
	for (size_t i = 0; i + 1 < std::size(at); ++i)
	{
		const Station &s = at[i], &t = at[i + 1];
		strut(b, { s.x, s.rail - 0.3f, s.high }, { t.x, t.rail - 0.3f, t.high }, 0.95f, 0.6f);
		auto wale = [&](const Station &o, float k) { const Ring r = ring(o, 0, 0.0f); return r[2] + (r[3] - r[2]) * k; };
		if (i > 0)
			strut(b, wale(s, 0.52f), wale(t, 0.52f), 0.4f, 0.4f);
		strut(b, wale(s, 0.02f), wale(t, 0.02f), 0.4f, 0.4f);
	}
	b.use(trim);
	strut(b, { 41.0f, 0.0f, 14.6f }, { 32.6f, 0.0f, 1.4f }, 0.8f, 0.9f);
	strut(b, { -31.0f, -9.4f, 17.6f }, { -31.0f, 9.4f, 17.6f }, 0.9f, 0.9f);
	b.use(tarred);
	b.block({ { { -31.1f, -7.2f, 14.0f }, { -31.1f, 7.2f, 14.0f }, { -31.1f, 9.0f, 17.6f }, { -31.1f, -9.0f, 17.6f } }, { { -30.4f, -7.2f, 14.0f }, { -30.4f, 7.2f, 14.0f }, { -30.4f, 9.0f, 17.6f }, { -30.4f, -9.0f, 17.6f } } });
	b.use(kWhite, true); // eyes, to find the way
	const V3 cheek = unit(V3{ 0.42f, 1.0f, -0.35f });
	b.plaque({ 31.6f, 4.15f, 9.7f }, unit(cross(kUp, cheek)), unit(cross(cheek, unit(cross(kUp, cheek)))), round(0.0f, 0.0f, 1.0f, 12), 0.25f, 0.08f);
	b.use(kBore, true);
	b.plaque(V3{ 31.6f, 4.15f, 9.7f } + cheek * 0.25f, unit(cross(kUp, cheek)), unit(cross(cheek, unit(cross(kUp, cheek)))), round(-0.15f, 0.0f, 0.42f, 10), 0.08f);
	// The deck, following the hull's line.
	b.use(deck);
	++b.shape;
	for (size_t i = 1; i + 1 < std::size(at); ++i)
	{
		const Station &s = at[i], &t = at[i + 1];
		const float zs = std::max(s.high - 2.3f, 8.4f), zt = std::max(t.high - 2.3f, 8.4f), ws = s.rail - 0.7f, wt = t.rail - 0.7f;
		b.face({ { t.x, -wt, zt }, { s.x, -ws, zs }, { s.x, ws, zs }, { t.x, wt, zt } });
	}
	b.use(deck);
	b.box(14.5f, 19.5f, -2.6f, 2.6f, 8.2f, 9.6f, 0.2f); // a hatch
	b.use(thatch);
	b.box(14.2f, 19.8f, -2.9f, 2.9f, 9.5f, 9.9f, 0.1f);

	// Two cabins, the hind one higher, under roofs of old boards.
	struct Cabin { float x0, x1, y, z0, z1; int panes; };
	for (const Cabin &c : { Cabin{ -10.4f, 6.4f, 8.9f, 8.0f, 14.3f, 5 }, Cabin{ -25.6f, -10.6f, 8.3f, 10.5f, 17.2f, 5 } })
	{
		b.use(wall);
		b.box(c.x0, c.x1, -c.y, c.y, c.z0, c.z1);
		const float mid = c.z1 - 1.75f, step = (c.x1 - c.x0) / static_cast<float>(c.panes);
		b.use(tarred, true);
		b.box(c.x0 - 0.1f, c.x1 + 0.1f, c.y - 0.1f, c.y + 0.25f, c.z1 - 0.55f, c.z1, 0.05f);
		b.box(c.x0 - 0.1f, c.x1 + 0.1f, c.y - 0.1f, c.y + 0.25f, mid - 1.65f, mid - 1.25f, 0.05f);
		std::vector<Stamp> all;
		for (int i = 0; i < c.panes; ++i)
			for (bool flip : { false, true })
				all.push_back({ b.part, { c.x0 + step * (static_cast<float>(i) + 0.5f), 0.0f, 0.0f }, flip });
		b.stamps = all;
		b.tint = tarred;
		b.plaque({ 0.0f, c.y, mid }, kOnLeft, kUp, step * 0.80f, 2.7f, 0.2f, 0.06f);
		b.tint = { 0.52f, 0.58f, 0.60f, 0.12f };
		b.plaque({ 0.0f, c.y + 0.2f, mid }, kOnLeft, kUp, step * 0.62f, 2.0f, 0.06f);
		b.tint = tarred;
		b.plaque({ 0.0f, c.y + 0.26f, mid }, kOnLeft, kUp, 0.22f, 2.0f, 0.08f);
		b.use(tarred);
		for (float y : { -5.6f, 0.0f, 5.6f })
		{
			b.tint = tarred;
			b.plaque({ c.x1, y, mid }, kOnFront, kUp, 4.2f, 2.7f, 0.2f, 0.06f);
			b.tint = { 0.52f, 0.58f, 0.60f, 0.12f };
			b.plaque({ c.x1 + 0.2f, y, mid }, kOnFront, kUp, 3.4f, 2.0f, 0.06f);
		}
		// Boards overlapping down both slopes, a ridge.
		const float e = 1.1f, rise = 1.7f;
		b.use(thatch, true);
		b.block({ { { c.x0 - e, 0.0f, c.z1 + rise - 0.5f }, { c.x1 + e, 0.0f, c.z1 + rise - 0.5f }, { c.x1 + e, 0.0f, c.z1 + rise }, { c.x0 - e, 0.0f, c.z1 + rise } }, { { c.x0 - e, c.y + 1.1f, c.z1 - 0.45f }, { c.x1 + e, c.y + 1.1f, c.z1 - 0.45f }, { c.x1 + e, c.y + 1.1f, c.z1 + 0.1f }, { c.x0 - e, c.y + 1.1f, c.z1 + 0.1f } } });
		b.stamps.clear();
		const int battens = static_cast<int>((c.x1 - c.x0 + 2.0f) / 2.1f);
		for (int i = 0; i <= battens; ++i)
			for (bool flip : { false, true })
				b.stamps.push_back({ b.part, { c.x0 - 0.7f + (c.x1 - c.x0 + 1.4f) * static_cast<float>(i) / static_cast<float>(battens), 0.0f, 0.0f }, flip });
		b.tint = { thatch.r * 0.8f, thatch.g * 0.8f, thatch.b * 0.8f, 0.9f };
		strut(b, { 0.0f, 0.2f, c.z1 + rise + 0.12f }, { 0.0f, c.y + 1.2f, c.z1 + 0.24f }, 0.5f, 0.3f);
		b.use(b.tint);
		b.box(c.x0 - e, c.x1 + e, -0.6f, 0.6f, c.z1 + rise - 0.1f, c.z1 + rise + 0.35f, 0.12f);
	}
	// Where it was hit: holes burnt through the roofs and the deck.
	b.use(kBore);
	b.hidden = b.wear != Damaged;
	b.loose = true; // (no shade under them while they are not there)
	int hole = 0;
	for (V3 p : { V3{ 1.8f, 4.6f, 15.6f }, V3{ -5.6f, -4.2f, 15.7f }, V3{ -15.2f, 4.4f, 18.5f }, V3{ -21.6f, -3.8f, 18.6f }, V3{ 23.6f, 3.4f, 9.0f }, V3{ 9.6f, -7.0f, 8.6f } })
	{
		Line ragged;
		for (int i = 0; i < 9; ++i)
		{
			const float q = 0.6981317f * static_cast<float>(i), k = 1.0f + 1.3f * chance(70 + hole, i);
			ragged.push_back({ 1.3f * k * std::cos(q), k * std::sin(q) });
		}
		b.plaque(p, kOnTop, hole < 4 ? unit(V3{ 0.0f, 1.0f, p.y > 0.0f ? -0.17f : 0.17f }) : kLeft, ragged, 0.06f);
		++hole;
	}
	b.loose = false;
	b.hidden = false;
	// The rudder, a tiller.
	b.use(bottom);
	b.box(-27.4f, -23.4f, -0.4f, 0.4f, 3.4f, 10.4f, 0.1f);
	b.use(tarred);
	b.rod({ -25.4f, 0.0f, 3.2f }, { -25.4f, 0.0f, 17.0f }, 0.45f, 8);
	for (float z : { 4.6f, 7.2f, 9.8f })
		b.box(-27.5f, -23.3f, -0.55f, 0.55f, z - 0.25f, z + 0.25f);

	// Masts and their sails of matting on battens. If it was hit, the fore mast has come down.
	struct Rig { V3 foot, top; float yaw; Line sail; float lean; };
	const Rig rigs[3] = {
		{ { 28.4f, 0.0f, 9.0f }, { 32.8f, 0.0f, 52.0f }, 12.0f, { { 14.4f, 16.8f }, { 36.1f, 15.9f }, { 36.4f, 38.1f }, { 28.3f, 54.0f }, { 16.5f, 38.3f } }, 0.0f },
		{ { 10.8f, 0.0f, 8.0f }, { 10.9f, 0.0f, 62.5f }, 13.0f, { { -18.4f, 22.5f }, { 12.9f, 19.2f }, { 12.9f, 47.0f }, { 1.5f, 69.0f }, { -14.7f, 49.7f } }, 0.0f },
		{ { -27.4f, 0.0f, 13.0f }, { -27.3f, 0.0f, 45.8f }, 6.0f, { { -40.8f, 19.7f }, { -24.7f, 19.2f }, { -24.7f, 35.9f }, { -30.2f, 47.6f }, { -40.0f, 34.7f } }, 0.0f } };
	for (int i = 0; i < 3; ++i)
	{
		const Rig &g = rigs[i];
		if (i == 0 && b.wear == Damaged)
			b.fit = [g](V3 p) { // over the bow
				const V3 d = p - g.foot;
				return V3{ g.foot.x + d.x * 0.42f + d.z * 0.72f, d.y - 0.10f * d.z, g.foot.z + 2.0f + d.z * 0.62f - d.x * 0.62f };
			};
		b.use(mast);
		b.turned(g.foot, g.top, { { 0.0f, 0.8f }, { 0.5f, 0.68f }, { 0.97f, 0.5f }, { 0.975f, 0.7f }, { 1.0f, 0.6f } }, 8);
		const float yaw = g.yaw * 0.0174533f, x0 = g.sail[1].x;
		auto place = [&](P2 p, float out) { return V3{ x0 + (p.x - x0) * std::cos(yaw), -0.95f + (p.x - x0) * std::sin(yaw) + out, p.y }; };
		// Between two battens each a strip of matting; the battens fan out towards the peak.
		auto edge = [&](float t, bool hind) { // along the fore or hind edge, from the foot to the peak
			const P2 a = hind ? g.sail[0] : g.sail[1], c = hind ? g.sail[4] : g.sail[2], e = g.sail[3];
			const float k = 0.62f;
			return t < k ? P2{ a.x + (c.x - a.x) * t / k, a.y + (c.y - a.y) * t / k } : P2{ c.x + (e.x - c.x) * (t - k) / (1.0f - k), c.y + (e.y - c.y) * (t - k) / (1.0f - k) };
		};
		const int strips = i == 1 ? 11 : 9;
		for (int s = 0; s < strips; ++s)
		{
			const float t0 = static_cast<float>(s) / static_cast<float>(strips), t1 = static_cast<float>(s + 1) / static_cast<float>(strips);
			const P2 a = edge(t0, false), c = edge(t0, true), d = edge(t1, true), e = edge(t1, false);
			Tint cloth = sail;
			const float tone = 0.93f + 0.14f * chance(i + 2, s);
			cloth.r *= tone; cloth.g *= tone; cloth.b *= tone;
			b.tint = cloth;
			const bool torn = b.wear == Damaged && (s == 3 || s == 6);
			auto quad = [&](P2 p, P2 q, P2 u, P2 v) { // seen from both sides
				++b.shape;
				const V3 k[4] = { place(p, 0.0f), place(q, 0.0f), place(u, 0.0f), place(v, 0.0f) };
				const V3 thin = { 0.0f, 0.16f, 0.0f };
				b.face({ k[0] + thin, k[1] + thin, k[2] + thin, k[3] + thin });
				b.face({ k[3] - thin, k[2] - thin, k[1] - thin, k[0] - thin });
			};
			const float cut = torn ? 0.36f : 0.5f, cut2 = torn ? 0.70f : 0.5f;
			auto mix = [](P2 p, P2 q, float k) { return P2{ p.x + (q.x - p.x) * k, p.y + (q.y - p.y) * k }; };
			quad(a, mix(a, c, cut), mix(e, d, cut * 0.9f), e);
			quad(mix(a, c, cut2), c, d, mix(e, d, torn ? 0.62f : 0.45f));
			b.tint = { 0.52f, 0.29f, 0.25f, 0.8f };
			strut(b, place(a, 0.0f), place(c, 0.0f), 0.62f, 0.42f);
		}
		b.tint = mast;
		const Line rim = { g.sail[1], g.sail[2], g.sail[3], g.sail[4], g.sail[0] };
		for (size_t k = 0; k + 1 < rim.size(); ++k)
			b.rod(place(rim[k], 0.0f), place(rim[k + 1], 0.0f), 0.26f, 5);
		b.tint = kBlack; // the sheet
		b.hidden = i == 0 && b.wear == Damaged;
		b.rod(place(g.sail[0], 0.0f), { g.sail[0].x + (i == 2 ? 11.0f : -1.0f), i == 2 ? 0.0f : 6.0f, i == 1 ? 18.0f : i == 2 ? 17.8f : 11.0f }, 0.12f, 4);
		b.hidden = false;
		b.fit = nullptr;
	}
}

// ---- walls of sandbags --------------------------------------------------------------------------

// Rows of them between x0 and x1, each course a little further in, the top one laid across.
void sackWall(Builder &b, float x0, float x1, float half, int rows, float h)
{
	const float l = 3.6f, w = 2.3f;
	std::vector<Sack> along, across;
	const bool hit = b.structure && b.wear != Whole;
	const bool was = b.hidden;
	auto filling = [&](Tint tint, float top, bool there) {
		b.tint = tint;
		b.hidden = was || !there;
		b.slab({ { x0 + 1.5f, 0.0f }, { x1 - 1.5f, 0.0f }, { x1 - 2.2f, top }, { x0 + 2.2f, top } }, -half * 0.55f, half * 0.55f);
	};
	filling(kSackShade, h * (static_cast<float>(rows) - 0.6f), !hit);
	b.loose = true;
	if (b.structure) // the upper ones have come down
		filling(kSpilt, h * 2.0f, b.wear == Damaged);
	b.loose = false;
	b.hidden = was;
	for (int row = 0; row < rows; ++row)
	{
		const float in = static_cast<float>(row) * 0.42f, a = x0 + in, e = x1 - in, y = half - w * 0.5f - 0.38f * static_cast<float>(row), z = h * static_cast<float>(row);
		if (row == rows - 1)
		{
			const int m = static_cast<int>((e - a) / w);
			for (int i = 0; i <= m; ++i)
				across.push_back({ { a + w * 0.5f + (e - a - w) * static_cast<float>(i) / static_cast<float>(m), 0.12f * static_cast<float>(i % 3 - 1), z }, 90.0f });
			continue;
		}
		const int n = std::max(static_cast<int>(std::lround((e - a) / l)), 1);
		const float step = (e - a) / static_cast<float>(n);
		for (int i = 0; i < n; ++i)
			for (float side : { -1.0f, 1.0f })
				along.push_back({ { a + step * (static_cast<float>(i) + 0.5f + ((row & 1) ? 0.16f : -0.10f)), side * y, z }, side > 0.0f ? 0.0f : 180.0f });
		for (float x : { a + w * 0.4f, e - w * 0.4f }) // the ends are closed
			along.push_back({ { x, 0.0f, z }, x < (x0 + x1) * 0.5f ? 90.0f : -90.0f });
	}
	sacks(b, b.structure ? scattered(b, along, h) : along, l * 1.10f, w, h * 1.16f);
	sacks(b, b.structure ? scattered(b, across, h) : across, half * 1.08f, w * 1.1f, h * 1.1f);
}
void sackWallShort(Builder &b)
{
	begin(b);
	sackWall(b, -8.0f, 8.0f, 4.4f, 4, 2.2f);
	b.use(kSpilt); // sand run out of the bags
	b.loose = true;
	b.hidden = b.hidden || b.wear == Whole;
	Line spilt;
	for (int i = 0; i < 18; ++i)
	{
		const float q = 0.3490659f * static_cast<float>(i), r = 0.72f + 0.42f * chance(33, i);
		spilt.push_back({ 11.5f * r * std::cos(q), 8.0f * r * std::sin(q) });
	}
	b.plaque({ 0.0f, 0.0f, 0.02f }, kOnTop, kLeft, spilt, 0.12f);
	b.loose = false;
	b.hidden = false;
}
void sackWallFalling(Builder &b)
{
	begin(b);
	b.fit = [](V3 p) { return V3{ p.x, p.y, p.z * (0.34f + 0.66f * std::clamp((p.x + 17.5f) / 21.0f, 0.0f, 1.0f)) }; };
	sackWall(b, -18.0f, 6.0f, 4.4f, 4, 2.1f);
	b.fit = nullptr;
}

void sackWallLong(Builder &b)
{
	begin(b);
	sackWall(b, -13.8f, 13.7f, 4.5f, 4, 2.2f);
}
// A corner of a wall, two courses high; and sacks that fell off somebody's cart.
void sackCorner(Builder &b)
{
	begin(b);
	std::vector<Sack> all;
	for (int row = 0; row < 3; ++row)
	{
		const float z = 2.2f * static_cast<float>(row), in = 0.35f * static_cast<float>(row), slip = (row & 1) ? 1.4f : 0.0f;
		for (float x : { -3.2f, 0.9f, 4.6f })
			all.push_back({ { x + slip * 0.6f - in, 2.9f - in, z }, 0.0f });
		all.push_back({ { -3.6f + in, -2.2f + slip, z }, 90.0f });
	}
	sacks(b, all, 4.3f, 2.4f, 2.5f);
}
void sacksFallen1(Builder &b)
{
	begin(b);
	sacks(b, { { { 0.0f, -10.4f, 1.0f }, -56.0f }, { { -2.9f, -10.6f, 0.0f }, -52.0f }, { { 3.7f, -7.7f, 0.0f }, -107.0f }, { { -0.8f, 11.2f, 0.0f }, -57.0f } }, 6.2f, 3.4f, 1.7f);
}
void sacksFallen2(Builder &b)
{
	begin(b);
	sacks(b, { { { 0.3f, 0.2f, 1.2f }, -56.0f }, { { -0.7f, -0.5f, 0.0f }, -118.0f } }, 6.4f, 3.6f, 1.6f);
}
void sacksFallen3(Builder &b)
{
	begin(b);
	sacks(b, { { { 5.4f, 5.6f, 0.0f }, -17.0f }, { { -2.3f, -5.1f, 0.0f }, -20.0f }, { { -7.4f, -10.6f, 0.9f }, -17.0f }, { { -11.4f, -9.4f, 0.0f }, -56.0f } }, 6.4f, 3.4f, 1.8f);
}
// What is worth taking from a wreck: steel cases, wooden boxes, great shells on their bases.
void salvage(Builder &b)
{
	begin(b);
	b.metre = 0.2f;
	const Tint shell = { 0.23f, 0.31f, 0.30f, 0.5f, 0.1f, Smooth }, rim = { 0.36f, 0.45f, 0.43f, 0.45f, 0.1f }, mark = { 0.60f, 0.62f, 0.52f, 0.7f };
	auto chest = [&](V3 at, float turn, int high) { // two side by side, stacked
		b.aim(at, 0.0f, turn);
		const float l = 3.6f, w = 4.1f, h = 2.55f;
		b.stamps.clear();
		for (float side : { -0.5f, 0.5f })
			for (int k = high - 1; k >= 0; --k)
				b.stamps.push_back({ b.part, b.turnedTo({ 0.0f, side * (w + 0.12f), h * static_cast<float>(k) }) });
		b.tint = shell;
		b.box(-l * 0.5f + 0.1f, l * 0.5f - 0.1f, -w * 0.5f + 0.1f, w * 0.5f - 0.1f, 0.0f, h - 0.12f);
		b.tint = rim;
		b.frame(-l * 0.5f, l * 0.5f, -w * 0.5f, w * 0.5f, h - 0.3f, 0.32f, 0.3f);
		b.frame(-l * 0.5f, l * 0.5f, -w * 0.5f, w * 0.5f, 0.0f, 0.32f, 0.3f);
		for (float x : { -1.0f, 1.0f })
		{
			b.tint = rim;
			for (float y : { -w * 0.5f + 0.2f, w * 0.5f - 0.2f })
				b.box(x * (l * 0.5f - 0.2f) - 0.2f, x * (l * 0.5f - 0.2f) + 0.2f, y - 0.2f, y + 0.2f, 0.3f, h - 0.3f);
			b.tint = mark;
			b.plaque({ x * (l * 0.5f - 0.1f), 0.0f, h * 0.5f }, x > 0.0f ? kLeft : kRight, kUp, 1.5f, 0.7f, 0.08f);
		}
		b.use(b.tint);
		b.level();
	};
	chest({ -3.2f, 3.4f, 0.0f }, 0.0f, 4);
	chest({ 3.6f, -3.2f, 0.0f }, -14.0f, 1);
	chest({ 3.9f, -3.4f, 2.55f }, -38.0f, 1);
	crate(b, { -4.1f, -4.5f, 0.0f }, 7.0f, 6.0f, 4.0f, 0.0f);
	crate(b, { -4.3f, -4.7f, 4.0f }, 4.6f, 4.8f, 3.7f, 18.0f);
	for (P2 at : { P2{ 2.5f, 2.1f }, P2{ 6.8f, 2.5f }, P2{ 3.4f, 5.9f }, P2{ -6.7f, 4.5f } })
		b.stamps.push_back({ b.part, { at.x, at.y, 0.0f } });
	b.stamps.erase(b.stamps.begin());
	auto turn = [&](float z0, float z1, const Line &p) { b.turned({ 0.0f, 0.0f, z0 }, { 0.0f, 0.0f, z1 }, p, 12); };
	b.tint = kBronze;
	turn(0.0f, 3.2f, { { 0.0f, 1.45f }, { 0.08f, 1.45f }, { 0.1f, 1.3f }, { 1.0f, 1.26f } });
	b.tint = { 0.30f, 0.31f, 0.24f, 0.45f, 0.2f, Smooth };
	turn(3.2f, 5.6f, { { 0.0f, 1.2f }, { 0.5f, 1.05f }, { 1.0f, 0.55f } });
	b.tint = kRed;
	turn(3.5f, 3.8f, { { 0.0f, 1.24f }, { 1.0f, 1.21f } });
	b.tint = kSteel;
	turn(5.6f, 6.7f, { { 0.0f, 0.55f }, { 0.4f, 0.42f }, { 1.0f, 0.08f } });
	b.use(kSteel);
}

// ---- things that stand about --------------------------------------------------------------------

void skip(Builder &b)
{
	begin(b);
	b.metre = 0.28f;
	const Tint navy = { 0.095f, 0.115f, 0.185f, 0.5f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f }, rail = { 0.42f, 0.48f, 0.58f, 0.4f, 0.2f }, lid = { 0.33f, 0.235f, 0.24f, 0.8f, 0.0f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.2f };
	const float y0 = -4.1f, y1 = 4.1f, low = 7.3f, high = 10.6f;
	b.tint = navy;
	b.beam({ { y0, 0.3f }, { y1, 0.3f }, { y1, high }, { y0, low } }, -7.4f, 7.4f, 0.18f);
	b.tint = kBore;
	b.box(-7.0f, 7.0f, -3.7f, 3.7f, 0.0f, 0.4f);
	b.tint = { 0.40f, 0.21f, 0.10f, 0.9f, 0.0f, Smooth }; // rust round the foot
	b.frame(-7.55f, 7.55f, y0 - 0.15f, y1 + 0.15f, 0.35f, 0.4f, 0.8f);
	b.tint = rail;
	for (float z : { 2.0f, 4.7f, 7.4f })
	{
		b.box(-7.2f, 7.2f, y1 - 0.05f, y1 + 0.3f, z, z + 0.42f, 0.08f);
		if (z < 7.0f)
			b.box(-7.2f, 7.2f, y0 - 0.3f, y0 + 0.05f, z, z + 0.42f, 0.08f);
	}
	b.tint = navy;
	for (float x : { -7.3f, 7.3f }) // posts at the corners, pockets to lift it by
	{
		b.box(x - 0.3f, x + 0.3f, y1 - 0.4f, y1 + 0.35f, 0.4f, high - 0.1f, 0.08f);
		b.box(x - 0.3f, x + 0.3f, y0 - 0.35f, y0 + 0.4f, 0.4f, low - 0.1f, 0.08f);
	}
	for (float side : { -1.0f, 1.0f })
	{
		b.tint = rail;
		b.box(side > 0.0f ? 7.35f : -8.0f, side > 0.0f ? 8.0f : -7.35f, -1.6f, 1.6f, 3.4f, 4.5f, 0.12f);
		b.tint = { 0.72f, 0.50f, 0.12f, 0.5f, 0.2f }; // the lock
		b.box(side > 0.0f ? 7.3f : -7.75f, side > 0.0f ? 7.75f : -7.3f, -3.3f, -2.5f, 5.0f, 5.9f, 0.1f);
		b.tint = kSteel;
		b.box(side > 0.0f ? 7.3f : -7.65f, side > 0.0f ? 7.65f : -7.3f, -3.15f, -2.65f, 5.8f, 6.5f, 0.05f);
	}
	// The lid: six ribbed boards of plastic down the slope, one ajar.
	const V3 fall = unit(V3{ 0.0f, y1 - y0, high - low }), up = unit(V3{ 0.0f, low - high, y1 - y0 });
	const V3 mid = { 0.0f, 0.0f, (low + high) * 0.5f };
	b.tint = { lid.r * 0.4f, lid.g * 0.4f, lid.b * 0.4f, 0.9f, 0.0f, Smooth };
	b.plaque(mid, kFore, fall, 15.0f, 9.0f, 0.12f);
	for (int i = 0; i < 8; ++i)
	{
		const float x = -6.58f + 1.88f * static_cast<float>(i), tone = 0.8f + 0.4f * chance(11, i);
		b.tint = { lid.r * tone, lid.g * tone, lid.b * tone, 0.8f, 0.0f, Wood };
		b.plaque(mid + V3{ x, 0.0f, 0.0f } + up * 0.1f, kFore, fall, 1.62f, 9.1f, 0.42f, 0.14f);
	}
	b.tint = kIron;
	b.rod(V3{ -7.4f, y1 + 0.1f, high + 0.25f }, V3{ 7.4f, y1 + 0.1f, high + 0.25f }, 0.22f, 6);
	// A notice nobody reads.
	b.tint = { 0.80f, 0.78f, 0.74f, 0.6f, 0.0f, Smooth };
	b.plaque({ -5.7f, y1 + 0.02f, 6.9f }, kOnLeft, kUp, 1.9f, 2.5f, 0.38f);
	b.tint = { 0.62f, 0.12f, 0.08f, 0.6f, 0.0f, Smooth };
	b.plaque({ -5.7f, y1 + 0.4f, 6.2f }, kOnLeft, kUp, 1.6f, 0.4f, 0.04f);
	for (float x : { -5.2f, -5.7f, -6.2f })
		b.plaque({ x, y1 + 0.4f, 7.3f }, kOnLeft, kUp, 0.26f, 1.0f, 0.04f);
}
void barrelOrange(Builder &b)
{
	b.metre = 0.13f;
	b.on("BODY");
	drums(b, { { 0.25f, 0.0f, 0.0f } }, 2.4f, 6.6f, { 0.80f, 0.54f, 0.22f, 0.6f, 0.0f, Sheet, 0.0f, 0.0f, 0.0f, 0.0f, 0.35f }, { 0.88f, 0.68f, 0.36f, 0.6f }, 18);
	b.tint = { 0.13f, 0.08f, 0.045f, 0.75f, 0.1f };
	for (float z : { 2.0f, 4.18f, 6.3f }) // dark hoops
		b.turned({ 0.25f, 0.0f, z }, { 0.25f, 0.0f, z + 0.34f }, { { 0.0f, 2.3f }, { 0.1f, 2.44f }, { 0.9f, 2.44f }, { 1.0f, 2.3f } }, 18, false);
	b.tint = { 0.92f, 0.74f, 0.43f, 0.6f };
	for (float z : { 1.88f, 4.06f })
		b.turned({ 0.25f, 0.0f, z }, { 0.25f, 0.0f, z + 0.14f }, { { 0.0f, 2.3f }, { 0.3f, 2.43f }, { 1.0f, 2.43f } }, 18, false);
	b.tint = { 0.10f, 0.07f, 0.04f, 0.8f }; // what was in it, stencilled out
	for (int i = 0; i < 4; ++i)
		b.plaque({ 0.0f, -0.75f + 0.5f * static_cast<float>(i), 6.42f }, kOnTop, kLeft, 0.42f, 0.36f, 0.02f);
}
void barrelGreen(Builder &b)
{
	begin(b);
	b.metre = 0.13f;
	const bool hit = b.wear != Whole; // then it leans
	const Tint side = { 0.09f, 0.31f, 0.215f, 0.5f, 0.0f, Sheet, 0.0f, 0.0f, 0.0f, 0.0f, 0.2f }, bright = { 0.62f, 0.74f, 0.73f, 0.35f, 0.2f };
	const V3 at = { -0.38f, 0.42f, 0.0f };
	b.aim({ 0.0f, 0.0f, 0.0f }, hit ? 5.0f : 0.0f);
	drums(b, { at }, 2.3f, 6.85f, side, { 0.34f, 0.63f, 0.72f, 0.45f, 0.0f, Marking, 0.14f, 0.33f, 0.41f }, 18);
	b.tint = bright;
	for (float z : { 2.2f, 4.45f, 6.6f })
		b.turned(at + kUp * z, at + kUp * (z + 0.2f), { { 0.0f, 2.2f }, { 0.2f, 2.36f }, { 0.8f, 2.36f }, { 1.0f, z > 6.0f ? 2.1f : 2.2f } }, 18, false);
	b.level();
}
void crates(Builder &b)
{
	begin(b);
	b.metre = 0.2f;
	const Tint ply = { 0.66f, 0.49f, 0.24f, 0.8f, 0.0f, Wood }, edge = { 0.52f, 0.38f, 0.19f, 0.85f }, pink = { 0.76f, 0.50f, 0.41f, 0.8f, 0.0f, Marking, 0.52f, 0.29f, 0.23f }, white = { 0.80f, 0.77f, 0.72f, 0.6f }, olive = { 0.385f, 0.385f, 0.12f, 0.7f }, stamp = { 0.06f, 0.065f, 0.03f, 0.8f, 0.0f, Smooth };
	// Six faces with what is nailed on them: right, up as seen from outside; w, h of the face.
	struct Side { V3 at, right, up; float w, h; };
	auto sides = [](float w, float d, float h) { return std::vector<Side>{ { { w * 0.5f, 0.0f, h * 0.5f }, kOnFront, kUp, d, h }, { { -w * 0.5f, 0.0f, h * 0.5f }, kOnBack, kUp, d, h }, { { 0.0f, d * 0.5f, h * 0.5f }, kOnLeft, kUp, w, h }, { { 0.0f, -d * 0.5f, h * 0.5f }, kFore, kUp, w, h }, { { 0.0f, 0.0f, h }, kOnTop, kLeft, w, d } }; };
	auto frame = [&](const Side &s, float e, float out) {
		for (float k : { -1.0f, 1.0f })
		{
			b.plaque(s.at + s.up * (k * (s.h - e) * 0.5f), s.right, s.up, s.w + out * 2.0f, e, out);
			b.plaque(s.at + s.right * (k * (s.w - e) * 0.5f), s.right, s.up, e, s.h - e * 2.0f, out);
		}
	};
	b.tint = ply;
	b.box(-2.93f, 2.93f, -2.93f, 2.93f, 0.0f, 2.95f);
	for (Side s : sides(5.86f, 5.86f, 2.95f))
	{
		b.tint = edge;
		frame(s, 0.22f, 0.07f);
		b.plaque(s.at - s.right * (s.w * 0.16f), s.right, s.up, 0.1f, s.h - 0.4f, 0.05f);
	}
	const bool hit = b.wear == Damaged || b.wear == Ruined;
	if (hit) // the pink one is crushed
	{
		b.rooted = false;
		b.fit = [](V3 p) { return V3{ p.x + 0.25f * p.z, p.y * 1.05f, p.z * std::clamp(0.62f - 0.11f * (p.x - 3.2f), 0.2f, 0.7f) }; };
	}
	b.aim({ 4.55f, 0.52f, 0.0f }, 0.0f, 0.0f);
	b.tint = pink;
	b.box(-1.43f, 1.43f, -1.43f, 1.43f, 0.0f, 2.93f);
	for (Side s : sides(2.86f, 2.86f, 2.93f))
	{
		b.tint = white;
		frame(s, 0.17f, 0.07f);
		b.plaque(s.at, s.right, s.up, 0.15f, s.h - 0.3f, 0.05f);
		for (float p : { -1.0f, 1.0f })
			for (float q : { -1.0f, 1.0f })
				b.plaque(s.at + s.right * (p * s.w * 0.36f) + s.up * (q * s.h * 0.36f), s.right * (-p) + s.up * q, (s.right * p + s.up * q), 1.0f, 0.13f, 0.06f);
		b.tint = { 0.55f, 0.06f, 0.04f, 0.6f, 0.0f, Smooth };
		b.plaque(s.at + s.right * 0.42f + s.up * 0.7f, s.right, s.up, 0.2f, 0.26f, 0.05f);
	}
	b.fit = nullptr;
	b.rooted = true;
	b.aim({ 1.6f, 0.32f, 2.98f }, 0.0f, 30.0f, hit ? 5.0f : 0.0f);
	b.tint = olive;
	b.box(-1.52f, 1.52f, -1.52f, 1.52f, 0.0f, 3.0f, 0.07f);
	for (Side s : sides(3.04f, 3.04f, 3.0f))
	{
		if (s.up.z > 0.5f)
		{
			b.tint = stamp; // this side up, and lines nobody can read
			b.plaque(s.at + s.up * 0.75f, s.right, s.up, { { -0.09f, -0.3f }, { 0.09f, -0.3f }, { 0.09f, 0.02f }, { -0.09f, 0.02f } }, 0.02f);
			b.plaque(s.at + s.up * 0.75f, s.right, s.up, { { -0.27f, 0.0f }, { 0.27f, 0.0f }, { 0.0f, 0.32f } }, 0.02f);
			for (int i = 0; i < 4; ++i)
			{
				const float w = 0.6f + 0.36f * static_cast<float>(i % 3);
				b.plaque(s.at + s.up * (0.24f - 0.23f * static_cast<float>(i)) - s.right * (w * 0.27f), s.right, s.up, w * 0.42f, 0.11f, 0.02f);
				b.plaque(s.at + s.up * (0.24f - 0.23f * static_cast<float>(i)) + s.right * (w * 0.27f), s.right, s.up, w * 0.46f, 0.11f, 0.02f);
			}
		}
	}
	b.level();
}
void ammunition(Builder &b)
{
	begin(b);
	b.metre = 0.2f;
	const Tint shell = { 0.17f, 0.235f, 0.225f, 0.5f, 0.1f }, rim = { 0.265f, 0.345f, 0.33f, 0.45f, 0.1f }, mark = { 0.05f, 0.07f, 0.07f, 0.7f };
	// Steel cases, all alike: long along x, their rims standing out.
	const float l = 4.6f, w = 2.27f, h = 2.32f;
	const bool hit = b.wear == Damaged || b.wear == Ruined;
	struct Fallen { V3 at; float up, left, roll; };
	const Fallen fallen[2] = { { { 8.4f, 6.6f, 0.4f }, 4.0f, -20.0f, 5.0f }, { { 7.6f, -1.0f, 0.4f }, -4.0f, 62.0f, 0.0f } };
	auto lay = [&](V3 middle, float turn, int high) {
		b.aim({ 0.0f, 0.0f, 0.0f }, 0.0f, turn);
		b.stamps.clear();
		for (int k = high - 1; k >= 0; --k)
			b.stamps.push_back({ b.part, middle + kUp * (h * 1.015f * static_cast<float>(k)) });
		for (int two = 0; two < 2; ++two) // side by side; if they were hit, those on top lie on the ground
		{
			float m = two ? 0.515f * w : -0.515f * w;
			if (hit && high == 1)
			{
				const Fallen &f = fallen[two];
				b.stamps = { { b.part } };
				b.aim(f.at, f.up, f.left, f.roll);
				m = 0.0f;
			}
			auto at = [&](float in, float z) { return Ring{ { -l * 0.5f + in, m - w * 0.5f + in, z }, { l * 0.5f - in, m - w * 0.5f + in, z }, { l * 0.5f - in, m + w * 0.5f - in, z }, { -l * 0.5f + in, m + w * 0.5f - in, z } }; };
			b.tint = shell;
			b.block({ at(0.08f, 0.02f), at(0.08f, h - 0.1f) }, false, true);
			b.tint = rim;
			b.frame(-l * 0.5f, l * 0.5f, m - w * 0.5f, m + w * 0.5f, h - 0.24f, 0.2f, 0.24f);
			for (V3 c : at(0.1f, 0.0f)) // the corners' irons
				strut(b, c, c + kUp * (h - 0.2f), 0.2f, 0.2f);
			for (float x : { -1.0f, 1.0f }) // handles
				b.plaque({ x * (l * 0.5f - 0.08f), m, h * 0.6f }, x > 0.0f ? kOnFront : kOnBack, kUp, 0.8f, 0.16f, 0.12f);
			b.tint = mark;
			for (int i = 0; i < 2; ++i)
			{
				const float off = 0.13f - 0.3f * static_cast<float>(i), wide = 1.2f - 0.4f * static_cast<float>(i);
				b.plaque({ 0.0f, two ? m + w * 0.5f - 0.08f : m - w * 0.5f + 0.08f, h * 0.55f + off }, two ? kOnLeft : kFore, kUp, wide, 0.16f, 0.02f);
				b.plaque({ 1.0f, m + off, h - 0.1f }, kOnTop, kLeft, wide, 0.16f, 0.02f);
			}
		}
	};
	lay({ -3.42f, -0.35f, 0.0f }, 0.0f, 5);
	lay({ 4.3f, 3.0f, 0.0f }, -52.0f, 2);
	lay({ 4.3f, 2.9f, h * 2.05f }, 72.0f, 1);
	b.level();
}
void planter(Builder &b)
{
	b.metre = 0.12f;
	b.on("BODY");
	const float o = 7.15f, i = 5.55f;
	const Tint cream = { 0.98f, 0.95f, 0.84f, 0.85f, 0.0f, Marking, 0.76f, 0.69f, 0.53f };
	b.tint = cream;
	for (float side : { -1.0f, 1.0f }) // four kerbs, mitred at the corners
	{
		for (bool along : { true, false })
		{
			auto at = [&](float across, float t, float z) { return along ? V3{ t * across, side * across, z } : V3{ side * across, t * across, z }; };
			std::vector<Ring> rings;
			for (float t : { -1.0f, 1.0f })
				rings.push_back({ at(o - 0.15f, t, 0.0f), at(o - 0.15f, t, 2.0f), at(o, t, 2.05f), at(o, t, 2.55f), at(o - 0.12f, t, 2.7f), at(i + 0.1f, t, 2.7f), at(i, t, 2.6f), at(i, t, 1.2f), at(i + 0.2f, t, 0.0f) });
			b.block(rings, false, false);
		}
	}
	b.tint = { 0.50f, 0.51f, 0.34f, 0.95f, 0.0f, Earth, 0.45f, 0.49f, 0.29f, 0.03f };
	const int n = 4; // the soil, a little uneven
	auto height = [](int x, int y) { return 1.75f + 0.5f * chance(x + 31, y + 17); };
	++b.shape;
	for (int x = 0; x < n; ++x)
		for (int y = 0; y < n; ++y)
		{
			auto p = [&](int u, int v) { return V3{ -i + 2.0f * i * static_cast<float>(u) / n, -i + 2.0f * i * static_cast<float>(v) / n, height(u, v) }; };
			b.face({ p(x, y), p(x + 1, y), p(x + 1, y + 1) });
			b.face({ p(x, y), p(x + 1, y + 1), p(x, y + 1) });
		}
}
void tyreStacks(Builder &b)
{
	begin(b);
	b.metre = 0.15f;
	// Each heap turned in one piece: treads with a groove round them, the walls bulging between, a pale
	// bead on top, dark down inside.
	struct Heap { V3 at; int high, left; }; // left: how many are, once it was hit
	const float h = 2.2f, r = 3.4f;
	for (const Heap &s : { Heap{ { 0.1f, 6.5f, 0.0f }, 4, 3 }, Heap{ { -0.05f, 0.05f, 0.0f }, 5, 2 }, Heap{ { 0.0f, -6.5f, 0.0f }, 3, 3 } })
	{
		const int stand = b.wear == Damaged || b.wear == Ruined ? s.left : s.high;
		const float top = h * static_cast<float>(stand);
		for (int i = 0; i < s.high; ++i)
		{
			const V3 a = s.at + V3{ 0.1f * static_cast<float>((i * 5) % 3 - 1), 0.1f * static_cast<float>((i * 7) % 3 - 1), h * static_cast<float>(i) };
			b.hidden = i >= stand;
			b.tint = { 0.17f, 0.145f, 0.125f, 0.9f };
			b.turned(a, a + kUp * h, { { 0.0f, r * 0.84f }, { 0.2f, r }, { 0.45f, r }, { 0.5f, r * 0.96f }, { 0.55f, r }, { 0.8f, r }, { 1.0f, r * 0.84f }, { 1.02f, r * 0.6f } }, 14, false);
		}
		b.hidden = false;
		b.tint = { 0.27f, 0.265f, 0.25f, 0.8f };
		b.turned(s.at + kUp * (top - 0.8f), s.at + kUp * top, { { 1.0f, r * 0.86f }, { 1.0f, r * 0.80f }, { 1.06f, r * 0.77f }, { 1.0f, r * 0.73f }, { 0.85f, r * 0.64f }, { 0.0f, r * 0.62f } }, 14, false);
		b.use(kBore);
		b.turned(s.at + kUp * (top - 0.9f), s.at + kUp * (top - 0.8f), { { 0.0f, r * 0.7f }, { 1.0f, r * 0.7f } }, 10);
	}
}

// Links between steel posts.
void chainPosts(Builder &b, const std::vector<V3> &at, float h, float r, Tint paint)
{
	b.stamps.clear();
	for (V3 p : at)
		b.stamps.push_back({ b.part, p });
	b.tint = paint;
	b.turned({ 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, h }, { { 0.0f, r * 1.7f }, { 0.02f, r * 1.7f }, { 0.03f, r }, { 0.95f, r }, { 0.955f, r * 1.3f }, { 0.985f, r * 1.3f }, { 1.0f, r * 0.6f } }, 10);
	for (float z : { 0.3f, 0.62f, 0.9f }) // clamps
		b.turned({ 0.0f, 0.0f, h * z }, { 0.0f, 0.0f, h * z + 0.35f }, { { 0.0f, r * 1.28f }, { 1.0f, r * 1.28f } }, 8);
	b.use(paint);
}
void chainFence(Builder &b)
{
	begin(b);
	const Tint pale = { 0.62f, 0.62f, 0.63f, 0.4f, 0.4f, Smooth };
	const bool down = b.wear == Ruined, torn = b.wear == Damaged;
	chainPosts(b, { { 0.15f, 0.0f, 0.0f }, { 27.55f, 0.0f, 0.0f } }, 18.3f, 0.42f, pale);
	b.tint = pale;
	const bool was = b.hidden;
	b.hidden = was || down;
	b.rod({ 0.2f, 0.0f, 17.0f }, { 27.5f, 0.0f, 17.0f }, 0.2f, 6);
	b.hidden = was;
	b.rod({ 0.2f, 0.0f, 0.7f }, { 27.5f, 0.0f, 0.7f }, 0.16f, 6);
	for (int i = 0; i < 3; ++i) // three widths of it
	{
		b.hidden = was || down || (torn && i == 1);
		b.mesh({ 0.3f + 9.05f * static_cast<float>(i), 0.0f, 0.7f }, { 9.35f + 9.05f * static_cast<float>(i), 0.0f, 0.7f }, 16.3f);
	}
	b.hidden = was;
}
void barbedFence(Builder &b)
{
	begin(b);
	const Tint blue = { 0.13f, 0.16f, 0.21f, 0.5f, 0.3f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.2f };
	const bool down = b.wear == Ruined, torn = b.wear == Damaged;
	chainPosts(b, { { -13.7f, 0.0f, 0.0f }, { 13.7f, 0.0f, 0.0f } }, 19.6f, 0.46f, blue);
	const bool was = b.hidden;
	b.tint = blue;
	for (float z : { 0.8f, 16.5f })
	{
		b.hidden = was || (down && z > 1.0f);
		b.rod({ -13.7f, 0.0f, z }, { 13.7f, 0.0f, z }, 0.22f, 6);
	}
	for (float x : { -13.7f, 13.7f })
		for (float side : { -1.0f, 1.0f })
			bar(b, { x, 0.0f, 18.6f }, { x, side * 1.3f, 21.9f }, 0.17f);
	for (int i = 0; i < 3; ++i)
	{
		b.hidden = was || down || (torn && i == 1);
		b.mesh({ -13.6f + 9.07f * static_cast<float>(i), 0.0f, 0.8f }, { -4.53f + 9.07f * static_cast<float>(i), 0.0f, 0.8f }, 15.7f);
		b.hidden = was || down;
		for (float tip : { -40.0f, 40.0f }) // a coil: two sheets of it that cross
		{
			b.aim({ 0.0f, 0.0f, 20.6f }, 0.0f, 0.0f, tip);
			b.mesh({ -13.6f + 9.07f * static_cast<float>(i), 0.0f, -2.1f }, { -4.53f + 9.07f * static_cast<float>(i), 0.0f, -2.1f }, 4.2f, true);
		}
		b.level();
	}
	b.hidden = was;
}

void swingFrame(Builder &b)
{
	b.metre = 0.2f;
	const Tint paint = { 0.62f, 0.67f, 0.70f, 0.55f, 0.1f, Sheet, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f }, chain = { 0.62f, 0.60f, 0.56f, 0.4f, 0.5f }, seat = { 0.075f, 0.07f, 0.36f, 0.45f };
	b.on("FRAME", "PLAYGROUND");
	b.tint = paint;
	b.rod({ -6.6f, 0.0f, 13.5f }, { 6.3f, 0.0f, 13.5f }, 0.36f, 10);
	for (float x : { -6.35f, 6.05f })
	{
		for (float side : { -1.0f, 1.0f })
		{
			b.turned({ x, 0.0f, 13.6f }, { x, side * 5.05f, 0.1f }, { { 0.0f, 0.34f }, { 0.97f, 0.34f }, { 0.975f, 0.5f }, { 1.0f, 0.5f } }, 8);
			b.plaque({ x + (x > 0.0f ? 0.3f : -0.3f), side * 0.55f, 12.6f }, x > 0.0f ? kOnFront : kOnBack, kUp, 1.0f, 1.0f, 0.1f);
		}
		b.rod({ x, -3.55f, 4.2f }, { x, 3.55f, 4.2f }, 0.26f, 8);
		b.tint = kIron;
		b.turned({ x - 0.35f, 0.0f, 13.5f }, { x + 0.35f, 0.0f, 13.5f }, { { 0.0f, 0.52f }, { 1.0f, 0.52f } }, 10);
		b.tint = paint;
	}
	for (int i = 0; i < 2; ++i) // two swings, one flying out to each side
	{
		const float x = i ? 3.05f : -3.35f, way = i ? -1.0f : 1.0f;
		b.on(i ? "SWINGR" : "SWINGL", i ? "SWING01" : "SWING");
		b.tint = chain;
		for (float s : { -1.0f, 1.0f })
		{
			b.rod({ x + s * 1.75f, 0.0f, 13.4f }, { x + s * 1.55f, way * 3.3f, 0.95f }, 0.13f, 5);
			b.turned({ x + s * 1.75f - 0.15f, 0.0f, 13.5f }, { x + s * 1.75f + 0.15f, 0.0f, 13.5f }, { { 0.0f, 0.46f }, { 1.0f, 0.46f } }, 8);
		}
		b.tint = seat;
		const V3 along = unit(V3{ 0.0f, way * 3.3f, -12.5f }), out = unit(cross(kFore, along));
		b.plaque(V3{ x, way * 3.35f, 0.8f }, kFore, out.y > 0.0f ? out : out * -1.0f, 3.5f, 1.15f, 0.22f, 0.07f);
		b.plaque(V3{ x, way * 3.35f, 0.8f }, kFore, out.y > 0.0f ? out * -1.0f : out, 3.5f, 1.15f, 0.1f, 0.05f);
	}
}
void playground(Builder &b)
{
	begin(b);
	b.metre = 0.2f;
	const bool hit = b.wear != Whole; // bars gone, the slide fallen on one side, a swing hanging by one chain
	const Tint bars = { 0.53f, 0.35f, 0.21f, 0.55f, 0.1f }, olive = { 0.45f, 0.44f, 0.33f, 0.6f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.25f }, tin = { 0.66f, 0.60f, 0.56f, 0.3f, 0.4f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.22f }, deck = { 0.76f, 0.60f, 0.46f, 0.75f, 0.0f, Marking, 0.56f, 0.33f, 0.18f };
	// Bars to climb on, three by three by three.
	const V3 o = { 8.8f, 12.8f, 0.0f }, u = { 8.9f, -5.8f, 0.0f }, v = { 6.1f, 8.6f, 0.0f };
	const float turn = std::atan2(u.y, u.x) * 57.29578f, lu = std::sqrt(dot(u, u)), lv = std::sqrt(dot(v, v)), high = 9.3f;
	b.aim(o, 0.0f, turn);
	b.tint = bars;
	auto lots = [&](bool alongX, bool alongY) {
		b.stamps.clear();
		for (int i = 0; i < 4; ++i)
			for (int k = 0; k < 4; ++k)
				if (!hit || (alongX || alongY ? k < 2 || (k == 2 && i > 1) : i + k > 1))
					b.stamps.push_back({ b.part, b.turnedTo(alongX ? V3{ 0.0f, lv * static_cast<float>(i) / 3.0f, high * static_cast<float>(k) / 3.0f } : alongY ? V3{ lu * static_cast<float>(i) / 3.0f, 0.0f, high * static_cast<float>(k) / 3.0f } : V3{ lu * static_cast<float>(i) / 3.0f, lv * static_cast<float>(k) / 3.0f, 0.0f }) });
	};
	lots(true, false);
	b.rod({ -0.3f, 0.0f, 0.25f }, { lu + 0.3f, 0.0f, 0.25f }, 0.27f, 6);
	lots(false, true);
	b.rod({ 0.0f, -0.3f, 0.25f }, { 0.0f, lv + 0.3f, 0.25f }, 0.27f, 6);
	lots(false, false);
	b.rod({ 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, high + 0.4f }, 0.3f, 6);
	b.level();
	// The slide: up the ladder, over the top, down the tin.
	b.use(bars);
	const V3 l0 = { 24.9f, -1.2f, 0.0f }, r0 = { 24.2f, -4.5f, 0.0f }, back = { -1.2f, 0.25f, 11.6f };
	for (V3 p : { l0, r0 })
		b.turned(p, p + back + unit(back) * 2.0f, { { 0.0f, 0.26f }, { 1.0f, 0.24f } }, 8);
	b.stamps.clear();
	for (int i = 1; i < 8; ++i)
		b.stamps.push_back({ b.part, back * (static_cast<float>(i) / 8.0f) });
	b.rod(l0, r0, 0.2f, 6);
	b.use(tin);
	const V3 topL = { 23.5f, -1.5f, 11.4f }, topR = { 22.9f, -4.7f, hit ? 7.6f : 11.4f }, footL = { 9.3f, -5.0f, 1.7f }, footR = { 8.7f, -8.2f, 1.7f }, endL = { 7.7f, -5.4f, 1.2f }, endR = { 7.1f, -8.6f, 1.2f }, thin = { 0.0f, 0.0f, 0.3f };
	const V3 edge = { 0.0f, 0.0f, 1.0f };
	const Ring rl[3] = { { topL, topR, topR + thin, topL + thin }, { footL, footR, footR + thin, footL + thin }, { endL, endR, endR + thin, endL + thin } };
	b.block({ rl[0], rl[1], rl[2] });
	b.tint = bars; // its sides, what carries it
	for (int side = 0; side < 2; ++side)
	{
		strut(b, (side ? topR : topL) + edge * 0.45f, (side ? footR : footL) + edge * 0.45f, 0.24f, 1.0f);
		strut(b, (side ? footR : footL) + edge * 0.45f, (side ? endR : endL) + edge * 0.35f, 0.24f, 0.8f);
		const V3 m = ((side ? topR : topL) + (side ? footR : footL)) * 0.5f;
		b.rod({ m.x, m.y, 0.0f }, m, 0.22f, 6);
		const V3 t = side ? topR : topL;
		b.rod(t + V3{ 1.1f, 0.2f, 2.3f }, t + V3{ -1.6f, -0.4f, 0.2f }, 0.18f, 6);
	}
	// Swings on a frame of olive tube.
	const V3 a = { -2.6f, 13.0f, 13.7f }, e = { -19.1f, 8.8f, 13.7f };
	b.use(olive);
	b.rod(a, e, 0.36f, 8);
	for (const auto &[top, foot] : { std::pair{ a, V3{ -3.4f, 17.7f, 0.0f } }, std::pair{ a, V3{ -0.7f, 7.5f, 0.0f } }, std::pair{ e, V3{ -18.5f, 13.8f, 0.0f } }, std::pair{ e, V3{ -15.7f, 3.5f, 0.0f } } })
		b.turned(foot, top, { { 0.0f, 0.42f }, { 0.02f, 0.42f }, { 0.025f, 0.32f }, { 1.0f, 0.32f } }, 8);
	const V3 way = unit(e - a), across = { -way.y, way.x, 0.0f };
	for (float t : { 0.24f, 0.70f })
	{
		const V3 m = a + (e - a) * t;
		b.tint = kIron;
		for (float s : { -1.0f, 1.0f })
			b.rod(m + way * (s * 1.1f), m + way * (s * 1.1f) - kUp * 10.3f, 0.09f, 4);
		b.tint = kPlank;
		const bool loose = hit && t > 0.5f;
		const V3 seat = m - kUp * (loose ? 11.5f : 10.6f), along = loose ? unit(way - kUp * 1.6f) : way;
		b.plaque(seat, along, across, 2.9f, 1.3f, 0.3f, 0.06f);
		b.plaque(seat, along * -1.0f, across, 2.9f, 1.3f, 0.05f, 0.02f);
	}
	// The roundabout: a deck with six sides, bars from the middle down to its corners.
	const V3 c = { -5.3f, -9.8f, 0.0f };
	b.tint = kIron;
	b.turned(c, c + kUp * 0.9f, { { 0.0f, 1.5f }, { 1.0f, 1.5f } }, 10);
	b.tint = deck;
	b.plate(round(c.x, c.y, 6.9f, 6, 10.0f), 0.8f, 1.25f, 0.12f);
	b.tint = kIron;
	b.turned(c + kUp * 1.2f, c + kUp * 4.0f, { { 0.0f, 0.55f }, { 0.1f, 0.4f }, { 0.9f, 0.4f }, { 1.0f, 0.6f } }, 8);
	for (int i = 0; i < 6; ++i)
	{
		const float q = (10.0f + 60.0f * static_cast<float>(i)) * 0.0174533f;
		const V3 d = { std::cos(q), std::sin(q), 0.0f };
		b.tint = kGunmetal;
		b.hidden = hit && i != 1 && i != 4;
		b.rod(c + kUp * 3.7f, c + d * 4.4f + kUp * 3.4f, 0.26f, 6);
		b.rod(c + d * 4.3f + kUp * 3.45f, c + d * 6.3f + kUp * 1.2f, 0.26f, 6);
		b.hidden = false;
		b.tint = { deck.r * 0.6f, deck.g * 0.6f, deck.b * 0.6f, 0.8f, 0.0f, Smooth };
		strut(b, c + d * 0.6f + kUp * 1.27f, c + d * 6.7f + kUp * 1.27f, 0.2f, 0.08f);
	}
}

// ---- rocks --------------------------------------------------------------------------------------

// A boulder: a block with pieces struck off it all round, always the same ones for the same seed.
// It stands at m, so far from its middle to its sides, so high, turned to the left. full: 0 a
// spike, 0.5 a dome, 1 nearly a block.
struct Rock { V3 m; float rx, ry, h, turn, full; };
void rock(Builder &b, const Rock &r, int seed, int cuts, Tint stone)
{
	std::vector<Ring> faces;
	const V3 c[8] = { { -1.3f, -1.3f, 0.0f }, { 1.3f, -1.3f, 0.0f }, { 1.3f, 1.3f, 0.0f }, { -1.3f, 1.3f, 0.0f }, { -1.3f, -1.3f, 1.3f }, { 1.3f, -1.3f, 1.3f }, { 1.3f, 1.3f, 1.3f }, { -1.3f, 1.3f, 1.3f } };
	for (const auto &q : { std::array{ 4, 5, 6, 7 }, std::array{ 0, 1, 5, 4 }, std::array{ 1, 2, 6, 5 }, std::array{ 2, 3, 7, 6 }, std::array{ 3, 0, 4, 7 }, std::array{ 3, 2, 1, 0 } })
		faces.push_back({ c[q[0]], c[q[1]], c[q[2]], c[q[3]] });
	// Each cut touches a body between a cone and a cube, or goes a little into it.
	const float power = r.full < 0.5f ? 1.05f + 1.9f * r.full : 2.0f + 11.0f * (r.full - 0.5f), dual = power / (power - 1.0f);
	for (int i = 0; i < cuts; ++i)
	{
		const float round = 2.3999632f * static_cast<float>(i) + 1.1f * (chance(seed, i * 3) - 0.5f) + 6.28f * chance(seed, 77);
		const float steep = 0.03f + 0.95f * (static_cast<float>(i) + chance(seed, i * 3 + 1)) / static_cast<float>(cuts), flat = std::sqrt(1.0f - steep * steep);
		const V3 n = { std::cos(round) * flat, std::sin(round) * flat, steep };
		const float d = std::pow(std::pow(std::fabs(n.x), dual) + std::pow(std::fabs(n.y), dual) + std::pow(n.z, dual), 1.0f / dual) * (1.0f - (0.04f + 0.11f * r.full) * chance(seed, i * 3 + 2));
		std::vector<Ring> left;
		Ring rim;
		for (const Ring &f : faces)
		{
			Ring kept;
			for (size_t k = 0; k < f.size(); ++k)
			{
				const V3 p = f[k], q = f[(k + 1) % f.size()];
				const float a = dot(n, p) - d, e = dot(n, q) - d;
				if (a <= 0.0f)
					kept.push_back(p);
				if ((a < 0.0f && e > 0.0f) || (a > 0.0f && e < 0.0f))
				{
					const V3 m = p + (q - p) * (a / (a - e));
					kept.push_back(m);
					rim.push_back(m);
				}
			}
			if (kept.size() > 2)
				left.push_back(kept);
		}
		if (rim.size() > 5) // each corner comes twice
		{
			V3 mid = { 0.0f, 0.0f, 0.0f };
			for (V3 p : rim)
				mid = mid + p * (1.0f / static_cast<float>(rim.size()));
			const V3 u = unit(cross(std::fabs(n.z) > 0.9f ? kFore : kUp, n)), v = cross(n, u);
			std::sort(rim.begin(), rim.end(), [&](V3 p, V3 q) { return std::atan2(dot(p - mid, v), dot(p - mid, u)) < std::atan2(dot(q - mid, v), dot(q - mid, u)); });
			left.push_back(rim);
		}
		faces = left;
	}
	// It leans a little; then to its size.
	const float leanX = 0.3f * (chance(seed, 90) - 0.5f), leanY = 0.3f * (chance(seed, 91) - 0.5f);
	V3 lo = { 9.0f, 9.0f, 0.0f }, hi = { -9.0f, -9.0f, 0.0f };
	for (Ring &f : faces)
		for (V3 &p : f)
		{
			p = { p.x + leanX * p.z, p.y + leanY * p.z, p.z };
			lo = { std::min(lo.x, p.x), std::min(lo.y, p.y), 0.0f };
			hi = { std::max(hi.x, p.x), std::max(hi.y, p.y), std::max(hi.z, p.z) };
		}
	const float a = r.turn * 0.0174533f, cs = std::cos(a), sn = std::sin(a);
	auto put = [&](V3 p) { const float x = ((p.x - lo.x) / (hi.x - lo.x) * 2.0f - 1.0f) * r.rx, y = ((p.y - lo.y) / (hi.y - lo.y) * 2.0f - 1.0f) * r.ry; return V3{ r.m.x + x * cs - y * sn, r.m.y + x * sn + y * cs, r.m.z + p.z / hi.z * r.h }; };
	const float tone = 0.9f + 0.2f * chance(seed, 60);
	stone.r *= tone; stone.g *= tone; stone.b *= tone;
	for (const Ring &f : faces)
	{
		Ring at;
		bool ground = true;
		for (V3 p : f)
		{
			const V3 q = put(p);
			ground = ground && p.z < 0.001f;
			if (at.empty() || (dot(q - at.back(), q - at.back()) > 0.0025f && dot(q - at.front(), q - at.front()) > 0.0025f))
				at.push_back(q);
		}
		if (ground || at.size() < 3)
			continue;
		const float k = 0.5f * (1.0f - std::clamp(unit(cross(at[1] - at[0], at[2] - at[0])).z, 0.0f, 1.0f)); // darker down its sides
		b.tint = stone;
		b.tint.r += (stone.r2 * 0.75f - stone.r) * k; b.tint.g += (stone.g2 * 0.75f - stone.g) * k; b.tint.b += (stone.b2 * 0.75f - stone.b) * k;
		++b.shape;
		b.face(at);
	}
}
void rocks(Builder &b, std::initializer_list<Rock> all, int seed, int cuts, Tint stone)
{
	b.metre = 0.11f;
	b.on("BODY");
	for (const Rock &r : all)
		rock(b, r, ++seed, cuts, stone);
}
const Tint kMossy = { 0.58f, 0.54f, 0.46f, 0.95f, 0.0f, Earth, 0.43f, 0.41f, 0.29f, 0.022f }, kCliff = { 0.55f, 0.515f, 0.43f, 0.95f, 0.0f, Earth, 0.41f, 0.39f, 0.27f, 0.03f }, kPaleRock = { 0.98f, 0.90f, 0.75f, 0.95f, 0.0f, Earth, 0.76f, 0.58f, 0.39f, 0.012f }, kLichen = { 0.60f, 0.555f, 0.40f, 0.95f, 0.0f, Earth, 0.42f, 0.39f, 0.26f, 0.018f };

const Tint kGreyRock = { 0.58f, 0.57f, 0.50f, 0.95f, 0.0f, Earth, 0.47f, 0.47f, 0.395f, 0.05f }, kGreenRock = { 0.64f, 0.635f, 0.59f, 0.95f, 0.0f, Earth, 0.475f, 0.52f, 0.385f, 0.055f }, kOchreRock = { 0.60f, 0.52f, 0.36f, 0.95f, 0.0f, Earth, 0.47f, 0.395f, 0.26f, 0.05f };
void rocksGrey2(Builder &b)
{
	rocks(b, { { { 14.6f, 5.5f, 0.0f }, 2.2f, 2.2f, 2.6f, 10.0f, 0.30f }, { { 11.0f, -2.8f, 0.0f }, 3.4f, 3.5f, 4.2f, -20.0f, 0.45f }, { { 4.0f, -3.6f, 0.0f }, 4.9f, 3.9f, 4.6f, 25.0f, 0.40f }, { { -3.1f, -6.9f, 0.0f }, 5.6f, 5.0f, 6.0f, -30.0f, 0.45f }, { { -6.6f, -1.6f, 0.0f }, 4.7f, 3.0f, 4.0f, 20.0f, 0.35f }, { { -12.4f, 0.8f, 0.0f }, 3.1f, 3.7f, 4.3f, 0.0f, 0.50f } }, 2100, 18, kGreyRock);
}
void rocksGrey3(Builder &b)
{
	rocks(b, { { { 6.1f, 4.2f, 0.0f }, 3.3f, 2.4f, 3.6f, 15.0f, 0.30f }, { { -1.6f, 4.2f, 0.0f }, 3.8f, 3.8f, 4.3f, 40.0f, 0.45f }, { { -1.4f, -1.8f, 0.0f }, 4.8f, 3.1f, 4.6f, 25.0f, 0.40f }, { { -9.5f, -0.3f, 0.0f }, 3.9f, 3.0f, 4.1f, 20.0f, 0.35f }, { { -14.3f, 2.5f, 0.0f }, 3.3f, 3.7f, 4.5f, 0.0f, 0.50f }, { { -20.1f, -3.1f, 0.0f }, 5.3f, 5.2f, 6.0f, 30.0f, 0.45f }, { { -27.0f, -3.5f, 0.0f }, 2.1f, 2.2f, 2.7f, 0.0f, 0.40f } }, 2200, 18, kGreyRock);
}
void rocksGreen5(Builder &b)
{
	rocks(b, { { { 8.8f, -2.5f, 0.0f }, 6.3f, 5.4f, 6.6f, 0.0f, 0.60f }, { { 1.6f, -2.4f, 0.0f }, 5.4f, 5.2f, 5.4f, 10.0f, 0.65f }, { { -5.5f, 4.0f, 0.0f }, 6.2f, 5.0f, 5.6f, -15.0f, 0.60f }, { { -6.2f, -4.4f, 0.0f }, 6.3f, 4.4f, 6.2f, 0.0f, 0.55f }, { { -14.1f, -12.9f, 0.0f }, 2.8f, 2.2f, 2.7f, 0.0f, 0.45f } }, 2300, 20, kGreenRock);
}
void rocksGreen6(Builder &b)
{
	rocks(b, { { { 7.6f, 3.0f, 0.0f }, 3.4f, 4.1f, 4.4f, 0.0f, 0.55f }, { { 0.6f, 4.9f, 0.0f }, 4.2f, 6.6f, 5.3f, 0.0f, 0.65f }, { { 0.6f, -2.0f, 0.0f }, 3.9f, 3.2f, 4.0f, 0.0f, 0.55f }, { { -7.5f, 3.7f, 0.0f }, 4.3f, 3.6f, 4.6f, 15.0f, 0.45f } }, 2400, 20, kGreenRock);
}
void rocksGreen7(Builder &b)
{
	rocks(b, { { { 9.9f, 7.5f, 0.0f }, 4.2f, 2.9f, 4.2f, 0.0f, 0.50f }, { { 2.6f, 6.5f, 0.0f }, 5.0f, 4.1f, 5.6f, -15.0f, 0.60f }, { { 0.9f, -0.6f, 0.0f }, 4.3f, 5.5f, 5.2f, 10.0f, 0.65f }, { { 6.8f, -4.1f, 0.0f }, 3.6f, 2.9f, 4.1f, -35.0f, 0.50f }, { { 5.2f, -7.7f, 0.0f }, 3.8f, 2.6f, 4.7f, -20.0f, 0.45f }, { { -4.2f, -3.9f, 0.0f }, 3.9f, 2.7f, 3.7f, 15.0f, 0.40f } }, 2500, 20, kGreenRock);
}
void rocksOchre(Builder &b)
{
	rocks(b, { { { -0.3f, 0.0f, -1.4f }, 7.4f, 7.5f, 10.7f, 5.0f, 0.85f }, { { -4.4f, 14.7f, -1.4f }, 3.6f, 3.6f, 5.6f, 40.0f, 0.75f }, { { -15.0f, -9.7f, -1.4f }, 5.7f, 5.4f, 8.6f, 42.0f, 0.80f } }, 2600, 18, kOchreRock);
}
void rocksField02(Builder &b)
{
	rocks(b, { { { -14.8f, -0.2f, 0.0f }, 13.0f, 5.5f, 7.9f, 63.0f, 0.55f }, { { 22.4f, -3.6f, 0.0f }, 7.3f, 4.1f, 5.6f, 1.0f, 0.55f }, { { 4.2f, -8.6f, 0.0f }, 6.0f, 4.3f, 5.0f, -1.0f, 0.55f }, { { -26.3f, 15.8f, 0.0f }, 6.4f, 4.0f, 4.8f, 19.0f, 0.55f }, { { 3.8f, -21.2f, 0.0f }, 4.9f, 4.6f, 4.4f, 66.0f, 0.55f }, { { 12.5f, 2.7f, 0.0f }, 4.6f, 3.8f, 4.0f, -32.0f, 0.55f }, { { 19.6f, 9.4f, 0.0f }, 4.2f, 3.9f, 3.8f, -76.0f, 0.55f }, { { 9.4f, 13.1f, 0.0f }, 4.3f, 3.0f, 3.4f, -74.0f, 0.55f }, { { 14.9f, -11.5f, 0.0f }, 3.9f, 2.9f, 3.0f, -54.0f, 0.55f }, { { -22.1f, 10.1f, 0.0f }, 3.1f, 2.5f, 2.6f, -12.0f, 0.55f }, { { -8.3f, -6.3f, 0.0f }, 2.9f, 2.4f, 2.4f, -58.0f, 0.55f }, { { 5.0f, 7.0f, 0.0f }, 2.9f, 2.4f, 2.4f, -49.0f, 0.55f }, { { 35.7f, -4.3f, 0.0f }, 2.9f, 2.4f, 2.4f, 3.0f, 0.55f }, { { -12.2f, -7.5f, 0.0f }, 1.7f, 1.4f, 1.4f, 4.0f, 0.55f }, { { -9.0f, -1.6f, 0.0f }, 1.5f, 1.4f, 1.3f, -28.0f, 0.55f } }, 200, 18, kMossy);
}
void rocksField14(Builder &b)
{
	rocks(b, { { { -27.6f, 22.3f, 0.0f }, 18.6f, 9.0f, 13.7f, -53.0f, 0.55f }, { { 43.4f, -9.2f, 0.0f }, 12.9f, 8.9f, 10.8f, -50.0f, 0.55f }, { { -24.2f, -6.0f, 0.0f }, 14.4f, 7.8f, 10.4f, -55.0f, 0.55f }, { { -2.3f, -6.7f, 0.0f }, 12.0f, 8.5f, 9.8f, -1.0f, 0.55f }, { { -52.5f, 31.7f, 0.0f }, 12.7f, 7.9f, 9.4f, 19.0f, 0.55f }, { { 53.0f, -30.5f, 0.0f }, 9.9f, 9.1f, 8.8f, 66.0f, 0.55f }, { { 25.0f, 5.5f, 0.0f }, 9.2f, 7.6f, 8.0f, -32.0f, 0.55f }, { { 60.7f, 0.4f, 0.0f }, 8.4f, 7.7f, 7.6f, 48.0f, 0.55f }, { { 29.9f, -22.8f, 0.0f }, 7.8f, 5.7f, 6.0f, -54.0f, 0.55f }, { { -44.0f, 20.2f, 0.0f }, 6.3f, 4.9f, 5.2f, -12.0f, 0.55f }, { { -20.5f, -27.9f, 0.0f }, 5.8f, 4.9f, 4.8f, -58.0f, 0.55f }, { { 10.0f, 14.1f, 0.0f }, 5.8f, 4.9f, 4.8f, -49.0f, 0.55f }, { { 71.4f, -8.6f, 0.0f }, 5.9f, 4.8f, 4.8f, 3.0f, 0.55f }, { { -12.2f, -19.3f, 0.0f }, 3.5f, 2.8f, 2.8f, 2.0f, 0.55f }, { { -11.6f, 5.9f, 0.0f }, 3.1f, 2.7f, 2.6f, -27.0f, 0.55f } }, 200, 18, kMossy);
}
void rocksField16(Builder &b)
{
	rocks(b, { { { -9.5f, -8.0f, 0.0f }, 19.0f, 11.5f, 12.5f, 14.0f, 0.55f }, { { 9.5f, 1.5f, 0.0f }, 11.0f, 8.6f, 9.6f, -30.0f, 0.55f }, { { -13.0f, 6.5f, 0.0f }, 9.5f, 6.6f, 7.6f, 20.0f, 0.55f }, { { -35.3f, 4.0f, 0.0f }, 17.7f, 10.5f, 11.4f, 12.0f, 0.55f }, { { 45.1f, -8.0f, 0.0f }, 12.0f, 8.6f, 9.6f, -18.0f, 0.55f }, { { -9.7f, 29.8f, 0.0f }, 11.0f, 6.9f, 8.0f, 17.0f, 0.55f }, { { 10.1f, -30.1f, 0.0f }, 8.5f, 7.7f, 7.8f, 31.0f, 0.55f }, { { 25.4f, 3.9f, 0.0f }, 8.5f, 7.7f, 7.8f, -25.0f, 0.55f }, { { -14.6f, -39.8f, 0.0f }, 5.9f, 4.8f, 5.0f, -14.0f, 0.55f }, { { 16.7f, 31.7f, 0.0f }, 5.9f, 4.8f, 5.0f, -13.0f, 0.55f }, { { 25.9f, -19.1f, 0.0f }, 5.8f, 4.9f, 5.0f, -68.0f, 0.55f } }, 300, 18, kMossy);
}
void rocksField17(Builder &b)
{
	rocks(b, { { { 1.0f, -0.5f, 0.0f }, 13.5f, 7.8f, 6.6f, 17.0f, 0.6f }, { { 10.5f, 8.0f, 0.0f }, 9.4f, 6.4f, 5.4f, 22.0f, 0.6f }, { { 28.5f, -6.1f, 0.0f }, 12.4f, 7.4f, 6.2f, 30.0f, 0.6f }, { { -30.8f, -6.0f, 0.0f }, 8.4f, 6.0f, 5.0f, -1.0f, 0.6f }, { { 14.1f, -19.5f, 0.0f }, 7.6f, 4.9f, 4.3f, 36.0f, 0.6f }, { { -12.3f, 16.2f, 0.0f }, 5.9f, 5.4f, 4.3f, 48.0f, 0.6f }, { { -15.0f, -9.7f, 0.0f }, 6.0f, 5.3f, 4.3f, -10.0f, 0.6f }, { { 2.0f, 27.9f, 0.0f }, 4.2f, 3.4f, 2.9f, 3.0f, 0.6f }, { { -20.4f, 5.5f, 0.0f }, 4.1f, 3.4f, 2.9f, -49.0f, 0.6f }, { { -37.8f, -27.9f, 0.0f }, 4.1f, 3.4f, 2.9f, 4.0f, 0.6f } }, 400, 18, kMossy);
}
void rocksField05(Builder &b)
{
	rocks(b, { { { -27.6f, 2.2f, 0.0f }, 17.0f, 19.0f, 18.2f, 0.0f, 0.55f }, { { 62.6f, -2.8f, 0.0f }, 18.0f, 14.0f, 14.5f, 8.0f, 0.55f }, { { -3.7f, 17.5f, 0.0f }, 14.0f, 21.0f, 14.0f, -6.0f, 0.55f }, { { 23.6f, 21.5f, 0.0f }, 14.0f, 13.0f, 12.5f, 20.0f, 0.55f }, { { -50.8f, 56.8f, 0.0f }, 14.0f, 13.0f, 12.0f, 10.0f, 0.55f }, { { -54.4f, 8.4f, 0.0f }, 12.0f, 12.0f, 11.0f, 0.0f, 0.55f }, { { 21.2f, -12.2f, 0.0f }, 10.0f, 9.5f, 9.0f, 30.0f, 0.55f }, { { 13.9f, -25.0f, 0.0f }, 10.0f, 8.0f, 8.4f, 0.0f, 0.55f }, { { -9.3f, 43.0f, 0.0f }, 8.0f, 9.0f, 7.8f, 0.0f, 0.55f }, { { 5.3f, -36.3f, 0.0f }, 8.0f, 8.0f, 7.4f, 0.0f, 0.55f }, { { -8.6f, -11.0f, 0.0f }, 8.0f, 8.0f, 7.4f, 40.0f, 0.55f }, { { 37.0f, 17.0f, 0.0f }, 8.0f, 8.0f, 7.4f, 0.0f, 0.55f }, { { 78.5f, 9.6f, 0.0f }, 8.0f, 8.0f, 7.4f, 20.0f, 0.55f }, { { 78.5f, -17.7f, 0.0f }, 7.0f, 7.0f, 6.6f, 0.0f, 0.55f }, { { 61.9f, 33.2f, 0.0f }, 6.0f, 7.8f, 6.4f, 0.0f, 0.55f }, { { 98.0f, 45.0f, 0.0f }, 6.0f, 5.0f, 5.2f, 0.0f, 0.55f }, { { 35.3f, -27.6f, 0.0f }, 5.0f, 5.8f, 5.2f, 0.0f, 0.55f }, { { 21.7f, -37.5f, 0.0f }, 6.0f, 5.0f, 5.2f, 0.0f, 0.55f }, { { 1.7f, 61.2f, 0.0f }, 6.0f, 5.0f, 5.2f, 0.0f, 0.55f } }, 500, 18, kMossy);
}
void rocksField07(Builder &b)
{
	rocks(b, { { { 18.6f, 19.0f, 0.0f }, 17.5f, 14.0f, 9.5f, 0.0f, 0.55f }, { { -37.9f, 3.4f, 0.0f }, 12.0f, 8.7f, 7.6f, 0.0f, 0.55f }, { { 6.5f, 1.7f, 0.0f }, 10.0f, 8.5f, 7.4f, 0.0f, 0.55f }, { { -7.2f, 14.9f, 0.0f }, 9.0f, 9.0f, 7.0f, 0.0f, 0.55f }, { { -11.2f, 34.6f, 0.0f }, 8.0f, 8.0f, 6.4f, 0.0f, 0.55f }, { { 48.4f, 8.3f, 0.0f }, 8.0f, 7.5f, 6.4f, 20.0f, 0.55f }, { { 38.0f, -0.7f, 0.0f }, 8.0f, 7.5f, 6.2f, 0.0f, 0.55f }, { { 22.6f, -20.4f, 0.0f }, 7.0f, 9.0f, 6.0f, 0.0f, 0.55f }, { { 29.1f, -14.2f, 0.0f }, 6.0f, 7.0f, 5.6f, 0.0f, 0.55f }, { { 39.6f, -40.1f, 0.0f }, 5.8f, 7.7f, 5.4f, 0.0f, 0.55f }, { { -22.9f, 19.8f, 0.0f }, 5.5f, 5.5f, 4.6f, 0.0f, 0.55f }, { { 18.6f, 41.5f, 0.0f }, 5.0f, 5.5f, 4.4f, 0.0f, 0.55f }, { { 4.9f, -13.0f, 0.0f }, 5.0f, 5.7f, 4.4f, 0.0f, 0.55f }, { { -36.6f, -61.5f, 0.0f }, 5.0f, 5.8f, 4.4f, 0.0f, 0.55f } }, 600, 18, kMossy);
}
void rocksField08(Builder &b)
{
	rocks(b, { { { 33.0f, -17.0f, 0.0f }, 17.5f, 16.0f, 28.2f, 10.0f, 0.75f }, { { 31.0f, 7.0f, 0.0f }, 15.0f, 15.0f, 23.0f, 25.0f, 0.75f }, { { 48.0f, 18.6f, 0.0f }, 11.0f, 11.0f, 13.0f, 0.0f, 0.6f }, { { 21.0f, 31.0f, 0.0f }, 12.0f, 17.0f, 11.0f, -25.0f, 0.8f }, { { 10.0f, -20.0f, 0.0f }, 15.5f, 18.0f, 11.5f, 15.0f, 0.8f }, { { 2.0f, -39.0f, 0.0f }, 7.0f, 8.0f, 7.5f, 0.0f, 0.4f }, { { 4.0f, 9.2f, 0.0f }, 6.5f, 6.0f, 5.4f, 0.0f, 0.5f }, { { -1.6f, 17.8f, 0.0f }, 5.0f, 4.5f, 4.2f, 0.0f, 0.5f }, { { 45.4f, -28.5f, 0.0f }, 4.5f, 4.0f, 4.0f, 0.0f, 0.5f } }, 700, 30, kCliff);
}
// The great one with slabs lying on its back.
void rocksField03(Builder &b)
{
	rocks(b, { { { 4.0f, -6.0f, 0.0f }, 29.0f, 34.0f, 20.5f, 8.0f, 0.95f }, { { 27.0f, -32.0f, 0.0f }, 17.0f, 20.0f, 17.5f, -10.0f, 0.8f }, { { -41.0f, 45.4f, 0.0f }, 11.4f, 10.9f, 6.0f, 0.0f, 0.75f } }, 800, 30, kCliff);
	Tint slab = kCliff;
	slab.r *= 1.08f; slab.g *= 1.08f; slab.b *= 1.08f;
	b.fit = [](V3 p) { return V3{ p.x, p.y, p.z + 0.05f * p.y - 0.10f * p.x }; };
	rock(b, { { 7.0f, 21.0f, 17.6f }, 17.0f, 35.0f, 6.2f, -6.0f, 0.95f }, 842, 24, slab);
	b.fit = nullptr;
	rock(b, { { 3.0f, -23.0f, 19.0f }, 11.0f, 15.0f, 11.6f, 12.0f, 0.9f }, 853, 24, slab);
}
void rocksField09(Builder &b)
{
	rocks(b, { { { -1.5f, -1.0f, 0.0f }, 17.5f, 19.0f, 66.8f, 20.0f, 0.62f }, { { -25.0f, 4.5f, 0.0f }, 12.4f, 13.0f, 52.0f, -20.0f, 0.62f }, { { 26.7f, 10.7f, 0.0f }, 12.5f, 7.5f, 46.0f, 39.0f, 0.5f }, { { 5.0f, -30.5f, 0.0f }, 9.5f, 8.0f, 40.0f, 40.0f, 0.55f }, { { -6.0f, -41.0f, 0.0f }, 9.0f, 8.0f, 33.0f, 40.0f, 0.6f }, { { 11.2f, -43.5f, 0.0f }, 6.0f, 5.5f, 26.0f, 0.0f, 0.45f }, { { -22.6f, -17.4f, 0.0f }, 8.5f, 8.0f, 16.0f, 0.0f, 0.45f } }, 900, 30, kCliff);
}
void rocksRed1(Builder &b)
{
	rocks(b, { { { 4.0f, 0.0f, 0.0f }, 5.6f, 5.0f, 6.0f, 0.0f, 0.32f }, { { 12.0f, -0.8f, 0.0f }, 3.6f, 3.0f, 3.6f, 0.0f, 0.0f }, { { 6.9f, 4.8f, 0.0f }, 4.6f, 3.2f, 4.2f, 0.0f, 0.32f }, { { 1.4f, -6.0f, 0.0f }, 3.7f, 3.1f, 3.8f, 0.0f, 0.0f }, { { -3.5f, 1.3f, 0.0f }, 4.4f, 4.4f, 4.5f, 0.0f, 0.12f }, { { -12.4f, -3.7f, 0.0f }, 3.3f, 2.4f, 3.0f, 0.0f, 0.0f } }, 1000, 15, kPaleRock);
}
void rocksRed2(Builder &b)
{
	rocks(b, { { { -2.5f, -6.8f, 0.0f }, 5.2f, 5.3f, 6.0f, 0.0f, 0.32f }, { { 14.7f, 5.4f, 0.0f }, 2.3f, 2.3f, 2.5f, 0.0f, 0.0f }, { { 11.2f, -2.8f, 0.0f }, 3.5f, 3.7f, 3.8f, 0.0f, 0.5f }, { { 4.4f, -3.7f, 0.0f }, 4.6f, 5.0f, 5.0f, 0.0f, 0.12f }, { { -6.0f, -1.2f, 0.0f }, 5.2f, 3.2f, 3.8f, 0.0f, 0.0f }, { { -11.7f, 1.1f, 0.0f }, 3.4f, 3.8f, 4.0f, 0.0f, 0.32f } }, 1100, 15, kPaleRock);
}
void rocksCluster(Builder &b)
{
	rocks(b, { { { 1.5f, 5.0f, -2.4f }, 10.6f, 9.0f, 13.9f, 20.0f, 0.7f }, { { 13.8f, -7.6f, -2.4f }, 7.3f, 7.8f, 9.8f, 0.0f, 0.65f }, { { -15.3f, -4.5f, -2.4f }, 5.8f, 5.2f, 10.8f, 0.0f, 0.5f } }, 1200, 16, kLichen);
}
void rocksCluster2(Builder &b)
{
	rocks(b, { { { 2.6f, 3.2f, -1.4f }, 11.4f, 6.7f, 8.8f, -41.0f, 0.65f }, { { -7.4f, -7.4f, -1.4f }, 6.4f, 6.2f, 8.6f, 0.0f, 0.65f }, { { -9.2f, 7.3f, -1.4f }, 3.8f, 3.6f, 5.9f, 0.0f, 0.6f } }, 1300, 16, kLichen);
}
void rocksCluster3(Builder &b)
{
	rocks(b, { { { 6.4f, -8.3f, -2.8f }, 9.2f, 9.6f, 22.0f, 0.0f, 0.95f }, { { -8.7f, -8.6f, -2.8f }, 6.7f, 6.7f, 24.6f, 0.0f, 0.25f }, { { -4.4f, 11.6f, -2.8f }, 8.6f, 6.3f, 11.8f, 37.0f, 0.55f } }, 1400, 16, kLichen);
}

// ---- the quays ----------------------------------------------------------------------------------

// Along a way of points, each with what is outwards there: a cast deck on a wall of bricks, below it
// a slope of concrete going down into the water, black with mussels at its foot; a railing above.
struct Bank { P2 at, out; };
void quay(Builder &b, const std::vector<Bank> &way, float open, float shut, const std::vector<P2> &rail, const char *dockJoint, const char *railJoint)
{
	begin(b);
	const Tint deck = { 0.64f, 0.59f, 0.52f, 0.9f, 0.0f, Concrete }, slope = { 0.25f, 0.235f, 0.215f, 0.9f, 0.0f, Concrete }, brick = { 0.22f, 0.165f, 0.16f, 0.9f, 0.0f, Brick, 0.31f, 0.30f, 0.295f }, foul = { 0.085f, 0.07f, 0.055f, 0.95f, 0.0f, Earth, 0.27f, 0.215f, 0.135f, 0.045f };
	b.on("DOCK", dockJoint);
	const size_t n = way.size();
	auto at = [&](size_t i, float d, float z, bool wall) {
		P2 p = way[i].at;
		if (wall && i == 0) { const P2 q = way[1].at; const float l = std::hypot(q.x - p.x, q.y - p.y); p = { p.x + (q.x - p.x) * open / l, p.y + (q.y - p.y) * open / l }; }
		if (wall && i + 1 == n) { const P2 q = way[n - 2].at; const float l = std::hypot(q.x - p.x, q.y - p.y); p = { p.x + (q.x - p.x) * shut / l, p.y + (q.y - p.y) * shut / l }; }
		return V3{ p.x + way[i].out.x * d, p.y + way[i].out.y * d, z };
	};
	auto strip = [&](Tint t, std::initializer_list<P2> section, bool wall, bool caps) { // d, z
		b.tint = t;
		std::vector<Ring> rings;
		for (size_t i = 0; i < n; ++i)
		{
			Ring r;
			for (P2 p : section)
				r.push_back(at(i, p.x, p.y, wall));
			rings.push_back(r);
		}
		b.block(rings, caps, caps);
	};
	strip(deck, { { -7.8f, 29.1f }, { 2.95f, 29.1f }, { 3.1f, 29.3f }, { 3.1f, 31.5f }, { 2.85f, 31.74f }, { -7.8f, 31.74f } }, false, true);
	strip(brick, { { -7.0f, 21.3f }, { 0.6f, 21.3f }, { 0.6f, 29.2f }, { -7.0f, 29.2f } }, true, true);
	strip({ 0.35f, 0.33f, 0.30f, 0.9f, 0.0f, Concrete }, { { -7.0f, 20.5f }, { 1.05f, 20.5f }, { 1.05f, 21.2f }, { 0.6f, 21.6f }, { -7.0f, 21.6f } }, true, true); // a ledge
	strip(slope, { { -7.2f, 11.0f }, { 4.25f, 11.0f }, { 0.85f, 20.6f }, { -7.0f, 20.6f } }, true, true);
	strip(foul, { { -7.4f, 0.0f }, { 8.0f, 0.0f }, { 4.35f, 11.2f }, { -7.2f, 11.2f } }, true, true);
	// Mussels in lumps, stones at the foot.
	for (size_t i = 0; i + 1 < n; ++i)
	{
		const V3 p = at(i, 0.0f, 0.0f, true), q = at(i + 1, 0.0f, 0.0f, true);
		const float l = std::sqrt(dot(q - p, q - p));
		for (int kind = 0; kind < 3; ++kind)
		{
			b.stamps.clear();
			for (int k = 0; k < static_cast<int>(l / 3.2f); ++k)
				if (k % 3 == kind)
				{
					const float t = std::clamp((static_cast<float>(k) + 0.5f + 0.6f * (chance(40 + kind, k) - 0.5f)) / (l / 3.2f), 1.7f / l, 1.0f - 1.7f / l), z = 9.5f * chance(50, k) * chance(51, k), d = 8.0f - z * 0.326f - 0.7f;
					const V3 a = at(i, d, z, true), e = at(i + 1, d, z, true);
					b.stamps.push_back({ b.part, a + (e - a) * t });
				}
			if (!b.stamps.empty())
				rock(b, { { 0.0f, 0.0f, -0.4f }, 1.7f - 0.3f * static_cast<float>(kind), 1.4f, 1.7f, 40.0f * static_cast<float>(kind), 0.6f }, 60 + kind, 9, foul);
		}
	}
	// The railing: posts with knees, two rails.
	const Aside aside(b);
	b.on("RAIL", railJoint);
	const Tint iron = { 0.075f, 0.08f, 0.09f, 0.5f, 0.3f };
	b.tint = iron;
	for (size_t i = 0; i + 1 < rail.size(); ++i)
	{
		const V3 p = { rail[i].x, rail[i].y, 31.7f }, q = { rail[i + 1].x, rail[i + 1].y, 31.7f }, d = q - p;
		const float l = std::sqrt(dot(d, d)), turn = std::atan2(d.y, d.x) * 57.29578f;
		const int bays = std::max(static_cast<int>(std::lround(l / 9.2f)), 1);
		const bool last = i + 2 == rail.size();
		b.aim(p, 0.0f, turn);
		b.box(-0.1f, l + 0.1f, -0.2f, 0.2f, 5.15f, 5.57f, 0.06f);
		b.box(0.0f, l, -0.1f, 0.1f, 2.75f, 3.05f);
		b.stamps.clear();
		for (int k = 0; k < bays + (last ? 1 : 0); ++k)
			b.stamps.push_back({ b.part, d * (static_cast<float>(k) / static_cast<float>(bays)) });
		b.box(-0.24f, 0.24f, -0.24f, 0.24f, 0.0f, 5.3f, 0.06f);
		b.box(-0.5f, 0.5f, -0.5f, 0.5f, 0.0f, 0.3f, 0.06f);
		b.stamps.clear();
		for (int k = 0; k < bays; ++k)
			b.stamps.push_back({ b.part, d * (static_cast<float>(k) / static_cast<float>(bays)) });
		const float bay = l / static_cast<float>(bays);
		b.slab({ { 0.15f, 3.9f }, { 0.35f, 3.9f }, { 1.45f, 5.0f }, { 1.45f, 5.25f }, { 0.15f, 5.25f } }, -0.11f, 0.11f);
		b.slab({ { bay - 0.35f, 3.9f }, { bay - 0.15f, 3.9f }, { bay - 0.15f, 5.25f }, { bay - 1.45f, 5.25f }, { bay - 1.45f, 5.0f } }, -0.11f, 0.11f);
		b.use(iron);
	}
	b.level();
}
void dockLong(Builder &b) { quay(b, { { { 0.0f, 48.4f }, { -1.0f, 0.0f } }, { { 0.0f, -48.4f }, { -1.0f, 0.0f } } }, 0.0f, 0.0f, { { -0.28f, 48.1f }, { -0.28f, -48.1f } }, "DOCK", "RAILING"); }
void dockShort(Builder &b) { quay(b, { { { 0.0f, 4.8f }, { -1.0f, 0.0f } }, { { 0.0f, -4.8f }, { -1.0f, 0.0f } } }, 0.0f, 0.0f, { { -0.28f, 4.5f }, { -0.28f, -4.5f } }, "DOCK", "RAILING"); }
void dockEndLeft(Builder &b) { quay(b, { { { 0.0f, 30.0f }, { -1.0f, 0.0f } }, { { 0.0f, -30.0f }, { -1.0f, 0.0f } } }, 2.6f, 0.0f, { { 7.3f, 27.9f }, { -0.28f, 27.9f }, { -0.28f, -29.7f } }, "DOCK01", "RAILING01"); }
void dockEndRight(Builder &b) { quay(b, { { { 0.0f, 30.0f }, { -1.0f, 0.0f } }, { { 0.0f, -30.0f }, { -1.0f, 0.0f } } }, 0.0f, 2.6f, { { -0.28f, 29.7f }, { -0.28f, -27.9f }, { 7.3f, -27.9f } }, "DOCK01", "RAILING01"); }
void dockCorner(Builder &b, float arm)
{
	quay(b, { { { arm, 7.7f }, { 0.0f, 1.0f } }, { { -0.2f, 7.7f }, { 0.0f, 1.0f } }, { { -7.7f, 0.2f }, { -1.0f, 0.0f } }, { { -7.7f, -arm }, { -1.0f, 0.0f } } }, 0.0f, 0.0f, { { arm - 0.3f, 7.9f }, { -0.2f, 7.9f }, { -8.0f, 0.2f }, { -8.0f, 0.3f - arm } }, "DOCK01", "RAILING01");
}
void dockCornerLong(Builder &b) { dockCorner(b, 60.2f); }
void dockCornerShort(Builder &b) { dockCorner(b, 10.2f); }
}

const std::vector<Design> &designsNeutral()
{
	static const std::vector<Design> s_designs = {
		bright(1.39f, { "zboderrick", {}, {}, {}, derrick, false, true, 4096u }),
		bright(1.0f, { "zboderrick_a1", {}, {}, {}, derrickLamps, false, true, 1024u }),
		bright(1.0f, { "zboderrick_f", {}, {}, {}, holdersFlag, false, true, 1024u }),
		bright(1.17f, { "zbartplat", {}, {}, {}, artilleryPlatform, false, true, 4096u }),
		bright(0.68f, { "cbsandbw3s", {}, {}, {}, sackWallShort, false, true, 1024u }),
		bright(0.68f, { "cbsandbw1", { "cbsandbw2" }, {}, {}, sackWallLong, false, true, 1024u }),
		bright(0.80f, { "cbsandbwx", { "cbsandbwy1" }, {}, {}, sackCorner, false, false, 512u }),
		bright(0.85f, { "cbsandbwx1", {}, {}, {}, sacksFallen1, false, false, 512u }),
		bright(0.80f, { "cbsandbwx2", {}, {}, {}, sacksFallen2, false, false, 512u }),
		bright(0.75f, { "cbsandbwx3", {}, {}, {}, sacksFallen3, false, false, 512u }),
		bright(1.28f, { "pmjnkcrate", {}, {}, {}, salvage, false, false, 1024u }),
		bright(0.68f, { "cbsandbw4c", {}, {}, {}, sackWallFalling, false, false, 1024u }),
		bright(1.0f, { "cvamblnce", {}, {}, {}, ambulance }),
		bright(1.12f, { "cvasncar1", {}, { "cvasncar1_d" }, {}, estate }),
		bright(1.51f, { "cvasncar2", {}, { "cvasncar2_d" }, {}, coupe }),
		bright(1.12f, { "cvbmw3", {}, {}, {}, luxury }),
		bright(1.12f, { "cvbmw3_d1", {}, {}, {}, luxuryFront }),
		bright(1.12f, { "cvbmw3_d2", {}, {}, {}, luxuryRear }),
		bright(1.10f, { "cvpolicecar2", { "cvpolicecar" }, {}, {}, police }),
		bright(1.10f, { "cvpolicecar_d1", {}, {}, {}, policeFront }),
		bright(1.10f, { "cvpolicecar_d", {}, {}, {}, policeFlat }),
		bright(1.10f, { "cvpolicecar_d2", {}, {}, {}, policeRear }),
		bright(2.08f, { "cvhumvee_d1", {}, {}, {}, humveeHulk }),
		bright(1.23f, { "gxmammoth_ch", {}, {}, {}, heavyHulk }),
		bright(1.21f, { "cvjunk", {}, { "cvjunk_d" }, {}, junk }),
		bright(0.78f, { "padumpst", {}, {}, {}, skip, false, true, 1024u }),
		bright(1.0f, { "pmbarrel01", {}, {}, {}, barrelOrange, false, false, 512u }),
		bright(0.91f, { "pmgaldrum", {}, {}, {}, barrelGreen, false, true, 512u }),
		bright(1.10f, { "pmcrates", {}, {}, {}, crates, false, true, 1024u }),
		bright(1.13f, { "pmcrates04", {}, {}, {}, ammunition, false, true, 512u }),
		bright(1.04f, { "pmplanter01", {}, {}, {}, planter, false, false, 512u }),
		bright(1.12f, { "pmtire", {}, {}, {}, tyreStacks, false, true, 512u }),
		bright(1.17f, { "pmwallchn2", {}, {}, {}, chainFence, false, true, 512u }),
		bright(1.50f, { "pmwallchn3", {}, {}, {}, barbedFence, false, true, 512u }),
		bright(1.21f, { "pmswing", {}, {}, {}, swingFrame, false, false, 512u }),
		bright(1.06f, { "pmplygdst", {}, {}, {}, playground, false, true, 1024u }),
		bright(1.24f, { "pmdock02", {}, {}, {}, dockLong, false, false, 2048u }),
		bright(1.24f, { "pmdock03", {}, {}, {}, dockEndLeft, false, false, 2048u }),
		bright(1.24f, { "pmdock04", {}, {}, {}, dockEndRight, false, false, 2048u }),
		bright(1.24f, { "pmdock05", {}, {}, {}, dockCornerLong, false, false, 2048u }),
		bright(1.24f, { "pmdock07", {}, {}, {}, dockShort, false, false, 1024u }),
		bright(1.24f, { "pmdock09", {}, {}, {}, dockCornerShort, false, false, 1024u }),
		bright(1.66f, { "pmrocks01b", {}, {}, {}, rocksRed1, false, false, 512u }),
		bright(1.62f, { "pmrocks02b", {}, {}, {}, rocksRed2, false, false, 512u }),
		bright(1.06f, { "pmcluster", {}, {}, {}, rocksCluster, false, false, 512u }),
		bright(0.84f, { "pmmcluster", {}, {}, {}, rocksCluster2, false, false, 512u }),
		bright(1.24f, { "pmlclusters", {}, {}, {}, rocksCluster3, false, false, 512u }),
		bright(1.20f, { "pmrocks02", {}, {}, {}, rocksGrey2, false, false, 512u }),
		bright(1.25f, { "pmrocks03", {}, {}, {}, rocksGrey3, false, false, 512u }),
		bright(1.10f, { "pmrocks05", {}, {}, {}, rocksGreen5, false, false, 512u }),
		bright(1.25f, { "pmrocks06", {}, {}, {}, rocksGreen6, false, false, 512u }),
		bright(1.20f, { "pmrocks07", {}, {}, {}, rocksGreen7, false, false, 512u }),
		bright(1.05f, { "pmboulders", {}, {}, {}, rocksOchre, false, false, 512u }),
		bright(0.93f, { "prg02", {}, {}, {}, rocksField02, false, false, 1024u }),
		bright(0.95f, { "prg03", {}, {}, {}, rocksField03, false, false, 2048u }),
		bright(1.07f, { "prg05", {}, {}, {}, rocksField05, false, false, 2048u }),
		bright(1.05f, { "prg07", {}, {}, {}, rocksField07, false, false, 1024u }),
		bright(1.09f, { "prg08", {}, {}, {}, rocksField08, false, false, 2048u }),
		bright(1.15f, { "prg09", {}, {}, {}, rocksField09, false, false, 2048u }),
		bright(0.87f, { "prg14", {}, {}, {}, rocksField14, false, false, 1024u }),
		bright(0.92f, { "prg16", {}, {}, {}, rocksField16, false, false, 1024u }),
		bright(0.88f, { "prg17", {}, {}, {}, rocksField17, false, false, 1024u }),
	};
	return s_designs;
}

}
}
}
