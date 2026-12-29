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

// GeneralsX @feature Jarrod Strachan 24/12/2026 The part of Metal that our renderer uses, on Vulkan 1.3.
//
// Three rules keep this short:
//  - A picture always rests in the layout for reading, and leaves it only while it is drawn into or copied. So nothing
//    has to be tracked, and whatever was drawn can be read by the next pass.
//  - What is let go of is destroyed once every command buffer that existed at that moment has finished.
//  - Depth, stencil, culling and the like are set while drawing (Vulkan 1.3), so one pipeline serves for each shader pair,
//    kind of primitive and set of targets.

#include "CardRecorder.h"
#include "MetalOnVulkan.h"
#include "MslTranslator.h"

#include "GraphicsDriver/FamLogs.h"

#ifndef VK_NO_PROTOTYPES
#define VK_NO_PROTOTYPES
#endif
#ifdef __APPLE__
#define VK_ENABLE_BETA_EXTENSIONS
#endif
#include <vulkan/vulkan.h>

#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <deque>
#include <filesystem>
#include <fstream>
#include <set>
#include <thread>
#include <tuple>
#include <unordered_map>
#include <utility>

using GeneralsX::Graphics::VulkanMetal::CardMark;
using GeneralsX::Graphics::VulkanMetal::CardRecorder;
using GeneralsX::Graphics::VulkanMetal::MslLibrary;
using GeneralsX::Graphics::VulkanMetal::RecordedPass;
using GeneralsX::Graphics::VulkanMetal::RecordedWork;
using GeneralsX::Graphics::VulkanMetal::kStepBegun;
using GeneralsX::Graphics::VulkanMetal::kStepDone;
using GeneralsX::Graphics::VulkanMetal::kStepNotBegun;
using GeneralsX::Graphics::VulkanMetal::ShaderBinding;
using GeneralsX::Graphics::VulkanMetal::ShaderEntry;
using GeneralsX::Graphics::VulkanMetal::ShaderStage;
using GeneralsX::Graphics::VulkanMetal::ShaderVarying;

#define VK_INSTANCE_CALLS(X) \
	X(vkDestroyInstance) X(vkEnumeratePhysicalDevices) X(vkGetPhysicalDeviceProperties2) X(vkGetPhysicalDeviceFeatures2) \
	X(vkGetPhysicalDeviceMemoryProperties) X(vkGetPhysicalDeviceMemoryProperties2) X(vkGetPhysicalDeviceQueueFamilyProperties) X(vkGetPhysicalDeviceFormatProperties) \
	X(vkEnumerateDeviceExtensionProperties) X(vkCreateDevice) X(vkGetDeviceProcAddr) X(vkGetPhysicalDeviceSurfaceSupportKHR) \
	X(vkGetPhysicalDeviceSurfaceCapabilitiesKHR) X(vkGetPhysicalDeviceSurfaceFormatsKHR) X(vkGetPhysicalDeviceSurfacePresentModesKHR) \
	X(vkDestroySurfaceKHR)
#define VK_DEVICE_CALLS(X) \
	X(vkGetDeviceQueue) X(vkDeviceWaitIdle) X(vkQueueSubmit) X(vkQueuePresentKHR) X(vkCreateSwapchainKHR) X(vkDestroySwapchainKHR) \
	X(vkGetSwapchainImagesKHR) X(vkAcquireNextImageKHR) X(vkCreateSemaphore) X(vkDestroySemaphore) X(vkCreateFence) X(vkDestroyFence) \
	X(vkWaitForFences) X(vkResetFences) X(vkCreateCommandPool) X(vkResetCommandPool) X(vkAllocateCommandBuffers) X(vkBeginCommandBuffer) \
	X(vkEndCommandBuffer) X(vkAllocateMemory) X(vkFreeMemory) X(vkMapMemory) X(vkCreateBuffer) X(vkDestroyBuffer) \
	X(vkGetBufferMemoryRequirements) X(vkBindBufferMemory) X(vkCreateImage) X(vkDestroyImage) X(vkGetImageMemoryRequirements) \
	X(vkBindImageMemory) X(vkCreateImageView) X(vkDestroyImageView) X(vkCreateSampler) X(vkCreateShaderModule) X(vkDestroyShaderModule) \
	X(vkCreateDescriptorSetLayout) X(vkCreatePipelineLayout) X(vkCreateGraphicsPipelines) X(vkDestroyPipeline) X(vkCreatePipelineCache) \
	X(vkGetPipelineCacheData) X(vkCreateDescriptorPool) X(vkResetDescriptorPool) X(vkAllocateDescriptorSets) X(vkUpdateDescriptorSets) \
	X(vkCreateQueryPool) X(vkDestroyQueryPool) X(vkGetQueryPoolResults) X(vkResetQueryPool) X(vkCmdWriteTimestamp) X(vkCmdBeginRendering) \
	X(vkCmdEndRendering) X(vkCmdSetViewport) X(vkCmdSetScissor) X(vkCmdSetDepthBias) X(vkCmdSetStencilReference) X(vkCmdSetStencilCompareMask) \
	X(vkCmdSetStencilWriteMask) X(vkCmdSetCullMode) X(vkCmdSetFrontFace) X(vkCmdSetPrimitiveTopology) X(vkCmdSetDepthTestEnable) \
	X(vkCmdSetDepthWriteEnable) X(vkCmdSetDepthCompareOp) X(vkCmdSetStencilTestEnable) X(vkCmdSetStencilOp) X(vkCmdBindPipeline) \
	X(vkCmdBindDescriptorSets) X(vkCmdBindVertexBuffers) X(vkCmdBindIndexBuffer) X(vkCmdDraw) X(vkCmdDrawIndexed) X(vkCmdPipelineBarrier) \
	X(vkCmdPushConstants) X(vkCmdCopyBuffer) X(vkCmdCopyBufferToImage) X(vkCmdCopyImageToBuffer) X(vkCmdCopyImage) X(vkCmdBlitImage) \
	X(vkCmdClearColorImage) X(vkGetBufferDeviceAddress) X(vkCreateComputePipelines) X(vkCmdDispatch) X(vkCmdFillBuffer) \
	X(vkDestroyDescriptorSetLayout) X(vkDestroyPipelineLayout)
#define VK_OPTIONAL_CALLS(X) \
	X(vkCmdPushDescriptorSetKHR) X(vkCreateAccelerationStructureKHR) X(vkDestroyAccelerationStructureKHR) X(vkGetAccelerationStructureBuildSizesKHR) \
	X(vkCmdBuildAccelerationStructuresKHR) X(vkGetAccelerationStructureDeviceAddressKHR) X(vkGetDeviceFaultInfoEXT) X(vkCmdSetCheckpointNV) \
	X(vkGetQueueCheckpointDataNV) X(vkGetPipelineExecutablePropertiesKHR) X(vkGetPipelineExecutableStatisticsKHR)

namespace
{

#define X(name) PFN_##name name = nullptr;
VK_INSTANCE_CALLS(X)
VK_DEVICE_CALLS(X)
VK_OPTIONAL_CALLS(X)
#undef X

constexpr VkImageLayout kRest = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
constexpr VkPipelineStageFlags kShaders = VK_PIPELINE_STAGE_VERTEX_SHADER_BIT | VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;

std::atomic<bool> s_cardLost{ false }; // the driver was restarted or updated: nothing can be drawn any more

// GeneralsX @feature Jarrod Strachan 27/12/2026 For the crash report: which call noticed it first, and how long after the last work
// that was finished. Some two seconds mean that Windows gave up waiting for the card, less that it was given something wrong.
std::atomic<const char *> s_lostIn{ nullptr };
std::atomic<int64_t> s_lastFinished{ 0 }, s_lostAt{ 0 };
int64_t nowMs() { return GeneralsX::Graphics::VulkanMetal::recorderNow(); }
CardRecorder &s_recorder = *new CardRecorder; // (never freed: threads may still be at work as the program ends)

bool ok(VkResult r, const char *what)
{
	if (r == VK_SUCCESS)
		return true;
	if (r == VK_ERROR_DEVICE_LOST)
	{
		const char *nobody = nullptr;
		if (s_lostIn.compare_exchange_strong(nobody, what))
			s_lostAt = nowMs();
		s_cardLost = true;
	}
	static std::atomic<int> said{ 0 };
	if (said.fetch_add(1) < 40)
	{
		std::fprintf(stderr, "[Vulkan] %s failed (%d)\n", what, static_cast<int>(r));
		std::fflush(stderr);
	}
	return false;
}

// GeneralsX @feature Jarrod Strachan 27/12/2026 For the crash report: which picture or buffer is at an address in the card's
// memory, or was until a moment ago. The driver tells where it puts each (VK_EXT_device_address_binding_report).
class Places
{
public:
	void name(uint64_t object, const char *format, ...)
	{
		if (!on)
			return;
		char text[96];
		va_list a;
		va_start(a, format);
		std::vsnprintf(text, sizeof(text), format, a);
		va_end(a);
		const std::lock_guard<std::mutex> lock(m_mutex);
		m_names[object] = text;
	}
	void forget(uint64_t object)
	{
		if (!on)
			return;
		const std::lock_guard<std::mutex> lock(m_mutex);
		m_names.erase(object);
	}
	void put(uint64_t object, VkObjectType type, uint64_t at, uint64_t size, bool drivers)
	{
		const std::lock_guard<std::mutex> lock(m_mutex);
		++m_told;
		m_there[{ at, object }] = { at, size, object, type, 0, nameOf(object), drivers };
	}
	void taken(uint64_t object, uint64_t at)
	{
		const std::lock_guard<std::mutex> lock(m_mutex);
		const auto it = m_there.find({ at, object });
		if (it == m_there.end())
			return;
		Place p = std::move(it->second);
		m_there.erase(it);
		p.gone = nowMs();
		if (p.name.empty())
			p.name = nameOf(object);
		m_gone.push_back(std::move(p));
		if (m_gone.size() > 20000u)
			m_gone.pop_front();
	}
	// Where a picture or buffer is: "0x… to 0x…", or nothing if the driver did not tell.
	std::string where(uint64_t object)
	{
		const std::lock_guard<std::mutex> lock(m_mutex);
		for (const auto &x : m_there)
			if (x.first.second == object)
				return range(x.second.at, x.second.size);
		return std::string();
	}
	// For the log: what lies on either side of an address, what was there not long ago, and all that is known at a glance.
	void write(FILE *f, uint64_t address, int64_t when)
	{
		const std::lock_guard<std::mutex> lock(m_mutex);
		if (!on)
		{
			std::fprintf(f, "\nTHE CARD'S MEMORY\nthis driver does not tell what is where\n");
			return;
		}
		std::fprintf(f, "\nTHE CARD'S MEMORY (told by the driver %llu times; %zu things there, %zu gone)\n", static_cast<unsigned long long>(m_told), m_there.size(), m_gone.size());
		if (address)
		{
			std::fprintf(f, "around 0x%llx:\n", static_cast<unsigned long long>(address));
			auto from = m_there.lower_bound({ address, 0u });
			for (int i = 0; i < 12 && from != m_there.begin(); ++i)
				--from;
			int after = 0;
			for (auto x = from; x != m_there.end() && after < 12; ++x)
			{
				const Place &p = x->second;
				after += p.at > address ? 1 : 0;
				std::fprintf(f, "  %s  %s%s\n", range(p.at, p.size).c_str(), describe(p).c_str(), address >= p.at && address - p.at < p.size ? "  <-- HERE" : "");
			}
			std::fprintf(f, "gone, and once within 16 MB of it:\n");
			int n = 0;
			for (auto p = m_gone.rbegin(); p != m_gone.rend() && n < 60; ++p)
				if (p->at < address + (16u << 20) && p->at + p->size + (16u << 20) > address)
				{
					++n;
					std::fprintf(f, "  %s  %s, let go %lld ms before%s\n", range(p->at, p->size).c_str(), describe(*p).c_str(), static_cast<long long>(when - p->gone),
						address >= p->at && address - p->at < p->size ? "  <-- HERE" : "");
				}
		}
		std::fprintf(f, "in use (gaps of less than 1 MB left out):\n");
		uint64_t start = 0u, end = 0u;
		size_t things = 0u;
		int lines = 0;
		const auto tell = [&]()
		{
			if (things && ++lines <= 200)
				std::fprintf(f, "  %s  %zu things\n", range(start, end - start).c_str(), things);
		};
		for (const auto &x : m_there)
		{
			const Place &p = x.second;
			if (!things || p.at > end + (1u << 20))
			{
				tell();
				start = p.at;
				end = p.at;
				things = 0u;
			}
			end = (std::max)(end, p.at + p.size);
			++things;
		}
		tell();
	}
	// Up to three, those of ours first. (The report has room for some 130 letters of each.)
	std::vector<std::string> at(uint64_t address, int64_t when)
	{
		const std::lock_guard<std::mutex> lock(m_mutex);
		std::vector<std::string> ours, others;
		const auto tell = [&](const Place &p)
		{
			if (address < p.at || address - p.at >= p.size)
				return;
			char text[96];
			int n = std::snprintf(text, sizeof(text), ", %llu of %llu in", static_cast<unsigned long long>(address - p.at), static_cast<unsigned long long>(p.size));
			if (p.gone)
				std::snprintf(text + n, sizeof(text) - n, ", let go %lld ms before", static_cast<long long>(when - p.gone));
			(p.name.empty() ? others : ours).push_back(describe(p) + text);
		};
		for (const auto &x : m_there)
			tell(x.second);
		for (auto p = m_gone.rbegin(); p != m_gone.rend(); ++p)
			tell(*p);
		ours.insert(ours.end(), others.begin(), others.end());
		if (ours.empty())
			ours.push_back(m_there.empty() ? "the driver has told of nothing" : "nothing of the " + std::to_string(m_there.size()) + " things that are known");
		if (ours.size() > 3u)
			ours.resize(3u);
		return ours;
	}
	bool on = false; // (set before the first is made)

private:
	struct Place
	{
		uint64_t at = 0u, size = 0u, object = 0u;
		VkObjectType type = VK_OBJECT_TYPE_UNKNOWN;
		int64_t gone = 0;
		std::string name;
		bool drivers = false; // (the driver's own, not ours)
	};
	std::string nameOf(uint64_t object) const
	{
		const auto it = m_names.find(object);
		return it != m_names.end() ? it->second : std::string();
	}
	std::string describe(const Place &p) const
	{
		const char *what = nullptr;
		switch (p.type)
		{
		case VK_OBJECT_TYPE_DEVICE_MEMORY: what = "memory"; break;
		case VK_OBJECT_TYPE_BUFFER: what = "a buffer"; break;
		case VK_OBJECT_TYPE_IMAGE: what = "a picture"; break;
		case VK_OBJECT_TYPE_QUERY_POOL: what = "timers"; break;
		case VK_OBJECT_TYPE_PIPELINE: what = "a shader"; break;
		case VK_OBJECT_TYPE_COMMAND_BUFFER: what = "commands"; break;
		case VK_OBJECT_TYPE_COMMAND_POOL: what = "room for commands"; break;
		case VK_OBJECT_TYPE_DESCRIPTOR_POOL: what = "room for lists of pictures"; break;
		case VK_OBJECT_TYPE_SWAPCHAIN_KHR: what = "the window's pictures"; break;
		default: break;
		}
		std::string name = p.name.empty() ? nameOf(p.object) : p.name;
		if (name.empty())
			name = what ? what : p.type == VK_OBJECT_TYPE_UNKNOWN ? "something" : "something of kind " + std::to_string(static_cast<int>(p.type));
		return p.drivers ? name + " (the driver's own)" : name;
	}
	static std::string range(uint64_t at, uint64_t size)
	{
		char text[64];
		std::snprintf(text, sizeof(text), "0x%llx to 0x%llx", static_cast<unsigned long long>(at), static_cast<unsigned long long>(at + size));
		return text;
	}
	uint64_t m_told = 0u;
	std::mutex m_mutex;
	std::map<std::pair<uint64_t, uint64_t>, Place> m_there;
	std::deque<Place> m_gone;
	std::unordered_map<uint64_t, std::string> m_names;
};
Places &s_places = *new Places; // (never freed: the driver may still tell of something as the program ends)

VKAPI_ATTR VkBool32 VKAPI_CALL driverPlaces(VkDebugUtilsMessageSeverityFlagBitsEXT, VkDebugUtilsMessageTypeFlagsEXT, const VkDebugUtilsMessengerCallbackDataEXT *d, void *)
{
	for (auto *p = static_cast<const VkBaseInStructure *>(d->pNext); p; p = p->pNext)
		if (p->sType == VK_STRUCTURE_TYPE_DEVICE_ADDRESS_BINDING_CALLBACK_DATA_EXT && d->objectCount && d->pObjects)
		{
			const auto &b = *reinterpret_cast<const VkDeviceAddressBindingCallbackDataEXT *>(p);
			if (b.bindingType == VK_DEVICE_ADDRESS_BINDING_TYPE_BIND_EXT)
				s_places.put(d->pObjects[0].objectHandle, d->pObjects[0].objectType, b.baseAddress, b.size,
					(b.flags & VK_DEVICE_ADDRESS_BINDING_INTERNAL_OBJECT_BIT_EXT) != 0u);
			else
				s_places.taken(d->pObjects[0].objectHandle, b.baseAddress);
		}
	return VK_FALSE;
}

// ---------------------------------------------------------------------------
// The instance and the graphics cards
// ---------------------------------------------------------------------------

struct Card
{
	VkPhysicalDevice device = VK_NULL_HANDLE;
	VkPhysicalDeviceProperties properties = {};
	uint32_t family = ~0u;
	uint64_t memory = 0u;
	bool usable = false, rayTracing = false, pushDescriptors = false, portability = false;
	bool tellsFaults = false, tellsPlace = false, tellsAddresses = false; // what went wrong, in which pass and where, should it stop answering
	bool tellsShaders = false, tellsBudget = false; // (see Gpu::closer)
	uint32_t scratchAlignment = 256u;
	std::string missing; // what it lacks of all that is needed
};

struct Instance
{
	VkInstance instance = VK_NULL_HANDLE;
	std::vector<Card> cards;
	std::string problem;
	std::string says = "Vulkan did not start on this computer."; // the problem, for the player
};

VKAPI_ATTR VkBool32 VKAPI_CALL validationSays(VkDebugUtilsMessageSeverityFlagBitsEXT, VkDebugUtilsMessageTypeFlagsEXT, const VkDebugUtilsMessengerCallbackDataEXT *d, void *)
{
	static std::map<std::string, int> seen;
	if (++seen[d->pMessageIdName ? d->pMessageIdName : "?"] <= 2)
		std::fprintf(stderr, "[Vulkan check] %s\n", d->pMessage);
	return VK_FALSE;
}

// FAM_PRETEND_MEMORY=4096: as on a graphics card with so many megabytes.
uint64_t pretended(uint64_t size)
{
	static const uint64_t s_most = []() { const char *is = std::getenv("FAM_PRETEND_MEMORY"); return is ? std::strtoull(is, nullptr, 10) << 20 : 0ull; }();
	return s_most ? (std::min)(size, s_most) : size;
}

// FAM_PRETEND_LOST=300: as if the graphics card stopped answering after so many pieces of work.
constexpr const char *kPretendedLoss = "a pretended loss";
void pretendLoss()
{
	static const uint64_t s_after = []() { const char *is = std::getenv("FAM_PRETEND_LOST"); return is ? std::strtoull(is, nullptr, 10) : 0ull; }();
	static uint64_t s_done = 0u; // (only the thread that waits for the work comes here)
	if (s_after && ++s_done == s_after)
		ok(VK_ERROR_DEVICE_LOST, kPretendedLoss);
}
// FAM_PRETEND_CUT=15: as if it died in the middle of the work before that without a word, and called all that came after done.
void pretendCut(std::vector<uint64_t> &told, bool already)
{
	static const uint64_t s_after = []() { const char *is = std::getenv("FAM_PRETEND_CUT"); return is ? std::strtoull(is, nullptr, 10) : 0ull; }();
	static uint64_t s_done = 0u; // (as above)
	if (!s_after || ++s_done < s_after)
		return;
	const size_t steps = told.size() / 4u - 1u;
	for (size_t i = already ? 0u : 2u + steps / 2u * 2u + 1u; i * 2u + 1u < told.size(); ++i)
		told[i * 2u + 1u] = 0u;
	told[3] = 0u;
}

Card examine(VkPhysicalDevice device)
{
	Card c;
	c.device = device;
	VkPhysicalDeviceAccelerationStructurePropertiesKHR as = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_PROPERTIES_KHR };
	VkPhysicalDeviceProperties2 p = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2 };
	vkGetPhysicalDeviceProperties2(device, &p);
	c.properties = p.properties;
	// (to try out what the game says on an older computer; see W3DPostProcess_noteAbility)
	static const bool s_old = []() { const char *is = std::getenv("FAM_PRETEND_GRAPHICS"); return is && std::strcmp(is, "basic") == 0; }();
	if (s_old)
		c.properties.apiVersion = VK_API_VERSION_1_2;
	uint32_t n = 0u;
	vkGetPhysicalDeviceQueueFamilyProperties(device, &n, nullptr);
	std::vector<VkQueueFamilyProperties> families(n);
	vkGetPhysicalDeviceQueueFamilyProperties(device, &n, families.data());
	for (uint32_t i = 0u; i < n; ++i)
		if ((families[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) && (families[i].queueFlags & VK_QUEUE_COMPUTE_BIT) && c.family == ~0u)
			c.family = i;
	n = 0u;
	vkEnumerateDeviceExtensionProperties(device, nullptr, &n, nullptr);
	std::vector<VkExtensionProperties> extensions(n);
	vkEnumerateDeviceExtensionProperties(device, nullptr, &n, extensions.data());
	const auto has = [&](const char *name)
	{
		return std::any_of(extensions.begin(), extensions.end(), [&](const VkExtensionProperties &e) { return std::strcmp(e.extensionName, name) == 0; });
	};
	const auto need = [&](bool there, const char *what)
	{
		if (!there)
			c.missing += (c.missing.empty() ? "" : ", ") + std::string(what);
	};
	// Its largest memory, or as much of it as the system lets one program have.
	VkPhysicalDeviceMemoryBudgetPropertiesEXT budget = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_BUDGET_PROPERTIES_EXT };
	VkPhysicalDeviceMemoryProperties2 memory = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_PROPERTIES_2 };
	if (has(VK_EXT_MEMORY_BUDGET_EXTENSION_NAME))
		memory.pNext = &budget;
	vkGetPhysicalDeviceMemoryProperties2(device, &memory);
	for (uint32_t i = 0u; i < memory.memoryProperties.memoryHeapCount; ++i)
	{
		const VkMemoryHeap &heap = memory.memoryProperties.memoryHeaps[i];
		if (heap.flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT)
			c.memory = (std::max)(c.memory, pretended(budget.heapBudget[i] ? (std::min)(heap.size, budget.heapBudget[i]) : heap.size));
	}
	need(c.family != ~0u, "a queue for drawing");
	need(c.properties.apiVersion >= VK_API_VERSION_1_3, "Vulkan 1.3");
	need(has(VK_KHR_SWAPCHAIN_EXTENSION_NAME), "showing pictures on the screen");
	if (!c.missing.empty())
		return c;
	VkPhysicalDeviceRayQueryFeaturesKHR query = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR };
	VkPhysicalDeviceAccelerationStructureFeaturesKHR structures = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR, &query };
	VkPhysicalDeviceVulkan13Features v13 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES };
	VkPhysicalDeviceVulkan12Features v12 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES, &v13 };
	VkPhysicalDeviceFeatures2 f = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &v12 };
	VkPhysicalDeviceFaultFeaturesEXT faults = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FAULT_FEATURES_EXT };
	if (has(VK_EXT_DEVICE_FAULT_EXTENSION_NAME))
	{
		VkPhysicalDeviceFeatures2 asked = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &faults };
		vkGetPhysicalDeviceFeatures2(device, &asked);
	}
	c.tellsFaults = faults.deviceFault == VK_TRUE;
	c.tellsPlace = has(VK_NV_DEVICE_DIAGNOSTIC_CHECKPOINTS_EXTENSION_NAME);
	if (c.tellsFaults && has(VK_EXT_DEVICE_ADDRESS_BINDING_REPORT_EXTENSION_NAME))
	{
		VkPhysicalDeviceAddressBindingReportFeaturesEXT addresses = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ADDRESS_BINDING_REPORT_FEATURES_EXT };
		VkPhysicalDeviceFeatures2 asked = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &addresses };
		vkGetPhysicalDeviceFeatures2(device, &asked);
		c.tellsAddresses = addresses.reportAddressBinding == VK_TRUE;
	}
	c.tellsBudget = has(VK_EXT_MEMORY_BUDGET_EXTENSION_NAME);
	if (has(VK_KHR_PIPELINE_EXECUTABLE_PROPERTIES_EXTENSION_NAME))
	{
		VkPhysicalDevicePipelineExecutablePropertiesFeaturesKHR shaders = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PIPELINE_EXECUTABLE_PROPERTIES_FEATURES_KHR };
		VkPhysicalDeviceFeatures2 asked = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &shaders };
		vkGetPhysicalDeviceFeatures2(device, &asked);
		c.tellsShaders = shaders.pipelineExecutableInfo == VK_TRUE;
	}
	const bool rays = has(VK_KHR_RAY_QUERY_EXTENSION_NAME) && has(VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME) && has(VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME);
	if (rays)
		v13.pNext = &structures;
	vkGetPhysicalDeviceFeatures2(device, &f);
	need(v13.dynamicRendering, "dynamicRendering");
	need(v12.scalarBlockLayout, "scalarBlockLayout");
	need(v12.hostQueryReset, "hostQueryReset");
	need(f.features.textureCompressionBC, "textureCompressionBC");
	need(f.features.independentBlend, "independentBlend");
	need(f.features.shaderClipDistance, "shaderClipDistance");
	c.usable = c.missing.empty();
	c.rayTracing = rays && query.rayQuery && structures.accelerationStructure && v12.bufferDeviceAddress;
	c.pushDescriptors = has(VK_KHR_PUSH_DESCRIPTOR_EXTENSION_NAME);
	c.portability = has("VK_KHR_portability_subset");
	if (c.rayTracing)
	{
		p.pNext = &as;
		vkGetPhysicalDeviceProperties2(device, &p);
		c.scratchAlignment = (std::max)(256u, as.minAccelerationStructureScratchOffsetAlignment);
	}
	return c;
}

