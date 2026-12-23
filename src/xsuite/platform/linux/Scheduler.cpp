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
#include "xsuite/platform/linux/Scheduler.hpp"
#include <filesystem>
#include <string>
#include <vector>

static const std::string AGENT = "xsuite-agent";
static const std::string WATCH = "xsuite-watch";

// The periodic check starts soon after the session, then every period. The chosen times are besides,
// a time missed while the computer was off runs at the next start
static x::app::Timer agent_timer(const std::filesystem::path& program, const xsuite::policy::Timing& timing)
{
    x::app::Timer timer;

    timer.description = "xsuite: check of the applications";
    timer.command = {program.string(), "agent", "run"};
    timer.onCalendar = timing.calendar;
    if (timing.hours > 0) {
        timer.onStartup = "5min";
        timer.onActive = std::to_string(timing.hours) + "h";
    }
    return timer;
}

static x::app::Unit watch_unit(const std::filesystem::path& program)
{
    x::app::Unit unit;

    unit.description = "xsuite: automatic updates of the applications";
    unit.command = {program.string(), "agent", "watch"};
    unit.wantedBy = "default.target";
    return unit;
}

static bool is_periodic(const xsuite::policy::Timing& timing)
{
    return timing.hours > 0 || !timing.calendar.empty();
}

_cold xsuite::platform::Scheduler::Scheduler(std::filesystem::path program, std::string systemctl)
: _program{std::move(program)}, _agent{AGENT, systemctl}, _watch{WATCH, std::move(systemctl)}
{ /* Nothing */ }

std::vector<std::string> xsuite::platform::Scheduler::preview(const xsuite::policy::Timing& timing) const
{
    std::vector<std::string> lines;

    if (is_periodic(timing)) lines = {this->_agent.file().string(), this->_agent.timerFile().string()};
    if (timing.watch) lines.push_back(this->_watch.file().string());
    return lines;
}

void xsuite::platform::Scheduler::apply(const xsuite::policy::Timing& timing) const
{
    if (!this->_program.is_absolute())
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument,
            "the path of xsuite isn't known: " + this->_program.string());

    if (is_periodic(timing)) {
        if (!this->_agent.installTimer(agent_timer(this->_program, timing)))
            throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument,
                "systemctl --user refused to start " + AGENT + ".timer");
    } else {
        this->_agent.removeTimer(); // the timer and its unit
        this->_agent.remove(); // a unit left without its timer
    }

    if (!timing.watch) {
        this->_watch.remove();
        return;
    }
    this->_watch.install(watch_unit(this->_program));
    if (!this->_watch.control("enable") || !this->_watch.control("restart"))
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument,
            "systemctl --user refused to start " + WATCH + ".service");
}
