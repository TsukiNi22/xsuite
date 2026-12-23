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
##  @file executor.hpp

File Description:
##  How the actions of a plan are run, and the line shown for them
\**************************************************************/

#ifndef XSUITE_EXECUTOR_H
    #define XSUITE_EXECUTOR_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>                // _nodiscard
    #include "../source/SourceType.hpp"       // xsuite::source::Action
    #include <x/app/privilege/Privilege.hpp>  // x::app::Elevation, PrivilegedResult, OutputLine
    #include <functional>                     // std::function
    #include <optional>                       // std::optional
    #include <string>                         // std::string

namespace xsuite::install { // namespace start

//----------------------------------------------------------------//
/* TYPEDEF */

// Runs one action until it ends, its output given line by line
using Executor = std::function<x::app::PrivilegedResult(const xsuite::source::Action&, const x::app::OutputLine&)>;

//----------------------------------------------------------------//
/* PROTOTYPE */

// Root actions through x::app, refused without a way to ask for the rights
_nodiscard xsuite::install::Executor system_executor(const std::optional<x::app::Elevation> elevation);
// Nobody to ask: a root action runs with 'sudo -n', it needs a rule of sudo set up by the user
_nodiscard xsuite::install::Executor unattended_executor(void);
// The exact line which will run, the elevation in front of a root one
_nodiscard std::string shown_action(const xsuite::source::Action& action, const std::optional<x::app::Elevation> elevation);

} // namespace end

#endif /* XSUITE_EXECUTOR_H */
