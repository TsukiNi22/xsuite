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
static constexpr const char* JSON_SCRIPT = "setup_json.py"; // of scripts/: a clone which answers in JSON has it

// The files the context setup writes, saved before its update, which has no dry run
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

// The state of a skill, as "setup.sh status --json" writes it
static xsuite::misc::State skill_state(const std::string& state)
{
    if (state == "installed") return xsuite::misc::State::Installed;
    if (state == "not_installed") return xsuite::misc::State::Missing;
    return state == "conflict" ? xsuite::misc::State::Conflict : xsuite::misc::State::Info;
}

template<typename T>
static void add_once(std::vector<T>& list, const T& value)
{
    if (std::find(list.begin(), list.end(), value) == list.end()) list.push_back(value);
}

// A file the setup touches is saved before, so the undo puts it back. A skill is not one: its reverse command is
static void keep(xsuite::misc::Change& change, const std::string& name, const std::filesystem::path& skills)
{
    const std::filesystem::path path = name;
    std::error_code error;

    // The date of the run is not known yet
    if (!path.is_absolute() || name.find("<stamp>") != std::string::npos) return;
    const bool folder = std::filesystem::is_directory(path, error);
    if (path.parent_path() != skills) {
        if (!folder) add_once(change.files, path);
        return;
    }
    // A skill installed as a copy may have been edited: its folder is saved, not only its name
    if (change.request.operation == xsuite::misc::Operation::Remove && folder && !std::filesystem::is_symlink(path, error))
        add_once(change.folders, path);
}

// The lines of one plan of a dry run, and what of it is saved first
static void add_plan(xsuite::misc::Change& change, const x::app::Value& plan, const std::filesystem::path& skills)
{
    for (const x::app::Value& item: xsuite::misc::read_list(plan, "actions")) {
        const std::string action = xsuite::misc::read_text(item, "action");
        const std::string path = xsuite::misc::read_text(item, "path");
        const std::string source = xsuite::misc::read_text(item, "source");
        const std::string to = xsuite::misc::read_text(item, "to");
        const std::string detail = xsuite::misc::read_text(item, "detail");
        std::string line = action + " " + path;

        if (!source.empty()) line += " <- " + source;
        if (!to.empty()) line += " -> " + to;
        if (!detail.empty()) line += " (" + detail + ")";
        change.lines.push_back(std::move(line));
        if (action == "mkdir" || action == "skip" || action == "run") continue;
        keep(change, path, skills);
        keep(change, to, skills);
    }
}

x::app::Value xsuite::misc::AiUtils::ask_(xsuite::misc::Overview& overview, const std::vector<std::string>& arguments,
    bool& current) const
{
    const x::app::CommandResult result = this->_runner("bash", arguments);
    x::app::Value answer = xsuite::misc::read_answer(result.output);

    if (result.code != 0 || answer.is_null()) {
        overview.notes.push_back({"misc.note.failed", arguments.front() + " " + arguments.at(1)});
        return nullptr;
    }
    current = xsuite::misc::known_answer(answer);
    return current ? answer : x::app::Value(nullptr);
}

bool xsuite::misc::AiUtils::skills_(xsuite::misc::Overview& overview, const std::filesystem::path& clone) const
{
    const std::string script = (clone / "setup.sh").string();
    std::vector<xsuite::misc::Row> skills;
    bool current = true;

    const x::app::Value status = this->ask_(overview, {script, "status", "--json", "--no-context"}, current);
    if (status.is_null()) return current;
    const x::app::Value list = this->ask_(overview, {script, "list", "--json", "--no-context"}, current);
    if (list.is_null()) return current;

    for (const x::app::Value& skill: xsuite::misc::read_list(status, "skills")) {
        const std::string name = xsuite::misc::read_text(skill, "name");
        const xsuite::misc::State state = skill_state(xsuite::misc::read_text(skill, "state"));
        // A name starting with "-" would be read as an option
        if (name.empty() || name.front() == '-') continue;
        skills.push_back({xsuite::misc::Tool::AiUtils, "skills", name, state, "", operations(state)});
    }
    for (const x::app::Value& category: xsuite::misc::read_list(list, "categories")) {
        const std::string name = xsuite::misc::read_text(category, "name");
        const x::app::Value members = xsuite::misc::read_list(category, "skills");
        std::size_t present = 0;

        if (name.empty() || name.front() == '-') continue;
        for (const x::app::Value& member: members)
            for (const xsuite::misc::Row& skill: skills)
                present += member == skill.name && skill.state == xsuite::misc::State::Installed;
        const xsuite::misc::State state = counted(present, members.size());
        overview.rows.push_back({xsuite::misc::Tool::AiUtils, "categories", name + "/", state,
            std::to_string(present) + "/" + std::to_string(members.size()), operations(state)});
    }
    for (const x::app::Value& described: xsuite::misc::read_list(list, "skills"))
        for (xsuite::misc::Row& skill: skills)
            if (skill.name == xsuite::misc::read_text(described, "name"))
                skill.detail = xsuite::misc::read_text(described, "description");
    overview.rows.insert(overview.rows.end(), skills.begin(), skills.end());
    return true;
}

