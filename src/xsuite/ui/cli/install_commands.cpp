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
##  @file install_commands.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/ui/cli/install_commands.hpp"
#include "xsuite/core/install/launch.hpp"
#include "xsuite/ui/cli/arguments.hpp"
#include "xsuite/ui/cli/common.hpp"
#include "xsuite/ui/plan_text.hpp"
#include "xsuite/ui/changes.hpp"
#include <x/app/privilege/Privilege.hpp>
#include <x/app/process/Command.hpp>
#include <x/suite/update/update.hpp>
#include <x/design/Texts.hpp>
#include <filesystem>
#include <algorithm>
#include <optional>
#include <charconv>
#include <cstdint>
#include <string>
#include <vector>

// The command line is in English, like its help
static x::design::Texts english(void)
{
    x::design::Texts texts(x::design::Language::En);

    xsuite::ui::add_plan_texts(texts);
    return texts;
}

static xsuite::install::Plan plan_of(const xsuite::install::Planner& planner, const xsuite::cli::Arguments& arguments,
    const xsuite::status::AppView& view)
{
    if (arguments.command == "install") return planner.install(view, arguments.flags.contains("source"));
    if (arguments.command == "update") return planner.update(view);
    if (arguments.command == "remove") return planner.remove(view);
    return planner.rollback(view);
}

// One plan, or one per application to update with --all
static std::vector<xsuite::install::Plan> make_plans(xsuite::ui::Context& context, const xsuite::cli::Arguments& arguments,
    const xsuite::cli::Streams& streams)
{
    const bool all = arguments.flags.contains("all");
    std::vector<std::string> problems;

    if (all == !arguments.targets.empty())
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "name an application, or pass --all");
    if (!all) return {plan_of(context.planner(), arguments, xsuite::cli::require_view(context, arguments))};

    const std::vector<xsuite::install::Plan> plans = xsuite::ui::update_plans(context, problems);

    xsuite::cli::print_problems(problems, streams.err);
    return plans;
}

int xsuite::cli::run_change(xsuite::ui::Context& context, const xsuite::cli::Arguments& arguments, const xsuite::cli::Streams& streams)
{
    xsuite::cli::prepare(context, streams);
    const std::vector<xsuite::install::Plan> plans = make_plans(context, arguments, streams);
    const std::optional<x::app::Elevation> elevation = x::app::find_elevation();

    if (plans.empty()) {
        streams.out << "Everything installed is up to date." << std::endl;
        return OK;
    }
    // Nothing is installed from a catalog past its date, the files of a bundle apart: they are the asked ones
    if (context.hub().catalog().expired && arguments.command != "remove" && arguments.command != "rollback"
        && !std::ranges::all_of(plans, [](const xsuite::install::Plan& plan) {return plan.offline;}))
        throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "the catalog is out of date: nothing is installed from it");
    for (const xsuite::install::Plan& plan: plans) {
        streams.out << xsuite::ui::plan_title(plan, english()) << std::endl;
        for (const std::string& line: xsuite::ui::plan_lines(plan, elevation, english()))
            streams.out << line << std::endl;
    }
    if (arguments.flags.contains("dry-run")) return OK;
    if (xsuite::ui::needs_root(plans) && !elevation)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument,
            "no way to ask for the root rights here: run it from a terminal");
    if (!xsuite::cli::accepted(arguments, streams, "Proceed?")) return KO;
    return xsuite::ui::apply_plans(context, plans, elevation, english(), streams.out, streams.err) ? OK : KO;
}

int xsuite::cli::run_channel(xsuite::ui::Context& context, const xsuite::cli::Arguments& arguments, const xsuite::cli::Streams& streams)
{
    xsuite::cli::prepare(context, streams);

    const xsuite::status::AppView view = xsuite::cli::require_view(context, arguments);
    const std::string name = arguments.targets.size() < 2 ? "" : arguments.targets.at(1);

    if (name != "stable" && name != "pre")
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "the channel is 'stable' or 'pre'");
    xsuite::ui::follow_channel(context, view, name == "pre" ? xsuite::catalog::Channel::Pre : xsuite::catalog::Channel::Stable);
    streams.out << view.entry.manifest.name << " follows the " << name << " channel." << std::endl;
    if (const std::optional<xsuite::status::AppView> now = context.hub().view(view.entry.manifest.name);
        now && context.planner().wantsUpdate(*now))
        streams.out << "'xsuite update " << view.entry.manifest.name << "' switches to it." << std::endl;
    return OK;
}

int xsuite::cli::run_launch(xsuite::ui::Context& context, const xsuite::cli::Arguments& arguments, const xsuite::cli::Streams& streams)
{
    xsuite::cli::prepare(context, streams);

    const xsuite::install::LaunchCommand command =
        xsuite::install::launch_command(xsuite::cli::require_view(context, arguments), context.paths().data());

    if (!arguments.flags.contains("detach")) return x::app::run_attached(command.program, command.arguments);
    (void)x::app::start_detached(command.program, command.arguments);
    return OK;
}

// Download of a file which is already on this computer
static bool copy_file(const std::string& source, const std::filesystem::path& file, const std::uint64_t limit)
{
    std::error_code error;
    const std::uintmax_t size = std::filesystem::file_size(source, error);

    return !error && size <= limit && std::filesystem::copy_file(source, file, error) && !error;
}

int xsuite::cli::run_asset_fetch(const xsuite::cli::Arguments& arguments, std::ostream& err)
{
    const std::string& size = arguments.targets.at(2);
    x::suite::Asset asset;
    const std::from_chars_result result = std::from_chars(size.data(), size.data() + size.size(), asset.size);

    if (result.ec != std::errc() || result.ptr != size.data() + size.size()) {
        err << "xsuite: not a size: " << size << std::endl;
        return KO;
    }

    const std::filesystem::path file(arguments.targets.at(3));

    asset.name = file.filename().string();
    asset.url = arguments.targets.at(0);
    asset.sha256 = arguments.targets.at(1);
    try {
        // A file of the offline bundle is copied, checked like a downloaded one
        if (asset.url.starts_with("https://")) x::suite::download_asset(asset, file);
        else x::suite::download_asset(asset, file, copy_file);
    } catch (const utils::exception::IException& e) {
        err << "xsuite: " << e.info() << std::endl;
        return KO;
    }
    return OK;
}
