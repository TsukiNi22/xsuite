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
##  @file runtime.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/platform/windows/runtime.hpp"
#include "xsuite/core/status/installed.hpp"
#include <x/suite/status/Status.hpp>
#include <filesystem>
#include <utility>

xsuite::status::Probes xsuite::platform::system_probes(const xsuite::source::IPackageManager& packages, std::filesystem::path data)
{
    xsuite::status::Probes probes;

    probes.state = [](const x::suite::Manifest& manifest) {
        x::suite::Manifest asked = manifest;

        asked.program.clear(); // the version is already known, nothing to run
        asked.service.clear(); // systemd only
        return x::suite::read_status(asked);
    };
    probes.size = [&packages, data = std::move(data)](const xsuite::status::AppView& view) {
        return xsuite::status::installed_size(view, packages, data);
    };
    probes.version = xsuite::status::program_version();
    return probes;
}
