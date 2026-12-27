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

// FILE: W3DPostProcess.cpp ///////////////////////////////////////////////////
// GeneralsX @feature fbraz3 08/10/2026 Post-processing pipeline implementation for GeneralsX.
///////////////////////////////////////////////////////////////////////////////

#include "W3DDevice/GameClient/W3DPostProcess.h"
#include "W3DDevice/GameClient/W3DPostProcessShaders.h"
#include "Common/GlobalData.h"
#include "Common/GraphicsAbility.h"
#include "Common/OptionPreferences.h"
#include "GameClient/Display.h"
#include "GameClient/View.h"
#include "GameClient/Snow.h"
#include "GameClient/Water.h"
#include "GameLogic/GameLogic.h"
#include "GameClient/GameClient.h"
#include "GameClient/Drawable.h"
#include "Common/ThingTemplate.h"
#include "Common/KindOf.h"
#include "GameLogic/TerrainLogic.h"
#include "W3DDevice/GameClient/FamSight.h"
#include "W3DDevice/GameClient/W3DEnvironment.h"
#include "W3DDevice/GameClient/W3DNightLights.h"
#include "W3DDevice/GameClient/W3DDestruction.h"
#include "W3DDevice/GameClient/W3DFireSources.h"
#include "W3DDevice/GameClient/W3DWorldReactions.h"
#include "W3DDevice/GameClient/W3DGroundDetail.h"
#include "W3DDevice/GameClient/W3DCombatLights.h"
#include "W3DDevice/GameClient/W3DStrikes.h"
#include "W3DDevice/GameClient/W3DDebugMenu.h"
#include "W3DDevice/GameClient/W3DTreeBuffer.h"
#include <vector>
#include "WW3D2/dx8wrapper.h"
#include "WW3D2/ww3d.h"
#include "GraphicsDriver/GraphicsDriver.h"
#include "GraphicsDriver/PostFX.h"
#include "GraphicsDriver/LightKeeper.h"
#include "Common/FamFrameTimes.h"
#include "W3DDevice/GameClient/W3DView.h"
#include "WW3D2/camera.h"
#include "W3DDevice/GameClient/BaseHeightMap.h"

#include <algorithm>
#include "GraphicsDriver/FamLogs.h"
#include <chrono>
#include <cmath>
#include <cstring>
#include <stdio.h>
#include <string>
#if defined(__APPLE__)
#include <limits.h>
#include <mach-o/dyld.h>
#include <stdlib.h>
#elif !defined(_WIN32)
#include <unistd.h>
#endif

#ifdef _WIN32 // (windows.h takes these words for itself)
#undef small
#endif

W3DPostProcess *TheW3DPostProcess = nullptr;

struct PostQuadVertex1 {
	float x, y, z, rhw;
	float u0, v0;
};

struct PostQuadVertex2 {
	float x, y, z, rhw;
	float u0, v0;
	float u1, v1;
};

struct PostQuadVertex4 {
	float x, y, z, rhw;
	float u0, v0;
	float u1, v1;
	float u2, v2;
	float u3, v3;
};

W3DPostProcess::W3DPostProcess()
	: m_initialized(false)
	, m_isSceneActive(false)
	, m_sceneWidth(0)
	, m_sceneHeight(0)
	, m_bloomWidth(0)
	, m_bloomHeight(0)
	, m_sceneTexture(nullptr)
	, m_sceneSurface(nullptr)
	, m_sceneDepthSurface(nullptr)
	, m_compositeTexture(nullptr)
	, m_compositeSurface(nullptr)
	, m_savedRenderTarget(nullptr)
	, m_savedDepthBuffer(nullptr)
	, m_psCopy(0)
	, m_psBloomExtract(0)
	, m_psBloomBlur4Tap(0)
	, m_psBloomComposite(0)
	, m_psBloomCompositeHDR(0)
	, m_psToneMapOnly(0)
	, m_psFXAA(0)
{
	m_bloomTexture[0] = nullptr;
	m_bloomTexture[1] = nullptr;
	m_bloomSurface[0] = nullptr;
	m_bloomSurface[1] = nullptr;
}

W3DPostProcess::~W3DPostProcess()
{
	DX8Wrapper::RemoveCleanupHook(this);
	releaseResources();
	releaseShaders();
}

void W3DPostProcess::releaseShaders()
{
	LPDIRECT3DDEVICE8 pDev = DX8Wrapper::_Get_D3D_Device8();
	if (pDev)
	{
		if (m_psCopy) pDev->DeletePixelShader(m_psCopy);
		if (m_psBloomExtract) pDev->DeletePixelShader(m_psBloomExtract);
		if (m_psBloomBlur4Tap) pDev->DeletePixelShader(m_psBloomBlur4Tap);
		if (m_psBloomComposite) pDev->DeletePixelShader(m_psBloomComposite);
		if (m_psBloomCompositeHDR) pDev->DeletePixelShader(m_psBloomCompositeHDR);
		if (m_psToneMapOnly) pDev->DeletePixelShader(m_psToneMapOnly);
		if (m_psFXAA) pDev->DeletePixelShader(m_psFXAA);
	}

	m_psCopy = 0;
	m_psBloomExtract = 0;
	m_psBloomBlur4Tap = 0;
	m_psBloomComposite = 0;
	m_psBloomCompositeHDR = 0;
	m_psToneMapOnly = 0;
	m_psFXAA = 0;
}

void W3DPostProcess::init()
{
	if (m_initialized)
		return;

	if (TheGlobalData && TheGlobalData->m_headless)
		return;

	DX8Wrapper::AddCleanupHook(this);
	initShaders();
	m_initialized = true;
	fprintf(stderr, "[POST_PROCESS] Initialized post-processing pipeline shaders and cleanup hook\n");
}

void W3DPostProcess::reset()
{
	releaseResources();
}

void W3DPostProcess::update()
{
	// No per-frame logic required outside draw
}

bool W3DPostProcess::initShaders()
{
	LPDIRECT3DDEVICE8 pDev = DX8Wrapper::_Get_D3D_Device8();
	if (!pDev)
		return false;

	HRESULT hr;
	hr = pDev->CreatePixelShader(W3DPostProcessShaders::Copy, &m_psCopy);
	if (FAILED(hr)) fprintf(stderr, "[POST_PROCESS] Warning: Failed to create copy shader (hr=0x%08x)\n", hr);

	hr = pDev->CreatePixelShader(W3DPostProcessShaders::BloomExtract, &m_psBloomExtract);
	if (FAILED(hr)) fprintf(stderr, "[POST_PROCESS] Warning: Failed to create bloom extract shader (hr=0x%08x)\n", hr);

	hr = pDev->CreatePixelShader(W3DPostProcessShaders::BloomBlur4Tap, &m_psBloomBlur4Tap);
	if (FAILED(hr)) fprintf(stderr, "[POST_PROCESS] Warning: Failed to create bloom blur shader (hr=0x%08x)\n", hr);

	hr = pDev->CreatePixelShader(W3DPostProcessShaders::BloomComposite, &m_psBloomComposite);
	if (FAILED(hr)) fprintf(stderr, "[POST_PROCESS] Warning: Failed to create bloom composite shader (hr=0x%08x)\n", hr);

	hr = pDev->CreatePixelShader(W3DPostProcessShaders::BloomCompositeHDR, &m_psBloomCompositeHDR);
	if (FAILED(hr)) fprintf(stderr, "[POST_PROCESS] Warning: Failed to create bloom composite HDR shader (hr=0x%08x)\n", hr);

	hr = pDev->CreatePixelShader(W3DPostProcessShaders::ToneMapOnly, &m_psToneMapOnly);
	if (FAILED(hr)) fprintf(stderr, "[POST_PROCESS] Warning: Failed to create tone map shader (hr=0x%08x)\n", hr);

	hr = pDev->CreatePixelShader(W3DPostProcessShaders::FXAA, &m_psFXAA);
	if (FAILED(hr)) fprintf(stderr, "[POST_PROCESS] Warning: Failed to create FXAA shader (hr=0x%08x)\n", hr);

	return true;
}

void W3DPostProcess::releaseResources()
{
	if (m_sceneDepthSurface) { m_sceneDepthSurface->Release(); m_sceneDepthSurface = nullptr; }
	if (m_sceneSurface) { m_sceneSurface->Release(); m_sceneSurface = nullptr; }
	if (m_sceneTexture) { m_sceneTexture->Release(); m_sceneTexture = nullptr; }

	for (int i = 0; i < 2; ++i)
	{
		if (m_bloomSurface[i]) { m_bloomSurface[i]->Release(); m_bloomSurface[i] = nullptr; }
		if (m_bloomTexture[i]) { m_bloomTexture[i]->Release(); m_bloomTexture[i] = nullptr; }
	}

	if (m_compositeSurface) { m_compositeSurface->Release(); m_compositeSurface = nullptr; }
	if (m_compositeTexture) { m_compositeTexture->Release(); m_compositeTexture = nullptr; }

	if (m_savedRenderTarget) { m_savedRenderTarget->Release(); m_savedRenderTarget = nullptr; }
	if (m_savedDepthBuffer) { m_savedDepthBuffer->Release(); m_savedDepthBuffer = nullptr; }

	m_isSceneActive = false;
}

bool W3DPostProcess::reacquireResources()
{
	LPDIRECT3DDEVICE8 pDev = DX8Wrapper::_Get_D3D_Device8();
	if (!pDev)
		return false;

	releaseResources();

	int width = TheDisplay ? TheDisplay->getWidth() : 0;
	int height = TheDisplay ? TheDisplay->getHeight() : 0;
	if (width <= 0 || height <= 0)
	{
		int bits = 32;
		bool windowed = true;
		WW3D::Get_Render_Target_Resolution(width, height, bits, windowed);
	}
	if (width <= 0 || height <= 0)
	{
		width = 800;
		height = 600;
	}

	m_sceneWidth = width;
	m_sceneHeight = height;
	m_bloomWidth = std::max(1, width / 4);
	m_bloomHeight = std::max(1, height / 4);

	HRESULT hr;

	// 1. Scene color render target
	hr = pDev->CreateTexture(m_sceneWidth, m_sceneHeight, 1, D3DUSAGE_RENDERTARGET,
		D3DFMT_A8R8G8B8, D3DPOOL_DEFAULT, &m_sceneTexture);
	if (FAILED(hr))
	{
		fprintf(stderr, "[POST_PROCESS] Failed to create scene render target texture (%dx%d, hr=0x%08x)\n",
			m_sceneWidth, m_sceneHeight, hr);
		return false;
	}
	m_sceneTexture->GetSurfaceLevel(0, &m_sceneSurface);

	// 2. Dedicated non-MSAA depth-stencil buffer matching scene resolution
	D3DFORMAT depthFormat = D3DFMT_D24S8;
	IDirect3DSurface8 *devDepth = nullptr;
	if (SUCCEEDED(pDev->GetDepthStencilSurface(&devDepth)) && devDepth)
	{
		D3DSURFACE_DESC devDepthDesc;
		devDepth->GetDesc(&devDepthDesc);
		depthFormat = devDepthDesc.Format;
		devDepth->Release();
	}

	hr = pDev->CreateDepthStencilSurface(m_sceneWidth, m_sceneHeight, depthFormat, D3DMULTISAMPLE_NONE, &m_sceneDepthSurface);
	if (FAILED(hr))
	{
		hr = pDev->CreateDepthStencilSurface(m_sceneWidth, m_sceneHeight, D3DFMT_D16, D3DMULTISAMPLE_NONE, &m_sceneDepthSurface);
		if (FAILED(hr))
		{
			fprintf(stderr, "[POST_PROCESS] Warning: Failed to create non-MSAA depth stencil surface (%dx%d, hr=0x%08x)\n",
				m_sceneWidth, m_sceneHeight, hr);
			m_sceneDepthSurface = nullptr;
		}
	}

	// 3. Quarter-size Bloom ping-pong textures
	for (int i = 0; i < 2; ++i)
	{
		hr = pDev->CreateTexture(m_bloomWidth, m_bloomHeight, 1, D3DUSAGE_RENDERTARGET,
			D3DFMT_A8R8G8B8, D3DPOOL_DEFAULT, &m_bloomTexture[i]);
		if (FAILED(hr))
		{
			fprintf(stderr, "[POST_PROCESS] Failed to create bloom target texture %d (%dx%d, hr=0x%08x)\n",
				i, m_bloomWidth, m_bloomHeight, hr);
			releaseResources();
			return false;
		}
		m_bloomTexture[i]->GetSurfaceLevel(0, &m_bloomSurface[i]);
	}

	// 4. Composite full-screen texture for chaining
	hr = pDev->CreateTexture(m_sceneWidth, m_sceneHeight, 1, D3DUSAGE_RENDERTARGET,
		D3DFMT_A8R8G8B8, D3DPOOL_DEFAULT, &m_compositeTexture);
	if (FAILED(hr))
	{
		fprintf(stderr, "[POST_PROCESS] Failed to create composite target texture (%dx%d, hr=0x%08x)\n",
			m_sceneWidth, m_sceneHeight, hr);
		releaseResources();
		return false;
	}
	m_compositeTexture->GetSurfaceLevel(0, &m_compositeSurface);

	return true;
}

// Fire & Manoeuvre: settings for the native (Metal / future D3D11+Vulkan) post-processing path.
namespace
{
GeneralsX::Graphics::PostFXLight s_frameLights[GeneralsX::Graphics::kMaxPostFXLights];
uint32_t s_frameLightCount = 0u;
}

void W3DPostProcess::setFrameLights(const float *lights, int count)
{
	s_frameLightCount = 0u;
	for (int i = 0; lights && i < count && s_frameLightCount < GeneralsX::Graphics::kMaxPostFXLights; ++i)
	{
		const float *l = lights + i * 8;
		GeneralsX::Graphics::PostFXLight &out = s_frameLights[s_frameLightCount++];
		out.position[0] = l[0]; out.position[1] = l[1]; out.position[2] = l[2];
		out.color[0] = l[3]; out.color[1] = l[4]; out.color[2] = l[5];
		out.innerRadius = l[6];
		out.outerRadius = l[7];
	}
}

// Fire & Manoeuvre: explosion shock waves (client-side visuals, timed in real time).
struct FamShockwave
{
	float x, y, z, maxRadius;
	std::chrono::steady_clock::time_point start;
	bool active;
};
static FamShockwave s_shockwaves[GeneralsX::Graphics::kMaxPostFXShockwaves] = {};

static float shockwaveDuration(float maxRadius)
{
	return std::clamp(0.35f + maxRadius * 0.0035f, 0.4f, 1.0f);
}

void W3DPostProcess::addShockwave(float x, float y, float z, float reach)
{
	if (!TheGlobalData || !TheGlobalData->isShockwaves() || reach < 35.0f)
		return; // small light pulses (muzzle flashes, sparks) make no shock wave
	const float maxRadius = std::min(reach * 1.4f, 260.0f);
	const auto now = std::chrono::steady_clock::now();
	FamShockwave *slot = nullptr;
	float oldestAge = -1.0f;
	for (FamShockwave &w : s_shockwaves)
	{
		const float age = w.active ? std::chrono::duration<float>(now - w.start).count() : 1e9f;
		// One blast often fires several light pulses: keep a single wave, the largest.
		if (w.active && age < 0.12f && std::fabs(w.x - x) < 25.0f && std::fabs(w.y - y) < 25.0f)
		{
			w.maxRadius = std::max(w.maxRadius, maxRadius);
			return;
		}
		if (!w.active || age > shockwaveDuration(w.maxRadius))
		{
			slot = &w;
			break;
		}
		if (age > oldestAge)
		{
			oldestAge = age;
			slot = &w;
		}
	}
	if (slot)
		*slot = FamShockwave{ x, y, z, maxRadius, now, true };
}

