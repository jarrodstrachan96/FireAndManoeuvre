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

// FILE: FamModelKitSoldiers.h //////////////////////////////////////////////////////
// Fire & Manoeuvre: what soldiers of every side are put together from; see FamModel.h.
// A figure round the joints of a skeleton at rest, clothes, gear and what they carry.
// GeneralsX @feature Jarrod Strachan 25/12/2026 Bodies are modelled as one would in clay: bones, muscles and folds that
// run into each other, and a skin laid over them; clothes and gear lie on that.
/////////////////////////////////////////////////////////////////////////////////
#pragma once

#include "FamModelBuilder.h"

#include <string>

namespace GeneralsX
{
namespace Graphics
{
namespace FamModel
{
inline Tint cloth(float r, float g, float b)
{
	const float gray = (r + g + b) / 3.0f, k = 0.18f; // washed often
	r += (gray - r) * k; g += (gray - g) * k; b += (gray - b) * k;
	return { r, g, b, 0.92f, 0.0f, Worn, r * 0.74f, g * 0.74f, b * 0.74f, 0.16f };
}
inline Tint printed(Tint one, float r, float g, float b, float size = 0.11f) { one.r2 = r; one.g2 = g; one.b2 = b; one.blotch = size; return one; }
inline Tint leather(float r, float g, float b) { return { r, g, b, 0.62f, 0.0f, Hide }; }
// Skin; the colour of the hair and brows, and how heavy a beard is, 0 to 1.
inline Tint flesh(float r, float g, float b, float hr = 0.06f, float hg = 0.045f, float hb = 0.035f, float beard = 0.0f) { return { r, g, b, 0.58f, 0.0f, Flesh, hr, hg, hb, beard }; }
const Tint kFace = { 0.60f, 0.415f, 0.305f, 0.58f, 0.0f, Flesh, 0.09f, 0.06f, 0.04f, 0.22f }, kTeamCloth = { 0.93f, 0.93f, 0.93f, 0.85f, 0.0f, TeamPaint };
const Tint kArms = { 0.135f, 0.135f, 0.145f, 0.42f, 0.55f }, kStock = { 0.10f, 0.105f, 0.10f, 0.7f, 0.0f }, kSole = { 0.07f, 0.06f, 0.055f, 0.85f };

// Where the joints of one of the game's skeletons are (those of the left side), and what they
// are called: the name of the figure and the bone, as far as fifteen letters reach.
struct Frame
{
	const char *who;
	float pelvis;
	V3 neck, head, shoulder, elbow, hand, hip, knee, foot;
};
// Nobody is built like the next: how thick the arms and legs are, how the trunk goes in and out.
struct Build { float arms = 1.0f, legs = 1.0f, waist = 1.0f, hips = 1.0f, chest = 1.0f, bust = 0.0f; bool woman = false; };
enum Feet : uint8_t { Boots, Shoes, Sandals };
struct Dress
{
	Tint shirt, sleeve, trousers, boots, glove;
	float boot = 2.9f;      // how high the boots reach
	float stout = 1.0f;
	bool rolled = false;    // bare below the elbow
	bool bare = false;      // and above it
	bool barefoot = false;  // trousers rolled up to boot, nothing below
	Tint skin = kFace;
	float reach = 2.0f;     // how far down they reach: 0 the shoulder, 1 the elbow, 2 the wrist
	Feet feet = Boots;      // but for boots, the trousers end at boot above the ground
	float flare = 0.0f;     // how much wider they are there
	Build build = {};
};

inline std::string bone(const Frame &f, const char *name, const char *or1 = nullptr, const char *or2 = nullptr)
{
	std::string all;
	for (const char *n : { name, or1, or2 })
		if (n != nullptr)
			all += (all.empty() ? "" : "|") + (*n ? (std::string(f.who) + " " + n).substr(0, 15) : std::string(f.who));
	return all;
}
// Begins a part. Arms, the rest of him and what he carries move about: none shades another.
inline void part(Builder &b, const char *name, const std::string &bones, const char *follows = nullptr)
{
	b.on(name, bones, follows);
	b.variant = 2;
	if (std::string_view(name).substr(0, 3) == "ARM")
		b.variant = 1;
	for (const char *n : { "GUN", "PACK", "CASE" })
		if (std::string_view(name).substr(0, std::string_view(n).size()) == n)
			b.variant = 3;
	// A bent elbow or wrist would show the shade of the sleeve or the glove on the arm.
	if (std::string_view(name).substr(0, 4) == "FORE")
		b.variant = 4;
	if (std::string_view(name).substr(0, 4) == "HAND")
		b.variant = 5;
	if (std::string_view(name).substr(0, 3) == "PAD")
		b.variant = 6;
}
// Begins two parts, one for each side; what is drawn on the left is on the right too.
inline void both(Builder &b, const Frame &f, const char *const name[2], const char *left, const char *right, const char *left2 = nullptr, const char *right2 = nullptr)
{
	part(b, name[1], bone(f, right, right2));
	const int other = b.part;
	part(b, name[0], bone(f, left, left2));
	b.stamps = { { b.part }, { other, { 0.0f, 0.0f, 0.0f }, true } };
}
inline void bend(Builder &b, const Frame &f, V3 at, V3 way, const char *left, const char *right, const char *left2 = nullptr, const char *right2 = nullptr)
{
	Part &l = b.parts[static_cast<size_t>(b.stamps[0].part)], &r = b.parts[static_cast<size_t>(b.stamps[1].part)];
	l.second = bone(f, left, left2);
	r.second = bone(f, right, right2);
	const V3 mirrored = { way.x, -way.y, way.z };
	for (int k = 0; k < 2; ++k)
	{
		Part &p = k ? r : l;
		const V3 w = k ? mirrored : way;
		p.split[0] = w.x; p.split[1] = w.y; p.split[2] = w.z; p.split[3] = dot(at, way);
	}
}
// What one of them is made of: balls and tapering limbs that run into each other.
struct Clay
{
	struct Bit
	{
		V3 a, way;
		float ra, rb;          // how thick at its two ends
		V3 broad;              // this way it is so many times as thick
		float times;
		float soft;            // over what length it runs into the rest
		bool hollow;           // taken away instead
	};
	std::vector<Bit> bits;
	float rough = 0.0f;        // how deep the folds of cloth are
	uint32_t seed = 0u;

	void add(V3 a, V3 b, float ra, float rb, float soft = 0.3f, V3 broad = { 0.0f, 1.0f, 0.0f }, float times = 1.0f, bool hollow = false) { bits.push_back({ a, b - a, ra, rb, unit(broad), times, soft, hollow }); }
	void ball(V3 a, float r, float soft = 0.3f, V3 broad = { 0.0f, 1.0f, 0.0f }, float times = 1.0f) { add(a, a, r, r, soft, broad, times); }
	void also(const Clay &o) { bits.insert(bits.end(), o.bits.begin(), o.bits.end()); }