const Instance &instance()
{
	static const Instance made = []()
	{
		Instance r;
		if (!SDL_Vulkan_LoadLibrary(nullptr))
		{
			r.problem = std::string("No Vulkan on this computer: ") + SDL_GetError();
			r.says = "This computer has no Vulkan.";
			return r;
		}
		const auto get = reinterpret_cast<PFN_vkGetInstanceProcAddr>(SDL_Vulkan_GetVkGetInstanceProcAddr());
		const auto version = get ? reinterpret_cast<PFN_vkEnumerateInstanceVersion>(get(nullptr, "vkEnumerateInstanceVersion")) : nullptr;
		const auto create = get ? reinterpret_cast<PFN_vkCreateInstance>(get(nullptr, "vkCreateInstance")) : nullptr;
		const auto listExtensions = get ? reinterpret_cast<PFN_vkEnumerateInstanceExtensionProperties>(get(nullptr, "vkEnumerateInstanceExtensionProperties")) : nullptr;
		const auto listLayers = get ? reinterpret_cast<PFN_vkEnumerateInstanceLayerProperties>(get(nullptr, "vkEnumerateInstanceLayerProperties")) : nullptr;
		uint32_t v = 0u;
		if (!version || !create || !listExtensions || version(&v) != VK_SUCCESS || v < VK_API_VERSION_1_3)
		{
			r.problem = "Vulkan 1.3 is needed (a newer graphics driver may bring it)";
			r.says = "This computer has an older Vulkan.";
			return r;
		}
		uint32_t n = 0u;
		const char *const *wanted = SDL_Vulkan_GetInstanceExtensions(&n);
		std::vector<const char *> extensions(wanted, wanted + (wanted ? n : 0u));
		n = 0u;
		listExtensions(nullptr, &n, nullptr);
		std::vector<VkExtensionProperties> there(n);
		listExtensions(nullptr, &n, there.data());
		VkInstanceCreateInfo info = { VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO };
		bool messages = false;
		for (const VkExtensionProperties &e : there)
		{
			if (std::strcmp(e.extensionName, VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME) == 0)
			{
				if (std::none_of(extensions.begin(), extensions.end(), [](const char *x) { return std::strcmp(x, VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME) == 0; }))
					extensions.push_back(VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME);
				info.flags |= VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR;
			}
			messages = messages || std::strcmp(e.extensionName, VK_EXT_DEBUG_UTILS_EXTENSION_NAME) == 0;
		}
		// FAM_VK_CHECK=1: have Vulkan's own checks watch what we do (needs the Khronos validation layer).
		std::vector<const char *> layers;
		if (const char *check = std::getenv("FAM_VK_CHECK"); check && check[0] == '1' && listLayers)
		{
			n = 0u;
			listLayers(&n, nullptr);
			std::vector<VkLayerProperties> all(n);
			listLayers(&n, all.data());
			for (const VkLayerProperties &l : all)
				if (std::strcmp(l.layerName, "VK_LAYER_KHRONOS_validation") == 0)
					layers.push_back("VK_LAYER_KHRONOS_validation");
			if (layers.empty())
				std::fprintf(stderr, "[Vulkan check] the validation layer is not installed\n");
		}
		const bool checked = messages && !layers.empty();
		if (messages && std::none_of(extensions.begin(), extensions.end(), [](const char *x) { return std::strcmp(x, VK_EXT_DEBUG_UTILS_EXTENSION_NAME) == 0; }))
			extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
		VkApplicationInfo app = { VK_STRUCTURE_TYPE_APPLICATION_INFO };
		app.pApplicationName = "Fire & Manoeuvre";
		app.apiVersion = VK_API_VERSION_1_3;
		info.pApplicationInfo = &app;
		info.enabledExtensionCount = static_cast<uint32_t>(extensions.size());
		info.ppEnabledExtensionNames = extensions.data();
		info.enabledLayerCount = static_cast<uint32_t>(layers.size());
		info.ppEnabledLayerNames = layers.data();
		if (create(&info, nullptr, &r.instance) != VK_SUCCESS)
		{
			r.problem = "Vulkan did not start";
			return r;
		}
#define X(name) name = reinterpret_cast<PFN_##name>(get(r.instance, #name)); if (!name) { r.problem = "Vulkan lacks " #name; return r; }
		VK_INSTANCE_CALLS(X)
#undef X
		n = 0u;
		vkEnumeratePhysicalDevices(r.instance, &n, nullptr);
		std::vector<VkPhysicalDevice> devices(n);
		vkEnumeratePhysicalDevices(r.instance, &n, devices.data());
		for (VkPhysicalDevice d : devices)
			r.cards.push_back(examine(d));
		if (messages)
		{
			VkDebugUtilsMessengerCreateInfoEXT m = { VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT };
			m.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
			m.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT;
			m.pfnUserCallback = validationSays;
			VkDebugUtilsMessengerEXT messenger = VK_NULL_HANDLE;
			const auto make = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(get(r.instance, "vkCreateDebugUtilsMessengerEXT"));
			if (make && checked)
				make(r.instance, &m, nullptr, &messenger);
			const bool tells = std::any_of(r.cards.begin(), r.cards.end(), [](const Card &c) { return c.usable && c.tellsAddresses; });
			m.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT;
			m.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_DEVICE_ADDRESS_BINDING_BIT_EXT;
			m.pfnUserCallback = driverPlaces;
			s_places.on = make && tells && make(r.instance, &m, nullptr, &messenger) == VK_SUCCESS;
		}
		if (std::none_of(r.cards.begin(), r.cards.end(), [](const Card &c) { return c.usable; }))
		{
			r.problem = "No graphics card here has all of Vulkan that is needed";
			// (of a laptop's two, the one for games)
			const auto best = std::max_element(r.cards.begin(), r.cards.end(), [](const Card &a, const Card &b) {
				const auto rank = [](const Card &c) { return c.properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ? 2 : c.properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_CPU ? 0 : 1; };
				return rank(a) < rank(b);
			});
			if (best == r.cards.end())
				r.says = "No graphics card here has Vulkan.";
			else if (best->properties.apiVersion < VK_API_VERSION_1_3)
				r.says = std::string(best->properties.deviceName) + " has Vulkan " + std::to_string(VK_API_VERSION_MAJOR(best->properties.apiVersion)) + "." +
					std::to_string(VK_API_VERSION_MINOR(best->properties.apiVersion)) + ".";
			else
				r.says = std::string(best->properties.deviceName) + " lacks " + best->missing + ".";
			for (const Card &c : r.cards)
				r.problem += std::string("; ") + c.properties.deviceName + " (Vulkan " + std::to_string(VK_API_VERSION_MAJOR(c.properties.apiVersion)) + "." +
					std::to_string(VK_API_VERSION_MINOR(c.properties.apiVersion)) + ") lacks " + c.missing;
		}
		return r;
	}();
	return made;
}

// ---------------------------------------------------------------------------
// Memory
// ---------------------------------------------------------------------------

struct Room
{
	VkDeviceMemory memory = VK_NULL_HANDLE;
	VkDeviceSize offset = 0u, size = 0u;
	void *mapped = nullptr;
	uint32_t block = ~0u; // ~0: a block of its own
	uint32_t pool = 0u;
};

struct Context; // what a command buffer needs, used again and again

struct Rest // to be destroyed later
{
	uint64_t after;
	std::function<void()> destroy;
	VkImage image = VK_NULL_HANDLE;
};

class Gpu
{
public:
	Card card;
	VkDevice device = VK_NULL_HANDLE;
	VkQueue queue = VK_NULL_HANDLE;
	VkPhysicalDeviceMemoryProperties memory = {};
	VkPipelineCache pipelines = VK_NULL_HANDLE;
	bool pushes = false, longIntegers = false;
	// GeneralsX @feature Jarrod Strachan 28/12/2026 For two weeks after a card stopped answering, all that may help to find out why, though it
	// costs some speed: a mark at every draw, the times of each step (3 in 100 slower on the Mac; see seeThrough), and what the driver
	// made of each shader.
	// GeneralsX @bugfix Jarrod Strachan 29/12/2026 No longer NVIDIA's own search for errors (VK_NV_device_diagnostics_config): on the one
	// card that stopped with it, it told nothing, and the marks, which had come back without it, did not.
	bool closer = false;
	VkDeviceSize offsetStep = 256u; // where a buffer may be read from: multiples of this (FAM_VK_CHECK=1: of 256, the most any card asks for)

	static Gpu *start(uint32_t which);
	static Gpu *get() { return s_gpu; }

	// GeneralsX @performance Jarrod Strachan 27/12/2026 What we have of each of the card's memories, and what was refused.
	struct Heap
	{
		uint64_t size = 0u, used = 0u;
		uint64_t refused = ~0ull; // as much as this was not to be had, and is not asked for again before then
		std::chrono::steady_clock::time_point until = {};
	};
	std::array<Heap, VK_MAX_MEMORY_HEAPS> heaps;
	uint64_t refusals = 0u;
	double refusedSeconds = 0.0;

	bool find(const VkMemoryRequirements &need, VkMemoryPropertyFlags must, VkMemoryPropertyFlags good, bool image, Room &room);
	void giveBack(const Room &room);
	void later(std::function<void()> f, VkImage image = VK_NULL_HANDLE);
	void sweep();

	Context *context();
	void submit(Context *c, const id<MTLCommandBuffer> &cb);
	void release(Context *c);
	void firstLayout(VkImage image, VkImageAspectFlags aspect, uint32_t levels, bool clear);
	VkSampler sampler(const MTLSamplerDescriptor &d, bool compare);
	void savePipelines(bool now);
	void idle();
	void settle();

	std::recursive_mutex mutex; // guards everything below
	std::vector<VkImageMemoryBarrier> fresh;
	std::vector<std::pair<VkImage, uint32_t>> toClear;
	std::set<uint64_t> live; // the numbers of the command buffers that have not finished
	uint64_t nextNumber = 1u;
	std::deque<Rest> waiting;
	std::vector<Context *> free;
	std::map<std::array<uint32_t, 9>, VkSampler> samplers;
	uint32_t pipelinesMade = 0u;

	// things to put where nothing was given
	id<MTLTexture> none2D, none3D, noneUint;
	id<MTLBuffer> noneBuffer;
	id<MTLSamplerState> noneSampler;

private:
	struct Block
	{
		VkDeviceMemory memory = VK_NULL_HANDLE;
		VkDeviceSize size = 0u;
		void *mapped = nullptr;
		std::map<VkDeviceSize, VkDeviceSize> gaps; // offset, size
	};
	std::map<uint32_t, std::vector<Block>> m_pools;
	std::deque<std::pair<Context *, id<MTLCommandBuffer>>> m_flying;
	std::condition_variable_any m_sent, m_landed;
	std::string m_cachePath;
	std::chrono::steady_clock::time_point m_cacheSaved = {};
	uint32_t m_pipelinesSaved = 0u;
	static Gpu *s_gpu;
	bool allocate(uint32_t type, VkDeviceSize size, bool map, VkDeviceMemory &out, void *&mapped);
	std::thread::id m_closer;
	bool m_closed = false, m_gone = false;
	uint32_t m_seenThrough = 0u; // how many works in a row the card proved to have done (see seeThrough)
	bool m_cut = false;
	void land();
	bool seeThrough(const Context &c, bool finished);
	void close();
	bool open(uint32_t which);
};
Gpu *Gpu::s_gpu = nullptr;

struct Context
{
	uint64_t number = 0u;
	VkCommandPool pool = VK_NULL_HANDLE;
	VkCommandBuffer cb = VK_NULL_HANDLE, before = VK_NULL_HANDLE;
	VkFence fence = VK_NULL_HANDLE;
	VkQueryPool times = VK_NULL_HANDLE; // when it began and ended, then the same of each step
	static constexpr uint32_t kSteps = 128u;
	uint32_t steps = 0u; // how many of them were given
	std::vector<VkDescriptorPool> sets;
	size_t set = 0u;
	std::vector<id<MTLBuffer>> pages; // numbers handed over with the commands
	size_t page = 0u;
	NSUInteger used = 0u;
};

std::string cacheFolder();

// Did the card stop answering in the last two weeks? It is in the crash reports, which are kept as they are (see Report.cpp).
bool stoppedLately()
{
	if (const char *asked = std::getenv("FAM_CARD_WATCH"))
		return asked[0] == '1';
	std::error_code e;
	const auto now = std::filesystem::file_time_type::clock::now();
	for (std::filesystem::directory_iterator it(cacheFolder() + "/Crash reports", e), end; !e && it != end; it.increment(e))
	{
		std::error_code bad;
		const auto written = it->last_write_time(bad);
		if (bad || now - written > std::chrono::hours(24 * 14) || it->path().extension() != ".zip")
			continue;
		std::ifstream f(it->path(), std::ios::binary);
		std::string text(65536u, '\0'); // (report.txt comes first, and is kept as it is)
		f.read(text.data(), static_cast<std::streamsize>(text.size()));
		text.resize(static_cast<size_t>(f.gcount()));
		if (text.find("The graphics card stopped answering") != std::string::npos)
			return true;
	}
	return false;
}

std::string cacheFolder()
{
#ifdef _WIN32
	const char *base = std::getenv("LOCALAPPDATA");
	std::string dir = base ? std::string(base) + "\\FireAndManoeuvre" : std::string();
#else
	const char *base = std::getenv("HOME");
	std::string dir = base ? std::string(base) + "/.cache" : std::string();
	if (!dir.empty()) mkdir(dir.c_str(), 0755);
	if (!dir.empty()) dir += "/FireAndManoeuvre";
#endif
	if (!dir.empty()) mkdir(dir.c_str(), 0755);
	return dir;
}

} // namespace

struct VkBufferOfBuffer
{
	VkBuffer buffer = VK_NULL_HANDLE;
	VkDeviceAddress address = 0u;
	Room room;
};
struct VkImageOfTexture
{
	VkImage image = VK_NULL_HANDLE;
	VkFormat format = VK_FORMAT_UNDEFINED;
	VkImageView read = VK_NULL_HANDLE;
	std::vector<VkImageView> draw; // one for each level
	VkImageAspectFlags aspect = VK_IMAGE_ASPECT_COLOR_BIT;
	VkImageLayout rest = kRest;
	bool blank = false; // (of the window) nothing in it yet this time
	bool ours = true;
	Room room;
};
struct VkPartsOfFunction
{
	std::shared_ptr<MslLibrary> library;
	std::string name;
	struct Compiled
	{
		VkShaderModule module = VK_NULL_HANDLE;
		ShaderEntry entry;
		std::string error;
	};
	std::map<std::string, std::shared_ptr<Compiled>> compiled; // by what the vertex shader hands on
	std::shared_ptr<Compiled> get(const std::vector<ShaderVarying> *from);
};
struct VariantKey
{
	uint32_t kind = 2u; // 0 points, 1 lines, 2 triangles
	bool lines = false, clamp = false;
	uint32_t samples = 1u;
	std::array<VkFormat, 4> color = {};
	VkFormat depth = VK_FORMAT_UNDEFINED, stencil = VK_FORMAT_UNDEFINED;
	auto tie() const { return std::tie(kind, lines, clamp, samples, color, depth, stencil); }
	bool operator<(const VariantKey &o) const { return tie() < o.tie(); }
	bool operator==(const VariantKey &o) const { return tie() == o.tie(); }
};
struct Slot
{
	ShaderBinding b;
	bool fragment = false;
	VkSampler fixed = VK_NULL_HANDLE;
};
struct VkPartsOfPipeline
{
	id<MTLRenderPipelineDescriptor> made;
	std::shared_ptr<VkPartsOfFunction::Compiled> vertex, fragment;
	std::vector<Slot> slots;
	uint32_t vertexTextures = 0u, fragmentTextures = 0u;
	VkDescriptorSetLayout setLayout = VK_NULL_HANDLE;
	VkPipelineLayout layout = VK_NULL_HANDLE;
	uint32_t vertexBuffers = 0u; // bits: which are read as vertices
	const char *called = "";     // its shaders
	std::map<VariantKey, VkPipeline> variants;
	VariantKey lastKey;
	VkPipeline last = VK_NULL_HANDLE;
	VkPipeline get(const VariantKey &key);
};
struct VkPartsOfCommandBuffer
{
	Context *c = nullptr;
	VkCommandBuffer cb = VK_NULL_HANDLE;
	// GeneralsX @feature Jarrod Strachan 28/12/2026 For the log of a card that stopped: every step, with a mark at its start and at its end.
	// (Only the name of a step used to be left, at its start: the report then called it done, when all before it was.)
	RecordedWork record;
	void passBegins(const char *name, uint32_t width = 0u, uint32_t height = 0u, VkImage target = VK_NULL_HANDLE);
	void passEnds();
	void draws(); // (or copies, or sums)
	// Room for a few numbers, until the commands have run.
	uint8_t *numbers(NSUInteger bytes, VkBuffer &buffer, NSUInteger &offset, VkDeviceAddress *address = nullptr);
	void barrier(VkImage image, VkImageAspectFlags aspect, uint32_t level, uint32_t levels, VkImageLayout from, VkImageLayout to, VkPipelineStageFlags a, VkAccessFlags aa,
		VkPipelineStageFlags b, VkAccessFlags ba) const;
};
struct VkPartsOfLayer
{
	SDL_Window *window = nullptr;
	VkSurfaceKHR surface = VK_NULL_HANDLE;
	VkSwapchainKHR chain = VK_NULL_HANDLE;
	VkExtent2D size = {};
	bool synced = true, stale = false;
	CGSize askedFor;
	std::vector<id<MTLTexture>> images;
	std::vector<VkSemaphore> rendered, acquired;
	size_t turn = 0u;
	struct Unused { uint32_t image; uint64_t acquired; };
	std::vector<Unused> unused; // pictures that were fetched, but never sent to the screen: given out again first, as Metal does it
	std::mutex unusedLock;
};

namespace
{

// ---------------------------------------------------------------------------
// Gpu
// ---------------------------------------------------------------------------

bool Gpu::allocate(uint32_t type, VkDeviceSize size, bool map, VkDeviceMemory &out, void *&mapped)
{
	VkMemoryAllocateFlagsInfo flags = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_FLAGS_INFO };
	flags.flags = VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT;
	VkMemoryAllocateInfo info = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, card.rayTracing ? &flags : nullptr, size, type };
	Heap &heap = heaps[memory.memoryTypes[type].heapIndex];
	const auto start = std::chrono::steady_clock::now();
	// What was refused is asked for again with every draw that needs it, in every kind of memory: dozens of calls into
	// the driver a frame in a small scene, thousands in a match. So not more often than now and then.
	if (start >= heap.until)
		heap.refused = ~0ull;
	else if (size >= heap.refused)
		return false;
	// (more than there is of it: some drivers grant that, and move it back and forth ever after)
	if (heap.used + size > heap.size || vkAllocateMemory(device, &info, nullptr, &out) != VK_SUCCESS)
	{
		heap.refused = (std::min)(heap.refused, static_cast<uint64_t>(size));
		heap.until = start + std::chrono::seconds(1);
		++refusals;
		refusedSeconds += std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
		out = VK_NULL_HANDLE;
		s_recorder.event("memory refused: %llu KB of type %u", static_cast<unsigned long long>(size >> 10), type);
		return false;
	}
	s_places.name(reinterpret_cast<uint64_t>(out), "memory of type %u, %llu KB", type, static_cast<unsigned long long>(size >> 10));
	s_recorder.event("memory taken: %llu KB of type %u (0x%llx)", static_cast<unsigned long long>(size >> 10), type, static_cast<unsigned long long>(reinterpret_cast<uint64_t>(out)));
	mapped = nullptr;
	if (map && !ok(vkMapMemory(device, out, 0u, VK_WHOLE_SIZE, 0u, &mapped), "vkMapMemory"))
	{
		vkFreeMemory(device, out, nullptr);
		out = VK_NULL_HANDLE; // (else it would be freed once more with what asked for it)
		return false;
	}
	heap.used += size;
	return true;
}

bool Gpu::find(const VkMemoryRequirements &need, VkMemoryPropertyFlags must, VkMemoryPropertyFlags good, bool image, Room &room)
{
	const std::lock_guard<std::recursive_mutex> lock(mutex);
	const bool map = (must & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT) != 0u;
	for (int attempt = 0; attempt < 3; ++attempt)
	{
		const VkMemoryPropertyFlags want = attempt == 0 ? (must | good) : (attempt == 1 ? must : (map ? VkMemoryPropertyFlags(VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT) : 0u));
		for (uint32_t type = 0u; type < memory.memoryTypeCount; ++type)
		{
			if (!(need.memoryTypeBits & (1u << type)) || (memory.memoryTypes[type].propertyFlags & want) != want)
				continue;
			const VkDeviceSize alignment = (std::max)(need.alignment, static_cast<VkDeviceSize>(image ? 1u : 256u));
			const VkDeviceSize size = (need.size + 255u) & ~VkDeviceSize(255u);
			constexpr VkDeviceSize kBlock = 64u << 20;
			room.size = size;
			room.pool = type * 2u + (image ? 1u : 0u);
			if (size > kBlock / 4u)
			{
				if (!allocate(type, size, map, room.memory, room.mapped))
					continue;
				room.offset = 0u;
				room.block = ~0u;
				return true;
			}
			std::vector<Block> &blocks = m_pools[room.pool];
			for (size_t pass = 0; pass < 2u; ++pass)
			{
				for (size_t b = 0; b < blocks.size(); ++b)
				{
					Block &block = blocks[b];
					for (auto it = block.gaps.begin(); it != block.gaps.end(); ++it)
					{
						const VkDeviceSize at = (it->first + alignment - 1u) / alignment * alignment, end = it->first + it->second;
						if (at + size > end)
							continue;
						const VkDeviceSize start = it->first;
						block.gaps.erase(it);
						if (at > start) block.gaps[start] = at - start;
						if (at + size < end) block.gaps[at + size] = end - at - size;
						room.memory = block.memory;
						room.offset = at;
						room.block = static_cast<uint32_t>(b);
						room.mapped = block.mapped ? static_cast<uint8_t *>(block.mapped) + at : nullptr;
						return true;
					}
				}
				Block fresh_;
				if (pass == 1u)
					break;
				// (a smaller one where that much is not left)
				fresh_.size = kBlock;
				if (!allocate(type, kBlock, map, fresh_.memory, fresh_.mapped) &&
					!allocate(type, fresh_.size = (std::max)(size, kBlock / 16u), map, fresh_.memory, fresh_.mapped))
					break;
				fresh_.gaps[0u] = fresh_.size;
				blocks.push_back(std::move(fresh_));
			}
		}
	}
	return ok(VK_ERROR_OUT_OF_DEVICE_MEMORY, "finding graphics memory");
}

void Gpu::giveBack(const Room &room)
{
	if (room.memory == VK_NULL_HANDLE)
		return;
	const std::lock_guard<std::recursive_mutex> lock(mutex);
	if (room.block == ~0u)
	{
		vkFreeMemory(device, room.memory, nullptr);
		s_places.forget(reinterpret_cast<uint64_t>(room.memory));
		s_recorder.event("memory given back: %llu KB of type %u (0x%llx)", static_cast<unsigned long long>(room.size >> 10), room.pool / 2u,
			static_cast<unsigned long long>(reinterpret_cast<uint64_t>(room.memory)));
		Heap &heap = heaps[memory.memoryTypes[room.pool / 2u].heapIndex];
		heap.used -= room.size;
		heap.refused = ~0ull;
		return;
	}
	auto &gaps = m_pools[room.pool][room.block].gaps;
	auto it = gaps.emplace(room.offset, room.size).first;
	const auto next = std::next(it);
	if (next != gaps.end() && it->first + it->second == next->first)
	{
		it->second += next->second;
		gaps.erase(next);
	}
	if (it != gaps.begin())
	{
		const auto before = std::prev(it);
		if (before->first + before->second == it->first)
		{
			before->second += it->second;
			gaps.erase(it);
		}
	}
}

