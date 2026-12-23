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
##  Snapshot of the catalog, read from the repositories, and the catalog built from it, run by the CI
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

struct RefreshOptions {
    std::filesystem::path fallback; // manifests used for the repositories which have none yet
    std::filesystem::path work; // folder of the temporary files
    std::string key; // public key of the release feeds, PEM
    std::int64_t now = 0; // unix time, seconds
    std::int64_t lifetime = 30 * 24 * 3600; // seconds before the catalog expires
};

struct RefreshResult {
    xsuite::catalog::Catalog catalog; // the new snapshot
    std::vector<std::string> problems; // left out, kept as before or incomplete
    bool complete = true; // false: no repository could be read, the snapshot is not to be written
    bool changed = true; // false: same applications and versions as the previous snapshot
};

struct BuildOptions {
    std::string nextKey; // announced to replace the signing key, empty: none
    std::int64_t now = 0; // unix time, seconds
    std::int64_t lifetime = 30 * 24 * 3600; // seconds before the catalog expires
};

//----------------------------------------------------------------//
/* PROTOTYPE */

// {"universe": "https://...", "source": [{"repo": "https://github.com/<owner>/<name>", "kind": "app"|"library"}]}
// Throws Parser
_nodiscard xsuite::catalog::BuildSources read_sources(const x::app::Value& values);

// Reads the repositories. What cannot be read stays as `previous` had it, a repository without any
// release yet is listed with none
_nodiscard xsuite::catalog::RefreshResult refresh_catalog(const xsuite::catalog::BuildSources& sources,
    const xsuite::catalog::Catalog& previous, const x::suite::Fetch& fetch, const xsuite::catalog::RefreshOptions& options);

// The catalog to publish: the snapshot, dated and numbered now. No network
_nodiscard xsuite::catalog::Catalog build_catalog(xsuite::catalog::Catalog snapshot, const xsuite::catalog::BuildOptions& options);

} // namespace end

#endif /* XSUITE_BUILD_H */
