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
##  @file PolicyType.hpp

File Description:
##  When an application is updated without being asked
\**************************************************************/

#ifndef POLICYTYPE_H
    #define POLICYTYPE_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #include <string>  // std::string
    #include <vector>  // std::vector

namespace xsuite::policy { // namespace start

//----------------------------------------------------------------//
/* ENUM */
enum class Mode {
    Manual, // never on its own
    Notify, // told once about each new version
    Scheduled, // updated at the chosen time
    Triggered, // updated when the periodic check sees a release
    Automatic, // updated by a service of the user which keeps watching
};

//----------------------------------------------------------------//
/* STRUCT */

// Local time of an update
struct Schedule {
    int day = -1; // 0: Sunday ... 6: Saturday, -1: every day
    int hour = 4;
    int minute = 0;
};

struct Policy {
    xsuite::policy::Mode mode = xsuite::policy::Mode::Manual;
    xsuite::policy::Schedule at; // used by Mode::Scheduled
};

// What the computer must run for the policies of every application
struct Timing {
    int hours = 0; // of the periodic check, 0: none
    std::vector<std::string> calendar; // of the scheduled ones, systemd form: "Mon *-*-* 04:00:00"
    bool watch = false; // the service which keeps watching
};

} // namespace end

#endif /* POLICYTYPE_H */
