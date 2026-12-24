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
##  @file MiscType.hpp

File Description:
##  Types of the Miscellaneous section
\**************************************************************/

#ifndef XSUITE_MISCTYPE_H
    #define XSUITE_MISCTYPE_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #include "../install/InstallType.hpp"  // xsuite::install::Plan, Note
    #include "../source/SourceType.hpp"    // xsuite::source::Action, Actions
    #include <filesystem>                  // std::filesystem::path
    #include <functional>                  // std::function
    #include <string>                      // std::string
    #include <vector>                      // std::vector

namespace xsuite::misc { // namespace start

//----------------------------------------------------------------//
/* ENUM */

// The four things of the Miscellaneous section
enum class Tool {
    AiUtils,
    Libutils,
    Libx,
    CodeMode,
};

enum class Operation {
    Install,
    Update,
    Remove,
    Hide, // an MCP server behind code mode
    Show, // and back where it was
    Undo, // one entry of the history
};

enum class State {
    Installed,
    Partial,
    Missing,
    Direct, // a server the agents see
    Hidden, // a server behind code mode
    Conflict, // something else of that name: never touched
    Unavailable, // this computer can't
    Info, // nothing to do with it
    Undone, // an entry of the history already undone
};

//----------------------------------------------------------------//
/* STRUCT */

// One line of the section
struct Row {
    xsuite::misc::Tool tool = xsuite::misc::Tool::AiUtils;
    std::string group; // "tool", "categories", "skills", "context", "plugins", "packages", "servers", "gain", "history"
    std::string name; // empty: the tool as a whole
    xsuite::misc::State state = xsuite::misc::State::Info;
    std::string detail; // version, description, numbers: as the tool gives it
    std::vector<xsuite::misc::Operation> operations; // what can be asked about it
};

struct Overview {
    std::vector<xsuite::misc::Row> rows;
    std::vector<xsuite::install::Note> notes; // what is missing here, warnings
};

struct Request {
    xsuite::misc::Tool tool = xsuite::misc::Tool::AiUtils;
    xsuite::misc::Operation operation = xsuite::misc::Operation::Install;
    std::vector<std::string> names; // of rows, empty: the tool as a whole
};

// What a request would do, to read before accepting it
struct Change {
    xsuite::misc::Request request;
    xsuite::install::Plan plan; // the actions, run like those of an application
    std::vector<std::string> lines; // what the tool itself says it would do
    std::vector<std::filesystem::path> files; // of the user, saved before
    std::vector<std::filesystem::path> folders; // of the user which are removed: saved before, put back by the undo
    xsuite::source::Actions undo; // what reverses the actions, none: only the saved files
};

//----------------------------------------------------------------//
/* TYPEDEF */

// true: the program is on this computer
using Finder = std::function<bool(const std::string&)>;

} // namespace end

#endif /* XSUITE_MISCTYPE_H */
