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

// GeneralsX @feature Jarrod Strachan 23/12/2026 New match set-up rooms.

// FILE: ModernRooms.cpp /////////////////////////////////////////////////////////
// Fire & Manoeuvre: where a match is set up. Skirmish, a game on the local network and one online
// have the same controls under the same names, so they share one screen.
/////////////////////////////////////////////////////////////////////////////////

#include "PreRTS.h"

#include "GameClient/ModernMenus.h"

#include "GameClient/GadgetListBox.h"
#include "GameClient/GameText.h"
#include "GameClient/Image.h"
#include "GameClient/MapUtil.h"
#include "GameClient/ModernGadgets.h"
#include "GameClient/ModernScreens.h"
#include "GameNetwork/GameInfo.h"
#include "GameNetwork/GeneralsOnline/NGMPGame.h"
#include "GameNetwork/LANAPICallbacks.h"

#include <algorithm>

#ifdef _WIN32 // (windows.h takes these words for itself)
#undef near
#endif

using namespace ModernUI;
namespace Gadgets = ModernGadgets;

namespace
{

struct Room
{
	const char *layout;
	const char *picker;  // the original screen for picking a map
	const char *chat;    // its list box, nullptr without one
	const WideChar *title;
};

const Room SKIRMISH = { "SkirmishGameOptionsMenu.wnd", "SkirmishMapSelectMenu.wnd", nullptr, L"Skirmish" };
// Where the host's pick is sent round; the skirmish's is only kept.
} // namespace
void LanGameOptionsSetSky( const MatchSky &sky );
void WOLGameSetupSetSky( const MatchSky &sky );
namespace
{
const Room LAN = { "LanGameOptionsMenu.wnd", "LanMapSelectMenu.wnd", "ListboxChatWindowLanGame", L"Local network game" };
const Room ONLINE = { "GameSpyGameOptionsMenu.wnd", "WOLMapSelectMenu.wnd", "ListboxChatWindowGameSpyGameSetup", L"Online game" };

struct Map
{
	AsciiString file;
	UnicodeString name;
	Int players;
	Bool own;
};

std::vector<Map> s_maps;
Int s_shelf = 0;                 // 0: the game's maps, 1: the player's own
UnicodeString s_search;
AsciiString s_pictured;          // the map s_preview is of
const Image *s_preview = nullptr;

void readMaps()
{
	s_maps.clear();
	if( TheMapCache == nullptr )
		return;
	TheMapCache->updateCache();
	for( const auto &entry : *TheMapCache )
	{
		const MapMetaData &map = entry.second;
		if( map.m_isMultiplayer && map.m_doesExist )
			s_maps.push_back( Map{ map.m_fileName, map.m_displayName, map.m_numPlayers, !map.m_isOfficial } );
	}
	std::sort( s_maps.begin(), s_maps.end(), []( const Map &a, const Map &b ) {
		return a.players != b.players ? a.players < b.players : a.name.compareNoCase( b.name ) < 0;
	} );
}

// Through the original map screen, which sees to the rest: free places, start spots, telling others.
void pickMap( const Room &room, const AsciiString &file )
{
	Gadgets::press( Gadgets::find( room.layout, "ButtonSelectMap" ) );
	static const char *const shelves[] = { nullptr, "RadioButtonSystemMaps", "RadioButtonUserMaps" };
	for( const char *shelf : shelves )
	{
		if( shelf != nullptr )
			Gadgets::press( Gadgets::find( room.picker, shelf ) );
		GameWindow *list = Gadgets::find( room.picker, "ListboxMap" );
		for( Int row = 0; list != nullptr && row < GadgetListBoxGetNumEntries( list ); ++row )
		{
			const char *name = (const char *)GadgetListBoxGetItemData( list, row );
			if( name != nullptr && file.compareNoCase( name ) == 0 )
			{
				GadgetListBoxSetSelected( list, row );
				Gadgets::press( Gadgets::find( room.picker, "ButtonOK" ) );
				return;
			}
		}
	}
	Gadgets::press( Gadgets::find( room.picker, "ButtonBack" ) );
}

Bool contains( const UnicodeString &text, const UnicodeString &part )
{
	const auto low = []( const UnicodeString &from ) {
		std::wstring made;
		for( Int i = 0; i < from.getLength(); ++i )
			made.push_back( towlower( from.getCharAt( i ) ) );
		return made;
	};
	return low( text ).find( low( part ) ) != std::wstring::npos;
}

void mapList( Rect r, const Room &room, const AsciiString &current, Bool canPick )
{
	panel( r );
	r = r.inset( 18, 16 );
	Rect top = r.cutTop( 34, 10 );
	ModernMenus::heading( top, L"Map" );
	segments( "shelf", top.cutRight( std::min( 220.0f, top.w - 60 ) ), { UnicodeString( L"Official" ), UnicodeString( L"My own" ) }, s_shelf, 16 );
	entry( "mapsearch", r.cutTop( 40, 10 ), s_search, UnicodeString( L"Find a map" ) );
	const Rect place = beginScroll( "maps", r );
	Real y = place.y;
	Int shown = 0, players = 0;
	for( const Map &map : s_maps )
	{
		if( map.own != ( s_shelf == 1 ) || ( !s_search.isEmpty() && !contains( map.name, s_search ) ) )
			continue;
		if( map.players != players )
		{
			players = map.players;
			UnicodeString line;
			line.format( L"%d players", players );
			text( Rect{ place.x, y, place.w, 30 }, line, 15, Paint::Soft );
			y += 30;
		}
		const Rect line = { place.x, y, place.w, 38 };
		y += 41;
		++shown;
		if( line.bottom() < r.y || line.y > r.bottom() )
			continue;
		const Bool on = map.file.compareNoCase( current ) == 0;
		const Press p = touch( std::string( "map/" ) + map.file.str(), line, canPick );
		fill( line, on ? Paint::Paper : p.hot ? Paint::RowHot : Paint::Row, 3 );
		text( line.inset( 12, 0 ), map.name, 18, on ? Paint::Ink : Paint::Paper, on ? FACE_STRONG : FACE_TEXT );
		if( p && !on )
		{
			const AsciiString file = map.file;
			later( [&room, file]() { pickMap( room, file ); } );
		}
	}
	if( shown == 0 )
		y += paragraph( Rect{ place.x, y, place.w, 60 }, UnicodeString( s_shelf == 1 && s_search.isEmpty() ? L"No maps of your own yet. Maps you make or download show up here." : L"No map by that name." ), 17, Paint::Soft );
	endScroll( y - place.y );
}

void mapPreview( Rect r, const Room &room, const GameInfo &game, const MapMetaData *map )
{
	fill( r, 0xFF0F1310, 4 );
	outline( r, Paint::Line );
	if( map == nullptr )
	{
		text( r, UnicodeString( L"This map is not on this computer" ), 18, Paint::Alarm, FACE_TEXT, ALIGN_CENTRE );
		return;
	}
	if( s_pictured.compare( game.getMap() ) != 0 )
	{
		s_pictured = game.getMap();
		s_preview = getMapPreviewImage( s_pictured );
	}
	text( r.cutBottom( 34 ).inset( 14, 0 ), UnicodeString( L"Click a number to take that start. Right-click frees it." ), 15, Paint::Soft );
	const ModernMenus::MapView view( r.inset( 12, 6 ), *map, s_preview );
	for( Int i = 0; i < map->m_numPlayers && i < MAX_SLOTS; ++i )
	{
		Coord3D where;
		GameWindow *button = Gadgets::find( room.layout, "ButtonMapStartPosition", i );
		if( button == nullptr || !view.start( i, where ) )
			continue;
		const Rect dot = view.spot( where, 34 );
		const Press p = touch( std::string( "spot" ) + std::to_string( i ), dot, Gadgets::usable( button ) );
		Int who = -1;
		for( Int slot = 0; slot < MAX_SLOTS; ++slot )
			if( game.getConstSlot( slot ) && game.getConstSlot( slot )->isOccupied() && game.getConstSlot( slot )->getStartPos() == i )
				who = slot;
		fill( dot, who >= 0 ? Paint::Accent : p.hot ? Paint::RowOn : Paint::Panel, 17 );
		UnicodeString mark;
		mark.format( L"%d", ( who >= 0 ? who : i ) + 1 );
		text( dot, mark, 18, who >= 0 ? Paint::Ink : Paint::Soft, FACE_STRONG, ALIGN_CENTRE );
		if( p || p.right )
		{
			const Bool right = p.right;
			const Int number = i;
			later( [&room, number, right]() { Gadgets::press( Gadgets::find( room.layout, "ButtonMapStartPosition", number ), right ); } );
		}
	}
}

void players( Rect r, const Room &room, const GameInfo &game, Int places )
{
	const Real each = 44;
	const Real level = r.w * 0.29f, side = r.w * 0.25f, team = r.w * 0.15f, gap = 8;
	const auto cells = [&]( Rect line, Rect ( &cell )[ 4 ] ) {
		line.cutLeft( 34 );
		cell[ 0 ] = line.cutLeft( level, gap );
		cell[ 1 ] = line.cutLeft( side, gap );
		cell[ 2 ] = line.cutLeft( team, gap );
		cell[ 3 ] = line;
	};
	Rect head[ 4 ];
	cells( r.cutTop( 24, 4 ), head );
	static const WideChar *const names[] = { L"Player", L"Side", L"Team", L"Colour" };
	for( Int i = 0; i < 4; ++i )
		text( head[ i ], UnicodeString( names[ i ] ), 15, Paint::Soft );
	for( Int i = 0; i < places; ++i )
	{
		const GameSlot *slot = game.getConstSlot( i );
		const Rect line = r.cutTop( each - 6, 6 );
		Rect cell[ 4 ];
		cells( line, cell );
		UnicodeString number;
		number.format( L"%d", i + 1 );
		text( Rect{ line.x, line.y, 30, line.h }, number, 18, slot && slot->isOccupied() ? Paint::Paper : Paint::Soft, FACE_STRONG );
		GameWindow *who = Gadgets::find( room.layout, "ComboBoxPlayer", i );
		GameWindow *name = i == 0 ? Gadgets::find( room.layout, "TextEntryPlayerName" ) : nullptr;
		if( name != nullptr )
			Gadgets::entry( cell[ 0 ], name, UnicodeString( L"Your name" ) );
		else
			Gadgets::combo( cell[ 0 ], who );
		if( slot == nullptr || !slot->isOccupied() )
			continue;
		Gadgets::combo( cell[ 1 ], Gadgets::find( room.layout, "ComboBoxPlayerTemplate", i ) );
		Gadgets::combo( cell[ 2 ], Gadgets::find( room.layout, "ComboBoxTeam", i ) );
		Gadgets::combo( cell[ 3 ], Gadgets::find( room.layout, "ComboBoxColor", i ), TRUE );
		if( room.chat != nullptr && slot->isHuman() )
			fill( Rect{ line.x + 16, line.y + 13, 10, 10 }, slot->isAccepted() ? Paint::Good : Paint::Track, 5 );
	}
}

void rule( Rect &r, const Room &room, const char *name, const WideChar *says )
{
	GameWindow *box = Gadgets::find( room.layout, name );
	if( box == nullptr || box->winIsHidden() )
		return;
	Rect line = r.cutTop( 38, 10 );
	Gadgets::check( line.cutRight( 64, 10 ), box );
	text( line, UnicodeString( says ), 17 );
}

// The time of day and the weather. The host picks; the others see it.
void sky( Rect &r, const Room &room, const GameInfo &game )
{
	std::vector<UnicodeString> times, weathers;
	for( Int i = 0; i < MatchSky::TIME_COUNT; ++i )
		times.push_back( UnicodeString( MatchSky::timeName( i ) ) );
	for( Int i = 0; i < MatchSky::WEATHER_COUNT; ++i )
		weathers.push_back( UnicodeString( MatchSky::weatherName( i ) ) );
	const Bool mine = Gadgets::usable( Gadgets::find( room.layout, "ComboBoxStartingCash" ) );
	MatchSky now = game.getSky();
	text( r.cutTop( 24, 2 ), UnicodeString( L"Time of day" ), 16, Paint::Soft );
	Bool picked = choice( "sky/time", r.cutTop( 38, 10 ), times, now.time, mine );
	text( r.cutTop( 24, 2 ), UnicodeString( L"Weather" ), 16, Paint::Soft );
	picked |= choice( "sky/weather", r.cutTop( 38, 14 ), weathers, now.weather, mine );
	if( !picked )
		return;
	const Room *where = &room;
	later( [where, now]() {
		if( where == &LAN )
			LanGameOptionsSetSky( now );
		else if( where == &ONLINE )
			WOLGameSetupSetSky( now );
		else if( TheSkirmishGameInfo != nullptr )
			TheSkirmishGameInfo->setSky( now );
	} );
}

void record( Rect &r, const Room &room )
{
	static const struct { const WideChar *says; const char *value; } all[] = {
		{ L"Won", "StaticTextWinsValue" }, { L"Lost", "StaticTextLossesValue" },
		{ L"In a row", "StaticTextStreakValue" }, { L"Best run", "StaticTextBestStreakValue" } };
	if( Gadgets::find( room.layout, all[ 0 ].value ) == nullptr )
		return;
	ModernMenus::heading( r.cutTop( 30, 6 ), L"Your record" );
	for( const auto &one : all )
	{
		const Rect line = r.cutTop( 26 );
		text( line, UnicodeString( one.says ), 17, Paint::Soft );
		text( line, Gadgets::label( Gadgets::find( room.layout, one.value ) ), 17, Paint::Paper, FACE_STRONG, ALIGN_RIGHT );
	}
	r.cutTop( 8 );
	Gadgets::button( r.cutTop( 36, 16 ), Gadgets::find( room.layout, "ButtonReset" ), UnicodeString( L"Clear the record" ) );
}

// Why it cannot start, as far as can be told from here. Nothing: it can.
UnicodeString trouble( const GameInfo &game, const MapMetaData *map )
{
	UnicodeString why;
	if( map == nullptr )
		why = L"Pick a map first.";
	else if( game.getNumPlayers() > map->m_numPlayers )
		why.format( L"This map has room for %d players.", map->m_numPlayers );
	return why;
}

void draw( const Room &room, const GameInfo *game )
{
	if( ModernScreens::fresh() )
	{
		s_pictured.clear();
		s_preview = nullptr;
		s_search.clear();
		readMaps();
		for( const Map &map : s_maps )
			if( game != nullptr && map.file.compareNoCase( game->getMap() ) == 0 )
				s_shelf = map.own;
	}
	UnicodeString title( room.title );
	if( GameWindow *name = Gadgets::find( room.layout, "StaticTextGameName" ) )
		if( !Gadgets::label( name ).isEmpty() )
			title = Gadgets::label( name );
	Rect r = ModernMenus::page( title, Gadgets::find( room.layout, "ButtonBack" ) );
	if( game == nullptr )
		return;
	const MapMetaData *map = TheMapCache ? TheMapCache->findMap( game->getMap() ) : nullptr;
	const Real gap = 24, whole = r.w;
	mapList( r.cutLeft( std::clamp( whole * 0.24f, 280.0f, 400.0f ), gap ), room, game->getMap(), Gadgets::usable( Gadgets::find( room.layout, "ButtonSelectMap" ) ) );

	Rect right = r.cutRight( std::clamp( whole * 0.22f, 270.0f, 330.0f ), gap );
	panel( right );
	right = right.inset( 20, 16 );
	Rect go = right.cutBottom( 60, 14 );
	const UnicodeString why = trouble( *game, map );
	GameWindow *start = Gadgets::find( room.layout, "ButtonStart" );
	if( why.isEmpty() )
		Gadgets::button( go, start, room.chat == nullptr ? UnicodeString( L"Start match" ) : Gadgets::label( start ), BUTTON_ACCENT );
	else
	{
		button( "start/no", go, UnicodeString( L"Start match" ), BUTTON_ACCENT, FALSE );
		paragraph( right.cutBottom( 48, 8 ), why, 16, Paint::Alarm );
	}
	ModernMenus::heading( right.cutTop( 30, 8 ), L"Rules" );
	text( right.cutTop( 24, 2 ), UnicodeString( L"Starting money" ), 16, Paint::Soft );
	Gadgets::combo( right.cutTop( 38, 14 ), Gadgets::find( room.layout, "ComboBoxStartingCash" ) );
	sky( right, room, *game );
	rule( right, room, "CheckboxLimitSuperweapons", L"Limit superweapons" );
	rule( right, room, "CheckBoxLimitArmies", L"First three armies only" );
	rule( right, room, "CheckBoxUseStats", L"Counts for the record" );
	if( GameWindow *speed = Gadgets::find( room.layout, "SliderGameSpeed" ) )
	{
		const Rect line = right.cutTop( 24, 2 );
		text( line, UnicodeString( L"Most frames a second" ), 16, Paint::Soft );
		text( line, Gadgets::label( Gadgets::find( room.layout, "StaticTextGameSpeed" ) ), 16, Paint::Paper, FACE_STRONG, ALIGN_RIGHT );
		Gadgets::slider( right.cutTop( 32, 20 ), speed );
	}
	record( right, room );
	if( room.chat != nullptr && right.h > 90 )
	{
		ModernMenus::heading( right.cutTop( 30, 6 ), L"Chat" );
		Gadgets::entry( right.cutBottom( 40, 8 ), Gadgets::find( room.layout, "TextEntryChat" ), UnicodeString( L"Say something, then Return" ) );
		Gadgets::lines( right, Gadgets::find( room.layout, room.chat ) );
	}

	Int places = map ? std::min( map->m_numPlayers, (Int)MAX_SLOTS ) : MAX_SLOTS;
	for( Int i = places; i < MAX_SLOTS; ++i )
		if( game->getConstSlot( i ) && game->getConstSlot( i )->isOccupied() )
			places = i + 1;
	const Real tall = 28 + places * 44;
	Rect table = r.cutBottom( tall + 32, gap );
	panel( table );
	mapPreview( r, room, *game, map );
	players( table.inset( 18, 16 ), room, *game, places );
}

void drawSkirmish() { draw( SKIRMISH, TheSkirmishGameInfo ); }
void drawLan() { draw( LAN, TheLAN ? TheLAN->GetMyGame() : nullptr ); }
void drawOnline() { draw( ONLINE, TheNGMPGame ); }

} // namespace

