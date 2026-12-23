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
##  @file desktop.hpp

File Description:
##  What the desktop session does for a front-end: browser and interruption
\**************************************************************/

#ifndef XSUITE_PLATFORM_DESKTOP_H
    #define XSUITE_PLATFORM_DESKTOP_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #include <string>  // std::string

namespace xsuite::platform { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

void open_url(const std::string& url); // in the browser of the session, throws InvalidArgument without one
bool notify(const std::string& title, const std::string& text); // desktop notification, false: no way to show it
void wait_for_interrupt(void); // until Ctrl+C or a request to end (SIGINT, SIGTERM)

} // namespace end

#endif /* XSUITE_PLATFORM_DESKTOP_H */
