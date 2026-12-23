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
##  @file launch.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xsuite/platform/launch.hpp"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstddef>
#include <string>
#include <vector>

// One argument, quoted the way the C runtime of Windows reads it back
static std::string quoted(const std::string& word)
{
    std::string text = "\"";
    std::size_t slashes = 0;

    for (const char c: word) {
        if (c == '\\') {
            ++slashes;
            continue;
        }
        text.append(c == '"' ? slashes * 2 + 1 : slashes, '\\'); // doubled only before a quote
        slashes = 0;
        text += c;
    }
    text.append(slashes * 2, '\\');
    return text + '"';
}

// The strings are UTF-8, so is the code page of the program (its manifest)
static PROCESS_INFORMATION start(const std::vector<std::string>& command, const DWORD flags, const BOOL inherit)
{
    STARTUPINFOA startup = {};
    PROCESS_INFORMATION process = {};
    std::string line;

    if (command.empty())
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "no program to start");
    for (const std::string& word: command)
        line += (line.empty() ? "" : " ") + quoted(word);
    startup.cb = sizeof(startup);
    if (!::CreateProcessA(nullptr, line.data(), nullptr, nullptr, inherit, flags, nullptr, nullptr, &startup, &process)) {
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument,
            "cannot start " + command.front() + ": error " + std::to_string(::GetLastError()));
    }
    (void)::CloseHandle(process.hThread);
    return process;
}

// Ctrl+C is for the program: the hub waits for its end
static BOOL WINAPI ignored(const DWORD event)
{
    return event == CTRL_C_EVENT || event == CTRL_BREAK_EVENT;
}

int xsuite::platform::run_attached(const std::vector<std::string>& command)
{
    (void)::SetConsoleCtrlHandler(ignored, TRUE);
    try {
        const PROCESS_INFORMATION process = start(command, 0, TRUE);
        DWORD code = 0;

        (void)::WaitForSingleObject(process.hProcess, INFINITE);
        const bool read = ::GetExitCodeProcess(process.hProcess, &code);

        (void)::CloseHandle(process.hProcess);
        (void)::SetConsoleCtrlHandler(ignored, FALSE);
        return read ? static_cast<int>(code) : -1;
    } catch (const utils::exception::IException&) {
        (void)::SetConsoleCtrlHandler(ignored, FALSE);
        throw;
    }
}

void xsuite::platform::run_detached(const std::vector<std::string>& command)
{
    const PROCESS_INFORMATION process = start(command, DETACHED_PROCESS | CREATE_NEW_PROCESS_GROUP, FALSE);

    (void)::CloseHandle(process.hProcess);
}
