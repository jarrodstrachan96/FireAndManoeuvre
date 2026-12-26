// Fire & Manoeuvre: lights stay steady (no switching on and off on screen) while the view
// scrolls and a battle fires hundreds of flashes.
#include <gtest/gtest.h>

#include "GraphicsDriver/LightKeeper.h"

#include <cmath>
#include <cstdlib>
#include <map>

using namespace GeneralsX::Graphics;

namespace
{
struct View { float x, y, half; };

bool touches(const View &v, const float *p, float r)
{
	return std::fabs(p[0] - v.x) < v.half + r && std::fabs(p[1] - v.y) < v.half + r;
}

LightCandidate make(LightKind kind, uint64_t id, float x, float y, float strength, float outer, float flicker = 1.0f)
{
	LightCandidate c;
	c.kind = kind; c.id = id; c.flicker = flicker;
	c.light.position[0] = x; c.light.position[1] = y;
	c.light.color[0] = c.light.color[1] = c.light.color[2] = strength;
	c.light.outerRadius = outer;
	return c;
}

// A night battle: 80 floodlights, 60 headlights, 20 fires and 30 burning scraps over a wide
// map, and bursts of flashes that change every frame.
std::vector<LightCandidate> battle(int frame)
{
	std::vector<LightCandidate> all;
	std::srand(static_cast<unsigned>(frame) * 7919u);
	const float t = frame / 60.0f;
	for (int i = 0, n = std::rand() % 40; i < n; ++i)
		all.push_back(make(LightKind::Combat, 0u, std::rand() % 3000, std::rand() % 1000, 2.0f, 55.0f));
	for (int i = 0; i < 80; ++i)
		all.push_back(make(LightKind::Floodlight, i, (i * 487) % 3000, (i * 271) % 1000, 0.85f, 150.0f));
	for (int i = 0; i < 60; ++i)
		all.push_back(make(LightKind::Headlight, i, (i * 613) % 3000 + 20.0f * std::sin(t + i), (i * 379) % 1000, 2.0f, 105.0f));
	for (int i = 0; i < 20; ++i)
		all.push_back(make(LightKind::Fire, i, (i * 743) % 3000, (i * 557) % 1000, 3.0f, 160.0f, 0.82f + 0.18f * std::sin(t * 11.0f + i)));
	for (int i = 0; i < 30; ++i)
		if ((frame / 6 + i) % 9 != 0) // unreported for a tenth of a second now and then
			all.push_back(make(LightKind::Flame, i, (i * 211) % 3000, (i * 97) % 1000, 2.0f, 70.0f));
	return all;
}
}

TEST(LightKeeper, NothingOnScreenSwitchesOnOrOff)
{
	LightKeeper keeper;
	std::map<std::pair<float, float>, float> last; // floodlights by place: brightness last frame
	float worst = 0.0f;
	for (int f = 0; f < 1200; ++f)
	{
		const View v = { 300.0f + f * 2.0f, 500.0f, 250.0f }; // 120 units a second
		PostFXLight out[kMaxPostFXLights];
		LightKind kinds[kMaxPostFXLights];
		const uint32_t n = keeper.select(battle(f), 1.0f / 60.0f, [&](const float *p, float r) { return touches(v, p, r); }, out, kinds);
		ASSERT_LE(n, kMaxPostFXLights);
		std::map<std::pair<float, float>, float> now;
		for (uint32_t i = 0; i < n; ++i)
			if (kinds[i] == LightKind::Floodlight)
				now[{ out[i].position[0], out[i].position[1] }] = out[i].color[0] / 0.85f;
		if (f > 0)
			for (int i = 0; i < 80; ++i)
			{
				const float p[3] = { static_cast<float>((i * 487) % 3000), static_cast<float>((i * 271) % 1000), 0.0f };
				if (!touches(v, p, 150.0f))
					continue;
				const std::pair<float, float> at(p[0], p[1]);
				worst = std::max(worst, std::fabs((now.count(at) ? now[at] : 0.0f) - (last.count(at) ? last[at] : 0.0f)));
			}
		last = now;
	}
	EXPECT_LT(worst, 0.1f); // a fade's steepest step at 60 fps is 0.083
}

TEST(LightKeeper, LitBeforeItEntersTheView)
{
	LightKeeper keeper;
	const std::vector<LightCandidate> one = { make(LightKind::Floodlight, 1u, 1000.0f, 0.0f, 1.0f, 100.0f) };
	PostFXLight out[kMaxPostFXLights];
	bool entered = false;
	for (int f = 0; f < 600 && !entered; ++f)
	{
		const View v = { f * 10.0f, 0.0f, 250.0f }; // fast: 600 units a second
		const uint32_t n = keeper.select(one, 1.0f / 60.0f, [&](const float *p, float r) { return touches(v, p, r); }, out);
		if (touches(v, one[0].light.position, 100.0f))
		{
			entered = true;
			ASSERT_EQ(n, 1u);
			EXPECT_FLOAT_EQ(out[0].color[0], 1.0f);
		}
	}
	EXPECT_TRUE(entered);
}

TEST(LightKeeper, FlickerNeverChangesTheOrder)
{
	LightKeeper keeper;
	std::vector<std::pair<float, float>> first;
	for (int f = 0; f < 200; ++f)
	{
		std::vector<LightCandidate> fires;
		for (int i = 0; i < 12; ++i)
			fires.push_back(make(LightKind::Fire, i, i * 10.0f, 0.0f, 3.0f + i * 0.01f, 160.0f, 0.8f + 0.2f * std::sin(f * 0.7f + i)));
		PostFXLight out[kMaxPostFXLights];
		const uint32_t n = keeper.select(fires, 1.0f / 60.0f, [](const float *, float) { return true; }, out);
		ASSERT_EQ(n, 12u);
		std::vector<std::pair<float, float>> order;
		for (uint32_t i = 0; i < n; ++i)
			order.push_back({ out[i].position[0], out[i].position[1] });
		if (f == 0)
			first = order;
		EXPECT_EQ(order, first);
	}
}

TEST(LightKeeper, HiddenLampFadesWhereItWasLastSeen)
{
	LightKeeper keeper;
	const auto everywhere = [](const float *, float) { return true; };
	PostFXLight out[kMaxPostFXLights];
	for (int f = 0; f < 60; ++f)
		keeper.select({ make(LightKind::Headlight, 1u, 50.0f, 0.0f, 1.0f, 100.0f) }, 1.0f / 60.0f, everywhere, out);
	float before = 1.0f;
	int frames = 0;
	while (keeper.select({}, 1.0f / 60.0f, everywhere, out) == 1u)
	{
		EXPECT_FLOAT_EQ(out[0].position[0], 50.0f);
		EXPECT_LE(out[0].color[0], before);
		before = out[0].color[0];
		ASSERT_LT(++frames, 30);
	}
}
