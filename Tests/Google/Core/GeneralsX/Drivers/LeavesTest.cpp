// Fire & Manoeuvre: the new trees (FamLeaves).
#include <gtest/gtest.h>

#include "GraphicsDriver/FamLeaves.h"

#include <algorithm>
#include <cmath>
#include <vector>

using namespace GeneralsX::Graphics;

namespace
{
uint32_t fnv(const std::vector<uint8_t> &v)
{
	uint32_t h = 2166136261u;
	for (uint8_t b : v)
		h = (h ^ b) * 16777619u;
	return h;
}

// Two crossed pictures, 40 wide and 48 high, round crown over a trunk.
struct OldTree
{
	std::vector<uint8_t> picture = std::vector<uint8_t>(128u * 128u * 4u, 0u);
	std::vector<float> position, uv;
	FamLeaves::Mesh mesh;
	FamLeaves::Picture pic;
	OldTree(uint8_t r, uint8_t g, uint8_t b)
	{
		for (int y = 0; y < 128; ++y)
			for (int x = 0; x < 128; ++x)
			{
				uint8_t *p = &picture[static_cast<size_t>(y * 128 + x) * 4u];
				const int dx = x - 64, dy = y - 46;
				if (dx * dx + dy * dy < 42 * 42) { p[0] = b; p[1] = g; p[2] = r; p[3] = 255u; }
				else if (std::abs(dx) < 5 && y > 46) { p[0] = 45u; p[1] = 65u; p[2] = 90u; p[3] = 255u; }
			}
		for (int q = 0; q < 2; ++q)
		{
			for (int c = 0; c < 4; ++c)
			{
				const float s = (c == 1 || c == 2) ? 20.0f : -20.0f;
				position.insert(position.end(), { q ? 0.0f : s, q ? s : 0.0f, c >= 2 ? 48.0f : 0.0f });
				uv.insert(uv.end(), { s > 0.0f ? 1.0f : 0.0f, c >= 2 ? 0.0f : 1.0f });
			}
			for (uint32_t i : { 0u, 1u, 2u, 0u, 2u, 3u })
				mesh.index.push_back(static_cast<uint32_t>(q) * 4u + i);
		}
		mesh.position = position.data();
		mesh.uv = uv.data();
		mesh.vertexCount = 8u;
		pic.bgra = picture.data();
		pic.width = pic.height = 128u;
		pic.pitch = 512u;
		pic.reach = 128u;
	}
};
}

TEST(FamLeaves, SheetsAreTheSameEverywhere)
{
	// Known results: a change here must be on purpose.
	static const uint32_t known[FamLeaves::kSheets] = { 0xc51db2c9u, 0xb374076fu, 0x68fa429cu, 0x90b4a2e4u, 0xdf119780u, 0xfdeb3afbu, 0x69f39b54u };
	for (uint32_t k = 0; k < FamLeaves::kSheets; ++k)
	{
		std::vector<uint8_t> a;
		FamLeaves::makeSheet(static_cast<FamLeaves::Sheet>(k), a);
		ASSERT_EQ(a.size(), FamLeaves::kSheetPixels * FamLeaves::kSheetPixels * 4u);
		EXPECT_EQ(fnv(a), known[k]) << k << std::hex << " 0x" << fnv(a);
		// Each shows something, about as bright as the lighting takes it to be.
		const float c = FamLeaves::coverage(a.data(), FamLeaves::kSheetPixels * 4u, FamLeaves::kSheetPixels, FamLeaves::kSheetPixels, 96u);
		EXPECT_GT(c, 0.05f) << k;
		double sum = 0.0, n = 0.0;
		for (size_t i = 0; i < a.size(); i += 4u)
			if (a[i + 3u] >= 96u) { sum += a[i + 1u]; n += 1.0; }
		EXPECT_NEAR(sum / n / 255.0, FamLeaves::kSheetMean, 0.12) << k;
	}
}

