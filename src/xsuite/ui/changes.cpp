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
##  @file changes.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/core/install/executor.hpp"
#include "xsuite/ui/misc_text.hpp"
#include "xsuite/ui/plan_text.hpp"
#include "xsuite/ui/changes.hpp"
#include <algorithm>
#include <optional>
#include <string>
#include <vector>

// What the computer says afterwards
static void report(xsuite::ui::Context& context, const xsuite::install::Plan& plan, const x::design::Texts& texts,
    std::ostream& out, std::ostream& err)
{
    const std::optional<xsuite::status::AppView> view = context.hub().view(plan.app);

    out << xsuite::ui::result_text(plan, view, texts) << std::endl;
    if (xsuite::ui::is_unchanged(plan, view)) err << "xsuite: " << texts.get("apply.unchanged") << std::endl;
}

std::vector<xsuite::install::Plan> xsuite::ui::update_plans(xsuite::ui::Context& context, std::vector<std::string>& problems)
{
    std::vector<xsuite::install::Plan> plans;

    for (const xsuite::status::AppView& view: context.hub().views()) {
        if (!context.planner().wantsUpdate(view)) continue;
        try {
            plans.push_back(context.planner().update(view));
        } catch (const utils::exception::IException& e) {
            problems.push_back(e.info());
        }
    }
    return plans;
}

bool xsuite::ui::apply_plans(xsuite::ui::Context& context, const std::vector<xsuite::install::Plan>& plans,
    const std::optional<x::app::Elevation> elevation, const x::design::Texts& texts, std::ostream& out, std::ostream& err)
{
    const xsuite::install::Executor executor = xsuite::install::system_executor(elevation);
    const x::app::OutputLine line = [&out](const std::string_view text) {out << "  | " << text << std::endl;};
    bool ok = true;

    for (const xsuite::install::Plan& plan: plans) {
        out << xsuite::ui::plan_title(plan, texts) << std::endl;

        const xsuite::install::Outcome outcome = context.installer().apply(plan, executor, line);

        if (!outcome.message.empty()) err << "xsuite: " << plan.app << ": " << outcome.message << std::endl;
        if (outcome.ok) report(context, plan, texts, out, err);
        ok = ok && outcome.ok;
    }
    return ok;
}

bool xsuite::ui::apply_misc(xsuite::ui::Context& context, const xsuite::misc::Change& change,
    const std::optional<x::app::Elevation> elevation, const x::design::Texts& texts, std::ostream& out, std::ostream& err)
{
    const x::app::OutputLine line = [&out](const std::string_view text) {out << "  | " << text << std::endl;};

    out << xsuite::ui::change_title(change, texts) << std::endl;

    const xsuite::install::Outcome outcome =
        context.misc().apply(change, context.installer(), xsuite::install::system_executor(elevation), line);

    if (!outcome.message.empty()) err << "xsuite: " << outcome.message << std::endl;
    return outcome.ok;
}

_cold void xsuite::ui::follow_channel(xsuite::ui::Context& context, const xsuite::status::AppView& view,
    const xsuite::catalog::Channel channel)
{
    const std::string& name = view.entry.manifest.name;

    // The settings of an invalid file are not written over
    if (!context.problems().empty())
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, context.problems().front());
    if (channel == xsuite::catalog::Channel::Pre && view.entry.universe.pre.empty()
        && std::none_of(view.entry.releases.begin(), view.entry.releases.end(),
            [](const xsuite::catalog::Release& release) {return release.pre;}))
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, name + " has no pre-release");
    context.settings().setChannel(name, channel);
    context.settings().save();
}
