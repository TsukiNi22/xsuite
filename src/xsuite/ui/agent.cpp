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
##  @file agent.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsuite/core/policy/AgentState.hpp"
#include "xsuite/core/install/executor.hpp"
#include "xsuite/core/policy/policy.hpp"
#include "xsuite/platform/platform.hpp"
#include "xsuite/platform/desktop.hpp"
#include "xsuite/ui/plan_text.hpp"
#include "xsuite/ui/agent.hpp"
#include <x/app/service/InstanceLock.hpp>
#include <x/app/paths/Paths.hpp>
#include <system_error>
#include <filesystem>
#include <optional>
#include <chrono>
#include <thread>
#include <string>
#include <vector>

// Between two rounds of the watching service
static constexpr std::chrono::minutes WATCH_PERIOD{15};

// The policies of the installed applications, `app` having `policy`
static xsuite::policy::Timing timing_with(xsuite::ui::Context& context, const std::string& app,
    const xsuite::policy::Policy& policy)
{
    std::vector<xsuite::policy::Policy> policies;

    for (const xsuite::status::AppView& view: context.hub().views()) {
        if (!view.installed) continue;

        const std::string& name = view.entry.manifest.name;
        policies.push_back(name == app ? policy : context.settings().policy(name));
    }
    return xsuite::policy::needed_timing(policies, context.settings().refreshHours());
}

// Why the application couldn't be updated without anyone there, empty when it was
static std::string update_unattended(xsuite::ui::Context& context, const xsuite::status::AppView& view,
    std::ostream& out)
{
    const x::app::OutputLine line = [&out](const std::string_view text) {out << "  | " << text << std::endl;};

    try {
        const xsuite::install::Plan plan = context.planner().update(view);
        const xsuite::install::Outcome outcome =
            context.installer().apply(plan, xsuite::install::unattended_executor(), line);

        if (outcome.ok) return "";
        return outcome.message.empty() ? "the update failed" : outcome.message;
    } catch (const utils::exception::IException& e) {
        return e.info();
    }
}

xsuite::policy::Policy xsuite::ui::asked_policy(xsuite::ui::Context& context, const std::string& app,
    const std::string& text)
{
    const std::optional<xsuite::policy::Policy> policy = xsuite::policy::parse_policy(text, context.settings().policy(app));

    if (!policy)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument,
            "'" + text + "' is not manual, notify, scheduled [mon] HH:MM, triggered nor automatic");
    return *policy;
}

std::vector<std::string> xsuite::ui::policy_proposal(xsuite::ui::Context& context, const std::string& app,
    const xsuite::policy::Policy& policy, const x::design::Texts& texts)
{
    const xsuite::platform::Scheduler scheduler{x::app::executable_path()};
    const std::vector<std::string> runs = scheduler.preview(timing_with(context, app, policy));
    std::vector<std::string> lines = {
        texts.get("policy.new", {{"name", app}, {"value", xsuite::policy::policy_text(policy)}}),
        texts.get(runs.empty() ? "policy.nothing" : "policy.runs")
    };
    const bool updates = policy.mode != xsuite::policy::Mode::Manual && policy.mode != xsuite::policy::Mode::Notify;

    for (const std::string& line: runs)
        lines.push_back("  " + line);
    if (updates && xsuite::policy::is_handed_over(app)) lines.push_back(texts.get("policy.handed", {{"name", app}}));
    else if (updates && !context.packages().fromAssets()) lines.push_back(texts.get("policy.sudo"));
    return lines;
}

void xsuite::ui::set_policy(xsuite::ui::Context& context, const std::string& app, const xsuite::policy::Policy& policy)
{
    const std::optional<xsuite::status::AppView> view = context.hub().view(app);

    // The settings of an invalid file are not written over
    if (!context.problems().empty())
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, context.problems().front());
    if (!view || (!view->installed && policy.mode != xsuite::policy::Mode::Manual))
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, app + " is not installed");

    const xsuite::policy::Timing timing = timing_with(context, app, policy);
    const xsuite::platform::Scheduler scheduler{x::app::executable_path()};
    xsuite::policy::AgentState state{context.paths().data() / "agent.json"};
    xsuite::policy::Memory memory = state.get(app);

    // The computer first: a refusal leaves the policy as it was
    scheduler.apply(timing);
    context.settings().setPolicy(app, policy);
    context.settings().save();
    // The next chosen time updates, not the ones already past
    if (policy.mode == xsuite::policy::Mode::Scheduled) memory.run = xsuite::policy::local_now();
    else memory.run = std::nullopt;
    memory.notified.clear();
    memory.failed.clear();
    state.set(app, memory);
}

