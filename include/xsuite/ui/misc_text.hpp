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
##  @file misc_text.hpp

File Description:
##  Names and texts of Miscellaneous for the front-ends
\**************************************************************/

#ifndef XSUITE_MISC_TEXT_H
    #define XSUITE_MISC_TEXT_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>               // _cold, _nodiscard
    #include "../core/misc/MiscType.hpp"     // xsuite::misc::Change, Row, Tool
    #include <x/app/privilege/Privilege.hpp> // x::app::Elevation
    #include <x/design/Texts.hpp>            // x::design::Texts
    #include <x/design/tone.hpp>             // x::design::Tone
    #include <string_view>                   // std::string_view
    #include <optional>                      // std::optional
    #include <cstddef>                       // std::size_t
    #include <string>                        // std::string
    #include <vector>                        // std::vector
    #include <array>                         // std::array

namespace xsuite::ui { // namespace start

//----------------------------------------------------------------//
/* DEFINE */

/* names, in the order of the enums */
inline constexpr std::array<const char*, 4> TOOL_NAMES = {"ai-utils", "libutils", "libx", "code-mode"};
inline constexpr std::array<const char*, 6> OPERATION_KEYS = {"install", "update", "remove", "hide", "show", "undo"};
inline constexpr std::array<const char*, 9> STATE_KEYS = {"installed", "partial", "missing", "direct", "hidden", "conflict",
    "unavailable", "info", "undone"};

//----------------------------------------------------------------//
/* PROTOTYPE */

/* names: the same in every language, typed at the command line */
_nodiscard inline std::string tool_name(const xsuite::misc::Tool tool) {return xsuite::ui::TOOL_NAMES.at(static_cast<std::size_t>(tool));}; // "ai-utils", "libutils", "libx", "code-mode"
_nodiscard std::optional<xsuite::misc::Tool> tool_of(const std::string_view name); // nullopt: no such tool
_nodiscard inline std::string operation_key(const xsuite::misc::Operation operation) {return xsuite::ui::OPERATION_KEYS.at(static_cast<std::size_t>(operation));}; // "install", "hide"...
_nodiscard std::optional<xsuite::misc::Operation> operation_of(const std::string_view key);
_nodiscard inline std::string state_key(const xsuite::misc::State state) {return xsuite::ui::STATE_KEYS.at(static_cast<std::size_t>(state));}; // "installed", "hidden"...
_nodiscard x::design::Tone state_tone(const xsuite::misc::State state);
_nodiscard std::string state_text(const xsuite::misc::State state, const x::design::Texts& texts); // empty: nothing to say

/* texts */
_cold void add_misc_texts(x::design::Texts& texts); // "en" and "fr"
_nodiscard inline std::string group_title(const std::string& group, const x::design::Texts& texts) {return texts.get("misc.group." + group);};
_nodiscard inline std::string row_label(const xsuite::misc::Row& row)                              {return row.name.empty() ? xsuite::ui::tool_name(row.tool) : row.name;}; // name, or the tool
_nodiscard std::vector<std::string> note_lines(const std::vector<xsuite::install::Note>& notes, const x::design::Texts& texts);
_nodiscard std::string change_title(const xsuite::misc::Change& change, const x::design::Texts& texts);
// What is saved first, the exact commands, what the tool says it would do, and what to know
_nodiscard std::vector<std::string> change_lines(const xsuite::misc::Change& change,
    const std::optional<x::app::Elevation> elevation, const x::design::Texts& texts);
_nodiscard bool needs_root(const xsuite::misc::Change& change);

} // namespace end

#endif /* XSUITE_MISC_TEXT_H */
