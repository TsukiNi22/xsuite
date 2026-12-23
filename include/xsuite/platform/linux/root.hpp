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
##  What keeps root from trusting a path the user can change
\**************************************************************/

#ifndef XSUITE_PLATFORM_LINUX_ROOT_H
    #define XSUITE_PLATFORM_LINUX_ROOT_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <filesystem>       // std::filesystem::path
    #include <cstdint>          // std::uint64_t

namespace xsuite::platform { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

// A regular file no larger than the limit, not reached by a link, to a new file of its owner only
_nodiscard bool copy_regular(const std::filesystem::path& from, const std::filesystem::path& to, const std::uint64_t limit);
// The file and every folder above belong to root, and only root writes them
_nodiscard bool is_root_controlled(const std::filesystem::path& file);

} // namespace end

#endif /* XSUITE_PLATFORM_LINUX_ROOT_H */
