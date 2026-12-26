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
// FILE: W3DDestruction.cpp ///////////////////////////////////////////////////////
// Fire & Manoeuvre: buildings collapse in stages, and what is destroyed comes apart (see header).
// GeneralsX @feature Jarrod Strachan 23/12/2026 Buildings and vehicles break up into pieces of their own models.
/////////////////////////////////////////////////////////////////////////////////

#include "W3DDevice/GameClient/W3DDestruction.h"
#include "W3DDevice/GameClient/W3DFireSources.h"

#include "W3DDevice/GameClient/Module/W3DModelDraw.h"
#include "W3DDevice/GameClient/W3DAssetManager.h"
#include "W3DDevice/GameClient/W3DDisplay.h"
#include "W3DDevice/GameClient/W3DNewModels.h"
#include "W3DDevice/GameClient/W3DScene.h"
#include "W3DDevice/GameClient/W3DView.h"
#include "W3DDevice/GameClient/W3DWorldReactions.h"
#include "WW3D2/camera.h"
#include "WW3D2/rendobj.h"

#include "Common/GlobalData.h"
#include "Common/NameKeyGenerator.h"
#include "Common/GraphicsStrength.h"
#include "Common/Player.h"
#include "Common/PlayerList.h"
#include "Common/ThingTemplate.h"
#include "GameClient/Drawable.h"
#include "GameClient/GameClient.h"
#include "GameClient/TumblingPiece.h"
#include "GameLogic/GameLogic.h"
#include "GameLogic/Module/BodyModule.h"
#include "GameLogic/Module/PhysicsUpdate.h"
#include "GameLogic/Object.h"
#include "GameLogic/PartitionManager.h"
#include "GameLogic/TerrainLogic.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <deque>
#include <string>
#include <unordered_map>

#ifdef _WIN32 // (windows.h takes these words for itself)
#undef far
#undef small
#endif

