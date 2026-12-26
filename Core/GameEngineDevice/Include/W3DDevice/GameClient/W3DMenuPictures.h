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

// FILE: W3DMenuPictures.h ///////////////////////////////////////////////////////
// Fire & Manoeuvre: part of New Models. Photographic pictures of units and buildings for the build
// buttons and the selected unit, in place of the game's. They ship with the game (assets/menu-pictures,
// one for each design, by its name), so everybody sees the same ones; where there is none yet the
// game's own is shown. Rendering only: nothing here is seen by GameLogic.
/////////////////////////////////////////////////////////////////////////////////
#pragma once

#include "Lib/BaseType.h"

class Image;
class TextureClass;
struct Region2D;

namespace FamMenu
{

// Ours for one of the game's, or null, and which part of it to show. Not for the caller to release.
TextureClass *pictureOf(const Image *image, Region2D &uv);

// On a loading screen: finds out again which image shows what, for a map may bring things of its own. Reads the pictures.
void prepareMatch();

}
