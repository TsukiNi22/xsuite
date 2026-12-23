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
##  @file catalog.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xsuite/core/catalog/catalog.hpp"
#include <x/suite/manifest/Manifest.hpp>
#include <x/suite/update/feed.hpp>
#include <x/app/text.hpp>
#include <string_view>
#include <algorithm>
#include <string>
#include <vector>

static constexpr int FORMAT = 1;

static void require(const bool condition, const std::string& what)
{
    if (!condition) _unlikely
        throw utils::exception::ErrorException(utils::exception::InternalCode::Parser, "catalog: " + what);
}

static std::string text_of(const x::app::Value& object, const char* key, const std::size_t limit)
{
    return xsuite::catalog::clean_text(x::app::string_member(object, key), limit);
}

static std::uint64_t number_of(const x::app::Value& object, const char* key)
{
    const x::app::Value::const_iterator it = object.find(key);

    require(it != object.end() && it->is_number_unsigned(), std::string("no number \"") + key + "\"");
    return it->get<std::uint64_t>();
}

static bool flag_of(const x::app::Value& object, const char* key)
{
    const x::app::Value::const_iterator it = object.find(key);

    return it != object.end() && it->is_boolean() && it->get<bool>();
}

// Names, links, digests and sizes of the releases follow the rules of the libx release feeds
static void check_releases(const x::app::Value& releases, const std::string& name)
{
    x::app::Value apps = x::app::Value::array();

    for (const x::app::Value& release: releases) {
        require(release.is_object(), name + ": a release is not an object");
        x::app::Value app = release;
        app["name"] = name;
        apps.push_back(std::move(app));
    }
    const x::app::Value feed = {{"format", 1}, {"generated", 1U}, {"expires", 2U}, {"sequence", 1U}, {"apps", apps}};
    (void)x::suite::read_feed(feed.dump());
}

static xsuite::catalog::Release release_of(const x::app::Value& value)
{
    xsuite::catalog::Release release;

    release.version = x::app::string_member(value, "version");
    release.tag = text_of(value, "tag", 100);
    release.date = text_of(value, "date", 40);
    release.notes = text_of(value, "notes", XSUITE_NOTES_LIMIT);
    release.pre = flag_of(value, "pre");
    release.signedSums = flag_of(value, "signed");

    const x::app::Value::const_iterator assets = value.find("assets");
    if (assets == value.end()) return release;
    for (const x::app::Value& asset: *assets) {
        release.assets.push_back({asset.at("name").get<std::string>(), asset.at("url").get<std::string>(),
            asset.at("sha256").get<std::string>(), asset.at("size").get<std::uint64_t>()});
    }
    return release;
}

static xsuite::catalog::Entry entry_of(const x::app::Value& value)
{
    require(value.is_object() && value.contains("manifest"), "an entry has no manifest");

    xsuite::catalog::Entry entry;

    entry.manifest = x::suite::read_manifest(value["manifest"]);
    entry.kind = x::app::string_member(value, "kind") == "library" ? xsuite::catalog::Kind::Library : xsuite::catalog::Kind::App;

    const x::app::Value::const_iterator commit = value.find("commit");
    if (commit != value.end() && commit->is_object())
        entry.commit = xsuite::catalog::Commit{text_of(*commit, "sha", 64), text_of(*commit, "date", 40), text_of(*commit, "title", 200)};

    const x::app::Value::const_iterator universe = value.find("universe");
    if (universe != value.end() && universe->is_object())
        entry.universe = {text_of(*universe, "stable", 64), text_of(*universe, "pre", 64)};

    const x::app::Value::const_iterator releases = value.find("releases");
    if (releases == value.end()) return entry;
    require(releases->is_array(), entry.manifest.name + ": the releases are not a list");
    check_releases(*releases, entry.manifest.name);
    for (const x::app::Value& release: *releases)
        entry.releases.push_back(release_of(release));
    return entry;
}

static x::app::Value entry_json(const xsuite::catalog::Entry& entry)
{
    x::app::Value value = {{"manifest", xsuite::catalog::manifest_json(entry.manifest)}, {"kind", xsuite::catalog::kind_name(entry.kind)}};
    x::app::Value releases = x::app::Value::array();

    if (entry.commit.has_value())
        value["commit"] = {{"sha", entry.commit->sha}, {"date", entry.commit->date}, {"title", entry.commit->title}};
    if (!entry.universe.stable.empty()) value["universe"]["stable"] = entry.universe.stable;
    if (!entry.universe.pre.empty()) value["universe"]["pre"] = entry.universe.pre;
    for (const xsuite::catalog::Release& release: entry.releases)
        releases.push_back(xsuite::catalog::release_json(release));
    value["releases"] = std::move(releases);
    return value;
}

xsuite::catalog::Catalog xsuite::catalog::read_catalog(std::string_view text)
{
    require(text.size() <= XSUITE_CATALOG_LIMIT, "too big");

    const x::app::Value root = x::app::Value::parse(text, nullptr, false);
    xsuite::catalog::Catalog catalog;

    require(root.is_object() && root.contains("format") && root["format"] == FORMAT, "unknown format");
    catalog.generated = static_cast<std::int64_t>(number_of(root, "generated"));
    catalog.expires = static_cast<std::int64_t>(number_of(root, "expires"));
    catalog.sequence = number_of(root, "sequence");
    catalog.nextKey = x::app::string_member(root, "next_key");
    require(catalog.expires > catalog.generated, "expired before being made");
    require(root.contains("apps") && root["apps"].is_array(), "no list of applications");

    try {
        for (const x::app::Value& value: root["apps"]) {
            xsuite::catalog::Entry entry = entry_of(value);
            require(xsuite::catalog::find_entry(catalog, entry.manifest.name) == nullptr, entry.manifest.name + ": listed twice");
            catalog.entries.push_back(std::move(entry));
        }
    } catch (const x::app::Value::exception& e) {
        throw utils::exception::ErrorException(utils::exception::InternalCode::Parser, std::string("catalog: ") + e.what());
    }
    return catalog;
}

