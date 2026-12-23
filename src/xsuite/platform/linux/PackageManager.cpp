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
#include "xsuite/platform/linux/PackageManager.hpp"
#include <x/app/process/Command.hpp>
#include <x/app/doctor/Doctor.hpp>
#include <optional>
#include <chrono>
#include <string>
#include <vector>

static std::string first_line(const std::string& output)
{
    return output.substr(0, output.find_first_of("\r\n"));
}

xsuite::platform::PackageTool xsuite::platform::detect_package_tool(void)
{
    if (x::app::find_program("dnf")) return xsuite::platform::PackageTool::Dnf;
    if (x::app::find_program("apt-get")) return xsuite::platform::PackageTool::Apt;
    if (x::app::find_program("pacman")) return xsuite::platform::PackageTool::Pacman;
    return xsuite::platform::PackageTool::None;
}

xsuite::source::Runner xsuite::platform::system_runner(void)
{
    return [](const std::string& program, const std::vector<std::string>& arguments) {
        x::app::CommandOptions options;

        options.timeout = std::chrono::seconds(30); // the database may be locked by an update
        options.errors = x::app::ErrorOutput::Dropped;
        return x::app::run_command(program, arguments, options);
    };
}

xsuite::platform::PackageManager::PackageManager(const xsuite::platform::PackageTool tool, xsuite::source::Runner runner)
: _tool{tool}, _runner{std::move(runner)}
{
    /* Nothing */
}

std::string xsuite::platform::PackageManager::name(void) const
{
    switch (this->_tool) {
        case xsuite::platform::PackageTool::Dnf:    return "dnf";
        case xsuite::platform::PackageTool::Apt:    return "apt";
        case xsuite::platform::PackageTool::Pacman: return "pacman";
        default:                                    return "";
    }
}

std::optional<std::string> xsuite::platform::PackageManager::installed(const std::string& package) const
{
    // A name starting with "-" would be read as an option
    if (package.empty() || package.front() == '-' || this->_tool == xsuite::platform::PackageTool::None) return std::nullopt;

    const x::app::CommandResult result = this->_tool == xsuite::platform::PackageTool::Dnf
        ? this->_runner("rpm", {"-q", "--qf", "%{VERSION}-%{RELEASE}\n", package})
        : this->_tool == xsuite::platform::PackageTool::Apt
            ? this->_runner("dpkg-query", {"-W", "-f", "${db:Status-Status} ${Version}\n", package})
            : this->_runner("pacman", {"-Q", package});

    if (result.code != 0) return std::nullopt;
    std::string line = first_line(result.output);
    // dpkg answers for removed packages too, pacman gives the name first
    if (this->_tool == xsuite::platform::PackageTool::Apt) {
        if (!line.starts_with("installed ")) return std::nullopt;
        line.erase(0, line.find(' ') + 1);
    } else if (this->_tool == xsuite::platform::PackageTool::Pacman)
        line.erase(0, line.find(' ') + 1);
    if (line.empty()) return std::nullopt;
    return line;
}
