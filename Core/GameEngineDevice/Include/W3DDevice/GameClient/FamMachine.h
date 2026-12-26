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

// FILE: FamMachine.h ////////////////////////////////////////////////////////////
// Fire & Manoeuvre: how the parts of machines, buildings and animals move. The game's animations
// say where a door, a crane, a leg or a radar dish is to be; here it has weight, so it gathers speed,
// arrives, settles, and goes over from one animation into the next instead of jumping there.
// Drawing only: nothing here is seen by GameLogic.
/////////////////////////////////////////////////////////////////////////////////
#pragma once

#include "Lib/BaseType.h"
#include "WWMath/matrix3d.h"
#include "WWMath/quat.h"
#include "WWMath/vector3.h"
#include "WW3D2/htree.h"

#include <vector>

class RenderObjClass;

namespace FamMachine
{

// One number that follows another with weight.
struct Spring
{
	Real at = 0.0f, rate = 0.0f;
	void step(Real to, Real seconds, Real quick, Real damped); // quick: how fast it follows, 1/s; damped: 1 = without swinging over
};

class Parts : public FamPoseClass
{
public:
	explicit Parts(Real size); // how large the thing is: a hangar door is not as nimble as a hatch
	FamPoseClass *Clone() const override { return new Parts(*this); }
	void Apply(PivotClass *pivots, int count) override;
	void changes();	// it has another animation from now on
	void step(PivotClass *pivots, Int count, UnsignedInt now); // Apply(), at a time of our own

private:
	struct Part
	{
		Quaternion turn, aimed;		// where it is, and where the animation had it last; both as its parent sees it
		Vector3 at, meant;
		Vector3 spin, speed;
		Real wentBy = 0.0f;			// how far the animation took it in the frame before
		Matrix3D seen = Matrix3D(true);	// as the animation has it, from its parent
		Bool known = FALSE;
		Bool rests = FALSE;			// and is where it is to be
		Bool whirls = FALSE;		// a rotor or a wheel: it is where the animation has it
	};
	std::vector<Part> m_parts;
	std::vector<Matrix3D> m_theirs;	// kept from frame to frame, for its memory only
	std::vector<char> m_moved;
	Real m_quick;
	UnsignedInt m_now = 0;
	Real m_sinceChange = 10.0f;
	Bool m_begun = FALSE;
};

// The parts of this model move like that from now on, and what it does has just changed.
void animated(RenderObjClass *robj);

} // namespace FamMachine