TEST(FamLeaves, CrownFillsTheRoundOfTheOldTree)
{
	OldTree tree(50u, 90u, 35u);
	FamLeaves::Crown crown;
	ASSERT_TRUE(FamLeaves::grow(FamLeaves::Kind::Broad, tree.mesh, tree.pic, crown));
	EXPECT_EQ(crown.cards.size(), FamLeaves::kMaxCards);
	EXPECT_NEAR(crown.centre[2], 31.0f, 2.5f);
	int offPlane = 0;
	for (const FamLeaves::Card &c : crown.cards)
	{
		// Not beyond the old outline, and nowhere near the ground.
		EXPECT_LT(std::hypot(c.centre[0], c.centre[1]), 18.0f);
		EXPECT_GT(c.centre[2], 12.0f);
		EXPECT_LT(c.centre[2], 48.0f);
		offPlane += (std::fabs(c.centre[0]) > 3.0f && std::fabs(c.centre[1]) > 3.0f) ? 1 : 0;
		EXPECT_GE(c.color[1], 65u); // the leaves' own green, a little of the bark beside the trunk
		EXPECT_LE(c.color[1], 107u); // (no two sprays quite alike, and the top up to 6% lighter)
		const float look[3] = { 0.0f, 0.8f, -0.6f };
		FamLeaves::Corner corner[4];
		FamLeaves::corners(c, look, corner);
		for (const FamLeaves::Corner &k : corner)
			for (float v : k.position)
				ASSERT_TRUE(std::isfinite(v));
	}
	EXPECT_GT(offPlane, 25); // between the two flat pictures, where there was nothing
	EXPECT_EQ(FamLeaves::cardCount(crown, 1.0f), FamLeaves::kUsualCards);
	EXPECT_EQ(FamLeaves::cardCount(crown, 0.0f), 0u);
}

// A picture painted in bands of light and shadow once gave a tree of stacked colours.
TEST(FamLeaves, OneTreeHasOneColour)
{
	for (FamLeaves::Kind kind : { FamLeaves::Kind::Broad, FamLeaves::Kind::Spruce, FamLeaves::Kind::Pine })
	{
		OldTree tree(50u, 90u, 35u);
		for (int y = 0; y < 46 + 42; ++y)
			for (int x = 0; x < 128; ++x)
			{
				uint8_t *p = &tree.picture[static_cast<size_t>(y * 128 + x) * 4u];
				if (p[3] != 0u && p[1] == 90u)
					for (int k = 0; k < 3; ++k)
						p[k] = static_cast<uint8_t>(p[k] * ((y / 9) % 3 == 0 ? 0.5f : (y / 9) % 3 == 1 ? 1.0f : 1.6f));
			}
		FamLeaves::Crown crown;
		ASSERT_TRUE(FamLeaves::grow(kind, tree.mesh, tree.pic, crown)) << FamLeaves::kindName(kind);
		ASSERT_FALSE(crown.cards.empty());
		int lo = 255, hi = 0;
		for (const FamLeaves::Card &c : crown.cards)
		{
			lo = std::min<int>(lo, c.color[1]);
			hi = std::max<int>(hi, c.color[1]);
		}
		EXPECT_LT(hi, lo * 1.6f) << FamLeaves::kindName(kind) << " " << lo << ".." << hi; // the bands: 3.2
	}
}

TEST(FamLeaves, EveryKindIsATreeOfItsOwn)
{
	using FamLeaves::Kind;
	OldTree green(50u, 90u, 35u), brown(95u, 70u, 50u);
	for (Kind kind : { Kind::Broad, Kind::Birch, Kind::Dogwood, Kind::Bush, Kind::Pine, Kind::Spruce, Kind::Cypress, Kind::Palm, Kind::Bare })
	{
		OldTree &tree = kind == Kind::Bare ? brown : green;
		FamLeaves::Crown crown, again;
		ASSERT_TRUE(FamLeaves::grow(kind, tree.mesh, tree.pic, crown)) << FamLeaves::kindName(kind);
		ASSERT_TRUE(FamLeaves::grow(kind, tree.mesh, tree.pic, again));
		EXPECT_EQ(crown.solid.size(), again.solid.size());
		EXPECT_LE(crown.cards.size(), FamLeaves::kMaxCards);
		// Trunk first, and any number of branches from there is whole.
		ASSERT_FALSE(crown.limbs.empty());
		uint32_t vertices = 0u, indices = 0u;
		for (const FamLeaves::Crown::Limb &l : crown.limbs)
		{
			EXPECT_GT(l.vertices, vertices);
			EXPECT_GT(l.indices, indices);
			for (uint32_t i = indices; i < l.indices; ++i)
				ASSERT_LT(crown.index[i], l.vertices);
			vertices = l.vertices;
			indices = l.indices;
		}
		EXPECT_EQ(vertices, crown.solid.size());
		EXPECT_EQ(indices, crown.index.size());
		EXPECT_LT(crown.solid.size(), 600u);
		float low = 1e9f, high = -1e9f;
		const FamLeaves::Light light = { { 0.3f, 0.3f, 0.3f }, { 0.7f, 0.7f, 0.7f }, { 0.3f, 0.0f, 0.95f }, { 0.0f, 0.8f, -0.6f } };
		for (const FamLeaves::Solid &p : crown.solid)
		{
			EXPECT_TRUE(FamLeaves::uses(kind, p.sheet));
			EXPECT_GE(p.uv[0], 0.0f);
			EXPECT_LE(p.uv[0], 1.0f);
			EXPECT_GE(p.uv[1], 0.0f);
			EXPECT_LE(p.uv[1], 1.0f);
			EXPECT_LT(std::hypot(p.position[0], p.position[1]), 26.0f);
			low = std::min(low, p.position[2]);
			high = std::max(high, p.position[2]);
			float lit[3];
			FamLeaves::shadeSolid(crown, light, p, lit);
			for (float v : lit)
				ASSERT_TRUE(std::isfinite(v) && v >= 0.0f && v < 3.0f);
		}
		EXPECT_NEAR(low, 0.0f, 2.0f) << FamLeaves::kindName(kind);
		EXPECT_LT(high, 60.0f);
		for (const FamLeaves::Card &c : crown.cards)
			EXPECT_TRUE(FamLeaves::uses(kind, c.sheet));
	}
}

