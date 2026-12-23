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
##  @file Hub.hpp

File Description:
##  The one entry of the front-ends: catalog, installed versions and settings together
\**************************************************************/

#ifndef XSUITE_HUB_H
    #define XSUITE_HUB_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>               // _nodiscard
    #include "source/IPackageManager.hpp"    // xsuite::source::IPackageManager
    #include "catalog/CatalogStore.hpp"      // xsuite::catalog::CatalogStore, Loaded, Clock
    #include "settings/Settings.hpp"         // xsuite::settings::Settings
    #include "status/installed.hpp"          // xsuite::status::AppView, ProgramVersion
    #include "bundle/Bundle.hpp"             // xsuite::bundle::Bundle
    #include <string_view>                   // std::string_view
    #include <functional>                    // std::function
    #include <optional>                      // std::optional
    #include <string>                        // std::string
    #include <vector>                        // std::vector

namespace xsuite { // namespace start

//----------------------------------------------------------------//
/* TYPEDEF */

// Version of the build from the sources in use, by application name; nullopt: none
using BuiltVersion = std::function<std::optional<std::string>(const std::string&)>;

//----------------------------------------------------------------//
/* CLASS */

// Not thread safe: one thread at a time uses it
class Hub {
    private:
        xsuite::settings::Settings& _settings;
        xsuite::catalog::CatalogStore _store;
        const xsuite::source::IPackageManager& _packages;
        xsuite::status::ProgramVersion _version;
        xsuite::catalog::Clock _clock;
        xsuite::catalog::Loaded _loaded;
        xsuite::BuiltVersion _built;
        std::optional<xsuite::bundle::Bundle> _bundle;

        // ---------- Pre-Function -------- //
        _nodiscard xsuite::status::AppView view_(const xsuite::catalog::Entry& entry) const;
        // Fills the files of the bundle which install or update the application of the view
        void offline_(xsuite::status::AppView& view) const;

    public:
        // ---------- Pre-Function -------- //
        std::vector<std::string> refresh(void); // fetches every source, returns the problems
        _nodiscard bool stale(void) const; // nothing kept, or older than the delay of the settings
        _nodiscard std::vector<xsuite::status::AppView> views(void) const; // asks the computer each time
        _nodiscard std::optional<xsuite::status::AppView> view(std::string_view name) const; // nullopt: not listed

        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline const xsuite::catalog::Loaded& catalog(void) const          {return this->_loaded;};
        _nodiscard inline x::suite::SignedDocument document(void) const               {return this->_store.document();};
        _nodiscard inline bool trusts(const x::suite::SignedDocument& document) const {return this->_store.trusts(document);};

        // ---------- Constructor --------- //
        Hub(xsuite::settings::Settings& settings, xsuite::catalog::CatalogStore store,
            const xsuite::source::IPackageManager& packages,
            xsuite::status::ProgramVersion version = xsuite::status::program_version(),
            xsuite::catalog::Clock clock = xsuite::catalog::system_clock(), xsuite::BuiltVersion built = {},
            std::optional<xsuite::bundle::Bundle> bundle = std::nullopt);
};

} // namespace end

#endif /* XSUITE_HUB_H */
