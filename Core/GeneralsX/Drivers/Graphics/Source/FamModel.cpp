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

// FILE: FamModel.cpp ////////////////////////////////////////////////////////////
// Fire & Manoeuvre: original models; see FamModel.h. The drawing tools, the skin and its paint.
/////////////////////////////////////////////////////////////////////////////////

#include "FamModelBuilder.h"

#include <array>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <map>
#include <memory>
#include <mutex>
#include <numeric>
#include <string>
#include <thread>
#if defined(FAM_HAVE_ZLIB)
#include <zlib.h>
#endif
#if defined(__ARM_NEON) || defined(_M_ARM64)
#include <arm_neon.h>
#elif defined(__SSE2__) || defined(_M_X64)
#include <emmintrin.h>
#endif
#if defined(__APPLE__)
#include <pthread.h>
#include <sys/qos.h>
#elif defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#ifdef _WIN32 // (windows.h takes these words for itself)
#undef near
#undef far
#undef small
#endif

namespace GeneralsX
{
namespace Graphics
{
namespace FamModel
{
namespace
{
thread_local Pace t_pace = Pace::Hurry;
std::atomic<bool> s_leave{ false };
}

void leaveUnfinished()
{
	s_leave = true;
}

namespace
{
std::atomic<unsigned> s_threads{ std::clamp(std::thread::hardware_concurrency() / 2u, 1u, 8u) };
}
void useThreads(unsigned each)
{
	s_threads = std::max(each, 1u);
}

void setPace(Pace pace)
{
	t_pace = pace;
#if defined(__APPLE__)
	// (the lowest of these is kept to the slow cores; the game's own thread comes before the others)
	pthread_set_qos_class_self_np(pace == Pace::Gentle ? QOS_CLASS_UTILITY : pace == Pace::Spare ? QOS_CLASS_DEFAULT : QOS_CLASS_USER_INITIATED, 0);
#elif defined(_WIN32)
	SetThreadPriority(GetCurrentThread(), pace == Pace::Hurry ? THREAD_PRIORITY_NORMAL : THREAD_PRIORITY_BELOW_NORMAL);
#endif
}

namespace
{
// Runs it on so many threads, this one among them. (a new thread does not take over a lower priority)
template <class F> void together(unsigned threads, const F &work)
{
	std::vector<std::thread> crew;
	for (; threads > 1u; --threads)
		crew.emplace_back([&work, pace = t_pace] {
			if (pace != Pace::Hurry)
				setPace(pace);
			work();
		});
	work();
	for (std::thread &t : crew)
		t.join();
}

// Triangles just put in, straight: cut until they can follow the bend, then bent.
void give(Part &part, size_t from, const Builder &b)
{
	if (part.vertices.size() > 65535u)
		return; // more than a part holds: make() starts again with a coarser grain
	std::vector<std::array<uint16_t, 3>> todo;
	for (size_t i = from; i + 2 < part.index.size(); i += 3)
		todo.push_back({ part.index[i], part.index[i + 1], part.index[i + 2] });
	const size_t first = *std::min_element(part.index.begin() + static_cast<std::ptrdiff_t>(from), part.index.end());
	part.index.resize(from);
	std::map<std::pair<uint16_t, uint16_t>, uint16_t> halves;
	auto at = [&](uint16_t i) { const float *p = part.vertices[i].position; return V3{ p[0], p[1], p[2] }; };
	while (!todo.empty())
	{
		const std::array<uint16_t, 3> t = todo.back();
		todo.pop_back();
		size_t longest = 0;
		float most = 0.0f, high = 0.0f;
		for (size_t k = 0; k < 3; ++k)
		{
			const V3 a = at(t[k]), d = at(t[(k + 1) % 3]) - a;
			high = std::max(high, a.z);
			if (dot(d, d) > most * 1.0001f)
				most = dot(d, d), longest = k;
		}
		if (most < b.grain || high < 1.6f || part.vertices.size() > 60000u)
		{
			part.index.insert(part.index.end(), t.begin(), t.end());
			continue;
		}
		const uint16_t i = t[longest], j = t[(longest + 1) % 3], k = t[(longest + 2) % 3];
		const auto [half, fresh] = halves.try_emplace({ std::min(i, j), std::max(i, j) }, static_cast<uint16_t>(part.vertices.size()));
		if (fresh)
		{
			const Vertex p = part.vertices[i], q = part.vertices[j];
			Vertex m = p;
			for (int c = 0; c < 3; ++c)
			{
				m.position[c] = (p.position[c] + q.position[c]) * 0.5f;
				m.normal[c] = (p.normal[c] + q.normal[c]) * 0.5f;
			}
			for (int c = 0; c < 2; ++c)
				m.uv[c] = (p.uv[c] + q.uv[c]) * 0.5f;
			part.vertices.push_back(m);
		}
		todo.push_back({ i, half->second, k });
		todo.push_back({ half->second, j, k });
	}
	for (size_t i = first; i < part.vertices.size(); ++i)
	{
		Vertex &v = part.vertices[i];
		const V3 p = { v.position[0], v.position[1], v.position[2] }, n = unit({ v.normal[0], v.normal[1], v.normal[2] });
		const V3 u = unit(cross(std::fabs(n.z) > 0.9f ? V3{ 1.0f, 0.0f, 0.0f } : V3{ 0.0f, 0.0f, 1.0f }, n)), w = cross(n, u);
		const V3 to = b.sagged(p), turned = unit(cross(b.sagged(p + u * 0.2f) - to, b.sagged(p + w * 0.2f) - to));
		v.position[0] = to.x; v.position[1] = to.y; v.position[2] = to.z;
		v.normal[0] = turned.x; v.normal[1] = turned.y; v.normal[2] = turned.z;
	}
	// What folded over as it fell still shows its outside.
	for (size_t i = from; i + 2 < part.index.size(); i += 3)
	{
		V3 out = { 0.0f, 0.0f, 0.0f };
		for (size_t k = 0; k < 3; ++k)
		{
			const float *n = part.vertices[part.index[i + k]].normal;
			out = out + V3{ n[0], n[1], n[2] };
		}
		const V3 a = at(part.index[i]);
		if (dot(cross(at(part.index[i + 1]) - a, at(part.index[i + 2]) - a), out) < 0.0f)
			std::swap(part.index[i + 1], part.index[i + 2]);
		if (!b.firm)
			continue;
		// Across a jagged edge the slopes on its two sides differ: a corner lit from behind gets this one's.
		const V3 p = at(part.index[i]), slope = unit(cross(at(part.index[i + 1]) - p, at(part.index[i + 2]) - p));
		for (size_t k = 0; k < 3 && dot(slope, slope) > 0.5f; ++k)
		{
			Vertex v = part.vertices[part.index[i + k]];
			if (dot(slope, { v.normal[0], v.normal[1], v.normal[2] }) > 0.0f || part.vertices.size() > 65534u)
				continue;
			v.normal[0] = slope.x; v.normal[1] = slope.y; v.normal[2] = slope.z;
			part.index[i + k] = static_cast<uint16_t>(part.vertices.size());
			part.vertices.push_back(v);
		}
	}
}

// A flat face (its corners counter-clockwise) cut into triangles: a fan, or one that goes inwards
// somewhere piece by piece from its rim, each time where that leaves nothing of the rim inside.
std::vector<std::array<size_t, 3>> triangles(const std::vector<P2> &p)
{
	std::vector<size_t> left(p.size());
	for (size_t i = 0; i < left.size(); ++i)
		left[i] = i;
	auto turn = [&](size_t a, size_t b, size_t c) { return (p[b].x - p[a].x) * (p[c].y - p[a].y) - (p[b].y - p[a].y) * (p[c].x - p[a].x); };
	bool inwards = false;
	for (size_t i = 0; i < p.size(); ++i)
		inwards = inwards || turn(i, (i + 1u) % p.size(), (i + 2u) % p.size()) < -1e-5f;
	std::vector<std::array<size_t, 3>> cut;
	while (inwards && left.size() > 3u)
	{
		size_t best = 0;
		float most = -1e9f;
		for (size_t i = 0; i < left.size(); ++i)
		{
			const size_t a = left[(i + left.size() - 1u) % left.size()], b = left[i], c = left[(i + 1u) % left.size()];
			float good = turn(a, b, c);
			for (size_t k : left)
				if (good > 0.0f && k != a && k != b && k != c && turn(a, b, k) >= 0.0f && turn(b, c, k) >= 0.0f && turn(c, a, k) >= 0.0f)
					good = -1.0f;
			if (good > 0.0f) // stout ones first
				good /= (p[c].x - p[a].x) * (p[c].x - p[a].x) + (p[c].y - p[a].y) * (p[c].y - p[a].y) + 1e-9f;
			if (good > most)
				most = good, best = i;
		}
		cut.push_back({ left[(best + left.size() - 1u) % left.size()], left[best], left[(best + 1u) % left.size()] });
		left.erase(left.begin() + static_cast<std::ptrdiff_t>(best));
	}
	for (size_t i = 1; i + 1u < left.size(); ++i)
		cut.push_back({ left[0], left[i], left[i + 1u] });
	return cut;
}
}

void Builder::face(const Ring &drawn, const std::vector<V3> *smoothed, const Band *band)
{
	Ring corners;
	for (V3 c : drawn)
		corners.push_back(origin + turnedTo(c));
	std::vector<V3> round;
	if (smoothed)
		for (V3 n : *smoothed)
			round.push_back(unit(turnedTo(n)));
	V3 whole = { 0.0f, 0.0f, 0.0f };
	for (size_t i = 1; i + 1 < corners.size(); ++i)
		whole = whole + cross(corners[i] - corners[0], corners[i + 1] - corners[0]);
	if (dot(whole, whole) < 1e-12f)
		return;
	whole = unit(whole);
	if (structure && whole.z < -0.97f && corners[0].z < 2.0f)
		return; // its underside, on the ground
	// Its place on the skin: up is up, or along y when it lies flat.
	// (planks and the like run down even a low roof)
	const bool level = std::fabs(whole.z) > (tint.kind == Boards || tint.kind == Tiles || tint.kind == Scrap ? 0.995f : 0.9f);
	const V3 v = level ? unit(cross(whole, unit(V3{ 1.0f, 0.0f, 0.0f } - whole * whole.x))) : unit(V3{ 0.0f, 0.0f, 1.0f } - whole * whole.z), u = cross(v, whole);
	std::vector<P2> flat;
	float w = 0.0f, h = 0.0f;
	int id;
	if (band)
	{
		flat = *band->flat;
		w = band->w;
		h = band->h;
		id = band->chart;
	}
	else
	{
		float x0 = 1e9f, y0 = 1e9f;
		for (V3 c : corners)
		{
			flat.push_back({ dot(c, u), dot(c, v) });
			x0 = std::min(x0, flat.back().x);
			y0 = std::min(y0, flat.back().y);
		}
		for (P2 &f : flat)
		{
			f = { f.x - x0, f.y - y0 };
			w = std::max(w, f.x);
			h = std::max(h, f.y);
		}
		id = chart++;
	}
	if (polys)
	{
		Poly o;
		o.chart = id; o.shape = shape; o.variant = variant; o.band = band != nullptr; o.soft = band && band->soft; o.loose = loose;
		for (V3 c : corners)
			o.at.push_back(c * metre);
		for (P2 f : flat)
			o.flat.push_back({ f.x * metre, f.y * metre });
		for (Stamp s : stamps)
			o.places.push_back({ s.part, s.move * metre, s.flip, s.across });
		o.normal = whole; o.plates = plates; o.u = u; o.v = v; o.tint = tint;
		o.smooth = round;
		o.skull = skull * metre;
		if (band)
			o.row = band->row, o.column = band->column, o.rows = band->rows, o.columns = band->columns;
		polys->push_back(std::move(o));
	}
	if (hidden || (wear == Razed && !rooted))
		return;
	const std::vector<std::array<size_t, 3>> pieces = triangles(flat);
	const Place place = (places && static_cast<size_t>(id) < places->size()) ? (*places)[static_cast<size_t>(id)] : Place{ 0, 0, 1, 1 };
	for (const Stamp &stamp : stamps)
	{
		Ring p;
		for (V3 c : corners)
			p.push_back(ruin > 0.0f && rooted ? stamp.of(c) : bent(stamp.of(c)));
		V3 n = { 0.0f, 0.0f, 0.0f };
		for (size_t i = 1; i + 1 < p.size(); ++i)
			n = n + cross(p[i] - p[0], p[i + 1] - p[0]);
		n = unit(stamp.flip ? n * -1.0f : n);
		std::vector<uint16_t> ids;
		for (size_t i = 0; i < p.size(); ++i)
		{
			const V3 sn = smoothed ? stamp.way(round[i]) : n;
			const float scale = 1.0f / pixels;
			ids.push_back(vertex(stamp.part, p[i], sn, (static_cast<float>(place.x) + 0.5f + flat[i].x / std::max(w, 1e-6f) * static_cast<float>(place.w - 1)) * scale,
				(static_cast<float>(place.y) + 0.5f + flat[i].y / std::max(h, 1e-6f) * static_cast<float>(place.h - 1)) * scale));
		}
		auto &index = parts[static_cast<size_t>(stamp.part)].index;
		const size_t before = index.size();
		for (const std::array<size_t, 3> &t : pieces)
			for (size_t k : { t[0], t[stamp.flip ? 2 : 1], t[stamp.flip ? 1 : 2] })
				index.push_back(ids[k]);
		if (ruin > 0.0f && rooted)
			give(parts[static_cast<size_t>(stamp.part)], before, *this);
	}
}

V3 Builder::sagged(V3 p) const
{
	const float foot = 1.6f;
	if (p.z <= foot)
		return p;
	if (wear == Razed)
	{
		// Walls stand here and there; whatever was higher lies on the heap.
		auto lump = [&](float size, float seed) { return std::sin(p.x / size + seed) * std::sin(p.y / size + seed * 1.7f); };
		const float bay = 4.2f / metre / 4.0f, stands = std::clamp(0.42f + 0.5f * lump(bay, 1.3f) + 0.28f * lump(bay * 0.37f, 4.1f), 0.05f, 1.0f), top = foot + 1.35f / metre * stands * stands * stands;
		const float h = p.z - foot, over = std::max(p.z - top, 0.0f);
		return { p.x + 0.35f / metre * std::sin(p.y * 0.31f + p.z * 0.7f) * std::min(h * metre, 1.0f), p.y + 0.35f / metre * std::sin(p.x * 0.29f + p.z * 0.6f) * std::min(h * metre, 1.0f),
			std::min(p.z, top) + 0.5f / metre * (1.0f - std::exp(-over * metre * 0.25f)) * (0.5f + 0.5f * lump(bay * 0.21f, 2.2f)) };
	}
	V3 to = p;
	float drop = 0.0f, wide = 0.0f;
	for (const Weak &w : pits)
	{
		const float dx = w.x - p.x, dy = w.y - p.y, k = std::clamp(1.0f - std::sqrt(dx * dx + dy * dy) / w.reach, 0.0f, 1.0f), s = k * k * (3.0f - 2.0f * k) * ruin;
		drop += s;
		const float pull = firm ? 0.05f : 0.16f;
		to.x += dx * pull * s;
		to.y += dy * pull * s;
		wide = std::max(wide, w.reach);
	}
	const float h = p.z - foot;
	if (firm && h > 0.0f)
	{
		// A house's walls stay upright and break off: never deeper than the hole is wide, the edge
		// jagged.
		auto zigzag = [](float x) { x -= std::floor(x); return x < 0.6f ? x / 0.6f : (1.0f - x) / 0.4f; };
		const float hole = std::min(drop, 1.0f), whole = std::min(h * 0.6f, wide * 0.42f);
		const float ragged = 0.42f * zigzag(p.x * 0.093f + p.y * 0.117f) + 0.08f * zigzag(p.x * 0.31f - p.y * 0.27f + 0.4f) - 0.24f;
		const float deep = (whole + ragged * std::min(whole, 11.0f)) * hole;
		to.z = p.z - deep;
	}
	else
		to.z = foot + h * (1.0f - 0.66f * std::min(drop, 1.0f));
	// What stands high leans, and nothing is quite straight any more.
	const float lean = firm ? std::min(h, 34.0f) * 0.5f : h, crooked = ruin * 0.35f * (firm ? std::min(h * 0.2f, 1.0f) : 1.0f);
	to.x += ruin * lean * 0.07f * std::sin(p.y * 0.11f + 1.0f) + crooked * std::sin(p.z * 0.7f + p.y * 0.45f);
	to.y += ruin * lean * 0.08f * std::sin(p.x * 0.09f + 2.0f) + crooked * std::sin(p.z * 0.6f + p.x * 0.5f);
	return to;
}

void Builder::loft(const std::vector<Ring> &rings, bool capFirst, bool capLast)
{
	++shape;
	const size_t n = rings[0].size();
	for (size_t r = 0; r + 1 < rings.size(); ++r)
		for (size_t i = 0; i < n; ++i)
		{
			const size_t j = (i + 1) % n;
			face({ rings[r][i], rings[r][j], rings[r + 1][j], rings[r + 1][i] });
		}
	if (capFirst)
		face(Ring(rings.front().rbegin(), rings.front().rend()));
	if (capLast)
		face(rings.back());
}

void Builder::orient(std::vector<Ring> &rings)
{
	auto middle = [](const Ring &r) { V3 c = {}; for (V3 p : r) c = c + p; return c * (1.0f / static_cast<float>(r.size())); };
	V3 way = {};
	for (const Ring &r : rings)
		for (size_t i = 0; i < r.size(); ++i)
			way = way + cross(r[i] - r[0], r[(i + 1u) % r.size()] - r[0]);
	if (dot(way, middle(rings.back()) - middle(rings.front())) < 0.0f)
		for (Ring &r : rings)
			std::reverse(r.begin(), r.end());
}

void Builder::over(const std::vector<Ring> &rings, float r0, float r1, float a0, float a1, float out)
{
	const float n = static_cast<float>(rings[0].size());
	auto at = [&](float r, float a) {
		const size_t i = std::min(static_cast<size_t>(r), rings.size() - 2u);
		const float t = r - static_cast<float>(i), q = (a - std::floor(a)) * n;
		const size_t j = static_cast<size_t>(q) % rings[0].size(), k = (j + 1u) % rings[0].size();
		const float s = q - std::floor(q);
		auto along = [&](const Ring &g) { return g[j] + (g[k] - g[j]) * s; };
		return along(rings[i]) + (along(rings[i + 1u]) - along(rings[i])) * t;
	};
	auto stops = [](float from, float to, float per) { // every corner of the skin on the way
		std::vector<float> s = { from };
		for (float x = std::floor(from * per + 1.001f); x < to * per - 0.001f; x += 1.0f)
			s.push_back(x / per);
		s.push_back(to);
		return s;
	};
	const std::vector<float> across = stops(a0, a1, n);
	std::vector<Ring> patch;
	for (float r : stops(r0, r1, 1.0f))
	{
		Ring g;
		for (int side = 0; side < 2; ++side)
			for (size_t i = 0; i < across.size(); ++i)
			{
				const float a = across[side ? across.size() - 1u - i : i], e = 0.004f;
				const float before = std::max(r - 0.02f, 0.0f), after = std::min(r + 0.02f, static_cast<float>(rings.size() - 1u));
				V3 up = unit(cross(at(r, a + e) - at(r, a - e), at(after, a) - at(before, a)));
				V3 c = {};
				for (int k = 0; k < 8; ++k)
					c = c + at(r, static_cast<float>(k) * 0.125f) * 0.125f;
				if (dot(up, at(r, a) - c) < 0.0f)
					up = up * -1.0f;
				g.push_back(at(r, a) + up * (side ? -0.04f : out));
			}
		patch.push_back(g);
	}
	skin(patch, true, true, 0.6f);
}

Held heldBy(const Part &part, const float *p)
{
	auto beyond = [p](const float *plane) { return plane[0] * p[0] + plane[1] * p[1] + plane[2] * p[2] - plane[3]; };
	Held h;
	if (!part.second.empty() && beyond(part.split) > 0.0f)
		h.a = h.b = 1u;
	for (size_t i = 0; i < part.bends.size(); ++i)
	{
		const float half = std::max(part.bends[i].soft * 0.5f, 1e-5f), far = beyond(part.bends[i].split);
		if (far >= half)
			h = { 2u + i, 2u + i, 0.0f };
		else if (far > -half && h.a == h.b)
		{
			const float t = (far + half) / (half * 2.0f);
			h.b = 2u + i;
			h.w = t * t * (3.0f - 2.0f * t);
		}
	}
	return h;
}

void Builder::skin(std::vector<Ring> rings, bool capFirst, bool capLast, float crease)
{
	++shape;
	const size_t n = rings[0].size(), m = rings.size();
	orient(rings);
	std::vector<V3> flat((m - 1u) * n); // each facet's normal, as long as it is large
	for (size_t r = 0; r + 1u < m; ++r)
		for (size_t i = 0; i < n; ++i)
		{
			const size_t j = (i + 1u) % n;
			flat[r * n + i] = cross(rings[r + 1u][j] - rings[r][i], rings[r + 1u][i] - rings[r][j]);
		}
	const float least = std::cos(crease);
	auto normal = [&](size_t r, size_t i, size_t ring, size_t corner) {
		const V3 own = unit(flat[r * n + i]);
		V3 sum = {};
		for (size_t q = ring > 0u ? ring - 1u : 0u; q <= ring && q + 1u < m; ++q)
			for (size_t k : { (corner + n - 1u) % n, corner })
			{
				const V3 f = flat[q * n + k];
				if (dot(f, f) > 1e-14f && dot(unit(f), own) >= least)
					sum = sum + f;
			}
		return unit(dot(sum, sum) > 1e-14f ? sum : own);
	};
	for (size_t r = 0; r + 1u < m; ++r)
	{
		auto length = [](V3 a) { return std::sqrt(dot(a, a)); };
		std::vector<float> at(n + 1u, 0.0f);
		float tall = 0.0f;
		for (size_t i = 0; i < n; ++i)
		{
			const size_t j = (i + 1u) % n;
			at[i + 1u] = at[i] + std::max((length(rings[r][j] - rings[r][i]) + length(rings[r + 1u][j] - rings[r + 1u][i])) * 0.5f, 1e-4f);
			tall += length(rings[r + 1u][i] - rings[r][i]) / static_cast<float>(n);
		}
		tall = std::max(tall, 1e-4f);
		const int mine = chart++;
		for (size_t i = 0; i < n; ++i)
		{
			const size_t j = (i + 1u) % n;
			const V3 a = rings[r][i], b = rings[r][j], c = rings[r + 1u][j], d = rings[r + 1u][i];
			const V3 na = normal(r, i, r, i), nb = normal(r, i, r, j), nc = normal(r, i, r + 1u, j), nd = normal(r, i, r + 1u, i);
			const float x0 = at[i], x1 = at[i + 1u], x = (x0 + x1) * 0.5f;
			const bool tip0 = length(b - a) < 1e-5f, tip1 = length(c - d) < 1e-5f;
			if (tip0 && tip1)
				continue;
			const std::vector<V3> round = tip0 ? std::vector<V3>{ unit(na + nb), nc, nd } : tip1 ? std::vector<V3>{ na, nb, unit(nc + nd) } : std::vector<V3>{ na, nb, nc, nd };
			const std::vector<P2> on = tip0 ? std::vector<P2>{ { x, 0.0f }, { x1, tall }, { x0, tall } } : tip1 ? std::vector<P2>{ { x0, 0.0f }, { x1, 0.0f }, { x, tall } }
				: std::vector<P2>{ { x0, 0.0f }, { x1, 0.0f }, { x1, tall }, { x0, tall } };
			const Band band = { mine, at[n], tall, &on, true };
			face(tip0 ? Ring{ a, c, d } : tip1 ? Ring{ a, b, c } : Ring{ a, b, c, d }, &round, &band);
		}
	}
	if (capFirst)
		face(Ring(rings.front().rbegin(), rings.front().rend()));
	if (capLast)
		face(rings.back());
}

void Builder::drape(std::vector<Ring> rings, std::vector<std::vector<V3>> normals, bool capFirst, bool capLast)
{
	++shape;
	const size_t n = rings[0].size(), m = rings.size();
	auto length = [](V3 a) { return std::sqrt(dot(a, a)); };
	// (from outside the first ring is seen clockwise)
	float way = 0.0f;
	for (size_t r = 0; r + 1u < m; ++r)
		for (size_t i = 0; i < n; ++i)
			way += dot(cross(rings[r][(i + 1u) % n] - rings[r][i], rings[r + 1u][i] - rings[r][i]), normals[r][i]);
	if (way < 0.0f)
		for (size_t r = 0; r < m; ++r)
		{
			std::reverse(rings[r].begin(), rings[r].end());
			std::reverse(normals[r].begin(), normals[r].end());
		}
	float wide = 0.0f;
	std::vector<float> at(m, 0.0f);
	for (size_t r = 0; r < m; ++r)
	{
		float round = 0.0f, tall = 0.0f;
		for (size_t i = 0; i < n; ++i)
		{
			round += length(rings[r][(i + 1u) % n] - rings[r][i]);
			tall += r > 0u ? length(rings[r][i] - rings[r - 1u][i]) / static_cast<float>(n) : 0.0f;
		}
		wide = std::max(wide, round);
		at[r] = r > 0u ? at[r - 1u] + std::max(tall, 1e-4f) : 0.0f;
	}
	const int mine = chart++;
	for (size_t r = 0; r + 1u < m; ++r)
		for (size_t i = 0; i < n; ++i)
		{
			const size_t j = (i + 1u) % n;
			const float x0 = wide * static_cast<float>(i) / static_cast<float>(n), x1 = wide * static_cast<float>(i + 1u) / static_cast<float>(n);
			const std::vector<P2> on = { { x0, at[r] }, { x1, at[r] }, { x1, at[r + 1u] }, { x0, at[r + 1u] } };
			const std::vector<V3> round = { normals[r][i], normals[r][j], normals[r + 1u][j], normals[r + 1u][i] };
			const Band band = { mine, wide, at[m - 1u], &on, true, static_cast<int>(r), static_cast<int>(i), static_cast<int>(m - 1u), static_cast<int>(n) };
			face({ rings[r][i], rings[r][j], rings[r + 1u][j], rings[r + 1u][i] }, &round, &band);
		}
	if (capFirst)
		face(Ring(rings.front().rbegin(), rings.front().rend()));
	if (capLast)
		face(rings.back());
}

Ring Builder::oval(float x, float y, float z, float w, float up, float down, float power, int n)
{
	Ring r;
	for (int i = 0; i < n; ++i)
	{
		const float a = 6.2831853f * static_cast<float>(i) / static_cast<float>(n), c = std::cos(a), s = std::sin(a);
		r.push_back({ x, y + std::copysign(std::pow(std::fabs(c), 2.0f / power), c) * w, z + std::copysign(std::pow(std::fabs(s), 2.0f / power), s) * (s > 0.0f ? up : down) });
	}
	return r;
}

void Builder::foil(V3 leadA, V3 trailA, V3 leadB, V3 trailB, V3 n, float ta, float tb, float from, float to, bool sharp)
{
	n = unit(n);
	auto thick = [sharp](float c) {
		const float t = sharp ? 2.0f * c * (1.0f - c) : 5.0f * (0.2969f * std::sqrt(c) - 0.126f * c - 0.3516f * c * c + 0.2843f * c * c * c - 0.1036f * c * c * c * c);
		return std::max(t, 0.03f);
	};
	auto rib = [&](V3 lead, V3 trail, float t) {
		const int steps = 6;
		Ring r;
		for (int side = 0; side < 2; ++side)
			for (int i = 0; i <= steps; ++i)
			{
				const float k = static_cast<float>(side ? steps - i : i) / static_cast<float>(steps), c = from + (to - from) * (from <= 0.0f ? k * k : k);
				if (side && from <= 0.0f && i == steps)
					continue; // the leading edge, once
				r.push_back(lead + (trail - lead) * c + n * ((side ? 1.0f : -1.0f) * t * (c <= 0.0f ? 0.0f : thick(c))));
			}
		return r;
	};
	skin({ rib(leadA, trailA, ta), rib(leadB, trailB, tb) }, true, true, 1.0f);
}

void Builder::stencil(V3 at, V3 right, V3 up, float h, const char *text)
{
	right = unit(right);
	const V3 out = unit(cross(right, up));
	up = cross(out, right);
	const float w = h * 0.56f, t = h * 0.17f;
	int n = 0;
	for (const char *c = text; *c; ++c)
		++n;
	V3 p = at - right * (static_cast<float>(n - 1) * h * 0.35f);
	for (const char *c = text; *c; ++c, p = p + right * (h * 0.7f))
	{
		// Which strokes: top, right upper, right lower, foot, left lower, left upper, middle.
		static const struct { char c; uint8_t on; } s_strokes[] = { { '0', 63 }, { '1', 6 }, { '2', 91 }, { '3', 79 }, { '4', 102 }, { '5', 109 }, { '6', 125 }, { '7', 7 }, { '8', 127 }, { '9', 111 },
			{ 'A', 119 }, { 'E', 121 }, { 'F', 113 }, { 'H', 118 }, { 'L', 56 }, { 'P', 115 }, { 'S', 109 }, { 'U', 62 } };
		uint8_t on = 0;
		for (const auto &s : s_strokes)
			on = s.c == *c ? s.on : on;
		const float x = (w - t) * 0.5f, y = (h - t) * 0.25f, tall = 2.0f * y + t;
		const struct { float x, y, w, h; } stroke[7] = { { 0.0f, 2.0f * y, w, t }, { x, y, t, tall }, { x, -y, t, tall }, { 0.0f, -2.0f * y, w, t }, { -x, -y, t, tall }, { -x, y, t, tall }, { 0.0f, 0.0f, w - 2.0f * t, t } };
		++shape;
		for (int i = 0; i < 7; ++i)
			if (on & (1 << i))
			{
				const V3 m = p + right * stroke[i].x + up * stroke[i].y, a = right * (stroke[i].w * 0.5f), b = up * (stroke[i].h * 0.5f);
				face({ m - a - b, m + a - b, m + a + b, m - a + b });
			}
	}
}

void Builder::roundel(V3 at, V3 right, V3 up, float r)
{
	right = unit(right);
	const V3 out = unit(cross(right, up));
	up = cross(out, right);
	++shape;
	for (float side : { -1.0f, 1.0f })
	{
		const V3 m = at + right * (side * r * 1.55f), a = right * (r * 0.5f), b = up * (r * 0.27f);
		face({ m - a - b, m + a - b, m + a + b, m - a + b });
	}
	auto tip = [&](int i) { const float a = 1.5707963f + 0.6283185f * static_cast<float>(i), q = (i & 1) ? r * 0.39f : r; return at + right * (q * std::cos(a)) + up * (q * std::sin(a)); };
	for (int i = 0; i < 10; ++i)
		face({ at, tip(i), tip(i + 1) });
}

Ring Builder::inset(const Ring &r, float by)
{
	V3 c = { 0.0f, 0.0f, 0.0f };
	for (V3 p : r)
		c = c + p;
	c = c * (1.0f / static_cast<float>(r.size()));
	Ring o;
	for (V3 p : r)
	{
		const V3 d = p - c;
		const float l = std::sqrt(dot(d, d));
		o.push_back(p - d * (std::min(by * 1.3f, l * 0.5f) / std::max(l, 1e-6f)));
	}
	return o;
}

void Builder::slab(const Line &side, float y0, float y1, float bevel)
{
	if (y0 > y1)
		std::swap(y0, y1);
	auto at = [&](float y) { Ring r; for (auto it = side.rbegin(); it != side.rend(); ++it) r.push_back({ it->x, y, it->y }); return r; };
	if (bevel <= 0.0f)
		loft({ at(y0), at(y1) });
	else
		loft({ inset(at(y0), bevel), at(y0 + bevel), at(y1 - bevel), inset(at(y1), bevel) });
}

void Builder::plate(const Line &plan, float z0, float z1, float bevel, float taper)
{
	auto at = [&](float z) { Ring r; for (auto &p : plan) r.push_back({ p.x, p.y, z }); return r; };
	if (bevel <= 0.0f)
		loft({ at(z0), inset(at(z1), taper) });
	else
		loft({ at(z0), inset(at(z1 - bevel), taper), inset(at(z1), taper + bevel) });
}

void Builder::turned(V3 a, V3 b, const Line &shape, int sides, bool closed)
{
	const V3 axis = unit(b - a), w = b - a;
	const V3 s = unit(cross(std::fabs(axis.z) > 0.9f ? V3{ 1.0f, 0.0f, 0.0f } : V3{ 0.0f, 0.0f, 1.0f }, axis)), t = cross(axis, s);
	auto dir = [&](int i) { const float q = 6.2831853f * static_cast<float>(i % sides) / static_cast<float>(sides); return s * std::cos(q) + t * std::sin(q); };
	const float length = std::sqrt(dot(w, w));
	++this->shape;
	for (size_t k = 0; k + 1 < shape.size(); ++k)
	{
		const V3 c0 = a + w * shape[k].x, c1 = a + w * shape[k + 1].x;
		const float r0 = shape[k].y, r1 = shape[k + 1].y;
		const float dz = (shape[k + 1].x - shape[k].x) * length;
		const float slant = std::sqrt(dz * dz + (r1 - r0) * (r1 - r0)), step = 6.2831853f * std::max(r0, r1) / static_cast<float>(sides);
		if (slant < 1e-6f)
			continue;
		const int mine = chart++;
		for (int i = 0; i < sides; ++i)
		{
			const V3 d0 = dir(i), d1 = dir(i + 1);
			const V3 n0 = d0 * dz + axis * (r0 - r1), n1 = d1 * dz + axis * (r0 - r1);
			const std::vector<V3> n = (r0 < 1e-5f) ? std::vector<V3>{ n0, n1, n0 } : (r1 < 1e-5f) ? std::vector<V3>{ n0, n1, n1 } : std::vector<V3>{ n0, n1, n1, n0 };
			const float x0 = step * static_cast<float>(i), x1 = x0 + step;
			const std::vector<P2> on = (r0 < 1e-5f) ? std::vector<P2>{ { (x0 + x1) * 0.5f, 0.0f }, { x1, slant }, { x0, slant } }
				: (r1 < 1e-5f) ? std::vector<P2>{ { x0, 0.0f }, { x1, 0.0f }, { (x0 + x1) * 0.5f, slant } } : std::vector<P2>{ { x0, 0.0f }, { x1, 0.0f }, { x1, slant }, { x0, slant } };
			const Band band = { mine, step * static_cast<float>(sides), slant, &on };
			if (r0 < 1e-5f)
				face({ c0, c1 + d1 * r1, c1 + d0 * r1 }, &n, &band);
			else if (r1 < 1e-5f)
				face({ c0 + d0 * r0, c0 + d1 * r0, c1 }, &n, &band);
			else
				face({ c0 + d0 * r0, c0 + d1 * r0, c1 + d1 * r1, c1 + d0 * r1 }, &n, &band);
		}
	}
	if (closed)
	{
		Ring first, last;
		for (int i = 0; i < sides; ++i)
		{
			first.push_back(a + w * shape.front().x + dir(sides - i) * shape.front().y);
			last.push_back(a + w * shape.back().x + dir(i) * shape.back().y);
		}
		if (shape.front().y > 1e-5f)
			face(first);
		if (shape.back().y > 1e-5f)
			face(last);
	}
}
void Builder::mesh(V3 a, V3 b, float height, bool coil)
{
	const V3 d = turnedTo(b - a), up = turnedTo({ 0.0f, 0.0f, height });
	const float run = std::sqrt(dot(d, d)) / height * (coil ? 0.25f : 0.5f);
	wire({ origin + turnedTo(a), origin + turnedTo(b), origin + turnedTo(b) + up, origin + turnedTo(a) + up }, run, coil ? 0.995f : 0.495f, coil ? 0.755f : 0.005f);
}
void Builder::grating(V3 a, V3 b, V3 c, V3 d)
{
	const V3 l = b - a, w = d - a;
	wire({ origin + turnedTo(a), origin + turnedTo(b), origin + turnedTo(c), origin + turnedTo(d) }, 0.25f * std::sqrt(dot(l, l) / dot(w, w)), 0.505f, 0.745f);
}
void Builder::wire(const Ring &at, float run, float v1, float v0)
{
	if (hidden || (wear == Razed && !rooted))
		return;
	const Aside aside(*this);
	on("WIRE", "", nullptr, Lattice);
	tint = kSteel;
	Part &p = parts[static_cast<size_t>(part)];
	const V3 n = unit(cross(at[1] - at[0], at[3] - at[0]));
	const size_t before = p.index.size();
	const uint16_t i[4] = { vertex(part, at[0], n, 0.0f, v1), vertex(part, at[1], n, run, v1), vertex(part, at[2], n, run, v0), vertex(part, at[3], n, 0.0f, v0) };
	for (int k : { 0, 1, 2, 0, 2, 3 })
		p.index.push_back(i[k]);
	if (ruin > 0.0f)
		give(p, before, *this);
}

void Builder::tree(FamLeaves::Kind kind, const FamLeaves::Measures &shape, float leaves)
{
	if (hidden)
		return;
	FamLeaves::Crown crown;
	FamLeaves::grow(kind, shape, crown);
	Part &p = parts[static_cast<size_t>(part)];
	const auto put = [&](const float at[3], const float normal[3], const float uv[2], FamLeaves::Sheet sheet, const uint8_t c[3], float by) {
		const uint32_t s = static_cast<uint32_t>(sheet);
		const uint16_t i = vertex(part, origin + turnedTo({ at[0], at[1], at[2] }), unit(turnedTo({ normal[0], normal[1], normal[2] })),
			(static_cast<float>(s % 4u) + uv[0]) * 0.25f, (static_cast<float>(s / 4u) + uv[1]) * 0.25f);
		for (int k = 0; k < 3; ++k)
			p.vertices[i].color[k] = static_cast<uint8_t>(std::clamp(static_cast<float>(c[k]) * by / FamLeaves::kSheetMean, 0.0f, 255.0f));
		return i;
	};
	const uint16_t base = static_cast<uint16_t>(p.vertices.size());
	for (const FamLeaves::Solid &s : crown.solid)
		put(s.position, s.normal, s.uv, s.sheet, s.color, 1.0f);
	for (uint16_t i : crown.index)
		p.index.push_back(static_cast<uint16_t>(base + i));
	const size_t sprays = static_cast<size_t>(static_cast<float>(crown.cards.size()) * leaves);
	for (size_t i = 0; i < sprays; ++i)
	{
		FamLeaves::Card card = crown.cards[i];
		card.turn = 0.0f; // they stay as they are, whoever looks
		const float look[3] = { -card.normal[0], -card.normal[1], -card.normal[2] };
		FamLeaves::Corner corner[4];
		FamLeaves::corners(card, look, corner);
		uint16_t at[4];
		for (size_t k = 0; k < 4u; ++k)
			at[k] = put(corner[k].position, card.round, corner[k].uv, card.sheet, card.color, corner[k].bright);
		for (int k : { 0, 1, 2, 0, 2, 3 })
			p.index.push_back(at[k]);
	}
}

// Lumps of wall and roof lying round where it gave way.
void Builder::rubble(const std::vector<Weak> &at)
{
	const bool was = hidden;
	hidden = was || ruin < 0.9f;
	loose = true;
	on("BODY");
	uint32_t seed = 7u;
	auto any = [&](float from, float to) { seed = seed * 1664525u + 1013904223u; return from + (to - from) * static_cast<float>((seed >> 12) & 0xffffu) / 65535.0f; };
	for (const Weak &w : at)
		for (int i = 0; i < 9; ++i)
		{
			const float a = any(0.0f, 6.2831f), d = w.reach * any(0.25f, 0.95f), s = any(0.7f, 2.3f);
			aim({ w.x + d * std::cos(a), w.y + d * std::sin(a), 1.2f }, any(-28.0f, 28.0f), any(0.0f, 180.0f), any(-25.0f, 25.0f));
			tint = i % 3 == 0 ? kSteel : i % 3 == 1 ? Tint{ 0.56f, 0.51f, 0.41f, 0.9f, 0.0f, Concrete } : Tint{ 0.40f, 0.36f, 0.29f, 0.9f, 0.0f, Concrete };
			if (i % 3 == 0)
				box(-s * 1.9f, s * 1.9f, -0.28f, 0.28f, -0.25f, 0.25f);
			else
				loft({ { { -s, -s * 0.7f, -0.8f }, { s * 0.8f, -s * 0.9f, -0.8f }, { s, s * 0.6f, -0.8f }, { -s * 0.7f, s * 0.8f, -0.8f } },
					{ { -s * 0.8f, -s * 0.5f, 0.7f }, { s * 0.7f, -s * 0.8f, 0.5f }, { s * 0.75f, s * 0.6f, 0.9f }, { -s * 0.6f, s * 0.5f, 0.6f } } });
		}
	level();
	loose = false;
	hidden = was;
}

void Builder::frame(float x0, float x1, float y0, float y1, float z, float width, float height)
{
	box(x0, x1, y0, y0 + width, z, z + height, width * 0.14f);
	box(x0, x1, y1 - width, y1, z, z + height, width * 0.14f);
	box(x0, x0 + width, y0 + width, y1 - width, z, z + height, width * 0.14f);
	box(x1 - width, x1, y0 + width, y1 - width, z, z + height, width * 0.14f);
}
void Builder::star(float x, float y, float z, float r)
{
	auto at = [&](int i) { const float a = 0.6283185f * static_cast<float>(i), q = (i & 1) ? r * 0.40f : r; return V3{ x + q * std::cos(a), y + q * std::sin(a), z }; };
	++shape;
	for (int i = 0; i < 10; ++i)
		face({ { x, y, z }, at(i), at(i + 1) });
}
void Builder::leaning(const Line &side, float y0, float y1, float z0, float lean, float bevel)
{
	auto at = [&](float y, bool leans) { Ring r; for (auto it = side.rbegin(); it != side.rend(); ++it) r.push_back({ it->x, leans ? y - lean * std::max(it->y - z0, 0.0f) : y, it->y }); return r; };
	if (bevel <= 0.0f)
		loft({ at(y0, false), at(y1, true) });
	else
		loft({ at(y0, false), at(y1 - bevel, true), inset(at(y1, true), bevel) });
}

void Builder::beam(const Line &section, float x0, float x1, float bevel)
{
	auto at = [&](float x) { Ring r; for (P2 p : section) r.push_back({ x, p.x, p.y }); return r; };
	if (bevel <= 0.0f)
		loft({ at(x0), at(x1) });
	else
		loft({ inset(at(x0), bevel), at(x0 + bevel), at(x1 - bevel), inset(at(x1), bevel) });
}

void Builder::plaque(V3 at, V3 right, V3 up, const Line &shape, float depth, float bevel)
{
	right = unit(right);
	const V3 out = unit(cross(right, up));
	up = cross(out, right);
	auto ring = [&](float d) { Ring r; for (P2 p : shape) r.push_back(at + right * p.x + up * p.y + out * d); return r; };
	if (bevel <= 0.0f)
		loft({ ring(-0.02f), ring(depth) }, false);
	else
		loft({ ring(-0.02f), ring(depth - bevel), inset(ring(depth), bevel) }, false);
}

void Builder::louvre(V3 at, V3 right, V3 up, float w, float h, int slats, float depth)
{
	const Tint was = tint;
	tint = kGrille;
	plaque(at, right, up, w, h, depth * 0.4f);
	tint = was;
	const V3 u = unit(up);
	for (int i = 0; i < slats; ++i)
		plaque(at + u * (h * ((static_cast<float>(i) + 0.5f) / static_cast<float>(slats) - 0.5f)), right, up, w * 0.94f, h * 0.45f / static_cast<float>(slats), depth);
}

void Builder::starOn(V3 at, V3 right, V3 up, float r, float depth)
{
	Line shape;
	for (int i = 0; i < 10; ++i)
	{
		const float a = 1.5707963f + 0.6283185f * static_cast<float>(i), q = (i & 1) ? r * 0.40f : r;
		shape.push_back({ q * std::cos(a), q * std::sin(a) });
	}
	plaque(at, right, up, shape, depth);
}
void Builder::badge(V3 at, V3 right, V3 up, float r)
{
	const Tint was = tint;
	tint = kBlack;
	plaque(at, right, up, { { 0.0f, -r * 1.1f }, { r * 0.72f, -r * 0.45f }, { r * 0.95f, r * 0.75f }, { 0.0f, r }, { -r * 0.95f, r * 0.75f }, { -r * 0.72f, -r * 0.45f } }, 0.07f);
	tint = kWhite;
	right = unit(right);
	const V3 out = unit(cross(right, up));
	up = cross(out, right);
	const V3 c = at + out * 0.13f;
	auto tip = [&](int i) { const float a = 1.5707963f + 0.6283185f * static_cast<float>(i), q = (i & 1) ? r * 0.27f : r * 0.62f; return c + right * (q * std::cos(a)) + up * (q * std::sin(a)); };
	++shape;
	for (int i = 0; i < 10; ++i)
		face({ c, tip(i), tip(i + 1) });
	tint = was;
}

void Builder::tyre(V3 m, float r, float width, int lugs, Tint hub)
{
	const V3 a = m - V3{ 0.0f, width * 0.5f, 0.0f }, b = m + V3{ 0.0f, width * 0.5f, 0.0f };
	tint = kRubber;
	turned(a, b, { { 0.0f, 0.0f }, { 0.0f, r * 0.86f }, { 0.14f, r * 0.945f }, { 0.86f, r * 0.945f }, { 1.0f, r * 0.86f }, { 1.0f, r * 0.62f } }, 20, false);
	for (int row = 0; row < 2; ++row)
		for (int i = 0; i < lugs; ++i)
		{
			const float q = 6.2831853f * (static_cast<float>(i) + 0.5f * static_cast<float>(row)) / static_cast<float>(lugs), wide = 1.7f / static_cast<float>(lugs);
			const float y0 = row ? m.y - width * 0.46f : m.y + width * 0.02f, y1 = row ? m.y - width * 0.02f : m.y + width * 0.46f;
			auto ring = [&](float y) {
				auto p = [&](float s, float k) { return V3{ m.x + k * std::cos(q + s), y, m.z + k * std::sin(q + s) }; };
				return Ring{ p(wide * 0.8f, r), p(-wide * 0.8f, r), p(-wide, r * 0.93f), p(wide, r * 0.93f) };
			};
			const Ring f = ring(y0), g = ring(y1);
			++shape;
			face({ f[0], f[1], g[1], g[0] });
			face({ f[1], f[2], g[2], g[1] });
			face({ f[3], f[0], g[0], g[3] });
			face({ f[3], f[2], f[1], f[0] });
			face(g);
		}
	tint = hub;
	turned(a, b, { { 1.0f, r * 0.64f }, { 1.02f, r * 0.58f }, { 0.86f, r * 0.52f }, { 0.80f, r * 0.30f }, { 0.96f, r * 0.24f }, { 1.02f, r * 0.17f }, { 1.02f, 0.0f } }, 18, false);
	tint = kGunmetal;
	for (int i = 0; i < 6; ++i)
	{
		const float q = 1.0471976f * static_cast<float>(i);
		const V3 at = { m.x + r * 0.40f * std::cos(q), 0.0f, m.z + r * 0.40f * std::sin(q) };
		rod({ at.x, m.y + width * 0.30f, at.z }, { at.x, m.y + width * 0.38f, at.z }, r * 0.055f, 5);
	}
}

void Builder::roadWheel(float x, float y, float z, float r, float width, bool sprocket)
{
	const V3 a = { x, y - width, z }, b = { x, y, z };
	if (!sprocket)
	{
		tint = kRubber;
		turned(a, b, { { 0.0f, r * 0.7f }, { 0.0f, r }, { 0.92f, r }, { 1.0f, r * 0.95f }, { 1.0f, r * 0.76f } }, 20, false);
	}
	tint = sprocket ? kSteel : kDish;
	turned(a, b, { { 1.0f, r * (sprocket ? 0.98f : 0.77f) }, { 0.9f, r * 0.66f }, { 0.82f, r * 0.42f }, { 1.02f, r * 0.34f }, { 1.1f, r * 0.26f }, { 1.1f, 0.0f } }, sprocket ? 14 : 20, false);
}

void Builder::tracks(const Line &way, float inner, float outer, float thick)
{
	const size_t n = way.size();
	for (int turn = 0; turn < 2; ++turn)
	{
		const float side = turn ? -1.0f : 1.0f;
		on(turn ? "TREADSR" : "TREADSL", "", nullptr, Track);
		tint = kPlain;
		if (hidden || (wear == Razed && !rooted))
			continue;
		// Lengths as they come out, so that the picture runs at the original's speed; a whole number
		// of links once round.
		std::vector<float> at(n + 1u, 0.0f);
		for (size_t i = 0; i < n; ++i)
		{
			const P2 p = way[i], q = way[(i + 1u) % n];
			const V3 d = bent({ q.x, outer, q.y }) - bent({ p.x, outer, p.y });
			at[i + 1u] = at[i] + std::sqrt(dot(d, d));
		}
		const float links = std::max(std::round(at[n] * treadPerUnit * static_cast<float>(kTrackLinks)), 1.0f);
		const float per = links / static_cast<float>(kTrackLinks) / at[n];
		auto normal = [&](size_t i) { // outwards, in the (x, z) plane
			const P2 p = way[(i + n - 1u) % n], q = way[(i + 1u) % n];
			return unit({ q.y - p.y, 0.0f, -(q.x - p.x) });
		};
		for (size_t i = 0; i < n; ++i)
		{
			const size_t j = (i + 1u) % n;
			const V3 ni = normal(i), nj = normal(j);
			// across: 0..1 over the width of the picture; which: outside, inside, the two edges.
			for (int which = 0; which < 4; ++which)
			{
				auto corner = [&](size_t k, V3 nk, bool second) {
					const bool out = which == 0 || (which >= 2 && second), far = (which < 2) ? second : which == 2;
					return bent({ way[k].x - (out ? 0.0f : nk.x * thick), (far ? outer : inner) * side, way[k].y - (out ? 0.0f : nk.z * thick) });
				};
				const V3 a0 = corner(i, ni, false), a1 = corner(i, ni, true), b0 = corner(j, nj, false), b1 = corner(j, nj, true);
				const V3 f0 = which == 0 ? ni : which == 1 ? ni * -1.0f : V3{ 0.0f, which == 2 ? side : -side, 0.0f };
				const V3 f1 = which == 0 ? nj : which == 1 ? nj * -1.0f : f0;
				const float v0 = which == 0 ? 0.02f : which == 1 ? 0.52f : 0.0f, v1 = which == 0 ? 0.48f : which == 1 ? 0.98f : 0.05f;
				const uint16_t id[4] = { vertex(part, a0, f0, at[i] * per, v0), vertex(part, a1, f0, at[i] * per, v1),
					vertex(part, b1, f1, at[i + 1u] * per, v1), vertex(part, b0, f1, at[i + 1u] * per, v0) };
				const bool over = dot(cross(a1 - a0, b0 - a0), f0) < 0.0f;
				for (int t : { 0, 1, 2, 0, 2, 3 })
					parts[static_cast<size_t>(part)].index.push_back(id[over ? (4 - t) % 4 : t]);
			}
		}
	}
}

namespace
{
uint32_t hash(uint32_t x, uint32_t y, uint32_t s)
{
	uint32_t h = x * 0x8da6b343u ^ y * 0xd8163841u ^ s * 0xcb1ab31fu;
	h ^= h >> 15; h *= 0x2c1b3c6du;
	h ^= h >> 12; h *= 0x297a2d39u;
	return h ^ (h >> 15);
}

// Smooth noise, 0..255, that repeats with the picture.
int noise(int x, int y, int cell, uint32_t seed)
{
	const int n = static_cast<int>(kTrackPixels) / cell;
	const int ix = x / cell, iy = y / cell, fx = (x % cell) * 256 / cell, fy = (y % cell) * 256 / cell;
	const int wx = (fx * fx * (768 - 2 * fx)) >> 16, wy = (fy * fy * (768 - 2 * fy)) >> 16;
	auto v = [&](int i, int j) { return static_cast<int>(hash(static_cast<uint32_t>((ix + i) % n), static_cast<uint32_t>((iy + j) % n), seed) & 255u); };
	const int a = v(0, 0) * (256 - wx) + v(1, 0) * wx, b = v(0, 1) * (256 - wx) + v(1, 1) * wx;
	return (a * (256 - wy) + b * wy) >> 16;
}
// Where every face lies on the skin: the same for every team and wear. In metres.
struct Layout
{
	std::vector<Poly> polys;
	std::vector<Place> places;  // by chart; w and h without the margin
	std::vector<P2> metres;     // the size of each chart
	std::vector<std::array<V3, 3>> tracks;
	std::vector<Soot> soot;
	std::vector<Weak> weak;     // (in the design's units)
	bool flies = false, structure = false, soldier = false;
	uint32_t pixels = 2048u; // as it is painted
	uint32_t kept = 2048u;   // as it is shown: painted twice as large where there is more than enough of it
	float metre = 0.27f, bright = 1.0f;
};
const int kMargin = 4;

// GeneralsX @performance Jarrod Strachan 27/12/2026 How many points of its skin a unit of length needs. From where a match
// is played a unit of length takes 3 points of a screen of 1080 lines and 6 of a 4K one, from as near as the camera goes 9
// and 19. The skins used to be as large as their designs said, with 14 for a building, 30 for a tank and 45 for a soldier:
// seven gigabytes, most of it never seen by anybody. (A skin's size only doubles, so each has up to twice as many.)
float enough(const Design &design)
{
	return design.soldier ? 11.0f : design.structure ? 5.0f : 7.0f;
}

std::unique_ptr<Layout> lay(const Design &design)
{
		auto made = std::make_unique<Layout>();
		Layout &l = *made;
		l.flies = design.flies;
		l.structure = design.structure;
		l.soldier = design.soldier;
		l.bright = design.bright;
		std::vector<Part> parts;
		Builder b{ parts };
		b.plain = true;
		b.polys = &l.polys;
		b.soot = &l.soot;
		b.weak = &l.weak;
		b.structure = design.structure;
		b.manned = true;
		design.draw(b);
		if (design.structure)
			b.rubble(l.weak);
		l.metre = b.metre;
		for (Soot &s : l.soot)
			s = { s.at * b.metre, s.reach * b.metre };
		for (const Part &p : parts)
			for (size_t i = 0; p.surface == Track && i + 2 < p.index.size(); i += 3)
			{
				std::array<V3, 3> t;
				for (size_t j = 0; j < 3; ++j)
				{
					const float *q = p.vertices[p.index[i + j]].position;
					t[j] = V3{ q[0], q[1], q[2] } * b.metre;
				}
				l.tracks.push_back(t);
			}

		const size_t charts = static_cast<size_t>(b.chart);
		l.metres.assign(charts, { 0.0f, 0.0f });
		std::vector<float> fine(charts, 1.0f);
		for (const Poly &p : l.polys)
		{
			P2 &m = l.metres[static_cast<size_t>(p.chart)];
			for (P2 f : p.flat)
				m = { std::max(m.x, f.x), std::max(m.y, f.y) };
			// Less room for what is seldom or barely seen.
			fine[static_cast<size_t>(p.chart)] = (!p.band && p.normal.z < -0.7f) ? 0.3f : p.tint.kind == Flesh && (p.skull.x != 0.0f || p.skull.z != 0.0f) ? 1.9f : p.tint.kind == Bare ? 0.75f : p.tint.kind == Ground || p.tint.kind == Earth ? 0.7f : 1.0f;
		}
		std::vector<int> order(charts);
		std::iota(order.begin(), order.end(), 0);
		float area = 0.0f;
		for (size_t i = 0; i < charts; ++i)
			area += l.metres[i].x * l.metres[i].y * fine[i] * fine[i];
		const auto place = [&](const int side) { // how many points a metre gets; 0: there is no room for all
			for (float density = 900.0f; density > 1.0f; density *= 0.96f) // (coarse before not at all)
			{
				if (density * density * area > static_cast<float>(side) * static_cast<float>(side))
					continue; // more than there is room for, however it is laid out
				l.places.assign(charts, Place());
				for (size_t i = 0; i < charts; ++i)
				{
					l.places[i].w = std::clamp(static_cast<int>(l.metres[i].x * density * fine[i]) + 1, 2, side - 2 * kMargin);
					l.places[i].h = std::clamp(static_cast<int>(l.metres[i].y * density * fine[i]) + 1, 2, side - 2 * kMargin);
				}
				std::stable_sort(order.begin(), order.end(), [&](int p, int q) { return l.places[static_cast<size_t>(p)].h > l.places[static_cast<size_t>(q)].h; });
				int x = 0, y = 0, row = 0;
				bool fits = true;
				for (int i : order)
				{
					Place &p = l.places[static_cast<size_t>(i)];
					if (x + p.w + 2 * kMargin > side)
					{
						x = 0;
						y += row;
						row = 0;
					}
					if (row == 0)
						row = p.h + 2 * kMargin;
					if (y + row > side)
					{
						fits = false;
						break;
					}
					p.x = x + kMargin;
					p.y = y + kMargin;
					x += p.w + 2 * kMargin;
				}
				if (fits)
					return density;
			}
			return 0.0f;
		};
		// The smallest that has twice what is needed, as far as the design goes. Half of that is shown.
		// GeneralsX @bugfix Jarrod Strachan 27/12/2026 And further, until everything has its place: the hundreds of leaves of a
		// hedge did not all fit, and those left over were painted in front of the picture's memory, which ended the game.
		for (l.pixels = std::min(256u, design.pixels);; l.pixels *= 2u)
		{
			const float density = place(static_cast<int>(l.pixels));
			const bool plenty = density * l.metre >= 2.0f * enough(design);
			l.kept = plenty ? l.pixels / 2u : l.pixels;
			if (plenty || (density > 0.0f && l.pixels >= design.pixels))
				break;
		}

		// Which way the surface turns at each edge.
		std::map<std::array<int, 7>, std::vector<std::pair<size_t, size_t>>> shared;
		auto near = [](float v) { return static_cast<int>(std::lround(v * 5000.0f)); };
		for (size_t i = 0; i < l.polys.size(); ++i)
		{
			Poly &p = l.polys[i];
			p.edges.assign(p.at.size(), 0.0f);
			for (size_t e = 0; e < p.at.size(); ++e)
			{
				std::array<int, 3> a = { near(p.at[e].x), near(p.at[e].y), near(p.at[e].z) };
				const V3 to = p.at[(e + 1u) % p.at.size()];
				std::array<int, 3> c = { near(to.x), near(to.y), near(to.z) };
				if (a == c)
					continue;
				if (c < a)
					std::swap(a, c);
				shared[{ p.shape, a[0], a[1], a[2], c[0], c[1], c[2] }].push_back({ i, e });
			}
		}
		auto middle = [](const Poly &p) { V3 c = {}; for (V3 v : p.at) c = c + v; return c * (1.0f / static_cast<float>(p.at.size())); };
		// (they pass smoothly into each other: as one at both ends of the edge)
		auto meet = [](const Poly &p, size_t a, const Poly &q, size_t b) {
			const size_t n = p.at.size(), m = q.at.size();
			return p.smooth.size() == n && q.smooth.size() == m && dot(p.smooth[a], q.smooth[(b + 1u) % m]) > 0.97f && dot(p.smooth[(a + 1u) % n], q.smooth[b]) > 0.97f;
		};
		for (auto &[key, both] : shared)
		{
			if (both.size() != 2u)
				continue;
			Poly &p = l.polys[both[0].first], &q = l.polys[both[1].first];
			if (p.chart == q.chart || (p.soft && q.soft && meet(p, both[0].second, q, both[1].second)))
				continue;
			const float angle = std::acos(std::clamp(dot(p.normal, q.normal), -1.0f, 1.0f));
			if (angle < 0.15f)
				continue;
			const float way = dot(p.normal, middle(q) - middle(p)) < 0.0f ? angle : -angle;
			p.edges[both[0].second] = way;
			q.edges[both[1].second] = way;
		}
		return made;
}


size_t s_scenery = 0; // where in the list the scenery begins

const std::vector<Design> &designs()
{
	static const std::vector<Design> s_all = [] {
		std::vector<Design> all;
		for (const std::vector<Design> *side : { &designsUSA(), &designsUSAAir(), &designsUSABuildings(), &designsUSASoldiers(),
			&designsChina(), &designsChinaAir(), &designsChinaBase(), &designsChinaDefences(), &designsChinaSoldiers(),
			&designsGLA(), &designsGLABase(), &designsGLADefences(), &designsGLASoldiers(), &designsNeutral(),
			&designsNeutralTech(), &designsNeutralDepots(), &designsNeutralField(), &designsWorks() })
			all.insert(all.end(), side->begin(), side->end());
		s_scenery = all.size();
		for (const std::vector<Design> *place : { &designsNeutralTowns(), &designsTownsAsiaCity(), &designsTownsAsiaOld(), &designsTownsStan(), &designsTownsDesert(),
			&designsTownsEurope(), &designsTownsAmerica(), &designsTownsIndustry(), &designsTownsSites(), &designsCars(),
			&designsTrucks(), &designsCivilians(), &designsStreetProps(), &designsYardProps(), &designsMonuments(), &designsCinema(), &designsLoads(), &designsTrees(), &designsMountains() })
			all.insert(all.end(), place->begin(), place->end());
		return all;
	}();
	return s_all;
}

const Layout &layout(int design)
{
	struct Made { std::once_flag once; std::unique_ptr<Layout> layout; };
	static std::vector<Made> s_made(designs().size());
	Made &m = s_made[static_cast<size_t>(design)]; // (each on its own: a match asks for hundreds, with many threads)
	std::call_once(m.once, [&] { m.layout = lay(designs()[static_cast<size_t>(design)]); });
	return *m.layout;
}

// Four numbers at a time, with the processor's own instructions for it: a sum gives each the very result it gives one alone.
#if defined(__ARM_NEON) || defined(_M_ARM64)
struct F4 { float32x4_t v; };
struct M4 { uint32x4_t v; };
inline F4 all4(float x) { return { vdupq_n_f32(x) }; }
inline F4 load4(const float *p) { return { vld1q_f32(p) }; }
inline void store4(float *p, F4 a) { vst1q_f32(p, a.v); }
inline F4 operator+(F4 a, F4 b) { return { vaddq_f32(a.v, b.v) }; }
inline F4 operator-(F4 a, F4 b) { return { vsubq_f32(a.v, b.v) }; }
inline F4 operator*(F4 a, F4 b) { return { vmulq_f32(a.v, b.v) }; }
inline F4 operator/(F4 a, F4 b) { return { vdivq_f32(a.v, b.v) }; }
inline F4 min4(F4 a, F4 b) { return { vminq_f32(a.v, b.v) }; }
inline F4 max4(F4 a, F4 b) { return { vmaxq_f32(a.v, b.v) }; }
inline M4 operator<(F4 a, F4 b) { return { vcltq_f32(a.v, b.v) }; }
inline M4 operator<=(F4 a, F4 b) { return { vcleq_f32(a.v, b.v) }; }
inline M4 operator&(M4 a, M4 b) { return { vandq_u32(a.v, b.v) }; }
inline unsigned bits4(M4 m)
{
	static const uint32_t each[4] = { 1u, 2u, 4u, 8u };
	return vaddvq_u32(vandq_u32(m.v, vld1q_u32(each)));
}
#elif defined(__SSE2__) || defined(_M_X64)
struct F4 { __m128 v; };
struct M4 { __m128 v; };
inline F4 all4(float x) { return { _mm_set1_ps(x) }; }
inline F4 load4(const float *p) { return { _mm_loadu_ps(p) }; }
inline void store4(float *p, F4 a) { _mm_storeu_ps(p, a.v); }
inline F4 operator+(F4 a, F4 b) { return { _mm_add_ps(a.v, b.v) }; }
inline F4 operator-(F4 a, F4 b) { return { _mm_sub_ps(a.v, b.v) }; }
inline F4 operator*(F4 a, F4 b) { return { _mm_mul_ps(a.v, b.v) }; }
inline F4 operator/(F4 a, F4 b) { return { _mm_div_ps(a.v, b.v) }; }
inline F4 min4(F4 a, F4 b) { return { _mm_min_ps(a.v, b.v) }; }
inline F4 max4(F4 a, F4 b) { return { _mm_max_ps(a.v, b.v) }; }
inline M4 operator<(F4 a, F4 b) { return { _mm_cmplt_ps(a.v, b.v) }; }
inline M4 operator<=(F4 a, F4 b) { return { _mm_cmple_ps(a.v, b.v) }; }
inline M4 operator&(M4 a, M4 b) { return { _mm_and_ps(a.v, b.v) }; }
inline unsigned bits4(M4 m) { return static_cast<unsigned>(_mm_movemask_ps(m.v)); }
#else
struct F4 { float v[4]; };
struct M4 { unsigned v; };
template <class F> F4 each4(const F &one) { return { { one(0), one(1), one(2), one(3) } }; }
template <class F> M4 mark4(const F &one) { return { (one(0) ? 1u : 0u) | (one(1) ? 2u : 0u) | (one(2) ? 4u : 0u) | (one(3) ? 8u : 0u) }; }
inline F4 all4(float x) { return { { x, x, x, x } }; }
inline F4 load4(const float *p) { return { { p[0], p[1], p[2], p[3] } }; }
inline void store4(float *p, F4 a) { std::copy(a.v, a.v + 4, p); }
inline F4 operator+(F4 a, F4 b) { return each4([&](int i) { return a.v[i] + b.v[i]; }); }
inline F4 operator-(F4 a, F4 b) { return each4([&](int i) { return a.v[i] - b.v[i]; }); }
inline F4 operator*(F4 a, F4 b) { return each4([&](int i) { return a.v[i] * b.v[i]; }); }
inline F4 operator/(F4 a, F4 b) { return each4([&](int i) { return a.v[i] / b.v[i]; }); }
inline F4 min4(F4 a, F4 b) { return each4([&](int i) { return std::min(a.v[i], b.v[i]); }); }
inline F4 max4(F4 a, F4 b) { return each4([&](int i) { return std::max(a.v[i], b.v[i]); }); }
inline M4 operator<(F4 a, F4 b) { return mark4([&](int i) { return a.v[i] < b.v[i]; }); }
inline M4 operator<=(F4 a, F4 b) { return mark4([&](int i) { return a.v[i] <= b.v[i]; }); }
inline M4 operator&(M4 a, M4 b) { return { a.v & b.v }; }
inline unsigned bits4(M4 m) { return m.v; }
#endif

typedef std::array<V3, 3> Triangle;
struct Box
{
	V3 lo = { 1e9f, 1e9f, 1e9f }, hi = { -1e9f, -1e9f, -1e9f };
	void add(V3 a, V3 b)
	{
		lo = { std::min(lo.x, a.x), std::min(lo.y, a.y), std::min(lo.z, a.z) };
		hi = { std::max(hi.x, b.x), std::max(hi.y, b.y), std::max(hi.z, b.z) };
	}
};

// Triangles sorted into boxes within boxes, to ask what lies in the way of a ray: of four boxes or triangles at once.
// (A box is never entered later than what lies in it, rounded or not, so asking its grandchildren without its children
// changes nothing.)
struct Tree
{
	struct Node { Box box; int first, count, right; };
	struct Four { float lo[3][4], hi[3][4]; int32_t at[4]; }; // at: a Four, or a Leaf as ~at
	struct Leaf { float a[3][4], e[3][4], f[3][4]; int32_t id[4]; }; // a corner and two edges of each
	std::vector<Node> nodes;
	std::vector<Four> fours;
	std::vector<Leaf> leaves;

