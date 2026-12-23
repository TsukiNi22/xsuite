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
##  @file policy_commands.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsuite/ui/cli/policy_commands.hpp"
#include "xsuite/core/policy/policy.hpp"
#include "xsuite/ui/cli/arguments.hpp"
#include "xsuite/ui/cli/common.hpp"
#include "xsuite/ui/plan_text.hpp"
#include "xsuite/ui/agent.hpp"
#include <x/design/Texts.hpp>
#include <string>

static void print_policy(xsuite::ui::Context& context, const xsuite::status::AppView& view, std::ostream& out)
{
    const std::string& name = view.entry.manifest.name;

    out << name << ": " << xsuite::policy::policy_text(context.settings().policy(name)) << std::endl;
}

int xsuite::cli::run_policy(xsuite::ui::Context& context, const xsuite::cli::Arguments& arguments,
    const xsuite::cli::Streams& streams)
{
    xsuite::cli::prepare(context, streams);
    if (arguments.targets.empty()) {
        for (const xsuite::status::AppView& view: context.hub().views())
            if (view.installed) print_policy(context, view, streams.out);
        return OK;
    }
    if (arguments.targets.size() == 1) {
        print_policy(context, xsuite::cli::require_view(context, arguments), streams.out);
        return OK;
    }

    const std::string& name = arguments.targets.front();
    const std::string at = xsuite::cli::flag_value(arguments, "at", "");
    x::design::Texts texts(x::design::Language::En);

    (void)xsuite::cli::require_view(context, arguments);
    xsuite::ui::add_plan_texts(texts);

    const xsuite::policy::Policy policy =
        xsuite::ui::asked_policy(context, name, arguments.targets.at(1) + (at.empty() ? "" : " " + at));

    for (const std::string& line: xsuite::ui::policy_proposal(context, name, policy, texts))
        streams.out << line << std::endl;
    if (!xsuite::cli::accepted(arguments, streams, "Proceed?")) return KO;
    xsuite::ui::set_policy(context, name, policy);
    return OK;
}

int xsuite::cli::run_agent_round(xsuite::ui::Context& context, const xsuite::cli::Arguments& arguments,
    const xsuite::cli::Streams& streams)
{
    const xsuite::ui::Rounds rounds = arguments.flags.contains("all") ? xsuite::ui::Rounds::Both : xsuite::ui::Rounds::Periodic;

    return xsuite::ui::run_agent(context, rounds, streams.out, streams.err) ? OK : KO;
}
