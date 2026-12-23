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
##  @file Round.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/core/policy/policy.hpp"
#include "xsuite/core/policy/Round.hpp"
#include <optional>
#include <chrono>
#include <string>
#include <vector>

xsuite::policy::Step xsuite::policy::decide(const xsuite::policy::Policy& policy, const xsuite::status::AppView& view,
    const bool wants, const xsuite::policy::Memory& memory, const std::chrono::local_seconds now)
{
    const bool told = memory.notified == view.latest;

    if (policy.mode == xsuite::policy::Mode::Manual || !wants) return xsuite::policy::Step::Nothing;
    if (policy.mode == xsuite::policy::Mode::Notify)
        return told ? xsuite::policy::Step::Nothing : xsuite::policy::Step::Notify;
    // A first round only arms the schedule: the next chosen time updates
    if (policy.mode == xsuite::policy::Mode::Scheduled
        && (!memory.run || *memory.run >= xsuite::policy::last_occurrence(policy.at, now)))
        return xsuite::policy::Step::Nothing;
    if (xsuite::policy::is_handed_over(view.entry.manifest.name))
        return told ? xsuite::policy::Step::Nothing : xsuite::policy::Step::Notify;
    // A version which failed is tried again at the next chosen time only
    if (policy.mode != xsuite::policy::Mode::Scheduled && memory.failed == view.latest) return xsuite::policy::Step::Nothing;
    return xsuite::policy::Step::Update;
}

std::vector<xsuite::policy::Report> xsuite::policy::run_round(const std::vector<xsuite::status::AppView>& views,
    const xsuite::policy::Hooks& hooks, xsuite::policy::AgentState& state, const std::chrono::local_seconds now,
    const bool watching)
{
    std::vector<xsuite::policy::Report> reports;

    for (const xsuite::status::AppView& view: views) {
        if (!view.installed) continue;

        const std::string& name = view.entry.manifest.name;
        const xsuite::policy::Policy policy = hooks.policy(name);

        if (policy.mode == xsuite::policy::Mode::Manual) continue;
        if (watching != (policy.mode == xsuite::policy::Mode::Automatic)) continue;

        xsuite::policy::Memory memory = state.get(name);
        const xsuite::policy::Step step = xsuite::policy::decide(policy, view, hooks.wants(view), memory, now);

        if (step == xsuite::policy::Step::Notify) {
            reports.push_back({name, view.latest, xsuite::policy::News::Available, ""});
            memory.notified = view.latest;
        }
        if (step == xsuite::policy::Step::Update) {
            const std::string reason = hooks.update(view);

            if (reason.empty()) {
                reports.push_back({name, view.latest, xsuite::policy::News::Updated, ""});
                memory.failed.clear();
            } else {
                if (memory.failed != view.latest)
                    reports.push_back({name, view.latest, xsuite::policy::News::Failed, reason});
                memory.failed = view.latest;
            }
        }
        memory.run = now;
        state.set(name, memory);
    }
    return reports;
}