bool xsuite::misc::AiUtils::context_(xsuite::misc::Overview& overview, const std::filesystem::path& clone) const
{
    bool current = true;
    const x::app::Value status = this->ask_(overview, {(clone / "context" / "setup.sh").string(), "status", "--json"}, current);
    std::size_t present = 0;
    std::size_t total = 0;

    if (status.is_null()) return current;
    // rtk and the hooks of code mode are other tools: not counted
    for (const x::app::Value& file: xsuite::misc::read_list(status, "files")) {
        ++total;
        present += xsuite::misc::read_text(file, "state") == "installed";
    }
    for (const char* part: {"hooks", "deny"}) {
        if (!status.contains("settings") || !status["settings"].is_object() || !status["settings"].contains(part)) continue;
        ++total;
        present += xsuite::misc::read_text(status["settings"][part], "state") == "merged";
    }
    const xsuite::misc::State state = counted(present, total);
    std::vector<xsuite::misc::Operation> allowed = operations(state);

    if (state != xsuite::misc::State::Missing) allowed.push_back(xsuite::misc::Operation::Update);
    overview.rows.push_back({xsuite::misc::Tool::AiUtils, "context", "context", state,
        std::to_string(present) + "/" + std::to_string(total), std::move(allowed)});
    return true;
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
        const bool python = this->_has("python3"); // the setup writes its JSON with it
        std::error_code error;
        const bool current = std::filesystem::is_regular_file(*clone / "scripts" / JSON_SCRIPT, error)
            && (!python || (this->skills_(overview, *clone) && this->context_(overview, *clone)));

        if (!current) overview.notes.push_back({"misc.note.outdated", clone->string()});
        if (!python) overview.notes.push_back({"misc.missing.program", "python3"});
        // Without its answers only the update is left: it needs neither
        if (!current || !python) overview.rows.front().operations = {xsuite::misc::Operation::Update};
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

void xsuite::misc::AiUtils::preview_(xsuite::misc::Change& change) const
{
    std::vector<std::string> command = change.plan.actions.front().command;

    command.insert(command.end(), {"--dry-run", "--json"});
    const x::app::CommandResult result = this->_runner(command.front(), {command.begin() + 1, command.end()});
    const x::app::Value answer = xsuite::misc::read_answer(result.output);

    if (result.code != 0 || answer.is_null())
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument,
            "setup.sh --dry-run failed (exit " + std::to_string(result.code) + ")");
    if (!xsuite::misc::known_answer(answer))
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "update ai-utils first");
    const std::filesystem::path skills = xsuite::misc::read_text(answer, "target");
    add_plan(change, answer, skills);
    if (answer.contains("context")) add_plan(change, answer["context"], skills);
}

void xsuite::misc::AiUtils::scripts_(xsuite::misc::Change& change, const std::filesystem::path& clone,
    const std::vector<std::string>& names) const
{
    const xsuite::misc::Operation operation = change.request.operation;
    const bool context = names.empty() || std::find(names.begin(), names.end(), "context") != names.end();
    std::vector<std::string> arguments = names;

    // Installing rtk downloads and runs a script: left to the user
    if (operation == xsuite::misc::Operation::Install && context) arguments.push_back("--no-rtk");
    if (context) change.plan.notes.push_back({"misc.note.context", (this->_places.home / ".claude").string()});
    if (operation == xsuite::misc::Operation::Update) {
        // The clone is pulled and its links repaired; the context only follows when it is asked
        if (context)
            for (const std::filesystem::path& file: context_files(this->_places.home))
                add_once(change.files, file);
        change.plan.actions = {names.empty() ? setup(clone, "update", {}) : setup(clone, "context", {"update"})};
        change.plan.notes.push_back({"misc.note.noundo", "git"});
        return;
    }
    const bool install = operation == xsuite::misc::Operation::Install;

    change.plan.actions = {setup(clone, install ? "install" : "remove", arguments)};
    change.undo = {setup(clone, install ? "remove" : "install", names)};
    this->preview_(change);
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
