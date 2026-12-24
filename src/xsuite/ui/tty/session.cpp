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
##  @file session.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/core/install/launch.hpp"
#include "xsuite/core/policy/policy.hpp"
#include "xsuite/ui/tty/session.hpp"
#include "xsuite/ui/tty/TtyApp.hpp"
#include "xsuite/ui/misc_text.hpp"
#include "xsuite/ui/plan_text.hpp"
#include "xsuite/ui/changes.hpp"
#include "xsuite/ui/agent.hpp"
#include <x/term/tui/terminal/ITerminal.hpp>
#include <x/app/privilege/Privilege.hpp>
#include <x/app/process/Command.hpp>
#include <x/term/tui/Loop.hpp>
#include <functional>
#include <algorithm>
#include <iostream>
#include <optional>
#include <utility>
#include <thread>
#include <atomic>
#include <chrono>
#include <string>
#include <vector>
#include <mutex>
#include <map>

static constexpr std::chrono::milliseconds TICK{200}; // how often a finished work is looked at

// What leaves the interface: the accepted plans, or a program to run in the terminal
struct Pending {
    std::vector<xsuite::install::Plan> plans; // asked about
    std::optional<xsuite::install::LaunchCommand> command;
    std::optional<std::pair<std::string, xsuite::policy::Policy>> policy; // asked about: application, policy
    std::optional<xsuite::misc::Change> misc; // asked about: a change of a tool
    bool accepted = false; // what was asked about is to be run
};

// What a work in the background (catalog, tools) gives back to the loop
struct Fetched {
    std::vector<xsuite::status::AppView> views;
    std::vector<std::string> problems;
    std::map<std::string, xsuite::status::Runtime> runtimes;
    std::map<std::string, std::string> policies;
    std::optional<xsuite::misc::Overview> misc; // only the tools were asked
};

// What runs of each installed application
static std::map<std::string, xsuite::status::Runtime> runtimes_of(const xsuite::ui::Context& context,
    const std::vector<xsuite::status::AppView>& views)
{
    std::map<std::string, xsuite::status::Runtime> runtimes;

    for (const xsuite::status::AppView& view: views) {
        if (view.installed) runtimes[view.entry.manifest.name] = context.runtime(view);
    }
    return runtimes;
}

// The policy of each installed application
static std::map<std::string, std::string> policies_of(xsuite::ui::Context& context,
    const std::vector<xsuite::status::AppView>& views)
{
    std::map<std::string, std::string> policies;

    for (const xsuite::status::AppView& view: views) {
        if (view.installed)
            policies[view.entry.manifest.name] =
                xsuite::policy::policy_text(context.settings().policy(view.entry.manifest.name));
    }
    return policies;
}

static std::vector<std::string> problems_of(xsuite::ui::Context& context, std::vector<std::string> fetch)
{
    std::vector<std::string> problems = context.problems();

    problems.insert(problems.end(), fetch.begin(), fetch.end());
    problems.insert(problems.end(), context.hub().catalog().problems.begin(), context.hub().catalog().problems.end());
    return problems;
}

_cold static void save_theme(xsuite::ui::Context& context, const bool light)
{
    // The settings of an invalid file are not written over
    if (!context.problems().empty()) return;
    try {
        context.settings().setTheme(light ? "light" : "dark");
        context.settings().save();
    } catch (const utils::exception::IException& e) {
        std::cerr << "xsuite: theme not saved: " << e.info() << std::endl;
    }
}

static std::vector<xsuite::install::Plan> plans_of(xsuite::ui::Context& context, const xsuite::tty::Action action,
    const xsuite::status::AppView* view, std::vector<std::string>& problems)
{
    if (action == xsuite::tty::Action::UpdateAll) return xsuite::ui::update_plans(context, problems);
    if (view == nullptr) return {};
    if (action == xsuite::tty::Action::Install) return {context.planner().install(*view, false)};
    if (action == xsuite::tty::Action::Build) return {context.planner().install(*view, true)};
    if (action == xsuite::tty::Action::Update) return {context.planner().update(*view)};
    if (action == xsuite::tty::Action::Remove) return {context.planner().remove(*view)};
    return {context.planner().rollback(*view)};
}

// The applications as the computer has them now
static void show(xsuite::ui::Context& context, xsuite::tty::TtyApp& app, std::vector<std::string> problems)
{
    std::vector<xsuite::status::AppView> views = context.hub().views();
    std::map<std::string, xsuite::status::Runtime> runtimes = runtimes_of(context, views);

    std::map<std::string, std::string> policies = policies_of(context, views);

    app.update(std::move(views), std::move(problems), std::move(runtimes), std::move(policies));
}

// The catalog fetched again, with what it changes of the applications; a failure is a problem to show
static Fetched fetch_catalog(xsuite::ui::Context& context)
{
    Fetched result;

    try {
        std::vector<std::string> problems = context.hub().refresh();

        result.views = context.hub().views();
        result.problems = problems_of(context, std::move(problems));
        result.runtimes = runtimes_of(context, result.views);
        result.policies = policies_of(context, result.views);
    } catch (const utils::exception::IException& e) {
        result = {{}, {e.info()}, {}, {}, std::nullopt};
    } catch (const std::exception& e) {
        result = {{}, {e.what()}, {}, {}, std::nullopt};
    }
    return result;
}

