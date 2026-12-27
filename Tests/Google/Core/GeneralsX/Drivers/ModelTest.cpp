// Fire & Manoeuvre: the models made by the program (FamModel).
#include <gtest/gtest.h>

#include "GraphicsDriver/FamModel.h"
#include "GraphicsDriver/FamSimplify.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

using namespace GeneralsX::Graphics;

namespace
{
const float kBlue[3] = { 0.1f, 0.25f, 0.85f };
// The states a design is drawn in: structures fall into ruin, vehicles and aircraft burn.
std::vector<FamModel::Look> looksOf(int design)
{
	std::vector<FamModel::Look> looks(3);
	looks[1].wear = FamModel::Damaged;
	looks[2].wear = FamModel::isStructure(design) ? FamModel::Ruined : FamModel::Burnt;
	if (FamModel::isStructure(design))
	{
		looks.push_back({ FamModel::Whole, true, true });
		looks.push_back({ FamModel::Ruined, true, false });
	}
	return looks;
}
}

TEST(FamModel, EveryDesignIsWellFormed)
{
	ASSERT_GE(FamModel::count(), 400);
	for (int design = 0; design < FamModel::count(); ++design)
		for (const FamModel::Look &look : looksOf(design))
		{
			SCOPED_TRACE(std::string(FamModel::name(design)) + " wear " + std::to_string(look.wear) + (look.snow ? " snow" : ""));
			std::vector<FamModel::Part> parts;
			FamModel::make(design, kBlue, look, 0.26f, parts);
			if (FamModel::isRemade(design)) // nothing without the game's own: see MountainsKeepTheirShape
			{
				EXPECT_TRUE(parts.empty());
				continue;
			}
			ASSERT_FALSE(parts.empty());
			std::set<std::string> names;
			const std::string called = FamModel::name(design);
			const bool column = called == "cmtsingmatanks" || called == "inf4brg_skn"; // two dozen in one model
			const float painted = static_cast<float>(FamModel::paintedSize(design));
			size_t triangles = 0, wrong = 0, all = 0;
			float area = 0.0f, inside = 0.0f; // of the faces, and of those turned the wrong way
			for (const FamModel::Part &p : parts)
			{
				EXPECT_LT(std::string(p.name).size(), 16u); // a W3D name
				EXPECT_TRUE(names.insert(p.name).second) << p.name;
				if (FamModel::isSoldier(design))
					EXPECT_FALSE(p.bones.empty()) << p.name;
				all += p.follows == nullptr ? p.vertices.size() : 0u;
				// The game rolls what is called a track, and nothing else.
				if (!column)
					EXPECT_EQ(std::strncmp(p.name, "TREADS", 6) == 0, p.surface == FamModel::Track) << p.name;
				ASSERT_LT(p.vertices.size(), 65536u);
				ASSERT_FALSE(p.index.empty());
				for (const FamModel::Vertex &v : p.vertices)
				{
					const float n = v.normal[0] * v.normal[0] + v.normal[1] * v.normal[1] + v.normal[2] * v.normal[2];
					ASSERT_NEAR(n, 1.0f, 0.01f) << p.name;
					if (p.surface == FamModel::Skin || p.surface == FamModel::Light)
						ASSERT_TRUE(v.uv[0] > 0.0f && v.uv[0] < 1.0f && v.uv[1] > 0.0f && v.uv[1] < 1.0f) << p.name;
					// What found no room lies in the corner; round every face there is a margin of four points.
					if (look.wear == FamModel::Whole && (p.surface == FamModel::Skin || p.surface == FamModel::Light))
						ASSERT_TRUE(std::min(v.uv[0], v.uv[1]) * painted > 3.9f && std::max(v.uv[0], v.uv[1]) * painted < painted - 3.9f) << p.name;
				}
				for (size_t i = 0; i + 2 < p.index.size(); i += 3)
				{
					float u[3], v[3];
					const FamModel::Vertex *a = &p.vertices.at(p.index[i]), *b = &p.vertices.at(p.index[i + 1]), *c = &p.vertices.at(p.index[i + 2]);
					for (int k = 0; k < 3; ++k)
					{
						ASSERT_TRUE(std::isfinite(a->position[k]));
						u[k] = b->position[k] - a->position[k];
						v[k] = c->position[k] - a->position[k];
					}
					const float n[3] = { u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0] };
					const float size = std::sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
					float facing = 0.0f;
					for (int k = 0; k < 3; ++k)
						facing += n[k] * (a->normal[k] + b->normal[k] + c->normal[k]) / 3.0f;
					area += size;
					inside += facing < -0.2f * size ? size : 0.0f;
					wrong += p.surface != FamModel::Leaves && (n[0] * a->normal[0] + n[1] * a->normal[1] + n[2] * a->normal[2] < -1e-5f) ? 1u : 0u;
					++triangles;
				}
			}
			EXPECT_LT(triangles, column ? 60000u : !FamModel::isStructure(design) ? 13000u : look.wear == FamModel::Whole ? 22500u : 45000u);
			if (FamModel::isSoldier(design)) // all of him is one mesh
			{
				EXPECT_TRUE((all < 65536u && triangles <= 20000u) || column); // a column goes into several
				EXPECT_LT(inside, 0.005f * area); // cloth is laid in folds: a sliver may turn over
			}
			else
				EXPECT_LE(wrong, triangles / 200u);
		}
}