std::string xsuite::catalog::write_catalog(const xsuite::catalog::Catalog& catalog)
{
    x::app::Value apps = x::app::Value::array();

    for (const xsuite::catalog::Entry& entry: catalog.entries)
        apps.push_back(entry_json(entry));

    x::app::Value root = {{"format", FORMAT}, {"generated", static_cast<std::uint64_t>(catalog.generated)},
        {"expires", static_cast<std::uint64_t>(catalog.expires)}, {"sequence", catalog.sequence}, {"apps", apps}};

    if (!catalog.nextKey.empty()) root["next_key"] = catalog.nextKey;
    return root.dump(1) + "\n";
}

x::app::Value xsuite::catalog::manifest_json(const x::suite::Manifest& manifest)
{
    x::app::Value value = {{"name", manifest.name}, {"summary", manifest.summary}, {"repo", manifest.repo}};

    if (!manifest.docs.empty()) value["docs"] = manifest.docs;
    if (!manifest.changelog.empty()) value["changelog"] = manifest.changelog;
    if (!manifest.universe.empty()) value["packages"]["linux"]["universe"] = manifest.universe;
    if (!manifest.windowsAsset.empty()) value["packages"]["windows"]["asset"] = manifest.windowsAsset;
    if (!manifest.androidAsset.empty()) value["packages"]["android"]["asset"] = manifest.androidAsset;
    if (!manifest.program.empty()) value["status"]["version"] = manifest.program + " --version";
    if (!manifest.service.empty()) value["status"]["service"] = manifest.service + ".service";
    if (!manifest.process.empty()) value["status"]["process"] = manifest.process;
    return value;
}

x::app::Value xsuite::catalog::release_json(const xsuite::catalog::Release& release)
{
    x::app::Value assets = x::app::Value::array();

    for (const x::suite::Asset& asset: release.assets)
        assets.push_back({{"name", asset.name}, {"url", asset.url}, {"sha256", asset.sha256}, {"size", asset.size}});
    return {{"version", release.version}, {"tag", release.tag}, {"date", release.date}, {"notes", release.notes},
        {"pre", release.pre}, {"signed", release.signedSums}, {"assets", assets}};
}

const xsuite::catalog::Entry* xsuite::catalog::find_entry(const xsuite::catalog::Catalog& catalog, std::string_view name)
{
    const std::vector<xsuite::catalog::Entry>::const_iterator it = std::ranges::find_if(catalog.entries,
        [name](const xsuite::catalog::Entry& entry) {return entry.manifest.name == name;});

    return it == catalog.entries.end() ? nullptr : &*it;
}

const xsuite::catalog::Release* xsuite::catalog::latest_release(const xsuite::catalog::Entry& entry, const xsuite::catalog::Channel channel)
{
    for (const xsuite::catalog::Release& release: entry.releases) {
        if (channel == xsuite::catalog::Channel::Pre || !release.pre) return &release;
    }
    return nullptr;
}

std::string xsuite::catalog::latest_version(const xsuite::catalog::Entry& entry, const xsuite::catalog::Channel channel)
{
    if (channel == xsuite::catalog::Channel::Pre && !entry.universe.pre.empty()) return entry.universe.pre;
    if (!entry.universe.stable.empty()) return entry.universe.stable;

    const xsuite::catalog::Release* release = xsuite::catalog::latest_release(entry, channel);

    return release == nullptr ? "" : release->version;
}

bool xsuite::catalog::is_published(const xsuite::catalog::Entry& entry, const xsuite::catalog::Channel channel, const bool assets)
{
    const xsuite::catalog::Release* release = xsuite::catalog::latest_release(entry, channel);
    const std::string& declared = assets ? entry.manifest.windowsAsset : entry.manifest.universe;

    if (declared.empty()) return release != nullptr;
    if (!assets) return !(channel == xsuite::catalog::Channel::Pre ? entry.universe.pre : entry.universe.stable).empty();
    return release != nullptr && std::ranges::find(release->assets, declared, &x::suite::Asset::name) != release->assets.end();
}

std::string xsuite::catalog::clean_text(std::string_view text, const std::size_t limit)
{
    std::string clean;

    clean.reserve(std::min(text.size(), limit));
    for (const char c: text) {
        const unsigned char byte = static_cast<unsigned char>(c);
        if (clean.size() >= limit) break;
        if ((byte >= ' ' && byte != 127) || c == '\n' || c == '\t') clean += c;
    }
    // Never a UTF-8 character cut in two
    std::size_t start = clean.size();
    while (start > 0 && (static_cast<unsigned char>(clean[start - 1]) & 0xC0) == 0x80) --start;
    if (start > 0 && start - 1 + x::app::utf8_length(clean[start - 1]) > clean.size()) clean.resize(start - 1);
    return clean;
}
