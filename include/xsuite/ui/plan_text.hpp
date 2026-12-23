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
##  @file plan_text.hpp

File Description:
##  A plan in words: what will change, the commands which will run, what to know before
\**************************************************************/

#ifndef XSUITE_PLAN_TEXT_H
    #define XSUITE_PLAN_TEXT_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>                 // _cold, _nodiscard
    #include "../core/install/InstallType.hpp" // xsuite::install::Plan
    #include <x/app/privilege/Privilege.hpp>   // x::app::Elevation
    #include <x/design/Texts.hpp>              // x::design::Texts
    #include <optional>                        // std::optional
    #include <string>                          // std::string
    #include <vector>                          // std::vector

namespace xsuite::ui { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
_cold void add_plan_texts(x::design::Texts& texts); // "en" and "fr"
_nodiscard std::string plan_title(const xsuite::install::Plan& plan, const x::design::Texts& texts); // "Update xtty: 1.0.0 -> 1.1.0"
// The exact commands, the folders removed and the notes
_nodiscard std::vector<std::string> plan_lines(const xsuite::install::Plan& plan,
    const std::optional<x::app::Elevation> elevation, const x::design::Texts& texts);

} // namespace end

#endif /* XSUITE_PLAN_TEXT_H */
