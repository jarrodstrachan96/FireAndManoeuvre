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

// FILE: FamFigure.cpp ///////////////////////////////////////////////////////////
// Fire & Manoeuvre: how people move; see FamFigure.h.
//
// Each frame step() works out a pose: hips, chest and head, where the ankles and the wrists are, where
// the weapon points. From that solve() bends knees and elbows and turns every joint. What is new
// in the pose compared with the one before it (he stops, he aims, he is hit) is not jumped to: the
// difference is kept and dies away, with the speed the limb had. Lengths are those of a figure about 14 high.
/////////////////////////////////////////////////////////////////////////////////

// GeneralsX @feature Jarrod Strachan 25/12/2026 New movement for soldiers, workers and civilians.
#include "W3DDevice/GameClient/FamFigure.h"

#include "WW3D2/htree.h"
#include "WW3D2/pivot.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstring>
#include <optional>

namespace FamFigure
{
namespace
{

const Real TAU = 6.2831853f;
const Int LEFT = 0, RIGHT = 1;

// ---- Vectors and turns

Vector3 mix(const Vector3 &a, const Vector3 &b, Real t) { return a + (b - a) * t; }
Real mix(Real a, Real b, Real t) { return a + (b - a) * t; }
Real clamp01(Real x) { return std::clamp(x, 0.0f, 1.0f); }
Real smooth(Real x) { x = clamp01(x); return x * x * (3.0f - 2.0f * x); }
Real between(Real x, Real a, Real b) { return smooth((x - a) / (b - a)); }
Vector3 cross(const Vector3 &a, const Vector3 &b)
{
	Vector3 c;
	Vector3::Cross_Product(a, b, &c);
	return c;
}
Real dot(const Vector3 &a, const Vector3 &b) { return Vector3::Dot_Product(a, b); }
Real lengthOf(const Vector3 &v) { return sqrtf(dot(v, v)); }
Vector3 unitOf(const Vector3 &v, const Vector3 &otherwise)
{
	const Real l = lengthOf(v);
	return l > 1e-5f ? v * (1.0f / l) : otherwise;
}
Vector3 across(const Vector3 &v, const Vector3 &along) { return v - along * dot(v, along); }

const Vector3 FORE(1.0f, 0.0f, 0.0f), LEFTWARD(0.0f, 1.0f, 0.0f), UP(0.0f, 0.0f, 1.0f), NONE(0.0f, 0.0f, 0.0f);

Quaternion still() { return Quaternion(0.0f, 0.0f, 0.0f, 1.0f); }
Quaternion about(const Vector3 &axis, Real angle)
{
	const Real s = sinf(angle * 0.5f);
	return Quaternion(axis.X * s, axis.Y * s, axis.Z * s, cosf(angle * 0.5f));
}
Quaternion unitOf(const Quaternion &q)
{
	const Real l = sqrtf(q.X * q.X + q.Y * q.Y + q.Z * q.Z + q.W * q.W);
	return l > 1e-6f ? q * (1.0f / l) : still();
}
// Left, then forwards and down, then onto the right side; in degrees.
Quaternion turned(Real left, Real forwards, Real toRight = 0.0f)
{
	const Real d = TAU / 360.0f;
	return about(UP, left * d) * about(LEFTWARD, forwards * d) * about(FORE, toRight * d);
}
Vector3 operator*(const Quaternion &q, const Vector3 &v) { return q.Rotate_Vector(v); }
Quaternion back(const Quaternion &q) { return Quaternion(-q.X, -q.Y, -q.Z, q.W); }
Quaternion mix(const Quaternion &a, const Quaternion &b, Real t)
{
	const Real s = (a.X * b.X + a.Y * b.Y + a.Z * b.Z + a.W * b.W) < 0.0f ? -1.0f : 1.0f;
	return unitOf(a * (1.0f - t) + b * (s * t));
}
// A turn as an axis as long as its angle, and back.
Vector3 logOf(Quaternion q)
{
	if (q.W < 0.0f)
		q = q * -1.0f;
	const Vector3 v(q.X, q.Y, q.Z);
	const Real s = lengthOf(v);
	return s < 1e-6f ? v * 2.0f : v * (2.0f * atan2f(s, q.W) / s);
}
Quaternion expOf(const Vector3 &v)
{
	const Real a = lengthOf(v);
	return a < 1e-6f ? unitOf(Quaternion(v.X * 0.5f, v.Y * 0.5f, v.Z * 0.5f, 1.0f)) : about(v * (1.0f / a), a);
}
// x along the first, z as near the second as can be.
Quaternion framed(const Vector3 &along, const Vector3 &upward)
{
	const Vector3 x = unitOf(along, FORE);
	Vector3 y = cross(upward, x);
	y = unitOf(y, unitOf(cross(fabsf(x.Z) < 0.9f ? UP : FORE, x), LEFTWARD));
	const Vector3 z = cross(x, y);
	return unitOf(Build_Quaternion(Matrix3D(x, y, z, NONE)));
}
struct Place
{
	Quaternion turn = still();
	Vector3 at = NONE;
};
Place operator*(const Place &a, const Place &b) { return { unitOf(a.turn * b.turn), a.at + a.turn * b.at }; }
Place back(const Place &p) { const Quaternion q = back(p.turn); return { q, q * (p.at * -1.0f) }; }
Place placeOf(const Matrix3D &m)
{
	Vector3 x(m[0][0], m[1][0], m[2][0]), z(m[0][2], m[1][2], m[2][2]);
	return { framed(x, z), m.Get_Translation() };
}

// A number for each of them that stays the same: from 0 to 1.
Real luck(UnsignedInt seed, UnsignedInt n)
{
	UnsignedInt h = seed * 2654435761u ^ (n + 0x9E3779B9u) * 2246822519u;
	h ^= h >> 15;
	h *= 3266489917u;
	h ^= h >> 13;
	return Real(h & 0xFFFFu) / 65535.0f;
}
// A slow unrest between -1 and 1.
Real drift(Real t, UnsignedInt seed)
{
	const Real p = luck(seed, 77u) * 40.0f;
	return 0.55f * sinf(t * 1.0f + p) + 0.30f * sinf(t * 1.73f + p * 2.1f) + 0.15f * sinf(t * 3.1f + p * 0.7f);
}

// ---- What moves by itself: a spring that comes to rest without swinging, one that does swing

struct Soft
{
	Vector3 x = NONE, v = NONE;
	void to(const Vector3 &goal, Real half, Real dt)
	{
		const Real y = 2.0f * 0.6931f / std::max(half, 1e-4f), e = expf(-y * dt);
		const Vector3 j0 = x - goal, j1 = v + j0 * y;
		x = goal + (j0 + j1 * dt) * e;
		v = (v - j1 * (y * dt)) * e;
	}
};
struct Spring
{
	Vector3 x = NONE, v = NONE;
	void run(Real stiff, Real damp, Real dt)
	{
		for (Int n = std::max(1, Int(ceilf(dt * 240.0f))), i = 0; i < n; ++i)
		{
			v = v + (x * -stiff - v * damp) * (dt / n);
			x = x + v * (dt / n);
		}
	}
};

// ---- Skeletons

enum Role { ROOT, PELVIS, SPINE, CHEST, NECK, HEAD, COLLAR, COLLAR_R, UPPER, UPPER_R, FORE_ARM, FORE_ARM_R, HAND, HAND_R, THIGH, THIGH_R, CALF, CALF_R, FOOT, FOOT_R, TOE, TOE_R, ROLES };

enum Hold : UnsignedByte { EMPTY, RIFLE, SCOPED, HEAVY, SPRAYER, LAUNCHER, PISTOL, PISTOLS, STAFF };

// What they carry, as FamModels*Soldiers.cpp draw it at rest.
struct Carried
{
	const char *model;		// what its name begins with
	const char *joint;
	Hold hold;
	Vector3 barrel, sights;	// where they point at rest
	Vector3 palm[2];		// where the palms go, left and right: along the barrel, to its left, up
	Real pad = 0.0f;		// what lies on the shoulder, along it
	Act second = AIM;		// how he uses his other weapon
};
const Vector3 OUTWARD(0.0f, -1.0f, 0.0f);
const Carried CARRIED[] = { // the first that fits
	{ "airngr", "BONE-GUN", RIFLE, OUTWARD, FORE, { Vector3(2.05f, 0.05f, -0.80f), Vector3(-0.12f, -0.30f, -0.58f) }, 0.0f, THROW },
	{ "nicnsci", "BONE-GUN", HEAVY, FORE, UP, { Vector3(1.40f, 0.0f, 1.62f), Vector3(-0.05f, -0.30f, -1.00f) } },
	{ "nicnsc", "BONE-GUN", RIFLE, FORE, UP, { Vector3(2.45f, 0.05f, -0.76f), Vector3(-0.15f, -0.30f, -0.66f) } },
	{ "uirgrdtox", "BONE-GUN", RIFLE, OUTWARD, FORE, { Vector3(2.55f, 0.05f, -0.72f), Vector3(-0.10f, -0.30f, -0.58f) } },
	{ "uirgrd", "BONE-GUN", RIFLE, OUTWARD, FORE, { Vector3(2.30f, 0.05f, -0.78f), Vector3(-0.15f, -0.30f, -0.58f) } },
	{ "uihero", "BONE-GUN", SCOPED, FORE, UP, { Vector3(2.75f, 0.05f, -0.92f), Vector3(-0.40f, -0.30f, -0.24f) } },
	{ "uimob", "BONE-AK47", RIFLE, OUTWARD, FORE, { Vector3(2.30f, 0.05f, -0.78f), Vector3(-0.15f, -0.30f, -0.58f) } },
	{ "aihero", "BONE_GUN", RIFLE, FORE, UP, { Vector3(3.95f, 0.05f, -0.72f), Vector3(1.50f, -0.30f, -0.88f) }, 0.0f, STAB },
	{ "aipfdr", "BONE-GUN", SCOPED, FORE, UP, { Vector3(2.80f, 0.05f, -0.50f), Vector3(0.32f, -0.30f, -0.60f) } },
	{ "aiofcr", "BONE_GUN", PISTOL, FORE, UP, { Vector3(0.05f, 0.30f, -0.50f), Vector3(0.0f, -0.25f, -0.38f) } },
	{ "aiciaoff", "BONE_GUN", PISTOL, FORE, UP, { Vector3(0.05f, 0.30f, -0.50f), Vector3(0.0f, -0.25f, -0.38f) } },
	{ "niofcr", "BONE_GUN", PISTOL, OUTWARD, FORE, { Vector3(0.05f, 0.30f, -0.62f), Vector3(0.0f, -0.25f, -0.50f) } },
	{ "aitech", "BIOGUNBONE", SPRAYER, FORE, UP, { Vector3(4.80f, 0.0f, 1.62f), Vector3(1.72f, -0.30f, -1.00f) } },
	{ "nimsst", "BONE_GUN", LAUNCHER, FORE, UP, { Vector3(3.30f, 0.10f, -1.15f), Vector3(0.28f, -0.30f, -1.10f) }, -1.3f },
	{ "nithnt", "BONE_GUN", LAUNCHER, FORE, UP, { Vector3(5.45f, 0.10f, -1.05f), Vector3(2.88f, -0.30f, -1.05f) }, 1.3f },
	{ "uitunf", "BONE-GUN", LAUNCHER, FORE, UP, { Vector3(6.25f, 0.10f, -1.05f), Vector3(4.62f, -0.30f, -1.05f) }, 2.6f },
	{ "uismsd", "BONE-GUN", LAUNCHER, FORE, UP, { Vector3(3.45f, 0.10f, -1.35f), Vector3(1.52f, -0.30f, -1.45f) }, -0.6f },
	{ "uipart2", "BONE-GUN", RIFLE, FORE, UP, { Vector3(3.40f, 0.05f, -0.62f), Vector3(0.65f, -0.30f, -0.80f) } },
	{ "uiprtsn3", "BONE-GUN", RIFLE, FORE, UP, { Vector3(5.20f, 0.05f, -0.62f), Vector3(2.75f, -0.30f, -0.80f) } },
	{ "uipart", "BONE-GUN01", PISTOLS, FORE, UP, { Vector3(-0.95f, 0.25f, -0.85f), Vector3(-0.95f, -0.25f, -0.85f) } },
	{ "ciunsl", "BONE-GUN", RIFLE, FORE, UP, { Vector3(4.80f, 0.05f, -0.72f), Vector3(2.02f, -0.30f, -0.98f) } },
	{ "uiwrkr", "BONE-GUN", STAFF, UP, FORE, { Vector3(2.60f, 0.0f, 0.0f), Vector3(-1.20f, 0.0f, 0.0f) } },
	{ "ciefmr1", "BONE-GUN", STAFF, UP, FORE, { Vector3(5.20f, 0.0f, 0.30f), Vector3(1.90f, 0.0f, 0.30f) } },
};

// GeneralsX @feature Jarrod Strachan 25/12/2026 How one of his kind goes: not everybody runs like a rifleman.
enum Manner : UnsignedByte { AS_ANYONE, CRAZED, RAGING, SNEAKING, DRILLED, LADEN, STOOPING };
struct Bearing
{
	Real step;		// the length of his strides against anyone's
	Real runs;		// at least this much, whatever his speed
	Real crouch, lean, bob; // how low he goes, how far forward (degrees), how much he rises and falls
};
const Bearing BEARINGS[] = {
	{ 1.00f, 0.0f, 0.00f, 0.0f, 1.00f },
	{ 0.74f, 1.0f, 0.10f, 5.0f, 1.55f },
	{ 0.90f, 0.7f, 0.00f, 4.0f, 1.25f },
	{ 0.94f, 0.5f, 0.85f, 11.0f, 0.45f },
	{ 0.94f, 0.4f, 0.00f, -7.0f, 1.05f },
	{ 0.86f, 0.0f, 0.28f, 5.0f, 1.15f },
	{ 0.80f, 0.3f, 0.30f, 12.0f, 0.80f },
};
struct Mannered { const char *model; Manner manner; };
const Mannered MANNERS[] = { // the first that fits
	{ "uitrst", CRAZED }, { "uiter", CRAZED },
	{ "uimob", RAGING },
	{ "uisabotr", SNEAKING }, { "uihjck", SNEAKING }, { "uihero", SNEAKING }, { "nihero", SNEAKING }, { "aipfdr", SNEAKING },
	{ "nicnsci", LADEN }, { "nicnsc", DRILLED }, { "niofcr", DRILLED },
	{ "nimsst", LADEN }, { "nithnt", LADEN }, { "uitunf", LADEN }, { "uismsd", LADEN }, { "uitech", LADEN }, { "aitech", LADEN },
	{ "uiwrkr", STOOPING }, { "cihmlss", STOOPING },
};

// What else there is: it goes with a part of him.
enum With : UnsignedByte { ITS_PARENT, WITH_CHEST, WITH_PELVIS, AS_ORIGINAL, WEAPON, WEAPON_LEFT, CASE, CASE_LID, DISH, CRATE, FINDER, BOTTLE, STONE, PACK, KNIFE, SMALL_GUN };
struct Other { const char *begins; With with; };
const Other OTHERS[] = {
	{ "BONE_CASE_LID", CASE_LID }, { "BONE_CASELID", CASE_LID }, { "BONE_CASE", CASE }, { "BONE_SATCOM", DISH }, { "BONE_COMSAT", DISH },
	{ "BONE_BOMBPACK", PACK }, { "BONE_BOX", CRATE }, { "BONE_MINED", FINDER }, { "BONE_BOTTLE", BOTTLE }, { "BONE_ROCK", STONE },
	{ "BONE_BCK_YOKE", WITH_CHEST }, { "BPURSE", WITH_CHEST }, { "BONE_BAG", WITH_PELVIS }, { "BONE_PACK", WITH_CHEST }, { "BONE_SIDEBAG", WITH_PELVIS },
	{ "BONE_KNIFE", KNIFE }, { "BONE_GUN", SMALL_GUN },
};

std::string upperCase(const char *s)
{
	std::string u = s;
	for (char &c : u)
		c = char(toupper((unsigned char)c));
	return u;
}
Bool begins(const std::string &s, const char *with) { return s.compare(0, strlen(with), with) == 0; }

// "AIRNGR L UPPERA": the ends of their names are cut off after 15 letters.
struct Named
{
	Int joint[ROLES];
	std::string who;
	Named(const PivotClass *p, Int count)
	{
		std::fill(joint, joint + ROLES, 0);
		std::vector<std::string> names(count);
		for (Int i = 0; i < count; ++i)
			names[i] = upperCase(p[i].Name);
		for (Int i = 1; i < count && who.empty(); ++i)
		{
			const size_t at = names[i].find(" L THI");
			if (at != std::string::npos)
				who = names[i].substr(0, at);
		}
		if (who.empty())
			return;
		static const struct { const char *name; Role role; } ENDS[] = {
			{ "", ROOT }, { " PELVIS", PELVIS }, { " SPINE", SPINE }, { " SPINE1", CHEST }, { " NECK", NECK }, { " HEAD", HEAD },
			{ " L CLAVICLE", COLLAR }, { " R CLAVICLE", COLLAR_R }, { " L UPPERARM", UPPER }, { " R UPPERARM", UPPER_R }, { " L FOREARM", FORE_ARM }, { " R FOREARM", FORE_ARM_R },
			{ " L HAND", HAND }, { " R HAND", HAND_R }, { " L THIGH", THIGH }, { " R THIGH", THIGH_R }, { " L CALF", CALF }, { " R CALF", CALF_R },
			{ " L FOOT", FOOT }, { " R FOOT", FOOT_R }, { " L TOE0", TOE }, { " R TOE0", TOE_R } };
		for (const auto &end : ENDS)
			for (Int i = 1; i < count && joint[end.role] == 0; ++i)
				if (names[i] == (who + end.name).substr(0, 15))
					joint[end.role] = i;
		if (joint[CHEST] == 0) // a trunk in one piece
			std::swap(joint[CHEST], joint[SPINE]);
	}
	Bool complete(Bool bends) const
	{
		for (const Int role : { ROOT, CHEST, HEAD, UPPER, UPPER_R, HAND, HAND_R, THIGH, THIGH_R, FOOT, FOOT_R })
			if (joint[role] == 0)
				return FALSE;
		return !bends || (joint[FORE_ARM] && joint[FORE_ARM_R] && joint[CALF] && joint[CALF_R]);
	}
};

std::vector<Matrix3D> atRest(const PivotClass *p, Int count)
{
	std::vector<Matrix3D> rest(count, Matrix3D(true));
	for (Int i = 1; i < count; ++i)
		Matrix3D::Multiply(rest[p[i].Parent->Index], p[i].BaseTransform, &rest[i]);
	return rest;
}

}

struct Joints
{
	Int count = 0;
	Int joint[ROLES];
	std::vector<Int> role;		// of each joint, or -1
	std::vector<Int> parent;
	std::vector<With> with;
	std::vector<Place> rest;
	Real unit = 1.0f;			// of the lengths below
	Real size = 1.0f;			// how much larger he is drawn
	Real leg = 0.0f;			// hip to ankle
	Real thigh[2], shin[2], upper[2], fore[2];
	Int hangs = 0;				// the joint a parachute holds him by
	const Carried *carried = nullptr;
	Manner manner = AS_ANYONE;
	Int gun = 0, gunLeft = 0;
	Int computer = 0, crate = 0, finder = 0, yoke = 0;
	std::vector<Int> thrown;
	Quaternion gunBack[2];		// from the frame of the weapon to its joint

