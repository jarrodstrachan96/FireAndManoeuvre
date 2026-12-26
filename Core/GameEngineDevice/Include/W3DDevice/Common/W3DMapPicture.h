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

// GeneralsX @feature Jarrod Strachan 24/12/2026 A sharp picture of any map, painted from the map's own file,
// for the screens that show a map before it is played.

#pragma once

#include "Common/AsciiString.h"
#include "W3DDevice/Common/W3DRadarPicture.h"

class Image;

namespace MapPicture
{

/// The picture of a map (kept once it is made), or null if its file cannot be read.
Image *get( const AsciiString &mapFile );

/// Reads what a picture needs from a map's file. It leaves the map being played and all of its data alone.
Bool survey( const AsciiString &mapFile, RadarPicture::Ground &ground );

/// The texture of a road, small; null if it is not there.
std::shared_ptr<const RadarPicture::Texels> readRoadTexture( const char *name );

} // namespace MapPicture
