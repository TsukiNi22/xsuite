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
##  @file CodeMode.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/core/misc/CodeMode.hpp"
#include "xsuite/core/misc/secrets.hpp"
#include "xsuite/core/misc/read.hpp"
#include <x/app/paths/files.hpp>
#include <system_error>
#include <filesystem>
#include <algorithm>
#include <optional>
#include <cstddef>
#include <utility>
#include <format>
#include <string>
#include <vector>
#include <map>

static constexpr const char* SELF = "codemode"; // its own server
static constexpr const char* CLAUDE_CODE = "claude-code user"; // the clients, as code mode writes them
static constexpr const char* DESKTOP = "claude-desktop";
static constexpr std::size_t SERVERS_SHOWN = 5; // of the gain

// A name the options of code mode can carry
static bool usable(const std::string& name)
{
    return !name.empty() && name.front() != '-' && name.find(',') == std::string::npos;
}

static std::string joined(const std::vector<std::string>& names)
{
    std::string text;

    for (const std::string& name: names)
        text += (text.empty() ? "" : ",") + name;
    return text;
}

// One server as "status" tells it
struct Server {
    std::string name;
    std::string client; // where it is declared, or where it comes from
    bool hidden = false; // behind code mode
    bool disabled = false;
};

static std::vector<Server> servers_of(const std::optional<x::app::Value>& status)
{
    std::vector<Server> servers;

    if (!status) return servers;
    for (const x::app::Value& item: xsuite::misc::read_list(*status, "servers")) {
        const std::string name = xsuite::misc::read_text(item, "name");
        const bool hidden = xsuite::misc::read_text(item, "source") == SELF;

        if (name.empty() || name == SELF) continue;
        servers.push_back({name, xsuite::misc::read_text(item, hidden ? "origin" : "source"), hidden,
            xsuite::misc::read_text(item, "state") == "disabled"});
    }
    return servers;
}

// A client code mode can take a server from, and give it back to
static bool movable(const std::string& client)
{
    return client == CLAUDE_CODE || client == DESKTOP;
}

// The numbers of one slice of the statistics: "1234 tok, 45.0 %, 12 calls"
static std::string figures(const x::app::Value& gain)
{
    return std::format("{:.0f} tok, {:.1f} %, {:.0f} calls", xsuite::misc::read_number(gain, "saved_tokens"),
        xsuite::misc::read_number(gain, "share"), xsuite::misc::read_number(gain, "calls"));
}

// The total saved, then the servers which saved the most
static void add_gain(xsuite::misc::Overview& overview, const x::app::Value& status)
{
    std::vector<x::app::Value> gainers;

    if (!status.contains("gain") || !status["gain"].is_object()) return;
    overview.rows.push_back({xsuite::misc::Tool::CodeMode, "gain", "total", xsuite::misc::State::Info,
        figures(status["gain"]), {}});
    for (const x::app::Value& server: xsuite::misc::read_list(status, "servers"))
        if (server.is_object() && server.contains("gain") && server["gain"].is_object()) gainers.push_back(server);
    std::stable_sort(gainers.begin(), gainers.end(), [](const x::app::Value& a, const x::app::Value& b) {
        return xsuite::misc::read_number(a["gain"], "saved_tokens") > xsuite::misc::read_number(b["gain"], "saved_tokens");
    });
    if (gainers.size() > SERVERS_SHOWN) gainers.resize(SERVERS_SHOWN);
    for (const x::app::Value& server: gainers)
        overview.rows.push_back({xsuite::misc::Tool::CodeMode, "gain", xsuite::misc::read_text(server, "name"),
            xsuite::misc::State::Info, figures(server["gain"]), {}});
}

// true: that code mode knows "status --format json", an older one does not
static bool answers_json(const std::filesystem::path& script)
{
    try {
        const std::optional<std::string> setup = x::app::read_file(script.parent_path() / "cm" / "setup.py");
        return setup && setup->find("STATUS_VERSION") != std::string::npos;
    } catch (const utils::exception::IException&) {
        return false;
    }
}

