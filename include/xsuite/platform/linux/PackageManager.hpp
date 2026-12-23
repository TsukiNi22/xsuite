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
##  @file PackageManager.hpp

File Description:
##  The package managers of the Linux distributions
\**************************************************************/

#ifndef XSUITE_PACKAGEMANAGER_H
    #define XSUITE_PACKAGEMANAGER_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>                       // _cold, _nodiscard
    #include "../../core/source/IPackageManager.hpp" // xsuite::source::IPackageManager, Runner
    #include "root.hpp"                              // xsuite::platform::is_root_controlled
    #include <x/app/paths/Paths.hpp>                 // x::app::executable_path
    #include <functional>                            // std::function
    #include <filesystem>                            // std::filesystem::path
    #include <optional>                              // std::optional
    #include <cstdint>                               // std::uint64_t
    #include <string>                                // std::string

namespace xsuite::platform { // namespace start

//----------------------------------------------------------------//
/* ENUM */
enum class PackageTool {
    None,
    Dnf,
    Apt,
    Pacman,
};

//----------------------------------------------------------------//
/* PROTOTYPE */
_cold _nodiscard xsuite::platform::PackageTool detect_package_tool(void); // of this computer
_nodiscard xsuite::source::Runner system_runner(void); // the program of the PATH, its errors dropped

//----------------------------------------------------------------//
/* CLASS */
class PackageManager final: public xsuite::source::IPackageManager {
    private:
        xsuite::platform::PackageTool _tool;
        xsuite::source::Runner _runner;
        std::filesystem::path _cache; // files pacman keeps of what it installed
        std::filesystem::path _program; // xsuite, run with root for the files the user can change
        std::function<bool(const std::filesystem::path&)> _trusted; // only root writes it

    public:
        // ---------- Pre-Function -------- //
        _nodiscard std::string name(void) const override;
        _nodiscard std::optional<std::string> installed(const std::string& package) const override;
        _nodiscard std::optional<std::uint64_t> size(const std::string& package) const override;
        _nodiscard xsuite::source::Actions install(const std::string& package) const override;
        _nodiscard xsuite::source::Actions upgrade(const std::string& package) const override;
        _nodiscard xsuite::source::Actions remove(const std::string& package) const override;
        _nodiscard xsuite::source::Actions replace(const std::string& from, const std::string& to) const override;
        _nodiscard xsuite::source::Actions keep(const std::string& package, const std::string& version,
            const std::filesystem::path& folder) const override;
        _nodiscard xsuite::source::Actions restore(const std::string& current, const std::string& package,
            const std::string& version, const std::filesystem::path& folder) const override;
        _nodiscard xsuite::source::Actions installBundle(const std::filesystem::path& bundle, const std::string& app,
            const std::string& version) const override;

        // ---------- Constructor --------- //
        explicit PackageManager(const xsuite::platform::PackageTool tool = xsuite::platform::detect_package_tool(),
            xsuite::source::Runner runner = xsuite::platform::system_runner(),
            std::filesystem::path cache = "/var/cache/pacman/pkg",
            std::filesystem::path program = x::app::executable_path(),
            std::function<bool(const std::filesystem::path&)> trusted = xsuite::platform::is_root_controlled);
};

} // namespace end

#endif /* XSUITE_PACKAGEMANAGER_H */
