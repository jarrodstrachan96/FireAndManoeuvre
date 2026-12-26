/*
**	Command & Conquer Generals Zero Hour(tm)
**	Copyright 2026 Electronic Arts Inc.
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

// GeneralsX @feature Jarrod Strachan 26/12/2026 Crash reports that a player can hand on. On 64-bit Windows, a game that crashes
// lets PlayFireAndManoeuvre.exe look at it from outside, write one report file and say where that is. Nothing is sent by itself.
// Elsewhere all of this does nothing (macOS writes reports of its own).
#pragma once

namespace CrashReport
{

#if defined(RTS_ENABLE_CRASHDUMP) && defined(_WIN64) && defined(_MSC_VER)
// From here on crashes are reported. As early as possible, on the main thread.
void begin();
// Something worth knowing in a report, such as the map. Replaces what was said under that name; empty takes it away.
void fact(const char *name, const char *value);
// The game itself found that it cannot go on. Returns only if no report could be made.
void giveUp(const char *reason);
#else
inline void begin() {}
inline void fact(const char *, const char *) {}
inline void giveUp(const char *) {}
#endif

} // namespace CrashReport
