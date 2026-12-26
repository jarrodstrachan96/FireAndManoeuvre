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
// FILE: W3DFireSources.cpp //////////////////////////////////////////////////////
// Fire & Manoeuvre: fire and smoke sources from the client particle systems (see header).
/////////////////////////////////////////////////////////////////////////////////

#include "W3DDevice/GameClient/W3DFireSources.h"
#include "W3DDevice/GameClient/FamSight.h"
#include "W3DDevice/GameClient/W3DStrikes.h"
#include "W3DDevice/GameClient/W3DCombatLights.h"
#include "W3DDevice/GameClient/W3DGroundDetail.h"

#include "Common/GlobalData.h"
#include "GameClient/ParticleSys.h"
#include "GameClient/Drawable.h"
#include "GameClient/GameClient.h"
#include "GameLogic/GameLogic.h"
#include "GameLogic/Object.h"
#include "GameLogic/TerrainLogic.h"
#include "GameLogic/PartitionManager.h"
#include "Common/Player.h"
#include "Common/PlayerList.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include "GraphicsDriver/FamLogs.h"
#include <unordered_map>
#include <string>
#include <cstdio>
#include <cstdlib>
#include <cctype>

namespace FamFireSources
{
namespace
{
std::vector<Source> s_sources;
std::vector<Flame> s_flames;
ScanCounts s_counts;
std::vector<DustPuff> s_dust;
std::vector<Gas> s_gases;
const size_t kMaxGases = 20u;
// The gas particle systems of the last scan, and which cloud each is part of.
struct GasSystem { UnsignedInt id; float x, y, z, radius, r, g, b, amount; };
std::vector<GasSystem> s_gasSystems;
std::unordered_map<UnsignedInt, size_t> s_gasOf;
// Every puff alive is drawn (the renderer takes 24): when they run out, trails wait rather than
// a puff still in view being dropped.
const size_t kMaxDust = 24u;
unsigned s_dustSerial = 0u;
FamSight::Match s_match;
std::chrono::steady_clock::time_point s_last;
bool s_haveLast = false;
float s_scanTimer = 0.0f;
unsigned s_scanCount = 0u;

// One particle system as last scanned: where it emits from and for how long it has stayed put.
struct Track
{
	float x = 0.0f, y = 0.0f, z = 0.0f;
	float still = 0.0f;      // seconds the emitter has not moved
	unsigned scan = 0u;      // last scan it was seen in
	// Dust: where this system last left a puff, and when.
	bool hasPuff = false;
	float puffX = 0.0f, puffY = 0.0f;
	float sincePuff = 0.0f;
	bool dust = false;       // its particles are the colours of earth and sand
	bool walker = false;     // a soldier raises it
	float loose = 1.0f;      // 0: he is on a road or a bridge, where there is nothing to raise
};
std::unordered_map<UnsignedInt, Track> s_tracks;

// A lasting, stationary fire or smoke emitter seen in this scan.
struct Emitter
{
	UnsignedInt id = 0u;
	float x = 0.0f, y = 0.0f, z = 0.0f;
	float fire = 0.0f, smoke = 0.0f;
	float spread = 0.0f;
	float greySum = 0.0f, greyW = 0.0f;
};

struct Cluster
{
	float ax = 0.0f, ay = 0.0f;           // first (oldest) member: what others group around
	float sx = 0.0f, sy = 0.0f, n = 0.0f; // plain average of member emitters
	float minZ = 1e9f;
	float fire = 0.0f, smoke = 0.0f;
	float spread = 0.0f;
	float greySum = 0.0f, greyW = 0.0f;
};

float hash2(float x, float y)
{
	const float h = std::sin(x * 12.9898f + y * 78.233f) * 43758.5453f;
	return h - std::floor(h);
}

// Dust by name: the game names its particle systems and textures for what they show.
std::unordered_map<const void *, bool> s_dustByName;

bool containsAny(const std::string &s, const char *const *words)
{
	for (; *words; ++words)
		if (s.find(*words) != std::string::npos)
			return true;
	return false;
}

// Toxins, anthrax, radiation and chemical sprays: never fire or smoke, whatever their colour
// (Anthrax Gamma's pink glow looked like flame and raised a burning smoke column over the unit).
std::unordered_map<const void *, bool> s_toxicByName;
bool toxicByName(ParticleSystem *ps)
{
	const ParticleSystemTemplate *t = ps->getTemplate();
	if (!t)
		return false;
	const auto it = s_toxicByName.find(t);
	if (it != s_toxicByName.end())
		return it->second;
	std::string text = std::string(t->getName().str()) + ' ' + ps->getParticleTypeName().str();
	for (char &c : text)
		c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
	static const char *const kToxic[] = { "tox", "anthrax", "poison", "chem", "radiat", "gamma",
		"acid", "contamin", "microwave", "laser", nullptr };
	const bool toxic = containsAny(text, kToxic);
	s_toxicByName.emplace(t, toxic);
	return toxic;
}

float groundAt(float x, float y, float fallback)
{
	return TheTerrainLogic ? TheTerrainLogic->getGroundHeight(x, y) : fallback;
}

// Of those, the ones that are a gas or a radiant haze, and the hue their pictures suggest (used
// when the particles themselves are white or grey).
struct GasName { bool gas; float r, g, b; };
std::unordered_map<const void *, GasName> s_gasByName;
const GasName &gasByName(ParticleSystem *ps)
{
	static const GasName kNone = { false, 0.0f, 0.0f, 0.0f };
	const ParticleSystemTemplate *t = ps->getTemplate();
	if (!t)
		return kNone;
	const auto it = s_gasByName.find(t);
	if (it != s_gasByName.end())
		return it->second;
	std::string text = std::string(t->getName().str()) + ' ' + ps->getParticleTypeName().str();
	for (char &c : text)
		c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
	static const char *const kGas[] = { "tox", "anthrax", "poison", "chem", "radiat", "gamma", "acid", "contamin", nullptr };
	static const char *const kNot[] = { "laser", "microwave", "trail", "muzzle", "flare", "spark", "light", nullptr };
	static const char *const kPink[] = { "gamma", "pink", "purple", nullptr };
	static const char *const kBlue[] = { "beta", "blue", nullptr };
	GasName n = { containsAny(text, kGas) && !containsAny(text, kNot), 0.5f, 1.0f, 0.18f };
	if (containsAny(text, kPink))
		n = { n.gas, 1.0f, 0.3f, 0.85f };
	else if (containsAny(text, kBlue))
		n = { n.gas, 0.3f, 0.65f, 1.0f };
	return s_gasByName.emplace(t, n).first->second;
}

// Where a gas system's particles are, how far they spread and how much there is of them.
void scanGas(ParticleSystem *ps)
{
	const GasName &name = gasByName(ps);
	if (!name.gas || s_gasSystems.size() >= 96u)
		return;
	const UnsignedInt count = ps->getParticleCount();
	if (!ps->getFirstParticle())
		return;
	const UnsignedInt stride = std::max(1u, count / 48u);
	const bool additive = ps->getShaderType() == ParticleSystemInfo::ADDITIVE;
	float w = 0.0f, x = 0.0f, y = 0.0f, z = 0.0f, xx = 0.0f, yy = 0.0f, size = 0.0f, area = 0.0f;
	float r = 0.0f, g = 0.0f, b = 0.0f;
	// Measured from the first particle: far across a map, squares of positions lose their detail.
	const Coord3D from = *ps->getFirstParticle()->getPosition();
	UnsignedInt i = 0u;
	for (Particle *p = ps->getFirstParticle(); p; p = p->m_systemNext, ++i)
	{
		if (i % stride != 0u)
			continue;
		const RGBColor *c = p->getColor();
		float cr = c->red, cg = c->green, cb = c->blue;
		const float mx = std::max(cr, std::max(cg, cb));
		if (mx > 1.5f) { cr /= 255.0f; cg /= 255.0f; cb /= 255.0f; }
		const float shown = additive ? std::max(cr, std::max(cg, cb)) : std::clamp(p->getAlpha(), 0.0f, 1.0f);
		const float s = std::clamp(p->getSize(), 0.5f, 60.0f);
		const float k = shown * s;
		if (k <= 1e-3f)
			continue;
		const Coord3D *pos = p->getPosition();
		w += k;
		const float px = pos->x - from.x, py = pos->y - from.y;
		x += px * k; y += py * k; z += pos->z * k;
		xx += px * px * k; yy += py * py * k;
		size += s * k;
		area += shown * s * s;
		r += cr * k; g += cg * k; b += cb * k;
	}
	if (w <= 1e-3f)
		return;
	x /= w; y /= w; z /= w; size /= w;
	const float spread = std::sqrt(std::max(xx / w - x * x, 0.0f) + std::max(yy / w - y * y, 0.0f));
	x += from.x; y += from.y;
	GasSystem s;
	s.id = static_cast<UnsignedInt>(ps->getSystemID());
	s.x = x; s.y = y;
	s.z = groundAt(x, y, z);
	if (z - s.z > 45.0f)
		return; // high up: a shell or an aircraft on its way, not a cloud on the ground
	s.radius = std::clamp(spread * 1.35f + size * 0.7f, 8.0f, 45.0f);
	s.amount = std::clamp(area * static_cast<float>(stride) * 1.2f / (s.radius * s.radius), 0.0f, 1.0f);
	if (s.amount < 0.08f)
		return;
	// Never where the player cannot see: gas would give away what is there.
	if (ThePartitionManager && ThePlayerList && ThePlayerList->getLocalPlayer())
	{
		Coord3D at;
		at.x = x; at.y = y; at.z = s.z;
		if (ThePartitionManager->getShroudStatusForPlayer(ThePlayerList->getLocalPlayer()->getPlayerIndex(), &at) != CELLSHROUD_CLEAR)
			return;
	}
	const float mx = std::max(r, std::max(g, b)), mn = std::min(r, std::min(g, b));
	if (mx <= 1e-4f || (mx - mn) / mx < 0.2f)
	{
		s.r = name.r; s.g = name.g; s.b = name.b;
	}
	else
	{
		// Its own hue, a little fuller (sprites are pale to survive being piled up).
		auto full = [&](float v) { const float n = (v - mn * 0.6f) / (mx - mn * 0.6f); return std::clamp(n, 0.0f, 1.0f); };
		s.r = full(r); s.g = full(g); s.b = full(b);
	}
	s_gasSystems.push_back(s);
}

// Systems lying together in one colour are one cloud (a pool of toxin has several); clouds are
// followed from one scan to the next.
void groupGases()
{
	std::sort(s_gasSystems.begin(), s_gasSystems.end(), [](const GasSystem &a, const GasSystem &b) { return a.id < b.id; });
	struct Group { float ax, ay, w, x, y, z, radius, r, g, b, amount; };
	std::vector<Group> groups;
	std::vector<size_t> member(s_gasSystems.size());
	for (size_t k = 0; k < s_gasSystems.size(); ++k)
	{
		const GasSystem &s = s_gasSystems[k];
		size_t into = groups.size();
		for (size_t j = 0; j < groups.size(); ++j)
		{
			const Group &q = groups[j];
			const float dx = q.ax - s.x, dy = q.ay - s.y, reach = std::max(12.0f, 0.55f * std::max(q.radius, s.radius));
			const float dr = q.r - s.r, dg = q.g - s.g, db = q.b - s.b;
			if (dx * dx + dy * dy < reach * reach && dr * dr + dg * dg + db * db < 0.35f)
			{
				into = j;
				break;
			}
		}
		const float w = s.amount * s.radius;
		if (into == groups.size())
			groups.push_back(Group{ s.x, s.y, w, s.x * w, s.y * w, s.z, s.radius, s.r, s.g, s.b, s.amount });
		else
		{
			Group &q = groups[into];
			q.w += w; q.x += s.x * w; q.y += s.y * w;
			q.radius = std::max(q.radius, s.radius);
			q.amount = 1.0f - (1.0f - q.amount) * (1.0f - s.amount);
		}
		member[k] = into;
	}
	for (Gas &q : s_gases)
	{
		q.seen = false;
		q.tAmount = 0.0f;
	}
	s_gasOf.clear();
	std::vector<size_t> cloudOf(groups.size(), static_cast<size_t>(-1));
	for (size_t j = 0; j < groups.size(); ++j)
	{
		const Group &q = groups[j];
		const float x = q.x / q.w, y = q.y / q.w;
		size_t best = s_gases.size();
		float bestD = 1e9f;
		for (size_t k = 0; k < s_gases.size(); ++k)
		{
			const Gas &c = s_gases[k];
			const float dx = c.tx - x, dy = c.ty - y, d = dx * dx + dy * dy, reach = std::max(25.0f, c.radius);
			const float dr = c.r - q.r, dg = c.g - q.g, db = c.b - q.b;
			if (!c.seen && d < reach * reach && d < bestD && dr * dr + dg * dg + db * db < 0.5f)
			{
				best = k;
				bestD = d;
			}
		}
		if (best == s_gases.size())
		{
			// (a cloud that has faded away makes room)
			for (size_t k = 0; k < s_gases.size() && best == s_gases.size(); ++k)
				if (!s_gases[k].seen && s_gases[k].amount < 0.01f)
					best = k;
			if (best == s_gases.size() && s_gases.size() >= kMaxGases)
				continue;
			Gas c;
			c.x = c.tx = x; c.y = c.ty = y; c.z = c.tz = q.z;
			c.radius = c.tr = q.radius;
			c.r = q.r; c.g = q.g; c.b = q.b;
			c.seed = hash2(x * 0.37f + 3.0f, y * 0.21f);
			if (best == s_gases.size())
				s_gases.push_back(c);
			else
				s_gases[best] = c;
		}
		Gas &c = s_gases[best];
		c.seen = true;
		c.tAmount = q.amount;
		// Pinned until it has really moved: the game blows its particles about, and the middle of
		// them wanders with it.
		const float dx = c.tx - x, dy = c.ty - y, still = 0.3f * c.radius;
		if (dx * dx + dy * dy > still * still)
		{
			c.tx = x; c.ty = y; c.tz = q.z;
		}
		if (std::fabs(c.tr - q.radius) > 0.15f * c.tr)
			c.tr = q.radius;
		cloudOf[j] = best;
	}
	for (size_t k = 0; k < s_gasSystems.size(); ++k)
		if (cloudOf[member[k]] != static_cast<size_t>(-1))
			s_gasOf[s_gasSystems[k].id] = cloudOf[member[k]];
}

void easeGases(float dt)
{
	const float in = 1.0f - std::exp(-dt / 0.5f), out = 1.0f - std::exp(-dt / 1.2f), move = 1.0f - std::exp(-dt / 0.5f);
	for (Gas &c : s_gases)
	{
		c.age += dt;
		c.amount += (c.tAmount - c.amount) * (c.tAmount > c.amount ? in : out);
		c.x += (c.tx - c.x) * move; c.y += (c.ty - c.y) * move; c.z += (c.tz - c.z) * move;
		c.radius += (c.tr - c.radius) * move;
	}
	// (from the end only: the scan's list of who belongs where counts positions)
	while (!s_gases.empty() && !s_gases.back().seen && s_gases.back().amount < 0.01f)
		s_gases.pop_back();
}

bool dustByName(ParticleSystem *ps)
{
	const ParticleSystemTemplate *t = ps->getTemplate();
	const void *key = t ? static_cast<const void *>(t) : static_cast<const void *>(ps);
	const auto it = s_dustByName.find(key);
	if (it != s_dustByName.end())
		return it->second;
	std::string text = t ? std::string(t->getName().str()) : std::string();
	text += ' ';
	text += ps->getParticleTypeName().str();
	for (char &c : text)
		c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
	// "Dirt bike" names a vehicle, not dirt (its exhaust is not dust).
	for (const char *bike : { "dirtbike", "dirt bike", "dirt_bike" })
		for (size_t at = text.find(bike); at != std::string::npos; at = text.find(bike))
			text.erase(at, 4);
	static const char *const kDust[] = { "dust", "dirt", "sand", "mud", "gravel", "kickup", "pebble", nullptr };
	static const char *const kNot[] = { "smoke", "fire", "flame", "water", "splash", "wake", "snow", "spark", "tox",
		"gas", "anthrax", "radiat", "steam", "ember", "exhaust", "muzzle", nullptr };
	const bool dust = containsAny(text, kDust) && !containsAny(text, kNot);
	if (t)
		s_dustByName.emplace(key, dust);
	return dust;
}

// What the scan made of each kind of particle system, once per kind, so the dust detection can
// be checked: ~/Library/Logs/FireAndManoeuvre/particle-systems.log (names and numbers only).
FILE *s_classLog = nullptr;
bool s_classLogTried = false;
std::unordered_map<const void *, bool> s_logged;

void logSystem(ParticleSystem *ps, const char *what, float r, float g, float b, bool moving)
{
	const ParticleSystemTemplate *t = ps->getTemplate();
	if (!t || s_logged.size() >= 600u || s_logged.count(t))
		return;
	s_logged.emplace(t, true);
	if (!s_classLogTried)
	{
		s_classLogTried = true;
		if (const std::string &dir = GeneralsX::Graphics::logFolder(); !dir.empty())
			s_classLog = std::fopen((dir + "/particle-systems.log").c_str(), "w");
	}
	if (!s_classLog)
		return;
	std::fprintf(s_classLog, "%-6s %-40s tex %-28s shader %d colour %.2f %.2f %.2f %s\n", what, t->getName().str(),
		ps->getParticleTypeName().str(), (int)ps->getShaderType(), r, g, b, moving ? "moving" : "still");
	std::fflush(s_classLog);
}

// Trails only take a free place; blasts may take the place of the most faded puff.
bool pushDust(DustPuff d, bool mayReplace)
{
	d.serial = ++s_dustSerial;
	if (s_dust.size() >= kMaxDust)
	{
		if (!mayReplace)
			return false;
		// The oldest puff (nearly gone) makes way.
		auto oldest = std::max_element(s_dust.begin(), s_dust.end(), [](const DustPuff &a, const DustPuff &b) {
			return a.age / a.life < b.age / b.life;
		});
		*oldest = d;
		return true;
	}
	s_dust.push_back(d);
	return true;
}

// The soldier whose feet raise this, if one does.
const Object *walkerOf(ParticleSystem *ps)
{
	const Object *obj = nullptr;
	if (ps->getAttachedDrawable() != INVALID_DRAWABLE_ID && TheGameClient)
	{
		const Drawable *d = TheGameClient->findDrawableByID(ps->getAttachedDrawable());
		obj = d ? d->getObject() : nullptr;
	}
	else if (ps->getAttachedObject() != INVALID_ID && TheGameLogic)
		obj = TheGameLogic->findObjectByID(ps->getAttachedObject());
	return obj && obj->isKindOf(KINDOF_INFANTRY) ? obj : nullptr;
}

// One look at every particle system: fire (additive, warm) and smoke (alpha-blended, grey).
//
// Sources are placed from where systems emit, never from where their particles are: the game
// blows smoke particles round in circles or back and forth (each system on its own phase), so
// their middle orbits the fire. Only emitters that have stayed put for a while count: missile
// and debris trails, burning vehicles on the move and one-off puffs never anchor a source.
void scan(std::vector<Cluster> &clusters, float interval)
{
	if (!TheParticleSystemManager)
		return;
	++s_scanCount;
	std::vector<Emitter> emitters;
	ParticleSystemManager::ParticleSystemList &list = TheParticleSystemManager->getAllParticleSystems();
	for (ParticleSystem *ps : list)
	{
		if (!ps || ps->getParticleCount() == 0 || FamStrikes::isReplaced(ps))
			continue;
		if (ps->m_particleType != ParticleSystemInfo::PARTICLE && ps->m_particleType != ParticleSystemInfo::VOLUME_PARTICLE)
		{
			++s_counts.otherType;
			continue;
		}
		const ParticleSystemInfo::ParticleShaderType shader = ps->getShaderType();
		const bool additive = shader == ParticleSystemInfo::ADDITIVE;
		const bool alpha = shader == ParticleSystemInfo::ALPHA || shader == ParticleSystemInfo::ALPHA_TEST;
		if (!additive && !alpha)
		{
			++s_counts.otherType;
			continue;
		}
		if (toxicByName(ps))
		{
			if (TheGlobalData->isGasClouds())
				scanGas(ps);
			++s_counts.otherType;
			continue;
		}
		Coord3D e;
		if (!ps->getEmitterWorldPosition(&e))
		{
			++s_counts.noPosition;
			continue;
		}
		if (additive)
			++s_counts.additive;
		else
			++s_counts.alpha;
		bool sawWarm = false;

		// Has this emitter stayed put?
		Track &tr = s_tracks[static_cast<UnsignedInt>(ps->getSystemID())];
		const bool fresh = (tr.scan == 0u);
		const float moved = std::sqrt((tr.x - e.x) * (tr.x - e.x) + (tr.y - e.y) * (tr.y - e.y) + (tr.z - e.z) * (tr.z - e.z));
		tr.still = (!fresh && moved < 1.5f) ? tr.still + interval : 0.0f;
		tr.x = e.x; tr.y = e.y; tr.z = e.z;
		tr.scan = s_scanCount;
		tr.sincePuff += interval;

		// Sample up to 48 particles of the system.
		const UnsignedInt count = ps->getParticleCount();
		const UnsignedInt stride = std::max(1u, count / 48u);
		float fire = 0.0f, smoke = 0.0f, greySum = 0.0f, greyW = 0.0f;
		float dustW = 0.0f, dustR = 0.0f, dustG = 0.0f, dustB = 0.0f, dustSize = 0.0f;
		float allR = 0.0f, allG = 0.0f, allB = 0.0f, allW = 0.0f;
		float addR = 0.0f, addG = 0.0f, addB = 0.0f;   // glow of additive particles, any colour
		const bool namedDust = alpha && dustByName(ps);
		float minX = 1e9f, maxX = -1e9f, minY = 1e9f, maxY = -1e9f;
		const Particle *newest = nullptr;
		UnsignedInt i = 0u;
		for (Particle *p = ps->getFirstParticle(); p; p = p->m_systemNext, ++i)
		{
			newest = p; // new particles go on the end
			if (i % stride != 0u)
				continue;
			const RGBColor *c = p->getColor();
			const float a = std::clamp(p->getAlpha(), 0.0f, 1.0f);
			const float size = std::clamp(p->getSize(), 0.5f, 80.0f);
			float r = c->red, g = c->green, b = c->blue;
			const float mx = std::max(r, std::max(g, b));
			if (mx > 1.5f) { r /= 255.0f; g /= 255.0f; b /= 255.0f; } // 0..255 colours
			const float lum = (r + g + b) * (1.0f / 3.0f);
			if (additive)
			{
				addR += r * size; addG += g * size; addB += b * size;
				// Flames: red/orange/yellow and bright enough to see.
				// (red to orange to yellow: blue stays low; pink, magenta and purple are not flame)
				const bool warm = r > 0.3f && r >= b * 1.25f && g <= r * 1.1f && b <= std::max(g * 0.85f, r * 0.3f);
				if (!warm)
					continue;
				sawWarm = true;
				fire += lum * size; // additive particles fade by colour, not alpha
				// The fire's width comes from its flames (they stay near the emitter).
				const Coord3D *pos = p->getPosition();
				minX = std::min(minX, pos->x); maxX = std::max(maxX, pos->x);
				minY = std::min(minY, pos->y); maxY = std::max(maxY, pos->y);
			}
			else
			{
				if (r > 0.6f && r >= b * 1.6f && g <= r * 0.9f && a > 0.3f)
					sawWarm = true; // orange and bright, though alpha blended
				const float sat = std::max(r, std::max(g, b)) - std::min(r, std::min(g, b));
				allR += r; allG += g; allB += b; allW += 1.0f;
				// Dust: named so, or the colours of earth and sand (warm, not bright red or orange).
				// (Dust textures often carry the brown themselves, with plain grey particles.)
				if (namedDust || (r - b > 0.07f && r >= g * 0.95f && g >= b && lum > 0.18f && sat < 0.55f))
				{
					const float w = a * size;
					dustW += w;
					dustR += r * w; dustG += g * w; dustB += b * w;
					dustSize += size * w;
					continue;
				}
				if (sat > 0.3f)
					continue; // coloured clouds (toxins, signals) are not smoke
				const float w = a * size;
				smoke += w;
				greySum += lum * w;
				greyW += w;
			}
		}
		if (sawWarm)
			++(additive ? s_counts.additiveWarm : s_counts.alphaWarm);
		// Combat lighting: a glowing exhaust riding on a missile or rocket lights its way.
		if (additive && addR + addG + addB > 1e-3f && FamCombat::enabled())
		{
			Drawable *owner = nullptr;
			if (ps->getAttachedDrawable() != INVALID_DRAWABLE_ID && TheGameClient)
				owner = TheGameClient->findDrawableByID(ps->getAttachedDrawable());
			else if (ps->getAttachedObject() != INVALID_ID && TheGameLogic)
			{
				Object *o = TheGameLogic->findObjectByID(ps->getAttachedObject());
				owner = o ? o->getDrawable() : nullptr;
			}
			if (owner && owner->isKindOf(KINDOF_PROJECTILE))
				FamCombat::noteExhaust(static_cast<unsigned>(owner->getID()), addR, addG, addB);
		}
		// Dust: puffs are left in the world where the emitter passes (a moving vehicle leaves a
		// trail that stays put and drifts on the wind) or, at a still emitter, for its first
		// few seconds (a blast or a collapse; a lasting dust source would only fog the map).
		{
			const float n = std::max(allW, 1.0f);
			const bool isDust = dustW > 1e-3f && dustW >= smoke && fire <= 1e-3f;
			logSystem(ps, isDust ? (namedDust ? "DUST" : "dust~") : (fire > 1e-3f ? "fire" : (smoke > 1e-3f ? "smoke" : "other")),
				allR / n, allG / n, allB / n, moved > 0.8f);
		}
		tr.dust = dustW > 1e-3f && dustW >= smoke && fire <= 1e-3f;
		// GeneralsX @tweak Jarrod Strachan 25/12/2026 A soldier's feet raise a wisp, not the cloud behind a truck, and none on a road.
		if (tr.dust)
		{
			const Object *walker = walkerOf(ps);
			tr.walker = walker != nullptr;
			const float loose = walker && (walker->getLayer() != LAYER_GROUND || FamGround::pavedAt(e.x, e.y)) ? 0.0f : 1.0f;
			tr.loose = fresh ? loose : tr.loose + std::clamp(loose - tr.loose, -interval / 0.3f, interval / 0.3f);
		}
		if (tr.dust && (!tr.walker || tr.loose > 0.5f))
		{
			const bool emitting = newest && newest->getElapsedFrames() <= 5u;
			const float ground = groundAt(e.x, e.y, e.z);
			if (emitting && e.z - ground < 40.0f)
			{
				const float size = dustSize / dustW;
				// A trail is a handful of big, overlapping puffs (about seven alive at a time
				// whatever the speed): a fast vehicle spaces them further apart and makes them
				// bigger, so they still read as one cloud and never run out.
				const float life = tr.walker ? 1.3f : 3.0f;
				const float speed = moved / interval;
				const float spacing = std::clamp(std::max(size * 0.9f, speed * life / 7.0f), 5.0f, 40.0f);
				const float radius = tr.walker ? std::clamp(size * 0.5f, 1.5f, 3.0f) : std::clamp(std::max(size * 1.3f, spacing * 0.95f), 6.0f, 32.0f);
				const float dx = e.x - tr.puffX, dy = e.y - tr.puffY;
				const bool movingOn = moved > 0.8f && (!tr.hasPuff || dx * dx + dy * dy >= spacing * spacing);
				const bool stillBurst = moved <= 0.8f && tr.still < 4.0f && tr.sincePuff >= 0.7f;
				if (tr.walker ? movingOn && s_dust.size() < kMaxDust / 2u : movingOn || stillBurst) // (vehicles and blasts need the places more)
				{
					const float cr = dustR / dustW, cg = dustG / dustW, cb = dustB / dustW;
					DustPuff d;
					d.x = e.x; d.y = e.y; d.z = ground;
					d.radius = radius;
					d.life = movingOn ? life : 4.5f;
					d.seed = hash2(e.x * 0.31f + (float)s_scanCount, e.y * 0.17f);
					d.amount = std::clamp(dustW * (float)stride / 40.0f, 0.25f, 1.2f) * (tr.walker ? 0.3f : 1.0f);
					d.earth = std::clamp((cr - cb) * 3.0f, 0.3f, 1.0f);
					d.darkness = std::clamp(1.0f - (cr + cg + cb) * 0.6f, 0.0f, 0.7f);
					if (!pushDust(d, false))
						continue; // full: no puff this time (try again next scan)
					tr.hasPuff = true;
					tr.puffX = e.x; tr.puffY = e.y;
					tr.sincePuff = 0.0f;
				}
			}
		}
		if (tr.dust)
			continue; // dust is not smoke
		// Any flame, still or moving, also gives a little light of its own.
		if (fire > 1e-3f && s_flames.size() < 96u)
		{
			const float amount = std::clamp(fire * (float)stride / 60.0f, 0.0f, 1.0f);
			if (amount > 0.01f)
				s_flames.push_back(Flame{ static_cast<unsigned>(ps->getSystemID()), e.x, e.y, e.z, amount });
		}
		if (tr.still < 1.5f)
			continue;
		if (fire + smoke <= 1e-3f)
			continue;
		Emitter em;
		em.id = static_cast<UnsignedInt>(ps->getSystemID());
		em.x = e.x; em.y = e.y; em.z = e.z;
		em.fire = fire * (float)stride;
		em.smoke = smoke * (float)stride;
		em.spread = (maxX >= minX) ? std::min(0.5f * std::max(maxX - minX, maxY - minY), 40.0f) : 0.0f;
		em.greySum = greySum; em.greyW = greyW;
		emitters.push_back(em);
	}
	// Forget systems that are gone.
	for (auto it = s_tracks.begin(); it != s_tracks.end();)
		it = (it->second.scan != s_scanCount) ? s_tracks.erase(it) : std::next(it);

	// Group neighbouring emitters (one burning building has several), oldest first so the
	// grouping is the same from one scan to the next.
	std::sort(emitters.begin(), emitters.end(), [](const Emitter &a, const Emitter &b) { return a.id < b.id; });
	for (const Emitter &em : emitters)
	{
		Cluster *into = nullptr;
		for (Cluster &k : clusters)
		{
			if ((k.ax - em.x) * (k.ax - em.x) + (k.ay - em.y) * (k.ay - em.y) < 35.0f * 35.0f)
			{
				into = &k;
				break;
			}
		}
		if (!into)
		{
			clusters.emplace_back();
			into = &clusters.back();
			into->ax = em.x;
			into->ay = em.y;
		}
		into->sx += em.x; into->sy += em.y; into->n += 1.0f;
		into->minZ = std::min(into->minZ, em.z);
		into->fire += em.fire;
		into->smoke += em.smoke;
		into->spread = std::max(into->spread, em.spread);
		into->greySum += em.greySum; into->greyW += em.greyW;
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

	const bool wanted = TheGlobalData && (TheGlobalData->isVolumetricSmoke() || TheGlobalData->isFireLights() ||
		TheGlobalData->isDustDebris() || TheGlobalData->isWorldReactions() || TheGlobalData->isGasClouds());
	if (s_match.isAnother() || !wanted)
	{
		s_sources.clear();
		s_flames.clear();
		s_tracks.clear();
		s_dust.clear();
		s_gases.clear();
		s_gasOf.clear();
		if (!wanted)
			return;
	}

	s_scanTimer -= dt;
	if (s_scanTimer <= 0.0f)
	{
		const float interval = 0.1f;
		s_scanTimer = interval;
		std::vector<Cluster> clusters;
		s_flames.clear();
		s_counts = ScanCounts();
		s_gasSystems.clear();
		scan(clusters, interval);
		groupGases();
		for (Source &s : s_sources)
		{
			s.seen = false;
			s.targetFire = 0.0f;
			s.targetSmoke = 0.0f;
		}
		for (const Cluster &k : clusters)
		{
			const float cx = k.sx / k.n, cy = k.sy / k.n;
			const float fire = std::min(k.fire / 120.0f, 3.0f);
			const float smoke = std::min(k.smoke / 160.0f, 3.0f);
			if (fire < 0.05f && smoke < 0.08f)
				continue;
			// The base sits on the ground under the emitters (a fire on a roof stays up there).
			float baseZ = k.minZ;
			if (TheTerrainLogic)
			{
				const float ground = TheTerrainLogic->getGroundHeight(cx, cy);
				if (baseZ - ground < 25.0f)
					baseZ = ground;
			}
			Source *best = nullptr;
			float bestD = 40.0f * 40.0f;
			for (Source &s : s_sources)
			{
				const float d = (s.x - cx) * (s.x - cx) + (s.y - cy) * (s.y - cy);
				if (d < bestD && !s.seen)
				{
					bestD = d;
					best = &s;
				}
			}
			if (!best)
			{
				if (s_sources.size() >= 48u)
					continue;
				s_sources.emplace_back();
				best = &s_sources.back();
				best->x = best->targetX = cx;
				best->y = best->targetY = cy;
				best->z = best->targetZ = baseZ;
				best->targetDarkness = best->darkness;
				best->spread = std::max(k.spread, 4.0f);
				best->seed = hash2(cx * 0.37f, cy * 0.21f);
			}
			best->seen = true;
			best->targetFire = fire;
			best->targetSmoke = smoke;
			// The anchor stays pinned; it only moves when the fire itself has really moved (its
			// emitters came and went by more than a few metres), and then glides there.
			const float shift = std::sqrt((best->targetX - cx) * (best->targetX - cx) + (best->targetY - cy) * (best->targetY - cy));
			if (shift > 15.0f)
			{
				best->targetX = cx;
				best->targetY = cy;
			}
			if (std::fabs(best->targetZ - baseZ) > 6.0f)
				best->targetZ = baseZ;
			best->targetSpread = std::max(k.spread, 4.0f);
			if (k.greyW > 1e-3f)
				best->targetDarkness = std::clamp(1.2f - 1.4f * (k.greySum / k.greyW), 0.0f, 1.0f);
		}
	}

	easeGases(dt);
	// Smooth: flames grow and die over a fraction of a second, smoke over a few seconds.
	const float kf = 1.0f - std::exp(-dt / 0.6f);
	const float ks = 1.0f - std::exp(-dt / 2.5f);
	const float kp = 1.0f - std::exp(-dt / 2.0f);  // a pinned anchor glides to a new spot
	const float kz = 1.0f - std::exp(-dt / 1.5f);  // size and colour: slow, they are noisy
	for (Source &s : s_sources)
	{
		s.x += (s.targetX - s.x) * kp;
		s.y += (s.targetY - s.y) * kp;
		s.z += (s.targetZ - s.z) * kp;
		s.vx = 0.0f; // sources are stationary by construction
		s.vy = 0.0f;
		s.spread += (s.targetSpread - s.spread) * kz;
		s.darkness += (s.targetDarkness - s.darkness) * kz;
		s.fire += (s.targetFire - s.fire) * kf;
		s.smoke += (s.targetSmoke - s.smoke) * ks;
		s.age += dt;
		// Column weight: 4+ s of real flame, or 7+ s of steady smoke.
		s.burnTime = std::clamp(s.burnTime + ((s.fire > 0.12f) ? dt : -0.5f * dt), 0.0f, 12.0f);
		s.steadyTime = (s.smoke > 0.3f) ? std::min(s.steadyTime + dt, 12.0f) : std::max(s.steadyTime - 2.0f * dt, 0.0f);
		const auto ramp = [](float v, float a, float b) {
			const float t = std::clamp((v - a) / (b - a), 0.0f, 1.0f);
			return t * t * (3.0f - 2.0f * t);
		};
		const float want = std::max(ramp(s.burnTime, 3.0f, 5.0f), ramp(s.steadyTime, 6.0f, 9.0f));
		s.column += (want - s.column) * (1.0f - std::exp(-dt / 1.5f));
	}
	s_sources.erase(std::remove_if(s_sources.begin(), s_sources.end(), [](const Source &s) {
		return !s.seen && s.fire < 0.01f && s.smoke < 0.01f;
	}), s_sources.end());

	// Dust ages; thrown dust slides out and slows down.
	const float kd = std::exp(-dt / 0.7f);
	for (DustPuff &d : s_dust)
	{
		d.age += dt;
		d.x += d.vx * dt;
		d.y += d.vy * dt;
		d.vx *= kd;
		d.vy *= kd;
	}
	s_dust.erase(std::remove_if(s_dust.begin(), s_dust.end(), [](const DustPuff &d) { return d.age >= d.life; }), s_dust.end());
}

std::vector<DustPuff> &dustPuffs()
{
	return s_dust;
}

const std::vector<Gas> &gases()
{
	return s_gases;
}

float gasSpriteKeep(ParticleSystem *ps, float *groundZ)
{
	if (!ps || s_gasOf.empty() || !TheGlobalData || !TheGlobalData->isGasClouds())
		return 1.0f;
	const auto it = s_gasOf.find(static_cast<UnsignedInt>(ps->getSystemID()));
	if (it == s_gasOf.end() || it->second >= s_gases.size())
		return 1.0f;
	// The cloud gives the gas its body; the sprites only a trace, or they lie flat over it.
	const Gas &c = s_gases[it->second];
	if (groundZ)
		*groundZ = c.z;
	const float there = c.tAmount > 1e-3f ? std::clamp(c.amount / c.tAmount, 0.0f, 1.0f) : 1.0f;
	return 1.0f - 0.88f * there;
}

bool isDustSystem(ParticleSystem *ps)
{
	if (!ps)
		return false;
	if (ps->getShaderType() == ParticleSystemInfo::ALPHA && dustByName(ps))
		return true;
	const auto it = s_tracks.find(static_cast<UnsignedInt>(ps->getSystemID()));
	return it != s_tracks.end() && it->second.dust;
}

float dustSpriteKeep(ParticleSystem *ps, float *groundZ)
{
	if (!TheGlobalData || !TheGlobalData->isDustDebris() || !isDustSystem(ps))
		return 1.0f;
	Coord3D e;
	if (!ps->getEmitterWorldPosition(&e))
		return 1.0f; // no volume can stand in for it
	if (groundZ)
		*groundZ = groundAt(e.x, e.y, e.z);
	const auto it = s_tracks.find(static_cast<UnsignedInt>(ps->getSystemID()));
	if (it != s_tracks.end() && it->second.walker)
		return 0.2f * it->second.loose;
	// The volume gives the dust its body; the sprites keep a little grain on top.
	return 0.4f;
}

void addBlastDust(float x, float y, float ground, float reach)
{
	// A ring of dust thrown out along the ground, and a thick puff where the blast hit.
	const float seed = hash2(x * 0.13f + reach, y * 0.29f);
	DustPuff c;
	c.x = x; c.y = y; c.z = ground;
	c.radius = std::clamp(reach * 0.2f, 8.0f, 28.0f);
	c.life = std::clamp(5.0f + reach * 0.02f, 5.0f, 8.0f);
	c.seed = seed;
	c.amount = 1.0f;
	c.earth = 0.85f;
	c.darkness = 0.35f;
	pushDust(c, true);
	const int ring = (reach >= 60.0f) ? 6 : 4;
	for (int k = 0; k < ring; ++k)
	{
		const float ang = (k + 0.5f * seed) * (6.2831853f / ring) + seed * 3.0f;
		const float cs = std::cos(ang), sn = std::sin(ang);
		DustPuff d = c;
		d.x = x + cs * reach * 0.12f;
		d.y = y + sn * reach * 0.12f;
		d.z = groundAt(d.x, d.y, ground);
		d.vx = cs * reach * 0.9f;
		d.vy = sn * reach * 0.9f;
		d.radius = std::clamp(reach * 0.14f, 6.0f, 20.0f);
		d.life = c.life * 0.8f;
		d.seed = hash2(seed * 17.0f + k, (float)k * 0.61f);
		d.amount = 0.8f;
		pushDust(d, true);
	}
}

void addWaterSpray(float x, float y, float waterZ, float reach)
{
	// A column of white water that shoots up and falls back, and a few smaller bursts round it.
	const float seed = hash2(x * 0.17f - reach, y * 0.23f);
	DustPuff c;
	c.x = x; c.y = y; c.z = waterZ;
	c.radius = std::clamp(reach * 0.16f, 6.0f, 24.0f);
	c.life = std::clamp(2.2f + reach * 0.006f, 2.2f, 3.2f);
	c.seed = seed;
	c.amount = 1.0f;
	c.earth = -1.0f;
	c.darkness = 0.0f;
	pushDust(c, true);
	if (reach < 40.0f)
		return;
	for (int k = 0; k < 3; ++k)
	{
		const float ang = (k + seed) * (6.2831853f / 3.0f);
		DustPuff d = c;
		d.x = x + std::cos(ang) * c.radius * 0.9f;
		d.y = y + std::sin(ang) * c.radius * 0.9f;
		d.vx = std::cos(ang) * reach * 0.25f;
		d.vy = std::sin(ang) * reach * 0.25f;
		d.radius = c.radius * 0.6f;
		d.life = c.life * 0.8f;
		d.seed = hash2(seed * 13.0f + k, (float)k * 0.37f);
		d.amount = 0.75f;
		pushDust(d, true);
	}
}

const ScanCounts &scanCounts()
{
	return s_counts;
}

const std::vector<Flame> &flames()
{
	return s_flames;
}

const std::vector<Source> &sources()
{
	return s_sources;
}

}
