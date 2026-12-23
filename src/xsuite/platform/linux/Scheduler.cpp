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
#include <x/app/process/Command.hpp>
#include <x/app/paths/files.hpp>
#include <system_error>
#include <filesystem>
#include <chrono>
#include <string>
#include <vector>

static const std::string AGENT = "xsuite-agent";
static const std::string WATCH = "xsuite-watch";
static constexpr std::chrono::minutes SYSTEMCTL_TIME{2};

static x::app::Unit unit(const std::filesystem::path& program, const std::string& verb, const std::string& description)
{
    x::app::Unit unit;

    unit.description = description;
    unit.command = {program.string(), "agent", verb};
    unit.wantedBy = "default.target";
    return unit;
}

static bool is_periodic(const xsuite::policy::Timing& timing)
{
    return timing.hours > 0 || !timing.calendar.empty();
}

_cold xsuite::platform::Scheduler::Scheduler(std::filesystem::path program, std::string systemctl)
: _program{std::move(program)}, _systemctl{std::move(systemctl)}, _agent{AGENT, _systemctl}, _watch{WATCH, _systemctl}
{ /* Nothing */ }

std::filesystem::path xsuite::platform::Scheduler::timer_(void) const // xstyle: ignore CPP-SINGLE-STATEMENT (the name of the unit stays private to this file)
{
    return this->_agent.file().parent_path() / (AGENT + ".timer");
}

void xsuite::platform::Scheduler::systemctl_(const std::vector<std::string>& arguments) const
{
    std::vector<std::string> all = {"--user"};

    all.insert(all.end(), arguments.begin(), arguments.end());

    const x::app::CommandOptions options = {.timeout = SYSTEMCTL_TIME, .errors = x::app::ErrorOutput::Merged};
    const x::app::CommandResult result = x::app::run_command(this->_systemctl, all, options);

    if (result.code != 0)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument,
            "systemctl --user " + arguments.front() + " failed: " + result.output);
}

std::vector<std::string> xsuite::platform::Scheduler::preview(const xsuite::policy::Timing& timing) const
{
    std::vector<std::string> lines;

    if (is_periodic(timing)) lines = {this->_agent.file().string(), this->timer_().string()};
    if (timing.watch) lines.push_back(this->_watch.file().string());
    return lines;
}

std::string xsuite::platform::Scheduler::timerText(const xsuite::policy::Timing& timing) const
{
    std::string text = "[Unit]\nDescription=xsuite: check of the applications\n\n[Timer]\n";

    // A first check soon after the start of the session, then every period
    if (timing.hours > 0) text += "OnStartupSec=5min\nOnUnitActiveSec=" + std::to_string(timing.hours) + "h\n";
    for (const std::string& line: timing.calendar)
        text += "OnCalendar=" + line + "\n";
    // A time missed while the computer was off runs at the next start
    if (!timing.calendar.empty()) text += "Persistent=true\n";
    return text + "\n[Install]\nWantedBy=timers.target\n";
}

void xsuite::platform::Scheduler::removeAgent_(void) const
{
    std::error_code error;

    if (std::filesystem::exists(this->timer_(), error)) {
        this->systemctl_({"disable", "--now", AGENT + ".timer"});
        if (!std::filesystem::remove(this->timer_(), error) || error)
            throw utils::exception::ErrorException(utils::exception::InternalCode::Write,
                this->timer_().string() + ": " + error.message());
    }
    this->_agent.remove();
}

void xsuite::platform::Scheduler::apply(const xsuite::policy::Timing& timing) const
{
    if (!this->_program.is_absolute())
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument,
            "the path of xsuite isn't known: " + this->_program.string());

    if (is_periodic(timing)) {
        x::app::Unit agent = unit(this->_program, "run", "xsuite: check of the applications");

        agent.restart = "no";
        x::app::write_file(this->timer_(), this->timerText(timing), x::app::Access::Shared);
        this->_agent.install(agent); // reloads the units, the timer too
        this->systemctl_({"enable", AGENT + ".timer"});
        this->systemctl_({"restart", AGENT + ".timer"});
    } else
        this->removeAgent_();

    if (!timing.watch) {
        this->_watch.remove();
        return;
    }
    this->_watch.install(unit(this->_program, "watch", "xsuite: automatic updates of the applications"));
    if (!this->_watch.control("enable") || !this->_watch.control("restart"))
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument,
            "systemctl --user refused to start " + WATCH + ".service");
}
