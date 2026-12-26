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

// GeneralsX @feature Jarrod Strachan 24/12/2026 The list of a version's files, for the updater. Platform independent.
//
//   FireAndManoeuvre files 1
//   version 1.5.1
//   start FireAndManoeuvreZH.exe
//   file <sha256> <bytes> <release that holds it> <path below the game's folder>
//
// Nothing outside the game's folder and none of the original game's files may ever be written, whatever a list says.
#pragma once

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace FamUpdate
{

struct File
{
	std::string hash;    // SHA-256, 64 small hex digits
	uint64_t size = 0;
	std::string release; // tag of the release that holds it
	std::string path;    // with '/'
};

struct List
{
	std::string version;
	std::string start;
	std::vector<File> files;

	const File *find(std::string_view path) const;
};

inline std::string lower(std::string_view text)
{
	std::string out(text);
	for (char &c : out)
		if (c >= 'A' && c <= 'Z')
			c = static_cast<char>(c - 'A' + 'a');
	return out;
}

inline const File *List::find(std::string_view path) const
{
	const std::string want = lower(path);
	for (const File &f : files)
		if (lower(f.path) == want)
			return &f;
	return nullptr;
}

inline bool isHash(std::string_view text)
{
	return text.size() == 64 && std::all_of(text.begin(), text.end(), [](char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'); });
}

// A word that can stand in a web address or be shown as it is
inline bool isPlainWord(std::string_view text)
{
	return !text.empty() && text.size() <= 64 && text.front() != '.' && text.find("..") == std::string_view::npos
		&& std::all_of(text.begin(), text.end(), [](char c) {
			return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '.' || c == '-' || c == '_';
		});
}

// May this path be written to? Only plain names below the game's folder, and only kinds of files that we make.
inline bool isAllowedPath(std::string_view path)
{
	if (path.empty() || path.size() > 160)
		return false;
	std::string_view rest = path;
	size_t parts = 0;
	while (!rest.empty())
	{
		const size_t cut = rest.find('/');
		const std::string_view part = rest.substr(0, cut);
		if (cut != std::string_view::npos && cut + 1 == rest.size())
			return false;
		rest = cut == std::string_view::npos ? std::string_view() : rest.substr(cut + 1);
		if (++parts > 4 || part.empty() || part.front() == '.' || part.front() == ' ' || part.back() == '.' || part.back() == ' ')
			return false;
		for (char c : part)
			if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '.' || c == '-' || c == '_' || c == ' ' || c == '+'))
				return false;
		// Names that Windows keeps for devices
		const std::string name = lower(part.substr(0, part.find('.')));
		static const std::set<std::string> devices = { "con", "prn", "aux", "nul", "com1", "com2", "com3", "com4", "com5", "com6", "com7", "com8",
			"com9", "lpt1", "lpt2", "lpt3", "lpt4", "lpt5", "lpt6", "lpt7", "lpt8", "lpt9" };
		if (devices.count(name) != 0)
			return false;
	}
	const std::string low = lower(path);
	const size_t slash = low.rfind('/'), dot = low.rfind('.');
	if (dot == std::string::npos || (slash != std::string::npos && dot < slash))
		return low.rfind("fonts/license", 0) == 0;
	const std::string kind = low.substr(dot);
	if (low == "generals.exe" || low == "worldbuilder.exe")
		return false;
	if (low == "fireandmanoeuvre-files.txt" || low.rfind("famupdate/", 0) == 0) // (the updater's own)
		return false;
	if (kind == ".big")
		return low == "generalsx.big";
	if (low.rfind("fonts/license.", 0) == 0)
		return true;
	static const std::set<std::string> kinds = { ".exe", ".dll", ".txt", ".md", ".jpg", ".png", ".bin", ".ttf", ".otf", ".json" };
	return kinds.count(kind) != 0;
}

// Reads a list. Refuses all of it, with a reason, if anything in it is not as it should be.
inline bool readList(std::string_view text, List &list, std::string &why)
{
	list = List();
	std::set<std::string> seen;
	size_t number = 0;
	auto bad = [&](const char *what) {
		why = "line " + std::to_string(number) + ": " + what;
		list = List();
		return false;
	};
	auto word = [](std::string_view &line) {
		const size_t cut = line.find(' ');
		const std::string_view w = line.substr(0, cut);
		line = cut == std::string_view::npos ? std::string_view() : line.substr(cut + 1);
		return w;
	};
	while (!text.empty())
	{
		const size_t cut = text.find('\n');
		std::string_view line = text.substr(0, cut);
		text = cut == std::string_view::npos ? std::string_view() : text.substr(cut + 1);
		if (!line.empty() && line.back() == '\r')
			line.remove_suffix(1);
		if (++number == 1)
		{
			if (line != "FireAndManoeuvre files 1")
				return bad("not a list of files that this updater knows");
			continue;
		}
		if (line.empty())
			continue;
		const std::string_view what = word(line);
		if (what == "version" || what == "start")
		{
			std::string &to = what == "version" ? list.version : list.start;
			if (!to.empty() || !isPlainWord(line))
				return bad("a bad version or program name");
			to = line;
		}
		else if (what == "file")
		{
			File f;
			f.hash = word(line);
			const std::string size(word(line));
			f.release = word(line);
			f.path = line;
			if (!isHash(f.hash))
				return bad("a bad checksum");
			if (size.empty() || size.size() > 10 || size.find_first_not_of("0123456789") != std::string::npos)
				return bad("a bad size");
			f.size = std::strtoull(size.c_str(), nullptr, 10);
			if (f.size > (uint64_t(1) << 30))
				return bad("a file that is too large");
			if (!isPlainWord(f.release))
				return bad("a bad release name");
			if (!isAllowedPath(f.path))
				return bad("a path that may not be written to");
			if (!seen.insert(lower(f.path)).second)
				return bad("the same file twice");
			list.files.push_back(std::move(f));
		}
		// (other words: something newer than this updater)
	}
	if (list.version.empty() || list.files.empty())
		return bad("no version or no files");
	if (!list.start.empty() && list.find(list.start) == nullptr)
		return bad("the program to start is not in the list");
	return true;
}

} // namespace FamUpdate
