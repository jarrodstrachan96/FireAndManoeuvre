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

// FILE: FamModelsLoads.cpp /////////////////////////////////////////////////////////////////
// Fire & Manoeuvre: what hangs and falls: the net of supplies under the transport helicopter, the
// parachute of a crate, and the bridge the flood tears down; see FamModel.h.
/////////////////////////////////////////////////////////////////////////////////

// GeneralsX @feature Jarrod Strachan 24/12/2026 New models: what hangs and falls.
#include "FamModelKitTowns.h"

namespace GeneralsX
{
namespace Graphics
{
namespace FamModel
{
namespace
{
// Where something is on the skeleton at rest: the joint, which way its first and its third axis point.
struct Joint { V3 at, x, z; };
// A number from 0 to 1 that looks like chance and is always the same.
float chance(int i, int j, int k = 0)
{
	const float s = std::sin(12.9898f * static_cast<float>(i) + 78.233f * static_cast<float>(j) + 37.719f * static_cast<float>(k)) * 43758.547f;
	return s - std::floor(s);
}
Tint toned(Tint t, float by)
{
	t.r *= by; t.g *= by; t.b *= by;
	return t;
}

// ---- The bridge the flood tears down ----
// The skeleton at rest has it in pieces all over the river, most upside down; the film begins with them
// put together. So it is drawn standing (which is also how its skin is painted) and at the end every
// piece is laid down where its joint is at rest.

const Tint kBridgeStone = { 0.47f, 0.385f, 0.27f, 0.93f, 0.0f, Stone, 0.19f, 0.145f, 0.095f }, kBridgeBlocks = { 0.50f, 0.42f, 0.31f, 0.92f, 0.0f, Concrete }, kCutStone = { 0.60f, 0.51f, 0.385f, 0.9f, 0.0f, Smooth },
	kCoping = { 0.66f, 0.575f, 0.44f, 0.9f, 0.0f, Smooth }, kOldRoad = { 0.355f, 0.33f, 0.275f, 0.95f, 0.0f, Concrete }, kMedian = { 0.30f, 0.30f, 0.225f, 0.95f, 0.0f, Concrete }, kCore = { 0.40f, 0.335f, 0.245f, 0.95f, 0.0f, Stone, 0.22f, 0.175f, 0.12f },
	kBentIron = { 0.25f, 0.135f, 0.085f, 0.85f, 0.2f };
const float kPier[4] = { 88.4f, 29.0f, -30.4f, -89.8f }, kBay = 59.4f, kLeg = 7.2f, kSpring = -29.0f, kCrown = -12.3f, kFoot = -57.5f, kHalf = 38.6f;

// Where it breaks, from the front to the back: places across the road, and how far along it is there, at
// the road and at the underside. Both neighbours use the same, so their faces fit.
const int kAcross = 11, kDeep = 4;
const float kY[kAcross] = { -38.6f, -28.5f, -18.8f, -11.0f, -5.0f, 0.0f, 5.0f, 11.0f, 18.8f, 28.5f, 38.6f };
enum Break { FrontEnd, FrontPier, FrontCrown, MiddlePier, Slanting, BackCrown, BackEnd };
float crack(int which, int j, int k)
{
	static const float slanting[2][kAcross] = { { 8.0f, 6.5f, 8.0f, 5.5f, 7.0f, 5.5f, 1.5f, -8.0f, -15.0f, -22.5f, -30.0f }, { 7.0f, 8.0f, 6.0f, 7.0f, 6.0f, 6.5f, 3.0f, -5.0f, -10.5f, -15.0f, -19.5f } };
	const float up = static_cast<float>(k) / static_cast<float>(kDeep - 1), rough = 2.0f * chance(which, j, k) - 1.0f;
	switch (which)
	{
		case FrontEnd: return 126.4f;
		case FrontPier: return 79.0f + 0.9f * rough;
		case FrontCrown: return 59.6f + 0.8f * rough;
		case MiddlePier: return 17.5f + 12.5f * up + 1.1f * rough;
		case Slanting: return slanting[1][j] + (slanting[0][j] - slanting[1][j]) * up + 0.9f * rough;
		case BackCrown: return -61.4f + 0.7f * rough;
		default: return -128.9f;
	}
}
// Anywhere across it; up: 0 at the underside, 1 at the road.
float crackAt(int which, float y, float up)
{
	int j = 0;
	while (j + 2 < kAcross && y > kY[j + 1])
		++j;
	const float s = std::clamp((y - kY[j]) / (kY[j + 1] - kY[j]), 0.0f, 1.0f), h = std::clamp(up, 0.0f, 1.0f) * static_cast<float>(kDeep - 1);
	const int k = std::min(static_cast<int>(h), kDeep - 2);
	const float t = h - static_cast<float>(k);
	return (crack(which, j, k) * (1.0f - s) + crack(which, j + 1, k) * s) * (1.0f - t) + (crack(which, j, k + 1) * (1.0f - s) + crack(which, j + 1, k + 1) * s) * t;
}
float underside(float x)
{
	const float over = x > 0.0f ? (x - 118.1f) / 8.3f : (-119.5f - x) / 9.4f; // the ends run out over the bank
	if (over > 0.0f)
		return kCrown + 8.7f * over;
	float d = 1e9f;
	for (float p : kPier)
		d = std::min(d, std::fabs(x - p));
	const float t = 1.0f - std::clamp((d - kLeg) / (kBay * 0.5f - kLeg), 0.0f, 1.0f);
	return kSpring + (kCrown - kSpring) * std::sqrt(std::max(1.0f - t * t, 0.0f));
}
// From the pier to the crown.
P2 archAt(float t)
{
	const float a = t * 1.5707963f;
	return { kLeg + (kBay * 0.5f - kLeg) * (1.0f - std::cos(a)), kSpring + (kCrown - kSpring) * std::sin(a) };
}

// A piece of the bridge over its whole width, from one break to the next.
struct Piece
{
	const char *name;
	int front, back, variant;
	int part = 0;
	bool has(float x, float y, float up) const { return x < crackAt(front, y, up) && x >= crackAt(back, y, up); }
};
enum { Front, FrontHaunch, FrontArch, MiddleArch, BackArch, Back };
using Pieces = std::vector<Piece>;

const int kSteps = 8;  // of half an arch
const float kSlab = kBay / 6.0f;

// What sticks out of a broken edge: bars that held the road together.
void bentIron(Builder &b, V3 at, float way, int seed)
{
	b.tint = kBentIron;
	const V3 a = at - kFore * (way * 2.0f), c = at + V3{ way * (0.9f + 0.8f * chance(seed, 1)), 0.0f, 0.1f }, d = c + V3{ way * (0.7f + 1.2f * chance(seed, 2)), 1.6f * chance(seed, 3) - 0.8f, -0.4f - 1.6f * chance(seed, 4) };
	b.turned(a, c, { { 0.0f, 0.2f }, { 1.0f, 0.2f } }, 3, false);
	b.turned(c, d, { { 0.0f, 0.2f }, { 1.0f, 0.15f } }, 3, false);
}
// The heart of the wall, laid bare: points in rows upwards, way: which way along x it looks.
void brokenFace(Builder &b, const std::vector<Ring> &rows, bool turned, int seed)
{
	for (size_t j = 0; j + 1 < rows.size(); ++j)
		for (size_t k = 0; k + 1 < rows[j].size(); ++k)
		{
			const int s = seed + static_cast<int>(j * 7u + k);
			b.tint = toned(chance(s, 5) > 0.62f ? kBridgeBlocks : kCore, 0.80f + 0.35f * chance(s, 6));
			const V3 p[4] = { rows[j][k], rows[j + 1u][k], rows[j + 1u][k + 1u], rows[j][k + 1u] };
			++b.shape;
			for (const Ring &r : (s & 1) ? std::vector<Ring>{ { p[0], p[1], p[2] }, { p[0], p[2], p[3] } } : std::vector<Ring>{ { p[0], p[1], p[3] }, { p[1], p[2], p[3] } })
				b.face(turned ? Ring(r.rbegin(), r.rend()) : r);
		}
}
void bodyOf(Builder &b, const Piece &piece)
{
	b.on(piece.name, piece.name);
	b.variant = piece.variant;
	auto point = [&](int which, int j, int k) {
		const float up = static_cast<float>(k) / static_cast<float>(kDeep - 1);
		return V3{ crack(which, j, k), kY[j], underside(crack(which, j, 0)) * (1.0f - up) };
	};
	std::vector<float> bends; // the places along it where the underside turns
	for (float p : kPier)
		for (float way : { -1.0f, 1.0f })
			for (int i = 0; i <= kSteps; ++i)
				bends.push_back(p + way * archAt(static_cast<float>(i) / static_cast<float>(kSteps)).x);
	std::sort(bends.begin(), bends.end());
	bends.erase(std::unique(bends.begin(), bends.end(), [](float x, float y) { return y - x < 0.3f; }), bends.end());
	// Those between two breaks, well clear of both.
	auto between = [&](const std::vector<float> &all, float from, float to) {
		std::vector<float> r;
		for (float x : all)
			if (x > from + 0.6f && x < to - 0.6f)
				r.push_back(x);
		return r;
	};
	// The walls.
	b.tint = kBridgeStone;
	for (int j : { 0, kAcross - 1 })
	{
		Ring r;
		for (int k = kDeep; k-- > 0;)
			r.push_back(point(piece.back, j, k));
		for (float x : between(bends, r.back().x, crack(piece.front, j, 0)))
			r.push_back({ x, kY[j], underside(x) });
		for (int k = 0; k < kDeep; ++k)
			r.push_back(point(piece.front, j, k));
		if (j != 0)
			std::reverse(r.begin(), r.end());
		++b.shape;
		b.face(r);
	}
	// Under the arch, and the road in slabs, some patched and worn: strips across, and where it breaks
	// a piece for every place the break turns at.
	std::vector<float> slabs;
	for (float x = 58.7f - 19.0f * kSlab; x < 126.0f; x += kSlab)
		slabs.push_back(x);
	for (bool road : { false, true })
	{
		const int up = road ? kDeep - 1 : 0;
		const std::vector<float> &lines = road ? slabs : bends;
		float inner = -1e9f, outer = 1e9f; // where it reaches from side to side
		for (int j = 0; j < kAcross; ++j)
		{
			inner = std::max(inner, crack(piece.back, j, up));
			outer = std::min(outer, crack(piece.front, j, up));
		}
		const std::vector<float> clear = between(lines, inner, outer);
		auto height = [&](float x) { return road ? 0.0f : underside(x); };
		auto tinted = [&](float x, int row) {
			b.tint = kBridgeBlocks;
			if (road)
			{
				const int n = static_cast<int>(std::lround((x + 129.4f) / kSlab));
				b.tint = toned(kOldRoad, 0.78f + 0.07f * static_cast<float>((row * 5 + (n % 6) * 3 + row * (n % 6)) % 7));
				++b.shape;
			}
		};
		auto lay = [&](float x0, float x1, float x2, float x3, float y0, float y1) { // back and front at y0, front and back at y1
			Ring r = { { x0, y0, height(x0) }, { x1, y0, height(x1) }, { x2, y1, height(x2) }, { x3, y1, height(x3) } };
			if (!road)
				std::reverse(r.begin(), r.end());
			b.face(r);
		};
		++b.shape;
		const int rows = road ? 4 : 1;
		for (size_t i = 0; i + 1 < clear.size(); ++i)
			for (int row = 0; row < rows; ++row)
			{
				const float wide = 2.0f * kHalf / static_cast<float>(rows);
				tinted((clear[i] + clear[i + 1]) * 0.5f, row);
				lay(clear[i], clear[i + 1], clear[i + 1], clear[i], -kHalf + wide * static_cast<float>(row), -kHalf + wide * static_cast<float>(row + 1));
			}
		for (int j = 0; j + 1 < kAcross; ++j)
		{
			const float b0 = crack(piece.back, j, up), b1 = crack(piece.back, j + 1, up), f0 = crack(piece.front, j, up), f1 = crack(piece.front, j + 1, up);
			std::vector<float> all = between(lines, std::max(b0, b1), std::min(f0, f1));
			const int row = std::min((kY[j] + kY[j + 1]) * 0.5f > 0.0f ? 2 + ((kY[j] + kY[j + 1]) * 0.5f > 19.3f ? 1 : 0) : ((kY[j] + kY[j + 1]) * 0.5f > -19.3f ? 1 : 0), 3);
			if (all.empty())
			{
				tinted((b0 + f0) * 0.5f, row);
				lay(b0, f0, f1, b1, kY[j], kY[j + 1]);
				continue;
			}
			tinted((b0 + all.front()) * 0.5f, row);
			lay(b0, all.front(), all.front(), b1, kY[j], kY[j + 1]);
			for (size_t i = 0; i + 1 < all.size(); ++i)
				if (clear.empty() || all[i] < clear.front() - 0.1f || all[i] >= clear.back() - 0.1f)
				{
					tinted((all[i] + all[i + 1]) * 0.5f, row);
					lay(all[i], all[i + 1], all[i + 1], all[i], kY[j], kY[j + 1]);
				}
			tinted((all.back() + f0) * 0.5f, row);
			lay(all.back(), f0, f1, all.back(), kY[j], kY[j + 1]);
		}
	}
	for (int which : { piece.front, piece.back })
	{
		if (which == FrontEnd || which == BackEnd)
			continue;
		std::vector<Ring> rows;
		for (int j = 0; j < kAcross; ++j)
		{
			Ring up;
			for (int k = 0; k < kDeep; ++k)
				up.push_back(point(which, j, k));
			rows.push_back(up);
		}
		brokenFace(b, rows, which == piece.back, which * 31);
		const float way = which == piece.front ? 1.0f : -1.0f;
		for (int i = 0; i < 3; ++i)
		{
			const float y = -29.0f + 26.5f * static_cast<float>(i) + (way > 0.0f ? 0.0f : 5.0f);
			bentIron(b, { crackAt(which, y, 0.94f), y, -1.3f }, way, which * 5 + i + (way > 0.0f ? 90 : 0));
		}
	}
	// Lines of paint, the strip in the middle between its kerbs.
	auto along = [&](float y0, float y1, Tint t, float z) {
		b.tint = t;
		++b.shape;
		const float front = piece.front == FrontEnd ? 118.1f : 1e9f, back = piece.back == BackEnd ? -119.5f : -1e9f;
		b.face({ { std::max(crackAt(piece.back, y0, 1.0f), back), y0, z }, { std::min(crackAt(piece.front, y0, 1.0f), front), y0, z }, { std::min(crackAt(piece.front, y1, 1.0f), front), y1, z }, { std::max(crackAt(piece.back, y1, 1.0f), back), y1, z } });
	};
	along(-3.0f, 0.0f, kMedian, 0.12f);
	along(0.0f, 3.0f, kMedian, 0.12f);
	for (float side : { 1.0f, -1.0f })
	{
		along(side * 3.6f - 0.35f, side * 3.6f + 0.35f, kCutStone, 0.16f);
		along(side * 5.6f - 0.45f, side * 5.6f + 0.45f, kYellowLine, 0.13f);
		along(side * 35.8f - 0.4f, side * 35.8f + 0.4f, kWhiteLine, 0.13f);
	}
	b.tint = kWhiteLine;
	for (float y : { -26.4f, -16.0f, 16.0f, 26.4f })
		for (int i = 0; i < 20; ++i)
		{
			const float x = -116.5f + kBay / 5.0f * static_cast<float>(i);
			if (piece.has(x, y, 1.0f) && piece.has(x + 6.4f, y, 1.0f))
				stripe(b, x, x + 6.4f, y - 0.4f, y + 0.4f, 0.13f);
		}
}
// Of the parapet: its wall, up to where the blocks of the coping are gone, or whole.
void parapet(Builder &b, float x0, float x1, float side, bool whole, float from = -1.0f)
{
	auto run = [&](Tint t, float in, float out, float z0, float z1) {
		const float a = side * (kHalf + in), c = side * (kHalf + out);
		b.tint = t;
		b.box(x0, x1, std::min(a, c), std::max(a, c), z0, z1);
	};
	run(kBridgeBlocks, -1.4f, 1.1f, from, whole ? 2.95f : 1.0f);
	if (whole)
		run(kCoping, -1.8f, 1.6f, 2.9f, 3.74f);
	b.tint = kBridgeStone;
	for (float x = 58.7f - 24.0f * kBay / 8.0f + 0.7f; whole && x < 126.0f; x += kBay / 8.0f)
		if (x > x0 + 0.6f && x < x1 - 0.6f)
		{
			const float in = side * (kHalf - 0.15f) - 1.8f, out = in + 3.6f, foot = std::max(from, -0.2f);
			++b.shape;
			b.face({ { x - 0.25f, in, foot }, { x + 0.25f, in, foot }, { x + 0.25f, in, 3.82f }, { x - 0.25f, in, 3.82f } });
			b.face({ { x - 0.25f, in, 3.82f }, { x + 0.25f, in, 3.82f }, { x + 0.25f, out, 3.82f }, { x - 0.25f, out, 3.82f } });
			b.face({ { x + 0.25f, out, foot }, { x - 0.25f, out, foot }, { x - 0.25f, out, 3.82f }, { x + 0.25f, out, 3.82f } });
		}
}
// What hangs on the walls all along, the same at every pier: put wherever the piece reaches.
void masonry(Builder &b, const Pieces &all)
{
	b.variant = 0;
	auto put = [&](const std::vector<float> &at, float y, float up) { // its copies; false: nowhere
		b.stamps.clear();
		for (float x : at)
			for (const Piece &p : all)
				if (p.has(x, y, up))
					b.stamps.push_back({ p.part, { x, 0.0f, 0.0f } });
		return !b.stamps.empty();
	};
	auto atPiers = [&](float off) { return std::vector<float>{ kPier[0] + off, kPier[1] + off, kPier[2] + off, kPier[3] + off }; };
	for (float side : { 1.0f, -1.0f })
	{
		const float y = side * kHalf;
		const V3 right = side > 0.0f ? kAft : kFore;
		for (float way : { 1.0f, -1.0f }) // the stones of the arch, wedge by wedge
			for (int i = 0; i < kSteps; ++i)
			{
				const float t0 = (static_cast<float>(i) + 0.04f) / static_cast<float>(kSteps), t1 = (static_cast<float>(i) + 0.96f) / static_cast<float>(kSteps);
				auto outward = [&](float t, float by) { const P2 p = archAt(t), q = archAt(std::min(t + 0.02f, 1.0f)), o = archAt(std::max(t - 0.02f, 0.0f)); const float dx = q.x - o.x, dz = q.y - o.y, l = std::sqrt(dx * dx + dz * dz); return P2{ p.x - dz / l * by, p.y + dx / l * by }; };
				const float tall = 5.0f + ((i & 1) ? 0.5f : 0.0f);
				const P2 p[4] = { archAt(t0), archAt(t1), outward(t1, tall), outward(t0, tall) }, c = { (p[0].x + p[1].x) * 0.5f, (p[0].y + p[1].y) * 0.5f };
				Line shape;
				for (P2 q : p)
					shape.push_back({ (q.x - c.x) * way * right.x, q.y - c.y });
				if (way * right.x < 0.0f)
					std::reverse(shape.begin(), shape.end());
				if (!put(atPiers(way * c.x), y, 0.1f))
					continue;
				b.tint = toned(kCutStone, 0.86f + 0.05f * static_cast<float>((i * 3) % 4));
				b.plaque({ 0.0f, y, c.y }, right, kUp, shape, 0.8f);
			}
		// A flat buttress at the pier with a shield.
		if (put(atPiers(0.0f), y, 0.5f))
		{
			b.loose = true; // (its shade would lie on the broken stumps of the piers behind it)
			b.tint = kBridgeBlocks;
			b.plaque({ 0.0f, y, (kSpring - 3.0f) * 0.5f }, right, kUp, 9.0f, -3.0f - kSpring, 0.9f, 0.2f);
			b.tint = kCutStone;
			for (int i = 0; i < 5; ++i)
				b.plaque({ (i & 1) ? 1.2f : -1.2f, y + side * 0.85f, kSpring + 2.4f + 4.2f * static_cast<float>(i) }, right, kUp, 6.0f, 3.0f, 0.3f);
			b.tint = { 0.62f, 0.42f, 0.24f, 0.8f, 0.0f, Smooth };
			b.plaque({ 0.0f, y + side * 0.88f, -9.6f }, right, kUp, { { 0.0f, -4.6f }, { 2.6f, -2.0f }, { 3.2f, 3.0f }, { 0.0f, 2.2f }, { -3.2f, 3.0f }, { -2.6f, -2.0f } }, 0.7f, 0.25f);
			b.loose = false;
		}
		std::vector<float> brackets;
		for (int i = 0; i < 56; ++i)
			brackets.push_back(116.0f - kBay / 14.0f * static_cast<float>(i));
		b.tint = kCutStone;
		if (put(brackets, y, 0.8f))
			b.plaque({ 0.0f, y, -4.2f }, right, kUp, { { -0.8f, -1.1f }, { 0.8f, -1.1f }, { 1.1f, 1.1f }, { -1.1f, 1.1f } }, 1.3f);
	}
	for (const Piece &p : all) // the cornice
	{
		b.part = p.part;
		b.use(kCutStone);
		b.variant = p.variant;
		for (float side : { 1.0f, -1.0f })
		{
			const float x0 = std::max(crackAt(p.back, side * kHalf, 0.9f), -119.5f), x1 = std::min(crackAt(p.front, side * kHalf, 0.9f), 118.1f), a = side * (kHalf - 0.2f), c = side * (kHalf + 1.7f);
			b.box(x0, x1, std::min(a, c), std::max(a, c), -3.2f, -0.8f);
		}
	}
}
// The stouter foot of a pier with its shoulder. neck: how far it stands up inside the arch it carries.
void pierFoot(Builder &b, float x, float w, float base, float neck)
{
	const std::vector<Stamp> was = b.stamps;
	const float y = kHalf + 1.6f, out = w - 0.2f;
	auto at = [&](float half, float deep, float z) { return rectAt(x - half, x + half, -deep, deep, z); };
	b.tint = kBridgeStone;
	b.block({ at(w, y, base), at(w, y, kSpring - 7.4f) }, false, false);
	b.tint = kCutStone;
	b.block({ at(w, y, kSpring - 7.6f), at(w + 0.7f, y + 0.7f, kSpring - 7.2f), at(w + 0.7f, y + 0.7f, kSpring - 5.8f), at(out, kHalf + 0.2f, kSpring - 0.6f), at(out, kHalf + 0.2f, kSpring + 0.1f) }, false, false);
	if (neck > 0.0f) // broken off, hidden while the arch stands on it
	{
		std::vector<Ring> rows;
		Ring left, right;
		for (int j = 0; j < 7; ++j)
		{
			const float a = (kHalf - 0.9f) * (static_cast<float>(j) / 3.0f - 1.0f);
			Ring over;
			for (int i = 0; i < 4; ++i)
				over.push_back({ x + (out - 0.5f) * (1.0f - 2.0f * static_cast<float>(i) / 3.0f), a, kSpring + neck * (0.35f + 0.65f * chance(j, i, static_cast<int>(neck))) });
			rows.push_back(over);
			right.push_back(over.front());
			left.push_back(over.back());
		}
		brokenFace(b, rows, false, 400);
		b.tint = kCore;
		auto skirt = [&](const Ring &top) {
			Ring r = top;
			r.push_back({ top.back().x, top.back().y, kSpring });
			r.push_back({ top.front().x, top.front().y, kSpring });
			++b.shape;
			return r;
		};
		auto turned = [&](const Ring &top) { const Ring r = skirt(top); return Ring(r.rbegin(), r.rend()); };
		b.face(turned(right));
		b.face(skirt(left));
		b.face(skirt(rows.front()));
		b.face(turned(rows.back()));
	}
	b.tint = kCutStone;
	for (float side : { 1.0f, -1.0f }) // quoins
		for (int i = 0; i < 4; ++i)
			for (float k : { -1.0f, 1.0f })
			{
				const float l = (i & 1) ? 4.6f : 3.0f;
				b.plaque({ x + k * (w - l * 0.5f), side * y, base + 3.0f + 4.4f * static_cast<float>(i) }, side > 0.0f ? kAft : kFore, kUp, l, 3.4f, 0.35f);
			}
	for (float way : { 1.0f, -1.0f }) // and lighter stones here and there on its flanks
		roughStones(b, { x + way * w, 0.0f, kSpring - 18.0f }, way > 0.0f ? kLeft : kRight, kUp, kHalf * 1.9f, 18.0f, 6, { 0.33f, 0.275f, 0.195f, 0.9f, 0.0f, Plaster }, 1.5f);
	b.stamps = was;
}
void bridgePost(Builder &b, float x, float y, float foot)
{
	b.tint = kCutStone;
	b.box(x - 2.0f, x + 2.0f, y - 2.0f, y + 2.0f, foot, 5.0f, 0.3f);
	b.box(x - 2.8f, x + 2.8f, y - 2.8f, y + 2.8f, 4.9f, 6.5f, 0.4f);
}
// An end: the road runs out over the bank, the parapet slopes down.
void bridgeEnd(Builder &b, const Piece &piece)
{
	const float way = piece.front == FrontEnd ? 1.0f : -1.0f, x0 = way > 0.0f ? 118.1f : -119.5f, x1 = way > 0.0f ? 126.4f : -128.9f;
	b.part = piece.part;
	b.variant = piece.variant;
	b.use(kYellowLine); // the round end of the strip in the middle
	auto seen = [&](Ring r, bool turn) {
		if (turn)
			std::reverse(r.begin(), r.end());
		++b.shape;
		b.face(r);
	};
	for (float k : { 1.0f, -1.0f })
		seen({ { x0, k * 5.15f, 0.13f }, { x0 + way * 4.6f, 0.0f, 0.13f }, { x0 + way * 5.6f, 0.0f, 0.13f }, { x0, k * 6.05f, 0.13f } }, way * k < 0.0f);
	b.tint = kMedian;
	seen({ { x0, -3.0f, 0.12f }, { x0 + way * 3.0f, 0.0f, 0.12f }, { x0, 3.0f, 0.12f } }, way < 0.0f);
	b.tint = kBridgeStone; // its end, towards the bank
	seen({ { x1, -kHalf, underside(x1) }, { x1, kHalf, underside(x1) }, { x1, kHalf, 0.0f }, { x1, -kHalf, 0.0f } }, way < 0.0f);
	for (float k : { 1.0f, -1.0f })
	{
		b.tint = kBridgeBlocks;
		Line low = { { x0, -3.2f }, { x1, -3.6f }, { x1, 0.4f }, { x0, 3.4f } };
		if (way < 0.0f)
			std::reverse(low.begin(), low.end());
		b.slab(low, k * (kHalf + 1.3f), k * (kHalf - 1.6f));
	}
	bridgePost(b, x0 - way * 4.4f, -kHalf - 0.2f, -8.6f);
}
// Torn out of the middle of the road, on the left: a slab with whatever hangs on it. back, front: from
// its inner to its outer edge; under: how deep it is there.
struct Torn
{
	const char *name;
	int variant;
	std::vector<float> across, back, front, under;
	float top;
};
void tornSlab(Builder &b, const Torn &t)
{
	b.on(t.name, t.name);
	b.variant = t.variant;
	const size_t n = t.across.size();
	auto rag = [&](size_t j, int k, int end) { return 1.6f * chance(static_cast<int>(j) + 3 * end, k, t.variant) - 0.8f; };
	auto point = [&](size_t j, int k, bool ahead) {
		const float up = static_cast<float>(k) / 2.0f;
		return V3{ (ahead ? t.front[j] : t.back[j]) + (ahead ? -1.0f : 1.0f) * 2.5f * (1.0f - up) + rag(j, k, ahead ? 1 : 0), t.across[j], t.top + (t.under[j] - t.top) * (1.0f - up) };
	};
	std::vector<Ring> ahead, behind, below, first, last;
	for (size_t j = 0; j < n; ++j)
	{
		Ring a, c, under;
		for (int k = 0; k < 3; ++k)
		{
			a.push_back(point(j, k, true));
			c.push_back(point(j, k, false));
		}
		const V3 p = point(j, 0, false), q = point(j, 0, true);
		for (int i = 0; i <= 4; ++i)
		{
			const float s = static_cast<float>(i) / 4.0f;
			under.push_back(p + (q - p) * s + kUp * (i > 0 && i < 4 ? 2.4f * chance(static_cast<int>(j), i, 7) - 0.4f : 0.0f));
		}
		ahead.push_back(a);
		behind.push_back(c);
		below.push_back(under);
	}
	brokenFace(b, ahead, false, 600);
	brokenFace(b, behind, true, 640);
	brokenFace(b, below, false, 680);
	for (size_t j : { size_t(0), n - 1u }) // along its sides
	{
		std::vector<Ring> rows(5);
		for (size_t i = 0; i < 5u; ++i)
		{
			const float s = static_cast<float>(i) / 4.0f;
			rows[i] = { below[j][i], point(j, 1, false) + (point(j, 1, true) - point(j, 1, false)) * s, point(j, 2, false) + (point(j, 2, true) - point(j, 2, false)) * s };
		}
		if (j == 0u || t.under[j] > -14.0f)
		{
			brokenFace(b, rows, j != 0u, 720);
			continue;
		}
		b.tint = kBridgeStone; // the wall it still has
		Ring r;
		for (size_t i = 5; i-- > 0u;)
			r.push_back(rows[i][0]);
		r.push_back(rows[0][1]);
		for (size_t i = 0; i < 5u; ++i)
			r.push_back(rows[i][2]);
		r.push_back(rows[4][1]);
		++b.shape;
		b.face(r);
	}
	for (size_t j = 0; j + 1 < n; ++j) // the road
	{
		const V3 p[4] = { point(j, 2, false), point(j, 2, true), point(j + 1u, 2, true), point(j + 1u, 2, false) };
		const int cells = 4;
		for (int i = 0; i < cells; ++i)
		{
			const float s0 = static_cast<float>(i) / cells, s1 = static_cast<float>(i + 1) / cells;
			b.tint = toned(kOldRoad, 0.78f + 0.07f * static_cast<float>((static_cast<int>(j) * 5 + i * 3) % 7));
			++b.shape;
			b.face({ p[0] + (p[1] - p[0]) * s0, p[0] + (p[1] - p[0]) * s1, p[3] + (p[2] - p[3]) * s1, p[3] + (p[2] - p[3]) * s0 });
		}
	}
	auto edge = [&](float y, bool front) {
		size_t j = 0;
		while (j + 2 < n && y > t.across[j + 1u])
			++j;
		const float s = (y - t.across[j]) / (t.across[j + 1u] - t.across[j]);
		return point(j, 2, front).x * (1.0f - s) + point(j + 1u, 2, front).x * s;
	};
	b.tint = kWhiteLine;
	stripe(b, edge(35.8f, false) + 1.0f, edge(35.8f, true) - 1.0f, 35.4f, 36.2f, t.top + 0.13f);
	for (float y : { 16.0f, 26.4f })
		for (float x = edge(y, false) + 2.0f; x + 6.4f < edge(y, true) - 1.0f; x += kBay / 5.0f)
			stripe(b, x, x + 6.4f, y - 0.4f, y + 0.4f, t.top + 0.13f);
	for (int i = 0; i < 4; ++i)
	{
		const float y = t.across.front() + 4.0f + 8.0f * static_cast<float>(i);
		bentIron(b, { edge(y, true), y, t.top - 1.4f }, 1.0f, 130 + i + t.variant);
		bentIron(b, { edge(y, false), y, t.top - 1.4f }, -1.0f, 140 + i + t.variant);
	}
}

// A piece as it is drawn, and its joint at rest: pivot is where that joint is while the bridge stands.
struct Laid { const char *part; Joint rest; V3 pivot; };
void layDown(Builder &b, const std::vector<Laid> &all)
{
	if (b.polys != nullptr) // the skin is painted as it stands
		return;
	for (const Laid &l : all)
	{
		const V3 x = unit(l.rest.x), z = unit(l.rest.z - x * dot(l.rest.z, x)), y = cross(z, x); // the joint's own: its second axis points up
		auto turned = [&](V3 p) { return x * p.x - z * p.y + y * p.z; };
		for (Part &part : b.parts)
			for (Vertex &v : part.vertices)
			{
				if (std::string_view(part.name) != l.part)
					break;
				const V3 p = l.rest.at + turned(V3{ v.position[0], v.position[1], v.position[2] } - l.pivot), n = turned({ v.normal[0], v.normal[1], v.normal[2] });
				v.position[0] = p.x; v.position[1] = p.y; v.position[2] = p.z;
				v.normal[0] = n.x; v.normal[1] = n.y; v.normal[2] = n.z;
			}
	}
}
void floodedBridge(Builder &b)
{
	begin(b);
	b.plates = 3.0f;
	Pieces all = { { "MESH13", FrontEnd, FrontPier, 1 }, { "MESH12", FrontPier, FrontCrown, 2 }, { "MESH07", FrontCrown, MiddlePier, 1 }, { "MESH06", MiddlePier, Slanting, 2 }, { "MESH01", Slanting, BackCrown, 1 }, { "BRIDGE_LEFT01", BackCrown, BackEnd, 2 } };
	for (Piece &p : all)
	{
		bodyOf(b, p);
		p.part = b.part;
	}
	masonry(b, all);
	// The parapet: whole, or only as high as where blocks that fall by themselves lie on it.
	struct Run { int piece; float side, from, to; bool whole; };
	for (const Run &r : { Run{ Front, 1.0f, 118.1f, 84.0f, true }, Run{ Front, 1.0f, 84.0f, 0.0f, false }, Run{ Front, -1.0f, 118.1f, 88.0f, true }, Run{ Front, -1.0f, 88.0f, 0.0f, false }, Run{ FrontHaunch, 1.0f, 99.0f, 0.0f, false }, Run{ FrontHaunch, -1.0f, 99.0f, 0.0f, false },
			Run{ FrontArch, 1.0f, 99.0f, 35.0f, false }, Run{ FrontArch, 1.0f, 35.0f, 0.0f, true }, Run{ FrontArch, -1.0f, 99.0f, 0.0f, false }, Run{ MiddleArch, 1.0f, 99.0f, -99.0f, true }, Run{ MiddleArch, -1.0f, 99.0f, -99.0f, false },
			Run{ BackArch, 1.0f, 99.0f, -99.0f, true }, Run{ BackArch, -1.0f, 99.0f, -99.0f, false }, Run{ Back, 1.0f, -1.0f, -119.5f, true }, Run{ Back, -1.0f, -1.0f, -114.4f, false }, Run{ Back, -1.0f, -114.4f, -119.5f, true } })
	{
		const Piece &p = all[static_cast<size_t>(r.piece)];
		b.part = p.part;
		b.variant = p.variant;
		b.use(kBridgeBlocks);
		parapet(b, std::max(r.to, crackAt(p.back, r.side * kHalf, 1.0f)), std::min(r.from, crackAt(p.front, r.side * kHalf, 1.0f)), r.side, r.whole);
	}
	struct Blocks { const char *name; float side, from, to; };
	for (const Blocks &r : { Blocks{ "MESH08", 1.0f, 55.9f, 83.4f }, Blocks{ "MESH09", 1.0f, 35.2f, 55.6f }, Blocks{ "MESH11", -1.0f, 22.5f, 55.0f }, Blocks{ "MESH05", -1.0f, -9.0f, 18.7f }, Blocks{ "MESH10", -1.0f, -43.5f, -13.0f }, Blocks{ "MESH16", -1.0f, -114.4f, -57.2f } })
	{
		b.on(r.name, r.name);
		b.variant = 3;
		parapet(b, r.from, r.to, r.side, true, 1.02f);
	}
	bridgeEnd(b, all[Front]);
	bridgeEnd(b, all[Back]);
	b.part = all[Front].part;
	b.use(kBridgeStone);
	b.variant = 1;
	pierFoot(b, kPier[0], 7.4f, kFoot, 0.0f);
	b.part = all[Back].part;
	b.use(kBridgeStone);
	b.variant = 2;
	pierFoot(b, kPier[3], 7.4f, kFoot, 0.0f);
	b.on("MESH03", "MESH03");
	b.variant = 3;
	pierFoot(b, 29.1f, 7.0f, -56.6f, 7.2f);
	b.on("MESH17", "MESH17");
	pierFoot(b, -30.9f, 7.0f, -56.6f, 11.0f);
	b.variant = 3;
	b.on("MESH04", "MESH04");
	bridgePost(b, 112.64f, kHalf + 1.4f, -10.3f);
	b.on("MESH15", "MESH15");
	bridgePost(b, -115.1f, kHalf + 1.4f, -10.3f);
	// What is torn out of the middle arch; in the standing bridge one of them hides inside.
	tornSlab(b, { "MESH02", 3, { 6.7f, 14.0f, 22.0f, 30.0f, 37.6f }, { -9.0f, -17.0f, -23.0f, -29.0f, -34.0f }, { 27.0f, 30.0f, 28.5f, 31.5f, 33.0f }, { -10.0f, -11.2f, -10.6f, -11.4f, -11.0f }, -0.7f });
	tornSlab(b, { "MESH18", 4, { 7.5f, 14.0f, 22.0f, 30.0f, 38.0f }, { 4.0f, 3.0f, 0.0f, -6.0f, -16.0f }, { 26.0f, 28.0f, 27.0f, 30.0f, 31.0f }, { -10.0f, -11.5f, -12.0f, -13.0f, -16.0f }, -0.9f });
	parapet(b, -33.0f, 31.0f, 1.0f, true);
	b.tint = kCutStone;
	b.box(-15.0f, 30.0f, kHalf - 0.2f, kHalf + 1.7f, -3.2f, -0.8f);
	b.on("OBJECT01", "OBJECT01"); // a lump of the wall's heart
	b.variant = 4;
	b.tint = kCore;
	b.block({ { { -34.0f, -7.0f, -19.0f }, { -27.5f, -8.0f, -18.0f }, { -26.8f, 7.0f, -19.5f }, { -33.0f, 8.0f, -18.5f } }, { { -34.6f, -7.6f, -13.0f }, { -27.0f, -6.6f, -14.0f }, { -26.4f, 8.0f, -12.5f }, { -33.6f, 6.4f, -14.0f } }, { { -32.0f, -5.0f, -9.6f }, { -29.0f, -4.6f, -10.0f }, { -28.0f, 4.0f, -9.4f }, { -32.0f, 4.0f, -10.0f } } });
	b.on("BOX01", "BOX01"); // a chip, on the joint a whole arch turns about
	b.block({ { { -1.0f, -1.0f, -1.0f }, { 1.0f, -0.8f, -0.8f }, { 0.8f, 1.0f, -1.0f }, { -0.8f, 0.9f, -0.9f } }, { { -0.7f, -0.6f, 0.8f }, { 0.5f, -0.7f, 1.0f }, { 0.6f, 0.6f, 0.7f }, { -0.6f, 0.4f, 0.9f } } });
	b.variant = 0;

	const Joint arch = { { 35.06f, -91.47f, -18.50f }, { 0.91f, -0.41f, 0.13f }, { 0.42f, 0.88f, -0.19f } }, haunch = { { 80.29f, -187.26f, -30.62f }, { -0.35f, -0.02f, -0.94f }, { 0.08f, 1.0f, -0.05f } };
	layDown(b, {
		{ "MESH13", { { 102.67f, -0.76f, -25.54f }, { 1.0f, 0.05f, 0.0f }, { 0.05f, -1.0f, 0.0f } }, { 102.67f, -0.76f, -25.54f } },
		{ "MESH12", haunch, { 72.6f, -0.1f, -10.2f } },
		{ "MESH08", { { 66.81f, -223.24f, -21.68f }, haunch.x, haunch.z }, { 69.6f, 38.2f, 2.33f } },
		{ "MESH07", arch, { 31.0f, -32.0f, -28.6f } },
		{ "MESH09", { { 20.90f, -166.47f, -33.96f }, arch.x, arch.z }, { 45.6f, 38.0f, 2.33f } },
		{ "MESH11", { { 59.68f, -104.23f, -46.93f }, { 0.45f, 0.22f, 0.87f }, { 0.84f, -0.45f, -0.32f } }, { 54.8f, -38.2f, 2.8f } },
		{ "MESH06", { { 2.44f, -143.74f, -30.83f }, { 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, -0.10f } }, { 2.44f, 0.9f, -12.3f } },
		{ "MESH01", { { -33.03f, -143.19f, -2.49f }, { 0.91f, 0.39f, -0.11f }, { -0.40f, 0.91f, -0.09f } }, { -26.0f, -12.9f, -26.5f } },
		{ "MESH10", { { -56.75f, -118.15f, -35.75f }, { 0.46f, 0.66f, 0.59f }, { -0.81f, 0.04f, 0.58f } }, { -41.0f, -38.4f, 2.4f } },
		{ "OBJECT01", { { -42.13f, -86.67f, -55.95f }, { 0.92f, 0.40f, -0.04f }, { -0.38f, 0.90f, 0.20f } }, { -29.8f, 0.4f, -15.3f } },
		{ "MESH02", { { 3.01f, -342.54f, -62.58f }, { 1.0f, 0.0f, 0.0f }, { 0.0f, -0.95f, -0.32f } }, { 3.01f, -6.6f, -18.3f } },
		{ "MESH18", { { 8.25f, -67.07f, -44.20f }, { 0.21f, -0.16f, 0.97f }, { -0.60f, -0.80f, 0.0f } }, { 1.0f, 17.0f, -4.0f } },
		{ "MESH04", { { 112.64f, -184.66f, -61.64f }, { 1.0f, 0.0f, 0.0f }, { 0.0f, 0.76f, 0.65f } }, { 112.64f, kHalf + 2.8f, -3.2f } },
		{ "MESH15", { { -45.28f, -184.66f, -61.64f }, { 1.0f, 0.0f, 0.0f }, { 0.0f, -0.69f, -0.73f } }, { -115.1f, kHalf + 2.5f, -3.2f } },
		{ "MESH05", { { 98.71f, -307.54f, -92.01f }, { 0.25f, 0.97f, 0.0f }, { 0.97f, -0.25f, 0.0f } }, { 4.85f, -38.2f, 2.33f } },
		{ "BOX01", { { 31.14f, -61.88f, -45.26f }, { 0.0f, -0.72f, 0.69f }, { 1.0f, 0.0f, 0.0f } }, { 0.0f, 0.9f, 0.5f } },
	});
}

// ---- The net of supplies under the transport helicopter ----

const Tint kHemp = { 0.44f, 0.285f, 0.145f, 0.95f, 0.0f, Cloth, 0.38f, 0.235f, 0.115f, 0.05f }, kRimRope = { 0.52f, 0.36f, 0.20f, 0.95f, 0.0f, Cloth, 0.45f, 0.30f, 0.16f, 0.05f }, kWebbing = { 0.44f, 0.37f, 0.21f, 0.9f, 0.0f, Cloth, 0.38f, 0.32f, 0.18f, 0.08f },
	kCrateWood = { 0.50f, 0.35f, 0.18f, 0.85f, 0.0f, Wood }, kBatten = { 0.60f, 0.45f, 0.26f, 0.85f, 0.0f, Wood }, kSack = { 0.52f, 0.44f, 0.29f, 0.95f, 0.0f, Cloth, 0.44f, 0.36f, 0.23f, 0.12f }, kOlive = { 0.27f, 0.28f, 0.16f, 0.95f, 0.0f, Cloth, 0.21f, 0.22f, 0.12f, 0.15f }, kDrum = { 0.24f, 0.27f, 0.17f, 0.5f, 0.2f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.25f };

const float kGather = -12.4f, kNetTop = -23.5f, kHem = -51.3f; // where the cords are gathered, the first knots, the hem
// Its hem hangs on eight joints where it is let down, in order from the front to the left.
const int kFeet = 8, kRound = 12, kRows = 7;
const char *const kFootJoint[kFeet] = { "BONE07", "BONE03", "BONE02", "BONE01", "BONE08", "BONE06", "BONE05", "BONE04" };
const P2 kFootAt[kFeet] = { { 3.05f, -0.40f }, { 2.43f, 4.42f }, { -0.73f, 5.06f }, { -3.84f, 4.35f }, { -4.60f, -0.40f }, { -3.10f, -5.20f }, { -0.73f, -5.56f }, { 1.79f, -5.09f } };

// The shape it is drawn into by the load: how high, and where round it, 0 to 8, from one of those joints to the next.
V3 onNet(float z, float round)
{
	const float down = (z - kGather) / (kHem - kGather), f = std::floor(round), s = round - f, out = 1.0f + 0.32f * s * (1.0f - s);
	const P2 a = kFootAt[static_cast<int>(f) & 7], c = kFootAt[(static_cast<int>(f) + 1) & 7];
	// Tight over the load, straight up from its shoulders.
	const float wide = (0.07f + 0.93f * down + 0.13f * std::sin(3.14159f * std::pow(down, 1.7f))) * out;
	return { -0.25f + (a.x + (c.x - a.x) * s + 0.25f) * wide, -0.3f + (a.y + (c.y - a.y) * s + 0.3f) * wide, z };
}
// A knot of the net: rows downwards.
V3 knot(int row, float across) { return onNet(kNetTop + (kHem - kNetTop) * static_cast<float>(row) / static_cast<float>(kRows), across * static_cast<float>(kFeet) / static_cast<float>(kRound)); }
void cord(Builder &b, V3 from, V3 to, float r) { b.turned(from, to, { { 0.0f, r }, { 1.0f, r } }, 3, false); }
// Two strands laid round each other.
void twisted(Builder &b, V3 from, V3 to, float r, int turns)
{
	const V3 way = (to - from) * (1.0f / static_cast<float>(turns));
	b.tint = kRimRope;
	for (float side : { 0.0f, 3.14159f })
	{
		auto at = [&](int i) { const float a = side + 1.2566f * static_cast<float>(i); return from + way * static_cast<float>(i) + V3{ std::cos(a), std::sin(a), 0.0f } * (r * 0.45f); };
		for (int i = 0; i < turns; ++i)
			cord(b, at(i), at(i + 1), r * 0.66f);
	}
}
// Filled, tied and lying: along x or across it.
void sack(Builder &b, V3 at, float left, float tilt, Tint t)
{
	b.aim(at, tilt, left);
	b.tint = t;
	b.skin({ Builder::oval(-1.35f, 0.0f, 0.02f, 0.45f, 0.25f, 0.22f, 2.6f, 6), Builder::oval(-0.85f, 0.0f, 0.0f, 0.86f, 0.52f, 0.44f, 2.6f, 6), Builder::oval(0.7f, 0.0f, 0.0f, 0.88f, 0.55f, 0.44f, 2.6f, 6), Builder::oval(1.25f, 0.0f, 0.02f, 0.4f, 0.26f, 0.2f, 2.6f, 6) });
	b.level();
}
void smallCrate(Builder &b, V3 at, float x, float y, float z, float left, bool open = true)
{
	b.aim(at, 0.0f, left);
	b.tint = kCrateWood;
	b.box(-x, x, -y, y, 0.0f, z);
	b.tint = kBatten;
	for (float kx : { -1.0f, 1.0f })
		for (float ky : { -1.0f, 1.0f })
			if (open)
				b.box(kx * x - 0.24f, kx * x + 0.24f, ky * y - 0.24f, ky * y + 0.24f, -0.02f, z + 0.1f);
	for (float ky : { -1.0f, 1.0f })
		b.box(-x, x, ky * y - 0.2f, ky * y + 0.2f, z - 0.3f, z + 0.08f);
	b.level();
}
void cargo(Builder &b)
{
	b.on("CARGO", "BOX01");
	b.tint = kBatten; // the pallet
	for (float y : { -3.6f, 2.4f })
		b.box(-3.0f, 2.8f, y - 0.35f, y + 0.35f, -51.9f, -51.2f);
	b.tint = kCrateWood;
	b.box(-3.1f, 2.9f, -4.2f, 3.0f, -51.2f, -50.9f);
	smallCrate(b, { -1.35f, -2.3f, -50.9f }, 1.45f, 1.55f, 3.6f, 4.0f, false); // (under the canvas)
	smallCrate(b, { 1.55f, -2.6f, -50.9f }, 1.1f, 1.25f, 2.2f, -5.0f);
	smallCrate(b, { 1.35f, -2.4f, -48.6f }, 0.85f, 0.95f, 1.5f, 12.0f);
	for (float y : { -0.1f, 2.0f })
	{
		b.tint = kDrum;
		b.turned({ 1.7f, y, -50.9f }, { 1.7f, y, -48.0f }, { { 0.0f, 0.96f }, { 0.46f, 1.06f }, { 0.54f, 1.06f }, { 1.0f, 0.96f } }, 7);
	}
	sack(b, { -1.35f, 0.4f, -50.4f }, 3.0f, 0.0f, kSack);
	sack(b, { -1.4f, 2.1f, -50.4f }, -4.0f, 0.0f, kOlive);
	sack(b, { -1.3f, 1.3f, -49.5f }, 6.0f, 2.0f, kSack);
	sack(b, { -0.2f, 1.2f, -47.55f }, 80.0f, 4.0f, kSack);
	b.tint = kOlive; // canvas over the tall crate, and a strap
	b.block({ rectAt(-2.95f, 0.25f, -4.0f, -0.6f, -48.2f), rectAt(-2.95f, 0.25f, -4.0f, -0.6f, -47.1f), rectAt(-2.5f, -0.2f, -3.5f, -1.1f, -46.7f) }, false);
	b.tint = kBatten;
	b.box(-1.55f, -1.2f, -4.1f, -0.5f, -48.6f, -46.62f);
}
// lowered: the form that is let down, whose rope is in eight pieces that pull out, and whose hem opens on
// the ground. Every cord goes from knot to knot, so that it holds whichever joints its two ends are on.
void suppliesNet(Builder &b, bool lowered)
{
	b.metre = 0.28f;
	b.structure = false; // (that would leave out what looks down)
	const char *const upper = lowered ? "DUMMY02" : "ROOT", *const hook = lowered ? "NETROPE03" : "NETROPE01";
	auto joined = [&](const char *name, const char *first, const char *second, V3 at, V3 way) {
		b.on(name, lowered ? first : "ROOT");
		if (lowered && second != nullptr)
			b.bends(second, at, way);
	};
	static const char *const lowest[kFeet] = { "MESHA", "MESHB", "MESHC", "MESHD", "MESHE", "MESHF", "MESHG", "MESHH" }, *const hem[kFeet] = { "HEMA", "HEMB", "HEMC", "HEMD", "HEME", "HEMF", "HEMG", "HEMH" };
	const V3 down = { 0.0f, 0.0f, -1.0f };
	auto footOf = [](float round) { return static_cast<int>(std::floor(round + 0.5f)) & 7; }; // the joint nearest to there
	for (int row = 0; row < kRows; ++row)
		for (int i = 0; i < kRound; ++i)
			for (float lean : { -0.5f, 0.5f })
			{
				const float a = static_cast<float>(i) + ((row & 1) ? 0.5f : 0.0f), c = a + lean;
				const V3 p = knot(row, a), q = knot(row + 1, c);
				const int foot = footOf(c * static_cast<float>(kFeet) / static_cast<float>(kRound));
				if (row == kRows - 1)
					joined(lowest[foot], upper, kFootJoint[foot], (p + q) * 0.5f, down);
				else
					joined("MESH", upper, nullptr, p, down);
				b.tint = toned(kHemp, 0.9f + 0.3f * chance(row, i, lean > 0.0f ? 1 : 0));
				cord(b, p, q, 0.14f);
			}
	for (int i = 0; i < kRound; ++i) // up to the hook
	{
		const V3 q = knot(0, static_cast<float>(i)), p = onNet(kGather, static_cast<float>(i * kFeet) / static_cast<float>(kRound));
		joined("NECK", hook, upper, (p + q) * 0.5f, down);
		b.tint = toned(kRimRope, 0.85f + 0.3f * chance(i, 3));
		cord(b, p, q, 0.17f);
	}
	// The hem: a thicker rope, tied to the net at every joint.
	for (int k = 0; k < kFeet; ++k)
	{
		const float a = static_cast<float>(k);
		const V3 from = onNet(kHem, a), middle = onNet(kHem, a + 0.5f), to = onNet(kHem, a + 1.0f);
		joined(hem[k], kFootJoint[k], kFootJoint[(k + 1) & 7], middle + unit(to - from) * 0.05f, unit(to - from));
		b.tint = kRimRope;
		cord(b, from, middle, 0.26f);
		cord(b, middle, to, 0.26f);
		b.turned(from + kUp * 0.5f, from - kUp * 0.5f, { { 0.0f, 0.1f }, { 0.5f, 0.48f }, { 1.0f, 0.1f } }, 3, false);
	}
	// Webbing from the hook down over the corners of the load.
	for (int k : { 1, 3, 5, 7 })
	{
		const float z[5] = { kGather, kNetTop, -35.4f, knot(kRows - 1, 0.0f).z, kHem }; // (it folds at the height at which the net does)
		for (int i = 0; i < 4; ++i)
		{
			auto on = [&](float at) { const V3 p = onNet(at, static_cast<float>(k)); return V3{ p.x * 1.03f, p.y * 1.03f, p.z }; };
			const V3 p = on(z[i]), q = on(z[i + 1]);
			if (i == 0)
				joined("NECK", hook, upper, (p + q) * 0.5f, down);
			else if (i == 3)
				joined(lowest[k], upper, kFootJoint[k], (p + q) * 0.5f, down);
			else
				joined("MESH", upper, nullptr, p, down);
			b.tint = kWebbing;
			cord(b, p, q, 0.2f);
		}
	}
	// The bottom: two flaps that open to let the load out.
	for (float side : { -1.0f, 1.0f })
	{
		b.on(side < 0.0f ? "FLAP1" : "FLAP2", side < 0.0f ? "NETFLAP01" : "NETFLAP02");
		auto at = [&](float x, float in) { // in: 0 at its hinge, along the hem, 1 where the two meet
			const Line hinge = side < 0.0f ? Line{ kFootAt[4], kFootAt[5], kFootAt[6], kFootAt[7], kFootAt[0] } : Line{ kFootAt[4], kFootAt[3], kFootAt[2], kFootAt[1], kFootAt[0] };
			size_t i = 0;
			while (i < 3u && x > hinge[i + 1u].x)
				++i;
			const float y = hinge[i].y + (hinge[i + 1u].y - hinge[i].y) * (x - hinge[i].x) / (hinge[i + 1u].x - hinge[i].x);
			return V3{ x, y * (1.0f - in) - 0.4f * in, kHem - 0.1f - 2.9f * std::sin(in * 1.5708f) * std::min((x + 4.6f) * (3.05f - x) / 9.0f, 1.0f) };
		};
		b.tint = kHemp;
		for (int i = 0; i < 5; ++i)
			for (int j = 0; j < 2; ++j)
				for (float lean : { -0.5f, 0.5f })
				{
					const float x = -3.6f + 1.4f * (static_cast<float>(i) + ((j & 1) ? 0.5f : 0.0f)), to = std::clamp(x + 1.4f * lean, -4.3f, 2.7f);
					cord(b, at(std::min(x, 2.7f), 0.5f * static_cast<float>(j)), at(to, 0.5f * static_cast<float>(j + 1)), 0.14f);
				}
		b.tint = kRimRope;
		const V3 middle[4] = { at(-4.5f, 1.0f), at(-2.6f, 1.0f), at(1.0f, 1.0f), at(3.0f, 1.0f) };
		for (int i = 0; i < 3; ++i)
			cord(b, middle[i], middle[i + 1], 0.2f);
	}
	// The rope, and the hook the net is gathered on.
	if (lowered)
	{
		b.loose = true; // (the pieces lie in each other until they are drawn out: no shade from that)
		struct Length { const char *joint; float from, to; };
		for (const Length &l : { Length{ "NETROPE08", 9.8f, 2.6f }, Length{ "NETROPE07", 7.3f, 0.0f }, Length{ "NETROPE06", 7.4f, 0.1f }, Length{ "NETROPE01", 7.3f, 0.1f }, Length{ "NETROPE02", 8.3f, 1.0f }, Length{ "NETROPE04", 1.1f, -6.2f }, Length{ "NETROPE05", -6.2f, -13.4f }, Length{ "NETROPE03", -8.1f, -10.9f } })
		{
			b.on(l.joint, l.joint);
			twisted(b, { 0.05f, -0.05f, l.from }, { 0.05f, -0.05f, l.to }, 0.34f, l.from - l.to > 4.0f ? 2 : 1);
		}
		b.loose = false;
	}
	else
	{
		b.on("NETROPE01", "NETROPE01");
		twisted(b, { 0.05f, -0.05f, 9.2f }, { 0.05f, -0.05f, -10.9f }, 0.34f, 10);
	}
	b.on("HOOK", hook);
	b.tint = kGunmetal;
	b.turned({ 0.05f, -0.05f, -10.2f }, { 0.05f, -0.05f, -11.6f }, { { 0.0f, 0.42f }, { 0.4f, 0.55f }, { 1.0f, 0.30f } }, 6);
	V3 last = {};
	for (int i = 0; i <= 6; ++i) // a ring the cords run through
	{
		const float a = 1.0472f * static_cast<float>(i);
		const V3 p = { 0.05f, -0.05f + 0.75f * std::sin(a), -12.2f + 0.75f * std::cos(a) };
		if (i > 0)
			b.turned(last, p, { { 0.0f, 0.2f }, { 1.0f, 0.2f } }, 3, false);
		last = p;
	}
	b.tint = kRimRope; // bound round
	b.turned({ -0.1f, -0.15f, -13.1f }, { -0.15f, -0.2f, -14.4f }, { { 0.0f, 0.62f }, { 0.5f, 0.85f }, { 1.0f, 0.8f } }, 7);
	cargo(b);
}
void hangingNet(Builder &b) { suppliesNet(b, false); }
void loweredNet(Builder &b) { suppliesNet(b, true); }

// ---- The parachute of a crate ----
// One skin over the joints that open, fill and collapse it: twelve round the rim, six half way up, one at
// the top, one where the lines meet. A corner goes with the joint nearest to it. There are three to each
// joint, close together: folded up, the joints come to a third of their distance, and what is stiff about
// one must not stick through its neighbours.

const Tint kCanopy = { 0.232f, 0.222f, 0.178f, 0.93f, 0.0f, Cloth, 0.226f, 0.216f, 0.173f, 0.35f }, kCanopyInside = { 0.182f, 0.174f, 0.140f, 0.95f, 0.0f, Cloth, 0.171f, 0.164f, 0.132f, 0.35f }, kTape = { 0.36f, 0.353f, 0.292f, 0.92f, 0.0f, Cloth, 0.31f, 0.304f, 0.25f, 0.2f },
	kShroud = { 0.36f, 0.345f, 0.27f, 0.9f };
const V3 kRimJoint[12] = { { -0.25f, 10.40f, 11.80f }, { 4.80f, 9.24f, 14.21f }, { 8.25f, 5.65f, 11.64f }, { 9.88f, 0.69f, 14.27f }, { 8.67f, -4.40f, 11.83f }, { 4.90f, -7.93f, 14.32f }, { -0.06f, -9.62f, 11.84f }, { -5.09f, -8.10f, 14.23f }, { -8.85f, -4.69f, 11.62f }, { -10.13f, 0.37f, 14.09f }, { -8.85f, 5.38f, 11.50f }, { -5.1f, 9.1f, 14.3f } };
const V3 kHalfJoint[6] = { { -0.2f, 8.0f, 17.5f }, { 5.9f, 6.8f, 16.7f }, { 6.9f, -2.6f, 17.3f }, { -0.2f, -7.1f, 17.6f }, { -8.0f, -2.7f, 17.3f }, { -7.4f, 6.5f, 16.7f } }; // over every other one of the rim
const V3 kTopJoint = { -0.1f, 0.5f, 20.7f }, kLinesMeet = { -0.4f, 0.2f, 0.4f };

void crateParachute(Builder &b)
{
	b.metre = 0.28f;
	std::string joints = "PARA_TOP";
	for (const char *n : { "01", "02", "03", "04", "05", "06", "07", "08", "09", "10", "11", "12", "13", "14", "15", "16", "17", "18" })
		joints += std::string("|BONE-PARA-") + n;
	auto between = [](V3 p, V3 q, float s) { return p + (q - p) * s; };
	// Rings of corners, from the rim to the vent: 36 in the two lower ones, 18 above.
	const int fine = 36, coarse = 18;
	const float kStep[3] = { 0.0f, 0.23f, 0.77f };
	std::vector<Ring> rings(6);
	for (int i = 0; i < fine; ++i)
	{
		const int j = i / 3, k = i / 6;
		const float s = kStep[i % 3], h = 0.5f * (static_cast<float>(j & 1) + s), arch = s * (1.0f - s) * 4.5f;
		V3 rim = between(kRimJoint[j], kRimJoint[(j + 1) % 12], s);
		const V3 half = between(kHalfJoint[k], kHalfJoint[(k + 1) % 6], h), out = unit(V3{ rim.x - kTopJoint.x, rim.y - kTopJoint.y, 0.0f });
		rim = rim + out * (0.45f * arch) + kUp * (0.75f * arch); // drawn up between two lines
		rings[0].push_back(rim);
		rings[1].push_back(between(rim, half, 0.40f) + out * (0.75f + 0.35f * arch) + kUp * 0.35f);
	}
	for (int i = 0; i < coarse; ++i)
	{
		const int k = i / 3;
		const float s = kStep[i % 3], arch = s * (1.0f - s) * 4.5f;
		V3 half = between(kHalfJoint[k], kHalfJoint[(k + 1) % 6], s);
		const V3 out = unit(V3{ half.x - kTopJoint.x, half.y - kTopJoint.y, 0.0f });
		half = half + out * (0.8f * arch) + kUp * (0.2f * arch);
		rings[2].push_back(half);
		rings[3].push_back(between(half, kTopJoint, 0.40f) + out * 0.45f + kUp * 0.75f);
		rings[4].push_back(between(half, kTopJoint, 0.76f) + out * 0.15f + kUp * 0.45f);
		rings[5].push_back(kTopJoint + out * 0.85f);
	}
	struct Corner { int ring, at; };
	std::vector<std::vector<Corner>> faces;
	for (int i = 0; i < fine; ++i)
		faces.push_back({ { 0, i }, { 1, i }, { 1, (i + 1) % fine }, { 0, (i + 1) % fine } });
	for (int i = 0; i < coarse; ++i)
	{
		const int a = 2 * i, c = (2 * i + 2) % fine, n = (i + 1) % coarse;
		faces.push_back({ { 1, a }, { 2, i }, { 1, a + 1 } });
		faces.push_back({ { 1, a + 1 }, { 2, i }, { 2, n } });
		faces.push_back({ { 1, a + 1 }, { 2, n }, { 1, c } });
		for (int r = 2; r < 5; ++r)
			faces.push_back({ { r, i }, { r + 1, i }, { r + 1, n }, { r, n } });
	}
	std::vector<Ring> normals;
	for (const Ring &r : rings)
		normals.push_back(Ring(r.size(), V3{ 0.0f, 0.0f, 0.0f }));
	auto at = [&](Corner c) { return rings[static_cast<size_t>(c.ring)][static_cast<size_t>(c.at)]; };
	auto normal = [&](Corner c) -> V3 & { return normals[static_cast<size_t>(c.ring)][static_cast<size_t>(c.at)]; };
	for (const std::vector<Corner> &f : faces)
	{
		V3 n = { 0.0f, 0.0f, 0.0f };
		for (size_t i = 1; i + 1 < f.size(); ++i)
			n = n + cross(at(f[i]) - at(f[0]), at(f[i + 1]) - at(f[0]));
		for (Corner c : f)
			normal(c) = normal(c) + n;
	}
	for (Ring &r : normals)
		for (V3 &n : r)
			n = unit(n);
	b.on("CANOPY", joints);
	b.bends("NEAREST", { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f });
	const float thick = 0.10f;
	++b.shape;
	for (bool inside : { false, true })
		for (const std::vector<Corner> &f : faces)
		{
			Ring p;
			std::vector<V3> n;
			for (Corner c : f)
			{
				p.push_back(at(c) - normal(c) * (inside ? thick : 0.0f));
				n.push_back(normal(c) * (inside ? -1.0f : 1.0f));
			}
			if (inside)
			{
				std::reverse(p.begin(), p.end());
				std::reverse(n.begin(), n.end());
			}
			const int gore = f[0].ring < 2 ? f[0].at / 3 : f[0].at * 2 / 3; // every other one a little lighter
			b.tint = toned(inside ? kCanopyInside : kCanopy, (gore & 1) ? 1.12f : 0.92f);
			b.face(p, &n);
		}
	// Tape sewn on: over the rim, up every seam, round it twice.
	b.tint = kTape;
	auto tape = [&](V3 p, V3 np, V3 q, V3 nq, float wide, float out) {
		const V3 run = unit(q - p), sp = unit(cross(np, run)) * wide, sq = unit(cross(nq, run)) * wide, a = p + np * out, c = q + nq * out;
		const std::vector<V3> n = { np, nq, nq, np };
		++b.shape;
		b.face({ a - sp, c - sq, c + sq, a + sp }, &n);
	};
	for (int i = 0; i < fine; ++i)
	{
		const size_t a = static_cast<size_t>(i), c = static_cast<size_t>((i + 1) % fine);
		const V3 p = rings[0][a], q = rings[0][c], np = normals[0][a], nq = normals[0][c], up = unit(rings[1][a] - p) * 0.45f, uq = unit(rings[1][c] - q) * 0.45f;
		const std::vector<V3> n = { np, np, nq, nq }, in = { np * -1.0f, nq * -1.0f, nq * -1.0f, np * -1.0f };
		++b.shape;
		b.face({ p + np * 0.07f, p + up + np * 0.07f, q + uq + nq * 0.07f, q + nq * 0.07f }, &n);
		b.face({ p - np * 0.17f, q - nq * 0.17f, q + uq - nq * 0.17f, p + up - np * 0.17f }, &in);
		b.face({ p + np * 0.07f, q + nq * 0.07f, q - nq * 0.17f, p - np * 0.17f });
		tape(rings[1][a], np, rings[1][c], nq, 0.09f, 0.06f);
	}
	for (int i = 0; i < coarse; ++i)
	{
		const size_t a = static_cast<size_t>(i), c = static_cast<size_t>((i + 1) % coarse);
		for (size_t r : { size_t(2), size_t(3), size_t(4) })
			tape(rings[r][a], normals[r][a], rings[r][c], normals[r][c], r == 4u ? 0.07f : 0.09f, 0.06f);
		// The vent is bound, too.
		tape(rings[5][a], normals[5][a], rings[5][c], normals[5][c], 0.16f, 0.07f);
	}
	// The seams run along edges of the cloth, whichever way it folds: twelve of them from the rim, eighteen
	// from half way up; those between two of the joints there fork.
	auto seam = [&](Corner from, Corner to, float wide = 0.12f) { tape(at(from), normal(from), at(to), normal(to), wide, 0.09f); };
	for (int j = 0; j < 12; ++j)
	{
		seam({ 0, 3 * j }, { 1, 3 * j });
		seam({ 1, 3 * j }, { 2, 3 * j / 2 });
		if (j & 1)
			seam({ 1, 3 * j }, { 2, (3 * j / 2 + 1) % coarse });
	}
	for (int i = 0; i < coarse; ++i)
		for (int r = 2; r < 5; ++r)
			seam({ r, i }, { r + 1, i }, i % 3 == 0 ? 0.11f : 0.06f);
	b.tint = kShroud; // cords across the vent
	for (int i = 0; i < 3; ++i)
		cord(b, rings[5][static_cast<size_t>(3 * i)], rings[5][static_cast<size_t>(3 * i + 9)], 0.07f);
	// The lines, from the rim to where they meet.
	static const char *const line[12] = { "LINE01", "LINE02", "LINE03", "LINE04", "LINE05", "LINE06", "LINE07", "LINE08", "LINE09", "LINE10", "LINE11", "LINE12" };
	for (int j = 0; j < 12; ++j)
	{
		const std::string joint = std::string("BONE-PARA-") + (j < 9 ? "0" : "") + std::to_string(j + 1);
		const V3 from = kRimJoint[j], to = kLinesMeet + unit(V3{ from.x, from.y, 0.0f }) * 0.4f + kUp * 0.9f;
		b.on(line[j], joint);
		b.bends("PARA_ATTCH", (from + to) * 0.5f, unit(to - from));
		b.tint = kShroud;
		cord(b, from + unit(rings[1][static_cast<size_t>(3 * j)] - from) * 0.6f, to, 0.075f);
	}
	b.on("SWIVEL", "PARA_ATTCH");
	b.tint = kGunmetal;
	b.turned(kLinesMeet + kUp * 1.1f, kLinesMeet - kUp * 0.4f, { { 0.0f, 0.5f }, { 0.25f, 0.62f }, { 0.55f, 0.55f }, { 1.0f, 0.25f } }, 8);
}
}

const std::vector<Design> &designsLoads()
{
	static const std::vector<Design> s_designs = {
		bright(1.26f, { "cmfldbrdg_a", {}, {}, {}, floodedBridge, true, false, 4096u }),
		bright(2.15f, { "avchinook_a", {}, {}, {}, hangingNet, true, false, 1024u, true }),
		bright(2.15f, { "avchinook_a1msh", {}, {}, {}, loweredNet, true, false, 1024u, true }),
		bright(1.75f, { "pmparacht_sknc", {}, {}, {}, crateParachute, true, false, 1024u, true }),
	};
	return s_designs;
}

}
}
}
