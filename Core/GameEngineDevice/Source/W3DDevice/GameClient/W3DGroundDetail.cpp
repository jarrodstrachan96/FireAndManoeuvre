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
// FILE: W3DGroundDetail.cpp //////////////////////////////////////////////////////
// Fire & Manoeuvre: height field and grass pushers (see header).
/////////////////////////////////////////////////////////////////////////////////

#include "W3DDevice/GameClient/W3DGroundDetail.h"
#include "W3DDevice/GameClient/FamSight.h"

#include "Common/GlobalData.h"
#include "Common/TerrainTypes.h"
#include "GameClient/Drawable.h"
#include "GameClient/GameClient.h"
#include "GameClient/TerrainVisual.h"
#include "GameClient/View.h"
#include "GameLogic/GameLogic.h"
#include "GameLogic/Object.h"
#include "GameLogic/TerrainLogic.h"

#include "W3DDevice/GameClient/BaseHeightMap.h"
#include "W3DDevice/GameClient/W3DRoadBuffer.h" // (last: its MAX_LINKS is a macro)

#include <algorithm>
#include <chrono>
#include <cctype>
#include <cmath>
#include <initializer_list>
#include <string>
#include <unordered_map>

namespace FamGround
{
namespace
{
HeightField s_field;
std::vector<Pusher> s_pushers;
FamSight::Match s_match;
unsigned s_version = 0u;
std::chrono::steady_clock::time_point s_last;
bool s_haveLast = false;

// The track a vehicle has just pressed into the grass: it springs back over a few seconds.
struct TrailPoint
{
	float x, y, radius, age, life;
};
std::vector<TrailPoint> s_trail;
struct Track
{
	float x = 0.0f, y = 0.0f;
	bool has = false;
	unsigned frame = 0u;
};
std::unordered_map<unsigned, Track> s_tracks;
unsigned s_frame = 0u;

// Which squares of the map a paved road covers, read from the roads when first asked for.
const float ROAD_SQUARE = 4.0f;
std::vector<bool> s_paved;
int s_pavedAcross = 0, s_pavedAlong = 0;
bool s_roadsRead = false;
AsciiString s_roadsMap;

bool namesAny(std::string text, std::initializer_list<const char *> words)
{
	for (char &c : text)
		c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
	return std::any_of(words.begin(), words.end(), [&text](const char *word) { return text.find(word) != std::string::npos; });
}

void readRoads()
{
	s_roadsRead = true;
	s_roadsMap = TheGlobalData->m_mapName;
	s_paved.clear();
	s_pavedAcross = s_pavedAlong = 0;
	W3DRoadBuffer *roads = TheTerrainRenderObject ? TheTerrainRenderObject->getRoadBuffer() : nullptr;
	if (roads == nullptr || TheTerrainLogic == nullptr)
		return;
	Region3D extent;
	TheTerrainLogic->getExtent(&extent);
	s_pavedAcross = std::max(static_cast<int>(extent.hi.x / ROAD_SQUARE) + 1, 0);
	s_pavedAlong = std::max(static_cast<int>(extent.hi.y / ROAD_SQUARE) + 1, 0);
	s_paved.assign(static_cast<size_t>(s_pavedAcross) * s_pavedAlong, false);
	roads->visitSegments([](const char *texture, const std::vector<VertexFormatXYZDUV1> &corners, const std::vector<UnsignedShort> &indices) {
		if (texture == nullptr || namesAny(texture, { "dirt", "sand", "mud", "gravel", "track", "trail", "path", "river", "skid" }))
			return;
		for (size_t i = 0; i + 2 < indices.size(); i += 3)
		{
			if (indices[i] >= corners.size() || indices[i + 1] >= corners.size() || indices[i + 2] >= corners.size())
				continue;
			const VertexFormatXYZDUV1 &a = corners[indices[i]], &b = corners[indices[i + 1]], &c = corners[indices[i + 2]];
			const int x0 = std::max(static_cast<int>(std::min({ a.x, b.x, c.x }) / ROAD_SQUARE), 0), x1 = std::min(static_cast<int>(std::max({ a.x, b.x, c.x }) / ROAD_SQUARE), s_pavedAcross - 1);
			const int y0 = std::max(static_cast<int>(std::min({ a.y, b.y, c.y }) / ROAD_SQUARE), 0), y1 = std::min(static_cast<int>(std::max({ a.y, b.y, c.y }) / ROAD_SQUARE), s_pavedAlong - 1);
			const auto side = [](const VertexFormatXYZDUV1 &p, const VertexFormatXYZDUV1 &q, float x, float y) { return (q.x - p.x) * (y - p.y) - (q.y - p.y) * (x - p.x); };
			for (int y = y0; y <= y1; ++y)
				for (int x = x0; x <= x1; ++x)
				{
					const float px = (x + 0.5f) * ROAD_SQUARE, py = (y + 0.5f) * ROAD_SQUARE;
					const float u = side(a, b, px, py), v = side(b, c, px, py), w = side(c, a, px, py);
					if ((u >= 0.0f && v >= 0.0f && w >= 0.0f) || (u <= 0.0f && v <= 0.0f && w <= 0.0f))
						s_paved[static_cast<size_t>(y) * s_pavedAcross + x] = true;
				}
		}
	});
}

// The field must be of the terrain that is loaded now. The map's name is not enough to tell: it is
// set in the menus while the menu's own battle is still the terrain, and that used to be kept as the
// chosen map's (no grass but where the two happened to be equally high). So a map being loaded
// starts afresh, and a row is compared with the terrain each frame.
unsigned s_checkRow = 0u;
float s_sinceBuild = 0.0f;

bool fieldStillTrue()
{
	const HeightField &f = s_field;
	Region3D ext;
	ext.lo.x = ext.lo.y = ext.lo.z = 0.0f;
	ext.hi.x = ext.hi.y = ext.hi.z = 0.0f;
	TheTerrainLogic->getExtentIncludingBorder(&ext);
	if (ext.lo.x != f.originX || ext.lo.y != f.originY ||
		static_cast<unsigned>(std::ceil((ext.hi.x - ext.lo.x) / f.spacing)) + 1u != f.width ||
		static_cast<unsigned>(std::ceil((ext.hi.y - ext.lo.y) / f.spacing)) + 1u != f.height)
		return false;
	s_checkRow = (s_checkRow + 37u) % f.height;
	for (unsigned x = 0u; x < f.width; x += 4u)
	{
		const float z = TheTerrainLogic->getGroundHeight(f.originX + x * f.spacing, f.originY + s_checkRow * f.spacing);
		if (std::fabs(z - f.heights[static_cast<size_t>(s_checkRow) * f.width + x]) > 0.5f)
			return false;
	}
	return true;
}

void buildField()
{
	s_field = HeightField();
	if (!TheTerrainLogic)
		return;
	Region3D ext;
	ext.lo.x = ext.lo.y = ext.lo.z = 0.0f;
	ext.hi.x = ext.hi.y = ext.hi.z = 0.0f;
	TheTerrainLogic->getExtentIncludingBorder(&ext);
	const float sizeX = ext.hi.x - ext.lo.x, sizeY = ext.hi.y - ext.lo.y;
	if (sizeX < 50.0f || sizeY < 50.0f)
		return; // not loaded yet
	// The terrain's own grid is 10 units; very big maps are sampled more coarsely.
	float spacing = 10.0f;
	while (sizeX / spacing > 1023.0f || sizeY / spacing > 1023.0f)
		spacing *= 2.0f;
	HeightField f;
	f.originX = ext.lo.x;
	f.originY = ext.lo.y;
	f.spacing = spacing;
	f.width = static_cast<unsigned>(std::ceil(sizeX / spacing)) + 1u;
	f.height = static_cast<unsigned>(std::ceil(sizeY / spacing)) + 1u;
	f.heights.resize(static_cast<size_t>(f.width) * f.height);
	for (unsigned y = 0u; y < f.height; ++y)
		for (unsigned x = 0u; x < f.width; ++x)
			f.heights[static_cast<size_t>(y) * f.width + x] = TheTerrainLogic->getGroundHeight(f.originX + x * spacing, f.originY + y * spacing);
	f.version = ++s_version;
	s_field = std::move(f);
}
}

void update()
{
	const auto now = std::chrono::steady_clock::now();
	float dt = s_haveLast ? std::chrono::duration<float>(now - s_last).count() : 0.0f;
	s_last = now;
	s_haveLast = true;
	dt = std::clamp(dt, 0.0f, 0.25f);

	// (gas and fires use the field too: they lie on the ground)
	const bool grass = TheGlobalData && TheGlobalData->isGroundDetail();
	const bool wanted = TheGlobalData && (grass || TheGlobalData->isGasClouds() || TheGlobalData->isVolumetricSmoke());
	const bool loading = !TheGameLogic || TheGameLogic->isLoadingMap();
	if (loading)
		s_roadsRead = false;
	if (s_match.isAnother() || !wanted || loading)
	{
		s_field = HeightField();
		s_pushers.clear();
		s_trail.clear();
		s_tracks.clear();
		if (!wanted || loading)
			return;
	}
	s_sinceBuild += dt;
	if (s_field.heights.empty())
	{
		buildField(); // tried each frame until the terrain is there
		s_sinceBuild = 0.0f;
	}
	else if (s_sinceBuild > 0.5f && TheTerrainLogic && !fieldStillTrue())
	{
		buildField(); // another terrain, or the ground has changed shape
		s_sinceBuild = 0.0f;
	}
	if (!grass)
	{
		s_pushers.clear();
		s_trail.clear();
		s_tracks.clear();
		return;
	}

	// Vehicles press the grass down where they stand and leave a pressed track behind them;
	// helicopters flying low blow it flat around them.
	++s_frame;
	s_pushers.clear();
	for (TrailPoint &t : s_trail)
		t.age += dt;
	s_trail.erase(std::remove_if(s_trail.begin(), s_trail.end(), [](const TrailPoint &t) { return t.age >= t.life; }), s_trail.end());
	if (TheGameClient && TheTerrainLogic)
	{
		for (Drawable *d = TheGameClient->firstDrawable(); d; d = d->getNextDrawable())
		{
			const Object *obj = d->getObject();
			if (!obj || obj->isEffectivelyDead())
				continue;
			if (d->isKindOf(KINDOF_PROJECTILE) || d->isKindOf(KINDOF_STRUCTURE) || d->isKindOf(KINDOF_INFANTRY))
				continue;
			if (!FamSight::sees(d)) // GeneralsX @bugfix Jarrod Strachan 26/12/2026 Pressed grass must not show the way of a hidden unit
				continue;
			const Coord3D *p = d->getPosition();
			const float ground = TheTerrainLogic->getGroundHeight(p->x, p->y);
			if (d->isKindOf(KINDOF_AIRCRAFT))
			{
				const float h = p->z - ground;
				if (h < 45.0f)
					s_pushers.push_back(Pusher{ p->x, p->y, 40.0f, 0.9f * (1.0f - std::max(h, 0.0f) / 45.0f) });
				continue;
			}
			if (p->z - ground > 8.0f)
				continue; // on a bridge or a cliff top it does not stand on
			const float radius = std::clamp(obj->getGeometryInfo().getMajorRadius() * 1.1f, 4.0f, 30.0f);
			s_pushers.push_back(Pusher{ p->x, p->y, radius, 1.0f });
			Track &tr = s_tracks[static_cast<unsigned>(d->getID())];
			tr.frame = s_frame;
			const float dx = p->x - tr.x, dy = p->y - tr.y;
			if (!tr.has || dx * dx + dy * dy > 25.0f)
			{
				if (tr.has && dx * dx + dy * dy < 400.0f && s_trail.size() < 400u)
					s_trail.push_back(TrailPoint{ tr.x, tr.y, radius * 0.8f, 0.0f, 3.5f });
				tr.x = p->x; tr.y = p->y; tr.has = true;
			}
		}
		for (auto it = s_tracks.begin(); it != s_tracks.end();)
			it = (it->second.frame != s_frame) ? s_tracks.erase(it) : std::next(it);
	}
	for (const TrailPoint &t : s_trail)
	{
		const float f = 1.0f - t.age / t.life;
		s_pushers.push_back(Pusher{ t.x, t.y, t.radius, 0.8f * f * f });
	}
	if (TheTacticalView)
	{
		const Coord3D &c = TheTacticalView->getPosition();
		std::sort(s_pushers.begin(), s_pushers.end(), [&](const Pusher &a, const Pusher &b) {
			const float da = (a.x - c.x) * (a.x - c.x) + (a.y - c.y) * (a.y - c.y);
			const float db = (b.x - c.x) * (b.x - c.x) + (b.y - c.y) * (b.y - c.y);
			return da < db;
		});
	}
}

const HeightField &heightField()
{
	return s_field;
}

const std::vector<Pusher> &pushers()
{
	return s_pushers;
}

// GeneralsX @feature Jarrod Strachan 25/12/2026 Soldiers raise no dust from a street.
bool pavedAt(float x, float y)
{
	if (TheGlobalData == nullptr || TheGameLogic == nullptr || TheGameLogic->isLoadingMap())
		return false;
	if (!s_roadsRead || s_roadsMap != TheGlobalData->m_mapName)
		readRoads();
	const int col = static_cast<int>(std::floor(x / ROAD_SQUARE)), row = static_cast<int>(std::floor(y / ROAD_SQUARE));
	if (col >= 0 && row >= 0 && col < s_pavedAcross && row < s_pavedAlong && s_paved[static_cast<size_t>(row) * s_pavedAcross + col])
		return true;
	TerrainType *ground = TheTerrainVisual ? TheTerrainVisual->getTerrainTile(x, y) : nullptr;
	if (ground == nullptr)
		return false;
	const TerrainClass kind = ground->getClass();
	return kind == TERRAIN_ASPHALT || kind == TERRAIN_CONCRETE || kind == TERRAIN_URBAN ||
		namesAny(ground->getName().str(), { "asphalt", "concrete", "pavement", "paving", "sidewalk", "brick", "cobble", "tile" });
}

}
