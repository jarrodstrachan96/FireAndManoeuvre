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

// FILE: FamModel.h //////////////////////////////////////////////////////////////
// Fire & Manoeuvre: original models for the game's units, made by the program itself, each side
// in its own style (FamModelsUSA.cpp, FamModelsChina.cpp, FamModelsGLA.cpp...). A design is drawn in the units and round the joints of
// the model it stands in for, so nothing about how that one moves or works changes.
/////////////////////////////////////////////////////////////////////////////////
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace GeneralsX
{
namespace Graphics
{
namespace FamModel
{

// Skin: a picture of its own. Track, Lattice (wire fences and gratings, to be seen through): each
// one picture all share. Light: of the skin too, but shining: lamps and lit windows, for the dark.
// Leaves: those and the bark of trees, seen through as well, one picture for all of them.
// Rock: mountains and crags, their snow and stone in the colours of their corners; another for all.
enum Surface : uint8_t { Skin, Track, Lattice, Light, Leaves, Rock };

struct Vertex
{
	float position[3], normal[3], uv[2];
	uint8_t color[3]; // red, green, blue: the team's colour where it is painted on (else white), soot
};
struct Part
{
	const char *name;    // tracks begin with TREADSL or TREADSR: the game rolls those
	std::string bones;   // the joint it hangs on, by name; "A|B": the first there is. "": none
	const char *follows; // it is seen when this part of the game's model is ("A|B" likewise), or null
	Surface surface;
	std::vector<Vertex> vertices;
	std::vector<uint16_t> index;
	std::string second = {};  // the joint that those of its corners beyond a plane hang on instead: it
	float split[4] = {};      // bends between the two (x, y, z: the plane's normal; then how far out it is). "NEAREST":
	                          // of a soldier, each corner hangs on the closest of all the joints in bones
	// Then on to further joints, each beyond a plane; softly: over that much of the way both hold it.
	struct Bend { std::string bones; float split[4]; float soft; };
	std::vector<Bend> bends = {};
};
// Which joints hold a corner: 0 that in bones, 1 the second, 2 and on those of the bends. w: how much b does.
struct Held { size_t a = 0, b = 0; float w = 0.0f; };
Held heldBy(const Part &part, const float *position);
// Burnt: a wreck, black and rusty, parts of it gone. Ruined: a structure about to fall. Razed: one
// that did: stumps of walls and heaps.
enum Wear : uint8_t { Whole, Damaged, Burnt, Ruined, Razed };
struct Look
{
	Wear wear = Whole;
	bool snow = false; // lies on it
	bool dark = false; // the game's model for the night
	bool manned = false; // soldiers are in it: sandbags, wire, their flag
};

int count();
const char *name(int design);
// The design that stands in for a model of the game's (its name as the game gives it), or -1.
int find(const char *model, Look &look);
bool isStructure(int design);
bool isTree(int design); // trees are part of it, on kLeaves; the game's own were pictures to be seen through
uint32_t paintedSize(int design); // its skin is painted so many points wide and high: every face well inside
bool isSoldier(int design); // all its parts are one skin over the skeleton, but those that follow others

// team: red, green, blue 0..1; treadPerUnit: how much of the track's picture passes per unit of
// length. The model stands as the game's does at rest: x forward, y left, z up.
void make(int design, const float team[3], const Look &look, float treadPerUnit, std::vector<Part> &parts);

// Mountains have things standing and rolling on them all over, so ours has to be the same mountain: it
// is made from the game's own, finer. make() gives nothing of those; this adds it to the parts.
struct Original
{
	std::string name;
	std::vector<float> position; // 3 per corner; at rest, in the model's space
	std::vector<uint32_t> index; // 3 per triangle
};
bool isRemade(int design);
void remake(const std::vector<Original> &originals, std::vector<Part> &parts);

// What is seen of a surface, each with its mip levels. color: BC7 blocks of a picture of size x
// size. material (likewise, materialSize x materialSize): slope along u and v, roughness, metalness;
// see setTextureSurface. Both are as large as the game's camera can show, and no larger.
//
// The skin is one picture that covers the whole model, every face in a place of its own, made from
// the shape itself: panels and their gaps, bolts, edges rounded and worn to the metal, grime and
// shade in the corners. It fits every team; structures have others when damaged and in the snow.
// Takes about a second: make it on a thread of its own.
struct Picture
{
	uint32_t size = 0, materialSize = 0;
	std::vector<std::vector<uint8_t>> color, material;
};
// Leaves out the levels larger than most.
void shrink(Picture &picture, uint32_t most);
// The levels of any picture, four bytes a point (the first is red, or blue if bgra), as BC7 blocks.
void compress(uint32_t width, uint32_t height, bool bgra, std::vector<std::vector<uint8_t>> &levels);
static constexpr int kTracks = -1, kLattice = -2, kLeaves = -3, kRock = -4; // the pictures all share
static constexpr uint32_t kTrackPixels = 512u, kLatticePixels = 1024u, kLeavesPixels = 1024u, kRockPixels = 512u;
static constexpr uint32_t kTrackLinks = 8u; // along the track's picture
int pictureOf(int design, const Look &look); // kRock, kLeaves, kLattice, kTracks, 0, 1, ... pictures() - 1
int pictures();
bool isMadeAhead(int picture); // before a match asks for it: all but those in the snow and the scenery
std::string pictureName(int picture);
void makePicture(int picture, Picture &out);
// How this thread works from here on, and the threads it takes on to help: a match is being played; the game leaves most of
// the processor to spare (the menu); somebody waits.
enum class Pace { Gentle, Spare, Hurry };
void setPace(Pace pace);
// How many threads each picture is made with (from now on, by all who make one).
void useThreads(unsigned each);
// The game is closing: a picture being made is left as it is, and is worth nothing.
void leaveUnfinished();
// What makePicture's picture takes of the graphics card's memory, as far as shrink leaves it.
uint64_t bytesOf(int picture, uint32_t most);
// As above, uncompressed: color is BGRA, material as large as color.
void makePlainPicture(int picture, Picture &out);
// Tells whether a picture made before is still what makePicture would give.
uint64_t pictureKey(int picture);
// Pictures kept in a folder from one start of the game to the next. load: false if there is none
// that is still right. save: puts it there in place of an older one.
bool hasPicture(const char *folder, int picture);
bool loadPicture(const char *folder, int picture, Picture &out);
bool savePicture(const char *folder, int picture, const Picture &made);

// A design come apart. What is left of a structure stands as a ruin of its own, so its pieces are all
// that stood above the ground. Of a vehicle or an aircraft: what its wreck has lost (a turret, wheels,
// rotors) and scraps of the hull, charred.
struct Piece
{
	std::vector<Part> parts;  // in their places on the model; their names tell which part they are of
	float middle[3], half[3]; // the box about it
};
static constexpr size_t kMostPieces = 56u;
void breakUp(int design, const float team[3], const Look &look, std::vector<Piece> &pieces);

// Pictures of the models for the menus: the build buttons, and the unit that is selected.
enum Side : uint8_t { Nobody, America, China, GLA };
struct Sitting
{
	struct Original { std::string name; bool seen; }; // a part of the game's model
	struct Joint { std::string name; float move[12]; }; // from where it is at rest to where it is now (3 rows of 4)
	int design = -1;
	Look look;
	Side side = Nobody;
	bool flies = false;
	float team[3] = { 1.0f, 1.0f, 1.0f };
	std::vector<Original> originals; // none: all of ours is seen
	std::vector<Joint> joints; // those not named are at rest
	std::string head; // of a soldier: the joint, as the design names it ("": his highest parts)
};
// size x size points, BGRA, to be shown aspect times as wide as high. The surfaces packed or not.
bool makePortrait(const Sitting &sitting, const Picture &skin, const Picture &tracks, const Picture &lattice, float aspect, uint32_t size, std::vector<uint8_t> &bgra);
// Packs BGRA of size x size with its smaller levels, for setTextureSurface.
void packPortrait(std::vector<uint8_t> bgra, uint32_t size, Picture &out);

}
}
}
