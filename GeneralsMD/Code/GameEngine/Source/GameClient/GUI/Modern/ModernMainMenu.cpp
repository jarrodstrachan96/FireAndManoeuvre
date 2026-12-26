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

// GeneralsX @feature Jarrod Strachan 23/12/2026 New main menu.

// FILE: ModernMainMenu.cpp /////////////////////////////////////////////////////
// Fire & Manoeuvre: the new main menu, over the original one (see ModernScreens.h).
/////////////////////////////////////////////////////////////////////////////////

#include "PreRTS.h"

#include "GameClient/ModernMenus.h"

#include "GeneralsX/AI/AIStrategyRegistry.h"
#include "Common/GameState.h"
#include "Common/OptionPreferences.h"
#include "Common/ThingFactory.h"
#include "Common/ThingTemplate.h"
#include "GameClient/CampaignManager.h"
#include "GameClient/GameText.h"
#include "GameClient/KeyDefs.h"
#include "GameClient/ModernGadgets.h"
#include "GameClient/ModernScreens.h"
#include "GameClient/ModernUI.h"

#include <string>
#include <vector>

using namespace ModernUI;

namespace
{

struct Card
{
	const WideChar *title;
	const WideChar *under;
	const char *shows; // what its picture is of
	std::function<void()> act;
};

struct Entry
{
	const WideChar *title;
	const WideChar *under;
	std::vector<Card> cards;
};

enum Asking { ASKING_NOTHING, ASKING_DIFFICULTY };

Int s_entry = 0;
Asking s_asking = ASKING_NOTHING;
std::string s_side;                // the button of the campaign that was picked
const WideChar *s_sideName = L"";

Bool s_haveSave = FALSE;
AvailableGameInfo s_save;          // the newest

void press( const char *button )
{
	const std::string name = button;
	later( [name]() { MainMenuPress( name.c_str() ); } );
}

std::function<void()> presses( const char *button )
{
	return [button]() { press( button ); };
}

std::function<void()> campaign( const char *button, const WideChar *name )
{
	return [button, name]() {
		s_asking = ASKING_DIFFICULTY;
		s_side = button;
		s_sideName = name;
	};
}

const std::vector<Entry> &entries()
{
	static const std::vector<Entry> all = {
		{ L"Campaign", L"Three stories, one for each side", {
			{ L"USA", L"From the first mission", "AmericaTankPaladin", campaign( "ButtonUSA", L"USA" ) },
			{ L"China", L"From the first mission", "ChinaTankOverlord", campaign( "ButtonChina", L"China" ) },
			{ L"GLA", L"From the first mission", "GLAVehicleTechnical", campaign( "ButtonGLA", L"GLA" ) },
			{ L"Carry on", L"Pick one of your saves", "AmericaVehicleDozer", presses( "ButtonLoadGame" ) } } },
		{ L"Generals challenge", L"Beat every general in turn", {
			{ L"New challenge", L"Pick your general", "AmericaJetRaptor", campaign( "ButtonChallenge", L"Generals challenge" ) },
			{ L"Carry on", L"Pick one of your saves", "AmericaStrategyCenter", presses( "ButtonLoadGame" ) } } },
		{ L"Skirmish", L"You against the computer", {
			{ L"Set up a match", L"Map, players, rules", "AmericaWarFactory", presses( "ButtonSkirmish" ) },
			{ L"Custom mission", L"A mission map of your own", "AmericaVehicleHumvee", presses( "ButtonCustomMission" ) } } },
		{ L"Multiplayer", L"Online and on your own network", {
			{ L"Online", L"Sign in and find a match", "AmericaVehicleComanche", presses( "ButtonOnline" ) },
			{ L"Local network", L"Games on nearby computers", "AmericaBarracks", presses( "ButtonNetwork" ) } } },
		{ L"Saves and replays", L"Everything you have kept", {
			{ L"Load a game", L"Newest at the top", "AmericaPowerPlant", presses( "ButtonLoadGame" ) },
			{ L"Replays", L"Watch a match again", "AmericaJetAurora", presses( "ButtonReplay" ) } } },
		{ L"Options", L"Also open at any time in a match", {
			{ L"All options", L"Graphics, sound, controls", "AmericaTankCrusader", presses( "ButtonOptions" ) },
			{ L"Fire & Manoeuvre", L"Game rules and extras", "AmericaVehicleTomahawk", presses( "ButtonGeneralsX" ) } } },
	};
	return all;
}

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

void continueButton( const Rect &r )
{
	const Press p = touch( "continue", r );
	fill( r, p.hot ? Paint::AccentHot : Paint::Accent, 4 );
	Rect in = r;
	picture( in.cutLeft( 124, 18 ), ModernMenus::pictureOf( "AmericaTankPaladin" ) );
	in = in.inset( 0, 18 );
	text( in.cutTop( 30, 4 ), UnicodeString( L"Continue" ), 30, Paint::Ink, FACE_TITLE );
	const SaveDate &d = s_save.saveGameInfo.date;
	UnicodeString line;
	line.format( L"%ls, saved %02d:%02d", nameOf( s_save.saveGameInfo ).str(), d.hour, d.minute );
	text( Rect{ in.x, in.y, in.w - 14, 24 }, line, 17, Paint::Ink );
	if( p )
		later( []() { SaveLoadMenuLoad( s_save, FALSE ); } );
}

void cards( const Entry &entry )
{
	const Real each = 184, gap = 12, tall = 238;
	const Int count = (Int)entry.cards.size();
	const Real wide = std::max( 480.0f, count * each + ( count - 1 ) * gap + 56 );
	Rect box = { width() - 56 - wide, height() - 48 - tall - 112, wide, tall + 112 };
	panel( box );
	box = box.inset( 28 );
	Rect head = box.cutTop( 42, 14 );
	text( head, UnicodeString( entry.title ), 42, Paint::Paper, FACE_TITLE );
	const Real used = textWidth( UnicodeString( entry.title ), 42, FACE_TITLE ) + 20;
	text( Rect{ head.x + used, head.y + 6, head.w - used, head.h - 6 }, UnicodeString( entry.under ), 17, Paint::Soft, FACE_TEXT, ALIGN_RIGHT );
	for( Int i = 0; i < count; ++i )
	{
		const Card &card = entry.cards[ i ];
		Rect r = { box.x + i * ( each + gap ), box.y, each, tall };
		const Press p = touch( std::string( "card" ) + std::to_string( i ), r );
		fill( r, Paint::Card, 4 );
		const Rect whole = r;
		picture( r.cutTop( 147 ), ModernMenus::pictureOf( card.shows ) );
		r = r.inset( 14, 12 );
		text( r.cutTop( 26, 4 ), UnicodeString( card.title ), 25, Paint::Paper, FACE_TITLE );
		paragraph( r, UnicodeString( card.under ), 16, Paint::Soft );
		if( p.hot )
			outline( whole, Paint::Accent, 2 );
		if( p )
			card.act();
	}
}

void askDifficulty()
{
	// A challenge can also be played against the other computer players there are.
	std::vector<std::pair<const char *, const WideChar *>> others;
	Int count = 0;
	const GeneralsX::AI::AIStrategyDescriptor *const *all = GeneralsX::AI::getRegisteredAIStrategies( count );
	for( Int i = 0; i < count && s_side == "ButtonChallenge"; ++i )
		if( all[ i ] != nullptr && all[ i ]->challengeEnabled && all[ i ]->challengeLabel != nullptr && all[ i ]->id != nullptr )
			others.emplace_back( all[ i ]->id, all[ i ]->challengeLabel );
	Rect box = ModernMenus::beginDialog( 560, others.empty() ? 262 : 322 );
	const auto start = []( const std::string &level ) {
		const std::string side = s_side;
		later( [side, level]() {
			if( MainMenuPress( side.c_str() ) )
				MainMenuPress( level.c_str() );
		} );
		s_asking = ASKING_NOTHING;
	};
	UnicodeString title;
	title.format( L"%ls: how hard?", s_sideName );
	text( box.cutTop( 38, 8 ), title, 36, Paint::Paper, FACE_TITLE );
	paragraph( box.cutTop( 40, 10 ), UnicodeString( L"This holds for the whole campaign." ), 17, Paint::Soft );
	const Rect levels = box.cutTop( 50, 16 );
	static const WideChar *const names[] = { L"Easy", L"Medium", L"Hard" };
	static const char *const buttons[] = { "ButtonEasy", "ButtonMedium", "ButtonHard" };
	OptionPreferences pref;
	const Int last = pref.getCampaignDifficulty();
	for( Int i = 0; i < 3; ++i )
		if( button( std::string( "level" ) + std::to_string( i ), levels.column( i, 3, 10 ), UnicodeString( names[ i ] ), i == last ? BUTTON_ACCENT : BUTTON_PLAIN ) )
			start( buttons[ i ] );
	if( !others.empty() )
	{
		const Rect more = box.cutTop( 44, 16 );
		for( Int i = 0; i < (Int)others.size(); ++i )
			if( button( std::string( "computer" ) + std::to_string( i ), more.column( i, (Int)others.size(), 10 ), UnicodeString( others[ i ].second ) ) )
				start( std::string( "ButtonAI_" ) + others[ i ].first );
	}
	if( button( "level/no", box.cutTop( 46 ).column( 2, 3, 10 ), UnicodeString( L"Cancel" ) ) || pressed( KEY_ESC ) )
		s_asking = ASKING_NOTHING;
}

void draw()
{
	if( ModernScreens::fresh() )
	{
		s_asking = ASKING_NOTHING;
		const AvailableGameInfo *newest = TheGameState->listSaves();
		s_haveSave = newest != nullptr;
		if( s_haveSave )
			s_save = *newest;
	}

	const std::vector<Entry> &all = entries();
	const Int count = (Int)all.size();
	fill( Rect{ 0, 0, 430, height() }, fade( Paint::Ink, 0.88f ) );
	fadeAcross( Rect{ 430, 0, 430, height() }, fade( Paint::Ink, 0.88f ), fade( Paint::Ink, 0 ) );

	ModernMenus::Under under( s_asking != ASKING_NOTHING );
	if( s_asking == ASKING_NOTHING )
	{
		if( pressed( KEY_DOWN ) )
			s_entry = ( s_entry + 1 ) % count;
		if( pressed( KEY_UP ) )
			s_entry = ( s_entry + count - 1 ) % count;
	}

	Rect left = { 72, 50, 470, height() - 94 };
	text( left.cutTop( 74, 24 ), UnicodeString( L"Fire & Manoeuvre" ), 68, Paint::Paper, FACE_TITLE );
	if( s_haveSave )
		continueButton( left.cutTop( 92, 22 ) );
	for( Int i = 0; i < count; ++i )
	{
		const Rect r = left.cutTop( 56, 2 );
		const Press p = touch( std::string( "entry" ) + std::to_string( i ), r );
		if( i == s_entry )
			fill( r, Paint::Paper, 4 );
		text( r.inset( 16, 0 ), UnicodeString( all[ i ].title ), 33, i == s_entry ? Paint::Ink : p.hot ? 0xFFFF8A66 : Paint::Paper, FACE_TITLE );
		if( p )
			s_entry = i;
	}
	Rect foot = left.cutBottom( 46 );
	if( button( "credits", foot.cutLeft( 110, 12 ), UnicodeString( L"Credits" ) ) )
		press( "ButtonCredits" );
	if( button( "exit", foot.cutLeft( 130, 12 ), UnicodeString( L"Exit game" ) ) )
		press( "ButtonExit" );

	cards( all[ s_entry ] );
	under.over();

	if( s_asking == ASKING_DIFFICULTY )
		askDifficulty();
}

} // namespace

