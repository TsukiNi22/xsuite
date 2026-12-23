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
##  @file names.hpp

File Description:
##  What may be written in a command: names, versions and tags coming from outside
\**************************************************************/

#ifndef XSUITE_NAMES_H
    #define XSUITE_NAMES_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <string_view>      // std::string_view

namespace xsuite::source { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

// None of them starts with '-' or '.', none holds a space, a '/' or a shell character
_nodiscard bool is_package_name(std::string_view name);
_nodiscard bool is_version_text(std::string_view version); // "1.2.0-3.fc44", "2:1.0~rc1"
_nodiscard bool is_tag(std::string_view tag);

} // namespace end

#endif /* XSUITE_NAMES_H */
