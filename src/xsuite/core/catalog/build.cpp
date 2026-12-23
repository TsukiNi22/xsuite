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
##  @file build.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xsuite/core/catalog/catalog.hpp"
#include "xsuite/core/catalog/github.hpp"
#include "xsuite/core/catalog/build.hpp"
#include <x/suite/manifest/Manifest.hpp>
#include <x/app/settings/Document.hpp>
#include <x/suite/status/version.hpp>
#include <x/suite/update/update.hpp>
#include <x/suite/update/feed.hpp>
#include <string_view>
#include <filesystem>
#include <algorithm>
#include <optional>
#include <string>
#include <vector>

static constexpr std::size_t MANIFEST_LIMIT = 64 * 1024;
static constexpr std::size_t ANSWER_LIMIT = 4 * 1024 * 1024;
static constexpr std::size_t FEED_LIMIT = 1024 * 1024;
static constexpr std::uint64_t ASSET_LIMIT = 1024 * 1024 * 1024; // bytes of a release file, as libx reads it

static std::string repository_url(const xsuite::catalog::Repository& repository)
{
    return "https://github.com/" + repository.owner + "/" + repository.name;
}

// The manifest of the repository, else the one of the fallback folder
static std::optional<x::suite::Manifest> manifest_of(const xsuite::catalog::Repository& repository,
    const x::suite::Fetch& fetch, const xsuite::catalog::RefreshOptions& options, std::vector<std::string>& problems)
{
    const std::string url = "https://raw.githubusercontent.com/" + repository.owner + "/" + repository.name + "/HEAD/xsuite.toml";
    const std::optional<std::string> content = fetch(url, MANIFEST_LIMIT);
    const std::filesystem::path file = options.fallback / (repository.name + ".toml");

    if (!content.has_value()) {
        if (options.fallback.empty() || !std::filesystem::exists(file)) {
            problems.push_back(repository.name + ": no xsuite.toml");
            return std::nullopt;
        }
        problems.push_back(repository.name + ": no xsuite.toml in the repository, the proposed one is used");
    }

    try {
        x::suite::Manifest manifest = content.has_value()
            ? x::suite::read_manifest(x::app::parse_toml(*content, repository.name + "/xsuite.toml"))
            : x::suite::load_manifest(file);
        // A repository speaks for itself only
        if (manifest.repo == repository_url(repository)) return manifest;
        problems.push_back(repository.name + ": the manifest names another repository");
    } catch (const utils::exception::IException& e) {
        problems.push_back(repository.name + ": " + std::string(e.info()));
    }
    return std::nullopt;
}

static bool is_wanted(const std::string& asset, const x::suite::Manifest& manifest)
{
    if (asset == manifest.windowsAsset || asset == manifest.androidAsset) return true;
    return asset.ends_with(".rpm") || asset.ends_with(".deb") || asset.ends_with(".pkg.tar.zst");
}

static std::string asset_url(const x::app::Value& release, const std::string& name)
{
    for (const x::app::Value& asset: release.value("assets", x::app::Value::array())) {
        if (x::app::string_member(asset, "name") == name) return x::app::string_member(asset, "browser_download_url");
    }
    return "";
}

// The signed feed of the release, nullopt: it publishes none. Throws when its signature is wrong
static std::optional<x::suite::Feed> feed_of(const x::app::Value& release, const x::suite::Fetch& fetch, const std::string& key)
{
    const std::string url = asset_url(release, "updates.json");

    if (url.empty()) return std::nullopt;
    return x::suite::read_feed(x::suite::fetch_signed(url, {key}, fetch, FEED_LIMIT).content);
}

static void add_assets(xsuite::catalog::Release& release, const x::app::Value& values, const x::suite::Manifest& manifest)
{
    for (const x::app::Value& value: values.value("assets", x::app::Value::array())) {
        const std::string name = x::app::string_member(value, "name");
        const std::string digest = x::app::string_member(value, "digest");
        const x::app::Value::const_iterator size = value.find("size");

        if (!is_wanted(name, manifest) || !digest.starts_with("sha256:")) continue;
        if (size == value.end() || !size->is_number_unsigned()) continue;
        if (size->get<std::uint64_t>() == 0 || size->get<std::uint64_t>() > ASSET_LIMIT) continue;
        release.assets.push_back({name, x::app::string_member(value, "browser_download_url"), digest.substr(7), size->get<std::uint64_t>()});
    }
}

