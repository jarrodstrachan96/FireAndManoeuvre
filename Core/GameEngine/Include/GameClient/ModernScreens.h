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

// FILE: ModernScreens.h ////////////////////////////////////////////////////////
// Fire & Manoeuvre: which of the new screens stands in for which original one.
//
// The original screen stays loaded and running underneath: its Init, Update and Shutdown do what
// they always did. While a new one covers it the original is not painted and gets no input. An
// original without a new version, or any message box on top, works as before.
/////////////////////////////////////////////////////////////////////////////////

#pragma once

#include "Lib/BaseType.h"

#include <vector>

#include "GameClient/GameWindow.h"

namespace ModernScreens
{

typedef void (*DrawScreen)();

// layout: the original's file as the shell names it, "Menus/MainMenu.wnd".
void add( const char *layout, DrawScreen draw );
// Original windows that have no screen of their own, for others show what they did. name: what
// has to be in the name of the window, "ControlBar.wnd:".
void leaveOut( const char *name );
// What shows while something is being loaded. wanted: something is.
void setLoading( DrawScreen draw, Bool ( *wanted )() );
// What stands over the battlefield for a few seconds when a match ends. age: milliseconds it has been there.
enum Ending { ENDING_WON, ENDING_LOST, ENDING_OUT, ENDING_WATCHED }; // OUT: beaten, while others go on
void setBanner( void ( *draw )( Ending how, UnsignedInt age ) );
// The original's message boxes. box: the one that is open, with its texts and buttons.
void setQuestion( void ( *draw )( GameWindow *box ) );
// The controls over the battlefield. wanted: the original ones would be there now.
// mouse is asked first, in display pixels, for what the original still does itself.
// key: a key went down on the battlefield; TRUE: it was for the controls. keyed: this button of the
// original has a key of the new controls, so the letter in its name does nothing.
void setMatch( DrawScreen draw, Bool ( *wanted )(), Bool ( *mouse )( GameWindowMessage, Int, Int ), Bool ( *key )( UnsignedByte ), Bool ( *keyed )( GameWindow * ) );

// The bar along the top of the battlefield: how far from the edge of the screen, and how high.
const Real MATCH_EDGE = 10, MATCH_TOP = 32;

// ---- what the player can set about the new screens (Options.ini)

enum Option { OPTION_LAYOUT, OPTION_SIZE, OPTION_MAP, OPTION_DARKNESS, OPTION_HEALTH_BARS, OPTION_WARNINGS, OPTION_AUTOSAVE, OPTION_COUNT };
Int option( Option which );
void setOption( Option which, Int value ); // counts at once, and is lost unless saved
void saveOptions();
void forgetOptions(); // back to what was saved
Bool enabled(); // the new layout is chosen

// ---- for the window manager

// A new screen stands in for what the shell shows now.
Bool covers();
// In a match, with the new controls over it.
Bool playing();
// In a match a new screen lies over the controls (the pause menu, say), and has the keyboard.
Bool overMatch();
void draw();
Bool matchMouse( GameWindowMessage message, Int x, Int y ); // TRUE: it was for the controls
Bool matchKey( UnsignedByte key );
Bool isKeyed( GameWindow *button );
// Where the battlefield starts below the new controls, and how far from the sides of the screen
// text on it stays, in display pixels; 0 without them.
Int topOfMatch();
Int edgeOfMatch();
// Below what is said about the money, under the bar along the top.
Int messagesOfMatch();
// The frame rate and the time of day stand beside that bar, which ends here (in units of the design).
void setBarEnd( Real x );
ICoord2D countersOfMatch( Int tall );

// The game turned something down for want of money. Asking whether it did takes it.
void refuseMoney();
Bool refusedMoney();

// The message box that is open, if a new one is drawn in its place; it has all the input. drawQuestion
// comes last in a frame, above the original windows that are left.
GameWindow *question();
void drawQuestion();

// The original's window about how the match ended, and what it says; null once it is gone.
void showEnding( GameWindow *original, Ending how );
Bool hasEnding(); // and a new one stands in for it
void drawEnding(); // only where draw() is not called: the controls are not there in a film

// This original is neither painted nor given input, for a new one does its work.
Bool isLeftOut( GameWindow *root );

// Pop-ups that lie on top of it without being message boxes, the lowest first. They keep their
// original look and input.
std::vector<GameWindow *> popUps();

// For the screen being drawn: it was not there in the last frame.
Bool fresh();

} // namespace ModernScreens
