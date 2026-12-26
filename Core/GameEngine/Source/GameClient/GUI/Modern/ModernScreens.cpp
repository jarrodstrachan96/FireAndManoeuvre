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

// GeneralsX @feature Jarrod Strachan 23/12/2026 Decides when a new screen stands in for an original one.

// FILE: ModernScreens.cpp //////////////////////////////////////////////////////
// See ModernScreens.h.
/////////////////////////////////////////////////////////////////////////////////

#include "PreRTS.h"

#include "GameClient/ModernScreens.h"

#include "Common/OptionPreferences.h"
#include "GameClient/GameWindow.h"
#include "GameClient/GameWindowManager.h"
#include "GameClient/InGameUI.h"
#include "GameClient/ModernUI.h"
#include "GameClient/Mouse.h"
#include "GameClient/Shell.h"
#include "GameClient/WindowLayout.h"

#include <algorithm>
#include <cstdlib>
#include <utility>
#include <vector>

namespace ModernScreens
{
namespace
{

struct Setting
{
	const char *key;
	Int standard, low, high;
};

const Setting SETTINGS[ OPTION_COUNT ] = {
	{ "ModernLayout", 1, 0, 1 },
	{ "ModernSize", 100, 80, 110 },
	{ "ModernMapSize", 50, 0, 100 },
	{ "ModernPanelDarkness", 92, 50, 100 },
	{ "ModernHealthBars", 0, 0, 1 },
	{ "ModernAttackMarks", 1, 0, 1 },
	{ "ModernAutosaveMinutes", 5, 0, 20 },
};

Int s_options[ OPTION_COUNT ];
Bool s_read = FALSE;

std::vector<std::pair<AsciiString, DrawScreen>> s_screens;
std::vector<AsciiString> s_leftOut;
DrawScreen s_loading = nullptr;
Bool ( *s_loads )() = nullptr;
void ( *s_question )( GameWindow * ) = nullptr;
Bool s_begun = FALSE; // draw() has left the frame open for the question
void ( *s_banner )( Ending, UnsignedInt ) = nullptr;
GameWindow *s_endingWindow = nullptr;
Ending s_ending = ENDING_WATCHED;
UnsignedInt s_endingSince = 0;
DrawScreen s_match = nullptr;
Bool ( *s_wanted )() = nullptr;
Bool ( *s_mouse )( GameWindowMessage, Int, Int ) = nullptr;
Bool ( *s_key )( UnsignedByte ) = nullptr;
Bool ( *s_keyed )( GameWindow * ) = nullptr;
Bool s_leftOutside = FALSE, s_rightOutside = FALSE; // pressed on the battlefield and still held
Bool s_onControls = FALSE; // where the pointer was last seen
DrawScreen s_last = nullptr;
Bool s_fresh = TRUE;

void readOptions()
{
	OptionPreferences pref;
	for( Int i = 0; i < OPTION_COUNT; ++i )
	{
		const Setting &setting = SETTINGS[ i ];
		const OptionPreferences::const_iterator at = pref.find( setting.key );
		s_options[ i ] = at == pref.end() ? setting.standard : std::clamp( atoi( at->second.str() ), setting.low, setting.high );
	}
	s_read = TRUE;
	ModernUI::setControlSize( s_options[ OPTION_SIZE ] / 100.0f );
}

DrawScreen screenOf( WindowLayout *layout )
{
	if( layout == nullptr )
		return nullptr;
	const AsciiString name = layout->getFilename();
	for( const std::pair<AsciiString, DrawScreen> &screen : s_screens )
		if( name.compareNoCase( screen.first ) == 0 )
			return screen.second;
	return nullptr;
}

// By the name of its file: "MessageBox.wnd:" or "QuitMessageBox.wnd:".
Bool isQuestion( GameWindow *root )
{
	return s_question != nullptr && enabled() && strstr( root->winGetInstanceData()->m_decoratedNameString.str(), "MessageBox.wnd:" ) != nullptr;
}

Bool loading() { return s_loading != nullptr && enabled() && s_loads(); }

Bool shellShows() { return TheShell != nullptr && TheShell->isShellActive(); }

// The original screen the shell shows. The options are a layout of their own, on top of the stack's.
WindowLayout *original()
{
	if( !shellShows() || loading() )
		return nullptr;
	WindowLayout *options = TheShell->getOptionsLayout( FALSE );
	WindowLayout *shown = options != nullptr && !options->isHidden() && options->getFirstWindow() != nullptr ? options : TheShell->top();
	return shown != nullptr && !shown->isHidden() ? shown : nullptr;
}

DrawScreen current()
{
	if( loading() )
		return s_loading;
	return s_screens.empty() || !enabled() ? nullptr : screenOf( original() );
}

// The pause menu goes with an animation of its own, during which it is no longer there for us.
Bool isPause( WindowLayout *layout )
{
	const AsciiString name = layout->getFilename();
	return name.compareNoCase( "Menus/QuitMenu.wnd" ) == 0 || name.compareNoCase( "Menus/QuitNoSave.wnd" ) == 0;
}

// Over a match every original has its place in the window list, the front one first.
DrawScreen screenOverMatch()
{
	for( GameWindow *window = TheWindowManager->winGetWindowList(); window != nullptr; window = window->winGetNext() )
	{
		const DrawScreen screen = screenOf( window->winGetLayout() );
		if( screen != nullptr && ( isPause( window->winGetLayout() ) ? TheInGameUI->isQuitMenuVisible() : !window->winIsHidden() ) )
			return screen;
	}
	return nullptr;
}

} // namespace

void add( const char *layout, DrawScreen draw )
{
	for( std::pair<AsciiString, DrawScreen> &screen : s_screens )
		if( screen.first.compareNoCase( layout ) == 0 )
		{
			screen.second = draw;
			return;
		}
	s_screens.emplace_back( AsciiString( layout ), draw );
}

void leaveOut( const char *name ) { s_leftOut.emplace_back( name ); }

void setLoading( DrawScreen draw, Bool ( *wanted )() )
{
	s_loading = draw;
	s_loads = wanted;
}

void setQuestion( void ( *draw )( GameWindow *box ) ) { s_question = draw; }

void setBanner( void ( *draw )( Ending how, UnsignedInt age ) ) { s_banner = draw; }

void showEnding( GameWindow *original, Ending how )
{
	s_endingWindow = original;
	s_ending = how;
	s_endingSince = timeGetTime();
}

Bool hasEnding() { return s_endingWindow != nullptr && s_banner != nullptr && enabled(); }

void drawEnding()
{
	ModernUI::begin();
	s_banner( s_ending, timeGetTime() - s_endingSince );
	ModernUI::end();
}

GameWindow *question()
{
	GameWindow *top = TheWindowManager->winGetModal();
	return top != nullptr && !top->winIsHidden() && isQuestion( top ) ? top : nullptr;
}

void drawQuestion()
{
	GameWindow *box = question();
	if( s_begun )
		ModernUI::handOut();
	else if( box != nullptr )
		ModernUI::begin();
	if( box != nullptr )
		s_question( box );
	if( s_begun || box != nullptr )
		ModernUI::end();
	s_begun = FALSE;
}

void setMatch( DrawScreen draw, Bool ( *wanted )(), Bool ( *mouse )( GameWindowMessage, Int, Int ), Bool ( *key )( UnsignedByte ), Bool ( *keyed )( GameWindow * ) )
{
	s_match = draw;
	s_mouse = mouse;
	s_key = key;
	s_keyed = keyed;
	s_wanted = wanted;
}

Int option( Option which )
{
	if( !s_read )
		readOptions();
	return s_options[ which ];
}

void setOption( Option which, Int value )
{
	option( which );
	s_options[ which ] = std::clamp( value, SETTINGS[ which ].low, SETTINGS[ which ].high );
	if( which == OPTION_SIZE )
		ModernUI::setControlSize( s_options[ which ] / 100.0f );
}

void saveOptions()
{
	OptionPreferences pref;
	for( Int i = 0; i < OPTION_COUNT; ++i )
	{
		AsciiString value;
		value.format( "%d", option( (Option)i ) );
		pref[ SETTINGS[ i ].key ] = value;
	}
	pref.write();
}

void forgetOptions() { readOptions(); }

Bool enabled() { return option( OPTION_LAYOUT ) != 0; }

Bool covers()
{
	const DrawScreen screen = current();
	if( screen == nullptr && !playing() )
		s_last = nullptr;
	return screen != nullptr;
}

Bool playing()
{
	return s_match != nullptr && !loading() && !shellShows() && enabled() && s_wanted();
}

Bool matchKey( UnsignedByte key ) { return playing() && s_key( key ); }

Bool isKeyed( GameWindow *button ) { return playing() && s_keyed( button ); }

Bool matchMouse( GameWindowMessage message, Int x, Int y )
{
	// What began on the battlefield ends there, too: a box dragged round units may be let go over a panel.
	const MouseIO *now = TheMouse->getMouseStatus();
	s_leftOutside = s_leftOutside && ( now->leftState == MBS_Down || message == GWM_LEFT_UP );
	s_rightOutside = s_rightOutside && ( now->rightState == MBS_Down || message == GWM_RIGHT_UP );
	const Bool outside = s_leftOutside || s_rightOutside;
	const Bool original = !outside && screenOverMatch() == nullptr && s_mouse( message, x, y );
	const Bool ours = original || ModernUI::mouse( message, x, y );
	s_onControls = ours && !outside && !original; // (the small map shows by the cursor what a click on it does)
	if( s_onControls )
		TheMouse->setCursor( Mouse::ARROW );
	if( message == GWM_LEFT_DOWN || message == GWM_LEFT_UP )
		s_leftOutside = message == GWM_LEFT_DOWN && !ours;
	if( message == GWM_RIGHT_DOWN || message == GWM_RIGHT_UP )
		s_rightOutside = message == GWM_RIGHT_DOWN && !ours;
	return ours && !outside;
}

Int topOfMatch() { return playing() ? REAL_TO_INT( ( MATCH_EDGE + MATCH_TOP + 6 ) * ModernUI::pixels() ) : 0; }

Int edgeOfMatch() { return playing() ? REAL_TO_INT( MATCH_EDGE * ModernUI::pixels() ) : 0; }

// GeneralsX @tweak Jarrod Strachan 24/12/2026 The counters no longer lie over what hangs below the bar.
Int messagesOfMatch() { return playing() ? topOfMatch() + REAL_TO_INT( 26 * ModernUI::pixels() ) : 0; }

static Real s_barEnd = 0;
void setBarEnd( Real x ) { s_barEnd = ceilf( x / 20 ) * 20; } // (in steps, or they would move with every dollar)

ICoord2D countersOfMatch( Int tall )
{
	ICoord2D at = { 0, 0 };
	if( playing() )
	{
		at.x = REAL_TO_INT( ( s_barEnd + 8 ) * ModernUI::pixels() );
		at.y = REAL_TO_INT( ( MATCH_EDGE + MATCH_TOP * 0.5f ) * ModernUI::pixels() ) - tall / 2;
	}
	return at;
}

static Bool s_refusedMoney = FALSE;
void refuseMoney() { s_refusedMoney = TRUE; }
Bool refusedMoney()
{
	const Bool did = s_refusedMoney;
	s_refusedMoney = FALSE;
	return did;
}

Bool overMatch() { return playing() && screenOverMatch() != nullptr; }

Bool isLeftOut( GameWindow *root )
{
	if( root == nullptr )
		return FALSE;
	if( isQuestion( root ) || ( root == s_endingWindow && hasEnding() ) )
		return TRUE;
	if( current() == nullptr && !playing() )
		return FALSE;
	if( screenOf( root->winGetLayout() ) != nullptr )
		return TRUE;
	// The control bar's windows belong to no layout, but their names say where they are from.
	const char *name = root->winGetInstanceData()->m_decoratedNameString.str();
	return std::any_of( s_leftOut.begin(), s_leftOut.end(), [&]( const AsciiString &one ) { return strstr( name, one.str() ) != nullptr; } );
}

std::vector<GameWindow *> popUps()
{
	std::vector<GameWindow *> all;
	WindowLayout *shown = original();
	if( shown == nullptr )
		return all;
	for( GameWindow *window = TheWindowManager->winGetWindowList(); window != nullptr && window->winGetLayout() != shown; window = window->winGetNext() )
		if( !window->winIsHidden() && !isLeftOut( window ) )
			all.insert( all.begin(), window );
	return all;
}

Bool fresh() { return s_fresh; }

void draw()
{
	const Bool match = playing();
	const DrawScreen screen = match ? screenOverMatch() : current();
	ModernUI::begin();
	s_begun = question() != nullptr;
	if( s_begun )
		ModernUI::withhold();
	if( match )
	{
		// It is seen behind the screen, and takes no part.
		ModernUI::setAsleep( screen != nullptr );
		s_match();
		ModernUI::setAsleep( FALSE );
		if( hasEnding() )
			s_banner( s_ending, timeGetTime() - s_endingSince );
	}
	s_fresh = screen != s_last;
	s_last = screen;
	if( screen != nullptr )
		screen();
	// GeneralsX @bugfix Jarrod Strachan 24/12/2026 The cursor of what a click on the battlefield would do stayed
	// over buttons and menus. In every frame, for a menu may also open under a pointer that rests.
	if( TheMouse != nullptr && ( screen != nullptr || s_begun || ( match && s_onControls ) ) )
		TheMouse->setCursor( Mouse::ARROW );
	if( !s_begun )
		ModernUI::end();
}

} // namespace ModernScreens
