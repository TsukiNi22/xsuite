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
#include <system_error>
#include <filesystem>
#include <optional>
#include <utility>
#include <chrono>
#include <string>
#include <vector>

static std::string first_line(const std::string& output)
{
    return output.substr(0, output.find_first_of("\r\n"));
}

static xsuite::source::Action as_root(std::vector<std::string> command)
{
    return {std::move(command), true, false};
}

// First file of the folder named "<start>...<end>"
static std::optional<std::filesystem::path> find_file(const std::filesystem::path& folder, const std::string& start,
    const std::string& end)
{
    std::error_code error;

    for (std::filesystem::directory_iterator it(folder, error); !error && it != std::filesystem::directory_iterator(); it.increment(error)) {
        const std::string name = it->path().filename().string();
        if (name.starts_with(start) && name.ends_with(end)) return it->path();
    }
    return std::nullopt;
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

xsuite::platform::PackageManager::PackageManager(const xsuite::platform::PackageTool tool, xsuite::source::Runner runner,
    std::filesystem::path cache)
: _tool{tool}, _runner{std::move(runner)}, _cache{std::move(cache)}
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

xsuite::source::Actions xsuite::platform::PackageManager::install(const std::string& package) const
{
    switch (this->_tool) {
        case xsuite::platform::PackageTool::Dnf:    return {as_root({"dnf", "install", "-y", package})};
        case xsuite::platform::PackageTool::Apt:    return {as_root({"apt-get", "update"}), as_root({"apt-get", "install", "-y", package})};
        // Partial upgrades are not supported by Arch: the system is upgraded with the package
        case xsuite::platform::PackageTool::Pacman: return {as_root({"pacman", "-Syu", "--noconfirm", "--needed", package})};
        default:                                    return {};
    }
}

xsuite::source::Actions xsuite::platform::PackageManager::upgrade(const std::string& package) const
{
    switch (this->_tool) {
        case xsuite::platform::PackageTool::Dnf:    return {as_root({"dnf", "upgrade", "-y", "--refresh", package})};
        case xsuite::platform::PackageTool::Apt:
            return {as_root({"apt-get", "update"}), as_root({"apt-get", "install", "-y", "--only-upgrade", package})};
        case xsuite::platform::PackageTool::Pacman: return {as_root({"pacman", "-Syu", "--noconfirm", package})};
        default:                                    return {};
    }
}

xsuite::source::Actions xsuite::platform::PackageManager::remove(const std::string& package) const
{
    switch (this->_tool) {
        case xsuite::platform::PackageTool::Dnf:    return {as_root({"dnf", "remove", "-y", package})};
        case xsuite::platform::PackageTool::Apt:    return {as_root({"apt-get", "remove", "-y", package})};
        case xsuite::platform::PackageTool::Pacman: return {as_root({"pacman", "-R", "--noconfirm", package})};
        default:                                    return {};
    }
}

xsuite::source::Actions xsuite::platform::PackageManager::replace(const std::string& from, const std::string& to) const
{
    switch (this->_tool) {
        case xsuite::platform::PackageTool::Dnf:    return {as_root({"dnf", "swap", "-y", from, to})};
        // apt removes the conflicting package by itself
        case xsuite::platform::PackageTool::Apt:    return {as_root({"apt-get", "update"}), as_root({"apt-get", "install", "-y", to})};
        // 4: yes to the removal of the conflicting package
        case xsuite::platform::PackageTool::Pacman: return {as_root({"pacman", "-Syu", "--noconfirm", "--ask", "4", to})};
        default:                                    return {};
    }
}

xsuite::source::Actions xsuite::platform::PackageManager::keep(const std::string& package, const std::string& version,
    const std::filesystem::path& folder) const
{
    // apt can't check the signature of a local file, pacman keeps its files by itself
    if (this->_tool != xsuite::platform::PackageTool::Dnf) return {};
    return {{{"dnf", "download", "--destdir", folder.string(), package + "-" + version}, false, true}};
}

xsuite::source::Actions xsuite::platform::PackageManager::restore(const std::string& current, const std::string& package,
    const std::string& version, const std::filesystem::path& folder) const
{
    if (this->_tool == xsuite::platform::PackageTool::Apt)
        return {as_root({"apt-get", "install", "-y", "--allow-downgrades", package + "=" + version})};
    if (this->_tool == xsuite::platform::PackageTool::Pacman) {
        const std::optional<std::filesystem::path> file = find_file(this->_cache, package + "-" + version + "-", ".pkg.tar.zst");

        if (!file) return {};
        if (current == package) return {as_root({"pacman", "-U", "--noconfirm", file->string()})};
        return {as_root({"pacman", "-U", "--noconfirm", "--ask", "4", file->string()})};
    }
    if (this->_tool != xsuite::platform::PackageTool::Dnf) return {};

    // A kept file is writable by the user: its signature is checked before root installs it
    const std::optional<std::filesystem::path> file = find_file(folder, package + "-" + version + ".", ".rpm");
    const std::string wanted = file ? file->string() : package + "-" + version;
    const std::string verb = current == package ? "downgrade" : "swap";
    std::vector<std::string> command = {"dnf", verb, "-y", "--setopt=localpkg_gpgcheck=1"};

    if (current != package) command.push_back(current);
    command.push_back(wanted);
    return {as_root(std::move(command))};
}
