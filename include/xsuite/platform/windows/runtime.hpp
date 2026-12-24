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
    #include "../../core/status/installed.hpp"       // xsuite::status::ProgramVersion
    #include "../../core/install/launch.hpp"         // xsuite::install::LaunchCommand
    #include "../../core/status/runtime.hpp"         // xsuite::status::Probes
    #include <filesystem>                            // std::filesystem::path

namespace xsuite::platform { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

// Processes and sizes, Windows has no user service; `packages` outlives the probes
_nodiscard xsuite::status::Probes system_probes(const xsuite::source::IPackageManager& packages, std::filesystem::path data);

// The version written by its setup, else what the program of the PATH answers
_nodiscard xsuite::status::ProgramVersion program_version(void);

// A setup puts nothing on the PATH: the program of its folder, or its Start menu entry to open it from a window
_nodiscard xsuite::install::LaunchCommand installed_command(const xsuite::status::AppView& view, xsuite::install::LaunchCommand command,
    const bool from_window);

} // namespace end

#endif /* XSUITE_PLATFORM_RUNTIME_H */
