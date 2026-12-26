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

// GeneralsX @feature Jarrod Strachan 24/12/2026 The game's questions and notices in the new look.

// FILE: ModernMessage.cpp //////////////////////////////////////////////////////
// Every message box of the original: leaving the game, restarting, errors, waiting for the network.
// The original one is open underneath with its texts; an answer presses its button.
/////////////////////////////////////////////////////////////////////////////////

#include "PreRTS.h"

#include "GameClient/ModernMenus.h"

#include "Common/NameKeyGenerator.h"
#include "GameClient/GameWindowManager.h"
#include "GameClient/KeyDefs.h"
#include "GameClient/ModernGadgets.h"
#include "GameClient/ModernScreens.h"

#include <algorithm>
#include <cstring>
#include <cwctype>

using namespace ModernUI;
namespace Gadgets = ModernGadgets;

namespace
{

GameWindow *part( GameWindow *box, Bool leaving, const char *name )
{
	AsciiString full;
	full.format( "%s:%s", leaving ? "QuitMessageBox.wnd" : "MessageBox.wnd", name );
	return TheWindowManager->winGetWindowFromId( box, TheNameKeyGenerator->nameToKey( full ) );
}

// The original shouts single words: "EXIT?". More than one may hold a name, and stays as it is.
UnicodeString calm( const UnicodeString &title )
{
	UnicodeString made;
	for( Int i = 0; i < title.getLength(); ++i )
	{
		const WideChar c = title.getCharAt( i );
		if( iswspace( c ) || iswlower( c ) || title.getLength() < 4 )
			return title;
		made.concat( i == 0 ? c : (WideChar)towlower( c ) );
	}
	return made;
}

// The box may be gone, or be another one, by the time the answer is carried out.
void answer( GameWindow *box, GameWindow *with )
{
	const Int id = with->winGetWindowId();
	later( [box, id]() {
		if( ModernScreens::question() == box )
			Gadgets::press( TheWindowManager->winGetWindowFromId( box, id ) );
	} );
}

void draw( GameWindow *box )
{
	const Bool leaving = strstr( box->winGetInstanceData()->m_decoratedNameString.str(), "QuitMessageBox.wnd:" ) != nullptr;
	const UnicodeString title = calm( Gadgets::label( part( box, leaving, "StaticTextTitle" ) ) );
	const UnicodeString body = Gadgets::label( part( box, leaving, "StaticTextMessage" ) );

	// Laid out once out of sight to learn how tall it gets.
	const Real wide = 520, inside = wide - 56;
	pushClip( Rect{ 0, 0, 0, 0 } );
	const Real tall = body.isEmpty() ? 0 : paragraph( Rect{ 0, 0, inside, 5000 }, body, 18 );
	popClip();
	const Real room = std::min( tall, height() - 260 );
	Rect r = ModernMenus::beginDialog( wide, 48 + 38 + 10 + room + 22 + 46 );
	text( r.cutTop( 38, 10 ), title, 34, Paint::Paper, FACE_TITLE );
	const Rect says = r.cutTop( room, 22 );
	if( tall > room )
	{
		paragraph( beginScroll( "question", says ), body, 18, Paint::Soft );
		endScroll( tall );
	}
	else if( tall > 0 )
		paragraph( says, body, 18, Paint::Soft );

	struct Answer
	{
		const char *name;
		const WideChar *says;
		Bool main;
	};
	const Answer answers[] = { { "ButtonYes", leaving ? L"Exit" : L"Yes", TRUE }, { "ButtonOk", L"OK", TRUE }, { "ButtonNo", leaving ? L"Stay" : L"No", FALSE }, { "ButtonCancel", L"Cancel", FALSE } };
	GameWindow *only = nullptr, *least = nullptr; // least: what changes nothing, the last of them
	Int count = 0;
	for( const Answer &one : answers )
	{
		GameWindow *window = part( box, leaving, one.name );
		if( !Gadgets::shown( window ) )
			continue;
		++count;
		only = least = window;
		if( button( std::string( "question/" ) + one.name, r.cutRight( one.main ? 150 : 120, 12 ), UnicodeString( one.says ), one.main ? BUTTON_ACCENT : BUTTON_PLAIN, Gadgets::usable( window ) ) )
			answer( box, window );
	}
	// Enter only where there is nothing to decide.
	if( least != nullptr && pressed( KEY_ESC ) )
		answer( box, least );
	else if( count == 1 && ( pressed( KEY_ENTER ) || pressed( KEY_KPENTER ) ) )
		answer( box, only );
}

} // namespace

namespace ModernMenus
{

void registerMessage() { ModernScreens::setQuestion( draw ); }

} // namespace ModernMenus
