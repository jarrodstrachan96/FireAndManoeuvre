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

// GeneralsX @feature Jarrod Strachan 23/12/2026 Draws and handles the controls of the new screens.

// FILE: ModernUI.cpp ///////////////////////////////////////////////////////////
// See ModernUI.h.
/////////////////////////////////////////////////////////////////////////////////

#include "PreRTS.h"

#include "GameClient/ModernUI.h"

#include "GameClient/Display.h"
#include "GameClient/DisplayString.h"
#include "GameClient/DisplayStringManager.h"
#include "GameClient/GameFont.h"
#include "GameClient/Image.h"
#include "GameClient/KeyDefs.h"
#include "GameClient/Keyboard.h"
#include "PlatformPaths.h"

#include <algorithm>
#include <cmath>
#include <cwctype>
#include <map>

namespace ModernUI
{
namespace
{

const Real DESIGN_HEIGHT = 900.0f;
const Real CORNER = 4.0f;
const Real LINE = 1.3f;         // height of a line of text to its size
const UnsignedInt KEEP = 240;   // frames an unused piece of text stays made up
const UnsignedInt BLINK = 500;  // milliseconds a caret is on, and off

struct Lines
{
	std::vector<UnicodeString> text;
	UnsignedInt used = 0;
};

struct Made
{
	DisplayString *string;
	Int width, height;
	UnsignedInt used;
};

struct Event
{
	GameWindowMessage message;
	Real x, y;
	Bool shift;
};

struct Struck
{
	UnsignedByte key;
	UnsignedInt state;
	WideChar character;
	Bool taken;
};

struct Scroll
{
	Real at = 0, content = 0;
	Rect view = {};
};

struct State
{
	Real size = 1;                 // the player's own setting
	Real scale = 1;                // display pixels to a design unit
	Real mx = -1, my = -1;
	Bool down = FALSE;             // left button, as the screen sees it
	UnsignedInt frame = 0;
	Bool asleep = FALSE;

	std::vector<Event> came;       // since the last frame
	std::vector<Event> now;        // being handed out this frame
	std::vector<Struck> keysCame, keysNow;
	std::vector<Event> nowKept; // withheld, see withhold()
	std::vector<Struck> keysKept;
	Real wheelKept = 0, mxKept = 0, myKept = 0;
	Bool withheld = FALSE;
	Real wheelCame = 0, wheelNow = 0;

	std::string held, held2;       // control the left / right button went down on
	std::string focused;
	Int caret = 0;
	std::string open;              // drop-down that is showing its list
	Rect openAt = {};              // where that list is, so that nothing under it reacts
	Bool openSeen = FALSE;
	Bool focusedSeen = FALSE;

	std::vector<Rect> solids, solidsNow; // of the last finished frame / of this one
	std::vector<Rect> clips;
	std::map<std::string, Scroll> scrolls;
	std::vector<std::string> scrolling;

