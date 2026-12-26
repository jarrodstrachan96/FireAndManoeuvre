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

// FILE: FamMotion.cpp ///////////////////////////////////////////////////////////
// Fire & Manoeuvre: how a whole thing moves over the map; see FamMotion.h.
/////////////////////////////////////////////////////////////////////////////////

// GeneralsX @feature Jarrod Strachan 25/12/2026 Vehicles and aircraft move without steps, and lean.
#include "PreRTS.h"

#include "GameClient/FamMotion.h"

#include "Common/FramePacer.h"
#include "Common/KindOf.h"
#include "Common/ThingTemplate.h"
#include "GameClient/Drawable.h"
#include "GameLogic/GameLogic.h"
#include "GameLogic/Locomotor.h"
#include "GameLogic/Object.h"
#include "WW3D2/ww3d.h"

#include <algorithm>
#include <cmath>

namespace FamMotion
{
namespace
{

const Real TOO_FAR = 60.0f; // in one step of GameLogic: it was put there

Vector3 unit(const Vector3 &v)
{
	const Real l = sqrtf(v.X * v.X + v.Y * v.Y + v.Z * v.Z);
	return l > 1e-6f ? v * (1.0f / l) : v;
}
Real dot(const Vector3 &a, const Vector3 &b) { return a.X * b.X + a.Y * b.Y + a.Z * b.Z; }
Real towards(Real from, Real to, Real seconds, Real within) { return from + (to - from) * (1.0f - expf(-seconds / within)); }

// FALSE: nobody goes there like that.
Bool onTheWay(const Matrix3D &from, const Matrix3D &to, Real t, Matrix3D &out)
{
	const Vector3 go = to.Get_Translation() - from.Get_Translation();
	const Vector3 x0 = from.Get_X_Vector(), x1 = to.Get_X_Vector(), z0 = from.Get_Z_Vector(), z1 = to.Get_Z_Vector();
	if (dot(go, go) > TOO_FAR * TOO_FAR || dot(x0, x1) < 0.2f || dot(z0, z1) < 0.2f)
		return FALSE;
	const Vector3 x = unit(x0 + (x1 - x0) * t);
	Vector3 z = z0 + (z1 - z0) * t;
	z = unit(z - x * dot(x, z));
	Vector3 y;
	Vector3::Cross_Product(z, x, &y);
	out.Set(x, y, z, from.Get_Translation() + go * t);
	return TRUE;
}

} // namespace

void Mover::between(const Drawable &draw, Matrix3D &place)
{
	if (draw.getObject() != nullptr && !draw.isKindOf(KINDOF_IMMOBILE))
		between(place, TheGameLogic->getFrame(), TheFramePacer->getMotionPhase());
}

void Mover::between(Matrix3D &place, UnsignedInt frame, Real phase)
{
	m_ahead.Set(0.0f, 0.0f, 0.0f);
	const UnsignedInt frames = frame - m_frame;
	m_frame = frame;
	if (!m_placed || frames > 8) // it has not been drawn for a while
	{
		m_from = m_to = place;
		m_placed = TRUE;
		return;
	}
	if (frames > 0)
	{
		// Where it was one frame ago is known only if none was left out.
		const Real skipped = Real(frames - 1) / Real(frames);
		if (!onTheWay(m_to, place, skipped, m_from))
			m_from = place;
	}
	m_to = place;
	Matrix3D drawn;
	if (phase < 1.0f && onTheWay(m_from, m_to, std::max(phase, 0.0f), drawn))
	{
		m_ahead = drawn.Get_Translation() - m_to.Get_Translation();
		place = drawn;
	}
}

void Mover::lean(const Drawable &draw, const Locomotor *legs, Matrix3D &place)
{
	const Object *obj = draw.getObject();
	if (obj == nullptr || legs == nullptr || draw.isKindOf(KINDOF_IMMOBILE))
		return;
	Kind kind;
	switch (legs->getAppearance())
	{
		case LOCO_TREADS:				kind = TRACKS; break;
		case LOCO_WHEELS_FOUR:	kind = WHEELS; break;
		case LOCO_HOVER:				kind = HOVERS; break;
		case LOCO_WINGS:				kind = WINGS; break;
		default:								return;
	}
	const Bool airborne = kind >= HOVERS && !obj->isEffectivelyDead() && obj->isSignificantlyAboveTerrain();
	lean(place, kind, airborne, UnsignedInt(draw.getID()), WW3D::Get_Logic_Time_Milliseconds());
}

void Mover::lean(Matrix3D &place, Kind kind, Bool airborne, UnsignedInt id, UnsignedInt now)
{
	const Vector3 at = place.Get_Translation();
	const Real heading = atan2f(place[1][0], place[0][0]);
	const Int gone = Int(now - m_drawn);
	const Vector3 went = at - m_was;
	if (!m_begun || gone < 0 || gone > 400 || dot(went, went) > 200.0f * 200.0f)
	{
		m_begun = TRUE;
		m_speed = m_gain = m_turning = m_pitch = m_pitchRate = m_roll = m_rollRate = 0.0f;
		m_drawn = now;
		m_was = at;
		m_heading = heading;
	}
	if (gone > 0 && m_drawn != now)
	{
		const Real dt = gone * 0.001f;
		Real turn = heading - m_heading;
		turn -= TWO_PI * floorf(turn / TWO_PI + 0.5f);
		const Real speed = (went.X * cosf(heading) + went.Y * sinf(heading)) / dt, before = m_speed;
		m_speed = towards(m_speed, speed, dt, 0.08f);
		m_gain = towards(m_gain, (m_speed - before) / dt, dt, 0.08f);
		m_turning = towards(m_turning, turn / dt, dt, 0.10f);
		m_afloat = towards(m_afloat, airborne ? 1.0f : 0.0f, dt, 0.8f);
		m_drawn = now;
		m_was = at;
		m_heading = heading;

		// To its left is up in m_roll. On the ground its weight goes on, and the body leans out of the turn; in the air it leans into it.
		Real pitch, roll, quick, damped;
		if (kind == TRACKS || kind == WHEELS)
		{
			pitch = std::clamp(m_gain * -0.00045f, -0.045f, 0.045f); // nose up as it starts, down as it brakes
			roll = std::clamp(m_speed * m_turning * 0.0009f, -0.055f, 0.055f);
			quick = kind == TRACKS ? 8.0f : 10.0f;
			damped = 0.38f;
		}
		else
		{
			const Real most = kind == WINGS ? 0.42f : 0.20f;
			pitch = kind == HOVERS ? std::clamp(m_gain * 0.0010f, -0.10f, 0.10f) * m_afloat : 0.0f; // it tips the way it wants to go
			roll = std::clamp(m_speed * m_turning * -0.0030f, -most, most) * m_afloat;
			quick = 4.0f;
			damped = 0.8f;
		}
		const Int n = std::clamp(Int(ceilf(dt * 120.0f)), 1, 50);
		const Real h = dt / n;
		for (Int i = 0; i < n; ++i)
		{
			m_pitchRate += (quick * quick * (pitch - m_pitch) - 2.0f * damped * quick * m_pitchRate) * h;
			m_pitch += m_pitchRate * h;
			m_rollRate += (quick * quick * (roll - m_roll) - 2.0f * damped * quick * m_rollRate) * h;
			m_roll += m_rollRate * h;
		}
	}

	Real pitch = m_pitch, roll = m_roll;
	if (kind == HOVERS && m_afloat > 0.01f) // the air moves it about, the less the faster it is
	{
		const Real own = Real(id % 97u) * 0.731f, t = (now % 3600000u) * 0.001f;
		const Real much = m_afloat / (1.0f + fabsf(m_speed) * 0.04f);
		place.Adjust_Z_Translation(much * (0.55f * sinf(t * 1.13f + own) + 0.25f * sinf(t * 2.31f + own * 1.7f)));
		pitch += much * (0.011f * sinf(t * 0.93f + own * 2.3f) + 0.006f * sinf(t * 2.07f + own));
		roll += much * (0.014f * sinf(t * 0.81f + own * 3.1f) + 0.007f * sinf(t * 1.79f + own * 0.6f));
	}
	if (fabsf(pitch) > 1e-4f)
		place.Rotate_Y(pitch);
	if (fabsf(roll) > 1e-4f)
		place.Rotate_X(roll);
}

} // namespace FamMotion
