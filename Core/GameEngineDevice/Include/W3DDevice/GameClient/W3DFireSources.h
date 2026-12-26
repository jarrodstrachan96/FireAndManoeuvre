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
// FILE: W3DEnvironment.h ///////////////////////////////////////////////////////
// FILE: W3DFireSources.h ////////////////////////////////////////////////////////
// Fire & Manoeuvre: where things are burning and smoking right now.
//
// Rendering only. Scans the game client's particle systems (which are visuals, not
// simulation) for fire and smoke, groups them into steady sources (a burning building,
// a wreck, a flame unit's fire) and smooths them over time so lights and smoke columns
// built from them never flicker on and off with individual particles.
/////////////////////////////////////////////////////////////////////////////////
#pragma once

#include <vector>

class ParticleSystem;

namespace FamFireSources
{

struct Source
{
	float x = 0.0f, y = 0.0f, z = 0.0f; // base of the fire / smoke (lowest particles)
	float fire = 0.0f;                  // smoothed amount of flame (0.1 small .. 2+ inferno)
	float smoke = 0.0f;                 // smoothed amount of smoke
	float spread = 10.0f;               // horizontal size of the source (world units)
	float darkness = 0.5f;              // 0: pale smoke / steam, 1: black oil smoke
	float seed = 0.0f;
	float age = 0.0f;                   // seconds since first seen
	// Latest measurement from the (10 Hz) particle scan; the values above glide towards
	// these every frame so nothing visibly steps.
	float targetX = 0.0f, targetY = 0.0f, targetZ = 0.0f;
	float targetSpread = 10.0f, targetDarkness = 0.5f;
	float vx = 0.0f, vy = 0.0f;          // velocity of real, sustained movement (0 for a fire that stays put)
	float slowX = 0.0f, slowY = 0.0f;    // position followed slowly (lags a moving source by speed * 1.15 s)
	// Smoke column weight 0..1: only lasting fires (burning for seconds) and smoke that keeps
	// pouring from one spot get a column, never dust, gun smoke, trails or a blast's brief fire.
	float column = 0.0f;
	float burnTime = 0.0f, steadyTime = 0.0f;
	// internal
	float targetFire = 0.0f, targetSmoke = 0.0f;
	bool seen = false;
};

// A puff of dust in the world: left behind a vehicle that kicks up dust (where it was, not where
// it is), or thrown out over the ground by a blast. Rendering only.
struct DustPuff
{
	float x = 0.0f, y = 0.0f, z = 0.0f; // on the ground
	float vx = 0.0f, vy = 0.0f;         // thrown dust slides out and slows down
	float driftX = 0.0f, driftY = 0.0f; // how far the wind has carried it
	float radius = 8.0f;
	float age = 0.0f, life = 3.5f;
	float seed = 0.0f;
	float amount = 1.0f;                // thickness 0..1+
	float earth = 0.8f;                 // 0 grey .. 1 the colour of the earth
	float darkness = 0.3f;
	unsigned serial = 0u;               // order of creation (keeps the renderer's list stable)
};

// Call once per rendered frame.
void update();
const std::vector<Source> &sources();
// Every small burning thing seen in the last scan (burning debris, a flaming piece of a wreck),
// moving or not, too small to make a fire source of its own: for little flickering lights.
struct Flame
{
	unsigned id;
	float x, y, z;
	float amount;   // 0..1, how much flame
};
const std::vector<Flame> &flames();
// Diagnostics: what the last scan saw.
struct ScanCounts
{
	int additive = 0, additiveWarm = 0, alpha = 0, alphaWarm = 0, otherType = 0, noPosition = 0;
};
const ScanCounts &scanCounts();
// A cloud of toxin, anthrax or radiation in sight, as the game's particles show it. Rendering only.
struct Gas
{
	float x = 0.0f, y = 0.0f, z = 0.0f; // on the ground, in its middle
	float radius = 12.0f;
	float r = 0.45f, g = 1.0f, b = 0.2f; // hue, brightest channel 1
	float amount = 0.0f;                // 0..1, eased
	float age = 0.0f, seed = 0.0f;
	// Latest measurement; the values above glide towards it.
	float tx = 0.0f, ty = 0.0f, tz = 0.0f, tr = 12.0f, tAmount = 0.0f;
	bool seen = false;
};
const std::vector<Gas> &gases();
// Share of a gas system's own sprites still drawn while a cloud stands in for them (1: all);
// groundZ gets the ground under the cloud.
float gasSpriteKeep(ParticleSystem *ps, float *groundZ = nullptr);
// That share for one particle at height z: the layer on the ground takes the place of nearly all of
// those lying there (they face the camera, so they stood up over whatever was behind them), and
// what sprays or drifts above it keeps more.
inline float gasSpriteKeepAt(float keep, float groundZ, float z)
{
	if (keep >= 1.0f)
		return 1.0f;
	float t = (z - groundZ - 4.0f) / 8.0f;
	t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
	return keep * (0.25f + 0.75f * t);
}
std::vector<DustPuff> &dustPuffs();
// A blast on the ground throws out a ring of dust.
void addBlastDust(float x, float y, float ground, float reach);
// Spray thrown up where a blast hit water (puffs with earth < 0 are white water).
void addWaterSpray(float x, float y, float waterZ, float reach);
// Dust and dirt kicked up from the ground (by its name or texture, or the colour of its particles).
bool isDustSystem(ParticleSystem *ps);
// Share of a dust system's own sprites still drawn while volumetric dust replaces them (1: all),
// near the ground; groundZ gets the ground under its emitter. The volumes are low (up to about
// 25 units), so sprites higher up (an artillery shell's pillar) are drawn in full: see
// dustSpriteKeepAt.
float dustSpriteKeep(ParticleSystem *ps, float *groundZ = nullptr);
// That share for one particle at height z.
inline float dustSpriteKeepAt(float keep, float groundZ, float z)
{
	if (keep >= 1.0f)
		return 1.0f;
	float t = (z - groundZ - 10.0f) / 20.0f;
	t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
	return keep + (1.0f - keep) * t * t * (3.0f - 2.0f * t);
}

}
