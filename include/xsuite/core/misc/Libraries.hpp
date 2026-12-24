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
##  @file Libraries.hpp

File Description:
##  Packages of libutils and libx
\**************************************************************/

#ifndef XSUITE_LIBRARIES_H
    #define XSUITE_LIBRARIES_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>                  // _nodiscard
    #include "../source/IPackageManager.hpp"    // xsuite::source::IPackageManager
    #include "../settings/Settings.hpp"         // xsuite::settings::Settings
    #include "MiscType.hpp"                     // xsuite::misc::Change, Overview, Tool
    #include <string>                           // std::string
    #include <vector>                           // std::vector

namespace xsuite::misc { // namespace start

//----------------------------------------------------------------//
/* CLASS */

/*
 * The packages of libutils and libx next to the library itself, which is installed like an application.
 * Rows: "" the library, "<package>"
*/
class Libraries {
    private:
        const xsuite::source::IPackageManager& _packages;
        const xsuite::settings::Settings& _settings;

        // ---------- Pre-Function -------- //
        // The installed one of the two channels, else the one of the chosen channel
        _nodiscard std::string package_(const std::string& library, const std::string& name) const;

    public:
        // ---------- Pre-Function -------- //
        _nodiscard xsuite::misc::Overview overview(const xsuite::misc::Tool tool) const;
        // Throws InvalidArgument with the reason when it can't be done
        _nodiscard xsuite::misc::Change change(const xsuite::misc::Request& request) const;

        // ---------- Constructor --------- //
        Libraries(const xsuite::source::IPackageManager& packages, const xsuite::settings::Settings& settings)
        : _packages{packages}, _settings{settings} { /* Nothing */ };
};

} // namespace end

#endif /* XSUITE_LIBRARIES_H */