// Fire & Manoeuvre: recent explosions (sparks, embers, fireballs) and lasting craters.
struct FamExplosion
{
	float x, y, z, reach, seed, ground;
	std::chrono::steady_clock::time_point start;
	bool active;
	bool water = false;    // hit water: spray instead of clods of earth
};
static FamExplosion s_explosions[GeneralsX::Graphics::kMaxPostFXExplosions] = {};
static const float kExplosionLife = 6.0f; // embers drift for a few seconds

// Explosion smoke clouds (volumetric smoke): rise, spread and drift for several seconds.
struct FamBlastPlume
{
	float x, y, z, reach, seed, life;
	std::chrono::steady_clock::time_point start;
	bool active;
	// How far the wind has carried this cloud, added up frame by frame (the wind turns and
	// changes speed; wind * age swung old clouds round in arcs).
	float driftX = 0.0f, driftY = 0.0f;
	std::chrono::steady_clock::time_point lastDrift = {};
};
static FamBlastPlume s_blastPlumes[28] = {};

struct FamCrater { float x, y, z, radius, seed; std::chrono::steady_clock::time_point made; };
static std::vector<FamCrater> s_craters;
static AsciiString s_craterMap;
static UnsignedInt s_craterFrame = 0u;

static float famHash(float x, float y)
{
	const float h = std::sin(x * 12.9898f + y * 78.233f) * 43758.5453f;
	return h - std::floor(h);
}

// Dust trails and blast dust as volumes (low puffs on the ground), at most 24 of them (the
// tracker never keeps more), in the order they were made so the list does not reshuffle. The
// wind carries each one, added up frame by frame.
static void famAddDustPlumes(GeneralsX::Graphics::PostFXSettings &s)
{
	static auto s_last = std::chrono::steady_clock::now();
	const auto now = std::chrono::steady_clock::now();
	const float dt = std::clamp(std::chrono::duration<float>(now - s_last).count(), 0.0f, 0.25f);
	s_last = now;
	std::vector<FamFireSources::DustPuff> &dust = FamFireSources::dustPuffs();
	for (FamFireSources::DustPuff &d : dust)
	{
		d.driftX += s.windVelocity[0] * 0.5f * dt;
		d.driftY += s.windVelocity[1] * 0.5f * dt;
	}
	if ((!s.dustDebris && !s.worldReactions) || dust.empty())
		return;
	std::vector<const FamFireSources::DustPuff *> order;
	for (const FamFireSources::DustPuff &d : dust)
		order.push_back(&d);
	std::sort(order.begin(), order.end(), [](const FamFireSources::DustPuff *a, const FamFireSources::DustPuff *b) {
		return a->serial < b->serial;
	});
	uint32_t added = 0u;
	for (const FamFireSources::DustPuff *d : order)
	{
		if (added >= 24u || s.plumeCount >= GeneralsX::Graphics::kMaxPostFXPlumes)
			break;
		// Spray from blasts in water (earth < 0) belongs to world reactions, the rest to dust.
		const bool water = d->earth < 0.0f;
		if (water ? !s.worldReactions : !s.dustDebris)
			continue;
		GeneralsX::Graphics::PostFXPlume &o = s.plume[s.plumeCount++];
		o.position[0] = d->x + d->driftX; o.position[1] = d->y + d->driftY; o.position[2] = d->z;
		o.radius = d->radius;
		o.height = -1.0f;
		o.age = d->age;
		o.life = d->life;
		o.seed = d->seed;
		o.heat = 0.0f;
		o.density = d->amount * (water ? s.worldReactionStrength : s.dustStrength);
		o.darkness = d->darkness;
		o.earth = d->earth;
		++added;
	}
}

// Craters belong to one match: forget them when the map changes or the clock restarts.
static void famCheckCraterMatch()
{
	const UnsignedInt frame = TheGameLogic ? TheGameLogic->getFrame() : 0u;
	if (!TheGlobalData || TheGlobalData->m_mapName != s_craterMap || frame < s_craterFrame)
	{
		s_craters.clear();
		for (FamExplosion &e : s_explosions)
			e.active = false;
		for (FamBlastPlume &p : s_blastPlumes)
			p.active = false;
		s_craterMap = TheGlobalData ? TheGlobalData->m_mapName : AsciiString();
	}
	s_craterFrame = frame;
}

void W3DPostProcess::addExplosion(float x, float y, float z, float reach, float r, float g, float b)
{
	addShockwave(x, y, z, reach);
	if (!TheGlobalData)
		return;
	// Fire-coloured pulses only: blue/green light (lasers, EMP, toxins) throws no sparks.
	const bool fiery = r >= b && r >= 0.25f && r + g > 0.5f;
	if (reach >= 35.0f)
		W3DTreeBuffer::addBlast(x, y, reach);
	// World reactions: a splash where it hit water (nothing below lands on the ground then),
	// soot up the wall of a building it hit.
	float waterZ = 0.0f;
	const bool onWater = (fiery || reach >= 30.0f) && FamWorld::blast(x, y, z, reach, &waterZ);
	const bool worldReactions = TheGlobalData->isWorldReactions();
	const bool inNuke = FamStrikes::insideNuke(x, y);
	if (!onWater && fiery && reach >= 30.0f && TheGlobalData->isDustDebris() && !inNuke)
	{
		// A blast on the ground throws out a ring of dust (air bursts throw none).
		const float ground = TheTerrainLogic ? TheTerrainLogic->getGroundHeight(x, y) : z;
		if (z - ground < 15.0f)
			FamFireSources::addBlastDust(x, y, ground, reach);
	}
	if (fiery && reach >= 25.0f && (TheGlobalData->isSparks() || TheGlobalData->isFireballs() || TheGlobalData->isFireLights() ||
		TheGlobalData->isDustDebris() || worldReactions))
	{
		const auto now = std::chrono::steady_clock::now();
		FamExplosion *slot = nullptr;
		float oldestAge = -1.0f;
		for (FamExplosion &e : s_explosions)
		{
			const float age = e.active ? std::chrono::duration<float>(now - e.start).count() : 1e9f;
			if (e.active && age < 0.15f && std::fabs(e.x - x) < 25.0f && std::fabs(e.y - y) < 25.0f)
			{
				e.reach = std::max(e.reach, reach); // one blast, several pulses
				slot = nullptr;
				oldestAge = -2.0f;
				break;
			}
			if (!e.active || age > kExplosionLife)
			{
				slot = &e;
				oldestAge = 1e9f;
				continue;
			}
			if (oldestAge < 1e8f && age > oldestAge)
			{
				oldestAge = age;
				slot = &e;
			}
		}
		if (slot && oldestAge > -2.0f)
		{
			const float ground = onWater ? waterZ : (TheTerrainLogic ? TheTerrainLogic->getGroundHeight(x, y) : z);
			*slot = FamExplosion{ x, y, z, reach, famHash(x + reach, y - z), std::min(ground, z), now, true, onWater };
		}
	}
	// Fiery blasts leave a rising cloud of smoke.
	if (fiery && reach >= 30.0f && TheGlobalData->isVolumetricSmoke() && !inNuke)
	{
		const auto now = std::chrono::steady_clock::now();
		FamBlastPlume *slot = nullptr;
		float faded = -1.0f;   // how far through its life the replaceable cloud is
		bool merged = false;
		bool coveredNearby = false;
		for (FamBlastPlume &b : s_blastPlumes)
		{
			const float age = b.active ? std::chrono::duration<float>(now - b.start).count() : 1e9f;
			if (b.active && age < 0.5f && std::fabs(b.x - x) < 30.0f && std::fabs(b.y - y) < 30.0f)
			{
				b.reach = std::max(b.reach, reach);
				merged = true;
				break;
			}
			if (b.active && age < b.life * 0.5f && std::fabs(b.x - x) < 60.0f && std::fabs(b.y - y) < 60.0f)
				coveredNearby = true;
			if (!b.active || age > b.life)
			{
				slot = &b;
				faded = 2.0f;
			}
			else if (faded <= 1.0f && age / b.life > faded)
			{
				faded = age / b.life;
				slot = &b;
			}
		}
		// All clouds busy: a blast inside a young cloud adds nothing new; otherwise the most
		// dissipated cloud makes way (never a fresh one, so nothing big vanishes).
		if (!merged && slot && faded < 2.0f && (coveredNearby || faded < 0.6f))
			slot = nullptr;
		if (!merged && slot)
		{
			const float ground = TheTerrainLogic ? TheTerrainLogic->getGroundHeight(x, y) : z;
			const float baseZ = (z - ground < 20.0f) ? ground : z; // air bursts stay up
			*slot = FamBlastPlume{ x, y, baseZ, reach, famHash(x - reach, y + z), std::clamp(9.0f + reach * 0.05f, 9.0f, 18.0f), now, true, 0.0f, 0.0f, now };
		}
	}
	// Big ground blasts leave a crater for the rest of the match.
	if (!onWater && fiery && reach >= 50.0f && TheGlobalData->isBattleDamage() && TheTerrainLogic)
	{
		famCheckCraterMatch();
		const float ground = TheTerrainLogic->getGroundHeight(x, y);
		if (std::fabs(z - ground) > 15.0f)
			return; // in the air
		const float radius = std::clamp(reach * 0.28f, 6.0f, 38.0f);
		for (FamCrater &c : s_craters)
		{
			const float dx = c.x - x, dy = c.y - y;
			if (dx * dx + dy * dy < (c.radius * 0.5f) * (c.radius * 0.5f))
			{
				c.radius = std::min(std::max(c.radius, radius) * 1.08f, 48.0f); // hit again: a bigger hole
				c.made = std::chrono::steady_clock::now();                       // and hot again
				return;
			}
		}
		if (s_craters.size() >= 96u)
			s_craters.erase(s_craters.begin());
		s_craters.push_back(FamCrater{ x, y, ground, radius, famHash(x, y), std::chrono::steady_clock::now() });
	}
}

// GeneralsX @feature Jarrod Strachan 25/12/2026 The settings for what this computer cannot draw count as off.
// FAM_PRETEND_GRAPHICS=basic or norays: as on a computer without Vulkan 1.3, or without ray tracing.
void W3DPostProcess_noteAbility()
{
	namespace Graphics = GeneralsX::Graphics;
	LPDIRECT3DDEVICE8 device = DX8Wrapper::_Get_D3D_Device8();
	if (!device || device->TestCooperativeLevel() != D3D_OK)
		return;
	static const std::string s_pretend = []() { const char *is = getenv("FAM_PRETEND_GRAPHICS"); return std::string(is ? is : ""); }();
	GraphicsAbility::Ability &ability = GraphicsAbility::now();
	ability.full = Graphics::isNativePostFXAvailable(device) && s_pretend != "basic";
	ability.rayTracing = Graphics::isNativeRayTracingAvailable(device) && s_pretend != "norays";
	ability.hdr = Graphics::isNativeHdrAvailable(device);

	// (told apart by its memory alone: names of cards are too many)
	const uint64_t memory = Graphics::graphicsMemory();
	ability.modest = ability.full && memory != 0u && memory < 6000000000ull;
	static Bool s_told = FALSE;
	static bool s_full = true;
	if (!s_told && ability.modest)
	{
		const GraphicsAbility::Start start = GraphicsAbility::start();
		const OptionPreferences chosen;
		GlobalData *g = TheWritableGlobalData;
		g->m_upscaling = chosen.getUpscaling(start.upscaling);
		g->m_sunShadows = chosen.getSunShadows(start.sunShadows);
		g->m_ambientOcclusion = chosen.getAmbientOcclusion(start.ambientOcclusion);
		g->m_surfaceReflections = chosen.getSurfaceReflections(start.surfaceReflections);
		g->m_volumetricSmoke = chosen.getVolumetricSmoke(start.volumetricSmoke);
		g->m_lightShafts = chosen.getLightShafts(start.lightShafts);
	}
	if (s_told && s_full == ability.full)
		return;
	s_told = TRUE;
	s_full = ability.full;
	ability.card = DX8Wrapper::Get_Current_Adapter_Identifier().Description;
	ability.driver = Graphics::getGraphicsDriverDisplayName(Graphics::getActiveGraphicsDriverName());
	ability.why = ability.full ? "" : Graphics::whyNotFullGraphics(&ability.chosen);
	if (ability.why.empty() && s_pretend == "basic")
		ability.why = ability.card + " has Vulkan 1.2.";
	fprintf(stderr, "INFO: %s (%.1f GB%s) with %s: %s graphics%s%s%s%s\n", ability.card.c_str(), double(memory) / 1e9, ability.modest ? ", lighter settings to start with" : "", ability.driver.c_str(), ability.full ? "full" : "reduced",
		ability.full && !ability.rayTracing ? ", no ray tracing" : "", ability.chosen ? ", the driver was chosen" : "",
		ability.why.empty() ? "" : ". ", ability.why.c_str());
	fflush(stderr);
}

// Texture upgrades: sharper filtering on the world's textures. Rendering below the screen's
// resolution (upscaling) picks blurrier mip levels than the screen needs, so the LOD bias makes up
// for it (log2 of the scale, as temporal upscalers expect); the strength adds a little on top.
static void famTextureUpgrades(float renderScale)
{
	const float k = static_cast<float>(TheGlobalData->getGraphicsStrength(GraphicsStrength::TEXTURE_UPGRADES));
	const float bias = std::max(std::log2(std::clamp(renderScale, 0.25f, 1.0f)) - 0.3f * k, -1.5f);
	GeneralsX::Graphics::setTextureUpgrade(TheGlobalData->isTextureUpgrades(), bias);
}

// The AI texture upscaler's settings, and its model the first time it is on. Each frame, and
// before a map's ground tiles are read (which can be before the first frame).
void W3DPostProcess_loadTextureUpscaler()
{
	if (!TheGlobalData)
		return;
	// AI texture upscaling: the model ships with the game (upscaler/FamUpscaler.bin, beside the
	// program's folder); the upscaled textures are kept in the player's own data folder.
	static const std::string s_modelPath = []() {
		char buf[4096] = {};
#if defined(__APPLE__)
		uint32_t size = sizeof(buf);
		if (_NSGetExecutablePath(buf, &size) == 0)
		{
			char real[PATH_MAX];
			if (realpath(buf, real))
				strlcpy(buf, real, sizeof(buf));
		}
#elif defined(_WIN32)
		GetModuleFileNameA(nullptr, buf, sizeof(buf) - 1);
#else
		const ssize_t n = readlink("/proc/self/exe", buf, sizeof(buf) - 1);
		if (n > 0)
			buf[n] = 0;
#endif
		std::string dir(buf);
		const size_t slash = dir.find_last_of("/\\");
		dir = (slash == std::string::npos) ? std::string(".") : dir.substr(0, slash);
		for (const char *rel : { "/../upscaler/FamUpscaler.bin", "/upscaler/FamUpscaler.bin" })
		{
			const std::string candidate = dir + rel;
			if (FILE *f = fopen(candidate.c_str(), "rb"))
			{
				fclose(f);
				return candidate;
			}
		}
		return dir + "/upscaler/FamUpscaler.bin";
	}();
	static const std::string s_cacheDir = []() {
		std::string dir = TheGlobalData->getPath_UserData().str();
		if (!dir.empty() && dir.back() != '/' && dir.back() != '\\')
			dir += '/';
		return dir + "TextureCache";
	}();
	GeneralsX::Graphics::setAiTextureUpscaling(TheGlobalData->isAiUpscaling(), static_cast<float>(TheGlobalData->getGraphicsStrength(GraphicsStrength::AI_UPSCALING)),
		s_modelPath.c_str(), s_cacheDir.c_str());
}

