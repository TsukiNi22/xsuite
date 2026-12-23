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
##  @file panel_text.hpp

File Description:
##  Words and details the window and the web page both show
\**************************************************************/

#ifndef XSUITE_PANEL_TEXT_H
    #define XSUITE_PANEL_TEXT_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>                   // _cold, _nodiscard
    #include "../../core/status/StatusType.hpp"  // xsuite::status::AppView, Runtime
    #include <x/design/Texts.hpp>                // x::design::Texts
    #include <string>                            // std::string
    #include <vector>                            // std::vector

namespace xsuite::panel { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

_cold void add_panel_texts(x::design::Texts& texts); // "panel.<name>", "en" and "fr"
_nodiscard std::vector<std::string> panel_text_keys(void); // every key of add_panel_texts
// Versions and links, what runs when installed (nullptr otherwise), then the changelog
_nodiscard std::vector<std::string> card_lines(const xsuite::status::AppView& view, const xsuite::status::Runtime* runtime,
    const x::design::Texts& texts);

} // namespace end

#endif /* XSUITE_PANEL_TEXT_H */
