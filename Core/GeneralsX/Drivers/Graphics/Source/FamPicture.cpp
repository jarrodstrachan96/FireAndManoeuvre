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
// FILE: FamPicture.cpp //////////////////////////////////////////////////////////
// Fire & Manoeuvre: writes a picture file (PNG); see PostFX.h.
/////////////////////////////////////////////////////////////////////////////////
#include "GraphicsDriver/PostFX.h"

#include <cstdio>
#include <vector>
#if defined(FAM_HAVE_ZLIB)
#include <zlib.h>
#endif

namespace GeneralsX
{
namespace Graphics
{

bool savePng(const char *path, uint32_t width, uint32_t height, const uint8_t *rgb)
{
#if defined(FAM_HAVE_ZLIB)
	if (!path || !rgb || width == 0u || height == 0u)
		return false;
	// Each row as the difference to the one above: packs far better.
	const size_t row = size_t(width) * 3u;
	std::vector<uint8_t> raw((row + 1u) * height);
	for (size_t y = 0; y < height; ++y)
	{
		uint8_t *o = &raw[y * (row + 1u)];
		*o++ = 2u;
		for (size_t x = 0; x < row; ++x)
			o[x] = static_cast<uint8_t>(rgb[y * row + x] - (y ? rgb[(y - 1u) * row + x] : 0u));
	}
	uLongf size = compressBound(static_cast<uLong>(raw.size()));
	std::vector<uint8_t> packed(size);
	if (compress2(packed.data(), &size, raw.data(), static_cast<uLong>(raw.size()), 5) != Z_OK)
		return false;
	FILE *file = std::fopen(path, "wb");
	if (!file)
		return false;
	auto big = [](uint8_t *p, uint32_t v) { p[0] = uint8_t(v >> 24); p[1] = uint8_t(v >> 16); p[2] = uint8_t(v >> 8); p[3] = uint8_t(v); };
	bool ok = std::fwrite("\x89PNG\r\n\x1a\n", 1, 8, file) == 8u;
	auto chunk = [&](const char *name, const uint8_t *data, uint32_t length) {
		uint8_t n[4], c[4];
		big(n, length);
		uLong crc = crc32(0, reinterpret_cast<const Bytef *>(name), 4);
		if (length)
			crc = crc32(crc, data, length);
		big(c, static_cast<uint32_t>(crc));
		ok = ok && std::fwrite(n, 1, 4, file) == 4u && std::fwrite(name, 1, 4, file) == 4u &&
			(length == 0u || std::fwrite(data, 1, length, file) == length) && std::fwrite(c, 1, 4, file) == 4u;
	};
	uint8_t head[13] = { 0, 0, 0, 0, 0, 0, 0, 0, 8, 2, 0, 0, 0 };
	big(head, width);
	big(head + 4, height);
	chunk("IHDR", head, 13u);
	chunk("IDAT", packed.data(), static_cast<uint32_t>(size));
	chunk("IEND", nullptr, 0u);
	return std::fclose(file) == 0 && ok;
#else
	(void)path; (void)width; (void)height; (void)rgb;
	return false;
#endif
}

}
}
