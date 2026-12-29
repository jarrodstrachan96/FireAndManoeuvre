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

// GeneralsX @feature Jarrod Strachan 26/12/2026 See Report.h.
//
// A report is one .zip in %LOCALAPPDATA%\FireAndManoeuvre\Crash reports: report.txt (what happened and on what kind of computer),
// crash.dmp (where every part of the program was; no contents of memory) and the ends of the game's own logs. Players may put it
// on a public page, so names of people, computers and folders, and addresses, are taken out. This program never sends it.

#ifndef UNICODE
#define UNICODE
#endif
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include "Report.h"

#include <windows.h>
#include <commctrl.h>
#include <dbghelp.h>
#include <psapi.h>
#include <shellapi.h>
#include <shlobj.h>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <functional>
#include <memory>
#include <regex>

#include "MiniDumper/CrashNote.h"
#include "UpdateList.h"
#include "resource.h"

namespace
{

const wchar_t *const kTitle = L"Fire & Manoeuvre";
const wchar_t *const kPage = L"https://github.com/jarrodstrachan96/FireAndManoeuvre/issues/new";
constexpr size_t kMostOfLog = 120000;
constexpr int kKeep = 10;
// (only logs that say nothing of what a player wrote or whom they played with)
const wchar_t *const kLogs[] = { L"graphics-perf.log", L"models.log", L"ground.log", L"trees.log", L"menu-pictures.log", L"texture-prep.log",
	L"texture-upscale.log", L"fire-lights.log", L"vulkan.log", L"updater.log" };

//---- text --------------------------------------------------------------------------------------------------------------------

std::string narrow(std::wstring_view text, UINT page = CP_UTF8)
{
	if (text.empty())
		return {};
	std::string out(static_cast<size_t>(WideCharToMultiByte(page, 0, text.data(), static_cast<int>(text.size()), nullptr, 0, nullptr, nullptr)), '\0');
	WideCharToMultiByte(page, 0, text.data(), static_cast<int>(text.size()), out.data(), static_cast<int>(out.size()), nullptr, nullptr);
	return out;
}

std::wstring wide(std::string_view text)
{
	if (text.empty())
		return {};
	std::wstring out(static_cast<size_t>(MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0)), L'\0');
	MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), out.data(), static_cast<int>(out.size()));
	return out;
}

std::string line(const char *form, ...)
{
	char text[1024];
	va_list args;
	va_start(args, form);
	std::vsnprintf(text, sizeof(text), form, args);
	va_end(args);
	return text;
}

std::string fileEnd(const std::wstring &path, size_t most)
{
	std::string out;
	HANDLE f = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
	if (f == INVALID_HANDLE_VALUE)
		return out;
	LARGE_INTEGER size = {}, from = {};
	if (GetFileSizeEx(f, &size) && size.QuadPart > 0)
	{
		from.QuadPart = std::max<LONGLONG>(0, size.QuadPart - static_cast<LONGLONG>(most));
		out.resize(static_cast<size_t>(size.QuadPart - from.QuadPart));
		DWORD got = 0;
		if (!SetFilePointerEx(f, from, nullptr, FILE_BEGIN) || !ReadFile(f, out.data(), static_cast<DWORD>(out.size()), &got, nullptr))
			got = 0;
		out.resize(got);
		if (from.QuadPart > 0) // (not half a line)
			out.erase(0, std::min(out.find('\n'), out.size()));
	}
	CloseHandle(f);
	return out;
}

std::wstring environment(const wchar_t *name)
{
	wchar_t text[512];
	const DWORD n = GetEnvironmentVariableW(name, text, 512);
	return n > 0 && n < 512 ? std::wstring(text, n) : std::wstring();
}

