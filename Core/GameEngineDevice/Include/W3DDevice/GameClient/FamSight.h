/*
**	Command & Conquer Generals Zero Hour(tm)
**	Copyright 2026 Electronic Arts Inc.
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

// GeneralsX @bugfix Jarrod Strachan 26/12/2026 What our effects may show, and when a new match begins. Rendering only.
#pragma once

#include "Common/GameUtility.h"
#include "Common/GlobalData.h"
#include "Common/Player.h"
#include "GameClient/Drawable.h"
#include "GameLogic/GameLogic.h"
#include "GameLogic/Object.h"
#include "GameLogic/PartitionManager.h"

namespace FamSight
{

// Is this place in view of whoever is looking? (Not under the shroud, nor only remembered.)
inline bool seesPlace(const Coord3D &at)
{
	const Player *me = rts::getObservedOrLocalPlayer_Safe();
	return me != nullptr && ThePartitionManager != nullptr && ThePartitionManager->getShroudStatusForPlayer(me->getPlayerIndex(), &at) == CELLSHROUD_CLEAR;
}

// Can whoever is looking see this unit right now? An effect must never give away one that they cannot.
inline bool sees(const Drawable *d)
{
	if (d->isDrawableEffectivelyHidden() || d->getStealthLook() == STEALTHLOOK_INVISIBLE)
		return false;
	const Object *obj = d->getObject();
	if (obj == nullptr)
		return seesPlace(*d->getPosition());
	const Player *me = rts::getObservedOrLocalPlayer_Safe();
	return me != nullptr && obj->getShroudedStatus(me->getPlayerIndex()) <= OBJECTSHROUD_PARTIAL_CLEAR;
}

// Says when what an effect remembers belongs to an earlier match: another map, or the clock went back (a restart, a saved game),
// as the numbers of the units then begin anew.
class Match
{
public:
	bool isAnother()
	{
		const UnsignedInt frame = TheGameLogic ? TheGameLogic->getFrame() : 0u;
		const bool another = !TheGlobalData || TheGlobalData->m_mapName != m_map || frame < m_frame;
		m_frame = frame;
		if (another)
			m_map = TheGlobalData ? TheGlobalData->m_mapName : AsciiString();
		return another;
	}

private:
	AsciiString m_map;
	UnsignedInt m_frame = 0u;
};

} // namespace FamSight
