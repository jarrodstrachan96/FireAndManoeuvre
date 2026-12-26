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
// FILE: W3DCombatLights.h ////////////////////////////////////////////////////////
// FILE: W3DStrikes.cpp ///////////////////////////////////////////////////////////
// GeneralsX @feature Jarrod Strachan 25/12/2026 The superweapons' own effects (see W3DStrikes.h).
/////////////////////////////////////////////////////////////////////////////////

#include "W3DDevice/GameClient/W3DStrikes.h"
#include "Common/GameUtility.h"
#include "Common/GlobalData.h"
#include "Common/GraphicsStrength.h"
#include "Common/Player.h"
#include "Common/SpecialPowerType.h"
#include "Common/ThingTemplate.h"
#include "GameClient/Drawable.h"
#include "GameClient/GameClient.h"
#include "GameClient/ParticleSys.h"
#include "GameClient/View.h"
#include "GameLogic/GameLogic.h"
#include "GameLogic/Object.h"
#include "GameLogic/PartitionManager.h"
#include "GameLogic/TerrainLogic.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <unordered_map>

namespace FamStrikes
{

namespace
{

constexpr size_t kMostBurns = 24u;      // the oldest make way
constexpr float kBurnLife = 60.0f;

struct Beam
{
	float x = 0.0f, y = 0.0f, z = 0.0f, wide = 0.0f;
	float unseen = 0.0f, untilBurst = 0.0f;
	unsigned burn = 0u;                  // the stretch it is melting (0: none)
};
struct Scud { float x, y, z, vx, vy, vz; bool seen; };

std::vector<Nuke> s_nukes;
std::vector<Burn> s_burns;
std::vector<Contact> s_contacts;
std::vector<Hit> s_hits;
std::vector<Burst> s_bursts;
std::unordered_map<unsigned, Beam> s_beams;
std::unordered_map<unsigned, Scud> s_scuds;
std::unordered_map<unsigned, bool> s_known;  // projectiles in flight: from a Scud Storm?
unsigned s_nextBurn = 1u;
unsigned s_systemsBefore = 0u;
AsciiString s_map;
UnsignedInt s_frame = 0u;
std::chrono::steady_clock::time_point s_last;
bool s_haveLast = false;

float hash2(float x, float y)
{
	const float h = std::sin(x * 12.9898f + y * 78.233f) * 43758.5453f;
	return h - std::floor(h);
}

float smooth(float from, float to, float v)
{
	const float t = std::clamp((v - from) / (to - from), 0.0f, 1.0f);
	return t * t * (3.0f - 2.0f * t);
}

float groundAt(float x, float y, float otherwise)
{
	return TheTerrainLogic ? TheTerrainLogic->getGroundHeight(x, y) : otherwise;
}

bool canSee(float x, float y, float z)
{
	const Player *player = rts::getObservedOrLocalPlayer();
	if (!ThePartitionManager || !player)
		return false;
	Coord3D at;
	at.x = x; at.y = y; at.z = z;
	return ThePartitionManager->getShroudStatusForPlayer(player->getPlayerIndex(), &at) == CELLSHROUD_CLEAR;
}

unsigned newestSystem()
{
	if (!TheParticleSystemManager || TheParticleSystemManager->getAllParticleSystems().empty())
		return 0u;
	return static_cast<unsigned>(TheParticleSystemManager->getAllParticleSystems().back()->getSystemID());
}

void forgetAll()
{
	s_nukes.clear();
	s_burns.clear();
	s_contacts.clear();
	s_hits.clear();
	s_bursts.clear();
	s_beams.clear();
	s_scuds.clear();
	s_known.clear();
}

float heatAfter(float age)
{
	return age < 1.0f ? 1.0f : std::exp(-(age - 1.0f) / 6.5f);
}

// Fired by a building that holds the Scud Storm, directly or from what it launched.
bool fromScudStorm(const Object *projectile)
{
	const Object *from = projectile;
	for (Int step = 0; step < 3 && from && TheGameLogic; ++step)
	{
		from = TheGameLogic->findObjectByID(from->getProducerID());
		if (from && from->hasSpecialPower(SPECIAL_SCUD_STORM))
			return true;
	}
	return false;
}

// Scuds are followed on their way down; one that is gone just above the ground has hit it.
void followScuds(float dt)
{
	if (!TheGameClient)
		return;
	for (auto &s : s_scuds)
		s.second.seen = false;
	std::unordered_map<unsigned, bool> flying;
	for (Drawable *d = TheGameClient->firstDrawable(); d; d = d->getNextDrawable())
	{
		if (!d->isKindOf(KINDOF_PROJECTILE) || !d->getObject())
			continue;
		const unsigned id = static_cast<unsigned>(d->getID());
		const auto before = s_known.find(id);
		const bool scud = before != s_known.end() ? before->second : fromScudStorm(d->getObject());
		flying[id] = scud;
		if (!scud)
			continue;
		const Coord3D *p = d->getPosition();
		const auto it = s_scuds.find(id);
		if (it == s_scuds.end())
		{
			s_scuds[id] = Scud{ p->x, p->y, p->z, 0.0f, 0.0f, 0.0f, true };
			continue;
		}
		Scud &s = it->second;
		if (dt > 1e-4f && (p->x != s.x || p->y != s.y || p->z != s.z))
		{
			s.vx = (p->x - s.x) / dt; s.vy = (p->y - s.y) / dt; s.vz = (p->z - s.z) / dt;
		}
		s.x = p->x; s.y = p->y; s.z = p->z;
		s.seen = true;
	}
	s_known.swap(flying);
	for (auto it = s_scuds.begin(); it != s_scuds.end();)
	{
		if (it->second.seen)
		{
			++it;
			continue;
		}
		const Scud &s = it->second;
		const float ground = groundAt(s.x, s.y, s.z);
		if (s.vz < 0.0f && s.z - ground < 60.0f && canSee(s.x, s.y, ground))
		{
			s_hits.push_back(Hit{ s.x, s.y, ground, 0.0f, hash2(s.x, s.y) });
			s_bursts.push_back(Burst{ s.x, s.y, ground + 4.0f, 130.0f });
		}
		it = s_scuds.erase(it);
	}
}

// The beam's foot draws a line of melted ground behind it.
void followBeams(float dt)
{
	s_contacts.clear();
	for (auto it = s_beams.begin(); it != s_beams.end();)
	{
		Beam &b = it->second;
		b.unseen += dt;
		if (b.unseen > 0.3f)
		{
			it = s_beams.erase(it);
			continue;
		}
		s_contacts.push_back(Contact{ it->first, b.x, b.y, b.z, b.wide });
		b.untilBurst -= dt;
		if (b.untilBurst <= 0.0f)
		{
			b.untilBurst = 0.6f;
			s_bursts.push_back(Burst{ b.x, b.y, b.z + 3.0f, 28.0f });
		}
		if (TheTerrainLogic && TheTerrainLogic->isUnderwater(b.x, b.y))
		{
			b.burn = 0u; // (water boils, it does not melt)
			++it;
			continue;
		}
		const auto same = std::find_if(s_burns.begin(), s_burns.end(), [&b](const Burn &o) { return o.id == b.burn; });
		Burn next;
		if (same != s_burns.end())
		{
			Burn &now = *same;
			now.b[0] = b.x; now.b[1] = b.y; now.b[2] = b.z;
			now.ageB = 0.0f;
			now.wide = std::max(now.wide, b.wide);
			const float length = std::hypot(b.x - now.a[0], b.y - now.a[1]);
			if (length < 2.0f)
				now.ageA = 0.0f;
			if (length < std::max(now.wide * 1.6f, 14.0f))
			{
				++it;
				continue;
			}
		}
		next.a[0] = next.b[0] = b.x; next.a[1] = next.b[1] = b.y; next.a[2] = next.b[2] = b.z;
		next.wide = b.wide;
		next.seed = hash2(b.x, b.y);
		next.id = b.burn = s_nextBurn++;
		if (s_burns.size() >= kMostBurns)
			s_burns.erase(s_burns.begin());
		s_burns.push_back(next);
		++it;
	}
}

}

float Burn::heatA() const { return heatAfter(ageA); }
float Burn::heatB() const { return heatAfter(ageB); }
float Burn::burnt() const { return 1.0f - smooth(kBurnLife * 0.7f, kBurnLife, ageB); }

bool enabled()
{
	return TheGlobalData && !TheGlobalData->m_headless && TheGlobalData->isSuperweapons();
}

float strength()
{
	return static_cast<float>(TheGlobalData->getGraphicsStrength(GraphicsStrength::SUPERWEAPONS));
}

void beginNuclear()
{
	s_systemsBefore = newestSystem();
}

void endNuclear(const Coord3D &at, float reach)
{
	if (!enabled() || !canSee(at.x, at.y, at.z))
		return;
	if (s_nukes.size() >= 4u)
		s_nukes.erase(s_nukes.begin());
	Nuke n;
	n.x = at.x; n.y = at.y; n.z = at.z;
	n.reach = std::clamp(reach, 80.0f, 400.0f);
	n.seed = hash2(at.x, at.y);
	n.firstSystem = s_systemsBefore + 1u;
	n.lastSystem = newestSystem();
	s_nukes.push_back(n);
	s_bursts.push_back(Burst{ at.x, at.y, at.z + 6.0f, 240.0f });
}

void seeBeam(unsigned id, const float start[3], const float end[3], float radius)
{
	if (!enabled())
		return;
	const float height = start[2] - end[2];
	if (height < 150.0f || std::hypot(start[0] - end[0], start[1] - end[1]) > 0.25f * height)
		return;
	const float ground = groundAt(end[0], end[1], end[2]);
	if (std::fabs(end[2] - ground) > 25.0f)
		return;
	Beam &b = s_beams[id];
	b.x = end[0]; b.y = end[1]; b.z = ground;
	b.wide = std::clamp(5.0f + radius * 0.55f, 7.0f, 16.0f);
	b.unseen = 0.0f;
}

void update()
{
	const auto now = std::chrono::steady_clock::now();
	const float dt = s_haveLast ? std::clamp(std::chrono::duration<float>(now - s_last).count(), 0.0f, 0.25f) : 0.0f;
	s_last = now;
	s_haveLast = true;
	const UnsignedInt frame = TheGameLogic ? TheGameLogic->getFrame() : 0u;
	const bool another = !TheGlobalData || TheGlobalData->m_mapName != s_map || frame < s_frame;
	s_frame = frame;
	if (another)
		s_map = TheGlobalData ? TheGlobalData->m_mapName : AsciiString();
	if (another || !enabled())
	{
		forgetAll();
		return;
	}
	for (Nuke &n : s_nukes)
		n.age += dt;
	s_nukes.erase(std::remove_if(s_nukes.begin(), s_nukes.end(), [](const Nuke &n) { return n.age > kNukeCloudLife; }), s_nukes.end());
	for (Hit &h : s_hits)
		h.age += dt;
	s_hits.erase(std::remove_if(s_hits.begin(), s_hits.end(), [](const Hit &h) { return h.age > 6.0f; }), s_hits.end());
	for (Burn &b : s_burns)
	{
		b.ageA += dt;
		b.ageB += dt;
	}
	s_burns.erase(std::remove_if(s_burns.begin(), s_burns.end(), [](const Burn &b) { return b.ageB > kBurnLife; }), s_burns.end());
	followBeams(dt);
	followScuds(dt);
}

const std::vector<Nuke> &nukes() { return s_nukes; }
const std::vector<Burn> &burns() { return s_burns; }
const std::vector<Contact> &contacts() { return s_contacts; }
const std::vector<Hit> &scudHits() { return s_hits; }
std::vector<Burst> &pendingBursts() { return s_bursts; }

float flash()
{
	float most = 0.0f;
	if (!TheTacticalView || s_nukes.empty())
		return 0.0f;
	const Coord3D look = TheTacticalView->getPosition();
	for (const Nuke &n : s_nukes)
	{
		if (n.age > 4.0f)
			continue;
		const float bright = n.age < 0.3f ? smooth(0.0f, 0.06f, n.age) : std::exp(-(n.age - 0.3f) / 0.45f);
		const float away = std::hypot(n.x - look.x, n.y - look.y);
		most = std::max(most, 3.0f * bright * std::clamp(1.3f - away / 1200.0f, 0.0f, 1.0f));
	}
	return most * strength();
}

bool insideNuke(float x, float y)
{
	for (const Nuke &n : s_nukes)
		if (n.age < 5.0f && std::hypot(n.x - x, n.y - y) < n.reach)
			return true;
	return false;
}

float toxinSpread(float x, float y, float cloudAge)
{
	constexpr float kTime = 2.4f;
	if (cloudAge >= kTime)
		return 1.0f;
	for (const Hit &h : s_hits)
		if (std::hypot(h.x - x, h.y - y) < 90.0f)
		{
			const float left = 1.0f - cloudAge / kTime;
			return 1.0f - 0.7f * left * left;
		}
	return 1.0f;
}

bool isReplaced(ParticleSystem *ps)
{
	// (the cloud that stands in for them is a volume of smoke)
	if (!ps || s_nukes.empty() || !TheGlobalData->isVolumetricSmoke())
		return false;
	const unsigned id = static_cast<unsigned>(ps->getSystemID());
	for (const Nuke &n : s_nukes)
		if (id >= n.firstSystem && id <= n.lastSystem)
			return true;
	return false;
}

float spriteKeep(ParticleSystem *ps)
{
	if (!isReplaced(ps))
		return 1.0f;
	return (ps->getShaderType() == ParticleSystemInfo::ADDITIVE) ? 0.25f : 0.0f;
}

}
