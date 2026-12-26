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

// GeneralsX @feature Jarrod Strachan 23/12/2026 New options screen.

// FILE: ModernOptions.cpp ////////////////////////////////////////////////////////
// Fire & Manoeuvre: every option in one place, with a search box. The original options screen
// keeps the values and does the saving; the graphics settings and those of the new screens
// themselves have no original controls and are kept by who uses them.
/////////////////////////////////////////////////////////////////////////////////

#include "PreRTS.h"

#include "GameClient/ModernMenus.h"

#include "Common/GameLOD.h"
#include "GameClient/EnhancedGraphicsOptions.h"
#include "GameClient/GadgetComboBox.h"
#include "GameClient/GadgetListBox.h"
#include "GameClient/GameText.h"
#include "GameClient/KeyDefs.h"
#include "GameClient/MetaEvent.h"
#include "GameClient/ModernGadgets.h"
#include "GameClient/ModernScreens.h"

#include <algorithm>
#include <cstring>
#include <cwctype>

using namespace ModernUI;
namespace Gadgets = ModernGadgets;
namespace Graphics = EnhancedGraphicsOptions;

namespace
{

const char *const LAYOUT = "OptionsMenu.wnd";

GameWindow *original( const char *name ) { return Gadgets::find( LAYOUT, name ); }

enum Category { CAT_GRAPHICS, CAT_DISPLAY, CAT_SOUND, CAT_CONTROLS, CAT_KEYS, CAT_GAME, CAT_INTERFACE, CAT_NETWORK, CAT_COUNT };
const WideChar *const CATEGORIES[] = { L"Graphics", L"Display", L"Sound", L"Controls", L"Keys", L"Game", L"Interface", L"Network" };

enum Kind { KIND_COMBO, KIND_CHECK, KIND_SLIDER, KIND_ENTRY, KIND_BUTTON };

// An option with a control on the original screen.
struct Original
{
	Category category;
	const char *control;
	Kind kind;
	const WideChar *label;
	const WideChar *help;
	Bool custom; // only counts while the overall detail is Custom
};

const Original ORIGINALS[] = {
	{ CAT_DISPLAY, "ComboBoxResolution", KIND_COMBO, L"Resolution", L"How many pixels the game draws. You are asked to keep it after it changes.", FALSE },
	{ CAT_DISPLAY, "ComboBoxDetail", KIND_COMBO, L"Overall detail", L"Sets the original game's detail in one go. Pick Custom to change the ones below one by one.", FALSE },
	{ CAT_DISPLAY, "ComboBoxAntiAliasing", KIND_COMBO, L"Original edge smoothing", L"The original game's edge smoothing. Temporal AA under Graphics does this better.", FALSE },
	{ CAT_DISPLAY, "SliderGamma", KIND_SLIDER, L"Brightness", L"Makes the whole picture darker or brighter.", FALSE },
	{ CAT_DISPLAY, "LowResSlider", KIND_SLIDER, L"Texture size", L"How large the original textures are. All the way right is best.", TRUE },
	{ CAT_DISPLAY, "ParticleCapSlider", KIND_SLIDER, L"Most particles", L"How many bits of smoke, fire and dust there can be at once.", TRUE },
	{ CAT_DISPLAY, "Check3DShadows", KIND_CHECK, L"Shaped shadows (original)", L"The original game's shadows in the shape of units. Sun Shadows under Graphics take their place.", TRUE },
	{ CAT_DISPLAY, "Check2DShadows", KIND_CHECK, L"Simple shadows (original)", L"Plain dark patches under small units.", TRUE },
	{ CAT_DISPLAY, "CheckCloudShadows", KIND_CHECK, L"Cloud shadows (original)", L"The original game's drifting cloud shadows.", TRUE },
	{ CAT_DISPLAY, "CheckGroundLighting", KIND_CHECK, L"Extra ground lighting", L"More light and shade on the ground.", TRUE },
	{ CAT_DISPLAY, "CheckSmoothWater", KIND_CHECK, L"Soft water edges", L"Water fades out at the shore instead of ending in a line.", TRUE },
	{ CAT_DISPLAY, "CheckExtraAnimations", KIND_CHECK, L"Extra animations", L"Small movements such as swaying trees.", TRUE },
	{ CAT_DISPLAY, "CheckNoDynamicLOD", KIND_CHECK, L"Keep detail when it gets busy", L"Off: the game draws less when the frame rate drops.", TRUE },
	{ CAT_DISPLAY, "CheckHeatEffects", KIND_CHECK, L"Heat shimmer (original)", L"The original game's shimmer above fire.", TRUE },
	{ CAT_DISPLAY, "CheckBehindBuilding", KIND_CHECK, L"Show units behind buildings", L"Draws the outline of units you cannot see because a building is in the way.", TRUE },
	{ CAT_DISPLAY, "CheckShowProps", KIND_CHECK, L"Trees and props", L"Draws trees and small things on the map.", TRUE },
	{ CAT_SOUND, "SliderMusicVolume", KIND_SLIDER, L"Music", L"How loud the music is.", FALSE },
	{ CAT_SOUND, "SliderSFXVolume", KIND_SLIDER, L"Effects", L"How loud weapons, engines and explosions are.", FALSE },
	{ CAT_SOUND, "SliderVoiceVolume", KIND_SLIDER, L"Voices", L"How loud units and announcements are.", FALSE },
	{ CAT_CONTROLS, "SliderScrollSpeed", KIND_SLIDER, L"Scroll speed", L"How fast the view moves when the pointer is at the edge of the screen.", FALSE },
	{ CAT_CONTROLS, "CheckAlternateMouse", KIND_CHECK, L"Right click gives orders", L"On: left click selects and right click orders. Off: left click does both, as in the original.", FALSE },
	{ CAT_CONTROLS, "CheckDoubleClickAttackMove", KIND_CHECK, L"Double click to attack move", L"A double click sends units there and has them fight on the way.", FALSE },
	{ CAT_CONTROLS, "CheckBoxDrawAnchor", KIND_CHECK, L"Show where scrolling began", L"Marks the place you pressed the mouse button to drag the view.", FALSE },
	{ CAT_CONTROLS, "CheckBoxMoveAnchor", KIND_CHECK, L"Let that place follow", L"The place you scroll from comes along when you drag far.", FALSE },
	{ CAT_GAME, "Retaliation", KIND_CHECK, L"Units hit back by themselves", L"Units that are shot at go after who did it.", FALSE },
	{ CAT_GAME, "CheckLanguageFilter", KIND_CHECK, L"Hide bad language", L"Replaces swear words in chat.", FALSE },
	{ CAT_GAME, "CheckBoxSaveCamera", KIND_CHECK, L"Keep your view in replays", L"Replays remember where you were looking.", FALSE },
	{ CAT_GAME, "CheckBoxUseCamera", KIND_CHECK, L"Follow the view in replays", L"A replay looks where the player looked.", FALSE },
	{ CAT_NETWORK, "ComboBoxIP", KIND_COMBO, L"Address on the local network", L"Which of this computer's addresses to use for games on your own network.", FALSE },
	{ CAT_NETWORK, "ComboBoxOnlineIP", KIND_COMBO, L"Address for online play", L"Which of this computer's addresses to use online.", FALSE },
	{ CAT_NETWORK, "TextEntryFirewallPortOverride", KIND_ENTRY, L"Firewall port", L"Only needed if your router sends one certain port to this computer.", FALSE },
	{ CAT_NETWORK, "ButtonFirewallRefresh", KIND_BUTTON, L"Check the firewall again", L"Finds out anew, at the next sign in, how your router treats games.", FALSE },
	{ CAT_NETWORK, "CheckSendDelay", KIND_CHECK, L"Send delay", L"Waits a little between packets. Try it if you lose the connection when a match starts.", FALSE },
	{ CAT_NETWORK, "TextEntryHTTPProxy", KIND_ENTRY, L"Web proxy", L"Only needed on networks that ask for one.", FALSE },
};

// An option of the new screens themselves.
struct Own
{
	ModernScreens::Option option;
	const WideChar *label;
	const WideChar *help;
	Int low, high; // 0 and 1: a switch
	const WideChar *unit;
};

const Own OWN[] = {
	{ ModernScreens::OPTION_LAYOUT, L"New layout", L"Off: the menus and the bar at the bottom look and work as in the original game.", 0, 1, L"" },
	{ ModernScreens::OPTION_SIZE, L"Size of all controls", L"Makes everything on the screens and in a match smaller or larger.", 80, 110, L"%" },
	{ ModernScreens::OPTION_MAP, L"Map size", L"How large the map in the corner is in a match.", 0, 100, L"%" },
	{ ModernScreens::OPTION_DARKNESS, L"Panel darkness", L"How much of the battlefield shows through the panels in a match.", 50, 100, L"%" },
	{ ModernScreens::OPTION_HEALTH_BARS, L"Health bars on everything", L"On: every unit and building you can see has its bar. Off: only what is selected or under the pointer.", 0, 1, L"" },
	{ ModernScreens::OPTION_WARNINGS, L"Show where you are under attack", L"A mark at the edge of the screen points to what is being shot at out of view.", 0, 1, L"" },
	{ ModernScreens::OPTION_AUTOSAVE, L"Autosave", L"Saves by itself this often while you play alone. The newest three are kept. 0 turns it off.", 0, 20, L" minutes" },
};

Int s_category = CAT_GRAPHICS;
Int s_tab = 0;
UnicodeString s_search;
UnicodeString s_helpTitle, s_help; // of the option under the pointer, or the last that was
const MetaMapRec *s_waiting = nullptr; // for a key to be pressed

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

class Rows
{
public:
	explicit Rows( const Rect &view ) : m_view( view ), m_place( beginScroll( s_search.isEmpty() ? "options" + std::to_string( s_category ) + "/" + std::to_string( s_tab ) : std::string( "options/found" ), view ) ), m_y( m_place.y ) {}
	~Rows() { endScroll( m_y - m_place.y ); }