	const Place &of(Int r) const { return rest[joint[r]]; }
};

namespace
{

// ---- A pose

struct Limb
{
	Vector3 end = NONE;			// arms: from the shoulder, as the chest sees it. Legs: the ankle, from between his feet
	Quaternion turn = still();	// arms: fingers along x, back of the hand along z. Legs: from how the foot stands at rest
	Vector3 bends = FORE;		// which way the elbow or the knee points
};
struct Pose
{
	Vector3 hips = NONE;		// from where they are at rest
	Quaternion pelvis = still(), chest = still(), head = still();
	Limb arm[2], leg[2];
	Vector3 gun = NONE;			// its joint, from between the shoulders, as the chest sees it
	Quaternion gunTurn = still(); // barrel along x, sights along z
	Real grip[2] = { 0.0f, 0.0f }; // how much a hand is on it
};
// The difference that is left of a change, dying away.
struct Fading
{
	Vector3 x = NONE, v = NONE;
	void begin(const Vector3 &difference, const Vector3 &speed) { x = difference; v = speed; }
	void run(Real half, Real dt)
	{
		const Real y = 2.0f * 0.6931f / half, e = expf(-y * dt);
		const Vector3 j1 = v + x * y;
		x = (x + j1 * dt) * e;
		v = (v - j1 * (y * dt)) * e;
	}
};
const Int FADINGS = 6 + 4 * 3;

// All that is in a pose, one after the other: points and turns.
template <class F> void walk(F f, Pose &a, Pose &b, Pose &c)
{
	Int n = 0;
	const auto point = [&](Vector3 &x, Vector3 &y, Vector3 &z) { f(n++, x, y, z); };
	const auto turn = [&](Quaternion &x, Quaternion &y, Quaternion &z) { f(n++, x, y, z); };
	point(a.hips, b.hips, c.hips);
	point(a.gun, b.gun, c.gun);
	turn(a.pelvis, b.pelvis, c.pelvis);
	turn(a.chest, b.chest, c.chest);
	turn(a.head, b.head, c.head);
	turn(a.gunTurn, b.gunTurn, c.gunTurn);
	for (Int i = 0; i < 2; ++i)
	{
		point(a.arm[i].end, b.arm[i].end, c.arm[i].end);
		turn(a.arm[i].turn, b.arm[i].turn, c.arm[i].turn);
		point(a.arm[i].bends, b.arm[i].bends, c.arm[i].bends);
		point(a.leg[i].end, b.leg[i].end, c.leg[i].end);
		turn(a.leg[i].turn, b.leg[i].turn, c.leg[i].turn);
		point(a.leg[i].bends, b.leg[i].bends, c.leg[i].bends);
	}
}
struct Difference // of b from a
{
	static Vector3 of(const Vector3 &a, const Vector3 &b) { return b - a; }
	static Vector3 of(const Quaternion &a, const Quaternion &b) { return logOf(b * back(a)); }
	static void add(Vector3 &a, const Vector3 &d) { a = a + d; }
	static void add(Quaternion &a, const Vector3 &d) { a = unitOf(expOf(d) * a); }
};

// An arm by its angles, in degrees: raised forwards, away from the body, the elbow bent, the forearm turned inwards.
Limb arm(const Joints &j, Int side, Real raised, Real away, Real bent, Real inwards = 0.0f, Real twist = 0.0f)
{
	const Real d = TAU / 360.0f, m = side ? -1.0f : 1.0f;
	const Quaternion shoulder = about(FORE, m * away * d) * about(LEFTWARD, -raised * d);
	const Vector3 down(0.0f, 0.0f, -1.0f);
	const Vector3 upper = shoulder * down;
	const Vector3 lower = shoulder * (about(UP, -m * inwards * d) * (about(LEFTWARD, -bent * d) * down));
	Limb l;
	l.end = upper * j.upper[side] + lower * j.fore[side];
	l.bends = unitOf(across(upper, unitOf(l.end, down)), shoulder * Vector3(-1.0f, 0.0f, 0.0f));
	if (bent < 8.0f)
		l.bends = shoulder * Vector3(-1.0f, m * 0.2f, 0.0f);
	const Vector3 outward = shoulder * (about(UP, -m * inwards * d) * Vector3(0.0f, m, 0.0f));
	l.turn = about(lower, m * twist * d) * framed(lower, outward);
	return l;
}
// An arm to a point, from the shoulder.
Limb reach(const Vector3 &to, const Vector3 &fingers, const Vector3 &knuckles, const Vector3 &elbow)
{
	Limb l;
	l.end = to;
	l.turn = framed(fingers, knuckles);
	l.bends = elbow;
	return l;
}

// ---- Falling: points held at their distances

enum Point { P_HIPS, P_NECK, P_CROWN, P_SHOULDER, P_SHOULDER_R, P_HIP, P_HIP_R, P_ELBOW, P_ELBOW_R, P_WRIST, P_WRIST_R, P_KNEE, P_KNEE_R, P_ANKLE, P_ANKLE_R, P_GRIP, P_MUZZLE, POINTS };
struct Trunk { Place pelvis, spine, chest; Vector3 shoulder[2], hip[2]; };
Int pelvisOf(const Joints &j) { return j.joint[PELVIS] ? PELVIS : ROOT; }
Trunk trunkOf(const Joints &j, const Pose &p)
{
	Trunk t;
	const Int hips = pelvisOf(j), low = j.joint[SPINE] ? SPINE : hips;
	t.pelvis = { p.pelvis, j.of(hips).at + p.hips };
	t.spine = { mix(p.pelvis, p.chest, 0.45f), t.pelvis.at + p.pelvis * (j.of(low).at - j.of(hips).at) };
	t.chest = { p.chest, t.spine.at + t.spine.turn * (j.of(CHEST).at - j.of(low).at) };
	for (Int i = 0; i < 2; ++i)
	{
		t.shoulder[i] = t.chest.at + p.chest * (j.of(UPPER + i).at - j.of(CHEST).at);
		t.hip[i] = t.pelvis.at + p.pelvis * (j.of(THIGH + i).at - j.of(hips).at);
	}
	return t;
}

struct Falling
{
	Vector3 x[POINTS], was[POINTS];
	struct Bar { UnsignedByte a, b; Real length; Bool atLeast; };
	std::vector<Bar> bars;
	Real time = 0.0f, rest = 0.0f;
	Vector3 gunUp = UP;
};

}

struct Figure::State
{
	Bool begun = FALSE;
	UnsignedInt seed = 0;
	Orders orders;
	UnsignedInt kind = 0;		// of what he does: a change of it is eased into
	Real since = 0.0f;			// that change
	Real clock = 0.0f, dt = 0.0f;

	UnsignedInt key = 0;		// of the pose wanted, in more detail
	Real half = 0.08f, lately = 0.0f; // of the easing; the dt before this one
	Real big = 1.0f;			// the scale in his place
	Pose out, before;			// as last shown
	Fading fading[FADINGS];
	Bool shown = FALSE;
	Bool late = FALSE;			// nobody has watched him for a while
	Bool asks = FALSE;			// apply() has to read the game's pose first
	Real grip[2] = { 0.0f, 0.0f };

	Vector3 speed = NONE;		// as he sees it, eased
	Real stride = 0.0f;			// where he is in it, 0 to 1
	Real turnSpeed = 0.0f, lean = 0.0f;
	Soft look, weight, sway;	// where he looks; which leg he stands on; how the weapon lags
	Spring kick, jolt;			// of the weapon; of the body
	UnsignedInt shots = 0;

	struct Planted { Vector3 at = NONE; Real yaw = 0.0f; Real step = 1.0f; Vector3 from = NONE; Real yawFrom = 0.0f; Bool good = FALSE; } foot[2]; // on the map

	std::optional<Falling> falling;
	std::vector<Place> joints;	// solved, about him
	Vector3 elbow[2] = { NONE, NONE }, along[2] = { UP, UP }; // which way they point, and the hands from the shoulders, as the chest sees it
	std::vector<Place> things;	// where what he carries was when he took to something else
	Real passed = 1.0f;			// how far it has got since then
	Act hadBy = STAND;
	Place weapon[2];
	Real sinceShot = 1000.0f;	// seconds
	Real level = 0.0f;			// the ground under him, against his feet
	Vector3 slope = UP;			// as he sees it