namespace FamDestruction
{
namespace
{
struct Active
{
	Collapse c;
	Matrix3D original;
	bool hadInstance = false;
	float tiltX = 0.0f, tiltY = 0.0f;   // unit direction it leans
	int burstsFired = 0;
	int dustFired = 0;
	bool restored = false;
};

std::vector<Active> s_active;
std::vector<Collapse> s_collapses;
std::vector<Burst> s_bursts;
UnsignedInt s_lastFrame = 0u;
AsciiString s_map;
auto s_last = std::chrono::steady_clock::now();
bool s_haveLast = false;

constexpr float kBurstTimes[] = { 0.0f, 0.7f, 1.5f, 2.4f };
constexpr float kLife = 45.0f;        // seconds the smoke lingers
constexpr size_t kMaxActive = 12u;

float hash2(float a, float b)
{
	float h = std::sin(a * 12.9898f + b * 78.233f) * 43758.5453f;
	return h - std::floor(h);
}

float ease(float a, float b, float t)
{
	const float x = std::clamp((t - a) / (b - a), 0.0f, 1.0f);
	return x * x * (3.0f - 2.0f * x);
}

void restore(Active &a)
{
	if (a.restored || !TheGameClient)
		return;
	a.restored = true;
	if (Drawable *d = TheGameClient->findDrawableByID(static_cast<DrawableID>(a.c.id)))
		d->setInstanceMatrix(a.hadInstance ? &a.original : nullptr);
}


// ---- The pieces -------------------------------------------------------------------------------

// Something that has died and is coming apart.
struct Broken
{
	unsigned id = 0u; // drawable
	FamModels::Standing stood;
	bool structure = false;
	bool asked = false, decided = false;
	bool falls = false;                 // a building whose pieces stand in for it until they come down
	float age = 0.0f;                   // since it died
	float since = 0.0f;                 // since its pieces were there
	float ground = 0.0f, radius = 10.0f, height = 10.0f;
	float speed[3] = {};                // as it was moving
	float force = 1.0f;                 // how hard it is torn apart
	float leanX = 1.0f, leanY = 0.0f;
	float drop = 0.0f, dropSpeed = 0.0f;
	std::vector<char> gone;             // pieces already thrown
	int bursts = 0;
};

// One piece, standing where it was or on its way.
struct Flying
{
	std::vector<RenderObjClass *> meshes;
	TumblingPiece body;
	Matrix3D home;                      // where it stood
	unsigned of = 0u;                   // the building it still belongs to; 0: loose
	float loosensAt = 0.0f;             // seconds after that began to come down
	unsigned id = 0u;
	float size = 1.0f;
	float burns = 0.0f, burnt = 0.0f;   // for how long, and since when
	float trail = 0.0f, lay = 0.0f, stays = 20.0f, sunk = 0.0f;
	bool structure = false, landed = false, unseen = false;
};

struct Smoke
{
	float x, y, z, vx, vy, vz;
	float age, life, size, seed, flame, thick;
};

std::vector<Broken> s_broken;
std::deque<Flying> s_flying;
std::vector<Smoke> s_smoke;
std::vector<Puff> s_puffs;
std::vector<Burning> s_burning;
std::unordered_map<unsigned, std::string> s_whole; // the last model each thing had that was not a wreck
unsigned s_nextPiece = 1u;
float s_sinceLook = 0.0f;
constexpr size_t kMostFlying = 260u, kMostSmoke = 256u;
constexpr float kComesDown = 0.8f; // seconds a building shudders before it goes

float chance(float from, float to)
{
	static uint32_t s_seed = 2463534242u; // (never the game's own numbers: they belong to the logic)
	s_seed ^= s_seed << 13; s_seed ^= s_seed >> 17; s_seed ^= s_seed << 5;
	return from + (to - from) * static_cast<float>(s_seed >> 8) / 16777215.0f;
}

float groundAt(float x, float y)
{
	return TheTerrainLogic ? TheTerrainLogic->getGroundHeight(x, y) : 0.0f;
}

bool inSight(float x, float y, float z)
{
	const Player *local = ThePlayerList ? ThePlayerList->getLocalPlayer() : nullptr;
	if (local == nullptr || ThePartitionManager == nullptr)
		return false;
	Coord3D at;
	at.x = x; at.y = y; at.z = z;
	return ThePartitionManager->getShroudStatusForPlayer(local->getPlayerIndex(), &at) == CELLSHROUD_CLEAR;
}

W3DModelDraw *modelOf(Drawable *draw)
{
	for (DrawModule **module = draw ? draw->getDrawModulesNonDirty() : nullptr; module && *module; ++module)
		if (W3DModelDraw *model = dynamic_cast<W3DModelDraw *>(*module))
			if (model->m_famModel == W3DModelDraw::FAM_MODEL_SHOWN)
				return model;
	return nullptr;
}

void drop(Flying &piece)
{
	for (RenderObjClass *mesh : piece.meshes)
	{
		mesh->Remove();
		mesh->Release_Ref();
	}
	piece.meshes.clear();
}

void put(Flying &piece, const Matrix3D &at)
{
	for (RenderObjClass *mesh : piece.meshes)
		mesh->Set_Transform(at);
}

Matrix3D placeOf(const TumblingPiece &body, float sunk)
{
	Matrix3D m(true);
	for (int r = 0; r < 3; ++r)
	{
		for (int c = 0; c < 3; ++c)
			m[r][c] = body.turn[r][c];
		m[r][3] = body.at[r];
	}
	m[2][3] -= sunk;
	return m;
}

void setBody(Flying &piece, const Matrix3D &m)
{
	for (int r = 0; r < 3; ++r)
	{
		for (int c = 0; c < 3; ++c)
			piece.body.turn[r][c] = m[r][c];
		piece.body.at[r] = m[r][3];
	}
}

// Takes one of the shards off b, where it stood. nullptr: it was not to be seen.
Flying *take(Broken &b, const std::vector<FamModels::Shard> &shards, size_t n)
{
	if (b.gone[n])
		return nullptr;
	b.gone[n] = 1;
	const FamModels::Shard &shard = shards[n];
	Matrix3D at;
	if (shard.joint < static_cast<Int>(b.stood.joints.size()))
		Matrix3D::Multiply(b.stood.joints[shard.joint], shard.onJoint, &at);
	else
		Matrix3D::Multiply(b.stood.place, Matrix3D(shard.onModel), &at);
	Flying piece;
	const Vector3 middle = at.Get_Translation();
	piece.body.half[0] = shard.half.X; piece.body.half[1] = shard.half.Y; piece.body.half[2] = shard.half.Z;
	piece.size = shard.half.Length();
	if (middle.Z + piece.size < groundAt(middle.X, middle.Y)) // (not built that high yet)
		return nullptr;
	for (const FamModels::Shard::Mesh &mesh : shard.meshes)
	{
		if (b.stood.unseen.count(mesh.part) != 0)
			continue;
		RenderObjClass *robj = W3DDisplay::m_assetManager->Create_Render_Obj(mesh.name.c_str());
		if (robj == nullptr)
			continue;
		robj->Set_Collision_Type(0); // no click lands on it
		robj->Set_Transform(at);
		W3DDisplay::m_3DScene->Add_Render_Object(robj);
		piece.meshes.push_back(robj);
	}
	if (piece.meshes.empty())
		return nullptr;
	while (s_flying.size() >= kMostFlying)
	{
		// The one that has lain longest makes way.
		auto oldest = std::max_element(s_flying.begin(), s_flying.end(), [](const Flying &a, const Flying &c) { return a.lay < c.lay; });
		drop(*oldest);
		s_flying.erase(oldest);
	}
	piece.home = at;
	piece.id = s_nextPiece++;
	piece.structure = b.structure;
	piece.stays = b.structure ? chance(18.0f, 28.0f) : chance(12.0f, 18.0f);
	setBody(piece, at);
	s_flying.push_back(std::move(piece));
	return &s_flying.back();
}

// Sends it off, away from the middle of what it was.
void fling(Flying &piece, const Broken &b, float out, float up, float spin)
{
	const float dx = piece.body.at[0] - b.stood.place[0][3], dy = piece.body.at[1] - b.stood.place[1][3];
	const float far = std::sqrt(dx * dx + dy * dy), any = chance(0.0f, 6.2831853f);
	float wx = std::cos(any), wy = std::sin(any);
	if (far > 1.0f)
	{
		wx = wx * 0.45f + dx / far;
		wy = wy * 0.45f + dy / far;
	}
	const float weight = 1.0f / std::sqrt(std::max(piece.size / 8.0f, 0.6f)); // small ones fly farther
	piece.body.speed[0] = b.speed[0] + wx * out * weight * chance(0.6f, 1.3f);
	piece.body.speed[1] = b.speed[1] + wy * out * weight * chance(0.6f, 1.3f);
	piece.body.speed[2] = b.speed[2] + up * weight * chance(0.7f, 1.25f);
	for (float &w : piece.body.spin)
		w = chance(-spin, spin) * weight;
	piece.of = 0u;
}

// What a vehicle or an aircraft throws off. scraps: only some of its plates, for the rest still flies or rolls on.
void burst(Broken &b, const std::vector<FamModels::Shard> &shards, bool scraps)
{
	int thrown = 0;
	for (size_t n = 0; n < shards.size(); ++n)
	{
		const std::string part = shards[n].meshes.empty() ? "" : shards[n].meshes.front().part;
		const bool plate = part == "HULL" || part == "TEAM";
		if (scraps && (!plate || thrown >= 3))
			continue;
		Flying *piece = take(b, shards, n);
		if (piece == nullptr)
			continue;
		++thrown;
		const bool turret = part.compare(0, 6, "TURRET") == 0 || part.compare(0, 6, "BARREL") == 0 || part.compare(0, 5, "LASER") == 0;
		if (turret)
			fling(*piece, b, 7.0f * b.force, 62.0f * b.force, 5.0f * b.force);
		else if (plate)
			fling(*piece, b, 24.0f * b.force, 34.0f * b.force, 9.0f);
		else
			fling(*piece, b, 19.0f * b.force, 21.0f * b.force, 7.0f);
		if (b.force > 0.5f && chance(0.0f, 1.0f) < (turret ? 0.9f : 0.6f))
			piece->burns = chance(2.5f, 6.0f);
	}
}

void smokeFrom(Flying &piece, float dt)
{
	piece.burnt += dt;
	const float left = 1.0f - piece.burnt / piece.burns;
	if (left <= 0.0f || piece.unseen)
		return;
	const float size = std::clamp(piece.size * 0.32f, 1.1f, 5.0f);
	s_burning.push_back({ piece.id, piece.body.at[0], piece.body.at[1], piece.body.at[2], std::min(1.0f, left * 1.6f) * std::clamp(size / 3.0f, 0.4f, 1.0f) });
	const float speed = std::sqrt(piece.body.speed[0] * piece.body.speed[0] + piece.body.speed[1] * piece.body.speed[1] + piece.body.speed[2] * piece.body.speed[2]);
	const float each = std::clamp(size * 0.8f / std::max(speed, 1.0f), 0.035f, 0.14f);
	for (piece.trail += dt; piece.trail >= each; piece.trail -= each)
	{
		if (s_smoke.size() >= kMostSmoke)
			s_smoke.erase(std::max_element(s_smoke.begin(), s_smoke.end(), [](const Smoke &a, const Smoke &c) { return a.age / a.life < c.age / c.life; }));
		const float back = piece.trail; // spread along the way it came
		Smoke p;
		p.x = piece.body.at[0] - piece.body.speed[0] * back + chance(-0.3f, 0.3f) * size;
		p.y = piece.body.at[1] - piece.body.speed[1] * back + chance(-0.3f, 0.3f) * size;
		p.z = piece.body.at[2] - piece.body.speed[2] * back + chance(0.0f, 0.5f) * size;
		p.vx = piece.body.speed[0] * 0.12f; p.vy = piece.body.speed[1] * 0.12f; p.vz = 4.0f + chance(0.0f, 4.0f);
		p.age = back;
		p.life = chance(1.1f, 1.9f);
		p.size = size * chance(0.8f, 1.25f);
		p.seed = chance(0.0f, 1.0f);
		p.flame = std::min(1.0f, 0.35f + left);
		p.thick = 0.5f * std::min(1.0f, left * 2.0f);
		s_smoke.push_back(p);
	}
}

// A building's pieces, standing in for it: they shudder, then all go down together, and come loose as they
// reach the ground or on the way.
Matrix3D goingDown(const Broken &b)
{
	const float t = b.since, k = std::min(b.radius * 0.012f, 0.7f) * std::min(t * 3.0f, 1.0f);
	const float lean = 0.02f * ease(0.0f, kComesDown, t) + 0.10f * ease(kComesDown, kComesDown + 1.4f, t);
	Matrix3D m(true);
	m.Set_Translation(Vector3(b.stood.place[0][3] + k * std::sin(t * 61.0f), b.stood.place[1][3] + k * std::sin(t * 47.0f + 1.0f), b.ground - b.drop));
	m.Rotate_X(-b.leanY * lean);
	m.Rotate_Y(b.leanX * lean);
	Matrix3D out;
	Matrix3D::Multiply(m, Matrix3D(Vector3(-b.stood.place[0][3], -b.stood.place[1][3], -b.ground)), &out);
	return out;
}

bool updateBroken(Broken &b, float dt)
{
	b.age += dt;
	const std::vector<FamModels::Shard> *shards = FamModels::shardsOf(b.stood.model, b.stood.scale, b.stood.color);
	Drawable *draw = TheGameClient->findDrawableByID(static_cast<DrawableID>(b.id));
	W3DModelDraw *model = modelOf(draw);
	// Is it still drawn as it stood (a helicopter spinning down, a tower toppling), or gone, or a wreck by now?
	const bool still = model != nullptr && !draw->isDrawableEffectivelyHidden() && b.stood.model == model->famModelName();
	if (still && !b.structure)
		model->famStanding(b.stood);
	if (shards == nullptr)
		return b.age < 3.0f;
	if (shards->empty())
		return false;
	if (b.gone.empty())
		b.gone.assign(shards->size(), 0);
	if (!b.structure)
	{
		if (!still)
		{
			burst(b, *shards, false);
			return false;
		}
		if (!b.decided)
			burst(b, *shards, true);
		b.decided = true;
		return b.age < 14.0f;
	}
	if (!b.decided)
	{
		b.decided = true;
		b.falls = !still;
		const bool small = b.radius < 14.0f || b.height < 9.0f;
		for (size_t n = 0; b.falls && n < shards->size(); ++n)
			if (Flying *piece = take(b, *shards, n))
			{
				if (small)
				{
					fling(*piece, b, 13.0f, 20.0f, 5.0f);
					continue;
				}
				piece->of = b.id;
				piece->loosensAt = kComesDown + chance(0.25f, 1.5f);
			}
		if (b.falls && small)
			return false;
	}
	b.since += dt;
	if (!b.falls)
	{
		// The game brings it down itself: chunks fly off as the bursts run across it.
		while (b.bursts < 4 && b.since >= kBurstTimes[b.bursts])
		{
			++b.bursts;
			for (size_t n = 0; n < shards->size(); ++n)
				if (!b.gone[n] && chance(0.0f, 1.0f) < 0.11f)
					if (Flying *piece = take(b, *shards, n))
					{
						fling(*piece, b, 20.0f, 24.0f, 5.0f);
						if (chance(0.0f, 1.0f) < 0.4f)
							piece->burns = chance(3.0f, 7.0f);
					}
		}
		return b.bursts < 4;
	}
	if (b.since > kComesDown)
	{
		b.dropSpeed += TumblingPiece::kGravity * 0.72f * dt; // (what is under it slows it)
		b.drop += b.dropSpeed * dt;
	}
	const Matrix3D down = goingDown(b);
	bool any = false;
	for (Flying &piece : s_flying)
	{
		if (piece.of != b.id)
			continue;
		Matrix3D at;
		Matrix3D::Multiply(down, piece.home, &at);
		setBody(piece, at);
		float reach = 0.0f;
		for (int k = 0; k < 3; ++k)
			reach += std::fabs(piece.body.turn[2][k]) * piece.body.half[k];
		// The first burst tears some off at the top while the rest still stands.
		const bool torn = b.since < kComesDown && piece.body.at[2] > b.ground + b.height * 0.55f && chance(0.0f, 1.0f) < 0.35f * dt;
		if (torn || b.since >= piece.loosensAt || (b.since > kComesDown && piece.body.at[2] - reach < groundAt(piece.body.at[0], piece.body.at[1]) - 0.5f))
		{
			fling(piece, b, torn ? 18.0f : 8.0f + 0.10f * b.radius, torn ? 26.0f : 9.0f, torn ? 5.0f : 2.2f);
			if (!torn)
				piece.body.speed[2] -= b.dropSpeed * 0.45f;
			if (chance(0.0f, 1.0f) < (torn ? 0.8f : 0.16f))
				piece.burns = chance(4.0f, 9.0f);
			continue;
		}
		put(piece, at);
		any = true;
	}
	return any;
}

void updatePieces(float dt)
{
	s_burning.clear();
	for (size_t i = 0; i < s_broken.size();)
		if (updateBroken(s_broken[i], dt))
			++i;
		else
		{
			// (nothing may be left hanging in the air)
			for (Flying &piece : s_flying)
				if (piece.of == s_broken[i].id)
					fling(piece, s_broken[i], 8.0f, 4.0f, 2.0f);
			s_broken.erase(s_broken.begin() + static_cast<std::ptrdiff_t>(i));
		}
	int dusts = 0;
	for (size_t i = 0; i < s_flying.size();)
	{
		Flying &piece = s_flying[i];
		const bool unseen = !inSight(piece.body.at[0], piece.body.at[1], piece.body.at[2]);
		if (unseen != piece.unseen)
		{
			piece.unseen = unseen;
			for (RenderObjClass *mesh : piece.meshes)
				mesh->Set_Hidden(unseen);
		}
		if (piece.of == 0u)
		{
			if (!piece.body.resting)
			{
				piece.body.step(dt, groundAt);
				put(piece, placeOf(piece.body, 0.0f));
				if (piece.body.hit > 15.0f && !piece.landed)
				{
					piece.landed = true;
					float water = 0.0f;
					if (!piece.unseen && !FamWorld::blast(piece.body.at[0], piece.body.at[1], piece.body.at[2], std::clamp(piece.size * 1.6f, 8.0f, 19.0f), &water) &&
						piece.size > 6.0f && dusts < 1 && chance(0.0f, 1.0f) < 0.12f && TheGlobalData->isDustDebris())
					{
						++dusts;
						FamFireSources::addBlastDust(piece.body.at[0], piece.body.at[1], groundAt(piece.body.at[0], piece.body.at[1]), std::clamp(piece.size * 2.0f, 14.0f, 40.0f));
					}
				}
			}
			else
			{
				piece.lay += dt;
				if (piece.lay > piece.stays)
				{
					piece.sunk += dt * std::max(piece.size * 0.35f, 1.0f);
					if (piece.sunk > piece.size * 2.0f)
					{
						drop(piece);
						s_flying.erase(s_flying.begin() + static_cast<std::ptrdiff_t>(i));
						continue;
					}
					put(piece, placeOf(piece.body, piece.sunk));
				}
			}
			if (piece.burns > 0.0f)
				smokeFrom(piece, dt);
		}
		++i;
	}
	std::sort(s_burning.begin(), s_burning.end(), [](const Burning &a, const Burning &c) { return a.amount != c.amount ? a.amount > c.amount : a.id < c.id; });
	if (s_burning.size() > 12u)
		s_burning.resize(12u);

	s_puffs.clear();
	for (Smoke &p : s_smoke)
	{
		p.age += dt;
		p.x += p.vx * dt; p.y += p.vy * dt; p.z += p.vz * dt;
		const float slow = std::exp(-1.6f * dt), t = p.age / p.life;
		p.vx *= slow; p.vy *= slow;
		if (t < 1.0f)
			s_puffs.push_back({ p.x, p.y, p.z, p.size * (0.8f + 2.0f * std::sqrt(t)), p.flame * std::max(0.0f, 1.0f - p.age / 0.3f), p.thick * ease(0.0f, 0.12f, t) * (1.0f - ease(0.35f, 1.0f, t)), p.seed, p.age });
	}
	s_smoke.erase(std::remove_if(s_smoke.begin(), s_smoke.end(), [](const Smoke &p) { return p.age >= p.life; }), s_smoke.end());
	// Those farther away are drawn first.
	const CameraClass *camera = TheTacticalView ? static_cast<const W3DView *>(TheTacticalView)->get3DCamera() : nullptr;
	const Matrix3D eye = camera ? camera->Get_Transform() : Matrix3D(true);
	const auto depth = [&](const Puff &p) { return -(eye[0][2] * (p.x - eye[0][3]) + eye[1][2] * (p.y - eye[1][3]) + eye[2][2] * (p.z - eye[2][3])); };
	std::sort(s_puffs.begin(), s_puffs.end(), [&](const Puff &a, const Puff &c) { return depth(a) > depth(c); });
}

// A few times a second: what each thing looks like while it is whole, and pieces made ready for what is hurt.
void look(float dt)
{
	s_sinceLook += dt;
	if (s_sinceLook < 0.25f)
		return;
	s_sinceLook = 0.0f;
	FamModels::Standing stood;
	for (Drawable *d = TheGameClient->firstDrawable(); d; d = d->getNextDrawable())
	{
		const Object *obj = d->getObject();
		if (!obj || obj->isEffectivelyDead() || d->isKindOf(KINDOF_INFANTRY) || d->isKindOf(KINDOF_PROJECTILE))
			continue;
		W3DModelDraw *model = modelOf(d);
		if (model == nullptr)
			continue;
		std::string &known = s_whole[static_cast<unsigned>(d->getID())];
		if (known != model->famModelName())
			known = model->famModelName();
		const BodyModuleInterface *body = obj->getBodyModule();
		if (body && body->getDamageState() != BODY_PRISTINE && body->getDamageState() != BODY_RUBBLE && model->famStanding(stood))
			FamModels::shardsOf(stood.model, stood.scale, stood.color);
	}
	// Now and then: those long gone are of no use any more.
	static unsigned s_looks = 0;
	if (++s_looks % 256u == 0u)
		for (auto it = s_whole.begin(); it != s_whole.end();)
			it = TheGameClient->findDrawableByID(static_cast<DrawableID>(it->first)) ? std::next(it) : s_whole.erase(it);
}

void clearAll()
{
	for (Active &a : s_active)
		restore(a);
	s_active.clear();
	s_bursts.clear();
	s_collapses.clear();
	for (Flying &piece : s_flying)
		drop(piece);
	s_flying.clear();
	s_broken.clear();
	s_smoke.clear();
	s_puffs.clear();
	s_burning.clear();
	s_whole.clear();
	FamModels::forgetShards();
}
} // namespace

const std::vector<Collapse> &collapses()
{
	return s_collapses;
}

std::vector<Burst> &pendingBursts()
{
	return s_bursts;
}

const std::vector<Puff> &puffs()
{
	return s_puffs;
}

const std::vector<Burning> &burning()
{
	return s_burning;
}

void reset()
{
	clearAll();
}

void died(Drawable *d, Int deathType)
{
	const Object *obj = d ? d->getObject() : nullptr;
	if (!TheGlobalData || !TheGlobalData->isDestruction() || TheGlobalData->m_headless || !obj || d->isDrawableEffectivelyHidden() || obj->testStatus(OBJECT_STATUS_SOLD) ||
		d->isKindOf(KINDOF_INFANTRY) || d->isKindOf(KINDOF_PROJECTILE) || d->isKindOf(KINDOF_BRIDGE) || d->isKindOf(KINDOF_SHRUBBERY) || d->isKindOf(KINDOF_MINE))
		return;
	// What cannot be seen stays unseen.
	const Coord3D *pos = obj->getPosition();
	if (!inSight(pos->x, pos->y, pos->z))
		return;
	const unsigned id = static_cast<unsigned>(d->getID());
	const GeometryInfo &geom = obj->getGeometryInfo();
	const float ground = TheTerrainLogic ? TheTerrainLogic->getGroundHeight(pos->x, pos->y) : pos->z;
	const bool structure = d->isKindOf(KINDOF_STRUCTURE);
	const float seed = hash2(pos->x * 0.07f, pos->y * 0.11f + static_cast<float>(id));
	const float ang = seed * 6.2831853f;

	Broken b;
	W3DModelDraw *model = modelOf(d);
	bool breaks = model != nullptr && model->famStanding(b.stood);
	if (!breaks && model != nullptr)
	{
		// It is drawn as a wreck already: as it was before that, then.
		const auto whole = s_whole.find(id);
		const RenderObjClass *robj = model->getRenderObject();
		if (whole != s_whole.end() && robj != nullptr)
		{
			b.stood.model = whole->second;
			b.stood.scale = d->getScale();
			b.stood.color = model->famColor();
			b.stood.place = robj->Get_Transform();
			breaks = true;
		}
	}
	if (breaks && s_broken.size() < 24u)
	{
		b.id = id;
		b.structure = structure;
		b.ground = ground;
		b.radius = std::clamp(static_cast<float>(geom.getBoundingCircleRadius()), 3.0f, 120.0f);
		b.height = std::clamp(static_cast<float>(geom.getMaxHeightAbovePosition()), 3.0f, 160.0f);
		b.leanX = std::cos(ang);
		b.leanY = std::sin(ang);
		b.force = (deathType == DEATH_CRUSHED || deathType == DEATH_FLOODED || deathType == DEATH_SPLATTED) ? 0.35f : 1.0f;
		if (const PhysicsBehavior *physics = structure ? nullptr : obj->getPhysics())
		{
			const Coord3D *v = physics->getVelocity(); // (a frame of the logic's)
			b.speed[0] = std::clamp(v->x * LOGICFRAMES_PER_SECOND, -80.0f, 80.0f) * 0.6f;
			b.speed[1] = std::clamp(v->y * LOGICFRAMES_PER_SECOND, -80.0f, 80.0f) * 0.6f;
		}
		s_broken.push_back(std::move(b));
	}
	if (!structure || d->isKindOf(KINDOF_LINEBUILD) || d->isKindOf(KINDOF_WALK_ON_TOP_OF_WALL) || geom.getBoundingCircleRadius() < 12.0f)
		return;
	if (s_active.size() >= kMaxActive)
	{
		restore(s_active.front());
		s_active.erase(s_active.begin());
	}
	Active a;
	a.c.id = id;
	a.c.x = pos->x; a.c.y = pos->y;
	a.c.z = ground;
	a.c.radius = std::clamp(static_cast<float>(geom.getBoundingCircleRadius()), 8.0f, 90.0f);
	a.c.height = std::clamp(static_cast<float>(geom.getMaxHeightAbovePosition()), 8.0f, 120.0f);
	a.c.seed = seed;
	a.c.age = 0.0f;
	// Buildings the game itself brings down by moving the model (collapsing or toppling) are left to it, and
	// those that come apart do so in pieces: only the bursts, dust and smoke are added.
	static const NameKeyType kCollapse = NAMEKEY("StructureCollapseUpdate");
	static const NameKeyType kTopple = NAMEKEY("StructureToppleUpdate");
	a.restored = breaks || obj->findUpdateModule(kCollapse) != nullptr || obj->findUpdateModule(kTopple) != nullptr;
	a.hadInstance = !d->isInstanceIdentity();
	a.original = *d->getInstanceMatrix();
	a.tiltX = std::cos(ang);
	a.tiltY = std::sin(ang);
	s_active.push_back(a);
}

void update()
{
	const auto now = std::chrono::steady_clock::now();
	const float dt = s_haveLast ? std::clamp(std::chrono::duration<float>(now - s_last).count(), 0.0f, 0.25f) : 0.0f;
	s_last = now;
	s_haveLast = true;
	if (!TheGlobalData || !TheGameClient || !TheGameLogic || !ThePlayerList)
		return;
	// A new match (or map): forget everything.
	const UnsignedInt frame = TheGameLogic->getFrame();
	if (TheGlobalData->m_mapName != s_map || frame < s_lastFrame)
	{
		clearAll();
		s_map = TheGlobalData->m_mapName;
	}
	s_lastFrame = frame;
	const bool on = TheGlobalData->isDestruction();
	if (!on)
	{
		if (!s_active.empty() || !s_flying.empty() || !s_broken.empty())
			clearAll();
		return;
	}
	const float moved = TheGameLogic->isGamePaused() ? 0.0f : dt;
	if (FamModels::enabled())
		look(moved);
	FamModels::loadShards(s_broken.empty() ? 2.0f : 8.0f);
	updatePieces(moved);

	// Run the collapses.
	const float k = std::clamp(TheGlobalData->m_graphicsStrength[GraphicsStrength::DESTRUCTION] / 100.0f, 0.0f, 2.0f);
	s_collapses.clear();
	for (Active &a : s_active)
	{
		a.c.age += moved;
		const float t = a.c.age;
		const float R = a.c.radius, H = a.c.height;
		// Bursts run across it, low and high, throwing chunks and fire.
		while (a.burstsFired < 4 && t >= kBurstTimes[a.burstsFired])
		{
			const int n = a.burstsFired++;
			const float u = hash2(a.c.seed * 31.0f + n, 1.7f * n) * 2.0f - 1.0f;
			const float v = hash2(a.c.seed * 17.0f - n, 2.3f * n + 0.5f) * 2.0f - 1.0f;
			Burst b;
			b.x = a.c.x + u * R * 0.5f;
			b.y = a.c.y + v * R * 0.5f;
			b.z = a.c.z + H * (n == 0 ? 0.6f : (n == 3 ? 0.15f : 0.35f));
			b.reach = std::clamp(R * (n == 3 ? 1.1f : 0.8f), 30.0f, 110.0f) * std::max(k, 0.3f);
			s_bursts.push_back(b);
		}
		// Dust: a ring as it first gives way, and a great one rolling out as it comes down.
		const float ground = a.c.z;
		if (a.dustFired == 0 && t >= 1.5f)
		{
			a.dustFired = 1;
			if (TheGlobalData->isDustDebris())
				FamFireSources::addBlastDust(a.c.x, a.c.y, ground, std::clamp(R * 1.6f, 40.0f, 140.0f));
		}
		if (a.dustFired == 1 && t >= 2.4f)
		{
			a.dustFired = 2;
			if (TheGlobalData->isDustDebris())
			{
				FamFireSources::addBlastDust(a.c.x, a.c.y, ground, std::clamp(R * 2.6f * std::max(k, 0.5f), 60.0f, 220.0f));
				FamFireSources::addBlastDust(a.c.x + a.tiltX * R * 0.5f, a.c.y + a.tiltY * R * 0.5f, ground, std::clamp(R * 1.8f, 45.0f, 160.0f));
			}
		}
		// The building itself: shudders, then lurches over and down twice, and settles back
		// to where the game has it while the dust hides it.
		if (!a.restored)
		{
			Drawable *d = TheGameClient->findDrawableByID(static_cast<DrawableID>(a.c.id));
			if (!d)
				a.restored = true;
			else if (t > 4.6f)
				restore(a);
			else
			{
				const float shake = (t < 2.6f ? 1.0f : std::max(0.0f, 1.0f - (t - 2.6f) / 0.6f)) * std::min(R * 0.015f, 0.9f) * k;
				const float sx = shake * std::sin(t * 61.0f + a.c.seed * 9.0f);
				const float sy = shake * std::sin(t * 47.0f + a.c.seed * 5.0f);
				const float settle = 1.0f - ease(3.4f, 4.5f, t);
				const float lean = (0.045f * ease(0.7f, 0.85f, t) + 0.065f * ease(1.5f, 1.7f, t)) * settle * k;   // radians
				const float drop = (0.05f * ease(0.7f, 0.85f, t) + 0.1f * ease(1.5f, 1.7f, t)) * H * settle * k;
				Matrix3D m(true);
				m.Translate(sx, sy, -drop);
				m.Rotate_X(-a.tiltY * lean);
				m.Rotate_Y(a.tiltX * lean);
				Matrix3D out;
				if (a.hadInstance)
					Matrix3D::Multiply(a.original, m, &out);
				else
					out = m;
				d->setInstanceMatrix(&out);
			}
		}
		if (a.c.age < kLife)
			s_collapses.push_back(a.c);
	}
	s_active.erase(std::remove_if(s_active.begin(), s_active.end(), [](const Active &a) { return a.c.age >= kLife && a.restored; }), s_active.end());
}
} // namespace FamDestruction