namespace ModernMenus
{

const Image *pictureOf( const char *thing )
{
	const ThingTemplate *found = TheThingFactory ? TheThingFactory->findTemplate( thing, FALSE ) : nullptr;
	if( found == nullptr )
		return nullptr;
	const Image *image = found->getSelectedPortraitImage();
	return image ? image : found->getButtonImage();
}

// What is under a dialog is seen, but takes no part.
Under::Under( Bool on ) : m_on( on )
{
	if( m_on )
		setAsleep( TRUE );
}

void Under::over()
{
	if( m_on )
		setAsleep( FALSE );
	m_on = FALSE;
}

Rect page( const UnicodeString &title, GameWindow *back, Bool ownButton )
{
	fill( Rect{ 0, 0, width(), height() }, fade( Paint::Ink, 0.55f ) );
	Rect bar = { 0, 0, width(), 72 };
	fill( bar, Paint::Panel );
	line( 0, 72, width(), 72, 1, Paint::LineStrong );
	bar = bar.inset( 48, 13 );
	if( back != nullptr )
	{
		ModernGadgets::button( bar.cutLeft( 110, 24 ), back, UnicodeString( L"Back" ) );
		if( !typing() && !isAsleep() && ModernGadgets::usable( back ) && pressed( KEY_ESC ) ) // (not from behind a dialog)
			ModernGadgets::pressLater( back );
	}
	else if( ownButton )
		bar.cutLeft( 110, 24 );
	text( bar, title, 36, Paint::Paper, FACE_TITLE );
	return Rect{ 48, 100, width() - 96, height() - 136 };
}

void heading( const Rect &r, const WideChar *what )
{
	text( r, UnicodeString( what ), 24, Paint::Paper, FACE_TITLE );
}

Rect beginDialog( Real wide, Real tall )
{
	const Rect all = { 0, 0, width(), height() };
	solid( all );
	fill( all, Paint::Veil );
	const Rect box = { ( all.w - wide ) * 0.5f, ( all.h - tall ) * 0.5f, wide, tall };
	fill( box, 0xFF1B201C, 4 );
	outline( box, Paint::Line );
	return box.inset( 28, 24 );
}

void ask( const WideChar *title, const UnicodeString &body, GameWindow *yes, const WideChar *yesSays, GameWindow *no )
{
	Rect box = beginDialog( 560, 230 );
	text( box.cutTop( 38, 10 ), UnicodeString( title ), 34, Paint::Paper, FACE_TITLE );
	Rect foot = box.cutBottom( 48 );
	paragraph( box, body, 18, Paint::Soft );
	ModernGadgets::button( foot.cutRight( 170, 12 ), yes, UnicodeString( yesSays ), BUTTON_ACCENT );
	ModernGadgets::button( foot.cutRight( 130 ), no, UnicodeString( L"Cancel" ) );
	if( !typing() && no != nullptr && pressed( KEY_ESC ) )
		ModernGadgets::pressLater( no );
}

void registerAll()
{
	ModernScreens::add( "Menus/MainMenu.wnd", draw );
	registerRooms();
	registerSaves();
	registerLobbies();
	registerOptions();
	registerMatch();
	registerResult();
	registerLoading();
	registerMessage();
}

} // namespace ModernMenus
