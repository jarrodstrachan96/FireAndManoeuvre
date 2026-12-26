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

// FILE: FamModelsMountains.cpp /////////////////////////////////////////////////////////////
// Fire & Manoeuvre: the snowy mountains of the campaign, remade from the game's own shapes; see
// remake() in FamModel.h.
/////////////////////////////////////////////////////////////////////////////////

// GeneralsX @feature Jarrod Strachan 24/12/2026 New models: mountains.
#include "FamModelBuilder.h"

#include <array>
#include <map>
#include <set>

namespace GeneralsX
{
namespace Graphics
{
namespace FamModel
{
namespace
{
float cellValue(int x, int y, int z)
{
	uint32_t h = static_cast<uint32_t>(x) * 0x8da6b343u ^ static_cast<uint32_t>(y) * 0xd8163841u ^ static_cast<uint32_t>(z) * 0xcb1ab31fu;
	h = (h ^ (h >> 15)) * 0x2c1b3c6du;
	h = (h ^ (h >> 12)) * 0x297a2d39u;
	return static_cast<float>((h ^ (h >> 15)) & 0xffffu) / 65535.0f;
}
// 0..1, changing smoothly from one unit of space to the next.
float waver(V3 p)
{
	const int x = static_cast<int>(std::floor(p.x)), y = static_cast<int>(std::floor(p.y)), z = static_cast<int>(std::floor(p.z));
	const auto ease = [](float t) { return t * t * (3.0f - 2.0f * t); };
	const float fx = ease(p.x - static_cast<float>(x)), fy = ease(p.y - static_cast<float>(y)), fz = ease(p.z - static_cast<float>(z));
	float all = 0.0f;
	for (int k = 0; k < 8; ++k)
		all += cellValue(x + (k & 1), y + ((k >> 1) & 1), z + (k >> 2)) * ((k & 1) ? fx : 1.0f - fx) * ((k & 2) ? fy : 1.0f - fy) * ((k & 4) ? fz : 1.0f - fz);
	return all;
}
float crease(V3 p) { return 1.0f - std::fabs(waver(p) * 2.0f - 1.0f); }
float ramp(float from, float to, float x)
{
	const float t = std::clamp((x - from) / (to - from), 0.0f, 1.0f);
	return t * t * (3.0f - 2.0f * t);
}
bool begins(const std::string &name, const char *with) { return name.rfind(with, 0) == 0; }

struct Box { V3 lo = { 1e9f, 1e9f, 1e9f }, hi = { -1e9f, -1e9f, -1e9f }; };
Box boxOf(const Original &o)
{
	Box b;
	for (size_t i = 0; i + 2u < o.position.size(); i += 3u)
	{
		const V3 p = { o.position[i], o.position[i + 1u], o.position[i + 2u] };
		b.lo = { std::min(b.lo.x, p.x), std::min(b.lo.y, p.y), std::min(b.lo.z, p.z) };
		b.hi = { std::max(b.hi.x, p.x), std::max(b.hi.y, p.y), std::max(b.hi.z, p.z) };
	}
	return b;
}

struct Ground
{
	int cuts;          // each edge of the game's is cut into so many
	float round;       // how far it is rounded between the corners, 0..1
	float rough, fine; // how far rock stands out and in, in units; and the size of what does
	float snow;        // more or less of it
	const std::vector<Box> *kept; // what stands there: the ground under those stays where it is
};

// The same shape with many more corners: rounded, broken by crags where it is steep, snow where it is not.
void refine(const Original &from, const Ground &ground, Part &out)
{
	const size_t corners = from.position.size() / 3u;
	const auto at = [&](uint32_t i) { return V3{ from.position[i * 3u], from.position[i * 3u + 1u], from.position[i * 3u + 2u] }; };
	// Corners in one place turn the light alike, however many the game has there.
	std::map<std::array<int, 3>, V3> turned;
	const auto spot = [](V3 p) { return std::array<int, 3>{ static_cast<int>(std::lround(p.x * 50.0f)), static_cast<int>(std::lround(p.y * 50.0f)), static_cast<int>(std::lround(p.z * 50.0f)) }; };
	for (size_t t = 0; t + 2u < from.index.size(); t += 3u)
	{
		if (from.index[t] >= corners || from.index[t + 1u] >= corners || from.index[t + 2u] >= corners)
			return;
		const V3 a = at(from.index[t]), b = at(from.index[t + 1u]), c = at(from.index[t + 2u]), n = cross(b - a, c - a);
		for (V3 p : { a, b, c })
		{
			V3 &sum = turned.emplace(spot(p), V3{ 0.0f, 0.0f, 0.0f }).first->second;
			sum = sum + n;
		}
	}
	const auto relief = [&](V3 p, float steep) {
		const V3 q = p * (1.0f / ground.fine), l = { q.x, q.y, q.z * 2.4f }; // in layers
		const float crags = (crease(l * 0.5f) - 0.5f) * 0.9f + (crease(l * 1.3f + V3{ 7.0f, 1.0f, 4.0f }) - 0.5f) * 0.5f + (waver(l * 3.1f) - 0.5f) * 0.25f;
		const float drifts = (waver({ q.x * 0.35f, q.y * 0.35f, 0.5f }) - 0.5f) * 0.5f;
		return ground.rough * (drifts + (crags - drifts) * steep);
	};
	const int n = ground.cuts;
	for (size_t t = 0; t + 2u < from.index.size(); t += 3u)
	{
		const V3 p[3] = { at(from.index[t]), at(from.index[t + 1u]), at(from.index[t + 2u]) };
		const V3 face = cross(p[1] - p[0], p[2] - p[0]);
		if (dot(face, face) < 1e-8f)
			continue;
		const V3 m[3] = { unit(turned[spot(p[0])]), unit(turned[spot(p[1])]), unit(turned[spot(p[2])]) };
		struct Point { V3 at, normal; uint8_t color[3]; int known[3] = { -1, -1, -1 }; };
		std::vector<Point> points;
		const auto place = [n](int i, int j) { return static_cast<size_t>(i * (2 * n + 3 - i) / 2 + j); };
		for (int i = 0; i <= n; ++i)
			for (int j = 0; j <= n - i; ++j)
			{
				const float w[3] = { static_cast<float>(n - i - j) / static_cast<float>(n), static_cast<float>(i) / static_cast<float>(n), static_cast<float>(j) / static_cast<float>(n) };
				V3 flat = { 0.0f, 0.0f, 0.0f }, bulge = flat, up = flat;
				for (int k = 0; k < 3; ++k)
				{
					flat = flat + p[k] * w[k];
					up = up + m[k] * w[k];
				}
				for (int k = 0; k < 3; ++k)
					bulge = bulge + (flat - m[k] * dot(flat - p[k], m[k])) * w[k];
				up = unit(up);
				float free = 1.0f;
				for (const Box &b : *ground.kept)
				{
					const V3 middle = (b.lo + b.hi) * 0.5f, off = flat - V3{ middle.x, middle.y, std::clamp(flat.z, b.lo.z, b.hi.z) };
					const float reach = std::max(b.hi.x - b.lo.x, b.hi.y - b.lo.y) * 0.6f, far = std::sqrt(dot(off, off));
					free = std::min(free, ramp(reach, reach * 1.6f + 22.0f, far));
				}
				const V3 base = flat + (bulge - flat) * (ground.round * free);
				const float steep = 1.0f - ramp(0.60f, 0.97f, up.z + (waver(base * (0.45f / ground.fine)) - 0.5f) * 0.6f);
				const auto lifted = [&](V3 q) { return relief(q, steep) * (0.12f + 0.88f * free); };
				// Which way it faces then: from how much higher it is a little to either side.
				const V3 side = unit(cross(up, std::fabs(up.x) < 0.7f ? V3{ 1.0f, 0.0f, 0.0f } : V3{ 0.0f, 1.0f, 0.0f })), ahead = cross(up, side);
				const float step = ground.fine * 0.12f, here = lifted(base);
				Point q;
				q.at = base + up * here;
				q.normal = unit(up - side * ((lifted(base + side * step) - here) / step) - ahead * ((lifted(base + ahead * step) - here) / step));
				const float lies = q.normal.z * 0.6f + up.z * 0.4f + ground.snow + (waver(base * (0.5f / ground.fine)) - 0.5f) * 0.36f + (waver(base * (1.9f / ground.fine)) - 0.5f) * 0.42f + (waver(base * (6.5f / ground.fine)) - 0.5f) * 0.34f;
				const float snow = ramp(0.53f, 0.66f, lies), warm = waver(base * (0.6f / ground.fine) + V3{ 9.0f, 2.0f, 5.0f });
				const float rock[3] = { 0.45f + 0.10f * warm, 0.43f + 0.085f * warm, 0.415f + 0.07f * warm }, white[3] = { 0.87f, 0.90f, 0.95f };
				for (int k = 0; k < 3; ++k)
					q.color[k] = static_cast<uint8_t>(255.0f * (rock[k] + (white[k] - rock[k]) * snow));
				points.push_back(q);
			}
		const auto triangle = [&](size_t a, size_t b, size_t c) {
			const V3 f = cross(points[b].at - points[a].at, points[c].at - points[a].at);
			const int axis = std::fabs(f.z) >= std::max(std::fabs(f.x), std::fabs(f.y)) * 0.8f ? 2 : std::fabs(f.x) > std::fabs(f.y) ? 0 : 1; // the picture lies on it from there
			for (const size_t i : { a, b, c })
			{
				Point &q = points[i];
				if (q.known[axis] < 0)
				{
					q.known[axis] = static_cast<int>(out.vertices.size());
					const float across = 1.0f / (ground.fine * 1.5f), u = axis == 0 ? q.at.y : q.at.x, v = axis == 2 ? q.at.y : q.at.z;
					Vertex o = { { q.at.x, q.at.y, q.at.z }, { q.normal.x, q.normal.y, q.normal.z }, { u * across, v * across }, { q.color[0], q.color[1], q.color[2] } };
					out.vertices.push_back(o);
				}
				out.index.push_back(static_cast<uint16_t>(q.known[axis]));
			}
		};
		if (out.vertices.size() + points.size() * 3u > 65535u)
			return; // (never: 45 at most of each of its 933)
		for (int i = 0; i < n; ++i)
			for (int j = 0; j < n - i; ++j)
			{
				triangle(place(i, j), place(i + 1, j), place(i, j + 1));
				if (j < n - i - 1)
					triangle(place(i + 1, j), place(i + 1, j + 1), place(i, j + 1));
			}
	}
}

void nothing(Builder &) {}
}

void remake(const std::vector<Original> &originals, std::vector<Part> &parts)
{
	static std::set<std::string> s_names; // parts only point to theirs
	std::vector<Box> standing;
	const std::vector<Box> none;
	for (const Original &o : originals)
		if (!begins(o.name, "AVMNT") && !begins(o.name, "BOX") && !o.position.empty())
			standing.push_back(boxOf(o));
	Builder b{ parts };
	int trees = 0;
	for (const Original &o : originals)
	{
		const char *name = s_names.insert(o.name).first->c_str();
		const Box box = boxOf(o);
		if (o.position.empty() || begins(o.name, "BOX"))
			continue;
		if (begins(o.name, "TREE"))
		{
			b.on(name, o.name, name, Leaves);
			const float high = box.hi.z - box.lo.z, wide = std::max(box.hi.x - box.lo.x, box.hi.y - box.lo.y) * 0.5f;
			b.aim({ (box.lo.x + box.hi.x) * 0.5f, (box.lo.y + box.hi.y) * 0.5f, box.lo.z }, 0.0f, 137.5f * static_cast<float>(trees++));
			b.tree(FamLeaves::Kind::Spruce, { { 0.0f, 0.0f, high * 0.54f }, { wide, wide, high * 0.46f }, { 0.0f, 0.0f, 0.0f }, { 128, 146, 138 }, { 74, 62, 52 } }, 0.6f);
			continue;
		}
		b.on(name, o.name, name, Rock);
		Part &part = parts[static_cast<size_t>(b.part)];
		const float size = std::max({ box.hi.x - box.lo.x, box.hi.y - box.lo.y, box.hi.z - box.lo.z });
		if (begins(o.name, "AVMNT"))
			refine(o, { 7, 0.55f, 15.0f, 26.0f, -0.20f, &standing }, part);
		else if (begins(o.name, "ROCK"))
			refine(o, { 2, 0.4f, 1.1f, 7.0f, -0.12f, &none }, part);
		else // stones, and balls of snow
			refine(o, { 2, 0.7f, size * 0.12f, size * 0.6f, begins(o.name, "BOULDER") ? 0.0f : 1.5f, &none }, part);
	}
}

const std::vector<Design> &designsMountains()
{
	static const std::vector<Design> s_designs = [] {
		std::vector<Design> all = { grown({ "avmnt_a", { "avmnt_b", "avmnt_c" }, {}, {}, nothing, false, false, 256u }) };
		all.front().remade = true;
		return all;
	}();
	return s_designs;
}

}
}
}
