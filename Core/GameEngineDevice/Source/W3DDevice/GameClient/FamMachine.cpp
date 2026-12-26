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

// FILE: FamMachine.cpp //////////////////////////////////////////////////////////
// Fire & Manoeuvre: how the parts of machines, buildings and animals move; see FamMachine.h.
/////////////////////////////////////////////////////////////////////////////////

// GeneralsX @feature Jarrod Strachan 25/12/2026 Doors, cranes, dishes and legs move with weight.
#include "W3DDevice/GameClient/FamMachine.h"

#include "Common/GlobalData.h"
#include "WW3D2/pivot.h"
#include "WW3D2/rendobj.h"
#include "WW3D2/ww3d.h"

#include <algorithm>
#include <cmath>

namespace FamMachine
{
namespace
{

const Real DAMPED = 0.78f;			// a touch less than 1: it swings over by a hair, and settles
const Real WHIRLS_FROM = 6.0f;		// 1/s
const Real WHIRLS_NO_MORE = 4.0f;
const Real GOES_OVER = 0.5f;		// s, after another animation has begun

Real lengthOf(const Vector3 &v) { return sqrtf(v.X * v.X + v.Y * v.Y + v.Z * v.Z); }

// The way from one turn to another, as axis times angle.
Vector3 between(const Quaternion &from, const Quaternion &to)
{
	Quaternion d = to * Conjugate(from);
	if (d.W < 0.0f)
		d = -d;
	const Real s = sqrtf(d.X * d.X + d.Y * d.Y + d.Z * d.Z);
	const Real k = s > 0.05f ? 2.0f * atan2f(s, d.W) / s : 2.0f + s * s / 3.0f;
	return Vector3(d.X * k, d.Y * k, d.Z * k);
}
Quaternion turned(const Quaternion &q, const Vector3 &by)
{
	const Real a = lengthOf(by);
	const Bool little = a < 0.1f;
	const Real k = little ? 0.5f - a * a / 48.0f : sinf(a * 0.5f) / a;
	return Normalize(Quaternion(by.X * k, by.Y * k, by.Z * k, little ? 1.0f - a * a / 8.0f : cosf(a * 0.5f)) * q);
}

// Where a part is as its parent sees it. Both may be larger than life by the same amount.
void asSeenFrom(const Matrix3D &parent, const Matrix3D &part, Matrix3D &m)
{
	const Real grown = 1.0f / (parent[0][0] * parent[0][0] + parent[1][0] * parent[1][0] + parent[2][0] * parent[2][0]);
	const Vector3 d = part.Get_Translation() - parent.Get_Translation();
	for (Int r = 0; r < 3; ++r)
	{
		for (Int c = 0; c < 3; ++c)
			m[r][c] = (parent[0][r] * part[0][c] + parent[1][r] * part[1][c] + parent[2][r] * part[2][c]) * grown;
		m[r][3] = (parent[0][r] * d.X + parent[1][r] * d.Y + parent[2][r] * d.Z) * grown;
	}
}
Bool same(const Matrix3D &a, const Matrix3D &b)
{
	Real off = 0.0f;
	for (Int r = 0; r < 3; ++r)
		off = std::max({ off, fabsf(a[r][0] - b[r][0]), fabsf(a[r][1] - b[r][1]), fabsf(a[r][2] - b[r][2]), fabsf(a[r][3] - b[r][3]) * 0.05f });
	return off < 2e-5f;
}

} // namespace

void Spring::step(Real to, Real seconds, Real quick, Real damped)
{
	const Int n = std::clamp(Int(ceilf(seconds * 120.0f)), 0, 60);
	for (Int i = 0; i < n; ++i)
	{
		const Real h = seconds / n;
		rate += (quick * quick * (to - at) - 2.0f * damped * quick * rate) * h;
		at += rate * h;
	}
}

Parts::Parts(Real size) : m_quick(std::clamp(80.0f / sqrtf(std::max(size, 1.0f)), 9.0f, 26.0f))
{
}

void Parts::changes()
{
	m_sinceChange = 0.0f;
}

void Parts::Apply(PivotClass *pivots, int count)
{
	if (TheGlobalData == nullptr || TheGlobalData->isNewAnimations())
		step(pivots, count, WW3D::Get_Logic_Time_Milliseconds());
	else
		m_begun = FALSE;
}

void Parts::step(PivotClass *p, Int count, UnsignedInt now)
{
	const Int gone = Int(now - m_now);
	const Bool anew = !m_begun || gone < 0 || gone > 500 || Int(m_parts.size()) != count; // not seen for a while: nobody knows how it stood
	if (Int(m_parts.size()) != count)
		m_parts.assign(count, Part());
	const Real dt = anew ? 0.0f : gone * 0.001f;
	m_begun = TRUE;
	m_now = now;
	m_sinceChange += dt;
	const Bool goesOver = m_sinceChange <= GOES_OVER;
	const Int steps = std::clamp(Int(ceilf(dt * 120.0f)), 1, 60);
	const Real h = dt / steps;

	m_theirs.resize(count);
	m_moved.assign(count, 0);
	for (Int i = 0; i < count; ++i)
		m_theirs[i] = p[i].Transform;

	for (Int i = 1; i < count; ++i)
	{
		const Int parent = p[i].Parent != nullptr ? p[i].Parent->Index : 0;
		Part &part = m_parts[i];
		Matrix3D seen;
		asSeenFrom(m_theirs[parent], m_theirs[i], seen);
		// Most parts of most things stand still.
		if (part.rests && !anew && same(seen, part.seen))
		{
			if (m_moved[parent])
			{
				m_moved[i] = 1;
				Matrix3D::Multiply(p[parent].Transform, seen, &p[i].Transform);
			}
			continue;
		}
		part.seen = seen;
		const Quaternion turn = Normalize(Build_Quaternion(seen));
		const Vector3 at = seen.Get_Translation();

		Bool follows = part.known && !anew && p[i].IsVisible && !p[i].Is_Captured(); // what the game turns by hand has its weight already
		if (follows && dt > 0.0f)
		{
			const Vector3 by = between(part.aimed, turn), went = at - part.meant;
			const Real angle = lengthOf(by), way = lengthOf(went), size = lengthOf(at) + 1.0f;
			part.whirls = !goesOver && angle / dt > (part.whirls ? WHIRLS_NO_MORE : WHIRLS_FROM);
			if (part.whirls)
				part.spin = by * (1.0f / dt);
			// An animation that puts it back to where it began means to do so.
			if (!goesOver && way > 3.0f * part.wentBy + 0.12f * size + 40.0f * dt)
				follows = FALSE;
			part.wentBy = way;
		}
		if (!follows)
		{
			part.turn = turn;
			part.at = at;
			part.spin.Set(0.0f, 0.0f, 0.0f);
			part.speed.Set(0.0f, 0.0f, 0.0f);
			part.wentBy = 0.0f;
			part.whirls = FALSE;
		}
		else if (dt > 0.0f)
		{
			for (Int s = 0; s < steps; ++s)
			{
				part.speed += ((at - part.at) * (m_quick * m_quick) - part.speed * (2.0f * DAMPED * m_quick)) * h;
				part.at += part.speed * h;
				if (!part.whirls)
				{
					part.spin += (between(part.turn, turn) * (m_quick * m_quick) - part.spin * (2.0f * DAMPED * m_quick)) * h;
					part.turn = turned(part.turn, part.spin * h);
				}
			}
			if (part.whirls)
				part.turn = turn;
		}
		part.aimed = turn;
		part.meant = at;
		part.known = TRUE;

		const Bool off = lengthOf(part.at - at) > 0.002f || (!part.whirls && lengthOf(between(part.turn, turn)) > 0.0005f);
		part.rests = !off && !part.whirls && lengthOf(part.speed) < 0.02f && lengthOf(part.spin) < 0.005f;
		if (part.rests)
		{
			part.at = at;
			part.turn = turn;
			part.speed.Set(0.0f, 0.0f, 0.0f);
			part.spin.Set(0.0f, 0.0f, 0.0f);
			part.wentBy = 0.0f;
		}
		if (!off && !m_moved[parent])
			continue;
		m_moved[i] = 1;
		Matrix3D own;
		Build_Matrix3D(off ? part.turn : turn, own);
		own.Set_Translation(off ? part.at : at);
		Matrix3D::Multiply(p[parent].Transform, own, &p[i].Transform);
	}
}

void animated(RenderObjClass *robj)
{
	HTreeClass *tree = robj != nullptr ? const_cast<HTreeClass *>(robj->Get_HTree()) : nullptr;
	if (tree == nullptr || tree->Num_Pivots() < 2)
		return;
	Parts *parts = static_cast<Parts *>(tree->Fam_Peek_Weight());
	if (parts == nullptr)
	{
		SphereClass whole;
		robj->Get_Obj_Space_Bounding_Sphere(whole);
		tree->Fam_Set_Weight(new Parts(whole.Radius));
	}
	else
		parts->changes();
}

} // namespace FamMachine
