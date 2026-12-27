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

// FILE: FamPortrait.cpp /////////////////////////////////////////////////////////
// Fire & Manoeuvre: pictures of our models for the menus, taken by the processor: the model as in
// the open air, in a place in its side's style. The same on every machine. See FamModel.h.
// GeneralsX @feature Jarrod Strachan 23/12/2026 Menu pictures made from our own models.
/////////////////////////////////////////////////////////////////////////////////
#include "FamModelBuilder.h"

#include <cstring>
#include <limits>

namespace GeneralsX
{
namespace Graphics
{
namespace FamModel
{
namespace
{
float clamp01(float v) { return std::clamp(v, 0.0f, 1.0f); }
float smooth(float a, float b, float v) { const float t = clamp01((v - a) / (b - a)); return t * t * (3.0f - 2.0f * t); }
V3 mix(V3 a, V3 b, float t) { return a + (b - a) * t; }
V3 times(V3 a, V3 b) { return { a.x * b.x, a.y * b.y, a.z * b.z }; }
float toLinear(float c) { return c <= 0.04045f ? c / 12.92f : std::pow((c + 0.055f) / 1.055f, 2.4f); }
float toScreen(float c) { return c <= 0.0031308f ? c * 12.92f : 1.055f * std::pow(c, 1.0f / 2.4f) - 0.055f; }

const float *linearTable()
{
	static const std::vector<float> s_table = [] {
		std::vector<float> t(256);
		for (int i = 0; i < 256; ++i)
			t[static_cast<size_t>(i)] = toLinear(static_cast<float>(i) / 255.0f);
		return t;
	}();
	return s_table.data();
}

float speckle(int x, int y, uint32_t seed)
{
	uint32_t h = static_cast<uint32_t>(x) * 374761393u + static_cast<uint32_t>(y) * 668265263u + seed * 2246822519u;
	h = (h ^ (h >> 13)) * 1274126177u;
	return static_cast<float>((h ^ (h >> 16)) & 0xFFFFu) / 65535.0f;
}

float cloud(float x, float y, uint32_t seed)
{
	const float fx = std::floor(x), fy = std::floor(y);
	const int ix = static_cast<int>(fx), iy = static_cast<int>(fy);
	const float u = smooth(0.0f, 1.0f, x - fx), v = smooth(0.0f, 1.0f, y - fy);
	const float a = speckle(ix, iy, seed), b = speckle(ix + 1, iy, seed), c = speckle(ix, iy + 1, seed), d = speckle(ix + 1, iy + 1, seed);
	return (a + (b - a) * u) * (1.0f - v) + (c + (d - c) * u) * v;
}

float clouds(float x, float y, uint32_t seed)
{
	return cloud(x, y, seed) * 0.5f + cloud(x * 2.1f, y * 2.1f, seed + 1u) * 0.3f + cloud(x * 4.3f, y * 4.3f, seed + 2u) * 0.2f;
}

// One level of a surface, unpacked.
struct Unpacked
{
	int size = 0;
	std::vector<uint8_t> color;	// BGRA
	int materialSize = 0;
	std::vector<uint8_t> material; // RGBA
};

// The one kind of block that compress() in FamModel.cpp writes.
void unpackBlock(const uint8_t in[16], uint8_t out[16][4])
{
	int bit = 7;
	const auto get = [&](int bits) {
		int v = 0;
		for (int i = 0; i < bits; ++i, ++bit)
			v |= ((in[bit >> 3] >> (bit & 7)) & 1) << i;
		return v;
	};
	int end[2][4];
	for (int k = 0; k < 4; ++k)
	{
		end[0][k] = get(7) * 2;
		end[1][k] = get(7) * 2;
	}
	const int low0 = get(1), low1 = get(1);
	for (int k = 0; k < 4; ++k)
	{
		end[0][k] += low0;
		end[1][k] += low1;
	}
	static const int weight[16] = { 0, 4, 9, 13, 17, 21, 26, 30, 34, 38, 43, 47, 51, 55, 60, 64 };
	for (int i = 0; i < 16; ++i)
	{
		const int w = weight[get(i == 0 ? 3 : 4)];
		for (int k = 0; k < 4; ++k)
			out[i][k] = static_cast<uint8_t>(((64 - w) * end[0][k] + w * end[1][k] + 32) >> 6);
	}
}

// A level of e x e points, whether in blocks or not. False: it is neither.
bool unpackLevel(const std::vector<uint8_t> &data, int e, bool bgra, std::vector<uint8_t> &out)
{
	const size_t n = static_cast<size_t>((e + 3) / 4), side = static_cast<size_t>(e), red = bgra ? 2u : 0u;
	if (data.size() == side * side * 4u)
	{
		out = data;
		return true;
	}
	if (data.size() != n * n * 16u)
		return false;
	out.resize(side * side * 4u);
	for (size_t y = 0; y < n; ++y)
		for (size_t x = 0; x < n; ++x)
		{
			uint8_t px[16][4];
			unpackBlock(&data[(y * n + x) * 16u], px);
			for (size_t i = 0; i < 16u; ++i)
			{
				const size_t px0 = x * 4u + i % 4u, py0 = y * 4u + i / 4u;
				if (px0 >= side || py0 >= side)
					continue;
				uint8_t *o = &out[(py0 * side + px0) * 4u];
				o[red] = px[i][0]; o[1] = px[i][1]; o[2u - red] = px[i][2]; o[3] = px[i][3];
			}
		}
	return true;
}

bool unpack(const Picture &from, uint32_t most, Unpacked &out)
{
	size_t level = 0;
	while (level + 1u < from.color.size() && (from.size >> level) > most)
		++level;
	if (from.color.empty())
		return false;
	const int e = static_cast<int>(std::max(from.size >> level, 1u));
	out.size = e;
	if (!unpackLevel(from.color[level], e, true, out.color))
		return false;
	size_t m = 0;
	while (m + 1u < from.material.size() && (from.materialSize >> m) > static_cast<uint32_t>(e))
		++m;
	if (m < from.material.size())
	{
		out.materialSize = static_cast<int>(std::max(from.materialSize >> m, 1u));
		if (!unpackLevel(from.material[m], out.materialSize, false, out.material))
			out.material.clear();
	}
	return true;
}

// Between the four nearest points; the picture repeats.
void sample(const uint8_t *px, int size, float u, float v, float out[4])
{
	const float x = (u - std::floor(u)) * static_cast<float>(size) - 0.5f, y = (v - std::floor(v)) * static_cast<float>(size) - 0.5f;
	const int x0 = static_cast<int>(std::floor(x)), y0 = static_cast<int>(std::floor(y));
	const float fx = x - static_cast<float>(x0), fy = y - static_cast<float>(y0);
	const auto at = [&](int a, int b) { return px + (static_cast<size_t>((b + size) % size) * static_cast<size_t>(size) + static_cast<size_t>((a + size) % size)) * 4u; };
	const uint8_t *a = at(x0, y0), *b = at(x0 + 1, y0), *c = at(x0, y0 + 1), *d = at(x0 + 1, y0 + 1);
	for (int k = 0; k < 4; ++k)
		out[k] = (static_cast<float>(a[k]) * (1.0f - fx) + static_cast<float>(b[k]) * fx) * (1.0f - fy) + (static_cast<float>(c[k]) * (1.0f - fx) + static_cast<float>(d[k]) * fx) * fy;
}

// The first of names ("A|B") that is there: is it seen? None: no.
bool isSeen(const char *names, const std::vector<Sitting::Original> &originals)
{
	for (const char *from = names; *from != '\0';)
	{
		const char *to = std::strchr(from, '|');
		const std::string_view name = to ? std::string_view(from, static_cast<size_t>(to - from)) : std::string_view(from);
		for (const Sitting::Original &o : originals)
			if (o.name == name)
				return o.seen;
		if (to == nullptr)
			break;
		from = to + 1;
	}
	return false;
}

const Sitting::Joint *jointOf(const std::string &names, const std::vector<Sitting::Joint> &joints)
{
	for (size_t from = 0; from <= names.size();)
	{
		const size_t to = std::min(names.find('|', from), names.size());
		for (const Sitting::Joint &j : joints)
			if (names.compare(from, to - from, j.name) == 0)
				return &j;
		from = to + 1u;
	}
	return nullptr;
}

struct Corner { V3 at, normal; float u, v; V3 color; bool ofHead; };
struct Face { Corner c[3]; Surface surface; };

struct Eye
{
	V3 at, ahead, right, up;
	float zoom = 1.0f, cx = 0.0f, cy = 0.0f; // of the picture's height
	// x and y in the picture (-0.5..0.5, by its height), and how far off.
	V3 see(V3 p) const
	{
		const V3 d = p - at;
		const float z = std::max(dot(d, ahead), 0.01f);
		return { dot(d, right) / z * zoom - cx, dot(d, up) / z * zoom - cy, z };
	}
};

// Calls draw(x, y, w0, w1, w2) for every point of a triangle.
template <class F> void fill(const float x[3], const float y[3], int width, int height, const F &draw)
{
	const float area = (x[1] - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (y[1] - y[0]);
	if (std::fabs(area) < 1e-7f)
		return;
	const int x0 = std::max(static_cast<int>(std::floor(std::min({ x[0], x[1], x[2] }) - 0.5f)), 0), x1 = std::min(static_cast<int>(std::ceil(std::max({ x[0], x[1], x[2] }))), width - 1);
	const int y0 = std::max(static_cast<int>(std::floor(std::min({ y[0], y[1], y[2] }) - 0.5f)), 0), y1 = std::min(static_cast<int>(std::ceil(std::max({ y[0], y[1], y[2] }))), height - 1);
	const float by = 1.0f / area;
	for (int py = y0; py <= y1; ++py)
		for (int px = x0; px <= x1; ++px)
		{
			const float fx = static_cast<float>(px) + 0.5f, fy = static_cast<float>(py) + 0.5f;
			const float w1 = ((fx - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (fy - y[0])) * by, w2 = ((x[1] - x[0]) * (fy - y[0]) - (fx - x[0]) * (y[1] - y[0])) * by, w0 = 1.0f - w1 - w2;
			if (w0 >= 0.0f && w1 >= 0.0f && w2 >= 0.0f)
				draw(px, py, w0, w1, w2);
		}
}

// How a side is shown: the light, and what is behind. Colours in linear light.
struct Studio
{
	V3 key, sky, ground, rim;	// the main light; from above; from below; from behind
	V3 high, low, floor;		// the backdrop, top and horizon, and what it stands on
};
const Studio kStudios[] = {
	// Nobody's: a grey day in a town.
	{ { 2.5f, 2.4f, 2.2f }, { 0.62f, 0.66f, 0.72f }, { 0.22f, 0.21f, 0.19f }, { 0.7f, 0.72f, 0.75f }, { 0.34f, 0.42f, 0.50f }, { 0.60f, 0.62f, 0.62f }, { 0.20f, 0.185f, 0.16f } },
	// America: a desert airfield, late sun, clear air.
	{ { 3.0f, 2.6f, 2.05f }, { 0.50f, 0.64f, 0.86f }, { 0.26f, 0.22f, 0.17f }, { 0.6f, 0.72f, 0.9f }, { 0.17f, 0.30f, 0.52f }, { 0.62f, 0.60f, 0.54f }, { 0.30f, 0.245f, 0.18f } },
	// China: a works yard under a hazy sky.
	{ { 2.5f, 2.3f, 2.0f }, { 0.62f, 0.64f, 0.66f }, { 0.22f, 0.19f, 0.16f }, { 0.75f, 0.7f, 0.62f }, { 0.36f, 0.38f, 0.39f }, { 0.60f, 0.55f, 0.47f }, { 0.165f, 0.15f, 0.13f } },
	// GLA: a dusty village, low sun.
	{ { 3.0f, 2.45f, 1.7f }, { 0.62f, 0.60f, 0.54f }, { 0.34f, 0.25f, 0.15f }, { 0.9f, 0.72f, 0.45f }, { 0.40f, 0.40f, 0.36f }, { 0.70f, 0.55f, 0.36f }, { 0.36f, 0.255f, 0.145f } },
};

// x and y: -0.5..0.5 of the picture's height; horizon likewise.
V3 backdrop(Side side, const Studio &s, float x, float y, float horizon, bool open)
{
	const float h = open ? clamp01((0.5f - y) * 0.9f + 0.1f) : smooth(0.62f, 0.0f, y - horizon);
	V3 c = mix(s.high, s.low, h * h);
	c = c * (0.86f + 0.28f * clouds(x * 2.2f + 3.0f * static_cast<float>(side), y * 4.4f, 5u));
	// Something far away along the horizon: buildings or hills.
	const float ridge = horizon + 0.035f + 0.05f * cloud(x * 7.0f + 5.0f, 0.5f, 17u + static_cast<uint32_t>(side));
	if (!open)
		c = mix(c, s.floor * 1.1f + s.low * 0.25f, smooth(ridge + 0.006f, ridge - 0.006f, y));
	return c;
}
}

bool makePortrait(const Sitting &sitting, const Picture &skin, const Picture &tracks, const Picture &lattice, float aspect, uint32_t size, std::vector<uint8_t> &bgra)
{
	if (size == 0u || size > 2048u || !(aspect > 0.2f && aspect < 5.0f) || sitting.design < 0 || sitting.design >= count())
		return false;
	Unpacked sheets[3];
	if (!unpack(skin, size >= 256u ? 2048u : 1024u, sheets[0]) || !unpack(tracks, 256u, sheets[1]) || !unpack(lattice, 1024u, sheets[2]))
		return false;

	std::vector<Part> parts;
	make(sitting.design, sitting.team, sitting.look, 0.262f, parts);
	std::vector<Face> faces;
	for (const Part &part : parts)
	{
		if (part.surface == Leaves) // no tree has a picture in the menus
			continue;
		if (part.surface == Light && !sitting.look.dark)
			continue;
		if (part.follows != nullptr && !sitting.originals.empty() && !isSeen(part.follows, sitting.originals))
			continue;
		std::vector<const Sitting::Joint *> joints = { jointOf(part.bones, sitting.joints) };
		joints.push_back(part.second.empty() ? joints[0] : jointOf(part.second, sitting.joints));
		for (const Part::Bend &bend : part.bends)
			joints.push_back(jointOf(bend.bones, sitting.joints));
		const auto corner = [&](uint16_t i) {
			const Vertex &v = part.vertices[i];
			Corner c;
			c.at = { v.position[0], v.position[1], v.position[2] };
			c.normal = { v.normal[0], v.normal[1], v.normal[2] };
			c.u = v.uv[0];
			c.v = v.uv[1];
			c.color = { linearTable()[v.color[0]], linearTable()[v.color[1]], linearTable()[v.color[2]] };
			c.ofHead = !sitting.head.empty() && (part.bones == sitting.head || (!part.second.empty() && part.second == sitting.head));
			const Held held = heldBy(part, v.position);
			const V3 p = c.at, n = c.normal;
			auto by = [&](const Sitting::Joint *j, V3 &at, V3 &normal) {
				if (j == nullptr)
					return;
				const float *m = j->move;
				at = { m[0] * p.x + m[1] * p.y + m[2] * p.z + m[3], m[4] * p.x + m[5] * p.y + m[6] * p.z + m[7], m[8] * p.x + m[9] * p.y + m[10] * p.z + m[11] };
				normal = unit({ m[0] * n.x + m[1] * n.y + m[2] * n.z, m[4] * n.x + m[5] * n.y + m[6] * n.z, m[8] * n.x + m[9] * n.y + m[10] * n.z });
			};
			by(joints[held.a], c.at, c.normal);
			if (held.w > 0.0f)
			{
				V3 at = p, normal = n;
				by(joints[held.b], at, normal);
				c.at = c.at + (at - c.at) * held.w;
				c.normal = unit(c.normal + (normal - c.normal) * held.w);
			}
			return c;
		};
		for (size_t i = 0; i + 2u < part.index.size(); i += 3u)
			faces.push_back({ { corner(part.index[i]), corner(part.index[i + 1u]), corner(part.index[i + 2u]) }, part.surface });
	}
	if (faces.empty())
		return false;

	V3 lo = faces[0].c[0].at, hi = lo;
	for (const Face &f : faces)
		for (const Corner &c : f.c)
		{
			lo = { std::min(lo.x, c.at.x), std::min(lo.y, c.at.y), std::min(lo.z, c.at.z) };
			hi = { std::max(hi.x, c.at.x), std::max(hi.y, c.at.y), std::max(hi.z, c.at.z) };
		}
	const bool man = isSoldier(sitting.design), structure = isStructure(sitting.design), stands = !sitting.flies;
	const float reach = std::max(std::sqrt(dot(hi - lo, hi - lo)), 0.01f);

	// Where it is seen from: a man from in front, his upper half; a vehicle low, over its front
	// left corner; a building from higher up; an aircraft from a little above, in the air.
	const float turn = man ? 0.42f : 0.66f, rise = man ? 0.10f : structure ? 0.50f : stands ? 0.30f : 0.36f;
	const V3 middle = (lo + hi) * 0.5f;
	Eye eye;
	const V3 from = { std::cos(turn) * std::cos(rise), std::sin(turn) * std::cos(rise), std::sin(rise) };
	eye.at = middle + from * (reach * (structure ? 2.4f : 1.9f));
	eye.ahead = from * -1.0f;
	eye.right = unit(cross(eye.ahead, kUp));
	eye.up = cross(eye.right, eye.ahead);
	{
		float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f;
		for (const Face &f : faces)
			for (const Corner &c : f.c)
			{
				const V3 p = eye.see(c.at);
				x0 = std::min(x0, p.x); x1 = std::max(x1, p.x);
				y0 = std::min(y0, p.y); y1 = std::max(y1, p.y);
			}
		const float w = std::max(x1 - x0, 1e-4f), h = std::max(y1 - y0, 1e-4f);
		if (!man)
		{
			eye.zoom = std::min(aspect * 0.93f / w, 0.86f / h);
			eye.cx = (x0 + x1) * 0.5f * eye.zoom;
			eye.cy = (y0 + y1) * 0.5f * eye.zoom;
		}
		else
		{
			// From the waist up, about his head; what he carries may reach out of the picture.
			V3 head = { 0.0f, 0.0f, 0.0f };
			float all = 0.0f;
			for (const Face &f : faces)
				for (const Corner &c : f.c)
					if (sitting.head.empty() ? c.at.z > lo.z + (hi.z - lo.z) * 0.85f : c.ofHead)
					{
						head = head + c.at;
						all += 1.0f;
					}
			head = all > 0.0f ? head * (1.0f / all) : V3{ middle.x, middle.y, hi.z };
			// (his feet: the lowest there is below his head, not something he has put down beside him)
			float feet = head.z;
			for (const Face &f : faces)
				for (const Corner &c : f.c)
					if (std::fabs(c.at.x - head.x) + std::fabs(c.at.y - head.y) < (hi.z - lo.z) * 0.25f)
						feet = std::min(feet, c.at.z);
			const V3 top = eye.see(head), waist = eye.see({ head.x, head.y, feet + (head.z - feet) * 0.45f });
			const float zoom = 0.74f / std::max(top.y - waist.y, 1e-4f);
			eye.zoom = zoom;
			eye.cx = top.x * zoom + std::clamp(((x0 + x1) * 0.5f - top.x) * zoom, -0.14f, 0.14f);
			eye.cy = waist.y * eye.zoom + 0.5f;
		}
	}

	const Studio &studio = kStudios[sitting.side <= GLA ? sitting.side : Nobody];
	const V3 sun = unit(eye.right * -0.62f + kUp * 0.95f - eye.ahead * 0.55f), back = unit(eye.right * 0.75f + kUp * 0.5f + eye.ahead * 0.8f);

	// What the main light reaches.
	const int kShade = 1024;
	std::vector<float> shade(static_cast<size_t>(kShade) * kShade, -std::numeric_limits<float>::max());
	const V3 sr = unit(cross(kUp, sun)), su = cross(sun, sr);
	const float spread = static_cast<float>(kShade) / (reach * 1.05f);
	const auto toLight = [&](V3 p) {
		const V3 d = p - middle;
		return V3{ dot(d, sr) * spread + static_cast<float>(kShade) * 0.5f, dot(d, su) * spread + static_cast<float>(kShade) * 0.5f, dot(d, sun) };
	};
	for (const Face &f : faces)
	{
		if (f.surface == Lattice || f.surface == Light)
			continue;
		const V3 p[3] = { toLight(f.c[0].at), toLight(f.c[1].at), toLight(f.c[2].at) };
		const float x[3] = { p[0].x, p[1].x, p[2].x }, y[3] = { p[0].y, p[1].y, p[2].y };
		fill(x, y, kShade, kShade, [&](int px, int py, float w0, float w1, float w2) {
			float &d = shade[static_cast<size_t>(py) * kShade + static_cast<size_t>(px)];
			d = std::max(d, w0 * p[0].z + w1 * p[1].z + w2 * p[2].z);
		});
	}
	const auto lit = [&](V3 p, float off, int soft) {
		const V3 q = toLight(p);
		const int cx = static_cast<int>(q.x), cy = static_cast<int>(q.y);
		float open = 0.0f, all = 0.0f;
		for (int y = -2; y <= 2; ++y)
			for (int x = -2; x <= 2; ++x)
			{
				const int px = cx + x * soft, py = cy + y * soft;
				all += 1.0f;
				if (px < 0 || py < 0 || px >= kShade || py >= kShade || shade[static_cast<size_t>(py) * kShade + static_cast<size_t>(px)] <= q.z + off)
					open += 1.0f;
			}
		return open / all;
	};

	const int kFine = 2, H = static_cast<int>(size) * kFine, W = std::max(static_cast<int>(std::lround(static_cast<float>(H) * aspect)), 1);
	struct Point { float depth = std::numeric_limits<float>::max(); int face = -1; float w1 = 0.0f, w2 = 0.0f; };
	std::vector<Point> points(static_cast<size_t>(W) * static_cast<size_t>(H));
	const auto toPicture = [&](V3 p) {
		const V3 s = eye.see(p);
		return V3{ static_cast<float>(W) * 0.5f + s.x * static_cast<float>(H), static_cast<float>(H) * 0.5f - s.y * static_cast<float>(H), s.z };
	};
	for (size_t i = 0; i < faces.size(); ++i)
	{
		const Face &f = faces[i];
		const V3 p[3] = { toPicture(f.c[0].at), toPicture(f.c[1].at), toPicture(f.c[2].at) };
		const float x[3] = { p[0].x, p[1].x, p[2].x }, y[3] = { p[0].y, p[1].y, p[2].y };
		if (f.surface != Lattice && (x[1] - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (y[1] - y[0]) >= 0.0f)
			continue; // seen from behind
		fill(x, y, W, H, [&](int px, int py, float w0, float w1, float w2) {
			const float a = w0 / p[0].z, b = w1 / p[1].z, c = w2 / p[2].z, z = 1.0f / (a + b + c);
			Point &o = points[static_cast<size_t>(py) * static_cast<size_t>(W) + static_cast<size_t>(px)];
			if (z >= o.depth)
				return;
			if (f.surface == Lattice)
			{
				float t[4];
				sample(sheets[2].color.data(), sheets[2].size, (a * f.c[0].u + b * f.c[1].u + c * f.c[2].u) * z, (a * f.c[0].v + b * f.c[1].v + c * f.c[2].v) * z, t);
				if (t[3] < 96.0f)
					return;
			}
			o.depth = z;
			o.face = static_cast<int>(i);
			o.w1 = b * z;
			o.w2 = c * z;
		});
	}

	// How much of the sky the things right beside a point leave open to it.
	const auto openTo = [&](int px, int py, float depth) {
		static const int way[8][2] = { { 1, 0 }, { 0, 1 }, { -1, 0 }, { 0, -1 }, { 1, 1 }, { -1, 1 }, { 1, -1 }, { -1, -1 } };
		float hidden = 0.0f;
		for (int ring = 1; ring <= 2; ++ring)
			for (int k = 0; k < 8; ++k)
			{
				const int step = std::max(H * ring / (k < 4 ? 70 : 95), 1), x = px + way[k][0] * step, y = py + way[k][1] * step;
				if (x < 0 || y < 0 || x >= W || y >= H)
					continue;
				const float nearer = (depth - points[static_cast<size_t>(y) * static_cast<size_t>(W) + static_cast<size_t>(x)].depth) / reach;
				hidden += smooth(0.004f, 0.02f, nearer) * smooth(0.14f, 0.05f, nearer);
			}
		return 1.0f - 0.72f * std::min(hidden / 9.0f, 1.0f);
	};

	std::vector<V3> picture(static_cast<size_t>(size) * size, V3{ 0.0f, 0.0f, 0.0f });
	std::vector<float> across(static_cast<size_t>(W));
	std::vector<V3> line(static_cast<size_t>(W));
	const V3 flat = unit({ eye.ahead.x, eye.ahead.y, 0.0f });
	const float horizon = stands && !man ? eye.see(middle + flat * (reach * 6.0f) - kUp * (middle.z - lo.z)).y : -0.62f;
	for (int py = 0; py < H; ++py)
	{
		for (int px = 0; px < W; ++px)
		{
			const float sx = (static_cast<float>(px) + 0.5f - static_cast<float>(W) * 0.5f) / static_cast<float>(H), sy = 0.5f - (static_cast<float>(py) + 0.5f) / static_cast<float>(H);
			const Point &o = points[static_cast<size_t>(py) * static_cast<size_t>(W) + static_cast<size_t>(px)];
			V3 c;
			if (o.face < 0)
			{
				c = backdrop(sitting.side, studio, sx, sy, horizon, !stands);
				const V3 ray = eye.ahead + eye.right * ((sx + eye.cx) / eye.zoom) + eye.up * ((sy + eye.cy) / eye.zoom);
				if (stands && !man && ray.z < -1e-4f)
				{
					// The floor, and its shadow on it.
					const float far = (lo.z - eye.at.z) / ray.z;
					const V3 p = eye.at + ray * far;
					const V3 d = p - middle;
					const float off = std::sqrt(d.x * d.x + d.y * d.y) / reach;
					V3 floor = studio.floor * (0.8f + 0.4f * clouds(p.x / reach * 9.0f + 40.0f, p.y / reach * 9.0f + 40.0f, 31u));
					floor = floor * (0.45f + 0.85f * lit(p, reach * 0.004f, 4));
					c = mix(floor, studio.floor * 1.1f + studio.low * 0.25f, smooth(2.0f, 14.0f, off));
				}
			}
			else
			{
				const Face &f = faces[static_cast<size_t>(o.face)];
				const float w1 = o.w1, w2 = o.w2, w0 = 1.0f - w1 - w2;
				const auto blend = [&](V3 a, V3 b, V3 e) { return a * w0 + b * w1 + e * w2; };
				const V3 p = blend(f.c[0].at, f.c[1].at, f.c[2].at);
				V3 n = unit(blend(f.c[0].normal, f.c[1].normal, f.c[2].normal));
				const float u = f.c[0].u * w0 + f.c[1].u * w1 + f.c[2].u * w2, v = f.c[0].v * w0 + f.c[1].v * w1 + f.c[2].v * w2;
				const Unpacked &sheet = sheets[f.surface == Track ? 1 : f.surface == Lattice ? 2 : 0];
				float t[4], m[4] = { 128.0f, 128.0f, 150.0f, 0.0f };
				sample(sheet.color.data(), sheet.size, u, v, t);
				const auto linear = [](float value) { const float x = value / 255.0f; return x * x * (0.7f * x + 0.3f); }; // near enough to sRGB
				V3 base = times({ linear(t[2]), linear(t[1]), linear(t[0]) }, blend(f.c[0].color, f.c[1].color, f.c[2].color));
				if (!sheet.material.empty())
				{
					sample(sheet.material.data(), sheet.materialSize, u, v, m);
					const V3 e1 = f.c[1].at - f.c[0].at, e2 = f.c[2].at - f.c[0].at;
					const float u1 = f.c[1].u - f.c[0].u, u2 = f.c[2].u - f.c[0].u, v1 = f.c[1].v - f.c[0].v, v2 = f.c[2].v - f.c[0].v, det = u1 * v2 - u2 * v1;
					if (std::fabs(det) > 1e-12f)
					{
						const V3 tu = unit((e1 * v2 - e2 * v1) * (1.0f / det)), tv = unit((e2 * u1 - e1 * u2) * (1.0f / det));
						n = unit(n - tu * ((m[0] - 128.0f) / 127.0f * 1.2f) - tv * ((m[1] - 128.0f) / 127.0f * 1.2f));
					}
				}
				const V3 eyeward = unit(eye.at - p);
				if (f.surface == Lattice && dot(n, eyeward) < 0.0f)
					n = n * -1.0f;
				if (f.surface == Light)
					c = base * 2.2f;
				else
				{
					const float rough = std::clamp(m[2] / 255.0f, 0.16f, 1.0f), metal = m[3] / 255.0f, open = openTo(px, py, o.depth);
					const float direct = std::max(dot(n, sun), 0.0f) * lit(p + n * (reach * 0.004f), reach * 0.002f, 1), behind = std::max(dot(n, back), 0.0f);
					const V3 round = mix(studio.ground, studio.sky, 0.5f + 0.5f * n.z) * open;
					const V3 dull = base * (1.0f - 0.8f * metal), shiny = mix({ 0.04f, 0.04f, 0.04f }, base, metal);
					c = times(dull, studio.key * direct + round * 1.15f + studio.rim * (behind * 0.35f * open));
					const auto glint = [&](V3 way) {
						const V3 half = unit(way + eyeward);
						const float a = rough * rough, nh = std::max(dot(n, half), 0.0f), d = nh * nh * (a * a - 1.0f) + 1.0f;
						return a * a / (3.14159265f * d * d) / (4.0f * std::max(0.25f, a + 0.1f));
					};
					const float edge = std::pow(1.0f - std::max(dot(n, eyeward), 0.0f), 5.0f);
					const V3 there = n * (2.0f * dot(n, eyeward)) - eyeward;
					const V3 seen = mix(mix(studio.ground, studio.low, 0.5f), studio.sky, smooth(-0.35f, 0.6f, there.z));
					const V3 mirror = shiny + (V3{ 1.0f, 1.0f, 1.0f } - shiny) * (edge * (1.0f - rough) * 0.8f);
					c = c + times(shiny, studio.key) * (direct * std::min(glint(sun), 6.0f)) + times(mirror, studio.rim) * (behind * std::min(glint(back), 4.0f) * open) + times(mirror, seen) * (open * (1.15f - 0.5f * rough));
					c = c + studio.rim * (0.16f * std::pow(1.0f - std::max(dot(n, eyeward), 0.0f), 3.0f) * open * smooth(-0.2f, 0.6f, n.z));
				}
			}
			line[static_cast<size_t>(px)] = c;
		}
		// Onto the picture's points, whatever their shape.
		for (uint32_t x = 0; x < size; ++x)
		{
			const float a = static_cast<float>(x) * static_cast<float>(W) / static_cast<float>(size), b = static_cast<float>(x + 1u) * static_cast<float>(W) / static_cast<float>(size);
			V3 sum = { 0.0f, 0.0f, 0.0f };
			for (int px = static_cast<int>(a); px < W && static_cast<float>(px) < b; ++px)
			{
				const float share = std::min(b, static_cast<float>(px + 1)) - std::max(a, static_cast<float>(px));
				const V3 c = line[static_cast<size_t>(px)];
				// Curved before it is averaged, or bright points leave stairs beside dark ones.
				sum = sum + V3{ c.x / (1.0f + c.x), c.y / (1.0f + c.y), c.z / (1.0f + c.z) } * share;
			}
			V3 &o = picture[static_cast<size_t>(py / kFine) * size + x];
			o = o + sum * (1.0f / ((b - a) * static_cast<float>(kFine)));
		}
	}

	bgra.resize(static_cast<size_t>(size) * size * 4u);
	for (uint32_t y = 0; y < size; ++y)
		for (uint32_t x = 0; x < size; ++x)
		{
			const V3 c = picture[static_cast<size_t>(y) * size + x];
			const float ex = (static_cast<float>(x) + 0.5f) / static_cast<float>(size) - 0.5f, ey = (static_cast<float>(y) + 0.5f) / static_cast<float>(size) - 0.5f;
			const float corner = 1.0f - 0.55f * smooth(0.10f, 0.50f, ex * ex + ey * ey);
			const auto curve = [&](float v) {
				v = std::min(v, 0.985f);
				v = v / (1.0f - v) * 0.92f * corner;
				v = v * (2.51f * v + 0.03f) / (v * (2.43f * v + 0.59f) + 0.14f); // as film does (Narkowicz's fit)
				return static_cast<uint8_t>(std::clamp(toScreen(clamp01(v)) * 255.0f + 0.5f, 0.0f, 255.0f));
			};
			uint8_t *o = &bgra[(static_cast<size_t>(y) * size + x) * 4u];
			o[0] = curve(c.z); o[1] = curve(c.y); o[2] = curve(c.x); o[3] = 255u;
		}
	return true;
}

}
}
}