static GeneralsX::Graphics::PostFXSettings buildNativePostFXSettings()
{
	using GeneralsX::Graphics::PostFXQuality;
	GeneralsX::Graphics::PostFXSettings s;
	if (!TheGlobalData)
		return s;
	const Int ao = TheGlobalData->getAmbientOcclusionLevel();
	s.ambientOcclusion = ao > 0;
	s.aoQuality = (ao <= 1) ? PostFXQuality::Low : (ao == 2 ? PostFXQuality::Medium : PostFXQuality::High);
	// Per-effect strengths from the graphics menu (1 = the built-in look).
	auto strength = [](Int id) { return static_cast<float>(TheGlobalData->getGraphicsStrength(id)); };
	s.aoIntensity = ((ao >= 3) ? 1.15f : 1.0f) * strength(GraphicsStrength::AMBIENT_OCCLUSION);
	s.bloom = TheGlobalData->isPostProcessBloom();
	s.bloomIntensity *= strength(GraphicsStrength::BLOOM);
	s.filmic = TheGlobalData->isPostProcessFilmic();
	s.exposure *= 0.75f + 0.25f * strength(GraphicsStrength::TONE_MAPPING); // 0.84 .. 1.4
	s.colourGrading = TheGlobalData->isColourGrading();
	{
		const float k = strength(GraphicsStrength::COLOUR_GRADING);
		s.contrast = 1.0f + (s.contrast - 1.0f) * k;
		s.saturation = 1.0f + (s.saturation - 1.0f) * k;
		s.warmth *= k;
	}
	s.vignette = TheGlobalData->isPostProcessVignette();
	s.vignetteStrength *= strength(GraphicsStrength::VIGNETTE);
	s.sharpen = TheGlobalData->isPostProcessSharpen();
	s.sharpenAmount *= strength(GraphicsStrength::SHARPEN);
	s.antiAliasing = TheGlobalData->isPostProcessFXAA();

	// Sun shadow maps (independent of the post-processing master switch).
	const Int shadows = TheGlobalData->getSunShadowLevel();
	s.sunShadows = shadows > 0;
	s.shadowQuality = (shadows <= 1) ? PostFXQuality::Low : (shadows == 2 ? PostFXQuality::Medium : PostFXQuality::High);
	s.shadowIntensity *= strength(GraphicsStrength::SHADOWS);
	const Coord3D &sunRay = TheGlobalData->m_terrainLightPos[0]; // direction the sunlight travels
	s.sunDirection[0] = sunRay.x;
	s.sunDirection[1] = sunRay.y;
	s.sunDirection[2] = sunRay.z;
	{
		// Many maps light the terrain from a low sun, which casts shadows several times longer
		// than whatever casts them (a flying helicopter's shadow landed far across the map).
		// Shadows use a sun at least 50 degrees up, keeping its compass direction.
		const float len = std::sqrt(sunRay.x * sunRay.x + sunRay.y * sunRay.y + sunRay.z * sunRay.z);
		if (len > 1e-4f)
		{
			float x = sunRay.x / len, y = sunRay.y / len, z = sunRay.z / len;
			const float kMinDown = 0.766f; // sin(50 degrees)
			if (-z < kMinDown)
			{
				const float h = std::sqrt(x * x + y * y);
				const float hs = (h > 1e-4f) ? std::sqrt(1.0f - kMinDown * kMinDown) / h : 0.0f;
				x *= hs;
				y *= hs;
				z = -kMinDown;
			}
			s.sunDirection[0] = x;
			s.sunDirection[1] = y;
			s.sunDirection[2] = z;
		}
	}
	// Aircraft in flight: their shadows are cast from lower down (see PostFXAirborne).
	s.airborneCount = 0u;
	if (TheGameClient && TheTerrainLogic)
	{
		for (Drawable *d = TheGameClient->firstDrawable(); d && s.airborneCount < GeneralsX::Graphics::kMaxPostFXAirborne;
			 d = d->getNextDrawable())
		{
			if (!d->isKindOf(KINDOF_AIRCRAFT) || !d->getTemplate() || !FamSight::sees(d))
			{
				continue;
			}
			const Coord3D *pos = d->getPosition();
			const float ground = TheTerrainLogic->getGroundHeight(pos->x, pos->y);
			if (pos->z - ground < 8.0f)
			{
				continue; // landed
			}
			GeneralsX::Graphics::PostFXAirborne &a = s.airborne[s.airborneCount++];
			a.position[0] = pos->x;
			a.position[1] = pos->y;
			a.position[2] = pos->z;
			a.ground = ground;
			const float r = d->getTemplate()->getTemplateGeometryInfo().getBoundingSphereRadius();
			a.radius = (r > 1.0f) ? (std::min)(r, 120.0f) : 30.0f;
		}
	}
	// Current terrain lighting (time of day and script changes already applied).
	auto luma = [](const RGBColor &c) { return 0.2126f * c.red + 0.7152f * c.green + 0.0722f * c.blue; };
	const Int numLights = (TheGlobalData->m_numGlobalLights > 0 && TheGlobalData->m_numGlobalLights <= MAX_GLOBAL_LIGHTS)
		? TheGlobalData->m_numGlobalLights : 1;
	s.sunDiffuseLuma = luma(TheGlobalData->m_terrainDiffuse[0]);
	s.sunAmbientLuma = 0.0f;
	for (Int i = 0; i < numLights; ++i)
	{
		s.sunAmbientLuma += luma(TheGlobalData->m_terrainAmbient[i]);
		if (i > 0)
			s.sunAmbientLuma += luma(TheGlobalData->m_terrainDiffuse[i]) * 0.5f; // fill lights still reach shadowed areas
	}
	if (s.sunDiffuseLuma < 0.05f)
		s.sunShadows = false; // no meaningful direct sunlight (e.g. night maps)
	const Int rt = TheGlobalData->getRayTracingLevel();
	s.rayTracing = static_cast<uint32_t>((rt < 0) ? 0 : (rt > 3 ? 3 : rt));

	// Dynamic lights and water reflections (rendering only; game logic never sees them).
	s.dynamicLights = TheGlobalData->isDynamicLights();
	s.waterReflections = TheGlobalData->isWaterReflections();
	s.dynamicLightStrength = strength(GraphicsStrength::DYNAMIC_LIGHTS);
	s.reflectionStrength = strength(GraphicsStrength::WATER_REFLECTIONS);
	// Fire & Manoeuvre: shock waves, lit smoke, water and surface detail, weather, HDR, upscaling.
	s.litSmoke = TheGlobalData->isLitSmoke();
	s.litSmokeStrength = strength(GraphicsStrength::LIT_SMOKE);
	s.waterDetail = TheGlobalData->isWaterDetail();
	s.waterDetailStrength = strength(GraphicsStrength::WATER_DETAIL);
	// Surface Detail is now drawn from the textures themselves in the per-pixel path (see
	// SceneLightingSettings::relief); the old reading of the finished picture is retired.
	s.surfaceDetail = false;
	s.surfaceDetailStrength = strength(GraphicsStrength::SURFACE_DETAIL);
	s.cloudShadows = TheGlobalData->isCloudShadows();
	s.cloudShadowStrength = strength(GraphicsStrength::CLOUD_SHADOWS);
	// Weather: the day/night cycle and dynamic weather drive rain, lightning, wind and clouds.
	const FamEnvironment::State &env = FamEnvironment::state();
	// GeneralsX @feature Fire & Manoeuvre 23/12/2026 Surface reflections: metal, glass, paint and wet ground.
	s.surfaceReflections = TheGlobalData->isSurfaceReflections();
	s.surfaceReflectionStrength = strength(GraphicsStrength::SURFACE_REFLECTIONS);
	s.wetness = (TheGlobalData->isWetGround() && TheWeatherSetting && TheWeatherSetting->m_snowEnabled)
		? std::min((s.surfaceReflections ? 0.3f : 0.6f) * strength(GraphicsStrength::WET_GROUND), 1.0f) : 0.0f; // (snow: a glint of ice, not puddles)
	if (TheGlobalData->isWetGround() && env.active)
		s.wetness = std::max(s.wetness, std::min(env.wetness * strength(GraphicsStrength::WET_GROUND), 1.0f));
	if (TheGlobalData->isRain() && env.active)
	{
		s.rain = std::min(env.rain * strength(GraphicsStrength::RAIN), 1.5f);
		s.lightning = env.lightning * std::min(strength(GraphicsStrength::RAIN), 1.5f);
	}
	s.lightning = std::max(s.lightning, FamStrikes::flash());
	s.cloudCover = env.active ? env.cloudCover : 0.5f;
	{
		const float speed = 6.0f + 14.0f * (env.active ? env.wind : 0.4f);
		s.windVelocity[0] = (env.active ? env.windX : 0.94f) * speed;
		s.windVelocity[1] = (env.active ? env.windY : 0.33f) * speed;
		// Integrated frame by frame: the wind turns and changes speed with the weather, and
		// velocity * total time would then swing every wind-carried pattern around (a cyclone).
		static std::chrono::steady_clock::time_point s_windLast;
		static bool s_windHaveLast = false;
		static double s_windOffX = 0.0, s_windOffY = 0.0;
		const auto windNow = std::chrono::steady_clock::now();
		const double wdt = s_windHaveLast ? std::clamp(std::chrono::duration<double>(windNow - s_windLast).count(), 0.0, 0.25) : 0.0;
		s_windLast = windNow;
		s_windHaveLast = true;
		s_windOffX = std::fmod(s_windOffX + s.windVelocity[0] * wdt, 1.0e5);
		s_windOffY = std::fmod(s_windOffY + s.windVelocity[1] * wdt, 1.0e5);
		s.windOffset[0] = static_cast<float>(s_windOffX);
		s.windOffset[1] = static_cast<float>(s_windOffY);
	}
	s.night = env.night;
	s.overcast = env.overcast;
	// GeneralsX @feature Fire & Manoeuvre 23/12/2026 Natural light: the map's own lights and the
	// sun's height, from which the driver works out real sunlight and sky light.
	s.naturalLight = TheGlobalData->isNaturalLight();
	s.naturalLightStrength = strength(GraphicsStrength::NATURAL_LIGHT);
	s.sunHeight = env.sunHeight;
	s.mapLights.count = std::min(numLights, GeneralsX::Graphics::kMaxMapLights);
	for (float &a : s.mapLights.ambient)
		a = 0.0f;
	for (Int i = 0; i < s.mapLights.count; ++i)
	{
		const RGBColor &a = TheGlobalData->m_terrainAmbient[i], &d = TheGlobalData->m_terrainDiffuse[i];
		const Coord3D &p = TheGlobalData->m_terrainLightPos[i]; // the way the light travels
		const float len = std::max(std::sqrt(p.x * p.x + p.y * p.y + p.z * p.z), 1e-4f);
		const float ambient[3] = { a.red, a.green, a.blue }, diffuse[3] = { d.red, d.green, d.blue }, along[3] = { p.x, p.y, p.z };
		for (int c = 0; c < 3; ++c)
		{
			s.mapLights.ambient[c] += ambient[c];
			s.mapLights.diffuse[i][c] = diffuse[c];
			s.mapLights.toward[i][c] = -along[c] / len;
		}
	}
	s.dynamicSky = TheGlobalData->isDynamicSky();
	s.skyStrength = strength(GraphicsStrength::DYNAMIC_SKY);
	{
		// Eyes adapt to the dark: night is clearly night (blue, dim, lit by fires and lights)
		// but what can be seen stays readable. Darkening effects ease off with the light.
		const float n = std::min(1.0f, std::max(0.0f, env.night));
		// (Auto exposure measures the picture and adapts by itself instead.)
		if (!TheGlobalData->isAutoExposure())
			s.exposure *= 1.0f + 0.55f * n;
		s.aoIntensity *= 1.0f - 0.4f * n;
	}
	s.autoExposure = TheGlobalData->isAutoExposure();
	s.autoExposureStrength = strength(GraphicsStrength::AUTO_EXPOSURE);
	s.dynamicGrading = TheGlobalData->isDynamicGrading();
	if (s.dynamicGrading)
	{
		// The colour of the light for the time of day and the weather (the same night and dusk
		// the sky uses): golden and rich in low sun, cool blue and muted at night, grey, flat and
		// muted under storm cloud. The tint keeps brightness the same; it only changes colour.
		const float k = strength(GraphicsStrength::DYNAMIC_GRADING);
		// Natural light already has the colour of the hour: tint the picture less on top of it.
		const float lean = s.naturalLight ? 1.0f - 0.65f * std::min(s.naturalLightStrength, 1.0f) : 1.0f;
		auto smooth = [](float e0, float e1, float x) { const float t = std::clamp((x - e0) / (e1 - e0), 0.0f, 1.0f); return t * t * (3.0f - 2.0f * t); };
		const float night = std::clamp(env.active ? env.night : 0.0f, 0.0f, 1.0f);
		const float nightW = smooth(0.35f, 0.85f, night);
		const float dusk = std::clamp(1.0f - std::fabs(night * 2.0f - 1.0f) * 1.5f, 0.0f, 1.0f);
		const float ov = std::clamp(env.active ? env.overcast : 0.0f, 0.0f, 1.0f);
		const float rn = std::clamp(env.active ? env.rain : 0.0f, 0.0f, 1.0f);
		const float duskT[3] = { 1.10f, 0.97f, 0.84f };
		const float nightT[3] = { 0.82f, 0.92f, 1.12f };
		const float greyT[3] = { 0.96f, 0.99f, 1.04f };
		const float warm = dusk * (1.0f - 0.6f * ov);
		float tint[3];
		for (int c = 0; c < 3; ++c)
			tint[c] = (1.0f + (duskT[c] - 1.0f) * warm) * (1.0f + (nightT[c] - 1.0f) * nightW) * (1.0f + (greyT[c] - 1.0f) * ov);
		const float lum = 0.2126f * tint[0] + 0.7152f * tint[1] + 0.0722f * tint[2];
		for (int c = 0; c < 3; ++c)
			s.gradeTint[c] = 1.0f + (tint[c] / std::max(lum, 1e-3f) - 1.0f) * k * lean;
		const float sat = 0.08f * warm - 0.25f * nightW - 0.18f * ov - 0.06f * rn + 0.03f * (1.0f - ov) * (1.0f - nightW);
		s.gradeSaturation = std::max(1.0f + sat * k, 0.0f);
		s.gradeContrast = (0.06f * (1.0f - ov) * (1.0f - nightW) - 0.12f * ov - 0.05f * nightW) * k;
	}
	s.sparks = TheGlobalData->isSparks();
	s.sparkStrength = strength(GraphicsStrength::SPARKS);
	s.fireballs = TheGlobalData->isFireballs();
	s.fireballStrength = strength(GraphicsStrength::FIREBALLS);
	s.dustDebris = TheGlobalData->isDustDebris();
	s.dustStrength = strength(GraphicsStrength::DUST_DEBRIS);
	s.worldReactions = TheGlobalData->isWorldReactions();
	s.worldReactionStrength = strength(GraphicsStrength::WORLD_REACTIONS);
	s.explosionCount = 0u;
	if (s.sparks || s.fireballs || s.dustDebris || s.worldReactions)
	{
		const auto now = std::chrono::steady_clock::now();
		for (FamExplosion &e : s_explosions)
		{
			if (!e.active)
				continue;
			const float age = std::chrono::duration<float>(now - e.start).count();
			if (age > kExplosionLife)
			{
				e.active = false;
				continue;
			}
			GeneralsX::Graphics::PostFXExplosion &o = s.explosion[s.explosionCount++];
			o.position[0] = e.x; o.position[1] = e.y; o.position[2] = e.z;
			o.reach = e.reach;
			o.age = age;
			o.seed = e.seed;
			o.ground = e.ground;
			// Clods of earth fly from blasts on the ground; bigger blasts throw more.
			o.dirt = (s.dustDebris && !e.water && e.z - e.ground < 15.0f) ? std::clamp(e.reach / 100.0f, 0.35f, 1.0f) : 0.0f;
			// Blasts in water throw up spray instead (negative: drops of water).
			if (e.water)
				o.dirt = s.worldReactions ? -std::clamp(e.reach / 90.0f, 0.4f, 1.0f) : 0.0f;
		}
	}
	const bool battleDamage = TheGlobalData->isBattleDamage() && TheGlobalData->isEnablePostProcessing();
	s.craterStrength = battleDamage ? strength(GraphicsStrength::BATTLE_DAMAGE) : 0.0f;
	s.craterCount = 0u;
	if (s.worldReactions)
	{
		// Soot scorched up the walls of buildings that were hit (same list as the craters).
		for (const FamWorld::Scorch &c : FamWorld::scorches())
		{
			if (s.craterCount >= GeneralsX::Graphics::kMaxPostFXCraters / 2u)
				break;
			GeneralsX::Graphics::PostFXCrater &o = s.crater[s.craterCount++];
			o.position[0] = c.x; o.position[1] = c.y; o.position[2] = c.z;
			o.radius = c.radius;
			o.seed = c.seed;
			o.kind = 1.0f;
			o.pad = s.worldReactionStrength;
		}
	}
	// Ground melted by a particle cannon, glowing until it has cooled.
	for (const FamStrikes::Burn &b : FamStrikes::burns())
	{
		if (s.craterCount >= GeneralsX::Graphics::kMaxPostFXCraters)
			break;
		GeneralsX::Graphics::PostFXCrater &o = s.crater[s.craterCount++];
		for (int i = 0; i < 3; ++i)
		{
			o.position[i] = b.a[i];
			o.end[i] = b.b[i];
		}
		o.radius = b.wide;
		o.seed = b.seed;
		o.kind = 2.0f;
		o.pad = b.burnt();
		o.heat = b.heatA() * std::min(FamStrikes::strength(), 1.5f);
		o.endHeat = b.heatB() * std::min(FamStrikes::strength(), 1.5f);
	}
	if (battleDamage)
	{
		famCheckCraterMatch();
		const size_t room = GeneralsX::Graphics::kMaxPostFXCraters - s.craterCount;
		const size_t first = (s_craters.size() > room) ? s_craters.size() - room : 0u;
		const auto now = std::chrono::steady_clock::now();
		for (size_t i = first; i < s_craters.size(); ++i)
		{
			GeneralsX::Graphics::PostFXCrater &o = s.crater[s.craterCount++];
			o.position[0] = s_craters[i].x; o.position[1] = s_craters[i].y; o.position[2] = s_craters[i].z;
			o.radius = s_craters[i].radius;
			o.seed = s_craters[i].seed;
			// World reactions: a fresh crater's embers glow, then die away over half a minute.
			const float age = std::chrono::duration<float>(now - s_craters[i].made).count();
			o.heat = s.worldReactions ? s.worldReactionStrength * std::exp(-age / 9.0f) * std::clamp(age / 0.4f, 0.0f, 1.0f) : 0.0f;
			if (o.heat < 0.01f)
				o.heat = 0.0f;
		}
	}
	s.craters = s.craterCount > 0u;
	// The shape of the ground, for what grows, burns and hangs on it.
	const FamGround::HeightField &field = FamGround::heightField();
	if (!field.heights.empty())
	{
		s.heightField = field.heights.data();
		s.heightFieldSize[0] = field.width; s.heightFieldSize[1] = field.height;
		s.heightFieldOrigin[0] = field.originX; s.heightFieldOrigin[1] = field.originY;
		s.heightFieldSpacing = field.spacing;
		s.heightFieldVersion = field.version;
	}
	// Ground detail: grass and scrub, rock detail on cliffs.
	s.groundDetail = TheGlobalData->isGroundDetail();
	s.groundDetailStrength = strength(GraphicsStrength::GROUND_DETAIL);
	s.pusherCount = 0u;
	if (s.groundDetail)
	{
		// The light on open ground now, so grass is told by the ground's own colour: blue moonlight
		// made olive grass look grey, and none grew at night.
		float light[3] = {};
		const int lights = std::clamp(static_cast<int>(TheGlobalData->m_numGlobalLights), 1, static_cast<int>(MAX_GLOBAL_LIGHTS));
		for (int i = 0; i < lights; ++i)
		{
			const RGBColor &a = TheGlobalData->m_terrainAmbient[i], &d = TheGlobalData->m_terrainDiffuse[i];
			const Coord3D &p = TheGlobalData->m_terrainLightPos[i];
			const float len = std::sqrt(p.x * p.x + p.y * p.y + p.z * p.z);
			const float up = (len > 1e-4f) ? std::clamp(-p.z / len, 0.0f, 1.0f) : 0.7f;
			light[0] += a.red + d.red * up; light[1] += a.green + d.green * up; light[2] += a.blue + d.blue * up;
		}
		const float mean = (light[0] + light[1] + light[2]) / 3.0f;
		for (int c = 0; c < 3; ++c)
			s.groundLight[c] = (mean > 0.02f) ? std::clamp(light[c] / mean, 0.3f, 2.0f) : 1.0f;
		// Blasts flatten the grass around them for a moment, outward from the blast.
		const auto now = std::chrono::steady_clock::now();
		for (const FamExplosion &e : s_explosions)
		{
			if (!e.active || e.water || s.pusherCount >= 16u)
				continue;
			const float age = std::chrono::duration<float>(now - e.start).count();
			if (age > 2.5f || e.z - e.ground > 25.0f)
				continue;
			GeneralsX::Graphics::PostFXPusher &o = s.pusher[s.pusherCount++];
			o.position[0] = e.x; o.position[1] = e.y;
			o.radius = std::clamp(e.reach * 0.6f, 15.0f, 90.0f) * std::min(1.0f, 0.4f + age * 3.0f);
			o.strength = 2.0f * std::exp(-age * 1.6f);
		}
		for (const FamGround::Pusher &p : FamGround::pushers())
		{
			if (s.pusherCount >= GeneralsX::Graphics::kMaxPostFXPushers)
				break;
			GeneralsX::Graphics::PostFXPusher &o = s.pusher[s.pusherCount++];
			o.position[0] = p.x; o.position[1] = p.y;
			o.radius = p.radius;
			o.strength = p.strength;
		}
	}
	// Splashes and wakes on the water.
	s.rippleCount = 0u;
	if (s.worldReactions)
	{
		std::vector<const FamWorld::Ripple *> order;
		for (const FamWorld::Ripple &r : FamWorld::ripples())
			order.push_back(&r);
		std::sort(order.begin(), order.end(), [](const FamWorld::Ripple *a, const FamWorld::Ripple *b) { return a->serial < b->serial; });
		for (const FamWorld::Ripple *r : order)
		{
			if (s.rippleCount >= GeneralsX::Graphics::kMaxPostFXRipples)
				break;
			GeneralsX::Graphics::PostFXRipple &o = s.ripple[s.rippleCount++];
			o.position[0] = r->x; o.position[1] = r->y; o.position[2] = r->z;
			o.age = r->age;
			o.size = r->size;
			o.strength = r->strength;
			o.kind = static_cast<float>(r->kind);
			o.life = r->life;
		}
	}
	// Volumetric smoke: explosion clouds and the columns over fires and wrecks.
	s.volumetricSmoke = TheGlobalData->isVolumetricSmoke();
	s.smokeStrength = strength(GraphicsStrength::VOLUMETRIC_SMOKE);
	s.plumeCount = 0u;
	s.gasClouds = TheGlobalData->isGasClouds();
	s.gasStrength = strength(GraphicsStrength::GAS_CLOUDS);
	if (s.gasClouds)
	{
		// First, so gas (which hurts) always has a place.
		for (const FamFireSources::Gas &c : FamFireSources::gases())
		{
			if (c.amount < 0.02f)
				continue;
			GeneralsX::Graphics::PostFXPlume &o = s.plume[s.plumeCount++];
			o.gas = true;
			o.position[0] = c.x; o.position[1] = c.y; o.position[2] = c.z;
			o.radius = c.radius * FamStrikes::toxinSpread(c.x, c.y, c.age);
			o.height = -2.0f;
			o.age = c.age;
			o.seed = c.seed;
			o.density = c.amount * s.gasStrength;
			o.color[0] = c.r; o.color[1] = c.g; o.color[2] = c.b;
		}
	}
	if (s.gasClouds)
	{
		// A Scud's toxin splashes up and out over the ground before the pool it leaves lies still.
		for (const FamStrikes::Hit &h : FamStrikes::scudHits())
		{
			constexpr float kSplash = 2.6f;
			if (h.age >= kSplash || s.plumeCount >= 24u)
				continue;
			const FamFireSources::Gas *from = nullptr;
			for (const FamFireSources::Gas &c : FamFireSources::gases())
				if (std::hypot(c.x - h.x, c.y - h.y) < c.radius + 30.0f)
					from = &c;
			if (!from)
				continue; // (its warhead left none)
			const float t = h.age / kSplash;
			GeneralsX::Graphics::PostFXPlume &o = s.plume[s.plumeCount++];
			o.gas = true;
			o.position[0] = h.x; o.position[1] = h.y; o.position[2] = h.z + 14.0f * t * (1.0f - t) * 4.0f;
			o.radius = 10.0f + 26.0f * (1.0f - (1.0f - t) * (1.0f - t));
			o.height = -2.0f;
			o.age = h.age;
			o.seed = h.seed;
			o.density = 0.9f * (1.0f - t) * std::min(t * 8.0f, 1.0f) * s.gasStrength;
			o.color[0] = from->r; o.color[1] = from->g; o.color[2] = from->b;
		}
	}
	if (s.volumetricSmoke)
	{
		for (const FamStrikes::Nuke &n : FamStrikes::nukes())
			for (int part = 1; part <= 2; ++part)
			{
				const float life = (part == 1) ? FamStrikes::kNukeCloudLife : FamStrikes::kNukeWallLife;
				if (n.age >= life || s.plumeCount >= GeneralsX::Graphics::kMaxPostFXPlumes)
					continue;
				GeneralsX::Graphics::PostFXPlume &o = s.plume[s.plumeCount++];
				o.nuclear = part;
				o.position[0] = n.x; o.position[1] = n.y; o.position[2] = n.z;
				o.radius = n.reach;
				o.height = 1.0f;
				o.age = n.age;
				o.life = life;
				o.seed = n.seed;
				o.density = 1.0f;
			}
		// Smoke over the molten ground, every other stretch of it.
		for (const FamStrikes::Burn &b : FamStrikes::burns())
		{
			const float heat = b.heatB();
			if (b.id % 2u != 0u || heat < 0.08f || s.plumeCount >= 40u)
				continue;
			GeneralsX::Graphics::PostFXPlume &o = s.plume[s.plumeCount++];
			o.position[0] = (b.a[0] + b.b[0]) * 0.5f; o.position[1] = (b.a[1] + b.b[1]) * 0.5f; o.position[2] = b.b[2];
			o.radius = b.wide * 0.55f;
			o.height = 55.0f + 45.0f * heat;
			o.age = b.ageA;
			o.life = 0.0f;
			o.seed = b.seed;
			o.heat = 0.3f * heat;
			o.density = 0.35f * std::min(heat * 2.0f, 1.0f) * std::min(b.ageA, 1.0f);
			o.darkness = 0.6f;
		}
	}
	s.energyBeams = TheGlobalData->isEnergyBeams();
	s.beamStrength = strength(GraphicsStrength::ENERGY_BEAMS);
	s.puffCount = 0u;
	if (TheGlobalData->isDestruction())
		for (const FamDestruction::Puff &a : FamDestruction::puffs())
		{
			if (s.puffCount >= GeneralsX::Graphics::kMaxPostFXPuffs)
				break;
			GeneralsX::Graphics::PostFXPuff &o = s.puff[s.puffCount++];
			o.position[0] = a.x; o.position[1] = a.y; o.position[2] = a.z;
			o.radius = a.radius;
			o.flame = a.flame; o.smoke = a.smoke; o.seed = a.seed; o.age = a.age;
		}
	s.beamCount = 0u;
	if (s.energyBeams)
	{
		for (const FamCombat::Beam &b : FamCombat::beams())
		{
			if (s.beamCount >= GeneralsX::Graphics::kMaxPostFXBeams)
				break;
			GeneralsX::Graphics::PostFXBeam &o = s.beam[s.beamCount++];
			for (int i = 0; i < 3; ++i)
			{
				o.start[i] = b.start[i];
				o.end[i] = b.end[i];
			}
			o.color[0] = b.r; o.color[1] = b.g; o.color[2] = b.b;
			o.width = b.width;
			o.arc = b.arc;
			o.seed = static_cast<float>(b.id % 97u) / 97.0f;
		}
	}
	if (s.worldReactions)
	{
		// Wrecks and ruins left smouldering: a thin trail of smoke over each.
		for (const FamWorld::Smoulder &w : FamWorld::smoulders())
		{
			const float smoke = w.smoke();
			if (smoke < 0.02f || s.plumeCount >= 32u)
				continue;
			GeneralsX::Graphics::PostFXPlume &o = s.plume[s.plumeCount++];
			o.position[0] = w.x; o.position[1] = w.y; o.position[2] = w.z;
			o.radius = std::clamp(w.size * 0.22f, 4.0f, 12.0f);
			o.height = 70.0f + 50.0f * smoke;
			o.age = w.age;
			o.life = 0.0f;
			o.seed = w.seed;
			o.heat = 0.25f * w.glow();
			o.density = 0.45f * smoke * s.worldReactionStrength;
			o.darkness = 0.6f;
		}
	}
	if (s.volumetricSmoke)
	{
		const auto now = std::chrono::steady_clock::now();
		for (FamBlastPlume &b : s_blastPlumes)
		{
			if (!b.active || s.plumeCount >= GeneralsX::Graphics::kMaxPostFXPlumes)
				continue;
			const float age = std::chrono::duration<float>(now - b.start).count();
			if (age > b.life)
			{
				b.active = false;
				continue;
			}
			const float ddt = std::clamp(std::chrono::duration<float>(now - b.lastDrift).count(), 0.0f, 0.25f);
			b.lastDrift = now;
			b.driftX += s.windVelocity[0] * 0.4f * ddt;
			b.driftY += s.windVelocity[1] * 0.4f * ddt;
			GeneralsX::Graphics::PostFXPlume &o = s.plume[s.plumeCount++];
			o.position[0] = b.x + b.driftX; o.position[1] = b.y + b.driftY; o.position[2] = b.z;
			o.radius = std::clamp(b.reach * 0.32f, 10.0f, 55.0f);
			o.height = 0.0f;
			o.age = age;
			o.life = b.life;
			o.seed = b.seed;
			o.heat = std::clamp(b.reach / 80.0f, 0.6f, 1.5f);
			o.density = 1.0f;
			o.darkness = 0.55f;
		}
		famAddDustPlumes(s);
		// Destroyed buildings: a thick column of smoke rises over the ruin and thins out over
		// most of a minute (before the fire columns, so it always has a place).
		if (TheGlobalData->isDestruction())
		{
			const float kd = strength(GraphicsStrength::DESTRUCTION);
			for (const FamDestruction::Collapse &c : FamDestruction::collapses())
			{
				if (c.age < 1.2f || s.plumeCount >= GeneralsX::Graphics::kMaxPostFXPlumes)
					continue;
				const float rise = std::clamp((c.age - 1.2f) / 3.0f, 0.0f, 1.0f);
				const float fade = 1.0f - std::clamp((c.age - 15.0f) / 30.0f, 0.0f, 1.0f);
				const float amount = rise * fade * fade;
				if (amount < 0.02f)
					continue;
				GeneralsX::Graphics::PostFXPlume &o = s.plume[s.plumeCount++];
				o.position[0] = c.x; o.position[1] = c.y; o.position[2] = c.z;
				o.radius = std::clamp(c.radius * 0.45f, 10.0f, 34.0f);
				o.height = std::clamp(150.0f + c.radius * 1.5f, 150.0f, 300.0f) * (0.4f + 0.6f * rise);
				o.age = c.age;
				o.life = 0.0f;
				o.seed = c.seed;
				o.drift[0] = 0.0f; o.drift[1] = 0.0f;
				o.heat = 0.5f * std::max(0.0f, 1.0f - c.age / 12.0f);
				o.density = std::clamp(0.9f * amount * kd, 0.0f, 1.3f);
				o.darkness = 0.55f;
			}
		}
		// Columns: the strongest sources first.
		std::vector<const FamFireSources::Source *> cols;
		for (const FamFireSources::Source &src : FamFireSources::sources())
			if (src.smoke + 0.6f * src.fire > 0.02f && src.column > 0.01f)
				cols.push_back(&src);
		std::sort(cols.begin(), cols.end(), [](const FamFireSources::Source *a, const FamFireSources::Source *b) {
			return (a->smoke + a->fire) * a->column > (b->smoke + b->fire) * b->column;
		});
		for (const FamFireSources::Source *src : cols)
		{
			if (s.plumeCount >= GeneralsX::Graphics::kMaxPostFXPlumes)
				break;
			GeneralsX::Graphics::PostFXPlume &o = s.plume[s.plumeCount++];
			const float amount = std::min(src->smoke + 0.6f * src->fire, 3.0f);
			o.position[0] = src->x; o.position[1] = src->y; o.position[2] = src->z;
			o.radius = std::clamp(src->spread * 0.5f + 6.0f, 7.0f, 34.0f);
			o.height = std::clamp(110.0f + 60.0f * amount, 110.0f, 300.0f);
			o.age = src->age;
			o.life = 0.0f;
			o.seed = src->seed;
			o.drift[0] = src->vx; o.drift[1] = src->vy;
			o.heat = std::min(src->fire, 1.5f);
			// Fades in and out smoothly with the amount of smoke (never pops at a threshold).
			const float t = std::clamp((amount - 0.02f) / 0.33f, 0.0f, 1.0f);
			o.density = std::clamp(0.2f + 0.35f * amount, 0.0f, 1.2f) * (t * t * (3.0f - 2.0f * t)) * src->column;
			o.darkness = std::clamp(std::max(src->darkness, 0.35f + 0.3f * std::min(src->fire, 1.0f)), 0.0f, 1.0f);
		}
	}
	else
		famAddDustPlumes(s);
	s.fireGlow = TheGlobalData->isFireGlow();
	s.fireGlowStrength = strength(GraphicsStrength::FIRE_GLOW);
	{
		const RGBColor &sky = TheGlobalData->m_terrainAmbient[0];
		const float m = std::max(1e-3f, std::max(sky.red, std::max(sky.green, sky.blue)));
		s.skyColor[0] = sky.red / m; s.skyColor[1] = sky.green / m; s.skyColor[2] = sky.blue / m;
	}
	s.depthOfField = TheGlobalData->isDepthOfField();
	s.depthOfFieldStrength = strength(GraphicsStrength::DEPTH_OF_FIELD);
	s.motionBlur = TheGlobalData->isMotionBlur();
	s.motionBlurStrength = strength(GraphicsStrength::MOTION_BLUR);
	s.hdrOutput = TheGlobalData->isHDROutput();
	s.hdrStrength = strength(GraphicsStrength::HDR_OUTPUT);
	{
		const Int up = TheGlobalData->getUpscalingLevel();
		s.renderScale = (up == 1) ? 0.5f : (up == 2 ? 0.67f : (up == 3 ? 0.77f : 1.0f));
	}
	famTextureUpgrades(s.renderScale);
	{
		W3DPostProcess_loadTextureUpscaler();
	}
	s.shockwaves = TheGlobalData->isShockwaves();
	s.shockwaveCount = 0u;
	if (s.shockwaves)
	{
		const auto now = std::chrono::steady_clock::now();
		const float k = strength(GraphicsStrength::SHOCKWAVES);
		for (FamShockwave &w : s_shockwaves)
		{
			if (!w.active)
				continue;
			const float t = std::chrono::duration<float>(now - w.start).count() / shockwaveDuration(w.maxRadius);
			if (t >= 1.0f)
			{
				w.active = false;
				continue;
			}
			GeneralsX::Graphics::PostFXShockwave &o = s.shockwave[s.shockwaveCount++];
			const float ease = 1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t);
			o.position[0] = w.x; o.position[1] = w.y; o.position[2] = w.z;
			o.radius = w.maxRadius * ease;
			o.width = std::max(6.0f, w.maxRadius * 0.12f);
			const float fade = (1.0f - t) * (1.0f - t);
			o.amplitude = 11.0f * k * fade * std::clamp(w.maxRadius / 120.0f, 0.5f, 1.5f);
			o.brightness = 0.06f * k * fade;
		}
	}
	// Every light there is goes in this list; LightKeeper then picks the ones to light.
	using GeneralsX::Graphics::LightKind;
	static std::vector<GeneralsX::Graphics::LightCandidate> s_candidates;
	s_candidates.clear();
	auto add = [&](LightKind kind, uint64_t id, float x, float y, float z, float r, float g, float b, float inner, float outer, float flicker) {
		GeneralsX::Graphics::LightCandidate c;
		c.kind = kind;
		c.id = id;
		c.flicker = flicker;
		c.light.position[0] = x; c.light.position[1] = y; c.light.position[2] = z;
		c.light.color[0] = r; c.light.color[1] = g; c.light.color[2] = b;
		c.light.innerRadius = inner; c.light.outerRadius = outer;
		s_candidates.push_back(c);
		return &s_candidates.back().light;
	};
	// A number that stays with a fire: its seed comes from where it was first seen.
	auto seedId = [](float seed) { uint32_t bits = 0u; std::memcpy(&bits, &seed, sizeof(bits)); return static_cast<uint64_t>(bits); };
	if (s.dynamicLights || s.litSmoke || s.volumetricSmoke)
	{
		for (uint32_t i = 0; i < s_frameLightCount; ++i)
		{
			GeneralsX::Graphics::LightCandidate c;
			c.light = s_frameLights[i];
			c.light.sourceRadius = std::clamp(c.light.outerRadius * 0.04f, 0.0f, 8.0f);
			s_candidates.push_back(c);
		}
	}
	int diagFlames = 0, diagCovered = 0, diagSources = 0, diagBurning = 0;
	// Fire lights: every fire and fireball lights its surroundings, flickering.
	if (TheGlobalData->isFireLights() && (s.dynamicLights || s.litSmoke || s.volumetricSmoke))
	{
		const float k = strength(GraphicsStrength::FIRE_LIGHTS);
		// Fires are measured against the map's own light as the map set it: many dark-looking
		// maps (night, dusk) still light the scene about as strongly as a day map, so a fixed
		// brightness vanished there. Not against the light of the moment: night falling (the
		// day/night cycle) or clouds leave a fire as bright as it was, so it stands out more.
		// 1.0 = as bright as the map's own light on open ground.
		const float mapLight = FamEnvironment::mapLightLevel();
		const float sceneLight = std::max((mapLight > 0.0f) ? mapLight : (s.sunAmbientLuma + 0.7f * s.sunDiffuseLuma), 0.15f);
		const float t = std::fmod(std::chrono::duration<float>(std::chrono::steady_clock::now().time_since_epoch()).count(), 1000.0f);
		// Fireballs: a big warm flash that dies over most of a second.
		const auto now = std::chrono::steady_clock::now();
		for (const FamExplosion &e : s_explosions)
		{
			if (!e.active)
				continue;
			const float age = std::chrono::duration<float>(now - e.start).count();
			const float life = 0.55f + 0.35f * std::clamp(e.reach / 150.0f, 0.0f, 1.0f);
			if (age >= life)
				continue;
			const float f = (1.0f - age / life);
			const float i = 2.2f * k * f * f * std::clamp(e.reach / 90.0f, 0.5f, 1.6f);
			const float outer = std::clamp(e.reach * 2.2f, 60.0f, 320.0f);
			add(LightKind::Fireball, 0u, e.x, e.y, e.z + 0.3f * e.reach, 1.0f * i, 0.62f * i, 0.3f * i, outer * 0.15f, outer, 1.0f)->sourceRadius =
				std::clamp(e.reach * 0.12f, 2.0f, 14.0f);
		}
		// Lasting fires, flickering.
		diagSources = static_cast<int>(FamFireSources::sources().size());
		std::vector<const FamFireSources::Source *> fires;
		for (const FamFireSources::Source &src : FamFireSources::sources())
			if (src.fire > 0.06f)
				fires.push_back(&src);
		for (const FamFireSources::Source *src : fires)
		{
			const float ph = src->seed * 40.0f;
			const float flicker = 0.82f + 0.1f * std::sin(t * 11.0f + ph) + 0.08f * std::sin(t * 23.7f + ph * 1.7f);
			const float amount = std::sqrt(std::min(src->fire, 3.0f));
			const float i = sceneLight * k * (1.6f + 1.2f * std::min(amount, 1.5f));
			const float outer = std::clamp(70.0f + 60.0f * amount + src->spread, 70.0f, 220.0f);
			add(LightKind::Fire, seedId(src->seed), src->x, src->y, src->z + 8.0f + src->spread * 0.3f, 1.0f * i, 0.5f * i, 0.17f * i, outer * 0.12f, outer, flicker);
		}
		// Small flames (burning debris, a flaming piece of a wreck): a little light each, low
		// and flickering fast. Those inside a fire already lit are left
		// to it.
		{
			diagBurning = static_cast<int>(fires.size());
			diagFlames = static_cast<int>(FamFireSources::flames().size());
			std::vector<const FamFireSources::Flame *> small;
			for (const FamFireSources::Flame &f : FamFireSources::flames())
			{
				bool covered = false;
				for (const FamFireSources::Source *src : fires)
				{
					const float dx = f.x - src->x, dy = f.y - src->y;
					if (dx * dx + dy * dy < 30.0f * 30.0f)
					{
						covered = true;
						break;
					}
				}
				if (!covered)
					small.push_back(&f);
				else
					++diagCovered;
			}
			for (const FamFireSources::Flame *f : small)
			{
				const float ph = static_cast<float>(f->id % 997u) * 0.731f;
				const float flicker = 0.75f + 0.13f * std::sin(t * 13.0f + ph) + 0.12f * std::sin(t * 29.3f + ph * 2.3f);
				const float amount = std::sqrt(f->amount);
				const float i = sceneLight * k * 1.2f * (1.4f + 1.0f * amount);
				const float outer = 42.0f + 40.0f * amount;
				add(LightKind::Flame, f->id, f->x, f->y, f->z + 2.5f, 1.0f * i, 0.5f * i, 0.17f * i, 2.0f, outer, flicker);
			}
		}
	}
	// Burning pieces of what was destroyed light the ground they fly over and lie on.
	if (TheGlobalData->isDestruction() && TheGlobalData->isFireLights() && (s.dynamicLights || s.litSmoke || s.volumetricSmoke))
	{
		const float mapLight = FamEnvironment::mapLightLevel();
		const float sceneLight = std::max((mapLight > 0.0f) ? mapLight : (s.sunAmbientLuma + 0.7f * s.sunDiffuseLuma), 0.15f);
		const float t = std::fmod(std::chrono::duration<float>(std::chrono::steady_clock::now().time_since_epoch()).count(), 1000.0f);
		for (const FamDestruction::Burning &b : FamDestruction::burning())
		{
			const float ph = static_cast<float>(b.id % 997u) * 0.731f;
			const float flicker = 0.75f + 0.13f * std::sin(t * 13.0f + ph) + 0.12f * std::sin(t * 29.3f + ph * 2.3f);
			const float i = sceneLight * strength(GraphicsStrength::FIRE_LIGHTS) * 1.2f * (1.2f + b.amount);
			add(LightKind::Flame, 0x200000000ull + b.id, b.x, b.y, b.z + 2.5f, 1.0f * i, 0.5f * i, 0.17f * i, 2.0f, 40.0f + 35.0f * b.amount, flicker);
		}
	}
	// Gas glows softly in its own colour on what stands in it and near it.
	if (s.gasClouds && (s.dynamicLights || s.litSmoke || s.volumetricSmoke))
	{
		const float mapLight = FamEnvironment::mapLightLevel();
		const float sceneLight = std::max((mapLight > 0.0f) ? mapLight : (s.sunAmbientLuma + 0.7f * s.sunDiffuseLuma), 0.15f);
		for (const FamFireSources::Gas &c : FamFireSources::gases())
		{
			if (c.amount < 0.03f)
				continue;
			const float i = 0.75f * sceneLight * c.amount * s.gasStrength;
			const float breathe = 0.93f + 0.07f * std::sin(c.age * 1.7f + c.seed * 20.0f);
			add(LightKind::Glow, 0x100000000ull + seedId(c.seed), c.x, c.y, c.z + 5.0f + c.radius * 0.25f, c.r * i, c.g * i, c.b * i,
				c.radius * 0.35f, c.radius * 1.7f + 18.0f, breathe)->sourceRadius = c.radius * 0.35f;
		}
	}
	// The superweapons light everything round them.
	if (FamStrikes::enabled() && (s.dynamicLights || s.litSmoke || s.volumetricSmoke))
	{
		const float k = FamStrikes::strength();
		const float t = std::fmod(std::chrono::duration<float>(std::chrono::steady_clock::now().time_since_epoch()).count(), 1000.0f);
		for (const FamStrikes::Nuke &n : FamStrikes::nukes())
		{
			if (n.age < 3.0f)
			{
				const float i = 9.0f * k * std::exp(-n.age / 0.5f);
				add(LightKind::Fireball, 0u, n.x, n.y, n.z + 90.0f, i, 0.93f * i, 0.8f * i, 250.0f, 1500.0f, 1.0f)->sourceRadius = 30.0f;
			}
			if (n.age < 12.0f)
			{
				const float i = 3.2f * k * std::exp(-n.age / 3.2f) * (1.0f - n.age / 12.0f);
				const float up = 30.0f + 0.6f * std::clamp(n.reach * 1.05f, 120.0f, 250.0f) * (1.0f - std::exp(-n.age / 2.3f));
				add(LightKind::Fireball, 0u, n.x, n.y, n.z + up, i, 0.48f * i, 0.16f * i, 60.0f, 650.0f, 1.0f)->sourceRadius = 30.0f;
			}
		}
		for (const FamStrikes::Contact &c : FamStrikes::contacts())
		{
			const float flicker = 0.9f + 0.06f * std::sin(t * 31.0f) + 0.04f * std::sin(t * 53.0f + 1.0f);
			const float i = 2.4f * k * flicker * std::clamp(c.wide / 12.0f, 0.5f, 1.2f);
			add(LightKind::Combat, 0u, c.x, c.y, c.z + 16.0f, 0.75f * i, 0.88f * i, i, 25.0f, 270.0f, 1.0f)->sourceRadius = 6.0f;
			add(LightKind::Combat, 0u, c.x, c.y, c.z + 120.0f, 0.4f * i, 0.5f * i, 0.62f * i, 25.0f, 260.0f, 1.0f)->sourceRadius = 8.0f;
		}
		for (const FamStrikes::Burn &b : FamStrikes::burns())
		{
			const float heat = b.heatB();
			if (b.id % 2u != 0u || heat < 0.05f)
				continue;
			const float i = 1.1f * k * heat * std::sqrt(heat);
			add(LightKind::Ember, 0x300000000ull + b.id, (b.a[0] + b.b[0]) * 0.5f, (b.a[1] + b.b[1]) * 0.5f, b.b[2] + 6.0f,
				i, 0.4f * i, 0.1f * i, b.wide, b.wide * 2.0f + 55.0f, 0.93f + 0.07f * std::sin(t * 3.1f + b.seed * 40.0f))->sourceRadius = b.wide * 0.6f;
		}
	}
	s.combatLighting = TheGlobalData->isCombatLighting();
	s.combatLightingStrength = strength(GraphicsStrength::COMBAT_LIGHTING);
	if (s.combatLighting)
	{
		// Muzzle flashes, tracers, missiles and beams (up to 16, strongest first).
		static std::vector<FamCombat::Light> s_combat;
		FamCombat::collect(s_combat);
		int added = 0;
		for (const FamCombat::Light &c : s_combat)
		{
			if (added >= 16)
				break;
			++added;
			const float k = s.combatLightingStrength;
			add(LightKind::Combat, 0u, c.x, c.y, c.z, c.r * k, c.g * k, c.b * k, c.inner, c.outer, 1.0f);
		}
	}
	// Night lights: headlights, floodlights and glowing power plants after dark (measured
	// against the map's own light, like fires, so they stand out as night falls).
	if (TheGlobalData->isNightLights() && (s.dynamicLights || s.litSmoke || s.volumetricSmoke) && FamNight::darkness() > 0.02f)
	{
		const float mapLight = FamEnvironment::mapLightLevel();
		const float sceneLight = std::max((mapLight > 0.0f) ? mapLight : (s.sunAmbientLuma + 0.7f * s.sunDiffuseLuma), 0.15f);
		const float k = strength(GraphicsStrength::NIGHT_LIGHTS) * sceneLight * FamNight::darkness();
		for (const FamNight::Lamp &n : FamNight::lamps())
		{
			const LightKind kind = (n.kind == FamNight::Lamp::HEADLIGHT) ? LightKind::Headlight :
				((n.kind == FamNight::Lamp::GLOW) ? LightKind::Glow : LightKind::Floodlight);
			GeneralsX::Graphics::PostFXLight *l = add(kind, n.id, n.x, n.y, n.z, n.r * k, n.g * k, n.b * k, n.inner, n.outer, n.flicker);
			l->direction[0] = n.dx; l->direction[1] = n.dy; l->direction[2] = n.dz;
			l->spotCos = n.spotCos;
		}
	}
	if (s.worldReactions && (s.dynamicLights || s.litSmoke || s.volumetricSmoke))
	{
		// Embers glowing in wrecks and ruins, flickering low.
		const float t = std::fmod(std::chrono::duration<float>(std::chrono::steady_clock::now().time_since_epoch()).count(), 1000.0f);
		for (const FamWorld::Smoulder &w : FamWorld::smoulders())
		{
			const float glow = w.glow();
			if (glow < 0.03f)
				continue;
			const float ph = w.seed * 50.0f;
			const float flicker = 0.75f + 0.15f * std::sin(t * 7.0f + ph) + 0.1f * std::sin(t * 17.3f + ph * 1.3f);
			const float i = 0.55f * glow * s.worldReactionStrength;
			const float outer = std::clamp(25.0f + w.size * 1.2f, 30.0f, 90.0f);
			add(LightKind::Ember, seedId(w.seed), w.x, w.y, w.z + 4.0f, 1.0f * i, 0.38f * i, 0.1f * i, outer * 0.1f, outer, flicker);
		}
	}
	// The lights to use, steadily: see LightKeeper. The view is last frame's while a frame is
	// being drawn; the margin around it is far wider than a frame's scrolling.
	LightKind lightKinds[GeneralsX::Graphics::kMaxPostFXLights] = {};
	{
		static GeneralsX::Graphics::LightKeeper s_keeper;
		static AsciiString s_keeperMap;
		static auto s_keeperLast = std::chrono::steady_clock::now();
		if (TheGlobalData->m_mapName != s_keeperMap)
		{
			s_keeperMap = TheGlobalData->m_mapName;
			s_keeper.clear();
		}
		const auto now = std::chrono::steady_clock::now();
		const float dt = std::clamp(std::chrono::duration<float>(now - s_keeperLast).count(), 0.0f, 0.1f);
		s_keeperLast = now;
		const CameraClass *camera = TheTacticalView ? static_cast<const W3DView *>(TheTacticalView)->get3DCamera() : nullptr;
		s.lightCount = s_keeper.select(s_candidates, dt, [camera](const float *p, float r) {
			return !camera || !camera->Cull_Sphere(SphereClass(Vector3(p[0], p[1], p[2]), r));
		}, s.lights, lightKinds);
	}
	{
		uint32_t diagKind[static_cast<size_t>(LightKind::Count)] = {};
		for (uint32_t i = 0; i < s.lightCount; ++i)
			++diagKind[static_cast<size_t>(lightKinds[i])];
		// Diagnostics: every 2 s while fires burn (60 entries at most per run), the light list
		// and the scene's own light level, to ~/Library/Logs/FireAndManoeuvre/fire-lights.log.
		static FILE *diagLog = nullptr;
		static bool diagTried = false;
		static int diagEntries = 0;
		static auto diagLast = std::chrono::steady_clock::now();
		const auto diagNow = std::chrono::steady_clock::now();
		if (FamDebug::flags().fireLog && diagEntries < 300 && (diagFlames > 0 || diagSources > 0) &&
			std::chrono::duration<float>(diagNow - diagLast).count() > 2.0f)
		{
			diagLast = diagNow;
			if (!diagTried || !diagLog)
			{
				diagTried = true;
				if (const std::string &dir = GeneralsX::Graphics::logFolder(); !dir.empty())
					diagLog = fopen((dir + "/fire-lights.log").c_str(), "w");
			}
			if (diagLog)
			{
				++diagEntries;
				fprintf(diagLog, "frame: sun diffuse %.3f ambient %.3f night %.2f; fire lights %d (strength %.2f), dynamic lights %d, ray tracing %u; "
					"fire sources %d (%d burning), flames %d (%d inside a lit fire); lights %u of %u: game %u, fireballs %u, combat %u, fires %u, small %u, headlights %u, floodlights %u, glows %u, embers %u\n",
					s.sunDiffuseLuma, s.sunAmbientLuma, s.night, TheGlobalData->isFireLights() ? 1 : 0, strength(GraphicsStrength::FIRE_LIGHTS),
					s.dynamicLights ? 1 : 0, s.rayTracing, diagSources, diagBurning, diagFlames, diagCovered, s.lightCount, static_cast<uint32_t>(s_candidates.size()),
					diagKind[0], diagKind[1], diagKind[2], diagKind[3], diagKind[4], diagKind[5], diagKind[6], diagKind[7], diagKind[8]);
				for (const FamFireSources::Source &src : FamFireSources::sources())
					fprintf(diagLog, "  source at %.0f %.0f %.0f: fire %.3f smoke %.3f spread %.1f\n", src.x, src.y, src.z, src.fire, src.smoke, src.spread);
				int shown = 0;
				for (const FamFireSources::Flame &f : FamFireSources::flames())
					if (shown++ < 12)
						fprintf(diagLog, "  flame at %.0f %.0f %.0f: amount %.3f\n", f.x, f.y, f.z, f.amount);
				const float sceneLight = std::max(s.sunDiffuseLuma + s.sunAmbientLuma, 0.12f);
				for (uint32_t i = 0; i < s.lightCount; ++i)
				{
					if (lightKinds[i] != LightKind::Fireball && lightKinds[i] != LightKind::Fire && lightKinds[i] != LightKind::Flame)
						continue;
					const GeneralsX::Graphics::PostFXLight &l = s.lights[i];
					const float lum = 0.2126f * l.color[0] + 0.7152f * l.color[1] + 0.0722f * l.color[2];
					fprintf(diagLog, "  light %u at %.0f %.0f %.0f: colour %.2f %.2f %.2f, radius %.0f..%.0f, ~%.2fx the scene's light at its centre\n",
						i, l.position[0], l.position[1], l.position[2], l.color[0], l.color[1], l.color[2], l.innerRadius, l.outerRadius, lum / sceneLight);
				}
				const FamFireSources::ScanCounts &sc = FamFireSources::scanCounts();
				fprintf(diagLog, "  particle systems: %d additive (%d with warm flames), %d alpha (%d warm and bright: flames drawn blended?), %d other types skipped, %d without a position\n",
					sc.additive, sc.additiveWarm, sc.alpha, sc.alphaWarm, sc.otherType, sc.noPosition);
				fflush(diagLog);
			}
		}
	}
	// Fire & Manoeuvre: bounce light, temporal AA, particle effects and atmosphere.
	const Int gi = TheGlobalData->getGlobalIlluminationLevel();
	s.globalIllumination = static_cast<uint32_t>((gi < 0) ? 0 : (gi > 3 ? 3 : gi));
	s.temporalAA = TheGlobalData->isTemporalAA();
	s.softParticles = TheGlobalData->isSoftParticles();
	s.heatDistortion = TheGlobalData->isHeatDistortion();
	s.lightShafts = TheGlobalData->isLightShafts() && s.sunDiffuseLuma >= 0.05f;
	s.atmosphericHaze = TheGlobalData->isAtmosphericHaze();
	s.bounceStrength = strength(GraphicsStrength::BOUNCE_LIGHT);
	s.softParticleStrength = strength(GraphicsStrength::SOFT_PARTICLES);
	s.heatStrength = strength(GraphicsStrength::HEAT_HAZE);
	s.lightShaftStrength = strength(GraphicsStrength::LIGHT_SHAFTS);
	s.hazeStrength = strength(GraphicsStrength::ATMOSPHERIC_HAZE);
	{
		// Sun colour from the terrain light; haze from the sky light (ambient), lifted
		// towards the sun colour and brightened to a pale tone.
		const RGBColor &sun = TheGlobalData->m_terrainDiffuse[0];
		const RGBColor &sky = TheGlobalData->m_terrainAmbient[0];
		const float sunMax = std::max(1e-3f, std::max(sun.red, std::max(sun.green, sun.blue)));
		s.sunColor[0] = sun.red / sunMax; s.sunColor[1] = sun.green / sunMax; s.sunColor[2] = sun.blue / sunMax;
		float h[3] = { sky.red * 0.6f + sun.red * 0.4f, sky.green * 0.6f + sun.green * 0.4f, sky.blue * 0.6f + sun.blue * 0.4f };
		h[2] += 0.08f; // air scatters blue
		const float hMax = std::max(1e-3f, std::max(h[0], std::max(h[1], h[2])));
		const float night = std::min(1.0f, std::max(0.25f, s.sunDiffuseLuma + s.sunAmbientLuma));
		for (int i = 0; i < 3; ++i)
			s.hazeColor[i] = std::min(1.0f, (h[i] / hMax) * 0.86f * night);
		// Cloud and rain thicken the air and grey it.
		if (env.active)
		{
			const float grey = 0.2126f * s.hazeColor[0] + 0.7152f * s.hazeColor[1] + 0.0722f * s.hazeColor[2];
			const float g = std::min(1.0f, 0.5f * env.overcast + 0.3f * env.rain);
			for (int i = 0; i < 3; ++i)
				s.hazeColor[i] = s.hazeColor[i] * (1.0f - g) + grey * g;
			s.hazeStrength *= 1.0f + 0.9f * env.overcast + 0.7f * env.rain;
		}
		// Dynamic sky: the haze takes on the colour of the sky at the horizon (warm at dusk and
		// dawn, deep blue at night, grey under cloud).
		if (s.dynamicSky)
		{
			const float n = std::clamp(env.night, 0.0f, 1.0f);
			const float nightW = std::clamp((n - 0.35f) / 0.5f, 0.0f, 1.0f);
			const float dusk = std::clamp(1.0f - std::fabs(n * 2.0f - 1.0f) * 1.5f, 0.0f, 1.0f);
			const float day[3] = { 0.74f, 0.8f, 0.9f }, dark[3] = { 0.1f, 0.13f, 0.22f }, warm[3] = { 0.9f, 0.6f, 0.45f };
			const float grey = std::clamp(env.overcast, 0.0f, 1.0f);
			const float w = std::clamp(0.5f * s.skyStrength, 0.0f, 0.8f);
			for (int i = 0; i < 3; ++i)
			{
				float h = day[i] + (dark[i] - day[i]) * nightW;
				h += (warm[i] - h) * dusk * 0.6f;
				const float g = 0.55f * (1.0f - nightW) + 0.12f * nightW;
				h += (g - h) * grey * 0.7f;
				s.hazeColor[i] += (h - s.hazeColor[i]) * w;
			}
		}
	}

	static const auto s_start = std::chrono::steady_clock::now();
	s.timeSeconds = std::chrono::duration<float>(std::chrono::steady_clock::now() - s_start).count();
	s.timeSeconds = std::fmod(s.timeSeconds, 3600.0f);
	// Debug menu: a marker on every light (kind, brightness against the map's light, reach).
	FamDebug::beginLights();
	if (FamDebug::flags().showLights)
	{
		const float sceneLight = std::max(s.sunAmbientLuma + 0.7f * s.sunDiffuseLuma, 0.15f);
		for (uint32_t i = 0; i < s.lightCount; ++i)
		{
			const GeneralsX::Graphics::PostFXLight &l = s.lights[i];
			const char kind = "GXCFfHBPE"[static_cast<size_t>(lightKinds[i])];
			const float lum = 0.2126f * l.color[0] + 0.7152f * l.color[1] + 0.0722f * l.color[2];
			FamDebug::noteLight(l.position[0], l.position[1], l.position[2], l.color[0], l.color[1], l.color[2], l.outerRadius, kind, lum / sceneLight);
		}
	}
	return s;
}

