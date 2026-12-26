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

// FILE: FamModelsGLADefences.cpp ///////////////////////////////////////////////////
// Fire & Manoeuvre: the GLA's defences, tunnels, palace and Scud Storm; see FamModel.h.
/////////////////////////////////////////////////////////////////////////////////

// GeneralsX @feature Jarrod Strachan 23/12/2026 New models: the GLA's defences, tunnels, palace and Scud Storm.
#include "FamModelKitGLA.h"

namespace GeneralsX
{
namespace Graphics
{
namespace FamModel
{
namespace
{
const Tint kDust = { 0.47f, 0.37f, 0.26f, 0.95f, 0.0f, Earth }, kTurned = { 0.37f, 0.27f, 0.17f, 0.95f, 0.0f, Earth }, kDug = { 0.38f, 0.30f, 0.21f, 0.95f, 0.0f, Earth }, kWet = { 0.20f, 0.15f, 0.10f, 0.95f, 0.0f, Earth }, kPalaceWall = { 0.80f, 0.71f, 0.49f, 0.9f, 0.0f, Plaster, 0.56f, 0.41f, 0.22f, 1.15f }, kCourt = { 0.41f, 0.34f, 0.25f, 0.92f, 0.0f, Stone, 0.25f, 0.20f, 0.15f }, kYard = { 0.36f, 0.29f, 0.20f, 0.93f, 0.0f, Stone, 0.23f, 0.18f, 0.12f }, kAttic = { 0.62f, 0.50f, 0.36f, 0.9f, 0.0f, Plaster, 0.50f, 0.37f, 0.23f, 0.95f }, kFrieze = { 0.30f, 0.22f, 0.15f, 0.9f, 0.0f, Stone, 0.16f, 0.11f, 0.07f },
	kWornTile = { 0.12f, 0.36f, 0.38f, 0.45f, 0.0f, Stone, 0.30f, 0.27f, 0.20f }, kPaleTile = { 0.55f, 0.66f, 0.58f, 0.5f, 0.0f, Smooth }, kWater = { 0.07f, 0.24f, 0.40f, 0.05f }, kWarmStone = { 0.57f, 0.50f, 0.39f, 0.92f, 0.0f, Stone, 0.37f, 0.30f, 0.21f },
	kRedTin = { 0.48f, 0.16f, 0.08f, 0.75f, 0.1f, Scrap, 0.30f, 0.11f, 0.06f }, kPaleTin = { 0.62f, 0.60f, 0.54f, 0.65f, 0.2f, Scrap, 0.50f, 0.20f, 0.09f }, kBlueTin = { 0.36f, 0.40f, 0.44f, 0.6f, 0.3f, Scrap, 0.30f, 0.19f, 0.12f },
	kLime = { 0.33f, 0.50f, 0.08f, 0.45f, 0.0f, Painted, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f }, kPaleLime = { 0.52f, 0.62f, 0.34f, 0.5f, 0.0f, Painted, 0.0f, 0.0f, 0.0f, 0.0f, 0.25f }, kRocket = { 0.60f, 0.63f, 0.55f, 0.45f, 0.0f, Painted, 0.0f, 0.0f, 0.0f, 0.0f, 0.12f }, kRocketDark = { 0.33f, 0.34f, 0.21f, 0.5f, 0.0f, Painted, 0.0f, 0.0f, 0.0f, 0.0f, 0.15f },
	kPlating = { 0.25f, 0.29f, 0.34f, 0.5f, 0.35f, Painted, 0.0f, 0.0f, 0.0f, 0.0f, 0.35f }, kHatchSteel = { 0.19f, 0.21f, 0.235f, 0.5f, 0.35f, Painted, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f }, kSeaCrate = { 0.25f, 0.33f, 0.18f, 0.8f, 0.0f, Wood }, kWarning = { 0.80f, 0.62f, 0.08f, 0.6f, 0.0f, Smooth }, kCharred = { 0.10f, 0.085f, 0.075f, 0.95f, 0.0f, Wood }, kSooty = { 0.32f, 0.33f, 0.35f, 0.7f, 0.2f, Scrap, 0.17f, 0.12f, 0.09f }, kPly = { 0.40f, 0.20f, 0.09f, 0.85f, 0.0f, Wood }, kEmber = { 0.24f, 0.055f, 0.012f, 0.8f, 0.0f, Glow },
	kConcrete = { 0.53f, 0.51f, 0.46f, 0.9f, 0.0f, Concrete }, kNet = { 0.29f, 0.31f, 0.12f, 0.95f, 0.0f, Cloth }, kFlagRed = { 0.40f, 0.14f, 0.06f, 0.92f, 0.0f, Cloth, 0.33f, 0.11f, 0.05f, 0.4f };

// Nothing in the ground is even.
float rough(float x, float y) { return 0.5f * std::sin(x * 0.43f + 1.3f * std::sin(y * 0.21f)) + 0.35f * std::sin(y * 0.57f + 0.9f * std::sin(x * 0.31f) + 2.0f) + 0.25f * std::sin((x + y) * 1.13f); }
// Laid as earth. Its cells are bent: counted among what gives shade they would darken themselves in spots.
void soil(Builder &b, const std::vector<Ring> &rings, bool closed)
{
	const bool was = b.loose;
	b.loose = true;
	b.skin(rings, closed, closed, 0.9f);
	b.loose = was;
}
// Earth heaped up from x0 to x1, between two edges and as high as told; under it down to foot.
void heap(Builder &b, float x0, float x1, int nx, int ny, const std::function<float(float)> &left, const std::function<float(float)> &right, const std::function<float(float, float)> &height, float foot = -1.0f)
{
	std::vector<Ring> rings;
	for (int i = 0; i <= nx; ++i)
	{
		const float x = x0 + (x1 - x0) * static_cast<float>(i) / static_cast<float>(nx), y0 = right(x), y1 = left(x);
		Ring r;
		for (int k = 0; k <= ny; ++k)
		{
			const float y = y0 + (y1 - y0) * static_cast<float>(k) / static_cast<float>(ny);
			r.push_back({ x, y, height(x, y) });
		}
		r.push_back({ x, y1, foot });
		r.push_back({ x, y0, foot });
		rings.push_back(r);
	}
	soil(b, rings, true);
}
// Sandbags along a way, so many high.
void bagWall(Builder &b, const Line &way, float z, int rows, float size = 1.7f)
{
	const float top = 1.15f * 0.86f * size * static_cast<float>(rows - 1);
	for (size_t i = 0; i + 1 < way.size(); ++i)
	{
		bags(b, { way[i].x, way[i].y, z }, { way[i + 1].x, way[i + 1].y, z }, rows - 1, size);
		bags(b, { way[i].x, way[i].y, z + top }, { way[i + 1].x, way[i + 1].y, z + top }, 1, size); // these lie in the light
	}
}
// Our sign, only that part of it beyond a plane: for what is cut in two.
void crestPart(Builder &b, V3 at, V3 right, V3 up, float r, Tint paint, V3 n, float from)
{
	std::vector<Part> parts;
	std::vector<Poly> polys;
	Builder whole{ parts };
	whole.on("BODY");
	whole.polys = &polys;
	crest(whole, at, right, up, r, paint);
	b.tint = paint;
	++b.shape;
	for (const Poly &p : polys)
	{
		Ring ring;
		for (V3 q : p.at)
			ring.push_back(q * (1.0f / whole.metre));
		Ring kept;
		for (size_t i = 0; i < ring.size(); ++i)
		{
			const V3 c = ring[i], d = ring[(i + 1) % ring.size()];
			const float u = dot(c, n) - from, v = dot(d, n) - from;
			if (u >= 0.0f)
				kept.push_back(c);
			if ((u > 0.0f && v < 0.0f) || (u < 0.0f && v > 0.0f))
				kept.push_back(c + (d - c) * (u / (u - v)));
		}
		if (kept.size() > 2)
			b.face(kept);
	}
}
// A warning: a yellow board, on it a black drop over two bars.
void poison(Builder &b, V3 at, V3 right, V3 up, float r)
{
	const V3 out = unit(cross(right, up));
	b.tint = kBlack;
	b.plaque(at, right, up, { { -r, 0.0f }, { 0.0f, -r }, { r, 0.0f }, { 0.0f, r } }, 0.16f);
	b.tint = kWarning;
	b.plaque(at + out * 0.16f, right, up, { { -r * 0.86f, 0.0f }, { 0.0f, -r * 0.86f }, { r * 0.86f, 0.0f }, { 0.0f, r * 0.86f } }, 0.05f);
	b.tint = kBlack;
	b.plaque(at + out * 0.21f, right, up, { { -r * 0.2f, -r * 0.02f }, { -r * 0.12f, -r * 0.16f }, { r * 0.12f, -r * 0.16f }, { r * 0.2f, -r * 0.02f }, { 0.0f, r * 0.52f } }, 0.05f);
	for (float s : { -1.0f, 1.0f })
		b.plaque(at + out * 0.21f - unit(up) * (r * 0.36f), unit(right) + unit(up) * (0.35f * s), up, r * 0.62f, r * 0.13f, 0.05f + 0.01f * s);
}
// An old tyre lying at any angle; at: its middle.
void oldTyre(Builder &b, V3 at, float up, float left, float r = 2.1f)
{
	b.aim(at, up, left);
	b.tint = kRubber;
	b.turned({ -r * 0.33f, 0.0f, 0.0f }, { r * 0.33f, 0.0f, 0.0f }, { { 0.3f, r * 0.55f }, { 0.0f, r * 0.64f }, { 0.0f, r * 0.86f }, { 0.16f, r }, { 0.84f, r }, { 1.0f, r * 0.86f }, { 1.0f, r * 0.64f }, { 0.7f, r * 0.55f } }, 12, false);
	b.tint = kBore;
	b.turned({ -r * 0.1f, 0.0f, 0.0f }, { r * 0.1f, 0.0f, 0.0f }, { { 0.0f, r * 0.58f }, { 1.0f, r * 0.58f } }, 12);
	b.level();
}
// Blocks of masonry and slabs that lie about.
void block(Builder &b, V3 at, float up, float left, float w, float d, float h, Tint of)
{
	b.aim(at, up, left);
	b.tint = of;
	b.box(-w * 0.5f, w * 0.5f, -d * 0.5f, d * 0.5f, -h * 0.5f, h * 0.5f, h * 0.12f);
	b.level();
}
void jar(Builder &b, float x, float y, float z, float h = 3.4f, Tint clay = { 0.50f, 0.27f, 0.13f, 0.75f, 0.0f, Smooth })
{
	b.tint = clay;
	b.turned({ x, y, z }, { x, y, z + h }, { { 0.0f, h * 0.17f }, { 0.25f, h * 0.31f }, { 0.55f, h * 0.30f }, { 0.8f, h * 0.13f }, { 0.92f, h * 0.12f }, { 1.0f, h * 0.18f }, { 1.0f, h * 0.10f }, { 0.9f, h * 0.08f } }, 9);
}

// PALACE ///////////////////////////////////////////////////////////////////////

// A house of the palace: walls up to za, above them an attic of paler stone that ends in a dark frieze with studs.
void grand(Builder &b, const Line &plan, float z0, float za, float z1, bool band)
{
	adobe(b, plan, z0, za, kPalaceWall);
	const float lip = z1 - 1.9f;
	b.tint = kAttic;
	b.loft({ flat(plan, za - 0.4f), flat(grown(plan, 0.45f), za), flat(grown(plan, 0.35f), lip) }, false, false);
	b.tint = kFrieze;
	b.loft({ flat(grown(plan, 0.3f), lip - 0.1f), flat(grown(plan, 0.75f), lip), flat(grown(plan, 0.8f), z1 - 0.3f) }, false, false);
	b.tint = kOldWood;
	b.loft({ flat(grown(plan, 0.8f), z1 - 0.32f), flat(grown(plan, 1.0f), z1 - 0.3f), flat(grown(plan, 1.0f), z1), flat(grown(plan, -0.9f), z1), flat(grown(plan, -1.0f), z1 - 2.6f) }, false, false);
	b.tint = kWarmStone;
	++b.shape;
	b.face(flat(grown(plan, -0.9f), z1 - 2.3f));
	b.tint = kGilt;
	b.tint.kind = Bare;
	const Line edge = grown(plan, 0.77f);
	const std::vector<Stamp> was = b.stamps;
	for (size_t i = 0; i < edge.size(); ++i)
	{
		const V3 p = { edge[i].x, edge[i].y, 0.0f }, q = { edge[(i + 1) % edge.size()].x, edge[(i + 1) % edge.size()].y, 0.0f }, right = unit(q - p);
		const float length = std::sqrt(dot(q - p, q - p));
		const int studs = std::max(static_cast<int>(length / 2.1f), 1);
		b.stamps.clear();
		for (int k = 0; k < studs; ++k)
			b.stamps.push_back({ b.part, right * (length * static_cast<float>(k) / static_cast<float>(studs)) });
		b.plaque(p + right * (length * 0.5f / static_cast<float>(studs)) + kUp * (lip + 0.82f), right, kUp, { { -0.55f, 0.0f }, { 0.0f, -0.55f }, { 0.55f, 0.0f }, { 0.0f, 0.55f } }, 0.12f);
	}
	b.stamps = was;
	if (!band)
		return;
	b.tint = kTeam;
	b.loft({ flat(grown(plan, 0.1f), za - 1.5f), flat(grown(plan, 0.95f), za - 1.4f), flat(grown(plan, 0.9f), za + 0.5f), flat(grown(plan, 0.3f), za + 0.6f) }, false, false);
}
// Beams crossed and wired together, to keep vehicles out.
void knifeRest(Builder &b, V3 at, float turn, float length)
{
	const V3 d = { std::cos(turn * 0.0174533f), std::sin(turn * 0.0174533f), 0.0f }, n = { -d.y, d.x, 0.0f }, from = at - d * (length * 0.5f);
	b.tint = kOldWood;
	bar(b, from + kUp * 2.6f, from + d * length + kUp * 2.6f, 0.45f);
	const int pairs = std::max(static_cast<int>(length / 4.0f), 2);
	const std::vector<Stamp> was = b.stamps;
	b.stamps.clear();
	for (int i = 0; i < pairs; ++i)
		b.stamps.push_back({ b.part, d * (length * (static_cast<float>(i) + 0.5f) / static_cast<float>(pairs)) });
	bar(b, from - n * 2.5f, from + n * 2.5f + kUp * 5.2f, 0.42f);
	bar(b, from + n * 2.5f + d * 0.6f, from - n * 2.5f + d * 0.6f + kUp * 5.2f, 0.42f);
	b.stamps = was;
	b.mesh(from + kUp * 2.4f, from + d * length + kUp * 2.4f, 2.8f, true);
}
void palace(Builder &b, bool fortified, bool wired)
{
	beginGLA(b);
	b.gives(-24.0f, 8.0f, 17.0f);
	b.gives(29.0f, 45.0f, 15.0f);
	b.gives(-8.0f, -36.0f, 14.0f);
	const float g = 0.6f;
	b.tint = kYard;
	b.plate(rect(-37.8f, 37.4f, -52.4f, 52.4f), 0.0f, g, 0.15f);
	b.tint = kCourt; // the court, laid with paler stone
	b.box(-25.0f, 23.4f, -35.4f, 35.4f, g - 0.2f, g + 0.12f);
	b.tint = kFrieze; // a border of dark stone round it, and one of blue tiles
	outline(b, -27.4f, 26.0f, -38.0f, 38.0f, g + 0.1f, 3.0f);
	b.tint = kWornTile;
	stripe(b, 11.0f, 15.6f, -23.4f, 23.4f, g + 0.2f);
	stripe(b, -2.0f, 11.0f, 18.8f, 23.4f, g + 0.2f);
	stripe(b, -2.0f, 11.0f, -23.4f, -18.8f, g + 0.2f);
	{
		const std::vector<Stamp> was = b.stamps;
		auto row = [&](V3 at, V3 step, int n, float r, Tint of) {
			b.stamps.clear();
			for (int i = 0; i < n; ++i)
				b.stamps.push_back({ b.part, step * static_cast<float>(i) });
			b.tint = of;
			++b.shape;
			b.face({ at + kAft * r, at + kRight * r, at + kFore * r, at + kLeft * r });
		};
		const float z = g + 0.26f;
		row({ 13.3f, -21.1f, z }, { 0.0f, 3.25f, 0.0f }, 14, 1.35f, kPaleTile);
		row({ 9.6f, 21.1f, z }, { -3.2f, 0.0f, 0.0f }, 4, 1.35f, kPaleTile);
		row({ 9.6f, -21.1f, z }, { -3.2f, 0.0f, 0.0f }, 4, 1.35f, kPaleTile);
		const Tint pale = { 0.52f, 0.43f, 0.31f, 0.9f, 0.0f, Smooth };
		row({ 24.5f, -35.0f, z - 0.08f }, { 0.0f, 3.5f, 0.0f }, 21, 1.0f, pale);
		row({ -25.9f, -35.0f, z - 0.08f }, { 0.0f, 3.5f, 0.0f }, 21, 1.0f, pale);
		row({ 21.4f, 36.5f, z - 0.08f }, { -3.5f, 0.0f, 0.0f }, 14, 1.0f, pale);
		row({ 21.4f, -36.5f, z - 0.08f }, { -3.5f, 0.0f, 0.0f }, 14, 1.0f, pale);
		b.stamps = was;
	}
	// The pool.
	b.tint = kGilt;
	b.tint.kind = Stone;
	b.tint.metal = 0.0f;
	b.tint.rough = 0.7f;
	b.frame(11.6f, 23.6f, -6.0f, 6.0f, g, 1.3f, 1.5f);
	b.tint = kWornTile;
	b.frame(12.9f, 22.3f, -4.7f, 4.7f, g, 0.8f, 1.1f);
	b.tint = kWater;
	stripe(b, 13.6f, 21.6f, -4.0f, 4.0f, g + 0.7f);
	b.tint = kOldIron; // a spout in the middle of it
	b.turned({ 17.6f, 0.0f, g }, { 17.6f, 0.0f, 3.6f }, { { 0.0f, 1.0f }, { 0.35f, 0.5f }, { 0.6f, 0.35f }, { 0.7f, 1.3f }, { 0.8f, 1.35f }, { 0.76f, 0.4f }, { 1.0f, 0.2f } }, 10);

	yardWall(b, { { 37.2f, 24.6f }, { 37.2f, 34.0f } }, 0.0f, 9.6f, 1.5f);
	yardWall(b, { { 37.2f, -34.0f }, { 37.2f, -24.6f } }, 0.0f, 9.6f, 1.5f);
	yardWall(b, { { 22.0f, 52.4f }, { -38.0f, 52.4f }, { -38.0f, -52.4f }, { 22.0f, -52.4f } }, 0.0f, 9.6f, 1.6f);
	for (float s : { -1.0f, 1.0f })
	{
		ringedPost(b, 37.4f, s * 24.4f, 0.0f, 16.4f, 2.1f);
		ringedPost(b, -38.2f, s * 52.2f, 0.0f, 16.4f, 2.1f);
	}

	// The great hall under its dome.
	const float top = 28.8f;
	grand(b, rect(-32.0f, 8.4f, -10.6f, 10.6f), g, 22.0f, top, false);
	b.tint = kTar;
	b.box(-28.6f, -21.4f, -6.0f, 6.0f, top - 2.4f, top - 2.0f, 0.1f);
	b.tint = kFrieze;
	b.frame(-29.4f, -20.6f, -6.8f, 6.8f, top - 2.4f, 1.0f, 0.7f);
	b.tint = kTeam;
	b.loft({ flat(around(-10.7f, 0.0f, 9.3f, 6), top - 2.4f), flat(around(-10.7f, 0.0f, 9.6f, 6), top - 0.6f), flat(around(-10.7f, 0.0f, 9.6f, 6), top + 0.7f), flat(around(-10.7f, 0.0f, 8.2f, 6), top + 1.0f) }, false, false);
	dome(b, -10.7f, 0.0f, 8.2f, top - 0.4f, 1.6f, 7.6f, 12, 6.4f);
	archway(b, { 8.4f, 0.0f, g }, kOnFront, 8.0f, 13.6f);
	b.tint = kAwningRed; // a carpet before it
	b.box(8.9f, 11.0f, -3.4f, 3.4f, g, g + 0.36f);
	slots(b, { 8.4f, 7.6f, 12.4f }, kOnFront, { 0.0f, -15.2f, 0.0f }, 2, 1.7f, 4.6f, fortified);
	slots(b, { -4.0f, 10.6f, 18.4f }, kOnLeft, { -8.0f, 0.0f, 0.0f }, 3, 1.7f, 3.8f, fortified);
	slots(b, { -20.0f, -10.6f, 18.4f }, kFore, { 8.0f, 0.0f, 0.0f }, 3, 1.7f, 3.8f, fortified);
	slots(b, { -26.0f, 10.6f, 9.4f }, kOnLeft, { 0.0f, 0.0f, 0.0f }, 1, 1.7f, 4.2f, fortified);
	slots(b, { -26.0f, -10.6f, 9.4f }, kFore, { 0.0f, 0.0f, 0.0f }, 1, 1.7f, 4.2f, fortified);
	slots(b, { -32.0f, 6.0f, 12.0f }, kOnBack, { 0.0f, -6.0f, 0.0f }, 3, 1.9f, 5.0f, fortified);
	// Wings either side, joined to it by an arch.
	for (float s : { -1.0f, 1.0f })
	{
		const float in = s * 23.6f, out = s * 43.0f;
		grand(b, rect(-22.0f, 2.0f, std::min(in, out), std::max(in, out)), g, 17.4f, 23.4f, true);
		b.tint = kTar;
		b.box(-15.4f, -5.0f, s * 33.3f - 4.8f, s * 33.3f + 4.8f, 21.0f, 21.5f, 0.1f);
		b.tint = kFrieze;
		b.frame(-16.2f, -4.2f, s * 33.3f - 5.6f, s * 33.3f + 5.6f, 21.0f, 1.0f, 0.8f);
		b.tint = kPalaceWall;
		const float a = s > 0.0f ? 10.4f : -24.2f;
		b.beam({ { a, 0.3f }, { a + 1.6f, 0.3f }, { a + 1.6f, 7.4f }, { a + 2.8f, 10.0f }, { a + 6.9f, 12.4f }, { a + 11.0f, 10.0f }, { a + 12.2f, 7.4f }, { a + 12.2f, 0.3f }, { a + 13.8f, 0.3f }, { a + 13.8f, 15.4f }, { a, 15.4f } }, -17.0f, -2.6f);
		b.tint = kOldWood;
		b.box(-17.5f, -2.1f, std::min(s * 10.8f, s * 23.4f), std::max(s * 10.8f, s * 23.4f), 15.3f, 16.0f, 0.12f);
		b.tint = kAttic;
		b.box(-16.4f, -3.2f, std::min(s * 11.0f, s * 23.2f), std::max(s * 11.0f, s * 23.2f), 15.9f, 16.5f, 0.12f);
		const V3 outside = s > 0.0f ? kOnLeft : kFore;
		slots(b, { -15.6f, out, 9.4f }, outside, { 11.4f, 0.0f, 0.0f }, 2, 1.6f, 4.0f, fortified);
		slots(b, { -22.0f, s * 38.4f, 9.4f }, kOnBack, { 0.0f, -s * 10.0f, 0.0f }, 2, 1.6f, 4.0f, fortified);
		slot(b, { 2.0f, s * 25.6f, 8.6f }, kOnFront, 1.4f, 3.8f, fortified);
		b.tint = kOldWood;
		b.plaque({ 2.0f, s * 33.4f, g + 4.4f }, kOnFront, kUp, 5.2f, 8.8f, 0.5f, 0.1f);
		b.tint = kDoorIron;
		b.plaque({ 2.5f, s * 33.4f, g + 4.2f }, kOnFront, kUp, 4.2f, 8.0f, 0.2f, 0.06f);
	}
	{
		static const char *const one[3] = { "TARP01", "TARP02", "TARP03" }, *const two[3] = { "TARP04", "TARP05", "TARP06" };
		const V3 l[4] = { { 1.6f, 33.0f, 16.0f }, { 7.8f, 33.0f, 11.8f }, { 11.8f, 33.0f, 10.8f }, { 14.8f, 33.0f, 10.4f } };
		V3 r[4];
		for (int i = 0; i < 4; ++i)
			r[i] = { l[i].x, -32.2f, l[i].z };
		awning(b, l, kLeft, 12.6f, one, g);
		awning(b, r, kLeft, 12.6f, two, g);
	}
	b.tint = kAttic; // a chimney
	b.box(-19.6f, -16.8f, -39.8f, -37.0f, 21.0f, 25.2f, 0.15f);
	b.tint = kBore;
	b.box(-19.0f, -17.4f, -39.2f, -37.6f, 25.0f, 25.3f);
	// Towers at the front corners, their feet broad.
	for (float s : { -1.0f, 1.0f })
	{
		const float y0 = std::min(s * 35.0f, s * 53.0f), y1 = std::max(s * 35.0f, s * 53.0f);
		b.tint = kPalaceWall;
		b.loft({ rectAt(19.8f, 39.4f, y0 - (s < 0.0f ? 1.4f : 2.0f), y1 + (s < 0.0f ? 2.0f : 1.4f), -0.2f), rectAt(21.2f, 38.2f, y0, y1, 9.8f) }, false, false);
		grand(b, rect(21.2f, 38.2f, y0, y1), 9.4f, 9.8f, 16.4f, false);
		dome(b, 29.7f, s * 44.0f, 7.0f, 14.0f, 1.8f, 7.2f, 12, 4.8f);
		const V3 outside = s > 0.0f ? kOnLeft : kFore, inside = s > 0.0f ? kFore : kOnLeft;
		slot(b, { 29.7f, s * 53.7f, 6.4f }, outside, 9.0f, 1.2f, fortified);
		slot(b, { 38.75f, s * 44.0f, 6.4f }, kOnFront, 9.0f, 1.2f, fortified);
		slots(b, { 25.4f, s * 34.6f, 6.0f }, inside, { 8.6f, 0.0f, 0.0f }, 2, 1.2f, 2.6f, fortified);
	}
	// What stands about in the court.
	for (float s : { -1.0f, 1.0f })
	{
		b.tint = kMudBrick; // a palm in a tub
		b.turned({ 6.0f, s * 15.0f, g }, { 6.0f, s * 15.0f, 3.2f }, { { 0.0f, 1.7f }, { 0.85f, 2.0f }, { 0.86f, 2.3f }, { 1.0f, 2.3f }, { 1.0f, 1.8f }, { 0.9f, 1.7f } }, 8);
		b.tint = kPole;
		b.turned({ 6.0f, s * 15.0f, 2.8f }, { 6.4f, s * 15.0f, 9.0f }, { { 0.0f, 0.55f }, { 1.0f, 0.36f } }, 6);
		b.tint = { 0.13f, 0.22f, 0.07f, 0.8f, 0.0f, Cloth, 0.18f, 0.25f, 0.08f, 0.2f };
		for (int i = 0; i < 7; ++i)
		{
			const float a = 0.8976f * static_cast<float>(i) + 0.3f * s;
			const V3 o = { 6.4f, s * 15.0f, 8.8f }, d = { std::cos(a), std::sin(a), 0.0f }, n = { -d.y, d.x, 0.0f };
			b.block({ { o - n * 0.15f, o + n * 0.15f, o + n * 0.15f + kUp * 0.2f, o - n * 0.15f + kUp * 0.2f }, { o + d * 2.2f + kUp * 1.0f - n * 0.75f, o + d * 2.2f + kUp * 1.0f + n * 0.75f, o + d * 2.2f + kUp * 1.3f + n * 0.3f, o + d * 2.2f + kUp * 1.3f - n * 0.3f }, { o + d * 4.6f - kUp * 1.2f - n * 0.08f, o + d * 4.6f - kUp * 1.2f + n * 0.08f, o + d * 4.6f - kUp * 1.1f + n * 0.08f, o + d * 4.6f - kUp * 1.1f - n * 0.08f } });
		}
	}
	b.tint = kAwningRed; // rugs and cushions in the shade
	b.box(5.0f, 11.0f, 29.0f, 37.0f, g, g + 0.35f);
	b.box(5.0f, 11.0f, -36.2f, -28.2f, g, g + 0.35f);
	b.tint = kAwningPale;
	b.box(5.6f, 7.6f, 30.0f, 32.0f, g + 0.3f, g + 1.3f, 0.35f);
	b.box(5.6f, 7.6f, 33.6f, 35.6f, g + 0.3f, g + 1.3f, 0.35f);
	jar(b, 3.8f, 29.0f, g);
	jar(b, 4.0f, -39.6f, g, 4.0f);
	jar(b, 6.4f, -41.4f, g, 3.0f, { 0.28f, 0.27f, 0.26f, 0.7f, 0.0f, Smooth });
	jar(b, 26.6f, 10.2f, g, 3.6f);
	crate(b, { 9.4f, 45.6f, g }, 4.6f, 3.8f, 3.4f, 12.0f, kOldWood);
	crate(b, { 4.2f, 47.0f, g }, 3.6f, 3.6f, 3.0f, 40.0f, kSeaCrate);
	crate(b, { -29.0f, 45.0f, g }, 5.0f, 4.0f, 3.6f, 80.0f, kOldWood);
	crate(b, { -30.0f, -20.0f, g }, 4.4f, 4.4f, 3.8f, 20.0f, kOldWood);
	drum(b, { -33.6f, -46.0f, g }, { 0.40f, 0.20f, 0.12f, 0.6f, 0.1f, Smooth });
	drum(b, { -30.0f, -47.4f, g }, { 0.20f, 0.27f, 0.30f, 0.6f, 0.1f, Smooth });

	if (fortified)
	{
		const float x = -41.2f, y = 55.4f; // stones against the walls, round the domes and along the hall's roof
		stonework(b, { 40.2f, y, 0.0f }, { x, y, 0.0f }, 4.6f);
		stonework(b, { x + 0.4f, y + 0.8f, 0.0f }, { x + 0.4f, -y - 0.8f, 0.0f }, 4.6f);
		stonework(b, { x, -y, 0.0f }, { 40.2f, -y, 0.0f }, 4.6f);
		for (float s : { -1.0f, 1.0f })
		{
			stonework(b, { 41.4f, s * 57.0f, 0.0f }, { 41.4f, s * 33.0f, 0.0f }, 4.6f);
			for (float i : { 22.0f, 37.4f })
				stonework(b, { i, s * 35.0f, 16.0f }, { i, s * 53.0f, 16.0f }, 2.8f, 1.2f);
			for (float i : { 35.8f, 52.2f })
				stonework(b, { 21.4f, s * i, 16.0f }, { 38.0f, s * i, 16.0f }, 2.8f, 1.2f);
			stonework(b, { -32.8f, s * 9.4f, top - 0.4f }, { 9.2f, s * 9.4f, top - 0.4f }, 4.6f, 2.0f);
		}
		stonework(b, { 7.0f, -10.0f, top - 0.4f }, { 7.0f, 10.0f, top - 0.4f }, 4.6f, 2.0f);
		stonework(b, { -30.8f, -10.0f, top - 0.4f }, { -30.8f, 10.0f, top - 0.4f }, 4.6f, 2.0f);
		razorWire(b, { { 7.0f, 9.4f, top + 3.4f }, { 7.0f, -9.4f, top + 3.4f }, { -30.8f, -9.4f, top + 3.4f }, { -30.8f, 9.4f, top + 3.4f }, { 7.0f, 9.4f, top + 3.4f } }, 4.4f);
		for (float s : { -1.0f, 1.0f })
			razorWire(b, { { 1.6f, s * 24.0f, 22.8f }, { 1.6f, s * 42.6f, 22.8f }, { -21.6f, s * 42.6f, 22.8f }, { -21.6f, s * 24.0f, 22.8f }, { 1.6f, s * 24.0f, 22.8f } }, 4.2f);
		b.tint = kOldWood; // planks across the door
		const float lean[4] = { 0.30f, -0.22f, 0.10f, -0.34f };
		for (int i = 0; i < 4; ++i)
			b.plaque({ 9.3f + 0.24f * static_cast<float>(i), 0.3f, 2.8f + 2.7f * static_cast<float>(i) }, unit(V3{ 0.0f, 1.0f, lean[i] }), unit(V3{ 0.0f, -lean[i], 1.0f }), 11.0f, 1.5f, 0.22f, 0.06f);
		knifeRest(b, { 34.4f, 9.6f, g }, 84.0f, 12.0f);
		knifeRest(b, { 33.6f, -10.6f, g }, 97.0f, 12.0f);
		knifeRest(b, { 17.0f, -28.6f, g }, 25.0f, 9.0f);
	}
	b.hidden = !wired;
	for (float s : { -1.0f, 1.0f }) // soldiers in it: sandbags before the towers, wire on them, their flags
	{
		if (!fortified)
		{
			bagWall(b, { { 14.0f, s * 56.0f }, { 40.0f, s * 56.4f } }, 0.0f, 3);
			bagWall(b, { { 41.8f, s * 55.0f }, { 41.8f, s * 31.0f } }, 0.0f, 3);
		}
		else
			bagWall(b, { { 45.0f, s * 55.0f }, { 45.0f, s * 34.0f } }, 0.0f, 3);
		const float z = fortified ? 18.2f : 16.2f;
		razorWire(b, { { 22.0f, s * 35.6f, z }, { 37.4f, s * 35.6f, z }, { 37.4f, s * 52.4f, z }, { 22.0f, s * 52.4f, z }, { 22.0f, s * 35.6f, z } }, 3.6f);
		if (!fortified)
			for (float i : { 7.6f, -31.2f })
				razorWire(b, { { i, s * 1.5f, top }, { i, s * 9.8f, top } }, 3.6f);
		b.tint = kPole;
		b.turned({ 21.8f, s * 35.6f, 15.0f }, { 21.8f, s * 35.6f, 28.6f }, { { 0.0f, 0.36f }, { 1.0f, 0.24f } }, 6);
		b.tint = kTeam;
		b.block({ { { 21.7f, s * 35.6f, 28.2f }, { 21.9f, s * 35.6f, 28.2f }, { 21.9f, s * 35.6f, 22.4f }, { 21.7f, s * 35.6f, 22.4f } }, { { 18.0f, s * 35.6f + 0.7f, 27.6f }, { 18.2f, s * 35.6f + 0.9f, 27.6f }, { 18.2f, s * 35.6f + 0.9f, 21.9f }, { 18.0f, s * 35.6f + 0.7f, 21.9f } }, { { 14.2f, s * 35.6f - 0.2f, 27.0f }, { 14.4f, s * 35.6f, 27.0f }, { 14.4f, s * 35.6f, 22.0f }, { 14.2f, s * 35.6f - 0.2f, 22.0f } } });
		b.box(21.0f, 38.4f, s * 53.95f - 0.25f, s * 53.95f + 0.25f, 11.2f, 13.6f);
	}
	b.hidden = false;
}
void palace(Builder &b) { palace(b, false, b.manned); }
void palaceFortified(Builder &b) { palace(b, true, false); }
void palaceHeld(Builder &b) { palace(b, true, true); }

// SCUD STORM ///////////////////////////////////////////////////////////////////

// The nine ramps round the tank. Their joints are numbered otherwise than the missiles on them.
struct Ramp { float x, y, turn; int joint, missile; };
const Ramp kRamps[9] = { { 1.1f, -21.1f, -90.0f, 1, 1 }, { -11.6f, -21.0f, -116.0f, 2, 5 }, { -22.5f, -5.7f, -172.9f, 3, 2 }, { -21.6f, 6.9f, 163.0f, 4, 7 }, { -13.0f, 17.8f, 123.0f, 5, 8 }, { 14.9f, 16.7f, 55.9f, 6, 6 }, { 24.1f, 6.9f, 16.5f, 7, 3 }, { 23.5f, -10.5f, -30.0f, 8, 9 }, { 15.8f, -19.5f, -48.6f, 9, 4 } };

void ramp(Builder &b, const Ramp &r)
{
	const std::string n = std::to_string(r.joint), m = std::to_string(r.missile);
	static const char *const racks[9] = { "RAMP1", "RAMP2", "RAMP3", "RAMP4", "RAMP5", "RAMP6", "RAMP7", "RAMP8", "RAMP9" }, *const rams[9] = { "RAMS1", "RAMS2", "RAMS3", "RAMS4", "RAMS5", "RAMS6", "RAMS7", "RAMS8", "RAMS9" },
		*const doors[9] = { "FLAP1", "FLAP2", "FLAP3", "FLAP4", "FLAP5", "FLAP6", "FLAP7", "FLAP8", "FLAP9" }, *const rockets[9] = { "SCUD1", "SCUD2", "SCUD3", "SCUD4", "SCUD5", "SCUD6", "SCUD7", "SCUD8", "SCUD9" },
		*const shown[9] = { "WEAPONA01|BILL01", "WEAPONA02|BILL02", "WEAPONA03|BILL03", "WEAPONA04|BILL04", "WEAPONA05|BILL05", "WEAPONA06|BILL06", "WEAPONA07|BILL07", "WEAPONA08|BILL08", "WEAPONA09|BILL09" };
	const V3 at = { r.x, r.y, 0.0f };
	// The pit it lies in, edged with iron, and a duct beside it.
	b.aim(at, 0.0f, r.turn);
	b.tint = kBore;
	b.box(0.2f, 36.8f, -3.0f, 3.0f, 0.4f, 0.86f);
	b.tint = kOldIron;
	b.frame(-0.6f, 37.6f, -3.7f, 3.7f, 0.5f, 0.8f, 0.75f);
	b.tint = { 0.40f, 0.33f, 0.22f, 0.7f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f };
	b.box(-0.8f, 39.4f, 5.0f, 6.4f, 0.5f, 1.7f, 0.2f);
	b.level();
	const Aside aside(b);
	const size_t i = static_cast<size_t>(r.joint - 1), k = static_cast<size_t>(r.missile - 1);
	b.on(doors[i], "DOOR0" + n);
	b.aim(at, 0.0f, r.turn);
	b.tint = kRustyTin;
	b.box(-1.9f, 40.0f, 5.5f, 5.9f, -12.3f, -2.0f);
	b.on(rams[i], "PISTON0" + n);
	b.aim(at, 0.0f, r.turn);
	b.tint = kSteel;
	for (float y : { -3.3f, 3.7f })
		b.turned({ 8.5f, y, -13.0f }, { 8.5f, y, 3.4f }, { { 0.0f, 0.95f }, { 0.55f, 0.95f }, { 0.56f, 0.62f }, { 1.0f, 0.62f } }, 8);
	b.on(racks[i], "RACK0" + n);
	b.aim(at, 0.0f, r.turn);
	b.tint = kOldIron;
	for (float y : { -1.75f, 2.35f })
		truss(b, { 1.0f, y, 1.5f }, { 35.4f, y, 1.5f }, { 0.0f, 0.0f, 2.1f }, 7, 0.3f);
	b.tint = { 0.40f, 0.27f, 0.13f, 0.7f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f };
	b.box(-1.2f, 1.6f, -4.6f, 5.2f, 1.0f, 4.0f, 0.3f); // its foot
	for (float x : { 11.0f, 21.0f, 31.0f })
		b.beam({ { -2.6f, 3.0f }, { 3.2f, 3.0f }, { 3.2f, 5.2f }, { 2.0f, 3.9f }, { -1.4f, 3.9f }, { -2.6f, 5.2f } }, x, x + 0.9f);
	b.on(rockets[k], "WEAPONA0" + m + "|BILL0" + m, shown[k]);
	b.aim(at + V3{ 0.0f, 0.0f, 5.95f }, 0.0f, r.turn);
	const float y = 0.3f;
	auto part = [&](float from, float to, const Line &shape, int sides = 12) { b.turned({ from, y, 0.0f }, { to, y, 0.0f }, shape, sides); };
	b.tint = kIron;
	part(0.4f, 2.4f, { { 0.0f, 1.35f }, { 0.1f, 1.65f }, { 1.0f, 1.1f } }, 10);
	b.tint = kBore;
	part(0.2f, 0.42f, { { 0.0f, 1.2f }, { 1.0f, 1.2f } }, 10);
	b.tint = kRocketDark;
	part(2.0f, 10.0f, { { 0.0f, 2.0f }, { 0.03f, 2.42f }, { 0.93f, 2.42f }, { 1.0f, 2.2f } });
	b.tint = kRocket;
	part(9.9f, 33.0f, { { 0.0f, 2.2f }, { 1.0f, 2.2f } });
	b.tint = kWhite;
	part(18.2f, 19.3f, { { 0.0f, 2.2f }, { 0.05f, 2.36f }, { 0.95f, 2.36f }, { 1.0f, 2.2f } });
	part(32.2f, 33.4f, { { 0.0f, 2.2f }, { 0.05f, 2.36f }, { 0.95f, 2.36f }, { 1.0f, 2.2f } });
	b.tint = kRocketDark;
	part(23.4f, 27.4f, { { 0.0f, 2.2f }, { 0.02f, 2.3f }, { 0.98f, 2.3f }, { 1.0f, 2.2f } });
	b.tint = kTeam;
	part(33.3f, 40.4f, { { 0.0f, 2.24f }, { 0.3f, 1.86f }, { 0.65f, 1.1f }, { 1.0f, 0.06f } });
	b.tint = kRocketDark;
	b.box(10.0f, 32.0f, y - 0.4f, y + 0.4f, 2.0f, 2.55f, 0.1f); // a duct along its back
	b.tint = kTeam;
	b.box(3.0f, 9.4f, y - 0.45f, y + 0.45f, 2.2f, 2.75f, 0.1f);
	for (float s : { -1.0f, 1.0f }) // fins
	{
		const float c = 0.7071f;
		auto fin = [&](float x, float q, float t, float down) { return V3{ x, y + s * (q + t) * c, down * (q - t) * c }; };
		b.block({ { fin(1.6f, 1.8f, -0.25f, 1.0f), fin(9.6f, 1.8f, -0.25f, 1.0f), fin(9.6f, 1.8f, 0.25f, 1.0f), fin(1.6f, 1.8f, 0.25f, 1.0f) }, { fin(1.4f, 7.3f, -0.12f, 1.0f), fin(6.2f, 7.3f, -0.12f, 1.0f), fin(6.2f, 7.3f, 0.12f, 1.0f), fin(1.4f, 7.3f, 0.12f, 1.0f) } });
		b.block({ { fin(1.6f, 1.8f, -0.25f, -1.0f), fin(6.6f, 1.8f, -0.25f, -1.0f), fin(6.6f, 1.8f, 0.25f, -1.0f), fin(1.6f, 1.8f, 0.25f, -1.0f) }, { fin(1.4f, 4.0f, -0.12f, -1.0f), fin(4.4f, 4.0f, -0.12f, -1.0f), fin(4.4f, 4.0f, 0.12f, -1.0f), fin(1.4f, 4.0f, 0.12f, -1.0f) } });
	}
}
void scudStorm(Builder &b)
{
	beginGLA(b);
	b.gives(57.0f, 40.0f, 15.0f);
	b.gives(-60.0f, 24.0f, 15.0f);
	b.gives(3.0f, 3.0f, 13.0f);
	const float g = 0.55f;
	b.tint = kBeaten;
	b.plate(rect(-65.8f, 67.3f, -62.2f, 53.7f), 0.0f, g, 0.2f);
	b.tint = kPaving; // slabs between the tank and the house
	b.plate({ { -22.0f, 12.0f }, { 24.0f, 12.0f }, { 20.0f, 37.0f }, { 45.0f, 53.0f }, { -45.0f, 53.0f }, { -19.0f, 37.0f } }, g - 0.2f, g + 0.14f, 0.1f);
	b.tint = kTurned;
	b.loft({ flat(around(0.8f, 0.8f, 20.5f, 18), g - 0.2f), flat(around(0.8f, 0.8f, 19.4f, 18), g + 0.2f) }, false, true);

	yardWall(b, { { 67.4f, -2.0f }, { 67.4f, 34.0f } }, 0.0f, 9.0f, 1.4f);
	yardWall(b, { { 47.0f, 53.6f }, { -46.0f, 53.6f } }, 0.0f, 9.0f, 1.5f);
	yardWall(b, { { -66.4f, 34.0f }, { -66.4f, 1.0f } }, 0.0f, 9.0f, 1.4f);
	ringedPost(b, 67.4f, -3.6f, 0.0f, 17.0f, 2.3f);
	ringedPost(b, -66.0f, -0.6f, 0.0f, 17.0f, 2.3f);

	// The tank in the middle, lime green, brim-full.
	const float cx = 0.7f, cy = 0.8f;
	auto six = [&](float r, float z) { return flat(around(cx, cy, r, 6, 30.0f), z); };
	b.tint = { 0.13f, 0.17f, 0.07f, 0.8f, 0.0f, Painted, 0.0f, 0.0f, 0.0f, 0.0f, 0.55f };
	b.loft({ six(8.2f, g), six(8.2f, 11.0f) }, false, false);
	b.tint = kLime;
	b.loft({ six(8.2f, 11.0f), six(8.2f, 22.6f), six(7.9f, 23.2f) }, false, false);
	b.tint = kPaleLime;
	b.loft({ six(7.9f, 23.2f), six(4.6f, 25.3f) }, false, true);
	b.tint = kTeam;
	b.loft({ six(3.9f, 25.2f), six(4.0f, 25.4f), six(4.0f, 27.5f), six(3.6f, 27.8f) }, false, true);
	b.tint = kSteel;
	b.turned({ cx, cy, 27.7f }, { cx, cy, 28.9f }, { { 0.0f, 3.0f }, { 0.7f, 3.0f }, { 1.0f, 2.7f } }, 14);
	for (int i = 0; i < 6; ++i)
	{
		const float a = 1.0471976f * (static_cast<float>(i) + 0.5f), c = 1.0471976f * static_cast<float>(i);
		const V3 d = { std::cos(a), std::sin(a), 0.0f }, r = { -d.y, d.x, 0.0f }, o = { cx, cy, 0.0f }, e = { std::cos(c), std::sin(c), 0.0f };
		b.tint = kOldIron; // straps over its edges and round it, bolts on its shoulder
		bar(b, o + e * 9.45f + kUp * g, o + e * 9.45f + kUp * 22.7f, 0.42f);
		bar(b, o + e * 9.2f + kUp * 23.0f, o + e * 5.2f + kUp * 25.4f, 0.32f);
		for (float z : { 11.0f, 22.4f })
			b.plaque(o + d * 8.15f + kUp * z, r, kUp, 9.6f, 0.8f, 0.3f, 0.08f);
		b.tint = kSteel;
		b.turned(o + d * 6.6f + kUp * 23.9f, o + d * 6.9f + kUp * 24.7f, { { 0.0f, 0.6f }, { 1.0f, 0.5f } }, 8);
		b.tint = kBore; // a gauge glass: how full it is
		b.plaque(o + d * 8.2f + r * 2.7f + kUp * 16.8f, r, kUp, 1.7f, 8.6f, 0.3f, 0.1f);
		b.tint = kToxin;
		b.plaque(o + d * 8.45f + r * 2.7f + kUp * 16.4f, r, kUp, 1.0f, 7.0f, 0.12f);
		if (i % 2 == 1)
			poison(b, o + d * 8.2f - r * 1.6f + kUp * 17.0f, r, kUp, 2.6f);
	}
	b.tint = kToxin; // what has leaked stands round it
	circle(b, cx, cy, 13.6f, 4.6f, 5.2f, 18);
	// Sheets of iron leant round it, each another colour.
	const Tint tins[5] = { kRustyTin, kPaleTin, kRedTin, kBlueTin, kPaleTin };
	for (int i = 0; i < 10; ++i)
	{
		const float a = 0.6283185f * static_cast<float>(i) + 0.32f, k = static_cast<float>(i);
		const V3 d = { std::cos(a), std::sin(a), 0.0f }, r = { -d.y, d.x, 0.0f }, o = { cx, cy, 0.0f };
		const float tall = 12.4f + 1.5f * std::sin(k * 2.4f), skew = 0.7f * std::sin(k * 1.7f), out = 17.2f + 0.35f * static_cast<float>(i & 1);
		const V3 low = o + d * out + kUp * (g - 0.2f), high = o + d * (out - 4.6f) + kUp * tall, n = unit(cross(r, high - low));
		b.tint = tins[i % 5];
		b.block({ { low - r * 5.7f, low + r * 5.7f, high + r * (4.6f + skew), high - r * (4.6f - skew) }, { low - r * 5.7f + n * 0.35f, low + r * 5.7f + n * 0.35f, high + r * (4.6f + skew) + n * 0.35f, high - r * (4.6f - skew) + n * 0.35f } });
		if (i % 3 == 0)
		{
			b.tint = kGrille;
			b.plaque(mix3(low, high, 0.55f) + n * 0.33f, r, high - low, 5.6f, 3.4f, 0.12f);
			b.tint = kOldIron;
			b.louvre(mix3(low, high, 0.55f) + n * 0.4f, r, high - low, 5.6f, 3.4f, 5, 0.3f);
		}
		b.tint = kOldIron;
		bar(b, low + r * 5.5f + n * 0.45f, high + r * 4.4f + n * 0.45f + kUp * 0.7f, 0.36f);
	}
	// Vents that steam, bent out of the tank's side.
	b.tint = { 0.40f, 0.24f, 0.14f, 0.65f, 0.3f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.7f };
	for (V3 v : { V3{ 2.6f, -9.6f, 14.6f }, V3{ 6.6f, 10.4f, 14.6f }, V3{ -9.4f, 5.0f, 14.6f } })
	{
		const V3 in = { cx + (v.x - cx) * 0.7f, cy + (v.y - cy) * 0.7f, 11.6f };
		pipe(b, { in, { v.x, v.y, 12.2f }, v }, 1.05f, 8);
		b.turned(v - kUp * 0.4f, v + kUp * 0.5f, { { 0.0f, 1.3f }, { 1.0f, 1.3f }, { 1.0f, 0.9f }, { 0.2f, 0.85f } }, 8);
	}
	for (const Ramp &r : kRamps)
		ramp(b, r);
	b.tint = { 0.12f, 0.115f, 0.11f, 0.8f, 0.0f, Smooth }; // hoses to the ramps
	for (const Ring &way : { Ring{ { 17.7f, -2.9f, 1.0f }, { 27.0f, -1.2f, 1.0f }, { 35.0f, -5.0f, 1.0f }, { 39.0f, -10.0f, 1.0f }, { 38.0f, -16.0f, 1.0f } }, Ring{ { 6.5f, 17.0f, 1.0f }, { 9.0f, 26.0f, 1.0f }, { 15.0f, 34.0f, 1.0f }, { 22.0f, 37.4f, 1.0f }, { 26.0f, 36.0f, 1.0f } },
			Ring{ { -3.0f, -16.6f, 1.0f }, { -4.6f, -30.0f, 1.0f }, { -5.0f, -40.0f, 1.0f }, { -3.0f, -44.0f, 1.0f } }, Ring{ { -16.4f, 0.4f, 1.0f }, { -27.0f, 1.2f, 1.0f }, { -36.0f, 2.2f, 1.0f }, { -40.0f, 5.0f, 1.0f } } })
		pipe(b, way, 0.6f, 6);

	// Wells in the yard: one closed by a grating, one by a lid.
	b.tint = kBore;
	b.box(-58.0f, -37.4f, -56.0f, -37.6f, g - 0.2f, g + 0.1f);
	b.tint = kOldIron;
	b.frame(-59.4f, -36.0f, -57.4f, -36.2f, g - 0.2f, 1.7f, 1.2f);
	b.tint = kToxin;
	b.tint.g = 0.5f;
	b.tint.r = 0.2f;
	b.box(-55.0f, -40.4f, -53.0f, -40.6f, g, g + 0.2f);
	b.tint = { 0.21f, 0.19f, 0.17f, 0.6f, 0.4f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.6f };
	{
		const std::vector<Stamp> was = b.stamps;
		b.stamps.clear();
		for (int i = 0; i < 12; ++i)
			b.stamps.push_back({ b.part, { 1.7f * static_cast<float>(i), 0.0f, 0.0f } });
		b.box(-57.4f, -56.7f, -56.0f, -37.6f, g + 0.4f, g + 0.95f);
		b.stamps.clear();
		for (int i = 0; i < 4; ++i)
			b.stamps.push_back({ b.part, { 0.0f, 4.4f * static_cast<float>(i), 0.0f } });
		b.box(-58.0f, -37.4f, -53.8f, -53.1f, g + 0.3f, g + 0.85f);
		b.stamps = was;
	}
	b.tint = kOldIron;
	b.turned({ 56.0f, -53.4f, g - 0.1f }, { 56.0f, -53.4f, g + 1.1f }, { { 0.0f, 6.0f }, { 0.7f, 5.8f }, { 0.75f, 5.2f }, { 1.0f, 5.0f } }, 20);
	b.tint = kSteel;
	for (int i = 0; i < 10; ++i)
	{
		const float a = 0.6283185f * static_cast<float>(i);
		b.turned({ 56.0f + 4.1f * std::cos(a), -53.4f + 4.1f * std::sin(a), g + 1.0f }, { 56.0f + 4.1f * std::cos(a), -53.4f + 4.1f * std::sin(a), g + 1.5f }, { { 0.0f, 0.5f }, { 1.0f, 0.45f } }, 6);
	}

	// A watch tower under iron, our sign on it, and an open one: its sail and the vane are models of their own.
	adobe(b, rect(47.8f, 67.6f, 33.6f, 53.2f), 0.2f, 21.6f);
	b.tint = kMudBrick;
	for (float x : { 48.6f, 66.8f })
		for (float y : { 34.4f, 52.4f })
			b.box(x - 0.9f, x + 0.9f, y - 0.9f, y + 0.9f, 21.4f, 23.2f, 0.2f);
	leanTo(b, { 47.0f, 43.4f, 22.6f }, { 68.4f, 43.4f, 23.9f }, kLeft, 21.4f, { 0.30f, 0.29f, 0.27f, 0.7f, 0.2f, Scrap, 0.23f, 0.21f, 0.19f }, 0.5f);
	crest(b, { 57.6f, 43.4f, 23.92f }, kRight, unit(V3{ 21.4f, 0.0f, 1.3f }), 8.0f, { 0.78f, 0.72f, 0.60f, 0.9f, 0.0f, Marking, 0.30f, 0.29f, 0.27f });
	slots(b, { 67.6f, 38.4f, 15.0f }, kOnFront, { 0.0f, 9.8f, 0.0f }, 2, 1.7f, 4.4f);
	slots(b, { 47.8f, 38.4f, 15.0f }, kOnBack, { 0.0f, 9.8f, 0.0f }, 2, 1.7f, 4.4f);
	slots(b, { 52.8f, 53.2f, 15.0f }, kOnLeft, { 9.8f, 0.0f, 0.0f }, 2, 1.7f, 4.4f);
	slots(b, { 52.8f, 33.6f, 15.0f }, kFore, { 9.8f, 0.0f, 0.0f }, 2, 1.7f, 4.4f);
	housed(b, rect(-66.4f, -46.4f, 33.6f, 53.2f), 0.2f, 21.4f, true);
	b.tint = kAdobe;
	for (float x : { -65.4f, -47.4f })
		for (float y : { 34.6f, 52.2f })
			b.box(x - 1.3f, x + 1.3f, y - 1.3f, y + 1.3f, 20.8f, 24.6f, 0.3f);
	slots(b, { -46.4f, 38.4f, 12.0f }, kOnFront, { 0.0f, 9.8f, 0.0f }, 2, 1.7f, 4.4f);
	slots(b, { -66.4f, 38.4f, 12.0f }, kOnBack, { 0.0f, 9.8f, 0.0f }, 2, 1.7f, 4.4f);
	slots(b, { -61.4f, 53.2f, 12.0f }, kOnLeft, { 9.8f, 0.0f, 0.0f }, 2, 1.7f, 4.4f);
	slots(b, { -61.4f, 33.6f, 12.0f }, kFore, { 9.8f, 0.0f, 0.0f }, 2, 1.7f, 4.4f);
	mast(b, { 63.7f, 49.8f, 22.6f }, 26.6f, 0.42f);
	mast(b, { -64.4f, 51.2f, 21.0f }, 15.4f, 0.32f);
	// The house between them, under a roof of odd sheets.
	adobe(b, rect(-10.4f, 10.4f, 38.2f, 52.6f), 0.4f, 15.0f);
	leanTo(b, { 0.0f, 35.6f, 14.4f }, { 0.0f, 45.4f, 18.6f }, kFore, 24.6f, kRustyTin, 0.4f);
	leanTo(b, { 0.0f, 55.0f, 14.4f }, { 0.0f, 45.6f, 18.6f }, kFore, 24.6f, kRustyTin, 0.4f);
	leanTo(b, { 0.5f, 34.2f, 14.6f }, { 0.5f, 45.4f, 19.2f }, kFore, 14.0f, kPaleTin, 0.4f);
	b.tint = kAdobeDark; // its gable ends
	for (float x : { -10.2f, 9.8f })
		b.beam({ { 38.4f, 14.6f }, { 52.4f, 14.6f }, { 45.4f, 18.0f } }, x, x + 0.4f);
	archway(b, { 0.0f, 38.2f, g }, kFore, 6.4f, 10.6f);
	slot(b, { -7.4f, 38.2f, 8.6f }, kFore, 1.5f, 3.6f);
	slot(b, { 7.4f, 38.2f, 8.6f }, kFore, 1.5f, 3.6f);
	slot(b, { 10.4f, 45.4f, 8.6f }, kOnFront, 1.5f, 3.6f);
	slot(b, { -10.4f, 45.4f, 8.6f }, kOnBack, 1.5f, 3.6f);
	mast(b, { -3.7f, 48.4f, 16.4f }, 30.0f, 0.44f);
	mast(b, { -1.6f, 48.6f, 16.4f }, 16.6f, 0.34f);
	crate(b, { 15.4f, 45.3f, g }, 6.6f, 6.4f, 5.4f, 30.0f, kSeaCrate);
	crate(b, { -7.8f, 33.6f, g }, 7.4f, 7.0f, 4.8f, 38.0f, kSeaCrate);
	crate(b, { -16.0f, 47.4f, g }, 4.8f, 4.0f, 3.6f, 8.0f, kOldWood);
	for (P2 p : { P2{ 40.0f, 48.6f }, P2{ 43.6f, 47.0f }, P2{ 41.4f, 44.8f } })
	{
		drum(b, { p.x, p.y, g }, { 0.52f, 0.43f, 0.12f, 0.6f, 0.1f, Smooth }, 1.7f, 5.0f);
		b.tint = kToxin;
		b.plate(around(p.x, p.y, 1.35f, 10), g + 4.8f, g + 4.95f);
	}
	poison(b, { -40.0f, 52.1f, 5.6f }, kFore, kUp, 2.4f);
	poison(b, { 30.0f, 52.1f, 5.6f }, kFore, kUp, 2.4f);
}
// The lamp on the tank that flashes when they are ready.
void scudLamp(Builder &b)
{
	beginGLA(b);
	b.tint = kIron;
	b.turned({ 0.7f, 0.8f, 28.6f }, { 0.7f, 0.8f, 29.2f }, { { 0.0f, 2.0f }, { 1.0f, 1.9f } }, 10);
	b.on("BEACON", "REDLIGHT05", "REDLIGHT05");
	b.tint = { 1.0f, 0.10f, 0.05f, 0.2f, 0.0f, Glow };
	b.turned({ 0.7f, 0.8f, 29.1f }, { 0.7f, 0.8f, 31.0f }, { { 0.0f, 1.7f }, { 0.5f, 1.6f }, { 0.85f, 1.0f }, { 1.0f, 0.3f } }, 10);
}
// What the wind moves on top of the towers: a sail over the open one, a vane on the mast of the other.
void scudSail(Builder &b)
{
	beginGLA(b);
	if (b.ruin > 0.0f) // they go with the tower they are on
		b.fit = [&b](V3 p) { return b.sagged(p); };
	const char *const joint[4] = { "PLANE23|MESH22", "MESH21|MESH22", "MESH23|MESH22", "MESH22" }, *const name[4] = { "SAIL1", "SAIL2", "SAIL3", "SAIL4" };
	const float y[5] = { 34.2f, 39.1f, 43.0f, 46.9f, 52.6f }, z[5] = { 24.4f, 23.2f, 22.8f, 23.3f, 24.6f }, drop = b.wear == Ruined ? 2.2f : 0.0f;
	for (int i = 0; i < 4; ++i)
	{
		b.on(name[i], joint[i]);
		const float x0 = -65.6f, x1 = -47.2f;
		for (int k = 0; k < 5; ++k)
		{
			b.tint = kSackcloth; // sewn of five lengths
			b.tint.r *= (k & 1) ? 0.8f : 1.0f;
			b.tint.g *= (k & 1) ? 0.8f : 1.0f;
			b.tint.b *= (k & 1) ? 0.8f : 1.0f;
			const float a = x0 + (x1 - x0) * static_cast<float>(k) / 5.0f, c = x0 + (x1 - x0) * static_cast<float>(k + 1) / 5.0f;
			b.block({ { { a, y[i], z[i] - drop }, { c, y[i], z[i] - drop }, { c, y[i], z[i] + 0.25f - drop }, { a, y[i], z[i] + 0.25f - drop } }, { { a, y[i + 1], z[i + 1] - drop }, { c, y[i + 1], z[i + 1] - drop }, { c, y[i + 1], z[i + 1] + 0.25f - drop }, { a, y[i + 1], z[i + 1] + 0.25f - drop } } });
		}
	}
	b.on("VANE", "VAIN");
	b.tint = kOldIron;
	const V3 o = { 63.7f, 49.8f, 31.8f };
	b.turned(o - kUp * 0.9f, o + kUp * 0.9f, { { 0.0f, 0.7f }, { 1.0f, 0.7f } }, 8);
	for (int i = 0; i < 4; ++i)
	{
		const float a = 1.5707963f * static_cast<float>(i) + 0.785f;
		const V3 d = { std::cos(a), std::sin(a), 0.0f };
		bar(b, o, o + d * 6.2f, 0.24f);
		b.turned(o + d * 5.2f - kUp * 0.2f, o + d * 5.2f + kUp * 1.4f, { { 0.0f, 0.3f }, { 0.4f, 1.2f }, { 1.0f, 1.3f }, { 1.0f, 1.1f }, { 0.5f, 0.9f } }, 8);
	}
}
// The flag on the house's mast.
void scudFlag(Builder &b)
{
	beginGLA(b);
	if (b.ruin > 0.0f) // it moves with its pole, whole
		b.fit = [&b](V3 p) { const V3 pole = { -3.7f * b.metre, 48.8f * b.metre, 37.0f * b.metre }; return p + b.sagged(pole) - pole; };
	const char *const joint[3] = { "FLAG01A", "FLAG01B", "FLAG01C" }, *const name[3] = { "FLAG1", "FLAG2", "FLAG3" };
	const V3 up[4] = { { -3.7f, 48.8f, 41.4f }, { -4.1f, 54.0f, 41.0f }, { -3.2f, 58.9f, 40.6f }, { -3.6f, 63.3f, 39.6f } };
	const float tall[4] = { 8.8f, 8.9f, 9.2f, 9.2f };
	for (int i = 0; i < 3; ++i)
	{
		b.on(name[i], joint[i]);
		const V3 p = up[i], q = up[i + 1], d = q - p, n = unit(cross(d, kUp)) * 0.12f;
		auto strip = [&](float from, float to, Tint of, float thick) {
			b.tint = of;
			const V3 a0 = p - kUp * (tall[i] * from), a1 = p - kUp * (tall[i] * to), c0 = q - kUp * (tall[i + 1] * from), c1 = q - kUp * (tall[i + 1] * to), t = n * thick;
			b.block({ { a0 - t, a0 + t, a1 + t, a1 - t }, { c0 - t, c0 + t, c1 + t, c1 - t } });
		};
		strip(0.0f, 0.05f, kAwningPale, 1.0f);
		strip(0.05f, 0.95f, kFlagRed, 1.0f);
		strip(0.95f, 1.0f, kAwningPale, 1.0f);
		if (i != 1)
			continue;
		const Tint ink = { 0.05f, 0.045f, 0.05f, 0.9f, 0.0f, Marking, 0.20f, 0.07f, 0.04f };
		const V3 m = (p + q) * 0.5f - kUp * (tall[1] * 0.5f), h = unit(d);
		for (float s : { -1.0f, 1.0f })
			crest(b, m + n * s, h * s, kUp, 2.75f, ink);
	}
}

// DEFENCES /////////////////////////////////////////////////////////////////////

void stingerSite(Builder &b)
{
	beginGLA(b);
	b.gives(-14.0f, 12.0f, 14.0f);
	b.gives(16.0f, -12.0f, 13.0f);
	b.tint = kDust;
	auto edge = [](float x, float s) { const float k = std::max(1.0f - (x / 36.4f) * (x / 36.4f), 0.0f); return s * (36.0f * std::sqrt(k) * (1.0f + 0.03f * std::sin(x * 0.45f + s)) + 0.6f); };
	heap(b, -36.2f, 36.2f, 20, 18, [&](float x) { return edge(x, 1.0f); }, [&](float x) { return edge(x, -1.0f); }, [](float x, float y) {
		const float r = std::sqrt(x * x + y * y), rim = std::exp(-(r - 24.0f) * (r - 24.0f) / 42.0f);
		return std::max((1.6f + 2.9f * rim) * std::clamp((36.5f - r) / 8.0f, 0.0f, 1.0f) + 0.55f * rough(x, y) * std::clamp((36.0f - r) / 6.0f, 0.0f, 1.0f), r > 35.0f ? -0.3f : 0.15f) - (r > 34.8f ? 0.3f : 0.0f);
	});
	bagWall(b, { { 25.0f, 0.4f }, { 23.0f, 10.4f }, { 17.0f, 18.6f }, { 8.8f, 22.4f }, { -3.6f, 22.6f } }, 3.2f, 5);
	bagWall(b, { { 18.6f, -14.6f }, { 13.6f, -20.8f }, { 6.8f, -23.4f }, { 0.4f, -23.6f } }, 3.2f, 5);
	bagWall(b, { { -20.4f, 13.8f }, { -23.8f, 6.0f }, { -24.4f, -2.8f }, { -22.0f, -11.4f }, { -16.2f, -17.6f }, { -10.2f, -21.4f } }, 3.2f, 5);

	// The net between four poles, its hem in the team's colour, says from afar whether the site can
	// fight. NETUP is seen while its soldiers live, NETDOWN once they are dead (W3DNewModels.h); in a
	// site about to fall it is down for good, and of one that fell nothing of it is left.
	const bool torn = b.wear == Damaged;
	V3 c[4] = { { 13.4f, 20.0f, 24.6f }, { -20.8f, 13.4f, 24.2f }, { -14.0f, -18.4f, 24.8f }, { 18.6f, -12.0f, 24.4f } };
	if (torn) // one pole is broken, and that corner hangs down
		c[3] = { 15.6f, -10.0f, 9.0f };
	uint32_t seed = 11u;
	auto any = [&](float from, float to) { seed = seed * 1664525u + 1013904223u; return from + (to - from) * static_cast<float>((seed >> 12) & 0xffffu) / 65535.0f; };
	auto hang = [&](const std::function<V3(float, float)> &net, const std::function<bool(float, float)> &hole) {
		const bool none = b.hidden;
		const int cells = 9;
		b.plates = 0.6f;
		for (int i = 0; i < cells; ++i)
			for (int k = 0; k < cells; ++k) // rags tied into it, gaps between them
			{
				const float s = 1.0f / static_cast<float>(cells), u = s * static_cast<float>(i), v = s * static_cast<float>(k);
				auto at = [&](float a, float e) { return net(std::clamp(u + s * a, 0.0f, 1.0f), std::clamp(v + s * e, 0.0f, 1.0f)); };
				const Ring rag = { at(any(-0.06f, 0.34f), any(-0.06f, 0.22f)), at(any(0.4f, 0.6f), any(-0.08f, 0.16f)), at(any(0.7f, 1.06f), any(-0.06f, 0.3f)), at(any(0.84f, 1.08f), any(0.4f, 0.6f)), at(any(0.7f, 1.06f), any(0.74f, 1.06f)), at(any(0.4f, 0.6f), any(0.84f, 1.08f)), at(any(-0.06f, 0.3f), any(0.7f, 1.06f)), at(any(-0.08f, 0.16f), any(0.4f, 0.6f)) };
				b.tint = kNet;
				b.hidden = none || hole(u + s * 0.5f, v + s * 0.5f);
				++b.shape;
				b.face(rag);
				b.face(Ring(rag.rbegin(), rag.rend()));
			}
		b.hidden = none;
		b.plates = 1.25f;
		b.tint = { 0.24f, 0.21f, 0.10f, 0.95f, 0.0f, Smooth };
		for (int i = 1; i < 6; ++i) // the ropes it is made of
			for (int k = 0; k < 5; ++k)
			{
				const float u = static_cast<float>(i) / 6.0f, v0 = static_cast<float>(k) / 5.0f, v1 = v0 + 0.2f;
				b.hidden = none || hole(u, v0 + 0.1f);
				bar(b, net(u, v0) - kUp * 0.1f, net(u, v1) - kUp * 0.1f, 0.13f);
				b.hidden = none || hole(v0 + 0.1f, u);
				bar(b, net(v0, u) - kUp * 0.1f, net(v1, u) - kUp * 0.1f, 0.13f);
			}
		b.hidden = none;
		b.tint = kTeam;
		for (int side = 0; side < 4; ++side)
			for (int k = 0; k < 6; ++k)
			{
				auto on = [&](float t, float in) { return side == 0 ? net(t, in) : side == 1 ? net(1.0f - in, t) : side == 2 ? net(1.0f - t, 1.0f - in) : net(in, 1.0f - t); };
				const float t0 = static_cast<float>(k) / 6.0f, t1 = t0 + 1.0f / 6.0f;
				const V3 a = on(t0, -0.02f), e = on(t1, -0.02f), f = on(t1, 0.045f), h = on(t0, 0.045f), up = kUp * 0.22f;
				b.block({ { a - up, a + up, h + up, h - up }, { e - up, e + up, f + up, f - up } });
			}
	};
	const Tint pole = { 0.2f, 0.2f, 0.2f, kOldIron.rough, kOldIron.metal, kOldIron.kind };

	b.on("NETUP");
	b.hidden = b.wear == Ruined || b.wear == Razed;
	b.tint = pole;
	for (V3 p : c)
	{
		const V3 in = { p.x * 0.93f, p.y * 0.93f, 0.0f };
		b.turned({ in.x * 1.04f, in.y * 1.04f, 1.0f }, { in.x, in.y, p.z + 1.8f }, { { 0.0f, 0.62f }, { 0.96f, 0.5f }, { 0.96f, 0.8f }, { 1.0f, 0.8f } }, 6);
		b.rod(V3{ in.x, in.y, p.z - 0.6f }, V3{ p.x * 1.45f, p.y * 1.45f, 2.4f }, 0.14f, 4); // guys
	}
	hang([&](float u, float v) {
		const V3 p = mix3(mix3(c[0], c[1], u), mix3(c[3], c[2], u), v);
		return p - kUp * (1.7f * 4.0f * (u * (1.0f - u) + v * (1.0f - v)) * (torn ? 0.7f : 1.0f));
	}, [&](float u, float v) { return torn && (std::hypot(u - 0.24f, v - 0.62f) < 0.2f || std::hypot(u - 0.66f, v - 0.36f) < 0.13f); });

	b.on("NETDOWN", "", "NETDOWN"); // (no part of the game's has that name: not seen in the menu picture)
	b.hidden = b.wear == Razed;
	b.tint = pole; // poles across it, and the stump of one
	b.turned({ 13.0f, 17.6f, 4.0f }, { -9.0f, 7.0f, 7.6f }, { { 0.0f, 0.62f }, { 1.0f, 0.5f } }, 6);
	b.turned({ -18.6f, 11.4f, 4.2f }, { -13.0f, -9.6f, 6.4f }, { { 0.0f, 0.62f }, { 1.0f, 0.5f } }, 6);
	b.turned({ -13.4f, -17.4f, 1.0f }, { -14.8f, -18.8f, 9.6f }, { { 0.0f, 0.62f }, { 1.0f, 0.5f } }, 6);
	b.turned({ 17.4f, -10.8f, 3.6f }, { 1.6f, -15.0f, 6.2f }, { { 0.0f, 0.62f }, { 1.0f, 0.5f } }, 6);
	hang([&](float u, float v) { // fallen in a heap over the crates
		const V3 f[4] = { { 13.4f, 15.6f, 0.0f }, { -16.6f, 14.6f, 0.0f }, { -14.6f, -12.4f, 0.0f }, { 14.0f, -14.4f, 0.0f } };
		V3 p = mix3(mix3(f[0], f[1], u), mix3(f[3], f[2], u), v);
		p.x += 1.5f * std::sin(v * 11.0f + 0.6f);
		p.y += 1.5f * std::sin(u * 12.0f + 1.9f);
		const float in = std::min({ u, 1.0f - u, v, 1.0f - v });
		p.z = 3.9f + 3.0f * std::clamp(in * 5.0f, 0.0f, 1.0f) + 0.9f * std::sin(u * 17.0f + v * 5.0f) * std::sin(v * 15.0f - u * 4.0f);
		return p;
	}, [](float u, float v) { return std::hypot(u - 0.36f, v - 0.52f) < 0.15f || std::hypot(u - 0.74f, v - 0.24f) < 0.1f || std::hypot(u - 0.8f, v - 0.82f) < 0.12f; });
	b.hidden = false;
	b.on("BODY");

	// Under it: crates of missiles, and one ready to be fired.
	const float g = 1.9f;
	crate(b, { 4.6f, 7.6f, g }, 6.2f, 4.2f, 4.0f, 65.0f, kOldWood);
	crate(b, { -1.6f, 6.4f, g }, 7.4f, 4.6f, 3.6f, 86.0f, kOldWood);
	crate(b, { 1.6f, -7.4f, g }, 6.0f, 4.2f, 4.2f, 20.0f, kOldWood);
	crate(b, { -4.6f, -8.8f, g }, 5.2f, 4.4f, 3.6f, 36.0f, kOldWood);
	crate(b, { 8.8f, -2.6f, g }, 4.6f, 4.6f, 4.0f, 22.0f, kTeam);
	crate(b, { -7.8f, 0.4f, g }, 4.6f, 4.6f, 4.0f, -8.0f, kTeam);
	crate(b, { 11.6f, -16.0f, g + 1.0f }, 4.4f, 4.4f, 4.0f, 55.0f, kTeam);
	crate(b, { -18.6f, 5.6f, g + 0.6f }, 4.4f, 4.4f, 4.0f, 70.0f, kTeam);
	const Tint tube = { 0.24f, 0.27f, 0.14f, 0.6f, 0.0f, Smooth };
	for (V3 p : { V3{ -1.6f, 5.4f, g + 4.4f }, V3{ -1.6f, 7.4f, g + 4.4f } })
	{
		b.tint = tube;
		b.turned(p - V3{ 5.0f, 0.4f, 0.0f }, p + V3{ 5.0f, 0.4f, 0.0f }, { { 0.0f, 0.9f }, { 0.06f, 0.9f }, { 0.07f, 0.62f }, { 0.93f, 0.62f }, { 0.94f, 0.9f }, { 1.0f, 0.9f } }, 10);
	}
	b.tint = kOldIron;
	const V3 head = { 3.6f, 0.4f, 6.8f };
	for (int i = 0; i < 3; ++i)
	{
		const float a = 2.0943951f * static_cast<float>(i) + 0.5f;
		bar(b, head, { head.x + 3.0f * std::cos(a), head.y + 3.0f * std::sin(a), g - 0.2f }, 0.26f);
	}
	b.tint = tube;
	b.turned(head + V3{ -4.6f, 0.6f, -1.4f }, head + V3{ 5.6f, -0.7f, 3.2f }, { { 0.0f, 1.15f }, { 0.08f, 1.0f }, { 0.1f, 0.7f }, { 0.86f, 0.7f }, { 0.88f, 1.05f }, { 1.0f, 1.05f }, { 1.0f, 0.8f }, { 0.94f, 0.75f } }, 10);
	b.tint = kBlack;
	b.box(3.4f, 5.4f, -1.4f, -0.5f, 7.6f, 9.4f, 0.15f);
	jar(b, -12.0f, -6.0f, g, 3.0f);
}

// The mound over the tunnel, its mouth, and what lies before it: the same for both kinds.
void tunnelMound(Builder &b)
{
	beginGLA(b);
	b.gives(-14.0f, 10.0f, 13.0f);
	b.gives(12.0f, -18.0f, 10.0f);
	const float half = 12.0f, lintel = 13.4f;
	auto edge = [](float x, float s) { const float k = std::max(1.0f - std::pow(std::fabs(x + 1.0f) / 31.0f, 3.0f), 0.0f); return s * (27.6f * std::pow(k, 0.45f) + 0.7f * std::sin(x * 0.55f + s)); };
	auto fall = [](float d) { const float k = std::clamp(d, 0.0f, 1.0f); return k * k * (3.0f - 2.0f * k); };
	b.tint = kDust; // the mound behind the mouth
	auto mound = [&](float x, float y) {
		const float across = fall((27.0f - std::fabs(y)) / 17.0f), along = fall((x + 30.5f) / 22.0f);
		const float h = 16.0f * across * along;
		return h + 0.8f * rough(x, y) * std::min(h * 0.2f, 1.0f) + (h < 0.6f ? 0.25f : 0.0f) - (std::fabs(y) > 25.8f || x < -29.0f ? 0.6f : 0.0f);
	};
	const auto left = [&](float x) { return edge(x, 1.0f); };
	const auto right = [&](float x) { return edge(x, -1.0f); };
	std::vector<Ring> rings; // hollow from x -7 on
	for (int i = 0; i <= 14; ++i)
	{
		const bool open = i > 10;
		const float x = open ? -7.0f + 7.4f * static_cast<float>(i - 11) / 3.0f : -30.0f + 2.3f * static_cast<float>(i), y0 = right(x), y1 = left(x), in = open ? lintel + 0.3f : -1.0f;
		Ring ring;
		for (int k = 0; k <= 18; ++k)
		{
			const float y = y0 + (y1 - y0) * static_cast<float>(k) / 18.0f;
			ring.push_back({ x, y, mound(x, y) });
		}
		ring.insert(ring.end(), { { x, y1, -1.0f }, { x, half + 0.6f, -1.0f }, { x, half + 0.6f, in }, { x, -half - 0.6f, in }, { x, -half - 0.6f, -1.0f }, { x, y0, -1.0f } });
		rings.push_back(ring);
	}
	soil(b, rings, false);
	for (float s : { -1.0f, 1.0f }) // its arms, either side of the way in
	{
		auto outer = [&, s](float x) { return edge(x, s); };
		auto inner = [&, s](float) { return s * (half + 0.6f); };
		auto height = [&](float x, float y) {
			const float at = std::fabs(y), h = (16.0f - 1.04f * x) * fall((27.0f - at) / 17.0f);
			return std::max(h, std::min(0.25f + 0.1f * x, 0.45f)) + 0.8f * rough(x, y) * std::min(std::max(h, 0.0f) * 0.2f, 1.0f) - (at > 25.8f ? 0.6f : 0.0f);
		};
		if (s > 0.0f)
			heap(b, 0.3f, 16.0f, 7, 9, outer, inner, height);
		else
			heap(b, 0.3f, 16.0f, 7, 9, inner, outer, height);
	}
	heap(b, 15.6f, 29.8f, 6, 16, [&](float x) { return edge(x, 1.0f); }, [&](float x) { return edge(x, -1.0f); }, [&](float x, float y) { return 0.45f + 0.35f * rough(x, y) - (x > 28.0f || std::fabs(y) > std::fabs(edge(x, 1.0f)) - 1.5f ? 0.9f : 0.0f); });
	b.tint = kTurned; // the way in, with ruts
	b.plate({ { -7.0f, -half }, { 15.8f, -half }, { 15.8f, half }, { -7.0f, half } }, 0.0f, 0.5f);
	b.tint = { 0.22f, 0.16f, 0.10f, 0.95f, 0.0f, Earth };
	for (float y : { -5.6f, 5.6f })
		b.block({ { { -6.0f, y - 2.0f, 0.3f }, { -6.0f, y + 2.0f, 0.3f }, { -6.0f, y + 1.7f, 0.72f }, { -6.0f, y - 1.7f, 0.72f } }, { { 12.0f, y - 2.0f, 0.3f }, { 12.0f, y + 2.0f, 0.3f }, { 12.0f, y + 1.7f, 0.85f }, { 12.0f, y - 1.7f, 0.85f } }, { { 28.0f, y * 0.9f - 1.2f, 0.3f }, { 28.0f, y * 0.9f + 1.2f, 0.3f }, { 28.0f, y * 0.9f + 0.9f, 0.75f }, { 28.0f, y * 0.9f - 0.9f, 0.75f } } });
	b.tint = kBore;
	b.box(-7.4f, -6.6f, -half, half, 0.2f, lintel + 0.2f);
	b.tint = kRustyTin; // iron sheets hold up the roof and line the sides
	b.box(-7.0f, 0.6f, -half, half, lintel, lintel + 0.5f);
	for (float s : { -1.0f, 1.0f })
	{
		b.tint = s > 0.0f ? kRustyTin : kPaleTin;
		b.slab({ { -7.0f, 0.2f }, { 15.4f, 0.2f }, { 15.4f, 1.6f }, { 2.0f, lintel + 0.6f }, { -7.0f, lintel + 0.6f } }, s * half, s * (half + 0.7f));
		b.tint = kOldWood; // props
		for (float x : { 3.4f, 9.0f })
			b.box(x - 0.6f, x + 0.6f, std::min(s * (half - 0.9f), s * half), std::max(s * (half - 0.9f), s * half), 0.3f, 13.6f - (x - 1.0f) * 0.92f);
		b.box(-4.0f, -2.6f, std::min(s * (half - 1.6f), s * half), std::max(s * (half - 1.6f), s * half), 0.3f, lintel, 0.1f);
		b.tint = kTeam; // the frame of the mouth
		const V3 up = unit(V3{ -13.2f, 0.0f, 12.6f }), n = { 0.69f, 0.0f, 0.72f }, a = { 15.2f, s * (half + 0.55f), 0.6f }, e = { 1.2f, s * (half + 0.55f), 13.9f };
		const V3 w = { 0.0f, 1.25f, 0.0f }, t = n * 0.95f;
		b.block({ { a - w - t, a + w - t, a + w + t, a - w + t }, { e - w - t + up * 0.6f, e + w - t + up * 0.6f, e + w + t + up * 0.6f, e - w + t + up * 0.6f } });
	}
	b.tint = kTeam;
	b.box(-0.4f, 2.7f, -14.0f, 14.0f, 12.6f, 13.7f, 0.12f);
	b.tint = kOldWood; // the lintel: a beam and its ends
	b.box(-1.6f, 2.4f, -15.4f, 14.8f, 13.6f, 16.3f, 0.2f);
	b.tint = kOldIron;
	for (float y : { -13.2f, 12.6f })
		b.box(-1.8f, 2.6f, y - 0.7f, y + 0.7f, 13.4f, 16.5f, 0.1f);
	b.tint = kPlank;
	b.box(-6.2f, 0.4f, -9.6f, 9.4f, 15.2f, 16.2f, 0.12f); // boards under the turret
	b.tint = kIron; // a lamp under the beam
	b.box(1.6f, 3.4f, 5.0f, 6.6f, 11.6f, 12.8f, 0.15f);
	lit(b, { 2.6f, 5.8f, 11.55f }, kLeft, kFore, 1.4f, 1.4f);

	bagWall(b, { { 27.2f, 9.8f }, { 24.0f, 17.6f }, { 18.0f, 21.0f }, { 8.4f, 22.6f }, { 0.4f, 21.6f } }, 0.2f, 5);
	bagWall(b, { { -0.2f, 21.6f }, { -5.6f, 17.8f } }, 3.4f, 3);
	bagWall(b, { { 28.0f, -15.4f }, { 20.4f, -22.4f }, { 8.6f, -23.4f } }, 0.2f, 5);
	crate(b, { 17.4f, 10.4f, 0.4f }, 5.0f, 4.8f, 4.2f, 4.0f, kTeam);
	crate(b, { 18.4f, -15.6f, 0.4f }, 5.0f, 5.0f, 4.6f, 26.0f, kTeam);
	crate(b, { -15.4f, 19.4f, 2.6f }, 4.0f, 3.8f, 3.8f, 35.0f, kTeam);
	crate(b, { 24.6f, 22.6f, 0.0f }, 5.6f, 5.0f, 4.6f, 22.0f, kOldWood);
	crate(b, { 12.6f, 16.4f, 0.6f }, 3.8f, 3.6f, 3.4f, 0.0f, kOldWood);
	crate(b, { 11.6f, 9.6f, 0.4f }, 3.6f, 3.6f, 3.2f, 24.0f, kOldWood);
	crate(b, { 12.4f, -10.0f, 0.4f }, 3.6f, 3.6f, 3.2f, -28.0f, kOldWood);
	crate(b, { 22.6f, -13.4f, 0.4f }, 3.6f, 3.4f, 3.2f, 35.0f, kOldWood);
	block(b, { -20.0f, -14.0f, 5.0f }, 20.0f, 40.0f, 3.0f, 2.4f, 2.0f, kRoughStone);
	block(b, { -17.0f, 6.0f, 9.0f }, -30.0f, 10.0f, 2.4f, 2.0f, 1.8f, kRoughStone);
	block(b, { -23.0f, 3.0f, 3.0f }, 12.0f, 70.0f, 2.0f, 1.8f, 1.4f, kRoughStone);
}
void tunnel(Builder &b)
{
	tunnelMound(b);
	b.on("TURRET", "TURRET01");
	auto at = [](float grow, float z, float back = 0.0f) { return Ring{ { 0.4f + grow - back, -2.8f - grow * 0.4f, z }, { 0.4f + grow - back, 2.4f + grow * 0.4f, z }, { -2.2f, 5.1f + grow, z }, { -9.5f - grow + back, 5.1f + grow, z }, { -9.5f - grow + back, -5.5f - grow, z }, { -2.2f, -5.5f - grow, z } }; };
	b.tint = kTeam;
	b.loft({ at(0.15f, 16.2f), at(0.35f, 16.4f), at(0.35f, 17.3f), at(0.0f, 17.5f) });
	b.tint = kPlating;
	b.loft({ at(-0.1f, 17.3f), at(-1.7f, 20.5f, 0.2f), at(-2.1f, 20.8f, 0.2f) }, false);
	b.tint = kIron;
	b.turned({ -5.2f, -0.2f, 20.7f }, { -5.2f, -0.2f, 21.3f }, { { 0.0f, 2.3f }, { 0.6f, 2.3f }, { 1.0f, 1.9f }, { 1.0f, 1.6f }, { 0.6f, 1.5f } }, 14);
	b.tint = kPlating;
	b.turned({ -5.2f, -0.2f, 20.9f }, { -5.2f, -0.2f, 21.2f }, { { 0.0f, 1.45f }, { 1.0f, 1.2f } }, 12);
	b.tint = kSteel;
	for (float y : { -3.0f, 2.6f })
		for (float x : { -7.8f, -2.0f })
			b.turned({ x, y, 20.7f }, { x, y, 21.05f }, { { 0.0f, 0.36f }, { 1.0f, 0.3f } }, 6);
	b.box(-9.6f, -9.0f, -1.8f, 1.4f, 17.8f, 19.4f, 0.1f);
	b.tint = kBore;
	b.plaque({ -5.4f, 4.45f, 19.3f }, kOnLeft, V3{ 0.0f, -0.42f, 1.0f }, 2.6f, 0.55f, 0.1f);
	b.plaque({ -5.4f, -4.85f, 19.3f }, kFore, V3{ 0.0f, 0.42f, 1.0f }, 2.6f, 0.55f, 0.1f);
	b.tint = kGunmetal;
	b.box(-1.2f, 0.3f, -1.8f, 1.4f, 17.8f, 20.0f, 0.25f);
	b.on("GUN", "BARREL01");
	b.tint = kGunmetal;
	b.turned({ -1.4f, -0.2f, 18.9f }, { 5.0f, -0.2f, 18.9f }, { { 0.0f, 1.15f }, { 0.4f, 1.15f }, { 0.42f, 0.8f }, { 0.52f, 0.8f }, { 0.54f, 1.05f }, { 0.62f, 1.05f }, { 0.64f, 0.8f }, { 0.70f, 0.8f }, { 0.72f, 1.05f }, { 0.80f, 1.05f }, { 0.82f, 0.8f }, { 0.88f, 0.8f }, { 0.90f, 1.08f }, { 1.0f, 1.08f }, { 1.0f, 0.62f }, { 0.94f, 0.6f } }, 12);
	b.tint = kBore;
	b.turned({ 4.5f, -0.2f, 18.9f }, { 4.7f, -0.2f, 18.9f }, { { 0.0f, 0.62f }, { 1.0f, 0.62f } }, 12);
}
void tunnelToxin(Builder &b)
{
	tunnelMound(b);
	const Tint stained = { 0.62f, 0.52f, 0.27f, 0.55f, 0.0f, Painted, 0.0f, 0.0f, 0.0f, 0.0f, 0.45f }, hose = { 0.22f, 0.29f, 0.27f, 0.5f, 0.1f, Smooth };
	for (float s : { -1.0f, 1.0f }) // two barrels feed it
	{
		drum(b, { -24.4f, s * 8.8f, -0.4f }, kTeam, 3.2f, 9.2f);
		b.tint = { 0.55f, 0.42f, 0.12f, 0.5f, 0.0f, Smooth };
		b.plate(around(-24.4f, s * 8.8f, 2.9f, 12), 8.2f, 8.55f);
		b.tint = kToxin;
		b.plate(around(-24.4f, s * 8.8f, 2.0f, 12), 8.5f, 8.7f);
		poison(b, { -27.7f, s * 8.8f, 4.0f }, kOnBack, kUp, 1.7f);
		b.tint = hose;
		pipe(b, { { -21.4f, 0.0f, 9.0f }, { -24.4f, s * 1.8f, 9.6f }, { -26.6f, s * 5.0f, 10.4f }, { -26.2f, s * 7.6f, 10.6f }, { -24.8f, s * 8.7f, 10.0f }, { -24.4f, s * 8.8f, 8.2f } }, 0.8f, 8);
		b.tint = kToxin; // and leak
		b.plate({ { -31.0f, s * 9.0f - 1.6f }, { -28.0f, s * 9.0f - 3.2f }, { -26.6f, s * 9.0f }, { -27.4f, s * 9.0f + 2.6f }, { -30.4f, s * 9.0f + 1.8f } }, 0.1f, 0.62f, 0.1f);
	}
	b.tint = hose;
	pipe(b, { { -7.0f, 0.0f, 16.8f }, { -11.0f, 0.0f, 16.6f }, { -16.0f, 0.0f, 13.4f }, { -21.6f, 0.0f, 8.8f } }, 1.05f, 8);
	b.tint = kOldIron;
	b.turned({ -10.6f, 0.0f, 16.7f }, { -11.6f, 0.0f, 16.3f }, { { 0.0f, 1.5f }, { 1.0f, 1.5f } }, 10);
	b.turned({ -20.6f, 0.0f, 9.7f }, { -22.4f, 0.0f, 8.8f }, { { 0.0f, 1.6f }, { 1.0f, 1.6f } }, 10);

	b.on("TURRET", "TURRET01");
	auto at = [](float grow, float z) { return Ring{ { 0.4f + grow, -3.6f - grow * 0.6f, z }, { 0.4f + grow, 3.6f + grow * 0.6f, z }, { -4.6f, 5.0f + grow, z }, { -9.6f - grow, 3.6f + grow * 0.6f, z }, { -9.6f - grow, -3.6f - grow * 0.6f, z }, { -4.6f, -5.0f - grow, z } }; };
	b.tint = kTeam;
	b.loft({ at(0.2f, 16.2f), at(0.45f, 16.4f), at(0.45f, 17.3f), at(0.1f, 17.5f) });
	b.tint = stained;
	b.loft({ at(0.0f, 17.3f), at(-0.9f, 20.9f), at(-1.3f, 21.4f) }, false);
	b.tint = kOldIron;
	b.turned({ -4.6f, 0.0f, 21.3f }, { -4.6f, 0.0f, 21.8f }, { { 0.0f, 1.9f }, { 1.0f, 1.7f } }, 12);
	b.tint = kToxin; // a glass in its lid, slits in its sides
	b.turned({ -4.6f, 0.0f, 21.7f }, { -4.6f, 0.0f, 22.1f }, { { 0.0f, 1.3f }, { 1.0f, 0.9f } }, 10);
	b.tint = kBore;
	for (float s : { -1.0f, 1.0f })
		b.plaque({ -2.0f, s * 4.45f, 19.0f }, unit(V3{ s > 0.0f ? -5.0f : 5.0f, 1.4f, 0.0f }), kUp, 2.2f, 0.7f, 0.28f);
	b.tint = kSteel;
	for (float s : { -1.0f, 1.0f })
		for (float x : { -7.6f, -1.6f })
			b.turned({ x, s * 2.4f, 21.3f }, { x, s * 2.4f, 21.65f }, { { 0.0f, 0.42f }, { 1.0f, 0.34f } }, 6);
	b.on("GUN", "BARREL01");
	const V3 from = { -0.4f, -0.1f, 19.2f };
	auto part = [&](float a, float c, const Line &shape) { b.turned(from + kFore * a, from + kFore * c, shape, 12); };
	b.tint = kBore;
	part(0.2f, 1.2f, { { 0.0f, 1.8f }, { 1.0f, 1.7f } });
	b.tint = { 0.62f, 0.60f, 0.54f, 0.4f, 0.0f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f };
	part(0.4f, 8.6f, { { 0.0f, 1.35f }, { 1.0f, 1.35f } });
	b.tint = { 0.44f, 0.39f, 0.24f, 0.5f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f };
	part(8.4f, 15.3f, { { 0.0f, 1.55f }, { 0.28f, 1.55f }, { 0.30f, 1.25f }, { 0.35f, 1.25f }, { 0.37f, 1.55f }, { 0.61f, 1.55f }, { 0.63f, 1.25f }, { 0.68f, 1.25f }, { 0.70f, 1.55f }, { 1.0f, 1.55f }, { 1.0f, 1.1f }, { 0.94f, 1.05f } });
	b.tint = kToxin;
	part(14.6f, 15.0f, { { 0.0f, 1.1f }, { 1.0f, 1.1f } });
}

// SNEAK ATTACK /////////////////////////////////////////////////////////////////

// A tunnel that breaks through the ground: a steel frame with a hatch on earth thrown up. rising: as it stands
// before it comes up, every piece on its joint, the hatch shut; else as it stays.
void sneakAttack(Builder &b, bool rising)
{
	beginGLA(b);
	if (!rising)
	{
		b.gives(-16.0f, 14.0f, 18.0f);
	}
	auto piece = [&](const char *name, const char *joint, V3 to, float turn = 0.0f) {
		if (rising)
			b.on(name, joint, joint);
		b.aim(to, turn);
	};
	const V3 none = { 0.0f, 0.0f, 0.0f }, sunk = rising ? V3{ -7.4f, 0.0f, -26.2f } : none;
	const float mx = -2.4f, my = 5.0f;
	// Splashes of earth far round it, then the ring it threw up, low where the hatch lies.
	piece("SPLASH", "BOX26", rising ? V3{ 0.0f, 0.0f, -1.6f } : none);
	const int n = 72;
	auto ring = [&](float k, float z, float spikes, float dip) {
		Ring r;
		for (int i = 0; i < n; ++i)
		{
			const float a = 6.2831853f * static_cast<float>(i) / static_cast<float>(n), f = static_cast<float>(i);
			const float front = std::clamp((std::cos(a) - 0.70f) / 0.16f, 0.0f, 1.0f), tongue = std::sin(f * 1.15f) * std::sin(f * 0.47f + 1.0f), out = k * (1.0f + spikes * (0.40f * std::max(tongue, 0.0f) + 0.05f * std::sin(f * 2.7f)) + 0.03f * std::sin(f * 1.9f + k));
			r.push_back({ mx + 42.0f * out * std::cos(a), my + 38.0f * out * std::sin(a), z * (1.0f - dip * front) * (1.0f + 0.2f * std::sin(f * 0.76f + k * 9.0f)) });
		}
		return r;
	};
	b.tint = kWet;
	soil(b, { ring(0.80f, 0.55f, 0.0f, 0.0f), ring(1.05f, 0.8f, 0.12f, 0.0f), ring(1.24f, 0.1f, 1.0f, 0.0f) }, false);
	piece("RIM", rising ? "DIRT" : "SNOT", rising ? V3{ 0.0f, 0.0f, -8.4f } : none);
	b.tint = kWet; // the ditch inside it
	Ring ditch = ring(0.56f, 0.0f, 0.0f, 0.0f);
	for (V3 &p : ditch)
		p.z = 0.34f;
	++b.shape;
	b.face(ditch);
	b.tint = kDug;
	soil(b, { ring(0.50f, 0.3f, 0.0f, 0.4f), ring(0.60f, 2.6f, 0.0f, 0.86f), ring(0.68f, 4.3f, 0.05f, 0.88f), ring(0.75f, 3.4f, 0.05f, 0.86f), ring(0.82f, 1.7f, 0.0f, 0.8f), ring(0.90f, 2.7f, 0.05f, 0.84f), ring(1.03f, 0.25f, 0.24f, 0.4f) }, false);
	b.tint = kWet;
	soil(b, { ring(0.755f, 3.45f, 0.05f, 0.86f), ring(0.83f, 1.95f, 0.0f, 0.8f) }, false);
	uint32_t seed = 5u;
	auto any = [&](float from, float to) { seed = seed * 1664525u + 1013904223u; return from + (to - from) * static_cast<float>((seed >> 12) & 0xffffu) / 65535.0f; };
	for (int i = 0; i < 16; ++i) // clods
	{
		const float a = 0.55f + 5.2f * static_cast<float>(i) / 15.0f, q = any(0.72f, 1.16f), s = any(1.0f, 2.3f), z = q < 0.95f ? 2.6f : 0.9f;
		const V3 o = { mx + 42.0f * q * std::cos(a), my + 38.0f * q * std::sin(a), z };
		b.tint = i % 3 == 0 ? kRoughStone : kTurned;
		b.block({ { o + V3{ -s, -s * 0.8f, -1.0f }, o + V3{ s, -s, -1.0f }, o + V3{ s * 0.9f, s, -1.0f }, o + V3{ -s, s * 0.7f, -1.0f } }, { o + V3{ -s * 0.5f, -s * 0.5f, s * 0.7f }, o + V3{ s * 0.6f, -s * 0.4f, s * 0.5f }, o + V3{ s * 0.4f, s * 0.6f, s * 0.8f }, o + V3{ -s * 0.6f, s * 0.4f, s * 0.6f } } });
	}
	if (rising)
	{
		piece("BULGE", "MOUND 02", none); // the ground swelling and tearing before it
		b.tint = kDust;
		auto edge = [&](float x, float s) { const float k = std::max(1.0f - ((x + 3.5f) / 24.4f) * ((x + 3.5f) / 24.4f), 0.0f); return 4.7f + s * 23.4f * std::sqrt(k); };
		heap(b, -27.6f, 20.6f, 9, 10, [&](float x) { return edge(x, 1.0f); }, [&](float x) { return edge(x, -1.0f); }, [&](float x, float y) {
			const float r = std::sqrt((x + 3.5f) * (x + 3.5f) + (y - 4.7f) * (y - 4.7f)) / 24.4f;
			return -12.2f + 8.6f * std::max(1.0f - r * r, 0.0f) + 0.6f * rough(x, y) * std::max(1.0f - r, 0.0f);
		}, -12.6f);
		for (int far = 0; far < 2; ++far)
		{
			piece(far ? "TEARS2" : "TEARS1", far ? "CRACKS 02" : "CRACKS 01", { 0.0f, 0.0f, far ? -0.8f : -0.74f });
			b.tint = { 0.055f, 0.04f, 0.03f, 0.95f };
			++b.shape;
			const float reach = far ? 42.0f : 25.0f, start = far ? 12.0f : 1.0f;
			for (int i = 0; i < 11; ++i)
			{
				const float a = 0.5712f * static_cast<float>(i) + (far ? 0.25f : 0.0f), l = reach * any(0.75f, 1.0f);
				V3 last = {}, side = {};
				float wide = 0.0f;
				for (int k = 0; k <= 5; ++k)
				{
					const float t = static_cast<float>(k) / 5.0f, q = start + (l - start) * t, bend = a + 0.13f * std::sin(static_cast<float>(k) * 2.2f + static_cast<float>(i));
					const V3 p = { (far ? -2.9f : -3.3f) + q * std::cos(bend), (far ? 1.7f : 4.8f) + q * std::sin(bend), 0.0f }, s = { -std::sin(bend), std::cos(bend), 0.0f };
					const float w = (far ? 1.5f : 1.1f) * (1.0f - t) + 0.05f;
					if (k > 0)
						b.face({ last - side * wide, p - s * w, p + s * w, last + side * wide });
					last = p; side = s; wide = w;
				}
			}
		}
	}

	piece("TUNNEL", "TUNNEL", sunk);
	const float mid = 5.4f, half = 17.6f;
	auto along = [](float x) { return 18.0f - (x + 9.4f) * 0.647f; }; // how high the frame is there
	b.tint = kDug; // earth packed round and behind it
	heap(b, -33.0f, -8.0f, 8, 12, [&](float x) { return mid + 24.0f * std::sqrt(std::clamp((x + 36.0f) / 26.0f, 0.0f, 1.0f)); }, [&](float x) { return mid - 24.0f * std::sqrt(std::clamp((x + 36.0f) / 26.0f, 0.0f, 1.0f)); }, [&](float x, float y) {
		const float k = std::clamp((x + 33.0f) / 23.0f, 0.0f, 1.0f), across = std::clamp((24.0f - std::fabs(y - mid)) / 9.0f, 0.0f, 1.0f);
		return -8.0f + 24.8f * std::pow(k, 0.34f) * std::pow(across, 0.4f) + 0.7f * rough(x, y) * across;
	}, -14.0f);
	for (float s : { -1.0f, 1.0f })
	{
		auto in = [&, s](float) { return mid + s * (half + 0.4f); };
		auto out = [&, s](float x) { return mid + s * (24.0f - 0.2f * std::max(x, 0.0f)); };
		auto height = [&](float x, float y) { const float d = std::clamp((24.0f - std::fabs(y - mid)) / 6.0f, 0.0f, 1.0f); return -8.0f + (along(x) + 6.6f) * std::pow(d, 0.5f) + 0.5f * rough(x, y) * d; };
		if (s > 0.0f)
			heap(b, -8.4f, 15.0f, 6, 4, out, in, height, -14.0f);
		else
			heap(b, -8.4f, 15.0f, 6, 4, in, out, height, -14.0f);
	}
	b.tint = kBore;
	b.box(-8.4f, -7.6f, mid - half, mid + half, -10.0f, 15.0f);
	b.box(-8.0f, 18.6f, mid - half, mid + half, -1.0f, 0.42f);
	b.tint = kOldWood; // the first of the steps down
	for (int i = 0; i < 4; ++i)
		b.box(15.6f - 4.0f * static_cast<float>(i), 17.6f - 4.0f * static_cast<float>(i), mid - 9.0f, mid + 9.0f, 0.3f, 1.0f - 0.12f * static_cast<float>(i), 0.1f);
	for (float s : { -1.0f, 1.0f })
	{
		b.tint = { 0.33f, 0.31f, 0.26f, 0.9f, 0.0f, Wood };
		b.slab({ { -8.0f, -12.0f }, { 19.2f, -12.0f }, { 19.2f, -0.8f }, { -8.0f, 16.6f } }, mid + s * half, mid + s * (half + 0.9f));
		b.tint = kHatchSteel; // the frame's legs, bolted
		const V3 up = unit(V3{ -29.4f, 0.0f, 19.0f }), t = V3{ -up.z, 0.0f, up.x } * -1.2f, w = { 0.0f, 1.6f, 0.0f }, a = { 20.0f, mid + s * (half + 0.7f), -0.4f }, e = { -9.4f, mid + s * (half + 0.7f), 18.0f };
		b.block({ { a - w - t, a + w - t, a + w + t, a - w + t }, { e - w - t, e + w - t, e + w + t, e - w + t } });
		b.tint = kSteel;
		for (int i = 0; i < 7; ++i)
		{
			const V3 p = mix3(a, e, (static_cast<float>(i) + 0.5f) / 7.0f), z = V3{ -up.z, 0.0f, up.x } * (up.x < 0.0f ? -1.0f : 1.0f);
			b.turned(p + z * 1.1f, p + z * 1.6f, { { 0.0f, 0.5f }, { 1.0f, 0.42f } }, 6);
		}
		b.tint = kHatchSteel; // a gusset in the corner
		const V3 q = mix3(a, e, 0.82f), v = mix3(a, e, 0.97f), y = { 0.0f, -s * 6.4f, 0.0f }, d = V3{ -up.z, 0.0f, up.x } * 0.5f;
		b.block({ { q - d, v - d, v + y - d }, { q + d, v + d, v + y + d } });
	}
	b.tint = kHatchSteel;
	b.box(-11.4f, -6.6f, mid - half - 2.6f, mid + half + 2.6f, 15.4f, 18.4f, 0.2f);
	b.tint = kHazard;
	b.plaque({ -6.6f, mid, 16.9f }, kOnFront, kUp, 24.0f, 1.8f, 0.12f);

	// The hatch: down on the ground; before that it shuts the mouth, folded back over it.
	piece("HATCH", "LID 02", rising ? V3{ 10.6f, 5.9f, -25.5f } : V3{ 18.0f, 5.9f, 0.8f }, rising ? 146.5f : 0.0f);
	b.tint = kHatchSteel;
	b.box(-0.6f, 20.4f, -15.6f, 15.6f, -0.1f, 0.75f, 0.12f);
	b.tint = kTeam;
	b.box(20.3f, 24.0f, -15.6f, 15.6f, -0.1f, 0.85f, 0.12f);
	b.tint = kOldIron;
	for (float y : { -9.4f, 9.4f })
	{
		b.box(-1.0f, 10.0f, y - 0.9f, y + 0.9f, 0.7f, 1.15f, 0.1f);
		b.turned({ -0.6f, y - 2.4f, 0.5f }, { -0.6f, y + 2.4f, 0.5f }, { { 0.0f, 0.8f }, { 1.0f, 0.8f } }, 8);
	}
	b.tint = kIron;
	b.frame(0.4f, 19.6f, -14.8f, 14.8f, 0.7f, 0.9f, 0.3f);
	b.box(11.8f, 12.6f, -14.0f, 14.0f, 0.7f, 1.0f, 0.08f);
	for (float x : { 13.4f, 15.2f, 17.0f })
		b.box(x, x + 0.7f, -2.6f, 2.6f, 0.7f, 1.3f, 0.12f);
	b.tint = { 1.0f, 0.10f, 0.05f, 0.3f, 0.0f, Glow };
	b.box(21.4f, 22.8f, -1.2f, 1.2f, 0.8f, 1.35f, 0.12f);
	// The flap over the beam.
	piece("FLAP", "BOX01", rising ? V3{ -13.7f, 9.2f, -10.3f } : V3{ -6.3f, 9.2f, 16.0f }, rising ? -151.8f : 0.0f);
	const V3 low = { 0.4f, -3.4f, -0.2f }, high = { -5.0f, -3.4f, 6.8f }, face = unit(cross(kLeft, high - low)), wide = { 0.0f, 15.6f, 0.0f };
	b.tint = kHatchSteel;
	b.block({ { low - wide - face * 0.8f, low + wide - face * 0.8f, low + wide, low - wide }, { high - wide - face * 0.8f, high + wide - face * 0.8f, high + wide, high - wide } });
	b.tint = kTeam;
	b.plaque(mix3(low, high, 0.78f), kLeft, high - low, 24.0f, 3.2f, 0.16f, 0.05f);
	b.tint = kOldIron;
	for (float y : { -9.4f, 9.4f })
		b.plaque(mix3(low, high, 0.36f) + kLeft * y, kLeft, high - low, 1.6f, 6.0f, 0.4f, 0.1f);
	b.level();
}
void sneakStanding(Builder &b) { sneakAttack(b, false); }
void sneakRising(Builder &b) { sneakAttack(b, true); }

// WHAT IS LEFT, AND SMALL THINGS ///////////////////////////////////////////////

const Tint kHatchHide = { 0.22f, 0.12f, 0.07f, 0.9f, 0.0f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f }, kHatchSign = { 0.86f, 0.72f, 0.55f, 0.85f, 0.0f, Marking, 0.22f, 0.12f, 0.07f };

void hole(Builder &b)
{
	beginGLA(b);
	b.gives(-10.0f, 12.0f, 10.0f);
	b.tint = kDug;
	auto edge = [](float x, float s) { const float k = std::max(1.0f - std::pow(std::fabs(x) / 26.0f, 3.0f), 0.0f); return s * (24.4f * std::pow(k, 0.5f) + 0.8f * std::sin(x * 1.3f + s * 1.4f)); };
	heap(b, -25.8f, 25.8f, 16, 16, [&](float x) { return edge(x, 1.0f); }, [&](float x) { return edge(x, -1.0f); }, [](float x, float y) {
		const float r = std::sqrt((x + 1.0f) * (x + 1.0f) + y * y) / 25.0f, k = std::clamp(1.12f - r, 0.0f, 1.0f), h = 9.4f * std::pow(k, 0.85f) - 0.09f * x * k;
		return h + 0.7f * rough(x, y) * std::min(k * 3.0f, 1.0f) + 0.1f - (r > 1.0f ? 0.7f : 0.0f);
	});
	b.aim({ 4.1f, 0.0f, 10.0f }, -6.8f); // the shaft's head
	b.tint = kConcrete;
	b.turned({ 0.0f, 0.0f, -5.4f }, { 0.0f, 0.0f, -0.6f }, { { 0.0f, 9.2f }, { 1.0f, 10.8f } }, 12, false);
	b.tint = kTeam;
	b.turned({ 0.0f, 0.0f, -1.0f }, { 0.0f, 0.0f, 0.9f }, { { 0.0f, 10.8f }, { 0.12f, 11.3f }, { 0.85f, 11.3f }, { 1.0f, 11.0f }, { 1.0f, 9.0f }, { 0.55f, 8.8f } }, 12, false);
	b.tint = kHatchHide;
	b.turned({ 0.0f, 0.0f, -0.4f }, { 0.0f, 0.0f, 0.35f }, { { 0.0f, 10.0f }, { 1.0f, 10.0f } }, 12);
	b.tint = kOldIron;
	b.box(-8.8f, 8.8f, -0.16f, 0.16f, 0.3f, 0.5f);
	for (float s : { -1.0f, 1.0f })
		for (float x : { -4.4f, 4.4f })
			b.box(x - 0.8f, x + 0.8f, std::min(s * 7.0f, s * 9.4f), std::max(s * 7.0f, s * 9.4f), 0.3f, 1.1f, 0.12f);
	crest(b, { 0.0f, 0.0f, 0.36f }, kRight, kFore, 7.4f, kHatchSign);
	b.level();
	const Tint pale = { 0.44f, 0.43f, 0.38f, 0.9f, 0.0f, Concrete }, dark = { 0.16f, 0.155f, 0.15f, 0.9f, 0.0f, Concrete };
	const struct { float x, y, z, up, left, size; bool hollow; } lumps[8] = { { 4.0f, -14.6f, 5.4f, -8.0f, 60.0f, 1.0f, true }, { 2.0f, 14.4f, 5.6f, 6.0f, -58.0f, 0.9f, true }, { -9.6f, -10.4f, 7.4f, 14.0f, -34.0f, 1.2f, true }, { -15.0f, -0.2f, 5.6f, 20.0f, -36.0f, 0.85f, true },
		{ 13.4f, 18.0f, 2.6f, 8.0f, -36.0f, 1.0f, false }, { -18.2f, 4.4f, 3.8f, 16.0f, 88.0f, 1.05f, false }, { -17.6f, -19.6f, 1.6f, 6.0f, -32.0f, 1.0f, false }, { 19.0f, -9.0f, 2.2f, -14.0f, 20.0f, 0.8f, false } };
	for (const auto &l : lumps) // blocks and slabs of what stood here
	{
		block(b, { l.x, l.y, l.z }, l.up, l.left, 5.6f * l.size, 2.8f * l.size, 2.4f * l.size, l.hollow ? pale : dark);
		if (!l.hollow)
			continue;
		b.aim({ l.x, l.y, l.z }, l.up, l.left);
		b.tint = kBore;
		for (float s : { -1.25f, 1.25f })
			b.plaque({ s * l.size, 0.0f, 1.2f * l.size }, kFore, kLeft, 1.8f * l.size, 1.8f * l.size, 0.06f);
		b.level();
	}
	b.tint = kOldWood;
	bar(b, { -20.0f, 12.0f, 0.6f }, { -10.0f, 15.0f, 7.0f }, 0.55f);
	bar(b, { 16.0f, -18.0f, 0.4f }, { 11.0f, -12.0f, 6.0f }, 0.5f);
	b.tint = kOldIron;
	pipe(b, { { -13.0f, 8.0f, 4.0f }, { -14.0f, 9.0f, 10.4f }, { -12.6f, 10.4f, 11.6f } }, 0.34f, 6);
}
// Its cover, in two halves that open.
void holeCover(Builder &b)
{
	beginGLA(b);
	const V3 at = { 4.25f, -0.7f, 9.0f };
	for (float s : { -1.0f, 1.0f })
	{
		b.on(s > 0.0f ? "LEFT" : "RIGHT", s > 0.0f ? "ARC01" : "ARC02");
		b.aim(at, -6.8f);
		auto half = [&](float r) { // from the middle, counter-clockwise
			Line l;
			for (int i = 0; i <= 6; ++i)
			{
				const float a = 0.5235988f * static_cast<float>(i) + (s > 0.0f ? 0.0f : 3.1415927f);
				l.push_back({ r * std::cos(a), r * std::sin(a) + s * 0.08f });
			}
			return l;
		};
		b.tint = kTeam;
		b.loft({ flat(half(9.7f), -1.5f), flat(half(10.2f), -1.2f), flat(half(10.2f), 0.3f), flat(half(9.9f), 0.55f), flat(half(8.5f), 0.55f), flat(half(8.4f), 0.1f) }, true, false);
		b.tint = kHatchHide;
		++b.shape;
		b.face(flat(half(8.45f), 0.15f));
		crestPart(b, { 0.0f, 0.0f, 0.16f }, kRight, kFore, 7.0f, kHatchSign, { 0.0f, s, 0.0f }, 0.1f);
	}
}

// Tyres, crates, sheets and boards thrown together and set alight.
struct Junk { char what; float x, y, z, up, left, a, c; };
void burning(Builder &b, const Junk *junk, size_t n)
{
	beginGLA(b);
	for (size_t i = 0; i < n; ++i)
	{
		const Junk &j = junk[i];
		if (j.what == 't')
		{
			oldTyre(b, { j.x, j.y, j.z }, j.up, j.left, j.a);
			continue;
		}
		if (j.what == 'c' || j.what == 'k')
		{
			crate(b, { j.x, j.y, j.z }, j.a, j.a * 0.94f, j.c, j.left, j.what == 'k' ? kCharred : kOldWood);
			continue;
		}
		b.aim({ j.x, j.y, j.z }, j.up, j.left);
		if (j.what == 'e')
		{
			b.tint = kEmber;
			b.plate({ { -j.a * 0.6f, -j.c * 0.35f }, { 0.0f, -j.c * 0.6f }, { j.a * 0.55f, -j.c * 0.2f }, { j.a * 0.35f, j.c * 0.6f }, { -j.a * 0.35f, j.c * 0.5f } }, -0.2f, 0.25f, 0.15f);
		}
		else
		{
			b.tint = j.what == 's' ? kSooty : j.what == 'r' ? kPly : j.what == 'b' ? kOldWood : kCharred;
			b.box(-j.a * 0.5f, j.a * 0.5f, -j.c * 0.5f, j.c * 0.5f, -0.18f, 0.18f, 0.05f);
		}
		b.level();
	}
}
void barricade(Builder &b)
{
	static const Junk s_junk[] = {
		{ 't', 19.6f, 0.0f, 1.5f, 62.0f, 20.0f, 2.2f, 0.0f }, { 't', 10.8f, 3.8f, 1.8f, 20.0f, 60.0f, 2.2f, 0.0f }, { 't', 10.6f, -0.6f, 1.6f, 72.0f, 190.0f, 2.2f, 0.0f }, { 't', 7.2f, 5.0f, 1.9f, 12.0f, 40.0f, 2.2f, 0.0f }, { 't', 7.4f, -5.6f, 1.4f, 80.0f, 0.0f, 2.2f, 0.0f }, { 't', -1.1f, 2.6f, 1.9f, 25.0f, 130.0f, 2.2f, 0.0f },
		{ 't', -3.4f, -1.4f, 2.0f, 48.0f, 200.0f, 2.2f, 0.0f }, { 't', -5.4f, 3.4f, 1.8f, 30.0f, 80.0f, 2.2f, 0.0f }, { 't', -7.6f, 0.2f, 1.9f, 55.0f, 250.0f, 2.2f, 0.0f }, { 't', -12.4f, -2.2f, 1.6f, 66.0f, 100.0f, 2.2f, 0.0f }, { 't', -17.2f, 5.4f, 1.8f, 30.0f, 20.0f, 2.2f, 0.0f }, { 't', 2.6f, -0.8f, 4.0f, 70.0f, 40.0f, 2.1f, 0.0f },
		{ 'c', 17.0f, 3.2f, -0.2f, 0.0f, 18.0f, 3.8f, 3.6f }, { 'c', 12.2f, -4.6f, -0.2f, 0.0f, 20.0f, 4.8f, 4.4f }, { 'k', 6.2f, 0.4f, -0.2f, 0.0f, 20.0f, 4.6f, 4.2f }, { 'c', -8.8f, -3.0f, -0.2f, 0.0f, 16.0f, 4.0f, 3.4f }, { 'c', -18.8f, 1.0f, -0.2f, 0.0f, 24.0f, 5.0f, 4.6f },
		{ 's', 15.4f, -1.4f, 2.9f, 34.0f, -36.0f, 8.0f, 4.6f }, { 's', 3.4f, 4.4f, 2.8f, 38.0f, 215.0f, 7.4f, 5.6f }, { 'r', 1.6f, -4.4f, 2.4f, 20.0f, 65.0f, 8.6f, 4.4f }, { 's', -10.6f, 3.4f, 2.8f, 34.0f, -62.0f, 9.0f, 7.0f }, { 'r', -15.8f, -4.4f, 1.6f, 32.0f, 112.0f, 5.6f, 4.0f },
		{ 'b', 14.8f, 5.0f, 1.8f, 14.0f, 92.0f, 7.6f, 1.2f }, { 'x', 6.8f, -5.6f, 2.8f, -8.0f, 76.0f, 6.8f, 1.2f }, { 'x', -2.4f, 5.4f, 2.4f, 16.0f, 98.0f, 7.0f, 1.2f }, { 'b', -4.6f, -4.4f, 3.0f, 10.0f, 64.0f, 7.2f, 1.2f }, { 'b', -9.2f, -5.8f, 1.4f, 16.0f, 30.0f, 7.4f, 1.1f }, { 'b', -17.8f, 6.2f, 2.2f, 24.0f, 28.0f, 6.0f, 1.2f }, { 'x', -14.4f, 0.0f, 4.2f, 14.0f, 15.0f, 5.6f, 1.0f },
		{ 'e', 14.0f, -2.0f, 0.3f, 0.0f, 10.0f, 2.6f, 1.6f }, { 'e', 9.0f, 2.0f, 0.3f, 0.0f, 50.0f, 2.4f, 1.8f }, { 'e', 0.4f, 1.0f, 0.3f, 0.0f, 90.0f, 2.8f, 2.0f }, { 'e', -6.6f, -1.0f, 0.3f, 0.0f, 0.0f, 2.6f, 1.6f }, { 'e', -15.4f, 1.4f, 0.3f, 0.0f, 30.0f, 2.4f, 1.8f }
	};
	burning(b, s_junk, sizeof(s_junk) / sizeof(s_junk[0]));
	b.smokes({ 14.0f, -2.0f, 0.4f }, 7.0f);
	b.smokes({ -5.8f, -2.9f, 1.3f }, 8.0f);
	b.smokes({ -15.6f, 0.0f, 2.0f }, 6.0f);
}
void barricadeHub(Builder &b)
{
	static const Junk s_junk[] = {
		{ 't', 8.6f, -3.4f, 1.6f, 66.0f, 10.0f, 2.3f, 0.0f }, { 't', 7.6f, 1.8f, 1.8f, 40.0f, 60.0f, 2.3f, 0.0f }, { 't', 2.6f, -0.8f, 4.4f, 74.0f, 0.0f, 2.3f, 0.0f }, { 't', -2.6f, 5.6f, 1.6f, 60.0f, 20.0f, 2.3f, 0.0f }, { 't', -2.4f, -5.6f, 1.8f, 48.0f, 250.0f, 2.3f, 0.0f }, { 't', -5.6f, -2.0f, 1.9f, 34.0f, 160.0f, 2.3f, 0.0f }, { 't', -7.8f, 2.6f, 1.6f, 56.0f, 210.0f, 2.3f, 0.0f }, { 't', -0.4f, 1.2f, 2.0f, 20.0f, 100.0f, 2.3f, 0.0f },
		{ 'c', 4.0f, -4.0f, -0.2f, 0.0f, 28.0f, 4.4f, 4.4f }, { 'k', 1.3f, 1.2f, -0.2f, 0.0f, 12.0f, 4.0f, 3.8f }, { 's', 3.4f, 5.6f, 2.5f, 40.0f, 235.0f, 7.0f, 5.0f }, { 'r', -7.8f, -5.4f, 1.8f, 34.0f, 112.0f, 5.6f, 4.2f }, { 's', -2.6f, -2.2f, 4.2f, 28.0f, 130.0f, 5.2f, 4.2f },
		{ 'x', 7.4f, 6.0f, 1.8f, 12.0f, 36.0f, 6.6f, 1.2f }, { 'x', 7.4f, -6.0f, 2.8f, 18.0f, 118.0f, 6.0f, 1.1f }, { 'b', -6.0f, 5.4f, 2.2f, 18.0f, 44.0f, 7.4f, 1.2f }, { 'b', -7.0f, -5.6f, 3.0f, 14.0f, -38.0f, 7.4f, 1.2f }, { 'b', 0.6f, -5.2f, 4.4f, 24.0f, 70.0f, 6.0f, 1.0f },
		{ 'e', 5.6f, 0.4f, 0.3f, 0.0f, 10.0f, 2.8f, 1.8f }, { 'e', -3.4f, 1.6f, 0.3f, 0.0f, 60.0f, 2.8f, 2.0f }, { 'e', -1.4f, -3.0f, 0.3f, 0.0f, 0.0f, 2.4f, 1.4f }
	};
	burning(b, s_junk, sizeof(s_junk) / sizeof(s_junk[0]));
	b.smokes({ 5.0f, 1.0f, 1.0f }, 6.0f);
	b.smokes({ -3.0f, 0.0f, 0.6f }, 6.0f);
}
void barricadeSpan(Builder &b)
{
	static const Junk s_junk[] = {
		{ 't', 6.6f, 3.8f, 1.8f, 24.0f, 50.0f, 2.2f, 0.0f }, { 't', 4.4f, 0.2f, 1.9f, 46.0f, 190.0f, 2.2f, 0.0f }, { 't', 0.6f, 2.8f, 1.8f, 28.0f, 110.0f, 2.2f, 0.0f }, { 't', -1.4f, -1.2f, 2.0f, 56.0f, 230.0f, 2.2f, 0.0f }, { 't', -5.4f, -2.0f, 1.6f, 68.0f, 80.0f, 2.2f, 0.0f }, { 't', -11.0f, 5.0f, 1.8f, 34.0f, 20.0f, 2.2f, 0.0f }, { 't', 3.4f, -2.8f, 3.8f, 72.0f, 30.0f, 2.1f, 0.0f },
		{ 'c', -11.4f, 0.4f, -0.2f, 0.0f, 20.0f, 4.8f, 4.4f }, { 'c', -2.0f, -3.6f, -0.2f, 0.0f, 18.0f, 4.2f, 3.6f }, { 'k', 1.4f, 0.2f, -0.2f, 0.0f, 32.0f, 4.2f, 3.6f },
		{ 's', 10.6f, -0.4f, 1.9f, 22.0f, 184.0f, 7.4f, 5.4f }, { 's', -3.6f, 3.6f, 2.8f, 34.0f, -60.0f, 8.6f, 6.4f }, { 'r', -9.4f, -4.4f, 1.6f, 34.0f, 112.0f, 5.6f, 4.0f },
		{ 'x', 4.8f, 6.8f, 1.8f, 12.0f, 96.0f, 6.6f, 1.2f }, { 'b', 3.6f, -4.4f, 2.6f, 14.0f, 62.0f, 6.8f, 1.2f }, { 'b', -2.8f, -5.6f, 1.6f, 16.0f, 30.0f, 7.0f, 1.1f }, { 'b', -11.6f, 6.0f, 2.2f, 22.0f, 30.0f, 5.8f, 1.2f }, { 'x', 13.2f, -1.2f, 2.8f, 10.0f, 80.0f, 7.0f, 1.2f }, { 'x', -7.4f, 0.2f, 4.0f, 14.0f, 15.0f, 5.0f, 1.0f },
		{ 'e', 6.4f, 0.6f, 0.3f, 0.0f, 10.0f, 2.6f, 1.6f }, { 'e', -2.4f, 0.8f, 0.3f, 0.0f, 60.0f, 2.8f, 1.8f }, { 'e', -8.4f, 1.8f, 0.3f, 0.0f, 30.0f, 2.2f, 1.6f }
	};
	burning(b, s_junk, sizeof(s_junk) / sizeof(s_junk[0]));
	b.smokes({ 6.8f, 1.1f, 0.6f }, 6.0f);
	b.smokes({ -2.6f, 0.1f, 1.0f }, 7.0f);
}

void toxinTank(Builder &b)
{
	beginGLA(b);
	b.gives(12.0f, 2.0f, 11.0f);
	const float y = 0.7f, z = 14.2f, r = 8.3f;
	const Tint shell = { 0.31f, 0.32f, 0.21f, 0.55f, 0.05f, Painted, 0.0f, 0.0f, 0.0f, 0.0f, 0.8f };
	b.tint = kConcrete; // saddles
	for (float x : { -19.6f, 19.0f })
		b.beam({ { y - 7.0f, -0.2f }, { y + 7.0f, -0.2f }, { y + 7.0f, 9.4f }, { y + 4.4f, 7.0f }, { y, 5.8f }, { y - 4.4f, 7.0f }, { y - 7.0f, 9.4f } }, x - 2.0f, x + 2.0f, 0.2f);
	b.tint = shell;
	b.turned({ -25.6f, y, z }, { 23.8f, y, z }, { { 0.0f, 0.6f }, { 0.015f, 4.2f }, { 0.045f, 6.9f }, { 0.075f, r }, { 0.92f, r }, { 0.955f, 6.9f }, { 0.985f, 4.2f }, { 1.0f, 0.6f } }, 18);
	b.tint = { 0.27f, 0.24f, 0.19f, 0.6f, 0.2f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.7f };
	for (float x : { -19.6f, -6.4f, 6.4f, 19.0f }) // straps
		b.turned({ x - 0.7f, y, z }, { x + 0.7f, y, z }, { { 0.0f, r }, { 0.05f, r + 0.35f }, { 0.95f, r + 0.35f }, { 1.0f, r } }, 18, false);
	b.tint = { 0.42f, 0.05f, 0.03f, 0.7f, 0.0f, Marking, 0.31f, 0.32f, 0.21f }; // two red stripes along its sides
	for (float side : { -1.0f, 1.0f })
		for (float h : { -1.3f, 1.3f })
			b.plaque({ 0.0f, y + side * (r * 0.965f), z + h * 1.2f }, side > 0.0f ? kOnLeft : kFore, unit(V3{ 0.0f, -side * h * 0.17f, 1.0f }), 11.6f, 1.2f, 0.28f);
	poison(b, { 12.6f, y - r - 0.1f, z + 1.0f }, kFore, kUp, 4.0f);
	poison(b, { 12.6f, y + r + 0.1f, z + 1.0f }, kOnLeft, kUp, 4.0f);
	poison(b, { 23.0f, y, z }, kOnFront, kUp, 4.0f);
	b.tint = kOldIron; // manholes on top, a pipe down its end
	for (float x : { -12.0f, 14.4f })
	{
		b.turned({ x, y, z + r - 0.4f }, { x, y, z + r + 1.2f }, { { 0.0f, 2.5f }, { 0.6f, 2.5f }, { 0.62f, 2.9f }, { 1.0f, 2.9f } }, 12);
		b.turned({ x, y, z + r + 1.1f }, { x, y, z + r + 1.7f }, { { 0.0f, 0.5f }, { 1.0f, 0.4f } }, 6);
	}
	pipe(b, { { -16.4f, y, z + r - 0.6f }, { -16.4f, y, 23.6f }, { -27.4f, y, 23.6f }, { -27.4f, y, 0.8f } }, 0.75f, 8);
	b.tint = kRed;
	b.turned({ -28.5f, y, 6.0f }, { -28.1f, y, 6.0f }, { { 0.0f, 1.8f }, { 1.0f, 1.8f } }, 12);
	// A platform with a ladder on the right, and a glass that shows how full it is.
	b.tint = kOldIron;
	for (float x : { -13.0f, 7.0f })
	{
		bar(b, { x, y - 7.6f, 6.0f }, { x, -15.4f, 6.0f }, 0.4f);
		bar(b, { x, -15.4f, 0.0f }, { x, -15.4f, 10.6f }, 0.4f);
	}
	for (float h : { 8.4f, 10.4f })
		bar(b, { -13.0f, -15.4f, h }, { 7.0f, -15.4f, h }, 0.28f);
	b.tint = kRustyTin;
	b.box(-13.4f, 7.4f, -15.6f, -8.6f, 6.0f, 6.5f, 0.1f);
	ladder(b, { -16.0f, -14.0f, 0.0f }, { -14.2f, -14.0f, 6.4f }, kLeft, 3.0f);
	ladder(b, { -3.0f, y - r - 0.9f, 6.4f }, { -3.0f, y - r + 1.6f, 21.0f }, kFore, 3.0f);
	b.tint = kBore;
	b.plaque({ -10.8f, y - r + 0.1f, z }, kFore, kUp, 2.0f, 9.0f, 0.5f, 0.12f);
	b.plaque({ -10.8f, y + r - 0.1f, z }, kOnLeft, kUp, 2.0f, 9.0f, 0.5f, 0.12f);
	b.tint = kToxin;
	b.plaque({ -10.8f, y - r - 0.35f, z - 0.6f }, kFore, kUp, 1.2f, 7.0f, 0.2f);
	b.plaque({ -10.8f, y + r + 0.35f, z - 0.6f }, kOnLeft, kUp, 1.2f, 7.0f, 0.2f);
	for (const Line &pool : { Line{ { -29.0f, -1.6f }, { -25.0f, -3.4f }, { -22.6f, 0.4f }, { -24.0f, 4.0f }, { -28.0f, 3.6f } }, Line{ { 1.0f, 2.0f }, { 4.4f, 0.6f }, { 8.0f, 3.0f }, { 6.6f, 7.0f }, { 2.0f, 6.4f } } }) // it leaks
		b.plate(pool, -0.1f, 0.35f, 0.15f);
	for (float x : { 3.4f, 4.8f })
		b.plaque({ x, y + r - 0.15f, z - 3.0f - x }, kOnLeft, kUp, 0.7f, 4.0f + x, 0.3f, 0.1f);
}

void demoTrap(Builder &b)
{
	b.metre = 0.11f;
	b.plates = 1.25f;
	b.on("BODY");
	const float r = 3.35f;
	b.tint = { 0.50f, 0.51f, 0.52f, 0.42f, 0.5f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.35f };
	b.turned({ 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 9.2f }, { { 0.0f, r }, { 0.02f, r * 1.03f }, { 0.05f, r * 0.97f }, { 0.22f, r * 0.97f }, { 0.25f, r * 1.05f }, { 0.29f, r * 1.05f }, { 0.32f, r * 0.97f }, { 0.62f, r * 0.97f }, { 0.65f, r * 1.05f }, { 0.69f, r * 1.05f }, { 0.72f, r * 0.97f }, { 0.97f, r * 0.97f }, { 0.975f, r * 1.04f }, { 1.0f, r * 1.03f }, { 1.0f, r * 0.92f }, { 0.975f, r * 0.9f } }, 16);
	b.tint = kTeam;
	b.turned({ 0.0f, 0.0f, 7.8f }, { 0.0f, 0.0f, 8.95f }, { { 0.0f, r * 0.97f }, { 0.04f, r * 1.05f }, { 0.96f, r * 1.05f }, { 1.0f, r * 0.97f } }, 16, false);
	b.turned({ 0.0f, 0.0f, 4.0f }, { 0.0f, 0.0f, 5.3f }, { { 0.0f, r * 0.97f }, { 0.04f, r * 1.05f }, { 0.96f, r * 1.05f }, { 1.0f, r * 0.97f } }, 16, false);
	b.tint = kOldIron; // bungs in its lid
	b.turned({ 1.6f, 1.2f, 8.9f }, { 1.6f, 1.2f, 9.35f }, { { 0.0f, 0.7f }, { 1.0f, 0.6f } }, 8);
	b.turned({ -2.0f, 0.4f, 8.9f }, { -2.0f, 0.4f, 9.2f }, { { 0.0f, 0.45f }, { 1.0f, 0.4f } }, 8);
	const Tint stick = { 0.55f, 0.05f, 0.04f, 0.6f, 0.0f, Cloth, 0.45f, 0.04f, 0.03f, 0.3f }, tape = { 0.56f, 0.44f, 0.22f, 0.7f, 0.0f, Cloth, 0.48f, 0.36f, 0.17f, 0.3f };
	for (int i = 0; i < 4; ++i) // four bundles of dynamite, a clock over each
	{
		const float a = 1.5707963f * static_cast<float>(i) + 0.42f;
		const V3 d = { std::cos(a), std::sin(a), 0.0f }, right = { -d.y, d.x, 0.0f }, o = d * (r * 1.02f);
		b.tint = stick;
		for (int k = 0; k < 6; ++k)
		{
			const V3 p = o + right * (0.62f * (static_cast<float>(k) - 2.5f)) + d * (0.25f - 0.05f * (static_cast<float>(k) - 2.5f) * (static_cast<float>(k) - 2.5f));
			b.turned(p + kUp * 3.3f, p + kUp * 6.0f, { { 0.0f, 0.3f }, { 0.04f, 0.33f }, { 0.96f, 0.33f }, { 1.0f, 0.24f } }, 6);
		}
		b.tint = tape;
		b.plaque(o + d * 0.1f + kUp * 4.65f, right, kUp, 3.9f, 0.4f, 0.54f, 0.12f);
		const V3 t = o - d * 0.18f + kUp * 7.0f;
		b.tint = kPale;
		b.plaque(t, right, kUp, 1.9f, 1.3f, 0.5f, 0.12f);
		b.tint = kBlack;
		b.plaque(t + d * 0.5f - right * 0.2f, right, kUp, 1.15f, 0.7f, 0.05f);
		b.tint = { 1.0f, 0.12f, 0.06f, 0.4f, 0.0f, Glow };
		for (float x : { -0.55f, -0.2f, 0.15f })
			b.plaque(t + d * 0.55f + right * x, right, kUp, 0.2f, 0.42f, 0.04f);
		b.tint = { 0.10f, 0.10f, 0.10f, 0.6f, 0.0f, Smooth }; // its wires
		pipe(b, { t + d * 0.3f - kUp * 0.6f - right * 0.4f, o + d * 0.7f - right * 0.8f + kUp * 6.2f, o + d * 0.3f - right * 1.0f + kUp * 5.9f }, 0.09f, 4);
		pipe(b, { t + kUp * 0.6f + d * 0.3f, o + d * 0.5f + kUp * 9.3f, d * 1.4f + kUp * 9.4f }, 0.1f, 4);
	}
	b.tint = kIron;
	b.turned({ 0.0f, -0.1f, 8.9f }, { 0.0f, -0.1f, 9.2f }, { { 0.0f, 1.4f }, { 1.0f, 1.2f } }, 10);
	b.on("BEACON", "REDLIGHT03", "REDLIGHT03");
	b.tint = { 1.0f, 0.10f, 0.05f, 0.3f, 0.0f, Glow };
	b.turned({ 0.0f, -0.1f, 9.1f }, { 0.0f, -0.1f, 9.8f }, { { 0.0f, 0.8f }, { 0.6f, 0.7f }, { 1.0f, 0.2f } }, 10);
}
}

const std::vector<Design> &designsGLADefences()
{
	static const std::vector<Design> s_designs = {
		bright(2.15f, { "ubpalace", {}, {}, {}, palace, false, true, 4096u }),
		bright(2.20f, { "ubpalaceeg", {}, {}, {}, palaceFortified, false, true, 4096u }),
		bright(2.18f, { "ubpalaceegx", {}, {}, {}, palaceHeld, false, true, 4096u }),
		bright(1.65f, { "ubscudstrm", { "ubscudstrm_a1", "ubscudstrm_a2", "ubscudstrm_a3" }, {}, {}, scudStorm, false, true, 4096u }),
		bright(1.65f, { "ubscudstrm_a5", {}, {}, {}, scudLamp, false, true, 256u }),
		bright(1.23f, { "ubscudstrm_a6", {}, {}, {}, scudSail, false, true, 512u }),
		bright(1.15f, { "ubscudstrm_f", {}, {}, {}, scudFlag, false, true, 512u }),
		bright(1.75f, { "ubstingers", {}, {}, {}, stingerSite, false, true, 2048u }),
		bright(1.72f, { "ubundtunn", {}, {}, {}, tunnel, false, true, 2048u }),
		bright(1.75f, { "ubtoxtunn", {}, {}, {}, tunnelToxin, false, true, 2048u }),
		bright(2.20f, { "ubsnatk", { "ubsnatk_1" }, {}, {}, sneakStanding, false, true, 2048u }),
		bright(2.05f, { "ubsnkatk_1anm", { "ubsnatk_sanm" }, {}, {}, sneakRising, false, true, 2048u }),
		bright(1.77f, { "ubhole", {}, {}, {}, hole, false, true, 1024u }),
		bright(2.55f, { "ubhole_a1", {}, {}, {}, holeCover, false, true, 1024u }),
		bright(2.05f, { "ubburnbarr", {}, {}, {}, barricade, false, true, 1024u }),
		bright(2.05f, { "ubburnbarrx", {}, {}, {}, barricadeHub, false, true, 1024u }),
		bright(2.05f, { "ubburnbarry", {}, {}, {}, barricadeSpan, false, true, 1024u }),
		bright(1.30f, { "pmtoxictnk", {}, {}, {}, toxinTank, false, true, 1024u }),
		bright(1.43f, { "exhidebomb", {}, {}, {}, demoTrap, false, true, 512u }),
	};
	return s_designs;
}

}
}
}
