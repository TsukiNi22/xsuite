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
##  @file create.hpp

File Description:
##  Making of an offline bundle from a fetched catalog
\**************************************************************/

#ifndef XSUITE_BUNDLE_CREATE_H
    #define XSUITE_BUNDLE_CREATE_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #include "../catalog/CatalogType.hpp"  // xsuite::catalog::Catalog
    #include "../catalog/signed.hpp"       // x::suite::SignedDocument, xsuite::catalog::read_signed
    #include "BundleType.hpp"              // xsuite::bundle::Request, Report
    #include <x/suite/update/fetch.hpp>    // x::suite::Download
    #include <filesystem>                  // std::filesystem::path

namespace xsuite::bundle { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

/*
 * The latest stable files of the applications, each checked against the catalog, then the catalog itself.
 * The libraries and xsuite are always put in. Files already there are kept, the ones this bundle does not
 * hold anymore are removed once it is written.
 * Throws InvalidArgument (folder holding something else, application without file for this target),
 * Read, Encryption and Write as x::suite::download_asset
*/
xsuite::bundle::Report create(const std::filesystem::path& folder, const x::suite::SignedDocument& document,
    const xsuite::catalog::Catalog& catalog, const xsuite::bundle::Request& request, const x::suite::Download& download);

} // namespace end

#endif /* XSUITE_BUNDLE_CREATE_H */
