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
##  @file PanelType.hpp

File Description:
##  What the panel shows and is asked: state, proposal and requests
\**************************************************************/

#ifndef XSUITE_PANELTYPE_H
    #define XSUITE_PANELTYPE_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #include "../../core/status/StatusType.hpp"  // xsuite::status::AppView, Runtime
    #include "../../core/misc/MiscType.hpp"      // xsuite::misc::Overview
    #include <optional>                          // std::optional
    #include <cstdint>                           // std::uint64_t
    #include <string>                            // std::string
    #include <vector>                            // std::vector
    #include <map>                               // std::map

namespace xsuite::panel { // namespace start

//----------------------------------------------------------------//
/* ENUM */

// What a button asks
enum class Request {
    Install, // from a package
    Build, // from the sources
    Update,
    UpdateAll,
    Remove,
    Rollback,
};

//----------------------------------------------------------------//
/* STRUCT */
struct State {
    std::vector<xsuite::status::AppView> views;
    std::map<std::string, xsuite::status::Runtime> runtimes; // by name, of the installed ones
    std::map<std::string, std::string> policies; // by name, of the installed ones: "manual", "scheduled 04:00"...
    std::vector<std::string> problems;
    bool stale = false; // the catalog is old enough to be fetched again
    std::string task; // under way: "refresh", "misc" or "apply", empty: none
    std::vector<std::string> log; // of the changes under way, or of the last ones
    std::optional<bool> succeeded; // of the last changes
    std::optional<xsuite::misc::Overview> misc; // the Miscellaneous section, nullopt: never asked, the tools are slow
};

struct Proposal {
    std::uint64_t id = 0; // to accept, 0: nothing can be
    std::string title;
    std::vector<std::string> lines; // the commands, or why it isn't possible
};

} // namespace end

#endif /* XSUITE_PANELTYPE_H */
