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
##  @file secrets.hpp

File Description:
##  Values of the MCP configurations kept out of the output
\**************************************************************/

#ifndef XSUITE_SECRETS_H
    #define XSUITE_SECRETS_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>         // _nodiscard
    #include "../install/executor.hpp" // xsuite::install::Executor
    #include "Places.hpp"              // xsuite::misc::Places
    #include <string>                  // std::string
    #include <vector>                  // std::vector

namespace xsuite::misc { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

// Every value of the MCP configs which may be a secret: environment, headers, arguments, addresses
_nodiscard std::vector<std::string> mcp_secrets(const xsuite::misc::Places& places);
// The line without them, and nothing of one which may quote a config
_nodiscard std::string scrubbed(const std::string& line, const std::vector<std::string>& secrets);
// The same actions, whose output is scrubbed before anybody reads or logs it
_nodiscard xsuite::install::Executor scrubbing(xsuite::install::Executor executor, std::vector<std::string> secrets);

} // namespace end

#endif /* XSUITE_SECRETS_H */