// The lighter soldiers for a view from afar: in a ball whose picture has a seam, and in one of ours.
TEST(FamModel, FewerTrianglesKeepTheShape)
{
	using Place = std::array<float, 3>;
	const auto check = [](const std::vector<Place> &places, const std::vector<uint32_t> &index, size_t target, float slack, bool closed) {
		const std::vector<uint32_t> few = FamSimplify::fewer(places, index, target);
		ASSERT_EQ(few.size() % 3u, 0u);
		EXPECT_LE(few.size() / 3u, target + target / 5u);
		EXPECT_EQ(few, FamSimplify::fewer(places, index, target)); // always the same
		float low[2][3], high[2][3];
		const std::vector<uint32_t> *const both[2] = { &index, &few };
		for (int which = 0; which < 2; ++which)
			for (int k = 0; k < 3; ++k)
			{
				low[which][k] = 1e9f;
				high[which][k] = -1e9f;
				for (const uint32_t i : *both[which])
				{
					ASSERT_LT(i, places.size());
					low[which][k] = std::min(low[which][k], places[i][k]);
					high[which][k] = std::max(high[which][k], places[i][k]);
				}
			}
		for (int k = 0; k < 3; ++k)
		{
			EXPECT_NEAR(low[0][k], low[1][k], slack);
			EXPECT_NEAR(high[0][k], high[1][k], slack);
		}
		std::map<std::pair<Place, Place>, int> sides; // each side has one that goes the other way: no holes
		for (size_t i = 0; i < few.size(); ++i)
			++sides[{ places[few[i]], places[few[i % 3u == 2u ? i - 2u : i + 1u]] }];
		for (const auto &[side, count] : sides)
			if (closed)
				ASSERT_EQ(count, (sides.count({ side.second, side.first }) != 0 ? sides[{ side.second, side.first }] : 0));
	};
	std::vector<Place> ball;
	std::vector<uint32_t> index;
	const uint32_t rows = 24, columns = 32;
	for (uint32_t r = 0; r <= rows; ++r)
		for (uint32_t c = 0; c <= columns; ++c) // the last column lies on the first: a seam
		{
			const float up = 3.14159265f * static_cast<float>(r) / rows, round = 6.2831853f * static_cast<float>(c % columns) / columns;
			const float wide = r == 0 || r == rows ? 0.0f : std::sin(up);
			ball.push_back({ wide * std::cos(round), wide * std::sin(round), std::cos(up) });
			const uint32_t a = r * (columns + 1) + c;
			if (r < rows && c < columns)
				index.insert(index.end(), { a, a + columns + 1, a + columns + 2, a, a + columns + 2, a + 1 });
		}
	check(ball, index, 400, 0.04f, true);

	FamModel::Look look;
	const int ranger = FamModel::find("airngr_skn", look);
	ASSERT_GE(ranger, 0);
	std::vector<FamModel::Part> parts;
	FamModel::make(ranger, kBlue, look, 0.26f, parts);
	std::vector<Place> places;
	index.clear();
	for (const FamModel::Part &p : parts)
	{
		if (p.follows != nullptr)
			continue;
		std::map<std::array<float, 8>, uint32_t> seen; // as the game does: corners that are the same are one
		for (const uint32_t i : p.index)
		{
			const FamModel::Vertex &v = p.vertices[i];
			const auto found = seen.emplace(std::array<float, 8>{ v.position[0], v.position[1], v.position[2], v.normal[0], v.normal[1], v.normal[2], v.uv[0], v.uv[1] }, static_cast<uint32_t>(places.size()));
			if (found.second)
				places.push_back({ v.position[0], v.position[1], v.position[2] });
			index.push_back(found.first->second);
		}
	}
	check(places, index, 3600, 0.5f, false);
}

