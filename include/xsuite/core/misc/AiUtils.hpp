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
##  @file AiUtils.hpp

File Description:
##  Skills, context and plugins of ai-utils
\**************************************************************/

#ifndef XSUITE_AIUTILS_H
    #define XSUITE_AIUTILS_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>                  // _nodiscard
    #include "../source/IPackageManager.hpp"    // xsuite::source::Runner
    #include "MiscType.hpp"                     // xsuite::misc::Change, Finder, Overview
    #include "Places.hpp"                       // xsuite::misc::Places
    #include <x/app/settings/access.hpp>        // x::app::Value
    #include <filesystem>                       // std::filesystem::path
    #include <optional>                         // std::optional
    #include <string>                           // std::string
    #include <vector>                           // std::vector

namespace xsuite::misc { // namespace start

//----------------------------------------------------------------//
/* CLASS */

/*
 * The local setup of ai-utils: its skills and context through its setup.sh, its plugins through Claude Code.
 * Rows: "" the clone, "<category>/", "<skill>", "context", "plugin:<name>"
*/
class AiUtils {
    private:
        const xsuite::misc::Places& _places;
        xsuite::source::Runner _runner;
        xsuite::misc::Finder _has;

        // ---------- Pre-Function -------- //
        _nodiscard x::app::Value ask_(xsuite::misc::Overview& overview, const std::vector<std::string>& arguments, bool& current) const; // a "--json" of a setup script
        _nodiscard bool skills_(xsuite::misc::Overview& overview, const std::filesystem::path& clone) const; // false: ai-utils is too old
        _nodiscard bool context_(xsuite::misc::Overview& overview, const std::filesystem::path& clone) const; // same
        void preview_(xsuite::misc::Change& change) const; // the dry run of its action
        void plugins_(xsuite::misc::Overview& overview, const std::optional<std::filesystem::path>& clone) const;
        void scripts_(xsuite::misc::Change& change, const std::filesystem::path& clone, const std::vector<std::string>& names) const; // through setup.sh
        void plugin_(xsuite::misc::Change& change, const std::vector<std::string>& names) const; // through claude
        void fetch_(xsuite::misc::Change& change) const; // the clone

    public:
        // ---------- Pre-Function -------- //
        _nodiscard xsuite::misc::Overview overview(void) const;
        // Throws InvalidArgument with the reason when it can't be done
        _nodiscard xsuite::misc::Change change(const xsuite::misc::Request& request) const;

        // ---------- Constructor --------- //
        AiUtils(const xsuite::misc::Places& places, xsuite::source::Runner runner, xsuite::misc::Finder has)
        : _places{places}, _runner{std::move(runner)}, _has{std::move(has)} { /* Nothing */ };
};

} // namespace end

#endif /* XSUITE_AIUTILS_H */
