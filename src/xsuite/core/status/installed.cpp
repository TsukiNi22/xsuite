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
##  @file installed.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/core/status/installed.hpp"
#include "xsuite/core/catalog/catalog.hpp"
#include <x/suite/status/version.hpp>
#include <x/suite/status/Status.hpp>
#include <algorithm>
#include <charconv>
#include <optional>
#include <compare>
#include <cstdint>
#include <cctype>
#include <string>

struct Version {
    std::string base;
    std::optional<std::uint64_t> build;
};

// "1.2.0-3.fc44" -> "1.2.0" and 3, "1.3.0-pre" is kept whole
static Version split(const std::string_view text)
{
    const std::size_t dash = text.rfind('-');

    if (dash == std::string_view::npos || dash + 1 >= text.size() || std::isdigit(static_cast<unsigned char>(text[dash + 1])) == 0)
        return {std::string(text), std::nullopt};
    std::uint64_t build = 0;
    (void)std::from_chars(text.data() + dash + 1, text.data() + text.size(), build); // stops at the first letter
    return {std::string(text.substr(0, dash)), build};
}

xsuite::status::ProgramVersion xsuite::status::program_version(void)
{
    return [](const x::suite::Manifest& manifest) {return x::suite::read_status(manifest).version;};
}

bool xsuite::status::is_newer(const std::string_view latest, const std::string_view installed)
{
    const Version a = split(latest);
    const Version b = split(installed);
    const std::strong_ordering order = x::suite::compare_versions(a.base, b.base);

    if (order != std::strong_ordering::equal) return order == std::strong_ordering::greater;
    return a.build.has_value() && b.build.has_value() && *a.build > *b.build;
}

std::optional<xsuite::status::Installed> xsuite::status::read_installed(const xsuite::catalog::Entry& entry,
    const xsuite::source::IPackageManager& packages, const xsuite::status::ProgramVersion& version,
    const std::optional<std::string>& built)
{
    const std::string& name = entry.manifest.universe;

    if (!name.empty()) {
        const std::string pre = name + "-pre";

        if (const std::optional<std::string> found = packages.installed(pre))
            return xsuite::status::Installed{*found, pre, xsuite::catalog::Channel::Pre, xsuite::status::Origin::Package};
        if (const std::optional<std::string> found = packages.installed(name))
            return xsuite::status::Installed{*found, name, xsuite::catalog::Channel::Stable, xsuite::status::Origin::Package};
    }
    if (built) {
        // A version which isn't listed any more counts as stable
        const bool pre = std::any_of(entry.releases.begin(), entry.releases.end(),
            [&built](const xsuite::catalog::Release& release) {return release.pre && release.version == *built;});
        const xsuite::catalog::Channel channel = pre ? xsuite::catalog::Channel::Pre : xsuite::catalog::Channel::Stable;

        return xsuite::status::Installed{*built, "", channel, xsuite::status::Origin::Source};
    }
    if (entry.manifest.program.empty()) return std::nullopt;
    if (const std::optional<std::string> found = version(entry.manifest))
        return xsuite::status::Installed{*found, "", xsuite::catalog::Channel::Stable, xsuite::status::Origin::Program};
    return std::nullopt;
}

xsuite::status::AppView xsuite::status::make_view(const xsuite::catalog::Entry& entry,
    const std::optional<xsuite::catalog::Channel> chosen, std::optional<xsuite::status::Installed> installed)
{
    xsuite::status::AppView view;

    view.entry = entry;
    view.channel = chosen.value_or(installed ? installed->channel : xsuite::catalog::Channel::Stable);
    view.installed = std::move(installed);
    view.latest = xsuite::catalog::latest_version(entry, view.channel);
    if (!view.installed) view.state = xsuite::status::State::NotInstalled;
    else if (view.latest.empty()) view.state = xsuite::status::State::Unknown;
    else if (xsuite::status::is_newer(view.latest, view.installed->version)) view.state = xsuite::status::State::Outdated;
    else view.state = xsuite::status::State::UpToDate;
    return view;
}

std::string xsuite::status::state_name(const xsuite::status::State state)
{
    switch (state) {
        case xsuite::status::State::NotInstalled: return "not-installed";
        case xsuite::status::State::NotReleased:  return "not-released";
        case xsuite::status::State::UpToDate:     return "up-to-date";
        case xsuite::status::State::Outdated:     return "outdated";
        default:                                  return "unknown";
    }
}