void Gpu::later(std::function<void()> f, VkImage image)
{
	const std::lock_guard<std::recursive_mutex> lock(mutex);
	waiting.push_back({ nextNumber, std::move(f), image });
	if (live.empty())
		sweep();
}

void Gpu::sweep()
{
	const std::lock_guard<std::recursive_mutex> lock(mutex);
	const uint64_t oldest = live.empty() ? ~0ull : *live.begin();
	const auto due = std::stable_partition(waiting.begin(), waiting.end(), [&](const Rest &r) { return r.after > oldest; });
	std::vector<Rest> now(std::make_move_iterator(due), std::make_move_iterator(waiting.end()));
	waiting.erase(due, waiting.end());
	for (const Rest &r : now)
		r.destroy();
}

Context *Gpu::context()
{
	const std::lock_guard<std::recursive_mutex> lock(mutex);
	Context *c = nullptr;
	if (!free.empty())
	{
		c = free.back();
		free.pop_back();
		vkResetCommandPool(device, c->pool, 0u);
		for (size_t i = 0; i <= c->set && i < c->sets.size(); ++i)
			vkResetDescriptorPool(device, c->sets[i], 0u);
		c->set = 0u;
		c->page = 0u;
		c->used = 0u;
	}
	else
	{
		c = new Context;
		VkCommandPoolCreateInfo pool = { VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO, nullptr, VK_COMMAND_POOL_CREATE_TRANSIENT_BIT, card.family };
		VkFenceCreateInfo fence = { VK_STRUCTURE_TYPE_FENCE_CREATE_INFO };
		if (!ok(vkCreateCommandPool(device, &pool, nullptr, &c->pool), "vkCreateCommandPool") || !ok(vkCreateFence(device, &fence, nullptr, &c->fence), "vkCreateFence"))
		{
			delete c;
			return nullptr;
		}
		VkCommandBuffer two[2] = {};
		VkCommandBufferAllocateInfo info = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO, nullptr, c->pool, VK_COMMAND_BUFFER_LEVEL_PRIMARY, 2u };
		if (!ok(vkAllocateCommandBuffers(device, &info, two), "vkAllocateCommandBuffers"))
		{
			delete c;
			return nullptr;
		}
		c->cb = two[0];
		c->before = two[1];
		const VkQueryPoolCreateInfo times = { VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO, nullptr, 0u, VK_QUERY_TYPE_TIMESTAMP, 2u + 2u * Context::kSteps, 0u };
		if (card.properties.limits.timestampComputeAndGraphics)
			ok(vkCreateQueryPool(device, &times, nullptr, &c->times), "vkCreateQueryPool");
	}
	if (c->times)
		vkResetQueryPool(device, c->times, 0u, 2u + 2u * Context::kSteps);
	c->steps = 0u;
	c->number = nextNumber++;
	live.insert(c->number);
	VkCommandBufferBeginInfo begin = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO, nullptr, VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT, nullptr };
	vkBeginCommandBuffer(c->cb, &begin);
	if (c->times)
		vkCmdWriteTimestamp(c->cb, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, c->times, 0u); // (once what was sent before is done)
	return c;
}

void Gpu::release(Context *c)
{
	const std::lock_guard<std::recursive_mutex> lock(mutex);
	live.erase(c->number);
	free.push_back(c);
	sweep();
}

void Gpu::firstLayout(VkImage image, VkImageAspectFlags aspect, uint32_t levels, bool clear)
{
	const std::lock_guard<std::recursive_mutex> lock(mutex);
	VkImageMemoryBarrier b = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER };
	b.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
	b.newLayout = clear ? VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL : kRest;
	b.dstAccessMask = clear ? VK_ACCESS_TRANSFER_WRITE_BIT : VK_ACCESS_SHADER_READ_BIT;
	b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	b.image = image;
	b.subresourceRange = { aspect, 0u, levels, 0u, 1u };
	fresh.push_back(b);
	if (clear)
		toClear.push_back({ image, levels });
}

void Gpu::submit(Context *c, const id<MTLCommandBuffer> &cb)
{
	std::unique_lock<std::recursive_mutex> lock(mutex);
	if (m_closed) // (the program is ending: see close)
	{
		lock.unlock();
		while (std::this_thread::get_id() != m_closer)
			std::this_thread::sleep_for(std::chrono::hours(1)); // (this thread ends with the program)
		std::vector<std::function<void(id<MTLCommandBuffer>)>> handlers;
		handlers.swap(cb->handlers);
		for (const auto &h : handlers)
			h(cb);
		const std::lock_guard<std::mutex> hold(cb->mutex);
		cb->failed = cb->done = true;
		cb->finished.notify_all();
		return;
	}
	if (c->times)
		vkCmdWriteTimestamp(c->cb, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, c->times, 1u);
	vkEndCommandBuffer(c->cb);
	VkCommandBuffer list[2];
	uint32_t n = 0u;
	if (!fresh.empty())
	{
		VkCommandBufferBeginInfo begin = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO, nullptr, VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT, nullptr };
		vkBeginCommandBuffer(c->before, &begin);
		if (vkCmdSetCheckpointNV)
			vkCmdSetCheckpointNV(c->before, s_recorder.mark({ "the first clear of new pictures", c->number, 0u, static_cast<uint32_t>(fresh.size()) }));
		vkCmdPipelineBarrier(c->before, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0u, 0u, nullptr, 0u, nullptr,
			static_cast<uint32_t>(fresh.size()), fresh.data());
		std::vector<VkImageMemoryBarrier> after;
		for (const auto &x : toClear)
		{
			const VkClearColorValue zero = {};
			const VkImageSubresourceRange all = { VK_IMAGE_ASPECT_COLOR_BIT, 0u, x.second, 0u, 1u };
			vkCmdClearColorImage(c->before, x.first, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &zero, 1u, &all);
			VkImageMemoryBarrier b = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER, nullptr, VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT,
				VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, kRest, VK_QUEUE_FAMILY_IGNORED, VK_QUEUE_FAMILY_IGNORED, x.first, all };
			after.push_back(b);
		}
		if (!after.empty())
			vkCmdPipelineBarrier(c->before, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0u, 0u, nullptr, 0u, nullptr,
				static_cast<uint32_t>(after.size()), after.data());
		vkEndCommandBuffer(c->before);
		// GeneralsX @bugfix Jarrod Strachan 27/12/2026 A picture that was dropped before anything had used it is still cleared here, by
		// work that began after it was dropped: it has to wait for that as well. Its memory was given back while the card was
		// clearing it, and the card stopped answering.
		for (Rest &r : waiting)
			if (r.image && std::any_of(fresh.begin(), fresh.end(), [&](const VkImageMemoryBarrier &b) { return b.image == r.image; }))
				r.after = (std::max)(r.after, c->number + 1u);
		fresh.clear();
		toClear.clear();
		list[n++] = c->before;
	}
	list[n++] = c->cb;
	VkSubmitInfo info = { VK_STRUCTURE_TYPE_SUBMIT_INFO };
	info.commandBufferCount = n;
	info.pCommandBuffers = list;
	const VkPipelineStageFlags at = VK_PIPELINE_STAGE_ALL_COMMANDS_BIT;
	VkSemaphore waits = VK_NULL_HANDLE, signals = VK_NULL_HANDLE;
	if (cb->shown)
	{
		waits = reinterpret_cast<VkSemaphore>(cb->shown->acquired);
		signals = reinterpret_cast<VkSemaphore>(cb->shown->rendered);
		info.waitSemaphoreCount = 1u;
		info.pWaitSemaphores = &waits;
		info.pWaitDstStageMask = &at;
		info.signalSemaphoreCount = 1u;
		info.pSignalSemaphores = &signals;
	}
	vkResetFences(device, 1u, &c->fence);
	cb->vk->record.shown = static_cast<bool>(cb->shown);
	c->steps = closer ? static_cast<uint32_t>(cb->vk->record.passes.size()) : 0u;
	s_recorder.sent(std::move(cb->vk->record));
	const bool sent = ok(vkQueueSubmit(queue, 1u, &info, c->fence), "vkQueueSubmit");
	if (cb->shown && sent)
	{
		VkPartsOfLayer &layer = *cb->shown->layer->vk;
		VkPresentInfoKHR p = { VK_STRUCTURE_TYPE_PRESENT_INFO_KHR };
		p.waitSemaphoreCount = 1u;
		p.pWaitSemaphores = &signals;
		p.swapchainCount = 1u;
		p.pSwapchains = &layer.chain;
		p.pImageIndices = &cb->shown->image;
		cb->shown->used = true;
		if (const VkResult r = vkQueuePresentKHR(queue, &p); r != VK_SUCCESS)
		{
			layer.stale = true;
			if (r == VK_ERROR_DEVICE_LOST)
				ok(r, "vkQueuePresentKHR");
		}
	}
	if (!sent)
	{
		// (a lost graphics card: nothing to wait for)
		cb->failed = true;
		VkFenceCreateInfo done = { VK_STRUCTURE_TYPE_FENCE_CREATE_INFO, nullptr, VK_FENCE_CREATE_SIGNALED_BIT };
		vkDestroyFence(device, c->fence, nullptr);
		vkCreateFence(device, &done, nullptr, &c->fence);
	}
	m_flying.push_back({ c, cb });
	m_sent.notify_all();
}

// GeneralsX @feature Jarrod Strachan 29/12/2026 Did the card really do it? A driver may call work done that a dying card never did, and tell
// of the loss only later: some 300 ms and 28 works later on one player's computer. The times that the card writes at the start and
// the end of the work (and, when watched closer, of each step) do not lie: where they are missing, it died. The driver is then asked at once.
bool Gpu::seeThrough(const Context &c, bool finished)
{
	if (!c.times)
		return finished && !s_cardLost;
	const uint32_t steps = (std::min)(c.steps, Context::kSteps), n = 2u + 2u * steps;
	std::vector<uint64_t> told(n * 2u); // time, and whether there is one
	vkGetQueryPoolResults(device, c.times, 0u, n, told.size() * 8u, told.data(), 16u, VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WITH_AVAILABILITY_BIT);
	pretendCut(told, m_cut);
	if (finished && told[3])
	{
		++m_seenThrough;
		if (m_cut)
			s_recorder.notCut();
		m_cut = false;
		return true;
	}
	// (a card that never tells its times proves nothing)
	if (m_cut || m_seenThrough < 10u)
		return finished && !m_cut && !s_cardLost;
	m_cut = true;
	std::vector<uint8_t> came(steps);
	for (uint32_t i = 0u; i < steps; ++i)
		came[i] = told[(3u + 2u * i) * 2u + 1u] ? kStepDone : told[(2u + 2u * i) * 2u + 1u] ? kStepBegun : kStepNotBegun;
	s_recorder.cut(c.number, std::move(came));
	if (finished)
	{
		const std::lock_guard<std::recursive_mutex> lock(mutex);
		const bool well = ok(vkDeviceWaitIdle(device), "vkDeviceWaitIdle");
		s_recorder.event("work %llu was called done, but the card did not do all of it; the driver %s", static_cast<unsigned long long>(c.number),
			well ? "knows of nothing wrong" : "now tells that the card is lost");
	}
	return false;
}

// Its own thread: waits for each command buffer in turn, and tells who asked.
void Gpu::land()
{
	for (;;)
	{
		std::pair<Context *, id<MTLCommandBuffer>> one;
		{
			std::unique_lock<std::recursive_mutex> lock(mutex);
			m_sent.wait(lock, [&]() { return !m_flying.empty() || m_closed; });
			if (m_flying.empty())
			{
				m_gone = true;
				m_landed.notify_all();
				return;
			}
			one = m_flying.front();
		}
		const bool sent = !one.second->failed;
		const bool finished = ok(vkWaitForFences(device, 1u, &one.first->fence, VK_TRUE, ~0ull), "vkWaitForFences");
		if (!finished)
			one.second->failed = true;
		if (sent && seeThrough(*one.first, finished))
		{
			s_lastFinished = nowMs();
			s_recorder.done(one.first->number);
		}
		pretendLoss();
		uint64_t times[2] = {};
		if (one.first->times && vkGetQueryPoolResults(device, one.first->times, 0u, 2u, sizeof(times), times, 8u, VK_QUERY_RESULT_64_BIT) == VK_SUCCESS)
		{
			one.second->GPUStartTime = static_cast<double>(times[0]) * card.properties.limits.timestampPeriod * 1e-9;
			one.second->GPUEndTime = static_cast<double>(times[1]) * card.properties.limits.timestampPeriod * 1e-9;
		}
		std::vector<std::function<void(id<MTLCommandBuffer>)>> handlers;
		handlers.swap(one.second->handlers);
		for (const auto &h : handlers)
			h(one.second);
		handlers.clear();
		{
			const std::lock_guard<std::recursive_mutex> lock(mutex);
			one.second->shown = nil;
			release(one.first);
			m_flying.pop_front();
		}
		{
			const std::lock_guard<std::mutex> lock(one.second->mutex);
			one.second->done = true;
			one.second->finished.notify_all();
		}
		m_landed.notify_all();
	}
}

// When the program ends, the graphics driver takes itself down. Nothing of ours may still be under way then.
void Gpu::close()
{
	std::unique_lock<std::recursive_mutex> lock(mutex);
	m_closer = std::this_thread::get_id();
	m_closed = true;
	m_sent.notify_all();
	m_landed.wait(lock, [&]() { return m_gone; });
	vkDeviceWaitIdle(device);
}

void Gpu::idle()
{
	std::unique_lock<std::recursive_mutex> lock(mutex);
	m_landed.wait(lock, [&]() { return m_flying.empty(); });
	vkDeviceWaitIdle(device);
}

// Of a lost card: until all that was sent has been looked at, but not for long.
void Gpu::settle()
{
	std::unique_lock<std::recursive_mutex> lock(mutex);
	m_landed.wait_for(lock, std::chrono::milliseconds(500), [&]() { return m_flying.empty(); });
}

VkSampler Gpu::sampler(const MTLSamplerDescriptor &d, bool compare)
{
	const std::lock_guard<std::recursive_mutex> lock(mutex);
	std::array<uint32_t, 9> key = { d.minFilter, d.magFilter, d.mipFilter, d.sAddressMode, d.tAddressMode, d.rAddressMode, static_cast<uint32_t>(d.maxAnisotropy) | (compare ? 256u : 0u) };
	std::memcpy(&key[7], &d.lodMinClamp, 4);
	std::memcpy(&key[8], &d.lodMaxClamp, 4);
	const auto it = samplers.find(key);
	if (it != samplers.end())
		return it->second;
	const auto address = [](MTLSamplerAddressMode m)
	{
		return m == MTLSamplerAddressModeRepeat ? VK_SAMPLER_ADDRESS_MODE_REPEAT :
			(m == MTLSamplerAddressModeMirrorRepeat ? VK_SAMPLER_ADDRESS_MODE_MIRRORED_REPEAT : VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE);
	};
	VkSamplerCreateInfo info = { VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO };
	info.minFilter = d.minFilter == MTLSamplerMinMagFilterLinear ? VK_FILTER_LINEAR : VK_FILTER_NEAREST;
	info.magFilter = d.magFilter == MTLSamplerMinMagFilterLinear ? VK_FILTER_LINEAR : VK_FILTER_NEAREST;
	info.mipmapMode = d.mipFilter == MTLSamplerMipFilterLinear ? VK_SAMPLER_MIPMAP_MODE_LINEAR : VK_SAMPLER_MIPMAP_MODE_NEAREST;
	info.addressModeU = address(d.sAddressMode);
	info.addressModeV = address(d.tAddressMode);
	info.addressModeW = address(d.rAddressMode);
	info.anisotropyEnable = d.maxAnisotropy > 1u;
	info.maxAnisotropy = (std::min)(static_cast<float>(d.maxAnisotropy), card.properties.limits.maxSamplerAnisotropy);
	info.compareEnable = compare;
	info.compareOp = VK_COMPARE_OP_LESS_OR_EQUAL;
	info.minLod = d.lodMinClamp;
	info.maxLod = d.lodMaxClamp > 1000.0f ? VK_LOD_CLAMP_NONE : d.lodMaxClamp;
	if (d.mipFilter == MTLSamplerMipFilterNotMipmapped)
	{
		info.minLod = 0.0f;
		info.maxLod = 0.25f; // (only the first level, but still the right filter for near and far)
	}
	VkSampler s = VK_NULL_HANDLE;
	ok(vkCreateSampler(device, &info, nullptr, &s), "vkCreateSampler");
	samplers[key] = s;
	return s;
}

void Gpu::savePipelines(bool now)
{
	if (m_cachePath.empty() || pipelinesMade == m_pipelinesSaved)
		return;
	const auto t = std::chrono::steady_clock::now();
	if (!now && t - m_cacheSaved < std::chrono::seconds(30))
		return;
	m_cacheSaved = t;
	m_pipelinesSaved = pipelinesMade;
	size_t size = 0u;
	if (vkGetPipelineCacheData(device, pipelines, &size, nullptr) != VK_SUCCESS || size == 0u)
		return;
	std::vector<uint8_t> data(size);
	if (vkGetPipelineCacheData(device, pipelines, &size, data.data()) != VK_SUCCESS)
		return;
	const std::string part = m_cachePath + ".new";
	if (FILE *f = std::fopen(part.c_str(), "wb"))
	{
		const bool whole = std::fwrite(data.data(), 1, size, f) == size;
		std::fclose(f);
		if (whole)
		{
			std::remove(m_cachePath.c_str());
			std::rename(part.c_str(), m_cachePath.c_str());
		}
	}
}

bool Gpu::open(uint32_t which)
{
	const Instance &i = instance();
	if (which >= i.cards.size() || !i.cards[which].usable)
		return false;
	card = i.cards[which];
	vkGetPhysicalDeviceMemoryProperties(card.device, &memory);
	for (uint32_t i = 0u; i < memory.memoryHeapCount; ++i)
		heaps[i].size = pretended(memory.memoryHeaps[i].size);

	VkPhysicalDeviceVulkan13Features has13 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES };
	VkPhysicalDeviceVulkan12Features has12 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES, &has13 };
	VkPhysicalDeviceFeatures2 has = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &has12 };
	vkGetPhysicalDeviceFeatures2(card.device, &has);

	std::vector<const char *> extensions = { VK_KHR_SWAPCHAIN_EXTENSION_NAME };
	VkPhysicalDeviceRayQueryFeaturesKHR query = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR };
	query.rayQuery = VK_TRUE;
	VkPhysicalDeviceAccelerationStructureFeaturesKHR structures = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR, &query };
	structures.accelerationStructure = VK_TRUE;
	VkPhysicalDeviceVulkan13Features v13 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES };
	v13.dynamicRendering = VK_TRUE;
	v13.shaderDemoteToHelperInvocation = has13.shaderDemoteToHelperInvocation;
	v13.maintenance4 = has13.maintenance4;
	VkPhysicalDeviceVulkan12Features v12 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES, &v13 };
	v12.scalarBlockLayout = VK_TRUE;
	v12.hostQueryReset = VK_TRUE;
	v12.bufferDeviceAddress = card.rayTracing;
	VkPhysicalDeviceFeatures2 f = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &v12 };
	f.features.textureCompressionBC = VK_TRUE;
	f.features.independentBlend = VK_TRUE;
	f.features.shaderClipDistance = VK_TRUE;
	f.features.samplerAnisotropy = has.features.samplerAnisotropy;
	f.features.depthClamp = has.features.depthClamp;
	f.features.depthBiasClamp = has.features.depthBiasClamp;
	f.features.fillModeNonSolid = has.features.fillModeNonSolid;
	f.features.largePoints = has.features.largePoints;
	f.features.shaderInt64 = has.features.shaderInt64;
	longIntegers = has.features.shaderInt64;
	if (const char *check = std::getenv("FAM_VK_CHECK"); !check || check[0] != '1')
		offsetStep = (std::max)(card.properties.limits.minStorageBufferOffsetAlignment, VkDeviceSize(1u));
	f.features.robustBufferAccess = has.features.robustBufferAccess; // (as Metal: reading past the end gives nothing worse than zeros)
	if (card.rayTracing)
	{
		extensions.push_back(VK_KHR_RAY_QUERY_EXTENSION_NAME);
		extensions.push_back(VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME);
		extensions.push_back(VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME);
		v13.pNext = &structures;
	}
	if (card.pushDescriptors)
		extensions.push_back(VK_KHR_PUSH_DESCRIPTOR_EXTENSION_NAME);
	if (card.portability)
		extensions.push_back("VK_KHR_portability_subset");
	VkPhysicalDeviceFaultFeaturesEXT faults = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FAULT_FEATURES_EXT, f.pNext, VK_TRUE, VK_FALSE };
	if (card.tellsFaults)
	{
		extensions.push_back(VK_EXT_DEVICE_FAULT_EXTENSION_NAME);
		f.pNext = &faults;
	}
	VkPhysicalDeviceAddressBindingReportFeaturesEXT addresses = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ADDRESS_BINDING_REPORT_FEATURES_EXT, f.pNext, VK_TRUE };
	closer = stoppedLately();
	if (card.tellsAddresses && s_places.on)
	{
		extensions.push_back(VK_EXT_DEVICE_ADDRESS_BINDING_REPORT_EXTENSION_NAME);
		f.pNext = &addresses;
	}
	if (card.tellsPlace)
		extensions.push_back(VK_NV_DEVICE_DIAGNOSTIC_CHECKPOINTS_EXTENSION_NAME);
	void *const usual = f.pNext;
	const size_t usualExtensions = extensions.size();
	VkPhysicalDevicePipelineExecutablePropertiesFeaturesKHR shaders = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PIPELINE_EXECUTABLE_PROPERTIES_FEATURES_KHR, f.pNext, VK_TRUE };
	if (closer && card.tellsShaders)
	{
		extensions.push_back(VK_KHR_PIPELINE_EXECUTABLE_PROPERTIES_EXTENSION_NAME);
		f.pNext = &shaders;
	}
	const float priority = 1.0f;
	VkDeviceQueueCreateInfo q = { VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO, nullptr, 0u, card.family, 1u, &priority };
	VkDeviceCreateInfo info = { VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, &f, 0u, 1u, &q };
	info.enabledExtensionCount = static_cast<uint32_t>(extensions.size());
	info.ppEnabledExtensionNames = extensions.data();
	VkResult made = vkCreateDevice(card.device, &info, nullptr, &device);
	if (made != VK_SUCCESS && f.pNext != usual)
	{
		// (watching must never be what keeps the game from starting)
		f.pNext = usual;
		info.enabledExtensionCount = static_cast<uint32_t>(usualExtensions);
		card.tellsShaders = false;
		s_recorder.event("the driver refused the closer watch (%d)", static_cast<int>(made));
		made = vkCreateDevice(card.device, &info, nullptr, &device);
	}
	if (!ok(made, "vkCreateDevice"))
		return false;
#define X(name) name = reinterpret_cast<PFN_##name>(vkGetDeviceProcAddr(device, #name)); if (!name) { std::fprintf(stderr, "[Vulkan] no " #name "\n"); return false; }
	VK_DEVICE_CALLS(X)
#undef X
#define X(name) name = reinterpret_cast<PFN_##name>(vkGetDeviceProcAddr(device, #name));
	VK_OPTIONAL_CALLS(X)
#undef X
	pushes = card.pushDescriptors && vkCmdPushDescriptorSetKHR != nullptr && !std::getenv("FAM_VK_NO_PUSH");
	card.rayTracing = card.rayTracing && vkCreateAccelerationStructureKHR && vkCmdBuildAccelerationStructuresKHR && vkGetAccelerationStructureDeviceAddressKHR;
	vkGetDeviceQueue(device, card.family, 0u, &queue);

	// Pipelines made before are kept on disk, so that they are ready at once the next time.
	std::vector<uint8_t> kept;
	const std::string dir = cacheFolder();
	if (!dir.empty())
	{
		char name[80];
		std::snprintf(name, sizeof(name), "/pipelines-%04x-%04x-%08x.bin", card.properties.vendorID, card.properties.deviceID, card.properties.driverVersion);
		m_cachePath = dir + name;
		if (FILE *file = std::fopen(m_cachePath.c_str(), "rb"))
		{
			uint8_t part[65536];
			for (size_t n; (n = std::fread(part, 1, sizeof(part), file)) > 0u;)
				kept.insert(kept.end(), part, part + n);
			std::fclose(file);
		}
	}
	VkPipelineCacheCreateInfo cache = { VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO, nullptr, 0u, kept.size(), kept.data() };
	if (vkCreatePipelineCache(device, &cache, nullptr, &pipelines) != VK_SUCCESS)
	{
		cache.initialDataSize = 0u;
		ok(vkCreatePipelineCache(device, &cache, nullptr, &pipelines), "vkCreatePipelineCache");
	}
	std::thread(&Gpu::land, this).detach();
	return true;
}

