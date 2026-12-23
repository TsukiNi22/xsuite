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
##  @file bundle_commands.hpp

File Description:
##  Commands of the offline bundle
\**************************************************************/

#ifndef XSUITE_BUNDLE_COMMANDS_H
    #define XSUITE_BUNDLE_COMMANDS_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include "../Context.hpp"   // xsuite::ui::Context
    #include "CliType.hpp"      // xsuite::cli::Arguments, Streams

namespace xsuite::cli { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

// "bundle status", "create", "use" and "forget": exit code; they throw on what can't be done
_nodiscard int run_bundle(xsuite::ui::Context& context, const xsuite::cli::Arguments& arguments, const xsuite::cli::Streams& streams);

} // namespace end

#endif /* XSUITE_BUNDLE_COMMANDS_H */
