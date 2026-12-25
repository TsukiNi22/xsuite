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
#include <x/suite/status/Status.hpp>
#include <x/suite/installed.hpp>
#include <system_error>
#include <filesystem>
#include <optional>
#include <utility>
#include <string>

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
    probes.version = xsuite::platform::program_version();
    return probes;
}

xsuite::status::ProgramVersion xsuite::platform::program_version(void)
{
    return [asked = xsuite::status::program_version()](const x::suite::Manifest& manifest) -> std::optional<std::string> {
        const std::optional<x::suite::InstalledApp> app = x::suite::installed_app(manifest.name);

        if (app && !app->version.empty()) return app->version;
        return asked(manifest);
    };
}

xsuite::install::LaunchCommand xsuite::platform::installed_command(const xsuite::status::AppView& view,
    xsuite::install::LaunchCommand command, const bool from_window)
{
    if (!view.installed || view.installed->origin != xsuite::status::Origin::Program) return command;

    const std::string& name = view.entry.manifest.name;
    const std::optional<x::suite::InstalledApp> app = x::suite::installed_app(name);
    if (!app) return command;

    std::error_code error;
    if (from_window && !app->menu.empty()) {
        const std::filesystem::path shortcut = app->menu / (name + ".lnk"); // its window

        if (std::filesystem::is_regular_file(shortcut, error))
            return xsuite::install::LaunchCommand{"explorer.exe", {shortcut.string()}};
    }

    const std::filesystem::path program = app->folder / (command.program + ".exe");

    if (std::filesystem::is_regular_file(program, error)) command.program = program.string();
    return command;
}