namespace
{

// A mark on a map: a dark disc with a ring, and what it stands for inside.
void mark( const Rect &r, Bool supplies )
{
	const Color color = supplies ? Paint::Warn : Paint::Info;
	fill( r.inset( -1 ), fade( Paint::Ink, 0.45f ), r.w * 0.5f + 1 );
	fill( r, color, r.w * 0.5f );
	fill( r.inset( 1.6f ), 0xFF10140F, r.w * 0.5f - 1.6f );
	if( supplies )
		text( r, UnicodeString( L"$" ), r.h * 0.74f, color, FACE_STRONG, ALIGN_CENTRE );
	else
		fill( r.inset( r.w * 0.33f ), color, 1.5f );
}

// Supplies often lie in heaps: one mark for each, in its middle.
std::vector<Coord3D> heaps( const Coord3DList &places, Real reach )
{
	struct Heap { Coord3D sum; Int count; };
	std::vector<Heap> all;
	for( const Coord3D &place : places )
	{
		Heap *near = nullptr;
		for( Heap &heap : all )
			if( hypotf( heap.sum.x / heap.count - place.x, heap.sum.y / heap.count - place.y ) < reach )
				near = &heap;
		if( near == nullptr )
		{
			all.push_back( Heap{ place, 1 } );
			continue;
		}
		near->sum.x += place.x;
		near->sum.y += place.y;
		++near->count;
	}
	std::vector<Coord3D> middles;
	for( const Heap &heap : all )
	{
		Coord3D middle = heap.sum;
		middle.x /= heap.count;
		middle.y /= heap.count;
		middles.push_back( middle );
	}
	return middles;
}

} // namespace

