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

// FILE: FamModelsTownsAsiaCity.cpp /////////////////////////////////////////////////
// Fire & Manoeuvre: the cities of the far east; see FamModel.h.
/////////////////////////////////////////////////////////////////////////////////

// GeneralsX @feature Jarrod Strachan 24/12/2026 New models: the cities of the far east.
#include "FamModelKitTowns.h"

namespace GeneralsX
{
namespace Graphics
{
namespace FamModel
{
namespace
{
// ---- Shared ----

// While it lives, what is drawn follows a wall that gives way only with its corners: right for small things of which there are
// many. (Cut fine like the walls, all of a large building's windows would be more than a part can hold.)
struct Stiff
{
	Builder &b;
	bool was, on;
	explicit Stiff(Builder &of) : b(of), was(of.rooted), on(of.ruin > 0.0f && of.wear != Razed && of.rooted && !of.fit)
	{
		if (!on)
			return;
		b.rooted = false;
		b.fit = [&of](V3 p) { return of.sagged(p); };
	}
	~Stiff()
	{
		if (!on)
			return;
		b.rooted = was;
		b.fit = nullptr;
	}
	Stiff(const Stiff &) = delete;
	Stiff &operator=(const Stiff &) = delete;
};
// Their flag where the game's flies another way (way: along the cloth), or hangs on joints of other names (from the pole outwards).
void flagOn(Builder &b, V3 foot, V3 way, const char *pole, const char *const joint[3])
{
	const ByMen men(b);
	const Aside aside(b);
	const V3 over = cross(way, kUp);
	b.on("POLE", pole);
	b.tint = kWhiteTin;
	b.turned(foot - kUp * 1.0f, foot + kUp * 29.4f, { { 0.0f, 0.5f }, { 0.08f, 0.5f }, { 0.085f, 0.3f }, { 0.985f, 0.24f }, { 0.985f, 0.45f }, { 1.0f, 0.2f } }, 6);
	const float along[4] = { 0.0f, 5.1f, 9.8f, 14.1f }, off[4] = { 0.05f, -1.45f, -1.75f, -2.3f }, low[4] = { 19.7f, 19.7f, 19.7f, 19.8f }, high[4] = { 28.7f, 28.6f, 28.3f, 28.0f };
	for (int i = 0; i < 3; ++i)
	{
		b.on(joint[i], std::string(joint[i]) + "|" + pole);
		b.tint = kTeam;
		auto ring = [&](int k) { const V3 p = foot + way * along[k] + over * off[k], t = over * 0.1f; return Ring{ p - t + kUp * low[k], p + t + kUp * low[k], p + t + kUp * high[k], p - t + kUp * high[k] }; };
		b.block({ ring(i), ring(i + 1) });
	}
}

// A rack of rods on two poles that catches the television's waves; along: the way its long rods run.
void rack(Builder &b, V3 at, float h, float w, V3 along)
{
	along = unit(along);
	const V3 over = cross(kUp, along), top = at + kUp * (h - 0.4f);
	b.tint = kSteel;
	for (float s : { -0.22f, 0.22f })
		bar(b, at + along * (w * s), at + along * (w * s) + kUp * h, 0.17f);
	b.tint = kIron;
	repeat(b, over * (w * 0.2f), 3);
	bar(b, top - over * (w * 0.2f) - along * (w * 0.5f), top - over * (w * 0.2f) + along * (w * 0.5f), 0.14f);
	repeat(b, along * (w * 0.24f), 4);
	bar(b, top - along * (w * 0.36f) - over * (w * 0.34f), top - along * (w * 0.36f) + over * (w * 0.34f), 0.12f);
	b.use(kIron);
}
// Where a roof was mended with other felt: patches, none quite square.
void mended(Builder &b, const std::vector<P2> &at, float z, float size, Tint felt)
{
	b.tint = felt;
	int i = 0;
	for (P2 p : at)
	{
		const float w = size * (0.8f + 0.24f * static_cast<float>(i % 3)), d = size * (1.15f - 0.21f * static_cast<float>((i * 2) % 4)), k = 0.08f * size * static_cast<float>(i % 2 ? 1 : -1);
		++b.shape;
		b.face({ { p.x - w * 0.5f, p.y - d * 0.5f + k, z + 0.06f }, { p.x + w * 0.5f, p.y - d * 0.5f, z + 0.06f }, { p.x + w * 0.5f - k, p.y + d * 0.5f, z + 0.06f }, { p.x - w * 0.5f, p.y + d * 0.5f - k, z + 0.06f } });
		++i;
	}
}
// A ledge all round.
void ledge(Builder &b, const Line &plan, float z, float tall, float out)
{
	b.loft({ flat(plan, z - tall * 0.6f), flat(grown(plan, out), z - tall * 0.5f), flat(grown(plan, out), z + tall * 0.4f), flat(plan, z + tall * 0.6f) }, false, false);
}
// The wall over an edge of a plan (whose corners go round to the left).
WallSide wallOver(P2 p, P2 q)
{
	const V3 way = { q.x - p.x, q.y - p.y, 0.0f };
	return { { p.x, p.y, 0.0f }, unit(way), std::sqrt(dot(way, way)) };
}
// A band round a large house, drawn in short pieces. way: how far out and how high, from below upwards.
void belt(Builder &b, const Line &plan, const Line &way, float piece = 14.0f)
{
	const Stiff stiff(b);
	std::vector<Line> ring;
	for (P2 p : way)
		ring.push_back(grown(plan, p.x));
	for (size_t e = 0; e < plan.size(); ++e)
	{
		const size_t f = (e + 1u) % plan.size();
		const int n = std::max(static_cast<int>(wallOver(plan[e], plan[f]).width / piece + 0.99f), 1);
		for (size_t j = 0; j + 1u < way.size(); ++j)
		{
			auto at = [&](size_t row, int k) {
				const P2 p = ring[row][e], q = ring[row][f];
				const float t = static_cast<float>(k) / static_cast<float>(n);
				return V3{ p.x + (q.x - p.x) * t, p.y + (q.y - p.y) * t, way[row].y };
			};
			++b.shape;
			for (int k = 0; k < n; ++k)
				b.face({ at(j, k), at(j, k + 1), at(j + 1u, k + 1), at(j + 1u, k) });
		}
	}
}
// The band in the team's colour round one that is full of soldiers.
void teamBelt(Builder &b, const Line &plan, float z, float tall = 2.6f)
{
	const ByMen men(b);
	b.tint = kTeam;
	belt(b, plan, { { 0.0f, z - tall * 0.5f }, { 1.6f, z - tall * 0.5f }, { 1.6f, z + tall * 0.5f }, { 0.0f, z + tall * 0.5f } });
}
// A pipe down a wall, with its shoes.
void gutter(Builder &b, const WallSide &s, float a, float z0, float z1, float r = 0.42f, Tint iron = kGreyCase)
{
	b.tint = iron;
	b.turned(s.at(a, z0, r + 0.15f), s.at(a, z1, r + 0.15f), { { 0.0f, r }, { 1.0f, r } }, 6, false);
	repeat(b, kUp * ((z1 - z0) / 3.0f), 3);
	b.plaque(s.at(a, z0 + (z1 - z0) / 6.0f), s.right, kUp, r * 3.4f, 0.6f, r * 2.3f);
	b.use(iron);
}
// Doors of glass, two leaves, under a slab.
void entrance(Builder &b, const WallSide &s, float a, float w, float h, Tint frame, Tint slab, float reach = 3.4f)
{
	b.tint = frame;
	b.plaque(s.at(a, h * 0.5f), s.right, kUp, w + 1.2f, h + 0.6f, 0.4f);
	b.tint = kPane;
	repeat(b, s.right * (w * 0.5f), 2);
	sheet(b, s.at(a - w * 0.25f, h * 0.52f, 0.44f), s.right, kUp, w * 0.40f, h * 0.84f);
	b.tint = kSteel;
	b.plaque(s.at(a - w * 0.25f, h * 0.45f, 0.44f), s.right, kUp, w * 0.40f, 0.35f, 0.25f);
	b.use(slab);
	lit(b, s.at(a, h * 0.52f, 0.5f), s.right, kUp, w * 0.9f, h * 0.84f);
	b.plaque(s.at(a, h + 1.1f), s.right, kUp, w + 3.6f, 0.8f, reach, 0.12f);
}
// What soldiers put round a square house and on its roof: bags along one half of each side, wire along the other.
void dugIn(Builder &b, float x0, float x1, float y0, float y1, float roof, float in = 3.6f, float bagged = 26.0f, int rows = 3)
{
	const Stiff stiff(b);
	for (int i = 0; i < 4; ++i)
	{
		const WallSide s = sideOf(static_cast<Facing>(i), x0, x1, y0, y1);
		const float w = s.width, far = std::min(w * 0.42f, bagged), from = i & 1 ? w * 0.05f : w * 0.95f - far;
		sandbags(b, s.at(from, 0.0f, 3.0f), s.at(from + far, 0.0f, 3.0f), rows);
		const float wire = i & 1 ? w * 0.05f + far + 2.0f : 0.0f;
		coils(b, { s.at(wire, 0.2f, 3.0f), s.at(wire + w * 0.95f - far - 2.0f, 0.2f, 3.0f) });
		if (roof > 0.0f && i % 2 == 0)
			sandbags(b, s.at(w * 0.14f, roof, -in), s.at(w * 0.86f, roof, -in), rows);
		else if (roof > 0.0f)
			coils(b, { s.at(w * 0.16f, roof + 0.2f, -in), s.at(w * 0.84f, roof + 0.2f, -in) });
	}
}
// Shutters of slats, one leaf or two: closed over a window of w times h, or folded back beside it.
void shutters(Builder &b, const WallSide &s, const Spots &at, float w, float h, bool open, Tint paint)
{
	const V3 o = s.at(at[0].x, at[0].y, open ? 0.0f : 0.35f);
	b.tint = paint;
	b.stamps.clear();
	for (P2 p : at)
		for (float k : { 0.0f, 1.0f })
			b.stamps.push_back({ b.part, b.turnedTo(s.right * (p.x - at[0].x + k * (open ? w * 1.62f : w * 0.5f)) + kUp * (p.y - at[0].y)) });
	const V3 leaf = o - s.right * (open ? w * 0.81f : w * 0.25f);
	b.plaque(leaf, s.right, kUp, w * 0.48f, h, 0.35f);
	const Tint dark = { paint.r * 0.55f, paint.g * 0.55f, paint.b * 0.55f, paint.rough, 0.0f, Plaster };
	b.tint = dark;
	for (float z : { -0.24f, 0.24f })
		b.plaque(leaf + kUp * (h * z) + s.out() * 0.35f, s.right, kUp, w * 0.34f, h * 0.40f, 0.02f);
	b.tint = paint;
	for (int i = 0; i < 4; ++i)
		b.plaque(leaf + kUp * (h * (-0.33f + 0.22f * static_cast<float>(i))) + s.out() * 0.37f, s.right, kUp, w * 0.34f, h * 0.06f, 0.12f);
	b.use(paint);
}

// ---- Grounds: what the buildings stand on ----

struct Strip { float x0, x1, y0, y1; };
struct Yard
{
	float x0, x1, y0, y1;
	Tint field;
	bool grass;
	std::vector<Strip> paths;
	bool ramp = false; // a drive at the back
	std::vector<Line> slanting = {}; // paths askew
};
const Tint kLawn = { 0.23f, 0.32f, 0.105f, 0.95f, 0.0f, Earth }, kDryLawn = { 0.33f, 0.31f, 0.16f, 0.95f, 0.0f, Earth }, kGreyYard = { 0.36f, 0.37f, 0.37f, 0.92f, 0.0f, Ground }, kKerb = { 0.50f, 0.50f, 0.485f, 0.85f, 0.0f, Concrete }, kPathSlab = { 0.50f, 0.50f, 0.49f, 0.88f, 0.0f, Ground };
void ground(Builder &b, const Yard &g)
{
	begin(b);
	const Line plan = rect(g.x0, g.x1, g.y0, g.y1);
	const float kerb = std::min((g.x1 - g.x0) * 0.022f, 2.0f), top = 1.8f, w = g.x1 - g.x0, d = g.y1 - g.y0;
	b.tint = kKerb;
	b.loft({ flat(plan, -0.3f), flat(plan, top - 0.25f), flat(grown(plan, -0.25f), top), flat(grown(plan, -kerb), top), flat(grown(plan, -kerb), top - 0.5f) }, false, false);
	const int nx = std::max(static_cast<int>(w / 12.0f), 2), ny = std::max(static_cast<int>(d / 12.0f), 2); // joints between the kerbstones
	b.tint = { 0.30f, 0.30f, 0.29f, 0.95f, 0.0f, Plaster };
	for (float y : { g.y0, g.y1 - kerb })
	{
		repeat(b, { w / static_cast<float>(nx), 0.0f, 0.0f }, nx - 1);
		const float x = g.x0 + w / static_cast<float>(nx);
		stripe(b, x - 0.13f, x + 0.13f, y, y + kerb, top + 0.03f);
	}
	for (float x : { g.x0, g.x1 - kerb })
	{
		repeat(b, { 0.0f, d / static_cast<float>(ny), 0.0f }, ny - 1);
		const float y = g.y0 + d / static_cast<float>(ny);
		stripe(b, x, x + kerb, y - 0.13f, y + 0.13f, top + 0.03f);
	}
	b.use(g.field);
	const float level = g.grass ? top - 0.35f : top - 0.15f;
	++b.shape;
	b.face(flat(grown(plan, -kerb), level));
	auto part = [](float x) { return x - std::floor(x); };
	const float big = std::min(w, d);
	if (g.grass)
	{
		// Longer and shorter grass, worn earth; tufts, more of them along the kerbs.
		for (int kind = 0; kind < 3; ++kind)
		{
			const float k = kind == 0 ? 1.07f : kind == 1 ? 0.91f : 1.0f;
			b.tint = kind == 2 ? Tint{ (g.field.r + 0.30f) * 0.55f, (g.field.g + 0.26f) * 0.5f, (g.field.b + 0.17f) * 0.55f, 0.95f, 0.0f, Earth } : Tint{ g.field.r * k * (kind ? 1.0f : 1.06f), g.field.g * k, g.field.b * k, 0.95f, 0.0f, Earth };
			const int n = kind == 2 ? 4 : 9;
			for (int i = 0; i < n; ++i)
			{
				const int j = kind * 7 + i;
				const float r = big * (kind == 2 ? 0.035f : 0.09f) * (0.7f + 0.6f * part(0.417f * static_cast<float>(j))), x = g.x0 + kerb + r * 1.5f + (w - 2.0f * kerb - r * 3.0f) * part(0.754878f * static_cast<float>(j) + 0.2f), y = g.y0 + kerb + r * 1.5f + (d - 2.0f * kerb - r * 3.0f) * part(0.569840f * static_cast<float>(j) + 0.4f);
				Ring patch;
				for (int c = 0; c < 11; ++c)
				{
					const float a = 0.5711987f * static_cast<float>(c), q = r * (0.75f + 0.65f * part(0.618034f * static_cast<float>(c * 3 + j)));
					patch.push_back({ x + q * std::cos(a), y + q * std::sin(a), level + 0.03f + 0.015f * static_cast<float>(j % 5) });
				}
				++b.shape;
				b.face(patch);
			}
		}
		const bool was = b.loose;
		b.loose = true;
		for (int kind = 0; kind < 2; ++kind)
		{
			b.stamps.clear();
			const int n = std::clamp(static_cast<int>(w * d / 90.0f), 10, 40);
			for (int i = 0; i < n; ++i)
			{
				const int j = i * 2 + kind;
				const bool edge = i % 3 != 0;
				float x = (w - 2.0f * kerb - 2.0f) * (part(0.754878f * static_cast<float>(j) + 0.33f) - 0.5f), y = (d - 2.0f * kerb - 2.0f) * (part(0.569840f * static_cast<float>(j) + 0.61f) - 0.5f);
				if (edge && i % 2)
					x = std::copysign(w * 0.5f - kerb - 0.9f, x);
				else if (edge)
					y = std::copysign(d * 0.5f - kerb - 0.9f, y);
				b.stamps.push_back({ b.part, { x, y, 0.0f } });
			}
			const float k = kind ? 1.0f : 1.3f, tall = kind ? 1.0f : 0.7f;
			b.tint = { g.field.r * k, g.field.g * k, g.field.b * k, 0.95f, 0.0f, Plaster };
			++b.shape;
			const V3 c = { (g.x0 + g.x1) * 0.5f, (g.y0 + g.y1) * 0.5f, level };
			for (int i = 0; i < 5; ++i)
			{
				const float a = 1.2566371f * static_cast<float>(i) + 0.5f * static_cast<float>(kind);
				const V3 out = { std::cos(a), std::sin(a), 0.0f }, side = cross(kUp, out) * 0.34f;
				b.face({ c + out * 0.12f - side, c + out * 0.12f + side, c + out * 0.95f + kUp * tall });
				b.face({ c + out * 0.12f + side, c + out * 0.12f - side, c + out * 0.95f + kUp * tall });
			}
		}
		b.loose = was;
		b.use(g.field);
	}
	else
	{
		// Oil, mended places, a drain in the gutter, the cover of a shaft.
		b.tint = { g.field.r * 0.72f, g.field.g * 0.72f, g.field.b * 0.72f, 0.75f, 0.0f, Plaster };
		for (int i = 0; i < 5; ++i)
		{
			const float r = big * (0.025f + 0.013f * static_cast<float>(i % 3)), x = g.x0 + w * (0.14f + 0.72f * part(0.754878f * static_cast<float>(i) + 0.13f)), y = g.y0 + d * (0.14f + 0.72f * part(0.569840f * static_cast<float>(i) + 0.27f));
			Ring spot;
			for (int c = 0; c < 9; ++c)
			{
				const float a = 0.6981317f * static_cast<float>(c), q = r * (0.7f + 0.6f * part(0.618034f * static_cast<float>(c * 2 + i)));
				spot.push_back({ x + q * std::cos(a), y + q * std::sin(a), level + 0.04f });
			}
			++b.shape;
			b.face(spot);
		}
		b.tint = { 0.27f, 0.275f, 0.28f, 0.92f, 0.0f, Deck };
		stripe(b, g.x0 + w * 0.16f, g.x0 + w * 0.36f, g.y0 + d * 0.14f, g.y0 + d * 0.27f, level + 0.05f);
		stripe(b, g.x0 + w * 0.56f, g.x0 + w * 0.68f, g.y0 + d * 0.72f, g.y0 + d * 0.9f, level + 0.05f);
		b.tint = kIron;
		const float r = 1.7f, cx = g.x0 + w * 0.66f, cy = g.y0 + d * 0.24f;
		b.plate(around(cx, cy, r, 10), level, level + 0.14f);
		b.tint = kGrille;
		for (float at : { 0.3f, 0.7f })
		{
			const float x = g.x0 + w * at, y = g.y0 + kerb + 1.3f;
			b.plate(rect(x - 2.0f, x + 2.0f, y - 0.9f, y + 0.9f), level, level + 0.06f);
			repeat(b, { 0.72f, 0.0f, 0.0f }, 5);
			b.tint = kIron;
			b.plate(rect(x - 1.6f, x - 1.3f, y - 0.9f, y + 0.9f), level, level + 0.14f);
			b.use(kGrille);
		}
	}
	for (const Strip &p : g.paths)
	{
		const bool along = p.x1 - p.x0 > p.y1 - p.y0;
		b.tint = kKerb;
		b.plate(rect(p.x0, p.x1, p.y0, p.y1), level - 0.1f, 2.0f, 0.12f);
		b.tint = kPathSlab;
		const float in = 0.5f;
		stripe(b, p.x0 + (along ? 0.0f : in), p.x1 - (along ? 0.0f : in), p.y0 + (along ? in : 0.0f), p.y1 - (along ? in : 0.0f), 2.06f);
	}
	for (const Line &p : g.slanting)
	{
		b.tint = kKerb;
		b.plate(p, level - 0.1f, 2.0f, 0.12f);
		b.tint = kPathSlab;
		++b.shape;
		b.face(flat(grown(p, -0.5f), 2.06f));
	}
	if (g.ramp)
	{
		const float x = g.x0;
		b.tint = kPathSlab;
		b.slab({ { x - 13.5f, -0.3f }, { x + 0.2f, -0.3f }, { x + 0.2f, 1.6f }, { x - 13.5f, 0.12f } }, -11.7f, 11.9f);
		b.tint = kKerb;
		for (float y : { -12.4f, 11.6f })
			b.slab({ { x - 13.9f, -0.3f }, { x + 0.1f, -0.3f }, { x + 0.1f, 1.85f }, { x - 13.9f, 0.4f } }, y, y + 1.0f);
		b.tint = kDarkLine;
		b.tint.kind = Plaster;
		for (float k : { 0.3f, 0.5f, 0.7f }) // grooves for the wheels
		{
			const float a = x - 13.5f + 13.7f * k, z = 0.12f + 1.48f * k + 0.03f;
			++b.shape;
			b.face({ { a - 0.15f, -11.0f, z }, { a + 0.15f, -11.0f, z + 0.03f }, { a + 0.15f, 11.0f, z + 0.03f }, { a - 0.15f, 11.0f, z } });
		}
	}
}

// ---- Where people live ----

// A square block of ribbed concrete, four floors over a blank one, the same from every side.
void squareFlats(Builder &b)
{
	begin(b);
	b.gives(33.0f, 30.0f, 21.0f);
	b.gives(-33.0f, -28.0f, 19.0f);
	b.gives(-32.0f, 33.0f, 13.0f);
	const float r = 26.0f, top = 46.4f, roof = 43.9f;
	const Line plan = rect(-r, r, -r, r);
	const Tint ribs = { 0.71f, 0.695f, 0.65f, 0.85f, 0.0f, Wall }, smooth = { 0.64f, 0.625f, 0.585f, 0.85f, 0.0f, Concrete }, rose = { 0.56f, 0.505f, 0.495f, 0.85f, 0.0f, Concrete }, cap = { 0.46f, 0.475f, 0.48f, 0.88f, 0.0f, Concrete }, aluminium = { 0.50f, 0.52f, 0.54f, 0.5f, 0.1f, Plaster }, blue = { 0.24f, 0.29f, 0.37f, 0.10f };
	walled(b, plan, -0.3f, top, ribs, { 0.33f, 0.295f, 0.215f, 0.95f, 0.0f, Deck }, cap, top - roof, 1.4f);
	b.tint = cap;
	ledge(b, plan, 44.0f, 1.0f, 0.5f);
	b.tint = { 0.40f, 0.39f, 0.36f, 0.9f, 0.0f, Concrete };
	b.loft({ flat(grown(plan, 0.5f), -0.3f), flat(grown(plan, 0.5f), 1.3f), flat(plan, 1.6f) }, false, false);
	const std::vector<float> rows = { 40.0f, 31.3f, 22.7f, 14.1f };
	for (int i = 0; i < 4; ++i)
	{
		const WallSide s = sideOf(static_cast<Facing>(i), -r, r, -r, r);
		b.tint = smooth; // the frame of the floors
		repeat(b, kUp * 8.63f, 5);
		b.plaque(s.at(r, 9.4f), s.right, kUp, r * 2.0f, 0.7f, 0.35f);
		b.stamps.clear();
		for (float a : { 0.6f, 9.6f, 25.6f, 40.8f, 51.4f })
			b.stamps.push_back({ b.part, s.right * (a - 0.6f) });
		b.plaque(s.at(0.6f, 22.0f), s.right, kUp, 1.1f, 43.2f, 0.45f);
		b.tint = rose;
		Spots under;
		for (float z : rows)
			under.push_back({ 18.0f, z - 4.0f }), under.push_back({ 32.9f, z - 4.0f });
		put(b, s, under);
		b.plaque(s.at(18.0f, under[0].y), s.right, kUp, 7.8f, 2.4f, 0.3f);
		b.use(smooth);
		const uint32_t shut = 0x2849u << i, lamps = 0xb5d3u >> i;
		const Spots large = grid({ 18.0f, 32.9f }, rows), small = grid({ 5.0f, 46.4f }, rows);
		glaze(b, s, large, { 7.0f, 4.7f, 2, 0, aluminium, blue }, lamps, shut, { 0.66f, 0.68f, 0.70f, 0.9f });
		glaze(b, s, small, { 3.6f, 4.7f, 1, 0, aluminium, blue }, lamps * 5u, shut >> 1, { 0.66f, 0.68f, 0.70f, 0.9f });
		nailed(b, s, large, 7.0f, 4.7f, 0x92u >> (i & 1));
		nailed(b, s, small, 3.6f, 4.7f, 0x29u << (i & 1));
		aircons(b, s, i & 1 ? Spots{ { 23.8f, 30.0f }, { 38.8f, 21.4f }, { 12.2f, 12.8f } } : Spots{ { 38.8f, 38.8f }, { 12.2f, 21.4f }, { 23.8f, 12.8f }, { 42.8f, 12.8f } });
		gutter(b, s, 9.6f, 1.6f, 43.2f, 0.42f, { 0.42f, 0.42f, 0.41f, 0.6f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f });
		// Two doors and what lies between them, in white.
		b.tint = { 0.66f, 0.65f, 0.63f, 0.7f, 0.0f, Smooth };
		b.plaque(s.at(25.8f, 4.0f), s.right, kUp, 11.6f, 8.2f, 0.6f);
		glaze(b, s, { { 22.4f, 4.0f }, { 29.2f, 4.0f } }, { 3.3f, 6.9f, 0, 2, kBlackFrame, { 0.13f, 0.14f, 0.09f, 0.12f }, 0.0f });
		put(b, s, { { 22.4f, 4.0f }, { 29.2f, 4.0f } });
		b.tint = kBlackFrame;
		b.plaque(s.at(22.4f, 4.0f, 0.55f), s.right, kUp, { { -2.1f, -3.9f }, { 2.1f, -3.9f }, { 2.1f, 3.9f }, { -2.1f, 3.9f } }, 0.15f);
		b.tint = { 0.13f, 0.14f, 0.09f, 0.12f };
		sheet(b, s.at(22.4f, 4.2f, 0.74f), s.right, kUp, 3.2f, 6.4f);
		lit(b, s.at(22.4f, 4.2f, 0.75f), s.right, kUp, 3.0f, 6.0f);
		b.tint = kSteel;
		b.plaque(s.at(22.4f, 3.6f, 0.74f), s.right, kUp, 3.0f, 0.3f, 0.3f);
		b.use(cap);
		b.plaque(s.at(25.8f, 8.7f), s.right, kUp, 13.6f, 0.8f, 3.4f);
		b.plaque(s.at(25.8f, 0.35f), s.right, kUp, 13.0f, 0.7f, 3.0f);
	}
	washing(b, { 28.2f, 4.0f, 27.0f }, { 28.2f, 12.6f, 27.0f }, 4);
	washing(b, { -12.4f, 28.2f, 35.6f }, { -4.0f, 28.2f, 35.6f }, 4);
	b.tint = kScaffold;
	for (V3 p : { V3{ 26.0f, 4.0f, 27.0f }, V3{ 26.0f, 12.6f, 27.0f } })
		bar(b, p, { 28.4f, p.y, p.z }, 0.12f);
	for (V3 p : { V3{ -12.4f, 26.0f, 35.6f }, V3{ -4.0f, 26.0f, 35.6f } })
		bar(b, p, { p.x, 28.4f, p.z }, 0.12f);

	// The roof: mended felt, two vents, two lights under tents of planks, the television's rods.
	mended(b, { { 4.0f, 0.0f }, { -4.0f, -14.0f }, { 14.0f, 4.0f }, { -20.0f, -18.0f }, { 18.0f, -20.0f } }, roof, 8.0f, { 0.24f, 0.21f, 0.145f, 0.95f, 0.0f, Deck });
	mended(b, { { 19.0f, 19.0f }, { -5.0f, 9.0f }, { 5.0f, -9.0f } }, roof + 0.03f, 6.5f, { 0.47f, 0.43f, 0.33f, 0.95f, 0.0f, Deck });
	cooler(b, 8.2f, 13.2f, 12.2f, 17.0f, roof, 5.6f);
	cooler(b, -4.0f, 1.4f, -19.0f, -14.2f, roof, 5.6f);
	const Tint cream = { 0.67f, 0.60f, 0.45f, 0.8f, 0.0f, Smooth };
	b.use(cream);
	b.stamps = { { b.part }, { b.part, { 0.0f, -14.9f, 0.0f } } };
	b.plate(rect(-19.8f, -10.0f, 9.8f, 19.4f), roof, roof + 2.2f, 0.2f);
	b.block({ rectAt(-18.6f, -12.8f, 11.4f, 18.4f, roof + 2.1f), rectAt(-16.4f, -15.0f, 13.6f, 16.2f, roof + 4.4f) }, false, true);
	b.tint = { 0.20f, 0.15f, 0.10f, 0.85f, 0.0f, Wood };
	b.plaque({ -11.4f, 14.6f, roof + 2.2f }, kFore, kLeft, 2.2f, 9.0f, 0.5f);
	for (float y : { 11.8f, 14.8f, 17.6f })
		b.plaque({ -14.8f, y, roof + 2.2f }, kFore, kLeft, 10.4f, 0.6f, 0.9f);
	b.use(cream);
	rack(b, { 16.0f, -13.0f, roof }, 21.0f, 15.0f, kLeft);
	rack(b, { -2.0f, 17.0f, roof }, 16.5f, 15.0f, kLeft);

	teamBand(b, plan, 42.4f, 2.2f, 1.6f);
	dugIn(b, -r, r, -r, r, roof);
	flagOfTheirs(b, { -7.7f, -12.2f, 43.6f });
}

// A tenement of yellow and burnt bricks, a tower for the stairs at either end.
void brickFlats(Builder &b)
{
	begin(b);
	b.gives(46.0f, 24.0f, 22.0f);
	b.gives(-42.0f, -24.0f, 22.0f);
	b.gives(6.0f, -28.0f, 13.0f);
	const float x = 40.4f, y = 23.3f, top = 48.0f, roof = 41.6f;
	const Line plan = rect(-x, x, -y, y);
	const Tint yellow = { 0.50f, 0.42f, 0.245f, 0.92f, 0.0f, Brick, 0.34f, 0.30f, 0.21f }, burnt = { 0.46f, 0.29f, 0.155f, 0.92f, 0.0f, Brick, 0.33f, 0.28f, 0.2f }, dark = { 0.27f, 0.23f, 0.14f, 0.92f, 0.0f, Brick, 0.21f, 0.19f, 0.14f }, stone = { 0.55f, 0.48f, 0.31f, 0.88f, 0.0f, Concrete }, lintel = { 0.40f, 0.345f, 0.22f, 0.88f, 0.0f, Concrete };
	walled(b, plan, -0.3f, top, yellow, { 0.29f, 0.195f, 0.14f, 0.95f, 0.0f, Deck }, stone, top - roof, 1.8f);
	b.tint = dark;
	b.loft({ flat(grown(plan, 0.7f), -0.3f), flat(grown(plan, 0.7f), 2.6f), flat(plan, 3.0f) }, false, false);
	b.tint = lintel;
	ledge(b, plan, 33.2f, 0.9f, 0.45f);
	ledge(b, plan, 18.0f, 0.9f, 0.45f);
	b.tint = stone;
	ledge(b, plan, 45.6f, 1.1f, 0.7f);
	b.tint = yellow;
	for (int i = 0; i < 2; ++i) // bricks stood on end under the ledge
	{
		const WallSide s = sideOf(i ? Right : Left, -x, x, -y, y), e = sideOf(i ? Back : Front, -x, x, -y, y);
		repeat(b, s.right * 2.7f, 30);
		b.plaque(s.at(1.2f, 44.1f), s.right, kUp, 1.2f, 1.5f, 0.5f);
		repeat(b, e.right * 2.7f, 6);
		b.plaque(e.at(1.0f, 44.1f), e.right, kUp, 1.2f, 1.5f, 0.5f);
		repeat(b, e.right * 2.7f, 6);
		b.plaque(e.at(32.0f, 44.1f), e.right, kUp, 1.2f, 1.5f, 0.5f);
		b.use(yellow);
	}
	auto patches = [&](const WallSide &s, const Spots &at, Tint bricks, float size) {
		b.tint = bricks;
		put(b, s, at);
		static const Line rim = { { -4.6f, -1.2f }, { -2.2f, -1.2f }, { -2.2f, -2.0f }, { 1.4f, -2.0f }, { 1.4f, -1.2f }, { 3.6f, -1.2f }, { 3.6f, 0.4f }, { 5.0f, 0.4f }, { 5.0f, 1.3f }, { 0.6f, 1.3f }, { 0.6f, 2.0f }, { -3.2f, 2.0f }, { -3.2f, 0.4f }, { -4.6f, 0.4f } };
		Ring r;
		for (P2 p : rim)
			r.push_back(s.at(at[0].x + p.x * size, at[0].y + p.y * size, 0.07f));
		++b.shape;
		b.face(r);
		b.use(bricks);
	};
	const Tint sash = { 0.25f, 0.215f, 0.145f, 0.7f, 0.0f, Plaster }, pane = { 0.13f, 0.12f, 0.085f, 0.12f }, curtain = { 0.60f, 0.59f, 0.55f, 0.9f }, olive = { 0.42f, 0.39f, 0.29f, 0.9f };
	const std::vector<float> rows = { 39.0f, 25.4f, 11.4f };
	for (int i = 0; i < 2; ++i)
	{
		const WallSide s = sideOf(i ? Right : Left, -x, x, -y, y), e = sideOf(i ? Back : Front, -x, x, -y, y);
		patches(s, { { 28.0f, 32.2f }, { 58.0f, 12.0f }, { 16.0f, 20.0f }, { 69.0f, 31.0f }, { 45.0f, 19.0f } }, burnt, 1.6f);
		patches(s, { { 40.0f, 38.0f }, { 65.8f, 20.6f }, { 15.4f, 34.0f }, { 53.4f, 27.0f }, { 5.6f, 6.6f } }, dark, 1.15f);
		patches(e, { { 7.4f, 30.0f }, { 39.0f, 17.0f } }, burnt, 1.25f);
		patches(e, { { 39.4f, 38.0f }, { 7.0f, 9.0f } }, dark, 0.8f);
		const Spots at = { { 9.4f, rows[0] }, { 22.0f, rows[0] }, { 34.7f, rows[0] }, { 47.3f, rows[0] }, { 60.0f, rows[0] }, { 72.6f, rows[0] }, { 9.4f, rows[1] }, { 22.0f, rows[1] }, { 34.7f, rows[1] }, { 47.3f, rows[1] }, { 60.0f, rows[1] }, { 72.6f, rows[1] }, { 9.4f, rows[2] }, { 47.3f, rows[2] }, { 60.0f, rows[2] }, { 72.6f, rows[2] } };
		put(b, s, at);
		b.tint = lintel;
		b.plaque(s.at(at[0].x, at[0].y + 5.3f), s.right, kUp, 6.6f, 1.5f, 0.6f);
		b.plaque(s.at(at[0].x, at[0].y), s.right, kUp, 5.8f, 9.4f, 0.25f);
		b.use(lintel);
		WallSide in = s;
		in.from = s.at(0.0f, 0.0f, 0.2f);
		glaze(b, in, at, { 4.0f, 8.2f, 0, 1, sash, pane, 0.6f }, i ? 0xad36u : 0x5b6du, i ? 0x1232u : 0x2912u, curtain);
		put(b, in, at, i ? 0x4484u : 0x8248u);
		b.tint = olive;
		sheet(b, in.at(at[0].x, at[0].y + 1.0f, 0.39f), s.right, kUp, 3.8f, 6.0f);
		b.use(olive);
		aircons(b, in, i ? Spots{ { 34.7f, 20.0f }, { 60.0f, 33.6f }, { 72.6f, 6.0f } } : Spots{ { 22.0f, 33.6f }, { 47.3f, 6.0f }, { 60.0f, 20.0f } });
		nailed(b, in, at, 4.0f, 8.2f, i ? 0x2923u : 0x4252u);
		// The gate: red leaves, bolted and scratched.
		const Tint red = { 0.27f, 0.095f, 0.085f, 0.75f, 0.0f, Wood };
		b.tint = lintel;
		b.plaque(s.at(28.2f, 7.8f), s.right, kUp, 14.6f, 15.6f, 0.4f);
		b.tint = kGrille;
		b.plaque(s.at(28.2f, 7.3f), s.right, kUp, 12.4f, 14.6f, 0.45f);
		b.tint = red;
		repeat(b, s.right * 6.2f, 2);
		b.plaque(s.at(25.1f, 7.2f, 0.45f), s.right, kUp, 5.9f, 14.0f, 0.35f);
		b.tint = { 0.25f, 0.075f, 0.065f, 0.7f, 0.0f, Plaster };
		for (float z : { 2.0f, 7.4f, 12.8f })
			b.plaque(s.at(25.1f, z, 0.8f), s.right, kUp, 5.7f, 0.9f, 0.25f);
		b.tint = kSteel;
		b.plaque(s.at(27.4f, 6.4f, 0.8f), s.right, kUp, 0.35f, 2.2f, 0.5f);
		b.use(lintel);
		b.plaque(s.at(28.2f, 16.6f), s.right, kUp, 16.0f, 1.4f, 1.1f);
		gutter(b, s, 53.6f, 1.0f, 43.4f, 0.5f, kFanCase);
		gutter(b, s, 3.6f, 1.0f, 43.4f, 0.5f, kFanCase);

		// The stairs' tower.
		const float sx = i ? -1.0f : 1.0f, a0 = sx > 0.0f ? x - 0.3f : -44.6f, a1 = sx > 0.0f ? 44.5f : -x + 0.3f;
		const Line tower = rect(a0, a1, -8.5f, 8.5f);
		b.tint = yellow;
		b.loft({ flat(tower, -0.3f), flat(tower, 46.6f) }, false, true);
		b.tint = dark;
		b.loft({ flat(grown(tower, 0.6f), -0.3f), flat(grown(tower, 0.6f), 2.6f), flat(tower, 3.0f) }, false, false);
		b.tint = stone;
		b.plate(grown(tower, 0.7f), 46.3f, 47.5f, 0.2f);
		b.tint = lintel;
		ledge(b, tower, 18.0f, 0.9f, 0.45f);
		ledge(b, tower, 33.2f, 0.9f, 0.45f);
		WallSide t = sideOf(i ? Back : Front, a0, a1, -8.5f, 8.5f);
		const Spots stairs = grid({ 8.5f }, rows), slits = grid({ 7.3f, 39.3f }, { 37.6f, 24.2f, 10.0f });
		put(b, t, stairs);
		b.plaque(t.at(8.5f, rows[0] + 5.3f), t.right, kUp, 7.0f, 1.5f, 0.6f);
		b.plaque(t.at(8.5f, rows[0]), t.right, kUp, 6.0f, 9.4f, 0.25f);
		b.use(lintel);
		t.from = t.at(0.0f, 0.0f, 0.2f);
		glaze(b, t, stairs, { 4.2f, 8.2f, 0, 1, sash, pane, 0.6f }, 0x5u, 0x3u, curtain);
		patches(sideOf(i ? Back : Front, a0, a1, -8.5f, 8.5f), { { 8.0f, 18.6f } }, burnt, 0.9f);
		put(b, e, slits);
		b.tint = lintel;
		b.plaque(e.at(slits[0].x, slits[0].y + 2.3f), e.right, kUp, 7.2f, 1.1f, 0.5f);
		b.use(lintel);
		glaze(b, e, slits, { 5.2f, 2.8f, 1, 0, sash, pane, 0.5f }, 0x16u);
	}

	// The roof: felt gone red, a sooty hutch over the stairs and its shed, a painted patch inside the wall.
	mended(b, { { 20.0f, 12.0f }, { 2.0f, -14.0f }, { 28.0f, -8.0f }, { -26.0f, -14.0f } }, roof, 9.0f, { 0.23f, 0.15f, 0.115f, 0.95f, 0.0f, Deck });
	mended(b, { { 8.0f, 4.0f }, { 33.0f, 14.0f }, { -12.0f, -4.0f } }, roof + 0.03f, 7.5f, { 0.36f, 0.25f, 0.175f, 0.95f, 0.0f, Deck });
	const Tint mould = { 0.225f, 0.265f, 0.205f, 0.8f, 0.0f, Scrap, 0.14f, 0.16f, 0.13f };
	auto hutch = [&](float x0, float x1, float y0, float y1, float z) {
		b.tint = mould;
		b.box(x0, x1, y0, y1, roof, z);
		b.tint = { 0.25f, 0.29f, 0.23f, 0.85f, 0.0f, Deck };
		b.plate(rect(x0 - 0.9f, x1 + 0.9f, y0 - 0.9f, y1 + 0.9f), z, z + 0.8f, 0.15f);
	};
	hutch(-33.4f, -22.6f, -1.4f, 16.6f, 51.4f);
	hutch(-17.8f, -6.4f, 2.8f, 13.2f, 47.2f);
	const WallSide hut = sideOf(Front, -33.4f, -22.6f, -1.4f, 16.6f), end = sideOf(Left, -33.4f, -22.6f, -1.4f, 16.6f);
	glaze(b, hut, { { 3.0f, 49.0f }, { 15.6f, 49.0f } }, { 1.6f, 3.6f, 0, 0, kBlackFrame, kPane, 0.3f });
	b.tint = { 0.14f, 0.18f, 0.26f, 0.7f, 0.0f, Wood };
	b.plaque(end.at(5.4f, 45.8f), end.right, kUp, 4.6f, 8.2f, 0.5f);
	b.tint = { 0.36f, 0.09f, 0.075f, 0.9f, 0.0f, Plaster };
	b.plaque({ 16.0f, -y + 1.85f, 45.0f }, kAft, kUp, 14.0f, 4.4f, 0.12f);
	rack(b, { 33.0f, 16.0f, roof }, 14.0f, 13.0f, kFore);
	rack(b, { 8.0f, -13.0f, roof }, 11.0f, 11.0f, kFore);
	fans(b, { 4.0f, 12.0f, roof }, kFore, 2, 4.4f, 3.6f);

	teamBand(b, plan, 45.0f, 2.2f, 2.2f);
	dugIn(b, -45.0f, 45.0f, -y, y, roof, 7.0f);
	static const char *const cloth[3] = { "HOUSECOLOR04", "HOUSECOLOR02", "HOUSECOLOR03" };
	flagOn(b, { -24.4f, 17.5f, 41.1f }, kAft, "POLE", cloth);
}

// Long flats with galleries on both sides, a tower of balconies at the back end, a water house on the roof.
void galleries(Builder &b, int nth)
{
	const float x0 = -43.5f, x1 = 48.0f, y = 26.8f, deep = 4.6f, top = 55.4f, roof = 50.4f;
	const Line plan = rect(x0, x1, -y, y);
	const Tint cast = { 0.52f, 0.49f, 0.455f, 0.9f, 0.0f, Concrete }, end = { 0.58f, 0.555f, 0.52f, 0.9f, 0.0f, Plaster }, shade = { 0.25f, 0.245f, 0.24f, 0.9f, 0.0f, Plaster }, glass = { 0.30f, 0.40f, 0.44f, 0.12f }, tin = { 0.42f, 0.44f, 0.45f, 0.5f, 0.1f, Plaster };
	const float floors[5] = { -0.3f, 10.6f, 24.2f, 37.8f, 49.8f }, tops[5] = { 3.8f, 16.6f, 30.2f, 43.8f, 50.3f };
	b.tint = shade;
	b.loft({ rectAt(x0 + 2.0f, x1 - 2.0f, -y + deep, y - deep, 0.0f), rectAt(x0 + 2.0f, x1 - 2.0f, -y + deep, y - deep, 50.2f) }, false, false);
	b.tint = end;
	b.box(x1 - 2.4f, x1, -y, y, -0.3f, 50.3f);
	b.box(x0, x0 + 2.4f, -y, y, -0.3f, 50.3f);
	b.tint = cast;
	for (int side = 0; side < 2; ++side)
	{
		const float in = side ? -y + 0.1f : y - deep - 0.4f, out = side ? -y + deep + 0.4f : y - 0.1f;
		for (int i = 0; i < 5; ++i)
		{
			if (i == 2 || i == 3)
				continue;
			b.use(cast);
			if (i == 1)
				b.stamps = { { b.part }, { b.part, { 0.0f, 0.0f, 13.6f } }, { b.part, { 0.0f, 0.0f, 27.2f } } };
			b.box(x0 + 2.2f, x1 - 2.2f, in, out, floors[i], tops[i]);
		}
		b.use(cast);
	}
	walled(b, plan, 50.0f, top, cast, { 0.42f, 0.36f, 0.27f, 0.95f, 0.0f, Deck }, { 0.50f, 0.48f, 0.45f, 0.9f, 0.0f, Concrete }, top - roof, 1.8f);
	for (int side = 0; side < 2; ++side)
	{
		const WallSide s = sideOf(side ? Right : Left, x0, x1, -y, y);
		WallSide d = s;
		d.from = s.at(0.0f, 0.0f, -deep);
		const Stiff stiff(b);
		// The pillars, and the white wall where the stairs go up.
		b.tint = cast;
		b.stamps.clear();
		for (float a : { 1.2f, 16.6f, 68.0f, 90.2f })
			b.stamps.push_back({ b.part, b.turnedTo(s.right * (a - 1.2f)) });
		b.plaque(d.at(1.2f, 25.0f, -0.4f), s.right, kUp, 1.8f, 50.6f, deep + 0.6f);
		b.use(cast);
		b.tint = { 0.66f, 0.675f, 0.67f, 0.7f, 0.0f, Smooth };
		b.plaque(d.at(43.2f, 25.2f, -0.4f), s.right, kUp, 4.6f, 50.3f, deep + 0.8f);
		const std::vector<float> rows = { 46.6f, 33.6f, 20.0f, 7.0f };
		b.tint = { 0.40f, 0.43f, 0.44f, 0.5f, 0.0f, Smooth };
		put(b, s, grid({ 43.2f }, rows));
		b.louvre(s.at(43.2f, 46.6f, 0.4f), s.right, kUp, 2.6f, 5.0f, 4, 0.12f);
		b.use(cast);
		// Doors and windows behind.
		glaze(b, d, grid({ 6.4f, 23.4f, 52.6f, 74.2f }, rows), { 6.2f, 6.6f, 1, 0, tin, kPane, 0.0f }, side ? 0x6b53u : 0xb2dau, side ? 0x1208u : 0x4105u, { 0.60f, 0.57f, 0.52f, 0.9f });
		glaze(b, d, grid({ 34.0f, 61.6f, 83.2f }, rows), { 5.6f, 5.0f, 1, 0, tin, kLilacPane, 0.0f }, side ? 0x2dau : 0xa6du, 0x124u, { 0.55f, 0.52f, 0.47f, 0.9f });
		// Galleries that were closed with windows; the others have rails of glass.
		WallSide f = s;
		f.from = s.at(0.0f, 0.0f, -0.7f);
		const Spots bays = grid({ 9.0f, 29.4f, 56.6f, 79.0f }, rows);
		const uint32_t shut = (side ? 0x0052u : 0x2412u) ^ (static_cast<uint32_t>(nth) * 0x4008u);
		const float wide[4] = { 13.4f, 22.4f, 20.6f, 20.2f };
		for (int k = 0; k < 4; ++k)
		{
			Spots closed, rail;
			for (int r = 0; r < 4; ++r)
				((shut >> (r * 4 + k)) & 1u ? closed : rail).push_back(bays[static_cast<size_t>(r * 4 + k)]);
			if (!closed.empty())
				glaze(b, f, closed, { wide[k], 6.0f, k == 0 ? 3 : 5, 1, kBlackFrame, k & 1 ? kPane : glass, 0.0f }, 0x5u, k & 1 ? 0x2u : 0x1u, { 0.56f, 0.55f, 0.52f, 0.9f });
			if (rail.empty())
				continue;
			put(b, f, rail);
			b.tint = glass;
			b.plaque(f.at(rail[0].x, rail[0].y - 2.7f), s.right, kUp, wide[k], 2.0f, 0.2f);
			b.tint = tin;
			b.plaque(f.at(rail[0].x, rail[0].y - 1.6f, -0.1f), s.right, kUp, wide[k] + 0.4f, 0.35f, 0.45f);
			b.plaque(f.at(rail[0].x, rail[0].y - 2.7f, 0.1f), s.right, kUp, 0.35f, 2.2f, 0.25f);
			b.use(cast);
			nailed(b, s, rail, wide[k] * 0.8f, 6.4f, k & 1 ? 0x4u : 0x1u);
		}
		for (int k = 0; k < 3; ++k)
			washing(b, s.at(k == 0 ? 47.0f : k == 1 ? 21.0f : 71.0f, k == 0 ? 36.6f : k == 1 ? 23.0f : 23.4f, -1.6f), s.at(k == 0 ? 57.0f : k == 1 ? 31.0f : 80.0f, k == 0 ? 36.6f : k == 1 ? 23.0f : 23.4f, -1.6f), 5);
		aircons(b, s, side ? Spots{ { 12.4f, 28.0f }, { 36.6f, 41.4f }, { 73.0f, 14.4f }, { 62.0f, 28.0f }, { 84.0f, 41.6f } } : Spots{ { 24.0f, 14.4f }, { 50.0f, 28.0f }, { 79.4f, 28.2f }, { 60.4f, 41.4f }, { 9.0f, 41.6f } });
		gutter(b, s, 68.0f, 0.4f, 51.0f, 0.4f, { 0.38f, 0.36f, 0.33f, 0.7f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f });
	}
	// The ends: small windows near the corners.
	const Stiff stiff(b);
	for (Facing f : { Front, Back })
	{
		const WallSide s = sideOf(f, x0, x1, -y, y);
		const Spots at = grid({ 5.6f, 48.0f }, { 46.8f, 33.6f, 20.4f, 7.8f });
		glaze(b, s, at, { 5.4f, 3.8f, 1, 0, { 0.27f, 0.28f, 0.28f, 0.6f, 0.0f, Plaster }, { 0.22f, 0.32f, 0.38f, 0.1f }, 0.5f }, f == Front ? 0x5au : 0xa6u, 0x91u, { 0.55f, 0.45f, 0.28f, 0.9f });
		nailed(b, s, at, 5.4f, 3.8f, 0x24u);
		aircons(b, s, { { 11.6f, 33.0f }, { 41.8f, 45.8f }, { 41.8f, 19.8f } });
		b.tint = cast;
		repeat(b, kUp * 13.6f, 4);
		b.plaque(s.at(y, 13.6f), s.right, kUp, y * 2.0f, 0.5f, 0.22f);
		b.use(cast);
		if (f == Front)
		{
			gutter(b, s, 26.8f, 0.4f, 51.0f, 0.4f);
			bareBricks(b, s, { { 20.0f, 9.0f }, { 33.6f, 38.6f } });
		}
	}
	// Balconies one over the other at the back.
	for (float py : { -9.0f, 9.0f })
	{
		b.tint = cast;
		b.box(x0 - 4.6f, x0 + 0.2f, py - 0.6f, py + 0.6f, 0.0f, 52.4f);
	}
	repeat(b, kUp * 13.6f, 4);
	tray(b, rect(x0 - 5.0f, x0 + 0.2f, -9.8f, 9.8f), 0.6f, 5.4f, cast, kDirtyConcrete, 0.7f);
	b.use(cast);
	b.plate(rect(x0 - 5.0f, x0 + 0.2f, -9.8f, 9.8f), 52.2f, 53.6f, 0.2f);
	const WallSide rear = sideOf(Back, x0, x1, -y, y);
	glaze(b, rear, grid({ y - 4.2f, y + 4.2f }, { 48.6f, 35.0f, 21.4f, 8.0f }), { 7.0f, 7.2f, 1, 0, tin, kPane, 0.0f }, 0x6bu, 0x82u);
	washing(b, { x0 - 3.6f, -7.6f, 37.8f }, { x0 - 3.6f, 1.6f, 37.8f }, 4);
	washing(b, { x0 - 3.6f, -1.0f, 24.2f }, { x0 - 3.6f, 7.6f, 24.2f }, 4);

	// The roof: stained felt; the white house of the water tank on its dark foot.
	mended(b, { { 30.0f, 12.0f }, { -32.0f, -14.0f }, { 20.0f, -16.0f }, { -28.0f, 10.0f } }, roof, 10.0f, { 0.44f, 0.32f, 0.205f, 0.95f, 0.0f, Deck });
	mended(b, { { 36.0f, -8.0f }, { 8.0f, 12.0f }, { -20.0f, 2.0f } }, roof + 0.03f, 8.0f, { 0.33f, 0.31f, 0.26f, 0.95f, 0.0f, Deck });
	const float px = -9.0f, py = -4.4f;
	b.tint = { 0.20f, 0.205f, 0.23f, 0.85f, 0.0f, Concrete };
	b.box(px - 3.6f, px + 3.6f, py - 6.0f, py + 6.0f, roof - 0.1f, 55.0f);
	const Tint white = { 0.60f, 0.615f, 0.62f, 0.75f, 0.0f, Concrete };
	b.tint = white;
	b.box(px - 4.4f, px + 4.4f, py - 7.0f, py + 7.0f, 54.8f, 61.6f);
	b.tint = { 0.50f, 0.515f, 0.52f, 0.8f, 0.0f, Concrete };
	b.plate(rect(px - 5.1f, px + 5.1f, py - 7.7f, py + 7.7f), 61.5f, 62.4f, 0.15f);
	for (int i = 0; i < 4; ++i)
	{
		const WallSide s = sideOf(static_cast<Facing>(i), px - 4.4f, px + 4.4f, py - 7.0f, py + 7.0f);
		glaze(b, s, i & 1 ? Spots{ { 4.4f, 58.6f } } : Spots{ { 4.0f, 58.6f }, { 10.0f, 58.6f } }, { 1.7f, 2.8f, 0, 0, kBlackFrame, kPane, 0.3f }, 0x1u);
	}
	ladder(b, { px + 5.0f, py + 4.6f, roof }, { px + 5.0f, py + 4.6f, 62.6f }, kLeft, 2.0f);
	fans(b, { 24.0f, 4.0f, roof }, kLeft, 3, 3.8f, 3.4f);
	tank(b, 36.0f, 16.0f, roof, 3.0f, 5.6f, 1.6f, { 0.34f, 0.42f, 0.47f, 0.5f, 0.0f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f });
}
void longFlats(Builder &b)
{
	begin(b);
	b.gives(54.0f, 28.0f, 24.0f);
	b.gives(-50.0f, -26.0f, 23.0f);
	b.gives(2.0f, 32.0f, 14.0f);
	galleries(b, 0);
	rack(b, { -31.0f, 16.0f, 50.4f }, 12.0f, 12.0f, kFore);
	const Line plan = rect(-43.5f, 48.0f, -26.8f, 26.8f);
	teamBand(b, plan, 52.2f, 2.3f, 2.4f);
	dugIn(b, -48.4f, 48.0f, -26.8f, 26.8f, 50.4f, 5.0f);
	flagOfTheirs(b, { 29.9f, 0.0f, 52.4f });
}
// Two of them, end to end, a covered way over the gap between the roofs.
void twinFlats(Builder &b)
{
	begin(b);
	b.gives(108.0f, 22.0f, 26.0f);
	b.gives(-104.0f, -26.0f, 26.0f);
	b.gives(30.0f, -34.0f, 18.0f);
	b.gives(-34.0f, 30.0f, 18.0f);
	const V3 one = { -53.6f, -0.9f, 0.0f }, two = { 59.0f, -3.0f, 0.0f };
	b.aim(one, 0.0f, 0.0f);
	galleries(b, 0);
	b.on("BODY2");
	b.aim(two, 0.0f, 180.0f);
	galleries(b, 1);
	b.on("BODY");
	const float y0 = -4.4f, y1 = 6.8f, m = (y0 + y1) * 0.5f, z = 49.9f;
	b.tint = { 0.24f, 0.34f, 0.52f, 0.75f, 0.0f, Concrete };
	b.box(-15.4f, 20.8f, y0, y1, z, 54.4f);
	const Tint boards = { 0.53f, 0.545f, 0.55f, 0.75f, 0.0f, Wall };
	b.tint = boards;
	b.beam({ { y0 - 0.2f, 54.3f }, { y1 + 0.2f, 54.3f }, { y1 + 0.2f, 57.8f }, { m, 60.4f }, { y0 - 0.2f, 57.8f } }, -15.6f, 21.0f);
	b.tint = { 0.19f, 0.20f, 0.235f, 0.7f, 0.0f, Boards };
	for (float s : { -1.0f, 1.0f })
	{
		const float e = s * (y1 - m + 1.4f);
		b.block({ { { -17.0f, m, 60.4f }, { 22.4f, m, 60.4f }, { 22.4f, m, 61.2f }, { -17.0f, m, 61.2f } }, { { -17.0f, m + e, 57.3f }, { 22.4f, m + e, 57.3f }, { 22.4f, m + e, 58.0f }, { -17.0f, m + e, 58.0f } } });
	}
	b.tint = { 0.30f, 0.31f, 0.34f, 0.6f, 0.2f, Smooth };
	b.beam({ { m - 0.7f, 61.0f }, { m + 0.7f, 61.0f }, { m, 61.7f } }, -17.0f, 22.4f);
	for (Facing f : { Left, Right })
	{
		const WallSide s = sideOf(f, -15.6f, 21.0f, y0 - 0.2f, y1 + 0.2f);
		glaze(b, s, grid({ 8.0f, 18.3f, 28.6f }, { 56.3f }), { 5.4f, 2.0f, 2, 0, kGreyCase, kPane, 0.3f }, 0x5u);
	}
	for (Facing f : { Front, Back })
	{
		const WallSide s = sideOf(f, -15.6f, 21.0f, y0 - 0.2f, y1 + 0.2f);
		b.tint = { 0.24f, 0.15f, 0.09f, 0.8f, 0.0f, Wood };
		b.plaque(s.at(s.width * 0.5f, 54.4f), s.right, kUp, 4.6f, 8.0f, 0.4f);
		b.tint = kTrim;
		b.plaque(s.at(s.width * 0.5f, 58.9f), s.right, kUp, 5.6f, 0.7f, 0.7f);
	}
	b.tint = kIron; // struts under the way, over the gap
	for (float py : { y0 + 0.6f, y1 - 0.6f })
	{
		bar(b, { -5.9f, py, 44.0f }, { 2.6f, py, 50.1f }, 0.4f);
		bar(b, { 11.4f, py, 44.0f }, { 2.6f, py, 50.1f }, 0.4f);
	}
	for (int i = 0; i < 2; ++i)
	{
		const V3 at = i ? two : one;
		const float x0 = i ? at.x - 48.0f : at.x - 43.5f, x1 = i ? at.x + 43.5f : at.x + 48.0f;
		teamBelt(b, rect(x0, x1, at.y - 26.8f, at.y + 26.8f), 48.7f, 2.3f);
		const float mid = (x0 + x1) * 0.5f;
		sandbags(b, { x1 - 5.0f, at.y - 14.0f, 50.4f }, { x1 - 5.0f, at.y + 2.0f, 50.4f }, 2);
		sandbags(b, { x0 + 5.0f, at.y + 14.0f, 50.4f }, { x0 + 5.0f, at.y - 2.0f, 50.4f }, 2);
		sandbags(b, { mid + 26.0f, at.y + 21.8f, 50.4f }, { mid + 10.0f, at.y + 21.8f, 50.4f }, 2);
		sandbags(b, { mid - 26.0f, at.y - 21.8f, 50.4f }, { mid - 10.0f, at.y - 21.8f, 50.4f }, 2);
		for (const V3 &p : { V3{ x1 + 3.0f, at.y - 18.0f, 0.0f }, V3{ x0 - 3.0f, at.y + 8.0f, 0.0f } })
			sandbags(b, p, p + kLeft * 14.0f, 2);
	}
	static const char *const cloth[3] = { "HOUSECOLOR05", "HOUSECOLOR06", "HOUSECOLOR07" };
	flagOn(b, { -0.5f, 1.1f, 58.9f }, kLeft, "POLE01", cloth);
}

// An old house of two floors, its plaster falling off the bricks, green shutters, a green roof.
void oldHouse(Builder &b)
{
	begin(b);
	b.gives(22.0f, 13.0f, 12.0f);
	b.gives(-13.0f, -12.0f, 11.0f);
	const float x0 = -11.9f, x1 = 20.4f, y = 12.6f, top = 34.6f, roof = 30.9f;
	const Line plan = rect(x0, x1, -y, y);
	const Tint plaster = { 0.55f, 0.525f, 0.485f, 0.92f, 0.0f, Plaster, 0.40f, 0.265f, 0.19f, 1.15f }, cream = { 0.60f, 0.54f, 0.43f, 0.92f, 0.0f, Plaster, 0.42f, 0.28f, 0.18f, 1.0f }, brown = { 0.35f, 0.27f, 0.225f, 0.92f, 0.0f, Plaster, 0.42f, 0.36f, 0.32f, 1.0f }, damp = { 0.40f, 0.405f, 0.41f, 0.92f, 0.0f, Concrete }, stone = { 0.63f, 0.625f, 0.60f, 0.85f, 0.0f, Concrete }, teal = { 0.075f, 0.20f, 0.185f, 0.7f, 0.0f, Plaster }, blue = { 0.115f, 0.17f, 0.215f, 0.7f, 0.0f, Plaster }, door = { 0.05f, 0.26f, 0.235f, 0.6f, 0.0f, Plaster };
	walled(b, plan, -0.3f, top, plaster, { 0.145f, 0.215f, 0.155f, 0.9f, 0.0f, Deck }, { 0.56f, 0.55f, 0.52f, 0.9f, 0.0f, Concrete }, top - roof, 1.3f);
	const WallSide front = sideOf(Front, x0, x1, -y, y), back = sideOf(Back, x0, x1, -y, y);
	b.tint = cream;
	b.plaque(front.at(y, 16.6f), front.right, kUp, y * 2.0f, 33.8f, 0.12f);
	b.tint = brown;
	b.plaque(back.at(y, 16.6f), back.right, kUp, y * 2.0f, 33.8f, 0.12f);
	b.tint = damp;
	b.loft({ flat(grown(plan, 0.55f), -0.3f), flat(grown(plan, 0.5f), 2.0f), flat(grown(plan, 0.1f), 2.4f) }, false, false);
	b.plaque(back.at(y, 4.4f, 0.1f), back.right, kUp, y * 2.0f, 6.4f, 0.15f);
	b.tint = stone;
	ledge(b, grown(plan, 0.1f), 32.6f, 0.9f, 0.7f);
	auto surround = [&](const WallSide &s, const Spots &at, float w, float h) {
		put(b, s, at);
		b.tint = stone;
		const V3 o = s.at(at[0].x, at[0].y);
		b.plaque(o, s.right, kUp, w + 1.5f, h + 1.3f, 0.3f);
		b.plaque(o + kUp * (h * 0.5f + 0.7f), s.right, kUp, w + 2.1f, 0.6f, 0.7f);
		b.plaque(o - kUp * (h * 0.5f + 0.6f), s.right, kUp, w + 2.3f, 0.55f, 0.95f);
		b.use(stone);
	};
	for (int i = 0; i < 2; ++i)
	{
		const WallSide s = sideOf(i ? Right : Left, x0, x1, -y, y);
		WallSide f = s;
		f.from = s.at(0.0f, 0.0f, 0.3f);
		const Spots up = { { 5.9f, 25.4f }, { 16.4f, 25.4f }, { 27.3f, 25.4f } }, down = { { 5.4f, 10.2f }, { 27.0f, 10.2f } };
		surround(s, up, 3.8f, 7.8f);
		surround(s, down, 4.4f, 7.6f);
		glaze(b, f, up, { 3.4f, 7.6f, 1, 0, kGreenFrame, kPane, 0.0f }, i ? 0x4u : 0x1u);
		shutters(b, f, { up[1], up[2] }, 3.8f, 7.7f, false, teal);
		shutters(b, f, { up[0] }, 3.8f, 7.7f, true, teal);
		glaze(b, f, down, { 4.0f, 7.2f, 2, 1, kWhiteFrame, kPane, 0.0f }, i ? 0x2u : 0x1u, 0x2u);
		shutters(b, f, down, 4.4f, 7.4f, true, { 0.065f, 0.095f, 0.085f, 0.7f, 0.0f, Plaster });
		put(b, f, down);
		b.tint = kScaffold;
		for (float k : { -1.4f, 0.0f, 1.4f }) // bars
			bar(b, f.at(down[0].x + k, 6.2f, 0.55f), f.at(down[0].x + k, 14.0f, 0.55f), 0.13f);
		b.use(stone);
		b.plaque(s.at(16.5f, 6.4f), s.right, kUp, 6.4f, 13.2f, 0.45f);
		b.plaque(s.at(16.5f, 13.4f), s.right, kUp, 7.2f, 0.8f, 0.95f);
		b.plaque(s.at(16.5f, 0.4f), s.right, kUp, 7.0f, 0.9f, 1.8f);
		b.tint = door;
		b.plaque(s.at(16.5f, 6.2f, 0.4f), s.right, kUp, 4.4f, 11.2f, 0.25f);
		b.stamps = { { b.part }, { b.part, s.right * 2.0f } };
		for (float z : { 3.4f, 8.6f })
			b.plaque(s.at(15.5f, z, 0.65f), s.right, kUp, 1.5f, z > 5.0f ? 4.8f : 3.6f, 0.15f, 0.06f);
		b.use(kBronze);
		b.plaque(s.at(18.0f, 6.2f, 0.65f), s.right, kUp, 0.4f, 0.8f, 0.3f);
		b.tint = kTrim;
		lantern(b, s.at(21.0f, 14.6f, 1.2f), 0.55f);
		gutter(b, s, 11.4f, 15.0f, 32.2f, 0.36f, { 0.24f, 0.20f, 0.17f, 0.6f, 0.2f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f });
		b.tint = kIron;
		bar(b, s.at(20.6f, 18.6f, 0.2f), s.at(22.0f, 15.8f, 0.5f), 0.14f);
		nailed(b, f, { up[0], down[0], down[1] }, 4.0f, 7.4f, 0x5u >> i);
		aircons(b, s, i ? Spots{ { 21.8f, 20.6f } } : Spots{ { 21.6f, 23.0f }, { 9.6f, 6.0f } });
	}
	{
		// The front: grey blinds above, blue shutters below, a line of washing from wall to wall.
		WallSide f = front;
		f.from = front.at(0.0f, 0.0f, 0.12f);
		const Spots up = { { 6.6f, 25.2f }, { 18.8f, 25.2f } }, down = { { 6.8f, 11.0f }, { 18.8f, 9.6f } };
		glaze(b, f, up, { 4.4f, 6.4f, 0, 1, { 0.24f, 0.25f, 0.24f, 0.7f, 0.0f, Plaster }, kPane, 0.6f }, 0x1u, 0x3u, { 0.36f, 0.37f, 0.35f, 0.9f });
		glaze(b, f, down, { 4.2f, 6.6f, 1, 1, kWhiteFrame, { 0.26f, 0.30f, 0.32f, 0.12f }, 0.7f }, 0x3u);
		shutters(b, f, down, 4.2f, 7.0f, true, blue);
		nailed(b, f, up, 4.4f, 6.4f, 0x2u);
		washing(b, { x1 + 1.9f, -8.6f, 20.2f }, { x1 + 1.9f, 8.8f, 19.6f }, 8);
		b.tint = kIron;
		bar(b, { x1, -8.6f, 20.2f }, { x1 + 2.0f, -8.6f, 20.2f }, 0.12f);
		bar(b, { x1, 8.8f, 19.6f }, { x1 + 2.0f, 8.8f, 19.6f }, 0.12f);
		WallSide r = back;
		r.from = back.at(0.0f, 0.0f, 0.12f);
		const Spots all = { { 6.4f, 25.6f }, { 18.8f, 24.6f }, { 6.6f, 11.4f }, { 18.8f, 10.8f } };
		surround(r, all, 3.8f, 6.8f);
		shutters(b, r, all, 3.8f, 6.8f, false, teal);
		aircons(b, r, { { 12.6f, 18.4f } });
		saucer(b, back.at(23.0f, 28.0f, 1.2f), { -1.0f, 0.5f, 0.0f }, 1.7f);
	}
	// The roof: mossy felt, a stone stack, a rusty vent, the rods.
	mended(b, { { 2.0f, 5.0f }, { 10.0f, -6.0f }, { -5.0f, 6.0f } }, roof, 5.0f, { 0.19f, 0.27f, 0.20f, 0.9f, 0.0f, Deck });
	b.tint = stone;
	b.box(12.6f, 17.8f, 1.9f, 5.3f, roof, 36.4f, 0.2f);
	b.tint = kBore;
	b.plaque({ 15.2f, 3.6f, 36.4f }, kFore, kLeft, 3.4f, 1.8f, 0.05f);
	const Tint rusty = { 0.31f, 0.14f, 0.09f, 0.75f, 0.0f, Plaster };
	b.tint = rusty;
	b.box(-8.4f, -3.6f, -7.0f, -3.2f, roof, 34.6f, 0.15f);
	b.louvre({ -6.0f, -5.1f, 34.6f }, kFore, kLeft, 4.0f, 3.2f, 5, 0.2f);
	rack(b, { -2.0f, 2.4f, roof }, 7.6f, 8.0f, kFore);

	teamBand(b, plan, 31.4f, 1.9f, 1.3f);
	dugIn(b, x0, x1, -y, y, roof, 2.6f);
	flagOfTheirs(b, { 5.4f, 0.0f, 30.6f });
}

// ---- Shops and pleasures, covered in signs ----

const Tint kSootBlack = { 0.075f, 0.07f, 0.075f, 0.6f, 0.0f, Plaster }, kSignYellow = { 0.74f, 0.60f, 0.07f, 0.6f, 0.0f, Plaster }, kSignRed = { 0.58f, 0.05f, 0.045f, 0.6f, 0.0f, Plaster }, kSignWhite = { 0.74f, 0.72f, 0.66f, 0.6f, 0.0f, Plaster }, kSignBlue = { 0.09f, 0.10f, 0.48f, 0.6f, 0.0f, Plaster }, kSignGreen = { 0.07f, 0.46f, 0.12f, 0.6f, 0.0f, Plaster },
	kSignOrange = { 0.70f, 0.27f, 0.05f, 0.6f, 0.0f, Plaster }, kRibbed = { 0.33f, 0.335f, 0.35f, 0.6f, 0.2f, Scrap, 0.27f, 0.24f, 0.22f };

// A hoarding that stands on a roof's edge: the board, its bare back, two struts down to the roof behind it.
void hoarding(Builder &b, V3 at, V3 right, const Board &s, float roof, float reach, Tint strut = kWhiteTin)
{
	board(b, at, right, kUp, s);
	b.tint = kRibbed;
	b.plaque(at, right * -1.0f, kUp, s.w, s.h, 0.3f);
	const V3 in = unit(cross(right, kUp)) * -1.0f;
	b.tint = kScaffold;
	for (float z : { -0.3f, 0.0f, 0.3f })
		b.plaque(at + in * 0.3f + kUp * (s.h * z), right * -1.0f, kUp, s.w, 0.5f, 0.4f);
	b.tint = strut;
	for (float k : { -0.36f, 0.36f })
	{
		bar(b, at + right * (s.w * k) + in * 0.3f + kUp * (s.h * 0.32f), V3{ at.x, at.y, roof } + right * (s.w * k) + in * reach, 0.42f);
		bar(b, at + right * (s.w * k) + in * 0.4f + kUp * (s.h * 0.4f), V3{ at.x, at.y, roof } + right * (s.w * k) + in * 0.4f, 0.32f);
	}
}
// Piers of blocks up a house's corners.
void quoins(Builder &b, float x0, float x1, float y0, float y1, float z1, float w, Tint stone, float course = 5.8f)
{
	const int n = std::max(static_cast<int>(z1 / course), 1);
	const float h = z1 / static_cast<float>(n);
	for (float x : { x0, x1 })
		for (float y : { y0, y1 })
		{
			const float ax = x > (x0 + x1) * 0.5f ? x - w + 0.5f : x - 0.5f, ay = y > (y0 + y1) * 0.5f ? y - w + 0.5f : y - 0.5f;
			b.use({ stone.r * 0.6f, stone.g * 0.6f, stone.b * 0.6f, 0.9f, 0.0f, Plaster });
			b.box(ax + 0.2f, ax + w - 0.2f, ay + 0.2f, ay + w - 0.2f, -0.3f, z1);
			b.tint = stone;
			repeat(b, kUp * h, n);
			b.box(ax, ax + w, ay, ay + w, 0.2f, h - 0.15f, 0.25f);
			b.use(stone);
		}
}

// Five floors of eating houses: rosy bricks, a board over every window, a crown of four great lit signs.
void grillHouse(Builder &b)
{
	begin(b);
	b.gives(20.0f, 17.0f, 15.0f);
	b.gives(-20.0f, -16.0f, 15.0f);
	const float x = 15.8f, y = 14.5f, roof = 51.0f;
	const Line plan = rect(-x, x, -y, y), crown = grown(plan, 0.8f);
	const Tint bricks = { 0.41f, 0.30f, 0.305f, 0.9f, 0.0f, Brick, 0.47f, 0.41f, 0.40f }, ledgeStone = { 0.56f, 0.50f, 0.49f, 0.85f, 0.0f, Concrete }, white = { 0.69f, 0.68f, 0.65f, 0.7f, 0.0f, Plaster }, cream = { 0.76f, 0.75f, 0.64f, 0.6f, 0.0f, Plaster }, tan = { 0.62f, 0.45f, 0.22f, 0.7f, 0.0f, Plaster };
	const Tint red = { 0.66f, 0.05f, 0.04f, 0.6f }, orange = { 0.74f, 0.31f, 0.06f, 0.6f }, green = { 0.10f, 0.72f, 0.09f, 0.6f }, blue = { 0.07f, 0.13f, 0.52f, 0.6f }, yellow = { 0.82f, 0.74f, 0.08f, 0.6f }, wine = { 0.36f, 0.05f, 0.09f, 0.7f, 0.0f, Plaster };
	b.tint = bricks;
	b.loft({ flat(plan, -0.3f), flat(plan, 39.4f) }, false, false);
	b.tint = ledgeStone;
	b.loft({ flat(grown(plan, 0.5f), -0.3f), flat(grown(plan, 0.5f), 0.9f), flat(plan, 1.1f) }, false, false);
	ledge(b, plan, 29.8f, 0.6f, 0.3f);
	ledge(b, plan, 15.4f, 0.6f, 0.3f);
	walled(b, crown, 38.6f, 53.0f, white, { 0.29f, 0.265f, 0.225f, 0.95f, 0.0f, Deck }, { 0.27f, 0.235f, 0.18f, 0.9f, 0.0f, Concrete }, 2.0f, 1.6f);
	b.tint = white;
	b.loft({ flat(plan, 38.0f), flat(grown(plan, 1.3f), 38.6f), flat(grown(plan, 1.3f), 39.6f), flat(crown, 39.8f) }, false, false);
	const V3 warm = { 1.0f, 0.93f, 0.74f };
	const Tint pale = { 0.40f, 0.42f, 0.45f, 0.10f }, dusk = { 0.16f, 0.17f, 0.21f, 0.10f };
	for (int i = 0; i < 4; ++i)
	{
		const Facing f = static_cast<Facing>(i);
		const WallSide s = sideOf(f, -x, x, -y, y), c = sideOf(f, -x - 0.8f, x + 0.8f, -y - 0.8f, y + 0.8f);
		const float w = s.width, m = w * 0.5f;
		board(b, c.at(c.width * 0.5f, 46.0f), s.right, kUp, { c.width - 2.4f, 11.4f, f == Back ? kSignYellow : cream, kSootBlack, i & 1 ? orange : red, i & 1 ? "WF" : "TH", Lantern, 0.5f });
		b.tint = kSootBlack; // a row of teeth above and below
		const int n = 12;
		const float step = (c.width - 1.0f) / static_cast<float>(n);
		b.stamps.clear();
		for (int k = 0; k < n; ++k)
			for (float z : { 0.0f, 12.9f })
				b.stamps.push_back({ b.part, b.turnedTo(s.right * (step * static_cast<float>(k)) + kUp * z) });
		b.plaque(c.at(0.5f + step * 0.5f, 39.7f), s.right, kUp, { { -step * 0.3f, -0.45f }, { step * 0.3f, -0.45f }, { step * 0.18f, 0.45f }, { -step * 0.18f, 0.45f } }, 0.08f);
		b.use(bricks);
		// The fourth floor: panes in front, sashes on the other sides.
		if (f == Front)
			glaze(b, s, { { m, 33.8f } }, { w - 4.4f, 6.4f, 2, 0, kBlackFrame, dusk, 0.5f });
		else
		{
			const Spots at = f == Back ? grid({ 4.6f, 11.2f, 17.8f, 24.4f }, { 34.2f }) : grid({ 4.4f, 9.4f, 22.2f, 27.2f }, { 34.2f });
			glaze(b, s, at, { f == Back ? 4.0f : 3.2f, 5.6f, 0, 1, kWhiteFrame, kPane, 0.6f }, f == Left ? 0x6u : 0xbu, f == Back ? 0x5u : 0x2u);
			nailed(b, s, at, 3.4f, 5.6f, 0x5u);
		}
		board(b, s.at(m, 26.6f), s.right, kUp, { w - 1.6f, 4.2f, f == Back || f == Front ? kSignWhite : cream, { 0.33f, 0.06f, 0.05f, 0.7f, 0.0f, Plaster }, f == Back || f == Front ? red : orange, f == Front ? "kXWTZO" : "FTXCBWHZ" });
		if (f == Front) // a green cartouche ends it
			board(b, s.at(w - 4.8f, 26.6f, 0.7f), s.right, kUp, { 6.4f, 3.4f, kSignWhite, kSignGreen, green, "pZ", Lantern, 0.3f });
		shop(b, s, 2.6f, w - 2.6f, 16.4f, 24.0f, 3, -1, kBlackFrame, warm, f == Front || f == Right ? dusk : pale);
		if (f == Right) // one large board instead of the shop
		{
			board(b, s.at(m, 7.6f), s.right, kUp, { w - 1.0f, 13.4f, wine, { 0.05f, 0.30f, 0.12f, 0.7f, 0.0f, Plaster }, yellow, "BZO", Lantern, 0.8f });
			continue;
		}
		const Tint teal = { 0.05f, 0.23f, 0.22f, 0.7f, 0.0f, Plaster };
		board(b, s.at(m, 12.7f), s.right, kUp, { w - 1.4f, 4.2f, f == Back ? teal : f == Front ? Tint{ 0.55f, 0.58f, 0.66f, 0.6f, 0.0f, Plaster } : kSignWhite, f == Left ? kSignRed : kSootBlack, f == Back ? Tint{ 0.80f, 0.72f, 0.12f, 0.6f } : f == Left ? red : blue, f == Back ? "ZHOBTXW" : f == Left ? "OXwFZBTk" : "HXZTBWO" });
		shop(b, s, 1.6f, w - 1.6f, 0.8f, 9.8f, f == Back ? 5 : 4, f == Back ? 2 : f == Front ? 0 : -1, kBlackFrame, warm, pale);
	}
	// Three squares on one side, a long board on the other, both read from two sides.
	const float sy = -12.6f;
	const char *const mark[3] = { "g", "T", "g" };
	for (int i = 0; i < 3; ++i)
		hungOut(b, { 19.0f, sy, 33.4f - 8.1f * static_cast<float>(i) }, kFore, { 4.4f, 7.2f, tan, kSignRed, blue, mark[i], Lantern, 0.25f });
	hungOut(b, { -19.6f, 12.7f, 22.8f }, kAft, { 6.4f, 35.0f, tan, kSignRed, green, "THXF", Lantern, 0.25f });
	aircons(b, sideOf(Left, -x, x, -y, y), { { 15.8f, 33.0f } });
	aircons(b, sideOf(Back, -x, x, -y, y), { { 14.5f, 32.0f } });
	gutter(b, sideOf(Right, -x, x, -y, y), 15.8f, 15.6f, 38.0f, 0.4f, { 0.30f, 0.25f, 0.25f, 0.6f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f });

	b.tint = { 0.30f, 0.33f, 0.40f, 0.45f, 0.3f, Sheet }; // the kitchens' machine and its fans
	b.box(-10.4f, -5.6f, -2.6f, 8.6f, roof, 55.2f, 0.25f);
	b.tint = kGreyCase;
	b.louvre({ -5.6f, 3.0f, 53.2f }, kOnFront, kUp, 9.0f, 2.8f, 4, 0.2f);
	b.plaque({ -8.0f, 5.4f, 55.2f }, kFore, kLeft, 3.4f, 4.4f, 0.4f, 0.1f);
	b.tint = kBore;
	b.plaque({ -8.0f, 0.2f, 55.2f }, kFore, kLeft, 2.2f, 2.2f, 0.1f);
	fans(b, { -4.6f, 1.4f, roof }, kFore, 3, 3.6f, 3.2f);
	b.tint = kGreyCase;
	b.box(-12.4f, -6.6f, -12.2f, -6.2f, roof, roof + 1.6f, 0.2f);
	b.tint = { 0.52f, 0.47f, 0.36f, 0.7f, 0.0f, Smooth };
	b.box(-11.6f, -7.6f, -11.4f, -7.2f, roof + 1.5f, roof + 2.4f, 0.3f);
	vent(b, 8.6f, -9.0f, roof, 3.4f, 3.4f, 4);
	aerial(b, { 11.0f, 9.6f, roof }, 7.0f);

	teamBand(b, crown, 53.2f, 1.7f, 0.9f);
	dugIn(b, -x, x, -y, y, roof, 2.8f);
	flagOfTheirs(b, { 0.0f, 0.0f, 51.3f });
}

// A house of small offices: ribbons of windows in stained plaster, hoardings on the roof, awnings halfway up, boards at the corners.
void practices(Builder &b)
{
	begin(b);
	b.gives(24.0f, -26.0f, 18.0f);
	b.gives(-30.0f, 22.0f, 17.0f);
	b.gives(26.0f, 20.0f, 12.0f);
	const float x0 = -27.4f, x1 = 20.6f, y0 = -24.8f, y1 = 22.4f, top = 61.4f, roof = 58.2f;
	const Line plan = rect(x0, x1, y0, y1);
	const Tint wall = { 0.60f, 0.525f, 0.42f, 0.9f, 0.0f, Plaster }, pier = { 0.55f, 0.48f, 0.385f, 0.9f, 0.0f, Concrete }, cap = { 0.46f, 0.455f, 0.29f, 0.88f, 0.0f, Concrete }, frame = { 0.13f, 0.115f, 0.095f, 0.6f, 0.0f, Plaster }, glass = { 0.17f, 0.18f, 0.17f, 0.1f }, curtain = { 0.44f, 0.41f, 0.35f, 0.9f };
	walled(b, plan, -0.3f, top, wall, { 0.31f, 0.205f, 0.115f, 0.95f, 0.0f, Deck }, cap, top - roof, 1.7f);
	b.tint = pier;
	b.loft({ flat(grown(plan, 0.6f), -0.3f), flat(grown(plan, 0.6f), 1.2f), flat(plan, 1.5f) }, false, false);
	const std::vector<float> rows = { 55.2f, 43.8f, 32.0f, 20.4f };
	for (float z : { 49.4f, 37.8f, 26.2f, 13.0f })
		ledge(b, plan, z, 0.5f, 0.28f);
	const V3 cold = { 0.86f, 0.95f, 1.0f }, warm = { 1.0f, 0.84f, 0.5f };
	for (int i = 0; i < 4; ++i)
	{
		const WallSide s = sideOf(static_cast<Facing>(i), x0, x1, y0, y1);
		const float w = s.width, step = (w - 5.0f) / 7.0f;
		std::vector<float> across;
		for (int k = 0; k < 7; ++k)
			across.push_back(2.5f + step * (static_cast<float>(k) + 0.5f));
		const Spots at = grid(across, rows);
		b.tint = frame;
		repeat(b, kUp * -11.6f, 4);
		b.plaque(s.at(w * 0.5f, 55.2f), s.right, kUp, w - 4.4f, 6.9f, 0.18f);
		b.use(pier);
		repeat(b, kUp * -11.6f, 4);
		b.plaque(s.at(w * 0.5f, 51.5f), s.right, kUp, w - 3.6f, 0.7f, 0.8f);
		b.use(pier);
		const Stiff stiff(b);
		glaze(b, s, at, { step - 0.9f, 5.6f, 1, 0, frame, glass, 0.0f }, 0x4b2d6d9u << i, 0x1242912u >> i, curtain);
		nailed(b, s, at, step - 0.9f, 5.6f, 0x9212491u << (i & 1));
		aircons(b, s, i == 0 ? Spots{ { 6.0f, 49.4f }, { 38.0f, 25.6f } } : i == 1 ? Spots{ { 12.0f, 49.4f }, { 36.0f, 37.8f } } : i == 2 ? Spots{ { 9.0f, 37.8f }, { 28.0f, 49.4f }, { 34.0f, 26.2f }, { 15.0f, 14.6f } } : Spots{ { 30.0f, 49.4f }, { 12.0f, 37.8f } });
	}
	const WallSide front = sideOf(Front, x0, x1, y0, y1), left = sideOf(Left, x0, x1, y0, y1), back = sideOf(Back, x0, x1, y0, y1), right = sideOf(Right, x0, x1, y0, y1);

	// The front: two red discs on yellow; a shop hung with orange bills.
	const V3 disc = front.at(25.4f, 34.6f);
	const Tint red = { 0.64f, 0.07f, 0.045f, 0.6f }, yellow = { 0.80f, 0.70f, 0.06f, 0.6f };
	{
		b.tint = kSootBlack;
		b.plaque(disc, front.right, kUp, 27.4f, 14.6f, 0.9f);
		b.tint = kSignYellow;
		b.plaque(disc + front.out() * 0.9f, front.right, kUp, 26.4f, 13.6f, 0.1f);
		shining(b, { 0.95f, 0.80f, 0.12f }, [&] { sheet(b, disc + front.out() * 1.06f, front.right, kUp, 26.4f, 13.6f); });
		for (float side : { -1.0f, 1.0f })
		{
			const V3 c = disc + front.right * (6.3f * side) + front.out() * 1.0f;
			auto draw = [&](float up) {
				Ring r;
				for (P2 p : around(0.0f, 0.0f, 5.6f, 18))
					r.push_back(c + front.right * p.x + kUp * p.y + front.out() * up);
				++b.shape;
				b.face(r);
			};
			b.tint = red;
			draw(0.08f);
			shining(b, { 0.85f, 0.10f, 0.05f }, [&] { draw(0.14f); });
			b.tint = yellow;
			glyph(b, c + front.out() * 0.12f, front.right, kUp, 7.0f, side < 0.0f ? 'B' : 'X');
			shining(b, { 1.0f, 0.9f, 0.2f }, [&] { glyph(b, c + front.out() * 0.2f, front.right, kUp, 7.0f, side < 0.0f ? 'B' : 'X'); });
		}
	}
	const Tint ink = { 0.78f, 0.70f, 0.60f, 0.6f };
	board(b, front.at(22.6f, 14.2f), front.right, kUp, { 28.0f, 5.0f, kSignOrange, { 0.42f, 0.14f, 0.03f, 0.7f, 0.0f, Plaster }, ink, "HTBOZ" });
	shop(b, front, 3.6f, 43.4f, 0.8f, 10.6f, 8, 4, frame, warm);
	b.tint = kSignOrange;
	put(b, front, { { 6.0f, 8.0f }, { 11.0f, 8.0f }, { 16.2f, 8.0f }, { 31.0f, 7.6f }, { 36.0f, 7.6f }, { 41.0f, 7.6f } });
	b.plaque(front.at(6.0f, 8.0f, 0.5f), front.right, kUp, 4.0f, 3.8f, 0.12f);
	b.tint = ink;
	glyph(b, front.at(6.0f, 8.0f, 0.66f), front.right, kUp, 3.0f, 'g');
	b.use(wall);

	// The left: an awning in green and white over a floor of windows, a bakery under red and white.
	const Tint grass = { 0.06f, 0.30f, 0.07f, 0.92f }, snow = { 0.70f, 0.71f, 0.66f, 0.92f }, cherry = { 0.60f, 0.06f, 0.05f, 0.92f };
	canopy(b, left, 1.4f, 46.6f, sloping(37.4f, 2.8f, 3.6f, 0.2f), 9, grass, snow);
	board(b, left.at(14.8f, 15.6f), left.right, kUp, { 23.0f, 5.4f, kSignRed, { 0.36f, 0.03f, 0.03f, 0.7f, 0.0f, Plaster }, { 0.80f, 0.72f, 0.72f, 0.6f }, "ZTO" });
	canopy(b, left, 1.6f, 30.4f, sloping(12.6f, 3.6f, 4.8f, 0.2f), 14, cherry, snow);
	shop(b, left, 2.8f, 31.0f, 0.8f, 10.4f, 6, 3, { 0.10f, 0.17f, 0.15f, 0.6f, 0.0f, Plaster }, warm, { 0.15f, 0.23f, 0.27f, 0.1f });
	shutter(b, left.at(39.2f, 0.3f), left.right, 12.0f, 10.4f, { 0.16f, 0.225f, 0.185f, 0.6f, 0.0f, Plaster });
	// The right: a long awning of blue and green tin, a small red board.
	{
		const Tint blue = { 0.05f, 0.07f, 0.36f, 0.6f, 0.0f, Plaster }, green = { 0.04f, 0.36f, 0.12f, 0.6f, 0.0f, Plaster };
		const Line way = sloping(24.8f, 4.6f, 4.4f, 0.2f);
		for (int k = 0; k < 5; ++k)
		{
			auto at = [&](float t, float a) { return right.at(a, way[0].y + (way[1].y - way[0].y) * t + 0.12f * static_cast<float>(k & 1), way[0].x + (way[1].x - way[0].x) * t); };
			const float t0 = 0.2f * static_cast<float>(k), t1 = t0 + 0.2f;
			b.tint = k & 1 ? green : blue;
			b.block({ { at(t0, 1.0f), at(t1, 1.0f), at(t1, 1.0f) - kUp * 0.5f, at(t0, 1.0f) - kUp * 0.5f }, { at(t0, 47.2f), at(t1, 47.2f), at(t1, 47.2f) - kUp * 0.5f, at(t0, 47.2f) - kUp * 0.5f } });
		}
		b.tint = kScaffold;
		repeat(b, right.right * 11.2f, 5);
		bar(b, right.at(1.6f, 17.6f, 0.0f), right.at(1.6f, 19.9f, 4.2f), 0.2f);
		b.use(wall);
	}
	board(b, right.at(18.6f, 14.2f), right.right, kUp, { 13.0f, 5.6f, kSignRed, kSootBlack, yellow, "OC" });
	shop(b, right, 3.0f, 45.0f, 0.8f, 10.8f, 8, 2, frame, cold);
	// The back: glass doors in pale frames.
	shop(b, back, 3.0f, 44.2f, 0.8f, 10.6f, 9, 4, { 0.42f, 0.41f, 0.38f, 0.6f, 0.0f, Plaster }, cold);

	// Boards that stand out at the corners.
	const Tint black = { 0.05f, 0.045f, 0.03f, 0.6f }, blush = { 0.80f, 0.66f, 0.64f, 0.6f };
	hungOut(b, { 24.4f, 21.6f, 41.4f }, kFore, { 6.6f, 41.0f, kSignYellow, { 0.10f, 0.42f, 0.09f, 0.7f, 0.0f, Plaster }, black, "FTHXB", Lantern, 0.3f });
	hungOut(b, { -26.2f, 26.2f, 46.0f }, kLeft, { 7.0f, 31.0f, kSignRed, { 0.34f, 0.02f, 0.02f, 0.7f, 0.0f, Plaster }, blush, "XHWB", Lantern, 0.3f });
	hungOut(b, { 23.0f, -23.8f, 17.6f }, kFore, { 3.6f, 8.0f, { 0.26f, 0.06f, 0.36f, 0.6f, 0.0f, Plaster }, kSootBlack, { 0.78f, 0.36f, 0.08f, 0.6f }, "ZT", Lantern, 0.25f });
	for (int i = 0; i < 3; ++i)
	{
		const char *const mark[3] = { "Z", "O", "H" };
		hungOut(b, { -26.4f, -27.9f, 37.0f - 7.4f * static_cast<float>(i) }, kRight, { 4.6f, 6.6f, { 0.52f, 0.53f, 0.60f, 0.6f, 0.0f, Plaster }, kSignBlue, { 0.06f, 0.09f, 0.45f, 0.6f }, mark[i], Lantern, 0.25f });
	}
	const Tint girder = { 0.36f, 0.36f, 0.16f, 0.6f, 0.2f, Smooth };
	hoarding(b, left.at(24.0f, 65.9f, -0.6f), left.right, { 23.0f, 7.4f, kSignGreen, { 0.03f, 0.20f, 0.05f, 0.7f, 0.0f, Plaster }, black, "ZOTX", Lantern, 0.5f }, roof, 7.0f, girder);
	hoarding(b, left.at(24.0f, 73.4f, -0.6f), left.right, { 17.6f, 7.2f, kSignOrange, { 0.32f, 0.10f, 0.02f, 0.7f, 0.0f, Plaster }, black, "ZOC", Lantern, 0.5f }, roof, 7.0f, girder);
	hoarding(b, right.at(25.0f, 65.6f, -0.6f), right.right, { 21.0f, 7.2f, kSignBlue, { 0.03f, 0.03f, 0.2f, 0.7f, 0.0f, Plaster }, { 0.74f, 0.74f, 0.80f, 0.6f }, "HWBk", Lantern, 0.5f }, roof, 7.0f, girder);
	fans(b, { 4.0f, -15.6f, roof }, kAft, 2, 4.4f, 4.0f);
	b.tint = kBlueTin;
	b.box(-6.0f, 0.4f, -2.0f, 4.6f, roof, roof + 3.4f, 0.3f);
	b.tint = kScaffold;
	bar(b, { -5.6f, -1.6f, roof + 3.5f }, { 0.0f, 4.2f, roof + 3.5f }, 0.26f);
	bar(b, { -5.6f, 4.2f, roof + 3.5f }, { 0.0f, -1.6f, roof + 3.5f }, 0.26f);
	cooler(b, 7.6f, 11.2f, -1.0f, 7.0f, roof, 3.2f);
	cooler(b, -15.2f, -11.6f, 1.0f, 9.0f, roof, 3.2f);
	mended(b, { { 13.0f, -4.0f }, { -10.0f, -12.0f }, { -20.0f, 6.0f }, { 4.0f, 14.0f } }, roof, 7.0f, { 0.24f, 0.165f, 0.105f, 0.95f, 0.0f, Deck });
	mended(b, { { -19.0f, -8.0f }, { 6.0f, 9.0f } }, roof + 0.03f, 7.5f, { 0.40f, 0.29f, 0.18f, 0.95f, 0.0f, Deck });

	teamBand(b, plan, 59.6f, 2.0f, 1.8f);
	dugIn(b, x0, x1, y0, y1, roof, 4.4f);
	flagOfTheirs(b, { -4.4f, -11.4f, 57.4f });
}

// A hall of games: a wall of yellow glass between piers of stone, a purple arcade above, fire escapes, a great board on the roof.
void arcade(Builder &b)
{
	begin(b);
	b.gives(25.0f, -17.0f, 16.0f);
	b.gives(-24.0f, 17.0f, 16.0f);
	const float x = 19.8f, y = 13.8f, top = 44.4f, roof = 43.4f;
	const Line plan = rect(-x, x, -y, y);
	const Tint bricks = { 0.33f, 0.20f, 0.145f, 0.92f, 0.0f, Brick, 0.27f, 0.22f, 0.18f }, stone = { 0.50f, 0.49f, 0.46f, 0.88f, 0.0f, Concrete }, slab = { 0.56f, 0.51f, 0.43f, 0.9f, 0.0f, Concrete };
	walled(b, plan, -0.3f, top, bricks, slab, { 0.36f, 0.32f, 0.26f, 0.9f, 0.0f, Concrete }, top - roof, 1.0f);
	quoins(b, -x, x, -y, y, top - 0.8f, 3.6f, stone, 5.4f);
	const WallSide front = sideOf(Front, -x, x, -y, y), left = sideOf(Left, -x, x, -y, y), back = sideOf(Back, -x, x, -y, y), right = sideOf(Right, -x, x, -y, y);
	const float w = y * 2.0f, m = y;

	// The wall of glass; some of its panes are lamps the game turns on and off.
	const Tint amber = { 0.56f, 0.51f, 0.13f, 0.14f }, amberDark = { 0.41f, 0.37f, 0.09f, 0.14f };
	b.tint = kSootBlack;
	b.plaque(front.at(m, 27.6f), front.right, kUp, 21.4f, 24.0f, 0.2f);
	for (int k = 0; k < 2; ++k)
	{
		Spots panes;
		for (int r = 0; r < 7; ++r)
			for (int c = 0; c < 6; ++c)
				if (((r * 5 + c * 3 + r * c) % 3 == 0) == (k == 1))
					panes.push_back({ m - 7.95f + 3.2f * static_cast<float>(c), 17.7f + 3.3f * static_cast<float>(r) });
		put(b, front, panes);
		b.tint = k ? amberDark : amber;
		sheet(b, front.at(panes[0].x, panes[0].y, 0.26f), front.right, kUp, 2.9f, 3.0f);
		shining(b, k ? V3{ 0.62f, 0.52f, 0.10f } : V3{ 0.95f, 0.84f, 0.22f }, [&] { sheet(b, front.at(panes[0].x, panes[0].y, 0.30f), front.right, kUp, 2.8f, 2.9f); });
		b.use(bricks);
	}
	b.tint = kScaffold;
	repeat(b, front.right * 3.2f, 7);
	b.plaque(front.at(m - 9.55f, 27.6f, 0.2f), front.right, kUp, 0.3f, 23.6f, 0.2f);
	repeat(b, kUp * 3.3f, 8);
	b.plaque(front.at(m, 16.05f, 0.2f), front.right, kUp, 19.4f, 0.35f, 0.4f);
	b.use(bricks);
	{
		static const char *const name[6] = { "CHASELIGHT01", "CHASELIGHT02", "CHASELIGHT03", "CHASELIGHT04", "CHASELIGHT05", "CHASELIGHT06" }, *const glow[6] = { "CHASEGLOW01", "CHASEGLOW02", "CHASEGLOW03", "CHASEGLOW04", "CHASEGLOW05", "CHASEGLOW06" };
		const P2 at[6] = { { m - 7.95f, 34.2f }, { m - 7.95f, 30.9f }, { m - 1.55f, 27.6f }, { m + 1.65f, 27.6f }, { m - 1.55f, 24.3f }, { m + 1.65f, 24.3f } };
		for (int i = 0; i < 6; ++i)
		{
			const Aside aside(b);
			b.on(name[i], name[i], name[i]);
			b.tint = { 0.98f, 0.95f, 0.42f, 0.5f };
			sheet(b, front.at(at[i].x, at[i].y, 0.42f), front.right, kUp, 2.9f, 3.0f);
			b.on(glow[i], name[i], name[i], Light);
			b.tint = { 1.0f, 0.97f, 0.55f, 0.9f, 0.0f, Glow };
			sheet(b, front.at(at[i].x, at[i].y, 0.48f), front.right, kUp, 2.9f, 3.0f);
		}
	}
	// Neon up both sides of it.
	const Tint magenta = { 0.50f, 0.06f, 0.36f, 0.5f }, mint = { 0.10f, 0.42f, 0.26f, 0.5f };
	for (float a : { 3.7f, w - 3.7f })
	{
		b.tint = magenta;
		bar(b, front.at(a, 16.4f, 0.5f), front.at(a, 36.0f, 0.5f), 0.22f);
		b.tint = mint;
		bar(b, front.at(a, 36.4f, 0.5f), front.at(a, 39.4f, 0.5f), 0.22f);
		shining(b, { 1.0f, 0.2f, 0.8f }, [&] { b.plaque(front.at(a, 26.2f, 0.7f), front.right, kUp, 0.5f, 19.6f, 0.1f); });
	}
	// Nine pointed niches in purple under white tracery; the wall leans out over the street.
	{
		const V3 lean = unit(kUp + front.out() * 0.30f), face = unit(cross(front.right, lean));
		const V3 at = front.at(m, 43.6f, 1.3f);
		const Tint pale = { 0.62f, 0.60f, 0.56f, 0.85f, 0.0f, Concrete }, violet = { 0.165f, 0.055f, 0.105f, 0.7f, 0.0f, Plaster }, wine = { 0.27f, 0.085f, 0.13f, 0.7f, 0.0f, Plaster };
		b.tint = stone;
		b.plaque(at, front.right * -1.0f, lean, w + 1.0f, 9.6f, 0.9f);
		b.tint = pale;
		b.plaque(at, front.right, lean, w + 1.0f, 9.6f, 0.4f);
		b.plaque(at + lean * 5.0f, front.right, lean, w + 1.8f, 0.9f, 1.0f);
		b.plaque(at - lean * 4.9f, front.right, lean, w + 1.8f, 0.8f, 1.0f);
		const float step = (w + 0.4f) / 9.0f;
		repeat(b, front.right * step, 9);
		const V3 n = at - front.right * (step * 4.0f) + face * 0.4f;
		b.tint = violet;
		b.plaque(n, front.right, lean, { { -1.1f, -4.2f }, { 1.1f, -4.2f }, { 1.1f, 2.0f }, { 0.0f, 4.0f }, { -1.1f, 2.0f } }, 0.05f);
		b.tint = wine;
		b.plaque(n - lean * 1.3f + face * 0.05f, front.right, lean, 1.2f, 4.6f, 0.12f);
		b.tint = pale;
		b.plaque(n + front.right * 1.42f, front.right, lean, 0.5f, 8.6f, 0.45f);
		b.tint = { 0.70f, 0.68f, 0.63f, 0.8f, 0.0f, Concrete };
		b.plaque(n + lean * 4.3f, front.right, lean, { { -0.8f, 0.0f }, { 0.0f, -0.8f }, { 0.8f, 0.0f }, { 0.0f, 0.6f } }, 0.4f);
		b.use(stone);
	}
	// Over the doors: a bay with two boards at an angle, a sill of concrete that slopes up to the glass.
	const float out = 6.0f;
	const V3 a0 = front.at(1.4f, 0.0f), a1 = front.at(w - 1.4f, 0.0f), mid = front.at(m, 0.0f, out);
	b.tint = slab;
	b.block({ { a0 + kUp * 9.4f, mid + kUp * 9.4f, a1 + kUp * 9.4f }, { a0 + kUp * 16.0f, mid + kUp * 16.0f, a1 + kUp * 16.0f } }, true, false);
	++b.shape;
	b.face({ a0 + kUp * 16.0f, mid + kUp * 16.0f, front.at(m, 18.2f, 0.0f) });
	b.face({ mid + kUp * 16.0f, a1 + kUp * 16.0f, front.at(m, 18.2f, 0.0f) });
	{
		const V3 one = mid - a0, two = a1 - mid;
		const float l = std::sqrt(dot(one, one));
		const Tint violet = { 0.42f, 0.30f, 0.58f, 0.6f, 0.0f, Plaster }, plum = { 0.40f, 0.07f, 0.28f, 0.7f, 0.0f, Plaster }, cyan = { 0.20f, 0.60f, 0.66f, 0.6f }, lemon = { 0.78f, 0.74f, 0.30f, 0.6f, 0.0f, Plaster }, azure = { 0.10f, 0.32f, 0.60f, 0.7f, 0.0f, Plaster }, orange = { 0.76f, 0.30f, 0.05f, 0.6f };
		board(b, a0 + one * 0.5f + kUp * 12.8f, unit(one), kUp, { l - 0.4f, 6.2f, violet, plum, cyan, "OZ", Lantern, 0.5f });
		board(b, a1 - two * 0.5f + kUp * 12.8f, unit(two), kUp, { l - 0.4f, 6.2f, lemon, azure, orange, "OZ", Lantern, 0.5f });
	}
	shop(b, front, 4.4f, w - 4.4f, 0.6f, 8.8f, 5, 2, kSootBlack, { 1.0f, 0.55f, 0.95f }, { 0.28f, 0.22f, 0.32f, 0.12f });
	const Tint lime = { 0.20f, 0.68f, 0.10f, 0.6f, 0.0f, Plaster }, navy = { 0.05f, 0.08f, 0.45f, 0.6f };
	hungOut(b, { 23.2f, 13.2f, 27.0f }, kFore, { 5.8f, 17.6f, lime, kSignRed, navy, "THO", Lantern, 0.3f });

	// The flanks: pairs of sashes and the iron ways down.
	const Tint iron = { 0.40f, 0.41f, 0.41f, 0.6f, 0.4f, Plaster, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f };
	for (int i = 0; i < 2; ++i)
	{
		const WallSide s = i ? right : left;
		const Stiff stiff(b);
		const Spots sashes = grid({ 8.2f, 13.2f, 27.6f, 32.6f }, { 37.0f, 21.2f, 11.4f });
		glaze(b, s, sashes, { 3.4f, 6.2f, 0, 1, kWhiteFrame, kPane, 0.6f }, i ? 0x9a5u : 0x6d3u, 0x258u << i);
		nailed(b, s, sashes, 3.4f, 6.2f, i ? 0x524u : 0x291u);
		landing(b, s, 3.2f, 34.4f, 16.6f, 5.4f, iron);
		landing(b, s, 25.0f, 34.0f, 31.4f, 5.4f, iron);
		flight(b, s, 8.6f, 0.4f, 25.0f, 16.6f, 2.5f, 2.7f, iron);
		flight(b, s, 11.2f, 16.6f, 25.6f, 31.4f, 2.5f, 2.7f, iron);
		ladder(b, s.at(30.6f, 16.6f, 0.9f), s.at(30.6f, 46.4f, 0.9f), s.right, 2.6f);
		aircons(b, s, i ? Spots{ { 19.6f, 26.0f } } : Spots{ { 19.8f, 38.0f }, { 20.2f, 12.6f } });
	}

	// The back: pale tiles, four sashes, a tall board, louvres over the works' door.
	b.tint = { 0.44f, 0.44f, 0.48f, 0.35f, 0.0f, Painted };
	b.plates = 0.5f;
	b.plaque(back.at(m, 28.4f), back.right, kUp, w - 6.0f, 29.0f, 0.4f);
	b.plates = 1.25f;
	WallSide rear = back;
	rear.from = back.at(0.0f, 0.0f, 0.4f);
	const Spots sash = grid({ 16.6f, 21.4f }, { 34.4f, 20.4f });
	glaze(b, rear, sash, { 3.4f, 6.0f, 0, 1, kWhiteFrame, kPane, 0.6f }, 0x9u, 0x2u);
	nailed(b, rear, sash, 3.4f, 6.0f, 0x6u);
	board(b, rear.at(8.4f, 28.6f), back.right, kUp, { 9.0f, 27.0f, { 0.62f, 0.60f, 0.46f, 0.6f, 0.0f, Plaster }, kGreyCase, navy, "", Lantern, 0.8f });
	b.tint = { 0.05f, 0.08f, 0.34f, 0.6f, 0.0f, Plaster }; // an arrow round two of its sides
	b.plaque(rear.at(8.4f, 28.6f, 0.95f), back.right, kUp, { { -3.8f, 12.8f }, { -3.8f, 10.8f }, { 2.2f, 10.8f }, { 3.0f, 9.6f }, { 3.0f, -6.0f }, { 4.0f, -8.4f }, { 4.0f, 11.4f }, { 2.8f, 12.8f } }, 0.1f);
	b.tint = navy;
	writing(b, rear.at(7.4f, 28.0f, 0.95f), back.right, kUp, 6.0f, 21.0f, "THXO");
	b.tint = kSootBlack;
	b.plaque(back.at(m, 6.8f), back.right, kUp, w - 6.4f, 13.0f, 0.35f);
	b.tint = kGrille;
	for (float z : { 2.6f, 6.0f })
		b.louvre(back.at(m, z, 0.35f), back.right, kUp, w - 9.0f, 2.6f, 3, 0.35f);
	b.tint = { 0.68f, 0.50f, 0.08f, 0.6f, 0.0f, Plaster };
	b.plaque(back.at(m, 11.0f, 0.35f), back.right, kUp, 13.0f, 1.3f, 0.3f);
	lit(b, back.at(m, 9.0f, 0.4f), back.right, kUp, 14.0f, 1.0f);

	// On the roof: the board on two white struts, seams in the slabs, the machines.
	const Tint plum = { 0.15f, 0.11f, 0.28f, 0.6f, 0.0f, Plaster }, rim = { 0.45f, 0.55f, 0.12f, 0.6f, 0.0f, Plaster };
	const V3 h = { 19.0f, -0.4f, 55.4f };
	hoarding(b, h, kOnFront, { 25.6f, 14.4f, plum, rim, { 0.0f, 0.0f, 0.0f, 0.6f }, "", Lantern, 0.6f }, roof, 13.0f);
	{
		const V3 o = h + kFore * 0.85f;
		const Tint green = { 0.10f, 0.66f, 0.13f, 0.6f }, lemon = { 0.62f, 0.68f, 0.09f, 0.6f }, red = { 0.70f, 0.09f, 0.03f, 0.6f };
		auto lines = [&](float up, int which) {
			const V3 at = o + kFore * up;
			if (which == 0)
				writing(b, at + kUp * 2.8f, kOnFront, kUp, 24.0f, 7.0f, "THXO");
			else if (which == 1)
				writing(b, at - kUp * 3.2f - kOnFront * 2.0f, kOnFront, kUp, 17.0f, 3.0f, "ZWTXBCF");
			else // a mark to aim at
			{
				const V3 c = at + kFore * 0.05f + kOnFront * 7.6f - kUp * 3.0f;
				++b.shape;
				for (int k = 0; k < 14; ++k)
				{
					auto p = [&](int j, float q) { const float a = 0.4487990f * static_cast<float>(j); return c + kOnFront * (q * std::cos(a)) + kUp * (q * std::sin(a)); };
					b.face({ p(k, 2.1f), p(k, 2.9f), p(k + 1, 2.9f), p(k + 1, 2.1f) });
				}
				sheet(b, c + kFore * 0.02f, kOnFront, kUp, 7.0f, 0.6f);
				sheet(b, c + kFore * 0.02f, kOnFront, kUp, 0.6f, 7.0f);
			}
		};
		const Tint paint[3] = { green, lemon, red };
		const V3 neon[3] = { { 0.2f, 1.0f, 0.3f }, { 0.95f, 1.0f, 0.25f }, { 1.0f, 0.2f, 0.08f } };
		for (int k = 0; k < 3; ++k)
		{
			b.tint = paint[k];
			lines(0.0f, k);
			shining(b, neon[k], [&] { lines(0.08f, k); });
		}
	}
	b.tint = { 0.22f, 0.20f, 0.17f, 0.9f, 0.0f, Plaster };
	for (float py : { -6.6f, 0.4f, 7.0f })
		stripe(b, -18.6f, 18.6f, py - 0.2f, py + 0.2f, roof + 0.05f);
	fans(b, { -11.8f, -6.2f, roof }, kFore, 3, 4.0f, 4.0f, kGreyCase);
	duct(b, { -7.4f, -2.0f, roof }, { -7.4f, 6.0f, roof }, 3.2f, 3.0f, kWhiteTin);
	b.tint = kDirtyConcrete;
	b.box(3.0f, 13.4f, 1.8f, 7.4f, roof, roof + 3.2f, 0.3f);
	b.tint = kGreyCase;
	b.plaque({ 6.4f, 4.6f, roof + 3.2f }, kFore, kLeft, 5.0f, 4.4f, 0.4f, 0.12f);
	vent(b, 11.0f, 4.6f, roof + 3.2f, 2.8f, 3.6f, 3);

	teamBand(b, grown(plan, 0.5f), 42.2f, 2.0f, 1.5f);
	dugIn(b, -x, x + 1.0f, -y - 5.0f, y + 5.0f, 0.0f);
	sandbags(b, { -17.4f, -11.0f, roof }, { -17.4f, 11.0f, roof });
	sandbags(b, { -13.0f, y - 2.4f, roof }, { 12.0f, y - 2.4f, roof });
	coils(b, { { -13.0f, -y + 2.0f, roof + 0.2f }, { 14.0f, -y + 2.0f, roof + 0.2f } });
	flagOfTheirs(b, { -1.5f, -0.5f, 43.3f });
}

// A flat piece of wall with no inward corners, its tiles' seams drawn as lines: one way along `along`, one across it.
void tiled(Builder &b, const Ring &r, V3 along, float step, float rise, Tint skin, Tint seam, float w = 0.3f)
{
	const V3 n = unit(cross(r[1] - r[0], r[2] - r[0]));
	b.tint = skin;
	++b.shape;
	b.face(r);
	b.tint = seam;
	const V3 way[2] = { unit(along - n * dot(along, n)), unit(cross(n, along)) };
	for (int k = 0; k < 2; ++k)
	{
		const V3 u = way[k], v = cross(n, u);
		const float gap = k ? step : rise;
		float lo = 1.0e9f, hi = -1.0e9f;
		for (V3 p : r)
		{
			lo = std::min(lo, dot(p - r[0], v));
			hi = std::max(hi, dot(p - r[0], v));
		}
		const int lines = std::max(static_cast<int>((hi - lo) / gap + 0.5f), 1);
		for (int i = 1; i < lines; ++i)
		{
			const V3 o = r[0] + v * (lo + (hi - lo) * static_cast<float>(i) / static_cast<float>(lines));
			float from = -1.0e9f, to = 1.0e9f;
			for (size_t e = 0; e < r.size(); ++e)
			{
				const V3 in = cross(n, r[(e + 1u) % r.size()] - r[e]);
				const float speed = dot(u, in), far = dot(r[e] - o, in);
				if (std::fabs(speed) < 1.0e-5f)
					continue;
				if (speed > 0.0f)
					from = std::max(from, far / speed);
				else
					to = std::min(to, far / speed);
			}
			if (to - from < 0.4f)
				continue;
			const V3 a = o + u * from + n * 0.06f, c = o + u * to + n * 0.06f, h = v * (w * 0.5f);
			++b.shape;
			b.face({ a - h, c - h, c + h, a + h });
		}
	}
}
// A wall of glass between two heights: panes in two tones between thin bars, some of them lit.
void curtain(Builder &b, const WallSide &s, float a0, float a1, float z0, float z1, int across, int up, Tint bars, Tint one, Tint two, uint32_t seed, V3 lamp = { 0.72f, 0.82f, 1.0f }, float gap = 0.35f)
{
	const float w = (a1 - a0) / static_cast<float>(across), h = (z1 - z0) / static_cast<float>(up);
	b.tint = bars;
	sheet(b, s.at((a0 + a1) * 0.5f, (z0 + z1) * 0.5f, 0.16f), s.right, kUp, a1 - a0, z1 - z0);
	const Stiff stiff(b);
	Spots tone[2], lamps;
	for (int r = 0; r < up; ++r)
		for (int c = 0; c < across; ++c)
		{
			const P2 at = { a0 + w * (static_cast<float>(c) + 0.5f), z0 + h * (static_cast<float>(r) + 0.5f) };
			const uint32_t dice = (static_cast<uint32_t>(r * 57 + c * 13) + seed) * 2654435761u >> 24;
			tone[dice % 3u == 0u].push_back(at);
			if (dice % 10u < 3u)
				lamps.push_back(at);
		}
	auto row = [&](const Spots &at) {
		b.stamps.clear();
		for (P2 p : at)
			b.stamps.push_back({ b.part, b.turnedTo(s.right * (p.x - at[0].x) + kUp * (p.y - at[0].y)) });
	};
	for (int k = 0; k < 2; ++k)
		if (!tone[k].empty())
		{
			row(tone[k]);
			b.tint = k ? two : one;
			sheet(b, s.at(tone[k][0].x, tone[k][0].y, 0.22f), s.right, kUp, w - gap, h - gap);
			b.use(bars);
		}
	if (!lamps.empty())
	{
		row(lamps);
		shining(b, lamp, [&] { sheet(b, s.at(lamps[0].x, lamps[0].y, 0.26f), s.right, kUp, w - gap, h - gap); });
		b.use(bars);
	}
}

// Two glasses in red tubes, as they stand in the game's two pictures: apart, and clinking.
void toast(Builder &b, const char *joint, const char *glow, float reach, float lean, float y)
{
	const Aside aside(b);
	for (int k = 0; k < 2; ++k)
	{
		if (k)
			b.on(glow, joint, joint, Light);
		else
			b.on(joint, joint, joint);
		b.tint = k ? Tint{ 1.0f, 0.13f, 0.10f, 0.9f, 0.0f, Glow } : Tint{ 0.86f, 0.05f, 0.05f, 0.4f };
		const float r = k ? 0.46f : 0.36f;
		for (float side : { -1.0f, 1.0f })
		{
			const V3 foot = { 4.9f + side * reach, y, 33.2f };
			const V3 up = unit(V3{ -side * lean, 0.0f, 1.0f }), right = { up.z, 0.0f, -up.x };
			auto at = [&](float a, float h) { return foot + right * a + up * h; };
			bar(b, at(-2.0f, 0.0f), at(2.0f, 0.0f), r);
			bar(b, at(0.0f, 0.0f), at(0.0f, 6.0f), r);
			bar(b, at(0.0f, 6.0f), at(-3.3f, 12.4f), r);
			bar(b, at(0.0f, 6.0f), at(3.3f, 12.4f), r);
			bar(b, at(-3.3f, 12.4f), at(3.3f, 12.4f), r);
			bar(b, at(-2.1f, 10.2f), at(2.1f, 10.2f), r * 0.8f);
		}
	}
}
// A dance hall behind a purple slope: white tiles and yellow sills in front, a block of ribbed blue tin at its back, neon.
void danceHall(Builder &b)
{
	begin(b);
	b.gives(22.0f, 30.0f, 17.0f);
	b.gives(-34.0f, -24.0f, 17.0f);
	b.gives(18.0f, -18.0f, 13.0f);
	const float x0 = -26.5f, x1 = 24.4f, y0 = -25.0f, y1 = 18.4f, roof = 47.6f, top = 48.8f;
	const Tint purple = { 0.185f, 0.13f, 0.265f, 0.42f, 0.0f, Plaster }, seam = { 0.065f, 0.04f, 0.10f, 0.7f, 0.0f, Plaster }, white = { 0.60f, 0.59f, 0.61f, 0.45f, 0.0f, Plaster }, joint = { 0.30f, 0.29f, 0.33f, 0.8f, 0.0f, Plaster }, dusty = { 0.53f, 0.505f, 0.475f, 0.9f, 0.0f, Concrete }, rim = { 0.40f, 0.375f, 0.355f, 0.88f, 0.0f, Concrete };
	// The front; on the right its corner is cut away below: the wall leans back from the roof's corner to the ground.
	tiled(b, { { x1, -7.0f, -0.3f }, { x1, y1, -0.3f }, { x1, y1, top }, { x1, y0, top }, { x1, y0, 35.0f } }, kLeft, 3.6f, 3.6f, white, joint, 0.22f);
	tiled(b, { { x0, y0, -0.3f }, { -15.0f, y0, -0.3f }, { x1, y0, 35.0f }, { x1, y0, top }, { x0, y0, top } }, kFore, 7.0f, 7.0f, purple, seam);
	tiled(b, { { -15.0f, y0, -0.3f }, { x1, -7.0f, -0.3f }, { x1, y0, 35.0f } }, unit(V3{ 39.4f, 18.0f, 0.0f }), 7.0f, 7.0f, purple, seam);
	// The slope on the left, from the roof out over the door.
	tiled(b, { { x1, y1, 35.6f }, { x0, y1, 35.6f }, { x0, y1, top }, { x1, y1, top } }, kAft, 7.0f, 6.6f, purple, seam);
	tiled(b, { { 26.5f, 44.8f, 10.4f }, { -27.6f, 44.8f, 10.4f }, { x0, y1, 35.6f }, { x1, y1, 35.6f } }, kAft, 7.8f, 6.6f, { 0.20f, 0.14f, 0.285f, 0.30f, 0.0f, Plaster }, seam, 0.36f);
	tiled(b, { { 26.5f, 44.8f, -0.3f }, { -27.6f, 44.8f, -0.3f }, { -27.6f, 44.8f, 10.4f }, { 26.5f, 44.8f, 10.4f } }, kAft, 7.8f, 5.0f, purple, seam);
	tiled(b, { { x1, y1, -0.3f }, { 26.5f, 44.8f, -0.3f }, { 26.5f, 44.8f, 10.4f }, { x1, y1, 35.6f } }, kLeft, 5.4f, 5.4f, purple, seam);
	tiled(b, { { -27.6f, 44.8f, -0.3f }, { x0, y1, -0.3f }, { x0, y1, 35.6f }, { -27.6f, 44.8f, 10.4f } }, kLeft * -1.0f, 5.4f, 5.4f, purple, seam);
	b.tint = { 0.30f, 0.21f, 0.42f, 0.35f, 0.0f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.1f }; // copings along its edges
	bar(b, { 26.5f, 44.8f, 10.4f }, { -27.6f, 44.8f, 10.4f }, 0.5f);
	bar(b, { 26.5f, 44.8f, 10.4f }, { x1, y1, 35.6f }, 0.4f);
	bar(b, { -27.6f, 44.8f, 10.4f }, { x0, y1, 35.6f }, 0.4f);
	walled(b, rect(x0, x1, y0, y1), top - 0.2f, top + 0.4f, rim, dusty, rim, top + 0.4f - roof, 1.4f);

	const WallSide front = sideOf(Front, x0, x1, y0, y1), left = sideOf(Left, -27.6f, 26.5f, y0, 44.8f), right = sideOf(Right, x0, x1, y0, y1);
	const Tint chrome = { 0.60f, 0.60f, 0.63f, 0.35f, 0.3f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.1f }, dusk = { 0.13f, 0.14f, 0.19f, 0.10f };
	const Spots rows = { { 31.4f, 40.4f }, { 31.4f, 29.6f }, { 31.4f, 18.8f } };
	glaze(b, front, rows, { 16.4f, 5.6f, 3, 1, chrome, dusk, 0.0f }, 0x5u);
	put(b, front, rows);
	b.tint = { 0.70f, 0.52f, 0.05f, 0.55f, 0.0f, Plaster };
	b.plaque(front.at(31.4f, 35.9f), front.right, kUp, 17.8f, 1.9f, 1.5f, 0.2f);
	b.use(white);
	nailed(b, front, rows, 16.4f, 5.6f, 0x3u);
	glaze(b, front, { { 9.0f, 42.0f } }, { 11.0f, 5.4f, 2, 1, kBlackFrame, dusk, 0.5f }, 1u);
	glaze(b, front, { { 23.6f, 5.6f }, { 33.8f, 5.6f } }, { 6.8f, 6.4f, 1, 1, chrome, dusk, 0.5f }, 2u, 1u);
	aircons(b, front, { { 19.0f, 24.0f }, { 20.0f, 12.0f } });
	// The door under the slope: steel, a lit name, stars of light on the glass.
	entrance(b, left, 21.0f, 22.0f, 7.4f, chrome, chrome, 3.2f);
	{
		const Stiff stiff(b);
		b.tint = chrome;
		repeat(b, left.right * 11.0f, 3);
		b.plaque(left.at(10.0f, 4.0f, 0.4f), left.right, kUp, 0.7f, 7.6f, 0.5f);
		b.use(chrome);
	}
	board(b, left.at(41.0f, 5.4f), left.right, kUp, { 13.0f, 5.6f, seam, { 0.42f, 0.10f, 0.36f, 0.5f, 0.0f, Plaster }, { 0.85f, 0.30f, 0.66f, 0.5f }, "gXWg", Neon });
	for (int k = 0; k < 2; ++k) // tubes that follow the slope
	{
		const float in = 4.0f + 2.2f * static_cast<float>(k);
		const V3 a = { 26.5f - in, 44.9f, 10.9f }, c = { x1 - in, 18.6f, 36.0f }, d = { x0 + in, 18.6f, 36.0f }, e = { -27.6f + in, 44.9f, 10.9f };
		const V3 up = V3{ 0.0f, 0.70f, 0.73f } * 0.3f;
		b.tint = k ? Tint{ 0.10f, 0.40f, 0.60f, 0.4f } : Tint{ 0.60f, 0.10f, 0.40f, 0.4f };
		auto lines = [&](float r) {
			bar(b, a + up, c + up, r);
			bar(b, c + up, d + up, r);
			bar(b, d + up, e + up, r);
		};
		lines(0.24f);
		shining(b, k ? V3{ 0.2f, 0.8f, 1.0f } : V3{ 1.0f, 0.2f, 0.75f }, [&] { lines(0.32f); });
	}

	// The block at the back.
	const float bx0 = -37.0f, bx1 = -26.2f, by0 = -29.4f, by1 = 20.3f, high = 51.6f;
	const Line behind = rect(bx0, bx1, by0, by1);
	const Tint blue = { 0.20f, 0.29f, 0.36f, 0.55f, 0.1f, Plaster }, rib = { 0.29f, 0.40f, 0.48f, 0.5f, 0.1f, Plaster }, orange = { 0.52f, 0.20f, 0.075f, 0.6f, 0.0f, Plaster }, brown = { 0.20f, 0.07f, 0.03f, 0.8f, 0.0f, Plaster }, pale = { 0.62f, 0.60f, 0.53f, 0.7f, 0.0f, Plaster };
	b.tint = blue;
	b.loft({ flat(behind, -0.3f), flat(behind, 36.4f) }, false, false);
	b.tint = pale;
	b.loft({ flat(behind, 36.0f), flat(grown(behind, 0.7f), 36.4f), flat(grown(behind, 0.7f), 40.6f), flat(behind, 41.0f) }, false, false);
	walled(b, behind, 40.8f, high, orange, dusty, rim, 1.6f, 1.4f);
	for (int i = 0; i < 4; ++i)
	{
		const WallSide s = sideOf(static_cast<Facing>(i), bx0, bx1, by0, by1);
		const V3 lift = s.out() * 0.03f;
		if (i == Front) // only its ends and its top show past the hall
		{
			tiled(b, { s.at(0.0f, 41.0f) + lift, s.at(4.4f, 41.0f) + lift, s.at(4.4f, high) + lift, s.at(0.0f, high) + lift }, s.right, 4.4f, 5.0f, orange, brown, 0.25f);
			continue;
		}
		tiled(b, { s.at(0.0f, 41.0f) + lift, s.at(s.width, 41.0f) + lift, s.at(s.width, high - 0.6f) + lift, s.at(0.0f, high - 0.6f) + lift }, s.right, 5.4f, 5.0f, orange, brown, 0.25f);
		const Stiff stiff(b);
		b.tint = rib;
		repeat(b, kUp * 1.7f, i == Back ? 15 : 20);
		b.plaque(s.at(s.width * 0.5f, i == Back ? 11.0f : 2.4f), s.right, kUp, s.width - 0.6f, 0.8f, 0.4f);
		b.use(rib);
	}
	const WallSide back = sideOf(Back, bx0, bx1, by0, by1);
	glaze(b, back, { { 9.6f, 5.6f }, { 36.4f, 5.6f } }, { 8.6f, 6.6f, 1, 2, chrome, dusk, 0.5f }, 1u, 2u);
	{
		const Stiff stiff(b);
		put(b, back, { { 2.6f, 6.4f }, { 17.6f, 6.4f }, { 23.0f, 6.4f }, { 28.4f, 6.4f }, { 46.6f, 6.4f } });
		b.tint = kGreyCase;
		b.turned(back.at(2.6f, 6.4f), back.at(2.6f, 6.4f, 1.0f), { { 0.0f, 2.0f }, { 1.0f, 2.0f }, { 1.0f, 1.6f }, { 0.4f, 1.6f } }, 12);
		b.tint = kBore;
		b.turned(back.at(2.6f, 6.4f, 0.3f), back.at(2.6f, 6.4f, 0.5f), { { 0.0f, 1.6f }, { 1.0f, 1.6f } }, 12);
		b.tint = kGrille;
		b.plaque(back.at(2.6f, 6.4f, 0.6f), back.right, kUp, 3.3f, 0.35f, 0.2f);
		b.plaque(back.at(2.6f, 6.4f, 0.6f), back.right, kUp, 0.35f, 3.3f, 0.2f);
		b.use(blue);
	}
	const Tint red = { 0.68f, 0.05f, 0.05f, 0.5f }, ochre = { 0.60f, 0.46f, 0.15f, 0.6f, 0.0f, Plaster }, navy = { 0.08f, 0.10f, 0.30f, 0.6f }, green = { 0.08f, 0.32f, 0.22f, 0.6f, 0.0f, Plaster };
	board(b, back.at(24.6f, 30.6f, 0.3f), back.right, kUp, { 11.6f, 36.0f, kSootBlack, green, red, "XCHZ", Neon, 1.1f });
	board(b, right.at(5.8f, 32.0f), right.right, kUp, { 7.6f, 26.0f, kSootBlack, green, red, "THB", Neon, 0.8f });
	board(b, right.at(5.6f, 11.0f), right.right, kUp, { 8.0f, 8.0f, ochre, { 0.42f, 0.10f, 0.05f, 0.7f, 0.0f, Plaster }, navy, "O", Lantern, 0.6f });
	hungOut(b, { -32.6f, -33.9f, 27.6f }, kRight, { 7.6f, 41.0f, ochre, { 0.34f, 0.25f, 0.06f, 0.7f, 0.0f, Plaster }, navy, "WXCTHO", Lantern, 0.35f });
	toast(b, "GLASSES APART", "GLOW APART", 6.6f, 0.0f, -25.9f);
	toast(b, "GLASSES TOGETHE", "GLOW TOGETHER", 5.4f, 0.17f, -25.9f);
	b.tint = kScaffold; // the rails the tubes hang on
	for (float z : { 34.0f, 44.8f })
		b.plaque({ 4.9f, y0, z }, kFore, kUp, 23.0f, 0.4f, 0.35f);

	// On the roof: a tower with its name in red, the great board, the machines.
	{
		const Ring foot = rectAt(10.0f, 20.6f, -22.6f, -4.0f, roof), head = rectAt(11.7f, 18.9f, -21.6f, -5.0f, 73.2f);
		for (int k : { 0, 2 })
			tiled(b, { foot[k], foot[k + 1], head[k + 1], head[k] }, foot[k + 1] - foot[k], 5.2f, 6.4f, purple, seam);
		b.tint = purple;
		++b.shape;
		b.face({ foot[1], foot[2], head[2], head[1] });
		b.face({ foot[3], foot[0], head[0], head[3] });
		b.tint = dusty;
		b.box(11.4f, 19.2f, -21.9f, -4.7f, 73.0f, 73.8f, 0.2f);
		b.tint = kGrille;
		for (float y : { -17.4f, -9.2f })
			b.plaque({ 15.3f, y, 73.8f }, kFore, kLeft, 4.0f, 4.6f, 0.3f, 0.1f);
		const V3 up = unit(V3{ -1.7f, 0.0f, 25.6f });
		board(b, { 19.75f, -13.3f, 60.5f }, kOnFront, up, { 15.4f, 23.6f, { 0.07f, 0.035f, 0.10f, 0.5f, 0.0f, Plaster }, { 0.70f, 0.66f, 0.70f, 0.5f, 0.0f, Plaster }, { 0.80f, 0.12f, 0.04f, 0.5f }, "HX", Neon, 0.5f });
		const V3 rise = unit(V3{ 1.7f, 0.0f, 25.6f });
		b.tint = kGreyCase; // louvres on its back, in three strips
		for (int k = -1; k <= 1; ++k)
			b.louvre({ 10.85f, -13.3f + 5.6f * static_cast<float>(k), 60.4f }, kOnBack, rise, 4.8f, 23.0f, 14, 0.4f);
	}
	const Tint lemon = { 0.62f, 0.56f, 0.09f, 0.6f, 0.0f, Plaster };
	hoarding(b, { -33.0f, -4.4f, 61.0f }, kOnBack, { 29.0f, 15.4f, lemon, { 0.24f, 0.27f, 0.10f, 0.7f, 0.0f, Plaster }, { 0.0f, 0.0f, 0.0f, 0.6f }, "", Lantern, 0.6f }, roof, 16.0f);
	{
		const V3 o = V3{ -33.75f, -4.4f, 61.0f };
		const Tint paint[3] = { { 0.62f, 0.06f, 0.03f, 0.6f }, { 0.12f, 0.14f, 0.10f, 0.6f }, { 0.62f, 0.66f, 0.62f, 0.6f } };
		const V3 neon[3] = { { 1.0f, 0.10f, 0.05f }, { 0.1f, 0.3f, 0.25f }, { 0.9f, 1.0f, 0.9f } };
		for (int k = 0; k < 3; ++k)
		{
			auto lines = [&](float up) {
				const V3 at = o + kAft * up;
				if (k == 0)
					writing(b, at - kUp * 3.6f, kOnBack, kUp, 27.0f, 5.4f, "FHOXCBT");
				else if (k == 1)
					writing(b, at + kUp * 5.4f, kOnBack, kUp, 26.0f, 2.6f, "kwompazgk");
				else // a mirrored ball
					for (int r = 0; r < 5; ++r)
						for (int c = 0; c < 5; ++c)
							if (std::abs(r - 2) + std::abs(c - 2) < 4)
								sheet(b, at + kOnBack * (-1.0f + 1.1f * static_cast<float>(c)) + kUp * (-0.6f + 1.05f * static_cast<float>(r)), kOnBack, kUp, 0.9f, 0.85f);
			};
			b.tint = paint[k];
			lines(0.0f);
			shining(b, neon[k], [&] { lines(0.08f); });
		}
	}
	b.tint = kDirtyConcrete;
	b.box(-15.4f, 1.8f, -9.0f, 4.0f, roof, roof + 5.4f, 0.3f);
	b.tint = kGreyCase;
	b.plaque({ -8.6f, -2.5f, roof + 5.4f }, kFore, kLeft, 7.6f, 9.8f, 0.4f, 0.1f);
	b.tint = kGrille;
	vent(b, -8.6f, -2.5f, roof + 5.7f, 6.6f, 8.8f, 6);
	b.tint = kBore;
	repeat(b, kLeft * 4.0f, 2);
	b.turned({ -1.4f, -4.4f, roof + 5.4f }, { -1.4f, -4.4f, roof + 6.2f }, { { 0.0f, 1.3f }, { 1.0f, 1.3f }, { 1.0f, 1.0f } }, 10);
	b.use(dusty);
	duct(b, { -3.0f, 4.0f, roof }, { -3.0f, 13.6f, roof }, 5.0f, 4.0f, kWhiteTin);
	b.tint = kGreyCase;
	for (float y : { -12.4f, -4.4f })
		b.box(-19.6f, -15.8f, y - 2.4f, y + 2.4f, roof, roof + 0.8f, 0.2f);
	vent(b, 18.4f, 8.0f, roof, 4.0f, 6.0f, 4);
	aerial(b, { -34.0f, 14.6f, 50.2f }, 8.0f);

	teamBand(b, rect(x0, x1, y0, y1), 47.4f, 2.0f, 1.5f);
	dugIn(b, bx0, x1 + 1.4f, by0, 44.8f, 0.0f);
	sandbags(b, { 21.0f, 2.0f, roof }, { 21.0f, 15.6f, roof });
	sandbags(b, { 18.0f, 15.6f, roof }, { 0.0f, 15.6f, roof });
	sandbags(b, { -20.0f, -22.4f, roof }, { 4.0f, -22.4f, roof });
	coils(b, { { 2.0f, 16.0f, roof + 0.2f }, { -22.0f, 16.0f, roof + 0.2f }, { -23.4f, -20.0f, roof + 0.2f } });
	flagOfTheirs(b, { 12.1f, 5.5f, roof });
}

// One bay of the electronics shop's windows: a tall pair of panes between two columns of four.
void showcase(Builder &b, const WallSide &s, float a0, float a1, float z0, float z1, uint32_t lamps)
{
	const Tint frame = { 0.09f, 0.17f, 0.21f, 0.5f, 0.0f, Plaster }, glass = { 0.42f, 0.51f, 0.55f, 0.09f }, grey = { 0.30f, 0.34f, 0.38f, 0.09f };
	b.tint = frame;
	const float w = a1 - a0, h = z1 - z0;
	b.plaque(s.at((a0 + a1) * 0.5f, (z0 + z1) * 0.5f), s.right, kUp, w, h, 0.25f);
	const Stiff stiff(b);
	const float from[4] = { 0.0f, 0.26f, 0.74f, 1.0f };
	for (int c = 0; c < 3; ++c)
	{
		const int rows = c == 1 ? 2 : 4;
		const float pw = w * (from[c + 1] - from[c]), ph = h / static_cast<float>(rows);
		Spots at;
		for (int r = 0; r < rows; ++r)
			at.push_back({ a0 + w * from[c] + pw * 0.5f, z0 + ph * (static_cast<float>(r) + 0.5f) });
		put(b, s, at);
		b.tint = c == 2 ? grey : glass;
		sheet(b, s.at(at[0].x, at[0].y, 0.31f), s.right, kUp, pw - 0.7f, ph - 0.6f);
		b.use(frame);
		if ((lamps >> c) & 1u)
		{
			put(b, s, at);
			shining(b, { 0.70f, 0.92f, 1.0f }, [&] { sheet(b, s.at(at[0].x, at[0].y, 0.36f), s.right, kUp, pw - 0.7f, ph - 0.6f); });
			b.use(frame);
		}
	}
	const Tint box[3] = { { 0.10f, 0.10f, 0.11f, 0.4f }, { 0.44f, 0.44f, 0.46f, 0.5f }, { 0.34f, 0.10f, 0.08f, 0.5f } }; // sets in the window
	for (int i = 0; i < 3; ++i)
	{
		b.tint = box[i];
		b.plaque(s.at(a0 + w * (0.34f + 0.16f * static_cast<float>(i)), z0 + 1.1f + 0.3f * static_cast<float>(i & 1), 0.32f), s.right, kUp, 1.7f, 1.2f + 0.5f * static_cast<float>(i & 1), 0.06f);
	}
}
// Two shops of lilac glass joined at a corner, a curved recess with the doors on one side, a six-sided tower on the other.
void electronics(Builder &b)
{
	begin(b);
	b.gives(25.0f, 22.0f, 17.0f);
	b.gives(-24.0f, -24.0f, 16.0f);
	b.gives(20.0f, -22.0f, 13.0f);
	const Line plan = { { 27.0f, 27.4f }, { -1.4f, 27.4f }, { -1.4f, 17.5f }, { -4.8f, 9.5f }, { -11.8f, 3.7f }, { -18.3f, 2.0f }, { -27.0f, 2.0f }, { -27.0f, -27.4f }, { 3.0f, -27.4f }, { 3.0f, -18.0f }, { 21.5f, -3.4f }, { 27.0f, -3.4f } };
	const Line tower = { { 9.3f, -0.3f }, { -0.2f, -9.5f }, { 3.5f, -22.7f }, { 16.4f, -26.0f }, { 26.2f, -16.6f }, { 22.5f, -3.7f } };
	const Tint lilac = { 0.44f, 0.42f, 0.60f, 0.6f, 0.0f, Plaster }, bars = { 0.60f, 0.57f, 0.64f, 0.5f, 0.0f, Plaster }, pane = { 0.40f, 0.395f, 0.55f, 0.14f }, paneTwo = { 0.45f, 0.45f, 0.62f, 0.14f }, deep = { 0.09f, 0.13f, 0.27f, 0.12f }, deepTwo = { 0.13f, 0.18f, 0.35f, 0.12f }, rose = { 0.45f, 0.38f, 0.52f, 0.14f }, stone = { 0.29f, 0.30f, 0.34f, 0.85f, 0.0f, Concrete }, gravel = { 0.50f, 0.44f, 0.345f, 0.95f, 0.0f, Deck }, frame = { 0.38f, 0.17f, 0.21f, 0.5f, 0.0f, Plaster };
	const Tint ink[4] = { { 0.74f, 0.74f, 0.74f, 0.5f }, { 0.08f, 0.58f, 0.76f, 0.5f }, { 0.72f, 0.06f, 0.05f, 0.5f }, { 0.78f, 0.72f, 0.06f, 0.5f } };
	const V3 cold = { 0.72f, 0.92f, 1.0f };
	walled(b, plan, -0.3f, 31.4f, lilac, gravel, stone, 2.0f, 1.8f);
	auto strip = [&](const WallSide &s, float z, int first) {
		b.tint = kSootBlack;
		b.plaque(s.at(s.width * 0.5f, z), s.right, kUp, s.width + 0.4f, 3.3f, 0.6f);
		if (s.width < 12.0f)
			return;
		const int n = s.width > 20.0f ? 2 : 1;
		for (int i = 0; i < n; ++i)
		{
			const V3 at = s.at(s.width * (static_cast<float>(i) + 0.5f) / static_cast<float>(n), z, 0.62f);
			auto name = [&](float up) { writing(b, at + s.out() * up, s.right, kUp, 11.6f, 2.7f, i ? "TXBOZ" : "ZOTHC"); };
			b.tint = ink[first + i];
			name(0.0f);
			shining(b, V3{ ink[first + i].r, ink[first + i].g, ink[first + i].b } * 1.3f, [&] { name(0.08f); });
		}
	};
	for (size_t i = 0; i < plan.size(); ++i)
	{
		if (i == 9u)
			continue; // (inside the tower)
		const WallSide s = wallOver(plan[i], plan[(i + 1u) % plan.size()]);
		const float w = s.width;
		curtain(b, s, 0.3f, w - 0.3f, 15.6f, 29.4f, std::max(static_cast<int>(w / 1.5f + 0.5f), 1), 7, bars, pane, paneTwo, static_cast<uint32_t>(i) * 7u, { 0.72f, 0.82f, 1.0f }, 0.26f);
		strip(s, 13.8f, 0);
		if (i >= 1u && i <= 5u) // the recess: doors in rosy frames
		{
			shop(b, s, 0.5f, w - 0.5f, 0.5f, 11.8f, w > 9.0f ? 3 : 2, i == 2u || i == 4u ? 1 : i == 1u || i == 3u ? 0 : -1, frame, cold, { 0.42f, 0.48f, 0.53f, 0.09f });
			continue;
		}
		strip(s, 1.5f, 2);
		if (w < 12.0f)
			showcase(b, s, 0.6f, w - 0.6f, 3.4f, 12.0f, 3u);
		else
		{
			showcase(b, s, 0.7f, w * 0.5f - 0.3f, 3.4f, 12.0f, static_cast<uint32_t>(5u + i));
			showcase(b, s, w * 0.5f + 0.3f, w - 0.7f, 3.4f, 12.0f, static_cast<uint32_t>(3u + i));
		}
	}

	// The tower.
	P2 mid = { 0.0f, 0.0f };
	for (P2 p : tower)
		mid = { mid.x + p.x / 6.0f, mid.y + p.y / 6.0f };
	auto inward = [&](float k) { Line l; for (P2 p : tower) l.push_back({ mid.x + (p.x - mid.x) * k, mid.y + (p.y - mid.y) * k }); return l; };
	b.tint = { 0.50f, 0.50f, 0.50f, 0.85f, 0.0f, Ground };
	b.plate(inward(1.16f), -0.3f, 0.5f, 0.15f);
	b.tint = lilac;
	b.loft({ flat(tower, 0.0f), flat(tower, 40.8f) }, false, false);
	walled(b, inward(0.72f), 47.0f, 49.0f, stone, gravel, stone, 1.4f, 1.5f);
	for (int i = 0; i < 6; ++i)
	{
		const WallSide s = wallOver(tower[i], tower[(i + 1) % 6]);
		const bool out = i >= 2 && i <= 4;
		curtain(b, s, 0.2f, s.width - 0.2f, out ? 30.4f : 29.6f, 40.6f, 9, 5, bars, pane, paneTwo, 90u + static_cast<uint32_t>(i), { 0.72f, 0.82f, 1.0f }, 0.26f);
		// The slope above, in dark glass, turn about rosy.
		const Ring low = flat(tower, 40.8f), high = flat(inward(0.72f), 48.2f);
		const V3 a = low[i], c = low[(i + 1) % 6], d = high[(i + 1) % 6], e = high[i];
		tiled(b, { a, c, d, e }, c - a, 1.8f, 1.8f, i == 0 || i == 5 ? rose : i & 1 ? deep : deepTwo, { 0.42f, 0.44f, 0.56f, 0.5f, 0.0f, Plaster }, 0.22f);
		if (i == 3) // a red mark on it, seen from the street's corner
		{
			const V3 right = unit(c - a), up = unit((d + e) - (a + c)), at = (a + c + d + e) * 0.25f + cross(right, up) * 0.35f;
			b.tint = ink[2];
			writing(b, at, right, up, 10.0f, 6.0f, "gX");
			shining(b, { 1.0f, 0.12f, 0.08f }, [&] { writing(b, at + cross(right, up) * 0.08f, right, up, 10.0f, 6.0f, "gX"); });
		}
		if (!out)
			continue;
		strip(s, 28.6f, 0);
		strip(s, 13.8f, 2);
		showcase(b, s, 0.5f, s.width - 0.5f, 15.6f, 26.8f, 5u);
		shop(b, s, 0.6f, s.width - 0.6f, 0.6f, 11.8f, 3, 1, frame, cold, { 0.42f, 0.48f, 0.53f, 0.09f });
	}
	b.tint = bars;
	for (P2 p : tower)
		bar(b, { p.x, p.y, 15.6f }, { p.x, p.y, 40.8f }, 0.32f);

	const float roof = 29.4f, high = 47.6f;
	rooflight(b, 6.0f, 21.2f, roof, 7.0f, 7.0f, 3.0f); // over the two halls
	rooflight(b, 15.6f, 21.2f, roof, 7.0f, 7.0f, 3.0f);
	rooflight(b, -17.4f, -5.4f, roof, 7.0f, 7.0f, 3.0f);
	rooflight(b, -8.0f, -5.4f, roof, 7.0f, 7.0f, 3.0f);
	cooler(b, -21.0f, -15.0f, -21.0f, -13.0f, roof, 3.6f);
	fans(b, { 2.6f, 4.6f, roof }, kLeft, 2, 4.0f, 3.6f);
	pipe(b, { { -15.0f, -17.0f, roof + 1.0f }, { -4.0f, -17.0f, roof + 1.0f }, { -4.0f, -12.0f, roof + 1.0f } }, 0.5f, 6);
	vent(b, 21.0f, 8.0f, roof, 4.0f, 4.0f, 4);
	cooler(b, 9.4f, 14.2f, -13.0f, -8.0f, high, 2.6f);
	rack(b, { 16.4f, -17.4f, high }, 7.0f, 6.0f, kFore);
	saucer(b, { 11.4f, -18.6f, high + 1.6f }, unit(V3{ 0.5f, -0.4f, 0.7f }), 2.2f);

	teamBand(b, plan, 26.8f, 2.0f, 1.6f);
	dugIn(b, -27.0f, 27.0f, -27.4f, 27.4f, 0.0f);
	sandbags(b, { 24.0f, 1.0f, roof }, { 24.0f, 24.0f, roof });
	sandbags(b, { -24.0f, -24.0f, roof }, { -24.0f, -2.0f, roof });
	sandbags(b, { -20.0f, -24.4f, roof }, { -2.0f, -24.4f, roof });
	coils(b, { { 21.0f, 25.0f, roof + 0.2f }, { 1.0f, 25.0f, roof + 0.2f } });
	flagOfTheirs(b, { 0.0f, 0.0f, 29.6f });
}

// A small sports car of nobody's make; its nose along x, its wheels on z = 0.
void coupe(Builder &b, Tint paint)
{
	const Tint dark = { 0.05f, 0.05f, 0.055f, 0.8f }, chrome = { 0.62f, 0.62f, 0.64f, 0.25f, 0.6f }, glass = { 0.16f, 0.20f, 0.25f, 0.08f };
	const float station[7][4] = { { -10.2f, 3.5f, 2.2f, 4.5f }, { -9.5f, 4.1f, 1.5f, 5.1f }, { -4.6f, 4.5f, 1.3f, 5.2f }, { 1.6f, 4.45f, 1.3f, 4.8f }, { 6.8f, 4.3f, 1.4f, 4.2f }, { 9.4f, 3.9f, 1.5f, 3.4f }, { 10.4f, 3.1f, 1.8f, 2.8f } };
	std::vector<Ring> hull;
	for (const float *s : station)
	{
		const float m = s[2] + (s[3] - s[2]) * 0.62f;
		hull.push_back({ { s[0], -s[1] * 0.94f, s[2] }, { s[0], s[1] * 0.94f, s[2] }, { s[0], s[1], m }, { s[0], s[1] * 0.84f, s[3] }, { s[0], -s[1] * 0.84f, s[3] }, { s[0], -s[1], m } });
	}
	b.tint = paint;
	b.block(hull);
	b.tint = glass;
	b.block({ { { -7.6f, -3.5f, 4.9f }, { 3.4f, -3.5f, 4.6f }, { 3.4f, 3.5f, 4.6f }, { -7.6f, 3.5f, 4.9f } }, { { -4.4f, -2.9f, 7.3f }, { -0.4f, -2.9f, 7.3f }, { -0.4f, 2.9f, 7.3f }, { -4.4f, 2.9f, 7.3f } } });
	b.tint = paint;
	b.box(-4.8f, -0.1f, -3.0f, 3.0f, 7.1f, 7.6f, 0.2f);
	for (float y : { -1.0f, 1.0f })
	{
		bar(b, { -7.5f, y * 3.5f, 5.0f }, { -4.5f, y * 2.9f, 7.3f }, 0.28f);
		bar(b, { 3.3f, y * 3.5f, 4.7f }, { -0.3f, y * 2.9f, 7.3f }, 0.28f);
		bar(b, { -2.4f, y * 3.6f, 5.0f }, { -2.6f, y * 2.95f, 7.3f }, 0.22f);
		b.tint = dark;
		for (float x : { -6.2f, 6.0f })
		{
			b.tint = dark;
			b.turned({ x, y * 2.9f, 1.75f }, { x, y * 4.62f, 1.75f }, { { 0.0f, 1.8f }, { 0.9f, 1.8f }, { 1.0f, 1.55f } }, 14);
			b.tint = chrome;
			b.turned({ x, y * 4.5f, 1.75f }, { x, y * 4.72f, 1.75f }, { { 0.0f, 1.15f }, { 1.0f, 0.95f } }, 10);
		}
		b.tint = { 0.80f, 0.79f, 0.70f, 0.15f };
		b.box(9.0f, 10.3f, y * 2.6f - 0.7f, y * 2.6f + 0.7f, 2.7f, 3.35f, 0.15f);
		b.tint = { 0.52f, 0.03f, 0.03f, 0.25f };
		b.box(-10.3f, -9.8f, y * 2.6f - 0.8f, y * 2.6f + 0.8f, 3.4f, 4.3f, 0.1f);
		b.tint = paint;
		b.box(0.8f, 1.8f, y * 4.6f - 0.55f, y * 4.6f + 0.55f, 4.9f, 5.5f, 0.15f);
	}
	b.tint = dark;
	b.box(9.6f, 10.55f, -1.7f, 1.7f, 1.9f, 2.6f, 0.1f);
	b.tint = paint;
	b.box(-10.0f, -8.6f, -3.6f, 3.6f, 5.9f, 6.2f, 0.1f);
	for (float y : { -2.8f, 2.8f })
		bar(b, { -9.2f, y, 5.0f }, { -9.2f, y, 6.0f }, 0.2f);
	b.tint = { 0.70f, 0.70f, 0.72f, 0.4f }; // two stripes over the bonnet
	for (float y : { -0.9f, 0.9f })
	{
		++b.shape;
		b.face({ { 3.6f, y - 0.35f, 4.72f }, { 6.8f, y - 0.35f, 4.27f }, { 6.8f, y + 0.35f, 4.27f }, { 3.6f, y + 0.35f, 4.72f } });
	}
}
// A dealer in cars: a white hall banded in green, pennants round its roof, a car on a turning stand under its corner.
void carDealer(Builder &b)
{
	begin(b);
	b.gives(18.0f, 22.0f, 15.0f);
	b.gives(-18.0f, -20.0f, 15.0f);
	const float x0 = -19.4f, x1 = 21.4f, y0 = -28.8f, y1 = 26.8f, top = 26.2f, roof = 24.6f;
	const Line hall = { { x1, -4.4f }, { x1, y1 }, { x0, y1 }, { x0, y0 }, { -3.0f, y0 }, { -3.0f, -4.4f } }, over = rect(x0, x1, y0, y1);
	const Tint white = { 0.64f, 0.63f, 0.63f, 0.75f, 0.0f, Plaster }, green = { 0.035f, 0.33f, 0.06f, 0.5f, 0.0f, Plaster }, grey = { 0.44f, 0.44f, 0.46f, 0.8f, 0.0f, Concrete }, frame = { 0.55f, 0.56f, 0.58f, 0.4f, 0.1f, Plaster }, pane = { 0.30f, 0.30f, 0.36f, 0.10f }, paneTwo = { 0.35f, 0.35f, 0.41f, 0.10f }, slabs = { 0.72f, 0.71f, 0.68f, 0.7f, 0.0f, Plaster }, gaps = { 0.33f, 0.31f, 0.25f, 0.9f, 0.0f, Plaster };
	tiled(b, rectAt(-21.6f, 23.2f, -31.0f, 28.8f, 0.5f), kFore, 3.6f, 3.6f, slabs, gaps, 0.24f);
	b.tint = slabs;
	b.loft({ rectAt(-21.6f, 23.2f, -31.0f, 28.8f, -0.4f), rectAt(-21.6f, 23.2f, -31.0f, 28.8f, 0.5f) }, false, false);
	b.tint = white;
	b.loft({ flat(hall, 0.0f), flat(hall, 16.6f) }, false, false);
	b.tint = grey;
	b.loft({ flat(grown(hall, 0.4f), 0.4f), flat(grown(hall, 0.4f), 2.2f), flat(hall, 2.5f) }, false, false);
	b.tint = white; // the upper floor juts out over the car
	++b.shape;
	b.face({ { -3.0f, y0, 15.8f }, { -3.0f, -4.4f, 15.8f }, { x1, -4.4f, 15.8f }, { x1, y0, 15.8f } });
	b.loft({ flat(over, 15.8f), flat(over, 25.2f) }, false, false);
	const Line eave = grown(over, 0.9f);
	walled(b, eave, 25.0f, top, green, { 0.60f, 0.575f, 0.49f, 0.92f, 0.0f, Deck, 0.50f, 0.46f, 0.37f }, green, top - roof, 1.9f);
	b.tint = green;
	b.loft({ flat(over, 24.6f), flat(eave, 25.0f) }, false, false);
	b.loft({ flat(over, 15.4f), flat(grown(over, 0.7f), 15.7f), flat(grown(over, 0.7f), 17.1f), flat(over, 17.4f) }, false, false);
	b.tint = { 0.46f, 0.46f, 0.47f, 0.7f, 0.0f, Plaster };
	b.box(-2.6f, x1 - 0.2f, y0 + 0.2f, -4.6f, 15.2f, 15.8f);
	lit(b, { 9.0f, -16.6f, 15.15f }, kLeft, kFore, 18.0f, 1.0f);
	lit(b, { 14.0f, -16.6f, 15.15f }, kLeft, kFore, 18.0f, 1.0f);
	const V3 cold = { 0.86f, 0.95f, 1.0f };
	for (size_t i = 0; i < hall.size(); ++i)
	{
		const WallSide s = wallOver(hall[i], hall[(i + 1u) % hall.size()]);
		curtain(b, s, 0.8f, s.width - 0.8f, 3.6f, 14.6f, static_cast<int>(s.width / 5.0f + 0.5f), 1, frame, pane, paneTwo, static_cast<uint32_t>(i) * 3u, cold, 0.5f);
	}
	const WallSide left = sideOf(Left, x0, x1, y0, y1), front = sideOf(Front, x0, x1, y0, y1);
	entrance(b, left, 21.6f, 18.0f, 10.4f, frame, white, 2.6f);
	{
		const Stiff stiff(b);
		b.tint = frame;
		repeat(b, left.right * 9.0f, 3);
		b.plaque(left.at(12.6f, 5.8f, 0.4f), left.right, kUp, 0.7f, 10.6f, 0.5f);
		b.use(frame);
	}
	const Tint blue = { 0.07f, 0.24f, 0.44f, 0.6f, 0.0f, Plaster }, straw = { 0.72f, 0.64f, 0.26f, 0.6f, 0.0f, Plaster };
	board(b, left.at(23.4f, 21.0f), left.right, kUp, { 33.0f, 7.0f, straw, blue, { 0.05f, 0.50f, 0.68f, 0.6f }, "XTHO", Lantern, 0.7f });
	board(b, front.at(15.4f, 21.0f), front.right, kUp, { 29.0f, 7.0f, straw, blue, { 0.64f, 0.10f, 0.04f, 0.6f }, "XTHO", Lantern, 0.7f });
	aircons(b, sideOf(Back, x0, x1, y0, y1), { { 12.0f, 21.4f }, { 40.0f, 21.4f } });

	b.tint = grey;
	b.box(-10.0f, -1.0f, 6.6f, 21.4f, roof, roof + 3.6f, 0.3f);
	b.tint = kWhiteTin;
	for (float y : { 10.2f, 17.8f })
		b.plaque({ -5.4f, y, roof + 3.6f }, kFore, kLeft, 7.4f, 6.2f, 0.3f, 0.1f);
	fans(b, { -12.4f, 14.0f, roof }, kLeft, 3, 4.4f, 3.6f, kGreyCase);
	duct(b, { -5.6f, 6.6f, roof }, { -5.6f, -7.6f, roof }, 4.4f, 3.4f, kWhiteTin);
	vent(b, 12.0f, 17.0f, roof, 4.0f, 4.0f, 4);
	mended(b, { { 10.0f, -14.0f }, { 14.0f, 4.0f }, { -12.0f, -20.0f } }, roof, 6.0f, { 0.53f, 0.50f, 0.41f, 0.92f, 0.0f, Deck });

	// Pennants on wires between four poles.
	{
		const Aside aside(b);
		b.on("ROOF FLAGS", "ROOF FLAGS", "ROOF FLAGS");
		const float px0 = -18.5f, px1 = 19.7f, py0 = -27.5f, py1 = 25.4f, h = 34.0f;
		const V3 pole[4] = { { px1, py0, 0.0f }, { px1, py1, 0.0f }, { px0, py1, 0.0f }, { px0, py0, 0.0f } };
		const Tint cloth[7] = { { 0.55f, 0.04f, 0.16f, 0.8f }, { 0.04f, 0.42f, 0.08f, 0.8f }, { 0.55f, 0.04f, 0.42f, 0.8f }, { 0.58f, 0.52f, 0.05f, 0.8f }, { 0.05f, 0.42f, 0.55f, 0.8f }, { 0.22f, 0.07f, 0.52f, 0.8f }, { 0.05f, 0.16f, 0.60f, 0.8f } };
		int n = 0;
		for (int i = 0; i < 4; ++i)
		{
			b.tint = kWhiteTin;
			bar(b, pole[i] + kUp * 25.8f, pole[i] + kUp * h, 0.32f);
			const V3 a = pole[i] + kUp * (h - 0.4f), c = pole[(i + 1) % 4] + kUp * (h - 0.4f), way = unit(c - a);
			const int count = i & 1 ? 9 : 12;
			V3 last = a;
			for (int k = 1; k <= count; ++k)
			{
				const float t = static_cast<float>(k) / static_cast<float>(count), sag = 4.0f * t * (1.0f - t);
				const V3 next = a + (c - a) * t - kUp * (1.4f * sag);
				b.tint = kGreyCase;
				bar(b, last, next, 0.14f);
				b.tint = cloth[n++ % 7];
				const V3 m = (last + next) * 0.5f - kUp * 0.1f, out = cross(way, kUp) * (n & 1 ? 0.35f : -0.25f);
				b.block({ { m - way * 1.15f, m + way * 1.15f, m + way * 1.15f + out * 0.2f, m - way * 1.15f + out * 0.2f }, { m - way * 0.12f - kUp * 3.7f + out, m + way * 0.12f - kUp * 3.7f + out, m + way * 0.12f - kUp * 3.7f + out * 1.2f, m - way * 0.12f - kUp * 3.7f + out * 1.2f } });
				last = next;
			}
		}
	}
	// The stand that turns, and the car on it.
	{
		const Aside aside(b);
		const float cx = 19.6f, cy = -27.8f;
		b.on("TURNTABLE", "TURNTABLE", "TURNTABLE");
		const Line disc = around(cx, cy, 11.6f, 8), foot = around(cx, cy, 12.0f, 8);
		b.tint = { 0.05f, 0.42f, 0.55f, 0.5f, 0.0f, Plaster };
		b.plate(foot, 1.0f, 2.2f, 0.1f);
		b.tint = white;
		b.plate(disc, 2.2f, 5.8f, 0.15f);
		b.tint = { 0.62f, 0.65f, 0.66f, 0.4f, 0.0f, Plaster };
		b.plate(foot, 5.8f, 6.4f, 0.15f);
		b.tint = { 0.42f, 0.53f, 0.56f, 0.35f, 0.0f, Plaster };
		b.plate(around(cx, cy, 9.0f, 24), 6.3f, 6.5f);
		for (P2 p : around(cx, cy, 10.2f, 8))
		{
			b.tint = kGrille;
			b.box(p.x - 0.7f, p.x + 0.7f, p.y - 0.7f, p.y + 0.7f, 6.4f, 6.6f);
			b.tint = { 0.80f, 0.70f, 0.18f, 0.3f };
			b.box(p.x - 0.45f, p.x + 0.45f, p.y - 0.45f, p.y + 0.45f, 6.5f, 6.75f);
		}
		b.on("SPORTS CAR", "SPORTS CAR", "SPORTS CAR");
		const V3 nose = unit(V3{ -0.66f, -0.75f, 0.0f });
		b.ax = nose;
		b.ay = cross(kUp, nose);
		b.origin = { 20.1f, cy, 6.5f };
		coupe(b, { 0.045f, 0.065f, 0.19f, 0.18f, 0.2f });
	}

	teamBand(b, over, 18.8f, 1.9f, 1.4f);
	dugIn(b, x0, x1 + 1.0f, y0, y1 + 1.0f, 0.0f);
	sandbags(b, { 17.0f, -4.0f, roof }, { 17.0f, 22.6f, roof });
	sandbags(b, { -16.0f, -24.6f, roof }, { -16.0f, -4.0f, roof });
	sandbags(b, { -10.0f, -25.0f, roof }, { 12.0f, -25.0f, roof });
	coils(b, { { 14.0f, 24.0f, roof + 0.2f }, { -14.0f, 24.0f, roof + 0.2f } });
	flagOfTheirs(b, { 5.1f, -1.2f, 24.8f });
}

// ---- Towers ----

// The same chance each time for the same place.
uint32_t diced(int c, int r, uint32_t seed)
{
	uint32_t h = static_cast<uint32_t>(r) * 0x9e3779b1u + static_cast<uint32_t>(c) * 0x85ebca77u + seed * 0xc2b2ae3du;
	h = (h ^ (h >> 15)) * 0x2c1b3c6du;
	h = (h ^ (h >> 12)) * 0x297a2d39u;
	return (h ^ (h >> 15)) >> 8;
}
// Sheets side by side over a stretch of wall, none larger than w by h: a large wall falls in with them as it should, for few triangles.
void cells(Builder &b, const WallSide &s, float a0, float a1, float z0, float z1, float w, float h, float off, bool alike = true)
{
	const Stiff stiff(b);
	const int across = std::max(static_cast<int>(std::ceil((a1 - a0) / w - 0.01f)), 1), up = std::max(static_cast<int>(std::ceil((z1 - z0) / h - 0.01f)), 1);
	const float dx = (a1 - a0) / static_cast<float>(across), dz = (z1 - z0) / static_cast<float>(up);
	if (!alike) // each with its own dirt and shade
	{
		for (int r = 0; r < up; ++r)
			for (int c = 0; c < across; ++c)
				sheet(b, s.at(a0 + dx * (static_cast<float>(c) + 0.5f), z0 + dz * (static_cast<float>(r) + 0.5f), off), s.right, kUp, dx, dz);
		return;
	}
	b.stamps.clear();
	for (int r = 0; r < up; ++r)
		for (int c = 0; c < across; ++c)
			b.stamps.push_back({ b.part, b.turnedTo(s.right * (dx * static_cast<float>(c)) + kUp * (dz * static_cast<float>(r))) });
	sheet(b, s.at(a0 + dx * 0.5f, z0 + dz * 0.5f, off), s.right, kUp, dx, dz);
	b.use(b.tint);
}
// A wide floor laid in squares; what lies past its rim is cut away.
void floored(Builder &b, const Line &plan, float z, float size, Tint tint)
{
	const Stiff stiff(b);
	b.tint = tint;
	P2 lo = plan[0], hi = plan[0];
	for (P2 p : plan)
	{
		lo = { std::min(lo.x, p.x), std::min(lo.y, p.y) };
		hi = { std::max(hi.x, p.x), std::max(hi.y, p.y) };
	}
	const int nx = std::max(static_cast<int>((hi.x - lo.x) / size + 0.5f), 1), ny = std::max(static_cast<int>((hi.y - lo.y) / size + 0.5f), 1);
	const float dx = (hi.x - lo.x) / static_cast<float>(nx), dy = (hi.y - lo.y) / static_cast<float>(ny);
	for (int i = 0; i < nx; ++i)
		for (int j = 0; j < ny; ++j)
		{
			const float x = lo.x + dx * static_cast<float>(i), y = lo.y + dy * static_cast<float>(j);
			const float side[4][3] = { { 1.0f, 0.0f, -x }, { -1.0f, 0.0f, x + dx }, { 0.0f, 1.0f, -y }, { 0.0f, -1.0f, y + dy } };
			Line cell = plan;
			for (const float *e : side)
			{
				Line kept;
				for (size_t k = 0; k < cell.size(); ++k)
				{
					const P2 v = cell[k], w = cell[(k + 1u) % cell.size()];
					const float in = e[0] * v.x + e[1] * v.y + e[2], next = e[0] * w.x + e[1] * w.y + e[2];
					if (in >= -0.001f)
						kept.push_back(v);
					if ((in > 0.001f && next < -0.001f) || (in < -0.001f && next > 0.001f))
						kept.push_back({ v.x + (w.x - v.x) * in / (in - next), v.y + (w.y - v.y) * in / (in - next) });
				}
				cell = kept;
				if (cell.size() < 3u)
					break;
			}
			if (cell.size() < 3u)
				continue;
			++b.shape;
			b.face(flat(cell, z));
		}
}
// Walls, a sunk roof and its rim, for a large house: as walled(), in pieces that bend well.
void housed(Builder &b, const Line &plan, float z0, float z1, Tint wall, Tint roof, Tint cap, float sink, float thick)
{
	b.tint = wall;
	for (size_t e = 0; e < plan.size(); ++e)
	{
		const WallSide s = wallOver(plan[e], plan[(e + 1u) % plan.size()]);
		cells(b, s, 0.0f, s.width, z0, z1 - 0.7f, 14.0f, 16.0f, 0.0f, false);
	}
	b.tint = cap;
	belt(b, plan, { { 0.0f, z1 - 0.8f }, { 0.45f, z1 - 0.7f }, { 0.45f, z1 }, { -thick, z1 }, { -thick, z1 - sink } });
	floored(b, grown(plan, -thick), z1 - sink, 14.0f, roof);
}
// Panes in rows and columns on a wall. pick(column, row): which of the tones, or -1 for none; a few of those below `glass` are lit.
template <class F> void panes(Builder &b, const WallSide &s, P2 first, P2 step, P2 size, int across, int up, float off, const std::vector<Tint> &tones, int glass, uint32_t seed, V3 lamp, F pick, uint32_t lamps = 6u)
{
	const Stiff stiff(b);
	std::vector<Spots> at(tones.size() + 1u);
	for (int r = 0; r < up; ++r)
		for (int c = 0; c < across; ++c)
		{
			const int tone = pick(c, r);
			if (tone < 0)
				continue;
			const P2 p = { first.x + step.x * static_cast<float>(c), first.y + step.y * static_cast<float>(r) };
			at[static_cast<size_t>(tone)].push_back(p);
			const uint32_t dice = diced(c + 71, r + 13, seed);
			if (tone < glass && dice % 23u < lamps)
				at.back().push_back(p);
		}
	auto row = [&](const Spots &spots) {
		b.stamps.clear();
		for (P2 p : spots)
			b.stamps.push_back({ b.part, b.turnedTo(s.right * (p.x - spots[0].x) + kUp * (p.y - spots[0].y)) });
	};
	for (size_t k = 0; k < tones.size(); ++k)
		if (!at[k].empty())
		{
			row(at[k]);
			b.tint = tones[k];
			sheet(b, s.at(at[k][0].x, at[k][0].y, off), s.right, kUp, size.x, size.y);
			b.use(tones[k]);
		}
	if (!at.back().empty())
	{
		row(at.back());
		shining(b, lamp, [&] { sheet(b, s.at(at.back()[0].x, at.back()[0].y, off + 0.04f), s.right, kUp, size.x, size.y); });
		b.use(tones[0]);
	}
}
// A bank: a tower of eight sides with two deep notches, bands of pale and of dark glass, on a low hall with cut corners.
void bankTower(Builder &b)
{
	begin(b);
	b.gives(46.0f, 34.0f, 20.0f);
	b.gives(-34.0f, -30.0f, 22.0f);
	b.gives(24.0f, -24.0f, 16.0f);
	const Line hall = { { 50.0f, -24.6f }, { 50.0f, 40.0f }, { -50.0f, 40.0f }, { -50.0f, -24.6f }, { -34.6f, -40.0f }, { 34.6f, -40.0f } };
	const Line tower = { { 25.4f, 6.2f }, { 37.8f, 11.1f }, { 15.4f, 29.4f }, { -15.4f, 29.4f }, { -37.8f, 11.1f }, { -25.6f, 6.2f }, { -25.6f, -6.2f }, { -37.8f, -11.1f }, { -15.4f, -29.4f }, { 15.4f, -29.4f }, { 37.8f, -11.1f }, { 25.4f, -6.2f } };
	const Tint stone = { 0.42f, 0.395f, 0.365f, 0.85f, 0.0f, Concrete }, cap = { 0.62f, 0.585f, 0.565f, 0.7f, 0.0f, Concrete }, teal = { 0.115f, 0.215f, 0.255f, 0.9f, 0.0f, Deck }, dark = { 0.085f, 0.125f, 0.125f, 0.35f, 0.0f, Plaster }, line = { 0.035f, 0.045f, 0.045f, 0.5f, 0.0f, Plaster }, pale = { 0.50f, 0.555f, 0.555f, 0.09f }, rosy = { 0.52f, 0.50f, 0.50f, 0.09f }, dusk = { 0.36f, 0.42f, 0.44f, 0.09f }, bars = { 0.27f, 0.285f, 0.28f, 0.5f, 0.0f, Plaster }, edge = { 0.17f, 0.245f, 0.25f, 0.6f, 0.0f, Plaster };
	const V3 cold = { 0.80f, 0.93f, 1.0f };
	walled(b, hall, -0.3f, 15.6f, stone, teal, cap, 1.8f, 2.2f);
	b.tint = cap;
	b.loft({ flat(hall, 12.6f), flat(grown(hall, 1.0f), 13.4f), flat(grown(hall, 1.0f), 15.0f), flat(hall, 15.8f) }, false, false);
	b.tint = { 0.30f, 0.28f, 0.26f, 0.85f, 0.0f, Concrete };
	b.loft({ flat(grown(hall, 0.5f), -0.3f), flat(grown(hall, 0.5f), 1.0f), flat(hall, 1.2f) }, false, false);
	const Tint frame = { 0.55f, 0.52f, 0.50f, 0.5f, 0.0f, Plaster }, mauve = { 0.25f, 0.225f, 0.28f, 0.10f }, mauveTwo = { 0.30f, 0.275f, 0.33f, 0.10f };
	for (size_t i = 0; i < hall.size(); ++i)
	{
		const WallSide s = wallOver(hall[i], hall[(i + 1u) % hall.size()]);
		const float w = s.width;
		const uint32_t seed = static_cast<uint32_t>(i);
		if (w < 30.0f) // the cut corners are the ways in
		{
			shop(b, s, 1.6f, w - 1.6f, 0.4f, 10.6f, 4, seed & 1u ? 1 : 2, frame, { 1.0f, 0.88f, 0.62f }, { 0.26f, 0.15f, 0.17f, 0.10f });
			lit(b, s.at(w * 0.5f, 11.6f, 0.3f), s.right, kUp, w * 0.7f, 0.5f);
			continue;
		}
		// Small windows in twos between tall glass, the widest in the middle.
		const float k = w / 100.0f;
		const Spots small = { { 6.6f * k, 7.2f }, { 28.0f * k, 7.2f }, { 73.0f * k, 7.2f }, { 94.4f * k, 7.2f } };
		glaze(b, s, small, { 8.4f * std::max(k, 0.78f), 6.6f, 1, 1, frame, mauve, 0.6f }, 0x5u << (i & 1u), 0x2u);
		nailed(b, s, small, 7.6f * std::max(k, 0.78f), 6.6f, 0x9u);
		curtain(b, s, 11.8f * k, 22.6f * k, 1.4f, 11.6f, 4, 1, frame, mauve, mauveTwo, seed + 1u, cold, 0.4f);
		curtain(b, s, 77.8f * k, 88.6f * k, 1.4f, 11.6f, 4, 1, frame, mauveTwo, mauve, seed + 2u, cold, 0.4f);
		curtain(b, s, 35.0f * k, 66.0f * k, 1.4f, 11.6f, static_cast<int>(8.0f * k + 1.5f), 1, frame, mauveTwo, mauve, seed + 5u, cold, 0.4f);
		b.tint = stone;
		for (float a : { 1.0f, 33.2f * k, 67.8f * k, w - 1.0f })
			b.plaque(s.at(a, 6.6f), s.right, kUp, 1.6f, 12.4f, 0.7f, 0.15f);
	}
	b.tint = dark;
	b.loft({ flat(tower, 13.6f), flat(tower, 95.6f) }, false, false);
	walled(b, tower, 95.4f, 97.8f, edge, { 0.335f, 0.32f, 0.31f, 0.92f, 0.0f, Concrete }, edge, 1.6f, 1.4f);
	for (size_t i = 0; i < tower.size(); ++i)
	{
		const WallSide s = wallOver(tower[i], tower[(i + 1u) % tower.size()]);
		const int n = static_cast<int>(s.width / 2.5f + 0.5f);
		const float step = (s.width - 0.6f) / static_cast<float>(n);
		b.tint = bars;
		repeat(b, kUp * 11.35f, 7);
		sheet(b, s.at(s.width * 0.5f, 21.6f, 0.25f), s.right, kUp, s.width + 0.2f, 6.7f);
		b.use(line);
		const uint32_t seed = 11u + static_cast<uint32_t>(i);
		panes(b, s, { 0.3f + step * 0.5f, 21.6f }, { step, 11.35f }, { step - 0.32f, 6.0f }, n, 7, 0.34f, { pale, rosy, dusk }, 3, seed, cold, [&](int c, int r) { const uint32_t d = diced(c / 2, r, seed); return d % 7u < 4u ? 0 : d % 7u < 6u ? 1 : 2; });
		// Joints in the dark bands.
		const Stiff stiff(b);
		b.stamps.clear();
		for (int r = 0; r < 7; ++r)
			for (int c = 1; c < n; ++c)
				b.stamps.push_back({ b.part, b.turnedTo(s.right * (step * static_cast<float>(c)) + kUp * (11.35f * static_cast<float>(r))) });
		b.tint = line;
		sheet(b, s.at(0.3f, 27.2f, 0.06f), s.right, kUp, 0.26f, 4.4f);
		b.use(line);
	}
	{
		const Stiff stiff(b);
		b.tint = edge;
		for (P2 p : tower)
		{
			repeat(b, kUp * 16.4f, 5);
			bar(b, { p.x, p.y, 13.8f }, { p.x, p.y, 30.2f }, 0.35f);
		}
		b.use(edge);
	}

	const float roof = 96.2f;
	b.tint = kDirtyConcrete; // the lifts' house
	b.box(3.0f, 16.0f, -21.0f, -1.6f, roof, roof + 7.6f, 0.3f);
	b.tint = kGreyCase;
	b.plaque({ 9.6f, -6.8f, roof + 7.6f }, kFore, kLeft, 10.4f, 8.4f, 0.4f, 0.1f);
	vent(b, 9.6f, -6.8f, roof + 7.9f, 9.0f, 7.0f, 7);
	b.tint = kBore;
	repeat(b, kFore * 3.6f, 2);
	b.turned({ 7.8f, -17.0f, roof + 7.6f }, { 7.8f, -17.0f, roof + 8.6f }, { { 0.0f, 1.3f }, { 1.0f, 1.3f }, { 1.0f, 1.0f } }, 10);
	b.use(edge);
	door(b, { 3.0f, -6.0f, roof }, kOnBack, 3.0f, 5.6f, kGreyCase);
	fans(b, { -2.2f, -13.4f, roof }, kFore, 2, 4.6f, 4.0f, kGreyCase);
	duct(b, { -7.0f, -13.4f, roof }, { -7.0f, -3.0f, roof }, 4.4f, 3.6f, kWhiteTin);
	rooflight(b, -10.0f, 14.2f, roof, 9.6f, 5.2f, 3.0f);
	rooflight(b, -10.0f, 20.0f, roof, 9.6f, 5.2f, 3.0f);
	cooler(b, 40.0f, 46.0f, 18.0f, 30.0f, 13.8f, 4.0f);
	fans(b, { -41.0f, 24.0f, 13.8f }, kLeft, 3, 5.0f, 4.0f, kGreyCase);
	vent(b, 42.0f, -14.0f, 13.8f, 5.0f, 8.0f, 6);
	mended(b, { { 30.0f, 32.0f }, { -30.0f, 33.0f }, { 42.0f, 6.0f }, { -42.0f, -14.0f }, { 4.0f, -35.0f } }, 13.8f, 7.0f, { 0.15f, 0.25f, 0.285f, 0.9f, 0.0f, Deck });
	rack(b, { 20.0f, 10.0f, roof }, 9.0f, 7.0f, kFore);
	saucer(b, { 24.0f, 0.0f, roof + 2.0f }, unit(V3{ 0.6f, 0.3f, 0.7f }), 2.8f);

	teamBand(b, tower, 95.4f, 2.4f, 1.6f);
	dugIn(b, -50.0f, 50.0f, -40.0f, 40.0f, 0.0f);
	for (float y : { -34.0f, 34.6f })
		sandbags(b, { -16.0f, y, 13.8f }, { 16.0f, y, 13.8f });
	sandbags(b, { 45.0f, -10.0f, 13.8f }, { 45.0f, 14.0f, 13.8f });
	sandbags(b, { 10.0f, 25.6f, roof }, { -12.0f, 25.6f, roof });
	sandbags(b, { -12.0f, -25.6f, roof }, { 12.0f, -25.6f, roof });
	flagOfTheirs(b, { 0.0f, 3.9f, 96.4f });
}

// White panels on a frame, ribbons of blue panes that step round the walls; a corner cut off at each side of the front.
void smallOffice(Builder &b)
{
	begin(b);
	b.gives(16.0f, 16.0f, 15.0f);
	b.gives(-18.0f, -14.0f, 15.0f);
	const Line plan = { { 26.6f, -8.7f }, { 26.6f, 8.7f }, { 16.6f, 17.4f }, { -20.4f, 17.4f }, { -20.4f, -17.4f }, { 16.6f, -17.4f } };
	const Line foot = { { 21.4f, -7.0f }, { 21.4f, 7.0f }, { 12.4f, 14.0f }, { 12.4f, 17.4f }, { -20.4f, 17.4f }, { -20.4f, -17.4f }, { 12.4f, -17.4f }, { 12.4f, -14.0f } };
	const Tint white = { 0.555f, 0.54f, 0.525f, 0.75f, 0.0f, Plaster }, seam = { 0.36f, 0.35f, 0.335f, 0.85f, 0.0f, Plaster }, sand = { 0.50f, 0.435f, 0.335f, 0.92f, 0.0f, Concrete }, raw = { 0.36f, 0.34f, 0.32f, 0.92f, 0.0f, Concrete }, frame = { 0.40f, 0.42f, 0.42f, 0.4f, 0.0f, Plaster }, blue = { 0.315f, 0.34f, 0.44f, 0.09f }, blueTwo = { 0.36f, 0.37f, 0.46f, 0.09f }, mauve = { 0.36f, 0.32f, 0.355f, 0.09f };
	const V3 cold = { 0.82f, 0.92f, 1.0f }, warm = { 1.0f, 0.86f, 0.6f };
	b.tint = { 0.46f, 0.44f, 0.41f, 0.9f, 0.0f, Concrete };
	b.plate({ { 27.8f, -8.9f }, { 27.8f, 8.9f }, { 16.6f, 17.9f }, { 10.0f, 17.9f }, { 10.0f, -17.9f }, { 16.6f, -17.9f } }, -0.3f, 1.0f, 0.2f);
	b.tint = white;
	b.loft({ flat(foot, -0.3f), flat(foot, 13.0f) }, false, false);
	++b.shape; // the soffit over the way in
	Ring under = flat(plan, 11.4f);
	std::reverse(under.begin(), under.end());
	b.face(under);
	b.loft({ flat(plan, 11.4f), flat(plan, 62.0f) }, false, false);
	walled(b, plan, 61.8f, 63.2f, white, sand, { 0.55f, 0.51f, 0.43f, 0.85f, 0.0f, Concrete }, 1.2f, 1.0f);
	const float low[4] = { 17.2f, 28.8f, 41.0f, 53.0f };
	for (size_t i = 0; i < plan.size(); ++i)
	{
		const WallSide s = wallOver(plan[i], plan[(i + 1u) % plan.size()]);
		const float w = s.width;
		const int n = std::max(static_cast<int>(w / 4.9f + 0.5f), 1);
		const float step = w / static_cast<float>(n);
		const Ring all = { s.at(0.0f, 11.4f, 0.03f), s.at(w, 11.4f, 0.03f), s.at(w, 61.8f, 0.03f), s.at(0.0f, 61.8f, 0.03f) };
		tiled(b, all, s.right, step, 6.0f, white, seam, 0.22f);
		for (int f = 0; f < 4; ++f)
		{
			int c0 = 0, c1 = n;
			if (i == 2u) // on the flanks they climb towards the front
			{
				c0 = f == 0 ? 2 : f == 1 ? 1 : 0;
				c1 = f == 3 ? 3 : c0 + 4;
			}
			if (i == 4u)
			{
				c1 = f == 0 ? n - 2 : f == 1 ? n - 1 : n;
				c0 = f == 3 ? n - 3 : c1 - 4;
			}
			curtain(b, s, step * static_cast<float>(c0) + 0.15f, step * static_cast<float>(c1) - 0.15f, low[f], low[f] + 6.4f, c1 - c0, 1, frame, i == 1u || i == 5u ? mauve : blue, blueTwo, static_cast<uint32_t>(i * 9u) + static_cast<uint32_t>(f), cold, 0.4f);
		}
	}
	const Tint wood = { 0.30f, 0.13f, 0.075f, 0.7f, 0.0f, Plaster }, pink = { 0.36f, 0.30f, 0.32f, 0.09f };
	for (int i : { 0, 1, 7 })
	{
		const WallSide s = wallOver(foot[static_cast<size_t>(i)], foot[static_cast<size_t>(i + 1) % foot.size()]);
		shop(b, s, 0.6f, s.width - 0.6f, 1.0f, 10.8f, 3, i == 1 ? 1 : -1, frame, warm, pink);
	}
	const WallSide left = sideOf(Left, -20.4f, 16.6f, -17.4f, 17.4f), right = sideOf(Right, -20.4f, 16.6f, -17.4f, 17.4f), back = sideOf(Back, -20.4f, 16.6f, -17.4f, 17.4f);
	for (int i = 0; i < 2; ++i)
	{
		const WallSide s = i ? right : left;
		const float a0 = i ? 3.6f : 5.4f;
		shop(b, s, a0, a0 + 28.0f, 0.6f, 9.6f, 6, -1, frame, warm, pink);
		b.tint = wood;
		b.plaque(s.at(a0 + 14.0f, 10.3f), s.right, kUp, 29.0f, 1.1f, 0.7f, 0.15f);
		aircons(b, s, i ? Spots{ { 6.0f, 37.0f }, { 12.0f, 49.6f } } : Spots{ { 31.0f, 37.0f }, { 24.6f, 49.6f } });
	}
	// The yard side: a roof over the shutter, with a sign across its brow.
	{
		const Line brow = { { -20.2f, 17.4f }, { -23.0f, 13.6f }, { -24.4f, 13.6f }, { -24.4f, -13.6f }, { -23.0f, -13.6f }, { -20.2f, -17.4f } };
		b.tint = { 0.27f, 0.235f, 0.20f, 0.8f, 0.0f, Plaster };
		b.plate(brow, 11.6f, 17.8f);
		b.tint = sand;
		b.block({ flat(brow, 17.8f), flat({ { -20.2f, 17.4f }, { -20.3f, 13.6f }, { -20.4f, 13.6f }, { -20.4f, -13.6f }, { -20.3f, -13.6f }, { -20.2f, -17.4f } }, 20.6f) });
		const WallSide face = { { -24.4f, 13.6f, 0.0f }, back.right, 27.2f };
		board(b, face.at(13.6f, 14.7f), face.right, kUp, { 27.0f, 5.6f, { 0.60f, 0.58f, 0.50f, 0.6f, 0.0f, Plaster }, seam, { 0.0f, 0.0f, 0.0f, 0.6f }, "", Lantern, 0.4f });
		const Tint ink[2] = { { 0.60f, 0.05f, 0.05f, 0.6f }, { 0.14f, 0.12f, 0.50f, 0.6f } };
		for (int k = 0; k < 2; ++k)
		{
			auto name = [&](float up) { writing(b, face.at(k ? 19.4f : 7.0f, 14.7f, 0.5f + up), face.right, kUp, 10.6f, 4.2f, k ? "XOTF" : "HXTB"); };
			b.tint = ink[k];
			name(0.0f);
			shining(b, { ink[k].r, ink[k].g, ink[k].b }, [&] { name(0.08f); });
		}
		shutter(b, back.at(17.4f, 0.3f), back.right, 24.0f, 10.8f, { 0.33f, 0.34f, 0.35f, 0.5f, 0.1f, Plaster });
		for (float a : { 2.7f, 32.1f }) // bills beside it
			board(b, back.at(a, 5.6f), back.right, kUp, { 4.0f, 9.0f, { 0.07f, 0.22f, 0.21f, 0.6f, 0.0f, Plaster }, kSootBlack, { 0.62f, 0.30f, 0.30f, 0.6f }, "gW", Lantern, 0.3f });
		lit(b, back.at(17.4f, 11.3f, 2.6f), back.right, back.out(), 20.0f, 0.8f);
	}
	// A screen of raw concrete round the roof's machines.
	const float roof = 62.0f;
	const Line screen = rect(-19.4f, 19.6f, -12.0f, 12.0f);
	tray(b, screen, roof, 8.0f, raw, sand, 0.8f);
	{
		const Stiff stiff(b);
		b.tint = { 0.29f, 0.275f, 0.26f, 0.92f, 0.0f, Concrete };
		for (int i = 0; i < 4; ++i)
		{
			const WallSide s = sideOf(static_cast<Facing>(i), -19.4f, 19.6f, -12.0f, 12.0f);
			const int n = static_cast<int>(s.width / 3.0f);
			repeat(b, s.right * (s.width / static_cast<float>(n)), n);
			b.plaque(s.at(s.width * 0.5f / static_cast<float>(n), roof + 4.0f), s.right, kUp, 0.5f, 7.6f, 0.35f);
			b.use(raw);
		}
	}
	rooflight(b, 8.0f, 5.8f, roof, 6.4f, 5.6f, 2.6f);
	rooflight(b, 0.6f, 5.8f, roof, 6.4f, 5.6f, 2.6f);
	fans(b, { -7.6f, -6.6f, roof }, kFore, 3, 5.4f, 5.0f);
	vent(b, -13.0f, 6.0f, roof, 4.0f, 4.0f, 4);
	aerial(b, { -16.4f, -9.0f, roof }, 12.0f);

	teamBand(b, plan, 59.6f, 2.0f, 1.4f);
	dugIn(b, -20.4f, 26.6f, -17.4f, 17.4f, 0.0f);
	sandbags(b, { 16.4f, -9.0f, roof }, { 16.4f, 9.0f, roof });
	sandbags(b, { -16.4f, 0.0f, roof }, { -16.4f, 9.6f, roof });
	flagOfTheirs(b, { 11.6f, -6.0f, roof + 0.4f });
}

// A block of tall panes in black steel on a white base.
void glassBlock(Builder &b)
{
	begin(b);
	b.gives(34.0f, 34.0f, 19.0f);
	b.gives(-28.0f, -28.0f, 22.0f);
	const Tint white = { 0.52f, 0.51f, 0.53f, 0.7f, 0.0f, Plaster }, seam = { 0.33f, 0.33f, 0.35f, 0.8f, 0.0f, Plaster }, black = { 0.045f, 0.045f, 0.055f, 0.4f, 0.0f, Plaster }, steel = { 0.05f, 0.085f, 0.095f, 0.4f, 0.0f, Plaster }, lilac = { 0.37f, 0.335f, 0.37f, 0.92f, 0.0f, Concrete }, green = { 0.10f, 0.165f, 0.155f, 0.5f, 0.0f, Plaster };
	const Tint pane = { 0.40f, 0.445f, 0.475f, 0.09f }, paneTwo = { 0.46f, 0.47f, 0.485f, 0.09f }, low = { 0.29f, 0.375f, 0.425f, 0.09f }, rosy = { 0.43f, 0.395f, 0.43f, 0.09f };
	const V3 cold = { 0.86f, 0.95f, 1.0f };
	const Line base = rect(-39.6f, 39.6f, -39.6f, 39.6f), tower = rect(-30.0f, 30.0f, -29.6f, 29.6f);
	walled(b, base, -0.3f, 20.2f, white, lilac, black, 3.4f, 1.6f);
	b.tint = { 0.30f, 0.30f, 0.31f, 0.8f, 0.0f, Concrete };
	b.loft({ flat(grown(base, 0.4f), -0.3f), flat(grown(base, 0.4f), 1.0f), flat(base, 1.2f) }, false, false);
	b.tint = steel;
	b.loft({ flat(tower, 16.4f), flat(tower, 110.6f) }, false, false);
	walled(b, tower, 110.4f, 112.6f, black, lilac, black, 2.6f, 1.6f);
	for (int i = 0; i < 4; ++i)
	{
		const WallSide s = sideOf(static_cast<Facing>(i), -39.6f, 39.6f, -39.6f, 39.6f), t = sideOf(static_cast<Facing>(i), -30.0f, 30.0f, -29.6f, 29.6f);
		const float w = s.width, tw = t.width;
		const uint32_t seed = static_cast<uint32_t>(i) + 1u;
		// The base: a row of low windows, a long shop front, white panels at its ends.
		tiled(b, { s.at(0.0f, 1.0f, 0.03f), s.at(9.6f, 1.0f, 0.03f), s.at(9.6f, 14.2f, 0.03f), s.at(0.0f, 14.2f, 0.03f) }, s.right, 4.8f, 3.4f, white, seam, 0.24f);
		tiled(b, { s.at(w - 9.6f, 1.0f, 0.03f), s.at(w, 1.0f, 0.03f), s.at(w, 14.2f, 0.03f), s.at(w - 9.6f, 14.2f, 0.03f) }, s.right, 4.8f, 3.4f, white, seam, 0.24f);
		curtain(b, s, 0.8f, w - 0.8f, 14.9f, 18.6f, 14, 1, { 0.60f, 0.59f, 0.61f, 0.6f, 0.0f, Plaster }, rosy, pane, seed, cold, 0.9f);
		shop(b, s, 10.0f, w - 10.0f, 0.6f, 13.8f, 6, i & 1 ? 2 : 3, green, cold, { 0.36f, 0.40f, 0.43f, 0.09f });
		{
			const Stiff stiff(b);
			b.tint = { 0.13f, 0.18f, 0.08f, 0.95f, 0.0f, Earth }; // green in tubs along the glass
			Spots tubs;
			for (int k = 0; k < 6; ++k)
				if (k != (i & 1 ? 2 : 3))
					tubs.push_back({ 14.9f + 9.93f * static_cast<float>(k), 0.0f });
			put(b, s, tubs);
			const V3 c = s.at(tubs[0].x, 0.8f, 1.8f);
			b.turned(c + kUp * 1.2f, c + kUp * 4.4f, { { 0.0f, 0.9f }, { 0.35f, 1.5f }, { 0.8f, 1.1f }, { 1.0f, 0.3f } }, 7);
			b.tint = kGreyCase;
			b.turned(c - kUp * 1.0f, c + kUp * 1.4f, { { 0.0f, 0.8f }, { 1.0f, 1.1f } }, 7);
			b.use(steel);
		}
		// The tower: four bays, three tall panes in each and a low one on top.
		const float bay = tw / 4.0f, z0[4] = { 21.4f, 52.4f, 82.6f, 105.0f }, z1[4] = { 50.8f, 81.0f, 102.4f, 109.6f };
		for (int f = 0; f < 4; ++f)
		{
			const int up = f == 3 ? 1 : f == 2 ? 5 : 7;
			const float h = (z1[f] - z0[f]) / static_cast<float>(up), pw = (bay - 2.6f) / 2.0f;
			for (int c = 0; c < 4; ++c)
			{
				const float a = bay * static_cast<float>(c) + 1.3f;
				b.tint = { 0.22f, 0.25f, 0.27f, 0.4f, 0.0f, Plaster };
				sheet(b, t.at(a + pw, (z0[f] + z1[f]) * 0.5f, 0.1f), t.right, kUp, bay - 2.4f, z1[f] - z0[f] + 0.2f);
				panes(b, t, { a + pw * 0.5f, z0[f] + h * 0.5f }, { pw, h }, { pw - 0.16f, h - 0.3f }, 2, up, 0.15f, { pane, paneTwo, low, rosy }, 4, seed * 16u + static_cast<uint32_t>(f * 4 + c), cold, [&](int k, int r) { const uint32_t d = diced(k + c * 2, r + f * 9, seed) % 10u; return f == 0 && r < 4 ? (d < 8u ? 2 : 0) : d < 2u ? 3 : d < 7u ? 0 : 1; });
			}
		}
		const Stiff stiff(b);
		b.tint = steel;
		for (int c = 0; c < 5; ++c)
		{
			repeat(b, kUp * 11.5f, 8);
			b.plaque(t.at(std::min(std::max(bay * static_cast<float>(c), 0.7f), tw - 0.7f), 24.35f), t.right, kUp, c % 4 ? 2.2f : 1.4f, 11.5f, 1.0f);
		}
		for (float z : { 20.6f, 51.6f, 81.8f, 103.7f, 110.2f })
		{
			repeat(b, t.right * bay, 4);
			b.plaque(t.at(bay * 0.5f, z), t.right, kUp, bay, z > 103.0f ? 2.0f : 1.3f, 0.7f);
		}
		b.use(steel);
	}
	const float roof = 110.0f, top = 116.6f;
	const Line hut = rect(-14.8f, 14.8f, -14.8f, 14.8f);
	walled(b, hut, roof, 117.4f, { 0.41f, 0.345f, 0.35f, 0.9f, 0.0f, Brick, 0.47f, 0.42f, 0.42f }, lilac, black, 117.4f - top, 0.9f);
	for (int i = 0; i < 4; ++i)
	{
		const WallSide s = sideOf(static_cast<Facing>(i), -14.8f, 14.8f, -14.8f, 14.8f);
		glaze(b, s, { { 7.0f, 114.0f }, { 12.0f, 114.0f }, { 17.0f, 114.0f } }, { 3.4f, 1.8f, 0, 0, kBlackFrame, { 0.16f, 0.18f, 0.30f, 0.1f }, 0.0f }, 0x5u);
		if (i & 1)
			door(b, s.at(23.6f, roof), s.right, 3.0f, 5.4f, kGreyCase);
	}
	const Tint tan = { 0.50f, 0.43f, 0.29f, 0.7f, 0.0f, Smooth };
	b.tint = tan;
	b.box(-6.8f, -0.2f, -7.6f, -1.0f, top, top + 4.6f, 0.3f);
	fan(b, { -3.5f, -4.3f, top + 4.6f }, 2.5f, "", 0.8f);
	duct(b, { -9.0f, -9.0f, top }, { -9.0f, 11.0f, top }, 4.0f, 3.2f, tan);
	b.tint = kSteel; // the mast
	b.turned({ 6.4f, 7.6f, top }, { 6.4f, 7.6f, 144.0f }, { { 0.0f, 0.5f }, { 0.5f, 0.4f }, { 1.0f, 0.2f } }, 6);
	b.box(5.2f, 7.6f, 6.4f, 8.8f, top, top + 0.8f, 0.2f);
	cooler(b, -24.0f, -18.0f, 16.0f, 25.0f, roof, 4.0f);
	fans(b, { 20.6f, -10.0f, roof }, kLeft, 3, 5.0f, 4.0f, kGreyCase);
	vent(b, 22.0f, 20.0f, roof, 5.0f, 5.0f, 5);
	vent(b, 34.6f, -20.0f, 16.8f, 4.0f, 9.0f, 6);
	cooler(b, -37.0f, -33.0f, 6.0f, 18.0f, 16.8f, 3.6f);

	teamBand(b, tower, 104.2f, 2.4f, 1.8f);
	dugIn(b, -39.6f, 39.6f, -39.6f, 39.6f, 0.0f);
	for (float k : { -1.0f, 1.0f })
	{
		sandbags(b, { k * 34.6f, -8.0f, 16.8f }, { k * 34.6f, 14.0f, 16.8f });
		sandbags(b, { -10.0f, k * 34.6f, 16.8f }, { 12.0f, k * 34.6f, 16.8f });
		sandbags(b, { k * 25.0f, -12.0f, roof }, { k * 25.0f, 10.0f, roof });
	}
	flagOfTheirs(b, { 6.0f, 7.6f, 114.6f });
}

// The city's highest: a cross of lilac glass with gold up the middle of each side, three steps, a pyramid held by gilded frames.
void skyTower(Builder &b)
{
	begin(b);
	b.gives(34.0f, 34.0f, 20.0f);
	b.gives(-24.0f, -26.0f, 24.0f);
	b.gives(18.0f, -30.0f, 18.0f);
	const Tint white = { 0.60f, 0.585f, 0.55f, 0.7f, 0.0f, Plaster }, dirt = { 0.33f, 0.29f, 0.23f, 0.94f, 0.0f, Concrete }, bars = { 0.33f, 0.345f, 0.47f, 0.5f, 0.0f, Plaster }, lilac = { 0.43f, 0.455f, 0.615f, 0.10f }, lilacTwo = { 0.48f, 0.50f, 0.65f, 0.10f }, gold = { 0.68f, 0.555f, 0.345f, 0.30f }, goldTwo = { 0.63f, 0.51f, 0.31f, 0.30f }, slit = { 0.37f, 0.415f, 0.60f, 0.10f }, hole = { 0.27f, 0.21f, 0.15f, 0.6f };
	const Tint gilt = { 0.66f, 0.53f, 0.26f, 0.35f, 0.3f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.1f }, sill = { 0.63f, 0.62f, 0.60f, 0.6f, 0.0f, Plaster };
	const V3 cold = { 0.80f, 0.88f, 1.0f };
	// The base.
	const Line base = rect(-39.8f, 39.8f, -39.8f, 39.8f);
	walled(b, base, -0.3f, 30.0f, white, dirt, white, 4.6f, 1.8f);
	b.tint = { 0.40f, 0.385f, 0.36f, 0.85f, 0.0f, Concrete };
	b.loft({ flat(grown(base, 0.4f), -0.3f), flat(grown(base, 0.4f), 1.2f), flat(base, 1.4f) }, false, false);
	const Tint ice = { 0.44f, 0.50f, 0.525f, 0.09f }, iceTwo = { 0.49f, 0.525f, 0.55f, 0.09f }, rosy = { 0.45f, 0.40f, 0.40f, 0.09f }, frame = { 0.33f, 0.36f, 0.36f, 0.5f, 0.0f, Plaster };
	for (int i = 0; i < 4; ++i)
	{
		const WallSide s = sideOf(static_cast<Facing>(i), -39.8f, 39.8f, -39.8f, 39.8f);
		const uint32_t seed = static_cast<uint32_t>(i) * 3u + 1u;
		for (float z : { 14.6f, 22.4f })
		{
			b.tint = frame;
			b.plaque(s.at(39.8f, z + 2.0f), s.right, kUp, 78.6f, 4.4f, 0.15f);
			panes(b, s, { 2.9f, z + 2.0f }, { 4.6f, 1.0f }, { 4.2f, 3.8f }, 17, 1, 0.2f, { ice, iceTwo, rosy }, 3, seed + static_cast<uint32_t>(z), cold, [&](int c, int) { return c > 5 && c < 11 ? 2 : static_cast<int>(diced(c, 3, seed) % 2u); });
		}
		curtain(b, s, 3.0f, 24.0f, 2.6f, 10.8f, 5, 1, frame, ice, iceTwo, seed, cold, 0.5f);
		curtain(b, s, 53.0f, 77.0f, 2.6f, 10.8f, 6, 1, frame, ice, iceTwo, seed + 1u, cold, 0.5f);
		shop(b, s, 30.0f, 47.6f, 0.6f, 11.0f, 4, 1, frame, { 1.0f, 0.86f, 0.6f }, rosy);
		b.tint = white;
		b.plaque(s.at(38.8f, 12.0f), s.right, kUp, 21.0f, 0.9f, 3.0f, 0.2f);
		lit(b, s.at(38.8f, 11.45f, 1.6f), s.right, s.out(), 16.0f, 0.7f);
	}
	// The shaft.
	const float z0 = 25.0f, rise = 10.32f;
	const Line shaft = { { 30.0f, -20.0f }, { 30.0f, 20.0f }, { 20.0f, 20.0f }, { 20.0f, 30.0f }, { -20.0f, 30.0f }, { -20.0f, 20.0f }, { -30.0f, 20.0f }, { -30.0f, -20.0f }, { -20.0f, -20.0f }, { -20.0f, -30.0f }, { 20.0f, -30.0f }, { 20.0f, -20.0f } };
	b.tint = bars;
	b.loft({ flat(shaft, z0), flat(shaft, 157.6f) }, false, false);
	walled(b, shaft, 157.4f, 160.4f, white, dirt, white, 4.4f, 1.6f);
	for (size_t i = 0; i < shaft.size(); ++i)
	{
		const WallSide s = wallOver(shaft[i], shaft[(i + 1u) % shaft.size()]);
		const bool wide = s.width > 20.0f;
		const int n = wide ? 16 : 4;
		const float step = s.width / static_cast<float>(n);
		const uint32_t seed = 40u + static_cast<uint32_t>(i);
		{
			const Stiff stiff(b); // a white sill at every second floor
			b.tint = sill;
			b.stamps.clear();
			for (int r = 0; r < 13; ++r)
				for (int c = 0; c < (wide ? 4 : 1); ++c)
					b.stamps.push_back({ b.part, b.turnedTo(s.right * (10.0f * static_cast<float>(c)) + kUp * (rise * static_cast<float>(r))) });
			sheet(b, s.at(5.0f, z0 + 0.5f, 0.45f), s.right, kUp, 10.0f, 0.8f);
			sheet(b, s.at(5.0f, z0 + 0.9f, 0.22f), s.right, s.out() * -1.0f, 10.0f, 0.46f);
			b.use(bars);
		}
		for (int half = 0; half < 2; ++half)
			panes(b, s, { step * 0.5f, z0 + 3.2f + 4.8f * static_cast<float>(half) }, { step, rise }, { step - 0.3f, 4.5f }, n, 13, 0.07f, { lilac, lilacTwo, slit, gold, goldTwo, hole }, 3, seed + static_cast<uint32_t>(half) * 31u, cold, [&](int c, int r) {
				const int row = r * 2 + half, k = std::min(c, n - 1 - c); // from the edge inwards
				const uint32_t d = diced(c, row, seed) % 6u;
				if (!wide || k < 3 || row > 22 || (row > 20 && k < 5))
					return d < 4u ? 0 : 1;
				if (row == 11 && (k == 5 || k == 7))
					return 5;
				if (((row > 1 && row < 9) || (row > 13 && row < 20)) && (k == 5 || k == 7) && !(k == 5 && (row == 8 || row == 19)))
					return 2;
				return d < 4u ? 3 : 4;
			}, 5u);
	}
	// The crown.
	const float steps[2][3] = { { 20.0f, 155.8f, 164.6f }, { 15.0f, 164.0f, 174.4f } };
	for (const float *t : steps)
	{
		const Line plan = rect(-t[0], t[0], -t[0], t[0]);
		walled(b, plan, t[1], t[2] + 0.6f, bars, dirt, white, 0.6f, 0.9f);
		for (int i = 0; i < 4; ++i)
		{
			const WallSide s = sideOf(static_cast<Facing>(i), -t[0], t[0], -t[0], t[0]);
			curtain(b, s, 0.3f, s.width - 0.3f, t[1] + 0.4f, t[2] - 0.6f, static_cast<int>(s.width / 2.5f), 2, bars, lilac, lilacTwo, 77u + static_cast<uint32_t>(i), cold, 0.3f);
		}
	}
	const Tint night = { 0.09f, 0.14f, 0.185f, 0.06f }, dawn = { 0.14f, 0.20f, 0.25f, 0.06f };
	const Ring foot = rectAt(-13.9f, 13.9f, -13.9f, 13.9f, 174.6f), tip = rectAt(-2.3f, 2.3f, -2.3f, 2.3f, 203.8f);
	for (size_t k = 0; k < 4; ++k)
	{
		const size_t j = (k + 1u) % 4u;
		tiled(b, { foot[k], foot[j], tip[j], tip[k] }, foot[j] - foot[k], 4.0f, 4.0f, k & 1u ? night : dawn, { 0.17f, 0.24f, 0.31f, 0.3f, 0.0f, Plaster }, 0.24f);
		b.tint = gilt;
		bar(b, foot[k], foot[j], 0.45f);
		bar(b, foot[k], tip[k], 0.5f);
		bar(b, tip[k], tip[j], 0.4f);
		// The frame that holds this edge.
		const V3 way = unit(V3{ foot[k].x, foot[k].y, 0.0f }), knee = way * 28.0f;
		bar(b, knee + kUp * 164.8f, knee + kUp * 175.4f, 0.5f);
		bar(b, knee + kUp * 175.4f, way * 21.4f + kUp * 175.4f, 0.4f);
		bar(b, knee + kUp * 165.8f, way * 21.2f + kUp * 165.8f, 0.4f);
		bar(b, knee + kUp * 175.4f, way * 16.4f + kUp * 183.6f, 0.45f);
		shining(b, { 1.0f, 0.86f, 0.5f }, [&] { bar(b, foot[k] + way * 0.5f, tip[k] + way * 0.5f, 0.22f); });
	}
	for (int k = 0; k < 8; ++k)
	{
		const float z = 203.8f + 2.9f * static_cast<float>(k);
		b.tint = k & 1 ? white : kSootBlack;
		b.box(-2.3f, 2.3f, -2.3f, 2.3f, z, z + 2.9f);
	}
	b.tint = night;
	b.block({ rectAt(-2.8f, 2.8f, -2.8f, 2.8f, 227.0f), rectAt(-0.7f, 0.7f, -0.7f, 0.7f, 230.4f) });
	b.tint = white;
	b.turned({ 0.0f, 0.0f, 229.6f }, { 0.0f, 0.0f, 258.6f }, { { 0.0f, 0.85f }, { 0.6f, 0.7f }, { 1.0f, 0.3f } }, 6);
	shining(b, { 1.0f, 0.12f, 0.08f }, [&] { b.box(-0.9f, 0.9f, -0.9f, 0.9f, 257.6f, 259.0f); });

	const float deck = 25.4f, roof = 156.0f;
	cooler(b, 32.0f, 37.0f, 24.0f, 36.0f, deck, 4.0f);
	fans(b, { -34.4f, 25.0f, deck }, kLeft, 3, 5.0f, 4.0f, kGreyCase);
	vent(b, 34.6f, -30.0f, deck, 5.0f, 7.0f, 6);
	duct(b, { -34.0f, -36.0f, deck }, { -34.0f, -23.0f, deck }, 4.0f, 3.4f, kWhiteTin);
	rooflight(b, 0.0f, 35.0f, deck, 9.0f, 5.0f, 2.6f);
	rooflight(b, 0.0f, -35.0f, deck, 9.0f, 5.0f, 2.6f);
	fans(b, { 24.6f, 0.0f, roof }, kLeft, 3, 4.6f, 4.0f, kGreyCase);
	cooler(b, -8.0f, 6.0f, 22.4f, 27.0f, roof, 3.6f);
	vent(b, -24.8f, 6.0f, roof, 4.6f, 6.0f, 5);

	teamBand(b, shaft, 155.2f, 2.6f, 1.6f);
	teamBand(b, base, 27.6f, 2.4f, 1.6f);
	dugIn(b, -39.8f, 39.8f, -39.8f, 39.8f, 0.0f);
	for (float k : { -1.0f, 1.0f })
	{
		sandbags(b, { k * 35.0f, -12.0f, deck }, { k * 35.0f, 12.0f, deck });
		sandbags(b, { 10.0f, k * 35.0f, deck }, { 26.0f, k * 35.0f, deck });
	}
	static const char *const cloth[3] = { "HOUSECOLOR04", "HOUSECOLOR02", "HOUSECOLOR03" };
	flagOn(b, { 0.0f, 0.0f, 224.6f }, kLeft, "", cloth);
}

// ---- The great hotel: seven towers in rose and white in a ring on one plinth ----

// A plan whose corners go round to the left, whichever way they were written.
Line leftward(Line plan)
{
	float area = 0.0f;
	for (size_t i = 0; i < plan.size(); ++i)
	{
		const P2 p = plan[i], q = plan[(i + 1u) % plan.size()];
		area += p.x * q.y - q.x * p.y;
	}
	if (area < 0.0f)
		std::reverse(plan.begin(), plan.end());
	return plan;
}
// One of its towers: storeys of rose glass between white bands, some rooms lit.
void hotelTower(Builder &b, const Line &way, float roof, uint32_t seed)
{
	const Line plan = leftward(way);
	const Tint band = { 0.60f, 0.565f, 0.575f, 0.7f, 0.0f, Plaster }, rose = { 0.29f, 0.20f, 0.235f, 0.12f }, roseTwo = { 0.345f, 0.25f, 0.285f, 0.10f }, dusk = { 0.245f, 0.185f, 0.235f, 0.10f }, cap = { 0.63f, 0.61f, 0.61f, 0.7f, 0.0f, Plaster }, gravel = { 0.40f, 0.365f, 0.315f, 0.94f, 0.0f, Concrete };
	const float foot = 29.6f, z0 = 32.0f, rise = 3.95f;
	const int floors = static_cast<int>((roof - 2.4f - z0) / rise + 0.5f);
	const float pitch = (roof - 2.4f - z0) / static_cast<float>(floors);
	b.tint = cap;
	belt(b, plan, { { 0.6f, roof - 1.4f }, { 0.6f, roof + 1.2f }, { -2.0f, roof + 1.2f }, { -2.0f, roof - 0.9f } });
	floored(b, grown(plan, -1.8f), roof - 0.8f, 22.0f, gravel);
	for (size_t i = 0; i < plan.size(); ++i)
	{
		const WallSide s = wallOver(plan[i], plan[(i + 1u) % plan.size()]);
		const float w = s.width;
		if (w < 4.0f)
			continue;
		// The rooms' windows, a storey high and four rooms wide; here and there a pale one, a dark one, a lit one.
		b.tint = rose;
		const int n = std::max(static_cast<int>(w / 18.0f + 0.5f), 1);
		const float step = w / static_cast<float>(n);
		cells(b, s, 0.0f, w, foot, roof - 1.0f, step + 0.1f, pitch * 6.0f, 0.0f);
		const uint32_t own = seed * 17u + static_cast<uint32_t>(i);
		panes(b, s, { step * 0.5f, z0 + pitch * 0.36f }, { step, pitch }, { step - 0.7f, pitch * 0.66f }, n, floors, 0.3f, { roseTwo, dusk }, 0, own, {}, [&](int c, int r) { const uint32_t d = diced(c, r, own) % 10u; return d < 6u ? -1 : d < 8u ? 0 : 1; });
		b.tint = band;
		cells(b, s, 0.0f, w, foot, z0 + pitch * 0.02f, step + 0.1f, 9.0f, 0.33f);
		const Stiff stiff(b);
		b.stamps.clear();
		const int bands = b.wear == Whole ? std::max(static_cast<int>(w / 50.0f + 0.5f), 1) : n; // (a wall that is hit bends between them)
		const float wide = w / static_cast<float>(bands);
		for (int c = 0; c < bands; ++c)
			for (int r = 0; r < floors; ++r)
				b.stamps.push_back({ b.part, b.turnedTo(s.right * (wide * static_cast<float>(c)) + kUp * (pitch * static_cast<float>(r))) });
		b.tint = { 0.62f, 0.585f, 0.60f, 0.6f };
		sheet(b, s.at(wide * 0.5f, z0 + pitch * 0.86f, 0.36f), s.right, kUp, wide, pitch * 0.33f);
		b.stamps.clear();
		int first = -1;
		for (int k = 0; k < n * 4 * floors; ++k)
			if (diced(k % (n * 4), k / (n * 4), own + 500u) % 14u == 0u)
			{
				first = first < 0 ? k : first;
				b.stamps.push_back({ b.part, b.turnedTo(s.right * (step / 4.0f * static_cast<float>(k % (n * 4) - first % (n * 4))) + kUp * (pitch * static_cast<float>(k / (n * 4) - first / (n * 4)))) });
			}
		if (first >= 0)
			shining(b, { 1.0f, 0.84f, 0.56f }, [&] { sheet(b, s.at(step / 4.0f * (static_cast<float>(first % (n * 4)) + 0.5f), z0 + pitch * (static_cast<float>(first / (n * 4)) + 0.36f), 0.35f), s.right, kUp, step / 4.0f - 1.0f, pitch * 0.6f); });
		b.use(band);
	}
}
// What stands on their roofs: a long green house with a hatch, blue coolers beside it.
void plantHouse(Builder &b, V3 at, V3 along, float l, float w)
{
	const Aside aside(b);
	b.ax = unit(along);
	b.ay = cross(kUp, b.ax);
	b.origin = at;
	b.tint = { 0.155f, 0.19f, 0.15f, 0.85f, 0.0f, Concrete };
	b.box(-l * 0.5f, l * 0.5f, -w * 0.5f, w * 0.5f, -0.5f, 5.6f, 0.4f);
	b.tint = { 0.21f, 0.25f, 0.20f, 0.85f, 0.0f, Concrete };
	b.box(-l * 0.5f - 0.4f, l * 0.5f + 0.4f, -w * 0.5f - 0.4f, w * 0.5f + 0.4f, 5.4f, 6.2f, 0.2f);
	b.tint = kGrille;
	b.box(-l * 0.1f, l * 0.3f, -w * 0.2f, w * 0.2f, 6.1f, 6.7f, 0.1f);
	const Tint blue = { 0.25f, 0.32f, 0.37f, 0.5f, 0.1f, Plaster };
	b.tint = blue;
	b.box(-l * 0.42f, -l * 0.10f, w * 0.5f, w * 0.5f + 6.4f, -0.5f, 3.6f, 0.3f);
	b.box(-l * 0.10f, l * 0.16f, w * 0.5f + 1.6f, w * 0.5f + 5.2f, -0.5f, 2.8f, 0.3f);
	b.tint = kGrille;
	b.box(-l * 0.38f, -l * 0.14f, w * 0.5f + 1.0f, w * 0.5f + 5.4f, 3.5f, 3.8f, 0.1f);
}
// Coolers in tan tin: a square one with a fan and its duct.
void tanCoolers(Builder &b, V3 at, V3 along)
{
	const Aside aside(b);
	b.ax = unit(along);
	b.ay = cross(kUp, b.ax);
	b.origin = at;
	const Tint tan = { 0.50f, 0.40f, 0.255f, 0.7f, 0.0f, Smooth };
	b.tint = tan;
	b.box(-10.0f, 10.0f, -2.2f, 2.2f, -0.4f, 3.8f, 0.4f);
	b.box(-4.0f, 3.0f, 2.2f, 9.0f, -0.4f, 4.6f, 0.4f);
	b.tint = kGrille;
	for (float x : { -5.6f, 5.6f })
		b.box(x - 0.3f, x + 0.3f, -2.4f, 2.4f, -0.4f, 4.0f);
	b.turned({ -0.5f, 5.6f, 4.5f }, { -0.5f, 5.6f, 5.0f }, { { 0.0f, 2.6f }, { 1.0f, 2.6f }, { 1.0f, 2.2f } }, 12);
	b.tint = kSteel;
	for (float a : { 0.785f, 2.356f })
	{
		const V3 r = V3{ std::cos(a), std::sin(a), 0.0f } * 2.5f;
		bar(b, V3{ -0.5f, 5.6f, 5.1f } - r, V3{ -0.5f, 5.6f, 5.1f } + r, 0.25f);
	}
}
// A car seen from above, its nose along `way`.
void parkedCar(Builder &b, V3 at, V3 way, Tint paint)
{
	const Aside aside(b);
	b.ax = unit(way);
	b.ay = cross(kUp, b.ax);
	b.origin = at;
	b.tint = paint;
	b.block({ rectAt(-6.6f, 6.6f, -2.8f, 2.8f, 0.8f), rectAt(-6.8f, 6.8f, -3.0f, 3.0f, 1.8f), rectAt(-6.2f, 6.2f, -2.7f, 2.7f, 3.0f) });
	b.tint = { 0.10f, 0.12f, 0.15f, 0.1f };
	b.block({ rectAt(-4.8f, 2.8f, -2.5f, 2.5f, 2.9f), rectAt(-3.4f, 0.8f, -2.0f, 2.0f, 4.5f) });
	b.tint = paint;
	b.box(-3.5f, 0.9f, -2.05f, 2.05f, 4.4f, 4.75f, 0.1f);
}
void megaHotel(Builder &b)
{
	begin(b);
	b.gives(150.0f, 95.0f, 34.0f);
	b.gives(-140.0f, -95.0f, 34.0f);
	b.gives(70.0f, -118.0f, 26.0f);
	const Line plinth = { { 181.0f, -115.0f }, { 181.0f, 63.0f }, { 121.0f, 126.0f }, { -150.0f, 126.0f }, { -181.0f, 74.0f }, { -181.0f, -115.0f }, { -171.0f, -125.0f }, { 171.0f, -125.0f } };
	const Tint white = { 0.56f, 0.545f, 0.51f, 0.7f, 0.0f, Plaster }, cream = { 0.55f, 0.51f, 0.41f, 0.75f, 0.0f, Plaster }, deckGrey = { 0.36f, 0.34f, 0.325f, 0.94f, 0.0f, Concrete }, cap = { 0.63f, 0.62f, 0.61f, 0.7f, 0.0f, Plaster }, ribbon = { 0.23f, 0.23f, 0.32f, 0.10f }, ribbonTwo = { 0.29f, 0.31f, 0.40f, 0.10f }, ribbonThree = { 0.32f, 0.28f, 0.355f, 0.10f }, line = { 0.41f, 0.42f, 0.46f, 0.5f, 0.0f, Plaster }, shade = { 0.15f, 0.15f, 0.16f, 0.12f }, shadeTwo = { 0.20f, 0.205f, 0.215f, 0.12f };
	const V3 warm = { 1.0f, 0.86f, 0.6f }, cold = { 0.84f, 0.93f, 1.0f };
	const float deck = 30.3f;
	b.tint = cap;
	belt(b, plinth, { { 0.0f, 32.2f }, { 0.6f, 32.4f }, { 0.6f, 33.4f }, { -2.6f, 33.4f }, { -2.6f, deck - 0.1f } });
	floored(b, grown(plinth, -2.4f), deck, 24.0f, deckGrey);
	b.tint = cream;
	belt(b, plinth, { { 0.8f, -0.3f }, { 0.8f, 1.2f }, { 0.0f, 1.4f } });
	belt(b, plinth, { { 0.9f, 11.0f }, { 0.9f, 12.4f }, { 0.0f, 12.8f } });
	for (size_t i = 0; i < plinth.size(); ++i)
	{
		const WallSide s = wallOver(plinth[i], plinth[(i + 1u) % plinth.size()]);
		const float w = s.width;
		const uint32_t seed = 3u + static_cast<uint32_t>(i);
		b.tint = white;
		cells(b, s, 0.0f, w, -0.3f, 32.6f, 18.0f, 16.6f, 0.0f, false);
		b.tint = line;
		for (float z : { 14.2f, 23.4f })
			cells(b, s, 0.3f, w - 0.3f, z, z + 5.2f, 18.0f, 5.2f, 0.25f, false);
		const int n = std::max(static_cast<int>(w / 7.5f + 0.5f), 1);
		const float step = (w - 1.0f) / static_cast<float>(n);
		panes(b, s, { 0.5f + step * 0.5f, 16.8f }, { step, 9.2f }, { step - 0.5f, 4.6f }, n, 2, 0.4f, { ribbon, ribbonTwo, ribbonThree }, 3, seed, cold, [&](int c, int r) { return static_cast<int>(diced(c, r, seed) % 3u); });
		if (w < 20.0f)
			continue;
		// The arcade: tall glass between piers of cream.
		const int bays = std::max(static_cast<int>(w / 15.0f + 0.5f), 1);
		const float bay = w / static_cast<float>(bays);
		panes(b, s, { bay * 0.5f - bay * 0.18f, 5.6f }, { bay, 1.0f }, { bay * 0.34f, 8.8f }, bays, 1, 0.3f, { shade, shadeTwo }, 2, seed + 40u, warm, [&](int c, int) { return static_cast<int>(diced(c, 1, seed) % 2u); }, 14u);
		panes(b, s, { bay * 0.5f + bay * 0.18f, 5.6f }, { bay, 1.0f }, { bay * 0.34f, 8.8f }, bays, 1, 0.3f, { shade, shadeTwo }, 2, seed + 60u, warm, [&](int c, int) { return static_cast<int>(diced(c, 2, seed) % 2u); }, 14u);
		const Stiff stiff(b);
		b.tint = cream;
		repeat(b, s.right * bay, bays - 1);
		if (bays > 1)
			b.plaque(s.at(bay, 5.6f), s.right, kUp, bay * 0.22f, 11.0f, 1.3f);
		b.use(line);
		repeat(b, s.right * bay, bays);
		b.plaque(s.at(bay * 0.5f, 7.6f), s.right, kUp, bay * 0.72f, 0.6f, 0.35f);
		b.use(white);
	}
	// The way in, under a white roof between two piers.
	{
		const WallSide s = { { -72.0f, -125.0f, 0.0f }, kFore, 127.0f };
		b.tint = white;
		for (float a : { 3.0f, 124.0f })
			b.plaque(s.at(a, 18.0f), s.right, kUp, 6.0f, 37.0f, 4.4f, 0.3f);
		b.tint = cap;
		repeat(b, kFore * 25.4f, 5);
		b.box(-72.0f, -46.6f, -129.4f, -114.0f, 33.0f, 37.4f);
		b.use(cap);
		b.tint = { 0.70f, 0.60f, 0.36f, 0.5f };
		auto name = [&](float up) { writing(b, s.at(63.5f, 35.2f, 4.45f + up), s.right, kUp, 60.0f, 3.6f, "XHOTWZBFOC"); };
		name(0.0f);
		shining(b, { 1.0f, 0.82f, 0.42f }, [&] { name(0.08f); });
		entrance(b, s, 63.5f, 26.0f, 9.0f, { 0.55f, 0.46f, 0.28f, 0.4f, 0.1f, Plaster }, cap, 9.0f);
		b.tint = { 0.40f, 0.05f, 0.06f, 0.95f }; // a red carpet
		stripe(b, -14.0f, -3.0f, -134.0f, -125.0f, 0.12f);
		b.tint = white;
		repeat(b, s.right * 24.0f, 5);
		b.plaque(s.at(15.5f, 22.0f), s.right, kUp, 1.6f, 22.0f, 2.4f, 0.2f);
		b.use(white);
		b.tint = { 0.70f, 0.69f, 0.66f, 0.7f, 0.0f, Plaster };
		repeat(b, kFore * 12.0f, 10);
		b.box(-63.0f, -57.0f, -124.0f, -118.0f, 37.3f, 37.7f, 0.1f);
		b.use(white);
	}

	// On the plinth's roof. First a deck where cars stand.
	{
		const Tint kerb = { 0.46f, 0.445f, 0.43f, 0.85f, 0.0f, Concrete }, tar = { 0.215f, 0.205f, 0.20f, 0.95f, 0.0f, Ground };
		const Line stand = rect(14.0f, 106.0f, -48.0f, 62.0f);
		b.tint = kerb;
		belt(b, stand, { { 0.0f, deck }, { 0.0f, deck + 2.6f }, { -3.4f, deck + 2.6f }, { -3.4f, deck + 0.05f } }, 16.0f);
		floored(b, grown(stand, -3.4f), deck + 0.06f, 18.0f, tar);
		b.tint = kYellowLine;
		for (int k = 0; k < 9; ++k)
			stripe(b, 86.0f, 101.0f, -40.0f + 11.0f * static_cast<float>(k), -39.3f + 11.0f * static_cast<float>(k), deck + 0.12f);
		for (int k = 0; k < 10; ++k)
			stripe(b, 18.0f, 33.0f, -40.0f + 10.6f * static_cast<float>(k), -39.3f + 10.6f * static_cast<float>(k), deck + 0.12f);
		for (int k = 0; k < 6; ++k)
			stripe(b, 45.0f, 75.0f, -22.0f + 10.6f * static_cast<float>(k), -21.3f + 10.6f * static_cast<float>(k), deck + 0.12f);
		stripe(b, 59.7f, 60.4f, -22.0f, 31.6f, deck + 0.12f);
		const Tint paint[4] = { { 0.42f, 0.05f, 0.05f, 0.3f }, { 0.52f, 0.52f, 0.53f, 0.3f }, { 0.07f, 0.13f, 0.32f, 0.3f }, { 0.07f, 0.07f, 0.075f, 0.3f } };
		const float car[9][3] = { { 93.6f, -34.2f, 1.0f }, { 93.6f, -12.2f, 1.0f }, { 93.6f, 9.8f, -1.0f }, { 93.6f, 31.8f, 1.0f }, { 25.6f, -24.4f, -1.0f }, { 25.6f, 7.4f, -1.0f }, { 25.6f, 39.2f, 1.0f }, { 52.6f, -5.8f, 1.0f }, { 67.6f, 15.4f, -1.0f } };
		for (int k = 0; k < 9; ++k)
			parkedCar(b, { car[k][0], car[k][1], deck + 0.1f }, kFore * car[k][2], paint[k % 4]);
		b.tint = kSootBlack; // the ramp down
		b.box(60.0f, 90.0f, -55.0f, -48.6f, deck, deck + 0.5f);
		b.tint = kerb;
		b.box(58.0f, 92.0f, -57.4f, -54.8f, deck, deck + 3.0f, 0.3f);
	}
	// A trough of pipes and fans.
	tray(b, rect(-86.0f, 7.0f, 39.0f, 60.0f), deck, 2.8f, { 0.27f, 0.28f, 0.32f, 0.7f, 0.0f, Plaster }, { 0.075f, 0.075f, 0.085f, 0.9f }, 1.6f);
	b.tint = kGreyCase;
	for (float y : { 44.6f, 54.2f })
		b.turned({ -83.0f, y, deck + 1.8f }, { 4.0f, y, deck + 1.8f }, { { 0.0f, 1.3f }, { 1.0f, 1.3f } }, 6);
	repeat(b, kFore * 21.0f, 4);
	b.box(-76.0f, -69.0f, 41.4f, 57.4f, deck + 0.4f, deck + 4.2f);
	b.use(white);
	for (float x : { -8.0f, -27.0f })
		fans(b, { x, 72.0f, deck }, kLeft, 2, 8.0f, 5.0f, kGreyCase);
	const Stiff stiff(b); // what stands on the roofs only leans when they sink
	// The stairs' house, and a sunken court with two tanks.
	b.tint = { 0.53f, 0.455f, 0.355f, 0.85f, 0.0f, Concrete };
	b.box(-38.0f, -8.0f, -14.0f, 16.0f, deck, deck + 6.4f, 0.5f);
	b.tint = { 0.60f, 0.53f, 0.43f, 0.85f, 0.0f, Concrete };
	for (float y : { -7.0f, 3.0f })
	{
		b.tint = { 0.60f, 0.53f, 0.43f, 0.85f, 0.0f, Concrete };
		b.box(-32.0f, -13.0f, y - 3.6f, y + 3.6f, deck + 6.2f, deck + 8.6f, 0.4f);
		b.tint = kGrille;
		b.box(-27.0f, -18.0f, y - 1.8f, y + 1.8f, deck + 8.5f, deck + 9.0f, 0.1f);
	}
	tray(b, rect(-98.0f, -44.0f, -42.0f, 16.0f), deck, 4.6f, cap, { 0.27f, 0.25f, 0.235f, 0.95f, 0.0f, Concrete }, 2.6f);
	for (float y : { -30.0f, -14.0f })
	{
		b.tint = { 0.33f, 0.325f, 0.29f, 0.6f, 0.1f, Smooth };
		b.turned({ -92.0f, y, deck + 3.6f }, { -68.0f, y, deck + 3.6f }, { { 0.0f, 5.0f }, { 0.04f, 6.6f }, { 0.96f, 6.6f }, { 1.0f, 5.0f } }, 12);
		b.tint = kGreyCase;
		pipe(b, { { -68.0f, y, deck + 4.0f }, { -58.0f, y, deck + 4.0f }, { -58.0f, y, deck + 0.4f } }, 0.9f, 6);
	}
	cooler(b, -60.0f, -51.0f, 2.0f, 11.0f, deck, 5.0f);
	for (float y : { -98.0f, 99.0f }) // long gratings
	{
		b.tint = kGreyCase;
		b.box(-62.0f, -5.0f, y - 6.0f, y + 6.0f, deck, deck + 1.0f, 0.3f);
		b.tint = kGrille;
		b.box(-56.0f, -11.0f, y - 2.4f, y + 2.4f, deck + 0.9f, deck + 1.3f, 0.1f);
	}
	for (float k : { -1.0f, 1.0f })
	{
		const V3 at = { k > 0.0f ? -12.0f : -78.0f, k > 0.0f ? -58.0f : 74.0f, deck };
		cooler(b, at.x - 6.0f, at.x + 5.0f, at.y - 6.0f, at.y + 5.0f, deck, 6.0f);
		pipe(b, { at + kFore * 5.0f + kUp * 3.0f, at + kFore * 14.0f + kUp * 3.0f, at + kFore * 14.0f - kLeft * (8.0f * k) + kUp * 3.0f }, 1.5f, 8);
	}
	for (P2 p : Line{ { 122.0f, -66.0f + 88.0f }, { 122.0f, -24.0f }, { 156.0f, -109.0f }, { -150.0f, -112.0f }, { -164.0f, -112.0f } })
		vent(b, p.x, p.y, deck, 8.0f, 7.0f, 5);
	mended(b, { { 0.0f, -60.0f }, { -30.0f, 30.0f }, { -106.0f, 30.0f }, { 116.0f, 40.0f }, { -20.0f, -80.0f }, { 5.0f, 112.0f } }, deck, 16.0f, { 0.31f, 0.295f, 0.28f, 0.95f, 0.0f, Concrete });

	// The towers; more than one part can hold once they are hit.
	b.on("BODY2");
	hotelTower(b, { { -98.0f, 122.0f }, { -93.0f, 72.0f }, { -108.0f, 22.0f }, { -126.0f, 8.0f }, { -176.7f, 8.0f }, { -176.7f, 72.0f }, { -147.0f, 122.0f } }, 149.4f, 1u);
	hotelTower(b, { { -176.7f, 1.6f }, { -129.0f, 1.6f }, { -129.0f, -38.0f }, { -93.5f, -77.0f }, { -118.6f, -120.0f }, { -176.7f, -67.0f } }, 119.4f, 2u);
	hotelTower(b, { { -53.4f, -78.4f }, { -53.4f, -121.6f }, { -112.0f, -121.6f }, { -86.0f, -78.4f } }, 89.0f, 3u);
	const float r1 = 148.6f, r2 = 118.6f, r3 = 88.2f, r4 = 118.6f, r5 = 99.2f, r6 = 79.2f, r7 = 59.2f;
	plantHouse(b, { -124.0f, 102.0f, r1 }, kFore, 30.0f, 12.0f);
	plantHouse(b, { -158.0f, 40.0f, r1 }, kLeft, 30.0f, 12.0f);
	cooler(b, -116.0f, -106.0f, 56.0f, 70.0f, r1, 4.4f);
	vent(b, -132.0f, 74.0f, r1, 7.0f, 7.0f, 5);
	plantHouse(b, { -160.0f, -26.0f, r2 }, kLeft * -1.0f, 30.0f, 12.0f);
	cooler(b, -122.0f, -114.0f, -92.0f, -82.0f, r2, 4.4f);
	vent(b, -140.0f, -70.0f, r2, 6.0f, 8.0f, 5);
	tanCoolers(b, { -74.0f, -98.0f, r3 }, kFore);
	b.on("BODY3");
	hotelTower(b, { { 174.0f, 62.0f }, { 118.0f, 122.0f }, { 13.0f, 122.0f }, { 13.0f, 81.0f }, { 100.0f, 81.0f }, { 126.0f, 58.4f } }, 118.4f + 1.0f, 4u);
	hotelTower(b, { { 177.0f, 8.0f }, { 177.0f, 60.6f }, { 133.0f, 52.0f }, { 133.0f, 8.0f } }, 100.0f, 5u);
	hotelTower(b, { { 177.0f, 1.6f }, { 177.0f, -66.0f }, { 119.0f, -120.0f }, { 94.0f, -73.6f }, { 130.0f, -36.0f }, { 130.0f, 1.6f } }, 80.0f, 6u);
	hotelTower(b, { { 114.4f, -121.6f }, { 90.0f, -78.4f }, { 51.0f, -78.4f }, { 33.4f, -95.0f }, { 33.4f, -121.6f } }, 60.0f, 7u);
	tanCoolers(b, { 131.0f, 85.0f, r4 }, { 0.72f, -0.70f, 0.0f });
	mended(b, { { 90.0f, 101.0f }, { 58.0f, 103.0f }, { 28.0f, 96.0f } }, r4, 13.0f, { 0.33f, 0.30f, 0.255f, 0.95f, 0.0f, Concrete });
	plantHouse(b, { 161.0f, 26.0f, r5 }, kLeft, 30.0f, 11.0f);
	tanCoolers(b, { 160.0f, -16.0f, r6 }, kLeft);
	cooler(b, 134.0f, 144.0f, -80.0f, -68.0f, r6, 4.4f);
	vent(b, 116.0f, -84.0f, r6, 7.0f, 7.0f, 5);
	plantHouse(b, { 68.0f, -104.0f, r7 }, kFore, 30.0f, 11.0f);
	b.tint = kSteel;
	const float rod[6][4] = { { 21.4f, 113.2f, r4, 131.0f }, { 29.0f, 108.6f, r4, 146.6f }, { 36.7f, 108.6f, r4, 146.6f }, { 44.3f, 113.2f, r4, 131.0f }, { -149.3f, 95.8f, r1, 177.4f }, { -145.0f, 103.2f, r1, 177.4f } };
	for (const float *r : rod)
		b.turned({ r[0], r[1], r[2] }, { r[0], r[1], r[3] }, { { 0.0f, 0.7f }, { 0.5f, 0.5f }, { 1.0f, 0.3f } }, 6);
	shining(b, { 1.0f, 0.12f, 0.08f }, [&] {
		for (const float *r : rod)
			b.box(r[0] - 0.8f, r[0] + 0.8f, r[1] - 0.8f, r[1] + 0.8f, r[3] - 0.6f, r[3] + 0.8f);
	});

	b.on("BODY");
	teamBelt(b, leftward({ { -98.0f, 122.0f }, { -93.0f, 72.0f }, { -108.0f, 22.0f }, { -126.0f, 8.0f }, { -176.7f, 8.0f }, { -176.7f, 72.0f }, { -147.0f, 122.0f } }), 144.0f, 3.0f);
	teamBelt(b, leftward({ { 174.0f, 62.0f }, { 118.0f, 122.0f }, { 13.0f, 122.0f }, { 13.0f, 81.0f }, { 100.0f, 81.0f }, { 126.0f, 58.4f } }), 114.0f, 3.0f);
	teamBelt(b, plinth, 30.8f);
	const Line post[6] = { { { 187.0f, -20.0f }, { 187.0f, 0.0f } }, { { -187.0f, 20.0f }, { -187.0f, 0.0f } }, { { 60.0f, 131.5f }, { 40.0f, 131.5f } }, { { -60.0f, 131.5f }, { -80.0f, 131.5f } }, { { 90.0f, -130.6f }, { 110.0f, -130.6f } }, { { -110.0f, -130.6f }, { -90.0f, -130.6f } } };
	for (const Line &p : post)
		sandbags(b, { p[0].x, p[0].y, 0.0f }, { p[1].x, p[1].y, 0.0f }, 2);
	sandbags(b, { -60.0f, -118.0f, 37.4f }, { -36.0f, -118.0f, 37.4f });
	sandbags(b, { 20.0f, -118.0f, 37.4f }, { 44.0f, -118.0f, 37.4f });
	sandbags(b, { -20.0f, 120.0f, deck }, { -44.0f, 120.0f, deck });
	coils(b, { { 60.0f, 119.0f, r4 }, { 110.0f, 119.0f, r4 } });
	coils(b, { { -172.0f, 20.0f, r1 }, { -172.0f, 66.0f, r1 } });
	static const char *const one[3] = { "HOUSECOLOR04", "HOUSECOLOR02", "HOUSECOLOR03" }, *const two[3] = { "HOUSECOLOR07", "HOUSECOLOR05", "HOUSECOLOR06" };
	flagOn(b, { -145.0f, 103.7f, 148.0f }, kLeft, "", one);
	flagOn(b, { 36.7f, 109.0f, 117.1f }, unit(V3{ -0.35f, 0.94f, 0.0f }), "", two);
}

// ---- The city's great houses ----

// An opening with a round head, its foot in the middle.
Line archOf(float w, float h, int n = 7)
{
	Line l = { { -w * 0.5f, 0.0f }, { w * 0.5f, 0.0f } };
	for (int i = 0; i <= n; ++i)
	{
		const float a = 3.14159265f * static_cast<float>(i) / static_cast<float>(n);
		l.push_back({ w * 0.5f * std::cos(a), h - w * 0.5f + w * 0.5f * std::sin(a) });
	}
	return l;
}
// A sill, a lattice in wood behind a stone arch: windows of the old town hall.
void latticeArch(Builder &b, const WallSide &s, const Spots &at, float w, float h, Tint stone, uint32_t lamps)
{
	const Tint dark = { 0.07f, 0.04f, 0.025f, 0.5f, 0.0f, Plaster }, wood = { 0.30f, 0.12f, 0.06f, 0.7f, 0.0f, Plaster };
	put(b, s, at);
	const V3 foot = s.at(at[0].x, at[0].y);
	b.tint = stone;
	b.plaque(foot - kUp * 0.7f, s.right, kUp, archOf(w + 1.8f, h + 1.6f), 0.45f);
	b.tint = dark;
	b.plaque(foot + s.out() * 0.45f, s.right, kUp, archOf(w, h), 0.05f);
	b.tint = wood;
	const float n = w > 5.0f ? 4.0f : 2.0f;
	for (float k = -n * 0.5f + 0.5f; k < n * 0.5f; k += 1.0f)
	{
		const float x = k * w / n, top = h - w * 0.5f + std::sqrt(std::max(w * w * 0.25f - x * x, 0.0f));
		b.plaque(foot + s.right * x + s.out() * 0.5f + kUp * (top * 0.5f), s.right, kUp, 0.35f, top, 0.15f);
	}
	for (float z = 1.0f; z < h - 1.0f; z += 1.5f)
	{
		const float over = std::max(z - (h - w * 0.5f), 0.0f), half = std::sqrt(std::max(w * w * 0.25f - over * over, 0.0f));
		b.plaque(foot + s.out() * 0.5f + kUp * z, s.right, kUp, half * 2.0f, 0.3f, 0.2f);
	}
	b.tint = stone;
	b.plaque(foot - kUp * 0.4f, s.right, kUp, w + 2.4f, 0.7f, 1.0f);
	b.use(stone);
	put(b, s, at, lamps);
	shining(b, { 1.0f, 0.70f, 0.34f }, [&] { sheet(b, foot + s.out() * 0.56f + kUp * ((h - w * 0.4f) * 0.5f), s.right, kUp, w * 0.94f, h - w * 0.4f); });
	b.use(stone);
}
// Two red leaves with studs and a ring, under an arch of cut stones.
void redGates(Builder &b, const WallSide &s, const Spots &at, float w, float h, Tint stone)
{
	const Stiff stiff(b);
	const Tint red = { 0.40f, 0.075f, 0.055f, 0.65f, 0.0f, Plaster }, bronze = { 0.45f, 0.33f, 0.15f, 0.35f, 0.4f };
	put(b, s, at);
	const V3 foot = s.at(at[0].x, at[0].y);
	b.tint = stone;
	const float r = w * 0.5f + 0.2f, spring = h - w * 0.5f;
	for (int i = 0; i < 9; ++i) // the stones round the arch
	{
		const float a0 = 3.14159265f * (static_cast<float>(i) + 0.05f) / 9.0f, a1 = 3.14159265f * (static_cast<float>(i) + 0.95f) / 9.0f, out = r + (i == 4 ? 2.4f : 1.7f);
		b.plaque(foot + kUp * spring, s.right, kUp, { { r * std::cos(a0), r * std::sin(a0) }, { out * std::cos(a0), out * std::sin(a0) }, { out * std::cos(a1), out * std::sin(a1) }, { r * std::cos(a1), r * std::sin(a1) } }, 0.7f);
	}
	b.tint = { 0.12f, 0.03f, 0.025f, 0.6f };
	b.plaque(foot, s.right, kUp, archOf(w + 0.5f, h + 0.25f), 0.12f);
	b.tint = red;
	b.plaque(foot + s.out() * 0.12f, s.right, kUp, archOf(w, h), 0.15f);
	b.tint = { 0.10f, 0.025f, 0.02f, 0.6f };
	sheet(b, foot + s.out() * 0.31f + kUp * (h * 0.49f), s.right, kUp, 0.3f, h * 0.96f);
	b.tint = bronze;
	for (float side : { -1.0f, 1.0f })
	{
		const V3 c = foot + s.right * (side * w * 0.17f) + kUp * (h * 0.40f) + s.out() * 0.27f;
		b.turned(c, c + s.out() * 0.4f, { { 0.0f, 0.9f }, { 0.7f, 0.8f }, { 1.0f, 0.4f } }, 6);
		b.plaque(c - kUp * 1.0f + s.out() * 0.2f, s.right, kUp, 0.9f, 0.3f, 0.2f);
	}
	b.stamps.clear(); // rows of studs
	for (P2 p : at)
		for (int r2 = 0; r2 < 5; ++r2)
			for (int c = 0; c < 4; ++c)
				if (r2 != 2 || c == 0 || c == 3)
					b.stamps.push_back({ b.part, b.turnedTo(s.right * (p.x - at[0].x + w * (0.27f * static_cast<float>(c))) + kUp * (p.y - at[0].y + h * 0.17f * static_cast<float>(r2))) });
	const V3 c = foot + s.right * (-w * 0.405f) + kUp * (h * 0.075f) + s.out() * 0.28f, x = s.right * 0.45f, y = kUp * 0.45f, tip = c + s.out() * 0.4f;
	++b.shape;
	b.face({ c - x, c - y, tip });
	b.face({ c - y, c + x, tip });
	b.face({ c + x, c + y, tip });
	b.face({ c + y, c - x, tip });
	b.use(stone);
}
// A low railing of red wood on a roof's rim: two rails, posts, a key pattern between them.
void redRailing(Builder &b, const Ring &way)
{
	const Stiff stiff(b);
	const Tint red = { 0.44f, 0.115f, 0.075f, 0.7f, 0.0f, Plaster };
	for (size_t i = 0; i + 1u < way.size(); ++i)
	{
		const V3 go = way[i + 1u] - way[i], r = unit(go);
		const float l = std::sqrt(dot(go, go));
		const int n = std::max(static_cast<int>(l / 8.0f + 0.5f), 1);
		const float step = l / static_cast<float>(n);
		b.tint = red;
		repeat(b, r * step, n);
		const V3 m = way[i] + r * (step * 0.5f);
		for (float z : { 0.5f, 3.4f })
			b.plaque(m + kUp * z - cross(r, kUp) * 0.2f, r, kUp, step + 0.1f, 0.4f, 0.4f);
		b.plaque(m + kUp * 1.9f - cross(r, kUp) * 0.12f, r, kUp, step * 0.5f, 0.3f, 0.25f);
		for (float k : { -0.25f, 0.25f })
			b.plaque(m + r * (step * k) + kUp * (k > 0.0f ? 2.6f : 1.2f) - cross(r, kUp) * 0.12f, r, kUp, 0.3f, 1.6f, 0.25f);
		repeat(b, r * step, n + 1);
		b.plaque(way[i] + kUp * 1.9f - cross(r, kUp) * 0.3f, r, kUp, 0.6f, 3.9f, 0.6f);
		b.use(red);
	}
}
const Tint kPantile = { 0.40f, 0.225f, 0.17f, 0.9f, 0.0f, Tiles, 0.50f, 0.32f, 0.25f };
// The old town hall: cream stone, red gates under arches, a tower with a pavilion on its roof.
void townHall(Builder &b)
{
	begin(b);
	b.gives(40.0f, 24.0f, 18.0f);
	b.gives(-38.0f, -12.0f, 18.0f);
	b.gives(8.0f, -22.0f, 14.0f);
	const Tint stone = { 0.55f, 0.505f, 0.385f, 0.88f, 0.0f, Concrete }, trim = { 0.62f, 0.58f, 0.46f, 0.8f, 0.0f, Concrete }, slabs = { 0.52f, 0.455f, 0.325f, 0.9f, 0.0f, Ground }, felt = { 0.32f, 0.285f, 0.24f, 0.95f, 0.0f, Concrete }, dark = { 0.075f, 0.055f, 0.035f, 0.6f }, red = { 0.40f, 0.075f, 0.055f, 0.65f, 0.0f, Plaster }, gold = { 0.63f, 0.42f, 0.11f, 0.55f, 0.0f, Plaster };
	const float x0 = -45.2f, x1 = 45.2f, y0 = -20.2f, y1 = 28.2f, floor = 1.7f, top = 34.0f, tx0 = -17.8f, tx1 = 16.2f, ty0 = -26.0f, ty1 = 5.0f, high = 45.0f;
	b.tint = { 0.40f, 0.33f, 0.22f, 0.9f, 0.0f, Concrete };
	b.box(-48.6f, 48.6f, -29.4f, 29.9f, -0.3f, 0.9f);
	b.tint = slabs;
	belt(b, rect(-48.0f, 48.0f, -28.8f, 29.3f), { { 0.0f, 0.8f }, { 0.0f, floor - 0.15f }, { -0.15f, floor } });
	floored(b, rect(-47.85f, 47.85f, -28.65f, 29.15f), floor, 12.0f, slabs);
	const Line plan = rect(x0, x1, y0, y1), tower = rect(tx0, tx1, ty0, ty1);
	walled(b, plan, floor - 0.2f, top + 0.6f, stone, felt, trim, 1.4f, 1.0f);
	walled(b, tower, floor - 0.2f, high + 0.6f, stone, felt, trim, 1.4f, 1.0f);
	b.tint = trim;
	belt(b, plan, { { 0.6f, floor }, { 0.6f, 3.2f }, { 0.0f, 3.5f } });
	belt(b, tower, { { 0.6f, floor }, { 0.6f, 3.2f }, { 0.0f, 3.5f } });
	for (float z : { 19.2f, 25.6f, 33.6f })
	{
		const float out = z > 30.0f ? 0.9f : 0.6f;
		b.tint = trim;
		belt(b, plan, { { 0.0f, z - 0.2f }, { out, z }, { out, z + 0.8f }, { 0.0f, z + 1.1f } });
		belt(b, tower, { { 0.0f, z - 0.2f }, { 0.6f, z }, { 0.6f, z + 0.8f }, { 0.0f, z + 1.1f } });
	}
	belt(b, tower, { { 0.0f, high - 0.6f }, { 0.9f, high - 0.4f }, { 0.9f, high + 0.4f }, { 0.0f, high + 0.5f } });

	// Every wall: gates under arches, a row of slots, small windows below the roof.
	const float arch = 9.4f, tall = 14.4f;
	for (int i = 0; i < 4; ++i)
	{
		const WallSide s = sideOf(static_cast<Facing>(i), x0, x1, y0, y1);
		const float w = s.width;
		Spots gates, slots, low;
		const int n = i & 1 ? 6 : 3;
		for (int k = 0; k < n; ++k)
			gates.push_back({ w * (static_cast<float>(k) + 0.5f) / static_cast<float>(n), floor });
		const int m = i & 1 ? 12 : 7;
		auto open = [&](float a) { return i != 3 || a < tx0 - x0 - 2.0f || a > tx1 - x0 + 2.0f; }; // (the tower stands before that wall)
		for (int k = 0; k < m; ++k)
			if (open(w * (static_cast<float>(k) + 0.5f) / static_cast<float>(m)))
				low.push_back({ w * (static_cast<float>(k) + 0.5f) / static_cast<float>(m), 29.4f });
		const int f = i & 1 ? 32 : 17;
		for (int k = 0; k < f; ++k)
			if (k % 4 != 3 && open(w * (static_cast<float>(k) + 0.5f) / static_cast<float>(f)))
				slots.push_back({ w * (static_cast<float>(k) + 0.5f) / static_cast<float>(f), 20.6f });
		if (i == Right)
		{
			Spots kept;
			for (P2 g : gates)
				if (open(g.x))
					kept.push_back(g);
			gates = kept;
		}
		redGates(b, s, gates, arch, tall, trim);
		put(b, s, slots);
		b.tint = dark;
		b.plaque(s.at(slots[0].x, slots[0].y), s.right, kUp, archOf(1.7f, 4.0f, 3), 0.06f);
		b.use(stone);
		glaze(b, s, low, { 2.4f, 5.4f, 0, 2, trim, dark, 0.7f }, 0x5a5u >> i);
		nailed(b, s, low, 2.4f, 5.4f, 0x492u << (i & 1));
		if (i & 1)
			continue;
		for (float a : { w / 3.0f, w * 2.0f / 3.0f }) // lamps on the piers
		{
			b.tint = kBore;
			bar(b, s.at(a, 14.0f), s.at(a, 14.6f, 2.0f), 0.2f);
			lantern(b, s.at(a, 11.8f, 2.0f), 0.9f);
		}
	}
	// The tower: open arches at its foot, lattices above.
	for (int i = 0; i < 4; ++i)
	{
		const WallSide s = sideOf(static_cast<Facing>(i), tx0, tx1, ty0, ty1);
		const float w = s.width;
		const Spots two = { { w * 0.27f, 36.4f }, { w * 0.73f, 36.4f } };
		latticeArch(b, s, two, 7.6f, 7.0f, trim, i & 1 ? 0x1u : 0x3u);
		if (i != Right)
			continue;
		latticeArch(b, s, { { w * 0.27f, 27.0f }, { w * 0.73f, 27.0f } }, 7.6f, 5.4f, trim, 0x2u);
		put(b, s, { { w * 0.27f, floor }, { w * 0.73f, floor } });
		b.tint = trim;
		b.plaque(s.at(w * 0.27f, floor), s.right, kUp, archOf(12.4f, 16.4f), 0.6f);
		b.tint = { 0.05f, 0.035f, 0.03f, 0.8f };
		b.plaque(s.at(w * 0.27f, floor, 0.6f), s.right, kUp, archOf(10.4f, 15.2f), 0.05f);
		b.tint = { 0.30f, 0.12f, 0.06f, 0.7f, 0.0f, Plaster }; // a fan of wood in the arch's head
		for (int k = 1; k < 6; ++k)
		{
			const float a = 3.14159265f * static_cast<float>(k) / 6.0f;
			bar(b, s.at(w * 0.27f, floor + 10.0f, 0.75f), s.at(w * 0.27f, floor + 10.0f, 0.75f) + s.right * (5.0f * std::cos(a)) + kUp * (5.0f * std::sin(a)), 0.18f);
		}
		b.plaque(s.at(w * 0.27f, floor + 10.0f, 0.6f), s.right, kUp, 10.2f, 0.5f, 0.3f);
		b.use(stone);
		put(b, s, { { w * 0.27f, floor }, { w * 0.73f, floor } });
		shining(b, { 1.0f, 0.72f, 0.36f }, [&] { sheet(b, s.at(w * 0.27f, floor + 4.9f, 0.72f), s.right, kUp, 9.0f, 9.4f); });
		b.use(stone);
	}
	const float roof = top - 0.8f, deck = high - 0.8f, rail = 0.4f;
	redRailing(b, { { tx1, y0 + rail, top + 0.6f }, { x1 - rail, y0 + rail, top + 0.6f }, { x1 - rail, y1 - rail, top + 0.6f }, { x0 + rail, y1 - rail, top + 0.6f }, { x0 + rail, y0 + rail, top + 0.6f }, { tx0, y0 + rail, top + 0.6f } });
	redRailing(b, { { tx0 + rail, ty0 + rail, high + 0.6f }, { tx1 - rail, ty0 + rail, high + 0.6f }, { tx1 - rail, ty1 - rail, high + 0.6f }, { tx0 + rail, ty1 - rail, high + 0.6f }, { tx0 + rail, ty0 + rail, high + 0.6f } });

	// The pavilion: six sides, round lattices, a pointed roof of tiles.
	{
		const float cx = -0.8f, cy = -10.6f;
		auto six = [&](float r) { return around(cx, cy, r, 6); };
		b.tint = trim;
		b.plate(six(9.6f), deck, deck + 3.0f, 0.3f);
		const Line room = six(8.4f);
		b.tint = red;
		b.loft({ flat(room, deck + 2.8f), flat(room, 57.6f) }, false, false);
		for (size_t i = 0; i < 6; ++i)
		{
			const WallSide s = wallOver(room[i], room[(i + 1u) % 6u]);
			const V3 c = s.at(s.width * 0.5f, 52.4f);
			b.tint = gold;
			b.plaque(s.at(s.width * 0.5f, 52.4f), s.right, kUp, around(0.0f, 0.0f, 3.1f, 14), 0.35f);
			b.tint = { 0.10f, 0.12f, 0.10f, 0.3f };
			b.plaque(c + s.out() * 0.35f, s.right, kUp, around(0.0f, 0.0f, 2.6f, 14), 0.05f);
			shining(b, { 1.0f, 0.72f, 0.36f }, [&] { sheet(b, c + s.out() * 0.5f, s.right, kUp, 3.4f, 3.4f); });
			b.tint = { 0.27f, 0.31f, 0.21f, 0.6f, 0.0f, Plaster };
			for (int k = 0; k < 4; ++k)
			{
				const float a = 0.7853982f * static_cast<float>(k);
				b.plaque(c + s.out() * 0.4f, s.right * std::cos(a) + kUp * std::sin(a), kUp * std::cos(a) - s.right * std::sin(a), 5.2f, 0.35f, 0.2f);
			}
			b.tint = gold;
			bar(b, { room[i].x, room[i].y, deck + 2.8f }, { room[i].x, room[i].y, 57.8f }, 0.6f);
			b.plaque(s.at(s.width * 0.5f, 57.0f), s.right, kUp, s.width, 0.9f, 0.5f);
			b.plaque(s.at(s.width * 0.5f, 47.8f), s.right, kUp, s.width, 0.8f, 0.45f);
		}
		const Line eave = six(12.0f), mid = six(6.0f);
		b.tint = { 0.30f, 0.12f, 0.06f, 0.8f, 0.0f, Wood };
		Ring below = flat(eave, 57.4f);
		std::reverse(below.begin(), below.end());
		++b.shape;
		b.face(below);
		b.tint = kPantile;
		b.loft({ flat(eave, 57.4f), flat(eave, 58.0f), flat(mid, 61.0f), flat(six(0.5f), 65.0f) }, false, false);
		b.tint = { 0.46f, 0.285f, 0.22f, 0.9f, 0.0f, Plaster };
		for (size_t i = 0; i < 6; ++i)
		{
			bar(b, { eave[i].x, eave[i].y, 58.2f }, { mid[i].x, mid[i].y, 61.2f }, 0.4f);
			bar(b, { mid[i].x, mid[i].y, 61.2f }, { cx, cy, 65.2f }, 0.4f);
		}
		b.tint = gold;
		b.turned({ cx, cy, 64.6f }, { cx, cy, 67.0f }, { { 0.0f, 1.0f }, { 0.4f, 1.2f }, { 0.7f, 0.5f }, { 1.0f, 0.1f } }, 8);
	}
	// Two long houses under tiles on the roof.
	for (float cx : { 32.6f, -34.0f })
	{
		const float hy0 = -7.6f, hy1 = 16.6f, hx0 = cx - 4.2f, hx1 = cx + 4.2f, eaves = roof + 7.0f, ridge = roof + 10.8f;
		b.tint = red;
		b.box(hx0, hx1, hy0, hy1, roof, eaves);
		b.tint = trim;
		b.box(hx0 - 0.3f, hx1 + 0.3f, hy0 - 0.3f, hy1 + 0.3f, roof, roof + 1.2f, 0.1f);
		b.tint = gold;
		repeat(b, kLeft * ((hy1 - hy0) / 4.0f), 5);
		for (float x : { hx0, hx1 })
			b.box(x - 0.35f, x + 0.35f, hy0 - 0.35f, hy0 + 0.35f, roof + 1.0f, eaves);
		b.use(red);
		for (int side = 0; side < 2; ++side)
		{
			const WallSide s = sideOf(side ? Right : Left, hx0, hx1, hy0, hy1);
			b.tint = red;
			b.plaque(s.at(4.2f, eaves), s.right, kUp, { { -4.2f, -0.1f }, { 4.2f, -0.1f }, { 0.0f, 3.3f } }, 0.05f);
			door(b, s.at(4.2f, roof + 0.3f), s.right, 4.4f, 6.0f, { 0.34f, 0.15f, 0.07f, 0.7f, 0.0f, Wood });
			b.tint = gold;
			b.plaque(s.at(4.2f, eaves), s.right, kUp, 8.8f, 0.6f, 0.4f);
		}
		b.tint = kPantile;
		b.slab({ { hx0 - 2.0f, eaves - 1.3f }, { hx1 + 2.0f, eaves - 1.3f }, { hx1 + 2.0f, eaves - 0.7f }, { cx, ridge }, { hx0 - 2.0f, eaves - 0.7f } }, hy0 - 1.6f, hy1 + 1.6f);
		b.tint = { 0.46f, 0.285f, 0.22f, 0.9f, 0.0f, Plaster };
		bar(b, { cx, hy0 - 1.8f, ridge + 0.1f }, { cx, hy1 + 1.8f, ridge + 0.1f }, 0.5f);
		repeat(b, kLeft * 3.4f, 9); // the tiles' ribs
		for (float side : { -1.0f, 1.0f })
			bar(b, { cx + side * 6.2f, hy0 - 1.4f, eaves - 0.6f }, { cx, hy0 - 1.4f, ridge + 0.05f }, 0.24f);
		b.use(red);
	}
	b.tint = { 0.47f, 0.42f, 0.38f, 0.9f, 0.0f, Concrete };
	b.box(6.2f, 12.4f, 14.6f, 21.4f, roof, roof + 3.8f, 0.3f);
	vent(b, 9.3f, 18.0f, roof + 3.8f, 5.6f, 6.0f, 7);
	{
		const V3 foot = { -22.4f, 16.6f, roof };
		b.tint = kSteel; // a lattice mast
		auto leg = [&](int k, float z) { const float r = 2.4f * (1.0f - z / 25.0f) + 0.2f; return foot + V3{ k & 1 ? r : -r, k & 2 ? r : -r, z }; };
		const float z[6] = { 0.0f, 6.0f, 11.4f, 16.0f, 20.0f, 24.6f };
		const int next[4] = { 1, 3, 0, 2 };
		for (int k = 0; k < 4; ++k)
		{
			bar(b, leg(k, 0.0f), leg(k, 24.6f), 0.22f);
			for (int j = 0; j < 5; ++j)
			{
				bar(b, leg(k, z[j]), leg(next[k], z[j + 1]), 0.13f);
				bar(b, leg(k, z[j + 1]), leg(next[k], z[j + 1]), 0.13f);
			}
		}
	}
	for (float side : { -1.0f, 1.0f }) // a pennant at each end
	{
		const V3 foot = { side * 44.4f, -16.0f, top + 0.4f };
		b.tint = { 0.60f, 0.55f, 0.42f, 0.6f, 0.0f, Smooth };
		b.rod(foot, foot + kUp * 13.4f, 0.24f, 6);
		b.tint = { 0.42f, 0.045f, 0.05f, 0.9f };
		const V3 a = foot + kUp * 13.0f, c = foot + kUp * 5.4f, d = foot + V3{ side * 2.6f, -1.6f, 4.8f }, thick = { 0.07f, 0.12f, 0.0f };
		b.block({ { a - thick, c - thick, d - thick }, { a + thick, c + thick, d + thick } });
	}
	mended(b, { { 20.0f, 20.0f }, { -8.0f, 18.0f }, { 4.0f, 24.0f }, { -30.0f, 24.0f }, { 40.0f, -14.0f } }, roof, 7.0f, { 0.29f, 0.265f, 0.24f, 0.95f, 0.0f, Concrete });

	teamBelt(b, plan, 31.6f, 2.2f);
	teamBelt(b, tower, 42.6f, 2.2f);
	dugIn(b, -48.0f, 48.0f, -29.0f, 29.6f, 0.0f, 3.6f, 20.0f, 2);
	sandbags(b, { 41.6f, 0.0f, roof }, { 41.6f, 14.0f, roof });
	sandbags(b, { -42.0f, 0.0f, roof }, { -42.0f, 14.0f, roof });
	sandbags(b, { -8.0f, 25.0f, roof }, { 8.0f, 25.0f, roof });
	flagOfTheirs(b, { 13.4f, 2.2f, deck });
}

// Ribs of white between slots of black, right round two towers that share a corner.
void ribbed(Builder &b, const WallSide &s, float z0, float z1, int n)
{
	const Tint white = { 0.60f, 0.595f, 0.575f, 0.6f, 0.0f, Plaster };
	const float rise = (z1 - z0) / static_cast<float>(n);
	const Stiff stiff(b);
	b.tint = white;
	const int across = std::max(static_cast<int>(s.width / 12.0f + 0.9f), 1);
	const float step = s.width / static_cast<float>(across);
	b.stamps.clear();
	for (int r = 0; r < n; ++r)
		for (int c = 0; c < across; ++c)
			b.stamps.push_back({ b.part, b.turnedTo(s.right * (step * static_cast<float>(c)) + kUp * (rise * static_cast<float>(r))) });
	b.plaque(s.at(step * 0.5f, z0 + rise * 0.5f), s.right, kUp, step + 0.1f, rise * 0.56f, 0.7f);
	b.use(white);
}
// Escalators in a tube of glass up a wall: ribs in brass, a white trough below. way: across and up, from the left.
void glassStairs(Builder &b, const WallSide &s, const Line &way)
{
	const Tint brass = { 0.45f, 0.43f, 0.22f, 0.5f, 0.1f, Plaster }, white = { 0.62f, 0.61f, 0.59f, 0.6f, 0.0f, Plaster }, glass = { 0.37f, 0.38f, 0.35f, 0.09f };
	const Line hoop = { { 0.0f, 7.4f }, { 3.4f, 6.8f }, { 5.4f, 4.6f }, { 5.8f, 1.6f } };
	for (size_t i = 0; i + 1u < way.size(); ++i)
	{
		const P2 p = way[i], q = way[i + 1u];
		auto at = [&](P2 e, P2 h) { return s.at(e.x, e.y + h.y, h.x); };
		b.tint = glass;
		for (size_t k = 0; k + 1u < hoop.size(); ++k)
		{
			++b.shape;
			b.face({ at(p, hoop[k + 1u]), at(q, hoop[k + 1u]), at(q, hoop[k]), at(p, hoop[k]) });
		}
		shining(b, { 1.0f, 0.90f, 0.62f }, [&] {
			++b.shape;
			b.face({ s.at(p.x, p.y + 1.9f, 5.86f), s.at(q.x, q.y + 1.9f, 5.86f), s.at(q.x, q.y + 4.4f, 5.56f), s.at(p.x, p.y + 4.4f, 5.56f) });
		});
		b.tint = white;
		b.block({ { s.at(p.x, p.y - 0.6f), s.at(p.x, p.y - 0.6f, 5.4f), s.at(p.x, p.y + 1.7f, 6.1f), s.at(p.x, p.y + 1.7f) }, { s.at(q.x, q.y - 0.6f), s.at(q.x, q.y - 0.6f, 5.4f), s.at(q.x, q.y + 1.7f, 6.1f), s.at(q.x, q.y + 1.7f) } });
		b.tint = brass;
		const int n = std::max(static_cast<int>((q.x - p.x) / 5.0f + 0.5f), 1);
		repeat(b, s.right * ((q.x - p.x) / static_cast<float>(n)) + kUp * ((q.y - p.y) / static_cast<float>(n)), n + 1);
		for (size_t k = 0; k + 1u < hoop.size(); ++k)
			bar(b, at(p, hoop[k]), at(p, hoop[k + 1u]), 0.36f);
		b.use(glass);
	}
	b.tint = white;
	for (P2 e : { way.front(), way.back() })
		b.plaque(s.at(e.x, e.y + 3.2f), s.right, kUp, 0.8f, 7.6f, 6.2f);
}
// A row of small shops' signs, each its own colours, and their doors below.
void shopRow(Builder &b, const WallSide &s, float a0, float a1, float z0, float z1, int n, uint32_t seed)
{
	const Tint field[5] = { kSignRed, kSignYellow, kSignBlue, { 0.62f, 0.60f, 0.55f, 0.6f, 0.0f, Plaster }, kSignOrange }, ink[5] = { { 0.74f, 0.72f, 0.66f, 0.6f }, { 0.50f, 0.05f, 0.04f, 0.6f }, { 0.74f, 0.74f, 0.70f, 0.6f }, { 0.10f, 0.12f, 0.45f, 0.6f }, { 0.72f, 0.70f, 0.62f, 0.6f } };
	static const char *const name[5] = { "TXO", "ZHB", "FWC", "BOTZ", "HX" };
	const float step = (a1 - a0) / static_cast<float>(n);
	for (int k = 0; k < n; ++k)
	{
		const uint32_t c = (seed + static_cast<uint32_t>(k) * 2u) % 5u;
		board(b, s.at(a0 + step * (static_cast<float>(k) + 0.5f), z1 - 2.2f), s.right, kUp, { step - 0.4f, 4.2f, field[c], kSootBlack, ink[c], name[(c + static_cast<uint32_t>(k)) % 5u], Lantern, 0.7f });
	}
	shop(b, s, a0 + 0.4f, a1 - 0.4f, z0, z1 - 4.8f, std::max(static_cast<int>((a1 - a0) / 5.0f + 0.5f), 2), 1, { 0.45f, 0.44f, 0.45f, 0.5f, 0.0f, Plaster }, { 1.0f, 0.90f, 0.66f }, { 0.31f, 0.29f, 0.33f, 0.1f });
}
// The mall: a long tiled hall with glass stairs up its front and a glazed prow, two ribbed towers, a block of stone that narrows upwards.
void mall(Builder &b)
{
	begin(b);
	b.gives(34.0f, 56.0f, 22.0f);
	b.gives(-30.0f, -26.0f, 22.0f);
	b.gives(34.0f, -46.0f, 20.0f);
	const Tint tiles = { 0.52f, 0.505f, 0.55f, 0.5f, 0.0f, Plaster }, seam = { 0.31f, 0.30f, 0.33f, 0.8f, 0.0f, Plaster }, cream = { 0.56f, 0.53f, 0.455f, 0.85f, 0.0f, Concrete }, rim = { 0.62f, 0.60f, 0.55f, 0.8f, 0.0f, Concrete }, felt = { 0.46f, 0.415f, 0.36f, 0.94f, 0.0f, Concrete }, black = { 0.05f, 0.05f, 0.055f, 0.4f, 0.0f, Plaster }, mauve = { 0.42f, 0.40f, 0.44f, 0.35f, 0.0f, Plaster };
	const V3 warm = { 1.0f, 0.88f, 0.62f }, cold = { 0.82f, 0.94f, 1.0f };

	// The hall.
	const Line hall = { { 42.0f, -50.0f }, { 42.0f, 19.6f }, { 0.0f, 19.6f }, { 0.0f, -50.0f }, { 9.6f, -66.2f }, { 32.0f, -66.2f } };
	const float roof = 64.6f;
	housed(b, hall, -0.3f, 66.0f, tiles, felt, rim, 66.0f - roof, 1.4f);
	const WallSide front = wallOver(hall[0], hall[1]), back = wallOver(hall[2], hall[3]);
	const V3 off = front.out() * 0.04f;
	tiled(b, { front.at(0.0f, 23.4f) + off, front.at(front.width, 23.4f) + off, front.at(front.width, 65.0f) + off, front.at(0.0f, 65.0f) + off }, front.right, 7.8f, 7.0f, tiles, seam, 0.42f);
	tiled(b, { back.at(0.0f, 0.0f) - off, back.at(back.width, 0.0f) - off, back.at(back.width, 65.0f) - off, back.at(0.0f, 65.0f) - off }, back.right, 10.0f, 9.4f, tiles, seam, 0.42f);
	b.tint = { 0.56f, 0.53f, 0.36f, 0.8f, 0.0f, Plaster };
	b.plaque(front.at(front.width * 0.5f, 11.6f), front.right, kUp, front.width, 23.6f, 0.4f);
	b.tint = rim;
	b.plaque(front.at(front.width * 0.5f, 23.6f), front.right, kUp, front.width, 1.0f, 0.9f, 0.2f);
	glassStairs(b, front, { { 2.0f, 40.4f }, { 18.0f, 40.4f }, { 44.0f, 53.4f }, { 60.0f, 53.4f } });
	glassStairs(b, front, { { 2.0f, 25.6f }, { 18.0f, 25.6f }, { 44.0f, 38.6f }, { 60.0f, 38.6f } });
	const Tint lemon = { 0.74f, 0.68f, 0.10f, 0.6f }, navy = { 0.05f, 0.055f, 0.20f, 0.6f, 0.0f, Plaster };
	board(b, front.at(10.6f, 17.6f, 0.4f), front.right, kUp, { 18.6f, 8.4f, navy, kSootBlack, lemon, "HXZ", Lantern, 0.6f });
	board(b, front.at(28.6f, 17.6f, 0.4f), front.right, kUp, { 15.0f, 8.4f, navy, kSootBlack, lemon, "BWO", Lantern, 0.6f });
	board(b, front.at(54.4f, 11.8f, 0.4f), front.right, kUp, { 28.0f, 21.0f, { 0.62f, 0.60f, 0.56f, 0.6f, 0.0f, Plaster }, { 0.42f, 0.07f, 0.05f, 0.6f, 0.0f, Plaster }, { 0.0f, 0.0f, 0.0f, 0.6f }, "", Lantern, 0.7f });
	{
		const Tint red = { 0.60f, 0.06f, 0.05f, 0.6f };
		auto drawn = [&](float up) {
			const V3 o = front.at(54.4f, 11.8f, 1.2f + up);
			for (int k = 0; k < 8; ++k) // a cup and what rises from it
			{
				const float a = 3.14159265f * (1.0f + static_cast<float>(k) / 8.0f), c = 3.14159265f * (1.0f + static_cast<float>(k + 1) / 8.0f);
				++b.shape;
				b.face({ o + front.right * (4.6f * std::cos(a)) + kUp * (3.0f + 4.6f * std::sin(a)), o + front.right * (4.6f * std::cos(c)) + kUp * (3.0f + 4.6f * std::sin(c)), o + front.right * (3.7f * std::cos(c)) + kUp * (3.0f + 3.7f * std::sin(c)), o + front.right * (3.7f * std::cos(a)) + kUp * (3.0f + 3.7f * std::sin(a)) });
			}
			sheet(b, o + kUp * 3.2f, front.right, kUp, 10.4f, 0.9f);
			writing(b, o + kUp * 6.6f, front.right, kUp, 10.0f, 4.0f, "WW");
			writing(b, o - kUp * 6.0f, front.right, kUp, 24.0f, 5.0f, "TBOXZF");
		};
		b.tint = red;
		drawn(0.0f);
		shining(b, { 0.9f, 0.08f, 0.05f }, [&] { drawn(0.13f); });
	}
	shop(b, front, 1.0f, 38.0f, 0.4f, 11.8f, 7, 3, { 0.45f, 0.44f, 0.45f, 0.5f, 0.0f, Plaster }, warm, { 0.31f, 0.29f, 0.33f, 0.1f });

	// The prow: three sides of dark glass between piers, banners in neon, red shells over the doors.
	const Tint deep = { 0.085f, 0.145f, 0.13f, 0.08f }, deepTwo = { 0.13f, 0.20f, 0.18f, 0.08f }, bars = { 0.33f, 0.36f, 0.34f, 0.5f, 0.0f, Plaster };
	for (size_t i = 3; i < 6; ++i)
	{
		const WallSide s = wallOver(hall[i], hall[(i + 1u) % hall.size()]);
		const float w = s.width, m = w * 0.5f;
		curtain(b, s, 2.4f, w - 2.4f, 13.0f, 60.6f, static_cast<int>(w / 3.2f), 13, bars, deep, deepTwo, 60u + static_cast<uint32_t>(i), cold, 0.3f);
		b.tint = tiles;
		{
			const Stiff stiff(b);
			b.stamps.clear();
			for (int k = 0; k < 10; ++k)
				b.stamps.push_back({ b.part, b.turnedTo(s.right * (k & 1 ? w - 2.2f : 0.0f) + kUp * (13.0f * static_cast<float>(k / 2))) });
			b.plaque(s.at(1.1f, 6.4f), s.right, kUp, 2.6f, 12.6f, 0.9f, 0.2f);
			b.use(tiles);
		}
		b.tint = rim;
		b.plaque(s.at(m, 61.6f), s.right, kUp, w, 1.6f, 1.2f, 0.2f);
		shopRow(b, s, 2.4f, w - 2.4f, 0.4f, 12.4f, 2, static_cast<uint32_t>(i));
		const Tint ink = i & 1u ? Tint{ 0.70f, 0.28f, 0.06f, 0.6f } : Tint{ 0.16f, 0.52f, 0.20f, 0.6f };
		board(b, s.at(m + (i == 4u ? 6.4f : 0.0f), 42.0f, 0.3f), s.right, kUp, { 4.4f, 34.0f, { 0.10f, 0.08f, 0.28f, 0.6f, 0.0f, Plaster }, kSootBlack, ink, "XHTZOB", Neon, 0.7f });
		const V3 c = s.at(m, 13.4f);
		b.tint = kSignRed;
		std::vector<Ring> shell;
		for (int k = 0; k <= 4; ++k)
		{
			const float a = 1.5707963f * static_cast<float>(k) / 4.0f, r = 5.2f * std::cos(a) + 0.05f, out = 4.0f * std::sin(a);
			Ring ring;
			for (int j = 0; j <= 8; ++j)
			{
				const float t = 3.14159265f * static_cast<float>(j) / 8.0f;
				ring.push_back(c + s.right * (r * std::cos(t)) + kUp * (r * std::sin(t)) + s.out() * out);
			}
			shell.push_back(ring);
		}
		for (size_t k = 0; k + 1u < shell.size(); ++k)
			for (size_t j = 0; j < 8; ++j)
			{
				++b.shape;
				b.face({ shell[k][j], shell[k][j + 1u], shell[k + 1u][j + 1u], shell[k + 1u][j] });
			}
		b.tint = rim;
		for (int j : { 1, 4, 7 })
			for (size_t k = 0; k + 1u < shell.size(); ++k)
				bar(b, shell[k][static_cast<size_t>(j)], shell[k + 1u][static_cast<size_t>(j)], 0.22f);
	}

	// The towers.
	const float high = 73.0f;
	const Line one = rect(-1.0f, 43.4f, 19.6f, 43.0f), two = rect(8.6f, 34.0f, 42.6f, 65.6f);
	for (int t = 0; t < 2; ++t)
	{
		const Line &plan = t ? two : one;
		housed(b, plan, -0.3f, high + 0.8f, black, felt, rim, 1.6f, 1.4f);
		for (int i = 0; i < 4; ++i)
		{
			const WallSide s = sideOf(static_cast<Facing>(i), plan[0].x, plan[1].x, plan[0].y, plan[2].y);
			if (i == Right && t)
				continue; // (against the other one)
			ribbed(b, s, 50.0f, 71.6f, 12);
			ribbed(b, s, 14.0f, 28.0f, 8);
			if (i == Right)
				continue;
			const float w = s.width;
			b.tint = mauve;
			b.plaque(s.at(w * 0.5f, 39.0f), s.right, kUp, w, 19.0f, 0.4f);
			b.tint = rim;
			for (float z : { 28.9f, 49.2f, 13.4f })
				b.plaque(s.at(w * 0.5f, z), s.right, kUp, w + 0.8f, 1.7f, 1.0f, 0.2f);
			b.tint = { 0.30f, 0.29f, 0.32f, 0.6f, 0.0f, Plaster }; // joints in the panels
			const int n = std::max(static_cast<int>(w / 6.0f + 0.5f), 1);
			{
				const Stiff stiff(b);
				repeat(b, s.right * (w / static_cast<float>(n)), n - 1);
				sheet(b, s.at(w / static_cast<float>(n), 39.0f, 0.46f), s.right, kUp, 0.3f, 19.0f);
				b.use(rim);
			}
			if (i == Front && !t)
			{
				const Tint ghost = { 0.57f, 0.50f, 0.40f, 0.6f };
				b.tint = ghost;
				writing(b, s.at(w * 0.5f, 42.0f, 0.5f), s.right, kUp, 19.0f, 6.0f, "HOBT");
				writing(b, s.at(w * 0.5f, 35.0f, 0.5f), s.right, kUp, 19.0f, 4.4f, "XZWCF");
				shining(b, { 1.0f, 0.80f, 0.45f }, [&] { writing(b, s.at(w * 0.5f, 42.0f, 0.58f), s.right, kUp, 19.0f, 6.0f, "HOBT"); });
			}
			if (i == Left && !t) // the smaller tower covers its middle
			{
				b.tint = mauve;
				b.plaque(s.at(w * 0.5f, 6.4f), s.right, kUp, w, 12.6f, 0.4f);
				continue;
			}
			shopRow(b, s, 0.4f, w - 0.4f, 0.4f, 12.4f, w > 30.0f ? 4 : 3, static_cast<uint32_t>(i * 3 + t));
		}
	}
	hungOut(b, { 47.0f, 20.0f, 47.0f }, kFore, { 6.6f, 52.0f, { 0.10f, 0.42f, 0.52f, 0.5f, 0.0f, Plaster }, { 0.60f, 0.60f, 0.56f, 0.5f, 0.0f, Plaster }, { 0.05f, 0.08f, 0.36f, 0.5f }, "XHTZOBWF", Lantern, 0.4f });
	hoarding(b, { 30.6f, 44.0f, 89.0f }, kOnFront, { 40.0f, 24.0f, { 0.50f, 0.075f, 0.07f, 0.6f, 0.0f, Plaster }, { 0.33f, 0.30f, 0.27f, 0.6f, 0.0f, Plaster }, { 0.0f, 0.0f, 0.0f, 0.6f }, "", Lantern, 0.7f }, 72.2f, 19.0f);
	{
		const Tint bone = { 0.68f, 0.67f, 0.62f, 0.6f }, pale = { 0.50f, 0.60f, 0.48f, 0.6f };
		const V3 o = { 31.45f, 44.0f, 89.0f };
		b.tint = bone;
		writing(b, o + kUp * 3.6f, kOnFront, kUp, 37.0f, 12.0f, "BOZX");
		shining(b, { 1.0f, 0.98f, 0.9f }, [&] { writing(b, o + kUp * 3.6f + kFore * 0.08f, kOnFront, kUp, 37.0f, 12.0f, "BOZX"); });
		b.tint = pale;
		writing(b, o - kUp * 7.2f, kOnFront, kUp, 26.0f, 5.0f, "HWTFC");
		shining(b, { 0.7f, 1.0f, 0.7f }, [&] { writing(b, o - kUp * 7.2f + kFore * 0.08f, kOnFront, kUp, 26.0f, 5.0f, "HWTFC"); });
	}

	// The block of stone at the back, two ribbons of dark glass round it.
	{
		auto at = [](float z) { const float k = z / 50.0f; return rect(-43.6f + 12.1f * k, 0.6f, -38.4f + 14.8f * k, 35.0f - 13.0f * k); };
		const float z[6] = { -0.3f, 14.6f, 23.6f, 34.2f, 44.0f, 50.2f };
		for (int k = 0; k < 5; ++k)
		{
			b.tint = k & 1 ? Tint{ 0.075f, 0.075f, 0.09f, 0.08f, 0.0f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.02f } : cream;
			const Line low = k & 1 ? grown(at(z[k]), -0.8f) : at(z[k]), up = k & 1 ? grown(at(z[k + 1]), -0.8f) : at(z[k + 1]);
			b.loft({ flat(low, z[k]), flat(up, z[k + 1]) }, false, false);
			if (k & 1)
			{
				b.tint = cream;
				b.loft({ flat(at(z[k]), z[k]), flat(low, z[k] + 0.02f) }, false, false);
				const Stiff stiff(b);
				for (size_t e = 1; e < 4; ++e)
				{
					const size_t f = (e + 1u) % 4u;
					const V3 p0 = V3{ low[e].x, low[e].y, z[k] }, p1 = V3{ low[f].x, low[f].y, z[k] }, q0 = V3{ up[e].x, up[e].y, z[k + 1] }, q1 = V3{ up[f].x, up[f].y, z[k + 1] };
					const V3 n = unit(cross(p1 - p0, q0 - p0));
					const int bays = 9;
					b.tint = { 0.24f, 0.225f, 0.20f, 0.6f, 0.0f, Plaster };
					for (int j = 1; j < bays; ++j)
					{
						const float t = static_cast<float>(j) / static_cast<float>(bays);
						bar(b, p0 + (p1 - p0) * t + n * 0.1f, q0 + (q1 - q0) * t + n * 0.1f, 0.28f);
					}
					shining(b, warm, [&] {
						for (int j = 0; j < bays; ++j)
							if ((j * 5 + static_cast<int>(e) + k) % 3 != 0)
							{
								const float t0 = (static_cast<float>(j) + 0.12f) / static_cast<float>(bays), t1 = (static_cast<float>(j) + 0.88f) / static_cast<float>(bays);
								auto p = [&](float t, float up2) { return (p0 + (p1 - p0) * t) * (1.0f - up2) + (q0 + (q1 - q0) * t) * up2 + n * 0.08f; };
								++b.shape;
								b.face({ p(t0, 0.1f), p(t1, 0.1f), p(t1, 0.9f), p(t0, 0.9f) });
							}
					});
				}
			}
		}
		walled(b, at(50.2f), 50.0f, 51.4f, cream, felt, rim, 1.4f, 1.6f);
		vent(b, -8.0f, 8.0f, 50.0f, 5.0f, 5.0f, 5);
		vent(b, -8.0f, -10.0f, 50.0f, 5.0f, 5.0f, 5);
		cooler(b, -26.0f, -18.0f, -6.0f, 6.0f, 50.0f, 4.6f);
		mended(b, { { -14.0f, -1.0f }, { -24.0f, 13.0f }, { -20.0f, -15.0f } }, 50.0f, 7.0f, { 0.38f, 0.34f, 0.30f, 0.94f, 0.0f, Concrete });
	}

	// On the hall's roof: the house of the lifts with the mall's mark on three sides.
	{
		const float lx0 = 10.0f, lx1 = 34.4f, ly0 = -61.8f, ly1 = -37.4f, lid = 89.4f;
		const Tint violet = { 0.13f, 0.115f, 0.33f, 0.5f, 0.0f, Plaster }, pale = { 0.43f, 0.43f, 0.55f, 0.5f, 0.0f, Plaster };
		walled(b, rect(lx0, lx1, ly0, ly1), roof, lid + 0.8f, kDirtyConcrete, felt, rim, 1.2f, 1.2f);
		for (int i = 0; i < 4; ++i)
		{
			const WallSide s = sideOf(static_cast<Facing>(i), lx0, lx1, ly0, ly1);
			const float m = s.width * 0.5f, z = (roof + lid) * 0.5f;
			if (i == Left)
			{
				b.tint = kGreyCase;
				b.louvre(s.at(8.0f, z), s.right, kUp, 10.0f, 18.0f, 12, 0.6f);
				b.tint = kBore;
				repeat(b, kUp * -8.0f, 2);
				b.turned(s.at(18.6f, z + 4.0f), s.at(18.6f, z + 4.0f, 1.2f), { { 0.0f, 2.4f }, { 1.0f, 2.4f }, { 1.0f, 1.9f } }, 12);
				b.use(tiles);
				continue;
			}
			b.tint = violet;
			b.plaque(s.at(m, z), s.right, kUp, s.width + 0.2f, lid - roof + 0.2f, 0.4f);
			b.tint = pale;
			b.plaque(s.at(m, z, 0.4f), s.right, kUp, s.width - 2.4f, lid - roof - 2.4f, 0.1f);
			auto mark = [&](float up) {
				const V3 o = s.at(m, z, 0.56f + up);
				++b.shape;
				for (int k = 0; k < 20; ++k)
				{
					auto p = [&](int j, float q) { const float a = 0.31415927f * static_cast<float>(j); return o + s.right * (q * std::cos(a)) + kUp * (q * std::sin(a)); };
					b.face({ p(k, 8.4f), p(k, 9.8f), p(k + 1, 9.8f), p(k + 1, 8.4f) });
				}
				glyph(b, o, s.right, kUp, 12.0f, 'C');
			};
			b.tint = violet;
			mark(0.0f);
			shining(b, { 0.65f, 0.70f, 1.0f }, [&] { sheet(b, s.at(m, z, 0.58f), s.right, kUp, s.width - 2.4f, lid - roof - 2.4f); });
			shining(b, { 0.14f, 0.10f, 0.45f }, [&] { mark(0.08f); });
		}
	}
	duct(b, { 15.4f, -37.4f, roof }, { 15.4f, -11.0f, roof }, 5.6f, 6.0f, kWhiteTin);
	b.tint = kGreyCase;
	b.box(23.4f, 31.0f, -1.0f, 18.0f, roof, roof + 6.0f, 0.4f);
	b.tint = kWhiteTin;
	for (float y : { 3.8f, 13.2f })
		b.plaque({ 27.2f, y, roof + 6.0f }, kFore, kLeft, 6.0f, 8.0f, 0.4f, 0.1f);
	fans(b, { 20.4f, 8.5f, roof }, kLeft, 3, 5.6f, 5.0f, kGreyCase);
	b.tint = kDirtyConcrete;
	b.box(1.6f, 9.4f, 22.8f, 40.6f, high - 0.8f, high + 7.0f, 0.4f);
	vent(b, 5.4f, 28.0f, high + 7.0f, 6.4f, 8.6f, 6);
	b.tint = kBore;
	b.turned({ 5.4f, 37.0f, high + 7.0f }, { 5.4f, 37.0f, high + 7.8f }, { { 0.0f, 1.8f }, { 1.0f, 1.8f }, { 1.0f, 1.4f } }, 10);
	mended(b, { { 10.0f, -24.0f }, { 34.0f, -20.0f }, { 8.0f, 6.0f }, { 36.0f, -32.0f } }, roof, 7.0f, { 0.38f, 0.34f, 0.30f, 0.94f, 0.0f, Concrete });

	teamBelt(b, hall, 63.4f);
	teamBelt(b, one, 71.8f);
	teamBelt(b, two, 71.8f);
	{
		const Stiff stiff(b);
		const float p[6][4] = { { 47.0f, -30.0f, 47.0f, -8.0f }, { 47.0f, 24.0f, 47.0f, 40.0f }, { 38.0f, 58.0f, 38.0f, 44.0f }, { 28.0f, 70.4f, 10.0f, 70.4f }, { -48.0f, 14.0f, -48.0f, -8.0f }, { -6.0f, -43.0f, -26.0f, -43.0f } };
		for (const float *q : p)
			sandbags(b, { q[0], q[1], 0.0f }, { q[2], q[3], 0.0f });
		coils(b, { { 40.0f, -71.0f, 0.2f }, { 6.0f, -71.0f, 0.2f } });
		sandbags(b, { 38.0f, -24.0f, roof }, { 38.0f, -8.0f, roof });
		sandbags(b, { 4.0f, -8.0f, roof }, { 4.0f, -24.0f, roof });
	}
	flagOfTheirs(b, { 20.9f, -3.2f, roof + 0.2f });
}

// An arrow on a sign, pointing to the right (way 1) or the left (way -1).
void arrow(Builder &b, V3 at, V3 right, V3 up, float size, float way)
{
	sheet(b, at - right * (0.1f * size * way), right, up, size * 0.75f, size * 0.17f);
	const V3 tip = at + right * (0.5f * size * way), back = at + right * (0.04f * size * way), in = right * (-0.2f * size * way);
	for (float side : { -1.0f, 1.0f })
	{
		const V3 far = back + up * (0.42f * size * side);
		Ring r = { tip, far, far + in, tip + in };
		if (side * way < 0.0f)
			std::reverse(r.begin(), r.end());
		++b.shape;
		b.face(r);
	}
}
// A train seen from its nose, on two rails.
void trainMark(Builder &b, V3 at, V3 right, V3 up, float size, Tint ink, Tint paper)
{
	const V3 out = unit(cross(right, up));
	b.tint = ink;
	b.plaque(at + up * (size * 0.1f), right, up, { { -0.27f * size, -0.26f * size }, { 0.27f * size, -0.26f * size }, { 0.30f * size, -0.18f * size }, { 0.30f * size, 0.22f * size }, { 0.20f * size, 0.34f * size }, { -0.20f * size, 0.34f * size }, { -0.30f * size, 0.22f * size }, { -0.30f * size, -0.18f * size } }, 0.06f);
	for (float side : { -1.0f, 1.0f })
	{
		++b.shape;
		const V3 p = at + right * (side * 0.12f * size) - up * (0.2f * size) + out * 0.05f, q = at + right * (side * 0.36f * size) - up * (0.5f * size) + out * 0.05f, w = right * (0.05f * size);
		b.face({ q - w, q + w, p + w, p - w });
	}
	b.tint = paper;
	sheet(b, at + up * (size * 0.22f) + out * 0.1f, right, up, size * 0.42f, size * 0.2f);
	for (float side : { -1.0f, 1.0f })
		sheet(b, at + right * (side * 0.17f * size) - up * (size * 0.05f) + out * 0.1f, right, up, size * 0.12f, size * 0.09f);
}
// A dish on a post: its back, its bowl with rings, the horn on three arms before it. at: where it turns.
void bigDish(Builder &b, V3 at, V3 way, float r)
{
	const V3 to = unit(way), side = unit(cross(kUp, to)), up = cross(to, side), hub = at + to * (r * 0.22f);
	b.tint = kGreyCase;
	bar(b, at - side * (r * 0.16f), at + side * (r * 0.16f), r * 0.09f);
	bar(b, at, hub, r * 0.12f);
	b.tint = { 0.56f, 0.55f, 0.49f, 0.7f, 0.0f, Smooth, 0.44f, 0.41f, 0.34f };
	b.turned(hub, hub + to * (r * 0.42f), { { 0.0f, r * 0.12f }, { 0.12f, r * 0.45f }, { 0.45f, r * 0.80f }, { 0.96f, r }, { 1.0f, r }, { 1.0f, r * 0.965f }, { 0.52f, r * 0.77f }, { 0.22f, r * 0.45f }, { 0.12f, 0.0f } }, 20, false);
	b.tint = { 0.36f, 0.35f, 0.31f, 0.7f, 0.0f, Smooth };
	for (int k = 0; k < 8; ++k) // ribs on its back
	{
		const float a = 0.7853982f * static_cast<float>(k);
		const V3 d = side * std::cos(a) + up * std::sin(a);
		bar(b, hub + d * (r * 0.46f) + to * (r * 0.02f), hub + d * (r * 0.98f) + to * (r * 0.36f), r * 0.02f);
	}
	const V3 horn = hub + to * (r * 0.95f);
	b.tint = kWhiteTin;
	for (int k = 0; k < 3; ++k)
	{
		const float a = 2.0943951f * static_cast<float>(k) + 0.5f;
		bar(b, hub + (side * std::cos(a) + up * std::sin(a)) * (r * 0.7f) + to * (r * 0.2f), horn, r * 0.018f);
	}
	b.tint = kGreyCase;
	b.turned(horn - to * (r * 0.1f), horn + to * (r * 0.3f), { { 0.0f, r * 0.09f }, { 0.4f, r * 0.07f }, { 1.0f, r * 0.015f } }, 8);
}
// The television station: an eight-sided tower on a skirt of glass, a landing pad on its roof, dishes on the wing before it, a sign that turns.
void televisionTower(Builder &b)
{
	begin(b);
	b.gives(12.0f, -18.0f, 22.0f);
	b.gives(-30.0f, 20.0f, 24.0f);
	b.gives(-34.0f, -20.0f, 18.0f);
	const Tint pale = { 0.49f, 0.48f, 0.53f, 0.55f, 0.0f, Plaster }, white = { 0.66f, 0.65f, 0.64f, 0.5f, 0.0f, Plaster }, cyan = { 0.035f, 0.40f, 0.52f, 0.45f, 0.0f, Plaster }, seam = { 0.30f, 0.295f, 0.33f, 0.8f, 0.0f, Plaster }, felt = { 0.225f, 0.23f, 0.215f, 0.95f, 0.0f, Concrete }, stone = { 0.47f, 0.45f, 0.42f, 0.85f, 0.0f, Concrete };
	const Tint slate = { 0.115f, 0.12f, 0.145f, 0.08f }, slateTwo = { 0.175f, 0.18f, 0.215f, 0.08f }, rust = { 0.20f, 0.155f, 0.155f, 0.08f }, sky = { 0.27f, 0.30f, 0.37f, 0.08f };
	const V3 cold = { 0.78f, 0.88f, 1.0f }, warm = { 1.0f, 0.86f, 0.58f };
	const float cx = -12.0f, deck = 9.0f, pad = 110.4f;
	auto eight = [&](float a) { const float t = a * 0.41421f; return Line{ { cx + a, -t }, { cx + a, t }, { cx + t, a }, { cx - t, a }, { cx - a, t }, { cx - a, -t }, { cx - t, -a }, { cx + t, -a } }; };

	// The ground floor.
	const Line foot = rect(-48.4f, 46.2f, -34.0f, 34.0f);
	b.tint = stone;
	b.loft({ flat(foot, -0.3f), flat(foot, 8.2f) }, false, false);
	b.tint = cyan;
	belt(b, foot, { { 0.0f, 7.9f }, { 0.5f, 7.9f }, { 0.5f, 9.4f }, { 0.0f, 9.4f } });
	b.tint = white;
	belt(b, foot, { { 0.5f, 9.4f }, { 0.5f, 10.2f }, { -1.5f, 10.2f }, { -1.5f, deck } });
	floored(b, grown(foot, -1.4f), deck, 12.0f, felt);
	for (int i = 0; i < 4; ++i)
	{
		const WallSide s = sideOf(static_cast<Facing>(i), foot[0].x, foot[1].x, foot[0].y, foot[2].y);
		const int n = i & 1 ? 10 : 7;
		const float step = s.width / static_cast<float>(n);
		Spots glass, panel;
		for (int k = 0; k < n; ++k)
		{
			if (i == Front && k == 3)
				continue;
			(diced(k, i, 9u) % 5u < 2u ? glass : panel).push_back({ step * (static_cast<float>(k) + 0.5f), 4.6f });
		}
		glaze(b, s, glass, { step - 3.0f, 5.0f, 1, 1, seam, { 0.13f, 0.14f, 0.22f, 0.08f } }, 0x5bu);
		nailed(b, s, glass, step - 3.0f, 5.0f, 0x6u);
		put(b, s, panel);
		b.tint = { 0.36f, 0.345f, 0.39f, 0.6f, 0.0f, Plaster };
		b.plaque(s.at(panel[0].x, 3.9f), s.right, kUp, step - 2.4f, 7.0f, 0.2f);
		b.tint = seam;
		for (float k : { -1.0f, 0.0f, 1.0f })
			sheet(b, s.at(panel[0].x + k * (step - 2.4f) * 0.25f, 3.9f, 0.24f), s.right, kUp, 0.2f, 7.0f);
		b.use(stone);
		if (i == Front)
			entrance(b, s, s.width * 0.5f, 8.0f, 6.2f, seam, white, 4.4f);
	}

	// The skirt: glass between white bands, narrowing upwards.
	const float low = 14.0f, brim = 53.0f;
	auto skirt = [&](float z) { return eight(31.0f - 9.0f * std::max(z - low, 0.0f) / (brim - low)); };
	b.tint = pale;
	b.loft({ flat(skirt(low), deck - 0.2f), flat(skirt(low), low), flat(skirt(brim), brim) }, false, false);
	b.tint = cyan;
	belt(b, skirt(low), { { 0.0f, deck }, { 0.6f, deck + 0.1f }, { 0.6f, deck + 2.4f }, { 0.0f, deck + 2.5f } });
	const float first = 21.6f, storey = (brim - first) / 6.0f;
	for (size_t e = 0; e < 8; ++e)
	{
		const size_t f = (e + 1u) % 8u;
		auto at = [&](float t, float z, float off) {
			const Line l = skirt(z);
			const WallSide s = wallOver(l[e], l[f]);
			return s.at(s.width * t, z, off);
		};
		const Stiff stiff(b);
		b.tint = seam;
		for (int k = 1; k < 4; ++k)
		{
			const float t = 0.25f * static_cast<float>(k);
			++b.shape;
			b.face({ at(t - 0.004f, deck + 2.6f, 0.06f), at(t + 0.004f, deck + 2.6f, 0.06f), at(t + 0.004f, first, 0.06f), at(t - 0.004f, first, 0.06f) });
		}
		for (int r = 0; r < 6; ++r)
		{
			const float z0 = first + storey * static_cast<float>(r), z1 = z0 + storey - 1.5f;
			for (int k = 0; k < 4; ++k)
			{
				const uint32_t d = diced(k + static_cast<int>(e) * 4, r, 77u) % 10u;
				const float t0 = 0.25f * static_cast<float>(k) + 0.006f, t1 = t0 + 0.238f;
				auto pane = [&](float off) {
					++b.shape;
					b.face({ at(t0, z0, off), at(t1, z0, off), at(t1, z1, off), at(t0, z1, off) });
				};
				b.tint = d < 5u ? slate : d < 8u ? slateTwo : d < 9u ? rust : sky;
				pane(0.12f);
				if (diced(k + static_cast<int>(e) * 4, r, 131u) % 7u < 2u)
					shining(b, cold, [&] { pane(0.18f); });
			}
			b.tint = white;
			b.block({ { at(0.0f, z1, -0.1f), at(0.0f, z1 + 1.5f, -0.1f), at(0.0f, z1 + 1.3f, 0.7f), at(0.0f, z1 + 0.2f, 0.7f) }, { at(1.0f, z1, -0.1f), at(1.0f, z1 + 1.5f, -0.1f), at(1.0f, z1 + 1.3f, 0.7f), at(1.0f, z1 + 0.2f, 0.7f) } });
		}
	}
	b.tint = white;
	belt(b, skirt(brim), { { 0.0f, brim - 0.4f }, { 0.8f, brim - 0.2f }, { 0.8f, brim + 1.8f }, { -1.6f, brim + 1.8f }, { -1.6f, brim } });
	floored(b, skirt(brim), brim + 0.1f, 12.0f, felt);

	// The tower: set back at its foot, ribbons of glass, white panels below the pad.
	const Line neck = eight(17.6f), shaft = eight(22.0f);
	b.tint = pale;
	b.loft({ flat(neck, brim), flat(neck, 63.6f) }, false, false);
	b.loft({ flat(neck, 63.6f), flat(shaft, 64.4f), flat(shaft, pad - 1.4f) }, false, false);
	for (size_t e = 0; e < 8; ++e)
	{
		const uint32_t seed = 300u + static_cast<uint32_t>(e) * 7u;
		for (int part = 0; part < 2; ++part)
		{
			const Line &plan = part ? shaft : neck;
			const WallSide s = wallOver(plan[e], plan[(e + 1u) % 8u]);
			const float step = s.width / 3.0f, pitch = part ? 5.35f : 4.9f, z0 = part ? 65.4f : brim + 1.2f;
			const int floors = part ? 7 : 2;
			panes(b, s, { step * 0.5f, z0 + pitch * 0.36f }, { step, pitch }, { step - 0.3f, pitch * 0.72f }, 3, floors, 0.12f, { slate, slateTwo, rust, sky }, 4, seed, cold, [&](int c, int r) { const uint32_t d = diced(c, r, seed) % 10u; return d < 4u ? 0 : d < 7u ? 1 : d < 8u ? 2 : 3; });
			const Stiff stiff(b);
			b.tint = white;
			repeat(b, kUp * pitch, floors);
			b.plaque(s.at(s.width * 0.5f, z0 + pitch * 0.86f), s.right, kUp, s.width + 0.5f, pitch * 0.27f, 0.7f, 0.12f);
			b.use(seam);
			if (!part)
				continue;
			repeat(b, s.right * step, 2);
			sheet(b, s.at(step, 105.8f, 0.05f), s.right, kUp, 0.24f, 5.8f);
			b.use(white);
		}
	}
	b.tint = cyan;
	belt(b, shaft, { { 0.0f, pad - 2.0f }, { 0.7f, pad - 1.9f }, { 0.7f, pad - 0.2f } });
	b.tint = white;
	belt(b, shaft, { { 0.7f, pad - 0.2f }, { 0.7f, pad + 0.9f }, { -2.4f, pad + 0.9f }, { -2.4f, pad } });
	floored(b, grown(shaft, -2.3f), pad, 10.0f, { 0.12f, 0.12f, 0.125f, 0.9f, 0.0f, Concrete });
	b.tint = { 0.66f, 0.20f, 0.035f, 0.8f, 0.0f, Plaster };
	for (float side : { -1.0f, 1.0f })
		sheet(b, { cx + side * 5.4f, 0.0f, pad + 0.06f }, kLeft, kFore * -1.0f, 23.4f, 4.0f);
	sheet(b, { cx, 0.0f, pad + 0.06f }, kLeft, kFore * -1.0f, 4.2f, 6.8f);
	vent(b, 2.6f, 9.2f, pad, 3.4f, 3.4f, 4);
	{
		// The lamps on the pad: four rows of four that run inwards.
		static const char *const name[16] = { "YELLOW LIGHT01", "YELLOW LIGHT02", "YELLOW LIGHT03", "YELLOW LIGHT04", "YELLOW LIGHT05", "YELLOW LIGHT06", "YELLOW LIGHT07", "YELLOW LIGHT08", "YELLOW LIGHT09", "YELLOW LIGHT10", "YELLOW LIGHT11", "YELLOW LIGHT12", "YELLOW LIGHT13", "YELLOW LIGHT14", "YELLOW LIGHT15", "YELLOW LIGHT16" };
		static const char *const glow[16] = { "YELLOWGLOW01", "YELLOWGLOW02", "YELLOWGLOW03", "YELLOWGLOW04", "YELLOWGLOW05", "YELLOWGLOW06", "YELLOWGLOW07", "YELLOWGLOW08", "YELLOWGLOW09", "YELLOWGLOW10", "YELLOWGLOW11", "YELLOWGLOW12", "YELLOWGLOW13", "YELLOWGLOW14", "YELLOWGLOW15", "YELLOWGLOW16" };
		for (int i = 0; i < 16; ++i)
		{
			const Aside aside(b);
			const float k = static_cast<float>(i % 4) * 2.08f;
			const V3 at = i < 4 ? V3{ -12.1f, -10.1f - k, 0.0f } : i < 8 ? V3{ -12.1f, 9.9f + k, 0.0f } : i < 12 ? V3{ -21.5f - k, 0.0f, 0.0f } : V3{ -2.5f + k, 0.0f, 0.0f };
			const float w = i < 8 ? 1.9f : 4.2f, h = i < 8 ? 4.2f : 1.9f;
			b.on(name[i], name[i], name[i]);
			b.tint = { 0.70f, 0.70f, 0.38f, 0.5f };
			sheet(b, at + kUp * (pad + 0.5f), kLeft, kFore * -1.0f, w, h);
			b.on(glow[i], name[i], name[i], Light);
			b.tint = { 1.0f, 0.96f, 0.50f, 0.9f, 0.0f, Glow };
			sheet(b, at + kUp * (pad + 0.56f), kLeft, kFore * -1.0f, w, h);
		}
	}

	// The wing: glass sides, a roof of ribbed metal that climbs to the tower, a terrace cut into it.
	const float nose = 41.2f, wide = 18.2f, eave = 22.6f, climb = 28.4f / 37.2f;
	auto slope = [&](float x) { return eave + (nose - x) * climb; };
	b.tint = pale;
	b.block({ { V3{ 6.0f, -wide, deck - 0.2f }, V3{ nose, -wide, deck - 0.2f }, V3{ nose, -wide, eave }, V3{ 6.0f, -wide, slope(6.0f) } }, { V3{ 6.0f, wide, deck - 0.2f }, V3{ nose, wide, deck - 0.2f }, V3{ nose, wide, eave }, V3{ 6.0f, wide, slope(6.0f) } } });
	const Line wing = { { nose, -wide }, { nose, wide }, { 14.0f, wide }, { 14.0f, -wide } };
	b.tint = cyan;
	belt(b, wing, { { 0.0f, deck }, { 0.5f, deck + 0.1f }, { 0.5f, deck + 2.2f }, { 0.0f, deck + 2.3f } });
	for (float side : { -1.0f, 1.0f })
	{
		const Stiff stiff(b);
		const WallSide s = side > 0.0f ? wallOver({ nose, wide }, { 6.0f, wide }) : wallOver({ 6.0f, -wide }, { nose, -wide });
		auto at = [&](float x, float z, float off) { return s.at(side > 0.0f ? nose - x : x - 6.0f, z, off); };
		for (int r = 0; r < 5; ++r)
		{
			const float z0 = first + storey * static_cast<float>(r), z1 = z0 + storey - 1.5f, end = nose - (z1 + 1.8f - eave) / climb;
			const int n = std::max(static_cast<int>((end - 9.0f) / 6.0f + 0.5f), 1);
			if (end < 12.0f)
				break;
			for (int k = 0; k < n; ++k)
			{
				const float x0 = 9.0f + (end - 9.0f) * static_cast<float>(k) / static_cast<float>(n) + 0.15f, x1 = x0 + (end - 9.0f) / static_cast<float>(n) - 0.3f;
				const uint32_t d = diced(k, r, side > 0.0f ? 5u : 6u) % 9u;
				auto pane = [&](float off) {
					Ring q = { at(x1, z0, off), at(x0, z0, off), at(x0, z1, off), at(x1, z1, off) };
					if (side < 0.0f)
						std::reverse(q.begin(), q.end());
					++b.shape;
					b.face(q);
				};
				b.tint = d < 3u ? slateTwo : d < 6u ? sky : rust;
				pane(0.12f);
				if (d % 4u == 1u)
					shining(b, warm, [&] { pane(0.18f); });
			}
			b.tint = white;
			b.plaque(at((9.0f + end) * 0.5f, z1 + 0.75f, 0.0f), s.right, kUp, end - 9.0f, 1.3f, 0.6f, 0.1f);
		}
	}
	{
		const WallSide s = wallOver({ nose, -wide }, { nose, wide });
		glaze(b, s, { { 6.0f, 16.6f }, { 14.0f, 16.6f }, { 22.4f, 16.6f }, { 30.4f, 16.6f } }, { 5.4f, 6.4f, 1, 0, white, { 0.17f, 0.18f, 0.25f, 0.08f } }, 0x6u);
	}
	{
		// The metal roof with its ribs, on both sides of the terrace.
		const Stiff stiff(b);
		const V3 up = unit(V3{ -1.0f, 0.0f, climb }), n = unit(V3{ climb, 0.0f, 1.0f });
		const float len = (nose + 0.8f - 8.0f) * std::sqrt(1.0f + climb * climb);
		const Tint tin = { 0.52f, 0.51f, 0.47f, 0.6f, 0.0f, Plaster };
		auto strip = [&](float y, float w, float u0, float u1) { b.plaque(V3{ nose + 0.8f, y, slope(nose + 0.8f) } + up * ((u0 + u1) * 0.5f) + n * 0.02f, kLeft, up, w, u1 - u0, 0.5f); };
		b.tint = tin;
		for (int k = 0; k < 4; ++k)
			for (float side : { -1.0f, 1.0f })
				strip(side * 14.4f, 8.8f, len * 0.25f * static_cast<float>(k), len * 0.25f * static_cast<float>(k + 1));
		for (float side : { -1.0f, 1.0f })
			strip(side * 5.0f, 10.0f, 0.0f, 13.6f);
		for (float side : { -1.0f, 1.0f })
			strip(side * 5.0f, 10.0f, 31.0f, len);
		b.tint = { 0.40f, 0.39f, 0.37f, 0.7f, 0.0f, Plaster };
		for (int k = 0; k <= 12; ++k)
		{
			const float y = -18.4f + 36.8f * static_cast<float>(k) / 12.0f;
			const bool through = std::fabs(y) > 9.8f;
			const V3 p = V3{ nose + 0.8f, y, slope(nose + 0.8f) } + n * 0.5f;
			bar(b, p, p + up * (through ? len : 13.6f), 0.28f);
		}
	}
	const float terrace = 35.6f;
	b.tint = pale;
	b.box(12.0f, 30.4f, -10.4f, 10.4f, 26.0f, terrace - 1.0f);
	b.tint = cyan;
	belt(b, rect(14.0f, 30.4f, -10.4f, 10.4f), { { 0.0f, terrace - 1.6f }, { 0.4f, terrace - 1.5f }, { 0.4f, terrace - 0.4f }, { 0.0f, terrace - 0.4f } });
	b.tint = white;
	b.box(12.0f, 31.0f, -11.0f, 11.0f, terrace - 0.8f, terrace + 0.2f, 0.1f);
	b.tint = felt;
	sheet(b, { 22.4f, 0.0f, terrace + 0.26f }, kLeft, kFore * -1.0f, 19.6f, 15.8f);
	rails(b, { 30.4f, -10.4f, terrace }, { 30.4f, 10.4f, terrace }, 3.6f, 5, white);
	cooler(b, 16.0f, 22.0f, -8.6f, -3.4f, terrace, 4.6f);
	b.tint = kDirtyConcrete;
	b.box(11.4f, 15.4f, -11.4f, -7.4f, 38.0f, 43.4f, 0.3f);
	b.tint = kGreyCase;
	b.turned({ 13.4f, -9.4f, 43.0f }, { 13.4f, -9.4f, 45.6f }, { { 0.0f, 1.5f }, { 0.5f, 1.2f }, { 1.0f, 1.0f } }, 10);
	b.turned({ 22.0f, 7.8f, terrace }, { 22.0f, 7.8f, 46.2f }, { { 0.0f, 2.0f }, { 0.12f, 1.3f }, { 0.8f, 1.1f }, { 1.0f, 1.0f } }, 10);
	b.tint = kWhiteTin;
	b.turned({ 23.0f, -0.6f, terrace }, { 23.0f, -0.6f, 87.0f }, { { 0.0f, 1.3f }, { 0.03f, 1.0f }, { 0.45f, 0.8f }, { 0.46f, 0.5f }, { 0.75f, 0.4f }, { 0.76f, 0.2f }, { 1.0f, 0.08f } }, 8);
	shining(b, { 1.0f, 0.10f, 0.05f }, [&] { b.box(22.5f, 23.5f, -1.1f, -0.1f, 74.8f, 75.8f); });
	{
		const Aside aside(b);
		b.on("LARGEDISH", "LARGEDISH", "LARGEDISH");
		bigDish(b, { 13.4f, -9.4f, 45.3f }, { 0.52f, -0.70f, 0.46f }, 11.4f);
		b.on("SMALLDISH", "SMALLDISH", "SMALLDISH");
		bigDish(b, { 22.0f, 7.8f, 46.1f }, { 0.22f, 0.86f, 0.46f }, 9.6f);
	}

	// The long cloth of a sign on the back, and the sign that turns above it.
	const Tint wood = { 0.42f, 0.235f, 0.065f, 0.6f, 0.0f, Plaster }, cream = { 0.66f, 0.60f, 0.47f, 0.7f, 0.0f, Plaster }, rose = { 0.60f, 0.03f, 0.13f, 0.5f };
	b.tint = wood;
	for (float z : { 110.0f, 50.4f })
		bar(b, { -30.0f, 0.0f, z }, { -55.4f, 0.0f, z }, 0.9f);
	for (float side : { -1.0f, 1.0f })
	{
		const Stiff stiff(b);
		const V3 right = kFore * -side, out = kLeft * side;
		b.tint = cream;
		for (int k = 0; k < 4; ++k) // (each with its own shade of the letters)
			b.plaque(V3{ -45.0f, 0.0f, 58.0f + 14.7f * static_cast<float>(k) } + out * 0.02f, right, kUp, 19.6f, 14.7f, 0.2f);
		repeat(b, kUp * 14.7f, 4);
		b.tint = { 0.62f, 0.42f, 0.10f, 0.6f, 0.0f, Plaster };
		b.plaque(V3{ -54.4f, 0.0f, 58.0f } + out * 0.2f, right, kUp, 0.7f, 14.7f, 0.1f);
		b.plaque(V3{ -35.6f, 0.0f, 58.0f } + out * 0.2f, right, kUp, 0.7f, 14.7f, 0.1f);
		b.use(rose);
		const V3 mid = V3{ -45.0f, 0.0f, 80.0f } + out * 0.21f;
		auto drawn = [&](float off) {
			for (int k = 0; k < 3; ++k)
			{
				const V3 o = mid + out * off + kUp * (17.6f - 17.6f * static_cast<float>(k));
				for (float bold : { -0.35f, 0.35f }) // twice, for fat strokes
					glyph(b, o + right * bold + kUp * bold, right, kUp, 14.6f, "OBF"[k]);
			}
			for (float k : { -1.0f, 1.0f })
				sheet(b, mid + out * (off + 0.04f) + right * (8.0f * k) + kUp * 19.0f, right, kUp, 1.7f, 1.7f);
		};
		b.tint = rose;
		drawn(0.0f);
		shining(b, { 1.0f, 0.12f, 0.28f }, [&] { drawn(0.08f); });
	}
	b.tint = white;
	b.turned({ -52.2f, -0.4f, 110.6f }, { -52.2f, -0.4f, 114.6f }, { { 0.0f, 2.2f }, { 0.25f, 2.2f }, { 0.3f, 1.4f }, { 1.0f, 1.4f } }, 10);
	{
		const Aside aside(b);
		const V3 along = unit(V3{ 0.776f, 0.631f, 0.0f });
		auto axes = [&] { b.ax = along; b.ay = cross(kUp, along); b.origin = { -52.2f, -0.4f, 127.2f }; };
		b.on("SPINNING SIGN", "SPINNING SIGN", "SPINNING SIGN");
		axes();
		const Tint amber = { 0.66f, 0.47f, 0.06f, 0.55f, 0.0f, Plaster }, brick = { 0.33f, 0.12f, 0.06f, 0.7f, 0.0f, Plaster };
		const Tint ink[4] = { { 0.72f, 0.17f, 0.02f, 0.5f }, { 0.08f, 0.17f, 0.55f, 0.5f }, { 0.07f, 0.42f, 0.05f, 0.5f }, { 0.52f, 0.03f, 0.46f, 0.5f } };
		auto words = [&](float side, float off, bool lamps) {
			const V3 right = kFore * -side, o = kLeft * (side * (1.75f + off));
			for (int k = 0; k < 4; ++k)
			{
				b.tint = lamps ? Tint{ std::min(ink[k].r * 1.7f, 1.0f), std::min(ink[k].g * 1.7f, 1.0f), std::min(ink[k].b * 1.7f, 1.0f), 0.9f, 0.0f, Glow } : ink[k];
				if (k == 0)
					for (float bold : { -0.4f, 0.4f })
						writing(b, o - right * (12.0f - bold) + kUp * (3.4f + bold), right, kUp, 21.0f, 14.0f, "TX");
				else if (k == 1)
					writing(b, o + right * 11.4f + kUp * 6.4f, right, kUp, 21.0f, 7.0f, "HWOB");
				else if (k == 2)
					writing(b, o + right * 11.4f - kUp * 0.6f, right, kUp, 21.0f, 7.0f, "ZFTC");
				else
					writing(b, o - kUp * 8.0f, right, kUp, 42.0f, 6.4f, "XCHZWBO");
			}
		};
		b.tint = brick;
		b.box(-24.6f, 24.6f, -1.3f, 1.3f, -12.6f, 12.8f, 0.2f);
		b.tint = kGreyCase;
		b.box(-3.0f, 3.0f, -1.6f, 1.6f, -13.0f, -11.8f, 0.2f);
		for (float side : { -1.0f, 1.0f })
		{
			b.tint = amber;
			b.plaque(kLeft * (side * 1.3f), kFore * -side, kUp, 46.6f, 22.8f, 0.4f, 0.1f);
			words(side, 0.0f, false);
		}
		b.on("SPINNING GLOW", "SPINNING SIGN", "SPINNING SIGN", Light);
		axes();
		for (float side : { -1.0f, 1.0f })
		{
			b.tint = { 0.62f, 0.44f, 0.10f, 0.9f, 0.0f, Glow };
			sheet(b, kLeft * (side * 1.76f), kFore * -side, kUp, 46.0f, 22.2f);
			words(side, 0.08f, true);
		}
	}

	teamBelt(b, foot, 6.9f, 2.2f);
	teamBelt(b, skirt(brim), 52.6f);
	teamBelt(b, shaft, 107.2f, 2.6f);
	dugIn(b, foot[0].x, foot[1].x, foot[0].y, foot[2].y, 0.0f);
	sandbags(b, { 43.0f, -26.0f, deck }, { 43.0f, -6.0f, deck });
	sandbags(b, { -40.0f, 31.0f, deck }, { -18.0f, 31.0f, deck });
	sandbags(b, { -30.0f, -31.0f, deck }, { -8.0f, -31.0f, deck });
	flagOfTheirs(b, { -11.5f, 0.3f, 109.4f });
}

// The old station: two walls of stone with screens of iron arches on them, a roof of iron stars and glass over platforms and tracks.
void ironStation(Builder &b)
{
	begin(b);
	b.gives(32.0f, 24.0f, 18.0f);
	b.gives(-32.0f, -22.0f, 18.0f);
	b.gives(6.0f, 20.0f, 14.0f);
	const Tint brick = { 0.45f, 0.355f, 0.31f, 0.9f, 0.0f, Concrete }, cap = { 0.53f, 0.44f, 0.39f, 0.85f, 0.0f, Concrete }, iron = { 0.49f, 0.305f, 0.13f, 0.65f, 0.0f, Plaster }, bright = { 0.60f, 0.445f, 0.20f, 0.6f, 0.0f, Plaster }, glass = { 0.05f, 0.052f, 0.065f, 0.08f }, navy = { 0.045f, 0.085f, 0.125f, 0.5f, 0.0f, Smooth }, lemon = { 0.60f, 0.49f, 0.12f, 0.7f, 0.0f, Plaster };
	const float y0 = -39.6f, y1 = 40.6f, eave = 30.9f, ridge = 44.0f, half = 33.6f, long_ = y1 - y0, my = (y0 + y1) * 0.5f;
	const V3 warm = { 1.0f, 0.82f, 0.50f };
	for (float side : { -1.0f, 1.0f })
	{
		auto box = [&](float xa, float xb, float ya, float yb, float za, float zb, float bevel = 0.0f) { b.box(side > 0.0f ? xa : -xb, side > 0.0f ? xb : -xa, ya, yb, za, zb, bevel); };
		b.tint = brick;
		box(30.4f, 33.4f, y0, y1, -0.3f, 14.8f);
		b.tint = cap;
		box(30.0f, 33.8f, y0 - 0.2f, y1 + 0.2f, 14.6f, 15.8f, 0.2f);
		box(33.2f, 33.8f, y0, y1, -0.3f, 1.8f);
		const WallSide out = side > 0.0f ? wallOver({ 33.4f, y0 }, { 33.4f, y1 }) : wallOver({ -33.4f, y1 }, { -33.4f, y0 });
		const float bay = long_ / 7.0f;
		b.tint = { 0.40f, 0.31f, 0.27f, 0.9f, 0.0f, Concrete }; // piers and panels in the stone
		{
			const Stiff stiff(b);
			repeat(b, out.right * bay, 8);
			b.plaque(out.at(0.0f, 8.2f), out.right, kUp, 1.6f, 13.0f, 0.4f);
			b.use(brick);
		}
		b.tint = { 0.21f, 0.17f, 0.15f, 0.9f, 0.0f, Plaster };
		repeat(b, out.right * bay, 6);
		sheet(b, out.at(bay * 0.5f, 5.2f, 0.05f), out.right, kUp, bay - 1.6f, 0.2f);
		sheet(b, out.at(bay * 0.5f, 10.0f, 0.05f), out.right, kUp, bay - 1.6f, 0.2f);
		b.use(iron);
		// The platform: paving, a yellow edge with rough plates, posts.
		b.tint = brick;
		box(18.6f, 30.5f, y0 + 0.4f, y1 - 0.4f, -0.3f, 5.9f);
		b.tint = cap;
		box(18.2f, 30.4f, y0 + 0.2f, y1 - 0.2f, 5.6f, 6.4f, 0.15f);
		b.tint = lemon;
		box(18.3f, 20.8f, y0 + 0.3f, y1 - 0.3f, 6.3f, 6.5f);
		b.tint = { 0.40f, 0.33f, 0.13f, 0.8f, 0.0f, Plaster };
		repeat(b, kLeft * 6.6f, 12);
		b.plaque({ side * 19.6f, y0 + 3.6f, 6.5f }, kLeft, kFore * -1.0f, 3.2f, 1.6f, 0.08f);
		b.tint = { 0.27f, 0.28f, 0.33f, 0.7f, 0.0f, Plaster };
		repeat(b, kLeft * 11.0f, 7);
		sheet(b, { side * 25.6f, y0 + 7.0f, 6.46f }, kLeft, kFore * -1.0f, 3.6f, 9.2f);
		b.tint = navy;
		repeat(b, kLeft * 22.0f, 4);
		b.turned({ side * 22.4f, -33.0f, 6.4f }, { side * 22.4f, -33.0f, 35.4f }, { { 0.0f, 1.0f }, { 0.04f, 1.0f }, { 0.05f, 0.55f }, { 0.92f, 0.5f }, { 0.96f, 1.0f }, { 1.0f, 1.0f } }, 8);
		b.tint = bright; // brackets below the roof
		for (float k : { -1.0f, 1.0f })
			bar(b, { side * 22.4f, -33.0f, 30.0f }, { side * 22.4f, -33.0f + k * 5.0f, 34.6f }, 0.24f);
		b.tint = { 0.30f, 0.22f, 0.13f, 0.8f, 0.0f, Wood }; // benches
		repeat(b, kLeft * 22.0f, 3);
		for (float x : { 26.8f, 27.8f, 28.8f })
			box(x - 0.4f, x + 0.4f, -26.0f, -18.0f, 8.0f, 8.3f);
		box(29.2f, 29.5f, -26.0f, -18.0f, 8.6f, 10.4f);
		b.tint = navy;
		for (float y : { -25.0f, -19.0f })
			box(26.4f, 29.5f, y - 0.2f, y + 0.2f, 6.4f, 8.1f);
		b.tint = kGreyCase; // lamps
		b.turned({ side * 25.8f, -22.0f, 26.4f }, { side * 25.8f, -22.0f, 28.0f }, { { 0.0f, 1.8f }, { 0.5f, 1.4f }, { 1.0f, 0.3f } }, 10);
		bar(b, { side * 25.8f, -22.0f, 28.0f }, { side * 25.8f, -22.0f, 34.0f }, 0.12f);
		shining(b, warm, [&] {
			b.turned({ side * 25.8f, -22.0f, 25.6f }, { side * 25.8f, -22.0f, 26.6f }, { { 0.0f, 0.8f }, { 1.0f, 1.4f } }, 8);
		});
		b.use(iron);

		// The screen of iron: seven arches, seen from both sides.
		const float w = bay - 2.0f, z0 = 16.6f, spring = 24.4f, x = 32.6f;
		for (int face = 0; face < 2; ++face)
		{
			const Stiff stiff(b);
			const WallSide s = (side > 0.0f) == (face == 0) ? wallOver({ side * (face ? x - 0.7f : x), y0 }, { side * (face ? x - 0.7f : x), y1 }) : wallOver({ side * (face ? x - 0.7f : x), y1 }, { side * (face ? x - 0.7f : x), y0 });
			b.tint = iron;
			repeat(b, s.right * bay, 7);
			const float m = bay * 0.5f;
			sheet(b, s.at(0.5f, 23.4f), s.right, kUp, 1.0f, 15.2f);
			sheet(b, s.at(bay - 0.5f, 23.4f), s.right, kUp, 1.0f, 15.2f);
			for (int k = 0; k < 8; ++k)
			{
				const float a0 = 3.14159265f * static_cast<float>(k) / 8.0f, a1 = 3.14159265f * static_cast<float>(k + 1) / 8.0f, r = w * 0.5f;
				const V3 p = s.at(m + r * std::cos(a0), spring + r * std::sin(a0)), q = s.at(m + r * std::cos(a1), spring + r * std::sin(a1));
				++b.shape;
				b.face({ q, p, s.at(m + r * std::cos(a0), 31.0f), s.at(m + r * std::cos(a1), 31.0f) });
			}
			b.use(iron);
		}
		{
			const Stiff stiff(b);
			b.tint = bright;
			repeat(b, kLeft * bay, 7);
			const float m = y0 + bay * 0.5f, r = w * 0.5f, at = side * (x - 0.35f);
			for (int k = 0; k < 8; ++k)
			{
				const float a0 = 3.14159265f * static_cast<float>(k) / 8.0f, a1 = 3.14159265f * static_cast<float>(k + 1) / 8.0f;
				bar(b, { at, m + r * std::cos(a0), spring + r * std::sin(a0) }, { at, m + r * std::cos(a1), spring + r * std::sin(a1) }, 0.55f);
				if (k == 2 || k == 4 || k == 6)
					bar(b, { at, m, spring }, { at, m + r * std::cos(a0), spring + r * std::sin(a0) }, 0.2f);
			}
			for (float k : { -1.0f, 1.0f })
				bar(b, { at, m + k * r, 15.8f }, { at, m + k * r, spring }, 0.55f);
			for (float k : { -0.6f, -0.2f, 0.2f, 0.6f })
				bar(b, { at, m + k * r, 15.8f }, { at, m + k * r, spring }, 0.2f);
			for (float z : { z0 - 0.4f, 20.0f, spring })
				bar(b, { at, m - r, z }, { at, m + r, z }, 0.24f);
			b.use(iron);
		}

		// The slope: bands of iron, two rows of stars before dark glass, an open row of slats between them.
		const float fall = ridge - eave, len = std::sqrt(half * half + fall * fall);
		const V3 up = unit(V3{ -side * half, 0.0f, fall }), right = kLeft * side, n = cross(right, up);
		auto at = [&](float y, float u) { return V3{ 0.0f, y, ridge } - up * u; };
		auto strip = [&](float ya, float yb, float ua, float ub, float deep = 0.6f) {
			const V3 c = at((ya + yb) * 0.5f, (ua + ub) * 0.5f);
			b.plaque(c, right, up, yb - ya, ub - ua, deep, 0.1f);
			sheet(b, c - n * 0.1f, right * -1.0f, up, yb - ya, ub - ua);
		};
		const Stiff stiff(b);
		const float in0 = y0 + 10.4f, in1 = y1 - 10.4f, cell = (in1 - in0) / 8.0f;
		b.tint = iron;
		for (int k = 0; k < 3; ++k)
			for (int e = 0; e < 2; ++e)
			{
				const float a = len * static_cast<float>(k) / 3.0f, c = len * static_cast<float>(k + 1) / 3.0f;
				strip(e ? in1 : y0, e ? y1 : in0, a, c);
			}
		b.tint = bright; // the raised ribs on the end bands
		for (int e = 0; e < 2; ++e)
			for (float k : { 0.7f, 3.4f, 4.6f, 9.6f })
			{
				const float y = e ? y1 - k : y0 + k;
				for (int j = 0; j < 3; ++j)
					b.plaque(at(y, len * (static_cast<float>(j) + 0.5f) / 3.0f) + n * 0.6f, right, up, k < 1.0f ? 1.2f : 0.5f, len / 3.0f, 0.4f, 0.1f);
			}
		const float row[2][2] = { { 1.2f, 11.4f }, { 17.0f, 27.2f } };
		b.tint = iron;
		repeat(b, kLeft * (cell * 2.0f), 4);
		strip(in0, in0 + cell * 2.0f, 0.0f, 1.2f);
		strip(in0, in0 + cell * 2.0f, 11.4f, 12.4f);
		strip(in0, in0 + cell * 2.0f, 16.0f, 17.0f);
		strip(in0, in0 + cell * 2.0f, 27.2f, len);
		b.tint = bright;
		for (float u : { 28.8f, 31.6f })
			b.plaque(at(in0 + cell, u) + n * 0.6f, right, up, cell * 2.0f, 0.5f, 0.35f, 0.1f);
		repeat(b, kLeft * (cell / 3.0f), 25);
		b.plaque(at(in0, 14.2f), right, up, 0.45f, 3.8f, 0.4f);
		b.stamps.clear();
		for (int k = 0; k < 8; ++k)
			for (int j = 0; j < 2; ++j)
				b.stamps.push_back({ b.part, b.turnedTo(kLeft * (cell * static_cast<float>(k)) - up * (row[1][0] * static_cast<float>(j) - row[0][0] * static_cast<float>(j))) });
		const V3 c = at(in0 + cell * 0.5f, 6.3f);
		b.tint = glass;
		sheet(b, c + n * 0.05f, right, up, cell, 10.2f);
		sheet(b, c - n * 0.05f, right * -1.0f, up, cell, 10.2f);
		b.tint = bright;
		const float slant = std::atan2(10.2f, cell);
		for (float a : { 0.0f, slant, 1.5707963f, 3.14159265f - slant })
		{
			const V3 d = right * std::cos(a) + up * std::sin(a), over = up * std::cos(a) - right * std::sin(a);
			const float l = a == 0.0f ? cell : a == 1.5707963f ? 10.2f : std::sqrt(cell * cell + 104.0f) - 0.4f;
			b.plaque(c + n * 0.05f, d, over, l, 0.6f, 0.35f);
		}
		b.plaque(c + right * (cell * 0.5f) + n * 0.05f, right, up, 0.8f, 10.2f, 0.45f);
		b.turned(c + n * 0.3f, c + n * 0.9f, { { 0.0f, 1.3f }, { 0.6f, 1.2f }, { 1.0f, 0.5f } }, 10);
		b.use(iron);
	}
	b.tint = bright;
	{
		const Stiff stiff(b);
		repeat(b, kLeft * (long_ / 6.0f), 6);
		b.block({ { V3{ -1.3f, y0, ridge }, V3{ 1.3f, y0, ridge }, V3{ 0.0f, y0, ridge + 0.9f } }, { V3{ -1.3f, y0 + long_ / 6.0f, ridge }, V3{ 1.3f, y0 + long_ / 6.0f, ridge }, V3{ 0.0f, y0 + long_ / 6.0f, ridge + 0.9f } } });
		b.use(iron);
	}
	// The gables: posts, crosses, a small arcade across the middle.
	for (float y : { y0 + 0.6f, y1 - 0.6f })
	{
		const Stiff stiff(b);
		const float mid = 38.0f, rise = (ridge - eave) / half;
		auto top = [&](float x) { return ridge - 0.4f - std::fabs(x) * rise; };
		b.tint = iron;
		bar(b, { -half, y, eave + 0.4f }, { half, y, eave + 0.4f }, 0.7f);
		for (float side : { -1.0f, 1.0f })
			bar(b, { side * half, y, eave }, { 0.0f, y, ridge - 0.5f }, 0.6f);
		for (float z : { mid - 0.6f, mid + 0.8f })
			bar(b, { -(ridge - z) / rise, y, z }, { (ridge - z) / rise, y, z }, 0.24f);
		const float step = 5.4f;
		for (int k = -5; k <= 5; ++k)
		{
			const float x = step * static_cast<float>(k);
			b.tint = bright;
			bar(b, { x, y, eave }, { x, y, top(x) }, 0.4f);
			if (k == 5)
				continue;
			b.tint = iron;
			const float x2 = x + step, t0 = std::min(top(x), mid - 0.6f), t1 = std::min(top(x2), mid - 0.6f);
			bar(b, { x, y, eave + 0.6f }, { x2, y, t1 }, 0.22f);
			bar(b, { x, y, t0 }, { x2, y, eave + 0.6f }, 0.22f);
			if (std::min(top(x), top(x2)) > mid + 2.0f)
			{
				bar(b, { x, y, mid + 0.8f }, { x2, y, top(x2) }, 0.2f);
				bar(b, { x, y, top(x) }, { x2, y, mid + 0.8f }, 0.2f);
			}
		}
	}
	// The slab between the tracks, wet and mossy.
	b.tint = { 0.36f, 0.385f, 0.345f, 0.85f, 0.0f, Concrete };
	b.box(-3.7f, 3.7f, my - 37.6f, my + 37.6f, -0.3f, 2.3f, 0.2f);
	b.tint = { 0.12f, 0.15f, 0.12f, 0.5f, 0.0f, Plaster };
	repeat(b, kLeft * 12.0f, 6);
	sheet(b, { 0.0f, my - 30.0f, 2.34f }, kLeft, kFore * -1.0f, 9.0f, 0.5f);
	b.use(iron);
	// Signs with the station's name, under the roof at both ends.
	for (float side : { -1.0f, 1.0f })
	{
		const float y = side > 0.0f ? y1 - 5.0f : y0 + 5.0f;
		board(b, { 0.0f, y, 27.0f }, kFore * -side, kUp, { 20.0f, 5.0f, { 0.05f, 0.20f, 0.13f, 0.6f, 0.0f, Plaster }, bright, { 0.70f, 0.68f, 0.60f, 0.6f }, "FOBTZ", Lantern, 0.5f });
		b.tint = navy;
		for (float x : { -8.0f, 8.0f })
			bar(b, { x, y, 29.4f }, { x, y, ridge - 3.6f }, 0.14f);
	}

	teamBelt(b, rect(-half, half, y0, y1), 30.0f, 2.4f);
	sandbags(b, { 26.0f, 37.6f, 6.4f }, { 20.0f, 37.6f, 6.4f });
	sandbags(b, { -20.0f, 37.6f, 6.4f }, { -28.0f, 37.6f, 6.4f });
	sandbags(b, { -28.0f, -36.8f, 6.4f }, { -20.0f, -36.8f, 6.4f });
	sandbags(b, { 20.0f, -36.8f, 6.4f }, { 28.0f, -36.8f, 6.4f });
	{
		const Stiff stiff(b);
		sandbags(b, { 37.0f, -30.0f, 0.0f }, { 37.0f, -8.0f, 0.0f });
		sandbags(b, { -37.0f, 28.0f, 0.0f }, { -37.0f, 6.0f, 0.0f });
		coils(b, { { 37.0f, 0.0f, 0.2f }, { 37.0f, 34.0f, 0.2f } });
		coils(b, { { -37.0f, -4.0f, 0.2f }, { -37.0f, -34.0f, 0.2f } });
	}
	flagOfTheirs(b, { 0.0f, -36.4f, ridge });
}

// The halt: one long platform, two roofs of tiles on posts of stone, signs to both sides.
void halt(Builder &b)
{
	begin(b);
	b.gives(26.0f, 12.0f, 16.0f);
	b.gives(-24.0f, -12.0f, 16.0f);
	b.gives(44.0f, -14.0f, 9.0f);
	const Tint sand = { 0.52f, 0.44f, 0.31f, 0.92f, 0.0f, Concrete }, edge = { 0.57f, 0.50f, 0.37f, 0.88f, 0.0f, Concrete }, lemon = { 0.66f, 0.46f, 0.05f, 0.75f, 0.0f, Plaster }, stone = { 0.52f, 0.485f, 0.40f, 0.9f, 0.0f, Brick, 0.44f, 0.40f, 0.33f }, green = { 0.035f, 0.17f, 0.125f, 0.5f, 0.0f, Plaster }, paper = { 0.62f, 0.64f, 0.58f, 0.6f, 0.0f, Plaster }, ink = { 0.17f, 0.18f, 0.18f, 0.6f }, dark = { 0.06f, 0.075f, 0.09f, 0.5f, 0.0f, Smooth };
	const float x0 = -47.4f, x1 = 47.6f, wide = 21.2f, deck = 4.4f;
	const Line plan = rect(x0, x1, -wide, wide);
	b.tint = sand;
	b.loft({ flat(plan, -0.3f), flat(plan, deck - 0.9f) }, false, false);
	b.tint = edge;
	belt(b, plan, { { 0.0f, deck - 1.2f }, { 0.4f, deck - 1.1f }, { 0.4f, deck - 0.1f }, { 0.3f, deck }, { -2.6f, deck } }, 9.5f);
	floored(b, grown(plan, -2.6f), deck, 8.0f, sand);
	{
		const Stiff stiff(b);
		b.tint = lemon; // the line no one may cross, in ribbed plates
		repeat(b, kFore * 5.0f, 19);
		b.plaque({ x0 + 2.5f, -17.4f, deck }, kLeft * -1.0f, kFore, 3.4f, 4.7f, 0.08f);
		b.tint = { 0.46f, 0.31f, 0.04f, 0.8f, 0.0f, Plaster };
		for (float y : { -18.4f, -17.4f, -16.4f })
			sheet(b, { x0 + 2.5f, y, deck + 0.12f }, kLeft * -1.0f, kFore, 0.3f, 4.7f);
		b.tint = { 0.34f, 0.30f, 0.24f, 0.9f, 0.0f, Plaster }; // joints down the platform's sides
		repeat(b, kFore * 9.5f, 9);
		for (float side : { -1.0f, 1.0f })
			sheet(b, { x0 + 9.5f, side * (wide + 0.03f), 1.5f }, kFore * -side, kUp, 0.25f, 3.4f);
		b.use(sand);
	}
	for (float side : { -1.0f, 1.0f })
	{
		const float y = side * 13.0f, eaves = 17.4f, ridge = 20.6f, reach = 4.7f;
		b.tint = stone;
		repeat(b, kFore * 24.8f, 4);
		b.box(-37.2f - 1.2f, -37.2f + 1.2f, y - 1.2f, y + 1.2f, deck, 17.6f, 0.1f);
		b.tint = edge;
		b.box(-37.2f - 1.6f, -37.2f + 1.6f, y - 1.6f, y + 1.6f, deck, deck + 1.6f, 0.2f);
		b.box(-37.2f - 1.5f, -37.2f + 1.5f, y - 1.5f, y + 1.5f, 16.4f, 17.2f, 0.1f);
		b.tint = { 0.24f, 0.15f, 0.085f, 0.85f, 0.0f, Wood }; // the wood under the tiles
		bar(b, { -37.2f, y - reach + 0.4f, eaves - 0.1f }, { -37.2f, y + reach - 0.4f, eaves - 0.1f }, 0.4f);
		b.use(stone);
		{
			const Stiff stiff(b);
			b.tint = { 0.24f, 0.15f, 0.085f, 0.85f, 0.0f, Wood };
			for (int k = 0; k < 8; ++k)
			{
				const float a = x0 - 0.3f + 12.0f * static_cast<float>(k);
				b.block({ { V3{ a, y - reach, eaves }, V3{ a, y + reach, eaves }, V3{ a, y, ridge - 0.5f } }, { V3{ a + 12.0f, y - reach, eaves }, V3{ a + 12.0f, y + reach, eaves }, V3{ a + 12.0f, y, ridge - 0.5f } } });
			}
			// Tiles: rows of half pipes that overlap.
			const V3 up[2] = { unit(V3{ 0.0f, reach, ridge - eaves }), unit(V3{ 0.0f, -reach, ridge - eaves }) };
			const float len = std::sqrt(reach * reach + (ridge - eaves) * (ridge - eaves)) + 0.3f;
			const Tint tone[2] = { { 0.40f, 0.215f, 0.16f, 0.9f, 0.0f, Plaster }, { 0.335f, 0.17f, 0.13f, 0.9f, 0.0f, Plaster } };
			for (int t = 0; t < 2; ++t)
			{
				b.tint = tone[t];
				b.stamps.clear();
				for (int k = t; k < 48; k += 2)
					b.stamps.push_back({ b.part, b.turnedTo(kFore * (2.0f * static_cast<float>(k))) });
				for (int e = 0; e < 2; ++e)
					for (int r = 0; r < 3; ++r)
					{
						const V3 foot = V3{ x0 + 0.7f, y + (e ? reach + 0.2f : -reach - 0.2f), eaves - 0.1f } + up[e] * (len * static_cast<float>(r) / 3.0f), head = foot + up[e] * (len / 3.0f), n = unit(V3{ 0.0f, e ? ridge - eaves : eaves - ridge, reach });
						const V3 across = kFore * (e ? -1.0f : 1.0f);
						auto ring = [&](V3 o, float lift) { return Ring{ o - across * 1.0f + n * lift, o - across * 0.55f + n * (lift + 0.55f), o + across * 0.55f + n * (lift + 0.55f), o + across * 1.0f + n * lift }; };
						const Ring low = ring(foot, 0.4f), high = ring(head, 0.05f);
						++b.shape;
						for (size_t j = 0; j < 3; ++j)
							b.face({ low[j], low[j + 1u], high[j + 1u], high[j] });
						b.face({ low[0] - n * 0.4f, low[3] - n * 0.4f, low[3], low[2], low[1], low[0] });
					}
			}
			b.tint = tone[0];
			repeat(b, kFore * 8.0f, 12);
			b.block({ { V3{ x0 - 0.3f, y - 0.8f, ridge }, V3{ x0 - 0.3f, y + 0.8f, ridge }, V3{ x0 - 0.3f, y + 0.4f, ridge + 0.75f }, V3{ x0 - 0.3f, y - 0.4f, ridge + 0.75f } }, { V3{ x0 + 7.6f, y - 0.8f, ridge }, V3{ x0 + 7.6f, y + 0.8f, ridge }, V3{ x0 + 7.6f, y + 0.4f, ridge + 0.75f }, V3{ x0 + 7.6f, y - 0.4f, ridge + 0.75f } } });
			b.use(sand);
		}
		// Benches of pale slats.
		b.tint = { 0.55f, 0.53f, 0.42f, 0.8f, 0.0f, Wood };
		repeat(b, kFore * 24.0f, 3);
		for (float k : { -1.1f, 0.0f, 1.1f })
			b.box(-27.0f, -21.0f, y + k - 0.42f, y + k + 0.42f, deck + 2.3f, deck + 2.65f);
		b.tint = kGreyCase;
		for (float x : { -26.2f, -21.8f })
			b.box(x - 0.2f, x + 0.2f, y - 1.3f, y + 1.3f, deck, deck + 2.3f);
		b.use(sand);
		// A bin.
		const float bx = side > 0.0f ? 9.4f : -9.4f;
		b.tint = dark;
		b.turned({ bx, y, deck }, { bx, y, deck + 3.0f }, { { 0.0f, 0.95f }, { 0.85f, 1.25f }, { 0.86f, 1.45f }, { 1.0f, 1.45f }, { 1.0f, 1.1f }, { 0.6f, 1.0f } }, 10);
		// Small signs that hang across the platform.
		for (float x : { -23.6f, 23.8f })
			for (float way : { -1.0f, 1.0f })
			{
				const V3 at = { x, side * 17.6f, 12.4f }, right = kLeft * way;
				b.tint = green;
				b.plaque(at, right, kUp, 7.0f, 3.0f, 0.2f);
				b.tint = paper;
				writing(b, at + kFore * (way * 0.2f) - right * 1.3f, right, kUp, 4.0f, 2.2f, "OT");
				arrow(b, at + kFore * (way * 0.26f) + right * 2.0f, right, kUp, 2.2f, way * side);
				shining(b, { 0.75f, 0.95f, 0.8f }, [&] { writing(b, at + kFore * (way * 0.28f) - right * 1.3f, right, kUp, 4.0f, 2.2f, "OT"); arrow(b, at + kFore * (way * 0.34f) + right * 2.0f, right, kUp, 2.2f, way * side); });
				b.tint = dark;
				bar(b, { x, side * (17.6f + way * 2.4f), 13.8f }, { x, side * (17.6f + way * 2.4f) - side * 1.4f, 17.6f }, 0.1f);
			}
		// Lamps under the roof.
		b.tint = kGreyCase;
		repeat(b, kFore * 24.8f, 3);
		b.box(-27.0f, -22.6f, y - 0.6f, y + 0.6f, 16.5f, 17.2f, 0.1f);
		shining(b, { 0.85f, 0.95f, 1.0f }, [&] { sheet(b, { -24.8f, y, 16.42f }, kLeft, kFore, 0.9f, 4.0f); });
		b.use(sand);
		// The large sign on the roof: arrows and a train to the tracks, the lines on a map to the other side.
		const V3 right = kFore * -side, out = kLeft * side, c = { 0.0f, y, 24.6f };
		b.tint = green;
		b.box(-9.4f, 9.4f, y - 0.4f, y + 0.4f, 20.0f, 28.8f, 0.1f);
		b.tint = paper;
		for (float k : { -1.0f, 0.0f, 1.0f })
			b.plaque(c + right * (6.1f * k) + out * 0.4f - kUp * 0.2f, right, kUp, 5.4f, 7.0f, 0.08f);
		trainMark(b, c + out * 0.5f - kUp * 0.2f, right, kUp, 5.8f, ink, paper);
		b.tint = ink;
		for (float k : { -1.0f, 1.0f })
			arrow(b, c + right * (6.1f * k) + out * 0.54f - kUp * 0.2f, right, kUp, 4.4f, k);
		shining(b, { 0.62f, 0.72f, 0.62f }, [&] {
			for (float k : { -1.0f, 1.0f })
				sheet(b, c + right * (6.1f * k) + out * 0.52f - kUp * 0.2f, right, kUp, 5.3f, 6.9f);
			sheet(b, c + out * 0.68f + kUp * 1.1f, right, kUp, 2.4f, 1.1f);
		});
		b.tint = paper;
		b.plaque(c - out * 0.4f - kUp * 0.7f, right * -1.0f, kUp, 17.6f, 6.6f, 0.08f);
		b.tint = { 0.60f, 0.62f, 0.55f, 0.6f };
		writing(b, c - out * 0.42f + kUp * 3.3f, right * -1.0f, kUp, 8.0f, 1.7f, "TOWZ");
		const Tint line[3] = { { 0.55f, 0.06f, 0.05f, 0.6f }, { 0.06f, 0.20f, 0.50f, 0.6f }, { 0.60f, 0.40f, 0.04f, 0.6f } };
		for (int k = 0; k < 3; ++k)
		{
			const float z = 25.6f - 1.7f * static_cast<float>(k), l = 14.0f - 3.0f * static_cast<float>(k & 1);
			b.tint = line[k];
			sheet(b, V3{ 0.0f, y, z } - out * 0.52f, right * -1.0f, kUp, l, 0.4f);
			b.tint = ink;
			repeat(b, kFore * (l / 5.0f), 6);
			sheet(b, V3{ -l * 0.5f, y, z } - out * 0.56f, right * -1.0f, kUp, 0.7f, 0.7f);
			b.use(ink);
		}
		b.tint = dark;
		for (float x : { -7.0f, 7.0f })
			bar(b, { x, y, ridge - 0.6f }, { x, y, 21.0f }, 0.3f);
	}
	// A clock with two faces.
	b.tint = dark;
	b.turned({ -0.5f, 15.6f, 12.6f }, { 0.5f, 15.6f, 12.6f }, { { 0.0f, 1.8f }, { 1.0f, 1.8f } }, 16);
	bar(b, { 0.0f, 15.6f, 14.2f }, { 0.0f, 15.6f, 17.8f }, 0.16f);
	for (float way : { -1.0f, 1.0f })
	{
		const V3 c = { way * 0.52f, 15.6f, 12.6f }, right = kLeft * way;
		b.tint = paper;
		b.plaque(c, right, kUp, around(0.0f, 0.0f, 1.5f, 16), 0.04f);
		b.tint = ink;
		sheet(b, c + kFore * (way * 0.1f) + kUp * 0.5f, right, kUp, 0.18f, 1.1f);
		sheet(b, c + kFore * (way * 0.1f) + right * 0.35f - kUp * 0.1f, unit(right - kUp * 0.3f), kUp, 0.8f, 0.2f);
		shining(b, { 0.9f, 0.95f, 0.85f }, [&] { b.plaque(c, right, kUp, around(0.0f, 0.0f, 1.45f, 12), 0.09f); });
	}

	teamBelt(b, grown(plan, 0.3f), 2.8f, 1.8f);
	sandbags(b, { 44.6f, -10.0f, deck }, { 44.6f, 12.0f, deck });
	sandbags(b, { -44.4f, 12.0f, deck }, { -44.4f, -10.0f, deck });
	sandbags(b, { 32.0f, 19.6f, deck }, { 12.0f, 19.6f, deck });
	sandbags(b, { -34.0f, -19.6f, deck }, { -14.0f, -19.6f, deck });
	flagOfTheirs(b, { 0.0f, -3.5f, deck - 0.2f });
}

// A tyre on its rim: its middle, the way its axle points.
void oldTyre(Builder &b, V3 at, V3 axle, float r)
{
	const V3 to = unit(axle) * (r * 0.36f);
	b.tint = kRubber;
	b.turned(at - to, at + to, { { 0.0f, r * 0.6f }, { 0.04f, r * 0.9f }, { 0.25f, r }, { 0.75f, r }, { 0.96f, r * 0.9f }, { 1.0f, r * 0.6f } }, 16, false);
	b.tint = { 0.47f, 0.45f, 0.40f, 0.5f, 0.2f };
	b.turned(at - to * 0.7f, at + to * 0.75f, { { 0.0f, 0.0f }, { 0.0f, r * 0.62f }, { 0.9f, r * 0.62f }, { 0.6f, r * 0.42f }, { 1.0f, r * 0.2f }, { 1.0f, 0.0f } }, 12, false);
}
// A pump for petrol: a tin case, a dial and small windows on both faces, a hose at its side.
void petrolPump(Builder &b, float x, float y, float z, float side)
{
	const Tint tin = { 0.56f, 0.50f, 0.49f, 0.6f, 0.0f, Smooth, 0.42f, 0.22f, 0.11f }, dark = { 0.05f, 0.05f, 0.055f, 0.4f };
	b.tint = tin;
	b.box(x - 1.8f, x + 1.8f, y - 1.3f, y + 1.3f, z, z + 7.0f, 0.15f);
	b.tint = kGreyCase;
	b.box(x - 2.0f, x + 2.0f, y - 1.5f, y + 1.5f, z + 6.9f, z + 7.4f, 0.12f);
	b.box(x - 2.0f, x + 2.0f, y - 1.5f, y + 1.5f, z, z + 0.4f, 0.1f);
	for (float way : { -1.0f, 1.0f })
	{
		const V3 right = kFore * -way, o = { x, y + way * 1.3f, z };
		b.tint = kWhiteTin;
		b.plaque(o + kUp * 5.3f, right, kUp, 2.9f, 2.3f, 0.12f);
		b.tint = dark;
		b.plaque(o + kUp * 5.6f + kLeft * (way * 0.12f), right, kUp, 2.2f, 1.0f, 0.06f);
		b.plaque(o + kUp * 3.3f, right, kUp, 1.7f, 0.8f, 0.1f);
		b.tint = { 0.55f, 0.07f, 0.05f, 0.5f };
		sheet(b, o + kUp * 4.55f + kLeft * (way * 0.18f), right, kUp, 2.2f, 0.3f);
		shining(b, { 1.0f, 0.95f, 0.75f }, [&] { sheet(b, o + kUp * 5.6f + kLeft * (way * 0.24f), right, kUp, 2.0f, 0.8f); });
	}
	b.tint = dark;
	const V3 hose[5] = { { x + side * 1.8f, y, z + 5.8f }, { x + side * 2.5f, y + 0.4f, z + 5.0f }, { x + side * 2.6f, y + 0.5f, z + 2.0f }, { x + side * 2.2f, y - 0.2f, z + 1.2f }, { x + side * 2.0f, y - 0.6f, z + 4.4f } };
	for (int i = 0; i < 4; ++i)
		bar(b, hose[i], hose[i + 1], 0.16f);
	b.tint = kGreyCase;
	b.box(x + side * 2.0f - 0.25f, x + side * 2.0f + 0.25f, y - 0.9f, y - 0.3f, z + 4.2f, z + 5.2f, 0.05f);
}
// The petrol station: a small house of old plaster under tiles, a sign on its roof, two pumps on their island.
void petrolStation(Builder &b)
{
	begin(b);
	b.gives(14.0f, 28.0f, 10.0f);
	b.gives(-13.0f, 9.0f, 10.0f);
	const Tint plaster = { 0.54f, 0.425f, 0.315f, 0.92f, 0.0f, Concrete, 0.40f, 0.33f, 0.26f }, damp = { 0.40f, 0.35f, 0.29f, 0.95f, 0.0f, Concrete }, foot = { 0.40f, 0.26f, 0.17f, 0.95f, 0.0f, Concrete }, slabs = { 0.51f, 0.40f, 0.28f, 0.92f, 0.0f, Ground }, wood = { 0.25f, 0.155f, 0.09f, 0.85f, 0.0f, Wood }, teal = { 0.14f, 0.21f, 0.18f, 0.6f, 0.0f, Plaster };
	const float x0 = -16.7f, x1 = 14.9f, y0 = 7.5f, y1 = 31.7f, my = 19.8f, eave = 17.6f, ridge = 25.2f;
	const V3 warm = { 1.0f, 0.80f, 0.46f };
	b.tint = plaster;
	b.box(x0, x1, y0, y1, -0.3f, eave + 0.6f);
	b.tint = foot;
	belt(b, rect(x0, x1, y0, y1), { { 0.15f, -0.3f }, { 0.15f, 1.6f }, { 0.0f, 1.9f } });
	for (int k = 0; k < 2; ++k) // the gables, damp at their tops
	{
		const WallSide s = sideOf(k ? Back : Front, x0, x1, y0, y1);
		const float m = s.width * 0.5f;
		b.tint = damp;
		b.plaque(s.at(m, eave), s.right, kUp, { { -m, 0.0f }, { m, 0.0f }, { 0.0f, ridge - eave - 0.6f } }, 0.12f);
		b.tint = wood;
		b.louvre(s.at(m, eave + 3.2f, 0.12f), s.right, kUp, 3.4f, 2.6f, 5, 0.3f);
		bareBricks(b, s, { { s.width - 4.2f, 13.6f } });
	}

	// The roof: boards below, rows of tiles above, a ridge.
	{
		const float rx0 = -18.7f, rx1 = 16.6f, reach = 13.8f, fall = (ridge - eave + 0.6f) / reach, low = eave - 0.8f;
		b.tint = wood;
		for (float side : { -1.0f, 1.0f })
		{
			auto end = [&](float x) { return Ring{ { x, my + side * reach, low - 0.2f }, { x, my + side * reach, low + 0.4f }, { x, my, ridge }, { x, my, ridge - 0.6f } }; };
			std::vector<Ring> board = { end(rx0 + 0.2f), end(rx1 - 0.2f) };
			Builder::orient(board);
			b.block({ board[0], board[1] });
		}
		const Stiff stiff(b);
		const float len = reach * std::sqrt(1.0f + fall * fall) + 0.2f, wide = 1.96f;
		const Tint tone[2] = { { 0.42f, 0.26f, 0.205f, 0.9f, 0.0f, Plaster }, { 0.36f, 0.215f, 0.17f, 0.9f, 0.0f, Plaster } };
		for (int t = 0; t < 2; ++t)
		{
			b.tint = tone[t];
			b.stamps.clear();
			for (int k = t; k < 18; k += 2)
				b.stamps.push_back({ b.part, b.turnedTo(kFore * (wide * static_cast<float>(k))) });
			for (int e = 0; e < 2; ++e)
			{
				const V3 up = unit(V3{ 0.0f, e ? -1.0f : 1.0f, fall }), across = kFore * (e ? -1.0f : 1.0f), n = cross(across, up);
				for (int r = 0; r < 6; ++r)
				{
					const V3 o = V3{ rx0 + wide * 0.5f, my + (e ? reach + 0.2f : -reach - 0.2f), low + 0.3f } + up * (len * static_cast<float>(r) / 6.0f), h = o + up * (len / 6.0f);
					auto ring = [&](V3 p, float lift) { return Ring{ p - across * 0.98f + n * lift, p - across * 0.5f + n * (lift + 0.5f), p + across * 0.5f + n * (lift + 0.5f), p + across * 0.98f + n * lift }; };
					const Ring a = ring(o, 0.45f), c = ring(h, 0.08f);
					++b.shape;
					for (size_t j = 0; j < 3; ++j)
						b.face({ a[j], a[j + 1u], c[j + 1u], c[j] });
					b.face({ a[0] - n * 0.4f, a[3] - n * 0.4f, a[3], a[2], a[1], a[0] });
				}
			}
		}
		b.tint = tone[0];
		repeat(b, kFore * 5.04f, 7);
		b.block({ { V3{ rx0, my - 0.9f, ridge + 0.1f }, V3{ rx0, my + 0.9f, ridge + 0.1f }, V3{ rx0, my + 0.4f, ridge + 0.9f }, V3{ rx0, my - 0.4f, ridge + 0.9f } }, { V3{ rx0 + 4.8f, my - 0.9f, ridge + 0.1f }, V3{ rx0 + 4.8f, my + 0.9f, ridge + 0.1f }, V3{ rx0 + 4.8f, my + 0.4f, ridge + 0.9f }, V3{ rx0 + 4.8f, my - 0.4f, ridge + 0.9f } } });
		b.use(plaster);
	}

	// The side with the door, to the pumps.
	{
		const WallSide s = sideOf(Right, x0, x1, y0, y1);
		b.tint = wood;
		b.plaque(s.at(9.4f, 7.0f), s.right, kUp, 8.6f, 13.0f, 0.3f);
		door(b, s.at(9.4f, 0.8f, 0.3f), s.right, 7.0f, 11.8f, { 0.20f, 0.12f, 0.085f, 0.7f, 0.0f, Wood });
		b.tint = { 0.09f, 0.12f, 0.20f, 0.08f };
		b.plaque(s.at(9.4f, 9.6f, 0.6f), s.right, kUp, 5.2f, 4.6f, 0.08f);
		shining(b, warm, [&] { sheet(b, s.at(9.4f, 9.6f, 0.76f), s.right, kUp, 5.0f, 4.4f); });
		glaze(b, s, { { 23.8f, 11.4f } }, { 11.6f, 6.8f, 2, 0, teal, { 0.10f, 0.11f, 0.11f, 0.08f } }, 0x1u);
		nailed(b, s, { { 23.8f, 11.4f } }, 11.6f, 6.8f);
		const Tint tin[4] = { { 0.55f, 0.10f, 0.06f, 0.5f }, { 0.60f, 0.45f, 0.10f, 0.5f }, { 0.12f, 0.28f, 0.45f, 0.5f }, { 0.55f, 0.52f, 0.45f, 0.5f } };
		for (int k = 0; k < 9; ++k) // cans in the window
		{
			b.tint = tin[k % 4];
			b.plaque(s.at(19.2f + 1.15f * static_cast<float>(k), 8.7f + (k % 3 == 1 ? 0.3f : 0.0f), 0.4f), s.right, kUp, 0.8f, 1.2f + (k % 3 == 1 ? 0.6f : 0.0f), 0.1f);
		}
		b.tint = { 0.20f, 0.045f, 0.075f, 0.95f, 0.0f, Cloth };
		b.box(-10.7f, -3.9f, 2.6f, 7.1f, 0.7f, 0.95f);
		b.tint = kIron; // the lantern by the door
		bar(b, s.at(4.6f, 16.6f), s.at(4.6f, 16.6f, 1.4f), 0.14f);
		b.turned(s.at(4.6f, 16.2f, 1.4f), s.at(4.6f, 16.9f, 1.4f), { { 0.0f, 0.95f }, { 1.0f, 0.2f } }, 8);
		b.tint = { 0.66f, 0.47f, 0.10f, 0.3f };
		b.turned(s.at(4.6f, 14.3f, 1.4f), s.at(4.6f, 16.2f, 1.4f), { { 0.0f, 0.5f }, { 0.2f, 0.8f }, { 1.0f, 0.8f } }, 8);
		shining(b, { 1.0f, 0.78f, 0.36f }, [&] { b.turned(s.at(4.6f, 14.2f, 1.4f), s.at(4.6f, 16.2f, 1.4f), { { 0.0f, 0.55f }, { 0.2f, 0.88f }, { 1.0f, 0.88f } }, 8); });
	}
	b.tint = foot;
	belt(b, rect(x0, x1, -7.4f, 7.5f), { { 0.0f, -0.3f }, { 0.0f, 0.8f } });
	floored(b, rect(x0, x1, -7.4f, 7.5f), 0.8f, 7.5f, slabs);

	// The front: a boarded notice, the telephone, a poster, a grating.
	auto notice = [&](const WallSide &s, P2 at, float w, float h) {
		b.tint = wood;
		b.plaque(s.at(at.x, at.y), s.right, kUp, w, h, 0.35f);
		b.tint = { 0.42f, 0.34f, 0.20f, 0.8f, 0.0f, Plaster };
		b.plaque(s.at(at.x, at.y, 0.35f), s.right, kUp, w - 0.9f, h - 0.9f, 0.05f);
		b.tint = { 0.17f, 0.10f, 0.05f, 0.7f };
		writing(b, s.at(at.x, at.y + h * 0.33f, 0.42f), s.right, kUp, w - 1.4f, h * 0.2f, "FXTO");
		for (int k = 0; k < 5; ++k)
			sheet(b, s.at(at.x - (k & 1 ? 0.4f : 0.0f), at.y + h * (0.14f - 0.12f * static_cast<float>(k)), 0.44f), s.right, kUp, w * (k & 1 ? 0.5f : 0.68f), h * 0.045f);
	};
	auto poster = [&](const WallSide &s, P2 at, float w, float h) {
		b.tint = { 0.15f, 0.10f, 0.32f, 0.7f, 0.0f, Plaster };
		b.plaque(s.at(at.x, at.y), s.right, kUp, w, h, 0.12f);
		b.tint = { 0.60f, 0.42f, 0.36f, 0.8f, 0.0f, Plaster };
		b.plaque(s.at(at.x, at.y, 0.12f), s.right, kUp, w - 0.9f, h - 0.9f, 0.04f);
		b.tint = { 0.66f, 0.56f, 0.12f, 0.6f };
		b.plaque(s.at(at.x, at.y + h * 0.17f, 0.16f), s.right, kUp, around(0.0f, 0.0f, w * 0.27f, 12), 0.03f);
		b.tint = { 0.45f, 0.06f, 0.10f, 0.6f };
		writing(b, s.at(at.x, at.y - h * 0.24f, 0.18f), s.right, kUp, w - 1.2f, h * 0.26f, "WZ");
	};
	auto grating = [&](const WallSide &s, P2 at, float w, float h) {
		b.tint = kGreyCase;
		b.plaque(s.at(at.x, at.y), s.right, kUp, w, h, 0.3f);
		b.tint = kGrille;
		b.louvre(s.at(at.x, at.y, 0.3f), s.right, kUp, w - 0.8f, h - 0.8f, 6, 0.25f);
	};
	{
		const WallSide s = sideOf(Front, x0, x1, y0, y1);
		notice(s, { 7.6f, 12.4f }, 6.4f, 8.0f);
		poster(s, { 15.6f, 10.0f }, 4.8f, 6.4f);
		grating(s, { 11.4f, 4.0f }, 6.0f, 4.4f);
		const Tint orange = { 0.68f, 0.20f, 0.015f, 0.45f, 0.0f, Plaster };
		b.tint = orange; // the telephone in its hood
		b.box(14.8f, 16.9f, 11.3f, 11.7f, 6.9f, 12.3f, 0.1f);
		b.box(14.8f, 16.9f, 14.0f, 14.4f, 6.9f, 12.3f, 0.1f);
		b.box(14.8f, 16.9f, 11.3f, 14.4f, 11.8f, 12.3f, 0.1f);
		b.box(14.8f, 16.9f, 11.3f, 14.4f, 6.9f, 7.3f, 0.1f);
		b.tint = { 0.09f, 0.09f, 0.10f, 0.5f };
		b.box(14.8f, 15.1f, 11.6f, 14.1f, 7.2f, 11.9f);
		b.box(15.1f, 15.9f, 12.2f, 13.9f, 7.9f, 11.0f, 0.1f);
		b.tint = kGreyCase;
		b.plaque({ 15.9f, 13.3f, 9.4f }, kOnFront, kUp, 0.9f, 1.2f, 0.05f);
		b.tint = kBore;
		bar(b, { 16.1f, 12.4f, 8.6f }, { 16.1f, 12.4f, 10.6f }, 0.22f);
		shining(b, { 0.9f, 0.95f, 1.0f }, [&] { sheet(b, { 15.9f, 12.85f, 11.76f }, kLeft, kFore, 2.0f, 1.4f); });
	}
	{
		const WallSide s = sideOf(Left, x0, x1, y0, y1);
		poster(s, { 5.9f, 10.6f }, 3.0f, 5.0f);
		notice(s, { 10.9f, 12.6f }, 4.6f, 7.8f);
		glaze(b, s, { { 20.0f, 10.4f } }, { 7.0f, 6.0f, 0, 0, teal, { 0.10f, 0.105f, 0.10f, 0.08f } }, 0x1u);
		b.tint = kGreyCase;
		repeat(b, s.right * 1.17f, 5);
		bar(b, s.at(17.66f, 7.4f, 0.7f), s.at(17.66f, 13.4f, 0.7f), 0.14f);
		b.use(plaster);
		grating(s, { 8.4f, 3.4f }, 4.0f, 4.2f);
		b.tint = kIron; // the meter and its cable
		b.plaque(s.at(27.8f, 8.0f), s.right, kUp, 1.8f, 3.0f, 0.7f, 0.1f);
		bar(b, s.at(27.8f, 0.0f, 0.2f), s.at(27.8f, 6.6f, 0.2f), 0.2f);
		b.tint = { 0.45f, 0.50f, 0.48f, 0.2f };
		b.plaque(s.at(27.8f, 8.5f, 0.7f), s.right, kUp, 1.0f, 0.8f, 0.05f);
		gutter(b, s, 30.3f, 1.6f, eave - 0.8f, 0.4f, kGreyCase);
		bareBricks(b, s, { { 3.6f, 15.4f } });
	}
	{
		const WallSide s = sideOf(Back, x0, x1, y0, y1);
		notice(s, { 17.0f, 12.4f }, 6.4f, 8.0f);
		poster(s, { 8.6f, 9.8f }, 4.8f, 6.4f);
		grating(s, { 12.8f, 3.8f }, 6.0f, 4.4f);
	}

	// The sign that lies on the roof's slope.
	{
		const V3 up = unit(V3{ 0.0f, 0.44f, 1.0f }), c = { -0.7f, 7.7f, 20.3f };
		board(b, c, kFore, up, { 22.0f, 5.0f, { 0.45f, 0.40f, 0.12f, 0.7f, 0.0f, Plaster }, { 0.38f, 0.12f, 0.035f, 0.7f, 0.0f, Plaster }, { 0.24f, 0.05f, 0.035f, 0.6f }, "HOZT", Lantern, 0.5f });
		b.tint = kIron;
		for (float x : { -9.0f, 7.6f })
			bar(b, c + V3{ x, 0.1f, 1.2f }, { c.x + x, c.y + 2.2f, 20.4f }, 0.16f);
	}

	// The island with its pumps, a bin with a rag on its rim, tyres.
	b.tint = foot;
	b.box(-10.0f, 5.5f, -28.8f, -23.0f, -0.3f, 0.7f, 0.15f);
	b.tint = slabs;
	b.box(-9.7f, 5.2f, -28.5f, -23.3f, 0.6f, 0.85f, 0.05f);
	petrolPump(b, 0.6f, -26.0f, 0.8f, 1.0f);
	petrolPump(b, -6.0f, -26.0f, 0.8f, -1.0f);
	b.tint = { 0.42f, 0.06f, 0.05f, 0.6f, 0.0f, Smooth, 0.28f, 0.13f, 0.08f };
	b.loft({ flat(rect(7.4f, 9.6f, -27.0f, -24.8f), -0.2f), flat(rect(7.1f, 9.9f, -27.3f, -24.5f), 3.4f), flat(rect(7.5f, 9.5f, -26.9f, -24.9f), 3.4f), flat(rect(7.5f, 9.5f, -26.9f, -24.9f), 2.6f) }, false, false);
	b.tint = { 0.52f, 0.42f, 0.30f, 0.95f };
	b.box(7.5f, 9.5f, -26.9f, -24.9f, 2.4f, 2.7f);
	b.tint = kGrille;
	bar(b, { 8.6f, -25.8f, 2.6f }, { 10.0f, -25.6f, 5.4f }, 0.16f);
	oldTyre(b, { 16.5f, 21.4f, 1.9f }, { 0.92f, 0.1f, 0.42f }, 2.1f);
	oldTyre(b, { -18.4f, 10.4f, 1.9f }, { -0.9f, 0.1f, 0.5f }, 2.1f);
	oldTyre(b, { -19.6f, 7.0f, 1.0f }, { -0.25f, -0.1f, 1.0f }, 2.0f);
	oldTyre(b, { -22.3f, 9.6f, 0.75f }, { 0.0f, 0.0f, 1.0f }, 2.0f);

	teamBand(b, rect(x0, x1, y0, y1), 15.4f, 1.6f, 0.9f);
	sandbags(b, { 17.6f, 29.0f, 0.0f }, { 17.6f, 24.0f, 0.0f });
	sandbags(b, { 12.0f, 34.2f, 0.0f }, { -2.0f, 34.2f, 0.0f });
	sandbags(b, { 0.0f, 0.4f, 0.8f }, { 13.0f, 0.4f, 0.8f });
	sandbags(b, { -20.0f, 24.0f, 0.0f }, { -20.0f, 14.0f, 0.0f });
	flagOfTheirs(b, { 0.0f, 11.6f, 19.5f });
}

// The way down to the underground: a stair under a roof of concrete at each end, a grating over the tunnel between them.
void undergroundStairs(Builder &b)
{
	begin(b);
	b.gives(9.0f, 34.0f, 9.0f);
	b.gives(-9.0f, -42.0f, 9.0f);
	const Tint slab = { 0.47f, 0.475f, 0.465f, 0.85f, 0.0f, Concrete }, earth = { 0.42f, 0.315f, 0.21f, 0.98f, 0.0f, Concrete }, wall = { 0.45f, 0.35f, 0.285f, 0.92f, 0.0f, Concrete, 0.35f, 0.26f, 0.20f }, post = { 0.52f, 0.47f, 0.32f, 0.9f, 0.0f, Concrete }, dark = { 0.20f, 0.205f, 0.21f, 0.85f, 0.0f, Concrete }, tread = { 0.47f, 0.43f, 0.31f, 0.9f, 0.0f, Concrete }, seam = { 0.22f, 0.215f, 0.21f, 0.9f, 0.0f, Plaster };
	const V3 cold = { 0.85f, 0.94f, 1.0f };
	for (float side : { -1.0f, 1.0f })
	{
		auto box = [&](float xa, float xb, float ya, float yb, float za, float zb, float bevel = 0.0f) { b.box(xa, xb, side > 0.0f ? ya : -yb, side > 0.0f ? yb : -ya, za, zb, bevel); };
		// The walls round the stair, capped.
		for (float x : { -9.5f, 9.5f })
		{
			b.tint = wall;
			box(x - 0.7f, x + 0.7f, 25.4f, 50.2f, -0.3f, 7.4f);
			b.tint = post;
			box(x - 0.9f, x + 0.9f, 25.2f, 50.3f, 7.3f, 8.1f, 0.12f);
		}
		b.tint = wall;
		box(-9.0f, 9.0f, 25.4f, 26.8f, -0.3f, 9.2f);
		b.tint = post;
		box(-9.4f, 9.4f, 25.2f, 27.0f, 9.1f, 9.9f, 0.12f);
		// The steps, that go down into the dark.
		b.tint = tread;
		for (int k = 0; k < 4; ++k)
		{
			const float y = 50.0f - 3.4f * static_cast<float>(k);
			box(-8.8f, 8.8f, y - 3.4f, y, -0.3f, 2.6f - 0.68f * static_cast<float>(k), 0.06f);
		}
		b.tint = { 0.60f, 0.45f, 0.08f, 0.8f, 0.0f, Plaster }; // a yellow line on each edge
		for (int k = 0; k < 4; ++k)
		{
			const float y = 50.0f - 3.4f * static_cast<float>(k + 1) + 0.3f;
			sheet(b, { 0.0f, side * y, 2.65f - 0.68f * static_cast<float>(k) }, kLeft, kFore * -1.0f, 0.4f, 17.2f);
		}
		b.tint = kBore;
		box(-8.8f, 8.8f, 26.6f, 36.6f, -0.3f, 0.1f);
		shining(b, { 0.62f, 0.72f, 0.80f }, [&] { sheet(b, { 0.0f, side * 31.0f, 0.16f }, kLeft, kFore * -1.0f, 7.0f, 15.0f); });
		b.tint = kSteel; // handrails
		for (float x : { -8.4f, 0.0f, 8.4f })
		{
			bar(b, { x, side * 49.6f, 6.0f }, { x, side * 36.4f, 3.2f }, 0.18f);
			for (float t : { 0.0f, 0.5f, 1.0f })
				bar(b, { x, side * (49.6f - 13.2f * t), 6.0f - 2.8f * t }, { x, side * (49.6f - 13.2f * t), 2.4f - 2.5f * t }, 0.14f);
		}
		// Posts, dark at the foot, and the roof with earth on it.
		for (float x : { -10.0f, 10.0f })
			for (float y : { 28.6f, 45.6f })
			{
				b.tint = post;
				box(x - 1.0f, x + 1.0f, y - 1.0f, y + 1.0f, 6.6f, 14.4f, 0.1f);
				b.tint = dark;
				box(x - 1.12f, x + 1.12f, y - 1.12f, y + 1.12f, -0.3f, 6.8f, 0.1f);
			}
		const Line lid = rect(-11.4f, 11.4f, side > 0.0f ? 25.6f : -50.0f, side > 0.0f ? 50.0f : -25.6f);
		b.tint = slab;
		tray(b, lid, 14.1f, 4.4f, slab, earth, 1.2f);
		{
			const Stiff stiff(b);
			b.tint = slab; // (its underside)
			Ring below = flat(lid, 14.08f);
			std::reverse(below.begin(), below.end());
			++b.shape;
			b.face(below);
		}
		b.tint = earth;
		b.plate(grown(lid, -1.3f), 15.0f, 17.6f, 0.1f);
		for (int i = 0; i < 4; ++i) // joints between its stones
		{
			const WallSide s = sideOf(static_cast<Facing>(i), lid[0].x, lid[1].x, lid[0].y, lid[2].y);
			b.tint = seam;
			repeat(b, s.right * (s.width / 4.0f), 3);
			sheet(b, s.at(s.width * 0.25f, 16.3f, 0.04f), s.right, kUp, 0.24f, 4.3f);
			b.use(seam);
		}
		{
			const float tuft[5][2] = { { -5.0f, 30.0f }, { 6.0f, 33.0f }, { -2.0f, 41.0f }, { 7.0f, 45.0f }, { -7.4f, 46.0f } };
			b.tint = { 0.24f, 0.25f, 0.11f, 0.95f };
			for (const float *t : tuft)
				for (int k = 0; k < 5; ++k)
				{
					const float a = 1.2566f * static_cast<float>(k) + t[0];
					b.turned({ t[0], side * t[1], 17.5f }, { t[0] + 0.9f * std::cos(a), side * t[1] + 0.9f * std::sin(a), 18.9f }, { { 0.0f, 0.25f }, { 1.0f, 0.02f } }, 3);
				}
		}
		// Lamps below the roof.
		b.tint = kWhiteTin;
		for (float y : { 32.0f, 43.0f })
			box(-3.0f, 3.0f, y - 0.6f, y + 0.6f, 13.6f, 14.1f, 0.05f);
		shining(b, cold, [&] {
			for (float y : { 32.0f, 43.0f })
				sheet(b, { 0.0f, side * y, 13.55f }, kLeft, kFore, 0.8f, 5.4f);
		});
		// The sign over the stair: a train, and the lines that stop here in four colours.
		{
			const V3 right = kFore * -side, out = kLeft * side, c = { 0.0f, side * 49.5f, 21.0f };
			const Tint paper = { 0.60f, 0.52f, 0.545f, 0.6f, 0.0f, Plaster }, ink = { 0.12f, 0.08f, 0.17f, 0.6f };
			b.tint = kGreyCase;
			box(-6.0f, 6.0f, 49.0f, 49.5f, 17.8f, 23.5f, 0.1f);
			b.tint = paper;
			b.plaque(c, right, kUp, 11.4f, 4.6f, 0.1f);
			trainMark(b, c + out * 0.1f + kUp * 0.95f, right, kUp, 2.5f, ink, paper);
			b.tint = ink;
			for (float k : { -1.0f, 1.0f })
				arrow(b, c + out * 0.18f + kUp * 0.95f + right * (3.2f * k), right, kUp, 1.9f, -k);
			const Tint disc[4] = { { 0.62f, 0.13f, 0.02f, 0.5f }, { 0.62f, 0.27f, 0.02f, 0.5f }, { 0.08f, 0.26f, 0.55f, 0.5f }, { 0.23f, 0.12f, 0.40f, 0.5f } };
			for (int k = 0; k < 4; ++k)
			{
				const V3 o = c + right * (2.1f * (static_cast<float>(k) - 1.5f)) - kUp * 1.25f + out * 0.1f;
				b.tint = disc[k];
				b.plaque(o, right, kUp, around(0.0f, 0.0f, 0.85f, 12), 0.05f);
				b.tint = { 0.72f, 0.70f, 0.66f, 0.6f };
				glyph(b, o + out * 0.05f, right, kUp, 1.05f, "BOCT"[k]);
			}
			shining(b, { 0.95f, 0.84f, 0.88f }, [&] {
				for (float k : { -1.0f, 1.0f })
					sheet(b, c + out * 0.14f + right * (3.4f * k) + kUp * 0.95f, right, kUp, 4.4f, 2.3f);
			});
		}
	}
	// The grating.
	b.tint = kGrille;
	b.box(-8.2f, 8.2f, -25.2f, 25.2f, -0.3f, 0.7f);
	{
		const Stiff stiff(b);
		const Tint iron = { 0.33f, 0.36f, 0.375f, 0.55f, 0.2f, Smooth };
		b.tint = iron;
		repeat(b, kLeft * 12.5f, 4);
		for (float x : { -8.2f, 0.0f, 8.2f })
			b.box(x - 0.3f, x + 0.3f, -25.2f, -12.6f, 0.0f, 1.7f);
		repeat(b, kLeft * 1.0f, 50);
		for (float x : { -4.1f, 4.1f })
		{
			b.face({ { x - 3.8f, -24.8f, 1.55f }, { x + 3.8f, -24.8f, 1.55f }, { x + 3.8f, -24.35f, 1.55f }, { x - 3.8f, -24.35f, 1.55f } });
			b.face({ { x - 3.8f, -24.8f, 0.6f }, { x + 3.8f, -24.8f, 0.6f }, { x + 3.8f, -24.8f, 1.55f }, { x - 3.8f, -24.8f, 1.55f } });
			b.face({ { x + 3.8f, -24.35f, 0.6f }, { x - 3.8f, -24.35f, 0.6f }, { x - 3.8f, -24.35f, 1.55f }, { x + 3.8f, -24.35f, 1.55f } });
		}
		b.use(iron);
	}
	shining(b, { 0.30f, 0.33f, 0.30f }, [&] { sheet(b, { 0.0f, 0.0f, 0.74f }, kLeft, kFore * -1.0f, 44.0f, 14.0f); });

	for (float side : { -1.0f, 1.0f })
	{
		teamBand(b, rect(-11.4f, 11.4f, side > 0.0f ? 25.6f : -50.0f, side > 0.0f ? 50.0f : -25.6f), 14.9f, 1.8f, 0.9f);
		sandbags(b, { 6.0f, side * 53.0f, 0.0f }, { -2.0f, side * 53.0f, 0.0f });
		sandbags(b, { 14.0f, side * 44.0f, 0.0f }, { 14.0f, side * 32.0f, 0.0f });
		sandbags(b, { -14.0f, side * 32.0f, 0.0f }, { -14.0f, side * 44.0f, 0.0f });
	}
	flagOfTheirs(b, { -0.9f, 34.4f, 17.6f });
}
}

const std::vector<Design> &designsTownsAsiaCity()
{
	static const std::vector<Design> s_designs = {
		bright(1.48f, { "cbapt01", {}, {}, {}, squareFlats, false, true }),
		bright(1.4f, { "cbnaptbuil", {}, {}, {}, brickFlats, false, true }),
		bright(1.18f, { "cbnaptsingle", {}, {}, {}, longFlats, false, true }),
		bright(1.18f, { "cbnaptcom", {}, {}, {}, twinFlats, false, true, 4096u }),
		bright(1.08f, { "cbnaptunit", {}, {}, {}, oldHouse, false, true }),
		bright(1.55f, { "cbnretal02", {}, {}, {}, grillHouse, false, true }),
		bright(1.4f, { "cbnretal05", {}, {}, {}, practices, false, true }),
		bright(1.33f, { "cbnarcade", {}, {}, {}, arcade, false, true }),
		bright(1.46f, { "cbniteclub", {}, {}, {}, danceHall, false, true }),
		bright(1.76f, { "cbnelecrtl", {}, {}, {}, electronics, false, true }),
		bright(1.47f, { "cbndealers", {}, {}, {}, carDealer, false, true }),
		bright(1.44f, { "cbnbank", {}, {}, {}, bankTower, false, true }),
		bright(1.53f, { "cbnoffice1", {}, {}, {}, smallOffice, false, true }),
		bright(1.4f, { "cbnhongk03", {}, {}, {}, glassBlock, false, true }),
		bright(1.72f, { "cbnhongk01", {}, {}, {}, skyTower, false, true, 4096u }),
		bright(1.54f, { "cbnhongk02", {}, {}, {}, megaHotel, false, true, 4096u }),
		bright(1.4f, { "cbngovbuil", {}, {}, {}, townHall, false, true }),
		bright(1.70f, { "cbnmegamal", {}, {}, {}, mall, false, true }),
		bright(1.4f, { "cbntvstat", {}, {}, {}, televisionTower, false, true }),
		bright(1.78f, { "cbnbtraist", {}, {}, {}, ironStation, false, true }),
		bright(1.47f, { "cbntraist", {}, {}, {}, halt, false, true }),
		bright(1.51f, { "cbngasst", {}, {}, {}, petrolStation, false, true }),
		bright(1.33f, { "cbnsubst", {}, {}, {}, undergroundStairs, false, true }),
		bright(1.64f, { "cbnapart01_tr", {}, {}, {}, [](Builder &b) { ground(b, { -22.9f, 39.1f, -22.4f, 22.7f, kLawn, true, { { 19.7f, 38.4f, -2.5f, 2.9f } }, true }); }, false, true, 1024u }),
		bright(1.36f, { "cbnaptcom_tr", {}, {}, {}, [](Builder &b) { ground(b, { -106.3f, 111.3f, -39.7f, 38.9f, kDryLawn, true, {} }); }, false, true, 1024u }),
		bright(1.54f, { "cbnbank_tr", {}, {}, {}, [](Builder &b) { ground(b, { -66.8f, 66.9f, -50.0f, 50.0f, { 0.17f, 0.25f, 0.085f, 0.95f, 0.0f, Earth }, true, { { 17.4f, 23.6f, 30.7f, 49.4f }, { -26.6f, -20.4f, 30.7f, 49.4f } } }); }, false, true, 1024u }),
		bright(1.58f, { "cbnhongk02_tr", {}, {}, {}, [](Builder &b) { ground(b, { -192.1f, 192.2f, -153.0f, 141.6f, { 0.25f, 0.33f, 0.12f, 0.95f, 0.0f, Earth }, true, { { 14.4f, 22.4f, -152.0f, -125.5f }, { -47.6f, -39.6f, -152.0f, -125.5f } } }); }, false, true, 2048u }),
		bright(1.57f, { "cbnmegamal_tr", {}, {}, {}, [](Builder &b) { ground(b, { -51.1f, 59.0f, -71.1f, 71.1f, kGreyYard, false, { { 31.2f, 57.4f, 55.6f, 61.2f }, { 31.2f, 57.4f, 48.0f, 53.4f }, { 39.4f, 57.4f, 33.0f, 38.6f }, { 39.4f, 57.4f, 25.6f, 31.0f }, { -7.3f, -2.0f, 48.0f, 69.8f }, { -2.0f, 12.0f, 55.6f, 61.2f }, { -2.0f, 12.0f, 48.0f, 53.4f } }, false, { { { 57.4f, -69.4f }, { 57.4f, -62.4f }, { 35.0f, -52.8f }, { 32.8f, -59.5f } }, { { -14.6f, -69.8f }, { 10.6f, -58.6f }, { 8.2f, -53.4f }, { -20.6f, -66.0f }, { -20.6f, -69.8f } } } }); }, false, true, 1024u }),
		bright(1.58f, { "cbnoffice1_tr", {}, {}, {}, [](Builder &b) { ground(b, { -23.0f, 39.1f, -22.4f, 22.7f, kGreyYard, false, { { 19.7f, 38.4f, -2.5f, 2.9f } }, true }); }, false, true, 1024u }),
		bright(1.62f, { "cbnretal01_tr", {}, {}, {}, [](Builder &b) { ground(b, { -26.9f, 30.2f, -17.2f, 17.4f, kGreyYard, false, { { -26.0f, 29.7f, -2.5f, 2.9f } } }); }, false, true, 1024u }),
	};
	return s_designs;
}

}
}
}