static void add_signed_assets(xsuite::catalog::Release& release, const x::suite::Feed& feed, const x::suite::Manifest& manifest)
{
    for (const x::suite::Release& app: feed.apps) {
        if (app.name != manifest.name) continue;
        for (const x::suite::Asset& asset: app.assets) {
            if (is_wanted(asset.name, manifest)) release.assets.push_back(asset);
        }
        release.signedSums = true;
    }
}

static std::optional<xsuite::catalog::Release> release_of(const x::app::Value& value, const x::suite::Manifest& manifest,
    const x::suite::Fetch& fetch, const std::string& key, std::vector<std::string>& problems)
{
    if (!value.is_object() || value.value("draft", false)) return std::nullopt;

    xsuite::catalog::Release release;
    const std::string tag = x::app::string_member(value, "tag_name");
    const std::optional<std::string> version = x::suite::find_version(tag);

    if (!version.has_value() || (tag != *version && tag != "v" + *version)) return std::nullopt;
    release.version = *version;
    release.tag = tag;
    release.date = x::app::string_member(value, "published_at");
    release.notes = xsuite::catalog::clean_text(x::app::string_member(value, "body"), XSUITE_NOTES_LIMIT);
    release.pre = value.value("prerelease", false);

    try {
        const std::optional<x::suite::Feed> feed = feed_of(value, fetch, key);
        if (feed.has_value()) add_signed_assets(release, *feed, manifest);
        if (!release.signedSums) add_assets(release, value, manifest);
    } catch (const utils::exception::IException& e) {
        // A bad signature is final: the release is listed, nothing of it can be installed
        problems.push_back(manifest.name + " " + tag + ": " + std::string(e.info()) + ", assets left out");
    }
    return release;
}

// false: not read
static bool add_releases(xsuite::catalog::Entry& entry, const xsuite::catalog::Repository& repository,
    const x::suite::Fetch& fetch, const xsuite::catalog::RefreshOptions& options, std::vector<std::string>& problems)
{
    const std::string url = "https://api.github.com/repos/" + repository.owner + "/" + repository.name + "/releases?per_page=10";
    const x::app::Value releases = xsuite::catalog::fetch_json(fetch, url, ANSWER_LIMIT);
    bool stable = false;

    if (!releases.is_array()) {
        problems.push_back(repository.name + ": releases not read");
        return false;
    }
    for (const x::app::Value& value: releases) {
        std::optional<xsuite::catalog::Release> release = release_of(value, entry.manifest, fetch, options.key, problems);
        if (!release.has_value()) continue;
        // The five last ones, and the last stable one however old
        if (entry.releases.size() >= 5 && (stable || release->pre)) continue;
        stable = stable || !release->pre;
        entry.releases.push_back(std::move(*release));
    }
    return true;
}

static void add_commit(xsuite::catalog::Entry& entry, const xsuite::catalog::Repository& repository,
    const x::suite::Fetch& fetch, std::vector<std::string>& problems)
{
    const std::string url = "https://api.github.com/repos/" + repository.owner + "/" + repository.name + "/commits?per_page=1";
    const x::app::Value commits = xsuite::catalog::fetch_json(fetch, url, ANSWER_LIMIT);

    if (!commits.is_array() || commits.empty() || !commits[0].is_object()) {
        problems.push_back(repository.name + ": last commit not read");
        return;
    }
    const x::app::Value commit = commits[0].value("commit", x::app::Value::object());
    const x::app::Value committer = commit.value("committer", x::app::Value::object());
    const std::string message = x::app::string_member(commit, "message");

    entry.commit = xsuite::catalog::Commit{x::app::string_member(commits[0], "sha"), x::app::string_member(committer, "date"),
        xsuite::catalog::clean_text(message.substr(0, message.find('\n')), 200)};
}

static void add_universe(xsuite::catalog::Entry& entry, const x::app::Value& universe)
{
    if (entry.manifest.universe.empty() || !universe.is_object()) return;
    for (const x::app::Value& source: universe.value("sources", x::app::Value::array())) {
        if (x::app::string_member(source, "main") != entry.manifest.universe) continue;
        entry.universe = {x::app::string_member(source, "version"), x::app::string_member(source, "pre")};
    }
}

