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
##  @file session.hpp

File Description:
##  The local web page: a server on the loopback address, until Ctrl+C
\**************************************************************/

#ifndef XSUITE_WEB_SESSION_H
    #define XSUITE_WEB_SESSION_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #include "../Context.hpp"  // xsuite::ui::Context
    #include <cstdint>         // std::uint16_t
    #include <ostream>         // std::ostream

namespace xsuite::web { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

// Port 0: any free one. The address with its ticket is printed, and opened in the browser when asked
int run_session(xsuite::ui::Context& context, const std::uint16_t port, const bool open, std::ostream& out);

} // namespace end

#endif /* XSUITE_WEB_SESSION_H */
