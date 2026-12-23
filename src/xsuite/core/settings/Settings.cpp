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
##  @file Settings.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsuite/core/settings/Settings.hpp"
#include "xsuite/core/policy/policy.hpp"
#include <x/app/settings/access.hpp>
#include <algorithm>
#include <optional>
#include <string>
#include <vector>

static constexpr std::size_t SOURCE_NAME_LIMIT = 32;

// Part of a dotted key, and of a folder name
static bool is_source_name(const std::string& name)
{
    return !name.empty() && name.size() <= SOURCE_NAME_LIMIT && std::ranges::all_of(name,
        [](const char c) {return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-';});
}

static bool is_source(const xsuite::catalog::Source& source)
{
    return is_source_name(source.name) && source.url.starts_with("https://") && source.key.find("PUBLIC KEY") != std::string::npos;
}

std::optional<std::string> xsuite::settings::Settings::load(void)
{
    try {
        (void)this->_document.load();
    } catch (const utils::exception::IException& e) {
        return this->_document.file().string() + ": " + std::string(e.info());
    }
    return std::nullopt;
}

std::optional<xsuite::catalog::Channel> xsuite::settings::Settings::channel(const std::string& app) const
{
    const std::string value = this->_document.get("apps." + app + ".channel", "");

    if (value == "pre") return xsuite::catalog::Channel::Pre;
    if (value == "stable") return xsuite::catalog::Channel::Stable;
    return std::nullopt;
}

xsuite::policy::Policy xsuite::settings::Settings::policy(const std::string& app) const
{
    xsuite::policy::Policy policy;
    const std::optional<xsuite::policy::Mode> mode = xsuite::policy::parse_mode(this->_document.get("apps." + app + ".policy", ""));
    const std::optional<xsuite::policy::Schedule> at = xsuite::policy::parse_schedule(this->_document.get("apps." + app + ".at", ""));

    if (mode) policy.mode = *mode;
    if (at) policy.at = *at;
    return policy;
}

void xsuite::settings::Settings::setPolicy(const std::string& app, const xsuite::policy::Policy& policy)
{
    this->_document.set("apps." + app + ".policy", xsuite::policy::mode_name(policy.mode));
    if (policy.mode == xsuite::policy::Mode::Scheduled)
        this->_document.set("apps." + app + ".at", xsuite::policy::schedule_text(policy.at));
}

std::vector<xsuite::catalog::Source> xsuite::settings::Settings::sources(void) const
{
    std::vector<xsuite::catalog::Source> sources;
    const x::app::Value* table = x::app::find_key(this->_document.values(), "sources");

    if (table == nullptr || !table->is_object()) return sources;
    for (const auto &[name, value]: table->items()) {
        const xsuite::catalog::Source source = {name, x::app::string_member(value, "url"), x::app::string_member(value, "key")};

        if (is_source(source)) sources.push_back(source);
    }
    return sources;
}

void xsuite::settings::Settings::addSource(const xsuite::catalog::Source& source)
{
    if (!is_source(source))
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument,
            "a source is a name (a-z 0-9 -), an https address and a PEM public key: " + source.name);
    this->_document.set("sources." + source.name + ".url", source.url);
    this->_document.set("sources." + source.name + ".key", source.key);
}

bool xsuite::settings::Settings::removeSource(const std::string& name)
{
    // A name with a dot would reach another key
    if (!is_source_name(name)) return false;
    return this->_document.erase("sources." + name);
}
