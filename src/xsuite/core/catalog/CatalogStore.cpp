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
##  @file CatalogStore.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xsuite/core/catalog/CatalogStore.hpp"
#include "xsuite/core/catalog/catalog.hpp"
#include <x/suite/update/key.hpp>
#include <x/app/paths/files.hpp>
#include <filesystem>
#include <optional>
#include <charconv>
#include <chrono>
#include <string>

static constexpr const char* BUILTIN_URL = "https://tsukini22.github.io/xsuite/catalog/catalog.json";
static constexpr const char* SEQUENCE = "sequence";
static constexpr const char* NEXT_KEY = "next-key.pem";
static constexpr const char* USED_KEY = "used-key.pem";
static constexpr std::uint64_t KEY_LIMIT = 4096; // bytes of a PEM public key
static constexpr const char* FETCHED = "fetched";

static std::uint64_t read_number(const std::filesystem::path& file)
{
    const std::string text = x::app::read_file(file, 64).value_or("");
    std::uint64_t number = 0;

    (void)std::from_chars(text.data(), text.data() + text.size(), number); // unreadable: as never seen
    return number;
}

xsuite::catalog::Clock xsuite::catalog::system_clock(void)
{
    return []() -> std::int64_t {
        return std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count();
    };
}

xsuite::catalog::Source xsuite::catalog::builtin_source(void)
{
    return {"", BUILTIN_URL, std::string(x::suite::UPDATE_PUBLIC_KEY)};
}

xsuite::catalog::CatalogStore::CatalogStore(std::filesystem::path folder, std::vector<xsuite::catalog::Source> sources,
    x::suite::Fetch fetch, xsuite::catalog::Clock clock, std::filesystem::path bundle)
: _folder{std::move(folder)}, _sources{std::move(sources)}, _fetch{std::move(fetch)}, _clock{std::move(clock)},
    _bundle{std::move(bundle)}
{
    /* Nothing */
}

std::vector<std::string> xsuite::catalog::CatalogStore::keys_(const xsuite::catalog::Source& source) const
{
    const std::filesystem::path folder = this->folder_(source);

    return {source.key, x::app::read_file(folder / USED_KEY, KEY_LIMIT).value_or(""),
        x::app::read_file(folder / NEXT_KEY, KEY_LIMIT).value_or("")};
}

void xsuite::catalog::CatalogStore::refresh_(const xsuite::catalog::Source& source)
{
    const std::filesystem::path folder = this->folder_(source);
    const x::suite::SignedDocument document = x::suite::fetch_signed(source.url, this->keys_(source), this->_fetch, XSUITE_CATALOG_LIMIT);
    const xsuite::catalog::Catalog catalog = xsuite::catalog::read_catalog(document.content);

    // An older catalog, still signed, could be served again to hold an update back
    if (catalog.expires <= this->_clock())
        throw utils::exception::ErrorException(utils::exception::InternalCode::Encryption, "expired catalog: " + source.url);
    if (catalog.sequence < read_number(folder / SEQUENCE))
        throw utils::exception::ErrorException(utils::exception::InternalCode::Encryption, "older catalog than the last one: " + source.url);

    // The announced key which signs now stays trusted once it announces the one after it
    for (const std::string& key: this->keys_(source)) {
        if (!xsuite::catalog::signed_by(document, {key})) continue;
        if (key != source.key) x::app::write_file(folder / USED_KEY, key);
        break;
    }
    x::app::write_file(folder / xsuite::catalog::DOCUMENT_FILE, document.content);
    x::app::write_file(folder / xsuite::catalog::SIGNATURE_FILE, document.signature);
    x::app::write_file(folder / SEQUENCE, std::to_string(catalog.sequence));
    x::app::write_file(folder / FETCHED, std::to_string(this->_clock()));
    if (!catalog.nextKey.empty()) x::app::write_file(folder / NEXT_KEY, catalog.nextKey);
}

x::suite::SignedDocument xsuite::catalog::CatalogStore::cached_(const xsuite::catalog::Source& source) const
{
    const std::optional<x::suite::SignedDocument> document = xsuite::catalog::read_signed(this->folder_(source), XSUITE_CATALOG_LIMIT);

    if (!document.has_value())
        throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "no catalog yet, run 'xsuite refresh'");
    if (!xsuite::catalog::signed_by(*document, this->keys_(source)))
        throw utils::exception::ErrorException(utils::exception::InternalCode::Encryption, "bad signature of the kept catalog: " + source.url);
    return *document;
}

