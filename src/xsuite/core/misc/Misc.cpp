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
##  @file Misc.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/core/misc/secrets.hpp"
#include "xsuite/core/misc/Misc.hpp"
#include <system_error>
#include <functional>
#include <filesystem>
#include <optional>
#include <utility>
#include <chrono>
#include <string>
#include <vector>

// The name of a tool in the plans and in the audit log: apart from the names of the applications
static std::string plan_name(const xsuite::misc::Tool tool)
{
    switch (tool) {
        case xsuite::misc::Tool::AiUtils:  return "misc-ai-utils";
        case xsuite::misc::Tool::Libutils: return "misc-libutils";
        case xsuite::misc::Tool::Libx:     return "misc-libx";
        default:                           return "misc-code-mode";
    }
}

static xsuite::install::Operation plan_operation(const xsuite::misc::Operation operation)
{
    switch (operation) {
        case xsuite::misc::Operation::Install: return xsuite::install::Operation::Install;
        case xsuite::misc::Operation::Remove:  return xsuite::install::Operation::Remove;
        case xsuite::misc::Operation::Undo:    return xsuite::install::Operation::Rollback;
        default:                               return xsuite::install::Operation::Update;
    }
}

static void add(xsuite::misc::Overview& into, xsuite::misc::Overview&& part)
{
    into.rows.insert(into.rows.end(), part.rows.begin(), part.rows.end());
    into.notes.insert(into.notes.end(), part.notes.begin(), part.notes.end());
}

xsuite::source::Runner xsuite::misc::program_runner(void)
{
    return [](const std::string& program, const std::vector<std::string>& arguments) {
        x::app::CommandOptions options;

        options.timeout = std::chrono::seconds(30);
        options.errors = x::app::ErrorOutput::Dropped;
        return x::app::run_command(program, arguments, options);
    };
}

xsuite::misc::Overview xsuite::misc::Misc::overview(const std::optional<xsuite::misc::Tool> tool) const
{
    const std::function<bool(xsuite::misc::Tool)> wanted = [&tool](const xsuite::misc::Tool other) {return !tool || *tool == other;};
    xsuite::misc::Overview overview;

    if (wanted(xsuite::misc::Tool::AiUtils)) add(overview, this->_aiUtils.overview());
    if (wanted(xsuite::misc::Tool::Libutils)) add(overview, this->_libraries.overview(xsuite::misc::Tool::Libutils));
    if (wanted(xsuite::misc::Tool::Libx)) add(overview, this->_libraries.overview(xsuite::misc::Tool::Libx));
    if (wanted(xsuite::misc::Tool::CodeMode)) add(overview, this->_codeMode.overview());
    for (const xsuite::misc::Row& row: this->_history.rows())
        if (wanted(row.tool)) overview.rows.push_back(row);
    return overview;
}

xsuite::misc::Change xsuite::misc::Misc::change(const xsuite::misc::Request& request) const
{
    xsuite::misc::Change change;

    if (request.operation == xsuite::misc::Operation::Undo) {
        if (request.names.size() != 1)
            throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "one entry at a time");
        change = this->_history.undo(request.names.front());
    } else {
        switch (request.tool) {
            case xsuite::misc::Tool::AiUtils:  change = this->_aiUtils.change(request); break;
            case xsuite::misc::Tool::CodeMode: change = this->_codeMode.change(request); break;
            default:                           change = this->_libraries.change(request); break;
        }
    }
    change.plan.operation = plan_operation(change.request.operation);
    change.plan.app = plan_name(change.request.tool);
    return change;
}

xsuite::install::Outcome xsuite::misc::Misc::apply(const xsuite::misc::Change& change, xsuite::install::Installer& installer,
    const xsuite::install::Executor& executor, const x::app::OutputLine& line)
{
    const bool undoing = change.request.operation == xsuite::misc::Operation::Undo;
    const bool codeMode = change.request.tool == xsuite::misc::Tool::CodeMode;
    xsuite::install::Outcome outcome;
    std::vector<std::filesystem::path> untouched;
    std::string entry;

    try {
        if (undoing) untouched = this->_history.untouched(change.request.names.front());
        // No write without its way back
        if (!change.files.empty() || !change.folders.empty() || !change.undo.empty()) entry = this->_history.save(change);
    } catch (const utils::exception::IException& e) {
        outcome.message = "nothing was done, no backup: " + std::string(e.info());
        return outcome;
    } catch (const std::filesystem::filesystem_error& e) {
        outcome.message = "nothing was done, no backup: " + std::string(e.what());
        return outcome;
    }

    outcome = installer.apply(change.plan,
        codeMode ? xsuite::misc::scrubbing(executor, xsuite::misc::mcp_secrets(this->_places)) : executor, line);
    try {
        if (outcome.ok && undoing) {
            for (const std::filesystem::path& file: this->_history.restore(change.request.names.front(), untouched))
                outcome.message += (outcome.message.empty() ? "changed since, kept: " : ", ") + file.string();
            if (!outcome.message.empty())
                outcome.message += " (copy in " + this->_history.folder(change.request.names.front()).string() + ")";
            this->_history.markUndone(change.request.names.front());
        }
        // Some may have moved when the command failed: the names say which did not
        if (!outcome.refused && codeMode) {
            const std::string left = this->_codeMode.left(change.request);
            if (!left.empty()) {
                outcome.ok = false;
                outcome.message = "not done for: " + left;
            }
        }
        // A failed change may have done a part: its entry stays. Refused rights did nothing
        if (entry.empty()) return outcome;
        if (outcome.refused) this->_history.drop(entry);
        else this->_history.finish(entry);
    } catch (const utils::exception::IException& e) {
        outcome.message += (outcome.message.empty() ? "" : ", ") + std::string(e.info());
    } catch (const std::filesystem::filesystem_error& e) {
        outcome.message += (outcome.message.empty() ? "" : ", ") + std::string(e.what());
    }
    return outcome;
}