	// Of a pair, the first lot goes to the left; half of them (halves), or whatever gives rays the least to do. The
	// order of the triangles is left as sorted.
	void build(std::vector<std::pair<Triangle, int32_t>> &tri, bool halves, float margin)
	{
		if (tri.empty())
			return;
		split(tri, 0, static_cast<int>(tri.size()), halves);
		for (Node &n : nodes)
		{
			n.box.lo = n.box.lo - V3{ margin, margin, margin };
			n.box.hi = n.box.hi + V3{ margin, margin, margin };
		}
		widen(tri, 0);
	}

	int split(std::vector<std::pair<Triangle, int32_t>> &tri, int first, int count, bool halves)
	{
		Node n = { {}, first, count, 0 };
		for (int i = first; i < first + count; ++i)
			for (V3 v : tri[static_cast<size_t>(i)].first)
				n.box.add(v, v);
		const int id = static_cast<int>(nodes.size());
		nodes.push_back(n);
		if (count > 4)
		{
			int left = count / 2;
			if (halves)
			{
				const V3 d = n.box.hi - n.box.lo;
				const int axis = d.x > d.y && d.x > d.z ? 0 : d.y > d.z ? 1 : 2;
				std::nth_element(tri.begin() + first, tri.begin() + first + left, tri.begin() + first + count, [&](auto &p, auto &q) { return middle(p.first, axis) < middle(q.first, axis); });
			}
			else
				left = divide(tri, first, count);
			nodes[static_cast<size_t>(id)].count = 0;
			split(tri, first, left, halves);
			const int right = split(tri, first + left, count - left, halves);
			nodes[static_cast<size_t>(id)].right = right;
		}
		return id;
	}

