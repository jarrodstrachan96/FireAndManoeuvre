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
// FILE: LightKeeper.h ///////////////////////////////////////////////////////////
// Fire & Manoeuvre: decides which lights are lit this frame, steadily.
//
// There are more lights in a night battle than one frame can use. Lasting lights (fires,
// headlights, floodlights) are remembered from frame to frame: one that can reach the view, or
// comes near it, is lit before it gets there; one already lit is kept over a slightly stronger
// newcomer; and any change on screen is a short fade, never a switch. Flashes (explosions,
// muzzle flashes, the game's own effect lights) have places of their own, so a burst of fire
// never puts a floodlight out. Rendering only.
/////////////////////////////////////////////////////////////////////////////////
#pragma once

#include "GraphicsDriver/PostFX.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <unordered_map>
#include <vector>

namespace GeneralsX::Graphics
{

enum class LightKind : uint8_t
{
	Game, Fireball, Combat,                          // flashes: they rise and fall by themselves
	Fire, Flame, Headlight, Floodlight, Glow, Ember, // lasting: need a key that stays the same
	Count
};

struct LightCandidate
{
	LightKind kind = LightKind::Game;
	uint64_t id = 0u;       // lasting lights: the same number every frame (unique within its kind)
	PostFXLight light;      // its steady colour, without any flicker
	float flicker = 1.0f;   // this frame's flicker, applied on top (never affects the choice)
};

class LightKeeper
{
public:
	static constexpr uint32_t kFlashes = 28u;        // places for flashes
	static constexpr uint32_t kLasting = kMaxPostFXLights - kFlashes; // places for lasting lights
	static constexpr uint32_t kWanted = kLasting - 8u;  // lit at once; the rest are for lights fading out
	static constexpr float kEnterMargin = 150.0f;    // lit from this far outside the view (world units)
	static constexpr float kLeaveMargin = 220.0f;    // and kept until this far
	static constexpr float kHold = 0.25f;            // seconds a flame may go unreported before it fades (they are looked for 10 times a second)
	static constexpr float kFadeIn = 0.3f, kFadeOut = 0.4f;

	void clear() { m_held.clear(); }

