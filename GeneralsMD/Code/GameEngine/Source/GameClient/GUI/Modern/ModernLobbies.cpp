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

// GeneralsX @feature Jarrod Strachan 23/12/2026 New network and online screens.

// FILE: ModernLobbies.cpp ////////////////////////////////////////////////////////
// Fire & Manoeuvre: finding other players (local network, by address, online), and picking a
// general or a mission of one's own.
/////////////////////////////////////////////////////////////////////////////////

#include "PreRTS.h"

#include "GameClient/ModernMenus.h"

#include "GameClient/ChallengeGenerals.h"
#include "GameClient/GadgetCheckBox.h"
#include "GameClient/GadgetListBox.h"
#include "GameClient/GadgetRadioButton.h"
#include "GameClient/GameText.h"
#include "GameClient/Image.h"
#include "GameClient/MapUtil.h"
#include "GameClient/ModernGadgets.h"
#include "GameClient/ModernScreens.h"
#include "GameNetwork/LANAPICallbacks.h"

#include <algorithm>

using namespace ModernUI;
namespace Gadgets = ModernGadgets;

namespace
{

// A titled box; what is left inside comes back.
Rect box( Rect r, const WideChar *title )
{
	panel( r );
	r = r.inset( 18, 16 );
	ModernMenus::heading( r.cutTop( 32, 10 ), title );
	return r;
}

void chat( Rect r, GameWindow *said, GameWindow *entry )
{
	Gadgets::entry( r.cutBottom( 42, 10 ), entry, UnicodeString( L"Say something, then Return" ) );
	Gadgets::lines( r, said );
}

void empty( const Rect &r, GameWindow *listBox, const WideChar *says )
{
	if( listBox != nullptr && GadgetListBoxGetNumEntries( listBox ) == 0 )
		paragraph( r.inset( 4, 6 ), UnicodeString( says ), 17, Paint::Soft );
}

// ---- the local network

void aboutGame( Rect r, LANGameInfo *game )
{
	panel( r );
	r = r.inset( 18, 14 );
	const MapMetaData *map = TheMapCache ? TheMapCache->findMap( game->getMap() ) : nullptr;
	UnicodeString line;
	line.format( L"%ls, %d players", map ? map->m_displayName.str() : L"A map you do not have", game->getNumPlayers() );
	text( r.cutTop( 26, 4 ), line, 18, Paint::Paper, FACE_STRONG );
	UnicodeString names;
	for( Int i = 0; i < MAX_SLOTS; ++i )
	{
		const GameSlot *slot = game->getConstSlot( i );
		if( slot == nullptr || !slot->isOccupied() )
			continue;
		if( !names.isEmpty() )
			names.concat( L", " );
		names.concat( slot->getName() );
	}
	paragraph( r, names, 16, Paint::Soft );
}

void drawLanLobby()
{
	const char *const layout = "LanLobbyMenu.wnd";
	const auto find = [layout]( const char *name ) { return Gadgets::find( layout, name ); };
	Rect r = ModernMenus::page( UnicodeString( L"Local network" ), find( "ButtonBack" ) );
	const Real gap = 24;
	Rect right = r.cutRight( std::clamp( r.w * 0.3f, 320.0f, 440.0f ), gap );
	Rect foot = r.cutBottom( 54, 18 );
	GameWindow *games = find( "ListboxGames" );
	Gadgets::button( foot.cutLeft( 200, 12 ), find( "ButtonHost" ), UnicodeString( L"Host a game" ), BUTTON_ACCENT );
	if( Gadgets::selected( games ) >= 0 )
		Gadgets::button( foot.cutLeft( 180, 12 ), find( "ButtonJoin" ), UnicodeString( L"Join this game" ) );
	else
		button( "join/no", foot.cutLeft( 180, 12 ), UnicodeString( L"Join this game" ), BUTTON_PLAIN, FALSE );
	Gadgets::button( foot.cutRight( 220 ), find( "ButtonDirectConnect" ), UnicodeString( L"Join by address" ) );

	Rect said = r.cutBottom( r.h * 0.42f, gap );
	if( LANGameInfo *game = TheLAN ? TheLAN->LookupGameByListOffset( Gadgets::selected( games ) ) : nullptr )
		aboutGame( r.cutBottom( 88, 12 ), game );
	const Rect open = box( r, L"Games nearby" );
	Gadgets::list( open, games, 42 );
	empty( open, games, L"No one is hosting right now. Games on computers on the same network show up here by themselves." );
	chat( box( said, L"Chat" ), find( "ListboxChatWindowLanLobby" ), find( "TextEntryChat" ) );

	const Rect you = box( right.cutTop( 124, gap ), L"Your name" );
	Gadgets::entry( Rect{ you.x, you.y, you.w, 44 }, find( "TextEntryPlayerName" ), UnicodeString( L"Your name" ) );
	const Rect who = box( right, L"Players here" );
	Gadgets::list( who, find( "ListboxPlayers" ), 38 );
}

void drawDirectConnect()
{
	const char *const layout = "NetworkDirectConnect.wnd";
	const auto find = [layout]( const char *name ) { return Gadgets::find( layout, name ); };
	const Rect all = ModernMenus::page( UnicodeString( L"Join by address" ), find( "ButtonBack" ) );
	Rect r = { all.x + ( all.w - 620 ) * 0.5f, all.y + 40, 620, 440 };
	panel( r );
	r = r.inset( 32, 28 );
	text( r.cutTop( 24, 4 ), UnicodeString( L"Your name" ), 16, Paint::Soft );
	Gadgets::entry( r.cutTop( 46, 20 ), find( "EditPlayerName" ), UnicodeString( L"Your name" ) );
	text( r.cutTop( 24, 4 ), UnicodeString( L"Address of the other computer" ), 16, Paint::Soft );
	Rect line = r.cutTop( 46, 10 );
	Gadgets::comboEntry( line, find( "ComboboxRemoteIP" ), UnicodeString( L"192.168.1.20" ) );
	line = r.cutTop( 42, 26 );
	text( line.cutLeft( 130 ), UnicodeString( L"Used before" ), 16, Paint::Soft );
	Gadgets::combo( line, find( "ComboboxRemoteIP" ) );
	line = r.cutTop( 54, 24 );
	Gadgets::button( line.column( 0, 2, 12 ), find( "ButtonJoin" ), UnicodeString( L"Join" ), BUTTON_ACCENT );
	Gadgets::button( line.column( 1, 2, 12 ), find( "ButtonHost" ), UnicodeString( L"Host instead" ) );
	text( r.cutTop( 24, 2 ), UnicodeString( L"Your own address, for the other player to type in" ), 16, Paint::Soft );
	text( r.cutTop( 36 ), Gadgets::label( find( "StaticLocalIP" ) ), 26, Paint::Paper, FACE_STRONG );
}

// ---- online

void drawOnline()
{
	const char *const layout = "WOLWelcomeMenu.wnd";
	const auto find = [layout]( const char *name ) { return Gadgets::find( layout, name ); };
	Rect r = ModernMenus::page( UnicodeString( L"Online" ), find( "ButtonBack" ) );
	const Real gap = 24;
	Rect left = r.cutLeft( std::clamp( r.w * 0.34f, 340.0f, 520.0f ), gap );
	static const struct { const char *button; const WideChar *title; ButtonLook look; } all[] = {
		{ "ButtonQuickMatch", L"Find a match", BUTTON_ACCENT }, { "ButtonCustomMatch", L"Browse games", BUTTON_PLAIN },
		{ "ButtonBuddies", L"Friends", BUTTON_PLAIN }, { "ButtonMyInfo", L"My record", BUTTON_PLAIN },
		{ "ButtonLadder", L"Rankings", BUTTON_PLAIN }, { "ButtonOptions", L"Options", BUTTON_PLAIN } };
	for( const auto &one : all )
		Gadgets::button( left.cutTop( 62, 10 ), find( one.button ), UnicodeString( one.title ), one.look );
	left.cutTop( 14 );
	static const struct { const WideChar *says; const char *value; } figures[] = {
		{ L"Players online", "StaticTextNumPlayersOnline" }, { L"Wins", "StaticTextHighscoreWins" }, { L"Losses", "StaticTextHighscoreLosses" } };
	for( const auto &one : figures )
	{
		const UnicodeString value = Gadgets::label( find( one.value ) );
		if( value.isEmpty() || !Gadgets::shown( find( one.value ) ) )
			continue;
		const Rect line = left.cutTop( 28 );
		text( line, UnicodeString( one.says ), 17, Paint::Soft );
		text( line, value, 17, Paint::Paper, FACE_STRONG, ALIGN_RIGHT );
	}
	Gadgets::lines( box( r, L"News" ), find( "InfoListbox" ), 17 );
}

void drawOnlineLobby()
{
	const char *const layout = "WOLCustomLobby.wnd";
	const auto find = [layout]( const char *name ) { return Gadgets::find( layout, name ); };
	Rect r = ModernMenus::page( UnicodeString( L"Online games" ), find( "ButtonBack" ) );
	const Real gap = 24;
	Rect right = r.cutRight( std::clamp( r.w * 0.28f, 300.0f, 420.0f ), gap );
	Rect foot = r.cutBottom( 54, 18 );
	GameWindow *large = find( "ListboxGamesLarge" );
	GameWindow *games = large != nullptr && Gadgets::shown( find( "ParentGameListLarge" ) ) ? large : find( "ListboxGames" );
	Gadgets::button( foot.cutLeft( 200, 12 ), find( "ButtonHost" ), UnicodeString( L"Host a game" ), BUTTON_ACCENT );
	Gadgets::button( foot.cutLeft( 180, 12 ), find( "ButtonJoin" ), UnicodeString( L"Join this game" ) );
	Gadgets::button( foot.cutLeft( 130, 12 ), find( "ButtonRefresh" ), UnicodeString( L"Refresh" ) );
	Gadgets::button( foot.cutRight( 130 ), find( "ButtonBuddy" ), UnicodeString( L"Friends" ) );
	const Rect said = r.cutBottom( r.h * 0.42f, gap );
	const Rect open = box( r, L"Games" );
	Gadgets::list( open, games, 42 );
	empty( open, games, L"No open games right now. Host one, or wait here." );
	chat( box( said, L"Chat" ), find( "ListboxChat" ), find( "TextEntryChat" ) );
	Rect who = box( right, L"Players" );
	Gadgets::combo( who.cutTop( 42, 12 ), find( "ComboBoxGroupRooms" ) );
	Gadgets::list( who, find( "ListboxPlayers" ), 38 );
}

// ---- the generals challenge

UnicodeString told( const AsciiString &label )
{
	return label.isEmpty() ? UnicodeString::TheEmptyString : TheGameText->fetch( label );
}

void drawChallenge()
{
	const char *const layout = "ChallengeMenu.wnd";
	Rect r = ModernMenus::page( UnicodeString( L"Generals challenge" ), Gadgets::find( layout, "ButtonBack" ) );
	if( TheChallengeGenerals == nullptr )
		return;
	const GeneralPersona *generals = TheChallengeGenerals->getChallengeGenerals();
	Rect side = r.cutRight( std::clamp( r.w * 0.34f, 380.0f, 520.0f ), 24 );
	std::vector<Int> all;
	Int picked = -1;
	for( Int i = 0; i < NUM_GENERALS; ++i )
	{
		GameWindow *window = Gadgets::find( layout, "GeneralPosition", i );
		if( window == nullptr || !generals[ i ].isStartingEnabled() )
			continue;
		all.push_back( i );
		if( GadgetCheckBoxIsChecked( window ) )
			picked = i;
	}
	const Int across = 3, down = std::max( 1, ( (Int)all.size() + across - 1 ) / across );
	for( Int at = 0; at < (Int)all.size(); ++at )
	{
		const Int i = all[ at ];
		Rect card = r.row( at / across, down, 14 ).column( at % across, across, 14 );
		const Press p = touch( std::string( "general" ) + std::to_string( i ), card );
		const Bool on = i == picked;
		fill( card, on ? Paint::RowOn : p.hot ? Paint::RowHot : Paint::Card, 4 );
		if( on || p.hot )
			outline( card, on ? Paint::Accent : Paint::LineStrong, 2 );
		card = card.inset( 14 );
		const Image *face = generals[ i ].getBioPortraitSmall();
		if( face != nullptr )
		{
			const Real tall = std::min( card.h, 130.0f );
			const Real wide = std::min( tall * face->getImageWidth() / std::max( 1, face->getImageHeight() ), card.w * 0.45f );
			picture( Rect{ card.cutLeft( wide, 14 ).x, card.y, wide, tall }, face );
		}
		card.cutTop( paragraph( card, told( generals[ i ].getBioName() ), 21, Paint::Paper, FACE_TITLE ) + 4 );
		paragraph( card, told( generals[ i ].getBioBranch() ), 15, Paint::Soft );
		if( p && !on )
			later( [layout, i]() {
				if( GameWindow *window = Gadgets::find( layout, "GeneralPosition", i ) )
					GadgetCheckBoxToggle( window );
			} );
	}
	panel( side );
	side = side.inset( 26, 24 );
	if( picked < 0 )
	{
		text( side.cutTop( 40, 8 ), UnicodeString( L"Who will you be?" ), 32, Paint::Paper, FACE_TITLE );
		paragraph( side, UnicodeString( L"Pick a general on the left. You then face the others, one after another." ), 18, Paint::Soft );
		return;
	}
	const GeneralPersona &general = generals[ picked ];
	Gadgets::button( side.cutBottom( 60, 16 ), Gadgets::find( layout, "ButtonPlay" ), UnicodeString( L"Play" ), BUTTON_ACCENT );
	const Image *face = general.getBioPortraitLarge() ? general.getBioPortraitLarge() : general.getBioPortraitSmall();
	if( face != nullptr )
	{
		const Real tall = std::min( side.h * 0.45f, side.w * face->getImageHeight() / std::max( 1, face->getImageWidth() ) );
		const Real wide = tall * face->getImageWidth() / std::max( 1, face->getImageHeight() );
		picture( Rect{ side.x, side.y, wide, tall }, face );
		side.cutTop( tall, 16 );
	}
	side.cutTop( paragraph( side, told( general.getBioName() ), 32, Paint::Paper, FACE_TITLE ) + 6 );
	for( const AsciiString *line : { &general.getBioRank(), &general.getBioBranch() } )
		text( side.cutTop( 26 ), told( *line ), 17, Paint::Soft );
	side.cutTop( 10 );
	paragraph( side, told( general.getBioStrategy() ), 18 );
}

// ---- a mission map of one's own

void drawMissions()
{
	const char *const layout = "MapSelectMenu.wnd";
	const auto find = [layout]( const char *name ) { return Gadgets::find( layout, name ); };
	Rect r = ModernMenus::page( UnicodeString( L"Custom mission" ), find( "ButtonBack" ) );
	Rect side = r.cutRight( 340, 24 );
	Rect maps = box( r, L"Maps" );
	const Rect shelves = maps.cutTop( 40, 12 );
	static const struct { const char *name; const WideChar *says; } kinds[] = { { "RadioButtonSystemMaps", L"Official" }, { "RadioButtonUserMaps", L"My own" } };
	static const struct { const char *name; const WideChar *says; } levels[] = { { "RadioButtonEasyAI", L"Easy" }, { "RadioButtonMediumAI", L"Medium" }, { "RadioButtonHardAI", L"Hard" } };
	const auto radio = [&]( const Rect &where, const char *name, const WideChar *says ) {
		GameWindow *window = find( name );
		if( window != nullptr && button( name, where, UnicodeString( says ), BitIsSet( window->winGetInstanceData()->getState(), WIN_STATE_SELECTED ) ? BUTTON_ON : BUTTON_PLAIN, Gadgets::usable( window ), 17 ) )
			later( [layout, name]() {
				if( GameWindow *found = Gadgets::find( layout, name ) )
					GadgetRadioSetSelection( found, TRUE );
			} );
	};
	for( Int i = 0; i < 2; ++i )
		radio( shelves.column( i, 4, 8 ), kinds[ i ].name, kinds[ i ].says );
	Gadgets::list( maps, find( "ListboxMap" ), 42 );
	empty( maps, find( "ListboxMap" ), L"No mission maps here yet." );
	Rect in = box( side, L"How hard?" );
	const Rect start = in.cutBottom( 60 );
	for( const auto &level : levels )
		radio( in.cutTop( 46, 8 ), level.name, level.says );
	Gadgets::button( start, find( "ButtonOK" ), UnicodeString( L"Start mission" ), BUTTON_ACCENT );
}

} // namespace

void ModernMenus::registerLobbies()
{
	ModernScreens::add( "Menus/LanLobbyMenu.wnd", drawLanLobby );
	ModernScreens::add( "Menus/NetworkDirectConnect.wnd", drawDirectConnect );
	ModernScreens::add( "Menus/WOLWelcomeMenu.wnd", drawOnline );
	ModernScreens::add( "Menus/WOLCustomLobby.wnd", drawOnlineLobby );
	ModernScreens::add( "Menus/ChallengeMenu.wnd", drawChallenge );
	ModernScreens::add( "Menus/MapSelectMenu.wnd", drawMissions );
	// What it tells about a game is on the lobby screen itself.
	ModernScreens::leaveOut( "Menus/GameInfoWindow.wnd" );
}
