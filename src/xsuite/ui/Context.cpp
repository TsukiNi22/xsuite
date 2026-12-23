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
##  @file Context.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xsuite/core/catalog/CatalogStore.hpp"
#include "xsuite/ui/Context.hpp"
#include <x/suite/update/fetch.hpp>
#include <system_error>
#include <filesystem>
#include <optional>
#include <memory>
#include <string>
#include <vector>

// The build from the sources in use, while its folder is there
static xsuite::BuiltVersion built_versions(const xsuite::install::Records& records, const xsuite::install::Planner& planner)
{
    return [&records, &planner](const std::string& name) -> std::optional<std::string> {
        try {
            const std::optional<std::string> version = records.built(name);
            std::error_code error;

            if (version && std::filesystem::is_directory(planner.builtFolder(name, *version), error)) return version;
        } catch (const utils::exception::IException&) {
            // Said once at the start
        }
        return std::nullopt;
    };
}

_cold xsuite::ui::Context::Context()
{
    if (const std::optional<std::string> problem = this->_settings.load()) this->_problems.push_back(*problem);
    try {
        (void)this->_records.get("xsuite");
    } catch (const utils::exception::IException& e) {
        this->_problems.push_back(e.info());
    }

    std::vector<xsuite::catalog::Source> sources = {xsuite::catalog::builtin_source()};
    for (const xsuite::catalog::Source& source: this->_settings.sources())
        sources.push_back(source);

    this->_hub = std::make_unique<xsuite::Hub>(this->_settings,
        xsuite::catalog::CatalogStore(this->_paths.cache() / "catalog", std::move(sources), x::suite::curl_fetch()),
        this->_packages, xsuite::status::program_version(), xsuite::catalog::system_clock(),
        built_versions(this->_records, this->_planner));
}
