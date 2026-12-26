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

// GeneralsX @feature Jarrod Strachan 24/12/2026 The program that Windows players start: it brings the game up to date, then
// starts it. It gets a list of files with their SHA-256 checksums from the latest release over HTTPS, fetches only those that
// differ from what is there, checks every one, and swaps them all or none. Without a connection the game just starts.
//
// Options (everything else is passed on to the game):
//   --source <address>  where to get the list and files from (https, or http on this computer for tests)
//   --folder <path>     the game's folder, if not this program's own
//   --no-start          only bring up to date; the exit code says what happened (see Result)
//   --quiet             never show a window
//   --crash <...>       used by a game that has just crashed (see Report.h)
//
// It stays while the game runs, asleep, and looks at how that ended: if it was badly, there is a report to hand on.

#ifndef UNICODE
#define UNICODE
#endif
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <bcrypt.h>
#include <shellapi.h>
#include <shlobj.h>
#include <winhttp.h>

#include <atomic>
#include <cstdio>
#include <functional>
#include <map>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "Report.h"
#include "UpdateList.h"
#include "resource.h"

using FamUpdate::File;
using FamUpdate::List;

namespace
{

const wchar_t *const kSource = L"https://github.com/jarrodstrachan96/FireAndManoeuvre/releases/";
const char *const kListName = "FireAndManoeuvre-files.txt"; // beside the game: what was installed last
const wchar_t *const kGame = L"FireAndManoeuvreZH.exe";
const wchar_t *const kTitle = L"Fire & Manoeuvre";

enum Result { UpToDate = 0, Failed = 1, Skipped = 2, NotAGameFolder = 3, GameIsRunning = 4, Updated = 10 };
enum Phase { Looking, Fetching, Swapping, Over };

struct Options
{
	std::wstring source = kSource, folder;
	std::vector<std::wstring> forGame, crash;
	bool start = true, quiet = false, installOnly = false;
};

Options g_options;
std::atomic<int> g_phase{ Looking };
std::atomic<bool> g_stop{ false }, g_answered{ false };
std::atomic<uint64_t> g_done{ 0 }, g_total{ 0 };
std::atomic<int> g_result{ Failed };
std::mutex g_textLock;
std::wstring g_text = L"Looking for a new version", g_why;
FILE *g_log = nullptr;
HWND g_window = nullptr;

//---- text and files ----------------------------------------------------------------------------------------------------------

std::wstring wide(std::string_view text)
{
	if (text.empty())
		return {};
	std::wstring out(static_cast<size_t>(MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0)), L'\0');
	MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), out.data(), static_cast<int>(out.size()));
	return out;
}

std::string narrow(std::wstring_view text)
{
	if (text.empty())
		return {};
	std::string out(static_cast<size_t>(WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0, nullptr, nullptr)), '\0');
	WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), out.data(), static_cast<int>(out.size()), nullptr, nullptr);
	return out;
}

void note(const std::string &line)
{
	static std::mutex lock;
	const std::lock_guard<std::mutex> hold(lock);
	SYSTEMTIME t;
	GetLocalTime(&t);
	if (g_log != nullptr)
	{
		std::fprintf(g_log, "%04d-%02d-%02d %02d:%02d:%02d  %s\n", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond, line.c_str());
		std::fflush(g_log);
	}
	if (g_options.quiet)
	{
		std::printf("%s\n", line.c_str());
		std::fflush(stdout);
	}
}

std::string windowsError(const char *what, DWORD code = GetLastError())
{
	return std::string(what) + " (Windows error " + std::to_string(code) + ")";
}

std::wstring at(std::string_view path) // a file of a list, in the game's folder
{
	std::wstring p = wide(path);
	std::replace(p.begin(), p.end(), L'/', L'\\');
	return g_options.folder + L"\\" + p;
}

std::wstring work(const std::wstring &name)
{
	return g_options.folder + L"\\FamUpdate" + (name.empty() ? L"" : L"\\" + name);
}

bool exists(const std::wstring &path)
{
	const DWORD a = GetFileAttributesW(path.c_str());
	return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY) == 0;
}

// (never through a link: a folder that points somewhere else would lead out of the game's folder)
bool makeFolders(const std::wstring &path)
{
	for (size_t i = g_options.folder.size() + 1; (i = path.find(L'\\', i)) != std::wstring::npos; ++i)
	{
		const std::wstring part = path.substr(0, i);
		CreateDirectoryW(part.c_str(), nullptr);
		const DWORD a = GetFileAttributesW(part.c_str());
		if (a == INVALID_FILE_ATTRIBUTES || (a & FILE_ATTRIBUTE_DIRECTORY) == 0 || (a & FILE_ATTRIBUTE_REPARSE_POINT) != 0)
			return false;
	}
	return true;
}

bool readFile(const std::wstring &path, std::string &out, size_t most = 4u << 20)
{
	out.clear();
	HANDLE f = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
	if (f == INVALID_HANDLE_VALUE)
		return false;
	char part[16384];
	DWORD got = 0;
	bool ok = true;
	while ((ok = ReadFile(f, part, sizeof(part), &got, nullptr) != FALSE) && got > 0 && out.size() <= most)
		out.append(part, got);
	CloseHandle(f);
	return ok && out.size() <= most;
}

