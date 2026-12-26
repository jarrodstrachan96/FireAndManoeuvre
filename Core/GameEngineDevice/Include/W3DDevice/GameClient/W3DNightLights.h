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
// FILE: W3DNightLights.h /////////////////////////////////////////////////////////
// Fire & Manoeuvre: lights that come on after dark. Vehicles shine headlights ahead of
// them, bases are lit by floodlights, and power plants glow onto their surroundings.
// Rendering only: read from what the local player can see (never shrouded, fogged or
// stealthed objects, so a light never gives a hidden unit away), and never written back.
/////////////////////////////////////////////////////////////////////////////////
#pragma once

#include <vector>

namespace FamNight
{
struct Lamp
{
	float x, y, z;
	float r, g, b;       // colour times brightness, as a multiple of the map's own light
	float inner, outer;  // reach
	float dx, dy, dz;    // spotlights: direction the light shines
	float spotCos;       // spotlights: cosine of the cone's half-angle (0 = point light)
	float flicker;       // sputtering and pulsing, on top of the colour
	unsigned id;         // the object it belongs to
	enum Kind { HEADLIGHT, FLOODLIGHT, GLOW } kind;
};

// Once a frame: how dark it is, and every lamp the local player may see (LightKeeper picks
// the ones to light).
void update();
const std::vector<Lamp> &lamps();
// 0 by day .. 1 at night (storms count a little too).
float darkness();
} // namespace FamNight
