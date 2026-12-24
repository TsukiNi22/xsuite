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
#include <system_error>
#include <filesystem>
#include <optional>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <format>
#include <string>
#include <vector>
#include <map>

static constexpr const char* SELF = "codemode"; // its own server
static constexpr const char* CLAUDE_CODE = "claude-code user"; // the clients, as code mode writes them
static constexpr const char* DESKTOP = "claude-desktop";
static constexpr std::size_t SERVERS_SHOWN = 5; // of the gain
// Code mode gives back every server, or none: its own function gives back the chosen ones
static constexpr const char* RESTORE = "import sys; sys.path.insert(0, sys.argv[1]); from cm import setup; report = []; "
    "setup.restore_servers(sys.argv[3:], sys.argv[2], report); print('\\n'.join(report))";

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

static void add_servers(const std::filesystem::path& file, const std::string& client, std::map<std::string, std::string>& into)
{
    const x::app::Value data = xsuite::misc::read_json(file);

    if (!data.is_object() || !data.contains("mcpServers") || !data["mcpServers"].is_object()) return;
    for (const auto &[name, config]: data["mcpServers"].items()) {
        (void)config; // never read
        if (name != SELF) (void)into.emplace(name, client);
    }
}

// The numbers of one slice of the statistics: "1234 tok, 45.0 %, 12 calls"
static std::string figures(const x::app::Value& slice)
{
    if (!slice.is_object()) return "";
    const std::int64_t saved = slice.value("saved", std::int64_t{0});
    const std::int64_t calls = slice.value("all_calls", std::int64_t{0});

    return std::format("{} tok, {:.1f} %, {} calls", saved, slice.value("share", 0.0), calls);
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

std::map<std::string, std::string> xsuite::misc::CodeMode::direct_(void) const
{
    std::map<std::string, std::string> servers;

    // A name declared in both is the one of Claude Code
    add_servers(this->_places.claudeJson, CLAUDE_CODE, servers);
    add_servers(this->_places.desktop, DESKTOP, servers);
    return servers;
}

std::map<std::string, std::string> xsuite::misc::CodeMode::hidden_(void) const
{
    const x::app::Value moved = xsuite::misc::read_json(this->_places.codeMode / "servers.json");
    std::map<std::string, std::string> servers;

    if (!moved.is_object()) return servers;
    for (const auto &[name, server]: moved.items())
        servers[name] = server.is_object() && server.contains("origin") && server["origin"].is_string()
            ? server["origin"].get<std::string>() : "";
    return servers;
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
    const std::optional<std::filesystem::path> script = this->script_();
    xsuite::source::Action action{{this->python_(), "-I", "-c", RESTORE,
        script ? script->parent_path().string() : "", this->_places.home.string()}};

    action.command.insert(action.command.end(), names.begin(), names.end());
    return action;
}

void xsuite::misc::CodeMode::gain_(xsuite::misc::Overview& overview) const
{
    const xsuite::source::Action stats = this->command_({"stats", "--all", "--format", "json"});
    const x::app::CommandResult result = this->_runner(stats.command.front(), {stats.command.begin() + 1, stats.command.end()});
    const x::app::Value data = x::app::Value::parse(result.output, nullptr, false);

    if (result.code != 0 || !data.is_object() || !data.contains("total")) {
        overview.notes.push_back({"misc.note.failed", "codemode stats"});
        return;
    }
    overview.rows.push_back({xsuite::misc::Tool::CodeMode, "gain", "total", xsuite::misc::State::Info, figures(data["total"]), {}});
    if (!data.contains("by") || !data["by"].is_object() || !data["by"].contains("server")) return;
    std::size_t shown = 0;

    for (const x::app::Value& server: data["by"]["server"]) {
        if (shown++ == SERVERS_SHOWN) break;
        if (!server.is_object() || !server.contains("name") || !server["name"].is_string()) continue;
        overview.rows.push_back({xsuite::misc::Tool::CodeMode, "gain", server["name"].get<std::string>(),
            xsuite::misc::State::Info, figures(server), {}});
    }
}

xsuite::misc::Overview xsuite::misc::CodeMode::overview(void) const
{
    xsuite::misc::Overview overview;
    const bool registered = this->registered_();
    const bool ready = this->script_() && !this->python_().empty();
    xsuite::misc::Row tool{xsuite::misc::Tool::CodeMode, "tool", "",
        registered ? xsuite::misc::State::Installed : xsuite::misc::State::Missing, "", {}};

    if (this->python_().empty()) overview.notes.push_back({"misc.missing.program", "python3"});
    if (!this->script_()) overview.notes.push_back({"misc.missing.codemode", "ai-utils"});
    if (ready && registered) tool.operations = {xsuite::misc::Operation::Update, xsuite::misc::Operation::Remove};
    else if (ready) tool.operations = {xsuite::misc::Operation::Install};
    else tool.state = xsuite::misc::State::Unavailable;
    overview.rows.push_back(std::move(tool));

    for (const auto &[name, client]: this->direct_()) {
        xsuite::misc::Row row{xsuite::misc::Tool::CodeMode, "servers", name, xsuite::misc::State::Direct, client, {}};
        if (ready && usable(name)) row.operations = {xsuite::misc::Operation::Hide};
        overview.rows.push_back(std::move(row));
    }
    for (const auto &[name, client]: this->hidden_()) {
        xsuite::misc::Row row{xsuite::misc::Tool::CodeMode, "servers", name, xsuite::misc::State::Hidden, client, {}};
        // A server declared for code mode alone has nowhere to go back to
        if (ready && usable(name) && (client == CLAUDE_CODE || client == DESKTOP)) row.operations = {xsuite::misc::Operation::Show};
        overview.rows.push_back(std::move(row));
    }
    if (ready && registered) this->gain_(overview);
    return overview;
}

xsuite::misc::Change xsuite::misc::CodeMode::change(const xsuite::misc::Request& request) const
{
    const std::map<std::string, std::string> hidden = this->hidden_();
    const std::map<std::string, std::string> direct = this->direct_();
    xsuite::misc::Change change;
    std::vector<std::string> names;

    xsuite::misc::require_allowed(request, this->overview().rows);
    change.request = request;
    change.files = {this->_places.claudeJson, this->_places.claude / "settings.json", this->_places.codeMode / "servers.json",
        this->_places.desktop};
    for (const std::string& name: request.names)
        if (!name.empty()) names.push_back(name);

    std::vector<std::string> given; // the hidden ones which have somewhere to go back to
    for (const auto &[name, client]: hidden)
        if (usable(name) && (client == CLAUDE_CODE || client == DESKTOP)) given.push_back(name);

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
            change.undo = {this->hide_(given, hidden)};
            break;
        case xsuite::misc::Operation::Hide:
            change.plan.actions = {this->hide_(names, direct)};
            // Set up only for this: it goes away with the undo
            change.undo = {!this->registered_() && hidden.empty() ? this->command_({"uninstall", "--scope", "user"}) : this->show_(names)};
            break;
        case xsuite::misc::Operation::Show:
            change.plan.actions = {this->show_(names)};
            change.undo = {this->hide_(names, hidden)};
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
    const std::map<std::string, std::string> hidden = this->hidden_();
    std::vector<std::string> wrong;

    for (const std::string& name: request.names)
        if (hidden.contains(name) != hide) wrong.push_back(name);
    return joined(wrong);
}
