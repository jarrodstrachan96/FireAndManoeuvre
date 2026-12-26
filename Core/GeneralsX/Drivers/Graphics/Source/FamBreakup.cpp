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

// FILE: FamBreakup.cpp //////////////////////////////////////////////////////////
// Fire & Manoeuvre: takes a model apart for its destruction; see FamModel.h.
// GeneralsX @feature Jarrod Strachan 23/12/2026 Buildings and vehicles break up into pieces of their own.
/////////////////////////////////////////////////////////////////////////////////
#include "FamModelBuilder.h"

#include <array>
#include <cstring>
#include <map>
#include <numeric>
#include <string>
#include <unordered_map>

namespace GeneralsX
{
namespace Graphics
{
namespace FamModel
{
namespace
{
struct Box
{
	V3 lo = { 1e9f, 1e9f, 1e9f }, hi = { -1e9f, -1e9f, -1e9f };
	void add(V3 p)
	{
		lo = { std::min(lo.x, p.x), std::min(lo.y, p.y), std::min(lo.z, p.z) };
		hi = { std::max(hi.x, p.x), std::max(hi.y, p.y), std::max(hi.z, p.z) };
	}
	void add(const Box &b) { add(b.lo); add(b.hi); }
	V3 size() const { return hi - lo; }
	V3 middle() const { return (lo + hi) * 0.5f; }
	float across() const { const V3 s = size(); return std::sqrt(dot(s, s)); }
	// How far apart two are; 0 if they touch.
	float to(const Box &b) const
	{
		const V3 d = { std::max({ lo.x - b.hi.x, b.lo.x - hi.x, 0.0f }), std::max({ lo.y - b.hi.y, b.lo.y - hi.y, 0.0f }), std::max({ lo.z - b.hi.z, b.lo.z - hi.z, 0.0f }) };
		return std::sqrt(dot(d, d));
	}
};

V3 at(const Vertex &v) { return { v.position[0], v.position[1], v.position[2] }; }

// A solid, or a part of one: triangles, three corners each.
struct Lump
{
	std::vector<Vertex> corners;
	size_t part = 0;
	bool open = false; // cut: one can see into it
	Box box;
	void measure()
	{
		box = Box();
		for (const Vertex &v : corners)
			box.add(at(v));
	}
};

// The solids a part is made of: triangles that share corners.
void solids(const Part &part, size_t number, std::vector<Lump> &out)
{
	std::map<std::array<int, 3>, int> places;
	std::vector<int> place(part.vertices.size());
	for (size_t i = 0; i < place.size(); ++i)
	{
		const std::array<int, 3> key = { static_cast<int>(std::lround(part.vertices[i].position[0] * 200.0f)), static_cast<int>(std::lround(part.vertices[i].position[1] * 200.0f)), static_cast<int>(std::lround(part.vertices[i].position[2] * 200.0f)) };
		place[i] = places.emplace(key, static_cast<int>(places.size())).first->second;
	}
	std::vector<int> parent(places.size());
	std::iota(parent.begin(), parent.end(), 0);
	const auto root = [&](int i) {
		while (parent[static_cast<size_t>(i)] != i)
			i = parent[static_cast<size_t>(i)] = parent[static_cast<size_t>(parent[static_cast<size_t>(i)])];
		return i;
	};
	for (size_t t = 0; t + 2u < part.index.size(); t += 3u)
		for (size_t k = 1; k < 3u; ++k)
			parent[static_cast<size_t>(root(place[part.index[t + k]]))] = root(place[part.index[t]]);
	std::map<int, size_t> lumps;
	for (size_t t = 0; t + 2u < part.index.size(); t += 3u)
	{
		const auto [found, fresh] = lumps.emplace(root(place[part.index[t]]), out.size());
		if (fresh)
		{
			out.emplace_back();
			out.back().part = number;
		}
		for (size_t k = 0; k < 3u; ++k)
			out[found->second].corners.push_back(part.vertices[part.index[t + k]]);
	}
}

Vertex between(const Vertex &a, const Vertex &b, float t)
{
	Vertex v;
	for (int k = 0; k < 3; ++k)
	{
		v.position[k] = a.position[k] + (b.position[k] - a.position[k]) * t;
		v.normal[k] = a.normal[k] + (b.normal[k] - a.normal[k]) * t;
		v.color[k] = static_cast<uint8_t>(std::lround(static_cast<float>(a.color[k]) + (static_cast<float>(b.color[k]) - static_cast<float>(a.color[k])) * t));
	}
	const V3 n = unit({ v.normal[0], v.normal[1], v.normal[2] });
	v.normal[0] = n.x; v.normal[1] = n.y; v.normal[2] = n.z;
	v.uv[0] = a.uv[0] + (b.uv[0] - a.uv[0]) * t;
	v.uv[1] = a.uv[1] + (b.uv[1] - a.uv[1]) * t;
	return v;
}

// What of it lies on either side of a plane.
void cut(const Lump &from, V3 normal, float d, Lump &below, Lump &above)
{
	for (size_t t = 0; t + 2u < from.corners.size(); t += 3u)
		for (int side = 0; side < 2; ++side)
		{
			const float sign = side ? 1.0f : -1.0f;
			std::vector<Vertex> kept;
			for (size_t k = 0; k < 3u; ++k)
			{
				const Vertex &a = from.corners[t + k], &b = from.corners[t + (k + 1u) % 3u];
				const float da = (dot(at(a), normal) - d) * sign, db = (dot(at(b), normal) - d) * sign;
				if (da >= 0.0f)
					kept.push_back(a);
				if ((da > 0.0f && db < 0.0f) || (da < 0.0f && db > 0.0f))
					kept.push_back(between(a, b, da / (da - db)));
			}
			std::vector<Vertex> &out = (side ? above : below).corners;
			for (size_t k = 2; k < kept.size(); ++k)
			{
				const V3 n = cross(at(kept[k - 1u]) - at(kept[0]), at(kept[k]) - at(kept[0]));
				if (dot(n, n) > 1e-10f)
					out.insert(out.end(), { kept[0], kept[k - 1u], kept[k] });
			}
		}
	below.part = above.part = from.part;
	below.open = above.open = true;
	below.measure();
	above.measure();
}

// Cuts what is larger than most, askew, until nothing is.
void cutDown(Lump lump, float most, uint32_t &seed, std::vector<Lump> &out)
{
	const V3 s = lump.box.size();
	const float longest = std::max({ s.x, s.y, s.z });
	if (longest <= most || out.size() > 1500u)
	{
		out.push_back(std::move(lump));
		return;
	}
	const auto any = [&](float from, float to) { seed = seed * 1664525u + 1013904223u; return from + (to - from) * static_cast<float>((seed >> 12) & 0xffffu) / 65535.0f; };
	const V3 way = longest == s.x ? V3{ 1.0f, 0.0f, 0.0f } : longest == s.y ? V3{ 0.0f, 1.0f, 0.0f } : V3{ 0.0f, 0.0f, 1.0f };
	const V3 normal = unit(way + V3{ any(-0.3f, 0.3f), any(-0.3f, 0.3f), any(-0.3f, 0.3f) });
	Lump below, above;
	cut(lump, normal, dot(lump.box.middle() + way * (longest * any(-0.1f, 0.1f)), normal), below, above);
	if (below.corners.empty() || above.corners.empty())
	{
		out.push_back(std::move(lump));
		return;
	}
	cutDown(std::move(below), most, seed, out);
	cutDown(std::move(above), most, seed, out);
}

struct Heap { std::vector<size_t> lumps; Box box; size_t corners = 0; };

struct Same
{
	size_t operator()(const Vertex &v) const { return std::hash<std::string_view>()(std::string_view(reinterpret_cast<const char *>(&v), offsetof(Vertex, color) + 3u)); }
	bool operator()(const Vertex &a, const Vertex &b) const { return std::memcmp(&a, &b, offsetof(Vertex, color) + 3u) == 0; }
};

// The lumps of a heap put together again, by the parts they came from.
Piece assembled(const Heap &heap, const std::vector<Lump> &lumps, const std::vector<Part> &from)
{
	Piece piece;
	std::map<size_t, size_t> parts;
	std::vector<std::unordered_map<Vertex, uint16_t, Same, Same>> known;
	for (const size_t l : heap.lumps)
	{
		const Lump &lump = lumps[l];
		const auto [found, fresh] = parts.emplace(lump.part, piece.parts.size());
		if (fresh)
		{
			const Part &source = from[lump.part];
			piece.parts.push_back({ source.name, source.bones, source.follows, source.surface, {}, {} });
			known.emplace_back();
		}
		Part &part = piece.parts[found->second];
		const auto put = [&](const Vertex &v) {
			const auto [place, added] = known[found->second].emplace(v, static_cast<uint16_t>(part.vertices.size()));
			if (added)
				part.vertices.push_back(v);
			part.index.push_back(place->second);
		};
		for (const Vertex &v : lump.corners)
			put(v);
		// The inside of what was cut open, in the dark.
		for (size_t t = 0; lump.open && t + 2u < lump.corners.size(); t += 3u)
			for (const size_t k : { 0u, 2u, 1u })
			{
				Vertex v = lump.corners[t + k];
				for (int c = 0; c < 3; ++c)
				{
					v.normal[c] = -v.normal[c];
					v.color[c] = static_cast<uint8_t>(v.color[c] / 3u);
				}
				put(v);
			}
	}
	const V3 m = heap.box.middle(), h = heap.box.size() * 0.5f;
	piece.middle[0] = m.x; piece.middle[1] = m.y; piece.middle[2] = m.z;
	piece.half[0] = std::max(h.x, 0.1f); piece.half[1] = std::max(h.y, 0.1f); piece.half[2] = std::max(h.z, 0.1f);
	return piece;
}

const size_t kMostCorners = 27000u; // twice that with the insides: what 16 bits can count

// Small things go with the nearest large one; then the smallest with their neighbours, until there are few enough.
void gather(const std::vector<Lump> &lumps, float small, size_t most, std::vector<Heap> &heaps)
{
	std::vector<size_t> crumbs;
	for (size_t i = 0; i < lumps.size(); ++i)
		if (lumps[i].box.across() < small)
			crumbs.push_back(i);
		else
			heaps.push_back({ { i }, lumps[i].box, lumps[i].corners.size() });
	const auto nearest = [&](const Box &box, size_t corners, size_t but) {
		size_t best = heaps.size();
		float least = 1e9f;
		for (size_t h = 0; h < heaps.size(); ++h)
		{
			if (h == but || heaps[h].corners + corners > kMostCorners)
				continue;
			const V3 apart = heaps[h].box.middle() - box.middle();
			const float d = heaps[h].box.to(box) + 0.05f * std::sqrt(dot(apart, apart));
			if (d < least)
			{
				least = d;
				best = h;
			}
		}
		return best;
	};
	for (const size_t i : crumbs)
	{
		const size_t h = nearest(lumps[i].box, lumps[i].corners.size(), heaps.size());
		if (h == heaps.size())
			heaps.push_back({ { i }, lumps[i].box, lumps[i].corners.size() });
		else
		{
			heaps[h].lumps.push_back(i);
			heaps[h].box.add(lumps[i].box);
			heaps[h].corners += lumps[i].corners.size();
		}
	}
	while (heaps.size() > most)
	{
		const size_t least = static_cast<size_t>(std::min_element(heaps.begin(), heaps.end(), [](const Heap &a, const Heap &b) { return a.box.across() < b.box.across(); }) - heaps.begin());
		const size_t to = nearest(heaps[least].box, heaps[least].corners, least);
		if (to == heaps.size())
			break;
		heaps[to].lumps.insert(heaps[to].lumps.end(), heaps[least].lumps.begin(), heaps[least].lumps.end());
		heaps[to].box.add(heaps[least].box);
		heaps[to].corners += heaps[least].corners;
		heaps.erase(heaps.begin() + static_cast<std::ptrdiff_t>(least));
	}
}
}

void breakUp(int design, const float team[3], const Look &look, std::vector<Piece> &pieces)
{
	pieces.clear();
	if (design < 0 || design >= count() || isSoldier(design))
		return;
	std::vector<Part> parts;
	make(design, team, look, 0.262f, parts);
	std::vector<Lump> lumps;
	std::vector<Heap> heaps;
	if (isStructure(design))
	{
		std::vector<Lump> all;
		for (size_t p = 0; p < parts.size(); ++p)
			if (parts[p].surface != Light)
				solids(parts[p], p, all);
		Box whole;
		for (Lump &l : all)
		{
			l.measure();
			whole.add(l.box);
		}
		if (all.empty())
			return;
		const V3 s = whole.size();
		const float most = std::max(std::max(s.x, s.y) / 5.0f, 9.0f);
		uint32_t seed = 11u;
		for (Lump &l : all)
			if (l.box.hi.z > whole.lo.z + 2.2f) // (the slabs it stands on stay)
				cutDown(std::move(l), most, seed, lumps);
		gather(lumps, most * 0.42f, kMostPieces, heaps);
	}
	else
	{
		Look wreck = look;
		wreck.wear = Burnt;
		std::vector<Part> left;
		make(design, team, wreck, 0.262f, left);
		const auto isLeft = [&](const Part &part) { return std::any_of(left.begin(), left.end(), [&](const Part &p) { return std::strcmp(p.name, part.name) == 0; }); };
		const auto turns = [](const char *name) {
			for (const char *n : { "WHEEL", "TIRE", "ROTOR", "FAN", "PROP" })
				if (std::strncmp(name, n, std::strlen(n)) == 0)
					return true;
			return false;
		};
		std::vector<size_t> scraps;
		for (size_t p = 0; p < parts.size(); ++p)
		{
			const Part &part = parts[p];
			if (part.surface != Skin)
				continue;
			if (!isLeft(part))
			{
				Lump l;
				l.part = p;
				for (const uint16_t i : part.index)
					l.corners.push_back(part.vertices[i]);
				l.measure();
				lumps.push_back(std::move(l));
				// A turret takes along what is on it.
				Heap heap = { { lumps.size() - 1u }, lumps.back().box, lumps.back().corners.size() };
				for (size_t h = heaps.size(); !turns(part.name) && h-- > 0u;)
				{
					if (turns(parts[lumps[heaps[h].lumps[0]].part].name) || heaps[h].box.to(heap.box) > 0.3f)
						continue;
					heap.lumps.insert(heap.lumps.end(), heaps[h].lumps.begin(), heaps[h].lumps.end());
					heap.box.add(heaps[h].box);
					heap.corners += heaps[h].corners;
					heaps.erase(heaps.begin() + static_cast<std::ptrdiff_t>(h));
				}
				heaps.push_back(std::move(heap));
			}
			else if (part.follows == nullptr)
			{
				std::vector<Lump> small;
				solids(part, p, small);
				for (Lump &l : small)
				{
					l.measure();
					if (l.box.across() > 1.6f && l.box.across() < 8.0f)
					{
						scraps.push_back(lumps.size());
						lumps.push_back(std::move(l));
					}
				}
			}
		}
		// Some of the larger scraps, from all over it.
		std::stable_sort(scraps.begin(), scraps.end(), [&](size_t a, size_t b) { return lumps[a].box.across() > lumps[b].box.across(); });
		const size_t among = std::min<size_t>(scraps.size(), 28u), wanted = std::min<size_t>(among, 7u);
		for (size_t i = 0; i < wanted; ++i)
		{
			const size_t l = scraps[i * among / wanted];
			heaps.push_back({ { l }, lumps[l].box, lumps[l].corners.size() });
		}
		for (Lump &l : lumps)
			for (Vertex &v : l.corners)
				for (uint8_t &c : v.color)
					c = static_cast<uint8_t>(26u + c * 2u / 5u);
	}
	for (const Heap &heap : heaps)
		if (heap.corners > 0u && heap.corners <= kMostCorners)
			pieces.push_back(assembled(heap, lumps, parts));
}

}
}
}
