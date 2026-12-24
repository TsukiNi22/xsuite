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
##  @file setup.hpp

File Description:
##  The applications installed by their own setup.exe, outside the PATH
\**************************************************************/

#ifndef XSUITE_PLATFORM_SETUP_H
    #define XSUITE_PLATFORM_SETUP_H

//----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp> // _nodiscard
    #include <filesystem>      // std::filesystem::path
    #include <optional>        // std::optional
    #include <string>          // std::string

namespace xsuite::platform { // namespace start

//----------------------------------------------------------------//
/* STRUCT */

// The entry of "Add or remove programs" of an application
struct SetupEntry {
    std::string version;
    std::filesystem::path folder; // empty: not written
};

//----------------------------------------------------------------//
/* PROTOTYPE */

// The registry, the computer then the user; nullopt: no setup installed it, or not an application name
_nodiscard std::optional<xsuite::platform::SetupEntry> setup_entry(const std::string& name);

// Its Start menu entry, which starts its window: nullopt without one
_nodiscard std::optional<std::filesystem::path> menu_entry(const std::string& name);

} // namespace end

#endif /* XSUITE_PLATFORM_SETUP_H */
