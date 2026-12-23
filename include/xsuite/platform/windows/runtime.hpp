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
##  What runs of the applications on Windows
\**************************************************************/

#ifndef XSUITE_PLATFORM_RUNTIME_H
    #define XSUITE_PLATFORM_RUNTIME_H

//----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>                       // _nodiscard
    #include "../../core/source/IPackageManager.hpp" // xsuite::source::IPackageManager
    #include "../../core/status/runtime.hpp"         // xsuite::status::Probes
    #include <filesystem>                            // std::filesystem::path

namespace xsuite::platform { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

// Processes and sizes, Windows has no user service; `packages` outlives the probes
_nodiscard xsuite::status::Probes system_probes(const xsuite::source::IPackageManager& packages, std::filesystem::path data);

} // namespace end

#endif /* XSUITE_PLATFORM_RUNTIME_H */
