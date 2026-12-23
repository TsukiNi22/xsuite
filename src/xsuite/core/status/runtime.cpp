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
#include "xsuite/core/status/runtime.hpp"
#include <x/app/doctor/Doctor.hpp>
#include <system_error>
#include <filesystem>
#include <optional>
#include <cstdint>
#include <utility>
#include <string>
#include <vector>

// Of the service and of the process, nothing is run when the manifest gives neither
static void read_state(const xsuite::status::AppView& view, const xsuite::status::Probes& probes, xsuite::status::Runtime& runtime)
{
    const x::suite::Manifest& manifest = view.entry.manifest;

    if (!probes.state || (manifest.service.empty() && manifest.process.empty())) return;

    const x::suite::Status status = probes.state(manifest);

    runtime.running = status.running;
    runtime.service = status.service;
}

static void read_issues(const xsuite::status::AppView& view, const xsuite::status::Probes& probes, xsuite::status::Runtime& runtime)
{
    const x::suite::Manifest& manifest = view.entry.manifest;

    // A build from the sources isn't in the PATH: its program is not asked
    if (probes.version && !manifest.program.empty() && view.installed->origin == xsuite::status::Origin::Package
        && !probes.version(manifest))
        runtime.issues.push_back({xsuite::status::IssueKind::Silent, manifest.program});
    if (runtime.service == x::suite::ServiceState::None) return;
    if (probes.failed && probes.failed(manifest.service)) {
        runtime.failed = true;
        runtime.issues.push_back({xsuite::status::IssueKind::ServiceFailed, manifest.service});
    }
    if (!probes.errors) return;
    for (std::string& line: probes.errors(manifest.service))
        runtime.issues.push_back({xsuite::status::IssueKind::Journal, std::move(line)});
}

xsuite::status::Runtime xsuite::status::read_runtime(const xsuite::status::AppView& view, const xsuite::status::Probes& probes)
{
    xsuite::status::Runtime runtime;

    if (!view.installed) return runtime;
    read_state(view, probes, runtime);
    read_issues(view, probes, runtime);
    if (probes.size) runtime.size = probes.size(view);
    return runtime;
}

std::optional<std::uint64_t> xsuite::status::folder_size(const std::filesystem::path& folder)
{
    std::error_code error;
    std::uint64_t total = 0;

    if (!std::filesystem::is_directory(folder, error)) return std::nullopt;

    std::filesystem::recursive_directory_iterator it(folder, std::filesystem::directory_options::skip_permission_denied, error);

    for (; !error && it != std::filesystem::recursive_directory_iterator(); it.increment(error)) {
        std::error_code failed;
        if (it->is_symlink(failed) || !it->is_regular_file(failed)) continue;

        const std::uintmax_t size = it->file_size(failed);

        if (!failed) total += size;
    }
    return total;
}

std::optional<std::uint64_t> xsuite::status::installed_size(const xsuite::status::AppView& view,
    const xsuite::source::IPackageManager& packages, const std::filesystem::path& data)
{
    if (!view.installed) return std::nullopt;
    if (view.installed->origin == xsuite::status::Origin::Package) return packages.size(view.installed->package);
    if (view.installed->origin == xsuite::status::Origin::Source)
        return xsuite::status::folder_size(data / "apps" / view.entry.manifest.name / view.installed->version);

    const std::optional<std::filesystem::path> program = x::app::find_program(view.entry.manifest.program);

    if (!program) return std::nullopt;

    std::error_code error;
    const std::uintmax_t size = std::filesystem::file_size(*program, error);

    return error ? std::nullopt : std::optional<std::uint64_t>{size};
}

std::string xsuite::status::issue_name(const xsuite::status::IssueKind kind)
{
    switch (kind) {
        case xsuite::status::IssueKind::ServiceFailed: return "service-failed";
        case xsuite::status::IssueKind::Silent:        return "silent";
        default:                                       return "journal";
    }
}
