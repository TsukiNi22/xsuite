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

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/platform/linux/launch.hpp"
#include <sys/wait.h>
#include <functional>
#include <unistd.h>
#include <spawn.h>
#include <fcntl.h>
#include <csignal>
#include <cstring>
#include <cerrno>
#include <string>
#include <thread>
#include <vector>

// Ends of the wait of a program, the interrupted calls done again
static int wait_for(const pid_t pid)
{
    int status = 0;

    while (::waitpid(pid, &status, 0) < 0) {
        if (errno != EINTR) return -1;
    }
    if (WIFEXITED(status)) return WEXITSTATUS(status);
    return WIFSIGNALED(status) ? 128 + WTERMSIG(status) : -1;
}

// Spawns the program of the PATH (or of the path given)
static pid_t spawn(const std::vector<std::string>& command, const posix_spawn_file_actions_t* files,
    const posix_spawnattr_t* attributes)
{
    std::vector<std::string> words = command;
    std::vector<char*> argv;
    pid_t pid = 0;

    if (words.empty())
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "no program to start");
    for (std::string& word: words)
        argv.push_back(word.data());
    argv.push_back(nullptr);

    const int error = ::posix_spawnp(&pid, argv.front(), files, attributes, argv.data(), environ);

    if (error != 0) {
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument,
            "cannot start " + command.front() + ": " + std::strerror(error));
    }
    return pid;
}

int xsuite::platform::run_attached(const std::vector<std::string>& command)
{
    struct sigaction ignore = {};
    struct sigaction interrupt = {};
    struct sigaction quit = {};
    posix_spawnattr_t attributes;
    sigset_t defaults;

    // Ctrl+C is for the program: the hub waits for its end
    ignore.sa_handler = SIG_IGN;
    (void)::sigaction(SIGINT, &ignore, &interrupt);
    (void)::sigaction(SIGQUIT, &ignore, &quit);
    (void)::sigemptyset(&defaults);
    (void)::sigaddset(&defaults, SIGINT);
    (void)::sigaddset(&defaults, SIGQUIT);
    (void)::posix_spawnattr_init(&attributes);
    (void)::posix_spawnattr_setsigdefault(&attributes, &defaults);
    (void)::posix_spawnattr_setflags(&attributes, POSIX_SPAWN_SETSIGDEF);

    const std::function<void(void)> giveBack = [&interrupt, &quit, &attributes](void) {
        (void)::posix_spawnattr_destroy(&attributes);
        (void)::sigaction(SIGINT, &interrupt, nullptr);
        (void)::sigaction(SIGQUIT, &quit, nullptr);
    };

    try {
        const int code = wait_for(spawn(command, nullptr, &attributes));
        giveBack();
        return code;
    } catch (const utils::exception::IException&) {
        giveBack();
        throw;
    }
}

void xsuite::platform::run_detached(const std::vector<std::string>& command)
{
    posix_spawn_file_actions_t files;
    posix_spawnattr_t attributes;

    (void)::posix_spawn_file_actions_init(&files);
    (void)::posix_spawn_file_actions_addopen(&files, STDIN_FILENO, "/dev/null", O_RDONLY, 0);
    (void)::posix_spawn_file_actions_addopen(&files, STDOUT_FILENO, "/dev/null", O_WRONLY, 0);
    (void)::posix_spawn_file_actions_adddup2(&files, STDOUT_FILENO, STDERR_FILENO);
    (void)::posix_spawnattr_init(&attributes);
    (void)::posix_spawnattr_setflags(&attributes, POSIX_SPAWN_SETSID);

    const std::function<void(void)> destroy = [&files, &attributes](void) {
        (void)::posix_spawn_file_actions_destroy(&files);
        (void)::posix_spawnattr_destroy(&attributes);
    };

    try {
        const pid_t pid = spawn(command, &files, &attributes);
        std::thread([pid](void) {(void)wait_for(pid);}).detach(); // no zombie while the hub lives
        destroy();
    } catch (const utils::exception::IException&) {
        destroy();
        throw;
    }
}
