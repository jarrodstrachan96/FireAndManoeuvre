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
// FILE: W3DEnvironment.cpp /////////////////////////////////////////////////////
// Fire & Manoeuvre: the day/night cycle and dynamic weather (see W3DEnvironment.h).
/////////////////////////////////////////////////////////////////////////////////

#include "W3DDevice/GameClient/W3DEnvironment.h"
#include "W3DDevice/GameClient/W3DDebugMenu.h"

#include "Common/GameCommon.h"
#include "Common/GlobalData.h"
#include "Common/GraphicsStrength.h"
#include "GameClient/Display.h"
#include "GameClient/Snow.h"
#include "GameLogic/GameLogic.h"
#include "GameNetwork/GameInfo.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <vector>

namespace FamEnvironment
{
namespace
{

using TL = GlobalData::TerrainLighting;

struct LightSet
{
	TL terrain[MAX_GLOBAL_LIGHTS];
	TL objects[MAX_GLOBAL_LIGHTS];
};

enum Key { KEY_MORNING = 0, KEY_AFTERNOON, KEY_EVENING, KEY_NIGHT, KEY_COUNT };

// Where each key sits in the cycle (0..1) and how long it holds before blending on.
// Night spans roughly a third of the cycle; the full day (afternoon) is the longest hold.
const float kKeyCentre[KEY_COUNT] = { 0.02f, 0.24f, 0.52f, 0.74f };
const float kKeyHold[KEY_COUNT]   = { 0.03f, 0.10f, 0.03f, 0.10f };
const float kBaseDayLength = 1200.0f;   // seconds of match time per full cycle at 100%

State s_state;

// The map's own lighting, as loaded, and the keys the cycle blends between.
bool s_haveMap = false;
AsciiString s_mapName;
TimeOfDay s_nativeTod = TIME_OF_DAY_AFTERNOON;
LightSet s_original[TIME_OF_DAY_COUNT];
LightSet s_keys[KEY_COUNT];
bool s_written = false;
LightSet s_lastWritten;
std::chrono::steady_clock::time_point s_lastApply;

// Weather schedule (deterministic from the map name and the match clock).
struct Segment { float start; int type; };
std::vector<Segment> s_segments;
unsigned s_seed = 0u;
float s_lastSeconds = -1.0f;

float sat(float x) { return std::clamp(x, 0.0f, 1.0f); }
float smooth(float x) { x = sat(x); return x * x * (3.0f - 2.0f * x); }
float luma(const RGBColor &c) { return 0.2126f * c.red + 0.7152f * c.green + 0.0722f * c.blue; }

float hash01(unsigned a, unsigned b)
{
	unsigned h = a * 0x9E3779B1u ^ (b + 0x7F4A7C15u + (a << 6) + (a >> 2));
	h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
	return static_cast<float>(h & 0xFFFFFFu) / 16777216.0f;
}

unsigned hashString(const AsciiString &s)
{
	unsigned h = 2166136261u;
	for (const char *p = s.str(); p && *p; ++p)
	{
		h ^= static_cast<unsigned char>(*p >= 'A' && *p <= 'Z' ? *p + 32 : *p);
		h *= 16777619u;
	}
	return h;
}

// GeneralsX @feature Jarrod Strachan 25/12/2026 The time of day and the weather picked for the match, if it was
// set up with any (skirmish, network and their replays). Among several people nothing of this player's own
// settings changes them, so that all see the same at the same moment; alone, the main switch still brings
// the original look back.
struct Rules
{
	const GameInfo *game = nullptr;
	bool shared = false;
	bool on = false;
};

Rules matchRules()
{
	Rules r;
	const Int mode = TheGameLogic ? TheGameLogic->getGameMode() : GAME_NONE;
	if (TheGameInfo == nullptr || (mode != GAME_SKIRMISH && mode != GAME_LAN && mode != GAME_INTERNET && mode != GAME_REPLAY))
		return r;
	r.game = TheGameInfo;
	r.shared = mode == GAME_LAN || mode == GAME_INTERNET;
	r.on = r.shared || (TheGlobalData && TheGlobalData->isRedesign());
	return r;
}

float strength(int id)
{
	return TheGlobalData ? static_cast<float>(TheGlobalData->m_graphicsStrength[id]) / 100.0f : 1.0f;
}

bool sameLight(const TL &a, const TL &b)
{
	return std::memcmp(&a, &b, sizeof(TL)) == 0;
}

bool sameSet(const LightSet &a, const LightSet &b)
{
	for (int i = 0; i < MAX_GLOBAL_LIGHTS; ++i)
		if (!sameLight(a.terrain[i], b.terrain[i]) || !sameLight(a.objects[i], b.objects[i]))
			return false;
	return true;
}

LightSet readSlot(TimeOfDay tod)
{
	LightSet s;
	for (int i = 0; i < MAX_GLOBAL_LIGHTS; ++i)
	{
		s.terrain[i] = TheGlobalData->m_terrainLighting[tod][i];
		s.objects[i] = TheGlobalData->m_terrainObjectsLighting[tod][i];
	}
	return s;
}

void writeSlot(TimeOfDay tod, const LightSet &s)
{
	for (int i = 0; i < MAX_GLOBAL_LIGHTS; ++i)
	{
		TheWritableGlobalData->m_terrainLighting[tod][i] = s.terrain[i];
		TheWritableGlobalData->m_terrainObjectsLighting[tod][i] = s.objects[i];
		TheWritableGlobalData->m_terrainAmbient[i] = s.terrain[i].ambient;
		TheWritableGlobalData->m_terrainDiffuse[i] = s.terrain[i].diffuse;
		TheWritableGlobalData->m_terrainLightPos[i] = s.terrain[i].lightPos;
	}
}

// Rotate a light direction (the way the light travels, z down) about the vertical and
// set its elevation above the horizon.
Coord3D turnLight(const Coord3D &d, float turn, float elevationScale, float minElevation)
{
	const float h = std::sqrt(d.x * d.x + d.y * d.y);
	float elev = std::atan2(-d.z, std::max(h, 1e-4f));
	const float az = (h > 1e-4f) ? std::atan2(d.y, d.x) : 0.7f;
	elev = std::max(minElevation, elev * elevationScale);
	Coord3D r;
	r.x = std::cos(elev) * std::cos(az + turn);
	r.y = std::cos(elev) * std::sin(az + turn);
	r.z = -std::sin(elev);
	return r;
}

RGBColor tint(const RGBColor &c, float r, float g, float b)
{
	RGBColor o;
	o.red = std::clamp(c.red * r, 0.0f, 2.0f);
	o.green = std::clamp(c.green * g, 0.0f, 2.0f);
	o.blue = std::clamp(c.blue * b, 0.0f, 2.0f);
	return o;
}

// A plausible morning, evening or night from the map's daylight, for maps whose other
// times of day were never set up.
LightSet synthesise(Key key, const LightSet &day)
{
	struct Look { float dr, dg, db, ar, ag, ab, turn, elevScale, minElev; };
	static const Look kLooks[KEY_COUNT] = {
		{ 1.02f, 0.88f, 0.72f, 0.90f, 0.90f, 1.00f, -1.0f, 0.55f, 0.25f }, // morning: low, warm
		{ 1.00f, 1.00f, 1.00f, 1.00f, 1.00f, 1.00f,  0.0f, 1.00f, 0.00f }, // afternoon
		{ 1.05f, 0.70f, 0.45f, 0.85f, 0.78f, 0.85f,  1.0f, 0.50f, 0.22f }, // evening: low, golden
		{ 0.40f, 0.48f, 0.72f, 0.62f, 0.70f, 0.95f,  2.6f, 0.85f, 0.50f }, // night: blue moonlight
	};
	const Look &l = kLooks[key];
	LightSet s = day;
	for (int i = 0; i < MAX_GLOBAL_LIGHTS; ++i)
	{
		TL *sets[2] = { &s.terrain[i], &s.objects[i] };
		for (TL *t : sets)
		{
			t->diffuse = tint(t->diffuse, l.dr, l.dg, l.db);
			t->ambient = tint(t->ambient, l.ar, l.ag, l.ab);
			t->lightPos = turnLight(t->lightPos, l.turn, l.elevScale, l.minElev);
		}
	}
	return s;
}

float setLuma(const LightSet &s)
{
	return luma(s.terrain[0].diffuse) + luma(s.terrain[0].ambient);
}

bool usableDirection(const LightSet &s)
{
	return s.terrain[0].lightPos.z < -0.05f && s.objects[0].lightPos.z < -0.05f;
}

void buildKeys()
{
	const int nativeKey = static_cast<int>(s_nativeTod) - static_cast<int>(TIME_OF_DAY_FIRST);
	// Daylight reference: the map's afternoon when it looks like daylight, else its own time.
	const LightSet &afternoon = s_original[TIME_OF_DAY_AFTERNOON];
	const LightSet &native = s_original[s_nativeTod];
	LightSet day = (usableDirection(afternoon) && setLuma(afternoon) >= 0.25f) ? afternoon : native;
	if (s_nativeTod == TIME_OF_DAY_NIGHT && !(usableDirection(afternoon) && setLuma(afternoon) > setLuma(native) * 1.3f))
	{
		day = synthesise(KEY_AFTERNOON, native);
		for (int i = 0; i < MAX_GLOBAL_LIGHTS; ++i)
		{
			day.terrain[i].diffuse = tint(native.terrain[i].diffuse, 2.6f, 2.4f, 1.7f);
			day.terrain[i].ambient = tint(native.terrain[i].ambient, 2.0f, 1.9f, 1.5f);
			day.objects[i].diffuse = tint(native.objects[i].diffuse, 2.6f, 2.4f, 1.7f);
			day.objects[i].ambient = tint(native.objects[i].ambient, 2.0f, 1.9f, 1.5f);
			day.terrain[i].lightPos = turnLight(native.terrain[i].lightPos, -2.6f, 1.0f, 0.75f);
			day.objects[i].lightPos = turnLight(native.objects[i].lightPos, -2.6f, 1.0f, 0.75f);
		}
	}
	const float dayLuma = setLuma(day);
	for (int k = 0; k < KEY_COUNT; ++k)
	{
		const TimeOfDay tod = static_cast<TimeOfDay>(k + TIME_OF_DAY_FIRST);
		const LightSet &cand = s_original[tod];
		if (k == nativeKey)
		{
			s_keys[k] = cand; // the match starts looking exactly as the map was made
			continue;
		}
		bool ok = usableDirection(cand) && setLuma(cand) > 0.02f;
		if (ok && k != KEY_AFTERNOON && sameSet(cand, day))
			ok = false; // never set up: a copy of the daylight
		if (ok && k == KEY_NIGHT)
			ok = setLuma(cand) < dayLuma * 0.75f && setLuma(cand) >= dayLuma * 0.18f;
		if (ok && (k == KEY_MORNING || k == KEY_EVENING))
			ok = setLuma(cand) >= dayLuma * 0.3f;
		s_keys[k] = ok ? cand : (k == KEY_AFTERNOON ? day : synthesise(static_cast<Key>(k), day));
	}
}

TL blend(const TL &a, const TL &b, float t)
{
	TL o;
	o.ambient.red = a.ambient.red + (b.ambient.red - a.ambient.red) * t;
	o.ambient.green = a.ambient.green + (b.ambient.green - a.ambient.green) * t;
	o.ambient.blue = a.ambient.blue + (b.ambient.blue - a.ambient.blue) * t;
	o.diffuse.red = a.diffuse.red + (b.diffuse.red - a.diffuse.red) * t;
	o.diffuse.green = a.diffuse.green + (b.diffuse.green - a.diffuse.green) * t;
	o.diffuse.blue = a.diffuse.blue + (b.diffuse.blue - a.diffuse.blue) * t;
	Coord3D d;
	d.x = a.lightPos.x + (b.lightPos.x - a.lightPos.x) * t;
	d.y = a.lightPos.y + (b.lightPos.y - a.lightPos.y) * t;
	d.z = a.lightPos.z + (b.lightPos.z - a.lightPos.z) * t;
	const float len = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
	if (len > 0.2f)
	{
		d.x /= len; d.y /= len; d.z /= len;
		o.lightPos = d;
	}
	else
	{
		o.lightPos = (t < 0.5f) ? a.lightPos : b.lightPos; // nearly opposite: no sensible midpoint
	}
	return o;
}

LightSet blendSet(const LightSet &a, const LightSet &b, float t)
{
	LightSet o;
	for (int i = 0; i < MAX_GLOBAL_LIGHTS; ++i)
	{
		o.terrain[i] = blend(a.terrain[i], b.terrain[i], t);
		o.objects[i] = blend(a.objects[i], b.objects[i], t);
	}
	return o;
}

// How high the sun stands at each key (sine of its angle; below 0 it has set).
const float kSunHeight[KEY_COUNT] = { 0.35f, 0.80f, 0.17f, -0.30f };

// Lighting at a point of the cycle; also returns how much of it is night and the sun's height.
LightSet cycleLight(float phase, float &night, float &sunHeight)
{
	float t = phase;
	const float origin = kKeyCentre[0] - kKeyHold[0];
	while (t < origin) t += 1.0f;
	while (t >= origin + 1.0f) t -= 1.0f;
	for (int i = 0; i < KEY_COUNT; ++i)
	{
		const int j = (i + 1) % KEY_COUNT;
		const float start = kKeyCentre[i] - kKeyHold[i];
		const float end = kKeyCentre[i] + kKeyHold[i];
		const float next = kKeyCentre[j] - kKeyHold[j] + (j == 0 ? 1.0f : 0.0f);
		auto nightOf = [](int k) { return k == KEY_NIGHT ? 1.0f : (k == KEY_EVENING ? 0.25f : 0.0f); };
		if (t >= start && t <= end)
		{
			night = nightOf(i);
			sunHeight = kSunHeight[i];
			return s_keys[i];
		}
		if (t > end && t < next)
		{
			const float f = smooth((t - end) / (next - end));
			night = nightOf(i) + (nightOf(j) - nightOf(i)) * f;
			sunHeight = kSunHeight[i] + (kSunHeight[j] - kSunHeight[i]) * f;
			return blendSet(s_keys[i], s_keys[j], f);
		}
	}
	night = 0.0f;
	sunHeight = kSunHeight[KEY_AFTERNOON];
	return s_keys[KEY_AFTERNOON];
}

// Clouds dim the sun and flatten the light.
void applyOvercast(LightSet &s, float overcast)
{
	if (overcast <= 0.0f)
		return;
	const float keep = 1.0f - 0.6f * overcast;
	for (int i = 0; i < MAX_GLOBAL_LIGHTS; ++i)
	{
		TL *sets[2] = { &s.terrain[i], &s.objects[i] };
		for (TL *t : sets)
		{
			t->diffuse = tint(t->diffuse, keep, keep, keep);
			const float g = luma(t->ambient) * (1.0f + 0.2f * overcast);
			const float d = 0.35f * overcast;
			t->ambient.red = (t->ambient.red * (1.0f + 0.2f * overcast)) * (1.0f - d) + g * d;
			t->ambient.green = (t->ambient.green * (1.0f + 0.2f * overcast)) * (1.0f - d) + g * d;
			t->ambient.blue = (t->ambient.blue * (1.0f + 0.2f * overcast)) * (1.0f - d) + g * d * 1.04f;
		}
	}
}

float setDifference(const LightSet &a, const LightSet &b)
{
	float m = 0.0f;
	auto acc = [&](const TL &x, const TL &y)
	{
		m = std::max(m, std::fabs(x.ambient.red - y.ambient.red));
		m = std::max(m, std::fabs(x.ambient.green - y.ambient.green));
		m = std::max(m, std::fabs(x.ambient.blue - y.ambient.blue));
		m = std::max(m, std::fabs(x.diffuse.red - y.diffuse.red));
		m = std::max(m, std::fabs(x.diffuse.green - y.diffuse.green));
		m = std::max(m, std::fabs(x.diffuse.blue - y.diffuse.blue));
		m = std::max(m, std::fabs(x.lightPos.x - y.lightPos.x) * 0.5f);
		m = std::max(m, std::fabs(x.lightPos.y - y.lightPos.y) * 0.5f);
		m = std::max(m, std::fabs(x.lightPos.z - y.lightPos.z) * 0.5f);
	};
	for (int i = 0; i < MAX_GLOBAL_LIGHTS; ++i)
	{
		acc(a.terrain[i], b.terrain[i]);
		acc(a.objects[i], b.objects[i]);
	}
	return m;
}

void applyLight(const LightSet &s)
{
	writeSlot(s_nativeTod, s);
	s_lastWritten = s;
	s_written = true;
	s_lastApply = std::chrono::steady_clock::now();
	if (TheDisplay)
		TheDisplay->setTimeOfDay(s_nativeTod); // scene lights, terrain, trees and roads re-lit
}

void restoreLight()
{
	if (!s_written)
		return;
	writeSlot(s_nativeTod, s_original[s_nativeTod]);
	s_written = false;
	if (TheDisplay)
		TheDisplay->setTimeOfDay(s_nativeTod);
}

// ---- Weather ---------------------------------------------------------------------

struct WeatherLook { float cover, overcast, rain, wind, lightning; };
const WeatherLook kWeather[5] = {
	{ 0.28f, 0.00f, 0.0f, 0.30f, 0.0f }, // clear
	{ 0.55f, 0.12f, 0.0f, 0.50f, 0.0f }, // cloudy
	{ 0.85f, 0.42f, 0.0f, 0.65f, 0.0f }, // overcast
	{ 0.92f, 0.55f, 0.7f, 0.80f, 0.0f }, // rain
	{ 1.00f, 0.68f, 1.0f, 1.15f, 1.0f }, // storm
};

bool snowMap()
{
	return TheWeatherSetting && TheWeatherSetting->m_snowEnabled;
}

int nextWeather(int cur, float h, float k)
{
	const float base[5] = { 3.0f, 3.0f, 2.0f * k, 1.6f * k, 0.8f * k };
	float w[5];
	float total = 0.0f;
	for (int t = 0; t < 5; ++t)
	{
		w[t] = (std::abs(t - cur) <= 2) ? base[t] : 0.0f;
		if (t == cur)
			w[t] *= 0.5f; // weather usually changes from one spell to the next
		total += w[t];
	}
	if (total <= 0.0f)
		return 0;
	float pick = h * total;
	for (int t = 0; t < 5; ++t)
	{
		if (pick < w[t])
			return t;
		pick -= w[t];
	}
	return cur;
}

const Segment &segmentAt(float seconds, int &index, float k)
{
	if (s_segments.empty())
	{
		const int first = snowMap() ? 1 : (hash01(s_seed, 1u) < 0.6f ? 0 : 1);
		s_segments.push_back({ 0.0f, first });
	}
	while (true)
	{
		const size_t i = s_segments.size() - 1u;
		const float length = 150.0f + 180.0f * hash01(s_seed, 100u + static_cast<unsigned>(i));
		if (seconds < s_segments[i].start + length || s_segments.size() > 4096u)
			break;
		s_segments.push_back({ s_segments[i].start + length,
			nextWeather(s_segments[i].type, hash01(s_seed, 5000u + static_cast<unsigned>(i)), k) });
	}
	// The match clock can run backwards (a saved game): find the segment holding it.
	index = static_cast<int>(s_segments.size()) - 1;
	while (index > 0 && seconds < s_segments[index].start)
		--index;
	return s_segments[index];
}

float lightningAt(float seconds, float storm)
{
	if (storm <= 0.0f)
		return 0.0f;
	float flash = 0.0f;
	const int bucket = static_cast<int>(std::floor(seconds * 2.0f));
	for (int b = bucket - 2; b <= bucket; ++b)
	{
		if (b < 0 || hash01(s_seed ^ 0x51ED27u, static_cast<unsigned>(b)) >= 0.06f * storm)
			continue;
		const float strike = (static_cast<float>(b) + hash01(s_seed ^ 0x2C1B3Cu, static_cast<unsigned>(b))) * 0.5f;
		const float dt = seconds - strike;
		if (dt < 0.0f || dt > 1.0f)
			continue;
		const float brightness = 0.6f + 0.4f * hash01(s_seed ^ 0x777u, static_cast<unsigned>(b));
		flash += brightness * (std::exp(-dt * 18.0f) + (dt > 0.14f ? 0.6f * std::exp(-(dt - 0.14f) * 14.0f) : 0.0f) +
			(dt > 0.33f ? 0.35f * std::exp(-(dt - 0.33f) * 12.0f) : 0.0f));
	}
	return std::min(flash, 1.6f);
}

// fixed: 0 to 4, or -1 to change through the match. k: the slider.
void updateWeather(float seconds, bool on, int fixed, float k)
{
	State &st = s_state;
	const float windAngle = hash01(s_seed, 999u) * 6.2831853f + 0.5f * std::sin(seconds / 290.0f) + 0.25f * std::sin(seconds / 97.0f);
	st.windX = std::cos(windAngle);
	st.windY = std::sin(windAngle);
	if (!on)
	{
		st.weatherType = 0;
		st.cloudCover = 0.5f;
		st.overcast = 0.0f;
		st.rain = 0.0f;
		st.lightning = 0.0f;
		st.wind = 0.4f;
		st.wetness = 0.0f;
		return;
	}
	int index = 0;
	const Segment &seg = segmentAt(seconds, index, k);
	WeatherLook look = kWeather[seg.type];
	int type = seg.type;
	if (fixed >= 0 && fixed < 5)
	{
		type = fixed;
		look = kWeather[fixed];
		if (s_lastSeconds < 0.0f)
			st.wetness = look.rain; // it has rained since before the match
	}
	else if (index > 0)
	{
		const float f = smooth((seconds - seg.start) / 50.0f);
		const WeatherLook &prev = kWeather[s_segments[index - 1].type];
		look.cover = prev.cover + (look.cover - prev.cover) * f;
		look.overcast = prev.overcast + (look.overcast - prev.overcast) * f;
		look.rain = prev.rain + (look.rain - prev.rain) * f;
		look.wind = prev.wind + (look.wind - prev.wind) * f;
		look.lightning = prev.lightning + (look.lightning - prev.lightning) * f;
	}
	const float intensity = std::clamp(0.6f + 0.4f * k, 0.0f, 1.4f);
	st.weatherType = type;
	st.cloudCover = look.cover;
	st.overcast = sat(look.overcast * intensity);
	st.wind = look.wind * std::clamp(0.7f + 0.3f * k, 0.5f, 1.3f);
	const bool snow = snowMap();
	st.rain = snow ? 0.0f : sat(look.rain * intensity);
	st.lightning = snow ? 0.0f : lightningAt(seconds, look.lightning * std::min(k, 1.5f));

	// The ground gets wet in rain and dries slowly afterwards (faster in sunshine).
	float dt = (s_lastSeconds >= 0.0f) ? seconds - s_lastSeconds : 0.0f;
	if (dt < 0.0f || dt > 5.0f)
		dt = 0.0f;
	st.wetness = sat(st.wetness + dt * (st.rain * 0.025f - (1.0f - st.rain) * (0.0035f + 0.004f * (1.0f - st.overcast))));
}

void resetMap()
{
	s_haveMap = false;
	s_written = false;
	s_segments.clear();
	s_lastSeconds = -1.0f;
	s_state = State();
}

} // namespace

float matchSeconds()
{
	return TheGameLogic ? static_cast<float>(TheGameLogic->getFrame()) / static_cast<float>(LOGICFRAMES_PER_SECOND) : 0.0f;
}

const State &state()
{
	return s_state;
}

float mapLightLevel()
{
	if (!s_haveMap || !TheGlobalData)
		return -1.0f;
	const LightSet &m = s_original[s_nativeTod];
	const int n = (TheGlobalData->m_numGlobalLights > 0 && TheGlobalData->m_numGlobalLights <= MAX_GLOBAL_LIGHTS)
		? TheGlobalData->m_numGlobalLights : 1;
	float ambient = 0.0f;
	for (int i = 0; i < n; ++i)
	{
		ambient += luma(m.terrain[i].ambient);
		if (i > 0)
			ambient += luma(m.terrain[i].diffuse) * 0.5f;
	}
	return ambient + 0.7f * luma(m.terrain[0].diffuse);
}

void update()
{
	if (!TheGlobalData || !TheWritableGlobalData || !TheGameLogic || !TheGameLogic->isInGame() || TheGameLogic->isLoadingMap())
	{
		if (s_haveMap)
			resetMap(); // the next map brings its own lighting
		return;
	}
	const TimeOfDay tod = TheGlobalData->m_timeOfDay;
	if (tod < TIME_OF_DAY_FIRST || tod >= TIME_OF_DAY_COUNT)
		return;

	// A new map, a reloaded one, or a script changing the time of day: start from its lighting.
	const bool newMap = !s_haveMap || TheGlobalData->m_mapName != s_mapName;
	const bool todChanged = s_haveMap && tod != s_nativeTod;
	const bool slotReplaced = s_haveMap && s_written && !sameSet(readSlot(s_nativeTod), s_lastWritten);
	if (newMap || todChanged || slotReplaced)
	{
		if (todChanged && s_written && !slotReplaced)
			writeSlot(s_nativeTod, s_original[s_nativeTod]); // put the old time back as the map had it
		if (newMap)
		{
			resetMap();
			s_mapName = TheGlobalData->m_mapName;
			s_seed = hashString(s_mapName);
			if (const GameInfo *game = matchRules().game)
				s_seed ^= static_cast<unsigned>(game->getSeed()) * 0x9E3779B1u; // another match, another sky
		}
		s_nativeTod = tod;
		for (int t = TIME_OF_DAY_FIRST; t < TIME_OF_DAY_COUNT; ++t)
			s_original[t] = readSlot(static_cast<TimeOfDay>(t));
		buildKeys();
		s_written = false;
		s_haveMap = true;
	}

	const float seconds = matchSeconds();
	// The debug menu can fix the time of day or the weather (forcing the cycle on for it).
	const int debugTime = FamDebug::flags().timeOfDay;
	const Rules rules = matchRules();
	const MatchSky picked = rules.game ? rules.game->getSky() : MatchSky();
	const bool cycleOn = (rules.game ? rules.on && picked.time != MatchSky::TIME_MAP : TheGlobalData->isDayNightCycle() != FALSE) || debugTime > 0;
	const bool weatherOn = (rules.game ? rules.on : TheGlobalData->isDynamicWeather() != FALSE) || FamDebug::flags().weather > 0;
	const int fixedWeather = FamDebug::flags().weather > 0 ? FamDebug::flags().weather - 1 :
		(rules.game ? picked.weather - MatchSky::WEATHER_CLEAR : -1);
	updateWeather(seconds, weatherOn, fixedWeather, rules.shared ? 1.0f : std::max(0.0f, strength(GraphicsStrength::WEATHER)));
	s_lastSeconds = seconds;
	s_state.active = true;
	s_state.sunHeight = kSunHeight[std::clamp(static_cast<int>(tod) - static_cast<int>(TIME_OF_DAY_FIRST), 0, KEY_COUNT - 1)];

	if (!cycleOn && !weatherOn)
	{
		s_state.night = (tod == TIME_OF_DAY_NIGHT) ? 1.0f : 0.0f;
		restoreLight();
		return;
	}

	LightSet target = s_original[s_nativeTod];
	s_state.night = (tod == TIME_OF_DAY_NIGHT) ? 1.0f : 0.0f;
	if (cycleOn)
	{
		const int nativeKey = static_cast<int>(s_nativeTod) - static_cast<int>(TIME_OF_DAY_FIRST);
		const float speed = rules.shared ? 1.0f : std::max(0.0f, strength(GraphicsStrength::DAY_NIGHT));
		float phase = kKeyCentre[nativeKey] + seconds * speed / kBaseDayLength;
		if (debugTime >= 1 && debugTime <= 4)
			phase = kKeyCentre[debugTime - 1];
		else if (debugTime == 0 && picked.time >= MatchSky::TIME_MORNING)
			phase = kKeyCentre[picked.time - MatchSky::TIME_MORNING];
		else if (debugTime == 5)
		{
			// A whole day in two minutes of real time.
			static const auto start = std::chrono::steady_clock::now();
			phase = kKeyCentre[nativeKey] + std::chrono::duration<float>(std::chrono::steady_clock::now() - start).count() / 120.0f;
		}
		s_state.dayPhase = phase - std::floor(phase);
		target = cycleLight(s_state.dayPhase, s_state.night, s_state.sunHeight);
	}
	applyOvercast(target, s_state.overcast);

	// Re-light when the change is visible, at most a few times a second (terrain lighting
	// is rebuilt each time, much as when the camera scrolls).
	const float diff = s_written ? setDifference(target, s_lastWritten) : 1.0f;
	const float since = std::chrono::duration<float>(std::chrono::steady_clock::now() - s_lastApply).count();
	if (diff > 0.004f && (since >= 0.5f || diff > 0.08f || !s_written))
		applyLight(target);
}

} // namespace FamEnvironment