	// FALSE: it is out of sight, or not searched for. where: the room for its control.
	Bool next( const UnicodeString &label, const UnicodeString &help, Rect &where, Bool able = TRUE )
	{
		if( !s_search.isEmpty() && !contains( label, s_search ) && !contains( help, s_search ) )
			return FALSE;
		++m_count;
		const Rect line = { m_place.x, m_y, m_place.w, 50 };
		m_y += 54;
		if( line.bottom() < m_view.y || line.y > m_view.bottom() )
			return FALSE;
		const Bool hot = line.has( mouseX(), mouseY() ) && m_view.has( mouseX(), mouseY() );
		fill( line, hot ? Paint::RowHot : Paint::Row, 4 );
		if( hot )
		{
			s_helpTitle = label;
			s_help = help;
		}
		Rect in = line.inset( 16, 0 );
		where = in.cutRight( in.w * 0.54f, 14 ).inset( 0, 6 );
		text( in, label, 18, able ? Paint::Paper : Paint::Soft );
		return TRUE;
	}
	Int count() const { return m_count; }
	void note( const WideChar *says )
	{
		m_y += paragraph( Rect{ m_place.x + 16, m_y + 6, m_place.w - 32, 60 }, UnicodeString( says ), 17, Paint::Soft ) + 16;
	}

private:
	Rect m_view, m_place;
	Real m_y;
	Int m_count = 0;
};

void amount( Rect where, const std::string &id, Real low, Real high, Int value, const UnicodeString &shown, Bool enabled, std::function<void( Int )> set, Real room = 96 )
{
	text( where.cutRight( room, 10 ), shown, 16, enabled ? Paint::Paper : Paint::Soft, FACE_STRONG, ALIGN_RIGHT );
	Real at = (Real)value;
	if( slider( id, where, low, high, at, enabled ) )
		set( REAL_TO_INT( at + 0.5f ) );
}

void graphicsRow( Rows &rows, Int tab, Int index )
{
	const Graphics::Setting now = Graphics::setting( tab, index );
	Rect where;
	UnicodeString help( now.help );
	if( !now.able )
	{
		help = now.reason;
		help.concat( L"\n\n" );
		help.concat( now.help );
	}
	if( !rows.next( TheGameText->fetch( now.label ), help, where, now.able ) )
		return;
	const std::string id = "gfx" + std::to_string( tab ) + "/" + std::to_string( index );
	// GeneralsX @feature Jarrod Strachan 25/12/2026 What this computer cannot draw says so instead of doing nothing.
	if( !now.able )
	{
		text( where, now.why, 16, Paint::Soft, FACE_TEXT, ALIGN_RIGHT );
		return;
	}
	Rect left = where.cutLeft( where.w * 0.48f, 16 );
	if( now.levels )
	{
		Int level = now.level;
		if( segments( id, left, { UnicodeString( L"Off" ), UnicodeString( L"Low" ), UnicodeString( L"Mid" ), UnicodeString( L"High" ) }, level, 15 ) )
		{
			later( [=]() { Graphics::change( tab, index, level, now.strength ); } );
		}
	}
	else
	{
		Bool on = now.level != 0;
		if( toggle( id, left.cutRight( 64 ), on ) )
		{
			later( [=]() { Graphics::change( tab, index, on, now.strength ); } );
		}
	}
	if( now.strength >= 0 )
	{
		UnicodeString shown;
		shown.format( L"%d%%", now.strength );
		amount( where, id + "/strength", 0, now.most, now.strength, shown, now.level > 0, [=]( Int to ) {
			// 100 is the standard look, so it is easy to come back to.
			const Int strength = to > 94 && to < 106 ? 100 : to;
			later( [=]() { Graphics::change( tab, index, now.level, strength ); } );
		}, 50 );
	}
}

Bool isCustom()
{
	Int at = -1;
	if( GameWindow *detail = original( "ComboBoxDetail" ) )
		GadgetComboBoxGetSelectedPos( detail, &at );
	return at == STATIC_GAME_LOD_CUSTOM;
}

void originalRow( Rows &rows, const Original &what, Bool custom )
{
	GameWindow *window = original( what.control );
	Rect where;
	if( window == nullptr || !Gadgets::shown( window ) || !rows.next( UnicodeString( what.label ), UnicodeString( what.help ), where ) )
		return;
	if( what.custom && !custom )
	{
		text( where, UnicodeString( L"Set by the overall detail" ), 15, Paint::Soft, FACE_TEXT, ALIGN_RIGHT );
		return;
	}
	switch( what.kind )
	{
		case KIND_COMBO: Gadgets::combo( where, window ); break;
		case KIND_CHECK: Gadgets::check( where.cutRight( 64 ), window ); break;
		case KIND_SLIDER: Gadgets::slider( where, window ); break;
		case KIND_ENTRY: Gadgets::entry( where, window, UnicodeString( L"Not set" ) ); break;
		case KIND_BUTTON: Gadgets::button( where.cutRight( 140 ), window, UnicodeString( L"Check" ) ); break;
	}
}

void ownRow( Rows &rows, const Own &what )
{
	Rect where;
	if( !rows.next( UnicodeString( what.label ), UnicodeString( what.help ), where ) )
		return;
	const ModernScreens::Option option = what.option;
	const Int now = ModernScreens::option( option );
	const std::string id = "own" + std::to_string( (Int)option );
	if( what.low == 0 && what.high == 1 )
	{
		Bool on = now != 0;
		if( toggle( id, where.cutRight( 64 ), on ) )
			later( [=]() { ModernScreens::setOption( option, on ); } );
		return;
	}
	UnicodeString shown;
	shown.format( L"%d%ls", now, what.unit );
	// The size changes what is under the pointer, so it waits until the button is let go.
	static Int s_sizing = 0;
	if( option == ModernScreens::OPTION_SIZE )
	{
		const Bool sizing = s_sizing != 0;
		if( sizing )
			shown.format( L"%d%ls", s_sizing, what.unit );
		amount( where, id, (Real)what.low, (Real)what.high, sizing ? s_sizing : now, shown, TRUE, []( Int to ) { s_sizing = to; } );
		if( sizing && !buttonDown() )
		{
			const Int to = s_sizing;
			s_sizing = 0;
			later( [=]() { ModernScreens::setOption( option, to ); } );
		}
		return;
	}
	amount( where, id, (Real)what.low, (Real)what.high, now, shown, TRUE, [=]( Int to ) {
		later( [=]() { ModernScreens::setOption( option, to ); } );
	} );
}

// ---- keys

UnicodeString nameOf( const MetaMapRec *rec )
{
	UnicodeString name;
	if( BitIsSet( rec->m_modState, CTRL ) )
		name.concat( L"Ctrl + " );
	if( BitIsSet( rec->m_modState, ALT ) )
		name.concat( L"Alt + " );
	if( BitIsSet( rec->m_modState, SHIFT ) )
		name.concat( L"Shift + " );
	for( const LookupListRec *key = KeyNames; key->name; ++key )
		if( key->value == rec->m_key )
		{
			const char *plain = strncmp( key->name, "KEY_", 4 ) == 0 ? key->name + 4 : key->name;
			UnicodeString wide;
			wide.translate( AsciiString( plain ) );
			name.concat( wide );
			return name;
		}
	return UnicodeString( L"None" );
}

Bool isModifier( UnsignedByte key )
{
	return key == KEY_LSHIFT || key == KEY_RSHIFT || key == KEY_LCTRL || key == KEY_RCTRL || key == KEY_LALT || key == KEY_RALT || key == KEY_CAPS;
}

Bool canBeAssigned( UnsignedByte which )
{
	for( const LookupListRec *key = KeyNames; key->name; ++key )
		if( key->value == which )
			return which != KEY_NONE;
	return FALSE;
}

void keyRows( Rows &rows )
{
	UnsignedByte key = KEY_NONE;
	Int mods = 0;
	while( s_waiting != nullptr && struck( key, mods ) )
	{
		if( isModifier( key ) )
			continue;
		if( key != KEY_ESC && canBeAssigned( key ) )
		{
			const MetaMapRec *other = TheMetaMap->assignKey( s_waiting, (MappableKeyType)key, (MappableKeyModState)mods );
			s_helpTitle = s_waiting->m_displayName;
			s_help.clear();
			if( other != nullptr )
				s_help.format( L"That key was in use, so the two have changed places: %ls now has %ls.", other->m_displayName.str(), nameOf( other ).str() );
		}
		s_waiting = nullptr;
	}
	for( const MetaMapRec *rec = TheMetaMap ? TheMetaMap->getFirstMetaMapRec() : nullptr; rec != nullptr; rec = rec->m_next )
	{
		Rect where;
		if( rec->m_displayName.isEmpty() || !rows.next( rec->m_displayName, rec->m_description, where ) )
			continue;
		const Bool waiting = rec == s_waiting;
		if( button( "key" + std::to_string( (Int)rec->m_meta ), where.cutRight( 230 ), waiting ? UnicodeString( L"Press a key" ) : nameOf( rec ), waiting ? BUTTON_ACCENT : BUTTON_PLAIN, TRUE, 16 ) )
			s_waiting = waiting ? nullptr : rec;
	}
}

void side( Rect r )
{
	panel( r );
	r = r.inset( 22, 20 );
	Rect foot = r.cutBottom( 58, 16 );
	if( button( "options/done", foot, UnicodeString( L"Done" ), BUTTON_ACCENT ) )
		later( []() {
			// The original writes the file as it was when it was opened, so ours goes in after it.
			Gadgets::press( original( "ButtonAccept" ) );
			ModernScreens::saveOptions();
			ModernMenus::layoutChanged();
			if( TheMetaMap )
				TheMetaMap->savePlayerKeys();
		} );
	if( s_category == CAT_GRAPHICS && s_search.isEmpty() && Graphics::ready() )
	{
		ModernMenus::heading( r.cutTop( 30, 8 ), L"Quality" );
		const Rect all = r.cutTop( 44, 10 );
		static const WideChar *const names[] = { L"Fast", L"Balanced", L"Best" };
		for( Int i = 0; i < 3; ++i )
			if( button( std::string( "preset" ) + std::to_string( i ), all.column( i, 3, 8 ), UnicodeString( names[ i ] ), BUTTON_PLAIN, TRUE, 15 ) )
			{
				later( [i]() { Graphics::usePreset( (Graphics::Preset)i ); } );
				}
		if( button( "prepare", r.cutBottom( 46, 14 ), Graphics::prepareLabel(), BUTTON_PLAIN, TRUE, 15 ) )
			later( []() { Graphics::pressPrepare(); } );
		r.cutTop( 14 );
	}
	else if( s_category == CAT_KEYS && s_search.isEmpty() )
	{
		if( button( "keys/standard", r.cutBottom( 46, 14 ), UnicodeString( L"All keys back to standard" ) ) )
			later( []() { TheMetaMap->restoreKeys(); } );
	}
	else if( GameWindow *defaults = original( "ButtonDefaults" ) )
		Gadgets::button( r.cutBottom( 46, 14 ), defaults, UnicodeString( L"Back to the standard settings" ) );
	if( s_help.isEmpty() )
		paragraph( r, UnicodeString( L"Point at an option to see what it does. On a strength bar 100% is the standard look." ), 17, Paint::Soft );
	else
	{
		r.cutTop( paragraph( r, s_helpTitle, 25, Paint::Paper, FACE_TITLE ) + 8 );
		paragraph( r, s_help, 17, Paint::Soft );
	}
}

void draw()
{
	if( ModernScreens::fresh() )
	{
		s_search.clear();
		s_help.clear();
		s_waiting = nullptr;
	}
	Rect r = ModernMenus::page( UnicodeString( L"Options" ), nullptr, TRUE );
	// Back leaves everything as it was.
	if( button( "options/back", Rect{ 48, 13, 110, 46 }, UnicodeString( L"Cancel" ) ) || ( !typing() && s_waiting == nullptr && pressed( KEY_ESC ) ) )
		later( []() {
			ModernScreens::forgetOptions();
			ModernMenus::layoutChanged();
			if( TheMetaMap )
			{
				TheMetaMap->restoreKeys();
				TheMetaMap->loadPlayerKeys();
			}
			Gadgets::press( original( "ButtonBack" ) );
		} );
	entry( "options/search", Rect{ width() - 48 - 380, 14, 380, 44 }, s_search, UnicodeString( L"Find an option" ) );

	side( r.cutRight( std::clamp( r.w * 0.25f, 310.0f, 400.0f ), 24 ) );
	Rect left = r.cutLeft( 190, 24 );
	for( Int i = 0; i < CAT_COUNT; ++i )
		if( button( std::string( "category" ) + std::to_string( i ), left.cutTop( 50, 6 ), UnicodeString( CATEGORIES[ i ] ), s_search.isEmpty() && i == s_category ? BUTTON_ON : BUTTON_QUIET ) )
		{
			s_category = i;
			s_search.clear();
		}
	panel( r );
	r = r.inset( 18, 16 );
	const Bool found = !s_search.isEmpty(), custom = isCustom();
	if( !found && s_category == CAT_GRAPHICS && Graphics::ready() )
	{
		std::vector<UnicodeString> tabs;
		for( Int i = 0; i < Graphics::tabCount(); ++i )
			tabs.push_back( TheGameText->fetch( Graphics::tabLabel( i ) ) );
		segments( "graphics/tabs", r.cutTop( 42, 14 ), tabs, s_tab, 16 );
		text( r.cutTop( 24, 10 ).inset( 16, 0 ), Graphics::modeLine(), 16, Paint::Soft );
	}
	Rows rows( r );
	if( Graphics::ready() )
		for( Int tab = 0; tab < Graphics::tabCount(); ++tab )
			for( Int i = 0; ( found || ( s_category == CAT_GRAPHICS && tab == s_tab ) ) && i < Graphics::settingCount( tab ); ++i )
				graphicsRow( rows, tab, i );
	for( const Original &one : ORIGINALS )
		if( found || one.category == s_category )
			originalRow( rows, one, custom );
	if( found || s_category == CAT_KEYS )
		keyRows( rows );
	for( const Own &one : OWN )
		if( found || s_category == CAT_INTERFACE )
			ownRow( rows, one );
	if( found && rows.count() == 0 )
		rows.note( L"No option by that name." );
	if( !found && s_category == CAT_NETWORK && !Gadgets::usable( original( "ComboBoxIP" ) ) )
		rows.note( L"Most of these cannot change during a match." );
}

} // namespace

void ModernMenus::registerOptions()
{
	ModernScreens::add( "Menus/OptionsMenu.wnd", draw );
}
