#include "GraphicsDriver/SkyLight.h"
#include <gtest/gtest.h>
#include <algorithm>
#include <cmath>
#include <vector>

using namespace GeneralsX::Graphics;

namespace
{
const float kUp[3] = { 0.0f, 0.0f, 1.0f };
float luma(const float c[3]) { return 0.2126f * c[0] + 0.7152f * c[1] + 0.0722f * c[2]; }

// A map's light by day: warm sun, cool ambient, and a second light filling the shade.
MapLights dayMap()
{
	MapLights m;
	m.count = 2;
	const float a[3] = { 0.30f, 0.32f, 0.38f }, d[3] = { 0.80f, 0.74f, 0.62f };
	for (int c = 0; c < 3; ++c)
	{
		m.ambient[c] = a[c];
		m.diffuse[0][c] = d[c];
		m.diffuse[1][c] = 0.12f;
	}
	m.toward[0][0] = 0.6f; m.toward[0][1] = 0.0f; m.toward[0][2] = 0.8f;
	m.toward[1][0] = -0.6f; m.toward[1][1] = 0.0f; m.toward[1][2] = 0.8f;
	return m;
}

// Sun and sky together on a surface facing n.
void lit(const NaturalLight &l, const float n[3], bool shade, float out[3])
{
	skyFill(l, n, out);
	const float d = std::max(n[0] * l.toward[0] + n[1] * l.toward[1] + n[2] * l.toward[2], 0.0f);
	for (int c = 0; c < 3; ++c)
		out[c] += shade ? 0.0f : l.sun[c] * d;
}
}

TEST(SkyLightTest, SkyIsBlueByDayAndWarmTowardsALowSun)
{
	float zenith[3], sunset[3];
	skyRadiance(kUp, 0.8f, zenith);
	EXPECT_GT(zenith[2], zenith[1]);
	EXPECT_GT(zenith[1], zenith[0]);
	const float towards[3] = { 0.995f, 0.0f, 0.0995f };
	skyRadiance(towards, 0.03f, sunset);
	EXPECT_GT(sunset[0], sunset[1]);
	EXPECT_GT(sunset[1], sunset[2]);
}

TEST(SkyLightTest, SunGetsRedderAndWeakerTowardsTheHorizon)
{
	float last[3] = { 2.0f, 2.0f, 2.0f }, lastWarmth = 0.0f;
	for (float h : { 0.9f, 0.6f, 0.3f, 0.15f, 0.05f, 0.01f })
	{
		float t[3];
		sunTransmittance(h, t);
		for (int c = 0; c < 3; ++c)
			EXPECT_LT(t[c], last[c]);
		EXPECT_GT(t[0] / t[2], lastWarmth);
		lastWarmth = t[0] / t[2];
		std::copy(t, t + 3, last);
	}
}

TEST(SkyLightTest, OpenGroundKeepsItsBrightnessAtEveryHour)
{
	const MapLights map = dayMap();
	float was[3];
	mapLight(map, kUp, was);
	for (float h = -0.3f; h <= 0.81f; h += 0.05f)
		for (float overcast : { 0.0f, 0.5f, 1.0f })
			for (float colour : { 1.0f, 2.0f })
			{
				float now[3];
				lit(makeNaturalLight(map, h, overcast, colour), kUp, false, now);
				EXPECT_NEAR(luma(now), luma(was), 0.03f * luma(was)) << h << " " << overcast << " " << colour;
			}
}

TEST(SkyLightTest, ShadeIsNeverDarkerThanBefore)
{
	const MapLights map = dayMap();
	MapLights shaded = map;
	for (float &d : shaded.diffuse[0])
		d = 0.0f;
	const float faces[][3] = { { 0, 0, 1 }, { 1, 0, 0 }, { -1, 0, 0 }, { 0, 1, 0 }, { 0, -1, 0 } };
	for (float h = -0.3f; h <= 0.81f; h += 0.05f)
		for (const float *n : faces)
		{
			float was[3], now[3];
			mapLight(shaded, n, was);
			lit(makeNaturalLight(map, h, 0.0f, 1.0f), n, true, now);
			EXPECT_GE(luma(now), 0.98f * luma(was)) << h << " facing " << n[0] << "," << n[1] << "," << n[2];
		}
}

TEST(SkyLightTest, ShadeIsBluerThanSunlight)
{
	for (float h : { 0.8f, 0.35f, 0.17f, 0.0f })
	{
		const NaturalLight l = makeNaturalLight(dayMap(), h, 0.0f, 1.0f);
		float shade[3];
		lit(l, kUp, true, shade);
		EXPECT_GT(shade[2] / shade[0], 1.15f * l.sun[2] / l.sun[0]) << h;
	}
}

// Nothing may jump as the day passes: a step of the sun shows as a step in the light.
TEST(SkyLightTest, LightChangesSmoothlyThroughTheDay)
{
	const MapLights map = dayMap();
	NaturalLight last = makeNaturalLight(map, -0.3f, 0.0f, 1.0f);
	for (float h = -0.296f; h < 0.8f; h += 0.004f)
	{
		const NaturalLight l = makeNaturalLight(map, h, 0.0f, 1.0f);
		for (int c = 0; c < 3; ++c)
		{
			EXPECT_NEAR(l.sun[c], last.sun[c], 0.09f) << h;
			EXPECT_NEAR(l.fill.up[c], last.fill.up[c], 0.09f) << h;
			EXPECT_NEAR(l.fill.away[c], last.fill.away[c], 0.09f) << h;
		}
		last = l;
	}
}

TEST(SkyLightTest, EverythingStaysFiniteAndPositive)
{
	MapLights dark; // a map with no light at all
	dark.ambient[0] = dark.ambient[1] = dark.ambient[2] = 0.0f;
	dark.diffuse[0][0] = dark.diffuse[0][1] = dark.diffuse[0][2] = 0.0f;
	std::vector<float> picture;
	for (float h : { -1.0f, -0.3f, -0.05f, 0.0f, 0.001f, 0.5f, 1.0f })
	{
		for (const MapLights &m : { dark, dayMap() })
		{
			const NaturalLight l = makeNaturalLight(m, h, 0.3f, 2.0f);
			for (const float *v : { l.sun, l.fill.up, l.fill.down, l.fill.toward, l.fill.away, l.fill.side, l.horizon })
				for (int c = 0; c < 3; ++c)
				{
					EXPECT_TRUE(std::isfinite(v[c])) << h;
					EXPECT_GE(v[c], 0.0f) << h;
				}
		}
		makeSkyPicture(h, picture);
		ASSERT_EQ(picture.size(), size_t(kSkyPictureWidth * kSkyPictureHeight * 4));
		for (size_t i = 0; i < picture.size(); ++i)
			if (i % 4 != 3)
			{
				ASSERT_TRUE(std::isfinite(picture[i])) << h;
				ASSERT_GE(picture[i], 0.0f) << h;
				ASSERT_LE(picture[i], 4.0f) << h;
			}
	}
}
