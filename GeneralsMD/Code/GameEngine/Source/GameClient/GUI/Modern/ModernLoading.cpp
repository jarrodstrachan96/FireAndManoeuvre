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

// GeneralsX @feature Jarrod Strachan 24/12/2026 New loading screens.

// FILE: ModernLoading.cpp ////////////////////////////////////////////////////////
// Fire & Manoeuvre: what shows while a match, a mission or the main menu is being loaded. The
// original screens stay in charge underneath, and have said what may be known of the others.
/////////////////////////////////////////////////////////////////////////////////

#include "PreRTS.h"

#include "GameClient/ModernMenus.h"

#include "Common/MultiplayerSettings.h"
#include "GameClient/CampaignManager.h"
#include "GameClient/ChallengeGenerals.h"
#include "GameClient/GameText.h"
#include "GameClient/Image.h"
#include "GameClient/LoadScreen.h"
#include "GameClient/MapUtil.h"
#include "GameClient/ModernGadgets.h"
#include "GameClient/ModernScreens.h"
#include "GameLogic/GameLogic.h"
#include "GameNetwork/GameInfo.h"

#include <algorithm>

#ifdef _WIN32 // (windows.h takes these words for itself)
#undef small
#endif

using namespace ModernUI;
namespace Gadgets = ModernGadgets;