// Ours are made from the game's: finer, but what stands on them must not float or sink.
TEST(FamModel, MountainsKeepTheirShape)
{
	const auto high = [](float x, float y) { return 90.0f * std::exp(-(x * x + y * y) / 40000.0f) + 12.0f * std::sin(x * 0.03f) * std::cos(y * 0.025f); };
	FamModel::Original hill{ "AVMNT00", {}, {} }, tree{ "TREE_01", {}, {} }, marker{ "BOX01", { 0, 0, 0, 9, 0, 0, 0, 9, 0 }, { 0, 1, 2 } };
	const int n = 20;
	for (int j = 0; j <= n; ++j)
		for (int i = 0; i <= n; ++i)
		{
			const float x = static_cast<float>(i - n / 2) * 40.0f, y = static_cast<float>(j - n / 2) * 40.0f;
			hill.position.insert(hill.position.end(), { x, y, high(x, y) });
			const uint32_t a = static_cast<uint32_t>(j * (n + 1) + i), w = static_cast<uint32_t>(n + 1);
			if (i < n && j < n)
				hill.index.insert(hill.index.end(), { a, a + 1u, a + w + 1u, a, a + w + 1u, a + w });
		}
	const float top = high(0.0f, 0.0f);
	tree.position = { -6.0f, -6.0f, top, 6.0f, 6.0f, top, 0.0f, 0.0f, top + 25.0f };
	tree.index = { 0u, 1u, 2u };
	std::vector<FamModel::Part> parts;
	FamModel::remake({ hill, tree, marker }, parts);
	ASSERT_EQ(parts.size(), 2u); // not the marker
	EXPECT_EQ(parts[0].surface, FamModel::Rock);
	EXPECT_EQ(parts[1].surface, FamModel::Leaves);
	EXPECT_STREQ(parts[1].follows, "TREE_01");
	EXPECT_GT(parts[0].index.size() / 3u, 35000u);
	size_t wrong = 0;
	for (const FamModel::Vertex &v : parts[0].vertices)
	{
		const float off = v.position[2] - high(v.position[0], v.position[1]);
		EXPECT_LT(std::fabs(off), 14.0f);
		if (std::hypot(v.position[0], v.position[1]) < 8.0f)
			EXPECT_LT(std::fabs(off), 1.6f);
		ASSERT_NEAR(v.normal[0] * v.normal[0] + v.normal[1] * v.normal[1] + v.normal[2] * v.normal[2], 1.0f, 0.01f);
	}
	for (uint16_t i : parts[0].index)
		ASSERT_LT(i, parts[0].vertices.size());
	for (size_t i = 0; i + 2 < parts[0].index.size(); i += 3)
	{
		const FamModel::Vertex &a = parts[0].vertices[parts[0].index[i]], &b = parts[0].vertices[parts[0].index[i + 1]], &c = parts[0].vertices[parts[0].index[i + 2]];
		wrong += (b.position[0] - a.position[0]) * (c.position[1] - a.position[1]) - (b.position[1] - a.position[1]) * (c.position[0] - a.position[0]) <= 0.0f ? 1u : 0u;
	}
	EXPECT_LT(wrong, parts[0].index.size() / 300u); // it folds over nowhere
}

