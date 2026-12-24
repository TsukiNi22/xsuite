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
##  @file Panel.hpp

File Description:
##  State and requests of the window and of the web page
\**************************************************************/

#ifndef XSUITE_PANEL_H
    #define XSUITE_PANEL_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>                    // _cold, _nodiscard
    #include "../../core/install/InstallType.hpp" // xsuite::install::Plan
    #include "../../core/misc/MiscType.hpp"       // xsuite::misc::Change, Request
    #include "PanelType.hpp"                      // xsuite::panel::State, Proposal, Request
    #include "IBackend.hpp"                       // xsuite::panel::IBackend
    #include <x/design/Texts.hpp>                 // x::design::Texts, Language
    #include <string_view>                        // std::string_view
    #include <functional>                         // std::function
    #include <optional>                           // std::optional
    #include <utility>                            // std::pair
    #include <cstddef>                            // std::size_t
    #include <cstdint>                            // std::uint64_t
    #include <atomic>                             // std::atomic
    #include <thread>                             // std::jthread
    #include <string>                             // std::string
    #include <vector>                             // std::vector
    #include <mutex>                              // std::mutex

namespace xsuite::panel { // namespace start

//----------------------------------------------------------------//
/* CLASS */

/*
 * Called from one thread (the one of the window or of the server). The long work runs on its own,
 * the backend is then its own: every request answers that the panel is busy
*/
class Panel {
    private:
        xsuite::panel::IBackend& _backend;
        x::design::Texts _texts;
        mutable std::mutex _lock;
        xsuite::panel::State _state; // guarded by _lock
        std::vector<xsuite::install::Plan> _plans; // of the proposal
        std::uint64_t _proposal = 0; // to accept, 0: none
        std::optional<std::pair<std::string, std::string>> _policy; // of the proposal: application, policy
        std::optional<xsuite::misc::Change> _change; // of the proposal: in the Miscellaneous section
        std::uint64_t _next = 1;
        std::atomic<std::uint64_t> _version = 1; // changes with the state
        std::jthread _worker; // last: ends before what it uses

        // ---------- Pre-Function -------- //
        _nodiscard bool start_(const std::string& task, std::function<void(void)> work);
        _nodiscard std::optional<xsuite::status::AppView> find_(const std::string_view name) const;
        void reload_(std::vector<std::string> problems); // the applications as the computer has them
        void run_(const std::vector<xsuite::install::Plan>& plans);
        void runMisc_(const xsuite::misc::Change& change);
        void reloadMisc_(void);
        void line_(std::string line);
        void fail_(const std::string& reason);

    public:
        static constexpr std::size_t LOG_LINES = 500; // the oldest ones are dropped

        // ---------- Pre-Function -------- //
        _nodiscard xsuite::panel::State state(void) const; // a copy
        bool refresh(void); // false: busy
        _nodiscard xsuite::panel::Proposal propose(const xsuite::panel::Request request, const std::string& name = "");
        _nodiscard xsuite::panel::Proposal proposePolicy(const std::string& name, const std::string& policy);
        bool loadMisc(void); // the Miscellaneous section, on its own like a refresh. false: busy
        _nodiscard xsuite::panel::Proposal proposeMisc(const xsuite::misc::Request& request);
        _nodiscard bool accept(const std::uint64_t id); // false: not the last proposal, or busy
        void discard(void);
        _nodiscard std::string follow(const std::string& name, const xsuite::catalog::Channel channel); // why not, empty: done
        _nodiscard std::string launch(const std::string& name); // why not, empty: started

        // ------------ Function ---------- //
        inline void wait(void) {if (this->_worker.joinable()) this->_worker.join();}; // for the end of the long work
        /* getter */
        _nodiscard inline std::uint64_t version(void) const         {return this->_version.load();};
        _nodiscard inline const x::design::Texts& texts(void) const {return this->_texts;};

        // ---------- Constructor --------- //
        _cold Panel(xsuite::panel::IBackend& backend, const x::design::Language language);
        Panel(const Panel& other) = delete;
        Panel& operator=(const Panel& other) = delete;
};

} // namespace end

#endif /* XSUITE_PANEL_H */