	Real ground(const Vector3 &at) const { return level - (slope.X * at.X + slope.Y * at.Y) / slope.Z; }
};

Figure::Figure() : m_state(new State) {}
Figure::~Figure() = default;
Figure::Figure(const Figure &o) : m_joints(o.m_joints), m_state(new State(*o.m_state)) {}

Bool Figure::driven() const { return m_state->begun; }
Int Figure::weapon() const { return m_joints->gun; }
Int Figure::finder() const { return m_joints->finder; }
std::vector<Int> Figure::thrown() const { return m_joints->thrown; }

// ---- What there is to move

std::vector<Missing> missingJoints(const PivotClass *p, Int count, Real unit)
{
	std::vector<Missing> all;
	const Named named(p, count);
	if (named.who.empty() || !named.complete(FALSE))
		return all;
	const std::vector<Matrix3D> rest = atRest(p, count);
	const auto add = [&](Role from, Role to, Role has, const char *name, Real along, const Vector3 &out) {
		for (Int side = 0; side < 2; ++side)
		{
			if (named.joint[has + side] != 0)
				continue;
			const Int parent = named.joint[from + side];
			const Vector3 a = rest[parent].Get_Translation(), b = rest[named.joint[to + side]].Get_Translation();
			Matrix3D away, base;
			rest[parent].Get_Orthogonal_Inverse(away);
			Matrix3D::Multiply(away, Matrix3D(mix(a, b, along) + out * unit), &base);
			all.push_back({ (named.who + (side ? " R " : " L ") + name).substr(0, 15), parent, base });
		}
	};
	add(UPPER, HAND, FORE_ARM, "FOREARM", 0.568f, Vector3(0.02f, 0.0f, 0.0f));
	add(THIGH, FOOT, CALF, "CALF", 0.49f, Vector3(0.22f, 0.0f, 0.0f));
	return all;
}

std::unique_ptr<Figure> Figure::of(const PivotClass *p, Int count, const char *modelName, Real size, UnsignedInt seed)
{
	const Named named(p, count);
	if (named.who.empty() || !named.complete(TRUE))
		return nullptr;
	std::shared_ptr<Joints> made(new Joints);
	Joints &j = *made;
	j.count = count;
	std::copy(named.joint, named.joint + ROLES, j.joint);
	j.size = size;
	j.role.assign(count, -1);
	j.parent.assign(count, 0);
	j.with.assign(count, ITS_PARENT);
	for (const Matrix3D &m : atRest(p, count))
		j.rest.push_back(placeOf(m));
	for (Int r = 0; r < ROLES; ++r)
		if (j.joint[r] != 0)
			j.role[j.joint[r]] = r;
	const auto distance = [&](Int a, Int b) { return lengthOf(j.of(a).at - j.of(b).at); };
	for (Int i = 0; i < 2; ++i)
	{
		j.upper[i] = distance(UPPER + i, FORE_ARM + i);
		j.fore[i] = distance(FORE_ARM + i, HAND + i);
		j.thigh[i] = distance(THIGH + i, CALF + i);
		j.shin[i] = distance(CALF + i, FOOT + i);
	}
	j.leg = j.of(THIGH).at.Z - j.of(FOOT).at.Z;
	if (j.leg < 0.5f)
		return nullptr;
	j.unit = j.leg / 7.18f;

	const std::string model = upperCase(modelName);
	for (const Carried &c : CARRIED)
		if (begins(model, upperCase(c.model).c_str()))
		{
			j.carried = &c;
			break;
		}
	for (const Mannered &m : MANNERS)
		if (begins(model, upperCase(m.model).c_str()))
		{
			j.manner = m.manner;
			break;
		}
	for (Int i = 1; i < count; ++i)
	{
		j.parent[i] = p[i].Parent->Index;
		const std::string name = upperCase(p[i].Name);
		if (name == "PARA_MAN")
			j.hangs = i;
		Bool onHim = FALSE;
		for (Int up = i; up != 0; up = p[up].Parent->Index)
			onHim = onHim || j.role[up] >= 0;
		if (j.carried != nullptr && name == j.carried->joint)
			j.gun = i;
		else if (j.carried != nullptr && j.carried->hold == PISTOLS && name == "BONE-GUN02")
			j.gunLeft = i;
		else if (!onHim)
		{
			// The whole of the tree hangs on one joint, which moves nothing.
			const auto isTrunk = [&](Int k) { return k == 0 || (j.parent[k] == 0 && j.with[k] == ITS_PARENT); };
			const Bool trunk = p[i].Parent->Index == 0 && (name.find("MAINR") != std::string::npos || name.find("_ROOT") != std::string::npos || name.find("_MAIN") != std::string::npos || begins(name, "DUM - MVR"));
			if (!trunk && (isTrunk(j.parent[i]) || j.with[j.parent[i]] == AS_ORIGINAL))
				j.with[i] = AS_ORIGINAL;
			for (const Other &other : OTHERS)
				if (begins(name, other.begins))
				{
					j.with[i] = other.with;
					break;
				}
			if (j.with[i] == CASE)
				j.computer = i;
			else if (j.with[i] == CRATE)
				j.crate = i;
			else if (j.with[i] == FINDER)
				j.finder = i;
			else if (name.find("YOKE") != std::string::npos)
				j.yoke = i;
			if (j.with[i] == BOTTLE || j.with[i] == STONE)
				j.thrown.push_back(i);
		}
	}
	if (j.gun != 0)
	{
		j.with[j.gun] = WEAPON;
		j.gunBack[0] = back(framed(j.carried->barrel, j.carried->sights)) * j.rest[j.gun].turn;
	}
	else
		j.carried = nullptr;
	if (j.gunLeft != 0)
	{
		j.with[j.gunLeft] = WEAPON_LEFT;
		j.gunBack[1] = back(framed(j.carried->barrel, j.carried->sights)) * j.rest[j.gunLeft].turn;
	}

	std::unique_ptr<Figure> figure(new Figure);
	figure->m_joints = made;
	figure->m_state->seed = seed;
	figure->m_state->joints.assign(count, Place());
	return figure;
}

namespace
{

// ---- Walking and running

struct Foot
{
	Real ahead, high, tips;	// of the ankle, above where it is on the flat; the toes down, in degrees
};
// at: 0 when the heel comes down, 1 when it does again. length: of two steps; down: how much of that time it is on the ground.
Foot footAt(Real at, Real length, Real down, Real lift, Real strike, Real push, Real back_, Real u)
{
	at -= floorf(at);
	// Rolling over the heel, then over the ball of the foot, which stays where it is.
	const auto rolled = [u](Real ahead, Real tips) {
		Foot f = { ahead, 0.0f, tips };
		const Real a = tips * TAU / 360.0f;
		if (tips > 0.0f) // over the ball: 1.15 ahead of the ankle, 0.7 below it
		{
			f.ahead += u * (1.15f - 1.15f * cosf(a) + 0.70f * sinf(a));
			f.high = u * (1.15f * sinf(a) + 0.70f * cosf(a) - 0.70f);
		}
		else // over the heel: 0.45 behind it
		{
			f.ahead += u * (-0.45f + 0.45f * cosf(a) + 0.70f * sinf(a));
			f.high = u * (0.45f * sinf(-a) + 0.70f * cosf(a) - 0.70f);
		}
		return f;
	};
	const Real reach = length * down * 0.5f;
	if (at < down)
	{
		const Real t = at / down;
		const Real tips = -strike * (1.0f - between(t, 0.0f, 0.22f)) + push * between(t, 0.50f, 1.05f);
		return rolled(reach - 2.0f * reach * t + back_, tips);
	}
	const Real t = (at - down) / (1.0f - down);
	const Foot off = rolled(-reach + back_, push * between(1.0f, 0.50f, 1.05f)), on = rolled(reach + back_, -strike);
	// It leaves and lands as fast as the ground goes by.
	const Real v = -length * (1.0f - down) * 0.8f, t2 = t * t, t3 = t2 * t;
	Foot f;
	f.ahead = off.ahead * (2.0f * t3 - 3.0f * t2 + 1.0f) + v * (t3 - 2.0f * t2 + t) + on.ahead * (3.0f * t2 - 2.0f * t3) + v * (t3 - t2);
	const Real arc = sinf(TAU * 0.5f * powf(t, 0.75f));
	f.high = mix(off.high, on.high, smooth(t)) + lift * arc * arc;
	f.tips = mix(off.tips * (1.0f + 0.35f * sinf(TAU * 0.5f * std::min(t * 2.0f, 1.0f))), on.tips, smooth(t * 1.1f));
	return f;
}

struct Stride
{
	Real length, down, runs;
};
Stride strideOf(const Joints &j, const Orders &o, Real speed)
{
	const Real v = speed / j.leg * 0.92f; // metres a second, were he a man
	Stride s;
	s.runs = o.loaded ? 0.35f * between(v, 1.6f, 2.6f) : o.flees || o.burns ? std::max(0.6f, between(v, 1.2f, 1.8f)) : between(v, 1.55f, 2.15f);
	const Bearing &b = BEARINGS[j.manner];
	if (!o.loaded && !o.hurt)
		s.runs = std::max(s.runs, b.runs);
	const Real walk = 0.72f + 0.52f * v, run = 0.92f + 0.52f * v;
	s.length = mix(walk, run, s.runs) * (o.hurt ? 0.80f : 1.0f) * (o.loaded || o.flees ? 0.84f : 1.0f) * mix(1.0f, b.step, s.runs) * j.leg / 0.92f;
	s.down = mix(0.62f, std::clamp(0.47f - 0.035f * v, 0.30f, 0.42f), s.runs);
	return s;
}

}

// One frame of one of them.
struct Figure::Mover
{
	State &s;
	const Joints &j;
	const Orders &o;
	const Real u;		// a length of 1 in the numbers below
	Pose t;				// what is wanted

	Mover(State &state, const Joints &joints) : s(state), j(joints), o(state.orders), u(joints.unit) {}

	Hold hold() const { return j.carried && o.armed ? j.carried->hold : EMPTY; }
	Real chance(UnsignedInt n) const { return luck(s.seed, n); }

	// ---- The weapon

	// grip: where the right hand holds it, from between the shoulders; level: 0 as the chest is turned, 1 as he is.
	void holds(const Vector3 &grip, const Vector3 &barrel, const Vector3 &sights, Real level, Real left = 1.0f, Real right = 1.0f)
	{
		const Quaternion body = mix(t.chest, still(), level), away = back(t.chest) * body;
		const Quaternion kicked = about(LEFTWARD, -s.kick.x.Z) * about(UP, s.kick.x.Y);
		t.gunTurn = unitOf(away * framed(barrel, sights) * kicked);
		const Vector3 palm = (j.carried ? j.carried->palm[RIGHT] : NONE) - Vector3(-0.12f, -0.30f, -0.58f);
		t.gun = away * (grip * u) - t.gunTurn * (palm * u + FORE * (s.kick.x.X * u));
		t.grip[LEFT] = left;
		t.grip[RIGHT] = right;
	}
	// A tube on the right shoulder.
	void shoulders(const Vector3 &barrel, Real level, Real along, Real left)
	{
		const Quaternion body = mix(t.chest, still(), level), away = back(t.chest) * body;
		t.gunTurn = unitOf(away * framed(barrel, UP) * about(LEFTWARD, -s.kick.x.Z));
		t.gun = Vector3(0.15f, -1.72f, 0.98f) * u - t.gunTurn * (FORE * ((j.carried->pad + along + s.kick.x.X) * u));
		t.grip[LEFT] = left;
		t.grip[RIGHT] = 1.0f;
	}
	// On his back, both hands free.
	void slings()
	{
		const Hold h = hold();
		if (h == EMPTY)
			return;
		if (h == PISTOL || h == PISTOLS) // at his belt
		{
			t.gunTurn = framed(Vector3(-0.15f, 0.0f, -1.0f), FORE);
			t.gun = Vector3(0.1f, -1.75f, -4.3f) * u;
		}
		else
		{
			t.gunTurn = framed(Vector3(0.05f, 0.62f, 0.78f), Vector3(-1.0f, 0.0f, 0.0f));
			t.gun = Vector3(-1.75f, -0.9f, -2.0f) * u - t.gunTurn * (FORE * ((h == LAUNCHER ? j.carried->pad : 0.8f) * u));
		}
		t.grip[LEFT] = t.grip[RIGHT] = 0.0f;
	}

	// How he has it when he is not about to use it. runs: 0 standing or walking, 1 running.
	void carries(Real runs)
	{
		const Vector3 lag = s.sway.x;
		const Real breath = 0.05f * sinf(s.clock * 1.6f + chance(3) * 6.0f);
		switch (hold())
		{
		case RIFLE:
		case SCOPED:
			holds(mix(Vector3(1.55f, -1.15f, -2.05f + breath), Vector3(1.75f, -1.35f, -2.15f), runs) + lag, mix(Vector3(0.70f, 0.58f, -0.34f), Vector3(0.52f, 0.80f, 0.16f), runs), mix(Vector3(0.45f, -0.15f, 1.0f), Vector3(0.55f, -0.30f, 0.85f), runs), 0.6f);
			break;
		case HEAVY:
			holds(mix(Vector3(0.95f, -1.55f, -3.05f + breath), Vector3(0.95f, -1.55f, -2.80f), runs) + lag, Vector3(0.93f, 0.28f, -0.22f), UP, 0.6f);
			break;
		case SPRAYER:
			holds(mix(Vector3(0.10f, -1.70f, -3.30f + breath), Vector3(0.10f, -1.70f, -3.10f), runs) + lag, Vector3(0.95f, 0.20f, -0.20f), UP, 0.6f);
			break;
		case LAUNCHER:
			shoulders(mix(Vector3(0.93f, 0.12f, 0.34f + breath * 0.3f), Vector3(0.96f, 0.10f, 0.24f + lag.Z * 0.2f), runs), 0.5f, 0.3f, runs < 0.5f ? 1.0f : 0.0f);
			break;
		case PISTOL:
		case PISTOLS:
			if (runs > 0.5f)
				holds(Vector3(1.9f, -1.75f, -2.1f) + lag, Vector3(0.80f, 0.10f, 0.55f), Vector3(-0.5f, 0.0f, 0.8f), 0.4f, hold() == PISTOLS ? 1.0f : 0.0f);
			else
				holds(Vector3(1.1f, -2.0f, -3.9f + breath) + lag, Vector3(0.62f, 0.10f, -0.78f), Vector3(0.78f, 0.0f, 0.62f), 0.4f, hold() == PISTOLS ? 1.0f : 0.0f);
			break;
		case STAFF: // over the shoulder
			holds(Vector3(1.75f, -1.55f, -2.0f) + lag, Vector3(-0.62f, -0.14f, 0.76f), Vector3(0.76f, 0.0f, 0.62f), 0.3f, 0.0f);
			break;
		default:
			t.grip[LEFT] = t.grip[RIGHT] = 0.0f;
			break;
		}
	}
	void aims()
	{
		const Vector3 unrest = Vector3(0.0f, drift(s.clock * 0.9f, s.seed) * 0.012f, drift(s.clock * 1.1f, s.seed + 1u) * 0.012f);
		const Vector3 ahead = FORE + unrest;
		switch (hold())
		{
		case RIFLE:
		case SCOPED:
			holds(Vector3(2.35f, -0.85f, 0.30f), ahead, UP, 1.0f);
			break;
		case HEAVY:
			holds(Vector3(1.25f, -1.45f, -2.75f), ahead, UP, 1.0f);
			break;
		case SPRAYER:
			holds(Vector3(0.25f, -1.75f, -3.0f), ahead, UP, 1.0f);
			break;
		case LAUNCHER:
			shoulders(ahead, 1.0f, 0.0f, 1.0f);
			break;
		case PISTOL:
			holds(Vector3(4.0f, -0.25f, 0.10f), ahead, UP, 1.0f);
			break;
		case PISTOLS:
			holds(Vector3(4.0f, -1.35f, 0.0f), ahead, UP, 1.0f);
			break;
		default:
			break;
		}
	}

	// ---- The feet

	Vector3 toMap(const Vector3 &p) const
	{
		Vector3 q;
		Matrix3D::Transform_Vector(o.place, p * (j.size * s.big), &q);
		return q;
	}
	Vector3 fromMap(const Vector3 &p) const
	{
		Vector3 q;
		Matrix3D::Inverse_Transform_Vector(o.place, p, &q);
		return q * (1.0f / (j.size * s.big));
	}
	Real heading() const { return atan2f(o.place[1][0], o.place[0][0]); }
	static Real wrapped(Real a) { return a - TAU * floorf(a / TAU + 0.5f); }

	// He stands with an ankle here and one there; a foot that is far from it takes a step.
	void stands(const Vector3 &left, const Vector3 &right, Real leftOut, Real rightOut, Real rightTips = 0.0f, Real quick = 0.30f)
	{
		const Vector3 want[2] = { left * u, right * u };
		const Real out[2] = { leftOut, rightOut };
		const Real rest = j.of(FOOT).at.Z;
		Vector3 middle = NONE;
		for (Int i = 0; i < 2; ++i)
		{
			State::Planted &f = s.foot[i];
			const Vector3 goal = toMap(Vector3(want[i].X, want[i].Y, 0.0f));
			const Real yaw = heading() + out[i] * TAU / 360.0f;
			if (!f.good)
			{
				const Vector3 now = s.out.leg[i].end;
				f.at = s.shown ? toMap(Vector3(now.X, now.Y, 0.0f)) : goal;
				const Vector3 toes = s.out.leg[i].turn * FORE;
				f.yaw = s.shown ? heading() + atan2f(toes.Y, toes.X) : yaw;
				f.step = 1.0f;
				f.good = TRUE;
			}
			State::Planted &other = s.foot[1 - i];
			const Real wide = lengthOf(Vector3(goal.X - f.at.X, goal.Y - f.at.Y, 0.0f)) / (u * j.size * s.big), turn = fabsf(wrapped(yaw - f.yaw));
			if (f.step >= 1.0f && (!other.good || other.step >= 0.72f) && (wide > 0.55f || turn > 0.40f))
			{
				f.step = 0.0f;
				f.from = f.at;
				f.yawFrom = f.yaw;
			}
			Real lift = 0.0f;
			if (f.step < 1.0f)
			{
				f.step = std::min(f.step + s.dt / quick, 1.0f);
				const Real k = smooth(f.step);
				f.at = mix(f.from, goal, k);
				f.yaw = f.yawFrom + wrapped(yaw - f.yawFrom) * k;
				lift = sinf(f.step * TAU * 0.5f) * 0.62f * u;
			}
			Limb &leg = t.leg[i];
			leg.end = fromMap(f.at);
			leg.end.Z = rest + s.ground(leg.end) + lift;
			const Real toes = wrapped(f.yaw - heading());
			leg.turn = slopes() * about(UP, toes) * about(LEFTWARD, lift / u * 0.35f);
			leg.bends = about(UP, toes * 0.75f) * Vector3(1.0f, i ? -0.12f : 0.12f, 0.0f);
			middle = middle + leg.end * 0.5f - want[i] * 0.5f;
		}
		if (rightTips > 0.0f)
		{
			t.leg[RIGHT].turn = t.leg[RIGHT].turn * about(LEFTWARD, rightTips * TAU / 360.0f);
			t.leg[RIGHT].end.Z += u * (1.15f * sinf(rightTips * TAU / 360.0f) + 0.70f * cosf(rightTips * TAU / 360.0f) - 0.70f);
		}
		t.hips.X += middle.X;
		t.hips.Y += middle.Y;
		t.hips.Z += std::min(s.ground(t.leg[0].end), s.ground(t.leg[1].end)) * 0.7f + s.ground(NONE) * 0.3f;
	}
	Quaternion slopes() const
	{
		const Vector3 axis = cross(UP, s.slope);
		const Real sine = lengthOf(axis);
		return sine < 1e-4f ? still() : about(axis * (1.0f / sine), std::min(asinf(std::min(sine, 1.0f)), 0.6f));
	}

