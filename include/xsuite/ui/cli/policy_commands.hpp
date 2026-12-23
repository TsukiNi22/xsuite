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
##  @file policy_commands.hpp

File Description:
##  Commands of the update policies
\**************************************************************/

#ifndef XSUITE_POLICY_COMMANDS_H
    #define XSUITE_POLICY_COMMANDS_H

//----------------------------------------------------------------//
/* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include "../Context.hpp"   // xsuite::ui::Context
    #include "CliType.hpp"      // xsuite::cli::Arguments, Streams

namespace xsuite::cli { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

// Exit code of each command; they throw on what can't be done
_nodiscard int run_policy(xsuite::ui::Context& context, const xsuite::cli::Arguments& arguments,
    const xsuite::cli::Streams& streams); // shown without a mode, chosen with one
_nodiscard int run_agent_round(xsuite::ui::Context& context, const xsuite::cli::Arguments& arguments,
    const xsuite::cli::Streams& streams);

} // namespace end

#endif /* XSUITE_POLICY_COMMANDS_H */
