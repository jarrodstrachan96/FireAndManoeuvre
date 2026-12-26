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

// FILE: FamModelsChinaBase.cpp /////////////////////////////////////////////////////
// Fire & Manoeuvre: China's base: command, production, power, supply; see FamModel.h.
/////////////////////////////////////////////////////////////////////////////////

// GeneralsX @feature Jarrod Strachan 23/12/2026 New models: China's base: command, production, power, supply.
#include "FamModelKitChina.h"

namespace GeneralsX
{
namespace Graphics
{
namespace FamModel
{
namespace
{
const Tint kGreyTimber = { 0.36f, 0.355f, 0.35f, 0.85f, 0.0f, Wood }, kRailBrown = { 0.33f, 0.19f, 0.14f, 0.7f, 0.0f, Smooth }, kRailWhite = { 0.62f, 0.59f, 0.57f, 0.6f, 0.1f, Smooth }, kSignBlack = { 0.09f, 0.085f, 0.08f, 0.7f, 0.0f, Smooth },
	kAwning = { 0.23f, 0.31f, 0.14f, 0.95f, 0.0f, Cloth, 0.20f, 0.27f, 0.12f, 6.0f }, kSilver = { 0.72f, 0.73f, 0.75f, 0.4f, 0.2f, Smooth }, kApron = { 0.43f, 0.425f, 0.375f, 0.9f, 0.0f, Ground }, kRamp = { 0.45f, 0.42f, 0.385f, 0.88f, 0.0f, Concrete },
	kPaleTin = { 0.47f, 0.475f, 0.50f, 0.5f, 0.3f, Scrap, 0.39f, 0.365f, 0.345f }, kInside = { 0.20f, 0.19f, 0.17f, 0.95f, 0.0f, Concrete }, kArmyGreen = { 0.17f, 0.235f, 0.10f, 0.6f, 0.0f, Painted, 0.0f, 0.0f, 0.0f, 0.0f, 0.25f }, kShadeTin = { 0.30f, 0.30f, 0.325f, 0.5f, 0.35f, Scrap, 0.30f, 0.20f, 0.14f };

// A rectangle with its corners cut off.
Line cut(float x0, float x1, float y0, float y1, float cx, float cy)
{
	return { { x1, y0 + cy }, { x1, y1 - cy }, { x1 - cx, y1 }, { x0 + cx, y1 }, { x0, y1 - cy }, { x0, y0 + cy }, { x0 + cx, y0 }, { x1 - cx, y0 } };
}
// A flat floor or ceiling; from below, if down.
void sheet(Builder &b, const Line &plan, float z, Tint tint, bool down = false)
{
	b.tint = tint;
	++b.shape;
	Ring r = flat(plan, z);
	if (down)
		std::reverse(r.begin(), r.end());
	b.face(r);
}
// What hangs on the railings and over the gates: a white star on red in a gold wreath.
void medal(Builder &b, V3 at, V3 right, V3 up, float r, Tint field = kSealRed)
{
	const V3 out = unit(cross(right, up)), x = unit(right), y = unit(up);
	Line disc, inner;
	for (int i = 0; i < 14; ++i)
	{
		const float a = 0.4487990f * static_cast<float>(i);
		disc.push_back({ r * std::cos(a), r * std::sin(a) });
		inner.push_back({ r * 0.72f * std::cos(a), r * 0.72f * std::sin(a) });
	}
	b.tint = kGold;
	b.plaque(at, right, up, disc, 0.3f, 0.08f);
	b.tint = kSignBlack; // the wreath is cut into leaves
	++b.shape;
	for (int i = 0; i < 14; ++i)
	{
		const float a = 0.4487990f * (static_cast<float>(i) + 0.5f), w = 0.035f;
		auto p = [&](float t, float q) { return at + out * 0.33f + x * (r * q * std::cos(a + t)) + y * (r * q * std::sin(a + t)); };
		b.face({ p(-w, 0.74f), p(-w + 0.09f, 0.95f), p(w + 0.09f, 0.95f), p(w, 0.74f) });
	}
	b.tint = field;
	b.plaque(at + out * 0.3f, right, up, inner, 0.1f);
	b.tint = kSilver;
	b.starOn(at + out * 0.38f, right, up, r * 0.55f, 0.14f);
}
// A railing round a deck: brown posts, pale rails, crossed bars. medals: on every such side one (a bit each).
void balustrade(Builder &b, const Line &plan, float z, float h, unsigned medals = 0u, float bay = 9.0f, float size = 1.9f)
{
	const std::vector<Stamp> was = b.stamps;
	const size_t n = plan.size();
	for (size_t i = 0; i < n; ++i)
	{
		const V3 p = { plan[i].x, plan[i].y, z }, q = { plan[(i + 1) % n].x, plan[(i + 1) % n].y, z }, d = q - p;
		const int bays = std::max(static_cast<int>(std::lround(std::sqrt(dot(d, d)) / bay)), 1);
		const V3 step = d * (1.0f / static_cast<float>(bays));
		b.tint = kRailWhite;
		for (float k : { 0.12f, 0.98f })
			bar(b, p + kUp * (h * k), q + kUp * (h * k), 0.2f);
		b.stamps.clear();
		for (int k = 0; k < bays; ++k)
			b.stamps.push_back({ b.part, b.turnedTo(step * static_cast<float>(k)) });
		b.tint = kRailBrown;
		b.turned(p, p + kUp * (h * 1.08f), { { 0.0f, 0.42f }, { 1.0f, 0.42f } }, 4);
		b.tint = kRailWhite; b.tint.r *= 0.82f; b.tint.g *= 0.76f; b.tint.b *= 0.74f;
		bar(b, p + kUp * (h * 0.12f), p + step + kUp * (h * 0.98f), 0.15f);
		bar(b, p + kUp * (h * 0.98f), p + step + kUp * (h * 0.12f), 0.15f);
		b.stamps = was;
		if (medals & (1u << i))
		{
			const V3 way = unit(d);
			medal(b, p + d * 0.5f + kUp * (h * 0.55f) + unit(cross(way, kUp)) * 0.3f, way, kUp, size);
		}
	}
}
// A machine's housing of tin with slats on its sides and a fan on top.
void chiller(Builder &b, float x0, float x1, float y0, float y1, float z, float h)
{
	const float x = (x0 + x1) * 0.5f, y = (y0 + y1) * 0.5f, m = z + h * 0.5f, dx = x1 - x0, dy = y1 - y0;
	b.tint = kTin;
	b.box(x0, x1, y0, y1, z, z + h, 0.2f);
	b.tint = kTrim;
	b.louvre({ x1, y, m }, kOnFront, kUp, dy * 0.78f, h * 0.6f, 4, 0.2f);
	b.louvre({ x0, y, m }, kOnBack, kUp, dy * 0.78f, h * 0.6f, 4, 0.2f);
	b.louvre({ x, y1, m }, kOnLeft, kUp, dx * 0.78f, h * 0.6f, 4, 0.2f);
	b.louvre({ x, y0, m }, kFore, kUp, dx * 0.78f, h * 0.6f, 4, 0.2f);
	const bool twice = std::max(dx, dy) > std::min(dx, dy) * 1.4f, along = dx > dy;
	const float r = std::min(dx, dy) * 0.36f;
	for (float s : twice ? std::vector<float>{ -0.25f, 0.25f } : std::vector<float>{ 0.0f })
	{
		const V3 at = { x + (along ? s * dx : 0.0f), y + (along ? 0.0f : s * dy), z + h };
		b.tint = kChinaIron;
		b.turned(at - kUp * 0.1f, at + kUp * 0.4f, { { 0.0f, r }, { 1.0f, r }, { 1.0f, r * 0.8f }, { 0.4f, r * 0.8f } }, 10, false);
		b.tint = kGrille;
		b.plate(around(at.x, at.y, r * 0.8f, 10), at.z, at.z + 0.08f);
		b.tint = kTrim;
		bar(b, at + V3{ -r, 0.0f, 0.35f }, at + V3{ r, 0.0f, 0.35f }, 0.13f);
		bar(b, at + V3{ 0.0f, -r, 0.35f }, at + V3{ 0.0f, r, 0.35f }, 0.13f);
	}
}
// A post of squared timber on a foot.
void timber(Builder &b, V3 at, float top, float w = 1.7f)
{
	b.tint = kGreyTimber;
	b.box(at.x - w * 0.5f, at.x + w * 0.5f, at.y - w * 0.5f, at.y + w * 0.5f, at.z, top, 0.15f);
	b.tint = kGreyStone;
	b.box(at.x - w * 0.75f, at.x + w * 0.75f, at.y - w * 0.75f, at.y + w * 0.75f, at.z, at.z + 1.4f, 0.2f);
}
// A lattice door between grey timbers.
void postedDoor(Builder &b, V3 at, V3 right, float w, float h)
{
	const V3 r = unit(right), out = unit(cross(right, kUp));
	ironDoor(b, at, right, w, h);
	b.tint = kGreyTimber;
	for (float s : { -1.0f, 1.0f })
		b.plaque(at + r * (s * (w * 0.5f + 1.1f)) + kUp * (h * 0.5f + 0.4f), right, kUp, 1.7f, h + 0.8f, 1.1f, 0.15f);
	b.plaque(at + kUp * (h + 1.3f), right, kUp, w + 4.8f, 1.5f, 1.3f, 0.15f);
	b.tint = kGold;
	for (float s : { -1.0f, 1.0f })
		b.plaque(at + r * (s * (w * 0.5f + 1.1f)) + kUp * (h * 0.78f) + out * 1.1f, right, kUp, 1.0f, 1.0f, 0.12f, 0.05f);
}
// Stripes of red-brown paint askew across a rectangle.
void warned(Builder &b, float x0, float x1, float y0, float y1, float z, Tint paint = kRedLine, float w = 1.5f)
{
	b.tint = paint;
	++b.shape;
	const float lean = (x1 - x0) * 0.8f;
	for (float y = y0 - lean; y + w * 0.5f < y1; y += w * 2.0f)
	{
		// Cut off where it would run over the sides.
		Ring r;
		auto at = [&](float yy) { return std::clamp((yy - y) / lean, 0.0f, 1.0f); };
		const float a0 = at(y0), a1 = at(y1), b0 = std::clamp((y0 - y - w) / lean, 0.0f, 1.0f), b1 = std::clamp((y1 - y - w) / lean, 0.0f, 1.0f);
		auto p = [&](float t, float off) { return V3{ x0 + (x1 - x0) * t, std::clamp(y + off + lean * t, y0, y1), z }; };
		r = { p(a0, 0.0f), p(a1, 0.0f), p(b1, w), p(b0, w) };
		if (dot(cross(r[1] - r[0], r[2] - r[0]) + cross(r[2] - r[0], r[3] - r[0]), kUp) > 0.05f)
			b.face(r);
	}
}
// The way out of a hall: a ramp of cast stone with a red line round it, worn by tracks, striped at the door.
void ramp(Builder &b, float x0, float x1, float y0, float y1, float h, float stripes)
{
	b.tint = kRamp;
	b.plates = 2.2f;
	b.loft({ rectAt(x0, x1 + 1.6f, y0 - 0.8f, y1 + 0.8f, 0.0f), rectAt(x0, x1, y0, y1, h) }, false);
	b.plates = 1.25f;
	b.tint = kRedLine;
	outline(b, x0 + stripes + 0.4f, x1 - 1.0f, y0 + 1.0f, y1 - 1.0f, h + 0.05f, 0.8f);
	warned(b, x0 + 0.6f, x0 + stripes, y0 + 1.0f, y1 - 1.0f, h + 0.05f);
	const std::vector<Stamp> was = b.stamps;
	b.stamps.clear();
	for (float x = x0 + stripes + 2.0f; x < x1 - 2.5f; x += 1.5f)
		for (float y : { y0 + (y1 - y0) * 0.2f, y0 + (y1 - y0) * 0.8f })
			b.stamps.push_back({ b.part, { x, y, 0.0f } });
	b.tint = { 0.27f, 0.25f, 0.23f, 0.9f, 0.0f, Marking, 0.40f, 0.375f, 0.35f };
	stripe(b, 0.0f, 0.7f, -1.9f, 1.9f, h + 0.05f);
	b.stamps = was;
}
// Cloth over a door: a square of green on two leaning poles, a dark star on it, a mat below.
// foot: the middle of the door's foot, right: along the wall.
void awning(Builder &b, V3 foot, V3 right, float z, float w, float reach, const char *signs)
{
	const V3 r = unit(right), out = unit(cross(right, kUp));
	auto at = [&](float along, float away, float up) { return V3{ foot.x + r.x * along + out.x * away, foot.y + r.y * along + out.y * away, up }; };
	b.tint = kAwning;
	std::vector<Ring> rings;
	for (int i = 0; i <= 4; ++i) // it sags between its corners
	{
		const float k = static_cast<float>(i) * 0.25f, s = 4.0f * k * (1.0f - k), x = (k - 0.5f) * w;
		const float edge = 0.55f * s, dip = 0.75f * s;
		rings.push_back({ at(x, 0.0f, z - dip * 0.4f), at(x, reach * 0.5f, z - 0.5f - dip), at(x, reach - edge, z + 0.35f - dip), at(x, reach - edge, z + 0.6f - dip), at(x, reach * 0.5f, z - 0.25f - dip), at(x, 0.0f, z + 0.25f - dip * 0.4f) });
	}
	b.block(rings);
	b.tint = { 0.07f, 0.09f, 0.045f, 0.9f, 0.0f, Smooth };
	const V3 up = unit(at(0.0f, 0.0f, 0.5f) - at(0.0f, reach * 0.5f, 0.0f));
	b.starOn(at(0.0f, reach * 0.48f, z - 0.88f), right, up, w * 0.25f, 0.12f);
	for (float s : { -1.0f, 1.0f })
	{
		const V3 top = at(s * (w * 0.5f - 0.2f), reach - 0.2f, z + 0.9f), low = at(s * (w * 0.5f + 0.5f), reach + 1.5f, foot.z);
		b.tint = kRailWhite;
		bar(b, low, top, 0.27f);
		b.tint = kGold;
		bar(b, top - unit(top - low) * 2.2f, top + unit(top - low) * 0.5f, 0.36f);
	}
	b.tint = kSignBlack; // the mat
	b.plaque(at(0.0f, reach * 0.5f + 1.5f, foot.z), right, out * -1.0f, w * 0.8f, reach * 0.72f, 0.12f);
	b.tint = kSealRed;
	b.plaque(at(0.0f, reach * 0.5f + 1.5f, foot.z + 0.12f), right, out * -1.0f, w * 0.8f - 0.9f, reach * 0.72f - 0.9f, 0.05f);
	b.tint = kSignBlack;
	b.plaque(at(0.0f, reach * 0.5f + 1.5f, foot.z + 0.17f), right, out * -1.0f, w * 0.8f - 1.8f, reach * 0.72f - 1.8f, 0.05f);
	b.tint = kGold;
	sign(b, at(0.0f, reach * 0.5f + 1.5f, foot.z + 0.23f), right, out * -1.0f, reach * 0.42f, signs[0]);
}
// A star lying on a roof's slope: gold round red. up: up the slope.
void roofStar(Builder &b, V3 at, V3 right, V3 up, float r)
{
	b.tint = kGold;
	b.starOn(at, right, up, r, 0.16f);
	b.tint = kSealRed;
	b.starOn(at + unit(cross(right, up)) * 0.1f, right, up, r * 0.78f, 0.16f);
}
// A grate over a pit: a frame, bars both ways.
void grate(Builder &b, float x0, float x1, float y0, float y1, float z, int nx, int ny)
{
	sheet(b, rect(x0, x1, y0, y1), z + 0.03f, kBore);
	b.tint = kChinaIron;
	b.frame(x0 - 0.4f, x1 + 0.4f, y0 - 0.4f, y1 + 0.4f, z, 0.7f, 0.4f);
	const std::vector<Stamp> was = b.stamps;
	b.stamps.clear();
	for (int i = 1; i < nx; ++i)
		b.stamps.push_back({ b.part, { x0 + (x1 - x0) * static_cast<float>(i) / static_cast<float>(nx), 0.0f, 0.0f } });
	if (!b.stamps.empty())
		b.box(-0.2f, 0.2f, y0, y1, z, z + 0.3f);
	b.stamps.clear();
	for (int i = 1; i < ny; ++i)
		b.stamps.push_back({ b.part, { 0.0f, y0 + (y1 - y0) * static_cast<float>(i) / static_cast<float>(ny), 0.0f } });
	if (!b.stamps.empty())
		b.box(x0, x1, -0.2f, 0.2f, z, z + 0.22f);
	b.stamps = was;
}
// A leaf of a gate: a frame of grey timber round a lattice of green iron, seen from both sides.
void latticeLeaf(Builder &b, float x0, float x1, float y0, float y1, float z0, float z1, int across, int high)
{
	const float f = 1.5f, m = (x0 + x1) * 0.5f, d = (x1 - x0) * 0.5f;
	b.tint = kDoorGreen; b.tint.r *= 0.72f; b.tint.g *= 0.72f; b.tint.b *= 0.72f;
	b.box(m - d * 0.4f, m + d * 0.4f, y0 + f, y1 - f, z0 + f, z1 - f);
	const std::vector<Stamp> was = b.stamps;
	const float w = (y1 - y0 - 2.0f * f) / static_cast<float>(across), h = (z1 - z0 - 2.0f * f) / static_cast<float>(high);
	b.stamps.clear();
	for (int i = 0; i < across; ++i)
		for (int k = 0; k < high; ++k)
			b.stamps.push_back({ was[0].part, { 0.0f, y0 + f + w * (static_cast<float>(i) + 0.5f), z0 + f + h * (static_cast<float>(k) + 0.5f) } });
	b.tint = { 0.27f, 0.34f, 0.23f, 0.5f, 0.15f };
	for (float s : { -1.0f, 1.0f }) // bosses of beaten iron
	{
		const float x = m + s * d * 0.4f, o = m + s * d * 0.95f;
		Ring low = { { x, -w * 0.42f, -h * 0.42f }, { x, w * 0.42f, -h * 0.42f }, { x, w * 0.42f, h * 0.42f }, { x, -w * 0.42f, h * 0.42f } }, high4 = { { o, -w * 0.18f, -h * 0.18f }, { o, w * 0.18f, -h * 0.18f }, { o, w * 0.18f, h * 0.18f }, { o, -w * 0.18f, h * 0.18f } };
		b.block({ low, high4 }, false);
	}
	b.stamps = was;
	b.tint = kGreyTimber;
	b.box(x0, x1, y0, y0 + f, z0, z1, 0.12f);
	b.box(x0, x1, y1 - f, y1, z0, z1, 0.12f);
	b.box(x0 + 0.05f, x1 - 0.05f, y0 + f, y1 - f, z0, z0 + f);
	b.box(x0 + 0.05f, x1 - 0.05f, y0 + f, y1 - f, z1 - f, z1);
}

void barracks(Builder &b)
{
	beginChina(b);
	b.gives(6.0f, 25.0f, 17.0f);
	b.gives(-19.0f, -26.0f, 15.0f);
	b.gives(16.0f, -8.0f, 9.0f);
	const float g = 0.8f;
	b.tint = kYard;
	b.plates = 2.6f;
	b.plate(rect(-38.5f, 38.5f, -46.3f, 46.3f), 0.0f, g, 0.25f);
	b.plates = 1.25f;
	flagstones(b, { 33.6f, 40.6f, 0.0f }, { 0.0f, -8.1f, 0.0f }, 11, 7.6f, 7.9f, g);
	flagstones(b, { 25.4f, 41.4f, 0.0f }, { -8.5f, 0.0f, 0.0f }, 8, 7.9f, 7.0f, g);
	flagstones(b, { 24.6f, -23.6f, 0.0f }, { -9.2f, 0.0f, 0.0f }, 2, 8.7f, 12.4f, g);

	// The long house.
	const float hy = 26.3f, hx0 = -29.5f, hx1 = 27.5f;
	walls(b, rect(hx0, hx1, hy - 9.6f, hy + 9.6f), g, 8.4f, 17.0f);
	gable(b, hx0, hx1, hy, 9.6f, 17.0f, 6.6f, 2.6f, 2.2f);
	barredRow(b, { 21.5f, hy + 9.6f, 13.0f }, kOnLeft, { -4.4f, 0.0f, 0.0f }, 2);
	barredRow(b, { 11.0f, hy + 9.6f, 13.0f }, kOnLeft, { -4.4f, 0.0f, 0.0f }, 2);
	barredRow(b, { -7.6f, hy + 9.6f, 13.0f }, kOnLeft, { -4.4f, 0.0f, 0.0f }, 2);
	barredRow(b, { -18.0f, hy + 9.6f, 13.0f }, kOnLeft, { -4.4f, 0.0f, 0.0f }, 2);
	barredRow(b, { -20.0f, hy - 9.6f, 13.0f }, kFore, { 8.0f, 0.0f, 0.0f }, 6);
	for (float side : { -1.0f, 1.0f }) // lights in the roof
		for (float x : { 16.0f, -1.0f, -18.0f })
		{
			const V3 up = unit(V3{ 0.0f, -side * 9.6f, 6.6f }), right = side > 0.0f ? kOnLeft : kFore, at = { x, hy + side * 5.0f, 17.0f + 6.6f * (1.0f - 5.0f / 9.6f) + 0.95f };
			b.tint = kChinaIron;
			b.plaque(at, right, up, 6.4f, 5.2f, 0.75f, 0.25f);
			b.tint = { 0.12f, 0.22f, 0.21f, 0.12f };
			b.plaque(at + unit(cross(right, up)) * 0.75f, right, up, 5.0f, 3.9f, 0.06f);
			lit(b, at + unit(cross(right, up)) * 0.8f, right, up, 4.8f, 3.7f);
			b.tint = kChinaIron;
			b.plaque(at + unit(cross(right, up)) * 0.75f, right, up, 0.5f, 3.9f, 0.25f, 0.08f);
		}
	for (float side : { -1.0f, 1.0f }) // its ends: a star, a window, bars below
	{
		const float x = side > 0.0f ? hx1 : hx0;
		const V3 right = side > 0.0f ? kOnFront : kOnBack;
		b.tint = kSealRed;
		b.starOn({ x, hy, 15.4f }, right, kUp, 2.0f, 0.2f);
		barred(b, { x, hy + 5.6f, 13.0f }, right);
		barred(b, { x, hy - 5.6f, 13.0f }, right);
		b.tint = kChinaIron;
		b.plaque({ x + side * 1.0f, hy + 4.6f, 4.8f }, right, kUp, 6.0f, 3.8f, 0.3f, 0.1f);
		b.tint = kGrille;
		b.louvre({ x + side * 1.3f, hy + 4.6f, 4.8f }, right, kUp, 5.2f, 3.0f, 4, 0.2f);
		for (float y : { -12.0f, 12.0f })
			lantern(b, { x + side * 2.0f, hy + y, 15.9f }, 0.8f);
	}
	for (float x : { 26.5f, -31.8f }) // flags on the ridge
	{
		b.tint = kWhiteTin;
		b.turned({ x, hy, 24.8f }, { x, hy, 34.4f }, { { 0.0f, 0.6f }, { 0.04f, 0.6f }, { 0.05f, 0.24f }, { 0.97f, 0.18f }, { 0.97f, 0.34f }, { 1.0f, 0.12f } }, 6);
	}
	{
		static const char *const front[3] = { "BANNERB09", "BANNERB07", "BANNERB08" }, *const back[3] = { "BANNERB12", "BANNERB10", "BANNERB11" };
		hanging(b, { 26.5f, hy - 0.3f, 33.5f }, { 1.9f, 0.0f, 0.0f }, { 0.0f, 0.0f, -6.6f }, front);
		hanging(b, { -31.8f, hy - 0.3f, 33.5f }, { 1.9f, 0.0f, 0.0f }, { 0.0f, 0.0f, -6.6f }, back);
	}

	// The tower: eight sides, two roofs.
	const float tx = -19.0f, ty = -25.0f;
	walls(b, around(tx, ty, 16.2f), g, 8.4f, 15.0f);
	hipped(b, around(tx, ty, 16.2f), 15.0f, 5.0f, 2.6f, around(tx, ty, 10.6f));
	b.tint = kPlaster;
	b.loft({ flat(around(tx, ty, 10.6f), 18.6f), flat(around(tx, ty, 10.6f), 26.4f) }, false);
	hipped(b, around(tx, ty, 10.6f), 26.4f, 3.6f, 1.9f, {});
	for (int i = 0; i < 8; ++i)
	{
		const float a = 0.7853982f * static_cast<float>(i);
		const V3 out = { std::cos(a), std::sin(a), 0.0f }, right = { -out.y, out.x, 0.0f }, o = { tx, ty, 0.0f };
		for (float s : { -2.2f, 2.2f })
		{
			barred(b, o + out * 10.6f + right * s + kUp * 23.4f, right, 2.2f, 2.6f);
			if (i != 0 && i != 2)
				barred(b, o + out * 16.2f + right * (s * 1.5f) + kUp * 12.3f, right, 2.6f, 2.6f);
		}
		if (i == 1 || i == 3 || i == 5 || i == 7)
		{
			b.tint = kSealRed;
			b.starOn(o + out * 16.2f + kUp * 12.3f, right, kUp, 1.3f, 0.18f);
		}
	}
	ironDoor(b, { tx + 16.9f, ty, g }, kOnFront, 7.0f, 10.0f);
	ironDoor(b, { tx, ty + 16.9f, g }, kOnLeft, 7.0f, 10.0f);
	b.tint = { 0.26f, 0.32f, 0.17f, 0.9f, 0.0f, Cloth }; // the awning over the way out, a star on it
	{
		const V3 up = unit(V3{ -9.0f, 0.0f, 2.2f }), at = { 3.0f, ty, 13.6f };
		b.plaque(at, kOnFront, up, 15.8f, 10.6f, 0.3f, 0.1f);
		b.tint = kSealGreen; b.tint.r *= 0.35f; b.tint.g *= 0.35f; b.tint.b *= 0.35f;
		b.starOn(at + unit(cross(kOnFront, up)) * 0.3f, kOnFront, up, 2.7f, 0.05f);
		b.tint = kChinaIron;
		for (float y : { -7.3f, 7.3f })
			b.turned({ 7.4f, ty + y, g }, { 7.4f, ty + y, 12.6f }, { { 0.0f, 0.9f }, { 0.04f, 0.9f }, { 0.05f, 0.42f }, { 1.0f, 0.42f } }, 8);
	}
	b.tint = kChinaTin; // the covered way to the long house
	{
		const std::vector<Stamp> was = b.stamps;
		b.slab({ { -25.2f, 12.4f }, { -12.6f, 12.4f }, { -12.6f, 12.9f }, { -18.9f, 14.1f }, { -25.2f, 12.9f } }, -8.6f, 14.8f);
		b.tint = kChinaIron;
		for (float x : { -24.4f, -13.4f })
			for (float y : { -6.4f, 3.6f, 13.0f })
				bar(b, { x, y, g }, { x, y, 12.6f }, 0.36f);
		b.stamps = was;
	}
	// The mast and its two green cloths.
	b.tint = kChinaIron;
	b.turned({ tx + 1.8f, ty, 29.4f }, { tx + 1.8f, ty, 42.0f }, { { 0.0f, 1.2f }, { 0.05f, 1.2f }, { 0.07f, 0.42f }, { 0.96f, 0.34f }, { 0.97f, 0.55f }, { 1.0f, 0.2f } }, 8);
	bar(b, { tx + 1.8f, ty - 4.6f, 39.4f }, { tx + 1.8f, ty + 5.8f, 39.4f }, 0.24f);
	{
		static const char *const left[3] = { "BANNERB01", "BANNERB02", "BANNERB03" }, *const right[3] = { "BANNERB04", "BANNERB05", "BANNERB06" };
		hanging(b, { tx + 1.8f, -23.5f, 39.2f }, { 0.0f, 3.9f, 0.0f }, { 0.0f, 0.0f, -8.0f }, left, kSealGreen);
		hanging(b, { tx + 1.8f, -28.5f, 39.2f }, { 0.0f, 3.9f, 0.0f }, { 0.0f, 0.0f, -8.0f }, right, kSealGreen);
	}

	// Where they warm themselves: a basin of coals.
	const float fx = 16.8f, fy = -5.5f;
	b.tint = kGreyStone;
	b.loft({ flat(around(fx, fy, 8.8f), g - 0.2f), flat(around(fx, fy, 8.2f), g + 1.6f), flat(around(fx, fy, 7.0f), g + 1.8f), flat(around(fx, fy, 6.6f), g + 0.9f) }, false, false);
	b.tint = kGrille;
	++b.shape;
	b.face(flat(around(fx, fy, 6.8f), g + 0.9f));
	b.tint = kChinaIron;
	b.loft({ flat(around(fx, fy, 4.6f), g + 0.8f), flat(around(fx, fy, 5.8f), g + 4.0f), flat(around(fx, fy, 5.2f), g + 4.3f), flat(around(fx, fy, 4.3f), g + 3.2f) }, false, false);
	b.tint = { 0.14f, 0.10f, 0.08f, 0.95f, 0.0f, Earth };
	++b.shape;
	b.face(flat(around(fx, fy, 4.6f), g + 3.3f));
	b.tint = { 1.0f, 0.36f, 0.08f, 0.9f, 0.0f, Glow };
	for (int i = 0; i < 9; ++i)
	{
		const float a = 2.4f * static_cast<float>(i), q = 1.1f + 0.31f * static_cast<float>(i), s = 0.55f + 0.08f * static_cast<float>(i % 4);
		b.plate(around(fx + q * std::cos(a), fy + q * std::sin(a), s, 5, 40.0f * static_cast<float>(i)), g + 3.2f, g + 3.9f + 0.1f * static_cast<float>(i % 3), 0.15f);
	}
	// A rack of rifles.
	b.tint = kChinaIron;
	for (float x : { 14.0f, 26.6f })
	{
		b.box(x - 0.5f, x + 0.5f, -39.6f, -38.6f, g, 7.6f, 0.12f);
		bar(b, { x, -39.0f, 5.6f }, { x, -34.6f, g + 0.2f }, 0.28f);
	}
	b.box(13.2f, 27.4f, -39.5f, -38.7f, 6.6f, 7.4f, 0.12f);
	b.stamps.clear();
	for (int i = 0; i < 5; ++i)
		b.stamps.push_back({ b.part, { 2.4f * static_cast<float>(i), 0.0f, 0.0f } });
	b.tint = kBlack;
	bar(b, { 15.5f, -34.4f, g + 0.4f }, { 15.5f, -38.4f, 8.2f }, 0.2f);
	b.tint = { 0.34f, 0.18f, 0.09f, 0.6f, 0.0f, Wood };
	b.block({ { { 15.2f, -33.6f, g }, { 15.8f, -33.6f, g }, { 15.8f, -34.8f, g }, { 15.2f, -34.8f, g } }, { { 15.25f, -36.0f, 5.2f }, { 15.75f, -36.0f, 5.2f }, { 15.75f, -36.7f, 5.2f }, { 15.25f, -36.7f, 5.2f } } });
	b.use(b.tint);

	palings(b, { -37.4f, -45.2f, g }, { -37.4f, 45.2f, g });
	palings(b, { -37.4f, 45.2f, g }, { -2.0f, 45.2f, g });
	palings(b, { -2.0f, -45.2f, g }, { -37.4f, -45.2f, g });
	slogan(b, { -21.0f, 45.8f, 6.0f }, kOnLeft, kUp, 14.0f, 5.6f, "aop");
	slogan(b, { -38.0f, -8.0f, 6.4f }, kOnBack, kUp, 17.0f, 4.8f, "gsop", { 0.10f, 0.09f, 0.07f, 0.7f, 0.0f, Smooth });
}

// What is painted on the command centre's ramp tells whose it is.
enum Whose { Everyones, Infantry, Nuclear, Tanks };

void conyard(Builder &b, Whose whose)
{
	beginChina(b);
	b.gives(-24.0f, -40.0f, 17.0f);
	b.gives(-30.0f, 46.0f, 14.0f);
	b.gives(42.0f, -31.0f, 10.0f);
	const float g = 0.9f;
	b.tint = kYard;
	b.plates = 2.6f;
	b.plate(rect(-59.6f, 40.0f, -63.0f, 61.6f), 0.0f, g, 0.12f);
	b.plate({ { 40.0f, -63.0f }, { 59.0f, -63.0f }, { 59.0f, -1.0f }, { 40.0f, 9.5f } }, 0.0f, g, 0.12f);
	b.plates = 1.25f;
	flagstones(b, { 31.0f, 14.6f, 0.0f }, { -12.2f, 0.0f, 0.0f }, 5, 11.2f, 11.0f, g);
	flagstones(b, { 30.6f, 4.6f, 0.0f }, { -11.8f, 0.0f, 0.0f }, 1, 10.4f, 8.6f, g);
	flagstones(b, { -26.0f, 14.6f, 0.0f }, { -10.8f, 0.0f, 0.0f }, 2, 9.6f, 10.0f, g);
	grate(b, 17.4f, 20.2f, -8.6f, -4.0f, g, 3, 1);
	grate(b, -41.0f, -39.0f, -3.8f, 3.8f, g, 1, 5);

	// The great tower: field stone below, a railing round its first roof, the team's strip round the second.
	const float tx = -12.1f, ty = -25.5f;
	const V3 to = { tx, ty, 0.0f };
	walls(b, around(tx, ty, 27.6f), g, 9.6f, 18.4f);
	hipped(b, around(tx, ty, 27.6f), 17.8f, 4.2f, 3.2f, around(tx, ty, 24.0f), false);
	sheet(b, around(tx, ty, 24.1f), 21.95f, kShadeTin);
	balustrade(b, around(tx, ty, 23.3f), 21.9f, 4.1f, 0xaau);
	b.tint = kPlaster;
	b.loft({ flat(around(tx, ty, 18.8f), 21.0f), flat(around(tx, ty, 18.8f), 29.8f) }, false);
	hipped(b, around(tx, ty, 18.8f), 29.6f, 5.9f, 3.2f, around(tx, ty, 11.6f));
	sheet(b, around(tx, ty, 11.6f), 35.45f, kFelt);
	balustrade(b, around(tx, ty, 11.0f), 35.4f, 4.4f, 0u, 9.5f);
	for (int i = 0; i < 8; ++i)
	{
		const float a = 0.7853982f * static_cast<float>(i);
		const V3 out = { std::cos(a), std::sin(a), 0.0f }, right = { -out.y, out.x, 0.0f };
		for (float s : { -4.0f, 4.0f })
			barred(b, to + out * 18.8f + right * s + kUp * 26.0f, right, 2.5f, 3.3f);
		b.tint = kGold; // dashes round the roof
		++b.shape;
		for (int k = -2; k <= 2; ++k)
		{
			auto p = [&](float r, float x) { return to + out * r + right * (static_cast<float>(k) * 2.9f + x) + kUp * (30.3f + 5.2f * (22.0f - r) / 10.4f + 0.14f); };
			b.face({ p(19.3f, -0.85f), p(19.3f, 0.85f), p(18.4f, 0.85f), p(18.4f, -0.85f) });
		}
		if (i == 2)
			continue; // the door is there
		if (i & 1)
		{
			for (float s : { -8.6f, -5.0f, 5.0f, 8.6f })
				barred(b, to + out * 27.6f + right * s + kUp * 13.9f, right, 2.4f, 3.0f);
			b.tint = kSealRed;
			b.starOn(to + out * 27.6f + kUp * 13.8f, right, kUp, 2.6f, 0.25f);
		}
		else
			for (float s : { -6.0f, 0.0f, 6.0f })
				barred(b, to + out * 27.6f + right * s + kUp * 13.9f, right, 2.6f, 3.0f);
	}
	postedDoor(b, { tx, ty + 28.5f, g }, kOnLeft, 7.0f, 12.0f);
	b.tint = kGreyStone;
	b.box(tx - 6.6f, tx + 6.6f, ty + 28.6f, ty + 32.6f, g, g + 0.7f, 0.2f);
	for (float s : { -9.2f, 9.2f })
		lantern(b, { tx + s, ty + 31.0f, 17.0f });
	// The wireless on its roof.
	for (int i = 0; i < 2; ++i)
	{
		const float x = i ? -14.6f : -18.4f, y = i ? -30.6f : -24.4f, top = i ? 50.4f : 54.2f;
		b.tint = kChinaIron;
		b.box(x - 1.7f, x + 1.7f, y - 1.7f, y + 1.7f, 35.4f, 38.4f, 0.25f);
		b.louvre({ x + 1.7f, y, 36.9f }, kOnFront, kUp, 2.4f, 2.0f, 3, 0.15f);
		b.tint = kWhiteTin;
		b.turned({ x, y, 38.3f }, { x, y, top }, { { 0.0f, 0.6f }, { 0.05f, 0.6f }, { 0.06f, 0.32f }, { 0.5f, 0.28f }, { 0.5f, 0.2f }, { 1.0f, 0.12f } }, 6);
		b.tint = kChinaIron;
		for (float z : { 42.0f, 45.0f, 48.0f })
			bar(b, { x, y - 1.6f, z }, { x, y + 1.6f, z }, 0.12f);
	}
	b.tint = kChinaIron; // a hatch, a stove pipe
	b.box(-8.6f, -4.4f, -28.0f, -23.0f, 35.4f, 36.2f, 0.2f);
	b.turned({ -11.0f, -19.4f, 35.4f }, { -11.0f, -19.4f, 39.2f }, { { 0.0f, 0.7f }, { 0.75f, 0.7f }, { 0.75f, 1.2f }, { 1.0f, 0.3f } }, 8);

	// The gatehouse with three doors, a cloth over each.
	const float hx = 36.2f, hy = -23.6f;
	const V3 ho = { hx, hy, 0.0f };
	walls(b, around(hx, hy, 13.0f), g, 8.4f, 14.8f);
	hipped(b, around(hx, hy, 13.0f), 14.6f, 4.4f, 2.6f, {}, false);
	for (int i = 0; i < 8; ++i)
	{
		const float a = 0.7853982f * static_cast<float>(i);
		const V3 out = { std::cos(a), std::sin(a), 0.0f }, right = { -out.y, out.x, 0.0f };
		if (i == 0 || i == 2 || i == 6)
		{
			postedDoor(b, ho + out * 13.8f + kUp * g, right, 5.4f, 10.4f);
			awning(b, ho + out * 14.4f + kUp * g, right, 13.4f, 8.6f, 8.4f, i == 0 ? "g" : i == 2 ? "p" : "w");
			continue;
		}
		for (float s : { -2.7f, 2.7f })
			barred(b, ho + out * 13.0f + right * s + kUp * 11.6f, right, 2.3f, 2.6f);
	}
	b.tint = { 0.13f, 0.12f, 0.115f, 0.8f, 0.0f, Wood }; // the mast and its two green cloths
	b.turned({ 35.2f, -23.3f, 17.4f }, { 35.2f, -23.3f, 41.0f }, { { 0.0f, 1.3f }, { 0.04f, 1.3f }, { 0.05f, 0.55f }, { 0.96f, 0.45f }, { 0.97f, 0.7f }, { 1.0f, 0.3f } }, 8);
	bar(b, { 35.4f, -31.4f, 35.9f }, { 35.4f, -15.2f, 35.9f }, 0.4f);
	b.tint = { 0.66f, 0.56f, 0.30f, 0.9f, 0.0f, Smooth };
	bar(b, { 35.2f, -23.3f, 40.0f }, { 35.4f, -30.8f, 36.0f }, 0.12f);
	bar(b, { 35.2f, -23.3f, 40.0f }, { 35.4f, -15.8f, 36.0f }, 0.12f);
	{
		static const char *const left[3] = { "BANNERB01", "BANNERB02", "BANNERB03" }, *const right[3] = { "BANNERB04", "BANNERB05", "BANNERB06" };
		hanging(b, { 35.5f, -22.4f, 35.7f }, { 0.0f, 6.3f, 0.0f }, { 0.0f, 0.0f, -13.2f }, left, kSealGreen);
		hanging(b, { 35.5f, -30.5f, 35.7f }, { 0.0f, 6.3f, 0.0f }, { 0.0f, 0.0f, -13.2f }, right, kSealGreen);
	}

	// The garage: grey timbers at its mouth, two great stars on its roof.
	const float gy = 39.6f, gx0 = -36.0f, gx1 = 3.2f, half = 14.4f, top = 18.2f, rise = 6.4f;
	walls(b, { { gx1, gy + 12.0f }, { gx1, gy + half }, { gx0, gy + half }, { gx0, gy - half }, { gx1, gy - half }, { gx1, gy - 12.0f }, { gx0 + 2.4f, gy - 12.0f }, { gx0 + 2.4f, gy + 12.0f } }, g, 7.8f, top);
	sheet(b, rect(gx0 + 2.0f, gx1, gy - 12.4f, gy + 12.4f), g + 0.05f, kInside);
	gable(b, gx0, gx1, gy, half, top, rise, 2.3f, 2.6f);
	for (float s : { -1.0f, 1.0f })
		timber(b, { gx1 + 1.5f, gy + s * 13.2f, g }, top, 2.2f);
	b.tint = kGreyTimber;
	b.box(gx1 + 0.5f, gx1 + 2.5f, gy - half, gy + half, top - 0.3f, top + 1.5f, 0.15f);
	b.tint = kSealRed;
	b.starOn({ gx1 + 0.05f, gy, top + 3.6f }, kOnFront, kUp, 1.7f, 0.25f);
	for (float side : { -1.0f, 1.0f })
	{
		const V3 right = side > 0.0f ? kOnLeft : kFore, up = unit(V3{ 0.0f, -side * half, rise });
		for (float x : { -1.4f, -8.6f, -24.2f, -31.4f })
			barred(b, { x, gy + side * half, 13.2f }, right, 3.6f, 3.8f);
		b.tint = kSealRed;
		b.starOn({ -16.4f, gy + side * half, 13.2f }, right, kUp, 3.7f, 0.3f);
		roofStar(b, { -16.4f, gy + side * 8.2f, top + rise * (1.0f - 8.2f / half) + 0.95f }, right, up, 7.0f);
		b.tint = kGold; // flames along the eaves
		++b.shape;
		for (int i = 0; i < 12; ++i)
		{
			auto p = [&](float x, float d) { return V3{ gx0 - 0.4f + 3.62f * static_cast<float>(i) + x * -side, gy + side * d, top + rise * (1.0f - d / half) + 1.1f + (d > half ? 0.12f : 0.0f) }; };
			b.face({ p(-0.8f, 14.2f), p(0.9f, 14.0f), p(0.2f, 13.1f), p(-0.5f, 13.3f) });
			b.face({ p(-0.5f, 13.3f), p(0.2f, 13.1f), p(1.1f, 11.9f) });
		}
	}
	for (float y : { -6.0f, 6.0f })
		barred(b, { gx0, gy + y, 13.2f }, kOnBack, 3.6f, 3.8f);
	// The ramp, and whose it is.
	ramp(b, 5.8f, 48.0f, 26.6f, 52.4f, 1.5f, 6.4f);
	{
		const V3 at = { 30.8f, gy, 1.55f };
		if (whose == Everyones)
			medal(b, at, kLeft, kAft, 7.8f);
		else
		{
			const Tint dark = kSignBlack;
			auto painted = [&](const Line &shape) {
				b.tint = dark;
				b.plaque(at, kLeft, kAft, grown(shape, 0.45f), 0.08f);
				b.tint = kTeam;
				b.plaque(at + kUp * 0.08f, kLeft, kAft, shape, 0.1f);
			};
			if (whose == Infantry)
				painted({ { -11.2f, -2.9f }, { -9.8f, -3.2f }, { -5.4f, -0.8f }, { -4.3f, -0.9f }, { -5.4f, -4.2f }, { -3.5f, -4.4f }, { -2.2f, -0.9f }, { 0.2f, -0.9f }, { 1.0f, -3.4f }, { 2.6f, -5.4f }, { 4.5f, -4.4f }, { 3.2f, -2.8f }, { 2.7f, -0.8f }, { 6.8f, -0.6f }, { 7.0f, 0.0f }, { 11.4f, 0.1f }, { 11.4f, 1.0f }, { 10.8f, 1.0f }, { 10.6f, 2.1f }, { 9.7f, 2.1f }, { 9.6f, 1.0f }, { 6.8f, 1.4f }, { 1.6f, 1.6f }, { -0.8f, 2.4f }, { -4.2f, 2.0f }, { -6.0f, 1.2f }, { -11.2f, 0.9f } });
			else if (whose == Tanks)
				painted({ { -7.6f, -4.2f }, { 6.4f, -4.2f }, { 9.0f, -2.2f }, { 9.4f, -0.6f }, { 6.8f, 0.3f }, { 3.6f, 0.4f }, { 4.0f, 1.0f }, { 11.6f, 1.0f }, { 11.6f, 2.0f }, { 4.0f, 2.3f }, { 2.8f, 3.6f }, { -0.4f, 3.9f }, { -0.8f, 4.8f }, { -2.8f, 4.8f }, { -3.2f, 3.8f }, { -5.0f, 2.4f }, { -5.4f, 0.4f }, { -8.8f, 0.1f }, { -9.6f, -1.9f } });
			else
			{
				Line disc;
				for (int i = 0; i < 24; ++i)
					disc.push_back({ 9.9f * std::cos(0.2617994f * static_cast<float>(i)), 9.9f * std::sin(0.2617994f * static_cast<float>(i)) });
				b.tint = dark;
				b.plaque(at, kLeft, kAft, disc, 0.08f);
				b.tint = kTeam;
				circle(b, at.x, at.y, 9.4f, 1.3f, at.z + 0.14f, 24);
				Line hub;
				for (int i = 0; i < 8; ++i)
					hub.push_back({ 1.4f * std::cos(0.7853982f * static_cast<float>(i)), 1.4f * std::sin(0.7853982f * static_cast<float>(i)) });
				b.tint = { 0.47f, 0.44f, 0.41f, 0.88f, 0.0f, Smooth };
				for (P2 &p : disc) { p.x *= 0.79f; p.y *= 0.79f; }
				b.plaque(at + kUp * 0.02f, kLeft, kAft, disc, 0.09f);
				b.tint = kTeam;
				b.plaque(at + kUp * 0.11f, kLeft, kAft, hub, 0.1f);
				for (int k = 0; k < 3; ++k) // three blades
				{
					const float m = 1.5707963f + 2.0943951f * static_cast<float>(k);
					Line blade;
					for (float t : { -0.5f, 0.0f, 0.5f })
						blade.push_back({ 7.0f * std::cos(m + t), 7.0f * std::sin(m + t) });
					for (float t : { 0.5f, 0.0f, -0.5f })
						blade.push_back({ 2.5f * std::cos(m + t), 2.5f * std::sin(m + t) });
					b.tint = dark;
					b.plaque(at + kUp * 0.1f, kLeft, kAft, grown(blade, 0.4f), 0.05f);
					b.tint = kTeam;
					b.plaque(at + kUp * 0.14f, kLeft, kAft, blade, 0.09f);
				}
			}
		}
	}
	{
		static const char *const cloth[3] = { "HOUSECOLOR04", "HOUSECOLOR05", "HOUSECOLOR06" };
		static const float at[4] = { 12.7f, 16.9f, 20.8f, 24.5f };
		b.tint = kGreyStone;
		b.loft({ rectAt(10.6f, 14.6f, 56.9f, 60.9f, g - 0.1f), rectAt(11.2f, 14.0f, 57.5f, 60.3f, g + 1.8f) }, false);
		flag(b, 12.6f, 58.9f, g + 1.6f, 41.4f, 32.6f, 40.0f, at, cloth);
	}

	// The gate: two black posts, a beam with gold signs, the seal that swings under it.
	b.tint = { 0.13f, 0.125f, 0.12f, 0.85f, 0.0f, Wood };
	for (float y : { -40.4f, -60.6f })
	{
		for (int i = 0; i < 5; ++i) // blocks, one on the other
		{
			const float z = g + 2.9f * static_cast<float>(i), w = i & 1 ? 1.25f : 1.45f;
			b.box(55.2f - w, 55.2f + w, y - w, y + w, z, z + 2.9f, 0.3f);
		}
		b.tint = kGreyStone;
		b.box(52.9f, 57.5f, y - 2.3f, y + 2.3f, g, g + 1.0f, 0.3f);
		b.tint = { 0.13f, 0.125f, 0.12f, 0.85f, 0.0f, Wood };
	}
	b.box(53.9f, 56.5f, -64.0f, -37.0f, 14.8f, 21.0f, 0.4f);
	b.box(53.4f, 57.0f, -64.4f, -36.6f, 21.0f, 22.0f, 0.3f);
	for (float s : { -1.0f, 1.0f })
		slogan(b, { 55.2f + s * 1.3f, -50.5f, 17.9f }, s > 0.0f ? kOnFront : kOnBack, kUp, 23.6f, 5.0f, "gspwm", kSignBlack);
	{
		const Aside aside(b);
		b.on("OBJECT01", "OBJECT01");
		b.tint = kChinaIron;
		for (float y : { -52.0f, -49.0f })
			bar(b, { 55.2f, y, 12.6f }, { 55.2f, y, 15.0f }, 0.2f);
		medal(b, { 55.25f, -50.5f, 8.8f }, kOnFront, kUp, 5.4f, kSignBlack);
		medal(b, { 55.15f, -50.5f, 8.8f }, kOnBack, kUp, 5.4f, kSignBlack);
	}

	// The cistern the radar rises out of.
	b.tint = kRedLine;
	outline(b, -58.0f, -42.2f, -8.4f, 8.0f, g + 0.05f, 0.8f);
	walls(b, rect(-56.2f, -43.8f, -6.4f, 6.0f), g, 5.4f, 5.4f);
	b.tint = kPlaster;
	b.loft({ rectAt(-56.0f, -44.0f, -6.2f, 5.8f, 5.6f), rectAt(-55.6f, -44.4f, -5.8f, 5.4f, 10.0f), rectAt(-54.4f, -45.6f, -4.6f, 4.2f, 12.2f) }, false);
	b.tint = kChinaIron;
	b.plate(rect(-53.4f, -46.6f, -3.6f, 3.2f), 12.0f, 12.7f, 0.2f);
	b.tint = kGrille;
	b.box(-50.2f, -49.8f, -3.5f, 3.1f, 12.7f, 12.76f);

	// The generator behind the tower.
	b.aim({ -37.4f, -50.6f, g }, 0.0f, -45.0f);
	b.tint = kGreyStone;
	b.box(-7.0f, 7.0f, -4.2f, 4.2f, 0.0f, 0.7f, 0.2f);
	b.tint = kChinaIron;
	b.box(-6.2f, 6.2f, -3.2f, 3.0f, 0.7f, 6.6f, 0.35f);
	b.louvre({ -2.6f, -3.2f, 4.2f }, kFore, kUp, 6.0f, 3.6f, 6, 0.3f);
	b.box(-5.4f, 0.8f, -5.4f, -3.2f, 0.7f, 3.4f, 0.25f);
	b.tint = kTeam;
	b.box(-6.28f, 6.28f, -3.28f, 3.08f, 5.4f, 6.1f);
	b.tint = kShadeTin;
	b.box(-5.6f, -0.4f, -2.4f, 2.2f, 6.6f, 7.6f, 0.25f);
	b.level();
	fan(b, { -33.0f, -51.5f, 10.6f }, 2.4f, "FAN01", 3.6f);

	palings(b, { -58.9f, 61.0f, g }, { -13.8f, 61.0f, g });
	palings(b, { -58.9f, -62.4f, g }, { -58.9f, 61.0f, g });
	palings(b, { -14.0f, -62.4f, g }, { -58.9f, -62.4f, g });
	slogan(b, { -28.6f, 61.7f, 6.4f }, kOnLeft, kUp, 20.0f, 7.2f, "pwgs");
	slogan(b, { -39.0f, -63.1f, 6.4f }, kFore, kUp, 19.0f, 7.0f, "gswp");
	slogan(b, { -59.6f, 20.0f, 7.2f }, kOnBack, kUp, 21.0f, 4.8f, "pmgsw", kSignBlack);
	slogan(b, { -59.6f, -28.0f, 6.6f }, kOnBack, kUp, 11.0f, 6.0f, "wp");
	b.tint = kGreenPaint; // the letter box
	b.plaque({ -51.0f, 61.6f, 6.0f }, kOnLeft, kUp, 6.4f, 5.4f, 0.7f, 0.15f);
	b.tint = kGold;
	b.plaque({ -52.2f, 62.3f, 5.8f }, kOnLeft, kUp, 2.8f, 4.0f, 0.12f, 0.04f);
}
void conyardChina(Builder &b) { conyard(b, Everyones); }
void conyardInfantry(Builder &b) { conyard(b, Infantry); }
void conyardNuclear(Builder &b) { conyard(b, Nuclear); }
void conyardTanks(Builder &b) { conyard(b, Tanks); }

// The radar, as it waits under the cistern: a lattice tower, its head, three dishes, two rods.
void conyardRadar(Builder &b)
{
	beginChina(b);
	const float x = -50.0f, y = -0.2f;
	b.on("RADAR TOWER", "RADAR TOWER");
	b.tint = kChinaIron;
	for (float sx : { -1.0f, 1.0f })
		for (float sy : { -1.0f, 1.0f })
			bar(b, { x + sx * 2.0f, y + sy * 1.9f, -32.5f }, { x + sx * 2.0f, y + sy * 1.9f, -6.4f }, 0.36f);
	{
		const std::vector<Stamp> was = b.stamps;
		b.stamps.clear();
		for (int i = 0; i < 6; ++i)
			b.stamps.push_back({ was[0].part, { 0.0f, 0.0f, 4.3f * static_cast<float>(i) } });
		b.tint = kRailWhite; b.tint.r *= 0.8f; b.tint.g *= 0.8f; b.tint.b *= 0.82f;
		for (float s : { -1.0f, 1.0f })
		{
			bar(b, { x + s * 2.0f, y - 1.9f, -32.2f }, { x + s * 2.0f, y + 1.9f, -32.2f }, 0.2f);
			bar(b, { x - 2.0f, y + s * 1.9f, -32.2f }, { x + 2.0f, y + s * 1.9f, -32.2f }, 0.2f);
			bar(b, { x + s * 2.0f, y - s * 1.9f, -32.2f }, { x + s * 2.0f, y + s * 1.9f, -27.9f }, 0.17f);
			bar(b, { x + s * 2.0f, y + s * 1.9f, -32.2f }, { x - s * 2.0f, y + s * 1.9f, -27.9f }, 0.17f);
		}
		b.stamps = was;
	}
	b.on("RADAR PART01", "RADAR PART01"); // the head
	b.tint = kTin;
	b.loft({ rectAt(-51.4f, -48.6f, -1.6f, 1.4f, -7.0f), rectAt(-52.7f, -47.3f, -3.0f, 2.7f, -5.0f), rectAt(-52.7f, -47.3f, -3.0f, 2.7f, -0.4f), rectAt(-52.3f, -47.7f, -2.6f, 2.3f, 0.2f) });
	b.tint = kTeam;
	b.box(-52.85f, -47.15f, -3.15f, 2.85f, -1.7f, -0.8f);
	b.on("RADAR PART03", "RADAR PART03");
	b.tint = kChinaIron;
	b.loft({ rectAt(-53.6f, -48.4f, -3.1f, 2.5f, -5.6f), rectAt(-53.6f, -48.4f, -3.1f, 2.5f, -4.9f), rectAt(-53.2f, -48.8f, -2.7f, 2.1f, -4.6f) });
	b.on("RADAR PART02", "RADAR PART02");
	b.tint = kChinaIron;
	b.box(-53.4f, -52.6f, -1.5f, 1.2f, -4.6f, -1.6f, 0.12f);
	auto dish = [&](const char *joint, V3 at, float r, float deep) {
		b.on(joint, joint);
		b.tint = kDish;
		b.turned(at, at + kUp * deep, { { 0.0f, r * 0.25f }, { 0.12f, r * 0.62f }, { 0.55f, r * 0.9f }, { 1.0f, r }, { 1.0f, r * 0.94f }, { 0.65f, r * 0.84f }, { 0.25f, r * 0.55f }, { 0.12f, r * 0.05f } }, 12, false);
		b.tint = kChinaIron;
		for (int i = 0; i < 6; ++i)
		{
			const float a = 1.0471976f * static_cast<float>(i);
			const V3 out = { std::cos(a), std::sin(a), 0.0f };
			bar(b, at + out * (r * 0.2f) - kUp * 0.05f, at + out * (r * 0.97f) + kUp * (deep * 0.8f), 0.14f);
		}
		b.turned(at + kUp * (deep * 0.1f), at + kUp * (deep + 0.9f), { { 0.0f, 0.3f }, { 0.75f, 0.18f }, { 0.75f, 0.5f }, { 1.0f, 0.3f } }, 6);
	};
	dish("RADARDISH02", { -50.5f, -0.6f, -4.9f }, 6.1f, 2.7f);
	dish("RADARDISH03", { -51.2f, -1.2f, -8.8f }, 3.8f, 2.0f);
	dish("RADARDISH01", { -50.0f, 0.1f, 1.0f }, 3.8f, 1.9f);
	b.tint = kWhiteTin;
	b.on("ANTENNA01", "ANTENNA01");
	b.tint = kWhiteTin;
	b.turned({ -51.6f, -1.3f, -42.2f }, { -51.6f, -1.3f, -33.7f }, { { 0.0f, 0.4f }, { 0.1f, 0.4f }, { 0.12f, 0.24f }, { 1.0f, 0.12f } }, 6);
	b.on("ANTENNA02", "ANTENNA02");
	b.tint = kWhiteTin;
	b.turned({ -51.6f, 0.9f, -42.2f }, { -51.6f, 0.9f, -25.2f }, { { 0.0f, 0.4f }, { 0.05f, 0.4f }, { 0.06f, 0.24f }, { 1.0f, 0.12f } }, 6);
}
void conyardDoor(Builder &b)
{
	beginChina(b);
	b.on("GARAGE DOOR", "GARAGE DOOR");
	latticeLeaf(b, 2.9f, 3.9f, 27.4f, 51.6f, 0.3f, 17.8f, 9, 6);
}

// The war factory: a long eight-sided hall under two roofs, the forge beside it and the rail its scrap comes on.
void warFactory(Builder &b)
{
	beginChina(b);
	b.gives(-18.0f, -48.0f, 16.0f);
	b.gives(-43.0f, 47.0f, 8.0f);
	b.gives(14.0f, 2.0f, 10.0f);
	const float g = 0.9f;
	b.tint = kYard;
	b.plates = 2.6f;
	b.plate({ { -49.3f, -46.5f }, { -36.0f, -63.4f }, { 34.5f, -63.4f }, { 46.0f, -50.0f }, { 46.0f, -2.6f }, { 41.0f, 3.0f }, { -49.3f, 3.0f } }, 0.0f, g, 0.12f);
	b.plate({ { -49.3f, 3.0f }, { 41.0f, 3.0f }, { 56.0f, 7.0f }, { 56.0f, 15.0f }, { -49.3f, 15.0f } }, 0.0f, g, 0.12f);
	b.plate(rect(8.0f, 56.0f, 15.0f, 58.4f), 0.0f, g, 0.12f);
	b.plate(rect(-49.3f, 8.0f, 15.0f, 50.0f), 0.0f, g, 0.12f);
	b.plate({ { -49.3f, 50.0f }, { -10.0f, 50.0f }, { -17.0f, 58.4f }, { -49.3f, 58.4f } }, 0.0f, g, 0.12f);
	b.plates = 1.25f;
	b.tint = kRedLine;
	outline(b, -42.0f, -8.8f, 12.0f, 25.0f, g + 0.05f, 0.8f);

	// The hall. Its doors go into its front wall.
	const Line out = cut(-32.5f, 23.0f, -59.6f, 9.0f, 13.0f, 11.5f);
	const float d0 = -42.0f, d1 = -12.6f, wallTop = 27.9f;
	walls(b, { { 23.0f, d1 }, out[1], out[2], out[3], out[4], out[5], out[6], out[7], out[0], { 23.0f, d0 }, { 19.8f, d0 }, { 19.8f, -47.0f }, { 9.0f, -56.6f }, { -18.5f, -56.6f }, { -29.5f, -47.0f }, { -29.5f, -3.5f }, { -18.5f, 6.0f }, { 9.0f, 6.0f }, { 19.8f, -3.5f }, { 19.8f, d1 } }, g, 5.6f, wallTop, kFieldStone, kPlasterClean);
	b.tint = kPlaster;
	b.box(19.8f, 23.0f, d0, d1, 22.9f, wallTop);
	sheet(b, cut(-30.0f, 20.0f, -57.0f, 6.4f, 11.0f, 9.5f), g + 0.05f, kInside);
	sheet(b, cut(-30.0f, 20.0f, -57.0f, 6.4f, 11.0f, 9.5f), wallTop - 0.3f, kInside, true);
	hipped(b, out, 27.4f, 6.8f, 3.8f, cut(-25.2f, 16.0f, -53.2f, 2.8f, 9.0f, 7.8f));
	sheet(b, cut(-25.3f, 16.1f, -53.3f, 2.9f, 9.0f, 7.8f), 34.1f, kShadeTin);
	balustrade(b, cut(-24.4f, 15.2f, -52.4f, 2.0f, 8.8f, 7.6f), 34.1f, 4.4f, 0x55u, 9.5f, 2.0f);
	const Line upper = cut(-18.6f, 10.0f, -46.0f, -4.6f, 6.0f, 5.4f);
	b.tint = kPlaster;
	b.loft({ flat(upper, 33.6f), flat(upper, 38.4f) }, false);
	hipped(b, upper, 38.0f, 4.1f, 1.9f, cut(-14.2f, 5.6f, -41.6f, -9.0f, 4.0f, 3.6f), false);
	sheet(b, cut(-14.3f, 5.7f, -41.7f, -8.9f, 4.0f, 3.6f), 42.0f, kFelt);
	balustrade(b, cut(-13.6f, 5.0f, -41.0f, -9.6f, 4.0f, 3.6f), 42.0f, 3.2f, 0x44u, 9.0f, 1.5f);
	for (float y : { -36.0f, -32.6f, -27.0f, -23.6f, -18.0f, -14.6f })
	{
		barred(b, { 10.0f, y, 36.1f }, kOnFront, 2.0f, 2.8f);
		barred(b, { -18.6f, y, 36.1f }, kOnBack, 2.0f, 2.8f);
	}
	for (float x : { -9.6f, -6.4f, -2.2f, 1.0f })
	{
		barred(b, { x, -4.6f, 36.1f }, kOnLeft, 2.0f, 2.8f);
		barred(b, { x, -46.0f, 36.1f }, kFore, 2.0f, 2.8f);
	}
	for (int i : { 0, 2, 4, 6 }) // the cut corners: two windows low, a star high
	{
		const P2 p = out[static_cast<size_t>((i + 1) % 8)], q = out[static_cast<size_t>((i + 2) % 8)];
		const V3 way = { q.x - p.x, q.y - p.y, 0.0f }, m = { (p.x + q.x) * 0.5f, (p.y + q.y) * 0.5f, 0.0f }, right = unit(way);
		for (float s : { -3.6f, 3.6f })
			barred(b, m + right * s + kUp * 11.6f, right, 3.4f, 4.6f);
		b.tint = kSealRed;
		b.starOn(m + kUp * 20.6f, right, kUp, 3.0f, 0.3f);
	}
	b.tint = kSealRed;
	b.starOn({ -3.4f, 9.0f, 22.2f }, kOnLeft, kUp, 3.0f, 0.3f);
	barredRow(b, { -15.0f, 9.0f, 12.0f }, kOnLeft, { -5.0f, 0.0f, 0.0f }, 1, 3.4f, 4.6f);
	for (float y : { d0 - 1.2f, d1 + 1.2f }) // timbers beside the doors
	{
		b.tint = kGreyTimber;
		b.box(23.0f, 24.4f, y - 1.2f, y + 1.2f, g, 23.6f, 0.15f);
	}
	b.box(23.0f, 24.6f, d0 - 3.2f, d1 + 3.2f, 23.4f, 25.0f, 0.15f);
	// The way in for scrap: a steel mouth in the left wall.
	const float mx0 = -8.4f, mx1 = 3.6f, mz0 = 5.6f, mz1 = 18.2f;
	b.tint = kBore;
	b.plaque({ (mx0 + mx1) * 0.5f, 9.0f, (mz0 + mz1) * 0.5f }, kOnLeft, kUp, mx1 - mx0, mz1 - mz0, 0.05f);
	b.tint = kShadeTin;
	b.box(mx0 - 1.0f, mx0, 8.8f, 13.0f, mz0 - 0.8f, mz1 + 0.8f, 0.15f);
	b.box(mx1, mx1 + 1.0f, 8.8f, 13.0f, mz0 - 0.8f, mz1 + 0.8f, 0.15f);
	b.box(mx0, mx1, 8.8f, 13.0f, mz0 - 0.8f, mz0, 0.1f);
	b.tint = kChinaIron;
	b.box(mx0 - 1.2f, mx1 + 1.2f, 8.8f, 13.6f, mz1, mz1 + 1.0f, 0.15f);
	// Coolers on the roof.
	b.tint = kTin;
	b.box(-4.4f, 0.8f, -37.4f, -32.0f, 41.9f, 45.3f, 0.25f);
	b.louvre({ 0.8f, -34.7f, 43.4f }, kOnFront, kUp, 4.0f, 2.6f, 4, 0.25f);
	b.louvre({ -1.8f, -32.0f, 43.4f }, kOnLeft, kUp, 4.0f, 2.6f, 4, 0.25f);
	for (int i = 0; i < 3; ++i)
	{
		const float y = -28.8f + 3.9f * static_cast<float>(i);
		b.tint = kChinaIron;
		b.box(-3.4f, -0.2f, y - 1.7f, y + 1.7f, 41.9f, 43.7f, 0.2f);
		vent(b, -1.8f, y, 43.7f, 2.6f, 2.8f, 4);
	}
	// The lean-to behind.
	b.tint = kFieldStone;
	b.loft({ rectAt(-43.4f, -31.0f, -42.4f, -8.2f, g - 0.2f), rectAt(-42.8f, -31.0f, -41.8f, -8.8f, 4.0f) }, false, false);
	b.tint = kPlaster;
	b.slab({ { -42.4f, 4.0f }, { -31.0f, 4.0f }, { -31.0f, 21.6f }, { -42.4f, 8.6f } }, -41.4f, -9.2f);
	b.tint = kRoofBoards;
	b.slab({ { -44.6f, 6.4f }, { -31.0f, 21.8f }, { -31.0f, 23.0f }, { -45.2f, 7.0f } }, -43.0f, -7.6f);
	b.tint = kRoofEdge;
	for (float y : { -43.3f, -7.3f })
		b.slab({ { -45.2f, 6.0f }, { -31.0f, 22.0f }, { -31.0f, 23.5f }, { -45.6f, 7.3f } }, y - 0.35f, y + 0.35f);
	b.box(-45.9f, -45.0f, -43.6f, -7.0f, 5.8f, 7.4f, 0.1f);

	// The porch: tin on two piers, a dark star on it.
	const float py = -27.3f;
	b.tint = kPaleTin;
	b.slab({ { 21.5f, 26.4f }, { 34.2f, 24.0f }, { 34.2f, 24.6f }, { 21.5f, 27.0f } }, py - 23.0f, py + 23.0f);
	b.tint = kChinaIron;
	b.box(33.6f, 34.7f, py - 23.3f, py + 23.3f, 23.4f, 24.9f, 0.12f);
	{
		const V3 up = unit(V3{ -12.7f, 0.0f, 2.4f }), at = { 29.8f, py, 25.52f };
		b.tint = kSignBlack;
		++b.shape;
		for (int i = 0; i < 16; ++i)
		{
			auto p = [&](int k, float r) { const float a = 0.3926991f * static_cast<float>(k); return at + kLeft * (r * std::cos(a)) + up * (r * std::sin(a)) + unit(cross(kLeft, up)) * 0.1f; };
			b.face({ p(i, 3.2f), p(i, 3.9f), p(i + 1, 3.9f), p(i + 1, 3.2f) });
		}
		b.starOn(at, kLeft, up, 2.7f, 0.12f);
	}
	for (float s : { -1.0f, 1.0f })
	{
		const float y = py + s * 19.4f;
		b.tint = kFieldStone;
		b.loft({ rectAt(26.4f, 33.4f, y - 3.4f, y + 3.4f, g - 0.2f), rectAt(27.0f, 32.8f, y - 2.8f, y + 2.8f, 12.6f) }, false);
		b.tint = kPlaster;
		b.box(27.5f, 32.3f, y - 2.3f, y + 2.3f, 12.4f, 24.3f);
	}
	ramp(b, 24.6f, 49.6f, d0 + 0.6f, d1 - 0.6f, 1.4f, 7.0f);
	medal(b, { 40.8f, py, 1.45f }, kLeft, kAft, 6.8f);

	// The pit where machines are mended, a star of green plates with a grate.
	b.tint = kRamp; b.tint.r = 0.45f; b.tint.g = 0.445f; b.tint.b = 0.41f;
	b.plates = 2.2f;
	b.loft({ rectAt(14.8f, 48.0f, 14.6f, 65.9f, 0.0f), rectAt(15.4f, 47.4f, 15.2f, 62.6f, 1.4f) }, false);
	b.plates = 1.25f;
	b.tint = kRedLine;
	outline(b, 17.4f, 45.4f, 17.2f, 61.0f, 1.45f, 0.9f);
	b.tint = kArmyGreen;
	b.plate(cut(20.6f, 42.0f, 28.0f, 49.4f, 4.6f, 4.6f), 1.3f, 1.8f, 0.2f);
	grate(b, 25.4f, 37.2f, 32.8f, 44.6f, 1.8f, 7, 5);
	grate(b, 49.4f, 52.2f, 11.4f, 55.0f, g, 1, 26);

	// Iron plates laid under the rail.
	b.tint = { 0.27f, 0.28f, 0.31f, 0.5f, 0.4f, Painted, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f };
	b.plate(rect(-6.8f, 2.6f, 10.6f, 42.6f), g - 0.1f, g + 0.3f);
	b.plate(rect(-14.8f, -6.8f, 33.4f, 42.6f), g - 0.1f, g + 0.3f);
	b.tint = kSlab;
	for (const Line &kerb : { rect(-7.6f, -6.8f, 10.6f, 33.4f), rect(2.6f, 3.4f, 10.6f, 43.4f), rect(-14.8f, 2.6f, 42.6f, 43.4f), rect(-14.8f, -7.6f, 32.6f, 33.4f) })
		b.plate(kerb, g - 0.1f, g + 0.6f);

	// The forge.
	const float fx = -33.2f, fy = 41.4f;
	walls(b, around(fx, fy, 12.6f), g, 13.0f, 13.0f);
	hipped(b, around(fx, fy, 12.6f), 12.8f, 3.6f, 2.0f, around(fx, fy, 9.0f), false);
	b.tint = kPlaster;
	b.loft({ flat(around(fx, fy, 8.4f), 15.0f), flat(around(fx, fy, 8.4f), 22.6f) }, false);
	hipped(b, around(fx, fy, 8.4f), 22.2f, 6.0f, 1.9f, {}, false);
	for (int i = 0; i < 8; ++i)
	{
		const float a = 0.7853982f * static_cast<float>(i);
		const V3 dir = { std::cos(a), std::sin(a), 0.0f };
		barred(b, V3{ fx, fy, 19.2f } + dir * 8.4f, { -dir.y, dir.x, 0.0f }, 2.2f, 3.4f);
	}
	b.tint = kTin;
	b.turned({ fx, fy, 22.8f }, { fx, fy, 37.4f }, { { 0.0f, 4.7f }, { 0.3f, 4.5f }, { 0.33f, 3.6f }, { 1.0f, 3.6f } }, 12, false);
	b.tint = kTeam;
	b.turned({ fx, fy, 36.6f }, { fx, fy, 41.4f }, { { 0.0f, 3.65f }, { 0.02f, 3.95f }, { 0.98f, 3.95f }, { 1.0f, 3.7f }, { 1.0f, 3.1f }, { 0.4f, 3.0f } }, 12, false);
	b.tint = kBore;
	b.plate(around(fx, fy, 3.2f, 12), 38.0f, 38.6f);
	// Its mouth: brick cheeks, a tin roof, the fire.
	const float my = 38.7f;
	b.tint = kPlaster;
	for (float s : { -1.0f, 1.0f })
		b.box(-27.0f, -15.2f, my + s * 7.1f - 1.0f, my + s * 7.1f + 1.0f, 5.0f, 19.9f);
	b.tint = kFieldStone;
	b.loft({ rectAt(-27.0f, -13.8f, my - 8.9f, my + 8.9f, g - 0.2f), rectAt(-27.0f, -14.6f, my - 8.4f, my + 8.4f, 5.4f) }, false);
	b.tint = kShadeTin;
	b.box(-20.4f, -14.4f, my - 6.1f, my + 6.1f, 5.2f, 6.3f, 0.12f);
	b.tint = kGrille;
	b.box(-15.4f, -14.2f, my - 6.2f, my - 5.4f, 5.4f, 19.9f, 0.1f);
	b.box(-15.4f, -14.2f, my + 5.4f, my + 6.2f, 5.4f, 19.9f, 0.1f);
	b.tint = kPaleTin;
	b.slab({ { -28.0f, 21.0f }, { -14.1f, 19.6f }, { -14.1f, 20.2f }, { -28.0f, 21.6f } }, my - 9.0f, my + 9.0f);
	b.tint = kSignBlack;
	b.starOn({ -18.0f, my, 20.65f }, kLeft, unit(V3{ -14.6f, 0.0f, 1.4f }), 2.6f, 0.12f);
	b.tint = { 0.16f, 0.06f, 0.03f, 0.95f, 0.0f, Smooth };
	b.box(-22.6f, -19.6f, my - 6.1f, my + 6.1f, 5.2f, 19.8f);
	{
		const Aside aside(b);
		b.on("GLOW", "GLOW", "GLOW");
		b.tint = { 1.0f, 0.46f, 0.08f, 0.9f, 0.0f, Glow };
		b.plaque({ -19.6f, my, 13.0f }, kOnFront, kUp, 12.0f, 13.2f, 0.1f);
		b.tint = { 1.0f, 0.78f, 0.28f, 0.9f, 0.0f, Glow };
		for (float s : { -1.0f, 1.0f }) // it shines on the cheeks
			b.plaque({ -17.6f, my + s * 6.1f, 12.6f }, s > 0.0f ? kFore : kOnLeft, kUp, 4.0f, 11.6f, 0.06f);
		b.plaque({ -19.5f, my, 11.4f }, kOnFront, kUp, { { -4.4f, -5.0f }, { 4.4f, -5.0f }, { 4.0f, -0.4f }, { 2.4f, 2.6f }, { 1.2f, 0.8f }, { -0.4f, 4.6f }, { -1.8f, 1.2f }, { -3.0f, 2.8f }, { -4.2f, -0.6f } }, 0.12f);
	}
	// The rail the baskets hang on.
	b.tint = kRailWhite;
	pipe(b, { { -2.6f, 6.0f, 16.6f }, { -2.6f, 31.6f, 16.6f }, { -3.6f, 35.2f, 16.6f }, { -6.2f, 37.8f, 16.6f }, { -9.8f, 38.7f, 16.6f }, { -21.0f, 38.7f, 16.6f } }, 0.55f, 8);
	b.tint = kChinaIron;
	for (V3 at : { V3{ -2.6f, 16.0f, 16.6f }, V3{ -2.6f, 24.0f, 16.6f }, V3{ -2.6f, 30.6f, 16.6f } })
		b.turned(at - kLeft * 0.5f, at + kLeft * 0.5f, { { 0.0f, 0.85f }, { 1.0f, 0.85f } }, 8);
	b.box(1.6f, 2.6f, 36.2f, 37.2f, g, 18.4f, 0.15f); // a gallows at the bend
	bar(b, { 2.1f, 36.7f, 18.0f }, { -4.6f, 36.4f, 18.0f }, 0.34f);
	bar(b, { -4.6f, 36.4f, 18.2f }, { -4.6f, 36.3f, 16.4f }, 0.26f);
	bar(b, { 2.1f, 36.7f, 14.0f }, { -1.6f, 36.6f, 18.0f }, 0.26f);

	palings(b, { -48.6f, 57.8f, g }, { -32.0f, 57.8f, g });
	palings(b, { -48.6f, -46.0f, g }, { -48.6f, 57.8f, g });
	palings(b, { -36.4f, -62.0f, g }, { -48.6f, -46.0f, g });
	palings(b, { -8.0f, -62.4f, g }, { -36.4f, -62.0f, g });
	slogan(b, { -49.3f, 24.0f, 6.8f }, kOnBack, kUp, 21.0f, 6.2f, "wpgs");
}
// The crane by the pit; at work its hook swings a little.
void warCrane(Builder &b, float swing)
{
	beginChina(b);
	b.on("MESH07", "MESH07");
	b.tint = kArmyGreen;
	b.loft({ rectAt(47.0f, 50.2f, 21.4f, 26.2f, 1.0f), rectAt(47.4f, 49.8f, 22.4f, 25.2f, 21.0f) });
	for (float s : { -1.0f, 1.0f })
		b.block({ { { 46.9f, 23.8f + s * 5.2f, 1.0f }, { 50.0f, 23.8f + s * 5.2f, 1.0f }, { 50.0f, 23.8f + s * 3.4f, 1.0f }, { 46.9f, 23.8f + s * 3.4f, 1.0f } }, { { 47.6f, 23.8f + s * 1.7f, 11.0f }, { 49.7f, 23.8f + s * 1.7f, 11.0f }, { 49.7f, 23.8f + s * 0.8f, 11.0f }, { 47.6f, 23.8f + s * 0.8f, 11.0f } } });
	Tint boom = { 0.66f, 0.47f, 0.10f, 0.55f, 0.0f, Painted, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f };
	b.tint = boom;
	b.block({ { { 49.6f, 22.2f, 21.2f }, { 49.6f, 25.4f, 21.2f }, { 49.6f, 25.4f, 25.0f }, { 49.6f, 22.2f, 25.0f } }, { { 34.0f, 22.4f, 21.6f }, { 34.0f, 25.2f, 21.6f }, { 34.0f, 25.2f, 24.6f }, { 34.0f, 22.4f, 24.6f } }, { { 19.4f, 22.9f, 22.4f }, { 19.4f, 24.7f, 22.4f }, { 19.4f, 24.7f, 24.2f }, { 19.4f, 22.9f, 24.2f } } });
	b.tint = kGrille;
	b.box(19.0f, 21.0f, 22.7f, 24.9f, 22.2f, 24.4f, 0.15f);
	b.tint = kGunmetal;
	b.box(32.2f, 33.8f, 22.2f, 25.4f, 21.4f, 24.8f, 0.15f);
	for (float s : { -0.9f, 0.9f })
		bar(b, { 47.6f, 23.8f + s, 13.4f }, { 38.4f, 23.8f + s, 22.0f }, 0.3f);
	b.on("GEAR01", "GEAR01");
	b.tint = kGunmetal;
	b.turned({ 50.1f, 25.3f, 3.4f }, { 51.7f, 25.3f, 3.4f }, { { 0.0f, 2.0f }, { 0.08f, 2.25f }, { 0.92f, 2.25f }, { 1.0f, 2.0f } }, 12);
	b.stamps = { { b.part } };
	++b.shape;
	for (int i = 0; i < 12; ++i)
	{
		const float a = 0.5235988f * static_cast<float>(i);
		const V3 o = { 0.0f, std::cos(a), std::sin(a) }, t = { 0.0f, -std::sin(a), std::cos(a) }, m = { 50.3f, 25.3f, 3.4f }, x = { 1.2f, 0.0f, 0.0f };
		auto ring = [&](float r, float w) { return Ring{ m + o * r - t * w, m + o * r + t * w, m + o * r + t * w + x, m + o * r - t * w + x }; };
		b.block({ ring(2.15f, 0.42f), ring(2.8f, 0.26f) }, false);
	}
	b.tint = kRailWhite;
	b.turned({ 51.6f, 25.3f, 3.4f }, { 52.0f, 25.3f, 3.4f }, { { 0.0f, 0.9f }, { 1.0f, 0.7f } }, 8);
	b.on("MESH10", "MESH10"); // the cabin's cage
	b.tint = kGreenPaint; b.tint.r = 0.45f; b.tint.g = 0.50f; b.tint.b = 0.40f;
	const Line cage = around(48.65f, 23.8f, 2.8f, 6);
	for (size_t i = 0; i < 6; ++i)
	{
		const V3 p = { cage[i].x, cage[i].y, 19.9f }, q = { cage[(i + 1) % 6].x, cage[(i + 1) % 6].y, 19.9f }, h = { 0.0f, 0.0f, 5.2f };
		bar(b, p, p + h, 0.24f);
		bar(b, p, q, 0.24f);
		bar(b, p, q + h, 0.15f);
		bar(b, p + h * 0.5f, q + h * 0.5f, 0.17f);
	}
	b.on("HOUSECOLOR03", "HOUSECOLOR03");
	b.tint = kTeam;
	b.loft({ flat(around(48.5f, 23.7f, 4.3f, 6), 25.0f), flat(around(48.5f, 23.7f, 4.7f, 6), 25.2f), flat(around(48.5f, 23.7f, 4.5f, 6), 25.7f), flat(around(48.5f, 23.7f, 1.2f, 6), 27.0f) });
	const float hy = 23.1f + swing;
	b.on("CABLE01", "CABLE01");
	b.tint = kBlack;
	for (float s : { -0.35f, 0.35f })
		bar(b, { 33.0f + s, 24.1f, 21.8f }, { 33.0f + s, hy, 13.8f }, 0.14f);
	b.on("HOUSECOLOR02", "HOUSECOLOR02");
	b.tint = kTeam;
	b.loft({ flat(around(33.0f, hy, 1.0f, 6), 12.1f), flat(around(33.0f, hy, 1.65f, 6), 12.7f), flat(around(33.0f, hy, 1.65f, 6), 14.3f), flat(around(33.0f, hy, 0.8f, 6), 15.2f) });
	for (int i = 0; i < 2; ++i)
	{
		const float s = i ? -1.0f : 1.0f, y = hy + (swing > 0.0f ? 0.1f : -0.25f);
		b.on(i ? "HOOK02" : "HOOK01", i ? "HOOK02" : "HOOK01");
		b.tint = kSteel;
		auto ring = [&](float x, float z, float t) { return Ring{ { 33.0f + s * (x - t), y - 0.6f, z }, { 33.0f + s * (x + t), y - 0.6f, z }, { 33.0f + s * (x + t), y + 0.6f, z }, { 33.0f + s * (x - t), y + 0.6f, z } }; };
		b.block({ ring(0.7f, 13.6f, 0.5f), ring(2.6f, 12.6f, 0.55f), ring(3.4f, 11.0f, 0.4f), ring(3.1f, 9.4f, 0.35f), ring(2.0f, 8.2f, 0.12f) });
	}
}
void warCraneIdle(Builder &b) { warCrane(b, 0.0f); }
void warCraneBusy(Builder &b) { warCrane(b, 1.5f); }
// Baskets of scrap, each on its hook.
void warBaskets(Builder &b)
{
	beginChina(b);
	static const struct { const char *joint; V3 at; float turn; } four[4] = { { "BASKET01", { -17.7f, 38.7f, 15.2f }, 0.0f }, { "BASKET02", { -3.4f, 35.0f, 15.2f }, -60.0f }, { "BASKET03", { -2.75f, 16.7f, 15.2f }, -90.0f }, { "BASKET04", { -10.6f, 15.7f, -48.5f }, 0.0f } };
	for (int i = 0; i < 4; ++i)
	{
		b.on(four[i].joint, four[i].joint);
		b.aim(four[i].at, 0.0f, four[i].turn);
		if (i == 3) // it lies tipped, where nobody sees it
		{
			b.az = { -0.52f, 0.75f, 0.41f };
			b.ay = unit(cross(b.az, kFore));
			b.ax = cross(b.ay, b.az);
		}
		b.tint = kArmyGreen;
		b.loft({ rectAt(-2.4f, 2.4f, -2.4f, 2.4f, -7.4f), rectAt(-2.7f, 2.7f, -2.7f, 2.7f, -2.9f), rectAt(-2.3f, 2.3f, -2.3f, 2.3f, -2.9f), rectAt(-2.2f, 2.2f, -2.2f, 2.2f, -3.8f) }, true, false);
		b.tint = kChinaIron;
		b.frame(-2.85f, 2.85f, -2.85f, 2.85f, -3.1f, 0.5f, 0.4f);
		b.tint = kChinaTin; b.tint.kind = Scrap; // scrap
		b.plate(rect(-2.25f, 2.25f, -2.25f, 2.25f), -3.9f, -3.3f);
		b.tint = kGunmetal;
		bar(b, { -2.0f, -1.6f, -3.4f }, { 1.6f, 1.2f, -1.7f }, 0.35f);
		bar(b, { 1.9f, -1.8f, -3.4f }, { -0.6f, 1.9f, -2.0f }, 0.3f);
		b.tint = kRust;
		b.turned({ -1.4f, 1.5f, -3.4f }, { -0.7f, 0.7f, -2.0f }, { { 0.0f, 0.9f }, { 1.0f, 0.9f } }, 8);
		b.box(0.2f, 1.9f, -0.5f, 0.6f, -3.4f, -2.3f, 0.1f);
		b.tint = kChinaIron;
		for (float x : { -2.6f, 2.6f })
			for (float y : { -2.6f, 2.6f })
				bar(b, { x, y, -2.8f }, { 0.0f, 0.0f, -0.3f }, 0.13f);
		b.box(-0.5f, 0.5f, -0.35f, 0.35f, -0.6f, 0.9f, 0.12f);
	}
}
void warDoors(Builder &b)
{
	beginChina(b);
	b.on("DOOR01", "DOOR01");
	latticeLeaf(b, 20.4f, 22.4f, -42.0f, -27.35f, 1.4f, 22.7f, 5, 7);
	b.on("DOOR02", "DOOR02");
	latticeLeaf(b, 20.4f, 22.4f, -27.25f, -12.6f, 1.4f, 22.7f, 5, 7);
}

// The airfield: a hall open to the front under one broad roof, two strips, a tower, a store, a pad.
void airfield(Builder &b)
{
	beginChina(b);
	b.gives(-60.0f, -48.0f, 19.0f);
	b.gives(-62.0f, 10.0f, 15.0f);
	b.gives(-14.0f, 56.0f, 12.0f);
	const float g = 0.35f;
	// The ground: the apron, two strips, the way between them, the store's yard, the pad.
	b.tint = kApron;
	b.plates = 3.2f;
	b.plate(rect(-80.6f, -30.0f, -67.6f, 29.6f), -0.6f, g - 0.05f, 0.1f);
	b.plate(rect(-30.0f, -1.0f, -67.6f, 29.6f), -0.6f, g - 0.05f, 0.1f);
	b.plate(rect(-1.0f, 21.6f, -30.6f, -6.8f), -0.6f, g - 0.05f, 0.1f);
	b.tint = kYard;
	b.plate(rect(-33.8f, 7.4f, 29.8f, 76.4f), -0.6f, g - 0.05f, 0.12f);
	const float strip[2][2] = { { -6.8f, 26.4f }, { -64.0f, -30.6f } };
	for (int i = 0; i < 2; ++i)
	{
		const float y0 = strip[i][0], y1 = strip[i][1], m = (y0 + y1) * 0.5f, side = i ? -1.0f : 1.0f, edge = i ? y0 : y1;
		b.plates = 2.6f;
		b.tint = kApron; b.tint.r *= 0.92f; b.tint.g *= 0.92f; b.tint.b *= 0.94f;
		b.loft({ rectAt(-1.6f, 82.5f, y0, y1, -0.6f), rectAt(-1.0f, 82.2f, y0 + 0.2f, y1 - 0.2f, g) }, false);
		b.plates = 1.25f;
		const float z = g + 0.05f;
		b.tint = kYellowLine;
		outline(b, -0.6f, 81.8f, y0 + 0.6f, y1 - 0.6f, z, 0.8f);
		stripe(b, 72.6f, 73.4f, y0 + 1.4f, y1 - 1.4f, z);
		stripe(b, 7.6f, 8.4f, y0 + 1.4f, y1 - 1.4f, z);
		warned(b, 73.4f, 81.0f, y0 + 1.6f, y1 - 1.6f, z, kYellowLine, 1.6f);
		warned(b, 0.2f, 7.6f, y0 + 1.6f, y1 - 1.6f, z, kYellowLine, 1.6f);
		b.tint = kWhiteLine;
		b.stamps.clear();
		for (int k = 0; k < 6; ++k)
			for (float y : { m - 8.2f, m + 8.2f })
				b.stamps.push_back({ b.part, { 10.6f + 10.4f * static_cast<float>(k), y, 0.0f } });
		stripe(b, 0.0f, 7.4f, -0.4f, 0.4f, z);
		b.stamps = { { b.part } };
		b.tint = { 0.30f, 0.29f, 0.265f, 0.9f, 0.0f, Marking, 0.42f, 0.41f, 0.37f }; // rubber left behind
		for (float y : { m - 2.6f, m + 2.6f })
			stripe(b, 12.0f, 60.0f, y - 0.7f, y + 0.7f, z);
		b.tint = kYellowLine; // where a plane stands
		stripe(b, -28.0f, -4.4f, m - 0.4f, m + 0.4f, z - 0.05f);
		stripe(b, -5.2f, -3.6f, m - 3.4f, m + 3.4f, z - 0.05f);
		b.tint = kFieldStone; // the wall along its outer side, capped
		b.box(-29.6f, 82.4f, std::min(edge, edge + side * 1.6f), std::max(edge, edge + side * 1.6f), -0.6f, 3.4f);
		b.tint = kFlagstone;
		b.box(-30.0f, 82.8f, std::min(edge - side * 0.3f, edge + side * 1.9f), std::max(edge - side * 0.3f, edge + side * 1.9f), 3.4f, 4.2f, 0.15f);
		b.tint = kHazard;
		b.box(80.6f, 82.9f, std::min(edge - side * 0.35f, edge + side * 1.95f), std::max(edge - side * 0.35f, edge + side * 1.95f), 0.5f, 4.25f);
		b.stamps.clear(); // kerbs at the hall
		for (int k = 0; k < 4; ++k)
			b.stamps.push_back({ b.part, { 0.0f, y0 + 4.2f + 8.3f * static_cast<float>(k), 0.0f } });
		b.tint = kFlagstone;
		b.box(-33.6f, -30.4f, -3.8f, 3.8f, g - 0.1f, g + 0.12f, 0.08f);
		b.stamps = { { b.part } };
	}
	b.tint = kYellowLine;
	stripe(b, 17.0f, 19.0f, -30.0f, -7.4f, g + 0.02f);
	stripe(b, -33.0f, -8.4f, -19.1f, -18.3f, g + 0.02f);
	{
		// The air arm's sign: a red star between grey wings.
		const V3 at = { 3.0f, -18.7f, g };
		for (float s : { -1.0f, 1.0f })
			for (int k = 0; k < 3; ++k)
			{
				const float q = static_cast<float>(k), x0 = 2.6f, x1 = 12.6f - 1.7f * q, y = 3.8f - 2.7f * q;
				Line feather = { { s * x0, y - 1.9f }, { s * x1, y + 0.6f }, { s * (x1 + 0.4f), y + 2.3f }, { s * x0, y + 0.2f } };
				if (s < 0.0f)
					std::reverse(feather.begin(), feather.end());
				b.tint = kSignBlack;
				b.plaque(at, kLeft, kAft, grown(feather, 0.35f), 0.05f);
				b.tint = kSilver;
				b.plaque(at, kLeft, kAft, feather, 0.09f + 0.01f * q);
			}
		b.tint = kSignBlack;
		b.starOn(at, kLeft, kAft, 8.4f, 0.13f);
		b.tint = kSealRed;
		b.starOn(at + kUp * 0.1f, kLeft, kAft, 7.4f, 0.1f);
	}

	// The hall: field stone, a strip of plaster with small windows, bays for three.
	const float hx0 = -80.0f, hx1 = -39.4f, hy0 = -65.6f, hy1 = 27.4f, wallTop = 20.6f;
	walls(b, { { hx1, hy1 - 2.4f }, { hx1, hy1 }, { -67.0f, hy1 }, { hx0, 10.6f }, { hx0, -48.8f }, { -67.0f, hy0 }, { hx1, hy0 }, { hx1, hy0 + 2.4f }, { -66.0f, hy0 + 2.4f }, { hx0 + 2.4f, -47.8f }, { hx0 + 2.4f, 9.6f }, { -66.0f, hy1 - 2.4f } }, g, 10.4f, wallTop);
	const Line shell = { { hx1, hy0 }, { hx1, hy1 }, { -67.0f, hy1 }, { hx0, 10.6f }, { hx0, -48.8f }, { -67.0f, hy0 } };
	sheet(b, shell, g + 0.03f, kInside);
	sheet(b, shell, wallTop + 0.4f, kInside, true);
	for (float y : { -5.7f, -34.3f }) // between the bays
	{
		b.tint = kInside; b.tint.r *= 1.5f; b.tint.g *= 1.5f; b.tint.b *= 1.5f;
		b.box(-77.8f, hx1 - 0.6f, y - 0.5f, y + 0.5f, g, wallTop + 0.4f);
	}
	b.tint = kYellowLine;
	for (float y : { 9.8f, -19.9f, -49.4f })
		stripe(b, -72.0f, -40.0f, y - 0.4f, y + 0.4f, g + 0.08f);
	const std::vector<V3> posts = { { -36.8f, 24.6f, g }, { -36.8f, -5.7f, g }, { -36.8f, -34.3f, g }, { -36.8f, -62.8f, g } };
	b.stamps.clear();
	for (V3 p : posts)
		b.stamps.push_back({ b.part, p });
	b.tint = kFieldStone;
	b.loft({ rectAt(-2.0f, 2.0f, -2.0f, 2.0f, -0.2f), rectAt(-1.6f, 1.6f, -1.6f, 1.6f, 4.6f) }, false);
	b.tint = kFlagstone;
	b.box(-1.9f, 1.9f, -1.9f, 1.9f, 4.5f, 5.2f, 0.2f);
	b.tint = kPlasterClean;
	b.box(-1.2f, 1.2f, -1.2f, 1.2f, 5.0f, wallTop);
	b.stamps = { { b.part } };
	b.tint = kGreyTimber; // the beam on them
	b.box(-38.2f, -35.6f, hy0 - 0.4f, hy1 + 0.4f, 19.6f, 21.4f, 0.2f);
	// Roof: its eaves far out, a sunk deck with machines, the hall's name before it.
	const Line deck = { { -42.0f, -50.4f }, { -42.0f, 12.4f }, { -61.4f, 12.4f }, { -69.0f, 2.8f }, { -69.0f, -41.0f }, { -61.4f, -50.4f } };
	{
		const Line eaves = { { -38.4f, -66.6f }, { -38.4f, 28.4f }, { -67.0f, 28.4f }, { -81.0f, 10.6f }, { -81.0f, -48.8f }, { -67.0f, -66.6f } };
		hipped(b, eaves, wallTop + 0.4f, 7.4f, 4.2f, deck);
	}
	const float dz = 27.4f;
	b.tint = kFelt;
	++b.shape;
	b.face(flat(deck, dz));
	b.tint = kGreyStone; // the deck's edge
	b.loft({ flat(grown(deck, 0.1f), dz - 0.1f), flat(grown(deck, 0.5f), dz + 1.6f), flat(grown(deck, -0.5f), dz + 1.7f), flat(grown(deck, -0.6f), dz - 0.1f) }, false, false);
	b.tint = kGreyTimber;
	b.box(-43.4f, -42.6f, -46.4f, 8.4f, 28.2f, 35.2f, 0.15f);
	b.stamps.clear();
	for (int i = 0; i < 6; ++i)
		b.stamps.push_back({ b.part, { 0.0f, -44.0f + 10.0f * static_cast<float>(i), 0.0f } });
	bar(b, { -43.4f, 0.0f, 34.0f }, { -47.4f, 0.0f, dz }, 0.3f);
	b.stamps = { { b.part } };
	slogan(b, { -42.6f, -19.0f, 31.8f }, kOnFront, kUp, 53.6f, 6.6f, "kmgswpo", kSignBlack);
	b.tint = kTin;
	b.box(-66.4f, -55.4f, -39.0f, -11.4f, dz, 32.6f, 0.4f);
	b.tint = kDarkTin;
	b.box(-65.6f, -56.2f, -38.2f, -12.2f, 32.5f, 33.0f, 0.2f);
	b.tint = kTrim;
	b.louvre({ -61.0f, -18.6f, 33.0f }, kFore, kLeft, 7.0f, 9.6f, 9, 0.35f);
	b.louvre({ -55.4f, -25.0f, 30.0f }, kOnFront, kUp, 22.0f, 3.0f, 4, 0.3f);
	b.tint = kYellowLine;
	hatching(b, -58.0f, -51.0f, -4.0f, 8.4f, dz + 0.06f, 1.5f);
	hatching(b, -54.4f, -48.4f, -38.0f, -27.0f, dz + 0.06f, 1.5f);
	for (V3 p : { V3{ -47.6f, 8.0f, dz }, V3{ -60.6f, 8.6f, dz }, V3{ -61.0f, 2.4f, dz }, V3{ -51.0f, -44.4f, dz } })
	{
		b.tint = kChinaIron;
		b.turned(p, p + kUp * 2.2f, { { 0.0f, 2.3f }, { 0.75f, 2.3f }, { 0.85f, 2.6f }, { 1.0f, 2.6f }, { 1.0f, 2.1f }, { 0.6f, 2.0f } }, 12, false);
		b.tint = kGrille;
		b.plate(around(p.x, p.y, 2.0f, 12), dz + 1.3f, dz + 1.5f);
		b.tint = kTrim;
		for (int i = 0; i < 4; ++i)
		{
			const float a = 0.7853982f * static_cast<float>(i);
			bar(b, p + V3{ 2.2f * std::cos(a), 2.2f * std::sin(a), 2.2f }, p + V3{ -2.2f * std::cos(a), -2.2f * std::sin(a), 2.2f }, 0.16f);
		}
	}
	chiller(b, -49.6f, -46.4f, -8.6f, -0.6f, dz, 3.0f);
	chiller(b, -57.6f, -51.0f, 2.6f, 5.6f, dz, 3.0f);
	b.tint = kRailWhite;
	pipe(b, { { -48.0f, -8.6f, 28.6f }, { -48.0f, -14.0f, 28.6f }, { -55.6f, -14.0f, 28.6f } }, 0.5f, 6);
	barredRow(b, { -44.6f, hy1, 15.4f }, kOnLeft, { -5.4f, 0.0f, 0.0f }, 4, 2.8f, 3.4f);
	barredRow(b, { -60.8f, hy0, 15.4f }, kFore, { 5.4f, 0.0f, 0.0f }, 4, 2.8f, 3.4f);
	for (float s : { -1.0f, 1.0f }) // the cut corners
	{
		const V3 p = s > 0.0f ? V3{ -67.0f, hy1, 0.0f } : V3{ hx0, -48.8f, 0.0f }, q = s > 0.0f ? V3{ hx0, 10.6f, 0.0f } : V3{ -67.0f, hy0, 0.0f }, right = unit(q - p), m = (p + q) * 0.5f;
		for (float k : { -7.2f, -3.6f, 3.6f, 7.2f })
			barred(b, m + right * k + kUp * 15.4f, right, 2.4f, 3.4f);
		b.tint = kSealRed;
		b.starOn(m + kUp * 15.4f, right, kUp, 2.3f, 0.25f);
	}
	for (float y : { 4.0f, -2.0f, -32.0f, -38.0f })
		barred(b, { hx0, y, 15.4f }, kOnBack, 2.8f, 3.4f);
	slogan(b, { hx0 - 0.1f, -17.0f, 15.6f }, kOnBack, kUp, 20.0f, 5.4f, "gmkw");

	// The tower: five sides, a cab of cast stone with slits, a pointed roof.
	const float tx = -59.4f, ty = 62.0f;
	auto five = [&](float r) { return around(tx, ty, r, 5, -90.0f); };
	walls(b, five(8.8f), g - 0.4f, 11.2f, 28.6f);
	b.tint = kCast; b.tint.r = 0.45f; b.tint.g = 0.46f; b.tint.b = 0.46f;
	b.loft({ flat(five(8.8f), 27.4f), flat(five(10.0f), 28.6f), flat(five(10.0f), 37.2f) }, false);
	for (int i = 0; i < 5; ++i)
	{
		const float a = 1.2566371f * static_cast<float>(i) - 1.5707963f;
		const V3 out = { std::cos(a), std::sin(a), 0.0f }, right = { -out.y, out.x, 0.0f }, m = V3{ tx, ty, 34.0f } + out * 10.0f;
		b.tint = kGreyStone;
		b.plaque(m, right, kUp, 10.4f, 4.2f, 0.5f, 0.15f);
		b.tint = kGlass;
		b.plaque(m + out * 0.5f, right, kUp, 9.2f, 2.8f, 0.05f);
		lit(b, m + out * 0.52f, right, kUp, 8.8f, 2.5f);
		b.tint = kChinaIron;
		for (float k : { -2.4f, 0.0f, 2.4f })
			b.plaque(m + out * 0.5f + right * k, right, kUp, 0.4f, 2.8f, 0.2f);
		barred(b, V3{ tx, ty, 21.0f } + out * 8.8f, right, 2.6f, 3.6f);
		if (i == 1)
			postedDoor(b, V3{ tx, ty, g - 0.3f } + out * 9.8f, right, 4.6f, 8.0f);
	}
	hipped(b, five(10.0f), 37.0f, 7.2f, 1.7f, {});
	for (int i = 0; i < 2; ++i)
	{
		const V3 top = i ? V3{ -55.5f, 59.3f, 57.8f } : V3{ -59.1f, 59.3f, 72.8f }, foot = { top.x, top.y, 40.6f };
		b.tint = kChinaIron;
		b.turned(foot, top, { { 0.0f, 0.75f }, { 0.12f, 0.7f }, { 0.13f, 0.38f }, { 1.0f, 0.2f } }, 6);
		for (float k : { 0.4f, 0.6f, 0.8f })
			bar(b, foot + (top - foot) * k - kFore * 1.1f, foot + (top - foot) * k + kFore * 1.1f, 0.13f);
	}
	// Two green cloths on a pole beside it.
	b.tint = { 0.30f, 0.17f, 0.12f, 0.8f, 0.0f, Wood };
	b.turned({ -57.8f, 45.4f, g - 0.4f }, { -57.8f, 45.4f, 31.0f }, { { 0.0f, 1.2f }, { 0.04f, 1.2f }, { 0.05f, 0.5f }, { 0.97f, 0.4f }, { 1.0f, 0.2f } }, 8);
	bar(b, { -67.0f, 45.4f, 26.5f }, { -48.8f, 45.4f, 26.5f }, 0.34f);
	{
		static const char *const one[3] = { "BANNERB01", "BANNERB02", "BANNERB03" }, *const two[3] = { "BANNERB04", "BANNERB05", "BANNERB06" };
		hanging(b, { -56.8f, 45.3f, 26.4f }, { 7.6f, 0.0f, 0.0f }, { 0.0f, 0.0f, -15.6f }, one, kSealGreen);
		hanging(b, { -66.4f, 45.3f, 26.4f }, { 7.6f, 0.0f, 0.0f }, { 0.0f, 0.0f, -15.6f }, two, kSealGreen);
	}
	// A generator between the tower and the hall.
	b.tint = kTin;
	b.box(-53.6f, -44.4f, 32.0f, 38.4f, g - 0.3f, 7.4f, 0.35f);
	b.tint = kTrim;
	b.louvre({ -49.0f, 35.2f, 7.4f }, kFore, kLeft, 7.0f, 4.0f, 5, 0.3f);
	b.louvre({ -49.0f, 38.4f, 4.4f }, kOnLeft, kUp, 7.2f, 3.6f, 5, 0.25f);
	b.louvre({ -44.4f, 35.2f, 4.4f }, kOnFront, kUp, 4.6f, 3.6f, 5, 0.25f);

	// The store: low stone, shutters propped open, a raised ridge of tin over a plank roof.
	{
		const float x0 = -29.0f, x1 = 3.4f, y0 = 38.4f, y1 = 73.0f, m = (x0 + x1) * 0.5f;
		walls(b, rect(x0, x1, y0, y1), g - 0.1f, 8.6f, 12.6f);
		alongY(b, { 0.0f, 0.0f, 0.0f });
		// (its x runs along y now, its y along -x)
		gable(b, y0, y1, -m, (x1 - x0) * 0.5f, 12.4f, 8.2f, 1.8f, 1.6f, kPlaster, false);
		b.level();
		b.tint = kChinaIron;
		for (float x : { m - 4.2f, m + 4.2f })
			for (float y : { y0 + 1.0f, m + 69.0f, y1 - 1.0f })
				bar(b, { x, y, 18.4f }, { x, y, 22.2f }, 0.3f);
		b.tint = kShadeTin;
		b.slab({ { m - 5.8f, 21.6f }, { m, 23.4f }, { m + 5.8f, 21.6f }, { m + 5.8f, 22.2f }, { m, 24.0f }, { m - 5.8f, 22.2f } }, y0 - 2.4f, y1 + 2.4f);
		b.stamps.clear(); // shutters
		for (int i = 0; i < 5; ++i)
			b.stamps.push_back({ b.part, { 0.0f, y0 + 4.0f + 6.6f * static_cast<float>(i), 0.0f } });
		for (float s : { -1.0f, 1.0f })
		{
			const float x = s > 0.0f ? x1 : x0;
			b.tint = kGrille;
			b.plaque({ x, 0.0f, 10.5f }, s > 0.0f ? kOnFront : kOnBack, kUp, 4.6f, 2.6f, 0.06f);
			lit(b, { x + s * 0.1f, 0.0f, 10.5f }, s > 0.0f ? kOnFront : kOnBack, kUp, 4.2f, 2.2f);
			b.tint = kRailWhite;
			b.block({ { { x, -2.6f, 11.9f }, { x, 2.6f, 11.9f }, { x, 2.6f, 12.2f }, { x, -2.6f, 12.2f } }, { { x + s * 2.6f, -2.6f, 10.4f }, { x + s * 2.6f, 2.6f, 10.4f }, { x + s * 2.6f, 2.6f, 10.7f }, { x + s * 2.6f, -2.6f, 10.7f } } });
		}
		b.stamps = { { b.part } };
		postedDoor(b, { m, y0 - 0.9f, g - 0.1f }, kFore, 8.0f, 8.8f);
		postedDoor(b, { m, y1 + 0.9f, g - 0.1f }, kOnLeft, 8.0f, 8.8f);
		slogan(b, { m, y0 - 2.6f, 25.4f }, kFore, kUp, 11.0f, 3.4f, "gkw");
		b.tint = kGreyTimber;
		b.box(m - 5.6f, m + 5.6f, y0 - 2.5f, y0 - 2.1f, 23.4f, 27.2f);
		b.tint = kYellowLine;
		outline(b, -28.8f, 2.4f, 30.4f, 36.4f, g + 0.02f, 0.7f);
		b.tint = kYellowLine;
		++b.shape;
		for (int i = 0; i < 9; ++i)
		{
			const float x = -27.6f + 3.3f * static_cast<float>(i);
			b.face({ { x, 31.2f, g + 0.03f }, { x + 1.4f, 31.2f, g + 0.03f }, { x + 3.0f, 35.6f, g + 0.03f }, { x + 1.6f, 35.6f, g + 0.03f } });
		}
		b.tint = kTin; // its cooler
		b.box(4.6f, 10.4f, 61.6f, 69.4f, -0.4f, 6.0f, 0.3f);
		b.tint = kGrille;
		for (float y : { 63.5f, 67.5f })
			b.plaque({ 7.5f, y, 6.0f }, kFore, kLeft, 3.4f, 3.2f, 0.12f, 0.05f);
		b.tint = kTrim;
		b.louvre({ 10.4f, 65.5f, 3.2f }, kOnFront, kUp, 6.0f, 3.4f, 5, 0.25f);
	}

	// The pad for helicopters.
	{
		const float x0 = 15.6f, x1 = 78.4f, y0 = 30.6f, y1 = 81.4f, mx = 46.8f, my = 55.4f;
		b.tint = kApron; b.tint.r *= 0.84f; b.tint.g *= 0.84f; b.tint.b *= 0.86f;
		b.plates = 2.6f;
		b.loft({ rectAt(x0, x1, y0, y1, -0.6f), rectAt(x0 + 0.4f, x1 - 0.4f, y0 + 0.4f, y1 - 0.4f, 0.8f) }, false);
		b.plates = 1.25f;
		const float z = 0.85f;
		b.tint = kWhiteLine;
		outline(b, x0 + 2.0f, x1 - 2.0f, y0 + 2.0f, y1 - 2.0f, z, 0.9f);
		outline(b, x0 + 6.6f, x1 - 6.6f, y0 + 6.6f, y1 - 6.6f, z, 0.9f);
		warned(b, x0 + 3.1f, x0 + 6.4f, y0 + 3.1f, y1 - 3.1f, z, kRedLine, 2.0f);
		warned(b, x1 - 6.4f, x1 - 3.1f, y0 + 3.1f, y1 - 3.1f, z, kRedLine, 2.0f);
		b.aim({ 0.0f, 0.0f, 0.0f }, 0.0f, 90.0f);
		warned(b, y0 + 3.1f, y0 + 6.4f, -x1 + 6.8f, -x0 - 6.8f, z, kRedLine, 2.0f);
		warned(b, y1 - 6.4f, y1 - 3.1f, -x1 + 6.8f, -x0 - 6.8f, z, kRedLine, 2.0f);
		b.level();
		b.tint = kArmyGreen; b.tint.kind = Smooth;
		b.plate(around(mx, my, 13.2f, 16), 0.7f, 0.95f);
		b.tint = kYellowLine;
		circle(b, mx, my, 16.4f, 0.8f, z, 32);
		stripe(b, 64.4f, 70.0f, my - 0.5f, my + 0.5f, z);
		stripe(b, 23.6f, 29.4f, my - 0.5f, my + 0.5f, z);
		medal(b, { mx, my, 0.95f }, kLeft, kAft, 8.6f, kSignBlack);
		b.tint = kGold;
		b.starOn({ mx, my, 1.5f }, kLeft, kAft, 5.0f, 0.1f);
	}
	// Lamps: a stem of iron each, the light on its own joint.
	static const struct { const char *joint; V3 at; float r; } lamps[9] = { { "RUNWAYLIGHT01", { 9.0f, 26.6f, 4.9f }, 0.8f }, { "RUNWAYLIGHT02", { 9.0f, -65.4f, 4.9f }, 0.8f }, { "RUNWAYLIGHT03", { 46.8f, 78.1f, 1.6f }, 0.8f }, { "RUNWAYLIGHT05", { 23.7f, 54.9f, 1.6f }, 0.8f },
		{ "RUNWAYLIGHT06", { 69.9f, 55.0f, 1.6f }, 0.8f }, { "RUNWAYLIGHT07", { 46.6f, 32.4f, 1.6f }, 0.8f }, { "REDLIGHT05", { -59.1f, 59.3f, 73.2f }, 0.95f }, { "REDLIGHT06", { -55.5f, 59.3f, 58.2f }, 0.95f }, { nullptr, {}, 0.0f } };
	for (int i = 0; lamps[i].joint; ++i)
	{
		const V3 at = lamps[i].at;
		b.tint = kChinaIron;
		b.turned(at - kUp * 0.9f, at - kUp * 0.1f, { { 0.0f, lamps[i].r * 1.5f }, { 0.5f, lamps[i].r * 1.4f }, { 1.0f, lamps[i].r * 0.9f } }, 8);
		const Aside aside(b);
		b.on(lamps[i].joint, lamps[i].joint, lamps[i].joint);
		b.tint = { 1.0f, 0.20f, 0.14f, 0.4f, 0.0f, Glow };
		b.turned(at - kUp * 0.15f, at + kUp * (lamps[i].r * 1.3f), { { 0.0f, lamps[i].r * 0.9f }, { 0.4f, lamps[i].r }, { 0.8f, lamps[i].r * 0.65f }, { 1.0f, lamps[i].r * 0.2f } }, 8);
	}
}
// The hall's three doors of iron slats, in three lengths each. One stands open, rolled up under the roof.
void airfieldDoor(Builder &b, float y0, float y1, bool open)
{
	beginChina(b);
	static const char *const joint[3] = { "DOOR01", "DOOR02", "DOOR03" };
	for (int i = 0; i < 3; ++i)
	{
		b.on(joint[i], joint[i]);
		const float t = 0.12f * static_cast<float>(i);
		b.tint = { 0.29f, 0.285f, 0.31f, 0.65f, 0.1f };
		if (open)
			b.box(-45.2f, -39.2f, y0, y1, 19.7f + t, 19.78f + t);
		else
			b.box(-39.3f, -39.1f, y0, y1, 12.7f - 6.25f * static_cast<float>(i), 18.95f - 6.25f * static_cast<float>(i));
		b.stamps.clear();
		for (int k = 0; k < 5; ++k)
			b.stamps.push_back({ b.part, open ? V3{ 1.2f * static_cast<float>(k), 0.0f, 0.0f } : V3{ 0.0f, 0.0f, 1.25f * static_cast<float>(k) } });
		if (open)
			b.box(-45.1f, -44.1f, y0, y1, 19.4f + t, 19.72f + t, 0.1f);
		else
			b.box(-39.2f, -38.75f, y0, y1, 12.75f - 6.25f * static_cast<float>(i), 13.8f - 6.25f * static_cast<float>(i), 0.12f);
		b.stamps = { { b.part } };
	}
}
void airfieldDoorOpen(Builder &b) { airfieldDoor(b, -5.0f, 22.7f, true); }
void airfieldDoorMiddle(Builder &b) { airfieldDoor(b, -33.9f, -6.3f, false); }
void airfieldDoorRight(Builder &b) { airfieldDoor(b, -62.4f, -34.8f, false); }

// The power plant: a cooling tower on a base of field stone, a pump house, tanks, a turbine under
// a bowed roof, the wires away. more: ducts up the tower and two chimneys, for the nuclear general.
void powerPlant(Builder &b, bool more)
{
	beginChina(b);
	b.plates = 0.8f;
	b.gives(-24.0f, 24.0f, 9.0f);
	b.gives(22.0f, 8.0f, 8.0f);
	b.gives(20.0f, -24.0f, 6.0f);
	const float g = 0.5f;
	b.tint = kYard;
	b.plates = 1.6f;
	b.plate(rect(-26.0f, 20.6f, -35.0f, 27.0f), -0.4f, g, 0.1f);
	b.plate({ { 20.6f, 1.0f }, { 27.2f, 2.8f }, { 27.2f, 27.0f }, { 20.6f, 27.0f } }, -0.4f, g, 0.1f);
	b.plate({ { 20.6f, -35.0f }, { 25.6f, -35.0f }, { 25.6f, -10.2f }, { 20.6f, -8.2f } }, -0.4f, g, 0.1f);
	b.plates = 0.8f;

	// The base and the tower.
	const float tx = -12.2f, ty = 12.1f, half = 13.3f;
	const Line square = rect(tx - half, tx + half, ty - half, ty + half);
	b.tint = kFieldStone;
	b.loft({ flat(grown(square, 0.9f), g - 0.3f), flat(grown(square, 0.45f), 7.0f) }, false);
	b.tint = kFlagstone;
	b.loft({ flat(grown(square, 0.7f), 6.9f), flat(grown(square, 0.7f), 7.2f), flat(grown(square, 0.05f), 7.4f) }, true, false);
	b.tint = kPlaster;
	b.loft({ flat(square, 7.0f), flat(square, 13.0f) }, false, false);
	b.tint = kGreyStone;
	b.loft({ flat(grown(square, 0.4f), 12.5f), flat(grown(square, 0.4f), 13.3f), flat(grown(square, -0.5f), 13.3f), flat(grown(square, -0.5f), 12.8f) }, true, false);
	sheet(b, grown(square, -0.4f), 12.85f, kFelt);
	balustrade(b, grown(square, -0.1f), 13.2f, 4.6f, 0xfu, 6.6f, 1.9f);
	b.tint = kCast;
	b.loft({ flat(around(tx, ty, 12.0f), 12.8f), flat(around(tx, ty, 10.6f), 16.4f), flat(around(tx, ty, 9.6f), 16.6f) }, false, false);
	b.tint = kTeam;
	b.loft({ flat(around(tx, ty, 10.65f), 15.9f), flat(around(tx, ty, 10.95f), 16.0f), flat(around(tx, ty, 10.7f), 17.7f), flat(around(tx, ty, 9.4f), 18.0f) }, false, false);
	const Line profile = { { 17.0f, 9.9f }, { 20.0f, 9.05f }, { 24.0f, 8.2f }, { 28.0f, 7.6f }, { 32.0f, 7.2f }, { 36.0f, 7.0f }, { 38.2f, 7.05f } };
	b.tint = { 0.60f, 0.565f, 0.48f, 0.88f, 0.0f, Concrete };
	{
		std::vector<Ring> rings;
		for (P2 p : profile)
			rings.push_back(flat(around(tx, ty, p.y), p.x));
		b.loft(rings, false, false);
		b.loft({ flat(around(tx, ty, 6.4f), 39.3f), flat(around(tx, ty, 6.2f), 36.0f), flat(around(tx, ty, 6.6f), 29.0f) }, false, false);
		b.tint.r *= 0.72f; b.tint.g *= 0.72f; b.tint.b *= 0.74f; // the rim
		b.loft({ flat(around(tx, ty, 7.05f), 38.1f), flat(around(tx, ty, 7.5f), 38.3f), flat(around(tx, ty, 7.5f), 39.3f), flat(around(tx, ty, 7.4f), 39.4f), flat(around(tx, ty, 6.4f), 39.4f) }, false, false);
		for (int i = 0; i < 8; ++i) // ribs on its corners
			for (size_t k = 0; k + 1 < profile.size(); ++k)
			{
				const P2 c = around(tx, ty, profile[k].y)[static_cast<size_t>(i)], d = around(tx, ty, profile[k + 1].y)[static_cast<size_t>(i)];
				bar(b, { c.x, c.y, profile[k].x }, { d.x, d.y, profile[k + 1].x }, 0.32f);
			}
		b.tint = kChinaIron; // iron hoops
		for (float z : { 24.0f, 32.0f })
		{
			const float r = z < 30.0f ? 8.2f : 7.2f;
			b.loft({ flat(around(tx, ty, r + 0.05f), z - 0.3f), flat(around(tx, ty, r + 0.3f), z - 0.25f), flat(around(tx, ty, r + 0.3f), z + 0.25f), flat(around(tx, ty, r - 0.05f), z + 0.35f) }, false, false);
		}
	}
	sheet(b, around(tx, ty, 6.7f), 29.0f, kBore);
	b.tint = kSealRed;
	b.starOn({ tx + 7.1f, ty, 34.6f }, kOnFront, kUp, 2.1f, 0.3f);
	b.starOn({ tx, ty + 7.1f, 34.6f }, kOnLeft, kUp, 2.1f, 0.3f);
	ladder(b, { tx - 8.7f, ty, 24.8f }, { tx - 7.8f, ty, 39.2f }, kOnBack, 1.3f);
	for (float s : { -8.0f, 8.0f })
	{
		barred(b, { tx + s, ty + half, 10.2f }, kOnLeft, 1.6f, 2.2f);
		barred(b, { tx - half, ty + s, 10.2f }, kOnBack, 1.6f, 2.2f);
	}
	b.tint = kSealRed;
	b.starOn({ tx, ty + half, 10.1f }, kOnLeft, kUp, 1.9f, 0.2f);
	b.starOn({ tx - half, ty, 10.1f }, kOnBack, kUp, 1.9f, 0.2f);
	barredRow(b, { tx - 7.0f, ty - half, 10.2f }, kFore, { 2.8f, 0.0f, 0.0f }, 2, 1.6f, 2.2f);
	if (more) // four ducts of ribbed tin, bent over the ledge into the tower
		for (int i = 0; i < 4; ++i)
		{
			const float a = 0.7853982f + 1.5707963f * static_cast<float>(i);
			const V3 out = { std::cos(a), std::sin(a), 0.0f }, side = { -out.y, out.x, 0.0f }, o = { tx, ty, 0.0f };
			const Line way = { { 14.2f, 12.9f }, { 14.4f, 15.0f }, { 14.2f, 17.2f }, { 13.5f, 19.4f }, { 12.2f, 21.4f }, { 10.4f, 23.2f }, { 8.2f, 24.6f }, { 6.4f, 25.6f } };
			auto ring = [&](size_t k, float grow) {
				const P2 c = way[k], n0 = way[k ? k - 1 : 0], n1 = way[std::min(k + 1, way.size() - 1)];
				const V3 at = o + out * c.x + kUp * c.y, dir = unit(out * (n1.x - n0.x) + kUp * (n1.y - n0.y)), up = unit(cross(side, dir)) * -1.0f;
				const float w = 3.5f + grow, h = 1.3f + grow;
				return Ring{ at - side * w - up * 1.6f, at + side * w - up * 1.6f, at + side * w + up * (h * 0.7f), at + up * (h * 2.1f), at - side * w + up * (h * 0.7f) };
			};
			b.tint = { 0.27f, 0.24f, 0.235f, 0.6f, 0.1f };
			std::vector<Ring> rings;
			for (size_t k = 0; k < way.size(); ++k)
				rings.push_back(ring(k, 0.0f));
			b.block(rings, false, true);
			b.tint = { 0.40f, 0.355f, 0.345f, 0.6f, 0.1f };
			for (size_t k = 0; k + 1 < way.size(); ++k) // ribs, two to a length
				for (float from : { 0.02f, 0.52f })
				{
					const Ring p = ring(k, 0.34f), q = ring(k + 1, 0.34f);
					Ring r0, r1;
					for (size_t j = 0; j < p.size(); ++j)
					{
						r0.push_back(p[j] + (q[j] - p[j]) * from);
						r1.push_back(p[j] + (q[j] - p[j]) * (from + 0.27f));
					}
					b.block({ r0, r1 });
				}
		}

	// The pump house of field stone, a plank roof, a red banner.
	const float x0 = 9.8f, x1 = 23.6f, y0 = 6.6f, y1 = 21.4f, hx = 16.7f, hy = 14.0f;
	b.tint = kFieldStone;
	b.loft({ flat(grown(rect(x0, x1, y0, y1), 0.6f), g - 0.3f), flat(rect(x0, x1, y0, y1), 14.8f) }, false);
	hipped(b, rect(x0, x1, y0, y1), 14.6f, 5.4f, 1.3f, {}, false);
	b.tint = kSteel;
	b.turned({ hx, hy, 19.4f }, { hx, hy, more ? 23.0f : 28.0f }, { { 0.0f, 0.7f }, { 0.08f, 0.6f }, { 0.1f, 0.22f }, { 1.0f, 0.1f } }, 6);
	postedDoor(b, { x1 + 0.7f, hy + 0.4f, g }, kOnFront, 4.6f, 9.4f);
	b.tint = kTin;
	for (int i = 0; i < 4; ++i) // four louvres on the left
	{
		const float x = x1 - 2.6f - 2.95f * static_cast<float>(i);
		b.tint = kTrim;
		b.plaque({ x, y1 + 0.3f, 6.6f }, kOnLeft, kUp, 2.7f, 5.8f, 0.3f, 0.08f);
		b.tint = kTin; b.tint.kind = Smooth;
		b.louvre({ x, y1 + 0.6f, 6.6f }, kOnLeft, kUp, 2.1f, 5.1f, 8, 0.25f);
	}
	slogan(b, { hx, y0 - 0.2f, 9.6f }, kFore, kUp, 9.6f, 4.4f, "wps");
	barred(b, { x0 - 0.2f, hy + 3.0f, 11.0f }, kOnBack, 1.6f, 2.2f);
	b.tint = kChinaIron; // a gangway to the tower's base
	b.box(1.6f, 9.6f, 13.4f, 15.0f, 8.6f, 9.0f, 0.1f);
	for (float y : { 13.4f, 15.0f })
		bar(b, { 1.6f, y, 10.8f }, { 9.6f, y, 10.8f }, 0.14f);
	if (more)
		for (int i = 0; i < 2; ++i) // two chimneys, banded in red
		{
			const float cx = i ? 13.1f : 20.2f, cy = i ? 20.3f : 15.4f, top = i ? 32.0f : 28.3f, r = i ? 2.1f : 2.75f;
			const float z0 = i ? 13.6f : 14.8f, h = top - z0;
			b.tint = { 0.60f, 0.59f, 0.55f, 0.85f, 0.0f, Concrete };
			b.turned({ cx, cy, z0 }, { cx, cy, top }, { { 0.0f, r * 1.16f }, { 0.46f, r * 1.08f } }, 10, false);
			b.turned({ cx, cy, z0 }, { cx, cy, top }, { { 0.7f, r * 1.05f }, { 0.965f, r } }, 10, false);
			b.tint = { 0.50f, 0.20f, 0.16f, 0.85f, 0.0f, Smooth };
			b.turned({ cx, cy, z0 }, { cx, cy, top }, { { 0.46f, r * 1.1f }, { 0.7f, r * 1.06f } }, 10, false);
			b.tint = kDark;
			b.turned({ cx, cy, z0 }, { cx, cy, top }, { { 0.955f, r }, { 0.96f, r * 1.14f }, { 1.0f, r * 1.14f }, { 1.0f, r * 0.8f }, { 0.8f, r * 0.78f } }, 10, false);
			b.tint = kBore;
			b.plate(around(cx, cy, r * 0.8f, 10), z0 + h * 0.82f, z0 + h * 0.84f);
			b.tint = kChinaIron;
			b.turned({ cx, cy, z0 + h * 0.2f }, { cx, cy, z0 + h * 0.23f }, { { 0.0f, r * 1.2f }, { 1.0f, r * 1.2f } }, 10);
		}

	// Two green tanks in a basin.
	b.tint = kFlagstone;
	b.box(2.8f, 20.0f, -3.4f, 5.8f, g - 0.1f, 1.2f, 0.12f);
	b.tint = kTin; b.tint.kind = Smooth;
	b.frame(3.8f, 19.2f, -2.4f, 4.9f, 1.2f, 0.7f, 1.0f);
	b.tint = kGrille;
	b.box(4.6f, 18.5f, -1.7f, 4.2f, 1.2f, 1.3f);
	for (float x : { 7.6f, 15.4f })
	{
		b.tint = kArmyGreen;
		b.turned({ x, 1.3f, 1.2f }, { x, 1.3f, 7.0f }, { { 0.0f, 2.7f }, { 0.74f, 2.7f }, { 0.9f, 2.1f }, { 1.0f, 0.9f } }, 14);
		b.tint = kChinaIron;
		b.turned({ x, 1.3f, 3.6f }, { x, 1.3f, 4.1f }, { { 0.0f, 2.82f }, { 1.0f, 2.82f } }, 14);
		b.tint = kRailWhite;
		b.rod({ x, 1.3f, 6.6f }, { x, 1.3f, 9.6f }, 0.62f, 8);
	}
	b.tint = kRailWhite;
	pipe(b, { { 15.4f, 1.3f, 9.8f }, { 1.0f, 1.3f, 9.8f } }, 0.7f, 8);
	b.rod({ 14.4f, 1.3f, 9.8f }, { 16.3f, 1.3f, 9.8f }, 0.95f, 8);

	// The turbine under its bowed iron roof, on a slab with a red line.
	b.tint = kFlagstone;
	b.box(13.6f, 24.0f, -33.4f, -10.6f, g - 0.1f, 1.3f, 0.15f);
	b.tint = kRedLine;
	outline(b, 14.2f, 23.4f, -32.8f, -11.2f, 1.34f, 0.5f);
	b.aim({ 0.0f, 0.0f, 0.0f }, 0.0f, 90.0f);
	vault(b, -26.8f, -18.6f, -18.8f, 5.0f, 1.2f, 7.2f, 7, { 0.27f, 0.27f, 0.29f, 0.5f, 0.35f, Smooth });
	b.level();
	for (float s : { -1.0f, 1.0f })
	{
		const float y = s > 0.0f ? -17.9f : -27.4f;
		b.tint = kTin;
		b.box(14.8f, 22.8f, y - 0.8f, y + 0.8f, 1.2f, 6.0f, 0.2f);
		b.tint = kGrille;
		for (float x : { 16.8f, 20.8f })
			b.plaque({ x, y + s * 0.8f, 3.6f }, s > 0.0f ? kOnLeft : kFore, kUp, 2.8f, 3.4f, 0.08f);
		b.tint = kTrim;
		for (float x : { 16.8f, 20.8f })
		{
			bar(b, { x - 1.3f, y + s * 0.95f, 2.0f }, { x + 1.3f, y + s * 0.95f, 5.2f }, 0.16f);
			bar(b, { x + 1.3f, y + s * 0.95f, 2.0f }, { x - 1.3f, y + s * 0.95f, 5.2f }, 0.16f);
		}
	}
	// Its pipes to the base.
	b.tint = kRailWhite;
	pipe(b, { { 18.9f, -16.8f, 2.4f }, { 18.9f, -7.4f, 2.4f }, { -13.6f, -7.4f, 2.4f }, { -13.6f, -2.0f, 2.4f } }, 0.66f, 8);
	pipe(b, { { 16.6f, -16.8f, 2.4f }, { 16.6f, -9.6f, 2.4f }, { -16.0f, -9.6f, 2.4f }, { -16.0f, -2.0f, 2.4f } }, 0.66f, 8);
	b.tint = kChinaIron;
	for (float x : { 9.6f, 1.0f, -7.6f })
	{
		b.box(x - 0.5f, x + 0.5f, -10.6f, -6.4f, 1.5f, 3.4f, 0.15f);
		b.box(x - 0.3f, x + 0.3f, -9.0f, -8.0f, g - 0.1f, 1.6f);
	}
	b.tint = kArmyGreen;
	b.box(-18.6f, -11.2f, -4.6f, -1.6f, g - 0.1f, 5.0f, 0.3f);
	b.tint = kTrim;
	b.louvre({ -14.9f, -4.6f, 4.0f }, kFore, kUp, 5.4f, 1.0f, 3, 0.2f);

	// The transformer, two gantries on stone feet, and the wires.
	b.tint = kFlagstone;
	b.box(-19.0f, 13.4f, -25.0f, -19.4f, g - 0.1f, 1.1f, 0.12f);
	b.tint = kHazard; b.tint.kind = Marking; b.tint.r2 = 0.42f; b.tint.g2 = 0.38f; b.tint.b2 = 0.28f;
	outline(b, -7.8f, 3.0f, -24.4f, -20.0f, 1.14f, 0.4f);
	warned(b, -7.2f, 2.4f, -23.8f, -20.6f, 1.14f, b.tint, 1.0f);
	b.tint = kTin;
	b.box(3.4f, 8.6f, -24.8f, -19.8f, 1.0f, 4.6f, 0.25f);
	b.tint = kTrim;
	b.louvre({ 6.0f, -22.3f, 4.6f }, kFore, kLeft, 4.0f, 3.6f, 5, 0.25f);
	b.louvre({ 6.0f, -19.8f, 2.8f }, kOnLeft, kUp, 4.0f, 2.4f, 4, 0.2f);
	b.tint = kRailWhite;
	pipe(b, { { 7.4f, -22.3f, 4.6f }, { 7.4f, -22.3f, 6.2f }, { 10.4f, -22.3f, 6.2f }, { 10.4f, -22.3f, 3.0f }, { 14.4f, -22.3f, 3.0f } }, 0.5f, 6);
	b.tint = kTeam;
	b.box(1.8f, 3.4f, -24.6f, -20.0f, 3.6f, 5.0f, 0.2f);
	for (int i = 0; i < 2; ++i)
	{
		const float x = i ? -23.6f : -10.3f, spread = i ? 2.0f : 3.7f, tall = i ? 25.4f : 16.4f;
		for (float s : { -1.0f, 1.0f })
		{
			const float y = -22.0f + s * spread;
			b.tint = kFieldStone;
			b.loft({ rectAt(x - 1.3f, x + 1.3f, y - 1.3f, y + 1.3f, g - 0.2f), rectAt(x - 1.0f, x + 1.0f, y - 1.0f, y + 1.0f, 2.2f) }, false);
			b.tint = kChinaIron;
			b.box(x - 0.62f, x + 0.62f, y - 0.62f, y + 0.62f, 2.0f, tall, 0.12f);
			b.box(x - 0.8f, x + 0.8f, y - 0.8f, y + 0.8f, 9.4f, 10.0f, 0.1f);
		}
		const float beam = i ? 21.6f : 15.2f, reach = i ? 6.6f : 8.2f;
		b.tint = kChinaIron;
		b.box(x - 0.55f, x + 0.55f, -22.0f - reach, -22.0f + reach, beam - 0.6f, beam + 0.6f, 0.12f);
		if (i)
		{
			bar(b, { x, -24.0f, 11.0f }, { x, -20.0f, 16.0f }, 0.22f);
			bar(b, { x, -20.0f, 11.0f }, { x, -24.0f, 16.0f }, 0.22f);
			b.tint = kTeam;
			b.box(x - 0.8f, x + 0.8f, -23.3f, -20.7f, 23.4f, 24.9f, 0.15f);
		}
	}
	const V3 ends[2][3] = { { { -23.6f, -16.6f, 23.4f }, { -10.3f, -16.6f, 17.0f }, { 2.6f, -21.2f, 5.6f } }, { { -23.6f, -27.4f, 23.4f }, { -10.3f, -27.4f, 17.0f }, { 2.6f, -23.4f, 5.6f } } };
	for (const auto &w : ends)
	{
		for (int i = 0; i < 2; ++i) // insulators
		{
			b.tint = kTeam;
			b.turned(w[i] - kUp * 1.6f, w[i] + kUp * 0.4f, { { 0.0f, 0.4f }, { 0.1f, 0.8f }, { 0.3f, 0.8f }, { 0.36f, 0.45f }, { 0.44f, 0.8f }, { 0.64f, 0.8f }, { 0.7f, 0.45f }, { 0.78f, 0.7f }, { 1.0f, 0.4f } }, 8);
		}
		b.tint = kBlack;
		for (int i = 0; i < 2; ++i)
			for (int k = 0; k < 4; ++k) // they hang through a little
			{
				auto at = [&](int n) { const float t = static_cast<float>(n) * 0.25f; return w[i] + (w[i + 1] - w[i]) * t - kUp * (5.0f * t * (1.0f - t)); };
				bar(b, at(k), at(k + 1), 0.2f);
			}
	}
	// A broken line of orange and white round all that.
	{
		const float ax = -20.4f, bx = 1.0f, ay = -28.8f, by = -15.4f;
		for (int c = 0; c < 2; ++c)
		{
			b.tint = c ? Tint{ 0.74f, 0.72f, 0.66f, 0.85f, 0.0f, Smooth } : Tint{ 0.68f, 0.27f, 0.07f, 0.85f, 0.0f, Smooth };
			++b.shape;
			for (int i = c; i < 20; i += 2)
				for (float y : { ay, by })
					b.face(rectAt(ax + 1.07f * static_cast<float>(i), ax + 1.07f * static_cast<float>(i + 1), y, y + 0.7f, g + 0.05f));
			for (int i = c; i < 12; i += 2)
				for (float x : { ax, bx - 0.7f })
					b.face(rectAt(x, x + 0.7f, ay + 0.7f + 1.06f * static_cast<float>(i), ay + 0.7f + 1.06f * static_cast<float>(i + 1), g + 0.05f));
		}
	}
}
void powerPlantPlain(Builder &b) { powerPlant(b, false); }
void powerPlantNuclear(Builder &b) { powerPlant(b, true); }

// The supply centre: a hall under a hipped roof with a deck, a wing behind and one to the right, two
// tanks, crates.
void supplyCentre(Builder &b)
{
	beginChina(b);
	b.gives(-32.0f, 4.0f, 11.0f);
	b.gives(-10.0f, 27.0f, 11.0f);
	b.gives(14.0f, -14.0f, 10.0f);
	const float g = 0.5f;
	b.tint = kYard;
	b.plates = 2.6f;
	b.plate(rect(-51.0f, 41.0f, -46.4f, 47.6f), -0.4f, g, 0.12f);
	b.plate({ { 41.0f, -25.4f }, { 52.0f, -15.4f }, { 52.0f, 17.6f }, { 46.4f, 26.4f }, { 41.0f, 26.4f } }, -0.4f, g, 0.12f);
	b.plate(rect(41.0f, 46.4f, 26.4f, 47.6f), -0.4f, g, 0.12f);
	b.tint = kFlagstone; // floors under the goods
	b.plate(rect(-16.0f, 27.0f, 15.6f, 36.6f), g - 0.1f, g + 0.25f, 0.1f);
	b.plate(rect(-45.0f, -17.0f, 22.0f, 40.0f), g - 0.1f, g + 0.25f, 0.1f);
	b.plate(rect(17.6f, 35.0f, -43.6f, -14.0f), g - 0.1f, g + 0.25f, 0.1f);
	b.plate(rect(-41.0f, -23.6f, -42.0f, -12.4f), g - 0.1f, g + 0.25f, 0.1f);
	b.plates = 1.25f;
	ramp(b, 21.0f, 50.4f, -10.8f, 11.8f, 1.1f, 5.0f);
	medal(b, { 33.4f, 0.5f, 1.15f }, kLeft, kAft, 6.6f);

	// The hall: grey timbers at its mouth.
	const float cy = 0.9f, half = 12.0f, x0 = -15.4f, x1 = 22.8f, top = 16.8f;
	walls(b, { { x1, cy + 10.0f }, { x1, cy + half }, { x0, cy + half }, { x0, cy - half }, { x1, cy - half }, { x1, cy - 10.0f }, { x0 + 2.0f, cy - 10.0f }, { x0 + 2.0f, cy + 10.0f } }, g, 5.8f, top);
	sheet(b, rect(x0 + 1.0f, x1, cy - 10.4f, cy + 10.4f), g + 0.05f, kInside);
	sheet(b, rect(x0 + 1.0f, x1, cy - 10.4f, cy + 10.4f), top - 0.1f, kInside, true);
	{
		Line plan = rect(x0, x1, cy - half, cy + half), deck = rect(-5.4f, 13.2f, cy - 5.9f, cy + 5.9f);
		hipped(b, plan, 16.0f, 7.0f, 2.4f, deck, false);
		sheet(b, deck, 22.95f, kFelt);
		b.tint = kTeam; // the team's frame round the deck
		b.loft({ flat(grown(deck, 0.7f), 22.1f), flat(grown(deck, 0.7f), 23.8f), flat(grown(deck, 0.5f), 24.0f), flat(grown(deck, -0.8f), 24.0f), flat(grown(deck, -0.9f), 22.9f) }, false, false);
		const Line eave = grown(plan, 2.6f);
		for (size_t i = 0; i < 4; ++i) // beams on the hips that run out into horns
		{
			const V3 low = { eave[i].x, eave[i].y, 16.8f }, high = { deck[i].x, deck[i].y, 23.2f }, way = unit(V3{ low.x - high.x, low.y - high.y, 0.0f });
			b.tint = kRoofEdge; b.tint.r *= 0.8f; b.tint.g *= 0.78f; b.tint.b *= 0.75f;
			const V3 side = unit(cross(kUp, way)) * 0.75f, tip = low + way * 1.5f + kUp * 0.7f;
			auto ring = [&](V3 p) { return Ring{ p - side - kUp * 0.5f, p + side - kUp * 0.5f, p + side + kUp * 0.7f, p - side + kUp * 0.7f }; };
			b.block({ ring(high), ring(low), ring(tip) });
			horn(b, tip + kUp * 0.2f + way * 0.8f, way, 1.35f);
		}
	}
	chiller(b, 7.4f, 11.4f, -1.4f, 2.8f, 22.9f, 2.9f);
	chiller(b, -3.0f, 1.4f, -2.2f, 4.0f, 22.9f, 2.6f);
	b.tint = kChinaIron;
	b.turned({ 4.6f, -2.6f, 22.7f }, { 4.6f, -2.6f, 25.4f }, { { 0.0f, 0.6f }, { 0.7f, 0.6f }, { 0.7f, 1.0f }, { 1.0f, 0.3f } }, 8);
	for (float s : { -1.0f, 1.0f })
		timber(b, { x1 + 1.2f, cy + s * 11.0f, g }, 16.6f, 2.2f);
	b.tint = kGreyTimber;
	b.box(x1 + 0.2f, x1 + 2.2f, cy - half, cy + half, 15.2f, 16.8f, 0.15f);
	slogan(b, { 3.8f, cy + half + 0.1f, 5.6f }, kOnLeft, kUp, 7.0f, 4.2f, "gw");
	barred(b, { 17.6f, cy - half, 11.4f }, kFore, 2.6f, 3.0f);

	// The wing behind.
	auto wing = [&](float a0, float a1, float hw) { // along x, from the hall outwards to a0
		walls(b, rect(a0, a1, -hw, hw), g, 4.4f, 11.6f, kFieldStone, kPlasterClean);
		gable(b, a0, a1 - 1.8f, 0.0f, hw, 11.4f, hw * 0.62f, 1.6f, 1.6f, kPlasterClean, false);
		for (float s : { -1.0f, 1.0f })
			horn(b, { a0 - 1.4f, s * (hw + 1.5f), 11.6f }, { 0.0f, s, 0.0f }, 0.85f);
		horn(b, { a0 - 1.7f, 0.0f, 12.9f + hw * 0.62f }, kAft);
	};
	b.aim({ 0.0f, 0.8f, 0.0f }, 0.0f, 0.0f);
	wing(-40.4f, x0, 9.4f);
	for (float s : { -1.0f, 1.0f })
	{
		const V3 right = s > 0.0f ? kOnLeft : kFore;
		for (float x : { -36.6f, -32.6f, -23.6f, -19.6f })
			barred(b, { x, s * 9.4f, 8.2f }, right, 2.4f, 2.6f);
		b.tint = kSealRed;
		b.starOn({ -28.1f, s * 9.4f, 8.2f }, right, kUp, 2.5f, 0.25f);
	}
	b.tint = kChinaTin; // the dark way in at its end, a steel frame round it
	b.plaque({ -41.0f, 0.0f, 5.6f }, kOnBack, kUp, 9.8f, 9.8f, 1.3f, 0.2f);
	b.tint = kBore;
	b.plaque({ -42.2f, 0.0f, 4.9f }, kOnBack, kUp, 7.6f, 8.2f, 0.15f);
	for (float y : { -6.8f, 6.8f })
		lantern(b, { -41.9f, y, 11.4f }, 0.7f);
	b.level();

	// The wing on the right, a green lattice door in its end.
	b.aim({ 3.9f, 0.0f, 0.0f }, 0.0f, 90.0f);
	wing(-35.4f, -10.6f, 9.4f);
	for (float s : { -1.0f, 1.0f })
		for (float x : { -31.6f, -27.2f, -19.8f, -15.4f })
			barred(b, { x, s * 9.4f, 8.2f }, s > 0.0f ? kOnLeft : kFore, 2.4f, 2.6f);
	postedDoor(b, { -36.3f, 0.0f, g }, kOnBack, 9.6f, 9.0f);
	b.level();

	// Two tanks of whitewashed iron, their rims red with rust, moss on top.
	for (float x : { 15.6f, -9.0f })
	{
		const float y = 25.4f;
		b.tint = kGreyStone;
		b.turned({ x, y, g }, { x, y, 2.0f }, { { 0.0f, 10.2f }, { 0.7f, 10.0f }, { 1.0f, 9.5f } }, 20, false);
		b.tint = { 0.60f, 0.62f, 0.61f, 0.7f, 0.05f, Painted, 0.0f, 0.0f, 0.0f, 0.0f, 0.55f };
		b.turned({ x, y, 1.6f }, { x, y, 15.6f }, { { 0.0f, 9.3f }, { 1.0f, 9.3f } }, 20, false);
		b.tint = { 0.42f, 0.19f, 0.15f, 0.8f, 0.05f, Smooth };
		b.turned({ x, y, 14.6f }, { x, y, 17.0f }, { { 0.0f, 9.35f }, { 0.08f, 9.75f }, { 1.0f, 9.75f }, { 1.0f, 8.7f }, { 0.55f, 8.7f } }, 20, false);
		for (float z : { 5.6f, 10.0f })
			b.turned({ x, y, z }, { x, y, z + 0.4f }, { { 0.0f, 9.3f }, { 0.2f, 9.55f }, { 0.8f, 9.55f }, { 1.0f, 9.3f } }, 20, false);
		b.tint = { 0.40f, 0.43f, 0.36f, 0.88f, 0.0f, Concrete };
		b.plate(around(x, y, 8.8f, 20), 15.6f, 16.0f);
		b.tint = kChinaIron;
		b.turned({ x - 3.0f, y - 2.6f, 15.9f }, { x - 3.0f, y - 2.6f, 17.2f }, { { 0.0f, 1.5f }, { 0.8f, 1.5f }, { 1.0f, 1.1f } }, 10);
		ladder(b, { x + 1.4f, y + 9.9f, g }, { x + 1.4f, y + 9.9f, 17.6f }, kOnLeft, 3.4f);
	}
	b.tint = kTin; // the outlet of the first one
	pipe(b, { { 24.2f, 24.6f, 9.4f }, { 27.6f, 24.6f, 9.4f }, { 28.4f, 24.6f, 8.0f }, { 28.4f, 24.6f, 2.0f } }, 1.5f, 10);
	b.turned({ 28.4f, 24.6f, g }, { 28.4f, 24.6f, 3.0f }, { { 0.0f, 2.6f }, { 0.4f, 2.5f }, { 1.0f, 1.5f } }, 10);
	b.tint = kTeam;
	b.turned({ 26.2f, 24.6f, 9.4f }, { 27.0f, 24.6f, 9.4f }, { { 0.0f, 1.95f }, { 1.0f, 1.95f } }, 10);

	// Bottles of gas in threes.
	for (V3 at : { V3{ 36.6f, 30.2f, g }, V3{ -21.6f, 30.6f, g }, V3{ -15.4f, -19.6f, g } })
	{
		b.stamps.clear();
		for (V3 off : { V3{ 1.9f, 0.0f, 0.0f }, V3{ -1.6f, 2.0f, 0.0f }, V3{ -1.6f, -2.0f, 0.0f } })
			b.stamps.push_back({ b.part, at + off });
		b.tint = { 0.56f, 0.55f, 0.55f, 0.5f, 0.2f, Painted, 0.0f, 0.0f, 0.0f, 0.0f, 0.35f };
		b.turned({ 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 9.0f }, { { 0.0f, 1.7f }, { 0.86f, 1.7f }, { 0.96f, 1.2f }, { 1.0f, 0.6f } }, 10);
		b.tint = { 0.30f, 0.22f, 0.21f, 0.6f, 0.1f, Smooth };
		b.turned({ 0.0f, 0.0f, 7.7f }, { 0.0f, 0.0f, 10.0f }, { { 0.0f, 1.76f }, { 0.02f, 1.76f }, { 0.4f, 1.3f }, { 0.55f, 0.65f }, { 0.6f, 0.4f }, { 1.0f, 0.4f } }, 10, false);
		b.stamps = { { b.part } };
	}
	// Stacks of goods: a long orange crate, two pale ones, a long green one on them.
	const Tint orange = { 0.62f, 0.33f, 0.09f, 0.8f, 0.0f, Wood }, pale = { 0.60f, 0.54f, 0.38f, 0.85f, 0.0f, Wood }, green = { 0.25f, 0.25f, 0.12f, 0.8f, 0.0f, Wood }, grey = { 0.42f, 0.38f, 0.32f, 0.85f, 0.0f, Wood };
	static const struct { float x, y, turn; } stacks[3] = { { 25.6f, -24.2f, 0.0f }, { -33.0f, -22.8f, 0.0f }, { -35.4f, 31.0f, 90.0f } };
	for (const auto &s : stacks)
	{
		const float c = std::cos(s.turn * 0.0174533f), n = std::sin(s.turn * 0.0174533f);
		auto at = [&](float x, float y, float z) { return V3{ s.x + c * x - n * y, s.y + n * x + c * y, z }; };
		const float z = g + 0.2f;
		crate(b, at(-4.2f, 0.0f, z), 5.2f, 14.8f, 6.0f, s.turn, orange);
		crate(b, at(2.2f, 3.9f, z), 6.4f, 7.0f, 5.6f, s.turn, pale);
		crate(b, at(2.2f, -3.8f, z), 6.4f, 7.2f, 5.8f, s.turn, grey);
		crate(b, at(-1.0f, 0.1f, z + 6.0f), 6.2f, 15.0f, 5.0f, s.turn + 1.5f, green);
		crate(b, at(7.6f, 3.2f, z), 3.0f, 3.2f, 2.8f, s.turn + 8.0f, pale);
		crate(b, at(7.8f, -1.8f, z), 3.0f, 3.2f, 2.6f, s.turn - 5.0f, grey);
	}
	crate(b, { 39.4f, 24.8f, g }, 3.3f, 3.3f, 3.2f, 5.0f, pale);
	crate(b, { 39.6f, 19.6f, g }, 3.1f, 3.3f, 3.0f, -7.0f, grey);
}
}

const std::vector<Design> &designsChinaBase()
{
	static const std::vector<Design> s_designs = {
		bright(1.63f, { "nbbarracks", {}, {}, {}, barracks, false, true, 4096u }),
		bright(1.63f, { "nbconyard", {}, {}, {}, conyardChina, false, true, 4096u }),
		bright(1.63f, { "nbconyardi", {}, {}, {}, conyardInfantry, false, true, 4096u }),
		bright(1.63f, { "nbconyardn", {}, {}, {}, conyardNuclear, false, true, 4096u }),
		bright(1.63f, { "nbconyardt", {}, {}, {}, conyardTanks, false, true, 4096u }),
		bright(1.79f, { "nbconyard_a2", {}, {}, {}, conyardRadar, false, true, 1024u }),
		bright(0.77f, { "nbconyard_a7", {}, {}, {}, conyardDoor, false, true, 1024u }),
		bright(1.58f, { "nbwarfact", {}, {}, {}, warFactory, false, true, 4096u }),
		bright(1.49f, { "nbwarfact_a1", {}, {}, {}, warCraneIdle, false, true, 1024u }),
		bright(1.49f, { "nbwarfact_a2", {}, {}, {}, warCraneBusy, false, true, 1024u }),
		bright(1.52f, { "nbwarfact_a7", {}, {}, {}, warBaskets, false, true, 1024u }),
		bright(1.61f, { "nbwarfact_a8", {}, {}, {}, warDoors, false, true, 1024u }),
		bright(1.55f, { "nbairfield", {}, {}, {}, airfield, false, true, 4096u }),
		bright(1.31f, { "nbairfield_a8", {}, {}, {}, airfieldDoorOpen, false, true, 1024u }),
		bright(1.51f, { "nbairfield_a9", {}, {}, {}, airfieldDoorMiddle, false, true, 1024u }),
		bright(1.56f, { "nbairfield_a10", {}, {}, {}, airfieldDoorRight, false, true, 1024u }),
		bright(1.63f, { "nbpwrplant", {}, {}, {}, powerPlantPlain, false, true, 4096u }),
		bright(1.68f, { "nbpwrpti", {}, {}, {}, powerPlantNuclear, false, true, 4096u }),
		bright(1.68f, { "nbsupcent", {}, {}, {}, supplyCentre, false, true, 4096u }),
	};
	return s_designs;
}

}
}
}
