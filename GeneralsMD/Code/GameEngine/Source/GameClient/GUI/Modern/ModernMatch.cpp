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

// GeneralsX @feature Jarrod Strachan 23/12/2026 New controls during a match.

// FILE: ModernMatch.cpp //////////////////////////////////////////////////////////
// Fire & Manoeuvre: the controls over the battlefield, and the pause menu.
//
// The original control bar goes on working unseen: it decides which commands there are and
// carries them out. This draws what it holds and presses its buttons. So whoever is to build
// has to be selected first, which is how this game is meant to play.
//
// Client side only: it reads the game's state and never changes it.
/////////////////////////////////////////////////////////////////////////////////

#include "PreRTS.h"

#include "GameClient/ModernMenus.h"

#include "Common/Energy.h"
#include "Common/GameState.h"
#include "Common/MessageStream.h"
#include "Common/Player.h"
#include "Common/PlayerList.h"
#include "Common/Radar.h"
#include "Common/Science.h"
#include "Common/SpecialPower.h"
#include "Common/ThingTemplate.h"
#include "Common/Upgrade.h"
#include "GameClient/ControlBar.h"
#include "GameClient/Display.h"
#include "GameClient/Drawable.h"
#include "GameClient/Eva.h"
#include "GameClient/Gadget.h"
#include "GameClient/GadgetProgressBar.h"
#include "GameClient/GadgetPushButton.h"
#include "GameClient/GameText.h"
#include "GameClient/GameWindowManager.h"
#include "GameClient/HotKey.h"
#include "GameClient/Keyboard.h"
#include "GameClient/Image.h"
#include "GameClient/InGameUI.h"
#include "GameClient/KeyDefs.h"
#include "GameClient/ModernGadgets.h"
#include "GameClient/ModernScreens.h"
#include "GameClient/Mouse.h"
#include "GameClient/View.h"
#include "GameLogic/GameLogic.h"
#include "GameLogic/Module/BodyModule.h"
#include "GameLogic/Module/ProductionUpdate.h"
#include "GameLogic/Object.h"
#include "GameLogic/ScriptEngine.h"
#include "GameLogic/Squad.h"

#include <algorithm>
#include <cmath>

#ifdef _WIN32 // (windows.h takes these words for itself)
#undef far
#undef small
#endif

using namespace ModernUI;
namespace Gadgets = ModernGadgets;

