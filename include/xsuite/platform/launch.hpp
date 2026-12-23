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
##  Start of a program which keeps the terminal, or which lives on its own
\**************************************************************/

#ifndef XSUITE_PLATFORM_LAUNCH_H
    #define XSUITE_PLATFORM_LAUNCH_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #include <string>  // std::string
    #include <vector>  // std::vector

namespace xsuite::platform { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

// Both throw InvalidArgument when the program can't be started
int run_attached(const std::vector<std::string>& command); // the terminal is its own until it ends; returns its exit code
void run_detached(const std::vector<std::string>& command); // its own session, no input nor output

} // namespace end

#endif /* XSUITE_PLATFORM_LAUNCH_H */
