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
##  @file Api.hpp

File Description:
##  Requests of the local web page: its ticket, its files and the panel
\**************************************************************/

#ifndef XSUITE_WEB_API_H
    #define XSUITE_WEB_API_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>            // _cold, _nodiscard
    #include "../panel/Panel.hpp"         // xsuite::panel::Panel
    #include <x/app/settings/access.hpp>  // x::app::Value
    #include <x/web/assets/Assets.hpp>    // x::web::Assets
    #include <x/net/http/Access.hpp>      // x::net::Access
    #include <string>                     // std::string

namespace xsuite::web { // namespace start

//----------------------------------------------------------------//
/* CLASS */

/*
 * No socket: a request in, a response out. Every request needs the Host of the loopback address,
 * those of /api/ also the session of the ticket and, to change anything, the Origin of the page.
 * Called from one thread, the one of the server
*/
class Api {
    private:
        xsuite::panel::Panel& _panel;
        x::net::Access& _access;
        const x::web::Assets& _assets;
        std::string _theme; // of the settings: "auto", "light" or "dark"

        // ---------- Pre-Function -------- //
        _nodiscard x::net::Response enter_(const std::string& ticket); // session cookie for a ticket
        _nodiscard x::net::Response change_(const x::net::Request& request);
        _nodiscard x::app::Value apps_(const xsuite::panel::State& state) const;

    public:
        // ---------- Pre-Function -------- //
        _nodiscard x::net::Response handle(const x::net::Request& request);
        // Everything the page shows; only the version when it is still `since`
        _nodiscard x::app::Value stateJson(const std::string& since = "") const;

        // ---------- Constructor --------- //
        _cold Api(xsuite::panel::Panel& panel, x::net::Access& access, const x::web::Assets& assets, std::string theme = "auto");
        Api(const Api& other) = delete;
        Api& operator=(const Api& other) = delete;
};

} // namespace end

#endif /* XSUITE_WEB_API_H */