namespace
{

const char *const BAR = "ControlBar.wnd";
const Real EDGE = ModernScreens::MATCH_EDGE, TOP = ModernScreens::MATCH_TOP, GAP = 8;
const Real SELECTION_TALL = 120;
const Real CELL_WIDE = 64, CELL_TALL = 48; // of a command, with its name along the foot

Real s_bottomLeft = 0, s_bottomRight = 0;  // the room between the map and the powers
const CommandButton *s_science = nullptr;  // picked, not bought yet
Real s_scienceText = 0; // the tallest description since the window opened
UnsignedInt s_sellAsked = 0;               // when the sell button was pressed once
UnsignedInt s_autosaved = 0;               // frame

GameWindow *control( const char *name ) { return Gadgets::find( BAR, name ); }

UnicodeString number( Int value )
{
	UnicodeString made;
	made.format( L"%d", value );
	return made;
}

// ---- money

// GeneralsX @feature Jarrod Strachan 24/12/2026 Spending shows on the money, and so does having too little.
const UnsignedInt SPENT_FOR = 1500, REFUSED_FOR = 2000; // milliseconds

struct
{
	const Player *who = nullptr;
	Int had = 0, spent = 0;
	UnsignedInt frame = 0, when = 0;
} s_money;

struct
{
	Bool is = FALSE;
	Int by = 0;       // what is missing; 0: not known
	Int window = 0;   // the button that was tried
	UnsignedInt when = 0;
} s_refused;

// How much is missing for what a button makes, if money is all that is missing; otherwise 0.
Int missingFor( const CommandButton *what )
{
	Player *me = ThePlayerList->getLocalPlayer();
	if( what == nullptr || me == nullptr || !me->isPlayerActive() )
		return 0;
	Int cost = 0;
	switch( what->getCommandType() )
	{
		case GUI_COMMAND_UNIT_BUILD:
		case GUI_COMMAND_DOZER_CONSTRUCT:
			if( what->getThingTemplate() == nullptr || !me->canBuild( what->getThingTemplate() ) )
				return 0;
			cost = what->getThingTemplate()->calcCostToBuild( me );
			break;
		case GUI_COMMAND_PLAYER_UPGRADE:
		case GUI_COMMAND_OBJECT_UPGRADE:
		{
			const UpgradeTemplate *upgrade = what->getUpgradeTemplate();
			const Drawable *selected = TheInGameUI->getFirstSelectedDrawable();
			const Object *object = selected != nullptr ? selected->getObject() : nullptr;
			if( upgrade == nullptr || object == nullptr || me->hasUpgradeComplete( upgrade ) || me->hasUpgradeInProduction( upgrade ) || object->hasUpgrade( upgrade ) )
				return 0;
			for( ScienceType science : what->getScienceVec() )
				if( !me->hasScience( science ) )
					return 0;
			cost = upgrade->calcCostToBuild( me );
			break;
		}
		default:
			return 0;
	}
	return std::max( 0, cost - (Int)me->getMoney()->countMoney() );
}

void refuse( Int by, Int window )
{
	s_refused = { TRUE, by, window, timeGetTime() };
	if( TheEva != nullptr )
		TheEva->setShouldPlay( EVA_InsufficientFunds );
}

// 1 at first, 0 once it is over.
Real remaining( UnsignedInt when, UnsignedInt lasts ) { return std::max( 0.0f, 1.0f - (Real)( timeGetTime() - when ) / lasts ); }
Real refused() { return s_refused.is ? remaining( s_refused.when, REFUSED_FOR ) : 0.0f; }

void watchMoney( const Player *player )
{
	const Int has = player->getMoney()->countMoney();
	const UnsignedInt frame = TheGameLogic->getFrame(), now = timeGetTime();
	if( s_money.who != player || frame < s_money.frame ) // another match, or someone else watched
	{
		s_money = { player, has, 0, frame, 0 };
		s_refused.is = FALSE;
	}
	else if( has < s_money.had )
	{
		// (what goes in quick succession is added up)
		const Bool going = s_money.spent > 0 && now - s_money.when < SPENT_FOR / 2;
		s_money.spent = s_money.had - has + ( going ? s_money.spent : 0 );
		s_money.when = now;
	}
	s_money.had = has;
	s_money.frame = frame;
	if( ModernScreens::refusedMoney() ) // by the game itself: the money went while a building was being placed, say
		s_refused = { TRUE, 0, 0, now };
}

// ---- orders

// The player's own selection, changed the way a click on units does.
void selectOnly( const std::vector<ObjectID> &all )
{
	TheInGameUI->deselectAllDrawables();
	GameMessage *message = TheMessageStream->appendMessage( GameMessage::MSG_CREATE_SELECTED_GROUP );
	message->appendBooleanArgument( TRUE );
	for( ObjectID one : all )
		if( Object *object = TheGameLogic->findObjectByID( one ) )
			if( object->getDrawable() != nullptr )
			{
				message->appendObjectIDArgument( one );
				TheInGameUI->selectDrawable( object->getDrawable() );
			}
}

// ---- drawing

Color glass() { return fade( Paint::Ink, ModernScreens::option( ModernScreens::OPTION_DARKNESS ) / 100.0f ); }

void sheet( const Rect &r )
{
	solid( r );
	fill( r, glass(), 4 );
	outline( r, Paint::Line );
}

struct Tip
{
	Bool there = FALSE;
	Rect at;
	const CommandButton *command;
	UnicodeString title, cost, body;
};
Tip s_tip;

void tip( const Rect &at, const CommandButton *command )
{
	s_tip = Tip{ TRUE, at, command };
}

void tip( const Rect &at, const WideChar *title, const UnicodeString &body )
{
	s_tip = Tip{ TRUE, at, nullptr, UnicodeString( title ), UnicodeString::TheEmptyString, body };
}

// The original makes up what is said about a command, with what it costs and still needs.
void drawTip()
{
	static const CommandButton *s_about = nullptr;
	static UnsignedInt s_when = 0;
	if( !s_tip.there )
	{
		s_about = nullptr;
		return;
	}
	if( s_tip.command != nullptr )
	{
		if( s_about != s_tip.command || timeGetTime() - s_when > 500 )
		{
			s_about = s_tip.command;
			s_when = timeGetTime();
			const CommandButton *about = s_about;
			later( [about]() { TheControlBar->populateBuildTooltipLayout( about ); } );
		}
		const char *const layout = "ControlBarPopupDescription.wnd";
		s_tip.title = Gadgets::label( Gadgets::find( layout, "StaticTextName" ) );
		GameWindow *cost = Gadgets::find( layout, "StaticTextCost" );
		s_tip.cost = Gadgets::shown( cost ) ? Gadgets::label( cost ) : UnicodeString::TheEmptyString;
		s_tip.body = Gadgets::label( Gadgets::find( layout, "StaticTextDescription" ) );
	}
	if( s_tip.title.isEmpty() && s_tip.body.isEmpty() )
		return;
	const Real wide = 290;
	Rect r = { std::clamp( s_tip.at.x + s_tip.at.w * 0.5f - wide * 0.5f, EDGE, width() - EDGE - wide ), 0, wide, 0 };
	// Laid out once out of sight to learn how tall it gets.
	pushClip( Rect{ 0, 0, 0, 0 } );
	const Rect room = { 0, 0, wide - 24, 600 };
	const Real title = paragraph( room, s_tip.title, 18, Paint::Paper, FACE_TITLE );
	const Real body = s_tip.body.isEmpty() ? 0 : paragraph( room, s_tip.body, 14 );
	popClip();
	r.h = 20 + title + ( s_tip.cost.isEmpty() ? 0 : 20 ) + ( body > 0 ? body + 4 : 0 );
	const Real panel = height() - EDGE - SELECTION_TALL;
	r.y = ( s_tip.at.y > panel ? panel : s_tip.at.y ) - 6 - r.h; // not over the other buttons there
	if( s_tip.at.x >= s_bottomRight ) // beside the powers, which stand above each other
	{
		r.x = s_tip.at.x - 8 - wide;
		r.y = std::min( s_tip.at.y, height() - EDGE - r.h );
	}
	if( r.y < EDGE )
		r.y = std::min( s_tip.at.bottom() + 8, height() - EDGE - r.h );
	fill( r, Paint::Ink, 4 );
	outline( r, Paint::LineStrong );
	r = r.inset( 12, 10 );
	paragraph( r.cutTop( title ), s_tip.title, 18, Paint::Paper, FACE_TITLE );
	if( !s_tip.cost.isEmpty() )
		text( r.cutTop( 20 ), s_tip.cost, 15, Paint::Warn, FACE_STRONG );
	if( body > 0 )
	{
		r.cutTop( 4 );
		paragraph( r, s_tip.body, 14, Paint::Soft );
	}
}

void icon( const Rect &r, const Image *image, Bool can )
{
	fill( r, Paint::Card, 3 );
	if( image == nullptr || r.h <= 0 )
		return;
	// It fills the place in its own proportions; what sticks out is cut off.
	const Real shape = (Real)std::max( 1, image->getImageWidth() ) / std::max( 1, image->getImageHeight() );
	Rect whole = r;
	if( shape > r.w / r.h )
		whole.w = r.h * shape;
	else
		whole.h = r.w / shape;
	whole.x -= ( whole.w - r.w ) * 0.5f;
	whole.y -= ( whole.h - r.h ) * 0.5f;
	pushClip( r );
	picture( whole, image, can ? 1.0f : 0.35f );
	popClip();
}

void clock( const Rect &r, UnsignedByte kind, Int percent, Color color )
{
	const Real p = pixels();
	const Int x = REAL_TO_INT( r.x * p ), y = REAL_TO_INT( r.y * p ), w = REAL_TO_INT( r.w * p ), h = REAL_TO_INT( r.h * p );
	if( kind == NORMAL_CLOCK )
		TheDisplay->drawRectClock( x, y, w, h, percent, color );
	else if( kind == INVERSE_CLOCK )
		TheDisplay->drawRemainingRectClock( x, y, w, h, percent, color );
}

void badge( const Rect &corner, const UnicodeString &what, Color color, Color ink )
{
	const Rect r = { corner.x, corner.y, std::max( 15.0f, textWidth( what, 11, FACE_STRONG ) + 7 ), 15 };
	fill( r, color, 3 );
	text( r, what, 11, ink, FACE_STRONG, ALIGN_CENTRE );
}

// GeneralsX @feature Jarrod Strachan 23/12/2026 The letters in the original names of the buttons are other ones for every
// building. So here the place of a button decides its key: two rows of the keyboard for the two rows
// of buttons, for buildings and for the units that build them. The orders of other units keep their
// letters, which are the same for all of them.
const KeyDefType KEYS[ MAX_COMMANDS_PER_SET ] = { KEY_Q, KEY_A, KEY_W, KEY_S, KEY_E, KEY_D, KEY_R, KEY_F, KEY_T, KEY_G, KEY_Y, KEY_H, KEY_U, KEY_J, KEY_I, KEY_K, KEY_O, KEY_L };

Bool keysByPlace()
{
	const DrawableList *all = TheInGameUI->getAllSelectedDrawables();
	for( const Drawable *drawable : *all )
	{
		const Object *object = drawable->getObject();
		if( object == nullptr || ( !object->isKindOf( KINDOF_STRUCTURE ) && !object->isKindOf( KINDOF_DOZER ) ) )
			return FALSE;
	}
	return !all->empty() && Gadgets::shown( TheControlBar->getContextParent( CP_COMMAND ) );
}

// KEY_NONE: it has none. Selling is for the mouse alone, as in the original.
KeyDefType keyOf( GameWindow *window )
{
	const CommandButton *what = (const CommandButton *)GadgetButtonGetData( window );
	if( what == nullptr || what->getCommandType() == GUI_COMMAND_SELL || !Gadgets::shown( window ) || !keysByPlace() )
		return KEY_NONE;
	for( Int i = 0; i < MAX_COMMANDS_PER_SET; ++i )
		if( TheControlBar->getCommandWindow( i ) == window )
			return KEYS[ i ];
	return KEY_NONE;
}

Bool keyed( GameWindow *window )
{
	if( !keysByPlace() )
		return FALSE;
	for( Int i = 0; i < MAX_COMMANDS_PER_SET; ++i )
		if( TheControlBar->getCommandWindow( i ) == window )
			return TRUE;
	return FALSE;
}

Bool key( UnsignedByte which )
{
	for( Int i = 0; i < MAX_COMMANDS_PER_SET; ++i )
	{
		GameWindow *window = TheControlBar->getCommandWindow( i );
		if( window == nullptr || KEYS[ i ] != which || keyOf( window ) != which )
			continue;
		if( Gadgets::usable( window ) )
		{
			const Int id = window->winGetWindowId();
			later( [id]() {
				if( GameWindow *found = TheWindowManager->winGetWindowFromId( nullptr, id ) )
					Gadgets::press( found );
			} );
		}
		else if( const Int by = missingFor( (const CommandButton *)GadgetButtonGetData( window ) ) )
			refuse( by, window->winGetWindowId() );
		return TRUE;
	}
	return FALSE;
}

// What to press for a button; empty: nothing.
UnicodeString keyName( GameWindow *window, const CommandButton *what )
{
	UnicodeString letter;
	if( keyed( window ) )
	{
		const KeyDefType place = keyOf( window );
		if( place != KEY_NONE ) // as this keyboard has it there
			letter.format( L"%c", towupper( TheKeyboard->getPrintableKey( place, 0 ) ) );
		return letter;
	}
	const AsciiString own = TheHotKeyManager->searchHotKey( what->getTextLabel() );
	if( own.isEmpty() )
		return letter;
	// The key of a power may be that of a building's button just now.
	for( Int i = 0; i < MAX_COMMANDS_PER_SET; ++i )
		if( GameWindow *other = TheControlBar->getCommandWindow( i ) )
			if( keyOf( other ) != KEY_NONE && towupper( TheKeyboard->getPrintableKey( keyOf( other ), 0 ) ) == towupper( own.getCharAt( 0 ) ) )
				return letter;
	letter.format( L"%c", towupper( own.getCharAt( 0 ) ) );
	return letter;
}

// GeneralsX @feature Jarrod Strachan 24/12/2026 What a button makes or does is written on it: two tanks can look
// alike at this size. A thing by its own name, for the original's label says "Construct" as well.
UnicodeString nameOf( const CommandButton *what )
{
	const GUICommandType kind = what->getCommandType();
	const ThingTemplate *thing = what->getThingTemplate();
	if( thing != nullptr && ( kind == GUI_COMMAND_UNIT_BUILD || kind == GUI_COMMAND_DOZER_CONSTRUCT ) )
		return thing->getDisplayName();
	const UpgradeTemplate *upgrade = what->getUpgradeTemplate();
	const Bool buys = upgrade != nullptr && ( kind == GUI_COMMAND_PLAYER_UPGRADE || kind == GUI_COMMAND_OBJECT_UPGRADE ) && upgrade->getDisplayNameLabel().isNotEmpty();
	const AsciiString &label = buys ? upgrade->getDisplayNameLabel() : what->getTextLabel();
	UnicodeString clean, full;
	if( kind == GUI_COMMAND_PURCHASE_SCIENCE && !what->getScienceVec().empty() )
	{
		// GeneralsX @bugfix Jarrod Strachan 24/12/2026 Few of the general's powers have a label for their button, but
		// each has a name of its own. One bought in steps is one button: the step to buy next, as its description has it.
		const Player *player = ThePlayerList->getLocalPlayer();
		ScienceType next = what->getScienceVec()[ 0 ];
		for( const ScienceType step : what->getScienceVec() )
		{
			next = step;
			if( player == nullptr || !player->hasScience( step ) )
				break;
		}
		UnicodeString about;
		TheScienceStore->getNameAndDescription( next, full, about );
	}
	if( full.isEmpty() )
	{
		if( label.isEmpty() )
			return clean;
		full = TheGameText->fetch( label );
	}
	for( Int i = 0; i < full.getLength(); ++i )
		if( full.getCharAt( i ) != L'&' )
			clean.concat( full.getCharAt( i ) );
	return clean;
}

// The largest size, down to a least one, at which every line fits the width.
Real sizeToFit( const std::vector<UnicodeString> &lines, Real width, Real most, Real least )
{
	Real size = most;
	for( const UnicodeString &line : lines )
		while( size > least && textWidth( line, size, FACE_TITLE ) > width )
			size -= 0.5f;
	return size;
}

// A long name goes on two lines, broken at the space that leaves them most alike.
std::vector<UnicodeString> inTwo( const UnicodeString &name )
{
	Int best = -1;
	for( Int i = 1; i < name.getLength() - 1; ++i )
		if( name.getCharAt( i ) == L' ' && ( best < 0 || std::abs( 2 * i - name.getLength() ) < std::abs( 2 * best - name.getLength() ) ) )
			best = i;
	if( best < 0 )
		return { name };
	UnicodeString first, second;
	for( Int i = 0; i < name.getLength(); ++i )
		if( i != best )
			( i < best ? first : second ).concat( name.getCharAt( i ) );
	return { first, second };
}

void nameBand( const Rect &r, const UnicodeString &name, Bool can )
{
	if( name.isEmpty() )
		return;
	const Real room = r.w - 3;
	std::vector<UnicodeString> lines = { name };
	if( textWidth( name, 11, FACE_TITLE ) > room )
		lines = inTwo( name );
	const Real size = lines.size() > 1 ? sizeToFit( lines, room, 11.5f, 9 ) : sizeToFit( lines, room, 13, 9 );
	const Real each = lines.size() > 1 ? 11.0f : 14.0f, tall = each * lines.size() + 3; // (3: clear of the frame of one that is picked)
	fill( { r.x, r.bottom() - tall, r.w, tall }, fade( Paint::Ink, 0.84f ) );
	for( size_t i = 0; i < lines.size(); ++i )
		text( { r.x + 1.5f, r.bottom() - tall + each * i, room, each }, lines[ i ], size, can ? Paint::Paper : Paint::Soft, FACE_TITLE, ALIGN_CENTRE );
}

// What a factory is making and what waits, in the order of the original's queue buttons.
std::vector<UnicodeString> namesInQueue( Object *factory )
{
	std::vector<UnicodeString> names;
	const ProductionUpdateInterface *line = factory != nullptr ? factory->getProductionUpdateInterface() : nullptr;
	if( line == nullptr )
		return names;
	for( const ProductionEntry *one = line->firstProduction(); one != nullptr; one = line->nextProduction( one ) )
	{
		// GeneralsX @bugfix Jarrod Strachan 24/12/2026 The two share their memory: only the type says which it is.
		// An upgrade taken for a unit crashed the game when its building was selected.
		const ThingTemplate *thing = one->getProductionType() == PRODUCTION_UNIT ? one->getProductionObject() : nullptr;
		const UpgradeTemplate *upgrade = one->getProductionType() == PRODUCTION_UPGRADE ? one->getProductionUpgrade() : nullptr;
		names.push_back( thing != nullptr ? thing->getDisplayName() : upgrade != nullptr && upgrade->getDisplayNameLabel().isNotEmpty() ? TheGameText->fetch( upgrade->getDisplayNameLabel() ) : UnicodeString::TheEmptyString );
	}
	return names;
}

// One of the original's command buttons, or a place in the queue of what a factory makes; that one
// comes with the name of what is being made.
void command( const Rect &r, GameWindow *window, Bool queued = FALSE, const UnicodeString &making = UnicodeString::TheEmptyString )
{
	const CommandButton *what = (const CommandButton *)GadgetButtonGetData( window );
	PushButtonData *data = (PushButtonData *)window->winGetUserData();
	const Bool can = Gadgets::usable( window );
	const Bool selling = what != nullptr && what->getCommandType() == GUI_COMMAND_SELL;
	const Bool asked = selling && timeGetTime() - s_sellAsked < 3000;
	const Int missing = can || queued ? 0 : missingFor( what );
	const Press p = touch( "command" + std::to_string( window->winGetWindowId() ), r, can || missing > 0 );
	const Bool tried = s_refused.window == window->winGetWindowId() && refused() > 0.4f; // and could not be paid
	const Image *image = window->winGetEnabledImage( 0 );
	icon( r, image ? image : what ? what->getButtonImage() : nullptr, can );
	if( data != nullptr )
	{
		if( data->overlayImage != nullptr )
			picture( r, data->overlayImage );
		clock( r, data->drawClock, data->percentClock, data->colorClock );
		data->drawClock = NO_CLOCK; // it is set anew every frame, as for the original drawing
	}
	if( what != nullptr && !asked )
		nameBand( r, queued ? making : nameOf( what ), can );
	const Bool waiting = what != nullptr && TheInGameUI->getGUICommand() == what;
	const Bool flash = BitIsSet( window->winGetStatus(), WIN_STATUS_FLASHING );
	outline( r, asked || waiting || flash || tried ? Paint::Accent : p.hot && can ? Paint::Paper : Paint::LineStrong, asked || waiting || flash || tried ? 3.0f : 1.0f );
	if( asked )
	{
		fill( Rect{ r.x, r.bottom() - 16, r.w, 16 }, Paint::Accent );
		text( Rect{ r.x, r.bottom() - 16, r.w, 16 }, UnicodeString( L"Sure?" ), 12, Paint::Ink, FACE_STRONG, ALIGN_CENTRE );
	}
	else if( what != nullptr && !queued && TheHotKeyManager != nullptr )
	{
		const UnicodeString letter = keyName( window, what );
		if( !letter.isEmpty() )
			badge( Rect{ r.x + 2, r.y + 2, 0, 0 }, letter, fade( Paint::Ink, 0.8f ), can ? Paint::Paper : Paint::Soft );
	}
	if( r.has( mouseX(), mouseY() ) && what != nullptr )
	{
		if( queued )
			tip( r, L"Being built", UnicodeString( L"Click to stop it and get the money back." ) );
		else
			tip( r, what );
	}
	const Int id = window->winGetWindowId();
	if( p.left && missing > 0 )
		refuse( missing, id );
	if( p.left && can )
	{
		if( selling && !asked )
		{
			s_sellAsked = timeGetTime();
			return;
		}
		s_sellAsked = 0;
		const Int times = p.shift && what != nullptr && what->getCommandType() == GUI_COMMAND_UNIT_BUILD ? 5 : 1;
		later( [id, times]() {
			for( Int i = 0; i < times; ++i )
				if( GameWindow *found = TheWindowManager->winGetWindowFromId( nullptr, id ) )
					Gadgets::press( found );
		} );
	}
}

// ---- top bar

UnicodeString clockTime()
{
	const UnsignedInt seconds = TheGameLogic->getFrame() / LOGICFRAMES_PER_SECOND;
	UnicodeString made;
	if( seconds >= 3600 )
		made.format( L"%d:%02d:%02d", seconds / 3600, seconds / 60 % 60, seconds % 60 );
	else
		made.format( L"%d:%02d", seconds / 60, seconds % 60 );
	return made;
}

struct Figure
{
	const WideChar *what;
	UnicodeString value;
	Color color;
	UnicodeString more;
	const WideChar *after = L""; // small, behind the value

