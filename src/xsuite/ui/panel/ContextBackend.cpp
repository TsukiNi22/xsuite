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
##  @file ContextBackend.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/ui/panel/ContextBackend.hpp"
#include "xsuite/core/install/launch.hpp"
#include <x/app/process/Command.hpp>
#include <optional>
#include <string>
#include <vector>

std::vector<std::string> xsuite::panel::ContextBackend::problems(void) const
{
    std::vector<std::string> problems = this->_context.problems();
    const std::vector<std::string>& catalog = this->_context.hub().catalog().problems;

    problems.insert(problems.end(), catalog.begin(), catalog.end());
    return problems;
}

xsuite::install::Plan xsuite::panel::ContextBackend::plan(const xsuite::install::Operation operation,
    const xsuite::status::AppView& view, const bool fromSource) const
{
    if (operation == xsuite::install::Operation::Install) return this->_context.planner().install(view, fromSource);
    if (operation == xsuite::install::Operation::Update) return this->_context.planner().update(view);
    if (operation == xsuite::install::Operation::Remove) return this->_context.planner().remove(view);
    return this->_context.planner().rollback(view);
}

std::optional<x::app::Elevation> xsuite::panel::ContextBackend::elevation(void) const
{
    const std::optional<x::app::Elevation> elevation = x::app::find_elevation();

    // Nobody sees the question of sudo in a terminal from a window or a page
    if (elevation == x::app::Elevation::Sudo) return std::nullopt;
    return elevation;
}

void xsuite::panel::ContextBackend::launch(const xsuite::status::AppView& view)
{
    const xsuite::install::LaunchCommand command = xsuite::install::launch_command(view, this->_context.paths().data());

    (void)x::app::start_detached(command.program, command.arguments);
}
