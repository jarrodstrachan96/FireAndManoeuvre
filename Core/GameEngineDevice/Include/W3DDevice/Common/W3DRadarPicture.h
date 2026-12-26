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

// GeneralsX @feature Jarrod Strachan 24/12/2026 The pictures the small map is made of: the ground, the
// fog of war, and the shapes for what is drawn on them. Only pixels in and out, nothing of the game.

#pragma once

#include <cstdint>
#include <functional>
#include <memory>
#include <vector>

namespace RadarPicture
{

struct Colour
{
	float r = 0.0f, g = 0.0f, b = 0.0f;
};

// The texture of a road; it repeats.
struct Texels
{
	int width = 0, height = 0;
	std::vector<uint32_t> argb;
};

struct RoadCorner
{
	float x, y, u, v; // (in the world, and in the texture)
};

struct RoadTriangle
{
	RoadCorner corner[3];
	std::shared_ptr<const Texels> texels; // none: plain asphalt
};

struct Bridge
{
	float x[4], y[4]; // its corners, going around
	float z;
	Colour colour;
};

// What stands on a map, seen from above.
struct Standing
{
	float x, y;
	float halfX, halfY; // half its size (a tree: the first is its crown's radius)
	float turn;         // of its sides, in radians
	float tall;
	bool tree;
	unsigned kind;      // things of one kind look alike
};

// A map, as the picture of its ground needs it. Positions are the world's.
struct Ground
{
	float width = 0.0f, height = 0.0f;
	float lowest = 0.0f, average = 0.0f, highest = 0.0f;
	std::function<float( float x, float y )> heightAt;
	std::function<bool( float x, float y, float &surface )> waterAt; // is there water, and how high does it stand
	// The colours of the ground, a grid over all of it, the first row at y = 0.
	int across = 0, along = 0;
	std::vector<Colour> colours;
	Colour water;
	std::vector<RoadTriangle> roads; // (later ones lie over earlier ones)
	std::vector<Bridge> bridges;
	std::vector<Standing> standing; // (only paintAerial shows them)
};

// The ground from above, lit from the top left. ARGB, the first row at y = 0.
void paintGround( const Ground &ground, int width, int height, std::vector<uint32_t> &pixels );

// The same as a photograph from the air, for a large picture: low sun from the top left with the shadows it
// throws, bare rock on steep slopes, trees and buildings.
void paintAerial( const Ground &ground, int width, int height, std::vector<uint32_t> &pixels );

// The fog of war: a grid of cells comes in, soft edges come out.
class Fog
{
public:
	Fog( int width, int height );

	// A grid that reaches (cellsX, cellsY) cells across the map, which need not be whole numbers.
	void setGrid( float cellsX, float cellsY );
	void clear();                             // all of it seen, at once
	void set( int x, int y, uint8_t dark );   // 0: seen, 255: black
	bool changed() const { return m_changed || m_moving; }
	bool fresh() const { return m_fresh; }
	// Moves what is shown towards the grid (after clear(): right to it). seconds: since the last time.
	void update( float seconds );

	int width() const { return m_width; }
	int height() const { return m_height; }
	const std::vector<uint8_t> &dark() const { return m_shown; } // the first row at y = 0

private:
	struct Mix { int from; float weight[4]; };
	static void mixes( std::vector<Mix> &to, int pixels, float cells, int count );

	int m_width, m_height;
	int m_across = 0, m_along = 0;
	std::vector<uint8_t> m_cells;
	std::vector<Mix> m_mixX, m_mixY;
	std::vector<float> m_rows;
	std::vector<uint8_t> m_wanted, m_shown;
	bool m_changed = false, m_moving = false, m_fresh = true;
};

// What stands and moves on the map: light at its edge and a little deeper inside, to be coloured as it
// is drawn, over a soft shadow.
enum Shape
{
	SHAPE_BLOCK,   // buildings
	SHAPE_DOT,     // soldiers
	SHAPE_VEHICLE, // pointing to the right
	SHAPE_PLANE,   // pointing to the right
	SHAPE_LINE,    // soft along its sides; the same all along its length
	SHAPE_BLOCK_SHADOW,
	SHAPE_DOT_SHADOW,
	SHAPE_COUNT
};

enum { SHAPES_WIDTH = 128, SHAPES_HEIGHT = 64 };
void paintShapes( std::vector<uint32_t> &pixels );

struct ShapePlace
{
	float left, top, right, bottom; // in the picture of the shapes, 0..1
	float rim;                      // how much larger the picture is than the shape in it
};
const ShapePlace &placeOf( Shape shape );

} // namespace RadarPicture
