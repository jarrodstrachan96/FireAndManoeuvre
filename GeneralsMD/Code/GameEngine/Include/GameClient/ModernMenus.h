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

// FILE: ModernMenus.h //////////////////////////////////////////////////////////
// Fire & Manoeuvre: the new menu screens, and what they share.
/////////////////////////////////////////////////////////////////////////////////

#pragma once

#include "GameClient/ModernUI.h"

class Image;
class MapMetaData;
struct AvailableGameInfo;
struct Coord3D;

// The original main menu's buttons, by the name they have in its layout ("ButtonSkirmish").
// FALSE: there is no such button, or the menu is already on its way elsewhere.
Bool MainMenuPress( const char *buttonName );

// What the original does once a save is picked. fromMatch: a match is being left for it.
void SaveLoadMenuLoad( AvailableGameInfo save, Bool fromMatch );

// What the original result screen shows, kept from when the match ended.
enum MatchEnding { MATCH_OVER, MATCH_WON, MATCH_LOST };
struct MatchResult
{
	MatchEnding ending = MATCH_OVER;
	UnsignedInt seconds = 0;
};
const MatchResult &ScoreScreenResult();

namespace ModernMenus
{

void registerAll(); // once, when the shell is there
void registerRooms();
void registerSaves();
void registerLobbies();
void registerOptions();
void registerMatch();
void registerResult();
void registerLoading();
void registerMessage();

void layoutChanged(); // the new layout was switched on or off

const Image *pictureOf( const char *thing ); // the picture of a unit or building, by template name

// A map's picture, as large as fits, with its supplies and tech buildings.
class MapView
{
public:
	MapView( const ModernUI::Rect &r, const MapMetaData &map, const Image *picture );
	ModernUI::Rect spot( const Coord3D &where, Real size ) const; // a square of that size about a place on it
	Bool start( Int number, Coord3D &where ) const;               // where a player begins, from 0
	static Real tallFor( Real wide, const MapMetaData &map );     // how tall a map is when it is so wide
	static void key( const ModernUI::Rect &r );                   // what the marks on a map mean, in one line

private:
	const MapMetaData &m_map;
	Real m_scale;
	ModernUI::Rect m_at;
};

// Bracket what is drawn below a dialog, so that it does not react.
class Under
{
public:
	explicit Under( Bool on );
	~Under() { over(); }
	void over();

private:
	Bool m_on;
};

// Dims the scene and puts the title and a way back on top; the room left for the screen comes back.
// ownButton: leave room before the title for a button the screen draws itself.
ModernUI::Rect page( const UnicodeString &title, GameWindow *back, Bool ownButton = FALSE );

void heading( const ModernUI::Rect &r, const WideChar *what );

ModernUI::Rect beginDialog( Real wide, Real tall ); // the room inside it

// A question the original is asking, with its own two buttons. The original has already said what it means.
void ask( const WideChar *title, const UnicodeString &body, GameWindow *yes, const WideChar *yesSays, GameWindow *no );

} // namespace ModernMenus
