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
##  @file installed.hpp

File Description:
##  Installed versions, and their comparison with the latest ones
\**************************************************************/

#ifndef XSUITE_INSTALLED_H
    #define XSUITE_INSTALLED_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>                 // _nodiscard
    #include "../source/IPackageManager.hpp"   // xsuite::source::IPackageManager
    #include "StatusType.hpp"                  // xsuite::status::*
    #include <string_view>                     // std::string_view
    #include <functional>                      // std::function
    #include <optional>                        // std::optional
    #include <string>                          // std::string

namespace xsuite::status { // namespace start

//----------------------------------------------------------------//
/* TYPEDEF */

// Version an installed program answers with, nullopt: none
using ProgramVersion = std::function<std::optional<std::string>(const x::suite::Manifest&)>;

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard xsuite::status::ProgramVersion program_version(void); // runs "<program> --version"

/* version */
// The build of a package ("-3") counts only when both versions give one
_nodiscard bool is_newer(std::string_view latest, std::string_view installed);

/* state */
// Package first, then the build from the sources (its version), then what the program answers
_nodiscard std::optional<xsuite::status::Installed> read_installed(const xsuite::catalog::Entry& entry,
    const xsuite::source::IPackageManager& packages, const xsuite::status::ProgramVersion& version,
    const std::optional<std::string>& built = std::nullopt);
_nodiscard xsuite::status::AppView make_view(const xsuite::catalog::Entry& entry,
    const std::optional<xsuite::catalog::Channel> chosen, std::optional<xsuite::status::Installed> installed);
_nodiscard std::string state_name(const xsuite::status::State state); // "not-installed", "up-to-date"...

} // namespace end

#endif /* XSUITE_INSTALLED_H */
