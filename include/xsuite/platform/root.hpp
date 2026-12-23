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
##  @file root.hpp

File Description:
##  What the root side of an installation uses on this system
\**************************************************************/

#ifndef XSUITE_PLATFORM_ROOT_H
    #define XSUITE_PLATFORM_ROOT_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>              // _nodiscard
    #include "../core/install/root.hpp"     // xsuite::install::RootHost
    #include <optional>                     // std::optional
    #include <string>                       // std::string

namespace xsuite::platform { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

// key: PEM which signs the catalog of a bundle. nullopt: nothing is installed from a bundle with root here
_nodiscard std::optional<xsuite::install::RootHost> root_host(std::string key);

} // namespace end

#endif /* XSUITE_PLATFORM_ROOT_H */
