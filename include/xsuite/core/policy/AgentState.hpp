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
##  @file AgentState.hpp

File Description:
##  What the agent remembers between its rounds
\**************************************************************/

#ifndef XSUITE_AGENTSTATE_H
    #define XSUITE_AGENTSTATE_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <filesystem>       // std::filesystem::path
    #include <optional>         // std::optional
    #include <chrono>           // std::chrono::local_seconds
    #include <string>           // std::string

namespace xsuite::policy { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct Memory {
    std::optional<std::chrono::local_seconds> run; // of the last round which looked at the application
    std::string notified; // version already told
    std::string failed; // version which couldn't be installed on its own
};

//----------------------------------------------------------------//
/* CLASS */

// One JSON file of the data folder. An invalid one throws Parser: it is not written over
class AgentState {
    private:
        std::filesystem::path _file;

    public:
        // ---------- Pre-Function -------- //
        _nodiscard xsuite::policy::Memory get(const std::string& app) const;
        void set(const std::string& app, const xsuite::policy::Memory& memory);
        void forget(const std::string& app);

        // ---------- Constructor --------- //
        explicit AgentState(std::filesystem::path file): _file{std::move(file)} { /* Nothing */ };
};

} // namespace end

#endif /* XSUITE_AGENTSTATE_H */
