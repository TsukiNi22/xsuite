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
    #include "../core/settings/Settings.hpp"         // xsuite::settings::Settings
    #include "../core/install/Installer.hpp"         // xsuite::install::Installer, Records
    #include "../core/install/Planner.hpp"           // xsuite::install::Planner
    #include "../core/install/launch.hpp"            // xsuite::install::LaunchCommand, launch_command
    #include "../platform/platform.hpp"              // xsuite::platform::PackageManager, system_probes
    #include "../core/misc/Misc.hpp"                 // xsuite::misc::Misc
    #include "../core/Hub.hpp"                       // xsuite::Hub
    #include <x/app/log/AuditLog.hpp>                // x::app::AuditLog
    #include <x/app/paths/Paths.hpp>                 // x::app::Paths
    #include <filesystem>                            // std::filesystem::path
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
        xsuite::status::Probes _probes = xsuite::platform::system_probes(this->_packages, this->_paths.data());
        xsuite::install::Records _records{_paths.data() / "installs.json"};
        xsuite::install::Planner _planner{_packages, _records, _paths.data()};
        x::app::AuditLog _log{_paths.logs()};
        xsuite::install::Installer _installer{_paths.data(), _records, &_log};
        std::vector<std::string> _problems; // found while starting
        std::unique_ptr<xsuite::Hub> _hub;
        std::filesystem::path _bundle; // folder of the offline bundle in use, empty: none
        std::unique_ptr<xsuite::misc::Misc> _misc; // made once the settings are read

    public:
        // ------------ Function ---------- //
        /* state */
        // What runs of an installed application, asked each time
        _nodiscard inline xsuite::status::Runtime runtime(const xsuite::status::AppView& view) const
            {return xsuite::status::read_runtime(view, this->_probes);};
        /* launch */
        // The command which opens an installed application, from a window or from a terminal
        _nodiscard inline xsuite::install::LaunchCommand launchCommand(const xsuite::status::AppView& view, const bool from_window = false) const
            {return xsuite::platform::installed_command(view, xsuite::install::launch_command(view, this->_paths.data()), from_window);};
        /* getter */
        _nodiscard inline xsuite::Hub& hub(void)                                       {return *this->_hub;};
        _nodiscard inline const x::app::Paths& paths(void) const                       {return this->_paths;};
        _nodiscard inline xsuite::settings::Settings& settings(void)                   {return this->_settings;};
        _nodiscard inline const xsuite::platform::PackageManager& packages(void) const {return this->_packages;};
        _nodiscard inline const std::vector<std::string>& problems(void) const         {return this->_problems;};
        _nodiscard inline const xsuite::install::Planner& planner(void) const          {return this->_planner;};
        _nodiscard inline xsuite::install::Installer& installer(void)                  {return this->_installer;};
        _nodiscard inline const std::filesystem::path& bundle(void) const              {return this->_bundle;};
        _nodiscard inline xsuite::misc::Misc& misc(void)                               {return *this->_misc;};

        // ---------- Constructor --------- //
        _cold Context();
        Context(const Context& other) = delete;
        Context& operator=(const Context& other) = delete;
};

} // namespace end

#endif /* XSUITE_CONTEXT_H */
