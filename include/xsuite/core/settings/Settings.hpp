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
##  @file Settings.hpp

File Description:
##  The settings of xsuite, settings.toml of its configuration folder
\**************************************************************/

#ifndef XSUITE_SETTINGS_H
    #define XSUITE_SETTINGS_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>              // _cold, _nodiscard
    #include "../catalog/CatalogStore.hpp"  // xsuite::catalog::Source
    #include "../policy/PolicyType.hpp"     // xsuite::policy::Policy
    #include "../catalog/catalog.hpp"       // xsuite::catalog::channel_name
    #include <x/app/settings/Document.hpp>  // x::app::Document
    #include <filesystem>                   // std::filesystem::path
    #include <algorithm>                    // std::clamp
    #include <optional>                     // std::optional
    #include <string>                       // std::string
    #include <vector>                       // std::vector

namespace xsuite::settings { // namespace start

//----------------------------------------------------------------//
/* CLASS */

/*
 * [general] language, theme: "auto" by default
 * [general] bundle: folder of the offline bundle
 * [refresh] hours: age of the catalog before it is fetched again, 0: only on demand
 * [apps.<name>] channel: "stable" or "pre"; policy: "manual" by default; at: time of the scheduled one
 * [sources.<name>] url, key: the sources added by the user, never one by default
*/
class Settings {
    private:
        static constexpr int REFRESH_HOURS = 6;
        static constexpr int REFRESH_HOURS_MAX = 24 * 30;
        x::app::Document _document;

    public:
        // ---------- Pre-Function -------- //
        /* file */
        _nodiscard std::optional<std::string> load(void); // problem of an invalid file, then the defaults are used
        /* apps */
        _nodiscard std::optional<xsuite::catalog::Channel> channel(const std::string& app) const; // nullopt: none chosen
        _nodiscard xsuite::policy::Policy policy(const std::string& app) const; // Manual for what can't be read
        void setPolicy(const std::string& app, const xsuite::policy::Policy& policy);
        /* sources */
        _nodiscard std::vector<xsuite::catalog::Source> sources(void) const; // the added ones, the valid ones only
        void addSource(const xsuite::catalog::Source& source); // throws InvalidArgument
        bool removeSource(const std::string& name); // false: no such source

        // ------------ Function ---------- //
        /* file */
        inline void save(void) {this->_document.save();};
        /* apps */
        inline void setChannel(const std::string& app, const xsuite::catalog::Channel channel)
            {this->_document.set("apps." + app + ".channel", xsuite::catalog::channel_name(channel));};
        /* general */
        _nodiscard inline int refreshHours(void) const
            {return std::clamp(this->_document.get<int>("refresh.hours", REFRESH_HOURS), 0, REFRESH_HOURS_MAX);};
        _nodiscard inline std::string language(void) const              {return this->_document.get("general.language", "auto");};
        _nodiscard inline std::string theme(void) const                 {return this->_document.get("general.theme", "auto");};
        inline void setLanguage(const std::string& language)            {this->_document.set("general.language", language);};
        inline void setTheme(const std::string& theme)                  {this->_document.set("general.theme", theme);};
        _nodiscard inline std::string bundle(void) const                {return this->_document.get("general.bundle", "");};
        inline void setBundle(const std::string& folder)                {this->_document.set("general.bundle", folder);};
        inline bool removeBundle(void)                                  {return this->_document.erase("general.bundle");};
        _nodiscard inline std::string aiUtils(void) const               {return this->_document.get("misc.ai_utils", "");}; // folder of its clone
        _nodiscard inline const std::filesystem::path& file(void) const {return this->_document.file();};

        // ---------- Constructor --------- //
        explicit Settings(std::filesystem::path file): _document{std::move(file)} { /* Nothing */ };
};

} // namespace end

#endif /* XSUITE_SETTINGS_H */
