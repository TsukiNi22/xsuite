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
##  @file Bundle.hpp

File Description:
##  Folder of an offline bundle: a signed catalog and the files of some applications
\**************************************************************/

#ifndef XSUITE_BUNDLE_H
    #define XSUITE_BUNDLE_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>             // _nodiscard
    #include "../catalog/CatalogType.hpp"  // xsuite::catalog::Entry, Release
    #include "BundleType.hpp"              // xsuite::bundle::Target
    #include <x/suite/update/feed.hpp>     // x::suite::Asset
    #include <filesystem>                  // std::filesystem::path
    #include <utility>                     // std::move
    #include <vector>                      // std::vector

namespace xsuite::bundle { // namespace start

//----------------------------------------------------------------//
/* CLASS */

// Reads only. The catalog of the folder is read and checked by the CatalogStore
class Bundle {
    private:
        std::filesystem::path _folder;

    public:
        // ---------- Pre-Function -------- //
        _nodiscard bool holds(const x::suite::Asset& asset) const; // there, with its size; the digest is checked at use
        // The files of the release for this kind of computer, their url the file here. None: one is missing
        _nodiscard std::vector<x::suite::Asset> held(const xsuite::catalog::Entry& entry, const xsuite::catalog::Release& release,
            const xsuite::bundle::Target target) const;

        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline const std::filesystem::path& folder(void) const {return this->_folder;};

        // ---------- Constructor --------- //
        explicit Bundle(std::filesystem::path folder): _folder{std::move(folder)} { /* Nothing */ };
};

} // namespace end

#endif /* XSUITE_BUNDLE_H */
