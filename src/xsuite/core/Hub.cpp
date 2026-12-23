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
##  @file Hub.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/core/catalog/catalog.hpp"
#include "xsuite/core/bundle/files.hpp"
#include "xsuite/core/Hub.hpp"
#include <optional>
#include <string>
#include <vector>

xsuite::Hub::Hub(xsuite::settings::Settings& settings, xsuite::catalog::CatalogStore store,
    const xsuite::source::IPackageManager& packages, xsuite::status::ProgramVersion version, xsuite::catalog::Clock clock,
    xsuite::BuiltVersion built, std::optional<xsuite::bundle::Bundle> bundle)
: _settings{settings}, _store{std::move(store)}, _packages{packages}, _version{std::move(version)}, _clock{std::move(clock)},
    _built{std::move(built)}, _bundle{std::move(bundle)}
{
    this->_loaded = this->_store.load();
}

// The libraries of the bundle not on this computer, installed with an application from its files
static std::vector<x::suite::Asset> missing_libraries(const xsuite::catalog::Catalog& catalog, const xsuite::bundle::Bundle& bundle,
    const xsuite::source::IPackageManager& packages, const xsuite::bundle::Target target)
{
    std::vector<x::suite::Asset> files;

    for (const xsuite::catalog::Entry& entry: catalog.entries) {
        const xsuite::catalog::Release* release = xsuite::catalog::latest_release(entry, xsuite::catalog::Channel::Stable);
        const std::string& name = entry.manifest.universe;

        if (entry.kind != xsuite::catalog::Kind::Library || release == nullptr) continue;
        // A "-pre" package stands for the library too, and conflicts with the stable one
        if (!name.empty() && (packages.installed(name) || packages.installed(name + "-pre"))) continue;
        const std::vector<x::suite::Asset> held = bundle.held(entry, *release, target);
        files.insert(files.end(), held.begin(), held.end());
    }
    return files;
}

void xsuite::Hub::offline_(xsuite::status::AppView& view) const
{
    const std::optional<xsuite::bundle::Target> target = xsuite::bundle::parse_target(this->_packages.name());
    const bool assets = this->_packages.fromAssets();

    // With the network, packages come from the repositories: only archives are worth taking from here
    if (!target || (!assets && !this->_loaded.bundled)) return;
    if (view.state == xsuite::status::State::UpToDate && view.installed->channel == view.channel) return;
    if (view.installed && view.installed->origin != xsuite::status::Origin::Package && !assets) return;

    const xsuite::catalog::Release* release = xsuite::catalog::latest_release(view.entry, view.channel);

    if (this->_bundle && release != nullptr) view.offline = this->_bundle->held(view.entry, *release, *target);
    view.needsNetwork = this->_loaded.bundled && !view.installed && view.offline.empty();
    if (view.offline.empty() || assets || view.installed || view.entry.kind == xsuite::catalog::Kind::Library) return;

    const std::vector<x::suite::Asset> libraries = missing_libraries(this->_loaded.catalog, *this->_bundle, this->_packages, *target);

    view.offline.insert(view.offline.end(), libraries.begin(), libraries.end());
}

xsuite::status::AppView xsuite::Hub::view_(const xsuite::catalog::Entry& entry) const
{
    xsuite::status::AppView view = xsuite::status::make_view(entry, this->_settings.channel(entry.manifest.name),
        xsuite::status::read_installed(entry, this->_packages, this->_version,
            this->_built ? this->_built(entry.manifest.name) : std::nullopt));

    this->offline_(view);
    // The files of a bundle are a package which is out
    if (!view.installed && view.offline.empty()
        && !xsuite::catalog::is_published(entry, view.channel, this->_packages.fromAssets()))
        view.state = xsuite::status::State::NotReleased;
    return view;
}

std::vector<std::string> xsuite::Hub::refresh(void)
{
    const std::vector<std::string> problems = this->_store.refresh();

    this->_loaded = this->_store.load();
    return problems;
}

bool xsuite::Hub::stale(void) const
{
    const int hours = this->_settings.refreshHours();

    if (hours == 0) return false;
    return this->_loaded.empty || this->_clock() - this->_store.fetchedAt() >= hours * 3600;
}

std::vector<xsuite::status::AppView> xsuite::Hub::views(void) const
{
    std::vector<xsuite::status::AppView> views;

    views.reserve(this->_loaded.catalog.entries.size());
    for (const xsuite::catalog::Entry& entry: this->_loaded.catalog.entries)
        views.push_back(this->view_(entry));
    return views;
}

std::optional<xsuite::status::AppView> xsuite::Hub::view(const std::string_view name) const
{
    const xsuite::catalog::Entry* entry = xsuite::catalog::find_entry(this->_loaded.catalog, name);

    if (entry == nullptr) return std::nullopt;
    return this->view_(*entry);
}