// Written beside it first, so that there is never half a file
bool writeFile(const std::wstring &path, const std::string &text)
{
	const std::wstring beside = path + L".new";
	HANDLE f = CreateFileW(beside.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
	if (f == INVALID_HANDLE_VALUE)
		return false;
	DWORD put = 0, code = 0;
	if (!WriteFile(f, text.data(), static_cast<DWORD>(text.size()), &put, nullptr) || put != text.size() || !FlushFileBuffers(f))
		code = std::max<DWORD>(GetLastError(), 1);
	CloseHandle(f);
	if (code == 0 && !MoveFileExW(beside.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
		code = std::max<DWORD>(GetLastError(), 1);
	if (code != 0)
	{
		DeleteFileW(beside.c_str());
		SetLastError(code);
	}
	return code == 0;
}

class Sha256
{
public:
	Sha256()
	{
		m_ok = BCryptOpenAlgorithmProvider(&m_kind, BCRYPT_SHA256_ALGORITHM, nullptr, 0) >= 0
			&& BCryptCreateHash(m_kind, &m_hash, nullptr, 0, nullptr, 0, 0) >= 0;
	}
	~Sha256()
	{
		if (m_hash != nullptr)
			BCryptDestroyHash(m_hash);
		if (m_kind != nullptr)
			BCryptCloseAlgorithmProvider(m_kind, 0);
	}
	Sha256(const Sha256 &) = delete;
	Sha256 &operator=(const Sha256 &) = delete;

	void add(const void *data, size_t bytes)
	{
		m_ok = m_ok && BCryptHashData(m_hash, static_cast<PUCHAR>(const_cast<void *>(data)), static_cast<ULONG>(bytes), 0) >= 0;
	}
	std::string finish() // empty if anything went wrong
	{
		unsigned char sum[32];
		if (!m_ok || BCryptFinishHash(m_hash, sum, sizeof(sum), 0) < 0)
			return {};
		std::string out;
		for (unsigned char b : sum)
		{
			out += "0123456789abcdef"[b >> 4];
			out += "0123456789abcdef"[b & 15];
		}
		return out;
	}

private:
	BCRYPT_ALG_HANDLE m_kind = nullptr;
	BCRYPT_HASH_HANDLE m_hash = nullptr;
	bool m_ok = false;
};

std::string hashOf(const std::wstring &path)
{
	HANDLE f = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
	if (f == INVALID_HANDLE_VALUE)
		return {};
	Sha256 sum;
	std::vector<char> part(1u << 20);
	DWORD got = 0;
	bool ok = true;
	while ((ok = ReadFile(f, part.data(), static_cast<DWORD>(part.size()), &got, nullptr) != FALSE) && got > 0)
		sum.add(part.data(), got);
	CloseHandle(f);
	return ok ? sum.finish() : std::string();
}

// Checksums of files that have not changed since they were last read
class Known
{
public:
	void load()
	{
		std::string text;
		if (!readFile(work(L"known.txt"), text))
			return;
		size_t from = 0;
		while (from < text.size())
		{
			size_t to = text.find('\n', from);
			if (to == std::string::npos)
				to = text.size();
			const std::string line = text.substr(from, to - from);
			from = to + 1;
			const size_t a = line.find('|'), b = a == std::string::npos ? a : line.find('|', a + 1);
			if (b != std::string::npos && FamUpdate::isHash(std::string_view(line).substr(a + 1, b - a - 1)))
				m_known[line.substr(b + 1)] = { line.substr(0, a), line.substr(a + 1, b - a - 1) };
		}
	}
	void save() const
	{
		std::string text;
		for (const auto &[path, k] : m_known)
			text += k.stamp + "|" + k.hash + "|" + path + "\n";
		writeFile(work(L"known.txt"), text);
	}
	std::string hash(const std::string &path)
	{
		WIN32_FILE_ATTRIBUTE_DATA d;
		if (!GetFileAttributesExW(at(path).c_str(), GetFileExInfoStandard, &d))
			return {};
		const std::string stamp = std::to_string((uint64_t(d.nFileSizeHigh) << 32) | d.nFileSizeLow) + "."
			+ std::to_string((uint64_t(d.ftLastWriteTime.dwHighDateTime) << 32) | d.ftLastWriteTime.dwLowDateTime);
		const std::string name = FamUpdate::lower(path);
		const auto i = m_known.find(name);
		if (i != m_known.end() && i->second.stamp == stamp)
			return i->second.hash;
		const std::string h = hashOf(at(path));
		if (!h.empty())
			m_known[name] = { stamp, h };
		return h;
	}

private:
	struct Entry { std::string stamp, hash; };
	std::map<std::string, Entry> m_known;
};

//---- the web -----------------------------------------------------------------------------------------------------------------

class Web
{
public:
	bool open()
	{
		m_session = WinHttpOpen(L"FireAndManoeuvre-Updater", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
		if (m_session == nullptr) // (Windows before 8.1)
			m_session = WinHttpOpen(L"FireAndManoeuvre-Updater", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
		return m_session != nullptr && WinHttpSetTimeouts(m_session, 5000, 5000, 10000, 20000);
	}
	~Web()
	{
		if (m_session != nullptr)
			WinHttpCloseHandle(m_session);
	}

	bool get(const std::wstring &address, uint64_t most, const std::function<bool(const char *, size_t)> &take, std::string &why) const
	{
		URL_COMPONENTS u = {};
		wchar_t host[256] = {}, path[2048] = {};
		u.dwStructSize = sizeof(u);
		u.lpszHostName = host;
		u.dwHostNameLength = 255;
		u.lpszUrlPath = path;
		u.dwUrlPathLength = 2047;
		if (!WinHttpCrackUrl(address.c_str(), 0, 0, &u))
		{
			why = windowsError("a bad address");
			return false;
		}
		const bool safe = u.nScheme == INTERNET_SCHEME_HTTPS;
		if (!safe && wcscmp(host, L"127.0.0.1") != 0 && wcscmp(host, L"localhost") != 0)
		{
			why = "only safe (https) addresses are used";
			return false;
		}
		HINTERNET server = WinHttpConnect(m_session, host, u.nPort, 0);
		HINTERNET ask = server == nullptr ? nullptr
			: WinHttpOpenRequest(server, L"GET", path, nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, safe ? WINHTTP_FLAG_SECURE : 0);
		bool ok = false;
		DWORD status = 0, size = sizeof(status);
		if (ask == nullptr || !WinHttpSendRequest(ask, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) || !WinHttpReceiveResponse(ask, nullptr))
			why = windowsError("no answer");
		else if (!WinHttpQueryHeaders(ask, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &status, &size, WINHTTP_NO_HEADER_INDEX)
			|| status != 200)
			why = "the server answered " + std::to_string(status);
		else
		{
			std::vector<char> part(65536);
			uint64_t all = 0;
			DWORD got = 0;
			ok = true;
			while (ok)
			{
				if (g_stop.load())
					ok = false, why = "stopped";
				else if (!WinHttpReadData(ask, part.data(), static_cast<DWORD>(part.size()), &got))
					ok = false, why = windowsError("the connection broke off");
				else if (got == 0)
					break;
				else if ((all += got) > most)
					ok = false, why = "more than expected was sent";
				else if (!take(part.data(), got))
					ok = false, why = windowsError("cannot write");
			}
		}
		if (ask != nullptr)
			WinHttpCloseHandle(ask);
		if (server != nullptr)
			WinHttpCloseHandle(server);
		return ok;
	}

private:
	HINTERNET m_session = nullptr;
};

//---- swapping files ----------------------------------------------------------------------------------------------------------

// Before anything is moved, a journal says what is about to be, so that a swap that was broken off (a power cut) can be undone:
//   old-<number>
//   had|new <path>
struct Swap
{
	std::wstring keep; // folder below FamUpdate for the files that were there
	std::vector<std::pair<bool, std::string>> files; // was there one before?; path

	std::wstring kept(size_t i) const { return work(keep + L"\\" + std::to_wstring(i)); }

	bool write() const
	{
		std::string text = narrow(keep) + "\n";
		for (const auto &[had, path] : files)
			text += (had ? "had " : "new ") + path + "\n";
		return writeFile(work(L"swap.txt"), text);
	}

	bool read()
	{
		std::string text;
		if (!readFile(work(L"swap.txt"), text))
			return false;
		files.clear();
		keep.clear();
		size_t from = 0;
		while (from < text.size())
		{
			const size_t to = std::min(text.find('\n', from), text.size());
			const std::string line = text.substr(from, to - from);
			from = to + 1;
			if (keep.empty())
			{
				if (line.rfind("old-", 0) != 0 || !FamUpdate::isPlainWord(line))
					return false;
				keep = wide(line);
			}
			else if (line.size() > 4 && FamUpdate::isAllowedPath(std::string_view(line).substr(4)))
				files.push_back({ line.rfind("had ", 0) == 0, line.substr(4) });
			else
				return false;
		}
		return !keep.empty();
	}

	// Without the journal the new files count. Something else may be looking at it just then (a virus scanner).
	static bool close()
	{
		const std::wstring journal = work(L"swap.txt");
		for (int go = 0; go < 20; ++go)
		{
			if (DeleteFileW(journal.c_str()) || !exists(journal) || MoveFileExW(journal.c_str(), work(L"swap.done").c_str(), MOVEFILE_REPLACE_EXISTING))
				return true;
			Sleep(250);
		}
		return false;
	}

	// Puts everything back as it was
	bool undo() const
	{
		bool ok = true;
		for (size_t i = files.size(); i-- > 0;)
		{
			const std::wstring to = at(files[i].second);
			if (files[i].first)
			{
				if (exists(kept(i)) && !MoveFileExW(kept(i).c_str(), to.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
					ok = false, note(windowsError(("cannot put back " + files[i].second).c_str()));
			}
			else if (exists(to) && !DeleteFileW(to.c_str()))
				ok = false, note(windowsError(("cannot take away " + files[i].second).c_str()));
		}
		return ok && close();
	}
};

void removeFilesIn(const std::wstring &folder)
{
	WIN32_FIND_DATAW d;
	HANDLE h = FindFirstFileW((folder + L"\\*").c_str(), &d);
	if (h == INVALID_HANDLE_VALUE)
		return;
	do
	{
		if ((d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0)
			DeleteFileW((folder + L"\\" + d.cFileName).c_str());
	} while (FindNextFileW(h, &d));
	FindClose(h);
	RemoveDirectoryW(folder.c_str());
}

// Files that earlier updates replaced. (This program itself can only go once it no longer runs, so at the next start.)
void removeLeftovers()
{
	DeleteFileW(work(L"swap.done").c_str());
	std::vector<std::wstring> found;
	WIN32_FIND_DATAW d;
	HANDLE h = FindFirstFileW(work(L"old-*").c_str(), &d);
	if (h == INVALID_HANDLE_VALUE)
		return;
	do
		if ((d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0 && (d.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) == 0)
			found.push_back(work(d.cFileName));
	while (FindNextFileW(h, &d));
	FindClose(h);
	for (const std::wstring &f : found)
		removeFilesIn(f);
}

//---- the update --------------------------------------------------------------------------------------------------------------

void say(const std::wstring &text)
{
	const std::lock_guard<std::mutex> hold(g_textLock);
	g_text = text;
}

int failed(const std::string &why)
{
	note("Not updated: " + why);
	const std::lock_guard<std::mutex> hold(g_textLock);
	g_why = wide(why);
	return Failed;
}

bool isInUse(const std::wstring &program)
{
	if (!exists(program))
		return false;
	HANDLE f = CreateFileW(program.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
	if (f != INVALID_HANDLE_VALUE)
	{
		CloseHandle(f);
		return false;
	}
	return GetLastError() == ERROR_SHARING_VIOLATION;
}

std::wstring quoted(const std::wstring &a)
{
	if (!a.empty() && a.find_first_of(L" \t\"") == std::wstring::npos)
		return a;
	std::wstring out = L"\"";
	size_t back = 0;
	for (wchar_t c : a)
	{
		if (c == L'\\')
			++back;
		else
		{
			out.append(c == L'"' ? back * 2 + 1 : back, L'\\');
			back = 0;
			out += c;
		}
	}
	out.append(back * 2, L'\\');
	return out + L"\"";
}

// A copy that is on the disk, not only on its way there: after a power cut it would be taken for good
bool copyWhole(const std::wstring &from, const std::wstring &to)
{
	if (!CopyFileW(from.c_str(), to.c_str(), FALSE))
		return false;
	HANDLE f = CreateFileW(to.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
	if (f == INVALID_HANDLE_VALUE)
		return false;
	const bool ok = FlushFileBuffers(f) != FALSE;
	const DWORD code = GetLastError();
	CloseHandle(f);
	SetLastError(code);
	return ok;
}

// Asks Windows for the right to write here (a game below "Program Files"), and does the update with that
int updateWithMoreRights()
{
	int expected = Looking;
	if (!g_phase.compare_exchange_strong(expected, Swapping)) // (from here on it is up to the other one)
		return Skipped;
	say(L"Windows asks whether the game may be changed");
	wchar_t self[MAX_PATH] = {};
	GetModuleFileNameW(nullptr, self, MAX_PATH);
	const std::wstring args = L"--install-only --folder " + quoted(g_options.folder) + L" --source " + quoted(g_options.source);
	SHELLEXECUTEINFOW x = {};
	x.cbSize = sizeof(x);
	x.fMask = SEE_MASK_NOCLOSEPROCESS;
	x.lpVerb = L"runas";
	x.lpFile = self;
	x.lpParameters = args.c_str();
	x.nShow = SW_SHOWNORMAL;
	if (!ShellExecuteExW(&x) || x.hProcess == nullptr)
		return failed(windowsError("the game's folder may not be written to"));
	WaitForSingleObject(x.hProcess, INFINITE);
	DWORD code = Failed;
	GetExitCodeProcess(x.hProcess, &code);
	CloseHandle(x.hProcess);
	return code == NotAGameFolder ? failed("the game's folder cannot be reached with more rights") : static_cast<int>(code);
}

bool fetchFile(const Web &web, const File &f, std::string &why)
{
	const std::wstring there = work(L"new\\" + wide(f.hash)), part = there + L".part";
	if (hashOf(there) == f.hash)
	{
		g_done += f.size;
		return true;
	}
	const std::wstring address = g_options.source + L"download/" + wide(f.release) + L"/" + wide(f.hash);
	for (int go = 0; go < 3 && !g_stop.load(); ++go)
	{
		if (go > 0)
			Sleep(1000);
		HANDLE out = CreateFileW(part.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
		if (out == INVALID_HANDLE_VALUE)
		{
			why = windowsError("cannot write");
			return false;
		}
		Sha256 sum;
		uint64_t got = 0;
		bool ok = web.get(address, f.size, [&](const char *data, size_t bytes) {
			DWORD put = 0;
			sum.add(data, bytes);
			got += bytes;
			g_done += bytes;
			return WriteFile(out, data, static_cast<DWORD>(bytes), &put, nullptr) && put == bytes;
		}, why);
		CloseHandle(out);
		if (ok && (got != f.size || sum.finish() != f.hash))
			ok = false, why = "what was sent is not what it should be";
		if (ok && MoveFileExW(part.c_str(), there.c_str(), MOVEFILE_REPLACE_EXISTING))
			return true;
		if (ok)
			why = windowsError("cannot write");
		g_done -= got;
		DeleteFileW(part.c_str());
	}
	why = f.path + ": " + why;
	return false;
}

int bringUpToDate()
{
	const std::wstring listFile = at(kListName), listMade = work(L"list.txt");
	std::string text, why;
	List have, want;
	if (readFile(listFile, text) && !FamUpdate::readList(text, have, why))
		note("The list of what is installed cannot be used, " + why);
	const std::wstring game = have.start.empty() ? g_options.folder + L"\\" + kGame : at(have.start);
	if (!exists(listFile) && !exists(game) && !exists(g_options.folder + L"\\INIZH.big") && !exists(g_options.folder + L"\\generals.exe"))
		return NotAGameFolder;
	if (isInUse(game))
	{
		note("The game is running, so nothing is changed");
		return GameIsRunning;
	}

	const bool mayAsk = !g_options.installOnly && !g_options.quiet;
	if (exists(work(L"swap.txt")))
	{
		note("The last update was broken off; putting the files back");
		int expected = Looking;
		if (!g_phase.compare_exchange_strong(expected, Swapping))
			return Skipped;
		Swap broken;
		const bool ok = broken.read() && broken.undo();
		g_phase = Looking;
		if (!ok)
			return mayAsk ? updateWithMoreRights() : failed("the files of the last update are in the way");
	}

	// (the list first: most of the time there is nothing to do, and no right to write is needed for that)
	Web web;
	if (!web.open())
		return failed(windowsError("no web access"));
	text.clear();
	if (!web.get(g_options.source + L"latest/download/" + wide(kListName), 1u << 20,
			[&](const char *data, size_t bytes) { text.append(data, bytes); return true; }, why))
		return failed(why);
	if (!FamUpdate::readList(text, want, why))
		return failed("the new list cannot be used, " + why);

	g_answered = true;
	Known known;
	known.load();
	std::vector<const File *> fetch, change;
	std::vector<std::string> gone;
	for (const File &f : want.files)
		if (known.hash(f.path) != f.hash)
			change.push_back(&f);
	for (const File &f : have.files)
		if (want.find(f.path) == nullptr && known.hash(f.path) == f.hash) // (not if somebody changed it)
			gone.push_back(f.path);
	std::string installed;
	readFile(listFile, installed);
	const DWORD folderCode = CreateDirectoryW(work(L"").c_str(), nullptr) ? 0 : GetLastError();
	SetFileAttributesW(work(L"").c_str(), FILE_ATTRIBUTE_HIDDEN);
	if (change.empty() && gone.empty() && installed == text)
	{
		note("Version " + want.version + " is up to date");
		known.save();
		removeLeftovers();
		return UpToDate;
	}

	if (!writeFile(listMade, text))
	{
		const DWORD code = folderCode == ERROR_ACCESS_DENIED ? folderCode : GetLastError();
		if (code == ERROR_ACCESS_DENIED && mayAsk)
			return updateWithMoreRights();
		return failed(windowsError("the game's folder may not be written to", code));
	}
	removeLeftovers();

	// Fetch: each content once, a few at a time
	std::set<std::string> once;
	uint64_t bytes = 0;
	for (const File *f : change)
		if (once.insert(f->hash).second)
			fetch.push_back(f), bytes += f->size;
	ULARGE_INTEGER room = {};
	if (GetDiskFreeSpaceExW(g_options.folder.c_str(), &room, nullptr, nullptr) && room.QuadPart < bytes * 2 + (64u << 20))
		return failed("there is not enough free space");
	int expected = Looking;
	if (!g_phase.compare_exchange_strong(expected, Fetching))
		return Skipped;
	g_total = bytes;
	say(L"Getting version " + wide(want.version));
	note("Getting version " + want.version + ": " + std::to_string(fetch.size()) + " files, " + std::to_string(bytes) + " bytes");
	CreateDirectoryW(work(L"new").c_str(), nullptr);
	std::atomic<size_t> next{ 0 };
	std::atomic<bool> good{ true };
	std::mutex lock;
	std::vector<std::thread> hands;
	for (int h = 0; h < 4; ++h)
		hands.emplace_back([&] {
			for (size_t i; good.load() && !g_stop.load() && (i = next++) < fetch.size();)
			{
				std::string reason;
				if (!fetchFile(web, *fetch[i], reason) && good.exchange(false))
				{
					const std::lock_guard<std::mutex> hold(lock);
					why = reason;
				}
			}
		});
	for (std::thread &h : hands)
		h.join();
	if (g_stop.load())
		return Skipped;
	if (!good.load())
		return failed(why);
	if (isInUse(game))
	{
		note("The game was started meanwhile, so nothing is changed");
		return GameIsRunning;
	}

	// Swap: all or none
	expected = Fetching;
	if (!g_phase.compare_exchange_strong(expected, Swapping))
		return Skipped;
	say(L"Putting version " + wide(want.version) + L" in place");
	// (this program last: it is the one that puts things right if it is broken off)
	wchar_t self[MAX_PATH] = {};
	GetModuleFileNameW(nullptr, self, MAX_PATH);
	std::stable_partition(change.begin(), change.end(), [&](const File *f) { return _wcsicmp(at(f->path).c_str(), self) != 0; });
	Swap swap;
	swap.keep = L"old-" + std::to_wstring(GetTickCount64());
	for (const File *f : change)
		swap.files.push_back({ exists(at(f->path)), f->path });
	for (const std::string &path : gone)
		swap.files.push_back({ true, path });
	if (!CreateDirectoryW(work(swap.keep).c_str(), nullptr) || !swap.write())
		return failed(windowsError("cannot write"));
	bool ok = true;
	for (size_t i = 0; ok && i < swap.files.size(); ++i)
	{
		const std::wstring to = at(swap.files[i].second), beside = work(L"next");
		if (i < change.size() && (!makeFolders(to) || !copyWhole(work(L"new\\" + wide(change[i]->hash)), beside)))
			ok = false;
		else if (swap.files[i].first && !MoveFileExW(to.c_str(), swap.kept(i).c_str(), MOVEFILE_WRITE_THROUGH))
			ok = false;
		else if (i < change.size() && !MoveFileExW(beside.c_str(), to.c_str(), MOVEFILE_WRITE_THROUGH))
			ok = false;
		if (!ok)
			why = windowsError(("cannot replace " + swap.files[i].second).c_str());
	}
	ok = ok && (writeFile(listFile, text) || (why = windowsError("cannot write"), false));
	if (!ok)
	{
		DeleteFileW(work(L"next").c_str());
		swap.undo();
		return failed(why);
	}
	if (!Swap::close()) // from here on the new version counts
	{
		note("Something holds on to swap.txt; the files are put back at the next start, and fetched again");
		return Updated;
	}

	// A file that was there but not from us (another add-on, or put there by hand) is kept
	for (size_t i = 0; i < swap.files.size(); ++i)
		if (swap.files[i].first && have.find(swap.files[i].second) == nullptr)
		{
			std::wstring name = wide(swap.files[i].second);
			std::replace(name.begin(), name.end(), L'/', L'\\');
			const std::wstring before = work(L"before\\" + name);
			if (makeFolders(before) && !exists(before))
				MoveFileExW(swap.kept(i).c_str(), before.c_str(), 0);
		}
	removeFilesIn(work(swap.keep));
	removeFilesIn(work(L"new"));
	DeleteFileW(listMade.c_str());
	for (const File *f : change)
		known.hash(f->path);
	known.save();
	note("Now version " + want.version + ": " + std::to_string(change.size()) + " files replaced, " + std::to_string(gone.size()) + " taken away");
	return Updated;
}

//---- the window --------------------------------------------------------------------------------------------------------------

constexpr UINT kFinished = WM_APP + 1;
constexpr COLORREF kBack = RGB(16, 21, 25), kEdge = RGB(58, 70, 79), kInk = RGB(232, 237, 240), kDim = RGB(150, 163, 172), kLight = RGB(240, 170, 60);
int g_dpi = 96;
uint64_t g_since = 0;
bool g_shown = false, g_hot = false;

int px(int v)
{
	return MulDiv(v, g_dpi, 96);
}

RECT skipButton(HWND w)
{
	RECT c;
	GetClientRect(w, &c);
	return { c.right - px(178), c.bottom - px(48), c.right - px(20), c.bottom - px(16) };
}

bool overSkip(HWND w, POINT onScreen)
{
	const RECT r = skipButton(w);
	return ScreenToClient(w, &onScreen) && PtInRect(&r, onScreen);
}

void write(HDC dc, const wchar_t *text, RECT r, int size, int weight, COLORREF colour, UINT how)
{
	HFONT font = CreateFontW(-px(size), 0, 0, 0, weight, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
	HGDIOBJ old = SelectObject(dc, font);
	SetTextColor(dc, colour);
	SetBkMode(dc, TRANSPARENT);
	DrawTextW(dc, text, -1, &r, how | DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS);
	SelectObject(dc, old);
	DeleteObject(font);
}

void fill(HDC dc, RECT r, COLORREF colour)
{
	HBRUSH b = CreateSolidBrush(colour);
	FillRect(dc, &r, b);
	DeleteObject(b);
}

void paint(HWND w)
{
	PAINTSTRUCT ps;
	HDC screen = BeginPaint(w, &ps);
	RECT c;
	GetClientRect(w, &c);
	HDC dc = CreateCompatibleDC(screen);
	HBITMAP picture = CreateCompatibleBitmap(screen, c.right, c.bottom);
	HGDIOBJ old = SelectObject(dc, picture);
	fill(dc, c, kEdge);
	fill(dc, { 1, 1, c.right - 1, c.bottom - 1 }, kBack);
	fill(dc, { 0, 0, px(4), c.bottom }, kLight);
	std::wstring text;
	{
		const std::lock_guard<std::mutex> hold(g_textLock);
		text = g_text;
	}
	const uint64_t total = g_total.load(), done = std::min(g_done.load(), total);
	write(dc, L"FIRE & MANOEUVRE", { px(24), px(16), c.right - px(20), px(46) }, 20, FW_BOLD, kInk, DT_LEFT);
	write(dc, text.c_str(), { px(24), px(50), c.right - px(20), px(74) }, 14, FW_NORMAL, kInk, DT_LEFT);
	const RECT bar = { px(24), px(84), c.right - px(20), px(90) };
	fill(dc, bar, RGB(36, 45, 52));
	if (total > 0)
	{
		fill(dc, { bar.left, bar.top, bar.left + static_cast<LONG>((bar.right - bar.left) * (static_cast<double>(done) / static_cast<double>(total))), bar.bottom }, kLight);
		wchar_t amount[64];
		swprintf_s(amount, L"%.1f of %.1f MB", static_cast<double>(done) / 1e6, static_cast<double>(total) / 1e6);
		write(dc, amount, { px(24), c.bottom - px(48), px(220), c.bottom - px(16) }, 13, FW_NORMAL, kDim, DT_LEFT);
	}
	if (g_phase.load() != Swapping && !g_options.installOnly)
	{
		const RECT b = skipButton(w);
		fill(dc, b, g_hot ? kLight : kEdge);
		fill(dc, { b.left + 1, b.top + 1, b.right - 1, b.bottom - 1 }, g_hot ? RGB(38, 44, 48) : RGB(26, 33, 38));
		write(dc, L"Play without it", b, 13, FW_SEMIBOLD, kInk, DT_CENTER);
	}
	BitBlt(screen, 0, 0, c.right, c.bottom, dc, 0, 0, SRCCOPY);
	SelectObject(dc, old);
	DeleteObject(picture);
	DeleteDC(dc);
	EndPaint(w, &ps);
}

// True if the update could still be left off (never while files are being swapped)
bool leaveOff()
{
	for (int p = g_phase.load(); p == Looking || p == Fetching;)
		if (g_phase.compare_exchange_weak(p, Over))
		{
			g_stop = true;
			g_result = Skipped;
			return true;
		}
	return false;
}

LRESULT CALLBACK windowProc(HWND w, UINT m, WPARAM a, LPARAM b)
{
	switch (m)
	{
	case WM_PAINT:
		paint(w);
		return 0;
	case WM_ERASEBKGND:
		return 1;
	case WM_TIMER:
	{
		const uint64_t passed = GetTickCount64() - g_since;
		if (!g_shown && !g_options.quiet && (g_phase.load() == Fetching || g_phase.load() == Swapping || passed > 900))
		{
			g_shown = true;
			ShowWindow(w, SW_SHOWNORMAL);
			SetForegroundWindow(w);
		}
		if (g_phase.load() == Looking && !g_answered.load() && passed > 10000 && !g_options.installOnly && leaveOff()) // (no good connection: play)
		{
			note("Not updated: no answer in time");
			PostQuitMessage(0);
		}
		if (g_shown)
		{
			POINT mouse;
			GetCursorPos(&mouse);
			g_hot = overSkip(w, mouse);
			InvalidateRect(w, nullptr, FALSE);
		}
		return 0;
	}
	case WM_LBUTTONUP:
		if (!g_options.installOnly && leaveOff())
		{
			note("Not updated: left off by the player");
			PostQuitMessage(0);
		}
		return 0;
	case WM_NCHITTEST:
		return overSkip(w, { GET_X_LPARAM(b), GET_Y_LPARAM(b) }) ? HTCLIENT : HTCAPTION; // (it can be moved by any other part)
	case WM_SETCURSOR:
		SetCursor(LoadCursor(nullptr, IDC_ARROW));
		return TRUE;
	case WM_CLOSE:
		if (leaveOff())
		{
			g_options.start = false;
			PostQuitMessage(0);
		}
		return 0;
	case kFinished:
		PostQuitMessage(0);
		return 0;
	default:
		return DefWindowProcW(w, m, a, b);
	}
}

HWND makeWindow(HINSTANCE program)
{
	WNDCLASSW c = {};
	c.lpfnWndProc = windowProc;
	c.hInstance = program;
	c.hIcon = LoadIcon(program, MAKEINTRESOURCE(IDI_UPDATER));
	c.lpszClassName = L"FireAndManoeuvreUpdater";
	RegisterClassW(&c);
	HDC dc = GetDC(nullptr);
	g_dpi = GetDeviceCaps(dc, LOGPIXELSX);
	ReleaseDC(nullptr, dc);
	const int w = px(480), h = px(156);
	return CreateWindowExW(WS_EX_APPWINDOW, c.lpszClassName, kTitle, WS_POPUP, (GetSystemMetrics(SM_CXSCREEN) - w) / 2,
		(GetSystemMetrics(SM_CYSCREEN) - h) / 2, w, h, nullptr, nullptr, program, nullptr);
}

//---- start -------------------------------------------------------------------------------------------------------------------

bool startGame(HANDLE &running)
{
	std::string text, why;
	List have;
	std::wstring game = g_options.folder + L"\\" + kGame;
	if (readFile(at(kListName), text) && FamUpdate::readList(text, have, why) && !have.start.empty())
		game = at(have.start);
	std::wstring line = quoted(game);
	for (const std::wstring &a : g_options.forGame)
		line += L" " + quoted(a);
	STARTUPINFOW s = {};
	s.cb = sizeof(s);
	PROCESS_INFORMATION p = {};
	if (!exists(game))
	{
		note("The game is not there yet");
		if (!g_options.quiet)
		{
			const std::lock_guard<std::mutex> hold(g_textLock);
			MessageBoxW(nullptr, (L"Fire & Manoeuvre could not be fetched yet. Check that this computer is on the internet, and start this again.\n\n" +
				g_why).c_str(), kTitle, MB_OK | MB_ICONINFORMATION);
		}
		return false;
	}
	if (!CreateProcessW(game.c_str(), line.data(), nullptr, nullptr, FALSE, 0, nullptr, g_options.folder.c_str(), &s, &p))
	{
		// (set to "Run as administrator": only this way does Windows ask for that)
		if (GetLastError() == ERROR_ELEVATION_REQUIRED)
		{
			std::wstring args;
			for (const std::wstring &a : g_options.forGame)
				args += L" " + quoted(a);
			SHELLEXECUTEINFOW x = {};
			x.cbSize = sizeof(x);
			x.fMask = SEE_MASK_NOCLOSEPROCESS;
			x.lpVerb = L"runas";
			x.lpFile = game.c_str();
			x.lpParameters = args.c_str();
			x.lpDirectory = g_options.folder.c_str();
			x.nShow = SW_SHOWNORMAL;
			if (ShellExecuteExW(&x))
			{
				running = x.hProcess;
				return true;
			}
		}
		const std::string reason = windowsError("the game does not start");
		note(reason);
		if (!g_options.quiet)
			MessageBoxW(nullptr, wide(reason + ":\n" + narrow(game)).c_str(), kTitle, MB_OK | MB_ICONERROR);
		return false;
	}
	AllowSetForegroundWindow(p.dwProcessId);
	CloseHandle(p.hThread);
	running = p.hProcess;
	return true;
}

void readOptions()
{
	int count = 0;
	wchar_t **a = CommandLineToArgvW(GetCommandLineW(), &count);
	for (int i = 1; i < count; ++i)
	{
		const std::wstring o = a[i];
		if (o == L"--source" && i + 1 < count)
			g_options.source = a[++i];
		else if (o == L"--folder" && i + 1 < count)
			g_options.folder = a[++i];
		else if (o == L"--no-start")
			g_options.start = false;
		else if (o == L"--quiet")
			g_options.quiet = true;
		else if (o == L"--crash" && i == 1 && count == 7)
			g_options.crash.assign(a + 2, a + count), i = count;
		else if (o == L"--install-only")
			g_options.installOnly = true, g_options.start = false;
		else
			g_options.forGame.push_back(o);
	}
	LocalFree(a);
	if (g_options.source.empty() || g_options.source.back() != L'/')
		g_options.source += L'/';
	if (g_options.folder.empty())
	{
		wchar_t self[MAX_PATH] = {};
		GetModuleFileNameW(nullptr, self, MAX_PATH);
		g_options.folder = self;
		g_options.folder.resize(g_options.folder.find_last_of(L'\\'));
	}
	while (g_options.folder.size() > 3 && (g_options.folder.back() == L'\\' || g_options.folder.back() == L'/'))
		g_options.folder.pop_back();
}

void openLog()
{
	wchar_t *local = nullptr;
	if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &local)))
	{
		std::wstring p = std::wstring(local) + L"\\FireAndManoeuvre";
		CreateDirectoryW(p.c_str(), nullptr);
		p += L"\\Logs";
		CreateDirectoryW(p.c_str(), nullptr);
		p += L"\\updater.log";
		WIN32_FILE_ATTRIBUTE_DATA d;
		const bool long_ = GetFileAttributesExW(p.c_str(), GetFileExInfoStandard, &d) && (d.nFileSizeHigh != 0 || d.nFileSizeLow > 200000);
		g_log = _wfopen(p.c_str(), long_ ? L"w" : L"a");
	}
	CoTaskMemFree(local);
}

} // namespace

int WINAPI wWinMain(HINSTANCE program, HINSTANCE, PWSTR, int)
{
	readOptions();
	wchar_t silent[4];
	if (GetEnvironmentVariableW(L"FAM_REPORT_QUIET", silent, 4) == 1) // (for tests)
		g_options.quiet = true;
	if (!g_options.crash.empty())
		return FamReport::crashed(g_options.crash, g_options.folder, g_options.quiet);
	openLog();
	HANDLE one = nullptr;
	if (!g_options.installOnly)
	{
		one = CreateMutexW(nullptr, TRUE, L"Local\\FireAndManoeuvreUpdater");
		if (one != nullptr && GetLastError() == ERROR_ALREADY_EXISTS)
			return Skipped; // (started twice)
	}

	g_since = GetTickCount64();
	g_window = makeWindow(program);
	std::thread worker([] {
		const int r = bringUpToDate();
		if (g_phase.exchange(Over) != Over || !g_stop.load())
			g_result = r;
		PostMessageW(g_window, kFinished, 0, 0);
	});
	SetTimer(g_window, 1, 40, nullptr);
	MSG m;
	while (GetMessageW(&m, nullptr, 0, 0) > 0)
	{
		TranslateMessage(&m);
		DispatchMessageW(&m);
	}
	ShowWindow(g_window, SW_HIDE);

	int result = g_result.load();
	HANDLE running = nullptr;
	if (result == NotAGameFolder)
	{
		note("This is not the game's folder");
		if (!g_options.quiet && !g_options.installOnly)
			MessageBoxW(nullptr,
				L"Put this program into the folder of your own Zero Hour installation (the one with INIZH.big in it) and start it there.\n\n"
				L"It then gets Fire & Manoeuvre and keeps it up to date.",
				kTitle, MB_OK | MB_ICONINFORMATION);
	}
	else if (g_options.start && !startGame(running))
		result = Failed;
	if (g_log != nullptr)
		std::fflush(g_log);
	// (a fetch that was left off may still wait for its server; there is nothing of it to tidy up)
	worker.detach();
	if (running != nullptr)
	{
		if (one != nullptr)
			CloseHandle(one); // (whoever starts this again meanwhile is told by the game that it runs)
		if (g_log != nullptr)
			std::fclose(g_log), g_log = nullptr;
		if (DWORD code = 0; FamReport::endedBadly(running, code))
			FamReport::afterwards(code, g_options.folder, g_options.quiet);
	}
	ExitProcess(static_cast<UINT>(result));
}