std::optional<xsuite::catalog::Catalog> xsuite::catalog::CatalogStore::bundled_(const xsuite::catalog::Source& source) const
{
    if (this->_bundle.empty() || !source.name.empty()) return std::nullopt;

    const std::optional<x::suite::SignedDocument> document = xsuite::catalog::read_signed(this->_bundle, XSUITE_CATALOG_LIMIT);

    if (!document.has_value()) return std::nullopt;
    // Signed like a fetched one: a bundle gives files, no trust
    if (!xsuite::catalog::signed_by(*document, this->keys_(source)))
        throw utils::exception::ErrorException(utils::exception::InternalCode::Encryption, "bad signature of the bundle: " + this->_bundle.string());
    return xsuite::catalog::read_catalog(document->content);
}

xsuite::catalog::Catalog xsuite::catalog::CatalogStore::newest_(const xsuite::catalog::Source& source,
    xsuite::catalog::Loaded& loaded) const
{
    std::optional<xsuite::catalog::Catalog> bundle;

    try {
        bundle = this->bundled_(source);
    } catch (const utils::exception::IException& e) {
        loaded.problems.push_back(e.info()); // the kept one is still read
    }
    if (!bundle.has_value()) return xsuite::catalog::read_catalog(this->cached_(source).content);
    try {
        xsuite::catalog::Catalog kept = xsuite::catalog::read_catalog(this->cached_(source).content);
        if (kept.sequence >= bundle->sequence) return kept;
    } catch (const utils::exception::IException&) {
        // Nothing fetched yet: the bundle is all there is
    }
    loaded.bundled = true;
    return std::move(*bundle);
}

x::suite::SignedDocument xsuite::catalog::CatalogStore::document(void) const
{
    for (const xsuite::catalog::Source& source: this->_sources) {
        if (source.name.empty()) return this->cached_(source);
    }
    throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "no built-in source");
}

bool xsuite::catalog::CatalogStore::trusts(const x::suite::SignedDocument& document) const
{
    for (const xsuite::catalog::Source& source: this->_sources) {
        if (source.name.empty()) return xsuite::catalog::signed_by(document, this->keys_(source));
    }
    return false;
}

std::vector<std::string> xsuite::catalog::CatalogStore::refresh(void)
{
    std::vector<std::string> problems;

    for (const xsuite::catalog::Source& source: this->_sources) {
        try {
            this->refresh_(source);
        } catch (const utils::exception::IException& e) {
            problems.push_back((source.name.empty() ? "" : source.name + ": ") + std::string(e.info()));
        }
    }
    return problems;
}

xsuite::catalog::Loaded xsuite::catalog::CatalogStore::load(void) const
{
    xsuite::catalog::Loaded loaded;

    for (const xsuite::catalog::Source& source: this->_sources) {
        try {
            xsuite::catalog::Catalog catalog = this->newest_(source, loaded);
            loaded.empty = false;
            if (catalog.expires <= this->_clock()) loaded.expired = true;
            if (source.name.empty()) {
                loaded.catalog.generated = catalog.generated;
                loaded.catalog.expires = catalog.expires;
                loaded.catalog.sequence = catalog.sequence;
            }
            for (xsuite::catalog::Entry& entry: catalog.entries) {
                // An added source never replaces an application of the built-in one
                if (xsuite::catalog::find_entry(loaded.catalog, entry.manifest.name) != nullptr) {
                    loaded.problems.push_back(source.name + ": " + entry.manifest.name + " is already listed, ignored");
                    continue;
                }
                entry.source = source.name;
                loaded.catalog.entries.push_back(std::move(entry));
            }
        } catch (const utils::exception::IException& e) {
            loaded.problems.push_back((source.name.empty() ? "" : source.name + ": ") + std::string(e.info()));
        }
    }
    return loaded;
}

std::int64_t xsuite::catalog::CatalogStore::fetchedAt(void) const
{
    for (const xsuite::catalog::Source& source: this->_sources) {
        if (source.name.empty()) return static_cast<std::int64_t>(read_number(this->folder_(source) / FETCHED));
    }
    return 0;
}