namespace
{

const Image *s_map = nullptr; // the picture of the map being loaded

UnicodeString told( const AsciiString &label )
{
	Bool known = FALSE;
	const UnicodeString text = label.isEmpty() ? UnicodeString::TheEmptyString : TheGameText->fetch( label, &known );
	return known ? text : UnicodeString::TheEmptyString;
}

// Nothing is seen through it: what is behind is only half there yet.
void backdrop( const Image *behind = nullptr )
{
	const Rect all = { 0, 0, width(), height() };
	solid( all );
	fill( all, 0xFF11150F );
	if( behind != nullptr )
	{
		const Real side = std::max( all.w, all.h ) * 1.1f;
		pushClip( all );
		picture( Rect{ ( all.w - side ) * 0.5f, ( all.h - side ) * 0.5f, side, side }, behind, 0.3f );
		popClip();
	}
	fadeAcross( all, 0xE811150F, 0x7811150F );
	if( behind != nullptr )
		return;
	// Without a picture, an empty map sheet: squares, and a cross at every fourth corner.
	const Real square = 75;
	fadeAcross( all, 0x002A3329, 0x802A3329 );
	for( Real x = all.w; x > 0; x -= square )
		line( x, 0, x, all.h, 1, fade( Paint::Paper, 0.05f * x / all.w ) );
	for( Real y = square; y < all.h; y += square )
		fadeAcross( Rect{ 0, y, all.w, 1 }, fade( Paint::Paper, 0 ), fade( Paint::Paper, 0.05f ) );
	for( Real x = all.w - 2 * square; x > all.w * 0.4f; x -= 4 * square )
		for( Real y = 2 * square; y < all.h - 2 * square; y += 4 * square )
		{
			line( x - 9, y, x + 9, y, 2, fade( Paint::Accent, 0.55f ) );
			line( x, y - 9, x, y + 9, 2, fade( Paint::Accent, 0.55f ) );
		}
}

const WideChar *doing( Int percent )
{
	return percent < 20 ? L"Reading the map" : percent < 80 ? L"Placing units and buildings" : percent < 90 ? L"Setting up the bases" : percent < 100 ? L"Nearly there" : L"Ready";
}

// The bar along the bottom. What is left of the screen above it comes back.
Rect progress( const LoadingState &now )
{
	Rect r = { 48, height() - 112, width() - 96, 64 };
	bar( r.cutBottom( 8, 10 ), now.percent / 100.0f, Paint::Accent );
	UnicodeString part;
	part.format( L"%d%%", now.percent );
	text( r.cutRight( 120 ), part, 36, Paint::Paper, FACE_TITLE, ALIGN_RIGHT );
	text( r, !now.status.isEmpty() ? now.status : UnicodeString( now.kind == LoadingState::PLAIN ? L"Loading" : doing( now.percent ) ), 20, Paint::Soft );
	return Rect{ 48, 40, width() - 96, height() - 176 };
}

void title( Rect &r, const WideChar *small, const UnicodeString &large )
{
	text( r.cutTop( 24 ), UnicodeString( small ), 18, Paint::Accent, FACE_STRONG );
	text( r.cutTop( 60, 20 ), large, 50, Paint::Paper, FACE_TITLE );
}

// Its own shape kept, in the middle of the room there is.
void portrait( const Rect &r, const Image *image )
{
	if( image == nullptr )
		return;
	const Real wide = std::max( 1, image->getImageWidth() ), tall = std::max( 1, image->getImageHeight() );
	const Real scale = std::min( r.w / wide, r.h / tall );
	picture( Rect{ r.x + ( r.w - wide * scale ) * 0.5f, r.y + ( r.h - tall * scale ) * 0.5f, wide * scale, tall * scale }, image );
}

void drawPlain( const LoadingState &now )
{
	backdrop();
	Rect r = progress( now );
	const Bool menu = TheGameLogic->isInShellGame();
	r = Rect{ r.x, r.y + r.h * 0.4f, r.w, r.h * 0.6f };
	title( r, menu ? L"Welcome" : L"One moment", UnicodeString( menu ? L"Fire & Manoeuvre" : TheGameLogic->isInReplayGame() ? L"Loading the replay" : L"Loading your game" ) );
	GameWindow *legal = Gadgets::find( "ShellGameLoadScreen.wnd", "StaticTextLegal" );
	if( Gadgets::shown( legal ) )
		paragraph( r.cutBottom( 60 ), Gadgets::label( legal ), 14, Paint::Soft );
}

// Who plays. Only what the match set-up lets one know: a side or start left to chance is not told.
void players( Rect r, const LoadingState &now, const char *layout )
{
	const GameInfo &game = *now.game;
	Int count = 0, humans = 0;
	for( Int i = 0; i < MAX_SLOTS; ++i )
		if( const GameSlot *slot = game.getConstSlot( i ) )
		{
			count += slot->isOccupied();
			humans += slot->isHuman();
		}
	const Real each = std::min( 58.0f, r.h / std::max( 1, count ) );
	Int row = 0; // the original has closed the gaps between them
	for( Int i = 0; i < MAX_SLOTS; ++i )
	{
		const GameSlot *slot = game.getConstSlot( i );
		if( slot == nullptr || !slot->isOccupied() )
			continue;
		Rect line = r.cutTop( each - 8, 8 );
		const Bool own = i == game.getLocalSlotNum();
		fill( line, own ? Paint::RowOn : Paint::Row, 3 );
		const MultiplayerColorDefinition *color = TheMultiplayerSettings->getColor( slot->getApparentColor() );
		fill( line.cutLeft( 6, 12 ), color ? color->getColor() : Paint::Soft );
		UnicodeString number;
		number.format( L"%d", i + 1 );
		text( line.cutLeft( 26, 4 ), number, 18, Paint::Soft, FACE_STRONG );
		line.cutRight( 14 );
		if( humans > 1 )
		{
			const Rect part = line.cutRight( 90, 14 );
			if( slot->isHuman() && now.players[ i ] >= 100 )
				text( part, UnicodeString( L"Ready" ), 17, Paint::Good, FACE_TEXT, ALIGN_RIGHT );
			else if( slot->isHuman() )
				bar( Rect{ part.x, part.y + part.h * 0.5f - 3, part.w, 6 }, now.players[ i ] / 100.0f, Paint::Info );
		}
		if( now.kind == LoadingState::ONLINE )
		{
			const Rect record = line.cutRight( 124, 10 );
			UnicodeString says = Gadgets::label( Gadgets::find( layout, "StaticTextWinLoss", row ) );
			says.concat( L" won/lost" );
			if( slot->isHuman() )
				text( record, says, 16, Paint::Soft, FACE_TEXT, ALIGN_RIGHT );
		}
		UnicodeString team;
		if( slot->getTeamNumber() >= 0 )
			team.format( L"Team %d", slot->getTeamNumber() + 1 );
		text( line.cutRight( 62, 10 ), team, 17, Paint::Soft, FACE_TEXT, ALIGN_RIGHT );
		text( line.cutLeft( line.w * 0.55f, 10 ), slot->getName(), 20, Paint::Paper, own ? FACE_STRONG : FACE_TEXT );
		text( line, slot->getApparentPlayerTemplateDisplayName(), 18, Paint::Soft );
		++row;
	}
}

void drawMatch( const LoadingState &now )
{
	const char *const layout = now.kind == LoadingState::ONLINE ? "GameSpyLoadScreen.wnd" : "MultiplayerLoadScreen.wnd";
	if( ModernScreens::fresh() )
		s_map = getMapPreviewImage( now.game->getMap() );
	backdrop( s_map );
	Rect r = progress( now );
	const MapMetaData *map = TheMapCache ? TheMapCache->findMap( now.game->getMap() ) : nullptr;
	title( r, now.kind == LoadingState::ONLINE ? L"Online game" : TheGameLogic->isInLanGame() ? L"Local network game" : L"Skirmish",
		map ? map->m_displayName : UnicodeString::TheEmptyString );

	// GeneralsX @tweak Jarrod Strachan 24/12/2026 The frame takes the map's shape, with a key to the marks below it.
	Rect place = r.cutLeft( std::min( r.h, r.w * 0.45f ), 28 );
	if( map != nullptr )
		place.h = std::min( place.h, ModernMenus::MapView::tallFor( place.w - 24, *map ) + 24 + 34 );
	fill( place, 0xFF0F1310, 4 );
	outline( place, Paint::Line );
	if( map != nullptr )
	{
		Rect inside = place.inset( 12 );
		ModernMenus::MapView::key( inside.cutBottom( 24, 10 ) );
		const ModernMenus::MapView view( inside, *map, s_map );
		for( Int i = 0; i < MAX_SLOTS; ++i )
		{
			const GameSlot *slot = now.game->getConstSlot( i );
			Coord3D where;
			if( slot == nullptr || !slot->isOccupied() || slot->getPlayerTemplate() <= PLAYERTEMPLATE_MIN || slot->getApparentStartPos() < 0 ||
				slot->getApparentStartPos() >= map->m_numPlayers || !view.start( slot->getApparentStartPos(), where ) )
				continue;
			const Rect dot = view.spot( where, 36 );
			const MultiplayerColorDefinition *color = TheMultiplayerSettings->getColor( slot->getApparentColor() );
			fill( dot, i == now.game->getLocalSlotNum() ? Paint::Paper : Paint::Ink, 18 );
			fill( dot.inset( 3 ), color ? color->getColor() : Paint::Soft, 15 );
			UnicodeString number;
			number.format( L"%d", i + 1 );
			text( dot, number, 18, Paint::Ink, FACE_STRONG, ALIGN_CENTRE );
		}
	}

	const UnicodeString features = Gadgets::label( Gadgets::find( layout, "LocalGeneralFeatures" ) );
	Int lines = 1;
	for( Int i = 0; i < features.getLength(); ++i )
		lines += features.getCharAt( i ) == L'\n';
	Rect own = r.cutTop( std::min( std::max( 280.0f, 124 + 24.5f * lines ), r.h * 0.48f ), 20 );
	panel( own );
	own = own.inset( 22, 20 );
	GameWindow *face = Gadgets::find( layout, "LocalGeneralPortrait" );
	if( const Image *image = face ? face->winGetEnabledImage( 0 ) : nullptr )
	{
		const Real shape = (Real)std::max( 1, image->getImageWidth() ) / std::max( 1, image->getImageHeight() );
		portrait( own.cutLeft( std::min( own.h * shape, own.w * 0.42f ), 24 ), image );
	}
	text( own.cutTop( 20 ), UnicodeString( L"You are" ), 16, Paint::Soft );
	own.cutTop( paragraph( own, Gadgets::label( Gadgets::find( layout, "LocalGeneralName" ) ), 32, Paint::Paper, FACE_TITLE ) + 8 );
	pushClip( own );
	paragraph( own, features, 18, Paint::Soft );
	popClip();
	players( r, now, layout );
}

void drawMission( const LoadingState &now )
{
	const Campaign *campaign = TheCampaignManager->getCurrentCampaign();
	const Mission *mission = TheCampaignManager->getCurrentMission();
	backdrop();
	Rect r = progress( now );
	if( campaign == nullptr || mission == nullptr )
		return;
	std::vector<UnicodeString> goals;
	for( const AsciiString &label : mission->m_missionObjectivesLabel )
		if( const UnicodeString goal = told( label ); !goal.isEmpty() )
			goals.push_back( goal );
	r = Rect{ r.x, r.y + r.h * ( goals.empty() ? 0.4f : 0.2f ), std::min( r.w, 900.0f ), r.h };
	const UnicodeString place = told( mission->m_locationNameLabel ), side = told( campaign->m_campaignNameLabel );
	title( r, side.isEmpty() ? L"Campaign" : side.str(), place.isEmpty() ? UnicodeString( L"Your next mission" ) : place );
	if( goals.empty() )
		return;
	ModernMenus::heading( r.cutTop( 32, 10 ), L"What to do" );
	for( const UnicodeString &goal : goals )
	{
		fill( Rect{ r.x, r.y + 10, 8, 8 }, Paint::Accent );
		r.cutTop( paragraph( Rect{ r.x + 24, r.y, r.w - 24, r.h }, goal, 21 ) + 10 );
	}
}

void general( Rect r, const WideChar *who, const GeneralPersona *one )
{
	panel( r );
	r = r.inset( 28, 26 );
	text( r.cutTop( 24, 8 ), UnicodeString( who ), 18, Paint::Accent, FACE_STRONG );
	if( one == nullptr )
		return;
	portrait( r.cutTop( r.h * 0.52f, 18 ), one->getBioPortraitLarge() ? one->getBioPortraitLarge() : one->getBioPortraitSmall() );
	r.cutTop( paragraph( r, told( one->getBioName() ), 34, Paint::Paper, FACE_TITLE ) + 4 );
	r.cutTop( paragraph( r, told( one->getBioBranch() ), 18, Paint::Soft ) + 10 );
	pushClip( r );
	paragraph( r, told( one->getBioStrategy() ), 19 );
	popClip();
}

void drawChallenge( const LoadingState &now )
{
	const Campaign *campaign = TheCampaignManager->getCurrentCampaign();
	const Mission *mission = TheCampaignManager->getCurrentMission();
	backdrop();
	Rect r = progress( now );
	if( campaign == nullptr || mission == nullptr || TheChallengeGenerals == nullptr )
		return;
	title( r, L"Generals challenge", told( mission->m_locationNameLabel ) );
	const Real wide = std::min( ( r.w - 120 ) * 0.5f, 620.0f );
	const Rect versus = { r.x + r.w * 0.5f - 60, r.y, 120, r.h };
	general( Rect{ versus.x - wide, r.y, wide, r.h }, L"You", TheChallengeGenerals->getPlayerGeneralByCampaignName( campaign->m_name ) );
	general( Rect{ versus.right(), r.y, wide, r.h }, L"Against", TheChallengeGenerals->getGeneralByGeneralName( mission->m_generalName ) );
	text( versus, UnicodeString( L"vs" ), 44, Paint::Soft, FACE_TITLE, ALIGN_CENTRE );
}

void drawTransfer( const LoadingState &now )
{
	const char *const layout = "MapTransferScreen.wnd";
	backdrop();
	Rect r = { 48, 40, width() - 96, height() - 88 };
	title( r, L"Before the match", UnicodeString( L"Sending the map to those without it" ) );
	r.w = std::min( r.w, 900.0f );
	text( r.cutTop( 28 ), Gadgets::label( Gadgets::find( layout, "StaticTextCurrentFile" ) ), 18, Paint::Soft );
	text( r.cutTop( 28, 16 ), Gadgets::label( Gadgets::find( layout, "StaticTextTimeout" ) ), 18, Paint::Soft );
	Int row = 0; // as above, but of the people only
	for( Int i = 0; i < MAX_SLOTS; ++i )
	{
		const GameSlot *slot = now.game->getConstSlot( i );
		if( slot == nullptr || !slot->isHuman() )
			continue;
		Rect line = r.cutTop( 50, 8 );
		fill( line, Paint::Row, 3 );
		const MultiplayerColorDefinition *color = TheMultiplayerSettings->getColor( slot->getApparentColor() );
		fill( line.cutLeft( 6, 16 ), color ? color->getColor() : Paint::Soft );
		line.cutRight( 16 );
		text( line.cutLeft( line.w * 0.35f, 16 ), slot->getName(), 20 );
		text( line.cutRight( line.w * 0.45f, 16 ), Gadgets::label( Gadgets::find( layout, "StaticTextProgress", row ) ), 17, Paint::Soft, FACE_TEXT, ALIGN_RIGHT );
		if( Gadgets::shown( Gadgets::find( layout, "ProgressLoad", row ) ) )
			bar( Rect{ line.x, line.y + line.h * 0.5f - 3, line.w, 6 }, now.players[ i ] / 100.0f, Paint::Info );
		++row;
	}
}

Bool wanted() { return LoadScreenState().kind != LoadingState::NOTHING; }

void draw()
{
	const LoadingState &now = LoadScreenState();
	const Bool people = now.game != nullptr && TheMultiplayerSettings != nullptr;
	switch( now.kind )
	{
	case LoadingState::MATCH:
	case LoadingState::ONLINE:
		if( people )
			return drawMatch( now );
		break;
	case LoadingState::MAP_TRANSFER:
		if( people )
			return drawTransfer( now );
		break;
	case LoadingState::MISSION:
		return drawMission( now );
	case LoadingState::CHALLENGE:
		return drawChallenge( now );
	default:
		break;
	}
	drawPlain( now );
}

} // namespace

void ModernMenus::registerLoading() { ModernScreens::setLoading( draw, wanted ); }