bool W3DPostProcess::beginScene()
{
	W3DPostProcess_noteAbility();
	// Fire & Manoeuvre: the day/night cycle and weather (re-lights the scene when needed).
	{ FAM_FRAME_TIME("weather, time of day"); FamEnvironment::update(); }
	{ FAM_FRAME_TIME("fires and smoke, finding"); FamFireSources::update(); }
	{ FAM_FRAME_TIME("world effects"); FamWorld::update(); }
	{ FAM_FRAME_TIME("world effects"); FamGround::update(); }
	{ FAM_FRAME_TIME("lights, finding"); FamCombat::update(); }
	{ FAM_FRAME_TIME("lights, finding"); FamNight::update(); }
	{ FAM_FRAME_TIME("world effects"); FamStrikes::update(); }
	for (const FamStrikes::Burst &b : FamStrikes::pendingBursts())
		addExplosion(b.x, b.y, b.z, b.reach, 1.0f, 0.62f, 0.3f);
	FamStrikes::pendingBursts().clear();
	// Buildings coming down: the bursts inside them go off as explosions (sparks, chunks,
	// fireballs, dust, light).
	{ FAM_FRAME_TIME("world effects"); FamDestruction::update(); }
	for (const FamDestruction::Burst &b : FamDestruction::pendingBursts())
		addExplosion(b.x, b.y, b.z, b.reach, 1.0f, 0.62f, 0.3f);
	FamDestruction::pendingBursts().clear();
	const bool newGround = TheTerrainRenderObject && TheTerrainRenderObject->getMap() && TheTerrainRenderObject->getMap()->refreshGround();
	// Fire & Manoeuvre: per-frame scene state for native drivers.
	GeneralsX::Graphics::resetNativeSceneState();
	if (LPDIRECT3DDEVICE8 lightDev = DX8Wrapper::_Get_D3D_Device8())
	{
		GeneralsX::Graphics::SceneLightingSettings lighting;
		const bool debugOff = FamDebug::flags().graphicsOff;
		lighting.perPixelLighting = !debugOff && TheGlobalData && TheGlobalData->isPerPixelLighting();
		lighting.materials = !debugOff && TheGlobalData && TheGlobalData->isMaterials();
		lighting.materialStrength = TheGlobalData ? static_cast<float>(TheGlobalData->getGraphicsStrength(GraphicsStrength::MATERIALS)) : 1.0f;
		lighting.surfaceReflections = !debugOff && TheGlobalData && TheGlobalData->isSurfaceReflections() &&
			TheGlobalData->getGraphicsStrength(GraphicsStrength::SURFACE_REFLECTIONS) > 0.0f;
		// Surface relief (the Surface Detail option) and close-up detail, read from the textures
		// at their own resolution in the per-pixel path; the ground is told apart by its textures.
		lighting.relief = !debugOff && TheGlobalData && TheGlobalData->isSurfaceDetail();
		lighting.reliefStrength = TheGlobalData ? static_cast<float>(TheGlobalData->getGraphicsStrength(GraphicsStrength::SURFACE_DETAIL)) : 1.0f;
		lighting.closeupDetail = !debugOff && TheGlobalData && TheGlobalData->isCloseupDetail();
		lighting.closeupDetailStrength = TheGlobalData ? static_cast<float>(TheGlobalData->getGraphicsStrength(GraphicsStrength::CLOSEUP_DETAIL)) : 1.0f;
		// The new ground materials carry their own height.
		lighting.groundHeightStrength = (!debugOff && TheGlobalData && TheGlobalData->isNewGround())
			? static_cast<float>(TheGlobalData->getGraphicsStrength(GraphicsStrength::NEW_GROUND)) : 0.0f;
		// (a map loaded with heights in its ground's alpha needs the driver to know, whatever the settings)
		if (TheTerrainRenderObject && TheTerrainRenderObject->getMap() && TheTerrainRenderObject->getMap()->hasGroundHeights())
			lighting.groundHeightStrength = std::max(lighting.groundHeightStrength, 0.01f);
		else
			lighting.groundHeightStrength = 0.0f;
		if (TheGlobalData)
		{
			// The light the ground's colours were baked with.
			const Coord3D &ray = TheGlobalData->m_terrainLightPos[0];
			const float len = std::sqrt(ray.x * ray.x + ray.y * ray.y + ray.z * ray.z);
			if (len > 1e-4f)
			{
				lighting.sunToward[0] = -ray.x / len;
				lighting.sunToward[1] = -ray.y / len;
				lighting.sunToward[2] = -ray.z / len;
			}
			auto lum = [](const RGBColor &c) { return 0.2126f * c.red + 0.7152f * c.green + 0.0722f * c.blue; };
			lighting.sunDiffuse = lum(TheGlobalData->m_terrainDiffuse[0]);
			const Int n = (TheGlobalData->m_numGlobalLights > 0 && TheGlobalData->m_numGlobalLights <= MAX_GLOBAL_LIGHTS)
				? TheGlobalData->m_numGlobalLights : 1;
			lighting.sunAmbient = 0.0f;
			for (Int i = 0; i < n; ++i)
				lighting.sunAmbient += lum(TheGlobalData->m_terrainAmbient[i]);
		}
		if ((newGround || lighting.relief || lighting.closeupDetail || lighting.groundHeightStrength > 0.0f) && TheTerrainRenderObject)
			TheTerrainRenderObject->famMarkTerrainTextures();
		// Rain-wet units and buildings (with Wet Ground on): as wet as the ground, drying with it.
		{
			const FamEnvironment::State &wenv = FamEnvironment::state();
			if (TheGlobalData && TheGlobalData->isWetGround() && wenv.active)
				lighting.wetness = std::min(wenv.wetness * static_cast<float>(TheGlobalData->getGraphicsStrength(GraphicsStrength::WET_GROUND)), 1.0f);
		}
		GeneralsX::Graphics::setNativeSceneLighting(lightDev, lighting);
	}

	s_frameLightCount = 0u;
	m_shakesPicture = false;
	if (!TheGlobalData || !(TheGlobalData->isEnablePostProcessing() || TheGlobalData->getSunShadowLevel() > 0 ||
		TheGlobalData->isDynamicLights() || TheGlobalData->isWaterReflections() ||
		TheGlobalData->getGlobalIlluminationLevel() > 0 || TheGlobalData->isSoftParticles() ||
		TheGlobalData->isTemporalAA() || TheGlobalData->isHeatDistortion() || TheGlobalData->isLightShafts() ||
		TheGlobalData->isAtmosphericHaze() || TheGlobalData->isColourGrading() || TheGlobalData->isHDROutput() ||
		TheGlobalData->getUpscalingLevel() > 0 || TheGlobalData->isShockwaves() || TheGlobalData->isLitSmoke() ||
		TheGlobalData->isWaterDetail() || TheGlobalData->isSurfaceDetail() || TheGlobalData->isCloudShadows() ||
		TheGlobalData->isWetGround() || TheGlobalData->isRain() || TheGlobalData->isSparks() ||
		TheGlobalData->isFireballs() || TheGlobalData->isDepthOfField() || TheGlobalData->isMotionBlur() ||
		TheGlobalData->isBattleDamage() || TheGlobalData->isVolumetricSmoke() || TheGlobalData->isFireGlow() ||
		TheGlobalData->isFireLights() || TheGlobalData->isGasClouds() || TheGlobalData->isEnergyBeams() || TheGlobalData->isSuperweapons()))
	{
		// GeneralsX @bugfix Jarrod Strachan 25/12/2026 With the main switch off the original textures come back too.
		if (TheGlobalData)
		{
			famTextureUpgrades(1.0f);
			W3DPostProcess_loadTextureUpscaler();
		}
		return false;
	}

	if (!TheDisplay || !TheDisplay->getFirstView())
		return false;

	LPDIRECT3DDEVICE8 pDev = DX8Wrapper::_Get_D3D_Device8();
	if (!pDev || pDev->TestCooperativeLevel() != D3D_OK)
		return false;

	const GeneralsX::Graphics::PostFXSettings nativeSettings = buildNativePostFXSettings();
	const bool nativeFX = GraphicsAbility::full() && nativeSettings.anyEnabled();

	// GeneralsX @bugfix Mr. Meeseeks 10/12/2026 Skip offscreen post-processing pass when no enabled effect shader is available.
	// Fire & Manoeuvre: filmic tone mapping falls back to the legacy HDR tone map on drivers without native post-FX.
	const bool canBloom = TheGlobalData->isPostProcessBloom() && m_psBloomExtract != 0 && m_psBloomBlur4Tap != 0 &&
		(m_psBloomComposite != 0 || m_psBloomCompositeHDR != 0);
	const bool canHDR = (TheGlobalData->isPostProcessHDR() || TheGlobalData->isPostProcessFilmic()) &&
		(m_psToneMapOnly != 0 || m_psBloomCompositeHDR != 0);
	const bool canFXAA = TheGlobalData->isPostProcessFXAA() && m_psFXAA != 0;
	if (!nativeFX && !canBloom && !canHDR && !canFXAA)
		return false;

	int curWidth = TheDisplay ? TheDisplay->getWidth() : 0;
	int curHeight = TheDisplay ? TheDisplay->getHeight() : 0;
	if (curWidth <= 0 || curHeight <= 0)
	{
		int bits = 32;
		bool windowed = true;
		WW3D::Get_Render_Target_Resolution(curWidth, curHeight, bits, windowed);
	}
	if (curWidth <= 0 || curHeight <= 0)
	{
		curWidth = m_sceneWidth > 0 ? m_sceneWidth : 800;
		curHeight = m_sceneHeight > 0 ? m_sceneHeight : 600;
	}

	if (!m_sceneSurface || m_sceneWidth != curWidth || m_sceneHeight != curHeight)
	{
		if (!reacquireResources())
			return false;
	}

	// Save active render target, depth stencil, and viewport
	if (m_savedRenderTarget) { m_savedRenderTarget->Release(); m_savedRenderTarget = nullptr; }
	if (m_savedDepthBuffer) { m_savedDepthBuffer->Release(); m_savedDepthBuffer = nullptr; }

	pDev->GetRenderTarget(&m_savedRenderTarget);
	pDev->GetDepthStencilSurface(&m_savedDepthBuffer);
	pDev->GetViewport(&m_savedViewport);

	if (!m_savedRenderTarget || !m_savedDepthBuffer)
	{
		if (m_savedRenderTarget) { m_savedRenderTarget->Release(); m_savedRenderTarget = nullptr; }
		if (m_savedDepthBuffer) { m_savedDepthBuffer->Release(); m_savedDepthBuffer = nullptr; }
		return false;
	}

	// Select depth surface: prefer saved device depth buffer if non-multisampled and matching dimensions,
	// otherwise fall back to dedicated non-MSAA scene depth surface
	D3DSURFACE_DESC savedDepthDesc;
	bool canUseSavedDepth = false;
	if (m_savedDepthBuffer && SUCCEEDED(m_savedDepthBuffer->GetDesc(&savedDepthDesc)))
	{
		if (savedDepthDesc.MultiSampleType == D3DMULTISAMPLE_NONE &&
		    (int)savedDepthDesc.Width >= m_sceneWidth &&
		    (int)savedDepthDesc.Height >= m_sceneHeight)
		{
			canUseSavedDepth = true;
		}
	}

	IDirect3DSurface8 *depthToUse = canUseSavedDepth ? m_savedDepthBuffer : m_sceneDepthSurface;
	if (!depthToUse)
	{
		depthToUse = m_savedDepthBuffer;
	}

	D3DSURFACE_DESC depthDesc;
	depthToUse->GetDesc(&depthDesc);
	if (depthDesc.MultiSampleType != D3DMULTISAMPLE_NONE)
	{
		// Cannot pair multisampled depth buffer with non-multisampled scene target in D3D8
		fprintf(stderr, "[POST_PROCESS] Multisampled depth buffer cannot be paired with non-MSAA render target, skipping post-processing\n");
		if (m_savedRenderTarget) { m_savedRenderTarget->Release(); m_savedRenderTarget = nullptr; }
		if (m_savedDepthBuffer) { m_savedDepthBuffer->Release(); m_savedDepthBuffer = nullptr; }
		return false;
	}

	// Redirect rendering of the 3D world to our offscreen scene target
	HRESULT hr = pDev->SetRenderTarget(m_sceneSurface, depthToUse);
	if (FAILED(hr))
	{
		fprintf(stderr, "[POST_PROCESS] SetRenderTarget to sceneSurface failed (hr=0x%08x)\n", hr);
		if (m_savedRenderTarget) { m_savedRenderTarget->Release(); m_savedRenderTarget = nullptr; }
		if (m_savedDepthBuffer) { m_savedDepthBuffer->Release(); m_savedDepthBuffer = nullptr; }
		return false;
	}

	D3DVIEWPORT8 vpScene = {0, 0, (DWORD)m_sceneWidth, (DWORD)m_sceneHeight, 0.0f, 1.0f};
	pDev->SetViewport(&vpScene);

	// Clear scene surface to opaque black with alpha matching engine water transparency,
	// and clear depth/stencil buffer so 3D geometry passes depth testing.
	// GeneralsX @bugfix fbraz3 09/10/2026 Water blending uses D3DBLEND_DESTALPHA; alpha must be cleared to minWaterOpacity (0xFF)
	// GeneralsX @bugfix fbraz3 09/10/2026 Clear Z-buffer and stencil to prevent 3D geometry from failing depth test
	float destAlpha = (TheWaterTransparency != nullptr) ? TheWaterTransparency->m_minWaterOpacity : 1.0f;
	if (destAlpha < 0.0f) destAlpha = 0.0f;
	if (destAlpha > 1.0f) destAlpha = 1.0f;
	DWORD alphaVal = (DWORD)(destAlpha * 255.0f);
	D3DCOLOR clearColor = (alphaVal << 24);

	DWORD clearFlags = D3DCLEAR_TARGET;
	if (depthToUse)
	{
		clearFlags |= D3DCLEAR_ZBUFFER;
		if (depthDesc.Format == D3DFMT_D24S8 || depthDesc.Format == D3DFMT_D24X4S4 || depthDesc.Format == D3DFMT_D15S1)
		{
			clearFlags |= D3DCLEAR_STENCIL;
		}
	}
	pDev->Clear(0, nullptr, clearFlags, clearColor, 1.0f, 0);

	// GeneralsX @bugfix Mr. Meeseeks 13/10/2026 Restore depth test and write states for the 3D scene pass
	pDev->SetRenderState(D3DRS_ZENABLE, TRUE);
	pDev->SetRenderState(D3DRS_ZWRITEENABLE, TRUE);
	pDev->SetRenderState(D3DRS_ZFUNC, D3DCMP_LESSEQUAL);
	DX8Wrapper::Set_DX8_Render_State(D3DRS_ZENABLE, TRUE);
	DX8Wrapper::Set_DX8_Render_State(D3DRS_ZWRITEENABLE, TRUE);
	DX8Wrapper::Set_DX8_Render_State(D3DRS_ZFUNC, D3DCMP_LESSEQUAL);

	// Fire & Manoeuvre: arm sun-shadow capture for the scene about to be drawn.
	if (nativeFX)
	{
		GeneralsX::Graphics::beginNativePostFXScene(pDev, m_sceneTexture, nativeSettings);
		m_shakesPicture = nativeSettings.temporalAA || nativeSettings.renderScale < 0.999f;
	}

	m_isSceneActive = true;
	return true;
}

