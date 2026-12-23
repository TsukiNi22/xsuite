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
##  @file present.hpp

File Description:
##  What every front-end shows: words, versions, changelog, JSON
\**************************************************************/

#ifndef XSUITE_PRESENT_H
    #define XSUITE_PRESENT_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>               // _cold, _nodiscard
    #include "../core/status/installed.hpp"  // xsuite::status::AppView, state_name
    #include <x/app/settings/access.hpp>     // x::app::Value
    #include <x/design/Texts.hpp>            // x::design::Texts
    #include <x/design/tone.hpp>             // x::design::Tone
    #include <string>                        // std::string
    #include <vector>                        // std::vector

namespace xsuite::ui { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

/* words */
_cold void add_texts(x::design::Texts& texts); // the ones of xsuite, "en" and "fr"
_nodiscard x::design::Tone state_tone(const xsuite::status::State state);

/* versions */
_nodiscard std::string version_text(const xsuite::status::AppView& view); // "1.2.0 -> 1.3.0", or the one known

/* changelog */
// Releases of the channel newer than the installed one, else the latest one; then the address of the changelog
_nodiscard std::vector<std::string> changelog_lines(const xsuite::status::AppView& view, const x::design::Texts& texts);
_nodiscard std::vector<std::string> detail_lines(const xsuite::status::AppView& view, const x::design::Texts& texts);

/* machine */
_nodiscard x::app::Value view_json(const xsuite::status::AppView& view);

//----------------------------------------------------------------//
/* FUNCTION */

/* words */
_nodiscard inline std::string state_text(const xsuite::status::AppView& view, const x::design::Texts& texts)
{
    return texts.get(view.needsNetwork ? "state.needs-network" : "state." + xsuite::status::state_name(view.state));
}

/* versions */
_nodiscard inline std::string installed_text(const xsuite::status::AppView& view) {return view.installed ? view.installed->version : "-";}; // "-" when not installed

} // namespace end

#endif /* XSUITE_PRESENT_H */
