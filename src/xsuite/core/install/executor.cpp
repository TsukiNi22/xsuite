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
##  @file executor.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/core/install/executor.hpp"
#include <x/app/process/Command.hpp>
#include <string_view>
#include <cstddef>
#include <chrono>
#include <string>
#include <vector>

static constexpr std::chrono::milliseconds WAIT{200}; // for the output of a running program
static constexpr std::size_t OUTPUT_KEPT = 4096; // bytes, of the end

// The whole lines of the pending text, or all of it at the end
static void give_lines(std::string& pending, const x::app::OutputLine& line, const bool end)
{
    std::size_t start = 0;

    for (std::size_t next = pending.find('\n'); next != std::string::npos; next = pending.find('\n', start)) {
        if (line) line(std::string_view(pending).substr(start, next - start));
        start = next + 1;
    }
    pending.erase(0, start);
    if (end && !pending.empty() && line) line(pending);
    if (end) pending.clear();
}

static x::app::PrivilegedResult run_user(const std::vector<std::string>& action, const x::app::OutputLine& line)
{
    const std::vector<std::string> arguments(action.begin() + 1, action.end());
    x::app::Command command(action.front(), arguments);
    x::app::PrivilegedResult result;
    std::string pending;

    for (bool open = true; open;) {
        std::string chunk;
        open = command.read(chunk, WAIT);
        pending += chunk;
        // The end of it says why it failed
        result.output += chunk;
        if (result.output.size() > OUTPUT_KEPT) result.output.erase(0, result.output.size() - OUTPUT_KEPT);
        give_lines(pending, line, !open);
    }
    result.code = command.wait();
    return result;
}

xsuite::install::Executor xsuite::install::system_executor(const std::optional<x::app::Elevation> elevation)
{
    return [elevation](const xsuite::source::Action& action, const x::app::OutputLine& line) {
        x::app::PrivilegedResult result;

        if (action.command.empty()) return result;
        try {
            if (!action.root) return run_user(action.command, line);
            if (!elevation) {
                result.refused = true;
                result.output = "no way to ask for the rights here";
                return result;
            }
            return x::app::run_privileged(action.command, *elevation, line);
        } catch (const utils::exception::IException& e) {
            result.output = e.info();
            if (line) line(result.output);
            return result;
        }
    };
}

xsuite::install::Executor xsuite::install::unattended_executor(void)
{
    return [](const xsuite::source::Action& action, const x::app::OutputLine& line) {
        x::app::PrivilegedResult result;

        if (action.command.empty()) return result;
        try {
            // Never a password question: sudo answers at once when one is needed
            if (action.root && !x::app::is_elevated()) result = x::app::run_privileged(action.command, x::app::Elevation::SudoNoPrompt, line);
            else result = run_user(action.command, line);
        } catch (const utils::exception::IException& e) {
            result.output = e.info();
            if (line) line(result.output);
        }
        result.refused = action.root && result.code != 0;
        return result;
    };
}

std::string xsuite::install::shown_action(const xsuite::source::Action& action, const std::optional<x::app::Elevation> elevation)
{
    if (!action.root) return x::app::shown_command(action.command);
    if (elevation) {
        try {
            return x::app::shown_command(x::app::privileged_command(action.command, *elevation));
        } catch (const utils::exception::IException&) {
            // The program isn't there: the action is still shown
        }
    }
    return "sudo " + x::app::shown_command(action.command);
}