// Fire & Manoeuvre debug menu, "Save this frame": a surface as a 24-bit BMP in the log folder
// (8-bit colour formats only). Returns false, saying why, if it cannot.
static bool famSaveSurfaceBMP(LPDIRECT3DDEVICE8 dev, IDirect3DSurface8 *src, const char *name, std::string &why)
{
	if (!dev || !src) { why = "no surface"; return false; }
	D3DSURFACE_DESC d;
	if (src->GetDesc(&d) != D3D_OK) { why = "no description"; return false; }
	if (d.Format != D3DFMT_A8R8G8B8 && d.Format != D3DFMT_X8R8G8B8)
	{
		why = "format " + std::to_string((int)d.Format) + " not saved";
		return false;
	}
	IDirect3DSurface8 *img = nullptr;
	if (dev->CreateImageSurface(d.Width, d.Height, d.Format, &img) != D3D_OK || !img) { why = "no image surface"; return false; }
	RECT r = { 0, 0, (LONG)d.Width, (LONG)d.Height };
	POINT p0 = { 0, 0 };
	D3DLOCKED_RECT lr;
	bool ok = dev->CopyRects(src, &r, 1, img, &p0) == D3D_OK && img->LockRect(&lr, nullptr, D3DLOCK_READONLY) == D3D_OK;
	if (!ok) { img->Release(); why = "copy failed"; return false; }
	const std::string &logs = GeneralsX::Graphics::logFolder();
	const std::string path = (logs.empty() ? std::string(".") : logs) + "/" + name;
	FILE *f = fopen(path.c_str(), "wb");
	if (f)
	{
		const uint32_t rowBytes = (d.Width * 3u + 3u) & ~3u;
		const uint32_t dataBytes = rowBytes * d.Height;
		unsigned char hdr[54] = { 'B', 'M' };
		auto put32 = [&](int at, uint32_t v) { hdr[at] = v & 255; hdr[at + 1] = (v >> 8) & 255; hdr[at + 2] = (v >> 16) & 255; hdr[at + 3] = (v >> 24) & 255; };
		put32(2, 54u + dataBytes); put32(10, 54u); put32(14, 40u); put32(18, d.Width); put32(22, d.Height);
		hdr[26] = 1; hdr[28] = 24; put32(34, dataBytes);
		fwrite(hdr, 1, 54, f);
		std::vector<unsigned char> row(rowBytes, 0);
		for (int y = (int)d.Height - 1; y >= 0; --y)
		{
			const unsigned char *in = static_cast<const unsigned char *>(lr.pBits) + (size_t)y * lr.Pitch;
			for (UINT x = 0; x < d.Width; ++x)
			{
				row[x * 3] = in[x * 4]; row[x * 3 + 1] = in[x * 4 + 1]; row[x * 3 + 2] = in[x * 4 + 2];
			}
			fwrite(row.data(), 1, rowBytes, f);
		}
		fclose(f);
	}
	img->UnlockRect();
	img->Release();
	if (!f) { why = "could not write " + path; return false; }
	return true;
}

