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
##  The terminal interface on the terminal of the process
\**************************************************************/

#ifndef XSUITE_SESSION_H
    #define XSUITE_SESSION_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include "../Context.hpp"   // xsuite::ui::Context

namespace xsuite::tty { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

// Until the user quits, the catalog fetched in the background; throws CliTTY without a terminal
_nodiscard int run_session(xsuite::ui::Context& context);

} // namespace end

#endif /* XSUITE_SESSION_H */
