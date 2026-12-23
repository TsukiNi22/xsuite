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
##  @file arguments.hpp

File Description:
##  Commands and flags of the command line, and their reading
\**************************************************************/

#ifndef XSUITE_ARGUMENTS_H
    #define XSUITE_ARGUMENTS_H

//----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #define _Arguments
    #include <utils/utils.hpp>           // _cold, _nodiscard, utils::arguments::ArgParser
    #include "CliType.hpp"               // xsuite::cli::Arguments
    #include <x/app/cli/completion.hpp>  // x::app::Completion
    #include <string>                    // std::string

namespace xsuite::cli { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
_cold void declare_commands(utils::arguments::ArgParser& parser);
_nodiscard xsuite::cli::Arguments read_arguments(const utils::arguments::ParsedUsages& parsed);
_nodiscard std::string flag_value(const xsuite::cli::Arguments& arguments, const std::string& name, const std::string& fallback);
_nodiscard x::app::Completion completion_words(void);

} // namespace end

#endif /* XSUITE_ARGUMENTS_H */