	// The legs of one who goes, and what they do to his hips. Returns how much he runs.
	Real goes(Real crouch)
	{
		const Real speed = lengthOf(Vector3(s.speed.X, s.speed.Y, 0.0f));
		const Stride stride = strideOf(j, o, speed);
		const Vector3 way = speed > 0.01f ? Vector3(s.speed.X / speed, s.speed.Y / speed, 0.0f) : FORE;
		const Quaternion toWay = about(UP, std::clamp(atan2f(way.Y, fabsf(way.X)), -0.9f, 0.9f) * (way.X < 0.0f ? -1.0f : 1.0f));
		const Real r = stride.runs, rest = j.of(FOOT).at.Z;
		const Bearing &b = BEARINGS[j.manner];
		crouch += b.crouch * r;
		for (Int i = 0; i < 2; ++i)
		{
			const Bool lame = o.hurt && i == RIGHT;
			const Foot f = footAt(s.stride + (i ? 0.5f : 0.0f), stride.length, stride.down * (lame ? 0.86f : 1.0f), u * mix(0.75f, 2.9f, r) * (lame ? 0.35f : 1.0f), mix(20.0f, 8.0f, r), mix(34.0f, 48.0f, r) * (lame ? 0.4f : 1.0f), -u * mix(0.1f, 0.55f, r), u);
			const Real wide = u * mix(0.62f, 0.34f, r) * (i ? -1.0f : 1.0f);
			Limb &leg = t.leg[i];
			leg.end = way * f.ahead + Vector3(j.of(THIGH).at.X * 0.6f, wide, 0.0f);
			leg.end.Z = rest + s.ground(leg.end) + f.high;
			leg.turn = slopes() * about(UP, (i ? -0.12f : 0.12f)) * toWay * about(LEFTWARD, f.tips * TAU / 360.0f * (way.X < -0.3f ? -0.5f : 1.0f));
			leg.bends = toWay * Vector3(1.0f, i ? -0.10f : 0.10f, 0.0f);
			s.foot[i].good = FALSE;
		}
		// Down on each foot, over to it, the hip of the other leg reaching ahead.
		const Real on = s.stride - stride.down * 0.5f; // the middle of the left foot's time on the ground
		const Real beat = cosf(TAU * 2.0f * on), side = cosf(TAU * on);
		t.hips.Z = -u * (crouch + mix(0.22f, 0.62f, r)) + u * beat * mix(0.13f, -0.30f, r) * mix(1.0f, b.bob, r) + (o.hurt ? -u * 0.35f * clamp01(-side) : 0.0f) + s.ground(NONE);
		t.hips.Y = u * side * mix(0.26f, 0.12f, r);
		t.hips.X = u * mix(0.05f, 0.25f, r);
		const Real swing = sinf(TAU * on);
		t.pelvis = turned(swing * mix(7.0f, 10.0f, r), mix(2.0f, 9.0f, r), side * mix(4.0f, 5.0f, r));
		const Real bank = std::clamp(s.turnSpeed * speed / u * 0.5f, -13.0f, 13.0f);
		t.chest = turned(-swing * mix(6.0f, 11.0f, r), mix(3.0f, 14.0f, r) + b.lean * r + s.lean + (o.hurt ? 12.0f : 0.0f) + crouch * 7.0f, -side * mix(1.5f, 2.5f, r) - bank + (o.hurt ? 6.0f * clamp01(-side) : 0.0f));
		t.head = turned(s.look.x.X * 0.6f, mix(0.0f, 3.0f, r) - std::max(b.lean, 0.0f) * 0.5f * r + (o.hurt ? 8.0f : 0.0f), -bank * 0.4f);
		// What he carries comes after him.
		s.sway.to(Vector3(-0.05f * beat * r, 0.10f * swing, mix(0.05f, 0.20f, r) * -beat), 0.045f, s.dt);
		return r;
	}
	// Arms with nothing in them, across from the legs.
	void swings(Real r, Int side)
	{
		if (side == RIGHT && j.computer != 0) // his case hangs from it
		{
			t.arm[side] = arm(j, side, 4.0f - 9.0f * cosf(TAU * (s.stride + 0.38f)), 9.0f, 9.0f + 6.0f * r);
			return;
		}
		const Real on = s.stride + (side ? 0.5f : 0.0f) - 0.12f;
		const Real k = -cosf(TAU * on); // ahead when his foot on that side is behind
		const Real wide = o.hurt ? 0.5f : 1.0f;
		t.arm[side] = arm(j, side, mix(3.0f, 2.0f, r) + k * mix(23.0f, 44.0f, r) * wide, mix(6.0f, 14.0f, r), mix(18.0f + 9.0f * k, 88.0f + 20.0f * k, r), mix(4.0f, 24.0f, r));
	}

	// ---- What he does

	void looksAbout(Real often)
	{
		const UnsignedInt glance = UnsignedInt((s.clock + chance(5) * 9.0f) / 2.9f);
		const Bool aside = luck(s.seed + glance, 11) < often;
		s.look.to(aside ? Vector3((luck(s.seed + glance, 12) - 0.5f) * 116.0f, (luck(s.seed + glance, 13) - 0.4f) * 14.0f, 0.0f) : NONE, 0.13f, s.dt);
	}

	void stand(UnsignedInt gesture)
	{
		// Over one leg, then the other.
		const UnsignedInt shift = UnsignedInt((s.clock + chance(6) * 20.0f) / 6.5f);
		const Real over = luck(s.seed + shift, 21) * 1.7f - 0.85f;
		s.weight.to(Vector3(0.0f, over, 0.0f), 0.42f, s.dt);
		const Real w = s.weight.x.Y, breath = sinf(s.clock * (o.hurt ? 3.1f : 1.6f) + chance(3) * 6.0f);
		const Bool armed = hold() != EMPTY && hold() != STAFF;
		looksAbout(armed ? 0.75f : 0.55f);
		t.hips = Vector3(0.0f, w * 0.42f, -0.10f - 0.12f * fabsf(w) - (armed ? 0.16f : 0.0f)) * u;
		const Real wide = armed ? 1.12f : 0.92f, ahead = armed ? 0.55f : 0.22f;
		stands(Vector3(ahead, wide, 0.0f), Vector3(-ahead - 0.1f, -wide, 0.0f), 11.0f, armed ? -26.0f : -13.0f);
		const Real twist = armed ? -8.0f : 0.0f;
		t.pelvis = turned(twist + w * 3.0f, 1.0f, -w * 4.5f);
		t.chest = turned(twist * 0.6f + s.look.x.X * 0.24f, (armed ? 5.0f : 1.5f) - breath * (o.hurt ? 2.6f : 1.1f) + s.lean + (o.hurt ? 15.0f : 0.0f), w * 2.6f + (o.hurt ? 5.0f : 0.0f));
		t.head = turned(s.look.x.X * 0.92f, s.look.x.Y + 1.0f - s.lean * 0.3f + (o.hurt ? 9.0f : 0.0f), s.look.x.X * 0.03f);
		s.sway.to(NONE, 0.12f, s.dt);
		if (o.loaded)
			embraces();
		else if (o.sweeps)
			sweeps();
		else if (j.yoke != 0)
			steadies();
		else if (hold() == EMPTY || hold() == STAFF || hold() == PISTOL)
		{
			carries(0.0f);
			for (Int i = hold() == EMPTY ? 0 : 1; i < 2; ++i)
				rests(hold() == EMPTY ? i : LEFT, gesture, breath);
		}
		else
		{
			carries(0.0f);
			if (gesture == 1 && (hold() == RIFLE || hold() == SCOPED)) // ready, where he looks
			{
				const Quaternion where = turned(s.look.x.X * 0.45f, 0.0f);
				holds(Vector3(1.95f, -1.05f, -0.95f + breath * 0.05f), where * Vector3(0.96f, 0.10f, -0.26f), UP, 0.8f);
			}
			else if (gesture == 2 && hold() == RIFLE) // muzzle up
				holds(Vector3(1.35f, -1.75f, -2.35f + breath * 0.05f), Vector3(0.36f, 0.10f, 0.93f), Vector3(-0.93f, 0.0f, 0.36f), 0.6f, 0.0f);
			if (t.grip[LEFT] < 0.5f)
				rests(LEFT, 0, breath);
		}
		if (j.manner == RAGING)
			rages(0.0f);
		else if (j.manner == CRAZED) // cannot keep still
		{
			const Real rock = s.clock * 5.1f + chance(8) * 6.0f;
			t.hips.Z -= u * (0.16f + 0.13f * sinf(rock));
			t.chest = t.chest * turned(5.0f * sinf(rock * 0.5f), 7.0f + 4.0f * sinf(rock), 4.0f * sinf(rock * 0.37f));
			t.head = t.head * turned(16.0f * sinf(rock * 0.71f), 4.0f * sinf(rock * 1.3f), 7.0f * sinf(rock * 0.43f));
		}
	}
	// A free arm of one who stands about.
	void rests(Int side, UnsignedInt gesture, Real breath)
	{
		const Real m = side ? -1.0f : 1.0f, d = drift(s.clock * 0.7f, s.seed + side) * 3.0f;
		if (side == RIGHT && j.computer != 0)
			t.arm[side] = arm(j, side, 2.0f + breath, 7.0f, 8.0f);
		else if (o.hurt && side == LEFT)
			t.arm[side] = arm(j, side, 16.0f + breath, 10.0f, 98.0f, 52.0f); // to his ribs
		else if (gesture == 2)
			t.arm[side] = reach(Vector3(-0.15f, m * 0.10f, -4.2f) * u, Vector3(0.35f, -m * 0.75f, -0.45f), Vector3(-0.3f, m * 0.9f, 0.3f), Vector3(-0.5f, m, 0.1f)); // on his hips
		else if (gesture == 3)
			t.arm[side] = reach(Vector3(1.55f, -m * 1.75f, -1.75f + (side ? 0.35f : 0.0f) + breath * 0.05f) * u, Vector3(0.05f, -m, 0.12f), Vector3(0.95f, 0.0f, 0.2f), Vector3(0.35f, m * 0.7f, -1.0f)); // folded
		else if (gesture == 4 && side == RIGHT)
			t.arm[side] = reach(Vector3(0.75f, m * -0.55f, 1.55f + d * 0.03f) * u, Vector3(-0.2f, -m * 0.5f, 0.85f), Vector3(0.6f, m * 0.8f, 0.0f), Vector3(0.3f, m, -0.6f)); // a hand to his head
		else
			t.arm[side] = arm(j, side, 4.0f + d + breath, 7.0f, 17.0f + d, 8.0f);
	}
	// A crate before his chest.
	void embraces()
	{
		t.grip[LEFT] = t.grip[RIGHT] = 0.0f;
		slings();
		for (Int i = 0; i < 2; ++i)
		{
			const Real m = i ? -1.0f : 1.0f;
			t.arm[i] = reach(back(t.chest) * mix(t.chest, still(), 0.5f) * (Vector3(3.3f, m * 0.95f, -3.4f) * u), Vector3(0.75f, -m * 0.55f, 0.25f), Vector3(0.1f, m * 0.8f, -0.55f), Vector3(-0.5f, m * 0.6f, -1.0f));
		}
	}
	// A yoke over his shoulders.
	void steadies()
	{
		for (Int i = 0; i < 2; ++i)
		{
			const Real m = i ? -1.0f : 1.0f;
			t.arm[i] = reach(Vector3(0.85f, m * 2.1f, 0.35f) * u, Vector3(-0.4f, m * 0.3f, 0.8f), Vector3(0.7f, m * 0.5f, 0.2f), Vector3(0.2f, m * 0.5f, -1.0f));
		}
	}
	void sweeps()
	{
		slings();
		const Vector3 grip[2] = { Vector3(-1.05f, 0.0f, 1.62f), Vector3(-2.75f, 0.0f, 3.95f) };
		for (Int i = 0; i < 2; ++i)
		{
			const Place f = finder();
			const Vector3 to = f.at + f.turn * (grip[i] * u) - shoulderOf(i);
			t.arm[i] = reach(back(t.chest) * to, back(t.chest) * (f.turn * Vector3(0.55f, i ? 0.3f : -0.3f, -0.7f)), back(t.chest) * (f.turn * Vector3(0.6f, 0.0f, 0.6f)), Vector3(-0.6f, i ? -0.7f : 0.7f, -0.7f));
		}
	}
	Place finder() const { return { turned(30.0f * sinf(s.clock * 2.3f), 0.0f), about(UP, 0.45f * sinf(s.clock * 2.3f)) * (Vector3(3.3f, -0.3f, 3.95f) * u) + UP * s.ground(FORE * (5.0f * u)) }; }
	// Where a shoulder is with the trunk as it is wanted.
	Vector3 shoulderOf(Int side) const { return trunkOf(j, t).shoulder[side]; }

	// Out of his mind: both arms up and thrown about, his body going one way and another, his head back; now and
	// then he shakes his fists at whatever is before him, or beats his head.
	void raves(Real r)
	{
		const Real beat = s.clock * 9.3f + chance(8) * 6.0f, slow = s.clock * 1.7f + chance(9) * 6.0f;
		const UnsignedInt fit = UnsignedInt((s.clock + chance(10) * 20.0f) / 1.6f);
		const Real into = (s.clock + chance(10) * 20.0f) / 1.6f - Real(fit), much = between(into, 0.0f, 0.2f) * (1.0f - between(into, 0.8f, 1.0f));
		const Real what = luck(s.seed + fit * 17u, 41), fists = what < 0.30f ? much : 0.0f, head = what > 0.86f ? much : 0.0f;
		for (Int i = 0; i < 2; ++i)
		{
			const Real k = sinf(beat + i * 2.3f + 0.7f * sinf(slow)), q = sinf(beat * 0.71f + i * 1.9f + 1.1f), m = i ? -1.0f : 1.0f;
			t.arm[i] = arm(j, i, mix(150.0f + 20.0f * k, 98.0f + 34.0f * k, fists), mix(24.0f + 17.0f * q, 12.0f, fists), mix(34.0f + 28.0f * q, 74.0f + 34.0f * k, fists), 12.0f * k, 40.0f * q);
			const Limb beats = reach(Vector3(0.55f, m * -0.50f, 1.75f + 0.25f * k) * u, Vector3(-0.2f, -m * 0.5f, 0.85f), Vector3(0.6f, m * 0.8f, 0.0f), Vector3(0.5f, m, -0.1f));
			t.arm[i].end = mix(t.arm[i].end, beats.end, head);
			t.arm[i].turn = mix(t.arm[i].turn, beats.turn, head);
			t.arm[i].bends = mix(t.arm[i].bends, beats.bends, head);
		}
		t.grip[LEFT] = t.grip[RIGHT] = 0.0f;
		t.pelvis = t.pelvis * turned(6.0f * sinf(slow * 1.3f) * r, 0.0f, 4.0f * sinf(slow * 2.1f) * r);
		t.chest = t.chest * turned(13.0f * sinf(slow * 1.9f), 7.0f * sinf(slow * 2.7f), 9.0f * sinf(slow * 1.4f + 1.0f));
		t.head = t.head * turned(20.0f * sinf(slow * 3.1f), mix(-14.0f, 6.0f, std::max(fists, head)) + 9.0f * sinf(beat * 0.6f), 13.0f * sinf(slow * 2.3f + 2.0f));
	}
	// One of an angry crowd: a weapon or a fist goes up, over and over.
	void rages(Real r)
	{
		const UnsignedInt fit = UnsignedInt((s.clock + chance(10) * 20.0f) / 2.1f);
		if (luck(s.seed + fit * 17u, 42) > 0.62f)
			return;
		const Real k = sinf(s.clock * 8.2f + chance(8) * 6.0f), up = 0.5f + 0.5f * k;
		if ((hold() == RIFLE || hold() == PISTOL) && j.manner == RAGING)
		{
			holds(Vector3(0.75f, -2.10f, 1.7f + 1.5f * up), Vector3(0.45f, 0.10f, 0.90f), Vector3(-0.90f, 0.0f, 0.45f), 0.5f, 0.0f);
			if (r < 0.5f)
				t.arm[LEFT] = arm(j, LEFT, 20.0f + 10.0f * k, 22.0f, 62.0f + 14.0f * k, 10.0f);
			else
				swings(r, LEFT);
		}
		else if (hold() == EMPTY)
			t.arm[RIGHT] = arm(j, RIGHT, 142.0f + 18.0f * k, 20.0f, 58.0f - 44.0f * k, 6.0f);
		t.chest = t.chest * turned(5.0f, -2.0f + 5.0f * k, 3.0f);
		t.head = t.head * turned(0.0f, -7.0f + 4.0f * k);
	}