Gpu *Gpu::start(uint32_t which)
{
	static std::recursive_mutex once; // (what is made below comes here again)
	const std::lock_guard<std::recursive_mutex> lock(once);
	if (s_gpu)
		return s_gpu;
	Gpu *g = new Gpu; // (kept until the program ends)
	if (!g->open(which))
	{
		delete g;
		return nullptr;
	}
	s_gpu = g;
	std::atexit([]() { s_gpu->close(); }); // (runs before what the driver registered when it was loaded)
#ifdef _MSC_VER
	std::at_quick_exit([]() { s_gpu->close(); }); // (how the game ends)
#endif
	id<MTLDevice> d = new MTLDevice;
	d->which = which;
	g->noneBuffer = d->newBufferWithLength_options(65536u, MTLResourceStorageModeShared);
	id<MTLTextureDescriptor> t = MTLTextureDescriptor::new_();
	t->usage = MTLTextureUsageShaderRead;
	g->none2D = d->newTextureWithDescriptor(t);
	t->pixelFormat = MTLPixelFormatRGBA32Uint;
	g->noneUint = d->newTextureWithDescriptor(t);
	t->pixelFormat = MTLPixelFormatRGBA8Unorm;
	t->textureType = MTLTextureType3D;
	g->none3D = d->newTextureWithDescriptor(t);
	g->noneSampler = d->newSamplerStateWithDescriptor(MTLSamplerDescriptor::new_());
	std::fprintf(stderr, "[Vulkan] %s, Vulkan %u.%u, ray tracing %s.\n", g->card.properties.deviceName, VK_API_VERSION_MAJOR(g->card.properties.apiVersion),
		VK_API_VERSION_MINOR(g->card.properties.apiVersion), g->card.rayTracing ? "yes" : "no");
	return g;
}

// ---------------------------------------------------------------------------
// Formats
// ---------------------------------------------------------------------------

struct FormatInfo { VkFormat vk; uint32_t bytes; bool block; };
FormatInfo formatInfo(MTLPixelFormat f)
{
	switch (f)
	{
	case MTLPixelFormatR8Unorm: return { VK_FORMAT_R8_UNORM, 1u, false };
	case MTLPixelFormatR16Float: return { VK_FORMAT_R16_SFLOAT, 2u, false };
	case MTLPixelFormatR32Float: return { VK_FORMAT_R32_SFLOAT, 4u, false };
	case MTLPixelFormatRG16Float: return { VK_FORMAT_R16G16_SFLOAT, 4u, false };
	case MTLPixelFormatRGBA8Unorm: return { VK_FORMAT_R8G8B8A8_UNORM, 4u, false };
	case MTLPixelFormatRGBA8Unorm_sRGB: return { VK_FORMAT_R8G8B8A8_SRGB, 4u, false };
	case MTLPixelFormatRGBA8Snorm: return { VK_FORMAT_R8G8B8A8_SNORM, 4u, false };
	case MTLPixelFormatBGRA8Unorm: return { VK_FORMAT_B8G8R8A8_UNORM, 4u, false };
	case MTLPixelFormatBGRA8Unorm_sRGB: return { VK_FORMAT_B8G8R8A8_SRGB, 4u, false };
	case MTLPixelFormatRGB10A2Unorm: return { VK_FORMAT_A2B10G10R10_UNORM_PACK32, 4u, false };
	case MTLPixelFormatRG11B10Float: return { VK_FORMAT_B10G11R11_UFLOAT_PACK32, 4u, false };
	case MTLPixelFormatRG32Uint: return { VK_FORMAT_R32G32_UINT, 8u, false };
	case MTLPixelFormatRGBA16Unorm: return { VK_FORMAT_R16G16B16A16_UNORM, 8u, false };
	case MTLPixelFormatRGBA16Float: return { VK_FORMAT_R16G16B16A16_SFLOAT, 8u, false };
	case MTLPixelFormatRGBA32Uint: return { VK_FORMAT_R32G32B32A32_UINT, 16u, false };
	case MTLPixelFormatRGBA32Float: return { VK_FORMAT_R32G32B32A32_SFLOAT, 16u, false };
	case MTLPixelFormatBC1_RGBA: return { VK_FORMAT_BC1_RGBA_UNORM_BLOCK, 8u, true };
	case MTLPixelFormatBC2_RGBA: return { VK_FORMAT_BC2_UNORM_BLOCK, 16u, true };
	case MTLPixelFormatBC3_RGBA: return { VK_FORMAT_BC3_UNORM_BLOCK, 16u, true };
	case MTLPixelFormatBC7_RGBAUnorm: return { VK_FORMAT_BC7_UNORM_BLOCK, 16u, true };
	case MTLPixelFormatDepth32Float: return { VK_FORMAT_D32_SFLOAT, 4u, false };
	case MTLPixelFormatDepth32Float_Stencil8: return { VK_FORMAT_D32_SFLOAT_S8_UINT, 4u, false };
	default: return { VK_FORMAT_UNDEFINED, 0u, false };
	}
}
bool isDepth(MTLPixelFormat f) { return f == MTLPixelFormatDepth32Float || f == MTLPixelFormatDepth32Float_Stencil8; }

} // namespace

// ---------------------------------------------------------------------------
// Resources
// ---------------------------------------------------------------------------

MTLBuffer::MTLBuffer() = default;
MTLBuffer::~MTLBuffer()
{
	Gpu *g = Gpu::get();
	if (vk && g)
		g->later([g, buffer = vk->buffer, room = vk->room]()
		{
			vkDestroyBuffer(g->device, buffer, nullptr);
			s_places.forget(reinterpret_cast<uint64_t>(buffer));
			g->giveBack(room);
		});
}

id<MTLBuffer> MTLDevice::newBufferWithLength_options(NSUInteger length, MTLResourceOptions options)
{
	Gpu *g = Gpu::start(which);
	if (!g || length == 0u)
		return nil;
	id<MTLBuffer> b = new MTLBuffer;
	b->vk = std::make_unique<VkBufferOfBuffer>();
	b->length = length;
	b->storageMode = options == MTLResourceStorageModePrivate ? MTLStorageModePrivate : MTLStorageModeShared;
	VkBufferCreateInfo info = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO };
	info.size = (length + 15u) & ~NSUInteger(15u);
	info.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT |
		VK_BUFFER_USAGE_INDEX_BUFFER_BIT;
	if (g->card.rayTracing)
		info.usage |= VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT | VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR |
			VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR;
	if (!ok(vkCreateBuffer(g->device, &info, nullptr, &b->vk->buffer), "vkCreateBuffer"))
	{
		b->vk = nullptr;
		return nil;
	}
	s_places.name(reinterpret_cast<uint64_t>(b->vk->buffer), "buffer of %llu, storage %d", static_cast<unsigned long long>(length), static_cast<int>(b->storageMode));
	VkMemoryRequirements need = {};
	vkGetBufferMemoryRequirements(g->device, b->vk->buffer, &need);
	// (the processor reads some of them back, so memory it reads quickly is better)
	const bool found = b->storageMode == MTLStorageModePrivate ? g->find(need, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, 0u, false, b->vk->room) :
		g->find(need, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, VK_MEMORY_PROPERTY_HOST_CACHED_BIT, false, b->vk->room);
	if (!found || !ok(vkBindBufferMemory(g->device, b->vk->buffer, b->vk->room.memory, b->vk->room.offset), "vkBindBufferMemory"))
		return nil;
	b->contents = b->vk->room.mapped;
	if (g->card.rayTracing)
	{
		VkBufferDeviceAddressInfo a = { VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO, nullptr, b->vk->buffer };
		b->vk->address = vkGetBufferDeviceAddress(g->device, &a);
	}
	if (b->contents)
		std::memset(b->contents, 0, length);
	return b;
}

id<MTLBuffer> MTLDevice::newBufferWithBytes_length_options(const void *bytes, NSUInteger length, MTLResourceOptions)
{
	id<MTLBuffer> b = newBufferWithLength_options(length, MTLResourceStorageModeShared);
	if (b && bytes)
		std::memcpy(b->contents, bytes, length);
	return b;
}

id<MTLTextureDescriptor> MTLTextureDescriptor::texture2DDescriptorWithPixelFormat_width_height_mipmapped(MTLPixelFormat format, NSUInteger w, NSUInteger h, bool mipmapped)
{
	id<MTLTextureDescriptor> d = new_();
	d->pixelFormat = format;
	d->width = w;
	d->height = h;
	if (mipmapped)
		for (NSUInteger s = (std::max)(w, h); s > 1u; s >>= 1)
			++d->mipmapLevelCount;
	return d;
}

MTLTexture::MTLTexture() = default;
MTLTexture::~MTLTexture()
{
	Gpu *g = Gpu::get();
	if (!vk || !g)
		return;
	g->later([g, image = vk->ours ? vk->image : VkImage(VK_NULL_HANDLE), read = vk->read, draw = vk->draw, room = vk->room]()
	{
		if (read) vkDestroyImageView(g->device, read, nullptr);
		for (VkImageView v : draw) vkDestroyImageView(g->device, v, nullptr);
		if (image)
		{
			// (never used: its first layout must not be asked for any more)
			g->fresh.erase(std::remove_if(g->fresh.begin(), g->fresh.end(), [&](const VkImageMemoryBarrier &b) { return b.image == image; }), g->fresh.end());
			g->toClear.erase(std::remove_if(g->toClear.begin(), g->toClear.end(), [&](const auto &c) { return c.first == image; }), g->toClear.end());
			vkDestroyImage(g->device, image, nullptr);
			s_places.forget(reinterpret_cast<uint64_t>(image));
			if (room.size >= (4u << 20))
				s_recorder.event("large picture let go: %llu KB (0x%llx)", static_cast<unsigned long long>(room.size >> 10), static_cast<unsigned long long>(reinterpret_cast<uint64_t>(image)));
		}
		g->giveBack(room);
	}, vk->ours ? vk->image : VkImage(VK_NULL_HANDLE));
}

namespace
{
bool makeViews(Gpu &g, MTLTexture &t, bool readable)
{
	VkImageOfTexture &v = *t.vk;
	VkImageViewCreateInfo info = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO };
	info.image = v.image;
	info.viewType = t.textureType == MTLTextureType3D ? VK_IMAGE_VIEW_TYPE_3D : VK_IMAGE_VIEW_TYPE_2D;
	info.format = v.format;
	info.subresourceRange = { static_cast<VkImageAspectFlags>(isDepth(t.pixelFormat) ? VK_IMAGE_ASPECT_DEPTH_BIT : VK_IMAGE_ASPECT_COLOR_BIT), 0u,
		static_cast<uint32_t>(t.mipmapLevelCount), 0u, 1u };
	if (readable && !ok(vkCreateImageView(g.device, &info, nullptr, &v.read), "vkCreateImageView"))
		return false;
	if (t.usage & MTLTextureUsageRenderTarget)
	{
		info.subresourceRange.aspectMask = v.aspect;
		info.subresourceRange.levelCount = 1u;
		for (uint32_t level = 0u; level < t.mipmapLevelCount; ++level)
		{
			info.subresourceRange.baseMipLevel = level;
			VkImageView view = VK_NULL_HANDLE;
			if (!ok(vkCreateImageView(g.device, &info, nullptr, &view), "vkCreateImageView"))
				return false;
			v.draw.push_back(view);
		}
	}
	return true;
}
} // namespace

id<MTLTexture> MTLDevice::newTextureWithDescriptor(const id<MTLTextureDescriptor> &d)
{
	Gpu *g = Gpu::start(which);
	const FormatInfo format = formatInfo(d->pixelFormat);
	if (!g || !d || format.vk == VK_FORMAT_UNDEFINED || !d->width || !d->height)
		return nil;
	id<MTLTexture> t = new MTLTexture;
	t->vk = std::make_unique<VkImageOfTexture>();
	t->width = d->width;
	t->height = d->height;
	t->depth = d->depth;
	t->mipmapLevelCount = d->mipmapLevelCount;
	t->sampleCount = (std::max<NSUInteger>)(d->sampleCount, 1u);
	t->pixelFormat = d->pixelFormat;
	t->textureType = d->textureType;
	t->usage = d->usage;
	t->storageMode = MTLStorageModePrivate;
	t->vk->format = format.vk;
	if (isDepth(d->pixelFormat))
		t->vk->aspect = VK_IMAGE_ASPECT_DEPTH_BIT | (d->pixelFormat == MTLPixelFormatDepth32Float_Stencil8 ? VK_IMAGE_ASPECT_STENCIL_BIT : 0u);
	VkImageCreateInfo info = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO };
	info.imageType = d->textureType == MTLTextureType3D ? VK_IMAGE_TYPE_3D : VK_IMAGE_TYPE_2D;
	info.format = format.vk;
	info.extent = { static_cast<uint32_t>(d->width), static_cast<uint32_t>(d->height), static_cast<uint32_t>(d->depth) };
	info.mipLevels = static_cast<uint32_t>(d->mipmapLevelCount);
	info.arrayLayers = 1u;
	info.samples = static_cast<VkSampleCountFlagBits>(t->sampleCount);
	info.tiling = VK_IMAGE_TILING_OPTIMAL;
	info.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
	if (d->usage & MTLTextureUsageRenderTarget)
		info.usage |= isDepth(d->pixelFormat) ? VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT : VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
	if (!ok(vkCreateImage(g->device, &info, nullptr, &t->vk->image), "vkCreateImage"))
	{
		t->vk = nullptr;
		return nil;
	}
	s_places.name(reinterpret_cast<uint64_t>(t->vk->image), "picture of %ux%ux%u, format %d, levels %u, samples %u, usage %u", info.extent.width, info.extent.height,
		info.extent.depth, static_cast<int>(info.format), info.mipLevels, static_cast<uint32_t>(info.samples), static_cast<uint32_t>(d->usage));
	VkMemoryRequirements need = {};
	vkGetImageMemoryRequirements(g->device, t->vk->image, &need);
	if (!g->find(need, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, 0u, true, t->vk->room) ||
		!ok(vkBindImageMemory(g->device, t->vk->image, t->vk->room.memory, t->vk->room.offset), "vkBindImageMemory") || !makeViews(*g, *t.get(), true))
		return nil;
	g->firstLayout(t->vk->image, t->vk->aspect, info.mipLevels, !isDepth(d->pixelFormat) && !format.block);
	if (need.size >= (4u << 20))
		s_recorder.event("large picture made: %ux%u, format %d, %llu KB (0x%llx)", info.extent.width, info.extent.height, static_cast<int>(info.format),
			static_cast<unsigned long long>(need.size >> 10), static_cast<unsigned long long>(reinterpret_cast<uint64_t>(t->vk->image)));
	return t;
}

void MTLTexture::replaceRegion_mipmapLevel_withBytes_bytesPerRow(const MTLRegion &r, NSUInteger level, const void *bytes, NSUInteger rowBytes)
{
	replaceRegion_mipmapLevel_slice_withBytes_bytesPerRow_bytesPerImage(r, level, 0u, bytes, rowBytes, 0u);
}

void MTLTexture::replaceRegion_mipmapLevel_slice_withBytes_bytesPerRow_bytesPerImage(const MTLRegion &r, NSUInteger level, NSUInteger, const void *bytes, NSUInteger rowBytes,
	NSUInteger imageBytes)
{
	Gpu *g = Gpu::get();
	if (!vk || !g || !bytes)
		return;
	const FormatInfo f = formatInfo(pixelFormat);
	const NSUInteger rows = f.block ? (r.size.height + 3u) / 4u : r.size.height;
	const NSUInteger image = imageBytes ? imageBytes : rowBytes * rows;
	id<MTLDevice> d = new MTLDevice;
	id<MTLBuffer> staging = d->newBufferWithBytes_length_options(bytes, image * r.size.depth, MTLResourceStorageModeShared);
	if (!staging)
		return;
	id<MTLCommandQueue> now = new MTLCommandQueue;
	id<MTLCommandBuffer> cb = now->commandBuffer();
	id<MTLBlitCommandEncoder> blit = cb->blitCommandEncoder();
	blit->copyFromBuffer_sourceOffset_sourceBytesPerRow_sourceBytesPerImage_sourceSize_toTexture_destinationSlice_destinationLevel_destinationOrigin(staging, 0u, rowBytes, image,
		r.size, this, 0u, level, r.origin);
	blit->endEncoding();
	cb->commit();
}

id<MTLSamplerState> MTLDevice::newSamplerStateWithDescriptor(const id<MTLSamplerDescriptor> &d)
{
	Gpu *g = Gpu::start(which);
	if (!g || !d)
		return nil;
	id<MTLSamplerState> s = new MTLSamplerState;
	s->vk = reinterpret_cast<void *>(g->sampler(*d.get(), false));
	return s;
}

id<MTLDepthStencilState> MTLDevice::newDepthStencilStateWithDescriptor(const id<MTLDepthStencilDescriptor> &d)
{
	id<MTLDepthStencilState> s = new MTLDepthStencilState;
	s->made = MTLDepthStencilDescriptor::new_();
	s->made->depthCompareFunction = d->depthCompareFunction;
	s->made->depthWriteEnabled = d->depthWriteEnabled;
	s->made->frontFaceStencil = d->frontFaceStencil;
	s->made->backFaceStencil = d->backFaceStencil;
	return s;
}

// ---------------------------------------------------------------------------
// Shaders
// ---------------------------------------------------------------------------

MTLFunction::MTLFunction() = default;
MTLFunction::~MTLFunction() = default;

std::shared_ptr<VkPartsOfFunction::Compiled> VkPartsOfFunction::get(const std::vector<ShaderVarying> *from)
{
	std::string key;
	for (size_t i = 0; from && i < from->size(); ++i)
		key += (*from)[i].name + ((*from)[i].flat ? "!" : "") + " " + (*from)[i].type + ";";
	const auto it = compiled.find(key);
	if (it != compiled.end())
		return it->second;
	auto c = std::make_shared<Compiled>();
	compiled[key] = c;
	std::vector<uint32_t> words;
	if (!library->translate(name, from, c->entry, c->error) ||
		!GeneralsX::Graphics::VulkanMetal::compileGlsl(c->entry.glsl, c->entry.stage, c->entry.rayTracing, words, c->error))
	{
		if (c->error.empty()) c->error = "it did not compile";
		return c;
	}
	VkShaderModuleCreateInfo info = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, nullptr, 0u, words.size() * 4u, words.data() };
	if (!ok(vkCreateShaderModule(Gpu::get()->device, &info, nullptr, &c->module), "vkCreateShaderModule"))
		c->error = "the graphics driver refused it";
	c->entry.glsl.clear();
	return c;
}

id<MTLLibrary> MTLDevice::newLibraryWithSource_options_error(const id<NSString> &source, const id<MTLCompileOptions> &options, id<NSError> *error)
{
	if (!Gpu::start(which))
		return nil;
	std::string problem;
	std::shared_ptr<MslLibrary> l = MslLibrary::parse(source->text, options ? options->preprocessorMacros : NSDictionaryItems(), problem);
	if (!l)
	{
		if (error) *error = NSError::with(problem);
		return nil;
	}
	id<MTLLibrary> r = new MTLLibrary;
	r->source = std::static_pointer_cast<void>(l);
	return r;
}

id<MTLFunction> MTLLibrary::newFunctionWithName(const id<NSString> &name)
{
	const auto l = std::static_pointer_cast<MslLibrary>(source);
	if (!l || !l->hasEntry(name->text))
		return nil;
	id<MTLFunction> &f = functions[name->text];
	if (!f)
	{
		f = new MTLFunction;
		f->vk = std::make_unique<VkPartsOfFunction>();
		f->vk->library = l;
		f->vk->name = name->text;
	}
	return f;
}

MTLRenderPipelineState::MTLRenderPipelineState() = default;
MTLRenderPipelineState::~MTLRenderPipelineState()
{
	Gpu *g = Gpu::get();
	if (vk && g)
		g->later([g, variants = vk->variants]()
		{
			for (const auto &v : variants) vkDestroyPipeline(g->device, v.second, nullptr);
		});
}

namespace
{

VkDescriptorType descriptorType(ShaderBinding::Kind k)
{
	switch (k)
	{
	case ShaderBinding::Texture: return VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE;
	case ShaderBinding::Sampler: case ShaderBinding::FixedSampler: return VK_DESCRIPTOR_TYPE_SAMPLER;
	case ShaderBinding::AccelerationStructure: return VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR;
	default: return VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
	}
}

// Pipelines with the same resources share a layout, so what is bound stays bound from one to the next.
bool layoutFor(Gpu &g, VkPartsOfPipeline &p)
{
	struct Made { VkDescriptorSetLayout set; VkPipelineLayout layout; };
	static std::map<std::vector<uint64_t>, Made> made;
	const std::lock_guard<std::recursive_mutex> lock(g.mutex);
	std::vector<uint64_t> key;
	std::vector<VkDescriptorSetLayoutBinding> bindings;
	for (const Slot &s : p.slots)
	{
		VkDescriptorSetLayoutBinding b = { s.b.binding, descriptorType(s.b.kind), 1u, static_cast<VkShaderStageFlags>(s.fragment ? VK_SHADER_STAGE_FRAGMENT_BIT : VK_SHADER_STAGE_VERTEX_BIT),
			s.fixed ? &s.fixed : nullptr };
		bindings.push_back(b);
		key.push_back(s.b.binding | (static_cast<uint64_t>(s.b.kind) << 32));
		key.push_back(reinterpret_cast<uint64_t>(s.fixed));
	}
	const auto it = made.find(key);
	if (it != made.end())
	{
		p.setLayout = it->second.set;
		p.layout = it->second.layout;
		return true;
	}
	VkDescriptorSetLayoutCreateInfo set = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, nullptr,
		g.pushes ? VkDescriptorSetLayoutCreateFlags(VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR) : 0u, static_cast<uint32_t>(bindings.size()), bindings.data() };
	if (!ok(vkCreateDescriptorSetLayout(g.device, &set, nullptr, &p.setLayout), "vkCreateDescriptorSetLayout"))
		return false;
	const VkPushConstantRange push = { VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0u, 8u };
	VkPipelineLayoutCreateInfo info = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, nullptr, 0u, 1u, &p.setLayout, 1u, &push };
	if (!ok(vkCreatePipelineLayout(g.device, &info, nullptr, &p.layout), "vkCreatePipelineLayout"))
		return false;
	made[key] = { p.setLayout, p.layout };
	return true;
}

VkFormat vertexFormat(MTLVertexFormat f)
{
	switch (f)
	{
	case MTLVertexFormatFloat: return VK_FORMAT_R32_SFLOAT;
	case MTLVertexFormatFloat2: return VK_FORMAT_R32G32_SFLOAT;
	case MTLVertexFormatFloat3: return VK_FORMAT_R32G32B32_SFLOAT;
	case MTLVertexFormatFloat4: return VK_FORMAT_R32G32B32A32_SFLOAT;
	case MTLVertexFormatUChar4: return VK_FORMAT_R8G8B8A8_USCALED;
	case MTLVertexFormatUChar4Normalized: return VK_FORMAT_R8G8B8A8_UNORM;
	case MTLVertexFormatShort2: return VK_FORMAT_R16G16_SSCALED;
	case MTLVertexFormatShort4: return VK_FORMAT_R16G16B16A16_SSCALED;
	default: return VK_FORMAT_UNDEFINED;
	}
}

VkBlendFactor blendFactor(MTLBlendFactor f)
{
	switch (f)
	{
	case MTLBlendFactorZero: return VK_BLEND_FACTOR_ZERO;
	case MTLBlendFactorSourceColor: return VK_BLEND_FACTOR_SRC_COLOR;
	case MTLBlendFactorOneMinusSourceColor: return VK_BLEND_FACTOR_ONE_MINUS_SRC_COLOR;
	case MTLBlendFactorSourceAlpha: return VK_BLEND_FACTOR_SRC_ALPHA;
	case MTLBlendFactorOneMinusSourceAlpha: return VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
	case MTLBlendFactorDestinationColor: return VK_BLEND_FACTOR_DST_COLOR;
	case MTLBlendFactorOneMinusDestinationColor: return VK_BLEND_FACTOR_ONE_MINUS_DST_COLOR;
	case MTLBlendFactorDestinationAlpha: return VK_BLEND_FACTOR_DST_ALPHA;
	case MTLBlendFactorOneMinusDestinationAlpha: return VK_BLEND_FACTOR_ONE_MINUS_DST_ALPHA;
	default: return VK_BLEND_FACTOR_ONE;
	}
}

} // namespace

