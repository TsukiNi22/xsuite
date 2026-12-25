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
##  @file BundleType.hpp

File Description:
##  Types of the offline bundle: where it installs, what is put in it
\**************************************************************/

#ifndef XSUITE_BUNDLETYPE_H
    #define XSUITE_BUNDLETYPE_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #include <cstdint>                   // std::uint64_t
    #include <string>                    // std::string
    #include <vector>                    // std::vector

namespace xsuite::bundle { // namespace start

//----------------------------------------------------------------//
/* ENUM */

// The kind of computer a bundle installs on, one kind of file each
enum class Target {
    Dnf,
    Apt,
    Pacman,
    Windows,
    Android,
};

//----------------------------------------------------------------//
/* STRUCT */
struct Request {
    xsuite::bundle::Target target = xsuite::bundle::Target::Dnf;
    std::vector<std::string> apps; // empty: every application under the limit
    std::uint64_t limit = 20 * 1024 * 1024; // bytes of the files of an application put without being named
};

struct Report {
    std::vector<std::string> apps; // inside, libraries included
    std::vector<std::string> skipped; // left to be installed with the network
    std::uint64_t bytes = 0; // of the files inside
    std::size_t removed = 0; // files of the former bundle, not held anymore
};

} // namespace end

#endif /* BUNDLETYPE_H */
