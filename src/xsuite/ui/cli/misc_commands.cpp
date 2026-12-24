/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 24/12/2026 by @author TsukiNi

File Name:
##  @file misc_commands.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsuite/ui/cli/misc_commands.hpp"
#include "xsuite/ui/cli/common.hpp"
#include "xsuite/ui/misc_text.hpp"
#include "xsuite/ui/plan_text.hpp"
#include "xsuite/ui/changes.hpp"
#include <x/app/privilege/Privilege.hpp>
#include <x/app/settings/access.hpp>
#include <x/design/Texts.hpp>
#include <optional>
#include <utility>
#include <string>
#include <vector>

static constexpr const char* USAGE = "misc takes: nothing, a tool, gain, history, install|update|remove <tool> [names], "
    "hide|show <servers> or undo <entry>";

// The command line is in English, like its help
static x::design::Texts english(void)
{
    x::design::Texts texts(x::design::Language::En);

    xsuite::ui::add_plan_texts(texts);
    xsuite::ui::add_misc_texts(texts);
    return texts;
}

// Keys, not texts: read by programs
static x::app::Value overview_json(const xsuite::misc::Overview& overview, const x::design::Texts& texts)
{
    x::app::Value rows = x::app::Value::array();

    for (const xsuite::misc::Row& row: overview.rows) {
        x::app::Value operations = x::app::Value::array();

        for (const xsuite::misc::Operation operation: row.operations)
            operations.push_back(xsuite::ui::operation_key(operation));
        rows.push_back({{"tool", xsuite::ui::tool_name(row.tool)}, {"group", row.group}, {"name", row.name},
            {"state", xsuite::ui::state_key(row.state)}, {"detail", row.detail}, {"operations", std::move(operations)}});
    }
    return {{"notes", xsuite::ui::note_lines(overview.notes, texts)}, {"rows", std::move(rows)}};
}

static int show(const xsuite::misc::Overview& overview, const bool json, const xsuite::cli::Streams& streams)
{
    const x::design::Texts texts = english();

    if (json) {
        streams.out << overview_json(overview, texts).dump(2) << std::endl;
        return OK;
    }
    xsuite::cli::print_problems(xsuite::ui::note_lines(overview.notes, texts), streams.err);
    if (overview.rows.empty()) {
        streams.out << "Nothing to show." << std::endl;
        return OK;
    }

    std::vector<std::vector<std::string>> table = {{"TOOL", "GROUP", "NAME", "STATE", "DETAIL"}};
    for (const xsuite::misc::Row& row: overview.rows)
        table.push_back({xsuite::ui::tool_name(row.tool), row.group, row.name.empty() ? "-" : row.name,
            row.state == xsuite::misc::State::Info ? "-" : xsuite::ui::state_key(row.state), row.detail});
    xsuite::cli::print_table(table, streams.out);
    return OK;
}

// targets: the operation, then the tool and its rows, or the servers, or the entry of the history
static xsuite::misc::Request request_of(const xsuite::misc::Operation operation, const std::vector<std::string>& targets)
{
    const bool packaged = operation == xsuite::misc::Operation::Install || operation == xsuite::misc::Operation::Update
        || operation == xsuite::misc::Operation::Remove;
    xsuite::misc::Request request = {xsuite::misc::Tool::CodeMode, operation, {}};

    if (targets.size() < 2 || targets.size() > (packaged ? 3U : 2U))
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, USAGE);
    if (operation == xsuite::misc::Operation::Undo) request.names = {targets.at(1)};
    else if (!packaged) request.names = xsuite::cli::split_names(targets.at(1));
    else {
        const std::optional<xsuite::misc::Tool> tool = xsuite::ui::tool_of(targets.at(1));

        if (!tool) throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, USAGE);
        request.tool = *tool;
        if (targets.size() > 2) request.names = xsuite::cli::split_names(targets.at(2));
    }
    return request;
}

// The preview, then the yes, then the change
static int run_request(xsuite::ui::Context& context, const xsuite::misc::Request& request, const xsuite::cli::Arguments& arguments,
    const xsuite::cli::Streams& streams)
{
    const x::design::Texts texts = english();
    const xsuite::misc::Change change = context.misc().change(request);
    const std::optional<x::app::Elevation> elevation = x::app::find_elevation();

    streams.out << xsuite::ui::change_title(change, texts) << std::endl;
    for (const std::string& line: xsuite::ui::change_lines(change, elevation, texts))
        streams.out << line << std::endl;
    if (arguments.flags.contains("dry-run")) return OK;
    if (xsuite::ui::needs_root(change) && !elevation)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument,
            "no way to ask for the root rights here: run it from a terminal");
    if (!xsuite::cli::accepted(arguments, streams, "Proceed?")) return KO;
    return xsuite::ui::apply_misc(context, change, elevation, texts, streams.out, streams.err) ? OK : KO;
}

int xsuite::cli::run_misc(xsuite::ui::Context& context, const xsuite::cli::Arguments& arguments, const xsuite::cli::Streams& streams)
{
    const std::string action = arguments.targets.empty() ? "" : arguments.targets.front();
    xsuite::misc::Overview overview;

    xsuite::cli::print_problems(context.problems(), streams.err);
    if (const std::optional<xsuite::misc::Operation> operation = xsuite::ui::operation_of(action))
        return run_request(context, request_of(*operation, arguments.targets), arguments, streams);

    const std::optional<xsuite::misc::Tool> tool = xsuite::ui::tool_of(action);
    if (arguments.targets.size() > 1 || (!action.empty() && !tool && action != "gain" && action != "history"))
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, USAGE);
    if (action == "history") overview.rows = context.misc().history();
    else if (action == "gain") {
        overview = context.misc().overview(xsuite::misc::Tool::CodeMode);
        std::erase_if(overview.rows, [](const xsuite::misc::Row& row) {return row.group != "gain";});
    } else overview = context.misc().overview(tool);
    return show(overview, arguments.common.json, streams);
}