// What the driver made of a pipeline's shaders: how many registers, how much memory of their own, and so on.
void tellOfShaders(Gpu &g, VkPipeline p, const char *called)
{
	const VkPipelineInfoKHR of = { VK_STRUCTURE_TYPE_PIPELINE_INFO_KHR, nullptr, p };
	uint32_t n = 0u;
	vkGetPipelineExecutablePropertiesKHR(g.device, &of, &n, nullptr);
	std::vector<VkPipelineExecutablePropertiesKHR> parts(n, VkPipelineExecutablePropertiesKHR{ VK_STRUCTURE_TYPE_PIPELINE_EXECUTABLE_PROPERTIES_KHR });
	if (n == 0u || vkGetPipelineExecutablePropertiesKHR(g.device, &of, &n, parts.data()) < VK_SUCCESS)
		return;
	std::string says;
	for (uint32_t i = 0u; i < n; ++i)
	{
		const VkPipelineExecutableInfoKHR part = { VK_STRUCTURE_TYPE_PIPELINE_EXECUTABLE_INFO_KHR, nullptr, p, i };
		uint32_t m = 0u;
		vkGetPipelineExecutableStatisticsKHR(g.device, &part, &m, nullptr);
		std::vector<VkPipelineExecutableStatisticKHR> numbers(m, VkPipelineExecutableStatisticKHR{ VK_STRUCTURE_TYPE_PIPELINE_EXECUTABLE_STATISTIC_KHR });
		if (m == 0u || vkGetPipelineExecutableStatisticsKHR(g.device, &part, &m, numbers.data()) < VK_SUCCESS)
			continue;
		says += (says.empty() ? "" : " | ") + std::string(parts[i].name) + ":";
		for (uint32_t k = 0u; k < m; ++k)
		{
			const VkPipelineExecutableStatisticKHR &x = numbers[k];
			char text[64];
			if (x.format == VK_PIPELINE_EXECUTABLE_STATISTIC_FORMAT_FLOAT64_KHR)
				std::snprintf(text, sizeof(text), " %g", x.value.f64);
			else if (x.format == VK_PIPELINE_EXECUTABLE_STATISTIC_FORMAT_BOOL32_KHR)
				std::snprintf(text, sizeof(text), " %s", x.value.b32 ? "yes" : "no");
			else
				std::snprintf(text, sizeof(text), " %lld", static_cast<long long>(x.value.i64));
			says += (k ? ", " : " ") + std::string(x.name) + text;
		}
	}
	s_recorder.shader(called, says);
}

VkPipeline VkPartsOfPipeline::get(const VariantKey &key)
{
	if (last && key == lastKey)
		return last;
	Gpu &g = *Gpu::get();
	const auto it = variants.find(key);
	if (it != variants.end())
	{
		lastKey = key;
		return last = it->second;
	}
	std::array<VkPipelineShaderStageCreateInfo, 2> stages = {};
	stages[0] = { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_VERTEX_BIT, vertex->module, "main", nullptr };
	if (fragment)
		stages[1] = { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_FRAGMENT_BIT, fragment->module, "main", nullptr };
	std::vector<VkVertexInputAttributeDescription> attributes;
	std::vector<VkVertexInputBindingDescription> bindings;
	if (const id<MTLVertexDescriptor> v = made->vertexDescriptor)
	{
		for (uint32_t i = 0u; i < v->attributes.size(); ++i)
			if (v->attributes[i].format != MTLVertexFormatInvalid)
				attributes.push_back({ i, static_cast<uint32_t>(v->attributes[i].bufferIndex), vertexFormat(v->attributes[i].format), static_cast<uint32_t>(v->attributes[i].offset) });
		for (uint32_t i = 0u; i < v->layouts.size(); ++i)
			if (vertexBuffers & (1u << i))
				bindings.push_back({ i, v->layouts[i].stepFunction == MTLVertexStepFunctionConstant ? 0u : static_cast<uint32_t>(v->layouts[i].stride), VK_VERTEX_INPUT_RATE_VERTEX });
	}
	VkPipelineVertexInputStateCreateInfo input = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO };
	input.vertexAttributeDescriptionCount = static_cast<uint32_t>(attributes.size());
	input.pVertexAttributeDescriptions = attributes.data();
	input.vertexBindingDescriptionCount = static_cast<uint32_t>(bindings.size());
	input.pVertexBindingDescriptions = bindings.data();
	VkPipelineInputAssemblyStateCreateInfo assembly = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO };
	assembly.topology = key.kind == 0u ? VK_PRIMITIVE_TOPOLOGY_POINT_LIST : (key.kind == 1u ? VK_PRIMITIVE_TOPOLOGY_LINE_LIST : VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST);
	VkPipelineViewportStateCreateInfo view = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO };
	view.viewportCount = view.scissorCount = 1u;
	VkPipelineRasterizationStateCreateInfo raster = { VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO };
	raster.depthClampEnable = key.clamp;
	raster.polygonMode = key.lines ? VK_POLYGON_MODE_LINE : VK_POLYGON_MODE_FILL;
	raster.depthBiasEnable = VK_TRUE;
	raster.lineWidth = 1.0f;
	VkPipelineMultisampleStateCreateInfo samples = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO };
	samples.rasterizationSamples = static_cast<VkSampleCountFlagBits>(key.samples);
	VkPipelineDepthStencilStateCreateInfo depth = { VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO };
	depth.maxDepthBounds = 1.0f;
	std::array<VkPipelineColorBlendAttachmentState, 4> blends = {};
	uint32_t targets = 0u;
	for (uint32_t i = 0u; i < 4u; ++i)
	{
		if (key.color[i] == VK_FORMAT_UNDEFINED)
			continue;
		targets = i + 1u;
		const MTLRenderPipelineColorAttachmentDescriptor &c = made->colorAttachments[i];
		VkPipelineColorBlendAttachmentState &b = blends[i];
		static const VkBlendOp ops[] = { VK_BLEND_OP_ADD, VK_BLEND_OP_SUBTRACT, VK_BLEND_OP_REVERSE_SUBTRACT, VK_BLEND_OP_MIN, VK_BLEND_OP_MAX };
		b.blendEnable = c.blendingEnabled;
		b.srcColorBlendFactor = blendFactor(c.sourceRGBBlendFactor);
		b.dstColorBlendFactor = blendFactor(c.destinationRGBBlendFactor);
		b.colorBlendOp = ops[c.rgbBlendOperation];
		b.srcAlphaBlendFactor = blendFactor(c.sourceAlphaBlendFactor);
		b.dstAlphaBlendFactor = blendFactor(c.destinationAlphaBlendFactor);
		b.alphaBlendOp = ops[c.alphaBlendOperation];
		b.colorWriteMask = (c.pixelFormat != MTLPixelFormatInvalid && fragment) ? static_cast<VkColorComponentFlags>(c.writeMask) : 0u;
	}
	VkPipelineColorBlendStateCreateInfo blend = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO };
	blend.attachmentCount = targets;
	blend.pAttachments = blends.data();
	static const VkDynamicState moving[] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR, VK_DYNAMIC_STATE_DEPTH_BIAS, VK_DYNAMIC_STATE_STENCIL_REFERENCE,
		VK_DYNAMIC_STATE_STENCIL_COMPARE_MASK, VK_DYNAMIC_STATE_STENCIL_WRITE_MASK, VK_DYNAMIC_STATE_CULL_MODE, VK_DYNAMIC_STATE_FRONT_FACE,
		VK_DYNAMIC_STATE_PRIMITIVE_TOPOLOGY, VK_DYNAMIC_STATE_DEPTH_TEST_ENABLE, VK_DYNAMIC_STATE_DEPTH_WRITE_ENABLE, VK_DYNAMIC_STATE_DEPTH_COMPARE_OP,
		VK_DYNAMIC_STATE_STENCIL_TEST_ENABLE, VK_DYNAMIC_STATE_STENCIL_OP };
	VkPipelineDynamicStateCreateInfo dynamic = { VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO, nullptr, 0u, static_cast<uint32_t>(std::size(moving)), moving };
	VkPipelineRenderingCreateInfo rendering = { VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO };
	rendering.colorAttachmentCount = targets;
	rendering.pColorAttachmentFormats = key.color.data();
	rendering.depthAttachmentFormat = key.depth;
	rendering.stencilAttachmentFormat = key.stencil;
	VkGraphicsPipelineCreateInfo info = { VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, &rendering };
	info.stageCount = fragment ? 2u : 1u;
	info.pStages = stages.data();
	info.pVertexInputState = &input;
	info.pInputAssemblyState = &assembly;
	info.pViewportState = &view;
	info.pRasterizationState = &raster;
	info.pMultisampleState = &samples;
	info.pDepthStencilState = &depth;
	info.pColorBlendState = &blend;
	info.pDynamicState = &dynamic;
	info.layout = layout;
	const bool tells = g.closer && g.card.tellsShaders && vkGetPipelineExecutablePropertiesKHR && vkGetPipelineExecutableStatisticsKHR;
	if (tells)
		info.flags |= VK_PIPELINE_CREATE_CAPTURE_STATISTICS_BIT_KHR;
	VkPipeline p = VK_NULL_HANDLE;
	const int64_t started = nowMs();
	ok(vkCreateGraphicsPipelines(g.device, g.pipelines, 1u, &info, nullptr, &p), "vkCreateGraphicsPipelines");
	s_recorder.event("shaders made: %s, in %lld ms", called, static_cast<long long>(nowMs() - started));
	if (p && tells)
		tellOfShaders(g, p, called);
	++g.pipelinesMade;
	variants[key] = p;
	lastKey = key;
	return last = p;
}

id<MTLRenderPipelineState> MTLDevice::newRenderPipelineStateWithDescriptor_error(const id<MTLRenderPipelineDescriptor> &d, id<NSError> *error)
{
	Gpu *g = Gpu::start(which);
	const auto fail = [&](const std::string &why) -> id<MTLRenderPipelineState>
	{
		if (error) *error = NSError::with(why);
		return nil;
	};
	if (!g || !d || !d->vertexFunction)
		return fail("no vertex function");
	id<MTLRenderPipelineState> p = new MTLRenderPipelineState;
	p->vk = std::make_unique<VkPartsOfPipeline>();
	VkPartsOfPipeline &v = *p->vk;
	// (a copy: the caller may change the descriptor for the next one)
	v.made = MTLRenderPipelineDescriptor::new_();
	v.made->vertexFunction = d->vertexFunction;
	v.made->fragmentFunction = d->fragmentFunction;
	v.made->colorAttachments = d->colorAttachments;
	v.made->rasterSampleCount = d->rasterSampleCount;
	if (d->vertexDescriptor)
	{
		v.made->vertexDescriptor = MTLVertexDescriptor::vertexDescriptor();
		v.made->vertexDescriptor->attributes = d->vertexDescriptor->attributes;
		v.made->vertexDescriptor->layouts = d->vertexDescriptor->layouts;
	}
	v.vertex = d->vertexFunction->vk->get(nullptr);
	if (!v.vertex->error.empty())
		return fail(d->vertexFunction->vk->name + ": " + v.vertex->error);
	if (d->fragmentFunction)
	{
		v.fragment = d->fragmentFunction->vk->get(&v.vertex->entry.varyings);
		if (!v.fragment->error.empty())
			return fail(d->fragmentFunction->vk->name + ": " + v.fragment->error);
	}
	v.called = s_recorder.lasting(d->fragmentFunction ? d->vertexFunction->vk->name + "/" + d->fragmentFunction->vk->name : d->vertexFunction->vk->name);
	for (int f = 0; f < 2; ++f)
	{
		const auto &shader = f ? v.fragment : v.vertex;
		if (!shader)
			continue;
		for (const ShaderBinding &b : shader->entry.bindings)
		{
			Slot s;
			s.b = b;
			s.fragment = f == 1;
			if (b.kind == ShaderBinding::FixedSampler)
			{
				MTLSamplerDescriptor how;
				how.minFilter = how.magFilter = b.linear ? MTLSamplerMinMagFilterLinear : MTLSamplerMinMagFilterNearest;
				how.mipFilter = b.mipLinear ? MTLSamplerMipFilterLinear : MTLSamplerMipFilterNotMipmapped;
				how.sAddressMode = how.tAddressMode = how.rAddressMode = b.repeat ? MTLSamplerAddressModeRepeat : MTLSamplerAddressModeClampToEdge;
				s.fixed = g->sampler(how, b.compareLessEqual);
			}
			if (b.kind == ShaderBinding::Texture)
				(f ? v.fragmentTextures : v.vertexTextures) |= 1u << b.slot;
			v.slots.push_back(s);
		}
	}
	if (v.made->vertexDescriptor)
		for (const MTLVertexAttributeDescriptor &a : v.made->vertexDescriptor->attributes)
			if (a.format != MTLVertexFormatInvalid)
				v.vertexBuffers |= 1u << a.bufferIndex;
	if (!layoutFor(*g, v))
		return fail("no layout");
	// The one that will most likely be needed is made at once.
	VariantKey key;
	key.samples = static_cast<uint32_t>(d->rasterSampleCount);
	for (size_t i = 0; i < 4u; ++i)
		key.color[i] = formatInfo(d->colorAttachments[i].pixelFormat).vk;
	key.depth = formatInfo(d->depthAttachmentPixelFormat).vk;
	key.stencil = d->stencilAttachmentPixelFormat == MTLPixelFormatDepth32Float_Stencil8 ? VK_FORMAT_D32_SFLOAT_S8_UINT : VK_FORMAT_UNDEFINED;
	if (!v.get(key))
		return fail("the graphics driver refused it");
	return p;
}

// ---------------------------------------------------------------------------
// Command buffers
// ---------------------------------------------------------------------------

MTLCommandBuffer::MTLCommandBuffer() = default;
MTLCommandBuffer::~MTLCommandBuffer()
{
	if (vk && vk->c && !committed && Gpu::get())
	{
		vkEndCommandBuffer(vk->cb);
		Gpu::get()->release(vk->c);
	}
}

id<MTLCommandQueue> MTLDevice::newCommandQueue()
{
	return Gpu::start(which) ? id<MTLCommandQueue>(new MTLCommandQueue) : id<MTLCommandQueue>();
}

id<MTLCommandBuffer> MTLCommandQueue::commandBuffer()
{
	Gpu *g = Gpu::get();
	Context *c = g ? g->context() : nullptr;
	if (!c)
		return nil;
	id<MTLCommandBuffer> cb = new MTLCommandBuffer;
	cb->vk = std::make_unique<VkPartsOfCommandBuffer>();
	cb->vk->c = c;
	cb->vk->cb = c->cb;
	cb->vk->record.number = c->number;
	cb->vk->record.begun = nowMs();
	return cb;
}

void MTLCommandBuffer::presentDrawable(const id<CAMetalDrawable> &d) { shown = d; }

void MTLCommandBuffer::commit()
{
	Gpu *g = Gpu::get();
	if (!vk || committed || !g)
		return;
	committed = true;
	if (shown && shown->texture->vk->blank)
	{
		// Shown without anything drawn into it: it still has to be in the layout for showing.
		VkImageOfTexture &t = *shown->texture->vk;
		vk->barrier(t.image, t.aspect, 0u, 1u, VK_IMAGE_LAYOUT_UNDEFINED, t.rest, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0u, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0u);
		t.blank = false;
	}
	const bool onScreen = static_cast<bool>(shown); // (let go by the waiting thread once the work is done)
	g->submit(vk->c, this);
	if (onScreen)
		g->savePipelines(false);
}

void MTLCommandBuffer::waitUntilCompleted()
{
	if (!committed)
		return;
	std::unique_lock<std::mutex> lock(mutex);
	finished.wait(lock, [&]() { return done; });
}

void VkPartsOfCommandBuffer::passBegins(const char *name, uint32_t width, uint32_t height, VkImage target)
{
	RecordedPass p;
	p.name = name;
	p.width = width;
	p.height = height;
	p.target = reinterpret_cast<uint64_t>(target);
	record.passes.push_back(p);
	if (c->times && Gpu::get()->closer && record.passes.size() <= Context::kSteps)
		vkCmdWriteTimestamp(cb, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, c->times, static_cast<uint32_t>(record.passes.size()) * 2u);
	if (vkCmdSetCheckpointNV)
		vkCmdSetCheckpointNV(cb, s_recorder.mark({ name, record.number, static_cast<uint32_t>(record.passes.size()) }));
}
void VkPartsOfCommandBuffer::passEnds()
{
	if (c->times && Gpu::get()->closer && !record.passes.empty() && record.passes.size() <= Context::kSteps)
		vkCmdWriteTimestamp(cb, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, c->times, static_cast<uint32_t>(record.passes.size()) * 2u + 1u);
	if (vkCmdSetCheckpointNV && !record.passes.empty())
		vkCmdSetCheckpointNV(cb, s_recorder.mark({ record.passes.back().name, record.number, static_cast<uint32_t>(record.passes.size()), 0u, true }));
}
void VkPartsOfCommandBuffer::draws()
{
	if (record.passes.empty())
		return;
	const uint32_t n = ++record.passes.back().draws;
	if (vkCmdSetCheckpointNV && Gpu::get()->closer)
		vkCmdSetCheckpointNV(cb, s_recorder.mark({ record.passes.back().name, record.number, static_cast<uint32_t>(record.passes.size()), n }));
}

uint8_t *VkPartsOfCommandBuffer::numbers(NSUInteger bytes, VkBuffer &buffer, NSUInteger &offset, VkDeviceAddress *address)
{
	constexpr NSUInteger kPage = 1u << 20;
	const NSUInteger need = (bytes + 255u) & ~NSUInteger(255u);
	while (c->page < c->pages.size() && c->used + need > c->pages[c->page]->length)
	{
		++c->page;
		c->used = 0u;
	}
	if (c->page >= c->pages.size())
	{
		id<MTLDevice> d = new MTLDevice;
		id<MTLBuffer> b = d->newBufferWithLength_options((std::max)(kPage, need), MTLResourceStorageModeShared);
		if (!b)
			return nullptr;
		c->pages.push_back(b);
		c->page = c->pages.size() - 1u;
		c->used = 0u;
	}
	const id<MTLBuffer> &page = c->pages[c->page];
	buffer = page->vk->buffer;
	offset = c->used;
	if (address)
		*address = page->vk->address + offset;
	c->used += need;
	return static_cast<uint8_t *>(page->contents) + offset;
}

void VkPartsOfCommandBuffer::barrier(VkImage image, VkImageAspectFlags aspect, uint32_t level, uint32_t levels, VkImageLayout from, VkImageLayout to, VkPipelineStageFlags a,
	VkAccessFlags aa, VkPipelineStageFlags b, VkAccessFlags ba) const
{
	const VkImageMemoryBarrier m = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER, nullptr, aa, ba, from, to, VK_QUEUE_FAMILY_IGNORED, VK_QUEUE_FAMILY_IGNORED, image,
		{ aspect, level, levels, 0u, 1u } };
	vkCmdPipelineBarrier(cb, a, b, 0u, 0u, nullptr, 0u, nullptr, 1u, &m);
}

// ---------------------------------------------------------------------------
// Drawing
// ---------------------------------------------------------------------------

namespace
{
// Room for the things one drawing or sum reads, until its commands have run.
VkDescriptorSet newSet(Gpu &g, Context &c, VkDescriptorSetLayout layout)
{
	VkDescriptorSet set = VK_NULL_HANDLE;
	for (int attempt = 0; attempt < 2 && !set; ++attempt)
	{
		if (c.set >= c.sets.size())
		{
			std::vector<VkDescriptorPoolSize> sizes = { { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 4096u }, { VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 8192u }, { VK_DESCRIPTOR_TYPE_SAMPLER, 8192u } };
			if (g.card.rayTracing)
				sizes.push_back({ VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1024u });
			VkDescriptorPoolCreateInfo info = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO, nullptr, 0u, 1024u, static_cast<uint32_t>(sizes.size()), sizes.data() };
			VkDescriptorPool pool = VK_NULL_HANDLE;
			if (!ok(vkCreateDescriptorPool(g.device, &info, nullptr, &pool), "vkCreateDescriptorPool"))
				return VK_NULL_HANDLE;
			c.sets.push_back(pool);
		}
		const VkDescriptorSetAllocateInfo info = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, nullptr, c.sets[c.set], 1u, &layout };
		if (vkAllocateDescriptorSets(g.device, &info, &set) != VK_SUCCESS)
		{
			set = VK_NULL_HANDLE;
			++c.set;
		}
	}
	return set;
}
} // namespace

struct MTLRenderCommandEncoder::State
{
	struct Place { VkBuffer buffer = VK_NULL_HANDLE; NSUInteger offset = 0u, size = 0u; };
	struct Side
	{
		std::array<Place, 8> buffers = {};
		// GeneralsX @bugfix Jarrod Strachan 27/12/2026 Held, as Metal does it: the game may let go of a texture while a pass is
		// drawn, and what was left here then pointed at freed memory, out of which the driver was given an image to read.
		std::array<id<MTLTexture>, 30> textures;
		std::array<VkSampler, 8> samplers = {};
		uint32_t dirtyBuffers = ~0u, dirtyTextures = ~0u, dirtySamplers = ~0u;
	};
	id<MTLCommandBuffer> owner;
	VkCommandBuffer cb = VK_NULL_HANDLE;
	id<MTLRenderPassDescriptor> pass;
	VkRect2D area = {};
	VariantKey key;
	Side side[2];
	VkAccelerationStructureKHR scene = VK_NULL_HANDLE;
	id<MTLRenderPipelineState> pipeline;
	id<MTLDepthStencilState> depth;
	VkPipeline bound = VK_NULL_HANDLE;
	VkPipelineLayout layout = VK_NULL_HANDLE;
	VkPrimitiveTopology topology = VK_PRIMITIVE_TOPOLOGY_MAX_ENUM;
	uint32_t vertexDirty = ~0u;
	std::array<uint32_t, 2> missing = { ~0u, ~0u };
	VkBuffer indexBuffer = VK_NULL_HANDLE;
	NSUInteger indexOffset = 0u;
	MTLIndexType indexType = MTLIndexTypeUInt16;
	bool open = true;
	// (textures of the window and views are looked at through these)
	bool prepare(MTLPrimitiveType type);
	void setBuffer(int s, VkBuffer b, NSUInteger offset, NSUInteger size, NSUInteger index);
	void setTexture(int s, const id<MTLTexture> &t, NSUInteger index);
};

MTLRenderCommandEncoder::MTLRenderCommandEncoder() = default;
MTLRenderCommandEncoder::~MTLRenderCommandEncoder()
{
	if (s && s->open)
		endEncoding();
}

namespace
{
VkAttachmentLoadOp loadOp(MTLLoadAction a) { return a == MTLLoadActionLoad ? VK_ATTACHMENT_LOAD_OP_LOAD : (a == MTLLoadActionClear ? VK_ATTACHMENT_LOAD_OP_CLEAR : VK_ATTACHMENT_LOAD_OP_DONT_CARE); }
constexpr VkPipelineStageFlags kDepthStages = VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;

void colorBegins(const VkPartsOfCommandBuffer &v, const id<MTLTexture> &t, NSUInteger level)
{
	VkImageOfTexture &i = *t->vk;
	v.barrier(i.image, i.aspect, static_cast<uint32_t>(level), 1u, i.blank ? VK_IMAGE_LAYOUT_UNDEFINED : i.rest, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
		i.ours ? (kShaders | VK_PIPELINE_STAGE_TRANSFER_BIT | VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT) : VkPipelineStageFlags(VK_PIPELINE_STAGE_ALL_COMMANDS_BIT),
		VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
		VK_ACCESS_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT);
	i.blank = false;
}
void colorEnds(const VkPartsOfCommandBuffer &v, const id<MTLTexture> &t, NSUInteger level)
{
	const VkImageOfTexture &i = *t->vk;
	v.barrier(i.image, i.aspect, static_cast<uint32_t>(level), 1u, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, i.rest, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
		VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, i.ours ? (kShaders | VK_PIPELINE_STAGE_TRANSFER_BIT) : VkPipelineStageFlags(VK_PIPELINE_STAGE_ALL_COMMANDS_BIT),
		i.ours ? (VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_TRANSFER_READ_BIT) : 0u);
}
} // namespace

