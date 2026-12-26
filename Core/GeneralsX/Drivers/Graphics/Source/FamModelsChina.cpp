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

// FILE: FamModelsChina.cpp /////////////////////////////////////////////////////////
// Fire & Manoeuvre: China's fighting vehicles; see FamModel.h. Heavy, blunt and simple: thick
// plates of drab olive with worn pale edges and large bolts, cast turrets, round caps with four
// notches, black slots in rows, tan mudguards and boxes, red stars, the team's colour in bands
// round the guns and on the boxes. Drawn in the game's units round the joints of the models they
// stand in for.
/////////////////////////////////////////////////////////////////////////////////

// GeneralsX @feature Jarrod Strachan 23/12/2026 New models: China's vehicles.
#include "FamModelKitChina.h"
#include "FamModelKitVehicles.h"

namespace GeneralsX
{
namespace Graphics
{
namespace FamModel
{
namespace
{
// ---- shared -------------------------------------------------------------------------------------

const Tint kOlive = { 0.42f, 0.449f, 0.313f, 0.52f, 0.0f, Painted }, kCast = { 0.42f, 0.449f, 0.313f, 0.5f, 0.0f, Smooth, 0.385f, 0.407f, 0.268f, 0.9f },
	kOlivePale = { 0.585f, 0.61f, 0.45f, 0.45f, 0.0f, Smooth }, kOliveDeep = { 0.25f, 0.27f, 0.185f, 0.6f, 0.0f, Smooth }, kMudguard = { 0.50f, 0.44f, 0.335f, 0.58f, 0.0f, Smooth },
	kTanPlate = { 0.65f, 0.58f, 0.40f, 0.5f, 0.0f, Painted }, kTanBox = { 0.60f, 0.50f, 0.32f, 0.55f, 0.0f, Smooth }, kStarRed = { 0.60f, 0.045f, 0.04f, 0.42f, 0.0f, Smooth },
	kGunGrey = { 0.55f, 0.545f, 0.51f, 0.36f, 0.45f }, kBurntTip = { 0.40f, 0.25f, 0.14f, 0.45f, 0.5f }, kDrumSteel = { 0.375f, 0.355f, 0.315f, 0.5f, 0.35f }, kWheelRing = { 0.74f, 0.71f, 0.64f, 0.45f, 0.1f },
	kWheelRim = { 0.27f, 0.215f, 0.165f, 0.85f }, kHubTan = { 0.52f, 0.43f, 0.32f, 0.5f, 0.2f }, kSlit = { 0.03f, 0.036f, 0.04f, 0.08f }, kGear = { 0.085f, 0.078f, 0.068f, 0.85f };

// What is drawn while it lives appears at each of these places, besides (0, 0, 0) being moved there.
struct Many
{
	Builder &b;
	std::vector<Stamp> was;
	Many(Builder &of, const Ring &places) : b(of), was(of.stamps)
	{
		b.stamps.clear();
		for (V3 p : places)
			for (const Stamp &s : was)
			{
				const V3 m = b.turnedTo(p);
				b.stamps.push_back({ s.part, s.move + V3{ m.x, s.flip ? -m.y : m.y, m.z }, s.flip });
			}
	}
	~Many() { b.stamps = was; }
	Many(const Many &) = delete;
	Many &operator=(const Many &) = delete;
};
// n places along a way, evenly, round its middle.
Ring row(V3 middle, V3 step, int n)
{
	Ring r;
	for (int i = 0; i < n; ++i)
		r.push_back(middle + step * (static_cast<float>(i) - 0.5f * static_cast<float>(n - 1)));
	return r;
}

// Heads of large bolts.
void bolts(Builder &b, const Ring &at, V3 out, float r = 0.32f)
{
	const Many many(b, at);
	const Tint was = b.tint;
	b.tint = kOlivePale;
	b.turned(out * -0.04f, out * (r * 0.75f), { { 0.0f, r }, { 1.0f, r * 0.66f }, { 1.0f, 0.0f } }, 5, false);
	b.tint = was;
}
// The mouth of an opening, seen from outside only: one face, d proud of what it lies on.
void mouth(Builder &b, V3 at, V3 right, V3 up, float w, float h, float d)
{
	const V3 r = unit(right), out = unit(cross(right, up)), u = cross(out, r), m = at + out * d;
	++b.shape;
	b.face({ m - r * (w * 0.5f) - u * (h * 0.5f), m + r * (w * 0.5f) - u * (h * 0.5f), m + r * (w * 0.5f) + u * (h * 0.5f), m - r * (w * 0.5f) + u * (h * 0.5f) });
}
// Black slots side by side, each with a raised lip.
void slots(Builder &b, V3 at, V3 right, V3 up, int n, float step, float w, float h)
{
	const Many many(b, row({ 0.0f, 0.0f, 0.0f }, unit(right) * step, n));
	const Tint was = b.tint;
	b.tint = kBore;
	mouth(b, at, right, up, w, h, 0.08f);
	b.tint = kOlivePale;
	b.plaque(at + unit(right) * (w * 0.5f + 0.12f), right, up, 0.24f, h, 0.24f);
	b.tint = was;
}
// A slit to look through, in a thick frame.
void slit(Builder &b, V3 at, V3 right, V3 up, float w, float h, float frame = 0.4f)
{
	b.plaque(at, right, up, w + frame * 2.0f, h + frame * 2.0f, 0.26f, 0.09f);
	const Tint was = b.tint;
	b.tint = kSlit;
	mouth(b, at, right, up, w, h, 0.3f);
	b.tint = was;
}
// The round cap every one of them has: domed, with four black notches in its rim. Upright on the
// plane where the drawing stands; see aim().
void cap(Builder &b, V3 at, float r, float h)
{
	const Tint was = b.tint;
	const int sides = r > 1.3f ? 16 : 10;
	b.turned(at, at + kUp * h, { { 0.0f, r }, { 0.7f, r }, { 1.0f, r * 0.9f }, { 1.0f, r * 0.8f } }, sides, false);
	b.tint = kOlivePale;
	b.turned(at + kUp * (h * 0.8f), at + kUp * (h + r * 0.2f), { { 0.0f, r * 0.82f }, { 0.55f, r * 0.62f }, { 1.0f, r * 0.24f }, { 1.0f, 0.0f } }, sides, false);
	b.tint = kBore;
	const float w = r * 0.19f, z0 = at.z + h * 0.6f, z1 = at.z + h + r * 0.1f;
	{
		const Many many(b, { { -r * 0.8f, 0.0f, 0.0f }, { r * 0.8f, 0.0f, 0.0f } });
		b.box(at.x - r * 0.23f, at.x + r * 0.23f, at.y - w, at.y + w, z0, z1);
	}
	{
		const Many many(b, { { 0.0f, -r * 0.8f, 0.0f }, { 0.0f, r * 0.8f, 0.0f } });
		b.box(at.x - w, at.x + w, at.y - r * 0.23f, at.y + r * 0.23f, z0, z1);
	}
	b.tint = was;
}
void redStar(Builder &b, V3 at, V3 right, V3 up, float r)
{
	const Tint was = b.tint;
	b.tint = kStarRed;
	b.starOn(at, right, up, r, 0.12f);
	b.tint = was;
}
// A bar bent along a way.
void tube(Builder &b, const Ring &way, float r, int sides = 6)
{
	std::vector<Ring> rings;
	V3 side = {};
	for (size_t i = 0; i < way.size(); ++i)
	{
		const V3 from = unit(i > 0 ? way[i] - way[i - 1] : way[1] - way[0]), to = unit(i + 1 < way.size() ? way[i + 1] - way[i] : way[i] - way[i - 1]), t = unit(from + to);
		side = i == 0 ? unit(cross(std::fabs(t.z) > 0.9f ? kFore : kUp, t)) : unit(side - t * dot(side, t));
		const V3 up = cross(t, side), turn = to - from, bend = dot(turn, turn) > 1e-4f ? unit(turn) : V3{};
		const float longer = 1.0f / std::max(dot(t, from), 0.5f) - 1.0f;
		Ring ring;
		for (int k = 0; k < sides; ++k)
		{
			const float a = 6.2831853f * (static_cast<float>(k) + 0.5f) / static_cast<float>(sides);
			const V3 o = (side * std::cos(a) + up * std::sin(a)) * r;
			ring.push_back(way[i] + o + bend * (dot(o, bend) * longer));
		}
		rings.push_back(ring);
	}
	b.skin(rings, true, true, 0.9f);
}
// Holes round a sleeve that lies along x: n round it, at each of these places along it.
void holes(Builder &b, V3 middle, const std::vector<float> &along, float r, int n, float w, float h)
{
	Ring places;
	for (float x : along)
		places.push_back({ x, 0.0f, 0.0f });
	const Many many(b, places);
	b.tint = kBore;
	for (int i = 0; i < n; ++i)
	{
		const float a = 6.2831853f * (static_cast<float>(i) + 0.5f) / static_cast<float>(n);
		const V3 out = { 0.0f, std::cos(a), std::sin(a) };
		mouth(b, middle + out * r, kFore, cross(out, kFore), w, h, 0.05f);
	}
}
// Road wheels on both sides at places (x, z), their outer faces at y: brown rubber, a pale ring, a hub.
void wheels(Builder &b, const Line &at, float y, float r, float width, int sides = 12, bool simple = false)
{
	b.use(kWheelRim, true);
	Ring places;
	for (P2 p : at)
		places.push_back({ p.x, 0.0f, p.y });
	const Many many(b, places);
	const V3 in = { 0.0f, y - width, 0.0f }, out = { 0.0f, y, 0.0f };
	b.turned(in, out, simple ? Line{ { 0.1f, r }, { 1.0f, r }, { 1.0f, r * 0.74f } } : Line{ { 0.0f, r }, { 0.93f, r }, { 1.0f, r * 0.93f }, { 1.0f, r * 0.74f } }, sides, false);
	b.tint = kWheelRing;
	b.turned(in, out, simple ? Line{ { 1.03f, r * 0.77f }, { 1.03f, r * 0.50f }, { 0.90f, r * 0.45f } } : Line{ { 0.99f, r * 0.77f }, { 1.05f, r * 0.72f }, { 1.05f, r * 0.50f }, { 0.90f, r * 0.45f } }, sides, false);
	b.tint = kGrille;
	b.turned(in, out, { { 0.90f, r * 0.46f }, { 0.90f, r * 0.2f } }, sides, false);
	b.tint = kHubTan;
	b.turned(in, out, { { 0.90f, r * 0.28f }, { 1.10f, r * 0.22f }, { 1.10f, 0.0f } }, sides / 2, false);
}
// The way of a track: round a wheel in front and one behind (r: with the track), down to the ground
// between two others (ground: how high those stand); or so much inside it.
Line loop(P2 front, P2 rear, float r, float groundFront, float groundRear, float ground, float in = 0.0f)
{
	Line way;
	const float rise = std::atan2(front.y - ground, front.x - groundFront) * 57.29578f + 270.0f, fall = std::atan2(ground - rear.y, groundRear - rear.x) * 57.29578f + 270.0f;
	const int steps = in > 0.0f ? 2 : 6;
	Builder::arc(way, groundFront, ground, ground - in, 270.0f, rise, steps / 2);
	Builder::arc(way, front.x, front.y, r - in, rise, 450.0f, steps);
	for (int i = 1; i < 6 && in <= 0.0f; ++i)
	{
		const float t = static_cast<float>(i) / 6.0f;
		way.push_back({ front.x + (rear.x - front.x) * t, front.y + (rear.y - front.y) * t + r - ((i & 1) ? 0.14f : 0.02f) });
	}
	Builder::arc(way, rear.x, rear.y, r - in, 90.0f, fall, steps);
	Builder::arc(way, groundRear, ground, ground - in, fall, 270.0f, steps / 2);
	return way;
}
// Such a track on both sides, and the dark behind its wheels: from the hull to where those begin.
// (What is drawn after it belongs to the hull again.)
void runningGear(Builder &b, P2 front, P2 rear, float r, float groundFront, float groundRear, float ground, float inner, float outer, float thick)
{
	b.use(kGear, true);
	b.slab(loop(front, rear, r, groundFront, groundRear, ground, thick + 0.12f), inner - 0.4f, outer - 1.45f);
	b.tracks(loop(front, rear, r, groundFront, groundRear, ground), inner, outer, thick);
	b.on("HULL");
}
// A section across x: corners (y, z), the left half of it from the top down; the right is its like.
Ring across(float x, const Line &left)
{
	Ring r;
	for (P2 p : left)
		r.push_back({ x, p.x, p.y });
	for (size_t i = left.size(); i-- > 0;)
		if (left[i].x > 1e-4f)
			r.push_back({ x, -left[i].x, left[i].y });
	return r;
}
// A wreck lies lower and askew, and what turned on it has slid off its ring: degrees, and which way.
struct Fall { float drop, roll, pitch; V3 ring; float lean, turned; V3 slid; };
void wreck(Builder &b, const Fall &how)
{
	b.fit = [&b, how](V3 p) {
		const float d = 0.0174533f;
		auto turn = [d](V3 q, float roll, float pitch, float yaw) {
			const float cr = std::cos(roll * d), sr = std::sin(roll * d), cp = std::cos(pitch * d), sp = std::sin(pitch * d), cy = std::cos(yaw * d), sy = std::sin(yaw * d);
			q = { q.x, q.y * cr - q.z * sr, q.y * sr + q.z * cr };
			q = { q.x * cp - q.z * sp, q.y, q.x * sp + q.z * cp };
			return V3{ q.x * cy - q.y * sy, q.x * sy + q.y * cy, q.z };
		};
		const std::string_view name = b.parts[static_cast<size_t>(b.part)].name;
		if (!name.starts_with("HULL") && !name.starts_with("TREADS") && !name.starts_with("WHEEL"))
			p = turn(p - how.ring, how.lean, how.lean * -0.6f, how.turned) + how.ring + how.slid;
		return turn(p, how.roll, how.pitch, 0.0f) - kUp * how.drop;
	};
}
// Where a turret stood: a black hole in a steel ring, seen once it is gone.
void turretRing(Builder &b, V3 at, float r)
{
	b.use(kGunmetal);
	b.turned(at, at + kUp * 0.35f, { { 0.0f, r }, { 1.0f, r }, { 1.0f, r * 0.86f } }, 22, false);
	b.use(kBore);
	b.turned(at, at + kUp * 0.1f, { { 0.0f, r * 0.88f }, { 1.0f, r * 0.88f }, { 1.0f, 0.0f } }, 22, false);
}

// ---- the Battlemaster: a cast dome on a low hull, plates hung over the tracks -------------------

void battlemaster(Builder &b, bool nuclear)
{
	const bool gone = b.wear == Burnt;
	b.plates = 1.3f;
	if (gone)
		wreck(b, { 0.7f, 2.0f, -1.5f, { 2.0f, 0.0f, 7.0f }, 0.0f, 0.0f, {} });
	b.on("HULL", "CHASSIS");
	b.use(kOlive);
	b.slab({ { -11.4f, 1.5f }, { 9.4f, 1.5f }, { 12.5f, 3.7f }, { 12.3f, 4.6f }, { 8.7f, 6.5f }, { -11.0f, 6.5f }, { -12.2f, 5.2f } }, -5.35f, 5.35f, 0.22f);
	b.slab({ { -11.1f, 6.3f }, { 8.6f, 6.3f }, { 7.6f, 7.15f }, { -10.7f, 7.15f } }, -5.1f, 5.1f, 0.22f);
	b.slab({ { 8.9f, 6.1f }, { 11.9f, 4.55f }, { 12.05f, 4.85f }, { 9.0f, 6.45f } }, -4.9f, 4.9f, 0.1f); // a thick plate on the bow
	bolts(b, { { 11.4f, 4.4f, 5.05f }, { 9.6f, 4.4f, 5.98f }, { 11.4f, -4.4f, 5.05f }, { 9.6f, -4.4f, 5.98f }, { 11.4f, 1.4f, 5.05f }, { 9.6f, 1.4f, 5.98f } }, { 0.46f, 0.0f, 0.89f });
	b.use(kOlivePale); // the driver's box
	b.slab({ { 8.9f, 6.0f }, { 11.0f, 5.0f }, { 10.9f, 6.2f }, { 9.6f, 6.9f }, { 8.9f, 6.9f } }, -3.7f, -0.7f, 0.12f);
	b.use(kBore);
	{
		const Many many(b, row({ 10.98f, -2.2f, 5.75f }, kLeft * 0.68f, 4));
		b.plaque({ 0.0f, 0.0f, 0.0f }, kOnFront, { 0.08f, 0.0f, 1.0f }, 0.4f, 0.6f, 0.08f);
	}
	b.use(kGunmetal, true);
	b.plaque({ 11.95f, 3.7f, 3.9f }, kOnFront, kUp, 0.7f, 0.8f, 0.7f, 0.12f);

	// Guards over the tracks with long boxes on them, the plates hung from their edge.
	b.use(kOlive, true);
	b.box(-9.4f, 9.5f, 5.2f, 8.1f, 5.0f, 5.8f, 0.14f);
	b.plate({ { -2.7f, 5.0f }, { 6.4f, 5.0f }, { 6.4f, 7.75f }, { -2.7f, 7.75f } }, 5.7f, 7.2f, 0.28f, 0.12f);
	b.plate({ { -8.9f, 5.0f }, { -3.2f, 5.0f }, { -3.2f, 7.5f }, { -8.9f, 7.5f } }, 5.7f, 6.35f, 0.18f);
	bolts(b, { { 8.6f, 7.3f, 5.8f }, { 8.6f, 5.9f, 5.8f }, { 7.1f, 7.3f, 5.8f }, { -8.2f, 6.9f, 6.35f }, { -3.9f, 6.9f, 6.35f } }, kUp);
	const float edge[6] = { 9.4f, 5.4f, 1.8f, -1.9f, -5.6f, -9.3f };
	for (int i = 0; i < 5; ++i)
	{
		const float x1 = edge[i] - 0.06f, x0 = edge[i + 1] + 0.06f, out = (i & 1) ? 0.16f : 0.0f;
		b.slab({ { x0, i == 0 ? 2.75f : 2.35f }, { x1, 2.85f }, { x1, 5.75f }, { x0, 5.75f } }, 7.75f, 8.3f + out, 0.14f);
	}
	b.use(kBore, true);
	for (int i = 1; i < 5; ++i)
		b.plaque({ edge[i] - 0.9f, (i & 1) ? 8.46f : 8.3f, 4.85f }, kOnLeft, kUp, 0.34f, 0.95f, 0.05f);
	redStar(b, { 7.4f, 8.3f, 4.3f }, kOnLeft, kUp, 1.12f);
	bolts(b, { { 8.8f, 8.3f, 3.35f }, { 6.0f, 8.3f, 3.2f } }, kLeft, 0.24f);

	// Tan mudguards, pressed with ribs, in front and behind.
	const Line fore = { { 9.3f, 5.0f }, { 11.0f, 4.95f }, { 12.4f, 4.1f }, { 13.1f, 3.0f }, { 13.6f, 3.1f }, { 12.95f, 4.6f }, { 11.4f, 5.75f }, { 9.3f, 5.95f } };
	const Line foreSide = { { 9.3f, 3.4f }, { 13.1f, 3.0f }, { 13.6f, 3.1f }, { 12.95f, 4.6f }, { 11.4f, 5.75f }, { 9.3f, 5.95f } };
	auto behind = [](const Line &l) { Line r; for (size_t i = l.size(); i-- > 0;) r.push_back({ 0.45f - l[i].x, l[i].y }); return r; };
	auto raised = [](Line l, float by) { for (P2 &p : l) p = { p.x + (p.x > 11.2f ? by : 0.0f), p.y + (p.x < 12.8f ? by : 0.0f) }; return l; };
	b.use(kMudguard, true);
	for (const Line &l : { fore, behind(fore) })
		b.slab(l, 5.35f, 8.2f);
	for (const Line &l : { raised(fore, 0.2f), behind(raised(fore, 0.2f)) })
	{
		b.slab(l, 5.3f, 5.85f, 0.08f);
		b.slab(l, 6.6f, 7.05f, 0.08f);
	}
	for (const Line &l : { raised(foreSide, 0.2f), behind(raised(foreSide, 0.2f)) })
		b.slab(l, 7.75f, 8.42f, 0.12f);
	b.use(kTeam, true); // lamps in housings of the team's
	b.slab({ { 9.3f, 5.8f }, { 11.35f, 5.6f }, { 11.15f, 6.9f }, { 10.6f, 7.1f }, { 9.3f, 6.5f } }, 5.95f, 7.75f, 0.14f);
	b.use(kLamp, true);
	{
		const Many many(b, { { 0.0f, 6.42f, 0.0f }, { 0.0f, 7.28f, 0.0f } });
		b.turned({ 11.2f, 0.0f, 6.28f }, { 11.42f, 0.0f, 6.3f }, { { 0.0f, 0.36f }, { 0.7f, 0.34f }, { 1.0f, 0.2f }, { 1.0f, 0.0f } }, 10, false);
	}

	// The engine under its large grating, the chest behind it.
	b.use(kOlivePale);
	b.frame(-9.6f, -4.5f, -4.25f, 4.25f, 7.1f, 0.55f, 0.4f);
	b.louvre({ -7.05f, 0.0f, 7.12f }, kOnTop, kLeft, 4.1f, 7.5f, 9, 0.3f);
	b.use(kTeam);
	b.box(-13.1f, -11.4f, -2.4f, 2.4f, 3.6f, 6.5f, 0.2f);
	b.box(-13.2f, -11.3f, -2.5f, -1.5f, 3.5f, 6.6f, 0.14f);
	b.box(-13.2f, -11.3f, 1.5f, 2.5f, 3.5f, 6.6f, 0.14f);
	b.use(kGunmetal);
	b.plaque({ -13.1f, 0.0f, 5.6f }, kOnBack, kUp, 1.1f, 0.4f, 0.22f, 0.06f);
	b.use(kGunmetal, true);
	b.turned({ -11.6f, 4.2f, 4.7f }, { -13.0f, 4.2f, 4.9f }, { { 0.0f, 0.5f }, { 0.8f, 0.5f }, { 0.82f, 0.6f }, { 1.0f, 0.6f }, { 1.0f, 0.4f }, { 0.5f, 0.38f } }, 10, false);
	b.use(kRed, true);
	b.plaque({ -12.95f, 6.22f, 4.0f }, kOnBack, { 0.42f, 0.0f, 1.0f }, 0.7f, 0.9f, 0.3f, 0.06f);
	b.smokes({ -13.0f, 4.2f, 4.9f }, 1.6f);
	b.smokes({ -13.0f, -4.2f, 4.9f }, 1.6f);
	turretRing(b, { 2.2f, 0.0f, 7.0f }, 4.9f);

	wheels(b, { { 8.1f, 1.62f }, { 4.15f, 1.62f }, { 0.2f, 1.62f }, { -3.75f, 1.62f }, { -7.7f, 1.62f } }, 7.75f, 1.34f, 1.2f);
	wheels(b, { { 10.9f, 2.75f }, { -10.75f, 2.75f } }, 7.75f, 1.0f, 1.2f);
	runningGear(b, { 10.9f, 2.75f }, { -10.75f, 2.75f }, 1.3f, 8.1f, -7.7f, 1.62f, 5.3f, 7.9f, 0.28f);

	// The turret: a dome cast in one piece.
	b.hidden = gone;
	b.on("TURRET", "TURRET01");
	b.use(kCast);
	auto dome = [](float z, float s, float back = 0.0f) {
		Ring r;
		for (int i = 0; i < 26; ++i)
		{
			const float a = 6.2831853f * static_cast<float>(i) / 26.0f, c = std::cos(a), q = std::sin(a);
			r.push_back({ 1.8f - back + std::copysign(std::pow(std::fabs(c), 0.86f), c) * (c > 0.0f ? 6.9f : 6.6f) * s, std::copysign(std::pow(std::fabs(q), 0.8f), q) * 5.75f * s, z });
		}
		return r;
	};
	b.skin({ dome(7.2f, 0.98f), dome(7.6f, 1.0f), dome(8.6f, 0.985f), dome(9.7f, 0.92f), dome(10.6f, 0.81f), dome(11.25f, 0.66f, 0.1f), dome(11.6f, 0.48f, 0.2f), dome(11.75f, 0.28f, 0.3f) });
	b.use(kOlive); // where the gun comes out
	b.block({ { { 4.6f, -1.75f, 7.7f }, { 4.6f, 1.75f, 7.7f }, { 4.6f, 1.5f, 11.0f }, { 4.6f, -1.5f, 11.0f } }, { { 8.9f, -1.45f, 7.8f }, { 8.9f, 1.45f, 7.8f }, { 8.9f, 1.2f, 10.35f }, { 8.9f, -1.2f, 10.35f } }, { { 9.4f, -1.15f, 8.05f }, { 9.4f, 1.15f, 8.05f }, { 9.4f, 0.95f, 10.0f }, { 9.4f, -0.95f, 10.0f } } });
	bolts(b, { { 7.9f, 0.85f, 10.5f }, { 7.9f, -0.85f, 10.5f }, { 5.6f, 0.95f, 10.86f }, { 5.6f, -0.95f, 10.86f } }, kUp, 0.26f);
	b.use(kMudguard); // a panel of slots across the brow
	b.aim({ 5.0f, 0.0f, 11.62f }, -14.0f);
	b.box(-0.75f, 0.75f, -2.0f, 2.0f, -0.8f, 0.22f, 0.1f);
	slots(b, { 0.0f, 0.55f, 0.2f }, kLeft, kAft, 5, 0.48f, 0.2f, 0.95f);
	b.level();
	b.use(kOlivePale); // a dark grating
	b.frame(-2.9f, 0.5f, -2.5f, -0.5f, 10.1f, 0.32f, 1.95f);
	b.louvre({ -1.2f, -1.5f, 11.78f }, kOnTop, kLeft, 2.8f, 1.4f, 3, 0.18f);
	b.use(kCast); // the commander's cupola
	b.turned({ 1.0f, 2.7f, 10.2f }, { 1.0f, 2.7f, 11.9f }, { { 0.0f, 2.2f }, { 0.55f, 2.0f }, { 1.0f, 1.65f } }, 16);
	b.use(kOlive);
	cap(b, { 1.0f, 2.7f, 11.75f }, 2.0f, 0.85f);
	b.use(kGunmetal); // on the right a searchlight on a post, a sight on top of it
	b.turned({ -1.9f, -3.75f, 12.55f }, { 5.0f, -3.75f, 12.55f }, { { 0.0f, 0.55f }, { 0.0f, 0.72f }, { 0.55f, 0.72f }, { 0.57f, 0.85f }, { 0.96f, 1.0f }, { 1.0f, 1.0f }, { 1.0f, 0.82f } }, 14, false);
	b.turned({ -0.6f, -3.75f, 14.1f }, { 3.6f, -3.75f, 14.1f }, { { 0.0f, 0.42f }, { 0.96f, 0.45f }, { 1.0f, 0.36f } }, 10);
	b.use(kLens);
	b.turned({ 4.6f, -3.75f, 12.55f }, { 4.95f, -3.75f, 12.55f }, { { 0.0f, 0.84f }, { 0.4f, 0.8f }, { 1.0f, 0.4f }, { 1.0f, 0.0f } }, 14, false);
	b.use(kOlive);
	b.box(0.3f, 2.1f, -4.55f, -2.95f, 9.6f, 14.7f, 0.2f);
	b.use(kTeam, true); // chests on its flanks
	b.box(-2.3f, 1.3f, 5.0f, 7.1f, 7.7f, 9.9f, 0.2f);
	b.box(-2.4f, 1.4f, 5.0f, 7.2f, 9.2f, 9.6f, 0.08f);
	b.use(kGunmetal, true);
	b.plaque({ -0.5f, 7.1f, 8.6f }, kOnLeft, kUp, 1.2f, 0.5f, 0.2f, 0.06f);
	b.use(kGunmetal);
	aerial(b, { -3.4f, 3.0f, 10.6f }, { -4.4f, 3.3f, 16.4f });
	if (nuclear)
	{
		// The reactor behind the turret, in a cradle of white steel.
		b.use(kOlivePale);
		b.box(-5.6f, -3.6f, -2.3f, 2.3f, 7.9f, 10.4f, 0.3f);
		b.use({ 0.62f, 0.70f, 0.56f, 0.35f, 0.2f });
		b.turned({ -5.3f, 0.0f, 9.25f }, { -9.2f, 0.0f, 9.25f }, { { 0.0f, 1.75f }, { 0.12f, 1.75f }, { 0.14f, 1.5f }, { 0.26f, 1.5f }, { 0.28f, 1.75f }, { 0.4f, 1.75f }, { 0.42f, 1.5f }, { 0.86f, 1.5f }, { 1.0f, 1.0f }, { 1.0f, 0.75f } }, 18, false);
		b.use(kHazard);
		b.turned({ -7.1f, 0.0f, 9.25f }, { -8.3f, 0.0f, 9.25f }, { { 0.0f, 1.5f }, { 0.05f, 1.62f }, { 0.95f, 1.62f }, { 1.0f, 1.5f } }, 18, false);
		b.use({ 0.35f, 1.0f, 0.45f, 0.08f });
		b.turned({ -9.1f, 0.0f, 9.25f }, { -9.35f, 0.0f, 9.25f }, { { 0.0f, 0.78f }, { 1.0f, 0.5f }, { 1.0f, 0.0f } }, 18, false);
		b.use({ 0.80f, 0.80f, 0.77f, 0.35f, 0.3f });
		tube(b, { { -0.8f, 5.1f, 10.1f }, { -7.6f, 4.8f, 9.9f }, { -10.2f, 2.7f, 9.8f }, { -10.2f, -2.7f, 9.8f }, { -7.6f, -4.8f, 9.9f }, { -0.8f, -5.1f, 10.1f } }, 0.62f, 8);
		b.use(kGunmetal, true);
		b.box(-9.0f, -8.4f, 1.2f, 4.3f, 9.4f, 9.9f, 0.08f);
	}

	const V3 a = { 7.4f, 0.0f, 9.0f }, m = { 24.7f, 0.0f, 9.0f };
	b.on("BARREL", "BARREL01");
	b.use({ 0.58f, 0.525f, 0.44f, 0.4f, 0.35f });
	b.turned(a, m, { { 0.05f, 1.15f }, { 0.17f, 1.12f }, { 0.175f, 0.98f }, { 0.32f, 0.92f }, { 0.325f, 1.08f }, { 0.375f, 1.08f } }, 20, false);
	if (nuclear)
		b.turned(a, m, { { 0.65f, 1.1f }, { 0.67f, 1.1f }, { 0.68f, 0.85f }, { 0.715f, 1.3f }, { 0.73f, 1.3f }, { 0.74f, 0.85f }, { 0.775f, 1.25f }, { 0.79f, 1.25f }, { 0.80f, 0.85f }, { 0.835f, 1.2f }, { 0.85f, 1.2f }, { 0.86f, 0.9f }, { 0.89f, 1.15f }, { 0.99f, 1.3f }, { 1.0f, 1.15f }, { 1.0f, 0.62f } }, 20, false);
	else
		b.turned(a, m, { { 0.65f, 1.02f }, { 0.69f, 1.02f }, { 0.695f, 0.86f }, { 0.95f, 0.78f }, { 0.955f, 0.92f }, { 1.0f, 0.92f }, { 1.0f, 0.62f } }, 20, false);
	b.use(kTeam);
	b.turned(a, m, { { 0.37f, 1.0f }, { 0.375f, 1.45f }, { 0.44f, 1.45f }, { 0.445f, 1.32f }, { 0.64f, 1.32f }, { 0.655f, 1.0f } }, 20, false);
	holes(b, { 0.0f, 0.0f, 9.0f }, { 16.0f, 17.5f }, 1.3f, 6, 0.75f, 0.6f);
	b.use(kBore);
	b.turned(a, m, { { 1.0f, 0.62f }, { 0.985f, 0.58f }, { 0.985f, 0.0f } }, 20, false);
	b.hidden = false;
}
void battlemasterTank(Builder &b) { battlemaster(b, false); }
void nuclearTank(Builder &b) { battlemaster(b, true); }

// ---- the Overlord and the Emperor: two barrels, four track units, as big as a house -------------

// What both ride on. Each of the four track units stands on its own; the Emperor's are armoured.
void overlordHull(Builder &b, bool emperor)
{
	b.on("HULL", "CHASSIS|CHASSIS01");
	b.use(kOlive);
	b.slab({ { -20.6f, 1.7f }, { 19.0f, 1.7f }, { 21.5f, 4.2f }, { 21.5f, 7.4f }, { -21.9f, 7.4f }, { -21.9f, 3.0f } }, -7.7f, 7.7f, 0.3f);
	// The bow: two horns with a notch between them, a middle panel standing proud.
	auto bow = [](float z, float slope, float in) {
		auto at = [&](float x, float y) { return V3{ x, y, z + (24.0f - x) * slope }; };
		return Ring{ at(12.0f, -7.8f), at(24.0f - in * 1.7f, -7.8f), at(24.0f - in * 1.7f, -6.4f), at(21.9f - in, -2.6f), at(21.9f - in, 2.6f), at(24.0f - in * 1.7f, 6.4f), at(24.0f - in * 1.7f, 7.8f), at(12.0f, 7.8f) };
	};
	b.block({ bow(4.7f, 0.0f, 1.9f), bow(7.0f, 0.06f, 0.0f), bow(7.65f, 0.11f, 0.0f), bow(7.95f, 0.11f, 0.35f) });
	b.slab({ { 12.6f, 8.4f }, { 21.4f, 7.7f }, { 21.7f, 8.0f }, { 21.2f, 8.55f }, { 12.6f, 9.55f } }, -2.3f, 2.3f, 0.2f);
	b.aim({ 17.8f, 4.9f, 8.4f }, -6.3f);
	cap(b, { 0.0f, 0.0f, 0.0f }, 1.75f, 0.6f);
	b.aim({ 17.6f, -4.9f, 8.55f }, -6.3f);
	b.box(-1.7f, 1.7f, -0.95f, 0.95f, -0.1f, 0.55f, 0.18f);
	bolts(b, { { 1.2f, 0.55f, 0.55f }, { -1.2f, 0.55f, 0.55f }, { 1.2f, -0.55f, 0.55f }, { -1.2f, -0.55f, 0.55f } }, kUp, 0.2f);
	b.level();
	b.use(kOlive, true); // edges of the horns
	b.slab({ { 13.0f, 8.4f }, { 22.6f, 7.7f }, { 22.8f, 8.1f }, { 13.0f, 9.5f } }, 6.7f, 7.7f, 0.15f);
	bolts(b, { { 22.6f, 5.9f, 8.1f }, { 21.2f, 3.3f, 8.27f }, { 13.8f, 2.9f, 9.08f }, { 14.0f, 6.1f, 9.05f } }, kUp);
	b.use(kGunmetal, true);
	b.plaque({ 22.9f, 7.0f, 6.0f }, kOnFront, { -0.75f, 0.0f, 1.0f }, 1.0f, 1.3f, 0.8f, 0.15f);
	if (!emperor)
	{
		b.use(kGunmetal, true);
		b.plaque({ 23.95f, 7.1f, 7.35f }, kOnFront, kUp, 1.2f, 0.75f, 0.3f, 0.06f);
		b.use(kLamp, true);
		b.plaque({ 24.25f, 7.1f, 7.35f }, kOnFront, kUp, 0.9f, 0.5f, 0.1f, 0.03f);
	}
	// The upper deck, its sides leaning, two windows in its brow.
	b.use(kOlive, true);
	b.leaning({ { -21.7f, 7.2f }, { 13.6f, 7.2f }, { 13.6f, 8.9f }, { 11.3f, 10.1f }, { -19.9f, 10.1f }, { -21.7f, 8.8f } }, 0.0f, 7.7f, 7.8f, 0.16f, 0.28f);
	slit(b, { 12.45f, 2.75f, 9.5f }, kOnFront, { -1.2f, 0.0f, 2.3f }, 3.7f, 0.85f, 0.35f);
	b.use(kOlive, true);
	slit(b, { -1.9f, 7.55f, 8.95f }, kOnLeft, { 0.0f, -0.16f, 1.0f }, 3.7f, 0.8f, 0.35f);
	b.plaque({ 5.6f, 7.55f, 8.9f }, kOnLeft, { 0.0f, -0.16f, 1.0f }, 6.0f, 1.5f, 0.22f, 0.1f);
	bolts(b, { { 8.1f, 7.75f, 9.3f }, { 8.1f, 7.85f, 8.5f }, { 3.1f, 7.75f, 9.3f }, { 3.1f, 7.85f, 8.5f } }, kLeft, 0.26f);
	b.use(kOlivePale); // the engine's grating behind, seen under the turret's overhang
	b.louvre({ -20.9f, 0.0f, 9.5f }, kOnBack, { 1.8f, 0.0f, 1.3f }, 11.5f, 1.8f, 5, 0.3f);
	b.use(kOlive); // the stern
	b.slab({ { -23.0f, 3.2f }, { -21.6f, 2.6f }, { -21.6f, 8.0f }, { -23.0f, 7.3f } }, -7.0f, 7.0f, 0.25f);
	b.plaque({ -23.0f, 0.0f, 5.4f }, kOnBack, kUp, 5.2f, 2.9f, 0.3f, 0.12f);
	bolts(b, { { -23.3f, 2.1f, 6.4f }, { -23.3f, -2.1f, 6.4f }, { -23.3f, 2.1f, 4.4f }, { -23.3f, -2.1f, 4.4f } }, kAft, 0.26f);
	b.use(kMudguard, true);
	b.louvre({ -23.0f, 4.9f, 6.1f }, kOnBack, kUp, 2.4f, 1.6f, 3, 0.3f);
	b.use(kRed, true);
	b.plaque({ -23.0f, 4.9f, 4.2f }, kOnBack, kUp, 1.5f, 0.6f, 0.2f, 0.06f);
	b.use(kGunmetal, true); // exhausts
	b.turned({ -21.0f, 6.6f, 8.6f }, { -23.6f, 6.6f, 9.1f }, { { 0.0f, 0.62f }, { 0.66f, 0.62f }, { 0.68f, 0.78f }, { 1.0f, 0.78f }, { 1.0f, 0.55f }, { 0.6f, 0.5f }, { 0.6f, 0.0f } }, 12, false);
	b.smokes({ -23.5f, 6.6f, 9.0f }, 2.2f);
	b.smokes({ -23.5f, -6.6f, 9.0f }, 2.2f);

	// Two track units a side.
	const Line standing = { { 18.3f, 1.95f }, { 13.1f, 1.95f }, { 7.9f, 1.95f }, { -5.6f, 1.95f }, { -10.8f, 1.95f }, { -16.0f, 1.95f } };
	wheels(b, standing, 11.6f, 1.62f, 1.4f, 12, true);
	wheels(b, { { 22.0f, 4.35f }, { 4.2f, 4.35f }, { -1.9f, 4.35f }, { -19.7f, 4.35f } }, 11.6f, 1.55f, 1.4f, 12, true);
	if (!emperor) // rollers under the upper run (its aprons hide the Emperor's)
	{
		b.use(kHubTan, true);
		const Many many(b, { { 15.7f, 0.0f, 0.0f }, { 10.5f, 0.0f, 0.0f }, { -8.2f, 0.0f, 0.0f }, { -13.4f, 0.0f, 0.0f } });
		b.turned({ 0.0f, 10.2f, 5.0f }, { 0.0f, 11.4f, 5.0f }, { { 0.0f, 0.75f }, { 1.0f, 0.7f }, { 1.0f, 0.0f } }, 8, false);
	}
	for (float x : { 13.1f, -10.8f })
		runningGear(b, { x + 8.9f, 4.35f }, { x - 8.9f, 4.35f }, 1.95f, x + 5.2f, x - 5.2f, 1.95f, 8.2f, 11.8f, 0.34f);
	if (!emperor)
	{
		// Guards in thick plates, dark flaps in front, the team's armoured chests on the hinder ones.
		b.use(kOlive, true);
		{
			const Many many(b, row({ 0.35f, 0.0f, 0.0f }, kFore * 8.75f, 5));
			b.box(-4.27f, 4.27f, 7.0f, 11.1f, 6.65f, 7.5f, 0.2f);
			bolts(b, { { 3.4f, 10.3f, 7.5f }, { -3.4f, 10.3f, 7.5f }, { 3.4f, 8.4f, 7.5f } }, kUp);
		}
		b.box(8.5f, 12.4f, 8.6f, 10.2f, 7.4f, 7.8f, 0.12f);
		b.box(-1.0f, 3.2f, 8.6f, 10.2f, 7.4f, 7.8f, 0.12f);
		b.use(kOliveDeep, true);
		b.slab({ { 22.0f, 6.7f }, { 24.3f, 5.5f }, { 24.6f, 5.8f }, { 22.6f, 7.4f }, { 22.0f, 7.5f } }, 7.6f, 11.0f, 0.12f);
		b.slab({ { -23.0f, 5.6f }, { -22.7f, 5.3f }, { -21.3f, 6.6f }, { -21.3f, 7.4f } }, 7.6f, 11.0f, 0.1f);
		b.use(kTeam, true);
		b.slab({ { -17.6f, 7.4f }, { -8.6f, 7.4f }, { -9.6f, 9.6f }, { -16.6f, 9.6f } }, 7.4f, 10.1f, 0.28f);
		{
			const Many many(b, row({ -13.1f, 0.0f, 0.0f }, kFore * 2.6f, 3));
			b.box(-0.3f, 0.3f, 7.4f, 10.3f, 7.4f, 9.75f);
		}
		b.use(kGunmetal, true);
		b.plaque({ -11.8f, 10.1f, 8.6f }, kOnLeft, kUp, 1.1f, 0.35f, 0.2f, 0.05f);
		b.plaque({ -14.4f, 10.1f, 8.6f }, kOnLeft, kUp, 1.1f, 0.35f, 0.2f, 0.05f);
		return;
	}
	// The Emperor's units are boxed in: aprons leaning out over the tracks.
	auto apron = [&](float front, float rear, bool ahead) {
		auto ring = [&](float z, float f, float r, float in, float out) { return Ring{ { rear + r, in, z }, { front - f, in, z }, { front - f, out, z }, { rear + r, out, z } }; };
		b.use(kOlive, true);
		b.block({ ring(5.5f, 0.0f, 0.0f, 6.9f, 12.75f), ring(6.0f, 0.1f, 0.1f, 6.9f, 12.85f), ring(9.75f, 3.1f, 2.2f, 6.9f, 11.0f), ring(10.2f, 3.6f, 2.7f, 7.1f, 10.55f) });
		const V3 lean = { 0.0f, -1.85f, 3.75f };
		const float mid = (front + rear) * 0.5f + (ahead ? 0.1f : -0.1f);
		{
			const Many many(b, row({ mid, 0.0f, 0.0f }, kFore * 6.6f, 3)); // straps on them
			b.plaque({ 0.0f, 12.0f, 7.75f }, kOnLeft, lean, 1.0f, 3.5f, 0.3f, 0.12f);
			bolts(b, { { 0.0f, 12.75f, 6.75f }, { 0.0f, 11.65f, 9.0f } }, { 0.0f, 0.9f, 0.44f }, 0.3f);
		}
		b.tint = kOlive;
		{
			const Many many(b, row({ mid, 0.0f, 0.0f }, kFore * 6.6f, 2));
			b.plaque({ 0.0f, 12.0f, 7.7f }, kOnLeft, lean, 3.6f, 2.6f, 0.16f, 0.08f);
		}
		slots(b, { front - 1.75f, 9.75f, 8.0f }, kOnFront, { -3.0f, 0.0f, 3.75f }, 3, 0.95f, 0.45f, 2.9f);
		slots(b, { rear + 1.3f, 9.75f, 8.0f }, kOnBack, { 2.1f, 0.0f, 3.75f }, 3, 0.95f, 0.45f, 2.7f);
		b.tint = kOlive;
		b.box(front - 13.4f, front - 4.8f, 7.5f, 10.1f, 10.1f, 10.55f, 0.15f);
	};
	apron(26.1f, 1.45f, true);
	apron(0.75f, -22.75f, false);
	b.use(kOlive, true);
	redStar(b, { 17.4f, 8.8f, 10.52f }, kOnTop, kLeft, 1.25f);
	slots(b, { 14.4f, 8.8f, 10.55f }, kOnTop, kLeft, 3, 0.75f, 0.35f, 1.7f);
	b.use(kTeam, true); // the team's on the brow of each
	b.slab({ { 21.0f, 10.0f }, { 22.6f, 10.0f }, { 22.4f, 10.55f }, { 21.0f, 10.55f } }, 7.15f, 10.5f, 0.1f);
	b.slab({ { -20.1f, 10.0f }, { -18.4f, 10.0f }, { -18.4f, 10.55f }, { -19.9f, 10.55f } }, 7.15f, 10.5f, 0.1f);
}

// The pair of guns, the first at y, z on the left, the other at its place on the right.
void overlordGuns(Builder &b, const char *left, const char *right, V3 one, V3 other)
{
	b.on("BARREL1", left);
	const int first = b.part;
	b.on("BARREL2", right);
	b.stamps = { { first, one } };
	if (b.wear != Burnt) // a wreck has lost one
		b.stamps.push_back({ b.part, other, true });
	const V3 a = { -7.9f, 0.0f, 0.0f }, m = { 32.3f, 0.0f, 0.0f };
	auto along = [](float x) { return (x + 7.9f) / 40.2f; };
	b.tint = kCast; // sleeves in two lengths
	b.turned(a, m, { { 0.0f, 2.05f }, { along(-2.0f), 2.05f }, { along(-1.95f), 1.9f }, { along(-1.6f), 1.9f }, { along(-1.55f), 2.05f }, { along(4.3f), 2.05f }, { along(4.35f), 1.7f } }, 18, false);
	b.tint = kTeam;
	b.turned(a, m, { { along(3.9f), 2.06f }, { along(3.95f), 2.28f }, { along(5.0f), 2.28f }, { along(5.9f), 1.5f } }, 18, false);
	b.tint = kCast; // the barrel in four, a groove between each two
	Line thin;
	const float joint[5] = { 5.6f, 10.9f, 16.2f, 21.4f, 25.4f };
	for (int i = 0; i < 4; ++i)
	{
		const float r0 = 1.42f - 0.065f * static_cast<float>(i), r1 = r0 - 0.05f;
		thin.push_back({ along(joint[i]), r0 - 0.14f });
		thin.push_back({ along(joint[i] + 0.2f), r0 });
		thin.push_back({ along(joint[i + 1] - 0.3f), r1 });
		thin.push_back({ along(joint[i + 1] - 0.15f), r1 - 0.14f });
	}
	b.turned(a, m, thin, 12, false);
	b.tint = kBurntTip;
	b.turned(a, m, { { along(25.2f), 1.12f }, { along(25.4f), 1.24f }, { along(27.2f), 1.18f } }, 12, false);
	b.tint = kTeam;
	b.turned(a, m, { { along(26.6f), 1.15f }, { along(26.7f), 1.68f }, { along(27.7f), 1.68f }, { along(27.8f), 1.5f }, { along(28.1f), 1.5f }, { along(28.2f), 1.62f }, { along(29.1f), 1.62f }, { along(29.2f), 1.45f }, { along(32.0f), 1.38f }, { 1.0f, 1.2f }, { 1.0f, 0.85f } }, 12, false);
	const std::vector<Stamp> guns = b.stamps;
	holes(b, {}, { 30.0f, 31.2f }, 1.4f, 6, 0.65f, 0.6f);
	b.stamps = guns;
	b.tint = kBore;
	b.turned(a, m, { { 1.0f, 0.86f }, { 0.985f, 0.8f }, { 0.985f, 0.0f } }, 12, false);
}

void overlord(Builder &b)
{
	b.plates = 1.7f;
	if (b.wear == Burnt)
		wreck(b, { 1.6f, -3.0f, 1.0f, { 0.0f, 0.0f, 10.2f }, 4.5f, 7.0f, { -0.6f, 0.4f, -0.7f } });
	overlordHull(b, false);

	b.on("TURRET", "TURRET01");
	b.use(kGunmetal);
	b.turned({ -4.5f, 0.0f, 9.9f }, { -4.5f, 0.0f, 10.6f }, { { 0.0f, 6.8f }, { 1.0f, 6.8f } }, 20, false);
	// The house behind the guns: as broad as the tank, its stern drawn in and hanging over.
	b.use(kOlive);
	auto house = [](float z, float in, float stern) {
		return Ring{ { -5.9f - in, -9.6f + in, z }, { -5.9f - in, 9.6f - in, z }, { -16.1f + stern * 0.45f, 9.6f - in, z }, { -23.7f + in + stern, 4.6f - in * 0.5f, z }, { -23.7f + in + stern, -4.6f + in * 0.5f, z }, { -16.1f + stern * 0.45f, -9.6f + in, z } };
	};
	b.block({ house(10.35f, 0.5f, 2.9f), house(10.95f, 0.1f, 2.4f), house(13.7f, 0.0f, 0.15f), house(14.25f, 0.45f, 0.1f), house(14.35f, 0.5f, 0.1f) });
	// Its roof: a panel in the middle with the star, rows of slots, four caps at the corners.
	b.plate({ { -22.7f, -3.3f }, { -6.9f, -3.3f }, { -6.9f, 3.3f }, { -22.7f, 3.3f } }, 14.3f, 14.62f, 0.14f);
	redStar(b, { -10.3f, 0.0f, 14.6f }, kOnTop, kLeft, 2.55f);
	slots(b, { -14.6f, 0.0f, 14.62f }, kOnTop, kLeft, 5, 1.2f, 0.5f, 1.5f);
	b.use(kOlive);
	b.box(-21.9f, -17.4f, -1.4f, 1.4f, 14.55f, 14.85f, 0.12f);
	bolts(b, row({ -16.6f, 0.0f, 14.62f }, kLeft * 1.75f, 4), kUp, 0.24f);
	b.use(kOlive, true);
	b.plate({ { -15.6f, 4.0f }, { -7.0f, 4.0f }, { -7.0f, 6.1f }, { -15.6f, 6.1f } }, 14.3f, 14.55f, 0.12f);
	b.frame(-15.7f, -7.0f, 6.6f, 8.9f, 14.3f, 0.35f, 0.3f);
	{
		const Many many(b, row({ -11.35f, 7.75f, 14.35f }, kFore * 1.25f, 6));
		b.tint = kBore;
		mouth(b, {}, kOnTop, kLeft, 0.55f, 1.6f, 0.05f);
		b.tint = kOlivePale;
		b.box(0.3f, 0.55f, -0.8f, 0.8f, -0.02f, 0.2f);
	}
	b.use(kOlive, true);
	cap(b, { -17.7f, 5.6f, 14.35f }, 1.1f, 0.3f);
	cap(b, { -20.6f, 4.6f, 14.35f }, 1.0f, 0.3f);
	// Its sides: the round ends of the guns' axle, panels, a barred opening.
	b.tint = kOlive;
	b.plaque({ -11.0f, 9.6f, 12.3f }, kOnLeft, kUp, 8.8f, 2.5f, 0.3f, 0.14f);
	b.tint = kMudguard;
	b.turned({ -8.9f, 9.8f, 12.35f }, { -8.9f, 10.55f, 12.35f }, { { 0.0f, 1.5f }, { 0.7f, 1.5f }, { 1.0f, 1.3f }, { 1.0f, 1.0f } }, 18, false);
	b.tint = kWheelRing;
	b.turned({ -8.9f, 9.8f, 12.35f }, { -8.9f, 10.5f, 12.35f }, { { 1.0f, 1.02f }, { 0.7f, 0.7f } }, 18, false);
	b.tint = kGunmetal;
	b.turned({ -8.9f, 9.8f, 12.35f }, { -8.9f, 10.6f, 12.35f }, { { 0.55f, 0.75f }, { 1.0f, 0.5f }, { 1.0f, 0.0f } }, 12, false);
	bolts(b, { { -11.2f, 9.9f, 13.1f }, { -14.8f, 9.9f, 13.1f }, { -11.2f, 9.9f, 11.5f }, { -14.8f, 9.9f, 11.5f } }, kLeft);
	const V3 quarter = unit({ -7.6f, -5.0f, 0.0f });
	b.tint = kOlive;
	slit(b, { -20.0f, 7.1f, 12.7f }, quarter, { 0.0f, 0.0f, 1.0f }, 2.6f, 0.8f, 0.4f);
	b.use(kOlive);
	b.louvre({ -23.3f, 0.0f, 12.4f }, kOnBack, { -0.9f, 0.0f, 1.0f }, 6.6f, 1.7f, 4, 0.3f);
	// The wedge between the guns: a brow with slots, a long slope to the radar, down again.
	auto cut = [](float x, float foot, float waist, float top, float z1, float z2) { return across(x, { { top, z2 }, { waist, z1 }, { foot, 10.4f } }); };
	b.block({ cut(11.1f, 4.2f, 4.2f, 3.9f, 11.7f, 11.95f), cut(10.8f, 4.6f, 4.6f, 4.2f, 11.8f, 12.15f), cut(7.4f, 4.7f, 4.5f, 3.9f, 12.4f, 13.4f), cut(-2.4f, 4.7f, 4.4f, 3.1f, 12.9f, 17.0f), cut(-4.8f, 4.7f, 4.4f, 3.1f, 12.9f, 16.9f), cut(-7.2f, 4.7f, 4.5f, 3.7f, 12.9f, 14.5f) });
	slots(b, { 11.1f, 0.0f, 11.1f }, kOnFront, kUp, 8, 0.86f, 0.36f, 0.95f);
	b.use(kMudguard); // smoke pots on its brow
	{
		const Many many(b, row({ 8.9f, 0.0f, 12.7f }, kLeft * 0.85f, 3));
		b.turned({ -0.75f, 0.0f, 0.1f }, { 1.0f, 0.0f, 0.35f }, { { 0.0f, 0.4f }, { 0.9f, 0.44f }, { 1.0f, 0.38f }, { 1.0f, 0.25f }, { 0.7f, 0.0f } }, 10, false);
	}
	b.use(kOlive);
	bolts(b, { { 9.7f, 3.0f, 12.45f }, { 9.7f, -3.0f, 12.45f }, { 7.9f, 3.0f, 13.18f }, { 7.9f, -3.0f, 13.18f } }, { 0.36f, 0.0f, 0.93f });
	b.aim({ 3.2f, 0.0f, 14.95f }, -20.2f);
	b.box(-3.0f, 2.8f, -1.2f, 2.7f, -0.2f, 0.28f, 0.14f);
	b.box(-3.0f, 2.8f, -3.2f, -1.6f, -0.2f, 0.35f, 0.14f);
	cap(b, { 0.0f, 0.75f, 0.2f }, 1.7f, 0.45f);
	b.level();
	b.use(kOlive, true); // framed slits in its flanks
	slit(b, { -0.6f, 3.78f, 14.8f }, kOnLeft, { 0.0f, -1.25f, 4.0f }, 3.4f, 1.2f, 0.4f);
	{
		const Many many(b, row({ -0.6f, 4.0f, 14.86f }, kFore * 1.1f, 3));
		b.tint = kOlivePale;
		b.plaque({ 0.0f, 0.0f, 0.0f }, kOnLeft, { 0.0f, -1.25f, 4.0f }, 0.28f, 1.3f, 0.2f);
	}
	b.use(kMudguard, true); // jerry cans by the radar
	{
		const Many many(b, { { -4.3f, 0.0f, 0.0f }, { -3.35f, 0.0f, 0.0f } });
		b.box(-0.4f, 0.4f, 1.5f, 2.9f, 16.7f, 17.5f, 0.16f);
	}
	b.use(kTeam); // what the radar stands on
	b.block({ { { -4.3f, -1.35f, 16.6f }, { 0.4f, -1.35f, 15.6f }, { 0.4f, 1.35f, 15.6f }, { -4.3f, 1.35f, 16.6f } }, { { -2.9f, -1.0f, 17.75f }, { -0.3f, -1.0f, 17.75f }, { -0.3f, 1.0f, 17.75f }, { -2.9f, 1.0f, 17.75f } } });
	b.use(kGunmetal);
	aerial(b, { -1.6f, -2.6f, 16.3f }, { -2.4f, -2.9f, 21.6f });

	b.on("RADAR", "RADARDISH01|TURRET01", "RADARDISH01"); // a curved screen on a post
	b.use(kGunmetal);
	b.turned({ -1.5f, 0.0f, 17.6f }, { -1.5f, 0.0f, 18.5f }, { { 0.0f, 0.7f }, { 0.3f, 0.7f }, { 0.35f, 0.4f }, { 1.0f, 0.35f } }, 12);
	b.use(kWheelRing);
	auto screen = [](float y, float back) { const float x = -1.0f - back; return Ring{ { x, y, 18.1f }, { x + 0.3f, y, 18.1f }, { x - 0.75f, y, 20.5f }, { x - 1.05f, y, 20.5f } }; };
	b.block({ screen(-2.6f, -0.55f), screen(-1.3f, -0.12f), screen(0.0f, 0.0f), screen(1.3f, -0.12f), screen(2.6f, -0.55f) });
	b.use(kGunmetal);
	{
		const Many many(b, { { 0.02f, 0.0f, 18.75f }, { -0.26f, 0.0f, 19.4f }, { -0.54f, 0.0f, 20.05f } });
		b.plaque({ -0.98f, 0.0f, 0.0f }, kOnFront, { -0.44f, 0.0f, 1.0f }, 4.2f, 0.32f, 0.12f);
	}
	b.rod({ -0.9f, 0.0f, 18.3f }, { 0.5f, 0.0f, 19.4f }, 0.12f, 5);
	b.box(0.3f, 0.8f, -0.3f, 0.3f, 19.2f, 19.7f, 0.08f);

	overlordGuns(b, "BARREL02|TURRET01", "BARREL01|TURRET01", { 0.0f, 7.3f, 12.6f }, { 0.0f, -7.3f, 12.6f });
}

// What is left of one of those guns when it is shot away: a torn length of its sleeve.
void overlordScrap(Builder &b)
{
	b.on("SCRAP", "BARREL01");
	const V3 a = { -3.7f, 0.35f, 0.0f }, m = { 2.5f, 0.35f, 0.0f };
	b.tint = kOliveDeep;
	b.turned(a, m, { { 0.0f, 2.0f }, { 0.0f, 2.35f }, { 0.35f, 2.2f }, { 0.36f, 2.0f }, { 0.42f, 2.0f }, { 0.43f, 2.15f }, { 0.66f, 2.05f } }, 12, false);
	b.tint = kBurntTip;
	b.turned(a, m, { { 0.65f, 2.0f }, { 0.65f, 2.3f }, { 0.8f, 2.25f }, { 0.94f, 1.6f }, { 1.0f, 1.45f }, { 1.0f, 1.1f } }, 12, false);
	b.tint = kBore;
	b.turned(a, m, { { 1.0f, 1.12f }, { 0.9f, 1.0f }, { 0.9f, 0.0f } }, 12, false);
	b.turned(a, m, { { 0.2f, 0.0f }, { 0.2f, 1.9f }, { 0.0f, 2.02f } }, 12, false);
	b.tint = kBurntTip;
	for (int i = 0; i < 4; ++i) // splinters of it, bent outwards
	{
		const float t = 0.5f + 1.5707963f * static_cast<float>(i), len = (i & 1) ? 1.5f : 0.9f;
		const V3 out = { 0.0f, std::cos(t), std::sin(t) };
		b.plaque(a + out * 2.2f + kFore * 0.2f, cross(out, kFore), kFore - out * 0.35f, { { -0.6f, 0.4f }, { -0.15f, -len }, { 0.25f, -len * 0.6f }, { 0.6f, 0.4f } }, 0.2f);
	}
}

// The loudspeaker tower, drawn where the drawing stands: a leaning base with stars, a drum with
// three horns, a mast. The lamp on it is the game's.
void speakerTower(Builder &b, V3 at, bool windows)
{
	b.aim(at, 0.0f);
	b.use({ 0.52f, 0.545f, 0.425f, 0.5f, 0.0f, Painted });
	b.block({ { { -7.7f, -3.6f, 0.9f }, { 2.9f, -3.6f, 0.9f }, { 2.9f, 3.6f, 0.9f }, { -7.7f, 3.6f, 0.9f } }, { { -7.4f, -3.45f, 1.6f }, { 2.8f, -3.45f, 1.6f }, { 2.8f, 3.45f, 1.6f }, { -7.4f, 3.45f, 1.6f } }, { { -5.6f, -2.35f, 7.0f }, { -0.5f, -2.35f, 7.0f }, { -0.5f, 2.35f, 7.0f }, { -5.6f, 2.35f, 7.0f } }, { { -5.3f, -2.05f, 7.3f }, { -0.8f, -2.05f, 7.3f }, { -0.8f, 2.05f, 7.3f }, { -5.3f, 2.05f, 7.3f } } });
	b.use(kOlive, true);
	if (windows) // the Emperor's has three on each side, the other a star
		for (float x : { -4.7f, -3.0f, -1.3f })
			slit(b, { x, 2.66f, 5.45f }, kOnLeft, { 0.0f, -1.1f, 5.4f }, 0.75f, 1.3f, 0.22f);
	else
		redStar(b, { -3.0f, 3.02f, 3.75f }, kOnLeft, { 0.0f, -1.1f, 5.4f }, 2.15f);
	bolts(b, { { -6.6f, 3.4f, 1.9f }, { 1.7f, 3.4f, 1.9f }, { -4.9f, 2.5f, 6.5f }, { -1.2f, 2.5f, 6.5f } }, unit({ 0.0f, 5.4f, 1.1f }));
	b.use(kGunmetal); // a ladder up its back
	b.plaque({ -6.5f, 0.0f, 4.3f }, kOnBack, { 1.8f, 0.0f, 5.4f }, 2.2f, 4.6f, 0.1f);
	b.use(kOlivePale);
	{
		const Many many(b, row({ -6.5f, 0.0f, 4.3f }, { 0.26f, 0.0f, 0.78f }, 6));
		b.plaque({ 0.0f, 0.0f, 0.0f }, kOnBack, { 1.8f, 0.0f, 5.4f }, 2.0f, 0.28f, 0.3f);
	}
	b.use(kGunGrey); // the drum, six-sided, the team's band under it
	b.tint.kind = Smooth;
	b.tint.metal = 0.15f;
	b.loft({ flat(around(-3.0f, 0.0f, 2.45f, 6, 30.0f), 7.2f), flat(around(-3.0f, 0.0f, 2.8f, 6, 30.0f), 7.6f), flat(around(-3.0f, 0.0f, 2.55f, 6, 30.0f), 9.5f), flat(around(-3.0f, 0.0f, 2.2f, 6, 30.0f), 9.8f) });
	for (int i = 0; i < 3; ++i)
	{
		const float a = 1.0471976f + 2.0943951f * static_cast<float>(i);
		const V3 out = { std::cos(a), std::sin(a), 0.0f }, right = { -out.y, out.x, 0.0f };
		slots(b, V3{ -3.0f, 0.0f, 8.55f } + out * 2.69f, right, kUp - out * 0.13f, 3, 0.6f, 0.26f, 1.1f);
	}
	b.use(kTeam);
	b.loft({ flat(around(-3.0f, 0.0f, 2.35f, 6, 30.0f), 7.0f), flat(around(-3.0f, 0.0f, 3.05f, 6, 30.0f), 7.15f), flat(around(-3.0f, 0.0f, 3.05f, 6, 30.0f), 7.6f), flat(around(-3.0f, 0.0f, 2.7f, 6, 30.0f), 7.75f) }, false, false);
	b.use(kTanBox);
	b.plate(around(-3.0f, 0.0f, 1.3f, 4), 9.7f, 12.0f, 0.15f, 0.35f);
	b.use(kGunGrey);
	b.turned({ -3.0f, 0.0f, 11.9f }, { -3.0f, 0.0f, 20.9f }, { { 0.0f, 0.42f }, { 0.05f, 0.42f }, { 0.06f, 0.26f }, { 0.5f, 0.2f }, { 0.51f, 0.13f }, { 1.0f, 0.09f } }, 8);
	const V3 home = at + V3{ -3.0f, 0.0f, 8.55f };
	for (float way : { 0.0f, 120.0f, -120.0f })
	{
		b.aim(home, 0.0f, way);
		auto throat = [](float x, float w, float h) { return Ring{ { x, -w, -h }, { x, w, -h }, { x, w, h }, { x, -w, h } }; };
		b.use(kGunGrey);
		b.tint.metal = 0.2f;
		b.loft({ throat(2.3f, 0.55f, 0.55f), throat(3.4f, 0.72f, 0.66f), throat(4.5f, 1.15f, 1.0f), throat(5.6f, 2.1f, 1.65f) }, false, false);
		b.use(kWhite);
		b.loft({ throat(5.55f, 2.08f, 1.63f), throat(5.6f, 2.2f, 1.75f), throat(5.95f, 2.2f, 1.75f), throat(5.95f, 1.82f, 1.4f) }, false, false);
		b.use(kGrille);
		b.loft({ throat(5.95f, 1.86f, 1.43f), throat(5.5f, 1.8f, 1.36f), throat(4.4f, 0.9f, 0.75f), throat(3.4f, 0.4f, 0.4f) }, false, true);
		b.use(kGunmetal);
		b.box(3.2f, 4.9f, -0.12f, 0.12f, -0.12f, 0.12f);
	}
	b.level();
}

void emperor(Builder &b)
{
	b.plates = 1.7f;
	if (b.wear == Burnt)
		wreck(b, { 1.7f, 3.0f, -1.0f, { -5.8f, 0.0f, 9.0f }, -5.0f, -6.0f, { -0.5f, -0.4f, -0.8f } });
	overlordHull(b, true);

	b.on("TURRET", "HANK|TURRET01");
	b.use(kGunmetal);
	b.turned({ -5.0f, 0.0f, 9.9f }, { -5.0f, 0.0f, 10.7f }, { { 0.0f, 6.9f }, { 1.0f, 6.9f } }, 20, false);
	// The prow: narrow in front, a steep face of ribs, a cab with grated windows.
	b.use(kOlive);
	auto prow = [](float x, float foot, float waist, float top, float z1, float z2) { return across(x, { { top, z2 }, { waist, z1 }, { foot, 10.4f } }); };
	b.block({ prow(15.0f, 2.1f, 2.0f, 1.75f, 10.8f, 11.1f), prow(14.6f, 2.5f, 2.2f, 1.9f, 11.0f, 11.6f), prow(5.2f, 5.0f, 4.4f, 2.0f, 12.2f, 18.0f), prow(4.6f, 5.1f, 4.5f, 2.2f, 12.3f, 18.35f), prow(-3.4f, 5.3f, 4.9f, 2.7f, 12.6f, 18.35f), prow(-4.2f, 5.3f, 4.9f, 2.7f, 12.6f, 18.0f), prow(-8.4f, 5.3f, 5.0f, 3.3f, 12.6f, 15.4f) });
	b.aim({ 9.9f, 0.0f, 14.8f }, -34.3f);
	b.use(kOlivePale, true);
	b.box(-5.5f, 5.3f, 1.5f, 1.95f, -0.2f, 0.5f, 0.1f);
	b.use(kGrille);
	b.box(-5.4f, 5.2f, -1.55f, 1.55f, -0.2f, 0.1f);
	b.use(kMudguard);
	{
		const Many many(b, row({ -0.1f, 0.0f, 0.0f }, kFore * 0.72f, 15));
		b.box(-0.17f, 0.17f, -1.52f, 1.52f, 0.05f, 0.36f);
	}
	b.level();
	b.use(kOlive, true); // large bosses at its foot
	{
		const V3 flank = { 0.0f, 0.9f, 0.36f };
		const Many many(b, { { 7.2f, 3.55f, 13.0f }, { 4.4f, 4.15f, 13.5f } });
		b.tint = kOlivePale;
		b.turned(flank * -0.6f, flank * 0.55f, { { 0.0f, 1.05f }, { 0.7f, 1.0f }, { 1.0f, 0.7f }, { 1.0f, 0.0f } }, 14, false);
	}
	b.use(kOlive, true); // the windows
	const V3 up = { 0.0f, -2.2f, 5.7f };
	slit(b, { 0.7f, 3.78f, 15.6f }, kOnLeft, up, 6.2f, 2.7f, 0.45f);
	{
		const Many many(b, row({ 0.7f, 3.98f, 15.7f }, kFore * 0.78f, 7));
		b.tint = kOlivePale;
		b.plaque({ 0.0f, 0.0f, 0.0f }, kOnLeft, up, 0.26f, 2.7f, 0.2f);
	}
	b.use(kOlive);
	slit(b, { -6.25f, 0.0f, 16.75f }, kOnBack, { 4.2f, 0.0f, 2.6f }, 3.8f, 2.2f, 0.4f);
	b.plate({ { -2.8f, -1.5f }, { 3.9f, -1.3f }, { 3.9f, 1.3f }, { -2.8f, 1.5f } }, 18.2f, 18.7f, 0.16f);
	slots(b, { 2.9f, 0.0f, 18.7f }, kOnTop, kLeft, 1, 1.0f, 0.4f, 1.6f);
	b.use(kOlive);
	cap(b, { -0.4f, 0.0f, 18.6f }, 1.15f, 0.4f);

	// Behind: a broad body, shoulders over the guns' roots with a star on each.
	auto body = [](float z, float in, float stern) { return Ring{ { -6.0f - in, -8.8f + in, z }, { -6.0f - in, 8.8f - in, z }, { -17.0f, 8.8f - in, z }, { -22.2f + stern, 7.3f - in, z }, { -22.2f + stern, -7.3f + in, z }, { -17.0f, -8.8f + in, z } }; };
	b.use(kOlive);
	b.block({ body(10.4f, 0.4f, 1.4f), body(11.0f, 0.0f, 1.0f), body(14.8f, 0.0f, 0.0f), body(15.3f, 0.5f, 0.5f) });
	b.use(kOlive, true);
	auto shoulder = [](float x, float in) { return Ring{ { x, 6.2f, 9.6f + in }, { x, 12.6f - in, 9.6f + in }, { x, 12.95f - in, 10.9f + in * 0.5f }, { x, 10.5f - in, 15.9f - in }, { x, 9.6f - in, 16.35f - in }, { x, 6.2f, 15.6f - in } }; };
	b.block({ shoulder(-16.3f, 0.9f), shoulder(-15.6f, 0.0f), shoulder(-5.6f, 0.0f), shoulder(-4.9f, 0.55f) });
	const V3 slope = { 0.0f, -2.45f, 5.0f };
	b.plaque({ -9.6f, 11.72f, 13.4f }, kOnLeft, slope, 7.0f, 4.0f, 0.22f, 0.12f);
	redStar(b, { -9.9f, 11.9f, 13.5f }, kOnLeft, slope, 1.95f);
	bolts(b, { { -6.7f, 12.55f, 12.1f }, { -12.5f, 12.55f, 12.1f }, { -6.7f, 11.2f, 14.9f }, { -12.5f, 11.2f, 14.9f } }, unit({ 0.0f, 5.0f, 2.45f }));
	{
		const Many many(b, row({ -14.5f, 11.55f, 13.75f }, V3{ 0.0f, -0.36f, 0.735f }, 5)); // ribs behind the star
		b.tint = kOlivePale;
		b.plaque({ 0.0f, 0.0f, 0.0f }, kOnLeft, slope, 1.7f, 0.36f, 0.45f);
	}
	b.tint = kOlive;
	slots(b, { -5.0f, 8.0f, 15.1f }, kOnFront, { -0.75f, 0.0f, 1.0f }, 4, 0.8f, 0.36f, 1.0f);
	// The engine's deck behind, brown ribs falling to the stern, a star between vents on it.
	b.use(kGrille);
	b.slab({ { -21.9f, 14.0f }, { -17.8f, 15.2f }, { -17.8f, 16.6f }, { -21.6f, 15.35f } }, -6.4f, 6.4f, 0.1f);
	b.use(kMudguard);
	{
		const Many many(b, row({ -19.7f, 0.0f, 16.05f }, kLeft * 1.05f, 12));
		b.slab({ { -2.1f, -0.85f }, { 1.9f, 0.4f }, { 1.9f, 0.85f }, { -2.05f, -0.38f } }, -0.2f, 0.2f);
	}
	b.use(kOlive);
	b.plaque({ -22.0f, 0.0f, 12.75f }, kOnBack, { -0.25f, 0.0f, 1.0f }, 6.4f, 3.2f, 0.3f, 0.14f);
	redStar(b, { -22.3f, 0.0f, 12.75f }, kOnBack, { -0.25f, 0.0f, 1.0f }, 1.45f);
	b.use(kOlive, true);
	b.louvre({ -21.8f, 5.1f, 12.75f }, kOnBack, { -0.25f, 0.0f, 1.0f }, 2.6f, 2.9f, 6, 0.32f);
	b.louvre({ -20.6f, 7.8f, 12.9f }, { -5.2f, -1.5f, 0.0f }, kUp, 1.9f, 2.8f, 6, 0.32f);
	redStar(b, { -18.2f, 8.5f, 12.9f }, { -5.2f, -1.5f, 0.0f }, kUp, 1.15f);
	// The commander's house, two black windows under a brow with four slots.
	b.use(kOlive);
	b.block({ { { -14.5f, -5.0f, 15.0f }, { -8.0f, -5.0f, 15.0f }, { -8.0f, 5.0f, 15.0f }, { -14.5f, 5.0f, 15.0f } }, { { -14.5f, -4.8f, 16.7f }, { -8.5f, -4.8f, 16.7f }, { -8.5f, 4.8f, 16.7f }, { -14.5f, 4.8f, 16.7f } }, { { -14.5f, -4.3f, 17.35f }, { -9.6f, -4.3f, 17.35f }, { -9.6f, 4.3f, 17.35f }, { -14.5f, 4.3f, 17.35f } } });
	b.use(kOlive, true);
	slit(b, { -8.2f, 2.3f, 15.95f }, kOnFront, { -0.5f, 0.0f, 1.7f }, 3.4f, 0.75f, 0.3f);
	slit(b, { -11.0f, 4.9f, 15.95f }, kOnLeft, { 0.0f, -0.12f, 1.0f }, 2.8f, 0.7f, 0.3f);
	b.use(kOlive);
	slots(b, { -10.6f, 0.0f, 17.35f }, kOnTop, kLeft, 4, 1.9f, 0.6f, 0.9f);

	b.on("SPEAKER", "SPEAKER01|HANK|TURRET01");
	speakerTower(b, { -13.2f, 0.0f, 13.5f }, true);

	overlordGuns(b, "BARREL01|TURRET01", "BARREL02|TURRET01", { 0.0f, 8.5f, 12.25f }, { 0.0f, -9.55f, 12.45f });
}

// What the Overlord may carry on its house, each drawn on its own: a low bunker's foot, two
// thicknesses of armour with firing slits between them.
void overlordFoot(Builder &b, const Line &plan, float top)
{
	b.use(kOlive);
	b.loft({ flat(plan, -0.3f), flat(grown(plan, -0.25f), 0.85f), flat(grown(plan, -0.45f), 0.95f) }, true, true);
	b.use(kGrille);
	b.loft({ flat(grown(plan, -0.62f), 0.9f), flat(grown(plan, -0.7f), top * 0.5f) }, false, false);
	b.use(kOlive);
	b.loft({ flat(grown(plan, -0.45f), top * 0.5f - 0.05f), flat(grown(plan, -0.85f), top - 0.35f), flat(grown(plan, -1.2f), top) }, true, true);
}
// A black opening in a wall leaning in, at a point on it; out: level.
void embrasure(Builder &b, V3 at, V3 out, float w, float h)
{
	const V3 right = cross(kUp, out), up = kUp - out * 0.24f;
	const Tint was = b.tint;
	b.tint = kOlivePale;
	b.plaque(at, right, up, w + 0.9f, h + 0.7f, 0.3f, 0.1f);
	b.tint = kSlit;
	b.plaque(at + out * 0.29f, right, up, w, h, 0.05f);
	b.tint = was;
}

void overlordBunker(Builder &b)
{
	b.plates = 1.6f;
	b.on("TURRET", "BUNKER01");
	const Line plan = { { 8.7f, -9.6f }, { 8.7f, 9.6f }, { -1.6f, 9.6f }, { -8.7f, 4.5f }, { -8.7f, -4.5f }, { -1.6f, -9.6f } };
	overlordFoot(b, plan, 4.2f);
	b.use(kOlive, true);
	embrasure(b, { 8.2f, 6.9f, 1.75f }, kFore, 2.6f, 1.15f);
	embrasure(b, { 3.5f, 9.1f, 1.75f }, kLeft, 7.0f, 1.15f);
	embrasure(b, { -4.9f, 6.65f, 1.75f }, unit({ -5.1f, 7.1f, 0.0f }), 5.4f, 1.15f);
	b.use(kOlive);
	embrasure(b, { -8.2f, 0.0f, 1.75f }, kAft, 5.6f, 1.15f);
	// The prow: a snout of bare steel to push things aside.
	b.use({ 0.45f, 0.40f, 0.33f, 0.45f, 0.4f, Painted, 0.0f, 0.0f, 0.0f, 0.0f, 0.35f });
	b.block({ { { 7.4f, -4.5f, 0.3f }, { 7.4f, 4.5f, 0.3f }, { 7.4f, 3.6f, 4.4f }, { 7.4f, -3.6f, 4.4f } }, { { 11.4f, -4.0f, 2.5f }, { 11.4f, 4.0f, 2.5f }, { 11.4f, 3.7f, 3.3f }, { 11.4f, -3.7f, 3.3f } }, { { 11.9f, -3.8f, 2.7f }, { 11.9f, 3.8f, 2.7f }, { 11.9f, 3.65f, 3.05f }, { 11.9f, -3.65f, 3.05f } } });
	const V3 down = unit({ 1.1f, 0.0f, 4.0f });
	bolts(b, { { 10.6f, 2.7f, 3.55f }, { 10.6f, -2.7f, 3.55f }, { 8.4f, 2.7f, 4.12f }, { 8.4f, -2.7f, 4.12f } }, down, 0.34f);
	slots(b, { 9.4f, 0.0f, 3.86f }, kLeft, { -4.0f, 0.0f, 1.1f }, 3, 1.1f, 0.5f, 1.5f);
	// On the roof a frame, plates, and the cupola with its four windows.
	b.use(kTanPlate);
	b.plate({ { -5.1f, -4.5f }, { 7.1f, -4.5f }, { 7.1f, 4.5f }, { -5.1f, 4.5f } }, 4.1f, 4.55f, 0.2f);
	b.use(kTanPlate, true);
	b.box(0.1f, 3.4f, 5.0f, 8.1f, 4.1f, 4.4f, 0.12f);
	bolts(b, { { 4.6f, 7.4f, 4.2f }, { 4.6f, 5.4f, 4.2f }, { -1.2f, 5.6f, 4.2f }, { 0.7f, 7.5f, 4.4f }, { 2.8f, 7.5f, 4.4f } }, kUp);
	b.use(kTeam); // the team's round the cupola's foot
	b.plate({ { -4.2f, -3.75f }, { 6.5f, -3.75f }, { 6.5f, 3.75f }, { -4.2f, 3.75f } }, 4.5f, 4.95f, 0.14f);
	b.use(kOlive);
	b.block({ { { -3.8f, -3.35f, 4.9f }, { 6.1f, -3.35f, 4.9f }, { 6.1f, 3.35f, 4.9f }, { -3.8f, 3.35f, 4.9f } }, { { -2.3f, -2.5f, 6.5f }, { 4.6f, -2.5f, 6.5f }, { 4.6f, 2.5f, 6.5f }, { -2.3f, 2.5f, 6.5f } }, { { -2.0f, -2.2f, 6.75f }, { 4.3f, -2.2f, 6.75f }, { 4.3f, 2.2f, 6.75f }, { -2.0f, 2.2f, 6.75f } } });
	b.plate({ { -0.9f, -1.5f }, { 3.4f, -1.5f }, { 3.4f, 1.5f }, { -0.9f, 1.5f } }, 6.7f, 7.0f, 0.12f);
	bolts(b, { { -0.4f, 1.0f, 7.0f }, { 2.9f, 1.0f, 7.0f }, { -0.4f, -1.0f, 7.0f }, { 2.9f, -1.0f, 7.0f } }, kUp, 0.24f);
	slit(b, { 5.35f, 0.0f, 5.75f }, kOnFront, { -1.5f, 0.0f, 1.6f }, 2.8f, 0.75f, 0.3f);
	slit(b, { -3.05f, 0.0f, 5.75f }, kOnBack, { 1.5f, 0.0f, 1.6f }, 2.8f, 0.75f, 0.3f);
	b.use(kOlive, true);
	slit(b, { 1.15f, 2.92f, 5.75f }, kOnLeft, { 0.0f, -0.85f, 1.6f }, 4.2f, 0.75f, 0.3f);
	b.use(kOlive);
	slots(b, { -6.4f, 0.0f, 4.2f }, kLeft, kAft, 5, 1.35f, 0.5f, 1.4f);
}

void overlordGattling(Builder &b)
{
	b.plates = 1.6f;
	b.on("HULLFOOT", "GATTLING01");
	overlordFoot(b, { { 8.0f, -3.6f }, { 8.0f, 3.6f }, { -7.6f, 3.6f }, { -7.6f, -3.6f } }, 2.6f);
	b.use(kOlive, true);
	embrasure(b, { 4.6f, 3.0f, 1.1f }, kLeft, 3.6f, 0.8f);
	embrasure(b, { -2.6f, 3.0f, 1.1f }, kLeft, 4.4f, 0.8f);
	b.use(kOlive);
	embrasure(b, { 7.4f, 0.0f, 1.1f }, kFore, 3.6f, 0.8f);
	embrasure(b, { -7.0f, 0.0f, 1.1f }, kAft, 3.6f, 0.8f);
	b.use(kTanPlate);
	b.plate({ { -6.1f, -2.1f }, { -2.4f, -2.1f }, { -2.4f, 2.1f }, { -6.1f, 2.1f } }, 2.55f, 2.95f, 0.14f);
	slots(b, { -4.2f, 0.0f, 2.95f }, kLeft, kAft, 2, 1.4f, 0.5f, 2.2f);
	b.use(kOlive);
	bolts(b, { { -1.5f, 1.6f, 2.6f }, { -1.5f, -1.6f, 2.6f } }, kUp);
	b.turned({ 3.6f, 0.0f, 2.5f }, { 3.6f, 0.0f, 3.0f }, { { 0.0f, 2.2f }, { 0.7f, 2.2f }, { 1.0f, 1.9f } }, 20);

	b.on("TURRET", "TURRET01"); // an arm leaning back
	b.use(kOlive);
	b.slab({ { 3.2f, 0.6f }, { 6.2f, 0.6f }, { 5.9f, 2.9f }, { 1.2f, 9.2f }, { -0.6f, 9.0f }, { -1.0f, 7.8f } }, -1.05f, 1.05f, 0.2f);
	b.use(kTanPlate);
	b.plaque({ 4.0f, 0.0f, 5.45f }, kOnFront, { -4.7f, 0.0f, 6.3f }, 1.5f, 3.6f, 0.2f, 0.08f);
	b.use(kMudguard, true);
	b.turned({ 0.3f, 1.0f, 7.8f }, { 0.3f, 1.5f, 7.8f }, { { 0.0f, 1.15f }, { 0.8f, 1.15f }, { 1.0f, 0.9f } }, 16);

	b.on("BODIES", "TURRETEL|TURRET01"); // the two drums, their axle, boxes of rounds outside
	b.use(kGunmetal);
	b.rod({ 0.9f, -4.5f, 7.8f }, { 0.9f, 4.5f, 7.8f }, 0.6f, 12);
	b.use(kGunGrey, true);
	b.turned({ 0.4f, 3.12f, 7.8f }, { 4.4f, 3.12f, 7.8f }, { { 0.0f, 1.0f }, { 0.0f, 1.45f }, { 0.05f, 1.6f }, { 0.78f, 1.6f }, { 0.79f, 1.78f }, { 0.97f, 1.78f }, { 1.0f, 1.7f }, { 1.0f, 1.0f } }, 20, false);
	b.use(kGrille, true);
	b.turned({ 0.4f, 3.12f, 7.8f }, { 4.4f, 3.12f, 7.8f }, { { 0.99f, 1.05f }, { 0.99f, 0.0f } }, 20, false);
	b.turned({ 4.4f, 3.12f, 7.8f }, { 0.4f, 3.12f, 7.8f }, { { 0.98f, 1.05f }, { 0.98f, 0.0f } }, 20, false);
	b.use(kBore, true);
	b.plaque({ 1.9f, 3.9f, 9.18f }, kOnTop, { 0.0f, 0.86f, -0.5f }, 1.5f, 0.8f, 0.12f);
	b.plaque({ 2.0f, 4.6f, 7.2f }, kOnLeft, { 0.0f, 0.35f, 1.0f }, 2.2f, 0.5f, 0.25f);
	b.use(kTanBox, true);
	b.box(0.2f, 4.3f, 1.9f, 5.7f, 3.7f, 6.75f, 0.22f);
	b.box(0.05f, 4.45f, 1.8f, 5.85f, 5.9f, 6.35f, 0.1f);
	b.use({ 0.42f, 0.34f, 0.21f, 0.6f, 0.0f, Smooth }, true);
	for (float s : { -1.0f, 1.0f })
		b.plaque({ 2.25f, 5.7f, 4.85f }, { -1.0f, 0.0f, s * 0.75f }, { s * 0.75f, 0.0f, 1.0f }, 2.5f, 0.32f, 0.14f, 0.04f);

	b.on("BARREL1", "BARREL01"); // six barrels each, in the team's collar
	const int first = b.part;
	b.on("BARREL2", "BARREL02");
	const std::vector<Stamp> two = { { first, { 0.0f, 3.12f, 7.8f } }, { b.part, { 0.0f, -3.15f, 7.8f }, true } };
	b.stamps = two;
	b.tint = kGunGrey;
	{
		Ring places;
		for (int i = 0; i < 6; ++i)
			places.push_back({ 0.0f, 0.93f * std::cos(1.0471976f * static_cast<float>(i)), 0.93f * std::sin(1.0471976f * static_cast<float>(i)) });
		const Many many(b, places);
		b.turned({ 4.2f, 0.0f, 0.0f }, { 12.1f, 0.0f, 0.0f }, { { 0.0f, 0.36f }, { 0.96f, 0.32f }, { 1.0f, 0.28f }, { 1.0f, 0.17f } }, 9, false);
		b.tint = kBore;
		b.turned({ 4.2f, 0.0f, 0.0f }, { 12.1f, 0.0f, 0.0f }, { { 1.0f, 0.18f }, { 0.995f, 0.0f } }, 9, false);
	}
	b.tint = kGunmetal;
	b.turned({ 4.2f, 0.0f, 0.0f }, { 11.2f, 0.0f, 0.0f }, { { 0.0f, 0.5f }, { 0.9f, 0.4f }, { 1.0f, 0.2f } }, 10);
	b.tint = kTeam;
	b.turned({ 9.3f, 0.0f, 0.0f }, { 10.4f, 0.0f, 0.0f }, { { 0.0f, 0.55f }, { 0.0f, 1.3f }, { 0.1f, 1.42f }, { 0.9f, 1.42f }, { 1.0f, 1.3f }, { 1.0f, 0.55f } }, 18, false);
}

void overlordSpeaker(Builder &b)
{
	b.plates = 1.6f;
	b.on("TURRET", "SPEAKER01");
	overlordFoot(b, { { 8.2f, -8.9f }, { 8.2f, 8.9f }, { -0.2f, 8.9f }, { -0.2f, -8.9f } }, 3.8f);
	b.use(kOlive, true);
	embrasure(b, { 7.65f, 3.6f, 1.6f }, kFore, 5.4f, 1.1f);
	embrasure(b, { 4.0f, 8.35f, 1.6f }, kLeft, 5.0f, 1.1f);
	embrasure(b, { 0.35f, 6.2f, 1.6f }, kAft, 2.0f, 0.9f);
	b.box(1.6f, 6.7f, 3.9f, 7.4f, 3.7f, 4.1f, 0.14f);
	b.tint = kBore;
	b.plaque({ 4.1f, 4.9f, 4.1f }, kOnTop, kLeft, 3.6f, 0.75f, 0.06f);
	b.plaque({ 5.6f, 1.4f, 3.8f }, kOnTop, kLeft, 1.1f, 0.95f, 0.06f);
	bolts(b, { { 6.0f, 6.7f, 4.1f }, { 2.3f, 6.7f, 4.1f } }, kUp);
	speakerTower(b, {}, false);
}

// ---- the Gattling tank: an open tub of tan plates on a low hull ---------------------------------

void gattlingTank(Builder &b)
{
	const bool gone = b.wear == Burnt;
	b.plates = 1.4f;
	if (gone)
		wreck(b, { 0.9f, -3.0f, 1.0f, { -5.8f, 0.0f, 9.8f }, 0.0f, 0.0f, {} });
	b.on("HULL", "CHASSIS");
	b.use(kOlive);
	b.slab({ { -12.6f, 1.6f }, { 9.6f, 1.6f }, { 13.2f, 3.6f }, { 13.2f, 6.2f }, { -13.6f, 6.2f }, { -13.6f, 3.4f } }, -5.6f, 5.6f, 0.25f);
	// The nose: a box with rows of louvres, a star between them.
	b.slab({ { 8.0f, 3.9f }, { 14.2f, 3.9f }, { 14.4f, 4.3f }, { 14.4f, 6.0f }, { 13.9f, 6.5f }, { 8.0f, 7.6f } }, -4.35f, 4.35f, 0.24f);
	const V3 nose = unit({ -5.9f, 0.0f, 1.1f });
	b.plaque({ 11.2f, 0.0f, 7.02f }, kLeft, nose, 3.3f, 4.5f, 0.2f, 0.09f);
	redStar(b, { 11.6f, 0.0f, 7.14f }, kLeft * -1.0f, nose * -1.0f, 1.45f);
	b.use(kOlivePale, true);
	b.louvre({ 11.1f, 3.15f, 7.03f }, kRight, nose * -1.0f, 1.2f, 4.7f, 7, 0.26f);
	b.use(kGrille);
	b.plaque({ 14.4f, 0.0f, 4.9f }, kOnFront, kUp, 3.6f, 0.5f, 0.08f);
	b.use(kGunmetal, true);
	b.turned({ 14.1f, 3.6f, 4.95f }, { 14.75f, 3.6f, 4.95f }, { { 0.0f, 0.75f }, { 1.0f, 0.7f }, { 1.0f, 0.56f }, { 0.7f, 0.5f } }, 14, false);
	b.use(kLamp, true);
	b.turned({ 14.1f, 3.6f, 4.95f }, { 14.75f, 3.6f, 4.95f }, { { 0.75f, 0.54f }, { 1.0f, 0.3f }, { 1.0f, 0.0f } }, 14, false);
	// The driver's cab, two black windows under its brow, a cap on the lid.
	b.use(kOlive);
	b.block({ { { -1.0f, -4.3f, 6.0f }, { 8.6f, -4.3f, 6.0f }, { 8.6f, 4.3f, 6.0f }, { -1.0f, 4.3f, 6.0f } }, { { -1.0f, -4.2f, 7.2f }, { 8.4f, -4.2f, 7.2f }, { 8.4f, 4.2f, 7.2f }, { -1.0f, 4.2f, 7.2f } }, { { -1.0f, -3.25f, 9.0f }, { 7.2f, -3.25f, 9.0f }, { 7.2f, 3.25f, 9.0f }, { -1.0f, 3.25f, 9.0f } }, { { -1.0f, -3.0f, 9.2f }, { 6.9f, -3.0f, 9.2f }, { 6.9f, 3.0f, 9.2f }, { -1.0f, 3.0f, 9.2f } } });
	b.plate({ { 0.0f, -2.4f }, { 6.6f, -2.4f }, { 6.6f, 2.4f }, { 0.0f, 2.4f } }, 9.1f, 9.5f, 0.16f);
	cap(b, { 3.2f, 0.3f, 9.45f }, 1.45f, 0.4f);
	bolts(b, { { 6.0f, 1.8f, 9.5f }, { 6.0f, -1.8f, 9.5f }, { 0.6f, 1.8f, 9.5f }, { 0.6f, -1.8f, 9.5f } }, kUp, 0.26f);
	b.use(kOlive, true);
	slit(b, { 7.85f, 1.75f, 8.05f }, kOnFront, { -1.2f, 0.0f, 1.8f }, 2.7f, 0.85f, 0.25f);
	b.use(kOlive, true);
	b.plaque({ 4.5f, 3.78f, 8.05f }, kOnLeft, { 0.0f, -0.95f, 1.8f }, 4.3f, 1.35f, 0.24f, 0.1f);
	// The platform the tub stands on, with black openings in its flanks.
	b.use(kOlive);
	b.block({ { { -14.0f, -5.9f, 6.2f }, { 0.4f, -5.9f, 6.2f }, { 0.4f, 5.9f, 6.2f }, { -14.0f, 5.9f, 6.2f } }, { { -13.9f, -5.9f, 6.9f }, { 0.2f, -5.9f, 6.9f }, { 0.2f, 5.9f, 6.9f }, { -13.9f, 5.9f, 6.9f } }, { { -12.7f, -4.9f, 9.4f }, { -1.0f, -4.9f, 9.4f }, { -1.0f, 4.9f, 9.4f }, { -12.7f, 4.9f, 9.4f } }, { { -12.4f, -4.6f, 9.7f }, { -1.3f, -4.6f, 9.7f }, { -1.3f, 4.6f, 9.7f }, { -12.4f, 4.6f, 9.7f } } });
	b.use(kOlive, true);
	slit(b, { -7.2f, 5.42f, 8.1f }, kOnLeft, { 0.0f, -0.4f, 1.0f }, 4.0f, 1.0f, 0.35f);
	turretRing(b, { -5.8f, 0.0f, 9.65f }, 4.6f);
	// Guards in plates; the team's wedges run up to them from the nose.
	b.use(kOlive, true);
	const float seam[4] = { 7.9f, 0.6f, -6.7f, -13.7f };
	for (int i = 0; i < 3; ++i)
	{
		b.box(seam[i + 1] + 0.05f, seam[i] - 0.05f, 4.4f, 9.25f, 6.15f, 6.75f, 0.16f);
		bolts(b, { { seam[i] - 0.8f, 8.4f, 6.75f }, { seam[i] - 0.8f, 6.7f, 6.75f }, { seam[i + 1] + 0.8f, 8.4f, 6.75f } }, kUp);
	}
	b.box(1.6f, 4.9f, 6.9f, 8.8f, 6.65f, 7.0f, 0.12f);
	b.box(-5.4f, -1.6f, 6.9f, 8.8f, 6.65f, 7.0f, 0.12f);
	b.use(kTeam, true);
	b.plate({ { 7.9f, 4.4f }, { 11.4f, 4.4f }, { 8.8f, 9.25f }, { 7.9f, 9.25f } }, 6.1f, 6.95f, 0.14f);
	b.use(kOlive); // the stern
	b.slab({ { -14.3f, 3.6f }, { -13.4f, 3.0f }, { -13.4f, 6.3f }, { -14.3f, 6.1f } }, -5.5f, 5.5f, 0.18f);
	b.use(kGunmetal);
	b.louvre({ -14.3f, 0.0f, 4.9f }, kOnBack, kUp, 5.0f, 1.3f, 3, 0.25f);
	b.use(kWheelRing, true);
	b.turned({ -14.2f, 4.1f, 4.9f }, { -14.65f, 4.1f, 4.9f }, { { 0.0f, 0.85f }, { 0.9f, 0.8f }, { 1.0f, 0.55f }, { 0.7f, 0.5f } }, 14, false);
	b.use(kRed, true);
	b.turned({ -14.2f, 4.1f, 4.9f }, { -14.65f, 4.1f, 4.9f }, { { 0.7f, 0.55f }, { 0.95f, 0.3f }, { 0.95f, 0.0f } }, 14, false);
	b.smokes({ -14.3f, 0.0f, 5.0f }, 2.0f);

	wheels(b, { { 7.4f, 2.0f }, { 2.45f, 2.0f }, { -2.5f, 2.0f }, { -7.45f, 2.0f } }, 9.35f, 1.7f, 1.4f, 14);
	wheels(b, { { 11.6f, 3.95f }, { -11.4f, 3.95f } }, 9.35f, 1.6f, 1.4f, 14);
	runningGear(b, { 11.6f, 3.95f }, { -11.4f, 3.95f }, 1.98f, 7.4f, -7.45f, 2.0f, 5.95f, 9.5f, 0.32f);

	b.hidden = gone;
	b.on("TURRET", "TURRET01");
	const V3 middle = { -5.8f, 0.0f, 0.0f };
	b.use(kGunmetal);
	b.turned(middle + kUp * 9.6f, middle + kUp * 10.3f, { { 0.0f, 4.7f }, { 1.0f, 4.7f } }, 24);
	// Eight plates bolted into a tub, a corner to the front; the hinder ones carry a broad rim.
	auto corner = [&](int i, float r, float z) { const float a = 0.7853982f * static_cast<float>(i); return middle + V3{ r * std::cos(a), r * std::sin(a), z }; };
	b.use(kTanPlate);
	const float r0 = 5.75f, r1 = 6.2f, foot = 10.0f;
	{
		++b.shape;
		Ring floor;
		for (int i = 0; i < 8; ++i)
			floor.push_back(corner(i, r0 - 0.4f, foot + 0.7f));
		b.face(floor);
	}
	for (int i = 0; i < 8; ++i)
	{
		// how high each of its ends stands: low in front of the gun, higher round the back
		const float za = i == 0 ? 12.7f : 14.2f, zb = i == 7 ? 12.7f : 14.2f;
		const float inner = i >= 2 && i < 6 ? 2.0f : 0.55f;
		auto end = [&](int k, float top) {
			const V3 lo = corner(k, r0, foot), hi = corner(k, r1 - (14.2f - top) * 0.1f, top), mid = corner(k, 0.0f, 0.0f);
			auto in = [&](V3 p, float by) { const V3 d = { p.x - mid.x, p.y - mid.y, 0.0f }; return p - unit(d) * by; };
			return Ring{ lo, hi, in(hi, inner), in({ hi.x, hi.y, top - 0.5f }, inner), in({ lo.x, lo.y, top - 0.55f }, 0.55f), in(lo, 0.55f) };
		};
		b.block({ end(i, za), end((i + 1) % 8, zb) });
		const V3 c0 = corner(i, r0, 0.0f), c1 = corner((i + 1) % 8, r0, 0.0f), way = unit(c1 - c0), out = unit(cross(way, kUp));
		const V3 m = (c0 + c1) * 0.5f + out * 0.2f;
		bolts(b, { m - way * 1.55f + kUp * (foot + 0.75f), m + way * 1.55f + kUp * (foot + 0.75f), m - way * 1.55f + kUp * 13.0f + out * 0.14f, m + way * 1.55f + kUp * (i == 7 ? 12.2f : 13.0f) + out * 0.14f }, out, 0.3f);
	}
	b.use(kGrille); // the joints between the plates
	for (int i = 0; i < 8; ++i)
		b.rod(corner(i, r0 + 0.02f, foot + 0.1f), corner(i, i == 0 ? r1 - 0.13f : r1 + 0.02f, i == 0 ? 12.6f : 14.1f), 0.13f, 5);
	b.use(kMudguard); // rounds in clips on its flanks
	for (int side : { 1, 5 })
	{
		const V3 c0 = corner(side, r0, 0.0f), c1 = corner(side + 1, r0, 0.0f), way = unit(c1 - c0), out = unit(cross(way, kUp));
		const Many many(b, row((c0 + c1) * 0.5f + out * 0.2f + kUp * 11.4f, way * 0.85f, 3));
		b.plaque({ 0.0f, 0.0f, 0.0f }, way, kUp, 0.62f, 1.1f, 0.35f, 0.1f);
	}
	b.use(kTanPlate, true); // stubs of plate beside the gun
	b.box(-2.9f, -2.1f, 3.6f, 4.0f, 13.0f, 16.2f, 0.12f);
	b.use(kOlive); // the gunner's seat and the mount
	b.box(-9.0f, -6.6f, -1.5f, 1.5f, 10.6f, 12.3f, 0.3f);
	b.turned({ -3.9f, 0.0f, 10.5f }, { -3.9f, 0.0f, 13.6f }, { { 0.0f, 2.4f }, { 0.2f, 2.2f }, { 0.25f, 1.5f }, { 1.0f, 1.3f } }, 16);
	b.use(kOlivePale, true);
	b.slab({ { -5.0f, 12.6f }, { -2.8f, 12.6f }, { -3.2f, 18.0f }, { -3.5f, 18.4f }, { -4.2f, 18.4f }, { -4.5f, 18.0f } }, 2.15f, 2.75f, 0.14f);
	b.box(-4.9f, -2.9f, 1.0f, 2.7f, 12.4f, 13.3f, 0.14f);
	bolts(b, { { -3.85f, 2.75f, 17.65f } }, kLeft, 0.5f);
	b.use(kTeam); // the team's rail round the back
	tube(b, { { -6.6f, 5.4f, 11.25f }, { -13.6f, 5.0f, 11.25f }, { -14.7f, 4.0f, 11.25f }, { -14.7f, -4.0f, 11.25f }, { -13.6f, -5.0f, 11.25f }, { -6.6f, -5.4f, 11.25f } }, 0.62f, 8);
	b.use(kGunmetal, true);
	b.box(-11.6f, -11.1f, 2.0f, 5.0f, 11.0f, 11.5f, 0.06f);

	b.on("GUNBOX", "TURRETEL01|TURRET01");
	b.use(kOlive);
	b.slab({ { -4.9f, 15.7f }, { -1.5f, 15.7f }, { -1.5f, 19.7f }, { -3.9f, 19.7f }, { -5.8f, 18.0f }, { -5.8f, 16.6f } }, -2.1f, 2.1f, 0.22f);
	b.use(kOlive, true);
	bolts(b, { { -2.1f, 2.1f, 19.1f }, { -2.1f, 2.1f, 16.3f }, { -4.6f, 2.1f, 16.3f } }, kLeft, 0.3f);
	bolts(b, { { -2.1f, 1.5f, 19.7f }, { -3.5f, 1.5f, 19.7f } }, kUp, 0.3f);
	b.use(kTeam);
	b.box(-7.3f, -4.7f, -1.15f, 1.15f, 16.0f, 18.9f, 0.24f);

	const V3 a = { -1.6f, 0.1f, 17.65f }, m = { 10.9f, 0.1f, 17.65f };
	auto along = [](float x) { return (x + 1.6f) / 12.5f; };
	b.on("BARREL", "BARREL01");
	b.use({ 0.40f, 0.43f, 0.46f, 0.32f, 0.7f });
	b.turned(a, m, { { 0.0f, 1.85f }, { along(-1.3f), 1.98f }, { along(1.6f), 1.98f }, { along(1.65f), 1.75f }, { along(2.0f), 1.75f }, { along(2.05f), 1.98f }, { along(2.6f), 1.98f }, { along(2.8f), 1.8f }, { along(2.8f), 0.0f } }, 20, false);
	b.turned(a, m, { { along(8.9f), 0.8f }, { along(8.9f), 1.8f }, { along(9.05f), 1.95f }, { along(9.75f), 1.95f }, { along(9.9f), 1.8f }, { along(9.9f), 0.8f } }, 18, false);
	b.use(kGunGrey);
	{
		Ring places;
		for (int i = 0; i < 6; ++i)
			places.push_back({ 0.0f, 1.2f * std::cos(1.0471976f * (static_cast<float>(i) + 0.5f)), 1.2f * std::sin(1.0471976f * (static_cast<float>(i) + 0.5f)) });
		const Many many(b, places);
		b.turned(a, m, { { along(2.7f), 0.46f }, { along(10.4f), 0.42f }, { along(10.45f), 0.52f }, { 1.0f, 0.5f }, { 1.0f, 0.26f } }, 10, false);
		b.tint = kBore;
		b.turned(a, m, { { 1.0f, 0.27f }, { 0.99f, 0.0f } }, 10, false);
	}
	b.use(kGunmetal);
	b.turned(a, m, { { along(2.7f), 0.5f }, { along(9.2f), 0.45f }, { along(9.9f), 0.6f }, { along(9.95f), 0.0f } }, 10, false);
	b.hidden = false;
}

// ---- the Dragon tank: a flame thrower in a hexagonal cab, among its drums of fuel ----------------

// A drum of fuel along x from its middle: weathered steel with straps, a band of black and yellow.
void fuelDrum(Builder &b, V3 at, V3 to, float r, int sides)
{
	b.tint = kDrumSteel;
	b.tint.rust = 0.35f;
	b.turned(at, to, { { 0.0f, r * 0.55f }, { 0.0f, r * 0.86f }, { 0.03f, r }, { 0.07f, r }, { 0.08f, r * 0.94f }, { 0.12f, r * 0.94f } }, sides, false);
	b.turned(at, to, { { 0.27f, r * 0.94f }, { 0.52f, r * 0.94f }, { 0.53f, r }, { 0.57f, r }, { 0.58f, r * 0.94f }, { 0.86f, r * 0.94f } }, sides, false);
	b.tint = kHazard;
	b.turned(at, to, { { 0.11f, r * 0.94f }, { 0.115f, r * 0.99f }, { 0.275f, r * 0.99f }, { 0.28f, r * 0.94f } }, sides, false);
	b.tint = kOliveDeep;
	b.turned(at, to, { { 0.85f, r * 0.94f }, { 0.86f, r * 1.01f }, { 0.96f, r * 1.01f }, { 1.0f, r * 0.86f }, { 1.0f, r * 0.7f }, { 0.96f, r * 0.62f }, { 0.96f, 0.0f } }, sides, false);
	b.tint = kGunmetal;
	b.turned(at, to, { { 0.03f, 0.0f }, { 0.03f, r * 0.56f }, { 0.0f, r * 0.56f } }, sides, false);
	b.turned(at + unit(at - to) * 0.35f, to, { { 0.0f, 0.0f }, { 0.0f, r * 0.2f }, { 0.06f, r * 0.2f } }, 8, false);
}

void dragonTank(Builder &b)
{
	const bool gone = b.wear == Burnt;
	b.plates = 1.5f;
	if (gone)
		wreck(b, { 0.7f, 3.0f, 1.5f, { 3.6f, 0.0f, 9.6f }, 0.0f, 0.0f, {} });
	b.on("HULL", "CHASSIS");
	b.use(kOlive);
	b.slab({ { -9.6f, 1.0f }, { 9.2f, 1.0f }, { 11.4f, 2.6f }, { 9.9f, 5.2f }, { -9.9f, 5.2f }, { -10.4f, 2.4f } }, -7.0f, 7.0f, 0.22f);
	// The casemate, all its sides leaning, a red star on three of them.
	b.block({ { { 0.2f, -7.0f, 4.9f }, { 10.0f, -7.0f, 4.9f }, { 10.0f, 7.0f, 4.9f }, { 0.2f, 7.0f, 4.9f } }, { { 0.3f, -6.95f, 5.3f }, { 9.8f, -6.95f, 5.3f }, { 9.8f, 6.95f, 5.3f }, { 0.3f, 6.95f, 5.3f } }, { { 0.5f, -6.15f, 7.6f }, { 8.7f, -6.15f, 7.6f }, { 8.7f, 6.15f, 7.6f }, { 0.5f, 6.15f, 7.6f } }, { { 0.8f, -5.8f, 7.9f }, { 8.4f, -5.8f, 7.9f }, { 8.4f, 5.8f, 7.9f }, { 0.8f, 5.8f, 7.9f } } });
	const V3 bow = { -1.1f, 0.0f, 2.3f }, flank = { 0.0f, -0.8f, 2.3f };
	b.plaque({ 9.25f, 0.0f, 6.45f }, kOnFront, bow, 9.6f, 1.75f, 0.2f, 0.1f);
	redStar(b, { 9.4f, 0.0f, 6.45f }, kOnFront, bow, 1.6f);
	b.use(kOlive, true);
	b.plaque({ 4.6f, 6.55f, 6.45f }, kOnLeft, flank, 6.6f, 1.75f, 0.2f, 0.1f);
	redStar(b, { 4.6f, 6.72f, 6.45f }, kOnLeft, flank, 1.6f);
	bolts(b, { { 7.4f, 6.72f, 6.5f }, { 1.8f, 6.72f, 6.5f } }, unit({ 0.0f, 2.3f, 0.8f }), 0.24f);
	b.box(6.9f, 8.0f, 3.2f, 5.4f, 7.8f, 8.15f, 0.12f);
	b.box(1.2f, 2.9f, 4.6f, 5.6f, 7.8f, 8.15f, 0.1f);
	// What the cab turns on: six-sided, the team's round its top.
	auto six = [](float z, float r) { Ring g; for (int i = 0; i < 6; ++i) { const float a = 1.0471976f * (static_cast<float>(i) + 0.5f); g.push_back({ 3.55f + r * 0.93f * std::cos(a), r * std::sin(a), z }); } return g; };
	b.use(kOlive);
	b.block({ six(7.7f, 5.55f), six(8.0f, 5.5f), six(9.5f, 4.85f) }, true, true);
	b.use(kTeam);
	b.loft({ six(9.2f, 4.95f), six(9.3f, 5.15f), six(9.95f, 4.95f), six(10.1f, 4.7f), six(10.1f, 3.6f) }, false, false);
	turretRing(b, { 3.55f, 0.0f, 9.75f }, 3.4f);
	// Guards behind, hollowed for boxes, the team's lids on them.
	b.use(kOlive, true);
	b.box(-8.0f, 2.3f, 7.0f, 11.0f, 4.05f, 5.1f, 0.18f);
	b.tint = kOlivePale;
	b.frame(-4.5f, -1.7f, 7.8f, 9.6f, 5.05f, 0.22f, 0.22f);
	b.tint = kOliveDeep;
	b.plaque({ -3.1f, 8.7f, 5.08f }, kOnTop, kLeft, 2.4f, 1.4f, 0.06f);
	b.tint = kOlive;
	bolts(b, { { 1.4f, 10.2f, 5.1f }, { 1.4f, 7.8f, 5.1f }, { -0.7f, 10.2f, 5.1f } }, kUp, 0.26f);
	b.use(kTeam, true);
	b.box(-7.5f, -5.1f, 7.2f, 10.2f, 5.0f, 5.55f, 0.16f);
	b.use(kGunmetal, true);
	b.rod({ -6.3f, 7.8f, 5.75f }, { -6.3f, 9.6f, 5.75f }, 0.17f);
	b.use(kOlive, true); // front guards
	b.box(6.6f, 10.6f, 6.9f, 7.5f, 3.9f, 4.7f, 0.12f);

	// Three large drums lying on the back, four small ones hung over the bow.
	b.use(kOliveDeep);
	b.box(-9.8f, -0.4f, -6.6f, 6.6f, 4.9f, 5.35f, 0.1f);
	b.use(kOlive, true);
	b.box(-3.4f, -2.8f, 5.9f, 6.6f, 5.2f, 7.4f, 0.12f);
	b.box(-8.9f, -8.3f, 5.9f, 6.6f, 5.2f, 7.4f, 0.12f);
	b.use(kDrumSteel, true);
	fuelDrum(b, { -1.8f, 3.15f, 7.0f }, { -9.7f, 3.15f, 7.0f }, 2.95f, 16);
	b.use(kDrumSteel);
	b.hidden = gone;
	fuelDrum(b, { -2.4f, 0.0f, 11.6f }, { -10.5f, 0.0f, 11.6f }, 2.95f, 16);
	b.use(kGunmetal); // a hose from it to the cab
	tube(b, { { -2.4f, 0.0f, 11.6f }, { -1.4f, 0.0f, 11.6f }, { -0.9f, 0.0f, 10.8f }, { -0.7f, 0.0f, 9.0f } }, 0.4f, 7);
	b.hidden = false;
	b.use(kDrumSteel);
	{
		const Many many(b, row({}, kLeft * 2.78f, gone ? 3 : 4));
		fuelDrum(b, { 11.7f, 0.0f, 6.0f }, { 13.7f, 0.0f, 2.35f }, 1.35f, 12);
	}
	b.use(kGunmetal);
	b.box(10.6f, 11.3f, -5.4f, 5.4f, 3.6f, 4.2f, 0.12f);
	b.use(kRed, true);
	b.plaque({ -10.2f, 5.9f, 3.9f }, kOnBack, kUp, 1.0f, 0.6f, 0.3f, 0.06f);
	b.use(kGunmetal, true);
	b.turned({ -9.6f, 6.3f, 5.6f }, { -11.0f, 6.3f, 5.9f }, { { 0.0f, 0.42f }, { 0.7f, 0.42f }, { 0.72f, 0.55f }, { 1.0f, 0.55f }, { 1.0f, 0.36f }, { 0.6f, 0.3f } }, 10, false);
	b.smokes({ -11.0f, 6.3f, 5.9f }, 1.6f);
	b.smokes({ -11.0f, -6.3f, 5.9f }, 1.6f);

	wheels(b, { { 7.2f, 1.35f }, { 4.4f, 1.35f }, { 1.6f, 1.35f }, { -1.2f, 1.35f }, { -4.0f, 1.35f }, { -6.8f, 1.35f } }, 10.75f, 1.08f, 1.3f);
	wheels(b, { { 9.25f, 2.55f }, { -9.25f, 2.55f } }, 10.75f, 1.0f, 1.3f);
	runningGear(b, { 9.3f, 2.55f }, { -9.3f, 2.55f }, 1.36f, 7.2f, -6.8f, 1.35f, 7.2f, 10.9f, 0.27f);

	b.hidden = gone;
	b.on("TURRET", "TURRET");
	b.use(kOlive);
	b.block({ six(10.0f, 4.35f), six(11.6f, 4.0f), six(11.9f, 3.7f) });
	for (int i = 0; i < 6; ++i) // windows all round
	{
		const float a = 1.0471976f * static_cast<float>(i) + 1.0471976f;
		const V3 out = unit({ std::cos(a) / 0.93f, std::sin(a), 0.0f }), at = { 3.55f + 3.62f * 0.93f * std::cos(a), 3.62f * std::sin(a), 10.8f };
		b.tint = kOlivePale;
		b.plaque(at, cross(kUp, out), kUp - out * 0.19f, 3.3f, 1.15f, 0.2f, 0.07f);
		b.tint = { 0.24f, 0.30f, 0.20f, 0.12f };
		b.plaque(at + out * 0.18f, cross(kUp, out), kUp - out * 0.19f, 2.7f, 0.66f, 0.05f);
		b.tint = kOlivePale;
		b.plaque(at + out * 0.18f, cross(kUp, out), kUp - out * 0.19f, 0.24f, 0.8f, 0.14f);
	}
	b.use(kOlive);
	b.plate({ { 1.5f, -2.0f }, { 5.8f, -2.0f }, { 5.8f, 2.0f }, { 1.5f, 2.0f } }, 11.8f, 12.3f, 0.16f, 0.25f);
	b.use(kTeam, true); // the fork that holds the thrower
	b.slab({ { 2.4f, 11.9f }, { 4.7f, 11.9f }, { 4.2f, 13.5f }, { 3.0f, 13.5f } }, 1.15f, 1.6f, 0.1f);

	b.on("THROWER", "TURRETEL|TURRET");
	const V3 a = { 0.9f, 0.0f, 13.3f }, m = { 14.4f, 0.0f, 13.3f };
	auto along = [](float x) { return (x - 0.9f) / 13.5f; };
	b.use(kGunGrey);
	b.turned(a, m, { { along(6.2f), 0.98f }, { along(8.6f), 0.98f }, { along(8.65f), 1.1f }, { along(8.95f), 1.1f }, { along(9.0f), 0.98f }, { along(12.5f), 0.95f } }, 18, false);
	b.use(kTeam);
	b.turned(a, m, { { 0.0f, 0.75f }, { along(1.2f), 1.2f }, { along(6.0f), 1.3f }, { along(6.3f), 1.3f }, { along(6.5f), 0.98f } }, 6, false);
	b.turned(a, m, { { along(12.2f), 0.95f }, { along(12.3f), 1.3f }, { along(12.8f), 1.32f }, { along(14.1f), 0.82f }, { 1.0f, 0.78f }, { 1.0f, 0.5f } }, 16, false);
	b.use(kBore);
	b.turned(a, m, { { 1.0f, 0.52f }, { along(13.8f), 0.45f }, { along(13.8f), 0.0f } }, 14, false);
	b.turned(a, m, { { 0.0f, 0.0f }, { 0.0f, 0.76f } }, 6, false);
	b.use(kTanBox); // the igniter's bottle on top of it
	b.turned({ 1.6f, 0.0f, 14.75f }, { 6.2f, 0.0f, 14.75f }, { { 0.0f, 0.3f }, { 0.08f, 0.62f }, { 0.8f, 0.62f }, { 0.92f, 0.3f }, { 1.0f, 0.3f } }, 12);
	b.use(kGunmetal);
	b.box(2.2f, 2.7f, -0.7f, 0.7f, 14.0f, 15.0f, 0.08f);
	b.box(4.5f, 5.0f, -0.7f, 0.7f, 14.0f, 15.0f, 0.08f);
	tube(b, { { 6.1f, 0.0f, 14.75f }, { 7.2f, 0.0f, 14.75f }, { 7.8f, 0.0f, 14.45f }, { 12.4f, 0.0f, 14.35f } }, 0.16f, 5);
	b.hidden = false;
}

// ---- the Inferno Cannon: a howitzer in a tall grey turret over rounded aprons -------------------

void infernoCannon(Builder &b)
{
	const Tint stone = { 0.436f, 0.462f, 0.342f, 0.52f, 0.0f, Smooth, 0.40f, 0.42f, 0.31f, 0.8f }, grey = { 0.50f, 0.48f, 0.43f, 0.5f, 0.0f, Smooth };
	b.plates = 1.5f;
	if (b.wear == Burnt)
		wreck(b, { 1.3f, -2.5f, -1.0f, { -4.8f, 0.0f, 10.3f }, 4.0f, -8.0f, { -0.5f, -0.4f, -1.4f } });
	b.on("HULL", "CHASSIS");
	b.use(kOliveDeep);
	b.slab({ { -15.2f, 1.4f }, { 9.4f, 1.4f }, { 12.4f, 3.8f }, { 12.4f, 5.2f }, { -16.0f, 5.2f }, { -16.0f, 3.2f } }, -5.7f, 5.7f, 0.2f);
	// The aprons: one rounded shell from side to side, reaching out over the tracks.
	b.use(stone);
	auto shell = [](float x, float foot, float half, float deck, float top) { return across(x, { { deck, top }, { deck + 0.55f, top - 0.25f }, { half - 0.35f, 6.4f }, { half, 5.9f }, { half - 0.15f, foot }, { half - 0.6f, foot } }); };
	b.block({ shell(-16.4f, 5.3f, 7.4f, 5.9f, 7.3f), shell(-16.1f, 5.0f, 8.1f, 6.3f, 7.7f), shell(-13.2f, 4.9f, 8.3f, 6.2f, 9.55f), shell(6.4f, 4.9f, 8.3f, 6.2f, 9.55f), shell(8.6f, 4.9f, 8.3f, 6.3f, 8.8f), shell(9.6f, 4.9f, 8.2f, 6.3f, 8.35f) });
	b.use(stone, true); // the horns running down past the bow
	auto horn = [](float x, float in, float out, float lo, float hi) { return Ring{ { x, in, lo }, { x, out, lo }, { x, out, hi - 0.9f }, { x, out - 1.1f, hi }, { x, in, hi } }; };
	b.block({ horn(9.4f, 4.4f, 8.2f, 4.9f, 8.4f), horn(12.6f, 4.5f, 8.1f, 4.4f, 6.8f), horn(15.3f, 4.6f, 7.8f, 3.6f, 5.3f), horn(15.8f, 4.8f, 7.6f, 3.5f, 4.8f) });
	b.use(kTeam, true); // the team's on their tips
	b.block({ horn(13.9f, 4.4f, 8.05f, 3.85f, 6.2f), horn(14.8f, 4.45f, 7.95f, 3.6f, 5.7f) });
	b.use(grey); // a grey mantle between them, cut by grooves
	b.slab({ { 9.4f, 4.6f }, { 13.0f, 4.3f }, { 13.9f, 5.0f }, { 13.6f, 5.8f }, { 9.6f, 7.7f } }, -4.5f, 4.5f, 0.26f);
	const V3 down = unit({ -3.6f, 0.0f, 1.85f });
	slots(b, { 11.9f, 0.0f, 6.72f }, kOnFront, down, 4, 2.2f, 0.45f, 2.7f);
	b.use(kOlivePale);
	b.aim({ 7.9f, 0.0f, 9.05f }, -20.0f);
	b.frame(-1.5f, 1.5f, -2.5f, 2.5f, -0.1f, 0.35f, 0.4f);
	b.louvre({ 0.0f, 0.0f, 0.02f }, kOnTop, kLeft, 2.2f, 4.2f, 5, 0.26f);
	b.level();
	b.use(kGunmetal, true);
	b.plaque({ 13.9f, 3.4f, 4.7f }, kOnFront, kUp, 0.7f, 0.8f, 0.7f, 0.12f);
	b.use(kLamp, true);
	b.plaque({ 15.75f, 6.2f, 4.25f }, kOnFront, { -0.2f, 0.0f, 1.0f }, 1.5f, 0.55f, 0.12f, 0.04f);
	// Seams over the aprons, slots in them behind, bolts along the foot.
	b.use(stone, true);
	auto rib = [&](float x0, float x1) { b.block({ across(x0, { { 6.3f, 9.6f }, { 6.95f, 9.4f }, { 8.2f, 6.45f }, { 8.2f, 5.2f } }), across(x1, { { 6.3f, 9.6f }, { 6.95f, 9.4f }, { 8.2f, 6.45f }, { 8.2f, 5.2f } }) }); };
	b.use(stone);
	rib(5.2f, 5.75f);
	rib(-1.0f, -0.45f);
	rib(-12.2f, -11.65f);
	b.use(stone, true);
	{
		const V3 up = unit({ 0.0f, -1.35f, 2.9f });
		slots(b, { -8.9f, 7.5f, 7.85f }, kOnLeft, up, 4, 1.15f, 0.5f, 2.4f);
		slots(b, { -15.0f, 3.6f, 8.5f }, kOnBack, { 2.9f, 0.0f, 1.85f }, 4, 1.15f, 0.5f, 2.0f);
	}
	bolts(b, row({ -4.5f, 8.3f, 5.55f }, kFore * 3.1f, 8), kLeft, 0.24f);
	b.use(kRed, true);
	b.plaque({ -16.4f, 6.2f, 6.0f }, kOnBack, kUp, 1.3f, 0.6f, 0.2f, 0.05f);
	b.use(kGunmetal, true);
	b.turned({ -15.6f, 4.3f, 4.6f }, { -16.9f, 4.3f, 4.6f }, { { 0.0f, 0.55f }, { 0.6f, 0.55f }, { 0.62f, 0.7f }, { 1.0f, 0.7f }, { 1.0f, 0.46f }, { 0.5f, 0.4f } }, 12, false);
	b.smokes({ -16.9f, 4.3f, 4.6f }, 1.8f);
	b.smokes({ -16.9f, -4.3f, 4.6f }, 1.8f);
	b.use(kGunmetal);
	b.turned({ -4.8f, 0.0f, 9.4f }, { -4.8f, 0.0f, 10.2f }, { { 0.0f, 5.4f }, { 1.0f, 5.4f } }, 24);

	wheels(b, { { 6.9f, 1.75f }, { 3.3f, 1.75f }, { -0.3f, 1.75f }, { -3.9f, 1.75f }, { -7.5f, 1.75f }, { -11.1f, 1.75f } }, 9.05f, 1.42f, 1.3f);
	wheels(b, { { 9.5f, 3.15f }, { -14.2f, 3.15f } }, 9.05f, 1.2f, 1.3f);
	runningGear(b, { 9.6f, 3.15f }, { -14.3f, 3.15f }, 1.58f, 6.9f, -11.1f, 1.75f, 5.7f, 9.2f, 0.3f);

	b.on("TURRET", "TURRET");
	// Two cheeks with a gap for the gun, the cab behind and above them.
	b.use(stone, true);
	auto cheek = [](float x, float out, float slope, float z) { return Ring{ { x, 1.75f, 10.1f }, { x, out, 10.1f }, { x, out, 11.0f }, { x, slope, z }, { x, 1.75f, z } }; };
	b.block({ cheek(3.0f, 4.8f, 4.5f, 11.4f), cheek(2.6f, 5.4f, 4.6f, 12.1f), cheek(-1.2f, 5.9f, 4.6f, 15.1f), cheek(-1.6f, 5.9f, 4.5f, 15.3f), cheek(-7.5f, 5.9f, 4.6f, 15.3f) });
	b.tint = grey; // grey hatches on them, a black slit in each flank
	b.plate({ { -5.4f, 2.0f }, { -2.2f, 2.0f }, { -2.2f, 4.4f }, { -5.4f, 4.4f } }, 15.2f, 15.55f, 0.14f);
	const V3 wall = { 0.0f, -1.3f, 4.3f };
	b.plaque({ -3.6f, 5.35f, 12.9f }, kOnLeft, wall, 3.4f, 4.0f, 0.2f, 0.1f);
	b.tint = grey;
	slit(b, { -3.6f, 5.25f, 13.9f }, kOnLeft, wall, 2.2f, 0.7f, 0.25f);
	b.tint = stone;
	bolts(b, { { 1.0f, 5.45f, 11.7f }, { -0.9f, 5.15f, 13.3f } }, kLeft, 0.34f);
	b.use(kGrille); // the dark of the gap
	b.box(-7.4f, 2.0f, -1.9f, 1.9f, 10.1f, 11.2f);
	b.use(stone);
	auto cab = [](float z, float front, float rear, float half) { return Ring{ { rear, -half, z }, { front, -half, z }, { front, half, z }, { rear, half, z } }; };
	b.block({ cab(10.1f, -5.6f, -12.6f, 5.9f), cab(11.0f, -5.6f, -12.7f, 5.9f), cab(15.2f, -5.8f, -11.9f, 4.7f), cab(18.0f, -7.6f, -11.3f, 3.9f), cab(18.35f, -8.0f, -10.9f, 3.5f) });
	slit(b, { -6.7f, 0.0f, 16.7f }, kOnFront, { -1.8f, 0.0f, 2.8f }, 5.2f, 1.0f, 0.4f);
	b.tint = grey;
	b.plate({ { -11.0f, -3.2f }, { -7.9f, -3.2f }, { -7.9f, -0.6f }, { -11.0f, -0.6f } }, 18.2f, 19.0f, 0.2f, 0.2f);
	b.tint = kBore;
	{
		const Many many(b, row({ -9.45f, -3.1f, 18.55f }, kFore * 1.0f, 3));
		b.plaque({ 0.0f, 0.0f, 0.0f }, kOnLeft * -1.0f, kUp, 0.4f, 0.4f, 0.08f);
	}
	b.tint = grey; // panels with rivets behind and on the right
	b.plaque({ -11.55f, 0.0f, 16.6f }, kOnBack, { 0.6f, 0.0f, 2.8f }, 6.2f, 1.9f, 0.24f, 0.1f);
	bolts(b, row({ -11.85f, 0.0f, 16.6f }, kLeft * 1.5f, 4), unit({ -2.8f, 0.0f, 0.6f }), 0.24f);
	b.box(-10.9f, -7.6f, -7.0f, -5.0f, 11.2f, 14.6f, 0.24f); // a locker
	b.box(-11.0f, -7.5f, -7.1f, -5.0f, 13.3f, 13.7f, 0.08f);
	// The lookout's round tower on the left, wider at the top.
	b.use(stone);
	b.turned({ -9.6f, 4.75f, 10.3f }, { -9.6f, 4.75f, 18.2f }, { { 0.0f, 1.6f }, { 0.35f, 2.1f }, { 0.52f, 2.35f }, { 0.98f, 2.35f }, { 1.0f, 2.2f } }, 18);
	b.use(kOlive);
	cap(b, { -9.6f, 4.75f, 18.1f }, 2.25f, 0.75f);
	b.use(kGlass);
	for (float t : { 25.0f, 90.0f, 155.0f })
	{
		const V3 out = { std::sin(t * 0.0174533f), std::cos(t * 0.0174533f), 0.0f };
		b.plaque(V3{ -9.6f, 4.75f, 16.6f } + out * 2.3f, cross(kUp, out), kUp, 1.2f, 0.6f, 0.14f, 0.04f);
	}
	b.use(kTeam); // four rolled packs of the team's behind
	{
		const Many many(b, row({ -13.3f, 0.0f, 0.0f }, kLeft * 1.55f, 4));
		b.turned({ 0.0f, 0.0f, 10.9f }, { 0.0f, 0.0f, 14.3f }, { { 0.0f, 0.55f }, { 0.08f, 0.85f }, { 0.42f, 0.88f }, { 0.48f, 0.72f }, { 0.54f, 0.88f }, { 0.92f, 0.85f }, { 1.0f, 0.55f } }, 12);
	}
	b.use(kGunmetal);
	b.box(-14.35f, -12.2f, -3.2f, 3.2f, 11.4f, 11.8f, 0.08f);
	b.box(-14.35f, -12.2f, -3.2f, 3.2f, 13.4f, 13.8f, 0.08f);
	aerial(b, { -11.3f, -4.0f, 17.0f }, { -12.4f, -4.4f, 22.5f });

	const V3 a = { -2.0f, 0.0f, 12.8f }, m = { 32.8f, 0.0f, 12.8f };
	auto along = [](float x) { return (x + 2.0f) / 34.8f; };
	b.on("BARREL", "BARREL01");
	b.use(kGunGrey);
	b.turned(a, m, { { along(0.5f), 1.5f }, { along(4.6f), 1.5f }, { along(4.7f), 1.34f }, { along(5.1f), 1.34f }, { along(5.2f), 1.5f }, { along(9.8f), 1.45f }, { along(9.9f), 1.25f }, { along(14.4f), 1.2f } }, 20, false);
	b.turned(a, m, { { along(19.8f), 1.05f }, { along(23.6f), 1.0f }, { along(23.65f), 1.15f }, { along(24.1f), 1.15f }, { along(24.2f), 0.95f }, { along(27.3f), 0.9f } }, 18, false);
	b.use({ 0.72f, 0.715f, 0.68f, 0.4f, 0.3f }); // a pale muzzle brake with long slots
	b.turned(a, m, { { along(26.7f), 0.9f }, { along(26.9f), 1.45f }, { along(27.7f), 1.5f }, { along(32.3f), 1.38f }, { 1.0f, 1.25f }, { 1.0f, 0.8f } }, 20, false);
	const std::vector<Stamp> gun = b.stamps;
	holes(b, { 0.0f, 0.0f, 12.8f }, { 29.9f }, 1.42f, 6, 3.4f, 0.55f);
	b.stamps = gun;
	b.turned(a, m, { { 1.0f, 0.82f }, { 0.985f, 0.76f }, { 0.985f, 0.0f } }, 18, false);
	b.use(kGunGrey); // the short tube over it that takes up the recoil
	b.turned({ 0.0f, 0.0f, 15.5f }, { 9.8f, 0.0f, 15.5f }, { { 0.0f, 1.0f }, { 0.44f, 1.0f }, { 0.45f, 0.86f }, { 0.52f, 0.86f }, { 0.53f, 1.0f }, { 0.68f, 1.0f }, { 0.7f, 1.16f }, { 1.0f, 1.16f }, { 1.0f, 0.72f } }, 16, false);
	b.use(kBore);
	b.turned({ 0.0f, 0.0f, 15.5f }, { 9.8f, 0.0f, 15.5f }, { { 1.0f, 0.74f }, { 0.97f, 0.7f }, { 0.97f, 0.0f } }, 14, false);
	holes(b, { 0.0f, 0.0f, 15.5f }, { 8.4f }, 1.15f, 6, 1.2f, 0.5f);
	b.use(kTeam); // the team's sleeve, and the shield at its root
	b.turned(a, m, { { along(13.9f), 1.2f }, { along(14.0f), 1.95f }, { along(15.2f), 1.95f }, { along(15.3f), 1.78f }, { along(15.6f), 1.78f }, { along(15.7f), 1.9f }, { along(16.7f), 1.9f }, { along(16.8f), 1.72f }, { along(20.2f), 1.62f }, { along(20.5f), 1.0f } }, 20, false);
	holes(b, { 0.0f, 0.0f, 12.8f }, { 17.9f, 19.3f }, 1.66f, 8, 0.7f, 0.65f);
	b.use(kTeam);
	b.slab({ { -2.9f, 11.3f }, { 1.0f, 11.3f }, { 1.7f, 12.6f }, { 1.3f, 16.4f }, { 0.6f, 17.0f }, { -2.4f, 17.0f }, { -2.9f, 16.0f } }, -1.65f, 1.65f, 0.3f);
}

// ---- the Troop Crawler: a boat of armour on eight wheels ----------------------------------------

// assault: the infantry's own, broader behind, rails along its roof, tusks in front.
void crawler(Builder &b, bool assault)
{
	const Tint green = { 0.356f, 0.407f, 0.262f, 0.52f, 0.0f, Smooth, 0.31f, 0.357f, 0.215f, 0.9f }, plate = { 0.356f, 0.407f, 0.262f, 0.52f, 0.0f, Painted }, pale = { 0.51f, 0.557f, 0.395f, 0.48f, 0.0f, Smooth };
	const bool burnt = b.wear == Burnt;
	b.plates = 1.7f;
	if (burnt)
		wreck(b, { 2.6f, 3.0f, 0.5f, {}, 0.0f, 0.0f, {} });
	b.on("HULL", "BOX01|GENERALS MOD");
	b.use(kOliveDeep);
	b.slab({ { -20.6f, 3.0f }, { 15.4f, 3.0f }, { 17.0f, 6.0f }, { 15.0f, 8.4f }, { -20.6f, 8.4f } }, -5.4f, 5.4f, 0.1f); // between the wheels
	// The body over the wheels: broadest at the belt, both ends drawn to an edge.
	b.use(green);
	auto body = [](float x, float belt, float z, float roof, float top, float foot) { return across(x, { { roof - 0.35f, top }, { roof, top - 0.25f }, { belt, z }, { belt - 0.15f, z - 0.7f }, { belt - 0.35f, foot } }); };
	b.block({ body(-22.2f, 6.9f, 8.5f, 5.6f, 8.75f, 7.4f), body(-21.6f, 7.7f, 8.6f, 5.5f, 9.6f, 6.4f), body(-19.0f, 8.4f, 8.8f, 5.3f, 13.05f, 6.3f), body(-9.0f, 8.4f, 8.9f, 5.3f, 13.1f, 6.3f), body(11.2f, 8.4f, 8.9f, 5.3f, 13.1f, 6.3f), body(14.9f, 8.0f, 8.9f, 5.1f, 11.15f, 6.3f), body(21.6f, 5.5f, 8.45f, 4.7f, 9.05f, 7.2f), body(22.2f, 4.9f, 8.3f, 4.3f, 8.65f, 7.6f) });
	// The bow and the stern below the belt, sloping under.
	b.block({ { { 14.9f, -5.6f, 2.8f }, { 15.9f, -5.0f, 2.8f }, { 15.9f, 5.0f, 2.8f }, { 14.9f, 5.6f, 2.8f } }, { { 14.9f, -8.0f, 7.0f }, { 20.6f, -5.4f, 7.0f }, { 20.6f, 5.4f, 7.0f }, { 14.9f, 8.0f, 7.0f } }, { { 14.9f, -7.8f, 8.2f }, { 21.8f, -4.9f, 8.0f }, { 21.8f, 4.9f, 8.0f }, { 14.9f, 7.8f, 8.2f } } });
	b.block({ { { -20.5f, -6.8f, 2.8f }, { -18.4f, -7.4f, 2.8f }, { -18.4f, 7.4f, 2.8f }, { -20.5f, 6.8f, 2.8f } }, { { -21.9f, -7.2f, 7.4f }, { -18.4f, -8.0f, 7.4f }, { -18.4f, 8.0f, 7.4f }, { -21.9f, 7.2f, 7.4f } }, { { -21.9f, -7.0f, 8.2f }, { -18.4f, -8.0f, 8.2f }, { -18.4f, 8.0f, 8.2f }, { -21.9f, 7.0f, 8.2f } } });
	// Between the pairs of wheels a door on each side, six-cornered, in a frame that tapers down.
	b.use(plate, true);
	const float bulge = assault ? 1.1f : 0.0f;
	{
		auto door = [&](float grow, float y) { return Ring{ { -4.0f - grow, y, 2.7f }, { 0.2f + grow, y, 2.7f }, { 1.6f + grow, y, 8.6f }, { 0.4f + grow, y, 9.9f + grow }, { -4.2f - grow, y, 9.9f + grow }, { -5.4f - grow, y, 8.6f } }; };
		b.block({ door(0.75f, 5.2f), door(0.75f, 8.35f + bulge), door(0.55f, 8.55f + bulge) });
		b.block({ door(0.0f, 8.4f + bulge), door(0.0f, 8.75f + bulge), door(-0.15f, 8.85f + bulge) });
	}
	b.tint = plate;
	slit(b, { -1.9f, 8.85f + bulge, 8.0f }, kOnLeft, kUp, 2.6f, 0.7f, 0.25f);
	b.tint = kGunmetal;
	b.plaque({ -3.6f, 8.85f + bulge, 6.0f }, kOnLeft, kUp, 0.4f, 1.1f, 0.3f, 0.08f);
	const V3 side = { 0.0f, -3.1f, 4.2f };
	b.use(plate, true); // the armoured flap over the driver's side window
	slit(b, { 6.8f, 6.95f, 10.9f }, kOnLeft, side, 3.2f, 1.2f, 0.75f);
	b.tint = pale;
	{
		const Many many(b, { { 9.6f, 0.0f, 0.0f }, { 4.0f, 0.0f, 0.0f } });
		b.plaque({ 0.0f, 6.95f, 10.9f }, kOnLeft, side, 0.36f, 4.2f, 0.36f, 0.08f);
		b.plaque({ 0.0f, 7.75f, 9.85f }, kOnLeft, side, 1.0f, 0.8f, 0.5f, 0.1f);
	}
	b.tint = plate;
	b.plaque({ -6.9f, 6.95f, 10.95f }, kOnLeft, side, 2.6f, 2.4f, 0.18f, 0.08f);
	b.tint = pale;
	b.louvre({ -6.9f, 7.05f, 11.05f }, kOnLeft, side, 1.9f, 1.7f, 4, 0.24f);
	// Lamps and lifting eyes.
	b.use(kGunmetal, true);
	b.plaque({ 17.7f, 6.95f, 7.6f }, { -5.7f, 2.6f, 0.0f }, kUp, 1.7f, 1.1f, 0.25f, 0.08f);
	b.use(kLamp, true);
	b.plaque({ 17.8f, 7.15f, 7.6f }, { -5.7f, 2.6f, 0.0f }, kUp, 1.2f, 0.65f, 0.14f, 0.04f);
	b.use({ 0.95f, 0.38f, 0.07f, 0.2f }, true);
	b.plaque({ -22.2f, 5.7f, 8.05f }, kOnBack, kUp, 1.5f, 0.85f, 0.26f, 0.08f);
	b.use(plate); // the ramp behind
	const V3 stern = { -1.4f, 0.0f, 4.6f };
	b.plaque({ -21.2f, 0.0f, 5.1f }, kOnBack, stern, 8.6f, 4.2f, 0.45f, 0.12f);
	slit(b, { -21.85f, 0.0f, 6.0f }, kOnBack, stern, 3.4f, 0.5f, 0.25f);
	const V3 fall = { 2.9f, 0.0f, 3.6f };
	b.plaque({ -20.3f, 0.0f, 11.2f }, kOnBack, fall, 8.0f, 2.6f, 0.26f, 0.12f);

	// The hood: a grating on the right, the team's lid on the left; the windows over it.
	const V3 hood = unit({ -6.7f, 0.0f, 2.1f });
	b.use(pale);
	b.aim({ 18.3f, 2.35f, 10.1f }, -17.4f);
	b.frame(-2.7f, 2.7f, -1.9f, 1.9f, -0.1f, 0.34f, 0.36f);
	b.louvre({ 0.0f, 0.0f, 0.0f }, kLeft * -1.0f, kFore, 3.1f, 4.6f, 8, 0.24f);
	b.level();
	b.use(kTeam);
	b.plaque({ 17.7f, -2.75f, 10.3f }, kOnFront, hood, 3.1f, 4.2f, 0.4f, 0.16f);
	b.use(kGunmetal);
	b.plaque({ 17.7f, -2.75f, 10.7f }, kOnFront, hood, 1.2f, 0.35f, 0.25f, 0.06f);
	b.use(plate);
	b.plaque({ 20.7f, -2.6f, 9.35f }, kOnFront, hood, 2.9f, 1.3f, 0.2f, 0.08f);
	const V3 brow = unit({ -3.7f, 0.0f, 1.95f });
	if (assault)
	{
		b.use(pale); // a thick brow with grooves over the bow
		b.slab({ { 11.0f, 12.4f }, { 15.3f, 10.4f }, { 15.4f, 11.3f }, { 11.2f, 13.6f } }, -5.2f, 5.2f, 0.18f);
		slots(b, { 13.3f, 0.0f, 12.45f }, kOnFront, { -4.2f, 0.0f, 2.3f }, 6, 1.5f, 0.75f, 3.2f);
		b.use(plate);
		slit(b, { 15.35f, 0.0f, 10.85f }, kOnFront, kUp, 8.4f, 0.35f, 0.15f);
	}
	else
	{
		b.use(plate);
		b.plaque({ 13.2f, 2.3f, 12.05f }, kOnFront, brow, 5.0f, 2.2f, 0.24f, 0.1f);
		b.use(kGlass);
		{
			const Many many(b, { { 0.0f, 1.15f, 0.0f }, { 0.0f, 3.45f, 0.0f } });
			b.plaque({ 13.35f, 0.0f, 12.25f }, kOnFront, brow, 2.0f, 1.0f, 0.12f, 0.03f);
		}
		b.use(plate);
		b.plaque({ 13.2f, -2.7f, 12.05f }, kOnFront, brow, 3.4f, 2.0f, 0.3f, 0.14f);
	}

	// The roof from front to back: two round hatches, sights, a raised plate with bins, the gratings.
	b.use(plate);
	b.turned({ 8.9f, -2.7f, 13.0f }, { 8.9f, -2.7f, 13.6f }, { { 0.0f, 2.0f }, { 0.5f, 2.0f }, { 0.55f, 1.8f }, { 1.0f, 1.5f } }, 20);
	b.turned({ 8.9f, 2.7f, 13.0f }, { 8.9f, 2.7f, 13.5f }, { { 0.0f, 2.0f }, { 0.6f, 2.0f }, { 1.0f, 1.8f } }, 20);
	b.tint = pale;
	b.turned({ 8.9f, 2.7f, 13.4f }, { 8.9f, 2.7f, 13.8f }, { { 0.0f, 1.6f }, { 0.5f, 1.2f }, { 1.0f, 0.4f } }, 20);
	b.box(6.3f, 7.2f, 2.0f, 3.4f, 13.0f, 13.6f, 0.12f);
	b.tint = plate;
	b.box(2.7f, 5.6f, assault ? -2.9f : -4.4f, assault ? 0.2f : -1.2f, 13.0f, 14.5f, 0.2f);
	b.tint = kLens;
	{
		const float y = assault ? -1.35f : -2.8f;
		const Many many(b, { { 0.0f, y - 0.72f, 0.0f }, { 0.0f, y + 0.72f, 0.0f } });
		b.plaque({ 5.6f, 0.0f, 13.8f }, kOnFront, kUp, 1.1f, 0.85f, 0.1f, 0.03f);
	}
	b.tint = plate;
	b.box(2.8f, 5.8f, 2.4f, 4.3f, 13.0f, 13.5f, 0.14f);
	b.plate({ { -8.6f, -4.9f }, { 1.9f, -4.9f }, { 1.9f, 4.9f }, { -8.6f, 4.9f } }, 13.0f, 13.6f, 0.2f);
	b.tint = kTanBox;
	b.tint.r = 0.47f; b.tint.g = 0.49f; b.tint.b = 0.29f;
	{
		const Many many(b, { { 0.0f, -3.0f, 0.0f }, { 0.0f, -0.6f, 0.0f } });
		b.box(-2.2f, 0.9f, -1.1f, 1.1f, 13.5f, 14.15f, 0.22f);
	}
	b.tint = kGunmetal;
	b.box(-1.0f, -0.5f, -4.2f, 0.6f, 13.5f, 14.25f, 0.06f);
	b.tint = pale;
	b.box(-8.2f, -5.6f, -2.4f, 2.4f, 13.5f, 13.95f, 0.16f);
	b.use(pale, true);
	b.frame(-18.7f, -9.7f, 0.5f, 4.9f, 13.0f, 0.45f, 0.42f);
	b.louvre({ -14.2f, 2.7f, 13.02f }, kLeft * -1.0f, kFore, 3.3f, 7.9f, 11, 0.28f);
	b.use(pale, true); // rims along the roof
	b.box(-19.0f, 11.2f, 5.0f, 5.35f, 12.8f, 13.3f, 0.08f);
	if (!assault)
	{
		// The gunner's lookout, five-sided, with portholes.
		b.use(plate);
		b.plate(around(-1.6f, 5.6f, 1.95f, 5, 90.0f), 10.2f, 13.6f, 0.2f, 0.1f);
		b.tint = pale;
		b.turned({ -1.6f, 5.6f, 13.55f }, { -1.6f, 5.6f, 14.1f }, { { 0.0f, 1.5f }, { 0.5f, 1.3f }, { 1.0f, 0.6f } }, 14);
		for (float t : { 18.0f, 90.0f, 162.0f })
		{
			const V3 out = { std::cos(t * 0.0174533f), std::sin(t * 0.0174533f), 0.0f }, at = V3{ -1.6f, 5.6f, 12.1f } + out * 1.88f;
			b.tint = kGunmetal;
			b.turned(at, at + out * 0.35f, { { 0.0f, 0.72f }, { 1.0f, 0.66f }, { 1.0f, 0.42f } }, 12, false);
			b.tint = kGlass;
			b.turned(at, at + out * 0.2f, { { 1.0f, 0.44f }, { 1.0f, 0.0f } }, 12, false);
		}
	}
	else
	{
		// Boxed rails along the roof with lamps at their ends, a broad gunport under each.
		b.use(plate, true);
		b.slab({ { -21.8f, 13.0f }, { 13.0f, 13.0f }, { 12.4f, 14.6f }, { -21.0f, 14.6f } }, 4.45f, 6.4f, 0.18f);
		b.tint = kOliveDeep;
		const float field[7] = { 11.4f, 9.4f, 4.6f, -3.6f, -11.8f, -17.9f, -20.4f };
		for (int i = 0; i < 6; ++i)
		{
			const float w = field[i] - field[i + 1] - 0.9f, x = (field[i] + field[i + 1]) * 0.5f;
			b.plaque({ x, 6.4f, 13.8f }, kOnLeft, kUp, w, 0.85f, 0.03f);
			b.plaque({ x, 5.42f, 14.6f }, kOnTop, kLeft, w, 1.05f, 0.03f);
		}
		b.tint = kLamp;
		b.turned({ 12.5f, 5.42f, 13.8f }, { 13.0f, 5.42f, 13.7f }, { { 0.0f, 0.7f }, { 0.8f, 0.66f }, { 1.0f, 0.4f }, { 1.0f, 0.0f } }, 14, false);
		b.turned({ -21.2f, 5.42f, 13.8f }, { -21.8f, 5.42f, 13.7f }, { { 0.0f, 0.7f }, { 0.8f, 0.66f }, { 1.0f, 0.4f }, { 1.0f, 0.0f } }, 14, false);
		b.tint = plate;
		b.block({ { { -20.2f, 6.0f, 8.4f }, { -5.9f, 6.0f, 8.4f }, { -6.7f, 9.6f, 8.4f }, { -19.6f, 9.6f, 8.4f } }, { { -20.2f, 6.0f, 9.2f }, { -5.9f, 6.0f, 9.2f }, { -6.7f, 9.75f, 9.2f }, { -19.6f, 9.75f, 9.2f } }, { { -19.6f, 6.0f, 12.3f }, { -6.4f, 6.0f, 12.3f }, { -7.4f, 8.9f, 12.3f }, { -19.0f, 8.9f, 12.3f } }, { { -19.4f, 6.0f, 12.6f }, { -6.7f, 6.0f, 12.6f }, { -7.7f, 8.5f, 12.6f }, { -18.7f, 8.5f, 12.6f } } });
		slit(b, { -13.1f, 9.35f, 10.7f }, kOnLeft, { 0.0f, -0.27f, 1.0f }, 9.8f, 1.05f, 0.4f);
		// Four tusks of thick plate before the bow.
		b.use(plate, true);
		auto tusk = [&](float y0, float y1, float back) {
			b.slab({ { back, 6.6f }, { 19.9f, 3.6f }, { 21.4f, 3.0f }, { 23.8f, 10.3f }, { 22.3f, 9.4f }, { 21.2f, 7.4f }, { back, 8.0f } }, y0, y1, 0.16f);
			b.tint = kBore;
			b.plaque({ 21.9f, y1, 6.8f }, kOnLeft, { 0.32f, 0.0f, 1.0f }, 0.8f, 3.4f, 0.03f);
			b.tint = plate;
		};
		tusk(1.0f, 2.7f, 19.4f);
		tusk(5.3f, 7.0f, 17.0f);
		b.use(kGunmetal);
		b.box(20.6f, 21.1f, -6.6f, 6.6f, 5.6f, 6.1f, 0.08f);
	}
	// The team's fuel tanks along the hinder flanks, strapped down.
	const float y = assault ? 7.35f : 7.25f, z = assault ? 13.2f : 10.9f;
	b.use(kTeam, true);
	b.turned({ -19.8f, y, z }, { -8.8f, y, z }, { { 0.0f, 0.4f }, { 0.13f, 1.22f }, { 0.87f, 1.22f }, { 1.0f, 0.4f } }, 14);
	b.use(kGunmetal, true);
	{
		const Many many(b, { { -17.6f, 0.0f, 0.0f }, { -11.4f, 0.0f, 0.0f } });
		b.turned({ 0.0f, y, z }, { 0.5f, y, z }, { { 0.0f, 1.22f }, { 0.0f, 1.32f }, { 1.0f, 1.32f }, { 1.0f, 1.22f } }, 14, false);
		b.box(0.0f, 0.5f, y - 1.6f, y, z - 1.7f, z - 0.9f);
	}
	b.smokes({ -21.0f, 6.0f, 4.0f }, 2.2f);
	b.smokes({ 13.0f, 0.0f, 13.0f }, 0.9f);

	// Eight wheels; in a wreck every second one is left.
	const char *names[8] = { "WHEEL1", "WHEEL2", "WHEEL3", "WHEEL4", "WHEEL5", "WHEEL6", "WHEEL7", "WHEEL8" }, *bones[8] = { "WHEEL01", "WHEEL02", "WHEEL03", "WHEEL04", "WHEEL05", "WHEEL06", "WHEEL07", "WHEEL08" };
	const float axle[8] = { 11.1f, 3.9f, -14.7f, -7.5f, -14.7f, -7.5f, 3.9f, 11.1f };
	std::vector<Stamp> all;
	for (int i = 0; i < 8; ++i)
	{
		b.on(names[i], bones[i]);
		if (!burnt || (i & 1))
			all.push_back({ b.part, { axle[i], i < 4 ? 6.95f : -6.95f, 3.1f }, i >= 4 });
	}
	b.stamps = all;
	b.tyre({ 0.0f, 0.0f, 0.0f }, 3.1f, 2.6f, 12, { 0.47f, 0.52f, 0.36f, 0.5f, 0.1f });
}
void troopCrawler(Builder &b) { crawler(b, false); }
void assaultCrawler(Builder &b) { crawler(b, true); }

// ---- the ECM tank: a great dish, its cables hanging out -----------------------------------------

void ecmTank(Builder &b)
{
	const bool gone = b.wear == Burnt;
	const Tint dish = { 0.60f, 0.60f, 0.59f, 0.42f, 0.3f }, wireRed = { 0.72f, 0.05f, 0.04f, 0.4f }, wireGreen = { 0.07f, 0.55f, 0.12f, 0.4f };
	b.plates = 1.4f;
	if (gone)
		wreck(b, { 1.0f, 2.5f, -1.5f, { -6.1f, 0.0f, 9.2f }, 0.0f, 0.0f, {} });
	b.on("HULL", "CHASIS|CHASSIS");
	b.use(kOlive);
	b.slab({ { -13.2f, 1.4f }, { 8.2f, 1.4f }, { 10.4f, 3.2f }, { 10.4f, 5.0f }, { 9.0f, 6.3f }, { -12.6f, 6.6f }, { -13.4f, 5.0f } }, -5.8f, 5.8f, 0.22f);
	b.slab({ { -0.5f, 5.8f }, { 9.0f, 5.6f }, { 9.0f, 6.4f }, { 0.2f, 7.2f }, { -0.5f, 7.2f } }, -5.7f, 5.7f, 0.18f);
	const V3 fore = unit({ -8.8f, 0.0f, 0.8f });
	b.plaque({ 4.7f, 0.0f, 6.79f }, kOnFront, fore, 3.7f, 7.4f, 0.22f, 0.1f);
	redStar(b, { 5.4f, 0.0f, 6.94f }, kOnFront * -1.0f, fore * -1.0f, 1.75f);
	slots(b, { 1.9f, 0.0f, 7.2f }, kOnFront, fore, 4, 0.8f, 0.36f, 1.2f);
	b.use(kOlivePale, true);
	b.louvre({ 4.7f, 4.4f, 6.8f }, kOnFront, fore, 1.6f, 6.8f, 7, 0.28f);
	// The team's: a broad plate across the bow, bands along both sides.
	b.use(kTeam);
	b.slab({ { 9.2f, 4.2f }, { 11.4f, 4.2f }, { 11.4f, 5.1f }, { 9.8f, 6.4f }, { 9.2f, 6.4f } }, -5.75f, 5.75f, 0.22f);
	b.box(11.2f, 11.7f, -3.0f, 3.0f, 4.4f, 5.2f, 0.12f);
	b.use(kTeam, true);
	{
		const Many many(b, row({ -2.3f, 0.0f, 0.0f }, kFore * 6.0f, 4));
		b.box(-2.94f, 2.94f, 9.1f, 9.85f, 5.55f, 7.0f, 0.16f);
	}
	b.use(kOlive, true); // guards
	b.plate({ { 0.2f, 5.6f }, { 7.0f, 5.6f }, { 9.6f, 9.2f }, { 0.2f, 9.2f } }, 6.1f, 6.75f, 0.14f);
	b.plate({ { -12.4f, 5.6f }, { 0.0f, 5.6f }, { 0.0f, 9.2f }, { -14.3f, 9.2f } }, 6.1f, 6.75f, 0.14f);
	b.box(-9.9f, -7.2f, 6.6f, 8.6f, 6.7f, 7.05f, 0.12f);
	bolts(b, { { 7.3f, 6.9f, 6.75f }, { -0.9f, 8.3f, 6.75f }, { -0.9f, 6.8f, 6.75f }, { -12.6f, 8.4f, 6.75f }, { 1.0f, 8.3f, 6.75f } }, kUp);
	// Searchlights on them; what they throw is the game's.
	b.use(kOlivePale, true);
	b.box(4.4f, 5.2f, 7.1f, 8.1f, 6.6f, 7.4f, 0.1f);
	b.turned({ 3.6f, 7.6f, 7.95f }, { 6.6f, 7.6f, 7.8f }, { { 0.0f, 0.5f }, { 0.15f, 0.72f }, { 0.55f, 0.8f }, { 0.6f, 1.0f }, { 1.0f, 1.08f }, { 1.0f, 0.86f }, { 0.85f, 0.8f } }, 14, false);
	b.use(kLamp, true);
	b.turned({ 3.6f, 7.6f, 7.95f }, { 6.6f, 7.6f, 7.8f }, { { 0.88f, 0.84f }, { 0.94f, 0.5f }, { 0.96f, 0.0f } }, 14, false);

	// The house: a black windscreen, its flanks open on coils and copper.
	b.use(kOlive);
	auto house = [](float x, float foot, float top, float z) { return Ring{ { x, -foot, 6.5f }, { x, foot, 6.5f }, { x, top, z }, { x, -top, z } }; };
	b.block({ house(-0.1f, 5.8f, 5.75f, 6.75f), house(-3.4f, 5.8f, 4.35f, 9.3f), house(-3.8f, 5.8f, 4.3f, 9.6f), house(-10.6f, 5.8f, 4.3f, 9.6f), house(-11.1f, 5.8f, 4.5f, 9.3f), house(-12.2f, 5.8f, 5.3f, 7.4f) });
	const V3 screen = { -3.3f, 0.0f, 2.55f };
	b.plaque({ -1.72f, 0.0f, 8.02f }, kOnFront, screen, { { -4.7f, -1.5f }, { 4.7f, -1.5f }, { 3.8f, 1.6f }, { -3.8f, 1.6f } }, 0.24f, 0.1f);
	b.use(kGlass);
	b.plaque({ -1.58f, 0.0f, 8.2f }, kOnFront, screen, { { -4.0f, -1.05f }, { 4.0f, -1.05f }, { 3.3f, 1.1f }, { -3.3f, 1.1f } }, 0.08f);
	b.use(kBore, true);
	const V3 flank = { 0.0f, -1.5f, 3.1f };
	b.plaque({ -7.2f, 5.05f, 8.05f }, kOnLeft, flank, { { -3.9f, -1.35f }, { 3.6f, -1.35f }, { 2.4f, 1.15f }, { -3.6f, 1.15f } }, 0.06f);
	b.tint = kBronze;
	{
		const Many many(b, { { -9.4f, 0.0f, 0.0f }, { -7.4f, 0.0f, 0.0f }, { -5.4f, 0.0f, 0.0f } });
		b.turned({ -0.7f, 5.3f, 7.75f }, { 0.7f, 5.3f, 7.75f }, { { 0.0f, 0.62f }, { 0.2f, 0.62f }, { 0.22f, 0.44f }, { 0.42f, 0.44f }, { 0.44f, 0.62f }, { 0.62f, 0.62f }, { 0.64f, 0.44f }, { 0.8f, 0.44f }, { 0.82f, 0.62f }, { 1.0f, 0.62f } }, 10);
	}
	tube(b, { { -10.4f, 5.25f, 8.7f }, { -8.2f, 5.0f, 8.95f }, { -6.4f, 5.1f, 8.6f }, { -4.6f, 5.1f, 8.8f } }, 0.2f, 5);
	b.use(kOlive, true);
	b.box(-8.6f, -8.0f, 4.2f, 5.75f, 6.8f, 9.4f, 0.1f);
	// Behind: two sets with red screens, a chest of the team's, red and green cables.
	b.use(kGunmetal, true);
	b.box(-12.4f, -10.8f, 1.9f, 5.7f, 6.4f, 9.7f, 0.2f);
	b.tint = kGrille;
	b.plaque({ -12.4f, 3.8f, 8.1f }, kOnBack, kUp, 2.8f, 2.4f, 0.1f);
	b.tint = { 0.95f, 0.16f, 0.08f, 0.15f };
	b.turned({ -12.42f, 3.8f, 8.1f }, { -12.62f, 3.8f, 8.1f }, { { 0.0f, 0.95f }, { 0.5f, 0.9f }, { 1.0f, 0.4f }, { 1.0f, 0.0f } }, 14, false);
	b.use(kTeam);
	b.box(-13.0f, -10.9f, -1.6f, 1.6f, 5.6f, 10.0f, 0.24f);
	b.use(kGunmetal);
	b.louvre({ -13.0f, 0.0f, 8.0f }, kOnBack, kUp, 1.9f, 1.8f, 4, 0.2f);
	b.use(wireRed, true);
	tube(b, { { -11.8f, 5.6f, 8.9f }, { -11.2f, 7.4f, 9.2f }, { -9.6f, 8.6f, 9.0f }, { -7.6f, 8.3f, 8.8f }, { -6.4f, 5.4f, 8.4f } }, 0.34f, 7);
	b.use(wireGreen, true);
	tube(b, { { -11.6f, 5.6f, 7.5f }, { -11.0f, 7.3f, 7.4f }, { -9.4f, 8.4f, 7.3f }, { -7.2f, 8.0f, 7.4f }, { -5.8f, 5.6f, 7.4f } }, 0.34f, 7);
	b.use(kOlive); // the stern
	b.plaque({ -13.3f, 0.0f, 4.2f }, kOnBack, kUp, 8.4f, 2.0f, 0.25f, 0.1f);
	b.use(kRed, true);
	b.plaque({ -13.3f, 4.9f, 4.4f }, kOnBack, kUp, 0.9f, 0.7f, 0.2f, 0.05f);
	b.use(kOlive);
	b.box(-10.2f, -8.6f, -3.6f, -1.6f, 9.5f, 9.9f, 0.1f);
	turretRing(b, { -5.9f, 0.0f, 9.55f }, 1.8f);
	b.smokes({ -13.2f, 0.0f, 5.0f }, 2.2f);

	wheels(b, { { 7.0f, 1.7f }, { 3.4f, 1.7f }, { -0.2f, 1.7f }, { -3.8f, 1.7f }, { -7.4f, 1.7f }, { -11.0f, 1.7f } }, 9.35f, 1.38f, 1.3f);
	wheels(b, { { 10.4f, 3.3f }, { -13.5f, 3.3f } }, 9.35f, 1.25f, 1.3f);
	runningGear(b, { 10.4f, 3.3f }, { -13.5f, 3.3f }, 1.62f, 7.0f, -11.0f, 1.7f, 5.9f, 9.5f, 0.3f);

	// The dish turns: eight-sided, ribbed, a black toothed rim, its horn held out in front on three struts.
	b.hidden = gone;
	b.on("DISH", "TURRET01");
	b.use(kOlive);
	b.turned({ -5.9f, 0.0f, 9.3f }, { -5.9f, 0.0f, 10.9f }, { { 0.0f, 2.1f }, { 0.3f, 2.1f }, { 0.35f, 1.7f }, { 1.0f, 1.5f } }, 18);
	b.use(kGunmetal);
	b.box(-7.4f, -5.0f, -0.8f, 0.8f, 10.4f, 12.4f, 0.2f);
	const float reach = 6.8f, high = 4.35f;
	auto ring = [&](float s, float x) {
		Ring r;
		for (int i = 0; i < 16; ++i)
		{
			const float a = 0.3926991f * (static_cast<float>(i) + 0.5f), c = std::cos(a), q = std::sin(a), y = std::copysign(std::pow(std::fabs(c), 0.85f), c), z = std::copysign(std::pow(std::fabs(q), 0.85f), q);
			// (its sides reach further forward than its top, as on a real one that is wider than high)
			r.push_back({ x + std::fabs(y) * s * s * 1.0f - z * s * 0.55f, y * reach * s, 13.75f + z * high * s });
		}
		return r;
	};
	b.use(dish);
	b.skin({ ring(0.04f, -7.35f), ring(0.35f, -7.15f), ring(0.7f, -6.4f), ring(1.0f, -5.1f), ring(1.0f, -4.6f), ring(0.75f, -5.6f), ring(0.5f, -6.25f), ring(0.25f, -6.6f), ring(0.04f, -6.7f) }, true, true, 0.9f);
	b.use(kBlack); // a dark ring in it, a dark rim
	b.loft({ ring(0.78f, -5.4f), ring(0.62f, -5.82f) }, false, false);
	b.loft({ ring(1.0f, -5.15f), ring(1.055f, -5.1f), ring(1.055f, -4.45f), ring(1.0f, -4.4f), ring(0.93f, -4.75f) }, false, false);
	b.use(kWheelRing);
	{
		const Ring rim = ring(1.06f, -4.78f);
		for (size_t i = 0; i < rim.size(); ++i) // the teeth
		{
			const V3 p = rim[i], q = rim[(i + 1u) % rim.size()], way = unit(q - p), out = unit(cross(kFore, way)) * -1.0f, mid = (p + q) * 0.5f;
			const V3 o = dot(out, mid - V3{ -5.0f, 0.0f, 13.75f }) > 0.0f ? out : out * -1.0f;
			b.plaque(mid, cross(kFore, o), kFore, 0.8f, 0.42f, 0.12f);
		}
	}
	b.use(kGunmetal); // the set on its back
	b.box(-8.3f, -6.9f, -1.35f, 1.35f, 12.2f, 15.0f, 0.2f);
	b.use({ 0.95f, 0.16f, 0.08f, 0.15f });
	b.plaque({ -8.3f, 0.0f, 13.9f }, kOnBack, kUp, 1.3f, 1.1f, 0.1f, 0.03f);
	const V3 tip = { -0.7f, 0.0f, 13.3f };
	b.use(kDark);
	b.turned({ -6.6f, 0.0f, 13.75f }, { -5.9f, 0.0f, 13.7f }, { { 0.0f, 1.3f }, { 0.6f, 1.2f }, { 1.0f, 0.7f } }, 14);
	b.use(kGunGrey);
	b.turned(tip - kFore * 0.9f, tip + kFore * 0.3f, { { 0.0f, 0.95f }, { 0.3f, 0.95f }, { 0.35f, 0.6f }, { 0.9f, 0.5f }, { 1.0f, 0.2f } }, 12);
	b.use(kWheelRing);
	b.rod({ -4.9f, 3.6f, 11.3f }, tip, 0.2f, 5);
	b.rod({ -4.9f, -3.6f, 11.3f }, tip, 0.2f, 5);
	b.rod({ -5.6f, 0.0f, 17.4f }, tip, 0.2f, 5);
	b.hidden = false;
}
}

const std::vector<Design> &designsChina()
{
	static const std::vector<Design> s_designs = {
		bright(1.53f, { "nvbtmstr", { "cine_bttlmstr" }, { "nvbtmstr_d" }, { "nvbtmstr_d1" }, battlemasterTank }),
		bright(1.54f, { "nvbtmstrng", {}, { "nvbtmstrng_d" }, {}, nuclearTank }),
		bright(1.57f, { "nvovrlrd", {}, { "nvovrlrd_d" }, { "nvovrlrd_d1" }, overlord }),
		bright(1.72f, { "nvovrlrdt", {}, { "nvovrlrdt_d" }, { "nvovrlrdt_d1" }, emperor }),
		bright(1.56f, { "nvovrlrd_b", {}, { "nvovrlrd_bd" }, {}, overlordBunker, false, false, 1024u }),
		bright(1.76f, { "nvovrlrd_g", {}, { "nvovrlrd_gd" }, {}, overlordGattling, false, false, 1024u }),
		bright(1.47f, { "nvovrlrd_s", {}, { "nvovrlrd_sd" }, {}, overlordSpeaker, false, false, 1024u }),
		bright(1.24f, { "nvovrlrd_d3", {}, {}, {}, overlordScrap, false, false, 512u }),
		bright(1.36f, { "nvgatttank", {}, { "nvgatttank_d" }, { "nvgatttank_d1" }, gattlingTank }),
		bright(1.70f, { "nvdragon", {}, { "nvdragon_d" }, { "nvdragon_d1" }, dragonTank }),
		bright(1.52f, { "nvinferno", {}, { "nvinferno_d" }, { "nvinferno_d1" }, infernoCannon }),
		bright(1.34f, { "nvtcrawler", {}, { "nvtcrawler_d" }, { "nvtcrawler_d1" }, troopCrawler }),
		bright(1.36f, { "nvtclri", {}, { "nvtclri_d" }, { "nvtclri_d1" }, assaultCrawler }),
		bright(1.57f, { "nvbanshee", {}, { "nvbanshee_d" }, { "nvbanshee_d1" }, ecmTank }),
	};
	return s_designs;
}

}
}
}
