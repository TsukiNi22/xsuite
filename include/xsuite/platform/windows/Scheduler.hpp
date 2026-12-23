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
##  The background work of the update policies, a task of the Windows Task Scheduler
\**************************************************************/

#ifndef XSUITE_PLATFORM_SCHEDULER_H
    #define XSUITE_PLATFORM_SCHEDULER_H

//----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>                  // _cold, _nodiscard
    #include "../../core/policy/PolicyType.hpp" // xsuite::policy::Timing
    #include <filesystem>                       // std::filesystem::path
    #include <string>                           // std::string
    #include <vector>                           // std::vector

namespace xsuite::platform { // namespace start

//----------------------------------------------------------------//
/* CLASS */

/*
 * One task, "xsuite-agent", runs every policy: each quarter of an hour when something is scheduled or
 * automatic, else at the check interval. Without a policy it is removed
*/
class Scheduler {
    private:
        std::filesystem::path _program; // xsuite, absolute
        std::string _schtasks;
        // ---------- Pre-Function -------- //
        _nodiscard std::vector<std::string> arguments_(const xsuite::policy::Timing& timing) const; // empty: no task

    public:
        // ---------- Pre-Function -------- //
        _nodiscard std::vector<std::string> preview(const xsuite::policy::Timing& timing) const; // what apply creates, empty: it removes all
        void apply(const xsuite::policy::Timing& timing) const; // throws

        // ---------- Constructor --------- //
        _cold explicit Scheduler(std::filesystem::path program, std::string schtasks = "schtasks.exe");
};

} // namespace end

#endif /* XSUITE_PLATFORM_SCHEDULER_H */
