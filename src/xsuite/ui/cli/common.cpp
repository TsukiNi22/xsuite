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
##  @file common.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsuite/ui/cli/common.hpp"
#include <optional>
#include <string>
#include <vector>

void xsuite::cli::print_problems(const std::vector<std::string>& problems, std::ostream& err)
{
    for (const std::string& problem: problems)
        err << "xsuite: " << problem << std::endl;
}

void xsuite::cli::prepare(xsuite::ui::Context& context, const xsuite::cli::Streams& streams)
{
    xsuite::cli::print_problems(context.problems(), streams.err);
    if (context.hub().stale()) xsuite::cli::print_problems(context.hub().refresh(), streams.err);
    xsuite::cli::print_problems(context.hub().catalog().problems, streams.err);
    if (context.hub().catalog().expired) streams.err << "xsuite: the catalog is out of date, run 'xsuite refresh'" << std::endl;
    if (context.hub().catalog().empty)
        throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "no catalog to show");
}

xsuite::status::AppView xsuite::cli::require_view(xsuite::ui::Context& context, const xsuite::cli::Arguments& arguments)
{
    const std::string name = arguments.targets.empty() ? "" : arguments.targets.front();
    const std::optional<xsuite::status::AppView> view = context.hub().view(name);

    if (!view)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "no application named '" + name + "', see 'xsuite list'");
    return *view;
}

bool xsuite::cli::accepted(const xsuite::cli::Arguments& arguments, const xsuite::cli::Streams& streams,
    const std::string& question)
{
    std::string answer;

    if (arguments.flags.contains("yes")) return true;
    if (!streams.interactive) {
        streams.err << "xsuite: nothing done, pass --yes to accept" << std::endl;
        return false;
    }
    streams.out << question << " [y/N] " << std::flush;
    return std::getline(streams.in, answer) && (answer == "y" || answer == "Y");
}
