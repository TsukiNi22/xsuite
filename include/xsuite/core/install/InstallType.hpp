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
##  @file InstallType.hpp

File Description:
##  What an installation, an update, a removal or a rollback will do, and what is remembered of it
\**************************************************************/

#ifndef XSUITE_INSTALLTYPE_H
    #define XSUITE_INSTALLTYPE_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #include "../source/SourceType.hpp"  // xsuite::source::Actions
    #include <filesystem>                // std::filesystem::path
    #include <optional>                  // std::optional
    #include <string>                    // std::string
    #include <vector>                    // std::vector

namespace xsuite::install { // namespace start

//----------------------------------------------------------------//
/* ENUM */
enum class Operation {
    Install,
    Update, // newer release, or change of channel
    Remove,
    Rollback,
};

//----------------------------------------------------------------//
/* STRUCT */
struct Target {
    std::string version;
    std::string package; // empty: built from the sources
};

struct Record {
    std::optional<std::string> built; // version of the build from the sources in use
    std::optional<xsuite::install::Target> previous; // where a rollback goes
};

struct Note {
    std::string key; // of a text
    std::string value; // of its "{value}" place
};

struct Plan {
    xsuite::install::Operation operation = xsuite::install::Operation::Install;
    std::string app;
    std::string from; // installed version, empty: none
    std::string to; // expected version, empty: removed
    std::string package; // afterwards, empty: built from the sources or removed
    xsuite::source::Actions actions;
    std::vector<std::filesystem::path> cleanBefore; // removed first, and again when it fails
    std::vector<std::filesystem::path> folders; // created before the actions
    std::vector<std::filesystem::path> cleanAfter; // removed once everything succeeded
    std::vector<xsuite::install::Note> notes; // to read before accepting
    xsuite::install::Record record; // written once everything succeeded, empty: forgotten
    bool offline = false; // from the files of the bundle, even past the date of its catalog
};

struct Outcome {
    bool ok = false;
    bool refused = false; // the rights were refused
    std::string message; // why it failed, or what couldn't be tidied
};

} // namespace end

#endif /* INSTALLTYPE_H */
