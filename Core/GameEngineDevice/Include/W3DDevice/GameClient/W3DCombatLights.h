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
// Fire & Manoeuvre: light thrown by the fighting itself, for rendering only. Muzzle flashes
// (where the model shows its flash, or where a unit fires), tracers, missiles and rockets
// carrying their exhaust's light, and laser and energy beams glowing in their own colour.
// Read from the client's drawing; nothing feeds back into the game logic.
/////////////////////////////////////////////////////////////////////////////////

#pragma once

#include <vector>

namespace FamCombat
{

struct Light
{
	float x = 0.0f, y = 0.0f, z = 0.0f;
	float r = 0.0f, g = 0.0f, b = 0.0f;   // intensity included
	float inner = 0.0f, outer = 0.0f;
};

bool enabled();

// A model showed its muzzle flash (world position of the flash bone).
void muzzleFlash(unsigned drawableId, float x, float y, float z);
// A tracer drawn this frame (its middle), its colour and opacity.
void tracer(float x, float y, float z, float r, float g, float b, float opacity);
// A laser or energy beam drawn this frame.
void beam(const float start[3], const float end[3], float r, float g, float b, float width);
// The look of a beam drawn this frame (Energy Beams): id is its drawable's, so a beam drawn more
// than once in a frame (reflections) counts once. arc: how high its middle rises.
struct Beam
{
	unsigned id = 0u;
	float start[3] = {}, end[3] = {};
	float r = 0.0f, g = 0.0f, b = 0.0f;  // hue, brightest channel 1
	float width = 1.0f, arc = 0.0f;
};
void beamLook(const Beam &beam);
const std::vector<Beam> &beams();
// Glowing exhaust seen on a projectile (from the particle scan).
void noteExhaust(unsigned drawableId, float r, float g, float b);

// Once a frame, before collect().
void update();
// This frame's lights, strongest first.
void collect(std::vector<Light> &out);

}