// The entry of the repository in the snapshot, nullptr: none
static const xsuite::catalog::Entry* known_entry(const xsuite::catalog::Catalog& catalog, const xsuite::catalog::Repository& repository)
{
    const std::string url = repository_url(repository);
    const std::vector<xsuite::catalog::Entry>::const_iterator it = std::ranges::find_if(catalog.entries,
        [&url](const xsuite::catalog::Entry& entry) {return entry.manifest.repo == url;});

    return it == catalog.entries.end() ? nullptr : &*it;
}

static void stamp(xsuite::catalog::Catalog& catalog, const std::int64_t now, const std::int64_t lifetime)
{
    catalog.generated = now;
    catalog.expires = now + lifetime;
    catalog.sequence = static_cast<std::uint64_t>(now);
}

// Whatever their dates and numbers
static bool same_entries(xsuite::catalog::Catalog first, const xsuite::catalog::Catalog& second)
{
    first.generated = second.generated;
    first.expires = second.expires;
    first.sequence = second.sequence;
    first.nextKey = second.nextKey;
    return xsuite::catalog::write_catalog(first) == xsuite::catalog::write_catalog(second);
}

xsuite::catalog::BuildSources xsuite::catalog::read_sources(const x::app::Value& values)
{
    static constexpr std::string_view prefix = "https://github.com/";
    xsuite::catalog::BuildSources sources;

    sources.universe = x::app::string_member(values, "universe");
    for (const x::app::Value& value: values.value("source", x::app::Value::array())) {
        const std::string repo = x::app::string_member(value, "repo");
        const std::size_t slash = repo.find('/', prefix.size());

        if (!repo.starts_with(prefix) || slash == std::string::npos || slash + 1 >= repo.size() || repo.find('/', slash + 1) != std::string::npos)
            throw utils::exception::ErrorException(utils::exception::InternalCode::Parser, "sources: not a repository: " + repo);
        sources.repositories.push_back({repo.substr(prefix.size(), slash - prefix.size()), repo.substr(slash + 1),
            x::app::string_member(value, "kind") == "library" ? xsuite::catalog::Kind::Library : xsuite::catalog::Kind::App});
    }
    if (sources.repositories.empty())
        throw utils::exception::ErrorException(utils::exception::InternalCode::Parser, "sources: no repository");
    return sources;
}

xsuite::catalog::RefreshResult xsuite::catalog::refresh_catalog(const xsuite::catalog::BuildSources& sources,
    const xsuite::catalog::Catalog& previous, const x::suite::Fetch& fetch, const xsuite::catalog::RefreshOptions& options)
{
    xsuite::catalog::RefreshResult result;
    const x::app::Value universe = sources.universe.empty() ? x::app::Value() : xsuite::catalog::fetch_json(fetch, sources.universe, ANSWER_LIMIT);
    const bool indexRead = sources.universe.empty() || universe.is_object();
    bool read = false; // the releases of one repository at least

    if (!indexRead) result.problems.push_back("my-universe index not read, the previous versions are kept");
    stamp(result.catalog, options.now, options.lifetime);

    for (const xsuite::catalog::Repository& repository: sources.repositories) {
        const xsuite::catalog::Entry* known = known_entry(previous, repository);
        std::optional<x::suite::Manifest> manifest = manifest_of(repository, fetch, options, result.problems);
        const bool listed = manifest.has_value();
        xsuite::catalog::Entry entry;

        if (listed) entry.manifest = std::move(*manifest);
        const bool released = listed && add_releases(entry, repository, fetch, options, result.problems);
        read = read || released;

        if (!released && known != nullptr) {
            result.problems.push_back(repository.name + ": kept as the snapshot had it");
            entry = *known;
        } else if (!listed) {
            result.problems.push_back(repository.name + ": left out");
            continue;
        }
        entry.kind = repository.kind;
        if (released) add_commit(entry, repository, fetch, result.problems);
        if (!entry.commit.has_value() && known != nullptr) entry.commit = known->commit;
        if (indexRead) {
            entry.universe = {};
            add_universe(entry, universe);
        } else if (known != nullptr) entry.universe = known->universe;
        result.catalog.entries.push_back(std::move(entry));
    }
    result.complete = read;
    if (!read) result.problems.push_back("no repository could be read: is the network up?");
    result.changed = !same_entries(result.catalog, previous);
    return result;
}

xsuite::catalog::Catalog xsuite::catalog::build_catalog(xsuite::catalog::Catalog snapshot, const xsuite::catalog::BuildOptions& options)
{
    stamp(snapshot, options.now, options.lifetime);
    snapshot.nextKey = options.nextKey;
    return snapshot;
}
