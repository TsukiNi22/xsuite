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
##  @file IPackageManager.hpp

File Description:
##  The package manager of the system, as the core sees it
\**************************************************************/

#ifndef IPACKAGEMANAGER_H
    #define IPACKAGEMANAGER_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>            // _nodiscard
    #include <x/app/process/Command.hpp>  // x::app::CommandResult
    #include <functional>                 // std::function
    #include <optional>                   // std::optional
    #include <string>                     // std::string
    #include <vector>                     // std::vector

namespace xsuite::source { // namespace start

//----------------------------------------------------------------//
/* TYPEDEF */

// Runs a program which only answers: <program, arguments>
using Runner = std::function<x::app::CommandResult(const std::string&, const std::vector<std::string>&)>;

//----------------------------------------------------------------//
/* CLASS */
class IPackageManager {
    public:
        // ---------- Pre-Function -------- //
        _nodiscard virtual std::string name(void) const = 0; // "dnf", "apt", "pacman", empty: none
        _nodiscard virtual std::optional<std::string> installed(const std::string& package) const = 0; // version and build

        // ----------- Destructor --------- //
        virtual ~IPackageManager() = default;
};

} // namespace end

#endif /* IPACKAGEMANAGER_H */