	Real label() const { return what[ 0 ] == 0 ? 0 : textWidth( UnicodeString( what ), 13 ) + 6; }
	Real tail() const { return after[ 0 ] == 0 ? 0 : textWidth( UnicodeString( after ), 13 ) + 5; }
	Real wide() const { return label() + textWidth( value, 17, FACE_STRONG ) + 4 + tail(); }
};

// The money lights up when some is spent, with how much below it, and shakes in red when it is too little.
void showMoney( Rect at, const Figure &figure )
{
	const Real lacking = refused(), spent = s_money.spent > 0 ? remaining( s_money.when, SPENT_FOR ) : 0.0f;
	if( lacking > 0 )
		at.x += sinf( ( 1.0f - lacking ) * 60.0f ) * 5.0f * std::max( 0.0f, lacking * 2.0f - 1.0f );
	const Bool bad = lacking > 0;
	const Real strength = std::min( 1.0f, ( bad ? lacking : spent ) * 1.6f );
	const Color light = bad ? Paint::Accent : Paint::Warn;
	if( strength > 0 )
		fill( Rect{ at.x - 6, at.y + 3, at.w + 10, at.h - 6 }, fade( light, strength * ( bad ? 0.85f : 0.3f ) ), 4 );
	text( at.cutLeft( figure.label() ), UnicodeString( figure.what ), 13, bad ? Paint::Paper : Paint::Soft );
	text( at, figure.value, 17, !bad && strength > 0.35f ? Paint::Warn : Paint::Paper, FACE_STRONG );
	if( strength <= 0 || ( bad && s_refused.by == 0 ) )
		return;
	UnicodeString says;
	says.format( bad ? L"$%d short" : L"-$%d", bad ? s_refused.by : s_money.spent );
	const Rect under = { EDGE, EDGE + TOP + 4, textWidth( says, 17, FACE_STRONG ) + 20, 24 };
	fill( under, fade( Paint::Ink, 0.85f * strength ), 4 );
	text( under, says, 17, fade( bad ? Paint::Alarm : Paint::Warn, strength ), FACE_STRONG, ALIGN_CENTRE );
}

// At the pointer, where one is looking.
void sayRefused()
{
	const Real strength = std::min( 1.0f, refused() * 2.5f );
	if( strength <= 0 )
		return;
	UnicodeString says( L"Not enough money" );
	if( s_refused.by > 0 )
		says.format( L"Not enough money: $%d short", s_refused.by );
	const ICoord2D &pointer = TheMouse->getMouseStatus()->pos;
	const Real wide = textWidth( says, 16, FACE_STRONG ) + 24, tall = 28;
	const Rect r = { std::clamp( pointer.x / pixels() - wide * 0.5f, EDGE, width() - EDGE - wide ), std::max( EDGE + TOP + 34, pointer.y / pixels() - 20 - tall ), wide, tall };
	fill( r, fade( Paint::Accent, strength ), 4 );
	text( r, says, 16, fade( Paint::Ink, strength ), FACE_STRONG, ALIGN_CENTRE );
}

// What one has at the left, the buttons at the right, and the battlefield between them.
void topBar( const Player *player, Bool playing )
{
	std::vector<Figure> figures;
	const Real between = 14;
	if( player->getMoney() != nullptr && !player->isPlayerObserver() )
	{
		watchMoney( player );
		UnicodeString value, more;
		value.format( L"$%d", player->getMoney()->countMoney() );
		figures.push_back( { L"Money", value, Paint::Paper, UnicodeString::TheEmptyString } );
		value.format( L"+$%d", player->getMoney()->getCashPerMinute() );
		figures.push_back( { L"", value, Paint::Good, UnicodeString( L"What you earned in the last minute." ), L"per minute" } );
		const Energy *energy = player->getEnergy();
		value.format( L"%d of %d", energy->getConsumption(), energy->getProduction() );
		const Bool dark = !energy->hasSufficientPower();
		more = dark ? UnicodeString( L"Too little power: defences are off and building takes longer. Build another power plant." ) : UnicodeString( L"What your base uses, of what your power plants make." );
		figures.push_back( { L"Power", value, dark ? Paint::Alarm : Paint::Paper, more } );
		const Int from = player->getSkillPointsLevelDown(), to = player->getSkillPointsLevelUp();
		more.format( L"%d of %d experience to the next rank, which brings points to spend on powers.", player->getSkillPoints() - from, std::max( 0, to - from ) );
		figures.push_back( { L"General Rank", number( player->getRankLevel() ), Paint::Paper, more } );
	}
	figures.push_back( { L"Time", clockTime(), Paint::Paper, UnicodeString::TheEmptyString } );
	Real wide = 20 - between;
	for( const Figure &figure : figures )
		wide += figure.wide() + between;
	Rect left = { EDGE, EDGE, wide, TOP };
	sheet( left );
	ModernScreens::setBarEnd( left.right() );
	const Bool money = figures.size() > 1;
	left = left.inset( 10, 0 );
	for( const Figure &figure : figures )
	{
		Rect at = left.cutLeft( figure.wide(), between );
		if( at.has( mouseX(), mouseY() ) && !figure.more.isEmpty() )
			tip( at, figure.what[ 0 ] != 0 ? figure.what : L"Income", figure.more );
		if( money && &figure == &figures.front() )
		{
			showMoney( at, figure );
			continue;
		}
		text( at.cutLeft( figure.label() ), UnicodeString( figure.what ), 13, Paint::Soft );
		if( figure.after[ 0 ] != 0 )
			text( at.cutRight( figure.tail() ), UnicodeString( figure.after ), 13, Paint::Soft );
		text( at, figure.value, 17, figure.color, FACE_STRONG );
	}

	Rect right = { EDGE, EDGE, width() - 2 * EDGE, TOP };
	const auto small = [&]( const char *name, const UnicodeString &says, ButtonLook look = BUTTON_PLAIN ) {
		if( !Gadgets::shown( control( name ) ) )
			return;
		const Rect at = right.cutRight( textWidth( says, 15, FACE_STRONG ) + 28, 4 );
		solid( at );
		fill( at, glass(), 4 );
		Gadgets::button( at, control( name ), says, look, 15 );
	};
	small( "ButtonOptions", UnicodeString( L"Menu" ) );
	small( "PopupCommunicator", UnicodeString( L"Players" ) );
	if( playing )
	{
		const Int points = player->getSciencePurchasePoints();
		UnicodeString says( L"Powers" );
		if( points > 0 )
			says.format( L"Powers: %d to spend", points );
		small( "ButtonGeneral", says, points > 0 ? BUTTON_ACCENT : BUTTON_PLAIN );
	}
}

// ---- map

Real mapWide() { return 140 + ModernScreens::option( ModernScreens::OPTION_MAP ) * 1.2f; }

struct Moved
{
	Int id = 0;
	ICoord2D at, size;
	Bool is = FALSE;
};
Moved s_moved;

// The original's radar window goes where the new map is, so that what it does with clicks fits.
void moveRadar( const Rect &r )
{
	GameWindow *radar = control( "LeftHUD" );
	if( radar == nullptr )
		return;
	if( !s_moved.is )
	{
		s_moved.is = TRUE;
		s_moved.id = radar->winGetWindowId();
		radar->winGetPosition( &s_moved.at.x, &s_moved.at.y );
		radar->winGetSize( &s_moved.size.x, &s_moved.size.y );
	}
	ICoord2D above = { 0, 0 }, now, size;
	if( radar->winGetParent() != nullptr )
		radar->winGetParent()->winGetScreenPosition( &above.x, &above.y );
	const Real p = pixels();
	const ICoord2D want = { REAL_TO_INT( r.x * p ) - above.x, REAL_TO_INT( r.y * p ) - above.y };
	const ICoord2D wide = { REAL_TO_INT( r.w * p ), REAL_TO_INT( r.h * p ) };
	radar->winGetPosition( &now.x, &now.y );
	radar->winGetSize( &size.x, &size.y );
	if( now.x != want.x || now.y != want.y )
		radar->winSetPosition( want.x, want.y );
	if( size.x != wide.x || size.y != wide.y )
		radar->winSetSize( wide.x, wide.y );
}

Rect s_map; // where the pointer goes to the radar

void map( Bool multiplayer, Bool playing )
{
	const Real wide = mapWide();
	Rect r = { EDGE, height() - EDGE - wide, wide, wide };
	sheet( r );
	s_map = r.inset( 4 );
	fill( s_map, Paint::Ink );
	moveRadar( s_map );
	if( GameWindow *radar = control( "LeftHUD" ) )
		if( radar->winGetDrawFunc() != nullptr )
			radar->winGetDrawFunc()( radar, radar->winGetInstanceData() );
	Rect above = { r.x, r.y - 30, r.w, 24 };
	const auto place = [&above]( const UnicodeString &says ) {
		const Rect at = above.cutLeft( textWidth( says, 14, FACE_STRONG ) + 20, 6 );
		solid( at );
		fill( at, glass(), 4 );
		return at;
	};
	const Int workers = playing ? TheInGameUI->countIdleWorkers() : 0;
	if( workers > 0 )
	{
		UnicodeString says;
		says.format( workers == 1 ? L"%d idle builder" : L"%d idle builders", workers );
		if( button( "idle/workers", place( says ), says, BUTTON_PLAIN, TRUE, 14 ).left )
			later( []() {
				if( TheInGameUI->countIdleWorkers() > 0 )
					TheInGameUI->selectNextIdleWorker();
			} );
	}
	if( multiplayer && Gadgets::shown( control( "ButtonPlaceBeacon" ) ) )
	{
		const UnicodeString says( L"Beacon" );
		Gadgets::button( place( says ), control( "ButtonPlaceBeacon" ), says, BUTTON_PLAIN, 14 );
	}
}

// ---- what is selected

struct Kind
{
	const ThingTemplate *thing;
	std::vector<ObjectID> all;
	Real health = 0;
};

// An enemy in disguise is what it looks like: nothing here may give it away.
const ThingTemplate *seenAs( const Drawable *drawable )
{
	return drawable->getStealthLook() == STEALTHLOOK_DISGUISED_ENEMY ? drawable->getTemplate() : drawable->getObject()->getTemplate();
}

std::vector<Kind> kindsSelected()
{
	std::vector<Kind> kinds;
	for( const Drawable *drawable : *TheInGameUI->getAllSelectedDrawables() )
	{
		const Object *object = drawable->getObject();
		if( object == nullptr )
			continue;
		const ThingTemplate *thing = seenAs( drawable );
		auto kind = std::find_if( kinds.begin(), kinds.end(), [thing]( const Kind &one ) { return one.thing == thing; } );
		if( kind == kinds.end() )
			kind = kinds.insert( kinds.end(), Kind{ thing } );
		kind->all.push_back( object->getID() );
		const BodyModuleInterface *body = object->getBodyModule();
		if( body != nullptr && body->getMaxHealth() > 0 )
			kind->health += body->getHealth() / body->getMaxHealth();
	}
	return kinds;
}

Color healthColor( Real part ) { return part > 0.6f ? Paint::Good : part > 0.3f ? Paint::Warn : Paint::Alarm; }

void aboutSelection( Rect r, const std::vector<Kind> &kinds )
{
	if( kinds.size() == 1 && kinds[ 0 ].all.size() == 1 )
	{
		const Object *object = TheGameLogic->findObjectByID( kinds[ 0 ].all[ 0 ] );
		if( object == nullptr )
			return;
		// The original decides whose picture may be shown, and whether one may be at all.
		GameWindow *cameo = control( "CameoWindow" );
		const Image *image = cameo != nullptr && BitIsSet( cameo->winGetStatus(), WIN_STATUS_IMAGE ) ? cameo->winGetEnabledImage( 0 ) : nullptr;
		const Rect face = r.cutLeft( r.h, 10 );
		icon( face, image, TRUE );
		if( const Image *rank = ControlBar::getVeterancyImage( object ) )
			picture( Rect{ face.right() - 26, face.bottom() - 26, 24, 24 }, rank );
		r.cutTop( paragraph( r, kinds[ 0 ].thing->getDisplayName(), 17, Paint::Paper, FACE_TITLE ) + 3 );
		const BodyModuleInterface *body = object->getBodyModule();
		if( body != nullptr && body->getMaxHealth() > 0 && object->isLocallyControlled() )
		{
			const Real part = body->getHealth() / body->getMaxHealth();
			UnicodeString line;
			line.format( L"%d of %d", REAL_TO_INT( body->getHealth() + 0.5f ), REAL_TO_INT( body->getMaxHealth() + 0.5f ) );
			bar( r.cutTop( 5, 2 ), part, healthColor( part ) );
			text( r.cutTop( 16, 2 ), line, 12, Paint::Soft );
		}
		Rect small = r.cutTop( 20 );
		for( Int i = 1; i <= 5; ++i )
		{
			GameWindow *upgrade = Gadgets::find( BAR, "UnitUpgrade", i );
			if( Gadgets::shown( upgrade ) && upgrade->winGetEnabledImage( 0 ) != nullptr )
				icon( small.cutLeft( 25, 4 ), upgrade->winGetEnabledImage( 0 ), Gadgets::usable( upgrade ) );
		}
		return;
	}
	Int count = 0;
	for( const Kind &kind : kinds )
		count += (Int)kind.all.size();
	UnicodeString says;
	says.format( L"%d selected", count );
	text( r.cutTop( 18, 2 ), says, 15, Paint::Paper, FACE_TITLE );
	const Int across = std::max( 1, REAL_TO_INT( ( r.w + 4 ) / 47 ) );
	for( Int i = 0; i < (Int)kinds.size() && i < across * 2; ++i )
	{
		const Kind &kind = kinds[ i ];
		const Rect cell = { r.x + ( i % across ) * 47, r.y + ( i / across ) * 37, 43, 34 };
		const Press p = touch( "kind" + std::to_string( i ), cell );
		icon( cell, kind.thing->getButtonImage(), TRUE );
		bar( Rect{ cell.x, cell.bottom() - 3, cell.w, 3 }, kind.health / kind.all.size(), healthColor( kind.health / kind.all.size() ) );
		badge( Rect{ cell.x + 2, cell.y + 2, 0, 0 }, number( (Int)kind.all.size() ), fade( Paint::Ink, 0.8f ), Paint::Paper );
		if( p.hot )
		{
			outline( cell, Paint::Paper );
			tip( cell, kind.thing->getDisplayName().str(), UnicodeString( L"Click to select only these. Right-click to leave them out." ) );
		}
		if( p.left )
			later( [all = kind.all]() { selectOnly( all ); } );
		if( p.right )
		{
			std::vector<ObjectID> rest;
			for( const Kind &other : kinds )
				if( &other != &kind )
					rest.insert( rest.end(), other.all.begin(), other.all.end() );
			if( !rest.empty() )
				later( [rest]() { selectOnly( rest ); } );
		}
	}
}

void observing( Rect r )
{
	if( Gadgets::shown( TheControlBar->getContextParent( CP_OBSERVER_LIST ) ) )
	{
		text( r.cutTop( 20, 6 ), UnicodeString( L"Watch a player" ), 16, Paint::Paper, FACE_TITLE );
		Int at = 0;
		for( Int i = 0; i < MAX_SLOTS; ++i )
		{
			GameWindow *pick = Gadgets::find( BAR, "ButtonPlayer", i );
			if( !Gadgets::shown( pick ) )
				continue;
			Gadgets::button( r.row( at / 4, 2, 5 ).column( at % 4, 4, 5 ), pick, Gadgets::label( Gadgets::find( BAR, "StaticTextPlayer", i ) ), BUTTON_PLAIN, 14 );
			++at;
		}
		return;
	}
	Gadgets::button( r.cutRight( 100, 12 ).cutTop( 30 ), control( "ButtonCancel" ), UnicodeString( L"All players" ), BUTTON_PLAIN, 14 );
	text( r.cutTop( 24, 6 ), Gadgets::label( control( "StaticTextPlayerName" ) ), 18, Paint::Paper, FACE_TITLE );
	static const struct { const char *name; const WideChar *says; } figures[] = { { "StaticTextNumberOfUnits", L"Units" },
		{ "StaticTextNumberOfBuildings", L"Buildings" }, { "StaticTextNumberOfUnitsKilled", L"Destroyed" }, { "StaticTextNumberOfUnitsLost", L"Lost" } };
	for( Int i = 0; i < 4; ++i )
	{
		Rect cell = r.column( i, 4, 10 );
		text( cell.cutTop( 18 ), UnicodeString( figures[ i ].says ), 13, Paint::Soft );
		text( cell.cutTop( 26 ), Gadgets::label( control( figures[ i ].name ) ), 20, Paint::Paper, FACE_STRONG );
	}
}

void selected( Bool playing )
{
	const Real room = s_bottomRight - s_bottomLeft;
	Rect r = { s_bottomLeft, height() - EDGE - SELECTION_TALL, room, SELECTION_TALL };
	if( TheControlBar->isObserverControlBarOn() )
	{
		r.w = std::min( r.w, 500.0f );
		sheet( r );
		observing( r.inset( 12, 10 ) );
		return;
	}
	const std::vector<Kind> kinds = kindsSelected();
	if( kinds.empty() || !playing )
		return;
	std::vector<std::pair<GameWindow *, Int>> commands;
	Int columns = 0;
	if( Gadgets::shown( TheControlBar->getContextParent( CP_COMMAND ) ) )
		for( Int i = 0; i < MAX_COMMANDS_PER_SET; ++i )
		{
			GameWindow *window = TheControlBar->getCommandWindow( i );
			if( !Gadgets::shown( window ) || GadgetButtonGetData( window ) == nullptr )
				continue;
			// Two rows, filled column by column as in the original.
			columns = std::max( columns, i / 2 + 1 );
			commands.emplace_back( window, i );
		}
	// What the selected factory is making, and what waits for its turn.
	std::vector<std::pair<GameWindow *, Int>> queue;
	std::vector<UnicodeString> queueNames;
	if( Gadgets::shown( TheControlBar->getContextParent( CP_BUILD_QUEUE ) ) )
	{
		queueNames = namesInQueue( TheGameLogic->findObjectByID( kinds[ 0 ].all[ 0 ] ) );
		for( Int i = 1; i <= MAX_BUILD_QUEUE_BUTTONS; ++i )
		{
			AsciiString name;
			name.format( "ButtonQueue%02d", i );
			GameWindow *window = control( name.str() );
			if( Gadgets::shown( window ) && Gadgets::usable( window ) )
				queue.emplace_back( window, i - 1 );
		}
	}
	const Int queued = ( (Int)queue.size() + 1 ) / 2;
	const Real pad = 10, gap = 4, about = kinds.size() > 1 || kinds[ 0 ].all.size() > 1 ? 188 : 252;
	const Real shrink = columns > 0 ? std::min( 1.0f, ( room - 2 * pad - about - 24 ) / ( ( columns + queued ) * ( CELL_WIDE + gap ) ) ) : 1;
	const Real cellWide = CELL_WIDE * shrink, cellTall = CELL_TALL * shrink;
	const Bool construction = Gadgets::shown( TheControlBar->getContextParent( CP_UNDER_CONSTRUCTION ) );
	const Bool timer = Gadgets::shown( TheControlBar->getContextParent( CP_OCL_TIMER ) );
	const Bool beacon = Gadgets::shown( TheControlBar->getContextParent( CP_BEACON ) );
	const Real making = queued > 0 ? 12 + queued * ( cellWide + gap ) - gap : 0;
	const Real extra = columns > 0 ? 12 + columns * ( cellWide + gap ) - gap + making : construction || timer || beacon ? 232 : 0;
	r.w = std::min( room, 2 * pad + about + extra );
	sheet( r );
	r = r.inset( pad );
	aboutSelection( r.cutLeft( about, 12 ), kinds );
	const auto cell = [&]( Real x, Int i ) { return Rect{ x + i / 2 * ( cellWide + gap ), r.y + i % 2 * ( cellTall + gap ), cellWide, cellTall }; };
	for( const std::pair<GameWindow *, Int> &one : commands )
		command( cell( r.x, one.second ), one.first );
	if( columns > 0 && queued > 0 )
	{
		const Real x = r.x + columns * ( cellWide + gap ) - gap + 12;
		fill( Rect{ x - 6.5f, r.y, 1, r.h }, Paint::LineStrong );
		for( Int i = 0; i < (Int)queue.size(); ++i )
			command( cell( x, i ), queue[ i ].first, TRUE, queue[ i ].second < (Int)queueNames.size() ? queueNames[ queue[ i ].second ] : UnicodeString::TheEmptyString );
	}
	if( construction )
	{
		paragraph( r.cutTop( 50 ), Gadgets::label( control( "UnderConstructionDesc" ) ), 14 );
		Gadgets::button( r.cutTop( 32 ), control( "ButtonCancelConstruction" ), UnicodeString( L"Stop building it" ), BUTTON_PLAIN, 15 );
	}
	else if( timer )
	{
		paragraph( r.cutTop( 36 ), Gadgets::label( control( "OCLTimerStaticText" ) ), 14 );
		if( GameWindow *progress = control( "OCLTimerProgressBar" ) )
			bar( r.cutTop( 5, 6 ), (Int)(intptr_t)progress->winGetUserData() / 100.0f, Paint::Info );
		if( Gadgets::shown( control( "OCLTimerSellButton" ) ) )
			command( Rect{ r.x, r.y, CELL_WIDE, CELL_TALL }, control( "OCLTimerSellButton" ) );
	}
	else if( beacon )
	{
		text( r.cutTop( 18, 2 ), UnicodeString( L"What it says to your allies" ), 13, Paint::Soft );
		Gadgets::entry( r.cutTop( 34, 6 ), control( "EditBeaconText" ), UnicodeString( L"A few words" ) );
		Gadgets::button( r.cutTop( 30 ), control( "ButtonDeleteBeacon" ), UnicodeString( L"Remove beacon" ), BUTTON_PLAIN, 15 );
	}
}

void groups()
{
	Player *player = ThePlayerList->getLocalPlayer();
	Real x = s_bottomLeft;
	const Real y = height() - EDGE - SELECTION_TALL - 6 - 30;
	for( Int at = 1; at <= NUM_HOTKEY_SQUADS; ++at )
	{
		const Int i = at % NUM_HOTKEY_SQUADS; // 0 is the last key of the row
		Squad *squad = player->getHotkeySquad( i );
		if( squad == nullptr )
			continue;
		const VecObjectPtr &all = squad->getLiveObjects();
		if( all.empty() )
			continue;
		const Rect card = { x, y, 62, 30 };
		if( card.right() > s_bottomRight )
			break;
		x += 66;
		const Press p = touch( "group" + std::to_string( i ), card );
		fill( card, glass(), 4 );
		outline( card, p.hot ? Paint::Paper : Paint::LineStrong );
		Rect in = card.inset( 3 );
		icon( in.cutLeft( 30, 5 ), all[ 0 ]->getTemplate()->getButtonImage(), TRUE );
		badge( Rect{ card.x + 1, card.y + 1, 0, 0 }, number( i ), Paint::Paper, Paint::Ink );
		text( in, number( (Int)all.size() ), 15, Paint::Paper, FACE_STRONG );
		if( p.hot )
			tip( card, L"Control group", UnicodeString( L"Click to select it, right-click to look at it. Ctrl and a number makes one." ) );
		if( p.left )
			later( [i]() { TheMessageStream->appendMessage( (GameMessage::Type)( GameMessage::MSG_META_SELECT_TEAM0 + i ) ); } );
		if( p.right )
			later( [i]() { TheMessageStream->appendMessage( (GameMessage::Type)( GameMessage::MSG_META_VIEW_TEAM0 + i ) ); } );
	}
}

// ---- powers that are ready to be used

void powers()
{
	const Real right = width() - EDGE;
	Real y = height() - EDGE;
	for( Int i = 0; i < TheControlBar->getShortcutCount(); ++i )
	{
		GameWindow *window = TheControlBar->getShortcutButton( i );
		if( !Gadgets::shown( window ) || GadgetButtonGetData( window ) == nullptr )
			continue;
		const Rect r = { right - CELL_WIDE, y - CELL_TALL, CELL_WIDE, CELL_TALL };
		y -= CELL_TALL + 4;
		command( r, window );
		const CommandButton *what = (const CommandButton *)GadgetButtonGetData( window );
		const SpecialPowerTemplate *power = what->getSpecialPowerTemplate();
		const Int ready = power ? ThePlayerList->getLocalPlayer()->countReadyShortcutSpecialPowersOfType( power->getSpecialPowerType() ) : 0;
		if( ready > 1 )
			badge( Rect{ r.right() - 18, r.y + 2, 0, 0 }, number( ready ), Paint::Paper, Paint::Ink );
	}
}

// ---- under attack out of view

void warnings()
{
	if( !ModernScreens::option( ModernScreens::OPTION_WARNINGS ) )
		return;
	Coord3D where[ 6 ];
	const Int count = TheRadar->getAttacks( 6 * LOGICFRAMES_PER_SECOND, where, 6 );
	const Coord3D &eye = TheTacticalView->getPosition();
	const Real left = EDGE + 30, top = EDGE + TOP + 30, right = width() - EDGE - CELL_WIDE - 30, bottom = height() - EDGE - SELECTION_TALL - 70;
	const Real middleX = ( left + right ) * 0.5f, middleY = ( top + bottom ) * 0.5f;
	std::vector<Rect> marked;
	for( Int i = 0; i < count; ++i )
	{
		ICoord2D pixel;
		if( TheTacticalView->worldToScreen( &where[ i ], &pixel ) )
			continue;
		// A step from the middle of the view towards it shows which way it is on the screen.
		const Real east = where[ i ].x - eye.x, north = where[ i ].y - eye.y, away = sqrtf( east * east + north * north );
		if( away < 1.0f )
			continue;
		Coord3D step = eye;
		step.x += east / away * 60;
		step.y += north / away * 60;
		ICoord2D from, to;
		if( !TheTacticalView->worldToScreen( &eye, &from ) || !TheTacticalView->worldToScreen( &step, &to ) )
			continue;
		Real x = to.x - from.x, y = to.y - from.y;
		const Real far = sqrtf( x * x + y * y );
		if( far < 1.0f )
			continue;
		x /= far;
		y /= far;
		const Real reach = std::min( fabsf( x ) > 0.001f ? ( right - left ) * 0.5f / fabsf( x ) : 1e6f, fabsf( y ) > 0.001f ? ( bottom - top ) * 0.5f / fabsf( y ) : 1e6f );
		const Rect mark = { middleX + x * reach - 17, middleY + y * reach - 17, 34, 34 };
		if( std::any_of( marked.begin(), marked.end(), [&]( const Rect &other ) { return fabsf( other.x - mark.x ) < 32 && fabsf( other.y - mark.y ) < 32; } ) )
			continue;
		marked.push_back( mark );
		const Press p = touch( "attack" + std::to_string( i ), mark );
		const Real beat = 0.7f + 0.3f * sinf( timeGetTime() * 0.008f );
		fill( mark, fade( Paint::Accent, p.hot ? 1.0f : beat ), 17 );
		const Real cx = mark.x + 17, cy = mark.y + 17;
		const Real tipX = cx + x * 10, tipY = cy + y * 10;
		line( cx - x * 9, cy - y * 9, tipX, tipY, 3, Paint::Ink );
		line( tipX, tipY, tipX - x * 8 - y * 6, tipY - y * 8 + x * 6, 3, Paint::Ink );
		line( tipX, tipY, tipX - x * 8 + y * 6, tipY - y * 8 - x * 6, 3, Paint::Ink );
		if( p.hot )
			tip( mark, L"Under attack", UnicodeString( L"Click to look there." ) );
		if( p )
			later( [there = where[ i ]]() { TheTacticalView->userLookAt( &there ); } );
	}
}

// ---- what the next click does

// A few small words beside the pointer.
void hint()
{
	const ThingTemplate *placing = TheInGameUI->getPendingPlaceType();
	const CommandButton *aiming = TheInGameUI->getGUICommand();
	if( ( placing == nullptr && aiming == nullptr ) || s_tip.there )
		return;
	const UnicodeString label = placing ? placing->getDisplayName() : TheGameText->fetch( aiming->getTextLabel() );
	UnicodeString name;
	for( Int i = 0; i < label.getLength(); ++i )
		if( label.getCharAt( i ) != L'&' )
			name.concat( label.getCharAt( i ) );
	const UnicodeString says( placing ? L"Click to place, drag to turn" : L"Click the target" );
	const ICoord2D &pointer = TheMouse->getMouseStatus()->pos;
	const Real first = textWidth( name, 14, FACE_STRONG ), wide = first + 8 + textWidth( says, 13 ) + 16, tall = 22;
	Rect r = { pointer.x / pixels() + 22, pointer.y / pixels() + 22, wide, tall };
	if( r.right() > width() - EDGE )
		r.x = pointer.x / pixels() - 14 - wide;
	if( r.bottom() > height() - EDGE )
		r.y = pointer.y / pixels() - 14 - tall;
	fill( r, fade( Paint::Ink, 0.55f ), 4 );
	r = r.inset( 8, 0 );
	text( r.cutLeft( first + 2, 6 ), name, 14, Paint::Paper, FACE_STRONG );
	text( r, says, 13, Paint::Soft );
}

// ---- spending points on powers

void sciences()
{
	GameWindow *parent = TheControlBar->getContextParent( CP_PURCHASE_SCIENCE );
	if( !Gadgets::shown( parent ) )
	{
		s_science = nullptr;
		s_scienceText = 0;
		return;
	}
	const Real wide = 562, cellWide = 74, cellTall = 60;
	const Int across = REAL_TO_INT( ( wide - 36 + 6 ) / ( cellWide + 6 ) );
	static const WideChar *const says[] = { L"From rank 1", L"From rank 3", L"From rank 5" };
	std::vector<GameWindow *> rows[ 3 ];
	// GeneralsX @bugfix Jarrod Strachan 24/12/2026 The window is as tall as the description needs; it was cut off. It
	// does not shrink again for a shorter one, or it would jump under the pointer.
	const char *const description = "ControlBarPopupDescription.wnd";
	const Real inside = wide - 36, headTall = 36;
	pushClip( Rect{ 0, 0, 0, 0 } );
	s_scienceText = std::max( s_scienceText, std::max( 40.0f, paragraph( Rect{ 0, 0, inside, 5000 }, Gadgets::label( Gadgets::find( description, "StaticTextDescription" ) ), 14 ) ) );
	popClip();
	const Real footTall = headTall + s_scienceText + 4;
	Real tall = 28 + 34 + 28 + 10 + footTall;
	for( Int i = 0; i < 3; ++i )
	{
		for( GameWindow *window : TheControlBar->getScienceButtons( i ) )
			if( Gadgets::shown( window ) && GadgetButtonGetData( window ) != nullptr )
				rows[ i ].push_back( window );
		if( !rows[ i ].empty() )
			tall += 22 + ( ( (Int)rows[ i ].size() + across - 1 ) / across ) * ( cellTall + 6 ) + 6;
	}
	Rect r = { std::max( s_bottomLeft, ( width() - wide ) * 0.5f ), std::max( EDGE, std::min( EDGE + TOP + 24, height() - EDGE - tall ) ), wide, tall };
	solid( r );
	fill( r, Paint::Ink, 4 );
	outline( r, Paint::LineStrong );
	r = r.inset( 18, 14 );
	Rect head = r.cutTop( 32, 2 );
	if( button( "science/close", head.cutRight( 70 ), UnicodeString( L"Close" ), BUTTON_PLAIN, TRUE, 14 ) )
		later( []() { TheControlBar->hidePurchaseScience(); } );
	text( head, UnicodeString( L"General's powers" ), 24, Paint::Paper, FACE_TITLE );
	const Player *player = ThePlayerList->getLocalPlayer();
	const Int points = player->getSciencePurchasePoints();
	UnicodeString line;
	line.format( points == 1 ? L"General Rank %d, %d point to spend" : L"General Rank %d, %d points to spend", player->getRankLevel(), points );
	text( r.cutTop( 20, 8 ), line, 15, points > 0 ? Paint::Good : Paint::Soft );
	Rect foot = r.cutBottom( footTall, 10 );
	const CommandButton *shownOne = nullptr;
	GameWindow *buys = nullptr;
	for( Int row = 0; row < 3; ++row )
	{
		const std::vector<GameWindow *> &all = rows[ row ];
		if( all.empty() )
			continue;
		text( r.cutTop( 18, 4 ), UnicodeString( says[ row ] ), 13, Paint::Soft );
		for( Int i = 0; i < (Int)all.size(); ++i )
		{
			GameWindow *window = all[ i ];
			const CommandButton *what = (const CommandButton *)GadgetButtonGetData( window );
			const Rect cell = { r.x + ( i % across ) * ( cellWide + 6 ), r.y + ( i / across ) * ( cellTall + 6 ), cellWide, cellTall };
			const Press p = touch( "science" + std::to_string( window->winGetWindowId() ), cell );
			const Bool can = Gadgets::usable( window );
			// The original marks what one already has.
			const Bool owned = BitIsSet( window->winGetStatus(), WIN_STATUS_ALWAYS_COLOR );
			icon( cell, window->winGetEnabledImage( 0 ) ? window->winGetEnabledImage( 0 ) : what->getButtonImage(), can || owned );
			nameBand( cell, nameOf( what ), can || owned );
			outline( cell, what == s_science ? Paint::Accent : owned ? Paint::Good : p.hot ? Paint::Paper : Paint::LineStrong, what == s_science || owned ? 3.0f : 1.0f );
			if( p )
				s_science = what;
			if( p.hot )
				shownOne = what;
			if( what == s_science && can && !owned )
				buys = window;
		}
		r.cutTop( ( ( (Int)all.size() + across - 1 ) / across ) * ( cellTall + 6 ), 6 );
	}
	if( shownOne == nullptr )
		shownOne = s_science;
	line.clear();
	if( shownOne != nullptr )
	{
		s_tip = Tip();
		static const CommandButton *s_about = nullptr;
		if( s_about != shownOne )
		{
			s_about = shownOne;
			later( [shownOne]() { TheControlBar->populateBuildTooltipLayout( shownOne ); } );
		}
		Rect about = foot;
		Rect name = about.cutTop( headTall, 4 );
		const Rect buy = name.cutRight( 140, 16 );
		text( name, Gadgets::label( Gadgets::find( description, "StaticTextName" ) ), 17, Paint::Paper, FACE_TITLE );
		paragraph( about, Gadgets::label( Gadgets::find( description, "StaticTextDescription" ) ), 14, Paint::Soft );
		if( buys != nullptr )
			Gadgets::button( buy, buys, UnicodeString( L"Get this power" ), BUTTON_ACCENT, 15 );
	}
	else
		paragraph( foot, UnicodeString( L"Pick a power to see what it does. A point is only spent when you press Get this power." ), 14, Paint::Soft );
}

// ---- saves by itself

void autosave( const Player *player )
{
	const Int minutes = ModernScreens::option( ModernScreens::OPTION_AUTOSAVE );
	const UnsignedInt now = TheGameLogic->getFrame();
	static UnsignedInt s_seen = 0;
	if( now < s_seen || now - s_seen > 10u * LOGICFRAMES_PER_SECOND )
		s_autosaved = now; // another match, or a save was loaded
	s_seen = now;
	if( s_autosaved == 0 || minutes == 0 )
		s_autosaved = std::max( 1u, now );
	if( TheGameLogic->isInMultiplayerGame() || TheGameLogic->isInReplayGame() || TheGameLogic->isGamePaused() || !player->isPlayerActive() ||
		!TheInGameUI->getInputEnabled() || TheScriptEngine->isGameEnding() || now - s_autosaved < (UnsignedInt)( minutes * 60 * LOGICFRAMES_PER_SECOND ) || minutes == 0 )
		return;
	s_autosaved = now;
	later( []() {
		// The oldest of three makes room.
		static const char *const names[] = { "Autosave1.sav", "Autosave2.sav", "Autosave3.sav" };
		const char *oldest = nullptr;
		Int64 when = 0;
		for( const char *name : names )
		{
			Int64 saved = 0;
			for( const AvailableGameInfo *save = TheGameState->listSaves(); save != nullptr; save = save->next )
				if( save->filename.compareNoCase( TheGameState->getFilePathInSaveDirectory( name ) ) == 0 ) // (they are listed with their folder)
				{
					const SaveDate &d = save->saveGameInfo.date;
					saved = ( ( ( ( d.year * 13LL + d.month ) * 32 + d.day ) * 24 + d.hour ) * 60 + d.minute ) * 60 + d.second;
				}
			if( oldest == nullptr || saved < when )
			{
				oldest = name;
				when = saved;
			}
		}
		UnicodeString says;
		says.format( L"Autosave, %ls into the match", clockTime().str() );
		TheGameState->saveGame( oldest, says, SAVE_FILE_TYPE_NORMAL );
	} );
}

// ---- all of it

Bool wanted()
{
	if( TheGameLogic == nullptr || !TheGameLogic->isInGame() || TheGameLogic->isInShellGame() || TheGameLogic->isLoadingMap() ||
		TheControlBar == nullptr || TheInGameUI == nullptr || ThePlayerList == nullptr || ThePlayerList->getLocalPlayer() == nullptr )
		return FALSE;
	const GameWindow *bar = TheControlBar->getContextParent( CP_MASTER );
	return bar != nullptr && !const_cast<GameWindow *>( bar )->winIsHidden();
}

void draw()
{
	const Player *player = TheControlBar->getCurrentlyViewedPlayer();
	if( player == nullptr )
		player = ThePlayerList->getLocalPlayer();
	const Player *local = ThePlayerList->getLocalPlayer();
	const Bool playing = local->isPlayerActive() && !TheControlBar->isObserverControlBarOn();
	s_tip = Tip();
	// The original sizes the view before its bar is there, so for the bar at the bottom of the screen.
	if( TheTacticalView->getHeight() != (Int)TheDisplay->getHeight() )
		later( []() { TheControlBar->setScaledViewportHeight(); } );
	s_bottomLeft = EDGE + mapWide() + GAP;
	s_bottomRight = width() - EDGE - ( playing ? CELL_WIDE + GAP : 0 );
	topBar( player, playing );
	map( TheGameLogic->isInMultiplayerGame(), playing );
	selected( playing );
	if( playing )
	{
		groups();
		powers();
		warnings();
		sciences();
		hint();
		autosave( local );
	}
	drawTip();
	if( playing )
		sayRefused();
}

Bool pointer( GameWindowMessage message, Int x, Int y )
{
	const Real p = pixels();
	if( !s_map.has( x / p, y / p ) )
		return FALSE;
	GameWindow *radar = control( "LeftHUD" );
	if( radar == nullptr )
		return FALSE;
	TheMouse->setCursor( Mouse::ARROW );
	return TheWindowManager->winSendInputMsg( radar, message, SHORTTOLONG( x, y ), 0 ) == MSG_HANDLED;
}

// ---- pause

void drawPause()
{
	const char *const layout = Gadgets::find( "QuitMenu.wnd", "ButtonReturn" ) ? "QuitMenu.wnd" : "QuitNoSave.wnd";
	const auto find = [layout]( const char *name ) { return Gadgets::find( layout, name ); };
	fill( Rect{ 0, 0, width(), height() }, Paint::Veil );
	solid( Rect{ 0, 0, width(), height() } );
	const Bool multiplayer = TheGameLogic->isInMultiplayerGame(), replay = TheGameLogic->isInReplayGame();
	const Real tall = find( "ButtonSaveLoad" ) != nullptr ? 466 : 406;
	Rect r = { ( width() - 460 ) * 0.5f, ( height() - tall ) * 0.5f, 460, tall };
	panel( r );
	r = r.inset( 36, 30 );
	text( r.cutTop( 46, 2 ), UnicodeString( multiplayer ? L"Menu" : L"Paused" ), 40, Paint::Paper, FACE_TITLE );
	UnicodeString line;
	line.format( multiplayer ? L"%ls played. The match goes on." : L"%ls played", clockTime().str() );
	text( r.cutTop( 26, 22 ), line, 17, Paint::Soft );
	GameWindow *back = find( "ButtonReturn" );
	Gadgets::button( r.cutTop( 58, 12 ), back, UnicodeString( replay ? L"Back to the replay" : L"Back to the match" ), BUTTON_ACCENT );
	if( find( "ButtonSaveLoad" ) != nullptr )
		Gadgets::button( r.cutTop( 50, 10 ), find( "ButtonSaveLoad" ), UnicodeString( L"Save or load" ) );
	Gadgets::button( r.cutTop( 50, 10 ), find( "ButtonOptions" ), UnicodeString( L"Options" ) );
	Gadgets::button( r.cutTop( 50, 10 ), find( "ButtonRestart" ), UnicodeString( multiplayer ? L"Surrender" : replay ? L"From the beginning" : L"Start again" ) );
	Gadgets::button( r.cutTop( 50, 10 ), find( "ButtonExit" ), UnicodeString( replay ? L"Leave the replay" : L"Leave the match" ) );
	if( pressed( KEY_ESC ) && Gadgets::usable( back ) )
		later( [layout]() { Gadgets::press( Gadgets::find( layout, "ButtonReturn" ) ); } );
}

// ---- the end

// GeneralsX @feature Jarrod Strachan 24/12/2026 The end of a match is told in the style of the new controls.
void ending( ModernScreens::Ending how, UnsignedInt age )
{
	static const struct { const WideChar *title; const WideChar *match; const WideChar *mission; Color color; } says[] = {
		{ L"Victory", L"You won the match", L"Mission accomplished", Paint::Good },
		{ L"Defeat", L"You lost the match", L"Mission failed", Paint::Accent },
		{ L"Defeated", L"You are out. The others play on.", L"Mission failed", Paint::Accent },
		{ L"Match over", L"The match has ended", L"The mission has ended", Paint::Paper } };
	const auto &it = says[ how ];
	const Real in = std::min( 1.0f, age / 350.0f ), eased = 1.0f - ( 1.0f - in ) * ( 1.0f - in ) * ( 1.0f - in );
	const Real tall = 176, half = width() * 0.5f;
	const Rect band = { 0, height() * 0.3f - tall * 0.5f, width(), tall };
	// Dark in the middle, so that the battlefield still shows at the sides.
	const Color dark = fade( Paint::Ink, 0.9f * eased ), none = fade( Paint::Ink, 0 );
	fadeAcross( Rect{ 0, band.y, half, tall }, none, dark );
	fadeAcross( Rect{ half, band.y, half, tall }, dark, none );
	const Real reach = std::min( half, 460.0f ) * eased;
	for( const Real y : { band.y, band.bottom() - 2 } )
	{
		fadeAcross( Rect{ half - reach, y, reach, 2 }, fade( it.color, 0 ), it.color );
		fadeAcross( Rect{ half, y, reach, 2 }, it.color, fade( it.color, 0 ) );
	}
	const Bool mission = TheGameLogic->isInSinglePlayerGame();
	UnicodeString below;
	below.format( L"%ls  \u00B7  %ls played", mission ? it.mission : it.match, clockTime().str() );
	text( Rect{ 0, band.y + 22, width(), 86 }, UnicodeString( it.title ), 84, fade( it.color, eased ), FACE_TITLE, ALIGN_CENTRE );
	text( Rect{ 0, band.y + 118, width(), 30 }, below, 21, fade( Paint::Paper, eased ), FACE_TEXT, ALIGN_CENTRE );
}

} // namespace

