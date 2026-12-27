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

// GeneralsX @feature Jarrod Strachan 24/12/2026 The driver with all of our lighting, water, weather and textures for
// Windows and Linux: the renderer written for macOS, on Vulkan 1.3. Cards without that fall back to the next driver.

#include "VulkanMetalGraphicsDriver.h"

#include "GraphicsDriver/Common/D3D8Frontend.h"
#include "MetalBackend.h"

#include <SDL3/SDL.h>

#include <cstdio>
#include <memory>
#include <string>
#include <utility>
#include <vector>

// MetalOnVulkan.cpp
std::string famWhyNoDevice();
bool famIsCardLost();
std::vector<std::pair<std::string, std::string>> famCardLostFacts();

namespace GeneralsX
{
namespace Graphics
{
namespace VulkanMetal
{
namespace
{

std::string s_lastError;

const char *getLastErrorImpl()
{
	return s_lastError.c_str();
}

uint32_t getWindowFlags()
{
	return static_cast<uint32_t>(SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIDDEN);
}

bool probeImpl(char *reasonBuffer, size_t reasonSize)
{
	if (Metal::probeMetalDevice(nullptr, 0u))
	{
		return true;
	}
	if (reasonBuffer != nullptr && reasonSize > 0u)
	{
		std::snprintf(reasonBuffer, reasonSize, "%s", famWhyNoDevice().c_str());
	}
	return false;
}

bool canSubmitFrameImpl()
{
	return Metal::MetalBackend::canSubmitFrameActive();
}

::IDirect3D8 *createDirect3D8Impl(uint32_t)
{
	s_lastError.clear();
	auto backend = std::make_unique<Metal::MetalBackend>(&s_lastError);
	// GeneralsX @bugfix Jarrod Strachan 26/12/2026 Tried here already, while another driver can still take over
	if (!backend->openAhead())
	{
		return nullptr;
	}
	::IDirect3D8 *iface = Common::createD3D8Frontend(std::move(backend));
	if (!iface && s_lastError.empty())
	{
		s_lastError = "Failed to initialize the Vulkan 1.3 graphics backend";
	}
	return iface;
}

} // namespace

const GraphicsDriverDescriptor &getDriverDescriptor()
{
	constexpr GraphicsPlatform kSupportedPlatforms = GraphicsPlatform::Windows | GraphicsPlatform::Linux;
	static_assert(hasGraphicsPlatform(kSupportedPlatforms, getCurrentGraphicsPlatform()),
		"VulkanMetalGraphicsDriver is only supported on Windows and Linux (macOS has Metal itself)");

	static const GraphicsDriverDescriptor kDescriptor = {
		"enhanced",
		"vulkan13",
		"Enhanced (Vulkan 1.3)",
		"A graphics card and driver with Vulkan 1.3",
		kSupportedPlatforms,
		110,
		true,
		{
			true,  // supportsNativeMSAA
			false, // preferImmediatePresent
			false, // needsHighPixelDensity
			true,  // allowsWindowResize
			true,  // supportsWindowPositioning
			true,  // supportsSplashScreen
			false  // needsVulkanLoader
		},
		&getWindowFlags,
		&probeImpl,
		nullptr,
		&createDirect3D8Impl,
		nullptr,
		&canSubmitFrameImpl,
		&getLastErrorImpl,
		&famIsCardLost,
		&famCardLostFacts
	};
	return kDescriptor;
}

} // namespace VulkanMetal
} // namespace Graphics
} // namespace GeneralsX