	void move()
	{
		looksAbout(0.35f);
		const Real r = goes(0.0f);
		if (o.flees || o.burns)
		{
			const Real beat = s.clock * (o.burns ? 11.0f : 7.5f) + chance(8) * 6.0f;
			for (Int i = 0; i < 2; ++i)
			{
				const Real k = sinf(beat + i * 2.4f), q = cosf(beat * 0.83f + i * 1.7f);
				t.arm[i] = o.burns ? arm(j, i, 62.0f + 62.0f * k, 48.0f + 26.0f * q, 62.0f + 36.0f * q, 20.0f * k) : arm(j, i, 78.0f + 40.0f * k, 34.0f + 14.0f * q, 82.0f + 22.0f * k, 14.0f);
			}
			t.chest = t.chest * turned(9.0f * sinf(beat * 0.5f), o.burns ? -4.0f + 10.0f * sinf(beat * 0.37f) : 5.0f, 5.0f * cosf(beat * 0.43f));
			t.head = t.head * turned(24.0f * sinf(beat * 0.47f), o.burns ? -14.0f : 4.0f);
			slings();
			return;
		}
		if (o.loaded)
		{
			t.chest = t.chest * turned(0.0f, -8.0f);
			return embraces();
		}
		if (o.sweeps)
			return sweeps();
		if (j.yoke != 0)
			return steadies();
		if (j.manner == CRAZED && !o.hurt)
			return raves(r);
		carries(r);
		for (Int i = 0; i < 2; ++i)
			if (t.grip[i] < 0.5f)
				swings(r, i);
		if (j.manner == RAGING)
			rages(r);
		if (r > 0.5f && t.grip[LEFT] > 0.5f && t.grip[RIGHT] > 0.5f) // both hands on it: the shoulders swing less
			t.chest = mix(t.chest, turned(0.0f, 14.0f + s.lean), 0.35f);
	}

	void aim()
	{
		looksAbout(0.0f);
		const Bool kneels = hold() == SCOPED && !gait();
		if (gait())
		{
			goes(0.55f);
			t.chest = mix(t.chest, turned(-20.0f, 10.0f), 0.75f);
			t.pelvis = mix(t.pelvis, turned(-8.0f, 4.0f), 0.6f);
		}
		else if (kneels)
		{
			t.hips = Vector3(-0.35f, -0.1f, -3.15f) * u;
			stands(Vector3(1.9f, 1.05f, 0.0f), Vector3(-3.0f, -0.95f, 0.0f), 6.0f, -14.0f, 62.0f, 0.26f);
			t.leg[RIGHT].bends = Vector3(0.45f, -0.25f, -1.0f);
			t.pelvis = turned(-22.0f, 4.0f);
			t.chest = turned(-28.0f, 14.0f);
		}
		else
		{
			const Bool heavy = hold() == HEAVY || hold() == SPRAYER || hold() == LAUNCHER, square = hold() == PISTOL || hold() == PISTOLS || hold() == EMPTY;
			t.hips = Vector3(heavy ? 0.0f : 0.25f, 0.0f, heavy ? -0.75f : -0.55f) * u;
			if (square)
				stands(Vector3(0.7f, 1.2f, 0.0f), Vector3(-0.8f, -1.2f, 0.0f), 8.0f, -22.0f);
			else
				stands(Vector3(1.75f, 1.05f, 0.0f), Vector3(-1.75f, -1.15f, 0.0f), 5.0f, -48.0f);
			t.pelvis = turned(square ? -6.0f : -26.0f, 3.0f);
			t.chest = turned(square ? -3.0f : -28.0f, heavy ? 6.0f : 10.0f);
		}
		t.chest = t.chest * turned(0.0f, 0.7f * sinf(s.clock * 1.4f));
		aims();
		t.chest = unitOf(about(LEFTWARD, -s.jolt.x.X) * t.chest);
		t.head = turned(-2.0f, 5.0f - s.jolt.x.X * 20.0f, hold() == RIFLE || hold() == SCOPED ? 12.0f : hold() == LAUNCHER ? -6.0f : 0.0f);
		if (hold() == EMPTY)
		{
			t.arm[LEFT] = arm(j, LEFT, 30.0f, 14.0f, 82.0f, 30.0f);
			t.arm[RIGHT] = arm(j, RIGHT, 82.0f, -4.0f, 12.0f);
		}
	}
	void reload()
	{
		aim();
		const Real k = s.since / 1.5f, down = between(k, 0.0f, 0.15f) * (1.0f - between(k, 0.8f, 1.0f));
		if (hold() == LAUNCHER)
			shoulders(mix(FORE, Vector3(0.90f, 0.10f, -0.42f), down), 1.0f, -0.4f * down, 1.0f);
		else if (hold() == RIFLE || hold() == SCOPED || hold() == PISTOL)
			holds(mix(Vector3(2.35f, -0.85f, 0.30f), Vector3(2.0f, -0.70f, -1.15f), down), mix(FORE, Vector3(0.86f, 0.30f, 0.42f), down), mix(UP, Vector3(-0.35f, 0.45f, 0.8f), down), 1.0f);
		if (hold() == EMPTY || hold() == PISTOLS)
			return;
		// The left hand to his belt for another, and back.
		const Real away = between(k, 0.12f, 0.28f) * (1.0f - between(k, 0.62f, 0.76f));
		t.grip[LEFT] = away > 0.5f ? 0.0f : 1.0f;
		t.arm[LEFT] = arm(j, LEFT, 12.0f, 16.0f, 88.0f, 34.0f);
		t.head = turned(4.0f * down, 5.0f + 14.0f * down);
	}

	// Drawn back over the shoulder, then thrown.
	void hurl()
	{
		looksAbout(0.0f);
		const Real cocked = between(s.since, 0.0f, 0.30f), gone = s.shots != 0 && s.sinceShot < s.since + 0.02f ? s.sinceShot : -1.0f;
		const Real k = gone < 0.0f ? 0.0f : between(gone, 0.0f, 0.17f), after = gone < 0.0f ? 0.0f : between(gone, 0.30f, 0.75f);
		const Real again = gone < 0.0f ? 0.0f : between(gone, 0.75f, 1.15f); // for the next one
		const Real b = cocked * std::max(1.0f - k, again), f = k * (1.0f - after);
		t.hips = Vector3(-0.7f * b + 0.9f * f, 0.0f, -0.35f - 0.35f * b - 0.25f * f) * u;
		stands(Vector3(1.9f, 0.9f, 0.0f), Vector3(-1.6f, -1.0f, 0.0f), 4.0f, -52.0f, 34.0f * f);
		t.pelvis = turned(-34.0f * b + 18.0f * f, -4.0f * b + 8.0f * f);
		t.chest = turned(-52.0f * b + 34.0f * f, -12.0f * b + 20.0f * f, 10.0f * b - 6.0f * f);
		t.head = turned(0.0f, 2.0f);
		carries(0.0f);
		if (hold() == RIFLE || hold() == SCOPED)
			holds(Vector3(1.5f, 0.1f, -2.6f), Vector3(0.42f, 0.62f, 0.66f), Vector3(0.5f, -0.6f, 0.4f), 0.3f, 1.0f, 0.0f);
		else
			slings();
		t.grip[RIGHT] = 0.0f;
		t.arm[RIGHT] = arm(j, RIGHT, mix(mix(20.0f, 38.0f, k), 172.0f, b), mix(8.0f * (1.0f - k), 26.0f, b), mix(mix(40.0f, 14.0f, k), 104.0f, b), 26.0f * k * (1.0f - b));
		if (t.grip[LEFT] < 0.5f)
			t.arm[LEFT] = arm(j, LEFT, 78.0f * b - 25.0f * f + 10.0f, 14.0f, 14.0f + 60.0f * f, 0.0f);
	}
	void stab()
	{
		looksAbout(0.0f);
		const Real at = s.shots != 0 && s.sinceShot < s.since + 0.02f ? s.sinceShot : s.since;
		const Real k = between(at, 0.0f, 0.12f) * (1.0f - between(at, 0.28f, 0.62f));
		t.hips = Vector3(-0.2f + 1.5f * k, 0.0f, -0.8f - 0.5f * k) * u;
		stands(Vector3(1.9f + 0.9f * k, 0.9f, 0.0f), Vector3(-1.6f, -1.0f, 0.0f), 4.0f, -44.0f, 40.0f * k, 0.13f);
		t.pelvis = turned(-26.0f + 44.0f * k, 6.0f);
		t.chest = turned(-40.0f + 72.0f * k, 14.0f + 10.0f * k);
		t.head = turned(0.0f, 4.0f);
		slings();
		t.arm[RIGHT] = arm(j, RIGHT, mix(-22.0f, 84.0f, k), 12.0f, mix(108.0f, 8.0f, k), 12.0f);
		t.arm[LEFT] = arm(j, LEFT, mix(62.0f, 18.0f, k), 20.0f, 84.0f, 40.0f);
	}
	// On one knee, both hands at something on the ground.
	void work()
	{
		const Real w = s.clock * 5.2f + chance(9) * 6.0f;
		s.look.to(Vector3(8.0f * drift(s.clock * 0.8f, s.seed), 26.0f, 0.0f), 0.15f, s.dt);
		t.hips = Vector3(-0.45f, -0.15f, -3.55f) * u;
		stands(Vector3(1.75f, 1.15f, 0.0f), Vector3(-3.05f, -0.95f, 0.0f), 10.0f, -8.0f, 64.0f);
		t.leg[RIGHT].bends = Vector3(0.45f, -0.2f, -1.0f);
		t.pelvis = turned(-6.0f, 14.0f);
		t.chest = turned(3.0f * sinf(w * 0.5f), 38.0f + 1.6f * sinf(w));
		t.head = turned(s.look.x.X, 34.0f);
		slings();
		for (Int i = 0; i < 2; ++i)
		{
			const Real m = i ? -1.0f : 1.0f, k = sinf(w + i * 2.1f), q = cosf(w * 0.7f + i);
			const Vector3 to = Vector3(3.9f + 0.35f * q, m * (0.65f + 0.22f * k), 1.45f + 0.30f * k) * u;
			t.arm[i] = reach(back(t.chest) * (to - shoulderOf(i)), back(t.chest) * Vector3(0.65f, -m * 0.35f, -0.65f), back(t.chest) * Vector3(0.6f, m * 0.3f, 0.7f), Vector3(-0.8f, m, 0.0f));
		}
	}
	// Up over the shoulder with it, and down on what he builds.
	void build()
	{
		const Real beat = 1.05f, at = (s.clock + chance(9)) / beat, k = at - floorf(at);
		const Real up = between(k, 0.06f, 0.50f) * (1.0f - between(k, 0.56f, 0.70f)), hit = between(k, 0.62f, 0.70f) * (1.0f - between(k, 0.72f, 1.0f));
		s.look.to(Vector3(0.0f, 16.0f, 0.0f), 0.15f, s.dt);
		t.hips = Vector3(-0.3f * up + 0.5f * hit, 0.0f, -0.55f + 0.25f * up - 0.55f * hit) * u;
		stands(Vector3(1.3f, 1.2f, 0.0f), Vector3(-1.3f, -1.2f, 0.0f), 8.0f, -40.0f);
		t.pelvis = turned(-22.0f * up + 6.0f * hit, 6.0f);
		t.chest = turned(-34.0f * up + 14.0f * hit, 14.0f - 18.0f * up + 24.0f * hit);
		t.head = turned(0.0f, 14.0f);
		if (hold() == STAFF)
		{
			const Vector3 at_ = mix(mix(Vector3(2.5f, -0.9f, -3.0f), Vector3(0.9f, -1.3f, 0.7f), up), Vector3(3.1f, -0.7f, -3.6f), hit);
			const Real a = mix(mix(12.0f, 128.0f, up), -14.0f, hit) * TAU / 360.0f; // of the shaft, up from ahead
			holds(at_, Vector3(cosf(a), 0.10f, sinf(a)), Vector3(sinf(a), 0.0f, -cosf(a)), 1.0f);
		}
		else
		{
			slings();
			for (Int i = 0; i < 2; ++i)
				t.arm[i] = arm(j, i, 50.0f + 70.0f * up - 10.0f * hit, 8.0f, 70.0f - 50.0f * hit, 18.0f);
		}
	}
	// On his heels before a case with a keyboard.
	void type()
	{
		s.look.to(Vector3(9.0f * drift(s.clock * 0.6f, s.seed), 20.0f, 0.0f), 0.2f, s.dt);
		t.hips = Vector3(-1.05f, 0.0f, -5.15f) * u;
		stands(Vector3(-2.05f, 0.80f, 0.0f), Vector3(-2.15f, -0.80f, 0.0f), 2.0f, -2.0f);
		for (Int i = 0; i < 2; ++i)
		{
			t.leg[i].turn = t.leg[i].turn * about(LEFTWARD, 78.0f * TAU / 360.0f);
			t.leg[i].end.Z += 0.75f * u;
			t.leg[i].bends = Vector3(0.6f, i ? -0.22f : 0.22f, -0.7f);
		}
		t.pelvis = turned(0.0f, 10.0f);
		t.chest = turned(0.0f, 27.0f + 0.8f * sinf(s.clock * 1.7f));
		t.head = turned(s.look.x.X, 24.0f);
		slings();
		for (Int i = 0; i < 2; ++i)
		{
			const Real m = i ? -1.0f : 1.0f, tap = std::max(0.0f, sinf(s.clock * (13.0f + 2.0f * i) + i * 2.0f)) * between(drift(s.clock * 1.3f, s.seed + i), -0.5f, 0.0f);
			const Vector3 to = Vector3(2.55f, m * (0.72f + 0.18f * drift(s.clock * 2.0f, s.seed + 4u + i)), 1.72f + 0.16f * tap) * u;
			t.arm[i] = reach(back(t.chest) * (to - UP * (0.55f * u) - shoulderOf(i)), back(t.chest) * Vector3(0.95f, -m * 0.15f, -0.15f), back(t.chest) * UP, Vector3(-0.4f, m, -0.5f));
		}
	}
	void cheer()
	{
		const Real beat = s.clock * (5.6f + chance(14)) + chance(15) * 6.0f, k = sinf(beat), hop = chance(16) < 0.6f && !o.hurt ? std::max(0.0f, sinf(beat * 0.5f)) : 0.0f;
		looksAbout(0.4f);
		t.hips = Vector3(0.0f, 0.0f, -0.35f + 0.25f * hop) * u;
		stands(Vector3(0.1f, 1.05f, 0.0f), Vector3(-0.1f, -1.05f, 0.0f), 14.0f, -14.0f);
		const Real high = hop * 1.15f * u;
		t.hips.Z += high;
		for (Limb &leg : t.leg)
		{
			leg.end.Z += high;
			leg.turn = leg.turn * about(LEFTWARD, hop * 0.55f);
		}
		t.pelvis = turned(5.0f * k, 0.0f);
		t.chest = turned(10.0f * cosf(beat * 0.5f), -7.0f + 4.0f * k);
		t.head = turned(s.look.x.X * 0.4f, -14.0f);
		slings();
		t.arm[LEFT] = arm(j, LEFT, 152.0f + 16.0f * k, 18.0f, 34.0f - 22.0f * k, 0.0f);
		if (hold() == RIFLE || hold() == SCOPED || hold() == PISTOL || hold() == STAFF)
			holds(Vector3(0.7f, -2.0f, 3.5f + 0.75f * k), Vector3(0.30f, 0.12f, 0.94f), Vector3(-0.94f, 0.0f, 0.30f), 0.6f, 0.0f);
		else
			t.arm[RIGHT] = arm(j, RIGHT, 150.0f - 18.0f * k, 18.0f, 36.0f + 24.0f * k, 0.0f);
	}
	// Legs that carry nothing, by their angles from the pelvis.
	void dangles(Int side, Real raised, Real away, Real bent, Real toes)
	{
		const Real d = TAU / 360.0f, m = side ? -1.0f : 1.0f;
		const Quaternion hip = t.pelvis * about(FORE, m * away * d) * about(LEFTWARD, -raised * d), knee = hip * about(LEFTWARD, bent * d);
		const Vector3 down(0.0f, 0.0f, -1.0f), socket = trunkOf(j, t).hip[side];
		Limb &leg = t.leg[side];
		leg.end = socket + hip * down * j.thigh[side] + knee * down * j.shin[side];
		leg.turn = knee * about(LEFTWARD, toes * d);
		leg.bends = hip * FORE;
		s.foot[side].good = FALSE;
	}
	void hang()
	{
		const Real a = sinf(s.clock * 1.55f + chance(4) * 6.0f), b = cosf(s.clock * 1.15f + chance(4) * 6.0f);
		looksAbout(0.8f);
		t.pelvis = turned(3.0f * b, 4.0f + 7.0f * a, 6.0f * b);
		t.chest = turned(2.0f * b, 2.0f + 3.0f * a, 3.0f * b);
		t.head = turned(s.look.x.X * 0.6f, 18.0f);
		slings();
		for (Int i = 0; i < 2; ++i)
		{
			const Real k = i ? a : b;
			dangles(i, 14.0f + 9.0f * a + 7.0f * k, 6.0f, 26.0f + 10.0f * k, 26.0f);
			t.arm[i] = arm(j, i, 158.0f + 4.0f * k, 14.0f, 46.0f + 7.0f * k, 6.0f);
		}
	}
	void dive()
	{
		const Real w = s.clock * 9.0f;
		t.pelvis = turned(0.0f, 66.0f + 3.0f * sinf(w * 0.6f), 4.0f * sinf(w * 0.43f));
		t.chest = turned(0.0f, 56.0f, 5.0f * cosf(w * 0.5f));
		t.head = turned(10.0f * sinf(w * 0.2f), 12.0f);
		slings();
		for (Int i = 0; i < 2; ++i)
		{
			const Real k = sinf(w + i * 1.9f);
			dangles(i, -8.0f + 4.0f * k, 17.0f, 48.0f + 6.0f * k, 40.0f);
			t.arm[i] = arm(j, i, 82.0f + 5.0f * k, 66.0f, 74.0f + 5.0f * k, -30.0f);
		}
	}

