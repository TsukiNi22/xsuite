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
##  The applications of Windows: the archive of their release, unpacked per user
\**************************************************************/

#ifndef XSUITE_PACKAGEMANAGER_H
    #define XSUITE_PACKAGEMANAGER_H

//----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>                       // _cold, _nodiscard
    #include "../../core/source/IPackageManager.hpp" // xsuite::source::IPackageManager
    #include <x/app/paths/Paths.hpp>                 // x::app::executable_path
    #include <filesystem>                            // std::filesystem::path
    #include <optional>                              // std::optional
    #include <cstdint>                               // std::uint64_t
    #include <string>                                // std::string

namespace xsuite::platform { // namespace start

//----------------------------------------------------------------//
/* CLASS */

// No package manager: nothing is installed by packages, each version is unpacked in its own folder
class PackageManager final: public xsuite::source::IPackageManager {
    private:
        std::filesystem::path _program; // xsuite, fetches the archives

    public:
        // ---------- Pre-Function -------- //
        _nodiscard xsuite::source::Actions unpack(const x::suite::Asset& asset, const std::filesystem::path& archive,
            const std::filesystem::path& folder) const override;

        // ------------ Function ---------- //
        _nodiscard std::string name(void) const override {return "windows";};
        _nodiscard bool fromAssets(void) const override  {return true;};
        /* packages: none */
        _nodiscard std::optional<std::string> installed(const std::string&) const override                {return std::nullopt;};
        _nodiscard std::optional<std::uint64_t> size(const std::string&) const override                   {return std::nullopt;};
        _nodiscard xsuite::source::Actions install(const std::string&) const override                     {return {};};
        _nodiscard xsuite::source::Actions upgrade(const std::string&) const override                     {return {};};
        _nodiscard xsuite::source::Actions remove(const std::string&) const override                      {return {};};
        _nodiscard xsuite::source::Actions replace(const std::string&, const std::string&) const override {return {};};
        _nodiscard xsuite::source::Actions keep(const std::string&, const std::string&, const std::filesystem::path&) const override
            {return {};};
        _nodiscard xsuite::source::Actions restore(const std::string&, const std::string&, const std::string&,
            const std::filesystem::path&) const override {return {};};

        // ---------- Constructor --------- //
        _cold explicit PackageManager(std::filesystem::path program = x::app::executable_path());
};

} // namespace end

#endif /* XSUITE_PACKAGEMANAGER_H */
