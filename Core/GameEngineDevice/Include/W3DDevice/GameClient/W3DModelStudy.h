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

// FILE: W3DModelStudy.h /////////////////////////////////////////////////////////
// Fire & Manoeuvre: photographs every unit, building and prop, all but what grows, from four sides
// each, and lists the parts and joints they are made of, so that new models can be designed to
// match (New Models). Started from the debug menu; everything stays on this computer, in
// ~/Library/Logs/FireAndManoeuvre/model-study. Once all were
// studied, only what has no picture yet is, and added to the list. No model or texture is copied. Rendering only.
/////////////////////////////////////////////////////////////////////////////////
#pragma once

#include <string>

namespace FamStudy
{

void toggle();            // starts, or stops
bool running();
const char *statusText(); // for the menu: "" before the first run
void tick();              // once a frame, before the frame is begun
// GeneralsX @feature Jarrod Strachan 24/12/2026 The scraps an explosion throws are named by no thing: they are noted when met.
void want(const std::string &model); // a model no design stands in for: the next study takes it in

}
