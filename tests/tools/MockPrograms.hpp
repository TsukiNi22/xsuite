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
##  @file MockPrograms.hpp

File Description:
##  Fake environment and files of the tools for the tests
\**************************************************************/

#ifndef XSUITE_MOCKPROGRAMS_H
    #define XSUITE_MOCKPROGRAMS_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>                        // _nodiscard
    #include "xsuite/core/source/IPackageManager.hpp" // xsuite::source::Runner
    #include <x/app/environment.hpp>                  // x::app::Environment
    #include <x/app/paths/files.hpp>                  // x::app::write_file, read_file
    #include <string_view>                            // std::string_view
    #include <filesystem>                             // std::filesystem::path
    #include <optional>                               // std::optional
    #include <string>                                 // std::string
    #include <vector>                                 // std::vector
    #include <map>                                    // std::map

namespace tests::tools { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

// Only the given variables: nothing of the computer running the tests is read
_nodiscard inline x::app::Environment environment(std::map<std::string, std::string> variables = {})
{
    return [variables = std::move(variables)](std::string_view name) -> std::optional<std::string> {
        const auto it = variables.find(std::string(name));

        if (it == variables.end()) return std::nullopt;
        return it->second;
    };
}

inline void put(const std::filesystem::path& file, const std::string& content) {x::app::write_file(file, content);};
_nodiscard inline std::string content(const std::filesystem::path& file)       {return x::app::read_file(file).value_or("");};

} // namespace end

#endif /* XSUITE_MOCKPROGRAMS_H */
