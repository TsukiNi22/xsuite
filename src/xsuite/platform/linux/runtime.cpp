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
#include "xsuite/platform/linux/runtime.hpp"
#include <x/suite/status/Status.hpp>
#include <filesystem>
#include <optional>
#include <cstddef>
#include <utility>
#include <string>
#include <vector>

// The last error lines of a service shown, of the current boot
static const std::string ERROR_LINES = "5";

xsuite::status::Probes xsuite::platform::system_probes(const xsuite::source::IPackageManager& packages, std::filesystem::path data,
    xsuite::source::Runner runner)
{
    xsuite::status::Probes probes;

    probes.state = [](const x::suite::Manifest& manifest) {
        x::suite::Manifest asked = manifest;

        asked.program.clear(); // the version is already known, nothing to run
        return x::suite::read_status(asked);
    };
    // A manifest gives no unit starting with "-", kept here all the same: it would be read as an option
    probes.failed = [runner](const std::string& service) {
        return runner("systemctl", {"--user", "is-failed", service + ".service"}).output.starts_with("failed");
    };
    probes.errors = [runner](const std::string& service) {
        const x::app::CommandResult result = runner("journalctl", {"--user", "--unit=" + service + ".service",
            "--priority=err", "--boot", "--lines=" + ERROR_LINES, "--output=cat", "--quiet", "--no-pager"});
        std::vector<std::string> lines;

        if (result.code != 0) return lines;
        for (std::size_t start = 0; start < result.output.size();) {
            const std::size_t end = result.output.find('\n', start);
            std::string line = result.output.substr(start, end == std::string::npos ? std::string::npos : end - start);

            if (!line.empty()) lines.push_back(std::move(line));
            if (end == std::string::npos) break;
            start = end + 1;
        }
        return lines;
    };
    probes.size = [&packages, data = std::move(data)](const xsuite::status::AppView& view) {
        return xsuite::status::installed_size(view, packages, data);
    };
    probes.version = xsuite::status::program_version();
    return probes;
}
