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
##  @file links.hpp

File Description:
##  The addresses of an application: repository, clone, documentation, changelog, packages
\**************************************************************/

#ifndef XSUITE_LINKS_H
    #define XSUITE_LINKS_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include "CatalogType.hpp"  // xsuite::catalog::Entry
    #include <string>           // std::string
    #include <vector>           // std::vector

namespace xsuite::catalog { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct Link {
    std::string name; // "repository", "clone", "docs", "changelog", "releases", "packages"
    std::string url;
};

//----------------------------------------------------------------//
/* PROTOTYPE */

// Only the ones the manifest allows, always https
_nodiscard std::vector<xsuite::catalog::Link> links(const xsuite::catalog::Entry& entry);

} // namespace end

#endif /* XSUITE_LINKS_H */
