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
##  @file IPackageManager.hpp

File Description:
##  The package manager of the system, as the core sees it
\**************************************************************/

#ifndef IPACKAGEMANAGER_H
    #define IPACKAGEMANAGER_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>            // _nodiscard
    #include "SourceType.hpp"             // xsuite::source::Actions
    #include <x/app/process/Command.hpp>  // x::app::CommandResult
    #include <x/suite/update/feed.hpp>    // x::suite::Asset
    #include <filesystem>                 // std::filesystem::path
    #include <functional>                 // std::function
    #include <optional>                   // std::optional
    #include <cstdint>                    // std::uint64_t
    #include <string>                     // std::string
    #include <vector>                     // std::vector

namespace xsuite::source { // namespace start

//----------------------------------------------------------------//
/* TYPEDEF */

// Runs a program which only answers: <program, arguments>
using Runner = std::function<x::app::CommandResult(const std::string&, const std::vector<std::string>&)>;

//----------------------------------------------------------------//
/* CLASS */
class IPackageManager {
    public:
        // ---------- Pre-Function -------- //
        _nodiscard virtual std::string name(void) const = 0; // "dnf", "apt", "pacman", empty: none
        _nodiscard virtual std::optional<std::string> installed(const std::string& package) const = 0; // version and build
        _nodiscard virtual std::optional<std::uint64_t> size(const std::string& package) const = 0; // bytes installed
        /* actions: none without a package manager. The names and versions are checked by the caller */
        _nodiscard virtual xsuite::source::Actions install(const std::string& package) const = 0;
        _nodiscard virtual xsuite::source::Actions upgrade(const std::string& package) const = 0;
        _nodiscard virtual xsuite::source::Actions remove(const std::string& package) const = 0;
        _nodiscard virtual xsuite::source::Actions replace(const std::string& from, const std::string& to) const = 0; // change of channel
        // The file of a version fetched in the folder, to go back to it later
        _nodiscard virtual xsuite::source::Actions keep(const std::string& package, const std::string& version,
            const std::filesystem::path& folder) const = 0;
        // From the current package back to a version of one, none: this version can't be found again
        _nodiscard virtual xsuite::source::Actions restore(const std::string& current, const std::string& package,
            const std::string& version, const std::filesystem::path& folder) const = 0;

        // ------------ Function ---------- //
        /* bundle */
        // One action of root, which checks its own copy of the files before it installs it; none: not possible here
        _nodiscard virtual xsuite::source::Actions installBundle(const std::filesystem::path&, const std::string&,
            const std::string&) const {return {};}; // folder of the bundle, application, version
        /* asset */
        // true: an application is an archive of its release, unpacked by the actions of unpack, not a package
        _nodiscard virtual bool fromAssets(void) const {return false;};
        _nodiscard virtual xsuite::source::Actions unpack(const x::suite::Asset&, const std::filesystem::path&,
            const std::filesystem::path&) const {return {};}; // asset, archive to write, folder

        // ----------- Destructor --------- //
        virtual ~IPackageManager() = default;
};

} // namespace end

#endif /* IPACKAGEMANAGER_H */