	Bool gait() const { return (s.kind & 0x100u) != 0; }

	// Head over heels.
	void fling()
	{
		const Real w = s.clock * 8.5f + chance(7) * 6.0f, back_ = chance(17) < 0.6f ? -1.0f : 1.0f;
		const Real over = between(s.since, 0.0f, 0.45f);
		t.pelvis = turned(40.0f * (chance(18) - 0.5f) * over, back_ * (58.0f + 9.0f * sinf(w * 0.4f)) * over, 26.0f * sinf(w * 0.31f) * over);
		t.chest = t.pelvis * turned(9.0f * sinf(w * 0.7f), 13.0f * cosf(w * 0.6f));
		t.head = t.chest * turned(16.0f * sinf(w * 0.8f), 12.0f * cosf(w * 0.9f));
		slings();
		for (Int i = 0; i < 2; ++i)
		{
			const Real k = sinf(w + i * 2.3f), q = cosf(w * 0.81f + i * 1.3f);
			dangles(i, 26.0f + 38.0f * k, 15.0f + 8.0f * q, 48.0f + 30.0f * q, 24.0f);
			t.arm[i] = arm(j, i, 86.0f + 46.0f * k, 42.0f + 20.0f * q, 42.0f + 28.0f * q, 10.0f);
		}
	}

	// ---- Falling

	void fall()
	{
		if (!s.falling)
		{
			beginFall();
			if (s.late)
				s.falling->rest = 4.0f; // it is long over
		}
		runFall(*s.falling);
		const Falling &f = *s.falling;
		const Vector3 *x = f.x;
		const auto facing = [](const Vector3 &left, const Vector3 &up) { return framed(cross(left, up), up); };
		t.pelvis = facing(x[P_HIP] - x[P_HIP_R], x[P_NECK] - x[P_HIPS]);
		t.chest = facing(x[P_SHOULDER] - x[P_SHOULDER_R], x[P_NECK] - x[P_HIPS]);
		t.head = facing(t.chest * LEFTWARD, x[P_CROWN] - x[P_NECK]);
		t.hips = x[P_HIPS] - j.of(pelvisOf(j)).at;
		const Trunk trunk = trunkOf(j, t);
		const Quaternion toChest = back(t.chest);
		for (Int i = 0; i < 2; ++i)
		{
			const Real m = i ? -1.0f : 1.0f;
			const Vector3 knee = x[P_KNEE + i], ankle = x[P_ANKLE + i], elbow = x[P_ELBOW + i], wrist = x[P_WRIST + i];
			Limb &leg = t.leg[i], &a = t.arm[i];
			leg.end = ankle;
			leg.bends = unitOf(knee - (trunk.hip[i] + ankle) * 0.5f, t.pelvis * FORE) + t.pelvis * FORE * 0.2f;
			// The foot hangs from the shin, its toes a little down, and does not dig in.
			const Vector3 shin = unitOf(knee - ankle, UP);
			Vector3 toes = unitOf(across(t.pelvis * Vector3(1.0f, m * 0.35f, 0.0f) + leg.bends * 0.3f, shin), t.pelvis * FORE) - shin * 0.45f;
			const Real low = ankle.Z - s.ground(ankle) - 0.35f * u, dips = 1.6f * u * toes.Z / std::max(lengthOf(toes), 0.1f);
			if (dips < -low)
				toes.Z += (-low - dips) / (1.6f * u);
			leg.turn = framed(toes, shin);
			s.foot[i].good = FALSE;
			const Vector3 lower = unitOf(wrist - elbow, t.chest * LEFTWARD);
			a.end = toChest * (wrist - trunk.shoulder[i]);
			a.bends = toChest * (unitOf(elbow - (trunk.shoulder[i] + wrist) * 0.5f, t.chest * Vector3(-1.0f, 0.0f, 0.0f)));
			a.turn = toChest * framed(lower, UP + t.chest * Vector3(0.0f, m * 0.4f, 0.0f));
		}
		t.grip[LEFT] = t.grip[RIGHT] = 0.0f;
		if (j.carried != nullptr)
		{
			const Vector3 barrel = unitOf(x[P_MUZZLE] - x[P_GRIP], FORE);
			const Quaternion turn = framed(barrel, mix(f.gunUp, cross(UP, barrel), between(f.time, 0.15f, 0.75f)));
			t.gunTurn = toChest * turn;
			t.gun = toChest * (x[P_GRIP] - turn * (j.carried->palm[RIGHT] * u) - (trunk.shoulder[0] + trunk.shoulder[1]) * 0.5f);
		}
	}
	void beginFall()
	{
		s.falling.emplace();
		Falling &f = *s.falling;
		// Where he was, and one frame before that.
		const auto points = [&](const Pose &p, Vector3 *x) {
			const Trunk k = trunkOf(j, p);
			x[P_HIPS] = k.pelvis.at;
			x[P_NECK] = (k.shoulder[0] + k.shoulder[1]) * 0.5f + p.chest * (UP * (0.35f * u));
			x[P_CROWN] = x[P_NECK] + p.head * (UP * (2.3f * u));
			for (Int i = 0; i < 2; ++i)
			{
				x[P_SHOULDER + i] = k.shoulder[i];
				x[P_HIP + i] = k.hip[i];
				x[P_WRIST + i] = k.shoulder[i] + p.chest * p.arm[i].end;
				x[P_ANKLE + i] = p.leg[i].end;
				x[P_ELBOW + i] = bent(k.shoulder[i], x[P_WRIST + i], p.chest * p.arm[i].bends, j.upper[i], j.fore[i]);
				x[P_KNEE + i] = bent(k.hip[i], x[P_ANKLE + i], p.leg[i].bends, j.thigh[i], j.shin[i]);
			}
			const Place gun = weaponOf(j, p, RIGHT);
			x[P_GRIP] = gun.at + gun.turn * ((j.carried ? j.carried->palm[RIGHT] : NONE) * u);
			x[P_MUZZLE] = x[P_GRIP] + gun.turn * (FORE * (3.6f * u));
		};
		Vector3 earlier[POINTS];
		points(s.out, f.x);
		points(s.lately > 1e-4f ? s.before : s.out, earlier);
		f.gunUp = weaponOf(j, s.out, RIGHT).turn * UP;
		// Hit from ahead, from behind, from the side; or his legs give way.
		const Real how = chance(41), way = (chance(42) - 0.5f) * 1.3f + (how < 0.45f ? TAU * 0.5f : how < 0.70f ? 0.0f : how < 0.85f ? TAU * 0.25f : -TAU * 0.25f);
		const Real push = u * (11.0f + 15.0f * chance(43));
		const Vector3 hit = Vector3(cosf(way), sinf(way), 0.18f) * push;
		for (Int i = 0; i < POINTS; ++i)
		{
			Vector3 v = s.lately > 1e-4f ? (f.x[i] - earlier[i]) * (0.6f / s.lately) : NONE;
			const Real most = 40.0f * u, l = lengthOf(v);
			if (l > most)
				v = v * (most / l);
			const Real high = std::clamp(f.x[i].Z / (12.0f * u), 0.0f, 1.1f);
			v = v + Vector3(s.speed.X, s.speed.Y, 0.0f) * (0.85f * high) + hit * (high * high);
			if (i == P_SHOULDER || i == P_SHOULDER_R || i == P_ELBOW || i == P_ELBOW_R)
				v = v + hit * ((chance(44) - 0.5f) * (i == P_SHOULDER || i == P_ELBOW ? 1.0f : -1.0f)); // it turns him
			if (i == P_GRIP || i == P_MUZZLE)
				v = v * 0.6f + Vector3(drift(1.0f, s.seed + i) * 5.0f, drift(2.0f, s.seed + i) * 5.0f, 6.0f) * u;
			if (i == P_KNEE || i == P_KNEE_R)
				v = v + s.out.pelvis * FORE * (u * (5.0f + 6.0f * chance(45 + i)));
			f.was[i] = f.x[i] - v * TICK;
		}
		const auto bar = [&](Int a, Int b) { f.bars.push_back({ UnsignedByte(a), UnsignedByte(b), lengthOf(f.x[a] - f.x[b]), FALSE }); };
		const auto apart = [&](Int a, Int b, Real length) { f.bars.push_back({ UnsignedByte(a), UnsignedByte(b), length, TRUE }); };
		const Int trunk[] = { P_HIPS, P_NECK, P_SHOULDER, P_SHOULDER_R, P_HIP, P_HIP_R };
		for (Int a = 0; a < 6; ++a)
			for (Int b = a + 1; b < 6; ++b)
				bar(trunk[a], trunk[b]);
		bar(P_NECK, P_CROWN);
		apart(P_CROWN, P_HIPS, lengthOf(f.x[P_NECK] - f.x[P_HIPS]) + 1.3f * u);
		apart(P_CROWN, P_SHOULDER, 2.0f * u);
		apart(P_CROWN, P_SHOULDER_R, 2.0f * u);
		for (Int i = 0; i < 2; ++i)
		{
			bar(P_SHOULDER + i, P_ELBOW + i);
			bar(P_ELBOW + i, P_WRIST + i);
			bar(P_HIP + i, P_KNEE + i);
			bar(P_KNEE + i, P_ANKLE + i);
			apart(P_HIP + i, P_ANKLE + i, 0.55f * (j.thigh[i] + j.shin[i]));
			apart(P_SHOULDER + i, P_WRIST + i, 0.5f * (j.upper[i] + j.fore[i]));
			apart(P_NECK, P_KNEE + i, 3.4f * u);
			apart(P_HIPS, P_WRIST + i, 1.8f * u);
			apart(P_NECK, P_ELBOW + i, 1.7f * u);
		}
		apart(P_KNEE, P_KNEE_R, 1.2f * u);
		apart(P_ANKLE, P_ANKLE_R, 1.2f * u);
		apart(P_WRIST, P_WRIST_R, 1.0f * u);
		bar(P_GRIP, P_MUZZLE);
	}
	static constexpr Real TICK = 1.0f / 150.0f;
	void runFall(Falling &f)
	{
		if (f.time > 5.0f) // he lies
			return;
		static const Real THICK[POINTS] = { 1.0f, 0.95f, 0.85f, 0.8f, 0.8f, 0.85f, 0.85f, 0.38f, 0.38f, 0.32f, 0.32f, 0.5f, 0.5f, 0.55f, 0.55f, 0.28f, 0.28f };
		f.time += s.dt;
		for (f.rest += s.dt; f.rest >= TICK; f.rest -= TICK)
		{
			const Real calm = f.time > 1.4f ? 0.955f : 0.996f;
			for (Int i = 0; i < POINTS; ++i)
			{
				const Vector3 v = (f.x[i] - f.was[i]) * calm;
				f.was[i] = f.x[i];
				f.x[i] = f.x[i] + v + Vector3(0.0f, 0.0f, -74.0f * u * TICK * TICK);
			}
			for (Int round = 0; round < 10; ++round)
			{
				for (const Falling::Bar &b : f.bars)
				{
					const Vector3 d = f.x[b.b] - f.x[b.a];
					const Real l = std::max(lengthOf(d), 1e-3f);
					if (b.atLeast && l >= b.length)
						continue;
					const Vector3 c = d * ((l - b.length) / l * 0.5f * (b.atLeast ? 0.5f : 1.0f));
					f.x[b.a] = f.x[b.a] + c;
					f.x[b.b] = f.x[b.b] - c;
				}
				// Knees bend one way only.
				const Vector3 front = unitOf(cross(f.x[P_HIP] - f.x[P_HIP_R], f.x[P_NECK] - f.x[P_HIPS]), FORE);
				for (Int i = 0; i < 2; ++i)
				{
					const Real ahead = dot(f.x[P_KNEE + i] - (f.x[P_HIP + i] + f.x[P_ANKLE + i]) * 0.5f, front);
					if (ahead < 0.1f * u)
					{
						const Vector3 c = front * ((0.1f * u - ahead) * 0.4f);
						f.x[P_KNEE + i] = f.x[P_KNEE + i] + c;
						f.x[P_ANKLE + i] = f.x[P_ANKLE + i] - c * 0.5f;
					}
				}
				for (Int i = 0; i < POINTS; ++i)
				{
					const Real under = s.ground(f.x[i]) + THICK[i] * u - f.x[i].Z;
					if (under > 0.0f)
					{
						f.x[i].Z += under;
						const Real rough = 0.10f;
						f.was[i].X += (f.x[i].X - f.was[i].X) * rough;
						f.was[i].Y += (f.x[i].Y - f.was[i].Y) * rough;
						f.was[i].Z = std::max(f.was[i].Z, f.x[i].Z - 0.02f * u); // it does not bounce
					}
				}
			}
		}
	}

