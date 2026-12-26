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

// FILE: FamModelKitVehicles.h //////////////////////////////////////////////////////
// Fire & Manoeuvre: what vehicles of every side share; see FamModel.h.
/////////////////////////////////////////////////////////////////////////////////
#pragma once

#include "FamModelBuilder.h"

#include <string>

namespace GeneralsX
{
namespace Graphics
{
namespace FamModel
{
// Four wheels: front left, front right, rear left, rear right, as the game names them. In a wreck
// only one is left.
inline void tyres(Builder &b, float front, float rear, float y, float z, float r, float width, int lugs, Tint hub)
{
	const char *names[4] = { "WHEEL1", "WHEEL2", "WHEEL3", "WHEEL4" }, *bones[4] = { "TIRE01", "TIRE02", "TIRE03", "TIRE04" };
	std::vector<Stamp> all;
	for (int i = 0; i < 4; ++i)
	{
		b.on(names[i], bones[i]);
		all.push_back({ b.part, { i < 2 ? front : rear, (i & 1) ? -y : y, z }, (i & 1) != 0 });
	}
	if (b.wear == Burnt)
		all = { all[1] };
	b.stamps = all;
	b.tyre({ 0.0f, 0.0f, 0.0f }, r, width, lugs, hub);
}

inline void hatch(Builder &b, float x, float y, float z, float r)
{
	b.turned({ x, y, z }, { x, y, z + r * 0.34f }, { { 0.0f, r }, { 0.7f, r * 0.97f }, { 1.0f, r * 0.84f } }, 18);
	const Tint was = b.tint;
	b.tint = kGunmetal;
	b.box(x - r * 0.9f, x - r * 0.6f, y - r * 0.3f, y + r * 0.3f, z + r * 0.2f, z + r * 0.46f, r * 0.05f);
	b.tint = was;
}

inline void aerial(Builder &b, V3 at, V3 to)
{
	b.tint = kGunmetal;
	b.turned(at, at + unit(to - at) * 0.8f, { { 0.0f, 0.26f }, { 1.0f, 0.16f } }, 6);
	b.rod(at, to, 0.06f, 4);
}

inline void lamps(Builder &b, float x, float y, float z, float w, float h)
{
	b.use(kGunmetal, true);
	b.plaque({ x, y, z }, kOnFront, kUp, w * 1.35f, h * 1.4f, 0.22f, 0.05f);
	b.use(kLamp, true);
	b.plaque({ x + 0.2f, y, z }, kOnFront, kUp, w, h, 0.1f, 0.03f);
}

}
}
}
