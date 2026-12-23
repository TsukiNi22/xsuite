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
##  @file runtime.hpp

File Description:
##  What runs of an installed application, its problems and its size
\**************************************************************/

#ifndef XSUITE_RUNTIME_H
    #define XSUITE_RUNTIME_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>                // _nodiscard
    #include "../source/IPackageManager.hpp"  // xsuite::source::IPackageManager
    #include "StatusType.hpp"                 // xsuite::status::AppView, Runtime
    #include "installed.hpp"                  // xsuite::status::ProgramVersion
    #include <functional>                     // std::function
    #include <filesystem>                     // std::filesystem::path
    #include <optional>                       // std::optional
    #include <cstdint>                        // std::uint64_t
    #include <string>                         // std::string
    #include <vector>                         // std::vector

namespace xsuite::status { // namespace start

//----------------------------------------------------------------//
/* STRUCT */

// What is asked to the computer, read only. One left empty is not asked
struct Probes {
    std::function<x::suite::Status(const x::suite::Manifest&)> state; // running and service
    std::function<bool(const std::string&)> failed; // <service>
    std::function<std::vector<std::string>(const std::string&)> errors; // <service>: its last error lines
    std::function<std::optional<std::uint64_t>(const xsuite::status::AppView&)> size;
    xsuite::status::ProgramVersion version;
};

//----------------------------------------------------------------//
/* PROTOTYPE */

// Empty without an installed application
_nodiscard xsuite::status::Runtime read_runtime(const xsuite::status::AppView& view, const xsuite::status::Probes& probes);

/* size */
// Regular files of the folder, links not followed; nullopt: no such folder
_nodiscard std::optional<std::uint64_t> folder_size(const std::filesystem::path& folder);
// The package, else the folder of the build from the sources in `data`, else the program
_nodiscard std::optional<std::uint64_t> installed_size(const xsuite::status::AppView& view,
    const xsuite::source::IPackageManager& packages, const std::filesystem::path& data);
_nodiscard std::string issue_name(const xsuite::status::IssueKind kind); // "service-failed", "silent", "journal"

} // namespace end

#endif /* XSUITE_RUNTIME_H */
