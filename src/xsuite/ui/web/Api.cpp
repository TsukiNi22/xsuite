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
##  @file Api.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/ui/panel/panel_text.hpp"
#include "xsuite/ui/runtime_text.hpp"
#include "xsuite/ui/present.hpp"
#include "xsuite/ui/web/Api.hpp"
#include <x/web/assets/serve.hpp>
#include <optional>
#include <charconv>
#include <cstdint>
#include <utility>
#include <string>
#include <vector>
#include <map>

static const char* tone_word(const x::design::Tone tone)
{
    switch (tone) {
        case x::design::Tone::Ok: return "ok";
        case x::design::Tone::Warn: return "warn";
        case x::design::Tone::Danger: return "danger";
        default: return "";
    }
}

static std::optional<xsuite::panel::Request> request_named(const std::string& name)
{
    static const std::map<std::string, xsuite::panel::Request> names = {
        {"install", xsuite::panel::Request::Install},
        {"build", xsuite::panel::Request::Build},
        {"update", xsuite::panel::Request::Update},
        {"update-all", xsuite::panel::Request::UpdateAll},
        {"remove", xsuite::panel::Request::Remove},
        {"rollback", xsuite::panel::Request::Rollback},
    };
    const std::map<std::string, xsuite::panel::Request>::const_iterator request = names.find(name);

    if (request == names.end()) return std::nullopt;
    return request->second;
}

static std::uint64_t number_of(const std::string& text)
{
    std::uint64_t number = 0;
    const std::from_chars_result result = std::from_chars(text.data(), text.data() + text.size(), number);

    return result.ec == std::errc() && result.ptr == text.data() + text.size() ? number : 0;
}

_cold xsuite::web::Api::Api(xsuite::panel::Panel& panel, x::net::Access& access, const x::web::Assets& assets, std::string theme)
: _panel{panel}, _access{access}, _assets{assets}, _theme{std::move(theme)}
{
    /* Nothing */
}

x::app::Value xsuite::web::Api::apps_(const xsuite::panel::State& state) const
{
    const x::design::Texts& texts = this->_panel.texts();
    x::app::Value apps = x::app::Value::array();

    for (const xsuite::status::AppView& view: state.views) {
        const std::map<std::string, xsuite::status::Runtime>::const_iterator found = state.runtimes.find(view.entry.manifest.name);
        const xsuite::status::Runtime* runtime = found == state.runtimes.end() ? nullptr : &found->second;
        x::app::Value app = xsuite::ui::view_json(view);

        app["stateText"] = xsuite::ui::state_text(view.state, texts);
        app["tone"] = tone_word(xsuite::ui::state_tone(view.state));
        app["versionText"] = xsuite::ui::version_text(view);
        app["details"] = xsuite::panel::card_lines(view, runtime, texts);
        if (const std::map<std::string, std::string>::const_iterator policy = state.policies.find(view.entry.manifest.name);
            policy != state.policies.end()) app["policy"] = policy->second;
        if (runtime) {
            app["runtime"] = xsuite::ui::runtime_json(*runtime);
            app["serviceText"] = xsuite::ui::service_text(*runtime, texts);
        }
        apps.push_back(std::move(app));
    }
    return apps;
}

x::app::Value xsuite::web::Api::stateJson(const std::string& since) const
{
    const std::uint64_t version = this->_panel.version(); // before the state: a change in between is asked again

    if (number_of(since) == version) return {{"version", version}, {"unchanged", true}};

    const xsuite::panel::State state = this->_panel.state();
    x::app::Value labels = x::app::Value::object();
    x::app::Value value = {
        {"version", version},
        {"language", std::string(x::design::language_code(this->_panel.texts().language()))},
        {"theme", this->_theme},
        {"task", state.task},
        {"stale", state.stale},
        {"problems", state.problems},
        {"log", state.log},
        {"apps", this->apps_(state)},
    };

    for (const std::string& key: xsuite::panel::panel_text_keys())
        labels[key.substr(key.find('.') + 1)] = this->_panel.texts().get(key);
    value["labels"] = std::move(labels);
    if (state.succeeded) value["succeeded"] = *state.succeeded;
    return value;
}

x::net::Response xsuite::web::Api::enter_(const std::string& ticket)
{
    const std::optional<std::string> session = this->_access.redeem(ticket);

    if (!session) return x::net::Response::text(403, "This link was already used or is too old: run 'xsuite --web' again\n");

    x::net::Response response = x::net::Response::text(303, "");

    response.headers = {{"Location", "/"}, {"Set-Cookie", this->_access.setCookie(*session)}};
    return response;
}

x::net::Response xsuite::web::Api::change_(const x::net::Request& request)
{
    const std::string app = request.parameter("app").value_or("");

    if (request.path == "/api/refresh") return x::net::Response::json({{"ok", this->_panel.refresh()}});
    if (request.path == "/api/propose") {
        const std::optional<xsuite::panel::Request> asked = request_named(request.parameter("request").value_or(""));

        if (!asked) return x::net::Response::error(400);

        const xsuite::panel::Proposal proposal = this->_panel.propose(*asked, app);

        return x::net::Response::json({{"id", proposal.id}, {"title", proposal.title}, {"lines", proposal.lines}});
    }
    if (request.path == "/api/policy") {
        const xsuite::panel::Proposal proposal = this->_panel.proposePolicy(app, request.parameter("policy").value_or(""));

        return x::net::Response::json({{"id", proposal.id}, {"title", proposal.title}, {"lines", proposal.lines}});
    }
    if (request.path == "/api/accept")
        return x::net::Response::json({{"ok", this->_panel.accept(number_of(request.parameter("id").value_or("")))}});
    if (request.path == "/api/discard") {
        this->_panel.discard();
        return x::net::Response::json({{"ok", true}});
    }
    if (request.path == "/api/follow") {
        const std::string channel = request.parameter("channel").value_or("");

        if (channel != "stable" && channel != "pre") return x::net::Response::error(400);
        return x::net::Response::json({{"message",
            this->_panel.follow(app, channel == "pre" ? xsuite::catalog::Channel::Pre : xsuite::catalog::Channel::Stable)}});
    }
    if (request.path == "/api/launch") return x::net::Response::json({{"message", this->_panel.launch(app)}});
    return x::net::Response::error(404);
}

x::net::Response xsuite::web::Api::handle(const x::net::Request& request)
{
    // A page of another site which points its name at the loopback address is refused
    if (!this->_access.hostAllowed(request.header("host"))) return x::net::Response::error(403);
    if (request.method == "GET" && request.path == "/") {
        if (const std::optional<std::string> ticket = request.parameter("ticket")) return this->enter_(*ticket);
    }
    if (!request.path.starts_with("/api/")) return x::web::respond(this->_assets, request);
    if (!this->_access.allows(request)) return x::net::Response::error(403);
    if (request.path == "/api/state") {
        if (request.method != "GET") return x::net::Response::error(405);
        return x::net::Response::json(this->stateJson(request.parameter("since").value_or("")));
    }
    if (request.method != "POST") return x::net::Response::error(405);
    return this->change_(request);
}
