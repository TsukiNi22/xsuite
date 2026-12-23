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
##  @file build.hpp

File Description:
##  Building the catalog from the repositories, run by the CI
\**************************************************************/

#ifndef XSUITE_BUILD_H
    #define XSUITE_BUILD_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>              // _nodiscard
    #include "CatalogType.hpp"              // xsuite::catalog::Catalog, xsuite::catalog::Kind
    #include <x/app/settings/access.hpp>    // x::app::Value
    #include <x/suite/update/fetch.hpp>     // x::suite::Fetch
    #include <filesystem>                   // std::filesystem::path
    #include <cstdint>                      // std::int64_t, std::uint64_t
    #include <string>                       // std::string
    #include <vector>                       // std::vector

namespace xsuite::catalog { // namespace start
//----------------------------------------------------------------//
/* STRUCT */
struct Repository {
    std::string owner;
    std::string name; // of the repository, also of its application
    xsuite::catalog::Kind kind = xsuite::catalog::Kind::App;
};

struct BuildSources {
    std::string universe; // packages.json of my-universe
    std::vector<xsuite::catalog::Repository> repositories;
};

struct BuildOptions {
    std::filesystem::path fallback; // manifests used for the repositories which have none yet
    std::filesystem::path work; // folder of the temporary files
    std::string key; // public key of the release feeds, PEM
    std::string nextKey; // announced to replace the signing key, empty: none
    std::int64_t now = 0; // unix time, seconds
    std::int64_t lifetime = 30 * 24 * 3600; // seconds before the catalog expires
};

struct BuildResult {
    xsuite::catalog::Catalog catalog;
    std::vector<std::string> problems; // left out or incomplete
    bool complete = true; // false: an application or a source is missing, not to be published
};

//----------------------------------------------------------------//
/* PROTOTYPE */

// {"universe": "https://...", "source": [{"repo": "https://github.com/<owner>/<name>", "kind": "app"|"library"}]}
// Throws Parser
_nodiscard xsuite::catalog::BuildSources read_sources(const x::app::Value& values);

_nodiscard xsuite::catalog::BuildResult build_catalog(const xsuite::catalog::BuildSources& sources,
    const x::suite::Fetch& fetch, const xsuite::catalog::BuildOptions& options);

} // namespace end

#endif /* XSUITE_BUILD_H */