// Takes out what says who the player is
class Private
{
public:
	Private()
	{
		wchar_t *path = nullptr;
		if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Profile, 0, nullptr, &path)))
			add(path, "<home>");
		CoTaskMemFree(path);
		add(environment(L"USERPROFILE"), "<home>");
		wchar_t name[UNLEN_ + 1];
		DWORD size = UNLEN_;
		if (GetUserNameW(name, &size))
			add(name, "<player>");
		add(environment(L"USERNAME"), "<player>");
		size = UNLEN_;
		if (GetComputerNameW(name, &size))
			add(name, "<computer>");
	}

	std::string clean(std::string text) const
	{
		for (const auto &[what, with] : m_words)
			text = replace(text, what, with);
		static const std::regex mail(R"([A-Za-z0-9._%+-]+@[A-Za-z0-9-]+\.[A-Za-z0-9.-]+)"), address(R"(\b(\d{1,3}\.){3}\d{1,3}(:\d+)?\b)"),
			home(R"(([A-Za-z]:)?[\\/]+Users[\\/]+[^\\/\r\n"'|]+)", std::regex::icase);
		text = std::regex_replace(text, mail, "<mail>");
		text = std::regex_replace(text, address, "<address>");
		return std::regex_replace(text, home, "<home>");
	}

private:
	static constexpr DWORD UNLEN_ = 256;
	std::vector<std::pair<std::string, std::string>> m_words;

	void add(const std::wstring &what, const char *with)
	{
		if (what.size() < 3) // (would be found inside of all kinds of words)
			return;
		std::wstring slashes = what;
		std::replace(slashes.begin(), slashes.end(), L'\\', L'/');
		for (const std::wstring &w : { what, slashes })
			for (UINT page : { UINT(CP_UTF8), UINT(CP_ACP) })
				if (std::string s = FamUpdate::lower(narrow(w, page)); std::none_of(m_words.begin(), m_words.end(), [&](const auto &m) { return m.first == s; }))
					m_words.push_back({ s, with });
	}

	static bool isLetter(char c)
	{
		return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c & 0x80) != 0;
	}

	static std::string replace(const std::string &text, const std::string &what, const std::string &with)
	{
		const std::string low = FamUpdate::lower(text);
		std::string out;
		size_t from = 0;
		for (size_t at; (at = low.find(what, from)) != std::string::npos;)
		{
			const size_t end = at + what.size();
			const bool whole = (at == 0 || !isLetter(low[at - 1])) && (end >= low.size() || !isLetter(low[end]));
			out.append(text, from, at - from);
			out += whole ? with : text.substr(at, what.size());
			from = end;
		}
		return out.append(text, from, std::string::npos);
	}
};

//---- one file for it all -----------------------------------------------------------------------------------------------------

// A .zip whose files are kept as they are (they are small)
class Zip
{
public:
	void add(const std::string &name, const std::string &data)
	{
		if (data.empty())
			return;
		SYSTEMTIME t;
		GetLocalTime(&t);
		std::string head;
		for (uint16_t v : { uint16_t(20), uint16_t(0x0800), uint16_t(0), uint16_t((t.wHour << 11) | (t.wMinute << 5) | (t.wSecond / 2)),
				 uint16_t(((t.wYear - 1980) << 9) | (t.wMonth << 5) | t.wDay) })
			put(head, v, 2);
		put(head, sum(data), 4);
		put(head, static_cast<uint32_t>(data.size()), 4);
		put(head, static_cast<uint32_t>(data.size()), 4);
		put(head, static_cast<uint32_t>(name.size()), 2);
		put(head, 0, 2);
		put(m_end, 0x02014B50, 4);
		put(m_end, 20, 2);
		m_end += head;
		for (int size : { 2, 2, 2, 4 }) // remark, disk, kinds
			put(m_end, 0, size);
		put(m_end, static_cast<uint32_t>(m_files.size()), 4);
		m_end += name;
		put(m_files, 0x04034B50, 4);
		m_files += head + name + data;
		++m_count;
	}

