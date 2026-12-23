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
##  @file CatalogStore.hpp

File Description:
##  The signed catalogs of the sources, fetched, checked and kept on this computer
\**************************************************************/

#ifndef CATALOGSTORE_H
    #define CATALOGSTORE_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>              // _cold, _nodiscard
    #include "CatalogType.hpp"              // xsuite::catalog::Catalog
    #include "signed.hpp"                   // xsuite::catalog::Signed
    #include <x/suite/update/fetch.hpp>     // x::suite::Fetch
    #include <functional>                   // std::function
    #include <filesystem>                   // std::filesystem::path
    #include <cstdint>                      // std::int64_t
    #include <string>                       // std::string
    #include <vector>                       // std::vector

namespace xsuite::catalog { // namespace start
//----------------------------------------------------------------//
/* TYPEDEF */
using Clock = std::function<std::int64_t(void)>; // unix time, seconds

//----------------------------------------------------------------//
/* STRUCT */
struct Source {
    std::string name; // empty: the built-in one, else one added by the user
    std::string url; // of catalog.json, its signature at url + ".sig"
    std::string key; // Ed25519 public key, PEM
};

struct Loaded {
    xsuite::catalog::Catalog catalog; // entries of every source, the built-in one first
    std::vector<std::string> problems; // sources which could not be read
    bool expired = false; // a catalog is out of date: show it, install nothing
    bool empty = true; // no catalog was ever read
};

//----------------------------------------------------------------//
/* PROTOTYPE */

/* time */
_nodiscard xsuite::catalog::Clock system_clock(void);

/* built in */
_nodiscard xsuite::catalog::Source builtin_source(void);

//----------------------------------------------------------------//
/* CLASS */
class CatalogStore {
    private:
        std::filesystem::path _folder; // one sub folder per source
        std::vector<xsuite::catalog::Source> _sources;
        x::suite::Fetch _fetch;
        xsuite::catalog::Clock _clock;
        // ---------- Pre-Function -------- //
        _nodiscard std::vector<std::string> keys_(const xsuite::catalog::Source& source) const; // built in, then announced
        void refresh_(const xsuite::catalog::Source& source);
        _nodiscard xsuite::catalog::Catalog cached_(const xsuite::catalog::Source& source) const; // verified again
        // ------------ Function ---------- //
        _nodiscard inline std::filesystem::path folder_(const xsuite::catalog::Source& source) const {return this->_folder / (source.name.empty() ? "builtin" : "added-" + source.name);};

    public:
        // ---------- Pre-Function -------- //
        std::vector<std::string> refresh(void); // every source, returns the problems
        _nodiscard xsuite::catalog::Loaded load(void) const; // from the cache, no network
        _nodiscard std::int64_t fetchedAt(void) const; // last refresh of the built-in source, 0: never

        // ---------- Constructor --------- //
        CatalogStore(std::filesystem::path folder, std::vector<xsuite::catalog::Source> sources,
            x::suite::Fetch fetch, xsuite::catalog::Clock clock = xsuite::catalog::system_clock());
};

} // namespace end

#endif /* CATALOGSTORE_H */
