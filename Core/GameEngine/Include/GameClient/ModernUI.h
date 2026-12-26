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

// FILE: ModernUI.h /////////////////////////////////////////////////////////////
// Fire & Manoeuvre: the drawing and input base of the new menus and in-match controls.
//
// A screen is a function that is run every frame. It draws itself with the calls below, and a
// control's call says whether it was just used. Sizes are in design units: the screen is always
// about 900 of them high, whatever the resolution, and gets wider with the display.
//
// What a control does must not happen while windows are being painted, for it may destroy them.
// Screens hand it to later(), and it runs on the next update.
//
// Client side only. Nothing here may touch GameLogic other than by the messages the original
// controls send.
/////////////////////////////////////////////////////////////////////////////////

#pragma once

#include "Common/UnicodeString.h"
#include "GameClient/Color.h"
#include "GameClient/GameWindow.h"

#include <functional>
#include <string>
#include <vector>

class Image;

namespace ModernUI
{

struct Rect
{
	Real x, y, w, h;

	Real right() const { return x + w; }
	Real bottom() const { return y + h; }
	Bool has( Real px, Real py ) const { return px >= x && py >= y && px < x + w && py < y + h; }
	Rect inset( Real by ) const { return Rect{ x + by, y + by, w - 2 * by, h - 2 * by }; }
	Rect inset( Real across, Real down ) const { return Rect{ x + across, y + down, w - 2 * across, h - 2 * down }; }

	// Cut a piece off one side and keep the rest.
	Rect cutTop( Real size, Real gap = 0 );
	Rect cutBottom( Real size, Real gap = 0 );
	Rect cutLeft( Real size, Real gap = 0 );
	Rect cutRight( Real size, Real gap = 0 );

	// One of so many equal cells side by side, or on top of each other.
	Rect column( Int index, Int count, Real gap ) const;
	Rect row( Int index, Int count, Real gap ) const;
};

// The design's colours, 0xAARRGGBB.
namespace Paint
{
	const Color Ink = 0xFF151916;
	const Color Paper = 0xFFF3F1E7;
	const Color Soft = 0xFFB9BEB0;
	const Color Accent = 0xFFF0532D;
	const Color AccentHot = 0xFFFF6D49;
	const Color Info = 0xFF9FC9DC;
	const Color Good = 0xFF8FD069;
	const Color Warn = 0xFFF0C04A;
	const Color Alarm = 0xFFFF9D80;
	const Color Card = 0xFF232822;
	const Color Row = 0xFF1D221E;
	const Color RowHot = 0xFF2C332B;
	const Color RowOn = 0xFF3B443A;
	const Color Track = 0xFF3A4138;
	const Color Line = 0x26F3F1E7;
	const Color LineStrong = 0x40F3F1E7;
	const Color Panel = 0xEB151916;
	const Color Veil = 0xB80B0D0C;
}

Color fade( Color color, Real alpha ); // the same colour with its alpha multiplied

enum Face { FACE_TEXT, FACE_STRONG, FACE_TITLE };
enum Align { ALIGN_LEFT, ALIGN_CENTRE, ALIGN_RIGHT };
enum ButtonLook { BUTTON_PLAIN, BUTTON_ACCENT, BUTTON_QUIET, BUTTON_ON };

// ---- the frame

Real width();
Real height();
Real pixels(); // display pixels to one design unit
void setControlSize( Real factor );

// Bracket everything a screen draws. Input that came in since the last frame is handed out here.
void begin();
void end();

// What is drawn from withhold() to handOut() gets none of the frame's input: a question lies over it.
// handOut() also paints what waits to be drawn above the rest, so that the question covers it.
void withhold();
void handOut();

void later( std::function<void()> what ); // run on the next update, not while painting
void update();
void reset(); // forget focus, open lists, scroll places and what is waiting to run

// ---- drawing

void fill( const Rect &r, Color color, Real corner = 0 );
void outline( const Rect &r, Color color, Real thickness = 1 );
void fadeAcross( const Rect &r, Color left, Color right );
void panel( const Rect &r );
void picture( const Rect &r, const Image *image, Real alpha = 1 );
void bar( const Rect &r, Real part, Color color );
void line( Real x1, Real y1, Real x2, Real y2, Real thickness, Color color );

// Text stays on one line and is shortened with dots if it does not fit; paragraph() wraps.
void text( const Rect &r, const UnicodeString &what, Real size, Color color = Paint::Paper, Face face = FACE_TEXT, Align align = ALIGN_LEFT );
Real paragraph( const Rect &r, const UnicodeString &what, Real size, Color color = Paint::Paper, Face face = FACE_TEXT );
Real textWidth( const UnicodeString &what, Real size, Face face = FACE_TEXT );

void pushClip( const Rect &r );
void popClip();

// While asleep, controls are drawn and take the mouse but do nothing: they are behind a dialog.
void setAsleep( Bool asleep );
Bool isAsleep();

// ---- controls. An id has to be the same from frame to frame and unique on the screen.

// The area takes the mouse, so that a click on it does not reach the battlefield.
void solid( const Rect &r );

struct Press
{
	Bool left = FALSE;
	Bool right = FALSE;
	Bool shift = FALSE;
	Bool hot = FALSE; // the pointer is on it
	Bool held = FALSE;
	explicit operator bool() const { return left; }
};

Press touch( const std::string &id, const Rect &r, Bool enabled = TRUE );
Press button( const std::string &id, const Rect &r, const UnicodeString &label, ButtonLook look = BUTTON_PLAIN, Bool enabled = TRUE, Real size = 18 );
Bool toggle( const std::string &id, const Rect &r, Bool &on, Bool enabled = TRUE );
Bool slider( const std::string &id, const Rect &r, Real low, Real high, Real &value, Bool enabled = TRUE );
// shown: written on it while none of all is chosen. tints: a dab of colour before each.
Bool choice( const std::string &id, const Rect &r, const std::vector<UnicodeString> &all, Int &chosen, Bool enabled = TRUE,
	const UnicodeString *shown = nullptr, const std::vector<Color> *tints = nullptr );
Bool segments( const std::string &id, const Rect &r, const std::vector<UnicodeString> &all, Int &chosen, Real size = 17 );

enum Typed { TYPED_NOTHING, TYPED_CHANGED, TYPED_RETURN };
Typed entry( const std::string &id, const Rect &r, UnicodeString &value, const UnicodeString &hint, Int longest = 64 );
void focus( const std::string &id );
Bool typing(); // a text box has the keyboard

// A list that scrolls. Draw its content at the returned rect, then say how high it became.
Rect beginScroll( const std::string &id, const Rect &r );
void endScroll( Real contentHeight, Bool follow = FALSE ); // follow: stay at the end if it was there

// ---- input, from the window translator. TRUE: it was for us.

Bool mouse( GameWindowMessage message, Int x, Int y );
Bool key( UnsignedByte key, UnsignedInt state );

// A key pressed this frame that no text box wanted; asking takes it.
Bool pressed( UnsignedByte key );

// Any key pressed this frame, for picking one; taken like the above. mods: KEY_STATE_ bits of the left ones.
Bool struck( UnsignedByte &key, Int &mods );

Bool buttonDown(); // the left one, pressed on something of ours
Real mouseX();
Real mouseY();

} // namespace ModernUI
