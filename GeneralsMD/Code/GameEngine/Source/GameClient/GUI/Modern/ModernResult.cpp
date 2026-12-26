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

// GeneralsX @feature Jarrod Strachan 23/12/2026 New result screen.

// FILE: ModernResult.cpp /////////////////////////////////////////////////////////
// Fire & Manoeuvre: how a match went. The original screen has worked it out and stays in
// charge, hidden; saving the replay is its own pop-up.
/////////////////////////////////////////////////////////////////////////////////

#include "PreRTS.h"

#include "GameClient/ModernMenus.h"

#include "GameClient/GadgetListBox.h"
#include "GameClient/GameWindow.h"
#include "GameClient/KeyDefs.h"
#include "GameClient/ModernGadgets.h"
#include "GameClient/ModernScreens.h"
#include "GameClient/WindowLayout.h"
#include "GameNetwork/NetworkDefs.h"

#include <algorithm>

using namespace ModernUI;
namespace Gadgets = ModernGadgets;

namespace
{

const char *const LAYOUT = "ScoreScreen.wnd";

GameWindow *original( const char *name ) { return Gadgets::find( LAYOUT, name ); }

// Between missions the original first runs its film in a window of its own on top.
Bool filmRuns()
{
	for( GameWindow *window : ModernScreens::popUps() )
		if( window->winGetLayout() != nullptr && window->winGetLayout()->getFilename().compareNoCase( "Menus/BlankWindow.wnd" ) == 0 )
			return TRUE;
	return FALSE;
}

void table( Rect r )
{
	static const struct { const char *name; const WideChar *says; const WideChar *of; } columns[] = {
		{ "StaticTextUnitsBuilt", L"Built", L"Units" }, { "StaticTextUnitsLost", L"Lost", nullptr }, { "StaticTextUnitsDestroyed", L"Destroyed", nullptr },
		{ "StaticTextBuildingsBuilt", L"Built", L"Buildings" }, { "StaticTextBuildingsLost", L"Lost", nullptr }, { "StaticTextBuildingsDestroyed", L"Destroyed", nullptr },
		{ "StaticTextResources", L"Collected", L"Money" } };
	const Int count = (Int)std::size( columns );
	const Real who = r.w * 0.24f, wide = ( r.w - who - 24 ) / count;
	const auto place = [&]( const Rect &line, Int i ) { return Rect{ line.x + who + i * wide, line.y, wide, line.h }; };
	const Rect groups = r.cutTop( 26 ), heads = r.cutTop( 30, 6 );
	for( Int i = 0; i < count; ++i )
	{
		if( columns[ i ].of != nullptr )
			text( place( groups, i ), UnicodeString( columns[ i ].of ), 17, Paint::Paper, FACE_STRONG, ALIGN_RIGHT );
		text( place( heads, i ), UnicodeString( columns[ i ].says ), 16, Paint::Soft, FACE_TEXT, ALIGN_RIGHT );
	}
	for( Int i = 0; i < MAX_SLOTS; ++i )
	{
		GameWindow *player = Gadgets::find( LAYOUT, "StaticTextPlayer", i );
		if( !Gadgets::shown( player ) )
			continue;
		const Rect line = r.cutTop( 46, 6 );
		fill( line, Paint::Row, 3 );
		fill( Rect{ line.x, line.y, 6, line.h }, player->winGetEnabledTextColor() );
		GameWindow *side = Gadgets::find( LAYOUT, "GameWindowWinner", i );
		if( Gadgets::shown( side ) && side->winGetEnabledImage( 0 ) != nullptr )
			picture( Rect{ line.x + 14, line.y + 7, 32, 32 }, side->winGetEnabledImage( 0 ) );
		text( Rect{ line.x + 56, line.y, who - 60, line.h }, Gadgets::label( player ), 20, Paint::Paper, FACE_STRONG );
		if( Gadgets::shown( Gadgets::find( LAYOUT, "StaticTextObserver", i ) ) )
		{
			text( place( line, 0 ), UnicodeString( L"Watched" ), 17, Paint::Soft, FACE_TEXT, ALIGN_RIGHT );
			continue;
		}
		for( Int at = 0; at < count; ++at )
			text( place( line, at ), Gadgets::label( Gadgets::find( LAYOUT, columns[ at ].name, i ) ), 20, Paint::Paper, FACE_TEXT, ALIGN_RIGHT );
	}
}

void draw()
{
	if( filmRuns() )
	{
		fill( Rect{ 0, 0, width(), height() }, 0xFF000000 );
		return;
	}
	const MatchResult &result = ScoreScreenResult();
	GameWindow *challenge = original( "ChallengeWinLossText" );
	Rect r = ModernMenus::page( UnicodeString( result.ending == MATCH_WON ? L"Victory" : result.ending == MATCH_LOST ? L"Defeat" : L"Match over" ), nullptr );
	Rect foot = r.cutBottom( 58, 20 );
	GameWindow *leave = original( "ButtonOk" ), *next = original( "ButtonContinue" );
	if( Gadgets::shown( next ) )
		Gadgets::button( foot.cutRight( 260, 12 ), next, Gadgets::label( next ), BUTTON_ACCENT );
	if( Gadgets::shown( leave ) )
		Gadgets::button( foot.cutRight( 200, 12 ), leave, UnicodeString( L"Leave" ), Gadgets::shown( next ) ? BUTTON_PLAIN : BUTTON_ACCENT );
	if( Gadgets::shown( original( "ButtonSaveReplay" ) ) )
		Gadgets::button( foot.cutRight( 200, 12 ), original( "ButtonSaveReplay" ), UnicodeString( L"Save the replay" ) );
	if( Gadgets::shown( original( "ButtonBuddy" ) ) )
		Gadgets::button( foot.cutRight( 160, 12 ), original( "ButtonBuddy" ), UnicodeString( L"Friends" ) );
	if( Gadgets::shown( original( "StaticTextGameSaveComplete" ) ) )
		text( foot, UnicodeString( L"Your progress is saved." ), 18, Paint::Good );
	if( pressed( KEY_ESC ) && Gadgets::usable( leave ) && Gadgets::shown( leave ) )
		later( []() { Gadgets::press( original( "ButtonOk" ) ); } );

	if( Gadgets::shown( challenge ) )
	{
		panel( r );
		r = r.inset( 36, 32 );
		GameWindow *portrait = original( "BigPortrait" );
		if( Gadgets::shown( portrait ) && portrait->winGetEnabledImage( 0 ) != nullptr )
			picture( r.cutLeft( std::min( r.h, r.w * 0.45f ), 36 ), portrait->winGetEnabledImage( 0 ) );
		r.cutTop( paragraph( r, Gadgets::label( challenge ), 34, Paint::Paper, FACE_TITLE ) + 16 );
		paragraph( r, Gadgets::label( original( "GeneralRemarks" ) ), 21, Paint::Soft );
		return;
	}

	GameWindow *chat = original( "ListboxChatWindowScoreScreen" ), *advice = original( "ListboxWarschoolAdvice" );
	const Bool talks = Gadgets::shown( chat ), advises = Gadgets::shown( advice ) && GadgetListBoxGetNumEntries( advice ) > 0;
	Rect below = talks || advises ? r.cutBottom( 190, 20 ) : Rect{};
	panel( r );
	r = r.inset( 28, 22 );
	UnicodeString played;
	played.format( L"%d:%02d played", result.seconds / 60, result.seconds % 60 );
	text( r.cutTop( 24, 6 ), played, 18, Paint::Soft );
	table( r );
	if( advises )
	{
		Rect box = talks ? below.cutRight( below.w * 0.45f, 20 ) : below;
		panel( box );
		box = box.inset( 22, 16 );
		ModernMenus::heading( box.cutTop( 28, 6 ), L"For next time" );
		Gadgets::lines( box, advice, 17 );
	}
	if( talks )
	{
		panel( below );
		below = below.inset( 22, 16 );
		if( Gadgets::shown( original( "TextEntryChat" ) ) )
			Gadgets::entry( below.cutBottom( 42, 10 ), original( "TextEntryChat" ), UnicodeString( L"Say something" ) );
		Gadgets::lines( below, chat );
	}
}

} // namespace

void ModernMenus::registerResult()
{
	ModernScreens::add( "Menus/ScoreScreen.wnd", draw );
}
