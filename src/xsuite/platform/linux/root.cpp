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
##  @file root.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/platform/linux/PackageManager.hpp"
#include "xsuite/platform/linux/root.hpp"
#include "xsuite/platform/root.hpp"
#include <system_error>
#include <filesystem>
#include <sys/stat.h>
#include <optional>
#include <unistd.h>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <fcntl.h>
#include <cerrno>
#include <memory>
#include <string>
#include <array>

static constexpr std::size_t BLOCK = 64 * 1024; // bytes copied at once

// A file descriptor closed with this object
class Descriptor {
    private:
        int _fd;

    public:
        // ------------ Function ---------- //
        _nodiscard inline int fd(void) const {return this->_fd;};

        // ------------ Operator ---------- //
        Descriptor& operator=(const Descriptor&) = delete;

        // ---------- Constructor --------- //
        explicit Descriptor(const int fd): _fd{fd} { /* Nothing */ };
        Descriptor(const Descriptor&) = delete;

        // ----------- Destructor --------- //
        ~Descriptor();
};

Descriptor::~Descriptor()
{
    if (this->_fd >= 0) (void)::close(this->_fd);
}

static bool write_all(const int fd, const char* data, const std::size_t size)
{
    for (std::size_t done = 0; done < size;) {
        const ::ssize_t put = ::write(fd, data + done, size - done);

        if (put < 0 && errno == EINTR) continue;
        if (put <= 0) return false;
        done += static_cast<std::size_t>(put);
    }
    return true;
}

bool xsuite::platform::copy_regular(const std::filesystem::path& from, const std::filesystem::path& to,
    const std::uint64_t limit)
{
    // O_NONBLOCK: a pipe put there by the user doesn't hold root
    const Descriptor in(::open(from.c_str(), O_RDONLY | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC));
    struct ::stat status{};

    if (in.fd() < 0 || ::fstat(in.fd(), &status) != 0 || !S_ISREG(status.st_mode)
        || static_cast<std::uint64_t>(status.st_size) > limit) return false;

    const Descriptor out(::open(to.c_str(), O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0600));
    std::array<char, BLOCK> block{};
    std::uint64_t total = 0;

    if (out.fd() < 0) return false;
    while (true) {
        const ::ssize_t got = ::read(in.fd(), block.data(), block.size());

        if (got == 0) return true; // end of the file
        if (got < 0 && errno == EINTR) continue;
        if (got < 0) return false;
        total += static_cast<std::uint64_t>(got);
        // It may have grown since it was measured
        if (total > limit || !write_all(out.fd(), block.data(), static_cast<std::size_t>(got))) return false;
    }
}

bool xsuite::platform::is_root_controlled(const std::filesystem::path& file)
{
    std::error_code error;
    std::filesystem::path part = std::filesystem::canonical(file, error);

    if (error) return false;
    while (true) {
        struct ::stat status{};

        if (::stat(part.c_str(), &status) != 0 || status.st_uid != 0 || (status.st_mode & (S_IWGRP | S_IWOTH)) != 0)
            return false;
        if (part == part.root_path()) return true;
        part = part.parent_path();
    }
}

std::optional<xsuite::install::RootHost> xsuite::platform::root_host(std::string key)
{
    const xsuite::platform::PackageTool tool = xsuite::platform::detect_package_tool();
    xsuite::install::RootHost host;

    switch (tool) {
        case xsuite::platform::PackageTool::Dnf:    host.target = xsuite::bundle::Target::Dnf;    break;
        case xsuite::platform::PackageTool::Apt:    host.target = xsuite::bundle::Target::Apt;    break;
        case xsuite::platform::PackageTool::Pacman: host.target = xsuite::bundle::Target::Pacman; break;
        default:                                    return std::nullopt;
    }

    const std::shared_ptr<const xsuite::platform::PackageManager> packages = std::make_shared<const xsuite::platform::PackageManager>(tool);

    host.key = std::move(key);
    host.installed = [packages](const std::string& package) {return packages->installed(package);};
    host.query = xsuite::platform::system_runner();
    host.run = xsuite::install::system_executor(std::nullopt);
    host.copy = xsuite::platform::copy_regular;
    return host;
}