TEST(FamLeaves, LeavesOnlyWhereThereAreLeaves)
{
	FamLeaves::Crown crown;
	OldTree brown(95u, 70u, 50u), white(230u, 230u, 235u);
	EXPECT_FALSE(FamLeaves::grow(FamLeaves::Kind::Broad, brown.mesh, brown.pic, crown));
	EXPECT_FALSE(FamLeaves::grow(FamLeaves::Kind::Broad, white.mesh, white.pic, crown));
	EXPECT_TRUE(crown.cards.empty());
	OldTree tuft(50u, 90u, 35u);
	for (float &v : tuft.position)
		v *= 0.05f;
	EXPECT_FALSE(FamLeaves::grow(FamLeaves::Kind::Broad, tuft.mesh, tuft.pic, crown));
	EXPECT_EQ(FamLeaves::kindFromName("BigPalm01 palm.tga"), FamLeaves::Kind::Palm);
	EXPECT_EQ(FamLeaves::kindFromName("AlpinePine"), FamLeaves::Kind::Pine);
	EXPECT_EQ(FamLeaves::kindFromName("Oak"), FamLeaves::Kind::Broad);
	EXPECT_EQ(FamLeaves::kindFromName("Cactus01"), FamLeaves::Kind::Keep);
	EXPECT_TRUE(FamLeaves::isTreeByName("DeadTree01"));
	EXPECT_FALSE(FamLeaves::isTreeByName("Corn01"));
}

TEST(FamLeaves, LightFallsOffThroughTheCrown)
{
	OldTree tree(50u, 90u, 35u);
	FamLeaves::Crown crown;
	ASSERT_TRUE(FamLeaves::grow(FamLeaves::Kind::Broad, tree.mesh, tree.pic, crown));
	const FamLeaves::Light light = { { 0.3f, 0.3f, 0.3f }, { 0.7f, 0.7f, 0.7f }, { 0.0f, 0.0f, 1.0f }, { 0.0f, 0.8f, -0.6f } };
	const float up[3] = { 0.0f, 0.0f, 1.0f }, down[3] = { 0.0f, 0.0f, -1.0f };
	const float top[3] = { crown.centre[0], crown.centre[1], crown.centre[2] + crown.radius[2] };
	const float bottom[3] = { crown.centre[0], crown.centre[1], crown.centre[2] - crown.radius[2] };
	float a[3], b[3], c[3];
	FamLeaves::shade(crown, light, top, up, a);
	FamLeaves::shade(crown, light, crown.centre, up, b);
	FamLeaves::shade(crown, light, bottom, down, c);
	EXPECT_GT(a[1], b[1]);
	EXPECT_GT(b[1], c[1]);
	EXPECT_GT(c[1], 0.1f);
	EXPECT_GT(c[1], c[2]); // what shines through is yellow-green
}

TEST(FamLeaves, FarTreesKeepTheirLeaves)
{
	std::vector<uint8_t> thin(32u * 32u * 4u, 0u);
	for (size_t i = 0; i < 32u * 32u; ++i)
		thin[i * 4u + 3u] = static_cast<uint8_t>(i % 128u);
	EXPECT_LT(FamLeaves::coverage(thin.data(), 128u, 32u, 32u, 96u), 0.3f);
	FamLeaves::matchCoverage(thin.data(), 128u, 32u, 32u, 96u, 0.6f);
	EXPECT_NEAR(FamLeaves::coverage(thin.data(), 128u, 32u, 32u, 96u), 0.6f, 0.02f);
}
