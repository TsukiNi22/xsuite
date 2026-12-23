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
##  @file StatusType.hpp

File Description:
##  What is known of an application on this computer
\**************************************************************/

#ifndef STATUSTYPE_H
    #define STATUSTYPE_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #include "../catalog/CatalogType.hpp"  // xsuite::catalog::Entry, Channel
    #include <x/suite/status/Status.hpp>   // x::suite::ServiceState
    #include <optional>                    // std::optional
    #include <cstdint>                     // std::uint64_t
    #include <string>                      // std::string
    #include <vector>                      // std::vector

namespace xsuite::status { // namespace start

//----------------------------------------------------------------//
/* ENUM */
enum class State {
    NotInstalled,
    NotReleased, // not installed, and no package of the channel is out for this computer
    UpToDate,
    Outdated,
    Unknown, // installed, the latest version isn't known
};

enum class Origin {
    Package, // of the package manager
    Source, // built from the sources by the hub
    Program, // what "<program> --version" answers: installed by hand
};

enum class IssueKind {
    ServiceFailed, // the unit of the service
    Silent, // the package is there, its program answers no version
    Journal, // an error line of the service
};

//----------------------------------------------------------------//
/* STRUCT */
struct Installed {
    std::string version;
    std::string package; // empty with Origin::Program
    xsuite::catalog::Channel channel = xsuite::catalog::Channel::Stable;
    xsuite::status::Origin origin = xsuite::status::Origin::Package;
};

struct Issue {
    xsuite::status::IssueKind kind = xsuite::status::IssueKind::Journal;
    std::string detail; // the unit, the program or the line
};

// What runs of an installed application and what it takes
struct Runtime {
    bool running = false;
    x::suite::ServiceState service = x::suite::ServiceState::None;
    bool failed = false; // the unit of the service
    std::vector<xsuite::status::Issue> issues;
    std::optional<std::uint64_t> size; // bytes on the disk, nullopt: unknown
};

struct AppView {
    xsuite::catalog::Entry entry;
    xsuite::catalog::Channel channel = xsuite::catalog::Channel::Stable; // the one followed
    std::optional<xsuite::status::Installed> installed;
    std::string latest; // of the channel, empty: unknown
    xsuite::status::State state = xsuite::status::State::NotInstalled;
    std::vector<x::suite::Asset> offline; // files of the bundle which install it, their url the file here
    bool needsNetwork = false; // the catalog is the one of the bundle, and nothing of it is there
};

} // namespace end

#endif /* STATUSTYPE_H */
