/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 23/12/2026 by @author TsukiNi

File Name:
##  @file card.hpp

File Description:
##  The card of one application in the window
\**************************************************************/

#ifndef XSUITE_GUI_CARD_H
    #define XSUITE_GUI_CARD_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>         // _nodiscard
    #include "../panel/PanelType.hpp"  // xsuite::panel::State
    #include "GuiType.hpp"             // xsuite::gui::CardActions
    #include <x/design/Texts.hpp>      // x::design::Texts
    #include <QWidget>                 // QWidget
    #include <QFrame>                  // QFrame

namespace xsuite::gui { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

// Buttons are named "<request>:<app>". Their actions run after the click, on the window of the card
_nodiscard QFrame* make_app_card(const xsuite::status::AppView& view, const xsuite::panel::State& state,
    const x::design::Texts& texts, const bool detailed, const xsuite::gui::CardActions& actions, QWidget* parent = nullptr);

} // namespace end

#endif /* XSUITE_GUI_CARD_H */
