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

// FILE: EnhancedGraphicsOptions.h //////////////////////////////////////////////
// Fire & Manoeuvre graphics settings (shadows, lighting, post-processing) shown in
// the stock Options menu's Advanced Display panel. The controls are created at
// runtime, cloned from the panel's own checkboxes so they match the menu's look.
// A page button switches the panel between the stock settings and a second page
// holding the new ones, a tab at a time: a toggle per effect, most with a strength bar
// (0..200%, default in the middle, marked). See EnhancedGraphicsLayout.h.
/////////////////////////////////////////////////////////////////////////////////

#pragma once

#include "Lib/BaseType.h"
#include "Common/UnicodeString.h"

class GameWindow;
class OptionPreferences;

namespace EnhancedGraphicsOptions
{

// templateCheckBox / templateSlider: an existing checkbox and horizontal slider in the
// panel to copy the look from (without a slider there are no strength controls).
// acceptButton / backButton: the panel's buttons (kept visible on both pages).
void create(GameWindow *advancedPanel, GameWindow *templateCheckBox, GameWindow *templateSlider,
	GameWindow *acceptButton, GameWindow *backButton);

// Back to the stock page (call when the panel is shown). In a match, where the
// stock detail settings are locked, the panel shows only the enhanced page.
void showStockPage();
void setInGame(Bool inGame);

// "Advanced Graphics" button beside the Detail dropdown, cloned from templateButton.
GameWindow *createAdvancedButton(GameWindow *detailCombo, GameWindow *templateButton);
Bool isAdvancedButton(GameWindow *control);

// Controls <- current settings (TheGlobalData).
void populate();

// Controls -> TheWritableGlobalData and the Options.ini preferences.
void save(OptionPreferences *pref);

// Controls <- built-in defaults (not saved until accepted).
void setDefaults();

// Call for GBM_SELECTED; returns TRUE if the control was one of ours and was handled.
Bool handleSelected(GameWindow *control);

// Diagnostics: while the enhanced page is showing, mouse presses and releases (and the
// window they reach) are written to ~/Library/Logs/FireAndManoeuvre/options-clicks.log.
void noteMouse(UnsignedInt msg, Int x, Int y, GameWindow *hit, Bool grabbed);

// Each frame: keeps the "Prepare All Textures" button's text up to date.
void tick();

// Window pointers are released with the options layout.
void shutdown();

// GeneralsX @feature Jarrod Strachan 23/12/2026 The same settings for the new options screen, which draws them itself.
struct Setting
{
	const char *label;       // to be fetched
	const wchar_t *measure;  // what the strength changes
	const wchar_t *help;
	Bool levels;             // Off / Low / Medium / High rather than off / on
	Int level;
	Int strength;            // percent, -1 for none
	Int most;                // as far as it goes
	Bool able;               // FALSE: this computer cannot draw it; the choice is kept, but does nothing
	UnicodeString why;       // and why not, in a few words
	UnicodeString reason;    // and in full
};
Bool ready();                          // the options are loaded
Int tabCount();
const char *tabLabel(Int tab);
Int settingCount(Int tab);
Setting setting(Int tab, Int index);
void change(Int tab, Int index, Int level, Int strength);
enum Preset { PRESET_FAST, PRESET_BALANCED, PRESET_BEST };
void usePreset(Preset preset);
UnicodeString prepareLabel();          // "Prepare All Textures", or how far it is
void pressPrepare();

// GeneralsX @feature Jarrod Strachan 25/12/2026 What this computer can draw (GraphicsAbility.h).
UnicodeString modeLine();              // the card, and whether all of the graphics can be had with it
void tellOnce();                       // a message if not, unless it was shown before; call on the main menu

// Every window was destroyed at once: nothing of them may be touched any more.
void windowsGone();

} // namespace EnhancedGraphicsOptions
