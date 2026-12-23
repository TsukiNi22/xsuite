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
#include <utils/utils.hpp>
#include "xsuite/core/catalog/CatalogStore.hpp"
#include "xsuite/ui/Context.hpp"
#include <x/suite/update/fetch.hpp>
#include <optional>
#include <memory>
#include <string>
#include <vector>

_cold xsuite::ui::Context::Context()
{
    if (const std::optional<std::string> problem = this->_settings.load()) this->_problems.push_back(*problem);

    std::vector<xsuite::catalog::Source> sources = {xsuite::catalog::builtin_source()};
    for (const xsuite::catalog::Source& source: this->_settings.sources())
        sources.push_back(source);

    this->_hub = std::make_unique<xsuite::Hub>(this->_settings,
        xsuite::catalog::CatalogStore(this->_paths.cache() / "catalog", std::move(sources), x::suite::curl_fetch()),
        this->_packages);
}
