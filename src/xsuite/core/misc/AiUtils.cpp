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
##  @file AiUtils.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/core/misc/AiUtils.hpp"
#include "xsuite/core/misc/read.hpp"
#include <system_error>
#include <filesystem>
#include <algorithm>
#include <optional>
#include <cstddef>
#include <utility>
#include <string>
#include <vector>

static constexpr const char* REMOTE = "https://github.com/TsukiNi22/ai-utils.git";
static constexpr const char* MARKETPLACE = "tsukini-skills";
static constexpr const char* PLUGIN = "plugin:"; // before the name of the row of a plugin

// The files the context setup writes, saved before it runs
static std::vector<std::filesystem::path> context_files(const std::filesystem::path& home)
{
    const std::filesystem::path claude = home / ".claude";

    return {claude / "CLAUDE.md", claude / "RTK.md", claude / "settings.json", claude / "hooks" / "session-aliases.sh",
        claude / "hooks" / "rtk-rewrite.py", home / ".local" / "bin" / "sudo-askpass"};
}

static xsuite::source::Action setup(const std::filesystem::path& clone, const std::string& command,
    const std::vector<std::string>& names)
{
    xsuite::source::Action action{{"bash", (clone / "setup.sh").string(), command}};

    action.command.insert(action.command.end(), names.begin(), names.end());
    return action;
}

static xsuite::source::Action claude(const std::vector<std::string>& arguments)
{
    xsuite::source::Action action{{"claude", "plugin"}};

    action.command.insert(action.command.end(), arguments.begin(), arguments.end());
    return action;
}

static std::vector<xsuite::misc::Operation> operations(const xsuite::misc::State state)
{
    switch (state) {
        case xsuite::misc::State::Installed: return {xsuite::misc::Operation::Remove};
        case xsuite::misc::State::Partial:   return {xsuite::misc::Operation::Install, xsuite::misc::Operation::Remove};
        case xsuite::misc::State::Missing:   return {xsuite::misc::Operation::Install};
        default:                             return {};
    }
}

static xsuite::misc::State counted(const std::size_t present, const std::size_t total)
{
    if (present == 0) return xsuite::misc::State::Missing;
    return present == total ? xsuite::misc::State::Installed : xsuite::misc::State::Partial;
}

// The state of a skill, from what "setup.sh status" writes after its name
static xsuite::misc::State skill_state(const std::string& line)
{
    if (line.find("not installed") != std::string::npos) return xsuite::misc::State::Missing;
    if (line.find("installed (") != std::string::npos) return xsuite::misc::State::Installed;
    if (line.find("conflict") != std::string::npos) return xsuite::misc::State::Conflict;
    return xsuite::misc::State::Info;
}

void xsuite::misc::AiUtils::skills_(xsuite::misc::Overview& overview, const std::filesystem::path& clone) const
{
    const x::app::CommandResult status = this->_runner("bash", {(clone / "setup.sh").string(), "status"});
    const x::app::CommandResult list = this->_runner("bash", {(clone / "setup.sh").string(), "list"});
    std::vector<xsuite::misc::Row> skills;
    bool described = false; // past the "Skills:" title of the list

    if (status.code != 0 || list.code != 0) {
        overview.notes.push_back({"misc.note.failed", "setup.sh"});
        return;
    }
    for (const std::string& line: xsuite::misc::text_lines(status.output)) {
        const std::vector<std::string> parts = xsuite::misc::words(line);
        if (!line.starts_with("  ") || parts.size() < 2) continue;
        const xsuite::misc::State state = skill_state(line);
        if (state == xsuite::misc::State::Info) continue; // the lines of the context
        skills.push_back({xsuite::misc::Tool::AiUtils, "skills", parts.front(), state, "", operations(state)});
    }
    for (const std::string& line: xsuite::misc::text_lines(list.output)) {
        if (line.starts_with("Skills:")) described = true;
        const std::vector<std::string> parts = xsuite::misc::words(line);
        if (!line.starts_with("  ") || parts.empty()) continue;

        if (!described) { // "  <category>/  <skill> <skill>"
            if (!parts.front().ends_with('/')) continue;
            std::size_t present = 0;
            for (std::size_t i = 1; i < parts.size(); ++i)
                for (const xsuite::misc::Row& skill: skills)
                    present += skill.name == parts[i] && skill.state == xsuite::misc::State::Installed;
            const xsuite::misc::State state = counted(present, parts.size() - 1);
            overview.rows.push_back({xsuite::misc::Tool::AiUtils, "categories", parts.front(), state,
                std::to_string(present) + "/" + std::to_string(parts.size() - 1), operations(state)});
            continue;
        }
        for (xsuite::misc::Row& skill: skills) {
            if (skill.name != parts.front()) continue;
            const std::size_t text = line.find_first_not_of(' ', line.find(skill.name) + skill.name.size());
            if (text != std::string::npos) skill.detail = line.substr(text);
        }
    }
    overview.rows.insert(overview.rows.end(), skills.begin(), skills.end());
}

