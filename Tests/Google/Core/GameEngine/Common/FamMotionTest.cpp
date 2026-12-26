// Fire & Manoeuvre: what is drawn between two logic frames moves at an even pace (FamMotion, FramePacer).
#include <gtest/gtest.h>

#include "Common/FramePacer.h"
#include "GameClient/FamMotion.h"

#include <cmath>
#include <cstdlib>
#include <vector>

namespace
{
constexpr float kSpeed = 40.0f;

// Drives straight on for some seconds, and gives where it was drawn in each picture.
std::vector<float> drive(float logicRate, float pictureRate)
{
	FamMotion::Mover mover;
	const float due = logicRate / pictureRate;
	float clock = 0.0f, phase = 1.0f, x = 0.0f;
	UnsignedInt frame = 100;
	std::vector<float> drawn;
	for (int picture = 0; picture < static_cast<int>(pictureRate * 4.0f); ++picture)
	{
		Matrix3D place(true);
		place.Set_Translation(Vector3(x, 50.0f, 10.0f));
		mover.between(place, frame, phase);
		drawn.push_back(place.Get_Translation().X);

		UnsignedInt done = 0;
		for (clock += due; clock >= 1.0f; clock -= 1.0f, ++done)
			x += kSpeed / logicRate;
		frame += done;
		phase = FramePacer::stepMotionPhase(phase, due, done);
	}
	return drawn;
}
}

TEST(FamMotion, KeepsAnEvenPace)
{
	for (const float logicRate : { 30.0f, 60.0f })
		for (const float pictureRate : { 30.0f, 45.0f, 60.0f, 75.0f, 100.0f, 120.0f, 144.0f, 240.0f })
		{
			SCOPED_TRACE(logicRate);
			SCOPED_TRACE(pictureRate);
			const std::vector<float> drawn = drive(logicRate, pictureRate);
			for (size_t n = static_cast<size_t>(pictureRate); n < drawn.size(); ++n)
				ASSERT_NEAR((drawn[n] - drawn[n - 1]) * pictureRate, kSpeed, 0.5f);
		}
}

TEST(FamMotion, IsWhereTheGameHasItWhenItStands)
{
	FamMotion::Mover mover;
	Matrix3D place(true);
	for (UnsignedInt frame = 1; frame < 5; ++frame)
	{
		place.Set_Translation(Vector3(300.0f, 200.0f, 10.0f));
		mover.between(place, frame, 0.3f);
	}
	EXPECT_FLOAT_EQ(place.Get_Translation().X, 300.0f);
	EXPECT_FLOAT_EQ(mover.ahead().Length(), 0.0f);
}

TEST(FamMotion, DoesNotGlideAcrossTheMap)
{
	FamMotion::Mover mover;
	Matrix3D place(true);
	mover.between(place, 1, 1.0f);
	place.Set_Translation(Vector3(2000.0f, 0.0f, 0.0f));
	mover.between(place, 2, 0.5f);
	EXPECT_FLOAT_EQ(place.Get_Translation().X, 2000.0f);
}

TEST(FamMotion, PhaseStaysBetweenTheFrames)
{
	float phase = 1.0f;
	srand(7);
	for (int n = 0; n < 5000; ++n)
	{
		phase = FramePacer::stepMotionPhase(phase, static_cast<float>(rand() % 300) / 100.0f, static_cast<UnsignedInt>(rand() % 3));
		ASSERT_GE(phase, 0.0f);
		ASSERT_LE(phase, 1.0f);
	}
	EXPECT_FLOAT_EQ(FramePacer::stepMotionPhase(0.2f, 0.5f, 100000), 1.0f); // another match
}
