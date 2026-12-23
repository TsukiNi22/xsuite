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
##  @file Round.hpp

File Description:
##  One round of the agent: what each policy asks for now
\**************************************************************/

#ifndef XSUITE_ROUND_H
    #define XSUITE_ROUND_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>              // _nodiscard
    #include "../status/StatusType.hpp"     // xsuite::status::AppView
    #include "PolicyType.hpp"               // xsuite::policy::Policy
    #include "AgentState.hpp"               // xsuite::policy::AgentState, Memory
    #include <functional>                   // std::function
    #include <chrono>                       // std::chrono::local_seconds
    #include <string>                       // std::string
    #include <vector>                       // std::vector

namespace xsuite::policy { // namespace start

//----------------------------------------------------------------//
/* ENUM */
enum class Step {
    Nothing,
    Notify,
    Update,
};

enum class News {
    Available, // a new version waits for the user
    Updated,
    Failed, // the update couldn't be done on its own
};

//----------------------------------------------------------------//
/* STRUCT */
struct Report {
    std::string app;
    std::string version;
    xsuite::policy::News news = xsuite::policy::News::Available;
    std::string detail; // why it failed
};

// What the round asks to the hub and the computer
struct Hooks {
    std::function<xsuite::policy::Policy(const std::string&)> policy; // of an application
    std::function<bool(const xsuite::status::AppView&)> wants; // an update is possible
    std::function<std::string(const xsuite::status::AppView&)> update; // empty: done, else why not
};

//----------------------------------------------------------------//
/* PROTOTYPE */

// Never updated on its own: the application has its own update, which asks before it restarts
_nodiscard inline bool is_handed_over(const std::string& app) {return app == "xcluster";};
_nodiscard xsuite::policy::Step decide(const xsuite::policy::Policy& policy, const xsuite::status::AppView& view,
    const bool wants, const xsuite::policy::Memory& memory, const std::chrono::local_seconds now);
// `watching`: the applications of the watching service, else all the other ones
_nodiscard std::vector<xsuite::policy::Report> run_round(const std::vector<xsuite::status::AppView>& views,
    const xsuite::policy::Hooks& hooks, xsuite::policy::AgentState& state, const std::chrono::local_seconds now,
    const bool watching);

} // namespace end

#endif /* XSUITE_ROUND_H */
