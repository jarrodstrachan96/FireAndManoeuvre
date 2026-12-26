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
// Fire & Manoeuvre: the day/night cycle and dynamic weather.
//
// Rendering only. Time comes from the match clock (the logic frame counter, read
// only), so every player sees the same sky at the same moment of a match, but
// nothing here is ever written back to the simulation: the game's own time of day
// (which stealth, garrisons and some scripts read) stays exactly as the map set it.
// The cycle changes only the lighting values the renderer reads.
/////////////////////////////////////////////////////////////////////////////////
#pragma once

namespace FamEnvironment
{

struct State
{
	bool  active = false;       // a match is running and the environment is being driven
	float dayPhase = 0.0f;      // 0..1 through the cycle (for diagnostics)
	float night = 0.0f;         // 0 = full day, 1 = deep night
	float sunHeight = 0.8f;     // sine of the sun's angle above the horizon (below 0 at night)
	float cloudCover = 0.5f;    // 0..1 share of the sky covered (cloud shadows)
	float overcast = 0.0f;      // 0..1 how much the clouds dim the sun
	float rain = 0.0f;          // 0..1 rain intensity (0 on snow maps)
	float wetness = 0.0f;       // 0..1 how wet the ground is (rises in rain, dries after)
	float lightning = 0.0f;     // current lightning flash brightness (0 = none)
	float windX = 1.0f;         // wind direction (unit vector)
	float windY = 0.35f;
	float wind = 0.4f;          // 0..1.2 wind strength
	int   weatherType = 0;      // 0 clear, 1 cloudy, 2 overcast, 3 rain, 4 storm
};

// Call once per rendered frame, before the scene is drawn. Applies the cycle's
// lighting to the renderer's light values when it has changed enough to matter.
void update();

const State &state();

// How strongly the map's own lighting (as the map set it, before the day/night cycle and the
// weather change it) lights open ground: ambient plus most of the sun, as luma. Fires and other
// lights are measured against this, so night falling around them leaves them as bright as
// they were and they stand out more. Negative when no map is being driven.
float mapLightLevel();

// Seconds of match time (logic frames / frame rate), the clock everything runs on.
float matchSeconds();

} // namespace FamEnvironment
