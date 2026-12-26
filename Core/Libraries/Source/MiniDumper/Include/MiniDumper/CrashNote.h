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

// GeneralsX @feature Jarrod Strachan 26/12/2026 What the Windows game leaves in its own memory for a crash report.
// PlayFireAndManoeuvre.exe, which writes the report, reads it from there: so nothing has to be put together by a game that has
// just crashed. Both programs come from the same build, and the first two numbers show whether they really do.
#pragma once

#include <cstdint>

struct CrashNote
{
	static constexpr uint32_t kMagic = 0x464D4331; // "FMC1"
	static constexpr int kFacts = 16, kThrows = 4, kFrames = 32;

	uint32_t magic = kMagic;
	uint32_t size = sizeof(CrashNote);
	char reason[512] = {}; // if the game itself found that it cannot go on
	struct Fact { char name[24]; char value[136]; } facts[kFacts] = {};
	// The last errors that were thrown, and from where: one that was caught on its way up says nothing of that any more
	struct Throw { uint32_t code, count; uint64_t tick, frames[kFrames]; } throws[kThrows] = {};
	uint32_t thrown = 0;
};

// The game ends with this code once a report has been made. For anything else that is not 0, whoever started it looks closer.
constexpr uint32_t kCrashReported = 0x0FAD0001;
