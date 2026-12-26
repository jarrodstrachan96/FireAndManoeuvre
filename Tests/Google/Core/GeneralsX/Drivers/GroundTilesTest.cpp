#include "GraphicsDriver/FamGroundTiles.h"
#include <gtest/gtest.h>
#include <cmath>
#include <cstdlib>
#include <vector>

using namespace GeneralsX::Graphics::FamGround;

namespace
{
const Kind kMade[] = { Kind::Grass, Kind::Dirt, Kind::Sand, Kind::Rock, Kind::Snow };

std::vector<uint8_t> speckle(uint32_t e, int low, int range)
{
	std::vector<uint8_t> p(size_t(e) * e * 4);
	uint32_t r = 7;
	for (uint8_t &v : p)
		v = uint8_t(low + ((r = r * 1664525u + 1013904223u) >> 16) % range);
	return p;
}
}

TEST(GroundTilesTest, SameOnEveryMachine)
{
	// Known results: all players must see the same ground, so a change here must be on purpose.
	const uint32_t known[] = { 0x04a354f7u, 0xf0f6f923u, 0x172e503du, 0x0fbe2c11u, 0xb9dcfd8fu };
	const std::vector<uint8_t> src = speckle(64, 90, 60);
	for (int k = 0; k < 5; ++k)
	{
		std::vector<uint8_t> out;
		ASSERT_TRUE(makeGround(kMade[k], src.data(), 64, 1, out));
		uint32_t h = 2166136261u;
		for (uint8_t v : out)
			h = (h ^ v) * 16777619u;
		EXPECT_EQ(h, known[k]) << kindName(kMade[k]);
	}
}

TEST(GroundTilesTest, KeepsTheMapsColours)
{
	std::vector<uint8_t> src(64 * 64 * 4);
	const int colour[4] = { 60, 100, 120, 255 };
	for (size_t i = 0; i < src.size(); ++i)
		src[i] = uint8_t(colour[i % 4]);
	for (Kind k : kMade)
	{
		std::vector<uint8_t> out;
		ASSERT_TRUE(makeGround(k, src.data(), 64, 2, out));
		ASSERT_EQ(out.size(), size_t(512 * 512 * 4));
		for (int c = 0; c < 3; ++c)
		{
			double sum = 0;
			for (size_t i = c; i < out.size(); i += 4)
				sum += out[i];
			EXPECT_NEAR(sum / (512 * 512), colour[c], 1.5) << kindName(k) << " " << c;
		}
	}
}

TEST(GroundTilesTest, RepeatsWithoutASeam)
{
	// The step from the last column (row) to the first is like any other.
	for (Kind k : kMade)
	{
		Material m;
		ASSERT_TRUE(makeMaterial(k, 1, m));
		const int e = int(m.extent);
		for (int dir = 0; dir < 2; ++dir)
		{
			std::vector<double> step(e, 0.0);
			double all = 0;
			for (int a = 0; a < e; ++a)
			{
				for (int b = 0; b < e; ++b)
				{
					const int n = (a + 1) % e;
					step[a] += std::abs(int(m.height[dir ? a * e + b : b * e + a]) - int(m.height[dir ? n * e + b : b * e + n]));
				}
				all += step[a];
			}
			EXPECT_LT(step[e - 1], all / e * 1.6) << kindName(k) << " " << dir;
		}
	}
}

TEST(GroundTilesTest, KindsFromNames)
{
	EXPECT_EQ(kindFromName("GrassLightType1"), Kind::Grass);
	EXPECT_EQ(kindFromName("DesertDirtType2"), Kind::Dirt);
	EXPECT_EQ(kindFromName("BeachType3"), Kind::Sand);
	EXPECT_EQ(kindFromName("CliffLargeType1"), Kind::Rock);
	EXPECT_EQ(kindFromName("SnowFlatType1"), Kind::Snow);
	EXPECT_EQ(kindFromName("AsphaltType1"), Kind::Keep);
	EXPECT_EQ(kindFromName("DirtRoadType1", Kind::Dirt), Kind::Keep);
	EXPECT_EQ(kindFromName("Type9", Kind::Rock), Kind::Rock);
	EXPECT_EQ(kindFromName("Type9"), Kind::Keep);
}

TEST(GroundTilesTest, RefusesWhatItCannotUse)
{
	const std::vector<uint8_t> src = speckle(64, 90, 60);
	std::vector<uint8_t> out;
	EXPECT_FALSE(makeGround(Kind::Keep, src.data(), 64, 1, out));
	EXPECT_FALSE(makeGround(Kind::Grass, nullptr, 64, 1, out));
	EXPECT_FALSE(makeGround(Kind::Grass, src.data(), 60, 1, out));
}

TEST(GroundTilesTest, KeptPicturesKeepTheirColours)
{
	std::vector<uint8_t> p = speckle(32, 20, 200);
	const std::vector<uint8_t> before = p;
	heightFromPicture(p.data(), 32, 32);
	for (size_t i = 0; i < p.size(); ++i)
		if (i % 4 != 3)
			ASSERT_EQ(p[i], before[i]);
}
