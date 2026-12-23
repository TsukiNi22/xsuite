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
##  @file CatalogType.hpp

File Description:
##  Types of the signed catalog: the applications, their releases and the packages
\**************************************************************/

#ifndef CATALOGTYPE_H
    #define CATALOGTYPE_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #include <x/suite/manifest/Manifest.hpp>  // x::suite::Manifest
    #include <x/suite/update/feed.hpp>        // x::suite::Asset
    #include <optional>                       // std::optional
    #include <cstdint>                        // std::int64_t, std::uint64_t
    #include <string>                         // std::string
    #include <vector>                         // std::vector

namespace xsuite::catalog { // namespace start
//----------------------------------------------------------------//
/* ENUM */
enum class Kind {
    App,
    Library, // shown apart
};

enum class Channel {
    Stable,
    Pre,
};

//----------------------------------------------------------------//
/* STRUCT */
struct Commit {
    std::string sha;
    std::string date; // ISO 8601
    std::string title; // first line of the message
};

struct Release {
    std::string version; // tag without its "v"
    std::string tag;
    std::string date; // ISO 8601
    std::string notes;
    bool pre = false;
    bool signedSums = false; // the checksums come from a signed release feed
    std::vector<x::suite::Asset> assets;
};

struct Universe {
    std::string stable; // version of the package in my-universe, empty: none
    std::string pre; // same for the "-pre" package
};

struct Entry {
    x::suite::Manifest manifest;
    xsuite::catalog::Kind kind = xsuite::catalog::Kind::App;
    std::string source; // source which listed it, empty: the built-in one
    std::optional<xsuite::catalog::Commit> commit;
    std::vector<xsuite::catalog::Release> releases; // newest first
    xsuite::catalog::Universe universe;
};

struct Catalog {
    std::int64_t generated = 0; // unix time, seconds
    std::int64_t expires = 0; // unix time, seconds: nothing installed from it after
    std::uint64_t sequence = 0; // grows with each build: an older catalog is refused
    std::string nextKey; // public key announced to replace the signing one, empty: none
    std::vector<xsuite::catalog::Entry> entries;
};

} // namespace end

#endif /* CATALOGTYPE_H */
