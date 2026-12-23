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
##  @file samples.hpp

File Description:
##  Catalogs and documents made for the tests
\**************************************************************/

#ifndef SAMPLES_H
    #define SAMPLES_H

//----------------------------------------------------------------//
    /* INCLUDE */

    #include "xsuite/core/catalog/CatalogType.hpp"  // xsuite::catalog::Catalog, xsuite::catalog::Entry
    #include <x/testkit/suite/FakeFeed.hpp>         // x::testkit::FakeFeed
    #include <x/app/settings/access.hpp>            // x::app::Value
    #include <cstdint>                              // std::int64_t, std::uint64_t
    #include <string>                               // std::string

namespace tests::tools { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

inline xsuite::catalog::Entry make_entry(const std::string& name)
{
    xsuite::catalog::Entry entry;

    entry.manifest.name = name;
    entry.manifest.summary = "An application";
    entry.manifest.repo = "https://github.com/TsukiNi22/" + name;
    entry.manifest.universe = name;
    entry.releases.push_back({"1.2.0", "v1.2.0", "2026-01-02T00:00:00Z", "notes", false, true,
        {{name + ".rpm", "https://releases.test/" + name + ".rpm", std::string(64, 'a'), 10}}});
    return entry;
}

// Made at 1000, valid until 2000
inline xsuite::catalog::Catalog make_catalog(const std::uint64_t sequence, const std::string& name = "xnote")
{
    xsuite::catalog::Catalog catalog;

    catalog.generated = 1000;
    catalog.expires = 2000;
    catalog.sequence = sequence;
    catalog.entries.push_back(tests::tools::make_entry(name));
    return catalog;
}

// A file served by the feed, as a release lists it
inline x::suite::Asset publish_asset(x::testkit::FakeFeed& server, const std::string& name, const std::string& content)
{
    const x::app::Value value = server.publishAsset(name, content);

    return {name, value.at("url").get<std::string>(), value.at("sha256").get<std::string>(),
        value.at("size").get<std::uint64_t>()};
}

inline void serve_signed(x::testkit::FakeFeed& server, const std::string& url, const std::string& content)
{
    server.serve(url, content);
    server.serve(url + ".sig", server.sign(content));
}

} // namespace end

#endif /* SAMPLES_H */