	static float middle(const Triangle &t, int axis) // (three times it)
	{
		return axis == 0 ? t[0].x + t[1].x + t[2].x : axis == 1 ? t[0].y + t[1].y + t[2].y : t[0].z + t[1].z + t[2].z;
	}

	// Sorts some into two lots and tells how many the first has: where the surface of the box round each, times what is
	// in it, is the least.
	static int divide(std::vector<std::pair<Triangle, int32_t>> &tri, int first, int count)
	{
		constexpr int kSteps = 16;
		struct Lot
		{
			Box box;
			int count = 0;
			void add(const Lot &o) { box.add(o.box.lo, o.box.hi); count += o.count; }
			float cost() const { const V3 d = box.hi - box.lo; return (d.x * d.y + d.y * d.z + d.z * d.x) * static_cast<float>((count + 3) / 4); }
		};
		const auto stepOf = [&](float at, float lo, float per) { return std::clamp(static_cast<int>((at - lo) * per), 0, kSteps - 1); };
		const auto begin = tri.begin() + first, end = begin + count;
		float best = 1e30f, from = 0.0f, scale = 0.0f;
		int bestAxis = -1, bestAt = 0;
		for (int axis = 0; axis < 3; ++axis)
		{
			float lo = 1e30f, hi = -1e30f;
			for (auto t = begin; t != end; ++t)
			{
				lo = std::min(lo, middle(t->first, axis));
				hi = std::max(hi, middle(t->first, axis));
			}
			if (hi - lo < 1e-5f)
				continue;
			const float per = static_cast<float>(kSteps) / (hi - lo);
			Lot steps[kSteps], before[kSteps], sum;
			for (auto t = begin; t != end; ++t)
			{
				Lot &l = steps[stepOf(middle(t->first, axis), lo, per)];
				for (V3 v : t->first)
					l.box.add(v, v);
				++l.count;
			}
			for (int i = 0; i < kSteps; ++i)
			{
				before[i] = sum;
				sum.add(steps[i]);
			}
			sum = Lot();
			for (int i = kSteps - 1; i > 0; --i)
			{
				sum.add(steps[i]);
				if (sum.count == 0 || before[i].count == 0)
					continue;
				const float cost = before[i].cost() + sum.cost();
				if (cost < best)
				{
					best = cost;
					bestAxis = axis;
					bestAt = i;
					from = lo;
					scale = per;
				}
			}
		}
		if (bestAxis < 0)
			return count / 2; // all in one place
		return static_cast<int>(std::partition(begin, end, [&](const auto &t) { return stepOf(middle(t.first, bestAxis), from, scale) < bestAt; }) - begin);
	}