	std::vector<std::function<void()>> after; // drawn on top of the screen
	std::vector<std::function<void()>> todo;
	std::map<std::pair<GameFont *, std::wstring>, Made> strings;
	std::map<std::pair<Int, Int>, GameFont *> fonts;
	std::map<std::pair<std::wstring, Int>, Lines> lines;
};

State s;

Int px( Real v ) { return (Int)std::lround( v * s.scale ); }

Rect meet( const Rect &a, const Rect &b )
{
	const Real x = std::max( a.x, b.x ), y = std::max( a.y, b.y );
	return Rect{ x, y, std::max( 0.0f, std::min( a.right(), b.right() ) - x ), std::max( 0.0f, std::min( a.bottom(), b.bottom() ) - y ) };
}

Rect clip()
{
	return s.clips.empty() ? Rect{ 0, 0, width(), height() } : s.clips.back();
}

// A filled area in display pixels, kept inside the clip.
void fillPixels( Int x0, Int y0, Int x1, Int y1, Color color )
{
	const Rect c = clip();
	x0 = std::max( x0, px( c.x ) );
	y0 = std::max( y0, px( c.y ) );
	x1 = std::min( x1, px( c.right() ) );
	y1 = std::min( y1, px( c.bottom() ) );
	if( x1 > x0 && y1 > y0 )
		TheDisplay->drawFillRect( x0, y0, x1 - x0, y1 - y0, (UnsignedInt)color );
}

const char *const FONTS[] = { "barlowmedium", "barlowsemibold", "barlowcondensedsemibold" };

// Only those that come with the game: for any other the system would put in one of its own choice.
Bool haveFonts()
{
	static const Bool have = []() {
		char path[ 1024 ];
		for( const char *const &name : FONTS )
			if( !Platform::FindLocalFontFile( &name, 1, path, sizeof( path ) ) )
				return FALSE;
		return TRUE;
	}();
	return have;
}

GameFont *fontOf( Real size, Face face )
{
	const Bool own = haveFonts();
	if( !own )
		size *= face == FACE_TITLE ? 0.78f : 0.92f; // Arial is the wider one
	// Points, for the font library reckons with 96 of its pixels to 72 of them.
	const Int points = std::max( 5, (Int)std::lround( size * s.scale * 0.75f ) );
	GameFont *&font = s.fonts[ std::make_pair( points, (Int)face ) ];
	if( font == nullptr && TheFontLibrary != nullptr )
		font = TheFontLibrary->getFont( own ? FONTS[ face ] : "Arial", points, !own && face != FACE_TEXT );
	return font;
}

Made *make( const UnicodeString &what, Real size, Face face )
{
	GameFont *font = fontOf( size, face );
	if( font == nullptr || what.isEmpty() || TheDisplayStringManager == nullptr )
		return nullptr;
	std::wstring name;
	for( Int i = 0; i < what.getLength(); ++i )
		name.push_back( (wchar_t)what.getCharAt( i ) );
	const auto place = std::make_pair( font, name );
	auto at = s.strings.find( place );
	if( at == s.strings.end() )
	{
		Made made = {};
		made.string = TheDisplayStringManager->newDisplayString();
		if( made.string == nullptr )
			return nullptr;
		made.string->setFont( font );
		made.string->setText( what );
		made.string->getSize( &made.width, &made.height );
		at = s.strings.emplace( place, made ).first;
	}
	at->second.used = s.frame;
	return &at->second;
}

// The engine's own wrapping begins every further line with the space it broke at.
const Lines &wrapped( const UnicodeString &what, Real size, Face face, Int room )
{
	std::wstring name = std::to_wstring( px( size * 16 ) ) + L"/" + std::to_wstring( (Int)face ) + L"/";
	for( Int i = 0; i < what.getLength(); ++i )
		name.push_back( (wchar_t)what.getCharAt( i ) );
	Lines &lines = s.lines[ std::make_pair( name, room ) ];
	lines.used = s.frame;
	if( !lines.text.empty() || what.isEmpty() )
		return lines;
	UnicodeString line, word;
	const auto wordEnds = [&]() {
		if( word.isEmpty() )
			return;
		UnicodeString longer = line;
		if( !longer.isEmpty() )
			longer.concat( L' ' );
		longer.concat( word );
		const Made *made = make( longer, size, face );
		if( made != nullptr && made->width > room && !line.isEmpty() )
		{
			lines.text.push_back( line );
			line = word;
		}
		else
			line = longer;
		word.clear();
	};
	for( Int i = 0; i < what.getLength(); ++i )
	{
		const WideChar c = what.getCharAt( i );
		if( c != L' ' && c != L'\n' )
		{
			word.concat( c );
			continue;
		}
		wordEnds();
		if( c == L'\n' )
		{
			lines.text.push_back( line );
			line.clear();
		}
	}
	wordEnds();
	lines.text.push_back( line );
	return lines;
}

void show( Made *made, Int x, Int y, Color color )
{
	const Rect c = clip();
	IRegion2D region;
	region.lo.x = px( c.x );
	region.lo.y = px( c.y );
	region.hi.x = px( c.right() );
	region.hi.y = px( c.bottom() );
	if( x >= region.hi.x || y >= region.hi.y || x + made->width <= region.lo.x || y + made->height <= region.lo.y )
		return;
	made->string->setClipRegion( &region );
	made->string->draw( x, y, color, 0 );
}

Bool reachable( const Rect &r )
{
	const Rect seen = meet( r, clip() );
	if( !seen.has( s.mx, s.my ) )
		return FALSE;
	return s.open.empty() || !s.openAt.has( s.mx, s.my );
}

void dropStrings( Bool all )
{
	for( auto at = s.strings.begin(); at != s.strings.end(); )
	{
		if( all || s.frame - at->second.used > KEEP )
		{
			if( TheDisplayStringManager != nullptr )
				TheDisplayStringManager->freeDisplayString( at->second.string );
			at = s.strings.erase( at );
		}
		else
			++at;
	}
	for( auto at = s.lines.begin(); at != s.lines.end(); )
		at = all || s.frame - at->second.used > KEEP ? s.lines.erase( at ) : std::next( at );
}

Color faceOf( ButtonLook look, const Press &p, Bool enabled )
{
	const Bool hot = enabled && p.hot;
	switch( look )
	{
		case BUTTON_ACCENT: return hot ? Paint::AccentHot : Paint::Accent;
		case BUTTON_ON:     return Paint::Paper;
		case BUTTON_QUIET:  return hot ? Paint::RowHot : 0;
		default:            return fade( Paint::Paper, hot ? 0.2f : 0.1f );
	}
}

} // namespace

// ---- rectangles

Rect Rect::cutTop( Real size, Real gap )
{
	const Rect cut = { x, y, w, size };
	y += size + gap;
	h -= size + gap;
	return cut;
}

Rect Rect::cutBottom( Real size, Real gap )
{
	const Rect cut = { x, y + h - size, w, size };
	h -= size + gap;
	return cut;
}

Rect Rect::cutLeft( Real size, Real gap )
{
	const Rect cut = { x, y, size, h };
	x += size + gap;
	w -= size + gap;
	return cut;
}

Rect Rect::cutRight( Real size, Real gap )
{
	const Rect cut = { x + w - size, y, size, h };
	w -= size + gap;
	return cut;
}

Rect Rect::column( Int index, Int count, Real gap ) const
{
	const Real each = ( w - gap * ( count - 1 ) ) / count;
	return Rect{ x + index * ( each + gap ), y, each, h };
}

Rect Rect::row( Int index, Int count, Real gap ) const
{
	const Real each = ( h - gap * ( count - 1 ) ) / count;
	return Rect{ x, y + index * ( each + gap ), w, each };
}

Color fade( Color color, Real alpha )
{
	const UnsignedInt c = (UnsignedInt)color;
	const UnsignedInt a = (UnsignedInt)std::lround( ( c >> 24 ) * std::clamp( alpha, 0.0f, 1.0f ) );
	return (Color)( ( a << 24 ) | ( c & 0x00FFFFFF ) );
}

// ---- the frame

Real width() { return TheDisplay->getWidth() / s.scale; }
Real height() { return TheDisplay->getHeight() / s.scale; }
Real pixels() { return s.scale; }
void setControlSize( Real factor ) { s.size = std::clamp( factor, 0.8f, 1.1f ); }
Bool buttonDown() { return s.down; }
Real mouseX() { return s.mx; }
Real mouseY() { return s.my; }

void begin()
{
	++s.frame;
	s.scale = std::max( 0.25f, TheDisplay->getHeight() / DESIGN_HEIGHT * s.size );
	s.now.swap( s.came );
	s.came.clear();
	s.keysNow.swap( s.keysCame );
	s.keysCame.clear();
	s.wheelNow = s.wheelCame;
	s.wheelCame = 0;
	s.solidsNow.clear();
	s.clips.clear();
	s.scrolling.clear();
	s.after.clear();
	s.openSeen = FALSE;
	s.focusedSeen = FALSE;
	s.asleep = FALSE;
	// A click anywhere but on the open list closes it, and does nothing else.
	if( !s.open.empty() )
	{
		for( const Event &e : s.now )
			if( e.message == GWM_LEFT_DOWN && !s.openAt.has( e.x, e.y ) )
			{
				s.open.clear();
				s.now.clear();
				break;
			}
	}
}

namespace
{

void drawAfter()
{
	// By number, for a list may want something drawn above itself.
	for( size_t i = 0; i < s.after.size(); ++i )
	{
		s.clips.clear();
		const std::function<void()> what = s.after[ i ];
		what();
	}
	s.after.clear();
	s.clips.clear();
}

} // namespace

void withhold()
{
	s.open.clear();
	s.nowKept.swap( s.now );
	s.keysKept.swap( s.keysNow );
	s.wheelKept = s.wheelNow;
	s.now.clear();
	s.keysNow.clear();
	s.wheelNow = 0;
	s.mxKept = s.mx;
	s.myKept = s.my;
	s.mx = s.my = -10000; // nor does anything light up under the pointer
	s.withheld = s.asleep = TRUE;
}

void handOut()
{
	if( !s.withheld )
		return;
	drawAfter();
	s.now.swap( s.nowKept );
	s.keysNow.swap( s.keysKept );
	s.wheelNow = s.wheelKept;
	s.mx = s.mxKept;
	s.my = s.myKept;
	s.nowKept.clear();
	s.keysKept.clear();
	s.asleep = FALSE;
	s.withheld = FALSE;
}

void end()
{
	drawAfter();
	if( !s.openSeen )
		s.open.clear();
	// GeneralsX @bugfix Jarrod Strachan 26/12/2026 A box to write in that went away with its screen kept every key to itself
	if( !s.focusedSeen )
		s.focused.clear();
	for( const Event &e : s.now )
	{
		if( e.message == GWM_LEFT_UP )
			s.held.clear();
		if( e.message == GWM_RIGHT_UP )
			s.held2.clear();
	}
	s.solids.swap( s.solidsNow );
	dropStrings( FALSE );
}

void later( std::function<void()> what ) { s.todo.push_back( std::move( what ) ); }

void update()
{
	std::vector<std::function<void()>> todo;
	todo.swap( s.todo );
	for( const std::function<void()> &what : todo )
		what();
}

void reset()
{
	dropStrings( TRUE );
	s.fonts.clear();
	s.came.clear();
	s.now.clear();
	s.keysCame.clear();
	s.keysNow.clear();
	s.held.clear();
	s.held2.clear();
	s.focused.clear();
	s.open.clear();
	s.scrolls.clear();
	s.solids.clear();
	s.todo.clear();
	s.down = FALSE;
}

// ---- drawing

void fill( const Rect &r, Color color, Real corner )
{
	if( ( (UnsignedInt)color >> 24 ) == 0 )
		return;
	const Int x0 = px( r.x ), y0 = px( r.y ), x1 = px( r.right() ), y1 = px( r.bottom() );
	const Int c = std::min( px( corner ), std::min( x1 - x0, y1 - y0 ) / 2 );
	if( c <= 0 )
	{
		fillPixels( x0, y0, x1, y1, color );
		return;
	}
	for( Int i = 0; i < c; ++i )
	{
		const Real up = c - i - 0.5f;
		const Int in = c - (Int)std::lround( std::sqrt( std::max( 0.0f, (Real)c * c - up * up ) ) );
		fillPixels( x0 + in, y0 + i, x1 - in, y0 + i + 1, color );
		fillPixels( x0 + in, y1 - i - 1, x1 - in, y1 - i, color );
	}
	fillPixels( x0, y0 + c, x1, y1 - c, color );
}

void outline( const Rect &r, Color color, Real thickness )
{
	const Int x0 = px( r.x ), y0 = px( r.y ), x1 = px( r.right() ), y1 = px( r.bottom() );
	const Int t = std::max( 1, px( thickness ) );
	fillPixels( x0, y0, x1, y0 + t, color );
	fillPixels( x0, y1 - t, x1, y1, color );
	fillPixels( x0, y0 + t, x0 + t, y1 - t, color );
	fillPixels( x1 - t, y0 + t, x1, y1 - t, color );
}

void fadeAcross( const Rect &r, Color left, Color right )
{
	const Rect seen = meet( r, clip() );
	if( seen.w <= 0 || seen.h <= 0 )
		return;
	const Int middle = px( seen.y + seen.h * 0.5f );
	TheDisplay->drawLine( px( seen.x ), middle, px( seen.right() ), middle, seen.h * s.scale + 1.0f, (UnsignedInt)left, (UnsignedInt)right );
}

void panel( const Rect &r )
{
	fill( r, Paint::Panel, CORNER );
	outline( r, Paint::Line );
	solid( r );
}

void picture( const Rect &r, const Image *image, Real alpha )
{
	if( image == nullptr )
	{
		fill( r, Paint::Card );
		return;
	}
	const Rect c = clip();
	IRegion2D region;
	region.lo.x = px( c.x );
	region.lo.y = px( c.y );
	region.hi.x = px( c.right() );
	region.hi.y = px( c.bottom() );
	TheDisplay->setClipRegion( &region );
	TheDisplay->drawImage( image, px( r.x ), px( r.y ), px( r.right() ), px( r.bottom() ), fade( (Color)0xFFFFFFFF, alpha ) );
	TheDisplay->enableClipping( FALSE );
}

void bar( const Rect &r, Real part, Color color )
{
	fill( r, Paint::Track );
	fill( Rect{ r.x, r.y, r.w * std::clamp( part, 0.0f, 1.0f ), r.h }, color );
}

void line( Real x1, Real y1, Real x2, Real y2, Real thickness, Color color )
{
	const Rect c = clip();
	if( std::max( x1, x2 ) < c.x || std::max( y1, y2 ) < c.y || std::min( x1, x2 ) > c.right() || std::min( y1, y2 ) > c.bottom() )
		return;
	TheDisplay->drawLine( px( x1 ), px( y1 ), px( x2 ), px( y2 ), std::max( 1.0f, thickness * s.scale ), (UnsignedInt)color );
}

Real textWidth( const UnicodeString &what, Real size, Face face )
{
	const Made *made = make( what, size, face );
	return made ? made->width / s.scale : 0;
}

void text( const Rect &r, const UnicodeString &what, Real size, Color color, Face face, Align align )
{
	Made *made = make( what, size, face );
	if( made == nullptr )
		return;
	const Int room = std::max( 0, px( r.w ) );
	if( made->width > room + 1 )
	{
		// As much as fits, with dots.
		Int low = 0, high = what.getLength();
		Made *best = nullptr;
		while( low < high )
		{
			const Int count = ( low + high + 1 ) / 2;
			UnicodeString part = what;
			part.truncateTo( count );
			part.concat( L"..." );
			Made *tried = make( part, size, face );
			if( tried != nullptr && tried->width <= room )
			{
				low = count;
				best = tried;
			}
			else
				high = count - 1;
		}
		if( best == nullptr )
			return;
		made = best;
	}
	Int x = px( r.x );
	if( align == ALIGN_CENTRE )
		x += ( room - made->width ) / 2;
	else if( align == ALIGN_RIGHT )
		x += room - made->width;
	show( made, x, px( r.y ) + ( px( r.h ) - made->height ) / 2, color );
}

Real paragraph( const Rect &r, const UnicodeString &what, Real size, Color color, Face face )
{
	const Lines &lines = wrapped( what, size, face, std::max( 1, px( r.w ) ) );
	Int y = px( r.y );
	const Int step = (Int)std::lround( size * s.scale * LINE );
	for( const UnicodeString &one : lines.text )
	{
		if( Made *made = make( one, size, face ) )
			show( made, px( r.x ), y + ( step - made->height ) / 2, color );
		y += step;
	}
	return ( y - px( r.y ) ) / s.scale;
}

void pushClip( const Rect &r ) { s.clips.push_back( meet( r, clip() ) ); }

void setAsleep( Bool asleep ) { s.asleep = asleep || s.withheld; }

Bool isAsleep() { return s.asleep; }

void popClip()
{
	if( !s.clips.empty() )
		s.clips.pop_back();
}

// ---- controls

void solid( const Rect &r )
{
	const Rect seen = meet( r, clip() );
	if( seen.w > 0 && seen.h > 0 )
		s.solidsNow.push_back( seen );
}

Press touch( const std::string &id, const Rect &r, Bool enabled )
{
	Press p;
	solid( r );
	if( !enabled || s.asleep )
		return p;
	p.hot = reachable( r ) && ( s.held.empty() || s.held == id );
	const Rect seen = meet( r, clip() );
	const Bool covered = !s.open.empty();
	for( const Event &e : s.now )
	{
		const Bool inside = seen.has( e.x, e.y ) && !( covered && s.openAt.has( e.x, e.y ) );
		switch( e.message )
		{
			case GWM_LEFT_DOWN:
				if( inside )
					s.held = id;
				break;
			case GWM_LEFT_UP:
				if( inside && s.held == id )
				{
					p.left = TRUE;
					p.shift = e.shift;
				}
				break;
			case GWM_RIGHT_DOWN:
				if( inside )
					s.held2 = id;
				break;
			case GWM_RIGHT_UP:
				if( inside && s.held2 == id )
					p.right = TRUE;
				break;
			default:
				break;
		}
	}
	p.held = s.held == id && s.down;
	return p;
}

Press button( const std::string &id, const Rect &r, const UnicodeString &label, ButtonLook look, Bool enabled, Real size )
{
	const Press p = touch( id, r, enabled );
	const Real seen = enabled ? 1.0f : 0.42f;
	fill( r, fade( faceOf( look, p, enabled ), seen ), CORNER );
	if( look == BUTTON_PLAIN )
		outline( r, fade( Paint::Paper, 0.22f * seen ) );
	const Bool dark = look == BUTTON_ACCENT || look == BUTTON_ON;
	const Rect in = r.inset( std::min( 12.0f, r.w * 0.08f ), 0 );
	text( p.held && p.hot ? Rect{ in.x, in.y + 1, in.w, in.h } : in, label, size, fade( dark ? Paint::Ink : Paint::Paper, seen ), FACE_STRONG, ALIGN_CENTRE );
	return p;
}

Bool toggle( const std::string &id, const Rect &r, Bool &on, Bool enabled )
{
	const Press p = touch( id, r, enabled );
	const Real seen = enabled ? 1.0f : 0.42f;
	if( on )
		fill( r, fade( Paint::Info, seen ), CORNER );
	else if( p.hot )
		fill( r, Paint::RowHot, CORNER );
	outline( r, fade( Paint::Paper, 0.25f * seen ) );
	text( r, UnicodeString( on ? L"On" : L"Off" ), 18, fade( on ? Paint::Ink : Paint::Paper, seen ), FACE_STRONG, ALIGN_CENTRE );
	if( !p )
		return FALSE;
	on = !on;
	return TRUE;
}

Bool slider( const std::string &id, const Rect &r, Real low, Real high, Real &value, Bool enabled )
{
	const Real knob = 20;
	const Press p = touch( id, r, enabled );
	const Real before = value;
	if( high <= low )
		return FALSE;
	const auto from = [&]( Real x ) { return low + ( high - low ) * std::clamp( ( x - r.x - knob * 0.5f ) / std::max( 1.0f, r.w - knob ), 0.0f, 1.0f ); };
	if( p.held )
		value = from( s.mx );
	// A press and its release can both fall between two frames.
	if( p.left )
		for( const Event &e : s.now )
			if( e.message == GWM_LEFT_UP )
				value = from( e.x );
	const Real part = std::clamp( ( value - low ) / ( high - low ), 0.0f, 1.0f );
	const Real seen = enabled ? 1.0f : 0.42f;
	const Real middle = r.y + r.h * 0.5f, at = r.x + part * ( r.w - knob );
	fill( Rect{ r.x, middle - 3, r.w, 6 }, fade( Paint::Track, seen ), 3 );
	fill( Rect{ r.x, middle - 3, at - r.x + knob * 0.5f, 6 }, fade( Paint::Accent, seen ), 3 );
	fill( Rect{ at, middle - knob * 0.5f, knob, knob }, fade( p.hot || p.held ? Paint::AccentHot : Paint::Accent, seen ), knob * 0.5f );
	return value != before;
}

Bool choice( const std::string &id, const Rect &r, const std::vector<UnicodeString> &all, Int &chosen, Bool enabled, const UnicodeString *shown, const std::vector<Color> *tints )
{
	const Int before = chosen;
	const Press p = touch( id, r, enabled );
	const Real seen = enabled ? 1.0f : 0.42f;
	fill( r, fade( p.hot ? Paint::RowHot : Paint::Card, seen ), CORNER );
	outline( r, fade( Paint::Paper, 0.25f * seen ) );
	Rect in = r.inset( 12, 0 );
	const Rect mark = in.cutRight( 12, 8 );
	const Real my = r.y + r.h * 0.5f;
	line( mark.x, my - 3, mark.x + 6, my + 3, 2, fade( Paint::Soft, seen ) );
	line( mark.x + 6, my + 3, mark.x + 12, my - 3, 2, fade( Paint::Soft, seen ) );
	if( chosen >= 0 && chosen < (Int)all.size() )
	{
		if( tints != nullptr )
			fill( in.cutLeft( 16, 8 ).inset( 0, ( r.h - 16 ) * 0.5f ), fade( ( *tints )[ chosen ], seen ), 3 );
		text( in, all[ chosen ], 17, fade( Paint::Paper, seen ) );
	}
	else if( shown != nullptr )
		text( in, *shown, 17, fade( Paint::Paper, seen ) );

	if( s.open == id && !all.empty() )
	{
		s.openSeen = TRUE;
		const Real each = 40;
		const Real tall = std::min( each * all.size(), height() * 0.5f );
		const Rect list = { r.x, r.bottom() + 4 + tall > height() ? r.y - 4 - tall : r.bottom() + 4, r.w, tall };
		s.openAt = list;
		for( const Event &e : s.now )
			// The lane of its scroll bar is not a line to pick.
			if( e.message == GWM_LEFT_UP && list.has( e.x, e.y ) && ( each * all.size() <= tall || e.x < list.right() - 14 ) )
			{
				const Int hit = (Int)( ( e.y - list.y + s.scrolls[ id ].at ) / each );
				if( hit >= 0 && hit < (Int)all.size() )
					chosen = hit;
				s.open.clear();
			}
		const std::vector<UnicodeString> names = all;
		const std::vector<Color> dabs = tints ? *tints : std::vector<Color>();
		const Int on = chosen;
		s.after.push_back( [=]() {
			solid( list );
			fill( list, Paint::Card, CORNER );
			// The list is on top, so while it is drawn nothing hides what is in it.
			const Rect hidden = s.openAt;
			s.openAt = Rect{};
			const Rect place = beginScroll( id, list );
			for( Int i = 0; i < (Int)names.size(); ++i )
			{
				const Rect cell = { place.x, place.y + i * each, place.w, each };
				const Bool hot = meet( cell, list ).has( s.mx, s.my );
				if( i == on || hot )
					fill( cell, i == on ? Paint::RowOn : Paint::RowHot );
				Rect inside = cell.inset( 12, 0 );
				if( !dabs.empty() )
					fill( inside.cutLeft( 16, 8 ).inset( 0, ( each - 16 ) * 0.5f ), dabs[ i ], 3 );
				text( inside, names[ i ], 17 );
			}
			endScroll( each * names.size() );
			s.openAt = hidden;
			outline( list, Paint::LineStrong );
		} );
	}
	else if( p )
	{
		s.open = id;
		s.openAt = Rect{};
		s.openSeen = TRUE;
	}
	return chosen != before;
}

Bool segments( const std::string &id, const Rect &r, const std::vector<UnicodeString> &all, Int &chosen, Real size )
{
	const Int before = chosen;
	for( Int i = 0; i < (Int)all.size(); ++i )
		if( button( id + "/" + std::to_string( i ), r.column( i, (Int)all.size(), 6 ), all[ i ], i == before ? BUTTON_ON : BUTTON_PLAIN, TRUE, size ) )
			chosen = i;
	return chosen != before;
}

Typed entry( const std::string &id, const Rect &r, UnicodeString &value, const UnicodeString &hint, Int longest )
{
	Typed typed = TYPED_NOTHING;
	const Press p = touch( id, r );
	for( const Event &e : s.now )
		if( e.message == GWM_LEFT_DOWN && !s.asleep )
		{
			if( meet( r, clip() ).has( e.x, e.y ) )
			{
				s.focused = id;
				s.caret = value.getLength();
			}
			else if( s.focused == id )
				s.focused.clear();
		}
	s.focusedSeen = s.focusedSeen || s.focused == id;
	const Bool on = s.focused == id && !s.asleep;
	if( on )
	{
		s.caret = std::clamp( s.caret, 0, value.getLength() );
		const auto around = [&]( Int cutBefore, Int cutAfter, WideChar add ) {
			UnicodeString made;
			for( Int i = 0; i < s.caret - cutBefore; ++i )
				made.concat( value.getCharAt( i ) );
			if( add != 0 )
				made.concat( add );
			for( Int i = s.caret + cutAfter; i < value.getLength(); ++i )
				made.concat( value.getCharAt( i ) );
			value = made;
			s.caret += ( add != 0 ? 1 : 0 ) - cutBefore;
			typed = TYPED_CHANGED;
		};
		for( Struck &k : s.keysNow )
		{
			if( k.taken )
				continue;
			if( k.key == KEY_ESC )
			{
				s.focused.clear();
				k.taken = TRUE;
				break;
			}
			k.taken = TRUE;
			if( k.key == KEY_ENTER || k.key == KEY_KPENTER )
			{
				typed = TYPED_RETURN;
				break;
			}
			if( k.key == KEY_LEFT )
				s.caret = std::max( 0, s.caret - 1 );
			else if( k.key == KEY_RIGHT )
				s.caret = std::min( value.getLength(), s.caret + 1 );
			else if( k.key == KEY_HOME )
				s.caret = 0;
			else if( k.key == KEY_END )
				s.caret = value.getLength();
			else if( k.key == KEY_BACKSPACE )
			{
				if( s.caret > 0 )
					around( 1, 0, 0 );
			}
			else if( k.key == KEY_DEL )
			{
				if( s.caret < value.getLength() )
					around( 0, 1, 0 );
			}
			else if( k.character >= 32 && value.getLength() < longest )
				around( 0, 0, k.character );
		}
	}
	fill( r, Paint::Card, CORNER );
	outline( r, on ? Paint::Info : p.hot ? Paint::LineStrong : fade( Paint::Paper, 0.25f ), on ? 2.0f : 1.0f );
	const Rect in = r.inset( 12, 0 );
	if( value.isEmpty() && !on )
		text( in, hint, 17, Paint::Soft );
	else
	{
		UnicodeString before = value;
		before.truncateTo( s.caret );
		const Real to = on ? textWidth( before, 17 ) : 0;
		const Real shift = std::max( 0.0f, to - in.w + 4 );
		pushClip( in );
		text( Rect{ in.x - shift, in.y, std::max( in.w + shift, textWidth( value, 17 ) + 4 ), in.h }, value, 17 );
		if( on && ( timeGetTime() / BLINK ) % 2 == 0 )
			fill( Rect{ in.x - shift + to, r.y + r.h * 0.25f, 2, r.h * 0.5f }, Paint::Paper );
		popClip();
	}
	return typed;
}

void focus( const std::string &id )
{
	s.focused = id;
	s.focusedSeen = TRUE;
	s.caret = 1 << 20; // the end, once the text is known
}

Bool typing() { return !s.focused.empty(); }

Rect beginScroll( const std::string &id, const Rect &r )
{
	Scroll &scroll = s.scrolls[ id ];
	const Real most = std::max( 0.0f, scroll.content - r.h );
	if( s.wheelNow != 0 && !s.asleep && reachable( r ) )
	{
		scroll.at -= s.wheelNow * 60;
		s.wheelNow = 0;
	}
	Rect in = r;
	if( most > 0 )
	{
		const Rect lane = in.cutRight( 10, 4 );
		const Real knob = std::max( 30.0f, lane.h * r.h / scroll.content );
		const Press p = touch( id + "/lane", lane );
		if( p.held )
			scroll.at = ( s.my - lane.y - knob * 0.5f ) / std::max( 1.0f, lane.h - knob ) * most;
		scroll.at = std::clamp( scroll.at, 0.0f, most );
		fill( Rect{ lane.x + 2, lane.y + scroll.at / most * ( lane.h - knob ), 6, knob }, p.hot || p.held ? Paint::Soft : fade( Paint::Soft, 0.45f ), 3 );
	}
	scroll.at = std::clamp( scroll.at, 0.0f, most );
	scroll.view = r;
	s.scrolling.push_back( id );
	pushClip( in );
	return Rect{ in.x, in.y - scroll.at, in.w, in.h };
}

void endScroll( Real contentHeight, Bool follow )
{
	popClip();
	if( s.scrolling.empty() )
		return;
	Scroll &scroll = s.scrolls[ s.scrolling.back() ];
	if( follow && scroll.at >= std::max( 0.0f, scroll.content - scroll.view.h ) - 1 )
		scroll.at = std::max( 0.0f, contentHeight - scroll.view.h );
	scroll.content = contentHeight;
	s.scrolling.pop_back();
}

// ---- input

Bool mouse( GameWindowMessage message, Int x, Int y )
{
	s.mx = x / s.scale;
	s.my = y / s.scale;
	Bool ours = !s.held.empty() || !s.held2.empty();
	for( const Rect &r : s.solids )
		ours = ours || r.has( s.mx, s.my );
	switch( message )
	{
		case GWM_LEFT_DOWN:
			// Also when it is not for us: it takes the keyboard from a text box and closes a list.
			s.down = ours;
			s.came.push_back( Event{ message, s.mx, s.my, TheKeyboard && TheKeyboard->isShift() } );
			break;
		case GWM_LEFT_UP:
			s.down = FALSE;
			s.came.push_back( Event{ message, s.mx, s.my, TheKeyboard && TheKeyboard->isShift() } );
			break;
		case GWM_RIGHT_DOWN:
		case GWM_RIGHT_UP:
			if( ours )
				s.came.push_back( Event{ message, s.mx, s.my, FALSE } );
			break;
		case GWM_WHEEL_UP:
			if( ours )
				s.wheelCame += 1;
			break;
		case GWM_WHEEL_DOWN:
			if( ours )
				s.wheelCame -= 1;
			break;
		default:
			break;
	}
	return ours;
}

Bool key( UnsignedByte which, UnsignedInt state )
{
	if( which == KEY_NONE )
		return FALSE;
	const Bool wanted = typing();
	if( BitIsSet( state, KEY_STATE_DOWN ) )
	{
		WideChar character = 0;
		if( wanted && TheKeyboard && !BitIsSet( state, KEY_STATE_CONTROL ) )
		{
			character = TheKeyboard->getPrintableKey( (KeyDefType)which, TheKeyboard->isShift() ? 1 : 0 );
			// Caps lock turns letters around and leaves the rest.
			if( TheKeyboard->getCapsState() && iswalpha( character ) )
				character = TheKeyboard->isShift() ? towlower( character ) : towupper( character );
		}
		s.keysCame.push_back( Struck{ which, state, character, FALSE } );
	}
	return wanted;
}

Bool struck( UnsignedByte &which, Int &mods )
{
	for( Struck &k : s.keysNow )
	{
		if( k.taken )
			continue;
		k.taken = TRUE;
		which = k.key;
		mods = ( BitIsSet( k.state, KEY_STATE_CONTROL ) ? KEY_STATE_LCONTROL : 0 ) | ( BitIsSet( k.state, KEY_STATE_SHIFT ) ? KEY_STATE_LSHIFT : 0 ) |
			( BitIsSet( k.state, KEY_STATE_ALT ) ? KEY_STATE_LALT : 0 );
		return TRUE;
	}
	return FALSE;
}

Bool pressed( UnsignedByte which )
{
	for( Struck &k : s.keysNow )
		// Held down, Escape must not go on to close what is behind.
		if( k.key == which && !k.taken && !( which == KEY_ESC && BitIsSet( k.state, KEY_STATE_AUTOREPEAT ) ) )
		{
			k.taken = TRUE;
			return TRUE;
		}
	return FALSE;
}

} // namespace ModernUI
