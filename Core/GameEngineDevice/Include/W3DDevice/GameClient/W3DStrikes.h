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
// FILE: W3DCombatLights.h ////////////////////////////////////////////////////////
// FILE: W3DStrikes.h /////////////////////////////////////////////////////////////
// GeneralsX @feature Jarrod Strachan 25/12/2026 The superweapons' own effects, for rendering
// only: a nuclear missile's flash, mushroom cloud and rolling wall of dust, the molten trail of
// the particle cannon, and a Scud Storm's heavier hits and spreading toxin. Seen from what the
// client draws, never where the player cannot see; nothing feeds back into the game logic.
/////////////////////////////////////////////////////////////////////////////////

#pragma once

#include <vector>

class ParticleSystem;
struct Coord3D;

namespace FamStrikes
{

bool enabled();
// The Superweapons slider (1: as made).
float strength();

struct Nuke
{
	float x = 0.0f, y = 0.0f, z = 0.0f; // ground zero
	float reach = 200.0f;               // how far the blast does harm
	float age = 0.0f, seed = 0.0f;
	unsigned firstSystem = 0u, lastSystem = 0u; // the original effect's particle systems
};
constexpr float kNukeCloudLife = 20.0f, kNukeWallLife = 9.0f;

// A stretch of ground the particle cannon has gone over.
struct Burn
{
	float a[3] = {}, b[3] = {};
	float ageA = 0.0f, ageB = 0.0f;  // seconds since the beam was at each end
	float wide = 10.0f, seed = 0.0f;
	unsigned id = 0u;
	float heatA() const;             // 1: just melted, 0: cold
	float heatB() const;
	float burnt() const;             // how much of the scorched earth still shows
};

// Where a particle cannon's beam meets the ground now.
struct Contact { unsigned id; float x, y, z, wide; };
struct Hit { float x, y, z, age, seed; };
struct Burst { float x, y, z, reach; };

// A nuclear missile going off: note what the original effect starts, between the two calls.
void beginNuclear();
void endNuclear(const Coord3D &at, float reach);
// A laser or energy beam drawn this frame; only one that comes down from orbit counts.
void seeBeam(unsigned id, const float start[3], const float end[3], float radius);

// Once a frame.
void update();

const std::vector<Nuke> &nukes();
const std::vector<Burn> &burns();
const std::vector<Contact> &contacts();
const std::vector<Hit> &scudHits();
// Explosions to set off this frame (the caller empties the list).
std::vector<Burst> &pendingBursts();

// 0..: how far the flash of a nuclear blast whitens the picture right now.
float flash();
// Inside a fresh nuclear blast: its cloud and dust take the place of the usual ones.
bool insideNuke(float x, float y);
// How far a cloud of toxin left by a Scud has spread (1: all the ground the game gave it).
float toxinSpread(float x, float y, float cloudAge);
// The original nuclear effect's own sprites: whether this system is one of them, and their share still drawn.
bool isReplaced(ParticleSystem *ps);
float spriteKeep(ParticleSystem *ps);

}