void ModernMenus::layoutChanged()
{
	if( TheControlBar == nullptr || TheGameLogic == nullptr || !TheGameLogic->isInGame() || TheGameLogic->isInShellGame() )
		return;
	if( !ModernScreens::enabled() && s_moved.is )
	{
		if( GameWindow *radar = TheWindowManager->winGetWindowFromId( nullptr, s_moved.id ) )
		{
			radar->winSetPosition( s_moved.at.x, s_moved.at.y );
			radar->winSetSize( s_moved.size.x, s_moved.size.y );
		}
		s_moved.is = FALSE;
	}
	const GameWindow *bar = TheControlBar->getContextParent( CP_MASTER );
	if( bar != nullptr && !const_cast<GameWindow *>( bar )->winIsHidden() )
		TheControlBar->setScaledViewportHeight();
}

void ModernMenus::registerMatch()
{
	ModernScreens::setMatch( draw, wanted, pointer, key, keyed );
	ModernScreens::setBanner( ending );
	for( const char *layout : { "ControlBar.wnd:", "GeneralsExpPoints.wnd:", "ControlBarPopupDescription.wnd:", ":GenPowersShortcutBarParent" } )
		ModernScreens::leaveOut( layout );
	ModernScreens::add( "Menus/QuitMenu.wnd", drawPause );
	ModernScreens::add( "Menus/QuitNoSave.wnd", drawPause );
}