bool W3DPostProcess::endSceneAndApply()
{
	if (!m_isSceneActive)
		return false;

	m_isSceneActive = false;

	LPDIRECT3DDEVICE8 pDev = DX8Wrapper::_Get_D3D_Device8();
	if (!pDev || !m_savedRenderTarget)
		return false;

	// Fire & Manoeuvre: native path (SSAO, multi-level bloom, filmic grading, sharpening, FXAA).
	{
		GeneralsX::Graphics::PostFXSettings nativeSettings = buildNativePostFXSettings();
		if (m_shakesPicture && TheDisplay && TheDisplay->getFirstView())
			static_cast<W3DView *>(TheDisplay->getFirstView())->getPictureShake(nativeSettings.pictureShift[0], nativeSettings.pictureShift[1]);
		if (nativeSettings.anyEnabled() && GraphicsAbility::full())
		{
			pDev->SetRenderTarget(m_savedRenderTarget, nullptr);
			D3DVIEWPORT8 vpFull = {0, 0, (DWORD)m_sceneWidth, (DWORD)m_sceneHeight, 0.0f, 1.0f};
			pDev->SetViewport(&vpFull);
			const bool famCapture = FamDebug::takeFrameCapture();
			std::string famWhyBefore;
			const bool famSavedBefore = famCapture && famSaveSurfaceBMP(pDev, m_sceneSurface, "frame-before-effects.bmp", famWhyBefore);
			if (famCapture)
			{
				GeneralsX::Graphics::requestFrameCapture();
				const std::string msg = std::string("Debug: frame ") + (famSavedBefore ? "saved" : ("before effects not saved (" + famWhyBefore + ")")) +
					"; the renderer's images follow (in the folder with our logs, frame-capture.log)";
				FamDebug::report(msg.c_str());
				if (const std::string &logs = GeneralsX::Graphics::logFolder(); !logs.empty())
				{
					if (FILE *f = fopen((logs + "/frame-capture.log").c_str(), "a"))
					{
						fprintf(f, "%s\n", msg.c_str());
						fclose(f);
					}
				}
			}
			const bool famApplied = GeneralsX::Graphics::applyNativePostFX(pDev, m_sceneTexture, nativeSettings);
			if (famApplied)
			{
				pDev->SetRenderTarget(m_savedRenderTarget, m_savedDepthBuffer);
				pDev->SetViewport(&m_savedViewport);
				if (m_savedRenderTarget) { m_savedRenderTarget->Release(); m_savedRenderTarget = nullptr; }
				if (m_savedDepthBuffer) { m_savedDepthBuffer->Release(); m_savedDepthBuffer = nullptr; }
				for (DWORD stage = 0; stage < 4; ++stage)
					pDev->SetTexture(stage, nullptr);
				pDev->SetPixelShader(0);
				DX8Wrapper::Invalidate_Cached_Render_States();
				return true;
			}
			// Native path declined this frame: fall through to the legacy ps_1_1 chain.
		}
	}

	bool doBloom = TheGlobalData ? TheGlobalData->isPostProcessBloom() : false;
	bool doHDR = TheGlobalData ? (TheGlobalData->isPostProcessHDR() || TheGlobalData->isPostProcessFilmic()) : false;
	bool doFXAA = TheGlobalData ? TheGlobalData->isPostProcessFXAA() : false;

	// 1. Pass: Bloom Extraction & Blur
	if (doBloom && m_bloomSurface[0] && m_bloomSurface[1] && m_psBloomExtract && m_psBloomBlur4Tap)
	{
		// 1a. Extract bright pass to 1/4 size bloom target 0
		pDev->SetRenderTarget(m_bloomSurface[0], nullptr);
		D3DVIEWPORT8 vpBloom = {0, 0, (DWORD)m_bloomWidth, (DWORD)m_bloomHeight, 0.0f, 1.0f};
		pDev->SetViewport(&vpBloom);
		renderQuad(m_sceneTexture, m_psBloomExtract, m_bloomWidth, m_bloomHeight);

		// 1b. Horizontal Gaussian blur: bloom 0 -> bloom 1
		pDev->SetRenderTarget(m_bloomSurface[1], nullptr);
		renderQuad4Tap(m_bloomTexture[0], m_psBloomBlur4Tap, m_bloomWidth, m_bloomHeight,
			1.5f / (float)m_bloomWidth, 0.0f);

		// 1c. Vertical Gaussian blur: bloom 1 -> bloom 0
		pDev->SetRenderTarget(m_bloomSurface[0], nullptr);
		renderQuad4Tap(m_bloomTexture[1], m_psBloomBlur4Tap, m_bloomWidth, m_bloomHeight,
			0.0f, 1.5f / (float)m_bloomHeight);
	}

	D3DVIEWPORT8 vpScene = {0, 0, (DWORD)m_sceneWidth, (DWORD)m_sceneHeight, 0.0f, 1.0f};

	// 2. Pass: Composite / Tone-Mapping / FXAA
	const bool canRunFXAA = doFXAA && m_psFXAA != 0 && m_compositeSurface != nullptr && m_compositeTexture != nullptr;
	if (doBloom || doHDR)
	{
		IDirect3DSurface8 *destSurface = canRunFXAA ? m_compositeSurface : m_savedRenderTarget;
		pDev->SetRenderTarget(destSurface, nullptr);
		pDev->SetViewport(&vpScene);

		if (doBloom && doHDR && m_psBloomCompositeHDR && m_bloomTexture[0])
		{
			renderQuad(m_sceneTexture, m_psBloomCompositeHDR, m_sceneWidth, m_sceneHeight, m_bloomTexture[0]);
		}
		else if (doBloom && m_psBloomComposite && m_bloomTexture[0])
		{
			renderQuad(m_sceneTexture, m_psBloomComposite, m_sceneWidth, m_sceneHeight, m_bloomTexture[0]);
		}
		else if (doHDR && m_psToneMapOnly)
		{
			renderQuad(m_sceneTexture, m_psToneMapOnly, m_sceneWidth, m_sceneHeight);
		}
		else
		{
			renderQuad(m_sceneTexture, m_psCopy, m_sceneWidth, m_sceneHeight);
		}

		// 3. Pass: FXAA Anti-Aliasing (if enabled after composite)
		if (canRunFXAA)
		{
			pDev->SetRenderTarget(m_savedRenderTarget, nullptr);
			pDev->SetViewport(&vpScene);
			renderQuad4Tap(m_compositeTexture, m_psFXAA, m_sceneWidth, m_sceneHeight,
				1.0f / (float)m_sceneWidth, 1.0f / (float)m_sceneHeight);
		}
	}
	else if (doFXAA && m_psFXAA)
	{
		// Only FXAA is enabled: run directly from m_sceneTexture to m_savedRenderTarget
		pDev->SetRenderTarget(m_savedRenderTarget, nullptr);
		pDev->SetViewport(&vpScene);
		renderQuad4Tap(m_sceneTexture, m_psFXAA, m_sceneWidth, m_sceneHeight,
			1.0f / (float)m_sceneWidth, 1.0f / (float)m_sceneHeight);
	}
	else
	{
		// Fallback copy
		pDev->SetRenderTarget(m_savedRenderTarget, nullptr);
		pDev->SetViewport(&vpScene);
		renderQuad(m_sceneTexture, m_psCopy, m_sceneWidth, m_sceneHeight);
	}

	// 4. Restore original render target, depth buffer, and viewport for 2D UI rendering
	pDev->SetRenderTarget(m_savedRenderTarget, m_savedDepthBuffer);
	pDev->SetViewport(&m_savedViewport);

	if (m_savedRenderTarget) { m_savedRenderTarget->Release(); m_savedRenderTarget = nullptr; }
	if (m_savedDepthBuffer) { m_savedDepthBuffer->Release(); m_savedDepthBuffer = nullptr; }

	// Restore device state & unbind textures
	pDev->SetTexture(0, nullptr);
	pDev->SetTexture(1, nullptr);
	pDev->SetTexture(2, nullptr);
	pDev->SetTexture(3, nullptr);
	pDev->SetPixelShader(0);

	DX8Wrapper::Invalidate_Cached_Render_States();
	return true;
}

