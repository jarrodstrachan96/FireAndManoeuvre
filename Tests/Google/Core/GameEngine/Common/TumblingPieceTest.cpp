// Fire & Manoeuvre: pieces of destroyed things fall and come to rest (TumblingPiece).
#include <gtest/gtest.h>

#include "GameClient/TumblingPiece.h"

namespace
{
const auto kFlat = [](float, float) { return 5.0f; };
float lowest(const TumblingPiece &p)
{
	float reach = 0.0f;
	for (int k = 0; k < 3; ++k)
		reach += std::fabs(p.turn[2][k]) * p.half[k];
	return p.at[2] - reach;
}
}

TEST(TumblingPiece, ComesToLieOnTheGround)
{
	for (int n = 0; n < 60; ++n)
		for (const float frame : { 1.0f / 30.0f, 1.0f / 60.0f, 1.0f / 144.0f })
		{
			SCOPED_TRACE(n);
			TumblingPiece p;
			p.at[2] = 8.0f + static_cast<float>(n);
			p.half[0] = 0.4f + static_cast<float>(n % 7); p.half[1] = 0.5f + static_cast<float>(n % 5); p.half[2] = 0.3f + static_cast<float>(n % 3);
			p.speed[0] = static_cast<float>(n % 11) * 3.0f - 15.0f; p.speed[2] = static_cast<float>(n % 9) * 4.0f;
			p.spin[0] = static_cast<float>(n % 13) - 6.0f; p.spin[1] = static_cast<float>(n % 4) - 2.0f;
			float t = 0.0f;
			while (!p.resting && t < 15.0f)
			{
				p.step(frame, kFlat);
				t += frame;
				ASSERT_TRUE(std::isfinite(p.at[0]) && std::isfinite(p.at[2]) && std::isfinite(p.turn[0][0]));
				ASSERT_LT(p.at[2], 120.0f); // never thrown up by the ground
			}
			EXPECT_TRUE(p.resting);
			EXPECT_LT(t, 10.5f);
			EXPECT_NEAR(lowest(p), 5.0f, 0.35f); // on it, neither sunk in nor above it
			for (int a = 0; a < 3; ++a) // still a box, not stretched
				for (int b = 0; b < 3; ++b)
					EXPECT_NEAR(p.turn[0][a] * p.turn[0][b] + p.turn[1][a] * p.turn[1][b] + p.turn[2][a] * p.turn[2][b], a == b ? 1.0f : 0.0f, 1e-3f);
		}
}

TEST(TumblingPiece, SlabsLieDownFlat)
{
	TumblingPiece p;
	p.at[2] = 20.0f;
	p.half[0] = 6.0f; p.half[1] = 0.3f; p.half[2] = 5.0f; // a wall, standing
	p.spin[0] = 1.5f;
	for (int i = 0; i < 1200 && !p.resting; ++i)
		p.step(1.0f / 60.0f, kFlat);
	EXPECT_TRUE(p.resting);
	EXPECT_GT(std::fabs(p.turn[2][1]), 0.95f); // its thin side is up
}
