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
##  @file present.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/core/catalog/catalog.hpp"
#include "xsuite/core/catalog/links.hpp"
#include "xsuite/ui/present.hpp"
#include <x/app/settings/access.hpp>
#include <string>
#include <vector>

// Dates of the catalog are ISO 8601, the day is enough on screen
static std::string day(const std::string& date)
{
    return date.substr(0, 10);
}

static void add_lines(std::vector<std::string>& lines, const std::string& text)
{
    std::size_t start = 0;

    while (start < text.size()) {
        const std::size_t end = text.find('\n', start);
        lines.push_back(text.substr(start, end == std::string::npos ? std::string::npos : end - start));
        if (end == std::string::npos) break;
        start = end + 1;
    }
}

static std::string changelog_address(const xsuite::catalog::Entry& entry)
{
    for (const xsuite::catalog::Link& link: xsuite::catalog::links(entry)) {
        if (link.name == "changelog") return link.url;
    }
    return "";
}

// "Label: value", nothing without a value
static void field(std::vector<std::string>& lines, const x::design::Texts& texts, const std::string& key, const std::string& value)
{
    if (!value.empty()) lines.push_back(texts.get(key) + ": " + value);
}

_cold void xsuite::ui::add_texts(x::design::Texts& texts)
{
    texts.add("state.not-installed", "not installed", "non installé");
    texts.add("state.not-released", "not released yet", "pas encore publié");
    texts.add("state.needs-network", "needs the network", "réseau requis");
    texts.add("state.up-to-date", "up to date", "à jour");
    texts.add("state.outdated", "update available", "mise à jour disponible");
    texts.add("state.unknown", "installed", "installé");
    texts.add("field.installed", "Installed", "Installé");
    texts.add("field.stable", "Latest stable", "Dernière stable");
    texts.add("field.pre", "Latest pre-release", "Dernière pré-version");
    texts.add("field.channel", "Channel", "Canal");
    texts.add("field.commit", "Last commit", "Dernier commit");
    texts.add("field.kind.library", "Library", "Bibliothèque");
    texts.add("field.source", "Source", "Source");
    texts.add("changelog.none", "No release notes in the catalog.", "Aucune note de version dans le catalogue.");
    texts.add("changelog.full", "Full changelog: {url}", "Changelog complet : {url}");
}

x::design::Tone xsuite::ui::state_tone(const xsuite::status::State state)
{
    switch (state) {
        case xsuite::status::State::Outdated: return x::design::Tone::Warn;
        case xsuite::status::State::UpToDate: return x::design::Tone::Ok;
        case xsuite::status::State::Unknown:  return x::design::Tone::Normal;
        default:                              return x::design::Tone::Muted;
    }
}

std::string xsuite::ui::version_text(const xsuite::status::AppView& view)
{
    if (!view.installed) return view.latest.empty() ? "-" : view.latest;
    if (view.state == xsuite::status::State::Outdated) return view.installed->version + " -> " + view.latest;
    return view.installed->version;
}

std::vector<std::string> xsuite::ui::changelog_lines(const xsuite::status::AppView& view, const x::design::Texts& texts)
{
    std::vector<const xsuite::catalog::Release*> shown;

    for (const xsuite::catalog::Release& release: view.entry.releases) {
        if (release.pre && view.channel == xsuite::catalog::Channel::Stable) continue;
        if (!view.installed || !xsuite::status::is_newer(release.version, view.installed->version)) break;
        shown.push_back(&release);
    }
    if (shown.empty()) {
        if (const xsuite::catalog::Release* latest = xsuite::catalog::latest_release(view.entry, view.channel)) shown.push_back(latest);
    }

    std::vector<std::string> lines;
    for (const xsuite::catalog::Release* release: shown) {
        lines.push_back(release->version + (release->date.empty() ? "" : " (" + day(release->date) + ")"));
        add_lines(lines, release->notes);
        lines.emplace_back();
    }
    if (shown.empty()) lines.push_back(texts.get("changelog.none"));
    if (const std::string url = changelog_address(view.entry); !url.empty())
        lines.push_back(texts.get("changelog.full", {{"url", url}}));
    return lines;
}

std::vector<std::string> xsuite::ui::detail_lines(const xsuite::status::AppView& view, const x::design::Texts& texts)
{
    const xsuite::catalog::Entry& entry = view.entry;
    std::vector<std::string> lines = {entry.manifest.summary, ""};

    if (entry.kind == xsuite::catalog::Kind::Library) lines.push_back(texts.get("field.kind.library"));
    field(lines, texts, "field.installed", view.installed
        ? view.installed->version + (view.installed->package.empty() ? "" : " (" + view.installed->package + ")")
        : xsuite::ui::state_text(view, texts));
    if (const xsuite::catalog::Release* release = xsuite::catalog::latest_release(entry, xsuite::catalog::Channel::Stable))
        field(lines, texts, "field.stable", release->version + "  " + day(release->date));
    else field(lines, texts, "field.stable", entry.universe.stable);
    field(lines, texts, "field.pre", entry.universe.pre);
    field(lines, texts, "field.channel", xsuite::catalog::channel_name(view.channel));
    if (entry.commit)
        field(lines, texts, "field.commit", day(entry.commit->date) + "  " + entry.commit->sha.substr(0, 7) + "  " + entry.commit->title);
    field(lines, texts, "field.source", entry.source);
    lines.emplace_back();
    for (const xsuite::catalog::Link& link: xsuite::catalog::links(entry))
        lines.push_back(link.name + ": " + link.url);
    return lines;
}

x::app::Value xsuite::ui::view_json(const xsuite::status::AppView& view)
{
    x::app::Value links = x::app::Value::object();

    for (const xsuite::catalog::Link& link: xsuite::catalog::links(view.entry))
        links[link.name] = link.url;

    x::app::Value value = {
        {"name", view.entry.manifest.name},
        {"summary", view.entry.manifest.summary},
        {"kind", xsuite::catalog::kind_name(view.entry.kind)},
        {"state", xsuite::status::state_name(view.state)},
        {"channel", xsuite::catalog::channel_name(view.channel)},
        {"latest", view.latest},
        {"links", links},
        {"buildable", xsuite::catalog::latest_release(view.entry, view.channel) != nullptr},
        {"offline", !view.offline.empty()},
        {"needsNetwork", view.needsNetwork},
    };

    if (view.installed) value["installed"] = {{"version", view.installed->version}, {"package", view.installed->package}};
    if (view.entry.commit) value["commit"] = {{"sha", view.entry.commit->sha}, {"date", view.entry.commit->date}, {"title", view.entry.commit->title}};
    return value;
}