std::string xsuite::ui::report_text(const xsuite::policy::Report& report, const x::design::Texts& texts)
{
    const x::design::Values values = {{"name", report.app}, {"value", report.version}, {"reason", report.detail}};

    if (report.news == xsuite::policy::News::Updated) return texts.get("agent.updated", values);
    if (report.news == xsuite::policy::News::Failed) return texts.get("agent.failed", values);
    return texts.get("agent.available", values);
}

bool xsuite::ui::run_agent(xsuite::ui::Context& context, const xsuite::ui::Rounds rounds, std::ostream& out,
    std::ostream& err)
{
    std::error_code error;

    std::filesystem::create_directories(context.paths().data(), error); // the lock says what fails

    x::app::InstanceLock lock(context.paths().data() / "agent.lock");

    // Two rounds would install at the same time
    if (!lock.tryLock()) {
        out << "Another round is running." << std::endl;
        return true;
    }
    for (const std::string& problem: context.problems())
        err << "xsuite: " << problem << std::endl;
    for (const std::string& problem: context.hub().refresh())
        err << "xsuite: " << problem << std::endl;
    // Nothing is installed from a catalog past its date
    if (context.hub().catalog().empty || context.hub().catalog().expired) {
        err << "xsuite: no catalog up to date, nothing done" << std::endl;
        return false;
    }

    const xsuite::policy::Hooks hooks = {
        [&context](const std::string& name) {return context.settings().policy(name);},
        [&context](const xsuite::status::AppView& view) {return context.planner().wantsUpdate(view);},
        [&context, &out](const xsuite::status::AppView& view) {return update_unattended(context, view, out);}
    };
    xsuite::policy::AgentState state{context.paths().data() / "agent.json"};
    x::design::Texts texts(x::design::resolve_language(context.settings().language()));
    bool ok = true;

    xsuite::ui::add_plan_texts(texts);
    for (const bool watching: {false, true}) {
        if (rounds == (watching ? xsuite::ui::Rounds::Periodic : xsuite::ui::Rounds::Watching)) continue;
        for (const xsuite::policy::Report& report: xsuite::policy::run_round(context.hub().views(), hooks, state,
                xsuite::policy::local_now(), watching)) {
            const std::string text = xsuite::ui::report_text(report, texts);

            out << text << std::endl;
            // Without a session the line of the journal is all there is
            if (!xsuite::platform::notify("xsuite", text)) out << "(no notification could be shown)" << std::endl;
            ok = ok && report.news != xsuite::policy::News::Failed;
        }
    }
    return ok;
}

// Whether an installed application is still to be watched
static bool still_watching(xsuite::ui::Context& context)
{
    for (const xsuite::status::AppView& view: context.hub().views())
        if (view.installed
            && context.settings().policy(view.entry.manifest.name).mode == xsuite::policy::Mode::Automatic) return true;
    return false;
}

int xsuite::ui::watch_agent(const std::filesystem::path& data, std::ostream& out, std::ostream& err)
{
    std::error_code error;

    std::filesystem::create_directories(data, error); // the lock says what fails

    x::app::InstanceLock lock(data / "watch.lock");

    if (!lock.tryLock()) {
        out << "Already watching." << std::endl;
        return OK;
    }
    while (true) {
        // A new context each time: the settings and the catalog may have changed
        xsuite::ui::Context context;

        (void)xsuite::ui::run_agent(context, xsuite::ui::Rounds::Watching, out, err);
        // Nothing left to watch
        if (!still_watching(context)) break;
        std::this_thread::sleep_for(WATCH_PERIOD);
    }
    return OK;
}
