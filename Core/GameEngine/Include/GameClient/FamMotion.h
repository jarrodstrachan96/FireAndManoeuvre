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

// FILE: FamMotion.h /////////////////////////////////////////////////////////////
// Fire & Manoeuvre: how a whole thing moves over the map. GameLogic moves it in steps; it is drawn
// on its way between two of them. On that way a vehicle leans in its turns and dips when it brakes,
// and an aircraft banks and hangs in the air instead of standing in it.
// Drawing only: nothing here is seen by GameLogic, or saved.
/////////////////////////////////////////////////////////////////////////////////
#pragma once

#include "Lib/BaseType.h"
#include "WWMath/matrix3d.h"

class Drawable;
class Locomotor;

namespace FamMotion
{

class Mover
{
public:
	// Where it is drawn now, from where GameLogic has it (as it stands; the slope it leans on comes later).
	void between(const Drawable &draw, Matrix3D &place);
	// And how it leans there.
	void lean(const Drawable &draw, const Locomotor *legs, Matrix3D &place);
	// The same, told what they have to know. frame: that of GameLogic; phase: how much of the way from the one before to it is behind us, 0 to 1.
	void between(Matrix3D &place, UnsignedInt frame, Real phase);
	enum Kind { TRACKS, WHEELS, HOVERS, WINGS };
	void lean(Matrix3D &place, Kind kind, Bool airborne, UnsignedInt id, UnsignedInt now);
	// By how much it is drawn elsewhere than GameLogic has it.
	const Vector3 &ahead() const { return m_ahead; }

private:
	Matrix3D m_from, m_to;	// two frames of GameLogic, one after the other
	UnsignedInt m_frame = 0;		// the later one
	Bool m_placed = FALSE;
	Vector3 m_ahead = Vector3(0.0f, 0.0f, 0.0f);

	UnsignedInt m_drawn = 0;	// when it was drawn last
	Bool m_begun = FALSE;
	Vector3 m_was = Vector3(0.0f, 0.0f, 0.0f);
	Real m_heading = 0.0f;
	Real m_speed = 0.0f, m_gain = 0.0f, m_turning = 0.0f; // units/s, units/s^2, 1/s, all evened out
	Real m_pitch = 0.0f, m_pitchRate = 0.0f, m_roll = 0.0f, m_rollRate = 0.0f;
	Real m_afloat = 0.0f;		// 1: it hangs in the air
};

} // namespace FamMotion
