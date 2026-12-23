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
static constexpr const char* DOCUMENT = "catalog.json";
static constexpr const char* SIGNATURE = "catalog.json.sig";
static constexpr const char* SEQUENCE = "sequence";
static constexpr const char* NEXT_KEY = "next-key.pem";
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
    x::suite::Fetch fetch, xsuite::catalog::Clock clock)
: _folder{std::move(folder)}, _sources{std::move(sources)}, _fetch{std::move(fetch)}, _clock{std::move(clock)}
{
    /* Nothing */
}

std::vector<std::string> xsuite::catalog::CatalogStore::keys_(const xsuite::catalog::Source& source) const
{
    return {source.key, x::app::read_file(this->folder_(source) / NEXT_KEY, 4096).value_or("")};
}

void xsuite::catalog::CatalogStore::refresh_(const xsuite::catalog::Source& source)
{
    const std::filesystem::path folder = this->folder_(source);
    const xsuite::catalog::Signed document = xsuite::catalog::fetch_signed(source.url, this->keys_(source), this->_fetch, XSUITE_CATALOG_LIMIT);
    const xsuite::catalog::Catalog catalog = xsuite::catalog::read_catalog(document.content);

    // An older catalog, still signed, could be served again to hold an update back
    if (catalog.expires <= this->_clock())
        throw utils::exception::ErrorException(utils::exception::InternalCode::Encryption, "expired catalog: " + source.url);
    if (catalog.sequence < read_number(folder / SEQUENCE))
        throw utils::exception::ErrorException(utils::exception::InternalCode::Encryption, "older catalog than the last one: " + source.url);

    x::app::write_file(folder / DOCUMENT, document.content);
    x::app::write_file(folder / SIGNATURE, document.signature);
    x::app::write_file(folder / SEQUENCE, std::to_string(catalog.sequence));
    x::app::write_file(folder / FETCHED, std::to_string(this->_clock()));
    if (!catalog.nextKey.empty()) x::app::write_file(folder / NEXT_KEY, catalog.nextKey);
}

xsuite::catalog::Catalog xsuite::catalog::CatalogStore::cached_(const xsuite::catalog::Source& source) const
{
    const std::filesystem::path folder = this->folder_(source);
    const std::optional<std::string> content = x::app::read_file(folder / DOCUMENT, XSUITE_CATALOG_LIMIT);
    const std::optional<std::string> signature = x::app::read_file(folder / SIGNATURE, 64);

    if (!content.has_value() || !signature.has_value())
        throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "no catalog yet, run 'xsuite refresh'");
    if (!xsuite::catalog::signed_by({*content, *signature}, this->keys_(source)))
        throw utils::exception::ErrorException(utils::exception::InternalCode::Encryption, "bad signature of the kept catalog: " + source.url);
    return xsuite::catalog::read_catalog(*content);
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
            xsuite::catalog::Catalog catalog = this->cached_(source);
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