	// reaches(position, radius): whether a sphere touches the view. Writes at most
	// kMaxPostFXLights lights, lasting ones first; kinds (optional) gets the kind of each.
	template <typename Reaches>
	uint32_t select(const std::vector<LightCandidate> &all, float dt, Reaches &&reaches, PostFXLight *out, LightKind *kinds = nullptr)
	{
		struct Pick { const LightCandidate *c; float score; uint64_t key; };
		std::vector<Pick> lasting, flashes;
		for (auto &h : m_held)
			h.second.reported = h.second.wanted = false;
		for (const LightCandidate &c : all)
		{
			const float strength = strengthOf(c.light);
			if (strength <= 0.0f)
				continue;
			if (!isLasting(c.kind))
			{
				if (reaches(c.light.position, c.light.outerRadius))
					flashes.push_back({ &c, strength * c.flicker, 0u });
				continue;
			}
			const uint64_t key = (static_cast<uint64_t>(c.kind) << 56) ^ (c.id & 0x00FFFFFFFFFFFFFFull);
			const auto it = m_held.find(key);
			const bool held = it != m_held.end();
			if (!reaches(c.light.position, c.light.outerRadius + (held ? kLeaveMargin : kEnterMargin)))
			{
				if (held)
					m_held.erase(it); // far outside the view: nothing to see it go
				continue;
			}
			if (held)
			{
				it->second.light = c.light;
				it->second.flicker = c.flicker;
				it->second.missing = 0.0f;
				it->second.reported = true;
			}
			const bool onScreen = reaches(c.light.position, c.light.outerRadius);
			lasting.push_back({ &c, strength * weightOf(c.kind) * (onScreen ? 3.0f : 1.0f) * (held ? 1.5f : 1.0f), key });
		}

		// Lasting lights: the best, a few of each kind at most.
		std::sort(lasting.begin(), lasting.end(), [](const Pick &a, const Pick &b) { return (a.score != b.score) ? a.score > b.score : a.key < b.key; });
		uint32_t perKind[static_cast<size_t>(LightKind::Count)] = {};
		uint32_t wanted = 0u;
		for (const Pick &p : lasting)
		{
			uint32_t &n = perKind[static_cast<size_t>(p.c->kind)];
			if (wanted >= kWanted || n >= capOf(p.c->kind))
				continue;
			++n;
			++wanted;
			auto it = m_held.find(p.key);
			if (it == m_held.end())
			{
				Held h;
				h.kind = p.c->kind;
				h.light = p.c->light;
				h.flicker = p.c->flicker;
				h.reported = true;
				// Not in sight yet: fully lit by the time it is.
				h.fade = reaches(p.c->light.position, p.c->light.outerRadius) ? 0.0f : 1.0f;
				it = m_held.emplace(p.key, h).first;
			}
			it->second.wanted = true;
		}
		for (auto it = m_held.begin(); it != m_held.end();)
		{
			Held &h = it->second;
			if (!h.reported)
			{
				h.missing += dt;
				h.wanted = (h.kind == LightKind::Fire || h.kind == LightKind::Flame) && h.missing < kHold;
			}
			h.fade = std::clamp(h.fade + (h.wanted ? dt / kFadeIn : -dt / kFadeOut), 0.0f, 1.0f);
			it = (!h.wanted && h.fade <= 0.0f) ? m_held.erase(it) : std::next(it);
		}
		// Too many at once (a sudden cut to another place): the faintest of those fading go first.
		std::vector<std::pair<uint64_t, const Held *>> lit;
		for (const auto &h : m_held)
			lit.push_back({ h.first, &h.second });
		if (lit.size() > kLasting)
		{
			std::sort(lit.begin(), lit.end(), [](const auto &a, const auto &b) {
				if (a.second->wanted != b.second->wanted)
					return a.second->wanted;
				return (a.second->fade != b.second->fade) ? a.second->fade > b.second->fade : a.first < b.first;
			});
			std::vector<uint64_t> gone;
			for (size_t i = kLasting; i < lit.size(); ++i)
				gone.push_back(lit[i].first);
			lit.resize(kLasting);
			for (uint64_t k : gone)
				m_held.erase(k);
		}
		// A steady order: the renderer gives shadows to the first few lights at each pixel.
		std::sort(lit.begin(), lit.end(), [](const auto &a, const auto &b) {
			const float sa = strengthOf(a.second->light), sb = strengthOf(b.second->light);
			return (sa != sb) ? sa > sb : a.first < b.first;
		});
		uint32_t n = 0u;
		for (const auto &p : lit)
		{
			const Held &h = *p.second;
			const float f = h.fade * h.fade * (3.0f - 2.0f * h.fade) * h.flicker;
			PostFXLight l = h.light;
			l.steadyStrength = strengthOf(h.light);
			l.lasting = true;
			for (float &c : l.color)
				c *= f;
			if (kinds)
				kinds[n] = h.kind;
			out[n++] = l;
		}

		// Flashes: the strongest.
		std::stable_sort(flashes.begin(), flashes.end(), [](const Pick &a, const Pick &b) { return a.score > b.score; });
		for (size_t i = 0; i < flashes.size() && i < kFlashes; ++i)
		{
			PostFXLight l = flashes[i].c->light;
			for (float &c : l.color)
				c *= flashes[i].c->flicker;
			l.steadyStrength = flashes[i].score;
			l.lasting = false;
			if (kinds)
				kinds[n] = flashes[i].c->kind;
			out[n++] = l;
		}
		return n;
	}

	static bool isLasting(LightKind k) { return k >= LightKind::Fire; }
	static float strengthOf(const PostFXLight &l)
	{
		return (0.2126f * l.color[0] + 0.7152f * l.color[1] + 0.0722f * l.color[2]) * l.outerRadius;
	}

private:
	struct Held
	{
		PostFXLight light;
		LightKind kind = LightKind::Fire;
		float flicker = 1.0f;
		float fade = 0.0f;
		float missing = 0.0f;
		bool reported = false, wanted = false;
	};
	static float weightOf(LightKind k)
	{
		switch (k)
		{
			case LightKind::Fire: return 3.0f;
			case LightKind::Floodlight: case LightKind::Glow: return 1.5f;
			case LightKind::Flame: return 0.7f;
			default: return 1.0f;
		}
	}
	static uint32_t capOf(LightKind k)
	{
		switch (k)
		{
			case LightKind::Fire: return 16u;
			case LightKind::Flame: return 14u;
			case LightKind::Headlight: return 16u;
			case LightKind::Floodlight: return 20u;
			case LightKind::Glow: return 6u;
			default: return 8u;
		}
	}
	std::unordered_map<uint64_t, Held> m_held;
};

} // namespace GeneralsX::Graphics
