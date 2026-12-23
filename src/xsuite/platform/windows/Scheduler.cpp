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
##  @file Scheduler.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xsuite/platform/windows/Scheduler.hpp"
#include <x/app/process/Command.hpp>
#include <filesystem>
#include <utility>
#include <string>
#include <vector>

static const std::string TASK = "xsuite-agent";

_cold xsuite::platform::Scheduler::Scheduler(std::filesystem::path program, std::string schtasks)
: _program{std::move(program)}, _schtasks{std::move(schtasks)}
{
    /* Nothing */
}

std::vector<std::string> xsuite::platform::Scheduler::arguments_(const xsuite::policy::Timing& timing) const
{
    // A task takes one trigger: the times of the schedules are seen by looking often
    const bool often = timing.watch || !timing.calendar.empty();

    if (!often && timing.hours <= 0) return {};
    return {"/Create", "/F", "/TN", TASK, "/TR", "\"" + this->_program.string() + "\" agent run --all",
        "/SC", often ? "MINUTE" : "HOURLY", "/MO", often ? "15" : std::to_string(timing.hours)};
}

std::vector<std::string> xsuite::platform::Scheduler::preview(const xsuite::policy::Timing& timing) const
{
    const std::vector<std::string> arguments = this->arguments_(timing);

    if (arguments.empty()) return {};
    return {"task " + TASK + " of the Task Scheduler: " + arguments[5] + ", every " + arguments.back() + " " + arguments[7]};
}

void xsuite::platform::Scheduler::apply(const xsuite::policy::Timing& timing) const
{
    std::vector<std::string> arguments = this->arguments_(timing);

    if (arguments.empty()) {
        if (x::app::run_command(this->_schtasks, {"/Query", "/TN", TASK}).code != 0) return; // no task
        arguments = {"/Delete", "/F", "/TN", TASK};
    }

    const x::app::CommandResult result = x::app::run_command(this->_schtasks, arguments);

    if (result.code != 0)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "schtasks: " + result.output);
}