// What the tools of Miscellaneous answer; a failure is a note to show
static Fetched fetch_tools(xsuite::ui::Context& context)
{
    Fetched result;

    try {
        result.misc = context.misc().overview();
    } catch (const utils::exception::IException& e) {
        result.misc = xsuite::misc::Overview{{}, {{"misc.note.failed", e.info()}}};
    } catch (const std::exception& e) {
        result.misc = xsuite::misc::Overview{{}, {{"misc.note.failed", e.what()}}};
    }
    return result;
}

// Gives to the interface what a finished work brought
static void take(xsuite::tty::TtyApp& app, std::mutex& lock, std::optional<Fetched>& fetched, std::atomic<bool>& busy)
{
    const std::lock_guard<std::mutex> guard(lock);

    if (!fetched) return;
    // A failed fetch keeps what is shown
    if (!fetched->views.empty())
        app.update(std::move(fetched->views), std::move(fetched->problems), std::move(fetched->runtimes),
            std::move(fetched->policies));
    if (fetched->misc) app.updateMisc(std::move(*fetched->misc));
    app.setRefreshing(false);
    fetched.reset();
    busy = false;
}

// Asks about the typed policy of the selected one
static void propose_policy(xsuite::ui::Context& context, xsuite::tty::TtyApp& app, Pending& pending)
{
    if (app.selected() == nullptr) return;

    const std::string name = app.selected()->entry.manifest.name;
    const xsuite::policy::Policy policy = xsuite::ui::asked_policy(context, name, app.typed());

    pending.policy = {name, policy};
    app.ask(app.texts().get("change.title"), xsuite::ui::policy_proposal(context, name, policy, app.texts()));
}

// The accepted policy: nothing to show outside of the interface
static void keep_policy(xsuite::ui::Context& context, xsuite::tty::TtyApp& app, Pending& pending)
{
    try {
        xsuite::ui::set_policy(context, pending.policy->first, pending.policy->second);
        show(context, app, problems_of(context, {}));
    } catch (const utils::exception::IException& e) {
        app.notice(app.texts().get("change.impossible"), {e.info()});
    }
    pending = {};
}

// Asks about a change, the commands shown
static void propose(xsuite::ui::Context& context, xsuite::tty::TtyApp& app, const xsuite::tty::Action action, Pending& pending)
{
    const x::design::Texts& texts = app.texts();
    const std::optional<x::app::Elevation> elevation = x::app::find_elevation();
    std::vector<std::string> problems;
    std::vector<std::string> lines;

    pending.plans = plans_of(context, action, app.selected(), problems);
    if (pending.plans.empty()) {
        if (action == xsuite::tty::Action::UpdateAll) app.notice(texts.get("change.nothing"), problems);
        return;
    }
    // Nothing is installed from a catalog past its date, the files of a bundle apart
    if (context.hub().catalog().expired && action != xsuite::tty::Action::Remove && action != xsuite::tty::Action::Rollback
        && !std::ranges::all_of(pending.plans, [](const xsuite::install::Plan& plan) {return plan.offline;})) {
        pending.plans.clear();
        app.notice(texts.get("change.impossible"), {texts.get("change.expired")});
        return;
    }
    lines = xsuite::ui::proposal_lines(pending.plans, elevation, texts);
    lines.insert(lines.end(), problems.begin(), problems.end());
    if (xsuite::ui::needs_root(pending.plans) && !elevation) app.notice(texts.get("change.impossible"), lines);
    else app.ask(texts.get("change.title"), lines);
}

// Asks about the change asked on a line of a tool, what it writes and runs shown
static void propose_misc(xsuite::ui::Context& context, xsuite::tty::TtyApp& app, Pending& pending)
{
    const x::design::Texts& texts = app.texts();
    const std::optional<x::app::Elevation> elevation = x::app::find_elevation();
    xsuite::misc::Change change = context.misc().change(app.request());
    const std::vector<std::string> lines = xsuite::ui::change_lines(change, elevation, texts);

    if (xsuite::ui::needs_root(change) && !elevation) {
        app.notice(texts.get("change.impossible"), lines);
        return;
    }
    app.ask(xsuite::ui::change_title(change, texts), lines);
    pending.misc = std::move(change);
}

static void toggle_channel(xsuite::ui::Context& context, xsuite::tty::TtyApp& app)
{
    const xsuite::status::AppView* view = app.selected();

    if (view == nullptr) return;

    const bool pre = view->channel != xsuite::catalog::Channel::Pre;
    const std::string name = view->entry.manifest.name;

    xsuite::ui::follow_channel(context, *view, pre ? xsuite::catalog::Channel::Pre : xsuite::catalog::Channel::Stable);
    show(context, app, problems_of(context, {}));
    app.notice(name, {app.texts().get("change.channel", {{"name", name}, {"channel", pre ? "pre" : "stable"}})});
}