	bool write(const std::wstring &path) const
	{
		std::string all = m_files + m_end;
		put(all, 0x06054B50, 4);
		put(all, 0, 4);
		put(all, m_count, 2);
		put(all, m_count, 2);
		put(all, static_cast<uint32_t>(m_end.size()), 4);
		put(all, static_cast<uint32_t>(m_files.size()), 4);
		put(all, 0, 2);
		HANDLE f = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
		if (f == INVALID_HANDLE_VALUE)
			return false;
		DWORD done = 0;
		const bool ok = WriteFile(f, all.data(), static_cast<DWORD>(all.size()), &done, nullptr) && done == all.size();
		CloseHandle(f);
		if (!ok)
			DeleteFileW(path.c_str());
		return ok;
	}

private:
	std::string m_files, m_end;
	uint32_t m_count = 0;

	static void put(std::string &to, uint32_t value, int bytes)
	{
		for (int i = 0; i < bytes; ++i)
			to += static_cast<char>((value >> (8 * i)) & 255);
	}

	static uint32_t sum(const std::string &data)
	{
		uint32_t c = 0xFFFFFFFFu;
		for (const char d : data)
		{
			c ^= static_cast<unsigned char>(d);
			for (int i = 0; i < 8; ++i)
				c = (c >> 1) ^ ((c & 1) != 0 ? 0xEDB88320u : 0u);
		}
		return ~c;
	}
};

//---- Windows' own help with crashes --------------------------------------------------------------------------------------------

