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
// FILE: W3DDestruction.h /////////////////////////////////////////////////////////
// Fire & Manoeuvre: buildings collapse in stages. When a building the local player can see
// is destroyed, it shudders, lurches and tilts as bursts run across it throwing chunks, a
// ring of dust rolls out along the ground, and a column of smoke lingers over the ruin.
// With New Models, what is destroyed comes apart into pieces of itself (FamModel::breakUp): buildings
// fall in chunks, vehicles and aircraft lose their turrets, wheels and rotors and scraps of the hull.
// The pieces tumble, bounce, burn for a while, lie about and sink away.
// Rendering only: the building's death itself (its sinking, its debris) is the game's.
/////////////////////////////////////////////////////////////////////////////////
#pragma once

#include "Lib/BaseType.h"

#include <vector>

class Drawable;

namespace FamDestruction
{
// A building coming down.
struct Collapse
{
	unsigned id;          // drawable
	float x, y, z;        // base
	float radius, height;
	float seed;
	float age;            // seconds since it was destroyed
};

// A burst inside a collapsing building, waiting to be set off (as an explosion).
struct Burst
{
	float x, y, z, reach;
};

// The logic has just let this die (Object::onDie): how it stood is looked at then, all else in update().
void died(Drawable *draw, Int deathType);
// Leaving a map.
void reset();
// Once a frame (before the frame's effects are gathered).
void update();

// Flame and smoke behind the burning pieces, and the brightest of them, to light what is around.
struct Puff
{
	float x, y, z, radius;
	float flame, smoke, seed, age;
};
struct Burning
{
	unsigned id;
	float x, y, z;
	float amount; // 0..1
};
const std::vector<Puff> &puffs();
const std::vector<Burning> &burning();
const std::vector<Collapse> &collapses();
// Bursts due this frame; the caller sets them off and clears the list.
std::vector<Burst> &pendingBursts();
} // namespace FamDestruction
