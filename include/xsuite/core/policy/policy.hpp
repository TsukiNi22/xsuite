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
##  @file policy.hpp

File Description:
##  Names, times and needs of the update policies
\**************************************************************/

#ifndef XSUITE_POLICY_H
    #define XSUITE_POLICY_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include "PolicyType.hpp"   // xsuite::policy::Policy, Schedule, Timing
    #include <string_view>      // std::string_view
    #include <optional>         // std::optional
    #include <chrono>           // std::chrono::local_seconds
    #include <string>           // std::string
    #include <vector>           // std::vector

namespace xsuite::policy { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

/* text */
_nodiscard std::string mode_name(const xsuite::policy::Mode mode); // "manual", "notify", "scheduled", "triggered", "automatic"
_nodiscard std::optional<xsuite::policy::Mode> parse_mode(const std::string_view name);
_nodiscard std::optional<xsuite::policy::Schedule> parse_schedule(const std::string_view text); // "HH:MM" or "mon HH:MM"
_nodiscard std::string schedule_text(const xsuite::policy::Schedule& schedule);
_nodiscard std::string policy_text(const xsuite::policy::Policy& policy); // "scheduled mon 04:00"
// The inverse of policy_text; "scheduled" without a time keeps the one of `kept`
_nodiscard std::optional<xsuite::policy::Policy> parse_policy(const std::string_view text, const xsuite::policy::Policy& kept);

/* time */
_nodiscard std::chrono::local_seconds local_now(void); // of the computer
// The last time of the schedule which is not after `now`
_nodiscard std::chrono::local_seconds last_occurrence(const xsuite::policy::Schedule& schedule, const std::chrono::local_seconds now);

/* needs */
// `check_hours`: between two checks of the catalog, at least 1 is used
_nodiscard xsuite::policy::Timing needed_timing(const std::vector<xsuite::policy::Policy>& policies, const int check_hours);

} // namespace end

#endif /* XSUITE_POLICY_H */
