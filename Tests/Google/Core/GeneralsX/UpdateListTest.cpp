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

// What the Windows updater accepts as a list of files (Core/Tools/Updater/UpdateList.h)
#include "Updater/UpdateList.h"

#include <gtest/gtest.h>

namespace
{

const std::string kSum(64, 'a');

std::string listWith(const std::string &line)
{
	return "FireAndManoeuvre files 1\nversion 1.5\nstart game.exe\nfile " + kSum + " 12 v1.5 game.exe\n" + line;
}

bool reads(const std::string &text)
{
	FamUpdate::List list;
	std::string why;
	const bool ok = FamUpdate::readList(text, list, why);
	EXPECT_EQ(ok, why.empty()) << why;
	EXPECT_EQ(ok, !list.files.empty());
	return ok;
}

} // namespace

TEST(UpdateListTest, ReadsAList)
{
	FamUpdate::List list;
	std::string why;
	ASSERT_TRUE(FamUpdate::readList(listWith("file " + kSum + " 5 v1.4 fonts/barlow medium.ttf\r\nnews something later\n"), list, why)) << why;
	EXPECT_EQ(list.version, "1.5");
	EXPECT_EQ(list.start, "game.exe");
	ASSERT_EQ(list.files.size(), 2u);
	EXPECT_EQ(list.files[1].path, "fonts/barlow medium.ttf");
	EXPECT_EQ(list.files[1].size, 5u);
	EXPECT_EQ(list.files[1].release, "v1.4");
	EXPECT_NE(list.find("Fonts/Barlow Medium.TTF"), nullptr);
	EXPECT_EQ(list.find("other"), nullptr);
}

TEST(UpdateListTest, StaysInTheFolderAndOffTheOriginalGame)
{
	for (const char *path : { "a.exe", "fonts/LICENSE.barlow", "menu-pictures/a.jpg", "generalsx.big", "LICENSE.md", "a/b/c/d.dll" })
		EXPECT_TRUE(FamUpdate::isAllowedPath(path)) << path;
	for (const char *path : { "", "/a.txt", "a.txt/", "a//b.txt", "../a.txt", "a/../b.txt", "a/./b.txt", "C:/a.txt", "C:a.txt", "a\\b.txt", "a.txt.", "a.txt ",
			" a.txt", "a.txt:b", ".a.txt", "con.txt", "NUL.dll", "x/com1.txt", "INIZH.big", "data/generalsx.big", "Generals.exe", "WorldBuilder.exe",
			"Data/INI/a.ini", "a.bat", "a.lnk", "a", "a/b/c/d/e.dll", "\xc3\xa4.txt", "a\n.txt", "a%2f.txt", "FamUpdate/swap.txt", "FireAndManoeuvre-files.txt" })
		EXPECT_FALSE(FamUpdate::isAllowedPath(path)) << path;
	EXPECT_FALSE(FamUpdate::isAllowedPath(std::string(200, 'a') + ".txt"));
}

TEST(UpdateListTest, RefusesAllOfAListWithAnythingWrongInIt)
{
	EXPECT_TRUE(reads(listWith("")));
	EXPECT_FALSE(reads(""));
	EXPECT_FALSE(reads("<html>"));
	EXPECT_FALSE(reads("FireAndManoeuvre files 2\nversion 1\n"));
	EXPECT_FALSE(reads("FireAndManoeuvre files 1\nversion 1\n"));
	EXPECT_FALSE(reads(listWith("version 2\n")));
	EXPECT_FALSE(reads(listWith("file " + kSum + " 5 v1 ../a.txt\n")));
	EXPECT_FALSE(reads(listWith("file " + kSum + " 5 v1 GAME.exe\n")));
	EXPECT_FALSE(reads(listWith("file " + kSum + " -5 v1 a.txt\n")));
	EXPECT_FALSE(reads(listWith("file " + kSum + " 5 ../v1 a.txt\n")));
	EXPECT_FALSE(reads(listWith("file " + kSum + " 9999999999 v1 a.txt\n")));
	EXPECT_FALSE(reads(listWith("file " + std::string(64, 'A') + " 5 v1 a.txt\n")));
	EXPECT_FALSE(reads(listWith("file abc 5 v1 a.txt\n")));
	EXPECT_FALSE(reads("FireAndManoeuvre files 1\nversion 1\nstart other.exe\nfile " + kSum + " 12 v1 game.exe\n"));
}