// They stand in for the game's: as long, wide and high as those are (measured from those in play).
TEST(FamModel, AreAsLargeAsTheOnesTheyStandInFor)
{
	const struct { const char *name; float lo[3], hi[3]; } known[] = {
		{ "avleopard", { -15.3f, -8.6f, 0.0f }, { 29.1f, 8.7f, 10.8f } },
		{ "avpaladin", { -16.5f, -10.5f, 0.0f }, { 31.8f, 10.5f, 16.7f } },
		{ "avhummer", { -10.9f, -8.5f, 0.0f }, { 14.4f, 8.5f, 17.3f } },
		{ "avambulance", { -12.7f, -8.5f, 0.0f }, { 14.4f, 8.5f, 12.8f } },
		{ "avtomahawk", { -12.3f, -7.6f, 0.0f }, { 13.9f, 9.1f, 14.5f } },
		{ "avthundrblt", { -14.2f, -9.1f, 0.0f }, { 14.5f, 7.5f, 17.8f } },
		{ "avconstdoz_a", { -20.3f, -10.0f, 0.0f }, { 20.6f, 10.0f, 16.0f } },
		{ "avbattledr", { -3.9f, -3.9f, 0.9f }, { 6.8f, 3.9f, 10.2f } },
		{ "avscoutdr", { -5.8f, -6.4f, 0.1f }, { 4.6f, 6.4f, 2.4f } },
		{ "avbattlesh", { -168.9f, -28.8f, 0.2f }, { 172.7f, 16.5f, 116.9f } },
		{ "avbattship", { -168.9f, -28.8f, 0.2f }, { 172.7f, 16.5f, 116.9f } },
		{ "avamphib", { -38.0f, -24.4f, -0.3f }, { 32.9f, 24.4f, 22.6f } }, // (shown at 0.7 of that)
		{ "avhelldrone", { -4.9f, -6.9f, -0.8f }, { 4.9f, 6.9f, 2.2f } },
		// China, the GLA and those of no side.
		{ "nvbtmstr", { -13.4f, -8.5f, 0.0f }, { 24.7f, 8.5f, 16.4f } },
		{ "nvovrlrd", { -24.0f, -11.8f, 0.0f }, { 32.3f, 11.8f, 21.6f } },
		{ "nvovrlrdt", { -23.7f, -13.0f, 0.0f }, { 32.3f, 13.0f, 34.4f } },
		{ "nvgatttank", { -15.3f, -9.5f, 0.0f }, { 14.8f, 9.5f, 19.9f } },
		{ "nvdragon", { -11.1f, -11.0f, 0.0f }, { 14.8f, 11.0f, 15.4f } },
		{ "nvinferno", { -16.9f, -9.2f, 0.0f }, { 32.8f, 9.2f, 22.5f } },
		{ "nvtcrawler", { -22.5f, -9.2f, 0.0f }, { 22.2f, 9.2f, 14.5f } },
		{ "nvbanshee", { -15.1f, -9.9f, 0.0f }, { 12.0f, 9.9f, 18.4f } },
		{ "nvnukecn", { -30.3f, -13.0f, 0.2f }, { 30.8f, 13.0f, 35.3f } },
		{ "nvssupplytk", { -17.2f, -7.9f, 0.1f }, { 17.3f, 7.9f, 15.8f } },
		{ "nvconstdoz_a", { -19.8f, -9.5f, 0.1f }, { 19.6f, 9.5f, 18.7f } },
		{ "nvloutpost", { -19.4f, -6.1f, 0.1f }, { 19.1f, 6.1f, 17.5f } },
		{ "nvmig", { -15.6f, -11.6f, 0.2f }, { 17.3f, 11.6f, 6.7f } },
		{ "nvhelix", { -43.9f, -15.6f, -0.6f }, { 28.6f, 15.6f, 24.3f } },
		{ "nvcbomber", { -68.6f, -65.2f, 0.1f }, { 52.6f, 64.4f, 25.0f } },
		{ "nbconyard", { -59.9f, -64.4f, 0.0f }, { 60.8f, 62.4f, 54.2f } },
		{ "nbbarracks", { -38.5f, -46.3f, 0.0f }, { 38.5f, 46.3f, 42.0f } },
		{ "nbwarfact", { -49.5f, -63.8f, 0.0f }, { 56.0f, 65.9f, 45.5f } },
		{ "nbairfield", { -85.6f, -71.2f, -0.6f }, { 82.9f, 81.4f, 74.4f } },
		{ "nbpwrplant", { -26.4f, -35.0f, -0.4f }, { 27.2f, 27.0f, 39.4f } },
		{ "nbsupcent", { -51.0f, -46.4f, -0.4f }, { 52.0f, 47.6f, 26.3f } },
		{ "nbintcnt", { -45.8f, -45.4f, 0.0f }, { 46.5f, 44.4f, 42.6f } },
		{ "nbpcenter", { -37.5f, -58.2f, -0.4f }, { 45.0f, 69.6f, 65.1f } },
		{ "nbnmissle", { -47.6f, -57.4f, 0.0f }, { 46.4f, 57.2f, 42.2f } },
		{ "nbgattling", { -9.8f, -9.3f, -0.1f }, { 10.7f, 9.3f, 16.1f } },
		{ "uvlitetank", { -14.6f, -8.5f, 0.0f }, { 14.5f, 8.5f, 16.9f } },
		{ "uvmarauder", { -17.6f, -11.1f, 0.0f }, { 38.8f, 11.1f, 16.0f } },
		{ "uvquadcann", { -17.1f, -8.2f, 0.0f }, { 20.0f, 8.2f, 22.8f } },
		{ "uvscudlchr", { -26.1f, -8.2f, -0.0f }, { 29.8f, 8.2f, 17.0f } },
		{ "uvrockbug", { -11.1f, -6.7f, 0.1f }, { 10.8f, 6.7f, 16.1f } },
		{ "uvtoxintrk", { -13.4f, -8.7f, 0.0f }, { 12.8f, 8.7f, 19.5f } },
		{ "uvtechtrck", { -17.9f, -6.0f, 0.0f }, { 19.2f, 6.0f, 9.8f } },
		{ "uvcombike", { -8.6f, -5.2f, 0.2f }, { 12.2f, 4.4f, 13.4f } },
		{ "uvradarvan", { -15.4f, -6.4f, -0.0f }, { 15.4f, 6.4f, 26.2f } },
		{ "uvbmbtruk", { -21.1f, -7.9f, 0.1f }, { 20.6f, 7.9f, 15.9f } },
		{ "ubcmdhq", { -49.3f, -57.3f, -0.4f }, { 67.4f, 58.4f, 67.6f } },
		{ "ubbarracks", { -36.7f, -43.3f, -0.3f }, { 39.1f, 43.5f, 37.4f } },
		{ "ubarmdeal", { -40.7f, -55.8f, -0.3f }, { 41.2f, 57.9f, 31.0f } },
		{ "ubblackmkt", { -34.4f, -34.6f, 0.0f }, { 35.0f, 35.2f, 53.8f } },
		{ "ubsupply", { -31.7f, -42.0f, -0.6f }, { 41.2f, 41.7f, 43.8f } },
		{ "ubpalace", { -41.7f, -55.7f, -0.3f }, { 40.9f, 55.7f, 42.4f } },
		{ "ubscudstrm", { -69.8f, -62.2f, -13.0f }, { 71.2f, 55.6f, 49.2f } },
		{ "ubstingers", { -36.2f, -37.1f, -1.0f }, { 36.2f, 37.5f, 26.6f } },
		{ "ubundtunn", { -30.0f, -28.2f, -1.0f }, { 29.8f, 28.3f, 21.3f } },
		{ "zboderrick", { -22.9f, -22.0f, -8.6f }, { 22.9f, 22.0f, 49.5f } },
		{ "zbartplat", { -23.2f, -23.3f, 0.0f }, { 27.2f, 23.2f, 38.3f } },
		{ "cvamblnce", { -14.8f, -6.5f, 0.0f }, { 14.8f, 6.5f, 12.9f } },
		{ "cvpolicecar2", { -12.8f, -5.5f, 0.0f }, { 12.8f, 5.5f, 9.3f } },
		{ "cvjunk", { -41.0f, -12.5f, 1.0f }, { 41.4f, 12.5f, 69.2f } },
		{ "avptboat", { -43.6f, -11.4f, -4.3f }, { 48.0f, 11.4f, 35.9f } },
	};
	for (const auto &k : known)
	{
		FamModel::Look look;
		look.wear = FamModel::Burnt;
		const int design = FamModel::find(k.name, look);
		ASSERT_GE(design, 0) << k.name;
		EXPECT_EQ(look.wear, FamModel::Whole);
		std::vector<FamModel::Part> parts;
		FamModel::make(design, kBlue, look, 0.26f, parts);
		float lo[3] = { 1e9f, 1e9f, 1e9f }, hi[3] = { -1e9f, -1e9f, -1e9f };
		for (const FamModel::Part &p : parts)
			for (const FamModel::Vertex &v : p.vertices)
				for (int e = 0; e < 3; ++e)
				{
					lo[e] = std::min(lo[e], v.position[e]);
					hi[e] = std::max(hi[e], v.position[e]);
				}
		for (int e = 0; e < 3; ++e)
		{
			EXPECT_NEAR(lo[e], k.lo[e], 0.9f) << k.name << " axis " << e;
			EXPECT_NEAR(hi[e], k.hi[e], e == 2 ? 5.0f : 0.9f) << k.name << " axis " << e; // aerials stand higher
		}
	}
}

