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
##  @file MockPackageManager.hpp

File Description:
##  Package manager of the tests: the installed packages are given by hand
\**************************************************************/

#ifndef XSUITE_MOCKPACKAGEMANAGER_H
    #define XSUITE_MOCKPACKAGEMANAGER_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>                        // _nodiscard
    #include "xsuite/core/source/IPackageManager.hpp" // xsuite::source::IPackageManager
    #include <filesystem>                             // std::filesystem::path
    #include <optional>                               // std::optional
    #include <cstdint>                                // std::uint64_t
    #include <string>                                 // std::string
    #include <vector>                                 // std::vector
    #include <map>                                    // std::map

namespace tests::tools { // namespace start

//----------------------------------------------------------------//
/* CLASS */
class MockPackageManager final: public xsuite::source::IPackageManager {
    public:
        std::map<std::string, std::string> packages; // <package, version>
        std::map<std::string, std::uint64_t> sizes; // <package, bytes>
        bool restorable = true; // false: no version can be found again
        bool assets = false; // true: the applications are archives of their releases, like on Windows
        bool bundles = true; // false: nothing installs a bundle with root, like from a build

        // ------------ Function ---------- //
        _nodiscard std::string name(void) const override {return "dnf";};
        _nodiscard std::optional<std::string> installed(const std::string& package) const override
            {return this->packages.contains(package) ? std::optional<std::string>{this->packages.at(package)} : std::nullopt;};
        _nodiscard std::optional<std::uint64_t> size(const std::string& package) const override
            {return this->sizes.contains(package) ? std::optional<std::uint64_t>{this->sizes.at(package)} : std::nullopt;};
        _nodiscard xsuite::source::Actions install(const std::string& package) const override
            {return {{{"mock", "install", package}, true, false}};};
        _nodiscard xsuite::source::Actions upgrade(const std::string& package) const override
            {return {{{"mock", "upgrade", package}, true, false}};};
        _nodiscard xsuite::source::Actions remove(const std::string& package) const override
            {return {{{"mock", "remove", package}, true, false}};};
        _nodiscard xsuite::source::Actions replace(const std::string& from, const std::string& to) const override
            {return {{{"mock", "replace", from, to}, true, false}};};
        _nodiscard xsuite::source::Actions keep(const std::string& package, const std::string& version, const std::filesystem::path&) const override
            {return {{{"mock", "keep", package, version}, false, true}};};
        _nodiscard xsuite::source::Actions restore(const std::string&, const std::string& package, const std::string& version, const std::filesystem::path&) const override
            {return this->restorable ? xsuite::source::Actions{{{"mock", "restore", package, version}, true, false}} : xsuite::source::Actions{};};
        _nodiscard bool fromAssets(void) const override {return this->assets;};
        _nodiscard xsuite::source::Actions installBundle(const std::filesystem::path& bundle, const std::string& app, const std::string& version) const override
            {return this->bundles ? xsuite::source::Actions{{{"mock", "install-bundle", bundle.filename().string(), app, version}, true, false}} : xsuite::source::Actions{};};
        _nodiscard xsuite::source::Actions unpack(const x::suite::Asset& asset, const std::filesystem::path& archive,
            const std::filesystem::path& folder) const override
            {return {{{"mock", "unpack", asset.name, archive.string(), folder.string()}, false, false}};};
};

} // namespace end

#endif /* XSUITE_MOCKPACKAGEMANAGER_H */
