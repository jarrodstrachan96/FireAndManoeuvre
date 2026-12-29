#include "GraphicsDriver/FamUpscaler.h"
#include <gtest/gtest.h>
#include <atomic>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <mutex>
#include <thread>
#include <vector>

using namespace GeneralsX::Graphics;

namespace
{
std::vector<uint8_t> speckle(uint32_t w, uint32_t h, int range)
{
	std::vector<uint8_t> p(size_t(w) * h * 4);
	uint32_t r = 12345;
	for (uint8_t &v : p)
		v = uint8_t(128 - range + int((r = r * 1664525u + 1013904223u) >> 16) % (2 * range + 1));
	return p;
}
}

TEST(TileEnlargementTest, FlatStaysFlat)
{
	std::vector<uint8_t> in(16 * 16 * 4, 77), out;
	ASSERT_TRUE(FamUpscale::enlarge4x(in.data(), 16, 16, true, true, 1.0f, out, 3, false));
	ASSERT_EQ(out.size(), size_t(64 * 64 * 4));
	for (uint8_t v : out)
		ASSERT_EQ(v, 77);
}

TEST(TileEnlargementTest, NoBlocksAndNoShift)
{
	// A ramp stays a ramp: its steps are a quarter as high, and it is where it was.
	std::vector<uint8_t> in(16 * 16 * 4), out;
	for (uint32_t i = 0; i < 256; ++i)
		for (int c = 0; c < 4; ++c)
			in[i * 4 + c] = uint8_t(40 + (i % 16) * 8);
	ASSERT_TRUE(FamUpscale::enlarge4x(in.data(), 16, 16, false, false, 1.0f, out, 1, false));
	for (uint32_t X = 12; X < 52; ++X)
	{
		EXPECT_EQ(out[(20 * 64 + X + 1) * 4] - out[(20 * 64 + X) * 4], 2) << X;
		EXPECT_EQ(out[(20 * 64 + X) * 4], 40 + int(X) * 2 - 3) << X;
	}
}

TEST(TileEnlargementTest, RepeatingTexturesHaveNoSeam)
{
	// Shifting a repeating texture shifts the result: its edges are nothing special.
	const std::vector<uint8_t> in = speckle(16, 16, 60);
	std::vector<uint8_t> moved(in.size()), a, b;
	for (uint32_t y = 0; y < 16; ++y)
		for (uint32_t x = 0; x < 16; ++x)
			for (int c = 0; c < 4; ++c)
				moved[(((y + 5) % 16) * 16 + (x + 3) % 16) * 4 + c] = in[(y * 16 + x) * 4 + c];
	ASSERT_TRUE(FamUpscale::enlarge4x(in.data(), 16, 16, true, true, 1.0f, a, 4, false));
	ASSERT_TRUE(FamUpscale::enlarge4x(moved.data(), 16, 16, true, true, 1.0f, b, 1, false));
	for (uint32_t Y = 0; Y < 64; ++Y)
		for (uint32_t X = 0; X < 64; ++X)
			for (int c = 0; c < 4; ++c)
				ASSERT_EQ(a[(Y * 64 + X) * 4 + c], b[(((Y + 20) % 64) * 64 + (X + 12) % 64) * 4 + c]);
}

// (Last in this file: it loads the network, which the tests above do without.)
TEST(TileEnlargementTest, TheGameIsNotKeptWaiting)
{
	namespace fs = std::filesystem;
	using Clock = std::chrono::steady_clock;
	const fs::path model = fs::path(__FILE__).parent_path() / "../../../../../assets/upscaler/FamUpscaler.bin";
	if (!fs::exists(model) || !FamUpscale::loadModel(model.string()))
		GTEST_SKIP() << "no network at " << model;
	const fs::path cache = fs::temp_directory_path() / ("fam-tiles-" + std::to_string(Clock::now().time_since_epoch().count()));
	FamUpscale::setCacheDirectory(cache.string());

	// A slow graphics card that does one thing at a time: gently a piece takes three seconds, in a hurry next to nothing.
	static std::mutex card;
	static std::atomic<int> background{ 0 }, asked{ 0 };
	FamUpscale::setGpuRunner([](const FamUpscale::Model &, const int16_t *, uint32_t w, uint32_t h, std::vector<int16_t> &out48, bool gently) {
		const std::lock_guard<std::mutex> lock(card);
		++(gently ? background : asked);
		for (int i = 0; gently && i < 300 && !FamUpscale::inAHurry(); ++i)
			std::this_thread::sleep_for(std::chrono::milliseconds(10));
		out48.assign(size_t(w) * h * 48, 0);
		return true;
	});
	const auto job = FamUpscale::requestUpscale(speckle(1024, 1024, 60), 1024, 1024, 1.0f);
	ASSERT_TRUE(job);
	for (int i = 0; i < 500 && background.load() == 0; ++i)
		std::this_thread::sleep_for(std::chrono::milliseconds(10));
	ASSERT_GT(background.load(), 0);

	const auto start = Clock::now();
	std::vector<uint8_t> first[4], again;
	for (int i = 0; i < 4; ++i)
	{
		bool cached = true;
		ASSERT_TRUE(FamUpscale::enlarge4x(speckle(16, 16, 20 + i).data(), 16, 16, false, true, 1.0f, first[i], 2, true, &cached));
		EXPECT_FALSE(cached);
	}
	EXPECT_LT(std::chrono::duration<double>(Clock::now() - start).count(), 2.0);

	// Asked for again, they are only read: the same to the last bit.
	const int before = asked.load();
	for (int i = 0; i < 4; ++i)
	{
		bool cached = false;
		ASSERT_TRUE(FamUpscale::enlarge4x(speckle(16, 16, 20 + i).data(), 16, 16, false, true, 1.0f, again, 2, true, &cached));
		EXPECT_TRUE(cached);
		EXPECT_EQ(again, first[i]);
	}
	EXPECT_EQ(asked.load(), before);
	// Repeating or not, and another strength, are other pictures. A damaged file is made anew.
	bool cached = true;
	ASSERT_TRUE(FamUpscale::enlarge4x(speckle(16, 16, 20).data(), 16, 16, true, true, 1.0f, again, 2, true, &cached));
	EXPECT_FALSE(cached);
	ASSERT_TRUE(FamUpscale::enlarge4x(speckle(16, 16, 20).data(), 16, 16, false, true, 0.5f, again, 2, true, &cached));
	EXPECT_FALSE(cached);
	for (const auto &file : fs::directory_iterator(cache))
		if (file.path().extension() == ".famtiles")
			fs::resize_file(file.path(), 30);
	ASSERT_TRUE(FamUpscale::enlarge4x(speckle(16, 16, 20).data(), 16, 16, false, true, 1.0f, again, 2, true, &cached));
	EXPECT_FALSE(cached);
	EXPECT_EQ(again, first[0]);

	FamUpscale::allowFullSpeed();
	for (int i = 0; i < 3000 && job->state.load() == 0; ++i)
	{
		FamUpscale::allowFullSpeed();
		std::this_thread::sleep_for(std::chrono::milliseconds(10));
	}
	EXPECT_EQ(job->state.load(), 1);
	FamUpscale::setGpuRunner({});
	FamUpscale::setCacheDirectory({});
	std::error_code ec;
	fs::remove_all(cache, ec);
}