void W3DPostProcess::renderQuad(IDirect3DTexture8 *tex0, DWORD pixelShader, int width, int height,
                               IDirect3DTexture8 *tex1)
{
	LPDIRECT3DDEVICE8 pDev = DX8Wrapper::_Get_D3D_Device8();
	if (!pDev || !tex0)
		return;

	// D3D8 half-pixel offset for exact texel-to-pixel mapping
	float x0 = -0.5f;
	float y0 = -0.5f;
	float x1 = (float)width - 0.5f;
	float y1 = (float)height - 0.5f;

	pDev->SetTexture(0, tex0);
	DX8Wrapper::Set_DX8_Texture_Stage_State(0, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP);
	DX8Wrapper::Set_DX8_Texture_Stage_State(0, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP);
	DX8Wrapper::Set_DX8_Texture_Stage_State(0, D3DTSS_MINFILTER, D3DTEXF_LINEAR);
	DX8Wrapper::Set_DX8_Texture_Stage_State(0, D3DTSS_MAGFILTER, D3DTEXF_LINEAR);
	DX8Wrapper::Set_DX8_Texture_Stage_State(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
	DX8Wrapper::Set_DX8_Texture_Stage_State(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);

	if (tex1)
	{
		pDev->SetTexture(1, tex1);
		DX8Wrapper::Set_DX8_Texture_Stage_State(1, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP);
		DX8Wrapper::Set_DX8_Texture_Stage_State(1, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP);
		DX8Wrapper::Set_DX8_Texture_Stage_State(1, D3DTSS_MINFILTER, D3DTEXF_LINEAR);
		DX8Wrapper::Set_DX8_Texture_Stage_State(1, D3DTSS_MAGFILTER, D3DTEXF_LINEAR);
	}
	else
	{
		pDev->SetTexture(1, nullptr);
		DX8Wrapper::Set_DX8_Texture_Stage_State(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
	}

	DX8Wrapper::Set_DX8_Render_State(D3DRS_ZENABLE, FALSE);
	DX8Wrapper::Set_DX8_Render_State(D3DRS_ZWRITEENABLE, FALSE);
	DX8Wrapper::Set_DX8_Render_State(D3DRS_LIGHTING, FALSE);
	DX8Wrapper::Set_DX8_Render_State(D3DRS_ALPHABLENDENABLE, FALSE);
	DX8Wrapper::Set_DX8_Render_State(D3DRS_ALPHATESTENABLE, FALSE);
	DX8Wrapper::Set_DX8_Render_State(D3DRS_CULLMODE, D3DCULL_NONE);
	DX8Wrapper::Set_DX8_Render_State(D3DRS_FOGENABLE, FALSE);
	DX8Wrapper::Set_DX8_Render_State(D3DRS_STENCILENABLE, FALSE);
	DX8Wrapper::Set_DX8_Render_State(D3DRS_COLORWRITEENABLE, 0xF);

	if (pixelShader)
		pDev->SetPixelShader(pixelShader);
	else
		pDev->SetPixelShader(0);

	if (tex1)
	{
		PostQuadVertex2 quad[4] = {
			{ x0, y0, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f },
			{ x1, y0, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f, 0.0f },
			{ x0, y1, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 1.0f },
			{ x1, y1, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f }
		};
		pDev->SetVertexShader(D3DFVF_XYZRHW | D3DFVF_TEX2);
		pDev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, quad, sizeof(PostQuadVertex2));
	}
	else
	{
		PostQuadVertex1 quad[4] = {
			{ x0, y0, 0.0f, 1.0f, 0.0f, 0.0f },
			{ x1, y0, 0.0f, 1.0f, 1.0f, 0.0f },
			{ x0, y1, 0.0f, 1.0f, 0.0f, 1.0f },
			{ x1, y1, 0.0f, 1.0f, 1.0f, 1.0f }
		};
		pDev->SetVertexShader(D3DFVF_XYZRHW | D3DFVF_TEX1);
		pDev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, quad, sizeof(PostQuadVertex1));
	}

	pDev->SetPixelShader(0);
	pDev->SetTexture(0, nullptr);
	pDev->SetTexture(1, nullptr);
}

