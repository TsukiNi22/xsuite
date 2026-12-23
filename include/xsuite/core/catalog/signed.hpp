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
##  @file signed.hpp

File Description:
##  Signed documents kept in a folder
\**************************************************************/

#ifndef XSUITE_SIGNED_H
    #define XSUITE_SIGNED_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>              // _nodiscard
    #include <x/suite/update/update.hpp>    // x::suite::SignedDocument
    #include <filesystem>                   // std::filesystem::path
    #include <optional>                     // std::optional
    #include <cstddef>                      // std::size_t
    #include <string>                       // std::string
    #include <vector>                       // std::vector

namespace xsuite::catalog { // namespace start
//----------------------------------------------------------------//
/* DEFINE */

// Files of a signed catalog in a folder: the cache and the offline bundle
inline constexpr const char* DOCUMENT_FILE = "catalog.json";
inline constexpr const char* SIGNATURE_FILE = "catalog.json.sig";

//----------------------------------------------------------------//
/* PROTOTYPE */

_nodiscard bool signed_by(const x::suite::SignedDocument& document, const std::vector<std::string>& keys); // one of the public keys (PEM)
// Document and signature kept in a folder, not checked: nullopt when one is missing
// Throws Read: unreadable, or larger than `limit` for the document
_nodiscard std::optional<x::suite::SignedDocument> read_signed(const std::filesystem::path& folder, const std::size_t limit);

} // namespace end

#endif /* XSUITE_SIGNED_H */
