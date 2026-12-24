/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 24/12/2026 by @author TsukiNi

File Name:
##  @file Misc.hpp

File Description:
##  The Miscellaneous section as one
\**************************************************************/

#ifndef XSUITE_MISC_H
    #define XSUITE_MISC_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>                  // _nodiscard
    #include "../source/IPackageManager.hpp"    // xsuite::source::IPackageManager, Runner
    #include "../install/Installer.hpp"         // xsuite::install::Installer, Executor, Outcome
    #include "../settings/Settings.hpp"         // xsuite::settings::Settings
    #include "Libraries.hpp"                    // xsuite::misc::Libraries
    #include "CodeMode.hpp"                     // xsuite::misc::CodeMode
    #include "MiscType.hpp"                     // xsuite::misc::Change, Overview, Request
    #include "History.hpp"                      // xsuite::misc::History
    #include "AiUtils.hpp"                      // xsuite::misc::AiUtils
    #include "Places.hpp"                       // xsuite::misc::Places
    #include <optional>                         // std::optional
    #include <vector>                           // std::vector

namespace xsuite::misc { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

// Runs a program which only answers, on every system: bounded in time, its errors dropped
_nodiscard xsuite::source::Runner program_runner(void);

//----------------------------------------------------------------//
/* CLASS */

// The Miscellaneous section: ai-utils, the packages of libutils and libx, code mode
class Misc {
    private:
        xsuite::misc::Places _places;
        xsuite::misc::AiUtils _aiUtils;
        xsuite::misc::Libraries _libraries;
        xsuite::misc::CodeMode _codeMode;
        xsuite::misc::History _history;

    public:
        // ---------- Function ------------ //
        // The changes made, the newest first: no tool is asked
        _nodiscard inline std::vector<xsuite::misc::Row> history(void) const {return this->_history.rows();};

        // ---------- Pre-Function -------- //
        // One tool or all of them, with their history
        _nodiscard xsuite::misc::Overview overview(const std::optional<xsuite::misc::Tool> tool = std::nullopt) const;
        // The preview of a request, nothing is written. Throws InvalidArgument with the reason when it can't be done
        _nodiscard xsuite::misc::Change change(const xsuite::misc::Request& request) const;
        // Saves what it writes, runs it like the plan of an application, checks it
        _nodiscard xsuite::install::Outcome apply(const xsuite::misc::Change& change, xsuite::install::Installer& installer,
            const xsuite::install::Executor& executor, const x::app::OutputLine& line = {});

        // ----------- Constructor -------- //
        Misc(xsuite::misc::Places places, const xsuite::source::IPackageManager& packages,
            const xsuite::settings::Settings& settings, const xsuite::source::Runner& runner, const xsuite::misc::Finder& has)
        : _places{std::move(places)}, _aiUtils{_places, runner, has}, _libraries{packages, settings},
          _codeMode{_places, runner, has}, _history{_places.data / "misc" / "backups"} { /* Nothing */ };
        Misc(const Misc&) = delete;
        Misc& operator=(const Misc&) = delete;
};

} // namespace end

#endif /* XSUITE_MISC_H */
