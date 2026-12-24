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
    #include "../../core/status/installed.hpp"        // xsuite::status::ProgramVersion
    #include "../../core/install/launch.hpp"          // xsuite::install::LaunchCommand
    #include "../../core/status/runtime.hpp"          // xsuite::status::Probes
    #include "PackageManager.hpp"                     // xsuite::platform::system_runner
    #include <filesystem>                             // std::filesystem::path

namespace xsuite::platform { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

// Processes, systemd user units, their journal and the sizes; `packages` outlives the probes
_nodiscard xsuite::status::Probes system_probes(const xsuite::source::IPackageManager& packages, std::filesystem::path data,
    xsuite::source::Runner runner = xsuite::platform::system_runner());

//----------------------------------------------------------------//
/* FUNCTION */

// What the program of the PATH answers
_nodiscard inline xsuite::status::ProgramVersion program_version(void) {return xsuite::status::program_version();};

// Linux keeps the command: everything installed is on the PATH
_nodiscard inline xsuite::install::LaunchCommand installed_command(_unused const xsuite::status::AppView& view,
    xsuite::install::LaunchCommand command, _unused const bool from_window)
{
    return command;
}

} // namespace end

#endif /* XSUITE_PLATFORM_RUNTIME_H */