	int32_t leafOf(const std::vector<std::pair<Triangle, int32_t>> &tri, const Node &n)
	{
		Leaf l = {}; // (one with no size is never hit)
		for (int i = 0; i < n.count; ++i)
		{
			const Triangle &t = tri[static_cast<size_t>(n.first + i)].first;
			const V3 e = t[1] - t[0], f = t[2] - t[0];
			l.a[0][i] = t[0].x; l.a[1][i] = t[0].y; l.a[2][i] = t[0].z;
			l.e[0][i] = e.x; l.e[1][i] = e.y; l.e[2][i] = e.z;
			l.f[0][i] = f.x; l.f[1][i] = f.y; l.f[2][i] = f.z;
			l.id[i] = tri[static_cast<size_t>(n.first + i)].second;
		}
		leaves.push_back(l);
		return ~static_cast<int32_t>(leaves.size() - 1u);
	}

	int32_t widen(const std::vector<std::pair<Triangle, int32_t>> &tri, int id)
	{
		int kids[4], count = 0;
		const auto add = [&](int kid) {
			const Node &n = nodes[static_cast<size_t>(kid)];
			if (n.count == 0)
			{
				kids[count++] = kid + 1;
				kids[count++] = n.right;
			}
			else
				kids[count++] = kid;
		};
		if (const Node &n = nodes[static_cast<size_t>(id)]; n.count == 0)
		{
			add(id + 1);
			add(n.right);
		}
		else
			kids[count++] = id;
		const size_t made = fours.size();
		fours.emplace_back();
		Four f = {};
		for (int k = 0; k < 4; ++k)
		{
			const bool is = k < count;
			const Node n = is ? nodes[static_cast<size_t>(kids[k])] : Node{ { { 1e9f, 1e9f, 1e9f }, { 1e9f, 1e9f, 1e9f } }, 0, 0, 0 };
			f.lo[0][k] = n.box.lo.x; f.lo[1][k] = n.box.lo.y; f.lo[2][k] = n.box.lo.z;
			f.hi[0][k] = n.box.hi.x; f.hi[1][k] = n.box.hi.y; f.hi[2][k] = n.box.hi.z;
			f.at[k] = !is ? 0 : n.count == 0 ? widen(tri, kids[k]) : leafOf(tri, n);
		}
		fours[made] = f;
		return static_cast<int32_t>(made);
	}

	// How far a ray gets, at most far; and what stops it, or -1. inv: one by each of its direction.
	float cast(V3 o, V3 d, V3 inv, float far, int32_t &what) const
	{
		what = -1;
		const F4 ox = all4(o.x), oy = all4(o.y), oz = all4(o.z), dx = all4(d.x), dy = all4(d.y), dz = all4(d.z), ix = all4(inv.x), iy = all4(inv.y), iz = all4(inv.z), none = all4(0.0f), one = all4(1.0f), tiny = all4(1e-10f);
		struct Wait { int32_t at; float from; } stack[256];
		int top = 0;
		stack[top++] = { 0, 0.0f };
		while (top > 0)
		{
			const Wait w = stack[--top];
			if (w.from > far)
				continue;
			if (w.at >= 0)
			{
				const Four &n = fours[static_cast<size_t>(w.at)];
				const F4 x0 = (load4(n.lo[0]) - ox) * ix, x1 = (load4(n.hi[0]) - ox) * ix, y0 = (load4(n.lo[1]) - oy) * iy, y1 = (load4(n.hi[1]) - oy) * iy, z0 = (load4(n.lo[2]) - oz) * iz, z1 = (load4(n.hi[2]) - oz) * iz;
				const F4 in = max4(max4(min4(x0, x1), min4(y0, y1)), max4(min4(z0, z1), none)), out = min4(min4(max4(x0, x1), max4(y0, y1)), min4(max4(z0, z1), all4(far)));
				const unsigned hit = bits4(in <= out);
				if (hit == 0u)
					continue;
				float from[4];
				store4(from, in);
				for (int k = 3; k >= 0; --k) // (the first is asked first)
					if ((hit >> k & 1u) != 0u && top < 256)
						stack[top++] = { n.at[k], from[k] };
				continue;
			}
			const Leaf &t = leaves[static_cast<size_t>(~w.at)];
			const F4 ex = load4(t.e[0]), ey = load4(t.e[1]), ez = load4(t.e[2]), fx = load4(t.f[0]), fy = load4(t.f[1]), fz = load4(t.f[2]);
			const F4 px = dy * fz - dz * fy, py = dz * fx - dx * fz, pz = dx * fy - dy * fx, det = ex * px + ey * py + ez * pz;
			const F4 sx = ox - load4(t.a[0]), sy = oy - load4(t.a[1]), sz = oz - load4(t.a[2]), qx = sy * ez - sz * ey, qy = sz * ex - sx * ez, qz = sx * ey - sy * ex;
			const F4 u = (sx * px + sy * py + sz * pz) / det, v = (dx * qx + dy * qy + dz * qz) / det, at = (fx * qx + fy * qy + fz * qz) / det;
			const unsigned hit = bits4((tiny <= max4(det, none - det)) & (none <= u) & (none <= v) & (u + v <= one) & (none < at) & (at < all4(far)));
			if (hit == 0u)
				continue;
			float ways[4];
			store4(ways, at);
			for (int k = 0; k < 4; ++k)
				if ((hit >> k & 1u) != 0u && ways[k] < far)
				{
					far = ways[k];
					what = t.id[k];
				}
		}
		return far;
	}
};

// GeneralsX @performance Jarrod Strachan 26/12/2026 Painting spent four fifths of its time asking what lies in the way of a
// ray. The tree that was always asked splits everything in halves; a better one is asked first now. The answers must be
// the same to the last bit, as pictures must not differ between players, and rounding makes the old tree pass by a triangle
// at the very rim of its box now and then: so what the new one finds counts only if the old one is sure to find it too,
// and in the rare other case that one is asked itself. (The new one's boxes are a little larger, so it passes nothing by.)
struct Rays
{
	std::vector<Triangle> tri;
	std::vector<Box> boxOf; // for each, the old tree's smallest box with it in
	Tree halves, quick;

	void build()
	{
		std::vector<std::pair<Triangle, int32_t>> all;
		for (const Triangle &t : tri)
			all.push_back({ t, static_cast<int32_t>(all.size()) });
		std::vector<std::pair<Triangle, int32_t>> again = all;
		halves.build(all, true, 0.0f);
		boxOf.resize(tri.size());
		for (const Tree::Node &n : halves.nodes)
			for (int i = n.first; i < n.first + n.count; ++i)
				boxOf[static_cast<size_t>(all[static_cast<size_t>(i)].second)] = n.box;
		quick.build(again, false, 0.002f);
	}

