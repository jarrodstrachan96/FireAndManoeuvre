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
// FILE: W3DDebugMenu.h ///////////////////////////////////////////////////////////
// Fire & Manoeuvre: a debug menu on the END key (fn + right arrow on a Mac laptop).
// Display settings (time of day, weather, graphics on/off, frame rate, light markers, logs)
// affect this computer's rendering only. Game cheats (money, instant build, reveal map,
// special powers, damage or destroy the selection) work only outside multiplayer, as the
// game's own cheats do, so they can never put a network game out of step.
/////////////////////////////////////////////////////////////////////////////////

#pragma once

namespace FamDebug
{

struct Flags
{
	int timeOfDay = 0;        // 0 auto, 1 dawn, 2 day, 3 dusk, 4 night, 5 fast cycle (2 minutes)
	int weather = 0;          // 0 auto, 1 clear, 2 cloudy, 3 overcast, 4 rain, 5 storm
	bool graphicsOff = false; // every Fire & Manoeuvre effect off, to compare with the original look
	bool showFps = false;
	bool showLights = false;  // a marker on every dynamic light
	bool fireLog = false;     // write fire-lights.log
};

const Flags &flags();

// "Save this frame": true once, on the first frame after the menu action (the post-process
// then saves the scene before and after the Fire & Manoeuvre effects). report() puts a line
// in the game's message area.
bool takeFrameCapture();
void report(const char *text);

// Once a frame, over everything else on screen (from the display).
void draw();

// The light list sent to the renderer this frame (for the light markers).
// kind: 'G' the game's own, 'X' fireball, 'F' fire, 'f' small flame, 'C' combat and others.
void beginLights();
void noteLight(float x, float y, float z, float r, float g, float b, float outer, char kind, float ratio);

}
