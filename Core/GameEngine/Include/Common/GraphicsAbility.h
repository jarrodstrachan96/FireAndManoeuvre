/*
**	Fire & Manoeuvre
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

// FILE: GraphicsAbility.h ////////////////////////////////////////////////////////
// GeneralsX @feature Jarrod Strachan 25/12/2026 What of the redesign this computer can draw. The new light and effects
// need our own renderer (Metal, or Vulkan 1.3); on others the settings for them do nothing, so they count as off, and
// the original effects that they stand in for are left alone. The display fills this in; nothing in the simulation reads it.
/////////////////////////////////////////////////////////////////////////////////

#pragma once

#include <string>
#include <string_view>

namespace GraphicsAbility
{

struct Ability
{
	bool full = true;       // all of the new light and effects
	bool rayTracing = true;
	bool hdr = true;
	bool modest = false;    // a card with little memory: an old one, or one meant for office work
	bool chosen = false;    // not full because the player picked another graphics driver
	std::string card;       // "NVIDIA GeForce RTX 3060 Laptop GPU"
	std::string driver;     // "Direct3D 11"
	std::string why;        // not full: what is missing, a sentence, or empty if that is not known
};

inline Ability &now()
{
	static Ability s_now;
	return s_now;
}

inline bool full() { return now().full; }
inline bool rayTracing() { return now().full && now().rayTracing; }
inline bool hdr() { return now().full && now().hdr; }

// GeneralsX @performance Jarrod Strachan 27/12/2026 What a modest card starts with, until the player sets it otherwise: the
// picture drawn smaller and enlarged, and the dearest effects lower or off.
struct Start { int upscaling, sunShadows, ambientOcclusion; bool surfaceReflections, volumetricSmoke, lightShafts; };
inline Start start() { return now().modest ? Start{ 2, 1, 1, false, false, false } : Start{ 0, 2, 2, true, true, true }; }

// Some of it is off, and not by the player's own choice.
inline bool isMissing() { return !now().full && !now().chosen; }

// Names come from drivers: "Intel(R) UHD Graphics 620".
inline std::wstring named(const std::string &name)
{
	std::wstring made;
	for (size_t i = 0; i < name.size(); ++i)
	{
		bool mark = false;
		for (const std::string_view sign : { std::string_view("(R)"), std::string_view("(TM)"), std::string_view("(tm)"), std::string_view("(C)") })
			if (name.compare(i, sign.size(), sign) == 0)
			{
				i += sign.size() - 1;
				mark = true;
				break;
			}
		if (!mark)
			made.push_back(static_cast<unsigned char>(name[i]) < 128 ? static_cast<wchar_t>(name[i]) : L'?');
	}
	return made;
}

// "Direct3D 11 (Native)": the first part will do.
inline std::wstring driver() { return named(now().driver.substr(0, now().driver.find(" ("))); }

inline std::wstring card() { return now().card.empty() ? std::wstring(L"Graphics card") : named(now().card); }

// "NVIDIA GeForce GTX 650: reduced graphics (Direct3D 11)"
inline std::wstring line()
{
	if (now().full)
		return card() + (now().rayTracing ? L": full graphics" : L": full graphics, no ray tracing");
	return card() + L": reduced graphics" + (now().driver.empty() ? std::wstring() : L" (" + driver() + L")");
}

enum Need { NEEDS_NOTHING, NEEDS_FULL, NEEDS_RAY_TRACING, NEEDS_HDR };

inline bool has(Need need)
{
	return need == NEEDS_NOTHING || (need == NEEDS_FULL ? full() : need == NEEDS_RAY_TRACING ? rayTracing() : hdr());
}

// What is in the way of a setting that this computer has not got; a few words for its row, and the whole of it.
inline std::wstring briefly(Need need)
{
	if (!full())
		return now().chosen ? L"Not with this driver" : L"Needs Vulkan 1.3";
	return need == NEEDS_RAY_TRACING ? L"Not on this card" : L"Only on a Mac";
}

inline std::wstring reason(Need need)
{
	if (full())
		return need == NEEDS_RAY_TRACING ? L"Not available: " + card() + L" cannot do ray tracing."
			: L"Not available: showing HDR works only on a Mac so far.";
	if (now().chosen)
		return L"Not available with the graphics driver you chose (" + driver() + L"). Set it to Auto in the Fire & Manoeuvre options and start the game again.";
	return L"Not available: it needs a graphics card and driver with Vulkan 1.3. " + named(now().why) + (now().why.empty() ? L"" : L" ") + L"A newer graphics driver may bring it.";
}

// Shown once, on the main menu.
inline std::wstring message()
{
	return (now().why.empty() ? card() + L" cannot show all of the new graphics." : named(now().why)) +
		L" The new light and effects need Vulkan 1.3, so they are off; the rest of the game is as it should be. A newer graphics driver may turn them on.";
}

// Tells one message from another, so that a new reason is shown again.
inline int messageNumber()
{
	unsigned sum = 2166136261u;
	for (const char c : now().card + "/" + now().why)
		sum = (sum ^ static_cast<unsigned char>(c)) * 16777619u;
	return static_cast<int>(sum & 0x3FFFFFFFu) + 1;
}

} // namespace GraphicsAbility
