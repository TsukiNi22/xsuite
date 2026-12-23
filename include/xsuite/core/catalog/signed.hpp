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
##  Signature of the documents read from the network
\**************************************************************/

#ifndef XSUITE_SIGNED_H
    #define XSUITE_SIGNED_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>              // _nodiscard
    #include <x/suite/update/fetch.hpp>     // x::suite::Fetch
    #include <string_view>                  // std::string_view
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
/* STRUCT */
struct Signed {
    std::string content;
    std::string signature; // Ed25519, 64 bytes
};

//----------------------------------------------------------------//
/* PROTOTYPE */

_nodiscard bool signed_by(const xsuite::catalog::Signed& document, const std::vector<std::string>& keys); // one of the public keys (PEM)
// Document and signature kept in a folder, not checked: nullopt when one is missing or too large
_nodiscard std::optional<xsuite::catalog::Signed> read_signed(const std::filesystem::path& folder, const std::size_t limit);

// The document at url and its signature at url + ".sig", checked before anything reads it
// Throws Read (cannot download), Encryption (bad signature)
_nodiscard xsuite::catalog::Signed fetch_signed(const std::string& url, const std::vector<std::string>& keys, const x::suite::Fetch& fetch, const std::size_t limit);

} // namespace end

#endif /* XSUITE_SIGNED_H */
