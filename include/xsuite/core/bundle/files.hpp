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
##  @file files.hpp

File Description:
##  Which files of a release a bundle holds and how they are named
\**************************************************************/

#ifndef XSUITE_FILES_H
    #define XSUITE_FILES_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>             // _nodiscard
    #include "../catalog/CatalogType.hpp"  // xsuite::catalog::Entry, Release
    #include "BundleType.hpp"              // xsuite::bundle::Target
    #include <x/suite/update/feed.hpp>     // x::suite::Asset
    #include <string_view>                 // std::string_view
    #include <filesystem>                  // std::filesystem::path
    #include <optional>                    // std::optional
    #include <string>                      // std::string
    #include <vector>                      // std::vector

namespace xsuite::bundle { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

/* target */
_nodiscard std::string target_name(const xsuite::bundle::Target target); // "dnf", "apt"...
_nodiscard std::optional<xsuite::bundle::Target> parse_target(std::string_view name);

/* files */
_nodiscard std::string package_of_file(std::string_view name); // "xnote" of "xnote-1.0.0-1.x86_64.rpm"
// The files of the release a computer of this kind installs, none: nothing for it
_nodiscard std::vector<x::suite::Asset> picked(const xsuite::catalog::Entry& entry, const xsuite::catalog::Release& release,
    const xsuite::bundle::Target target);

//----------------------------------------------------------------//
/* FUNCTION */

// Relative: files/<sha256>/<name>. The catalog was checked: a name without folder, a digest of hexadecimal digits
_nodiscard inline std::filesystem::path file_in_bundle(const x::suite::Asset& asset)
{
    return std::filesystem::path("files") / asset.sha256 / asset.name;
}

// The bundle of a file given by Bundle::held, whose url is <folder>/files/<sha256>/<name>
_nodiscard inline std::filesystem::path folder_of(const x::suite::Asset& held)
{
    return std::filesystem::path(held.url).parent_path().parent_path().parent_path();
}

} // namespace end

#endif /* XSUITE_FILES_H */
