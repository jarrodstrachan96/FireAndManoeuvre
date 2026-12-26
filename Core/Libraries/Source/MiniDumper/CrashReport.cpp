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

// GeneralsX @feature Jarrod Strachan 26/12/2026 See CrashReport.h. Nothing here takes memory from the game's own memory manager
// once a crash has happened, as that may be what is broken.
#include "MiniDumper/CrashReport.h"

#if defined(RTS_ENABLE_CRASHDUMP) && defined(_WIN64) && defined(_MSC_VER)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>

#include "MiniDumper/CrashNote.h"

namespace
{

constexpr DWORD kCppError = 0xE06D7363, kHeapDamaged = 0xC0000374, kOwnError = 0xE0FAD001;
constexpr DWORD kMostWait = 60000;

CrashNote g_note;
SRWLOCK g_noteLock = SRWLOCK_INIT;
wchar_t g_helper[MAX_PATH] = {};
HANDLE g_seen = nullptr; // set by the other program once it has looked at everything
wchar_t g_seenName[64] = {};
volatile LONG g_reporter = 0; // the thread that reports; only the first crash counts

// Lets the other program look, and ends the game. Returns if that did not work.
void report(EXCEPTION_POINTERS *e)
{
	const LONG self = static_cast<LONG>(GetCurrentThreadId());
	const LONG first = InterlockedCompareExchange(&g_reporter, self, 0);
	if (first == self)
		return; // (crashed again while it reported)
	if (first != 0)
		Sleep(INFINITE); // (another thread is at it, and will end the game)

	if (g_helper[0] != L'\0' && g_seen != nullptr)
	{
		static wchar_t line[MAX_PATH + 160];
		swprintf_s(line, L"\"%s\" --crash %lu %lu %llu %llu %s", g_helper, GetCurrentProcessId(), GetCurrentThreadId(),
			reinterpret_cast<unsigned long long>(e), reinterpret_cast<unsigned long long>(&g_note), g_seenName);
		STARTUPINFOW s = {};
		s.cb = sizeof(s);
		PROCESS_INFORMATION p = {};
		if (CreateProcessW(g_helper, line, nullptr, nullptr, FALSE, 0, nullptr, nullptr, &s, &p))
		{
			AllowSetForegroundWindow(p.dwProcessId);
			const HANDLE either[2] = { g_seen, p.hProcess };
			if (WaitForMultipleObjects(2, either, FALSE, kMostWait) == WAIT_OBJECT_0)
				TerminateProcess(GetCurrentProcess(), kCrashReported); // (no tidying up: that could hang or crash again)
		}
	}
	InterlockedExchange(&g_reporter, 0);
}

LONG WINAPI unhandled(EXCEPTION_POINTERS *e)
{
	report(e);
	TerminateProcess(GetCurrentProcess(), e->ExceptionRecord->ExceptionCode);
	return EXCEPTION_EXECUTE_HANDLER;
}

// Sees every error first, also those that are then dealt with
LONG WINAPI atThrow(EXCEPTION_POINTERS *e)
{
	const DWORD code = e->ExceptionRecord->ExceptionCode;
	if (code == kHeapDamaged) // (Windows ends the program for this without asking anybody else)
		report(e);
	else if (code == kCppError)
	{
		CrashNote::Throw &t = g_note.throws[(InterlockedIncrement(reinterpret_cast<volatile LONG *>(&g_note.thrown)) - 1) % CrashNote::kThrows];
		t.code = code;
		t.tick = GetTickCount64();
		void *frames[CrashNote::kFrames];
		t.count = CaptureStackBackTrace(0, CrashNote::kFrames, frames, nullptr);
		for (uint32_t i = 0; i < t.count; ++i)
			t.frames[i] = reinterpret_cast<uint64_t>(frames[i]);
	}
	return EXCEPTION_CONTINUE_SEARCH;
}

__declspec(noinline) void reportFromHere(const char *reason)
{
	if (reason != nullptr && g_note.reason[0] == '\0')
		strncpy_s(g_note.reason, reason, _TRUNCATE);
	CONTEXT context = {};
	RtlCaptureContext(&context);
	EXCEPTION_RECORD record = {};
	record.ExceptionCode = kOwnError;
	record.ExceptionAddress = reinterpret_cast<void *>(context.Rip);
	EXCEPTION_POINTERS both = { &record, &context };
	report(&both);
}

[[noreturn]] void endWith(const char *reason)
{
	reportFromHere(reason);
	TerminateProcess(GetCurrentProcess(), kOwnError);
	for (;;)
		Sleep(INFINITE);
}

void __cdecl onTerminate() { endWith("an error that nobody dealt with (std::terminate)"); }
void __cdecl onAbort(int) { endWith("the program gave up (abort)"); }
void __cdecl onPureCall() { endWith("a call to something that is already gone (pure virtual call)"); }
void __cdecl onBadParameter(const wchar_t *, const wchar_t *, const wchar_t *, unsigned int, uintptr_t)
{
	endWith("a wrong value was given to the C library");
}

} // namespace

namespace CrashReport
{

void begin()
{
	if (g_seen != nullptr)
		return;
	const DWORD length = GetModuleFileNameW(nullptr, g_helper, MAX_PATH);
	wchar_t *cut = length > 0 && length < MAX_PATH ? wcsrchr(g_helper, L'\\') : nullptr;
	const wchar_t *const name = L"PlayFireAndManoeuvre.exe";
	if (cut != nullptr && static_cast<size_t>(cut + 1 - g_helper) + wcslen(name) < MAX_PATH)
		wcscpy_s(cut + 1, MAX_PATH - static_cast<size_t>(cut + 1 - g_helper), name);
	else
		g_helper[0] = L'\0';
	if (g_helper[0] != L'\0' && GetFileAttributesW(g_helper) == INVALID_FILE_ATTRIBUTES)
		g_helper[0] = L'\0';
	swprintf_s(g_seenName, L"Local\\FireAndManoeuvreCrash%lu", GetCurrentProcessId());
	g_seen = CreateEventW(nullptr, TRUE, FALSE, g_seenName);

	ULONG room = 64 * 1024; // so that a full stack can still be reported
	SetThreadStackGuarantee(&room);
	SetUnhandledExceptionFilter(unhandled);
	AddVectoredExceptionHandler(1, atThrow);
	std::set_terminate(onTerminate);
	std::signal(SIGABRT, onAbort);
	_set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
	_set_purecall_handler(onPureCall);
	_set_invalid_parameter_handler(onBadParameter);
}

void fact(const char *name, const char *value)
{
	AcquireSRWLockExclusive(&g_noteLock);
	CrashNote::Fact *free = nullptr;
	for (CrashNote::Fact &f : g_note.facts)
	{
		if (std::strncmp(f.name, name, sizeof(f.name) - 1) == 0)
		{
			free = &f;
			break;
		}
		if (free == nullptr && f.name[0] == '\0')
			free = &f;
	}
	if (free != nullptr)
	{
		const bool gone = value == nullptr || value[0] == '\0';
		strncpy_s(free->value, gone ? "" : value, _TRUNCATE);
		strncpy_s(free->name, gone ? "" : name, _TRUNCATE);
	}
	ReleaseSRWLockExclusive(&g_noteLock);
}

void giveUp(const char *reason)
{
	reportFromHere(reason);
}

} // namespace CrashReport
#endif
