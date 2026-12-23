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
##  @file root_commands.hpp

File Description:
##  The commands xsuite runs on itself with the rights of root
\**************************************************************/

#ifndef XSUITE_ROOT_COMMANDS_H
    #define XSUITE_ROOT_COMMANDS_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>  // _cold, _nodiscard
    #include "CliType.hpp"      // xsuite::cli::Arguments
    #include <ostream>          // std::ostream

namespace xsuite::cli { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

// "root-install" or "root-restore": refused without the rights; the reason of a failure is the last line
_cold _nodiscard int run_root(const xsuite::cli::Arguments& arguments, std::ostream& out, std::ostream& err);

} // namespace end

#endif /* XSUITE_ROOT_COMMANDS_H */
