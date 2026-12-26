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
// GeneralsX @performance Jarrod Strachan 25/12/2026 See FamSimplify.h. After "Surface Simplification Using Quadric
// Error Metrics" (Garland and Heckbert, 1997): one corner after another is drawn onto a neighbour, those first
// whose going changes the shape least.
/////////////////////////////////////////////////////////////////////////////////
#include "GraphicsDriver/FamSimplify.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace GeneralsX
{
namespace Graphics
{
namespace FamSimplify
{
namespace
{
using Place = std::array<float, 3>;
using Triangle = std::array<uint32_t, 3>;

Place minus(const Place &a, const Place &b) { return { a[0] - b[0], a[1] - b[1], a[2] - b[2] }; }
float dot(const Place &a, const Place &b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
Place cross(const Place &a, const Place &b) { return { a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0] }; }

// The sum of the squares of how far a point is from some planes, each as heavy as its face is large.
struct Quadric
{
	double a[10] = {};

	void plane(const Place &n, float d, double weight)
	{
		const double p[4] = { n[0], n[1], n[2], d };
		for (int i = 0, k = 0; i < 4; ++i)
			for (int j = i; j < 4; ++j, ++k)
				a[k] += weight * p[i] * p[j];
	}
	void add(const Quadric &o)
	{
		for (int k = 0; k < 10; ++k)
			a[k] += o.a[k];
	}
	double at(const Place &p) const
	{
		const double x = p[0], y = p[1], z = p[2];
		return a[0] * x * x + 2.0 * (a[1] * x * y + a[2] * x * z + a[3] * x) + a[4] * y * y + 2.0 * (a[5] * y * z + a[6] * y) + a[7] * z * z + 2.0 * a[8] * z + a[9];
	}
};
struct Move
{
	double cost;
	uint32_t from, to;
};
}

std::vector<uint32_t> fewer(const std::vector<Place> &places, const std::vector<uint32_t> &index, size_t target)
{
	// The points: corners at one place are one.
	std::vector<uint32_t> pointOf(places.size());
	std::vector<Place> points;
	std::vector<uint32_t> sorted(places.size());
	for (size_t i = 0; i < sorted.size(); ++i)
		sorted[i] = static_cast<uint32_t>(i);
	std::sort(sorted.begin(), sorted.end(), [&](uint32_t a, uint32_t b) { return places[a] != places[b] ? places[a] < places[b] : a < b; });
	for (const uint32_t i : sorted)
	{
		if (points.empty() || points.back() != places[i])
			points.push_back(places[i]);
		pointOf[i] = static_cast<uint32_t>(points.size() - 1u);
	}
	std::vector<Triangle> faces;
	for (size_t i = 0; i + 2 < index.size(); i += 3)
	{
		const Triangle t = { index[i], index[i + 1], index[i + 2] };
		const uint32_t a = pointOf[t[0]], b = pointOf[t[1]], c = pointOf[t[2]];
		if (a != b && b != c && c != a)
			faces.push_back(t);
	}

	std::vector<Quadric> shape(points.size());
	std::vector<std::pair<uint32_t, uint32_t>> sides;
	for (const Triangle &t : faces)
		for (int k = 0; k < 3; ++k)
			sides.push_back(std::minmax({ pointOf[t[k]], pointOf[t[(k + 1) % 3]] }));
	std::sort(sides.begin(), sides.end());
	const auto alone = [&](uint32_t a, uint32_t b) {
		const auto [first, last] = std::equal_range(sides.begin(), sides.end(), std::pair<uint32_t, uint32_t>(std::minmax({ a, b })));
		return last - first == 1;
	};
	for (const Triangle &t : faces)
	{
		const Place &p = points[pointOf[t[0]]];
		Place n = cross(minus(points[pointOf[t[1]]], p), minus(points[pointOf[t[2]]], p));
		const float size = std::sqrt(dot(n, n));
		if (size < 1e-12f)
			continue;
		for (float &v : n)
			v /= size;
		for (int k = 0; k < 3; ++k)
			shape[pointOf[t[k]]].plane(n, -dot(n, p), size);
		for (int k = 0; k < 3; ++k) // the rim of an open piece keeps its line
		{
			const uint32_t a = pointOf[t[k]], b = pointOf[t[(k + 1) % 3]];
			if (!alone(a, b))
				continue;
			const Place along = minus(points[b], points[a]);
			Place out = cross(along, n);
			const float length = std::sqrt(dot(out, out));
			if (length < 1e-9f)
				continue;
			for (float &v : out)
				v /= length;
			for (const uint32_t end : { a, b })
				shape[end].plane(out, -dot(out, points[a]), 4.0 * dot(along, along));
		}
	}

	std::vector<std::vector<uint32_t>> around(points.size());
	std::vector<Move> moves;
	std::vector<char> settled(points.size());
	std::vector<uint32_t> becomes(places.size());
	std::vector<std::pair<uint32_t, uint32_t>> pairs, goes;
	while (faces.size() > target)
	{
		for (std::vector<uint32_t> &a : around)
			a.clear();
		for (size_t f = 0; f < faces.size(); ++f)
			for (const uint32_t corner : faces[f])
				around[pointOf[corner]].push_back(static_cast<uint32_t>(f));
		pairs.clear();
		for (const Triangle &t : faces)
			for (int k = 0; k < 3; ++k)
			{
				const uint32_t a = pointOf[t[k]], b = pointOf[t[(k + 1) % 3]];
				pairs.push_back({ a, b });
				pairs.push_back({ b, a });
			}
		std::sort(pairs.begin(), pairs.end());
		pairs.erase(std::unique(pairs.begin(), pairs.end()), pairs.end());
		moves.clear();
		for (const auto &[from, to] : pairs)
		{
			const Place way = minus(points[to], points[from]);
			Quadric both = shape[from];
			both.add(shape[to]);
			moves.push_back({ std::max(both.at(points[to]), 0.0) + 1e-6 * dot(way, way), from, to });
		}
		// (their numbers settle a tie, so that it comes out the same everywhere)
		std::sort(moves.begin(), moves.end(), [](const Move &a, const Move &b) { return a.cost != b.cost ? a.cost < b.cost : a.from != b.from ? a.from < b.from : a.to < b.to; });

		std::fill(settled.begin(), settled.end(), char(0));
		for (size_t i = 0; i < becomes.size(); ++i)
			becomes[i] = static_cast<uint32_t>(i);
		const size_t before = faces.size(), wanted = std::max(target, before - before / 4u); // the cheapest first, then all are looked at again
		size_t left = before;
		for (const Move &m : moves)
		{
			if (left <= wanted)
				break;
			if (settled[m.from] || settled[m.to])
				continue;
			// Each corner there needs one of its own kind to go to, or the picture would tear.
			goes.clear();
			bool good = true;
			size_t lost = 0;
			for (const uint32_t f : around[m.from])
			{
				uint32_t mine = 0, other = 0;
				bool shared = false;
				for (const uint32_t corner : faces[f])
				{
					if (pointOf[corner] == m.from)
						mine = corner;
					else if (pointOf[corner] == m.to)
					{
						other = corner;
						shared = true;
					}
				}
				if (!shared)
					continue;
				++lost;
				const auto same = std::find_if(goes.begin(), goes.end(), [&](const auto &g) { return g.first == mine; });
				if (same == goes.end())
					goes.push_back({ mine, other });
				else
					good = good && same->second == other;
			}
			for (size_t i = 0; good && i < around[m.from].size(); ++i)
			{
				const Triangle &t = faces[around[m.from][i]];
				Place was[3], is[3];
				bool shared = false, has = false;
				for (int k = 0; k < 3; ++k)
				{
					const uint32_t p = pointOf[t[k]];
					was[k] = is[k] = points[p];
					if (p == m.from)
					{
						is[k] = points[m.to];
						has = std::any_of(goes.begin(), goes.end(), [&](const auto &g) { return g.first == t[k]; });
					}
					shared = shared || p == m.to;
				}
				if (shared)
					continue;
				const Place a = cross(minus(was[1], was[0]), minus(was[2], was[0])), b = cross(minus(is[1], is[0]), minus(is[2], is[0]));
				good = has && dot(a, b) > 0.35f * std::sqrt(dot(a, a) * dot(b, b));
			}
			if (!good || lost == 0)
				continue;
			for (const auto &[mine, other] : goes)
				becomes[mine] = other;
			shape[m.to].add(shape[m.from]);
			left -= lost;
			for (const uint32_t point : { m.from, m.to })
				for (const uint32_t f : around[point])
					for (const uint32_t corner : faces[f])
						settled[pointOf[corner]] = 1;
		}
		std::vector<Triangle> next;
		next.reserve(left);
		for (const Triangle &t : faces)
		{
			const Triangle n = { becomes[t[0]], becomes[t[1]], becomes[t[2]] };
			const uint32_t a = pointOf[n[0]], b = pointOf[n[1]], c = pointOf[n[2]];
			if (a != b && b != c && c != a)
				next.push_back(n);
		}
		if (next.size() == faces.size())
			break;
		faces.swap(next);
	}
	std::vector<uint32_t> out;
	out.reserve(faces.size() * 3u);
	for (const Triangle &t : faces)
		out.insert(out.end(), t.begin(), t.end());
	return out;
}
}
}
}