void W3DPostProcess::renderQuad4Tap(IDirect3DTexture8 *tex, DWORD pixelShader, int width, int height,
                                    float offsetU, float offsetV)
{
	LPDIRECT3DDEVICE8 pDev = DX8Wrapper::_Get_D3D_Device8();
	if (!pDev || !tex)
		return;

	float x0 = -0.5f;
	float y0 = -0.5f;
	float x1 = (float)width - 0.5f;
	float y1 = (float)height - 0.5f;

	for (int stage = 0; stage < 4; ++stage)
	{
		pDev->SetTexture(stage, tex);
		DX8Wrapper::Set_DX8_Texture_Stage_State(stage, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP);
		DX8Wrapper::Set_DX8_Texture_Stage_State(stage, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP);
		DX8Wrapper::Set_DX8_Texture_Stage_State(stage, D3DTSS_MINFILTER, D3DTEXF_LINEAR);
		DX8Wrapper::Set_DX8_Texture_Stage_State(stage, D3DTSS_MAGFILTER, D3DTEXF_LINEAR);
	}

	DX8Wrapper::Set_DX8_Render_State(D3DRS_ZENABLE, FALSE);
	DX8Wrapper::Set_DX8_Render_State(D3DRS_ZWRITEENABLE, FALSE);
	DX8Wrapper::Set_DX8_Render_State(D3DRS_LIGHTING, FALSE);
	DX8Wrapper::Set_DX8_Render_State(D3DRS_ALPHABLENDENABLE, FALSE);
	DX8Wrapper::Set_DX8_Render_State(D3DRS_ALPHATESTENABLE, FALSE);
	DX8Wrapper::Set_DX8_Render_State(D3DRS_CULLMODE, D3DCULL_NONE);
	DX8Wrapper::Set_DX8_Render_State(D3DRS_FOGENABLE, FALSE);
	DX8Wrapper::Set_DX8_Render_State(D3DRS_STENCILENABLE, FALSE);
	DX8Wrapper::Set_DX8_Render_State(D3DRS_COLORWRITEENABLE, 0xF);

	if (pixelShader)
		pDev->SetPixelShader(pixelShader);
	else
		pDev->SetPixelShader(0);

	PostQuadVertex4 quad[4] = {
		// Top-Left (0, 0)
		{ x0, y0, 0.0f, 1.0f,
		  0.0f - 1.5f * offsetU, 0.0f - 1.5f * offsetV,
		  0.0f - 0.5f * offsetU, 0.0f - 0.5f * offsetV,
		  0.0f + 0.5f * offsetU, 0.0f + 0.5f * offsetV,
		  0.0f + 1.5f * offsetU, 0.0f + 1.5f * offsetV },

		// Top-Right (1, 0)
		{ x1, y0, 0.0f, 1.0f,
		  1.0f - 1.5f * offsetU, 0.0f - 1.5f * offsetV,
		  1.0f - 0.5f * offsetU, 0.0f - 0.5f * offsetV,
		  1.0f + 0.5f * offsetU, 0.0f + 0.5f * offsetV,
		  1.0f + 1.5f * offsetU, 0.0f + 1.5f * offsetV },

		// Bottom-Left (0, 1)
		{ x0, y1, 0.0f, 1.0f,
		  0.0f - 1.5f * offsetU, 1.0f - 1.5f * offsetV,
		  0.0f - 0.5f * offsetU, 1.0f - 0.5f * offsetV,
		  0.0f + 0.5f * offsetU, 1.0f + 0.5f * offsetV,
		  0.0f + 1.5f * offsetU, 1.0f + 1.5f * offsetV },

		// Bottom-Right (1, 1)
		{ x1, y1, 0.0f, 1.0f,
		  1.0f - 1.5f * offsetU, 1.0f - 1.5f * offsetV,
		  1.0f - 0.5f * offsetU, 1.0f - 0.5f * offsetV,
		  1.0f + 0.5f * offsetU, 1.0f + 0.5f * offsetV,
		  1.0f + 1.5f * offsetU, 1.0f + 1.5f * offsetV }
	};

	pDev->SetVertexShader(D3DFVF_XYZRHW | D3DFVF_TEX4);
	pDev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, quad, sizeof(PostQuadVertex4));

	pDev->SetPixelShader(0);
	for (int stage = 0; stage < 4; ++stage)
		pDev->SetTexture(stage, nullptr);
}
