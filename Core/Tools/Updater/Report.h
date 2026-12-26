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

// GeneralsX @feature Jarrod Strachan 26/12/2026 Crash reports: one file that a player can hand on, if they want to
#pragma once

#include <string>
#include <vector>
#include <windows.h>

namespace FamReport
{

// Started by a game that has just crashed (--crash <process> <thread> <its error> <its CrashNote> <event>): looks at it, lets it
// end, writes the report and shows where it is.
int crashed(const std::vector<std::wstring> &words, const std::wstring &folder, bool quiet);

// Waits for a game that this program started. Says true, and what happened, if it ended badly and has not been reported yet.
bool endedBadly(HANDLE game, DWORD &code);

// Writes a report without having seen the crash itself, and shows where it is.
int afterwards(DWORD code, const std::wstring &folder, bool quiet);

} // namespace FamReport
