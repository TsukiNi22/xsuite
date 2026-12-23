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
##  @file catalog.hpp

File Description:
##  Reading, writing and querying the catalog document
\**************************************************************/

#ifndef XSUITE_CATALOG_H
    #define XSUITE_CATALOG_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>             // _nodiscard
    #include "CatalogType.hpp"             // xsuite::catalog::*
    #include <x/app/settings/access.hpp>   // x::app::Value
    #include <string_view>                 // std::string_view
    #include <cstddef>                     // std::size_t
    #include <string>                      // std::string

//----------------------------------------------------------------//
/* DEFINE */
    #define XSUITE_NOTES_LIMIT 4000 // bytes of release notes kept
    #define XSUITE_CATALOG_LIMIT (4 * 1024 * 1024) // bytes of a catalog document

namespace xsuite::catalog { // namespace start
//----------------------------------------------------------------//
/* PROTOTYPE */

/* document */
// Throws Parser. Does not check any signature (see signed.hpp)
_nodiscard xsuite::catalog::Catalog read_catalog(std::string_view text);
_nodiscard std::string write_catalog(const xsuite::catalog::Catalog& catalog);
_nodiscard x::app::Value manifest_json(const x::suite::Manifest& manifest); // shape of xsuite.toml
_nodiscard x::app::Value release_json(const xsuite::catalog::Release& release);

/* query */
_nodiscard const xsuite::catalog::Entry* find_entry(const xsuite::catalog::Catalog& catalog, std::string_view name); // nullptr: not listed
_nodiscard const xsuite::catalog::Release* latest_release(const xsuite::catalog::Entry& entry, const xsuite::catalog::Channel channel); // nullptr: none
_nodiscard std::string latest_version(const xsuite::catalog::Entry& entry, const xsuite::catalog::Channel channel); // package first, then release, empty: unknown
// What the manifest declares for this computer is out: its package, or with `assets` its Windows archive.
// Without any declared, a release is enough
_nodiscard bool is_published(const xsuite::catalog::Entry& entry, const xsuite::catalog::Channel channel, const bool assets);

/* text */
_nodiscard std::string clean_text(std::string_view text, const std::size_t limit); // no control character but '\n' and '\t'
_nodiscard inline std::string channel_name(const xsuite::catalog::Channel channel) {return channel == xsuite::catalog::Channel::Pre ? "pre" : "stable";};
_nodiscard inline std::string kind_name(const xsuite::catalog::Kind kind)          {return kind == xsuite::catalog::Kind::Library ? "library" : "app";};

} // namespace end

#endif /* XSUITE_CATALOG_H */
