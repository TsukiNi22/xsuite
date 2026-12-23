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
##  @file Installer.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/core/install/Installer.hpp"
#include <x/app/service/InstanceLock.hpp>
#include <system_error>
#include <filesystem>
#include <cstddef>
#include <string>

static bool is_inside(const std::filesystem::path& folder, const std::filesystem::path& path)
{
    const std::filesystem::path relative = path.lexically_normal().lexically_relative(folder.lexically_normal());

    return !relative.empty() && relative != "." && *relative.begin() != "..";
}

// The last line with something in it, what a program says before it gives up
static std::string last_line(const std::string& output)
{
    const std::size_t end = output.find_last_not_of("\r\n ");

    if (end == std::string::npos) return "";

    const std::size_t before = output.find_last_of("\r\n", end);
    const std::size_t start = before == std::string::npos ? 0 : before + 1;

    return output.substr(start, end - start + 1);
}

static std::string operation_name(const xsuite::install::Operation operation)
{
    switch (operation) {
        case xsuite::install::Operation::Install: return "install";
        case xsuite::install::Operation::Update:  return "update";
        case xsuite::install::Operation::Remove:  return "remove";
        default:                                  return "rollback";
    }
}

std::string xsuite::install::Installer::clean_(const std::vector<std::filesystem::path>& folders) const
{
    std::string problem;

    for (const std::filesystem::path& folder: folders) {
        std::error_code error;

        if (!is_inside(this->_data, folder)) continue;
        (void)std::filesystem::remove_all(folder, error);
        if (error) problem = "not removed: " + folder.string() + " (" + error.message() + ")";
    }
    return problem;
}

void xsuite::install::Installer::write_(const x::app::Level level, const xsuite::install::Plan& plan, const std::string& message)
{
    if (this->_log == nullptr) return;

    x::app::Value data = x::app::Value::object();

    data["from"] = plan.from;
    data["to"] = plan.to;
    data["package"] = plan.package;
    (void)this->_log->write(level, operation_name(plan.operation), plan.app, message, data);
}

xsuite::install::Outcome xsuite::install::Installer::run_(const xsuite::install::Plan& plan,
    const xsuite::install::Executor& executor, const x::app::OutputLine& line)
{
    xsuite::install::Outcome outcome;

    outcome.message = this->clean_(plan.cleanBefore);
    if (!outcome.message.empty()) return outcome;
    for (const std::filesystem::path& folder: plan.folders)
        (void)std::filesystem::create_directories(folder);

    for (const xsuite::source::Action& action: plan.actions) {
        const x::app::PrivilegedResult result = executor(action, line);

        if (result.code == 0 || action.optional) continue;
        outcome.refused = result.refused;
        outcome.message = result.refused ? "the rights were refused"
            : "failed (exit " + std::to_string(result.code) + "): " + action.command.front();
        if (const std::string reason = last_line(result.output); !reason.empty()) outcome.message += ": " + reason;
        (void)this->clean_(plan.cleanBefore); // no half built version is left
        return outcome;
    }

    outcome.ok = true;
    this->_records.set(plan.app, plan.record);
    outcome.message = this->clean_(plan.cleanAfter);
    return outcome;
}

xsuite::install::Outcome xsuite::install::Installer::apply(const xsuite::install::Plan& plan,
    const xsuite::install::Executor& executor, const x::app::OutputLine& line)
{
    xsuite::install::Outcome outcome;

    try {
        (void)std::filesystem::create_directories(this->_data);
        x::app::InstanceLock lock(this->_data / "install.lock");

        if (!lock.tryLock()) {
            outcome.message = "another installation is running";
            return outcome;
        }
        this->write_(x::app::Level::Info, plan, "started");
        outcome = this->run_(plan, executor, line);
    } catch (const utils::exception::IException& e) {
        outcome.message = e.info();
    } catch (const std::filesystem::filesystem_error& e) {
        outcome.message = e.what();
    }
    this->write_(outcome.ok ? x::app::Level::Info : x::app::Level::Warn, plan,
        outcome.ok ? "done" : outcome.message);
    return outcome;
}
