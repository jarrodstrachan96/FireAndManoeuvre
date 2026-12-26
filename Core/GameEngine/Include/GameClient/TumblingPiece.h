/*
**	Fire & Manoeuvre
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

// FILE: TumblingPiece.h /////////////////////////////////////////////////////////
// Fire & Manoeuvre: a box that is thrown, bounces and comes to lie on the ground. For what is seen
// only: it must never touch anything that GameLogic knows of.
// GeneralsX @feature Jarrod Strachan 23/12/2026 Pieces of destroyed buildings and vehicles.
/////////////////////////////////////////////////////////////////////////////////
#pragma once

#include <algorithm>
#include <cmath>

struct TumblingPiece
{
	static constexpr float kGravity = 42.0f;	// units a second, each second
	static constexpr float kSlide = 0.55f;		// friction
	static constexpr float kBounce = 0.28f;

	float at[3] = {};							// its middle
	float turn[3][3] = { { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 } }; // its axes are the columns
	float half[3] = { 1, 1, 1 };
	float speed[3] = {}, spin[3] = {};			// units, and radians, a second
	float still = 0.0f, flying = 0.0f;
	bool resting = false;
	float hit = 0.0f;							// how hard it struck the ground in the last step

	// ground(x, y): the height there.
	template <class F> void step(float seconds, const F &ground)
	{
		hit = 0.0f;
		while (seconds > 1e-5f && !resting)
		{
			const float dt = std::min(seconds, 1.0f / 120.0f);
			seconds -= dt;
			move(dt, ground);
		}
	}

private:
	template <class F> void move(float dt, const F &ground)
	{
		flying += dt;
		speed[2] -= kGravity * dt;
		for (int k = 0; k < 3; ++k)
			at[k] += speed[k] * dt;
		rotate(dt);

		// As if its weight were all alike in every direction, which is near enough for rubble.
		const float inertia = std::max((half[0] * half[0] + half[1] * half[1] + half[2] * half[2]) * (2.0f / 9.0f), 0.02f);
		float deepest = 0.0f;
		int touching = 0;
		for (int c = 0; c < 8; ++c)
		{
			float r[3];
			for (int k = 0; k < 3; ++k)
				r[k] = turn[k][0] * (c & 1 ? half[0] : -half[0]) + turn[k][1] * (c & 2 ? half[1] : -half[1]) + turn[k][2] * (c & 4 ? half[2] : -half[2]);
			const float deep = ground(at[0] + r[0], at[1] + r[1]) - (at[2] + r[2]);
			if (deep <= -0.02f)
				continue;
			++touching;
			deepest = std::max(deepest, deep);
			const float v[3] = { speed[0] + spin[1] * r[2] - spin[2] * r[1], speed[1] + spin[2] * r[0] - spin[0] * r[2], speed[2] + spin[0] * r[1] - spin[1] * r[0] };
			if (v[2] >= 0.0f)
				continue;
			hit = std::max(hit, -v[2]);
			const float up = -v[2] * (v[2] < -7.0f ? 1.0f + kBounce : 1.0f) / (1.0f + (r[0] * r[0] + r[1] * r[1]) / inertia);
			const float along = std::sqrt(v[0] * v[0] + v[1] * v[1]);
			const float drag = along > 1e-4f ? std::min(kSlide * up, along / (1.0f + (r[0] * r[0] + r[1] * r[1] + r[2] * r[2]) / inertia)) / along : 0.0f;
			const float j[3] = { -v[0] * drag, -v[1] * drag, up };
			for (int k = 0; k < 3; ++k)
				speed[k] += j[k];
			spin[0] += (r[1] * j[2] - r[2] * j[1]) / inertia;
			spin[1] += (r[2] * j[0] - r[0] * j[2]) / inertia;
			spin[2] += (r[0] * j[1] - r[1] * j[0]) / inertia;
		}
		at[2] += deepest * 0.4f;
		if (touching > 0)
		{
			// Rubble grinds to a halt sooner than a perfect box would.
			const float calm = std::exp(-2.2f * dt);
			for (int k = 0; k < 3; ++k)
			{
				spin[k] *= calm;
				speed[k] *= k < 2 ? calm : 1.0f;
			}
		}
		const float moving = std::sqrt(speed[0] * speed[0] + speed[1] * speed[1] + speed[2] * speed[2]) + std::sqrt(spin[0] * spin[0] + spin[1] * spin[1] + spin[2] * spin[2]) * 1.5f;
		still = (touching > 0 && moving < 2.2f) ? still + dt : 0.0f;
		if (still > 0.3f || (flying > 9.0f && touching > 0))
		{
			resting = true;
			for (int k = 0; k < 3; ++k)
				speed[k] = spin[k] = 0.0f;
		}
	}

	void rotate(float dt)
	{
		const float rate = std::sqrt(spin[0] * spin[0] + spin[1] * spin[1] + spin[2] * spin[2]);
		if (rate < 1e-5f)
			return;
		if (rate > 18.0f)
			for (float &s : spin)
				s *= 18.0f / rate;
		const float a = std::min(rate, 18.0f) * dt, s = std::sin(a), c = std::cos(a), n[3] = { spin[0] / std::min(rate, 18.0f), spin[1] / std::min(rate, 18.0f), spin[2] / std::min(rate, 18.0f) };
		for (int k = 0; k < 3; ++k)
		{
			const float v[3] = { turn[0][k], turn[1][k], turn[2][k] };
			const float d = (n[0] * v[0] + n[1] * v[1] + n[2] * v[2]) * (1.0f - c);
			turn[0][k] = v[0] * c + (n[1] * v[2] - n[2] * v[1]) * s + n[0] * d;
			turn[1][k] = v[1] * c + (n[2] * v[0] - n[0] * v[2]) * s + n[1] * d;
			turn[2][k] = v[2] * c + (n[0] * v[1] - n[1] * v[0]) * s + n[2] * d;
		}
		// Square again, or the error of many small turns would stretch it.
		normal(0);
		const float d = turn[0][0] * turn[0][1] + turn[1][0] * turn[1][1] + turn[2][0] * turn[2][1];
		for (int k = 0; k < 3; ++k)
			turn[k][1] -= turn[k][0] * d;
		normal(1);
		turn[0][2] = turn[1][0] * turn[2][1] - turn[2][0] * turn[1][1];
		turn[1][2] = turn[2][0] * turn[0][1] - turn[0][0] * turn[2][1];
		turn[2][2] = turn[0][0] * turn[1][1] - turn[1][0] * turn[0][1];
	}
	void normal(int k)
	{
		const float l = std::max(std::sqrt(turn[0][k] * turn[0][k] + turn[1][k] * turn[1][k] + turn[2][k] * turn[2][k]), 1e-6f);
		for (int i = 0; i < 3; ++i)
			turn[i][k] /= l;
	}
};
