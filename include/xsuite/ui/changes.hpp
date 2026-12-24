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
##  @file changes.hpp

File Description:
##  What the interfaces do with plans: gather the updates, apply what was accepted, keep a channel
\**************************************************************/

#ifndef XSUITE_CHANGES_H
    #define XSUITE_CHANGES_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>                 // _cold, _nodiscard
    #include "../core/install/InstallType.hpp" // xsuite::install::Plan
    #include "../core/misc/MiscType.hpp"       // xsuite::misc::Change
    #include "Context.hpp"                     // xsuite::ui::Context
    #include <x/app/privilege/Privilege.hpp>   // x::app::Elevation
    #include <x/design/Texts.hpp>              // x::design::Texts
    #include <optional>                        // std::optional
    #include <ostream>                         // std::ostream
    #include <string>                          // std::string
    #include <vector>                          // std::vector

namespace xsuite::ui { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
// One plan per installed application with something newer; the ones which can't be planned are told in problems
_nodiscard std::vector<xsuite::install::Plan> update_plans(xsuite::ui::Context& context, std::vector<std::string>& problems);
// One after the other, their output given as it comes. False: one of them failed
_nodiscard bool apply_plans(xsuite::ui::Context& context, const std::vector<xsuite::install::Plan>& plans,
    const std::optional<x::app::Elevation> elevation, const x::design::Texts& texts, std::ostream& out, std::ostream& err);
// A change of Miscellaneous, saved first, its output given as it comes. False: it failed
_nodiscard bool apply_misc(xsuite::ui::Context& context, const xsuite::misc::Change& change,
    const std::optional<x::app::Elevation> elevation, const x::design::Texts& texts, std::ostream& out, std::ostream& err);
// Keeps the channel of an application. Throws InvalidArgument without a pre-release or with settings to repair
_cold void follow_channel(xsuite::ui::Context& context, const xsuite::status::AppView& view, const xsuite::catalog::Channel channel);

} // namespace end

#endif /* XSUITE_CHANGES_H */
