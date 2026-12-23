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

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/platform/linux/desktop.hpp"
#include "xsuite/platform/linux/launch.hpp"
#include <unistd.h>
#include <csignal>
#include <cerrno>
#include <array>

// Written by the handler, read by the wait
static std::array<int, 2> interruption = {-1, -1};

static void interrupted(const int)
{
    const char byte = 1;
    const ssize_t written = ::write(interruption[1], &byte, 1);

    (void)written;
}

void xsuite::platform::open_url(const std::string& url)
{
    xsuite::platform::run_detached({"xdg-open", url});
}

void xsuite::platform::wait_for_interrupt(void)
{
    struct sigaction action = {};
    struct sigaction interrupt = {};
    struct sigaction terminate = {};
    char byte = 0;

    if (::pipe(interruption.data()) != 0) // xstyle: ignore LU-SYSCALL (utils::encapsulation::Pipe only holds ends, opens none)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "no pipe to wait on");
    action.sa_handler = interrupted;
    (void)::sigaction(SIGINT, &action, &interrupt);
    (void)::sigaction(SIGTERM, &action, &terminate);
    while (::read(interruption[0], &byte, 1) < 0 && errno == EINTR);
    // A second Ctrl+C ends at once
    (void)::sigaction(SIGINT, &interrupt, nullptr);
    (void)::sigaction(SIGTERM, &terminate, nullptr);
    (void)::close(interruption[0]);
    (void)::close(interruption[1]);
}
