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
##  @file Places.hpp

File Description:
##  Folders of the tools on this computer
\**************************************************************/

#ifndef XSUITE_PLACES_H
    #define XSUITE_PLACES_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>                   // _nodiscard
    #include <x/app/environment.hpp>             // x::app::Environment
    #include <filesystem>                        // std::filesystem::path
    #include <optional>                          // std::optional
    #include <string>                            // std::string

namespace xsuite::misc { // namespace start

//----------------------------------------------------------------//
/* STRUCT */

// Where the tools of the user are: everything is read from these, so a test gives its own
struct Places {
    std::filesystem::path home;
    std::filesystem::path claude; // folder of Claude Code
    std::filesystem::path claudeJson; // its file of the MCP servers
    std::filesystem::path desktop; // file of the MCP servers of Claude Desktop
    std::filesystem::path codeMode; // data folder of code mode
    std::filesystem::path skills; // clone of ai-utils made by its setup
    std::filesystem::path chosen; // ai-utils folder of the settings, empty: none
    std::filesystem::path data; // of xsuite
};

//----------------------------------------------------------------//
/* PROTOTYPE */

// The same variables as ai-utils and Claude Code: HOME, CLAUDE_CONFIG_DIR, CODEMODE_HOME, SKILLS_HOME...
_nodiscard xsuite::misc::Places read_places(const x::app::Environment& environment, const std::filesystem::path& home,
    const std::filesystem::path& data, const std::filesystem::path& chosen = {});
// The clone of ai-utils: the chosen one, the one of its setup, or the one the installed skills link to
_nodiscard std::optional<std::filesystem::path> ai_utils_folder(const xsuite::misc::Places& places);

} // namespace end

#endif /* XSUITE_PLACES_H */