id<MTLRenderCommandEncoder> MTLCommandBuffer::renderCommandEncoderWithDescriptor(const id<MTLRenderPassDescriptor> &d)
{
	if (!vk || !d)
		return nil;
	id<MTLRenderCommandEncoder> e = new MTLRenderCommandEncoder;
	e->s = std::make_unique<MTLRenderCommandEncoder::State>();
	MTLRenderCommandEncoder::State &s = *e->s;
	s.owner = this;
	s.cb = vk->cb;
	// (kept as it is now: the caller may use the descriptor again)
	s.pass = MTLRenderPassDescriptor::renderPassDescriptor();
	s.pass->colorAttachments = d->colorAttachments;
	s.pass->depthAttachment = d->depthAttachment;
	s.pass->stencilAttachment = d->stencilAttachment;
	s.pass->sampleBufferAttachments = d->sampleBufferAttachments;
	s.key.color.fill(VK_FORMAT_UNDEFINED);

	std::array<VkRenderingAttachmentInfo, 4> colors = {};
	VkRenderingAttachmentInfo depth = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }, stencil = depth;
	VkRenderingInfo info = { VK_STRUCTURE_TYPE_RENDERING_INFO };
	uint32_t w = ~0u, h = ~0u;
	const auto fit = [&](const id<MTLTexture> &t, NSUInteger level)
	{
		w = (std::min)(w, (std::max)(1u, static_cast<uint32_t>(t->width >> level)));
		h = (std::min)(h, (std::max)(1u, static_cast<uint32_t>(t->height >> level)));
		s.key.samples = static_cast<uint32_t>(t->sampleCount);
	};
	for (uint32_t i = 0u; i < 4u; ++i)
	{
		const MTLRenderPassColorAttachmentDescriptor &c = d->colorAttachments[i];
		colors[i] = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO };
		if (!c.texture || !c.texture->vk || c.level >= c.texture->vk->draw.size())
			continue;
		colorBegins(*vk, c.texture, c.level);
		colors[i].imageView = c.texture->vk->draw[c.level];
		colors[i].imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
		colors[i].loadOp = loadOp(c.loadAction);
		colors[i].storeOp = (c.storeAction == MTLStoreActionDontCare || c.storeAction == MTLStoreActionMultisampleResolve) ? VK_ATTACHMENT_STORE_OP_DONT_CARE : VK_ATTACHMENT_STORE_OP_STORE;
		colors[i].clearValue.color = { { static_cast<float>(c.clearColor.red), static_cast<float>(c.clearColor.green), static_cast<float>(c.clearColor.blue),
			static_cast<float>(c.clearColor.alpha) } };
		if (c.resolveTexture && (c.storeAction == MTLStoreActionMultisampleResolve || c.storeAction == MTLStoreActionStoreAndMultisampleResolve))
		{
			colorBegins(*vk, c.resolveTexture, 0u);
			colors[i].resolveMode = VK_RESOLVE_MODE_AVERAGE_BIT;
			colors[i].resolveImageView = c.resolveTexture->vk->draw[0];
			colors[i].resolveImageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
		}
		fit(c.texture, c.level);
		s.key.color[i] = c.texture->vk->format;
		info.colorAttachmentCount = i + 1u;
	}
	const MTLRenderPassDepthAttachmentDescriptor &z = d->depthAttachment;
	if (z.texture && z.texture->vk && z.level < z.texture->vk->draw.size())
	{
		const VkImageOfTexture &i = *z.texture->vk;
		vk->barrier(i.image, i.aspect, static_cast<uint32_t>(z.level), 1u, i.rest, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
			kShaders | VK_PIPELINE_STAGE_TRANSFER_BIT | kDepthStages, VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_TRANSFER_WRITE_BIT, kDepthStages,
			VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT);
		depth.imageView = i.draw[z.level];
		depth.imageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
		depth.loadOp = loadOp(z.loadAction);
		depth.storeOp = z.storeAction == MTLStoreActionDontCare ? VK_ATTACHMENT_STORE_OP_DONT_CARE : VK_ATTACHMENT_STORE_OP_STORE;
		depth.clearValue.depthStencil = { static_cast<float>(z.clearDepth), d->stencilAttachment.clearStencil };
		info.pDepthAttachment = &depth;
		s.key.depth = i.format;
		if (i.aspect & VK_IMAGE_ASPECT_STENCIL_BIT)
		{
			stencil = depth;
			stencil.loadOp = d->stencilAttachment.texture ? loadOp(d->stencilAttachment.loadAction) : VK_ATTACHMENT_LOAD_OP_LOAD;
			stencil.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
			info.pStencilAttachment = &stencil;
			s.key.stencil = i.format;
		}
		fit(z.texture, z.level);
	}
	if (w == ~0u)
	{
		s.open = false;
		return nil;
	}
	s.area = { { 0, 0 }, { w, h } };
	const MTLRenderPassSampleBufferAttachmentDescriptor &time = d->sampleBufferAttachments[0];
	if (time.sampleBuffer && time.startOfVertexSampleIndex != MTLCounterDontSample)
		vkCmdWriteTimestamp(s.cb, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, reinterpret_cast<VkQueryPool>(time.sampleBuffer->vk), static_cast<uint32_t>(time.startOfVertexSampleIndex));
	{
		const id<MTLTexture> &into = d->colorAttachments[0].texture ? d->colorAttachments[0].texture : z.texture;
		vk->passBegins(d->label ? d->label : "drawing", w, h, into && into->vk ? into->vk->image : VkImage(VK_NULL_HANDLE));
	}
	info.renderArea = s.area;
	info.layerCount = 1u;
	info.pColorAttachments = colors.data();
	vkCmdBeginRendering(s.cb, &info);
	// Metal's defaults
	e->setViewport({ 0.0, 0.0, static_cast<double>(w), static_cast<double>(h), 0.0, 1.0 });
	vkCmdSetScissor(s.cb, 0u, 1u, &s.area);
	vkCmdSetCullMode(s.cb, VK_CULL_MODE_NONE);
	vkCmdSetFrontFace(s.cb, VK_FRONT_FACE_CLOCKWISE);
	vkCmdSetDepthBias(s.cb, 0.0f, 0.0f, 0.0f);
	vkCmdSetStencilReference(s.cb, VK_STENCIL_FACE_FRONT_AND_BACK, 0u);
	e->setDepthStencilState(nil);
	return e;
}

void MTLRenderCommandEncoder::endEncoding()
{
	if (!s || !s->open)
		return;
	s->open = false;
	vkCmdEndRendering(s->cb);
	s->owner->vk->passEnds();
	const MTLRenderPassSampleBufferAttachmentDescriptor &time = s->pass->sampleBufferAttachments[0];
	if (time.sampleBuffer && time.endOfFragmentSampleIndex != MTLCounterDontSample)
		vkCmdWriteTimestamp(s->cb, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, reinterpret_cast<VkQueryPool>(time.sampleBuffer->vk), static_cast<uint32_t>(time.endOfFragmentSampleIndex));
	const VkPartsOfCommandBuffer &v = *s->owner->vk;
	for (const MTLRenderPassColorAttachmentDescriptor &c : s->pass->colorAttachments)
	{
		if (!c.texture || !c.texture->vk || c.level >= c.texture->vk->draw.size())
			continue;
		colorEnds(v, c.texture, c.level);
		if (c.resolveTexture && (c.storeAction == MTLStoreActionMultisampleResolve || c.storeAction == MTLStoreActionStoreAndMultisampleResolve))
			colorEnds(v, c.resolveTexture, 0u);
	}
	const MTLRenderPassDepthAttachmentDescriptor &z = s->pass->depthAttachment;
	if (z.texture && z.texture->vk && z.level < z.texture->vk->draw.size())
		v.barrier(z.texture->vk->image, z.texture->vk->aspect, static_cast<uint32_t>(z.level), 1u, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL, z.texture->vk->rest,
			kDepthStages, VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, kShaders | VK_PIPELINE_STAGE_TRANSFER_BIT, VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_TRANSFER_READ_BIT);
	s->pass = nil;
	s->pipeline = nil;
	for (State::Side &x : s->side)
		x.textures.fill(nil);
	s->owner = nil;
}

void MTLRenderCommandEncoder::setRenderPipelineState(const id<MTLRenderPipelineState> &p) { if (s) s->pipeline = p; }

void MTLRenderCommandEncoder::setDepthStencilState(const id<MTLDepthStencilState> &d)
{
	if (!s || !s->open || (s->depth && s->depth == d))
		return;
	s->depth = d;
	static const id<MTLDepthStencilDescriptor> plain = MTLDepthStencilDescriptor::new_();
	const MTLDepthStencilDescriptor &m = *(d ? d->made : plain).get();
	vkCmdSetDepthTestEnable(s->cb, m.depthCompareFunction != MTLCompareFunctionAlways || m.depthWriteEnabled);
	vkCmdSetDepthWriteEnable(s->cb, m.depthWriteEnabled);
	vkCmdSetDepthCompareOp(s->cb, static_cast<VkCompareOp>(m.depthCompareFunction));
	vkCmdSetStencilTestEnable(s->cb, static_cast<bool>(m.frontFaceStencil) || static_cast<bool>(m.backFaceStencil));
	static const VkStencilOp ops[] = { VK_STENCIL_OP_KEEP, VK_STENCIL_OP_ZERO, VK_STENCIL_OP_REPLACE, VK_STENCIL_OP_INCREMENT_AND_CLAMP, VK_STENCIL_OP_DECREMENT_AND_CLAMP,
		VK_STENCIL_OP_INVERT, VK_STENCIL_OP_INCREMENT_AND_WRAP, VK_STENCIL_OP_DECREMENT_AND_WRAP };
	static const id<MTLStencilDescriptor> none = MTLStencilDescriptor::alloc_();
	for (int face = 0; face < 2; ++face)
	{
		const id<MTLStencilDescriptor> &given = face ? m.backFaceStencil : m.frontFaceStencil;
		const MTLStencilDescriptor &t = *(given ? given : none).get();
		const VkStencilFaceFlags at = face ? VK_STENCIL_FACE_BACK_BIT : VK_STENCIL_FACE_FRONT_BIT;
		vkCmdSetStencilOp(s->cb, at, ops[t.stencilFailureOperation], ops[t.depthStencilPassOperation], ops[t.depthFailureOperation], static_cast<VkCompareOp>(t.stencilCompareFunction));
		vkCmdSetStencilCompareMask(s->cb, at, t.readMask);
		vkCmdSetStencilWriteMask(s->cb, at, t.writeMask);
	}
}

void MTLRenderCommandEncoder::setCullMode(MTLCullMode m)
{
	if (s && s->open)
		vkCmdSetCullMode(s->cb, m == MTLCullModeNone ? VK_CULL_MODE_NONE : (m == MTLCullModeFront ? VK_CULL_MODE_FRONT_BIT : VK_CULL_MODE_BACK_BIT));
}
void MTLRenderCommandEncoder::setFrontFacingWinding(MTLWinding w)
{
	if (s && s->open)
		vkCmdSetFrontFace(s->cb, w == MTLWindingClockwise ? VK_FRONT_FACE_CLOCKWISE : VK_FRONT_FACE_COUNTER_CLOCKWISE);
}
void MTLRenderCommandEncoder::setTriangleFillMode(MTLTriangleFillMode m) { if (s) s->key.lines = m == MTLTriangleFillModeLines; }
void MTLRenderCommandEncoder::setDepthClipMode(MTLDepthClipMode m) { if (s) s->key.clamp = m == MTLDepthClipModeClamp; }
void MTLRenderCommandEncoder::setDepthBias_slopeScale_clamp(float bias, float slope, float clamp) { if (s && s->open) vkCmdSetDepthBias(s->cb, bias, clamp, slope); }
void MTLRenderCommandEncoder::setStencilReferenceValue(uint32_t v) { if (s && s->open) vkCmdSetStencilReference(s->cb, VK_STENCIL_FACE_FRONT_AND_BACK, v); }

void MTLRenderCommandEncoder::setViewport(const MTLViewport &v)
{
	if (!s || !s->open)
		return;
	// Upside down: up is up in Metal, down in Vulkan.
	const VkViewport p = { static_cast<float>(v.originX), static_cast<float>(v.originY + v.height), static_cast<float>(v.width), static_cast<float>(-v.height),
		static_cast<float>(v.znear), static_cast<float>(v.zfar) };
	vkCmdSetViewport(s->cb, 0u, 1u, &p);
}

void MTLRenderCommandEncoder::setScissorRect(const MTLScissorRect &r)
{
	if (!s || !s->open)
		return;
	const NSUInteger w = s->area.extent.width, h = s->area.extent.height;
	const NSUInteger x0 = (std::min)(r.x, w), y0 = (std::min)(r.y, h), x1 = (std::min)(r.x + r.width, w), y1 = (std::min)(r.y + r.height, h);
	const VkRect2D q = { { static_cast<int32_t>(x0), static_cast<int32_t>(y0) }, { static_cast<uint32_t>(x1 - x0), static_cast<uint32_t>(y1 - y0) } };
	vkCmdSetScissor(s->cb, 0u, 1u, &q);
}

void MTLRenderCommandEncoder::State::setBuffer(int which, VkBuffer b, NSUInteger offset, NSUInteger size, NSUInteger index)
{
	if (index >= side[which].buffers.size())
		return;
	Place &p = side[which].buffers[index];
	if (p.buffer == b && p.offset == offset && p.size == size)
		return;
	p = { b, offset, size };
	side[which].dirtyBuffers |= 1u << index;
	if (which == 0)
		vertexDirty |= 1u << index;
}
void MTLRenderCommandEncoder::State::setTexture(int which, const id<MTLTexture> &t, NSUInteger index)
{
	if (index >= side[which].textures.size())
		return;
	if (side[which].textures[index] == t)
		return;
	side[which].textures[index] = t;
	side[which].dirtyTextures |= 1u << index;
}

void MTLRenderCommandEncoder::setVertexBuffer_offset_atIndex(const id<MTLBuffer> &b, NSUInteger offset, NSUInteger index)
{
	if (s) s->setBuffer(0, b ? b->vk->buffer : VK_NULL_HANDLE, offset, b ? b->length : 0u, index);
}
void MTLRenderCommandEncoder::setFragmentBuffer_offset_atIndex(const id<MTLBuffer> &b, NSUInteger offset, NSUInteger index)
{
	if (s) s->setBuffer(1, b ? b->vk->buffer : VK_NULL_HANDLE, offset, b ? b->length : 0u, index);
}
void MTLRenderCommandEncoder::setVertexBytes_length_atIndex(const void *bytes, NSUInteger length, NSUInteger index)
{
	VkBuffer b = VK_NULL_HANDLE;
	NSUInteger offset = 0u;
	uint8_t *to = (s && s->open) ? s->owner->vk->numbers(length, b, offset) : nullptr;
	if (!to)
		return;
	std::memcpy(to, bytes, length);
	s->setBuffer(0, b, offset, offset + length, index);
}
void MTLRenderCommandEncoder::setFragmentBytes_length_atIndex(const void *bytes, NSUInteger length, NSUInteger index)
{
	VkBuffer b = VK_NULL_HANDLE;
	NSUInteger offset = 0u;
	uint8_t *to = (s && s->open) ? s->owner->vk->numbers(length, b, offset) : nullptr;
	if (!to)
		return;
	std::memcpy(to, bytes, length);
	s->setBuffer(1, b, offset, offset + length, index);
}
void MTLRenderCommandEncoder::setVertexTexture_atIndex(const id<MTLTexture> &t, NSUInteger index) { if (s) s->setTexture(0, t, index); }
void MTLRenderCommandEncoder::setFragmentTexture_atIndex(const id<MTLTexture> &t, NSUInteger index) { if (s) s->setTexture(1, t, index); }
void MTLRenderCommandEncoder::setVertexSamplerState_atIndex(const id<MTLSamplerState> &p, NSUInteger index)
{
	if (s && index < 8u)
	{
		s->side[0].samplers[index] = reinterpret_cast<VkSampler>(p->vk);
		s->side[0].dirtySamplers |= 1u << index;
	}
}
void MTLRenderCommandEncoder::setFragmentSamplerState_atIndex(const id<MTLSamplerState> &p, NSUInteger index)
{
	if (s && index < 8u)
	{
		s->side[1].samplers[index] = reinterpret_cast<VkSampler>(p->vk);
		s->side[1].dirtySamplers |= 1u << index;
	}
}
void MTLRenderCommandEncoder::setFragmentAccelerationStructure_atBufferIndex(const id<MTLAccelerationStructure> &a, NSUInteger index)
{
	if (!s)
		return;
	s->scene = reinterpret_cast<VkAccelerationStructureKHR>(a->vk);
	s->side[1].dirtyBuffers |= 1u << index;
}

bool MTLRenderCommandEncoder::State::prepare(MTLPrimitiveType type)
{
	if (!open || !pipeline)
		return false;
	Gpu &g = *Gpu::get();
	VkPartsOfPipeline &p = *pipeline->vk;
	key.kind = type == MTLPrimitiveTypePoint ? 0u : ((type == MTLPrimitiveTypeLine || type == MTLPrimitiveTypeLineStrip) ? 1u : 2u);
	const VkPipeline want = p.get(key);
	if (!want)
		return false;
	if (want != bound)
	{
		vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, want);
		bound = want;
		if (!owner->vk->record.passes.empty())
			owner->vk->record.passes.back().shader(p.called);
	}
	static const VkPrimitiveTopology kinds[] = { VK_PRIMITIVE_TOPOLOGY_POINT_LIST, VK_PRIMITIVE_TOPOLOGY_LINE_LIST, VK_PRIMITIVE_TOPOLOGY_LINE_STRIP,
		VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP };
	if (topology != kinds[type])
	{
		topology = kinds[type];
		vkCmdSetPrimitiveTopology(cb, topology);
	}
	if (const uint32_t fetch = p.vertexBuffers & vertexDirty)
	{
		for (uint32_t i = 0u; i < 8u; ++i)
		{
			if (!(fetch & (1u << i)))
				continue;
			const Place &b = side[0].buffers[i];
			const VkBuffer buffer = b.buffer ? b.buffer : g.noneBuffer->vk->buffer;
			const VkDeviceSize offset = b.buffer ? b.offset : 0u;
			vkCmdBindVertexBuffers(cb, i, 1u, &buffer, &offset);
		}
		vertexDirty &= ~fetch;
	}

	const bool moved = layout != p.layout;
	layout = p.layout;
	const std::array<uint32_t, 2> now = { [&]() { uint32_t m = 0u; for (uint32_t i = 0u; i < 30u; ++i) if ((p.vertexTextures & (1u << i)) && !side[0].textures[i]) m |= 1u << i; return m; }(),
		[&]() { uint32_t m = 0u; for (uint32_t i = 0u; i < 30u; ++i) if ((p.fragmentTextures & (1u << i)) && !side[1].textures[i]) m |= 1u << i; return m; }() };
	if (moved || now != missing)
	{
		missing = now;
		vkCmdPushConstants(cb, layout, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0u, 8u, now.data());
	}

	bool any = moved;
	for (size_t i = 0; !any && i < p.slots.size(); ++i)
	{
		const Slot &q = p.slots[i];
		const Side &x = side[q.fragment ? 1 : 0];
		const uint32_t bit = 1u << q.b.slot;
		any = q.b.kind == ShaderBinding::Texture ? (x.dirtyTextures & bit) != 0u : (q.b.kind == ShaderBinding::Sampler ? (x.dirtySamplers & bit) != 0u :
			(q.b.kind != ShaderBinding::FixedSampler && (x.dirtyBuffers & bit) != 0u));
	}
	if (!any)
		return true;
	const bool all = moved || !g.pushes;
	std::array<VkWriteDescriptorSet, 40> writes;
	std::array<VkDescriptorBufferInfo, 40> buffers;
	std::array<VkDescriptorImageInfo, 40> images;
	VkWriteDescriptorSetAccelerationStructureKHR accel = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET_ACCELERATION_STRUCTURE_KHR, nullptr, 1u, &scene };
	uint32_t n = 0u;
	for (const Slot &q : p.slots)
	{
		Side &x = side[q.fragment ? 1 : 0];
		const uint32_t bit = 1u << q.b.slot;
		VkWriteDescriptorSet &w = writes[n];
		w = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, VK_NULL_HANDLE, q.b.binding, 0u, 1u, descriptorType(q.b.kind), nullptr, nullptr, nullptr };
		switch (q.b.kind)
		{
		case ShaderBinding::FixedSampler:
			// GeneralsX @bugfix Jarrod Strachan 29/12/2026 A sampler written into a shader must be pushed like the rest, although
			// its layout holds it already. NVIDIA's cards were left to use whatever that place held before. (A set from a pool
			// has it from the start, and must not be given it.)
			if (!g.pushes || !moved)
				continue;
			images[n] = { q.fixed, VK_NULL_HANDLE, VK_IMAGE_LAYOUT_UNDEFINED };
			w.pImageInfo = &images[n];
			break;
		case ShaderBinding::Texture:
		{
			if (!all && !(x.dirtyTextures & bit))
				continue;
			x.dirtyTextures &= ~bit;
			const id<MTLTexture> &given = x.textures[q.b.slot];
			const VkImageOfTexture *t = given ? given->vk.get() : nullptr;
			if (!t || !t->read)
				t = (q.b.volume ? g.none3D : (q.b.integer ? g.noneUint : g.none2D))->vk.get();
			images[n] = { VK_NULL_HANDLE, t->read, t->rest };
			w.pImageInfo = &images[n];
			break;
		}
		case ShaderBinding::Sampler:
		{
			if (!all && !(x.dirtySamplers & bit))
				continue;
			x.dirtySamplers &= ~bit;
			const VkSampler given = x.samplers[q.b.slot];
			images[n] = { given ? given : reinterpret_cast<VkSampler>(g.noneSampler->vk), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_UNDEFINED };
			w.pImageInfo = &images[n];
			break;
		}
		case ShaderBinding::AccelerationStructure:
			if (!all && !(x.dirtyBuffers & bit))
				continue;
			x.dirtyBuffers &= ~bit;
			if (!scene)
				return false;
			w.pNext = &accel;
			break;
		default:
		{
			if (!all && !(x.dirtyBuffers & bit))
				continue;
			x.dirtyBuffers &= ~bit;
			const Place &b = x.buffers[q.b.slot];
			if (b.buffer && b.offset % g.offsetStep != 0u)
			{
				static std::atomic<int> said{ 0 };
				if (said.fetch_add(1) < 10)
					std::fprintf(stderr, "[Vulkan] buffer %u is read from %llu, which is not a multiple of %llu\n", q.b.slot, static_cast<unsigned long long>(b.offset),
						static_cast<unsigned long long>(g.offsetStep));
			}
			if (b.buffer && b.offset < b.size)
				buffers[n] = { b.buffer, b.offset, (std::min)(static_cast<VkDeviceSize>((b.size - b.offset + 3u) & ~NSUInteger(3u)), static_cast<VkDeviceSize>(g.card.properties.limits.maxStorageBufferRange)) };
			else
				buffers[n] = { g.noneBuffer->vk->buffer, 0u, VK_WHOLE_SIZE };
			w.pBufferInfo = &buffers[n];
			break;
		}
		}
		if (++n == writes.size())
			break;
	}
	if (g.pushes)
	{
		if (n != 0u)
			vkCmdPushDescriptorSetKHR(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, layout, 0u, n, writes.data());
		return true;
	}
	const VkDescriptorSet set = newSet(g, *owner->vk->c, p.setLayout);
	if (!set)
		return false;
	for (uint32_t i = 0u; i < n; ++i)
		writes[i].dstSet = set;
	vkUpdateDescriptorSets(g.device, n, writes.data(), 0u, nullptr);
	vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, layout, 0u, 1u, &set, 0u, nullptr);
	return true;
}

void MTLRenderCommandEncoder::drawPrimitives_vertexStart_vertexCount(MTLPrimitiveType type, NSUInteger start, NSUInteger count)
{
	drawPrimitives_vertexStart_vertexCount_instanceCount(type, start, count, 1u);
}
void MTLRenderCommandEncoder::drawPrimitives_vertexStart_vertexCount_instanceCount(MTLPrimitiveType type, NSUInteger start, NSUInteger count, NSUInteger instances)
{
	if (!s || !s->prepare(type))
		return;
	s->owner->vk->draws();
	vkCmdDraw(s->cb, static_cast<uint32_t>(count), static_cast<uint32_t>(instances), static_cast<uint32_t>(start), 0u);
}
void MTLRenderCommandEncoder::drawIndexedPrimitives_indexCount_indexType_indexBuffer_indexBufferOffset(MTLPrimitiveType type, NSUInteger count, MTLIndexType index,
	const id<MTLBuffer> &b, NSUInteger offset)
{
	drawIndexedPrimitives_indexCount_indexType_indexBuffer_indexBufferOffset_instanceCount_baseVertex_baseInstance(type, count, index, b, offset, 1u, 0, 0u);
}
void MTLRenderCommandEncoder::drawIndexedPrimitives_indexCount_indexType_indexBuffer_indexBufferOffset_instanceCount_baseVertex_baseInstance(MTLPrimitiveType type,
	NSUInteger count, MTLIndexType index, const id<MTLBuffer> &b, NSUInteger offset, NSUInteger instances, NSInteger baseVertex, NSUInteger baseInstance)
{
	if (!s || !b || !s->prepare(type))
		return;
	// One binding for the whole buffer, where the offset allows it.
	const NSUInteger size = index == MTLIndexTypeUInt32 ? 4u : 2u;
	uint32_t first = 0u;
	if (offset % size == 0u)
	{
		first = static_cast<uint32_t>(offset / size);
		offset = 0u;
	}
	if (s->indexBuffer != b->vk->buffer || s->indexOffset != offset || s->indexType != index)
	{
		s->indexBuffer = b->vk->buffer;
		s->indexOffset = offset;
		s->indexType = index;
		vkCmdBindIndexBuffer(s->cb, s->indexBuffer, offset, index == MTLIndexTypeUInt32 ? VK_INDEX_TYPE_UINT32 : VK_INDEX_TYPE_UINT16);
	}
	s->owner->vk->draws();
	vkCmdDrawIndexed(s->cb, static_cast<uint32_t>(count), static_cast<uint32_t>(instances), first, static_cast<int32_t>(baseVertex), static_cast<uint32_t>(baseInstance));
}

// ---------------------------------------------------------------------------
// Copies
// ---------------------------------------------------------------------------

