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
// FILE: W3DNightLights.cpp ///////////////////////////////////////////////////////
// Fire & Manoeuvre: headlights, floodlights and glowing power plants after dark (see header).
/////////////////////////////////////////////////////////////////////////////////

#include "W3DDevice/GameClient/W3DNightLights.h"
#include "W3DDevice/GameClient/W3DEnvironment.h"

#include "Common/GlobalData.h"
#include "Common/GraphicsStrength.h"
#include "Common/Player.h"
#include "Common/PlayerList.h"
#include "Common/ThingTemplate.h"
#include "GameClient/Drawable.h"
#include "GameClient/GameClient.h"
#include "GameLogic/Module/BodyModule.h"
#include "GameLogic/Object.h"

#include <algorithm>
#include <chrono>
#include <cmath>

namespace FamNight
{
namespace
{
std::vector<Lamp> s_lamps;
float s_dark = 0.0f;

float smooth(float a, float b, float x)
{
	const float t = std::clamp((x - a) / (b - a), 0.0f, 1.0f);
	return t * t * (3.0f - 2.0f * t);
}

// Floodlight colour by side: cool white for the Americans, sodium orange for China, dimmer
// warm work lights for the GLA, warm windows for civilians.
void floodColour(const Player *p, float out[3], float &scale)
{
	scale = 1.0f;
	const char *side = p ? p->getSide().str() : "";
	if (side && strstr(side, "America"))
	{
		out[0] = 0.82f; out[1] = 0.9f; out[2] = 1.0f;
	}
	else if (side && strstr(side, "China"))
	{
		out[0] = 1.0f; out[1] = 0.7f; out[2] = 0.38f;
	}
	else if (side && strstr(side, "GLA"))
	{
		out[0] = 1.0f; out[1] = 0.62f; out[2] = 0.3f;
		scale = 0.7f;
	}
	else
	{
		out[0] = 1.0f; out[1] = 0.8f; out[2] = 0.55f;
		scale = 0.6f;
	}
}

} // namespace

const std::vector<Lamp> &lamps()
{
	return s_lamps;
}

float darkness()
{
	return s_dark;
}

void update()
{
	s_lamps.clear();
	if (!TheGlobalData || !TheGlobalData->isNightLights() || !TheGameClient || !ThePlayerList)
	{
		s_dark = 0.0f;
		return;
	}
	const FamEnvironment::State &env = FamEnvironment::state();
	// Lights come on through dusk, and in heavy rain under thick cloud.
	s_dark = std::max(smooth(0.2f, 0.75f, env.night), 0.55f * smooth(0.4f, 0.9f, env.overcast) * smooth(0.3f, 0.8f, env.rain));
	if (s_dark < 0.02f)
		return;
	const Player *local = ThePlayerList->getLocalPlayer();
	if (!local)
		return;
	const Int me = local->getPlayerIndex();
	const float t = std::fmod(std::chrono::duration<float>(std::chrono::steady_clock::now().time_since_epoch()).count(), 1000.0f);

	for (Drawable *d = TheGameClient->firstDrawable(); d; d = d->getNextDrawable())
	{
		const Object *obj = d->getObject();
		if (!obj || obj->isEffectivelyDead())
			continue;
		const bool vehicle = d->isKindOf(KINDOF_VEHICLE) && !d->isKindOf(KINDOF_AIRCRAFT) && !d->isKindOf(KINDOF_DRONE);
		const bool structure = d->isKindOf(KINDOF_STRUCTURE) && !d->isKindOf(KINDOF_LINEBUILD) && !d->isKindOf(KINDOF_BRIDGE) &&
			!d->isKindOf(KINDOF_WALK_ON_TOP_OF_WALL) && !d->isKindOf(KINDOF_SHRUBBERY);
		if (!vehicle && !structure)
			continue;
		// Only what the local player can see right now: a light must never give a hidden unit away.
		if (d->isDrawableEffectivelyHidden() || d->getStealthLook() != STEALTHLOOK_NONE || obj->testStatus(OBJECT_STATUS_STEALTHED) ||
			obj->getShroudedStatus(me) != OBJECTSHROUD_CLEAR)
			continue;
		if (obj->testStatus(OBJECT_STATUS_UNDER_CONSTRUCTION) || obj->testStatus(OBJECT_STATUS_SOLD) ||
			obj->isDisabledByType(DISABLED_EMP) || obj->isDisabledByType(DISABLED_UNDERPOWERED) || obj->isDisabledByType(DISABLED_HACKED))
			continue;
		const Coord3D *pos = obj->getPosition();
		const GeometryInfo &geom = obj->getGeometryInfo();
		const float height = std::max(geom.getMaxHeightAbovePosition(), 4.0f);
		// Badly damaged: the lights sputter.
		float sputter = 1.0f;
		if (const BodyModuleInterface *body = obj->getBodyModule())
			if (body->getDamageState() >= BODY_REALLYDAMAGED)
			{
				const float ph = static_cast<float>(static_cast<unsigned>(obj->getID()) % 977u);
				sputter = (std::sin(t * 9.0f + ph) + std::sin(t * 23.0f + ph * 1.7f) > 0.6f) ? 0.15f : 0.85f;
			}
		if (vehicle)
		{
			const Matrix3D *m = obj->getTransformMatrix();
			Vector3 fwd = m->Get_X_Vector();
			fwd.Z = 0.0f;
			const float len = std::sqrt(fwd.X * fwd.X + fwd.Y * fwd.Y);
			if (len < 1e-3f)
				continue;
			fwd.X /= len; fwd.Y /= len;
			const float front = std::max(geom.getMajorRadius(), 4.0f) * 0.9f;
			const bool huge = d->isKindOf(KINDOF_HUGE_VEHICLE);
			Lamp l;
			l.x = pos->x + fwd.X * front; l.y = pos->y + fwd.Y * front; l.z = pos->z + std::min(height * 0.45f, 5.0f);
			// Aimed ahead and a little down, so the beam lands on the ground in front.
			const float down = 0.3f;
			const float n = std::sqrt(1.0f + down * down);
			l.dx = fwd.X / n; l.dy = fwd.Y / n; l.dz = -down / n;
			l.spotCos = 0.66f;
			l.inner = 3.0f;
			l.outer = huge ? 140.0f : 105.0f;
			const float i = 2.0f;
			l.r = 1.0f * i; l.g = 0.93f * i; l.b = 0.8f * i;
			l.flicker = sputter;
			l.id = static_cast<unsigned>(obj->getID());
			l.kind = Lamp::HEADLIGHT;
			s_lamps.push_back(l);
			continue;
		}
		// Floodlights over the base, high enough to light the roof and the ground around it.
		const Player *owner = obj->getControllingPlayer();
		float col[3];
		float scale;
		floodColour(owner, col, scale);
		const float radius = geom.getBoundingCircleRadius();
		{
			Lamp l;
			l.x = pos->x; l.y = pos->y; l.z = pos->z + height + 18.0f;
			l.dx = 0.0f; l.dy = 0.0f; l.dz = -1.0f;
			l.spotCos = 0.2f;   // a wide cone, straight down: lights the base, not the sky
			const bool airfield = d->isKindOf(KINDOF_FS_AIRFIELD);
			l.outer = std::clamp(radius * (airfield ? 2.6f : 2.1f) + 40.0f, 70.0f, 230.0f);
			l.inner = l.outer * 0.06f;
			const float i = 0.85f * scale;
			l.r = col[0] * i; l.g = col[1] * i; l.b = col[2] * i;
			l.flicker = sputter;
			l.id = static_cast<unsigned>(obj->getID());
			l.kind = Lamp::FLOODLIGHT;
			s_lamps.push_back(l);
		}
		// Power plants: their glowing cores light their surroundings.
		if (d->isKindOf(KINDOF_FS_POWER))
		{
			const char *side = owner ? owner->getSide().str() : "";
			const bool china = side && strstr(side, "China");
			Lamp l;
			l.x = pos->x; l.y = pos->y; l.z = pos->z + height * 0.7f;
			l.dx = l.dy = l.dz = 0.0f;
			l.spotCos = 0.0f;
			l.outer = std::clamp(radius * 1.8f + 20.0f, 50.0f, 140.0f);
			l.inner = l.outer * 0.1f;
			const float pulse = 0.9f + 0.1f * std::sin(t * 2.1f + pos->x * 0.01f);
			const float i = 1.1f;
			if (china)
			{
				l.r = 1.0f * i; l.g = 0.45f * i; l.b = 0.2f * i;
			}
			else
			{
				l.r = 0.55f * i; l.g = 1.0f * i; l.b = 0.3f * i;
			}
			l.flicker = pulse * sputter;
			l.id = static_cast<unsigned>(obj->getID());
			l.kind = Lamp::GLOW;
			s_lamps.push_back(l);
		}
	}
}
} // namespace FamNight