std::optional<std::filesystem::path> xsuite::misc::CodeMode::script_(void) const
{
    const std::optional<std::filesystem::path> clone = xsuite::misc::ai_utils_folder(this->_places);
    const std::filesystem::path skill = this->_places.home / ".claude" / "skills" / "code-mode" / "scripts" / "codemode.py";
    std::error_code error;

    if (clone) {
        const std::filesystem::path script = *clone / "skills" / "code-mode" / "code-mode" / "scripts" / "codemode.py";
        if (std::filesystem::is_regular_file(script, error)) return script;
    }
    if (std::filesystem::is_regular_file(skill, error)) return skill;
    return std::nullopt;
}

std::string xsuite::misc::CodeMode::python_(void) const
{
    if (this->_has("python3")) return "python3";
    return this->_has("python") ? "python" : "";
}

bool xsuite::misc::CodeMode::registered_(void) const
{
    const x::app::Value data = xsuite::misc::read_json(this->_places.claudeJson);

    return data.is_object() && data.contains("mcpServers") && data["mcpServers"].is_object() && data["mcpServers"].contains(SELF);
}

std::optional<x::app::Value> xsuite::misc::CodeMode::status_(std::vector<xsuite::install::Note>& notes) const
{
    const std::optional<std::filesystem::path> script = this->script_();

    if (!script || this->python_().empty()) return std::nullopt;
    if (!answers_json(*script)) {
        notes.push_back({"misc.note.outdated", script->string()});
        return std::nullopt;
    }
    const xsuite::source::Action status = this->command_({"status", "--format", "json"});
    const x::app::CommandResult result = this->_runner(status.command.front(), {status.command.begin() + 1, status.command.end()});
    const x::app::Value answer = xsuite::misc::read_answer(result.output);

    if (result.code != 0 || answer.is_null()) {
        notes.push_back({"misc.note.failed", "codemode status"});
        return std::nullopt;
    }
    if (!xsuite::misc::known_answer(answer)) {
        notes.push_back({"misc.note.outdated", script->string()});
        return std::nullopt;
    }
    return answer;
}

xsuite::source::Action xsuite::misc::CodeMode::command_(const std::vector<std::string>& arguments) const
{
    const std::optional<std::filesystem::path> script = this->script_();
    xsuite::source::Action action{{this->python_(), script ? script->string() : ""}};

    action.command.insert(action.command.end(), arguments.begin(), arguments.end());
    return action;
}

xsuite::source::Action xsuite::misc::CodeMode::hide_(const std::vector<std::string>& names,
    const std::map<std::string, std::string>& clients) const
{
    std::vector<std::string> arguments = {"setup", "--scope", "user"};
    std::vector<std::string> code;
    std::vector<std::string> desktop;

    for (const std::string& name: names) {
        const auto it = clients.find(name);
        (it != clients.end() && it->second == DESKTOP ? desktop : code).push_back(name);
    }
    if (!code.empty()) arguments.insert(arguments.end(), {"--move", joined(code)});
    if (!desktop.empty()) arguments.insert(arguments.end(), {"--desktop", "--desktop-move", joined(desktop)});
    return this->command_(arguments);
}

xsuite::source::Action xsuite::misc::CodeMode::show_(const std::vector<std::string>& names) const
{
    std::vector<std::string> arguments = {"restore"};

    arguments.insert(arguments.end(), names.begin(), names.end());
    return this->command_(arguments);
}

void xsuite::misc::CodeMode::rows_(xsuite::misc::Overview& overview, const std::optional<x::app::Value>& status) const
{
    const bool registered = this->registered_();
    const bool ready = this->script_() && !this->python_().empty();
    xsuite::misc::Row tool{xsuite::misc::Tool::CodeMode, "tool", "",
        registered ? xsuite::misc::State::Installed : xsuite::misc::State::Missing, "", {}};

    if (!ready) tool.state = xsuite::misc::State::Unavailable;
    // What can't be read is not changed
    else if (status && registered) tool.operations = {xsuite::misc::Operation::Update, xsuite::misc::Operation::Remove};
    else if (status) tool.operations = {xsuite::misc::Operation::Install};
    overview.rows.push_back(std::move(tool));

    for (const Server& server: servers_of(status)) {
        xsuite::misc::Row row{xsuite::misc::Tool::CodeMode, "servers", server.name,
            server.hidden ? xsuite::misc::State::Hidden : xsuite::misc::State::Direct,
            server.client + (server.disabled ? ", disabled" : ""), {}};
        // A server declared for code mode alone, or for one project, is not moved
        if (usable(server.name) && movable(server.client))
            row.operations = {server.hidden ? xsuite::misc::Operation::Show : xsuite::misc::Operation::Hide};
        overview.rows.push_back(std::move(row));
    }
    if (status && registered) add_gain(overview, *status);
}