void xsuite::misc::AiUtils::context_(xsuite::misc::Overview& overview, const std::filesystem::path& clone) const
{
    const x::app::CommandResult status = this->_runner("bash", {(clone / "context" / "setup.sh").string(), "status"});
    std::size_t present = 0;
    std::size_t total = 0;

    if (status.code != 0) {
        overview.notes.push_back({"misc.note.failed", "context/setup.sh"});
        return;
    }
    for (const std::string& line: xsuite::misc::text_lines(status.output)) {
        // rtk and the hooks of code mode are other tools: not counted
        if (!line.starts_with("  ") || line.starts_with("  rtk") || line.starts_with("  code-mode")) continue;
        ++total;
        present += (line.find("installed (") != std::string::npos && line.find("not installed") == std::string::npos)
            || line.ends_with("merged");
    }
    const xsuite::misc::State state = counted(present, total);
    std::vector<xsuite::misc::Operation> allowed = operations(state);

    if (state != xsuite::misc::State::Missing) allowed.push_back(xsuite::misc::Operation::Update);
    overview.rows.push_back({xsuite::misc::Tool::AiUtils, "context", "context", state,
        std::to_string(present) + "/" + std::to_string(total), std::move(allowed)});
}

void xsuite::misc::AiUtils::plugins_(xsuite::misc::Overview& overview, const std::optional<std::filesystem::path>& clone) const
{
    std::vector<std::string> names;
    std::vector<std::string> installed;

    if (!this->_has("claude")) {
        overview.notes.push_back({"misc.missing.claude", "claude"});
        return;
    }
    const x::app::CommandResult list = this->_runner("claude", {"plugin", "list", "--json"});
    const x::app::Value data = x::app::Value::parse(list.output, nullptr, false);

    if (list.code != 0 || !data.is_array()) {
        overview.notes.push_back({"misc.note.failed", "claude plugin list"});
        return;
    }
    for (const x::app::Value& plugin: data) {
        if (!plugin.is_object() || !plugin.contains("id") || !plugin["id"].is_string()) continue;
        const std::string id = plugin["id"].get<std::string>();
        const std::size_t at = id.find('@');
        if (at != std::string::npos && id.substr(at + 1) == MARKETPLACE) installed.push_back(id.substr(0, at));
    }
    names = installed;
    if (clone) {
        const x::app::Value marketplace = xsuite::misc::read_json(*clone / ".claude-plugin" / "marketplace.json");
        if (marketplace.is_object() && marketplace.contains("plugins"))
            for (const x::app::Value& plugin: marketplace["plugins"])
                if (plugin.is_object() && plugin.contains("name") && plugin["name"].is_string())
                    names.push_back(plugin["name"].get<std::string>());
    }
    std::sort(names.begin(), names.end());
    names.erase(std::unique(names.begin(), names.end()), names.end());

    for (const std::string& name: names) {
        // A name starting with "-" would be read as an option
        if (name.empty() || name.front() == '-') continue;
        const bool present = std::find(installed.begin(), installed.end(), name) != installed.end();
        overview.rows.push_back({xsuite::misc::Tool::AiUtils, "plugins", PLUGIN + name,
            present ? xsuite::misc::State::Installed : xsuite::misc::State::Missing, "",
            present ? std::vector{xsuite::misc::Operation::Update, xsuite::misc::Operation::Remove}
                : std::vector{xsuite::misc::Operation::Install}});
    }
}

xsuite::misc::Overview xsuite::misc::AiUtils::overview(void) const
{
    xsuite::misc::Overview overview;
    const std::optional<std::filesystem::path> clone = xsuite::misc::ai_utils_folder(this->_places);
    const bool shell = this->_has("bash") && this->_has("git");
    xsuite::misc::Row tool{xsuite::misc::Tool::AiUtils, "tool", "", xsuite::misc::State::Missing, "", {}};

    if (!this->_has("bash")) overview.notes.push_back({"misc.missing.program", "bash"});
    if (!this->_has("git")) overview.notes.push_back({"misc.missing.program", "git"});
    if (!clone) {
        overview.notes.push_back({"misc.missing.aiutils", this->_places.skills.string()});
        if (shell && this->_places.chosen.empty()) tool.operations = {xsuite::misc::Operation::Install};
        if (!shell) tool.state = xsuite::misc::State::Unavailable;
    } else {
        tool.state = xsuite::misc::State::Installed;
        tool.detail = clone->string();
        if (shell) tool.operations = {xsuite::misc::Operation::Install, xsuite::misc::Operation::Update, xsuite::misc::Operation::Remove};
    }
    overview.rows.push_back(std::move(tool));
    if (clone && shell) {
        this->skills_(overview, *clone);
        this->context_(overview, *clone);
    }
    this->plugins_(overview, clone);
    return overview;
}

