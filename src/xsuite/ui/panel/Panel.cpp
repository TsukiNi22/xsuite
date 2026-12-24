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
##  @file Panel.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/ui/panel/panel_text.hpp"
#include "xsuite/ui/runtime_text.hpp"
#include "xsuite/ui/panel/Panel.hpp"
#include "xsuite/ui/misc_text.hpp"
#include "xsuite/ui/plan_text.hpp"
#include "xsuite/ui/present.hpp"
#include <algorithm>
#include <exception>
#include <optional>
#include <utility>
#include <string>
#include <vector>
#include <map>

_cold xsuite::panel::Panel::Panel(xsuite::panel::IBackend& backend, const x::design::Language language)
: _backend{backend}, _texts{language}
{
    xsuite::ui::add_texts(this->_texts);
    xsuite::ui::add_runtime_texts(this->_texts);
    xsuite::ui::add_plan_texts(this->_texts);
    xsuite::ui::add_misc_texts(this->_texts);
    xsuite::panel::add_panel_texts(this->_texts);
    this->reload_({});
}

xsuite::panel::State xsuite::panel::Panel::state(void) const
{
    const std::lock_guard<std::mutex> guard(this->_lock);

    return this->_state;
}

bool xsuite::panel::Panel::start_(const std::string& task, std::function<void(void)> work)
{
    {
        const std::lock_guard<std::mutex> guard(this->_lock);
        if (!this->_state.task.empty()) return false;
        this->_state.task = task;
        ++this->_version;
    }
    // The thread of the last work is over, or about to be: the assignment waits for it
    this->_worker = std::jthread([this, work = std::move(work)](void) {
        try {
            work();
        } catch (const utils::exception::IException& e) {
            this->fail_(e.info());
        } catch (const std::exception& e) {
            this->fail_(e.what());
        }
        const std::lock_guard<std::mutex> guard(this->_lock);
        this->_state.task.clear();
        ++this->_version;
    });
    return true;
}

void xsuite::panel::Panel::fail_(const std::string& reason)
{
    const std::lock_guard<std::mutex> guard(this->_lock);

    this->_state.problems = {reason};
    if (this->_state.task == "apply") this->_state.succeeded = false;
    ++this->_version;
}

void xsuite::panel::Panel::line_(std::string line)
{
    const std::lock_guard<std::mutex> guard(this->_lock);

    this->_state.log.push_back(std::move(line));
    if (this->_state.log.size() > LOG_LINES) this->_state.log.erase(this->_state.log.begin());
    ++this->_version;
}

void xsuite::panel::Panel::reload_(std::vector<std::string> problems)
{
    std::vector<xsuite::status::AppView> views = this->_backend.views();
    std::map<std::string, xsuite::status::Runtime> runtimes;
    std::map<std::string, std::string> policies;
    std::vector<std::string> all = this->_backend.problems();

    for (const xsuite::status::AppView& view: views) {
        if (!view.installed) continue;
        runtimes[view.entry.manifest.name] = this->_backend.runtime(view);
        policies[view.entry.manifest.name] = this->_backend.policy(view.entry.manifest.name);
    }
    all.insert(all.end(), problems.begin(), problems.end());

    const bool stale = this->_backend.stale();
    const std::lock_guard<std::mutex> guard(this->_lock);

    this->_state.stale = stale;
    // A failed fetch keeps what is shown
    if (!views.empty()) {
        this->_state.views = std::move(views);
        this->_state.runtimes = std::move(runtimes);
        this->_state.policies = std::move(policies);
    }
    this->_state.problems = std::move(all);
    ++this->_version;
}

std::optional<xsuite::status::AppView> xsuite::panel::Panel::find_(const std::string_view name) const
{
    const std::lock_guard<std::mutex> guard(this->_lock);

    for (const xsuite::status::AppView& view: this->_state.views) {
        if (view.entry.manifest.name == name) return view;
    }
    return std::nullopt;
}

