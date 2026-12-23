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
##  @file install_commands.hpp

File Description:
##  Commands which change what is installed: shown, accepted, then applied
\**************************************************************/

#ifndef XSUITE_INSTALL_COMMANDS_H
    #define XSUITE_INSTALL_COMMANDS_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include "../Context.hpp"   // xsuite::ui::Context
    #include "CliType.hpp"      // xsuite::cli::Arguments, Streams
    #include <ostream>          // std::ostream

namespace xsuite::cli { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

// Exit code of each command; they throw on what can't be done
_nodiscard int run_change(xsuite::ui::Context& context, const xsuite::cli::Arguments& arguments,
    const xsuite::cli::Streams& streams); // install, update, remove, rollback
_nodiscard int run_channel(xsuite::ui::Context& context, const xsuite::cli::Arguments& arguments, const xsuite::cli::Streams& streams);
_nodiscard int run_launch(xsuite::ui::Context& context, const xsuite::cli::Arguments& arguments, const xsuite::cli::Streams& streams);
// An action of the installation of an archive: the file is written only when size and digest match
_nodiscard int run_asset_fetch(const xsuite::cli::Arguments& arguments, std::ostream& err);

} // namespace end

#endif /* XSUITE_INSTALL_COMMANDS_H */
