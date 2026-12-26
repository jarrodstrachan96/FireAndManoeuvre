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

// GeneralsX @feature Jarrod Strachan 23/12/2026 New saves and replays screens.

// FILE: ModernSaves.cpp //////////////////////////////////////////////////////////
// Fire & Manoeuvre: saved games, in the menus and in a match, and replays.
/////////////////////////////////////////////////////////////////////////////////

#include "PreRTS.h"

#include "GameClient/ModernMenus.h"

#include "Common/GameState.h"
#include "GameClient/CampaignManager.h"
#include "GameClient/DisplayString.h"
#include "GameClient/GadgetListBox.h"
#include "GameClient/GameText.h"
#include "GameClient/KeyDefs.h"
#include "GameClient/ModernGadgets.h"
#include "GameClient/ModernScreens.h"

using namespace ModernUI;
namespace Gadgets = ModernGadgets;

namespace
{

const Real DETAIL = 420;

UnicodeString nameOf( const SaveGameInfo &save )
{
	if( !save.description.isEmpty() )
		return save.description;
	Bool exists = FALSE;
	UnicodeString name = TheGameText->fetch( save.mapLabel, &exists );
	if( !exists )
		name.translate( save.mapLabel );
	return name;
}

UnicodeString dateOf( const SaveGameInfo &save )
{
	static const WideChar *const months[] = { L"January", L"February", L"March", L"April", L"May", L"June", L"July",
		L"August", L"September", L"October", L"November", L"December" };
	UnicodeString line;
	line.format( L"%d %ls %d, %02d:%02d", save.date.day, months[ ( save.date.month + 11 ) % 12 ], save.date.year, save.date.hour, save.date.minute );
	return line;
}

void fact( Rect &r, const WideChar *what, const UnicodeString &value )
{
	if( value.isEmpty() )
		return;
	const Rect line = r.cutTop( 28 );
	text( line, UnicodeString( what ), 17, Paint::Soft );
	text( Rect{ line.x + 130, line.y, line.w - 130, line.h }, value, 17 );
}

void saves( const char *layout, Bool match )
{
	const auto find = [layout]( const char *name ) { return Gadgets::find( layout, name ); };
	GameWindow *listBox = find( "ListboxGames" );
	GameWindow *removing = find( "DeleteConfirmParent" ), *replacing = find( "OverwriteConfirmParent" );
	GameWindow *loading = find( "LoadConfirmParent" ), *naming = find( "SaveDescParent" );
	const Bool asked = Gadgets::shown( removing ) || Gadgets::shown( replacing ) || Gadgets::shown( loading ) || Gadgets::shown( naming );

	ModernMenus::Under under( asked );
	Rect r = ModernMenus::page( UnicodeString( match ? L"Save or load" : L"Load a game" ), find( "ButtonBack" ) );
	if( listBox == nullptr )
		return;
	Rect side = r.cutRight( DETAIL, 24 );
	panel( r );
	panel( side );
	r = r.inset( 18, 16 );
	side = side.inset( 24, 22 );

	const Int rows = GadgetListBoxGetNumEntries( listBox ), selected = Gadgets::selected( listBox );
	const AvailableGameInfo *picked = nullptr;
	const Rect place = beginScroll( "saves", r );
	Int count = 0;
	Real y = place.y;
	for( Int row = 0; row < rows; ++row )
	{
		const AvailableGameInfo *save = (const AvailableGameInfo *)GadgetListBoxGetItemData( listBox, row );
		if( save == nullptr && !match )
			continue;
		++count;
		const Rect line = { place.x, y, place.w, 60 };
		y += 64;
		if( row == selected )
			picked = save;
		if( line.bottom() < r.y || line.y > r.bottom() )
			continue;
		const Press p = touch( std::string( "save/" ) + std::to_string( row ), line, Gadgets::usable( listBox ) );
		const Bool on = row == selected;
		fill( line, on ? Paint::RowOn : p.hot ? Paint::RowHot : Paint::Row, 4 );
		if( on )
			fill( Rect{ line.x, line.y, 4, line.h }, Paint::Accent, 2 );
		Rect in = line.inset( 18, 8 );
		if( save == nullptr )
			text( in, UnicodeString( L"New save" ), 21, Paint::Paper, FACE_STRONG );
		else
		{
			text( in.cutTop( 24 ), nameOf( save->saveGameInfo ), 19, Paint::Paper, FACE_STRONG );
			text( in, dateOf( save->saveGameInfo ), 15, Paint::Soft );
		}
		if( p )
			Gadgets::select( listBox, row );
	}
	if( count == 0 )
		y += paragraph( Rect{ place.x, y, place.w, 60 }, UnicodeString( L"Nothing saved yet. Press Escape in a match to save it." ), 18, Paint::Soft );
	endScroll( y - place.y );

	Rect foot = side.cutBottom( 50 );
	if( picked != nullptr )
	{
		const SaveGameInfo &info = picked->saveGameInfo;
		side.cutTop( paragraph( side, nameOf( info ), 30, Paint::Paper, FACE_TITLE ) + 12 );
		fact( side, L"Saved", dateOf( info ) );
		Bool exists = FALSE;
		const UnicodeString map = TheGameText->fetch( info.mapLabel, &exists );
		if( exists )
			fact( side, L"Map", map );
		if( !info.campaignSide.isEmpty() )
		{
			UnicodeString mission;
			mission.format( L"%d", info.missionNumber + 1 );
			fact( side, L"Mission", mission );
		}
		UnicodeString rate;
		rate.format( L"%d steps a second", info.simulationRate > 0 ? info.simulationRate : 30 );
		fact( side, L"Game clock", rate );
		Gadgets::button( foot.cutLeft( 150, 10 ), find( "ButtonLoad" ), UnicodeString( L"Load" ), BUTTON_ACCENT );
		if( match )
			Gadgets::button( foot.cutLeft( 110, 10 ), find( "ButtonSave" ), UnicodeString( L"Save over" ) );
		Gadgets::button( foot, find( "ButtonDelete" ), UnicodeString( L"Delete" ) );
	}
	else if( match )
	{
		text( side.cutTop( 40, 8 ), UnicodeString( L"New save" ), 30, Paint::Paper, FACE_TITLE );
		paragraph( side, UnicodeString( L"Keeps this moment, to come back to at any time. You can give it a name." ), 17, Paint::Soft );
		Gadgets::button( foot, find( "ButtonSave" ), UnicodeString( L"Save this match" ), BUTTON_ACCENT );
	}
	else
		paragraph( side, UnicodeString( count ? L"Pick a save on the left." : L"" ), 18, Paint::Soft );
	under.over();

	UnicodeString about = picked != nullptr ? nameOf( picked->saveGameInfo ) : UnicodeString::TheEmptyString;
	if( Gadgets::shown( removing ) )
	{
		about.concat( L" will be gone for good." );
		ModernMenus::ask( L"Delete this save?", about, find( "ButtonDeleteConfirm" ), L"Delete", find( "ButtonDeleteCancel" ) );
	}
	else if( Gadgets::shown( replacing ) )
	{
		about.concat( L" will be replaced by the match as it is now." );
		ModernMenus::ask( L"Save over this one?", about, find( "ButtonOverwriteConfirm" ), L"Save over", find( "ButtonOverwriteCancel" ) );
	}
	else if( Gadgets::shown( loading ) )
		ModernMenus::ask( L"Leave this match?", UnicodeString( L"What you have not saved of it is lost." ), find( "ButtonLoadConfirm" ), L"Load", find( "ButtonLoadCancel" ) );
	else if( Gadgets::shown( naming ) )
	{
		Rect box = ModernMenus::beginDialog( 560, 240 );
		text( box.cutTop( 38, 14 ), UnicodeString( L"Name this save" ), 34, Paint::Paper, FACE_TITLE );
		Rect dialogFoot = box.cutBottom( 48 );
		Gadgets::entry( box.cutTop( 46 ), find( "EntryDesc" ), UnicodeString( L"A name" ) );
		Gadgets::button( dialogFoot.cutRight( 170, 12 ), find( "ButtonSaveDescConfirm" ), UnicodeString( L"Save" ), BUTTON_ACCENT );
		Gadgets::button( dialogFoot.cutRight( 130 ), find( "ButtonSaveDescCancel" ), UnicodeString( L"Cancel" ) );
		if( !typing() && pressed( KEY_ESC ) )
			Gadgets::pressLater( find( "ButtonSaveDescCancel" ) );
	}
}

void drawMenuSaves() { saves( "SaveLoad.wnd", FALSE ); }
void drawMatchSaves() { saves( "PopupSaveLoad.wnd", TRUE ); }

void drawReplays()
{
	const char *const layout = "ReplayMenu.wnd";
	Rect r = ModernMenus::page( UnicodeString( L"Replays" ), Gadgets::find( layout, "ButtonBack" ) );
	GameWindow *listBox = Gadgets::find( layout, "ListboxReplayFiles" );
	if( listBox == nullptr )
		return;
	Rect side = r.cutRight( 320, 24 );
	panel( r );
	panel( side );
	r = r.inset( 18, 16 );
	side = side.inset( 24, 22 );
	if( GadgetListBoxGetNumEntries( listBox ) == 0 )
		paragraph( r, UnicodeString( L"No replays yet. Every match you play is kept here as the last replay, and you can keep more from the result screen." ), 18, Paint::Soft );
	else
		Gadgets::list( r, listBox, 44 );
	const Bool picked = Gadgets::selected( listBox ) >= 0;
	ModernMenus::heading( side.cutTop( 32, 8 ), picked ? L"This replay" : L"Pick a replay" );
	side.cutTop( paragraph( side, UnicodeString( L"Watch the match again from any side, at any speed." ), 17, Paint::Soft ) + 16 );
	if( picked )
	{
		Gadgets::button( side.cutTop( 54, 10 ), Gadgets::find( layout, "ButtonLoadReplay" ), UnicodeString( L"Watch" ), BUTTON_ACCENT );
		Gadgets::button( side.cutTop( 44, 10 ), Gadgets::find( layout, "ButtonCopyReplay" ), UnicodeString( L"Copy to the desktop" ) );
		Gadgets::button( side.cutTop( 44, 10 ), Gadgets::find( layout, "ButtonDeleteReplay" ), UnicodeString( L"Delete" ) );
	}
}

} // namespace

void ModernMenus::registerSaves()
{
	ModernScreens::add( "Menus/SaveLoad.wnd", drawMenuSaves );
	ModernScreens::add( "Menus/PopupSaveLoad.wnd", drawMatchSaves );
	ModernScreens::add( "Menus/ReplayMenu.wnd", drawReplays );
}
