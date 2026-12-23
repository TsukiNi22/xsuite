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
##  @file bundle_commands.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xsuite/ui/cli/bundle_commands.hpp"
#include "xsuite/core/catalog/catalog.hpp"
#include "xsuite/core/bundle/create.hpp"
#include "xsuite/core/bundle/files.hpp"
#include "xsuite/ui/cli/arguments.hpp"
#include "xsuite/ui/cli/common.hpp"
#include <x/suite/update/update.hpp>
#include <filesystem>
#include <charconv>
#include <optional>
#include <cstdint>
#include <string>
#include <vector>

static constexpr std::uint64_t MIB = 1024 * 1024;
static constexpr std::size_t CATALOG_SIZE = 4 * MIB;
static constexpr std::uint64_t LIMIT_MAX = 100000; // MiB

// "xnote,xdesk" of --apps
static std::vector<std::string> split_names(const std::string& names)
{
    std::vector<std::string> list;
    std::size_t start = 0;

    while (start < names.size()) {
        const std::size_t comma = names.find(',', start);
        const std::size_t end = comma == std::string::npos ? names.size() : comma;

        if (end > start) list.push_back(names.substr(start, end - start));
        start = end + 1;
    }
    return list;
}

static xsuite::bundle::Target target_of(const xsuite::ui::Context& context, const xsuite::cli::Arguments& arguments)
{
    const std::string name = xsuite::cli::flag_value(arguments, "for", context.packages().name());
    const std::optional<xsuite::bundle::Target> target = xsuite::bundle::parse_target(name);

    if (!target)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument,
            "--for takes dnf, apt, pacman, windows or android, got: '" + name + "'");
    return *target;
}

static std::uint64_t limit_of(const xsuite::cli::Arguments& arguments, const std::uint64_t fallback)
{
    const std::string text = xsuite::cli::flag_value(arguments, "limit", "");
    std::uint64_t megabytes = 0;

    if (text.empty()) return fallback;
    const std::from_chars_result read = std::from_chars(text.data(), text.data() + text.size(), megabytes);
    if (read.ec != std::errc{} || read.ptr != text.data() + text.size() || megabytes > LIMIT_MAX)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "--limit takes megabytes, got: " + text);
    return megabytes * MIB;
}

static std::string join(const std::vector<std::string>& names)
{
    std::string text;

    for (const std::string& name: names)
        text += (text.empty() ? "" : ", ") + name;
    return text.empty() ? "none" : text;
}

static int show_status(xsuite::ui::Context& context, const xsuite::cli::Streams& streams)
{
    std::vector<std::string> held;

    if (context.bundle().empty()) {
        streams.out << "No offline bundle in use, see 'xsuite bundle use <folder>'." << std::endl;
        return OK;
    }
    xsuite::cli::print_problems(context.hub().catalog().problems, streams.err);
    for (const xsuite::status::AppView& view: context.hub().views()) {
        if (!view.offline.empty()) held.push_back(view.entry.manifest.name);
    }
    streams.out << "Offline bundle: " << context.bundle().string() << std::endl;
    streams.out << "Catalog in use: " << (context.hub().catalog().bundled ? "the one of the bundle" : "the fetched one") << std::endl;
    streams.out << "Installable without network: " << join(held) << std::endl;
    return OK;
}

static int create_bundle(xsuite::ui::Context& context, const xsuite::cli::Arguments& arguments, const xsuite::cli::Streams& streams)
{
    xsuite::bundle::Request request;

    request.target = target_of(context, arguments);
    request.limit = limit_of(arguments, request.limit);
    request.apps = split_names(xsuite::cli::flag_value(arguments, "apps", ""));
    // Without network the kept catalog still does, while it is in date
    xsuite::cli::print_problems(context.hub().refresh(), streams.err);

    const x::suite::SignedDocument document = context.hub().document();
    const xsuite::catalog::Catalog catalog = xsuite::catalog::read_catalog(document.content);

    if (catalog.expires <= xsuite::catalog::system_clock()())
        throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "the catalog is out of date, run 'xsuite refresh'");

    const std::filesystem::path folder = std::filesystem::absolute(arguments.targets.at(0));
    const xsuite::bundle::Report report = xsuite::bundle::create(folder, document, catalog, request, x::suite::curl_download());

    streams.out << "Bundle for " << xsuite::bundle::target_name(request.target) << " in " << folder.string() << ", "
        << (report.bytes + MIB - 1) / MIB << " MiB." << std::endl;
    streams.out << "Inside: " << join(report.apps) << std::endl;
    streams.out << "Left to the network: " << join(report.skipped) << std::endl;
    return OK;
}

static int use_bundle(xsuite::ui::Context& context, const xsuite::cli::Arguments& arguments, const xsuite::cli::Streams& streams)
{
    const std::filesystem::path folder = std::filesystem::absolute(arguments.targets.at(0));
    const std::optional<x::suite::SignedDocument> document = xsuite::catalog::read_signed(folder, CATALOG_SIZE);

    if (!document)
        throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "no bundle in " + folder.string());
    if (!context.hub().trusts(*document))
        throw utils::exception::ErrorException(utils::exception::InternalCode::Encryption, "bad signature of the catalog of " + folder.string());
    context.settings().setBundle(folder.string());
    context.settings().save();
    streams.out << "The bundle of " << folder.string() << " is used." << std::endl;
    return OK;
}

int xsuite::cli::run_bundle(xsuite::ui::Context& context, const xsuite::cli::Arguments& arguments, const xsuite::cli::Streams& streams)
{
    if (arguments.command == "bundle-create") return create_bundle(context, arguments, streams);
    if (arguments.command == "bundle-use") return use_bundle(context, arguments, streams);
    if (arguments.command == "bundle-forget") {
        if (!context.settings().removeBundle()) {
            streams.out << "No bundle was chosen." << std::endl;
            return OK;
        }
        context.settings().save();
        streams.out << "The bundle is not used any more, its folder is kept." << std::endl;
        return OK;
    }
    return show_status(context, streams);
}