// Only ever the one that belongs to Windows: the original game has an old, 32-bit dbghelp.dll of its own in its folder, and linking
// to it would keep this program from starting there at all.
struct Help
{
	HMODULE dll = LoadLibraryExW(L"dbghelp.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
	template <typename F> F *get(const char *name) const
	{
		return dll == nullptr ? nullptr : reinterpret_cast<F *>(reinterpret_cast<void *>(GetProcAddress(dll, name)));
	}
	decltype(&::MiniDumpWriteDump) write = get<decltype(::MiniDumpWriteDump)>("MiniDumpWriteDump");
	decltype(&::SymSetOptions) options = get<decltype(::SymSetOptions)>("SymSetOptions");
	decltype(&::SymInitializeW) begin = get<decltype(::SymInitializeW)>("SymInitializeW");
	decltype(&::SymCleanup) end = get<decltype(::SymCleanup)>("SymCleanup");
	decltype(&::StackWalk64) walk = get<decltype(::StackWalk64)>("StackWalk64");
	decltype(&::SymFunctionTableAccess64) table = get<decltype(::SymFunctionTableAccess64)>("SymFunctionTableAccess64");
	decltype(&::SymGetModuleBase64) base = get<decltype(::SymGetModuleBase64)>("SymGetModuleBase64");
};

const Help &help()
{
	static const Help h;
	return h;
}

//---- what to say -------------------------------------------------------------------------------------------------------------

struct Module
{
	uint64_t from = 0, size = 0;
	std::string name;
};

const char *meaning(DWORD code)
{
	switch (code)
	{
	case 0xC0000005: return "it used memory that is not there";
	case 0xC00000FD: return "it called itself too often (stack overflow)";
	case 0xC0000374: return "its memory was damaged (heap corruption)";
	case 0xC0000409: return "it was stopped by a safety check";
	case 0xC0000094: return "it divided by zero";
	case 0xC000001D: return "it met an instruction that this processor does not know";
	case 0xC0000006: return "a file could not be read";
	case 0xC0000017: return "there was not enough memory";
	case 0xC0000135: return "a file that it needs is missing (.dll)";
	case 0xC0000139: return "a file that it needs is of another version (.dll)";
	case 0xC0000142: return "a file that it needs did not start (.dll)";
	case 0xE06D7363: return "an error that nobody dealt with";
	case 0xE0FAD001: return "it found that it cannot go on";
	case 0xCFFFFFFF: return "it stood still and no longer answered, so Windows closed it (a freeze, not a crash)";
	case 1: return "it was ended from outside, or gave up without saying why";
	default: return "for a reason that has no name here";
	}
}

std::string place(const std::vector<Module> &modules, uint64_t address)
{
	for (const Module &m : modules)
		if (address >= m.from && address < m.from + m.size)
			return m.name + line("+0x%llx", static_cast<unsigned long long>(address - m.from));
	return line("0x%llx", static_cast<unsigned long long>(address));
}

std::vector<Module> modulesOf(HANDLE game)
{
	std::vector<Module> out;
	HMODULE all[1024];
	DWORD bytes = 0;
	if (!EnumProcessModulesEx(game, all, sizeof(all), &bytes, LIST_MODULES_ALL))
		return out;
	for (size_t i = 0; i < std::min<size_t>(bytes / sizeof(HMODULE), 1024); ++i)
	{
		MODULEINFO info = {};
		wchar_t name[MAX_PATH] = {};
		if (GetModuleInformation(game, all[i], &info, sizeof(info)) && GetModuleBaseNameW(game, all[i], name, MAX_PATH) > 0)
			out.push_back({ reinterpret_cast<uint64_t>(info.lpBaseOfDll), info.SizeOfImage, narrow(name) });
	}
	return out;
}

std::string registry(HKEY root, const std::wstring &key, const wchar_t *name)
{
	wchar_t text[256] = {};
	DWORD bytes = sizeof(text) - sizeof(wchar_t);
	return RegGetValueW(root, key.c_str(), name, RRF_RT_REG_SZ, nullptr, text, &bytes) == ERROR_SUCCESS ? narrow(text) : std::string();
}

std::string computer()
{
	std::string out = "\nCOMPUTER\n";
	OSVERSIONINFOW v = {};
	v.dwOSVersionInfoSize = sizeof(v);
	using GetVersion = LONG(WINAPI *)(OSVERSIONINFOW *);
	if (HMODULE nt = GetModuleHandleW(L"ntdll.dll"))
		if (const auto get = reinterpret_cast<GetVersion>(reinterpret_cast<void *>(GetProcAddress(nt, "RtlGetVersion"))))
			get(&v);
	out += line("  Windows    %lu.%lu.%lu\n", v.dwMajorVersion, v.dwMinorVersion, v.dwBuildNumber);
	SYSTEM_INFO system = {};
	GetNativeSystemInfo(&system);
	out += "  processor  " + registry(HKEY_LOCAL_MACHINE, L"HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0", L"ProcessorNameString")
		+ line(" (%lu threads)\n", system.dwNumberOfProcessors);
	MEMORYSTATUSEX m = {};
	m.dwLength = sizeof(m);
	if (GlobalMemoryStatusEx(&m))
		out += line("  memory     %.1f GB, %.1f GB free\n", static_cast<double>(m.ullTotalPhys) / 1e9, static_cast<double>(m.ullAvailPhys) / 1e9);
	for (int i = 0; i < 8; ++i)
	{
		wchar_t number[8];
		swprintf_s(number, L"%04d", i);
		const std::wstring key = std::wstring(L"SYSTEM\\CurrentControlSet\\Control\\Class\\{4d36e968-e325-11ce-bfc1-08002be10318}\\") + number;
		if (const std::string name = registry(HKEY_LOCAL_MACHINE, key, L"DriverDesc"); !name.empty())
			out += "  graphics   " + name + ", driver " + registry(HKEY_LOCAL_MACHINE, key, L"DriverVersion") + "\n";
	}
	out += line("  screen     %d x %d\n", GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN));
	return out;
}

