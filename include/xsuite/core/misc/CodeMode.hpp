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
##  @file CodeMode.hpp

File Description:
##  Registration of code mode and the MCP servers behind it
\**************************************************************/

#ifndef XSUITE_CODEMODE_H
    #define XSUITE_CODEMODE_H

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
    #include <map>                              // std::map

namespace xsuite::misc { // namespace start

//----------------------------------------------------------------//
/* CLASS */

/*
 * Code mode of ai-utils: its MCP server, the other servers put behind it, and what it saved.
 * Only the names of the servers are read: their configs may hold secrets, never shown.
 * Rows: "" code mode itself, "<server>", and the gain
*/
class CodeMode {
    private:
        const xsuite::misc::Places& _places;
        xsuite::source::Runner _runner;
        xsuite::misc::Finder _has;

        // ---------- Pre-Function -------- //
        _nodiscard std::optional<std::filesystem::path> script_(void) const; // codemode.py
        _nodiscard std::string python_(void) const; // empty: none
        _nodiscard bool registered_(void) const; // Claude Code knows its server
        _nodiscard std::optional<x::app::Value> status_(std::vector<xsuite::install::Note>& notes) const; // nothing: a note says why
        void rows_(xsuite::misc::Overview& overview, const std::optional<x::app::Value>& status) const;
        _nodiscard xsuite::source::Action command_(const std::vector<std::string>& arguments) const;
        _nodiscard xsuite::source::Action hide_(const std::vector<std::string>& names, const std::map<std::string, std::string>& clients) const; // the setup which puts them behind code mode
        _nodiscard xsuite::source::Action show_(const std::vector<std::string>& names) const; // and gives them back

    public:
        // ---------- Pre-Function -------- //
        _nodiscard xsuite::misc::Overview overview(void) const;
        // Throws InvalidArgument with the reason when it can't be done
        _nodiscard xsuite::misc::Change change(const xsuite::misc::Request& request) const;
        // The servers of the request which are not where it wanted them, empty: all of them are
        _nodiscard std::string left(const xsuite::misc::Request& request) const;

        // ---------- Constructor --------- //
        CodeMode(const xsuite::misc::Places& places, xsuite::source::Runner runner, xsuite::misc::Finder has)
        : _places{places}, _runner{std::move(runner)}, _has{std::move(has)} { /* Nothing */ };
};

} // namespace end

#endif /* XSUITE_CODEMODE_H */
