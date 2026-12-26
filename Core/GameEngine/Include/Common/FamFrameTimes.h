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
// FILE: FamFrameTimes.h /////////////////////////////////////////////////////////
// Fire & Manoeuvre: where the processor's time goes in a frame, for graphics-perf.log.
// FAM_FRAME_TIME("name") times the rest of its block; time in a block inside it is counted
// there only, so the parts add up to the frame. Main thread only. Reads clocks, nothing else.
/////////////////////////////////////////////////////////////////////////////////
#pragma once

#include <chrono>
#include <cstring>

namespace FamFrameTimes
{
struct Part
{
	const char *name;
	double ms;
};
constexpr int kMaxParts = 32;
inline Part s_parts[kMaxParts] = {};
inline int s_count = 0;

inline int part(const char *name)
{
	for (int i = 0; i < s_count; ++i)
		if (std::strcmp(s_parts[i].name, name) == 0)
			return i;
	if (s_count >= kMaxParts)
		return kMaxParts - 1;
	s_parts[s_count] = Part{ name, 0.0 };
	return s_count++;
}

class Scope;
inline Scope *s_top = nullptr;

class Scope
{
public:
	explicit Scope(int index) : m_index(index), m_parent(s_top), m_start(std::chrono::steady_clock::now()) { s_top = this; }
	~Scope()
	{
		const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - m_start).count();
		s_parts[m_index].ms += ms - m_inner;
		if (m_parent)
			m_parent->m_inner += ms;
		s_top = m_parent;
	}
	Scope(const Scope &) = delete;
	Scope &operator=(const Scope &) = delete;

private:
	int m_index;
	Scope *m_parent;
	double m_inner = 0.0;
	std::chrono::steady_clock::time_point m_start;
};
} // namespace FamFrameTimes

#define FAM_FRAME_TIME_JOIN2(a, b) a##b
#define FAM_FRAME_TIME_JOIN(a, b) FAM_FRAME_TIME_JOIN2(a, b)
#define FAM_FRAME_TIME(name) \
	static const int FAM_FRAME_TIME_JOIN(famPart, __LINE__) = FamFrameTimes::part(name); \
	FamFrameTimes::Scope FAM_FRAME_TIME_JOIN(famScope, __LINE__)(FAM_FRAME_TIME_JOIN(famPart, __LINE__))
