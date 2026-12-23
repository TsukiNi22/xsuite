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
##  @file platform.hpp

File Description:
##  The parts of the hub which depend on the system
\**************************************************************/

#ifndef XSUITE_PLATFORM_H
    #define XSUITE_PLATFORM_H

//----------------------------------------------------------------//
    /* INCLUDE */

    // Same names of namespace xsuite::platform on every system
    #ifdef _WIN32
        #include "windows/PackageManager.hpp" // xsuite::platform::PackageManager
        #include "windows/Scheduler.hpp"      // xsuite::platform::Scheduler
        #include "windows/runtime.hpp"        // xsuite::platform::system_probes
    #else
        #include "linux/PackageManager.hpp"   // xsuite::platform::PackageManager
        #include "linux/Scheduler.hpp"        // xsuite::platform::Scheduler
        #include "linux/runtime.hpp"          // xsuite::platform::system_probes
    #endif
    #include "desktop.hpp"                    // xsuite::platform::open_url, notify, wait_for_interrupt
    #include "launch.hpp"                     // xsuite::platform::run_attached, run_detached

#endif /* XSUITE_PLATFORM_H */
