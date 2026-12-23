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
##  @file Bundle.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#include "xsuite/core/bundle/Bundle.hpp"
#include "xsuite/core/bundle/files.hpp"
#include <system_error>
#include <filesystem>
#include <cstdint>
#include <vector>

bool xsuite::bundle::Bundle::holds(const x::suite::Asset& asset) const
{
    std::error_code error;
    const std::uintmax_t size = std::filesystem::file_size(this->_folder / xsuite::bundle::file_in_bundle(asset), error);

    return !error && size == asset.size;
}

std::vector<x::suite::Asset> xsuite::bundle::Bundle::held(const xsuite::catalog::Entry& entry,
    const xsuite::catalog::Release& release, const xsuite::bundle::Target target) const
{
    std::vector<x::suite::Asset> files = xsuite::bundle::picked(entry, release, target);

    for (x::suite::Asset& asset: files) {
        if (!this->holds(asset)) return {};
        asset.url = (this->_folder / xsuite::bundle::file_in_bundle(asset)).string();
    }
    return files;
}