	// ---- From the game's own animation

	void theirs(const PivotClass *p)
	{
		const Place root = placeOf(p[0].Transform);
		const Real scale = 1.0f / s.big;
		const auto place = [&](Int role) {
			const Place to = placeOf(p[j.joint[role]].Transform);
			return Place { unitOf(back(root.turn) * to.turn), back(root.turn) * (to.at - root.at) * scale };
		};
		const auto turn = [&](Int role) { return unitOf(place(role).turn * back(j.of(role).turn)); };
		const Int hips = pelvisOf(j);
		t.hips = place(hips).at - j.of(hips).at;
		t.pelvis = turn(hips);
		t.chest = turn(CHEST);
		t.head = turn(HEAD);
		const Trunk trunk = trunkOf(j, t);
		const Quaternion toChest = back(t.chest);
		for (Int i = 0; i < 2; ++i)
		{
			const Vector3 m = i ? LEFTWARD * -1.0f : LEFTWARD;
			const Vector3 shoulder = place(UPPER + i).at, elbow = place(FORE_ARM + i).at, wrist = place(HAND + i).at;
			t.arm[i].end = toChest * (wrist - trunk.shoulder[i]);
			t.arm[i].turn = toChest * unitOf(turn(HAND + i) * framed(m, UP));
			t.arm[i].bends = toChest * unitOf(across(elbow - shoulder, unitOf(wrist - shoulder, FORE)), t.chest * Vector3(-0.4f, 0.0f, -1.0f));
			const Vector3 hip = place(THIGH + i).at, knee = place(CALF + i).at, ankle = place(FOOT + i).at;
			t.leg[i].end = ankle;
			t.leg[i].turn = turn(FOOT + i);
			t.leg[i].bends = unitOf(across(knee - hip, unitOf(ankle - hip, UP)), t.pelvis * FORE) + t.pelvis * FORE * 0.05f;
			s.foot[i].good = FALSE;
		}
		if (j.gun != 0)
		{
			const Place gun = placeOf(p[j.gun].Transform);
			t.gunTurn = toChest * unitOf(back(root.turn) * gun.turn * back(j.gunBack[0]));
			t.gun = toChest * (back(root.turn) * (gun.at - root.at) * scale - (trunk.shoulder[0] + trunk.shoulder[1]) * 0.5f);
		}
		t.grip[LEFT] = t.grip[RIGHT] = 0.0f;
	}

	// ---- All of it

	void run()
	{
		switch (Act(s.kind & 0xFFu))
		{
		case STAND: gait() ? move() : stand(gesture()); break;
		case SECOND:
		case AIM: j.manner == CRAZED && gait() ? move() : aim(); break;
		case RELOAD: reload(); break;
		case THROW: hurl(); break;
		case STAB: stab(); break;
		case WORK: work(); break;
		case BUILD: build(); break;
		case TYPE: type(); break;
		case CHEER: cheer(); break;
		case FALL: fall(); break;
		case FLUNG: fling(); break;
		case HANG: hang(); break;
		case DIVE: dive(); break;
		case THEIRS: break;
		}
		finish();
	}
	UnsignedInt gesture() const
	{
		if (o.hurt || o.loaded || o.sweeps)
			return 0;
		const UnsignedInt n = UnsignedInt((s.clock + chance(23) * 30.0f) / 7.3f);
		const Real k = luck(s.seed + n * 31u, 24);
		return k < 0.55f ? 0 : 1 + UnsignedInt((k - 0.55f) / 0.45f * 3.999f);
	}

	void finish()
	{
		// Hands that hold something go where it is.
		const Trunk wanted = trunkOf(j, t);
		for (Int i = 0; i < 2; ++i)
			if (t.grip[i] > 0.5f && j.carried != nullptr)
				t.arm[i] = gripping(t, wanted, i);

		const Act act = Act(s.kind & 0xFFu);
		const UnsignedInt key = s.kind | (act == STAND && !gait() ? gesture() << 9 : 0u) | (t.grip[LEFT] > 0.5f ? 0x1000u : 0u) | (t.grip[RIGHT] > 0.5f ? 0x2000u : 0u) | (o.loaded ? 0x4000u : 0u) | (o.sweeps ? 0x8000u : 0u) | (act == THROW || act == STAB ? (s.shots & 7u) << 17 : 0u) | 0x10000u;
		if (!s.shown)
			for (Fading &f : s.fading)
				f = Fading();
		else if (key != s.key)
		{
			const Bool idly = ((key ^ s.key) & 0x1FFu) == 0 && act == STAND && !gait();
			const Act before = Act(s.key & 0xFFu);
			s.half = act == FALL ? 0.03f : idly || ((before == HANG || before == DIVE || before == CHEER) && act != before) ? 0.15f : act == STAB || act == THROW ? 0.05f : act == AIM ? 0.065f : 0.085f;
			walk([&](Int n, auto &was, auto &now, auto &earlier) {
				Vector3 v = s.lately > 1e-4f ? Difference::of(earlier, was) * (1.0f / s.lately) : NONE;
				const Real l = lengthOf(v), most = 30.0f;
				if (l > most)
					v = v * (most / l);
				s.fading[n].begin(Difference::of(now, was), v);
			}, s.out, t, s.before);
		}
		s.key = key;

		s.before = s.out;
		s.out = t;
		walk([&](Int n, auto &x, auto &, auto &) {
			s.fading[n].run(s.half, s.dt);
			Difference::add(x, s.fading[n].x);
		}, s.out, s.out, s.out);
		for (Int i = 0; i < 2; ++i)
		{
			const Real step = s.shown ? s.dt / 0.16f : 1.0f;
			s.grip[i] = t.grip[i] > 0.5f ? std::min(s.grip[i] + step, 1.0f) : std::max(s.grip[i] - step, 0.0f);
		}
		s.shown = TRUE;
		solve();
	}

	static Place weaponOf(const Joints &j, const Pose &p, Int side)
	{
		const Trunk k = trunkOf(j, p);
		Vector3 at = p.gun;
		Quaternion turn = p.gunTurn;
		if (side == LEFT && j.gunLeft != 0) // the other pistol
		{
			const Vector3 barrel = turn * FORE, sights = turn * UP;
			at.Y = -at.Y;
			turn = framed(Vector3(barrel.X, -barrel.Y, barrel.Z), Vector3(sights.X, -sights.Y, sights.Z));
		}
		return { unitOf(p.chest * turn), (k.shoulder[0] + k.shoulder[1]) * 0.5f + p.chest * at };
	}
	// The hand of an arm that holds the weapon where a pose has it.
	Limb gripping(const Pose &p, const Trunk &trunk, Int side) const
	{
		const Place gun = weaponOf(j, p, side);
		const Hold h = hold();
		Vector3 fingers(0.80f, 0.25f, -0.25f), knuckles(0.1f, -1.0f, 0.0f), elbow = side ? Vector3(-0.45f, -0.65f, -1.0f) : Vector3(0.0f, 0.45f, -1.0f);
		if (h == STAFF)
		{
			fingers = Vector3(0.25f, 0.0f, 1.0f);
			knuckles = Vector3(0.3f, side ? 1.0f : -1.0f, 0.0f);
			elbow = Vector3(-0.3f, side ? -0.8f : 0.8f, -0.8f);
		}
		else if (side == LEFT)
		{
			if (h == HEAVY || h == SPRAYER)
				fingers = Vector3(0.45f, -0.85f, -0.20f), knuckles = Vector3(0.0f, 0.2f, 1.0f);
			else if (h == LAUNCHER || h == PISTOLS)
				fingers = Vector3(0.80f, -0.25f, -0.25f), knuckles = Vector3(0.1f, 1.0f, 0.0f);
			else if (h == PISTOL)
				fingers = Vector3(0.70f, -0.60f, 0.0f), knuckles = Vector3(0.4f, 0.8f, -0.4f);
			else
				fingers = Vector3(0.50f, -0.62f, 0.30f), knuckles = Vector3(0.25f, 0.25f, -1.0f);
		}
		if (h == LAUNCHER || h == PISTOL || h == PISTOLS)
			elbow = Vector3(-0.1f, side ? -0.55f : 0.55f, -1.0f);
		const Quaternion turn = framed(gun.turn * fingers, gun.turn * knuckles), toChest = back(p.chest);
		Limb l;
		const Vector3 wrist = gun.at + gun.turn * (j.carried->palm[side] * u) + turn * (Vector3(-0.60f, 0.0f, 0.05f) * u);
		l.end = toChest * (wrist - trunk.shoulder[side]);
		l.turn = unitOf(toChest * turn);
		l.bends = toChest * (mix(p.chest, still(), 0.7f) * elbow);
		return l;
	}

	// The joint between a and c, when the two bones to it are this long.
	static Vector3 bent(const Vector3 &a, const Vector3 &c, const Vector3 &towards, Real first, Real second)
	{
		const Vector3 way = unitOf(c - a, Vector3(0.0f, 0.0f, -1.0f));
		const Real d = std::clamp(lengthOf(c - a), fabsf(first - second) * 1.05f, (first + second) * 0.999f);
		const Real along = (first * first + d * d - second * second) / (2.0f * d);
		const Vector3 out = unitOf(across(towards, way), unitOf(across(FORE, way), UP));
		return a + way * along + out * sqrtf(std::max(first * first - along * along, 0.0f));
	}
	// The shortest turn from one direction to another.
	static Quaternion arc(const Vector3 &a, const Vector3 &b)
	{
		const Vector3 c = cross(a, b);
		const Real w = 1.0f + dot(a, b);
		return w < 1e-3f ? about(FORE, TAU * 0.5f) : unitOf(Quaternion(c.X, c.Y, c.Z, w));
	}

	void solve()
	{
		Pose &p = s.out;
		const Act act = Act(s.kind & 0xFFu);
		Trunk k = trunkOf(j, p);
		if (act < FALL) // his feet are on the ground: he sinks as far as they need
		{
			Real lower = 0.0f;
			for (Int i = 0; i < 2; ++i)
			{
				const Vector3 d = p.leg[i].end - k.hip[i];
				const Real most = (j.thigh[i] + j.shin[i]) * 0.996f, flat = d.X * d.X + d.Y * d.Y;
				if (flat < most * most)
					lower = std::max(lower, -d.Z - sqrtf(most * most - flat));
			}
			p.hips.Z -= std::min(lower, 1.4f * u);
			k = trunkOf(j, p);
		}
		std::vector<Place> &at = s.joints;
		const auto put = [&](Int role, const Quaternion &turn, const Vector3 &where) {
			if (j.joint[role] != 0)
				at[j.joint[role]] = { unitOf(turn * j.of(role).turn), where };
		};
		const auto from = [&](Int role, const Quaternion &turn, const Vector3 &where, Int other) { return where + turn * (j.of(role).at - j.of(other).at); };
		const Int hips = pelvisOf(j);
		put(ROOT, p.pelvis, from(ROOT, p.pelvis, k.pelvis.at, hips));
		put(PELVIS, p.pelvis, k.pelvis.at);
		put(SPINE, k.spine.turn, k.spine.at);
		put(CHEST, p.chest, k.chest.at);
		const Quaternion nape = mix(p.chest, p.head, 0.5f);
		if (j.joint[NECK] != 0)
		{
			const Vector3 neck = from(NECK, p.chest, k.chest.at, CHEST);
			put(NECK, nape, neck);
			put(HEAD, p.head, from(HEAD, nape, neck, NECK));
		}
		else
			put(HEAD, p.head, from(HEAD, p.chest, k.chest.at, CHEST));

		for (Int i = 0; i < 2; ++i)
		{
			const Vector3 side = i ? LEFTWARD * -1.0f : LEFTWARD;
			// Arms.
			Limb &a = p.arm[i];
			if (s.grip[i] > 0.0f && j.carried != nullptr)
			{
				const Limb held = gripping(p, k, i);
				const Real g = smooth(s.grip[i]);
				a.end = mix(a.end, held.end, g);
				a.turn = mix(a.turn, held.turn, g);
				a.bends = mix(a.bends, held.bends, g);
			}
			const Vector3 shoulder = k.shoulder[i];
			const Real longest = (j.upper[i] + j.fore[i]) * 0.998f, close = lengthOf(a.end);
			Vector3 wrist = shoulder + p.chest * a.end;
			if (close < longest * 0.36f) // from above him to his side it goes past the shoulder in front, not through it
				wrist = wrist + p.chest * (unitOf(FORE + side * 0.6f, FORE) * (longest * 0.36f - close));
			if (lengthOf(wrist - shoulder) > longest)
				wrist = shoulder + unitOf(wrist - shoulder, FORE) * longest;
			// And an arm swings round no faster than arms do.
			const Bool goesOn = s.shown && !s.late && act != FALL && lengthOf(s.elbow[i]) > 0.5f;
			const Vector3 earlier = p.chest * s.along[i];
			if (goesOn)
			{
				const Vector3 to = unitOf(wrist - shoulder, earlier), axis = cross(earlier, to);
				const Real angle = atan2f(lengthOf(axis), dot(earlier, to)), most = 17.0f * s.dt;
				if (angle > most)
					wrist = shoulder + about(unitOf(axis, p.chest * LEFTWARD), most) * earlier * lengthOf(wrist - shoulder);
			}
			Vector3 elbow = bent(shoulder, wrist, p.chest * a.bends, j.upper[i], j.fore[i]);
			// While the hand passes by the shoulder an elbow could change sides at once: it goes round.
			const Vector3 way = unitOf(wrist - shoulder, UP * -1.0f), foot = shoulder + way * dot(elbow - shoulder, way);
			const Real off = lengthOf(elbow - foot);
			if (off > 0.05f * u)
			{
				const Vector3 to = (elbow - foot) * (1.0f / off), was = goesOn ? arc(earlier, way) * (p.chest * s.elbow[i]) : NONE;
				const Vector3 before = was - way * dot(was, way);
				if (lengthOf(before) > 0.2f)
				{
					const Vector3 old = unitOf(before, to);
					const Real angle = atan2f(dot(cross(old, to), way), dot(old, to)), most = 14.0f * s.dt;
					if (fabsf(angle) > most)
						elbow = foot + about(way, std::clamp(angle, -most, most)) * old * off;
				}
				s.elbow[i] = back(p.chest) * unitOf(elbow - foot, to);
			}
			s.along[i] = back(p.chest) * way;
			const Vector3 restUpper = unitOf(j.of(FORE_ARM + i).at - j.of(UPPER + i).at, side), restFore = unitOf(j.of(HAND + i).at - j.of(FORE_ARM + i).at, side);
			const Quaternion upper = unitOf(p.chest * arc(restUpper, back(p.chest) * unitOf(elbow - shoulder, side)));
			const Quaternion hand = unitOf(p.chest * a.turn);
			put(COLLAR + i, p.chest, from(COLLAR + i, p.chest, k.chest.at, CHEST));
			put(UPPER + i, upper, shoulder);
			const Quaternion lower = arc(unitOf(upper * restFore, side), unitOf(wrist - elbow, side)) * upper;
			put(FORE_ARM + i, unitOf(framed(wrist - elbow, lower * UP + hand * UP) * back(framed(restFore, UP))), elbow);
			put(HAND + i, unitOf(hand * back(framed(side, UP))), wrist);

			// Legs.
			const Limb &l = p.leg[i];
			const Vector3 hip = k.hip[i];
			Vector3 ankle = l.end;
			const Real leg = (j.thigh[i] + j.shin[i]) * 0.998f;
			if (lengthOf(ankle - hip) > leg)
				ankle = hip + unitOf(ankle - hip, UP * -1.0f) * leg;
			const Vector3 knee = bent(hip, ankle, l.bends, j.thigh[i], j.shin[i]), toes = l.turn * FORE;
			put(THIGH + i, unitOf(framed(knee - hip, l.bends) * back(framed(j.of(CALF + i).at - j.of(THIGH + i).at, FORE))), hip);
			put(CALF + i, unitOf(framed(ankle - knee, l.bends + toes * 0.35f) * back(framed(j.of(FOOT + i).at - j.of(CALF + i).at, FORE))), knee);
			put(FOOT + i, l.turn, ankle);
			if (j.joint[TOE + i] != 0)
			{
				// On the ground the toes stay flat while the heel rises.
				const Vector3 ball = from(TOE + i, l.turn, ankle, FOOT + i);
				const Real high = ball.Z - s.ground(ball) - j.of(TOE + i).at.Z;
				Quaternion turn = l.turn;
				if (toes.Z < 0.0f && act < FALL)
					turn = mix(turn, slopes() * framed(Vector3(toes.X, toes.Y, 0.0f), UP), 1.0f - between(high, 0.15f * u, 1.0f * u));
				put(TOE + i, turn, ball);
			}
		}

		// What he has in his hands.
		if (j.gun != 0)
			for (Int i = 0; i < 2; ++i)
			{
				const Int joint = i ? j.gun : j.gunLeft;
				if (joint == 0)
					continue;
				Place gun = weaponOf(j, p, i);
				gun.turn = unitOf(gun.turn * j.gunBack[i ? 0 : 1]);
				if (j.gunLeft != 0 && act == FALL) // both pistols stay in them
					gun = at[j.joint[HAND + i]] * s.weapon[i];
				else
					s.weapon[i] = back(at[j.joint[HAND + i]]) * gun;
				at[joint] = gun;
			}

		// And everything else; when it changes hands it does not jump there.
		if (Int(s.things.size()) != j.count)
		{
			s.things.assign(j.count, Place());
			s.passed = 1.0f;
		}
		else if (act != s.hadBy)
		{
			for (Int i = 1; i < j.count; ++i)
				if (j.with[i] >= CASE)
					s.things[i] = at[i];
			s.passed = 0.0f;
		}
		s.hadBy = act;
		s.passed = std::min(s.passed + s.dt / 0.35f, 1.0f);
		for (Int i = 1; i < j.count; ++i)
			if (j.with[i] >= CASE)
			{
				const Place to = thing(i), whole = { unitOf(to.turn * j.rest[i].turn), to.at };
				const Real k = smooth(s.passed);
				at[i] = k >= 1.0f ? whole : Place { mix(s.things[i].turn, whole.turn, k), mix(s.things[i].at, whole.at, k) };
			}
	}

