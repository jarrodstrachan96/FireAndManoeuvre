/*
**	Command & Conquer Generals Zero Hour(tm)
**	Copyright 2026 Electronic Arts Inc.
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

// GeneralsX @feature Jarrod Strachan 28/12/2026 What the graphics card was given to do, for the log of a card that stopped answering
// (vulkan.log, which crash reports take along). It knows nothing of Vulkan, and costs next to nothing while all is well.

#pragma once

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <deque>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace GeneralsX
{
namespace Graphics
{
namespace VulkanMetal
{

inline int64_t recorderNow()
{
	return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

// One step of the drawing. (All names must last: see CardRecorder::lasting.)
struct RecordedPass
{
	const char *name = "";
	uint32_t width = 0u, height = 0u, draws = 0u, shaderChanges = 0u;
	uint64_t target = 0u; // the picture drawn into
	std::array<const char *, 4> shaders = {}; // the first few

	void shader(const char *called)
	{
		if (shaderChanges < shaders.size())
			shaders[shaderChanges] = called;
		++shaderChanges;
	}
};

// All that is sent to the card at once.
struct RecordedWork
{
	uint64_t number = 0u;
	int64_t begun = 0, sent = 0, done = 0;
	bool shown = false; // ends with a picture on the screen
	std::vector<RecordedPass> passes;
	std::vector<uint8_t> came; // how far the card came with each step (see StepCame), if that was looked into
};
enum StepCame : uint8_t { kStepNotBegun = 0u, kStepBegun = 1u, kStepDone = 2u };

// Left in the card's own list of commands, so that it can say how far it came.
struct CardMark
{
	const char *name = "";
	uint64_t work = 0u;
	uint32_t pass = 0u, draw = 0u;
	bool end = false;
	std::string text() const
	{
		char t[160];
		std::snprintf(t, sizeof(t), draw ? "%s %.90s, work %llu, pass %u, draw %u" : "%s %.90s, work %llu, pass %u", end ? "end of" : "start of", name,
			static_cast<unsigned long long>(work), pass, draw);
		return t;
	}
};

class CardRecorder
{
public:
	// The same text again gives the same letters, which stay for good.
	const char *lasting(const std::string &text)
	{
		const std::lock_guard<std::mutex> lock(m_mutex);
		return m_names.insert(text).first->c_str();
	}

	// (kept for the last of them; the card is never further behind than that)
	const CardMark *mark(const CardMark &m)
	{
		std::call_once(m_marksMade, [this]() { m_marks = std::make_unique<CardMark[]>(kMarks); });
		CardMark &to = m_marks[m_nextMark.fetch_add(1u, std::memory_order_relaxed) % kMarks];
		to = m;
		return &to;
	}

	void event(const char *format, ...)
	{
		char text[200];
		va_list a;
		va_start(a, format);
		std::vsnprintf(text, sizeof(text), format, a);
		va_end(a);
		const std::lock_guard<std::mutex> lock(m_mutex);
		m_events.emplace_back(recorderNow(), text);
		if (m_events.size() > 600u)
			m_events.pop_front();
	}

	void sent(RecordedWork &&work)
	{
		work.sent = recorderNow();
		const std::lock_guard<std::mutex> lock(m_mutex);
		m_works.push_back(std::move(work));
		if (m_works.size() > 40u)
			m_works.pop_front();
	}

	// GeneralsX @feature Jarrod Strachan 29/12/2026 The work that the card died in, and the one before it, kept however much is sent
	// after. A player's card died 300 ms before the driver told: 28 works later, all of which it had called done. The log then held
	// every step of the last few, which the card had never seen.
	void cut(uint64_t number, std::vector<uint8_t> came)
	{
		const std::lock_guard<std::mutex> lock(m_mutex);
		if (!m_cut.empty())
			return;
		for (auto w = m_works.begin(); w != m_works.end(); ++w)
			if (w->number == number)
			{
				w->came = std::move(came);
				if (w != m_works.begin())
					m_cut.push_back(*std::prev(w));
				m_cut.push_back(*w);
				m_cutAt = recorderNow();
				return;
			}
	}
	// (it went on after all)
	void notCut()
	{
		const std::lock_guard<std::mutex> lock(m_mutex);
		m_cut.clear();
	}
	// In a few words, for the report itself; empty if it is not known.
	std::string whereCut()
	{
		const std::lock_guard<std::mutex> lock(m_mutex);
		if (m_cut.empty())
			return std::string();
		const RecordedWork &w = m_cut.back();
		size_t i = 0u;
		while (i < w.came.size() && w.came[i] == kStepDone)
			++i;
		char t[160];
		if (w.came.empty())
			std::snprintf(t, sizeof(t), "work %llu of %zu steps, not known in which", static_cast<unsigned long long>(w.number), w.passes.size());
		else if (i < w.came.size() && i < w.passes.size())
			std::snprintf(t, sizeof(t), "step %zu of %zu, %.60s (%s), work %llu", i + 1u, w.passes.size(), w.passes[i].name, w.came[i] == kStepBegun ? "begun" : "not begun",
				static_cast<unsigned long long>(w.number));
		else
			std::snprintf(t, sizeof(t), "after step %zu of %zu, work %llu", i, w.passes.size(), static_cast<unsigned long long>(w.number));
		return t;
	}
	void done(uint64_t number)
	{
		const std::lock_guard<std::mutex> lock(m_mutex);
		for (auto w = m_works.rbegin(); w != m_works.rend(); ++w)
			if (w->number == number)
			{
				w->done = recorderNow();
				return;
			}
	}

	// What the driver says of a shader: its registers, the memory of its own that it needs, and so on.
	void shader(const std::string &name, const std::string &says)
	{
		const std::lock_guard<std::mutex> lock(m_mutex);
		m_shaders[name] = says;
	}

	// where: tells of a picture's place in the card's memory.
	template <class Where> void write(FILE *f, int64_t lost, Where &&where)
	{
		const std::lock_guard<std::mutex> lock(m_mutex);
		const auto steps = [&](const RecordedWork &w)
		{
			static const char *const kCame[] = { "NOT BEGUN  ", "NOT DONE   ", "done       " };
			for (size_t i = 0u; i < w.passes.size(); ++i)
			{
				const RecordedPass &p = w.passes[i];
				std::fprintf(f, "  %3zu  %s%-34s %5u x %-5u %4u draws ", i + 1u, w.came.empty() ? "" : i < w.came.size() ? kCame[w.came[i] % 3u] : "?          ", p.name, p.width, p.height, p.draws);
				for (const char *s : p.shaders)
					if (s)
						std::fprintf(f, " %s", s);
				if (p.shaderChanges > p.shaders.size())
					std::fprintf(f, " and %u changes more", p.shaderChanges - static_cast<uint32_t>(p.shaders.size()));
				const std::string at = p.target ? where(p.target) : std::string();
				std::fprintf(f, "%s%s\n", at.empty() ? "" : ", into ", at.c_str());
			}
		};
		if (!m_cut.empty())
		{
			std::fprintf(f, "\nTHE WORK THAT THE CARD DIED IN (found %lld ms before the driver told of it), after the one before it\n", static_cast<long long>(lost - m_cutAt));
			for (const RecordedWork &w : m_cut)
			{
				std::fprintf(f, "work %llu: begun %lld, sent %lld, %zu passes\n", static_cast<unsigned long long>(w.number), static_cast<long long>(lost - w.begun),
					static_cast<long long>(lost - w.sent), w.passes.size());
				steps(w);
			}
		}
		std::fprintf(f, "\nWORK GIVEN TO THE CARD (times in ms before it stopped; the newest last)\n");
		size_t waiting = 0u;
		for (const RecordedWork &w : m_works)
			waiting += w.done == 0 ? 1u : 0u;
		size_t i = 0u;
		const RecordedWork *last = nullptr;
		for (const RecordedWork &w : m_works)
		{
			std::fprintf(f, "work %llu: begun %lld, sent %lld, ", static_cast<unsigned long long>(w.number), static_cast<long long>(lost - w.begun), static_cast<long long>(lost - w.sent));
			if (w.done)
				std::fprintf(f, "done %lld", static_cast<long long>(lost - w.done));
			else
				std::fprintf(f, "NOT DONE");
			std::fprintf(f, ", %zu passes%s\n", w.passes.size(), w.shown ? ", shown on the screen" : "");
			if (last)
				tellChanges(f, *last, w);
			last = &w;
			// (each step of what was not done, and of the last few that were; it is the oldest of these that the card stopped in,
			// if it is not known better)
			if (++i + (m_cut.empty() ? waiting + 3u : 1u) <= m_works.size() || std::ftell(f) > kMostOfLog - 40000)
				continue;
			steps(w);
		}
		// The most important stands at the top, and there is only so much room (see kMostOfLog): so these two lists end where it does.
		if (!m_shaders.empty())
			std::fprintf(f, "\nSHADERS, AS THE DRIVER MADE THEM\n");
		const long shadersEnd = std::ftell(f) + 35000;
		size_t left = m_shaders.size();
		for (auto s = m_shaders.begin(); s != m_shaders.end() && std::ftell(f) < (std::min)(shadersEnd, kMostOfLog); ++s, --left)
			std::fprintf(f, "%s: %.600s\n", s->first.c_str(), s->second.c_str());
		if (left)
			std::fprintf(f, "and %zu more\n", left);
		std::fprintf(f, "\nWHAT HAPPENED BEFORE (ms before it stopped; the newest first)\n");
		for (auto e = m_events.rbegin(); e != m_events.rend() && std::ftell(f) < kMostOfLog; ++e)
			std::fprintf(f, "%9lld  %s\n", static_cast<long long>(lost - e->first), e->second.c_str());
	}

private:
	// Which steps this work has more or fewer of than the one before.
	static void tellChanges(FILE *f, const RecordedWork &before, const RecordedWork &w)
	{
		std::map<std::string, int> more;
		for (const RecordedPass &p : w.passes)
			++more[p.name];
		for (const RecordedPass &p : before.passes)
			--more[p.name];
		bool any = false;
		for (const auto &x : more)
			if (x.second)
			{
				std::fprintf(f, "%s%+d %s", any ? ", " : "       steps: ", x.second, x.first.c_str());
				any = true;
			}
		if (any)
			std::fprintf(f, "\n");
	}
	static constexpr size_t kMarks = 1u << 17;
	static constexpr long kMostOfLog = 112000; // a crash report takes along the last 120000 bytes of a log, no more (Report.cpp)
	std::mutex m_mutex;
	std::set<std::string> m_names;
	std::deque<std::pair<int64_t, std::string>> m_events;
	std::deque<RecordedWork> m_works;
	std::vector<RecordedWork> m_cut;
	int64_t m_cutAt = 0;
	std::map<std::string, std::string> m_shaders;
	std::once_flag m_marksMade;
	std::unique_ptr<CardMark[]> m_marks;
	std::atomic<size_t> m_nextMark{ 0u };
};

} // namespace VulkanMetal
} // namespace Graphics
} // namespace GeneralsX
