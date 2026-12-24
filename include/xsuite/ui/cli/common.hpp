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
##  @file common.hpp

File Description:
##  What the commands share: the catalog made ready, the problems told, the application named
\**************************************************************/

#ifndef XSUITE_CLI_COMMON_H
    #define XSUITE_CLI_COMMON_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>                  // _nodiscard
    #include "../../core/status/StatusType.hpp" // xsuite::status::AppView
    #include "../Context.hpp"                   // xsuite::ui::Context
    #include "CliType.hpp"                      // xsuite::cli::Arguments, Streams
    #include <ostream>                          // std::ostream
    #include <string>                           // std::string
    #include <vector>                           // std::vector

namespace xsuite::cli { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
void print_problems(const std::vector<std::string>& problems, std::ostream& err);
// --yes, else asked on a terminal; anything but "y" refuses
_nodiscard bool accepted(const xsuite::cli::Arguments& arguments, const xsuite::cli::Streams& streams, const std::string& question);
// Fetches a catalog too old, then says what is wrong with the one shown. Throws Read without a catalog
void prepare(xsuite::ui::Context& context, const xsuite::cli::Streams& streams);
// The application of the first target. Throws InvalidArgument when it isn't listed
_nodiscard xsuite::status::AppView require_view(xsuite::ui::Context& context, const xsuite::cli::Arguments& arguments);
// "xnote,xdesk" given as one argument, the empty parts dropped
_nodiscard std::vector<std::string> split_names(const std::string& names);
// Columns as wide as their widest cell, the last one as it is
void print_table(const std::vector<std::vector<std::string>>& rows, std::ostream& out);

} // namespace end

#endif /* XSUITE_CLI_COMMON_H */