TEST(FamModel, IsFoundByTheNameOfTheGamesModel)
{
	FamModel::Look look;
	EXPECT_EQ(FamModel::find("PTMaple01", look), -1); // woods are made elsewhere
	const int palm = FamModel::find("PTPalm01", look);
	ASSERT_GE(palm, 0);
	EXPECT_TRUE(FamModel::isTree(palm));
	EXPECT_EQ(FamModel::find("", look), -1);
	EXPECT_EQ(FamModel::find(nullptr, look), -1);
	const int paladin = FamModel::find("AVPaladin", look);
	ASSERT_GE(paladin, 0);
	EXPECT_EQ(FamModel::find("avpaladin_d", look), paladin);
	EXPECT_EQ(look.wear, FamModel::Damaged);
	EXPECT_EQ(FamModel::find("AVPALADIN_D1", look), paladin);
	EXPECT_EQ(look.wear, FamModel::Burnt);
	// A structure's name says its state, the weather and the hour.
	const int barracks = FamModel::find("abbarracks", look);
	ASSERT_GE(barracks, 0);
	EXPECT_TRUE(FamModel::isStructure(barracks));
	EXPECT_EQ(FamModel::find("ABBarracks_ESN", look), barracks);
	EXPECT_TRUE(look.wear == FamModel::Ruined && look.snow && look.dark);
	EXPECT_EQ(FamModel::find("abbarracks_n", look), barracks);
	EXPECT_TRUE(look.wear == FamModel::Whole && !look.snow && look.dark);
	// The battleship's says it as a vehicle's does.
	const int ship = FamModel::find("AVBattleSh", look);
	ASSERT_GE(ship, 0);
	EXPECT_EQ(FamModel::find("avbattlesh_d", look), ship);
	EXPECT_EQ(look.wear, FamModel::Damaged);
	EXPECT_EQ(FamModel::find("avbattlesh_d1", look), ship);
	EXPECT_EQ(look.wear, FamModel::Burnt);
	// Every side has its own, and so do the towns.
	for (const char *name : { "NVBtmStr_D", "nbconyard_ds", "uvlitetank_d", "ubscudstrm_n", "cbnhotel01_g", "zboderrick_d" })
		EXPECT_GE(FamModel::find(name, look), 0) << name;
	const int ranger = FamModel::find("AIRngr_SKN", look);
	ASSERT_GE(ranger, 0);
	EXPECT_TRUE(FamModel::isSoldier(ranger) && look.wear == FamModel::Whole && !look.dark);
	EXPECT_EQ(FamModel::find("airngr_f_skn", look), ranger);
}

