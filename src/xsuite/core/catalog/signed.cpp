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
##  @file signed.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xsuite/core/catalog/signed.hpp"
#include <x/security/crypto/signature.hpp>
#include <x/app/paths/files.hpp>
#include <filesystem>
#include <algorithm>
#include <optional>
#include <string>

static constexpr std::size_t SIGNATURE_SIZE = 64; // Ed25519

static std::string obtain(const x::suite::Fetch& fetch, const std::string& url, const std::size_t limit)
{
    std::optional<std::string> content = fetch(url, limit);

    if (!content.has_value() || content->size() > limit)
        throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "cannot download " + url);
    return std::move(*content);
}

bool xsuite::catalog::signed_by(const xsuite::catalog::Signed& document, const std::vector<std::string>& keys)
{
    return std::ranges::any_of(keys, [&document](const std::string& key) {
        return !key.empty() && x::security::verify_signature(document.content, document.signature, key);
    });
}

std::optional<xsuite::catalog::Signed> xsuite::catalog::read_signed(const std::filesystem::path& folder, const std::size_t limit)
{
    std::optional<std::string> content = x::app::read_file(folder / xsuite::catalog::DOCUMENT_FILE, limit);
    std::optional<std::string> signature = x::app::read_file(folder / xsuite::catalog::SIGNATURE_FILE, SIGNATURE_SIZE);

    if (!content.has_value() || !signature.has_value()) return std::nullopt;
    return xsuite::catalog::Signed{std::move(*content), std::move(*signature)};
}

xsuite::catalog::Signed xsuite::catalog::fetch_signed(const std::string& url, const std::vector<std::string>& keys, const x::suite::Fetch& fetch, const std::size_t limit)
{
    const xsuite::catalog::Signed document{obtain(fetch, url, limit), obtain(fetch, url + ".sig", SIGNATURE_SIZE)};

    if (!xsuite::catalog::signed_by(document, keys))
        throw utils::exception::ErrorException(utils::exception::InternalCode::Encryption, "bad signature: " + url);
    return document;
}