	static float lump(V3 p)
	{
		return std::sin(p.x * 2.9f + 1.7f * std::sin(p.z * 1.9f + p.y)) * std::sin(p.y * 3.1f + 1.3f * std::sin(p.x * 2.3f + p.z * 1.4f)) * std::cos(p.z * 3.6f + 1.9f * std::sin(p.y * 1.7f + p.x));
	}
	float operator()(V3 p) const
	{
		float d = 1e9f;
		for (const Bit &c : bits)
		{
			const V3 o = p - c.a;
			const float l = dot(c.way, c.way), t = l > 1e-8f ? std::clamp(dot(o, c.way) / l, 0.0f, 1.0f) : 0.0f;
			V3 q = o - c.way * t;
			const float far = std::sqrt(dot(q, q));
			if (c.times != 1.0f)
				q = q + c.broad * (dot(q, c.broad) * (1.0f / c.times - 1.0f));
			const float r = c.ra + (c.rb - c.ra) * t, near = std::sqrt(dot(q, q)), here = near > 1e-5f ? far * (1.0f - r / near) : -r;
			const float with = c.hollow ? -here : here, k = std::max(c.soft, 1e-4f), h = std::max(k - std::fabs(d - with), 0.0f) / k;
			d = c.hollow ? std::max(d, with) + h * h * k * 0.25f : std::min(d, with) - h * h * k * 0.25f;
		}
		return rough > 0.0f ? d - rough * lump(p + V3{ static_cast<float>(seed), 0.0f, static_cast<float>(seed) * 0.7f }) : d;
	}
	V3 normal(V3 p) const
	{
		const float e = 0.035f;
		return unit({ (*this)(p + V3{ e, 0.0f, 0.0f }) - (*this)(p - V3{ e, 0.0f, 0.0f }), (*this)(p + V3{ 0.0f, e, 0.0f }) - (*this)(p - V3{ 0.0f, e, 0.0f }), (*this)(p + V3{ 0.0f, 0.0f, e }) - (*this)(p - V3{ 0.0f, 0.0f, e }) });
	}
	// From a point inside, how far it is to the outside.
	float out(V3 from, V3 way) const
	{
		float t = 0.0f;
		for (int i = 0; i < 60 && t < 4.0f; ++i)
		{
			const float d = (*this)(from + way * t);
			if (d > -0.004f)
				break;
			t += std::max(-d * 0.9f, 0.006f);
		}
		return t;
	}
	// The same, coming from outside: over all there is that way.
	float outer(V3 from, V3 way, float far_ = 2.6f) const
	{
		float t = far_;
		for (int i = 0; i < 60 && t > 0.0f; ++i)
		{
			const float d = (*this)(from + way * t);
			if (d < 0.004f)
				break;
			t -= std::max(d * 0.9f, 0.006f);
		}
		return std::max(t, 0.0f);
	}
};
// The clay of a whole figure. all: what tells how its surface faces, so that no seam shows between its parts.
struct Sculpt
{
	Clay trunk, arm, leg, foot, head, all;
	float stout = 1.0f;
	const Frame *frame = nullptr;
	Clay const &of(std::string_view part) const
	{
		for (const char *n : { "ARM", "FORE", "HAND", "SLEEVE" })
			if (part.substr(0, std::string_view(n).size()) == n)
				return arm;
		for (const char *n : { "THIGH", "SHIN", "BOOT", "LEG" })
			if (part.substr(0, std::string_view(n).size()) == n)
				return leg;
		return trunk;
	}
};

// Where a ring of the skin lies: round a point, across a way. towards: the side its corners begin at, and crowd to by so much.
struct Cut { V3 at, along; float more = 0.0f; };
inline V3 across(V3 v, V3 along) { return unit(v - along * dot(v, along)); }
// The skin of the clay from cut to cut. more: how far it lies off it.
inline void lay(Builder &b, const Clay &clay, const Clay &all, const std::vector<Cut> &cuts, V3 towards, int n, float crowd = 0.0f, bool capFirst = false, bool capLast = false)
{
	std::vector<Ring> rings;
	std::vector<std::vector<V3>> normals;
	for (const Cut &c : cuts)
	{
		const V3 along = unit(c.along), out = across(towards, along), side = cross(along, out);
		Ring r;
		std::vector<V3> faces;
		for (int i = 0; i < n; ++i)
		{
			const float t = 6.2831853f * (static_cast<float>(i) + 0.5f) / static_cast<float>(n), a = t - crowd * std::sin(t);
			const V3 way = out * std::cos(a) + side * std::sin(a), p = c.at + way * clay.out(c.at, way);
			r.push_back(p + way * c.more);
			faces.push_back(all.normal(p));
		}
		rings.push_back(std::move(r));
		normals.push_back(std::move(faces));
	}
	b.drape(std::move(rings), std::move(normals), capFirst, capLast);
}
inline std::vector<Cut> cuts(V3 from, V3 to, const std::vector<float> &at, V3 along = { 0.0f, 0.0f, 0.0f })
{
	std::vector<Cut> all;
	const V3 way = to - from;
	for (float t : at)
		all.push_back({ from + way * t, dot(along, along) > 0.0f ? along : way });
	return all;
}
inline std::vector<float> steps(float from, float to, int n)
{
	std::vector<float> all;
	for (int i = 0; i <= n; ++i)
		all.push_back(from + (to - from) * static_cast<float>(i) / static_cast<float>(n));
	return all;
}

// A ring round c, across the way along: a towards out, w to the side.
inline Ring hoop(V3 c, V3 along, V3 out, float a, float w, int n = 8, float power = 2.2f)
{
	n = n <= 12 ? n + 4 : n;
	along = unit(along);
	const V3 side = unit(cross(along, out));
	out = cross(side, along);
	Ring r;
	for (int i = 0; i < n; ++i)
	{
		const float t = 6.2831853f * (static_cast<float>(i) + 0.5f) / static_cast<float>(n), x = std::cos(t), y = std::sin(t);
		r.push_back(c + out * (std::copysign(std::pow(std::fabs(x), 2.0f / power), x) * a) + side * (std::copysign(std::pow(std::fabs(y), 2.0f / power), y) * w));
	}
	return r;
}
struct Hoop { float at, out, side; float shift = 0.0f; };
// How thick the figures are that all the hoops were measured for: what lies on one stands off it as far as it says.
inline float ofOld(std::string_view what, const Frame &f, float at, bool side)
{
	struct Row { float at, out, side; };
	auto in = [&](std::initializer_list<Row> rows) {
		const Row *was = nullptr;
		for (const Row &r : rows)
		{
			if (at <= r.at)
			{
				if (was == nullptr)
					return side ? r.side : r.out;
				const float t = (at - was->at) / (r.at - was->at);
				return side ? was->side + (r.side - was->side) * t : was->out + (r.out - was->out) * t;
			}
			was = &r;
		}
		return side ? was->side : was->out;
	};
	const float P = f.pelvis, N = f.neck.z;
	if (what == "arm") // along it, 1 at the elbow, 2 at the hand
		return in({ { -0.2f, 0.60f, 0.60f }, { 0.0f, 0.76f, 0.74f }, { 0.22f, 0.76f, 0.73f }, { 0.45f, 0.70f, 0.66f }, { 0.86f, 0.55f, 0.55f }, { 1.04f, 0.56f, 0.55f }, { 1.6f, 0.45f, 0.47f }, { 2.0f, 0.33f, 0.36f } });
	if (what == "leg") // 1 at the knee, 2 at the ankle
		return in({ { 0.0f, 0.82f, 0.66f }, { 0.08f, 0.88f, 0.70f }, { 0.45f, 0.80f, 0.66f }, { 0.90f, 0.62f, 0.56f }, { 1.05f, 0.64f, 0.56f }, { 1.4f, 0.66f, 0.58f }, { 1.8f, 0.62f, 0.55f }, { 2.0f, 0.48f, 0.42f } });
	return in({ { P - 1.05f, 0.62f, 0.62f }, { P - 0.65f, 0.86f, 1.12f }, { P, 0.92f, 1.30f }, { P + 0.7f, 0.86f, 1.18f }, { P + 0.95f, 0.88f, 1.14f }, { N - 1.95f, 0.98f, 1.30f }, { N - 1.15f, 1.06f, 1.52f }, { N - 0.55f, 0.96f, 1.56f }, { N - 0.12f, 0.70f, 1.10f }, { N + 0.12f, 0.50f, 0.55f } });
}
// Rings from one point to another: at 0 the first, at 1 the second; shift: moved outwards. Round an arm or a leg they
// lie on it, as far off as they are wider than it was.
inline void limb(Builder &b, V3 from, V3 to, V3 out, const std::vector<Hoop> &hoops, int n = 8, bool first = true, bool last = true)
{
	std::vector<Ring> rings;
	const std::string_view name = b.parts[static_cast<size_t>(b.part)].name;
	const bool arm = name.substr(0, 3) == "ARM" || name.substr(0, 4) == "FORE" || name.substr(0, 4) == "HAND", leg = name.substr(0, 5) == "THIGH" || name.substr(0, 4) == "SHIN" || name.substr(0, 4) == "BOOT";
	for (const Hoop &h : hoops)
	{
		const V3 c = from + (to - from) * h.at + unit(out) * h.shift;
		Ring r = hoop(c, to - from, out, h.out, h.side, n);
		if (b.flesh && (arm || leg) && c.y > b.flesh->frame->neck.y)
		{
			const Frame &f = *b.flesh->frame;
			const V3 a = arm ? f.shoulder : f.hip, m = arm ? f.elbow : f.knee, e = arm ? f.hand : f.foot;
			auto on = [&](V3 p, V3 q) { return dot(c - p, q - p) / dot(q - p, q - p); };
			const float t = on(a, m) < 1.0f ? on(a, m) : 1.0f + std::max(on(m, e), 0.0f);
			const V3 axis = t < 1.0f ? a + (m - a) * t : m + (e - m) * (t - 1.0f), off = c - axis;
			if (t > -0.1f && t < 2.1f && dot(off, off) < 0.09f)
				for (V3 &p : r)
				{
					const V3 o = p - axis, way = unit(o);
					const float x = std::fabs(dot(way, unit(out))), A = ofOld(arm ? "arm" : "leg", f, t, false), W = ofOld(arm ? "arm" : "leg", f, t, true);
					const float was = 1.0f / std::sqrt(x * x / (A * A) + (1.0f - x * x) / (W * W)), is = std::sqrt(dot(o, o));
					p = axis + way * ((arm ? b.flesh->arm : b.flesh->leg).out(axis, way) + (is > was ? 0.035f + (is - was) * 0.5f : std::max(is - was, -0.2f)));
				}
		}
		rings.push_back(std::move(r));
	}
	b.skin(rings, first, last, 1.25f);
}
const Sculpt &fleshOf(Builder &b, const Frame &f, const Dress *d = nullptr);
inline V3 spine(const Frame &f, float z) { return { f.hip.x + (f.neck.x - f.hip.x) * (z - f.pelvis) / (f.neck.z - f.pelvis), f.neck.y, z }; }
// Round the trunk: heights, how deep, how wide. It lies on him, as far off as it is wider than he was.
inline void trunk(Builder &b, const Frame &f, const std::vector<Hoop> &hoops, float stout, bool first = true, bool last = true, int n = 12)
{
	const Sculpt &flesh = fleshOf(b, f);
	std::vector<Ring> rings;
	n += 8;
	for (const Hoop &h : hoops)
	{
		const V3 c = spine(f, h.at) + kFore * h.shift;
		const float skirt = std::clamp((f.pelvis - 0.55f - h.at) / 0.5f, 0.0f, 1.0f); // below the hips it hangs free
		Ring free = hoop(c, kUp, kFore, h.out * stout, h.side * stout, n, 2.5f), r;
		for (V3 p : free)
		{
			const V3 o = p - c, way = unit(o);
			const float x = way.x, y = way.y, a = ofOld("", f, h.at, false), w = ofOld("", f, h.at, true);
			const float was = std::pow(std::pow(std::fabs(x) / a, 2.5f) + std::pow(std::fabs(y) / w, 2.5f), -0.4f) * flesh.stout, is = std::sqrt(dot(o, o));
			const float on = flesh.trunk.out(c, way) + std::max(is - was, -0.25f) * 0.75f + 0.02f;
			// Below them cloth falls in folds, wider the lower.
			const float a7 = std::atan2(y, x) * 7.0f, folds = 0.90f + 0.055f * skirt * std::sin(a7 + 1.3f * std::sin(a7 * 0.43f));
			r.push_back(c + way * (on + (is * folds - on) * skirt));
		}
		rings.push_back(std::move(r));
	}
	b.skin(rings, first, last, 1.25f);
}

inline void patch(Builder &b, const Clay &clay, V3 low, V3 high, V3 ahead, float a0, float a1, float off, float thick, int rows, int n, float corner);
// The clay of one of them.
inline const Sculpt &fleshOf(Builder &b, const Frame &f, const Dress *dress)
{
	if (b.flesh && dress == nullptr)
		return *b.flesh;
	const Dress plain = {};
	const Dress &d = dress ? *dress : plain;
	auto made = std::make_shared<Sculpt>();
	Sculpt &m = *made;
	const float P = f.pelvis, N = f.neck.z, s = d.stout;
	m.stout = s;
	m.frame = &f;
	const V3 S = f.shoulder, E = f.elbow, W = f.hand, H = f.hip, K = f.knee + V3{ 0.0f, 0.06f, 0.0f }, A = f.foot + V3{ 0.0f, 0.06f, 0.0f };
	auto at = [&](float z, float x, float y) { return spine(f, z) + V3{ x, y, 0.0f }; };
	const float cloth_ = 0.05f;
	const Build &shape = d.build;

	Clay &t = m.trunk;
	t.add(at(P - 0.02f, 0.0f, -0.50f * s), at(P - 0.02f, 0.0f, 0.50f * s), 0.76f * s, 0.76f * s, 0.4f);              // hips
	for (float y : { -1.0f, 1.0f })
		t.ball(at(P - 0.32f, -0.26f, y * 0.42f * s), 0.56f * s, 0.35f);                                                  // behind
	t.add(at(P + 1.25f, 0.02f, -0.40f * s), at(P + 1.25f, 0.02f, 0.40f * s), 0.73f * s, 0.73f * s, 0.6f);            // waist
	t.add(at(N - 2.05f, 0.03f, -0.50f * s), at(N - 2.05f, 0.03f, 0.50f * s), 0.80f * s, 0.80f * s, 0.6f);            // ribs
	t.add(at(N - 1.15f, 0.0f, -0.70f * s), at(N - 1.15f, 0.0f, 0.70f * s), 0.78f * s, 0.78f * s, 0.5f);              // chest
	for (float y : { -1.0f, 1.0f })
	{
		t.ball(at(N - 1.30f, 0.40f, y * 0.45f * s), 0.50f * s, 0.35f);
		t.ball(at(N - 0.95f, -0.36f, y * 0.58f * s), 0.50f * s, 0.35f);                                                // shoulder blades
		t.add({ f.neck.x - 0.10f, f.neck.y + y * 0.18f, N + 0.12f }, { S.x, f.neck.y + y * 1.25f, S.z + 0.04f }, 0.38f, 0.42f, 0.45f); // from the neck to the shoulder
		t.add({ S.x, f.neck.y + y * 1.20f, S.z - 0.06f }, { S.x, f.neck.y + y * (S.y - f.neck.y - 0.08f), S.z - 0.06f }, 0.50f, 0.42f, 0.45f);
	}
	t.add({ f.neck.x - 0.05f, f.neck.y, N - 0.35f }, { (f.neck.x + f.head.x) * 0.5f + 0.02f, f.neck.y, f.head.z + 0.3f }, 0.46f, 0.43f, 0.32f);
	for (Clay::Bit &bit : t.bits) // (the neck comes after these)
	{
		if (&bit == &t.bits.back())
		{
			bit.ra *= shape.woman ? 0.86f : 1.0f;
			bit.rb *= shape.woman ? 0.84f : 1.0f;
			break;
		}
		const float z = bit.a.z + bit.way.z * 0.5f, k = z < P + 0.3f ? shape.hips : z < P + 1.6f ? shape.waist : z < N - 0.6f ? shape.chest : shape.woman ? 0.92f : 1.0f;
		bit.a.y = f.neck.y + (bit.a.y - f.neck.y) * k;
		bit.way.y *= k;
		bit.ra *= k;
		bit.rb *= k;
	}
	if (shape.bust > 0.0f)
	{
		const Clay::Bit neck = t.bits.back();
		t.bits.pop_back();
		for (float y : { -1.0f, 1.0f })
			t.ball(at(N - 1.62f, 0.44f, y * 0.40f), 0.36f + shape.bust * 0.35f, 0.22f);
		t.bits.push_back(neck);
	}
	t.rough = 0.035f;

	Clay &r = m.arm;
	const V3 upper = E - S, fore = W - E;
	const float u = d.bare ? 0.0f : cloth_;
	r.add(S + kLeft * 0.02f, S + upper * 0.55f, 0.53f + u, 0.46f + u, 0.3f);
	r.ball(S + upper * 0.12f + kUp * 0.08f, 0.50f + u, 0.35f);                                                            // the shoulder's own muscle
	r.add(S + upper * 0.50f, E, 0.45f + u, 0.37f + u, 0.35f);
	r.ball(S + upper * 0.52f + kFore * 0.12f, 0.38f + u, 0.4f);                                                           // biceps
	r.ball(E - kFore * 0.05f, 0.39f + u, 0.3f);
	const float l = d.bare || d.rolled || d.reach < 1.3f ? 0.0f : cloth_ * 1.2f;
	r.add(E, E + fore * 0.42f, 0.38f + l, 0.40f + l, 0.3f);
	r.add(E + fore * 0.42f, W, 0.40f + l, 0.255f + l * 1.5f, 0.3f, kFore, 1.12f);
	for (Clay::Bit &bit : r.bits)
		bit.ra *= shape.arms, bit.rb *= shape.arms;
	r.rough = 0.035f;
	r.seed = 3u;

	Clay &g = m.leg;
	g.add(H + V3{ 0.0f, 0.06f, 0.25f }, H + (K - H) * 0.55f + V3{ 0.05f, 0.02f, 0.0f }, 0.75f * s, 0.61f * s, 0.3f, kFore, 1.06f);
	g.add(H + (K - H) * 0.55f, K, 0.60f * s, 0.49f, 0.3f);
	g.ball(K + V3{ 0.08f, 0.0f, 0.02f }, 0.47f, 0.3f);
	const bool bareLeg = d.barefoot || d.feet == Sandals || (d.feet == Shoes && d.boot > 1.1f);
	const float c = bareLeg ? 0.0f : 0.05f;
	g.add(K, K + (A - K) * 0.30f, 0.45f + c, 0.44f + c, 0.3f);
	g.ball(K + (A - K) * 0.30f + V3{ -0.13f, 0.02f, 0.0f }, 0.43f + c, 0.4f);                                            // the calf
	g.add(K + (A - K) * 0.30f, A + kUp * 0.1f, 0.43f + c, 0.28f + c, 0.4f);
	for (Clay::Bit &bit : g.bits)
		bit.ra *= shape.legs, bit.rb *= shape.legs;
	g.rough = 0.045f;
	g.seed = 5u;

	Clay &o = m.foot;
	const float shoe = d.barefoot || d.feet == Sandals ? 0.0f : d.feet == Shoes ? 0.03f : 0.07f;
	o.add(A + V3{ 0.0f, 0.0f, 0.9f }, A + V3{ -0.05f, 0.0f, 0.05f }, 0.33f + shoe, 0.33f + shoe, 0.2f);                  // ankle
	o.ball({ A.x - 0.26f, A.y, 0.34f }, 0.33f + shoe, 0.25f);                                                            // heel
	o.add(A + V3{ 0.0f, -0.02f, -0.02f }, { A.x + 1.05f, A.y, 0.33f }, 0.36f + shoe, 0.29f + shoe * 0.7f, 0.35f, kLeft, 1.15f);
	o.add({ A.x + 0.85f, A.y - 0.05f, 0.30f }, { A.x + 1.42f, A.y - 0.02f, 0.29f }, 0.29f + shoe, 0.25f + shoe, 0.25f, kLeft, 1.42f); // toes

	Clay &h = m.head;
	const V3 c0 = { f.head.x + 0.12f, f.neck.y, f.head.z };
	auto up = [&](float x, float y, float z) { return c0 + V3{ x, y, z }; };
	h.add(up(-0.15f, 0.0f, 1.00f), up(0.06f, 0.0f, 1.02f), 0.64f, 0.61f, 0.1f, kLeft, 0.96f);                                // the skull
	h.add(up(0.26f, 0.0f, 0.86f), up(0.33f, 0.0f, 0.10f), 0.42f, 0.27f, 0.35f, kLeft, 1.14f);                                // the face
	h.add(up(0.50f, 0.0f, 0.24f), up(0.53f, 0.0f, -0.04f), 0.17f, 0.15f, 0.2f, kLeft, 1.25f);                                // mouth and chin
	for (float y : { -1.0f, 1.0f })
	{
		h.add(up(0.0f, y * 0.40f, 0.30f), up(0.42f, y * 0.16f, -0.02f), shape.woman ? 0.11f : 0.15f, shape.woman ? 0.11f : 0.14f, 0.3f);                                 // jaw
		h.ball(up(0.40f, y * 0.30f, 0.50f), 0.17f, 0.22f);                                                                   // cheekbone
		h.add(up(0.60f, y * 0.06f, 0.90f), up(0.50f, y * 0.36f, 0.88f), shape.woman ? 0.06f : 0.085f, shape.woman ? 0.06f : 0.085f, 0.13f);                              // brow
	}
	for (float y : { -1.0f, 1.0f })
	{
		h.add(up(0.80f, y * 0.25f, 0.735f), up(0.80f, y * 0.25f, 0.735f), 0.15f, 0.15f, 0.12f, kLeft, 1.2f, true);          // the sockets
		h.ball(up(0.545f, y * 0.245f, 0.735f), 0.115f, 0.03f);
		h.ball(up(0.735f, y * 0.075f, 0.46f), 0.062f, 0.07f);                                                                // wings of the nose
	}
	h.add(up(0.66f, 0.0f, 0.86f), up(0.82f, 0.0f, 0.475f), 0.062f, 0.088f, 0.09f);                                          // the nose
	h.add(up(0.675f, -0.12f, 0.235f), up(0.675f, 0.12f, 0.235f), 0.052f, 0.052f, 0.06f);                                    // lips
	h.add(up(0.665f, -0.09f, 0.155f), up(0.665f, 0.09f, 0.155f), 0.055f, 0.055f, 0.05f);
	h.add({ f.neck.x - 0.02f, f.neck.y, N - 0.3f }, up(-0.12f, 0.0f, 0.35f), 0.44f, 0.42f, 0.18f);                          // on its neck

	m.all = t;
	m.all.rough = 0.0f;
	Clay side = r;
	side.also(g);
	m.all.also(side);
	for (Clay::Bit bit : side.bits) // and those of the other side
	{
		bit.a.y = 2.0f * f.neck.y - bit.a.y;
		bit.way.y = -bit.way.y;
		m.all.bits.push_back(bit);
	}
	b.flesh = made;
	return *made;
}
// The way all faces, with the folds of one part.
inline Clay folded(const Sculpt &m, const Clay &part)
{
	Clay a = m.all;
	a.rough = part.rough;
	a.seed = part.seed;
	return a;
}
// On to another joint beyond a plane, softly.
inline void onto(Builder &b, const std::string &left, const std::string &right, V3 at, V3 way, float soft)
{
	for (size_t k = 0; k < b.stamps.size(); ++k)
	{
		const V3 w = k ? V3{ way.x, -way.y, way.z } : way;
		b.parts[static_cast<size_t>(b.stamps[k].part)].bends.push_back({ k ? right : left, { w.x, w.y, w.z, dot(at, way) }, soft });
	}
}
// Cloth that hangs from the hips, down to low, goes with the thighs, its middle less than its sides.
inline void hangs(Builder &b, const Frame &f, float low)
{
	Part &p = b.parts[static_cast<size_t>(b.part)];
	for (float side : { 1.0f, -1.0f })
		p.bends.push_back({ bone(f, side > 0.0f ? "L THIGH" : "R THIGH"), { 0.0f, 0.8f * side, -0.6f, 0.8f * side * f.neck.y - 0.6f * low + 0.55f }, 1.1f });
}
inline void armBends(Builder &b, const Frame &f)
{
	const V3 S = f.shoulder, E = f.elbow, W = f.hand;
	onto(b, bone(f, "L UPPERARM"), bone(f, "R UPPERARM"), S + unit(E - S) * 0.05f, unit(E - S), 1.0f);
	onto(b, bone(f, "L FOREARM"), bone(f, "R FOREARM"), E, unit(W - S), 0.75f);
	onto(b, bone(f, "L HAND"), bone(f, "R HAND"), W - unit(W - E) * 0.12f, unit(W - E), 0.35f);
}
inline void legBends(Builder &b, const Frame &f)
{
	onto(b, bone(f, "L THIGH"), bone(f, "R THIGH"), { 0.0f, 0.0f, f.pelvis - 0.35f }, { 0.0f, 0.0f, -1.0f }, 1.3f);
	onto(b, bone(f, "L CALF"), bone(f, "R CALF"), { 0.0f, 0.0f, f.knee.z }, { 0.0f, 0.0f, -1.0f }, 0.85f);
	onto(b, bone(f, "L FOOT"), bone(f, "R FOOT"), { 0.0f, 0.0f, f.foot.z + 0.40f }, { 0.0f, 0.0f, -1.0f }, 0.5f);
}

// The left hand, half closed as about something thick. big: gloves are.
inline void handOf(Builder &b, const Frame &f, float big)
{
	const V3 W = f.hand;
	Clay palm;
	palm.add(W - kLeft * 0.25f, W + V3{ 0.0f, 0.15f, 0.0f }, 0.23f, 0.23f, 0.2f, kFore, 1.25f);
	palm.add(W + V3{ 0.0f, 0.22f, -0.02f }, W + V3{ 0.02f, 0.66f, 0.0f }, 0.19f, 0.175f, 0.2f, kFore, 2.05f);
	palm.ball(W + V3{ 0.26f, 0.30f, -0.10f }, 0.17f, 0.15f); // the ball of the thumb
	for (Clay::Bit &p : palm.bits)
		p.ra *= big, p.rb *= big;
	lay(b, palm, palm, cuts(W, W + kLeft, { -0.22f, -0.02f, 0.18f, 0.40f, 0.62f, 0.80f }), kUp, 12, 0.0f, false, true);
	auto finger = [&](V3 at, V3 way, V3 down, float length, float r, float bend0, float bend1) {
		way = unit(way);
		down = across(down, way);
		std::vector<Ring> rings;
		float turn = bend0 * 0.0174533f;
		V3 p = at;
		auto to = [&](float a) { return way * std::cos(a) + down * std::sin(a); };
		rings.push_back(hoop(p - way * 0.10f, way, down, r * 1.05f, r * 1.05f, 13, 2.0f));
		const float part[3] = { 0.44f, 0.31f, 0.25f };
		for (int k = 0; k < 3; ++k)
		{
			const V3 now = to(turn);
			p = p + now * (length * part[k]);
			const float next = k < 2 ? turn + bend1 * 0.0174533f : turn;
			const float thin = r * (1.0f - 0.09f * static_cast<float>(k + 1));
			rings.push_back(hoop(p, to((turn + next) * 0.5f), across(down, to((turn + next) * 0.5f)), thin, thin, 13, 2.0f));
			turn = next;
		}
		rings.push_back(hoop(p + to(turn) * (r * 0.55f), to(turn), across(down, to(turn)), r * 0.42f, r * 0.42f, 13, 2.0f));
		for (Ring &ring : rings) // (six corners each are enough for one)
		{
			Ring few;
			for (size_t i = 0; i < ring.size(); i += 2u)
				few.push_back(ring[i]);
			ring = few;
		}
		b.skin(rings, false, true, 1.5f);
	};
	const float longs[4] = { 0.76f, 0.84f, 0.78f, 0.62f };
	for (int i = 0; i < 4; ++i)
		finger(W + V3{ (0.29f - 0.19f * static_cast<float>(i)) * big, 0.74f - 0.03f * std::fabs(static_cast<float>(i) - 1.0f), 0.0f }, { 0.02f * static_cast<float>(1 - i), 1.0f, 0.0f }, { 0.0f, 0.0f, -1.0f }, longs[i], 0.103f * big, 34.0f + 4.0f * static_cast<float>(i), 38.0f);
	finger(W + V3{ 0.32f * big, 0.30f, -0.10f }, { 0.62f, 0.72f, -0.32f }, { -0.55f, 0.35f, -0.75f }, 0.72f, 0.115f * big, 6.0f, 20.0f);
}

inline void body(Builder &b, const Frame &f, const Dress &d)
{
	b.metre = 0.13f;
	b.plates = 9.0f;
	const Sculpt &m = fleshOf(b, f, &d);
	const float P = f.pelvis, N = f.neck.z;
	const V3 S = f.shoulder, E = f.elbow, W = f.hand, H = f.hip, K = f.knee + V3{ 0.0f, 0.06f, 0.0f }, A = f.foot + V3{ 0.0f, 0.06f, 0.0f };
	auto levels = [&](const std::vector<float> &z) {
		std::vector<Cut> all;
		for (float q : z)
			all.push_back({ spine(f, q), kUp });
		return all;
	};
	const Clay hips = folded(m, m.trunk), legs = folded(m, m.leg), arms = folded(m, m.arm);
	part(b, "HIPS", bone(f, "PELVIS", ""));
	b.tint = d.trousers;
	lay(b, m.trunk, hips, levels(steps(P - 0.85f, P + 0.85f, 5)), kFore, 22, 0.0f, true, false);
	// The trunk bends at the waist.
	part(b, "TRUNK", bone(f, "PELVIS", ""));
	onto(b, bone(f, "SPINE1"), "", { 0.0f, 0.0f, P + 1.35f }, kUp, 1.5f);
	b.tint = d.shirt;
	{
		std::vector<Cut> all = levels(steps(P + 0.62f, N + 0.16f, 12));
		all[0].more = 0.04f; // hangs over the trousers
		all[1].more = 0.05f;
		all[2].more = 0.03f;
		lay(b, m.trunk, hips, all, kFore, 24, 0.0f, true, false);
	}
	part(b, "NECK", bone(f, "NECK", "SPINE1"));
	onto(b, bone(f, "HEAD"), "", { 0.0f, 0.0f, f.head.z + 0.05f }, kUp, 0.6f);
	b.tint = d.skin;
	{
		std::vector<Cut> all;
		for (float t : { 0.0f, 0.3f, 0.6f, 0.85f, 1.1f })
			all.push_back({ V3{ f.neck.x, f.neck.y, N - 0.15f } + (V3{ f.head.x + 0.08f, f.neck.y, f.head.z + 0.35f } - V3{ f.neck.x, f.neck.y, N - 0.15f }) * t, kUp });
		Clay neck;
		neck.bits.push_back(m.trunk.bits.back());
		lay(b, neck, neck, all, kFore, 16);
	}

	static const char *const arm[2] = { "ARML", "ARMR" }, *const fore[2] = { "FOREL", "FORER" }, *const hand[2] = { "HANDL", "HANDR" }, *const leg[2] = { "THIGHL", "THIGHR" }, *const shin[2] = { "BOOTL", "BOOTR" }, *const foot[2] = { "FOOTL", "FOOTR" };
	// The arms, from inside the shoulders to the wrists; where the sleeve ends.
	const V3 upper = E - S, lower = W - E;
	const float U = std::sqrt(dot(upper, upper));
	auto along = [&](float t) { return t <= 1.0f ? S + upper * t : E + lower * (t - 1.0f); };
	auto way = [&](float t) { return unit(unit(upper) * (1.0f - std::clamp((t - 0.8f) / 0.4f, 0.0f, 1.0f)) + unit(lower) * std::clamp((t - 0.8f) / 0.4f, 0.0f, 1.0f)); };
	auto sleeve = [&](const std::vector<float> &at) {
		std::vector<Cut> all;
		for (float t : at)
			all.push_back({ along(t), way(t) });
		return all;
	};
	const float in = -0.50f / U, cuff = d.bare ? 0.12f : d.rolled ? 0.90f : d.reach * 0.965f;
	const bool cut = d.rolled || cuff < 1.85f;
	both(b, f, arm, "SPINE1", "SPINE1");
	armBends(b, f);
	b.tint = d.bare ? d.skin : d.sleeve;
	if (d.bare)
		lay(b, m.arm, arms, sleeve(steps(in, 0.9f, 7)), kUp, 16);
	else
	{
		std::vector<float> at = steps(in, std::min(0.78f, cuff - 0.12f), 6);
		if (cut && cuff <= 1.0f)
			at.insert(at.end(), { cuff, cuff + 0.02f });
		else if (cut)
		{
			at.push_back(0.92f);
			for (float q : { 1.04f, 1.18f, 1.36f, 1.56f, 1.76f })
				if (q < cuff - 0.08f)
					at.push_back(q);
			at.insert(at.end(), { cuff - 0.06f, cuff, cuff + 0.02f });
		}
		else
			at.insert(at.end(), { 0.92f, 1.04f, 1.18f, 1.36f, 1.56f, 1.76f, cuff - 0.10f, cuff, cuff + 0.01f });
		std::vector<Cut> all = sleeve(at);
		if (cut)
		{
			all[at.size() - 3u].more = 0.03f;
			all[at.size() - 2u].more = 0.07f; // turned up
			all.back().more = -0.06f;
		}
		else
		{
			all[at.size() - 3u].more = 0.04f;
			all[at.size() - 2u].more = 0.05f;
			all.back().more = -0.08f;
		}
		lay(b, m.arm, arms, all, kUp, 16);
	}
	if (d.bare || cut)
	{
		both(b, f, fore, "SPINE1", "SPINE1");
		armBends(b, f);
		b.tint = d.skin;
		Clay bare = m.arm, seen = arms;
		bare.rough = seen.rough = 0.0f;
		lay(b, bare, seen, sleeve(steps(d.bare ? 0.9f : cuff - 0.05f, 2.02f, 8)), kUp, 16);
	}
	both(b, f, hand, "L HAND", "R HAND");
	b.tint = d.glove;
	const bool gloved = d.glove.kind != Flesh;
	handOf(b, f, gloved ? 1.10f : d.build.woman ? 0.88f : 1.0f);
	if (gloved)
	{
		Clay wrist;
		wrist.add(W - unit(lower) * 0.62f, W + unit(lower) * 0.05f, 0.40f, 0.31f, 0.1f, kFore, 1.1f);
		both(b, f, fore, "L FOREARM", "R FOREARM");
		onto(b, bone(f, "L HAND"), bone(f, "R HAND"), W - unit(lower) * 0.12f, unit(lower), 0.35f);
		b.tint = d.glove;
		std::vector<Cut> all = cuts(W, W + unit(lower), { -0.52f, -0.50f, -0.34f, -0.12f, 0.06f });
		all[0].more = -0.12f;
		lay(b, wrist, wrist, all, kUp, 14);
	}

	// The legs, down to the boots, where the trousers bag.
	both(b, f, leg, "PELVIS", "PELVIS", "", "");
	legBends(b, f);
	b.tint = d.trousers;
	auto down = [&](float z) {
		const float t = (H.z - z) / (H.z - K.z), q = (K.z - z) / (K.z - A.z);
		return z > K.z ? H + (K - H) * t + kLeft * (0.05f * (1.0f - t)) : K + (A - K) * q;
	};
	auto shaft = [&](const std::vector<float> &z) {
		std::vector<Cut> all;
		for (float q : z)
			all.push_back({ down(q), { 0.0f, 0.0f, -1.0f } });
		return all;
	};
	const float top = d.boot;
	{
		std::vector<float> z = steps(P - 0.12f, K.z + 0.45f, 7);
		for (float at : { K.z + 0.18f, K.z - 0.08f, K.z - 0.36f, (K.z - 0.36f + top + 0.42f) * 0.5f, top + 0.42f })
			if (at < z.back() - 0.05f && at > top + 0.30f) // (a high boot leaves no room for them all)
				z.push_back(at);
		z.insert(z.end(), { top + 0.18f, top - 0.02f, top - 0.14f });
		std::vector<Cut> all = shaft(z);
		const size_t n = all.size();
		all[0].more = -0.18f; // inside the seat
		all[1].more = -0.03f;
		all[n - 4u].more = 0.05f;
		const bool loose = d.barefoot || d.feet != Boots;
		all[n - 3u].more = loose ? 0.09f : 0.13f;
		all[n - 2u].more = loose ? 0.10f : 0.08f;
		for (size_t i = 0; i + 1u < n && d.feet != Boots; ++i)
			all[i].more += d.flare * std::clamp((K.z + 0.6f - all[i].at.z) / std::max(K.z + 0.6f - top, 0.1f), 0.0f, 1.0f);
		all[n - 1u].more = -0.04f;
		lay(b, m.leg, legs, all, kFore, 16);
	}
	both(b, f, shin, "L CALF", "R CALF");
	onto(b, bone(f, "L FOOT"), bone(f, "R FOOT"), { 0.0f, 0.0f, f.foot.z + 0.40f }, { 0.0f, 0.0f, -1.0f }, 0.5f);
	const bool toes = d.barefoot || d.feet == Sandals, stockings = toes || (d.feet == Shoes && d.boot > 1.1f);
	b.tint = stockings ? d.skin : d.boots;
	Clay shoe = m.leg;
	shoe.also(m.foot);
	shoe.rough = toes ? 0.0f : 0.014f;
	{
		Clay up = m.leg;
		up.rough = shoe.rough;
		up.add(A + kUp * 0.9f, A - kUp * 0.1f, stockings ? 0.31f : 0.38f, stockings ? 0.31f : 0.38f, 0.3f);
		std::vector<Cut> all = shaft(steps(top + 0.02f, A.z - 0.05f, 6));
		for (Cut &c : all)
			c.more = stockings ? 0.0f : 0.04f;
		if (!stockings)
			all[0].more = -0.05f;
		lay(b, up, shoe, all, kFore, 14);
	}
	both(b, f, foot, "L FOOT", "R FOOT");
	b.tint = toes ? d.skin : d.boots;
	{
		// From heel to toe, seen from inside it.
		std::vector<Cut> all;
		const float rise[][2] = { { -0.62f, 0.36f }, { -0.55f, 0.38f }, { -0.36f, 0.46f }, { -0.08f, 0.52f }, { 0.25f, 0.46f }, { 0.60f, 0.38f }, { 0.95f, 0.31f }, { 1.30f, 0.29f }, { 1.58f, 0.27f }, { 1.72f, 0.26f } };
		for (const auto &r : rise)
			all.push_back({ { A.x + r[0], A.y - 0.02f, r[1] }, kFore });
		lay(b, m.foot, shoe, all, kUp, 14, 0.0f, true, true);
	}
	if (toes)
	{
		for (int t = 0; t < 5; ++t) // the big toe on the inside
		{
			const float r = t == 0 ? 0.135f : 0.088f, y = A.y + (t == 0 ? -0.29f : -0.13f + 0.145f * static_cast<float>(t - 1)), x = A.x + 1.50f - 0.06f * static_cast<float>(t), l = t == 0 ? 0.38f : 0.30f;
			b.skin({ hoop({ x, y, r + 0.05f }, kFore, kUp, r, r, 8), hoop({ x + l * 0.7f, y, r + 0.01f }, kFore, kUp, r, r * 1.08f, 8), hoop({ x + l, y, r * 0.8f }, kFore, kUp, r * 0.5f, r * 0.6f, 8) }, false, true, 1.3f);
		}
		if (d.barefoot)
			return;
		b.tint = d.boots; // two straps over the foot
		for (float at : { 0.30f, 1.02f })
		{
			Clay on = m.foot;
			std::vector<Cut> all = cuts({ A.x + at, A.y - 0.02f, 0.34f }, { A.x + at + 0.24f, A.y - 0.02f, 0.31f }, { 0.0f, 0.02f, 0.98f, 1.0f });
			all[0].more = all[3].more = -0.02f;
			all[1].more = all[2].more = 0.035f;
			lay(b, on, on, all, kUp, 12);
		}
	}
	b.tint = toes ? d.boots : kSole;
	Line plan;
	for (P2 p : Line{ { -0.68f, -0.16f }, { -0.55f, -0.35f }, { -0.1f, -0.38f }, { 0.45f, -0.36f }, { 1.0f, -0.52f }, { 1.45f, -0.48f }, { 1.72f, -0.26f }, { 1.80f, 0.0f }, { 1.68f, 0.30f }, { 1.35f, 0.47f }, { 0.9f, 0.48f }, { 0.4f, 0.36f }, { -0.1f, 0.36f }, { -0.55f, 0.33f }, { -0.68f, 0.14f } })
		plan.push_back({ A.x + p.x, A.y + p.y });
	b.plate(plan, 0.0f, 0.20f, 0.05f);
}

inline void head(Builder &b, const Frame &f, Tint skin)
{
	const Sculpt &m = fleshOf(b, f);
	part(b, "HEAD", bone(f, "HEAD"));
	const V3 c = { f.head.x + 0.12f, f.neck.y, f.head.z };
	if (skin.kind != Flesh)
	{
		skin.kind = Flesh; // (told by its colour alone)
		skin.r2 = 0.05f; skin.g2 = 0.04f; skin.b2 = 0.035f; skin.blotch = 0.0f;
	}
	b.tint = skin;
	b.skull = c + kUp * 0.64f;
	std::vector<Cut> all;
	for (float z : { -0.34f, -0.20f, -0.08f, 0.04f, 0.13f, 0.195f, 0.27f, 0.36f, 0.45f, 0.55f, 0.65f, 0.74f, 0.83f, 0.92f, 1.08f, 1.26f, 1.44f, 1.56f, 1.625f })
		all.push_back({ c + V3{ z < 0.1f ? 0.10f : 0.0f, 0.0f, z }, kUp });
	lay(b, m.head, m.head, all, kFore, 26, 0.55f, false, true);
	b.skull = { 0.0f, 0.0f, 0.0f };
	b.tint.blotch = 0.0f;
	const V3 middle = b.middle;
	for (float side : { -1.0f, 1.0f }) // ears
	{
		Clay ear;
		ear.add(c + V3{ -0.10f, side * 0.62f, 0.84f }, c + V3{ -0.03f, side * 0.58f, 0.52f }, 0.155f, 0.10f, 0.1f, unit(V3{ 0.35f, side, 0.0f }), 0.42f);
		std::vector<Cut> cut;
		for (float z : { 0.40f, 0.46f, 0.60f, 0.78f, 0.92f, 0.98f })
			cut.push_back({ c + V3{ -0.10f + 0.07f * (0.84f - z) / 0.32f, side * (0.62f - 0.04f * (0.84f - z) / 0.32f), z }, kUp });
		lay(b, ear, ear, cut, kFore, 8, 0.0f, true, true);
	}
	b.middle = middle;
}
// A beard, full round the jaw; longer: how far it hangs below the chin.
inline void whiskers(Builder &b, const Frame &f, Tint color, float longer = 0.0f)
{
	const V3 c = { f.head.x + 0.12f, f.neck.y, f.head.z };
	Clay beard;
	for (float y : { -1.0f, 1.0f })
	{
		beard.add(c + V3{ 0.02f, y * 0.46f, 0.52f }, c + V3{ 0.12f, y * 0.40f, 0.10f }, 0.10f, 0.16f, 0.2f);
		beard.add(c + V3{ 0.12f, y * 0.40f, 0.10f }, c + V3{ 0.52f, y * 0.13f, -0.08f - longer * 0.3f }, 0.17f, 0.19f, 0.2f);
		beard.add(c + V3{ 0.70f, y * 0.04f, 0.335f }, c + V3{ 0.62f, y * 0.22f, 0.20f }, 0.055f, 0.055f, 0.08f); // over the lips
	}
	beard.ball(c + V3{ 0.60f, 0.0f, -0.10f - longer }, 0.16f, 0.25f + longer * 0.5f);
	beard.also(fleshOf(b, f).head);
	beard.rough = 0.012f;
	part(b, "HEAD", bone(f, "HEAD"));
	b.tint = color;
	// Only the lower face, up to a line from the ears to the lip.
	patch(b, beard, c + V3{ 0.10f, 0.0f, -0.30f - longer }, c + V3{ 0.10f, 0.0f, 0.13f }, kFore, -108.0f, 108.0f, 0.012f, 0.03f, 5, 17, 0.0f);
	for (float y : { -1.0f, 1.0f })
		patch(b, beard, c + V3{ 0.10f, 0.0f, 0.10f }, c + V3{ 0.06f, 0.0f, 0.56f }, kFore, y * 82.0f - 24.0f, y * 82.0f + 24.0f, 0.010f, 0.03f, 4, 5, 0.0f);
	patch(b, beard, c + V3{ 0.10f, 0.0f, 0.27f }, c + V3{ 0.10f, 0.0f, 0.36f }, kFore, -30.0f, 30.0f, 0.010f, 0.03f, 2, 7, 0.0f);
}
// Hair cut short; or, from: how far down it reaches at the back.
inline void hair(Builder &b, const Frame &f, Tint color, float from)
{
	const V3 c = { f.head.x + 0.12f, f.neck.y, f.head.z };
	const Clay &skull = fleshOf(b, f).head;
	b.tint = color;
	Clay locks;
	locks.add(c + V3{ -0.17f, 0.0f, 1.02f }, c + V3{ 0.05f, 0.0f, 1.07f }, 0.70f, 0.645f, 0.1f, kLeft, 0.96f);
	locks.add(c + V3{ -0.30f, 0.0f, 0.9f }, c + V3{ -0.30f, 0.0f, from + 0.1f }, 0.50f, 0.40f, 0.3f, kLeft, 1.18f);
	locks.rough = 0.03f;
	std::vector<Cut> all;
	// Low behind, high over the brow: cut by planes that tip back.
	for (float t : { 0.0f, 0.12f, 0.3f, 0.5f, 0.7f, 0.85f, 0.95f })
	{
		const float z = from + 0.02f + (1.70f - from) * t, tip = 0.62f * (1.0f - t);
		all.push_back({ c + V3{ -0.06f, 0.0f, std::min(z + 0.30f * (1.0f - t), 1.68f) }, unit(V3{ -tip, 0.0f, 1.0f }), t == 0.0f ? -0.06f : 0.0f });
	}
	(void)skull;
	lay(b, locks, locks, all, kFore, 18, 0.0f, false, true);
}
// Shapes measured on the old, thicker figures lie on this one while it lives: what is near the trunk goes in or out with
// its skin, what is on the head is as much smaller as the head is.
struct Fitted
{
	Builder &b;
	std::function<V3(V3)> before;
	Fitted(Builder &on, const Frame &f) : b(on), before(on.fit)
	{
		const std::shared_ptr<const Sculpt> m = b.flesh;
		b.fit = [m, f](V3 p) {
			if (!m || p.z < f.pelvis - 0.6f)
				return p;
			auto ramp = [](float x, float from, float to) { const float t = std::clamp((x - from) / (to - from), 0.0f, 1.0f); return t * t * (3.0f - 2.0f * t); };
			const V3 c = spine(f, p.z), o = p - c, way = unit(o);
			V3 on = p;
			if (dot(o, o) > 1e-4f)
			{
				const float a = ofOld("", f, p.z, false), w = ofOld("", f, p.z, true);
				const float was = std::pow(std::pow(std::fabs(way.x) / a, 2.5f) + std::pow(std::fabs(way.y) / w, 2.5f), -0.4f), is = std::sqrt(dot(o, o));
				on = p + way * (std::clamp(m->trunk.out(c, way) - was, -0.35f, 0.12f) * ramp(is, was * 0.3f, was * 0.8f) * (1.0f - ramp(is, was + 0.6f, was + 1.4f)));
			}
			const V3 h = { f.head.x + 0.05f, f.neck.y, f.head.z + 0.6f }, small = { h.x + (p.x - h.x) * 0.90f, h.y + (p.y - h.y) * 0.88f, h.z + (p.z - h.z) * 0.95f };
			const float up = ramp(p.z, f.head.z - 0.5f, f.head.z - 0.15f);
			return on * (1.0f - up) + small * up;
		};
	}
	~Fitted() { b.fit = before; }
	Fitted(const Fitted &) = delete;
	Fitted &operator=(const Fitted &) = delete;
};
// Cloth wound round something, from below upwards, in soft folds: never thinner than so deep and wide, and never inside
// what is under it. dip: so much lower in front than at the sides, and higher behind.
struct Wind { float z, deep, wide, dip = 0.0f, shift = 0.0f; };
inline void swathe(Builder &b, const Clay &under, V3 c, const std::vector<Wind> &rows, float fold, float slant = 4.0f, bool capLast = false, int n = 22)
{
	std::vector<Ring> rings;
	for (size_t k = 0; k < rows.size(); ++k)
	{
		const Wind &w = rows[k];
		Ring r;
		for (int i = 0; i < n; ++i)
		{
			const float t = 6.2831853f * (static_cast<float>(i) + 0.5f) / static_cast<float>(n), x = std::cos(t), y = std::sin(t);
			const V3 way = { x, y, 0.0f }, at = { c.x + w.shift, c.y, w.z - w.dip * x };
			const float e = 1.0f / std::sqrt(x * x / (w.deep * w.deep) + y * y / (w.wide * w.wide)), u = std::min(under.out(at, way) + 0.06f, e * 1.22f);
			const float s = w.z * slant, deep = k == 0u || k + 1u == rows.size() ? fold * 0.3f : fold;
			r.push_back(at + way * (std::max(e, u) + deep * (std::sin(2.0f * t + s * 2.2f) * 0.6f + std::sin(5.0f * t - s * 3.1f + 1.0f) * 0.4f)));
		}
		rings.push_back(std::move(r));
	}
	b.skin(rings, false, capLast, 1.45f);
}
// A scarf: wound round the neck, down on the shoulders and the chest. low: how far below the neck's joint in front.
inline void scarf(Builder &b, const Frame &f, Tint color, float low, float high = 0.42f, float full = 0.0f)
{
	const Clay &on = fleshOf(b, f).trunk;
	const float N = f.neck.z, k = full;
	b.tint = color;
	swathe(b, on, { f.neck.x + 0.05f, f.neck.y, 0.0f }, { { N - low, 0.92f, 1.24f, low * 0.35f }, { N - low + 0.05f, 1.02f, 1.36f, low * 0.35f }, { N - low * 0.72f, 1.02f + k, 1.34f + k, low * 0.32f }, { N - low * 0.42f, 0.98f + k, 1.22f + k, 0.20f }, { N - 0.10f, 0.92f + k, 1.02f + k, 0.14f, 0.03f }, { N + high * 0.35f, 0.86f + k, 0.84f + k, 0.10f, 0.06f }, { N + high * 0.75f, 0.76f + k * 0.8f, 0.72f + k * 0.8f, 0.06f, 0.09f }, { N + high, 0.62f + k * 0.5f, 0.58f + k * 0.5f, 0.05f, 0.10f }, { N + high - 0.06f, 0.44f, 0.42f, 0.05f, 0.10f } }, 0.055f);
}
// A strip of cloth through some places, so wide at each, hanging in a few folds; out: the way it faces.
struct Fall3 { V3 at; float wide; };
inline void ribbon(Builder &b, const std::vector<Fall3> &way, V3 out, float thick = 0.07f, float wave = 0.05f, int n = 7)
{
	std::vector<Ring> rings;
	for (size_t i = 0; i < way.size(); ++i)
	{
		const V3 along = way[std::min(i + 1u, way.size() - 1u)].at - way[i ? i - 1u : 0u].at, side = unit(cross(out, along)), o = unit(cross(along, side)), face = dot(o, out) < 0.0f ? o * -1.0f : o;
		const float deep = wave * std::min(1.0f, 0.3f + 0.5f * static_cast<float>(i));
		Ring r;
		auto point = [&](int k, float more) {
			const float u = static_cast<float>(k) / static_cast<float>(n - 1) - 0.5f;
			return way[i].at + side * (u * way[i].wide) + face * (more + deep * std::sin(u * 11.0f + static_cast<float>(i) * 0.7f));
		};
		for (int k = 0; k < n; ++k)
			r.push_back(point(k, thick * (k == 0 || k == n - 1 ? 0.6f : 1.0f)));
		for (int k = n; k-- > 0;)
			r.push_back(point(k, 0.0f));
		rings.push_back(std::move(r));
	}
	b.skin(rings, true, true, 1.2f);
}
// What hangs from the hips: a coat's tails, a tunic, a gown, from top down to low. gap: open so many degrees to each side in
// front (or, less than nothing, behind). It swings with the thighs. name: SKIRT, or another where there are two.
inline void hangsFrom(Builder &b, const Frame &f, Tint color, float top, float low, float flare, float gap = 0.0f, float off = 0.06f, const char *name = "SKIRT", float folds = 0.07f)
{
	const Sculpt &m = fleshOf(b, f);
	const float P = f.pelvis, from = P - 0.35f, tall = std::max(from - low, 0.1f);
	part(b, name, bone(f, "PELVIS", ""));
	b.variant = 8; // it throws no shade on the legs, which come out from under it at every step
	b.tint = color;
	Part &p = b.parts[static_cast<size_t>(b.part)];
	if (p.bends.empty() && low < P - 0.8f)
	{
		const float k = std::min(0.6f, 0.9f / (P - low));
		for (float side : { 1.0f, -1.0f }) // its middle stays, whatever the legs do
			p.bends.push_back({ bone(f, side > 0.0f ? "L THIGH" : "R THIGH"), { 0.0f, side, -k, side * f.neck.y - k * low + 0.40f }, 0.8f });
	}
	const int rows = std::max(4, static_cast<int>((top - low) / 0.55f)), n = std::fabs(gap) > 0.0f ? 24 : 28;
	const float open = std::fabs(gap) * 0.0174533f, first = gap < 0.0f ? 3.1415927f + open : open;
	std::vector<Ring> rings;
	Clay seat = m.trunk; // over the thighs too, where they are widest
	seat.also(m.leg);
	for (Clay::Bit bit : m.leg.bits)
	{
		bit.a.y = 2.0f * f.neck.y - bit.a.y;
		bit.way.y = -bit.way.y;
		seat.bits.push_back(bit);
	}
	seat.rough = 0.0f;
	auto point = [&](float t, float z, float in) {
		const V3 way = { std::cos(t), std::sin(t), 0.0f }, c = spine(f, z), h = spine(f, std::max(z, from));
		const float down = std::clamp((from - z) / tall, 0.0f, 1.0f), wide = m.trunk.out(h, way) + off;
		const float bell = wide + (0.10f + flare) * down + folds * (0.25f + down) * std::min(1.0f, down * 3.0f) * (std::sin(8.0f * t + 0.8f * std::sin(3.0f * t)) + 0.3f * std::sin(13.0f * t + z));
		const float least = z < P + 0.2f && z > f.knee.z ? seat.outer(c, way) + off + 0.02f : 0.0f;
		return c + way * (std::max(bell, least) - in);
	};
	for (int k = 0; k <= rows; ++k)
	{
		const float z = top + (low - top) * static_cast<float>(k) / static_cast<float>(rows), hem = 0.05f * std::sin(5.0f) * (k == rows ? 1.0f : 0.0f);
		Ring r;
		if (std::fabs(gap) > 0.0f)
		{
			const float span = 6.2831853f - 2.0f * open;
			for (int i = 0; i <= n; ++i)
				r.push_back(point(first + span * static_cast<float>(i) / static_cast<float>(n), z + hem, 0.0f));
			for (int i = n; i >= 0; --i)
				r.push_back(point(first + span * static_cast<float>(i) / static_cast<float>(n), z + hem, 0.08f));
		}
		else
			for (int i = 0; i < n; ++i)
				r.push_back(point(6.2831853f * (static_cast<float>(i) + 0.5f) / static_cast<float>(n), z + hem, 0.0f));
		rings.push_back(std::move(r));
	}
	if (gap == 0.0f) // and up again inside, dark
	{
		Ring r;
		for (int i = 0; i < n; ++i)
			r.push_back(point(6.2831853f * (static_cast<float>(i) + 0.5f) / static_cast<float>(n), low + 0.15f, 0.12f));
		rings.push_back(std::move(r));
	}
	b.skin(rings, gap != 0.0f, true, 1.3f);
}
// A cloth wound round the head like a turban; low behind, off the brow. full: how thick the rolls lie.
inline void turban(Builder &b, const Frame &f, Tint color, float full = 0.17f, bool crown = true)
{
	const V3 c = { f.head.x + 0.06f, f.neck.y, f.head.z };
	Clay wound;
	wound.add(c + V3{ -0.10f, 0.0f, 1.05f }, c + V3{ -0.02f, 0.0f, 1.24f }, 0.70f, 0.64f, 0.1f, kLeft, 0.95f);
	// Rolls that cross each other, each leaning its own way.
	const float lean[4][4] = { { 0.20f, 0.16f, 1.02f, 0.0f }, { 0.26f, -0.20f, 1.14f, 0.02f }, { 0.10f, 0.24f, 1.30f, -0.05f }, { 0.16f, -0.16f, 1.42f, -0.16f } };
	for (int k = 0; k < (crown ? 4 : 1); ++k)
		for (int i = 0; i < 12; ++i)
		{
			auto on = [&](int q) {
				const float t = 6.2831853f * static_cast<float>(q) / 12.0f, x = std::cos(t), y = std::sin(t);
				const float more = crown ? lean[k][3] : 0.05f;
				return c + V3{ (0.70f + more) * x - (crown ? 0.05f : 0.02f), (0.64f + more) * y, lean[k][2] + lean[k][0] * x + lean[k][1] * y };
			};
			wound.add(on(i), on(i + 1), full * 0.82f, full * 0.82f, 0.05f);
		}
	wound.rough = 0.018f;
	b.tint = color;
	std::vector<Cut> all;
	for (float t : { 0.0f, 0.06f, 0.18f, 0.32f, 0.46f, 0.60f, 0.74f, 0.87f, 0.96f })
	{
		const float z = (crown ? 0.86f : 0.84f) + (crown ? 1.0f : 0.36f) * t, tip = crown ? 0.30f * (1.0f - t) : 0.22f;
		all.push_back({ c + V3{ -0.04f, 0.0f, z }, unit(V3{ -tip, 0.0f, 1.0f }), t == 0.0f ? -0.10f : 0.0f });
	}
	lay(b, wound, wound, all, kFore, 24, 0.0f, false, crown);
}

// A shell over the skull: how deep, wide and high about its middle, h above the head's joint; its edge, as high above the joint
// in front, at the sides and behind. lip: turned out by so much there.
struct Shell { float deep = 0.88f, wide = 0.81f, high = 0.80f, h = 1.00f, back = -0.05f, front = 0.98f, side = 0.44f, rear = 0.36f, lip = 0.04f; };
inline V3 onShell(const Frame &f, const Shell &s, float turn, float z, float off)
{
	const V3 c = { f.head.x + 0.12f + s.back, f.neck.y, f.head.z + s.h };
	const float up = std::clamp((z - s.h) / s.high, -1.0f, 1.0f), r = z > s.h ? std::sqrt(1.0f - up * up) : 1.0f - 0.10f * up * up;
	return c + V3{ (s.deep + off) * r * std::cos(turn), (s.wide + off) * r * std::sin(turn), z - s.h + off * std::max(up, 0.0f) };
}
inline void shell(Builder &b, const Frame &f, const Shell &s, int n = 24)
{
	std::vector<Ring> rings;
	auto edge = [&](float t) {
		const float x = std::cos(t), side = 1.0f - std::fabs(x);
		auto ease = [](float v) { return v * v * (3.0f - 2.0f * v); };
		return x > 0.0f ? s.front + (s.side - s.front) * ease(std::min(side * 1.35f, 1.0f)) : s.rear + (s.side - s.rear) * ease(side);
	};
	const float top = s.h + s.high;
	auto ring = [&](float k, float off) {
		Ring r;
		for (int i = 0; i < n; ++i)
		{
			const float t = 6.2831853f * (static_cast<float>(i) + 0.5f) / static_cast<float>(n), from = edge(t);
			r.push_back(onShell(f, s, t, from + (top - from) * k, off));
		}
		return r;
	};
	rings.push_back(ring(0.03f, -0.09f));
	rings.push_back(ring(0.0f, -0.02f));
	rings.push_back(ring(0.0f, s.lip));
	rings.push_back(ring(0.06f, s.lip * 0.6f));
	for (float k : { 0.14f, 0.3f, 0.48f, 0.66f, 0.81f, 0.92f, 0.985f })
		rings.push_back(ring(k, 0.0f));
	b.skin(rings, false, true, 1.0f);
}
// A band round such a shell from z0 to z1, higher in front by tilt.
inline void shellBand(Builder &b, const Frame &f, const Shell &s, float z0, float z1, float tilt, float off = 0.035f)
{
	std::vector<Ring> rings;
	for (const auto &[z, o] : { std::pair{ z0, 0.0f }, std::pair{ z0 + 0.03f, off }, std::pair{ z1 - 0.03f, off }, std::pair{ z1, 0.0f } })
	{
		Ring r;
		for (int i = 0; i < 24; ++i)
		{
			const float t = 6.2831853f * (static_cast<float>(i) + 0.5f) / 24.0f;
			r.push_back(onShell(f, s, t, z + tilt * std::cos(t), o));
		}
		rings.push_back(std::move(r));
	}
	b.skin(rings, false, false, 1.0f);
}
// A strap from the shell's side, before the ear and under the chin.
inline void chinStrap(Builder &b, const Frame &f, Tint color, float from = 0.72f)
{
	const Clay &skull = fleshOf(b, f).head;
	const V3 c = { f.head.x + 0.12f, f.neck.y, f.head.z };
	b.tint = color;
	for (float y : { -1.0f, 1.0f })
		patch(b, skull, c + V3{ 0.10f, 0.0f, -0.14f }, c + V3{ -0.02f, 0.0f, from }, kFore, y * 62.0f - 6.0f, y * 62.0f + 6.0f, 0.02f, 0.035f, 5, 3, 0.0f);
	patch(b, skull, c + V3{ 0.10f, 0.0f, -0.17f }, c + V3{ 0.10f, 0.0f, -0.05f }, kFore, -66.0f, 66.0f, 0.02f, 0.045f, 2, 9, 0.0f);
}
inline void helmet(Builder &b, const Frame &f, Tint color, bool goggles, Tint band)
{
	const Shell s;
	b.tint = color;
	shell(b, f, s);
	chinStrap(b, f, kStock);
	if (!goggles)
		return;
	b.tint = band;
	shellBand(b, f, s, 1.10f, 1.30f, 0.10f, 0.04f);
	auto across = [&](float z0, float z1, float a, float off, float thick) { // round the front of it
		std::vector<Ring> rings;
		for (int i = 0; i <= 8; ++i)
		{
			const float u = static_cast<float>(i) / 4.0f - 1.0f, t = u * a, less = std::pow(std::fabs(u), 4.0f) * (z1 - z0) * 0.22f;
			rings.push_back({ onShell(f, s, t, z0 + less, off - 0.03f), onShell(f, s, t, z0 + less, off + thick), onShell(f, s, t, z1 - less, off + thick), onShell(f, s, t, z1 - less, off - 0.03f) });
		}
		b.skin(rings, true, true, 0.8f);
	};
	b.tint = kStock;
	across(1.14f, 1.50f, 0.74f, 0.03f, 0.09f);
	b.tint = kGlass;
	across(1.19f, 1.45f, 0.66f, 0.10f, 0.05f);
}
// Glasses: two lenses before the eyes, a rim over them, and what holds them over the ears.
inline void glasses(Builder &b, const Frame &f, Tint lens, Tint rim, float big = 1.0f)
{
	const Clay &skull = fleshOf(b, f).head;
	const V3 c = { f.head.x + 0.12f, f.neck.y, f.head.z };
	part(b, "HEAD", bone(f, "HEAD"));
	for (float y : { -1.0f, 1.0f })
	{
		const V3 eye = c + V3{ 0.60f, y * 0.245f, 0.735f }, out = unit(V3{ 1.0f, y * 0.34f, 0.0f }), side = unit(cross(kUp, out));
		auto pane = [&](float w, float h, float at0, float at1) {
			std::vector<Ring> rings;
			for (float o : { at0, at1 })
				rings.push_back(hoop(eye + out * o, out, side, w, h, 13, 2.8f));
			b.skin(rings, true, true, 0.7f);
		};
		b.tint = rim;
		pane(0.215f * big, 0.150f * big, 0.05f, 0.105f);
		b.rod(eye + out * 0.08f + side * (y * 0.2f * big), c + V3{ -0.05f, y * 0.63f, 0.80f }, 0.026f, 5);
		b.tint = lens;
		pane(0.180f * big, 0.118f * big, 0.09f, 0.125f);
	}
	b.tint = rim;
	b.rod(c + V3{ 0.76f, -0.09f, 0.78f }, c + V3{ 0.76f, 0.09f, 0.78f }, 0.028f, 5);
	(void)skull;
}
// Goggles pushed up on the brow. off: how far out, over a cap or a wrap.
inline void browGoggles(Builder &b, const Frame &f, Tint strap, Tint lens, float off = 0.0f)
{
	const Shell s = { 0.76f + off, 0.70f + off, 0.72f + off, 0.98f, -0.05f };
	b.tint = strap;
	shellBand(b, f, s, 1.10f, 1.26f, 0.10f, 0.04f);
	for (float y : { -0.36f, 0.36f })
	{
		const V3 at = onShell(f, s, y, 1.27f, 0.0f), out = unit(V3{ 1.0f, y * 0.8f, 0.30f });
		b.tint = strap;
		b.turned(at, at + out * 0.13f, { { 0.0f, 0.24f }, { 1.0f, 0.21f } }, 12);
		b.tint = lens;
		b.turned(at + out * 0.12f, at + out * 0.15f, { { 0.0f, 0.18f }, { 1.0f, 0.15f } }, 12);
	}
}
// A sash or strap from one shoulder to the other hip, all the way round, so wide and so far off him; left: from the left shoulder.
struct Slant { V3 c, way; };
inline Slant slanting(const Frame &f, bool left) { return { spine(f, (f.pelvis + f.neck.z) * 0.5f + 0.42f) + V3{ 0.0f, left ? 0.12f : -0.12f, 0.0f }, unit(V3{ 0.0f, left ? -0.80f : 0.80f, 0.60f }) }; }
inline void slung(Builder &b, const Frame &f, Tint color, float width, bool left, float off, float thick = 0.06f)
{
	const Clay &on = fleshOf(b, f).trunk;
	const Slant s = slanting(f, left);
	std::vector<Cut> all;
	for (const auto &[at, m] : { std::pair{ -0.5f, off - 0.06f }, std::pair{ -0.49f, off + thick * 0.7f }, std::pair{ 0.0f, off + thick }, std::pair{ 0.49f, off + thick * 0.7f }, std::pair{ 0.5f, off - 0.06f } })
		all.push_back({ s.c + s.way * (at * width), s.way, m });
	b.tint = color;
	lay(b, on, on, all, kFore, 26);
}
// Cloth on the chest from z0 to z1, half as wide as w there; so far off.
inline void apron(Builder &b, const Frame &f, float z0, float z1, float w0, float w1, float off, float thick = 0.05f)
{
	const Clay &on = fleshOf(b, f).trunk;
	std::vector<Ring> rings;
	const int rows = 5, n = 9;
	for (int k = 0; k <= rows; ++k)
	{
		const float t = static_cast<float>(k) / static_cast<float>(rows), z = z0 + (z1 - z0) * t, w = w0 + (w1 - w0) * t;
		auto point = [&](int i, float more) {
			const float y = w * (static_cast<float>(i) / static_cast<float>(n - 1) * 2.0f - 1.0f);
			const V3 c = spine(f, z) + V3{ 0.0f, y, 0.0f };
			return c + kFore * (on.out(c, kFore) + more);
		};
		Ring r;
		for (int i = 0; i < n; ++i)
			r.push_back(point(i, off + thick * (i == 0 || i == n - 1 ? 0.5f : 1.0f)));
		for (int i = n; i-- > 0;)
			r.push_back(point(i, off - 0.05f));
		rings.push_back(std::move(r));
	}
	b.skin(rings, true, true, 0.9f);
}
// A collar that stands up round the neck.
inline void standing(Builder &b, const Frame &f, Tint color, float low, float high, float off = 0.06f)
{
	Clay on;
	on.bits.push_back(fleshOf(b, f).trunk.bits.back()); // the neck alone
	const V3 n = { f.neck.x - 0.02f, f.neck.y, f.neck.z }, lean = unit(V3{ 0.24f, 0.0f, 1.0f });
	b.tint = color;
	std::vector<Cut> all;
	for (const auto &[z, m] : { std::pair{ low, off * 0.2f }, std::pair{ low + 0.03f, off }, std::pair{ (low + high) * 0.5f, off * 1.2f }, std::pair{ high - 0.02f, off * 1.5f }, std::pair{ high, off }, std::pair{ high - 0.05f, -0.02f } })
		all.push_back({ n + kUp * z, lean, m });
	lay(b, on, on, all, kFore, 20);
}
// Boards on the shoulders, from y0 to y1 out from the neck.
inline void epaulettes(Builder &b, const Frame &f, Tint color, float y0 = 0.80f, float y1 = 1.62f, float half = 0.30f, float off = 0.05f)
{
	const Sculpt &m = fleshOf(b, f);
	Clay on = m.trunk;
	on.also(m.arm);
	b.tint = color;
	for (float side : { -1.0f, 1.0f })
	{
		std::vector<Ring> rings;
		for (int i = 0; i <= 5; ++i)
		{
			const float y = y0 + (y1 - y0) * static_cast<float>(i) / 5.0f;
			auto top = [&](float x) { const V3 from = { f.shoulder.x + x, f.neck.y + y, f.neck.z - 0.55f }; const float z = from.z + on.out(from, kUp); return V3{ from.x, f.neck.y + side * y, z }; };
			const V3 a = top(-half), c = top(0.0f), e = top(half);
			rings.push_back({ a - kUp * 0.06f, e - kUp * 0.06f, e + kUp * off, c + kUp * (off + 0.02f), a + kUp * off });
		}
		b.skin(rings, true, true, 0.7f);
	}
}
// Something that lies on a body: from how far down to how far up it, between two angles (0: in front, 90: on its left), so thick,
// its corners rounded. centre: the axis it is seen from.
inline void patch(Builder &b, const Clay &clay, V3 low, V3 high, V3 ahead, float a0, float a1, float off, float thick, int rows = 5, int n = 7, float corner = 0.35f)
{
	const V3 along = unit(high - low), out = across(ahead, along), side = cross(along, out);
	const float length = std::sqrt(dot(high - low, high - low));
	std::vector<Ring> rings;
	auto point = [&](float t, float u, float more) {
		const float a = (a0 + (a1 - a0) * u) * 0.0174533f;
		const V3 c = low + (high - low) * t, way = out * std::cos(a) + side * std::sin(a);
		return c + way * (clay.out(c, way) + more);
	};
	for (int r = -1; r <= rows + 1; ++r)
	{
		const bool rim = r < 0 || r > rows;
		const float t = std::clamp(static_cast<float>(r) / static_cast<float>(rows), 0.0f, 1.0f), end = std::min(t, 1.0f - t) * length;
		const float in = corner > 0.0f ? 0.18f * std::pow(std::clamp(1.0f - end / corner, 0.0f, 1.0f), 2.0f) : 0.0f;
		Ring ring;
		for (int i = 0; i < n; ++i)
		{
			const float u = in + (1.0f - 2.0f * in) * static_cast<float>(i) / static_cast<float>(n - 1), rise = i == 0 || i == n - 1 ? 0.55f : 1.0f;
			ring.push_back(point(t, u, off + thick * (rim ? 0.0f : rise)));
		}
		for (int i = n; i-- > 0;)
			ring.push_back(point(t, in + (1.0f - 2.0f * in) * static_cast<float>(i) / static_cast<float>(n - 1), off - 0.05f));
		rings.push_back(std::move(ring));
	}
	b.skin(rings, true, true, 1.0f);
}
inline void onTrunk(Builder &b, const Frame &f, float z0, float z1, float a0, float a1, float off, float thick, int rows = 5, int n = 9, float corner = 0.35f)
{
	patch(b, fleshOf(b, f).trunk, spine(f, z0), spine(f, z1), kFore, a0, a1, off, thick, rows, n, corner);
}
// A strap over a shoulder, so far out from the neck: round from the chest (0: straight ahead) over the top (90) to the back (180).
inline void strap(Builder &b, const Frame &f, float y, float a0, float a1, float wide, float off, float thick)
{
	const Clay &clay = fleshOf(b, f).trunk;
	const V3 c = { f.shoulder.x, f.neck.y + y, f.neck.z - 1.15f };
	std::vector<Ring> rings;
	const int n = 9;
	for (int i = 0; i <= n; ++i)
	{
		const float a = (a0 + (a1 - a0) * static_cast<float>(i) / static_cast<float>(n)) * 0.0174533f;
		const V3 way = { std::cos(a), 0.0f, std::sin(a) };
		Ring r;
		for (float more : { off + thick, off - 0.05f })
			for (float k : { -0.5f, 0.0f, 0.5f })
			{
				const V3 from = c + kLeft * ((more > off ? k : -k) * wide);
				r.push_back(from + way * (clay.out(from, way) + more));
			}
		rings.push_back(std::move(r));
	}
	b.skin(rings, true, true, 0.9f);
}
inline void belt(Builder &b, const Frame &f, Tint color, float stout)
{
	const float P = f.pelvis;
	part(b, "BELT", bone(f, "PELVIS", ""));
	b.tint = color;
	trunk(b, f, { { P + 0.36f, 0.90f, 1.24f }, { P + 0.39f, 0.97f, 1.31f }, { P + 0.71f, 0.96f, 1.28f }, { P + 0.74f, 0.86f, 1.18f } }, stout, false, false);
	b.tint = { 0.36f, 0.33f, 0.26f, 0.4f, 0.6f }; // the buckle
	const Sculpt &m = fleshOf(b, f);
	const V3 c = spine(f, P + 0.55f);
	b.plaque(c + kFore * (m.trunk.out(c, kFore) + 0.05f), kOnFront, kUp, 0.38f, 0.30f, 0.06f, 0.03f);
}
// A pouch on him: at an angle round the trunk (0: in front, 90: on its left). out: how far off, 1 being right on him.
inline void pouch(Builder &b, const Frame &f, float angle, float z0, float z1, float w, float deep, float out, Tint color)
{
	const Sculpt &m = fleshOf(b, f);
	const float a = angle * 0.0174533f, off = std::clamp((out - 1.02f) * 0.42f, 0.0f, 0.2f) + 0.03f;
	const V3 way = { std::cos(a), std::sin(a), 0.0f }, c = spine(f, (z0 + z1) * 0.5f);
	const V3 on = c + way * m.trunk.out(c, way);
	V3 o = m.trunk.normal(on);
	o = unit(V3{ o.x, o.y, 0.0f });
	const V3 side = { -o.y, o.x, 0.0f }, at = on + o * off;
	auto ring = [&](float z, float wide, float d0, float d1) {
		Ring r;
		for (P2 p : Line{ { -0.5f, 0.0f }, { -0.5f, 0.55f }, { -0.34f, 1.0f }, { 0.34f, 1.0f }, { 0.5f, 0.55f }, { 0.5f, 0.0f } })
			r.push_back({ at.x + side.x * p.x * wide + o.x * (d0 + (d1 - d0) * p.y), at.y + side.y * p.x * wide + o.y * (d0 + (d1 - d0) * p.y), z });
		return r;
	};
	const float h = z1 - z0;
	b.tint = color;
	b.skin({ ring(z0, w * 0.84f, -0.12f, deep * 0.62f), ring(z0 + h * 0.10f, w * 0.96f, -0.12f, deep * 0.95f), ring(z0 + h * 0.45f, w, -0.12f, deep * 1.04f), ring(z1 - h * 0.08f, w * 0.95f, -0.12f, deep * 0.92f), ring(z1, w * 0.86f, -0.12f, deep * 0.6f) }, true, true, 0.8f);
	b.tint.r *= 0.82f; b.tint.g *= 0.82f; b.tint.b *= 0.82f; // its flap
	b.skin({ ring(z0 + h * 0.50f, w * 0.90f, 0.0f, deep * 1.06f), ring(z0 + h * 0.53f, w * 1.03f, -0.05f, deep * 1.14f), ring(z1 - h * 0.07f, w * 1.03f, -0.05f, deep * 1.04f), ring(z1 + 0.03f, w * 0.92f, -0.05f, deep * 0.66f) }, true, true, 0.8f);
}
inline void kneePads(Builder &b, const Frame &f, Tint color)
{
	static const char *const name[2] = { "PADL", "PADR" };
	both(b, f, name, "L CALF", "R CALF", "L THIGH", "R THIGH");
	const Clay &leg = fleshOf(b, f).leg;
	const V3 k = f.knee + V3{ 0.0f, 0.06f, 0.0f };
	b.tint = color;
	patch(b, leg, k - kUp * 0.58f, k + kUp * 0.50f, kFore, -66.0f, 66.0f, 0.02f, 0.10f, 6, 9, 0.5f);
	patch(b, leg, k - kUp * 0.30f, k + kUp * 0.34f, kFore, -40.0f, 40.0f, 0.10f, 0.09f, 4, 7, 0.4f);
	b.tint = kStock;
	for (float z : { -0.34f, 0.24f })
		limb(b, k + kUp * z, k + kUp * (z - 0.13f), kFore, { { 0.0f, 0.60f, 0.54f }, { 1.0f, 0.60f, 0.54f } }, 6, false, false);
}
// Bands round the arms. at: from the shoulder (0) to the elbow (1) to the hand (2).
inline void armBand(Builder &b, const Frame &f, float at0, float at1, float, Tint color)
{
	static const char *const upper[2] = { "ARML", "ARMR" }, *const hand[2] = { "HANDL", "HANDR" };
	const bool low = at0 > 1.0f;
	if (low)
		both(b, f, hand, "L HAND", "R HAND");
	else
		both(b, f, upper, "L UPPERARM", "R UPPERARM");
	const Sculpt &m = fleshOf(b, f);
	const V3 from = low ? f.elbow : f.shoulder, to = low ? f.hand : f.elbow;
	const float o = low ? 1.0f : 0.0f, bare = low ? 0.015f : 0.045f;
	b.tint = color;
	std::vector<Cut> all = cuts(from, to, { at0 - o, at0 - o + 0.012f, (at0 + at1) * 0.5f - o, at1 - o - 0.012f, at1 - o });
	for (size_t i = 0; i < all.size(); ++i)
		all[i].more = i == 0u || i == 4u ? -0.02f : bare + 0.02f;
	lay(b, m.arm, m.arm, all, kUp, 16);
}
// Plates before and behind, held by straps over the shoulders and bands round the sides.
inline void vest(Builder &b, const Frame &f, Tint color, float low, float)
{
	const float N = f.neck.z;
	part(b, "VEST", bone(f, "SPINE1"));
	b.tint = color;
	trunk(b, f, { { low, 0.96f, 1.24f }, { low + 0.05f, 1.10f, 1.40f }, { low + 0.5f, 1.14f, 1.44f }, { N - 1.75f, 1.15f, 1.46f }, { N - 1.32f, 1.14f, 1.60f }, { N - 1.26f, 1.02f, 1.48f } }, 1.0f, false, false);
	for (float way : { 0.0f, 180.0f })
		onTrunk(b, f, low + 0.35f, N - 0.62f, way - 44.0f, way + 44.0f, 0.10f, 0.10f, 6, 9, 0.5f);
	for (float y : { -0.72f, 0.72f })
		strap(b, f, y, 24.0f, 156.0f, 0.46f, 0.02f, 0.09f);
}
// Round the head: from one height to another, so far off it; a band, a cloth over mouth and nose, a hood. a0, a1: how far
// it is lower behind than in front.
inline void roundHead(Builder &b, const Frame &f, const std::vector<Cut> &rings, bool capLast = false, int n = 18)
{
	Clay plain; // (cloth bridges the hollows of a face)
	const V3 c = { f.head.x + 0.12f, f.neck.y, f.head.z };
	plain.add(c + V3{ -0.13f, 0.0f, 1.00f }, c + V3{ 0.06f, 0.0f, 1.02f }, 0.655f, 0.625f, 0.1f, kLeft, 0.97f);
	plain.add(c + V3{ 0.26f, 0.0f, 0.86f }, c + V3{ 0.36f, 0.0f, 0.06f }, 0.46f, 0.34f, 0.4f, kLeft, 1.12f);
	plain.ball(c + V3{ 0.62f, 0.0f, 0.48f }, 0.17f, 0.35f);
	plain.bits.push_back(fleshOf(b, f).trunk.bits.back());
	plain.bits.back().ra += 0.05f;
	plain.bits.back().rb += 0.05f;
	std::vector<Cut> all;
	for (Cut r : rings)
	{
		r.at = c + r.at;
		all.push_back(r);
	}
	lay(b, plain, plain, all, kFore, n, 0.2f, false, capLast);
}
inline void rifle(Builder &b, float muzzle, bool grenades)
{
	// Along x from the hand that fires it, its sights up.
	b.tint = kStock;
	b.slab({ { -2.0f, -0.62f }, { -1.75f, -0.66f }, { -0.5f, -0.16f }, { -0.5f, 0.30f }, { -2.0f, 0.30f } }, -0.17f, 0.17f, 0.06f);
	b.tint = kArms;
	b.slab({ { -0.6f, -0.20f }, { 1.9f, -0.20f }, { 1.9f, 0.34f }, { 1.6f, 0.40f }, { -0.6f, 0.40f } }, -0.20f, 0.20f, 0.05f);
	b.tint = kStock;
	b.slab({ { -0.42f, -1.02f }, { -0.02f, -0.96f }, { 0.22f, -0.15f }, { -0.26f, -0.15f } }, -0.14f, 0.14f, 0.05f);
	b.slab({ { 1.0f, -1.22f }, { 1.46f, -1.32f }, { 1.32f, -0.15f }, { 0.74f, -0.15f } }, -0.13f, 0.13f, 0.04f);
	b.slab({ { 1.85f, -0.24f }, { muzzle * 0.66f, -0.20f }, { muzzle * 0.66f, 0.30f }, { 1.85f, 0.34f } }, -0.24f, 0.24f, 0.08f);
	b.tint = kArms;
	b.turned({ muzzle * 0.64f, 0.0f, 0.10f }, { muzzle, 0.0f, 0.10f }, { { 0.0f, 0.11f }, { 0.78f, 0.10f }, { 0.79f, 0.16f }, { 1.0f, 0.15f } }, 8);
	b.box(-0.2f, 1.2f, -0.09f, 0.09f, 0.38f, 0.56f, 0.03f);
	b.turned({ -0.1f, 0.0f, 0.74f }, { 1.25f, 0.0f, 0.74f }, { { 0.0f, 0.16f }, { 0.12f, 0.19f }, { 0.7f, 0.15f }, { 0.75f, 0.22f }, { 1.0f, 0.22f } }, 8);
	b.tint = kTeamCloth;
	b.box(2.2f, 2.9f, -0.27f, 0.27f, 0.02f, 0.18f);
	if (grenades)
	{
		b.tint = kArms;
		b.turned({ 2.0f, 0.0f, -0.42f }, { muzzle * 0.7f, 0.0f, -0.42f }, { { 0.0f, 0.24f }, { 0.35f, 0.24f }, { 0.36f, 0.20f }, { 1.0f, 0.20f } }, 8);
	}
}
inline void pistol(Builder &b)
{
	b.tint = kArms;
	b.box(-0.15f, 1.35f, -0.13f, 0.13f, 0.0f, 0.30f, 0.04f);
	b.tint = kStock;
	b.slab({ { -0.20f, -0.72f }, { 0.18f, -0.72f }, { 0.34f, 0.05f }, { -0.06f, 0.05f } }, -0.11f, 0.11f, 0.04f);
}

}
}
}
