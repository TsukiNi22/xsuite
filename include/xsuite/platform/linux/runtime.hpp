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
##  @file runtime.hpp

File Description:
##  What the hub asks to a Linux computer about an installed application
\**************************************************************/

#ifndef XSUITE_PLATFORM_RUNTIME_H
    #define XSUITE_PLATFORM_RUNTIME_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>                        // _nodiscard
    #include "../../core/source/IPackageManager.hpp"  // xsuite::source::IPackageManager, Runner
    #include "../../core/status/runtime.hpp"          // xsuite::status::Probes
    #include "PackageManager.hpp"                     // xsuite::platform::system_runner
    #include <filesystem>                             // std::filesystem::path

namespace xsuite::platform { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

// Processes, systemd user units, their journal and the sizes; `packages` outlives the probes
_nodiscard xsuite::status::Probes system_probes(const xsuite::source::IPackageManager& packages, std::filesystem::path data,
    xsuite::source::Runner runner = xsuite::platform::system_runner());

} // namespace end

#endif /* XSUITE_PLATFORM_RUNTIME_H */