	// Things that are neither he nor his weapon: how they have turned from how they lay at rest, and where they are.
	Place thing(Int i) const
	{
		const Act act = Act(s.kind & 0xFFu);
		const Place &hand = s.joints[j.joint[HAND_R]], &chest = s.joints[j.joint[CHEST]];
		const Place palm = { unitOf(hand.turn * back(j.of(HAND_R).turn) * framed(LEFTWARD * -1.0f, UP)), hand.at }; // fingers along x, its back along z, the thumb along y
		const Quaternion trunk = unitOf(chest.turn * back(j.of(CHEST).turn));
		const auto onBack = [&](const Vector3 &at, const Quaternion &turn) { return Place { unitOf(trunk * turn), chest.at + trunk * (at * u) }; };
		const auto inHand = [&](const Vector3 &at, const Quaternion &turn) { return Place { unitOf(palm.turn * turn), palm.at + palm.turn * (at * u) }; };
		const auto onGround = [&](const Vector3 &at, const Quaternion &turn) {
			Place to = { turn, at * u };
			to.at.Z += s.ground(to.at);
			return to;
		};
		const auto along = [&](Int with) {
			const Place to = s.joints[with] * (back(j.rest[with]) * j.rest[i]);
			return Place { unitOf(to.turn * back(j.rest[i].turn)), to.at };
		};
		switch (j.with[i])
		{
		case CASE: // by its handle, or open before his knees
			return act == TYPE ? onGround(Vector3(3.15f, 0.0f, 0.55f), about(UP, TAU * 0.25f)) : along(j.joint[HAND_R]);
		case CASE_LID:
			if (act == TYPE && j.computer != 0)
			{
				const Quaternion lies = about(UP, TAU * 0.25f);
				Place to = onGround(Vector3(3.15f, 0.0f, 0.55f), unitOf(about(LEFTWARD, 1.92f) * lies));
				to.at = to.at + lies * (j.rest[i].at - j.rest[j.computer].at);
				return to;
			}
			return along(j.joint[HAND_R]);
		case DISH:
			return act == TYPE ? onGround(Vector3(3.0f, -4.2f, 0.42f), about(UP, 0.6f)) : onBack(Vector3(-1.4f, 0.0f, 0.3f), about(LEFTWARD, TAU * -0.25f));
		case PACK:
			return act == WORK ? onGround(Vector3(3.9f, 0.0f, 1.15f), still()) : onBack(Vector3(-2.2f, 0.0f, 0.1f), still());
		case CRATE:
		{
			const Trunk k = trunkOf(j, s.out);
			const Quaternion turn = mix(s.out.chest, still(), 0.5f);
			return { turn, (k.shoulder[0] + k.shoulder[1]) * 0.5f + turn * (Vector3(3.75f, 0.0f, -2.75f) * u) };
		}
		case FINDER:
			return o.sweeps ? finder() : along(j.joint[HAND_R]);
		case BOTTLE:
			return inHand(Vector3(0.75f, -0.3f, -0.40f), framed(LEFTWARD, UP));
		case STONE:
			return inHand(Vector3(0.75f, 0.0f, -0.55f), still());
		case KNIFE: // drawn along x with its edge down
			return inHand(Vector3(0.75f, 0.1f, -0.30f), framed(FORE, LEFTWARD));
		default: // a pistol, drawn along y with its sights along x
			return inHand(Vector3(0.75f, 0.10f, -0.30f), framed(FORE, LEFTWARD) * back(framed(LEFTWARD, FORE)));
		}
	}
};

void Figure::follow(const Figure &before)
{
	if (!before.m_state->begun)
		return;
	std::vector<Place> joints;
	joints.swap(m_state->joints);
	*m_state = *before.m_state;
	m_state->joints.swap(joints);
	m_state->things.clear();
	m_state->weapon[LEFT] = m_state->weapon[RIGHT] = Place();
	Mover(*m_state, *m_joints).solve();
}

void Figure::step(const Orders &orders)
{
	State &s = *m_state;
	const Joints &j = *m_joints;
	const Real u = j.unit;
	const Orders was = s.orders;
	const Bool fresh = !s.begun;
	s.orders = orders;
	Orders &o = s.orders;
	s.big = std::max(lengthOf(Vector3(o.place[0][0], o.place[1][0], o.place[2][0])), 1e-3f);
	{
		const Place place = placeOf(o.place);
		Build_Matrix3D(place.turn, o.place);
		o.place.Set_Translation(place.at);
	}
	s.lately = s.dt;
	s.dt = fresh ? 0.0f : std::min(Real(o.now - was.now) * 0.001f, 0.1f);
	if (fresh)
	{
		s.begun = TRUE;
		s.shots = o.shots;
		s.stride = luck(s.seed, 1);
	}
	s.late = fresh || o.now - was.now > 400u;
	if (s.late && !fresh)
	{
		s.foot[0].good = s.foot[1].good = FALSE;
		s.shown = FALSE;
	}
	if (!fresh && s.dt <= 0.0f && o.act == was.act)
		return; // the game stands still
	s.clock = Real(o.now % 3600000u) * 0.001f + luck(s.seed, 2) * 50.0f;
	s.sinceShot += s.dt;
	const Quaternion facing = placeOf(o.place).turn;
	s.slope = unitOf(back(facing) * o.slope, UP);
	if (s.slope.Z < 0.5f)
		s.slope = UP;

	// How he goes over the ground.
	const Real real = j.size * s.big;
	const Vector3 went = o.place.Get_Translation() - was.place.Get_Translation();
	if (!fresh && s.dt > 0.0f)
	{
		if (lengthOf(went) > 25.0f * std::max(1.0f, s.dt * 30.0f)) // he is somewhere else
		{
			s.foot[0].good = s.foot[1].good = FALSE;
			s.shown = FALSE;
		}
		else
		{
			const Vector3 seen = back(facing) * went * (1.0f / (s.dt * real));
			const Real k = 1.0f - exp2f(-s.dt / 0.055f), ahead = s.speed.X;
			s.speed = mix(s.speed, seen, k);
			s.lean = mix(s.lean, std::clamp((s.speed.X - ahead) / s.dt / u * 0.16f, -9.0f, 11.0f), 1.0f - exp2f(-s.dt / 0.09f));
			const Vector3 x = facing * FORE, before = placeOf(was.place).turn * FORE;
			const Real turn = Mover::wrapped(atan2f(x.Y, x.X) - atan2f(before.Y, before.X));
			s.turnSpeed = mix(s.turnSpeed, turn / s.dt, 1.0f - exp2f(-s.dt / 0.10f));
		}
	}
	const Real speed = lengthOf(Vector3(s.speed.X, s.speed.Y, 0.0f));
	const Bool walked = (s.kind & 0x100u) != 0;
	const Bool goes = speed > (walked ? 0.8f : 1.6f) * u && (o.moves || speed > 4.0f * u);

	// Shots.
	if (o.shots != s.shots)
	{
		static const Real BACK[] = { 0.0f, 0.24f, 0.62f, 0.16f, 0.04f, 0.70f, 0.20f, 0.20f, 0.0f }, RISE[] = { 0.0f, 0.030f, 0.075f, 0.018f, 0.004f, 0.05f, 0.24f, 0.24f, 0.0f }, BODY[] = { 0.0f, 0.028f, 0.075f, 0.022f, 0.0f, 0.12f, 0.03f, 0.03f, 0.0f };
		const Int h = j.carried && o.armed ? j.carried->hold : EMPTY;
		const Real strength = 0.8f + 0.4f * luck(s.seed + o.shots, 31), e = 2.7183f;
		s.kick.v = s.kick.v + Vector3(BACK[h] * e * 34.0f, (luck(s.seed + o.shots, 32) - 0.5f) * RISE[h] * e * 34.0f, RISE[h] * e * 34.0f) * strength;
		s.jolt.v = s.jolt.v + Vector3(BODY[h] * e * 16.0f * strength, 0.0f, 0.0f);
		s.shots = o.shots;
		s.sinceShot = 0.0f;
	}
	s.kick.x.X = std::min(s.kick.x.X, 0.9f);
	s.kick.run(34.0f * 34.0f, 60.0f, s.dt);
	s.jolt.run(16.0f * 16.0f, 24.0f, s.dt);

	// What he is about: he keeps his weapon up a moment longer than he fires.
	Act act = o.act;
	if (act == SECOND)
		act = j.carried ? j.carried->second : AIM;
	if (o.throws && (act == AIM || act == RELOAD))
		act = THROW;
	const Hold holds = j.carried && o.armed ? j.carried->hold : EMPTY;
	if (j.computer != 0 && (act == WORK || (holds == EMPTY && (act == AIM || act == RELOAD))))
		act = TYPE;
	if (holds == STAFF && (act == AIM || act == RELOAD))
		act = o.sweeps ? STAND : BUILD;
	o.loaded = o.loaded && j.crate != 0;
	const Act before = Act(s.kind & 0xFFu);
	if (act == STAND && (before == AIM || before == RELOAD) && !fresh && !goes && s.sinceShot < 0.8f)
		act = AIM;
	if (goes && (act == CHEER || act == BUILD || act == WORK || act == TYPE))
		act = STAND;
	const Bool strides = goes && (act == STAND || act == AIM || act == RELOAD);
	const UnsignedInt kind = UnsignedInt(act) | (strides ? 0x100u : 0u);
	if (Act(kind & 0xFFu) != before || fresh)
		s.since = 0.0f;
	else
		s.since += s.dt;
	if (strides && !walked && !fresh) // off with the foot that is behind
	{
		s.stride = s.out.leg[LEFT].end.X < s.out.leg[RIGHT].end.X ? 0.60f : 0.10f;
	}
	s.kind = kind;
	if (strides)
	{
		const Real beats = speed / strideOf(j, o, speed).length;
		s.stride += beats * s.dt;
		if (j.manner == DRILLED && !o.hurt) // those side by side fall into step
		{
			const Real all = Real(o.now % 3600000u) * 0.001f * roundf(beats * 20.0f) / 20.0f, off = all - s.stride;
			s.stride += (off - floorf(off + 0.5f)) * std::min(s.dt * 0.9f, 0.05f);
		}
		s.stride -= floorf(s.stride);
	}
	s.level = act == FALL || act == FLUNG || act == DIVE || act == HANG ? std::min(-o.above, 0.0f) / real : 0.0f;
	if (act != FALL)
		s.falling.reset();

	s.asks = act == THEIRS;
	if (!s.asks)
		Mover(s, j).run();
}

void Figure::apply(PivotClass *p, Int count)
{
	State &s = *m_state;
	const Joints &j = *m_joints;
	if (!s.begun || count != j.count)
		return;
	const Place root = placeOf(p[0].Transform);
	const Real scale = std::max(lengthOf(Vector3(p[0].Transform[0][0], p[0].Transform[1][0], p[0].Transform[2][0])), 1e-3f);
	if (s.asks)
	{
		Mover mover(s, j);
		mover.theirs(p);
		mover.finish();
		s.asks = FALSE;
	}
	const auto seen = [&](Int i) {
		const Place to = placeOf(p[i].Transform);
		return Place { unitOf(back(root.turn) * to.turn), back(root.turn) * (to.at - root.at) * (1.0f / scale) };
	};
	const Act act = Act(s.kind & 0xFFu);
	std::vector<Place> &at = s.joints;

	at[0] = Place();
	const auto along = [&](Int with, Int i) { return at[with] * (back(j.rest[with]) * j.rest[i]); };
	for (Int i = 1; i < count; ++i)
	{
		if (j.role[i] >= 0)
			continue;
		switch (j.with[i])
		{
		case ITS_PARENT:
			at[i] = along(j.parent[i], i);
			break;
		case WITH_CHEST:
			at[i] = along(j.joint[CHEST], i);
			break;
		case WITH_PELVIS:
			at[i] = along(j.joint[pelvisOf(j)], i);
			break;
		case AS_ORIGINAL:
			at[i] = seen(i);
			break;
		case WEAPON:
		case WEAPON_LEFT:
			break;
		default:
			break; // solved
		}
	}

	// He grows about where he stands; on a parachute, about where it holds him, which stays there.
	Vector3 about_ = NONE, moved = NONE;
	if (act == HANG && j.hangs != 0)
	{
		about_ = at[j.hangs].at;
		moved = seen(j.hangs).at - about_;
	}
	for (Int i = 1; i < count; ++i)
	{
		const Quaternion turn = unitOf(root.turn * at[i].turn);
		const Vector3 where = root.at + root.turn * ((moved + about_ + (at[i].at - about_) * j.size) * scale);
		Matrix3D m;
		Build_Matrix3D(turn, m);
		if (scale != 1.0f)
			m.Scale(scale);
		m.Set_Translation(where);
		p[i].Transform = m;
	}
}

}
