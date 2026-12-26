/* SPDX-License-Identifier: GPL-3.0-or-later */
#pragma once

#include "Common/GameCommon.h"
#include <cmath>

// GeneralsX @bugfix Codex 26/11/2026 Advance frame-based script easing in whole camera steps, retaining subframes.
inline Int takeScriptedCameraFrames(Real elapsedFrames, double &remainder)
{
	if (!(elapsedFrames > 0.0f))
		return 0;
	remainder += elapsedFrames;
	const Int steps = static_cast<Int>(remainder);
	remainder -= steps;
	return steps;
}

// GeneralsX @bugfix Codex 26/11/2026 Reverse and damp the camera shake once per authored frame.
inline bool isCameraShakeFrame(UnsignedInt frame)
{
	return frame % logicFramesFromBaseFrames(1) == 0;
}

// GeneralsX @bugfix Jarrod Strachan 23/12/2026 A camera shake as a quick sway that dies away, for pictures
// smoothed over several frames: five swings a second, spent in under half of one.
struct CameraSway
{
	static constexpr float kSwing = 31.4159f; // radians a second
	static constexpr float kFade = 10.0f;     // a second

	float x = 0.0f, y = 0.0f;
	float speedX = 0.0f, speedY = 0.0f;

	// A knock whose first swing reaches about (byX, byY). Several add up, but to no more than `most`.
	void knock(float byX, float byY, float most)
	{
		const float peakAt = std::atan(kSwing / kFade) / kSwing;
		const float reach = std::exp(-kFade * peakAt) * std::sin(kSwing * peakAt) / kSwing;
		speedX += byX / reach;
		speedY += byY / reach;
		const float speed = std::sqrt(speedX * speedX + speedY * speedY), fastest = most / reach;
		if (speed > fastest && speed > 0.0f)
		{
			speedX *= fastest / speed;
			speedY *= fastest / speed;
		}
	}

	void step(float seconds)
	{
		const float fade = std::exp(-kFade * seconds), c = std::cos(kSwing * seconds), s = std::sin(kSwing * seconds);
		const auto axis = [&](float &at, float &speed) {
			const float was = at;
			at = fade * (was * c + (speed + kFade * was) / kSwing * s);
			speed = fade * (speed * c - (kFade * speed + (kFade * kFade + kSwing * kSwing) * was) / kSwing * s);
		};
		axis(x, speedX);
		axis(y, speedY);
		constexpr float kSpent = 0.05f; // world units: a fraction of a pixel
		if (std::sqrt(x * x + y * y) < kSpent && std::sqrt(speedX * speedX + speedY * speedY) < kSpent * kSwing)
		{
			*this = CameraSway();
		}
	}

	bool active() const { return x != 0.0f || y != 0.0f || speedX != 0.0f || speedY != 0.0f; }
};