TEST(FamModel, WearKeepsThePlacesOnTheSkin)
{
	for (int design = 0; design < FamModel::count(); ++design)
	{
		SCOPED_TRACE(FamModel::name(design));
		// (Theirs have broken edges of their own, and rubble. So have walls, crates and the like.)
		if (FamModel::isStructure(design) || std::string(FamModel::name(design)).compare(0, 2, "pm") == 0)
			continue;
		std::vector<FamModel::Part> whole, worn;
		FamModel::make(design, kBlue, {}, 0.26f, whole);
		std::set<std::pair<int, int>> places;
		for (const FamModel::Part &p : whole)
			if (p.surface == FamModel::Skin)
				for (const FamModel::Vertex &v : p.vertices)
					places.insert({ static_cast<int>(std::lround(v.uv[0] * 2048.0f)), static_cast<int>(std::lround(v.uv[1] * 2048.0f)) });
		for (FamModel::Wear wear : { FamModel::Damaged, FamModel::Burnt })
		{
			FamModel::Look look;
			look.wear = wear;
			FamModel::make(design, kBlue, look, 0.26f, worn);
			size_t all = 0, off = 0;
			for (const FamModel::Part &p : worn)
				if (p.surface == FamModel::Skin)
					for (const FamModel::Vertex &v : p.vertices)
					{
						++all;
						const int x = static_cast<int>(std::lround(v.uv[0] * 2048.0f)), y = static_cast<int>(std::lround(v.uv[1] * 2048.0f));
						bool near = false;
						for (int i = -2; i <= 2 && !near; ++i)
							for (int j = -2; j <= 2 && !near; ++j)
								near = places.count({ x + i, y + j }) != 0;
						off += near ? 0u : 1u;
					}
			// A bent gun's may shift, and a wreck has more that is bent, sunken or torn off.
			// So have the junk's sails, which are torn where they were whole.
			const bool torn = wear == FamModel::Burnt || std::string(FamModel::name(design)) == "cvjunk";
			EXPECT_LE(off, torn ? all / 4u : all / 50u) << "wear " << int(wear);
		}
	}
}

