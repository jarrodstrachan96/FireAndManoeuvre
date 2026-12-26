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

// GeneralsX @feature Jarrod Strachan 26/12/2026 Crashes in the way that is asked for, as the game could. Only for the test.
#include <windows.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <stdexcept>
#include <string>
#include <thread>

#include "MiniDumper/CrashReport.h"

namespace
{

volatile int g_none = 0;
int *volatile g_nothing = nullptr;

__declspec(noinline) int deep(int n)
{
	volatile char room[4096];
	room[0] = static_cast<char>(n);
	return deep(n + 1) + room[0];
}

struct Base
{
	Base() { call(); }
	virtual ~Base() = default;
	void call() { part(); }
	virtual void part() = 0;
};
struct Made : Base
{
	void part() override {}
};

__declspec(noinline) void throwIt()
{
	throw std::runtime_error("a file is missing: C:\\Users\\Somebody Else\\x.ini");
}

__declspec(noinline) void crash(const std::string &how)
{
	if (how == "read")
		*g_nothing = 1;
	else if (how == "divide")
		g_none = 1 / g_none;
	else if (how == "stack")
		g_none = deep(0);
	else if (how == "throw")
		throwIt();
	else if (how == "abort")
		std::abort();
	else if (how == "pure")
		Made();
	else if (how == "parameter")
		std::printf(static_cast<const char *>(static_cast<void *>(g_nothing)));
	else if (how == "heap")
	{
		void *const p = HeapAlloc(GetProcessHeap(), 0, 64);
		std::memset(p, 0x5A, 512); // (over its end)
		HeapFree(GetProcessHeap(), 0, p);
		HeapFree(GetProcessHeap(), 0, p);
	}
	else if (how == "failfast")
		__fastfail(7);
	else if (how == "thread")
		std::thread([] { *g_nothing = 1; }).join();
	else if (how == "giveup")
	{
		try
		{
			throwIt();
		}
		catch (const std::exception &e)
		{
			CrashReport::giveUp(e.what());
		}
	}
	else if (how == "killed")
		TerminateProcess(GetCurrentProcess(), 1);
}

} // namespace

int main(int count, char **words)
{
	CrashReport::begin();
	CrashReport::fact("graphics", "enhanced");
	CrashReport::fact("map", "to be replaced");
	CrashReport::fact("map", "Maps\\Test\\Test.map");
	const char *const user = std::getenv("USERNAME");
	CrashReport::fact("saved by", user != nullptr ? user : "");
	volatile char secret[] = "THE-SECRET-IN-MEMORY-4711"; // (must not be in the report)
	if (count > 1)
		crash(words[1]);
	return secret[0] == 'T' ? 0 : 5;
}
