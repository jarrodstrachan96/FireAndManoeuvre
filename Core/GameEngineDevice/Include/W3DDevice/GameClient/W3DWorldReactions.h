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
// FILE: W3DWorldReactions.h //////////////////////////////////////////////////////
// Fire & Manoeuvre: the world reacting to the battle, for rendering only.
//
// Splashes where blasts hit water, wakes behind anything moving through it, soot scorched up
// the walls of buildings that were hit, and wrecks and rubble left smouldering. Everything here
// is read from the client (drawables, terrain and water heights) and never feeds back into the
// game logic, so multiplayer games stay in step.
/////////////////////////////////////////////////////////////////////////////////

#pragma once

#include <vector>

namespace FamWorld
{

struct Ripple
{
	float x = 0.0f, y = 0.0f, z = 0.0f; // on the water surface
	float age = 0.0f, life = 1.0f;
	float size = 0.0f;                   // splash: blast reach; wake: width of the hull
	float strength = 1.0f;
	int kind = 0;                        // 0: splash, 1: wake
	unsigned serial = 0u;
};

struct Scorch
{
	float x = 0.0f, y = 0.0f, z = 0.0f; // where the blast hit
	float radius = 0.0f;
	float seed = 0.0f;
	unsigned building = 0u;              // the building it marks (gone with it)
};

struct Smoulder
{
	float x = 0.0f, y = 0.0f, z = 0.0f;
	float size = 0.0f;                   // horizontal size of the wreck
	float age = 0.0f;                    // seconds since it was wrecked
	float seed = 0.0f;
	float glow() const;                  // embers: 1 when fresh, dying away over a minute
	float smoke() const;                 // a thin trail of smoke, lasting longer
};

// Once a frame, before the post-processing settings are built.
void update();

// A blast at (x, y, z). Returns true when it hit water (waterZ is then the surface height): it
// makes a splash, and the caller leaves out what only lands on ground (craters, dust, clods).
bool blast(float x, float y, float z, float reach, float *waterZ);

const std::vector<Ripple> &ripples();
const std::vector<Scorch> &scorches();
const std::vector<Smoulder> &smoulders();

}
