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

// FILE: W3DNewModels.h //////////////////////////////////////////////////////////
// Fire & Manoeuvre: New Models. Original models drawn in place of the game's own. The game's
// model stays in charge of everything it did: its bones, turret, recoil, muzzle flashes and
// stencil shadow; a click on either is a click on the unit. Only its body is no longer drawn; ours
// hangs on the same bones, and a part of ours is seen whenever the game shows the part it stands
// in for. Of a structure or a soldier only the glows and flashes stay the game's; a soldier of
// ours is one skin on the game's skeleton. Which models have one: FamModel.h. Rendering only: nothing here is seen by GameLogic.
/////////////////////////////////////////////////////////////////////////////////
#pragma once

#include "Lib/BaseType.h"
#include "W3DDevice/GameClient/FamFigure.h"
#include "WWMath/matrix3d.h"

#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

class RenderObjClass;

namespace GeneralsX { namespace Graphics { namespace FamModel { struct Sitting; } } }

namespace FamModels
{

Bool enabled(); // the option

// On a match's loading screen, once its players and its map are known: asks for the surfaces of
// all it can show, and gives how many are not there yet; then how many are still missing, until 0.
UnsignedInt prepareMatch();
UnsignedInt matchLeft();
// Every frame: whether a match is on, so the surfaces still to be made leave it the processor.
void setPlaying(Bool playing);

// A part of ours that is seen when a part of the game's model is: their places among its parts.
struct Link
{
	Int ours, original;
};
struct Links
{
	std::vector<Link> pairs;
	std::vector<Int> lights;	// lamps and lit windows: seen after dark
	Bool dark = FALSE;			// the game's model is the one for the night
	std::vector<Int> manned, deserted;	// parts seen only while soldiers defend it, only when they are dead
	Bool whole = FALSE;			// it stands in for all of the game's model but its glows
};

// Hangs our model on robj, hidden or shown by show(). NONE: there is none for modelName; LATER:
// its surface is still being made or read, ask again. robj is then as it was.
enum Attached { NONE, LATER, ATTACHED };
// Barrels, tanks, crates, whole town houses: some of the game's models are one bare mesh, which nothing
// can be hung on. If there is one of ours for it, gives it back inside a model that has room for more
// (and lets go of robj); else robj itself. Call it before it is in a scene.
RenderObjClass *withRoom(RenderObjClass *robj, const char *modelName);
Attached attach(RenderObjClass *robj, const char *modelName, Real scale, Int color, Links &links);
void show(RenderObjClass *robj, Bool ours, const Links &links);
// Once a frame while ours is shown: the game may have hidden or shown parts of its own.
void follow(RenderObjClass *robj, const Links &links);

// Of a position that its soldiers defend: what stands while there are any of them, and what lies there
// when all are dead. Once a frame while ours is shown.
void crew(RenderObjClass *robj, const Links &links, Bool alive);

// What a soldier of ours does, once a frame while ours is shown, before he is put where he is drawn.
void stand(RenderObjClass *robj, const FamFigure::Orders &orders);
Bool isPerson(RenderObjClass *robj); // moved by us
// He gets another model: how he moves in this one, and the next going on from there.
std::unique_ptr<FamFigure::Figure> motionOf(RenderObjClass *robj);
void goOn(RenderObjClass *robj, const FamFigure::Figure &before);
// While there is one, the joints are where the game's animation has them: for what GameLogic asks of them.
class Unposed
{
public:
	explicit Unposed(RenderObjClass *robj);
	~Unposed();
	Unposed(const Unposed &) = delete;
	Unposed &operator=(const Unposed &) = delete;
private:
	RenderObjClass *m_robj;
};

// For the guides that its menu picture is made from (scripts/menu-pictures): which design stands in for a model, which parts of it are seen once
// the game has hidden (true) or shown these, and how a soldier stands in this animation. FALSE:
// there is none, or he cannot be made to stand.
Bool sitFor(const char *modelName, const std::vector<std::pair<std::string, Bool>> &hidden, const std::string &idle, GeneralsX::Graphics::FamModel::Sitting &out);

// GeneralsX @feature Jarrod Strachan 23/12/2026 A model of ours come apart, for its destruction.
// How one stood on the map: joints are those of its skeleton, in the world; unseen: parts of ours not shown.
struct Standing
{
	std::string model;
	Real scale = 1.0f;
	Int color = 0;
	Matrix3D place;
	std::vector<Matrix3D> joints; // none: as it was made
	std::set<std::string> unseen;
};
// FALSE: robj does not show one of ours, or shows a wreck.
Bool standingOf(RenderObjClass *robj, const char *modelName, Real scale, Int color, Standing &out);

struct Shard
{
	struct Mesh { std::string name, part; };
	std::vector<Mesh> meshes;  // for the asset manager; about their middle
	Int joint = 0;             // it hangs on
	Matrix3D onJoint;          // where
	Vector3 onModel;           // and on a model at rest
	Vector3 half;              // of the box about it
};
// nullptr until they are ready: the first call asks for them. Made in the background; loaded by loadShards().
const std::vector<Shard> *shardsOf(const std::string &model, Real scale, Int color);
void loadShards(Real milliseconds); // once a frame: takes no longer than about this
void forgetShards();

// Whether this part of a model is one that show() left to be seen (tracks not seen need no rolling).
Bool isShown(RenderObjClass *sub);

}
