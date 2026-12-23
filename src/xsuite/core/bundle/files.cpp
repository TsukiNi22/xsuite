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
##  @file files.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#include "xsuite/core/bundle/files.hpp"
#include <string_view>
#include <filesystem>
#include <algorithm>
#include <optional>
#include <cstddef>
#include <string>
#include <vector>
#include <array>

// Processors the packages of which are not put in a bundle
static constexpr std::array<std::string_view, 8> FOREIGN = {"aarch64", "arm64", "armv7", "armhf", "i686", "i386", "riscv64", "ppc64le"};

static std::string_view extension(const xsuite::bundle::Target target)
{
    switch (target) {
        case xsuite::bundle::Target::Dnf:    return ".rpm";
        case xsuite::bundle::Target::Apt:    return ".deb";
        case xsuite::bundle::Target::Pacman: return ".pkg.tar.zst";
        default:                             return "";
    }
}

static bool is_runtime_package(const std::string& name, const xsuite::bundle::Target target)
{
    return name.ends_with(extension(target)) && !name.ends_with(".src.rpm")
        && std::ranges::none_of(FOREIGN, [&name](const std::string_view arch) {return name.find(arch) != std::string::npos;});
}

// The packages of this name among the files of a release
static std::vector<x::suite::Asset> packages_named(const xsuite::catalog::Release& release, const std::string& package,
    const xsuite::bundle::Target target)
{
    std::vector<x::suite::Asset> files;

    for (const x::suite::Asset& asset: release.assets) {
        if (is_runtime_package(asset.name, target) && xsuite::bundle::package_of_file(asset.name) == package)
            files.push_back(asset);
    }
    return files;
}

std::string xsuite::bundle::target_name(const xsuite::bundle::Target target)
{
    switch (target) {
        case xsuite::bundle::Target::Dnf:     return "dnf";
        case xsuite::bundle::Target::Apt:     return "apt";
        case xsuite::bundle::Target::Pacman:  return "pacman";
        case xsuite::bundle::Target::Windows: return "windows";
        default:                              return "android";
    }
}

std::optional<xsuite::bundle::Target> xsuite::bundle::parse_target(const std::string_view name)
{
    for (const xsuite::bundle::Target target: {xsuite::bundle::Target::Dnf, xsuite::bundle::Target::Apt,
        xsuite::bundle::Target::Pacman, xsuite::bundle::Target::Windows, xsuite::bundle::Target::Android}) {
        if (xsuite::bundle::target_name(target) == name) return target;
    }
    return std::nullopt;
}

std::string xsuite::bundle::package_of_file(const std::string_view name)
{
    if (name.ends_with(".deb")) return std::string(name.substr(0, name.find('_')));
    // rpm and pacman: the version starts at the first "-<digit>"
    for (std::size_t dash = name.find('-'); dash != std::string_view::npos; dash = name.find('-', dash + 1)) {
        if (dash + 1 < name.size() && name[dash + 1] >= '0' && name[dash + 1] <= '9') return std::string(name.substr(0, dash));
    }
    return std::string(name.substr(0, name.find('.')));
}

std::vector<x::suite::Asset> xsuite::bundle::picked(const xsuite::catalog::Entry& entry, const xsuite::catalog::Release& release,
    const xsuite::bundle::Target target)
{
    if (target == xsuite::bundle::Target::Windows || target == xsuite::bundle::Target::Android) {
        const std::string& wanted = target == xsuite::bundle::Target::Windows ? entry.manifest.windowsAsset : entry.manifest.androidAsset;

        for (const x::suite::Asset& asset: release.assets) {
            if (!wanted.empty() && asset.name == wanted) return {asset};
        }
        return {};
    }

    const std::string name = entry.manifest.universe.empty() ? entry.manifest.name : entry.manifest.universe;

    if (release.pre) {
        std::vector<x::suite::Asset> files = packages_named(release, name + "-pre", target);
        if (!files.empty()) return files;
    }
    return packages_named(release, name, target);
}
