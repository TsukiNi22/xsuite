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
##  The side of an installation which runs with the rights of root: it trusts nothing of the user
\**************************************************************/

#ifndef XSUITE_ROOT_H
    #define XSUITE_ROOT_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>                // _nodiscard
    #include "../source/IPackageManager.hpp"  // xsuite::source::Runner
    #include "../bundle/BundleType.hpp"       // xsuite::bundle::Target
    #include "InstallType.hpp"                // xsuite::install::Outcome
    #include "executor.hpp"                   // xsuite::install::Executor, x::app::OutputLine
    #include <functional>                     // std::function
    #include <filesystem>                     // std::filesystem::path
    #include <optional>                       // std::optional
    #include <cstdint>                        // std::uint64_t
    #include <string>                         // std::string

namespace xsuite::install { // namespace start

//----------------------------------------------------------------//
/* STRUCT */

// What the user asks for: the folder is only read, through copies
struct BundleRequest {
    std::filesystem::path bundle;
    std::string app;
    std::string version; // of the release which was shown
};

struct RestoreRequest {
    std::filesystem::path folder; // where the package of the version was kept
    std::string current; // package installed now
    std::string package; // package to go back to
    std::string version; // version and build
};

// What the root side works with: nothing of it comes from the account of the user
struct RootHost {
    xsuite::bundle::Target target = xsuite::bundle::Target::Dnf;
    std::filesystem::path tools = "/usr/bin"; // of dnf, rpm, apt-get...
    std::filesystem::path stage = "/var/cache"; // only root writes it
    std::string key; // PEM of the key which signs the catalog of a bundle
    std::function<std::optional<std::string>(const std::string&)> installed; // version of a package
    xsuite::source::Runner query; // a program which only answers
    xsuite::install::Executor run; // an action, the rights already there
    // A regular file no larger than the limit, not reached by a link, written as a new file
    std::function<bool(const std::filesystem::path&, const std::filesystem::path&, const std::uint64_t)> copy;
};

//----------------------------------------------------------------//
/* PROTOTYPE */

// The package of the repositories first, else the files of the bundle, checked on a copy only root writes
_nodiscard xsuite::install::Outcome root_bundle(const xsuite::install::BundleRequest& request,
    const xsuite::install::RootHost& host, const x::app::OutputLine& line);
// Back to a version of a package: from the repositories first, else from the kept file, checked the same way
_nodiscard xsuite::install::Outcome root_restore(const xsuite::install::RestoreRequest& request,
    const xsuite::install::RootHost& host, const x::app::OutputLine& line);

} // namespace end

#endif /* XSUITE_ROOT_H */
