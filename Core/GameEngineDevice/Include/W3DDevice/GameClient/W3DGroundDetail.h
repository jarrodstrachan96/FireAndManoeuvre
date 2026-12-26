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
// FILE: W3DGroundDetail.h ////////////////////////////////////////////////////////
// Fire & Manoeuvre: what the grass and cliff detail need from the game client, for rendering
// only: the terrain's height field and what is pressing the grass down (vehicles, the tracks
// they just left, blasts). Read from the client; nothing feeds back into the game logic.
/////////////////////////////////////////////////////////////////////////////////

#pragma once

#include <vector>

namespace FamGround
{

struct HeightField
{
	std::vector<float> heights;      // row by row
	unsigned width = 0u, height = 0u;
	float originX = 0.0f, originY = 0.0f;
	float spacing = 10.0f;
	unsigned version = 0u;           // changes when it is rebuilt
};

struct Pusher
{
	float x = 0.0f, y = 0.0f;
	float radius = 0.0f;
	float strength = 0.0f;
};

// Once a frame.
void update();

// Empty until a map is loaded (and ground detail is on).
const HeightField &heightField();
// Nearest the camera first.
const std::vector<Pusher> &pushers();

// A road, or ground laid with asphalt, concrete or stones: nothing to raise dust from.
bool pavedAt(float x, float y);

}