std::string stackOf(HANDLE game, DWORD thread, CONTEXT context, const std::vector<Module> &modules)
{
	std::string out;
	const Help &w = help();
	if (w.options == nullptr || w.begin == nullptr || w.end == nullptr || w.walk == nullptr || w.table == nullptr || w.base == nullptr)
		return out;
	HANDLE h = OpenThread(THREAD_GET_CONTEXT | THREAD_QUERY_INFORMATION | THREAD_SUSPEND_RESUME, FALSE, thread);
	w.options(SYMOPT_FAIL_CRITICAL_ERRORS | SYMOPT_NO_PROMPTS | SYMOPT_DEFERRED_LOADS | SYMOPT_IGNORE_NT_SYMPATH);
	w.begin(game, L"C:\\", TRUE); // (nothing is there to find, and nothing is fetched)
#if defined(_M_X64)
	STACKFRAME64 f = {};
	f.AddrPC.Offset = context.Rip;
	f.AddrFrame.Offset = context.Rbp;
	f.AddrStack.Offset = context.Rsp;
	f.AddrPC.Mode = f.AddrFrame.Mode = f.AddrStack.Mode = AddrModeFlat;
	for (int i = 0; i < 64 && w.walk(IMAGE_FILE_MACHINE_AMD64, game, h, &f, &context, nullptr, w.table, w.base, nullptr)
			 && f.AddrPC.Offset != 0; ++i)
		out += "  " + place(modules, f.AddrPC.Offset) + "\n";
#endif
	w.end(game);
	if (h != nullptr)
		CloseHandle(h);
	return out;
}

struct Facts
{
	DWORD code = 0;
	std::string reason, where, text, dump;
};

std::string temporary(const std::wstring &folder, const std::function<void(HANDLE)> &fill)
{
	const std::wstring path = folder + L"\\" + std::to_wstring(GetCurrentProcessId()) + L".part";
	std::string out;
	HANDLE f = CreateFileW(path.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_TEMPORARY | FILE_FLAG_DELETE_ON_CLOSE, nullptr);
	if (f == INVALID_HANDLE_VALUE)
		return out;
	fill(f);
	LARGE_INTEGER size = {}, start = {};
	if (GetFileSizeEx(f, &size) && size.QuadPart > 0 && size.QuadPart < (20 << 20) && SetFilePointerEx(f, start, nullptr, FILE_BEGIN))
	{
		out.resize(static_cast<size_t>(size.QuadPart));
		DWORD got = 0;
		if (!ReadFile(f, out.data(), static_cast<DWORD>(out.size()), &got, nullptr))
			got = 0;
		out.resize(got);
	}
	CloseHandle(f);
	return out;
}

