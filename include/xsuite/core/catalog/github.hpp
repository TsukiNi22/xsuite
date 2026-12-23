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
##  @file github.hpp

File Description:
##  Requests to GitHub, with a token when one is given
\**************************************************************/

#ifndef XSUITE_GITHUB_H
    #define XSUITE_GITHUB_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>              // _nodiscard
    #include <x/app/settings/access.hpp>    // x::app::Value
    #include <x/suite/update/fetch.hpp>     // x::suite::Fetch, x::suite::CurlOptions
    #include <cstddef>                      // std::size_t
    #include <string>                       // std::string

namespace xsuite::catalog { // namespace start
//----------------------------------------------------------------//
/* PROTOTYPE */

// curl_fetch of libx, the token sent to api.github.com only and never on a command line
_nodiscard x::suite::Fetch github_fetch(const std::string& token, const x::suite::CurlOptions& options = {});

_nodiscard x::app::Value fetch_json(const x::suite::Fetch& fetch, const std::string& url, const std::size_t limit); // null: not read

} // namespace end

#endif /* XSUITE_GITHUB_H */
