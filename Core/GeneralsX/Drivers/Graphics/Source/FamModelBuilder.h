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

// FILE: FamModelBuilder.h ///////////////////////////////////////////////////////
// Fire & Manoeuvre: what the designs are drawn with; see FamModel.h.
/////////////////////////////////////////////////////////////////////////////////
#pragma once

#include "GraphicsDriver/FamLeaves.h"
#include "GraphicsDriver/FamModel.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <memory>
#include <string_view>
#include <utility>
#include <vector>

namespace GeneralsX
{
namespace Graphics
{
namespace FamModel
{
struct V3 { float x, y, z; };
inline V3 operator+(V3 a, V3 b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
inline V3 operator-(V3 a, V3 b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
inline V3 operator*(V3 a, float s) { return { a.x * s, a.y * s, a.z * s }; }
inline V3 cross(V3 a, V3 b) { return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x }; }
inline float dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V3 unit(V3 a) { const float l = std::sqrt(dot(a, a)); return l > 1e-9f ? a * (1.0f / l) : V3{ 0.0f, 0.0f, 1.0f }; }

// Painted: in panels with bolts. Smooth: paint without them. Hazard: black and yellow stripes.
// Sheet: thin metal, riveted, as on aircraft. blotch: patches this large, in metres, of a second colour.
// Of structures: Wall: clad in ribbed boards. Concrete. Ground: slabs. Deck: a roof of tar and
// gravel. Marking: lines worn off the ground, of the second colour. Wood: planks. Glow: a light.
// Stone: field stones in mortar (the second colour). Plaster: smooth, cracked, stained; with blotch
// it has come off in patches and shows bricks of the second colour. Brick: in courses, mortar of the
// second colour. Boards: a roof of broad planks down its slope. Tiles: rows of round clay tiles.
// Earth: dry cracked soil with pebbles. Scrap: corrugated iron, rusting in the second colour.
// Of people: Worn: cloth that is worn, creased, sewn, printed with the second colour if there is a blotch.
// Flesh: skin; on a head (see Builder::skull) with eyes, brows and lips, hair of the second colour, a beard as heavy as blotch.
// Hide: leather, scuffed.
enum Kind : uint8_t { Bare, Painted, TeamPaint, Smooth, Hazard, Cloth, Sheet, Worn, Flesh, Hide, Wall, Concrete, Ground, Deck, Marking, Wood, Glow, Stone, Plaster, Brick, Boards, Tiles, Earth, Scrap };
// rust: 0..1, how much of something painted or metal has rusted: from the edges and the seams, and
// run down in streaks.
struct Tint { float r, g, b, rough = 0.5f, metal = 0.0f; Kind kind = Bare; float r2 = 0.0f, g2 = 0.0f, b2 = 0.0f, blotch = 0.0f, rust = 0.0f; };
const Tint kPlain = { 0.645f, 0.632f, 0.575f, 0.50f, 0.0f, Painted }, kTeam = { 0.97f, 0.97f, 0.97f, 0.40f, 0.0f, TeamPaint }, kPale = { 0.655f, 0.645f, 0.595f, 0.45f, 0.0f, Smooth };
const Tint kBronze = { 0.56f, 0.42f, 0.27f, 0.36f, 0.85f }, kWhite = { 0.95f, 0.95f, 0.91f, 0.5f }, kSteel = { 0.52f, 0.52f, 0.53f, 0.34f, 0.9f }, kRubber = { 0.13f, 0.13f, 0.135f, 0.85f },
	kGlass = { 0.05f, 0.09f, 0.14f, 0.06f }, kGrille = { 0.09f, 0.088f, 0.085f, 0.8f, 0.2f }, kCanvas = { 0.42f, 0.39f, 0.27f, 0.95f, 0.0f, Cloth },
	kLamp = { 0.95f, 0.93f, 0.85f, 0.1f }, kGunmetal = { 0.27f, 0.27f, 0.285f, 0.32f, 0.85f }, kDish = { 0.56f, 0.55f, 0.50f, 0.55f },
	kBore = { 0.04f, 0.04f, 0.04f, 0.8f }, kLens = { 0.45f, 0.95f, 1.0f, 0.07f }, kBlack = { 0.07f, 0.07f, 0.08f, 0.45f }, kRed = { 0.62f, 0.07f, 0.05f, 0.4f },
	kHazard = { 0.72f, 0.60f, 0.12f, 0.5f, 0.0f, Hazard }, kDark = { 0.25f, 0.245f, 0.23f, 0.6f, 0.0f, Smooth }, kHub = { 0.50f, 0.42f, 0.31f, 0.5f, 0.3f };

const V3 kUp = { 0.0f, 0.0f, 1.0f }, kFore = { 1.0f, 0.0f, 0.0f }, kLeft = { 0.0f, 1.0f, 0.0f }, kAft = { -1.0f, 0.0f, 0.0f }, kRight = { 0.0f, -1.0f, 0.0f };
// "right" as seen from outside, for a face to the front, back, left; and from above (up: to the left).
const V3 kOnFront = kLeft, kOnBack = kRight, kOnLeft = kAft, kOnTop = kFore;

using Ring = std::vector<V3>;
struct P2 { float x, y; };
using Line = std::vector<P2>;

// One of the places a shape is put: which part, moved there, turned over left to right.
struct Stamp
{
	int part = 0;
	V3 move = { 0.0f, 0.0f, 0.0f };
	bool flip = false;
	V3 across = { 0.0f, 1.0f, 0.0f }; // flipped this way

	V3 way(V3 v) const { return flip ? v - across * (2.0f * dot(v, across)) : v; }
	V3 of(V3 p) const { return way(p) + move; }
};

// One flat face as it lies on the skin, in metres (which sets how large bolts and wear come out).
struct Poly
{
	int chart = 0, shape = 0, variant = 0;
	bool loose = false; // rubble: not there when the shade is made
	bool band = false, soft = false; // soft: part of a skin(), its facets not to be seen
	Ring at;
	std::vector<Stamp> places;
	std::vector<P2> flat;       // on its chart
	std::vector<V3> smooth;     // normals at the corners, if it is part of something round
	V3 normal = {}, u = {}, v = {};
	float plates = 0.62f;
	Tint tint;
	int row = -1, column = 0, rows = 0, columns = 0; // of a drape(): which of its faces this is
	V3 skull = {};              // see Builder
	std::vector<float> edges;   // the angle to the face across each: + outwards, - inwards, 0 flat or none
};
struct Place { int x = 0, y = 0, w = 0, h = 0; };
struct Soot { V3 at; float reach; };
struct Weak { float x, y, reach; };

// Puts shapes into the parts, in the design's units.
struct Builder
{
	std::vector<Part> &parts;
	Wear wear = Whole;
	float metre = 0.27f; // metres to one of the design's units
	float treadPerUnit = 0.26f;
	float plates = 1.25f; // painted faces are cut into plates about this many metres long
	int part = 0;
	Tint tint = kPlain;
	std::vector<Stamp> stamps;
	int variant = 0;     // 1, 2...: things it carries in turn, never seen together
	bool plain = false;  // not bent
	bool structure = false, loose = false, rooted = true; // rooted: the part does not move by itself
	float pixels = 2048.0f; // the size of the skin
	float ruin = 0.0f;   // how far a structure has given way, 0..1: where it is weak
	float grain = 42.0f; // the square of the longest edge that need not be cut to bend
	bool firm = false;   // a house: it breaks where it is weak instead of sinking in
	std::vector<Weak> *weak = nullptr;
	std::vector<Weak> pits;
	bool hidden = false; // draws nothing, but keeps the places on the skin (a wreck's missing parts)
	bool manned = false; // soldiers are in it; what only then is there: hidden = !manned while it is drawn
	V3 ax = { 1.0f, 0.0f, 0.0f }, ay = { 0.0f, 1.0f, 0.0f }, az = { 0.0f, 0.0f, 1.0f }, origin = { 0.0f, 0.0f, 0.0f }; // where shapes are drawn
	V3 middle = { 0.0f, 0.0f, 0.0f }, across = { 0.0f, 1.0f, 0.0f }; // what is on both sides lies either side of here, that way
	std::function<V3(V3)> fit;  // bends the finished shape, if set
	float team[3] = { 1.0f, 1.0f, 1.0f };
	const std::vector<Place> *places = nullptr; // where each chart is on the skin
	int chart = 0, shape = 0;
	std::vector<Poly> *polys = nullptr; // told of every face, when the skin is made
	std::vector<Soot> *soot = nullptr;

	V3 skull = { 0.0f, 0.0f, 0.0f }; // where the middle of a head is, a face to the front, if there is one
	std::shared_ptr<const struct Sculpt> flesh; // the body that clothes and gear lie on; see FamModelKitSoldiers.h

	V3 bent(V3 p) const { return fit && !plain ? fit(p) : ruin > 0.0f && rooted ? sagged(p) : p; }
	V3 sagged(V3 p) const;
	V3 turnedTo(V3 p) const { return ax * p.x + ay * p.y + az * p.z; }

	// The part that follows, and the joint it hangs on.
	void on(const char *name, const std::string &bones = "", const char *follows = nullptr, Surface surface = Skin)
	{
		part = -1;
		for (size_t i = 0; i < parts.size(); ++i)
			if (std::string_view(parts[i].name) == name)
				part = static_cast<int>(i);
		if (part < 0)
		{
			parts.push_back({ name, bones, follows, surface, {}, {} });
			part = static_cast<int>(parts.size()) - 1;
		}
		stamps = { { part } };
		rooted = bones.empty();
		middle = { 0.0f, 0.0f, 0.0f };
		across = { 0.0f, 1.0f, 0.0f };
		level();
	}
	// It bends there: what lies beyond that point, that way, hangs on another joint.
	void bends(const std::string &second, V3 at, V3 way)
	{
		for (const Stamp &s : stamps)
		{
			Part &p = parts[static_cast<size_t>(s.part)];
			p.second = second;
			p.split[0] = way.x; p.split[1] = way.y; p.split[2] = way.z; p.split[3] = dot(at, way);
		}
	}
	// What follows is made of this; both: on both sides.
	void use(Tint color, bool both = false)
	{
		tint = color;
		stamps = { { part } };
		if (both)
			stamps.push_back({ part, across * (2.0f * dot(middle, across)), true, across });
	}
	// Shapes are drawn upright round the origin again; or round a point, facing another way: nose
	// up, then turned to the left, in degrees.
	void level() { ax = { 1.0f, 0.0f, 0.0f }; ay = { 0.0f, 1.0f, 0.0f }; az = { 0.0f, 0.0f, 1.0f }; origin = { 0.0f, 0.0f, 0.0f }; }
	void aim(V3 at, float up, float left = 0.0f, float roll = 0.0f)
	{
		const float d = 0.0174533f, cu = std::cos(up * d), su = std::sin(up * d), cl = std::cos(left * d), sl = std::sin(left * d), cr = std::cos(roll * d), sr = std::sin(roll * d);
		origin = at;
		ax = { cu * cl, cu * sl, su };
		const V3 y = { -sl, cl, 0.0f }, z = cross(ax, y);
		ay = y * cr + z * sr;
		az = z * cr - y * sr;
	}

	uint16_t vertex(int into, V3 p, V3 n, float u, float v)
	{
		Vertex o = {};
		o.position[0] = p.x; o.position[1] = p.y; o.position[2] = p.z;
		o.normal[0] = n.x; o.normal[1] = n.y; o.normal[2] = n.z;
		o.uv[0] = u; o.uv[1] = v;
		for (int k = 0; k < 3; ++k)
			o.color[k] = static_cast<uint8_t>(std::clamp((tint.kind == TeamPaint ? team[k] : 1.0f) * 255.0f, 0.0f, 255.0f));
		auto &list = parts[static_cast<size_t>(into)].vertices;
		list.push_back(o);
		return static_cast<uint16_t>(list.size() - 1u);
	}

	// How a band of something round lies on its chart, instead of flat as seen from above it.
	struct Band { int chart; float w, h; const std::vector<P2> *flat; bool soft = false; int row = -1, column = 0, rows = 0, columns = 0; };
	// A flat face (three or more corners, counter-clockwise from outside, none pointing inwards).
	void face(const Ring &corners, const std::vector<V3> *smooth = nullptr, const Band *band = nullptr);

	// Rings of as many corners each, joined into a closed skin. The first ring is seen clockwise,
	// from outside, against the way to the next.
	void loft(const std::vector<Ring> &rings, bool capFirst = true, bool capLast = true);
	// The same for something curved: smooth, but for edges sharper than crease (radians). The rings
	// may run either way round.
	void skin(std::vector<Ring> rings, bool capFirst = true, bool capLast = true, float crease = 0.75f);
	// Rings and which way they face, corner by corner, as one piece without a seam but where it closes.
	void drape(std::vector<Ring> rings, std::vector<std::vector<V3>> normals, bool capFirst = false, bool capLast = false);
	// A section across x: half as wide as w, up and down from z; power 2: round, more: squarer.
	static Ring oval(float x, float y, float z, float w, float up, float down, float power = 2.0f, int n = 20);
	// Part of a wing or fin between two ribs, each from its leading to its trailing edge, as thick as
	// ta and tb along n; from..to: only so much of it front to back.
	void foil(V3 leadA, V3 trailA, V3 leadB, V3 trailB, V3 n, float ta, float tb, float from = 0.0f, float to = 1.0f, bool sharp = false);
	// Figures and the letters A E F H L P S U, painted on.
	void stencil(V3 at, V3 right, V3 up, float height, const char *text);
	// The star between two bars that aircraft carry.
	void roundel(V3 at, V3 right, V3 up, float r);
	// Turns rings about, if need be, so that what they enclose is seen from outside.
	static void orient(std::vector<Ring> &rings);
	// loft(), whichever way round the rings run.
	void block(std::vector<Ring> rings, bool capFirst = true, bool capLast = true) { orient(rings); loft(rings, capFirst, capLast); }
	// A patch lying on a skin(): from ring r0 to r1, round it from a0 to a1 (0..1), standing out.
	void over(const std::vector<Ring> &rings, float r0, float r1, float a0, float a1, float out);
	static Ring inset(const Ring &r, float by);
	// A side view (x, z), counter-clockwise as seen from the right (from -y), pushed from y0 to y1.
	void slab(const Line &side, float y0, float y1, float bevel = 0.0f);
	// The same on the left, its outer face leaning inwards by lean for every unit above z0.
	void leaning(const Line &side, float y0, float y1, float z0, float lean, float bevel = 0.0f);
	// A cross section (y, z), counter-clockwise as seen from the front, from x0 to x1.
	void beam(const Line &section, float x0, float x1, float bevel = 0.0f);
	// A plan (x, y), counter-clockwise from above, from z0 to z1, the top drawn in by taper.
	void plate(const Line &plan, float z0, float z1, float bevel = 0.0f, float taper = 0.0f);
	void box(float x0, float x1, float y0, float y1, float z0, float z1, float bevel = 0.0f) { plate({ { x0, y0 }, { x1, y0 }, { x1, y1 }, { x0, y1 } }, z0, z1, bevel); }
	// Turned on a lathe: radii at places along an axis from a towards b (0..1).
	void turned(V3 a, V3 b, const Line &radii, int sides, bool closed = true);
	void rod(V3 a, V3 b, float r, int sides = 6) { turned(a, b, { { 0.0f, r }, { 1.0f, r } }, sides); }
	// Something flat fixed onto a face: a shape drawn on the plane through at, along right and up
	// (as seen from outside, counter-clockwise), standing out by depth.
	void plaque(V3 at, V3 right, V3 up, const Line &shape, float depth, float bevel = 0.0f);
	void plaque(V3 at, V3 right, V3 up, float w, float h, float depth, float bevel = 0.0f) { plaque(at, right, up, { { -w * 0.5f, -h * 0.5f }, { w * 0.5f, -h * 0.5f }, { w * 0.5f, h * 0.5f }, { -w * 0.5f, h * 0.5f } }, depth, bevel); }
	// A dark opening with slats across.
	void louvre(V3 at, V3 right, V3 up, float w, float h, int slats, float depth);
	// The side's badge: a white star on a black shield.
	void badge(V3 at, V3 right, V3 up, float r);
	// A star of five points standing out by depth, one tip up.
	void starOn(V3 at, V3 right, V3 up, float r, float depth = 0.08f);
	// Piping round a rectangle lying at height z.
	void frame(float x0, float x1, float y0, float y1, float z, float width, float height);
	void star(float x, float y, float z, float r);
	// A tyre with its wheel; its outer face at y1, the axle along y.
	void tyre(V3 middle, float r, float width, int lugs, Tint hub);
	// The wheel of a track: rubber, dish, hub, on the left, its outer face at y.
	void roadWheel(float x, float y, float z, float r, float width, bool sprocket = false);
	// A track on each side round a path (x, z), counter-clockwise as seen from the right.
	void tracks(const Line &way, float inner, float outer, float thick);
	void smokes(V3 at, float reach) { if (soot) soot->push_back({ at, reach }); }
	// Where a structure gives way when it is hit: it sinks in within this reach, and is burnt there.
	void gives(float x, float y, float reach) { if (weak) weak->push_back({ x, y, reach }); }
	void rubble(const std::vector<Weak> &at);
	// Wire mesh, seen from both sides, standing between two points; or a level grating.
	void mesh(V3 a, V3 b, float height, bool coil = false);
	void grating(V3 a, V3 b, V3 c, V3 d);
	void wire(const Ring &at, float run, float v1, float v0);
	// A tree, into a part that is made of Leaves. leaves: how many of its sprays, 0..1.
	void tree(FamLeaves::Kind kind, const FamLeaves::Measures &shape, float leaves = 0.75f);
	static void arc(Line &way, float x, float z, float r, float from, float to, int steps)
	{
		for (int i = 0; i <= steps; ++i)
		{
			const float a = (from + (to - from) * static_cast<float>(i) / static_cast<float>(steps)) * 0.0174533f;
			way.push_back({ x + r * std::cos(a), z + r * std::sin(a) });
		}
	}
};

// While it lives, something is put into another part: then all is as it was.
struct Aside
{
	Builder &b;
	int part;
	Tint tint;
	std::vector<Stamp> stamps;
	bool rooted;
	V3 ax, ay, az, origin;
	explicit Aside(Builder &of) : b(of), part(of.part), tint(of.tint), stamps(of.stamps), rooted(of.rooted), ax(of.ax), ay(of.ay), az(of.az), origin(of.origin) {}
	~Aside() { b.part = part; b.tint = tint; b.stamps = stamps; b.rooted = rooted; b.ax = ax; b.ay = ay; b.az = az; b.origin = origin; }
	Aside(const Aside &) = delete;
	Aside &operator=(const Aside &) = delete;
};

struct Design
{
	const char *name;                // the game's model it stands in for
	std::vector<const char *> also;  // others it stands in for, whole
	std::vector<const char *> damaged, burnt;
	void (*draw)(Builder &);
	bool flies = false;              // no ground under it, no mud
	bool structure = false;          // also found with d, e, n, s after its name: damaged, worse, night, snow
	uint32_t pixels = 2048u;
	bool soldier = false;            // one skin over the game's skeleton
	float bright = 1.0f;             // how much its skin is lifted; see bright()
	bool trees = false;              // see isTree() and grown()
	bool remade = false;             // see remake()
};
// The tints are chosen by hand and the shade painted over them takes light away: this much more
// makes the whole as bright as the model it stands in for, seen in the same light.
inline Design bright(float by, Design d)
{
	d.bright = by;
	return d;
}
inline Design grown(Design d)
{
	d.trees = true;
	return d;
}
const std::vector<Design> &designsUSA(), &designsUSAAir(), &designsUSABuildings(), &designsUSASoldiers();
const std::vector<Design> &designsChina(), &designsChinaAir(), &designsChinaBase(), &designsChinaDefences(), &designsChinaSoldiers();
const std::vector<Design> &designsGLA(), &designsGLABase(), &designsGLADefences(), &designsGLASoldiers();
const std::vector<Design> &designsNeutral(), &designsNeutralTowns(), &designsWorks();
const std::vector<Design> &designsNeutralTech(), &designsNeutralDepots(), &designsNeutralField();
// The scenery: a map shows only a little of it, so its skins are made when a match first needs them.
const std::vector<Design> &designsTownsAsiaCity(), &designsTownsAsiaOld(), &designsTownsStan(), &designsTownsDesert(), &designsTownsEurope();
const std::vector<Design> &designsTownsAmerica(), &designsTownsIndustry(), &designsTownsSites(), &designsCars(), &designsTrucks();
const std::vector<Design> &designsCivilians(), &designsStreetProps(), &designsYardProps(), &designsMonuments(), &designsCinema();
const std::vector<Design> &designsLoads(), &designsTrees(), &designsMountains();

}
}
}
