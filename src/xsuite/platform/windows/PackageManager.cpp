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
##  @file PackageManager.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/platform/windows/PackageManager.hpp"
#include <filesystem>
#include <utility>
#include <string>

_cold xsuite::platform::PackageManager::PackageManager(std::filesystem::path program)
: _program{std::move(program)}
{
    /* Nothing */
}

xsuite::source::Actions xsuite::platform::PackageManager::unpack(const x::suite::Asset& asset,
    const std::filesystem::path& archive, const std::filesystem::path& folder) const
{
    // The fetch writes the file only when it is the published one, tar is the one of Windows
    return {
        {{this->_program.string(), "asset", "fetch", asset.url, asset.sha256, std::to_string(asset.size), archive.string()},
            false, false},
        {{"tar.exe", "-xf", archive.string(), "-C", folder.string(), "--strip-components=1"}, false, false},
    };
}
