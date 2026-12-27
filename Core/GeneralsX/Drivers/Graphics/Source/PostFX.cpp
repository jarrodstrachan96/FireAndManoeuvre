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

#include "GraphicsDriver/PostFX.h"

namespace GeneralsX
{
namespace Graphics
{

namespace
{
PostFXHandler *s_handler = nullptr;
bool s_sunShadowFrame = false;
bool s_dynamicLightFrame = false;
bool s_particleCapture = false;
FrameCpuTotals s_cpuTotals;
}

void setFrameCpuTimes(const FrameCpuPart *parts, int count, double frameMs)
{
	count = count < FrameCpuTotals::kMaxParts ? count : FrameCpuTotals::kMaxParts;
	const bool worst = frameMs > s_cpuTotals.worstMs;
	for (int i = 0; i < count; ++i)
	{
		s_cpuTotals.sum[i].name = parts[i].name;
		s_cpuTotals.sum[i].ms += parts[i].ms;
		if (worst)
			s_cpuTotals.worst[i] = parts[i];
	}
	s_cpuTotals.count = count;
	++s_cpuTotals.frames;
	if (worst)
		s_cpuTotals.worstMs = frameMs;
}

FrameCpuTotals takeFrameCpuTotals()
{
	const FrameCpuTotals t = s_cpuTotals;
	s_cpuTotals = FrameCpuTotals();
	return t;
}

namespace
{
uint64_t s_graphicsMemory = 0u;
// (an old card of 4 GB, where nothing is known)
uint64_t shareOfMemory(uint64_t percent) { return (s_graphicsMemory ? s_graphicsMemory : uint64_t{ 4u } << 30) / 100u * percent; }
}

void noteGraphicsMemory(uint64_t bytes)
{
	s_graphicsMemory = bytes;
}

uint64_t graphicsMemory()
{
	return s_graphicsMemory;
}

// The rest is for the pictures it draws into, the game's own textures and shapes, and other programs.
uint64_t surfaceMemoryShare()
{
	return shareOfMemory(50u);
}

uint64_t sharperTextureShare()
{
	return shareOfMemory(10u);
}

void setNativePostFXHandler(PostFXHandler *handler)
{
	s_handler = handler;
}

bool isNativePostFXAvailable(IDirect3DDevice8 *device)
{
	return s_handler && device && s_handler->isAvailable(device);
}

bool isNativeRayTracingAvailable(IDirect3DDevice8 *device)
{
	return s_handler && device && s_handler->canRayTrace(device);
}

bool isNativeHdrAvailable(IDirect3DDevice8 *device)
{
	return s_handler && device && s_handler->canShowHdr(device);
}

bool applyNativePostFX(IDirect3DDevice8 *device, IDirect3DTexture8 *sceneColor, const PostFXSettings &settings)
{
	if (!s_handler || !device || !sceneColor || !settings.anyEnabled())
	{
		return false;
	}
	return s_handler->apply(device, sceneColor, settings);
}

void resetNativeSceneState()
{
	s_sunShadowFrame = false;
	s_dynamicLightFrame = false;
}

bool beginNativePostFXScene(IDirect3DDevice8 *device, IDirect3DTexture8 *sceneColor, const PostFXSettings &settings)
{
	s_sunShadowFrame = false;
	s_dynamicLightFrame = false;
	if (!s_handler || !device || !sceneColor || !s_handler->isAvailable(device))
	{
		return false;
	}
	const bool armed = s_handler->beginScene(device, sceneColor, settings);
	s_sunShadowFrame = armed && settings.sunShadows;
	s_dynamicLightFrame = armed && settings.dynamicLights;
	return s_sunShadowFrame;
}

void markNativeTerrainTexture(IDirect3DTexture8 *texture, bool heights)
{
	if (s_handler && texture)
	{
		s_handler->markTerrainTexture(texture, heights);
	}
}

void setNativeSceneLighting(IDirect3DDevice8 *device, const SceneLightingSettings &settings)
{
	if (s_handler && device && s_handler->isAvailable(device))
	{
		s_handler->setSceneLighting(device, settings);
	}
}

bool isNativeSunShadowFrame()
{
	return s_sunShadowFrame;
}

bool isNativeDynamicLightFrame()
{
	return s_dynamicLightFrame;
}

void setNativeParticleCapture(IDirect3DDevice8 *device, bool active)
{
	s_particleCapture = active;
	if (s_handler && device && s_handler->isAvailable(device))
	{
		s_handler->setParticleCapture(device, active);
	}
}

bool isNativeParticleCapture()
{
	return s_particleCapture;
}

void setNativeWaterCapture(IDirect3DDevice8 *device, bool active)
{
	if (s_handler && device && s_handler->isAvailable(device))
	{
		s_handler->setWaterCapture(device, active);
	}
}

} // namespace Graphics
} // namespace GeneralsX
