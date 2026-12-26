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
// FILE: W3DCombatLights.cpp //////////////////////////////////////////////////////
// Fire & Manoeuvre: muzzle flashes, tracers, missiles and beams as lights (see header).
/////////////////////////////////////////////////////////////////////////////////

#include "W3DDevice/GameClient/W3DCombatLights.h"
#include "W3DDevice/GameClient/FamSight.h"

#include "Common/GlobalData.h"
#include "Common/ThingTemplate.h"
#include "GameClient/Drawable.h"
#include "GameClient/GameClient.h"
#include "GameLogic/Object.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cmath>
#include <string>
#include <unordered_map>
#include <unordered_set>

namespace FamCombat
{
namespace
{
struct Flash
{
	unsigned id;
	float x, y, z;
	float age;
	float size;
};
struct Exhaust
{
	float r, g, b;
	float seen;      // seconds since the particle scan last saw it
};
std::vector<Flash> s_flashes;
std::vector<Light> s_frameLights;          // tracers and beams drawn since the last collect
std::vector<Beam> s_beams;                 // drawn this frame
std::unordered_map<unsigned, Exhaust> s_exhaust;
std::unordered_map<unsigned, bool> s_wasFiring;
// Units whose model shows its own muzzle flashes (reported from their muzzle bones): they never
// get the guessed flash below, however long they take to reload.
std::unordered_set<unsigned> s_boneFlashUnits;
// Guessed flashes for units that fired, held back a moment in case the model reports its own.
std::vector<Flash> s_pendingGuess;
const float kGuessDelay = 0.05f;
std::unordered_map<const ThingTemplate *, bool> s_missileByName;
std::vector<Light> s_projectiles;
std::chrono::steady_clock::time_point s_last;
bool s_haveLast = false;
FamSight::Match s_match;

const float kFlashLife = 0.09f;

void hue(float &r, float &g, float &b)
{
	const float m = std::max(r, std::max(g, b));
	if (m > 1e-4f)
	{
		r /= m; g /= m; b /= m;
	}
	else
	{
		r = 1.0f; g = 0.6f; b = 0.25f;
	}
}

void addFlash(unsigned id, float x, float y, float z, float size)
{
	for (Flash &f : s_flashes)
	{
		if (f.id == id && (f.x - x) * (f.x - x) + (f.y - y) * (f.y - y) < 16.0f)
		{
			// Rapid fire keeps it lit (each shot starts it again).
			if (f.age > kFlashLife * 0.4f)
				f.age = 0.0f;
			f.x = x; f.y = y; f.z = z;
			return;
		}
	}
	if (s_flashes.size() >= 48u)
		s_flashes.erase(s_flashes.begin());
	s_flashes.push_back(Flash{ id, x, y, z, 0.0f, size });
}

bool missileByName(const Drawable *d)
{
	const ThingTemplate *t = d->getTemplate();
	if (!t)
		return false;
	const auto it = s_missileByName.find(t);
	if (it != s_missileByName.end())
		return it->second;
	std::string name = t->getName().str();
	for (char &c : name)
		c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
	const bool missile = name.find("missile") != std::string::npos || name.find("rocket") != std::string::npos;
	s_missileByName.emplace(t, missile);
	return missile;
}
}

bool enabled()
{
	return TheGlobalData && TheGlobalData->isCombatLighting();
}

void muzzleFlash(unsigned drawableId, float x, float y, float z)
{
	if (!enabled())
		return;
	s_boneFlashUnits.insert(drawableId);
	addFlash(drawableId, x, y, z, 1.0f);
}

void tracer(float x, float y, float z, float r, float g, float b, float opacity)
{
	if (!enabled() || opacity <= 0.02f)
		return;
	if (s_frameLights.size() >= 64u)
		return;
	hue(r, g, b);
	const float i = 0.9f * std::min(opacity, 1.0f);
	s_frameLights.push_back(Light{ x, y, z, r * i, g * i, b * i, 3.0f, 32.0f });
}

void beam(const float start[3], const float end[3], float r, float g, float b, float width)
{
	if (!enabled() || s_frameLights.size() >= 64u)
		return;
	hue(r, g, b);
	const float dx = end[0] - start[0], dy = end[1] - start[1], dz = end[2] - start[2];
	const float len = std::sqrt(dx * dx + dy * dy + dz * dz);
	const int n = std::clamp(static_cast<int>(len / 50.0f), 1, 4);
	const float i = 1.5f * std::clamp(width / 4.0f, 0.6f, 1.6f);
	const float outer = std::clamp(45.0f + width * 4.0f, 45.0f, 90.0f);
	for (int k = 0; k < n && s_frameLights.size() < 64u; ++k)
	{
		const float t = (k + 0.5f) / n;
		s_frameLights.push_back(Light{ start[0] + dx * t, start[1] + dy * t, start[2] + dz * t, r * i, g * i, b * i, 4.0f, outer });
	}
}

void beamLook(const Beam &beam)
{
	for (Beam &b : s_beams)
		if (b.id == beam.id)
		{
			b = beam;
			hue(b.r, b.g, b.b);
			return;
		}
	if (s_beams.size() >= 48u)
		return;
	s_beams.push_back(beam);
	hue(s_beams.back().r, s_beams.back().g, s_beams.back().b);
}

const std::vector<Beam> &beams()
{
	return s_beams;
}

void noteExhaust(unsigned drawableId, float r, float g, float b)
{
	if (!enabled())
		return;
	hue(r, g, b);
	s_exhaust[drawableId] = Exhaust{ r, g, b, 0.0f };
}

void update()
{
	const auto now = std::chrono::steady_clock::now();
	float dt = s_haveLast ? std::chrono::duration<float>(now - s_last).count() : 0.0f;
	s_last = now;
	s_haveLast = true;
	dt = std::clamp(dt, 0.0f, 0.25f);
	s_beams.clear(); // reported again as the scene is drawn
	if (s_match.isAnother() || !enabled())
	{
		s_flashes.clear();
		s_frameLights.clear();
		s_exhaust.clear();
		s_wasFiring.clear();
		s_boneFlashUnits.clear();
		s_pendingGuess.clear();
		s_projectiles.clear();
		if (!enabled())
			return;
	}
	// Tracers and beams are reported while the scene is drawn, after this; the light list is
	// built both before and after that, so they are kept until the next frame starts.
	s_frameLights.clear();
	for (Flash &f : s_flashes)
		f.age += dt;
	s_flashes.erase(std::remove_if(s_flashes.begin(), s_flashes.end(), [](const Flash &f) { return f.age >= kFlashLife; }), s_flashes.end());
	// Guessed flashes whose wait is over: shown only if the model never showed a flash of its own.
	for (Flash &g : s_pendingGuess)
		g.age += dt;
	for (auto it = s_pendingGuess.begin(); it != s_pendingGuess.end();)
	{
		if (s_boneFlashUnits.count(it->id) != 0u)
			it = s_pendingGuess.erase(it);
		else if (it->age >= kGuessDelay)
		{
			addFlash(it->id, it->x, it->y, it->z, it->size);
			it = s_pendingGuess.erase(it);
		}
		else
			++it;
	}
	for (auto &e : s_exhaust)
		e.second.seen += dt;

	// Units firing without a muzzle flash on their model: a flash where the weapon would be, as
	// each shot starts. Missiles and rockets in flight carry their exhaust's light.
	s_projectiles.clear();
	if (!TheGameClient)
		return;
	std::unordered_map<unsigned, bool> firing;
	for (Drawable *d = TheGameClient->firstDrawable(); d; d = d->getNextDrawable())
	{
		const unsigned id = static_cast<unsigned>(d->getID());
		const Coord3D *p = d->getPosition();
		if (d->isKindOf(KINDOF_PROJECTILE))
		{
			const auto ex = s_exhaust.find(id);
			const bool glowing = ex != s_exhaust.end() && ex->second.seen < 0.6f;
			// GeneralsX @bugfix Jarrod Strachan 26/12/2026 A light must never give a hidden unit away
			if ((glowing || missileByName(d)) && FamSight::sees(d))
			{
				const float r = glowing ? ex->second.r : 1.0f, g = glowing ? ex->second.g : 0.55f, b = glowing ? ex->second.b : 0.22f;
				const float i = 1.3f;
				s_projectiles.push_back(Light{ p->x, p->y, p->z, r * i, g * i, b * i, 6.0f, 130.0f }); // far enough for shadows to sweep over what it passes
			}
			continue;
		}
		const Object *obj = d->getObject();
		if (!obj || obj->isEffectivelyDead())
			continue;
		const ModelConditionFlags &mc = d->getModelConditionFlags();
		const bool firingNow = mc.test(MODELCONDITION_FIRING_A) || mc.test(MODELCONDITION_FIRING_B) || mc.test(MODELCONDITION_FIRING_C);
		if (!firingNow)
			continue;
		firing[id] = true;
		const auto was = s_wasFiring.find(id);
		if (was != s_wasFiring.end())
			continue; // still the same shot
		if (s_boneFlashUnits.count(id) != 0u)
			continue; // its model shows its own flashes, at the real muzzle
		if (!FamSight::sees(d))
			continue;
		const GeometryInfo &g = obj->getGeometryInfo();
		const float ang = d->getOrientation();
		const float reach = std::clamp(g.getMajorRadius() * 0.8f, 1.0f, 20.0f);
		const float up = std::clamp(g.getMaxHeightAbovePosition() * 0.6f, 1.5f, 20.0f);
		const bool infantry = d->isKindOf(KINDOF_INFANTRY);
		// A guess (the hull's front, not where a turret points): held back a moment, and dropped
		// if the model shows a muzzle flash of its own for this shot.
		if (s_pendingGuess.size() < 48u)
			s_pendingGuess.push_back(Flash{ id, p->x + std::cos(ang) * reach, p->y + std::sin(ang) * reach, p->z + up, 0.0f, infantry ? 0.55f : 1.0f });
	}
	s_wasFiring.swap(firing);
	for (auto it = s_exhaust.begin(); it != s_exhaust.end();)
		it = (it->second.seen > 2.0f) ? s_exhaust.erase(it) : std::next(it);
}

void collect(std::vector<Light> &out)
{
	out.clear();
	if (!enabled())
		return;
	for (const Flash &f : s_flashes)
	{
		const float e = std::pow(1.0f - f.age / kFlashLife, 1.5f);
		const float i = 2.2f * e * f.size;
		out.push_back(Light{ f.x, f.y, f.z, 1.0f * i, 0.72f * i, 0.38f * i, 5.0f * f.size, 55.0f * std::sqrt(f.size) });
	}
	out.insert(out.end(), s_frameLights.begin(), s_frameLights.end());
	out.insert(out.end(), s_projectiles.begin(), s_projectiles.end());
	std::sort(out.begin(), out.end(), [](const Light &a, const Light &b) {
		return (a.r + a.g + a.b) * a.outer > (b.r + b.g + b.b) * b.outer;
	});
}

}
