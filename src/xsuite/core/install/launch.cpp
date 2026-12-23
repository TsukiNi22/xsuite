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
##  @file launch.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/core/install/launch.hpp"
#include "xsuite/core/source/names.hpp"
#include <system_error>
#include <filesystem>
#include <string>
#include <vector>

std::vector<std::string> xsuite::install::launch_command(const xsuite::status::AppView& view, const std::filesystem::path& data,
    const std::vector<std::string>& arguments)
{
    const x::suite::Manifest& manifest = view.entry.manifest;

    if (view.entry.kind == xsuite::catalog::Kind::Library)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, manifest.name + " is a library");
    if (!view.installed)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, manifest.name + " is not installed");

    // "<program> --version": only its first word is used
    std::string program = manifest.program.substr(0, manifest.program.find(' '));

    if (program.empty()) program = manifest.name;
    if (!xsuite::source::is_package_name(program))
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "not a program name: " + program);
    if (view.installed->origin == xsuite::status::Origin::Source) {
        const std::filesystem::path folder = data / "apps" / manifest.name / view.installed->version;
        std::error_code error;

        // An unpacked archive holds the program at its root, a build in bin
        program = std::filesystem::is_regular_file(folder / (program + ".exe"), error)
            ? (folder / (program + ".exe")).string() : (folder / "bin" / program).string();
    }

    std::vector<std::string> command = {program};

    command.insert(command.end(), arguments.begin(), arguments.end());
    return command;
}
