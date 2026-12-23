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
##  @file catalog_commands.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#define _Exception
#define _Arguments
#include <utils/utils.hpp>
#include "xsuite/core/catalog/CatalogStore.hpp"
#include "xsuite/ui/cli/catalog_commands.hpp"
#include "xsuite/core/catalog/catalog.hpp"
#include "xsuite/core/catalog/signed.hpp"
#include "xsuite/core/catalog/github.hpp"
#include "xsuite/core/catalog/build.hpp"
#include "xsuite/ui/cli/arguments.hpp"
#include <x/suite/manifest/Manifest.hpp>
#include <x/app/settings/Document.hpp>
#include <x/suite/update/key.hpp>
#include <x/app/paths/files.hpp>
#include <x/app/system.hpp>
#include <filesystem>
#include <optional>
#include <cstdlib>
#include <string>
#include <vector>

static constexpr std::size_t KEY_LIMIT = 4096;
static constexpr const char* SNAPSHOT_FILE = "catalog/snapshot.json"; // committed

// The file of the flag, else `fallback`
static std::string key_of(const xsuite::cli::Arguments& arguments, const std::string& flag, const std::string& fallback)
{
    const std::string file = xsuite::cli::flag_value(arguments, flag, "");

    if (file.empty()) return fallback;
    const std::optional<std::string> content = x::app::read_file(file, KEY_LIMIT);
    if (!content.has_value())
        throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "no key file: " + file);
    return *content;
}

static std::string token_of_environment(void)
{
    for (const char* name: {"XSUITE_GITHUB_TOKEN", "GITHUB_TOKEN"}) {
        const char* value = std::getenv(name);
        if (value != nullptr && *value != '\0') return value;
    }
    return "";
}

// Throws Read, Parser
static xsuite::catalog::Catalog read_snapshot(const std::filesystem::path& file)
{
    const std::optional<std::string> content = x::app::read_file(file, XSUITE_CATALOG_LIMIT);

    if (!content.has_value())
        throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "no snapshot: " + file.string());
    return xsuite::catalog::read_catalog(*content);
}

int xsuite::cli::run_manifest_check(const xsuite::cli::Arguments& arguments, std::ostream& out)
{
    const std::string file = arguments.targets.empty() ? "xsuite.toml" : arguments.targets.front();
    x::app::Document document(file, x::app::Format::Toml);

    if (!document.load())
        throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "no manifest: " + file);
    const std::vector<std::string> problems = x::suite::check_manifest(document.values());

    if (arguments.common.json) out << x::app::Value{{"file", file}, {"problems", problems}}.dump() << std::endl;
    else if (problems.empty()) out << file << ": ok" << std::endl;
    else {
        for (const std::string& problem: problems)
            out << file << ": " << problem << std::endl;
    }
    return problems.empty() ? OK : KO;
}

int xsuite::cli::run_catalog_refresh(const xsuite::cli::Arguments& arguments, std::ostream& out, std::ostream& err)
{
    const std::filesystem::path file = xsuite::cli::flag_value(arguments, "snapshot", SNAPSHOT_FILE);
    x::app::Document document(xsuite::cli::flag_value(arguments, "sources", "catalog/sources.toml"), x::app::Format::Toml);

    if (!document.load())
        throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "no sources file: " + document.file().string());
    const xsuite::catalog::BuildSources sources = xsuite::catalog::read_sources(document.values());
    // A first refresh has none, a damaged one is not overwritten
    const xsuite::catalog::Catalog previous = std::filesystem::exists(file) ? read_snapshot(file) : xsuite::catalog::Catalog{};
    xsuite::catalog::RefreshOptions options;

    options.fallback = xsuite::cli::flag_value(arguments, "fallback", "");
    // Of this process only: nothing of the user is removed with it
    options.work = file.parent_path() / (".work-" + std::to_string(x::app::process_id()));
    options.key = key_of(arguments, "key", std::string(x::suite::UPDATE_PUBLIC_KEY));
    options.now = xsuite::catalog::system_clock()();
    x::app::make_private_folder(options.work);

    const xsuite::catalog::RefreshResult result = xsuite::catalog::refresh_catalog(sources, previous,
        xsuite::catalog::github_fetch(token_of_environment()), options);
    std::filesystem::remove_all(options.work);

    for (const std::string& problem: result.problems)
        err << "warning: " << problem << std::endl;
    if (!result.complete) {
        err << "error: nothing was read, the snapshot is left as it was" << std::endl;
        return KO;
    }
    if (!result.changed) {
        out << file.string() << ": unchanged" << std::endl;
        return OK;
    }
    x::app::write_file(file, xsuite::catalog::write_catalog(result.catalog), x::app::Access::Shared);
    out << file.string() << ": " << result.catalog.entries.size() << " applications and libraries" << std::endl;
    return OK;
}

int xsuite::cli::run_catalog_build(const xsuite::cli::Arguments& arguments, std::ostream& out, std::ostream& err)
{
    const std::filesystem::path output = xsuite::cli::flag_value(arguments, "output", "dist/catalog");
    xsuite::catalog::BuildOptions options;

    options.nextKey = key_of(arguments, "next-key", "");
    options.now = xsuite::catalog::system_clock()();

    const xsuite::catalog::Catalog catalog = xsuite::catalog::build_catalog(
        read_snapshot(xsuite::cli::flag_value(arguments, "snapshot", SNAPSHOT_FILE)), options);

    if (catalog.entries.empty()) {
        err << "error: the snapshot lists nothing, nothing is written" << std::endl;
        return KO;
    }
    x::app::write_file(output / "catalog.json", xsuite::catalog::write_catalog(catalog), x::app::Access::Shared);
    out << (output / "catalog.json").string() << ": " << catalog.entries.size() << " applications and libraries" << std::endl;
    return OK;
}

int xsuite::cli::run_catalog_verify(const xsuite::cli::Arguments& arguments, std::ostream& out)
{
    const std::string file = arguments.targets.front();
    const std::optional<std::string> content = x::app::read_file(file, XSUITE_CATALOG_LIMIT);
    const std::optional<std::string> signature = x::app::read_file(file + ".sig", KEY_LIMIT);

    if (!content.has_value() || !signature.has_value())
        throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "no catalog or no signature: " + file);
    const std::string key = key_of(arguments, "key", std::string(x::suite::UPDATE_PUBLIC_KEY));
    if (!xsuite::catalog::signed_by({*content, *signature}, {key}))
        throw utils::exception::ErrorException(utils::exception::InternalCode::Encryption, "bad signature: " + file);

    const xsuite::catalog::Catalog catalog = xsuite::catalog::read_catalog(*content);

    out << file << ": signed, sequence " << catalog.sequence << ", " << catalog.entries.size() << " entries" << std::endl;
    return OK;
}
