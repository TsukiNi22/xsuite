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
##  @file PackageManager.hpp

File Description:
##  The package managers of the Linux distributions
\**************************************************************/

#ifndef XSUITE_PACKAGEMANAGER_H
    #define XSUITE_PACKAGEMANAGER_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>                       // _cold, _nodiscard
    #include "../../core/source/IPackageManager.hpp" // xsuite::source::IPackageManager, Runner
    #include <optional>                              // std::optional
    #include <string>                                // std::string

namespace xsuite::platform { // namespace start

//----------------------------------------------------------------//
/* ENUM */
enum class PackageTool {
    None,
    Dnf,
    Apt,
    Pacman,
};

//----------------------------------------------------------------//
/* PROTOTYPE */
_cold _nodiscard xsuite::platform::PackageTool detect_package_tool(void); // of this computer
_nodiscard xsuite::source::Runner system_runner(void); // the program of the PATH, its errors dropped

//----------------------------------------------------------------//
/* CLASS */
class PackageManager final: public xsuite::source::IPackageManager {
    private:
        xsuite::platform::PackageTool _tool;
        xsuite::source::Runner _runner;

    public:
        // ---------- Pre-Function -------- //
        _nodiscard std::string name(void) const override;
        _nodiscard std::optional<std::string> installed(const std::string& package) const override;

        // ---------- Constructor --------- //
        explicit PackageManager(const xsuite::platform::PackageTool tool = xsuite::platform::detect_package_tool(),
            xsuite::source::Runner runner = xsuite::platform::system_runner());
};

} // namespace end

#endif /* XSUITE_PACKAGEMANAGER_H */
