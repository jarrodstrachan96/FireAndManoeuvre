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

// FILE: FamLeaves.h /////////////////////////////////////////////////////////////
// Fire & Manoeuvre: new trees. The game's trees are a few flat pictures crossing each other. From
// one of those this takes how high and wide the tree is, where its trunk stands and the colours of
// its leaves, and grows another of the same kind in its place: a trunk with bark and branches, and
// sprays of leaves at their ends. It also works out the light in the crown: bright where the sun
// reaches, glowing where it shines through, dark inside.
//
// The pictures are original and made with whole-number arithmetic only.
/////////////////////////////////////////////////////////////////////////////////
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace GeneralsX
{
namespace Graphics
{
namespace FamLeaves
{

enum class Kind : uint8_t
{
	Keep,    // cactus, grass, crops: left as they are
	Broad,   // maples, oaks, anything not known
	Birch,
	Dogwood,
	Bush,
	Pine,
	Spruce,  // and firs
	Cypress,
	Palm,
	Bare     // dead or burnt
};

// From a tree's names (its model's, its texture's). Whether it has leaves at all shows in its picture.
Kind kindFromName(const std::string &names);
bool isTreeByName(const std::string &names); // so that one without leaves is a bare tree and not a crop
const char *kindName(Kind kind);

// The pictures: kSheetPixels squared, BGRA, nearly colourless (the tree's own colour goes over
// them), the shape in the alpha. Those of leaves hold four sprays, two by two. Frond: a palm's
// feathered leaf along the upper half; below it two fans. Bark: four kinds side by side.
enum class Sheet : uint8_t { Broad, Fine, Needle, Bough, Twig, Frond, Bark };
static constexpr uint32_t kSheets = 7u;
static constexpr uint32_t kSheetPixels = 256u;
static constexpr float kSheetMean = 0.76f; // their average brightness
void makeSheet(Sheet sheet, std::vector<uint8_t> &bgra);
bool uses(Kind kind, Sheet sheet);

struct Mesh
{
	const float *position = nullptr;   // 3 per vertex
	uint32_t vertexCount = 0u;
	const float *uv = nullptr;         // 2 per vertex, already placed in the picture
	std::vector<uint32_t> index;       // 3 per triangle
};
struct Picture
{
	const uint8_t *bgra = nullptr;
	uint32_t width = 0u, height = 0u, pitch = 0u; // pitch in bytes
	uint32_t reach = 256u; // size of this tree's own part of it, in pixels
};

struct Card
{
	float centre[3];
	float along[3];            // half its size, from the twig's foot outwards
	float normal[3];           // which way the spray lies
	float round[3];            // which way the crown faces there: for the light
	uint8_t color[3];          // red, green, blue: the tree's own colour there
	uint8_t sprite;            // 0..3
	Sheet sheet;
	float turn;                // 0..1: how far it turns to whoever looks
};
// What stands still: the trunk, the branches, a palm's leaves.
struct Solid
{
	float position[3], normal[3], uv[2]; // uv: place in its sheet, 0..1
	uint8_t color[3];
	Sheet sheet;
};
struct Crown
{
	Kind kind = Kind::Keep;
	float centre[3] = {}, radius[3] = {};
	std::vector<Card> cards;       // any number of them from the first on is spread evenly
	std::vector<Solid> solid;
	std::vector<uint16_t> index;   // 3 per triangle
	struct Limb { uint32_t vertices, indices; };
	std::vector<Limb> limbs;       // the trunk, then branch by branch: how much of the above there is up to its end
	float leafShare = 0.0f;        // how much of the tree's picture is leaves
};
static constexpr uint32_t kMaxCards = 96u;
static constexpr uint32_t kUsualCards = 48u; // at a strength of 100 %
// The corners of a card as seen from a camera that looks along look (in the tree's space; the
// card turns partly towards it, so that none is seen edge-on). Two triangles: 0 1 2, 0 2 3.
struct Corner
{
	float position[3];
	float uv[2];      // place in the sheet, 0..1
	float bright;     // darker at the twig's foot
};
void corners(const Card &card, const float look[3], Corner out[4]);
// How many of its cards a tree shows (strength: 1 = usual).
uint32_t cardCount(const Crown &crown, float strength);
// Grows a tree from the game's own. false: nothing in its picture to go by, it stays as it is.
bool grow(Kind kind, const Mesh &mesh, const Picture &picture, Crown &out);

// Grows one from nothing but its measures.
struct Measures
{
	float centre[3], radius[3], foot[3]; // of the crown (half its size); where the trunk stands
	uint8_t leaf[3], wood[3];
	bool fan = false;    // a palm whose leaves are round fans
	bool burnt = false;  // a palm with a few dry leaves left
};
void grow(Kind kind, const Measures &shape, Crown &out);

// All in the tree's own space.
struct Light
{
	float ambient[3], sun[3];
	float toSun[3], look[3]; // look: the way the camera looks
};
void shade(const Crown &crown, const Light &light, const float position[3], const float normal[3], float out[3]);
void shadeSolid(const Crown &crown, const Light &light, const Solid &at, float out[3]);

// Smaller versions of a cut-out picture lose their thin parts, so far trees look bare. This
// gives a part of one the coverage (share of pixels at or above ref) it has at full size.
float coverage(const uint8_t *bgra, uint32_t pitch, uint32_t width, uint32_t height, uint32_t ref);
void matchCoverage(uint8_t *bgra, uint32_t pitch, uint32_t width, uint32_t height, uint32_t ref, float wanted);

}
}
}