namespace
{
constexpr VkPipelineStageFlags kEverything = VK_PIPELINE_STAGE_ALL_COMMANDS_BIT;
constexpr VkAccessFlags kAnything = VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT;

void toCopy(const VkPartsOfCommandBuffer &v, const id<MTLTexture> &t, NSUInteger level, NSUInteger levels, VkImageLayout to)
{
	VkImageOfTexture &i = *t->vk;
	v.barrier(i.image, i.aspect, static_cast<uint32_t>(level), static_cast<uint32_t>(levels), i.blank ? VK_IMAGE_LAYOUT_UNDEFINED : i.rest, to, kEverything, kAnything,
		VK_PIPELINE_STAGE_TRANSFER_BIT, VK_ACCESS_TRANSFER_READ_BIT | VK_ACCESS_TRANSFER_WRITE_BIT);
	i.blank = false;
}
void fromCopy(const VkPartsOfCommandBuffer &v, const id<MTLTexture> &t, NSUInteger level, NSUInteger levels, VkImageLayout from)
{
	const VkImageOfTexture &i = *t->vk;
	v.barrier(i.image, i.aspect, static_cast<uint32_t>(level), static_cast<uint32_t>(levels), from, i.rest, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_ACCESS_TRANSFER_WRITE_BIT, kEverything,
		kAnything);
}
void everythingWaits(VkCommandBuffer cb)
{
	const VkMemoryBarrier m = { VK_STRUCTURE_TYPE_MEMORY_BARRIER, nullptr, kAnything, kAnything };
	vkCmdPipelineBarrier(cb, kEverything, kEverything, 0u, 1u, &m, 0u, nullptr, 0u, nullptr);
}
VkOffset3D offsetOf(const MTLOrigin &o) { return { static_cast<int32_t>(o.x), static_cast<int32_t>(o.y), static_cast<int32_t>(o.z) }; }
VkExtent3D extentOf(const MTLSize &s) { return { static_cast<uint32_t>(s.width), static_cast<uint32_t>(s.height), static_cast<uint32_t>(s.depth) }; }
uint32_t rowLength(MTLPixelFormat f, NSUInteger rowBytes)
{
	const FormatInfo i = formatInfo(f);
	return i.bytes ? static_cast<uint32_t>(rowBytes / i.bytes * (i.block ? 4u : 1u)) : 0u;
}
VkImageAspectFlags copied(const id<MTLTexture> &t) { return isDepth(t->pixelFormat) ? VK_IMAGE_ASPECT_DEPTH_BIT : VK_IMAGE_ASPECT_COLOR_BIT; }
} // namespace

id<MTLBlitCommandEncoder> MTLCommandBuffer::blitCommandEncoder()
{
	if (!vk)
		return nil;
	id<MTLBlitCommandEncoder> e = new MTLBlitCommandEncoder;
	e->owner = this;
	e->open = true;
	everythingWaits(vk->cb);
	vk->passBegins("copying");
	return e;
}
MTLBlitCommandEncoder::~MTLBlitCommandEncoder()
{
	if (open)
		endEncoding();
}
void MTLBlitCommandEncoder::endEncoding()
{
	if (!open)
		return;
	open = false;
	owner->vk->passEnds();
	everythingWaits(owner->vk->cb);
	owner = nil;
}

void MTLBlitCommandEncoder::fillBuffer_range_value(const id<MTLBuffer> &b, NSRange range, uint8_t value)
{
	if (!open || !b)
		return;
	owner->vk->draws();
	vkCmdFillBuffer(owner->vk->cb, b->vk->buffer, range.location & ~NSUInteger(3u), (range.length + 3u) & ~NSUInteger(3u), value * 0x01010101u);
}

void MTLBlitCommandEncoder::copyFromBuffer_sourceOffset_toBuffer_destinationOffset_size(const id<MTLBuffer> &a, NSUInteger ao, const id<MTLBuffer> &b, NSUInteger bo, NSUInteger size)
{
	if (!open || !a || !b)
		return;
	const VkBufferCopy c = { ao, bo, size };
	owner->vk->draws();
	vkCmdCopyBuffer(owner->vk->cb, a->vk->buffer, b->vk->buffer, 1u, &c);
}

