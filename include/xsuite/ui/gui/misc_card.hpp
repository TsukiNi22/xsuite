/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 24/12/2026 by @author TsukiNi

File Name:
##  @file misc_card.hpp

File Description:
##  Card of a row of Miscellaneous in the window
\**************************************************************/

#ifndef XSUITE_GUI_MISCCARD_H
    #define XSUITE_GUI_MISCCARD_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>              // _nodiscard
    #include "../../core/misc/MiscType.hpp" // xsuite::misc::Request, Row, Tool
    #include <x/design/Texts.hpp>           // x::design::Texts
    #include <functional>                   // std::function
    #include <QWidget>                      // QWidget
    #include <QFrame>                       // QFrame
    #include <vector>                       // std::vector

namespace xsuite::gui { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

// The rows of one tool. Buttons are named "<operation>:<tool>:<name>", ask runs after the click
_nodiscard QFrame* make_misc_card(const xsuite::misc::Tool tool, const std::vector<xsuite::misc::Row>& rows,
    const x::design::Texts& texts, const bool busy, const std::function<void(const xsuite::misc::Request&)>& ask,
    QWidget* parent = nullptr);

} // namespace end

#endif /* XSUITE_GUI_MISCCARD_H */