// Everything a key asks on the applications; a refusal is shown with its reason
static void change(xsuite::ui::Context& context, xsuite::tty::TtyApp& app, const xsuite::tty::Action action, Pending& pending)
{
    const x::design::Texts& texts = app.texts();

    try {
        if (action == xsuite::tty::Action::Channel) toggle_channel(context, app);
        else if (action == xsuite::tty::Action::Policy) propose_policy(context, app, pending);
        else if (action == xsuite::tty::Action::Misc) propose_misc(context, app, pending);
        else if (action == xsuite::tty::Action::Launch) {
            if (app.selected() != nullptr) pending.command = xsuite::install::launch_command(*app.selected(), context.paths().data());
        } else propose(context, app, action, pending);
    } catch (const utils::exception::IException& e) {
        app.notice(texts.get("change.impossible"), {e.info()});
    }
}

// In the normal terminal, the interface left
static void run_pending(xsuite::ui::Context& context, const x::design::Texts& texts, const Pending& pending)
{
    std::string line;

    try {
        if (pending.command) {
            if (x::app::run_attached(pending.command->program, pending.command->arguments) == OK) return;
        } else if (pending.misc)
            (void)xsuite::ui::apply_misc(context, *pending.misc, x::app::find_elevation(), texts, std::cout, std::cerr);
        else
            (void)xsuite::ui::apply_plans(context, pending.plans, x::app::find_elevation(), texts, std::cout, std::cerr);
    } catch (const utils::exception::IException& e) {
        std::cerr << "xsuite: " << e.info() << std::endl;
    }
    std::cout << texts.get("change.done") << std::endl;
    (void)std::getline(std::cin, line);
}

int xsuite::tty::run_session(xsuite::ui::Context& context)
{
    const std::unique_ptr<x::term::ITerminal> terminal = x::term::make_terminal();
    const x::term::Capabilities capabilities = x::term::detect_capabilities("XSUITE_TTY");
    x::term::Loop loop(*terminal, capabilities);
    xsuite::tty::TtyApp app(x::design::resolve_language(context.settings().language()), capabilities,
        context.settings().theme() == "light");

    std::mutex lock;
    std::optional<Fetched> fetched; // guarded by lock
    std::atomic<bool> busy = false; // the hub is used by the fetch
    std::jthread worker;

    show(context, app, problems_of(context, {}));

    // The hub is not thread safe: the loop only shows copies while the fetch runs
    const std::function<void(void)> fetch = [&context, &app, &lock, &fetched, &busy, &worker](void) {
        if (busy.exchange(true)) return;
        app.setRefreshing(true);
        worker = std::jthread([&context, &lock, &fetched](void) {
            Fetched result = fetch_catalog(context);
            const std::lock_guard<std::mutex> guard(lock);
            fetched = std::move(result);
        });
    };
    // The tools are slow to answer: asked once their tab is shown
    const std::function<void(void)> ask_tools = [&context, &app, &lock, &fetched, &busy, &worker](void) {
        if (!app.wantsMisc() || busy.exchange(true)) return;
        app.setMiscLoading();
        worker = std::jthread([&context, &lock, &fetched](void) {
            Fetched result = fetch_tools(context);
            const std::lock_guard<std::mutex> guard(lock);
            fetched = std::move(result);
        });
    };

    if (context.hub().stale()) fetch();
    loop.every(TICK, [&app, &lock, &fetched, &busy, &ask_tools](void) {
        take(app, lock, fetched, busy);
        ask_tools();
    });
    Pending pending;
    const x::term::Loop::Handle handle = [&context, &app, &loop, &fetch, &busy, &pending](const x::term::Event& event) {
        const xsuite::tty::Action action = app.handle(event);

        if (action == xsuite::tty::Action::Quit) loop.quit();
        else if (action == xsuite::tty::Action::Refresh) fetch();
        else if (action == xsuite::tty::Action::Apply && pending.policy) keep_policy(context, app, pending);
        else if (action == xsuite::tty::Action::Apply) {
            pending.accepted = true;
            loop.quit();
        } else if (action != xsuite::tty::Action::None && busy)
            app.notice(app.texts().get("change.impossible"), {app.texts().get("change.busy")});
        else if (action != xsuite::tty::Action::None) {
            pending = {};
            change(context, app, action, pending);
            if (pending.command) loop.quit();
        }
    };

    // Left to apply a change or to run a program, then shown again
    while (true) {
        loop.run(handle, [&app](x::term::Grid& grid) {return app.draw(grid);});
        // Quit, or the input closed
        if (!pending.accepted && !pending.command) break;
        run_pending(context, app.texts(), pending);
        if (pending.misc) app.staleMisc();
        pending = {};
        show(context, app, problems_of(context, {}));
    }

    if (worker.joinable()) {
        if (busy) std::cerr << "xsuite: waiting for the end of the catalog fetch or of the tools..." << std::endl;
        worker.join();
    }
    if (app.themeChanged()) save_theme(context, app.light());
    return OK;
}
