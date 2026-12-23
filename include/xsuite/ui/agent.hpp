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
##  @file agent.hpp

File Description:
##  What runs in the background for the update policies
\**************************************************************/

#ifndef XSUITE_AGENT_H
    #define XSUITE_AGENT_H

//----------------------------------------------------------------//
/* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>              // _nodiscard
    #include "../core/policy/Round.hpp"     // xsuite::policy::Report, Policy
    #include "Context.hpp"                  // xsuite::ui::Context
    #include <x/design/Texts.hpp>           // x::design::Texts
    #include <filesystem>                   // std::filesystem::path
    #include <ostream>                      // std::ostream
    #include <string>                       // std::string
    #include <vector>                       // std::vector

namespace xsuite::ui { // namespace start

//----------------------------------------------------------------//
/* ENUM */
enum class Rounds {
    Periodic, // every policy but the automatic one
    Watching, // of the watching service
    Both, // where one task does everything
};

//----------------------------------------------------------------//
/* PROTOTYPE */

/* change */
// The policy of `text` ("notify", "scheduled mon 04:00") for `app`. Throws InvalidArgument when it isn't one
_nodiscard xsuite::policy::Policy asked_policy(xsuite::ui::Context& context, const std::string& app, const std::string& text);
// What the choice changes, to be shown before it is accepted
_nodiscard std::vector<std::string> policy_proposal(xsuite::ui::Context& context, const std::string& app,
    const xsuite::policy::Policy& policy, const x::design::Texts& texts);
// Keeps the policy and sets the units or the tasks of the computer. Throws InvalidArgument when refused
void set_policy(xsuite::ui::Context& context, const std::string& app, const xsuite::policy::Policy& policy);

/* rounds */
_nodiscard std::string report_text(const xsuite::policy::Report& report, const x::design::Texts& texts);
/*
 * Fetches the catalog then runs the rounds, each report printed and notified
 * Returns false when something couldn't be done
*/
bool run_agent(xsuite::ui::Context& context, const xsuite::ui::Rounds rounds, std::ostream& out, std::ostream& err);
// Rounds until no application is automatic any more; returns at once when another one already watches
_nodiscard int watch_agent(const std::filesystem::path& data, std::ostream& out, std::ostream& err);

} // namespace end

#endif /* XSUITE_AGENT_H */