bool xsuite::panel::Panel::refresh(void)
{
    return this->start_("refresh", [this](void) {this->reload_(this->_backend.refresh());});
}

xsuite::panel::Proposal xsuite::panel::Panel::propose(const xsuite::panel::Request request, const std::string& name)
{
    this->discard();
    if (!this->state().task.empty()) return {0, this->_texts.get("change.impossible"), {this->_texts.get("change.busy")}};

    const bool removal = request == xsuite::panel::Request::Remove || request == xsuite::panel::Request::Rollback;
    std::vector<std::string> problems;
    std::vector<xsuite::install::Plan> plans;

    try {
        if (request == xsuite::panel::Request::UpdateAll) {
            plans = this->_backend.updates(problems);
            if (plans.empty()) return {0, this->_texts.get("change.nothing"), problems};
        } else {
            const std::optional<xsuite::status::AppView> view = this->find_(name);

            if (!view) return {0, this->_texts.get("change.impossible"), {name}};

            xsuite::install::Operation operation = xsuite::install::Operation::Install;
            if (request == xsuite::panel::Request::Update) operation = xsuite::install::Operation::Update;
            else if (request == xsuite::panel::Request::Remove) operation = xsuite::install::Operation::Remove;
            else if (request == xsuite::panel::Request::Rollback) operation = xsuite::install::Operation::Rollback;
            plans = {this->_backend.plan(operation, *view, request == xsuite::panel::Request::Build)};
        }
        // Nothing is installed from a catalog past its date, the files of a bundle apart
        if (this->_backend.expired() && !removal
            && !std::ranges::all_of(plans, [](const xsuite::install::Plan& plan) {return plan.offline;}))
            return {0, this->_texts.get("change.impossible"), {this->_texts.get("change.expired")}};
    } catch (const utils::exception::IException& e) {
        return {0, this->_texts.get("change.impossible"), {e.info()}};
    }

    const std::optional<x::app::Elevation> elevation = this->_backend.elevation();
    std::vector<std::string> lines = xsuite::ui::proposal_lines(plans, elevation, this->_texts);

    lines.insert(lines.end(), problems.begin(), problems.end());
    if (xsuite::ui::needs_root(plans) && !elevation) return {0, this->_texts.get("change.impossible"), lines};
    this->_plans = std::move(plans);
    this->_proposal = this->_next++;
    return {this->_proposal, this->_texts.get("change.title"), lines};
}

xsuite::panel::Proposal xsuite::panel::Panel::proposePolicy(const std::string& name, const std::string& policy)
{
    this->discard();
    if (!this->state().task.empty()) return {0, this->_texts.get("change.impossible"), {this->_texts.get("change.busy")}};

    std::vector<std::string> lines;

    try {
        lines = this->_backend.previewPolicy(name, policy, this->_texts);
    } catch (const utils::exception::IException& e) {
        return {0, this->_texts.get("change.impossible"), {e.info()}};
    }
    this->_policy = {name, policy};
    this->_proposal = this->_next++;
    return {this->_proposal, this->_texts.get("change.title"), lines};
}

bool xsuite::panel::Panel::loadMisc(void)
{
    return this->start_("misc", [this](void) {this->reloadMisc_();});
}

void xsuite::panel::Panel::reloadMisc_(void)
{
    xsuite::misc::Overview overview = this->_backend.misc();
    const std::lock_guard<std::mutex> guard(this->_lock);

    this->_state.misc = std::move(overview);
    ++this->_version;
}

xsuite::panel::Proposal xsuite::panel::Panel::proposeMisc(const xsuite::misc::Request& request)
{
    this->discard();
    if (!this->state().task.empty()) return {0, this->_texts.get("change.impossible"), {this->_texts.get("change.busy")}};

    xsuite::misc::Change change;

    try {
        change = this->_backend.miscChange(request);
    } catch (const utils::exception::IException& e) {
        return {0, this->_texts.get("change.impossible"), {e.info()}};
    }

    const std::optional<x::app::Elevation> elevation = this->_backend.elevation();
    const std::vector<std::string> lines = xsuite::ui::change_lines(change, elevation, this->_texts);
    const std::string title = xsuite::ui::change_title(change, this->_texts);

    if (xsuite::ui::needs_root(change) && !elevation) return {0, this->_texts.get("change.impossible"), lines};
    this->_change = std::move(change);
    this->_proposal = this->_next++;
    return {this->_proposal, title, lines};
}

