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

// FILE: FamModelsMonuments.cpp /////////////////////////////////////////////////////
// Fire & Manoeuvre: rocks, ruins, statues, monuments; see FamModel.h.
/////////////////////////////////////////////////////////////////////////////////

// GeneralsX @feature Jarrod Strachan 24/12/2026 New models: rocks, ruins, statues, monuments.
#include "FamModelKitTowns.h"
#include "FamModelKitSoldiers.h"

#include <array>


namespace GeneralsX
{
namespace Graphics
{
namespace FamModel
{
namespace
{
// ---- Rocks --------------------------------------------------------------------------------------

inline float any(int seed, int i, float from = 0.0f, float to = 1.0f)
{
	uint32_t h = static_cast<uint32_t>(seed) * 73856093u ^ static_cast<uint32_t>(i + 1) * 19349663u;
	h = (h ^ (h >> 13)) * 1274126177u;
	return from + (to - from) * static_cast<float>((h ^ (h >> 16)) & 0xffffu) / 65535.0f;
}
inline Tint toned(Tint t, float by)
{
	t.r *= by; t.g *= by; t.b *= by; t.r2 *= by; t.g2 *= by; t.b2 *= by;
	return t;
}
inline Tint blend(Tint t, V3 to, float k)
{
	t.r += (to.x - t.r) * k; t.g += (to.y - t.g) * k; t.b += (to.z - t.b) * k;
	t.r2 += (to.x * 1.1f - t.r2) * k; t.g2 += (to.y * 1.1f - t.g2) * k; t.b2 += (to.z * 1.05f - t.b2) * k;
	return t;
}

// A body with flat faces and no hollows, to be cut by planes.
using Faces = std::vector<Ring>;
// Takes away what lies beyond the plane.
Faces cutBy(const Faces &faces, V3 n, float d)
{
	Faces left;
	Ring cut;
	const float near = 2e-4f; // a corner this close lies on it
	for (const Ring &f : faces)
		if (std::all_of(f.begin(), f.end(), [&](V3 p) { return std::fabs(dot(n, p) - d) < near; }))
			return faces; // it has been cut there before
	for (const Ring &f : faces)
	{
		Ring kept;
		for (size_t k = 0; k < f.size(); ++k)
		{
			const V3 p = f[k], q = f[(k + 1u) % f.size()];
			const float a = dot(n, p) - d, e = dot(n, q) - d;
			if (a <= near)
				kept.push_back(p);
			if (std::fabs(a) <= near)
				cut.push_back(p);
			if ((a < -near && e > near) || (a > near && e < -near))
			{
				kept.push_back(p + (q - p) * (a / (a - e)));
				cut.push_back(kept.back());
			}
		}
		if (kept.size() > 2u)
			left.push_back(kept);
	}
	Ring round;
	if (cut.size() > 5u) // (each corner comes twice or more)
	{
		V3 mid = {};
		for (V3 p : cut)
			mid = mid + p * (1.0f / static_cast<float>(cut.size()));
		const V3 u = unit(cross(std::fabs(n.z) > 0.9f ? kFore : kUp, n)), v = cross(n, u);
		std::sort(cut.begin(), cut.end(), [&](V3 p, V3 q) { return std::atan2(dot(p - mid, v), dot(p - mid, u)) < std::atan2(dot(q - mid, v), dot(q - mid, u)); });
		for (V3 p : cut)
			if (round.empty() || (dot(p - round.back(), p - round.back()) > 1e-4f && dot(p - round.front(), p - round.front()) > 1e-4f))
				round.push_back(p);
	}
	if (round.size() > 2u)
		left.push_back(round);
	return left;
}
Faces prism(const Line &plan, float z0, float z1)
{
	Faces f = { {}, {} };
	for (size_t i = 0; i < plan.size(); ++i)
	{
		const P2 p = plan[i], q = plan[(i + 1u) % plan.size()];
		f.push_back({ { p.x, p.y, z0 }, { q.x, q.y, z0 }, { q.x, q.y, z1 }, { p.x, p.y, z1 } });
		f[0].push_back({ p.x, p.y, z1 });
		f[1].insert(f[1].begin(), { p.x, p.y, z0 });
	}
	return f;
}

struct Stony { Tint stone; V3 side; bool snow = false; float layer = 4.6f; bool moss = false; }; // side: its colour down the sides; layer: how thick its beds lie
const V3 kDip = unit({ 0.13f, -0.09f, 1.0f }); // all beds are tilted this way

// One rock of a field: its outline on the ground, from where to where it reaches up. full: 0 a spike, 1 a
// block. pieces: into how many it has cracked from top to bottom.
struct Boulder { Line plan; float z0, z1, full; int pieces = 1; };
void boulder(Builder &b, const Boulder &r, int seed, const Stony &of)
{
	P2 c = {}, lo = { 1e9f, 1e9f }, hi = { -1e9f, -1e9f };
	for (P2 p : r.plan)
	{
		c = { c.x + p.x / static_cast<float>(r.plan.size()), c.y + p.y / static_cast<float>(r.plan.size()) };
		lo = { std::min(lo.x, p.x), std::min(lo.y, p.y) };
		hi = { std::max(hi.x, p.x), std::max(hi.y, p.y) };
	}
	const float size = 0.5f * (hi.x - lo.x + hi.y - lo.y), tall = r.z1 - r.z0;
	if (r.pieces > 1)
	{
		// Cracked across its longer way, not quite straight; one side has sunk.
		const bool alongX = hi.x - lo.x > hi.y - lo.y;
		const float a = (alongX ? 0.0f : 1.5708f) + any(seed, 1, -0.5f, 0.5f), t = r.pieces > 2 ? any(seed, 2, 0.30f, 0.38f) : any(seed, 2, 0.42f, 0.60f), gap = 0.005f * size + 0.10f;
		const V3 n = { std::cos(a), std::sin(a), 0.0f };
		const float at = dot(n, { lo.x + (hi.x - lo.x) * t, lo.y + (hi.y - lo.y) * t, 0.0f });
		const Faces whole = { [&] { Ring f; for (P2 p : r.plan) f.push_back({ p.x, p.y, 0.0f }); return f; }() };
		for (int side = 0; side < 2; ++side)
		{
			const Faces half = cutBy(whole, side ? n * -1.0f : n, side ? -at - gap : at - gap);
			if (half.empty())
				continue;
			Boulder one = r;
			one.plan.clear();
			for (V3 p : half[0])
				one.plan.push_back({ p.x, p.y });
			one.pieces = side ? r.pieces - 1 : 1;
			one.z1 = r.z0 + tall * (side ? 1.0f : any(seed, 3, 0.74f, 0.88f));
			boulder(b, one, seed * 7 + side + 1, of);
		}
		return;
	}
	// Each side leans in, more so from half way up; the top is tilted; corners have broken off.
	Faces body = prism(r.plan, r.z0, r.z1 + tall * 0.02f);
	for (size_t i = 0; i < r.plan.size(); ++i)
	{
		const P2 p = r.plan[i], q = r.plan[(i + 1u) % r.plan.size()];
		const V3 out = unit({ q.y - p.y, p.x - q.x, 0.0f });
		const int s = static_cast<int>(i) * 5 + 10;
		const float in = std::max(dot(out, { p.x - c.x, p.y - c.y, 0.0f }), 0.1f) * (1.0f - r.full), knee = any(seed, s, 0.40f, 0.78f) * tall;
		const float low = in * (r.full < 0.4f ? any(seed, s + 1, 0.62f, 0.92f) : any(seed, s + 1, 0.14f, 0.46f)) / tall, high = in * any(seed, s + 2, 1.0f, 1.35f);
		const V3 foot = { p.x, p.y, r.z0 }, bend = foot - out * (low * knee) + kUp * knee;
		const V3 n1 = unit(out + kUp * low), n2 = unit(out + kUp * ((high - low * knee) / (tall - knee)));
		body = cutBy(body, n1, dot(n1, foot) + 0.012f); // (a hair further out: the corners of its foot stay)
		body = cutBy(body, n2, dot(n2, bend));
	}
	auto reach = [&](V3 n) { float d = -1e9f; for (const Ring &f : body) for (V3 p : f) d = std::max(d, dot(n, p)); return d; };
	for (int i = 0; i < 2; ++i)
	{
		const float a = any(seed, 60 + i, 0.0f, 6.28f), steep = any(seed, 62 + i, 0.10f, 0.42f);
		const V3 n = unit({ std::cos(a) * steep, std::sin(a) * steep, 1.0f });
		body = cutBy(body, n, reach(n) - any(seed, 64 + i, 0.02f, 0.07f) * std::min(tall, size));
	}
	for (int i = 0; i < 3; ++i)
	{
		const float a = 2.1f * static_cast<float>(i) + any(seed, 70 + i, 0.0f, 1.8f), steep = any(seed, 73 + i, 0.35f, 1.1f);
		const V3 n = unit({ std::cos(a), std::sin(a), steep });
		body = cutBy(body, n, reach(n) - any(seed, 76 + i, 0.03f, 0.10f) * size);
	}
	const float top = reach(kUp);
	for (Ring &f : body)
		for (V3 &p : f)
			p.z = r.z0 + (p.z - r.z0) * tall / (top - r.z0);
	// Laid down in beds; from each something else has broken off, so their edges stand over one another.
	const int beds = std::clamp(static_cast<int>(std::lround(tall / of.layer)), 1, 9);
	const float tone = any(seed, 5, 0.90f, 1.10f);
	Faces rest = body;
	for (int i = 0; i < beds && !rest.empty(); ++i)
	{
		Faces bed = rest;
		if (i + 1 < beds)
		{
			const float d = dot(kDip, { c.x, c.y, r.z0 }) + tall * kDip.z * (static_cast<float>(i + 1) + any(seed, 100 + i, -0.34f, 0.34f)) / static_cast<float>(beds);
			bed = cutBy(rest, kDip, d);
			rest = cutBy(rest, kDip * -1.0f, -d);
		}
		if (bed.empty())
			continue;
		V3 low = { 1e9f, 1e9f, 0.0f }, high = { -1e9f, -1e9f, 0.0f };
		for (const Ring &f : bed)
			for (V3 p : f)
				low = { std::min(low.x, p.x), std::min(low.y, p.y), 0.0f }, high = { std::max(high.x, p.x), std::max(high.y, p.y), 0.0f };
		const float wide = 0.5f * (high.x - low.x + high.y - low.y);
		for (int k = 0; i > 0 && k < 3; ++k)
		{
			const float a = any(seed, 130 + i * 4 + k, 0.0f, 6.28f);
			const V3 n = unit({ std::cos(a), std::sin(a), any(seed, 170 + i * 4 + k, -0.05f, 0.30f) });
			float d = -1e9f;
			for (const Ring &f : bed)
				for (V3 p : f)
					d = std::max(d, dot(n, p));
			bed = cutBy(bed, n, d - any(seed, 210 + i * 4 + k, 0.02f, 0.13f) * wide);
		}
		const float shade = tone * ((i & 1) ? any(seed, 90 + i, 0.82f, 0.94f) : any(seed, 90 + i, 0.98f, 1.10f));
		for (const Ring &f : bed)
		{
			Ring at;
			for (V3 p : f)
				if (at.empty() || (dot(p - at.back(), p - at.back()) > 0.0025f && dot(p - at.front(), p - at.front()) > 0.0025f))
					at.push_back(p);
			if (at.size() < 3u)
				continue;
			const V3 n = unit(cross(at[1] - at[0], at[2] - at[0]));
			if (n.z < -0.9f)
				continue; // what it lies on hides it
			b.tint = of.snow && n.z > 0.42f ? Tint{ 0.80f, 0.82f, 0.86f, 0.75f } : blend(toned(of.stone, shade), of.side * shade, 0.6f * (1.0f - std::clamp(n.z, 0.0f, 1.0f)));
			if (of.moss && n.z > 0.75f && any(seed, 250 + i) < 0.45f)
				b.tint.r2 = 0.42f, b.tint.g2 = 0.45f, b.tint.b2 = 0.25f, b.tint.blotch = 0.05f;
			++b.shape;
			b.face(at);
		}
	}
}
void field(Builder &b, const std::vector<Boulder> &all, int seed, const Stony &of)
{
	b.metre = 0.11f;
	b.on("BODY");
	for (const Boulder &r : all)
		boulder(b, r, ++seed, of);
}

const std::vector<Boulder> kPrg04 = {
	{ { { -25.9f, 11.7f }, { -23.8f, -6.2f }, { -20.8f, -26.9f }, { -8.8f, -35.5f }, { 11.1f, -28.5f }, { 24.1f, -0.6f }, { 28.2f, 13.8f }, { 19.3f, 26.7f }, { 11.1f, 31.6f }, { 0.0f, 33.4f }, { -13.6f, 29.1f } }, -2.0f, 20.0f, 0.92f, 2 },
	{ { { 8.6f, 15.5f }, { 10.8f, 7.6f }, { 19.3f, 7.4f }, { 30.5f, 19.0f }, { 29.6f, 29.4f }, { 19.3f, 27.4f }, { 9.5f, 21.1f } }, -2.0f, 21.0f, 0.80f },
	{ { { 11.1f, -28.5f }, { 12.5f, -50.5f }, { 27.9f, -52.0f }, { 35.8f, -43.2f }, { 37.8f, -35.0f }, { 33.7f, -22.2f }, { 17.7f, -16.6f } }, -2.0f, 15.0f, 0.80f },
	{ { { -11.1f, -43.9f }, { -2.6f, -54.0f }, { 5.9f, -55.4f }, { 12.5f, -50.5f }, { 11.1f, -28.5f }, { 1.5f, -29.9f }, { -7.4f, -34.1f } }, -2.0f, 26.0f, 0.75f },
	{ { { -20.1f, -61.0f }, { -13.6f, -64.9f }, { -7.8f, -60.4f }, { -5.1f, -53.0f }, { -9.5f, -48.1f }, { -13.6f, -48.8f }, { -18.4f, -55.1f } }, -2.0f, 6.5f, 0.60f },
	{ { { 7.0f, 50.5f }, { 7.3f, 44.5f }, { 14.5f, 38.9f }, { 20.0f, 38.6f }, { 22.6f, 43.5f }, { 19.3f, 50.1f } }, -2.0f, 6.2f, 0.60f },
	{ { { 0.8f, 55.4f }, { 4.0f, 47.0f }, { 7.3f, 44.5f }, { 11.8f, 52.3f }, { 6.3f, 60.7f } }, -2.0f, 4.0f, 0.60f },
	{ { { -53.0f, 44.5f }, { -51.5f, 36.9f }, { -42.6f, 35.1f }, { -34.1f, 36.1f }, { -31.0f, 40.7f }, { -30.3f, 50.1f }, { -36.8f, 56.5f }, { -49.2f, 50.5f } }, -2.0f, 5.0f, 0.60f },
	{ { { -50.5f, 3.6f }, { -49.9f, -7.6f }, { -41.4f, -20.4f }, { -33.4f, -20.4f }, { -28.6f, -16.6f }, { -23.6f, -7.6f }, { -27.3f, 2.9f }, { -44.4f, 12.0f } }, -2.0f, 17.0f, 0.60f },
	{ { { -68.4f, -2.0f }, { -64.2f, -9.7f }, { -57.8f, -12.0f }, { -50.1f, -7.6f }, { -50.3f, 9.9f }, { -58.1f, 8.5f } }, -2.0f, 13.0f, 0.55f } };
const std::vector<Boulder> kPrg06 = {
	{ { { -14.1f, -2.7f }, { -11.8f, -11.5f }, { -8.2f, -20.4f }, { 9.8f, -21.3f }, { 15.7f, -18.0f }, { 17.3f, -8.3f }, { 17.0f, 10.5f }, { 7.5f, 20.3f }, { -10.0f, 19.3f }, { -11.8f, 14.9f } }, -2.0f, 20.5f, 0.93f, 2 },
	{ { { -17.8f, 5.3f }, { -16.7f, -11.5f }, { -3.5f, -20.4f }, { -3.5f, 19.7f }, { -15.5f, 19.1f } }, -2.0f, 13.0f, 0.90f },
	{ { { -12.0f, -2.7f }, { -8.2f, -9.8f }, { -3.5f, -10.3f }, { -0.8f, -6.7f }, { -0.9f, -0.3f }, { -2.7f, 4.1f }, { -5.9f, 5.7f }, { -9.8f, 4.1f } }, 17.0f, 30.0f, 0.70f },
	{ { { 1.2f, 2.9f }, { 1.8f, 0.0f }, { 4.3f, 0.0f }, { 7.1f, 1.3f }, { 7.1f, 3.7f }, { 3.5f, 6.7f } }, 18.0f, 23.5f, 0.30f },
	{ { { 14.5f, 14.9f }, { 17.2f, 6.5f }, { 28.5f, 5.3f }, { 31.4f, 12.5f }, { 26.2f, 25.1f }, { 20.4f, 23.7f } }, -2.0f, 9.5f, 0.70f },
	{ { { 2.0f, 20.5f }, { 14.5f, 14.9f }, { 19.2f, 22.1f }, { 14.9f, 24.3f }, { 8.2f, 23.3f } }, -2.0f, 8.0f, 0.60f },
	{ { { -44.0f, 0.9f }, { -43.8f, -8.7f }, { -37.3f, -14.5f }, { -26.3f, -14.5f }, { -17.7f, -9.9f }, { -15.3f, -0.3f }, { -16.1f, 16.7f }, { -26.7f, 16.7f }, { -37.5f, 10.5f } }, -2.0f, 10.5f, 0.75f, 2 },
	{ { { -45.2f, 23.5f }, { -43.2f, 18.5f }, { -38.7f, 15.7f }, { -30.6f, 18.5f }, { -24.0f, 24.1f }, { -23.3f, 28.9f }, { -29.5f, 35.0f }, { -37.9f, 31.8f } }, -2.0f, 5.5f, 0.65f },
	{ { { -18.5f, -28.8f }, { -14.4f, -32.2f }, { -11.4f, -31.2f }, { -9.0f, -24.4f }, { -10.2f, -21.6f }, { -13.4f, -20.4f }, { -16.1f, -21.2f }, { -18.5f, -24.0f } }, -2.0f, 6.0f, 0.60f },
	{ { { -26.2f, -16.4f }, { -24.6f, -23.2f }, { -21.2f, -24.8f }, { -18.5f, -24.2f }, { -15.6f, -18.8f }, { -19.6f, -14.0f }, { -24.0f, -13.2f } }, -2.0f, 5.0f, 0.50f },
	{ { { 35.0f, -5.5f }, { 37.5f, -9.9f }, { 41.6f, -11.9f }, { 46.5f, -8.3f }, { 46.5f, -2.7f }, { 44.4f, 2.1f }, { 40.8f, 3.7f }, { 38.1f, 3.0f }, { 35.0f, -0.7f } }, -2.0f, 10.7f, 0.70f },
	{ { { 24.2f, -28.8f }, { 35.0f, -32.8f }, { 39.7f, -32.0f }, { 43.0f, -29.2f }, { 42.8f, -24.0f }, { 38.3f, -17.8f }, { 27.1f, -16.8f }, { 25.5f, -21.2f } }, -2.0f, 11.0f, 0.70f },
	{ { { 14.1f, -20.0f }, { 20.0f, -27.6f }, { 28.3f, -29.2f }, { 28.3f, -16.8f }, { 24.0f, -11.5f }, { 18.5f, -9.0f }, { 15.3f, -13.2f } }, -2.0f, 10.0f, 0.70f } };
const std::vector<Boulder> kPrg10 = {
	{ { { -12.5f, -3.6f }, { -9.2f, -10.2f }, { -4.3f, -18.3f }, { 1.0f, -18.8f }, { 8.3f, -18.3f }, { 14.4f, -9.6f }, { 14.0f, -4.0f }, { 10.3f, 2.2f }, { 2.2f, 8.6f }, { -8.8f, 8.3f }, { -11.6f, 3.9f } }, -2.0f, 71.8f, 0.66f },
	{ { { -25.6f, -1.2f }, { -24.7f, -7.3f }, { -20.6f, -10.6f }, { -14.5f, -11.0f }, { -11.2f, -9.8f }, { -7.2f, -0.2f }, { -8.8f, 8.3f }, { -16.1f, 7.9f }, { -22.6f, 3.9f } }, -2.0f, 50.0f, 0.36f },
	{ { { 16.7f, 5.3f }, { 23.4f, 0.6f }, { 32.3f, 5.5f }, { 37.5f, 13.2f }, { 36.4f, 17.5f }, { 32.7f, 20.0f }, { 24.6f, 17.5f }, { 17.0f, 10.1f } }, -2.0f, 34.7f, 0.55f },
	{ { { -4.4f, -31.2f }, { -1.5f, -35.8f }, { 4.6f, -37.0f }, { 8.7f, -31.0f }, { 10.7f, -25.9f }, { 10.1f, -19.1f }, { 6.7f, -18.8f }, { -0.2f, -19.3f }, { -2.7f, -23.4f } }, -2.0f, 30.0f, 0.50f },
	{ { { -2.3f, -39.1f }, { -0.2f, -46.1f }, { 2.9f, -49.4f }, { 11.3f, -47.6f }, { 13.6f, -40.3f }, { 8.7f, -30.8f }, { 2.6f, -33.3f } }, -2.0f, 23.0f, 0.40f },
	{ { { -8.4f, 8.0f }, { 3.2f, 8.6f }, { 1.4f, 13.0f }, { -1.9f, 15.0f }, { -8.0f, 12.6f } }, -2.0f, 13.0f, 0.20f },
	{ { { -18.0f, 11.9f }, { -14.3f, 11.7f }, { -12.1f, 13.8f }, { -15.5f, 16.9f }, { -18.0f, 15.6f } }, -2.0f, 5.0f, 0.25f },
	{ { { -25.3f, -21.3f }, { -21.4f, -25.0f }, { -10.8f, -25.7f }, { -6.9f, -21.7f }, { -12.9f, -10.6f }, { -19.0f, -11.8f } }, -2.0f, 25.0f, 0.45f },
	{ { { 15.4f, -16.9f }, { 17.3f, -21.2f }, { 22.8f, -21.8f }, { 26.6f, -19.3f }, { 26.2f, -15.1f }, { 22.1f, -11.8f }, { 16.9f, -13.3f } }, -2.0f, 13.0f, 0.35f },
	{ { { 26.2f, -19.9f }, { 29.3f, -20.2f }, { 31.9f, -18.0f }, { 28.7f, -14.7f }, { 26.4f, -16.0f } }, -2.0f, 6.5f, 0.25f } };
const std::vector<Boulder> kPrg11 = {
	{ { { -8.3f, 5.9f }, { -7.0f, -2.3f }, { -3.3f, -11.9f }, { 5.5f, -11.5f }, { 11.2f, -1.6f }, { 10.7f, 3.1f }, { 2.3f, 13.7f }, { -3.3f, 13.7f }, { -7.0f, 12.0f } }, -2.0f, 66.0f, 0.42f },
	{ { { -19.8f, -3.5f }, { -13.5f, -6.3f }, { -6.3f, -1.6f }, { -5.8f, 13.7f }, { -12.3f, 13.5f }, { -19.6f, 4.7f } }, -2.0f, 40.5f, 0.30f },
	{ { { -16.8f, -14.9f }, { -10.1f, -24.1f }, { -4.7f, -24.4f }, { 0.2f, -11.9f }, { -6.4f, -8.2f }, { -16.2f, -9.4f } }, -2.0f, 27.0f, 0.45f },
	{ { { 10.5f, -11.8f }, { 16.6f, -15.1f }, { 19.8f, -12.4f }, { 21.2f, -7.7f }, { 17.6f, -5.4f }, { 12.5f, -8.3f } }, -2.0f, 50.0f, 0.12f },
	{ { { 11.8f, -16.5f }, { 13.8f, -20.9f }, { 19.8f, -21.6f }, { 23.9f, -17.8f }, { 20.3f, -12.4f }, { 12.9f, -14.3f } }, -2.0f, 27.0f, 0.25f },
	{ { { 5.7f, 9.7f }, { 10.4f, 2.2f }, { 12.2f, 1.8f }, { 16.2f, 5.4f }, { 11.0f, 12.1f } }, -2.0f, 14.5f, 0.25f },
	{ { { -9.4f, 21.0f }, { -6.8f, 15.6f }, { -3.0f, 13.7f }, { 0.6f, 18.0f }, { -6.4f, 24.3f } }, -2.0f, 30.0f, 0.15f },
	{ { { 15.8f, -5.8f }, { 19.4f, -6.3f }, { 21.8f, -4.2f }, { 18.4f, -0.7f }, { 15.8f, -2.1f } }, -2.0f, 9.0f, 0.25f },
	{ { { 7.8f, -20.2f }, { 9.3f, -22.8f }, { 12.9f, -22.8f }, { 13.5f, -19.1f }, { 10.9f, -17.0f } }, -2.0f, 8.0f, 0.30f },
	{ { { -24.0f, -2.6f }, { -23.9f, -6.5f }, { -20.4f, -6.8f }, { -18.0f, -4.5f }, { -21.6f, -1.1f } }, -2.0f, 9.3f, 0.20f } };
const std::vector<Boulder> kPrg12 = {
	{ { { 3.0f, -8.4f }, { 6.5f, -10.0f }, { 9.5f, -9.5f }, { 10.6f, -5.8f }, { 11.3f, -0.7f }, { 9.5f, 4.2f }, { 5.2f, 5.8f }, { 3.9f, 4.9f } }, -2.0f, 47.5f, 0.22f },
	{ { { -4.5f, -0.7f }, { -2.9f, -7.1f }, { 3.0f, -6.5f }, { 4.7f, 1.6f }, { 3.9f, 4.9f }, { 0.8f, 8.4f }, { -3.4f, 7.4f } }, -2.0f, 57.3f, 0.30f },
	{ { { -11.8f, -1.3f }, { -8.2f, -3.5f }, { -3.5f, 0.0f }, { -3.1f, 7.7f }, { -7.7f, 8.1f }, { -11.7f, 3.2f } }, -2.0f, 34.5f, 0.35f },
	{ { { 9.1f, -9.5f }, { 10.8f, -11.2f }, { 16.2f, -7.4f }, { 16.7f, -2.1f }, { 14.3f, -0.1f }, { 10.4f, -0.5f } }, -2.0f, 32.5f, 0.35f },
	{ { { 0.5f, -11.4f }, { 2.9f, -17.2f }, { 7.8f, -18.8f }, { 9.7f, -15.8f }, { 10.7f, -11.4f }, { 3.0f, -8.2f } }, -2.0f, 24.0f, 0.40f },
	{ { { 4.8f, 6.7f }, { 5.6f, 5.7f }, { 10.8f, 2.1f }, { 12.6f, 1.8f }, { 16.5f, 5.4f }, { 14.7f, 10.0f }, { 11.5f, 12.1f }, { 5.7f, 9.7f } }, -2.0f, 12.7f, 0.30f },
	{ { { 16.5f, -6.0f }, { 19.6f, -6.3f }, { 21.8f, -4.2f }, { 18.7f, -0.7f }, { 16.5f, -2.1f } }, -2.0f, 7.0f, 0.25f },
	{ { { 8.6f, -20.1f }, { 10.0f, -22.9f }, { 13.4f, -22.9f }, { 14.1f, -19.5f }, { 12.0f, -16.9f }, { 10.2f, -17.4f } }, -2.0f, 7.0f, 0.35f },
	{ { { -14.2f, -10.6f }, { -12.1f, -21.8f }, { -6.7f, -21.9f }, { -1.3f, -15.6f }, { -1.3f, -10.0f }, { -10.8f, -5.1f } }, -2.0f, 14.0f, 0.55f },
	{ { { -30.3f, 10.0f }, { -28.1f, 6.5f }, { -24.8f, 4.4f }, { -21.3f, 2.4f }, { -16.2f, 5.6f }, { -14.7f, 9.5f }, { -21.1f, 12.8f }, { -26.1f, 11.9f } }, -2.0f, 28.6f, 0.25f },
	{ { { -21.8f, -6.5f }, { -18.5f, -6.8f }, { -16.0f, -4.5f }, { -19.3f, -1.2f }, { -21.8f, -2.7f } }, -2.0f, 8.0f, 0.20f } };
const std::vector<Boulder> kPrg13 = {
	{ { { -33.2f, 14.1f }, { -30.7f, -17.3f }, { -29.5f, -32.1f }, { -14.1f, -37.8f }, { -3.0f, -38.2f }, { 15.6f, -35.5f }, { 27.9f, -30.1f }, { 31.4f, -6.4f }, { 31.4f, 15.4f }, { 15.6f, 27.6f }, { 4.4f, 33.3f }, { -17.8f, 32.7f }, { -25.2f, 28.8f } }, -2.0f, 36.2f, 0.72f, 3 },
	{ { { -25.8f, 25.6f }, { -1.7f, 26.9f }, { -3.0f, 35.3f }, { -21.2f, 42.3f } }, -2.0f, 11.0f, 0.70f },
	{ { { -3.0f, 25.6f }, { 20.5f, 20.5f }, { 27.5f, 24.4f }, { 26.4f, 34.0f }, { 16.2f, 39.4f }, { -3.0f, 35.3f } }, -2.0f, 13.0f, 0.60f },
	{ { { 21.7f, -12.8f }, { 23.0f, -31.4f }, { 33.5f, -29.9f }, { 36.3f, -13.5f }, { 29.1f, -9.6f } }, -2.0f, 14.0f, 0.60f },
	{ { { -6.4f, 61.5f }, { -1.7f, 42.9f }, { 14.3f, 41.7f }, { 24.7f, 47.8f }, { 25.4f, 59.9f }, { 16.2f, 76.9f } }, -2.0f, 15.0f, 0.60f },
	{ { { -25.2f, 48.7f }, { -9.1f, 40.5f }, { -6.4f, 45.8f }, { -6.7f, 50.6f }, { -11.6f, 55.8f }, { -19.0f, 57.9f }, { -24.6f, 53.8f } }, -2.0f, 12.0f, 0.60f } };
const std::vector<Boulder> kPrg15 = {
	{ { { 67.3f, -65.0f }, { 71.5f, -69.6f }, { 81.1f, -75.1f }, { 93.7f, -68.1f }, { 100.6f, -58.7f }, { 104.0f, -44.7f }, { 101.4f, -36.9f }, { 85.3f, -28.3f }, { 79.9f, -29.1f }, { 68.7f, -37.7f } }, -2.0f, 25.0f, 0.68f, 2 },
	{ { { 53.1f, -66.2f }, { 58.4f, -70.4f }, { 68.7f, -67.3f }, { 65.3f, -56.4f }, { 54.1f, -58.7f } }, -2.0f, 8.0f, 0.60f },
	{ { { 30.1f, 44.9f }, { 32.4f, 16.0f }, { 51.5f, 9.8f }, { 66.9f, 25.4f }, { 70.2f, 36.3f }, { 69.2f, 53.4f }, { 63.8f, 59.7f }, { 53.8f, 62.8f }, { 38.5f, 59.7f } }, -2.0f, 17.0f, 0.75f, 2 },
	{ { { 6.7f, 19.2f }, { 10.6f, 9.0f }, { 21.6f, 2.0f }, { 39.3f, 1.2f }, { 50.8f, 9.0f }, { 47.7f, 16.0f }, { 30.1f, 44.9f }, { 9.4f, 29.3f } }, -2.0f, 14.0f, 0.70f },
	{ { { -36.7f, -46.3f }, { -24.4f, -61.8f }, { -2.9f, -75.9f }, { 23.2f, -77.1f }, { 38.5f, -74.3f }, { 52.3f, -57.2f }, { 59.5f, -38.5f }, { 54.6f, -24.5f }, { 43.9f, -16.7f }, { -4.4f, -13.6f }, { -13.7f, -15.1f }, { -33.6f, -32.2f } }, -2.0f, 32.0f, 0.75f, 3 },
	{ { { -73.0f, 7.5f }, { -72.2f, -18.2f }, { -61.2f, -34.6f }, { -47.4f, -37.4f }, { -30.5f, -29.1f }, { -15.5f, -12.0f }, { -11.8f, 33.2f }, { -19.8f, 47.2f }, { -32.1f, 57.3f }, { -42.8f, 55.8f }, { -52.0f, 50.3f }, { -62.7f, 34.7f } }, -2.0f, 28.0f, 0.72f, 3 },
	{ { { -107.2f, 30.1f }, { -95.7f, 21.5f }, { -68.9f, 24.9f }, { -63.5f, 33.2f }, { -66.1f, 46.4f }, { -71.2f, 51.1f }, { -93.4f, 54.2f }, { -100.3f, 52.6f }, { -105.7f, 44.1f } }, -2.0f, 19.0f, 0.72f, 2 },
	{ { { -59.7f, -59.5f }, { -52.0f, -64.2f }, { -36.2f, -61.1f }, { -35.4f, -52.5f }, { -40.0f, -42.5f }, { -54.3f, -43.1f }, { -59.2f, -50.2f } }, -2.0f, 11.0f, 0.65f } };
const std::vector<Boulder> kPrg18 = {
	{ { { 46.8f, 30.1f }, { 52.0f, 22.1f }, { 56.4f, 21.3f }, { 59.2f, 22.7f }, { 60.1f, 27.3f }, { 59.0f, 32.0f }, { 56.1f, 35.0f }, { 51.3f, 36.1f }, { 48.0f, 34.6f } }, -1.5f, 5.5f, 0.65f },
	{ { { 39.6f, 21.4f }, { 42.2f, 18.9f }, { 48.8f, 18.4f }, { 51.8f, 20.9f }, { 50.9f, 25.0f }, { 47.3f, 28.3f }, { 43.6f, 27.2f } }, -1.5f, 5.0f, 0.50f },
	{ { { 52.4f, 3.5f }, { 55.3f, 0.9f }, { 61.9f, 0.5f }, { 64.5f, 2.7f }, { 64.5f, 5.7f }, { 60.4f, 10.1f }, { 57.2f, 9.8f } }, -1.5f, 6.0f, 0.55f },
	{ { { 40.0f, 10.1f }, { 45.1f, 1.3f }, { 48.8f, 0.1f }, { 56.3f, 9.8f }, { 55.8f, 14.0f }, { 42.7f, 16.1f } }, -1.5f, 8.0f, 0.60f },
	{ { { 30.1f, -4.3f }, { 33.8f, -8.7f }, { 46.9f, -9.6f }, { 51.5f, -5.2f }, { 49.1f, 0.0f }, { 43.3f, 7.7f }, { 38.2f, 7.9f }, { 36.4f, 7.2f }, { 33.1f, 1.3f } }, -1.5f, 9.4f, 0.55f },
	{ { { -2.3f, 25.7f }, { 3.5f, 10.9f }, { 16.6f, 5.0f }, { 28.3f, 6.8f }, { 35.3f, 13.5f }, { 34.9f, 22.7f }, { 28.0f, 30.1f }, { 15.5f, 34.1f }, { 3.9f, 32.2f } }, -1.5f, 7.0f, 0.80f, 2 },
	{ { { 13.5f, -0.2f }, { 16.9f, -12.7f }, { 23.6f, -12.6f }, { 30.9f, -5.4f }, { 28.7f, -0.2f }, { 18.1f, 3.1f } }, -1.5f, 9.0f, 0.55f },
	{ { { 16.1f, -20.0f }, { 20.1f, -30.4f }, { 25.4f, -29.9f }, { 32.6f, -21.6f }, { 32.0f, -16.0f }, { 18.8f, -13.9f } }, -1.5f, 9.0f, 0.50f },
	{ { { -4.2f, 3.7f }, { 2.4f, -8.0f }, { 11.5f, -4.5f }, { 16.3f, 5.7f }, { 3.5f, 10.9f }, { -0.5f, 7.9f } }, -1.5f, 8.3f, 0.50f },
	{ { { -17.3f, 12.7f }, { -12.8f, 7.9f }, { -0.5f, 7.3f }, { 3.5f, 10.9f }, { -2.3f, 25.6f }, { -10.0f, 23.9f } }, -1.5f, 7.0f, 0.55f },
	{ { { -18.2f, -1.9f }, { -15.8f, -4.6f }, { -8.9f, -5.0f }, { -6.1f, -2.8f }, { -6.1f, 0.5f }, { -10.0f, 5.0f }, { -14.7f, 3.9f } }, -1.5f, 5.0f, 0.50f },
	{ { { -28.4f, -18.0f }, { -23.9f, -22.6f }, { -16.6f, -24.4f }, { -9.3f, -22.8f }, { -4.7f, -18.4f }, { -4.9f, -12.8f }, { -8.9f, -8.4f }, { -16.2f, -6.7f }, { -22.4f, -8.2f }, { -28.2f, -12.8f } }, -1.5f, 9.5f, 0.65f },
	{ { { -28.8f, 18.3f }, { -26.8f, 15.7f }, { -22.8f, 14.5f }, { -18.6f, 15.1f }, { -17.9f, 18.7f }, { -20.6f, 23.9f }, { -23.9f, 25.3f }, { -27.5f, 23.9f } }, -1.5f, 5.5f, 0.55f },
	{ { { -29.0f, 7.2f }, { -26.4f, 4.4f }, { -19.5f, 4.0f }, { -17.2f, 5.7f }, { -17.1f, 8.7f }, { -20.9f, 13.9f }, { -24.2f, 13.1f } }, -1.5f, 5.0f, 0.55f } };
const std::vector<Boulder> kPrg19 = {
	{ { { -3.0f, 5.5f }, { -2.3f, 3.6f }, { 0.8f, -1.1f }, { 3.6f, -1.1f }, { 5.6f, 0.4f }, { 7.2f, 3.6f }, { 6.1f, 7.2f }, { -0.1f, 10.5f }, { -2.1f, 9.3f } }, -0.8f, 5.1f, 0.70f },
	{ { { -8.7f, 5.6f }, { -8.3f, 3.6f }, { -7.3f, 2.6f }, { -4.8f, 1.9f }, { -2.2f, 3.3f }, { -2.2f, 9.7f }, { -4.8f, 9.1f } }, -0.8f, 3.6f, 0.60f },
	{ { { 0.9f, -3.7f }, { 1.3f, -5.3f }, { 3.4f, -6.0f }, { 6.0f, -5.9f }, { 6.8f, -4.9f }, { 6.4f, -2.5f }, { 4.4f, -1.9f }, { 1.3f, -2.4f } }, -0.8f, 2.4f, 0.60f },
	{ { { -2.9f, -8.9f }, { 0.7f, -10.9f }, { 2.2f, -10.6f }, { 2.5f, -9.1f }, { 1.7f, -7.1f }, { -1.1f, -5.7f }, { -2.4f, -7.9f } }, -0.8f, 3.0f, 0.60f },
	{ { { -5.0f, -5.7f }, { -4.0f, -8.2f }, { -2.8f, -8.9f }, { -1.1f, -6.0f }, { -1.5f, -4.5f }, { -2.9f, -3.2f }, { -4.5f, -3.9f } }, -0.8f, 2.2f, 0.55f },
	{ { { -10.1f, -3.0f }, { -9.9f, -4.3f }, { -7.6f, -5.1f }, { -6.0f, -3.6f }, { -4.8f, -0.8f }, { -5.7f, 0.2f }, { -7.3f, 0.7f }, { -9.3f, -1.0f } }, -0.8f, 2.5f, 0.60f } };
const std::vector<Boulder> kGrey1 = {
	{ { { 8.3f, -3.3f }, { 13.3f, -3.5f }, { 15.3f, 1.7f }, { 9.1f, 1.6f } }, -0.8f, 3.7f, 0.35f },
	{ { { 1.6f, 4.4f }, { 8.1f, 1.4f }, { 12.1f, 2.4f }, { 9.0f, 8.0f } }, -0.8f, 5.0f, 0.35f },
	{ { { -2.0f, -2.8f }, { 6.0f, -5.1f }, { 9.0f, 2.4f }, { 2.1f, 4.4f }, { 0.7f, 3.2f } }, -0.8f, 6.0f, 0.45f },
	{ { { -2.0f, -2.9f }, { -1.7f, -9.0f }, { 5.2f, -8.7f }, { 3.2f, -3.1f } }, -0.8f, 4.6f, 0.30f },
	{ { { -7.6f, 5.2f }, { -7.1f, 1.5f }, { -2.0f, -2.8f }, { 1.2f, 4.4f } }, -0.8f, 4.4f, 0.35f },
	{ { { -15.8f, -2.5f }, { -14.2f, -6.0f }, { -8.9f, -4.1f }, { -12.5f, -1.3f } }, -0.8f, 3.5f, 0.25f } };
const std::vector<Boulder> kBrown3 = {
	{ { { 2.8f, 4.8f }, { 5.7f, 1.7f }, { 9.5f, 5.5f }, { 5.0f, 6.6f } }, -0.8f, 2.3f, 0.30f },
	{ { { -5.3f, 3.6f }, { -2.6f, 0.5f }, { 2.3f, 4.2f }, { -1.0f, 8.1f } }, -0.8f, 3.6f, 0.40f },
	{ { { -5.7f, 0.0f }, { -4.4f, -5.8f }, { 2.9f, -1.3f }, { 3.3f, 2.4f } }, -0.8f, 4.9f, 0.35f },
	{ { { -13.3f, -2.2f }, { -10.5f, -3.1f }, { -5.8f, -0.1f }, { -10.3f, 3.3f } }, -0.8f, 4.8f, 0.25f },
	{ { { -17.1f, 6.2f }, { -16.4f, -1.2f }, { -13.0f, -0.9f }, { -10.7f, 1.2f }, { -11.4f, 5.4f } }, -0.8f, 5.3f, 0.45f },
	{ { { -25.0f, -3.0f }, { -21.8f, -8.5f }, { -14.5f, -5.0f }, { -17.9f, 2.6f } }, -0.8f, 6.1f, 0.50f },
	{ { { -28.7f, -5.7f }, { -24.5f, -5.7f }, { -25.5f, -1.4f }, { -28.7f, -3.2f } }, -0.8f, 3.2f, 0.30f } };
const std::vector<Boulder> kGrey4 = {
	{ { { 8.8f, 0.2f }, { 9.5f, -3.4f }, { 12.6f, -1.2f }, { 12.8f, 1.2f } }, -0.8f, 3.8f, 0.25f },
	{ { { 2.4f, -1.4f }, { 5.2f, -2.4f }, { 8.7f, 0.4f }, { 5.2f, 3.9f } }, -0.8f, 4.6f, 0.30f },
	{ { { -4.2f, 3.1f }, { 1.5f, 2.1f }, { 4.6f, 6.9f }, { -2.2f, 9.5f } }, -0.8f, 5.3f, 0.40f },
	{ { { -6.9f, 0.0f }, { -3.8f, -7.3f }, { 3.0f, -2.8f }, { 0.4f, 3.4f } }, -0.8f, 7.2f, 0.50f },
	{ { { -7.4f, 2.7f }, { -4.0f, 2.3f }, { -4.1f, 7.4f }, { -7.1f, 7.3f } }, -0.8f, 2.7f, 0.35f },
	{ { { -12.6f, 0.8f }, { -10.0f, -3.2f }, { -5.2f, 1.2f }, { -8.3f, 5.3f } }, -0.8f, 3.8f, 0.45f } };
const std::vector<Boulder> kWhite10 = {
	{ { { -1.4f, -2.8f }, { -1.2f, -5.2f }, { 0.3f, -8.6f }, { 5.5f, -9.1f }, { 11.2f, -7.1f }, { 11.4f, -4.4f }, { 6.4f, -1.0f }, { 1.7f, 0.5f } }, -0.8f, 5.7f, 0.60f },
	{ { { 0.5f, 3.2f }, { 3.6f, 0.8f }, { 5.8f, 0.7f }, { 7.0f, 3.7f }, { 4.2f, 6.4f }, { 1.5f, 5.9f } }, -0.8f, 3.9f, 0.60f },
	{ { { -12.2f, 0.1f }, { -10.2f, -1.0f }, { -7.9f, 0.8f }, { -8.3f, 2.3f }, { -9.9f, 3.1f }, { -11.8f, 2.0f } }, -0.8f, 3.7f, 0.45f } };
const std::vector<Boulder> kWhite9 = {
	{ { { 1.6f, -1.5f }, { 2.9f, -6.2f }, { 4.9f, -7.9f }, { 8.4f, -8.0f }, { 11.2f, -5.3f }, { 11.4f, -2.7f }, { 9.3f, 0.1f }, { 4.7f, 1.7f } }, -0.8f, 6.2f, 0.60f },
	{ { { 3.4f, 4.3f }, { 8.7f, 2.0f }, { 10.0f, 5.0f }, { 7.2f, 7.6f }, { 4.5f, 7.0f } }, -0.8f, 5.6f, 0.55f },
	{ { { -10.7f, 2.4f }, { -10.5f, -2.5f }, { -3.9f, -4.3f }, { 0.6f, -0.6f }, { 2.3f, 2.2f }, { 0.9f, 7.3f }, { -3.6f, 8.6f }, { -9.1f, 5.8f } }, -0.8f, 15.5f, 0.62f } };
const std::vector<Boulder> kWhite8 = {
	{ { { 10.1f, 7.4f }, { 20.9f, 0.7f }, { 22.9f, 5.7f }, { 16.4f, 12.7f }, { 11.7f, 11.8f } }, -1.5f, 5.5f, 0.60f },
	{ { { -0.9f, -4.1f }, { 1.8f, -12.7f }, { 8.7f, -13.3f }, { 12.7f, -10.1f }, { 13.4f, -5.7f }, { 10.0f, -1.6f }, { 3.5f, 0.6f } }, -1.5f, 6.5f, 0.65f },
	{ { { -23.2f, 0.2f }, { -22.2f, -8.7f }, { -10.5f, -11.6f }, { -5.3f, -7.6f }, { 1.3f, 0.8f }, { -1.4f, 9.5f }, { -10.0f, 13.0f }, { -18.7f, 8.7f } }, -1.5f, 16.9f, 0.60f } };
const std::vector<Boulder> kSnowLarge = {
	{ { { -12.7f, 9.3f }, { -5.8f, 3.2f }, { -0.9f, 7.3f }, { 1.9f, 10.5f }, { 3.4f, 14.7f }, { 1.9f, 16.6f }, { -6.7f, 17.9f } }, -2.8f, 8.0f, 0.40f },
	{ { { -2.3f, -1.8f }, { -0.6f, -17.2f }, { 12.9f, -17.9f }, { 15.5f, -8.2f }, { 15.0f, -2.9f }, { 9.9f, 1.4f } }, -2.8f, 20.7f, 0.88f },
	{ { { -15.5f, -8.7f }, { -8.6f, -15.9f }, { -2.5f, -11.7f }, { -2.5f, -6.5f }, { -5.5f, -2.9f }, { -9.8f, -2.5f } }, -2.8f, 21.9f, 0.22f } };
const std::vector<Boulder> kSnowMedium = {
	{ { { -6.2f, 2.9f }, { 0.2f, -4.3f }, { 13.6f, -4.1f }, { 13.3f, 1.3f }, { 3.0f, 13.3f }, { -1.1f, 13.6f } }, -1.4f, 7.4f, 0.60f },
	{ { { -13.6f, -7.1f }, { -10.2f, -13.1f }, { -5.8f, -13.7f }, { -2.3f, -11.6f }, { -1.2f, -7.7f }, { -8.0f, -0.1f } }, -1.4f, 6.6f, 0.60f },
	{ { { -12.6f, 5.7f }, { -7.8f, 3.5f }, { -5.5f, 6.9f }, { -7.0f, 9.8f }, { -8.8f, 10.8f }, { -11.3f, 10.0f } }, -1.4f, 4.0f, 0.50f } };
const std::vector<Boulder> kSnowSmall = {
	{ { { 6.6f, -5.3f }, { 11.7f, -15.5f }, { 19.8f, -12.4f }, { 21.0f, -6.6f }, { 19.0f, -1.7f }, { 14.3f, 0.0f } }, -2.4f, 6.8f, 0.60f },
	{ { { -7.9f, 11.9f }, { -6.4f, -4.8f }, { 5.9f, -5.0f }, { 11.7f, 2.5f }, { 11.1f, 10.5f }, { 5.5f, 15.5f } }, -2.4f, 11.5f, 0.72f },
	{ { { -21.0f, -4.3f }, { -17.1f, -9.6f }, { -12.8f, -9.5f }, { -9.7f, -6.8f }, { -9.5f, -3.3f }, { -14.7f, 1.1f } }, -2.4f, 8.5f, 0.50f } };
// (the original of this one is kept out of sight by the game, and so is ours)
const std::vector<Boulder> kPrg01 = {
	{ { { 14.0f, 4.0f }, { 9.0f, 17.0f }, { -4.0f, 21.0f }, { -16.0f, 13.0f }, { -17.0f, -3.0f }, { -6.0f, -11.0f }, { 8.0f, -8.0f } }, -2.0f, 11.4f, 0.75f, 2 },
	{ { { 48.0f, 18.0f }, { 42.0f, 29.0f }, { 29.0f, 28.0f }, { 25.0f, 17.0f }, { 34.0f, 9.0f }, { 45.0f, 10.0f } }, -2.0f, 8.2f, 0.65f },
	{ { { 34.0f, -18.0f }, { 28.0f, -7.0f }, { 17.0f, -11.0f }, { 16.0f, -24.0f }, { 27.0f, -29.0f } }, -2.0f, 7.0f, 0.60f },
	{ { { -20.0f, 33.0f }, { -28.0f, 42.0f }, { -42.0f, 39.0f }, { -46.9f, 27.0f }, { -36.0f, 18.0f }, { -24.0f, 22.0f } }, -2.0f, 9.3f, 0.65f, 2 },
	{ { { -23.0f, -20.0f }, { -29.0f, -9.0f }, { -41.0f, -12.0f }, { -43.0f, -26.0f }, { -31.0f, -31.0f } }, -2.0f, 6.6f, 0.60f },
	{ { { 6.0f, -40.0f }, { 0.0f, -32.0f }, { -11.0f, -35.0f }, { -14.0f, -46.0f }, { -5.0f, -52.5f }, { 4.0f, -49.0f } }, -2.0f, 7.4f, 0.60f },
	{ { { 9.0f, 35.0f }, { 4.0f, 41.0f }, { -4.0f, 38.0f }, { -3.0f, 30.0f }, { 5.0f, 28.0f } }, -2.0f, 4.0f, 0.50f },
	{ { { -20.0f, 3.0f }, { -24.0f, 9.0f }, { -32.0f, 7.0f }, { -31.0f, -1.0f }, { -24.0f, -3.0f } }, -2.0f, 4.4f, 0.50f } };
const Stony kFieldBrown = { { 0.60f, 0.555f, 0.465f, 0.95f, 0.0f, Earth, 0.52f, 0.475f, 0.365f, 0.02f }, { 0.36f, 0.33f, 0.26f }, false, 4.6f, true }, kGreyRock = { { 0.80f, 0.79f, 0.72f, 0.95f, 0.0f, Earth, 0.68f, 0.68f, 0.59f, 0.02f }, { 0.38f, 0.375f, 0.32f }, false, 2.4f }, kSandRock = { { 0.98f, 0.91f, 0.78f, 0.95f, 0.0f, Earth, 0.90f, 0.77f, 0.58f, 0.015f }, { 0.60f, 0.42f, 0.25f }, false, 2.2f },
	kPaleRock = { { 0.95f, 0.96f, 0.98f, 0.95f, 0.0f, Earth, 0.79f, 0.82f, 0.71f, 0.03f }, { 0.74f, 0.76f, 0.79f }, false, 3.2f }, kSnowyRock = { { 0.86f, 0.88f, 0.90f, 0.95f, 0.0f, Earth, 0.76f, 0.74f, 0.70f, 0.04f }, { 0.60f, 0.62f, 0.65f }, true, 3.6f };

// ---- Greek ruins ----------------------------------------------------------------------------------

const Tint kMarble = { 0.86f, 0.85f, 0.78f, 0.85f, 0.0f, Plaster }, kMossyMarble = { 0.80f, 0.815f, 0.77f, 0.9f, 0.0f, Earth, 0.66f, 0.70f, 0.60f, 0.045f }, kColdMarble = { 0.74f, 0.79f, 0.82f, 0.85f, 0.0f, Plaster }, kColdSpots = { 0.76f, 0.80f, 0.82f, 0.9f, 0.0f, Earth, 0.63f, 0.68f, 0.70f, 0.03f },
	kDebris = { 0.63f, 0.60f, 0.54f, 0.95f, 0.0f, Earth, 0.50f, 0.46f, 0.385f, 0.16f }, kDrystone = { 0.70f, 0.715f, 0.68f, 0.9f, 0.0f, Stone, 0.19f, 0.20f, 0.18f };

// How a column that lies or leans stands: its axis, and what is to the side.
struct Standing
{
	V3 foot, up, side, out;
	Standing(V3 from, V3 to, float turn = 0.0f) : foot(from), up(unit(to - from))
	{
		const V3 a = unit(cross(std::fabs(up.x) > 0.9f ? kUp : kFore, up)), b = cross(up, a);
		const float t = turn * 0.0174533f;
		side = a * std::cos(t) + b * std::sin(t);
		out = cross(up, side);
	}
	V3 at(float s, float o, float h) const { return foot + side * s + out * o + up * h; }
	Ring square(float half, float h) const { return { at(-half, -half, h), at(half, -half, h), at(half, half, h), at(-half, half, h) }; }
	Ring round(float r, float h, int n, float turn = 0.0f) const
	{
		Ring q;
		for (int i = 0; i < n; ++i)
		{
			const float a = 6.2831853f * (static_cast<float>(i) + turn) / static_cast<float>(n);
			q.push_back(at(r * std::cos(a), r * std::sin(a), h));
		}
		return q;
	}
};
Ring flipped(Ring r)
{
	std::reverse(r.begin(), r.end());
	return r;
}
// The shaft of a column, hollowed out all round, a little thinner above; drums: the joints between its
// stones; broken: its upper end is torn off aslant by so much.
void shaft(Builder &b, const Standing &s, float h0, float h1, float r0, float r1, int drums, float broken = 0.0f, int flutes = 14, int seed = 1)
{
	std::vector<Ring> rings;
	auto ring = [&](float h, float tear, float slim) {
		const float t = (h - h0) / (h1 - h0), r = (r0 + (r1 - r0) * std::pow(t, 1.4f)) * slim;
		Ring q;
		for (int i = 0; i < flutes * 2; ++i)
		{
			const float a = 3.1415927f * static_cast<float>(i) / static_cast<float>(flutes), k = r * ((i & 1) ? 0.86f : 1.0f);
			const float torn = tear * (0.5f * std::cos(a - 0.8f) - 0.5f + 0.22f * (any(seed, i / 2) - 0.5f));
			q.push_back(s.at(k * std::cos(a), k * std::sin(a), h + torn));
		}
		return q;
	};
	for (int d = 0; d < drums; ++d)
	{
		const float a = h0 + (h1 - h0) * static_cast<float>(d) / static_cast<float>(drums), e = h0 + (h1 - h0) * static_cast<float>(d + 1) / static_cast<float>(drums);
		const bool last = d + 1 == drums;
		if (d > 0)
			rings.push_back(ring(a + 0.06f, 0.0f, 1.0f));
		else
			rings.push_back(ring(a, 0.0f, 1.0f));
		rings.push_back(ring(last ? e : e - 0.08f, last ? broken : 0.0f, 1.0f));
		if (!last)
			rings.push_back(ring(e, 0.0f, 0.955f));
	}
	b.skin(rings, false, true, 0.35f);
}
// What it stands on: a square slab and two rolls.
void footing(Builder &b, const Standing &s, float half, float h, float r)
{
	b.block({ s.square(half, 0.0f), s.square(half, h * 0.5f), s.square(half * 0.95f, h * 0.56f) });
	b.skin({ s.round(half * 0.82f, h * 0.54f, 14), s.round(half * 0.92f, h * 0.64f, 14), s.round(half * 0.88f, h * 0.76f, 14), s.round(r * 1.12f, h * 0.82f, 14), s.round(r * 1.22f, h * 0.90f, 14), s.round(r * 1.02f, h * 1.02f, 14) }, false, false, 0.5f);
}
// Doric: a cushion and a square slab.
void capital(Builder &b, const Standing &s, float h, float tall, float r, float half)
{
	b.skin({ s.round(r * 0.98f, h, 14), s.round(r * 1.08f, h + tall * 0.12f, 14), s.round(half * 0.93f, h + tall * 0.50f, 14), s.round(half * 0.95f, h + tall * 0.56f, 14) }, false, true, 0.5f);
	b.block({ s.square(half, h + tall * 0.55f), s.square(half, h + tall * 0.94f), s.square(half * 0.95f, h + tall) });
}
// Corinthian: two rows of leaves round a bell, a slab with its corners drawn out.
void leafy(Builder &b, const Standing &s, float h, float tall, float r, float half)
{
	const Tint was = b.tint;
	b.tint = toned(was, 0.82f);
	b.skin({ s.round(r * 0.95f, h, 12), s.round(r * 1.12f, h + 0.12f, 12), s.round(r * 1.0f, h + 0.3f, 12), s.round(r * 1.02f, h + tall * 0.5f, 12), s.round(half * 0.95f, h + tall * 0.76f, 12) }, false, true, 0.5f);
	b.tint = was;
	for (int row = 0; row < 2; ++row)
		for (int i = 0; i < 6; ++i)
		{
			const float a = 6.2831853f * (static_cast<float>(i) + 0.5f * static_cast<float>(row)) / 6.0f, z = h + 0.25f + tall * 0.10f * static_cast<float>(row), up = tall * (row ? 0.62f : 0.36f), lean = row ? 1.45f : 1.35f;
			auto p = [&](float k, float d, float side) { return s.at(d * std::cos(a) - side * std::sin(a), d * std::sin(a) + side * std::cos(a), z + up * k); };
			const float w = r * 0.44f;
			++b.shape;
			b.face({ p(0.0f, r * 1.04f, -w), p(0.0f, r * 1.04f, w), p(0.72f, r * 1.22f, w * 1.1f), p(1.0f, r * lean, 0.0f), p(0.72f, r * 1.22f, -w * 1.1f) });
			b.face({ p(1.0f, r * lean, 0.0f), p(0.72f, r * 1.22f, w * 1.1f), p(0.66f, r * (lean + 0.24f), 0.0f) });
			b.face({ p(0.72f, r * 1.22f, -w * 1.1f), p(1.0f, r * lean, 0.0f), p(0.66f, r * (lean + 0.24f), 0.0f) });
		}
	auto slab = [&](float k, float z) {
		Ring q;
		for (int i = 0; i < 4; ++i)
		{
			const float x = (i == 0 || i == 3) ? -1.0f : 1.0f, y = i < 2 ? -1.0f : 1.0f;
			const V3 c = s.at(x * half * k, y * half * k, z), n = s.at((i == 0 ? 0.0f : i == 1 ? 0.8f : i == 2 ? 0.0f : -0.8f) * half * k, (i == 0 ? -0.8f : i == 1 ? 0.0f : i == 2 ? 0.8f : 0.0f) * half * k, z);
			q.push_back(c);
			q.push_back(n);
		}
		return q;
	};
	b.block({ slab(1.0f, h + tall * 0.76f), slab(1.12f, h + tall * 0.88f), slab(1.12f, h + tall) });
}
// A long stone laid across columns, in steps to both sides. torn0, torn1: how ragged its ends are.
void lintel(Builder &b, V3 from, V3 to, V3 up, float w, float h, float torn0, float torn1, int seed, bool steps = true)
{
	const V3 d = unit(to - from), side = unit(cross(up, d));
	up = cross(d, side);
	const float a = w * 0.5f;
	Line half = steps ? Line{ { 0.90f, 0.0f }, { 0.90f, 0.30f }, { 0.94f, 0.32f }, { 0.94f, 0.62f }, { 0.98f, 0.66f }, { 0.98f, 0.78f }, { 1.10f, 0.86f }, { 1.10f, 1.0f } } : Line{ { 1.0f, 0.0f }, { 1.0f, 0.5f }, { 0.98f, 0.97f }, { 0.92f, 1.0f } };
	Line section = half;
	for (size_t i = half.size(); i-- > 0u;)
		section.push_back({ -half[i].x, half[i].y });
	auto ring = [&](V3 o, float torn, float sign, int salt) {
		Ring q;
		for (size_t i = 0; i < section.size(); ++i)
			q.push_back(o + side * (section[i].x * a) + up * (section[i].y * h) + d * (sign * torn * (any(seed, salt + static_cast<int>(i)) + 0.5f * section[i].y)));
		return q;
	};
	b.block({ ring(from, torn0, 1.0f, 0), ring(to, torn1, -1.0f, 40) });
}
// Broken stones lying about: a few kinds, each in many places.
void strewn(Builder &b, const std::vector<V3> &heaps, int each, int seed, Tint stone, float size = 1.0f) // heaps: x, y, how far round
{
	b.tint = stone;
	const int kinds = 5;
	for (int k = 0; k < kinds; ++k)
	{
		b.stamps.clear();
		int n = 0;
		for (V3 h : heaps)
			for (int i = 0; i < each; ++i, ++n)
				if (n % kinds == k)
				{
					const float a = any(seed, n * 3, 0.0f, 6.28f), r = h.z * std::sqrt(any(seed, n * 3 + 1));
					b.stamps.push_back({ b.part, b.turnedTo({ h.x + r * std::cos(a), h.y + r * std::sin(a), any(seed, n * 3 + 2, -0.35f, 0.05f) * size }) });
				}
		if (b.stamps.empty())
			continue;
		const float s = size * (0.55f + 0.22f * static_cast<float>(k)), t = 0.6f * static_cast<float>(k);
		Line plan;
		const int corners = 4 + k % 3;
		for (int i = 0; i < corners; ++i)
		{
			const float a = t + 6.2831853f * (static_cast<float>(i) + any(seed + k, i, -0.25f, 0.25f)) / static_cast<float>(corners);
			plan.push_back({ s * std::cos(a) * any(seed + k, i + 9, 0.8f, 1.25f), s * std::sin(a) });
		}
		b.plate(plan, -0.3f, s * any(seed, 700 + k, 0.7f, 1.2f), 0.0f, s * 0.22f);
	}
	b.use(stone);
}
// Trodden ground with crumbs of stone, ragged at its rim, hardly higher than what is round it.
void patch(Builder &b, V3 at, float rx, float ry, float turn, int seed, float z = 0.22f, Tint soil = kDebris)
{
	b.tint = soil;
	Line plan;
	const float c = std::cos(turn * 0.0174533f), s = std::sin(turn * 0.0174533f);
	for (int i = 0; i < 14; ++i)
	{
		const float a = 6.2831853f * static_cast<float>(i) / 14.0f, k = any(seed, i, 0.78f, 1.08f), x = rx * k * std::cos(a), y = ry * k * std::sin(a);
		plan.push_back({ at.x + x * c - y * s, at.y + x * s + y * c });
	}
	b.plate(plan, -0.35f, z + at.z, 0.0f, 0.5f);
}

// A corner of a temple still up, its broken neighbours round it.
void ruinCorner(Builder &b)
{
	b.metre = 0.11f;
	b.on("GROUND", "PLANE01", "PLANE01");
	patch(b, { 13.0f, 14.0f, 0.0f }, 8.5f, 10.5f, 10.0f, 1);
	patch(b, { -2.0f, 17.0f, 0.03f }, 14.0f, 4.5f, 12.0f, 2);
	patch(b, { 0.0f, -8.0f, 0.06f }, 13.0f, 9.0f, 30.0f, 3);
	patch(b, { -21.0f, -8.0f, 0.02f }, 4.0f, 14.0f, 4.0f, 4);
	patch(b, { 19.5f, -17.0f, 0.04f }, 5.5f, 8.0f, 0.0f, 5);
	strewn(b, { { 12.0f, 13.0f, 8.0f }, { -2.0f, 16.0f, 7.0f }, { 1.0f, -8.0f, 10.0f }, { -21.0f, -8.0f, 6.0f }, { -20.5f, 2.0f, 4.0f }, { 19.0f, -17.0f, 5.0f } }, 9, 31, kMossyMarble);
	b.on("RUIN", "CYLINDER02");
	b.use(kMossyMarble);
	const V3 stands[3] = { { -11.6f, -16.4f, 0.0f }, { 8.8f, -16.4f, 0.0f }, { -11.6f, 1.6f, 0.0f } };
	b.stamps = { { b.part }, { b.part, stands[1] - stands[0] }, { b.part, stands[2] - stands[0] } };
	const Standing s(stands[0], stands[0] + kUp);
	footing(b, s, 3.3f, 2.9f, 2.2f);
	b.tint = kMarble;
	shaft(b, s, 2.7f, 22.2f, 2.2f, 1.75f, 5);
	b.tint = kMossyMarble;
	capital(b, s, 22.2f, 2.0f, 1.75f, 2.9f);
	b.use(kMossyMarble);
	lintel(b, { 20.6f, -17.4f, 24.2f }, { -7.5f, -17.4f, 24.2f }, kUp, 7.4f, 2.8f, 1.8f, 0.0f, 5);
	lintel(b, { -11.9f, 9.0f, 24.2f }, { -12.3f, -21.4f, 24.2f }, kUp, 7.6f, 2.8f, 2.2f, 0.2f, 6);
	// One broken off, one fallen with its footing, the stone it carried below it.
	const Standing stump({ -15.9f, 19.6f, 0.0f }, { -15.9f, 19.6f, 1.0f }, 26.0f);
	footing(b, stump, 3.3f, 2.9f, 2.2f);
	b.tint = kMarble;
	shaft(b, stump, 2.7f, 20.2f, 2.2f, 1.8f, 4, 5.0f, 14, 8);
	b.tint = kMossyMarble;
	lintel(b, { 12.6f, -4.4f, 1.2f }, { 0.2f, 11.0f, 0.1f }, { 0.22f, -0.1f, 1.0f }, 6.8f, 2.9f, 1.6f, 2.4f, 7);
	const Standing down({ 19.4f, 22.9f, 3.4f }, { 11.1f, 3.6f, 5.2f }, 8.0f);
	footing(b, down, 3.3f, 2.9f, 2.2f);
	b.tint = kMarble;
	shaft(b, down, 2.7f, 20.0f, 2.2f, 1.85f, 4, 2.6f, 14, 9);
	// Drums rolled off it.
	for (const auto &[p, q] : { std::pair{ V3{ -5.0f, 14.0f, 1.6f }, V3{ -8.2f, 16.6f, 1.5f } }, std::pair{ V3{ 3.0f, -7.0f, 1.5f }, V3{ 6.0f, -9.5f, 1.5f } } })
	{
		const Standing drum(p, q);
		shaft(b, drum, 0.0f, 3.6f, 1.8f, 1.8f, 1, 0.9f, 14, 11);
		b.face(flipped(drum.round(1.6f, 0.0f, 14)));
	}
}

// People in procession, half standing out of the stone: a head, a long garment, an arm stretched out, legs striding.
void procession(Builder &b, V3 from, V3 to, V3 out, float h, int n)
{
	const V3 d = to - from, right = unit(cross(kUp, out));
	const float w = std::sqrt(dot(d, d)) / static_cast<float>(n);
	for (int kind = 0; kind < 3; ++kind)
	{
		b.stamps.clear();
		int first = -1;
		for (int i = 0; i < n; ++i)
			if ((i * 2) % 3 == kind)
			{
				if (first < 0)
					first = i;
				b.stamps.push_back({ b.part, b.turnedTo(d * (static_cast<float>(i - first) / static_cast<float>(n))) });
			}
		if (first < 0)
			continue;
		const V3 o = from + d * ((static_cast<float>(first) + 0.5f) / static_cast<float>(n));
		const float s = kind == 1 ? -1.0f : 1.0f;
		auto on = [&](Line l, float depth) {
			for (P2 &p : l)
				p = { p.x * s * std::min(w * 0.95f, h * 0.62f), p.y * h };
			if (s < 0.0f)
				std::reverse(l.begin(), l.end());
			b.plaque(o, right, kUp, l, depth, 0.05f);
		};
		on({ { -0.08f, 0.80f }, { 0.08f, 0.80f }, { 0.12f, 0.89f }, { 0.06f, 0.98f }, { -0.07f, 0.98f }, { -0.11f, 0.88f } }, 0.34f);
		on({ { -0.22f, 0.32f }, { 0.20f, 0.30f }, { 0.17f, 0.55f }, { 0.20f, 0.76f }, { 0.0f, 0.82f }, { -0.20f, 0.76f }, { -0.16f, 0.55f } }, 0.30f);
		if (kind == 2) // on horseback
		{
			on({ { -0.42f, 0.0f }, { -0.34f, 0.0f }, { -0.28f, 0.20f }, { 0.20f, 0.20f }, { 0.34f, 0.02f }, { 0.42f, 0.04f }, { 0.34f, 0.32f }, { 0.50f, 0.52f }, { 0.44f, 0.64f }, { 0.30f, 0.58f }, { 0.16f, 0.42f }, { -0.40f, 0.42f } }, 0.22f);
			continue;
		}
		on({ { -0.30f, 0.0f }, { -0.14f, 0.0f }, { -0.02f, 0.33f }, { -0.20f, 0.33f } }, 0.20f);
		on({ { 0.14f, 0.0f }, { 0.32f, 0.0f }, { 0.20f, 0.32f }, { 0.02f, 0.32f } }, 0.26f);
		on({ { 0.12f, 0.62f }, { 0.46f, kind ? 0.78f : 0.50f }, { 0.46f, kind ? 0.86f : 0.58f }, { 0.12f, 0.74f } }, 0.18f);
	}
	b.use(b.tint);
}

// Slender columns under a frieze, one leaning on the rest.
void ruinFrieze(Builder &b)
{
	b.metre = 0.11f;
	b.on("GROUND", "PLANE01", "PLANE01");
	patch(b, { 8.0f, -3.0f, 0.0f }, 5.0f, 11.0f, 6.0f, 21);
	patch(b, { -1.0f, -1.0f, 0.04f }, 6.5f, 11.0f, 20.0f, 22);
	patch(b, { -8.0f, 12.0f, 0.02f }, 5.5f, 7.0f, 30.0f, 23);
	patch(b, { 2.0f, 17.0f, 0.05f }, 8.0f, 2.6f, 8.0f, 24);
	strewn(b, { { 7.5f, -3.0f, 6.0f }, { -1.0f, -1.0f, 6.0f }, { -8.0f, 11.0f, 5.0f }, { 3.0f, 16.0f, 4.0f } }, 9, 41, kColdSpots, 0.8f);
	b.on("RUIN", "CYLINDER02");
	b.use(kColdSpots);
	const V3 stands[3] = { { -8.5f, -12.6f, 0.0f }, { 5.6f, -12.6f, 0.0f }, { -8.5f, 1.8f, 0.0f } };
	const Standing s(stands[0], stands[0] + kUp), leans({ 0.6f, 16.4f, -0.6f }, { -6.9f, 3.4f, 25.0f }, 12.0f);
	auto column = [&](const Standing &at, float h) {
		b.tint = kColdSpots;
		b.block({ at.square(2.5f, -0.6f), at.square(2.45f, 1.6f), at.square(2.05f, 3.4f) });
		b.skin({ at.round(1.9f, 3.3f, 14), at.round(2.05f, 3.65f, 14), at.round(1.62f, 4.1f, 14), at.round(1.74f, 4.35f, 14), at.round(1.5f, 4.7f, 14) }, false, false, 0.5f);
		b.tint = kColdMarble;
		shaft(b, at, 4.6f, h - 3.9f, 1.5f, 1.25f, 1, 0.0f, 12);
		leafy(b, at, h - 3.9f, 3.9f, 1.25f, 1.75f);
	};
	b.stamps = { { b.part }, { b.part, stands[1] - stands[0] }, { b.part, stands[2] - stands[0] } };
	column(s, 27.4f);
	b.use(kColdMarble);
	column(leans, 27.8f);
	// The frieze: a stone on edge, a border round people carved in it.
	auto frieze = [&](V3 from, V3 to, int n, int seed) {
		b.use(kColdMarble);
		const V3 d = unit(to - from), side = unit(cross(kUp, d));
		const float w = 1.45f, h = 4.9f, end0 = any(seed, 1, 0.2f, 0.9f);
		b.block({ { from - side * w + d * end0, from + side * w, from + side * w + kUp * h + d * 0.5f, from - side * w + kUp * h }, { to - side * w, to + side * w, to + side * w + kUp * h, to - side * w + kUp * h } });
		for (float f : { -1.0f, 1.0f })
		{
			const V3 out = side * f, r = unit(cross(kUp, out)), m = (from + to) * 0.5f + out * w + kUp * (h * 0.5f);
			const float l = std::sqrt(dot(to - from, to - from)) - 1.6f;
			b.tint = kColdMarble;
			b.plaque(m + kUp * (h * 0.44f), r, kUp, l + 1.0f, h * 0.12f, 0.5f, 0.12f);
			b.plaque(m - kUp * (h * 0.44f), r, kUp, l + 1.0f, h * 0.12f, 0.42f, 0.1f);
			b.tint = toned(kColdMarble, 0.78f);
			b.plaque(m, r, kUp, l, h * 0.76f, 0.03f);
			b.tint = kColdMarble;
			procession(b, m - r * (l * 0.5f) - kUp * (h * 0.38f) + out * 0.03f, m + r * (l * 0.5f) - kUp * (h * 0.38f) + out * 0.03f, out, h * 0.75f, n);
		}
	};
	frieze({ 12.4f, -13.0f, 27.4f }, { -6.7f, -13.0f, 27.4f }, 8, 3);
	frieze({ -8.6f, 9.4f, 27.4f }, { -8.6f, -14.4f, 27.4f }, 10, 4);
	auto slab = [&](const Standing &at, float half) {
		b.tint = kColdSpots;
		b.block({ at.square(half * 0.82f, 0.0f), at.square(half * 0.86f, 0.45f), at.square(half * 0.95f, 0.7f), at.square(half, 0.95f), at.square(half, 1.75f), at.square(half * 0.97f, 1.9f) });
	};
	slab(Standing({ -8.9f, -13.4f, 32.2f }, { -8.9f, -13.4f, 33.0f }), 3.7f);
	slab(Standing({ 12.7f, 7.2f, 0.4f }, { 11.9f, 7.7f, 1.7f }, 28.0f), 3.6f);
}

// A dry stone wall, its top uneven. up: how high it stands at so many places along it, 0..1.
void drystone(Builder &b, V3 from, V3 to, float thick, const Line &up, int seed)
{
	const V3 d = to - from, n = unit(cross(kUp, d));
	std::vector<Ring> rings;
	for (size_t i = 0; i < up.size(); ++i)
	{
		const V3 o = from + d * up[i].x;
		const float w = thick * 0.5f, h = up[i].y, lean = std::min(h * 0.03f, 0.4f) + any(seed, static_cast<int>(i), 0.0f, 0.25f);
		rings.push_back({ o - n * (w * 1.08f) - kUp * 0.8f, o + n * (w * 1.08f) - kUp * 0.8f, o + n * (w - lean) + kUp * h, o - n * (w - lean) + kUp * (h - any(seed, 50 + static_cast<int>(i), 0.0f, 0.4f)) });
	}
	b.tint = kDrystone;
	b.block(rings);
}
// The foundations of a hall: low walls, a gable with its doorway, columns on the walls.
void ruinHall(Builder &b)
{
	b.metre = 0.11f;
	const Tint warm = { 0.84f, 0.80f, 0.76f, 0.85f, 0.0f, Plaster };
	b.on("GROUND", "PLANE02", "PLANE02");
	const float z = 0.75f;
	patch(b, { -2.0f, 33.0f, z }, 17.0f, 9.0f, 8.0f, 51);
	patch(b, { 12.0f, 25.0f, z }, 5.0f, 12.0f, 0.0f, 52);
	patch(b, { 8.0f, -16.0f, z }, 9.0f, 16.0f, 10.0f, 53);
	patch(b, { -9.0f, -14.0f, z }, 6.0f, 15.0f, -8.0f, 54);
	patch(b, { 2.0f, 57.0f, z }, 20.0f, 7.0f, 5.0f, 55);
	patch(b, { 26.5f, -17.0f, z }, 5.5f, 23.0f, 0.0f, 56);
	patch(b, { -29.5f, 38.0f, z }, 4.5f, 18.0f, 0.0f, 57);
	strewn(b, { { -2.0f, 33.0f, 10.0f }, { 12.0f, 24.0f, 7.0f }, { 7.0f, -16.0f, 10.0f }, { -9.0f, -14.0f, 8.0f }, { 2.0f, 56.0f, 9.0f }, { 26.0f, -18.0f, 8.0f }, { -29.0f, 38.0f, 6.0f }, { 0.0f, -29.0f, 7.0f } }, 11, 61, toned(kMossyMarble, 0.85f));
	b.on("RUIN", "PLANE01");
	b.use(kDrystone);
	const Line low = { { 0.0f, 3.6f }, { 0.2f, 3.9f }, { 0.42f, 3.4f }, { 0.65f, 3.8f }, { 0.82f, 3.5f }, { 1.0f, 3.7f } };
	drystone(b, { 21.6f, 44.8f, 0.0f }, { -21.4f, 44.8f, 0.0f }, 5.8f, low, 1);
	drystone(b, { -24.3f, 47.7f, 0.0f }, { -24.3f, -40.3f, 0.0f }, 5.6f, { { 0.0f, 3.5f }, { 0.12f, 3.8f }, { 0.25f, 3.4f }, { 0.38f, 3.9f }, { 0.5f, 3.3f }, { 0.63f, 3.8f }, { 0.76f, 3.5f }, { 0.88f, 3.9f }, { 1.0f, 3.7f } }, 2);
	drystone(b, { 19.2f, 41.8f, 0.0f }, { 19.2f, 17.0f, 0.0f }, 5.2f, { { 0.0f, 3.6f }, { 0.4f, 3.8f }, { 0.8f, 3.6f }, { 0.92f, 2.8f }, { 1.0f, 1.2f } }, 3);
	drystone(b, { 19.2f, 1.6f, 0.0f }, { 19.2f, -34.2f, 0.0f }, 5.2f, { { 0.0f, 1.0f }, { 0.07f, 2.6f }, { 0.2f, 3.6f }, { 0.5f, 3.4f }, { 0.75f, 3.8f }, { 1.0f, 3.6f } }, 4);
	// The gable: broken off to one side, a doorway in it whose beam still holds.
	drystone(b, { 21.8f, -37.2f, 0.0f }, { 1.6f, -37.2f, 0.0f }, 5.4f, { { 0.0f, 3.6f }, { 0.12f, 6.4f }, { 0.24f, 11.4f }, { 0.5f, 11.0f }, { 0.75f, 11.6f }, { 1.0f, 11.2f } }, 5);
	drystone(b, { -5.6f, -37.2f, 0.0f }, { -21.4f, -37.2f, 0.0f }, 5.4f, { { 0.0f, 12.0f }, { 0.2f, 12.8f }, { 0.45f, 13.4f }, { 0.7f, 13.3f }, { 0.78f, 9.6f }, { 0.9f, 6.2f }, { 1.0f, 3.8f } }, 6);
	b.use(kMossyMarble);
	lintel(b, { 0.4f, -37.2f, 8.6f }, { -7.4f, -37.2f, 8.9f }, kUp, 5.0f, 2.2f, 1.0f, 0.4f, 9, false);
	b.tint = kDrystone;
	b.block({ { { -1.8f, -39.6f, 10.8f }, { -1.2f, -34.8f, 10.8f }, { -5.8f, -34.7f, 10.9f }, { -5.8f, -39.7f, 10.9f } }, { { -3.4f, -39.4f, 12.6f }, { -3.0f, -35.0f, 12.4f }, { -5.8f, -35.0f, 12.9f }, { -5.8f, -39.4f, 12.9f } } });
	// Columns.
	const V3 stands[3] = { { 19.8f, 37.8f, 3.5f }, { 19.8f, 22.8f, 3.5f }, { -1.0f, 45.2f, 3.5f } };
	b.stamps = { { b.part }, { b.part, stands[1] - stands[0] }, { b.part, stands[2] - stands[0] } };
	const Standing s(stands[0], stands[0] + kUp);
	b.tint = warm;
	footing(b, s, 2.5f, 2.2f, 1.65f);
	shaft(b, s, 2.0f, 21.4f, 1.65f, 1.3f, 5);
	capital(b, s, 21.4f, 1.7f, 1.3f, 2.4f);
	b.use(warm);
	const Standing stump({ 19.4f, -11.8f, 3.4f }, { 19.4f, -11.8f, 4.0f });
	footing(b, stump, 2.5f, 2.2f, 1.65f);
	shaft(b, stump, 2.0f, 15.0f, 1.65f, 1.4f, 3, 3.6f, 14, 5);
	const Standing down({ 1.5f, 24.5f, 2.3f }, { -9.5f, 28.0f, 2.2f });
	shaft(b, down, 0.0f, 11.5f, 1.5f, 1.3f, 3, 2.5f, 14, 6);
	b.face(flipped(down.round(1.4f, 0.0f, 14)));
}

bool within(const Line &plan, P2 p)
{
	bool in = false;
	for (size_t i = 0; i < plan.size(); ++i)
	{
		const P2 a = plan[i], c = plan[(i + 1u) % plan.size()];
		if ((a.y > p.y) != (c.y > p.y) && p.x < a.x + (c.x - a.x) * (p.y - a.y) / (c.y - a.y))
			in = !in;
	}
	return in;
}
// Cut slabs laid on a floor of that plan, no two quite as high.
void paved(Builder &b, const Line &plan, float z, float size, int seed, Tint stone)
{
	P2 lo = { 1e9f, 1e9f }, hi = { -1e9f, -1e9f };
	for (P2 p : plan)
		lo = { std::min(lo.x, p.x), std::min(lo.y, p.y) }, hi = { std::max(hi.x, p.x), std::max(hi.y, p.y) };
	int row = 0;
	for (float x = lo.x; x < hi.x - 0.5f; x += size, ++row)
		for (float y = lo.y - size * ((row & 1) ? 0.6f : 0.0f); y < hi.y; y += size * 1.2f)
		{
			const float x1 = std::min(x + size, hi.x), y0 = std::max(y, lo.y), y1 = std::min(y + size * 1.2f, hi.y);
			const int id = static_cast<int>(x * 7.0f) + static_cast<int>(y * 31.0f);
			if (y1 - y0 < 0.6f || !within(plan, { (x + x1) * 0.5f, (y0 + y1) * 0.5f }) || any(seed, id) < 0.05f)
				continue;
			b.tint = toned(stone, any(seed, id + 1, 0.86f, 1.1f));
			const float g = 0.09f, top = z + any(seed, id + 2, -0.16f, 0.12f), t = any(seed, id + 3, -0.09f, 0.09f);
			b.block({ { { x + g, y0 + g, z - 0.8f }, { x1 - g, y0 + g, z - 0.8f }, { x1 - g, y1 - g, z - 0.8f }, { x + g, y1 - g, z - 0.8f } }, { { x + g, y0 + g, top - 0.15f }, { x1 - g, y0 + g, top - 0.15f + t }, { x1 - g, y1 - g, top - 0.15f }, { x + g, y1 - g, top - 0.15f - t } },
				{ { x + g + 0.15f, y0 + g + 0.15f, top }, { x1 - g - 0.15f, y0 + g + 0.15f, top + t }, { x1 - g - 0.15f, y1 - g - 0.15f, top }, { x + g + 0.15f, y1 - g - 0.15f, top - t } } }, false);
		}
}
// One great column on what is left of the steps.
void ruinSteps(Builder &b)
{
	b.metre = 0.11f;
	const Tint slabs = { 0.78f, 0.81f, 0.74f, 0.9f, 0.0f, Earth, 0.58f, 0.64f, 0.50f, 0.05f }, under = { 0.40f, 0.41f, 0.35f, 0.95f, 0.0f, Stone, 0.16f, 0.17f, 0.13f }, side = { 0.70f, 0.72f, 0.64f, 0.9f, 0.0f, Concrete };
	b.on("GROUND", "PLANE02", "PLANE02");
	patch(b, { 16.5f, 0.0f, 1.2f }, 6.5f, 7.5f, 0.0f, 71);
	patch(b, { 7.0f, 7.0f, 1.3f }, 7.5f, 10.0f, 25.0f, 72);
	patch(b, { 1.0f, -18.5f, 1.2f }, 9.5f, 4.0f, 0.0f, 73);
	patch(b, { -18.5f, 3.0f, 1.1f }, 4.0f, 9.0f, 0.0f, 74);
	patch(b, { 11.0f, 17.5f, 1.1f }, 9.0f, 5.0f, 20.0f, 75);
	strewn(b, { { 16.0f, 0.0f, 5.0f }, { 8.0f, 6.0f, 6.0f }, { 11.0f, 17.0f, 6.0f }, { -18.0f, 3.0f, 5.0f } }, 12, 71, toned(kMossyMarble, 0.9f), 0.8f);
	b.on("RUIN", "BOX01");
	b.use(under);
	const Line low = { { 13.9f, -15.4f }, { 13.9f, -4.4f }, { 7.1f, -4.4f }, { 7.1f, -0.4f }, { -0.8f, -0.4f }, { -0.8f, 14.8f }, { -11.2f, 14.8f }, { -11.2f, 9.6f }, { -15.2f, 9.6f }, { -15.2f, -15.4f } };
	const Line high = { { 5.2f, -13.3f }, { 5.2f, -5.6f }, { 0.4f, -5.6f }, { 0.4f, -3.6f }, { -4.6f, -3.6f }, { -4.6f, 6.6f }, { -13.2f, 6.6f }, { -13.2f, -13.3f } };
	b.tint = side;
	b.plate(grown(low, -0.12f), 0.0f, 3.2f);
	paved(b, low, 3.7f, 3.4f, 5, slabs);
	b.tint = side;
	b.plate(grown(high, -0.12f), 3.0f, 5.4f);
	paved(b, high, 5.9f, 3.1f, 6, slabs);
	const V3 c = { -8.0f, -8.4f, 0.0f };
	b.tint = side;
	b.box(c.x - 4.4f, c.x + 4.4f, c.y - 4.4f, c.y + 4.4f, 5.6f, 7.7f, 0.2f);
	const Standing s(c + kUp * 7.6f, c + kUp * 9.0f);
	b.tint = kMossyMarble;
	footing(b, s, 3.7f, 3.0f, 2.35f);
	b.tint = kMarble;
	shaft(b, s, 2.8f, 22.7f, 2.35f, 1.85f, 6, 1.6f, 16, 3);
	// The other lies over the steps, its capital still on it.
	const Standing down({ 2.0f, -3.4f, 6.2f }, { 4.9f, 13.4f, 3.0f }, 24.0f);
	shaft(b, down, 0.0f, 15.6f, 1.75f, 1.95f, 4, 0.0f, 14, 4);
	b.face(flipped(down.round(1.5f, 0.05f, 14)));
	b.tint = kMossyMarble;
	capital(b, down, 15.6f, 2.4f, 1.95f, 3.3f);
	b.tint = slabs; // slabs come loose
	b.aim({ 9.6f, -2.0f, 2.2f }, 14.0f, 20.0f, 6.0f);
	b.box(-1.6f, 1.6f, -1.9f, 1.9f, -0.4f, 0.4f, 0.12f);
	b.aim({ 3.4f, 4.0f, 1.9f }, -8.0f, 50.0f, 10.0f);
	b.box(-1.5f, 1.5f, -1.7f, 1.7f, -0.4f, 0.4f, 0.12f);
	b.level();
}

// ---- The amphitheatre -----------------------------------------------------------------------------

// Seats cut in a slope: rows round a stage, a broad walk above them held by a wall, broken through in one place.
void amphitheatre(Builder &b)
{
	b.metre = 0.034f; // (its ashlar is large)
	const Tint seat = { 0.82f, 0.775f, 0.71f, 0.9f, 0.0f, Earth, 0.74f, 0.69f, 0.62f, 0.5f }, ashlar = { 0.87f, 0.85f, 0.75f, 0.88f, 0.0f, Brick, 0.42f, 0.41f, 0.34f }, dark = { 0.43f, 0.385f, 0.35f, 0.92f, 0.0f, Brick, 0.25f, 0.22f, 0.20f }, pale = { 0.88f, 0.86f, 0.77f, 0.88f, 0.0f, Plaster };
	b.on("SEATS", "GRKAMP");
	const float cx = 60.0f, r0 = 20.0f, r1 = 108.0f;
	const int rows = 14, bays = 16;
	const float tread = (r1 - r0) / static_cast<float>(rows), rise = 3.55f;
	// How far round a row reaches: to a straight side that runs from the stage to the back.
	auto reach = [&](float r) {
		const float ax = 0.0f, ay = 29.0f, dx = -64.0f / 86.4f, dy = 58.0f / 86.4f, p = ax * dx + ay * dy, q = ax * ax + ay * ay - r * r, t = q < 0.0f ? -p + std::sqrt(p * p - q) : 0.0f;
		return q < 0.0f ? std::atan2(ay + dy * t, -(ax + dx * t)) : 1.5708f;
	};
	auto at = [&](float r, float turn, float z) { return V3{ cx - r * std::cos(turn), r * std::sin(turn), z }; };
	b.tint = seat;
	std::vector<Ring> rings;
	for (int k = 0; k <= bays; ++k)
	{
		const float s = 2.0f * static_cast<float>(k) / static_cast<float>(bays) - 1.0f;
		Ring q = { at(r0, reach(r0) * s, -20.0f), at(r0, reach(r0) * s, 1.5f) };
		for (int i = 1; i <= rows; ++i)
		{
			// Trodden, sunk, and here and there a piece broken out of the edge.
			const float gone = any(17, k * 31 + i) < 0.14f ? 2.6f : any(18, k * 31 + i, 0.0f, 0.5f), r = r0 + tread * static_cast<float>(i) + gone, z = 1.5f + rise * static_cast<float>(i) + any(19, k * 31 + i, -0.35f, 0.25f), turn = reach(r - gone) * s, low = q.back().z;
			q.push_back(at(r + 1.1f, turn, low));
			q.push_back(at(r + 1.1f, turn, z - 1.0f));
			q.push_back(at(r, turn, z - 0.9f));
			q.push_back(at(r, turn, z));
		}
		q.push_back(at(r1 + 3.0f, reach(r1) * s, 1.5f + rise * static_cast<float>(rows)));
		q.push_back(at(r1 + 3.0f, reach(r1) * s, -20.0f));
		rings.push_back(q);
	}
	b.block(rings, false, false);
	b.tint = ashlar;
	b.face(rings.front());
	b.face(flipped(rings.back()));
	// Flights of steps up between them.
	b.tint = pale;
	for (float turn : { -34.0f, 0.0f, 34.0f })
	{
		const float a = turn * 0.0174533f;
		const V3 out = { -std::cos(a), std::sin(a), 0.0f };
		b.aim({ cx, 0.0f, 0.0f }, 0.0f, 180.0f - turn);
		for (int half = 0; half < 2; ++half)
		{
			b.stamps.clear();
			for (int i = 1; i <= rows; ++i)
				if (any(23, i * 5 + half + static_cast<int>(turn)) > 0.10f)
					b.stamps.push_back({ b.part, out * (tread * static_cast<float>(i - 1)) + kUp * (rise * static_cast<float>(i - 1)) });
			const float z = 1.5f + rise * (half ? 0.66f : 0.33f), from = r0 + tread * (half ? 0.62f : 0.26f) + 0.8f;
			b.box(from, r0 + tread + 2.0f, -2.9f, 2.9f, z - 2.6f, z, 0.25f);
		}
	}
	b.level();
	// The walk above, its wall outside with a ledge on top.
	b.use(ashlar);
	const int outer = 18;
	auto broken = [](int k) { return k == 8 ? 0.55f : k == 9 ? 1.0f : 0.0f; };
	auto edge = [&](int k) { return 2.0f * static_cast<float>(k) / static_cast<float>(outer) - 1.0f; };
	rings.clear();
	std::vector<Ring> wall;
	for (int k = 0; k <= outer; ++k)
	{
		const float in = 0.937f * edge(k), out = 0.800f * edge(k), g = broken(k), top = 52.6f, bitten = any(29, k) * (g > 0.0f ? 5.0f : 0.8f);
		rings.push_back({ at(r1, in, 40.0f), at(r1, in, top), at(143.6f - g * 20.0f - bitten, out, top - g * 1.5f), at(143.0f - g * 12.0f - bitten, out, 40.0f) });
		wall.push_back({ at(r1 + 2.0f, in, -20.0f), at(r1 + 2.0f, in, 45.0f), at(145.0f - g * 13.0f, out, 49.0f - g * 11.0f), at(145.0f - g * 13.0f, out, 46.4f - g * 11.0f), at(143.4f - g * 11.0f, out, 45.6f - g * 11.0f), at(143.4f - g * 3.0f, out, -20.0f) });
	}
	b.block(rings);
	b.tint = dark;
	b.block(wall);
	b.tint = toned(dark, 1.25f);
	for (int k : { 1, 4, 7, 11, 14, 17 }) // piers
	{
		const float a = 0.800f * edge(k);
		b.aim({ cx, 0.0f, 0.0f }, 0.0f, 180.0f - a * 57.29578f);
		b.block({ { { 141.0f, -2.6f, -20.0f }, { 145.2f, -2.6f, -20.0f }, { 145.2f, 2.6f, -20.0f }, { 141.0f, 2.6f, -20.0f } }, { { 141.0f, -2.2f, 46.4f }, { 144.6f, -2.2f, 46.4f }, { 144.6f, 2.2f, 46.4f }, { 141.0f, 2.2f, 46.4f } } });
	}
	// What is left of the gate above the breach.
	b.tint = ashlar;
	b.aim(at(133.0f, -0.09f, 48.0f), 4.0f, 184.0f, 5.0f);
	b.block({ { { -4.4f, -3.4f, 0.0f }, { 4.4f, -3.4f, 0.0f }, { 4.4f, 3.4f, 0.0f }, { -4.4f, 3.4f, 0.0f } }, { { -4.2f, -3.2f, 8.0f }, { 4.2f, -3.2f, 10.0f }, { 4.2f, 3.2f, 12.4f }, { -4.2f, 3.2f, 11.0f } } });
	b.aim(at(134.0f, 0.12f, 46.0f), -3.0f, 172.0f, -6.0f);
	b.block({ { { -4.4f, -4.0f, 0.0f }, { 4.4f, -4.0f, 0.0f }, { 4.4f, 4.0f, 0.0f }, { -4.4f, 4.0f, 0.0f } }, { { -4.2f, -3.6f, 9.0f }, { 4.2f, -3.6f, 6.0f }, { 4.2f, 3.6f, 4.5f }, { -4.2f, 3.6f, 7.5f } } });
	b.level();
	b.tint = pale; // a low coping along the inner edge
	rings.clear();
	for (int k = 0; k <= outer; ++k)
		rings.push_back({ at(r1 + 0.6f, 0.93f * edge(k), 52.0f), at(r1 + 0.6f, 0.93f * edge(k), 54.4f), at(r1 + 4.0f, 0.93f * edge(k), 54.4f), at(r1 + 4.0f, 0.93f * edge(k), 52.0f) });
	b.block(rings);
	// The stage, with a round altar and stumps of columns behind.
	Line stage;
	for (int i = 0; i <= 10; ++i)
	{
		const float a = -1.5708f + 3.1415927f * static_cast<float>(i) / 10.0f;
		stage.push_back({ 73.0f + 24.0f * std::cos(a), 28.5f * std::sin(a) });
	}
	stage.push_back({ 48.0f, 28.5f });
	stage.push_back({ 41.0f, 17.0f });
	stage.push_back({ 41.0f, -17.0f });
	stage.push_back({ 48.0f, -28.5f });
	b.tint = toned(dark, 1.5f);
	b.plate(stage, -14.0f, -0.4f, 0.4f);
	paved(b, grown(stage, -0.6f), 0.5f, 7.6f, 4, { 0.88f, 0.86f, 0.74f, 0.9f, 0.0f, Earth, 0.78f, 0.77f, 0.63f, 0.3f });
	b.use(pale);
	b.turned({ 66.0f, 0.0f, 0.4f }, { 66.0f, 0.0f, 5.4f }, { { 0.0f, 4.2f }, { 0.2f, 4.2f }, { 0.22f, 3.3f }, { 0.8f, 3.3f }, { 0.84f, 4.0f }, { 1.0f, 4.0f } }, 16);
	for (int i = 0; i < 5; ++i)
	{
		const float a = -1.0f + 0.5f * static_cast<float>(i);
		const V3 foot = { 73.0f + 20.0f * std::cos(a), 24.0f * std::sin(a), 0.4f };
		const Standing s(foot, foot + kUp);
		const float h = i == 1 ? 15.0f : i == 3 ? 9.0f : 4.0f + any(41, i, 0.0f, 2.5f);
		b.block({ s.square(2.9f, 0.0f), s.square(2.8f, 1.2f) });
		shaft(b, s, 1.2f, h, 2.0f, 1.8f, 1 + static_cast<int>(h / 6.0f), 2.2f, 12, 40 + i);
	}
	b.stamps = { { b.part } };
	const Standing down({ 88.0f, -6.0f, 2.6f }, { 76.0f, -15.0f, 2.5f });
	shaft(b, down, 0.0f, 11.0f, 1.9f, 1.8f, 2, 1.8f, 12, 47);
	b.face(flipped(down.round(1.8f, 0.0f, 12)));
	std::vector<V3> heaps = { { 72.0f, -8.0f, 18.0f }, { 58.0f, 14.0f, 12.0f } };
	strewn(b, heaps, 9, 43, { 0.86f, 0.84f, 0.75f, 0.9f, 0.0f, Plaster }, 2.6f);
	for (int i = 0; i < 9; ++i) // stones that rolled down the rows
	{
		const int row = 1 + static_cast<int>(any(44, i) * 12.0f);
		const float a = any(45, i, -0.75f, 0.75f);
		b.aim(at(r0 + tread * (static_cast<float>(row) + 0.55f), a, 1.5f + rise * static_cast<float>(row)), any(46, i, -20.0f, 20.0f), any(47, i, 0.0f, 360.0f), any(48, i, -25.0f, 25.0f));
		const float h = any(49, i, 1.2f, 2.4f);
		b.box(-h * 1.3f, h * 1.3f, -h * 0.9f, h * 0.9f, -0.6f, h * 1.1f, h * 0.18f);
	}
	b.level();
	for (int i = 0; i < 10; ++i) // and on the walk
	{
		b.aim(at(any(54, i, 120.0f, 138.0f), any(55, i, -0.7f, 0.7f) * (i < 5 ? 0.25f : 1.0f), 52.4f), any(56, i, -14.0f, 14.0f), any(57, i, 0.0f, 360.0f), any(58, i, -16.0f, 16.0f));
		const float h = any(59, i, 1.6f, 3.4f);
		b.box(-h * 1.4f, h * 1.4f, -h * 0.8f, h * 0.8f, -0.8f, h, h * 0.16f);
	}
	b.level();
}

// ---- Egypt ----------------------------------------------------------------------------------------

const Tint kSandstone = { 0.86f, 0.685f, 0.435f, 0.9f, 0.0f, Brick, 0.62f, 0.46f, 0.26f }, kSandBlock = { 0.88f, 0.71f, 0.46f, 0.9f, 0.0f, Plaster };

// Courses of blocks up to a point, each course a step; what falls away leaves gaps in their edges.
// wide: half the foot; high; casing: from this height up the smooth facing is still there.
void pyramid(Builder &b, float wide, float high, int courses, float casing, int seed)
{
	const float step = high / static_cast<float>(courses), slope = wide / high;
	b.metre = 0.095f / step; // (a course of the skin's blocks to every step)
	b.on("PYRAMID");
	b.tint = kSandstone;
	auto corner = [&](float z) { return wide - slope * z; };
	auto ring = [&](int course, float z) {
		// Eight points to a side, some of them where a block has gone.
		const float h = corner(step * static_cast<float>(course));
		Ring r;
		for (int s = 0; s < 4; ++s)
			for (int i = 0; i < 6; ++i)
			{
				const float a = -1.0f + 2.0f * static_cast<float>(i) / 6.0f;
				const int id = course * 41 + s * 7 + i;
				const float gone = i == 0 ? any(seed, id, 0.2f, 1.0f) * step * slope : any(seed, id) < 0.22f ? any(seed + 1, id, 0.4f, 0.9f) * step * slope : any(seed + 2, id, 0.0f, 0.14f) * step * slope;
				const float in = std::max(h - gone, 0.3f), along = a * (i == 0 ? in : h);
				const V3 p = { in, along, z };
				r.push_back(s == 0 ? p : s == 1 ? V3{ -p.y, p.x, z } : s == 2 ? V3{ -p.x, -p.y, z } : V3{ p.y, -p.x, z });
			}
		return r;
	};
	std::vector<Ring> rings;
	for (int k = 0; k < courses; ++k)
	{
		rings.push_back(ring(k, k ? step * static_cast<float>(k) : 0.0f));
		rings.push_back(ring(k, step * static_cast<float>(k + 1)));
	}
	b.block(rings, false, true);
	// Blocks lying loose on the steps, and holes where others were.
	for (int kind = 0; kind < 6; ++kind)
	{
		const bool fallen = kind < 4;
		b.tint = toned(kSandBlock, fallen ? 0.84f + 0.09f * static_cast<float>(kind) : 0.6f);
		b.stamps.clear();
		V3 first;
		for (int i = 0; i < 26; ++i)
		{
			const int id = i * 13 + kind * 401, k = static_cast<int>(static_cast<float>(courses - 3) * std::pow(any(seed + 5, id), 1.6f)), s = (kind & 1) + 2 * (i & 1);
			const float z = step * static_cast<float>(k + 1), h = corner(step * static_cast<float>(k)) - step * slope * (fallen ? 0.45f : 0.99f), a = any(seed + 6, id, -0.92f, 0.92f) * h;
			const V3 p = s == 0 ? V3{ h, a, z } : s == 1 ? V3{ a, h, z } : s == 2 ? V3{ -h, a, z } : V3{ a, -h, z };
			if (b.stamps.empty())
				first = p;
			b.stamps.push_back({ b.part, p - first });
		}
		const bool acrossX = (kind & 1) == 0; // (which way its long side lies)
		const float l = step * any(seed + 7, kind, 0.8f, 1.5f), w = step * 0.42f * slope;
		b.origin = first;
		b.box(acrossX ? -w : -l, acrossX ? w : l, acrossX ? -l : -w, acrossX ? l : w, -0.1f * step, step * any(seed + 8, kind, 0.35f, 0.75f), step * 0.05f);
		b.origin = { 0.0f, 0.0f, 0.0f };
	}
	b.use(kSandBlock);
	if (casing < high)
	{
		// The facing: ragged below, broken off at the top.
		Ring low, brim, up;
		for (int i = 0; i < 40; ++i)
		{
			const int s = i / 10;
			const float a = -1.0f + 0.2f * static_cast<float>(i % 10), z = casing + step * 2.6f * (any(seed + 9, i) - 0.35f - 0.5f * std::fabs(a)), h = corner(z) + step * slope + 0.8f, zu = high - step * 1.1f - step * 0.6f * any(seed + 9, 60 + i), hu = corner(zu) + step * slope + 0.6f;
			auto put = [&](float in, float along, float y) { return s == 0 ? V3{ in, along, y } : s == 1 ? V3{ -along, in, y } : s == 2 ? V3{ -in, -along, y } : V3{ along, -in, y }; };
			low.push_back(put(h - step * 1.6f, a * (h - step * 1.6f), z + step * 0.2f));
			brim.push_back(put(h, a * h, z));
			up.push_back(put(hu, a * hu, zu));
		}
		b.tint = { 0.93f, 0.83f, 0.66f, 0.8f, 0.0f, Brick, 0.74f, 0.61f, 0.42f };
		b.block({ low, brim, up });
	}
}
void pyramidLarge(Builder &b) { pyramid(b, 321.9f, 255.1f, 30, 208.0f, 3); }
void pyramidSmall(Builder &b) { pyramid(b, 206.3f, 201.5f, 24, 900.0f, 7); }

// A lion lying down with a man's head, its body in the beds of the rock it was cut from.
void sphinx(Builder &b)
{
	b.metre = 0.040f;
	const Tint rock = { 0.84f, 0.66f, 0.42f, 0.92f, 0.0f, Earth, 0.79f, 0.605f, 0.375f, 0.2f }, soft = { 0.62f, 0.43f, 0.24f, 0.95f, 0.0f, Earth, 0.52f, 0.34f, 0.18f, 0.3f }, clad = { 0.80f, 0.61f, 0.375f, 0.9f, 0.0f, Brick, 0.45f, 0.31f, 0.16f }, face = { 0.86f, 0.69f, 0.46f, 0.88f, 0.0f, Plaster };
	b.on("SPHINX");
	// The trunk, bed upon bed: hard ones stand out, soft ones have worn back.
	struct Bed { float z0, z1, wide, front; bool hard; };
	const Bed beds[] = { { -1.0f, 9.0f, 38.0f, 97.0f, true }, { 9.0f, 14.0f, 35.0f, 93.0f, false }, { 14.0f, 21.0f, 38.0f, 95.0f, true }, { 21.0f, 25.0f, 34.6f, 90.0f, false }, { 25.0f, 33.0f, 38.0f, 92.0f, true }, { 33.0f, 36.5f, 34.0f, 87.0f, false }, { 36.5f, 43.0f, 37.0f, 90.0f, true }, { 43.0f, 47.0f, 32.6f, 84.0f, false }, { 47.0f, 54.0f, 34.6f, 84.0f, true } };
	int nth = 0;
	for (const Bed &q : beds)
	{
		++nth;
		b.tint = toned(q.hard ? rock : soft, any(61, nth, 0.92f, 1.08f));
		Line plan;
		const int n = 12;
		for (int side = 0; side < 2; ++side)
			for (int i = 0; i <= n; ++i)
			{
				const float t = static_cast<float>(side ? n - i : i) / static_cast<float>(n), x = -118.0f + (q.front + 118.0f) * t, w = q.wide * (0.92f + 0.08f * std::sin(t * 3.0f)) - (i == (side ? 0 : n) ? 5.0f : 0.0f) + any(62, nth * 50 + i + side * 25, q.hard ? -1.9f : -0.9f, 0.6f);
				plan.push_back({ x, side ? w : -w });
			}
		b.plate(plan, q.z0, q.z1, q.hard ? 1.1f : 0.0f);
	}
	// The back, rounded, up to the shoulders; the rump.
	auto across = [&](float x, float w, float z0, float z1, float power, int salt) {
		Ring r;
		for (int i = 0; i < 12; ++i)
		{
			const float a = 3.1415927f * static_cast<float>(i) / 11.0f, c = std::cos(a), s = std::max(std::sin(a), 0.0f);
			r.push_back({ x, std::copysign(std::pow(std::fabs(c), 2.0f / power), c) * w, z0 + (z1 - z0) * std::pow(s, 2.0f / power) + any(63, salt * 20 + i, -0.5f, 0.5f) });
		}
		return r;
	};
	b.tint = rock;
	b.skin({ across(-112.0f, 26.0f, 50.0f, 71.0f, 2.6f, 0), across(-90.0f, 27.5f, 50.0f, 73.5f, 2.6f, 1), across(-50.0f, 28.0f, 50.0f, 74.5f, 2.6f, 2), across(-10.0f, 29.0f, 50.0f, 75.0f, 2.5f, 3), across(20.0f, 31.0f, 50.0f, 76.0f, 2.4f, 4), across(48.0f, 32.0f, 50.0f, 75.0f, 2.3f, 5), across(68.0f, 30.0f, 50.0f, 70.0f, 2.2f, 6), across(80.0f, 26.0f, 50.0f, 58.0f, 2.2f, 7) }, true, true, 0.9f);
	b.tint = clad; // repaired with small stones below, bare rock above
	b.skin({ across(-157.0f, 26.0f, -1.0f, 34.0f, 2.8f, 10), across(-151.0f, 43.0f, -1.0f, 55.0f, 2.8f, 11), across(-137.0f, 53.0f, -1.0f, 69.0f, 2.6f, 12), across(-116.0f, 56.0f, -1.0f, 76.0f, 2.4f, 13), across(-96.0f, 53.5f, -1.0f, 74.0f, 2.3f, 14), across(-82.0f, 44.0f, -1.0f, 66.0f, 2.3f, 15), across(-72.0f, 34.0f, -1.0f, 54.0f, 2.3f, 16) }, true, true, 0.9f);
	b.use(clad, true);
	// Thighs against its flanks, hind feet, forelegs with their paws.
	auto lump = [&](std::vector<std::pair<V3, V3>> way, float power) { // middle of each section; half its breadth, its height
		std::vector<Ring> r;
		for (const auto &[c, s] : way)
		{
			Ring q;
			for (int i = 0; i < 12; ++i)
			{
				const float a = 6.2831853f * (static_cast<float>(i) + 0.5f) / 12.0f, u = std::cos(a), v = std::sin(a);
				q.push_back({ c.x, c.y + s.x * std::copysign(std::pow(std::fabs(u), 2.0f / power), u), std::max(c.z + s.y * (0.5f + 0.5f * std::copysign(std::pow(std::fabs(v), 2.0f / power), v)), -1.1f) });
			}
			r.push_back(q);
		}
		b.skin(r, true, true, 0.9f);
	};
	lump({ { { -128.0f, 44.0f, -3.0f }, { 9.0f, 44.0f, 0.0f } }, { { -112.0f, 45.0f, -3.0f }, { 12.2f, 58.0f, 0.0f } }, { { -92.0f, 45.5f, -3.0f }, { 11.4f, 50.0f, 0.0f } }, { { -78.0f, 44.5f, -3.0f }, { 9.5f, 34.0f, 0.0f } }, { { -68.0f, 43.0f, -3.0f }, { 8.0f, 22.0f, 0.0f } } }, 3.0f);
	lump({ { { -96.0f, 47.5f, -3.0f }, { 9.0f, 20.0f, 0.0f } }, { { -66.0f, 47.6f, -3.0f }, { 9.6f, 22.0f, 0.0f } }, { { -52.0f, 47.4f, -3.0f }, { 9.6f, 22.0f, 0.0f } }, { { -46.6f, 47.2f, -3.0f }, { 7.4f, 16.0f, 0.0f } } }, 3.2f);
	lump({ { { 22.0f, 40.0f, -3.0f }, { 9.0f, 22.0f, 0.0f } }, { { 34.0f, 39.5f, -3.0f }, { 12.0f, 33.0f, 0.0f } }, { { 62.0f, 37.0f, -3.0f }, { 14.0f, 34.0f, 0.0f } }, { { 90.0f, 33.5f, -3.0f }, { 14.6f, 30.0f, 0.0f } }, { { 120.0f, 31.5f, -3.0f }, { 14.4f, 28.0f, 0.0f } }, { { 145.0f, 30.6f, -3.0f }, { 14.8f, 27.0f, 0.0f } }, { { 156.0f, 30.6f, -3.0f }, { 14.8f, 23.0f, 0.0f } } }, 3.4f);
	b.tint = rock;
	for (int i = 0; i < 4; ++i) // toes
		lump({ { { 146.0f, 19.8f + 7.2f * static_cast<float>(i), -3.0f }, { 3.5f, 22.0f, 0.0f } }, { { 156.0f, 19.8f + 7.2f * static_cast<float>(i), -3.0f }, { 4.0f, 24.0f, 0.0f } }, { { 163.0f, 19.8f + 7.2f * static_cast<float>(i), -3.0f }, { 3.4f, 18.0f, 0.0f } }, { { 165.4f, 19.8f + 7.2f * static_cast<float>(i), -3.0f }, { 2.0f, 11.0f, 0.0f } } }, 2.6f);
	b.use(clad);
	b.skin({ hoop({ -150.0f, 20.0f, 4.0f }, { -0.3f, 1.0f, 0.0f }, kUp, 4.0f, 4.0f), hoop({ -156.0f, 46.0f, 4.0f }, { 0.0f, 1.0f, 0.0f }, kUp, 4.2f, 4.2f), hoop({ -140.0f, 57.0f, 5.0f }, { 1.0f, 0.15f, 0.0f }, kUp, 4.2f, 4.2f), hoop({ -112.0f, 57.6f, 9.0f }, { 1.0f, 0.0f, 0.2f }, kUp, 4.0f, 4.0f), hoop({ -94.0f, 56.5f, 14.0f }, { 1.0f, 0.0f, 0.2f }, kUp, 3.0f, 3.0f) }, true, true, 0.9f); // the tail
	// Neck and breast, worn thin.
	auto level = [&](float z, float x0, float x1, float w, float power, int n = 18, float ribs = 0.0f) {
		Ring r;
		for (int i = 0; i < n; ++i)
		{
			const float a = 6.2831853f * static_cast<float>(i) / static_cast<float>(n), c = std::cos(a), s = std::sin(a), k = ribs > 0.0f && (i & 1) ? 1.0f - ribs : 1.0f;
			r.push_back({ (x0 + x1) * 0.5f + (x1 - x0) * 0.5f * k * std::copysign(std::pow(std::fabs(c), 2.0f / power), c), w * k * std::copysign(std::pow(std::fabs(s), 2.0f / power), s), z });
		}
		return r;
	};
	b.tint = rock;
	b.skin({ level(48.0f, 18.0f, 86.0f, 33.0f, 2.8f), level(56.0f, 20.0f, 82.0f, 30.0f, 2.6f), level(59.0f, 22.0f, 76.0f, 25.0f, 2.4f), level(66.0f, 24.0f, 74.0f, 22.0f, 2.3f), level(68.0f, 24.0f, 72.0f, 20.0f, 2.3f), level(76.0f, 24.0f, 70.0f, 19.0f, 2.3f), level(84.0f, 26.0f, 68.0f, 18.5f, 2.3f) }, false, false, 0.7f);
	// The head: a broad, worn face; brows, eyes, what is left of the nose, a mouth.
	b.tint = face;
	b.skin({ level(79.0f, 44.0f, 70.0f, 9.0f, 2.2f), level(81.0f, 42.0f, 75.6f, 12.0f, 2.3f), level(85.0f, 40.0f, 78.0f, 14.6f, 2.4f), level(91.0f, 38.0f, 78.2f, 16.6f, 2.5f), level(98.0f, 36.0f, 78.0f, 17.8f, 2.6f), level(103.0f, 36.0f, 76.4f, 18.0f, 2.6f), level(106.5f, 36.0f, 78.6f, 18.0f, 2.6f), level(112.0f, 34.0f, 77.0f, 17.4f, 2.5f), level(117.0f, 32.0f, 73.0f, 15.6f, 2.4f) }, true, true, 0.8f);
	b.skin({ { { 77.0f, -2.4f, 104.0f }, { 77.0f, 2.4f, 104.0f }, { 79.0f, 0.0f, 104.4f } }, { { 77.0f, -3.4f, 97.0f }, { 77.0f, 3.4f, 97.0f }, { 81.0f, 0.4f, 98.0f } }, { { 76.6f, -4.2f, 94.0f }, { 76.6f, 4.2f, 94.0f }, { 79.4f, 0.0f, 94.0f } } }, true, true, 0.5f);
	b.use(face, true);
	b.skin({ hoop({ 77.4f, 2.6f, 106.6f }, kLeft, kUp, 1.1f, 1.6f, 6), hoop({ 77.4f, 8.0f, 107.8f }, kLeft, kUp, 1.2f, 2.0f, 6), hoop({ 73.0f, 14.4f, 106.0f }, kLeft, kUp, 1.0f, 2.0f, 6) }, true, true, 0.8f);
	b.tint = toned(face, 0.55f);
	b.plaque({ 76.0f, 7.6f, 102.9f }, unit(V3{ -0.30f, 1.0f, 0.0f }), kUp, { { -3.9f, -0.2f }, { -1.6f, -1.7f }, { 1.8f, -1.5f }, { 4.0f, 0.2f }, { 1.6f, 1.5f }, { -1.8f, 1.4f } }, 0.7f);
	b.tint = face;
	b.skin({ hoop({ 75.4f, 5.0f, 102.8f }, kLeft, kUp, 0.9f, 1.2f, 6), hoop({ 75.2f, 7.4f, 102.8f }, kLeft, kUp, 1.15f, 1.7f, 6), hoop({ 74.0f, 10.0f, 102.8f }, kLeft, kUp, 0.8f, 1.2f, 6) }, true, true, 0.8f);
	b.skin({ hoop({ 71.0f, 16.4f, 96.0f }, kUp, kLeft, 1.6f, 2.6f, 8), hoop({ 70.0f, 18.6f, 101.0f }, kUp, kLeft, 1.8f, 3.4f, 8), hoop({ 69.0f, 18.8f, 105.0f }, kUp, kLeft, 1.2f, 2.8f, 8) }, true, true, 0.8f); // ears
	b.use(toned(face, 0.5f));
	b.plaque({ 78.2f, 0.0f, 89.6f }, kLeft, kUp, { { -7.0f, 0.5f }, { -3.0f, -0.5f }, { 3.0f, -0.5f }, { 7.0f, 0.5f }, { 3.0f, 0.4f }, { 0.0f, 0.1f }, { -3.0f, 0.4f } }, 0.7f);
	b.tint = face;
	b.skin({ hoop({ 76.6f, -6.6f, 90.4f }, kLeft, kUp, 0.4f, 0.8f, 6), hoop({ 78.4f, -2.6f, 91.2f }, kLeft, kUp, 1.2f, 1.6f, 6), hoop({ 78.4f, 2.6f, 91.2f }, kLeft, kUp, 1.2f, 1.6f, 6), hoop({ 76.6f, 6.6f, 90.4f }, kLeft, kUp, 0.4f, 0.8f, 6) }, true, true, 0.9f);
	b.skin({ hoop({ 76.4f, -5.0f, 88.4f }, kLeft, kUp, 0.4f, 0.8f, 6), hoop({ 78.2f, -1.8f, 87.8f }, kLeft, kUp, 1.2f, 1.6f, 6), hoop({ 78.2f, 1.8f, 87.8f }, kLeft, kUp, 1.2f, 1.6f, 6), hoop({ 76.4f, 5.0f, 88.4f }, kLeft, kUp, 0.4f, 0.8f, 6) }, true, true, 0.9f);
	// The cloth over it: pleated, spread to both sides behind the ears.
	b.tint = rock;
	b.skin({ level(72.0f, 26.0f, 52.0f, 24.0f, 3.0f, 44, 0.05f), level(74.0f, 19.0f, 57.0f, 31.0f, 3.2f, 44, 0.05f), level(82.0f, 15.0f, 58.5f, 33.6f, 3.2f, 44, 0.05f), level(90.0f, 14.0f, 60.0f, 32.0f, 3.0f, 44, 0.05f), level(98.0f, 15.0f, 62.0f, 28.0f, 2.8f, 44, 0.05f), level(106.0f, 17.0f, 66.0f, 23.6f, 2.7f, 44, 0.05f), level(113.0f, 19.0f, 75.5f, 20.4f, 2.6f, 44, 0.045f), level(119.0f, 22.0f, 74.0f, 18.4f, 2.5f, 44, 0.04f), level(123.5f, 28.0f, 68.0f, 14.0f, 2.3f, 44, 0.03f), level(126.1f, 38.0f, 58.0f, 7.0f, 2.0f, 44, 0.0f) }, true, true, 0.12f);
	b.tint = face;
	b.skin({ level(110.6f, 30.0f, 78.6f, 19.6f, 2.6f, 20), level(114.4f, 30.0f, 77.6f, 19.4f, 2.6f, 20) }, true, true, 0.5f); // its hem on the brow
	strewn(b, { { 105.0f, 0.0f, 14.0f }, { -20.0f, 47.0f, 6.0f }, { -10.0f, -47.0f, 6.0f }, { 10.0f, 47.0f, 5.0f }, { 6.0f, -47.0f, 5.0f } }, 6, 65, kSandBlock, 2.4f);
}

// A temple cut in a cliff: columns round an inner hall, the rock left on top as its roof.
void rockTemple(Builder &b, const char *joint, P2 lo, P2 hi, float high, const std::vector<float> &along, const std::vector<float> &over, float x0, float x1, float y0)
{
	b.metre = 0.075f;
	const float h = high / 26.9f;
	const Tint stone = { 0.86f, 0.69f, 0.46f, 0.9f, 0.0f, Plaster }, bed = { 0.85f, 0.68f, 0.45f, 0.93f, 0.0f, Earth, 0.76f, 0.58f, 0.375f, 0.75f }, wall = { 0.46f, 0.27f, 0.185f, 0.9f, 0.0f, Plaster }, block = { 0.83f, 0.65f, 0.42f, 0.9f, 0.0f, Brick, 0.50f, 0.35f, 0.2f }, dark = { 0.075f, 0.055f, 0.04f, 0.95f };
	b.on("TEMPLE", joint);
	const float mx = (lo.x + hi.x) * 0.5f, my = (lo.y + hi.y) * 0.5f, ax = (hi.x - lo.x) * 0.5f, ay = (hi.y - lo.y) * 0.5f;
	auto tier = [&](float inset, float z0, float z1, float bevel) { b.box(lo.x + inset, hi.x - inset, lo.y + inset, hi.y - inset, z0 * h, z1 * h, bevel); };
	b.tint = block;
	tier(0.4f, 0.0f, 2.2f, 0.3f);
	b.tint = toned(stone, 0.9f);
	tier(5.2f * h, 2.0f, 3.4f, 0.2f);
	// The rock above: not quite even, chipped along its edges.
	b.tint = stone;
	b.box(x0 - 1.9f, x1 + 1.9f, my - y0 - 1.9f, my + y0 + 1.9f, 18.9f * h, 21.0f * h, 0.12f);
	tier(3.0f, 20.9f, 22.4f, 0.1f);
	{
		std::vector<Ring> r(3);
		const int nx = std::max(static_cast<int>(ax / 5.0f), 4), ny = std::max(static_cast<int>(ay / 5.0f), 3);
		auto edge = [&](V3 p, V3 out, int id) {
			const float gone = any(71, id) < 0.2f ? any(72, id, 0.3f, 1.0f) : 0.0f;
			r[0].push_back(p - out * (0.4f + gone * 0.4f) + kUp * (22.2f * h));
			r[1].push_back(p - out * (gone * 0.7f) + kUp * (26.2f * h));
			r[2].push_back(p - out * (0.6f + gone) + kUp * (26.9f * h));
		};
		for (int i = 0; i < nx; ++i)
			edge({ lo.x + 2.0f * ax * static_cast<float>(i) / static_cast<float>(nx), lo.y, 0.0f }, i ? kRight : unit({ -1.0f, -1.0f, 0.0f }), i);
		for (int i = 0; i < ny; ++i)
			edge({ hi.x, lo.y + 2.0f * ay * static_cast<float>(i) / static_cast<float>(ny), 0.0f }, i ? kFore : unit({ 1.0f, -1.0f, 0.0f }), 40 + i);
		for (int i = 0; i < nx; ++i)
			edge({ hi.x - 2.0f * ax * static_cast<float>(i) / static_cast<float>(nx), hi.y, 0.0f }, i ? kLeft : unit({ 1.0f, 1.0f, 0.0f }), 80 + i);
		for (int i = 0; i < ny; ++i)
			edge({ lo.x, hi.y - 2.0f * ay * static_cast<float>(i) / static_cast<float>(ny), 0.0f }, i ? kAft : unit({ -1.0f, 1.0f, 0.0f }), 120 + i);
		b.tint = bed;
		b.block(r);
	}
	// The hall within, its doors, people carved between them.
	const float wx = ax - 13.5f * h, wy = ay - 11.0f * h;
	b.tint = wall;
	b.box(mx - wx, mx + wx, my - wy, my + wy, 3.0f * h, 19.0f * h);
	const int doors = static_cast<int>(wx / 11.0f) * 2 + 1;
	const float bay = 2.0f * wx / static_cast<float>(doors);
	auto put = [&](const std::function<void(V3, V3)> &draw) {
		for (V3 out : { kRight, kLeft })
		{
			b.stamps.clear();
			for (int i = 0; i < doors; ++i)
				b.stamps.push_back({ b.part, kFore * (bay * static_cast<float>(i)) });
			draw({ mx - wx + bay * 0.5f, my + wy * out.y, 3.4f * h }, out);
		}
		b.stamps = { { b.part }, { b.part, kFore * (mx * 2.0f), true, kFore } };
		draw({ mx + wx, my, 3.4f * h }, kFore);
	};
	put([&](V3 at, V3 out) {
		const V3 r = cross(kUp, out);
		b.tint = stone;
		for (float s : { -1.0f, 1.0f })
			b.plaque(at + r * (s * 2.9f * h) + kUp * (5.2f * h), r, kUp, 1.3f * h, 10.4f * h, 0.7f * h, 0.12f);
		b.plaque(at + kUp * (11.2f * h), r, kUp, 8.2f * h, 1.7f * h, 1.0f * h, 0.15f);
		b.plaque(at + kUp * (12.6f * h), r, kUp, 9.0f * h, 0.9f * h, 1.4f * h, 0.15f);
		b.tint = dark;
		b.plaque(at + kUp * (5.1f * h), r, kUp, 4.6f * h, 10.2f * h, 0.12f);
	});
	b.use(toned(stone, 0.8f));
	for (V3 out : { kRight, kLeft })
		for (int i = 0; i + 1 < doors; ++i)
		{
			const V3 c = { mx - wx + bay * static_cast<float>(i + 1), my + wy * out.y, 5.0f * h };
			procession(b, c + kFore * (out.y * bay * 0.22f), c - kFore * (out.y * bay * 0.22f), out, 7.6f * h, 2);
		}
	// The columns: like bundled stems, a bud on top, a square stone on that.
	std::vector<V3> feet;
	for (float x : along)
		for (float y : { my - y0, my + y0 })
			feet.push_back({ x, y, 3.3f * h });
	for (float y : over)
		for (float x : { x0, x1 })
			feet.push_back({ x, y, 3.3f * h });
	b.stamps.clear();
	for (V3 f : feet)
		b.stamps.push_back({ b.part, f - feet[0] });
	const Standing s(feet[0], feet[0] + kUp);
	b.tint = stone;
	const float r = 1.75f * h;
	b.skin({ s.round(r * 1.35f, 0.0f, 12), s.round(r * 1.35f, 0.7f * h, 12), s.round(r * 0.9f, 0.9f * h, 12), s.round(r * 1.08f, 2.4f * h, 12), s.round(r * 0.88f, 10.2f * h, 12) }, false, false, 0.5f);
	b.tint = { 0.62f, 0.36f, 0.22f, 0.9f, 0.0f, Plaster };
	b.skin({ s.round(r * 0.98f, 10.1f * h, 12), s.round(r * 0.98f, 11.0f * h, 12) }, true, true, 0.3f);
	b.tint = stone;
	b.skin({ s.round(r * 0.92f, 10.9f * h, 12), s.round(r * 1.42f, 11.9f * h, 12), s.round(r * 1.12f, 14.2f * h, 12) }, false, true, 0.5f);
	b.block({ s.square(r * 1.12f, 14.1f * h), s.square(r * 1.12f, 15.8f * h) });
	b.use(stone);
	// Every two of them share a beam.
	for (float y : { my - y0, my + y0 })
		for (size_t i = 0; i + 1 < along.size(); i += 2)
			b.box(along[i] - r * 1.5f, along[i + 1] + r * 1.5f, y - r * 0.8f, y + r * 0.8f, 17.2f * h, 19.0f * h, 0.1f);
}
void rockTempleLarge(Builder &b) { rockTemple(b, "BOX07", { -62.0f, -21.0f }, { 55.9f, 21.0f }, 26.9f, { -50.2f, -40.8f, -28.7f, -19.0f, -8.0f, 1.4f, 13.4f, 22.6f, 34.7f, 44.1f }, { -5.2f, 5.2f }, -50.2f, 44.1f, 15.4f); }
void rockTempleSmall(Builder &b) { rockTemple(b, "BOX06", { -25.1f, -16.3f }, { 25.0f, 15.3f }, 20.2f, { -17.2f, -10.4f, -3.4f, 3.4f, 10.4f, 17.2f }, { -4.2f, 3.2f }, -17.2f, 17.2f, 11.2f); }

// ---- Heaps, broken concrete, burnt things ---------------------------------------------------------

const Tint kOldConcrete = { 0.57f, 0.565f, 0.555f, 0.92f, 0.0f, Concrete }, kBroken = { 0.72f, 0.70f, 0.66f, 0.95f, 0.0f, Plaster }, kBar = { 0.36f, 0.23f, 0.16f, 0.85f, 0.4f, Bare, 0.0f, 0.0f, 0.0f, 0.0f, 0.7f };

// A heap: how far it reaches each way round, how high, how it falls off to its foot.
void heap(Builder &b, const Line &foot, P2 top, float high, int seed, float lumps)
{
	const int n = 24;
	std::vector<Ring> rings;
	for (float k : { 1.0f, 0.86f, 0.68f, 0.48f, 0.28f, 0.10f })
	{
		Ring r;
		for (int i = 0; i < n; ++i)
		{
			const float at = static_cast<float>(foot.size()) * static_cast<float>(i) / static_cast<float>(n), part = at - std::floor(at);
			const P2 p = foot[static_cast<size_t>(at) % foot.size()], q = foot[(static_cast<size_t>(at) + 1u) % foot.size()], e = { p.x + (q.x - p.x) * part, p.y + (q.y - p.y) * part };
			const int id = i + 40 * static_cast<int>(k * 20.0f);
			const float w = k * (1.0f + any(seed, id, -0.07f, 0.05f)), z = high * (k > 0.99f ? 0.0f : 0.5f + 0.5f * std::cos(3.1415927f * std::pow(k, 0.85f))) + lumps * any(seed + 1, id, -0.5f, 0.5f) * (k > 0.99f ? 0.0f : 1.0f);
			r.push_back({ top.x + (e.x - top.x) * w, top.y + (e.y - top.y) * w, k > 0.99f ? -0.5f : std::max(z, 0.12f) });
		}
		rings.push_back(r);
	}
	// In triangles (no four of its points lie level), rounded over their edges.
	std::vector<Ring> way(rings.size(), Ring(static_cast<size_t>(n), V3{ 0.0f, 0.0f, 0.0f }));
	std::vector<std::array<std::pair<size_t, size_t>, 3>> all;
	for (size_t k = 0; k + 1 < rings.size(); ++k)
		for (size_t i = 0; i < static_cast<size_t>(n); ++i)
		{
			const size_t j = (i + 1u) % static_cast<size_t>(n);
			all.push_back({ { { k, i }, { k, j }, { k + 1, j } } });
			all.push_back({ { { k, i }, { k + 1, j }, { k + 1, i } } });
		}
	for (const auto &f : all)
	{
		const V3 p = rings[f[0].first][f[0].second], up = cross(rings[f[1].first][f[1].second] - p, rings[f[2].first][f[2].second] - p);
		for (const auto &c : f)
			way[c.first][c.second] = way[c.first][c.second] + up;
	}
	++b.shape;
	for (const auto &f : all)
	{
		Ring at;
		std::vector<V3> normals;
		for (const auto &c : f)
		{
			at.push_back(rings[c.first][c.second]);
			normals.push_back(unit(way[c.first][c.second]));
		}
		b.face(at, &normals);
	}
	b.face(rings.back());
}
void moundOfDirt(Builder &b)
{
	b.metre = 0.11f;
	b.on("MOUND");
	b.tint = { 0.76f, 0.60f, 0.37f, 0.97f, 0.0f, Earth, 0.70f, 0.545f, 0.325f, 0.4f };
	const Line foot = { { 19.6f, 2.0f }, { 17.5f, 13.0f }, { 8.0f, 17.5f }, { 1.0f, 19.8f }, { -9.0f, 16.0f }, { -17.0f, 15.0f }, { -19.6f, 4.0f }, { -17.0f, -9.0f }, { -13.0f, -16.5f }, { -1.0f, -19.8f }, { 9.0f, -16.0f }, { 15.5f, -14.5f } };
	heap(b, foot, { -1.5f, -1.0f }, 5.1f, 3, 0.9f);
	// Clods and stones that were dug up with it.
	const Tint clod = { 0.70f, 0.54f, 0.32f, 0.97f, 0.0f, Earth }, stone = { 0.90f, 0.87f, 0.80f, 0.85f, 0.0f, Plaster };
	int nth = 0;
	b.loose = true;
	for (V3 p : { V3{ 4.5f, 12.5f, 1.2f }, V3{ 7.0f, 13.6f, 0.7f }, V3{ -5.0f, -5.5f, 4.0f }, V3{ -1.5f, -7.5f, 3.6f }, V3{ 2.5f, -8.0f, 2.8f }, V3{ 5.5f, -10.0f, 1.6f }, V3{ -8.5f, -2.0f, 3.6f }, V3{ 11.0f, 5.0f, 1.5f }, V3{ -11.0f, 8.0f, 1.7f }, V3{ 14.5f, -8.0f, 0.5f }, V3{ 6.0f, 2.0f, 3.5f }, V3{ -13.0f, -9.0f, 0.9f } })
	{
		const bool white = nth < 8;
		b.tint = white ? stone : clod;
		b.aim(p, any(81, nth, -20.0f, 20.0f), any(82, nth, 0.0f, 360.0f), any(83, nth, -20.0f, 20.0f));
		const float s = any(84, nth, 0.7f, 1.35f);
		const Line plan = { { s, -0.3f * s }, { 0.7f * s, 0.6f * s }, { -0.3f * s, 0.8f * s }, { -1.1f * s, 0.1f * s }, { -0.4f * s, -0.7f * s } };
		b.plate(plan, -0.6f * s, 0.75f * s, 0.0f, 0.3f * s);
		++nth;
	}
	b.level();
	b.tint = clod;
	for (int i = 0; i < 26; ++i)
	{
		const float a = any(85, i, 0.0f, 6.2832f), t = 0.35f + 0.6f * std::sqrt(any(86, i)), s = any(87, i, 0.25f, 0.6f), z = 5.1f * (0.5f + 0.5f * std::cos(3.1415927f * std::pow(t, 0.85f)));
		b.aim({ -1.5f + 18.0f * t * std::cos(a), -1.0f + 17.0f * t * std::sin(a), z }, any(88, i, -20.0f, 20.0f), any(89, i, 0.0f, 360.0f), 10.0f);
		b.plate({ { s, -0.4f * s }, { 0.6f * s, 0.8f * s }, { -0.8f * s, 0.7f * s }, { -s, -0.6f * s } }, -0.5f * s, 0.7f * s, 0.0f, 0.25f * s);
	}
	b.level();
	b.loose = false;
}
// Broken masonry shovelled together.
void moundOfRubble(Builder &b)
{
	b.metre = 0.11f;
	b.on("MOUND");
	b.tint = { 0.42f, 0.345f, 0.25f, 0.97f, 0.0f, Earth, 0.52f, 0.44f, 0.33f, 0.2f };
	const Line foot = { { 12.6f, 1.0f }, { 11.0f, 7.0f }, { 9.0f, 12.0f }, { 1.0f, 12.0f }, { -6.0f, 10.6f }, { -12.6f, 11.0f }, { -11.4f, 2.0f }, { -12.6f, -7.0f }, { -9.0f, -12.6f }, { 0.0f, -11.0f }, { 9.0f, -12.4f }, { 10.4f, -6.0f } };
	heap(b, foot, { 0.0f, 0.0f }, 2.6f, 9, 0.7f);
	const Tint kinds[] = { { 0.80f, 0.71f, 0.56f, 0.9f, 0.0f, Plaster }, { 0.58f, 0.34f, 0.23f, 0.92f, 0.0f, Bare }, { 0.70f, 0.66f, 0.58f, 0.92f, 0.0f, Concrete }, { 0.50f, 0.31f, 0.20f, 0.92f, 0.0f, Brick, 0.66f, 0.60f, 0.50f }, { 0.86f, 0.80f, 0.68f, 0.9f, 0.0f, Plaster }, { 0.36f, 0.28f, 0.20f, 0.95f, 0.0f, Bare }, { 0.74f, 0.63f, 0.47f, 0.9f, 0.0f, Concrete } };
	b.loose = true;
	for (int k = 0; k < 7; ++k)
	{
		b.tint = kinds[k];
		for (int turn = 0; turn < 2; ++turn)
		{
			b.aim({ 0.0f, 0.0f, 0.0f }, any(91, k * 2 + turn, -26.0f, 26.0f), any(92, k * 2 + turn, 0.0f, 180.0f), any(93, k * 2 + turn, -24.0f, 24.0f));
			b.stamps.clear();
			V3 first;
			for (int i = 0; i < 8; ++i)
			{
				const int id = i + k * 20 + turn * 200;
				const float a = any(94, id, 0.0f, 6.2832f), r = 11.2f * std::sqrt(any(95, id)), z = 2.6f * (0.5f + 0.5f * std::cos(3.1415927f * std::pow(r / 12.0f, 0.85f)));
				const V3 p = { r * std::cos(a), r * std::sin(a), z + any(96, id, -0.1f, 0.35f) };
				if (i == 0)
					first = p;
				b.stamps.push_back({ b.part, p - first });
			}
			b.origin = first;
			const float s = k == 1 || k == 5 ? 0.75f : any(97, k * 2 + turn, 0.9f, 1.55f);
			b.plate({ { s * 1.3f, -0.6f * s }, { 1.1f * s, 0.7f * s }, { -0.9f * s, 0.8f * s }, { -1.35f * s, -0.2f * s }, { -0.7f * s, -0.75f * s } }, -0.45f * s, 0.45f * s, 0.0f, 0.15f * s);
		}
	}
	b.loose = false;
	b.level();
	b.use(kBar);
	b.rod({ 3.0f, 4.0f, 1.5f }, { 8.2f, 6.0f, 2.6f }, 0.13f, 5);
	b.rod({ -4.0f, -3.0f, 2.0f }, { -7.4f, -6.4f, 3.4f }, 0.13f, 5);
	b.tint = { 0.44f, 0.33f, 0.21f, 0.92f, 0.0f, Wood };
	b.aim({ 5.0f, -5.0f, 2.0f }, 12.0f, 65.0f, 10.0f);
	b.box(-4.0f, 3.0f, -0.5f, 0.5f, 0.0f, 0.3f);
	b.level();
}
void gravelHeap(Builder &b)
{
	b.metre = 0.11f;
	b.on("MOUND");
	const Tint gravel = { 0.56f, 0.56f, 0.57f, 0.95f, 0.0f, Earth, 0.38f, 0.38f, 0.40f, 0.045f };
	b.tint = gravel;
	heap(b, { { 6.2f, 0.4f }, { 5.0f, 1.8f }, { 2.6f, 2.4f }, { -0.6f, 2.4f }, { -2.6f, 1.6f }, { -3.3f, -0.6f }, { -2.4f, -2.4f }, { 0.2f, -3.1f }, { 3.0f, -2.6f }, { 5.4f, -1.4f } }, { 0.6f, -0.2f }, 3.5f, 5, 0.22f);
	const Tint kinds[] = { { 0.66f, 0.66f, 0.66f, 0.9f }, { 0.44f, 0.44f, 0.46f, 0.9f }, { 0.55f, 0.53f, 0.50f, 0.9f } };
	b.loose = true;
	for (int k = 0; k < 6; ++k)
	{
		b.tint = kinds[k % 3];
		b.aim({ 0.0f, 0.0f, 0.0f }, any(101, k, -30.0f, 30.0f), any(102, k, 0.0f, 180.0f), any(103, k, -30.0f, 30.0f));
		b.stamps.clear();
		V3 first;
		for (int i = 0; i < 24; ++i)
		{
			const int id = i + k * 20;
			const float a = any(104, id, 0.0f, 6.2832f), t = std::sqrt(any(105, id)), z = 3.5f * (0.5f + 0.5f * std::cos(3.1415927f * std::pow(t, 0.85f)));
			const V3 p = { 0.6f + (std::cos(a) > 0.0f ? 5.0f : 3.5f) * t * std::cos(a), -0.2f + 2.5f * t * std::sin(a), z + 0.05f };
			if (i == 0)
				first = p;
			b.stamps.push_back({ b.part, p - first });
		}
		b.origin = first;
		const float s = any(106, k, 0.18f, 0.34f);
		b.plate({ { s * 1.2f, -0.5f * s }, { 0.8f * s, 0.8f * s }, { -0.9f * s, 0.7f * s }, { -1.1f * s, -0.6f * s } }, -0.6f * s, 0.6f * s, 0.0f, 0.3f * s);
	}
	b.loose = false;
	b.level();
}

// Flat bits lying about on the ground: concrete, slate, glass, a bent pipe.
void litter(Builder &b, const std::vector<V3> &at) // x, y, how large
{
	const Tint kinds[] = { { 0.74f, 0.70f, 0.64f, 0.9f, 0.0f, Concrete }, { 0.30f, 0.33f, 0.34f, 0.8f }, { 0.84f, 0.80f, 0.70f, 0.9f, 0.0f, Plaster }, { 0.46f, 0.46f, 0.46f, 0.9f, 0.0f, Concrete } };
	int nth = 0;
	for (V3 p : at)
	{
		b.tint = kinds[nth % 4];
		Line plan;
		const int n = 5 + nth % 2;
		for (int i = 0; i < n; ++i)
		{
			const float a = 6.2831853f * (static_cast<float>(i) + any(111, nth * 9 + i, -0.28f, 0.28f)) / static_cast<float>(n), r = p.z * any(112, nth * 9 + i, 0.75f, 1.15f);
			plan.push_back({ p.x + r * std::cos(a), p.y + r * std::sin(a) });
		}
		b.plate(plan, -0.4f, 0.12f + 0.22f * p.z * any(113, nth), 0.0f, 0.08f);
		++nth;
	}
}
// A post of concrete torn off: how high each of its corners still stands; bars bent out of it.
void stub(Builder &b, const Standing &s, float half0, float half1, const std::vector<float> &tops, float bars, int seed)
{
	b.tint = kOldConcrete;
	const float mean = (tops[0] + tops[1] + tops[2] + tops[3]) * 0.25f;
	Ring low, up, rim;
	for (int i = 0; i < 4; ++i)
		for (int half = 0; half < 2; ++half)
		{
			const int k = (i + 1) % 4;
			const float sx[4] = { -1.0f, 1.0f, 1.0f, -1.0f }, sy[4] = { -1.0f, -1.0f, 1.0f, 1.0f }, f = 0.5f * static_cast<float>(half);
			const float x = sx[i] + (sx[k] - sx[i]) * f, y = sy[i] + (sy[k] - sy[i]) * f, h = tops[static_cast<size_t>(i)] + (tops[static_cast<size_t>(k)] - tops[static_cast<size_t>(i)]) * f + (half ? any(seed, i, -0.8f, 0.5f) : 0.0f), w = half0 + (half1 - half0) * h / mean, c = half ? 1.0f : 0.95f;
			low.push_back(s.at(half0 * x * c, half0 * y * c, 0.0f));
			up.push_back(s.at(w * x * c, w * y * c, h));
			rim.push_back(s.at(w * x * 0.62f, w * y * 0.62f, h - any(seed, 9 + i * 2 + half, 0.1f, 0.7f)));
		}
	b.loft({ low, up }, true, false);
	b.tint = kBroken;
	b.loft({ up, rim }, false, true);
	b.tint = kBar;
	for (int i = 0; bars > 0.0f && i < 4; ++i)
	{
		const float x = (i & 1 ? 0.6f : -0.6f) * half1, y = (i & 2 ? 0.6f : -0.6f) * half1, h = tops[i == 0 ? 0u : i == 1 ? 1u : i == 3 ? 2u : 3u];
		const V3 p = s.at(x, y, h - 1.2f), q = s.at(x * 1.1f, y * 1.1f, h + bars * any(seed, 30 + i, 0.4f, 1.0f)), e = q + s.side * (bars * any(seed, 40 + i, -0.9f, 0.9f)) + s.out * (bars * any(seed, 50 + i, -0.9f, 0.9f));
		b.rod(p, q, 0.11f, 5);
		b.rod(q, e, 0.11f, 5);
	}
}
void postsOne(Builder &b, bool more)
{
	b.metre = 0.11f;
	b.on("BITS", "DAMAGE BITS03", "DAMAGE BITS03");
	litter(b, { { -5.5f, -11.0f, 1.8f }, { -1.5f, -8.0f, 0.8f }, { 2.8f, -3.0f, 0.9f }, { -8.0f, 1.0f, 1.0f }, { -11.0f, 8.0f, 1.4f }, { -14.0f, 5.5f, 0.9f }, { -13.5f, 2.6f, 0.4f }, { -12.0f, -8.0f, 0.5f }, { -8.2f, 7.6f, 0.7f }, { -16.6f, 2.4f, 0.4f }, { 4.4f, -5.0f, 0.6f } });
	b.tint = { 0.27f, 0.29f, 0.30f, 0.7f, 0.3f };
	b.rod({ -8.6f, 3.6f, 0.45f }, { -14.4f, -0.8f, 0.5f }, 0.45f, 8);
	b.on("POSTS", "BOX01");
	stub(b, Standing({ -4.6f, -5.4f, -0.4f }, { -4.3f, -5.1f, 9.0f }, 45.0f), 2.75f, 2.4f, more ? std::vector<float>{ 6.8f, 8.6f, 10.2f, 7.2f } : std::vector<float>{ 7.8f, 8.4f, 10.3f, 9.6f }, more ? 1.0f : 0.0f, 3);
	stub(b, Standing({ -6.2f, 1.6f, 0.9f }, { 8.2f, 2.0f, 1.5f }), 1.3f, 1.9f, more ? std::vector<float>{ 14.6f, 10.4f, 9.2f, 12.6f } : std::vector<float>{ 14.2f, 14.5f, 14.0f, 13.6f }, more ? 0.0f : 0.6f, 5);
	stub(b, Standing({ -1.2f, -3.6f, -0.4f }, { -1.0f, -3.4f, 1.0f }, 15.0f), 1.6f, 1.45f, more ? std::vector<float>{ 1.2f, 3.4f, 1.6f, 0.8f } : std::vector<float>{ 2.9f, 3.3f, 3.0f, 2.7f }, 0.8f, 7);
}
void postsTwo(Builder &b, bool more)
{
	b.metre = 0.11f;
	b.on("BITS", "DAMAGE BITS03", "DAMAGE BITS03");
	litter(b, { { 3.0f, -14.0f, 1.9f }, { 7.6f, -8.6f, 1.0f }, { 10.2f, -3.2f, 1.1f }, { 5.0f, 0.6f, 1.3f }, { -5.8f, 5.9f, 1.6f }, { -9.4f, 2.4f, 1.1f }, { -8.6f, -1.2f, 0.4f }, { -3.2f, -12.0f, 0.9f }, { -13.4f, -1.6f, 0.4f }, { -7.6f, -10.6f, 0.5f } });
	b.tint = { 0.27f, 0.29f, 0.30f, 0.7f, 0.3f };
	b.rod({ -4.4f, 0.4f, 0.45f }, { -10.2f, -5.0f, 0.5f }, 0.45f, 8);
	b.on("POSTS", "BOX01");
	stub(b, Standing({ -0.8f, -0.6f, -0.3f }, { -0.6f, -0.7f, 9.0f }, 6.0f), 2.55f, 2.0f, more ? std::vector<float>{ 11.6f, 7.6f, 11.2f, 6.2f } : std::vector<float>{ 10.6f, 11.0f, 12.3f, 12.6f }, more ? 0.9f : 0.0f, 13);
	stub(b, Standing({ -3.6f, -7.0f, -0.6f }, { 0.6f, -6.6f, 5.0f }, 4.0f), 2.3f, 2.1f, more ? std::vector<float>{ 3.2f, 6.2f, 4.0f, 6.8f } : std::vector<float>{ 6.4f, 5.6f, 6.0f, 6.9f }, 1.0f, 15);
	stub(b, Standing({ 3.2f, -3.4f, -0.3f }, { 3.3f, -3.3f, 1.0f }, -6.0f), 1.55f, 1.4f, { 3.1f, 3.0f, 3.6f, 3.4f }, 0.0f, 17);
}
void postsOneWhole(Builder &b) { postsOne(b, false); }
void postsOneBroken(Builder &b) { postsOne(b, true); }
void postsTwoWhole(Builder &b) { postsTwo(b, false); }
void postsTwoBroken(Builder &b) { postsTwo(b, true); }

const Tint kBurntTin = { 0.27f, 0.20f, 0.17f, 0.85f, 0.3f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.85f }, kChar = { 0.075f, 0.068f, 0.062f, 0.95f }, kOldWood = { 0.36f, 0.27f, 0.185f, 0.93f, 0.0f, Wood };

// A car burnt out: down on its rims, no glass, its bonnet sprung, springs of the seats.
void burntCar(Builder &b, V3 at, float left)
{
	b.aim(at, 1.5f, left, 2.5f);
	b.use(kChar);
	b.box(-7.0f, 7.4f, -3.3f, 3.3f, 0.5f, 2.6f); // what is under it, black
	b.tint = kBurntTin;
	auto arch = [](Line &l, float x) { // over a wheel, from front to back or the other way
		for (int i = 0; i <= 5; ++i)
		{
			const float a = 3.1415927f * static_cast<float>(i) / 5.0f;
			l.push_back({ x - 1.75f * std::cos(a), 0.7f + 1.75f * std::sin(a) });
		}
	};
	Line side = { { -8.9f, 0.8f } };
	arch(side, -5.4f);
	arch(side, 5.6f);
	side.insert(side.end(), { { 8.9f, 0.8f }, { 9.1f, 1.9f }, { 8.8f, 3.1f }, { 4.0f, 3.75f }, { -5.0f, 3.9f }, { -8.8f, 3.5f }, { -9.1f, 2.0f } });
	b.stamps = { { b.part } };
	for (float s : { -1.0f, 1.0f })
		b.slab(side, s > 0.0f ? 3.2f : -4.25f, s > 0.0f ? 4.25f : -3.2f, 0.25f);
	b.box(-9.0f, -8.3f, -3.4f, 3.4f, 1.0f, 3.4f, 0.15f);
	b.box(8.3f, 9.0f, -3.4f, 3.4f, 1.1f, 2.0f, 0.15f);
	b.plate({ { -8.7f, -3.4f }, { -5.0f, -3.4f }, { -5.0f, 3.4f }, { -8.7f, 3.4f } }, 3.4f, 3.75f, 0.1f); // boot
	b.tint = toned(kBurntTin, 1.2f);
	b.block({ { { 3.9f, -3.3f, 3.6f }, { 3.9f, 3.3f, 3.6f }, { 3.9f, 3.3f, 3.85f }, { 3.9f, -3.3f, 3.85f } }, { { 6.6f, -3.3f, 4.0f }, { 6.6f, 3.3f, 4.5f }, { 6.6f, 3.3f, 4.7f }, { 6.6f, -3.3f, 4.2f } }, { { 8.5f, -3.1f, 3.9f }, { 8.5f, 3.2f, 4.9f }, { 8.5f, 3.2f, 5.1f }, { 8.5f, -3.1f, 4.1f } } });
	// Roof on its posts, sunk in the middle.
	b.tint = kBurntTin;
	auto roof = [&](float x, float w, float z, float sag) { return Ring{ { x, -w, z - 0.3f }, { x, 0.0f, z - 0.3f - sag }, { x, w, z - 0.3f }, { x, w, z }, { x, 0.0f, z - sag + 0.05f }, { x, -w, z } }; };
	b.block({ roof(-3.6f, 2.7f, 6.2f, 0.1f), roof(-1.4f, 2.9f, 6.6f, 0.55f), roof(0.8f, 2.8f, 6.45f, 0.3f) });
	for (float s : { -1.0f, 1.0f })
	{
		auto post = [&](V3 p, V3 q) { b.rod({ p.x, p.y * s, p.z }, { q.x, q.y * s, q.z }, 0.24f, 5); };
		post({ 3.7f, 3.7f, 3.7f }, { 0.8f, 2.7f, 6.3f });
		post({ -1.2f, 3.8f, 3.7f }, { -1.4f, 2.8f, 6.4f });
		post({ -5.4f, 3.6f, 3.7f }, { -3.6f, 2.6f, 6.1f });
	}
	b.tint = kBar; // seats burnt down to their frames
	for (float x : { 0.9f, -3.4f })
		for (float y : { -1.8f, 1.8f })
		{
			b.box(x - 1.0f, x + 0.9f, y - 1.2f, y + 1.2f, 2.5f, 2.9f);
			b.plaque({ x - 1.0f, y, 3.9f }, kLeft, unit(V3{ -0.2f, 0.0f, 1.0f }), 2.2f, 2.2f, 0.2f);
		}
	b.tint = { 0.30f, 0.24f, 0.20f, 0.7f, 0.5f, Bare, 0.0f, 0.0f, 0.0f, 0.0f, 0.8f };
	for (float x : { -5.4f, 5.6f })
		for (float s : { -1.0f, 1.0f })
			b.turned({ x, 3.3f * s, 0.85f }, { x, 4.2f * s, 0.85f }, { { 0.0f, 1.0f }, { 0.4f, 0.8f }, { 0.75f, 0.85f }, { 0.8f, 1.15f }, { 1.0f, 1.15f } }, 10);
	b.tint = kChar;
	for (float s : { -1.0f, 1.0f })
		b.turned({ 8.9f, 2.7f * s, 2.5f }, { 9.1f, 2.7f * s, 2.5f }, { { 0.0f, 0.55f }, { 1.0f, 0.55f } }, 8);
	b.box(8.9f, 9.08f, -1.8f, 1.8f, 2.1f, 2.8f);
	b.level();
}
// Tyres in a pile, one shifted on the next.
void tyrePile(Builder &b, V3 at, float r, int n, float each)
{
	for (int i = 0; i < n; ++i)
	{
		const V3 c = at + V3{ any(121, i, -0.25f, 0.25f), any(122, i, -0.25f, 0.25f), each * static_cast<float>(i) };
		const Standing s(c, c + kUp);
		b.tint = toned(kRubber, any(123, i, 0.8f, 1.5f));
		b.skin({ s.round(r * 0.56f, each * 0.18f, 12), s.round(r * 0.70f, 0.02f, 12), s.round(r * 0.95f, each * 0.10f, 12), s.round(r, each * 0.28f, 12), s.round(r, each * 0.70f, 12), s.round(r * 0.95f, each * 0.90f, 12), s.round(r * 0.70f, each * 0.98f, 12), s.round(r * 0.56f, each * 0.80f, 12), s.round(r * 0.54f, each * 0.3f, 12) }, false, false, 0.7f);
	}
	b.tint = kChar;
	b.turned(at + kUp * 0.1f, at + kUp * (each * (static_cast<float>(n) - 0.6f)), { { 0.0f, r * 0.57f }, { 1.0f, r * 0.57f } }, 10);
}
// A long fence knocked together from planks and iron: from, to; how high and how thick; iron: more of that.
void barrier(Builder &b, V3 from, V3 to, float high, float thick, bool iron, int seed)
{
	const V3 d = to - from;
	const float length = std::sqrt(dot(d, d)), turn = std::atan2(d.y, d.x) * 57.29578f, w = thick * 0.5f;
	b.aim(from, 0.0f, turn);
	const Tint sheet = { 0.42f, 0.36f, 0.32f, 0.85f, 0.3f, Scrap, 0.36f, 0.17f, 0.08f }, plank = kOldWood;
	b.tint = plank;
	const int bays = static_cast<int>(length / 5.2f);
	for (int i = 0; i <= bays; ++i)
	{
		const float x = 0.35f + (length - 0.7f) * static_cast<float>(i) / static_cast<float>(bays);
		b.box(x - 0.35f, x + 0.35f, -w * 0.62f, w * 0.62f, -1.0f, high * any(seed, i, 0.90f, 1.0f), 0.08f);
	}
	for (float s : { -1.0f, 1.0f })
	{
		float x = 0.1f;
		int nth = s > 0.0f ? 40 : 0;
		while (x < length - 1.5f)
		{
			// Now a sheet of iron, now a few boards one over the other.
			const float l = std::min(any(seed, nth, 5.5f, 9.0f), length - 0.1f - x);
			if (any(seed, nth + 1) < (iron ? 0.72f : 0.5f))
			{
				b.tint = sheet;
				b.plaque({ x + l * 0.5f, s * w * 0.62f, high * 0.47f }, s > 0.0f ? kAft : kFore, unit(V3{ any(seed, nth + 2, -0.03f, 0.03f), 0.0f, 1.0f }), l + 0.4f, high * any(seed, nth + 3, 0.84f, 0.95f), 0.22f);
			}
			else
				for (int k = 0; k < 4; ++k)
				{
					b.tint = toned(plank, any(seed, nth * 5 + k + 100, 0.45f, 1.35f));
					b.plaque({ x + l * 0.5f, s * w * 0.62f, high * (0.13f + 0.235f * static_cast<float>(k)) }, s > 0.0f ? kAft : kFore, unit(V3{ any(seed, nth * 5 + k + 200, -0.02f, 0.02f), 0.0f, 1.0f }), l + any(seed, nth * 5 + k + 300, -0.8f, 0.6f), high * 0.215f, 0.32f);
				}
			x += l;
			nth += 2;
		}
	}
	b.tint = toned(plank, 1.2f);
	b.box(0.0f, length, -w, w, high * 0.97f, high * 0.97f + 0.4f, 0.08f);
	b.level();
}
void burntRubbleOne(Builder &b)
{
	b.metre = 0.11f;
	b.on("BITS", "DAMAGE BITS03", "DAMAGE BITS03");
	litter(b, { { 9.6f, -8.4f, 0.7f }, { 7.0f, -11.4f, 0.8f }, { 11.0f, -10.4f, 0.4f }, { 4.4f, -9.0f, 0.5f }, { 0.6f, -1.2f, 0.9f }, { -1.8f, 1.6f, 0.7f }, { -3.6f, -0.6f, 0.5f }, { 1.6f, -4.0f, 0.4f }, { -10.8f, 4.8f, 0.8f }, { -13.2f, 7.0f, 0.5f }, { -9.4f, 7.6f, 0.4f }, { -12.0f, 1.8f, 0.5f } });
	b.tint = kBar;
	b.rod({ 5.0f, -8.0f, 0.3f }, { 9.2f, -9.8f, 0.3f }, 0.2f, 5);
	b.rod({ -11.6f, 5.6f, 0.3f }, { -13.6f, 3.6f, 0.3f }, 0.2f, 5);
	b.on("CAR", "BOX01");
	b.tint = kBurntTin;
	burntCar(b, { -29.7f, 0.0f, -0.6f }, 28.0f);
	b.on("TYRES", "PMRUBBLE2");
	tyrePile(b, { -15.45f, 0.45f, 0.0f }, 2.1f, 4, 1.27f);
	b.on("FENCE", "OBJECT01");
	barrier(b, { 1.4f, 3.9f, 0.0f }, { 39.4f, -1.2f, 0.0f }, 6.0f, 3.3f, false, 133);
	// A trestle with a striped board.
	b.on("TRESTLE", "OBJECT02");
	b.tint = kOldWood;
	for (float x : { -8.3f, -2.5f })
	{
		b.rod({ x, -3.0f, -0.4f }, { x, -1.9f, 5.2f }, 0.24f, 5);
		b.rod({ x, -0.8f, -0.4f }, { x, -1.9f, 5.2f }, 0.24f, 5);
		b.rod({ x, -2.6f, 1.7f }, { x, -1.2f, 1.7f }, 0.2f, 5);
	}
	b.rod({ -8.3f, -1.9f, 1.7f }, { -2.5f, -1.9f, 1.7f }, 0.2f, 5);
	b.tint = kWhite;
	b.box(-8.7f, -2.1f, -2.15f, -1.65f, 3.9f, 5.6f, 0.05f);
	b.tint = { 0.80f, 0.30f, 0.08f, 0.6f };
	for (int i = 0; i < 4; ++i)
		for (V3 out : { kRight, kLeft })
			b.plaque({ -7.7f + 1.55f * static_cast<float>(i), -1.9f + 0.25f * out.y, 4.75f }, cross(kUp, out), kUp, { { -0.75f, -0.80f }, { 0.05f, -0.80f }, { 0.75f, 0.80f }, { -0.05f, 0.80f } }, 0.03f);
}
void burntRubbleTwo(Builder &b)
{
	b.metre = 0.11f;
	b.on("BITS", "DAMAGE BITS03", "DAMAGE BITS03");
	litter(b, { { 13.0f, -7.0f, 0.8f }, { 10.4f, -9.4f, 0.8f }, { 15.0f, -10.0f, 0.4f }, { 8.8f, -5.4f, 0.5f }, { 0.4f, 11.0f, 0.8f }, { -1.6f, 8.4f, 0.8f }, { 2.6f, 8.0f, 0.4f }, { -18.6f, -1.0f, 0.8f }, { -21.0f, -3.4f, 0.7f }, { -19.0f, -5.4f, 0.6f }, { -22.6f, -0.8f, 0.5f } });
	b.tint = kBar;
	b.rod({ 11.8f, -5.4f, 0.3f }, { 9.0f, -8.0f, 0.3f }, 0.2f, 5);
	b.rod({ 1.8f, 9.6f, 0.3f }, { -2.0f, 10.8f, 0.3f }, 0.2f, 5);
	b.on("CAR", "BOX01");
	b.tint = kBurntTin;
	burntCar(b, { -9.2f, -1.9f, -0.9f }, 28.0f);
	b.on("FENCE", "PMRUBBLE2");
	tyrePile(b, { -21.9f, 5.7f, 0.0f }, 2.15f, 4, 1.2f);
	b.tint = kOldWood; // a lid of boards on them
	b.aim({ -21.9f, 5.7f, 4.85f }, 5.0f, 30.0f);
	for (int i = 0; i < 3; ++i)
		b.box(-2.1f, 2.1f, -1.9f + 1.3f * static_cast<float>(i), -0.7f + 1.3f * static_cast<float>(i), 0.0f, 0.3f, 0.05f);
	b.level();
	barrier(b, { 1.4f, 1.6f, 0.0f }, { 20.8f, -1.2f, 0.0f }, 5.1f, 1.7f, true, 137);
	// A crate on end, its boards framed.
	b.aim({ 23.2f, 1.2f, 0.0f }, 0.0f, -7.0f);
	b.tint = kOldWood;
	b.box(-2.1f, 2.1f, -0.85f, 0.85f, 0.0f, 4.2f);
	b.tint = toned(kOldWood, 1.35f);
	for (float s : { -1.0f, 1.0f })
	{
		const V3 out = s > 0.0f ? kLeft : kRight, r = cross(kUp, out);
		for (float z : { 0.4f, 3.8f })
			b.plaque({ 0.0f, 0.85f * s, z }, r, kUp, 4.4f, 0.7f, 0.25f);
		for (float x : { -1.85f, 1.85f })
			b.plaque({ x, 0.85f * s, 2.1f }, r, kUp, 0.7f, 2.8f, 0.25f);
		b.plaque({ 0.0f, 0.85f * s, 2.1f }, unit(V3{ r.x * 0.8f, 0.0f, 0.75f }), unit(V3{ -r.x * 0.75f, 0.0f, 0.8f }), 4.2f, 0.6f, 0.18f);
	}
	b.level();
}

// ---- Statues --------------------------------------------------------------------------------------

// What follows is a figure: x where it looks, y to its left, 16 from its soles to the crown of its head.
void pose(Builder &b, V3 at, float left, float size, float up = 0.0f, float roll = 0.0f)
{
	b.aim(at, up, left, roll);
	b.ax = b.ax * size;
	b.ay = b.ay * size;
	b.az = b.az * size;
}
struct Fold { float z, x, out, side, deep = 0.0f; };
// Cloth or armour round the trunk: heights, how far forward, how deep and wide, how deep its folds are.
void clad(Builder &b, const std::vector<Fold> &at, int folds = 0, float turn = 0.0f, float twist = 0.0f, bool below = true, bool above = true, int n = 16)
{
	std::vector<Ring> rings;
	const int points = folds ? folds * 2 : n;
	for (const Fold &f : at)
	{
		Ring r;
		for (int i = 0; i < points; ++i)
		{
			const float a = 6.2831853f * (static_cast<float>(i) + 0.5f) / static_cast<float>(points), c = std::cos(a), s = std::sin(a), t = a + turn + twist * f.z;
			const float k = 1.0f - f.deep * (((i & 1) ? 1.0f : 0.0f) + 0.5f * std::sin(t * 3.0f) - 0.2f);
			r.push_back({ f.x + f.out * k * std::copysign(std::pow(std::fabs(c), 0.87f), c), f.side * k * std::copysign(std::pow(std::fabs(s), 0.87f), s), f.z });
		}
		rings.push_back(r);
	}
	b.skin(rings, below, above, folds ? 0.9f : 1.0f);
}
void sculptedArm(Builder &b, V3 shoulder, V3 elbow, V3 wrist, float thick, float sleeve = 1.0f, bool hand = true)
{
	const V3 out = unit(cross(cross(elbow - shoulder, wrist - elbow) + V3{ 0.001f, 0.0f, 0.001f }, elbow - shoulder)) * -1.0f;
	limb(b, shoulder, elbow, out, { { -0.10f, thick * 0.7f, thick * 0.7f }, { 0.08f, thick * 1.12f, thick * 1.1f }, { 0.5f, thick * 0.98f, thick * 0.92f }, { 1.0f, thick * 0.86f, thick * 0.82f }, { 1.08f, thick * 0.5f, thick * 0.5f } });
	limb(b, elbow, wrist, out, { { -0.10f, thick * 0.55f, thick * 0.55f }, { 0.0f, thick * 0.84f, thick * 0.82f }, { 0.3f, thick * 0.90f * sleeve, thick * 0.84f * sleeve }, { 0.92f, thick * 0.60f * sleeve * sleeve, thick * 0.60f * sleeve * sleeve }, { 1.0f, thick * 0.5f, thick * 0.5f } });
	if (hand)
		limb(b, wrist, wrist + unit(wrist - elbow) * 1.15f, out, { { -0.1f, 0.24f, 0.24f }, { 0.2f, 0.36f, 0.27f }, { 0.6f, 0.44f, 0.30f }, { 0.9f, 0.36f, 0.26f }, { 1.0f, 0.18f, 0.16f } }, 7);
}
// A head on its neck, chin at z; the face of no one.
void sculptedHead(Builder &b, V3 at, bool hair = true)
{
	const Tint stone = b.tint;
	auto ring = [&](float z, float out, float side, float shift, int n = 12) { return hoop(at + V3{ shift, 0.0f, z }, kUp, kFore, out, side, n, 2.4f); };
	b.skin({ ring(-0.9f, 0.62f, 0.66f, -0.25f), ring(-0.2f, 0.50f, 0.52f, -0.18f), ring(0.15f, 0.52f, 0.52f, -0.15f) }, false, false, 1.0f);
	b.skin({ ring(-0.02f, 0.42f, 0.30f, 0.22f), ring(0.12f, 0.66f, 0.46f, 0.16f), ring(0.45f, 0.80f, 0.60f, 0.06f), ring(0.85f, 0.85f, 0.68f, 0.0f), ring(1.15f, 0.84f, 0.71f, -0.02f), ring(1.32f, 0.90f, 0.73f, -0.02f), ring(1.65f, 0.86f, 0.71f, -0.05f), ring(1.95f, 0.64f, 0.54f, -0.08f), ring(2.10f, 0.28f, 0.24f, -0.10f) }, true, true, 1.0f);
	const V3 f = at + kFore * 0.84f;
	b.skin({ { f + V3{ -0.12f, -0.10f, 1.22f }, f + V3{ -0.12f, 0.10f, 1.22f }, f + V3{ 0.05f, 0.0f, 1.22f } }, { f + V3{ -0.14f, -0.17f, 0.78f }, f + V3{ -0.14f, 0.17f, 0.78f }, f + V3{ 0.24f, 0.0f, 0.82f } }, { f + V3{ -0.14f, -0.12f, 0.70f }, f + V3{ -0.14f, 0.12f, 0.70f }, f + V3{ 0.04f, 0.0f, 0.70f } } }, true, true, 0.6f); // nose
	b.tint = toned(stone, 0.45f);
	for (float s : { -1.0f, 1.0f })
		b.plaque(f + V3{ -0.10f, 0.30f * s, 1.12f }, unit(V3{ -0.38f * s, 1.0f, 0.0f }), kUp, { { -0.17f, -0.03f }, { 0.0f, -0.10f }, { 0.17f, -0.03f }, { 0.0f, 0.07f } }, 0.05f);
	b.plaque(f + V3{ -0.05f, 0.0f, 0.50f }, kLeft, kUp, 0.42f, 0.06f, 0.05f);
	b.tint = stone;
	for (float s : { -1.0f, 1.0f })
		b.skin({ hoop(at + V3{ -0.02f, 0.70f * s, 0.75f }, kUp, kFore, 0.10f, 0.06f, 6), hoop(at + V3{ -0.05f, 0.76f * s, 1.0f }, kUp, kFore, 0.18f, 0.08f, 6), hoop(at + V3{ -0.07f, 0.74f * s, 1.25f }, kUp, kFore, 0.14f, 0.06f, 6) }, true, true, 0.8f);
	if (hair)
	{
		b.tint = toned(stone, 0.82f);
		b.skin({ ring(0.55f, 0.52f, 0.70f, -0.44f), ring(0.95f, 0.58f, 0.80f, -0.42f), ring(1.42f, 0.72f, 0.82f, -0.30f), ring(1.62f, 0.94f, 0.80f, -0.07f), ring(1.98f, 0.76f, 0.64f, -0.10f), ring(2.18f, 0.34f, 0.30f, -0.14f) }, true, true, 0.9f);
		b.tint = stone;
	}
}
// A leg and its shoe; at the ankle: which way the foot points.
void sculptedLeg(Builder &b, V3 hip, V3 knee, V3 ankle, float thick, float foot = 1.9f, V3 toes = kFore)
{
	limb(b, hip, knee, kFore, { { 0.0f, thick * 1.15f, thick * 1.1f }, { 0.5f, thick, thick * 0.95f }, { 1.0f, thick * 0.80f, thick * 0.76f }, { 1.06f, thick * 0.5f, thick * 0.5f } });
	limb(b, knee, ankle, kFore, { { -0.08f, thick * 0.5f, thick * 0.5f }, { 0.0f, thick * 0.80f, thick * 0.76f }, { 0.35f, thick * 0.84f, thick * 0.76f, -0.06f }, { 1.0f, thick * 0.52f, thick * 0.52f } });
	const V3 up = unit(cross(toes, cross(kUp, toes)));
	std::vector<Ring> r;
	for (const Hoop &h : { Hoop{ -0.32f, 0.36f, 0.34f }, Hoop{ 0.0f, 0.48f, 0.44f }, Hoop{ 0.35f, 0.42f, 0.44f, -0.08f }, Hoop{ 0.75f, 0.26f, 0.50f, -0.24f }, Hoop{ 1.0f, 0.14f, 0.32f, -0.36f } })
		r.push_back(hoop(ankle + toes * (foot * h.at) + up * (h.shift - 0.32f), toes, up, h.out, h.side, 8));
	b.skin(r, true, true, 1.0f);
}
// A broken face where a limb came away.
void broken(Builder &b, V3 at, V3 way, float r, int seed)
{
	const Tint was = b.tint;
	b.tint = toned(was, 1.25f);
	const Standing s(at - unit(way) * 0.3f, at);
	Ring low, up;
	for (int i = 0; i < 9; ++i)
	{
		const float a = 6.2831853f * static_cast<float>(i) / 9.0f, k = r * any(seed, i, 0.86f, 1.12f);
		low.push_back(s.at(k * std::cos(a), k * std::sin(a), 0.0f));
		up.push_back(s.at(k * 0.72f * std::cos(a), k * 0.72f * std::sin(a), any(seed, 20 + i, 0.25f, 0.95f)));
	}
	b.loft({ low, up });
	b.tint = was;
}
// Small plates in rows round the trunk, one row over the next; at each: height, depth and width there.
void plated(Builder &b, const std::vector<Fold> &rows, int n, float high)
{
	const Tint was = b.tint;
	for (size_t k = 0; k < rows.size(); ++k)
	{
		const Fold &f = rows[k];
		b.tint = toned(was, 1.12f);
		for (int i = 0; i < n; ++i)
		{
			const float a = 6.2831853f * (static_cast<float>(i) + (k & 1u ? 0.5f : 0.0f)) / static_cast<float>(n), c = std::cos(a), s = std::sin(a);
			const V3 out = unit(V3{ c / f.out, s / f.side, 0.0f }), p = { f.x + f.out * c, f.side * s, f.z };
			const float w = 6.2831853f * 0.5f * (f.out + f.side) / static_cast<float>(n) * 0.80f;
			b.plaque(p, cross(kUp, out), unit(kUp - out * 0.12f), { { -w * 0.5f, -high * 0.36f }, { -w * 0.3f, -high * 0.5f }, { w * 0.3f, -high * 0.5f }, { w * 0.5f, -high * 0.36f }, { w * 0.5f, high * 0.5f }, { -w * 0.5f, high * 0.5f } }, 0.11f);
		}
	}
	b.tint = was;
}

const Tint kClay = { 0.415f, 0.485f, 0.515f, 0.88f, 0.0f, Plaster }, kClayPale = { 0.575f, 0.61f, 0.575f, 0.88f, 0.0f, Plaster };

// A warrior of baked clay from the waist up: quilted coat, plates, scarf, his hair in a knot.
void clayTrunk(Builder &b)
{
	clad(b, { { 7.4f, 0.0f, 1.30f, 1.78f }, { 9.6f, 0.02f, 1.08f, 1.52f }, { 11.6f, 0.06f, 1.24f, 1.76f }, { 12.8f, 0.0f, 1.06f, 1.74f }, { 13.5f, -0.10f, 0.72f, 1.10f } });
	plated(b, { { 7.6f, 0.0f, 1.32f, 1.80f }, { 8.5f, 0.0f, 1.22f, 1.68f }, { 9.4f, 0.02f, 1.12f, 1.58f }, { 10.3f, 0.03f, 1.17f, 1.65f }, { 11.2f, 0.05f, 1.24f, 1.75f }, { 12.1f, 0.03f, 1.20f, 1.76f } }, 13, 0.98f);
	clad(b, { { 13.1f, 0.0f, 0.84f, 1.02f, 0.05f }, { 13.5f, 0.0f, 0.92f, 1.00f, 0.08f }, { 13.95f, -0.04f, 0.72f, 0.76f, 0.05f } }, 8);
	sculptedHead(b, { 0.10f, 0.0f, 14.0f });
	b.skin({ hoop({ -0.10f, -0.22f, 15.95f }, kUp, kFore, 0.40f, 0.40f, 8), hoop({ -0.12f, -0.26f, 16.35f }, kUp, kFore, 0.46f, 0.46f, 8), hoop({ -0.14f, -0.28f, 16.75f }, kUp, kFore, 0.26f, 0.26f, 8) }, true, true, 0.9f);
	b.box(-0.24f, 0.0f, -0.80f, 0.26f, 16.25f, 16.42f);
	const Tint was = b.tint; // moustache
	b.tint = toned(was, 0.6f);
	b.plaque({ 0.96f, 0.0f, 14.64f }, kLeft, kUp, { { -0.36f, -0.10f }, { 0.0f, 0.0f }, { 0.36f, -0.10f }, { 0.30f, 0.0f }, { 0.0f, 0.09f }, { -0.30f, 0.0f } }, 0.05f);
	b.tint = was;
}
void clayShoulder(Builder &b, V3 shoulder, V3 elbow)
{
	const V3 d = unit(elbow - shoulder);
	for (int i = 0; i < 4; ++i)
	{
		const V3 c = shoulder + d * (0.12f + 0.52f * static_cast<float>(i));
		b.skin({ hoop(c, d, kUp, 0.86f, 0.80f, 8), hoop(c + d * 0.46f, d, kUp, 0.95f, 0.88f, 8), hoop(c + d * 0.58f, d, kUp, 0.80f, 0.74f, 8) }, true, true, 0.6f);
	}
}
void claySoldier(Builder &b, bool damaged)
{
	b.metre = 0.11f;
	b.on("STATUE");
	b.use(kClay);
	b.box(-2.5f, 2.5f, -1.9f, 1.4f, -0.4f, 0.35f, 0.12f);
	pose(b, { 0.0f, 0.0f, 0.3f }, -90.0f, 0.83f);
	for (float s : { -1.0f, 1.0f })
		sculptedLeg(b, { 0.0f, 0.86f * s, 7.4f }, { 0.12f, 0.95f * s, 4.2f }, { -0.05f, 1.0f * s, 0.95f }, 0.92f);
	clad(b, { { 4.5f, 0.0f, 1.75f, 2.20f, 0.16f }, { 5.4f, 0.0f, 1.62f, 2.05f, 0.13f }, { 7.0f, 0.0f, 1.30f, 1.78f, 0.05f }, { 7.8f, 0.0f, 1.22f, 1.68f } }, 13, 0.4f, 0.1f);
	clayTrunk(b);
	const V3 sl = { 0.0f, 1.85f, 12.75f }, el = { 1.5f, 2.9f, 10.4f }, wl = { 4.1f, 3.0f, 9.6f }, sr = { 0.0f, -1.85f, 12.75f }, er = { -0.35f, -2.55f, 9.6f }, wr = { 0.5f, -2.45f, 6.9f };
	sculptedArm(b, sl, el, wl, 0.66f, 1.12f);
	sculptedArm(b, sr, er, wr, 0.66f, 1.12f, !damaged);
	clayShoulder(b, sl, el);
	clayShoulder(b, sr, er);
	if (damaged)
		broken(b, wr, wr - er, 0.5f, 3);
	// His spear, or what is left of it.
	b.rod({ 4.75f, 3.05f, -0.2f }, { 4.75f, 3.05f, damaged ? 11.2f : 18.6f }, 0.15f, 7);
	auto point = [&](V3 p, V3 d) {
		const V3 side = unit(cross(d, std::fabs(d.z) > 0.7f ? kFore : kUp)), flat = cross(side, d);
		auto at = [&](float h, float w) { return Ring{ p + d * h - side * w, p + d * h - flat * (w * 0.35f), p + d * h + side * w, p + d * h + flat * (w * 0.35f) }; };
		b.block({ at(-0.3f, 0.16f), at(0.35f, 0.40f), at(2.2f, 0.03f) });
	};
	if (!damaged)
		point({ 4.75f, 3.05f, 18.5f }, kUp);
	else
	{
		b.level();
		b.origin = { 0.0f, 0.0f, 0.0f };
		b.rod({ -2.7f, -3.4f, 0.15f }, { 0.8f, -4.1f, 0.15f }, 0.13f, 6);
		point({ -2.7f, -3.4f, 0.15f }, unit(V3{ -0.6f, 0.8f, 0.0f }));
		strewn(b, { { -1.6f, -2.8f, 1.2f }, { 2.2f, -2.8f, 1.0f } }, 6, 151, kClay, 0.3f);
	}
	b.level();
}
void claySoldierWhole(Builder &b) { claySoldier(b, false); }
void claySoldierBroken(Builder &b) { claySoldier(b, true); }

// A rider of the same army on his horse. x: where the horse looks.
void clayRider(Builder &b, bool damaged)
{
	b.metre = 0.11f;
	b.on("STATUE");
	b.use(kClayPale);
	b.box(-8.2f, 9.2f, -2.6f, 2.6f, -3.6f, -2.5f, 0.2f);
	b.aim({ 0.0f, 0.0f, 0.0f }, 0.0f, 180.0f);
	auto along = [&](const std::vector<std::array<float, 4>> &at) { // x, z, half its height and breadth
		std::vector<Ring> r;
		for (const auto &q : at)
			r.push_back(hoop({ q[0], 0.0f, q[1] }, kFore, kUp, q[2], q[3], 14, 2.3f));
		return r;
	};
	b.skin(along({ { { -9.6f, 9.0f, 0.7f, 0.6f }, { -9.1f, 8.8f, 1.8f, 1.5f }, { -7.6f, 8.6f, 2.55f, 2.35f }, { -5.2f, 8.3f, 2.75f, 2.6f }, { -2.4f, 7.9f, 2.6f, 2.5f }, { 0.6f, 7.8f, 2.7f, 2.6f }, { 3.0f, 8.2f, 3.0f, 2.55f }, { 5.0f, 8.8f, 2.6f, 2.1f }, { 6.2f, 9.2f, 1.5f, 1.3f } } }), true, true, 1.1f);
	const V3 bow = unit(V3{ 1.0f, 0.0f, -0.35f });
	b.skin({ hoop({ 3.2f, 0.0f, 9.4f }, { 0.5f, 0.0f, 1.0f }, bow, 2.9f, 1.85f, 12), hoop({ 4.0f, 0.0f, 11.4f }, { 0.4f, 0.0f, 1.0f }, bow, 2.05f, 1.25f, 12), hoop({ 4.6f, 0.0f, 13.4f }, { 0.35f, 0.0f, 1.0f }, bow, 1.62f, 0.98f, 12), hoop({ 5.1f, 0.0f, 15.2f }, { 0.4f, 0.0f, 1.0f }, bow, 1.35f, 0.86f, 12), hoop({ 5.5f, 0.0f, 16.5f }, { 0.7f, 0.0f, 0.7f }, bow, 0.9f, 0.7f, 12) }, false, true, 1.1f);
	const V3 nose = unit(V3{ 0.72f, 0.0f, -0.69f }), brow = { 0.69f, 0.0f, 0.72f };
	const V3 poll = { 5.0f, 0.0f, 16.2f };
	auto muzzle = [&](float t, float a, float w, float shift) { return hoop(poll + nose * t + brow * shift, nose, brow, a, w, 10, 2.5f); };
	b.skin({ muzzle(-0.4f, 0.6f, 0.55f, 0.0f), muzzle(0.3f, 1.05f, 0.86f, 0.0f), muzzle(1.4f, 1.28f, 0.88f, -0.05f), muzzle(2.6f, 0.92f, 0.64f, 0.12f), muzzle(3.8f, 0.70f, 0.56f, 0.12f), muzzle(4.6f, 0.66f, 0.62f, 0.06f), muzzle(5.0f, 0.36f, 0.40f, 0.0f) }, true, true, 1.0f);
	for (float s : { -1.0f, 1.0f })
	{
		b.skin({ hoop({ 4.9f, 0.48f * s, 16.8f }, kUp, kFore, 0.26f, 0.22f, 6), hoop({ 4.95f, 0.56f * s, 17.5f }, kUp, kFore, 0.28f, 0.18f, 6), hoop({ 5.15f, 0.58f * s, 18.2f }, kUp, kFore, 0.05f, 0.05f, 6) }, true, true, 0.8f);
		const Tint was = b.tint;
		b.tint = toned(was, 0.5f);
		b.plaque(poll + nose * 1.25f + brow * 0.5f + kLeft * (0.82f * s), s > 0.0f ? nose * -1.0f : nose, brow, { { -0.26f, 0.0f }, { 0.0f, -0.16f }, { 0.26f, 0.0f }, { 0.0f, 0.16f } }, 0.08f);
		b.plaque(poll + nose * 4.55f + brow * 0.45f + kLeft * (0.55f * s), s > 0.0f ? nose * -1.0f : nose, brow, { { -0.13f, 0.0f }, { 0.0f, -0.11f }, { 0.13f, 0.0f }, { 0.0f, 0.11f } }, 0.06f);
		b.tint = was;
		// Forelegs, hind legs.
		auto leg = [&](const std::vector<std::array<float, 5>> &q) { // x, y, z, half its depth and breadth
			std::vector<Ring> r;
			for (size_t i = 0; i < q.size(); ++i)
			{
				const size_t a = i ? i - 1u : 0u, c = std::min(i + 1u, q.size() - 1u);
				r.push_back(hoop({ q[i][0], q[i][1] * s, q[i][2] }, V3{ q[a][0] - q[c][0], 0.0f, q[a][2] - q[c][2] }, kFore, q[i][3], q[i][4], 9));
			}
			b.skin(r, true, true, 1.0f);
		};
		leg({ { 3.9f, 1.55f, 8.8f, 1.5f, 0.9f }, { 4.1f, 1.62f, 6.0f, 1.15f, 0.80f }, { 4.25f, 1.60f, 3.6f, 0.72f, 0.58f }, { 4.3f, 1.58f, 2.2f, 0.66f, 0.58f }, { 4.2f, 1.58f, 1.4f, 0.46f, 0.42f }, { 4.1f, 1.58f, -0.8f, 0.42f, 0.38f }, { 4.15f, 1.58f, -1.4f, 0.54f, 0.48f }, { 4.35f, 1.58f, -1.9f, 0.50f, 0.48f }, { 4.45f, 1.58f, -2.55f, 0.74f, 0.64f } });
		leg({ { -6.6f, 1.45f, 8.8f, 2.3f, 1.1f }, { -6.5f, 1.70f, 6.2f, 1.75f, 0.95f }, { -7.2f, 1.62f, 4.0f, 1.0f, 0.66f }, { -8.1f, 1.58f, 2.3f, 0.80f, 0.56f }, { -8.0f, 1.58f, 1.3f, 0.54f, 0.46f }, { -7.7f, 1.58f, -0.9f, 0.46f, 0.42f }, { -7.6f, 1.58f, -1.4f, 0.56f, 0.50f }, { -7.35f, 1.58f, -1.9f, 0.50f, 0.48f }, { -7.2f, 1.58f, -2.55f, 0.76f, 0.66f } });
		b.rod(poll + nose * 4.1f + kLeft * (0.62f * s), { 2.4f, 0.75f * s, 13.0f }, 0.08f, 4); // reins
	}
	{
		// A clipped mane, a tail in a knot, a cloth under him with a border.
		std::vector<Ring> r;
		for (const auto &q : { std::array<float, 3>{ 0.9f, 11.0f, 0.4f }, { 2.0f, 12.6f, 1.0f }, { 3.0f, 14.4f, 1.1f }, { 3.7f, 16.0f, 1.0f }, { 4.7f, 17.3f, 0.7f } })
			r.push_back({ { q[0] + 0.9f, -0.22f, q[1] - 0.7f }, { q[0] + 0.9f, 0.22f, q[1] - 0.7f }, { q[0] - q[2] * 0.4f, 0.12f, q[1] + q[2] * 0.4f }, { q[0] - q[2] * 0.4f, -0.12f, q[1] + q[2] * 0.4f } });
		b.block(r);
		b.skin({ hoop({ -9.0f, 0.0f, 10.2f }, { -1.0f, 0.0f, 0.1f }, kUp, 0.5f, 0.5f), hoop({ -9.9f, 0.0f, 10.1f }, { -1.0f, 0.0f, -0.6f }, kUp, 0.62f, 0.6f), hoop({ -10.4f, 0.0f, 9.0f }, { -0.2f, 0.0f, -1.0f }, kFore, 0.5f, 0.55f), hoop({ -10.3f, 0.0f, 7.6f }, { 0.0f, 0.0f, -1.0f }, kFore, 0.60f, 0.62f), hoop({ -10.1f, 0.0f, 5.4f }, { 0.1f, 0.0f, -1.0f }, kFore, 0.45f, 0.5f), hoop({ -9.9f, 0.0f, 4.4f }, { 0.1f, 0.0f, -1.0f }, kFore, 0.16f, 0.2f) }, true, true, 1.0f);
		auto cloth = [&](float x0, float x1, float out, float reach) {
			std::vector<Ring> q;
			for (float x : { x0, x1 })
			{
				Ring outer, inner;
				for (int i = 0; i <= 10; ++i)
				{
					const float a = reach * (static_cast<float>(i) / 5.0f - 1.0f), y = std::sin(a) * 2.62f, z = 7.8f + std::cos(a) * 2.72f;
					outer.push_back({ x, y * (1.0f + out), z + out * 2.0f });
					inner.push_back({ x, y * 0.9f, z - 0.5f });
				}
				outer.insert(outer.end(), inner.rbegin(), inner.rend());
				q.push_back(outer);
			}
			b.block(q);
		};
		const Tint was = b.tint;
		b.tint = toned(was, 0.85f);
		cloth(-2.9f, 1.2f, 0.05f, 1.75f);
		b.tint = toned(was, 1.12f);
		cloth(-2.4f, 0.7f, 0.09f, 1.55f);
		b.tint = was;
	}
	pose(b, { 0.9f, 0.0f, 2.35f }, 180.0f, 1.0f);
	for (float s : { -1.0f, 1.0f })
	{
		sculptedLeg(b, { 0.1f, 1.1f * s, 8.2f }, { 2.0f, 2.75f * s, 6.3f }, { 0.5f, 3.0f * s, 3.6f }, 0.82f, 1.5f, unit(V3{ 1.0f, 0.1f * s, -0.15f }));
		const V3 shoulder = { 0.0f, 1.8f * s, 12.7f }, elbow = { 0.5f, 2.45f * s, 10.0f }, wrist = { 2.7f, 1.2f * s, 9.9f };
		const bool gone = damaged && s < 0.0f;
		if (gone)
			broken(b, elbow, elbow - shoulder, 0.6f, 5);
		if (gone)
			limb(b, shoulder, elbow, kFore, { { -0.1f, 0.45f, 0.45f }, { 0.1f, 0.7f, 0.7f }, { 1.0f, 0.56f, 0.56f } });
		else
			sculptedArm(b, shoulder, elbow, wrist, 0.62f, 1.1f);
		clayShoulder(b, shoulder, elbow);
	}
	clad(b, { { 7.2f, 0.1f, 1.7f, 1.95f, 0.08f }, { 8.0f, 0.0f, 1.35f, 1.80f } }, 11);
	clayTrunk(b);
	b.level();
	if (damaged)
	{
		b.aim({ 1.8f, 5.0f, 0.3f }, 0.0f, 30.0f);
		sculptedArm(b, { -2.4f, 0.0f, 0.1f }, { -0.2f, 0.0f, 0.3f }, { 1.6f, 0.5f, 0.1f }, 0.62f, 1.1f);
		b.level();
		strewn(b, { { 1.0f, 4.0f, 1.6f }, { -2.0f, 3.6f, 1.4f } }, 6, 153, kClayPale, 0.35f);
	}
}
void clayRiderWhole(Builder &b) { clayRider(b, false); }
void clayRiderBroken(Builder &b) { clayRider(b, true); }

// One wing, to the left: feathers in three rows on a bent arm.
void wing(Builder &b)
{
	const V3 a = { -0.6f, 0.5f, 12.2f }, m = { -2.2f, 2.5f, 15.6f }, e = { -3.9f, 5.0f, 13.0f };
	auto lead = [&](float t) { const float u = 1.0f - t; return a * (u * u) + m * (2.0f * u * t) + e * (t * t); };
	const V3 out = unit(cross(e - a, kUp)) * -1.0f; // off its front
	const Tint was = b.tint;
	struct Row { int n; float from, to, inner, outer, wide, off; };
	for (const Row &r : { Row{ 11, 0.02f, 1.0f, 8.6f, 10.6f, 0.98f, 0.0f }, Row{ 10, 0.05f, 0.95f, 5.4f, 6.2f, 0.92f, 0.16f }, Row{ 9, 0.06f, 0.92f, 2.9f, 3.2f, 0.95f, 0.32f } })
		for (int i = 0; i < r.n; ++i)
		{
			const float t = static_cast<float>(i) / static_cast<float>(r.n - 1), l = r.inner + (r.outer - r.inner) * std::sin(t * 1.9f), w = r.wide * 0.5f;
			const V3 p = lead(r.from + (r.to - r.from) * t), foot = V3{ -1.1f, 1.0f, 2.2f } + V3{ -1.7f, 2.9f, 1.8f } * t, d = unit(foot - p), side = unit(cross(d, out));
			b.tint = toned(was, (i & 1 ? 0.92f : 1.06f) * (1.0f - 0.05f * r.off));
			const V3 o = p + out * (r.off + (i & 1 ? 0.05f : 0.0f));
			auto at = [&](float along, float across, float up) { return o + d * (along * l) + side * across + out * up; };
			const Line shape = { { 0.0f, -w * 0.7f }, { 0.55f, -w }, { 0.90f, -w * 0.8f }, { 1.0f, 0.0f }, { 0.90f, w * 0.8f }, { 0.55f, w }, { 0.0f, w * 0.7f } };
			Ring front, back;
			for (P2 q : shape)
			{
				front.push_back(at(q.x, q.y, 0.10f - 0.10f * std::fabs(q.y)));
				back.push_back(at(q.x, q.y, -0.02f));
			}
			b.block({ back, front });
		}
	b.tint = was;
	std::vector<Ring> arm;
	for (int i = 0; i <= 6; ++i)
	{
		const float t = static_cast<float>(i) / 6.0f, r = 0.62f - 0.34f * t;
		arm.push_back(hoop(lead(t) + out * 0.2f, lead(std::min(t + 0.05f, 1.05f)) - lead(t - 0.05f), out, r, r, 8));
	}
	b.skin(arm, true, true, 1.0f);
}
const Tint kSandMarble = { 0.88f, 0.765f, 0.63f, 0.85f, 0.0f, Plaster };

void angel(Builder &b, bool damaged)
{
	b.metre = 0.11f;
	b.on("STATUE");
	b.use(kSandMarble);
	b.box(-3.1f, 3.1f, -3.1f, 3.1f, -0.4f, 1.0f, 0.2f);
	b.box(-2.7f, 2.7f, -2.7f, 2.7f, 0.9f, 3.7f, 0.1f);
	b.tint = toned(kSandMarble, 0.8f);
	for (V3 out : { kFore, kAft, kLeft, kRight })
		b.plaque(out * 2.7f + kUp * 2.35f, cross(kUp, out), kUp, 3.9f, 1.7f, 0.06f, 0.05f);
	b.tint = kSandMarble;
	b.box(-3.0f, 3.0f, -3.0f, 3.0f, 3.6f, 4.4f, 0.25f);
	pose(b, { 0.0f, -0.5f, 4.35f }, -90.0f, 1.04f);
	// A long robe falling to the plinth, gathered below the breast.
	clad(b, { { 0.0f, 0.0f, 2.15f, 2.30f, 0.17f }, { 0.7f, 0.0f, 1.85f, 2.0f, 0.17f }, { 3.0f, 0.05f, 1.45f, 1.62f, 0.16f }, { 6.5f, 0.08f, 1.30f, 1.55f, 0.13f }, { 8.6f, 0.02f, 1.22f, 1.50f, 0.09f }, { 10.2f, 0.0f, 0.94f, 1.14f, 0.05f } }, 14, 0.0f, 0.25f);
	clad(b, { { 10.0f, 0.0f, 1.02f, 1.22f }, { 10.35f, 0.0f, 1.04f, 1.24f }, { 10.6f, 0.0f, 0.98f, 1.18f } });
	clad(b, { { 10.4f, 0.0f, 0.94f, 1.16f, 0.06f }, { 11.7f, 0.18f, 1.10f, 1.36f, 0.06f }, { 12.8f, 0.0f, 0.86f, 1.52f, 0.05f }, { 13.4f, -0.12f, 0.58f, 0.98f, 0.04f }, { 13.7f, -0.14f, 0.48f, 0.54f } }, 11, 0.5f, 0.3f);
	for (float s : { -1.0f, 1.0f })
		sculptedArm(b, { -0.05f, 1.45f * s, 12.7f }, { 0.35f, 2.05f * s, 10.2f }, { 1.75f, 0.72f * s, 9.6f }, 0.60f, 1.14f);
	b.tint = toned(kSandMarble, 0.85f); // a wreath in her hands
	for (int i = 0; i < 12; ++i)
	{
		const float a = 6.2831853f * static_cast<float>(i) / 12.0f, c = a + 0.62f;
		b.rod({ 2.5f + 0.25f * std::cos(a), 1.05f * std::sin(a), 9.3f + 1.05f * std::cos(a) }, { 2.7f + 0.25f * std::cos(c), 1.25f * std::sin(c), 9.3f + 1.25f * std::cos(c) }, 0.17f, 5);
	}
	b.tint = kSandMarble;
	sculptedHead(b, { 0.05f, 0.0f, 14.0f });
	b.tint = toned(kSandMarble, 0.82f);
	b.skin({ hoop({ -0.62f, 0.0f, 13.1f }, kUp, kFore, 0.30f, 0.62f, 10), hoop({ -0.62f, 0.0f, 14.2f }, kUp, kFore, 0.42f, 0.78f, 10), hoop({ -0.42f, 0.0f, 15.2f }, kUp, kFore, 0.60f, 0.80f, 10) }, true, true, 0.9f);
	b.tint = kSandMarble;
	if (!damaged)
	{
		b.use(kSandMarble, true);
		// (mirrored between her sides)
		b.across = { 1.0f, 0.0f, 0.0f };
		b.use(kSandMarble, true);
		wing(b);
	}
	else
	{
		// Her left one broke off, and lies behind her.
		b.stamps = { { b.part, { 0.0f, 0.0f, 0.0f }, true, { 1.0f, 0.0f, 0.0f } } };
		wing(b);
		b.use(toned(kSandMarble, 1.2f));
		broken(b, { -0.8f, 0.7f, 12.4f }, { -0.6f, 0.8f, 0.3f }, 0.55f, 7);
		b.tint = kSandMarble;
		pose(b, { 11.8f, 13.6f, 3.0f }, 75.0f, 0.88f, 84.0f);
		wing(b);
		b.level();
		strewn(b, { { 4.6f, 2.5f, 1.4f }, { 5.0f, 8.0f, 2.2f }, { 2.5f, 4.4f, 1.2f } }, 7, 155, kSandMarble, 0.4f);
	}
	b.use(kSandMarble);
	b.level();
}
void angelWhole(Builder &b) { angel(b, false); }
void angelBroken(Builder &b) { angel(b, true); }

// A beast of stone from the edge of a roof, crouching, its wings half open.
void gargoyle(Builder &b, bool damaged)
{
	b.metre = 0.11f;
	b.on("STATUE");
	const Tint stone = { 0.80f, 0.72f, 0.58f, 0.88f, 0.0f, Plaster }, inside = toned(stone, 0.45f);
	b.across = kFore; // (it looks along y)
	b.use(stone);
	b.box(-2.1f, 2.1f, -2.4f, 3.2f, -0.4f, 0.7f, 0.2f);
	b.aim({ 0.0f, 0.4f, 0.0f }, 0.0f, -90.0f);
	b.skin({ hoop({ -2.6f, 0.0f, 1.5f }, { 0.7f, 0.0f, 0.5f }, kUp, 0.6f, 0.7f, 12), hoop({ -2.0f, 0.0f, 2.2f }, { 0.7f, 0.0f, 0.7f }, kUp, 1.45f, 1.45f, 12), hoop({ -1.0f, 0.0f, 3.2f }, { 0.7f, 0.0f, 0.7f }, kUp, 1.55f, 1.5f, 12), hoop({ 0.1f, 0.0f, 4.2f }, { 0.8f, 0.0f, 0.6f }, kUp, 1.5f, 1.55f, 12), hoop({ 1.0f, 0.0f, 4.9f }, { 0.9f, 0.0f, 0.5f }, kUp, 1.2f, 1.2f, 12), hoop({ 1.7f, 0.0f, 5.4f }, { 0.9f, 0.0f, 0.5f }, kUp, 0.85f, 0.85f, 12) }, true, true, 1.0f);
	for (int i = 0; i < 6; ++i) // knobs down its back
	{
		const float t = static_cast<float>(i) / 5.0f;
		const V3 p = { -2.6f + 3.8f * t, 0.0f, 3.0f + 3.1f * t };
		b.block({ { p + V3{ -0.4f, -0.16f, -0.3f }, p + V3{ 0.3f, -0.16f, 0.1f }, p + V3{ 0.3f, 0.16f, 0.1f }, p + V3{ -0.4f, 0.16f, -0.3f } }, { p + V3{ -0.42f, -0.02f, 0.5f }, p + V3{ -0.32f, -0.02f, 0.55f }, p + V3{ -0.32f, 0.02f, 0.55f }, p + V3{ -0.42f, 0.02f, 0.5f } } });
	}
	b.skin({ hoop({ -2.5f, 0.4f, 1.2f }, { -0.3f, 1.0f, 0.0f }, kUp, 0.40f, 0.40f), hoop({ -2.6f, 1.6f, 1.0f }, { 0.3f, 1.0f, 0.0f }, kUp, 0.36f, 0.36f), hoop({ -1.6f, 2.25f, 0.95f }, { 1.0f, 0.2f, 0.0f }, kUp, 0.30f, 0.30f), hoop({ 0.0f, 2.2f, 0.95f }, { 1.0f, 0.0f, 0.0f }, kUp, 0.22f, 0.22f), hoop({ 0.6f, 2.15f, 0.95f }, { 1.0f, 0.0f, 0.0f }, kUp, 0.05f, 0.05f) }, true, true, 1.0f); // tail
	b.use(stone, true);
	limb(b, { -1.5f, 1.2f, 2.4f }, { 0.4f, 2.0f, 2.9f }, kUp, { { -0.2f, 0.7f, 0.5f }, { 0.2f, 1.15f, 0.62f }, { 0.7f, 0.95f, 0.55f }, { 1.05f, 0.5f, 0.4f } });
	limb(b, { 0.3f, 1.95f, 2.9f }, { -0.6f, 1.75f, 1.0f }, kFore, { { -0.1f, 0.4f, 0.35f }, { 0.1f, 0.58f, 0.42f }, { 1.0f, 0.34f, 0.32f } });
	limb(b, { 0.9f, 1.05f, 4.6f }, { 1.5f, 1.25f, 2.7f }, kFore, { { -0.1f, 0.6f, 0.5f }, { 0.2f, 0.76f, 0.6f }, { 1.0f, 0.48f, 0.42f } });
	limb(b, { 1.5f, 1.25f, 2.8f }, { 1.7f, 1.2f, 1.0f }, kFore, { { -0.1f, 0.44f, 0.40f }, { 0.2f, 0.50f, 0.42f }, { 1.0f, 0.32f, 0.32f } });
	for (V3 paw : { V3{ -0.6f, 1.75f, 0.7f }, V3{ 1.7f, 1.2f, 0.7f } })
		for (float y : { -0.34f, 0.0f, 0.34f })
			b.skin({ hoop(paw + V3{ -0.2f, y * 0.8f, 0.24f }, kFore, kUp, 0.26f, 0.20f, 6), hoop(paw + V3{ 0.5f, y, 0.22f }, kFore, kUp, 0.24f, 0.17f, 6), hoop(paw + V3{ 0.95f, y * 1.15f, 0.06f }, kFore, kUp, 0.05f, 0.04f, 6) }, true, true, 0.8f);
	b.use(stone);
	auto head = [&](V3 o, float up, float left, float roll) {
		b.aim(o, up, left, roll);
		b.tint = stone;
		b.skin({ hoop({ -0.7f, 0.0f, 0.1f }, kFore, kUp, 0.7f, 0.7f, 10), hoop({ 0.0f, 0.0f, 0.25f }, kFore, kUp, 0.92f, 0.88f, 10), hoop({ 0.55f, 0.0f, 0.22f }, kFore, kUp, 0.74f, 0.76f, 10), hoop({ 1.15f, 0.0f, 0.16f }, kFore, kUp, 0.42f, 0.50f, 10), hoop({ 1.7f, 0.0f, 0.14f }, kFore, kUp, 0.34f, 0.42f, 10), hoop({ 1.9f, 0.0f, 0.16f }, kFore, kUp, 0.16f, 0.24f, 10) }, true, true, 0.9f);
		b.skin({ hoop({ 0.1f, 0.0f, -0.55f }, { 1.0f, 0.0f, -0.25f }, kUp, 0.30f, 0.55f, 8), hoop({ 1.0f, 0.0f, -0.72f }, { 1.0f, 0.0f, -0.25f }, kUp, 0.20f, 0.42f, 8), hoop({ 1.6f, 0.0f, -0.80f }, { 1.0f, 0.0f, 0.0f }, kUp, 0.12f, 0.26f, 8) }, true, true, 0.8f);
		b.tint = inside;
		b.box(0.2f, 1.35f, -0.34f, 0.34f, -0.55f, -0.1f);
		b.tint = toned(stone, 1.25f);
		for (float x : { 0.95f, 1.35f, 1.65f })
			for (float s : { -1.0f, 1.0f })
				b.turned({ x, 0.30f * s, -0.14f }, { x + 0.04f, 0.28f * s, -0.52f }, { { 0.0f, 0.09f }, { 1.0f, 0.01f } }, 5);
		for (float s : { -1.0f, 1.0f })
		{
			b.tint = stone;
			b.skin({ hoop({ 0.75f, 0.12f * s, 0.72f }, kLeft * s, kUp, 0.10f, 0.20f, 6), hoop({ 0.62f, 0.45f * s, 0.80f }, kLeft * s, kUp, 0.17f, 0.24f, 6), hoop({ 0.20f, 0.86f * s, 0.74f }, kLeft * s, kUp, 0.08f, 0.16f, 6) }, true, true, 0.8f); // brow
			b.skin({ hoop({ -0.1f, 0.42f * s, 0.85f }, { -0.4f, 0.3f * s, 1.0f }, kFore, 0.30f, 0.26f, 7), hoop({ -0.5f, 0.70f * s, 1.55f }, { -0.7f, 0.2f * s, 0.8f }, kFore, 0.20f, 0.18f, 7), hoop({ -1.1f, 0.78f * s, 2.0f }, { -1.0f, 0.0f, 0.4f }, kUp, 0.05f, 0.05f, 7) }, true, true, 0.9f); // horn
			b.skin({ hoop({ -0.2f, 0.75f * s, 0.35f }, { -0.4f, 1.0f * s, 0.2f }, kUp, 0.36f, 0.12f, 6), hoop({ -0.6f, 1.25f * s, 0.55f }, { -0.5f, 1.0f * s, 0.2f }, kUp, 0.26f, 0.09f, 6), hoop({ -1.0f, 1.62f * s, 0.75f }, { -0.5f, 1.0f * s, 0.2f }, kUp, 0.03f, 0.03f, 6) }, true, true, 0.8f); // ear
			b.tint = inside;
			b.plaque({ 0.73f, 0.40f * s, 0.50f }, unit(V3{ -0.6f * s, 0.8f, 0.0f }), kUp, { { -0.20f, 0.02f * s }, { 0.0f, -0.12f }, { 0.20f, -0.02f * s }, { 0.0f, 0.09f } }, 0.10f);
		}
		b.tint = stone;
	};
	// A wing to the left: fingers of bone with skin between them, scalloped below.
	auto leather = [&] {
		const V3 root = { -0.5f, 0.9f, 4.9f }, wrist = { -1.0f, 2.3f, 7.7f }, tips[4] = { { -4.0f, 3.9f, 1.9f }, { -3.6f, 3.0f, 1.8f }, { -2.9f, 2.0f, 2.2f }, { -2.0f, 1.1f, 2.9f } };
		b.tint = stone;
		limb(b, root, wrist, kFore, { { -0.1f, 0.4f, 0.4f }, { 0.4f, 0.32f, 0.32f }, { 1.0f, 0.26f, 0.26f } });
		b.turned(wrist, wrist + V3{ 0.25f, 0.2f, 0.42f }, { { 0.0f, 0.2f }, { 1.0f, 0.02f } }, 6);
		for (const V3 &t : tips)
			b.turned(wrist, t, { { 0.0f, 0.24f }, { 0.5f, 0.16f }, { 1.0f, 0.05f } }, 6);
		b.tint = toned(stone, 0.85f);
		for (int i = 0; i < 3; ++i)
		{
			const V3 p = tips[i], q = tips[i + 1], m = (p + q) * 0.5f + (wrist - (p + q) * 0.5f) * 0.22f, n = unit(cross(p - wrist, q - wrist)) * 0.05f;
			b.block({ { wrist - n, p - n, m - n, q - n }, { wrist + n, p + n, m + n, q + n } });
		}
		const V3 q = tips[3], n = unit(cross(q - wrist, root - wrist)) * 0.05f;
		b.block({ { wrist - n, q - n, root - n }, { wrist + n, q + n, root + n } });
	};
	b.aim({ 0.0f, 0.4f, 0.0f }, 0.0f, -90.0f);
	b.stamps = { { b.part, { 0.0f, 0.0f, 0.0f }, true, { 1.0f, 0.0f, 0.0f } } };
	leather();
	b.use(stone);
	if (!damaged)
	{
		leather();
		head({ 0.0f, -1.95f, 5.75f }, -8.0f, -90.0f, 0.0f);
	}
	else
	{
		// Its other wing and its head have come off.
		b.tint = stone;
		broken(b, { -0.4f, 1.0f, 5.0f }, { -0.3f, 1.0f, 0.7f }, 0.42f, 11);
		broken(b, { 1.75f, 0.0f, 5.45f }, { 0.9f, 0.0f, 0.5f }, 0.84f, 13);
		pose(b, { 7.6f, 7.2f, 4.5f }, 90.0f, 1.0f, 117.0f);
		leather();
		head({ 0.6f, -5.0f, 0.75f }, 6.0f, -60.0f, 38.0f);
		b.level();
		strewn(b, { { -1.8f, -3.6f, 1.2f }, { 3.4f, 2.0f, 1.2f } }, 6, 157, stone, 0.35f);
	}
	b.level();
}
void gargoyleWhole(Builder &b) { gargoyle(b, false); }
void gargoyleBroken(Builder &b) { gargoyle(b, true); }

// A man in a long coat and a cap, who points the way: no one in particular.
void coatMan(Builder &b, bool damaged)
{
	b.metre = 0.11f;
	b.on("STATUE", damaged ? "" : "OBJECT01");
	const Tint cast = { 0.40f, 0.435f, 0.54f, 0.55f, 0.25f, Smooth, 0.27f, 0.30f, 0.39f, 0.35f }, granite = { 0.175f, 0.18f, 0.225f, 0.35f, 0.0f, Smooth, 0.215f, 0.22f, 0.27f, 0.10f };
	b.use(granite);
	b.box(-3.35f, 3.35f, -3.35f, 3.3f, -0.4f, 0.9f, 0.15f);
	b.block({ { { -3.0f, -3.0f, 0.8f }, { 3.0f, -3.0f, 0.8f }, { 3.0f, 3.0f, 0.8f }, { -3.0f, 3.0f, 0.8f } }, { { -2.8f, -2.8f, 5.4f }, { 2.8f, -2.8f, 5.4f }, { 2.8f, 2.8f, 5.4f }, { -2.8f, 2.8f, 5.4f } } });
	b.box(-3.2f, 3.2f, -3.2f, 3.2f, 5.3f, 6.1f, 0.25f);
	b.tint = toned(cast, 0.9f);
	b.plaque({ 0.0f, -2.92f, 3.2f }, kFore, kUp, 3.6f, 1.9f, 0.10f, 0.05f);
	b.tint = granite;
	for (float z : { 3.75f, 3.2f, 2.65f })
		b.plaque({ 0.0f, -3.02f, z }, kFore, kUp, z < 3.0f ? 1.6f : 2.8f, 0.22f, 0.03f);
	b.tint = cast;
	pose(b, { 0.0f, 0.2f, 6.05f }, -90.0f, 0.97f);
	for (float s : { -1.0f, 1.0f })
		sculptedLeg(b, { 0.0f, 0.8f * s, 7.6f }, { 0.15f + 0.2f * s, 0.88f * s, 4.2f }, { 0.0f + 0.35f * s, 0.95f * s, 0.75f }, 0.86f);
	// The coat, open in front, blown back a little.
	clad(b, { { 2.6f, -0.25f, 1.65f, 1.85f, 0.10f }, { 3.4f, -0.20f, 1.58f, 1.78f, 0.10f }, { 6.5f, -0.05f, 1.34f, 1.62f, 0.07f }, { 9.4f, 0.0f, 1.10f, 1.45f, 0.03f }, { 11.6f, 0.05f, 1.22f, 1.68f, 0.02f }, { 12.8f, 0.0f, 1.02f, 1.72f, 0.02f }, { 13.4f, -0.10f, 0.72f, 1.05f }, { 13.8f, -0.12f, 0.60f, 0.66f } }, 11, 0.2f, 0.12f);
	b.tint = toned(cast, 0.62f);
	for (const auto &q : { std::array<float, 4>{ 4.6f, 1.40f, 0.42f, 4.2f }, { 8.4f, 1.16f, 0.24f, 3.8f } })
		b.plaque({ q[1] - 0.10f, 0.0f, q[0] }, kLeft, unit(V3{ q[0] > 6.0f ? -0.03f : -0.06f, 0.0f, 1.0f }), { { -q[2], -q[3] * 0.5f }, { q[2], -q[3] * 0.5f }, { q[2] * 0.55f, q[3] * 0.5f }, { -q[2] * 0.55f, q[3] * 0.5f } }, 0.16f);
	b.plaque({ 1.20f, 0.0f, 12.0f }, kLeft, unit(V3{ -0.16f, 0.0f, 1.0f }), { { -0.12f, -1.7f }, { 0.12f, -1.7f }, { 0.50f, 1.3f }, { -0.50f, 1.3f } }, 0.10f);
	b.tint = toned(cast, 1.1f);
	for (float s : { -1.0f, 1.0f }) // lapels, collar, buttons, pockets
	{
		Line lapel = { { 0.14f, -1.6f }, { 0.75f, 0.1f }, { 0.52f, 0.35f }, { 0.86f, 0.75f }, { 0.52f, 1.45f }, { 0.36f, 1.1f } };
		if (s < 0.0f)
		{
			for (P2 &p : lapel)
				p.x = -p.x;
			std::reverse(lapel.begin(), lapel.end());
		}
		b.plaque({ 1.24f, 0.0f, 12.0f }, kLeft, unit(V3{ -0.16f, 0.0f, 1.0f }), lapel, 0.18f, 0.03f);
		b.plaque({ 1.02f, 0.92f * s, 7.6f }, unit(V3{ -0.55f * s, 1.0f, 0.0f }), kUp, 0.95f, 0.36f, 0.24f, 0.04f);
	}
	for (float z : { 7.0f, 8.4f, 9.8f })
		b.plaque({ 1.15f, 0.52f, z }, kLeft, kUp, { { -0.10f, 0.0f }, { 0.0f, -0.10f }, { 0.10f, 0.0f }, { 0.0f, 0.10f } }, 0.12f);
	b.tint = cast;
	sculptedArm(b, { 0.0f, 1.75f, 12.7f }, { -0.25f, 2.75f, 10.1f }, { 1.15f, 1.15f, 10.9f }, 0.68f, 1.12f); // a hand on his lapel
	const V3 shoulder = { 0.0f, -1.75f, 12.75f }, elbow = { 0.35f, -3.9f, 13.5f }, wrist = { 0.65f, -5.15f, 14.5f };
	auto cap = [&](V3 o) {
		b.tint = toned(cast, 0.8f);
		b.skin({ hoop(o + V3{ -0.08f, 0.0f, 1.50f }, kUp, kFore, 0.95f, 0.82f, 12), hoop(o + V3{ -0.06f, 0.0f, 1.72f }, kUp, kFore, 1.16f, 1.04f, 12), hoop(o + V3{ -0.10f, 0.0f, 2.02f }, kUp, kFore, 1.05f, 0.94f, 12), hoop(o + V3{ -0.16f, 0.0f, 2.20f }, kUp, kFore, 0.5f, 0.45f, 12) }, true, true, 0.8f);
		b.plate({ { o.x + 0.60f, o.y - 0.70f }, { o.x + 1.15f, o.y - 0.50f }, { o.x + 1.40f, o.y }, { o.x + 1.15f, o.y + 0.50f }, { o.x + 0.60f, o.y + 0.70f } }, o.z + 1.44f, o.z + 1.56f);
		b.tint = cast;
	};
	if (!damaged)
	{
		sculptedArm(b, shoulder, elbow, wrist, 0.68f, 1.12f);
		sculptedHead(b, { 0.05f, 0.0f, 14.0f });
		cap({ 0.05f, 0.0f, 14.0f });
	}
	else
	{
		broken(b, shoulder + V3{ 0.05f, -0.3f, 0.05f }, elbow - shoulder, 0.74f, 15);
		broken(b, { -0.12f, 0.0f, 13.75f }, kUp, 0.55f, 17);
		// They lie where they fell.
		pose(b, { -6.3f, 0.4f, 0.55f }, 35.0f, 0.97f);
		sculptedArm(b, { -2.4f, 0.0f, 0.1f }, { -0.2f, 0.3f, 0.2f }, { 1.5f, 0.0f, 0.0f }, 0.68f, 1.12f);
		pose(b, { -1.5f, -5.2f, 0.75f }, 215.0f, 0.97f, 58.0f, 70.0f);
		sculptedHead(b, { 0.0f, 0.0f, -1.0f });
		cap({ 0.0f, 0.0f, -1.0f });
		b.level();
		strewn(b, { { -3.6f, -4.6f, 1.8f }, { -5.0f, 0.0f, 1.8f } }, 7, 159, cast, 0.35f);
	}
	b.level();
}
void coatManWhole(Builder &b) { coatMan(b, false); }
void coatManBroken(Builder &b) { coatMan(b, true); }

// A soldier of old Rome in green bronze: a short sword held up, a round shield.
void legionary(Builder &b)
{
	b.metre = 0.11f;
	const Tint pale = { 0.86f, 0.84f, 0.76f, 0.85f, 0.0f, Plaster }, verdigris = { 0.44f, 0.62f, 0.44f, 0.7f, 0.15f, Smooth, 0.31f, 0.43f, 0.27f, 0.22f };
	b.on("PLINTH", "BOX01");
	b.tint = pale;
	b.box(-3.4f, 3.4f, -3.4f, 3.4f, -0.4f, 0.9f, 0.15f);
	b.box(-3.05f, 3.05f, -3.05f, 3.05f, 0.8f, 1.5f, 0.12f);
	b.tint = toned(pale, 0.72f);
	b.box(-2.55f, 2.55f, -2.55f, 2.55f, 1.4f, 9.3f);
	b.tint = pale;
	for (V3 out : { kFore, kAft, kLeft, kRight }) // fluted
	{
		const V3 r = cross(kUp, out);
		b.stamps.clear();
		for (int i = 0; i < 9; ++i)
			b.stamps.push_back({ b.part, r * (0.63f * static_cast<float>(i)) });
		b.plaque(out * 2.55f - r * 2.52f + kUp * 5.35f, r, kUp, 0.36f, 7.8f, 0.26f, 0.08f);
	}
	b.use(pale);
	b.box(-3.05f, 3.05f, -3.05f, 3.05f, 9.2f, 9.8f, 0.1f);
	b.box(-3.4f, 3.4f, -3.4f, 3.4f, 9.7f, 10.8f, 0.2f);
	b.on("FIGURE", "ROMAN");
	b.use(verdigris);
	pose(b, { 0.0f, 0.4f, 10.75f }, -90.0f, 0.98f);
	for (float s : { -1.0f, 1.0f })
	{
		const V3 knee = { 0.35f + 0.35f * s, 0.98f * s, 4.4f }, ankle = { 0.1f + 0.7f * s, 1.05f * s, 0.85f };
		sculptedLeg(b, { 0.0f, 0.85f * s, 8.0f }, knee, ankle, 0.84f);
		b.tint = toned(verdigris, 1.2f);
		limb(b, knee + V3{ 0.10f, 0.0f, 0.2f }, ankle + V3{ 0.10f, 0.0f, 0.5f }, kFore, { { 0.0f, 0.62f, 0.60f }, { 0.12f, 0.78f, 0.70f }, { 0.4f, 0.72f, 0.66f }, { 1.0f, 0.50f, 0.50f } }); // greaves
		b.tint = verdigris;
	}
	clad(b, { { 5.2f, 0.0f, 1.55f, 1.85f, 0.18f }, { 6.4f, 0.0f, 1.42f, 1.72f, 0.14f }, { 8.2f, 0.0f, 1.14f, 1.48f, 0.05f } }, 12, 0.3f, 0.1f);
	b.tint = toned(verdigris, 1.15f); // straps of leather over the tunic
	for (int i = 0; i < 14; ++i)
	{
		const float a = 6.2831853f * static_cast<float>(i) / 14.0f;
		const V3 out = unit(V3{ std::cos(a) / 1.25f, std::sin(a) / 1.55f, 0.0f }), p = { 1.34f * std::cos(a), 1.66f * std::sin(a), 7.5f };
		b.plaque(p, cross(kUp, out), unit(kUp - out * 0.16f), { { -0.26f, -1.05f }, { 0.0f, -1.25f }, { 0.26f, -1.05f }, { 0.24f, 1.1f }, { -0.24f, 1.1f } }, 0.10f);
	}
	// The cuirass, shaped like the body it covers.
	clad(b, { { 8.4f, 0.0f, 1.16f, 1.50f }, { 9.4f, 0.0f, 1.04f, 1.38f }, { 10.6f, 0.06f, 1.14f, 1.52f }, { 11.9f, 0.14f, 1.26f, 1.74f }, { 12.9f, 0.0f, 1.04f, 1.66f }, { 13.5f, -0.10f, 0.72f, 1.06f } });
	for (float s : { -1.0f, 1.0f })
	{
		b.skin({ hoop({ 1.10f, 0.62f * s, 11.75f }, kFore, kUp, 0.56f, 0.62f, 9), hoop({ 1.38f, 0.60f * s, 11.75f }, kFore, kUp, 0.30f, 0.36f, 9) }, false, true, 1.2f);
		for (float z : { 9.35f, 10.0f, 10.65f })
			b.plaque({ 1.10f, 0.30f * s, z }, unit(V3{ -0.2f * s, 1.0f, 0.0f }), kUp, 0.48f, 0.48f, 0.10f, 0.08f);
		b.skin({ hoop({ 0.0f, 1.25f * s, 13.2f }, kLeft * s, kUp, 0.55f, 0.85f, 8), hoop({ 0.0f, 1.9f * s, 13.0f }, unit(V3{ 0.0f, 1.0f * s, -0.5f }), kUp, 0.78f, 0.92f, 8), hoop({ 0.0f, 2.4f * s, 12.4f }, unit(V3{ 0.0f, 0.6f * s, -1.0f }), kFore, 0.92f, 0.62f, 8) }, true, true, 0.9f);
	}
	b.tint = toned(verdigris, 0.85f);
	clad(b, { { 8.2f, 0.0f, 1.24f, 1.58f }, { 8.65f, 0.0f, 1.24f, 1.58f } });
	// A cloak from his shoulders down his back.
	{
		std::vector<Ring> r;
		for (const auto &q : { std::array<float, 4>{ 13.4f, -0.7f, 1.5f, 0.10f }, { 12.2f, -1.35f, 1.9f, 0.14f }, { 9.0f, -1.7f, 2.0f, 0.22f }, { 5.0f, -2.0f, 2.2f, 0.28f }, { 1.4f, -2.3f, 2.4f, 0.32f } })
		{
			Ring a, c;
			for (int i = 0; i <= 12; ++i)
			{
				const float t = static_cast<float>(i) / 6.0f - 1.0f, x = q[1] + 0.75f * t * t + ((i & 1) ? q[3] : -q[3]);
				a.push_back({ x, q[2] * t, q[0] });
				c.push_back({ x + 0.16f, q[2] * t, q[0] });
			}
			a.insert(a.end(), c.rbegin(), c.rend());
			r.push_back(a);
		}
		b.block(r);
	}
	b.tint = verdigris;
	const V3 wrist = { 0.6f, -4.15f, 15.8f };
	sculptedArm(b, { 0.0f, -1.85f, 12.8f }, { 0.35f, -3.75f, 13.2f }, wrist, 0.62f, 0.95f);
	const V3 blade = unit(V3{ 0.12f, -0.22f, 1.0f }), grip = wrist + V3{ 0.05f, -0.10f, 0.7f }, flat = unit(cross(blade, kFore));
	b.tint = toned(verdigris, 1.25f);
	b.rod(grip - blade * 0.6f, grip + blade * 0.7f, 0.17f, 6);
	b.block({ { grip + blade * 0.6f - flat * 0.6f - kFore * 0.2f, grip + blade * 0.6f + flat * 0.6f - kFore * 0.2f, grip + blade * 0.6f + flat * 0.6f + kFore * 0.2f, grip + blade * 0.6f - flat * 0.6f + kFore * 0.2f }, { grip + blade * 0.85f - flat * 0.6f - kFore * 0.2f, grip + blade * 0.85f + flat * 0.6f - kFore * 0.2f, grip + blade * 0.85f + flat * 0.6f + kFore * 0.2f, grip + blade * 0.85f - flat * 0.6f + kFore * 0.2f } });
	auto edge = [&](float h, float w) { return Ring{ grip + blade * h - flat * w, grip + blade * h - kFore * (w * 0.3f), grip + blade * h + flat * w, grip + blade * h + kFore * (w * 0.3f) }; };
	b.block({ edge(0.8f, 0.34f), edge(3.0f, 0.36f), edge(3.9f, 0.02f) });
	b.tint = verdigris;
	sculptedHead(b, { 0.08f, 0.0f, 14.0f }, false);
	b.tint = toned(verdigris, 0.92f); // helmet: bowl, brim, cheeks, a crest from front to back
	const V3 h = { 0.08f, 0.0f, 14.0f };
	b.skin({ hoop(h + V3{ -0.42f, 0.0f, 0.55f }, kUp, kFore, 0.62f, 0.80f, 12), hoop(h + V3{ -0.30f, 0.0f, 1.25f }, kUp, kFore, 0.78f, 0.86f, 12), hoop(h + V3{ -0.04f, 0.0f, 1.48f }, kUp, kFore, 1.04f, 0.88f, 12), hoop(h + V3{ -0.06f, 0.0f, 1.90f }, kUp, kFore, 0.90f, 0.78f, 12), hoop(h + V3{ -0.08f, 0.0f, 2.30f }, kUp, kFore, 0.40f, 0.36f, 12) }, true, true, 0.9f);
	b.plate({ { 0.55f, -0.85f }, { 1.40f, -0.45f }, { 1.52f, 0.0f }, { 1.40f, 0.45f }, { 0.55f, 0.85f } }, 15.40f, 15.52f);
	for (float s : { -1.0f, 1.0f })
		b.plaque(h + V3{ 0.42f, 0.66f * s, 0.75f }, kFore * -s, kUp, { { -0.30f, -0.45f }, { 0.30f, -0.45f }, { 0.34f, 0.62f }, { -0.34f, 0.62f } }, 0.10f);
	b.tint = toned(verdigris, 0.7f);
	Line plume;
	for (int i = 0; i <= 8; ++i)
	{
		const float a = 0.35f + 2.95f * static_cast<float>(i) / 8.0f;
		plume.push_back({ 0.0f + 1.75f * std::cos(a), 15.55f + 1.75f * std::sin(a) });
	}
	for (int i = 8; i >= 0; --i)
	{
		const float a = 0.35f + 2.95f * static_cast<float>(i) / 8.0f;
		plume.push_back({ 0.0f + 0.98f * std::cos(a), 15.45f + 0.86f * std::sin(a) });
	}
	b.slab(plume, -0.22f, 0.22f, 0.06f);
	b.tint = verdigris;
	sculptedArm(b, { 0.0f, 1.85f, 12.7f }, { -0.3f, 2.5f, 10.0f }, { 1.1f, 2.0f, 9.2f }, 0.62f, 0.95f);
	b.on("SHIELD", "SHEILD");
	b.tint = toned(verdigris, 0.95f);
	const V3 c = { 2.25f, -0.9f, 19.65f }, out = unit(V3{ 0.62f, -0.78f, 0.0f });
	b.turned(c - out * 0.35f, c + out * 0.7f, { { 0.0f, 4.0f }, { 0.12f, 4.22f }, { 0.34f, 4.22f }, { 0.36f, 3.6f }, { 0.70f, 2.2f }, { 0.86f, 1.0f }, { 0.87f, 0.9f }, { 1.0f, 0.4f } }, 24);
	b.tint = toned(verdigris, 1.25f);
	for (int i = 0; i < 12; ++i)
	{
		const float a = 6.2831853f * static_cast<float>(i) / 12.0f;
		const V3 r = cross(kUp, out), d = r * std::cos(a) + kUp * std::sin(a), q = unit(cross(out, d));
		b.plaque(c + out * 0.22f + d * 2.3f, q * -1.0f, unit(d - out * 0.22f), { { -0.10f, -1.2f }, { 0.10f, -1.2f }, { 0.34f, 0.5f }, { 0.0f, 1.2f }, { -0.34f, 0.5f } }, 0.12f);
	}
	b.level();
}

// ---- The victory memorial -------------------------------------------------------------------------

// A ring drawn by hand: round c, a one way, d the other.
Ring roundOf(V3 c, V3 a, V3 d, int n = 12, float power = 2.4f)
{
	Ring r;
	for (int i = 0; i < n; ++i)
	{
		const float t = 6.2831853f * (static_cast<float>(i) + 0.5f) / static_cast<float>(n), x = std::cos(t), y = std::sin(t);
		r.push_back(c + a * std::copysign(std::pow(std::fabs(x), 2.0f / power), x) + d * std::copysign(std::pow(std::fabs(y), 2.0f / power), y));
	}
	return r;
}
// An arm of bronze breaks out of the ground and holds up a sabre. mirrored: it leans the other way.
// Of the blade is left, by how badly it is hit: parts of it, up to which one.
void sabre(Builder &b, bool mirrored, const std::array<int, 4> &blade, bool handStays)
{
	b.metre = 0.11f;
	b.ruin = 0.0f; // (it breaks as drawn here)
	b.on("MEMORIAL");
	const float m = mirrored ? -1.0f : 1.0f; // (every x that is not alike on both sides by this)
	const Tint bronze = { 0.50f, 0.345f, 0.255f, 0.5f, 0.25f, Bare, 0.44f, 0.30f, 0.22f, 0.4f }, fold = toned(bronze, 0.5f), pale = { 0.84f, 0.79f, 0.66f, 0.9f, 0.0f, Earth, 0.70f, 0.63f, 0.48f, 0.07f }, steel = { 0.70f, 0.705f, 0.725f, 0.38f, 0.45f, Smooth, 0.60f, 0.605f, 0.63f, 0.25f }, trim = { 0.82f, 0.82f, 0.82f, 0.42f, 0.3f }, binding = { 0.44f, 0.085f, 0.07f, 0.65f, 0.0f, Smooth };
	const int hit = b.wear == Whole ? 0 : b.wear == Damaged ? 1 : b.wear == Ruined ? 2 : 3;
	// The ground it broke through: a ring of stone, slabs of it thrust up and out.
	b.tint = pale;
	Line round;
	for (int i = 0; i < 20; ++i)
		round.push_back({ 7.8f * std::cos(0.31415927f * static_cast<float>(i)), 7.8f * std::sin(0.31415927f * static_cast<float>(i)) });
	b.plate(round, -0.4f, 3.0f, 0.0f, 0.25f);
	const float turns[9] = { 0.0f, 38.0f, 84.0f, 121.0f, 163.0f, 204.0f, 241.0f, 287.0f, 325.0f };
	for (int i = 0; i < 9; ++i)
	{
		const bool gone = hit == 3 && (i == 1 || i == 6);
		b.hidden = gone;
		const float a = turns[i] * 0.0174533f, wide = any(171, i, 2.3f, 2.9f), high = any(172, i, 5.6f, 7.8f), reach = any(173, i, 9.6f, 10.6f), skew = any(174, i, -1.0f, 1.0f);
		const V3 out = { std::cos(a), std::sin(a), 0.0f }, side = cross(kUp, out);
		auto at = [&](float r, float s, float z) { return out * r + side * s + kUp * z; };
		b.tint = toned(pale, any(175, i, 0.85f, 1.1f));
		b.block({ { at(5.9f, -wide, 2.6f), at(7.5f, -wide, 2.4f), at(7.5f, wide, 2.4f), at(5.9f, wide, 2.6f) }, { at(6.9f, -wide * 0.95f, high * 0.72f), at(8.1f, -wide * 0.95f, high * 0.66f), at(8.1f, wide * 0.95f, high * 0.62f), at(6.9f, wide * 0.95f, high * 0.68f) }, { at(reach - 0.7f, skew - 0.7f, high), at(reach, skew - 0.7f, high - 0.6f), at(reach, skew + 0.8f, high - 0.8f), at(reach - 0.7f, skew + 0.8f, high - 0.2f) } });
	}
	b.hidden = false;
	b.tint = toned(pale, 0.7f);
	for (int i = 0; i < 12; ++i) // rubble between
	{
		const float a = any(176, i, 0.0f, 6.28f), r = any(177, i, 4.8f, 6.9f), s = any(178, i, 0.6f, 1.2f);
		const V3 c = { r * std::cos(a), r * std::sin(a), 3.0f };
		b.block({ { c + V3{ -s, -s * 0.7f, -0.4f }, c + V3{ s, -s * 0.8f, -0.4f }, c + V3{ s * 0.8f, s, -0.4f }, c + V3{ -s, s * 0.8f, -0.4f } }, { c + V3{ -s * 0.7f, -s * 0.4f, s * 0.9f }, c + V3{ s * 0.5f, -s * 0.6f, s * 0.7f }, c + V3{ s * 0.6f, s * 0.6f, s }, c + V3{ -s * 0.5f, s * 0.5f, s * 0.8f } } });
	}
	const float t = 0.6388f; // the grip leans by so much
	const V3 g = { m * std::cos(t), 0.0f, std::sin(t) }, up = { -m * std::sin(t), 0.0f, std::cos(t) }, G = { 5.2f * m, 0.0f, 21.4f };
	const V3 foot = { -2.0f * m, 0.0f, 2.4f }, wrist = { 3.7f * m, -0.3f, 15.4f }, f = unit(wrist - foot), fa = unit(cross(kLeft, f)) * -1.0f;
	auto arm = [&](float z, float a, float w) { return roundOf(foot + (wrist - foot) * z, fa * a, kLeft * w, 14); };
	b.tint = bronze;
	b.skin({ arm(-0.05f, 4.5f, 4.7f), arm(0.20f, 4.65f, 4.85f), arm(0.45f, 4.25f, 4.4f), arm(0.62f, 3.7f, 3.8f) }, false, false, 1.1f);
	b.hidden = !(hit == 3 && !handStays);
	{
		// Its stump: the bronze torn open, the iron that held it.
		b.tint = toned(bronze, 0.42f);
		b.loose = true;
		const Ring rim = arm(0.62f, 3.7f, 3.8f);
		Ring lip, in;
		for (size_t i = 0; i < rim.size(); ++i)
		{
			const V3 c = foot + (wrist - foot) * 0.62f;
			lip.push_back(rim[i] + f * any(179, static_cast<int>(i), 0.1f, 1.5f));
			in.push_back(c + (rim[i] - c) * 0.6f - f * 0.6f);
		}
		b.loft({ flipped(rim), flipped(lip), flipped(in) }, false, true);
		b.tint = kBar;
		const V3 c = foot + (wrist - foot) * 0.6f;
		for (const auto &q : { std::array<V3, 3>{ V3{ -1.4f * m, 1.6f, 0.0f }, V3{ 1.5f * m, 1.8f, 4.0f }, V3{ 4.8f * m, 2.0f, 5.6f } }, { V3{ 1.2f * m, -1.6f, 0.0f }, V3{ 1.6f * m, -1.4f, 3.0f }, V3{ 3.8f * m, -2.6f, 7.0f } }, { V3{ -1.0f * m, -1.2f, 0.0f }, V3{ -0.6f * m, -1.6f, 4.6f }, V3{ 1.6f * m, -0.8f, 6.8f } } })
		{
			b.rod(c + q[0], c + q[1], 0.32f, 6);
			b.rod(c + q[1], c + q[2], 0.32f, 6);
		}
		b.loose = false;
	}
	b.hidden = hit == 3 && !handStays;
	b.tint = bronze;
	b.skin({ arm(0.62f, 3.7f, 3.8f), arm(0.85f, 2.95f, 3.2f), arm(1.0f, 2.65f, 3.0f), roundOf({ 4.0f * m, -0.7f, 17.8f }, (g * -3.5f + kUp * 0.3f) * m, unit(V3{ -0.25f * m, 1.0f, 0.2f }) * 2.5f, 14), roundOf(G + V3{ -0.3f * m, -2.6f, -0.6f }, g * (-4.5f * m), unit(V3{ -0.4f * m, 0.8f, 0.45f }) * 1.9f, 14), roundOf(G + up * 0.7f + kRight * 3.4f, g * (-4.5f * m), unit(V3{ -0.5f * m, 0.35f, 0.7f }) * 1.35f, 14) }, false, true, 1.2f);
	// Four fingers round the grip, a thumb over them.
	auto about = [&](float turn, float far, float along) { const float a = turn * 0.0174533f; return G + g * along + up * (-far * std::cos(a)) + kRight * (far * std::sin(a)); };
	for (int i = 0; i < 4; ++i)
	{
		const float s = -3.55f + 2.3f * static_cast<float>(i), k = i == 0 ? 0.88f : i == 3 ? 0.96f : 1.04f;
		std::vector<Ring> r;
		const float way[8][3] = { { 78.0f, 3.2f, 1.10f }, { 104.0f, 3.7f, 1.30f }, { 135.0f, 3.45f, 1.16f }, { 168.0f, 3.4f, 1.12f }, { 192.0f, 3.55f, 1.18f }, { 225.0f, 3.1f, 1.05f }, { 256.0f, 2.95f, 1.02f }, { 284.0f, 2.6f, 0.70f } };
		for (int j = 0; j < 8; ++j)
		{
			const V3 c = about(way[j][0], way[j][1] * k, s), axis = unit(c - (G + g * s));
			r.push_back(roundOf(c, g * (1.13f * (j == 7 ? 0.75f : 1.0f)), axis * (way[j][2] * k), 9, 2.3f));
		}
		b.tint = bronze;
		b.skin(r, true, true, 1.1f);
		b.tint = toned(bronze, 1.25f); // nail
		const V3 c = about(262.0f, 3.95f * k, s), out = unit(c - (G + g * s));
		b.plaque(c - out * 0.12f, g * -m, unit(cross(out, g * -m)), { { -0.55f, -0.7f }, { 0.55f, -0.7f }, { 0.62f, 0.4f }, { 0.0f, 0.8f }, { -0.62f, 0.4f } }, 0.16f, 0.05f);
	}
	b.tint = bronze;
	b.skin({ roundOf(about(8.0f, 3.2f, 0.4f) + kLeft * 1.0f, g * 1.8f, unit(V3{ 0.5f * m, 0.6f, -0.6f }) * 1.6f, 10), roundOf(about(-32.0f, 3.9f, 2.0f), unit(g + up * -0.7f) * 1.45f, kLeft * 1.35f, 10), roundOf(about(-60.0f, 3.9f, 3.9f), unit(g * 0.7f - up) * 1.3f, kLeft * 1.15f, 10), roundOf(about(-88.0f, 3.6f, 4.9f), unit(g - up * 0.5f) * 1.15f, kLeft * 1.0f, 10), roundOf(about(-112.0f, 3.3f, 5.3f), g * 0.7f, kLeft * 0.6f, 10) }, true, true, 1.1f);
	b.tint = fold; // the creases of the palm and of the knuckles
	for (int i = 0; i < 3; ++i)
		b.rod(about(96.0f, 4.55f, -2.4f + 2.3f * static_cast<float>(i)), about(200.0f, 4.15f, -2.4f + 2.3f * static_cast<float>(i)), 0.10f, 4);
	// The grip in its binding, the pommel, the guard.
	b.tint = binding;
	{
		Line r;
		for (int i = 0; i <= 14; ++i)
			r.push_back({ static_cast<float>(i) / 14.0f, (i & 1) ? 1.78f : 1.55f });
		b.turned(G - g * 9.0f, G + g * 7.2f, r, 10);
	}
	b.tint = trim;
	b.turned(G - g * 11.4f, G - g * 8.8f, { { 0.0f, 1.6f }, { 0.15f, 2.4f }, { 0.65f, 2.6f }, { 0.85f, 1.9f }, { 1.0f, 1.9f } }, 8);
	const V3 C = G + g * 7.6f;
	{
		std::vector<Ring> r;
		const float path[8][3] = { { 8.3f, 3.2f, 0.45f }, { 7.9f, 2.0f, 0.7f }, { 6.7f, 0.7f, 0.8f }, { 4.0f, 0.0f, 0.95f }, { -4.0f, 0.0f, 0.95f }, { -5.9f, 0.7f, 0.8f }, { -6.6f, 2.0f, 0.7f }, { -6.5f, 3.2f, 0.45f } };
		for (int i = 0; i < 8; ++i)
		{
			const int a = std::max(i - 1, 0), c = std::min(i + 1, 7);
			const V3 d = unit((up * path[c][0] + g * path[c][1]) - (up * path[a][0] + g * path[a][1])), n = cross(kLeft, d), p = C + up * path[i][0] + g * path[i][1];
			r.push_back({ p - n * path[i][2] - kLeft * 1.25f, p + n * path[i][2] - kLeft * 1.25f, p + n * path[i][2] + kLeft * 1.25f, p - n * path[i][2] + kLeft * 1.25f });
		}
		b.block(r);
	}
	// The blade, curved, a groove along its back, in the parts it will break into.
	const V3 from = C + g * 0.2f, over = { 46.5f * m, 0.0f, 53.0f }, tip = { 78.3f * m, 0.0f, 64.3f };
	auto mid = [&](float u) { const float v = 1.0f - u; return from * (v * v) + over * (2.0f * v * u) + tip * (u * u); };
	const float cuts[5] = { 0.0f, 0.19f, 0.57f, 0.90f, 1.0f };
	b.tint = steel;
	++b.shape; // (one shape: where the parts still meet no edge shows)
	for (int part = 0; part < 4; ++part)
	{
		b.hidden = hit == 3 || part >= blade[static_cast<size_t>(hit)];
		std::vector<Ring> r;
		const int steps = part == 0 ? 3 : part == 3 ? 4 : 5;
		for (int i = 0; i <= steps; ++i)
		{
			const float u = cuts[part] + (cuts[part + 1] - cuts[part]) * static_cast<float>(i) / static_cast<float>(steps), point = std::clamp((u - 0.84f) / 0.16f, 0.0f, 1.0f);
			const V3 c = mid(u), d = unit(mid(u + 0.01f) - mid(u - 0.01f)), n = cross(d, kLeft) * m;
			const float wide = 3.4f * (0.92f + 0.35f * u * (1.0f - u)) * (1.0f - 0.97f * point * point), drop = 1.6f * point * point;
			// (torn where it breaks)
			const int cut = i == 0 ? part : i == steps ? part + 1 : 0;
			auto at = [&](float w, float y) { return c + n * (w * wide + drop) + kLeft * y + d * (cut > 0 && cut < 4 ? 1.6f * std::sin(w * 5.0f + static_cast<float>(cut) * 2.1f) : 0.0f); };
			r.push_back({ at(-1.0f, -0.05f), at(-0.55f, -0.36f), at(0.35f, -0.50f), at(0.55f, -0.30f), at(0.78f, -0.34f), at(1.0f, -0.42f), at(1.0f, 0.42f), at(0.78f, 0.34f), at(0.55f, 0.30f), at(0.35f, 0.50f), at(-0.55f, 0.36f), at(-1.0f, 0.05f) });
		}
		Builder::orient(r);
		for (size_t i = 0; i + 1 < r.size(); ++i)
			for (size_t k = 0; k < r[i].size(); ++k)
			{
				const size_t l = (k + 1u) % r[i].size();
				b.face({ r[i][k], r[i][l], r[i + 1][l], r[i + 1][k] });
			}
		b.face(flipped(r.front()));
		b.face(r.back());
	}
	b.hidden = !(hit == 1 && blade[1] == 3); // the point hangs across the end, broken off
	b.loose = true;
	{
		const V3 c = mid(0.885f), d = unit(V3{ 0.42f * m, 0.0f, 0.9f }), n = cross(d, kLeft) * m;
		auto at = [&](float h, float w, float y) { return c + d * h + n * w + kLeft * y; };
		b.block({ { at(-8.4f, -2.6f, -0.35f), at(-7.0f, 2.6f, -0.35f), at(-7.0f, 2.6f, 0.35f), at(-8.4f, -2.6f, 0.35f) }, { at(4.0f, -2.5f, -0.35f), at(4.0f, 2.4f, -0.35f), at(4.0f, 2.4f, 0.35f), at(4.0f, -2.5f, 0.35f) }, { at(12.6f, -0.2f, -0.12f), at(12.6f, 0.2f, -0.12f), at(12.6f, 0.2f, 0.12f), at(12.6f, -0.2f, 0.12f) } });
	}
	// What has fallen lies about the foot.
	b.hidden = hit < 2;
	for (int i = 0; i < 5; ++i)
	{
		b.tint = i < 3 ? pale : steel;
		const float a = any(181, i, 0.0f, 6.28f), r = any(182, i, 8.6f, 9.8f), s = any(183, i, 0.9f, 1.7f);
		b.aim({ r * std::cos(a), r * std::sin(a) * 0.9f, 0.3f }, any(184, i, -15.0f, 15.0f), any(185, i, 0.0f, 360.0f), any(186, i, -20.0f, 20.0f));
		b.box(-s, s, -s * 0.7f, s * 0.7f, -0.6f, i < 3 ? s : 0.25f, 0.12f);
	}
	b.level();
	b.loose = false;
	b.hidden = false;
}
void sabreRight(Builder &b) { sabre(b, false, { 4, 1, 0, 0 }, false); }
void sabreLeft(Builder &b) { sabre(b, true, { 4, 3, 2, 0 }, true); }

// ---- Monuments of the GLA -------------------------------------------------------------------------

const Tint kMonument = { 0.70f, 0.575f, 0.375f, 0.9f, 0.0f, Plaster }, kMonumentPale = { 0.74f, 0.69f, 0.57f, 0.85f, 0.0f, Plaster }, kSignStone = { 0.80f, 0.77f, 0.70f, 0.8f, 0.0f, Bare };

// The sign cut into stone: a sunk disc with a raised rim, the blades on it. right, up: along the wall it is on.
void carvedSign(Builder &b, V3 at, V3 right, V3 up, float r, Tint sign = kSignStone)
{
	const V3 out = unit(cross(right, up));
	const Tint was = b.tint;
	Line disc;
	for (int i = 0; i < 20; ++i)
		disc.push_back({ r * 1.18f * std::cos(0.31415927f * static_cast<float>(i)), r * 1.18f * std::sin(0.31415927f * static_cast<float>(i)) });
	b.tint = toned(was, 0.55f);
	b.plaque(at, right, up, disc, 0.06f);
	b.tint = toned(was, 1.1f);
	++b.shape;
	auto p = [&](int i, float k, float h) { const float a = 0.31415927f * static_cast<float>(i); return at + unit(right) * (r * k * std::cos(a)) + unit(up) * (r * k * std::sin(a)) + out * h; };
	for (int i = 0; i < 20; ++i)
	{
		b.face({ p(i, 1.14f, 0.05f), p(i, 1.20f, 0.30f), p(i + 1, 1.20f, 0.30f), p(i + 1, 1.14f, 0.05f) });
		b.face({ p(i, 1.20f, 0.30f), p(i, 1.30f, 0.0f), p(i + 1, 1.30f, 0.0f), p(i + 1, 1.20f, 0.30f) });
	}
	crest(b, at + out * 0.07f, right, up, r, sign);
	b.tint = was;
}
// A stone cut in the shape of a blade, seen from in front: outline, how thick below and above, chipped edge.
void uprightStone(Builder &b, const Line &front, float y0, float y1, float z0, float z1, float lean)
{
	auto half = [&](float z) { return lean * (z - z0) / (z1 - z0); };
	Ring a, c, a1, c1;
	P2 m = { 0.0f, 0.0f };
	for (P2 p : front)
		m = { m.x + p.x / static_cast<float>(front.size()), m.y + p.y / static_cast<float>(front.size()) };
	for (P2 p : front)
	{
		const P2 q = { p.x + (m.x - p.x) * 0.045f, p.y + (m.y - p.y) * 0.03f };
		a.push_back({ q.x, y0 + half(q.y), q.y });
		a1.push_back({ p.x, y0 + 0.4f + half(p.y), p.y });
		c1.push_back({ p.x, y1 - 0.4f - half(p.y), p.y });
		c.push_back({ q.x, y1 - half(q.y), q.y });
	}
	b.block({ a, a1, c1, c });
}
// Marks where shots struck a wall.
void shotMarks(Builder &b, V3 at, V3 right, V3 up, float w, float h, int n, int seed)
{
	const Tint was = b.tint;
	const bool shades = !b.loose;
	b.loose = true;
	b.tint = toned(was, 0.35f);
	for (int i = 0; i < n; ++i)
	{
		const float r = any(seed, i * 3, 0.18f, 0.55f), x = any(seed, i * 3 + 1, -0.5f, 0.5f) * w, y = any(seed, i * 3 + 2, -0.5f, 0.5f) * h;
		Line l;
		for (int k = 0; k < 7; ++k)
		{
			const float a = 6.2831853f * static_cast<float>(k) / 7.0f, q = r * any(seed + 1, i * 7 + k, 0.6f, 1.25f);
			l.push_back({ x + q * std::cos(a), y + q * std::sin(a) });
		}
		b.plaque(at, right, up, l, 0.04f);
	}
	b.loose = !shades;
	b.tint = was;
}
void signStone(Builder &b)
{
	const bool damaged = b.wear == Damaged;
	b.metre = 0.11f;
	b.on("PEDESTAL", "PMGLASTALG");
	b.use(kMonument);
	b.box(-10.7f, 10.7f, -2.9f, 2.9f, -0.4f, 1.4f, 0.25f);
	b.box(-10.1f, 10.1f, -2.5f, 2.5f, 1.2f, 8.9f, 0.1f);
	b.box(-10.35f, 10.35f, -2.7f, 2.7f, 8.8f, 9.5f, 0.12f);
	b.box(-10.1f, 10.1f, -2.5f, 2.5f, 9.4f, 18.1f, 0.1f);
	b.box(-10.7f, 10.7f, -2.85f, 2.85f, 17.6f, 18.4f, 0.15f);
	b.box(-11.3f, 11.3f, -3.2f, 3.2f, 18.3f, 19.6f, 0.3f);
	for (V3 out : { kRight, kLeft })
	{
		// The panel in its frame, words cut in it; blocks to both sides below.
		const V3 r = cross(kUp, out), m = out * 2.5f + kUp * 13.7f;
		b.tint = toned(kMonument, 0.6f);
		b.plaque(m, r, kUp, 16.8f, 6.9f, 0.05f);
		b.tint = toned(kMonument, 1.1f);
		b.plaque(m + kUp * 3.45f, r, kUp, 17.4f, 0.6f, 0.35f, 0.1f);
		b.plaque(m - kUp * 3.45f, r, kUp, 17.4f, 0.6f, 0.35f, 0.1f);
		b.plaque(m + r * 8.4f, r, kUp, 0.6f, 6.3f, 0.35f, 0.1f);
		b.plaque(m - r * 8.4f, r, kUp, 0.6f, 6.3f, 0.35f, 0.1f);
		b.tint = kMonumentPale;
		b.plaque(m, r, kUp, 15.0f, 5.3f, 0.25f, 0.12f);
		b.tint = toned(kMonument, 0.33f);
		writing(b, m + kUp * 1.25f + out * 0.27f, r, kUp, 12.4f, 2.0f, "KESOUL");
		writing(b, m - kUp * 1.25f + out * 0.27f, r, kUp, 13.4f, 1.6f, "VARADEM");
		b.tint = toned(kMonument, 1.06f);
		for (float x : { -6.6f, 0.0f, 6.6f })
			b.plaque(out * 2.5f + r * x + kUp * 5.0f, r, kUp, 5.8f, 6.2f, 0.18f, 0.12f);
		b.hidden = !damaged;
		shotMarks(b, out * 2.78f + kUp * 9.4f, r, kUp, 17.0f, 13.0f, 16, 191);
		b.hidden = false;
	}
	b.on("STONE", "MESH04");
	b.use(kMonument);
	Line front = { { -9.6f, 19.4f }, { 9.6f, 19.4f }, { 8.9f, 23.4f }, { 8.55f, 25.3f }, { 8.2f, 27.3f }, { 8.0f, 28.4f }, { 5.6f, 31.6f }, { 4.2f, 32.76f }, { 3.0f, 33.7f }, { -3.0f, 33.7f }, { -5.6f, 31.6f }, { -8.0f, 28.4f } };
	if (damaged) // a corner shot away
		front = { { -9.6f, 19.4f }, { 9.6f, 19.4f }, { 8.9f, 23.4f }, { 7.2f, 25.0f }, { 6.9f, 27.4f }, { 5.0f, 28.4f }, { 4.4f, 30.6f }, { 2.4f, 31.4f }, { 1.6f, 32.7f }, { -3.0f, 32.7f }, { -5.6f, 31.6f }, { -8.0f, 28.4f } };
	uprightStone(b, front, -1.6f, 1.6f, 19.4f, 33.7f, 0.25f);
	for (V3 out : { kRight, kLeft })
	{
		carvedSign(b, out * 1.5f + kUp * 25.7f, cross(kUp, out), unit(kUp - out * 0.02f), 4.5f);
		b.hidden = !damaged;
		shotMarks(b, out * 1.6f + kUp * 24.6f, cross(kUp, out), kUp, 12.0f, 8.0f, 9, 193);
		b.hidden = false;
	}
	b.on("PEDESTAL", "PMGLASTALG");
	b.hidden = !damaged;
	b.loose = true;
	strewn(b, { { 7.0f, -3.4f, 1.4f }, { 8.0f, 3.3f, 1.4f } }, 7, 195, kMonument, 0.6f);
	b.loose = false;
	b.hidden = false;
}
// Thrown over: the pedestal on its face, the stone on top of it.
void signStoneFallen(Builder &b)
{
	b.metre = 0.11f;
	b.on("PEDESTAL", "PMGLASTALG");
	b.use(kMonument);
	b.box(-10.7f, 10.7f, -2.0f, 4.2f, -0.6f, 1.2f, 0.3f); // where it stood
	b.box(-9.6f, -3.0f, -1.6f, 3.0f, 1.0f, 2.2f, 0.4f);
	b.aim({ 0.6f, -1.4f, 2.7f }, -3.0f, -87.0f, 3.0f); // x: from its foot to its ledge
	b.box(0.0f, 12.4f, -10.1f, 10.1f, -2.5f, 2.5f, 0.15f);
	b.box(12.2f, 13.8f, -11.0f, 11.0f, -2.9f, 2.9f, 0.3f);
	const V3 m = { 7.6f, 0.0f, 2.5f };
	b.tint = kMonumentPale;
	b.plaque(m, kRight, kFore, 15.0f, 5.3f, 0.2f, 0.12f);
	b.tint = kMonument;
	shotMarks(b, m + kUp * 0.22f, kRight, kFore, 17.0f, 11.0f, 14, 197);
	b.on("STONE", "MESH04");
	b.use(kMonument);
	// (drawn standing, laid on its back)
	b.aim({ -0.4f, 1.2f, 6.2f }, 4.0f, -96.0f, 2.0f);
	{
		const V3 x = b.ax, y = b.ay, z = b.az;
		b.ax = y * -1.0f;
		b.az = x;
		b.ay = z * -1.0f;
		b.origin = b.origin - b.az * 19.4f;
	}
	const Line front = { { -9.6f, 19.6f }, { -2.0f, 18.9f }, { 3.4f, 20.2f }, { 9.2f, 19.4f }, { 8.0f, 28.4f }, { 5.6f, 31.6f }, { 3.0f, 32.9f }, { -3.0f, 32.9f }, { -5.0f, 30.6f }, { -7.2f, 29.8f }, { -8.2f, 27.4f } };
	uprightStone(b, front, -1.5f, 1.6f, 19.4f, 33.7f, 0.2f);
	carvedSign(b, kRight * 1.42f + kUp * 25.4f, kFore, kUp, 4.6f);
	shotMarks(b, kRight * 1.55f + kUp * 25.4f, kFore, kUp, 13.0f, 9.0f, 14, 199);
	b.level();
	b.on("PEDESTAL", "PMGLASTALG");
	strewn(b, { { -10.4f, -8.0f, 2.2f }, { 11.0f, -9.0f, 2.0f }, { 3.0f, 4.0f, 2.4f }, { -6.0f, -15.0f, 1.6f } }, 8, 201, kMonument, 0.7f);
}

// The tank that pulls it down: seen from far off, sand-coloured, its number on its side.
void pullingTank(Builder &b)
{
	b.on("TANK", "TANK");
	b.aim({ -8.25f, -155.0f, 0.0f }, 0.0f, 90.0f);
	b.across = kFore;
	b.middle = b.origin;
	b.use(kPlain);
	b.slab({ { -13.6f, 2.2f }, { 12.4f, 2.2f }, { 15.4f, 4.4f }, { 15.2f, 5.6f }, { 6.0f, 7.4f }, { -14.2f, 7.4f }, { -15.0f, 5.0f } }, -5.6f, 5.6f, 0.25f);
	b.slab({ { -14.8f, 5.6f }, { 13.8f, 5.6f }, { 14.4f, 6.2f }, { 5.6f, 7.7f }, { -14.6f, 7.7f } }, -8.2f, 8.2f, 0.2f);
	b.use(kPlain, true);
	for (float x : { -13.0f, -7.6f, -2.2f, 3.2f }) // skirts
		b.box(x, x + 5.1f, 8.1f, 8.45f, 3.6f, 6.9f, 0.1f);
	b.tint = kRubber;
	b.slab({ { -14.6f, 1.6f }, { -12.8f, 0.2f }, { 11.6f, 0.2f }, { 14.6f, 2.4f }, { 14.4f, 4.6f }, { 13.0f, 5.4f }, { -13.4f, 5.4f }, { -14.8f, 4.0f } }, 5.4f, 8.0f, 0.2f);
	for (int i = 0; i < 7; ++i)
		b.roadWheel(-11.4f + 3.8f * static_cast<float>(i), 8.05f, 1.9f, 1.5f, 0.5f, false);
	b.use(kGrille);
	b.box(-14.0f, -8.6f, -4.8f, 4.8f, 7.6f, 7.85f);
	b.tint = kSteel;
	for (int i = 0; i < 6; ++i)
		b.box(-13.7f + 0.9f * static_cast<float>(i), -13.4f + 0.9f * static_cast<float>(i), -4.6f, 4.6f, 7.8f, 8.0f);
	// Turret, wide and flat, boxes hung round it, the gun.
	b.tint = kPlain;
	auto deck = [&](float z, float in) { return Ring{ { -12.4f + in, -8.6f + in, z }, { -2.6f, -10.3f + in * 1.2f, z }, { 3.4f - in * 1.5f, -4.6f + in, z }, { 3.4f - in * 1.5f, 4.6f - in, z }, { -2.6f, 10.3f - in * 1.2f, z }, { -12.4f + in, 8.6f - in, z } }; };
	b.block({ deck(7.7f, 1.4f), deck(9.0f, 0.0f), deck(11.8f, 0.6f), deck(12.9f, 2.0f) });
	b.slab({ { 1.6f, 8.6f }, { 5.4f, 9.2f }, { 5.4f, 11.6f }, { 1.6f, 12.2f } }, -2.0f, 2.0f, 0.3f);
	b.turned({ 5.0f, 0.0f, 10.4f }, { 33.3f, 0.0f, 11.2f }, { { 0.0f, 1.25f }, { 0.20f, 1.15f }, { 0.21f, 0.80f }, { 0.44f, 0.78f }, { 0.45f, 1.10f }, { 0.60f, 1.10f }, { 0.61f, 0.72f }, { 0.90f, 0.66f }, { 0.91f, 0.95f }, { 0.99f, 0.95f } }, 10);
	b.tint = kBore;
	b.turned({ 33.2f, 0.0f, 11.2f }, { 33.4f, 0.0f, 11.2f }, { { 0.0f, 0.55f }, { 1.0f, 0.55f } }, 8);
	b.tint = kPlain;
	b.turned({ -5.6f, 3.2f, 12.6f }, { -5.6f, 3.2f, 14.4f }, { { 0.0f, 2.1f }, { 0.8f, 1.9f }, { 1.0f, 1.5f } }, 12);
	b.turned({ -5.6f, -3.4f, 12.6f }, { -5.6f, -3.4f, 13.4f }, { { 0.0f, 1.8f }, { 1.0f, 1.6f } }, 12);
	b.tint = kGunmetal;
	b.box(-5.6f, -1.2f, 2.9f, 3.5f, 14.9f, 15.6f, 0.08f);
	b.rod({ -1.4f, 3.2f, 15.3f }, { 2.6f, 3.2f, 15.4f }, 0.18f, 6);
	b.rod({ -11.0f, -5.6f, 12.0f }, { -11.4f, -5.7f, 16.9f }, 0.09f, 4);
	b.use(kCanvas, true);
	b.box(-12.8f, -9.4f, 7.2f, 9.2f, 9.2f, 11.4f, 0.4f);
	b.box(-8.8f, -5.6f, 8.3f, 9.8f, 9.4f, 11.2f, 0.35f);
	b.use(kCanvas);
	b.box(-14.4f, -12.0f, -6.0f, 6.0f, 9.4f, 11.6f, 0.4f);
	b.tint = kSteel; // where the rope is made fast
	b.box(15.0f, 16.2f, -0.5f, 0.5f, 3.6f, 4.6f, 0.1f);
	b.tint = kLamp;
	for (float y : { -5.6f, 5.6f })
		b.box(13.9f, 14.3f, y - 0.6f, y + 0.6f, 6.0f, 6.9f, 0.05f);
	b.tint = kWhite;
	b.starOn({ -1.0f, 0.0f, 12.92f }, kRight, kFore, 1.7f);
	b.level();
}
// The great stone, ropes round it: it breaks in three as it comes down.
void signStoneRoped(Builder &b)
{
	b.metre = 0.10f;
	b.on("BASE", "BASE");
	b.use(kMonument);
	b.box(-20.4f, 20.4f, -5.2f, 5.2f, -0.5f, 5.3f, 0.2f);
	b.box(-20.9f, 20.9f, -5.5f, 5.5f, -0.5f, 1.4f, 0.25f);
	b.box(-20.9f, 20.9f, -5.6f, 5.6f, 5.2f, 6.2f, 0.2f);
	b.box(-21.6f, 21.6f, -6.0f, 6.0f, 6.1f, 7.6f, 0.4f);
	b.box(-19.4f, 19.4f, -4.4f, 4.4f, 7.4f, 8.1f, 0.1f);
	for (V3 out : { kRight, kLeft })
	{
		const V3 r = cross(kUp, out);
		b.tint = kMonumentPale;
		b.plaque(out * 5.2f + kUp * 3.4f, r, kUp, 30.0f, 2.8f, 0.25f, 0.12f);
		b.tint = toned(kMonument, 0.33f);
		writing(b, out * 5.47f + kUp * 3.4f, r, kUp, 26.0f, 2.2f, "KESOUL VARADEM ORHAI");
	}
	// Two cracks run down to its corner; what lies below, between and above them are pieces of their own.
	const Line low = { { -14.0f, 26.8f }, { -9.4f, 25.2f }, { -8.0f, 22.6f }, { -2.6f, 20.4f }, { -0.6f, 17.6f }, { 5.4f, 15.4f }, { 7.4f, 12.6f }, { 13.0f, 10.8f }, { 18.1f, 8.2f } };
	const Line high = { { -6.6f, 34.1f }, { -3.8f, 30.2f }, { 0.4f, 28.4f }, { 2.6f, 23.6f }, { 7.2f, 21.0f }, { 9.4f, 16.6f }, { 14.0f, 13.6f }, { 18.1f, 8.3f } };
	auto piece = [&](const char *name, const char *joint, Line outline) {
		b.on(name, joint);
		b.use(kMonument);
		uprightStone(b, outline, -3.15f, 3.0f, 8.1f, 34.1f, 0.9f);
	};
	Line below = { { -18.1f, 8.1f } };
	below.insert(below.end(), low.rbegin(), low.rend());
	piece("LOWER", "LOWERSECTION", below);
	Line between(low.begin(), low.end() - 1);
	between.push_back({ 18.1f, 8.25f });
	between.insert(between.end(), high.rbegin() + 1, high.rend());
	piece("BETWEEN", "STATUE", between);
	Line above(high.begin(), high.end());
	above.insert(above.end(), { { 13.9f, 27.0f }, { 6.6f, 34.1f } });
	piece("UPPER", "UPPERPIECE", above);
	// The sign: its left and its right half stay on the pieces they are carved in.
	b.on("BETWEEN", "STATUE");
	b.use(kMonument);
	for (V3 out : { kRight, kLeft })
		carvedSign(b, out * 2.62f + kUp * 20.6f + V3{ -0.6f, 0.0f, 0.0f }, cross(kUp, out), unit(kUp - out * 0.035f), 7.4f);
	// Ropes round it, knotted in front.
	b.on("ROPE", "ROPE");
	const Tint rope = { 0.42f, 0.27f, 0.17f, 0.95f, 0.0f, Cloth, 0.30f, 0.18f, 0.11f, 0.06f };
	b.use(rope);
	const V3 knot = { -4.2f, -23.4f, 15.6f };
	auto run = [&](const Ring &way) {
		for (size_t i = 0; i + 1 < way.size(); ++i)
			b.rod(way[i], way[i + 1], 0.32f, 6);
	};
	run({ knot, { -9.4f, -2.8f, 31.6f }, { -9.3f, 2.6f, 32.0f }, { 17.0f, 3.0f, 15.6f }, { 17.2f, -3.2f, 15.4f }, knot });
	run({ knot, { -16.8f, -3.2f, 15.4f }, { -17.0f, 3.0f, 15.8f }, { 14.4f, 2.6f, 26.0f }, { 14.6f, -2.8f, 25.6f }, knot });
	b.turned(knot + V3{ 0.0f, 0.9f, 0.2f }, knot + V3{ 0.0f, -0.4f, -0.2f }, { { 0.0f, 0.4f }, { 0.3f, 0.9f }, { 0.7f, 0.9f }, { 1.0f, 0.4f } }, 8);
	b.on("MAINROPE", "MAINROPE");
	b.use(rope);
	{
		std::vector<Ring> r; // it hangs a little
		for (int i = 0; i <= 8; ++i)
		{
			const float k = static_cast<float>(i) / 8.0f;
			const V3 p = V3{ -4.3f, -22.6f, 15.6f } + (V3{ -8.2f, -140.2f, 4.2f } - V3{ -4.3f, -22.6f, 15.6f }) * k - kUp * (4.0f * k * (1.0f - k));
			r.push_back(hoop(p, kLeft * -1.0f, kUp, 0.30f, 0.30f, 6));
		}
		b.skin(r, true, true, 1.0f);
	}
	pullingTank(b);
}

const Tint kGilt = { 0.93f, 0.67f, 0.22f, 0.36f, 0.25f, Smooth, 0.78f, 0.52f, 0.16f, 0.10f }, kColumnStone = { 0.74f, 0.68f, 0.56f, 0.88f, 0.0f, Plaster }, kRustyStone = { 0.56f, 0.40f, 0.25f, 0.92f, 0.0f, Earth, 0.46f, 0.30f, 0.17f, 0.25f };

// An automatic rifle in gilt metal: x to its muzzle, z up; 34 long, its grip at nought.
void giltRifle(Builder &b)
{
	b.tint = toned(kGilt, 0.75f);
	b.slab({ { -15.6f, -3.1f }, { -14.8f, -3.3f }, { -5.0f, -0.9f }, { -4.6f, 1.2f }, { -15.4f, 0.8f } }, -0.75f, 0.75f, 0.25f); // stock
	b.tint = kGilt;
	b.slab({ { -5.0f, -0.9f }, { 4.4f, -0.9f }, { 4.4f, 1.0f }, { 3.2f, 1.9f }, { -3.8f, 1.9f }, { -5.0f, 1.2f } }, -0.95f, 0.95f, 0.2f);
	b.slab({ { -2.6f, -3.9f }, { -1.0f, -4.1f }, { 0.4f, -0.8f }, { -1.5f, -0.8f } }, -0.6f, 0.6f, 0.2f);
	b.slab({ { 0.2f, -1.9f }, { 0.4f, -2.1f }, { 2.0f, -2.0f }, { 2.2f, -0.8f }, { 1.9f, -0.8f }, { 1.7f, -1.8f } }, -0.2f, 0.2f);
	b.slab({ { 1.6f, -0.8f }, { 2.4f, -3.4f }, { 4.2f, -6.0f }, { 6.2f, -5.0f }, { 4.7f, -2.9f }, { 4.1f, -0.8f } }, -0.62f, 0.62f, 0.2f); // magazine
	b.tint = toned(kGilt, 0.75f);
	b.slab({ { 4.3f, -0.9f }, { 10.4f, -0.7f }, { 10.4f, 0.4f }, { 4.3f, 0.5f } }, -0.95f, 0.95f, 0.25f);
	b.slab({ { 4.6f, 0.7f }, { 9.8f, 0.7f }, { 9.6f, 1.9f }, { 4.8f, 1.9f } }, -0.75f, 0.75f, 0.25f);
	b.tint = kGilt;
	b.turned({ 4.0f, 0.0f, 0.2f }, { 18.6f, 0.0f, 0.2f }, { { 0.0f, 0.42f }, { 0.94f, 0.40f }, { 0.95f, 0.62f }, { 1.0f, 0.58f } }, 8);
	b.turned({ 9.4f, 0.0f, 1.35f }, { 13.0f, 0.0f, 1.35f }, { { 0.0f, 0.36f }, { 1.0f, 0.36f } }, 8);
	b.slab({ { 12.2f, 0.2f }, { 13.2f, 0.2f }, { 13.2f, 1.7f }, { 12.4f, 1.7f } }, -0.35f, 0.35f, 0.06f);
	b.slab({ { 16.4f, 0.3f }, { 17.6f, 0.3f }, { 17.2f, 2.8f }, { 16.8f, 2.8f } }, -0.22f, 0.22f, 0.04f);
	b.slab({ { 3.0f, 1.8f }, { 4.6f, 1.8f }, { 4.6f, 2.6f }, { 4.1f, 2.7f } }, -0.3f, 0.3f, 0.05f);
	b.tint = toned(kGilt, 0.4f);
	b.box(-2.4f, 1.6f, -1.0f, -0.93f, 0.4f, 1.1f);
	b.rod({ 0.6f, -0.9f, 0.8f }, { 0.6f, -1.7f, 0.8f }, 0.2f, 6);
}
// A forearm that ends in a fist: x up along it; the fist shut round something that runs along z.
void giltArm(Builder &b)
{
	b.tint = kGilt;
	auto at = [&](float x, float w, float h, float y = 0.0f) { return roundOf({ x, y, 0.0f }, kLeft * w, kUp * h, 12); };
	b.skin({ at(-0.6f, 1.9f, 1.9f), at(0.0f, 2.1f, 2.05f), at(0.8f, 1.7f, 1.7f), at(3.2f, 1.75f, 1.65f), at(6.4f, 1.35f, 1.3f), at(8.4f, 1.0f, 1.15f), at(9.6f, 1.15f, 1.55f, 0.1f), at(11.2f, 1.1f, 1.85f, 0.55f), at(12.6f, 0.8f, 1.8f, 1.0f) }, true, true, 1.1f);
	for (int i = 0; i < 4; ++i)
	{
		const float z = -1.42f + 0.95f * static_cast<float>(i);
		const V3 c = { 12.0f, -0.35f, z };
		std::vector<Ring> r;
		for (int j = 0; j < 7; ++j)
		{
			const float a = (40.0f - 47.0f * static_cast<float>(j)) * 0.0174533f, k = j == 6 ? 1.25f : (j & 1) ? 1.55f : 1.66f;
			const V3 o = { std::cos(a + 0.6f), std::sin(a + 0.6f), 0.0f };
			r.push_back(roundOf(c + o * k, kUp * (j == 6 ? 0.32f : 0.47f), o * (j == 6 ? 0.34f : 0.5f), 8, 2.2f));
		}
		b.skin(r, true, true, 1.1f);
	}
	b.skin({ roundOf({ 10.0f, -0.6f, 1.4f }, unit(V3{ 0.3f, 1.0f, 0.0f }) * 0.8f, kUp * 0.7f, 8), roundOf({ 11.0f, -1.6f, 1.5f }, unit(V3{ 0.8f, 0.6f, 0.0f }) * 0.65f, kUp * 0.6f, 8), roundOf({ 12.1f, -2.35f, 1.1f }, unit(V3{ 0.4f, 1.0f, 0.0f }) * 0.55f, kUp * 0.55f, 8), roundOf({ 13.0f, -2.4f, 0.6f }, unit(V3{ 0.0f, 1.0f, 0.0f }) * 0.35f, kUp * 0.4f, 8) }, true, true, 1.1f);
}
// A round column: from the ground, or laid down. h: from its foot to under its head.
void columnShaft(Builder &b, const Standing &s, float h0, float h1, float r)
{
	b.tint = kColumnStone;
	std::vector<Ring> rings;
	const int drums = 5;
	for (int i = 0; i < drums; ++i)
	{
		const float a = h0 + (h1 - h0) * static_cast<float>(i) / static_cast<float>(drums), e = h0 + (h1 - h0) * static_cast<float>(i + 1) / static_cast<float>(drums);
		rings.push_back(s.round(r, a + 0.12f, 20));
		rings.push_back(s.round(r, e - 0.12f, 20));
		rings.push_back(s.round(r * 0.965f, e - 0.05f, 20));
		if (i + 1 < drums)
			rings.push_back(s.round(r * 0.965f, e + 0.05f, 20));
	}
	b.skin(rings, true, true, 0.4f);
	// The sign carved into two of its sides, following its round.
	for (float f : { -1.0f, 1.0f })
	{
		const V3 out = s.side * f, right = cross(s.up, out), foot = s.foot;
		b.fit = [=](V3 p) {
			const float in = dot(p - foot, out), x = dot(p - foot, right);
			return p + out * (std::sqrt(std::max(r * r - x * x, 0.0f)) - in + 0.05f);
		};
		crest(b, s.at(f * r, 0.0f, h0 + (h1 - h0) * 0.80f), right, s.up, 3.5f, { 0.25f, 0.17f, 0.10f, 0.9f });
		b.fit = nullptr;
	}
}
void columnHead(Builder &b, const Standing &s, float h)
{
	b.tint = toned(kColumnStone, 1.06f);
	b.skin({ s.round(5.2f, h, 20), s.round(6.2f, h + 0.7f, 20), s.round(6.2f, h + 2.4f, 20), s.round(5.5f, h + 2.5f, 20), s.round(5.5f, h + 3.8f, 20) }, true, true, 0.4f);
	b.tint = kColumnStone;
	b.block({ s.square(2.9f, h + 3.7f), s.square(2.8f, h + 4.6f), s.square(1.9f, h + 5.9f) });
}
void columnFoot(Builder &b, bool torn)
{
	b.tint = kRustyStone;
	const Standing s({ 0.0f, 0.0f, 0.0f }, kUp);
	b.skin({ s.round(10.4f, -0.5f, 24), s.round(10.4f, 3.9f, 24), s.round(10.1f, 4.2f, 24) }, false, true, 0.4f);
	b.skin({ s.round(8.3f, 4.1f, 24), s.round(8.3f, 6.1f, 24), s.round(8.1f, 6.3f, 24) }, false, true, 0.4f);
	if (!torn)
		b.skin({ s.round(6.6f, 6.2f, 24), s.round(6.6f, 7.7f, 24), s.round(5.5f, 8.6f, 24) }, false, true, 0.4f);
}
void rifleColumn(Builder &b)
{
	b.metre = 0.11f;
	b.on("COLUMN", "COLUMN");
	b.use(kColumnStone);
	columnFoot(b, false);
	const Standing s({ 0.0f, 0.0f, 0.0f }, kUp);
	columnShaft(b, s, 8.2f, 38.0f, 5.15f);
	columnHead(b, s, 37.9f);
	b.on("ARM", "HAND01");
	b.use(kGilt);
	b.aim({ -0.4f, -0.4f, 43.7f }, 87.0f, 90.0f);
	giltArm(b);
	b.on("RIFLE", "GRIP");
	b.use(kGilt);
	// (shut in the fist by its forestock)
	b.aim({ -0.9f, -1.4f, 56.3f }, 22.0f, 90.0f, 8.0f);
	b.origin = b.origin + b.turnedTo({ 1.0f, 0.0f, 0.0f });
	giltRifle(b);
	b.level();
}
void rifleColumnFallen(Builder &b)
{
	b.metre = 0.11f;
	b.on("COLUMN", "COLUMN");
	b.use(kColumnStone);
	b.origin = { 8.4f, 0.0f, -1.2f };
	columnFoot(b, true);
	for (int i = 0; i < 9; ++i) // stones where it tore off
	{
		b.tint = toned(kRustyStone, any(212, i, 0.7f, 1.2f));
		const float a = any(213, i, 0.0f, 6.28f), r = any(214, i, 0.5f, 6.0f), k = any(215, i, 0.9f, 2.0f);
		b.aim({ 8.4f + r * std::cos(a), r * std::sin(a), 5.0f }, any(216, i, -20.0f, 20.0f), any(217, i, 0.0f, 360.0f), any(218, i, -20.0f, 20.0f));
		b.box(-k, k, -k * 0.8f, k * 0.8f, -0.8f, k, 0.15f);
	}
	b.level();
	const Standing down({ 14.0f, 0.2f, 6.9f }, { 52.0f, 0.6f, 4.6f }, 66.0f);
	b.stamps = { { b.part } };
	columnShaft(b, down, 0.0f, 34.0f, 5.1f);
	b.tint = toned(kColumnStone, 1.1f);
	b.skin({ down.round(5.0f, 33.8f, 20), down.round(6.1f, 34.4f, 20), down.round(6.1f, 36.0f, 20) }, true, true, 0.4f);
	const Standing disc({ 53.6f, 4.4f, 1.4f }, { 55.2f, 5.0f, 3.4f }); // the rest of its head leans there
	b.skin({ disc.round(5.4f, 0.0f, 20), disc.round(5.4f, 1.3f, 20) }, true, true, 0.4f);
	const Tint black = toned(kColumnStone, 0.75f);
	strewn(b, { { 30.0f, 7.0f, 3.0f }, { 42.0f, -6.6f, 2.6f }, { 57.0f, -3.0f, 4.0f }, { 22.0f, -7.0f, 2.4f } }, 8, 219, black, 0.9f);
	b.on("ARM", "HAND01");
	b.use(kColumnStone);
	b.aim({ 61.8f, -1.2f, 1.2f }, 12.0f, 24.0f, 9.0f); // the block the arm stood on
	b.block({ { { -2.6f, -2.8f, -1.6f }, { -2.6f, 2.8f, -1.6f }, { -2.6f, 2.8f, 1.8f }, { -2.6f, -2.8f, 1.8f } }, { { 2.0f, -1.9f, -1.3f }, { 2.0f, 1.9f, -1.3f }, { 2.0f, 1.9f, 1.3f }, { 2.0f, -1.9f, 1.3f } } });
	b.aim({ 59.6f, 4.6f, 1.7f }, -4.0f, 8.0f, 90.0f);
	giltArm(b);
	b.tint = kGilt;
	broken(b, { -0.6f, 0.0f, 0.0f }, kAft, 1.6f, 21);
	b.aim({ 71.6f, 6.6f, 1.15f }, 1.5f, 150.0f, 84.0f);
	giltRifle(b);
	b.level();
	strewn(b, { { 60.0f, 0.0f, 4.0f }, { 66.0f, -2.0f, 3.0f } }, 6, 221, kColumnStone, 0.8f);
}
}

const std::vector<Design> &designsMonuments()
{
	static const std::vector<Design> s_designs = {
		bright(1.0f, { "prg01", {}, {}, {}, [](Builder &b) { field(b, kPrg01, 3000, kFieldBrown); }, false, false, 2048u }),
		bright(1.0f, { "prg04", {}, {}, {}, [](Builder &b) { field(b, kPrg04, 3100, kFieldBrown); }, false, false, 2048u }),
		bright(1.0f, { "prg06", {}, {}, {}, [](Builder &b) { field(b, kPrg06, 3200, kFieldBrown); }, false, false, 2048u }),
		bright(1.04f, { "prg10", {}, {}, {}, [](Builder &b) { field(b, kPrg10, 3300, kFieldBrown); }, false, false, 2048u }),
		bright(1.09f, { "prg11", {}, {}, {}, [](Builder &b) { field(b, kPrg11, 3400, kFieldBrown); }, false, false, 2048u }),
		bright(1.20f, { "prg12", {}, {}, {}, [](Builder &b) { field(b, kPrg12, 3500, kFieldBrown); }, false, false, 2048u }),
		bright(1.11f, { "prg13", {}, {}, {}, [](Builder &b) { field(b, kPrg13, 3600, kFieldBrown); }, false, false, 2048u }),
		bright(1.19f, { "prg15", {}, {}, {}, [](Builder &b) { field(b, kPrg15, 3700, kFieldBrown); }, false, false, 2048u }),
		bright(1.07f, { "prg18", {}, {}, {}, [](Builder &b) { field(b, kPrg18, 3800, kFieldBrown); }, false, false, 1024u }),
		bright(1.27f, { "prg19", {}, {}, {}, [](Builder &b) { field(b, kPrg19, 3900, kFieldBrown); }, false, false, 512u }),
		bright(1.24f, { "pmrocks01", {}, {}, {}, [](Builder &b) { field(b, kGrey1, 4000, kGreyRock); }, false, false, 512u }),
		bright(1.90f, { "pmrocks03b", {}, {}, {}, [](Builder &b) { field(b, kBrown3, 4100, kSandRock); }, false, false, 512u }),
		bright(1.13f, { "pmrocks04", {}, {}, {}, [](Builder &b) { field(b, kGrey4, 4200, kGreyRock); }, false, false, 512u }),
		bright(1.16f, { "pmrocks08", {}, {}, {}, [](Builder &b) { field(b, kWhite8, 4300, kPaleRock); }, true, false, 1024u }),
		bright(1.38f, { "pmrocks09", {}, {}, {}, [](Builder &b) { field(b, kWhite9, 4400, kPaleRock); }, true, false, 512u }),
		bright(1.31f, { "pmrocks10", {}, {}, {}, [](Builder &b) { field(b, kWhite10, 4500, kPaleRock); }, true, false, 512u }),
		bright(1.07f, { "pmlsclusters", {}, {}, {}, [](Builder &b) { field(b, kSnowLarge, 4600, kSnowyRock); }, true, false, 512u }),
		bright(1.0f, { "pmmscluster", {}, {}, {}, [](Builder &b) { field(b, kSnowMedium, 4700, kSnowyRock); }, true, false, 512u }),
		bright(1.0f, { "pmsscluster", {}, {}, {}, [](Builder &b) { field(b, kSnowSmall, 4800, kSnowyRock); }, true, false, 512u }),
		bright(1.08f, { "pmgrruin1", {}, {}, {}, ruinCorner, false, false, 1024u }),
		bright(1.05f, { "pmgrruin2", {}, {}, {}, ruinFrieze, false, false, 1024u }),
		bright(1.11f, { "pmgrruin3", {}, {}, {}, ruinHall, false, false, 2048u }),
		bright(1.22f, { "pmgrruin4", {}, {}, {}, ruinSteps, false, false, 1024u }),
		bright(1.05f, { "pagrkamp", {}, {}, {}, amphitheatre, false, false, 2048u }),
		bright(1.32f, { "cmgrpyra", {}, {}, {}, pyramidLarge, false, false, 4096u }),
		bright(1.47f, { "cmsmpyra", {}, {}, {}, pyramidSmall, false, false, 4096u }),
		bright(1.04f, { "cmgspyra", {}, {}, {}, sphinx, false, false, 4096u }),
		bright(0.93f, { "pmclifacde", {}, {}, {}, rockTempleLarge, false, false, 2048u }),
		bright(0.93f, { "pmclifacdes", {}, {}, {}, rockTempleSmall, false, false, 1024u }),
		bright(1.11f, { "ctmound01", {}, {}, {}, moundOfDirt, false, false, 512u }),
		bright(1.08f, { "ctmound02", {}, {}, {}, moundOfRubble, false, false, 512u }),
		bright(1.12f, { "pmgravel", {}, {}, {}, gravelHeap, false, false, 512u }),
		bright(1.12f, { "pmcemblk1", {}, {}, {}, postsOneWhole, false, false, 512u }),
		bright(0.89f, { "pmcemblk1_d", {}, {}, {}, postsOneBroken, false, false, 512u }),
		bright(1.05f, { "pmcemblk2", {}, {}, {}, postsTwoWhole, false, false, 512u }),
		bright(0.78f, { "pmcemblk2_d", {}, {}, {}, postsTwoBroken, false, false, 512u }),
		bright(0.90f, { "pmrubble1", {}, {}, {}, burntRubbleOne, false, false, 1024u }),
		bright(0.93f, { "pmrubble2", {}, {}, {}, burntRubbleTwo, false, false, 1024u }),
		bright(1.23f, { "pasoldr", {}, {}, {}, claySoldierWhole, false, false, 512u }),
		bright(1.16f, { "pasoldr_d", {}, {}, {}, claySoldierBroken, false, false, 512u }),
		bright(1.19f, { "patrcsldr02", {}, {}, {}, clayRiderWhole, false, false, 1024u }),
		bright(1.16f, { "patrcsldr02_d", {}, {}, {}, clayRiderBroken, false, false, 1024u }),
		bright(1.18f, { "pmstatuea", {}, {}, {}, angelWhole, false, false, 1024u }),
		bright(0.82f, { "pmstatuea_d", {}, {}, {}, angelBroken, false, false, 1024u }),
		bright(1.44f, { "pmstatueg", {}, {}, {}, gargoyleWhole, false, false, 512u }),
		bright(0.94f, { "pmstatueg_d", {}, {}, {}, gargoyleBroken, false, false, 512u }),
		bright(1.30f, { "pmstatuel", {}, {}, {}, coatManWhole, false, false, 1024u }),
		bright(0.66f, { "pmstatuel_d", {}, {}, {}, coatManBroken, false, false, 1024u }),
		bright(1.18f, { "pmstatuer", {}, {}, {}, legionary, false, false, 1024u }),
		bright(1.03f, { "cmbaghdadv", {}, {}, {}, sabreRight, false, true, 2048u }),
		bright(0.99f, { "cmbaghdadv2", {}, {}, {}, sabreLeft, false, true, 2048u }),
		bright(0.73f, { "pmglastasm", {}, { "pmglastasm_d" }, {}, signStone, false, false, 1024u }),
		bright(0.58f, { "pmglastasm_d1", {}, {}, {}, signStoneFallen, false, false, 1024u }),
		bright(1.13f, { "pmglavictory", {}, {}, {}, rifleColumn, false, false, 1024u }),
		bright(0.73f, { "pmglavictory_r", {}, {}, {}, rifleColumnFallen, false, false, 1024u }),
		bright(1.15f, { "pmglastalganim2", {}, {}, {}, signStoneRoped, false, false, 2048u }),
	};
	return s_designs;
}

}
}
}
