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
##  @file CliType.hpp

File Description:
##  Types of the command line: what was asked
\**************************************************************/

#ifndef CLITYPE_H
    #define CLITYPE_H

//----------------------------------------------------------------//
    /* INCLUDE */

    #include <x/app/cli/common.hpp>  // x::app::Common
    #include <istream>               // std::istream
    #include <ostream>               // std::ostream
    #include <vector>                // std::vector
    #include <string>                // std::string
    #include <map>                   // std::map

namespace xsuite::cli { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct Arguments {
    x::app::Common common;
    std::string command; // id of the usage, "open": no command
    std::vector<std::string> targets; // positional values, in typing order
    std::map<std::string, std::string> flags; // long name -> value, empty without one
};

struct Streams {
    std::istream& in;
    std::ostream& out;
    std::ostream& err;
    bool interactive = false; // a question can be asked on in
};

} // namespace end

#endif /* CLITYPE_H */