Real ModernMenus::MapView::tallFor( Real wide, const MapMetaData &map )
{
	return wide * std::max( 1.0f, map.m_extent.height() ) / std::max( 1.0f, map.m_extent.width() );
}

void ModernMenus::MapView::key( const Rect &r )
{
	Rect line = r;
	const Real side = 18;
	static const WideChar *const names[] = { L"Supplies", L"Tech building" };
	for( Int i = 0; i < 2; ++i )
	{
		const Rect at = line.cutLeft( side, 8 );
		mark( Rect{ at.x, at.y + ( at.h - side ) * 0.5f, side, side }, i == 0 );
		const UnicodeString name( names[ i ] );
		text( line.cutLeft( textWidth( name, 15 ) + 2, 22 ), name, 15, Paint::Soft );
	}
}

ModernMenus::MapView::MapView( const Rect &r, const MapMetaData &map, const Image *shown ) : m_map( map )
{
	const Real across = std::max( 1.0f, map.m_extent.width() ), deep = std::max( 1.0f, map.m_extent.height() );
	m_scale = std::min( r.w / across, r.h / deep );
	m_at = Rect{ r.x + ( r.w - across * m_scale ) * 0.5f, r.y + ( r.h - deep * m_scale ) * 0.5f, across * m_scale, deep * m_scale };
	picture( m_at, shown );
	outline( m_at, fade( Paint::Ink, 0.7f ) );
	const Real side = std::min( std::max( m_at.w * 0.026f, 13.0f ), 19.0f );
	for( const Coord3D &where : heaps( map.m_techPositions, side * 0.5f / m_scale ) )
		mark( spot( where, side ), FALSE );
	for( const Coord3D &where : heaps( map.m_supplyPositions, side * 1.4f / m_scale ) )
		mark( spot( where, side ), TRUE );
}

Rect ModernMenus::MapView::spot( const Coord3D &where, Real size ) const
{
	const Real x = m_at.x + ( where.x - m_map.m_extent.lo.x ) * m_scale, y = m_at.bottom() - ( where.y - m_map.m_extent.lo.y ) * m_scale;
	return Rect{ x - size * 0.5f, y - size * 0.5f, size, size };
}

Bool ModernMenus::MapView::start( Int number, Coord3D &where ) const
{
	AsciiString name;
	name.format( "Player_%d_Start", number + 1 );
	const auto found = m_map.m_waypoints.find( name );
	if( found == m_map.m_waypoints.end() )
		return FALSE;
	where = found->second;
	return TRUE;
}

void ModernMenus::registerRooms()
{
	ModernScreens::add( "Menus/SkirmishGameOptionsMenu.wnd", drawSkirmish );
	ModernScreens::add( "Menus/LanGameOptionsMenu.wnd", drawLan );
	ModernScreens::add( "Menus/GameSpyGameOptionsMenu.wnd", drawOnline );
}
