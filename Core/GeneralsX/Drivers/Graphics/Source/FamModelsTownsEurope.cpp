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

// FILE: FamModelsTownsEurope.cpp ///////////////////////////////////////////////////
// Fire & Manoeuvre: the towns of Europe; see FamModel.h.
/////////////////////////////////////////////////////////////////////////////////

// GeneralsX @feature Jarrod Strachan 24/12/2026 New models: the towns of Europe.
#include "FamModelKitTowns.h"

namespace GeneralsX
{
namespace Graphics
{
namespace FamModel
{
namespace
{
const Tint kLimewash = { 0.80f, 0.775f, 0.72f, 0.9f, 0.0f, Plaster }, kOak = { 0.185f, 0.115f, 0.08f, 0.85f, 0.0f, Wood }, kRedOak = { 0.33f, 0.19f, 0.12f, 0.82f, 0.0f, Wood }, kHoneyOak = { 0.46f, 0.30f, 0.13f, 0.82f, 0.0f, Wood },
	kFieldStone = { 0.42f, 0.40f, 0.35f, 0.92f, 0.0f, Stone, 0.17f, 0.16f, 0.14f }, kChimneyBrick = { 0.48f, 0.215f, 0.12f, 0.9f, 0.0f, Brick, 0.30f, 0.24f, 0.19f }, kPaleFrame = { 0.72f, 0.71f, 0.68f, 0.6f, 0.0f, Plaster },
	kCurtained = { 0.42f, 0.42f, 0.49f, 0.12f }, kLace = { 0.62f, 0.60f, 0.59f, 0.85f }, kLeaves = { 0.13f, 0.20f, 0.07f, 0.95f, 0.0f, Earth }, kBottleGreen = { 0.10f, 0.165f, 0.115f, 0.6f, 0.0f, Plaster }, kLead = { 0.33f, 0.345f, 0.35f, 0.6f, 0.1f, Plaster };

// ---- Roofs ----

// What a roof is laid with: how far each row shows and how thick it lies on the next. staggered: shingles, every other row half a one aside.
struct Cover { Tint skin; float course, lap; bool staggered = false; };
const Cover kRoseTiles = { { 0.375f, 0.28f, 0.25f, 0.78f, 0.0f, Tiles }, 3.27f, 0.42f }, kBrickTiles = { { 0.335f, 0.20f, 0.175f, 0.78f, 0.0f, Tiles }, 3.27f, 0.42f }, kSlates = { { 0.35f, 0.38f, 0.37f, 0.75f, 0.0f, Boards }, 2.5f, 0.45f, true };

// The piece of a flat shape that lies beyond a plane.
Ring beyond(const Ring &p, V3 way, float from)
{
	Ring r;
	for (size_t i = 0; i < p.size(); ++i)
	{
		const V3 a = p[i], c = p[(i + 1u) % p.size()];
		const float da = dot(a, way) - from, dc = dot(c, way) - from;
		if (da >= -1e-4f)
			r.push_back(a);
		if ((da > 1e-4f && dc < -1e-4f) || (da < -1e-4f && dc > 1e-4f))
			r.push_back(a + (c - a) * (da / (da - dc)));
	}
	return r;
}
// One flat side of a roof, in rows that overlap, boarded below. Its first two corners are the eaves, from left to right as seen from outside; then on round it.
void slope(Builder &b, const Ring &corners, const Cover &k, Tint boards = kOak, float thick = 0.8f)
{
	Ring p;
	for (V3 c : corners)
		if (p.empty() || (dot(c - p.back(), c - p.back()) > 0.01f && dot(c - p.front(), c - p.front()) > 0.01f))
			p.push_back(c);
	if (p.size() < 3u)
		return;
	const V3 right = unit(p[1] - p[0]);
	V3 out = { 0.0f, 0.0f, 0.0f };
	for (size_t i = 1; i + 1u < p.size(); ++i)
		out = out + cross(p[i] - p[0], p[i + 1u] - p[0]);
	out = unit(out);
	const V3 up = cross(out, right);
	float low = 1e9f, high = -1e9f;
	for (V3 c : p)
		low = std::min(low, dot(c, up)), high = std::max(high, dot(c, up));
	const int rows = std::max(static_cast<int>(std::lround((high - low) / k.course)), 1);
	const float step = (high - low) / static_cast<float>(rows);
	b.tint = k.skin;
	for (int i = 0; i < rows; ++i)
	{
		const float from = low + step * static_cast<float>(i);
		const Ring strip = beyond(beyond(p, up, from), up * -1.0f, -(from + step));
		if (strip.size() < 3u)
			continue;
		auto lifted = [&](const Ring &r) { Ring q; for (V3 c : r) q.push_back(c + out * (k.lap * (1.0f - (dot(c, up) - from) / step) + 0.05f)); return q; };
		float left = 1e9f;
		V3 l = strip[0], r = strip[0];
		bool any = false;
		for (V3 c : strip)
		{
			left = std::min(left, dot(c, right));
			if (dot(c, up) - from > 0.02f)
				continue;
			if (!any || dot(c, right) < dot(l, right))
				l = c;
			if (!any || dot(c, right) > dot(r, right))
				r = c;
			any = true;
		}
		++b.shape;
		if (k.staggered && (i & 1))
		{
			for (const Ring &half : { beyond(strip, right * -1.0f, -(left + 1.36f)), beyond(strip, right, left + 1.36f) })
				if (half.size() > 2u)
					b.face(lifted(half));
		}
		else
			b.face(lifted(strip));
		if (any)
			b.face({ l, r, r + out * (k.lap + 0.05f), l + out * (k.lap + 0.05f) });
	}
	b.tint = boards;
	++b.shape;
	for (size_t i = 0; i < p.size(); ++i)
	{
		const V3 a = p[i], c = p[(i + 1u) % p.size()];
		if (dot(a, up) > high - 0.02f && dot(c, up) > high - 0.02f)
			continue;
		const V3 over = out * (i == 0u ? 0.0f : k.lap * 0.6f), under = out * -thick;
		b.face({ a + under, c + under, c + over, a + over });
	}
	Ring below;
	for (size_t i = p.size(); i-- > 0u;)
		below.push_back(p[i] - out * thick);
	b.face(below);
}
// Round caps along a ridge or a hip, each over the next.
void capped(Builder &b, V3 from, V3 to, Tint cap, float r = 1.15f, float length = 3.0f)
{
	const V3 d = to - from, way = unit(d), side = unit(cross(kUp, way)), up = cross(way, side);
	const int n = std::max(static_cast<int>(std::lround(std::sqrt(dot(d, d)) / length)), 1);
	const std::vector<Stamp> was = b.stamps;
	const V3 step = d * (1.0f / static_cast<float>(n));
	b.stamps.clear();
	for (const Stamp &s : was)
		for (int i = 0; i < n; ++i)
			b.stamps.push_back({ s.part, s.move + b.turnedTo(step * static_cast<float>(i)), s.flip, s.across });
	auto ring = [&](V3 p, float k) { return Ring{ p - side * (r * k) - up * (r * 0.5f), p - side * (r * 0.72f * k) + up * (r * 0.42f * k), p + up * (r * 0.8f * k), p + side * (r * 0.72f * k) + up * (r * 0.42f * k), p + side * (r * k) - up * (r * 0.5f) }; };
	const Ring a = ring(from, 1.08f), c = ring(from + step * 1.05f, 0.9f);
	b.tint = cap;
	b.tint.kind = Plaster;
	++b.shape;
	for (size_t i = 0; i < 4u; ++i)
		b.face({ a[i + 1u], a[i], c[i], c[i + 1u] });
	b.face(a);
	b.stamps = was;
}
// A board between two points that hangs down from them.
void plank(Builder &b, V3 from, V3 to, V3 out, float deep, float thick)
{
	const V3 way = unit(to - from), o = unit(out) * thick;
	V3 down = unit(cross(way, out)) * deep;
	if (down.z > 0.0f)
		down = down * -1.0f;
	b.block({ { from, from + down, from + down + o, from + o }, { to, to + down, to + down + o, to + o } });
}
// A roof over a ridge from r0 to r1, its two sides each given as a line down from it: how far out, how far down. prow: how much further the ridge reaches than the eaves.
void gableRoof(Builder &b, V3 r0, V3 r1, const Line &left, const Line &right, const Cover &k, Tint boards = kOak, float prow = 0.0f)
{
	const V3 way = unit(r1 - r0), side = cross(kUp, way);
	for (float s : { 1.0f, -1.0f })
	{
		const Line &l = s > 0.0f ? left : right;
		auto at = [&](P2 p, bool far) { return (far ? r1 : r0) + side * (s * p.x) - kUp * p.y + way * (prow * p.x / l.back().x * (far ? -1.0f : 1.0f)); };
		P2 from = { 0.0f, 0.0f };
		for (P2 p : l)
		{
			slope(b, s > 0.0f ? Ring{ at(p, true), at(p, false), at(from, false), at(from, true) } : Ring{ at(p, false), at(p, true), at(from, true), at(from, false) }, k, boards);
			b.tint = boards;
			for (bool far : { false, true })
				plank(b, at(from, far) + kUp * 0.35f, at(p, far) + kUp * 0.35f, way * (far ? 1.0f : -1.0f), 1.9f, 0.45f);
			from = p;
		}
	}
	capped(b, r0 + kUp * 0.2f, r1 + kUp * 0.2f, k.skin);
}
// Sides that rise from ring to ring, each corner to the one of the same number. hips: caps up the corners; crest: round the top.
void hippedRoof(Builder &b, const std::vector<Ring> &rings, const Cover &k, bool hips = true, bool crest = true, Tint boards = kOak)
{
	const size_t n = rings[0].size();
	for (size_t r = 0; r + 1u < rings.size(); ++r)
		for (size_t i = 0; i < n; ++i)
		{
			const size_t j = (i + 1u) % n;
			slope(b, { rings[r][i], rings[r][j], rings[r + 1u][j], rings[r + 1u][i] }, k, boards);
			const V3 d0 = rings[r][i] - rings[r][(i + n - 1u) % n], d1 = rings[r][j] - rings[r][i];
			if (hips && cross(d0, d1).z > 0.05f * std::sqrt(dot(d0, d0) * dot(d1, d1)))
				capped(b, rings[r][i] + kUp * 0.3f, rings[r + 1u][i] + kUp * 0.3f, k.skin, 0.95f, std::max(k.course * 1.35f, std::sqrt(dot(rings[r + 1u][i] - rings[r][i], rings[r + 1u][i] - rings[r][i])) / 14.0f));
		}
	for (size_t i = 0; crest && i < n; ++i)
	{
		const V3 p = rings.back()[i], q = rings.back()[(i + 1u) % n];
		if (dot(q - p, q - p) > 1.0f && (p.x < q.x || (p.x == q.x && p.y < q.y)))
			capped(b, p + kUp * 0.2f, q + kUp * 0.2f, k.skin);
	}
}

// ---- Dormers ----

// Windows that stand out of a roof. at: the middle of the foot of each, on that wall moved out by off (in: less than 0); rise: how steep the roof is; own: how steep
// theirs, for a lean-to; or, with a peak, they have little gables that high.
struct Dormer { float w, h, rise, own, peak; Pane pane; };
void dormers(Builder &b, WallSide s, float off, const Spots &at, const Dormer &d, Tint wall, Tint wood, const Cover &k, uint32_t lamps = kAll, uint32_t shut = 0u)
{
	const V3 out = s.out(), r = s.right;
	s.from = s.from + out * off;
	const float half = d.w * 0.5f;
	const V3 o = s.at(at[0].x, at[0].y), l = o - r * half, m = o + r * half, h = kUp * d.h;
	put(b, s, at);
	b.tint = wall;
	++b.shape;
	if (d.peak > 0.0f)
	{
		const float de = d.h / d.rise, dr = (d.h + d.peak) / d.rise, over = 0.8f, fall = over * d.peak / half;
		const V3 top = o + kUp * (d.h + d.peak), fore = out * 1.0f, wide = r * (half + over), low = h - kUp * fall;
		b.face({ l, m, m + h, top, l + h });
		b.face({ l + h - out * de, l, l + h });
		b.face({ m, m + h - out * de, m + h });
		slope(b, { o - wide + low - out * (de - over), o - wide + low + fore, top + fore, top - out * dr }, k, wood, 0.45f);
		slope(b, { o + wide + low + fore, o + wide + low - out * (de - over), top - out * dr, top + fore }, k, wood, 0.45f);
		capped(b, top + fore + kUp * 0.2f, top - out * (dr - 0.6f) + kUp * 0.2f, k.skin, 0.75f);
	}
	else
	{
		const float deep = d.h / (d.rise - d.own);
		const V3 back = kUp * (d.own * deep) - out * deep, wide = r * 0.7f, fore = out * 1.0f - kUp * d.own;
		b.face({ l, m, m + h, l + h });
		b.face({ l + h + back, l, l + h });
		b.face({ m, m + h + back, m + h });
		slope(b, { l + h - wide + fore, m + h + wide + fore, m + h + back + wide, l + h + back - wide }, k, wood, 0.55f);
	}
	put(b, s, at);
	b.tint = wood;
	for (float x : { -1.0f, 1.0f })
		b.plaque(o + r * (x * (half - 0.35f)) + kUp * (d.h * 0.5f), r, kUp, 0.7f, d.h, 0.3f);
	b.plaque(o + kUp * 0.3f, r, kUp, d.w, 0.6f, 0.45f);
	Spots panes;
	for (P2 p : at)
		panes.push_back({ p.x, p.y + 0.8f + d.pane.h * 0.5f });
	glaze(b, s, panes, d.pane, lamps);
	if (shut != 0u)
		nailed(b, s, panes, d.pane.w, d.pane.h, shut);
}

// ---- Timber ----

// (a brace is only its face: a hand's breadth out from the wall nobody sees round it)
struct Stick { float x0, z0, x1, z1, w = 0.0f; };
void stick(Builder &b, V3 from, V3 to, V3 out, float w, float deep)
{
	const V3 way = unit(to - from);
	b.plaque((from + to) * 0.5f, cross(way, out), way, w, std::sqrt(dot(to - from, to - from)), deep);
}
void brace(Builder &b, V3 from, V3 to, V3 out, float w)
{
	const V3 way = unit(to - from);
	sheet(b, (from + to) * 0.5f, cross(way, out), way, w, std::sqrt(dot(to - from, to - from)));
}
void sticks(Builder &b, const WallSide &s, const std::vector<Stick> &all, Tint wood, float w = 0.8f, float deep = 0.35f)
{
	b.use(wood);
	for (const Stick &k : all)
		stick(b, s.at(k.x0, k.z0), s.at(k.x1, k.z1), s.out(), k.w > 0.0f ? k.w : w, deep);
}
// A storey of framing from a0 to a1: rails below and above, posts between fields as wide, in each what its letter says:
// x crossed, v and a two braces, m a post with braces to its foot, y one with braces to its head, d a diamond, s a fan, - a rail, + a rail and a post, / and \ a brace.
void framing(Builder &b, const WallSide &s, float a0, float a1, float z0, float z1, const char *fields, Tint wood, float w = 0.8f, float deep = 0.35f, bool posts = true, bool head = true)
{
	const int n = static_cast<int>(std::char_traits<char>::length(fields));
	const float f = (a1 - a0) / static_cast<float>(n), h = z1 - z0, m = (a0 + a1) * 0.5f;
	b.use(wood);
	b.plaque(s.at(m, z0), s.right, kUp, a1 - a0 + w, w * 1.15f, deep + 0.08f);
	if (head)
		b.plaque(s.at(m, z1), s.right, kUp, a1 - a0 + w, w * 1.15f, deep + 0.08f);
	if (posts)
	{
		repeat(b, s.right * f, n + 1);
		b.plaque(s.at(a0, z0 + h * 0.5f), s.right, kUp, w, h, deep);
	}
	for (int i = 0; i < n; ++i)
	{
		bool seen = fields[i] == ' ';
		for (int k = 0; k < i; ++k)
			seen = seen || fields[k] == fields[i];
		if (seen)
			continue;
		b.stamps.clear();
		for (int k = i; k < n; ++k)
			if (fields[k] == fields[i])
				b.stamps.push_back({ b.part, b.turnedTo(s.right * (f * static_cast<float>(k - i))) });
		static const std::vector<Stick> none = {}, x = { { 0, 0, 1, 1 }, { 0, 1, 1, 0 } }, v = { { 0, 1, 0.5f, 0 }, { 0.5f, 0, 1, 1 } }, a = { { 0, 0, 0.5f, 1 }, { 0.5f, 1, 1, 0 } }, my = { { 0.5f, 0, 0.5f, 1 }, { 0.06f, 1, 0.5f, 0.1f }, { 0.5f, 0.1f, 0.94f, 1 } },
			y = { { 0.5f, 0, 0.5f, 1 }, { 0.06f, 0, 0.5f, 0.9f }, { 0.5f, 0.9f, 0.94f, 0 } }, d = { { 0, 0.5f, 0.5f, 1 }, { 0.5f, 1, 1, 0.5f }, { 1, 0.5f, 0.5f, 0 }, { 0.5f, 0, 0, 0.5f } }, fan = { { 0.5f, 0, 0.5f, 1 }, { 0.5f, 0, 0.14f, 0.95f }, { 0.5f, 0, 0.86f, 0.95f }, { 0.5f, 0, 0.02f, 0.5f }, { 0.5f, 0, 0.98f, 0.5f } },
			rail = { { 0, 0.5f, 1, 0.5f } }, both = { { 0, 0.5f, 1, 0.5f }, { 0.5f, 0, 0.5f, 1 } }, up = { { 0, 0, 1, 1 } }, down = { { 0, 1, 1, 0 } };
		const char c = fields[i];
		const std::vector<Stick> &all = c == 'x' ? x : c == 'v' ? v : c == 'a' ? a : c == 'm' ? my : c == 'y' ? y : c == 'd' ? d : c == 's' ? fan : c == '-' ? rail : c == '+' ? both : c == '/' ? up : c == '\\' ? down : none;
		const float o = a0 + f * static_cast<float>(i);
		for (const Stick &k : all)
			brace(b, s.at(o + f * k.x0, z0 + h * k.z0, deep * 0.7f), s.at(o + f * k.x1, z0 + h * k.z1, deep * 0.7f), s.out(), w * 0.85f);
	}
	b.use(wood);
}
// Posts and rails in a gable whose sides run up from a0 and a1 at z0 to its peak.
void gableFraming(Builder &b, const WallSide &s, float a0, float a1, float z0, float peak, const std::vector<float> &rails, const std::vector<float> &posts, Tint wood, float w = 0.8f, float deep = 0.35f)
{
	const float m = (a0 + a1) * 0.5f, half = (a1 - a0) * 0.5f;
	b.use(wood);
	for (float z : rails)
	{
		const float reach = half * (1.0f - (z - z0) / (peak - z0)) - 0.4f;
		stick(b, s.at(m - reach, z), s.at(m + reach, z), s.out(), w * 1.1f, deep);
	}
	for (float a : posts)
		stick(b, s.at(a, z0), s.at(a, z0 + (peak - z0) * (1.0f - std::fabs(a - m) / half) - 0.8f), s.out(), w, deep);
	for (float k : { -1.0f, 1.0f })
		stick(b, s.at(m + k * (half - 0.7f), z0), s.at(m, peak - 1.2f), s.out(), w * 1.2f, deep + 0.05f);
}

// ---- What hangs on the walls ----

// One of a plan's walls, the plan drawn counter-clockwise.
WallSide wallOf(const Line &plan, size_t i, float z = 0.0f)
{
	const P2 p = plan[i % plan.size()], q = plan[(i + 1u) % plan.size()];
	const V3 d = { q.x - p.x, q.y - p.y, 0.0f };
	return { { p.x, p.y, z }, unit(d), std::sqrt(dot(d, d)) };
}
WallSide movedOut(WallSide s, float by)
{
	s.from = s.from + s.out() * by;
	return s;
}
void shutters(Builder &b, const WallSide &s, const Spots &at, float w, float h, Tint paint, uint32_t which = kAll)
{
	put(b, s, at, which);
	if (b.stamps.empty())
		return;
	const float leaf = w * 0.5f;
	const V3 o = s.at(at[0].x, at[0].y);
	Tint dark = paint;
	dark.r *= 0.62f; dark.g *= 0.62f; dark.b *= 0.62f;
	for (float k : { -1.0f, 1.0f })
	{
		const V3 c = o + s.right * (k * (w * 0.5f + leaf * 0.5f + 0.55f));
		b.tint = paint;
		b.plaque(c, s.right, kUp, leaf, h + 0.5f, 0.45f);
		b.tint = dark;
		for (float z : { -0.24f, 0.24f })
			sheet(b, c + s.out() * 0.48f + kUp * (h * z), s.right, kUp, leaf * 0.7f, h * 0.38f);
	}
	b.use(paint);
}
// Blossoms strewn over a surface w by h; the tints in turn.
void blossoms(Builder &b, V3 at, V3 right, V3 up, float w, float h, int n, float size = 0.55f)
{
	static const Tint kinds[3] = { { 0.66f, 0.06f, 0.05f, 0.8f, 0.0f, Plaster }, { 0.80f, 0.58f, 0.05f, 0.8f, 0.0f, Plaster }, { 0.78f, 0.50f, 0.10f, 0.8f, 0.0f, Plaster } };
	const std::vector<Stamp> was = b.stamps;
	const V3 out = unit(cross(right, up)), r = unit(right), u = unit(up);
	auto part = [](float x) { return x - std::floor(x); };
	const bool loose = b.loose;
	b.loose = true;
	for (int k = 0; k < 3; ++k)
	{
		V3 first = {};
		b.stamps.clear();
		for (const Stamp &s : was)
			for (int i = k; i < n; i += 3)
			{
				const V3 p = r * ((part(0.754878f * static_cast<float>(i) + 0.21f) - 0.5f) * w) + u * ((part(0.569840f * static_cast<float>(i) + 0.37f) - 0.5f) * h);
				if (b.stamps.empty())
					first = p;
				b.stamps.push_back({ s.part, s.move + b.turnedTo(p - first), s.flip, s.across });
			}
		if (b.stamps.empty())
			continue;
		b.tint = kinds[k];
		const V3 c = at + first;
		++b.shape;
		b.face({ c - r * size, c - u * size, c + out * (size * 0.7f) });
		b.face({ c - u * size, c + r * size, c + out * (size * 0.7f) });
		b.face({ c + r * size, c + u * size, c + out * (size * 0.7f) });
		b.face({ c + u * size, c - r * size, c + out * (size * 0.7f) });
	}
	b.loose = loose;
	b.stamps = was;
}
// Leaves in a long heap: from one point to another on the ground or in a box, w wide, h high.
void greenery(Builder &b, V3 from, V3 to, float w, float h, int buds, Tint leaves = kLeaves)
{
	const V3 d = to - from, way = unit(d), side = cross(kUp, way);
	const float length = std::sqrt(dot(d, d));
	const int bays = std::max(static_cast<int>(length / 2.6f), 2);
	std::vector<Ring> rings;
	for (int i = 0; i <= bays; ++i)
	{
		const float t = static_cast<float>(i), g = w * (0.44f + 0.07f * std::sin(t * 2.3f + from.x)), e = i == 0 || i == bays ? 0.72f : 1.0f, z = h * (0.84f + 0.16f * std::sin(t * 1.9f + from.y)) * e;
		const V3 o = from + d * (t / static_cast<float>(bays));
		rings.push_back({ o - side * g, o + side * g, o + side * (g * 1.08f * e) + kUp * (z * 0.62f), o + side * (g * 0.4f) + kUp * z, o - side * (g * 0.4f) + kUp * (z * 0.96f), o - side * (g * 1.08f * e) + kUp * (z * 0.6f) });
	}
	b.tint = leaves;
	b.block(rings);
	if (buds > 0)
		for (float k : { -1.0f, 1.0f })
			blossoms(b, from + d * 0.5f + side * (k * w * 0.42f) + kUp * (h * 0.78f), way * -k, unit(kUp - side * (k * 0.9f)), length * 0.94f, h * 0.5f, buds);
}
// A box of flowers below a window. at: the middle of its upper edge, on the wall.
void flowerBoxes(Builder &b, const WallSide &s, const Spots &at, float w, Tint wood = kRedOak, float deep = 1.7f)
{
	put(b, s, at);
	const V3 o = s.at(at[0].x, at[0].y);
	b.tint = wood;
	b.plaque(o - kUp * 0.7f, s.right, kUp, w, 1.4f, deep);
	b.tint = kLeaves;
	b.plaque(o + kUp * 0.35f, s.right, kUp, w * 0.97f, 1.5f, deep + 0.35f, 0.5f);
	blossoms(b, o + s.out() * (deep + 0.33f) + kUp * 0.1f, s.right, kUp, w * 0.9f, 1.5f, std::max(static_cast<int>(w * 1.6f), 6), 0.42f);
	blossoms(b, o + s.out() * (deep * 0.55f) + kUp * 1.05f, s.right, s.out() * -1.0f, w * 0.9f, deep * 0.7f, std::max(static_cast<int>(w * 1.2f), 6), 0.42f);
	b.use(wood);
}
// A rail on carved boards between two points, which need not be level.
void carvedRail(Builder &b, V3 from, V3 to, float h, Tint wood, float step = 1.7f, bool carved = false)
{
	const V3 d = to - from, flatWay = unit(V3{ d.x, d.y, 0.0f }), side = cross(kUp, flatWay);
	const float length = std::sqrt(dot(d, d));
	const std::vector<Stamp> was = b.stamps;
	b.tint = wood;
	auto rail = [&](float z, float tall, float t) { b.block({ { from - side * t + kUp * z, from + side * t + kUp * z, from + side * t + kUp * (z + tall), from - side * t + kUp * (z + tall) }, { to - side * t + kUp * z, to + side * t + kUp * z, to + side * t + kUp * (z + tall), to - side * t + kUp * (z + tall) } }); };
	rail(h - 0.6f, 0.6f, 0.42f);
	rail(h * 0.12f, 0.5f, 0.25f);
	const int n = std::max(static_cast<int>(std::lround(length / step)), 1);
	b.stamps.clear();
	for (const Stamp &s : was)
		for (int i = 0; i < n; ++i)
			b.stamps.push_back({ s.part, s.move + b.turnedTo(d * (static_cast<float>(i) / static_cast<float>(n))), s.flip, s.across });
	const V3 o = from + d * (0.5f / static_cast<float>(n));
	const float w = length / static_cast<float>(n) * 0.36f, z0 = h * 0.12f, z1 = h - 0.5f, z = z1 - z0;
	const Line shape = carved ? Line{ { -w, z0 }, { w, z0 }, { w, z0 + z * 0.22f }, { w * 0.45f, z0 + z * 0.36f }, { w * 1.05f, z0 + z * 0.55f }, { w * 0.55f, z0 + z * 0.8f }, { w, z1 }, { -w, z1 }, { -w * 0.55f, z0 + z * 0.8f }, { -w * 1.05f, z0 + z * 0.55f }, { -w * 0.45f, z0 + z * 0.36f }, { -w, z0 + z * 0.22f } }
		: Line{ { -w, z0 }, { w, z0 }, { w, z1 }, { -w, z1 } };
	++b.shape;
	for (float k : { -1.0f, 1.0f })
	{
		Ring r;
		for (P2 p : shape)
			r.push_back(o + side * (0.14f * k) - flatWay * (p.x * k) + kUp * p.y);
		b.face(r);
	}
	b.stamps = was;
}
// A balcony of wood: its floor on brackets, rails round three sides.
void balcony(Builder &b, const WallSide &s, float a0, float a1, float z, float reach, float h, Tint wood, bool carved = true, bool ends = true)
{
	const V3 o = s.out();
	const float m = (a0 + a1) * 0.5f;
	b.tint = wood;
	b.plaque(s.at(m, z - 0.35f), s.right, kUp, a1 - a0, 0.7f, reach);
	const int n = std::max(static_cast<int>((a1 - a0) / 9.0f), 1);
	repeat(b, s.right * ((a1 - a0 - 2.0f) / static_cast<float>(n)), n + 1);
	const V3 k = s.at(a0 + 1.0f, z - 0.7f), t = s.right * 0.4f;
	b.block({ { k - t, k - t - kUp * 2.6f, k - t + o * (reach * 0.8f) }, { k + t, k + t - kUp * 2.6f, k + t + o * (reach * 0.8f) } });
	b.use(wood);
	carvedRail(b, s.at(a0, z, reach - 0.3f), s.at(a1, z, reach - 0.3f), h, wood, 1.75f, carved);
	if (ends)
		for (float a : { a0 + 0.3f, a1 - 0.3f })
			carvedRail(b, s.at(a, z, 0.0f), s.at(a, z, reach - 0.3f), h, wood, 1.75f, carved);
}
// Steps from a foot to a top, w wide along right, so many.
void steps(Builder &b, V3 foot, V3 top, V3 right, float w, int n, Tint tread, float thick = 0.6f, bool solid = false)
{
	const V3 d = (top - foot) * (1.0f / static_cast<float>(n)), way = unit(V3{ d.x, d.y, 0.0f }), r = unit(right) * (w * 0.5f);
	const float run = std::sqrt(d.x * d.x + d.y * d.y), t = solid ? d.z + 0.02f : thick;
	b.tint = tread;
	if (solid)
	{
		for (int i = 0; i < n; ++i) // each down to the ground
		{
			const V3 p = foot + d * static_cast<float>(i), g = { 0.0f, 0.0f, foot.z - p.z - 0.2f }, q = p + kUp * d.z, e = top + V3{ 0.0f, 0.0f, q.z - top.z };
			b.block({ { p - r + g, p + r + g, V3{ e.x, e.y, 0.0f } + kUp * (foot.z - 0.2f) + r, V3{ e.x, e.y, 0.0f } + kUp * (foot.z - 0.2f) - r }, { q - r, q + r, e + r, e - r } });
		}
		return;
	}
	repeat(b, d, n);
	const V3 p = foot + kUp * (d.z - t), q = p + way * (run * 1.12f), u = kUp * t;
	b.block({ { p - r, p + r, q + r, q - r }, { p - r + u, p + r + u, q + r + u, q - r + u } });
	b.use(tread);
}
void chimney(Builder &b, float x, float y, float z0, float z1, float w, float d, Tint brick = kChimneyBrick, int pots = 1)
{
	const Line plan = rect(x - w * 0.5f, x + w * 0.5f, y - d * 0.5f, y + d * 0.5f);
	b.tint = brick;
	b.loft({ flat(plan, z0), flat(plan, z1 - 3.2f) }, false, false);
	b.loft({ flat(plan, z1 - 3.3f), flat(grown(plan, 0.5f), z1 - 2.9f), flat(grown(plan, 0.5f), z1 - 2.1f), flat(plan, z1 - 1.9f), flat(plan, z1 - 1.2f) }, false, false);
	b.tint = kDirtyConcrete;
	b.loft({ flat(grown(plan, 0.1f), z1 - 1.3f), flat(grown(plan, 0.75f), z1 - 1.1f), flat(grown(plan, 0.75f), z1 - 0.4f), flat(grown(plan, -0.5f), z1) }, false, false);
	b.tint = kBore;
	++b.shape;
	b.face(flat(grown(plan, -0.5f), z1 - 0.05f));
	const bool deepest = d > w;
	for (int i = 0; i < pots; ++i)
	{
		const float k = (static_cast<float>(i) + 0.5f) / static_cast<float>(pots) - 0.5f, px = x + (deepest ? 0.0f : k * w), py = y + (deepest ? k * d : 0.0f), r = std::min(std::min(w, d) * 0.28f, 1.2f);
		b.tint = { 0.52f, 0.27f, 0.17f, 0.85f, 0.0f, Plaster };
		b.turned({ px, py, z1 - 0.1f }, { px, py, z1 + 2.0f }, { { 0.0f, r }, { 0.75f, r * 0.85f }, { 0.78f, r * 1.1f }, { 1.0f, r * 1.1f }, { 1.0f, r * 0.75f }, { 0.4f, r * 0.7f } }, 8, false);
	}
}
// A foot of masonry a little broader than the walls on it.
void footing(Builder &b, const Line &plan, float z, Tint stone = kFieldStone, float out = 0.6f)
{
	b.tint = stone;
	b.loft({ flat(grown(plan, out + 0.15f), -0.3f), flat(grown(plan, out), z - 0.4f), flat(plan, z) }, false, false);
}
void standing(Builder &b, const Line &plan, float z0, float z1, Tint wall)
{
	b.tint = wall;
	b.loft({ flat(plan, z0), flat(plan, z1) }, false, false);
}
void peak(Builder &b, V3 l, V3 r, V3 top, Tint wall)
{
	b.tint = wall;
	++b.shape;
	b.face({ l, r, top });
}
// A canopy of copper gone green, painted along its hem, on two arms.
void copperHood(Builder &b, const WallSide &s, float a0, float a1, float z, float drop, float reach)
{
	const Tint copper = { 0.21f, 0.36f, 0.36f, 0.55f, 0.1f, Plaster }, hem = { 0.62f, 0.58f, 0.52f, 0.7f, 0.0f, Plaster }, red = { 0.45f, 0.13f, 0.11f, 0.7f, 0.0f, Plaster };
	const float in = (a1 - a0) * 0.14f;
	const V3 l0 = s.at(a0, z - drop, reach), r0 = s.at(a1, z - drop, reach), l1 = s.at(a0 + in, z, 0.0f), r1 = s.at(a1 - in, z, 0.0f), lw = s.at(a0, z - drop, 0.0f), rw = s.at(a1, z - drop, 0.0f), u = unit(l1 - l0) * 1.7f;
	b.tint = copper;
	++b.shape;
	b.face({ l0, r0, r1, l1 });
	b.face({ lw, l0, l1 });
	b.face({ r0, rw, r1 });
	b.face({ r0, l0, lw, rw });
	b.tint = hem;
	const V3 n = unit(cross(r0 - l0, l1 - l0));
	const float w = a1 - a0;
	b.plaque((l0 + r0) * 0.5f + u * 0.62f + n * 0.02f, s.right, unit(u), w * 0.96f, 1.5f, 0.12f);
	b.tint = red;
	repeat(b, s.right * 1.9f, std::max(static_cast<int>(w / 1.9f) - 1, 1));
	b.plaque(l0 + s.right * 1.9f + u * 0.62f + n * 0.13f, s.right, unit(u), { { -0.7f, -0.2f }, { 0.0f, -0.6f }, { 0.7f, -0.2f }, { 0.35f, 0.5f }, { -0.35f, 0.5f } }, 0.08f);
	b.use(red);
	b.plaque(s.at((a0 + a1) * 0.5f, z - drop, reach - 0.05f), s.right, kUp, w + 0.2f, 0.7f, 0.25f);
	b.tint = copper;
	repeat(b, s.right * (w * 0.2f), 4); // its seams
	bar(b, l0 + s.right * (w * 0.2f) + n * 0.05f, l1 + s.right * (w * 0.2f - in * 0.6f) + n * 0.05f, 0.18f);
	b.use(copper);
}
// Doors of glass in a frame, on a wall.
void glassDoor(Builder &b, const WallSide &s, float a, float z, float w, float h, Tint frame, Tint post)
{
	b.tint = post;
	b.plaque(s.at(a, z + h * 0.5f + 0.4f), s.right, kUp, w + 2.4f, h + 1.0f, 0.5f);
	b.tint = frame;
	b.plaque(s.at(a, z + h * 0.5f, 0.45f), s.right, kUp, w, h, 0.12f);
	b.tint = kCurtained;
	for (float k : { -1.0f, 1.0f })
		sheet(b, s.at(a + k * w * 0.25f, z + h * 0.46f, 0.6f), s.right, kUp, w * 0.4f, h * 0.76f);
	b.tint = frame;
	b.plaque(s.at(a, z + h * 0.70f, 0.55f), s.right, kUp, w, 0.4f, 0.15f);
	for (float k : { -1.0f, 1.0f })
		lit(b, s.at(a + k * w * 0.25f, z + h * 0.46f, 0.62f), s.right, kUp, w * 0.38f, h * 0.74f);
}
// An opening with a round head, its foot in the middle at the origin; rise: how high the head is over the sides.
Line archShape(float w, float h, float rise, int n = 6, float grow = 0.0f)
{
	Line l = { { -w * 0.5f - grow, 0.0f }, { w * 0.5f + grow, 0.0f } };
	for (int i = 0; i <= n; ++i)
	{
		const float a = 3.1415927f * static_cast<float>(i) / static_cast<float>(n);
		l.push_back({ (w * 0.5f + grow) * std::cos(a), h - rise + (rise + grow) * std::sin(a) });
	}
	return l;
}
void shape(Builder &b, V3 at, V3 right, const Line &l)
{
	Ring r;
	for (P2 p : l)
		r.push_back(at + right * p.x + kUp * p.y);
	++b.shape;
	b.face(r);
}
// Windows with round heads. at: the middle of their feet.
void archWindows(Builder &b, const WallSide &s, const Spots &at, float w, float h, Tint frame, Tint glass, int posts = 1, int bars = 2, uint32_t lamps = kAll, float rise = -1.0f, float rim = 0.7f)
{
	if (rise < 0.0f)
		rise = w * 0.5f;
	const V3 o = s.at(at[0].x, at[0].y), out = s.out();
	const int n = w < 3.0f ? 3 : w < 5.2f ? 4 : 6;
	put(b, s, at);
	b.tint = frame;
	b.plaque(o, s.right, kUp, archShape(w, h, rise, n, rim), 0.35f);
	b.plaque(o - kUp * 0.2f, s.right, kUp, w + 2.2f, 0.7f, 0.9f);
	b.tint = glass;
	shape(b, o + out * 0.38f + kUp * 0.2f, s.right, archShape(w, h - 0.2f, rise, n));
	b.tint = frame;
	for (int i = 1; i <= posts; ++i)
		sheet(b, o + out * 0.44f + kUp * (h * 0.49f) + s.right * (w * (static_cast<float>(i) / static_cast<float>(posts + 1) - 0.5f)), s.right, kUp, 0.4f, h * 0.96f);
	for (int i = 1; i <= bars; ++i)
		sheet(b, o + out * 0.44f + kUp * ((h - rise * 0.9f) * static_cast<float>(i) / static_cast<float>(bars)), s.right, kUp, w, 0.4f);
	put(b, s, at, lamps);
	if (!b.stamps.empty())
		shining(b, { 1.0f, 0.86f, 0.52f }, [&] { shape(b, o + out * 0.42f + kUp * 0.3f, s.right, archShape(w * 0.96f, h - 0.5f, rise, n)); });
	b.use(frame);
}
// Double doors under a round head of dark glass, in a surround of stone.
void archDoors(Builder &b, const WallSide &s, const Spots &at, float w, float h, Tint leaf, Tint stone, float rise = -1.0f, float rim = 1.3f)
{
	if (rise < 0.0f)
		rise = w * 0.5f;
	const V3 o = s.at(at[0].x, at[0].y), out = s.out();
	const float low = h - rise;
	put(b, s, at);
	b.tint = stone;
	b.plaque(o, s.right, kUp, archShape(w, h, rise, 8, rim), 0.6f);
	b.plaque(o + kUp * (h + rim * 0.4f), s.right, kUp, { { -0.7f, -rim }, { 0.7f, -rim }, { 1.1f, rim }, { -1.1f, rim } }, 1.0f);
	b.tint = kPane;
	shape(b, o + out * 0.63f, s.right, archShape(w, h, rise, 8));
	shining(b, { 1.0f, 0.82f, 0.48f }, [&] {
		Line head = { { w * 0.46f, low + 0.6f } };
		for (int i = 1; i < 8; ++i)
			head.push_back({ w * 0.46f * std::cos(0.3926991f * static_cast<float>(i)), low + 0.6f + (rise - 0.9f) * std::sin(0.3926991f * static_cast<float>(i)) });
		head.push_back({ -w * 0.46f, low + 0.6f });
		shape(b, o + out * 0.67f, s.right, head);
	});
	b.tint = leaf;
	b.plaque(o + out * 0.6f + kUp * (low * 0.5f), s.right, kUp, w, low, 0.2f);
	b.plaque(o + out * 0.6f + kUp * low, s.right, kUp, w, 0.7f, 0.45f);
	Tint sunk = leaf;
	sunk.r *= 0.7f; sunk.g *= 0.7f; sunk.b *= 0.7f;
	for (float k : { -1.0f, 1.0f })
	{
		b.tint = sunk;
		sheet(b, o + out * 0.83f + s.right * (k * w * 0.25f) + kUp * (low * 0.24f), s.right, kUp, w * 0.34f, low * 0.32f);
		b.tint = kPane;
		sheet(b, o + out * 0.83f + s.right * (k * w * 0.25f) + kUp * (low * 0.68f), s.right, kUp, w * 0.32f, low * 0.42f);
	}
	b.tint = kBore;
	sheet(b, o + out * 0.84f + kUp * (low * 0.5f), s.right, kUp, 0.22f, low * 0.96f);
	b.use(leaf);
}
// A door of wood in a frame with a hood; at: the middle of its foot.
void panelDoor(Builder &b, const WallSide &s, float a, float z, float w, float h, Tint leaf, Tint frame)
{
	const V3 out = s.out();
	b.tint = frame;
	b.plaque(s.at(a, z + h * 0.5f + 0.4f), s.right, kUp, w + 2.0f, h + 0.9f, 0.5f);
	b.plaque(s.at(a, z + h + 1.2f), s.right, kUp, w + 3.2f, 0.8f, 1.2f, 0.2f);
	b.tint = leaf;
	b.plaque(s.at(a, z + h * 0.5f, 0.45f), s.right, kUp, w, h, 0.15f);
	Tint sunk = leaf;
	sunk.r *= 0.65f; sunk.g *= 0.65f; sunk.b *= 0.65f;
	b.tint = sunk;
	for (float k : { -1.0f, 1.0f })
		for (float q : { 0.25f, 0.70f })
			sheet(b, s.at(a + k * w * 0.24f, z + h * q, 0.63f), s.right, kUp, w * 0.34f, h * (q < 0.5f ? 0.34f : 0.40f));
	b.tint = kBronze;
	b.plaque(s.at(a + w * 0.08f, z + h * 0.47f, 0.6f), s.right, kUp, 0.4f, 0.8f, 0.4f);
	lit(b, s.at(a, z + h + 2.4f) + out * 0.2f, s.right, kUp, 1.2f, 0.9f);
}
// Stones up a corner, long and short in turn. ways: along both walls, away from the corner.
void quoins(Builder &b, V3 foot, V3 wayA, V3 wayB, float h, Tint stone, float size = 1.0f)
{
	const float tall = 1.9f * size;
	const int n = std::max(static_cast<int>(h / (tall * 2.0f)), 1);
	const float step = h / static_cast<float>(n);
	b.tint = stone;
	repeat(b, kUp * step, n);
	const V3 out = (wayA + wayB) * (-0.4f * size);
	for (int k = 0; k < 2; ++k)
	{
		const V3 a = wayA * ((k ? 2.6f : 1.6f) * size), c = wayB * ((k ? 1.6f : 2.6f) * size), z = kUp * (step * 0.5f * static_cast<float>(k) + 0.1f), u = kUp * (step * 0.5f - 0.2f);
		const V3 o = foot + out + z;
		b.block({ { o, o + a, o + a + c, o + c }, { o + u, o + a + u, o + a + c + u, o + c + u } });
	}
	b.use(stone);
}
void allQuoins(Builder &b, float x0, float x1, float y0, float y1, float z0, float z1, Tint stone, float size = 1.0f)
{
	quoins(b, { x0, y0, z0 }, kFore, kLeft, z1 - z0, stone, size);
	quoins(b, { x1, y0, z0 }, kAft, kLeft, z1 - z0, stone, size);
	quoins(b, { x0, y1, z0 }, kFore, kRight, z1 - z0, stone, size);
	quoins(b, { x1, y1, z0 }, kAft, kRight, z1 - z0, stone, size);
}
// Posts of timber up the corners.
void cornerPosts(Builder &b, float x0, float x1, float y0, float y1, float z0, float z1, float out, Tint wood)
{
	b.tint = wood;
	for (float x : { x0, x1 })
		for (float y : { y0, y1 })
			b.box(x - (x > x0 ? 0.6f : out), x + (x > x0 ? out : 0.6f), y - (y > y0 ? 0.6f : out), y + (y > y0 ? out : 0.6f), z0, z1);
}
// A ledge round a building.
void ledge(Builder &b, const Line &plan, float z, float h, float out, Tint stone)
{
	b.tint = stone;
	b.loft({ flat(plan, z), flat(grown(plan, out), z + h * 0.25f), flat(grown(plan, out), z + h * 0.8f), flat(plan, z + h) }, false, false);
}
void stovepipes(Builder &b, const Ring &at, float h, float r = 0.75f)
{
	b.stamps.clear();
	for (V3 p : at)
		b.stamps.push_back({ b.part, b.turnedTo(p - at[0]) });
	b.tint = kWhiteTin;
	b.turned(at[0], at[0] + kUp * h, { { 0.0f, r }, { 0.86f, r }, { 0.88f, r * 1.35f }, { 1.0f, r * 1.35f }, { 1.0f, r * 0.7f }, { 0.8f, r * 0.6f } }, 8, false);
	b.tint = kBore;
	++b.shape;
	Ring hole;
	for (P2 p : around(0.0f, 0.0f, r * 0.8f, 6))
		hole.push_back(at[0] + V3{ p.x, p.y, h * 0.93f });
	b.face(hole);
	b.use(kWhiteTin);
}

// ---- The buildings ----

// A long chalet of dark oak and limewash under shingles: a deck on posts at one end, a shed at the other, a porch with a red carpet behind.
void chalet(Builder &b)
{
	begin(b);
	b.gives(16.0f, 20.0f, 20.0f);
	b.gives(-20.0f, -34.0f, 20.0f);
	b.gives(12.0f, -30.0f, 16.0f);
	const float x0 = -21.6f, x1 = 15.6f, y0 = -47.0f, y1 = 33.5f, e = 38.0f, top = 66.6f, mid = -3.0f;
	const Line plan = rect(x0, x1, y0, y1);
	standing(b, plan, -0.3f, e, kLimewash);
	peak(b, { x1, y1, e }, { x0, y1, e }, { mid, y1, top }, kLimewash);
	peak(b, { x0, y0, e }, { x1, y0, e }, { mid, y0, top }, kLimewash);
	footing(b, plan, 5.4f);
	const Line fall = { { 20.6f, 30.2f } };
	gableRoof(b, { mid, y0 - 4.6f, top + 1.4f }, { mid, y1 + 3.0f, top + 1.4f }, fall, fall, kSlates, kOak, 1.6f);

	const Pane large = { 4.6f, 6.6f, 1, 1, kPaleFrame, kCurtained, 0.5f }, small = { 3.9f, 5.2f, 1, 1, kPaleFrame, kCurtained, 0.5f };
	for (Facing f : { Front, Back })
	{
		const WallSide s = sideOf(f, x0, x1, y0, y1);
		const float at[4] = { 1.2f, 26.0f, 54.5f, s.width - 1.2f };
		Spots upper, lower;
		for (int i = 0; i < 3; ++i)
		{
			const float a = at[i] + 1.0f, c = at[i + 1] - 1.0f, w = c - a;
			const int n = i == 1 ? 3 : 2;
			framing(b, s, a, c, 6.0f, 11.2f, i == 1 ? "axxa" : "axa", kOak, 0.8f);
			framing(b, s, a, c, 11.2f, 16.6f, i == 1 ? "vyyv" : "vyv", kOak, 0.8f, 0.35f, true, false);
			framing(b, s, a, c, 27.6f, 29.0f, i == 1 ? "      " : "    ", kOak, 0.8f, 0.3f, true, false);
			for (int k = 0; k < n; ++k)
			{
				const float x = a + w * (static_cast<float>(k) + 0.5f) / static_cast<float>(n);
				upper.push_back({ x, 33.3f });
				lower.push_back({ x, 22.8f });
				sticks(b, s, { { x - 4.0f, 17.4f, x - 2.8f, 27.0f }, { x + 4.0f, 17.4f, x + 2.8f, 27.0f }, { x - 3.6f, 28.8f, x - 3.6f, 37.4f }, { x + 3.6f, 28.8f, x + 3.6f, 37.4f } }, kOak, 0.7f);
			}
		}
		b.use(kOak);
		for (float z : { 16.9f, 27.4f, 37.4f })
			b.plaque(s.at(s.width * 0.5f, z), s.right, kUp, s.width, 1.5f, 0.75f);
		for (float a : at)
			b.plaque(s.at(a, e * 0.5f), s.right, kUp, 1.8f, e, 1.0f, 0.15f);
		if (f == Back)
			lower.erase(lower.begin() + 3, lower.begin() + 5);
		glaze(b, s, upper, large, f == Front ? 0x5du : 0x36u, 0x2au, kLace);
		glaze(b, s, lower, small, f == Front ? 0x2bu : 0x1au, 0x15u, kLace);
		nailed(b, s, upper, 4.6f, 6.6f, f == Front ? 0x22u : 0x49u);
		nailed(b, s, lower, 3.9f, 5.2f, f == Front ? 0x55u : 0x0cu);
	}
	for (Facing f : { Left, Right })
	{
		const WallSide s = sideOf(f, x0, x1, y0, y1);
		const float w = s.width, m = f == Left ? x1 - mid : mid - x0;
		framing(b, s, 1.4f, w - 1.4f, 6.0f, 11.2f, "axaxa", kOak);
		framing(b, s, 1.4f, w - 1.4f, 11.2f, 16.6f, "vyvyv", kOak, 0.8f, 0.35f, true, false);
		framing(b, s, 1.4f, w - 1.4f, 27.6f, 30.6f, "vvvvvvv", kOak, 0.7f, 0.35f, false, false);
		b.use(kOak);
		for (float z : { 16.9f, 27.4f, e })
			b.plaque(s.at(w * 0.5f, z), s.right, kUp, w, z == e ? 2.0f : 1.4f, 0.8f);
		for (float a : { 1.2f, w - 1.2f })
			b.plaque(s.at(a, e * 0.5f), s.right, kUp, 1.8f, e, 1.0f, 0.15f);
		gableFraming(b, s, 0.0f, w, e, top, { 43.0f, 49.4f, 56.0f }, { m, m - 7.0f, m + 7.0f }, kOak);
		sticks(b, s, { { m, 43.0f, m - 6.4f, 38.8f }, { m, 43.0f, m + 6.4f, 38.8f }, { m - 7.0f, 43.0f, m - 13.0f, 38.8f }, { m + 7.0f, 43.0f, m + 13.0f, 38.8f }, { m, 43.4f, m - 3.0f, 49.0f }, { m, 43.4f, m + 3.0f, 49.0f }, { m, 59.4f, m - 2.4f, 56.4f }, { m, 59.4f, m + 2.4f, 56.4f } }, kOak, 0.65f);
		b.tint = kRedOak; // a hatch below the ridge
		b.plaque(s.at(m + (f == Left ? 1.9f : -1.9f), 52.8f), s.right, kUp, 3.6f, 5.2f, 0.5f);
		const Spots attic = { { m - 5.3f, 46.2f }, { m + 5.3f, 46.2f } };
		glaze(b, s, attic, { 2.8f, 4.6f, 1, 1, kPaleFrame, kCurtained, 0.5f }, 0x1u);
		Spots upper, lower;
		for (float a : { 6.6f, 13.0f, 23.4f, 29.8f })
			upper.push_back({ a, 33.8f }), lower.push_back({ a, 22.6f });
		if (f == Left)
			lower[2] = { 31.0f, 22.6f }, lower.pop_back();
		else
			lower.erase(lower.begin() + 1, lower.begin() + 3);
		glaze(b, s, upper, { 4.4f, 5.6f, 1, 1, kPaleFrame, kCurtained, 0.5f }, f == Left ? 0x6u : 0x9u, 0x5u, kLace);
		glaze(b, s, lower, small, 0x5u, 0x2u, kLace);
		nailed(b, s, upper, 4.4f, 5.6f, f == Left ? 0x9u : 0x6u);
		nailed(b, s, attic, 2.8f, 4.6f);
	}
	cornerPosts(b, x0, x1, y0, y1, -0.3f, e, 0.9f, kOak);
	chimney(b, 5.4f, 20.0f, 50.0f, 67.0f, 5.0f, 5.2f, kChimneyBrick, 0);

	// The deck: planks on posts, a flight down to a landing, another to the ground.
	const Tint deck = { 0.56f, 0.38f, 0.155f, 0.8f, 0.0f, Wood };
	const WallSide left = sideOf(Left, x0, x1, y0, y1);
	{
		const Aside aside(b);
		b.on("STAIRS", "STAIRS");
		const float yo = 44.0f, z = 14.0f, low = 9.4f;
		b.tint = deck;
		b.box(-19.0f, 9.6f, y1 + 0.2f, yo, z - 0.9f, z);
		b.box(15.4f, 24.0f, y1 + 0.2f, yo, low - 0.9f, low);
		steps(b, { 15.6f, (y1 + yo) * 0.5f, low }, { 9.4f, (y1 + yo) * 0.5f, z }, kLeft, 10.2f, 4, deck);
		steps(b, { 19.7f, 19.4f, 0.0f }, { 19.7f, y1 + 0.4f, low }, kFore, 7.6f, 8, deck);
		b.tint = kRedOak;
		for (P2 p : { P2{ -18.4f, yo - 0.6f }, P2{ -4.0f, yo - 0.6f }, P2{ 9.0f, yo - 0.6f }, P2{ 23.2f, yo - 0.6f }, P2{ 23.2f, y1 + 1.0f } })
			b.box(p.x - 0.65f, p.x + 0.65f, p.y - 0.65f, p.y + 0.65f, -0.2f, p.x > 12.0f ? low - 0.5f : z - 0.5f);
		const Tint rail = { 0.60f, 0.42f, 0.18f, 0.8f, 0.0f, Wood };
		carvedRail(b, { -18.6f, yo - 0.3f, z }, { 9.6f, yo - 0.3f, z }, 5.0f, rail);
		carvedRail(b, { -18.6f, y1 + 0.4f, z }, { -18.6f, yo - 0.3f, z }, 5.0f, rail);
		carvedRail(b, { 9.6f, yo - 0.3f, z }, { 15.6f, yo - 0.3f, low }, 5.0f, rail);
		carvedRail(b, { 15.6f, yo - 0.3f, low }, { 23.7f, yo - 0.3f, low }, 5.0f, rail);
		carvedRail(b, { 23.7f, yo - 0.3f, low }, { 23.7f, y1, low }, 5.0f, rail);
		carvedRail(b, { 23.7f, y1, low }, { 23.7f, 19.4f, 0.2f }, 5.0f, rail);
	}
	glassDoor(b, left, x1 + 9.0f, 14.0f, 6.4f, 9.6f, kPaleFrame, kOak);
	copperHood(b, left, x1 + 3.4f, x1 + 14.6f, 29.4f, 5.2f, 5.6f);

	// The porch behind: two steps of stone, a carpet, a hood of copper on posts.
	const WallSide back = sideOf(Back, x0, x1, y0, y1);
	const float pa = y1 - 7.0f, pc = y1 + 21.5f, pm = (pa + pc) * 0.5f;
	b.tint = kFieldStone;
	b.box(-32.0f, x0 - 0.2f, y1 - pc, y1 - pa, -0.2f, 3.6f, 0.4f);
	b.box(-29.6f, x0 - 0.2f, y1 - pc + 2.0f, y1 - pa - 2.0f, 3.5f, 7.2f, 0.4f);
	b.tint = { 0.52f, 0.045f, 0.04f, 0.9f, 0.0f, Plaster };
	stripe(b, -29.0f, x0 - 0.8f, y1 - pm - 4.4f, y1 - pm + 4.4f, 7.34f);
	b.plaque({ -29.62f, y1 - pm, 5.6f }, kOnBack, kUp, 8.8f, 3.4f, 0.12f);
	stripe(b, -31.4f, -29.7f, y1 - pm - 4.4f, y1 - pm + 4.4f, 3.74f);
	glassDoor(b, back, pm, 7.2f, 7.0f, 10.0f, kPaleFrame, kOak);
	copperHood(b, back, pm - 11.4f, pm + 11.4f, 24.6f, 5.4f, 7.4f);
	b.tint = kOak;
	for (float a : { pm - 9.6f, pm + 9.6f })
		b.box(-28.9f, -27.7f, y1 - a - 0.6f, y1 - a + 0.6f, 7.0f, 19.4f);

	// The shed at the other end.
	{
		const float sx0 = -10.8f, sx1 = 6.0f, sm = -2.4f, sy = -56.4f, se = 12.0f, st = 20.0f;
		const Line shed = rect(sx0, sx1, sy, y0);
		standing(b, shed, -0.3f, se, kLimewash);
		peak(b, { sx0, sy, se }, { sx1, sy, se }, { sm, sy, st }, kLimewash);
		footing(b, shed, 5.4f);
		gableRoof(b, { sm, sy - 2.0f, st + 1.0f }, { sm, y0 + 0.4f, st + 1.0f }, { { 10.8f, 10.2f } }, { { 10.8f, 10.2f } }, kSlates);
		for (Facing f : { Front, Back })
			framing(b, sideOf(f, sx0, sx1, sy, y0), 0.4f, 8.8f, 5.8f, 11.6f, "xv", kOak);
		const WallSide s = sideOf(Right, sx0, sx1, sy, y0);
		framing(b, s, 0.5f, 16.3f, 5.8f, 11.8f, "/  \\", kOak);
		sticks(b, s, { { 8.4f, 12.0f, 8.4f, 18.6f }, { 8.4f, 12.0f, 4.0f, 15.4f }, { 8.4f, 12.0f, 12.8f, 15.4f } }, kOak);
		glassDoor(b, s, 8.4f, 0.4f, 5.4f, 9.4f, kPaleFrame, kOak);
	}

	teamBand(b, rect(x0 - 1.4f, x1 + 1.6f, y0 - 2.6f, y1 + 1.8f), 36.6f, 1.9f, 1.6f);
	coils(b, { { 17.0f, y0, 39.6f }, { 17.0f, y1, 39.6f } });
	coils(b, { { -23.0f, y1, 39.6f }, { -23.0f, y0, 39.6f } });
	coils(b, { { x1 + 9.0f, y1 + 12.6f, 0.2f }, { -18.0f, y1 + 12.6f, 0.2f } });
	sandbags(b, { x1 + 2.6f, -44.0f, 0.0f }, { x1 + 2.6f, 14.0f, 0.0f });
	sandbags(b, { x0 - 2.6f, -44.0f, 0.0f }, { x0 - 2.6f, -26.0f, 0.0f });
	flagOfTheirs(b, { -1.95f, -6.0f, 58.5f });
}

// Its sister: dormers, a door under a copper hood at each end, a terrace along the front, flowers, a porch with a gable behind.
void chaletWithTerrace(Builder &b)
{
	begin(b);
	b.gives(18.0f, -30.0f, 20.0f);
	b.gives(-24.0f, 24.0f, 20.0f);
	b.gives(16.0f, 24.0f, 16.0f);
	const float x0 = -26.0f, x1 = 19.0f, y0 = -48.0f, y1 = 33.0f, e = 40.8f, top = 68.4f, mid = -3.5f;
	const Line plan = rect(x0, x1, y0, y1);
	standing(b, plan, -0.3f, e, kLimewash);
	peak(b, { x1, y1, e }, { x0, y1, e }, { mid, y1, top }, kLimewash);
	peak(b, { x0, y0, e }, { x1, y0, e }, { mid, y0, top }, kLimewash);
	footing(b, plan, 5.4f);
	const Line fall = { { 24.8f, 29.6f } };
	const float rise = 29.6f / 24.8f;
	gableRoof(b, { mid, y0 - 5.0f, top + 1.2f }, { mid, y1 + 4.0f, top + 1.2f }, fall, fall, kSlates, kOak, 1.8f);

	const Pane sash = { 3.8f, 6.6f, 1, 1, kPaleFrame, kCurtained, 0.5f }, small = { 3.6f, 4.4f, 1, 0, kPaleFrame, kCurtained, 0.5f };
	for (Facing f : { Front, Back })
	{
		const WallSide s = sideOf(f, x0, x1, y0, y1);
		const float at[4] = { 1.1f, 26.4f, 53.4f, s.width - 1.1f };
		Spots high, pairs;
		for (int i = 0; i < 3; ++i)
		{
			const float a = at[i] + 0.9f, c = at[i + 1] - 0.9f, m = (a + c) * 0.5f;
			framing(b, s, a, c, 6.0f, 12.4f, i == 1 ? "xvax" : "xvx", kRedOak, 0.7f);
			framing(b, s, a, c, 12.4f, 16.4f, i == 1 ? "sssss" : "ssss", kRedOak, 0.7f, 0.35f, false, true);
			framing(b, s, a, c, 28.2f, 31.6f, i == 1 ? "sssss" : "ssss", kRedOak, 0.7f, 0.35f, false, true);
			framing(b, s, a, a + 6.2f, 17.0f, 28.0f, "x", kRedOak, 0.7f, 0.35f, true, false);
			framing(b, s, c - 6.2f, c, 17.0f, 28.0f, "x", kRedOak, 0.7f, 0.35f, true, false);
			framing(b, s, a, m - 3.0f, 31.8f, 40.0f, "vx", kRedOak, 0.7f, 0.35f, true, false);
			framing(b, s, m + 3.0f, c, 31.8f, 40.0f, "xv", kRedOak, 0.7f, 0.35f, true, false);
			pairs.push_back({ m - 2.9f, 22.6f });
			pairs.push_back({ m + 2.9f, 22.6f });
			high.push_back({ m, 36.2f });
		}
		b.use(kOak);
		for (float z : { 28.4f, 40.2f })
			b.plaque(s.at(s.width * 0.5f, z), s.right, kUp, s.width, 1.3f, 0.65f);
		for (float a : at)
			b.plaque(s.at(a, e * 0.5f), s.right, kUp, 1.7f, e, 0.9f, 0.15f);
		if (f == Back)
			pairs.erase(pairs.begin() + 2, pairs.begin() + 4);
		glaze(b, s, pairs, sash, f == Front ? 0x2du : 0x6u, 0x12u, kLace);
		glaze(b, s, high, small, 0x5u);
		nailed(b, s, pairs, 3.8f, 6.6f, f == Front ? 0x12u : 0x9u);
		nailed(b, s, high, 3.6f, 4.4f, 0x2u);
		flowerBoxes(b, s, f == Front ? Spots{ { 13.8f, 17.6f } } : Spots{ { 13.6f, 17.6f }, { 67.0f, 17.6f } }, 20.0f, kRedOak, 2.2f);
		dormers(b, s, f == Front ? -7.6f : -7.6f, { { f == Front ? 63.0f : 18.0f, 51.4f }, { f == Front ? 20.5f : 60.5f, 51.4f } }, { 7.4f, 6.6f, rise, 0.36f, 0.0f, { 4.6f, 4.2f, 1, 1, kPaleFrame, kCurtained, 0.5f } }, kLimewash, kRedOak, kSlates, f == Front ? 0x1u : 0x2u, 0x2u);
	}
	for (Facing f : { Left, Right })
	{
		const WallSide s = sideOf(f, x0, x1, y0, y1);
		const float w = s.width, m = w * 0.5f;
		for (float k : { 0.0f, 1.0f })
		{
			const float a = k > 0.0f ? m + 0.8f : 1.6f, c = k > 0.0f ? w - 1.6f : m - 0.8f;
			framing(b, s, k > 0.0f ? m + 5.4f : a, k > 0.0f ? c : m - 5.4f, 6.0f, 14.6f, "xvx", kRedOak, 0.7f);
			framing(b, s, a, c, 14.8f, 18.4f, "ssss", kRedOak, 0.65f, 0.35f, false, true);
			framing(b, s, a, c, 28.2f, 31.6f, "ssss", kRedOak, 0.65f, 0.35f, false, true);
			framing(b, s, a, a + 5.6f, 18.6f, 28.0f, "x", kRedOak, 0.7f, 0.35f, true, false);
			framing(b, s, c - 5.6f, c, 18.6f, 28.0f, "x", kRedOak, 0.7f, 0.35f, true, false);
			framing(b, s, a, a + 2.8f, 31.8f, 40.0f, "x", kRedOak, 0.7f, 0.35f, true, false);
			framing(b, s, c - 2.8f, c, 31.8f, 40.0f, "x", kRedOak, 0.7f, 0.35f, true, false);
		}
		b.use(kOak);
		for (float z : { 28.4f, e })
			b.plaque(s.at(m, z), s.right, kUp, w, z == e ? 2.0f : 1.3f, 0.7f);
		for (float a : { 1.1f, m, w - 1.1f })
			b.plaque(s.at(a, e * 0.5f), s.right, kUp, a == m ? 1.4f : 2.2f, e, 1.0f, 0.15f);
		gableFraming(b, s, 0.0f, w, e, top, { 46.4f, 52.4f, 58.6f }, { m, m - 7.4f, m + 7.4f }, kRedOak);
		sticks(b, s, { { m, 46.2f, m - 6.6f, 41.8f }, { m, 46.2f, m + 6.6f, 41.8f }, { m - 7.4f, 46.2f, m - 14.0f, 41.8f }, { m + 7.4f, 46.2f, m + 14.0f, 41.8f }, { m, 46.6f, m - 3.0f, 52.0f }, { m, 46.6f, m + 3.0f, 52.0f } }, kRedOak, 0.65f);
		b.tint = { 0.40f, 0.17f, 0.12f, 0.85f, 0.0f, Wood };
		b.plaque(s.at(m + 2.2f, 55.6f), s.right, kUp, 4.0f, 5.0f, 0.5f);
		const Spots attic = { { m - 6.6f, 49.4f }, { m + 6.6f, 49.4f } }, upper = { { 7.2f, 36.0f }, { 14.4f, 36.0f }, { w - 14.4f, 36.0f }, { w - 7.2f, 36.0f } }, lower = { { 11.2f, 23.4f }, { w - 11.2f, 23.4f } };
		glaze(b, s, attic, { 3.6f, 4.2f, 1, 1, kPaleFrame, kCurtained, 0.5f }, 0x2u);
		glaze(b, s, upper, { 4.2f, 6.4f, 1, 2, kPaleFrame, kCurtained, 0.5f }, f == Left ? 0x9u : 0x6u, 0x2u, kLace);
		glaze(b, s, lower, { 4.0f, 7.6f, 1, 2, kPaleFrame, kCurtained, 0.5f }, 0x1u);
		nailed(b, s, upper, 4.2f, 6.4f, f == Left ? 0x4u : 0x9u);
		nailed(b, s, lower, 4.0f, 7.6f, 0x2u);
		nailed(b, s, attic, 3.6f, 4.2f, 0x1u);
		glassDoor(b, s, m, 0.2f, 8.4f, 10.8f, kGreenFrame, kRedOak);
		copperHood(b, s, m - 8.0f, m + 8.0f, 19.4f, 6.4f, 5.8f);
	}
	cornerPosts(b, x0, x1, y0, y1, -0.3f, e, 0.9f, kOak);
	chimney(b, 6.6f, -7.6f, 53.0f, 70.2f, 5.2f, 5.4f, kChimneyBrick, 0);

	{
		// The terrace along the front.
		const Aside aside(b);
		b.on("CBCHALET2A", "CBCHALET2A");
		const Tint planks = { 0.43f, 0.245f, 0.14f, 0.82f, 0.0f, Wood }, rail = { 0.47f, 0.27f, 0.15f, 0.82f, 0.0f, Wood };
		const float xi = x1 + 0.4f, xo = 31.6f, z = 14.8f, low = 9.0f;
		b.tint = planks;
		b.box(xi, xo, -12.4f, 23.6f, z - 0.9f, z);
		b.box(xi, xo, 29.8f, 41.2f, low - 0.9f, low);
		steps(b, { (xi + xo) * 0.5f, 30.0f, low }, { (xi + xo) * 0.5f, 23.4f, z }, kFore, xo - xi - 0.6f, 5, planks);
		steps(b, { 7.4f, 36.4f, 0.0f }, { xi + 0.2f, 36.4f, low }, kLeft, 7.6f, 8, planks);
		b.tint = kRedOak;
		for (P2 p : { P2{ xo - 0.8f, -11.8f }, P2{ xo - 0.8f, 5.6f }, P2{ xo - 0.8f, 23.0f }, P2{ xo - 0.8f, 40.6f }, P2{ xi + 1.0f, 40.6f } })
			b.box(p.x - 0.65f, p.x + 0.65f, p.y - 0.65f, p.y + 0.65f, -0.2f, p.y > 26.0f ? low - 0.5f : z - 0.5f);
		const float o = xo - 0.3f;
		carvedRail(b, { o, -12.2f, z }, { o, 23.6f, z }, 5.6f, rail);
		carvedRail(b, { xi, -12.2f, z }, { o, -12.2f, z }, 5.6f, rail);
		carvedRail(b, { o, 23.6f, z }, { o, 29.8f, low }, 5.6f, rail);
		carvedRail(b, { o, 29.8f, low }, { o, 41.0f, low }, 5.6f, rail);
		carvedRail(b, { o, 41.0f, low }, { xi, 41.0f, low }, 5.6f, rail);
		carvedRail(b, { xi, 41.0f, low }, { 7.4f, 41.0f, 0.2f }, 5.0f, rail);
	}
	{
		// The porch behind, its ridge towards the house.
		const float sx = -36.6f, sy0 = -17.8f, sy1 = 2.2f, sm = -7.8f, se = 16.8f, st = 28.0f;
		const Line porch = rect(sx, x0, sy0, sy1);
		standing(b, porch, -0.3f, se, kLimewash);
		peak(b, { sx, sy1, se }, { sx, sy0, se }, { sx, sm, st }, kLimewash);
		footing(b, porch, 5.4f);
		gableRoof(b, { sx - 2.0f, sm, st + 1.2f }, { x0 + 0.4f, sm, st + 1.2f }, { { 12.4f, 14.0f } }, { { 12.4f, 14.0f } }, kSlates);
		for (Facing f : { Left, Right })
			framing(b, sideOf(f, sx, x0, sy0, sy1), 0.4f, 10.2f, 5.8f, 16.4f, "xv", kRedOak);
		const WallSide s = sideOf(Back, sx, x0, sy0, sy1);
		framing(b, s, 0.5f, 4.9f, 5.8f, 16.6f, "x", kRedOak);
		framing(b, s, 15.1f, 19.5f, 5.8f, 16.6f, "x", kRedOak);
		framing(b, s, 4.9f, 15.1f, 13.6f, 16.6f, "vv", kRedOak);
		sticks(b, s, { { 10.0f, 17.0f, 10.0f, 26.6f }, { 10.0f, 17.4f, 4.6f, 21.4f }, { 10.0f, 17.4f, 15.4f, 21.4f }, { 4.8f, 21.8f, 15.2f, 21.8f } }, kRedOak);
		glassDoor(b, s, 10.0f, 0.2f, 7.4f, 11.6f, kGreenFrame, kRedOak);
	}

	teamBand(b, rect(x0 - 1.6f, x1 + 1.8f, y0 - 2.8f, y1 + 2.4f), 39.4f, 1.9f, 1.6f);
	coils(b, { { 20.4f, y0, 42.6f }, { 20.4f, y1, 42.6f } });
	coils(b, { { -27.6f, y1, 42.6f }, { -27.6f, y0, 42.6f } });
	coils(b, { { x1 + 6.0f, -14.0f, 0.2f }, { x1 + 6.0f, y0, 0.2f } });
	sandbags(b, { x0 - 2.6f, 8.0f, 0.0f }, { x0 - 2.6f, 32.0f, 0.0f });
	sandbags(b, { x0 - 2.6f, -46.0f, 0.0f }, { x0 - 2.6f, -21.0f, 0.0f });
	sandbags(b, { 21.8f, -46.0f, 0.0f }, { 21.8f, -14.0f, 0.0f });
	flagOfTheirs(b, { -2.35f, -5.7f, 58.5f });
}

// An inn of three bays under pink tiles that sweep out at the eaves: a tower-like bay with two balconies at its end, shutters, a long balcony, a bed of flowers.
void chaletInn(Builder &b)
{
	begin(b);
	b.gives(20.0f, -34.0f, 20.0f);
	b.gives(-20.0f, 22.0f, 20.0f);
	b.gives(12.0f, 36.0f, 16.0f);
	const float x0 = -22.0f, x1 = 22.0f, y0 = -47.0f, y1 = 33.0f, e = 48.4f, top = 74.6f;
	const Line plan = rect(x0, x1, y0, y1);
	const Tint wood = { 0.33f, 0.20f, 0.14f, 0.82f, 0.0f, Wood }, rail = { 0.36f, 0.21f, 0.135f, 0.82f, 0.0f, Wood };
	standing(b, plan, -0.3f, e, kLimewash);
	peak(b, { x1, y1, e }, { x0, y1, e }, { 0.0f, y1, top }, kLimewash);
	peak(b, { x0, y0, e }, { x1, y0, e }, { 0.0f, y0, top }, kLimewash);
	footing(b, plan, 7.4f);
	const Line fall = { { 21.4f, 24.4f }, { 28.0f, 30.4f } };
	const float rise = 24.4f / 21.4f;
	gableRoof(b, { 0.0f, y0 - 3.2f, top + 1.4f }, { 0.0f, y1 + 2.6f, top + 1.4f }, fall, fall, kRoseTiles, kRedOak, 1.6f);

	const Pane tall = { 4.0f, 8.0f, 1, 2, kPaleFrame, kPane, 0.6f }, low = { 4.2f, 3.0f, 2, 0, kPaleFrame, kPane, 0.4f };
	for (Facing f : { Front, Back })
	{
		const WallSide s = sideOf(f, x0, x1, y0, y1);
		const float at[4] = { 1.0f, 26.0f, 53.6f, s.width - 1.0f };
		Spots high, pairs, shut;
		for (int i = 0; i < 3; ++i)
		{
			const float a = at[i] + 0.9f, c = at[i + 1] - 0.9f, m = (a + c) * 0.5f;
			const bool narrow = i == (f == Front ? 0 : 2);
			framing(b, s, a, c, 15.2f, 19.6f, i == 1 ? "vavav" : "vavv", wood, 0.65f);
			framing(b, s, a, c, 23.4f, 27.0f, i == 1 ? "sssss" : "ssss", wood, 0.65f, 0.35f, false, true);
			for (float k : { -3.9f, 3.9f })
				if (narrow)
					pairs.push_back({ m + k * 0.72f, 33.0f });
				else
					shut.push_back({ m + k * 1.12f, 33.0f });
			if (i == 1)
				high.push_back({ m - 5.0f, 43.6f }), high.push_back({ m + 5.0f, 43.6f });
			else
				high.push_back({ m, 43.6f });
		}
		b.use(wood);
		for (float z : { 40.0f, 47.4f })
			b.plaque(s.at(s.width * 0.5f, z), s.right, kUp, s.width, 1.0f, 0.55f);
		for (float a : at)
			b.plaque(s.at(a, e * 0.5f), s.right, kUp, 2.0f, e, 1.1f, 0.2f);
		glaze(b, s, pairs, tall, 0x1u);
		glaze(b, s, shut, tall, f == Front ? 0x6u : 0x9u);
		shutters(b, s, shut, 4.0f, 8.0f, kBottleGreen);
		glaze(b, s, high, low, 0x5u);
		nailed(b, s, shut, 4.0f, 8.0f, f == Front ? 0x9u : 0x6u);
		nailed(b, s, pairs, 4.0f, 8.0f, 0x2u);
		dormers(b, s, -7.4f, { { f == Front ? 61.4f : 18.6f, 59.0f }, { f == Front ? 19.0f : 61.0f, 59.0f } }, { 7.4f, 6.8f, rise, 0.34f, 0.0f, { 4.8f, 4.6f, 1, 1, kPaleFrame, kPane, 0.5f } }, kLimewash, wood, kRoseTiles, f == Front ? 0x1u : 0x2u, 0x1u);
	}

	// The bay at the end: three walls wide, its own hipped roof against the gable, two balconies.
	const float out = 41.0f, half = 12.4f;
	const Line bay = { { x1, y1 }, { half, out }, { -half, out }, { x0, y1 } };
	const WallSide face = wallOf(bay, 1);
	b.tint = kLimewash;
	++b.shape;
	for (size_t i = 0; i < 3u; ++i)
	{
		const P2 p = bay[i], q = bay[i + 1u];
		b.face({ { p.x, p.y, -0.3f }, { q.x, q.y, -0.3f }, { q.x, q.y, e }, { p.x, p.y, e } });
	}
	b.tint = kFieldStone;
	b.loft({ flat(grown(bay, 0.7f), -0.3f), flat(grown(bay, 0.6f), 7.0f), flat(bay, 7.4f) }, false, false);
	{
		const float ez = 46.0f, tz = 58.4f;
		const Ring eaves = { { x1 + 1.6f, y1 - 0.4f, ez + 2.6f }, { half + 1.4f, out + 3.4f, ez }, { -half - 1.4f, out + 3.4f, ez }, { x0 - 1.6f, y1 - 0.4f, ez + 2.6f } }, crest = { { 12.4f, y1 - 0.4f, tz }, { 8.6f, y1 - 0.2f, tz }, { -8.6f, y1 - 0.2f, tz }, { -12.4f, y1 - 0.4f, tz } };
		for (size_t i = 0; i < 3u; ++i)
			slope(b, { eaves[i], eaves[i + 1u], crest[i + 1u], crest[i] }, kRoseTiles, wood);
		for (size_t i : { 1u, 2u })
			capped(b, eaves[i] + kUp * 0.3f, crest[i] + kUp * 0.3f, kRoseTiles.skin, 0.95f);
	}
	for (size_t i : { 0u, 2u })
	{
		const WallSide s = wallOf(bay, i);
		const float w = s.width, m = w * 0.5f;
		framing(b, s, 0.6f, w - 0.6f, 11.8f, 15.6f, "vv", wood, 0.65f);
		framing(b, s, 0.6f, w - 0.6f, 19.6f, 22.6f, "vv", wood, 0.65f);
		framing(b, s, 0.6f, w - 0.6f, 22.8f, 25.6f, "sss", wood, 0.6f, 0.35f, false, true);
		framing(b, s, 0.6f, w - 0.6f, 32.0f, 34.8f, "sss", wood, 0.6f, 0.35f, false, true);
		sticks(b, s, { { 0.0f, 40.4f, w, 40.4f } }, wood);
		glaze(b, s, { { m - 2.3f, 28.6f }, { m + 2.3f, 28.6f } }, { 3.0f, 4.0f, 1, 1, kPaleFrame, kPane, 0.4f }, i ? 0x1u : 0x2u);
		glaze(b, s, { { m, 37.6f } }, { 3.2f, 3.4f, 1, 1, kPaleFrame, kPane, 0.4f }, i ? 1u : 0u);
		shutters(b, s, { { m, 37.6f } }, 3.2f, 3.4f, kBottleGreen);
		glaze(b, s, { { m, 43.6f } }, { 3.2f, 3.2f, 1, 1, kPaleFrame, kPane, 0.4f }, i ? 0u : 1u);
	}
	b.tint = wood;
	for (P2 p : bay)
		b.box(p.x - 1.0f, p.x + 1.0f, p.y - 1.1f, p.y + 0.9f, 0.0f, 46.4f);
	{
		const float w = face.width, m = w * 0.5f;
		framing(b, face, 1.0f, w - 1.0f, 11.8f, 15.4f, "vvvv", wood, 0.65f);
		sticks(b, face, { { 0.0f, 32.4f, w, 32.4f }, { 0.0f, 45.6f, w, 45.6f } }, wood, 1.2f);
		glaze(b, face, { { m - 4.4f, 26.6f }, { m + 4.4f, 26.6f } }, { 4.8f, 7.8f, 1, 2, kPaleFrame, kPane, 0.6f }, 0x1u);
		glaze(b, face, { { m, 39.4f } }, { 5.4f, 7.6f, 1, 2, kPaleFrame, kPane, 0.6f });
		shutters(b, face, { { m, 39.4f } }, 5.4f, 7.6f, kBottleGreen);
		nailed(b, face, { { m - 4.4f, 26.6f }, { m + 4.4f, 26.6f } }, 4.8f, 7.8f, 0x2u);
		glassDoor(b, face, m, 0.2f, 7.4f, 12.0f, kBlackFrame, { 0.45f, 0.30f, 0.16f, 0.8f, 0.0f, Wood });
		const Aside aside(b);
		b.on("CBCHALET3A", "CBCHALET3A");
		balcony(b, face, 0.4f, w - 0.4f, 15.6f, 3.0f, 6.4f, rail);
		balcony(b, face, 0.4f, w - 0.4f, 33.0f, 3.0f, 6.4f, rail);
		const WallSide front = sideOf(Front, x0, x1, y0, y1);
		balcony(b, front, 1.2f, front.width - 6.0f, 22.6f, 4.8f, 6.6f, rail);
	}
	{
		// In the gable over the bay, and in the one behind.
		const WallSide left = sideOf(Left, x0, x1, y0, y1), right = sideOf(Right, x0, x1, y0, y1);
		gableFraming(b, left, 0.0f, 44.0f, e, top, { 58.6f, 65.4f }, { 14.6f, 22.0f, 29.4f }, wood);
		sticks(b, left, { { 15.0f, 59.0f, 21.6f, 65.0f }, { 29.0f, 59.0f, 22.4f, 65.0f } }, wood);
		b.use(kBottleGreen);
		b.plaque(left.at(22.0f, 69.4f), left.right, kUp, { { -4.0f, -2.6f }, { 4.0f, -2.6f }, { 2.2f, 1.2f }, { -2.2f, 1.2f } }, 0.5f);
		gableFraming(b, right, 0.0f, 44.0f, e, top, { 54.6f, 62.0f }, { 14.6f, 22.0f, 29.4f }, wood);
		glaze(b, right, { { 18.3f, 58.4f } }, { 3.6f, 5.0f, 1, 1, kPaleFrame, kPane, 0.5f });
		b.use(kBottleGreen);
		b.plaque(right.at(25.0f, 65.4f), right.right, kUp, 3.6f, 4.2f, 0.45f);
		framing(b, right, 1.6f, 21.4f, 15.2f, 19.6f, "vavv", wood, 0.65f);
		framing(b, right, 22.6f, 42.4f, 15.2f, 19.6f, "vvav", wood, 0.65f);
		framing(b, right, 1.6f, 42.4f, 23.4f, 27.0f, "ssssssss", wood, 0.65f, 0.35f, false, true);
		framing(b, right, 1.6f, 42.4f, 38.6f, 41.6f, "ssssssss", wood, 0.65f, 0.35f, false, true);
		b.use(wood);
		for (float a : { 1.0f, 22.0f, 43.0f })
			b.plaque(right.at(a, e * 0.5f), right.right, kUp, a == 22.0f ? 1.3f : 2.0f, e, 1.0f, 0.2f);
		const Spots wings = { { 11.4f, 32.6f }, { 32.6f, 32.6f } };
		glaze(b, right, wings, { 4.0f, 7.0f, 1, 2, kPaleFrame, kPane, 0.6f }, 0x2u);
		shutters(b, right, wings, 4.0f, 7.0f, kBottleGreen);
		nailed(b, right, wings, 4.0f, 7.0f, 0x1u);
		glaze(b, right, { { 6.0f, 11.6f }, { 38.0f, 11.6f } }, { 3.6f, 4.4f, 1, 1, kPaleFrame, kPane, 0.5f }, 0x1u);
		slope(b, { right.at(-1.6f, 46.6f, 5.8f), right.at(45.6f, 46.6f, 5.8f), right.at(43.0f, 53.0f, 0.1f), right.at(1.0f, 53.0f, 0.1f) }, kRoseTiles, wood, 0.6f);
	}
	{
		const float sy = -56.4f, se = 14.6f, st = 23.4f;
		const Line porch = rect(-9.4f, 9.4f, sy, y0);
		standing(b, porch, -0.3f, se, kLimewash);
		peak(b, { -9.4f, sy, se }, { 9.4f, sy, se }, { 0.0f, sy, st }, kLimewash);
		footing(b, porch, 7.0f);
		gableRoof(b, { 0.0f, sy - 2.4f, st + 1.2f }, { 0.0f, y0 + 0.4f, st + 1.2f }, { { 12.0f, 11.4f } }, { { 12.0f, 11.4f } }, kRoseTiles, wood);
		const WallSide s = sideOf(Right, -9.4f, 9.4f, sy, y0);
		sticks(b, s, { { 9.4f, 15.0f, 9.4f, 22.4f }, { 0.6f, 14.8f, 18.2f, 14.8f }, { 0.6f, 7.4f, 0.6f, 14.8f }, { 18.2f, 7.4f, 18.2f, 14.8f }, { 9.4f, 15.0f, 5.0f, 18.4f }, { 9.4f, 15.0f, 13.8f, 18.4f } }, wood);
		glassDoor(b, s, 9.4f, 0.2f, 7.4f, 11.6f, kBlackFrame, wood);
		for (Facing f : { Front, Back })
			framing(b, sideOf(f, -9.4f, 9.4f, sy, y0), 0.4f, 9.0f, 7.8f, 14.2f, "xv", wood);
	}
	cornerPosts(b, x0, x1, y0, y0 + 1.6f, -0.3f, e, 0.9f, wood);
	chimney(b, 9.2f, -8.0f, 58.0f, 79.6f, 5.0f, 5.4f, kChimneyBrick, 0);
	b.tint = kFieldStone; // the flowers behind
	b.box(-28.0f, x0 - 0.2f, -40.0f, 30.0f, -0.2f, 8.4f, 0.3f);
	greenery(b, { -25.2f, -39.4f, 8.0f }, { -25.2f, 29.4f, 8.0f }, 6.0f, 6.4f, 64);

	teamBand(b, rect(x0 - 3.6f, x1 + 3.6f, y0 - 1.6f, y1 + 0.6f), 44.2f, 1.9f, 2.0f);
	coils(b, { { 26.0f, y0, 47.4f }, { 26.0f, y1, 47.4f } });
	coils(b, { { -26.0f, y1, 47.4f }, { -26.0f, y0, 47.4f } });
	coils(b, { { 9.0f, 45.0f, 0.2f }, { 24.0f, 38.0f, 0.2f } });
	coils(b, { { 14.0f, y0 - 4.0f, 0.2f }, { 24.0f, y0 - 4.0f, 0.2f } });
	sandbags(b, { x1 + 2.8f, -44.0f, 0.0f }, { x1 + 2.8f, 28.0f, 0.0f });
	flagOfTheirs(b, { -0.85f, -40.5f, 66.2f });
}

// A long cottage of golden oak, one storey high under a great red roof with two rows of dormers, a balcony in each gable, an outhouse along one side.
void cottage(Builder &b)
{
	begin(b);
	b.gives(36.0f, 16.0f, 20.0f);
	b.gives(-34.0f, -14.0f, 20.0f);
	b.gives(0.0f, 20.0f, 15.0f);
	const float x0 = -40.0f, x1 = 40.0f, y0 = -22.6f, y1 = 22.6f, e = 16.6f, top = 43.4f;
	const Line plan = rect(x0, x1, y0, y1);
	standing(b, plan, -0.3f, e, kLimewash);
	peak(b, { x1, y0, e }, { x1, y1, e }, { x1, 0.0f, top }, kLimewash);
	peak(b, { x0, y1, e }, { x0, y0, e }, { x0, 0.0f, top }, kLimewash);
	const Line fall = { { 19.2f, 22.4f }, { 25.6f, 27.4f } };
	const float rise = 22.4f / 19.2f;
	gableRoof(b, { x0 - 2.0f, 0.0f, top + 1.2f }, { x1 + 2.0f, 0.0f, top + 1.2f }, fall, fall, kBrickTiles, kHoneyOak, 1.4f);
	cornerPosts(b, x0, x1, y0, y1, -0.3f, e, 0.7f, kHoneyOak);

	const Pane leaded = { 5.6f, 6.0f, 2, 2, kPaleFrame, kCurtained, 0.6f };
	auto storey = [&](const WallSide &s, float a0, float a1, float z, int n, uint32_t lamps, uint32_t shut) {
		const float f = (a1 - a0) / static_cast<float>(n);
		b.use(kHoneyOak);
		b.plaque(s.at((a0 + a1) * 0.5f, 0.7f), s.right, kUp, a1 - a0, 1.5f, 0.6f);
		b.plaque(s.at((a0 + a1) * 0.5f, z - 1.2f), s.right, kUp, a1 - a0, 1.6f, 0.6f);
		b.plaque(s.at((a0 + a1) * 0.5f, 3.0f), s.right, kUp, a1 - a0, 0.7f, 0.4f);
		repeat(b, s.right * f, n - 1);
		b.plaque(s.at(a0 + f, z * 0.5f), s.right, kUp, 1.4f, z, 0.6f);
		repeat(b, s.right * f, n);
		const float m = a0 + f * 0.5f;
		for (float k : { -1.0f, 1.0f })
		{
			stick(b, s.at(m + k * 3.5f, 3.2f), s.at(m + k * 3.5f, z - 5.6f), s.out(), 0.8f, 0.45f);
			stick(b, s.at(m + k * 3.4f, z - 6.2f), s.at(m + k * (f * 0.5f - 0.8f), z - 2.0f), s.out(), 0.9f, 0.4f);
			brace(b, s.at(m + k * 5.0f, 3.2f, 0.3f), s.at(m + k * (f * 0.5f - 0.6f), 1.4f, 0.3f), s.out(), 0.7f);
		}
		stick(b, s.at(m, z - 5.4f), s.at(m, z - 2.0f), s.out(), 0.8f, 0.4f);
		Spots at;
		for (int i = 0; i < n; ++i)
			at.push_back({ m + f * static_cast<float>(i), 6.8f });
		glaze(b, s, at, leaded, lamps, lamps << 1, kLace);
		nailed(b, s, at, 5.6f, 6.0f, shut);
	};
	for (Facing f : { Left, Right })
	{
		const WallSide s = sideOf(f, x0, x1, y0, y1);
		if (f == Left)
			storey(s, 0.0f, 80.0f, e, 6, 0x15u, 0x2au);
		else
			storey(s, 41.0f, 80.0f, e, 3, 0x1u, 0x4u);
		dormers(b, s, -4.2f, { { 16.0f, 22.9f }, { 31.6f, 22.9f }, { 48.0f, 22.9f }, { 64.4f, 22.9f } }, { 7.4f, 6.6f, rise, 0.42f, 0.0f, { 4.2f, 3.6f, 2, 1, kPaleFrame, kPane, 0.0f } }, kLimewash, kHoneyOak, kBrickTiles, 0x5u, 0xau);
		dormers(b, s, -12.8f, { { 28.8f, 33.0f }, { 40.2f, 33.0f }, { 51.4f, 33.0f } }, { 5.2f, 4.8f, rise, 0.42f, 0.0f, { 2.8f, 2.6f, 1, 1, kPaleFrame, kPane, 0.0f } }, kLimewash, kHoneyOak, kBrickTiles, 0x2u);
		flowerBoxes(b, movedOut(s, -4.2f), { { 16.0f, 23.9f }, { 31.6f, 23.9f }, { 48.0f, 23.9f }, { 64.4f, 23.9f } }, 5.2f, kOak, 0.9f);
	}
	for (Facing f : { Front, Back })
	{
		const WallSide s = sideOf(f, x0, x1, y0, y1);
		const float m = s.width * 0.5f;
		storey(s, 0.0f, s.width, e, 4, f == Front ? 0x9u : 0x6u, 0x2u);
		gableFraming(b, s, 0.0f, s.width, e, top, { 19.4f, 30.8f, 36.4f }, { m - 4.4f, m + 4.4f, m - 11.4f, m + 11.4f }, kHoneyOak, 1.0f, 0.5f);
		sticks(b, s, { { m - 11.0f, 20.0f, m - 16.0f, 24.0f }, { m + 11.0f, 20.0f, m + 16.0f, 24.0f }, { m - 4.6f, 31.0f, m - 2.6f, 36.0f }, { m + 4.6f, 31.0f, m + 2.6f, 36.0f }, { m, 36.6f, m, 41.8f } }, kHoneyOak);
		const Spots wings = { { m - 7.9f, 25.6f }, { m + 7.9f, 25.6f } };
		glaze(b, s, wings, { 3.8f, 4.8f, 1, 1, kPaleFrame, kCurtained, 0.0f }, f == Front ? 0x1u : 0x2u);
		flowerBoxes(b, s, { { m - 7.9f, 22.8f }, { m + 7.9f, 22.8f } }, 4.8f, kOak, 1.0f);
		glaze(b, s, { { m, 33.6f } }, { 3.6f, 3.6f, 1, 1, kPaleFrame, kCurtained, 0.0f }, f == Front ? 0u : 1u);
		flowerBoxes(b, s, { { m, 31.4f } }, 4.6f, kOak, 1.0f);
		glassDoor(b, s, m, 19.6f, 6.2f, 9.4f, kPaleFrame, kHoneyOak);
		nailed(b, s, wings, 3.8f, 4.8f, 0x2u);
		balcony(b, s, m - 7.8f, m + 7.8f, 19.4f, 3.4f, 4.8f, { 0.40f, 0.27f, 0.12f, 0.82f, 0.0f, Wood });
		flowerBoxes(b, movedOut(s, 3.0f), { { m, 24.4f } }, 14.0f, kOak, 0.9f);
	}
	{
		// The outhouse, its roof running on from the great one.
		const float a = -36.0f, c = -0.8f, y = -33.6f, z = 11.6f;
		const Line shed = rect(a, c, y, y0);
		standing(b, shed, -0.3f, z, kLimewash);
		b.tint = kLimewash;
		++b.shape;
		b.face({ { c, y, z - 0.1f }, { c, y0, z - 0.1f }, { c, y0, e } });
		b.face({ { a, y0, z - 0.1f }, { a, y, z - 0.1f }, { a, y0, e } });
		slope(b, { { a - 1.0f, y - 2.4f, z - 1.2f }, { c + 1.0f, y - 2.4f, z - 1.2f }, { c + 1.0f, y0 - 2.4f, e + 0.3f }, { a - 1.0f, y0 - 2.4f, e + 0.3f } }, kBrickTiles, kHoneyOak);
		storey(sideOf(Right, a, c, y, y0), 0.0f, c - a, z, 3, 0x1u, 0x2u);
		cornerPosts(b, a, c, y, y0, -0.3f, z, 0.7f, kHoneyOak);
		const WallSide back = sideOf(Back, a, c, y, y0), front = sideOf(Front, a, c, y, y0);
		panelDoor(b, back, 5.6f, 0.2f, 4.4f, 9.0f, kOak, kHoneyOak);
		framing(b, front, 0.6f, 10.6f, 2.8f, 11.0f, "xx", kHoneyOak);
	}

	teamBand(b, rect(x0 - 1.6f, x1 + 1.6f, y0 - 2.2f, y1 + 2.2f), 15.2f, 1.9f, 2.2f);
	coils(b, { { -23.0f, 16.6f, 27.7f }, { 22.0f, 16.6f, 27.7f } });
	coils(b, { { -23.0f, -16.6f, 27.7f }, { 22.0f, -16.6f, 27.7f } });
	coils(b, { { 33.2f, 26.7f, 0.2f }, { 18.2f, 26.7f, 0.2f } });
	coils(b, { { 1.8f, -27.0f, 0.2f }, { 35.2f, -27.0f, 0.2f } });
	sandbags(b, { 42.6f, -16.0f, 0.0f }, { 42.6f, 16.0f, 0.0f });
	sandbags(b, { -42.6f, -16.0f, 0.0f }, { -42.6f, 16.0f, 0.0f });
	sandbags(b, { -15.0f, 26.4f, 0.0f }, { 17.0f, 26.4f, 0.0f });
	sandbags(b, { -35.0f, -37.2f, 0.0f }, { -3.0f, -37.2f, 0.0f });
	flagOfTheirs(b, { -0.05f, -1.2f, 37.8f });
}

// Two town houses side by side: ochre with shutters and carved gables, and a taller white one with painted garlands over a rose foot, under brown roofs.
void townHouses(Builder &b)
{
	begin(b);
	b.gives(20.0f, -12.0f, 17.0f);
	b.gives(-20.0f, 14.0f, 17.0f);
	b.gives(4.0f, 18.0f, 13.0f);
	const Cover brown = { { 0.40f, 0.275f, 0.185f, 0.8f, 0.0f, Tiles }, 3.0f, 0.4f };
	const Tint ochre = { 0.70f, 0.58f, 0.375f, 0.88f, 0.0f, Plaster }, white = { 0.78f, 0.735f, 0.715f, 0.88f, 0.0f, Plaster }, rose = { 0.58f, 0.385f, 0.345f, 0.9f, 0.0f, Plaster }, sand = { 0.52f, 0.41f, 0.25f, 0.8f, 0.0f, Plaster }, grey = { 0.40f, 0.39f, 0.345f, 0.88f, 0.0f, Concrete }, leaf = { 0.45f, 0.33f, 0.19f, 0.7f, 0.0f, Plaster }, red = { 0.40f, 0.115f, 0.07f, 0.65f, 0.0f, Wood };
	const float m = 0.6f, x1 = 22.2f, x0 = -21.8f;
	{
		const float y0 = -14.4f, y1 = 17.6f, e = 38.4f, top = 60.0f, mid = 1.6f;
		const Line plan = rect(m, x1, y0, y1);
		standing(b, plan, -0.3f, e, ochre);
		quoins(b, { x1, y0, 0.0f }, kAft, kLeft, e, grey);
		quoins(b, { x1, y1, 0.0f }, kAft, kRight, e, grey);
		quoins(b, { m, y1, 0.0f }, kFore, kRight, e, grey);
		quoins(b, { m, y0, 0.0f }, kFore, kLeft, e, grey);
		auto ring = [&](float xa, float xb, float ya, float yb, float z) { return Ring{ { xa, ya, z }, { xb, ya, z }, { xb, yb, z }, { xa, yb, z } }; };
		hippedRoof(b, { ring(m, x1 + 2.2f, y0 - 2.0f, y1 + 2.0f, 37.6f), ring(m, x1 - 0.6f, y0 + 0.8f, y1 - 0.8f, 41.0f), { { m, mid, top }, { 12.4f, mid, top }, { 12.4f, mid, top }, { m, mid, top } } }, brown);
		const float rise = (top - 41.0f) / (y1 - 0.8f - mid);
		const WallSide front = { { x1, y0, 0.0f }, kOnFront, y1 - y0 };
		const Pane pane = { 3.3f, 5.8f, 1, 2, kPaleFrame, kCurtained, 0.5f };
		const Spots grid4 = grid({ 4.4f, 12.2f, 20.0f, 27.8f }, { 13.0f, 22.6f, 32.4f });
		glaze(b, front, grid4, pane, 0x5a9u, 0x246u, kLace);
		shutters(b, front, grid4, 3.3f, 5.8f, leaf);
		nailed(b, front, grid4, 3.3f, 5.8f, 0xa14u);
		dormers(b, front, -3.6f, { { 24.0f, 43.8f }, { 15.8f, 43.8f }, { 7.6f, 43.8f } }, { 3.8f, 4.0f, 1.58f, 0.0f, 1.6f, { 2.2f, 2.8f, 1, 1, kPaleFrame, kPane, 0.0f } }, ochre, sand, brown, 0x5u);
		for (Facing f : { Left, Right })
		{
			const WallSide s = sideOf(f, m, x1, y0, y1);
			const float w = s.width, c = w * 0.5f;
			const Spots six = grid({ c - 6.4f, c, c + 6.4f }, { 19.8f, 29.8f });
			glaze(b, s, six, { 3.0f, 5.6f, 1, 2, kPaleFrame, kCurtained, 0.5f }, f == Left ? 0x19u : 0x26u, 0x4u, kLace);
			shutters(b, s, six, 3.0f, 5.6f, leaf);
			nailed(b, s, six, 3.0f, 5.6f, 0x22u);
			glaze(b, s, { { c - 6.8f, 6.8f }, { c + 6.8f, 6.8f } }, { 3.0f, 3.2f, 1, 1, sand, kCurtained, 0.6f }, 0x1u);
			b.tint = sand; // the door between two pillars, a carved head over it
			for (float k : { -1.0f, 1.0f })
				b.plaque(s.at(c + k * 2.6f, 4.4f), s.right, kUp, 1.2f, 8.8f, 1.1f, 0.2f);
			b.plaque(s.at(c, 9.4f), s.right, kUp, { { -4.0f, -0.8f }, { 4.0f, -0.8f }, { 4.0f, 0.0f }, { 2.0f, 2.2f }, { 0.0f, 3.0f }, { -2.0f, 2.2f }, { -4.0f, 0.0f } }, 1.6f, 0.3f);
			b.tint = leaf;
			b.plaque(s.at(c, 10.4f, 1.6f), s.right, kUp, { { -2.2f, -0.6f }, { 2.2f, -0.6f }, { 1.0f, 1.0f }, { -1.0f, 1.0f } }, 0.25f);
			b.tint = red;
			b.plaque(s.at(c, 4.1f), s.right, kUp, 4.0f, 8.2f, 0.35f);
			b.tint = kPane;
			sheet(b, s.at(c, 6.4f, 0.38f), s.right, kUp, 1.4f, 2.0f);
			b.tint = { 0.34f, 0.17f, 0.08f, 0.7f, 0.0f, Plaster }; // a shield under the eaves
			b.plaque(s.at(c, 35.0f), s.right, kUp, { { -1.8f, -0.6f }, { 0.0f, -1.6f }, { 1.8f, -0.6f }, { 1.5f, 1.2f }, { -1.5f, 1.2f } }, 0.5f, 0.15f);
			// The carved gable, its sides swept in, a round eye under the peak.
			const Line gable = { { -8.4f, 0.0f }, { 8.4f, 0.0f }, { 5.6f, 2.0f }, { 4.4f, 4.4f }, { 3.8f, 7.4f }, { 3.8f, 10.0f }, { 4.6f, 10.4f }, { 2.0f, 10.6f }, { 0.0f, 14.0f }, { -2.0f, 10.6f }, { -4.6f, 10.4f }, { -3.8f, 10.0f }, { -3.8f, 7.4f }, { -4.4f, 4.4f }, { -5.6f, 2.0f } };
			WallSide g = movedOut(s, -0.6f);
			const V3 o = g.at(c, 39.6f), out = s.out(), r = s.right;
			b.tint = ochre;
			b.plaque(o, r, kUp, gable, 0.6f);
			++b.shape;
			for (float k : { -1.0f, 1.0f }) // its flanks, back into the roof
			{
				const V3 lo = o + r * (3.8f * k), hi = lo + kUp * 10.0f, back = out * -8.6f;
				if (k > 0.0f)
					b.face({ lo, lo + back, hi + back, hi });
				else
					b.face({ lo + back, lo, hi, hi + back });
			}
			const V3 crown = o + kUp * 14.6f + out * 1.0f, deep = out * -13.6f, low = kUp * -4.4f;
			slope(b, { crown - r * 5.4f + low + deep, crown - r * 5.4f + low, crown, crown + deep }, brown, sand, 0.5f);
			slope(b, { crown + r * 5.4f + low, crown + r * 5.4f + low + deep, crown + deep, crown }, brown, sand, 0.5f);
			capped(b, crown + kUp * 0.2f, crown + deep + kUp * 0.2f, brown.skin, 0.9f);
			b.tint = sand;
			Line rim, eye;
			for (P2 p : around(0.0f, 9.4f, 1.7f, 10))
				rim.push_back(p);
			for (P2 p : around(0.0f, 9.4f, 1.2f, 10))
				eye.push_back(p);
			b.plaque(o + out * 0.6f, r, kUp, rim, 0.3f);
			b.tint = kBore;
			shape(b, o + out * 0.93f, r, eye);
			b.tint = sand;
			b.plaque(o + out * 0.6f + kUp * 7.2f, r, kUp, 7.8f, 0.5f, 0.35f);
			const WallSide gs = movedOut(g, 0.6f);
			glaze(b, gs, { { c, 43.4f } }, { 2.8f, 4.4f, 1, 2, kPaleFrame, kCurtained, 0.4f }, f == Left ? 1u : 0u);
			shutters(b, gs, { { c, 43.4f } }, 2.8f, 4.4f, leaf);
			dormers(b, s, -8.2f, { { f == Left ? x1 - 4.0f : 4.0f - m, 52.4f } }, { 3.6f, 3.4f, rise, 0.0f, 1.8f, { 2.2f, 2.4f, 1, 1, kPaleFrame, kPane, 0.0f } }, ochre, sand, brown, 0x1u);
		}
	}
	{
		const float y0 = -13.4f, y1 = 17.8f, e = 48.6f, top = 63.4f, mid = 2.6f;
		const Line plan = rect(x0, m, y0, y1);
		standing(b, plan, -0.3f, e, white);
		footing(b, rect(x0, m - 0.2f, y0, y1), 8.4f, rose, 0.35f);
		b.tint = { 0.46f, 0.21f, 0.16f, 0.8f, 0.0f, Plaster };
		b.loft({ flat(grown(plan, 0.3f), 8.1f), flat(grown(plan, 0.6f), 8.2f), flat(grown(plan, 0.6f), 8.8f), flat(grown(plan, 0.0f), 8.9f) }, false, false);
		auto ring = [&](float xa, float ya, float yb, float z) { return Ring{ { xa, ya, z }, { m, ya, z }, { m, yb, z }, { xa, yb, z } }; };
		hippedRoof(b, { ring(x0 - 1.2f, y0 - 1.8f, y1 + 1.8f, 48.0f), ring(x0 - 0.2f, y0 + 0.8f, y1 - 0.8f, 50.6f), { { x0 + 5.0f, mid, top }, { m, mid, top }, { m, mid, top }, { x0 + 5.0f, mid, top } } }, brown);
		peak(b, { m, y0 + 0.8f, 50.0f }, { m, y1 - 0.8f, 50.0f }, { m, mid, top - 0.4f }, white);
		const float rise = (top - 50.6f) / (y1 - 0.8f - mid);
		const Tint garland = { 0.42f, 0.22f, 0.17f, 0.8f, 0.0f, Plaster }, gold = { 0.62f, 0.46f, 0.16f, 0.8f, 0.0f, Plaster }, dark = { 0.24f, 0.10f, 0.08f, 0.75f, 0.0f, Plaster };
		for (Facing f : { Back, Left, Right })
		{
			const WallSide s = sideOf(f, x0, m, y0, y1);
			const Spots at = f == Back ? grid({ 4.0f, 11.6f, 19.4f, 27.2f }, { 16.0f, 28.0f, 39.8f }) : grid({ 3.8f, 11.0f, 18.2f }, { 16.0f, 28.0f, 39.8f });
			archWindows(b, s, at, 3.5f, 6.0f, garland, kCurtained, 1, 2, f == Back ? 0xa53u : f == Left ? 0x0d2u : 0x12cu, 0.8f, 0.55f);
			put(b, s, at);
			const V3 o = s.at(at[0].x, at[0].y);
			b.tint = dark; // a hood, and a sill
			b.plaque(o + kUp * 6.9f, s.right, kUp, { { -2.6f, -0.5f }, { 2.6f, -0.5f }, { 1.4f, 0.4f }, { 0.0f, 0.9f }, { -1.4f, 0.4f } }, 0.7f);
			b.plaque(o - kUp * 0.7f, s.right, kUp, 5.6f, 0.8f, 0.9f);
			b.tint = gold; // what is painted round them
			for (float k : { -1.0f, 1.0f })
			{
				sheet(b, o + s.right * (k * 2.0f) + kUp * 8.5f + s.out() * 0.05f, unit(s.right + kUp * (k * -0.4f)), unit(kUp + s.right * (k * 0.4f)), 2.2f, 0.45f);
				sheet(b, o + s.right * (k * 1.3f) - kUp * 1.9f + s.out() * 0.05f, unit(s.right + kUp * (k * 0.4f)), unit(kUp - s.right * (k * 0.4f)), 2.2f, 0.45f);
			}
			b.tint = garland;
			sheet(b, o + kUp * 8.9f + s.out() * 0.06f, unit(s.right + kUp), unit(kUp - s.right), 0.8f, 0.8f);
			sheet(b, o - kUp * 2.3f + s.out() * 0.06f, unit(s.right + kUp), unit(kUp - s.right), 0.7f, 0.7f);
			b.use(dark);
			Spots middles = at;
			for (P2 &p : middles)
				p.y += 3.0f;
			nailed(b, s, middles, 3.5f, 6.0f, f == Back ? 0x12cu : 0x0a1u);
			if (f == Back)
				continue;
			dormers(b, s, -3.0f, { { f == Left ? 6.0f : 16.6f, 51.4f }, { f == Left ? 17.4f : 5.2f, 51.4f } }, { 4.4f, 4.2f, rise, 0.0f, 2.4f, { 2.6f, 3.0f, 1, 0, kPaleFrame, kPane, 0.0f } }, white, dark, brown, f == Left ? 0x1u : 0x2u);
			dormers(b, s, -9.0f, { { 11.4f, 56.6f } }, { 2.6f, 2.4f, rise, 0.0f, 1.3f, { 1.5f, 1.5f, 1, 0, kPaleFrame, kPane, 0.0f } }, white, dark, brown, 0u);
		}
		archDoors(b, sideOf(Right, x0, m, y0, y1), { { 4.2f, 0.2f }, { 11.4f, 0.2f }, { 18.6f, 0.2f } }, 4.8f, 10.2f, red, { 0.60f, 0.44f, 0.39f, 0.88f, 0.0f, Concrete }, -1.0f, 0.9f);
	}

	teamBand(b, rect(m - 0.4f, x1 + 1.6f, -16.0f, 19.2f), 36.4f, 1.9f, 1.6f);
	teamBand(b, rect(x0 - 0.8f, m, -14.8f, 19.2f), 46.8f, 1.9f, 1.6f);
	coils(b, { { 20.0f, 21.0f, 38.0f }, { 5.0f, 21.0f, 38.0f } });
	coils(b, { { x0, -13.0f, 48.6f }, { x0, 18.0f, 48.6f } });
	coils(b, { { 5.0f, -16.6f, 38.2f }, { 20.0f, -16.6f, 38.2f } });
	coils(b, { { 18.0f, -18.6f, 0.2f }, { 3.0f, -18.6f, 0.2f } });
	sandbags(b, { x1 + 2.0f, -13.0f, 0.0f }, { x1 + 2.0f, 17.0f, 0.0f });
	sandbags(b, { x0 - 2.0f, -13.0f, 0.0f }, { x0 - 2.0f, 17.0f, 0.0f });
	sandbags(b, { -21.0f, 20.6f, 0.0f }, { -2.0f, 20.6f, 0.0f });
	flagOfTheirs(b, { -12.4f, 2.65f, 56.7f });
}

// A tower of black and white timber, each storey a little broader than the one below, and against it an hotel in yellow, both under dark red tiles.
void timberTower(Builder &b)
{
	begin(b);
	b.gives(27.0f, 15.0f, 17.0f);
	b.gives(-21.0f, -12.0f, 17.0f);
	b.gives(2.0f, 16.0f, 13.0f);
	const Cover wine = { { 0.36f, 0.205f, 0.21f, 0.78f, 0.0f, Tiles }, 3.0f, 0.4f };
	const Tint black = { 0.10f, 0.075f, 0.055f, 0.85f, 0.0f, Wood }, yellow = { 0.72f, 0.60f, 0.36f, 0.88f, 0.0f, Plaster }, stone = { 0.55f, 0.55f, 0.52f, 0.85f, 0.0f, Plaster };
	{
		const float z[5] = { -0.3f, 11.2f, 22.4f, 33.6f, 44.4f }, grow[4] = { 0.0f, 0.5f, 1.0f, 2.2f };
		for (int i = 0; i < 4; ++i)
		{
			const float g = grow[i], x0 = 10.6f - (i == 3 ? 0.6f : 0.0f), x1 = 27.4f + g, y0 = -16.4f - g, y1 = 16.4f + g, lo = z[i], hi = z[i + 1];
			const Line plan = rect(x0, x1, y0, y1);
			b.tint = black;
			if (i > 0)
				b.loft({ flat(rect(x0, x1 - g + grow[i - 1], y0 + g - grow[i - 1], y1 - g + grow[i - 1]), lo - 1.0f), flat(plan, lo + 0.1f) }, false, false);
			standing(b, plan, lo, hi, kLimewash);
			for (Facing f : { Front, Left, Right, Back })
			{
				if (f == Back && i < 3)
					continue;
				const WallSide s = sideOf(f, x0, x1, y0, y1);
				const float w = s.width, wz = lo + 6.8f;
				b.use(black);
				for (float h : { lo + 0.6f, lo + 3.4f, hi - 0.5f })
					b.plaque(s.at(w * 0.5f, h), s.right, kUp, w, h == lo + 3.4f ? 0.55f : 0.95f, 0.45f);
				const int n = f == Front || f == Back ? 4 : 2;
				const float bay = w / static_cast<float>(n);
				repeat(b, s.right * bay, n + 1);
				b.plaque(s.at(0.0f, (lo + hi) * 0.5f), s.right, kUp, 1.0f, hi - lo, 0.5f);
				repeat(b, s.right * bay, n);
				for (float k : { 0.23f, 0.77f }) // narrow fields beside each window
					b.plaque(s.at(bay * k, (lo + hi) * 0.5f + 1.6f), s.right, kUp, 0.55f, hi - lo - 4.4f, 0.4f);
				b.plaque(s.at(bay * 0.11f, wz), s.right, kUp, bay * 0.22f, 0.5f, 0.4f);
				b.plaque(s.at(bay * 0.89f, wz), s.right, kUp, bay * 0.22f, 0.5f, 0.4f);
				b.plaque(s.at(bay * 0.5f, lo + 2.0f), s.right, kUp, 0.55f, 2.6f, 0.4f);
				b.use(black);
				Spots at;
				for (int k = 0; k < n; ++k)
					at.push_back({ bay * (static_cast<float>(k) + 0.5f), wz });
				if (i == 0 && f == Right)
					at.pop_back();
				glaze(b, s, at, { bay * 0.44f, 5.0f, 1, 2, kPaleFrame, kCurtained, 0.0f }, (0x1d2bu >> (i * 3 + static_cast<int>(f))) & 15u, 0x5u, kLace);
				nailed(b, s, at, bay * 0.44f, 5.0f, (0x2a54u >> (i * 2 + static_cast<int>(f))) & 15u);
			}
		}
		const float y = 19.8f, e = 43.4f, top = 59.6f;
		auto ring = [&](float xa, float xb, float yy, float h) { return Ring{ { xa, -yy, h }, { xb, -yy, h }, { xb, yy, h }, { xa, yy, h } }; };
		hippedRoof(b, { ring(9.0f, 30.4f, y, e), ring(10.4f, 28.8f, 16.8f, e + 2.0f), { { 14.4f, 0.0f, top }, { 24.8f, 0.0f, top }, { 24.8f, 0.0f, top }, { 14.4f, 0.0f, top } } }, wine, true, true, black);
		const float rise = (top - e - 2.0f) / 16.8f;
		for (Facing f : { Left, Right })
		{
			const WallSide s = sideOf(f, 10.0f, 29.0f, -15.6f, 15.6f);
			dormers(b, s, 0.0f, { { f == Left ? 4.4f : 14.6f, e + 3.0f }, { f == Left ? 13.8f : 5.2f, e + 3.0f } }, { 5.0f, 3.6f, rise, 0.30f, 0.0f, { 3.8f, 2.0f, 2, 0, kPaleFrame, kPane, 0.0f } }, kLimewash, black, wine, f == Left ? 0x1u : 0x2u);
		}
		const WallSide right = sideOf(Right, 10.6f, 27.4f, -16.4f, 16.4f); // its door, in a white surround
		archDoors(b, right, { { 12.8f, 0.0f } }, 4.0f, 9.0f, { 0.33f, 0.13f, 0.08f, 0.7f, 0.0f, Wood }, stone, 1.2f, 1.1f);
	}
	{
		const float x0 = -22.6f, x1 = 10.6f, y0 = -14.6f, y1 = 14.6f, e = 33.4f, top = 49.4f;
		const Line plan = rect(x0, x1, y0, y1);
		standing(b, plan, -0.3f, e, yellow);
		b.tint = { 0.27f, 0.205f, 0.12f, 0.85f, 0.0f, Concrete };
		b.loft({ flat(plan, 10.0f), flat(grown(plan, 0.5f), 10.1f), flat(grown(plan, 0.5f), 10.7f), flat(plan, 10.8f) }, false, false);
		auto ring = [&](float xa, float y, float h) { return Ring{ { xa, -y, h }, { x1, -y, h }, { x1, y, h }, { xa, y, h } }; };
		hippedRoof(b, { ring(x0 - 2.8f, 17.6f, e - 0.8f), ring(x0 - 0.4f, 14.8f, e + 1.6f), { { x0 + 7.4f, 0.0f, top }, { x1, 0.0f, top }, { x1, 0.0f, top }, { x0 + 7.4f, 0.0f, top } } }, wine);
		const float rise = (top - e - 1.6f) / 14.8f;
		for (Facing f : { Back, Left, Right })
		{
			const WallSide s = sideOf(f, x0, x1, y0, y1);
			const float w = s.width;
			const Spots rows = f == Back ? grid({ 5.4f, 14.6f, 23.8f }, { 14.6f, 22.4f, 30.0f }) : grid({ 3.6f, 8.2f, 12.8f, w - 12.8f, w - 8.2f, w - 3.6f }, { 14.6f, 22.4f, 29.6f });
			const Pane pane = { 2.7f, 4.6f, 1, 1, stone, kCurtained, 0.6f };
			glaze(b, s, rows, pane, f == Left ? 0x1a5c9u : f == Right ? 0x0b352u : 0x0a5u, 0x12492u, kLace);
			nailed(b, s, rows, 2.7f, 4.6f, f == Left ? 0x04124u : f == Right ? 0x20089u : 0x112u);
			Spots low = f == Back ? Spots{ { 5.4f, 5.4f }, { 14.6f, 5.4f }, { 23.8f, 5.4f } } : Spots{ { 5.0f, 5.4f }, { 12.4f, 5.4f }, { w - 12.4f, 5.4f }, { w - 5.0f, 5.4f } };
			glaze(b, s, low, { 2.7f, 5.0f, 1, 1, stone, kCurtained, 0.6f }, 0x5u);
			if (f == Back)
				continue;
			dormers(b, s, -2.0f, { { f == Left ? 9.6f : 7.4f, e + 4.0f }, { f == Left ? 25.0f : 22.8f, e + 4.0f } }, { 5.6f, 4.4f, rise, 0.0f, 3.0f, { 3.8f, 3.6f, 1, 0, kPaleFrame, kCurtained, 0.0f } }, yellow, black, wine, f == Left ? 0x2u : 0x1u, 0x1u);
		}
		const WallSide right = sideOf(Right, x0, x1, y0, y1);
		archDoors(b, right, { { 16.6f, 0.0f } }, 4.0f, 9.0f, { 0.075f, 0.12f, 0.115f, 0.7f, 0.0f, Plaster }, stone, 1.0f, 1.1f);
		b.tint = { 0.155f, 0.11f, 0.07f, 0.7f, 0.0f, Plaster };
		writing(b, right.at(16.6f, 18.5f, 0.1f), right.right, kUp, 24.0f, 2.6f, "HTFOXCWHT");
		b.starOn(right.at(16.6f, 26.0f), right.right, kUp, 1.8f, 0.4f);
	}

	teamBand(b, rect(10.0f, 29.4f, -18.6f, 18.6f), 42.0f, 1.9f, 2.0f);
	teamBand(b, rect(-24.4f, 10.0f, -16.4f, 16.4f), 31.4f, 1.9f, 1.8f);
	coils(b, { { 9.0f, 18.4f, 33.6f }, { -23.0f, 18.4f, 33.6f } });
	coils(b, { { -23.0f, -18.4f, 33.6f }, { 9.0f, -18.4f, 33.6f } });
	coils(b, { { 28.0f, 20.0f, 44.0f }, { 12.0f, 20.0f, 44.0f } });
	coils(b, { { 26.0f, 18.4f, 0.2f }, { 12.0f, 18.4f, 0.2f } });
	sandbags(b, { 30.2f, -16.0f, 0.0f }, { 30.2f, 16.0f, 0.0f });
	sandbags(b, { -25.0f, -15.0f, 0.0f }, { -25.0f, 15.0f, 0.0f });
	sandbags(b, { -22.0f, 17.0f, 0.0f }, { 9.0f, 17.0f, 0.0f });
	sandbags(b, { -22.0f, -17.0f, 0.0f }, { -10.0f, -17.0f, 0.0f });
	flagOfTheirs(b, { 18.55f, 0.0f, 52.9f });
}

// A pub: a foot of blue-grey field stone, a jettied storey of timber, a red roof cut off flat, two broad chimneys, a painted sign on each side.
void pub(Builder &b)
{
	begin(b);
	b.gives(28.0f, 14.0f, 17.0f);
	b.gives(-18.0f, -14.0f, 17.0f);
	b.gives(4.0f, -20.0f, 13.0f);
	const float x0 = -20.0f, x1 = 29.0f, y0 = -20.0f, y1 = 20.0f, e = 20.8f, z = 34.4f;
	const Tint rubble = { 0.46f, 0.475f, 0.51f, 0.9f, 0.0f, Stone, 0.66f, 0.66f, 0.66f }, black = { 0.135f, 0.095f, 0.065f, 0.85f, 0.0f, Wood };
	const Line foot = rect(x0 + 0.6f, x1 - 1.6f, y0 + 1.4f, y1 - 1.4f), plan = rect(x0, x1, y0, y1);
	standing(b, foot, -0.3f, 10.8f, rubble);
	b.tint = black;
	b.loft({ flat(foot, 9.6f), flat(plan, 10.6f) }, false, false);
	standing(b, plan, 10.5f, e, kLimewash);
	const Ring eaves = rectAt(x0 - 1.6f, x1 + 2.6f, y0 - 3.0f, y1 + 3.0f, e - 0.4f), deck = rectAt(x0 - 1.6f, 21.6f, -9.8f, 9.8f, z);
	for (size_t i = 0; i < 3u; ++i)
		slope(b, { eaves[i], eaves[i + 1u], deck[i + 1u], deck[i] }, kBrickTiles, black);
	for (size_t i : { 1u, 2u })
		capped(b, eaves[i] + kUp * 0.3f, deck[i] + kUp * 0.3f, kBrickTiles.skin, 0.95f);
	// Behind it ends in a gable, white between black timbers.
	b.tint = kLimewash;
	++b.shape;
	b.face({ { x0, y1, e - 0.2f }, { x0, y0, e - 0.2f }, { x0, -9.4f, z - 0.4f }, { x0, 9.4f, z - 0.4f } });
	const WallSide back = sideOf(Back, x0, x1, y0, y1);
	sticks(b, back, { { 0.0f, e, 40.0f, e }, { 0.4f, e, 10.6f, z - 0.4f }, { 39.6f, e, 29.4f, z - 0.4f }, { 10.0f, z - 0.6f, 30.0f, z - 0.6f }, { 20.0f, e, 20.0f, z }, { 19.4f, e + 0.6f, 11.0f, z - 1.2f }, { 20.6f, e + 0.6f, 29.0f, z - 1.2f } }, black, 1.2f, 0.5f);
	b.tint = kRedOak; // the deck in its rim
	b.loft({ flat(rect(x0 - 1.4f, 21.6f, -9.8f, 9.8f), z - 0.4f), flat(rect(x0 - 1.4f, 21.6f, -9.8f, 9.8f), z + 0.7f), flat(rect(x0 - 0.4f, 20.6f, -8.8f, 8.8f), z + 0.7f), flat(rect(x0 - 0.4f, 20.6f, -8.8f, 8.8f), z) }, false, false);
	b.tint = { 0.40f, 0.375f, 0.335f, 0.95f, 0.0f, Deck };
	stripe(b, x0 - 0.4f, 20.6f, -8.8f, 8.8f, z + 0.05f);
	b.tint = { 0.27f, 0.25f, 0.225f, 0.9f, 0.0f, Deck };
	b.stamps.clear();
	for (int i = 0; i < 6; ++i)
		b.stamps.push_back({ b.part, { static_cast<float>(i / 3) * -10.4f, static_cast<float>(i % 3) * -4.8f, 0.0f } });
	b.box(13.2f, 17.0f, 5.4f, 7.6f, z, z + 0.45f, 0.15f);
	b.use(kGreyCase);
	b.box(-11.0f, -4.0f, -5.4f, 0.8f, z, z + 1.9f, 0.3f);
	b.tint = kPane;
	stripe(b, -10.2f, -4.8f, -4.6f, 0.0f, z + 1.95f);
	lit(b, { -7.5f, -2.3f, z + 1.95f }, kFore, kLeft, 5.0f, 4.2f);
	const Tint stack = { 0.45f, 0.455f, 0.44f, 0.9f, 0.0f, Brick, 0.62f, 0.62f, 0.59f };
	chimney(b, 25.2f, 4.6f, 22.0f, 38.0f, 3.6f, 7.0f, stack, 0);
	chimney(b, -17.6f, 0.4f, z - 0.4f, 41.8f, 3.6f, 7.0f, stack, 0);
	stovepipes(b, { { 17.2f, -2.4f, z }, { 17.2f, -6.4f, z } }, 3.8f, 0.85f);

	const Tint casement = { 0.17f, 0.12f, 0.085f, 0.75f, 0.0f, Plaster };
	const float rise = (z - e + 0.4f) / 13.2f;
	for (Facing f : { Front, Back })
	{
		const WallSide s = sideOf(f, x0, x1, y0, y1), g = sideOf(f, x0 + 0.6f, x1 - 1.6f, y0 + 1.4f, y1 - 1.4f);
		const Spots at = { { 5.6f, 15.4f }, { 15.2f, 15.4f }, { 24.8f, 15.4f }, { 34.4f, 15.4f } }, low = { { 6.0f, 5.6f }, { 18.6f, 5.6f }, { 31.2f, 5.6f } };
		framing(b, s, 0.0f, 40.0f, 18.2f, 20.6f, "vvvvvvvv", black, 0.9f, 0.4f, false, false);
		b.use(black);
		b.plaque(s.at(20.0f, 11.1f), s.right, kUp, 40.0f, 1.3f, 0.6f);
		b.stamps.clear();
		for (P2 p : at)
			for (float k : { -3.3f, 3.3f })
				b.stamps.push_back({ b.part, s.right * (p.x + k - 2.3f) });
		b.plaque(s.at(2.3f, 14.8f), s.right, kUp, 1.0f, 7.0f, 0.45f);
		if (f == Back) // panels between the windows
		{
			put(b, s, { { 10.4f, 15.0f }, { 20.0f, 15.0f }, { 29.6f, 15.0f } });
			b.plaque(s.at(10.4f, 15.0f), s.right, kUp, 2.8f, 7.0f, 0.3f);
		}
		b.use(black);
		glaze(b, s, at, { 4.2f, 5.0f, 1, 2, casement, kCurtained, 0.5f }, f == Front ? 0xdu : 0x6u, 0x4u, kLace);
		nailed(b, s, at, 4.2f, 5.0f, f == Front ? 0x2u : 0x9u);
		glaze(b, g, low, { 3.0f, 4.0f, 1, 1, casement, kCurtained, 0.7f }, f == Front ? 0x5u : 0x2u);
		shutters(b, g, low, 3.0f, 4.0f, { 0.31f, 0.255f, 0.19f, 0.75f, 0.0f, Plaster });
	}
	for (Facing f : { Left, Right })
	{
		const WallSide s = sideOf(f, x0, x1, y0, y1), g = sideOf(f, x0 + 0.6f, x1 - 1.6f, y0 + 1.4f, y1 - 1.4f);
		const bool mirror = f == Right;
		auto a = [&](float x) { return mirror ? x - x0 : x1 - x; };
		auto span = [&](float x) { return mirror ? x - x0 - 0.6f : x1 - 1.6f - x; };
		framing(b, s, 0.0f, 49.0f, 18.2f, 20.6f, "vvvvvvvvvv", black, 0.9f, 0.4f, false, false);
		b.use(black);
		b.plaque(s.at(24.5f, 11.1f), s.right, kUp, 49.0f, 1.3f, 0.6f);
		const Spots wide = { { a(23.6f), 15.0f }, { a(12.4f), 15.0f } }, slim = { { a(4.6f), 15.0f }, { a(-2.4f), 15.0f }, { a(-9.4f), 15.0f }, { a(-16.4f), 15.0f } };
		b.stamps.clear();
		for (float x : { 28.4f, 20.2f, 15.8f, 9.0f })
			b.stamps.push_back({ b.part, s.right * (a(x) - a(28.4f)) });
		b.plaque(s.at(a(28.4f), 14.8f), s.right, kUp, 1.0f, 7.0f, 0.45f);
		put(b, s, { { a(8.0f), 15.0f }, { a(1.1f), 15.0f }, { a(-5.9f), 15.0f }, { a(-12.9f), 15.0f }, { a(-19.2f), 15.0f } });
		b.plaque(s.at(a(8.0f), 15.0f), s.right, kUp, 2.9f, 7.2f, 0.35f);
		b.use(black);
		glaze(b, s, wide, { 4.8f, 5.2f, 1, 2, casement, kCurtained, 0.5f }, 0x1u, 0x2u, kLace);
		glaze(b, s, slim, { 3.2f, 5.0f, 1, 2, casement, kPane, 0.5f }, f == Left ? 0x9u : 0x6u);
		nailed(b, s, wide, 4.8f, 5.2f, 0x2u);
		nailed(b, s, slim, 3.2f, 5.0f, 0x5u);
		glaze(b, g, { { span(18.4f), 5.6f } }, { 3.4f, 4.0f, 1, 1, casement, kCurtained, 0.7f });
		shutters(b, g, { { span(18.4f), 5.6f } }, 3.4f, 4.0f, { 0.31f, 0.255f, 0.19f, 0.75f, 0.0f, Plaster });
		// The rear half of the ground floor is timber: rows of small white panes of plaster, then the arch of the door.
		const float l = std::min(span(8.0f), span(-18.8f)), r = std::max(span(8.0f), span(-18.8f));
		b.use(black);
		b.plaque(g.at((l + r) * 0.5f, 5.1f), g.right, kUp, r - l, 10.2f, 0.4f);
		b.tint = kLimewash;
		b.stamps.clear();
		for (int i = 0; i < 3; ++i)
			for (int k = 0; k < 5; ++k)
				b.stamps.push_back({ b.part, g.right * (span(6.8f - 4.6f * static_cast<float>(i)) - span(6.8f)) + kUp * (1.8f * static_cast<float>(k)) });
		b.plaque(g.at(span(6.8f), 1.5f, 0.35f), g.right, kUp, 1.5f, 1.4f, 0.15f);
		b.use(black);
		archDoors(b, movedOut(g, 0.35f), { { span(-10.8f), 0.0f } }, 7.6f, 9.2f, { 0.29f, 0.115f, 0.065f, 0.7f, 0.0f, Wood }, kLimewash, 2.4f, 0.8f);
		dormers(b, s, -1.6f, { { a(15.0f), 24.9f }, { a(-11.4f), 24.9f } }, { 5.0f, 5.2f, rise, 0.34f, 0.0f, { 3.8f, 3.6f, 1, 1, casement, kCurtained, 0.0f } }, kLimewash, casement, kBrickTiles, f == Left ? 0x1u : 0x2u, f == Left ? 0x2u : 0x1u);
		const Tint green = { 0.20f, 0.25f, 0.12f, 0.7f, 0.0f, Plaster };
		hungOut(b, { -6.4f, mirror ? y0 - 2.4f : y1 + 2.4f, 12.0f }, mirror ? kRight : kLeft, { 5.0f, 4.6f, green, { 0.34f, 0.32f, 0.17f, 0.7f, 0.0f, Plaster }, { 0.74f, 0.70f, 0.46f, 0.6f }, "T", Lantern, 0.3f });
	}

	teamBand(b, rect(x0 - 0.8f, x1 + 1.6f, y0 - 1.8f, y1 + 1.8f), 19.4f, 1.9f, 1.8f);
	coils(b, { { 29.0f, 22.4f, 21.4f }, { -20.0f, 22.4f, 21.4f } });
	coils(b, { { -20.0f, -22.4f, 21.4f }, { 29.0f, -22.4f, 21.4f } });
	coils(b, { { 28.0f, 21.4f, 0.2f }, { -2.0f, 21.4f, 0.2f } });
	coils(b, { { -2.0f, -21.4f, 0.2f }, { 28.0f, -21.4f, 0.2f } });
	sandbags(b, { x1 + 0.9f, -15.0f, 0.0f }, { x1 + 0.9f, 15.0f, 0.0f });
	sandbags(b, { x0 - 1.4f, -15.0f, 0.0f }, { x0 - 1.4f, 15.0f, 0.0f });
	sandbags(b, { -13.0f, 7.6f, z }, { 14.0f, 7.6f, z });
	sandbags(b, { -13.0f, -7.0f, z }, { 14.0f, -7.0f, z });
	flagOfTheirs(b, { -0.05f, 0.0f, 24.8f });
}

// A public house between two scrolled gables of stone: brown boards over sea-green ones, slate green tiles, white windows with blue shutters, a painter's sign over the door.
void boardedInn(Builder &b)
{
	begin(b);
	b.gives(15.0f, 14.0f, 15.0f);
	b.gives(-14.0f, -14.0f, 15.0f);
	b.gives(12.0f, -16.0f, 12.0f);
	const float x0 = -15.9f, x1 = 15.9f, y0 = -18.6f, y1 = 18.6f, e = 29.6f, top = 41.4f;
	const Line plan = rect(x0, x1, y0, y1);
	const Cover green = { { 0.235f, 0.29f, 0.265f, 0.75f, 0.0f, Tiles }, 3.0f, 0.4f };
	const Tint brown = { 0.33f, 0.145f, 0.075f, 0.85f, 0.0f, Wood }, sea = { 0.30f, 0.42f, 0.445f, 0.85f, 0.0f, Wood }, white = { 0.76f, 0.75f, 0.71f, 0.7f, 0.0f, Plaster }, stone = { 0.52f, 0.485f, 0.42f, 0.9f, 0.0f, Plaster }, navy = { 0.095f, 0.135f, 0.22f, 0.65f, 0.0f, Plaster }, red = { 0.45f, 0.115f, 0.04f, 0.6f, 0.0f, Wood };
	standing(b, plan, -0.3f, 10.2f, sea);
	standing(b, plan, 10.0f, e, brown);
	for (Facing f : { Front, Back }) // boards that lap
	{
		const WallSide s = sideOf(f, x0, x1, y0, y1);
		b.tint = sea;
		repeat(b, kUp * 1.6f, 6);
		b.plaque(s.at(s.width * 0.5f, 1.4f), s.right, kUp, s.width, 0.35f, 0.3f);
		b.tint = brown;
		repeat(b, kUp * 1.6f, 11);
		b.plaque(s.at(s.width * 0.5f, 11.6f), s.right, kUp, s.width, 0.35f, 0.3f);
		b.use(white);
	}
	allQuoins(b, x0, x1, y0, y1, 0.0f, 10.0f, white, 0.8f);
	for (float z : { 9.7f, 19.2f })
		ledge(b, plan, z, 1.0f, 0.5f, white);
	ledge(b, plan, e - 0.8f, 1.4f, 0.8f, white);
	slope(b, { { x1 + 0.9f, y0 + 0.6f, e - 0.2f }, { x1 + 0.9f, y1 - 0.6f, e - 0.2f }, { 0.0f, y1 - 0.6f, top }, { 0.0f, y0 + 0.6f, top } }, green);
	slope(b, { { x0 - 0.9f, y1 - 0.6f, e - 0.2f }, { x0 - 0.9f, y0 + 0.6f, e - 0.2f }, { 0.0f, y0 + 0.6f, top }, { 0.0f, y1 - 0.6f, top } }, green);
	capped(b, { 0.0f, y0 + 0.6f, top + 0.2f }, { 0.0f, y1 - 0.6f, top + 0.2f }, green.skin);
	const float rise = (top - e) / x1;

	const Pane six = { 3.4f, 4.4f, 1, 1, white, kCurtained, 0.5f };
	for (Facing f : { Left, Right })
	{
		const WallSide s = sideOf(f, x0, x1, y0, y1);
		const float m = s.width * 0.5f;
		// The gable: shoulders, a slope drawn in, an upright neck, a level top; stone along its edge.
		const Line edge = { { -16.6f, 0.0f }, { 16.6f, 0.0f }, { 16.2f, 1.9f }, { 13.4f, 3.5f }, { 6.0f, 8.4f }, { 3.4f, 14.4f }, { -3.4f, 14.4f }, { -6.0f, 8.4f }, { -13.4f, 3.5f }, { -16.2f, 1.9f } };
		const Line inner = { { -14.6f, 0.0f }, { 14.6f, 0.0f }, { 12.6f, 2.2f }, { 5.0f, 7.4f }, { 2.6f, 12.8f }, { -2.6f, 12.8f }, { -5.0f, 7.4f }, { -12.6f, 2.2f } };
		const V3 o = s.at(m, e + 0.2f, -0.9f), out = s.out();
		b.tint = stone;
		b.plaque(o, s.right, kUp, edge, 2.1f, 0.25f);
		b.plaque(o + out * 0.1f, s.right * -1.0f, kUp, edge, 0.5f);
		b.tint = brown;
		b.plaque(o + out * 2.05f, s.right, kUp, inner, 0.12f);
		b.tint = white; // scrolls on its shoulders, the round window
		for (float k : { -1.0f, 1.0f })
		{
			Line disc, eye;
			for (P2 p : around(k * 13.4f, 1.8f, 1.5f, 10))
				disc.push_back(p);
			for (P2 p : around(k * 13.4f, 1.8f, 0.6f, 8))
				eye.push_back(p);
			b.plaque(o + out * 2.1f, s.right, kUp, disc, 0.5f, 0.15f);
			b.tint = stone;
			b.plaque(o + out * 2.6f, s.right, kUp, eye, 0.25f, 0.1f);
			b.tint = white;
		}
		Line rim, pane;
		for (P2 p : around(0.0f, 9.6f, 2.6f, 14))
			rim.push_back(p);
		for (P2 p : around(0.0f, 9.6f, 1.7f, 14))
			pane.push_back(p);
		b.tint = stone;
		b.plaque(o + out * 2.1f, s.right, kUp, rim, 0.35f, 0.1f);
		b.tint = white;
		Line mid;
		for (P2 p : around(0.0f, 9.6f, 2.05f, 14))
			mid.push_back(p);
		b.plaque(o + out * 2.4f, s.right, kUp, mid, 0.15f);
		b.tint = kPane;
		shape(b, o + out * 2.58f, s.right, pane);
		shining(b, { 1.0f, 0.86f, 0.52f }, [&] { shape(b, o + out * 2.62f, s.right, pane); });
		b.tint = white;
		b.plaque(o + out * 2.6f + kUp * 9.6f, s.right, kUp, 0.35f, 3.4f, 0.1f);
		b.plaque(o + out * 2.6f + kUp * 9.6f, s.right, kUp, 3.4f, 0.35f, 0.1f);
		const WallSide g = movedOut(s, 1.25f);
		glaze(b, g, { { m - 6.3f, e + 3.2f }, { m, e + 3.2f }, { m + 6.3f, e + 3.2f } }, { 2.6f, 3.4f, 1, 1, white, kCurtained, 0.4f }, f == Left ? 0x4u : 0x3u);
		const std::vector<float> five = { m - 12.2f, m - 6.4f, m, m + 6.4f, m + 12.2f };
		const Spots upper = grid(five, { 24.2f }), lower = grid(five, { 14.8f });
		glaze(b, s, upper, { 2.8f, 4.0f, 1, 1, white, kCurtained, 0.5f }, f == Left ? 0x15u : 0x0au, 0x8u, kLace);
		shutters(b, s, upper, 2.4f, 4.0f, navy);
		glaze(b, s, lower, { 3.0f, 4.8f, 1, 2, white, kCurtained, 0.5f }, f == Left ? 0x0eu : 0x13u, 0x2u, kLace);
		shutters(b, s, lower, 2.4f, 4.8f, navy);
		nailed(b, s, upper, 2.8f, 4.0f, 0x0au);
		nailed(b, s, lower, 3.0f, 4.8f, f == Left ? 0x11u : 0x0cu);
		b.tint = white; // the shop's two windows either side of the door
		for (float k : { -1.0f, 1.0f })
			b.plaque(s.at(m + k * 8.8f, 4.8f), s.right, kUp, 11.0f, 8.6f, 0.5f);
		const WallSide shopSide = movedOut(s, 0.45f);
		glaze(b, shopSide, { { m - 11.3f, 4.8f }, { m - 6.4f, 4.8f }, { m + 6.4f, 4.8f }, { m + 11.3f, 4.8f } }, { 3.8f, 6.4f, 1, 0, kGreenFrame, kCurtained, 0.0f }, f == Left ? 0xbu : 0xeu);
		nailed(b, shopSide, { { m - 8.8f, 4.8f }, { m + 8.8f, 4.8f } }, 8.8f, 6.4f, f == Left ? 0x2u : 0x1u);
		archDoors(b, s, { { m, 0.0f } }, 4.8f, 10.4f, f == Left ? red : navy, white, 1.4f, 0.8f);
		b.tint = stone;
		b.plaque(s.at(m, 0.5f), s.right, kUp, 7.0f, 1.0f, 1.4f, 0.2f);
	}
	for (Facing f : { Front, Back })
	{
		const WallSide s = sideOf(f, x0, x1, y0, y1);
		const float w = s.width;
		glaze(b, s, { { 6.0f, 24.2f }, { 12.4f, 24.2f } }, { 3.0f, 4.4f, 1, 1, white, kCurtained, 0.5f }, 0x1u);
		glaze(b, s, { { 6.4f, 14.8f }, { w - 12.4f, 14.8f } }, six, 0x2u, 0x1u, kLace);
		glaze(b, s, { { w - 16.6f, 5.2f }, { w - 8.6f, 5.2f } }, { 3.6f, 4.8f, 1, 2, white, kCurtained, 0.5f }, 0x2u);
		nailed(b, s, { { 6.4f, 14.8f }, { w - 12.4f, 14.8f }, { 12.4f, 24.2f } }, 3.4f, 4.4f);
		dormers(b, s, -2.2f, { { f == Front ? 21.0f : 32.0f, e + 1.6f } }, { 8.6f, 5.0f, rise, 0.24f, 0.0f, { 6.4f, 3.0f, 3, 1, white, kCurtained, 0.0f } }, brown, brown, green);
	}
	chimney(b, -6.4f, 12.0f, 34.0f, 44.0f, 4.4f, 6.2f, { 0.50f, 0.47f, 0.41f, 0.9f, 0.0f, Brick, 0.62f, 0.60f, 0.56f }, 0);
	stovepipes(b, { { 10.6f, -14.2f, 32.0f }, { 10.6f, -10.6f, 32.0f }, { -11.8f, 0.6f, 31.6f }, { -12.6f, 3.8f, 31.6f } }, 6.4f, 0.7f);
	{
		const Aside aside(b); // the sign: a board, a pot of paint below it
		b.on("SIGN", "SIGN");
		const Tint paint = { 0.12f, 0.24f, 0.155f, 0.65f, 0.0f, Plaster }, edge = { 0.66f, 0.63f, 0.55f, 0.6f, 0.0f, Plaster };
		hungOut(b, { 3.1f, -21.8f, 11.4f }, kRight, { 7.0f, 3.2f, paint, edge, { 0.80f, 0.78f, 0.70f, 0.6f }, "FOTB", Lantern, 0.25f });
		hungOut(b, { 3.1f, -23.4f, 7.9f }, kRight, { 3.2f, 2.8f, paint, { 0.62f, 0.50f, 0.14f, 0.6f, 0.0f, Plaster }, { 0.72f, 0.60f, 0.20f, 0.6f }, "X", Lantern, 0.25f });
	}

	teamBand(b, plan, e - 1.0f, 1.9f, 1.9f);
	coils(b, { { 17.0f, y0, 30.4f }, { 17.0f, y1, 30.4f } }, 3.8f);
	coils(b, { { -17.0f, y1, 30.4f }, { -17.0f, y0, 30.4f } }, 3.8f);
	sandbags(b, { x1 + 1.6f, -17.0f, 0.0f }, { x1 + 1.6f, 17.0f, 0.0f });
	sandbags(b, { x0 - 1.6f, -17.0f, 0.0f }, { x0 - 1.6f, 17.0f, 0.0f });
	sandbags(b, { 14.0f, y1 + 2.2f, 0.0f }, { -14.0f, y1 + 2.2f, 0.0f });
	flagOfTheirs(b, { -0.05f, 0.0f, 31.3f });
}

// A windmill: a white tower through a platform of slates on posts, its cap of brown shingles, four sails of lattice; a barn of black timber behind.
void windmill(Builder &b)
{
	begin(b);
	b.gives(12.0f, 24.0f, 16.0f);
	b.gives(-14.0f, 8.0f, 15.0f);
	b.gives(12.0f, -10.0f, 11.0f);
	const Cover slates = { { 0.235f, 0.255f, 0.295f, 0.72f, 0.0f, Tiles }, 2.8f, 0.38f }, shingles = { { 0.285f, 0.205f, 0.135f, 0.85f, 0.0f, Boards }, 1.6f, 0.3f };
	const Tint black = { 0.115f, 0.085f, 0.08f, 0.85f, 0.0f, Wood }, white = { 0.74f, 0.73f, 0.58f, 0.9f, 0.0f, Plaster };
	const float x0 = -12.6f, x1 = 14.6f, y0 = 1.0f, y1 = 28.2f, e = 12.6f, top = 21.6f, mid = 13.6f;
	const Line plan = rect(x0, x1, y0, y1);
	standing(b, plan, -0.3f, e, kLimewash);
	peak(b, { x1, y0, e }, { x1, y1, e }, { x1, mid, top }, kLimewash);
	peak(b, { x0, y1, e }, { x0, y0, e }, { x0, mid, top }, kLimewash);
	const Line fall = { { 16.6f, 10.2f } };
	gableRoof(b, { x0 - 2.6f, mid, top + 0.9f }, { x1 + 2.0f, mid, top + 0.9f }, fall, fall, slates, black);
	for (Facing f : { Front, Back, Left, Right })
	{
		const WallSide s = sideOf(f, x0, x1, y0, y1);
		const float w = s.width, bay = w / 3.0f;
		b.use(black);
		b.plaque(s.at(w * 0.5f, 0.6f), s.right, kUp, w, 1.2f, 0.5f);
		b.plaque(s.at(w * 0.5f, 3.8f), s.right, kUp, w, 0.9f, 0.5f);
		b.plaque(s.at(w * 0.5f, e - 0.8f), s.right, kUp, w, 1.5f, 0.5f);
		repeat(b, s.right * ((w - 1.4f) / 3.0f), 4);
		b.plaque(s.at(0.7f, e * 0.5f), s.right, kUp, 1.4f, e, 0.65f);
		const Spots arches = { { bay * 0.5f, 4.2f }, { bay * 1.5f, 4.2f }, { bay * 2.5f, 4.2f } };
		archWindows(b, s, arches, 4.8f, 6.8f, { 0.19f, 0.135f, 0.11f, 0.8f, 0.0f, Plaster }, { 0.10f, 0.095f, 0.075f, 0.2f }, 1, 1, f == Front ? 0x2u : f == Left ? 0x5u : 0x1u, 2.0f, 0.8f);
		nailed(b, s, { { bay * 0.5f, 7.4f }, { bay * 1.5f, 7.4f }, { bay * 2.5f, 7.4f } }, 4.8f, 6.0f, f == Front ? 0x5u : 0x2u);
		if (f == Left || f == Right)
			continue;
		gableFraming(b, s, 0.0f, w, e, top, { 16.4f }, { w * 0.5f, w * 0.5f - 5.0f, w * 0.5f + 5.0f }, black);
		// A bay hung in the gable, with a little roof of its own.
		const float m = w * 0.5f, deep = 4.2f;
		auto at = [&](float a, float z, float d) { return s.at(m + a, z, d); };
		auto section = [&](float g, float z, float d) { return Ring{ at(-g, z, 0.0f), at(-g * 0.55f, z, d), at(g * 0.55f, z, d), at(g, z, 0.0f) }; };
		std::vector<Ring> oriel = { section(3.2f, 11.4f, 1.2f), section(4.6f, 13.0f, deep), section(4.6f, 17.0f, deep) };
		b.tint = kLimewash;
		b.block(oriel);
		b.tint = { 0.21f, 0.135f, 0.11f, 0.85f, 0.0f, Boards };
		b.block({ section(5.4f, 16.9f, deep + 1.0f), section(3.4f, 18.8f, deep * 0.5f), section(0.8f, 19.8f, 0.3f) });
		b.tint = black;
		for (float z : { 13.1f, 16.6f })
			b.block({ section(4.8f, z - 0.35f, deep + 0.25f), section(4.8f, z + 0.35f, deep + 0.25f) });
		for (float a : { -2.5f, 0.0f, 2.5f })
			b.plaque(at(a, 14.9f, deep), s.right, kUp, 0.55f, 3.4f, 0.22f);
		for (float k : { -1.0f, 1.0f })
			brace(b, at(k * 0.2f, 13.4f, deep + 0.15f), at(k * 2.3f, 16.4f, deep + 0.15f), s.out(), 0.5f);
	}
	cornerPosts(b, x0, x1, y0, y1, -0.3f, e, 0.65f, black);

	// The platform round the tower.
	const Line deck = { { -14.4f, 1.6f }, { -14.4f, -15.0f }, { -9.4f, -19.4f }, { 11.2f, -19.4f }, { 16.2f, -15.0f }, { 16.2f, 1.6f } };
	b.tint = black;
	b.loft({ flat(deck, 11.4f), flat(deck, 12.6f) }, true, false);
	const Line in = { { -14.6f, 1.8f }, { -14.6f, -15.1f }, { -9.5f, -19.7f }, { 11.3f, -19.7f }, { 16.4f, -15.1f }, { 16.4f, 1.8f } };
	b.tint = slates.skin;
	const V3 hub = { 0.9f, 1.8f, 13.9f };
	for (size_t i = 0; i + 1u < in.size(); ++i)
	{
		const V3 p = { in[i].x, in[i].y, 12.5f }, q = { in[i + 1u].x, in[i + 1u].y, 12.5f };
		slope(b, { p, q, hub }, { slates.skin, 2.8f, 0.14f }, black, 0.4f);
	}
	b.tint = black;
	for (P2 p : { P2{ -11.8f, -15.8f }, P2{ 13.6f, -15.8f }, P2{ -12.8f, -3.0f }, P2{ 14.6f, -3.0f } })
	{
		b.box(p.x - 1.1f, p.x + 1.1f, p.y - 1.1f, p.y + 1.1f, -0.3f, 11.6f, 0.15f);
		for (float k : { -1.0f, 1.0f })
			b.rod({ p.x, p.y + k * 0.8f, 7.4f }, { p.x, p.y + k * 4.2f, 11.5f }, 0.55f, 4);
	}

	const float cx = 0.8f, cy = -7.8f;
	b.tint = white;
	const float r[6] = { 9.4f, 8.2f, 7.2f, 6.7f, 6.4f, 6.3f }, h[6] = { 12.4f, 14.0f, 16.0f, 18.6f, 25.0f, 33.0f };
	std::vector<Ring> shaft;
	for (int i = 0; i < 6; ++i)
		shaft.push_back(flat(around(cx, cy, r[i], 16), h[i]));
	b.skin(shaft, false, false, 0.9f);
	b.tint = black;
	b.loft({ flat(around(cx, cy, 6.35f, 16), 31.6f), flat(around(cx, cy, 7.0f, 16), 32.4f), flat(around(cx, cy, 7.0f, 16), 33.2f) }, false, false);
	hippedRoof(b, { flat(around(cx, cy, 7.4f, 8, 22.5f), 32.4f), flat(around(cx, cy, 6.9f, 8, 22.5f), 36.2f), flat(around(cx, cy, 4.5f, 8, 22.5f), 39.4f), flat(around(cx, cy, 0.4f, 8, 22.5f), 40.8f) }, shingles, false, false, black);
	const Tint sash = { 0.62f, 0.61f, 0.50f, 0.8f, 0.0f, Plaster };
	int nth = 0;
	for (P2 q : { P2{ 1.57f, 28.2f }, P2{ 1.25f, 23.6f }, P2{ 1.89f, 23.6f }, P2{ 1.57f, 19.4f }, P2{ 0.2f, 23.0f }, P2{ 0.0f, 27.8f }, P2{ 2.9f, 23.0f }, P2{ 3.3f, 27.8f }, P2{ -1.0f, 19.8f }, P2{ -2.2f, 19.8f }, P2{ -0.8f, 26.0f } })
	{
		const V3 out = { std::cos(q.x), std::sin(q.x), 0.0f };
		const WallSide s = { V3{ cx, cy, 0.0f } + out * 6.3f, cross(kUp, out), 0.0f };
		glaze(b, s, { { 0.0f, q.y } }, { 1.7f, 2.4f, 1, 1, sash, kPane, 0.4f }, (nth++ % 3) == 1 ? 0u : 1u);
	}
	b.tint = kRedOak; // the box of the shaft
	b.box(cx - 2.6f, cx + 2.6f, -17.0f, -12.4f, 32.8f, 38.0f, 0.3f);
	b.tint = kOak;
	b.box(cx - 3.0f, cx + 3.0f, -17.2f, -12.4f, 37.9f, 38.7f, 0.2f);
	{
		// The sails turn round the shaft.
		const Aside aside(b);
		b.on("BOX03", "BOX03");
		const V3 hubAt = { 0.7f, -18.4f, 35.4f };
		b.tint = kOldIron;
		b.turned(hubAt + kLeft * 1.6f, hubAt - kLeft * 1.2f, { { 0.0f, 0.7f }, { 0.4f, 0.7f }, { 0.42f, 1.3f }, { 0.85f, 1.3f }, { 1.0f, 0.5f } }, 8);
		for (int i = 0; i < 4; ++i)
		{
			const float a = 0.72f + 1.5707963f * static_cast<float>(i);
			const V3 way = { std::cos(a), 0.0f, std::sin(a) }, side = { -std::sin(a), 0.0f, std::cos(a) }, back = { 0.0f, 0.32f, 0.0f };
			auto spar = [&](V3 p, V3 q, float w) {
				const V3 d = unit(q - p), t = cross(d, kLeft) * w;
				b.block({ { p - t - back, p + t - back, p + t + back, p - t + back }, { q - t - back, q + t - back, q + t + back, q - t + back } });
			};
			b.tint = black;
			spar(hubAt, hubAt + way * 21.4f, 0.5f);
			spar(hubAt + way * 6.0f + side * 3.6f, hubAt + way * 21.4f + side * 3.6f, 0.22f);
			spar(hubAt + way * 6.0f + side * 1.9f, hubAt + way * 21.4f + side * 1.9f, 0.16f);
			b.stamps.clear();
			for (int k = 0; k < 9; ++k)
				b.stamps.push_back({ b.part, way * (1.9f * static_cast<float>(k)) });
			spar(hubAt + way * 6.0f, hubAt + way * 6.0f + side * 3.7f, 0.2f);
			b.use(black);
		}
	}

	teamBand(b, deck, 11.2f, 1.7f, 0.9f);
	teamBand(b, rect(x0 - 1.8f, x1 + 1.2f, y0, y1 + 1.6f), 11.0f, 1.7f, 1.2f);
	sandbags(b, { -9.0f, 26.4f, 14.0f }, { 11.0f, 26.4f, 14.0f }, 2);
	sandbags(b, { -8.0f, -17.8f, 13.0f }, { 10.0f, -17.8f, 13.0f }, 2);
	sandbags(b, { x1 + 2.0f, 9.0f, 0.0f }, { x1 + 2.0f, 27.0f, 0.0f });
	sandbags(b, { x0 - 2.0f, 2.0f, 0.0f }, { x0 - 2.0f, 27.0f, 0.0f });
	coils(b, { { 13.0f, y1 + 2.4f, 0.2f }, { -12.0f, y1 + 2.4f, 0.2f } });
	coils(b, { { -10.0f, -19.0f, 0.2f }, { 13.0f, -19.0f, 0.2f } });
	coils(b, { { -13.4f, -15.0f, 0.2f }, { -13.4f, -4.0f, 0.2f } });
	flagOfTheirs(b, { 0.75f, -8.6f, 36.0f });
}

// ---- Gardens round the houses ----

const Tint kLawn = { 0.185f, 0.27f, 0.085f, 0.96f, 0.0f, Earth }, kFlags = { 0.35f, 0.37f, 0.345f, 0.92f, 0.0f, Stone, 0.42f, 0.35f, 0.26f }, kCobbles = { 0.40f, 0.40f, 0.42f, 0.92f, 0.0f, Stone, 0.20f, 0.20f, 0.19f }, kSidewalk = { 0.31f, 0.25f, 0.19f, 0.93f, 0.0f, Brick, 0.18f, 0.13f, 0.09f };

// Grass: longer and shorter places in it, tufts, most of them along its edges.
void turf(Builder &b, float x0, float x1, float y0, float y1, float z)
{
	auto part = [](float x) { return x - std::floor(x); };
	const float w = x1 - x0, d = y1 - y0, big = std::min(w, d);
	b.tint = kLawn;
	stripe(b, x0, x1, y0, y1, z);
	for (int j = 0; j < 18; ++j)
	{
		const float k = j % 2 ? 1.12f : 0.86f, fj = static_cast<float>(j), r = big * 0.085f * (0.7f + 0.6f * part(0.417f * fj));
		const float x = x0 + r * 1.5f + (w - r * 3.0f) * part(0.754878f * fj + 0.2f), y = y0 + r * 1.5f + (d - r * 3.0f) * part(0.569840f * fj + 0.4f);
		Ring patch;
		for (int c = 0; c < 11; ++c)
		{
			const float a = 0.5711987f * static_cast<float>(c), q = r * (0.75f + 0.65f * part(0.618034f * static_cast<float>(c * 3 + j)));
			patch.push_back({ x + q * std::cos(a), y + q * std::sin(a), z + 0.01f + 0.004f * static_cast<float>(j % 5) });
		}
		b.tint = { kLawn.r * k * (j % 2 ? 1.05f : 1.0f), kLawn.g * k, kLawn.b * k, 0.96f, 0.0f, Earth };
		++b.shape;
		b.face(patch);
	}
	const std::vector<Stamp> were = b.stamps;
	const bool was = b.loose;
	b.loose = true;
	for (int kind = 0; kind < 2; ++kind)
	{
		b.stamps.clear();
		for (int i = 0; i < 24; ++i)
		{
			const float fj = static_cast<float>(i * 2 + kind);
			float x = (w - 2.4f) * (part(0.754878f * fj + 0.33f) - 0.5f), y = (d - 2.4f) * (part(0.569840f * fj + 0.61f) - 0.5f);
			if (i % 3 == 1)
				x = std::copysign(w * 0.5f - 1.1f, x);
			else if (i % 3 == 2)
				y = std::copysign(d * 0.5f - 1.1f, y);
			b.stamps.push_back({ b.part, { x, y, 0.0f } });
		}
		const float k = kind ? 1.0f : 1.3f, tall = kind ? 1.0f : 0.7f;
		b.tint = { kLawn.r * k, kLawn.g * k, kLawn.b * k, 0.95f, 0.0f, Plaster };
		++b.shape;
		const V3 c = { (x0 + x1) * 0.5f, (y0 + y1) * 0.5f, z };
		for (int i = 0; i < 5; ++i)
		{
			const float a = 1.2566371f * static_cast<float>(i) + 0.5f * static_cast<float>(kind);
			const V3 out = { std::cos(a), std::sin(a), 0.0f }, side = cross(kUp, out) * 0.34f;
			b.face({ c + out * 0.12f - side, c + out * 0.12f + side, c + out * 0.95f + kUp * tall });
			b.face({ c + out * 0.12f + side, c + out * 0.12f - side, c + out * 0.95f + kUp * tall });
		}
	}
	b.stamps = were;
	b.loose = was;
}
// A clipped hedge.
void hedge(Builder &b, V3 from, V3 to, float w, float h, Tint leaves = { 0.12f, 0.20f, 0.05f, 0.96f, 0.0f, Earth })
{
	const V3 d = to - from, way = unit(d), side = cross(kUp, way);
	const int bays = std::max(static_cast<int>(std::sqrt(dot(d, d)) / 5.0f), 1);
	std::vector<Ring> rings;
	for (int i = 0; i <= bays; ++i)
	{
		const V3 o = from + d * (static_cast<float>(i) / static_cast<float>(bays));
		const float g = w * (0.5f + 0.035f * std::sin(2.7f * static_cast<float>(i))), z = h * (1.0f + 0.03f * std::sin(1.9f * static_cast<float>(i)));
		rings.push_back({ o - side * g, o + side * g, o + side * (g * 0.98f) + kUp * (z * 0.88f), o + side * (g * 0.72f) + kUp * z, o - side * (g * 0.72f) + kUp * z, o - side * (g * 0.98f) + kUp * (z * 0.88f) });
	}
	b.tint = leaves;
	b.block(rings);
}
// A low wall with a coping of tiles round three sides of a bed of flowers, open that way.
void flowerWall(Builder &b, V3 at, V3 right, V3 deep, float w, float d, float h, bool beds = true)
{
	const V3 r = unit(right) * (w * 0.5f), q = unit(deep) * d;
	const Ring way = { at - r + q, at - r, at + r, at + r + q };
	for (size_t i = 0; i + 1u < way.size(); ++i)
	{
		const V3 p = way[i], s = way[i + 1u], u = unit(s - p), n = cross(kUp, u);
		const V3 a = p - u * (i > 0u ? 0.5f : 0.0f), c = s + u * (i < 2u ? 0.5f : 0.0f);
		auto wall = [&](float t, float z0, float z1) { b.block({ { a - n * t + kUp * z0, a + n * t + kUp * z0, a + n * t + kUp * z1, a - n * t + kUp * z1 }, { c - n * t + kUp * z0, c + n * t + kUp * z0, c + n * t + kUp * z1, c - n * t + kUp * z1 } }); };
		b.tint = kCobbles;
		wall(0.5f, 0.0f, h - 0.5f);
		b.tint = { 0.47f, 0.27f, 0.19f, 0.88f, 0.0f, Plaster };
		wall(0.85f, h - 0.5f, h);
	}
	if (beds)
		greenery(b, at - r * 0.8f + q * 0.5f, at + r * 0.8f + q * 0.5f, d * 0.75f, h * 0.75f, 26);
}
void flowerTub(Builder &b, float x, float y, float z, float w, float d)
{
	b.tint = kOak;
	b.box(x - w * 0.5f, x + w * 0.5f, y - d * 0.5f, y + d * 0.5f, z, z + 1.0f, 0.1f);
	if (d > w)
		greenery(b, { x, y - d * 0.46f, z + 0.8f }, { x, y + d * 0.46f, z + 0.8f }, w * 0.86f, 1.5f, 12);
	else
		greenery(b, { x - w * 0.46f, y, z + 0.8f }, { x + w * 0.46f, y, z + 0.8f }, d * 0.86f, 1.5f, 12);
}
// Bricks round a lawn, with a kerb along both edges.
void sidewalk(Builder &b, bool lawn)
{
	const float x0 = -30.4f, x1 = 37.8f, y0 = -28.5f, y1 = 27.0f, z = 0.8f, w = 5.0f;
	b.tint = kDirtyConcrete;
	b.loft({ flat(rect(x0, x1, y0, y1), 0.0f), flat(rect(x0, x1, y0, y1), z), flat(rect(x0 + 0.8f, x1 - 0.8f, y0 + 0.8f, y1 - 0.8f), z) }, false, false);
	b.tint = kSidewalk;
	stripe(b, x0 + 0.8f, x1 - 0.8f, y0 + 0.8f, y0 + w, z);
	stripe(b, x0 + 0.8f, x1 - 0.8f, y1 - w, y1 - 0.8f, z);
	stripe(b, x0 + 0.8f, x0 + w, y0 + w, y1 - w, z);
	stripe(b, x1 - w, x1 - 0.8f, y0 + w, y1 - w, z);
	b.tint = kDirtyConcrete;
	b.frame(x0 + w - 0.1f, x1 - w + 0.1f, y0 + w - 0.1f, y1 - w + 0.1f, z - 0.3f, 0.7f, 0.45f);
	if (lawn)
		turf(b, x0 + w + 0.5f, x1 - w - 0.5f, y0 + w + 0.5f, y1 - w - 0.5f, z + 0.03f);
}
void cottageGarden(Builder &b)
{
	begin(b);
	const float x0 = -59.0f, x1 = 48.4f, y0 = -50.9f, y1 = 39.5f;
	turf(b, x0, x1, y0, y1, 0.3f);
	b.tint = kFlags;
	stripe(b, -0.2f, 39.5f, -50.9f, -25.5f, 0.38f);
	b.tint = kCobbles;
	stripe(b, 39.4f, x1, -30.2f, -26.6f, 0.36f);
	stripe(b, -52.7f, -49.1f, 2.0f, y1, 0.36f);
	const Line way = { { -50.9f, 2.0f }, { -50.9f, -13.0f }, { -49.6f, -20.0f }, { -45.6f, -25.6f }, { -36.2f, -29.4f } };
	++b.shape;
	for (size_t i = 0; i + 1u < way.size(); ++i)
	{
		auto across = [&](size_t k) { const P2 p = way[k > 0u ? k - 1u : 0u], q = way[std::min(k + 1u, way.size() - 1u)]; const V3 d = unit(V3{ q.x - p.x, q.y - p.y, 0.0f }); return cross(kUp, d) * 1.8f; };
		const V3 p = { way[i].x, way[i].y, 0.36f }, q = { way[i + 1u].x, way[i + 1u].y, 0.36f };
		b.face({ p + across(i), p - across(i), q - across(i + 1u), q + across(i + 1u) });
	}
	hedge(b, { -45.0f, -11.4f, 0.2f }, { -45.0f, 32.9f, 0.2f }, 3.0f, 4.9f);
	hedge(b, { -43.4f, 31.4f, 0.2f }, { 0.7f, 31.4f, 0.2f }, 3.0f, 4.9f);
	flowerWall(b, { -28.6f, -44.9f, 0.2f }, kFore, kLeft, 13.0f, 7.8f, 3.6f, false);
	for (P2 p : { P2{ -32.5f, -40.2f }, P2{ -24.9f, -40.2f }, P2{ -2.5f, -40.2f }, P2{ -2.5f, -47.3f }, P2{ -55.3f, 29.1f } })
		flowerTub(b, p.x, p.y, 0.2f, 3.0f, 6.0f);
}
void townGarden(Builder &b)
{
	begin(b);
	sidewalk(b, true);
	b.tint = kFlags;
	stripe(b, -22.4f, -0.2f, -23.4f, -12.9f, 0.9f);
	b.tint = kCobbles;
	stripe(b, 9.9f, 13.6f, -23.5f, -13.6f, 0.9f);
	stripe(b, 9.9f, 13.2f, 14.8f, 22.0f, 0.9f);
	hedge(b, { -24.4f, -22.8f, 0.8f }, { -24.4f, 21.0f, 0.8f }, 3.0f, 5.0f);
	flowerWall(b, { 30.6f, -5.9f, 0.8f }, kLeft, kAft, 13.4f, 8.2f, 3.7f);
	for (float x : { 7.6f, 16.2f })
		flowerTub(b, x, -19.8f, 0.8f, 3.0f, 6.0f);
}
void hotelGarden(Builder &b)
{
	begin(b);
	sidewalk(b, true);
	b.tint = kCobbles;
	stripe(b, 22.2f, 25.5f, -23.6f, -16.3f, 0.9f);
	stripe(b, -8.6f, -4.7f, -23.5f, -14.1f, 0.9f);
	hedge(b, { -21.0f, 18.1f, 0.8f }, { 29.2f, 18.1f, 0.8f }, 3.0f, 5.0f);
	for (float x : { 3.0f, -16.2f })
		flowerWall(b, { x, -22.8f, 0.8f }, kFore, kLeft, 13.0f, 7.8f, 3.7f);
	for (float x : { 20.1f, 27.7f })
		flowerTub(b, x, -19.8f, 0.8f, 3.0f, 6.0f);
}
void pubGarden(Builder &b)
{
	begin(b);
	const float x0 = -20.8f, x1 = 36.7f, y0 = -25.1f, y1 = 27.0f, z = 0.8f, hx = 26.8f, hy0 = -16.4f, hy1 = 16.4f;
	b.tint = kDirtyConcrete; // round the house on three sides, open behind
	const Line outer = { { x0, y0 }, { x1, y0 }, { x1, y1 }, { x0, y1 }, { x0, hy1 }, { hx, hy1 }, { hx, hy0 }, { x0, hy0 } };
	b.loft({ flat(outer, 0.0f), flat(outer, z) }, false, false);
	b.tint = kSidewalk;
	stripe(b, x0, x1 - 0.8f, y0 + 0.8f, hy0, z);
	stripe(b, x0, x1 - 0.8f, hy1, y1 - 0.8f, z);
	stripe(b, hx, x1 - 0.8f, hy0, hy1, z);
	b.tint = kDirtyConcrete;
	stripe(b, x0, x1, y0, y0 + 0.8f, z);
	stripe(b, x0, x1, y1 - 0.8f, y1, z);
	stripe(b, x1 - 0.8f, x1, y0 + 0.8f, y1 - 0.8f, z);
	flowerWall(b, { 0.4f, -19.9f, z }, kFore, kLeft, 13.4f, 7.6f, 3.7f, false);
	greenery(b, { -5.0f, -17.6f, z }, { 5.8f, -17.6f, z }, 3.4f, 2.6f, 18);
	for (float y : { -15.0f, -5.3f, 5.7f, 15.4f })
		flowerTub(b, 29.9f, y, z, 3.0f, 6.0f);
	b.tint = kGrille;
	b.louvre({ 32.6f, 21.0f, z }, kFore, kLeft, 2.6f, 2.0f, 4, 0.15f);
}

// ---- The blocks of an old town ----

// The other half of what is drawn on one side of the middle.
V3 mirrored(V3 p) { return { p.x, -p.y, p.z }; }
Ring mirrored(const Ring &c)
{
	Ring r = { mirrored(c[1]), mirrored(c[0]) };
	for (size_t i = c.size(); i-- > 2u;)
		r.push_back(mirrored(c[i]));
	return r;
}
// Which way is level on the side of a roof through three points, seen from outside: to the right.
V3 levelOn(V3 p, V3 q, V3 r) { return unit(cross(kUp, cross(q - p, r - p))); }
// The side of a roof that comes down to a single point: its rows run level all the same.
Ring toPoint(V3 low, V3 right, V3 upperR, V3 upperL)
{
	const V3 d = unit({ right.x, right.y, 0.0f }) * 0.12f;
	return { low - d, low + d, upperR, upperL };
}
void panel(Builder &b, const WallSide &s, float a0, float a1, float z0, float z1, Tint paint)
{
	b.tint = paint;
	sheet(b, s.at((a0 + a1) * 0.5f, (z0 + z1) * 0.5f, 0.08f), s.right, kUp, a1 - a0, z1 - z0);
}
// Ivy: tufts of leaves of three greens strewn over a wall, thickest at the foot.
void ivy(Builder &b, const WallSide &s, float a0, float a1, float z0, float z1, int n, float size = 1.5f)
{
	const bool was = b.loose;
	b.loose = true;
	auto part = [](float x) { return x - std::floor(x); };
	static const Tint greens[3] = { { 0.115f, 0.15f, 0.07f, 0.95f, 0.0f, Earth }, { 0.165f, 0.20f, 0.095f, 0.95f, 0.0f, Earth }, { 0.085f, 0.115f, 0.055f, 0.95f, 0.0f, Earth } };
	static const Line leaf = { { -0.9f, -0.5f }, { 0.1f, -0.8f }, { 0.9f, -0.2f }, { 0.7f, 0.6f }, { -0.1f, 0.9f }, { -0.8f, 0.4f } };
	for (int k = 0; k < 3; ++k)
	{
		b.stamps.clear();
		V3 first = {};
		for (int i = k; i < n; i += 3)
		{
			const float z = part(0.569840f * static_cast<float>(i) + 0.37f), across = part(std::sin(12.9898f * static_cast<float>(i) + 1.0f) * 437.585f);
			const V3 p = s.at(a0 + size + (a1 - a0 - size * 2.0f) * across, z0 + size * 0.7f + (z1 - z0 - size * 1.4f) * z * std::sqrt(z));
			if (b.stamps.empty())
				first = p;
			b.stamps.push_back({ b.part, b.turnedTo(p - first) });
		}
		b.tint = greens[k];
		Line l = leaf;
		for (P2 &p : l)
			p = { p.x * size * (1.0f + 0.12f * static_cast<float>(k)), p.y * size };
		if (b.stamps.empty())
			continue;
		Ring r;
		for (size_t i = 0; i < l.size(); ++i)
			r.push_back(first + s.right * l[i].x + kUp * l[i].y + s.out() * (0.12f + 0.14f * static_cast<float>(k) + (i > 2u ? 0.0f : 0.5f)));
		++b.shape;
		b.face(r);
	}
	b.use(kLeaves);
	b.loose = was;
}
// Iron bars with points.
void fence(Builder &b, V3 from, V3 to, float h, Tint iron = kScaffold, float step = 1.5f)
{
	const V3 d = to - from;
	const int n = std::max(static_cast<int>(std::sqrt(dot(d, d)) / step), 1);
	b.tint = iron;
	for (float z : { 0.2f, 0.78f })
		bar(b, from + kUp * (h * z), to + kUp * (h * z), 0.15f);
	repeat(b, d * (1.0f / static_cast<float>(n)), n + 1);
	bar(b, from, from + kUp * h, 0.12f);
	b.use(iron);
}
void ironBalcony(Builder &b, const WallSide &s, float a0, float a1, float z, float reach = 3.0f, float h = 4.0f, Tint stone = kDirtyConcrete)
{
	b.tint = stone;
	b.plaque(s.at((a0 + a1) * 0.5f, z - 0.4f), s.right, kUp, a1 - a0, 0.8f, reach, 0.15f);
	b.tint = kScaffold;
	for (float a : { a0 + 0.8f, a1 - 0.8f })
		bar(b, s.at(a, z - 3.2f, 0.2f), s.at(a, z - 0.7f, reach * 0.85f), 0.2f);
	fence(b, s.at(a0 + 0.2f, z, reach - 0.2f), s.at(a1 - 0.2f, z, reach - 0.2f), h);
	for (float a : { a0 + 0.2f, a1 - 0.2f })
		fence(b, s.at(a, z, 0.1f), s.at(a, z, reach - 0.2f), h);
}
// Windows with a moulding over their heads.
void hooded(Builder &b, const WallSide &s, const Spots &at, const Pane &p, uint32_t lamps = kAll, uint32_t shut = 0u, uint32_t blinds = 0u)
{
	glaze(b, s, at, p, lamps, blinds, kLace);
	put(b, s, at);
	b.tint = p.frame;
	b.plaque(s.at(at[0].x, at[0].y + p.h * 0.5f + 0.9f), s.right, kUp, p.w + 1.9f, 0.8f, 0.85f, 0.15f);
	b.use(p.frame);
	if (shut != 0u)
		nailed(b, s, at, p.w, p.h, shut);
}
// Heavy doors of a yard, in two leaves, each of a tall panel over a low one.
void yardDoors(Builder &b, const WallSide &s, float a, float z, float w, float h, Tint leaf, Tint frame)
{
	b.tint = frame;
	b.plaque(s.at(a, z + h * 0.5f + 0.5f), s.right, kUp, w + 2.4f, h + 1.0f, 0.6f);
	b.tint = kBore;
	sheet(b, s.at(a, z + h * 0.5f, 0.63f), s.right, kUp, w, h);
	Tint sunk = leaf;
	sunk.r *= 0.66f; sunk.g *= 0.66f; sunk.b *= 0.66f;
	put(b, s, { { a - w * 0.25f, z }, { a + w * 0.25f, z } });
	b.tint = leaf;
	b.plaque(s.at(a - w * 0.25f, z + h * 0.48f, 0.6f), s.right, kUp, w * 0.47f, h * 0.96f, 0.25f);
	b.tint = sunk;
	b.plaque(s.at(a - w * 0.25f, z + h * 0.62f, 0.85f), s.right, kUp, w * 0.32f, h * 0.48f, 0.15f, 0.12f);
	b.plaque(s.at(a - w * 0.25f, z + h * 0.18f, 0.85f), s.right, kUp, w * 0.32f, h * 0.2f, 0.15f, 0.12f);
	b.use(leaf);
	b.tint = kBronze;
	b.plaque(s.at(a + w * 0.03f, z + h * 0.42f, 0.8f), s.right, kUp, 0.35f, 0.8f, 0.35f);
}
// Their flag where the wind blows it slantwise: the cloth turned about the pole.
void flagAslant(Builder &b, V3 foot, V3 way)
{
	const ByMen men(b);
	const Aside aside(b);
	way = unit(way);
	const V3 over = cross(way, kUp);
	b.on("POLE", "POLE");
	b.tint = kWhiteTin;
	b.turned(foot - kUp * 1.0f, foot + kUp * 29.4f, { { 0.0f, 0.5f }, { 0.08f, 0.5f }, { 0.085f, 0.3f }, { 0.985f, 0.24f }, { 0.985f, 0.45f }, { 1.0f, 0.2f } }, 6);
	static const char *const joint[3] = { "HOUSECOLOR04", "HOUSECOLOR02", "HOUSECOLOR03" };
	const float along[4] = { 0.0f, 5.1f, 9.8f, 14.1f }, aside4[4] = { 0.05f, -1.45f, -1.75f, -2.3f };
	for (int i = 0; i < 3; ++i)
	{
		b.on(joint[i], std::string(joint[i]) + "|POLE");
		b.tint = kTeam;
		auto ring = [&](int k) { const V3 p = foot + way * along[k] + over * aside4[k], t = over * 0.1f; const float d = 0.25f * static_cast<float>(k); return Ring{ p - t + kUp * 19.7f, p + t + kUp * 19.7f, p + t + kUp * (28.7f - d), p - t + kUp * (28.7f - d) }; };
		b.block({ ring(i), ring(i + 1) });
	}
}
// Long joints across a wall of blocks.
void joints(Builder &b, const WallSide &s, float z0, float z1, int n, Tint dark)
{
	b.tint = dark;
	repeat(b, kUp * ((z1 - z0) / static_cast<float>(n)), n);
	sheet(b, s.at(s.width * 0.5f, z0, 0.05f), s.right, kUp, s.width, 0.22f);
	b.use(dark);
}
const Tint kStripeBlue = { 0.085f, 0.085f, 0.20f, 0.85f, 0.0f, Plaster }, kStripeRed = { 0.46f, 0.075f, 0.075f, 0.85f, 0.0f, Plaster }, kStripeGold = { 0.52f, 0.36f, 0.20f, 0.85f, 0.0f, Plaster }, kStripePurple = { 0.145f, 0.085f, 0.19f, 0.85f, 0.0f, Plaster }, kStripeOrange = { 0.52f, 0.20f, 0.09f, 0.85f, 0.0f, Plaster }, kStripeTeal = { 0.085f, 0.145f, 0.165f, 0.85f, 0.0f, Plaster };

// A house on a corner, its two wings swept back, a nose with a roof of its own between them: timber, a shop, balconies, a stair of wood up the back.
void cornerInn(Builder &b)
{
	begin(b);
	b.gives(27.0f, 12.0f, 16.0f);
	b.gives(-12.0f, -26.0f, 18.0f);
	b.gives(-14.0f, 24.0f, 15.0f);
	const Tint wood = { 0.315f, 0.215f, 0.155f, 0.82f, 0.0f, Wood }, rail = { 0.40f, 0.265f, 0.165f, 0.82f, 0.0f, Wood }, beige = { 0.58f, 0.52f, 0.42f, 0.9f, 0.0f, Plaster }, sand = { 0.62f, 0.55f, 0.36f, 0.8f, 0.0f, Plaster };
	const Line plan = { { 29.0f, -6.5f }, { 29.0f, 6.5f }, { 22.6f, 17.0f }, { -6.6f, 31.0f }, { -15.0f, 17.0f }, { -20.4f, 0.0f }, { -15.0f, -17.0f }, { -6.6f, -31.0f }, { 22.6f, -17.0f } };
	const float e = 35.6f, top = 54.2f;
	standing(b, plan, -0.3f, e, kLimewash);
	footing(b, plan, 6.6f, { 0.29f, 0.165f, 0.11f, 0.92f, 0.0f, Brick, 0.20f, 0.17f, 0.14f });

	const V3 S = { 16.8f, 0.0f, top }, R = { -17.6f, 18.5f, top }, V = { -22.4f, 0.0f, 36.4f }, E = { -8.6f, 33.4f, 34.4f }, F = { 23.4f, 18.7f, 34.4f }, C = { 29.8f, 7.6f, 35.6f }, T = { 32.0f, 0.0f, 43.6f };
	for (const Ring &r : { Ring{ F, E, R, S }, toPoint(V, S - R, S, R), toPoint(F, levelOn(C, F, S), S, C), toPoint(C, levelOn(T, C, S), S, T) })
	{
		slope(b, r, kRoseTiles, wood);
		slope(b, mirrored(r), kRoseTiles, wood);
	}
	capped(b, S + kUp * 0.2f, R + kUp * 0.2f, kRoseTiles.skin);
	capped(b, S + kUp * 0.2f, mirrored(R) + kUp * 0.2f, kRoseTiles.skin);
	capped(b, T + kUp * 0.3f, S + kUp * 0.3f, kRoseTiles.skin, 0.95f);
	peak(b, { 29.0f, -6.5f, e - 0.1f }, { 29.0f, 6.5f, e - 0.1f }, { 29.0f, 0.0f, 43.0f }, kLimewash);
	for (float k : { 1.0f, -1.0f }) // the gables of the wings bend in their middle
	{
		Ring one = { { -6.6f, 31.0f * k, e - 0.1f }, { -15.0f, 17.0f * k, e - 0.1f }, { -15.0f, 17.0f * k, 52.0f } }, two = { { -15.0f, 17.0f * k, e - 0.1f }, { -20.4f, 0.0f, e - 0.1f }, { -20.4f, 0.0f, 36.6f }, { -15.0f, 17.0f * k, 52.0f } };
		b.tint = kLimewash;
		++b.shape;
		b.face(k > 0.0f ? one : Ring(one.rbegin(), one.rend()));
		b.face(k > 0.0f ? two : Ring(two.rbegin(), two.rend()));
	}
	b.tint = wood;
	for (P2 p : plan)
		b.plate(around(p.x, p.y, 0.95f, 6), 5.0f, e + 0.4f);

	const Pane tall = { 3.0f, 6.8f, 1, 2, wood, kPane, 0.6f }, white = { 2.9f, 3.2f, 1, 1, kPaleFrame, kPane, 0.5f }, sandy = { 3.6f, 5.4f, 1, 2, sand, kPane, 0.5f };
	auto rustic = [&](const WallSide &s, const Spots &at, uint32_t lamps, uint32_t shut) {
		put(b, s, at); // white stones up both sides of a window
		b.tint = kLimewash;
		for (float k : { -1.0f, 1.0f })
			for (int i = 0; i < 4; ++i)
				b.plaque(s.at(at[0].x + k * (i & 1 ? 2.3f : 2.1f), at[0].y - 2.7f + 1.8f * static_cast<float>(i)), s.right, kUp, i & 1 ? 1.2f : 0.8f, 1.5f, 0.4f, 0.1f);
		b.use(kLimewash);
		glaze(b, s, at, tall, lamps);
		nailed(b, s, at, 3.0f, 6.8f, shut);
	};
	auto band = [&](const WallSide &s, float a0, float a1, float z0, float z1, const char *fields) { framing(b, s, a0, a1, z0, z1, fields, wood, 0.7f); };

	for (float k : { 1.0f, -1.0f })
	{
		const WallSide side = wallOf(plan, k > 0.0f ? 1u : 8u), wing = wallOf(plan, k > 0.0f ? 2u : 7u), end = wallOf(plan, k > 0.0f ? 3u : 6u), rear = wallOf(plan, k > 0.0f ? 4u : 5u);
		auto at = [&](const WallSide &s, float a) { return k > 0.0f ? a : s.width - a; };
		{
			const float w = side.width, m = w * 0.5f; // beside the nose
			band(side, 0.0f, w, 8.6f, 11.0f, "sss");
			band(side, 0.0f, w, 15.2f, 17.6f, "sss");
			band(side, 0.0f, w, 23.4f, 25.8f, "sss");
			glaze(b, side, { { m, 20.4f } }, white, k > 0.0f ? 1u : 0u);
			glaze(b, side, { { m, 28.6f } }, white, k > 0.0f ? 0u : 1u);
			shutters(b, side, { { m, 20.4f }, { m, 28.6f } }, 2.9f, 3.2f, kBottleGreen);
			glaze(b, side, { { m, 33.0f } }, { 2.6f, 2.4f, 1, 1, kPaleFrame, kPane, 0.4f });
			ivy(b, movedOut(side, 0.6f), 0.0f, w, 0.0f, 7.4f, 18);
		}
		{
			const float w = wing.width, half = 16.2f, a0 = at(wing, 0.0f), a1 = at(wing, half), a2 = at(wing, w), l = std::min(a0, a1), r = std::max(a0, a1), t0 = std::min(a1, a2), t1 = std::max(a1, a2);
			panel(b, wing, l + 0.6f, r - 0.6f, 0.0f, e, beige);
			b.tint = wood;
			b.plaque(wing.at(a1, e * 0.5f), wing.right, kUp, 1.3f, e, 0.7f, 0.1f);
			for (float z : { 16.0f, 25.0f })
			{
				b.tint = beige;
				b.plaque(wing.at((l + r) * 0.5f, z), wing.right, kUp, r - l - 1.4f, 0.9f, 0.6f);
			}
			if (k > 0.0f)
			{
				archDoors(b, wing, { { at(wing, 7.4f), 0.0f } }, 6.2f, 10.4f, { 0.13f, 0.20f, 0.26f, 0.65f, 0.0f, Plaster }, { 0.19f, 0.24f, 0.28f, 0.7f, 0.0f, Plaster }, 2.4f, 0.8f);
				const Tint teal = { 0.045f, 0.20f, 0.27f, 0.6f, 0.0f, Plaster };
				board(b, wing.at(at(wing, 8.0f), 13.2f), wing.right, kUp, { 12.6f, 2.4f, teal, teal, { 0.70f, 0.72f, 0.66f, 0.6f }, "FOXHTCOB", Neon, 0.4f });
				glaze(b, movedOut(wing, 0.6f), { { 2.2f, 6.0f }, { 12.9f, 6.0f } }, { 1.7f, 5.0f, 0, 2, kPaleFrame, { 0.26f, 0.12f, 0.10f, 0.3f }, 0.4f });
			}
			else
			{
				panelDoor(b, wing, at(wing, 7.4f), 0.0f, 5.0f, 9.4f, wood, sand);
				glaze(b, wing, { { at(wing, 2.4f), 9.4f }, { at(wing, 13.0f), 9.4f } }, white, 0x1u);
			}
			const Spots two = { { at(wing, 4.4f), 21.4f }, { at(wing, 11.4f), 21.4f } }, one = { { at(wing, 8.0f), 29.8f } };
			glaze(b, wing, two, sandy, 0x2u, 0x1u);
			nailed(b, wing, two, 3.6f, 5.4f, 0x1u);
			glaze(b, wing, one, { 3.8f, 6.4f, 1, 3, sand, kPane, 0.5f }, k > 0.0f ? 0u : 1u);
			if (k < 0.0f)
			{
				flowerBoxes(b, wing, { { at(wing, 8.0f), 17.0f } }, 13.0f, wood, 2.4f);
				flowerBoxes(b, wing, { { at(wing, 8.0f), 25.6f } }, 10.0f, wood, 2.2f);
			}
			band(wing, t0 + 0.6f, t1 - 0.6f, 13.4f, 16.8f, "ssss");
			framing(b, wing, t0 + 0.6f, t0 + 5.6f, 16.8f, 24.4f, "x", wood, 0.7f, 0.35f, true, true);
			framing(b, wing, t1 - 5.6f, t1 - 0.6f, 16.8f, 24.4f, "x", wood, 0.7f, 0.35f, true, true);
			sticks(b, wing, { { t0, 25.4f, t1, 25.4f } }, wood, 1.0f, 0.5f);
			rustic(wing, { { (t0 + t1) * 0.5f, 20.6f } }, 1u, 0u);
			rustic(wing, { { (t0 + t1) * 0.5f - 3.5f, 29.8f }, { (t0 + t1) * 0.5f + 3.5f, 29.8f } }, k > 0.0f ? 1u : 2u, k > 0.0f ? 2u : 1u);
			if (k > 0.0f)
				yardDoors(b, wing, (t0 + t1) * 0.5f, 0.0f, 8.4f, 9.8f, { 0.36f, 0.20f, 0.14f, 0.7f, 0.0f, Wood }, { 0.40f, 0.31f, 0.25f, 0.8f, 0.0f, Plaster });
			else
			{
				const Spots green = { { t0 + 4.4f, 10.0f }, { t1 - 4.4f, 10.0f } };
				glaze(b, wing, green, white, 0x2u);
				shutters(b, wing, green, 2.9f, 3.2f, kBottleGreen);
			}
			ivy(b, movedOut(wing, 0.6f), l, l + 3.6f, 0.0f, 6.4f, 9);
			ivy(b, movedOut(wing, 0.6f), t0 - 2.8f, t0 + 3.4f, 0.0f, 7.4f, 15);
			if (k < 0.0f)
			{
				ivy(b, movedOut(wing, 0.6f), t0 + 3.0f, t1, 0.0f, 7.4f, 24);
				greenery(b, end.at(1.0f, 0.0f, 2.2f), end.at(end.width - 0.6f, 0.0f, 2.2f), 3.6f, 6.4f, 34);
			}
			// Its dormers: one on the shop's side, two on the other.
			const V3 low = k > 0.0f ? F : mirrored(E), to = k > 0.0f ? E : mirrored(F), up = k > 0.0f ? S : mirrored(S);
			const WallSide eaves = { { low.x, low.y, 0.0f }, unit(V3{ to.x - low.x, to.y - low.y, 0.0f }), 35.0f };
			const float deep = -dot(up - low, eaves.out()), rise = (top - 34.4f) / deep;
			dormers(b, eaves, -5.4f, k > 0.0f ? Spots{ { 10.6f, 34.4f + 4.0f * rise } } : Spots{ { 9.0f, 34.4f + 4.0f * rise }, { 24.0f, 34.4f + 4.0f * rise } }, { k > 0.0f ? 6.6f : 5.6f, 6.0f, rise, 0.32f, 0.0f, { k > 0.0f ? 4.6f : 3.6f, 4.0f, 2, 1, sand, kPane, 0.0f } }, kLimewash, sand, kRoseTiles, 0x1u);
		}
		{
			const float w = end.width;
			band(end, 0.0f, w, 23.4f, 25.8f, "ssss");
			band(end, 0.0f, w, 12.6f, 15.2f, "ssss");
			band(end, 0.0f, w, e - 0.6f, 39.6f, k > 0.0f ? "  vv" : "vv  ");
			const Spots high = { { at(end, 4.0f), 30.2f }, { at(end, 11.0f), 30.2f } };
			glaze(b, end, high, { 2.6f, 6.4f, 1, 2, kPaleFrame, kPane, 0.5f }, k > 0.0f ? 0x2u : 0x1u);
			nailed(b, end, high, 2.6f, 6.4f, k > 0.0f ? 0x1u : 0x2u);
			glaze(b, end, { { at(end, 11.6f), 19.6f } }, { 3.0f, 5.6f, 1, 2, kPaleFrame, kPane, 0.5f });
			shutters(b, end, { { at(end, 11.6f), 19.6f } }, 3.0f, 5.6f, kBottleGreen);
			if (k > 0.0f)
				glassDoor(b, end, at(end, 4.4f), 13.4f, 5.0f, 8.8f, kPaleFrame, wood);
			b.use(kBottleGreen);
			b.plaque(end.at(at(end, 12.8f), 43.0f), end.right, kUp, 2.6f, 4.0f, 0.4f);
			ivy(b, movedOut(end, 0.6f), 0.0f, w, 0.0f, 7.6f, 24);
		}
		{
			const float w = rear.width;
			band(rear, 0.0f, w, e - 0.6f, 39.6f, k > 0.0f ? "vv  " : "  vv");
			b.use(kBottleGreen);
			b.plaque(rear.at(at(rear, 4.2f), 42.6f), rear.right, kUp, 3.6f, 3.6f, 0.4f);
			const Spots pair = { { at(rear, 5.0f), 30.0f }, { at(rear, 10.8f), 30.0f } }, low = { { at(rear, 5.0f), 20.4f }, { at(rear, 10.8f), 20.4f } };
			if (k < 0.0f)
			{
				rustic(rear, pair, 0x1u, 0x2u);
				glaze(b, rear, low, { 3.0f, 5.0f, 1, 2, wood, kPane, 0.4f }, 0x2u);
				greenery(b, rear.at(0.6f, 0.0f, 2.2f), rear.at(w - 0.6f, 0.0f, 2.2f), 3.6f, 6.4f, 34);
			}
			else
			{
				panel(b, rear, 0.6f, w - 0.6f, 0.0f, e, beige);
				glaze(b, rear, pair, sandy, 0x2u, 0x1u);
				glaze(b, rear, low, sandy, 0x1u, 0x2u);
				glaze(b, rear, { { 8.0f, 11.6f } }, sandy, 1u);
				nailed(b, rear, low, 3.6f, 5.4f, 0x2u);
			}
			sticks(b, rear, { { 0.0f, 25.2f, w, 25.2f }, { 0.0f, 16.0f, w, 16.0f } }, wood, 0.9f, 0.4f);
		}
	}
	const WallSide nose = wallOf(plan, 0u);
	{
		const float m = nose.width * 0.5f;
		sticks(b, nose, { { 0.0f, e, 13.0f, e }, { m, e, m, 43.0f }, { m, e, 2.6f, 38.6f }, { m, e, 10.4f, 38.6f } }, wood, 0.8f);
		rustic(nose, { { m - 2.9f, 30.2f }, { m + 2.9f, 30.2f } }, 0x1u, 0x2u);
		const Spots mid = { { m - 3.4f, 20.6f }, { m + 3.4f, 20.6f } };
		glaze(b, nose, mid, { 2.8f, 4.4f, 1, 1, kPaleFrame, kPane, 0.4f }, 0x2u);
		shutters(b, nose, mid, 1.9f, 4.4f, kBottleGreen);
		archDoors(b, nose, { { m, 0.0f } }, 6.0f, 11.0f, { 0.17f, 0.15f, 0.095f, 0.7f, 0.0f, Wood }, kFieldStone, -1.0f, 0.9f);
	}
	chimney(b, -8.4f, -6.2f, 44.0f, 56.4f, 4.8f, 6.0f, kChimneyBrick, 0);
	stovepipes(b, { { -4.0f, 25.4f, 40.0f }, { -7.4f, 27.4f, 40.0f } }, 9.6f, 0.8f);

	{
		// Balconies of boards, and the stair: a landing at a door, a few steps, a landing, down to the ground.
		const Aside aside(b);
		b.on("CBGERBL01A", "CBGERBL01A");
		for (const WallSide &s : { nose, wallOf(plan, 5u) })
			for (float z : { 15.6f, 25.6f })
				balcony(b, s, s.width * 0.5f - 6.2f, s.width * 0.5f + 6.2f, z, 3.0f, 5.0f, rail);
		balcony(b, wallOf(plan, 2u), 1.0f, 15.4f, 16.6f, 3.0f, 5.0f, rail);
		const WallSide end = wallOf(plan, 3u);
		const V3 out = end.out();
		const float z = 13.2f, low = 9.4f;
		auto flatOf = [](V3 p) { return P2{ p.x, p.y }; };
		b.tint = rail;
		b.plate({ flatOf(end.at(0.4f, 0.0f, 7.2f)), flatOf(end.at(16.0f, 0.0f, 7.2f)), flatOf(end.at(16.0f, 0.0f, 0.4f)), flatOf(end.at(0.4f, 0.0f, 0.4f)) }, z - 0.8f, z);
		const V3 l0 = { -20.4f, 13.6f, low }, l1 = { -22.4f, 4.8f, low }, l2 = { -29.4f, 7.2f, low }, l3 = { -27.4f, 15.6f, low };
		b.plate({ flatOf(l0), flatOf(l3), flatOf(l2), flatOf(l1) }, low - 0.8f, low);
		steps(b, { -23.6f, 14.2f, low }, end.at(16.0f, z, 3.8f), out, 6.4f, 4, rail);
		const V3 g = { -36.6f, 13.6f, 0.0f };
		steps(b, g, (l2 + l3) * 0.5f, unit(l3 - l2), 7.6f, 8, rail);
		b.tint = wood;
		for (V3 p : { end.at(1.0f, 0.0f, 6.6f), end.at(15.4f, 0.0f, 6.6f), l2 + V3{ 0.6f, 0.2f, -low }, l3 + V3{ 0.6f, -0.4f, -low } })
			b.box(p.x - 0.55f, p.x + 0.55f, p.y - 0.55f, p.y + 0.55f, -0.2f, p.x < -24.0f ? low - 0.4f : z - 0.4f);
		const V3 a = end.at(0.6f, z, 7.0f), c = end.at(16.0f, z, 7.0f), h = unit(l3 - l2) * 3.7f;
		carvedRail(b, end.at(0.6f, z, 0.3f), a, 4.8f, rail);
		carvedRail(b, a, c, 4.8f, rail);
		carvedRail(b, c, l3, 4.8f, rail);
		carvedRail(b, l1, l2, 4.8f, rail);
		carvedRail(b, l2, g - h, 4.8f, rail);
		carvedRail(b, l3, g + h, 4.8f, rail);
	}

	const Line eaves = { { 30.0f, -7.0f }, { 30.0f, 7.0f }, { 23.4f, 18.2f }, { -8.2f, 33.0f }, { -17.0f, 17.6f }, { -22.0f, 0.0f }, { -17.0f, -17.6f }, { -8.2f, -33.0f }, { 23.4f, -18.2f } };
	teamBand(b, eaves, 33.4f, 1.9f, 0.9f);
	coils(b, { F + kUp * 1.2f, E + kUp * 1.2f });
	coils(b, { mirrored(E) + kUp * 1.2f, mirrored(F) + kUp * 1.2f });
	sandbags(b, { 21.0f, 21.0f, 0.0f }, { 15.0f, 24.0f, 0.0f });
	sandbags(b, { 31.8f, -7.0f, 0.0f }, { 31.8f, 7.0f, 0.0f });
	sandbags(b, { 20.0f, -20.8f, 0.0f }, { -5.0f, -32.6f, 0.0f });
	coils(b, { { -17.6f, -17.0f, 0.2f }, { -22.8f, -1.0f, 0.2f } });
	flagOfTheirs(b, { 10.45f, 1.2f, 46.4f });
}

// A corner of grey blocks with ledges, striped awnings, balconies of iron: apartments.
void cornerFlats(Builder &b)
{
	begin(b);
	b.gives(20.0f, 15.0f, 18.0f);
	b.gives(-22.0f, -34.0f, 18.0f);
	b.gives(-24.0f, 30.0f, 15.0f);
	const Line plan = { { 22.0f, -16.4f }, { 22.0f, 16.4f }, { -17.6f, 38.6f }, { -33.4f, 11.0f }, { -12.0f, 0.0f }, { -33.4f, -11.0f }, { -17.6f, -38.6f } };
	const Tint block = { 0.50f, 0.475f, 0.425f, 0.9f, 0.0f, Concrete }, dark = { 0.27f, 0.255f, 0.225f, 0.9f, 0.0f, Plaster }, trim = { 0.45f, 0.45f, 0.41f, 0.85f, 0.0f, Concrete }, sash = { 0.55f, 0.59f, 0.56f, 0.7f, 0.0f, Plaster }, brick = { 0.31f, 0.195f, 0.14f, 0.92f, 0.0f, Brick, 0.22f, 0.19f, 0.16f }, clay = { 0.42f, 0.255f, 0.22f, 0.78f, 0.0f, Tiles };
	const Cover tiles = { clay, 3.27f, 0.42f };
	const float e = 36.6f, z = 35.4f, top = 55.2f;
	standing(b, plan, -0.3f, e, block);
	footing(b, plan, 3.4f, brick, 0.4f);
	for (float h : { 12.4f, 24.2f })
		ledge(b, plan, h, 1.4f, 0.9f, trim);
	ledge(b, plan, 35.0f, 1.6f, 1.2f, trim);
	const V3 F = { 23.8f, 17.4f, z }, E = { -18.0f, 40.7f, z }, B = { -35.3f, 11.4f, z }, N = { -13.6f, 0.0f, z }, P = { 9.4f, 5.6f, top }, R = { -27.6f, 25.6f, top };
	for (const Ring &r : { Ring{ F, E, R, P }, Ring{ B, N, P, R } })
	{
		slope(b, r, tiles, dark);
		slope(b, mirrored(r), tiles, dark);
	}
	slope(b, { mirrored(F), F, P, mirrored(P) }, tiles, dark);
	slope(b, toPoint(N, kRight, mirrored(P), P), tiles, dark);
	capped(b, F + kUp * 0.3f, P + kUp * 0.3f, clay, 0.95f);
	capped(b, mirrored(F) + kUp * 0.3f, mirrored(P) + kUp * 0.3f, clay, 0.95f);
	capped(b, P + kUp * 0.2f, mirrored(P) + kUp * 0.2f, clay);
	capped(b, P + kUp * 0.2f, R + kUp * 0.2f, clay);
	capped(b, mirrored(P) + kUp * 0.2f, mirrored(R) + kUp * 0.2f, clay);
	const float rise = (top - z) / 15.3f;

	for (float k : { 1.0f, -1.0f })
	{
		const WallSide side = wallOf(plan, k > 0.0f ? 1u : 6u), end = wallOf(plan, k > 0.0f ? 2u : 5u), inner = wallOf(plan, k > 0.0f ? 3u : 4u);
		auto at = [&](const WallSide &s, float a) { return k > 0.0f ? a : s.width - a; };
		peak(b, end.at(0.0f, e - 0.1f), end.at(end.width, e - 0.1f), end.at(end.width * 0.5f, top - 1.0f), block);
		for (const WallSide &s : { side, end, inner })
			joints(b, s, 4.8f, 34.6f, 13, dark);
		const Pane pane = { 3.0f, 5.8f, 2, 3, sash, kCurtained, 0.7f }, little = { 2.5f, 3.0f, 1, 1, sash, kCurtained, 0.6f }, low = { 3.4f, 5.0f, 1, 1, dark, kCurtained, 0.6f };
		const Spots big = { { at(side, 4.4f), 30.0f }, { at(side, 11.0f), 30.0f }, { at(side, 34.6f), 30.0f }, { at(side, 41.0f), 30.0f }, { at(side, 4.4f), 18.6f }, { at(side, 11.0f), 18.6f }, { at(side, 34.6f), 18.6f }, { at(side, 41.0f), 18.6f } };
		hooded(b, side, big, pane, k > 0.0f ? 0x65u : 0x9au, k > 0.0f ? 0x90u : 0x41u, 0x24u);
		hooded(b, side, { { at(side, 19.6f), 29.8f }, { at(side, 26.0f), 29.8f } }, little, 0x2u);
		glaze(b, side, { { at(side, 34.6f), 8.0f }, { at(side, 40.6f), 8.0f } }, low, 0x1u, 0x2u, kLace);
		glaze(b, side, { { at(side, 7.6f), 8.0f } }, { 5.4f, 5.6f, 1, 0, dark, kCurtained, 0.7f }, 1u);
		if (k > 0.0f)
		{
			yardDoors(b, side, 21.4f, 0.0f, 5.4f, 9.0f, { 0.20f, 0.175f, 0.155f, 0.7f, 0.0f, Plaster }, { 0.115f, 0.11f, 0.105f, 0.7f, 0.0f, Plaster });
			canopy(b, side, 14.4f, 28.0f, barrel(17.0f, 3.6f, 4.6f), 7, kStripeBlue, kStripeRed);
			for (P2 p : { P2{ 4.4f, 34.0f }, P2{ 11.0f, 34.0f }, P2{ 4.4f, 22.6f } })
				canopy(b, side, p.x - 2.5f, p.x + 2.5f, barrel(p.y, 2.0f, 2.4f), 5, kStripeBlue, kStripeRed);
			chimney(b, -7.2f, 26.4f, 39.0f, 55.4f, 5.6f, 5.6f, kChimneyBrick, 0);
		}
		else
		{
			flowerBoxes(b, side, { { at(side, 22.8f), 25.0f } }, 17.0f, dark, 2.4f);
			glaze(b, side, { { 22.8f, 18.6f } }, { 8.0f, 6.0f, 3, 1, sash, kPane, 0.7f });
			const WallSide eaves = { { E.x, -E.y, 0.0f }, unit(V3{ F.x - E.x, E.y - F.y, 0.0f }), 47.0f };
			dormers(b, eaves, -4.6f, { { 13.0f, z + 3.6f * rise }, { 31.0f, z + 3.6f * rise } }, { 5.6f, 5.8f, rise, 0.36f, 0.0f, { 3.6f, 3.8f, 1, 1, sash, kPane, 0.0f } }, block, dark, tiles, 0x1u);
		}
		const Spots doors = { { at(end, 4.0f), 30.4f }, { at(end, 10.8f), 30.4f }, { at(end, 20.4f), 30.4f }, { at(end, 27.4f), 30.4f }, { at(end, 5.4f), 18.4f }, { at(end, 26.6f), 18.4f } };
		glaze(b, end, doors, { 3.6f, 6.8f, 1, 1, trim, kPane, 0.5f }, 0x13u, 0x2cu, { 0.055f, 0.10f, 0.15f, 0.7f });
		nailed(b, end, doors, 3.6f, 6.8f, 0x28u);
		hooded(b, end, { { at(end, 13.0f), 18.6f }, { at(end, 19.6f), 18.6f } }, little, 0x1u);
		glaze(b, end, { { at(end, 5.4f), 8.0f }, { at(end, 15.6f), 8.0f }, { at(end, 26.0f), 8.0f } }, low, 0x5u);
		hooded(b, end, { { 11.4f, 43.0f }, { 20.4f, 43.0f } }, { 3.0f, 5.0f, 1, 1, sash, kPane, 0.6f }, k > 0.0f ? 1u : 2u);
		ironBalcony(b, end, at(end, k > 0.0f ? 7.6f : 7.6f) - 6.8f, at(end, 7.6f) + 6.8f, 26.0f);
		if (k > 0.0f)
			ironBalcony(b, end, 0.8f, 14.4f, 14.2f);
		hooded(b, inner, { { at(inner, 6.0f), 30.0f }, { at(inner, 15.6f), 30.0f } }, { 4.4f, 5.8f, 2, 2, sash, kCurtained, 0.7f }, 0x2u);
		hooded(b, inner, { { at(inner, 6.0f), 18.8f } }, little, 0u);
		glaze(b, inner, { { at(inner, 15.6f), 18.8f } }, { 5.0f, 6.0f, 1, 0, trim, kPane, 0.5f });
		glaze(b, inner, { { at(inner, 10.0f), 8.0f } }, { 7.0f, 5.0f, 2, 0, dark, kPane, 0.6f });
	}
	{
		const WallSide s = wallOf(plan, 0u);
		const float m = s.width * 0.5f;
		joints(b, s, 4.8f, 34.6f, 13, dark);
		archDoors(b, s, { { m, 0.0f } }, 9.6f, 11.0f, { 0.33f, 0.09f, 0.11f, 0.65f, 0.0f, Plaster }, { 0.27f, 0.085f, 0.095f, 0.7f, 0.0f, Plaster }, 3.6f, 0.8f);
		ironBalcony(b, s, m - 7.4f, m + 7.4f, 14.2f);
		ironBalcony(b, s, m - 7.4f, m + 7.4f, 26.0f);
		hooded(b, s, { { m - 4.4f, 18.8f }, { m + 4.4f, 18.8f } }, { 3.4f, 6.6f, 2, 3, sash, kCurtained, 0.0f }, 0x1u, 0x2u);
		glaze(b, s, { { m, 30.6f } }, { 6.4f, 7.0f, 1, 0, trim, kPane, 0.0f });
		const Spots small = { { 3.0f, 31.6f }, { 6.4f, 31.6f }, { s.width - 6.4f, 31.6f }, { s.width - 3.0f, 31.6f }, { 3.0f, 19.8f }, { 6.4f, 19.8f }, { s.width - 6.4f, 19.8f }, { s.width - 3.0f, 19.8f } };
		glaze(b, s, small, { 1.9f, 3.2f, 0, 1, sash, kCurtained, 0.5f }, 0x5au);
		flowerBoxes(b, s, { { 4.7f, 28.0f }, { 4.7f, 16.4f }, { s.width - 4.7f, 28.0f } }, 7.0f, dark, 2.0f);
		glaze(b, s, { { 3.0f, 7.4f }, { 7.4f, 7.4f }, { s.width - 7.4f, 7.4f }, { s.width - 3.0f, 7.4f } }, { 2.4f, 4.4f, 1, 1, dark, kCurtained, 0.6f }, 0x6u);
	}
	teamBand(b, { { 23.0f, -17.0f }, { 23.0f, 17.0f }, { -17.8f, 40.0f }, { -34.6f, 11.2f }, { -13.0f, 0.0f }, { -34.6f, -11.2f }, { -17.8f, -40.0f } }, 33.4f, 1.9f, 1.0f);
	coils(b, { F + kUp * 1.2f, E + kUp * 1.2f });
	coils(b, { mirrored(E) + kUp * 1.2f, mirrored(F) + kUp * 1.2f });
	coils(b, { { -19.0f, 40.8f, 0.2f }, { -34.0f, 14.0f, 0.2f } });
	sandbags(b, { 24.6f, -15.0f, 0.0f }, { 24.6f, 15.0f, 0.0f });
	sandbags(b, { 12.0f, 24.4f, 0.0f }, { 8.0f, 26.6f, 0.0f });
	sandbags(b, { 19.0f, -20.6f, 0.0f }, { -14.0f, -39.0f, 0.0f });
	flagOfTheirs(b, { 8.45f, 1.0f, 46.4f });
}

// The same corner in white over a high foot of ivy: a round front with a terrace and two flights of steps, hipped ends, brown tiles.
void cornerOverTerrace(Builder &b)
{
	begin(b);
	b.gives(24.0f, 14.0f, 18.0f);
	b.gives(-20.0f, -34.0f, 18.0f);
	b.gives(-26.0f, 24.0f, 15.0f);
	const Line plan = { { 29.0f, -8.4f }, { 30.8f, 0.0f }, { 29.0f, 8.4f }, { 22.4f, 16.0f }, { -17.2f, 38.8f }, { -33.0f, 11.2f }, { -11.8f, 0.0f }, { -33.0f, -11.2f }, { -17.2f, -38.8f }, { 22.4f, -16.0f } };
	const Tint white = { 0.76f, 0.75f, 0.74f, 0.9f, 0.0f, Plaster }, wood = { 0.235f, 0.17f, 0.15f, 0.85f, 0.0f, Wood }, trim = { 0.53f, 0.54f, 0.50f, 0.85f, 0.0f, Plaster }, blue = { 0.255f, 0.345f, 0.40f, 0.65f, 0.0f, Plaster }, slate = { 0.17f, 0.17f, 0.195f, 0.7f, 0.0f, Plaster }, clay = { 0.305f, 0.21f, 0.16f, 0.8f, 0.0f, Tiles }, rubble = { 0.33f, 0.315f, 0.27f, 0.92f, 0.0f, Stone, 0.16f, 0.17f, 0.12f };
	const Cover tiles = { clay, 3.27f, 0.42f };
	const float e = 38.6f, z = 37.6f, top = 57.0f;
	standing(b, plan, 8.0f, e, white);
	standing(b, grown(plan, 0.5f), -0.5f, 9.4f, rubble);
	b.tint = trim;
	b.loft({ flat(grown(plan, 0.5f), 9.3f), flat(grown(plan, 0.8f), 9.6f), flat(plan, 10.0f) }, false, false);
	const V3 C0 = { 32.6f, 0.0f, z }, C = { 30.6f, 9.4f, z }, F = { 23.9f, 17.7f, z }, E = { -17.4f, 40.9f, z }, B = { -35.0f, 11.4f, z }, N = { -13.4f, 0.0f, z }, P0 = { 12.6f, 0.0f, top }, P = { 10.2f, 5.7f, top }, R = { -17.6f, 20.4f, top };
	for (const Ring &r : { Ring{ C0, C, P, P0 }, Ring{ C, F, P }, Ring{ F, E, R, P }, Ring{ E, B, R }, Ring{ B, N, P, R }, toPoint(N, P0 - P, P0, P) })
	{
		slope(b, r, tiles, wood);
		slope(b, mirrored(r), tiles, wood);
	}
	for (float k : { 1.0f, -1.0f })
	{
		auto side = [&](V3 p) { return V3{ p.x, p.y * k, p.z + 0.25f }; };
		capped(b, side(P0), side(P), clay);
		capped(b, side(P), side(R), clay);
		capped(b, side(E), side(R), clay, 0.95f);
		capped(b, side(B), side(R), clay, 0.95f);
	}
	b.tint = kLead; // gutters
	b.loft({ flat(grown(plan, 0.4f), z - 1.4f), flat(grown(plan, 1.5f), z - 0.6f), flat(grown(plan, 1.5f), z + 0.1f) }, false, false);

	const Pane pane = { 3.0f, 5.6f, 1, 3, trim, kCurtained, 0.7f }, slim = { 2.6f, 5.8f, 1, 2, trim, kLace, 0.6f };
	// A whole wall of small white panes in blue bars.
	auto lattice = [&](const WallSide &s, const Spots &at, float w, float h, int cols, uint32_t lamps) {
		glaze(b, s, at, { w, h, cols * 2 - 1, 3, kPaleFrame, kCurtained, 0.5f }, lamps, 0u);
		put(b, s, at);
		b.tint = blue;
		for (float q : { -0.5f, 0.0f, 0.5f })
			b.plaque(s.at(at[0].x, at[0].y + h * q), s.right, kUp, w + 0.9f, 0.7f, 0.65f);
		b.use(blue);
	};
	auto dimShutters = [&](const WallSide &s, const Spots &at, uint32_t lamps) {
		glaze(b, s, at, { 2.6f, 3.0f, 1, 1, slate, kCurtained, 0.5f }, lamps);
		shutters(b, s, at, 2.6f, 3.0f, slate);
	};
	auto timber = [&](const WallSide &s, const std::vector<float> &posts) {
		b.use(wood);
		for (float h : { 14.6f, 25.6f, 36.8f })
			b.plaque(s.at(s.width * 0.5f, h), s.right, kUp, s.width, 0.95f, 0.5f);
		for (float a : posts)
			b.plaque(s.at(a, 23.6f), s.right, kUp, 0.95f, 27.6f, 0.5f);
	};
	for (float k : { 1.0f, -1.0f })
	{
		const WallSide bow = wallOf(plan, k > 0.0f ? 2u : 8u), side = wallOf(plan, k > 0.0f ? 3u : 7u), end = wallOf(plan, k > 0.0f ? 4u : 6u), nose = wallOf(plan, k > 0.0f ? 1u : 0u);
		auto at = [&](const WallSide &s, float a) { return k > 0.0f ? a : s.width - a; };
		{
			timber(bow, { 0.0f, bow.width });
			framing(b, bow, 0.6f, bow.width - 0.6f, 10.6f, 14.2f, "xxx", wood, 0.7f);
			lattice(bow, { { bow.width * 0.5f, 31.4f }, { bow.width * 0.5f, 20.0f } }, 5.2f, 8.4f, 2, k > 0.0f ? 1u : 2u);
			ivy(b, movedOut(bow, 0.5f), 0.0f, bow.width, -0.4f, 9.4f, 30);
		}
		{
			timber(side, { 0.0f, at(side, 13.6f), at(side, 29.6f), side.width });
			framing(b, side, 0.6f, side.width - 0.6f, 10.6f, 14.2f, "xxxxxxxxxxx", wood, 0.7f);
			const Spots left = { { at(side, 3.8f), 31.0f }, { at(side, 10.0f), 31.0f }, { at(side, 3.8f), 19.8f }, { at(side, 10.0f), 19.8f }, { at(side, 33.4f), 31.0f }, { at(side, 40.6f), 31.0f }, { at(side, 33.4f), 19.8f }, { at(side, 40.6f), 19.8f } };
			hooded(b, side, left, pane, k > 0.0f ? 0xa9u : 0x56u, k > 0.0f ? 0x54u : 0x21u, 0x82u);
			lattice(side, { { at(side, 21.6f), 31.2f } }, 8.6f, 8.6f, 3, 1u);
			ivy(b, movedOut(side, 0.5f), at(side, k > 0.0f ? 9.6f : 38.0f) - 7.0f, at(side, k > 0.0f ? 9.6f : 38.0f) + 7.0f, -0.4f, 9.4f, 40);
			if (k > 0.0f)
			{
				dimShutters(side, { { 21.4f, 21.0f } }, 1u);
				ivy(b, movedOut(side, 0.5f), 28.0f, side.width, -0.4f, 9.4f, 46);
				yardDoors(b, movedOut(side, 0.4f), 21.6f, -0.3f, 5.6f, 8.8f, { 0.19f, 0.165f, 0.15f, 0.7f, 0.0f, Plaster }, { 0.12f, 0.115f, 0.11f, 0.7f, 0.0f, Plaster });
				canopy(b, side, 15.2f, 28.0f, barrel(14.8f, 3.6f, 4.8f), 7, kStripePurple, kStripeGold);
				flowerBoxes(b, side, { { 21.4f, 16.4f } }, 8.0f, wood, 1.8f);
				for (P2 p : { P2{ 3.8f, 35.2f }, P2{ 10.0f, 35.2f }, P2{ 3.8f, 24.0f } })
					canopy(b, side, p.x - 2.5f, p.x + 2.5f, barrel(p.y, 2.0f, 2.4f), 5, kStripePurple, kStripeGold);
			}
			else
			{
				lattice(side, { { at(side, 21.6f), 20.0f } }, 8.6f, 8.6f, 3, 0u);
				ivy(b, movedOut(side, 0.5f), 14.0f, side.width, -0.4f, 9.4f, 64);
				flowerBoxes(b, side, { { at(side, 21.6f), 26.2f } }, 14.0f, wood, 2.2f);
				const WallSide eaves = { { E.x, -E.y, 0.0f }, unit(V3{ F.x - E.x, E.y - F.y, 0.0f }), 47.0f };
				const float rise = (top - z) / 17.6f;
				dormers(b, eaves, -5.0f, { { 13.0f, z + 4.2f * rise }, { 31.0f, z + 4.2f * rise } }, { 5.6f, 5.8f, rise, 0.36f, 0.0f, { 3.6f, 3.8f, 1, 1, trim, kPane, 0.0f } }, wood, wood, tiles, 0x2u);
			}
		}
		{
			timber(end, { 0.0f, end.width * 0.5f, end.width });
			framing(b, end, 0.6f, end.width - 0.6f, 10.6f, 14.2f, "xxxxxxxx", wood, 0.7f);
			if (k > 0.0f)
			{
				lattice(end, { { 7.4f, 31.2f }, { 24.0f, 31.2f } }, 5.2f, 8.4f, 2, 2u);
				glaze(b, end, { { 4.4f, 20.0f }, { 10.4f, 20.0f } }, slim, 0x1u);
				dimShutters(end, { { 24.0f, 20.6f } }, 0u);
				nailed(b, end, { { 4.4f, 20.0f }, { 10.4f, 20.0f } }, 2.6f, 5.8f, 0x2u);
			}
			else
			{
				const Spots four = { { 4.4f, 31.0f }, { 11.0f, 31.0f }, { 20.4f, 31.0f }, { 27.0f, 31.0f }, { 4.4f, 20.0f }, { 27.0f, 20.0f } };
				glaze(b, end, four, slim, 0x19u);
				nailed(b, end, four, 2.6f, 5.8f, 0x24u);
				lattice(end, { { 15.8f, 20.0f } }, 7.6f, 8.0f, 3, 1u);
			}
			const WallSide foot = movedOut(end, 0.5f);
			ivy(b, foot, 0.0f, end.width, -0.4f, 9.6f, 90);
			ironBalcony(b, end, at(end, 8.0f) - 7.4f, at(end, 8.0f) + 7.4f, 26.2f);
		}
		{
			timber(nose, { 0.0f, nose.width });
			dimShutters(nose, { { nose.width * 0.5f, 31.4f } }, k > 0.0f ? 1u : 0u);
			archDoors(b, nose, { { nose.width * 0.5f, 10.0f } }, 5.8f, 12.0f, { 0.34f, 0.075f, 0.085f, 0.65f, 0.0f, Plaster }, { 0.44f, 0.38f, 0.29f, 0.92f, 0.0f, Stone, 0.27f, 0.23f, 0.17f }, 3.0f, 1.3f);
			ironBalcony(b, nose, 0.3f, nose.width - 0.3f, 26.2f, 2.6f);
		}
	}
	for (size_t i : { 5u, 6u })
	{
		const WallSide s = wallOf(plan, i);
		timber(s, { s.width * 0.5f });
		framing(b, s, 0.6f, s.width - 0.6f, 10.6f, 14.2f, "xxxxxx", wood, 0.7f);
		hooded(b, s, { { 6.0f, 31.0f }, { 17.4f, 31.0f } }, { 4.4f, 5.6f, 2, 2, trim, kCurtained, 0.7f }, i == 5u ? 1u : 2u);
		dimShutters(s, { { i == 5u ? 6.0f : 17.4f, 20.6f } }, 0u);
		hooded(b, s, { { i == 5u ? 17.4f : 6.0f, 20.0f } }, pane, 1u);
		ivy(b, movedOut(s, 0.5f), 0.0f, s.width, -0.4f, 9.4f, 54);
	}
	{
		// The terrace, flagged, with a flight of steps down either side.
		const Line stand = { { 31.0f, -9.4f }, { 37.6f, -11.0f }, { 40.8f, -5.6f }, { 41.8f, 0.0f }, { 40.8f, 5.6f }, { 37.6f, 11.0f }, { 31.0f, 9.4f }, { 31.4f, 0.0f } };
		b.tint = rubble;
		b.loft({ flat(stand, -0.5f), flat(stand, 9.2f) }, false, false);
		b.tint = kDirtyConcrete;
		b.loft({ flat(grown(stand, 0.4f), 9.0f), flat(grown(stand, 0.4f), 9.8f), flat(grown(stand, -0.4f), 9.8f) }, false, false);
		b.tint = { 0.42f, 0.42f, 0.38f, 0.92f, 0.0f, Stone, 0.62f, 0.61f, 0.56f };
		++b.shape;
		b.face(flat(grown(stand, -0.3f), 9.8f));
		for (size_t i = 1; i < 5u; ++i)
		{
			const WallSide s = wallOf(stand, i);
			fence(b, s.at(0.0f, 9.8f, -0.5f), s.at(s.width, 9.8f, -0.5f), 4.2f);
			ivy(b, s, 0.0f, s.width, -0.4f, 8.8f, 22);
		}
		for (float k : { 1.0f, -1.0f })
		{
			const V3 up = { 34.3f, 10.0f * k, 9.8f }, down = { 28.6f, 18.4f * k, 0.0f }, over = unit(V3{ 6.6f, 1.6f * k, 0.0f });
			steps(b, down, up, over, 6.8f, 8, { 0.40f, 0.395f, 0.37f, 0.9f, 0.0f, Concrete }, 0.7f, true);
			for (float o : { -3.2f, 3.2f })
				fence(b, up + over * o, down + over * o, 4.0f);
		}
	}
	teamBand(b, grown(plan, 1.2f), 36.4f, 1.9f, 0.6f);
	coils(b, { F + kUp * 1.2f, E + kUp * 1.2f });
	coils(b, { mirrored(E) + kUp * 1.2f, mirrored(F) + kUp * 1.2f });
	coils(b, { { -19.0f, 40.8f, 0.2f }, { -34.0f, 14.0f, 0.2f } });
	sandbags(b, { 36.4f, 8.0f, 9.8f }, { 39.6f, 0.0f, 9.8f }, 2);
	sandbags(b, { 39.6f, 0.0f, 9.8f }, { 36.4f, -8.0f, 9.8f }, 2);
	sandbags(b, { 19.0f, -20.6f, 0.0f }, { -14.0f, -39.6f, 0.0f });
	flagOfTheirs(b, { 2.95f, 8.1f, 46.4f });
}

// Two rows of houses that meet at a right angle, no two bays alike: pink timber, tall windows of green leads, cream plaster, yards behind great doors.
void quarter(Builder &b)
{
	begin(b);
	b.gives(20.0f, 26.0f, 18.0f);
	b.gives(24.0f, -20.0f, 17.0f);
	b.gives(-24.0f, -26.0f, 16.0f);
	const Tint cream = { 0.66f, 0.62f, 0.42f, 0.9f, 0.0f, Plaster }, pink = { 0.64f, 0.51f, 0.45f, 0.9f, 0.0f, Plaster }, apricot = { 0.62f, 0.46f, 0.32f, 0.9f, 0.0f, Plaster }, green = { 0.40f, 0.44f, 0.35f, 0.88f, 0.0f, Concrete }, olive = { 0.50f, 0.49f, 0.38f, 0.9f, 0.0f, Plaster }, grey = { 0.45f, 0.445f, 0.43f, 0.9f, 0.0f, Concrete }, black = { 0.17f, 0.145f, 0.12f, 0.85f, 0.0f, Wood }, rubble = { 0.38f, 0.355f, 0.32f, 0.92f, 0.0f, Stone, 0.52f, 0.50f, 0.45f }, gate = { 0.33f, 0.25f, 0.17f, 0.75f, 0.0f, Wood }, jamb = { 0.34f, 0.295f, 0.235f, 0.8f, 0.0f, Plaster }, gutter = { 0.255f, 0.255f, 0.225f, 0.7f, 0.0f, Concrete }, leads = { 0.52f, 0.56f, 0.45f, 0.7f, 0.0f, Plaster }, clay = { 0.40f, 0.25f, 0.205f, 0.78f, 0.0f, Tiles };
	const Cover tiles = { clay, 3.27f, 0.42f };
	const Line plan = { { 26.6f, -27.0f }, { 26.6f, 2.4f }, { 23.6f, 2.4f }, { 23.6f, 30.6f }, { -6.0f, 30.6f }, { -6.0f, 1.2f }, { -28.4f, 1.2f }, { -28.4f, -32.4f }, { 1.4f, -32.4f }, { 1.4f, -27.0f } };
	const float e = 42.6f, z = 41.6f, top = 60.2f, rx = 11.6f, ry = -16.6f;
	standing(b, plan, -0.3f, e, olive);
	peak(b, { 26.4f, 30.6f, z }, { -7.0f, 30.6f, z }, { rx - 1.2f, 30.6f, top - 1.0f }, cream);
	peak(b, { -28.4f, 2.0f, z }, { -28.4f, -33.0f, z }, { -28.4f, -15.6f, top - 1.0f }, olive);
	// Four long slopes round the bend.
	const V3 o0 = { 30.6f, -31.0f, z }, o1 = { 30.6f, 33.2f, z }, r0 = { rx, ry, top }, r1 = { rx, 33.2f, top }, i0 = { -7.4f, 2.6f, z }, i1 = { -7.4f, 33.2f, z }, w0 = { -30.0f, 2.6f, z }, w1 = { -30.0f, -35.8f, z }, r2 = { -30.0f, ry, top }, s0 = { 1.6f, -35.8f, z };
	slope(b, { o0, o1, r1, r0 }, tiles, black);
	slope(b, { i1, i0, r0, r1 }, tiles, black);
	slope(b, { i0, w0, r2, r0 }, tiles, black);
	const float rise = (top - z) / 19.2f, up = z + 4.8f * rise;
	slope(b, { w1, s0, { 1.6f, ry, top }, r2 }, tiles, black);
	slope(b, { { 1.6f, -31.0f, up }, { 30.6f, -31.0f, up - 4.6f }, r0, { 1.6f, ry, top } }, tiles, black);
	capped(b, r0 + kUp * 0.2f, r1 + kUp * 0.2f, clay);
	capped(b, r0 + kUp * 0.2f, r2 + kUp * 0.2f, clay);
	capped(b, o0 + kUp * 0.3f, r0 + kUp * 0.3f, clay, 0.95f);
	b.tint = gutter; // deep gutters of lead
	b.loft({ flat(plan, z - 1.0f), flat(grown(plan, 3.2f), z + 0.1f), flat(grown(plan, 3.2f), z + 0.9f), flat(grown(plan, 1.6f), z + 1.2f) }, false, false);

	const Pane pair = { 3.8f, 4.4f, 1, 1, kPaleFrame, kCurtained, 0.7f };
	auto edge = [&](const WallSide &s, float a) {
		b.tint = black;
		b.plaque(s.at(a, e * 0.5f), s.right, kUp, 0.8f, e, 0.7f, 0.1f);
	};
	auto leadedBay = [&](const WallSide &s, float a0, float a1, uint32_t lamps, bool flowers) { // five rows of windows in green leads over a yard door
		const float w = a1 - a0, m = (a0 + a1) * 0.5f;
		panel(b, s, a0, a1, 10.6f, e, green);
		panel(b, s, a0, a1, 0.0f, 10.6f, jamb);
		const float step = (w - 1.6f) / 3.0f;
		Spots at;
		for (int i = 0; i < 5; ++i)
			for (int k = 0; k < 3; ++k)
				at.push_back({ a0 + 0.8f + step * (static_cast<float>(k) + 0.5f), 38.4f - 5.7f * static_cast<float>(i) });
		glaze(b, s, at, { step - 1.5f, 4.2f, 1, 1, leads, kCurtained, 0.3f }, lamps, (lamps << 3) & 0x5555u, kLace);
		nailed(b, s, at, step - 1.5f, 4.2f, (lamps * 5u) & ~lamps & 0x2a4au);
		yardDoors(b, s, m, 0.0f, std::min(w - 3.6f, 10.0f), 8.8f, gate, jamb);
		if (flowers)
			flowerBoxes(b, s, { { m, 11.6f } }, w - 1.6f, black, 2.6f);
	};
	auto plasterBay = [&](const WallSide &s, float a0, float a1, Tint wall, uint32_t lamps) { // pairs of white windows, field stone below
		const float m = (a0 + a1) * 0.5f, q = std::min((a1 - a0) * 0.235f, 3.6f);
		panel(b, s, a0, a1, 9.6f, e, wall);
		b.tint = rubble;
		b.plaque(s.at(m, 2.7f), s.right, kUp, a1 - a0, 5.6f, 0.5f);
		sticks(b, s, { { a0, 10.4f, a1, 10.4f } }, black, 0.8f);
		const Spots at = grid(a1 - a0 < 9.0f ? std::vector<float>{ m } : std::vector<float>{ m - q, m + q }, { 37.0f, 27.0f, 17.4f, 7.9f });
		glaze(b, s, at, pair, lamps, 0x24u, kLace);
		nailed(b, s, at, 3.8f, 4.4f, ~lamps & 0x5au);
	};
	auto timberBay = [&](const WallSide &s, float a0, float a1) { // pink between black timbers, a shop with awnings below
		const float m = (a0 + a1) * 0.5f, q = (a1 - a0) * 0.24f;
		panel(b, s, a0, a1, 20.0f, e, pink);
		panel(b, s, a0, a1, 0.0f, 20.0f, green);
		framing(b, s, a0 + 0.4f, a1 - 0.4f, 21.0f, 23.6f, "xx", { 0.29f, 0.195f, 0.15f, 0.85f, 0.0f, Wood }, 0.6f);
		framing(b, s, a0 + 0.4f, a1 - 0.4f, 31.0f, 33.6f, "xx", { 0.29f, 0.195f, 0.15f, 0.85f, 0.0f, Wood }, 0.6f);
		const Spots at = grid({ m - q, m + q }, { 37.4f, 27.2f });
		glaze(b, s, at, { 3.0f, 5.0f, 1, 2, { 0.29f, 0.195f, 0.15f, 0.85f, 0.0f, Plaster }, kCurtained, 0.5f }, 0x6u);
		glaze(b, s, { { m - q, 16.0f }, { m + q, 16.0f } }, { 3.4f, 3.6f, 1, 1, jamb, kPane, 0.5f }, 0x1u);
		canopy(b, s, a0 + 0.6f, m - 0.4f, barrel(20.4f, 2.0f, 2.6f), 5, kStripeBlue, kStripeRed);
		canopy(b, s, m + 0.4f, a1 - 0.6f, barrel(20.4f, 2.0f, 2.6f), 5, kStripeBlue, kStripeRed);
		yardDoors(b, s, m, 0.0f, (a1 - a0) * 0.6f, 8.6f, { 0.31f, 0.18f, 0.12f, 0.75f, 0.0f, Wood }, jamb);
		canopy(b, s, a0 + 0.6f, a1 - 0.6f, barrel(13.6f, 3.4f, 4.6f), 7, kStripeBlue, kStripeRed);
	};
	auto officeBay = [&](const WallSide &s, float a0, float a1, bool rails) { // great panes, an arch below
		const float w = a1 - a0, m = (a0 + a1) * 0.5f;
		panel(b, s, a0, a1, 0.0f, 19.0f, grey);
		const Spots at = { { m, 36.4f }, { m, 26.0f } };
		glaze(b, s, at, { w - 4.4f, 7.2f, 3, 2, jamb, { 0.27f, 0.29f, 0.32f, 0.12f }, 0.6f }, 0x1u);
		nailed(b, s, at, w - 4.4f, 7.2f, 0x2u);
		glaze(b, s, { { m - w * 0.2f, 15.6f }, { m + w * 0.2f, 15.6f } }, { w * 0.28f, 5.0f, 1, 1, kPaleFrame, kCurtained, 0.6f }, 0x2u);
		b.tint = { 0.40f, 0.36f, 0.30f, 0.9f, 0.0f, Concrete };
		b.plaque(s.at(m, 5.6f), s.right, kUp, w, 11.2f, 0.35f);
		archDoors(b, movedOut(s, 0.35f), { { m, 0.0f } }, w * 0.52f, 8.6f, gate, jamb, -1.0f, 0.9f);
		if (rails)
			for (float h : { 30.6f, 20.6f })
				ironBalcony(b, s, a0 + 1.0f, a1 - 1.0f, h, 2.8f, 3.6f);
	};
	{
		const WallSide a = wallOf(plan, 0u), c = wallOf(plan, 2u);
		timberBay(a, 0.0f, 14.4f);
		leadedBay(a, 14.4f, 29.4f, 0x1a43u, true);
		edge(a, 0.5f);
		edge(a, 14.4f);
		edge(a, a.width - 0.5f);
		officeBay(c, 0.0f, 14.0f, true);
		leadedBay(c, 14.0f, 28.2f, 0x2c19u, true);
		edge(c, 0.5f);
		edge(c, 14.0f);
		edge(c, c.width - 0.5f);
		const WallSide side = wallOf(plan, 1u);
		panel(b, side, 0.0f, 3.0f, 9.0f, e, apricot);
		glaze(b, side, { { 1.5f, 37.0f }, { 1.5f, 27.0f }, { 1.5f, 17.0f } }, { 1.4f, 3.0f, 0, 1, leads, kPane, 0.3f }, 0x2u);
		const WallSide gable = wallOf(plan, 3u);
		plasterBay(gable, 0.0f, 14.8f, cream, 0x86u);
		leadedBay(gable, 14.8f, 29.6f, 0x4325u, false);
		const float m = 23.6f - (rx - 1.2f);
		sticks(b, gable, { { -2.0f, 43.4f, 31.0f, 43.4f }, { 5.0f, 53.0f, 21.2f, 53.0f }, { m, 43.4f, m, 58.6f } }, black, 0.75f, 0.4f);
		hooded(b, gable, { { m - 8.6f, 47.6f }, { m - 4.0f, 47.6f }, { m + 3.4f, 47.6f }, { m + 8.0f, 47.6f } }, { 2.4f, 3.8f, 0, 1, jamb, kPane, 0.6f }, 0x5u);
		const WallSide yard = wallOf(plan, 5u), court = wallOf(plan, 4u);
		plasterBay(yard, 0.0f, 11.4f, cream, 0x29u);
		leadedBay(yard, 11.4f, 22.4f, 0x1452u, false);
		edge(yard, 11.4f);
		plasterBay(court, 0.0f, 14.6f, apricot, 0x52u);
		officeBay(court, 14.6f, 29.4f, false);
		edge(court, 14.6f);
		edge(gable, 0.5f);
		edge(gable, 14.8f);
		edge(gable, gable.width - 0.5f);
	}
	{
		const WallSide back = wallOf(plan, 6u), side = wallOf(plan, 7u), last = wallOf(plan, 9u);
		officeBay(back, 0.0f, 12.0f, false);
		leadedBay(back, 12.0f, 26.6f, 0x2911u, false);
		plasterBay(back, 26.6f, 33.6f, apricot, 0x0u);
		edge(back, 0.5f);
		edge(back, 12.0f);
		edge(back, 26.6f);
		edge(back, back.width - 0.5f);
		const float m = 16.8f;
		sticks(b, back, { { -1.0f, 43.4f, 34.6f, 43.4f }, { 9.0f, 52.6f, 25.0f, 52.6f }, { m, 43.4f, m, 58.6f } }, black, 0.75f, 0.4f);
		hooded(b, back, { { m - 8.0f, 47.4f }, { m - 3.6f, 47.4f }, { m + 3.6f, 47.4f }, { m + 8.0f, 47.4f } }, { 2.4f, 3.8f, 0, 1, jamb, kPane, 0.6f }, 0xau);
		officeBay(side, 0.0f, 14.6f, true);
		leadedBay(side, 14.6f, 29.8f, 0x0a68u, false);
		edge(side, 0.5f);
		edge(side, 14.6f);
		edge(side, side.width - 0.5f);
		leadedBay(last, 0.0f, 12.0f, 0x1225u, false);
		timberBay(last, 12.0f, 25.2f);
		edge(last, 12.0f);
		edge(last, last.width - 0.5f);
	}
	const Dormer hut = { 5.4f, 5.2f, rise, 0.22f, 0.0f, { 3.6f, 3.6f, 1, 1, kPaleFrame, kCurtained, 0.0f } };
	const WallSide street = { { o0.x, o0.y, 0.0f }, kOnFront, 64.0f };
	dormers(b, street, -4.8f, { { 24.6f, z + 3.6f * rise }, { 53.0f, z + 3.6f * rise } }, hut, leads, leads, tiles, 0x1u, 0x2u);
	dormers(b, street, -11.0f, { { 12.0f, z + 9.8f * rise }, { 39.8f, z + 9.8f * rise } }, hut, leads, leads, tiles, 0x2u);
	dormers(b, { { w1.x, w1.y, 0.0f }, kFore, 30.0f }, -6.4f, { { 8.2f, z + 5.2f * rise }, { 22.6f, z + 5.2f * rise } }, hut, leads, leads, tiles, 0x1u);

	teamBand(b, grown(plan, 1.6f), 39.6f, 1.9f, 1.0f);
	coils(b, { { 32.6f, -24.0f, 42.8f }, { 32.6f, 31.0f, 42.8f } }, 3.8f);
	coils(b, { { -28.0f, -36.0f, 42.8f }, { 0.0f, -36.0f, 42.8f } }, 3.8f);
	sandbags(b, { 28.4f, -26.0f, 0.0f }, { 28.4f, -10.0f, 0.0f });
	sandbags(b, { 25.6f, 6.0f, 0.0f }, { 25.6f, 28.0f, 0.0f });
	sandbags(b, { 20.0f, 32.6f, 0.0f }, { -4.0f, 32.6f, 0.0f });
	sandbags(b, { -30.4f, -30.0f, 0.0f }, { -30.4f, -2.0f, 0.0f });
	coils(b, { { -8.0f, 28.0f, 0.2f }, { -8.0f, 4.0f, 0.2f }, { -26.0f, 4.0f, 0.2f } });
	flagOfTheirs(b, { 9.15f, -13.8f, 49.2f });
}

// The street floors of the next two houses, two bays between pilasters: a shop and a yard door, windows over them, a cornice.
struct StreetPaint { Tint wall, pier, stone, frame, glass, gate; };
void streetFloors(Builder &b, const WallSide &s, float a0, float a1, const StreetPaint &p, bool yard)
{
	const float half = (a1 - a0) * 0.5f, q = half * 0.5f;
	panel(b, s, a0, a1, 10.2f, 20.6f, p.wall);
	panel(b, s, a0, a1, 0.0f, 10.2f, p.stone);
	b.tint = p.pier;
	repeat(b, s.right * ((a1 - a0 - 1.6f) * 0.5f), 3);
	b.plaque(s.at(a0 + 0.8f, 10.0f), s.right, kUp, 1.6f, 20.0f, 0.8f, 0.15f);
	b.use(p.pier);
	repeat(b, s.right * half, 2);
	for (float k : { -1.0f, 1.0f }) // panels beside the windows
		b.plaque(s.at(a0 + q + k * (q - 2.0f), 14.0f), s.right, kUp, 1.5f, 5.6f, 0.4f, 0.1f);
	b.use(p.stone);
	for (float z : { 10.2f, 17.9f })
		b.plaque(s.at((a0 + a1) * 0.5f, z), s.right, kUp, a1 - a0, 0.7f, 1.0f, 0.15f);
	const Spots at = { { a0 + q, 14.0f }, { a0 + half + q, 14.0f } };
	glaze(b, s, at, { 5.8f, 5.0f, 3, 1, p.frame, p.glass, 0.6f }, yard ? 0x2u : 0x1u);
	nailed(b, s, at, 5.8f, 5.0f, yard ? 0x1u : 0x2u);
	for (int i = 0; i < 2; ++i)
	{
		const float m = a0 + half * static_cast<float>(i) + q;
		if (yard && i == 0)
			yardDoors(b, s, m, 0.0f, half - 4.6f, 8.2f, { 0.21f, 0.165f, 0.12f, 0.75f, 0.0f, Wood }, { 0.16f, 0.135f, 0.115f, 0.8f, 0.0f, Plaster });
		else
			shop(b, s, m - half * 0.5f + 2.2f, m + half * 0.5f - 2.2f, 0.3f, 8.4f, 3, 1, p.gate, { 1.0f, 0.88f, 0.60f });
	}
}
// And of their backs: a workshop's window over long joints, a small one below.
void yardFloors(Builder &b, const WallSide &s, float a0, float a1, const StreetPaint &p, uint32_t lamps)
{
	const float m = (a0 + a1) * 0.5f, w = a1 - a0;
	panel(b, s, a0, a1, 10.2f, 20.6f, p.wall);
	panel(b, s, a0, a1, 0.0f, 10.2f, p.stone);
	b.tint = { p.stone.r * 0.6f, p.stone.g * 0.6f, p.stone.b * 0.6f, 0.9f };
	repeat(b, kUp * 1.9f, 5);
	sheet(b, s.at(m, 1.6f, 0.13f), s.right, kUp, w, 0.22f);
	b.use(p.stone);
	b.plaque(s.at(m, 10.2f), s.right, kUp, w, 0.7f, 0.9f, 0.15f);
	glaze(b, s, { { m, 14.4f } }, { w - 3.6f, 6.0f, std::max(static_cast<int>(w / 2.6f), 2), 2, { 0.19f, 0.215f, 0.205f, 0.7f, 0.0f, Plaster }, { 0.36f, 0.40f, 0.40f, 0.15f }, 0.5f }, lamps);
	glaze(b, s, { { m - w * 0.16f, 5.4f } }, { 4.6f, 4.6f, 1, 1, p.frame, p.glass, 0.6f }, ~lamps & 1u);
	nailed(b, s, { { m - w * 0.16f, 5.4f } }, 4.6f, 4.6f, lamps);
}
// Rows of windows under arches of brick, pale bands from one to the next.
void archedFloors(Builder &b, const WallSide &s, float a0, float a1, const std::vector<float> &across, const std::vector<float> &up, float w, float h, Tint wall, Tint band, Tint arch, Tint glass, uint32_t lamps, uint32_t shut = 0u)
{
	const float m = (a0 + a1) * 0.5f;
	panel(b, s, a0, a1, up.back() - 1.8f, up.front() + h + 2.8f, wall);
	const Spots at = grid(across, up);
	put(b, s, at);
	b.tint = arch;
	b.plaque(s.at(at[0].x, at[0].y + h * 0.42f), s.right, kUp, archShape(w + 2.4f, h * 0.58f + 1.5f, w * 0.5f + 1.2f, 6), 0.3f);
	for (float z : up)
	{
		b.use(band);
		b.plaque(s.at(m, z + h - w * 0.5f), s.right, kUp, a1 - a0, 0.75f, 0.5f);
		b.plaque(s.at(m, z - 0.8f), s.right, kUp, a1 - a0, 0.9f, 0.75f, 0.15f);
	}
	archWindows(b, movedOut(s, 0.25f), at, w, h, band, glass, 1, 2, lamps, -1.0f, 0.6f);
	b.tint = band;
	put(b, s, at);
	b.plaque(s.at(at[0].x, at[0].y + h + 0.8f), s.right, kUp, { { -0.5f, -0.9f }, { 0.5f, -0.9f }, { 0.8f, 0.9f }, { -0.8f, 0.9f } }, 0.95f);
	b.use(band);
	if (shut != 0u)
	{
		Spots mid = at;
		for (P2 &p : mid)
			p.y += h * 0.46f;
		nailed(b, s, mid, w, h, shut);
	}
}
// The porch across the cut corner of both: a striped barrel on posts, a screen at each side.
void cornerPorch(Builder &b, const WallSide &s, Tint screen)
{
	const float m = s.width * 0.5f;
	b.tint = screen;
	for (float a : { m - 4.9f, m + 4.9f })
	{
		b.block({ { s.at(a - 0.25f, -0.2f, 0.0f), s.at(a - 0.25f, -0.2f, 5.6f), s.at(a - 0.25f, 9.4f, 5.6f), s.at(a - 0.25f, 9.4f, 0.0f) }, { s.at(a + 0.25f, -0.2f, 0.0f), s.at(a + 0.25f, -0.2f, 5.6f), s.at(a + 0.25f, 9.4f, 5.6f), s.at(a + 0.25f, 9.4f, 0.0f) } });
	}
	b.tint = kOldIron;
	for (float a : { m - 4.9f, m + 4.9f })
		b.rod(s.at(a, 0.0f, 5.8f), s.at(a, 14.6f, 5.8f), 0.35f, 6);
	canopy(b, s, m - 5.4f, m + 5.4f, barrel(20.0f, 6.2f, 6.8f), 6, kStripeTeal, kStripeOrange);
	shop(b, s, m - 4.0f, m + 4.0f, 0.2f, 9.0f, 3, 1);
	lit(b, s.at(m, 12.0f, 0.1f), s.right, kUp, 1.4f, 1.0f);
}
// A roof one can walk on, its rim of lead.
void flatTop(Builder &b, const Line &plan, float z, Tint roof, Tint rim)
{
	b.tint = rim;
	b.loft({ flat(grown(plan, 0.5f), z - 0.5f), flat(grown(plan, 0.6f), z + 0.8f), flat(grown(plan, -1.0f), z + 0.8f), flat(grown(plan, -1.2f), z) }, false, false);
	b.tint = roof;
	++b.shape;
	b.face(flat(grown(plan, -1.1f), z));
}

// A house of red brick round a cut corner: arched windows, the floor over the corner drawn back behind a terrace, a mansard up to a flat top.
void brickCorner(Builder &b)
{
	begin(b);
	b.gives(29.0f, -4.0f, 18.0f);
	b.gives(20.0f, 38.0f, 18.0f);
	b.gives(-35.0f, -22.0f, 18.0f);
	const Tint brick = { 0.30f, 0.105f, 0.085f, 0.92f, 0.0f, Brick, 0.20f, 0.10f, 0.085f }, rust = { 0.245f, 0.08f, 0.065f, 0.88f, 0.0f, Plaster }, pale = { 0.49f, 0.48f, 0.445f, 0.85f, 0.0f, Concrete }, white = { 0.72f, 0.72f, 0.71f, 0.9f, 0.0f, Plaster }, beige = { 0.44f, 0.405f, 0.345f, 0.9f, 0.0f, Concrete }, stone = { 0.42f, 0.395f, 0.345f, 0.9f, 0.0f, Concrete }, dim = { 0.40f, 0.42f, 0.42f, 0.13f }, clay = { 0.365f, 0.225f, 0.185f, 0.8f, 0.0f, Tiles };
	const Tint maroon = { rust.r, rust.g, rust.b, 0.88f, 0.0f, Plaster };
	const StreetPaint paint = { maroon, maroon, beige, { 0.42f, 0.50f, 0.47f, 0.7f, 0.0f, Plaster }, dim, { 0.30f, 0.165f, 0.13f, 0.7f, 0.0f, Wood } };
	const Line low = { { 31.4f, -16.2f }, { 31.4f, 39.6f }, { -3.8f, 39.6f }, { -3.8f, 14.8f }, { -14.6f, 4.0f }, { -38.4f, 4.0f }, { -38.4f, -31.0f }, { 16.6f, -31.0f } };
	const Line upper = { { 25.0f, -13.4f }, { 25.0f, 12.6f }, { 29.4f, 12.6f }, { 29.4f, 37.8f }, { -2.2f, 37.8f }, { -2.2f, 15.6f }, { -15.4f, 2.4f }, { -36.6f, 2.4f }, { -36.6f, -29.0f }, { -11.8f, -29.0f }, { -11.8f, -24.6f }, { 13.8f, -24.6f } };
	const float z = 21.2f, e = 41.4f, deck = 54.0f;
	standing(b, low, -0.3f, z, brick);
	standing(b, upper, z - 0.2f, e, brick);
	b.tint = stone; // the ledge, and the terrace over the corner
	b.loft({ flat(low, z - 1.6f), flat(grown(low, 1.2f), z - 0.5f), flat(grown(low, 1.2f), z + 0.1f), flat(grown(low, 0.4f), z + 0.3f) }, false, false);
	++b.shape;
	b.face(flat(grown(low, 0.4f), z + 0.3f));
	const Ring eaves = flat(Line{ { 33.6f, -17.2f }, { 33.6f, 41.6f }, { -5.4f, 41.6f }, { -5.4f, 16.0f }, { -15.6f, 5.8f }, { -40.2f, 5.8f }, { -40.2f, -33.0f }, { 17.8f, -33.0f } }, 40.6f);
	const Line top = { { 23.8f, -11.6f }, { 23.8f, 36.8f }, { 2.4f, 36.8f }, { 2.4f, 8.2f }, { -8.0f, -2.0f }, { -33.2f, -2.0f }, { -33.2f, -23.2f }, { 12.0f, -23.2f } };
	hippedRoof(b, { eaves, flat(top, deck) }, { clay, 3.27f, 0.42f }, true, false, kLead);
	flatTop(b, top, deck, { 0.34f, 0.315f, 0.24f, 0.95f, 0.0f, Ground }, { 0.45f, 0.42f, 0.35f, 0.9f, 0.0f, Concrete });
	const float rise = (deck - 40.6f) / 9.8f;

	for (float k : { 1.0f, -1.0f })
	{
		const bool one = k > 0.0f;
		const WallSide street = wallOf(low, one ? 0u : 6u), end = wallOf(low, one ? 1u : 5u), rear = wallOf(low, one ? 2u : 4u);
		const WallSide brickwork = wallOf(upper, one ? 2u : 8u), gable = wallOf(upper, one ? 3u : 7u), back = wallOf(upper, one ? 4u : 6u), glass = wallOf(upper, one ? 0u : 10u);
		auto at = [&](const WallSide &s, float a) { return one ? a : s.width - a; };
		auto span = [&](const WallSide &s, float a, float c) { return P2{ std::min(at(s, a), at(s, c)), std::max(at(s, a), at(s, c)) }; };
		{
			const P2 p = span(street, 29.0f, street.width - 0.2f);
			streetFloors(b, street, p.x, p.y, paint, true);
			archWindows(b, street, { { at(street, 8.0f), 12.6f }, { at(street, 20.0f), 12.6f } }, 4.0f, 6.0f, pale, dim, 1, 2, one ? 0x1u : 0x2u, 1.4f);
			archDoors(b, street, { { at(street, 14.0f), 0.0f } }, 4.6f, 9.8f, { 0.17f, 0.14f, 0.12f, 0.75f, 0.0f, Wood }, pale, 2.0f, 0.8f);
			archWindows(b, street, { { at(street, 8.4f), 2.4f }, { at(street, 19.6f), 2.4f } }, 4.4f, 6.6f, pale, dim, 1, 2, 0x3u, 2.0f);
			nailed(b, street, { { at(street, 8.4f), 5.4f }, { at(street, 19.6f), 5.4f } }, 4.4f, 6.0f, one ? 0x2u : 0x1u);
		}
		{
			const P2 p = span(end, 0.2f, 17.4f), q = span(end, 17.4f, end.width - 0.2f);
			panel(b, end, p.x, p.y, 10.2f, 20.6f, maroon);
			panel(b, end, p.x, p.y, 0.0f, 10.2f, beige);
			b.tint = maroon;
			for (float a : { p.x + 0.8f, p.y - 0.8f })
				b.plaque(end.at(a, 10.0f), end.right, kUp, 1.6f, 20.0f, 0.8f, 0.15f);
			b.tint = pale;
			for (float h : { 10.2f, 17.9f })
				b.plaque(end.at((p.x + p.y) * 0.5f, h), end.right, kUp, p.y - p.x, 0.7f, 1.0f, 0.15f);
			glaze(b, end, { { (p.x + p.y) * 0.5f, 14.0f } }, { 7.4f, 5.4f, 3, 1, paint.frame, dim, 0.6f }, one ? 1u : 0u);
			if (one)
				shop(b, end, p.x + 2.8f, p.y - 2.8f, 0.3f, 8.4f, 3, 1, paint.gate);
			else
				yardDoors(b, end, (p.x + p.y) * 0.5f, 0.0f, 9.0f, 8.4f, { 0.21f, 0.165f, 0.12f, 0.75f, 0.0f, Wood }, { 0.16f, 0.135f, 0.115f, 0.8f, 0.0f, Plaster });
			yardFloors(b, end, q.x, q.y, paint, one ? 1u : 0u);
			yardFloors(b, rear, 0.0f, rear.width, paint, one ? 0u : 1u);
		}
		archedFloors(b, brickwork, 0.0f, brickwork.width, { brickwork.width * 0.27f, brickwork.width * 0.73f }, { 32.6f, 23.4f }, 4.6f, 6.8f, brick, pale, rust, dim, one ? 0x6u : 0x9u, one ? 0x8u : 0x2u);
		{
			const float w = gable.width;
			const P2 p = span(gable, 0.0f, 16.0f), q = span(gable, 16.6f, w);
			archedFloors(b, gable, p.x, p.y, { (p.x + p.y) * 0.5f }, { 32.6f, 23.4f }, 5.0f, 6.8f, brick, pale, rust, dim, one ? 0x1u : 0x2u, one ? 0x2u : 0u);
			auto plain = [&](const WallSide &s, float a0, float a1, uint32_t lamps) {
				const float m = (a0 + a1) * 0.5f, d = (a1 - a0) * 0.22f;
				panel(b, s, a0, a1, z, e, white);
				b.tint = kLead;
				b.plaque(s.at(m, 31.4f), s.right, kUp, a1 - a0, 0.6f, 0.4f);
				const Tint sash = { 0.50f, 0.49f, 0.42f, 0.8f, 0.0f, Plaster };
				glaze(b, s, { { m - d, 35.6f }, { m + d, 37.0f } }, { 3.2f, 3.6f, 1, 1, sash, kCurtained, 0.5f }, lamps);
				glaze(b, s, { { m, 26.4f } }, { 7.2f, 3.8f, 3, 1, sash, kCurtained, 0.5f }, ~lamps & 1u);
			};
			plain(gable, q.x, q.y, 0x1u);
			plain(back, 0.0f, back.width, one ? 0x2u : 0x1u);
			b.tint = rust;
			b.plaque(gable.at(at(gable, 16.3f), (z + e) * 0.5f), gable.right, kUp, 0.9f, e - z, 0.6f);
		}
		{
			// Great windows behind the terrace.
			const float w = glass.width;
			panel(b, glass, 0.0f, w, z, e, { 0.37f, 0.37f, 0.34f, 0.88f, 0.0f, Concrete });
			const Tint sash = { 0.45f, 0.455f, 0.42f, 0.8f, 0.0f, Plaster };
			glaze(b, glass, { { w * 0.17f, 29.0f }, { w * 0.5f, 29.0f }, { w * 0.83f, 29.0f } }, { 6.4f, 9.0f, 2, 2, sash, { 0.27f, 0.30f, 0.33f, 0.12f }, 0.4f }, one ? 0x3u : 0x5u);
			glaze(b, glass, { { w * 0.17f, 37.0f }, { w * 0.5f, 37.0f }, { w * 0.83f, 37.0f } }, { 6.4f, 3.4f, 2, 0, sash, { 0.27f, 0.30f, 0.33f, 0.12f }, 0.0f }, 0u);
			b.tint = sash;
			b.plaque(glass.at(w * 0.5f, 34.6f), glass.right, kUp, w, 0.8f, 0.7f);
		}
		const WallSide slopeSide = one ? WallSide{ { 33.6f, -17.2f, 0.0f }, kOnFront, 58.8f } : WallSide{ { -40.2f, -33.0f, 0.0f }, kFore, 58.0f };
		const float w = slopeSide.width;
		dormers(b, slopeSide, -2.9f, { { w * 0.17f, 44.5f }, { w * 0.39f, 44.5f }, { w * 0.61f, 44.5f }, { w * 0.83f, 44.5f } }, { 4.4f, 4.4f, rise, 0.30f, 0.0f, { 2.8f, 2.8f, 1, 0, { 0.36f, 0.42f, 0.41f, 0.7f, 0.0f, Plaster }, dim, 0.0f } }, stone, kLead, { clay, 3.27f, 0.42f }, one ? 0x5u : 0xau, one ? 0x2u : 0x4u);
	}
	const WallSide cut = wallOf(low, 7u), inner = wallOf(low, 3u), bay = wallOf(upper, 11u);
	cornerPorch(b, cut, beige);
	yardFloors(b, inner, 0.0f, inner.width, paint, 1u);
	panel(b, bay, 0.0f, bay.width, z, e, { 0.37f, 0.37f, 0.34f, 0.88f, 0.0f, Concrete });
	glassDoor(b, bay, bay.width * 0.5f, z + 0.3f, 6.4f, 9.6f, { 0.45f, 0.455f, 0.42f, 0.8f, 0.0f, Plaster }, stone);
	{
		const WallSide s = wallOf(upper, 5u);
		panel(b, s, 0.0f, s.width, z, e, white);
		glaze(b, s, { { s.width * 0.5f, 35.8f }, { s.width * 0.5f, 26.4f } }, { 5.6f, 3.8f, 3, 1, pale, kCurtained, 0.5f }, 0x2u);
	}
	b.tint = brick; // two piers that carry the roof
	for (P2 p : { P2{ 29.6f, -14.6f }, P2{ 15.2f, -29.0f } })
		b.box(p.x - 1.2f, p.x + 1.2f, p.y - 1.2f, p.y + 1.2f, z, e);
	const Ring edge = { { 31.0f, 12.4f, z + 0.3f }, { 31.0f, -16.0f, z + 0.3f }, { 16.4f, -30.6f, z + 0.3f }, { -11.8f, -30.6f, z + 0.3f } };
	for (size_t i = 0; i + 1u < edge.size(); ++i)
		fence(b, edge[i], edge[i + 1u], 4.2f, kScaffold, 1.7f);
	chimney(b, -25.6f, -14.0f, deck, 61.2f, 5.2f, 5.8f, kChimneyBrick, 0);
	stovepipes(b, { { 4.8f, -17.6f, deck }, { -4.0f, -14.8f, deck } }, 4.6f, 1.1f);
	b.use(kGreyCase);
	b.box(12.0f, 19.6f, -8.0f, -0.6f, deck, deck + 1.7f, 0.3f);
	b.louvre({ 15.8f, -4.3f, deck + 1.72f }, kFore, kLeft, 6.0f, 5.8f, 6, 0.2f);
	vent(b, -14.0f, -8.0f, deck, 1.0f, 2.4f);

	Line band;
	for (V3 p : eaves)
		band.push_back({ p.x, p.y });
	teamBand(b, grown(band, -1.4f), 38.6f, 1.9f, 1.7f);
	coils(b, { { 25.0f, 34.0f, deck + 0.8f }, { 25.0f, -10.0f, deck + 0.8f }, { 12.0f, -24.0f, deck + 0.8f }, { -31.0f, -24.0f, deck + 0.8f } }, 3.6f);
	coils(b, { { 30.6f, 40.4f, z + 0.3f }, { -3.0f, 40.4f, z + 0.3f } }, 3.4f);
	sandbags(b, { 29.6f, 9.0f, z + 0.3f }, { 29.6f, -12.0f, z + 0.3f }, 2);
	sandbags(b, { 12.0f, -29.4f, z + 0.3f }, { -9.0f, -29.4f, z + 0.3f }, 2);
	sandbags(b, { 33.4f, -13.0f, 0.0f }, { 33.4f, -4.0f, 0.0f });
	sandbags(b, { 33.4f, 3.0f, 0.0f }, { 33.4f, 10.0f, 0.0f });
	flagAslant(b, { 3.8f, 3.8f, 46.4f }, { 1.0f, 1.0f, 0.0f });
}

// Its neighbour in ochre plaster: the corner stands a storey higher under a roof of its own; one wing keeps back behind a terrace with rails.
void ochreCorner(Builder &b)
{
	begin(b);
	b.gives(30.0f, 0.0f, 18.0f);
	b.gives(20.0f, 38.0f, 18.0f);
	b.gives(-35.0f, -22.0f, 17.0f);
	const Tint ochre = { 0.42f, 0.365f, 0.235f, 0.9f, 0.0f, Plaster }, cream = { 0.56f, 0.51f, 0.40f, 0.9f, 0.0f, Plaster }, pale = { 0.56f, 0.55f, 0.51f, 0.85f, 0.0f, Concrete }, shade = { 0.32f, 0.265f, 0.165f, 0.9f, 0.0f, Plaster }, grey = { 0.33f, 0.325f, 0.32f, 0.9f, 0.0f, Concrete }, maroon = { 0.27f, 0.115f, 0.085f, 0.88f, 0.0f, Plaster }, beige = { 0.43f, 0.395f, 0.35f, 0.9f, 0.0f, Concrete }, dim = { 0.27f, 0.34f, 0.40f, 0.13f }, sash = { 0.58f, 0.60f, 0.58f, 0.7f, 0.0f, Plaster }, clay = { 0.41f, 0.305f, 0.18f, 0.8f, 0.0f, Tiles };
	const Cover tiles = { clay, 3.27f, 0.42f };
	const StreetPaint paint = { maroon, maroon, beige, sash, dim, { 0.33f, 0.20f, 0.155f, 0.7f, 0.0f, Wood } };
	const Line low = { { 32.0f, -20.0f }, { 32.0f, 39.6f }, { -4.6f, 39.6f }, { -4.6f, 3.4f }, { -38.6f, 3.4f }, { -38.6f, -31.6f }, { 20.4f, -31.6f } };
	const Line corner = { { 32.0f, -20.0f }, { 32.0f, 11.0f }, { 21.0f, 11.0f }, { 6.0f, -19.6f }, { -10.4f, -19.6f }, { -10.4f, -31.6f }, { 20.4f, -31.6f } };
	const Line leg = { { 30.0f, 4.0f }, { 30.0f, 39.0f }, { -5.8f, 39.0f }, { -5.8f, 1.4f }, { -9.4f, 1.4f }, { -9.4f, -22.0f }, { 6.0f, -22.0f } }, wing = rect(-36.0f, -9.0f, -26.4f, -2.0f);
	const float z = 21.4f, e = 41.6f, high = 52.8f, deck = 52.4f, crest = 58.2f;
	standing(b, low, -0.3f, z, maroon);
	standing(b, leg, z - 0.2f, e, ochre);
	standing(b, corner, -0.3f, high, cream);
	standing(b, wing, z - 0.2f, e + 0.4f, ochre);
	{
		const Tint paving = { 0.36f, 0.355f, 0.335f, 0.9f, 0.0f, Deck };
		const Line lip = { { 32.6f, 11.2f }, { 32.6f, 40.6f }, { -5.6f, 40.6f }, { -5.6f, 4.4f }, { -39.6f, 4.4f }, { -39.6f, -32.6f }, { -10.6f, -32.6f }, { -10.6f, 11.2f } };
		b.tint = pale;
		b.loft({ flat(grown(lip, -1.0f), z - 1.4f), flat(lip, z - 0.6f), flat(lip, z + 0.2f) }, false, false);
		b.tint = paving;
		++b.shape;
		b.face(flat(lip, z + 0.2f));
	}
	const float el = 40.8f, eh = 52.2f;
	auto at3 = [](float x, float y, float h) { return V3{ x, y, h }; };
	// The mansard of the long wing, round to the back of the corner.
	slope(b, { at3(31.6f, 11.0f, el), at3(31.6f, 41.8f, el), at3(20.8f, 37.4f, deck), at3(20.8f, 11.0f, deck) }, tiles, kLead);
	slope(b, { at3(31.6f, 41.8f, el), at3(-7.6f, 41.8f, el), at3(0.6f, 37.4f, deck), at3(20.8f, 37.4f, deck) }, tiles, kLead);
	slope(b, { at3(-7.6f, 41.8f, el), at3(-7.6f, 3.2f, el), at3(0.6f, -0.6f, deck), at3(0.6f, 37.4f, deck) }, tiles, kLead);
	slope(b, { at3(-7.6f, 3.2f, el), at3(-10.8f, 3.2f, el), at3(-6.0f, -0.6f, deck), at3(0.6f, -0.6f, deck) }, tiles, kLead);
	slope(b, { at3(-10.8f, 3.2f, el), at3(-10.8f, -20.0f, el), at3(-6.0f, -20.0f, deck), at3(-6.0f, -0.6f, deck) }, tiles, kLead);
	capped(b, at3(31.6f, 41.8f, el + 0.3f), at3(20.8f, 37.4f, deck + 0.3f), clay, 0.95f);
	capped(b, at3(-7.6f, 41.8f, el + 0.3f), at3(0.6f, 37.4f, deck + 0.3f), clay, 0.95f);
	flatTop(b, { { 20.8f, -6.8f }, { 20.8f, 37.4f }, { 0.6f, 37.4f }, { 0.6f, -0.6f }, { -6.0f, -0.6f }, { -6.0f, -20.2f }, { 7.2f, -20.2f } }, deck, { 0.33f, 0.33f, 0.315f, 0.93f, 0.0f, Deck }, { 0.40f, 0.395f, 0.36f, 0.9f, 0.0f, Concrete });
	// The roof of the corner.
	const V3 q0 = { -11.8f, -33.2f, eh }, q1 = { 21.2f, -33.2f, eh }, q2 = { 33.8f, -20.6f, eh }, q3 = { 33.8f, 11.8f, eh }, q4 = { 20.6f, 11.8f, eh }, q5 = { 20.6f, -6.8f, eh }, q6 = { 7.2f, -20.2f, eh }, q7 = { -11.8f, -20.2f, eh }, r0 = { -9.4f, -26.6f, crest }, r1 = { 13.8f, -26.6f, crest }, r2 = { 27.2f, -13.4f, crest }, r3 = { 27.2f, 9.4f, crest };
	for (const Ring &r : { Ring{ q0, q1, r1, r0 }, Ring{ q1, q2, r2, r1 }, Ring{ q2, q3, r3, r2 }, Ring{ q3, q4, r3 }, Ring{ q4, q5, r2, r3 }, Ring{ q5, q6, r1, r2 }, Ring{ q6, q7, r0, r1 }, Ring{ q7, q0, r0 } })
		slope(b, r, tiles, kLead);
	capped(b, r0 + kUp * 0.2f, r1 + kUp * 0.2f, clay, 0.95f);
	capped(b, r1 + kUp * 0.2f, r2 + kUp * 0.2f, clay, 0.95f);
	capped(b, r2 + kUp * 0.2f, r3 + kUp * 0.2f, clay, 0.95f);
	// And of the wing behind the terrace.
	const V3 w0 = { -37.8f, -28.2f, 41.2f }, w1 = { -10.2f, -28.2f, 41.2f }, w2 = { -9.0f, -0.4f, 41.2f }, w3 = { -37.8f, -0.4f, 41.2f }, ra = { -33.4f, -14.3f, 52.4f }, rb = { -9.0f, -14.3f, 52.4f };
	slope(b, { w0, w1, { -10.2f, -14.3f, 52.4f }, ra }, tiles, kLead);
	slope(b, { w2, w3, ra, rb }, tiles, kLead);
	slope(b, { w3, w0, ra }, tiles, kLead);
	capped(b, w0 + kUp * 0.3f, ra + kUp * 0.3f, clay, 0.95f);
	capped(b, w3 + kUp * 0.3f, ra + kUp * 0.3f, clay, 0.95f);
	capped(b, ra + kUp * 0.2f, { -6.0f, -14.3f, 52.6f }, clay);

	for (float k : { 1.0f, -1.0f })
	{
		// The corner's own two faces, alike.
		const WallSide s = k > 0.0f ? wallOf(corner, 0u) : wallOf(corner, 5u);
		const float w = s.width;
		auto at = [&](float a) { return k > 0.0f ? a : w - a; };
		const float l = std::min(at(13.0f), at(w)), r = std::max(at(13.0f), at(w));
		panel(b, s, 0.0f, w, 0.0f, 11.4f, grey);
		joints(b, s, 1.6f, 11.6f, 5, { 0.20f, 0.195f, 0.19f, 0.9f });
		archWindows(b, s, { { at(13.6f), 0.6f } }, 12.4f, 9.6f, pale, dim, 3, 2, 1u, 5.0f, 0.9f);
		b.tint = { 0.20f, 0.165f, 0.12f, 0.75f, 0.0f, Wood };
		b.plaque(s.at(at(13.6f), 3.8f, 0.3f), s.right, kUp, 4.2f, 7.6f, 0.4f, 0.1f);
		b.tint = pale;
		b.plaque(s.at(w * 0.5f, 11.6f), s.right, kUp, w, 0.8f, 0.7f);
		const Spots square = { { at(4.0f), 15.8f }, { at(13.6f), 15.8f }, { at(23.4f), 15.8f } };
		glaze(b, s, square, { 4.4f, 4.8f, 1, 0, { 0.20f, 0.22f, 0.21f, 0.7f, 0.0f, Plaster }, { 0.10f, 0.15f, 0.24f, 0.1f }, 0.7f }, k > 0.0f ? 0x2u : 0x5u);
		nailed(b, s, square, 4.4f, 4.8f, k > 0.0f ? 0x4u : 0x2u);
		const Spots twins = grid({ at(4.4f), at(8.4f) }, { 43.4f, 33.0f, 23.2f });
		archWindows(b, s, twins, 3.2f, 6.6f, sash, dim, 1, 2, k > 0.0f ? 0x2du : 0x12u);
		b.tint = shade;
		b.plaque(s.at(at(13.0f), 36.0f), s.right, kUp, 0.7f, 32.0f, 0.5f);
		archedFloors(b, s, l + 0.4f, r - 0.2f, { at(18.0f), at(26.4f) }, { 43.4f, 33.0f, 23.2f }, 3.8f, 6.6f, ochre, pale, shade, dim, k > 0.0f ? 0x16u : 0x29u, k > 0.0f ? 0x20u : 0x4u);
	}
	{
		const WallSide cut = wallOf(corner, 6u), turn = wallOf(corner, 1u), tail = wallOf(corner, 4u);
		const float m = cut.width * 0.5f;
		panel(b, cut, 0.0f, cut.width, 0.0f, 11.4f, grey);
		cornerPorch(b, cut, beige);
		archWindows(b, cut, grid({ m - 2.1f, m + 2.1f }, { 43.4f, 33.0f, 23.2f }), 3.2f, 6.6f, sash, dim, 1, 2, 0x19u);
		archWindows(b, turn, { { turn.width * 0.5f, 43.4f } }, 3.6f, 6.4f, sash, dim, 1, 2, 0u);
		archWindows(b, tail, { { 6.0f, 43.4f }, { 6.0f, 33.0f } }, 3.6f, 6.4f, sash, dim, 1, 2, 1u);
	}
	{
		// The long wing: shops below, two rows of arches over the ledge.
		const WallSide street = wallOf(low, 0u), end = wallOf(low, 1u), rear = wallOf(low, 2u), up = wallOf(leg, 0u), gable = wallOf(leg, 1u), back = wallOf(leg, 2u);
		streetFloors(b, street, 31.6f, street.width - 0.2f, paint, true);
		archedFloors(b, up, 7.0f, up.width, { 12.6f, 24.4f, 29.4f }, { 32.2f, 23.6f }, 3.7f, 6.4f, ochre, pale, shade, dim, 0x15u, 0x20u);
		streetFloors(b, end, 0.2f, 12.6f, paint, false);
		yardFloors(b, end, 12.6f, end.width - 0.2f, paint, 1u);
		archedFloors(b, gable, 0.0f, gable.width, { 5.6f, 20.4f, 25.4f }, { 32.2f, 23.6f }, 3.7f, 6.4f, ochre, pale, shade, dim, 0x23u, 0x8u);
		yardFloors(b, rear, 0.0f, rear.width * 0.5f, paint, 0u);
		yardFloors(b, rear, rear.width * 0.5f, rear.width, paint, 1u);
		archedFloors(b, back, 0.0f, back.width, { 5.4f, 16.0f, 21.0f, 31.6f }, { 32.2f, 23.6f }, 3.7f, 6.4f, ochre, pale, shade, dim, 0x4au, 0x4u);
	}
	{
		// The other: the same below, red and ochre behind its terrace.
		const WallSide street = wallOf(low, 5u), end = wallOf(low, 4u), rear = wallOf(low, 3u);
		streetFloors(b, street, 0.2f, 27.6f, paint, true);
		streetFloors(b, end, 0.2f, end.width - 0.2f, paint, false);
		yardFloors(b, rear, 0.0f, 17.0f, paint, 1u);
		yardFloors(b, rear, 17.0f, rear.width, paint, 0u);
		for (size_t i : { 0u, 2u, 3u })
		{
			const WallSide s = wallOf(wing, i);
			const float w = s.width;
			panel(b, s, 0.0f, w, z, 31.4f, maroon);
			const std::vector<float> two = { w * 0.28f, w * 0.72f };
			glaze(b, s, grid(two, { 27.0f }), { 4.0f, 6.4f, 1, 1, sash, dim, 0.4f }, i == 2u ? 0x1u : 0x2u);
			archedFloors(b, s, 0.0f, w, two, { 33.0f }, 3.6f, 5.8f, ochre, pale, shade, dim, i == 2u ? 0x2u : 0x1u);
			b.tint = pale;
			b.plaque(s.at(w * 0.5f, 31.4f), s.right, kUp, w, 0.8f, 0.7f, 0.1f);
		}
		const Ring edge = { { -11.0f, -32.0f, z + 0.2f }, { -39.0f, -32.0f, z + 0.2f }, { -39.0f, 3.8f, z + 0.2f }, { -8.0f, 3.8f, z + 0.2f } };
		for (size_t i = 0; i + 1u < edge.size(); ++i)
			fence(b, edge[i], edge[i + 1u], 4.2f, kScaffold, 1.7f);
	}
	chimney(b, -26.6f, -18.8f, 46.0f, 57.4f, 5.6f, 5.8f, kChimneyBrick, 0);
	stovepipes(b, { { 2.6f, -14.6f, deck }, { -5.4f + 0.8f, -6.4f, deck } }, 4.8f, 1.1f);
	b.use(kGreyCase);
	b.box(6.2f, 13.0f, 21.8f, 28.4f, deck, deck + 1.8f, 0.3f);
	b.louvre({ 9.6f, 25.1f, deck + 1.82f }, kFore, kLeft, 5.4f, 5.2f, 6, 0.2f);

	teamBand(b, { { 31.4f, 11.6f }, { 31.4f, 40.4f }, { -6.4f, 40.4f }, { -6.4f, 2.6f }, { -9.0f, 2.6f }, { -9.0f, 11.6f } }, 38.8f, 1.9f, 1.0f);
	teamBand(b, { { 32.4f, -20.4f }, { 32.4f, 11.2f }, { -10.6f, 11.2f }, { -10.6f, -32.0f }, { 20.8f, -32.0f } }, 50.2f, 1.9f, 1.0f);
	coils(b, { { 21.6f, 12.0f, deck + 0.8f }, { 21.6f, 36.6f, deck + 0.8f }, { 1.4f, 36.6f, deck + 0.8f }, { 1.4f, 2.0f, deck + 0.8f } }, 3.6f);
	sandbags(b, { -37.4f, 1.0f, z + 0.2f }, { -37.4f, -30.0f, z + 0.2f }, 2);
	sandbags(b, { 34.0f, 14.0f, 0.0f }, { 34.0f, 24.0f, 0.0f });
	sandbags(b, { 34.0f, -18.0f, 0.0f }, { 34.0f, -14.0f, 0.0f });
	sandbags(b, { -4.0f, -33.4f, 0.0f }, { -10.0f, -33.4f, 0.0f });
	flagAslant(b, { 3.8f, 3.8f, 46.4f }, { 1.0f, 1.0f, 0.0f });
}

// ---- Greece ----

const Cover kClayTiles = { { 0.44f, 0.265f, 0.165f, 0.8f, 0.0f, Tiles }, 2.7f, 0.5f };
const Tint kFieldWall = { 0.55f, 0.50f, 0.41f, 0.92f, 0.0f, Stone, 0.38f, 0.33f, 0.26f }, kBleached = { 0.56f, 0.55f, 0.52f, 0.9f, 0.0f, Wood };

// Windows of a house by the sea: wooden, shutters beside them, some shut.
void louvred(Builder &b, const WallSide &s, const Spots &at, float w, float h, Tint paint, Tint frame, uint32_t shutUp, uint32_t lamps, bool beside = true)
{
	glaze(b, s, at, { w, h, 1, 2, frame, kPane, 0.8f }, lamps & ~shutUp);
	if (beside)
		shutters(b, s, at, w, h, paint, ~shutUp);
	put(b, s, at, shutUp);
	if (b.stamps.empty())
	{
		b.use(paint);
		return;
	}
	const V3 o = s.at(at[0].x, at[0].y, 0.45f);
	for (float k : { -0.25f, 0.25f })
	{
		b.tint = paint;
		b.plaque(o + s.right * (w * k), s.right, kUp, w * 0.47f, h * 0.97f, 0.3f, 0.08f);
		b.tint = { paint.r * 0.7f, paint.g * 0.7f, paint.b * 0.7f, 0.9f };
		for (float z : { -0.28f, 0.0f, 0.28f })
			sheet(b, o + s.right * (w * k) + kUp * (h * z) + s.out() * 0.33f, s.right, kUp, w * 0.36f, h * 0.16f);
	}
	b.use(paint);
}
// A roof of one slope over a rectangle: from its low edge (left to right from outside) up to its high one.
void shed(Builder &b, V3 lowL, V3 lowR, V3 way, float rise, const Cover &k = kClayTiles, Tint boards = kOak)
{
	const V3 up = way + kUp * rise;
	slope(b, { lowL, lowR, lowR + up, lowL + up }, k, boards);
}
// A wall round a yard, a gate of boards in its left side.
void yardWall(Builder &b, float x0, float x1, float y0, float y1, float thick, float h, float g0, float g1, float lintel, Tint stone, Tint cap, Tint gate)
{
	const float in = 0.35f;
	auto piece = [&](float ax, float bx, float ay, float by, float top) {
		b.tint = stone;
		b.box(ax + in, bx - in, ay + in, by - in, -0.3f, top - 1.0f);
		b.tint = cap;
		b.box(ax, bx, ay, by, top - 1.4f, top, 0.35f);
	};
	piece(x1 - thick, x1, y0, y1, h);
	piece(x0, x0 + thick, y0, y1, h);
	piece(x0 + thick - 0.5f, x1 - thick + 0.5f, y0, y0 + thick, h);
	piece(g1 + 1.4f, x1 - thick + 0.5f, y1 - thick, y1, h);
	piece(x0 + thick - 0.5f, g0 - 1.4f, y1 - thick, y1, h);
	b.tint = stone;
	for (float x : { g0 - 1.6f, g1 + 1.6f })
		b.box(x - 1.8f, x + 1.8f, y1 - thick - 0.4f, y1 + 0.4f, -0.3f, lintel - 3.0f, 0.2f);
	b.tint = cap;
	b.box(g0 - 3.8f, g1 + 3.8f, y1 - thick - 0.8f, y1 + 0.8f, lintel - 3.4f, lintel, 0.4f);
	b.tint = gate;
	const int n = 6;
	const float w = (g1 - g0) / static_cast<float>(n);
	repeat(b, kFore * w, n);
	b.box(g0 + 0.08f, g0 + w - 0.08f, y1 - thick * 0.5f - 0.3f, y1 - thick * 0.5f + 0.3f, 0.2f, lintel - 3.6f, 0.08f);
	b.use(kOldIron);
	for (float z : { 3.0f, lintel - 6.4f })
		b.box(g0 + 0.2f, g1 - 0.2f, y1 - thick * 0.5f - 0.5f, y1 - thick * 0.5f + 0.5f, z, z + 0.8f);
}

// A balustrade of stone between two points: posts, a foot and a rail, balusters between them.
void balustrade(Builder &b, V3 from, V3 to, float h, Tint stone, float step)
{
	const V3 d = to - from, way = unit(d), side = unit(cross(kUp, way)) * 0.5f;
	const float length = std::sqrt(dot(d, d));
	b.tint = stone;
	for (float z : { 0.0f, h - 0.6f })
		b.block({ { from - side + kUp * z, from + side + kUp * z, from + side + kUp * (z + 0.6f), from - side + kUp * (z + 0.6f) }, { to - side + kUp * z, to + side + kUp * z, to + side + kUp * (z + 0.6f), to - side + kUp * (z + 0.6f) } });
	const int posts = std::max(static_cast<int>(length / 7.0f), 1), bars = std::max(static_cast<int>(length / step), 1);
	repeat(b, d * (1.0f / static_cast<float>(posts)), posts + 1);
	b.box(from.x - 0.65f, from.x + 0.65f, from.y - 0.65f, from.y + 0.65f, from.z - 0.2f, from.z + h + 0.4f);
	repeat(b, d * (1.0f / static_cast<float>(bars)), bars);
	const V3 p = from + d * (0.5f / static_cast<float>(bars));
	b.turned(p + kUp * 0.5f, p + kUp * (h - 0.5f), { { 0.0f, 0.34f }, { 0.35f, 0.42f }, { 1.0f, 0.2f } }, 4, false);
	b.use(stone);
}

// A farm of field stone round a small court: two tall houses, low wings between them, red pantiles, windows boarded or open.
void stoneFarm(Builder &b)
{
	begin(b);
	b.gives(20.0f, 48.0f, 20.0f);
	b.gives(-20.0f, -20.0f, 20.0f);
	b.gives(26.0f, -30.0f, 17.0f);
	const Tint wood = { 0.49f, 0.30f, 0.16f, 0.8f, 0.0f, Wood }, grey = { 0.50f, 0.53f, 0.545f, 0.85f, 0.0f, Wood }, lime = { 0.62f, 0.60f, 0.54f, 0.9f, 0.0f, Plaster }, rafter = { 0.27f, 0.17f, 0.115f, 0.85f, 0.0f, Wood };
	auto house = [&](float x0, float x1, float y0, float y1, float z) {
		standing(b, rect(x0, x1, y0, y1), -0.3f, z, kFieldWall);
		footing(b, rect(x0, x1, y0, y1), 2.4f, lime, 0.3f);
	};
	// The tall house at the side: one slope up from the road, a lower one behind.
	house(-32.6f, 34.6f, 40.4f, 58.8f, 34.6f);
	house(-32.6f, 34.6f, 29.8f, 40.6f, 23.8f);
	b.tint = kFieldWall;
	++b.shape;
	b.face({ { 34.6f, 40.4f, 23.0f }, { 34.6f, 58.8f, 34.0f }, { 34.6f, 58.8f, 34.6f }, { 34.6f, 40.4f, 42.4f } });
	b.face({ { -32.6f, 58.8f, 34.0f }, { -32.6f, 40.4f, 23.0f }, { -32.6f, 40.4f, 42.4f }, { -32.6f, 58.8f, 34.6f } });
	b.face({ { -32.6f, 40.4f, 23.0f }, { 34.6f, 40.4f, 23.0f }, { 34.6f, 40.4f, 42.4f }, { -32.6f, 40.4f, 42.4f } });
	b.face({ { 34.6f, 29.8f, 23.6f }, { 34.6f, 40.4f, 23.6f }, { 34.6f, 40.4f, 31.0f } });
	b.face({ { -32.6f, 40.4f, 23.6f }, { -32.6f, 29.8f, 23.6f }, { -32.6f, 40.4f, 31.0f } });
	shed(b, { 36.2f, 60.4f, 34.4f }, { -34.2f, 60.4f, 34.4f }, { 0.0f, -21.4f, 0.0f }, 8.8f, kClayTiles, rafter);
	shed(b, { -34.2f, 28.4f, 23.0f }, { 36.2f, 28.4f, 23.0f }, { 0.0f, 11.9f, 0.0f }, 8.2f, kClayTiles, rafter);
	capped(b, { -34.2f, 39.0f, 43.4f }, { 36.2f, 39.0f, 43.4f }, kClayTiles.skin);
	// The tall one at the back, with a ridge.
	house(-31.4f, -5.2f, -34.8f, 10.8f, 37.0f);
	peak(b, { -5.2f, 10.8f, 36.9f }, { -31.4f, 10.8f, 36.9f }, { -18.4f, 10.8f, 42.6f }, kFieldWall);
	peak(b, { -31.4f, -34.8f, 36.9f }, { -5.2f, -34.8f, 36.9f }, { -18.4f, -34.8f, 42.6f }, kFieldWall);
	shed(b, { -3.6f, -36.4f, 36.4f }, { -3.6f, 12.4f, 36.4f }, { -14.8f, 0.0f, 0.0f }, 6.8f, kClayTiles, rafter);
	shed(b, { -33.2f, 12.4f, 36.4f }, { -33.2f, -36.4f, 36.4f }, { 14.8f, 0.0f, 0.0f }, 6.8f, kClayTiles, rafter);
	capped(b, { -18.4f, -36.4f, 43.4f }, { -18.4f, 12.4f, 43.4f }, kClayTiles.skin);
	// Low wings: one along the street, one across its end, one between the tall houses.
	house(14.4f, 33.0f, -30.0f, 30.0f, 13.8f);
	house(5.0f, 33.0f, -52.0f, -12.6f, 13.8f);
	house(-2.4f, 6.0f, -33.6f, -12.6f, 13.8f);
	house(-23.2f, -5.0f, 10.6f, 30.0f, 13.8f);
	b.tint = kFieldWall;
	++b.shape;
	b.face({ { 33.0f, -52.0f, 13.6f }, { 33.0f, 30.0f, 13.6f }, { 33.0f, 30.0f, 18.2f }, { 33.0f, -33.4f, 18.2f }, { 33.0f, -52.0f, 14.6f } });
	b.face({ { 5.0f, -33.4f, 13.6f }, { 5.0f, -52.0f, 13.6f }, { 5.0f, -52.0f, 14.6f }, { 5.0f, -33.4f, 18.0f } });
	b.face({ { -2.4f, -12.6f, 13.6f }, { -2.4f, -33.4f, 13.6f }, { -2.4f, -33.4f, 18.0f } });
	b.face({ { -5.2f, 10.8f, 13.6f }, { -5.2f, 30.0f, 13.6f }, { -5.2f, 30.0f, 19.2f }, { -5.2f, 10.8f, 19.2f } });
	slope(b, { { 13.0f, 30.0f, 14.0f }, { 13.0f, -11.2f, 14.0f }, { 34.6f, -33.4f, 18.8f }, { 34.6f, 30.0f, 18.8f } }, kClayTiles, rafter);
	slope(b, { { 13.0f, -11.2f, 14.0f }, { -3.8f, -11.2f, 14.0f }, { -3.8f, -33.4f, 18.8f }, { 34.6f, -33.4f, 18.8f } }, kClayTiles, rafter);
	shed(b, { 3.4f, -53.4f, 14.0f }, { 34.6f, -53.4f, 14.0f }, { 0.0f, 20.0f, 0.0f }, 4.8f, kClayTiles, rafter);
	shed(b, { -24.8f, 30.0f, 14.0f }, { -24.8f, 11.0f, 14.0f }, { 20.6f, 0.0f, 0.0f }, 5.6f, kClayTiles, rafter);
	capped(b, { -3.8f, -33.4f, 19.0f }, { 34.6f, -33.4f, 19.0f }, kClayTiles.skin);
	capped(b, { 34.4f, -33.4f, 19.0f }, { 34.4f, 30.0f, 19.0f }, kClayTiles.skin, 0.9f);
	// The porch.
	house(-4.0f, 14.2f, 58.0f, 64.0f, 13.2f);
	shed(b, { 15.6f, 65.2f, 12.6f }, { -5.4f, 65.2f, 12.6f }, { 0.0f, -6.8f, 0.0f }, 6.8f, kClayTiles, rafter);
	b.tint = kFieldWall;
	++b.shape;
	b.face({ { 14.2f, 58.6f, 13.0f }, { 14.2f, 64.0f, 13.0f }, { 14.2f, 58.6f, 18.4f } });
	b.face({ { -4.0f, 64.0f, 13.0f }, { -4.0f, 58.6f, 13.0f }, { -4.0f, 58.6f, 18.4f } });
	yardDoors(b, { { 14.2f, 64.0f, 0.0f }, kOnLeft, 18.2f }, 9.0f, 0.0f, 6.0f, 10.8f, { 0.18f, 0.145f, 0.13f, 0.8f, 0.0f, Wood }, lime);

	auto rows = [&](const WallSide &s, const Spots &high, uint32_t shut, const Spots &low, uint32_t lowShut) {
		if (!high.empty())
		{
			louvred(b, s, high, 4.4f, 7.4f, kBleached, lime, shut, 0x15u, false);
			nailed(b, s, high, 4.4f, 7.4f, ~shut & 0x7fu);
		}
		if (!low.empty())
		{
			louvred(b, s, low, 4.0f, 6.4f, grey, wood, lowShut, 0x2au);
			nailed(b, s, low, 4.0f, 6.4f, 0x5u & ~lowShut);
		}
	};
	const WallSide road = { { 34.6f, 58.8f, 0.0f }, kOnLeft, 67.2f }, inner = { { -32.6f, 40.4f, 0.0f }, kFore, 67.2f }, east = { { 34.6f, 29.8f, 0.0f }, kOnFront, 29.0f }, west = { { -32.6f, 58.8f, 0.0f }, kOnBack, 29.0f };
	rows(road, { { 6.6f, 27.6f }, { 15.4f, 27.6f }, { 30.6f, 27.6f }, { 36.8f, 27.6f }, { 52.0f, 27.6f }, { 61.0f, 27.6f } }, 0x37u, { { 7.6f, 8.6f }, { 15.6f, 8.6f }, { 48.0f, 8.6f }, { 58.4f, 8.6f } }, 0x5u);
	rows(inner, { { 9.0f, 36.2f }, { 26.0f, 36.2f }, { 32.6f, 36.2f }, { 57.0f, 36.2f } }, 0x9u, {}, 0u);
	rows(east, { { 16.6f, 28.4f } }, 0x1u, { { 9.0f, 8.6f }, { 21.0f, 8.6f } }, 0x1u);
	rows(west, { { 6.0f, 28.2f }, { 14.0f, 29.6f } }, 0x1u, { { 8.0f, 8.6f }, { 20.0f, 8.6f } }, 0x2u);
	const WallSide front = { { -5.2f, -34.8f, 0.0f }, kOnFront, 45.6f }, back = { { -31.4f, 10.8f, 0.0f }, kOnBack, 45.6f }, left = { { -5.2f, 10.8f, 0.0f }, kOnLeft, 26.2f }, right = { { -31.4f, -34.8f, 0.0f }, kFore, 26.2f };
	rows(front, { { 6.0f, 29.4f }, { 20.0f, 29.4f }, { 26.4f, 29.4f }, { 39.6f, 29.4f } }, 0x9u, { { 34.0f, 8.6f } }, 0u);
	rows(back, { { 6.0f, 29.4f }, { 20.0f, 29.4f }, { 26.4f, 29.4f }, { 39.6f, 29.4f } }, 0x3u, { { 7.6f, 8.6f }, { 20.4f, 8.6f }, { 36.0f, 8.6f } }, 0x1u);
	rows(left, { { 6.0f, 29.4f }, { 19.6f, 29.4f } }, 0x1u, {}, 0u);
	rows(right, { { 6.8f, 29.4f }, { 19.6f, 29.4f } }, 0x2u, { { 7.0f, 8.6f }, { 19.0f, 8.6f } }, 0x1u);
	rows({ { 33.0f, -52.0f, 0.0f }, kOnFront, 82.0f }, {}, 0u, { { 7.0f, 8.4f }, { 16.0f, 8.4f }, { 30.6f, 8.4f }, { 42.0f, 8.4f }, { 58.6f, 8.4f }, { 68.0f, 8.4f } }, 0x19u);
	rows({ { 5.0f, -52.0f, 0.0f }, kFore, 28.0f }, {}, 0u, { { 8.0f, 8.4f }, { 20.0f, 8.4f } }, 0x1u);
	rows({ { 5.0f, -33.6f, 0.0f }, kOnBack, 18.4f }, {}, 0u, { { 12.6f, 8.4f } }, 0u);
	panelDoor(b, { { 5.0f, -33.6f, 0.0f }, kOnBack, 18.4f }, 4.6f, 0.2f, 4.4f, 9.4f, { 0.18f, 0.145f, 0.13f, 0.8f, 0.0f, Wood }, lime);
	rows({ { 14.4f, 29.8f, 0.0f }, kOnBack, 42.0f }, {}, 0u, { { 14.0f, 7.8f }, { 30.0f, 7.8f } }, 0x1u);
	rows({ { -23.2f, 29.8f, 0.0f }, kOnBack, 19.0f }, {}, 0u, { { 6.0f, 8.4f }, { 14.6f, 8.4f } }, 0x1u);
	ledge(b, rect(-32.6f, 34.6f, 29.8f, 58.8f), 19.0f, 0.9f, 0.45f, lime);
	ledge(b, rect(-31.4f, -5.2f, -34.8f, 10.8f), 19.4f, 0.9f, 0.45f, lime);

	const Line round = { { 34.6f, -53.0f }, { 34.6f, 30.0f }, { 34.8f, 59.6f }, { -33.0f, 59.6f }, { -33.0f, 29.6f }, { -24.4f, 29.6f }, { -24.4f, 11.0f }, { -32.0f, 11.0f }, { -32.0f, -35.4f }, { 3.6f, -35.4f }, { 3.6f, -53.0f } };
	teamBand(b, round, 12.0f, 1.9f, 0.6f);
	coils(b, { { 35.0f, 60.0f, 35.0f }, { -33.0f, 60.0f, 35.0f } });
	coils(b, { { 34.6f, -30.0f, 19.4f }, { 34.6f, 26.0f, 19.4f } });
	sandbags(b, { 36.6f, 33.0f, 0.0f }, { 36.6f, 57.0f, 0.0f });
	sandbags(b, { 36.0f, -50.0f, 0.0f }, { 36.0f, -10.0f, 0.0f });
	sandbags(b, { -34.4f, -32.0f, 0.0f }, { -34.4f, 8.0f, 0.0f });
	flagOfTheirs(b, { 33.25f, 44.2f, 41.9f });
}

// An ochre villa in a walled yard: two wings either side of a chequered terrace, stairs down from it, blue doors under arches.
void villa(Builder &b)
{
	begin(b);
	b.gives(30.0f, 4.0f, 20.0f);
	b.gives(-40.0f, -40.0f, 20.0f);
	b.gives(-34.0f, 8.0f, 17.0f);
	const Tint ochre = { 0.56f, 0.395f, 0.185f, 0.9f, 0.0f, Plaster, 0.42f, 0.28f, 0.15f }, trim = { 0.58f, 0.54f, 0.46f, 0.88f, 0.0f, Concrete }, sky = { 0.125f, 0.30f, 0.40f, 0.65f, 0.0f, Plaster }, navy = { 0.075f, 0.145f, 0.225f, 0.65f, 0.0f, Plaster }, bottle = { 0.05f, 0.14f, 0.135f, 0.65f, 0.0f, Plaster }, rubble = { 0.42f, 0.41f, 0.38f, 0.92f, 0.0f, Stone, 0.25f, 0.245f, 0.23f }, cap = { 0.53f, 0.52f, 0.47f, 0.92f, 0.0f, Concrete }, rafter = { 0.36f, 0.20f, 0.13f, 0.85f, 0.0f, Wood };
	const float x0 = -45.8f, x1 = 36.0f, y0 = -47.4f, y1 = 12.6f, e = 47.2f, cx0 = -15.6f, cx1 = 5.2f, cy = -17.6f, z = 9.4f;
	const Line plan = { { x1, y0 }, { x1, y1 }, { cx1, y1 }, { cx1, cy }, { cx0, cy }, { cx0, y1 }, { x0, y1 }, { x0, y0 } };
	standing(b, plan, -0.3f, e, ochre);
	b.tint = trim;
	b.loft({ flat(grown(plan, 0.5f), -0.3f), flat(grown(plan, 0.5f), 3.2f), flat(plan, 3.6f) }, false, false);
	for (float h : { 25.6f, 29.0f })
		ledge(b, plan, h, 0.7f, 0.45f, { 0.50f, 0.37f, 0.21f, 0.88f, 0.0f, Concrete });
	const float el = 46.8f, top = 58.6f, m1 = 23.0f, m0 = -33.0f, yr = -33.6f, yf = -1.6f;
	const V3 a0 = { 38.4f, -49.8f, el }, a1 = { 38.4f, 15.0f, el }, a2 = { 7.4f, 15.0f, el }, a3 = { 7.4f, -16.0f, el }, a4 = { -17.6f, -16.0f, el }, a5 = { -17.6f, 15.0f, el }, a6 = { -48.2f, 15.0f, el }, a7 = { -48.2f, -49.8f, el }, p1 = { m1, yr, top }, q1 = { m1, yf, top }, p0 = { m0, yr, top }, q0 = { m0, yf, top };
	for (const Ring &r : { Ring{ a0, a1, q1, p1 }, Ring{ a1, a2, q1 }, Ring{ a2, a3, p1, q1 }, Ring{ a3, a4, p0, p1 }, Ring{ a4, a5, q0, p0 }, Ring{ a5, a6, q0 }, Ring{ a6, a7, p0, q0 }, Ring{ a7, a0, p1, p0 } })
		slope(b, r, kClayTiles, rafter);
	for (const Ring &r : { Ring{ a0, p1 }, Ring{ a1, q1 }, Ring{ a2, q1 }, Ring{ a5, q0 }, Ring{ a6, q0 }, Ring{ a7, p0 }, Ring{ p0, p1 }, Ring{ p1, q1 }, Ring{ p0, q0 } })
		capped(b, r[0] + kUp * 0.35f, r[1] + kUp * 0.3f, kClayTiles.skin, 0.95f);

	// Tall doors with arched heads, a sill of stone below: two on the end of each wing.
	auto tallDoors = [&](const WallSide &s, const Spots &at, uint32_t lamps) {
		const V3 o = s.at(at[0].x, at[0].y), r = s.right, out = s.out();
		put(b, s, at);
		b.tint = trim;
		b.plaque(o, r, kUp, archShape(7.0f, 12.0f, 3.5f, 8, 1.2f), 0.45f);
		for (float k : { -1.0f, 1.0f })
			b.plaque(o + r * (k * 4.4f) + kUp * 8.6f, r, kUp, 2.0f, 1.0f, 0.8f, 0.15f);
		b.plaque(o - kUp * 0.7f, r, kUp, 11.6f, 1.4f, 2.6f, 0.2f);
		b.tint = kPane;
		shape(b, o + out * 0.48f, r, archShape(7.0f, 12.0f, 3.5f, 8));
		b.tint = sky;
		for (float k : { -1.0f, 1.0f })
		{
			b.plaque(o + r * (k * 1.75f) + kUp * 4.2f + out * 0.45f, r, kUp, 3.3f, 8.4f, 0.25f, 0.08f);
			b.tint = { 0.085f, 0.215f, 0.29f, 0.7f };
			for (float h : { 2.2f, 6.0f })
				sheet(b, o + r * (k * 1.75f) + kUp * h + out * 0.72f, r, kUp, 2.2f, 2.8f);
			b.tint = sky;
		}
		b.plaque(o + kUp * 8.5f + out * 0.45f, r, kUp, 7.0f, 0.5f, 0.4f);
		b.plaque(o + kUp * 10.0f + out * 0.45f, r, kUp, 0.4f, 3.0f, 0.2f);
		put(b, s, at, lamps);
		if (!b.stamps.empty())
			shining(b, { 1.0f, 0.86f, 0.55f }, [&] { shape(b, o + kUp * 8.8f + out * 0.52f, r, { { -3.2f, 0.0f }, { 3.2f, 0.0f }, { 2.4f, 1.9f }, { 0.0f, 3.0f }, { -2.4f, 1.9f } }); });
		b.use(sky);
		nailed(b, s, { { at[0].x, at[0].y + 5.0f }, { at[1].x, at[1].y + 5.0f } }, 7.0f, 9.0f, 0x2u);
	};
	auto windows = [&](const WallSide &s, const std::vector<float> &across, uint32_t lamps) {
		const Spots high = grid(across, { 37.4f }), low = grid(across, { 18.6f });
		louvred(b, s, high, 4.2f, 6.6f, navy, trim, 0u, lamps);
		louvred(b, s, low, 4.2f, 6.0f, bottle, trim, lamps << 1 & 0x2u, ~lamps);
		b.tint = trim;
		put(b, s, high);
		b.plaque(s.at(high[0].x, 33.0f), s.right, kUp, 9.6f, 1.0f, 1.8f, 0.15f);
		b.use(trim);
		nailed(b, s, high, 4.2f, 6.6f, ~lamps & 0x7u);
	};
	const WallSide front = { { x1, y0, 0.0f }, kOnFront, y1 - y0 }, back = { { x0, y1, 0.0f }, kOnBack, y1 - y0 }, rear = { { x0, y0, 0.0f }, kFore, x1 - x0 };
	windows(front, { 12.0f, 30.0f, 48.0f }, 0x3u);
	windows(back, { 12.0f, 30.0f, 48.0f }, 0x5u);
	windows(rear, { 34.0f, 47.0f }, 0x1u);
	tallDoors(rear, { { 13.6f, 31.0f }, { 13.6f, 11.4f } }, 0x1u);
	tallDoors(rear, { { 68.0f, 31.0f }, { 68.0f, 11.4f } }, 0x2u);
	tallDoors({ { x1, y1, 0.0f }, kOnLeft, x1 - cx1 }, { { 15.4f, 31.0f }, { 15.4f, 11.4f } }, 0x1u);
	tallDoors({ { cx0, y1, 0.0f }, kOnLeft, cx0 - x0 }, { { 15.0f, 31.0f }, { 15.0f, 11.4f } }, 0x2u);
	windows({ { cx1, y1, 0.0f }, kOnBack, y1 - cy }, { 11.0f, 22.0f }, 0x2u);
	windows({ { cx0, cy, 0.0f }, kOnFront, y1 - cy }, { 8.0f, 19.0f }, 0x1u);
	windows({ { cx1, cy, 0.0f }, kOnLeft, cx1 - cx0 }, { 5.6f, 15.4f }, 0x3u);

	// The terrace: black diamonds in white marble, low walls, broad stairs.
	b.tint = ochre;
	b.box(cx0 - 0.1f, cx1 + 0.1f, cy - 0.2f, y1 - 0.4f, -0.3f, z - 0.3f);
	b.tint = { 0.62f, 0.55f, 0.53f, 0.5f, 0.0f, Concrete };
	stripe(b, cx0, cx1, cy, y1 - 0.4f, z - 0.28f);
	b.tint = { 0.095f, 0.13f, 0.14f, 0.4f };
	b.stamps.clear();
	for (int i = 0; i < 4; ++i)
		for (int k = 0; k < 6; ++k)
			b.stamps.push_back({ b.part, { 5.0f * static_cast<float>(i), 4.8f * static_cast<float>(k), 0.0f } });
	++b.shape;
	b.face({ { cx0 + 2.8f, cy + 0.8f, z - 0.24f }, { cx0 + 4.4f, cy + 2.4f, z - 0.24f }, { cx0 + 2.8f, cy + 4.0f, z - 0.24f }, { cx0 + 1.2f, cy + 2.4f, z - 0.24f } });
	b.use(ochre);
	b.box(1.4f, cx1, y1 - 1.8f, y1 + 1.4f, -0.3f, z + 4.0f, 0.2f);
	b.box(cx0, -11.8f, y1 - 1.8f, y1 + 1.4f, -0.3f, z + 4.0f, 0.2f);
	b.tint = trim;
	b.box(1.0f, cx1 + 0.2f, y1 - 2.2f, y1 + 1.8f, z + 3.9f, z + 4.8f, 0.2f);
	b.box(cx0 - 0.2f, -11.4f, y1 - 2.2f, y1 + 1.8f, z + 3.9f, z + 4.8f, 0.2f);
	const Tint tread = { 0.52f, 0.40f, 0.25f, 0.88f, 0.0f, Concrete };
	steps(b, { -5.2f, 28.4f, 0.0f }, { -5.2f, y1 + 0.2f, z - 0.3f }, kAft, 11.4f, 7, tread, 0.8f, true);
	for (float x : { 1.0f, -11.4f })
	{
		b.tint = tread;
		b.block({ { { x - 0.5f, 29.0f, -0.2f }, { x + 0.5f, 29.0f, -0.2f }, { x + 0.5f, 29.0f, 1.6f }, { x - 0.5f, 29.0f, 1.6f } }, { { x - 0.5f, y1 + 1.0f, -0.2f }, { x + 0.5f, y1 + 1.0f, -0.2f }, { x + 0.5f, y1 + 1.0f, z + 1.8f }, { x - 0.5f, y1 + 1.0f, z + 1.8f } } });
	}

	const Tint gate = { 0.17f, 0.30f, 0.20f, 0.75f, 0.0f, Wood };
	yardWall(b, -53.4f, 43.0f, -52.4f, 58.0f, 5.4f, 13.4f, -10.6f, -0.8f, 18.4f, rubble, cap, gate);
	for (const WallSide &s : { WallSide{ { 42.7f, -52.0f, 0.0f }, kOnFront, 110.0f }, WallSide{ { 43.0f, 57.7f, 0.0f }, kOnLeft, 96.0f }, WallSide{ { -53.1f, 58.0f, 0.0f }, kOnBack, 110.0f }, WallSide{ { -53.4f, -52.1f, 0.0f }, kFore, 96.0f } })
	{
		const bool gated = s.right.x < -0.5f;
		if (gated)
		{
			roughStones(b, s.at(19.0f, 6.0f), s.right, kUp, 34.0f, 10.0f, 22, { 0.41f, 0.40f, 0.37f });
			roughStones(b, s.at(76.0f, 6.0f), s.right, kUp, 36.0f, 10.0f, 22, { 0.41f, 0.40f, 0.37f });
		}
		else
			roughStones(b, s.at(s.width * 0.5f, 6.0f), s.right, kUp, s.width - 4.0f, 10.0f, 52, { 0.41f, 0.40f, 0.37f });
	}
	{
		const Aside aside(b); // creepers on the walls
		b.on("PLANE04", "PLANE04");
		ivy(b, { { 43.0f, 58.4f, 0.0f }, kOnLeft, 96.0f }, 72.0f, 88.0f, -0.2f, 14.6f, 64, 1.4f);
		ivy(b, { { 43.0f, 58.4f, 0.0f }, kOnLeft, 96.0f }, 32.0f, 40.0f, -0.2f, 15.0f, 36, 1.4f);
		ivy(b, { { -53.8f, 58.0f, 0.0f }, kOnBack, 110.0f }, 22.0f, 38.0f, -0.2f, 14.6f, 64, 1.4f);
		ivy(b, { { -53.4f, -52.8f, 0.0f }, kFore, 96.0f }, 12.0f, 26.0f, -0.2f, 14.4f, 60, 1.4f);
	}
	teamBand(b, plan, 44.0f, 1.9f, 1.4f);
	coils(b, { { 40.4f, -50.0f, 13.6f }, { 40.4f, 55.4f, 13.6f }, { 8.0f, 55.4f, 13.6f } });
	coils(b, { { -18.0f, 55.4f, 13.6f }, { -50.8f, 55.4f, 13.6f }, { -50.8f, -49.8f, 13.6f }, { 38.0f, -49.8f, 13.6f } });
	sandbags(b, { 1.6f, y1 + 2.4f, 0.0f }, { 18.0f, y1 + 2.4f, 0.0f });
	sandbags(b, { -12.4f, y1 + 2.4f, 0.0f }, { -28.0f, y1 + 2.4f, 0.0f });
	flagOfTheirs(b, { 21.15f, -1.55f, 56.3f });
}

// A white house whose plaster is falling off, blue doors on balconies of stone, a tiled terrace on its lower half, behind a wall grown over with ivy.
void whiteHouse(Builder &b)
{
	begin(b);
	b.gives(48.0f, -46.0f, 20.0f);
	b.gives(-28.0f, -70.0f, 20.0f);
	b.gives(40.0f, -10.0f, 17.0f);
	const Tint white = { 0.70f, 0.69f, 0.665f, 0.92f, 0.0f, Plaster, 0.48f, 0.43f, 0.38f }, blue = { 0.115f, 0.215f, 0.30f, 0.7f, 0.0f, Plaster }, door = { 0.37f, 0.315f, 0.275f, 0.85f, 0.0f, Wood }, slab = { 0.43f, 0.40f, 0.355f, 0.9f, 0.0f, Concrete }, rafter = { 0.35f, 0.20f, 0.14f, 0.85f, 0.0f, Wood }, stucco = { 0.46f, 0.44f, 0.43f, 0.92f, 0.0f, Plaster, 0.37f, 0.33f, 0.28f }, leaves = { 0.17f, 0.195f, 0.115f, 0.96f, 0.0f, Earth };
	const Cover clay = { { 0.42f, 0.215f, 0.12f, 0.8f, 0.0f, Tiles }, 2.7f, 0.5f };
	const Line tall = rect(-32.0f, 51.6f, -74.4f, -43.6f), wing = rect(-26.2f, 3.8f, -44.0f, 2.4f), base = rect(3.6f, 45.0f, -44.0f, -6.4f);
	const float e = 53.8f, low = 40.2f, z = 31.4f;
	standing(b, tall, -0.3f, e, white);
	standing(b, wing, -0.3f, low, white);
	standing(b, base, -0.3f, z, white);
	peak(b, { 51.6f, -74.4f, e - 0.1f }, { 51.6f, -43.6f, e - 0.1f }, { 51.6f, -59.0f, 62.8f }, white);
	peak(b, { -32.0f, -43.6f, e - 0.1f }, { -32.0f, -74.4f, e - 0.1f }, { -32.0f, -59.0f, 62.8f }, white);
	peak(b, { 3.8f, 2.4f, low - 0.1f }, { -26.2f, 2.4f, low - 0.1f }, { -11.2f, 2.4f, 49.2f }, white);
	const Line falls = { { 17.4f, 10.6f } }, fall = { { 17.2f, 10.8f } };
	gableRoof(b, { -34.0f, -59.0f, 63.8f }, { 53.6f, -59.0f, 63.8f }, falls, falls, clay, rafter);
	gableRoof(b, { -11.2f, -44.0f, 50.4f }, { -11.2f, 4.2f, 50.4f }, fall, fall, clay, rafter);
	for (const Line &p : { tall, wing, base })
		b.tint = slab, b.loft({ flat(grown(p, 0.35f), -0.3f), flat(grown(p, 0.35f), 1.8f), flat(p, 2.0f) }, false, false);

	// Doors to the balconies: blue frames, one leaf ajar, a slab on brackets under each pair.
	auto doors = [&](const WallSide &s, const Spots &at, uint32_t lamps) {
		glaze(b, s, at, { 4.0f, 9.0f, 1, 3, blue, kCurtained, 0.0f }, lamps);
		put(b, s, at, ~lamps);
		b.tint = door;
		if (!b.stamps.empty())
			for (float k : { -1.0f, 1.0f })
				b.plaque(s.at(at[0].x + k * 1.0f, at[0].y - 0.2f, 0.4f), s.right, kUp, 1.8f, 8.6f, 0.25f, 0.08f);
		b.use(door);
		nailed(b, s, at, 4.0f, 9.0f, (lamps << 1) & 0x2u);
	};
	auto shelf = [&](const WallSide &s, float a0, float a1, float h, bool rail) {
		b.tint = slab;
		b.plaque(s.at((a0 + a1) * 0.5f, h - 0.6f), s.right, kUp, a1 - a0, 1.2f, 3.0f, 0.2f);
		repeat(b, s.right * ((a1 - a0 - 2.4f) * 0.5f), 3);
		b.plaque(s.at(a0 + 1.2f, h - 1.9f), s.right, kUp, 0.8f, 1.6f, 1.8f, 0.2f);
		b.use(slab);
		if (rail)
		{
			fence(b, s.at(a0 + 0.2f, h, 2.7f), s.at(a1 - 0.2f, h, 2.7f), 3.6f, kScaffold, 1.6f);
			for (float a : { a0 + 0.2f, a1 - 0.2f })
				fence(b, s.at(a, h, 0.2f), s.at(a, h, 2.7f), 3.6f, kScaffold, 1.6f);
		}
	};
	auto small = [&](const WallSide &s, const Spots &at, uint32_t lamps) {
		glaze(b, s, at, { 3.4f, 4.4f, 1, 1, blue, kPane, 0.6f }, lamps);
	};
	const WallSide tf = { { 51.6f, -74.4f, 0.0f }, kOnFront, 30.8f }, tl = { { 51.6f, -43.6f, 0.0f }, kOnLeft, 83.6f }, tb = { { -32.0f, -43.6f, 0.0f }, kOnBack, 30.8f }, tr = { { -32.0f, -74.4f, 0.0f }, kFore, 83.6f };
	doors(tf, { { 15.4f, 40.6f }, { 15.4f, 22.6f } }, 0x1u);
	shelf(tf, 8.4f, 22.4f, 36.0f, true);
	shelf(tf, 9.0f, 21.8f, 18.0f, true);
	panelDoor(b, tf, 18.4f, 0.2f, 5.0f, 9.6f, door, blue);
	small(tf, { { 7.0f, 7.4f } }, 1u);
	doors(tl, { { 10.0f, 41.4f }, { 24.6f, 41.4f }, { 38.8f, 41.4f } }, 0x5u);
	doors(tl, { { 72.0f, 41.4f }, { 72.0f, 23.0f } }, 0x1u);
	shelf(tl, 67.0f, 77.0f, 36.6f, false);
	doors(tb, { { 8.4f, 40.6f }, { 22.4f, 40.6f } }, 0x2u);
	shelf(tb, 4.4f, 26.4f, 36.0f, true);
	small(tb, { { 9.0f, 18.4f } }, 0u);
	doors(tb, { { 22.4f, 21.6f } }, 0u);
	doors(tr, { { 9.0f, 40.6f }, { 25.0f, 40.6f }, { 50.0f, 40.6f }, { 66.0f, 40.6f } }, 0x6u);
	shelf(tr, 5.4f, 28.6f, 36.0f, true);
	shelf(tr, 46.4f, 69.6f, 36.0f, true);
	doors(tr, { { 25.0f, 21.4f }, { 50.0f, 21.4f } }, 0x2u);
	small(tr, { { 9.0f, 20.0f }, { 66.0f, 20.0f }, { 74.6f, 20.0f } }, 0x5u);
	small(tr, { { 16.0f, 7.0f }, { 58.0f, 7.0f } }, 0x1u);
	const WallSide wl = { { 3.8f, 2.4f, 0.0f }, kOnLeft, 30.0f }, wb = { { -26.2f, 2.4f, 0.0f }, kOnBack, 46.0f }, wf = { { 3.8f, -44.0f, 0.0f }, kOnFront, 46.4f };
	doors(wl, { { 14.6f, 31.0f }, { 14.6f, 16.0f } }, 0x1u);
	shelf(wl, 8.0f, 21.4f, 26.4f, true);
	shelf(wl, 8.0f, 21.4f, 11.4f, false);
	doors(wb, { { 6.0f, 29.6f }, { 17.4f, 29.6f }, { 29.0f, 29.6f }, { 40.0f, 29.6f } }, 0x9u);
	shelf(wb, 2.6f, 20.4f, 25.0f, true);
	shelf(wb, 25.4f, 43.4f, 25.0f, true);
	small(wb, { { 6.0f, 15.6f }, { 17.4f, 15.6f }, { 29.0f, 15.6f }, { 40.0f, 15.6f } }, 0x6u);
	small(wf, { { 7.0f, 35.6f }, { 18.6f, 35.6f }, { 30.0f, 35.6f } }, 0x2u);
	doors(wf, { { 42.0f, 19.0f } }, 0u);
	const WallSide bf = { { 45.0f, -44.0f, 0.0f }, kOnFront, 37.6f }, bl = { { 45.0f, -6.4f, 0.0f }, kOnLeft, 41.4f };
	doors(bf, { { 13.6f, 20.4f }, { 31.6f, 20.4f } }, 0x1u);
	shelf(bf, 8.6f, 19.4f, 15.8f, true);
	panelDoor(b, bf, 14.6f, 0.2f, 4.8f, 9.4f, door, blue);
	small(bf, { { 31.6f, 8.0f } }, 1u);
	doors(bl, { { 6.4f, 20.4f }, { 20.0f, 20.4f }, { 32.6f, 20.4f } }, 0x2u);
	shelf(bl, 2.6f, 10.4f, 15.8f, false);
	shelf(bl, 15.6f, 36.8f, 15.8f, true);
	small(bl, { { 6.4f, 8.0f }, { 20.0f, 8.0f }, { 32.6f, 8.0f } }, 0x4u);
	for (const WallSide &s : { tf, tr, wb, bl, tl })
		bareBricks(b, s, { { s.width * 0.31f, 12.6f }, { s.width * 0.88f, 28.6f }, { s.width * 0.12f, 31.0f } });

	// The terrace: grey tiles with yellow diamonds, a white balustrade.
	const Tint pale = { 0.60f, 0.635f, 0.65f, 0.75f, 0.0f, Concrete };
	b.tint = { 0.24f, 0.255f, 0.285f, 0.6f, 0.0f, Concrete };
	stripe(b, 3.8f, 44.6f, -43.6f, -6.8f, z + 0.1f);
	b.tint = { 0.59f, 0.53f, 0.27f, 0.6f, 0.0f, Plaster };
	b.stamps.clear();
	for (int i = 0; i < 7; ++i)
		for (int k = 0; k < 6; ++k)
			b.stamps.push_back({ b.part, { 5.2f * static_cast<float>(i), 5.2f * static_cast<float>(k), 0.0f } });
	++b.shape;
	b.face({ { 7.2f, -40.6f, z + 0.16f }, { 9.0f, -38.8f, z + 0.16f }, { 7.2f, -37.0f, z + 0.16f }, { 5.4f, -38.8f, z + 0.16f } });
	b.use(pale);
	b.loft({ flat(grown(base, 0.3f), z - 1.2f), flat(grown(base, 0.7f), z - 0.6f), flat(grown(base, 0.7f), z + 0.4f), flat(grown(base, -1.2f), z + 0.4f) }, false, false);
	balustrade(b, { 44.6f, -43.0f, z + 0.4f }, { 44.6f, -6.8f, z + 0.4f }, 3.6f, pale, 1.3f);
	balustrade(b, { 44.6f, -6.8f, z + 0.4f }, { 4.6f, -6.8f, z + 0.4f }, 3.6f, pale, 1.3f);

	yardWall(b, -34.4f, 64.2f, -78.8f, 38.2f, 6.0f, 13.4f, -10.6f, 0.0f, 20.4f, stucco, leaves, { 0.13f, 0.18f, 0.225f, 0.6f, 0.0f, Wood });
	// Ivy grown thick along the top.
	for (const Ring &r : { Ring{ { 61.2f, -77.0f, 12.8f }, { 61.2f, 36.4f, 12.8f } }, Ring{ { -31.4f, -77.0f, 12.8f }, { -31.4f, 36.4f, 12.8f } }, Ring{ { -30.0f, -75.8f, 12.8f }, { 60.0f, -75.8f, 12.8f } }, Ring{ { 5.0f, 35.2f, 12.8f }, { 60.0f, 35.2f, 12.8f } }, Ring{ { -30.0f, 35.2f, 12.8f }, { -15.0f, 35.2f, 12.8f } }, Ring{ { -13.6f, 35.2f, 19.4f }, { 3.4f, 35.2f, 19.4f } } })
		hedge(b, r[0], r[1], 6.6f, 3.4f, leaves);
	ivy(b, { { 64.2f, -78.6f, 0.0f }, kOnFront, 117.0f }, 0.0f, 117.0f, 5.0f, 14.6f, 210, 1.7f);
	ivy(b, { { 64.2f, 38.2f, 0.0f }, kOnLeft, 98.6f }, 0.0f, 58.0f, 5.0f, 14.6f, 105, 1.7f);
	ivy(b, { { 64.2f, 38.2f, 0.0f }, kOnLeft, 98.6f }, 80.0f, 98.6f, 5.0f, 14.6f, 36, 1.7f);
	ivy(b, { { -34.4f, 38.2f, 0.0f }, kOnBack, 117.0f }, 0.0f, 117.0f, 5.0f, 14.6f, 210, 1.7f);
	ivy(b, { { -34.4f, -78.8f, 0.0f }, kFore, 98.6f }, 0.0f, 98.6f, 5.0f, 14.6f, 180, 1.7f);

	teamBand(b, wing, 26.4f, 1.9f, 0.8f);
	teamBand(b, base, 27.4f, 1.9f, 0.8f);
	teamBand(b, tall, 50.4f, 1.9f, 1.0f);
	coils(b, { { 61.2f, -76.0f, 16.0f }, { 61.2f, 35.2f, 16.0f }, { 6.0f, 35.2f, 16.0f } });
	coils(b, { { -16.0f, 35.2f, 16.0f }, { -31.4f, 35.2f, 16.0f }, { -31.4f, -76.0f, 16.0f }, { 60.0f, -76.0f, 16.0f } });
	sandbags(b, { 42.0f, -40.0f, z }, { 42.0f, -10.0f, z }, 2);
	sandbags(b, { 47.0f, -8.0f, 0.0f }, { 47.0f, -24.0f, 0.0f });
	flagOfTheirs(b, { 43.65f, -62.05f, 60.5f });
}

// A tavern of yellow brick, each storey set back on the one below, a roof on pillars over the top: awnings of orange and olive.
void tavern(Builder &b)
{
	begin(b);
	b.gives(30.0f, 28.0f, 20.0f);
	b.gives(-30.0f, 24.0f, 18.0f);
	b.gives(26.0f, -30.0f, 18.0f);
	const Tint brick = { 0.555f, 0.43f, 0.315f, 0.92f, 0.0f, Brick, 0.49f, 0.395f, 0.30f }, slate = { 0.345f, 0.37f, 0.385f, 0.85f, 0.0f, Concrete }, pink = { 0.565f, 0.405f, 0.325f, 0.88f, 0.0f, Concrete }, floor = { 0.48f, 0.425f, 0.365f, 0.92f, 0.0f, Deck }, dark = { 0.10f, 0.10f, 0.125f, 0.65f, 0.0f, Plaster }, orange = { 0.47f, 0.24f, 0.125f, 0.9f, 0.0f, Plaster }, olive = { 0.27f, 0.26f, 0.115f, 0.9f, 0.0f, Plaster }, iron = { 0.25f, 0.165f, 0.12f, 0.8f, 0.0f, Bare }, trim = { 0.54f, 0.56f, 0.60f, 0.8f, 0.0f, Plaster };
	const Cover clay = { { 0.445f, 0.27f, 0.17f, 0.8f, 0.0f, Tiles }, 2.7f, 0.5f };
	const float w = 36.4f, z1 = 26.4f, z2 = 30.6f, z3 = 40.4f, z4 = 48.6f;
	const Line lower = rect(-w, w, -w, w), upper = { { -18.6f, -33.4f }, { 32.6f, -33.4f }, { 32.6f, 32.6f }, { -31.4f, 32.6f }, { -31.4f, -22.4f }, { -18.6f, -22.4f } };
	standing(b, lower, -0.3f, z1, brick);
	b.tint = slate;
	b.loft({ flat(lower, z1 - 0.2f), flat(grown(lower, 0.8f), z1 + 0.6f), flat(grown(lower, 0.8f), z2 - 1.0f) }, false, false);
	b.tint = pink;
	b.loft({ flat(grown(lower, 0.8f), z2 - 1.1f), flat(grown(lower, 1.1f), z2 - 0.9f), flat(grown(lower, 1.1f), z2), flat(grown(lower, -0.9f), z2), flat(grown(lower, -0.9f), z2 - 0.9f) }, false, false);
	b.tint = floor;
	++b.shape;
	b.face(flat(grown(lower, -0.8f), z2 - 0.8f));
	ledge(b, lower, 13.4f, 2.8f, 0.55f, slate);
	standing(b, upper, z2 - 1.0f, z3 - 0.6f, brick);
	b.tint = pink;
	b.loft({ flat(upper, z3 - 1.2f), flat(grown(upper, 0.9f), z3 - 0.8f), flat(grown(upper, 0.9f), z3 + 0.6f), flat(grown(upper, -0.6f), z3 + 0.6f), flat(grown(upper, -0.7f), z3) }, false, false);
	b.tint = floor;
	++b.shape;
	b.face(flat(grown(upper, -0.6f), z3));
	// Pillars, a beam of slate round their heads, the roof.
	b.tint = pink;
	for (P2 p : { P2{ 30.0f, -31.0f }, P2{ 30.0f, -16.0f }, P2{ 30.0f, 0.0f }, P2{ 30.0f, 15.0f }, P2{ 30.0f, 30.2f }, P2{ 14.0f, 30.2f }, P2{ -1.0f, 30.2f }, P2{ -15.0f, 30.2f }, P2{ -28.8f, 30.2f }, P2{ -28.8f, 13.0f }, P2{ -28.8f, -4.0f }, P2{ -28.8f, -20.2f }, P2{ -16.2f, -20.2f }, P2{ -16.2f, -31.0f }, P2{ 0.0f, -31.0f }, P2{ 15.0f, -31.0f } })
	{
		b.box(p.x - 0.95f, p.x + 0.95f, p.y - 0.95f, p.y + 0.95f, z3, z4 + 0.2f, 0.15f);
		b.box(p.x - 1.3f, p.x + 1.3f, p.y - 1.3f, p.y + 1.3f, z3, z3 + 0.8f, 0.1f);
	}
	const Line eave = { { -18.4f, -34.4f }, { 33.0f, -34.4f }, { 33.0f, 32.6f }, { -31.2f, 32.6f }, { -31.2f, -22.8f }, { -18.4f, -22.8f } };
	b.tint = slate;
	b.loft({ flat(grown(eave, -2.4f), z4), flat(eave, z4), flat(eave, z4 + 2.0f) }, false, false);
	b.tint = { 0.36f, 0.29f, 0.22f, 0.9f, 0.0f, Boards };
	++b.shape;
	{
		Ring under = flat(grown(eave, -2.0f), z4 + 0.6f);
		b.face(Ring(under.rbegin(), under.rend()));
	}
	const float ez = z4 + 1.8f, tz = 58.2f;
	const V3 apex = { 1.6f, -0.9f, tz }, c0 = { -18.4f, -34.6f, ez }, c1 = { 33.2f, -34.6f, ez }, c2 = { 33.2f, 32.8f, ez }, c3 = { -31.4f, 32.8f, ez };
	const float up = ez + (tz - ez) * (-18.4f + 31.4f) / 33.0f, along = ez + (tz - ez) * (34.6f - 22.8f) / 33.7f;
	slope(b, { c1, c2, apex }, clay, slate);
	slope(b, { c2, c3, apex }, clay, slate);
	slope(b, { c3, { -31.4f, -22.8f, ez }, { -18.4f, -22.8f, up }, apex }, clay, slate);
	slope(b, { c0, c1, apex, { -18.4f, -22.8f, along } }, clay, slate);
	for (V3 c : { c1, c2, c3 })
		capped(b, c + kUp * 0.3f, apex + kUp * 0.3f, { 0.31f, 0.16f, 0.095f, 0.8f }, 1.15f);
	capped(b, V3{ -18.4f, -22.8f, std::max(up, along) + 0.2f }, apex + kUp * 0.3f, { 0.31f, 0.16f, 0.095f, 0.8f }, 1.15f);

	for (Facing f : { Front, Left, Back, Right })
	{
		const WallSide s = sideOf(f, -w, w, -w, w);
		const float door = 11.4f;
		shop(b, s, door - 6.0f, door + 6.0f, 0.2f, 11.4f, 4, 1 + (f == Left || f == Right ? 1 : 0), dark);
		archDoors(b, s, { { 34.0f, 0.0f }, { 56.6f, 0.0f } }, 6.4f, 10.6f, { 0.155f, 0.155f, 0.215f, 0.65f, 0.0f, Plaster }, { 0.44f, 0.34f, 0.26f, 0.9f, 0.0f, Concrete }, 1.8f, 0.8f);
		nailed(b, s, { { 34.0f, 5.0f }, { 56.6f, 5.0f } }, 6.4f, 9.0f, f == Front || f == Right ? 0x1u : 0x2u);
		const Spots at = { { 20.6f, 21.2f }, { 48.0f, 21.2f } };
		glaze(b, s, at, { 5.6f, 6.2f, 1, 1, slate, kPane, 0.7f }, f == Front ? 0x3u : 0x1u);
		for (P2 p : at)
			canopy(b, s, p.x - 4.4f, p.x + 4.4f, barrel(25.6f, 5.2f, 3.6f), 3, orange, olive);
		if (f == Front || f == Back)
			canopy(b, s, door - 6.6f, door + 6.6f, barrel(17.4f, 5.4f, 4.2f), 3, orange, olive);
		else
			board(b, s.at(door, 14.8f), s.right, kUp, { 11.4f, 2.4f, { 0.10f, 0.15f, 0.20f, 0.6f, 0.0f, Plaster }, slate, { 0.72f, 0.66f, 0.50f, 0.6f }, f == Left ? "TFOHX" : "HOBT", Neon, 0.8f });
		for (P2 p : { P2{ 0.8f, 4.6f }, P2{ 18.4f, 30.0f }, P2{ 38.2f, 52.6f }, P2{ 60.8f, 72.0f } }) // a low railing before the wall
		{
			const int n = static_cast<int>((p.y - p.x) / 1.4f);
			b.tint = iron;
			bar(b, s.at(p.x, 3.6f, 0.5f), s.at(p.y, 3.6f, 0.5f), 0.14f);
			repeat(b, s.right * ((p.y - p.x) / static_cast<float>(n)), n + 1);
			bar(b, s.at(p.x, 0.0f, 0.5f), s.at(p.x, 4.6f, 0.5f), 0.12f);
			b.use(iron);
		}
	}
	auto high = [&](const WallSide &s, const Spots &at, uint32_t lamps) {
		hooded(b, s, at, { 4.6f, 5.4f, 1, 1, trim, { 0.045f, 0.05f, 0.10f, 0.1f }, 0.0f }, lamps, ~lamps & 0x3u);
	};
	high({ { 32.6f, -33.4f, 0.0f }, kOnFront, 66.0f }, { { 16.6f, 33.6f }, { 49.6f, 33.6f } }, 0x1u);
	high({ { 32.6f, 32.6f, 0.0f }, kOnLeft, 64.0f }, { { 15.6f, 33.6f }, { 48.4f, 33.6f } }, 0x2u);
	high({ { -31.4f, 32.6f, 0.0f }, kOnBack, 55.0f }, { { 10.0f, 33.6f }, { 38.6f, 33.6f } }, 0x1u);
	high({ { -18.6f, -33.4f, 0.0f }, kFore, 51.2f }, { { 8.0f, 33.6f }, { 38.0f, 33.6f } }, 0x2u);
	high({ { -31.4f, -22.4f, 0.0f }, kFore, 12.8f }, { { 6.4f, 33.6f } }, 0x1u);
	{
		const Aside aside(b); // a creeper up one wall
		b.on("PLANE05", "PLANE05");
		ivy(b, { { -w, -w - 0.6f, 0.0f }, kFore, 72.8f }, 39.4f, 53.0f, -0.2f, 21.6f, 84, 1.5f);
	}
	// Tables under the roof.
	const Tint cloth = { 0.60f, 0.57f, 0.50f, 0.9f, 0.0f, Plaster };
	b.tint = cloth;
	for (P2 p : { P2{ 22.0f, 22.0f }, P2{ 22.0f, -2.0f }, P2{ 6.0f, 22.0f }, P2{ -20.0f, 20.0f }, P2{ 20.0f, -24.0f }, P2{ -8.0f, -23.0f }, P2{ -21.0f, 0.0f } })
	{
		b.turned({ p.x, p.y, z3 }, { p.x, p.y, z3 + 3.4f }, { { 0.0f, 1.9f }, { 0.94f, 2.4f }, { 1.0f, 2.3f } }, 8);
		b.tint = iron;
		for (float k : { -1.0f, 1.0f })
			b.box(p.x + k * 3.6f - 0.8f, p.x + k * 3.6f + 0.8f, p.y - 0.8f, p.y + 0.8f, z3 + 0.1f, z3 + 2.0f, 0.1f);
		b.tint = cloth;
	}
	teamBand(b, grown(lower, 0.4f), 24.2f, 1.9f, 1.0f);
	coils(b, { { 36.6f, -36.0f, z2 }, { 36.6f, 36.6f, z2 }, { -36.0f, 36.6f, z2 } }, 3.6f);
	coils(b, { { -36.4f, 36.0f, z2 }, { -36.4f, -36.0f, z2 }, { 36.0f, -36.4f, z2 } }, 3.6f);
	sandbags(b, { 30.4f, -28.0f, z3 }, { 30.4f, 28.0f, z3 }, 2);
	sandbags(b, { 28.0f, 30.6f, z3 }, { -27.0f, 30.6f, z3 }, 2);
	sandbags(b, { -29.4f, 28.0f, z3 }, { -29.4f, -18.0f, z3 }, 2);
	sandbags(b, { 41.0f, 0.0f, 0.0f }, { 41.0f, 14.0f, 0.0f });
	flagOfTheirs(b, { -17.65f, -21.3f, 50.7f });
}

// ---- Great houses of the town ----

Line disc(float r, int n = 20)
{
	return around(0.0f, 0.0f, r, n);
}
// A roof of metal sheets: raised seams from the eaves up to the ridge or the hip. The corners as in slope().
void metalRoof(Builder &b, const Ring &c, Tint metal, float step, Tint boards)
{
	slope(b, c, { metal, 200.0f, 0.25f }, boards);
	const V3 along = c[1] - c[0], way = unit(along), out = unit(cross(along, c[2] - c[0])), up = cross(out, way);
	const float l = dot(along, way), left = dot(c.back() - c[0], way), right = dot(c[2] - c[0], way), rise = dot(c[2] - c[0], up);
	const int n = std::max(static_cast<int>(l / step), 1);
	b.tint = metal;
	for (int i = 0; i <= n; ++i)
	{
		const float a = 0.4f + (l - 0.8f) * static_cast<float>(i) / static_cast<float>(n);
		const float h = a < left ? rise * a / left : a > right ? rise * (l - a) / (l - right) : rise;
		if (h > 1.5f)
			stick(b, c[0] + way * a + up * 0.1f + out * 0.3f, c[0] + way * a + up * (h - 0.2f) + out * 0.3f, out, 0.38f, 0.45f);
	}
}
// The face of a clock.
void clockFace(Builder &b, V3 at, V3 right, float r)
{
	const V3 out = cross(right, kUp);
	b.tint = { 0.17f, 0.15f, 0.12f, 0.6f, 0.0f, Plaster };
	b.plaque(at, right, kUp, disc(r * 1.14f), 0.45f);
	b.tint = { 0.66f, 0.64f, 0.58f, 0.6f };
	shape(b, at + out * 0.48f, right, disc(r));
	shining(b, { 1.0f, 0.93f, 0.72f }, [&] { shape(b, at + out * 0.5f, right, disc(r * 0.98f)); });
	b.tint = kBore;
	for (int i = 0; i < 12; ++i)
	{
		const float a = 0.5235988f * static_cast<float>(i);
		const V3 d = right * std::sin(a) + kUp * std::cos(a);
		sheet(b, at + out * 0.54f + d * (r * 0.83f), cross(kUp, out) * std::cos(a) - kUp * std::sin(a), d, r * 0.09f, r * (i % 3 == 0 ? 0.26f : 0.16f));
	}
	for (P2 hand : { P2{ 1.05f, 0.5f }, P2{ 4.0f, 0.72f } })
	{
		const V3 d = right * std::sin(hand.x) + kUp * std::cos(hand.x);
		sheet(b, at + out * 0.57f + d * (r * hand.y * 0.42f), cross(d, out), d, r * 0.1f, r * hand.y);
	}
}
// A round window of coloured glass in a ring of stone.
void rose(Builder &b, const WallSide &s, float a, float z, float r, Tint stone)
{
	const V3 o = s.at(a, z), out = s.out();
	b.tint = stone;
	b.plaque(o, s.right, kUp, disc(r * 1.13f, 24), 0.9f, 0.25f);
	b.tint = { 0.085f, 0.075f, 0.08f, 0.3f };
	shape(b, o + out * 0.93f, s.right, disc(r, 24));
	b.tint = stone;
	for (int i = 0; i < 6; ++i)
	{
		const float t = 0.5235988f * static_cast<float>(i);
		const V3 d = s.right * std::cos(t) + kUp * std::sin(t);
		sheet(b, o + out * 0.97f, d, cross(out, d), r * 1.98f, r * 0.055f);
	}
	const Tint glass[3] = { { 0.33f, 0.125f, 0.12f, 0.2f }, { 0.17f, 0.25f, 0.33f, 0.2f }, { 0.36f, 0.25f, 0.20f, 0.2f } };
	const V3 light[3] = { { 1.0f, 0.36f, 0.26f }, { 0.42f, 0.66f, 1.0f }, { 1.0f, 0.80f, 0.42f } };
	struct Ringful { int n; float at, size, turn; };
	const Ringful all[4] = { { 24, 0.88f, 0.085f, 0.1309f }, { 12, 0.66f, 0.12f, 0.2618f }, { 12, 0.42f, 0.085f, 0.2618f }, { 6, 0.22f, 0.085f, 0.5236f } };
	for (int k = 0; k < 3; ++k)
		for (const Ringful &g : all)
		{
			b.stamps.clear();
			V3 first = {};
			for (int i = 0; i < g.n; ++i)
			{
				if ((i + (g.n == 6 ? 1 : 0)) % 3 != k)
					continue;
				const float t = g.turn + 6.2831853f * static_cast<float>(i) / static_cast<float>(g.n);
				const V3 p = o + s.right * (r * g.at * std::cos(t)) + kUp * (r * g.at * std::sin(t));
				if (b.stamps.empty())
					first = p;
				b.stamps.push_back({ b.part, b.turnedTo(p - first) });
			}
			if (b.stamps.empty())
				continue;
			b.tint = glass[k];
			shape(b, first + out * 1.0f, s.right, disc(r * g.size, 6));
			shining(b, light[k], [&] { shape(b, first + out * 1.03f, s.right, disc(r * g.size * 0.95f, 6)); });
		}
	b.use(stone);
}
// A plain spike with a ball: what stands on a spire.
void finial(Builder &b, V3 at, float h, Tint metal)
{
	b.tint = metal;
	b.turned(at, at + kUp * h, { { 0.0f, 0.3f }, { 0.35f, 0.22f }, { 0.42f, 0.6f }, { 0.55f, 0.75f }, { 0.68f, 0.6f }, { 0.74f, 0.18f }, { 1.0f, 0.05f } }, 8);
}

// The town hall: a long house of grey stone with rounded ends, tiles of old rose, and a clock tower of five storeys, each under a skirt of tiles.
void townHall(Builder &b)
{
	begin(b);
	b.gives(16.0f, 38.0f, 20.0f);
	b.gives(-20.0f, 20.0f, 20.0f);
	b.gives(8.0f, -44.0f, 15.0f);
	const Tint wall = { 0.47f, 0.475f, 0.435f, 0.92f, 0.0f, Stone, 0.36f, 0.365f, 0.335f }, trim = { 0.50f, 0.485f, 0.45f, 0.88f, 0.0f, Concrete }, frame = { 0.52f, 0.50f, 0.50f, 0.7f, 0.0f, Plaster }, glass = { 0.29f, 0.265f, 0.30f, 0.14f }, blue = { 0.08f, 0.135f, 0.255f, 0.7f, 0.0f, Plaster }, boards = { 0.20f, 0.135f, 0.12f, 0.85f, 0.0f, Wood };
	const Cover tiles = { { 0.345f, 0.27f, 0.245f, 0.78f, 0.0f, Tiles }, 3.4f, 0.55f };
	const float e = 27.6f, top = 55.8f, w = 24.6f;
	const Line plan = { { w, -30.0f }, { w, 31.0f }, { 20.0f, 42.4f }, { 8.8f, 48.6f }, { -8.8f, 48.6f }, { -20.0f, 42.4f }, { -w, 31.0f }, { -w, -30.0f } };
	standing(b, plan, -0.3f, e + 1.0f, wall);
	footing(b, plan, 2.6f, trim, 0.5f);
	peak(b, { -w, -30.0f, e + 0.8f }, { w, -30.0f, e + 0.8f }, { 0.0f, -30.0f, 54.0f }, wall);
	const V3 r0 = { 0.0f, -33.0f, top }, r1 = { 0.0f, 35.0f, top };
	const Ring low = { { 28.2f, -33.0f, e }, { 28.2f, 32.4f, e }, { 23.0f, 45.2f, e }, { 10.0f, 52.2f, e }, { -10.0f, 52.2f, e }, { -23.0f, 45.2f, e }, { -28.2f, 32.4f, e }, { -28.2f, -33.0f, e } };
	slope(b, { low[0], low[1], r1, r0 }, tiles, boards);
	slope(b, { low[6], low[7], r0, r1 }, tiles, boards);
	for (size_t i = 1u; i < 6u; ++i)
		slope(b, { low[i], low[i + 1u], r1 }, tiles, boards);
	for (size_t i = 1u; i < 7u; ++i)
		capped(b, low[i] + kUp * 0.4f, r1 + kUp * 0.4f, tiles.skin, 1.1f);
	capped(b, r0 + kUp * 0.4f, r1 + kUp * 0.4f, tiles.skin, 1.25f);
	for (float k : { 1.0f, -1.0f }) // the tiles along the gable
		capped(b, V3{ k * 27.8f, -32.2f, e + 0.6f }, V3{ 0.0f, -32.2f, top + 0.4f }, tiles.skin, 1.0f);

	// The round bays on both sides, their roofs run into the big one.
	const float ry = -10.9f, rt = 45.6f, re = 30.6f, meet = 28.2f * (top - rt) / (top - e);
	for (float k : { 1.0f, -1.0f })
	{
		Line bay = { { 23.6f, ry - 10.6f }, { 28.8f, ry - 10.2f }, { 34.2f, ry - 5.4f }, { 34.2f, ry + 5.4f }, { 28.8f, ry + 10.2f }, { 23.6f, ry + 10.6f } };
		Ring eave = { { 22.6f, ry - 13.0f, re }, { 27.4f, ry - 13.0f, re }, { 34.4f, ry - 11.4f, re }, { 38.6f, ry - 5.4f, re }, { 38.6f, ry + 5.4f, re }, { 34.4f, ry + 11.4f, re }, { 27.4f, ry + 13.0f, re }, { 22.6f, ry + 13.0f, re } };
		const V3 tip = { k * 28.4f, ry, rt }, in = { k * meet, ry, rt };
		if (k < 0.0f)
		{
			for (P2 &p : bay)
				p.x = -p.x;
			std::reverse(bay.begin(), bay.end());
			for (V3 &p : eave)
				p.x = -p.x;
			std::reverse(eave.begin(), eave.end());
		}
		standing(b, bay, -0.3f, re + 0.8f, wall);
		footing(b, bay, 2.6f, trim, 0.5f);
		slope(b, { eave[0], eave[1], tip, in }, tiles, boards);
		slope(b, { eave[6], eave[7], in, tip }, tiles, boards);
		for (size_t i = 1u; i < 6u; ++i)
			slope(b, { eave[i], eave[i + 1u], tip }, tiles, boards);
		for (size_t i = 1u; i < 7u; ++i)
			capped(b, eave[i] + kUp * 0.4f, tip + kUp * 0.4f, tiles.skin, 0.95f);
		capped(b, in + kUp * 0.3f, tip + kUp * 0.3f, tiles.skin, 1.0f);
		for (size_t i = 1u; i < 4u; ++i)
		{
			const WallSide s = wallOf(bay, i);
			archWindows(b, s, { { s.width * 0.5f, 8.4f } }, i == 2u ? 5.0f : 3.6f, 14.6f, frame, glass, 1, 3, i == 2u ? 1u : 0u);
			nailed(b, s, { { s.width * 0.5f, 14.6f } }, 4.4f, 10.0f, i == 2u ? 0u : 1u);
		}
	}
	for (size_t i = 1u; i < 6u; ++i)
	{
		const WallSide s = wallOf(plan, i);
		archWindows(b, s, { { s.width * 0.5f, 7.6f } }, 4.6f, 14.8f, frame, glass, 1, 3, i % 2u);
		nailed(b, s, { { s.width * 0.5f, 14.0f } }, 4.6f, 10.0f, (i + 1u) % 2u);
	}
	for (size_t i : { size_t(0), size_t(6) })
	{
		const WallSide s = wallOf(plan, i);
		const Spots at = i == 0u ? Spots{ { 46.0f, 14.4f }, { 4.0f, 14.4f } } : Spots{ { 15.0f, 14.4f }, { 57.0f, 14.4f } };
		glaze(b, s, at, { 5.6f, 8.6f, 1, 2, frame, glass, 1.0f }, 0x1u);
		nailed(b, s, at, 5.6f, 8.6f, 0x2u);
	}
	{
		const WallSide s = wallOf(plan, 7u);
		archWindows(b, s, { { 8.0f, 7.0f }, { 41.2f, 7.0f } }, 4.6f, 14.6f, frame, glass, 1, 3, 0x2u);
	}

	// The tower.
	const float cy = -38.7f;
	const float half[5] = { 9.4f, 8.9f, 8.4f, 7.9f, 7.5f }, foot[5] = { -0.3f, 19.6f, 38.8f, 57.0f, 74.4f }, head[4] = { 24.8f, 43.4f, 61.0f, 78.0f };
	for (int i = 0; i < 4; ++i)
	{
		const float h = half[i], n = half[i + 1] - 0.1f, z = foot[i + 1];
		standing(b, rect(-h, h, cy - h, cy + h), foot[i] + (i > 0 ? 3.0f : 0.0f), z + 0.8f, wall);
		allQuoins(b, -h, h, cy - h, cy + h, foot[i] + (i > 0 ? 4.0f : 0.3f), z - 0.8f, trim, 0.9f);
		const float o = h + 1.9f;
		hippedRoof(b, { flat(rect(-o, o, cy - o, cy + o), z), flat(rect(-n, n, cy - n, cy + n), head[i]) }, tiles, true, false, boards);
	}
	footing(b, rect(-9.4f, 9.4f, cy - 9.4f, cy + 9.4f), 2.0f, trim, 0.5f);
	const float h1 = half[1], h2 = half[2], h3 = half[3];
	for (Facing f : { Front, Left, Back, Right })
	{
		const WallSide s1 = sideOf(f, -h1, h1, cy - h1, cy + h1), s2 = sideOf(f, -h2, h2, cy - h2, cy + h2), s3 = sideOf(f, -h3, h3, cy - h3, cy + h3);
		const bool open = f == Right || f == Left;
		if (f != Left)
			clockFace(b, s1.at(h1, 31.4f), s1.right, 4.3f);
		archWindows(b, s2, { { h2, 45.8f } }, 4.6f, 9.6f, frame, glass, 1, 2, open ? 1u : 0u);
		archWindows(b, s3, { { h3, 63.6f } }, 4.4f, 9.4f, frame, glass, 1, 2, open ? 0u : 1u);
		if (open)
		{
			shutters(b, s2, { { h2, 50.0f } }, 4.6f, 8.2f, blue);
			shutters(b, s3, { { h3, 67.6f } }, 4.4f, 8.0f, blue);
		}
	}
	const WallSide door = { { -9.4f, cy - 9.4f, 0.0f }, kFore, 18.8f };
	archDoors(b, door, { { 9.4f, 0.6f } }, 10.4f, 15.6f, { 0.215f, 0.095f, 0.065f, 0.75f, 0.0f, Wood }, trim, -1.0f, 1.2f);
	b.tint = trim;
	b.box(-7.4f, 7.4f, cy - 11.2f, cy - 9.0f, -0.3f, 0.7f, 0.15f);
	for (Facing f : { Front, Back })
		archWindows(b, sideOf(f, -9.4f, 9.4f, cy - 9.4f, cy + 9.4f), { { f == Front ? 7.0f : 11.8f, 6.0f } }, 4.2f, 10.4f, frame, glass, 1, 2);
	// The drum over it, the lantern, the spire.
	const V3 axis = { 0.0f, cy, 0.0f };
	b.tint = wall;
	++b.shape;
	b.face(flat(rect(-half[4], half[4], cy - half[4], cy + half[4]), 77.6f));
	b.turned(axis + kUp * 77.0f, axis + kUp * 82.4f, { { 0.0f, 6.6f }, { 1.0f, 6.6f } }, 10);
	b.turned(axis + kUp * 85.0f, axis + kUp * 92.0f, { { 0.0f, 3.2f }, { 1.0f, 3.2f } }, 10);
	const Line drum = around(0.0f, cy, 6.6f, 10), lantern = around(0.0f, cy, 3.2f, 10);
	hippedRoof(b, { flat(around(0.0f, cy, 7.2f, 10), 82.0f), flat(around(0.0f, cy, 3.0f, 10), 85.4f) }, { tiles.skin, 2.6f, 0.4f }, true, false, boards);
	hippedRoof(b, { flat(around(0.0f, cy, 3.9f, 10), 91.0f), flat(around(0.0f, cy, 0.35f, 10), 97.6f) }, { tiles.skin, 2.6f, 0.35f }, false, false, boards);
	for (size_t i = 0; i < 10u; ++i)
	{
		const WallSide s = wallOf(drum, i), l = wallOf(lantern, i);
		glaze(b, s, { { s.width * 0.5f, 79.6f } }, { 2.0f, 3.0f, 1, 1, frame, kPane, 0.2f }, i % 3u == 0u ? 1u : 0u);
		b.tint = kPane;
		shape(b, l.at(l.width * 0.5f, 87.0f, 0.1f), l.right, archShape(1.1f, 3.6f, 0.55f, 4));
		shining(b, { 1.0f, 0.86f, 0.52f }, [&] { shape(b, l.at(l.width * 0.5f, 87.1f, 0.13f), l.right, archShape(1.0f, 3.4f, 0.5f, 4)); });
	}
	finial(b, axis + kUp * 97.2f, 3.0f, { 0.36f, 0.29f, 0.14f, 0.4f, 0.4f, Bare });

	teamBand(b, plan, 24.6f, 1.9f, 0.7f);
	teamBand(b, rect(-h2, h2, cy - h2, cy + h2), 42.8f, 1.7f, 1.9f);
	sandbags(b, { 26.6f, 4.0f, 0.0f }, { 26.6f, 28.0f, 0.0f });
	sandbags(b, { -26.6f, 4.0f, 0.0f }, { -26.6f, 28.0f, 0.0f });
	sandbags(b, { 12.4f, -46.0f, 0.0f }, { 12.4f, -34.0f, 0.0f });
	coils(b, { { 30.0f, 32.0f, 0.0f }, { 24.0f, 47.0f, 0.0f }, { 10.0f, 54.0f, 0.0f }, { -10.0f, 54.0f, 0.0f }, { -24.0f, 47.0f, 0.0f }, { -30.0f, 32.0f, 0.0f } });
	flagOfTheirs(b, { -0.05f, 0.0f, 51.9f });
}

// The old museum: a cross of steep pale-blue lead roofs, a dome over the middle, a rounded end, two tall towers beside the stairs.
void oldMuseum(Builder &b)
{
	begin(b);
	b.gives(34.0f, 72.0f, 28.0f);
	b.gives(-46.0f, 6.0f, 24.0f);
	b.gives(30.0f, -66.0f, 20.0f);
	const Tint pale = { 0.49f, 0.47f, 0.46f, 0.92f, 0.0f, Concrete, 0.24f, 0.225f, 0.215f }, white = { 0.56f, 0.54f, 0.53f, 0.9f, 0.0f, Concrete }, ochre = { 0.435f, 0.37f, 0.265f, 0.9f, 0.0f, Concrete, 0.25f, 0.21f, 0.15f }, soot = { 0.10f, 0.095f, 0.09f, 0.9f }, dim = { 0.10f, 0.105f, 0.12f, 0.12f }, lead = { 0.445f, 0.545f, 0.595f, 0.75f, 0.0f, Plaster }, domeStone = { 0.52f, 0.50f, 0.505f, 0.8f, 0.0f, Concrete, 0.36f, 0.34f, 0.35f };
	const Line plan = { { 52.0f, -26.5f }, { 52.0f, 20.0f }, { 52.0f, 50.0f }, { 37.0f, 86.0f }, { 0.0f, 103.6f }, { -37.0f, 86.0f }, { -52.0f, 50.0f }, { -52.0f, 20.0f }, { -52.0f, -26.5f }, { -22.5f, -26.5f }, { -22.5f, -82.0f }, { 22.5f, -82.0f }, { 22.5f, -26.5f } };
	const float e = 58.8f, top = 80.4f, cy = -3.5f;
	standing(b, plan, -0.3f, 53.6f, pale);
	standing(b, rect(-52.0f, 52.0f, -26.5f, 20.0f), 53.0f, e + 0.6f, pale);
	standing(b, rect(-22.5f, 22.5f, -82.0f, -26.0f), 53.0f, e + 0.6f, pale);
	standing(b, { { 22.5f, 19.0f }, { 22.5f, 51.0f }, { 16.0f, 66.0f }, { 0.0f, 73.0f }, { -16.0f, 66.0f }, { -22.5f, 51.0f }, { -22.5f, 19.0f } }, 50.0f, e + 0.6f, pale);
	b.tint = white;
	b.loft({ flat(grown(plan, 1.0f), -0.3f), flat(grown(plan, 1.0f), 1.2f), flat(plan, 2.0f) }, false, false);
	for (P2 l : { P2{ 19.4f, 0.8f }, P2{ 24.2f, 1.1f }, P2{ 37.0f, 1.1f } })
		ledge(b, plan, l.x, 1.1f, l.y, white);
	b.tint = ochre;
	b.loft({ flat(grown(plan, 0.15f), 25.2f), flat(grown(plan, 0.15f), 37.2f) }, false, false);
	const Line oval = { { 52.0f, 20.0f }, { 52.0f, 50.0f }, { 37.0f, 86.0f }, { 0.0f, 103.6f }, { -37.0f, 86.0f }, { -52.0f, 50.0f }, { -52.0f, 20.0f } };
	flatTop(b, oval, 53.0f, { 0.32f, 0.30f, 0.27f, 0.95f, 0.0f, Earth }, { 0.27f, 0.25f, 0.235f, 0.9f, 0.0f, Concrete });
	for (P2 p : { P2{ 41.7f, 45.0f }, P2{ -10.0f, 85.0f }, P2{ -38.0f, 28.0f }, P2{ 27.0f, 78.0f } })
		rooflight(b, p.x, p.y, 53.0f, 5.4f, 5.4f, 1.4f);

	// Along every wall: arches below, a loggia of ochre columns, pairs of narrow windows.
	for (size_t i = 0; i < plan.size(); ++i)
	{
		const WallSide s = wallOf(plan, i);
		const bool transept = i == 0u || i == 7u, face = i == 10u;
		if (face)
			continue;
		const int n = std::max(static_cast<int>(std::lround(s.width / 9.8f)), 2);
		const float step = s.width / static_cast<float>(n);
		std::vector<float> across, pairs;
		for (int k = 0; k < n; ++k)
		{
			across.push_back(step * (static_cast<float>(k) + 0.5f));
			pairs.push_back(across.back() - 2.0f);
			pairs.push_back(across.back() + 2.0f);
		}
		archWindows(b, s, grid(across, { 2.2f }), 5.8f, 14.8f, white, dim, 1, 1, 0x29u << (i % 3u), -1.0f, 1.0f);
		nailed(b, s, grid(across, { 7.6f }), 5.8f, 9.0f, 0x12u);
		panel(b, movedOut(s, 0.12f), 1.0f, s.width - 1.0f, 26.6f, 35.8f, soot);
		const int columns = std::max(static_cast<int>(s.width / 4.2f), 2);
		repeat(b, s.right * ((s.width - 1.6f) / static_cast<float>(columns)), columns + 1);
		b.tint = ochre;
		b.turned(s.at(0.8f, 25.4f, 0.75f), s.at(0.8f, 37.0f, 0.75f), { { 0.0f, 0.75f }, { 1.0f, 0.7f } }, 5, false);
		b.use(ochre);
		if (!transept)
			archWindows(b, s, grid(pairs, { 40.4f }), 2.6f, 9.6f, white, dim, 0, 1, 0x65u << (i % 2u), -1.0f, 0.6f);
		if (i >= 1u && i <= 6u)
		{
			repeat(b, s.right * 5.2f, static_cast<int>(s.width / 5.2f));
			b.tint = white;
			b.plaque(s.at(1.5f, 51.6f), s.right, kUp, 1.4f, 1.3f, 1.0f);
			b.use(white);
		}
	}
	ledge(b, plan, 52.2f, 1.0f, 1.2f, white);

	// The roofs.
	const Tint eaves = { 0.42f, 0.42f, 0.42f, 0.85f, 0.0f, Concrete };
	const float h = 24.2f, n0 = -83.0f, t = 53.2f;
	metalRoof(b, { { h, n0, e }, { h, -20.0f, e }, { 0.0f, -20.0f, top }, { 0.0f, n0, top } }, lead, 5.2f, eaves);
	metalRoof(b, { { -h, -20.0f, e }, { -h, n0, e }, { 0.0f, n0, top }, { 0.0f, -20.0f, top } }, lead, 5.2f, eaves);
	metalRoof(b, { { h, 16.0f, e }, { h, 51.0f, e }, { 0.0f, 51.0f, top }, { 0.0f, 16.0f, top } }, lead, 5.2f, eaves);
	metalRoof(b, { { -h, 51.0f, e }, { -h, 16.0f, e }, { 0.0f, 16.0f, top }, { 0.0f, 51.0f, top } }, lead, 5.2f, eaves);
	const Ring end = { { h, 51.0f, e }, { 17.4f, 67.6f, e }, { 0.0f, 75.2f, e }, { -17.4f, 67.6f, e }, { -h, 51.0f, e } };
	for (size_t i = 0; i < 4u; ++i)
		metalRoof(b, { end[i], end[i + 1u], { 0.0f, 51.0f, top } }, lead, 5.2f, eaves);
	for (float k : { 1.0f, -1.0f })
	{
		const float a = k * t, c = k * 14.0f;
		Ring front = { { a, cy + 24.4f, e }, { c, cy + 24.4f, e }, { c, cy, top }, { a, cy, top } }, back = { { c, cy - 24.4f, e }, { a, cy - 24.4f, e }, { a, cy, top }, { c, cy, top } };
		if (k < 0.0f)
		{
			front = { { c, cy + 24.4f, e }, { a, cy + 24.4f, e }, { a, cy, top }, { c, cy, top } };
			back = { { a, cy - 24.4f, e }, { c, cy - 24.4f, e }, { c, cy, top }, { a, cy, top } };
		}
		metalRoof(b, front, lead, 5.2f, eaves);
		metalRoof(b, back, lead, 5.2f, eaves);
		capped(b, { std::min(a, c), cy, top + 0.4f }, { std::max(a, c), cy, top + 0.4f }, eaves, 1.0f, 6.0f);
		const WallSide s = k > 0.0f ? WallSide{ { 52.0f, -26.5f, 0.0f }, kOnFront, 46.5f } : WallSide{ { -52.0f, 20.0f, 0.0f }, kOnBack, 46.5f };
		peak(b, s.at(0.0f, e), s.at(46.5f, e), s.at(23.2f, top - 0.6f), pale);
		b.tint = white; // a rim of stone up both sides of the gable
		for (float m : { 0.0f, 46.5f })
			stick(b, s.at(m, e + 0.6f, 0.3f), s.at(23.2f, top - 0.4f, 0.3f), s.out(), 1.5f, 1.1f);
		rose(b, s, 23.2f, 54.6f, 14.6f, white);
		archWindows(b, s, { { 3.4f, 40.4f }, { 43.0f, 40.4f } }, 2.6f, 9.6f, white, dim, 0, 1, 0u, -1.0f, 0.6f);
	}
	capped(b, { 0.0f, n0, top + 0.4f }, { 0.0f, -20.0f, top + 0.4f }, eaves, 1.0f, 6.0f);
	capped(b, { 0.0f, 16.0f, top + 0.4f }, { 0.0f, 51.0f, top + 0.4f }, eaves, 1.0f, 6.0f);
	b.tint = soot; // small hoods that let the air out of the lofts
	for (V3 p : { V3{ 1.0f, -36.0f, 0.3f }, V3{ 1.0f, -52.0f, 0.6f }, V3{ 1.0f, -68.0f, 0.3f }, V3{ 1.0f, 28.0f, 0.35f }, V3{ 1.0f, 42.0f, 0.65f }, V3{ -1.0f, -36.0f, 0.6f }, V3{ -1.0f, -54.0f, 0.3f }, V3{ -1.0f, -70.0f, 0.6f }, V3{ -1.0f, 28.0f, 0.65f }, V3{ -1.0f, 42.0f, 0.35f } })
	{
		const float x = p.x * h * (1.0f - p.z), z = e + (top - e) * p.z;
		b.box(x - 0.9f, x + 0.9f, p.y - 0.8f, p.y + 0.8f, z - 0.6f, z + 1.7f, 0.3f);
	}

	// The front: doors under round arches at the head of the stairs, four tall columns, a gable.
	const WallSide face = wallOf(plan, 10u);
	peak(b, face.at(0.0f, e), face.at(45.0f, e), face.at(22.5f, top - 0.6f), pale);
	b.tint = white;
	for (float m : { 0.0f, 45.0f })
		stick(b, face.at(m, e + 0.6f, 0.3f), face.at(22.5f, top - 0.4f, 0.3f), face.out(), 1.5f, 1.4f);
	rose(b, face, 22.5f, 66.6f, 5.4f, white);
	panel(b, movedOut(face, 0.2f), 5.0f, 40.0f, 14.0f, 47.0f, { 0.21f, 0.185f, 0.15f, 0.9f, 0.0f, Concrete });
	archDoors(b, movedOut(face, 0.25f), { { 12.6f, 13.8f }, { 22.5f, 13.8f }, { 32.4f, 13.8f } }, 6.2f, 15.0f, { 0.19f, 0.115f, 0.075f, 0.75f, 0.0f, Wood }, ochre, -1.0f, 0.9f);
	archWindows(b, movedOut(face, 0.25f), { { 12.6f, 34.0f }, { 22.5f, 34.0f }, { 32.4f, 34.0f } }, 4.4f, 10.0f, white, dim, 1, 2, 0x5u);
	b.tint = ochre;
	for (float a : { 7.6f, 17.5f, 27.5f, 37.4f })
		b.turned(face.at(a, 13.4f, 2.2f), face.at(a, 48.0f, 2.2f), { { 0.0f, 1.9f }, { 0.05f, 1.35f }, { 0.92f, 1.15f }, { 1.0f, 1.9f } }, 10);
	b.tint = white;
	b.plaque(face.at(22.5f, 50.4f), face.right, kUp, 40.0f, 5.0f, 4.0f, 0.3f);
	b.plaque(face.at(22.5f, 53.2f), face.right, kUp, 42.0f, 1.2f, 4.8f, 0.2f);
	const Tint stair = { 0.37f, 0.365f, 0.36f, 0.92f, 0.0f, Concrete };
	steps(b, { 0.0f, -90.0f, 0.0f }, { 0.0f, -82.4f, 13.4f }, kFore, 41.0f, 11, stair, 0.9f, true);

	// The towers.
	for (float k : { 1.0f, -1.0f })
	{
		const float x = k * 30.4f, y = -74.4f;
		struct Stage { float z0, z1, half; };
		const Stage stages[4] = { { -0.3f, 27.6f, 8.0f }, { 27.6f, 61.0f, 7.5f }, { 61.0f, 82.0f, 7.2f }, { 82.0f, 104.0f, 6.9f } };
		for (int i = 0; i < 4; ++i)
		{
			const Stage &g = stages[i];
			const Line at = rect(x - g.half, x + g.half, y - g.half, y + g.half);
			standing(b, at, g.z0, g.z1, i == 0 ? ochre : pale);
			ledge(b, at, g.z1 - 1.0f, 1.8f, 0.9f, white);
			b.tint = i == 0 ? ochre : white;
			for (P2 p : at)
				b.box(p.x + (p.x < x ? -0.35f : -1.25f), p.x + (p.x < x ? 1.25f : 0.35f), p.y + (p.y < y ? -0.35f : -1.25f), p.y + (p.y < y ? 1.25f : 0.35f), g.z0, g.z1 - 0.8f);
			for (Facing f : { Front, Left, Back, Right })
			{
				const WallSide s = sideOf(f, x - g.half, x + g.half, y - g.half, y + g.half);
				if (i == 0)
					archWindows(b, s, { { g.half, 7.0f } }, 4.6f, 14.0f, white, dim, 1, 2, f == Front ? 1u : 0u);
				else if (i == 1)
				{
					archWindows(b, s, { { g.half - 2.6f, 32.0f }, { g.half + 2.6f, 32.0f } }, 2.8f, 10.0f, white, dim, 0, 1, f == Front || f == Back ? 1u : 2u, -1.0f, 0.6f);
					archWindows(b, s, { { g.half, 47.0f } }, 4.0f, 9.6f, white, dim, 1, 1, f == Right ? 1u : 0u);
				}
				else
					archWindows(b, s, { { g.half - 2.4f, g.z0 + 4.0f }, { g.half + 2.4f, g.z0 + 4.0f } }, 2.7f, g.z1 - g.z0 - 7.4f, white, soot, 0, 3, i == 3 ? 3u : 0u, -1.0f, 0.6f);
			}
		}
		const Line at = rect(x - 7.2f, x + 7.2f, y - 7.2f, y + 7.2f);
		b.tint = pale;
		auto sized = [&](float half, float z) { return flat(rect(x - half, x + half, y - half, y + half), z); };
		b.loft({ sized(7.4f, 104.6f), sized(6.6f, 107.0f), sized(5.0f, 114.6f), sized(3.1f, 120.4f), sized(0.35f, 126.6f) }, false, true);
		for (Facing f : { Front, Left, Back, Right })
		{
			const WallSide s = sideOf(f, x - 5.4f, x + 5.4f, y - 5.4f, y + 5.4f);
			b.tint = white;
			b.plaque(s.at(5.4f, 105.6f), s.right, kUp, { { -2.4f, 0.0f }, { 2.4f, 0.0f }, { 2.4f, 5.6f }, { 0.0f, 9.0f }, { -2.4f, 5.6f } }, 1.8f);
			b.tint = soot;
			shape(b, s.at(5.4f, 106.6f, 1.85f), s.right, archShape(2.4f, 4.8f, 1.2f));
		}
		b.tint = white;
		for (P2 p : at)
			b.turned({ p.x, p.y, 105.0f }, { p.x, p.y, 111.0f }, { { 0.0f, 0.95f }, { 0.35f, 0.8f }, { 0.4f, 1.1f }, { 1.0f, 0.05f } }, 6);
		finial(b, { x, y, 126.0f }, 3.0f, { 0.30f, 0.27f, 0.20f, 0.4f, 0.4f, Bare });
		teamBand(b, rect(x - 7.2f, x + 7.2f, y - 7.2f, y + 7.2f), 78.0f, 2.0f, 0.8f);
	}

	// The dome on its drum, a lantern on top.
	auto eight = [&](float r, float z) { return flat(around(0.0f, cy, r), z); };
	const Line drum = around(0.0f, cy, 20.6f);
	b.tint = pale;
	b.loft({ eight(20.6f, 58.0f), eight(20.6f, 83.6f) }, false, false);
	for (size_t i = 0; i < 8u; ++i)
	{
		const WallSide s = wallOf(drum, i);
		archWindows(b, s, { { s.width * 0.5f - 3.6f, 71.0f }, { s.width * 0.5f + 3.6f, 71.0f } }, 3.2f, 9.6f, white, dim, 1, 2, i % 2u == 0u ? 1u : 2u, -1.0f, 0.7f);
		b.tint = white;
		for (float a : { 0.9f, s.width * 0.5f, s.width - 0.9f })
			b.plaque(s.at(a, 73.0f), s.right, kUp, 1.5f, 19.0f, 0.9f);
	}
	b.tint = white;
	b.loft({ eight(20.8f, 82.0f), eight(22.6f, 83.6f), eight(22.6f, 87.0f), eight(21.8f, 88.0f), eight(17.0f, 88.4f) }, false, false);
	b.tint = domeStone;
	const P2 curve[7] = { { 18.6f, 88.2f }, { 18.3f, 103.4f }, { 17.2f, 109.4f }, { 15.0f, 115.0f }, { 11.4f, 119.4f }, { 7.6f, 121.8f }, { 4.4f, 122.6f } };
	std::vector<Ring> shell;
	for (P2 p : curve)
		shell.push_back(eight(p.x, p.y));
	b.loft(shell, false, true);
	b.tint = white;
	for (size_t i = 0; i < 8u; ++i)
		for (size_t k = 0; k + 1u < 6u; ++k)
			stick(b, shell[k][i], shell[k + 1u][i], unit({ shell[k][i].x, shell[k][i].y - cy, 6.0f }), 1.0f, 0.55f);
	ledge(b, around(0.0f, cy, 18.4f), 102.6f, 1.2f, 0.5f, white);
	for (size_t i = 0; i < 8u; ++i)
	{
		const WallSide s = wallOf(around(0.0f, cy, 18.55f), i);
		b.tint = white;
		b.plaque(s.at(s.width * 0.5f, 95.6f), s.right, kUp, disc(2.6f, 12), 0.5f);
		b.tint = dim;
		shape(b, s.at(s.width * 0.5f, 95.6f, 0.53f), s.right, disc(1.9f, 12));
		shining(b, { 1.0f, 0.86f, 0.52f }, [&] { shape(b, s.at(s.width * 0.5f, 95.6f, 0.57f), s.right, disc(1.8f, 12)); });
	}
	const float q = 3.3f;
	b.tint = white;
	b.box(-q - 0.9f, q + 0.9f, cy - q - 0.9f, cy + q + 0.9f, 121.4f, 124.0f, 0.2f);
	standing(b, rect(-q, q, cy - q, cy + q), 123.4f, 138.0f, pale);
	ledge(b, rect(-q, q, cy - q, cy + q), 136.8f, 1.4f, 0.7f, white);
	for (Facing f : { Front, Left, Back, Right })
		archWindows(b, sideOf(f, -q, q, cy - q, cy + q), { { q, 125.8f } }, 2.6f, 9.8f, white, soot, 0, 3);
	b.tint = pale;
	auto cap = [&](float half, float z) { return flat(rect(-half, half, cy - half, cy + half), z); };
	b.loft({ cap(q + 0.4f, 138.0f), cap(q * 0.62f, 142.0f), cap(0.3f, 145.4f) }, false, true);
	finial(b, { 0.0f, cy, 145.0f }, 2.6f, { 0.30f, 0.27f, 0.20f, 0.4f, 0.4f, Bare });

	teamBand(b, oval, 50.4f, 2.0f, 1.0f);
	coils(b, { { 51.0f, 24.0f, 53.8f }, { 51.0f, 50.0f, 53.8f }, { 36.4f, 85.0f, 53.8f } });
	sandbags(b, { 26.0f, -91.0f, 0.0f }, { 48.0f, -80.0f, 0.0f }, 2);
	sandbags(b, { -26.0f, -91.0f, 0.0f }, { -48.0f, -80.0f, 0.0f }, 2);
	sandbags(b, { 55.0f, -12.0f, 0.0f }, { 55.0f, 8.0f, 0.0f }, 2);
	sandbags(b, { -55.0f, -12.0f, 0.0f }, { -55.0f, 8.0f, 0.0f }, 2);
	flagOfTheirs(b, { 0.05f, 51.1f, 80.5f });
}

// A turret of a dormer: a front of stone with one arched window, a steep hat of copper. The foot is the middle of the front.
void turret(Builder &b, V3 foot, V3 right, float w, float h, float hat, Tint stone, Tint copper, Tint glass, bool lamp)
{
	const V3 out = cross(right, kUp), back = out * -w, half = right * (w * 0.5f);
	auto square = [&](float grow, float z) {
		const V3 m = foot + back * 0.5f + kUp * z;
		const float k = 0.5f * w + grow;
		return Ring{ m - right * k + out * k, m + right * k + out * k, m + right * k - out * k, m - right * k - out * k };
	};
	b.tint = stone;
	b.block({ { foot - half, foot + half, foot + half + back, foot - half + back }, { foot - half + kUp * h, foot + half + kUp * h, foot + half + back + kUp * h, foot - half + back + kUp * h } }, false, false);
	b.block({ square(0.5f, h - 0.4f), square(0.7f, h + 0.5f) });
	archWindows(b, { foot, right, w }, { { w * 0.5f - w * 0.5f, 1.2f } }, w * 0.52f, h - 2.4f, stone, glass, 1, 2, lamp ? 1u : 0u, -1.0f, 0.5f);
	b.tint = copper;
	b.block({ square(0.9f, h + 0.4f), square(0.2f, h + 0.4f + hat * 0.16f), square(-w * 0.26f, h + hat * 0.75f), square(-w * 0.45f, h + hat) });
	b.block({ square(-w * 0.4f, h + hat - 0.3f), square(-w * 0.32f, h + hat + 0.6f) });
}
// Two storeys and the plinth between two pilasters, the way of the great houses.
struct Grand { Tint stone, pale, frame, glass; };
void grandBay(Builder &b, const WallSide &low, const WallSide &high, float a, float w, float h, const Grand &g, uint32_t lamps)
{
	const float m = a + w * 0.5f, c = h + w * 0.5f;
	const Spots wide = { { m - w * 0.23f, 12.6f }, { m + w * 0.23f, 12.6f } };
	glaze(b, low, wide, { w * 0.29f, 6.0f, 2, 1, g.frame, g.glass, 0.6f }, lamps & 3u);
	nailed(b, low, wide, w * 0.29f, 6.0f, ~lamps & 3u);
	const Spots small = grid({ m - w * 0.33f, m - w * 0.11f, m + w * 0.11f, m + w * 0.33f }, { 19.8f });
	archWindows(b, low, small, 3.4f, 6.0f, g.pale, g.glass, 1, 1, lamps >> 2, 1.0f, 0.6f);
	const Spots tall = grid({ c - w * 0.33f, c - w * 0.11f, c + w * 0.11f, c + w * 0.33f }, { 34.6f });
	archWindows(b, high, tall, 4.4f, 7.8f, g.pale, g.glass, 1, 2, lamps >> 4, 1.9f, 0.8f);
	nailed(b, high, { { tall[(lamps & 1u) != 0u ? 1u : 3u].x, 38.4f } }, 4.4f, 6.6f);
	b.tint = g.pale;
	put(b, low, { { a + 1.0f, 0.0f }, { a + w - 1.0f, 0.0f } });
	b.plaque(low.at(a + 1.0f, 17.4f), low.right, kUp, 2.2f, 22.6f, 0.7f, 0.15f);
	b.use(g.pale);
}

// The great museum: a ring of grey stone round a court, under a mansard of green copper; the middle of its front stands forward with a steep roof, two flights of stairs go up to the doors.
void greatMuseum(Builder &b)
{
	begin(b);
	b.gives(24.0f, 58.0f, 26.0f);
	b.gives(-52.0f, -60.0f, 26.0f);
	b.gives(42.0f, -14.0f, 22.0f);
	const Tint stone = { 0.46f, 0.435f, 0.42f, 0.92f, 0.0f, Concrete, 0.30f, 0.28f, 0.27f }, pale = { 0.555f, 0.53f, 0.51f, 0.9f, 0.0f, Concrete }, copper = { 0.235f, 0.345f, 0.275f, 0.75f, 0.0f, Plaster }, glass = { 0.15f, 0.20f, 0.26f, 0.10f }, frame = { 0.42f, 0.48f, 0.50f, 0.7f, 0.0f, Plaster }, rubble = { 0.30f, 0.285f, 0.24f, 0.93f, 0.0f, Stone, 0.50f, 0.48f, 0.42f }, dark = { 0.10f, 0.13f, 0.11f, 0.85f, 0.0f, Concrete }, oak = { 0.20f, 0.10f, 0.065f, 0.75f, 0.0f, Wood };
	const Grand grand = { stone, pale, frame, glass };
	// Twelve corners each: the lower walls, the upper ones set back, the edge of the flat roof, the rim of the court, its walls.
	const Line low = { { 37.7f, -61.0f }, { 37.7f, 61.0f }, { 17.1f, 82.0f }, { -45.7f, 82.0f }, { -66.0f, 61.0f }, { -66.0f, 28.0f }, { -57.0f, 24.0f }, { -57.0f, -24.0f }, { -66.0f, -28.0f }, { -66.0f, -61.0f }, { -45.7f, -82.0f }, { 17.1f, -82.0f } };
	const Line high = { { 34.4f, -59.4f }, { 34.4f, 59.4f }, { 15.6f, 78.4f }, { -44.2f, 78.4f }, { -62.6f, 59.4f }, { -62.6f, 30.2f }, { -54.4f, 26.4f }, { -54.4f, -26.4f }, { -62.6f, -30.2f }, { -62.6f, -59.4f }, { -44.2f, -78.4f }, { 15.6f, -78.4f } };
	const Line edge = { { 26.6f, -53.0f }, { 26.6f, 53.0f }, { 9.0f, 70.4f }, { -37.6f, 70.4f }, { -55.0f, 53.0f }, { -55.0f, 32.0f }, { -48.4f, 28.4f }, { -48.4f, -28.4f }, { -55.0f, -32.0f }, { -55.0f, -53.0f }, { -37.6f, -70.4f }, { 9.0f, -70.4f } };
	const Line rim = { { 7.8f, -41.0f }, { 7.8f, 41.0f }, { -3.6f, 51.6f }, { -25.0f, 51.6f }, { -36.4f, 41.0f }, { -36.4f, 32.0f }, { -36.4f, 28.0f }, { -36.4f, -28.0f }, { -36.4f, -32.0f }, { -36.4f, -41.0f }, { -25.0f, -51.6f }, { -3.6f, -51.6f } };
	const Line court = { { 1.4f, -36.0f }, { 1.4f, 36.0f }, { -8.6f, 45.4f }, { -20.0f, 45.4f }, { -30.0f, 36.0f }, { -30.0f, 31.0f }, { -30.0f, 28.0f }, { -30.0f, -28.0f }, { -30.0f, -31.0f }, { -30.0f, -36.0f }, { -20.0f, -45.4f }, { -8.6f, -45.4f } };
	const float shelf = 30.0f, e = 46.4f, top = 59.3f;
	b.tint = rubble;
	b.loft({ flat(grown(low, 0.9f), -0.3f), flat(grown(low, 0.9f), 4.8f) }, false, false);
	b.tint = pale;
	b.loft({ flat(grown(low, 0.9f), 4.7f), flat(grown(low, 1.4f), 5.0f), flat(grown(low, 1.4f), 5.9f), flat(low, 6.4f) }, false, false);
	standing(b, low, 5.0f, shelf - 1.0f, stone);
	ledge(b, low, 17.0f, 0.9f, 0.5f, pale);
	b.tint = pale;
	b.loft({ flat(low, shelf - 2.2f), flat(grown(low, 1.6f), shelf - 1.0f), flat(grown(low, 1.6f), shelf), flat(high, shelf) }, false, false);
	standing(b, high, shelf - 0.2f, e, stone);
	b.tint = pale;
	b.loft({ flat(high, e - 2.6f), flat(grown(high, 0.8f), e - 1.8f), flat(grown(high, 0.8f), e - 0.6f), flat(grown(high, 1.6f), e) }, false, false);
	const Ring eave = flat(grown(high, 1.8f), e), crest = flat(edge, top + 0.6f);
	for (size_t i = 0; i < 12u; ++i)
	{
		const size_t j = (i + 1u) % 12u;
		metalRoof(b, { eave[i], eave[j], crest[j], crest[i] }, copper, 4.8f, copper);
		if (i != 6u && i != 7u)
			capped(b, eave[i] + kUp * 0.4f, crest[i] + kUp * 0.4f, copper, 0.9f, 5.0f);
	}
	b.tint = copper;
	b.loft({ flat(grown(edge, 0.7f), top - 0.6f), flat(grown(edge, 0.9f), top + 1.2f), flat(grown(edge, -0.8f), top + 1.2f), flat(grown(edge, -0.9f), top) }, false, false);
	b.tint = { 0.30f, 0.275f, 0.245f, 0.93f, 0.0f, Deck, 0.21f, 0.19f, 0.17f };
	b.loft({ flat(grown(edge, -0.8f), top), flat(rim, top) }, false, false);
	b.tint = copper;
	b.loft({ flat(grown(rim, 1.6f), top), flat(grown(rim, 1.5f), top + 1.2f), flat(rim, top + 1.2f), flat(rim, top + 0.2f) }, false, false);
	const Ring lip = flat(rim, top + 0.8f), sill = flat(court, e + 1.0f);
	for (size_t i = 0; i < 12u; ++i)
	{
		const size_t j = (i + 1u) % 12u;
		metalRoof(b, { sill[j], sill[i], lip[i], lip[j] }, copper, 4.8f, copper);
	}
	b.tint = stone;
	b.loft({ flat(grown(court, 0.6f), e + 0.8f), flat(grown(court, 0.6f), 0.0f) }, false, false);
	b.tint = { 0.29f, 0.28f, 0.26f, 0.93f, 0.0f, Deck };
	++b.shape;
	b.face(flat(grown(court, 0.6f), 0.15f));
	for (size_t i = 0; i < 12u; ++i) // the windows on the court
	{
		const size_t j = (i + 1u) % 12u;
		const P2 p = court[j], q = court[i];
		const V3 d = { q.x - p.x, q.y - p.y, 0.0f };
		const float w = std::sqrt(dot(d, d));
		if (w < 8.0f)
			continue;
		const WallSide s = movedOut({ { p.x, p.y, 0.0f }, d * (1.0f / w), w }, -0.55f);
		std::vector<float> across;
		const int n = std::max(static_cast<int>(w / 8.6f), 1);
		for (int k = 0; k < n; ++k)
			across.push_back(w * (static_cast<float>(k) + 0.5f) / static_cast<float>(n));
		archWindows(b, s, grid(across, { 34.4f }), 4.4f, 8.0f, pale, glass, 1, 1, 0x3a5u, 1.9f, 0.8f);
		b.tint = pale;
		for (float z : { 31.0f, 16.6f })
			b.plaque(s.at(w * 0.5f, z), s.right, kUp, w, 1.6f, 0.9f, 0.2f);
	}

	// The walls outside, bay after bay.
	for (size_t i = 0; i < 12u; ++i)
	{
		const WallSide l = wallOf(low, i), h = wallOf(high, i);
		if (i == 5u || i == 7u)
			continue;
		const float shift = (h.width - l.width) * 0.5f;
		if (i == 0u)
		{
			grandBay(b, l, h, 0.0f, 31.0f, 0.0f + shift, grand, 0x2d6u);
			grandBay(b, l, h, 91.0f, 31.0f, 91.0f + shift, grand, 0x1a9u);
		}
		else if (i == 6u)
			archWindows(b, h, grid({ 5.0f, 11.6f, 18.2f, h.width - 18.2f, h.width - 11.6f, h.width - 5.0f }, { 34.6f }), 4.2f, 7.8f, pale, glass, 1, 2, 0x25u, 1.9f, 0.8f);
		else if (i == 10u)
		{
			grandBay(b, l, h, 0.0f, 20.0f, shift, grand, 0x155u);
			grandBay(b, l, h, l.width - 20.0f, 20.0f, l.width - 20.0f + shift, grand, 0x0a2u);
		}
		else
		{
			const int n = l.width > 50.0f ? 2 : 1;
			const float w = l.width / static_cast<float>(n);
			for (int k = 0; k < n; ++k)
				grandBay(b, l, h, w * static_cast<float>(k), w, w * static_cast<float>(k) + shift, grand, 0x2a5u << (i % 3u));
		}
		const float in = 0.6f;
		if (i == 0u)
		{
			balustrade(b, h.at(in, shelf, 0.9f), h.at(29.4f, shelf, 0.9f), 3.2f, pale, 3.0f);
			balustrade(b, h.at(h.width - 29.4f, shelf, 0.9f), h.at(h.width - in, shelf, 0.9f), 3.2f, pale, 3.0f);
		}
		else if (i != 6u)
			balustrade(b, h.at(in, shelf, 0.9f), h.at(h.width - in, shelf, 0.9f), 3.2f, pale, 3.0f);
	}

	// The middle of the front.
	const Line stand = rect(34.0f, 49.0f, -29.0f, 29.0f);
	b.tint = rubble;
	b.loft({ flat(grown(stand, 0.7f), -0.3f), flat(grown(stand, 0.7f), 4.8f) }, false, false);
	b.tint = pale;
	b.loft({ flat(grown(stand, 0.7f), 4.7f), flat(grown(stand, 1.1f), 5.0f), flat(grown(stand, 1.1f), 5.9f), flat(stand, 6.4f) }, false, false);
	standing(b, stand, 5.0f, e, stone);
	ledge(b, stand, shelf - 1.4f, 1.6f, 1.0f, pale);
	ledge(b, stand, e - 1.8f, 1.8f, 1.0f, pale);
	const WallSide front = { { 49.0f, -29.0f, 0.0f }, kOnFront, 58.0f };
	const V3 r0 = { 36.0f, -25.4f, 76.0f }, r1 = { 36.0f, 25.4f, 76.0f }, f0 = { 51.0f, -31.0f, e }, f1 = { 51.0f, 31.0f, e }, g0 = { 26.0f, -31.0f, e }, g1 = { 26.0f, 31.0f, e };
	metalRoof(b, { f0, f1, r1, r0 }, copper, 4.8f, copper);
	metalRoof(b, { f1, g1, r1 }, copper, 4.8f, copper);
	metalRoof(b, { g0, f0, r0 }, copper, 4.8f, copper);
	metalRoof(b, { g1, g0, r0, r1 }, copper, 4.8f, copper);
	for (const Ring &r : { Ring{ f0, r0 }, Ring{ f1, r1 }, Ring{ g0, r0 }, Ring{ g1, r1 } })
		capped(b, r[0] + kUp * 0.4f, r[1] + kUp * 0.4f, copper, 0.9f, 5.0f);
	capped(b, r0 + kUp * 0.5f - kLeft, r1 + kUp * 0.5f + kLeft, copper, 1.5f, 6.0f);
	for (float y : { -13.0f, 13.0f })
		turret(b, { 49.6f, y, 49.0f }, kOnFront, 5.8f, 8.4f, 8.4f, pale, copper, glass, y > 0.0f);
	const Spots up = grid({ 8.0f, 13.4f, 18.8f, 24.2f, 33.8f, 39.2f, 44.6f, 50.0f }, { 33.6f });
	archWindows(b, front, up, 3.8f, 8.4f, pale, glass, 1, 2, 0x96u, 1.6f, 0.7f);
	nailed(b, front, { { up[1].x, 37.6f }, { up[4].x, 37.6f }, { up[7].x, 37.6f } }, 3.8f, 7.0f);
	archWindows(b, front, { { 9.4f, 9.4f }, { 48.6f, 9.4f } }, 7.0f, 14.6f, pale, glass, 2, 3, 0x3u, -1.0f, 1.2f);
	for (const WallSide &s : { WallSide{ { 49.0f, 29.0f, 0.0f }, kOnLeft, 15.0f }, WallSide{ { 34.0f, -29.0f, 0.0f }, kFore, 15.0f } })
	{
		const float m = s.right.x < 0.0f ? 6.0f : 9.0f;
		archWindows(b, s, { { m, 9.4f } }, 6.0f, 14.6f, pale, glass, 2, 3, 0x1u, -1.0f, 1.0f);
		archWindows(b, s, { { m, 32.6f } }, 6.0f, 10.4f, pale, glass, 2, 2, 0x0u, -1.0f, 1.0f);
	}
	b.tint = pale;
	for (float a : { 1.2f, 17.2f, 40.8f, 56.8f })
		b.plaque(front.at(a, 17.0f), front.right, kUp, 2.4f, 23.0f, 0.8f, 0.15f);
	archDoors(b, front, { { 29.0f, 9.9f } }, 12.0f, 16.4f, oak, pale, -1.0f, 1.8f);
	b.tint = pale;
	b.plaque(front.at(29.0f, 28.2f), front.right, kUp, 20.0f, 1.6f, 2.0f, 0.3f);
	// The terrace before it, stairs down on both sides.
	const float t = 9.8f;
	b.tint = rubble;
	b.plate({ { 48.0f, -16.4f }, { 60.6f, -16.4f }, { 65.6f, -6.4f }, { 65.6f, 6.4f }, { 60.6f, 16.4f }, { 48.0f, 16.4f } }, -0.3f, t);
	b.tint = { 0.41f, 0.385f, 0.325f, 0.93f, 0.0f, Stone, 0.27f, 0.25f, 0.21f };
	++b.shape;
	b.face({ { 49.0f, -16.2f, t + 0.06f }, { 60.4f, -16.2f, t + 0.06f }, { 65.2f, -6.3f, t + 0.06f }, { 65.2f, 6.3f, t + 0.06f }, { 60.4f, 16.2f, t + 0.06f }, { 49.0f, 16.2f, t + 0.06f } });
	const Tint tread = { 0.30f, 0.29f, 0.27f, 0.93f, 0.0f, Concrete };
	for (float k : { 1.0f, -1.0f })
	{
		steps(b, { 54.6f, k * 30.4f, 0.0f }, { 54.6f, k * 16.2f, t }, k > 0.0f ? kAft : kFore, 9.6f, 9, tread, 0.9f, true);
		b.tint = rubble;
		b.block({ { { 59.0f, k * 30.8f, -0.3f }, { 60.4f, k * 30.8f, -0.3f }, { 60.4f, k * 30.8f, 0.8f }, { 59.0f, k * 30.8f, 0.8f } }, { { 59.0f, k * 16.2f, -0.3f }, { 60.4f, k * 16.2f, -0.3f }, { 60.4f, k * 16.2f, t + 0.6f }, { 59.0f, k * 16.2f, t + 0.6f } } });
		balustrade(b, { 59.7f, k * 30.4f, 0.8f }, { 59.7f, k * 16.4f, t + 0.4f }, 3.2f, pale, 1.8f);
		balustrade(b, { 60.0f, k * 16.4f, t }, { 65.0f, k * 6.2f, t }, 3.2f, pale, 1.8f);
	}
	balustrade(b, { 65.0f, -6.2f, t }, { 65.0f, 6.2f, t }, 3.2f, pale, 1.8f);

	// The bay on the right side, turrets on both ends and at the back.
	const Line bay = rect(-24.4f, -4.2f, -85.6f, -76.0f);
	b.tint = rubble;
	b.loft({ flat(grown(bay, 0.6f), -0.3f), flat(grown(bay, 0.6f), 4.8f) }, false, false);
	standing(b, bay, 4.6f, e + 2.0f, stone);
	for (float z : { 4.8f, shelf - 1.4f, e + 0.6f })
		ledge(b, bay, z, 1.4f, 0.7f, pale);
	const WallSide out = { { -24.4f, -85.6f, 0.0f }, kFore, 20.2f };
	archWindows(b, out, { { 10.1f, 9.4f } }, 8.0f, 15.0f, pale, glass, 2, 3, 1u, -1.0f, 1.2f);
	archWindows(b, out, grid({ 4.6f, 10.1f, 15.6f }, { 34.0f }), 4.0f, 9.0f, pale, glass, 1, 2, 0x2u, -1.0f, 0.8f);
	b.tint = pale;
	for (float a : { 1.0f, 19.2f })
		b.plaque(out.at(a, 25.0f), out.right, kUp, 1.8f, 38.0f, 0.6f);
	{
		const Ring under = flat(grown(bay, 1.2f), e + 1.8f);
		const V3 p = { -21.0f, -77.0f, 68.0f }, q = { -7.6f, -77.0f, 68.0f };
		metalRoof(b, { under[0], under[1], q, p }, copper, 4.8f, copper);
		const V3 r = { under[1].x, -66.0f, under[1].z }, s = { under[0].x, -66.0f, under[0].z };
		metalRoof(b, { under[1], r, q }, copper, 4.8f, copper);
		metalRoof(b, { s, under[0], p }, copper, 4.8f, copper);
		metalRoof(b, { r, s, p, q }, copper, 4.8f, copper);
		capped(b, p + kUp * 0.5f - kFore, q + kUp * 0.5f + kFore, copper, 1.3f, 5.0f);
	}
	for (float x : { 4.6f, -33.2f })
	{
		turret(b, { x, 78.8f, 47.4f }, kOnLeft, 5.6f, 8.0f, 8.0f, pale, copper, glass, x > 0.0f);
		turret(b, { x, -78.8f, 47.4f }, kFore, 5.6f, 8.0f, 8.0f, pale, copper, glass, x < 0.0f);
	}
	for (float y : { -15.0f, 0.0f, 15.0f })
		turret(b, { -55.0f, y, 47.4f }, kOnBack, 5.4f, 8.0f, 8.0f, pale, copper, glass, y == 0.0f);
	const WallSide rear = wallOf(low, 6u);
	archDoors(b, rear, { { rear.width * 0.5f, 3.4f } }, 10.0f, 17.0f, oak, pale, -1.0f, 1.6f);
	archWindows(b, rear, { { 7.0f, 9.0f }, { rear.width - 7.0f, 9.0f } }, 5.6f, 13.6f, pale, glass, 1, 3, 0x1u, -1.0f, 1.0f);
	steps(b, { -66.6f, 0.0f, 0.0f }, { -62.0f, 0.0f, 3.3f }, kOnBack, 28.0f, 4, tread, 0.9f, true);
	b.tint = rubble;
	b.box(-62.0f, -56.0f, -14.0f, 14.0f, -0.3f, 3.4f);

	// On the roof.
	b.tint = kDirtyConcrete;
	b.box(-22.0f, -7.0f, -65.4f, -55.0f, top, top + 5.4f, 0.2f);
	b.box(16.0f, 23.0f, 34.0f, 41.0f, top, top + 3.0f, 0.2f);
	b.tint = dark;
	b.box(-22.5f, -6.5f, -65.9f, -54.5f, top + 5.2f, top + 6.0f, 0.2f);
	b.box(15.6f, 23.4f, 33.6f, 41.4f, top + 2.8f, top + 3.6f, 0.2f);
	chimney(b, -20.0f, 63.0f, top, top + 8.0f, 2.6f, 2.6f, { 0.25f, 0.21f, 0.18f, 0.93f, 0.0f, Brick });
	chimney(b, -40.0f, 56.0f, top, top + 8.0f, 2.6f, 2.6f, { 0.25f, 0.21f, 0.18f, 0.93f, 0.0f, Brick });
	chimney(b, -19.0f, -62.0f, top + 5.8f, top + 10.4f, 2.2f, 2.2f, { 0.25f, 0.21f, 0.18f, 0.93f, 0.0f, Brick });
	fans(b, { 16.0f, -34.0f, top }, kFore, 1, 6.0f, 2.4f, kGreyCase);
	for (P2 p : { P2{ 14.0f, 6.0f }, P2{ -46.0f, 8.0f }, P2{ -46.0f, -44.0f } })
		rooflight(b, p.x, p.y, top, 5.0f, 7.0f, 1.6f);

	teamBand(b, high, 44.0f, 2.0f, 1.4f);
	coils(b, { { 24.0f, -51.0f, top + 1.2f }, { 24.0f, -32.0f, top + 1.2f } });
	coils(b, { { 24.0f, 32.0f, top + 1.2f }, { 24.0f, 51.0f, top + 1.2f }, { 8.0f, 67.6f, top + 1.2f } });
	sandbags(b, { 61.6f, -12.0f, t }, { 64.0f, -7.0f, t }, 2);
	sandbags(b, { 64.0f, 7.0f, t }, { 61.6f, 12.0f, t }, 2);
	sandbags(b, { 42.4f, 34.0f, 0.0f }, { 42.4f, 50.0f, 0.0f });
	sandbags(b, { 42.4f, -50.0f, 0.0f }, { 42.4f, -34.0f, 0.0f });
	flagAslant(b, { 10.45f, -53.2f, top }, { 1.0f, 1.0f, 0.0f });
}

// ---- The newer town ----

// A block of flats of the sixties: eight broad slabs of cream concrete, bands of glass between them, one corner cut.
void slabFlats(Builder &b)
{
	begin(b);
	b.gives(34.0f, 24.0f, 22.0f);
	b.gives(-30.0f, 30.0f, 20.0f);
	b.gives(20.0f, -34.0f, 20.0f);
	const Tint cream = { 0.565f, 0.51f, 0.375f, 0.88f, 0.0f, Concrete }, edge = { 0.61f, 0.56f, 0.42f, 0.88f, 0.0f, Concrete }, glass = { 0.235f, 0.265f, 0.325f, 0.08f }, dark = { 0.10f, 0.105f, 0.12f, 0.6f, 0.0f, Plaster }, pier = { 0.43f, 0.315f, 0.225f, 0.88f, 0.0f, Concrete }, roof = { 0.33f, 0.335f, 0.355f, 0.95f, 0.0f, Deck }, soot = { 0.12f, 0.125f, 0.145f, 0.9f };
	auto cut = [](float x0, float x1, float y0, float y1, float c) { return Line{ { x0 + c, y0 }, { x1, y0 }, { x1, y1 }, { x0, y1 }, { x0, y0 + c } }; };
	const Line wall = cut(-35.0f, 40.4f, -34.0f, 34.0f, 7.0f), slab = cut(-41.6f, 41.6f, -40.2f, 40.2f, 9.0f), top = cut(-36.0f, 35.0f, -34.8f, 34.8f, 8.0f);
	standing(b, wall, -0.3f, 101.0f, soot);
	const float first = 9.8f, pitch = 13.0f;
	for (int k = 0; k < 8; ++k) // the slabs, under each the sills of the floor above it
	{
		const float z = first + pitch * static_cast<float>(k);
		b.tint = edge;
		b.loft({ flat(slab, z), flat(slab, z + 1.7f) }, true, false);
		b.tint = cream;
		b.loft({ flat(slab, z + 1.7f), flat(k < 7 ? grown(wall, 0.35f) : top, z + 2.3f) }, false, false);
		if (k < 7)
			b.loft({ flat(grown(wall, 0.35f), z + 2.2f), flat(grown(wall, 0.35f), z + 4.6f), flat(wall, z + 4.6f) }, false, false);
	}
	uint32_t seed = 0x9b1du;
	for (size_t i = 0; i < 5u; ++i)
	{
		const WallSide s = wallOf(wall, i);
		const int n = std::max(static_cast<int>(std::lround(s.width / 4.9f)), 2);
		const float step = (s.width - 1.0f) / static_cast<float>(n);
		std::vector<float> floors, posts;
		for (int k = 0; k < 7; ++k)
			floors.push_back(first + pitch * static_cast<float>(k) + 4.6f);
		const float h = pitch - 4.8f, m = s.width * 0.5f;
		b.tint = glass;
		put(b, s, grid({ m }, floors));
		sheet(b, s.at(m, floors[0] + h * 0.5f, 0.1f), s.right, kUp, s.width, h);
		b.tint = soot; // the shadow under the slab
		sheet(b, s.at(m, floors[0] + h - 0.9f, 0.14f), s.right, kUp, s.width, 1.8f);
		for (int k = 0; k <= n; ++k)
			posts.push_back(0.5f + step * static_cast<float>(k));
		const Spots all = grid(posts, floors);
		b.tint = dark;
		put(b, s, all);
		sheet(b, s.at(all[0].x, all[0].y + h * 0.5f, 0.2f), s.right, kUp, 0.42f, h);
		put(b, s, grid({ m }, floors));
		sheet(b, s.at(m, floors[0] + h * 0.68f, 0.18f), s.right, kUp, s.width, 0.34f);
		std::vector<float> piers;
		for (float a = 1.0f; a < s.width; a += (s.width - 2.0f) * (n > 4 ? 0.3334f : 1.0f))
			piers.push_back(a);
		const Spots solid = grid(piers, floors);
		b.tint = pier;
		put(b, s, solid);
		b.plaque(s.at(solid[0].x, solid[0].y + h * 0.5f), s.right, kUp, 1.8f, h, 0.6f);
		// Curtains drawn here and there, lamps lit behind others.
		Spots drawn[2], lamps;
		for (int f = 0; f < 7; ++f)
			for (int k = 0; k < n; ++k)
			{
				seed = seed * 1103515245u + 12345u;
				const uint32_t dice = seed >> 16 & 15u;
				const P2 p = { 0.5f + step * (static_cast<float>(k) + 0.5f), floors[static_cast<size_t>(f)] };
				if (dice < 6u)
					drawn[dice & 1u].push_back(p);
				else if (dice > 11u)
					lamps.push_back(p);
			}
		for (int k = 0; k < 2; ++k)
			if (!drawn[k].empty())
			{
				b.tint = k == 0 ? Tint{ 0.50f, 0.49f, 0.50f, 0.85f } : Tint{ 0.42f, 0.36f, 0.33f, 0.85f };
				put(b, s, drawn[k]);
				sheet(b, s.at(drawn[k][0].x, drawn[k][0].y + 2.8f, 0.13f), s.right, kUp, step * 0.92f, 5.4f);
			}
		if (!lamps.empty())
		{
			put(b, s, lamps);
			lit(b, s.at(lamps[0].x, lamps[0].y + 2.8f, 0.15f), s.right, kUp, step * 0.9f, 5.4f);
			b.use(dark);
			nailed(b, s, { { lamps[0].x, lamps[0].y + 3.0f }, { lamps.back().x, lamps.back().y + 3.0f } }, 4.0f, 5.0f);
		}
		b.use(dark);
		// The ground floor: shops and doors between tan piers.
		if (s.width > 20.0f)
		{
			const float bay = s.width / 4.0f;
			for (int k = 0; k < 4; ++k)
				shop(b, s, bay * static_cast<float>(k) + 1.4f, bay * static_cast<float>(k + 1) - 1.4f, 0.3f, 8.8f, 4, k == 1 ? 1 : -1, dark, { 1.0f, 0.92f, 0.72f }, glass);
			b.tint = pier;
			repeat(b, s.right * ((s.width - 2.4f) * 0.25f), 5);
			b.plaque(s.at(1.2f, 4.8f), s.right, kUp, 2.4f, 10.0f, 1.0f, 0.15f);
			b.use(pier);
			if (i < 2u)
				board(b, s.at(bay * 1.5f, 8.0f, 0.5f), s.right, kUp, { 12.0f, 2.4f, { 0.11f, 0.145f, 0.20f, 0.6f, 0.0f, Plaster }, dark, { 0.68f, 0.66f, 0.58f, 0.6f }, i == 0u ? "HTXOB" : "TOFH", Lantern, 0.7f });
		}
	}

	// The roof.
	const float z = 103.0f;
	b.tint = cream;
	b.loft({ flat(top, 101.6f), flat(top, 105.8f), flat(grown(top, -2.2f), 105.8f), flat(grown(top, -2.2f), z) }, false, false);
	b.tint = roof;
	++b.shape;
	b.face(flat(grown(top, -2.2f), z));
	b.tint = cream;
	b.box(18.8f, 35.4f, -11.6f, 12.0f, 102.0f, 112.6f);
	b.tint = edge;
	b.box(18.2f, 36.0f, -12.2f, 12.6f, 112.0f, 113.3f, 0.2f);
	const WallSide hut = { { 18.8f, 12.0f, 0.0f }, kOnBack, 23.6f };
	panelDoor(b, hut, 17.6f, z, 4.0f, 7.0f, dark, pier);
	glaze(b, hut, { { 7.0f, 108.0f } }, { 5.0f, 2.6f, 2, 0, dark, glass, 0.2f });
	stovepipes(b, { { 28.0f, 8.4f, 113.0f }, { 28.0f, 5.4f, 113.0f } }, 6.4f, 0.8f);
	aerial(b, { 33.4f, -9.6f, 113.0f }, 21.0f);
	{
		const Aside aside(b); // the skylights and the air plant are parts of their own
		b.on("DUCT02", "DUCT02");
		b.tint = { 0.30f, 0.28f, 0.215f, 0.85f, 0.1f, Sheet };
		b.box(-10.6f, -3.2f, -6.4f, 7.2f, 102.9f, 104.4f, 0.2f);
		fans(b, { -7.0f, -2.6f, 104.2f }, kLeft, 2, 4.4f, 1.8f, kGreyCase);
		const struct { const char *name; float x, y; } hoods[4] = { { "SKYLIGHT03", 5.8f, 16.2f }, { "SKYLIGHT04", -24.4f, 16.2f }, { "SKYLIGHT05", -24.4f, -24.5f }, { "SKYLIGHT06", 5.7f, -24.5f } };
		for (const auto &h : hoods)
		{
			b.on(h.name, h.name);
			const float x0 = h.x, x1 = h.x + 4.5f, y0 = h.y, y1 = h.y + 10.0f, ym = h.y + 5.0f;
			b.tint = pier;
			b.box(x0, x1, y0, y1, z - 0.1f, z + 0.7f, 0.1f);
			b.tint = glass;
			b.block({ { { x0 + 0.2f, y0 + 0.3f, z + 0.6f }, { x0 + 0.2f, y1 - 0.3f, z + 0.6f }, { x0 + 0.2f, ym, z + 2.9f } }, { { x1 - 0.2f, y0 + 0.3f, z + 0.6f }, { x1 - 0.2f, y1 - 0.3f, z + 0.6f }, { x1 - 0.2f, ym, z + 2.9f } } });
			b.tint = pier;
			for (float x : { x0 + 0.2f, (x0 + x1) * 0.5f, x1 - 0.2f })
				for (float y : { y0 + 0.3f, y1 - 0.3f })
					b.rod({ x, y, z + 0.7f }, { x, ym, z + 2.95f }, 0.17f, 4);
			b.rod({ x0, ym, z + 2.95f }, { x1, ym, z + 2.95f }, 0.24f, 4);
			shining(b, { 1.0f, 0.92f, 0.70f }, [&] {
				for (float k : { 1.0f, -1.0f })
				{
					Ring pane = { { x0 + 0.5f, ym + k * 4.2f, z + 1.0f }, { x1 - 0.5f, ym + k * 4.2f, z + 1.0f }, { x1 - 0.5f, ym + k * 0.6f, z + 2.75f }, { x0 + 0.5f, ym + k * 0.6f, z + 2.75f } };
					if (k > 0.0f)
						std::reverse(pane.begin(), pane.end());
					b.face(pane);
				}
			});
		}
	}
	teamBand(b, slab, 11.8f, 2.0f, 0.5f);
	teamBand(b, slab, 101.8f, 2.0f, 0.5f);
	coils(b, { { 34.0f, -33.0f, 105.8f }, { 34.0f, 33.6f, 105.8f }, { -34.8f, 33.6f, 105.8f } });
	coils(b, { { -34.8f, 32.0f, 105.8f }, { -34.8f, -26.0f, 105.8f }, { -28.0f, -33.4f, 105.8f }, { 33.0f, -33.4f, 105.8f } });
	sandbags(b, { 30.0f, 16.0f, z }, { 30.0f, 31.0f, z }, 2);
	sandbags(b, { 30.0f, -31.0f, z }, { 30.0f, -15.0f, z }, 2);
	flagOfTheirs(b, { 29.35f, 7.05f, 113.3f });
}
// The lawn round it, eight short paths running in.
void slabFlatsLawn(Builder &b)
{
	begin(b);
	const Tint kerb = { 0.52f, 0.51f, 0.48f, 0.9f, 0.0f, Concrete }, path = { 0.48f, 0.47f, 0.435f, 0.92f, 0.0f, Deck };
	const float x0 = -48.0f, x1 = 46.1f, y0 = -43.5f, y1 = 43.1f, z = 2.2f;
	b.tint = kerb;
	b.loft({ flat(rect(x0, x1, y0, y1), 0.0f), flat(rect(x0, x1, y0, y1), 2.1f), flat(rect(x0 + 0.3f, x1 - 0.3f, y0 + 0.3f, y1 - 0.3f), 2.4f), flat(rect(x0 + 1.5f, x1 - 1.5f, y0 + 1.7f, y1 - 1.7f), 2.4f), flat(rect(x0 + 1.5f, x1 - 1.5f, y0 + 1.7f, y1 - 1.7f), z) }, false, false);
	turf(b, x0 + 1.4f, x1 - 1.4f, y0 + 1.6f, y1 - 1.6f, z);
	b.tint = path;
	for (float y : { 19.7f, 0.0f })
		b.box(26.0f, x1 - 0.8f, y, y + 5.4f, 2.0f, 2.42f, 0.08f);
	for (float y : { 10.4f, -9.0f })
		b.box(x0 + 0.8f, -29.0f, y, y + 5.4f, 2.0f, 2.42f, 0.08f);
	for (float x : { 8.6f, -16.8f })
	{
		b.box(x, x + 5.6f, 23.8f, y1 - 0.8f, 2.0f, 2.42f, 0.08f);
		b.box(x, x + 5.6f, y0 + 0.8f, -23.8f, 2.0f, 2.42f, 0.08f);
	}
	b.tint = kGrille;
	b.louvre({ 43.0f, -12.0f, 2.26f }, kFore, kLeft, 2.4f, 1.8f, 4, 0.12f);
}

// A narrow house of a rich family: white stone, round-headed windows over a balustrade, a slate roof between two carved gables, stairs with a gilded rail.
void richHouse(Builder &b)
{
	begin(b);
	b.gives(10.0f, 12.0f, 12.0f);
	b.gives(-12.0f, -10.0f, 11.0f);
	const Tint white = { 0.60f, 0.59f, 0.585f, 0.88f, 0.0f, Plaster, 0.40f, 0.39f, 0.38f }, trim = { 0.63f, 0.615f, 0.585f, 0.85f, 0.0f, Concrete }, granite = { 0.235f, 0.24f, 0.225f, 0.85f, 0.0f, Concrete }, glass = { 0.245f, 0.30f, 0.39f, 0.10f }, green = { 0.115f, 0.155f, 0.135f, 0.6f, 0.0f, Plaster }, black = { 0.055f, 0.05f, 0.06f, 0.5f, 0.0f, Plaster }, sand = { 0.485f, 0.45f, 0.38f, 0.88f, 0.0f, Concrete };
	const Cover slates = { { 0.255f, 0.25f, 0.25f, 0.75f, 0.0f, Tiles }, 1.9f, 0.32f };
	const float x = 15.0f, y0 = -17.2f, y1 = 18.8f, e = 44.4f;
	const Line plan = rect(-x, x, y0, y1);
	standing(b, plan, 4.8f, e, white);
	b.tint = granite;
	b.loft({ flat(grown(plan, 0.4f), -0.2f), flat(grown(plan, 0.4f), 5.0f), flat(plan, 5.3f) }, false, false);
	ledge(b, plan, 15.2f, 1.0f, 1.0f, trim);
	ledge(b, plan, 28.6f, 0.45f, 0.3f, trim);
	ledge(b, plan, 41.0f, 0.8f, 0.7f, trim);
	b.tint = trim;
	b.loft({ flat(plan, 42.6f), flat(grown(plan, 1.0f), 43.6f), flat(grown(plan, 1.0f), 44.6f), flat(plan, 44.8f) }, false, false);
	// Slates, a strip of copper along the ridge, gutters.
	const float g = 15.8f, r0 = y0 + 0.6f, r1 = y1 - 0.6f, top = 50.2f;
	slope(b, { { g, r0, e + 0.2f }, { g, r1, e + 0.2f }, { 1.6f, r1, top }, { 1.6f, r0, top } }, slates, green, 0.5f);
	slope(b, { { -g, r1, e + 0.2f }, { -g, r0, e + 0.2f }, { -1.6f, r0, top }, { -1.6f, r1, top } }, slates, green, 0.5f);
	b.tint = green;
	b.box(-1.8f, 1.8f, r0, r1, top - 0.8f, top + 0.6f, 0.25f);
	for (float k : { 1.0f, -1.0f })
	{
		b.box(k > 0.0f ? 15.3f : -16.3f, k > 0.0f ? 16.3f : -15.3f, r0, r1, 43.9f, 44.9f, 0.15f);
		b.rod({ k * 15.4f, y0 + 1.0f, 44.0f }, { k * 15.4f, y0 + 1.0f, 0.4f }, 0.28f, 5);
	}
	// The gables: a square one with a shield, a round one between two posts.
	const V3 left = { 0.0f, y1 - 0.9f, 44.6f }, right = { 0.0f, y0 + 0.9f, 44.6f };
	b.tint = trim;
	b.plaque(left, kOnLeft, kUp, { { -15.2f, 0.0f }, { 15.2f, 0.0f }, { 10.4f, 4.0f }, { 10.4f, 7.6f }, { -10.4f, 7.6f }, { -10.4f, 4.0f } }, 1.3f, 0.2f);
	b.plaque(left, kFore, kUp, { { -15.2f, 0.0f }, { 15.2f, 0.0f }, { 10.4f, 4.0f }, { 10.4f, 7.6f }, { -10.4f, 7.6f }, { -10.4f, 4.0f } }, 0.5f);
	b.plaque(left - kLeft * 1.0f, kOnLeft, kUp, { { -11.0f, 7.4f }, { 11.0f, 7.4f }, { 11.0f, 8.2f }, { -11.0f, 8.2f } }, 2.7f);
	b.tint = white;
	b.plaque(left + kLeft * 1.2f, kOnLeft, kUp, { { -9.4f, 1.2f }, { 9.4f, 1.2f }, { 9.4f, 6.6f }, { -9.4f, 6.6f } }, 0.3f, 0.1f);
	b.tint = trim;
	b.plaque(left + kLeft * 1.3f + kUp * 3.6f, kOnLeft, kUp, disc(3.4f, 12), 0.9f, 0.4f);
	b.tint = sand;
	b.plaque(left + kLeft * 2.1f + kUp * 3.6f, kOnLeft, kUp, disc(1.7f, 10), 0.6f, 0.3f);
	for (float k : { 1.0f, -1.0f }) // scrolls beside the shield
		for (P2 p : { P2{ 5.0f, 2.8f }, P2{ 7.6f, 2.1f } })
			b.plaque(left + kLeft * 1.3f - kFore * (k * p.x) + kUp * p.y, kOnLeft, kUp, disc(p.x < 6.0f ? 1.5f : 1.0f, 8), 0.6f, 0.25f);
	Line round = { { -11.4f, 0.0f }, { 11.4f, 0.0f } };
	for (int i = 0; i <= 10; ++i)
	{
		const float a = 0.3141593f * static_cast<float>(i);
		round.push_back({ 11.4f * std::cos(a), 1.4f + 5.2f * std::sin(a) });
	}
	b.tint = sand;
	b.plaque(right, kFore, kUp, round, 1.3f, 0.2f);
	b.plaque(right, kOnLeft, kUp, round, 0.5f);
	for (float &p : { std::ref(round[0].x), std::ref(round[1].x) })
		p *= 0.82f;
	for (size_t i = 2; i < round.size(); ++i)
		round[i] = { round[i].x * 0.82f, 0.6f + round[i].y * 0.78f };
	b.tint = trim;
	b.plaque(right - kLeft * 1.2f, kFore, kUp, round, 0.4f, 0.15f);
	b.tint = sand;
	b.plaque(right - kLeft * 1.5f + kUp * 3.0f, kFore, kUp, disc(2.0f, 10), 0.7f, 0.3f);
	for (float k : { 1.0f, -1.0f })
	{
		b.box(k * 13.8f - 1.1f, k * 13.8f + 1.1f, y0 - 0.5f, y0 + 1.4f, 44.4f, 49.6f, 0.2f);
		b.box(k * 13.8f - 1.4f, k * 13.8f + 1.4f, y0 - 0.8f, y0 + 1.7f, 49.2f, 50.2f, 0.2f);
	}

	const float left3[3] = { 6.0f, 15.0f, 24.0f }, wide3[3] = { 6.6f, 18.0f, 29.4f };
	for (Facing f : { Front, Left, Back, Right })
	{
		const WallSide s = sideOf(f, -x, x, y0, y1);
		const bool narrow = f == Left || f == Right;
		const float *at = narrow ? left3 : wide3;
		const std::vector<float> across = { at[0], at[1], at[2] };
		const uint32_t lamps = f == Front ? 0x5u : f == Left ? 0x3u : f == Back ? 0x6u : 0x1u;
		archWindows(b, s, grid(across, { 20.0f }), 4.8f, 7.6f, trim, glass, 1, 2, lamps, -1.0f, 0.9f);
		glaze(b, s, grid(across, { 34.6f }), { 4.2f, 6.6f, 1, 2, trim, glass, 0.8f }, lamps >> 1);
		nailed(b, s, grid(across, { 34.6f }), 4.2f, 6.6f, ~(lamps >> 1) & 7u);
		nailed(b, s, { { at[1], 23.0f } }, 4.8f, 6.0f);
		b.tint = trim;
		put(b, s, grid(across, { 0.0f })); // hoods and shields over them
		b.plaque(s.at(at[0], 38.6f), s.right, kUp, { { -3.2f, 0.0f }, { 3.2f, 0.0f }, { 1.4f, 1.3f }, { -1.4f, 1.3f } }, 1.0f, 0.15f);
		b.plaque(s.at(at[0], 29.8f), s.right, kUp, disc(1.0f, 8), 0.6f, 0.2f);
		b.plaque(s.at(at[0], 28.2f), s.right, kUp, { { -0.6f, -1.0f }, { 0.6f, -1.0f }, { 1.0f, 0.9f }, { -1.0f, 0.9f } }, 0.9f);
		b.use(trim);
		repeat(b, s.right * 2.1f, static_cast<int>(s.width / 2.1f)); // brackets under the cornice
		b.plaque(s.at(1.0f, 42.3f), s.right, kUp, 0.9f, 1.3f, 1.0f);
		b.use(trim);
		balustrade(b, s.at(0.6f, 16.2f, 0.45f), s.at(s.width - 0.6f, 16.2f, 0.45f), 2.8f, trim, 1.4f);
		// The ground floor.
		const Pane tall = { 3.6f, 6.4f, 1, 2, trim, { 0.085f, 0.09f, 0.10f, 0.1f }, 0.7f };
		if (f == Left)
		{
			panelDoor(b, s, at[0], 0.2f, 5.0f, 9.4f, black, trim);
			b.tint = trim;
			b.plaque(s.at(at[0], 12.2f), s.right, kUp, disc(1.7f, 10), 0.4f);
			b.tint = black;
			shape(b, s.at(at[0], 12.2f, 0.44f), s.right, disc(1.2f, 10));
			glaze(b, s, { { at[1], 10.2f }, { at[2], 10.2f } }, tall, 0x2u);
		}
		else if (f == Right)
		{
			panelDoor(b, s, at[1], 5.2f, 4.4f, 8.4f, black, trim);
			glaze(b, s, { { at[0], 10.2f }, { at[2], 10.2f } }, tall, 0x1u);
		}
		else
		{
			glaze(b, s, f == Front ? Spots{ { at[0], 10.2f }, { at[2], 10.2f } } : Spots{ { at[1], 10.2f } }, tall, 0x1u);
			if (f == Back)
				panelDoor(b, s, at[2], 0.2f, 4.4f, 9.0f, { 0.12f, 0.16f, 0.17f, 0.6f, 0.0f, Plaster }, trim);
		}
	}
	allQuoins(b, -x, x, y0, y1, 5.6f, 15.0f, trim, 0.7f);
	// The stairs on both sides of the landing.
	const float l = 5.2f, a = y0 - 0.2f, d = 3.2f, m = a - d * 0.5f;
	b.tint = sand;
	b.box(-2.3f, 2.3f, a - d, a, -0.2f, l, 0.1f);
	for (float k : { 1.0f, -1.0f })
		steps(b, { k * 6.2f, m, 0.0f }, { k * 2.2f, m, l }, k > 0.0f ? kLeft : kRight, d - 0.2f, 7, trim, 0.7f, true);
	{
		const Aside aside(b);
		b.on("RAIL", "RAIL");
		const Tint gilt = { 0.45f, 0.32f, 0.12f, 0.4f, 0.4f, Bare };
		const float y = -20.4f;
		b.tint = black;
		const Ring way = { { 6.2f, y, 3.2f }, { 2.2f, y, 7.9f }, { -2.2f, y, 7.9f }, { -6.2f, y, 3.2f } }, foot = { { 6.2f, y, 0.4f }, { 2.2f, y, 5.3f }, { -2.2f, y, 5.3f }, { -6.2f, y, 0.4f } };
		for (size_t i = 0; i < 3u; ++i)
		{
			b.rod(way[i], way[i + 1u], 0.2f, 5);
			b.rod(foot[i], foot[i + 1u], 0.14f, 4);
		}
		for (size_t i = 0; i < 4u; ++i)
			b.rod({ way[i].x, y, foot[i].z - 0.3f }, way[i], 0.24f, 5);
		b.tint = gilt;
		for (V3 p : { V3{ 5.2f, y, 2.9f }, V3{ 3.4f, y, 5.0f }, V3{ 1.1f, y, 6.6f }, V3{ -1.1f, y, 6.6f }, V3{ -3.4f, y, 5.0f }, V3{ -5.2f, y, 2.9f } })
		{
			V3 last = p + kFore * 0.95f;
			for (int i = 1; i <= 8; ++i)
			{
				const float t = 0.7853982f * static_cast<float>(i);
				const V3 next = p + kFore * (0.95f * std::cos(t)) + kUp * (0.95f * std::sin(t));
				bar(b, last, next, 0.1f);
				last = next;
			}
		}
	}
	teamBand(b, plan, 39.6f, 1.7f, 0.9f);
	sandbags(b, { 17.4f, -13.0f, 0.0f }, { 17.4f, 12.0f, 0.0f });
	sandbags(b, { -6.0f, 21.0f, 0.0f }, { 5.0f, 21.0f, 0.0f });
	flagOfTheirs(b, { 3.6f, 8.65f, 43.9f });
}

// A garage of five open decks on stout columns, the ramp and the stairs coming up through the top one.
void carPark(Builder &b)
{
	begin(b);
	b.gives(30.0f, 22.0f, 20.0f);
	b.gives(-34.0f, -12.0f, 20.0f);
	const Tint deck = { 0.30f, 0.30f, 0.305f, 0.93f, 0.0f, Ground, 0.25f, 0.25f, 0.255f }, concrete = { 0.43f, 0.42f, 0.395f, 0.92f, 0.0f, Concrete }, tan = { 0.47f, 0.385f, 0.24f, 0.9f, 0.0f, Concrete }, column = { 0.47f, 0.30f, 0.21f, 0.9f, 0.0f, Concrete }, foot = { 0.16f, 0.175f, 0.185f, 0.85f, 0.0f, Concrete }, yellow = { 0.62f, 0.55f, 0.13f, 0.75f, 0.0f, Plaster }, oil = { 0.10f, 0.10f, 0.10f, 0.6f }, brown = { 0.255f, 0.165f, 0.10f, 0.88f, 0.0f, Concrete }, brick = { 0.44f, 0.25f, 0.165f, 0.9f, 0.0f, Brick, 0.33f, 0.24f, 0.18f }, dark = { 0.09f, 0.095f, 0.105f, 0.6f, 0.0f, Plaster };
	const float x0 = -45.2f, x1 = 45.2f, y0 = -24.0f, y1 = 28.9f, first = 10.4f, pitch = 8.05f;
	const Line plan = rect(x0, x1, y0, y1);
	b.tint = concrete;
	b.box(x0, x1, y0, y1, -0.2f, 0.5f, 0.1f);
	auto level = [&](int k) { return k == 0 ? 0.5f : first + pitch * static_cast<float>(k - 1); };
	for (int k = 1; k <= 5; ++k)
	{
		const float z = level(k);
		b.tint = k == 5 ? concrete : tan;
		b.loft({ flat(plan, z - 1.9f), flat(plan, z - 0.1f), flat(grown(plan, -0.15f), z) }, true, false);
		b.tint = tan;
		if (k < 5)
			b.loft({ flat(grown(plan, 0.12f), z - 1.6f), flat(grown(plan, 0.12f), z - 0.3f) }, false, false);
	}
	for (int k = 0; k <= 5; ++k) // the decks, the bays marked in yellow
	{
		const float z = level(k) + 0.04f, in = k == 5 ? 1.8f : 0.4f;
		b.tint = k == 0 ? concrete : deck;
		stripe(b, x0 + in, x1 - in, y0 + in, y1 - in, z);
		b.tint = yellow;
		for (float x : { 40.0f, 34.2f, 28.4f, 22.0f, 16.0f, 10.0f, 4.0f, -2.0f, -8.0f, -14.0f, -20.0f })
			stripe(b, x - 0.42f, x + 0.42f, 19.6f, 27.0f, z + 0.05f);
		for (float x : { 41.0f, 35.0f, 29.4f, 23.2f, 17.2f, 11.2f, 5.2f, -0.8f, -6.8f, -12.8f, -18.8f, -25.0f, -31.2f })
			stripe(b, x - 0.42f, x + 0.42f, -22.1f, -13.8f, z + 0.05f);
		if (k == 5)
		{
			for (float x : { 15.2f, 9.0f, 2.4f, -4.4f, -10.8f, -17.0f })
				stripe(b, x - 0.42f, x + 0.42f, -7.6f, 10.4f, z + 0.05f);
			stripe(b, -17.0f, 15.2f, 1.0f, 1.9f, z + 0.06f);
		}
	}
	const float t = level(5);
	b.tint = oil; // where the cars drip
	for (P2 p : { P2{ 37.0f, 24.0f }, P2{ 25.0f, 24.4f }, P2{ 13.0f, 23.6f }, P2{ 1.0f, 24.2f }, P2{ -11.0f, 24.0f }, P2{ 38.0f, -18.6f }, P2{ 20.0f, -19.0f }, P2{ 8.2f, -18.4f }, P2{ -10.0f, -18.8f }, P2{ -28.0f, -18.6f }, P2{ 12.0f, 5.6f }, P2{ 5.8f, -3.4f }, P2{ -1.0f, 5.4f }, P2{ -7.6f, -3.0f }, P2{ -14.0f, 5.8f } })
	{
		++b.shape;
		b.face({ { p.x - 1.1f, p.y - 0.5f, t + 0.08f }, { p.x + 0.2f, p.y - 0.9f, t + 0.08f }, { p.x + 1.2f, p.y - 0.1f, t + 0.08f }, { p.x + 0.5f, p.y + 0.8f, t + 0.08f }, { p.x - 0.7f, p.y + 0.6f, t + 0.08f } });
	}
	// Columns, dark at the foot where the cars rub.
	for (int k = 0; k < 5; ++k)
	{
		const float z0 = level(k), z1 = level(k + 1) - 1.8f, h = z1 - z0;
		for (float x : { -39.0f, 0.0f, 39.0f })
			for (float y : { y0 + 4.0f, y1 - 4.0f })
			{
				b.tint = column;
				b.box(x - 2.6f, x + 2.6f, y - 1.7f, y + 1.7f, z0 + h * 0.4f, z1 + 0.1f);
				b.tint = foot;
				b.box(x - 2.75f, x + 2.75f, y - 1.85f, y + 1.85f, z0 - 0.1f, z0 + h * 0.45f, 0.1f);
			}
		// The stairs and the lift, one shaft through all the decks.
		b.tint = brick;
		b.box(31.4f, 42.0f, -3.0f, 12.6f, z0 + h * 0.4f, z1 + 0.1f);
		b.tint = concrete;
		b.box(31.2f, 42.2f, -3.2f, 12.8f, z0 - 0.1f, z0 + h * 0.42f);
		const WallSide lift = { { 31.2f, 12.8f, 0.0f }, kOnBack, 16.0f };
		panelDoor(b, lift, 5.0f, z0 + 0.1f, 3.6f, std::min(h - 0.6f, 5.6f), dark, foot);
		// The ramp to the next deck, turned about on every second one.
		const float ya = k % 2 == 0 ? 13.0f : -13.0f, yb = -ya;
		b.tint = brown;
		b.block({ { { -41.6f, ya, z0 - 0.2f }, { -28.4f, ya, z0 - 0.2f }, { -28.4f, ya, z0 + 0.2f }, { -41.6f, ya, z0 + 0.2f } }, { { -41.6f, yb, level(k + 1) - 1.6f }, { -28.4f, yb, level(k + 1) - 1.6f }, { -28.4f, yb, level(k + 1) - 0.4f }, { -41.6f, yb, level(k + 1) - 0.4f } } });
		b.tint = concrete;
		for (float x : { -42.2f, -28.4f })
			b.block({ { { x, ya, z0 - 0.2f }, { x + 0.6f, ya, z0 - 0.2f }, { x + 0.6f, ya, z0 + 1.8f }, { x, ya, z0 + 1.8f } }, { { x, yb, level(k + 1) - 1.6f }, { x + 0.6f, yb, level(k + 1) - 1.6f }, { x + 0.6f, yb, level(k + 1) - 0.2f }, { x, yb, level(k + 1) - 0.2f } } });
		// Tubes of light under each deck.
		b.stamps.clear();
		for (float x : { -18.0f, 0.0f, 18.0f })
			for (float y : { -20.0f, 25.0f })
				b.stamps.push_back({ b.part, { x + 18.0f, y + 20.0f, 0.0f } });
		b.tint = { 0.55f, 0.56f, 0.55f, 0.6f };
		b.box(-22.0f, -14.0f, -20.4f, -19.6f, z1 - 0.5f, z1 - 0.1f);
		shining(b, { 0.86f, 0.95f, 1.0f }, [&] { b.box(-22.0f, -14.0f, -20.5f, -19.5f, z1 - 0.6f, z1 - 0.2f); });
		b.use(concrete);
	}
	// The wall round the top deck.
	const Line wall = rect(-43.4f, 43.4f, -23.0f, 27.8f);
	b.tint = tan;
	b.loft({ flat(wall, t - 0.1f), flat(wall, t + 2.9f) }, false, false);
	b.tint = { 0.55f, 0.49f, 0.36f, 0.9f, 0.0f, Concrete };
	b.loft({ flat(grown(wall, 0.15f), t + 2.8f), flat(grown(wall, 0.15f), t + 3.4f), flat(grown(wall, -1.4f), t + 3.4f), flat(grown(wall, -1.4f), t) }, false, false);
	b.box(16.8f, 32.0f, -3.0f, -1.6f, t, t + 2.8f, 0.15f);
	// The head of the stairs.
	b.tint = concrete;
	b.box(32.6f, 43.2f, -3.2f, 12.8f, t - 0.1f, t + 2.8f, 0.1f);
	b.tint = brick;
	b.box(32.8f, 43.0f, -3.0f, 12.6f, t + 2.7f, t + 7.4f);
	b.tint = { 0.56f, 0.53f, 0.46f, 0.9f, 0.0f, Concrete };
	b.loft({ flat(rect(32.4f, 43.4f, -3.4f, 13.0f), t + 7.2f), flat(rect(32.4f, 43.4f, -3.4f, 13.0f), t + 8.6f), flat(rect(33.2f, 42.6f, -2.6f, 12.2f), t + 8.6f), flat(rect(33.2f, 42.6f, -2.6f, 12.2f), t + 8.0f) }, true, true);
	panelDoor(b, { { 32.8f, 12.6f, 0.0f }, kOnBack, 15.6f }, 6.0f, t + 0.1f, 4.0f, 6.4f, dark, foot);
	b.tint = foot; // a pipe down its wall
	b.rod({ 32.4f, 2.0f, t }, { 32.4f, 2.0f, t + 7.0f }, 0.35f, 6);
	// The hood over the ramp: open to the left, its back falls to the deck.
	b.tint = brown;
	const float rx0 = -42.0f, rx1 = -28.2f;
	b.block({ { { rx0, 13.0f, t }, { rx0, 13.0f, t + 7.8f }, { rx0, 7.6f, t + 7.8f }, { rx0, -7.0f, t } }, { { rx1, 13.0f, t }, { rx1, 13.0f, t + 7.8f }, { rx1, 7.6f, t + 7.8f }, { rx1, -7.0f, t } } });
	b.tint = brick;
	b.box(rx0 - 0.1f, rx1 + 0.1f, 7.7f, 13.0f, t + 7.7f, t + 8.0f);
	const WallSide mouth = { { rx1, 13.0f, 0.0f }, kOnLeft, rx1 - rx0 };
	b.tint = { 0.56f, 0.55f, 0.52f, 0.85f, 0.0f, Concrete };
	b.plaque(mouth.at(mouth.width * 0.5f, t + 7.2f), mouth.right, kUp, mouth.width + 0.4f, 1.4f, 0.5f);
	for (float a : { 0.6f, mouth.width - 0.6f })
		b.plaque(mouth.at(a, t + 3.4f), mouth.right, kUp, 1.2f, 6.8f, 0.5f);
	b.tint = kBore;
	sheet(b, mouth.at(mouth.width * 0.5f, t + 3.3f, 0.06f), mouth.right, kUp, mouth.width - 2.2f, 6.4f);
	shining(b, { 0.86f, 0.95f, 1.0f }, [&] { sheet(b, mouth.at(mouth.width * 0.5f, t + 5.9f, 0.1f), mouth.right, kUp, 7.0f, 0.5f); });
	// The way in: a board over it, a barrier, the keeper's booth.
	board(b, { x1 - 1.0f, -13.4f, first - 0.7f }, kOnFront, kUp, { 13.0f, 3.0f, { 0.10f, 0.17f, 0.33f, 0.6f, 0.0f, Plaster }, dark, { 0.72f, 0.70f, 0.62f, 0.6f }, "HOXT", Lantern, 1.4f });
	b.tint = concrete;
	b.box(40.6f, 43.4f, -8.4f, -5.6f, 0.4f, 5.6f, 0.15f);
	b.tint = kPane;
	sheet(b, { 43.44f, -7.0f, 3.8f }, kOnFront, kUp, 2.0f, 2.0f);
	b.tint = { 0.52f, 0.13f, 0.09f, 0.6f, 0.0f, Plaster };
	b.rod({ 42.6f, -9.0f, 3.2f }, { 42.6f, -19.0f, 3.2f }, 0.25f, 5);
	for (P2 p : { P2{ -22.0f, 23.4f }, P2{ 25.4f, -18.4f } }) // lamps on the top deck
	{
		b.tint = kScaffold;
		b.rod({ p.x, p.y, t }, { p.x, p.y, t + 6.6f }, 0.22f, 5);
		b.box(p.x - 1.4f, p.x + 1.4f, p.y - 0.5f, p.y + 0.5f, t + 6.4f, t + 6.9f, 0.1f);
		shining(b, { 1.0f, 0.93f, 0.72f }, [&] { b.box(p.x - 1.3f, p.x + 1.3f, p.y - 0.4f, p.y + 0.4f, t + 6.2f, t + 6.42f); });
	}
	teamBand(b, plan, 40.8f, 1.7f, 0.5f);
	for (int k = 1; k < 5; ++k)
	{
		const float z = level(k);
		sandbags(b, { 43.6f, 14.0f, z }, { 43.6f, 25.0f, z }, 2);
		sandbags(b, { k % 2 == 0 ? 8.0f : -30.0f, 27.4f, z }, { k % 2 == 0 ? 32.0f : -8.0f, 27.4f, z }, 2);
	}
	coils(b, { { 42.8f, 27.2f, t + 3.4f }, { -42.8f, 27.2f, t + 3.4f }, { -42.8f, -22.4f, t + 3.4f }, { 42.0f, -22.4f, t + 3.4f } });
	flagOfTheirs(b, { 22.95f, 0.45f, 43.1f });
}

// ---- The castle ----

const Tint kCastle = { 0.50f, 0.46f, 0.395f, 0.93f, 0.0f, Stone, 0.40f, 0.365f, 0.31f }, kCastleTrim = { 0.57f, 0.54f, 0.48f, 0.9f, 0.0f, Concrete }, kCastleDoor = { 0.17f, 0.095f, 0.065f, 0.8f, 0.0f, Wood }, kCastlePane = { 0.12f, 0.135f, 0.12f, 0.15f };
const Cover kCastleTiles = { { 0.325f, 0.20f, 0.15f, 0.8f, 0.0f, Tiles }, 5.0f, 0.7f };

// A walk round a tower on corbels, with battlements.
void battlements(Builder &b, const Line &plan, float z, float out)
{
	const Line rim = grown(plan, out), in = grown(plan, out - 1.3f);
	b.tint = kCastleTrim;
	b.loft({ flat(plan, z - 2.6f), flat(rim, z - 0.6f), flat(rim, z + 1.6f), flat(in, z + 1.6f), flat(in, z), flat(grown(plan, -0.5f), z) }, false, false);
	for (size_t i = 0; i < plan.size(); ++i)
	{
		const WallSide s = wallOf(in, i), w = wallOf(plan, i);
		const int n = std::max(static_cast<int>(s.width / 6.8f), 1), c = std::max(static_cast<int>(w.width / 8.0f), 1);
		const float step = s.width / static_cast<float>(n), pace = w.width / static_cast<float>(c);
		b.tint = kCastleTrim;
		repeat(b, s.right * step, n);
		b.plaque(s.at(step * 0.5f, z + 2.6f), s.right, kUp, step * 0.56f, 2.2f, 1.3f);
		b.use(kCastle);
		repeat(b, w.right * pace, c);
		b.plaque(w.at(pace * 0.5f, z - 3.0f), w.right, kUp, { { -0.7f, -1.4f }, { 0.7f, -1.4f }, { 0.7f, 1.4f }, { -0.7f, 1.4f } }, out * 0.7f);
		b.use(kCastle);
	}
}
// A band of toothed stone below the eaves.
void teeth(Builder &b, const Line &plan, float z)
{
	ledge(b, plan, z + 1.6f, 1.0f, 0.7f, kCastleTrim);
	for (size_t i = 0; i < plan.size(); ++i)
	{
		const WallSide s = wallOf(plan, i);
		const int n = std::max(static_cast<int>(s.width / 8.6f), 1);
		b.tint = kCastleTrim;
		repeat(b, s.right * (s.width / static_cast<float>(n)), n);
		b.plaque(s.at(s.width * 0.5f / static_cast<float>(n), z + 0.6f), s.right, kUp, 3.6f, 2.2f, 0.6f);
		b.use(kCastleTrim);
	}
}
void slits(Builder &b, const WallSide &s, const Spots &at, uint32_t lamps)
{
	put(b, s, at);
	const V3 o = s.at(at[0].x, at[0].y);
	b.tint = kCastleTrim;
	b.plaque(o, s.right, kUp, 2.5f, 3.9f, 0.35f);
	b.tint = kBore;
	sheet(b, o + s.out() * 0.38f, s.right, kUp, 1.3f, 2.7f);
	put(b, s, at, lamps);
	if (!b.stamps.empty())
		lit(b, o + s.out() * 0.4f, s.right, kUp, 1.3f, 2.7f);
	b.use(kCastleTrim);
}
void barredWindows(Builder &b, const WallSide &s, const Spots &at, float w, float h, uint32_t lamps)
{
	glaze(b, s, at, { w, h, 1, 1, kCastleTrim, kCastlePane, 1.4f }, lamps);
	nailed(b, s, at, w, h, ~lamps & 0x55555555u);
}
// A length of curtain wall between two points of the ground; the heights of its top come at even steps along it.
void curtain(Builder &b, V3 from, V3 to, float thick, const std::vector<float> &tops)
{
	const V3 d = to - from, way = unit(d), side = cross(way, kUp) * (thick * 0.5f);
	const float length = std::sqrt(dot(d, d));
	const size_t n = tops.size() - 1u;
	std::vector<Ring> rings, cap;
	for (size_t i = 0; i <= n; ++i)
	{
		const V3 p = from + d * (static_cast<float>(i) / static_cast<float>(n)), z = kUp * tops[i], q = p + z;
		rings.push_back({ p + side - kUp * 0.3f, p - side - kUp * 0.3f, q - side, q + side });
		cap.push_back({ q + side * 1.14f - kUp * 1.0f, q - side * 1.14f - kUp * 1.0f, q - side * 1.14f, q + side * 1.14f });
	}
	b.tint = kCastle;
	b.block(rings);
	b.tint = kCastleTrim;
	b.block(cap);
	const int m = static_cast<int>(length / 7.2f);
	for (int i = 0; i < m; ++i)
	{
		const float t = (static_cast<float>(i) + 0.5f) / static_cast<float>(m), a = t * static_cast<float>(n);
		const size_t k = std::min(static_cast<size_t>(a), n - 1u);
		const float z = tops[k] + (tops[k + 1u] - tops[k]) * (a - static_cast<float>(k));
		const V3 o = unit(side), p = from + d * t + o * (thick * 0.57f - 1.5f) + kUp * (z + 0.9f);
		b.plaque(p, cross(kUp, o), kUp, 3.8f, 2.4f, 1.5f);
	}
}

// A castle: a great keep of six sides under a steep roof, towers round a court, halls with dormers along one side, a gate in the wall.
void castle(Builder &b)
{
	begin(b);
	b.gives(-14.0f, -90.0f, 34.0f);
	b.gives(66.0f, 84.0f, 26.0f);
	b.gives(74.0f, 10.0f, 26.0f);
	const Tint boards = { 0.17f, 0.115f, 0.085f, 0.88f, 0.0f, Wood };
	auto six = [](float x, float y, float r) { return around(x, y, r, 6); };
	auto roof = [&](const Line &foot, const Line &head, float z0, float z1) {
		hippedRoof(b, { flat(foot, z0), flat(head, z1) }, kCastleTiles, true, false, boards);
		b.tint = kCastleTiles.skin;
		b.loft({ flat(grown(head, 0.4f), z1 - 0.3f), flat(grown(head, 0.4f), z1 + 0.9f) }, false, true);
	};
	auto body = [&](const Line &low, const Line &high, float walk, float eave) {
		standing(b, low, -0.3f, walk + 0.2f, kCastle);
		b.tint = kCastleTrim;
		b.loft({ flat(grown(low, 1.3f), -0.3f), flat(grown(low, 1.1f), 2.6f), flat(low, 4.4f) }, false, false);
		standing(b, high, walk - 0.5f, eave + 0.8f, kCastle);
		battlements(b, low, walk, 2.4f);
		teeth(b, high, eave - 3.6f);
	};
	// The keep.
	const float kx = -15.7f, ky = -56.6f;
	const Line keepLow = six(kx, ky, 38.6f), keepHigh = six(kx, ky, 36.8f);
	body(keepLow, keepHigh, 70.0f, 119.0f);
	roof(six(kx, ky, 40.0f), six(kx, ky, 0.9f), 118.6f, 167.4f);
	ledge(b, keepLow, 34.0f, 1.2f, 0.7f, kCastleTrim);
	ledge(b, keepHigh, 95.0f, 1.0f, 0.6f, kCastleTrim);
	for (size_t i = 0; i < 6u; ++i)
	{
		const WallSide l = wallOf(keepLow, i), h = wallOf(keepHigh, i);
		const float m = l.width * 0.5f, n = h.width * 0.5f;
		barredWindows(b, h, { { n - 9.0f, 85.0f }, { n + 9.0f, 85.0f } }, 5.0f, 6.4f, 1u << (i % 2u));
		slits(b, h, { { n - 16.0f, 82.0f }, { n, 82.6f }, { n + 16.0f, 82.0f }, { n - 8.0f, 104.0f }, { n + 8.0f, 104.0f } }, 0xau >> (i % 3u));
		archWindows(b, l, { { m, 45.0f } }, 5.6f, 11.0f, kCastleTrim, kCastlePane, 1, 2, i % 2u == 0u ? 1u : 0u, 3.4f, 0.9f);
		barredWindows(b, l, { { m - 12.0f, 25.0f }, { m + 12.0f, 25.0f } }, 4.6f, 5.8f, 2u >> (i % 2u));
		slits(b, l, { { m - 12.0f, 50.0f }, { m + 12.0f, 50.0f }, { m, 25.0f } }, 0x2u);
		if (i % 2u == 0u)
			archDoors(b, l, { { m, 0.4f } }, 7.4f, 13.0f, kCastleDoor, kCastleTrim, 4.6f, 1.3f);
	}
	// Round it: a tower of six sides at the back, a slim one on the court, a square one.
	struct Six { float x, y, r, walk, eave, tip; };
	for (const Six &t : { Six{ -70.8f, -25.6f, 17.6f, 60.0f, 111.0f, 148.6f }, Six{ 23.0f, -19.4f, 12.6f, 58.0f, 94.0f, 121.0f } })
	{
		const Line low = six(t.x, t.y, t.r), high = six(t.x, t.y, t.r - 1.0f);
		body(low, high, t.walk, t.eave);
		roof(six(t.x, t.y, t.r + 1.4f), six(t.x, t.y, 0.7f), t.eave - 0.4f, t.tip);
		for (size_t i = 0; i < 6u; ++i)
		{
			const WallSide l = wallOf(low, i), h = wallOf(high, i);
			const float m = l.width * 0.5f, n = h.width * 0.5f;
			slits(b, h, { { n - t.r * 0.26f, t.walk + 14.0f }, { n + t.r * 0.26f, t.walk + 14.0f } }, i % 3u == 0u ? 1u : 0u);
			if (t.r > 15.0f)
				barredWindows(b, h, { { n, t.walk + 27.0f } }, 3.8f, 5.6f, i % 2u);
			archWindows(b, l, { { m, 37.0f } }, 3.8f, 9.0f, kCastleTrim, kCastlePane, 1, 1, i % 2u == 0u ? 1u : 0u, 2.6f, 0.8f);
			slits(b, l, { { m, 26.0f } }, 0u);
			if (i % 3u == 1u)
				archDoors(b, l, { { m, 0.3f } }, 4.8f, 10.4f, kCastleDoor, kCastleTrim, 3.4f, 1.0f);
		}
	}
	// The square towers: corners of the walls, and one between the hall and the keep whose roof ends in a short ridge.
	struct Square { float x, y, rx, ry, walk, eave, tip, ridge; bool gallery; };
	for (const Square &t : { Square{ 67.0f, 86.4f, 14.6f, 13.4f, 52.0f, 79.0f, 106.0f, 0.0f, true }, Square{ -70.6f, 86.4f, 14.6f, 13.4f, 52.0f, 79.0f, 106.0f, 0.0f, true }, Square{ 38.6f, -57.4f, 13.6f, 13.6f, 80.0f, 100.0f, 137.0f, 4.0f, true }, Square{ 72.0f, -72.6f, 17.0f, 17.0f, 58.0f, 85.4f, 122.6f, 0.0f, false } })
	{
		const Line low = rect(t.x - t.rx, t.x + t.rx, t.y - t.ry, t.y + t.ry), high = rect(t.x - t.rx + 0.9f, t.x + t.rx - 0.9f, t.y - t.ry + 0.9f, t.y + t.ry - 0.9f);
		if (t.gallery)
			body(low, high, t.walk, t.eave);
		else
		{
			standing(b, low, -0.3f, t.eave + 0.8f, kCastle);
			b.tint = kCastleTrim;
			b.loft({ flat(grown(low, 1.3f), -0.3f), flat(grown(low, 1.1f), 2.6f), flat(low, 4.4f) }, false, false);
			teeth(b, low, t.eave - 3.6f);
			ledge(b, low, 31.0f, 1.2f, 0.7f, kCastleTrim);
			ledge(b, low, 58.0f, 1.2f, 0.7f, kCastleTrim);
		}
		const float o = t.gallery ? 1.2f : 2.0f;
		roof(rect(t.x - t.rx - o, t.x + t.rx + o, t.y - t.ry - o, t.y + t.ry + o), rect(t.x - t.ridge - 0.7f, t.x + t.ridge + 0.7f, t.y - 0.7f, t.y + 0.7f), t.eave - 0.4f, t.tip);
		for (Facing f : { Front, Left, Back, Right })
		{
			const WallSide s = sideOf(f, t.x - t.rx, t.x + t.rx, t.y - t.ry, t.y + t.ry), h = movedOut(s, -0.9f);
			const float m = s.width * 0.5f;
			const uint32_t lamp = f == Front || f == Right ? 1u : 0u;
			barredWindows(b, h, { { m, t.walk + 12.6f } }, 4.6f, 6.0f, lamp);
			slits(b, h, { { m - 8.4f, t.walk + 10.0f }, { m + 8.4f, t.walk + 10.0f } }, lamp << 1);
			archWindows(b, s, { { m, 34.0f } }, 4.6f, 9.0f, kCastleTrim, kCastlePane, 1, 2, lamp ^ 1u, 3.0f, 0.8f);
			slits(b, s, { { m - 8.4f, 37.6f }, { m + 8.4f, 18.0f } }, 0x2u);
			if (f == (t.x < 0.0f ? Back : Front) || f == Left)
				archDoors(b, s, { { m, 0.3f } }, 5.8f, 12.6f, kCastleDoor, kCastleTrim, 4.2f, 1.1f);
		}
	}
	// The halls along the front, a dormer in the roof of each.
	struct Hall { float y0, y1, half, eave, ridge, dormer; };
	for (const Hall &h : { Hall{ -22.0f, 38.0f, 11.0f, 42.0f, 59.0f, 21.0f }, Hall{ -56.0f, -21.0f, 14.6f, 50.0f, 70.0f, -38.0f } })
	{
		const float x = 68.6f, x1 = x + h.half, x0 = x - h.half;
		const Line plan = rect(x0, x1, h.y0, h.y1);
		standing(b, plan, -0.3f, h.eave, kCastle);
		b.tint = kCastleTrim;
		b.loft({ flat(grown(plan, 0.9f), -0.3f), flat(grown(plan, 0.8f), 2.6f), flat(plan, 4.0f) }, false, false);
		peak(b, { x1, h.y1, h.eave - 0.1f }, { x0, h.y1, h.eave - 0.1f }, { x, h.y1, h.ridge - 0.8f }, kCastle);
		teeth(b, plan, h.eave - 4.4f);
		ledge(b, plan, 24.0f, 1.0f, 0.6f, kCastleTrim);
		const Line falls = { { h.half + 1.6f, h.ridge + 0.4f - (h.eave - 1.0f) } };
		gableRoof(b, { x, h.y0, h.ridge + 0.6f }, { x, h.y1 + 1.0f, h.ridge + 0.6f }, falls, falls, kCastleTiles, boards);
		const WallSide s = { { x1, h.y0, 0.0f }, kOnFront, h.y1 - h.y0 }, in = { { x0, h.y1, 0.0f }, kOnBack, h.y1 - h.y0 };
		// The dormer: a gable of stone in the face of the wall.
		const float w = 6.4f, dz = h.eave + 12.4f, at = h.dormer - h.y0;
		b.tint = kCastle;
		b.plaque(s.at(at, h.eave - 1.0f, -8.0f), s.right, kUp, { { -w, 0.0f }, { w, 0.0f }, { w, 3.6f }, { 0.0f, 13.0f }, { -w, 3.6f } }, 8.4f);
		archWindows(b, movedOut(s, 0.4f), { { at, h.eave + 0.6f } }, 3.6f, 6.6f, kCastleTrim, kCastlePane, 1, 1, 1u, 2.4f, 0.7f);
		for (float k : { 1.0f, -1.0f })
		{
			const V3 eaveFront = { x1 + 1.3f, h.dormer + k * (w + 1.0f), h.eave + 1.7f }, eaveBack = { x1 - 5.0f, h.dormer + k * (w + 1.0f), h.eave + 1.7f }, ridgeFront = { x1 + 1.3f, h.dormer, dz + 0.4f }, ridgeBack = { x1 - 10.0f, h.dormer, dz + 0.4f };
			slope(b, k > 0.0f ? Ring{ eaveFront, eaveBack, ridgeBack, ridgeFront } : Ring{ eaveBack, eaveFront, ridgeFront, ridgeBack }, kCastleTiles, boards, 0.7f);
		}
		capped(b, { x1 - 10.0f, h.dormer, dz + 0.8f }, { x1 + 1.3f, h.dormer, dz + 0.8f }, kCastleTiles.skin, 1.1f);
		std::vector<float> across;
		for (float a = 7.0f; a < s.width - 5.0f; a += 11.6f)
			across.push_back(a);
		slits(b, s, grid(across, { 32.0f }), 0x5u);
		barredWindows(b, s, grid(across, { 16.4f }), 4.2f, 5.6f, 0x12u);
		slits(b, in, grid(across, { 32.0f }), 0x2u);
		archWindows(b, in, grid(across, { 10.0f }), 4.4f, 9.0f, kCastleTrim, kCastlePane, 1, 2, 0x5u, 3.0f, 0.8f);
		archDoors(b, s, { { h.half < 12.0f ? 48.0f : 26.0f, 0.3f } }, 5.4f, 11.6f, kCastleDoor, kCastleTrim, 4.0f, 1.1f);
	}
	// The curtain walls, the gate in the longest.
	curtain(b, { 53.0f, 87.4f, 0.0f }, { -57.0f, 87.4f, 0.0f }, 7.0f, { 37.0f, 33.4f, 34.6f, 38.6f, 41.0f, 41.4f, 41.4f, 41.0f, 41.4f });
	curtain(b, { 66.0f, 37.0f, 0.0f }, { 66.0f, 74.0f, 0.0f }, 8.0f, { 38.0f, 35.0f, 33.6f, 36.0f });
	curtain(b, { -72.4f, 74.0f, 0.0f }, { -72.4f, -10.0f, 0.0f }, 7.0f, { 41.0f, 38.0f, 34.0f, 33.4f, 37.0f, 42.0f, 45.0f });
	const Line gate = rect(-13.0f, 14.4f, 81.0f, 96.0f);
	standing(b, gate, -0.3f, 19.0f, kCastle);
	battlements(b, gate, 20.0f, 1.2f);
	const WallSide front = { { 14.4f, 96.0f, 0.0f }, kOnLeft, 27.4f }, within = { { -13.0f, 81.0f, 0.0f }, kFore, 27.4f };
	for (const WallSide &s : { front, within })
	{
		const float a = s.right.x < 0.0f ? 13.0f : 14.4f;
		b.tint = kCastleTrim;
		b.plaque(s.at(a, 0.2f), s.right, kUp, archShape(11.0f, 13.6f, 5.5f, 10, 1.8f), 1.1f, 0.2f);
		b.tint = kBore;
		shape(b, s.at(a, 0.3f, 1.14f), s.right, archShape(11.0f, 13.4f, 5.5f, 10));
		b.tint = { 0.16f, 0.17f, 0.19f, 0.6f, 0.2f, Smooth }; // the portcullis
		for (int i = -3; i <= 3; ++i)
		{
			const float x = 1.6f * static_cast<float>(i);
			b.plaque(s.at(a + x, 0.4f + 6.2f - 0.16f * x * x * 0.5f, 1.1f), s.right, kUp, 0.4f, 12.6f - 0.16f * x * x, 0.35f);
		}
		for (float z : { 3.0f, 6.0f, 9.0f })
			b.plaque(s.at(a, z, 1.1f), s.right, kUp, 10.8f, 0.4f, 0.25f);
		panelDoor(b, s, a - 10.0f > 2.0f ? a - 9.8f : a + 9.8f, 0.2f, 3.0f, 7.4f, kCastleDoor, kCastleTrim);
	}
	for (float x : { 6.8f, -4.0f }) // lanterns beside the gate
	{
		b.tint = kScaffold;
		b.box(x - 0.6f, x + 0.6f, 97.0f, 98.4f, 14.0f, 16.0f, 0.1f);
		shining(b, { 1.0f, 0.72f, 0.36f }, [&] { b.box(x - 0.5f, x + 0.5f, 97.1f, 98.5f, 14.3f, 15.7f); });
	}
	for (const WallSide &s : { WallSide{ { 53.0f, 90.9f, 0.0f }, kOnLeft, 110.0f }, WallSide{ { -75.9f, 74.0f, 0.0f }, kOnBack, 84.0f } })
	{
		const bool gated = s.width > 100.0f;
		barredWindows(b, s, gated ? Spots{ { 16.0f, 17.0f }, { 82.0f, 17.0f } } : Spots{ { 22.0f, 17.0f }, { 56.0f, 17.0f } }, 4.6f, 5.6f, 0x2u);
		slits(b, s, gated ? Spots{ { 7.0f, 14.6f }, { 26.0f, 14.6f }, { 72.0f, 14.6f }, { 94.0f, 14.6f }, { 36.0f, 29.0f }, { 100.0f, 30.0f } } : Spots{ { 10.0f, 14.6f }, { 34.0f, 14.6f }, { 46.0f, 14.6f }, { 68.0f, 27.0f } }, 0x9u);
	}
	slits(b, { { 70.0f, 38.0f, 0.0f }, kOnFront, 36.0f }, { { 9.0f, 15.0f }, { 20.0f, 22.0f } }, 0x1u);
	// The house in the court.
	const Line house = rect(-69.0f, -34.0f, 19.0f, 58.0f);
	standing(b, house, -0.3f, 30.6f, kCastle);
	teeth(b, house, 26.0f);
	roof(rect(-71.4f, -31.6f, 16.6f, 60.4f), rect(-52.3f, -50.7f, 37.7f, 39.3f), 29.6f, 48.4f);
	const WallSide yard = { { -34.0f, 19.0f, 0.0f }, kOnFront, 39.0f }, end = { { -34.0f, 58.0f, 0.0f }, kOnLeft, 35.0f }, far = { { -69.0f, 19.0f, 0.0f }, kFore, 35.0f };
	archDoors(b, yard, { { 19.5f, 0.3f } }, 6.4f, 12.6f, kCastleDoor, kCastleTrim, 4.4f, 1.1f);
	barredWindows(b, yard, { { 8.0f, 12.0f }, { 31.0f, 12.0f } }, 4.6f, 6.0f, 0x3u);
	for (const WallSide &s : { end, far })
	{
		barredWindows(b, s, { { 9.0f, 13.0f }, { 26.0f, 13.0f } }, 4.6f, 6.0f, 0x1u);
		slits(b, s, { { 17.5f, 20.0f } }, 0x1u);
	}
	teamBand(b, keepLow, 62.0f, 2.2f, 1.0f);
	teamBand(b, rect(52.4f, 81.6f, 73.0f, 99.8f), 45.0f, 2.2f, 0.9f);
	sandbags(b, { -14.0f, 99.0f, 0.0f }, { -4.0f, 99.0f, 0.0f }, 2);
	sandbags(b, { 9.0f, 99.0f, 0.0f }, { 18.0f, 99.0f, 0.0f }, 2);
	flagOfTheirs(b, { -70.95f, 86.5f, 106.0f });
}
}

const std::vector<Design> &designsTownsEurope()
{
	static const std::vector<Design> s_designs = {
		bright(1.36f, { "cbchalet", {}, {}, {}, chalet, false, true }),
		bright(1.34f, { "cbchalet2", {}, {}, {}, chaletWithTerrace, false, true }),
		bright(1.60f, { "cbchalet3", {}, {}, {}, chaletInn, false, true }),
		bright(1.75f, { "cbgctage01", {}, {}, {}, cottage, false, true }),
		bright(1.30f, { "cbgctage01bib", {}, {}, {}, cottageGarden, false, true, 1024u }),
		bright(1.69f, { "cbtownhs01", {}, {}, {}, townHouses, false, true }),
		bright(1.27f, { "cbtownhs01bib", {}, {}, {}, townGarden, false, true, 1024u }),
		bright(1.85f, { "cbtownhs02", {}, {}, {}, timberTower, false, true }),
		bright(1.30f, { "cbtownhs02bib", {}, {}, {}, hotelGarden, false, true, 1024u }),
		bright(1.55f, { "cbgpub02", {}, {}, {}, pub, false, true }),
		bright(1.14f, { "cbgpub02bib", {}, {}, {}, pubGarden, false, true, 1024u }),
		bright(1.34f, { "cbgshop", {}, {}, {}, boardedInn, false, true }),
		bright(1.29f, { "cbgwmill1", {}, {}, {}, windmill, false, true }),
		bright(1.51f, { "cbgerbl01", {}, {}, {}, cornerInn, false, true }),
		bright(1.43f, { "cbgerbl02", {}, {}, {}, cornerFlats, false, true }),
		bright(1.40f, { "cbgerbl03", {}, {}, {}, cornerOverTerrace, false, true }),
		bright(1.68f, { "cbgerbl04", {}, {}, {}, quarter, false, true }),
		bright(1.40f, { "cbgerbl05", {}, {}, {}, brickCorner, false, true }),
		bright(1.40f, { "cbgerbl06", {}, {}, {}, ochreCorner, false, true }),
		bright(1.55f, { "cbgreek1", {}, {}, {}, stoneFarm, false, true }),
		bright(1.43f, { "cbgreek2", {}, {}, {}, villa, false, true }),
		bright(1.71f, { "cbgreek3", {}, {}, {}, whiteHouse, false, true }),
		bright(1.43f, { "cbgreshop", {}, {}, {}, tavern, false, true }),
		bright(1.57f, { "cbchurch01", {}, {}, {}, townHall, false, true }),
		bright(1.25f, { "cbcthdrl", {}, {}, {}, oldMuseum, false, true, 4096u }),
		bright(1.50f, { "cbgermus", {}, {}, {}, greatMuseum, false, true, 4096u }),
		bright(1.51f, { "cbeurocnd", {}, {}, {}, slabFlats, false, true }),
		bright(1.80f, { "cbeurocnd_tr", {}, { "cbeurocnd_trd" }, {}, slabFlatsLawn, false, true, 1024u }),
		bright(1.61f, { "cbeurocnd2", {}, {}, {}, richHouse, false, true }),
		bright(1.34f, { "cbeuropkg", {}, {}, {}, carPark, false, true }),
		bright(1.53f, { "cmcastle", {}, {}, {}, castle, false, true, 4096u }),
	};
	return s_designs;
}

}
}
}
