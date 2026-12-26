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
// FILE: W3DWorldReactions.cpp ////////////////////////////////////////////////////
// Fire & Manoeuvre: splashes, wakes, scorched walls and smouldering wrecks (see header).
/////////////////////////////////////////////////////////////////////////////////

#include "W3DDevice/GameClient/W3DWorldReactions.h"
#include "W3DDevice/GameClient/FamSight.h"
#include "W3DDevice/GameClient/W3DFireSources.h"

#include "Common/GlobalData.h"
#include "Common/ThingTemplate.h"
#include "GameClient/Drawable.h"
#include "GameClient/GameClient.h"
#include "GameLogic/Object.h"
#include "GameLogic/TerrainLogic.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cmath>
#include <string>
#include <unordered_map>

namespace FamWorld
{

float Smoulder::glow() const
{
	const float t = std::clamp(age / 60.0f, 0.0f, 1.0f);
	return (1.0f - t) * (1.0f - t) * std::clamp(age / 0.8f, 0.0f, 1.0f);
}

float Smoulder::smoke() const
{
	const float t = std::clamp(age / 120.0f, 0.0f, 1.0f);
	return (1.0f - t) * std::clamp(age / 2.0f, 0.0f, 1.0f);
}

namespace
{
std::vector<Ripple> s_ripples;
std::vector<Scorch> s_scorches;
std::vector<Smoulder> s_smoulders;
unsigned s_rippleSerial = 0u;
std::vector<Smoulder> s_unseen; // wrecks that nobody here has seen yet
FamSight::Match s_match;
std::chrono::steady_clock::time_point s_last;
bool s_haveLast = false;
float s_scanTimer = 0.0f;
unsigned s_scanCount = 0u;

const size_t kMaxRipples = 96u;
const size_t kMaxScorches = 24u;
const size_t kMaxSmoulders = 24u;

// One drawable as last scanned.
struct Track
{
	float x = 0.0f, y = 0.0f;
	float wakeX = 0.0f, wakeY = 0.0f;    // where it last left a wake point
	bool hasWake = false;
	bool seenAlive = false;              // seen whole and alive during this match
	bool wrecked = false;                // already smouldering
	unsigned scan = 0u;
};
std::unordered_map<unsigned, Track> s_tracks;

float hash2(float x, float y)
{
	const float h = std::sin(x * 12.9898f + y * 78.233f) * 43758.5453f;
	return h - std::floor(h);
}

void pushRipple(Ripple r)
{
	r.serial = ++s_rippleSerial;
	if (s_ripples.size() >= kMaxRipples)
	{
		// Wakes make way first (another follows a moment later), then the most faded ripple.
		auto victim = std::max_element(s_ripples.begin(), s_ripples.end(), [](const Ripple &a, const Ripple &b) {
			const float fa = a.age / a.life + (a.kind == 1 ? 1.0f : 0.0f);
			const float fb = b.age / b.life + (b.kind == 1 ? 1.0f : 0.0f);
			return fa < fb;
		});
		if (r.kind == 1 && victim->kind == 0 && victim->age < victim->life * 0.7f)
			return; // a young splash outranks a wake point
		*victim = r;
		return;
	}
	s_ripples.push_back(r);
}

// Is (x, y) on water, with z near or below its surface?
bool onWater(float x, float y, float z, float above, float *waterZ)
{
	if (!TheTerrainLogic)
		return false;
	Real wz = 0.0f, tz = 0.0f;
	if (!TheTerrainLogic->isUnderwater(x, y, &wz, &tz))
		return false;
	if (z > wz + above)
		return false;
	if (waterZ)
		*waterZ = wz;
	return true;
}

bool nameHas(const Drawable *d, const char *const *words)
{
	const ThingTemplate *t = d->getTemplate();
	if (!t)
		return false;
	std::string name = t->getName().str();
	for (char &c : name)
		c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
	for (; *words; ++words)
		if (name.find(*words) != std::string::npos)
			return true;
	return false;
}

void scanDrawables(float interval)
{
	if (!TheGameClient)
		return;
	++s_scanCount;
	static const char *const kWreck[] = { "hulk", "wreck", "carcass", nullptr };
	for (Drawable *d = TheGameClient->firstDrawable(); d; d = d->getNextDrawable())
	{
		const Object *obj = d->getObject();
		if (!obj)
			continue;
		if (d->isKindOf(KINDOF_PROJECTILE) || d->isKindOf(KINDOF_INFANTRY))
			continue;
		const bool aircraft = d->isKindOf(KINDOF_AIRCRAFT);
		const bool structure = d->isKindOf(KINDOF_STRUCTURE);
		const Coord3D *pos = d->getPosition();
		const unsigned id = static_cast<unsigned>(d->getID());
		Track &tr = s_tracks[id];
		const bool fresh = (tr.scan == 0u);
		const float dx = pos->x - tr.x, dy = pos->y - tr.y;
		const float moved = fresh ? 0.0f : std::sqrt(dx * dx + dy * dy);
		tr.x = pos->x; tr.y = pos->y;
		tr.scan = s_scanCount;

		// Wrecks: a vehicle or building destroyed during the match (not scenery that was
		// already a ruin when the map loaded), and the hulks left by destroyed vehicles.
		const bool dead = obj->isEffectivelyDead() || d->getModelConditionFlags().test(MODELCONDITION_RUBBLE);
		const bool hulk = !aircraft && nameHas(d, kWreck);
		if (!dead && !hulk)
			tr.seenAlive = true;
		if (!tr.wrecked && !aircraft && ((dead && tr.seenAlive) || (hulk && s_scanCount > 1u && fresh)))
		{
			tr.wrecked = true;
			Smoulder s;
			s.x = pos->x; s.y = pos->y; s.z = pos->z;
			s.size = std::clamp(obj->getGeometryInfo().getBoundingCircleRadius() * (structure ? 1.2f : 1.6f), 6.0f, 60.0f);
			s.seed = hash2(pos->x * 0.07f, pos->y * 0.11f + static_cast<float>(id));
			if (s_unseen.size() >= kMaxSmoulders)
				s_unseen.erase(s_unseen.begin());
			s_unseen.push_back(s);
		}

		// Wakes: anything moving through water (boats, hovercraft, vehicles fording a river).
		if (aircraft || structure || dead || moved < 0.25f * interval || !FamSight::sees(d))
			continue;
		float wz = 0.0f;
		if (!onWater(pos->x, pos->y, pos->z, 4.0f, &wz))
		{
			tr.hasWake = false;
			continue;
		}
		const float width = std::clamp(obj->getGeometryInfo().getMajorRadius() * 2.0f, 4.0f, 60.0f);
		const float speed = moved / interval;
		const float spacing = std::clamp(width * 0.45f, 3.0f, 14.0f);
		const float ex = pos->x - tr.wakeX, ey = pos->y - tr.wakeY;
		if (tr.hasWake && ex * ex + ey * ey < spacing * spacing)
			continue;
		tr.hasWake = true;
		tr.wakeX = pos->x; tr.wakeY = pos->y;
		Ripple r;
		r.x = pos->x; r.y = pos->y; r.z = wz;
		r.kind = 1;
		r.size = width;
		r.strength = std::clamp(speed / 25.0f, 0.3f, 1.0f);
		r.life = 7.0f;
		pushRipple(r);
	}
	// GeneralsX @bugfix Jarrod Strachan 26/12/2026 Smoke rises from a wreck once its place has come into view, so that it says nothing of a
	// battle out of sight.
	for (auto it = s_unseen.begin(); it != s_unseen.end();)
	{
		Coord3D at;
		at.set(it->x, it->y, it->z);
		if (!FamSight::seesPlace(at))
		{
			++it;
			continue;
		}
		if (s_smoulders.size() >= kMaxSmoulders)
			s_smoulders.erase(std::max_element(s_smoulders.begin(), s_smoulders.end(),
				[](const Smoulder &a, const Smoulder &b) { return a.age < b.age; }));
		s_smoulders.push_back(*it);
		it = s_unseen.erase(it);
	}
	// Forget drawables that are gone.
	for (auto it = s_tracks.begin(); it != s_tracks.end();)
		it = (it->second.scan != s_scanCount) ? s_tracks.erase(it) : std::next(it);
	// Scorch goes with the building it marks.
	s_scorches.erase(std::remove_if(s_scorches.begin(), s_scorches.end(), [](const Scorch &c) {
		return !TheGameClient->findDrawableByID(static_cast<DrawableID>(c.building));
	}), s_scorches.end());
}

// A blast that hit a building blackens its wall with soot.
void addScorch(float x, float y, float z, float reach)
{
	if (!TheGameClient)
		return;
	for (Drawable *d = TheGameClient->firstDrawable(); d; d = d->getNextDrawable())
	{
		if (!d->isKindOf(KINDOF_STRUCTURE))
			continue;
		const Object *obj = d->getObject();
		if (!obj || obj->isEffectivelyDead())
			continue;
		const Coord3D *p = d->getPosition();
		const GeometryInfo &g = obj->getGeometryInfo();
		const float dx = x - p->x, dy = y - p->y;
		const float reachOut = g.getBoundingCircleRadius() + 6.0f;
		if (dx * dx + dy * dy > reachOut * reachOut || z < p->z - 6.0f || z > p->z + g.getMaxHeightAbovePosition() + 10.0f)
			continue;
		const float radius = std::clamp(reach * 0.3f, 8.0f, 26.0f);
		for (Scorch &c : s_scorches)
		{
			const float cx = c.x - x, cy = c.y - y, cz = c.z - z;
			if (cx * cx + cy * cy + cz * cz < c.radius * c.radius * 0.36f)
			{
				c.radius = std::min(std::max(c.radius, radius) * 1.1f, 34.0f); // hit again: more soot
				return;
			}
		}
		if (s_scorches.size() >= kMaxScorches)
			s_scorches.erase(s_scorches.begin());
		Scorch c;
		c.x = x; c.y = y; c.z = z;
		c.radius = radius;
		c.seed = hash2(x * 0.31f + reach, y * 0.17f);
		c.building = static_cast<unsigned>(d->getID());
		s_scorches.push_back(c);
		return;
	}
}
}

void update()
{
	const auto now = std::chrono::steady_clock::now();
	float dt = s_haveLast ? std::chrono::duration<float>(now - s_last).count() : 0.0f;
	s_last = now;
	s_haveLast = true;
	dt = std::clamp(dt, 0.0f, 0.25f);

	const bool wanted = TheGlobalData && TheGlobalData->isWorldReactions();
	if (s_match.isAnother() || !wanted)
	{
		s_ripples.clear();
		s_scorches.clear();
		s_smoulders.clear();
		s_unseen.clear();
		s_tracks.clear();
		s_scanCount = 0u;
		if (!wanted)
			return;
	}
	for (Ripple &r : s_ripples)
		r.age += dt;
	s_ripples.erase(std::remove_if(s_ripples.begin(), s_ripples.end(), [](const Ripple &r) { return r.age >= r.life; }), s_ripples.end());
	for (std::vector<Smoulder> *some : { &s_smoulders, &s_unseen })
	{
		for (Smoulder &s : *some)
			s.age += dt;
		some->erase(std::remove_if(some->begin(), some->end(), [](const Smoulder &s) { return s.age >= 120.0f; }), some->end());
	}

	s_scanTimer -= dt;
	if (s_scanTimer <= 0.0f)
	{
		const float interval = 0.1f;
		s_scanTimer = interval;
		scanDrawables(interval);
	}
}

bool blast(float x, float y, float z, float reach, float *waterZ)
{
	if (!TheGlobalData || !TheGlobalData->isWorldReactions())
		return false;
	float wz = 0.0f;
	if (onWater(x, y, z, 12.0f, &wz))
	{
		Ripple r;
		r.x = x; r.y = y; r.z = wz;
		r.kind = 0;
		r.size = reach;
		r.strength = std::clamp(reach / 80.0f, 0.4f, 1.2f);
		r.life = std::clamp(5.0f + reach * 0.02f, 5.0f, 8.0f);
		pushRipple(r);
		if (reach >= 20.0f)
			FamFireSources::addWaterSpray(x, y, wz, reach);
		if (waterZ)
			*waterZ = wz;
		return true;
	}
	if (reach >= 25.0f)
		addScorch(x, y, z, reach);
	return false;
}

const std::vector<Ripple> &ripples()
{
	return s_ripples;
}

const std::vector<Scorch> &scorches()
{
	return s_scorches;
}

const std::vector<Smoulder> &smoulders()
{
	return s_smoulders;
}

}
