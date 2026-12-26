#include "Common/GraphicsAbility.h"
#include "GameClient/EnhancedGraphicsHelp.h"
#include "GameClient/EnhancedGraphicsLayout.h"
#include <gtest/gtest.h>
#include <set>
#include <string>
#include <vector>

using namespace EnhancedGraphicsLayout;

namespace
{
// The panel as measured in the player's log at 2560x1440, scaled to other UI widths.
// text: how wide the letters are compared with that screen.
Input inputFor(int uiW, int uiH, double text = 1.0)
{
	const double sx = uiW / 2560.0, sy = uiH / 1440.0;
	Input in = {};
	in.panelW = int(1552 * sx);
	in.areaTop = int(135 * sy);
	in.areaBottom = int(945 * sy);
	in.margin = int(54 * sx);
	in.lineH = int(60 * sy);
	in.tabs = 7;
	in.tabTextW = int(150 * sx * text);
	in.rows = 10;
	in.labelW = int(490 * sx * text);
	in.percentW = int(280 * sx * text);  // "Brightness 200%"
	in.helpH = int(150 * sy);            // three lines
	return in;
}
bool overlap(const Rect &a, const Rect &b)
{
	return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h;
}
}

TEST(EnhancedGraphicsLayoutTest, NothingOverlapsOrLeavesThePanel)
{
	const int screens[][2] = { { 800, 600 }, { 1024, 768 }, { 1280, 720 }, { 1280, 800 }, { 1920, 1080 }, { 2560, 1440 }, { 3840, 2160 } };
	for (const auto &s : screens)
		for (double text : { 0.8, 1.0, 1.3, 1.6 })
		{
			const Input in = inputFor(s[0], s[1], text);
			const Layout l = compute(in);
			std::vector<Rect> all;
			EXPECT_EQ(l.helpH, in.helpH) << s[0] << "x" << s[1];
			all.push_back(l.help());
			for (int i = 0; i < in.tabs; ++i)
				all.push_back(l.tab(i));
			for (int r = 0; r < in.rows; ++r)
				for (const Rect &rect : { l.label(r), l.slider(r), l.percent(r) })
					all.push_back(rect);
			for (size_t i = 0; i < all.size(); ++i)
			{
				EXPECT_GE(all[i].x, in.margin);
				EXPECT_LE(all[i].x + all[i].w, in.panelW - in.margin);
				EXPECT_GE(all[i].y, in.areaTop);
				EXPECT_LE(all[i].y + all[i].h, in.areaBottom) << s[0] << "x" << s[1] << " text " << text;
				for (size_t j = i + 1; j < all.size(); ++j)
					EXPECT_FALSE(overlap(all[i], all[j])) << i << "," << j << " at " << s[0] << "x" << s[1] << " text " << text;
			}
			EXPECT_GE(l.sliderW, in.lineH * (text > 1.5 ? 3 : 4) / 2) << s[0] << "x" << s[1] << " text " << text;
		}
}

TEST(EnhancedGraphicsLayoutTest, EveryStepOfABarCanBeSetAndSeen)
{
	for (int barW : { 150, 300, 700 })
	{
		const int barH = 40;
		EXPECT_EQ(valueAt(-50, 0, barW, barH, 0, 200, 5), 0);
		EXPECT_EQ(valueAt(barW + 50, 0, barW, barH, 0, 200, 5), 200);
		int last = -1;
		for (int v = 0; v <= 200; v += 5)
		{
			const int knob = knobAt(v, 0, barW, barH, 0, 200);
			EXPECT_GT(knob, last); // each step moves the knob
			last = knob;
			EXPECT_LE(knob + knobWidth(barH), barW);
			EXPECT_EQ(valueAt(knob + knobWidth(barH) / 2, 0, barW, barH, 0, 200, 5), v);
		}
	}
}

TEST(EnhancedGraphicsLayoutTest, WithoutRoomTheSettingsComeBeforeTheExplanation)
{
	Input in = inputFor(1280, 720);
	in.helpH = in.areaBottom - in.areaTop;
	const Layout l = compute(in);
	EXPECT_EQ(l.helpH, 0);
	EXPECT_EQ(l.step, compute([&] { Input none = in; none.helpH = 0; return none; }()).step);
}

TEST(EnhancedGraphicsHelpTest, EverySettingIsExplainedBriefly)
{
	std::set<std::string> names;
	for (const EnhancedGraphicsHelp::Help &h : EnhancedGraphicsHelp::kHelp)
	{
		EXPECT_TRUE(names.insert(h.name).second) << h.name << " twice";
		const std::wstring text = h.text, measure = h.measure;
		EXPECT_GT(text.size(), 30u) << h.name;
		EXPECT_LE(text.size(), 170u) << h.name;   // three lines with the setting's name
		EXPECT_LE(measure.size(), 10u) << h.name;
		// A slider is always explained, and nothing else claims to have one.
		EXPECT_EQ(!measure.empty(), text.find(L"slider") != std::wstring::npos) << h.name;
	}
	EXPECT_EQ(EnhancedGraphicsHelp::find("nothing"), nullptr);
}

// What a player reads on a computer that cannot draw all of it.
TEST(GraphicsAbilityTest, SaysWhatIsMissingInAFewWords)
{
	using namespace GraphicsAbility;
	Ability &a = now();
	const Ability was = a;
	a = {};
	a.card = "NVIDIA GeForce RTX 3060 Laptop GPU";
	EXPECT_TRUE(has(NEEDS_FULL) && has(NEEDS_RAY_TRACING) && !isMissing());
	EXPECT_EQ(line(), L"NVIDIA GeForce RTX 3060 Laptop GPU: full graphics");
	a.rayTracing = false;
	EXPECT_TRUE(has(NEEDS_FULL) && !has(NEEDS_RAY_TRACING));
	EXPECT_EQ(line(), L"NVIDIA GeForce RTX 3060 Laptop GPU: full graphics, no ray tracing");
	a.full = false;
	a.rayTracing = true; // means nothing without the rest
	a.card = "Intel(R) UHD Graphics 620";
	a.driver = "Direct3D 11 (Native)";
	a.why = "Intel(R) UHD Graphics 620 has Vulkan 1.2.";
	EXPECT_TRUE(has(NEEDS_NOTHING) && !has(NEEDS_FULL) && !has(NEEDS_RAY_TRACING) && !has(NEEDS_HDR) && isMissing());
	EXPECT_EQ(line(), L"Intel UHD Graphics 620: reduced graphics (Direct3D 11)");
	EXPECT_EQ(message(), L"Intel UHD Graphics 620 has Vulkan 1.2. The new light and effects need Vulkan 1.3, so they are off; the rest of the game is as it should be. A newer graphics driver may turn them on.");
	const int number = messageNumber();
	EXPECT_GT(number, 0);
	a.why = "Intel(R) UHD Graphics 620 lacks scalarBlockLayout.";
	EXPECT_NE(messageNumber(), number);
	for (const Need need : { NEEDS_FULL, NEEDS_RAY_TRACING, NEEDS_HDR })
	{
		EXPECT_LE(reason(need).size(), 230u);
		EXPECT_LE(briefly(need).size(), 22u);
	}
	a.chosen = true;
	EXPECT_FALSE(isMissing());
	EXPECT_NE(reason(NEEDS_FULL).find(L"you chose"), std::wstring::npos);
	a = was;
}
