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
##  @file SourceType.hpp

File Description:
##  Actions which change what is installed: one program each, run as the user or as root
\**************************************************************/

#ifndef XSUITE_SOURCETYPE_H
    #define XSUITE_SOURCETYPE_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #include <string>  // std::string
    #include <vector>  // std::vector

namespace xsuite::source { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct Action {
    std::vector<std::string> command; // the program then its arguments, no shell
    bool root = false;
    bool optional = false; // its failure doesn't stop the ones after
};

//----------------------------------------------------------------//
/* TYPEDEF */
using Actions = std::vector<xsuite::source::Action>;

} // namespace end

#endif /* SOURCETYPE_H */
