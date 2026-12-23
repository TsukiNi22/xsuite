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
##  @file launch.hpp

File Description:
##  Command which starts an installed application
\**************************************************************/

#ifndef XSUITE_LAUNCH_H
    #define XSUITE_LAUNCH_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>           // _nodiscard
    #include "../status/StatusType.hpp"  // xsuite::status::AppView
    #include <filesystem>                // std::filesystem::path
    #include <string>                    // std::string
    #include <vector>                    // std::vector

namespace xsuite::install { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

// The program of the manifest, or the one of the build from the sources. Throws InvalidArgument: library, not installed
_nodiscard std::vector<std::string> launch_command(const xsuite::status::AppView& view, const std::filesystem::path& data,
    const std::vector<std::string>& arguments = {});

} // namespace end

#endif /* XSUITE_LAUNCH_H */
