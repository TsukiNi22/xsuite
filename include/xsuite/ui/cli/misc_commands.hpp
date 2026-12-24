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
##  @file misc_commands.hpp

File Description:
##  Command misc of the command line
\**************************************************************/

#ifndef XSUITE_MISC_COMMANDS_H
    #define XSUITE_MISC_COMMANDS_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>    // _nodiscard
    #include "../Context.hpp"     // xsuite::ui::Context
    #include "CliType.hpp"        // xsuite::cli::Arguments, Streams

namespace xsuite::cli { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

// xsuite misc: the state of the four tools, or a change shown then run. Throws on what can't be done
_nodiscard int run_misc(xsuite::ui::Context& context, const xsuite::cli::Arguments& arguments, const xsuite::cli::Streams& streams);

} // namespace end

#endif /* XSUITE_MISC_COMMANDS_H */