Facts lookAt(HANDLE game, DWORD process, DWORD thread, uint64_t error, uint64_t noteAt, const std::wstring &folder)
{
	Facts out;
	auto read = [&](uint64_t from, void *to, size_t bytes) {
		SIZE_T got = 0;
		return from != 0 && ReadProcessMemory(game, reinterpret_cast<const void *>(from), to, bytes, &got) && got == bytes;
	};
	const std::vector<Module> modules = modulesOf(game);
	EXCEPTION_POINTERS both = {};
	EXCEPTION_RECORD record = {};
	const auto context = std::make_unique<CONTEXT>();
	const bool known = read(error, &both, sizeof(both)) && read(reinterpret_cast<uint64_t>(both.ExceptionRecord), &record, sizeof(record))
		&& read(reinterpret_cast<uint64_t>(both.ContextRecord), context.get(), sizeof(CONTEXT));
	const auto note = std::make_unique<CrashNote>();
	const bool noted = read(noteAt, note.get(), sizeof(CrashNote)) && note->magic == CrashNote::kMagic && note->size == sizeof(CrashNote);

	if (known)
	{
		out.code = record.ExceptionCode;
		out.where = place(modules, reinterpret_cast<uint64_t>(record.ExceptionAddress));
	}
	if (noted)
	{
		note->reason[sizeof(note->reason) - 1] = '\0';
		out.reason = note->reason;
	}
	if (known && record.ExceptionCode == 0xC0000005 && record.NumberParameters >= 2)
		out.text += line("  %s address 0x%llx\n", record.ExceptionInformation[0] == 0 ? "reading" : record.ExceptionInformation[0] == 1 ? "writing" : "running",
			static_cast<unsigned long long>(record.ExceptionInformation[1]));
	if (noted)
	{
		out.text += "\nGAME\n";
		for (CrashNote::Fact &f : note->facts)
		{
			f.name[sizeof(f.name) - 1] = f.value[sizeof(f.value) - 1] = '\0';
			if (f.name[0] != '\0')
				out.text += line("  %-14s %s\n", f.name, f.value);
		}
	}
	FILETIME begun, ended, kernel, user, now;
	GetSystemTimeAsFileTime(&now);
	if (GetProcessTimes(game, &begun, &ended, &kernel, &user))
		out.text += line("  %-14s %.1f minutes\n", "running for", static_cast<double>(((uint64_t(now.dwHighDateTime) << 32) | now.dwLowDateTime)
			- ((uint64_t(begun.dwHighDateTime) << 32) | begun.dwLowDateTime)) / 6e8);
	PROCESS_MEMORY_COUNTERS memory = {};
	if (GetProcessMemoryInfo(game, &memory, sizeof(memory)))
		out.text += line("  %-14s %.2f GB, at most %.2f GB\n", "memory used", static_cast<double>(memory.PagefileUsage) / 1e9, static_cast<double>(memory.PeakPagefileUsage) / 1e9);

	if (known)
		out.text += "\nWHERE IT WAS\n" + stackOf(game, thread, *context, modules);
	if (noted && note->thrown > 0)
	{
		out.text += line("\nLAST ERRORS THROWN (%u in all, the newest first)\n", note->thrown);
		for (uint32_t i = 0; i < std::min<uint32_t>(note->thrown, CrashNote::kThrows); ++i)
		{
			const CrashNote::Throw &t = note->throws[(note->thrown - 1 - i) % CrashNote::kThrows];
			out.text += line("  %.1f s before\n", static_cast<double>(GetTickCount64() - t.tick) / 1000.0);
			for (uint32_t k = 0; k < std::min<uint32_t>(t.count, CrashNote::kFrames); ++k)
				out.text += "    " + place(modules, t.frames[k]) + "\n";
		}
	}
	out.text += "\nPARTS OF THE PROGRAM\n";
	for (const Module &m : modules)
		out.text += line("  %016llx %9llu  ", static_cast<unsigned long long>(m.from), static_cast<unsigned long long>(m.size)) + m.name + "\n";

	// (of the memory, only what is needed to say where every thread was)
	if (help().write != nullptr)
		out.dump = temporary(folder, [&](HANDLE file) {
		MINIDUMP_EXCEPTION_INFORMATION e = {};
		e.ThreadId = thread;
		e.ExceptionPointers = reinterpret_cast<EXCEPTION_POINTERS *>(error);
		e.ClientPointers = TRUE;
		help().write(game, process, file, static_cast<MINIDUMP_TYPE>(MiniDumpNormal | MiniDumpFilterMemory | MiniDumpFilterModulePaths),
			known ? &e : nullptr, nullptr, nullptr);
	});
	return out;
}

//---- the report --------------------------------------------------------------------------------------------------------------

std::wstring localFolder(const wchar_t *name)
{
	wchar_t *local = nullptr;
	std::wstring p;
	if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &local)))
	{
		p = std::wstring(local) + L"\\FireAndManoeuvre";
		CreateDirectoryW(p.c_str(), nullptr);
		p += std::wstring(L"\\") + name;
		CreateDirectoryW(p.c_str(), nullptr);
	}
	CoTaskMemFree(local);
	return p;
}

void keepNewest(const std::wstring &folder)
{
	std::vector<std::wstring> found; // (their names begin with the date)
	WIN32_FIND_DATAW d;
	HANDLE h = FindFirstFileW((folder + L"\\FireAndManoeuvre-report-*.zip").c_str(), &d);
	if (h == INVALID_HANDLE_VALUE)
		return;
	do
		found.push_back(d.cFileName);
	while (FindNextFileW(h, &d));
	FindClose(h);
	std::sort(found.begin(), found.end());
	for (size_t i = 0; i + kKeep < found.size(); ++i)
		DeleteFileW((folder + L"\\" + found[i]).c_str());
}

