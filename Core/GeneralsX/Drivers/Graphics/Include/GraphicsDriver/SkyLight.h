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

////////////////////////////////////////////////////////////////////////////////
// SkyLight.h: natural light (Fire & Manoeuvre)
//
// Sunlight and sky light worked out from how air scatters light, at any height of the sun:
// white sun and blue sky at noon, golden sun and violet shade towards evening, blue dusk.
// The game lights a scene in display numbers that stop at white, and one grey-ish ambient
// colour fills every shadow. From the map's lights and the sun's height this gives the two
// things needed to light the finished picture again: what the light on a surface was, and
// what it is under a real sun and sky (linear, may exceed white). Plain numbers, no GPU:
// any driver can use it.
////////////////////////////////////////////////////////////////////////////////

#pragma once

#include <vector>

namespace GeneralsX
{
namespace Graphics
{

constexpr int kMaxMapLights = 3;

// The map's own lights, in the display numbers the game uses.
struct MapLights
{
	int count = 1;
	float ambient[3] = { 0.35f, 0.35f, 0.35f };                      // of all lights together
	float toward[kMaxMapLights][3] = { { 0.0f, 0.0f, 1.0f }, {}, {} }; // unit vectors to each light
	float diffuse[kMaxMapLights][3] = { { 0.75f, 0.75f, 0.75f }, {}, {} };
};

// Light on a surface facing one of five ways (linear). In between, see skyFill().
struct SkyFill
{
	float up[3], down[3];              // open sky; the light the ground throws back
	float toward[3], away[3], side[3]; // walls facing the sun, away from it, and across
};

struct NaturalLight
{
	float sun[3] = {};       // on a surface facing the sun (linear, may exceed 1)
	float toward[3] = {};    // unit vector to the sun, as the map has it
	float azimuth[2] = {};   // its compass direction
	SkyFill fill = {};
	float horizon[3] = {};   // colour of the air near the horizon, brightest channel 1
};

// Light from the sky in a direction (z up), for a sun in the direction (sqrt(1-h*h), 0, h).
// Linear, relative to the sun's light above the air. Below the horizon: the horizon's.
void skyRadiance(const float dir[3], float sunHeight, float out[3]);

// The sun's colour and strength after the air at that height (sine of the angle above the
// horizon): 1 = nothing lost.
void sunTransmittance(float sunHeight, float out[3]);

// The sky as a small picture, brightness evened out as the eye would. Across: angle round
// from the sun (0..180 degrees). Down: square root of height above the horizon. RGBA; the
// alpha channel holds the sun's height.
constexpr int kSkyPictureWidth = 48;
constexpr int kSkyPictureHeight = 24;
void makeSkyPicture(float sunHeight, std::vector<float> &rgba);

// What the game's own lighting puts on a surface facing n (linear).
void mapLight(const MapLights &map, const float n[3], float out[3]);

// Sky and ground light on a surface facing n (linear).
void skyFill(const NaturalLight &light, const float n[3], float out[3]);

// The new light. Open sunlit ground keeps the brightness the map gives it; shade takes the
// sky's colour and never gets darker than before. overcast 0..1: clouds soften and grey it.
// colour: 1 = natural, 0 = no colour of its own, above 1 = richer.
NaturalLight makeNaturalLight(const MapLights &map, float sunHeight, float overcast, float colour);

} // namespace Graphics
} // namespace GeneralsX
