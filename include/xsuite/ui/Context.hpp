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
##  @file Context.hpp

File Description:
##  Everything a front-end needs, built from the system it runs on
\**************************************************************/

#ifndef XSUITE_CONTEXT_H
    #define XSUITE_CONTEXT_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>                       // _cold, _nodiscard
    #include "../platform/linux/PackageManager.hpp"  // xsuite::platform::PackageManager
    #include "../core/settings/Settings.hpp"         // xsuite::settings::Settings
    #include "../core/Hub.hpp"                       // xsuite::Hub
    #include <x/app/paths/Paths.hpp>                 // x::app::Paths
    #include <memory>                                // std::unique_ptr
    #include <string>                                // std::string
    #include <vector>                                // std::vector

namespace xsuite::ui { // namespace start

//----------------------------------------------------------------//
/* CLASS */

// The hub keeps references to the settings and the package manager: never moved
class Context {
    private:
        x::app::Paths _paths{"xsuite"};
        xsuite::settings::Settings _settings{_paths.config() / "settings.toml"};
        xsuite::platform::PackageManager _packages;
        std::vector<std::string> _problems; // found while starting
        std::unique_ptr<xsuite::Hub> _hub;

    public:
        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline xsuite::Hub& hub(void)                                       {return *this->_hub;};
        _nodiscard inline const x::app::Paths& paths(void) const                       {return this->_paths;};
        _nodiscard inline xsuite::settings::Settings& settings(void)                   {return this->_settings;};
        _nodiscard inline const xsuite::platform::PackageManager& packages(void) const {return this->_packages;};
        _nodiscard inline const std::vector<std::string>& problems(void) const         {return this->_problems;};

        // ---------- Constructor --------- //
        _cold Context();
        Context(const Context& other) = delete;
        Context& operator=(const Context& other) = delete;
};

} // namespace end

#endif /* XSUITE_CONTEXT_H */
