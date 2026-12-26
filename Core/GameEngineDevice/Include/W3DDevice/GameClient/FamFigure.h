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

// FILE: FamFigure.h /////////////////////////////////////////////////////////////
// Fire & Manoeuvre: how people move. Every soldier, worker and civilian of ours is driven by this
// instead of by the game's animations: feet that stay where they were put down, a stride that fits
// the ground he covers, a rifle that kicks, a fall that depends on the slope he is on. Whatever he
// does next grows out of how he stands at that moment. Drawing only: nothing here is seen by GameLogic.
/////////////////////////////////////////////////////////////////////////////////
#pragma once

#include "Lib/BaseType.h"
#include "WWMath/matrix3d.h"
#include "WWMath/quat.h"
#include "WWMath/vector3.h"

#include <memory>
#include <string>
#include <vector>

struct PivotClass;

namespace FamFigure
{

// What he is about.
enum Act : UnsignedByte
{
	STAND,		// about, at ease
	AIM,		// and fire
	SECOND,		// the same with his other weapon
	RELOAD,
	THROW,		// something in his right hand
	STAB,
	WORK,		// on his knees, with both hands
	BUILD,		// swinging a tool
	TYPE,		// at a computer on the ground
	CHEER,
	FALL,		// dead
	FLUNG,		// through the air by a blast
	HANG,		// from a parachute
	DIVE,		// before it opens
	THEIRS		// as the game's animation has it: on a seat, a rope, a wall
};

// Once a frame.
struct Orders
{
	Act act = STAND;
	UnsignedInt now = 0;			// milliseconds; stands still while the game does
	Matrix3D place = Matrix3D(true);	// where he is drawn
	Vector3 slope = Vector3(0.0f, 0.0f, 1.0f);	// up from the ground he is on
	Real above = 0.0f;				// it, he is
	Bool armed = TRUE;				// his weapon is to be seen
	Bool moves = FALSE;
	Bool hurt = FALSE;
	Bool flees = FALSE;
	Bool loaded = FALSE;			// a crate in his arms
	Bool sweeps = FALSE;			// looks for mines
	Bool throws = FALSE;			// what he fights with is a stone or a bottle
	Bool burns = FALSE;
	UnsignedInt shots = 0;			// fired since he was made
};

struct Joints; // of one kind of skeleton, at rest

class Figure
{
public:
	// The tree as it is made, unmoved; size: how much larger than the game's own he is drawn.
	// nullptr: it is no person's.
	static std::unique_ptr<Figure> of(const PivotClass *pivots, Int count, const char *modelName, Real size, UnsignedInt seed);
	Figure(const Figure &);
	~Figure();

	void step(const Orders &orders);
	// The animation has set the pivots; pivot 0 is where he stands.
	void apply(PivotClass *pivots, Int count);
	// He has changed into another model, and goes on from how the first one stood.
	void follow(const Figure &before);
	Bool driven() const; // FALSE until the first step()
	Int weapon() const;	// its joint, or 0
	std::vector<Int> thrown() const; // those of a bottle or a stone
	Int finder() const;	// that of a mine detector, or 0

private:
	Figure();
	struct State;
	struct Mover;
	std::shared_ptr<const Joints> m_joints;
	std::unique_ptr<State> m_state;
};

// Joints that a skeleton of theirs lacks, where ours bend: elbows and knees. unit: the scale of the model. parent and place (from
// it) of each; to be added in this order.
struct Missing { std::string name; Int parent; Matrix3D base; };
std::vector<Missing> missingJoints(const PivotClass *pivots, Int count, Real unit);

}
