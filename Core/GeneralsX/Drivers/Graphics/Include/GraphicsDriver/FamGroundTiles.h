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

// FILE: FamGroundTiles.h ////////////////////////////////////////////////////////
// Fire & Manoeuvre: original ground materials (grass, dirt, sand, rock, snow), made by the
// program itself. Each has its own height, for relief and for blending by height where two
// grounds meet. The broad colours come from the ground a map asks for, so maps keep their look.
//
// Whole-number arithmetic only: every machine makes exactly the same ground.
/////////////////////////////////////////////////////////////////////////////////
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace GeneralsX
{
namespace Graphics
{
namespace FamGround
{

enum class Kind : uint8_t
{
	Keep,   // roads, paving, buildings' floors: designed pictures, left as they are
	Grass, Dirt, Sand, Rock, Snow
};

// From a ground's names (its own, its texture's); hint is used when they say nothing.
Kind kindFromName(const std::string &names, Kind hint = Kind::Keep);
const char *kindName(Kind kind);

// A material on its own: extent x extent pixels, repeating. For each pixel its height (0..255)
// and how it changes the colour under it, per channel (blue, green, red; 128 = not at all,
// 255 = twice as bright). The colour changes average out to nothing.
struct Material
{
	uint32_t extent = 0u;
	std::vector<uint8_t> height;
	std::vector<uint8_t> tint; // 3 per pixel
};
static constexpr uint32_t kTilePixels = 256u;
bool makeMaterial(Kind kind, uint32_t tiles, Material &out);

// source: a ground texture of sourceExtent x sourceExtent pixels, BGRA. out: the new one,
// tiles * 256 pixels square, BGRA with the height in its alpha.
bool makeGround(Kind kind, const uint8_t *source, uint32_t sourceExtent, uint32_t tiles, std::vector<uint8_t> &out);

// A picture that is kept: only its alpha changes, to a height read from its brightness.
void heightFromPicture(uint8_t *bgra, uint32_t width, uint32_t height);

}
}
}
