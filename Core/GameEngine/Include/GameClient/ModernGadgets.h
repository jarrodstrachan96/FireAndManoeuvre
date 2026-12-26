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

// FILE: ModernGadgets.h /////////////////////////////////////////////////////////
// Fire & Manoeuvre: the controls of a hidden original screen, drawn and worked the new way.
//
// Each shows what the original control holds and passes on what the player does as the original
// would, so everything behind it (rules, network, translations) stays as it is. A missing control
// is not drawn.
/////////////////////////////////////////////////////////////////////////////////

#pragma once

#include "GameClient/ModernUI.h"

namespace ModernGadgets
{

// By the name in the layout file, "LanLobbyMenu.wnd:ButtonJoin". nullptr when it is not loaded.
GameWindow *find( const char *layout, const char *name );
GameWindow *find( const char *layout, const char *name, Int number );

Bool usable( GameWindow *window );                       // there and enabled
Bool shown( GameWindow *window );                        // there and not hidden itself
Int selected( GameWindow *listBox );                     // -1: none
UnicodeString label( GameWindow *window );               // what is written on it, without the hotkey mark
void press( GameWindow *button, Bool right = FALSE );    // at once: call it from ModernUI::later()

// These take effect on the next update.
void pressLater( GameWindow *button );
Bool button( const ModernUI::Rect &r, GameWindow *window, const UnicodeString &label, ModernUI::ButtonLook look = ModernUI::BUTTON_PLAIN, Real size = 18 );
void combo( const ModernUI::Rect &r, GameWindow *window, Bool tinted = FALSE );
void comboEntry( const ModernUI::Rect &r, GameWindow *window, const UnicodeString &hint ); // the text box of a combo that can be typed in
void check( const ModernUI::Rect &r, GameWindow *window );
void slider( const ModernUI::Rect &r, GameWindow *window );
void entry( const ModernUI::Rect &r, GameWindow *window, const UnicodeString &hint );
void list( const ModernUI::Rect &r, GameWindow *window, Real rowHeight = 38 );
void lines( const ModernUI::Rect &r, GameWindow *window, Real size = 16 ); // a list box used for chat: whole lines, newest last
void select( GameWindow *listBox, Int row );

} // namespace ModernGadgets
