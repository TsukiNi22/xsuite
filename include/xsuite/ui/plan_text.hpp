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
    #include "../core/status/StatusType.hpp"   // xsuite::status::AppView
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
// Title and lines of each plan, one after the other
_nodiscard std::vector<std::string> proposal_lines(const std::vector<xsuite::install::Plan>& plans,
    const std::optional<x::app::Elevation> elevation, const x::design::Texts& texts);
_nodiscard bool needs_root(const std::vector<xsuite::install::Plan>& plans);
// What the computer has once a plan succeeded
_nodiscard std::string result_text(const xsuite::install::Plan& plan, const std::optional<xsuite::status::AppView>& view,
    const x::design::Texts& texts);
// A package manager with nothing newer succeeds without a change
_nodiscard bool is_unchanged(const xsuite::install::Plan& plan, const std::optional<xsuite::status::AppView>& view);

} // namespace end

#endif /* XSUITE_PLAN_TEXT_H */
