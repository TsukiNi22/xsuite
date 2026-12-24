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
##  @file read.hpp

File Description:
##  Reading of what the tools answer
\**************************************************************/

#ifndef XSUITE_READ_H
    #define XSUITE_READ_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>                   // _nodiscard
    #include "MiscType.hpp"                      // xsuite::misc::Change, Row
    #include <x/app/settings/access.hpp>         // x::app::Value
    #include <filesystem>                        // std::filesystem::path
    #include <string>                            // std::string
    #include <vector>                            // std::vector

namespace xsuite::misc { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

// The JSON of a file, null when it is missing or broken: a bad config of the user is never a crash
_nodiscard x::app::Value read_json(const std::filesystem::path& file);
// The lines of a text, without their end
_nodiscard std::vector<std::string> text_lines(const std::string& text);
// The object a "--json" of ai-utils wrote, null: it wrote none
_nodiscard x::app::Value read_answer(const std::string& output);
// A text of an object, empty: there is none
_nodiscard std::string read_text(const x::app::Value& object, const char* key);
// A number of an object, 0: there is none
_nodiscard double read_number(const x::app::Value& object, const char* key);
// A list of an object, empty: there is none
_nodiscard x::app::Value read_list(const x::app::Value& object, const char* key);
// The row of a name among those of an overview, nullptr: none
_nodiscard const xsuite::misc::Row* find_row(const std::vector<xsuite::misc::Row>& rows, const std::string& name);
// Throws InvalidArgument when a name of the request has no row which allows the operation
void require_allowed(const xsuite::misc::Request& request, const std::vector<xsuite::misc::Row>& rows);

//----------------------------------------------------------------//
/* FUNCTION */

// true: the "version" of that "--json" answer of ai-utils is the one read here (1), else it is to be updated
_nodiscard inline bool known_answer(const x::app::Value& answer) {return answer.is_object() && answer.contains("version") && answer["version"] == 1;};

} // namespace end

#endif /* XSUITE_READ_H */