std::string versionIn(const std::wstring &folder)
{
	FamUpdate::List list;
	std::string why;
	return FamUpdate::readList(fileEnd(folder + L"\\FireAndManoeuvre-files.txt", 1u << 20), list, why) ? list.version : "not known";
}

std::string webWord(const std::string &text)
{
	std::string out;
	for (const char c : text)
		if ((c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '-' || c == '_' || c == '.')
			out += c;
		else
			out += line("%%%02X", static_cast<unsigned char>(c));
	return out;
}

struct Shown
{
	std::wstring zip, page, text;
};

HRESULT CALLBACK onChoice(HWND w, UINT what, WPARAM which, LPARAM, LONG_PTR data)
{
	const Shown &s = *reinterpret_cast<const Shown *>(data);
	if (what == TDN_CREATED)
	{
		SetForegroundWindow(w);
		return S_OK;
	}
	if (what != TDN_BUTTON_CLICKED || which < 100)
		return S_OK;
	if (which == 100 || which == 101)
	{
		if (which == 100)
			ShellExecuteW(w, L"open", s.page.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
		if (PIDLIST_ABSOLUTE item = ILCreateFromPathW(s.zip.c_str()))
		{
			SHOpenFolderAndSelectItems(item, 0, nullptr, 0);
			ILFree(item);
		}
	}
	else
		ShellExecuteW(w, L"open", L"notepad.exe", (L"\"" + s.text + L"\"").c_str(), nullptr, SW_SHOWNORMAL);
	return S_FALSE; // (the window stays)
}

int finish(Facts facts, const std::wstring &game, const std::wstring &folder, bool quiet)
{
	const Private hide;
	SYSTEMTIME t;
	GetLocalTime(&t);
	const std::string version = versionIn(game);
	std::string text = "FIRE & MANOEUVRE: WHAT HAPPENED\n\nNames of people, computers and folders are left out. Nothing of this was sent by itself.\n\n";
	text += line("  when       %04d-%02d-%02d %02d:%02d:%02d\n", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
	text += "  version    " + version + "\n";
	text += line("  the game stopped: %s (0x%08lX)\n", meaning(facts.code), facts.code);
	if (!facts.reason.empty())
		text += "  it said: " + facts.reason + "\n";
	if (!facts.where.empty())
		text += "  at " + facts.where + "\n";
	text = hide.clean(text + facts.text) + computer();

	Zip zip;
	zip.add("report.txt", text);
	zip.add("crash.dmp", facts.dump);
	const std::wstring logs = localFolder(L"Logs");
	for (const wchar_t *name : kLogs)
		zip.add("logs/" + narrow(name), hide.clean(fileEnd(logs + L"\\" + name, kMostOfLog)));
	wchar_t name[80];
	swprintf_s(name, L"\\FireAndManoeuvre-report-%04d%02d%02d-%02d%02d%02d", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
	Shown shown;
	shown.zip = folder + name + L".zip";
	shown.text = folder + L"\\last report.txt";
	const bool saved = zip.write(shown.zip);
	if (HANDLE f = CreateFileW(shown.text.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr); f != INVALID_HANDLE_VALUE)
	{
		DWORD done = 0;
		WriteFile(f, text.data(), static_cast<DWORD>(text.size()), &done, nullptr);
		CloseHandle(f);
	}
	keepNewest(folder);
	if (quiet)
	{
		std::printf("%s\n", saved ? narrow(shown.zip).c_str() : "the report could not be saved");
		std::fflush(stdout);
		return saved ? 0 : 1;
	}

	std::string body = "**What were you doing when it happened?**\n\n\n\n**The report**\n(please drag the .zip file from the folder that opened to here)\n\n";
	body += "Version " + version + line(", 0x%08lX", facts.code) + (facts.where.empty() ? "" : ", " + facts.where) + "\n";
	shown.page = std::wstring(kPage) + L"?title=" + wide(webWord("The game stopped (version " + version + (facts.where.empty() ? "" : ", " + hide.clean(facts.where)) + ")"))
		+ L"&body=" + wide(webWord(hide.clean(body)));

	std::wstring message;
	if (!facts.reason.empty())
		message = L"It said: " + wide(hide.clean(facts.reason)) + L"\n\n";
	message += saved ? L"A report was saved on this computer. It has not been sent to anybody. If you send it in, we can find out what went wrong.\n\n"
					   L"It says what the game was doing and what kind of computer this is. Your name and your files are not in it."
					 : L"A report could not be saved. Is the disk full?";
	const TASKDIALOG_BUTTON choices[] = {
		{ 100, L"Send the report in\nOpens a page on GitHub, and the folder with the report. Drag the file onto the page. Anybody can see that page, "
			   L"and it needs a free account." },
		{ 101, L"Only show me the file\nTo send it to somebody in another way" },
		{ 102, L"Show me what is in it" },
	};
	TASKDIALOGCONFIG c = {};
	c.cbSize = sizeof(c);
	c.hInstance = GetModuleHandleW(nullptr);
	c.dwFlags = TDF_USE_COMMAND_LINKS | TDF_ALLOW_DIALOG_CANCELLATION | TDF_SIZE_TO_CONTENT;
	c.dwCommonButtons = TDCBF_CLOSE_BUTTON;
	c.pszWindowTitle = kTitle;
	c.pszMainIcon = MAKEINTRESOURCEW(IDI_UPDATER);
	c.pszMainInstruction = L"The game has stopped";
	c.pszContent = message.c_str();
	c.cButtons = saved ? static_cast<UINT>(std::size(choices)) : 0;
	c.pButtons = choices;
	c.nDefaultButton = IDCLOSE;
	c.pfCallback = onChoice;
	c.lpCallbackData = reinterpret_cast<LONG_PTR>(&shown);
	const HRESULT com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
	if (FAILED(TaskDialogIndirect(&c, nullptr, nullptr, nullptr)))
		MessageBoxW(nullptr, (L"The game has stopped.\n\n" + message + L"\n\n" + shown.zip).c_str(), kTitle, MB_OK | MB_ICONERROR);
	if (SUCCEEDED(com))
		CoUninitialize();
	return saved ? 0 : 1;
}

} // namespace

namespace FamReport
{

int crashed(const std::vector<std::wstring> &words, const std::wstring &folder, bool quiet)
{
	if (words.size() < 5)
		return 1;
	const DWORD process = std::wcstoul(words[0].c_str(), nullptr, 10), thread = std::wcstoul(words[1].c_str(), nullptr, 10);
	HANDLE game = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ | PROCESS_DUP_HANDLE | SYNCHRONIZE, FALSE, process);
	HANDLE seen = OpenEventW(EVENT_MODIFY_STATE, FALSE, words[4].c_str());
	const std::wstring to = localFolder(L"Crash reports");
	Facts facts;
	if (game != nullptr)
		facts = lookAt(game, process, thread, std::wcstoull(words[2].c_str(), nullptr, 10), std::wcstoull(words[3].c_str(), nullptr, 10), to);
	if (seen != nullptr)
	{
		SetEvent(seen); // (now the game goes away, and with it a window that may cover the whole screen)
		CloseHandle(seen);
	}
	if (game != nullptr)
	{
		WaitForSingleObject(game, 5000);
		CloseHandle(game);
	}
	return finish(std::move(facts), folder, to, quiet);
}

bool endedBadly(HANDLE game, DWORD &code)
{
	WaitForSingleObject(game, INFINITE);
	code = 0;
	return GetExitCodeProcess(game, &code) && code != 0 && code != kCrashReported;
}

int afterwards(DWORD code, const std::wstring &folder, bool quiet)
{
	Facts facts;
	facts.code = code;
	return finish(std::move(facts), folder, localFolder(L"Crash reports"), quiet);
}

} // namespace FamReport
