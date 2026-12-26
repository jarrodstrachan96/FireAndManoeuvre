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

/////////////////////////////////////////////////////////////////////////////////
// GeneralsX @performance Jarrod Strachan 25/12/2026 The same shape in fewer triangles, for when it is seen
// from afar. Corners are only left out, never moved or made: what is kept has its own place on the
// picture and hangs on its own joints, so both shapes share one picture and one skeleton.
/////////////////////////////////////////////////////////////////////////////////
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace GeneralsX
{
namespace Graphics
{
namespace FamSimplify
{
// places: of every corner. Corners at the very same place belong together, however they differ otherwise:
// the seams of the picture and hard edges stay closed. Gives an index of about `target` triangles into the
// same corners, or of more when no further corner can go without tearing or turning over a face.
std::vector<uint32_t> fewer(const std::vector<std::array<float, 3>> &places, const std::vector<uint32_t> &index, size_t target);
}
}
}