void MTLBlitCommandEncoder::copyFromBuffer_sourceOffset_sourceBytesPerRow_sourceBytesPerImage_sourceSize_toTexture_destinationSlice_destinationLevel_destinationOrigin(
	const id<MTLBuffer> &b, NSUInteger offset, NSUInteger rowBytes, NSUInteger, MTLSize size, const id<MTLTexture> &t, NSUInteger, NSUInteger level, MTLOrigin origin)
{
	if (!open || !b || !t || !t->vk)
		return;
	const VkBufferImageCopy c = { offset, rowLength(t->pixelFormat, rowBytes), 0u, { copied(t), static_cast<uint32_t>(level), 0u, 1u }, offsetOf(origin), extentOf(size) };
	toCopy(*owner->vk, t, level, 1u, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
	owner->vk->draws();
	vkCmdCopyBufferToImage(owner->vk->cb, b->vk->buffer, t->vk->image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u, &c);
	fromCopy(*owner->vk, t, level, 1u, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
}

void MTLBlitCommandEncoder::copyFromTexture_sourceSlice_sourceLevel_sourceOrigin_sourceSize_toBuffer_destinationOffset_destinationBytesPerRow_destinationBytesPerImage(
	const id<MTLTexture> &t, NSUInteger slice, NSUInteger level, MTLOrigin origin, MTLSize size, const id<MTLBuffer> &b, NSUInteger offset, NSUInteger rowBytes, NSUInteger imageBytes)
{
	copyFromTexture_sourceSlice_sourceLevel_sourceOrigin_sourceSize_toBuffer_destinationOffset_destinationBytesPerRow_destinationBytesPerImage_options(t, slice, level, origin,
		size, b, offset, rowBytes, imageBytes, MTLBlitOptionNone);
}
void MTLBlitCommandEncoder::copyFromTexture_sourceSlice_sourceLevel_sourceOrigin_sourceSize_toBuffer_destinationOffset_destinationBytesPerRow_destinationBytesPerImage_options(
	const id<MTLTexture> &t, NSUInteger, NSUInteger level, MTLOrigin origin, MTLSize size, const id<MTLBuffer> &b, NSUInteger offset, NSUInteger rowBytes, NSUInteger, MTLBlitOption)
{
	if (!open || !b || !t || !t->vk)
		return;
	const VkBufferImageCopy c = { offset, rowLength(t->pixelFormat, rowBytes), 0u, { copied(t), static_cast<uint32_t>(level), 0u, 1u }, offsetOf(origin), extentOf(size) };
	toCopy(*owner->vk, t, level, 1u, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
	owner->vk->draws();
	vkCmdCopyImageToBuffer(owner->vk->cb, t->vk->image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, b->vk->buffer, 1u, &c);
	fromCopy(*owner->vk, t, level, 1u, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
}

void MTLBlitCommandEncoder::copyFromTexture_sourceSlice_sourceLevel_sourceOrigin_sourceSize_toTexture_destinationSlice_destinationLevel_destinationOrigin(const id<MTLTexture> &a,
	NSUInteger, NSUInteger al, MTLOrigin ao, MTLSize size, const id<MTLTexture> &b, NSUInteger, NSUInteger bl, MTLOrigin bo)
{
	if (!open || !a || !b || !a->vk || !b->vk)
		return;
	VkImageCopy c = { { copied(a), static_cast<uint32_t>(al), 0u, 1u }, offsetOf(ao), { copied(b), static_cast<uint32_t>(bl), 0u, 1u }, offsetOf(bo), extentOf(size) };
	if (a->vk->aspect == b->vk->aspect)
		c.srcSubresource.aspectMask = c.dstSubresource.aspectMask = a->vk->aspect;
	toCopy(*owner->vk, a, al, 1u, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
	toCopy(*owner->vk, b, bl, 1u, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
	owner->vk->draws();
	vkCmdCopyImage(owner->vk->cb, a->vk->image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, b->vk->image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u, &c);
	fromCopy(*owner->vk, a, al, 1u, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
	fromCopy(*owner->vk, b, bl, 1u, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
}
void MTLBlitCommandEncoder::copyFromTexture_toTexture(const id<MTLTexture> &a, const id<MTLTexture> &b)
{
	copyFromTexture_sourceSlice_sourceLevel_sourceOrigin_sourceSize_toTexture_destinationSlice_destinationLevel_destinationOrigin(a, 0u, 0u, { 0u, 0u, 0u },
		{ (std::min)(a->width, b->width), (std::min)(a->height, b->height), 1u }, b, 0u, 0u, { 0u, 0u, 0u });
}

void MTLBlitCommandEncoder::generateMipmapsForTexture(const id<MTLTexture> &t)
{
	if (!open || !t || !t->vk || t->mipmapLevelCount < 2u)
		return;
	VkPartsOfCommandBuffer &v = *owner->vk;
	v.draws();
	toCopy(v, t, 0u, t->mipmapLevelCount, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
	int32_t w = static_cast<int32_t>(t->width), h = static_cast<int32_t>(t->height);
	for (uint32_t level = 1u; level <= t->mipmapLevelCount; ++level)
	{
		v.barrier(t->vk->image, t->vk->aspect, level - 1u, 1u, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_PIPELINE_STAGE_TRANSFER_BIT,
			VK_ACCESS_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_ACCESS_TRANSFER_READ_BIT);
		if (level == t->mipmapLevelCount)
			break;
		const int32_t nw = (std::max)(1, w / 2), nh = (std::max)(1, h / 2);
		const VkImageBlit b = { { copied(t), level - 1u, 0u, 1u }, { { 0, 0, 0 }, { w, h, 1 } }, { copied(t), level, 0u, 1u }, { { 0, 0, 0 }, { nw, nh, 1 } } };
		vkCmdBlitImage(v.cb, t->vk->image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, t->vk->image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u, &b, VK_FILTER_LINEAR);
		w = nw;
		h = nh;
	}
	fromCopy(v, t, 0u, t->mipmapLevelCount, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
}

// ---------------------------------------------------------------------------
// Ray tracing
// ---------------------------------------------------------------------------

namespace
{

struct Geometry
{
	std::vector<VkAccelerationStructureGeometryKHR> parts;
	std::vector<uint32_t> counts;
	std::vector<VkAccelerationStructureBuildRangeInfoKHR> ranges;
	VkAccelerationStructureBuildGeometryInfoKHR info = { VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR };
	void finish(VkAccelerationStructureTypeKHR type, MTLAccelerationStructureUsage usage)
	{
		info.type = type;
		info.flags = usage == MTLAccelerationStructureUsagePreferFastBuild ? VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_BUILD_BIT_KHR :
			VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR;
		info.mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR;
		info.geometryCount = static_cast<uint32_t>(parts.size());
		info.pGeometries = parts.data();
	}
};

// (transforms: where Vulkan's form of the parts' placements is, or 0)
void fill(Geometry &g, const id<MTLPrimitiveAccelerationStructureDescriptor> &d, VkDeviceAddress transforms)
{
	for (size_t i = 0; i < d->geometryDescriptors.items.size(); ++i)
	{
		const MTLAccelerationStructureTriangleGeometryDescriptor &t = *d->geometryDescriptors.items[i].get();
		VkAccelerationStructureGeometryKHR part = { VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR };
		part.geometryType = VK_GEOMETRY_TYPE_TRIANGLES_KHR;
		part.flags = t.opaque ? VK_GEOMETRY_OPAQUE_BIT_KHR : 0u;
		VkAccelerationStructureGeometryTrianglesDataKHR &x = part.geometry.triangles;
		x = { VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_TRIANGLES_DATA_KHR };
		x.vertexFormat = VK_FORMAT_R32G32B32_SFLOAT;
		x.vertexData.deviceAddress = t.vertexBuffer->vk->address + t.vertexBufferOffset;
		x.vertexStride = t.vertexStride;
		x.maxVertex = t.vertexBuffer->length > t.vertexBufferOffset + 12u ? static_cast<uint32_t>((t.vertexBuffer->length - t.vertexBufferOffset - 12u) / (std::max<NSUInteger>)(t.vertexStride, 1u)) : 0u;
		if (t.indexBuffer)
		{
			x.indexType = t.indexType == MTLIndexTypeUInt32 ? VK_INDEX_TYPE_UINT32 : VK_INDEX_TYPE_UINT16;
			x.indexData.deviceAddress = t.indexBuffer->vk->address + t.indexBufferOffset;
		}
		else
		{
			x.indexType = VK_INDEX_TYPE_NONE_KHR;
		}
		if (t.transformationMatrixBuffer)
			x.transformData.deviceAddress = transforms ? transforms + i * sizeof(VkTransformMatrixKHR) : t.transformationMatrixBuffer->vk->address;
		g.parts.push_back(part);
		g.counts.push_back(static_cast<uint32_t>(t.triangleCount));
		g.ranges.push_back({ static_cast<uint32_t>(t.triangleCount), 0u, 0u, 0u });
	}
	g.finish(VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, d->usage);
}

void fill(Geometry &g, const id<MTLInstanceAccelerationStructureDescriptor> &d, VkDeviceAddress instances)
{
	VkAccelerationStructureGeometryKHR part = { VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR };
	part.geometryType = VK_GEOMETRY_TYPE_INSTANCES_KHR;
	part.geometry.instances = { VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_INSTANCES_DATA_KHR };
	part.geometry.instances.data.deviceAddress = instances;
	g.parts.push_back(part);
	g.counts.push_back(static_cast<uint32_t>(d->instanceCount));
	g.ranges.push_back({ static_cast<uint32_t>(d->instanceCount), 0u, 0u, 0u });
	g.finish(VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, d->usage);
}

MTLAccelerationStructureSizes sizesOf(const Geometry &g)
{
	const Gpu &gpu = *Gpu::get();
	VkAccelerationStructureBuildSizesInfoKHR s = { VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR };
	vkGetAccelerationStructureBuildSizesKHR(gpu.device, VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &g.info, g.counts.data(), &s);
	return { static_cast<NSUInteger>(s.accelerationStructureSize), static_cast<NSUInteger>(s.buildScratchSize) + gpu.card.scratchAlignment, static_cast<NSUInteger>(s.updateScratchSize) };
}

// Metal keeps a placement as four columns, Vulkan as three rows.
VkTransformMatrixKHR rows(const float *c)
{
	VkTransformMatrixKHR m;
	for (int r = 0; r < 3; ++r)
		for (int k = 0; k < 4; ++k)
			m.matrix[r][k] = c[k * 3 + r];
	return m;
}

void build(const id<MTLCommandBuffer> &owner, const id<MTLAccelerationStructure> &a, Geometry &g, const id<MTLBuffer> &scratch, NSUInteger offset)
{
	const NSUInteger alignment = Gpu::get()->card.scratchAlignment;
	g.info.dstAccelerationStructure = reinterpret_cast<VkAccelerationStructureKHR>(a->vk);
	g.info.scratchData.deviceAddress = (scratch->vk->address + offset + alignment - 1u) / alignment * alignment;
	const VkAccelerationStructureBuildRangeInfoKHR *ranges = g.ranges.data();
	owner->vk->draws();
	vkCmdBuildAccelerationStructuresKHR(owner->vk->cb, 1u, &g.info, &ranges);
}

} // namespace

// ---------------------------------------------------------------------------
// Sums
// ---------------------------------------------------------------------------

struct VkPartsOfSum
{
	uint32_t buffers = 0u;
	VkDescriptorSetLayout setLayout = VK_NULL_HANDLE;
	VkPipelineLayout layout = VK_NULL_HANDLE;
	VkPipeline pipeline = VK_NULL_HANDLE;
};
MTLComputePipelineState::MTLComputePipelineState() = default;
MTLComputePipelineState::~MTLComputePipelineState()
{
	Gpu *g = Gpu::get();
	if (!g || !vk)
		return;
	const VkPartsOfSum old = *vk;
	g->later([g, old]()
	{
		if (old.pipeline) vkDestroyPipeline(g->device, old.pipeline, nullptr);
		if (old.layout) vkDestroyPipelineLayout(g->device, old.layout, nullptr);
		if (old.setLayout) vkDestroyDescriptorSetLayout(g->device, old.setLayout, nullptr);
	});
}

bool MTLDevice::hasLongIntegers()
{
	const Gpu *g = Gpu::start(which);
	return g && g->longIntegers;
}

id<MTLComputePipelineState> MTLDevice::newComputePipelineStateWithGlsl(const std::string &glsl, uint32_t buffers, std::string &error)
{
	Gpu *g = Gpu::start(which);
	std::vector<uint32_t> spirv;
	if (!g || !GeneralsX::Graphics::VulkanMetal::compileGlsl(glsl, ShaderStage::Compute, false, spirv, error))
		return nil;
	id<MTLComputePipelineState> made = new MTLComputePipelineState;
	made->vk = std::make_unique<VkPartsOfSum>();
	VkPartsOfSum &v = *made->vk;
	v.buffers = (std::min)(buffers, 8u);
	std::array<VkDescriptorSetLayoutBinding, 8> places = {};
	for (uint32_t i = 0u; i < v.buffers; ++i)
		places[i] = { i, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u, VK_SHADER_STAGE_COMPUTE_BIT, nullptr };
	const VkDescriptorSetLayoutCreateInfo set = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, nullptr, 0u, v.buffers, places.data() };
	const VkPushConstantRange numbers = { VK_SHADER_STAGE_COMPUTE_BIT, 0u, 64u };
	const VkPipelineLayoutCreateInfo layout = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, nullptr, 0u, 1u, &v.setLayout, 1u, &numbers };
	const VkShaderModuleCreateInfo code = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, nullptr, 0u, spirv.size() * 4u, spirv.data() };
	VkShaderModule module = VK_NULL_HANDLE;
	bool good = ok(vkCreateDescriptorSetLayout(g->device, &set, nullptr, &v.setLayout), "vkCreateDescriptorSetLayout") &&
		ok(vkCreatePipelineLayout(g->device, &layout, nullptr, &v.layout), "vkCreatePipelineLayout") &&
		ok(vkCreateShaderModule(g->device, &code, nullptr, &module), "vkCreateShaderModule");
	if (good)
	{
		VkComputePipelineCreateInfo info = { VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO };
		info.stage = { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_COMPUTE_BIT, module, "main", nullptr };
		info.layout = v.layout;
		good = ok(vkCreateComputePipelines(g->device, g->pipelines, 1u, &info, nullptr, &v.pipeline), "vkCreateComputePipelines");
	}
	if (module)
		vkDestroyShaderModule(g->device, module, nullptr);
	if (good)
		return made;
	error = "the graphics driver refused the shader";
	return nil;
}

id<MTLComputeCommandEncoder> MTLCommandBuffer::computeCommandEncoder()
{
	if (!vk)
		return nil;
	id<MTLComputeCommandEncoder> e = new MTLComputeCommandEncoder;
	e->owner = this;
	e->open = true;
	everythingWaits(vk->cb);
	vk->passBegins("enlarging a texture");
	return e;
}
MTLComputeCommandEncoder::~MTLComputeCommandEncoder()
{
	if (open)
		endEncoding();
}
void MTLComputeCommandEncoder::endEncoding()
{
	if (!open)
		return;
	open = false;
	owner->vk->passEnds();
	everythingWaits(owner->vk->cb);
	owner = nil;
}
void MTLComputeCommandEncoder::dispatchGroups(uint32_t x, uint32_t y, uint32_t z)
{
	if (!open || !pipeline)
		return;
	Gpu &g = *Gpu::get();
	const VkPartsOfSum &p = *pipeline->vk;
	const VkCommandBuffer cb = owner->vk->cb;
	const VkDescriptorSet set = newSet(g, *owner->vk->c, p.setLayout);
	if (!set)
		return;
	std::array<VkDescriptorBufferInfo, 8> infos;
	std::array<VkWriteDescriptorSet, 8> writes;
	for (uint32_t i = 0u; i < p.buffers; ++i)
	{
		infos[i] = { (buffers[i] ? buffers[i] : g.noneBuffer)->vk->buffer, 0u, VK_WHOLE_SIZE };
		writes[i] = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, set, i, 0u, 1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, nullptr, &infos[i], nullptr };
	}
	vkUpdateDescriptorSets(g.device, p.buffers, writes.data(), 0u, nullptr);
	vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, p.pipeline);
	vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, p.layout, 0u, 1u, &set, 0u, nullptr);
	vkCmdPushConstants(cb, p.layout, VK_SHADER_STAGE_COMPUTE_BIT, 0u, 64u, numbers.data());
	owner->vk->draws();
	vkCmdDispatch(cb, x, y, z);
	const VkMemoryBarrier b = { VK_STRUCTURE_TYPE_MEMORY_BARRIER, nullptr, VK_ACCESS_SHADER_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT };
	vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 0u, 1u, &b, 0u, nullptr, 0u, nullptr);
}

MTLAccelerationStructureSizes MTLDevice::accelerationStructureSizesWithDescriptor(const id<MTLPrimitiveAccelerationStructureDescriptor> &d)
{
	Geometry g;
	fill(g, d, 0u);
	return sizesOf(g);
}
MTLAccelerationStructureSizes MTLDevice::accelerationStructureSizesWithDescriptor(const id<MTLInstanceAccelerationStructureDescriptor> &d)
{
	Geometry g;
	fill(g, d, 0u);
	return sizesOf(g);
}

id<MTLAccelerationStructure> MTLDevice::newAccelerationStructureWithSize(NSUInteger size)
{
	Gpu *g = Gpu::start(which);
	if (!g || !g->card.rayTracing || !size)
		return nil;
	id<MTLAccelerationStructure> a = new MTLAccelerationStructure;
	a->size = size;
	a->store = newBufferWithLength_options(size, MTLResourceStorageModePrivate);
	if (!a->store)
		return nil;
	VkAccelerationStructureCreateInfoKHR info = { VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR };
	info.buffer = a->store->vk->buffer;
	info.size = size;
	info.type = VK_ACCELERATION_STRUCTURE_TYPE_GENERIC_KHR;
	VkAccelerationStructureKHR made = VK_NULL_HANDLE;
	if (!ok(vkCreateAccelerationStructureKHR(g->device, &info, nullptr, &made), "vkCreateAccelerationStructureKHR"))
		return nil;
	a->vk = reinterpret_cast<uint64_t>(made);
	const VkAccelerationStructureDeviceAddressInfoKHR where = { VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR, nullptr, made };
	a->address = vkGetAccelerationStructureDeviceAddressKHR(g->device, &where);
	return a;
}
MTLAccelerationStructure::~MTLAccelerationStructure()
{
	Gpu *g = Gpu::get();
	if (vk && g)
		g->later([g, made = reinterpret_cast<VkAccelerationStructureKHR>(vk)]() { vkDestroyAccelerationStructureKHR(g->device, made, nullptr); });
}

id<MTLAccelerationStructureCommandEncoder> MTLCommandBuffer::accelerationStructureCommandEncoder()
{
	if (!vk)
		return nil;
	id<MTLAccelerationStructureCommandEncoder> e = new MTLAccelerationStructureCommandEncoder;
	e->owner = this;
	e->open = true;
	everythingWaits(vk->cb);
	vk->passBegins("ray tracing, building the scene");
	return e;
}
MTLAccelerationStructureCommandEncoder::~MTLAccelerationStructureCommandEncoder()
{
	if (open)
		endEncoding();
}
void MTLAccelerationStructureCommandEncoder::endEncoding()
{
	if (!open)
		return;
	open = false;
	owner->vk->passEnds();
	everythingWaits(owner->vk->cb);
	owner = nil;
}

void MTLAccelerationStructureCommandEncoder::buildAccelerationStructure_descriptor_scratchBuffer_scratchBufferOffset(const id<MTLAccelerationStructure> &a,
	const id<MTLPrimitiveAccelerationStructureDescriptor> &d, const id<MTLBuffer> &scratch, NSUInteger offset)
{
	if (!open || !a || !d || !scratch)
		return;
	const auto &items = d->geometryDescriptors.items;
	VkDeviceAddress transforms = 0u;
	if (std::any_of(items.begin(), items.end(), [](const auto &t) { return static_cast<bool>(t->transformationMatrixBuffer); }))
	{
		VkBuffer b = VK_NULL_HANDLE;
		NSUInteger at = 0u;
		auto *to = reinterpret_cast<VkTransformMatrixKHR *>(owner->vk->numbers(items.size() * sizeof(VkTransformMatrixKHR), b, at, &transforms));
		if (!to)
			return;
		static const float identity[12] = { 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0 };
		for (size_t i = 0; i < items.size(); ++i)
		{
			const auto &t = *items[i].get();
			to[i] = rows(t.transformationMatrixBuffer ? reinterpret_cast<const float *>(static_cast<const uint8_t *>(t.transformationMatrixBuffer->contents) + t.transformationMatrixBufferOffset) : identity);
		}
	}
	Geometry g;
	fill(g, d, transforms);
	build(owner, a, g, scratch, offset);
}

void MTLAccelerationStructureCommandEncoder::buildAccelerationStructure_descriptor_scratchBuffer_scratchBufferOffset(const id<MTLAccelerationStructure> &a,
	const id<MTLInstanceAccelerationStructureDescriptor> &d, const id<MTLBuffer> &scratch, NSUInteger offset)
{
	if (!open || !a || !d || !scratch || !d->instanceDescriptorBuffer)
		return;
	VkBuffer b = VK_NULL_HANDLE;
	NSUInteger at = 0u;
	VkDeviceAddress address = 0u;
	auto *to = reinterpret_cast<VkAccelerationStructureInstanceKHR *>(owner->vk->numbers(d->instanceCount * sizeof(VkAccelerationStructureInstanceKHR), b, at, &address));
	if (!to)
		return;
	const auto *from = static_cast<const MTLAccelerationStructureInstanceDescriptor *>(d->instanceDescriptorBuffer->contents);
	const auto &meshes = d->instancedAccelerationStructures->items;
	for (NSUInteger i = 0; i < d->instanceCount; ++i)
	{
		VkAccelerationStructureInstanceKHR x = {};
		x.transform = rows(&from[i].transformationMatrix.columns[0].x);
		x.instanceCustomIndex = static_cast<uint32_t>(i) & 0xffffffu;
		x.mask = from[i].mask & 0xffu;
		x.flags = VK_GEOMETRY_INSTANCE_TRIANGLE_FACING_CULL_DISABLE_BIT_KHR | VK_GEOMETRY_INSTANCE_FORCE_OPAQUE_BIT_KHR;
		x.accelerationStructureReference = from[i].accelerationStructureIndex < meshes.size() ? meshes[from[i].accelerationStructureIndex]->address : 0u;
		to[i] = x;
	}
	Geometry g;
	fill(g, d, address);
	build(owner, a, g, scratch, offset);
}

// ---------------------------------------------------------------------------
// Times
// ---------------------------------------------------------------------------

id<MTLCounterSampleBuffer> MTLDevice::newCounterSampleBufferWithDescriptor_error(const id<MTLCounterSampleBufferDescriptor> &d, id<NSError> *)
{
	Gpu *g = Gpu::start(which);
	if (!g)
		return nil;
	id<MTLCounterSampleBuffer> b = new MTLCounterSampleBuffer;
	b->count = static_cast<uint32_t>(d->sampleCount);
	VkQueryPoolCreateInfo info = { VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO, nullptr, 0u, VK_QUERY_TYPE_TIMESTAMP, b->count, 0u };
	VkQueryPool pool = VK_NULL_HANDLE;
	if (!ok(vkCreateQueryPool(g->device, &info, nullptr, &pool), "vkCreateQueryPool"))
		return nil;
	b->vk = reinterpret_cast<uint64_t>(pool);
	vkResetQueryPool(g->device, pool, 0u, b->count);
	return b;
}
MTLCounterSampleBuffer::~MTLCounterSampleBuffer()
{
	Gpu *g = Gpu::get();
	if (vk && g)
		g->later([g, pool = reinterpret_cast<VkQueryPool>(vk)]() { vkDestroyQueryPool(g->device, pool, nullptr); });
}
id<NSData> MTLCounterSampleBuffer::resolveCounterRange(NSRange range)
{
	Gpu *g = Gpu::get();
	if (!vk || !g || range.location + range.length > count || !range.length)
		return nil;
	const VkQueryPool pool = reinterpret_cast<VkQueryPool>(vk);
	std::vector<uint64_t> pairs(range.length * 2u);
	vkGetQueryPoolResults(g->device, pool, static_cast<uint32_t>(range.location), static_cast<uint32_t>(range.length), pairs.size() * 8u, pairs.data(), 16u,
		VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WITH_AVAILABILITY_BIT);
	id<NSData> d = new NSData;
	d->store.resize(range.length * sizeof(MTLCounterResultTimestamp));
	auto *to = reinterpret_cast<MTLCounterResultTimestamp *>(d->store.data());
	for (size_t i = 0; i < range.length; ++i)
		to[i].timestamp = pairs[i * 2u + 1u] ? static_cast<uint64_t>(static_cast<double>(pairs[i * 2u]) * g->card.properties.limits.timestampPeriod) : 0u;
	d->bytes = d->store.data();
	vkResetQueryPool(g->device, pool, 0u, count);
	return d;
}

// ---------------------------------------------------------------------------
// Graphics cards
// ---------------------------------------------------------------------------

id<NSArray<id<MTLDevice>>> MTLCopyAllDevices()
{
	id<NSArray<id<MTLDevice>>> list = new NSArray<id<MTLDevice>>;
	const Instance &i = instance();
	if (!i.problem.empty())
	{
		static bool said = false;
		if (!said) std::fprintf(stderr, "[Vulkan] %s\n", i.problem.c_str());
		said = true;
	}
	for (uint32_t n = 0u; n < i.cards.size(); ++n)
	{
		const Card &c = i.cards[n];
		if (!c.usable)
			continue;
		id<MTLDevice> d = new MTLDevice;
		d->which = n;
		d->name = nsText(c.properties.deviceName);
		d->hasUnifiedMemory = d->isLowPower = c.properties.deviceType != VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU;
		d->supportsRaytracing = d->supportsRaytracingFromRender = c.rayTracing;
		d->recommendedMaxWorkingSetSize = c.memory;
		id<MTLCounterSet> times = new MTLCounterSet;
		times->name = MTLCommonCounterSetTimestamp;
		d->counterSets = nsArray({ times });
		list->items.push_back(d);
	}
	return list;
}
bool famIsCardLost() { return s_cardLost; }

// Name and value of each thing that is known of it.
namespace
{
// GeneralsX @feature Jarrod Strachan 28/12/2026 All there is to know of a card that stopped answering, in vulkan.log. The few lines in the
// report itself were not enough to find out why one player's did, again and again.
void writeCardLog(Gpu &g, const std::vector<std::pair<std::string, std::string>> &facts, const std::vector<VkDeviceFaultAddressInfoEXT> &places,
	const std::vector<VkDeviceFaultVendorInfoEXT> &more, const std::vector<VkCheckpointDataNV> &marks)
{
	const std::string &dir = GeneralsX::Graphics::logFolder();
	FILE *f = dir.empty() ? nullptr : std::fopen((dir + "/vulkan.log").c_str(), "w");
	if (!f)
		return;
	const int64_t lost = s_lostAt;
	char when[32] = "";
	const std::time_t now = std::time(nullptr);
	if (const std::tm *t = std::localtime(&now))
		std::strftime(when, sizeof(when), "%Y-%m-%d %H:%M:%S", t);
	const VkPhysicalDeviceProperties &p = g.card.properties;
	std::fprintf(f, "THE GRAPHICS CARD STOPPED ANSWERING, %s\n%s, Vulkan %u.%u.%u, driver 0x%08x, card %04x:%04x\n", when, p.deviceName, VK_API_VERSION_MAJOR(p.apiVersion),
		VK_API_VERSION_MINOR(p.apiVersion), VK_API_VERSION_PATCH(p.apiVersion), p.driverVersion, p.vendorID, p.deviceID);
	std::fprintf(f, "it can tell: faults %d, how far it came %d, what is where %d, its shaders %d; watched closer %d; ray tracing %d, push descriptors %d\n",
		g.card.tellsFaults, vkGetQueueCheckpointDataNV != nullptr, s_places.on, g.card.tellsShaders, g.closer, g.card.rayTracing, g.pushes);
	for (const auto &x : facts)
		std::fprintf(f, "%s: %s\n", x.first.c_str(), x.second.c_str());

	static const char *const kinds[] = { "nothing", "a bad read", "a bad write", "bad commands", "commands, not known where", "commands, wrong", "commands, faulty" };
	std::fprintf(f, "\nFAULTS\n");
	for (const VkDeviceFaultAddressInfoEXT &x : places)
		std::fprintf(f, "%s (%d) at 0x%llx, give or take 0x%llx\n", static_cast<size_t>(x.addressType) < std::size(kinds) ? kinds[x.addressType] : "?", static_cast<int>(x.addressType),
			static_cast<unsigned long long>(x.reportedAddress), static_cast<unsigned long long>(x.addressPrecision));
	for (const VkDeviceFaultVendorInfoEXT &x : more)
		std::fprintf(f, "%s: %llu (0x%llx), %llu (0x%llx)\n", x.description, static_cast<unsigned long long>(x.vendorFaultCode), static_cast<unsigned long long>(x.vendorFaultCode),
			static_cast<unsigned long long>(x.vendorFaultData), static_cast<unsigned long long>(x.vendorFaultData));

	std::fprintf(f, "\nHOW FAR EACH PART OF THE CARD CAME (0x1: commands read; 0x2000: all of it done)\n");
	if (marks.empty())
		std::fprintf(f, "the driver tells of nothing\n");
	for (const VkCheckpointDataNV &x : marks)
		std::fprintf(f, "0x%x  %s\n", static_cast<unsigned>(x.stage), x.pCheckpointMarker ? static_cast<const CardMark *>(x.pCheckpointMarker)->text().c_str() : "nothing");

	std::fprintf(f, "\nMEMORY\n");
	VkPhysicalDeviceMemoryBudgetPropertiesEXT budget = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_BUDGET_PROPERTIES_EXT };
	VkPhysicalDeviceMemoryProperties2 all = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_PROPERTIES_2 };
	if (g.card.tellsBudget)
		all.pNext = &budget;
	vkGetPhysicalDeviceMemoryProperties2(g.card.device, &all);
	{
		const std::lock_guard<std::recursive_mutex> lock(g.mutex);
		for (uint32_t i = 0u; i < g.memory.memoryHeapCount; ++i)
			std::fprintf(f, "heap %u%s: %llu MB, ours %llu, the driver says %llu in use of %llu to be had\n", i,
				(g.memory.memoryHeaps[i].flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT) ? " (the card's own)" : "", static_cast<unsigned long long>(g.memory.memoryHeaps[i].size >> 20),
				static_cast<unsigned long long>(g.heaps[i].used >> 20), static_cast<unsigned long long>(budget.heapUsage[i] >> 20), static_cast<unsigned long long>(budget.heapBudget[i] >> 20));
		std::fprintf(f, "refused: %llu times; waiting to be let go: %zu; work under way: %zu\n", static_cast<unsigned long long>(g.refusals), g.waiting.size(), g.live.size());
	}
	s_places.write(f, places.empty() ? 0u : places[0].reportedAddress, lost);
	s_recorder.write(f, lost, [](uint64_t picture) { return s_places.where(picture); });
	std::fclose(f);
}
} // namespace

std::vector<std::pair<std::string, std::string>> famCardLostFacts()
{
	std::vector<std::pair<std::string, std::string>> facts;
	Gpu *g = Gpu::get();
	const char *in = s_lostIn;
	if (!g || !in)
		return facts;
	char text[128];
	g->settle();
	if (const std::string died = s_recorder.whereCut(); !died.empty())
		facts.emplace_back("the card died in", died);
	const int64_t before = s_lastFinished ? (std::max)(s_lostAt - s_lastFinished, int64_t(0)) : -1;
	std::snprintf(text, sizeof(text), "%s, %lld ms after the last finished work", in, static_cast<long long>(before));
	facts.emplace_back("card stopped in", text);
	std::vector<VkDeviceFaultAddressInfoEXT> places;
	std::vector<VkDeviceFaultVendorInfoEXT> more;
	std::vector<VkCheckpointDataNV> marks;
	if (vkGetDeviceFaultInfoEXT && in != kPretendedLoss) // (may only be asked of a card that is lost)
	{
		VkDeviceFaultCountsEXT counts = { VK_STRUCTURE_TYPE_DEVICE_FAULT_COUNTS_EXT };
		if (vkGetDeviceFaultInfoEXT(g->device, &counts, nullptr) == VK_SUCCESS)
		{
			counts.vendorBinarySize = 0u;
			places.resize(counts.addressInfoCount);
			more.resize(counts.vendorInfoCount);
			VkDeviceFaultInfoEXT info = { VK_STRUCTURE_TYPE_DEVICE_FAULT_INFO_EXT };
			info.pAddressInfos = places.data();
			info.pVendorInfos = more.data();
			const VkResult r = vkGetDeviceFaultInfoEXT(g->device, &counts, &info);
			const bool told = r == VK_SUCCESS || r == VK_INCOMPLETE;
			places.resize(told ? (std::min)(places.size(), static_cast<size_t>(counts.addressInfoCount)) : 0u);
			more.resize(told ? (std::min)(more.size(), static_cast<size_t>(counts.vendorInfoCount)) : 0u);
			if (told)
				facts.emplace_back("the driver says", info.description[0] ? info.description : "nothing");
			std::string all;
			for (size_t i = 0u; i < places.size() && i < 3u; ++i)
			{
				std::snprintf(text, sizeof(text), "%skind %d at 0x%llx", i ? ", " : "", static_cast<int>(places[i].addressType),
					static_cast<unsigned long long>(places[i].reportedAddress));
				all += text;
			}
			if (!all.empty())
				facts.emplace_back("wrong address", all);
			if (s_places.on && !places.empty())
			{
				const std::vector<std::string> there = s_places.at(places[0].reportedAddress, s_lostAt);
				constexpr const char *kNames[3] = { "what is there", "and there", "there as well" };
				for (size_t i = 0u; i < there.size(); ++i)
					facts.emplace_back(kNames[i], there[i]);
			}
			if (!more.empty())
			{
				std::snprintf(text, sizeof(text), "%.60s (%llu, %llu)", more[0].description, static_cast<unsigned long long>(more[0].vendorFaultCode),
					static_cast<unsigned long long>(more[0].vendorFaultData));
				facts.emplace_back("and", text);
			}
		}
	}
	if (vkGetQueueCheckpointDataNV)
	{
		const std::lock_guard<std::recursive_mutex> lock(g->mutex);
		uint32_t n = 0u;
		vkGetQueueCheckpointDataNV(g->queue, &n, nullptr);
		marks.assign(n, VkCheckpointDataNV{ VK_STRUCTURE_TYPE_CHECKPOINT_DATA_NV });
		if (n)
			vkGetQueueCheckpointDataNV(g->queue, &n, marks.data());
		marks.resize((std::min)(marks.size(), static_cast<size_t>(n)));
		for (const VkCheckpointDataNV &x : marks)
		{
			const auto *mark = static_cast<const CardMark *>(x.pCheckpointMarker);
			if (mark && (x.stage == VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT || x.stage == VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT))
				facts.emplace_back(x.stage == VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT ? "the card had begun" : "all was done up to", mark->text());
		}
	}
	writeCardLog(*g, facts, places, more, marks);
	return facts;
}
uint64_t MTLDevice::currentAllocatedSize() const
{
	Gpu *g = Gpu::get();
	if (!g)
		return 0u;
	const std::lock_guard<std::recursive_mutex> lock(g->mutex);
	uint64_t all = 0u;
	for (uint32_t i = 0u; i < g->memory.memoryHeapCount; ++i)
		if (g->memory.memoryHeaps[i].flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT)
			all += g->heaps[i].used;
	return all;
}
uint64_t famTakeRefusals(double &milliseconds)
{
	Gpu *g = Gpu::get();
	if (!g)
		return 0u;
	const std::lock_guard<std::recursive_mutex> lock(g->mutex);
	milliseconds = g->refusedSeconds * 1000.0;
	g->refusedSeconds = 0.0;
	return std::exchange(g->refusals, 0u);
}

std::string famWhyNoDevice()
{
	const Instance &i = instance();
	return i.problem.empty() ? std::string() : i.says;
}
id<MTLDevice> MTLCreateSystemDefaultDevice()
{
	const id<NSArray<id<MTLDevice>>> all = MTLCopyAllDevices();
	return all->items.empty() ? id<MTLDevice>() : all->items[0];
}
bool MTLDevice::supportsTextureSampleCount(NSUInteger n) const
{
	const Instance &i = instance();
	return which < i.cards.size() && (i.cards[which].properties.limits.framebufferColorSampleCounts & i.cards[which].properties.limits.framebufferDepthSampleCounts & n) != 0u;
}
bool MTLDevice::supportsCounterSampling(MTLCounterSamplingPoint) const
{
	const Instance &i = instance();
	return which < i.cards.size() && i.cards[which].properties.limits.timestampComputeAndGraphics;
}

// ---------------------------------------------------------------------------
// The window
// ---------------------------------------------------------------------------

CAMetalLayer::CAMetalLayer() = default;
CAMetalLayer::~CAMetalLayer()
{
	Gpu *g = Gpu::get();
	if (!vk || !vk->surface)
		return;
	if (g)
	{
		g->idle();
		vk->images.clear();
		g->sweep();
		for (VkSemaphore x : vk->rendered) vkDestroySemaphore(g->device, x, nullptr);
		for (VkSemaphore x : vk->acquired) vkDestroySemaphore(g->device, x, nullptr);
		if (vk->chain) vkDestroySwapchainKHR(g->device, vk->chain, nullptr);
		g->savePipelines(true);
	}
	vkDestroySurfaceKHR(instance().instance, vk->surface, nullptr);
}

id<CAMetalLayer> CAMetalLayer::layerForWindow(SDL_Window *window)
{
	id<CAMetalLayer> l = new CAMetalLayer;
	l->vk = std::make_unique<VkPartsOfLayer>();
	l->vk->window = window;
	if (!instance().instance || !SDL_Vulkan_CreateSurface(window, instance().instance, nullptr, &l->vk->surface))
	{
		std::fprintf(stderr, "[Vulkan] The window cannot be drawn into: %s\n", SDL_GetError());
		return nil;
	}
	return l;
}

namespace
{
bool makeChain(Gpu &g, CAMetalLayer &l)
{
	VkPartsOfLayer &v = *l.vk;
	VkBool32 fits = VK_FALSE;
	vkGetPhysicalDeviceSurfaceSupportKHR(g.card.device, g.card.family, v.surface, &fits);
	VkSurfaceCapabilitiesKHR can = {};
	if (!fits || !ok(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(g.card.device, v.surface, &can), "vkGetPhysicalDeviceSurfaceCapabilitiesKHR"))
		return false;
	VkExtent2D size = can.currentExtent;
	if (size.width == ~0u)
		size = { std::clamp(static_cast<uint32_t>(l.drawableSize.width), can.minImageExtent.width, can.maxImageExtent.width),
			std::clamp(static_cast<uint32_t>(l.drawableSize.height), can.minImageExtent.height, can.maxImageExtent.height) };
	if (size.width == 0u || size.height == 0u)
		return false; // (the window is minimised)
	uint32_t n = 0u;
	vkGetPhysicalDeviceSurfacePresentModesKHR(g.card.device, v.surface, &n, nullptr);
	std::vector<VkPresentModeKHR> modes(n);
	vkGetPhysicalDeviceSurfacePresentModesKHR(g.card.device, v.surface, &n, modes.data());
	VkPresentModeKHR mode = VK_PRESENT_MODE_FIFO_KHR;
	if (!l.displaySyncEnabled)
		for (const VkPresentModeKHR want : { VK_PRESENT_MODE_IMMEDIATE_KHR, VK_PRESENT_MODE_MAILBOX_KHR })
			if (std::find(modes.begin(), modes.end(), want) != modes.end())
				mode = want;
	g.idle();
	v.images.clear();
	g.sweep();
	const VkFormat format = formatInfo(l.pixelFormat).vk;
	VkSwapchainCreateInfoKHR info = { VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR };
	info.surface = v.surface;
	info.minImageCount = (std::max)(3u, can.minImageCount);
	if (can.maxImageCount)
		info.minImageCount = (std::min)(info.minImageCount, can.maxImageCount);
	info.imageFormat = format;
	info.imageColorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
	info.imageExtent = size;
	info.imageArrayLayers = 1u;
	info.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | ((VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT) & can.supportedUsageFlags);
	info.preTransform = can.currentTransform;
	info.compositeAlpha = (can.supportedCompositeAlpha & VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR) ? VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR : VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR;
	info.presentMode = mode;
	info.clipped = VK_TRUE;
	info.oldSwapchain = v.chain;
	VkSwapchainKHR chain = VK_NULL_HANDLE;
	const bool made = ok(vkCreateSwapchainKHR(g.device, &info, nullptr, &chain), "vkCreateSwapchainKHR");
	s_recorder.event("the window's pictures made: %ux%u", size.width, size.height);
	if (v.chain)
		vkDestroySwapchainKHR(g.device, v.chain, nullptr);
	v.chain = chain;
	if (!made)
		return false;
	n = 0u;
	vkGetSwapchainImagesKHR(g.device, chain, &n, nullptr);
	std::vector<VkImage> images(n);
	vkGetSwapchainImagesKHR(g.device, chain, &n, images.data());
	for (VkSemaphore x : v.rendered) vkDestroySemaphore(g.device, x, nullptr);
	for (VkSemaphore x : v.acquired) vkDestroySemaphore(g.device, x, nullptr);
	{
		const std::lock_guard<std::mutex> hold(v.unusedLock);
		v.unused.clear();
	}
	v.rendered.assign(n, VK_NULL_HANDLE);
	v.acquired.assign(n + 1u, VK_NULL_HANDLE);
	const VkSemaphoreCreateInfo semaphore = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO };
	for (VkSemaphore &x : v.rendered) vkCreateSemaphore(g.device, &semaphore, nullptr, &x);
	for (VkSemaphore &x : v.acquired) vkCreateSemaphore(g.device, &semaphore, nullptr, &x);
	for (VkImage i : images)
	{
		id<MTLTexture> t = new MTLTexture;
		t->vk = std::make_unique<VkImageOfTexture>();
		t->width = size.width;
		t->height = size.height;
		t->depth = t->mipmapLevelCount = t->sampleCount = 1u;
		t->pixelFormat = l.pixelFormat;
		t->usage = MTLTextureUsageRenderTarget;
		t->storageMode = MTLStorageModePrivate;
		t->vk->image = i;
		t->vk->format = format;
		t->vk->rest = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
		t->vk->ours = false;
		if (!makeViews(g, *t.get(), false))
			return false;
		v.images.push_back(t);
	}
	v.size = size;
	v.synced = l.displaySyncEnabled;
	v.askedFor = l.drawableSize;
	v.stale = false;
	return true;
}
} // namespace

CAMetalDrawable::~CAMetalDrawable()
{
	if (used || !layer || !layer->vk || chain != reinterpret_cast<uint64_t>(layer->vk->chain))
		return;
	const std::lock_guard<std::mutex> hold(layer->vk->unusedLock);
	layer->vk->unused.push_back({ image, acquired });
}

id<CAMetalDrawable> CAMetalLayer::nextDrawable()
{
	Gpu *g = device ? Gpu::start(device->which) : Gpu::get();
	if (!vk || !g)
		return nil;
	VkPartsOfLayer &v = *vk;
	for (int attempt = 0; attempt < 3; ++attempt)
	{
		if ((!v.chain || v.stale || v.synced != displaySyncEnabled || v.askedFor.width != drawableSize.width || v.askedFor.height != drawableSize.height) && !makeChain(*g, *this))
			return nil;
		VkSemaphore ready = VK_NULL_HANDLE;
		uint32_t image = 0u;
		{
			const std::lock_guard<std::mutex> hold(v.unusedLock);
			if (!v.unused.empty())
			{
				ready = reinterpret_cast<VkSemaphore>(v.unused.back().acquired);
				image = v.unused.back().image;
				v.unused.pop_back();
			}
		}
		VkResult r = VK_SUCCESS;
		if (!ready)
		{
			ready = v.acquired[v.turn++ % v.acquired.size()];
			r = vkAcquireNextImageKHR(g->device, v.chain, 1000000000ull, ready, VK_NULL_HANDLE, &image);
		}
		if (r == VK_SUBOPTIMAL_KHR)
			v.stale = true; // (still good for this one)
		else if (r != VK_SUCCESS)
		{
			if (r == VK_TIMEOUT || r == VK_NOT_READY || !(r == VK_ERROR_OUT_OF_DATE_KHR || ok(r, "vkAcquireNextImageKHR") || !s_cardLost))
				return nil;
			v.stale = true;
			continue;
		}
		id<CAMetalDrawable> d = new CAMetalDrawable;
		d->layer = this;
		d->image = image;
		d->chain = reinterpret_cast<uint64_t>(v.chain);
		d->acquired = reinterpret_cast<uint64_t>(ready);
		d->rendered = reinterpret_cast<uint64_t>(v.rendered[image]);
		d->texture = v.images[image];
		d->texture->framebufferOnly = framebufferOnly;
		d->texture->vk->blank = true;
		return d;
	}
	return nil;
}

// ---------------------------------------------------------------------------
// Semaphores
// ---------------------------------------------------------------------------

dispatch_semaphore_t dispatch_semaphore_create(long value)
{
	dispatch_semaphore_t s = new FamSemaphore;
	s->value = value;
	return s;
}
void dispatch_semaphore_signal(const dispatch_semaphore_t &s)
{
	const std::lock_guard<std::mutex> lock(s->mutex);
	++s->value;
	s->changed.notify_one();
}
long dispatch_semaphore_wait(const dispatch_semaphore_t &s, uint64_t)
{
	std::unique_lock<std::mutex> lock(s->mutex);
	s->changed.wait(lock, [&]() { return s->value > 0; });
	--s->value;
	return 0;
}
