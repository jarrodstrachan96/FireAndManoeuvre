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

// GeneralsX @feature Jarrod Strachan 23/12/2026 Shows the original, hidden controls in the new look and passes choices back to them.

// FILE: ModernGadgets.cpp ///////////////////////////////////////////////////////
// See ModernGadgets.h.
/////////////////////////////////////////////////////////////////////////////////

#include "PreRTS.h"

#include "GameClient/ModernGadgets.h"

#include "Common/NameKeyGenerator.h"
#include "GameClient/DisplayString.h"
#include "GameClient/GadgetCheckBox.h"
#include "GameClient/GadgetComboBox.h"
#include "GameClient/GadgetListBox.h"
#include "GameClient/GadgetSlider.h"
#include "GameClient/GadgetStaticText.h"
#include "GameClient/GadgetTextEntry.h"
#include "GameClient/GameWindowManager.h"
#include "GameClient/Image.h"

#include <algorithm>
#include <map>

using namespace ModernUI;

namespace ModernGadgets
{
namespace
{

const UnsignedInt TWICE_WITHIN = 400; // milliseconds

std::string idOf( GameWindow *window ) { return "gadget" + std::to_string( window->winGetWindowId() ); }

// The window may be gone by the time a choice is carried out, so it is looked up again.
void onGadget( GameWindow *window, std::function<void( GameWindow * )> what )
{
	const Int id = window->winGetWindowId();
	later( [id, what]() {
		if( GameWindow *found = TheWindowManager->winGetWindowFromId( nullptr, id ) )
			what( found );
	} );
}

void tell( GameWindow *window, UnsignedInt message, WindowMsgData data = 0 )
{
	TheWindowManager->winSendSystemMsg( window->winGetOwner(), message, (WindowMsgData)window, data );
}

Int rowsOf( GameWindow *listBox ) { return listBox ? GadgetListBoxGetNumEntries( listBox ) : 0; }

} // namespace

GameWindow *find( const char *layout, const char *name )
{
	AsciiString full;
	full.format( "%s:%s", layout, name );
	return TheWindowManager->winGetWindowFromId( nullptr, TheNameKeyGenerator->nameToKey( full ) );
}

GameWindow *find( const char *layout, const char *name, Int number )
{
	AsciiString full;
	full.format( "%s%d", name, number );
	return find( layout, full.str() );
}

Bool usable( GameWindow *window ) { return window != nullptr && window->winGetEnabled(); }

Bool shown( GameWindow *window ) { return window != nullptr && !BitIsSet( window->winGetStatus(), WIN_STATUS_HIDDEN ); }

Int selected( GameWindow *listBox )
{
	Int row = -1;
	if( listBox != nullptr && !( (const ListboxData *)listBox->winGetUserData() )->multiSelect )
		GadgetListBoxGetSelected( listBox, &row );
	return row;
}

void select( GameWindow *listBox, Int row )
{
	if( listBox != nullptr )
		onGadget( listBox, [row]( GameWindow *w ) {
			if( row < rowsOf( w ) )
				GadgetListBoxSetSelected( w, row );
		} );
}

UnicodeString label( GameWindow *window )
{
	UnicodeString clean;
	if( window == nullptr )
		return clean;
	const UnicodeString text = BitIsSet( window->winGetStyle(), GWS_STATIC_TEXT ) ? GadgetStaticTextGetText( window ) : window->winGetText();
	for( Int i = 0; i < text.getLength(); ++i )
		if( text.getCharAt( i ) != L'&' )
			clean.concat( text.getCharAt( i ) );
	return clean;
}

void press( GameWindow *button, Bool right )
{
	if( usable( button ) )
		tell( button, right ? GBM_SELECTED_RIGHT : GBM_SELECTED );
}

void pressLater( GameWindow *button )
{
	if( button != nullptr )
		onGadget( button, []( GameWindow *w ) { press( w ); } );
}

Bool button( const Rect &r, GameWindow *window, const UnicodeString &label, ButtonLook look, Real size )
{
	if( window == nullptr || !ModernUI::button( idOf( window ), r, label, look, usable( window ), size ) )
		return FALSE;
	onGadget( window, []( GameWindow *w ) { press( w ); } );
	return TRUE;
}

void combo( const Rect &r, GameWindow *window, Bool tinted )
{
	if( window == nullptr )
		return;
	GameWindow *listBox = GadgetComboBoxGetListBox( window );
	std::vector<UnicodeString> all;
	std::vector<Color> tints;
	for( Int i = 0; i < rowsOf( listBox ); ++i )
	{
		Color tint = 0;
		all.push_back( GadgetListBoxGetTextAndColor( listBox, &tint, i ) );
		tints.push_back( tint | 0xFF000000 );
	}
	Int at = -1;
	GadgetComboBoxGetSelectedPos( window, &at );
	// The box can show what is not on the list, a player's name for one.
	const UnicodeString shown = GadgetComboBoxGetText( window );
	if( at < 0 || at >= (Int)all.size() || all[ at ].compare( shown ) != 0 )
		at = -1;
	Int chosen = at;
	if( choice( idOf( window ), r, all, chosen, usable( window ), at < 0 ? &shown : nullptr, tinted ? &tints : nullptr ) )
		onGadget( window, [chosen]( GameWindow *w ) { GadgetComboBoxSetSelectedPos( w, chosen ); } );
}

void comboEntry( const Rect &r, GameWindow *window, const UnicodeString &hint )
{
	GameWindow *box = window ? GadgetComboBoxGetEditBox( window ) : nullptr;
	if( box == nullptr )
		return;
	UnicodeString value = GadgetTextEntryGetText( box );
	const EntryData *data = (const EntryData *)box->winGetUserData();
	if( ModernUI::entry( idOf( window ) + "/text", r, value, hint, std::max( 1, data->maxTextLen - 1 ) ) != TYPED_NOTHING )
		onGadget( window, [value]( GameWindow *w ) {
			GameWindow *found = GadgetComboBoxGetEditBox( w );
			GadgetTextEntrySetText( found, value );
			tell( found, GEM_UPDATE_TEXT );
		} );
}

void check( const Rect &r, GameWindow *window )
{
	if( window == nullptr )
		return;
	Bool on = GadgetCheckBoxIsChecked( window );
	if( toggle( idOf( window ), r, on, usable( window ) ) )
		onGadget( window, [on]( GameWindow *w ) { GadgetCheckBoxSetChecked( w, on ); } );
}

void slider( const Rect &r, GameWindow *window )
{
	if( window == nullptr )
		return;
	const SliderData *data = (const SliderData *)window->winGetUserData();
	Real value = (Real)data->position;
	if( ModernUI::slider( idOf( window ), r, (Real)data->minVal, (Real)data->maxVal, value, usable( window ) ) )
	{
		const Int to = REAL_TO_INT( value + 0.5f );
		onGadget( window, [to]( GameWindow *w ) {
			GadgetSliderSetPosition( w, to );
			tell( w, GSM_SLIDER_TRACK, to );
		} );
	}
}

void entry( const Rect &r, GameWindow *window, const UnicodeString &hint )
{
	if( window == nullptr )
		return;
	const EntryData *data = (const EntryData *)window->winGetUserData();
	UnicodeString value = GadgetTextEntryGetText( window );
	const Typed typed = ModernUI::entry( idOf( window ), r, value, hint, std::max( 1, data->maxTextLen - 1 ) );
	if( typed == TYPED_NOTHING )
		return;
	onGadget( window, [value, typed]( GameWindow *w ) {
		GadgetTextEntrySetText( w, value );
		tell( w, typed == TYPED_RETURN ? GEM_EDIT_DONE : GEM_UPDATE_TEXT );
	} );
}

void list( const Rect &r, GameWindow *window, Real rowHeight )
{
	if( window == nullptr )
		return;
	static std::map<std::string, std::pair<Int, UnsignedInt>> clicked;
	const ListboxData *data = (const ListboxData *)window->winGetUserData();
	const std::string id = idOf( window );
	const Int rows = rowsOf( window ), columns = std::max( 1, GadgetListBoxGetNumColumns( window ) );
	Int selected = -1;
	if( !data->multiSelect )
		GadgetListBoxGetSelected( window, &selected );
	const Rect place = beginScroll( id, r );
	for( Int row = 0; row < rows; ++row )
	{
		Rect line = { place.x, place.y + row * rowHeight, place.w, rowHeight - 4 };
		if( line.bottom() < r.y || line.y > r.bottom() )
			continue;
		const Press p = touch( id + "/" + std::to_string( row ), line, usable( window ) );
		fill( line, row == selected ? Paint::RowOn : p.hot ? Paint::RowHot : Paint::Row, 3 );
		Rect in = line.inset( 12, 0 );
		const Real whole = in.w;
		const ListEntryCell *cells = data->listData[ row ].cell;
		for( Int column = 0; column < columns && cells != nullptr; ++column )
		{
			const Real part = columns > 1 && data->columnWidthPercentage ? data->columnWidthPercentage[ column ] / 100.0f : 1.0f / columns;
			const Rect cell = in.cutLeft( whole * part );
			const ListEntryCell &what = cells[ column ];
			if( what.data == nullptr )
				continue;
			if( what.cellType == LISTBOX_TEXT )
				text( Rect{ cell.x, cell.y, cell.w - 8, cell.h }, ( (DisplayString *)what.data )->getText(), 17, what.color | 0xFF000000 );
			else if( what.cellType == LISTBOX_IMAGE )
			{
				const Image *image = (const Image *)what.data;
				const Real tall = line.h - 8, wide = tall * image->getImageWidth() / std::max( 1, image->getImageHeight() );
				picture( Rect{ cell.x, line.y + 4, std::min( wide, cell.w ), tall }, image );
			}
		}
		if( p )
		{
			const UnsignedInt now = timeGetTime();
			std::pair<Int, UnsignedInt> &last = clicked[ id ];
			const Bool twice = last.first == row && now - last.second < TWICE_WITHIN;
			last = std::make_pair( twice ? -1 : row, now );
			onGadget( window, [row, twice]( GameWindow *w ) {
				if( row >= rowsOf( w ) )
					return;
				GadgetListBoxSetSelected( w, row );
				if( twice )
					tell( w, GLM_DOUBLE_CLICKED, row );
			} );
		}
	}
	endScroll( rows * rowHeight );
}

void lines( const Rect &r, GameWindow *window, Real size )
{
	if( window == nullptr )
		return;
	const ListboxData *data = (const ListboxData *)window->winGetUserData();
	const Rect place = beginScroll( idOf( window ), r );
	Real y = place.y;
	for( Int row = 0; row < rowsOf( window ); ++row )
	{
		const ListEntryCell *cells = data->listData[ row ].cell;
		if( cells != nullptr && cells[ 0 ].data != nullptr && cells[ 0 ].cellType == LISTBOX_TEXT )
			y += paragraph( Rect{ place.x, y, place.w, size * 1.4f }, ( (DisplayString *)cells[ 0 ].data )->getText(), size, cells[ 0 ].color | 0xFF000000 ) + 3;
	}
	endScroll( y - place.y, TRUE );
}

} // namespace ModernGadgets
