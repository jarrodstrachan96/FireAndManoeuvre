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

#pragma once

#include <cstdlib>
#include <filesystem>
#include <string>
#include <system_error>

namespace GeneralsX
{
namespace Graphics
{

// GeneralsX @feature Jarrod Strachan 24/12/2026 Where our logs go, on every system:
// macOS ~/Library/Logs/FireAndManoeuvre, Windows %LOCALAPPDATA%\FireAndManoeuvre\Logs, elsewhere
// ~/.cache/FireAndManoeuvre/logs. Made if it is not there; empty if there is nowhere to put them.
inline const std::string &logFolder()
{
	static const std::string folder = []() -> std::string {
#if defined(_WIN32)
		const char *home = std::getenv("LOCALAPPDATA");
		const char *const inside = "/FireAndManoeuvre/Logs";
#elif defined(__APPLE__)
		const char *home = std::getenv("HOME");
		const char *const inside = "/Library/Logs/FireAndManoeuvre";
#else
		const char *home = std::getenv("HOME");
		const char *const inside = "/.cache/FireAndManoeuvre/logs";
#endif
		if (home == nullptr || home[0] == '\0')
			return std::string();
		const std::string made = std::string(home) + inside;
		std::error_code error;
		std::filesystem::create_directories(made, error);
		return std::filesystem::is_directory(made, error) ? made : std::string();
	}();
	return folder;
}

} // namespace Graphics
} // namespace GeneralsX
