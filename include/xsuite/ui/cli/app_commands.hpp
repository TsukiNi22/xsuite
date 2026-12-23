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
##  @file app_commands.hpp

File Description:
##  Commands on the applications and on the sources
\**************************************************************/

#ifndef XSUITE_APP_COMMANDS_H
    #define XSUITE_APP_COMMANDS_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>    // _cold, _nodiscard
    #include "../Context.hpp"     // xsuite::ui::Context
    #include "CliType.hpp"        // xsuite::cli::Arguments
    #include <istream>            // std::istream
    #include <ostream>            // std::ostream

namespace xsuite::cli { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct Streams {
    std::istream& in;
    std::ostream& out;
    std::ostream& err;
    bool interactive = false; // a question can be asked on in
};

//----------------------------------------------------------------//
/* PROTOTYPE */

// Exit code of each command; they throw on what can't be done
_nodiscard int run_list(xsuite::ui::Context& context, const xsuite::cli::Arguments& arguments, const xsuite::cli::Streams& streams);
_nodiscard int run_outdated(xsuite::ui::Context& context, const xsuite::cli::Arguments& arguments, const xsuite::cli::Streams& streams);
_nodiscard int run_info(xsuite::ui::Context& context, const xsuite::cli::Arguments& arguments, const xsuite::cli::Streams& streams);
_nodiscard int run_changelog(xsuite::ui::Context& context, const xsuite::cli::Arguments& arguments, const xsuite::cli::Streams& streams);
_nodiscard int run_refresh(xsuite::ui::Context& context, const xsuite::cli::Streams& streams);
_cold _nodiscard int run_source(xsuite::ui::Context& context, const xsuite::cli::Arguments& arguments, const xsuite::cli::Streams& streams);
_cold _nodiscard int run_doctor(xsuite::ui::Context& context, const xsuite::cli::Arguments& arguments, const xsuite::cli::Streams& streams);

} // namespace end

#endif /* XSUITE_APP_COMMANDS_H */
