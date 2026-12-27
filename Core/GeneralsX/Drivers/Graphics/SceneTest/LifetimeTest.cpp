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

// GeneralsX @feature Jarrod Strachan 27/12/2026 Pictures made and dropped again before anything has used them, while the
// graphics card is busy and another thread sends work of its own. None may be destroyed before the card is done with it:
// it used to be, and the card stopped answering. With FAM_VK_CHECK=1 Vulkan's own checks watch it.

#include "MetalOnVulkan.h"

#include <SDL3/SDL.h>

#include <atomic>
#include <chrono>
#include <cstdio>
#include <thread>

int main(int, char **)
{
	if (!SDL_Init(SDL_INIT_VIDEO))
	{
		std::printf("no screen: %s\n", SDL_GetError());
		return 1;
	}
	SDL_Window *window = SDL_CreateWindow("Fire & Manoeuvre lifetime test", 320, 200, SDL_WINDOW_VULKAN | SDL_WINDOW_HIDDEN);
	const id<MTLDevice> card = window ? MTLCreateSystemDefaultDevice() : id<MTLDevice>();
	const id<MTLCommandQueue> queue = card ? card->newCommandQueue() : id<MTLCommandQueue>();
	const id<MTLBuffer> big = card ? card->newBufferWithLength_options(64u << 20, MTLResourceStorageModePrivate) : id<MTLBuffer>();
	if (!queue || !big)
	{
		std::printf("no graphics card for it here\n");
		return 1;
	}
	std::atomic<bool> failed{ false };
	const auto send = [&](NSUInteger megabytes)
	{
		const id<MTLCommandBuffer> work = queue->commandBuffer();
		const id<MTLBlitCommandEncoder> blit = work->blitCommandEncoder();
		blit->fillBuffer_range_value(big, NSMakeRange(0u, megabytes << 20), 0u);
		blit->endEncoding();
		work->commit();
		return work;
	};
	const auto finish = [&](const id<MTLCommandBuffer> &work)
	{
		work->waitUntilCompleted();
		if (work->failed)
			failed = true;
	};
	const id<MTLTextureDescriptor> picture = MTLTextureDescriptor::texture2DDescriptorWithPixelFormat_width_height_mipmapped(MTLPixelFormatRGBA16Float, 1920u, 1080u, NO);
	picture->usage = MTLTextureUsageShaderRead | MTLTextureUsageRenderTarget;
	picture->storageMode = MTLStorageModePrivate;

	// The frame is on its way; a picture is made, and not wanted after all; the next work takes its first clear along.
	for (int i = 0; i < 40 && !failed; ++i)
	{
		const id<MTLCommandBuffer> frame = send(64u);
		card->newTextureWithDescriptor(picture);
		const id<MTLCommandBuffer> next = send(64u);
		finish(frame);
		finish(next);
	}
	// The same at every moment, next to a thread that works without a pause.
	std::atomic<bool> stop{ false };
	std::thread other([&]() { while (!stop && !failed) finish(send(8u)); });
	for (int i = 0; i < 200 && !failed; ++i)
	{
		const id<MTLCommandBuffer> frame = send(8u);
		card->newTextureWithDescriptor(picture);
		std::this_thread::sleep_for(std::chrono::microseconds(i * 7 % 900));
		if (i % 4 == 3)
			finish(frame);
	}
	stop = true;
	other.join();
	finish(send(1u));
	std::printf(failed ? "FAILED: the graphics card stopped\n" : "PASSED\n");
	return failed ? 1 : 0;
}