bool xsuite::panel::Panel::accept(const std::uint64_t id)
{
    if (id == 0 || id != this->_proposal || !this->state().task.empty()) return false;

    const std::vector<xsuite::install::Plan> plans = std::move(this->_plans);
    const std::optional<std::pair<std::string, std::string>> policy = std::move(this->_policy);
    const std::optional<xsuite::misc::Change> change = std::move(this->_change);

    this->discard();
    {
        const std::lock_guard<std::mutex> guard(this->_lock);
        this->_state.log.clear();
        this->_state.succeeded.reset();
    }
    if (change) return this->start_("apply", [this, change](void) {this->runMisc_(*change);});
    if (!policy) return this->start_("apply", [this, plans](void) {this->run_(plans);});
    return this->start_("apply", [this, policy](void) {
        this->_backend.setPolicy(policy->first, policy->second);
        this->reload_({});

        const std::lock_guard<std::mutex> guard(this->_lock);
        this->_state.succeeded = true;
    });
}

void xsuite::panel::Panel::discard(void)
{
    this->_plans.clear();
    this->_policy.reset();
    this->_change.reset();
    this->_proposal = 0;
}

void xsuite::panel::Panel::run_(const std::vector<xsuite::install::Plan>& plans)
{
    const x::app::OutputLine line = [this](const std::string_view text) {this->line_("  | " + std::string(text));};
    std::vector<xsuite::install::Plan> done;

    for (const xsuite::install::Plan& plan: plans) {
        this->line_(xsuite::ui::plan_title(plan, this->_texts));

        const xsuite::install::Outcome outcome = this->_backend.apply(plan, line);

        if (!outcome.message.empty()) this->line_(plan.app + ": " + outcome.message);
        if (outcome.ok) done.push_back(plan);
    }
    this->reload_({});
    for (const xsuite::install::Plan& plan: done) {
        const std::optional<xsuite::status::AppView> view = this->find_(plan.app);

        this->line_(xsuite::ui::result_text(plan, view, this->_texts));
        if (xsuite::ui::is_unchanged(plan, view)) this->line_(this->_texts.get("apply.unchanged"));
    }

    const std::lock_guard<std::mutex> guard(this->_lock);

    this->_state.succeeded = done.size() == plans.size();
}

void xsuite::panel::Panel::runMisc_(const xsuite::misc::Change& change)
{
    this->line_(xsuite::ui::change_title(change, this->_texts));

    const xsuite::install::Outcome outcome = this->_backend.miscApply(change,
        [this](const std::string_view text) {this->line_("  | " + std::string(text));});

    if (!outcome.message.empty()) this->line_(outcome.message);
    {
        const std::lock_guard<std::mutex> guard(this->_lock);
        this->_state.succeeded = outcome.ok;
    }
    // A package of the section may be one of the applications too
    this->reload_({});
    this->reloadMisc_();
}

std::string xsuite::panel::Panel::follow(const std::string& name, const xsuite::catalog::Channel channel)
{
    if (!this->state().task.empty()) return this->_texts.get("change.busy");

    const std::optional<xsuite::status::AppView> view = this->find_(name);

    if (!view) return name;
    try {
        this->_backend.follow(*view, channel);
    } catch (const utils::exception::IException& e) {
        return e.info();
    }
    this->discard();
    this->reload_({});
    return "";
}

std::string xsuite::panel::Panel::launch(const std::string& name)
{
    const std::optional<xsuite::status::AppView> view = this->find_(name);

    if (!view) return name;
    try {
        this->_backend.launch(*view);
    } catch (const utils::exception::IException& e) {
        return e.info();
    }
    return "";
}