TEST(FamModel, PicturesAreCompleteAndKeptOnDisk)
{
	FamModel::Look look;
	const int drone = FamModel::find("avscoutdr", look), ranger = FamModel::find("airngr_skn", look), wall = FamModel::find("absecwallx", look);
	ASSERT_TRUE(drone >= 0 && ranger >= 0 && wall >= 0);
	look.snow = true;
	const std::filesystem::path folder = std::filesystem::path(::testing::TempDir()) / "fam-model-test";
	std::filesystem::remove_all(folder);
	for (int picture : { FamModel::kTracks, FamModel::kLattice, FamModel::kLeaves, FamModel::kRock, FamModel::pictureOf(drone, {}), FamModel::pictureOf(ranger, {}), FamModel::pictureOf(wall, look) })
	{
		FamModel::Picture plain, p, q;
		FamModel::makePlainPicture(picture, plain);
		FamModel::makePicture(picture, p);
		ASSERT_EQ(p.size, plain.size);
		if (picture < 0)
			ASSERT_EQ(p.size, picture == FamModel::kTracks ? FamModel::kTrackPixels : picture == FamModel::kRock ? FamModel::kRockPixels : FamModel::kLatticePixels);
		ASSERT_EQ(size_t(1) << (p.color.size() - 1u), p.size);          // down to one pixel
		ASSERT_EQ(size_t(1) << (p.material.size() - 1u), p.materialSize);
		for (const auto &[levels, size] : { std::pair(&p.color, p.size), std::pair(&p.material, p.materialSize) })
			for (size_t l = 0; l < levels->size(); ++l)
			{
				const std::vector<uint8_t> &level = (*levels)[l];
				const size_t blocks = (std::max<size_t>(size >> l, 1u) + 3u) / 4u;
				ASSERT_EQ(level.size(), blocks * blocks * 16u);
				for (size_t b = 0; b < level.size(); b += 16u)
					ASSERT_EQ(level[b] & 127u, 64u); // every block of the one kind it writes
			}
		// The same every time, so every player sees the same.
		FamModel::makePicture(picture, q);
		EXPECT_TRUE(p.color == q.color && p.material == q.material);

		const std::string at = folder.string();
		EXPECT_FALSE(FamModel::hasPicture(at.c_str(), picture));
		EXPECT_FALSE(FamModel::loadPicture(at.c_str(), picture, q));
		if (!FamModel::savePicture(at.c_str(), picture, p))
			GTEST_SKIP() << "built without zlib";
		EXPECT_TRUE(FamModel::hasPicture(at.c_str(), picture));
		FamModel::Picture r;
		ASSERT_TRUE(FamModel::loadPicture(at.c_str(), picture, r));
		EXPECT_TRUE(r.size == p.size && r.materialSize == p.materialSize && r.color == p.color && r.material == p.material);
		// A card with less memory gets the smaller levels of the very same picture, of the size foretold.
		for (const uint32_t most : { 4096u, 512u, 256u })
		{
			q = p;
			FamModel::shrink(q, most);
			EXPECT_EQ(q.size, std::min(p.size, most));
			EXPECT_EQ(q.materialSize, std::min(p.materialSize, most));
			EXPECT_TRUE(std::equal(q.color.rbegin(), q.color.rend(), p.color.rbegin()) && std::equal(q.material.rbegin(), q.material.rend(), p.material.rbegin()));
			double bytes = 0.0;
			for (const auto *levels : { &q.color, &q.material })
				for (const std::vector<uint8_t> &level : *levels)
					bytes += static_cast<double>(level.size());
			EXPECT_NEAR(static_cast<double>(FamModel::bytesOf(picture, most)) / bytes, 1.0, 0.01);
		}
		// One cut short is made anew, not shown.
		for (const auto &e : std::filesystem::directory_iterator(folder))
			std::filesystem::resize_file(e.path(), std::filesystem::file_size(e.path()) / 2u);
		EXPECT_FALSE(FamModel::loadPicture(at.c_str(), picture, r));
	}
	std::filesystem::remove_all(folder);
}

