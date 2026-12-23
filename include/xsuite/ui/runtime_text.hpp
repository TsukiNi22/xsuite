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
##  @file runtime_text.hpp

File Description:
##  What runs of an application, in words and for the machines
\**************************************************************/

#ifndef XSUITE_RUNTIME_TEXT_H
    #define XSUITE_RUNTIME_TEXT_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>                // _cold, _nodiscard
    #include "../core/status/StatusType.hpp"  // xsuite::status::AppView, Runtime, Issue
    #include <x/app/settings/access.hpp>      // x::app::Value
    #include <x/design/Texts.hpp>             // x::design::Texts
    #include <cstdint>                        // std::uint64_t
    #include <string>                         // std::string
    #include <vector>                         // std::vector

namespace xsuite::ui { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

_cold void add_runtime_texts(x::design::Texts& texts); // "en" and "fr"

/* words */
_nodiscard std::string size_text(const std::uint64_t bytes); // "512 B", "12.4 MiB"
// "active", "stopped", "failed" in the language; empty without a service
_nodiscard std::string service_text(const xsuite::status::Runtime& runtime, const x::design::Texts& texts);
_nodiscard std::string issue_text(const xsuite::status::Issue& issue, const x::design::Texts& texts);
// Lines of the details of an installed application, none otherwise
_nodiscard std::vector<std::string> runtime_lines(const xsuite::status::AppView& view, const xsuite::status::Runtime& runtime,
    const x::design::Texts& texts);

/* machine */
_nodiscard x::app::Value runtime_json(const xsuite::status::Runtime& runtime);

} // namespace end

#endif /* XSUITE_RUNTIME_TEXT_H */
