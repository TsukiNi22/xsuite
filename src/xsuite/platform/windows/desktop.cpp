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
##  @file desktop.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute // xstyle: ignore CPP-INCLUDE-ORDER (shellapi.h needs the types of windows.h, which comes first)
#define _Exception
#include <utils/utils.hpp>
#include "xsuite/platform/desktop.hpp"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <string>

static constexpr DWORD NOTICE_MS = 8000; // the notification goes away with its icon

// Set by the handler, awaited by the wait
static HANDLE interruption = nullptr;

static BOOL WINAPI interrupted(const DWORD)
{
    (void)::SetEvent(interruption);
    return TRUE;
}

void xsuite::platform::open_url(const std::string& url)
{
    // Above 32: a program was found
    if (reinterpret_cast<INT_PTR>(::ShellExecuteA(nullptr, "open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL)) <= 32)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "cannot open " + url);
}

bool xsuite::platform::notify(const std::string& title, const std::string& text)
{
    const HWND window = ::CreateWindowExA(0, "STATIC", "xsuite", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, nullptr, nullptr);
    NOTIFYICONDATAA data = {};

    if (window == nullptr) return false;
    data.cbSize = sizeof(data);
    data.hWnd = window;
    data.uID = 1;
    data.uFlags = NIF_ICON | NIF_INFO | NIF_TIP;
    data.dwInfoFlags = NIIF_INFO;
    data.hIcon = ::LoadIconA(nullptr, IDI_APPLICATION);
    (void)std::string("xsuite").copy(data.szTip, sizeof(data.szTip) - 1);
    (void)title.copy(data.szInfoTitle, sizeof(data.szInfoTitle) - 1); // the rest of the zeroed field ends it
    (void)text.copy(data.szInfo, sizeof(data.szInfo) - 1);

    const bool shown = ::Shell_NotifyIconA(NIM_ADD, &data);

    if (shown) {
        ::Sleep(NOTICE_MS);
        (void)::Shell_NotifyIconA(NIM_DELETE, &data);
    }
    (void)::DestroyWindow(window);
    return shown;
}

void xsuite::platform::wait_for_interrupt(void)
{
    interruption = ::CreateEventA(nullptr, TRUE, FALSE, nullptr);
    if (interruption == nullptr)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "no event to wait on");
    (void)::SetConsoleCtrlHandler(interrupted, TRUE);
    (void)::WaitForSingleObject(interruption, INFINITE);
    (void)::SetConsoleCtrlHandler(interrupted, FALSE);
    (void)::CloseHandle(interruption);
    interruption = nullptr;
}