// The skins of everything a match can bring, all sides at once, stay a small part of a graphics card's memory: a new design
// that asks for more than can be seen does not get it.
TEST(FamModel, SkinsAreNoLargerThanCanBeSeen)
{
	double all = 0.0;
	for (int picture = 0; picture < FamModel::pictures(); ++picture)
		if (FamModel::isMadeAhead(picture))
			all += static_cast<double>(FamModel::bytesOf(picture, 8192u));
	EXPECT_LT(all, 1.25e9);
}

// A fence is seen through from near and from afar: its smaller pictures neither close nor vanish.
TEST(FamModel, FencesStayOpenFromAfar)
{
	FamModel::Picture p;
	FamModel::makePlainPicture(FamModel::kLattice, p);
	for (size_t l = 0; l < 6u; ++l)
	{
		const size_t n = p.size >> l;
		size_t seen = 0;
		for (size_t i = 0; i < n * n / 2u; ++i) // the upper half: chain link
			seen += p.color[l][i * 4u + 3u] >= 0x60u ? 1u : 0u;
		EXPECT_GT(seen, n * n / 2u / 5u) << "level " << l;
		EXPECT_LT(seen, n * n / 2u * 3u / 5u) << "level " << l;
	}
}

TEST(FamModel, SitsForTheMenus)
{
	const auto picture = [](int picture) {
		FamModel::Picture p;
		FamModel::makePlainPicture(picture, p);
		return p;
	};
	const FamModel::Picture tracks = picture(FamModel::kTracks), lattice = picture(FamModel::kLattice);
	FamModel::Sitting sitting;
	sitting.design = FamModel::find("AVPALADIN", sitting.look);
	ASSERT_GE(sitting.design, 0);
	sitting.side = FamModel::America;
	std::copy(kBlue, kBlue + 3, sitting.team);
	FamModel::Picture skin = picture(FamModel::pictureOf(sitting.design, sitting.look));
	std::vector<uint8_t> plain, again, packed, bare;
	ASSERT_TRUE(FamModel::makePortrait(sitting, skin, tracks, lattice, 1.25f, 128u, plain));
	ASSERT_EQ(plain.size(), 128u * 128u * 4u);
	// The same every time, and so on every machine.
	ASSERT_TRUE(FamModel::makePortrait(sitting, skin, tracks, lattice, 1.25f, 128u, again));
	EXPECT_TRUE(plain == again);
	// From the packed surface that is kept on disk as well: nearly the same.
	FamModel::Picture kept;
	FamModel::makePicture(FamModel::pictureOf(sitting.design, sitting.look), kept);
	ASSERT_TRUE(FamModel::makePortrait(sitting, kept, tracks, lattice, 1.25f, 128u, packed));
	double off = 0.0;
	for (size_t i = 0; i < plain.size(); ++i)
		off += std::abs(int(plain[i]) - int(packed[i]));
	EXPECT_LT(off / static_cast<double>(plain.size()), 3.0);
	// With only the parts that follow none of the game's.
	sitting.originals.push_back({ "NOTHING", true }); // hides all that follows a part of the game's model
	ASSERT_TRUE(FamModel::makePortrait(sitting, skin, tracks, lattice, 1.25f, 128u, bare));
	FamModel::Picture small;
	FamModel::packPortrait(plain, 128u, small);
	ASSERT_EQ(small.color.size(), 8u);
	EXPECT_EQ(small.color[0].size(), 32u * 32u * 16u);
	EXPECT_EQ(small.color[7].size(), 16u);
	EXPECT_TRUE(small.material.empty());
	// Nothing to go by: no picture, and no crash.
	EXPECT_FALSE(FamModel::makePortrait(sitting, FamModel::Picture(), tracks, lattice, 1.25f, 128u, bare));
	sitting.design = -1;
	EXPECT_FALSE(FamModel::makePortrait(sitting, skin, tracks, lattice, 1.25f, 128u, bare));
}