	// How far a ray gets, at most far.
	float cast(V3 o, V3 d, float far) const
	{
		if (tri.empty())
			return far; // all that is drawn is loose and shades nothing
		const V3 inv = { 1.0f / (std::fabs(d.x) > 1e-7f ? d.x : 1e-7f), 1.0f / (std::fabs(d.y) > 1e-7f ? d.y : 1e-7f), 1.0f / (std::fabs(d.z) > 1e-7f ? d.z : 1e-7f) };
		int32_t what = -1;
		const float way = quick.cast(o, d, inv, far, what);
		if (what < 0)
			return far;
		const Box &b = boxOf[static_cast<size_t>(what)];
		const float x0 = (b.lo.x - o.x) * inv.x, x1 = (b.hi.x - o.x) * inv.x, y0 = (b.lo.y - o.y) * inv.y, y1 = (b.hi.y - o.y) * inv.y, z0 = (b.lo.z - o.z) * inv.z, z1 = (b.hi.z - o.z) * inv.z;
		if (std::max({ std::min(x0, x1), std::min(y0, y1), std::min(z0, z1), 0.0f }) <= std::min({ std::max(x0, x1), std::max(y0, y1), std::max(z0, z1), way }))
			return way;
		return halves.cast(o, d, inv, far, what);
	}
};

uint32_t mixed(uint32_t x, uint32_t y, uint32_t z)
{
	return hash(x + z * 0x9e3779b1u, y ^ (z << 16), 77u);
}
// Smooth noise in space, 0..1.
float noise3(V3 p)
{
	const float fx = std::floor(p.x), fy = std::floor(p.y), fz = std::floor(p.z);
	const uint32_t ix = static_cast<uint32_t>(static_cast<int>(fx)), iy = static_cast<uint32_t>(static_cast<int>(fy)), iz = static_cast<uint32_t>(static_cast<int>(fz));
	auto ease = [](float t) { return t * t * (3.0f - 2.0f * t); };
	const float x = ease(p.x - fx), y = ease(p.y - fy), z = ease(p.z - fz);
	float r[2];
	for (uint32_t k = 0; k < 2u; ++k)
	{
		auto v = [&](uint32_t i, uint32_t j) { return static_cast<float>(mixed(ix + i, iy + j, iz + k) & 0xffffu) / 65535.0f; };
		const float a = v(0, 0) + (v(1, 0) - v(0, 0)) * x, b = v(0, 1) + (v(1, 1) - v(0, 1)) * x;
		r[k] = a + (b - a) * y;
	}
	return r[0] + (r[1] - r[0]) * z;
}
float ramp(float a, float b, float x)
{
	const float t = std::clamp((x - a) / (b - a), 0.0f, 1.0f);
	return t * t * (3.0f - 2.0f * t);
}

// A large painted face is made of plates: cut in two, and those again, never quite in the middle.
struct Panel { float x0, y0, x1, y1; uint32_t id; };
void cut(Panel p, float plates, std::vector<Panel> &out)
{
	const float w = p.x1 - p.x0, h = p.y1 - p.y0;
	const uint32_t r = hash(p.id, 5u, 9u);
	if (std::max(w, h) < plates + 0.3f * static_cast<float>(r & 255u) / 255.0f || std::max(w, h) * 0.5f < 0.2f)
	{
		out.push_back(p);
		return;
	}
	const float at = 0.36f + 0.28f * static_cast<float>((r >> 8) & 255u) / 255.0f;
	Panel a = p, b = p;
	a.id = p.id * 2u + 1u;
	b.id = p.id * 2u + 2u;
	if (w > h)
		a.x1 = b.x0 = p.x0 + w * at;
	else
		a.y1 = b.y0 = p.y0 + h * at;
	cut(a, plates, out);
	cut(b, plates, out);
}

struct Dress { bool hit = false, snow = false; }; // how a structure has fared

struct Texel { float c[3] = {}, sx = 0.0f, sy = 0.0f, rough = 0.5f, metal = 0.0f; };

// The features of a face, in metres from the middle of the head: ahead x, to its left y, up z.
void paintFace(V3 q, V3 n, const float hair[3], float beard, float c[3], Texel &t)
{
	auto toward = [&](const float to[3], float k) { for (int i = 0; i < 3; ++i) c[i] += (to[i] - c[i]) * std::clamp(k, 0.0f, 1.0f); };
	const float y = std::fabs(q.y), front = ramp(0.0f, 0.05f, q.x);
	const float lash[3] = { 0.05f, 0.035f, 0.03f }, white[3] = { 0.62f, 0.60f, 0.57f }, iris[3] = { 0.06f, 0.045f, 0.035f };
	const float lips[3] = { c[0] * 0.80f, c[1] * 0.56f, c[2] * 0.56f }, blood[3] = { c[0] * 1.04f, c[1] * 0.82f, c[2] * 0.80f }, sunken[3] = { c[0] * 0.66f, c[1] * 0.58f, c[2] * 0.56f };
	auto spot = [](float a, float b, float w, float h) { return std::sqrt(a * a / (w * w) + b * b / (h * h)); };
	toward(blood, front * 0.55f * (1.0f - ramp(0.3f, 1.0f, spot(y - 0.045f, q.z + 0.026f, 0.030f, 0.024f)))); // cheeks
	toward(blood, front * 0.60f * (1.0f - ramp(0.4f, 1.0f, spot(y, q.z + 0.026f, 0.017f, 0.016f)))); // the tip of the nose
	toward(sunken, front * 0.75f * (1.0f - ramp(0.45f, 1.0f, spot(y - 0.031f, q.z - 0.013f, 0.026f, 0.018f)))); // round the eyes
	// Whiskers over jaw, chin and lip; the hair line.
	if (beard > 0.0f)
	{
		const float jaw = ramp(-0.020f, -0.040f, q.z + 0.35f * std::max(0.045f - q.x, 0.0f) - 0.02f * noise3(q * 90.0f)) * ramp(-0.035f, -0.005f, q.x);
		const float lip = 1.0f - ramp(0.5f, 1.0f, spot(y, q.z + 0.0475f, 0.030f, 0.008f)), mouth = 1.0f - ramp(0.5f, 1.0f, spot(y, q.z + 0.061f, 0.024f, 0.009f));
		toward(hair, beard * (0.75f + 0.5f * noise3(q * 260.0f)) * std::max(jaw * (1.0f - mouth), lip * front));
	}
	const float mouth = spot(y, q.z + 0.061f, 0.025f, 0.0085f);
	toward(lips, front * 0.85f * (1.0f - ramp(0.6f, 1.0f, mouth)));
	toward(lash, front * 0.70f * (1.0f - ramp(0.4f, 1.0f, spot(y, q.z + 0.061f, 0.025f, 0.0019f))));
	toward(lash, front * 0.8f * (1.0f - ramp(0.4f, 1.0f, spot(y - 0.0095f, q.z + 0.037f, 0.0055f, 0.003f)))); // nostrils
	const float eye = spot(y - 0.0315f, q.z - 0.0125f - 0.06f * (y - 0.0315f), 0.0155f, 0.0068f);
	if (q.x > 0.03f && eye < 1.0f)
	{
		toward(white, 1.0f - ramp(0.82f, 1.0f, eye));
		toward(iris, 1.0f - ramp(0.75f, 1.0f, spot(y - 0.0315f, q.z - 0.0128f, 0.0068f, 0.0068f)));
		t.rough = 0.15f;
	}
	toward(lash, front * 0.9f * (1.0f - ramp(0.35f, 1.0f, spot(y - 0.0315f, q.z - 0.0185f + 7.0f * (y - 0.0315f) * (y - 0.0315f), 0.0185f, 0.0032f))));
	toward(hair, front * 0.9f * (1.0f - ramp(0.45f, 1.0f, spot(y - 0.033f, q.z - 0.0315f + 6.0f * (y - 0.036f) * (y - 0.036f), 0.0215f, 0.0052f + 0.0015f * noise3(q * 300.0f)))));
	(void)n;
}

// One point of the skin. along: which ways its picture runs there; open: how much of the sky it sees.
Texel paintPoint(const Layout &l, const Dress &dress, const Poly &p, P2 f, V3 at, V3 n, const V3 *along, float open, float small, const std::vector<Panel> &panels)
{
	Texel t;
	if (p.tint.kind == Glow)
	{
		const float c[3] = { p.tint.r, p.tint.g, p.tint.b };
		std::copy(c, c + 3, t.c);
		t.rough = 0.9f;
		return t;
	}
	const float broad = noise3(at * 1.4f), mid = noise3(at * 5.3f), fine = noise3(at * 21.0f), grain = noise3(at * 63.0f);
	float c[3] = { p.tint.r, p.tint.g, p.tint.b };
	const bool person = p.tint.kind == Worn || p.tint.kind == Flesh || p.tint.kind == Hide, masonry = p.tint.kind >= Wall, paint = p.tint.kind != Bare && p.tint.kind != Cloth && !person && !masonry && !(p.tint.kind == TeamPaint && p.tint.rough > 0.8f); // (dyed)
	if (p.tint.kind == Hazard)
	{
		const float s = (f.x + f.y) / 0.62f;
		if (s - std::floor(s) < 0.5f)
			c[0] = c[1] = c[2] = 0.08f;
	}
	if (p.tint.blotch > 0.0f && p.tint.kind != Flesh)
	{
		const float two[3] = { p.tint.r2, p.tint.g2, p.tint.b2 }, k = ramp((p.tint.kind == Plaster ? 0.610f : 0.485f), (p.tint.kind == Plaster ? 0.640f : 0.515f), noise3(at * (1.0f / p.tint.blotch) + V3{ 3.0f, 8.0f, 5.0f }) * 0.86f + broad * 0.1f + mid * 0.04f);
		for (int i = 0; i < 3; ++i)
			c[i] += (two[i] - c[i]) * k;
	}
	if (p.tint.kind == Marking)
	{
		const float two[3] = { p.tint.r2, p.tint.g2, p.tint.b2 }, k = ramp(0.46f, 0.64f, fine * 0.4f + mid * 0.35f + broad * 0.25f) * 0.9f;
		for (int i = 0; i < 3; ++i)
			c[i] += (two[i] - c[i]) * k;
	}
	if (p.tint.kind == Cloth && p.tint.blotch <= 0.0f) // printed
	{
		const float print = ramp(0.5f, 0.56f, noise3(at * 1.9f + V3{ 7.0f, 3.0f, 1.0f }) * 0.75f + mid * 0.25f), other = ramp(0.56f, 0.62f, noise3(at * 2.3f + V3{ 1.0f, 9.0f, 4.0f }));
		const float green[3] = { 0.25f, 0.26f, 0.16f }, brown[3] = { 0.30f, 0.23f, 0.15f };
		for (int i = 0; i < 3; ++i)
		{
			c[i] += (green[i] - c[i]) * 0.75f * print;
			c[i] += (brown[i] - c[i]) * 0.6f * other;
		}
	}
	if (p.tint.kind == Cloth) // lies in folds
	{
		t.sx += 0.5f * (noise3(at * 3.1f) - noise3(at * 3.1f + p.u * 0.25f));
		t.sy += 0.5f * (noise3(at * 3.1f) - noise3(at * 3.1f + p.v * 0.25f));
	}
	if (p.tint.kind == Worn || (l.soldier && p.tint.kind == TeamPaint && p.tint.rough > 0.8f))
	{
		// Creases, drawn out across the way it hangs, finer ones between them; a rough weave.
		auto creases = [](V3 q) {
			const float bend = noise3(q * 5.0f) * 1.7f;
			const V3 w = { q.x * 7.5f + bend, q.y * 7.5f - bend, q.z * 15.0f + bend * 1.4f };
			const float a = 1.0f - std::fabs(2.0f * noise3(w) - 1.0f), b = 1.0f - std::fabs(2.0f * noise3(w * 2.3f + V3{ 5.0f, 2.0f, 8.0f }) - 1.0f);
			return a * a * 0.68f + b * b * 0.32f;
		};
		const float step = 0.006f, here = creases(at);
		const float weave = noise3(at * 210.0f);
		t.sx -= 0.62f * (creases(at + along[0] * step) - here) / step * 0.045f + 0.18f * (weave - 0.5f);
		t.sy -= 0.62f * (creases(at + along[1] * step) - here) / step * 0.045f + 0.18f * (noise3(at * 210.0f + V3{ 9.0f, 9.0f, 9.0f }) - 0.5f);
		const float deep = 0.74f + 0.38f * ramp(0.12f, 0.80f, here), worked = 0.91f + 0.18f * weave;
		for (float &x : c)
			x *= deep * worked;
		// Faded where it is stretched and rubbed.
		const float faded = 0.22f * ramp(0.55f, 0.85f, here * 0.6f + mid * 0.5f);
		const float gray = (c[0] + c[1] + c[2]) / 3.0f * 1.25f;
		if (p.tint.kind == Worn)
			for (float &x : c)
				x += (gray - x) * faded;
	}
	if (p.tint.kind == Hide)
	{
		const float grained = noise3(at * 120.0f), scuffed = ramp(0.56f, 0.78f, fine * 0.55f + mid * 0.45f);
		for (float &x : c)
			x = x * (0.88f + 0.24f * grained) + 0.055f * scuffed;
		t.sx += 0.30f * (grained - 0.5f) + 0.35f * (noise3(at * 16.0f + along[0] * 0.12f) - noise3(at * 16.0f));
		t.sy += 0.30f * (noise3(at * 120.0f + V3{ 4.0f, 4.0f, 4.0f }) - 0.5f) + 0.35f * (noise3(at * 16.0f + along[1] * 0.12f) - noise3(at * 16.0f));
	}
	if (p.tint.kind == Flesh)
	{
		const float two[3] = { p.tint.r2, p.tint.g2, p.tint.b2 };
		const float pores = noise3(at * 150.0f);
		const float warm = 0.10f * (mid - 0.45f);
		c[0] *= 1.0f + warm; c[1] *= 1.0f - 0.4f * warm; c[2] *= 1.0f - 0.7f * warm;
		for (float &x : c)
			x *= 0.96f + 0.08f * pores;
		if (p.skull.x != 0.0f || p.skull.z != 0.0f)
			paintFace(at - p.skull, n, two, p.tint.blotch, c, t);
	}
	const float mottle = 1.0f + 0.13f * (broad - 0.5f) + 0.10f * (mid - 0.5f) + 0.07f * (fine - 0.5f) + 0.05f * (grain - 0.5f);
	for (float &x : c)
		x *= mottle;
	t.rough = p.tint.rough + (p.tint.rough > 0.15f ? 0.22f * (mid - 0.5f) + 0.12f * (fine - 0.5f) : 0.0f);
	t.metal = p.tint.metal;
	auto toward = [&](const float to[3], float k) { for (int i = 0; i < 3; ++i) c[i] += (to[i] - c[i]) * k; };
	float worn = 0.0f, corner = 0.0f, gap = 0.0f, line = 0.0f, lit = 0.0f;
	if (p.tint.kind == Wall)
	{
		// Boards of six ribs each.
		const float s = f.x / 0.108f, z = s - std::floor(s), board = std::floor(s / 6.0f), in = s - board * 6.0f;
		t.sx += z < 0.16f ? 0.55f : z > 0.3f && z < 0.46f ? -0.55f : 0.0f;
		line = std::max(line, z < 0.42f ? 0.34f : 0.0f);
		const float tone = 1.0f + 0.12f * (static_cast<float>(hash(static_cast<uint32_t>(static_cast<int>(board) + 64), static_cast<uint32_t>(p.chart), 3u) & 255u) / 255.0f - 0.5f);
		for (float &x : c)
			x *= tone;
		if (in < 0.12f)
			gap = std::max(gap, 0.6f);
	}
	if (p.tint.kind == Concrete)
	{
		const float s = f.y / 0.62f, z = (s - std::floor(s)) * 0.62f;
		line = std::max(line, 0.5f * (1.0f - ramp(0.006f, 0.02f, z)));
		const float bx = f.x / 0.8f, hx = (bx - std::floor(bx) - 0.5f) * 0.8f, hy = z - 0.31f;
		if (hx * hx + hy * hy < 0.0003f)
			gap = std::max(gap, 0.5f);
	}
	if (p.tint.kind == Wood)
	{
		P2 size = { 0.0f, 0.0f };
		for (P2 q : p.flat)
			size = { std::max(size.x, q.x), std::max(size.y, q.y) };
		const bool tall = size.y > size.x; // the planks lie along it
		const float s = (tall ? f.x : f.y) / 0.13f, z = s - std::floor(s), g = tall ? f.y : f.x;
		const float grainy = noise3({ s * 7.0f, g * 2.2f, static_cast<float>(p.chart) }), tone = 1.0f + 0.24f * (static_cast<float>(hash(static_cast<uint32_t>(static_cast<int>(s)), static_cast<uint32_t>(p.chart), 5u) & 255u) / 255.0f - 0.5f);
		for (float &x : c)
			x *= tone * (0.82f + 0.36f * grainy);
		if (z < 0.08f)
			gap = std::max(gap, 0.75f);
	}
	const float second[3] = { p.tint.r2, p.tint.g2, p.tint.b2 };
	auto chance = [&](int i, int j, uint32_t salt) { return static_cast<float>(hash(static_cast<uint32_t>(i + 4096), static_cast<uint32_t>(j + 4096), static_cast<uint32_t>(p.chart) * 7u + salt) & 1023u) / 1023.0f; };
	// Bricks: how near the joint, 0..1, and the tone of this one.
	auto bricks = [&](float long_, float high, float &joint, float &tone) {
		const int row = static_cast<int>(std::floor(f.y / high));
		const float s = f.x / long_ + ((row & 1) ? 0.5f : 0.0f), x = (s - std::floor(s)) * long_, y = f.y - static_cast<float>(row) * high, d = std::min({ x, long_ - x, y, high - y });
		joint = 1.0f - ramp(0.006f, 0.016f, d + 0.006f * (fine - 0.5f));
		tone = 0.80f + 0.40f * chance(static_cast<int>(std::floor(s)), row, 17u);
	};
	if (p.tint.kind == Stone)
	{
		// Each stone round a point of its own, wider than high; the two nearest tell how far the joint is.
		const float wide = 0.46f, high = 0.27f, qx = f.x / wide + 0.35f * (mid - 0.5f), qy = f.y / high + 0.35f * (broad - 0.5f);
		const int ix = static_cast<int>(std::floor(qx)), iy = static_cast<int>(std::floor(qy));
		float one = 9.0f, two = 9.0f, ox = 0.0f, oy = 0.0f;
		int sx = 0, sy = 0;
		for (int j = -1; j <= 1; ++j)
			for (int i = -1; i <= 1; ++i)
			{
				const float dx = static_cast<float>(ix + i) + 0.18f + 0.64f * chance(ix + i, iy + j, 3u) - qx, dy = static_cast<float>(iy + j) + 0.22f + 0.56f * chance(ix + i, iy + j, 5u) - qy, d = std::sqrt(dx * dx + dy * dy);
				if (d < one)
					two = one, one = d, ox = dx, oy = dy, sx = ix + i, sy = iy + j;
				else
					two = std::min(two, d);
			}
		const float edge = two - one, joint = 1.0f - ramp(0.05f, 0.17f, edge + 0.06f * (fine - 0.5f)), tone = 0.72f + 0.52f * chance(sx, sy, 11u), warm = 0.10f * (chance(sx, sy, 13u) - 0.5f);
		c[0] *= tone * (1.0f + warm); c[1] *= tone; c[2] *= tone * (1.0f - warm);
		for (float &x : c)
			x *= 0.86f + 0.34f * ramp(0.1f, 0.6f, edge);
		toward(second, joint);
		const float round = (1.0f - ramp(0.14f, 0.42f, edge)) * (1.0f - joint);
		t.sx += ox * 1.7f * round;
		t.sy += oy * 1.7f * round;
		corner = std::max(corner, 0.5f * joint);
	}
	if (p.tint.kind == Brick)
	{
		float joint, tone;
		bricks(0.27f, 0.095f, joint, tone);
		for (float &x : c)
			x *= tone;
		toward(second, joint * 0.85f);
		line = std::max(line, joint * 0.3f);
	}
	if (p.tint.kind == Plaster)
	{
		// Hairline cracks; laid on in broad strokes; damp below.
		const float crack = std::fabs(noise3(at * 1.7f + V3{ 4.0f, 1.0f, 6.0f }) - 0.5f + 0.09f * (mid - 0.5f) + 0.04f * (fine - 0.5f));
		gap = std::max(gap, 0.42f * (1.0f - ramp(0.0015f, 0.006f, crack)) * ramp(0.45f, 0.6f, broad));
		t.sx += 0.25f * (mid - 0.5f);
		t.sy += 0.25f * (fine - 0.5f);
		if (p.tint.blotch > 0.0f)
		{
			// (the blend above gave the colour; here are its bricks and the broken rim)
			const float k = noise3(at * (1.0f / p.tint.blotch) + V3{ 3.0f, 8.0f, 5.0f }) * 0.86f + broad * 0.1f + mid * 0.04f, off = ramp(0.610f, 0.640f, k);
			float joint, tone;
			bricks(0.30f, 0.11f, joint, tone);
			for (float &x : c)
				x *= 1.0f + (tone * (1.0f - 0.45f * joint) - 1.0f) * off;
			corner = std::max(corner, 0.9f * (1.0f - ramp(0.0f, 0.022f, std::fabs(k - 0.630f))) * (k > 0.630f ? 1.0f : 0.25f));
		}
	}
	if (p.tint.kind == Boards)
	{
		// Planks down the slope, in lengths that overlap.
		const float s = f.x / 0.30f, z = s - std::floor(s);
		const int plank = static_cast<int>(std::floor(s));
		const float e = f.y / 1.9f + 0.5f * chance(plank, 0, 23u), y = (e - std::floor(e)) * 1.9f, tone = 0.72f + 0.55f * chance(plank, static_cast<int>(std::floor(e)), 29u);
		const float grainy = noise3({ s * 6.0f, f.y * 1.4f, static_cast<float>(p.chart) });
		for (float &x : c)
			x *= tone * (0.84f + 0.32f * grainy);
		gap = std::max(gap, z < 0.10f || y < 0.03f ? 0.85f : 0.0f);
		line = std::max(line, z < 0.24f || y < 0.12f ? 0.5f : 0.0f);
		t.sx += z > 0.10f && z < 0.24f ? -0.8f : z > 0.90f ? 0.7f : 0.0f;
		t.sy += y > 0.03f && y < 0.07f ? 0.7f : 0.0f;
		worn = std::max(worn, z > 0.84f ? 0.7f : 0.0f);
	}
	if (p.tint.kind == Tiles)
	{
		const float s = f.x / 0.24f, z = (s - std::floor(s)) * 2.0f - 1.0f, y = f.y / 0.36f, v = y - std::floor(y), tone = 0.74f + 0.5f * chance(static_cast<int>(std::floor(s)), static_cast<int>(std::floor(y)), 31u);
		for (float &x : c)
			x *= tone * (1.08f - 0.42f * z * z);
		t.sx += -z * 1.1f;
		gap = std::max(gap, std::fabs(z) > 0.90f ? 0.8f : v < 0.07f ? 0.7f : 0.0f);
		line = std::max(line, v < 0.25f ? 0.45f : 0.0f);
		worn = std::max(worn, v > 0.86f ? 0.6f : 0.0f);
	}
	if (p.tint.kind == Earth)
	{
		const float dry = std::fabs(noise3(at * 1.9f + V3{ 2.0f, 5.0f, 9.0f }) - 0.5f + 0.12f * (mid - 0.5f) + 0.05f * (fine - 0.5f));
		gap = std::max(gap, 0.55f * (1.0f - ramp(0.004f, 0.018f, dry)));
		const float lumps = 0.75f + 0.5f * (broad * 0.5f + mid * 0.5f);
		for (float &x : c)
			x *= lumps;
		const float pebble = ramp(0.70f, 0.74f, fine);
		for (float &x : c)
			x *= 1.0f + 0.35f * pebble;
		t.sx += 1.4f * (noise3(at * 5.3f + p.u * 0.09f) - mid) + 0.8f * (noise3(at * 21.0f + p.u * 0.3f) - fine);
		t.sy += 1.4f * (noise3(at * 5.3f + p.v * 0.09f) - mid) + 0.8f * (noise3(at * 21.0f + p.v * 0.3f) - fine);
	}
	if (p.tint.kind == Scrap)
	{
		// Ribs up and down, sheet over sheet, eaten away from their edges.
		const float s = f.x / 0.11f * 6.2831853f, sheet = f.x / 0.98f, z = (sheet - std::floor(sheet)) * 0.98f, e = f.y / 2.3f, y = (e - std::floor(e)) * 2.3f;
		const int nth = static_cast<int>(std::floor(sheet)) * 31 + static_cast<int>(std::floor(e));
		const float tone = 0.74f + 0.5f * chance(nth, 1, 37u);
		t.sx += 0.75f * std::cos(s);
		for (float &x : c)
			x *= tone * (0.90f + 0.16f * std::sin(s));
		gap = std::max(gap, z < 0.014f || y < 0.014f ? 0.75f : 0.0f);
		const float run = noise3({ f.x * 9.0f, f.y * 0.8f, static_cast<float>(p.chart) * 2.3f }), eaten = ramp(0.46f, 0.66f, 0.34f * broad + 0.30f * mid + 0.16f * run + 0.30f * chance(nth, 2, 41u) + 0.22f * (1.0f - ramp(0.0f, 0.25f, std::min(z, y))));
		toward(second, 0.88f * eaten);
		for (float &x : c)
			x *= 1.0f - 0.25f * eaten * fine;
		t.metal *= 1.0f - eaten;
		t.rough += (0.92f - t.rough) * eaten;
	}

	// Its edges: rounded where they stand out, a bead of weld and dirt where they meet another.
	const float r = std::min(0.05f, small * 0.6f);
	for (size_t e = 0; e < p.edges.size(); ++e)
	{
		if (p.edges[e] == 0.0f)
			continue;
		const P2 a = p.flat[e], b = p.flat[(e + 1u) % p.flat.size()];
		const float ex = b.x - a.x, ey = b.y - a.y, l = std::max(ex * ex + ey * ey, 1e-9f);
		const float s = std::clamp(((f.x - a.x) * ex + (f.y - a.y) * ey) / l, 0.0f, 1.0f);
		const float dx = f.x - a.x - ex * s, dy = f.y - a.y - ey * s, d = std::sqrt(dx * dx + dy * dy);
		// Outwards across the edge (the corners run counter-clockwise).
		const float q = 1.0f / std::sqrt(l), ox = ey * q, oy = -ex * q;
		const float turn = std::tan(std::min(std::fabs(p.edges[e]), 1.7f) * 0.5f);
		if (p.edges[e] > 0.0f)
		{
			const float k = std::clamp(1.0f - d / r, 0.0f, 1.0f);
			t.sx -= ox * turn * k;
			t.sy -= oy * turn * k;
			const float bold = std::min(std::fabs(p.edges[e]) * 1.4f, 1.0f);
			worn = std::max(worn, std::clamp(1.0f - d / 0.075f, 0.0f, 1.0f) * bold);
			lit = std::max(lit, (1.0f - ramp(0.03f, 0.075f, d)) * bold * ramp(0.08f, 0.3f, small));
		}
		else
		{
			const float k = std::clamp(1.0f - d / (r * 0.7f), 0.0f, 1.0f);
			t.sx += ox * turn * 0.6f * k;
			t.sy += oy * turn * 0.6f * k;
			corner = std::max(corner, std::clamp(1.0f - d / 0.09f, 0.0f, 1.0f));
		}
	}

	for (const Panel &q : panels)
	{
		if (f.x < q.x0 || f.x > q.x1 || f.y < q.y0 || f.y > q.y1)
			continue;
		const uint32_t id = hash(q.id, 31u, 7u);
		const float tone = 1.0f + 0.13f * (static_cast<float>(id & 255u) / 255.0f - 0.5f);
		for (float &x : c)
			x *= tone;
		t.rough += 0.16f * (static_cast<float>((id >> 8) & 255u) / 255.0f - 0.5f);
		const float side[4] = { f.x - q.x0, q.x1 - f.x, f.y - q.y0, q.y1 - f.y };
		const float w = q.x1 - q.x0, h = q.y1 - q.y0, d = std::min({ side[0], side[1], side[2], side[3] });
		const int near = d == side[0] ? 0 : d == side[1] ? 1 : d == side[2] ? 2 : 3;
		if (p.tint.kind == Ground || p.tint.kind == Deck)
		{
			// Slabs, or sheets of felt that overlap: a joint, and here and there a crack.
			for (float &x : c)
				x *= 1.0f + (p.tint.kind == Deck ? 0.34f : 0.12f) * (static_cast<float>((id >> 4) & 255u) / 255.0f - 0.5f);
			gap = std::max(gap, 0.85f * (1.0f - ramp(0.011f, 0.022f, d)));
			line = std::max(line, 0.45f * (1.0f - ramp(0.015f, 0.10f, d)));
			worn = std::max(worn, 0.35f * (1.0f - ramp(0.02f, 0.05f, d)) * (d > 0.02f ? 1.0f : 0.0f));
			if (((id >> 16) & 3u) == 0u)
			{
				const float crack = std::fabs(noise3(at * 2.6f + V3{ 2.0f, 5.0f, 9.0f }) - 0.5f + 0.10f * (fine - 0.5f));
				gap = std::max(gap, 0.6f * (1.0f - ramp(0.003f, 0.009f, crack)));
			}
			break;
		}
		if (p.tint.kind == Sheet)
		{
			// Thin sheets, butted: a fine dark line, and rows of rivets beside it.
			gap = std::max(gap, 0.5f * (1.0f - ramp(0.006f, 0.014f, d)));
			line = std::max(line, 0.32f * (1.0f - ramp(0.012f, 0.05f, d)));
			worn = std::max(worn, 0.3f * (1.0f - ramp(0.02f, 0.04f, d)));
			const float along = near < 2 ? f.y : f.x, s = along / 0.075f, z = (s - std::floor(s) - 0.5f) * 0.075f, o = d - 0.05f, l = z * z + o * o;
			if (l < 0.00016f)
				corner = std::max(corner, 0.55f);
			if (((id >> 16) & 7u) == 1u && std::min(w, h) > 0.4f && std::fabs(d - 0.13f) < 0.008f) // a hatch in it
				gap = std::max(gap, 0.5f);
			break;
		}
		const float nx = near == 0 ? -1.0f : near == 1 ? 1.0f : 0.0f, ny = near == 2 ? -1.0f : near == 3 ? 1.0f : 0.0f;
		// The gap round it, its rim rounded and a little worn.
		if (d < 0.008f)
			gap = 0.8f;
		else if (d < 0.038f)
		{
			const float k = 1.0f - (d - 0.008f) / 0.03f;
			t.sx -= nx * 0.9f * k;
			t.sy -= ny * 0.9f * k;
			worn = std::max(worn, 0.62f * k);
		}
		line = std::max(line, 1.0f - ramp(0.008f, 0.05f, d));
		// Something raised on it: a cover, a cover with slats, or bars against slipping.
		const uint32_t what = (id >> 16) % 7u;
		const float in = d - 0.085f;
		if (std::min(w, h) > 0.34f && what < 4u && in > 0.0f)
		{
			if (in < 0.03f)
			{
				const float k = 1.0f - in / 0.03f;
				t.sx -= nx * 0.8f * k;
				t.sy -= ny * 0.8f * k;
				worn = std::max(worn, 0.5f * k);
			}
			if (what == 1u && in > 0.045f)
			{
				const float s = (w > h ? f.x : f.y) / 0.062f, z = s - std::floor(s);
				const float k = z < 0.45f ? 1.0f : 0.0f;
				gap = std::max(gap, k * 0.9f);
				(w > h ? t.sx : t.sy) += z > 0.45f && z < 0.62f ? 0.8f : z > 0.86f ? -0.8f : 0.0f;
			}
			if (what == 2u && in > 0.03f && std::fabs(n.z) > 0.8f)
			{
				const float s = (f.x + f.y) / 0.07f, z = s - std::floor(s) - 0.5f, o = (f.x - f.y) / 0.07f, y = o - std::floor(o) - 0.5f;
				if (std::fabs(z) < 0.14f && std::fabs(y) < 0.36f)
					t.sx += z * 5.0f, t.sy += z * 5.0f;
			}
		}
		else if (in < 0.0f && std::min(w, h) > 0.2f)
		{
			// Bolts along the rim.
			auto bolt = [&](float along, float length) {
				const int count = std::max(static_cast<int>(length / 0.21f), 1);
				const float step = length / static_cast<float>(count), k = std::clamp(std::round(along / step), 0.0f, static_cast<float>(count));
				return along - k * step;
			};
			const float bx = near < 2 ? d - 0.07f : bolt(f.x - q.x0 - 0.07f, w - 0.14f), by = near < 2 ? bolt(f.y - q.y0 - 0.07f, h - 0.14f) : d - 0.07f;
			const float l = std::sqrt(bx * bx + by * by);
			if (l < 0.02f)
			{
				t.sx -= (near == 1 ? -bx : bx) / 0.02f * 0.9f;
				t.sy -= (near == 3 ? -by : by) / 0.02f * 0.9f;
				worn = std::max(worn, 0.55f);
			}
			else if (l < 0.03f)
				corner = std::max(corner, 0.7f);
		}
		break;
	}

	const float dark[3] = { 0.095f, 0.093f, 0.09f }, dust[3] = { 0.40f, 0.37f, 0.31f }, steel[3] = { 0.80f, 0.785f, 0.75f }, primer[3] = { 0.50f, 0.42f, 0.33f };
	if (paint)
	{
		// Paint thinner on the edges, gone where they are knocked.
		for (float &x : c)
			x *= 1.0f + 0.3f * worn;
		const float chips = worn * 0.85f + fine * 0.62f + mid * 0.5f - (p.tint.kind == Sheet ? 1.52f : 1.36f);
		toward(primer, 0.5f * ramp(-0.05f, 0.0f, chips));
		const float bare = ramp(0.0f, 0.05f, chips);
		toward(steel, bare);
		t.metal += (0.35f - t.metal) * bare; // (all metal would be as dark as what it mirrors)
		t.rough += (0.36f - t.rough) * bare;
		// Rain has run down the sides.
		if (std::fabs(n.z) < 0.55f)
		{
			const float run = noise3({ f.x * 15.0f, f.y * 1.3f, static_cast<float>(p.chart) * 3.7f });
			toward(dark, 0.3f * ramp(0.6f, 0.95f, run));
		}
	}
	else if (masonry)
	{
		for (float &x : c)
			x *= (1.0f + 0.26f * worn) * (1.0f - 0.42f * line);
		if (p.tint.kind == Earth || p.tint.kind == Boards || p.tint.kind == Tiles || p.tint.kind == Scrap)
			toward(dark, 0.22f * ramp(0.55f, 0.85f, broad * 0.6f + mid * 0.4f));
		else if (std::fabs(n.z) < 0.6f && p.tint.kind != Wood) // rain has run down it
		{
			const float run = noise3({ f.x * 11.0f, f.y * 0.9f, static_cast<float>(p.chart) * 3.7f }), wide = noise3({ f.x * 2.6f, f.y * 0.5f, static_cast<float>(p.chart) * 1.9f });
			toward(dark, 0.42f * ramp(0.52f, 0.95f, run) + 0.2f * ramp(0.45f, 0.9f, wide));
		}
		else if (p.tint.kind != Wood) // oil, tyres, water
			toward(dark, 0.34f * ramp(0.52f, 0.8f, noise3(at * 0.75f + V3{ 11.0f, 4.0f, 0.0f }) * 0.7f + mid * 0.3f));
	}
	else if (t.metal > 0.5f)
	{
		for (float &x : c)
			x *= 1.0f + 0.35f * worn;
		t.rough -= 0.1f * worn;
	}
	if (paint)
		for (float &x : c)
			x *= (1.0f + 0.24f * lit * (0.75f + 0.5f * mid)) * (1.0f - 0.38f * line);
	if (p.tint.rust > 0.0f)
	{
		const float run = std::fabs(n.z) < 0.55f ? noise3({ f.x * 13.0f, f.y * 1.1f, static_cast<float>(p.chart) * 5.1f }) : fine;
		const float eaten = ramp(1.0f, 1.32f, p.tint.rust * 0.62f + broad * 0.36f + mid * 0.42f + run * 0.22f + 0.24f * std::max({ line, gap, worn * 0.6f }));
		const float deep[3] = { 0.20f, 0.095f, 0.05f }, bright[3] = { 0.42f, 0.205f, 0.085f };
		for (int i = 0; i < 3; ++i)
			c[i] += (deep[i] + (bright[i] - deep[i]) * (0.6f * mid + 0.6f * fine) - c[i]) * 0.9f * eaten;
		t.metal *= 1.0f - eaten;
		t.rough += (0.93f - t.rough) * eaten;
	}
	toward(dark, 0.8f * gap);
	t.rough += 0.35f * gap;
	t.metal *= 1.0f - gap;
	const bool clean = p.tint.rough < 0.15f; // glass is wiped
	const float grime = std::clamp((1.0f - open) * 0.95f - 0.12f + corner * 0.22f + (mid - 0.5f) * 0.6f, 0.0f, 1.0f) * (clean ? 0.2f : 0.62f);
	toward(dark, grime);
	t.rough += (0.88f - t.rough) * grime * 0.7f;
	t.metal *= 1.0f - 0.7f * grime;
	// Dust: thrown up from the ground, settled on what lies level.
	float dusty = l.flies ? 0.0f : std::clamp(1.0f - at.z / 1.25f, 0.0f, 1.0f) * (0.35f + 0.75f * broad);
	if (n.z > 0.7f && !l.flies)
		dusty = std::max(dusty, 0.34f * ramp(0.35f, 0.8f, broad * 0.6f + mid * 0.4f));
	if (l.structure)
		dusty = p.tint.kind == Ground || p.tint.kind == Marking || p.tint.kind == Deck || p.tint.kind == Earth ? 0.16f * broad : 0.5f * std::clamp(1.0f - at.z / 0.6f, 0.0f, 1.0f) * (0.35f + 0.75f * broad);
	dusty *= clean ? 0.15f : p.tint.kind == TeamPaint ? 0.55f : 0.85f;
	toward(dust, dusty);
	t.rough += (0.93f - t.rough) * dusty;
	t.metal *= 1.0f - dusty;
	// Soot behind the exhausts.
	for (const Soot &s : l.soot)
	{
		const V3 pipe = at - s.at;
		toward(dark, 0.7f * std::clamp(1.0f - std::sqrt(dot(pipe, pipe)) / s.reach, 0.0f, 1.0f));
	}
	if (dress.hit)
	{
		// Scorched where it gave way and in patches elsewhere, and pocked by splinters.
		float burnt = ramp(0.53f, 0.68f, noise3(at * 0.8f + V3{ 5.0f, 1.0f, 7.0f }) * 0.55f + noise3(at * 2.3f) * 0.28f + fine * 0.17f);
		for (const Weak &w : l.weak)
		{
			const float dx = at.x - w.x * l.metre, dy = at.y - w.y * l.metre;
			burnt = std::max(burnt, ramp(0.35f, 0.95f, 1.25f - std::sqrt(dx * dx + dy * dy) / (w.reach * l.metre) + (mid - 0.5f) * 0.8f + (fine - 0.5f) * 0.4f));
		}
		const float black[3] = { 0.035f, 0.032f, 0.03f }, raw[3] = { 0.62f, 0.58f, 0.50f };
		const float cell = 0.42f, gx = std::floor(f.x / cell), gy = std::floor(f.y / cell);
		const uint32_t h = hash(static_cast<uint32_t>(static_cast<int>(gx)), static_cast<uint32_t>(static_cast<int>(gy)), static_cast<uint32_t>(p.chart) + 91u);
		if ((h & 7u) < 3u && small > 0.3f)
		{
			const float r0 = 0.022f + 0.04f * static_cast<float>((h >> 4) & 63u) / 63.0f, px = f.x - (gx + 0.25f + 0.5f * static_cast<float>((h >> 10) & 63u) / 63.0f) * cell, py = f.y - (gy + 0.25f + 0.5f * static_cast<float>((h >> 16) & 63u) / 63.0f) * cell;
			const float d = std::sqrt(px * px + py * py) * (0.8f + 0.5f * fine);
			if (d < r0 * 2.0f)
				toward(raw, 0.75f * (1.0f - ramp(r0 * 1.1f, r0 * 2.0f, d)));
			if (d < r0)
			{
				toward(black, 0.9f);
				t.sx += px / r0 * 0.8f;
				t.sy += py / r0 * 0.8f;
			}
		}
		toward(black, 0.86f * burnt);
		t.rough += (0.96f - t.rough) * burnt;
		t.metal *= 1.0f - burnt;
	}
	if (dress.snow)
	{
		const float level = p.tint.kind == Ground || p.tint.kind == Marking ? 0.62f : 1.0f;
		float lies = ramp(0.35f, 0.8f, n.z) * ramp(0.36f, 0.52f, broad * 0.45f + mid * 0.25f + fine * 0.1f + open * 0.26f - (1.0f - level) * 0.22f);
		lies = std::max(lies, 0.8f * ramp(0.2f, 0.5f, 1.0f - at.z / 0.35f + (mid - 0.5f)) * (n.z < 0.35f && at.z > 0.1f ? 1.0f : 0.0f)); // blown against the walls
		if (p.tint.kind == TeamPaint)
			lies *= 0.35f; // whose it is must be plain
		const float white[3] = { 0.80f, 0.83f, 0.88f };
		toward(white, 0.92f * lies);
		t.rough += (0.75f - t.rough) * lies;
		t.metal *= 1.0f - lies;
		t.sx *= 1.0f - 0.8f * lies;
		t.sy *= 1.0f - 0.8f * lies;
	}
	// Painted as if lit from above: the tops pale, the sides deep and deeper towards the foot. So its
	// shape is plain at night and in the shade, where the light itself tells little, as on all the
	// vehicles of the original game.
	const float steep = std::sqrt(std::max(1.0f - n.z * n.z, 0.0f));
	const float form = l.structure ? (n.z > 0.0f ? 1.05f - 0.17f * ramp(0.25f, 1.0f, steep) : 0.88f - 0.3f * -n.z) : n.z > 0.0f ? 1.08f - 0.46f * ramp(0.25f, 1.0f, steep) : 0.62f - 0.2f * -n.z;
	const float shade = (0.30f + 0.70f * std::pow(open, 0.95f)) * (p.tint.rough < 0.15f ? 1.0f : form + (1.0f - form) * 0.55f * std::max(lit, paint ? (p.tint.kind == TeamPaint ? 0.6f : 0.0f) : 1.0f));
	// GeneralsX @bugfix Jarrod Strachan 23/12/2026 Lift each skin to the brightness of the model it stands in for.
	// The palest places level off below white, all three colours alike, so they keep their hue.
	const float most = std::max({ c[0], c[1], c[2], 1e-4f }) * shade * l.bright, knee = 0.72f;
	const float held = most <= knee ? most : knee + (1.0f - knee) * (1.0f - std::exp((knee - most) / (1.0f - knee)));
	for (int i = 0; i < 3; ++i)
		t.c[i] = std::clamp(c[i] * shade * l.bright * held / most, 0.0f, 1.0f);
	return t;
}

// Fills what no face covers from its surroundings, makes the smaller levels (steeper surfaces
// than can be shown any more come out rougher), and packs it all.
// (both as large, uncompressed; no larger than kept)
void finish(std::vector<Texel> &px, std::vector<uint8_t> &covered, uint32_t size, uint32_t kept, Picture &out)
{
	struct Level { uint32_t size; std::vector<Texel> px; std::vector<uint8_t> covered; };
	std::vector<Level> levels;
	levels.push_back({ size, std::move(px), std::move(covered) });
	while (levels.back().size > 1u)
	{
		const Level &a = levels.back();
		Level b;
		b.size = a.size / 2u;
		b.px.resize(static_cast<size_t>(b.size) * b.size);
		b.covered.assign(b.px.size(), 0u);
		for (uint32_t y = 0; y < b.size; ++y)
			for (uint32_t x = 0; x < b.size; ++x)
			{
				Texel s;
				s.rough = 0.0f;
				float n = 0.0f, steep = 0.0f;
				for (uint32_t k = 0; k < 4u; ++k)
				{
					const size_t i = static_cast<size_t>(y * 2u + (k >> 1)) * a.size + x * 2u + (k & 1u);
					if (!a.covered[i])
						continue;
					const Texel &t = a.px[i];
					for (int c = 0; c < 3; ++c)
						s.c[c] += t.c[c];
					s.sx += t.sx; s.sy += t.sy; s.metal += t.metal;
					s.rough += t.rough * t.rough;
					steep += t.sx * t.sx + t.sy * t.sy;
					n += 1.0f;
				}
				if (n == 0.0f)
					continue;
				for (float &c : s.c)
					c /= n;
				s.sx /= n; s.sy /= n; s.metal /= n;
				const float lost = std::max(steep / n - s.sx * s.sx - s.sy * s.sy, 0.0f);
				s.rough = std::min(std::sqrt(s.rough / n + std::min(lost * 0.35f, 0.25f)), 1.0f);
				const size_t i = static_cast<size_t>(y) * b.size + x;
				b.px[i] = s;
				b.covered[i] = 1u;
			}
		levels.push_back(std::move(b));
	}
	for (size_t l = levels.size() - 1u; l-- > 0u;)
	{
		Level &a = levels[l];
		const Level &b = levels[l + 1u];
		for (uint32_t y = 0; y < a.size; ++y)
			for (uint32_t x = 0; x < a.size; ++x)
			{
				const size_t i = static_cast<size_t>(y) * a.size + x;
				if (!a.covered[i])
					a.px[i] = b.px[static_cast<size_t>(y / 2u) * b.size + x / 2u];
			}
	}
	out.size = out.materialSize = kept;
	out.color.clear();
	out.material.clear();
	for (Level &l : levels)
	{
		if (l.size > kept)
		{
			l = {};
			continue;
		}
		std::vector<uint8_t> c(l.px.size() * 4u), m(l.px.size() * 4u);
		auto byte = [](float v) { return static_cast<uint8_t>(std::clamp(v * 255.0f + 0.5f, 0.0f, 255.0f)); };
		for (size_t i = 0; i < l.px.size(); ++i)
		{
			const Texel &t = l.px[i];
			c[i * 4u] = byte(t.c[2]);
			c[i * 4u + 1u] = byte(t.c[1]);
			c[i * 4u + 2u] = byte(t.c[0]);
			c[i * 4u + 3u] = 255u;
			m[i * 4u] = static_cast<uint8_t>(std::clamp(128.5f + t.sx * (127.0f / 1.2f), 1.0f, 255.0f));
			m[i * 4u + 1u] = static_cast<uint8_t>(std::clamp(128.5f + t.sy * (127.0f / 1.2f), 1.0f, 255.0f));
			m[i * 4u + 2u] = byte(std::max(t.rough, 0.05f));
			m[i * 4u + 3u] = byte(t.metal);
		}
		out.color.push_back(std::move(c));
		out.material.push_back(std::move(m));
		l = {}; // (the largest is half a gigabyte)
	}
}

// Whether an outline turns both ways.
bool isNotched(const std::vector<P2> &at)
{
	bool left = false, right = false;
	for (size_t i = 0; i < at.size(); ++i)
	{
		const P2 a = at[i], b = at[(i + 1u) % at.size()], c = at[(i + 2u) % at.size()];
		const float turn = (b.x - a.x) * (c.y - b.y) - (b.y - a.y) * (c.x - b.x);
		left = left || turn > 1e-5f;
		right = right || turn < -1e-5f;
	}
	return left && right;
}

// The nearest point well inside an outline of any shape, whose inside is on the left of its edges.
P2 keptIn(const std::vector<P2> &at, P2 f)
{
	bool in = false;
	float best = 1e18f;
	P2 rim = f, inward = {};
	for (size_t e = 0; e < at.size(); ++e)
	{
		const P2 a = at[e], b = at[(e + 1u) % at.size()];
		const float ex = b.x - a.x, ey = b.y - a.y, len = std::sqrt(ex * ex + ey * ey);
		if (len < 1e-6f)
			continue;
		if ((a.y > f.y) != (b.y > f.y) && f.x < a.x + ex * (f.y - a.y) / ey)
			in = !in;
		const float t = std::clamp(((f.x - a.x) * ex + (f.y - a.y) * ey) / (len * len), 0.0f, 1.0f), x = a.x + ex * t, y = a.y + ey * t;
		const float d = (f.x - x) * (f.x - x) + (f.y - y) * (f.y - y);
		if (d < best)
		{
			best = d;
			// (not quite at a corner, where the way in from one edge may leave by the next)
			const float k = std::clamp(t, std::min(0.008f / len, 0.5f), std::max(1.0f - 0.008f / len, 0.5f));
			rim = { a.x + ex * k, a.y + ey * k };
			inward = { -ey / len, ex / len };
		}
	}
	return in && best > 0.004f * 0.004f ? f : P2{ rim.x + inward.x * 0.004f, rim.y + inward.y * 0.004f };
}

void makeSkin(int design, const Dress &dress, Picture &out)
{
	const Layout &l = layout(design);
	const size_t side = l.pixels;
	// What stands in the light: all of it with the first of what it carries in turn, with the second...
	int variants = 1;
	for (const Poly &p : l.polys)
		variants = std::max(variants, p.variant);
	std::vector<Rays> rays(static_cast<size_t>(variants));
	for (int k = 0; k < variants; ++k)
	{
		std::vector<std::array<V3, 3>> &tri = rays[static_cast<size_t>(k)].tri;
		tri = l.tracks;
		for (const Poly &p : l.polys)
		{
			if (p.loose || (p.variant != 0 && p.variant != k + 1))
				continue;
			const std::vector<std::array<size_t, 3>> pieces = triangles(p.flat);
			for (const Stamp &s : p.places)
				for (const std::array<size_t, 3> &piece : pieces)
				{
					std::array<V3, 3> t = { p.at[piece[0]], p.at[piece[1]], p.at[piece[2]] };
					for (V3 &v : t)
						v = s.of(v);
					tri.push_back(t);
				}
		}
		rays[static_cast<size_t>(k)].build();
	}
	std::array<V3, 40> sky;
	for (size_t i = 0; i < sky.size(); ++i)
	{
		const float z = 1.0f - (2.0f * static_cast<float>(i) + 1.0f) / static_cast<float>(sky.size()), a = 2.399963f * static_cast<float>(i), s = std::sqrt(1.0f - z * z);
		sky[i] = { s * std::cos(a), s * std::sin(a), z };
	}
	std::vector<std::pair<size_t, size_t>> of(l.places.size(), { 0u, 0u }); // each chart's faces
	for (size_t i = 0; i < l.polys.size(); ++i)
	{
		auto &o = of[static_cast<size_t>(l.polys[i].chart)];
		if (o.second == 0u)
			o.first = i;
		o.second = i + 1u;
	}

	std::vector<Texel> px(side * side);
	std::vector<uint8_t> covered(px.size(), 0u);
	auto chart = [&](size_t c) {
		if (of[c].second == 0u)
			return;
		const Place &place = l.places[c];
		const P2 m = l.metres[c];
		const Poly *faces = &l.polys[of[c].first];
		const int count = static_cast<int>(of[c].second - of[c].first);
		const Rays &world = rays[static_cast<size_t>(std::max(faces->variant - 1, 0))];
		const V3 stands = faces->places.front().move; // (seen where it is first put)
		// Four corners need not lie in one plane, and are drawn as two triangles: asked from above both.
		float above = 0.012f;
		if (!faces->band)
			for (V3 v : faces->at)
				above = std::max(above, 0.012f + std::fabs(dot(v - faces->at[0], faces->normal)));
		std::vector<int> grid; // of a drape's faces, row by row: which there is, or nearly
		std::vector<float> rows; // where each begins
		if (faces->row >= 0)
		{
			grid.assign(static_cast<size_t>(faces->rows * faces->columns), 0);
			rows.assign(static_cast<size_t>(faces->rows) + 1u, m.y);
			std::vector<uint8_t> there(grid.size(), 0u);
			for (int i = 0; i < count; ++i)
			{
				const size_t q = static_cast<size_t>(faces[i].row * faces->columns + faces[i].column);
				grid[q] = i;
				there[q] = 1u;
				rows[static_cast<size_t>(faces[i].row)] = std::min(rows[static_cast<size_t>(faces[i].row)], faces[i].flat[0].y);
			}
			for (size_t q = 1; q < grid.size(); ++q)
				if (!there[q])
					grid[q] = grid[q - 1u];
			for (size_t q = rows.size() - 1u; q-- > 0u;)
				rows[q] = std::min(rows[q], rows[q + 1u]);
		}
		std::vector<P2> span; // of a band's faces, along it
		for (int i = 0; faces->band && grid.empty() && i < count; ++i)
		{
			P2 o = { 1e9f, -1e9f };
			for (P2 f : faces[i].flat)
				o = { std::min(o.x, f.x), std::max(o.y, f.x) };
			span.push_back(o);
		}
		// A point of the chart: which face, where in space, facing which way.
		auto find = [&](P2 f, V3 &at, V3 &n, V3 *along = nullptr) -> const Poly & {
			if (!grid.empty())
			{
				const float x = std::clamp(f.x / std::max(m.x, 1e-6f), 0.0f, 0.99999f) * static_cast<float>(faces->columns);
				int row = 0;
				while (row + 1 < faces->rows && f.y > rows[static_cast<size_t>(row) + 1u])
					++row;
				const Poly &p = faces[grid[static_cast<size_t>(row * faces->columns + static_cast<int>(x))]];
				const float s = x - std::floor(x), y0 = rows[static_cast<size_t>(row)], y1 = rows[static_cast<size_t>(row) + 1u], t = std::clamp((f.y - y0) / std::max(y1 - y0, 1e-6f), 0.0f, 1.0f);
				auto blend = [&](const Ring &r) { return (r[0] * (1.0f - s) + r[1] * s) * (1.0f - t) + (r[3] * (1.0f - s) + r[2] * s) * t; };
				at = blend(p.at);
				n = unit(blend(p.smooth));
				if (along != nullptr)
				{
					along[0] = unit((p.at[1] - p.at[0]) * (1.0f - t) + (p.at[2] - p.at[3]) * t);
					along[1] = unit((p.at[3] - p.at[0]) * (1.0f - s) + (p.at[2] - p.at[1]) * s);
				}
				return p;
			}
			if (!faces->band)
			{
				at = faces->at[0] + faces->u * (f.x - faces->flat[0].x) + faces->v * (f.y - faces->flat[0].y);
				n = faces->normal;
				return *faces;
			}
			int i = 0;
			while (i + 1 < count && f.x > span[static_cast<size_t>(i)].y)
				++i;
			const Poly &p = faces[i];
			const P2 over = span[static_cast<size_t>(i)];
			const float s = std::clamp((f.x - over.x) / std::max(over.y - over.x, 1e-6f), 0.0f, 1.0f), t = std::clamp(f.y / std::max(m.y, 1e-6f), 0.0f, 1.0f);
			const bool tip0 = p.at.size() == 3u && p.flat[1].y > 0.0f; // all sides meet at its start
			const size_t q[4] = { 0u, tip0 ? 0u : 1u, tip0 ? 1u : 2u, p.at.size() == 4u ? 3u : 2u };
			auto blend = [&](const Ring &r) { return (r[q[0]] * (1.0f - s) + r[q[1]] * s) * (1.0f - t) + (r[q[3]] * (1.0f - s) + r[q[2]] * s) * t; };
			at = blend(p.at);
			n = unit(blend(p.smooth));
			return p;
		};
		// Kept off the rim, and inside a face that is no rectangle: beyond may be inside something.
		const bool notched = !faces->band && isNotched(faces->flat);
		auto inside = [&](P2 f) {
			f = { std::clamp(f.x, std::min(0.01f, m.x * 0.5f), std::max(m.x - 0.01f, m.x * 0.5f)), std::clamp(f.y, std::min(0.01f, m.y * 0.5f), std::max(m.y - 0.01f, m.y * 0.5f)) };
			if (faces->band)
				return f;
			if (notched)
				return keptIn(faces->flat, f);
			for (int pass = 0; pass < 2; ++pass)
				for (size_t e = 0; e < faces->flat.size(); ++e)
				{
					const P2 a = faces->flat[e], b = faces->flat[(e + 1u) % faces->flat.size()];
					const float ex = b.x - a.x, ey = b.y - a.y, len = std::sqrt(ex * ex + ey * ey);
					if (len < 1e-6f)
						continue;
					const float out = ((f.x - a.x) * ey - (f.y - a.y) * ex) / len;
					if (out > -0.004f)
						f = { f.x - ey / len * (out + 0.004f), f.y + ex / len * (out + 0.004f) };
				}
			return f;
		};

		// The shade, at every fourth point.
		const int sw = std::max(place.w / 4, 1) + 1, sh = std::max(place.h / 4, 1) + 1;
		std::vector<float> open(static_cast<size_t>(sw) * sh);
		for (int y = 0; y < sh && !s_leave; ++y)
			for (int x = 0; x < sw; ++x)
			{
				V3 at, n;
				find(inside({ m.x * static_cast<float>(x) / static_cast<float>(sw - 1), m.y * static_cast<float>(y) / static_cast<float>(sh - 1) }), at, n);
				float seen = 0.0f, all = 0.0f;
				for (V3 d : sky)
				{
					const float w = dot(d, n);
					if (w < 0.05f)
						continue;
					const V3 o = at + stands + n * above;
					float far = 1.7f, back = 1.0f;
					if (!l.flies && d.z < 0.0f && o.z / -d.z < far) // the ground
					{
						far = std::max(o.z / -d.z, 0.0f);
						back = 0.4f + 0.6f * far / 1.7f;
					}
					const float hit = world.cast(o, d, far);
					all += w;
					seen += w * (hit < far ? hit / 1.7f : back);
				}
				open[static_cast<size_t>(y) * sw + x] = all > 0.0f ? seen / all : 1.0f;
			}

		std::vector<Panel> panels;
		if ((!faces->band || faces->soft) && (faces->tint.kind == Painted || faces->tint.kind == Sheet || faces->tint.kind == Ground || faces->tint.kind == Deck) && m.x > 0.36f && m.y > 0.3f)
			cut({ 0.0f, 0.0f, m.x, m.y, hash(static_cast<uint32_t>(c), 3u, 11u) }, faces->plates, panels);
		for (int y = -kMargin; y < place.h + kMargin && !s_leave; ++y)
			for (int x = -kMargin; x < place.w + kMargin; ++x)
			{
				const float a = std::clamp(static_cast<float>(x) / static_cast<float>(place.w - 1), 0.0f, 1.0f), b = std::clamp(static_cast<float>(y) / static_cast<float>(place.h - 1), 0.0f, 1.0f);
				const P2 f = { a * m.x, b * m.y };
				V3 at, n, along[2] = { faces->u, faces->v };
				const Poly &p = find(f, at, n, along);
				const float gx = a * static_cast<float>(sw - 1), gy = b * static_cast<float>(sh - 1);
				const int ix = std::min(static_cast<int>(gx), std::max(sw - 2, 0)), iy = std::min(static_cast<int>(gy), std::max(sh - 2, 0));
				auto o = [&](int i, int j) { return open[static_cast<size_t>(std::min(iy + j, sh - 1)) * sw + static_cast<size_t>(std::min(ix + i, sw - 1))]; };
				const float tx = gx - static_cast<float>(ix), ty = gy - static_cast<float>(iy);
				const float seen = (o(0, 0) * (1.0f - tx) + o(1, 0) * tx) * (1.0f - ty) + (o(0, 1) * (1.0f - tx) + o(1, 1) * tx) * ty;
				const size_t i = static_cast<size_t>(place.y + y) * side + static_cast<size_t>(place.x + x);
				px[i] = paintPoint(l, dress, p, f, at + stands, n, along, seen, std::min(m.x, m.y), panels);
				covered[i] = 1u;
			}
	};
	// (the largest first, or the last one left would keep all waiting)
	std::vector<size_t> order(l.places.size());
	std::iota(order.begin(), order.end(), size_t(0));
	std::stable_sort(order.begin(), order.end(), [&](size_t a, size_t b) { return l.places[a].w * l.places[a].h > l.places[b].w * l.places[b].h; });
	std::atomic<size_t> next{ 0u };
	auto work = [&] {
		for (size_t c = next++; c < order.size() && !s_leave; c = next++)
			chart(order[c]);
	};
	together(s_threads, work);
	finish(px, covered, l.pixels, l.kept, out);
}

// Links along x: a pad on each, worn bright, the gap between, two rows of holes for the teeth;
// the lower half of the picture is the inside, with the horns that run between the wheels.
void makeTrack(Picture &out)
{
	const int e = static_cast<int>(kTrackPixels), link = e / static_cast<int>(kTrackLinks);
	std::vector<float> height(static_cast<size_t>(e) * e);
	std::vector<Texel> px(height.size());
	for (int y = 0; y < e; ++y)
		for (int x = 0; x < e; ++x)
		{
			const int u = x % link, v = y % (e / 2), edge = std::min(u, link - 1 - u);
			const bool inside = y >= e / 2;
			float h = edge < 4 ? 0.0f : edge < 8 ? 0.45f * static_cast<float>(edge - 3) / 4.0f : 0.5f, shine = edge < 4 ? 0.0f : 0.35f;
			if (!inside && v > 22 && v < e / 2 - 22 && std::abs(v - e / 4) > 8 && edge > 9)
			{
				h = std::min(0.5f + 0.17f * static_cast<float>(edge - 9), 1.0f);
				shine = 0.9f;
			}
			if (std::abs(v - 12) < 7 || std::abs(v - (e / 2 - 13)) < 7)
				h = edge < 18 ? 0.05f : 0.75f, shine = edge < 18 ? 0.0f : 0.8f;
			if (inside && std::abs(v - e / 4) < 16 && edge > 17)
				h = 1.0f, shine = 1.0f;
			const float mid = static_cast<float>(noise(x, y, 32, 2u)) / 255.0f, fine = static_cast<float>(noise(x, y, 8, 3u)) / 255.0f, broad = static_cast<float>(noise(x, y, 128, 1u)) / 255.0f;
			const float mud = std::clamp((broad * 0.6f + mid * 0.6f + (1.0f - h) * 0.5f - 0.72f) * 2.2f, 0.0f, 0.85f);
			const float iron[3] = { 0.30f, 0.285f, 0.27f }, bright[3] = { 0.66f, 0.65f, 0.63f }, earth[3] = { 0.40f, 0.325f, 0.225f };
			Texel &t = px[static_cast<size_t>(y) * e + x];
			for (int k = 0; k < 3; ++k)
			{
				const float metal = (iron[k] + (bright[k] - iron[k]) * shine * (0.5f + 0.5f * mid)) * (0.25f + 0.75f * std::min(h * 1.8f, 1.0f)) * (0.88f + 0.24f * fine);
				t.c[k] = metal + (earth[k] * (0.8f + 0.4f * fine) - metal) * mud;
			}
			t.metal = (0.55f + 0.4f * shine) * (1.0f - mud);
			t.rough = 0.62f - 0.28f * shine + (0.95f - 0.62f + 0.28f * shine) * mud + 0.1f * (fine - 0.5f);
			height[static_cast<size_t>(y) * e + x] = h + 0.12f * fine + 0.1f * mud;
		}
	auto at = [&](int x, int y) { return height[static_cast<size_t>((y + e) % e) * e + static_cast<size_t>((x + e) % e)]; };
	for (int y = 0; y < e; ++y)
		for (int x = 0; x < e; ++x)
		{
			Texel &t = px[static_cast<size_t>(y) * e + x];
			t.sx = std::clamp((at(x + 1, y) - at(x - 1, y) + at(x + 2, y) - at(x - 2, y)) * 1.6f, -1.1f, 1.1f);
			t.sy = std::clamp((at(x, y + 1) - at(x, y - 1) + at(x, y + 2) - at(x, y - 2)) * 1.6f, -1.1f, 1.1f);
		}
	std::vector<uint8_t> covered(px.size(), 1u);
	finish(px, covered, kTrackPixels, kTrackPixels, out);
}

// Upper half: wire netting, of eight meshes. Below: a grating, then coils of barbed wire. Each
// goes on for ever along u; what is not wire lets see through.
void makeLattice(Picture &out)
{
	const int e = static_cast<int>(kLatticePixels);
	std::vector<Texel> px(static_cast<size_t>(e) * e);
	auto wrap = [](float v) { return v - std::floor(v); };
	// How far inside the wire a point is, and how much that faces up there. meshes: to the picture's width.
	auto wire = [&](float u, float v, float meshes, float &high) {
		float in = 0.0f;
		if (v < 0.5f) // chain link
		{
			const float a = wrap((u + v) * meshes) - 0.5f, b = wrap((u - v) * meshes) - 0.5f, wide = 0.115f;
			in = 1.0f - std::min(std::fabs(a), std::fabs(b)) / wide;
			high = std::fabs(a) < std::fabs(b) ? a / wide : -b / wide;
			if (v < 0.012f || v > 0.488f)
				in = std::max(in, 0.6f);
		}
		else if (v < 0.75f) // a grating
		{
			const float a = std::fabs(wrap(u * meshes * 2.0f) - 0.5f), b = std::fabs(wrap((v - 0.5f) * meshes * 2.0f) - 0.5f);
			in = std::max(a, b) - 0.29f > 0.0f || v < 0.515f || v > 0.735f ? 0.7f : 0.0f;
			high = 0.5f;
		}
		else // a coil of barbed wire
		{
			const float q = (v - 0.875f) / 0.115f; // -1..1 across the coil
			for (float turn : { 0.0f, 0.5f })
			{
				const float s = wrap(u * 7.0f + turn), a = (s - 0.5f) * 2.0f / 1.15f, r = std::sqrt(a * a + q * q);
				in = std::max(in, 1.0f - std::fabs(r - 0.86f) / 0.075f);
				const float angle = std::atan2(q, a) * 2.5465f, barb = std::fabs(wrap(angle) - 0.5f);
				if (barb < 0.09f && std::fabs(r - 0.86f) < 0.17f)
					in = std::max(in, 0.5f);
			}
			high = -q;
		}
		return in;
	};
	const float meshes = 16.0f;
	for (int y = 0; y < e; ++y)
		for (int x = 0; x < e; ++x)
		{
			float high = 0.0f;
			wire((static_cast<float>(x) + 0.5f) / static_cast<float>(e), (static_cast<float>(y) + 0.5f) / static_cast<float>(e), meshes, high);
			Texel &t = px[static_cast<size_t>(y) * e + x];
			const float tone = (0.40f + 0.16f * std::clamp(high, -1.0f, 1.0f)) * (0.8f + 0.4f * static_cast<float>(noise(x % 512, y % 512, 32, 4u)) / 255.0f);
			t.c[0] = tone; t.c[1] = tone; t.c[2] = tone * 1.02f;
			t.rough = 0.45f;
			t.metal = 0.5f;
		}
	std::vector<uint8_t> covered(px.size(), 1u);
	finish(px, covered, kLatticePixels, kLatticePixels, out);
	// Seen from afar its meshes would run together to a wall, or fade to nothing: the smaller levels
	// have fewer and larger ones, never less than eleven points along.
	for (size_t l = 0; l < out.color.size(); ++l)
	{
		const int n = std::max(e >> l, 1);
		const float fewer = std::clamp(static_cast<float>(n) / 11.0f, 1.0f, meshes);
		for (int y = 0; y < n; ++y)
			for (int x = 0; x < n; ++x)
			{
				int solid = 0;
				for (int k = 0; k < 16; ++k)
				{
					float high = 0.0f;
					solid += wire((static_cast<float>(x) + (static_cast<float>(k % 4) + 0.5f) * 0.25f) / static_cast<float>(n), (static_cast<float>(y) + (static_cast<float>(k / 4) + 0.5f) * 0.25f) / static_cast<float>(n), fewer, high) > 0.0f ? 1 : 0;
				}
				out.color[l][(static_cast<size_t>(y) * n + x) * 4u + 3u] = static_cast<uint8_t>(solid * 255 / 16);
			}
	}
}

// The sheets of FamLeaves side by side, four to a row. In the smaller ones as much is leaf as in the first.
void makeLeaves(Picture &out)
{
	const uint32_t e = kLeavesPixels, tile = FamLeaves::kSheetPixels;
	std::vector<uint8_t> all(static_cast<size_t>(e) * e * 4u, 0u), sheet;
	for (uint32_t s = 0; s < FamLeaves::kSheets; ++s)
	{
		FamLeaves::makeSheet(static_cast<FamLeaves::Sheet>(s), sheet);
		for (uint32_t y = 0; y < tile; ++y)
			std::copy_n(&sheet[static_cast<size_t>(y) * tile * 4u], tile * 4u, &all[(static_cast<size_t>(s / 4u * tile + y) * e + s % 4u * tile) * 4u]);
	}
	out = Picture();
	out.size = e;
	out.materialSize = 4u;
	for (uint32_t n = 4u; n >= 1u; n /= 2u) // dull all over
	{
		std::vector<uint8_t> m;
		for (uint32_t i = 0; i < n * n; ++i)
			m.insert(m.end(), { 128u, 128u, 205u, 0u });
		out.material.push_back(std::move(m));
	}
	std::vector<float> full;
	for (uint32_t s = 0; s < FamLeaves::kSheets; ++s)
		full.push_back(FamLeaves::coverage(&all[(static_cast<size_t>(s / 4u * tile) * e + s % 4u * tile) * 4u], e * 4u, tile, tile, 96u));
	out.color.push_back(all);
	for (uint32_t n = e / 2u, part = tile / 2u; n >= 1u; n /= 2u, part /= 2u)
	{
		std::vector<uint8_t> next(static_cast<size_t>(n) * n * 4u);
		for (uint32_t y = 0; y < n; ++y)
			for (uint32_t x = 0; x < n; ++x)
				for (uint32_t k = 0; k < 4u; ++k)
				{
					const size_t i = (static_cast<size_t>(y) * 4u * n + x * 2u) * 4u + k, row = static_cast<size_t>(n) * 8u;
					next[(static_cast<size_t>(y) * n + x) * 4u + k] = static_cast<uint8_t>((all[i] + all[i + 4u] + all[i + row] + all[i + row + 4u] + 2) / 4);
				}
		all = next;
		for (uint32_t s = 0; part >= 4u && s < FamLeaves::kSheets; ++s)
			FamLeaves::matchCoverage(&next[(static_cast<size_t>(s / 4u * part) * n + s % 4u * part) * 4u], n * 4u, part, part, 96u, full[s]);
		out.color.push_back(std::move(next));
	}
}

// Stone, or snow that the wind has packed: it goes on for ever both ways, and is nearly colourless.
void makeRock(Picture &out)
{
	const int e = static_cast<int>(kRockPixels);
	std::vector<float> high(static_cast<size_t>(e) * e);
	const auto fold = [](int v) { return 1.0f - std::fabs(static_cast<float>(v) - 128.0f) / 128.0f; }; // creases
	for (int y = 0; y < e; ++y)
		for (int x = 0; x < e; ++x)
			high[static_cast<size_t>(y) * e + x] = fold(noise(x, y, 128, 31u)) * 0.36f + fold(noise(x, y, 64, 32u)) * 0.27f + fold(noise(x, y, 32, 33u)) * 0.17f
				+ static_cast<float>(noise(x, y, 16, 34u)) / 255.0f * 0.11f + static_cast<float>(noise(x, y, 4, 35u)) / 255.0f * 0.06f;
	auto at = [&](int x, int y) { return high[static_cast<size_t>((y + e) % e) * e + (x + e) % e]; };
	std::vector<Texel> px(high.size());
	for (int y = 0; y < e; ++y)
		for (int x = 0; x < e; ++x)
		{
			Texel &t = px[static_cast<size_t>(y) * e + x];
			const float tone = std::clamp(0.62f + 0.40f * at(x, y) + 0.05f * static_cast<float>(noise(x, y, 8, 36u)) / 255.0f, 0.0f, 1.0f);
			t.c[0] = tone; t.c[1] = tone * 0.995f; t.c[2] = tone * 0.985f;
			t.sx = std::clamp((at(x + 1, y) - at(x - 1, y) + at(x + 3, y) - at(x - 3, y)) * 3.4f, -0.9f, 0.9f);
			t.sy = std::clamp((at(x, y + 1) - at(x, y - 1) + at(x, y + 3) - at(x, y - 3)) * 3.4f, -0.9f, 0.9f);
			t.rough = 0.88f;
			t.metal = 0.0f;
		}
	std::vector<uint8_t> covered(px.size(), 1u);
	finish(px, covered, kRockPixels, kRockPixels, out);
}

// The tracks' shade and mud; and where it was hit or burnt, soot and rust on all of it. (The rest
// has its shade and dirt in the skin.)
void weather(std::vector<Part> &parts, Wear wear)
{
	V3 lo = { 1e9f, 1e9f, 1e9f }, hi = { -1e9f, -1e9f, -1e9f };
	auto pos = [](const Vertex &v) { return V3{ v.position[0], v.position[1], v.position[2] }; };
	for (const Part &p : parts)
		for (const Vertex &v : p.vertices)
		{
			const V3 q = pos(v);
			lo = { std::min(lo.x, q.x), std::min(lo.y, q.y), std::min(lo.z, q.z) };
			hi = { std::max(hi.x, q.x), std::max(hi.y, q.y), std::max(hi.z, q.z) };
		}
	const V3 whole = hi - lo;
	const float cell = std::max(whole.x, whole.y) / 66.0f + 1e-4f;
	const int nx = static_cast<int>(whole.x / cell) + 4, ny = static_cast<int>(whole.y / cell) + 4, nz = static_cast<int>(whole.z / cell) + 4;
	bool any = false;
	for (const Part &p : parts)
		any = any || p.surface == Track;
	std::vector<uint8_t> solid(any ? static_cast<size_t>(nx) * ny * nz : 0u, 0u);
	auto at = [&](V3 p, int &i, int &j, int &k) {
		i = static_cast<int>(std::floor((p.x - lo.x) / cell)) + 1;
		j = static_cast<int>(std::floor((p.y - lo.y) / cell)) + 1;
		k = static_cast<int>(std::floor((p.z - lo.z) / cell)) + 1;
		return i >= 0 && j >= 0 && k >= 0 && i < nx && j < ny && k < nz;
	};
	for (const Part &p : parts)
		for (size_t t = 0; any && t + 2 < p.index.size(); t += 3)
		{
			const V3 a = pos(p.vertices[p.index[t]]), b = pos(p.vertices[p.index[t + 1]]), c = pos(p.vertices[p.index[t + 2]]);
			const V3 u = b - a, v = c - a;
			const int n = std::clamp(static_cast<int>(std::sqrt(std::max({ dot(u, u), dot(v, v), dot(u - v, u - v) })) / cell * 1.5f) + 1, 1, 60);
			for (int i = 0; i <= n; ++i)
				for (int j = 0; i + j <= n; ++j)
				{
					int x, y, z;
					if (at(a + u * (static_cast<float>(i) / static_cast<float>(n)) + v * (static_cast<float>(j) / static_cast<float>(n)), x, y, z))
						solid[(static_cast<size_t>(z) * ny + y) * nx + x] = 1u;
				}
		}
	// Where a damaged one was hit: place, and how far the soot reaches.
	const float longest = std::max(whole.x, whole.y);
	auto within = [&](float x, float y, float z) { return V3{ lo.x + whole.x * x, lo.y + whole.y * y, lo.z + whole.z * z }; };
	const Soot hits[4] = { { within(0.68f, 0.78f, 0.5f), longest * 0.17f }, { within(0.1f, 0.35f, 0.5f), longest * 0.2f }, { within(0.45f, 0.1f, 0.75f), longest * 0.16f }, { within(0.32f, 0.8f, 0.9f), longest * 0.14f } };
	auto shadeOne = [&](const Part &p, Vertex &v) {
		const V3 q = pos(v), n = { v.normal[0], v.normal[1], v.normal[2] };
		float shade = 1.0f, dirt = 0.0f;
		if (p.surface == Track)
		{
			float open = 0.0f, all = 0.0f;
			for (int r = 0; r < 26; ++r)
			{
				const float z = 1.0f - (2.0f * static_cast<float>(r) + 1.0f) / 26.0f, a = 2.399963f * static_cast<float>(r), s = std::sqrt(1.0f - z * z);
				const V3 d = { s * std::cos(a), s * std::sin(a), z };
				const float w = dot(d, n);
				if (w <= 0.1f)
					continue;
				all += w;
				float seen = 1.0f;
				for (int step = 2; step < 11; ++step)
				{
					const V3 e = q + n * (cell * 1.1f) + d * (cell * static_cast<float>(step));
					int i, j, k;
					if (e.z < lo.z) { seen = 0.35f; break; }
					if (at(e, i, j, k) && solid[(static_cast<size_t>(k) * ny + j) * nx + i])
					{
						seen = static_cast<float>(step) / 14.0f;
						break;
					}
				}
				open += w * seen;
			}
			shade = 0.3f + 0.7f * (all > 0.0f ? std::pow(open / all, 0.8f) : 1.0f);
			dirt = std::clamp(1.0f - (q.z - lo.z) / 6.0f, 0.0f, 1.0f) * 0.55f;
		}
		float soot = 0.0f;
		for (const Soot &hit : hits)
		{
			const V3 d = q - hit.at;
			soot = std::max(soot, 0.85f * std::clamp(1.4f - 1.4f * std::sqrt(dot(d, d)) / hit.reach, 0.0f, 1.0f));
		}
		const float rusty = 0.5f * std::max(std::sin(q.x * 1.3f + q.z * 2.1f) * std::sin(q.y * 1.7f - q.x * 0.6f), 0.0f);
		const float brown[3] = { 0.42f, 0.34f, 0.235f }, rust[3] = { 0.30f, 0.17f, 0.10f };
		for (int c = 0; c < 3; ++c)
		{
			float x = static_cast<float>(v.color[c]) / 255.0f;
			x += (brown[c] - x) * dirt * 0.8f;
			if (wear == Damaged)
				x *= 1.0f - soot;
			if (wear == Burnt)
				x = 0.17f + x * 0.20f + (rust[c] - 0.04f) * 1.4f * rusty;
			v.color[c] = static_cast<uint8_t>(std::clamp(x * shade * 255.0f, 0.0f, 255.0f));
		}
	};
	// Every vertex by itself, on a few threads: a match is running meanwhile.
	auto some = [&](size_t first, size_t step) {
		size_t n = 0;
		for (Part &p : parts)
			for (Vertex &v : p.vertices)
				if ((n++ / 64u) % step == first && (p.surface == Track || wear != Whole))
					shadeOne(p, v);
	};
	const size_t threads = std::clamp<size_t>(std::thread::hardware_concurrency() / 2u, 1u, 6u);
	std::vector<std::thread> crew;
	for (size_t t = 1; t < threads; ++t)
		crew.emplace_back(some, t, threads);
	some(0u, threads);
	for (std::thread &t : crew)
		t.join();
}

// One 4 x 4 block of a picture as BC7, mode 6: two colours (with alpha) and sixteen steps between.
void block7(const uint8_t px[16][4], uint8_t out[16])
{
	float mean[4] = {}, lo = 0.0f, hi = 0.0f;
	for (int i = 0; i < 16; ++i)
		for (int k = 0; k < 4; ++k)
			mean[k] += static_cast<float>(px[i][k]) / 16.0f;
	float cov[4][4] = {};
	for (int i = 0; i < 16; ++i)
		for (int a = 0; a < 4; ++a)
			for (int b = 0; b < 4; ++b)
				cov[a][b] += (static_cast<float>(px[i][a]) - mean[a]) * (static_cast<float>(px[i][b]) - mean[b]);
	float way[4] = { 0.5f, 0.51f, 0.49f, 0.5f };
	for (int i = 0; i < 5; ++i)
	{
		float a[4] = {}, l = 0.0f;
		for (int k = 0; k < 4; ++k)
		{
			for (int m = 0; m < 4; ++m)
				a[k] += cov[k][m] * way[m];
			l += a[k] * a[k];
		}
		if (l < 1e-6f)
			break;
		for (int k = 0; k < 4; ++k)
			way[k] = a[k] / std::sqrt(l);
	}
	float along[16];
	for (int i = 0; i < 16; ++i)
	{
		along[i] = 0.0f;
		for (int k = 0; k < 4; ++k)
			along[i] += (static_cast<float>(px[i][k]) - mean[k]) * way[k];
		lo = std::min(lo, along[i]);
		hi = std::max(hi, along[i]);
	}
	// Ends of seven bits and a lowest one that is always set, as opaque alpha needs it.
	int end[2][4];
	for (int k = 0; k < 4; ++k)
	{
		end[0][k] = std::clamp(static_cast<int>(std::lround((mean[k] + lo * way[k] - 1.0f) * 0.5f)), 0, 127);
		end[1][k] = std::clamp(static_cast<int>(std::lround((mean[k] + hi * way[k] - 1.0f) * 0.5f)), 0, 127);
	}
	static const int weight[16] = { 0, 4, 9, 13, 17, 21, 26, 30, 34, 38, 43, 47, 51, 55, 60, 64 };
	int step[16];
	for (int i = 0; i < 16; ++i)
	{
		const int guess = hi > lo ? static_cast<int>((along[i] - lo) / (hi - lo) * 15.0f + 0.5f) : 0;
		int best = 1 << 30;
		for (int s = std::max(guess - 1, 0); s <= std::min(guess + 1, 15); ++s)
		{
			int off = 0;
			for (int k = 0; k < 4; ++k)
			{
				const int c = ((64 - weight[s]) * (end[0][k] * 2 + 1) + weight[s] * (end[1][k] * 2 + 1) + 32) >> 6, d = c - px[i][k];
				off += d * d;
			}
			if (off < best)
			{
				best = off;
				step[i] = s;
			}
		}
	}
	if (step[0] > 7) // the first step has one bit less
	{
		for (int &s : step)
			s = 15 - s;
		for (int k = 0; k < 4; ++k)
			std::swap(end[0][k], end[1][k]);
	}
	std::memset(out, 0, 16);
	int bit = 0;
	auto put = [&](int value, int bits) {
		for (int i = 0; i < bits; ++i, ++bit)
			out[bit >> 3] |= static_cast<uint8_t>(((value >> i) & 1) << (bit & 7));
	};
	put(64, 7);
	for (int k = 0; k < 4; ++k)
	{
		put(end[0][k], 7);
		put(end[1][k], 7);
	}
	put(1, 1); put(1, 1);
	for (int i = 0; i < 16; ++i)
		put(step[i], i == 0 ? 3 : 4);
}

}

void compress(uint32_t width, uint32_t height, bool bgra, std::vector<std::vector<uint8_t>> &levels)
{
	const size_t red = bgra ? 2u : 0u;
	for (size_t l = 0; l < levels.size(); ++l)
	{
		const uint32_t w = std::max(width >> l, 1u), h = std::max(height >> l, 1u), n = (w + 3u) / 4u, rows = (h + 3u) / 4u;
		const std::vector<uint8_t> from = std::move(levels[l]);
		std::vector<uint8_t> &to = levels[l];
		to.assign(static_cast<size_t>(n) * rows * 16u, 0u);
		std::atomic<uint32_t> next{ 0u };
		auto work = [&] {
			for (uint32_t y = next++; y < rows; y = next++)
				for (uint32_t x = 0; x < n; ++x)
				{
					uint8_t px[16][4];
					for (uint32_t i = 0; i < 16u; ++i)
					{
						const uint8_t *p = &from[(static_cast<size_t>(std::min(y * 4u + i / 4u, h - 1u)) * w + std::min(x * 4u + i % 4u, w - 1u)) * 4u];
						px[i][0] = p[red]; px[i][1] = p[1]; px[i][2] = p[2u - red]; px[i][3] = p[3];
					}
					block7(px, &to[(static_cast<size_t>(y) * n + x) * 16u]);
				}
		};
		together(n > 64u ? s_threads.load() : 1u, work);
	}
}

int count()
{
	return static_cast<int>(designs().size());
}

const char *name(int design)
{
	return designs()[static_cast<size_t>(design)].name;
}

bool isStructure(int design)
{
	return designs()[static_cast<size_t>(design)].structure;
}

bool isRemade(int design)
{
	return designs()[static_cast<size_t>(design)].remade;
}

bool isTree(int design)
{
	return designs()[static_cast<size_t>(design)].trees;
}

bool isSoldier(int design)
{
	return designs()[static_cast<size_t>(design)].soldier;
}

int find(const char *model, Look &look)
{
	struct Known { int design; Wear wear; };
	static const std::map<std::string, Known> s_known = [] {
		std::map<std::string, Known> k;
		for (int i = 0; i < count(); ++i)
		{
			const Design &d = designs()[static_cast<size_t>(i)];
			k[d.name] = { i, Whole };
			for (const char *n : d.also)
				k[n] = { i, Whole };
			for (const char *n : d.damaged)
				k[n] = { i, Damaged };
			for (const char *n : d.burnt)
				k[n] = { i, Burnt };
		}
		return k;
	}();
	std::string asked = model ? model : "";
	for (char &c : asked)
		c = c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c;
	look = Look();
	auto found = s_known.find(asked);
	if (found != s_known.end())
	{
		look.wear = found->second.wear;
		return found->second.design;
	}
	// name_dns, or name_a1dns: damaged, by night, in the snow.
	size_t end = asked.size();
	while (end > 1u && std::strchr("dens", asked[end - 1u]) != nullptr)
		--end;
	// name_dg, name_r, name_da1, name_a2dn: within what follows the last bar, taken away letter by letter;
	// g: manned, r: razed, and d or e may also stand before the number.
	const size_t bar = asked.rfind('_');
	for (size_t last = asked.size(); bar != std::string::npos && last > bar; --last)
	{
		std::string marks = asked.substr(last), base = asked.substr(0, last);
		auto known = [&](const std::string &n) { found = s_known.find(n); return found != s_known.end() && isStructure(found->second.design); };
		bool is = !marks.empty() && known(last == bar + 1u ? base.substr(0, bar) : base);
		if (!is && last > bar + 2u && (asked[bar + 1u] == 'd' || asked[bar + 1u] == 'e') && known(base.substr(0, bar + 1u) + base.substr(bar + 2u)))
		{
			marks += asked[bar + 1u];
			is = true;
		}
		if (is)
		{
			auto has = [&](char c) { return marks.find(c) != std::string::npos; };
			look.wear = has('r') ? Razed : has('e') ? Ruined : has('d') ? Damaged : found->second.wear;
			look.dark = has('n');
			look.snow = has('s');
			look.manned = has('g');
			return found->second.design;
		}
		if (std::strchr("densgr", asked[last - 1u]) == nullptr)
			break;
	}
	// (the name itself may end in one of them: abbarracks)
	std::string letters;
	for (size_t at = asked.size(); at > std::max(end, static_cast<size_t>(1u)) && letters.empty(); --at)
	{
		found = s_known.find(asked[at - 2u] == '_' ? asked.substr(0, at - 2u) : asked.substr(0, at - 1u));
		if (found != s_known.end() && isStructure(found->second.design))
			letters = asked.substr(at - 1u);
	}
	if (letters.empty())
		return -1;
	look.wear = letters.find('e') != std::string::npos ? Ruined : letters.find('d') != std::string::npos ? Damaged : found->second.wear;
	look.dark = letters.find('n') != std::string::npos;
	look.snow = letters.find('s') != std::string::npos;
	return found->second.design;
}

namespace
{
// GeneralsX @bugfix Jarrod Strachan 25/12/2026 A lit window or lamp in the very plane of what lies behind it flickered:
// each face of them that does is lifted clear of it, and no other is moved.
bool clearLights(std::vector<Part> &parts)
{
	constexpr float NEAR_BY = 0.03f, CLEAR = 0.05f;
	struct Corner3 { V3 p[3]; };
	struct Face { size_t part, at; Corner3 c; };
	struct Plane { V3 n; float d; std::vector<Face> faces; };
	auto cornersOf = [](const Part &p, size_t i) {
		Corner3 c;
		for (size_t k = 0; k < 3; ++k)
		{
			const float *at = p.vertices[p.index[i + k]].position;
			c.p[k] = { at[0], at[1], at[2] };
		}
		return c;
	};
	std::vector<Plane> planes;
	for (size_t part = 0; part < parts.size(); ++part)
		for (size_t i = 0; parts[part].surface == Light && i + 2 < parts[part].index.size(); i += 3)
		{
			const Corner3 c = cornersOf(parts[part], i);
			const V3 across = cross(c.p[1] - c.p[0], c.p[2] - c.p[0]);
			if (dot(across, across) < 1e-10f)
				continue;
			const V3 n = unit(across);
			const float d = dot(n, c.p[0]);
			auto same = std::find_if(planes.begin(), planes.end(), [&](const Plane &q) { return dot(q.n, n) > 0.9999f && std::fabs(q.d - d) < 0.002f; });
			if (same == planes.end())
				same = planes.insert(planes.end(), { n, d, {} });
			same->faces.push_back({ part, i, c });
		}
	if (planes.empty())
		return false;
	auto within = [](const Corner3 &c, V3 n, V3 p) {
		for (int k = 0; k < 3; ++k)
			if (dot(cross(c.p[(k + 1) % 3] - c.p[k], p - c.p[k]), n) < 0.0f)
				return false;
		return true;
	};
	auto inside = [](const Corner3 &c, int k) { return k == 3 ? (c.p[0] + c.p[1] + c.p[2]) * (1.0f / 3.0f) : c.p[k] * 0.8f + (c.p[(k + 1) % 3] + c.p[(k + 2) % 3]) * 0.1f; };
	std::vector<std::vector<float>> lift(parts.size());
	for (const Part &p : parts)
		for (size_t i = 0; p.surface != Light && i + 2 < p.index.size(); i += 3)
		{
			const Corner3 c = cornersOf(p, i);
			const V3 across = cross(c.p[1] - c.p[0], c.p[2] - c.p[0]);
			const float size = dot(across, across);
			if (size < 1e-10f)
				continue;
			for (const Plane &plane : planes)
			{
				const float along = dot(across, plane.n), h = plane.d - dot(plane.n, c.p[0]);
				if (along <= 0.0f || along * along < 0.99f * size || std::fabs(h) > 4.0f)
					continue;
				const V3 n = across * (1.0f / std::sqrt(size));
				for (const Face &f : plane.faces)
				{
					float up = 0.0f; // where the two lie over one another: their middles and near their corners
					for (int k = 0; k < 4; ++k)
					{
						const V3 mine = inside(f.c, k), other = inside(c, k);
						const float over = dot(mine - c.p[0], n), under = plane.d - dot(plane.n, other);
						if (std::fabs(over) < NEAR_BY && within(c, n, mine))
							up = std::max(up, CLEAR - over);
						if (std::fabs(under) < NEAR_BY && within(f.c, plane.n, other))
							up = std::max(up, CLEAR - under);
					}
					if (up <= 0.0f)
						continue;
					std::vector<float> &of = lift[f.part];
					of.resize(parts[f.part].vertices.size(), 0.0f);
					for (size_t k = 0; k < 3; ++k)
					{
						float &v = of[parts[f.part].index[f.at + k]];
						v = std::max(v, up);
					}
				}
			}
		}
	bool any = false;
	for (size_t part = 0; part < parts.size(); ++part)
	{
		any = any || !lift[part].empty();
		for (size_t i = 0; i < lift[part].size(); ++i)
			for (int k = 0; k < 3; ++k)
				parts[part].vertices[i].position[k] += lift[part][i] * parts[part].vertices[i].normal[k];
	}
	return any;
}
}

void make(int design, const float team[3], const Look &look, float treadPerUnit, std::vector<Part> &parts)
{
	const Wear wear = look.wear;
	const Design &d = designs()[static_cast<size_t>(design)];
	const Layout &l = layout(design);
	Builder b{ parts };
	b.places = &l.places;
	b.structure = d.structure;
	b.pixels = static_cast<float>(l.pixels);
	b.pits = l.weak;
	b.firm = static_cast<size_t>(design) >= s_scenery;
	b.ruin = !d.structure ? 0.0f : wear == Ruined || wear == Razed ? 1.0f : wear == Damaged ? 0.22f : 0.0f;
	b.wear = wear;
	b.manned = look.manned;
	b.treadPerUnit = treadPerUnit;
	const float grey = 0.3f * team[0] + 0.59f * team[1] + 0.11f * team[2];
	for (int k = 0; k < 3; ++k) // paint, not light: a little duller than the pure colour (a wreck's has burnt off)
		b.team[k] = wear == Burnt ? 0.6f : 0.03f + 0.78f * (team[k] + (grey - team[k]) * 0.16f);
	const Builder fresh = b;
	// The largest buildings would break into more pieces than a part holds: those bend in larger ones.
	for (float grain = 42.0f;; grain *= 1.5f)
	{
		parts.clear();
		Builder again = fresh;
		again.grain = grain;
		d.draw(again);
		if (d.structure)
			again.rubble(l.weak);
		size_t triangles = 0;
		bool fits = true;
		for (const Part &p : parts)
		{
			triangles += p.index.size() / 3u;
			fits = fits && p.vertices.size() < 65536u;
		}
		if (b.ruin == 0.0f || grain > 1000.0f || (fits && triangles < 45000u))
			break;
	}
	for (size_t i = parts.size(); i-- > 0u;)
		if (parts[i].index.empty())
			parts.erase(parts.begin() + static_cast<std::ptrdiff_t>(i));
	if (!d.structure || wear == Burnt)
		weather(parts, wear);
	bool lifted = true;
	for (int i = 0; i < 3 && lifted; ++i) // what is lifted off one thing may meet another
		lifted = clearLights(parts);
}

namespace
{
// Every design has room for four: whole, damaged, in the snow, both; only structures use the rest.
int designOf(int picture) { return picture >> 2; }
}

int pictureOf(int design, const Look &look)
{
	const bool structure = isStructure(design);
	return design * 4 + (structure && (look.wear == Damaged || look.wear == Ruined || look.wear == Razed) ? 1 : 0) + (structure && look.snow ? 2 : 0);
}

int pictures()
{
	return count() * 4;
}

bool isMadeAhead(int picture)
{
	if (picture < 0)
		return true;
	const size_t design = static_cast<size_t>(designOf(picture));
	return design < designs().size() && design < s_scenery && ((picture & 3) == 0 || ((picture & 3) == 1 && isStructure(designOf(picture))));
}

std::string pictureName(int picture)
{
	static const char *const s_dress[4] = { "", "_d", "_s", "_ds" };
	return picture == kTracks ? "tracks" : picture == kLattice ? "lattice" : picture == kLeaves ? "leaves" : picture == kRock ? "rock" : std::string(name(designOf(picture))) + s_dress[picture & 3];
}

void makePlainPicture(int picture, Picture &out)
{
	if (picture == kTracks)
		makeTrack(out);
	else if (picture == kLattice)
		makeLattice(out);
	else if (picture == kLeaves)
		makeLeaves(out);
	else if (picture == kRock)
		makeRock(out);
	else
		makeSkin(designOf(picture), { (picture & 1) != 0, (picture & 2) != 0 }, out);
}

// A structure is seen damaged for a while, through smoke, and then no more: half as fine will do.
static bool isHalved(int picture)
{
	return picture >= 0 && (picture & 1) != 0 && layout(designOf(picture)).kept > 128u;
}

// What it is made of: as fine as the picture for what is looked at closely, half as fine for the large.
static uint32_t materialPixels(int picture, uint32_t size)
{
	if (picture < 0)
		return picture == kLeaves ? 4u : 512u;
	return size > 1024u || designs()[static_cast<size_t>(designOf(picture))].structure ? size / 2u : size;
}

uint32_t paintedSize(int design)
{
	return layout(design).pixels;
}

uint64_t bytesOf(int picture, uint32_t most)
{
	const uint32_t whole = picture == kTracks ? kTrackPixels : picture == kLattice ? kLatticePixels : picture == kLeaves ? kLeavesPixels : picture == kRock ? kRockPixels :
		layout(designOf(picture)).kept / (isHalved(picture) ? 2u : 1u);
	const uint64_t color = (std::min)(whole, most), material = (std::min)(materialPixels(picture, whole), most);
	return (color * color + material * material) * 4u / 3u; // (a byte a point, and with the smaller levels a third more)
}

void shrink(Picture &picture, uint32_t most)
{
	const auto drop = [most](std::vector<std::vector<uint8_t>> &levels, uint32_t &size) {
		size_t n = 0u;
		for (; n + 1u < levels.size() && size > most; ++n)
			size /= 2u;
		levels.erase(levels.begin(), levels.begin() + static_cast<std::ptrdiff_t>(n));
	};
	drop(picture.color, picture.size);
	drop(picture.material, picture.materialSize);
}

void makePicture(int picture, Picture &out)
{
	makePlainPicture(picture, out);
	if (s_leave)
		return;
	if (isHalved(picture))
	{
		out.color.erase(out.color.begin());
		out.size /= 2u;
	}
	while (out.materialSize > materialPixels(picture, out.size))
	{
		out.material.erase(out.material.begin());
		out.materialSize /= 2u;
	}
	compress(out.size, out.size, true, out.color);
	compress(out.materialSize, out.materialSize, false, out.material);
}

void packPortrait(std::vector<uint8_t> bgra, uint32_t size, Picture &out)
{
	out = Picture();
	out.size = size;
	out.color.push_back(std::move(bgra));
	for (uint32_t e = size / 2u; e >= 1u; e /= 2u)
	{
		const std::vector<uint8_t> &a = out.color.back();
		std::vector<uint8_t> b(static_cast<size_t>(e) * e * 4u);
		for (uint32_t y = 0; y < e; ++y)
			for (uint32_t x = 0; x < e; ++x)
				for (uint32_t k = 0; k < 4u; ++k)
				{
					const size_t i = (static_cast<size_t>(y) * 2u * (e * 2u) + x * 2u) * 4u + k, row = static_cast<size_t>(e) * 8u;
					b[(static_cast<size_t>(y) * e + x) * 4u + k] = static_cast<uint8_t>((a[i] + a[i + 4u] + a[i + row] + a[i + row + 4u] + 2) / 4);
				}
		out.color.push_back(std::move(b));
	}
	compress(size, size, true, out.color);
}

uint64_t pictureKey(int picture)
{
	uint64_t h = 1469598103934665603ull ^ 10u; // the last figure: one more whenever the painting changes
	auto add = [&](float v) {
		const uint32_t i = static_cast<uint32_t>(static_cast<int32_t>(std::lround(v * 4096.0f)));
		for (int k = 0; k < 4; ++k)
			h = (h ^ ((i >> (k * 8)) & 255u)) * 1099511628211ull;
	};
	if (picture < 0)
		return h;
	const Layout &l = layout(designOf(picture));
	add(l.bright);
	for (const Poly &p : l.polys)
	{
		for (V3 v : p.at)
			add(v.x), add(v.y), add(v.z);
		for (const Stamp &s : p.places)
			add(s.move.x), add(s.move.y), add(s.move.z), add(s.flip ? 1.0f : 0.0f);
		add(p.plates), add(p.tint.r), add(p.tint.g), add(p.tint.b), add(p.tint.rough), add(p.tint.metal), add(static_cast<float>(p.tint.kind)), add(p.tint.r2), add(p.tint.g2), add(p.tint.b2), add(p.tint.blotch);
		if (p.tint.rust > 0.0f)
			add(p.tint.rust);
		if (!p.band && isNotched(p.flat))
			add(1.0f); // painted another way since
	}
	for (const Soot &s : l.soot)
		add(s.at.x), add(s.at.y), add(s.at.z), add(s.reach);
	for (const Weak &w : l.weak)
		add(w.x), add(w.y), add(w.reach);
	add(static_cast<float>(l.pixels)), add(static_cast<float>(l.kept));
	if (l.soldier)
		add(1.0f); // one more whenever the painting of people changes
	if (isHalved(picture))
		add(0.5f);
	return h;
}


namespace
{
std::string pictureFile(const char *folder, int picture)
{
	char key[24];
	std::snprintf(key, sizeof(key), "%016llx", static_cast<unsigned long long>(pictureKey(picture)));
	return std::string(folder) + "/" + pictureName(picture) + "-" + key + ".skin";
}
struct PictureHeader { char what[4]; uint32_t size, materialSize, levels, materialLevels, bytes, packed; };
}

bool hasPicture(const char *folder, int picture)
{
	std::error_code ignored;
	return std::filesystem::exists(pictureFile(folder, picture), ignored);
}

bool loadPicture(const char *folder, int picture, Picture &out)
{
#if defined(FAM_HAVE_ZLIB)
	std::FILE *file = std::fopen(pictureFile(folder, picture).c_str(), "rb");
	if (!file)
		return false;
	PictureHeader h;
	std::vector<uint8_t> packed, raw;
	bool good = std::fread(&h, sizeof(h), 1, file) == 1u && std::memcmp(h.what, "FMP2", 4) == 0 && h.packed < (1u << 27) && h.bytes < (1u << 27) &&
		h.size <= 8192u && h.materialSize <= 8192u && h.levels <= 14u && h.materialLevels <= 14u;
	if (good)
	{
		packed.resize(h.packed);
		raw.resize(h.bytes);
		uLongf size = h.bytes;
		good = std::fread(packed.data(), 1, h.packed, file) == h.packed && uncompress(raw.data(), &size, packed.data(), h.packed) == Z_OK && size == h.bytes;
	}
	std::fclose(file);
	if (!good)
		return false;
	Picture p;
	p.size = h.size;
	p.materialSize = h.materialSize;
	size_t at = 0;
	auto take = [&](std::vector<std::vector<uint8_t>> &levels, size_t bytes) {
		if (at + bytes > raw.size())
			return good = false;
		levels.emplace_back(raw.begin() + static_cast<std::ptrdiff_t>(at), raw.begin() + static_cast<std::ptrdiff_t>(at + bytes));
		at += bytes;
		return true;
	};
	for (uint32_t l = 0; good && l < h.levels; ++l)
	{
		const size_t blocks = (std::max(h.size >> l, 1u) + 3u) / 4u;
		take(p.color, blocks * blocks * 16u);
	}
	for (uint32_t l = 0; good && l < h.materialLevels; ++l)
	{
		const size_t blocks = (std::max(h.materialSize >> l, 1u) + 3u) / 4u;
		take(p.material, blocks * blocks * 16u);
	}
	if (!good || at != raw.size())
		return false;
	out = std::move(p);
	return true;
#else
	(void)folder; (void)picture; (void)out;
	return false;
#endif
}

bool savePicture(const char *folder, int picture, const Picture &made)
{
#if defined(FAM_HAVE_ZLIB)
	std::error_code ignored;
	std::filesystem::create_directories(folder, ignored);
	std::vector<uint8_t> raw;
	for (const auto *levels : { &made.color, &made.material })
		for (const std::vector<uint8_t> &l : *levels)
			raw.insert(raw.end(), l.begin(), l.end());
	uLongf size = compressBound(static_cast<uLong>(raw.size()));
	std::vector<uint8_t> packed(size);
	if (compress2(packed.data(), &size, raw.data(), static_cast<uLong>(raw.size()), 1) != Z_OK)
		return false;
	const PictureHeader h = { { 'F', 'M', 'P', '2' }, made.size, made.materialSize, static_cast<uint32_t>(made.color.size()),
		static_cast<uint32_t>(made.material.size()), static_cast<uint32_t>(raw.size()), static_cast<uint32_t>(size) };
	// Whole or not at all, even if the game is closed meanwhile.
	const std::string path = pictureFile(folder, picture), part = path + ".part";
	std::FILE *file = std::fopen(part.c_str(), "wb");
	if (!file)
		return false;
	const bool good = std::fwrite(&h, sizeof(h), 1, file) == 1u && std::fwrite(packed.data(), 1, size, file) == size;
	if (std::fclose(file) != 0 || !good)
	{
		std::filesystem::remove(part, ignored);
		return false;
	}
	// The one an earlier version of the game made of it is of no use any more.
	// (names as the system has them: not every one can be turned into plain text)
	const auto start = std::filesystem::path(pictureName(picture) + "-").native();
	std::vector<std::filesystem::path> old;
	for (std::filesystem::directory_iterator e(folder, ignored), end; !ignored && e != end; e.increment(ignored))
	{
		const auto n = e->path().filename().native();
		if (n.size() == start.size() + 21u && n.compare(0, start.size(), start) == 0 && e->path().extension() == ".skin")
			old.push_back(e->path());
	}
	for (const auto &o : old)
		std::filesystem::remove(o, ignored);
	std::filesystem::rename(part, path, ignored);
	return !ignored;
#else
	(void)folder; (void)picture; (void)made;
	return false;
#endif
}

}
}
}
