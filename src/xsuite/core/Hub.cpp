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
#include "xsuite/core/Hub.hpp"
#include <optional>
#include <string>
#include <vector>

xsuite::Hub::Hub(xsuite::settings::Settings& settings, xsuite::catalog::CatalogStore store,
    const xsuite::source::IPackageManager& packages, xsuite::status::ProgramVersion version, xsuite::catalog::Clock clock,
    xsuite::BuiltVersion built)
: _settings{settings}, _store{std::move(store)}, _packages{packages}, _version{std::move(version)}, _clock{std::move(clock)},
    _built{std::move(built)}
{
    this->_loaded = this->_store.load();
}

xsuite::status::AppView xsuite::Hub::view_(const xsuite::catalog::Entry& entry) const
{
    return xsuite::status::make_view(entry, this->_settings.channel(entry.manifest.name),
        xsuite::status::read_installed(entry, this->_packages, this->_version,
            this->_built ? this->_built(entry.manifest.name) : std::nullopt));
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
