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
#include <utils/utils.hpp>
#include "xsuite/core/catalog/signed.hpp"
#include <x/security/crypto/signature.hpp>
#include <x/app/paths/files.hpp>
#include <filesystem>
#include <algorithm>
#include <optional>
#include <string>

static constexpr std::size_t SIGNATURE_SIZE = 64; // Ed25519

bool xsuite::catalog::signed_by(const x::suite::SignedDocument& document, const std::vector<std::string>& keys)
{
    return std::ranges::any_of(keys, [&document](const std::string& key) {
        return !key.empty() && x::security::verify_signature(document.content, document.signature, key);
    });
}

std::optional<x::suite::SignedDocument> xsuite::catalog::read_signed(const std::filesystem::path& folder, const std::size_t limit)
{
    std::optional<std::string> content = x::app::read_file(folder / xsuite::catalog::DOCUMENT_FILE, limit);
    std::optional<std::string> signature = x::app::read_file(folder / xsuite::catalog::SIGNATURE_FILE, SIGNATURE_SIZE);

    if (!content.has_value() || !signature.has_value()) return std::nullopt;
    return x::suite::SignedDocument{std::move(*content), std::move(*signature)};
}
