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
##  @file Scheduler.hpp

File Description:
##  The systemd user units which run the agent
\**************************************************************/

#ifndef XSUITE_PLATFORM_SCHEDULER_H
    #define XSUITE_PLATFORM_SCHEDULER_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>                    // _cold, _nodiscard
    #include "../../core/policy/PolicyType.hpp"   // xsuite::policy::Timing
    #include <x/app/service/Service.hpp>          // x::app::Service
    #include <filesystem>                         // std::filesystem::path
    #include <string>                             // std::string
    #include <vector>                             // std::vector

namespace xsuite::platform { // namespace start

//----------------------------------------------------------------//
/* CLASS */

/*
 * xsuite-agent.timer starts xsuite-agent.service for the periodic check and the scheduled updates,
 * xsuite-watch.service keeps watching for the automatic ones. What no policy needs is removed
*/
class Scheduler {
    private:
        std::filesystem::path _program; // xsuite, absolute
        std::string _systemctl;
        x::app::Service _agent;
        x::app::Service _watch;
        // ---------- Pre-Function -------- //
        _nodiscard std::filesystem::path timer_(void) const;
        void systemctl_(const std::vector<std::string>& arguments) const; // throws InvalidArgument when refused
        void removeAgent_(void) const;

    public:
        // ---------- Pre-Function -------- //
        _nodiscard std::vector<std::string> preview(const xsuite::policy::Timing& timing) const; // what apply writes, empty: it removes all
        _nodiscard std::string timerText(const xsuite::policy::Timing& timing) const;
        void apply(const xsuite::policy::Timing& timing) const; // throws

        // ---------- Constructor --------- //
        _cold explicit Scheduler(std::filesystem::path program, std::string systemctl = "systemctl");
};

} // namespace end

#endif /* XSUITE_PLATFORM_SCHEDULER_H */
