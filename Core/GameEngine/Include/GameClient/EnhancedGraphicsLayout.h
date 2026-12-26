// FILE: EnhancedGraphicsLayout.h //////////////////////////////////////////////
// Fire & Manoeuvre: where everything goes on the enhanced graphics page (see
// EnhancedGraphicsOptions.h): a strip of tabs, and under it one row per setting of
// the chosen tab (toggle, strength bar, what the bar changes and its percentage), and
// at the bottom a box that explains the setting under the mouse. Plain arithmetic on measured
// sizes, always inside the panel, so it can be tested without the game.
/////////////////////////////////////////////////////////////////////////////////

#pragma once

#include <algorithm>

namespace EnhancedGraphicsLayout
{

struct Rect
{
	int x, y, w, h;
};

struct Input
{
	int panelW;       // the stock panel's width: the page never needs more
	int areaTop;      // the settings area, relative to the panel
	int areaBottom;
	int margin;
	int lineH;        // height of one of the panel's own checkboxes
	int tabs;
	int tabTextW;     // widest tab name
	int rows;         // most rows on any tab
	int labelW;       // widest toggle (box and text)
	int percentW;     // widest "Brightness 200%"
	int helpH;        // the explanation at its longest, with its frame
};

struct Layout
{
	int left, innerW, gap;
	int tabsPerRow, tabRows, tabW, tabH, tabTop;
	int rowsTop, rowH, step;
	int labelW, sliderX, sliderW, percentX, percentW;
	int helpY, helpH;  // (height 0: no room for it)

	Rect tab(int i) const { return { left + (i % tabsPerRow) * (tabW + gap), tabTop + (i / tabsPerRow) * (tabH + gap), tabW, tabH }; }
	Rect label(int row) const { return { left, rowsTop + row * step, labelW, rowH }; }
	Rect slider(int row) const { return { sliderX, rowsTop + row * step, sliderW, rowH }; }
	Rect percent(int row) const { return { percentX, rowsTop + row * step, percentW, rowH }; }
	Rect help() const { return { left, helpY, innerW, helpH }; }
};

inline Layout compute(const Input &in)
{
	Layout l = {};
	l.left = in.margin;
	l.innerW = std::max(1, in.panelW - 2 * in.margin);
	l.gap = std::max(3, in.lineH / 5);

	// As few rows of equal tabs as their names allow.
	const int tabs = std::max(1, in.tabs);
	const int wantW = in.tabTextW + in.lineH / 2;
	for (l.tabRows = 1; ; ++l.tabRows)
	{
		l.tabsPerRow = (tabs + l.tabRows - 1) / l.tabRows;
		l.tabW = (l.innerW - (l.tabsPerRow - 1) * l.gap) / l.tabsPerRow;
		if (l.tabW >= wantW || l.tabsPerRow == 1)
			break;
	}
	l.tabH = in.lineH + in.lineH / 6;
	l.tabTop = in.areaTop;
	l.rowsTop = l.tabTop + l.tabRows * (l.tabH + l.gap) + in.lineH / 3;

	const int rows = std::max(1, in.rows);
	const int all = in.areaBottom - l.rowsTop;
	// The explanation keeps to the bottom, unless the settings would have to be squeezed for it.
	const int helpGap = in.lineH / 4;
	l.helpH = (in.helpH > 0 && all - in.helpH - helpGap >= rows * in.lineH * 3 / 4) ? in.helpH : 0;
	l.helpY = in.areaBottom - l.helpH;
	const int space = std::max(rows, all - (l.helpH > 0 ? l.helpH + helpGap : 0));
	l.step = std::min(space / rows, in.lineH * 4 / 3);
	l.rowH = std::min(in.lineH, l.step);

	// Label, bar, percentage: the bar takes what is left, but is not stretched needlessly.
	const int colGap = std::max(4, in.lineH / 2);
	l.percentW = in.percentW;
	l.labelW = std::min(in.labelW, l.innerW * 3 / 5);
	l.sliderX = l.left + l.labelW + colGap;
	l.sliderW = std::max(1, l.left + l.innerW - l.percentW - colGap - l.sliderX);
	l.percentX = l.sliderX + l.sliderW + colGap;
	return l;
}

// A bar's value under the mouse: the ends are reachable (the knob stays inside the
// bar) and it moves in steps, so that 100% is easy to hit.
inline int knobWidth(int barH) { return std::max(5, barH / 4); }

inline int valueAt(int mouseX, int barX, int barW, int barH, int lo, int hi, int snap)
{
	const int knob = knobWidth(barH);
	const int span = std::max(1, barW - knob);
	const int at = std::clamp(mouseX - barX - knob / 2, 0, span);
	const int value = lo + (at * (hi - lo) + span / 2) / span;
	return std::clamp((value + snap / 2) / snap * snap, lo, hi);
}

// Left edge of the knob for a value.
inline int knobAt(int value, int barX, int barW, int barH, int lo, int hi)
{
	const int span = std::max(1, barW - knobWidth(barH));
	return barX + (std::clamp(value, lo, hi) - lo) * span / std::max(1, hi - lo);
}

} // namespace EnhancedGraphicsLayout
