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
    #include <optional>                    // std::optional
    #include <string>                      // std::string

namespace xsuite::status { // namespace start

//----------------------------------------------------------------//
/* ENUM */
enum class State {
    NotInstalled,
    UpToDate,
    Outdated,
    Unknown, // installed, the latest version isn't known
};

enum class Origin {
    Package, // of the package manager
    Source, // built from the sources by the hub
    Program, // what "<program> --version" answers: installed by hand
};

//----------------------------------------------------------------//
/* STRUCT */
struct Installed {
    std::string version;
    std::string package; // empty with Origin::Program
    xsuite::catalog::Channel channel = xsuite::catalog::Channel::Stable;
    xsuite::status::Origin origin = xsuite::status::Origin::Package;
};

struct AppView {
    xsuite::catalog::Entry entry;
    xsuite::catalog::Channel channel = xsuite::catalog::Channel::Stable; // the one followed
    std::optional<xsuite::status::Installed> installed;
    std::string latest; // of the channel, empty: unknown
    xsuite::status::State state = xsuite::status::State::NotInstalled;
};

} // namespace end

#endif /* STATUSTYPE_H */