xsuite::misc::Overview xsuite::misc::CodeMode::overview(void) const
{
    xsuite::misc::Overview overview;

    if (this->python_().empty()) overview.notes.push_back({"misc.missing.program", "python3"});
    if (!this->script_()) overview.notes.push_back({"misc.missing.codemode", "ai-utils"});
    this->rows_(overview, this->status_(overview.notes));
    return overview;
}

xsuite::misc::Change xsuite::misc::CodeMode::change(const xsuite::misc::Request& request) const
{
    xsuite::misc::Overview overview;
    const std::optional<x::app::Value> status = this->status_(overview.notes);
    std::map<std::string, std::string> clients; // of every server
    std::vector<std::string> given; // the hidden ones which have somewhere to go back to
    bool none = true; // no server is behind code mode
    xsuite::misc::Change change;
    std::vector<std::string> names;

    this->rows_(overview, status);
    xsuite::misc::require_allowed(request, overview.rows);
    change.request = request;
    change.files = {this->_places.claudeJson, this->_places.claude / "settings.json", this->_places.codeMode / "servers.json",
        this->_places.desktop};
    for (const std::string& name: request.names)
        if (!name.empty()) names.push_back(name);
    for (const Server& server: servers_of(status)) {
        clients[server.name] = server.client;
        none = none && !server.hidden;
        if (server.hidden && usable(server.name) && movable(server.client)) given.push_back(server.name);
    }

    switch (request.operation) {
        case xsuite::misc::Operation::Install:
            change.plan.actions = {this->command_({"setup", "--scope", "user"})};
            change.undo = {this->command_({"uninstall", "--scope", "user"})};
            break;
        case xsuite::misc::Operation::Update:
            change.plan.actions = {this->command_({"update"})};
            change.plan.notes.push_back({"misc.note.noundo", "code-mode"});
            break;
        case xsuite::misc::Operation::Remove:
            change.plan.actions = {this->command_({"uninstall", "--scope", "user"})};
            change.undo = {this->hide_(given, clients)};
            break;
        case xsuite::misc::Operation::Hide:
            change.plan.actions = {this->hide_(names, clients)};
            // Set up only for this: it goes away with the undo
            change.undo = {!this->registered_() && none ? this->command_({"uninstall", "--scope", "user"}) : this->show_(names)};
            break;
        case xsuite::misc::Operation::Show:
            change.plan.actions = {this->show_(names)};
            change.undo = {this->hide_(names, clients)};
            break;
        default: break;
    }
    // What its setup says it would write
    if (request.operation == xsuite::misc::Operation::Install || request.operation == xsuite::misc::Operation::Hide) {
        xsuite::source::Action dry = change.plan.actions.front();

        dry.command.emplace_back("--dry-run");
        const x::app::CommandResult result = this->_runner(dry.command.front(), {dry.command.begin() + 1, dry.command.end()});
        const std::vector<std::string> secrets = xsuite::misc::mcp_secrets(this->_places);

        for (const std::string& line: xsuite::misc::text_lines(result.output))
            change.lines.push_back(xsuite::misc::scrubbed(line, secrets));
        if (result.code != 0)
            throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument,
                "codemode setup --dry-run failed (exit " + std::to_string(result.code) + ")");
    }
    return change;
}

std::string xsuite::misc::CodeMode::left(const xsuite::misc::Request& request) const
{
    const bool hide = request.operation == xsuite::misc::Operation::Hide;

    if (!hide && request.operation != xsuite::misc::Operation::Show) return "";
    std::vector<xsuite::install::Note> notes;
    const std::optional<x::app::Value> status = this->status_(notes);
    std::vector<std::string> wrong;

    if (!status) return ""; // nothing to compare with
    const std::vector<Server> servers = servers_of(status);
    for (const std::string& name: request.names) {
        const bool hidden = std::any_of(servers.begin(), servers.end(),
            [&name](const Server& server) {return server.name == name && server.hidden;});
        if (hidden != hide) wrong.push_back(name);
    }
    return joined(wrong);
}
