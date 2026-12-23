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
##  @file build.hpp

File Description:
##  Build of a tag from the sources, in a folder of the user
\**************************************************************/

#ifndef XSUITE_SOURCE_BUILD_H
    #define XSUITE_SOURCE_BUILD_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include "SourceType.hpp"   // xsuite::source::Actions
    #include <filesystem>       // std::filesystem::path
    #include <string>           // std::string

namespace xsuite::source { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct BuildFolders {
    std::filesystem::path checkout; // the sources, removed afterwards
    std::filesystem::path build; // the build, removed afterwards
    std::filesystem::path prefix; // where it is installed
};

//----------------------------------------------------------------//
/* PROTOTYPE */

// git clone of the tag, then CMake. Throws InvalidArgument: the address or the tag can't be used
_nodiscard xsuite::source::Actions build_actions(const std::string& repo, const std::string& tag,
    const xsuite::source::BuildFolders& folders, const unsigned jobs);

} // namespace end

#endif /* XSUITE_SOURCE_BUILD_H */