void xsuite::misc::AiUtils::fetch_(xsuite::misc::Change& change) const
{
    change.plan.folders = {this->_places.skills.parent_path()};
    change.plan.actions = {{{"git", "clone", "-q", REMOTE, this->_places.skills.string()}}};
    change.plan.notes.push_back({"misc.note.fetch", this->_places.skills.string()});
}

void xsuite::misc::AiUtils::scripts_(xsuite::misc::Change& change, const std::filesystem::path& clone,
    const std::vector<std::string>& names) const
{
    const xsuite::misc::Operation operation = change.request.operation;
    const bool context = names.empty() || std::find(names.begin(), names.end(), "context") != names.end();
    std::vector<std::string> arguments = names;

    // Installing rtk downloads and runs a script: left to the user
    if (operation == xsuite::misc::Operation::Install && context) arguments.push_back("--no-rtk");
    if (context) {
        change.files = context_files(this->_places.home);
        change.plan.notes.push_back({"misc.note.context", (this->_places.home / ".claude").string()});
    }
    if (operation == xsuite::misc::Operation::Update) {
        // The clone is pulled and its links repaired; the context only follows when it is asked
        change.plan.actions = {names.empty() ? setup(clone, "update", {}) : setup(clone, "context", {"update"})};
        change.plan.notes.push_back({"misc.note.noundo", "git"});
        return;
    }
    const bool install = operation == xsuite::misc::Operation::Install;

    change.plan.actions = {setup(clone, install ? "install" : "remove", arguments)};
    change.undo = {setup(clone, install ? "remove" : "install", names)};
    if (install) return;
    // A skill installed as a copy may have been edited: its folder is saved, not only its name
    for (const std::string& name: names) {
        const std::filesystem::path folder = this->_places.home / ".claude" / "skills" / name;
        std::error_code error;
        if (std::filesystem::is_directory(folder, error) && !std::filesystem::is_symlink(folder, error)) change.folders.push_back(folder);
    }
}

void xsuite::misc::AiUtils::plugin_(xsuite::misc::Change& change, const std::vector<std::string>& names) const
{
    const xsuite::misc::Operation operation = change.request.operation;
    const x::app::CommandResult known = this->_runner("claude", {"plugin", "marketplace", "list", "--json"});

    if (operation == xsuite::misc::Operation::Update)
        change.plan.actions.push_back(claude({"marketplace", "update", MARKETPLACE}));
    else if (operation == xsuite::misc::Operation::Install && known.output.find(MARKETPLACE) == std::string::npos)
        change.plan.actions.push_back(claude({"marketplace", "add", "TsukiNi22/ai-utils"}));
    for (const std::string& name: names) {
        const std::string plugin = name.substr(std::string(PLUGIN).size()) + "@" + MARKETPLACE;
        if (operation == xsuite::misc::Operation::Update) change.plan.actions.push_back(claude({"update", plugin}));
        else if (operation == xsuite::misc::Operation::Install) {
            change.plan.actions.push_back(claude({"install", plugin}));
            change.undo.push_back(claude({"uninstall", plugin}));
        } else {
            change.plan.actions.push_back(claude({"uninstall", plugin}));
            change.undo.push_back(claude({"install", plugin}));
        }
    }
    change.files.push_back(this->_places.claude / "settings.json");
}

xsuite::misc::Change xsuite::misc::AiUtils::change(const xsuite::misc::Request& request) const
{
    const xsuite::misc::Overview overview = this->overview();
    const std::optional<std::filesystem::path> clone = xsuite::misc::ai_utils_folder(this->_places);
    std::vector<std::string> scripts;
    std::vector<std::string> plugins;
    xsuite::misc::Change change;

    xsuite::misc::require_allowed(request, overview.rows);
    change.request = request;
    for (const std::string& name: request.names)
        if (!name.empty()) (name.starts_with(PLUGIN) ? plugins : scripts).push_back(name);

    if (!clone && plugins.empty()) {
        this->fetch_(change);
        return change;
    }
    if (!plugins.empty()) {
        this->plugin_(change, plugins);
        // Claude Code would load them twice
        for (const xsuite::misc::Row& row: overview.rows) {
            if (request.operation != xsuite::misc::Operation::Install || row.group != "skills" || row.state != xsuite::misc::State::Installed) continue;
            change.plan.notes.push_back({"misc.note.twice", row.name});
            break;
        }
    }
    if (clone && (!scripts.empty() || plugins.empty())) this->scripts_(change, *clone, scripts);
    return change;
}
