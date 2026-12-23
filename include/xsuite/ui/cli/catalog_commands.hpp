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
##  @file catalog_commands.hpp

File Description:
##  Commands of the maintainers: manifests and catalog
\**************************************************************/

#ifndef XSUITE_CATALOG_COMMANDS_H
    #define XSUITE_CATALOG_COMMANDS_H

//----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>  // _cold, _nodiscard
    #include "CliType.hpp"      // xsuite::cli::Arguments
    #include <ostream>          // std::ostream

namespace xsuite::cli { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

// Exit code of each command; they throw on what can't be read
_cold _nodiscard int run_manifest_check(const xsuite::cli::Arguments& arguments, std::ostream& out);
// The only one which reads the repositories
_cold _nodiscard int run_catalog_refresh(const xsuite::cli::Arguments& arguments, std::ostream& out, std::ostream& err);
_cold _nodiscard int run_catalog_build(const xsuite::cli::Arguments& arguments, std::ostream& out, std::ostream& err);
_cold _nodiscard int run_catalog_verify(const xsuite::cli::Arguments& arguments, std::ostream& out);

} // namespace end

#endif /* XSUITE_CATALOG_COMMANDS_H */
