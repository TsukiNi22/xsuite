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
##  @file TtyApp.hpp

File Description:
##  State and drawing of the terminal interface
\**************************************************************/

#ifndef XSUITE_TTYAPP_H
    #define XSUITE_TTYAPP_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>                       // _cold, _nodiscard
    #include "../../core/status/StatusType.hpp"      // xsuite::status::AppView
    #include "../../core/misc/MiscType.hpp"          // xsuite::misc::Overview, Request, Row
    #include <x/term/tui/terminal/capabilities.hpp>  // x::term::Capabilities
    #include <x/term/tui/widget/Dialog.hpp>          // x::term::Dialog
    #include <x/term/tui/theme/Theme.hpp>            // x::term::Theme
    #include <x/term/tui/widget/Hits.hpp>            // x::term::Hits
    #include <x/term/tui/widget/List.hpp>            // x::term::List
    #include <x/term/tui/input/Key.hpp>              // x::term::Event
    #include <x/term/grid/Grid.hpp>                  // x::term::Grid, Rect, Point
    #include <x/design/Texts.hpp>                    // x::design::Texts, Language
    #include <optional>                              // std::optional
    #include <cstddef>                               // std::size_t
    #include <string>                                // std::string
    #include <vector>                                // std::vector
    #include <array>                                 // std::array
    #include <map>                                   // std::map

namespace xsuite::tty { // namespace start

//----------------------------------------------------------------//
/* ENUM */

// What the loop has to do after an event
enum class Action {
    None,
    Quit,
    Refresh,
    Install, // the selected one, from a package
    Build, // the selected one, from its sources
    Update,
    UpdateAll,
    Remove,
    Rollback,
    Channel, // stable or pre-releases
    Launch,
    Policy, // the typed one is asked for the selected one
    Misc, // the request on the selected line of Miscellaneous
    Apply, // what was asked is accepted
};

//----------------------------------------------------------------//
/* CLASS */

/*
 * Two tabs, the applications and Miscellaneous (the libraries, then the tools): a list, the details of the selected
 * one, its changelog on demand. Knows nothing of the terminal or of the hub: it is given views and returns what to do
*/
class TtyApp {
    private:
        x::design::Texts _texts;
        x::term::Capabilities _capabilities;
        x::term::Theme _theme;
        bool _light = false;
        bool _themeChanged = false;
        bool _refreshing = false;
        bool _asking = false; // the dialog is a question on a change
        bool _typing = false; // the dialog takes a policy
        std::string _typed; // the last one
        std::map<std::string, std::string> _policies; // by name, of the installed ones
        std::vector<xsuite::status::AppView> _views;
        std::map<std::string, xsuite::status::Runtime> _runtimes; // by name, of the installed ones
        std::vector<std::size_t> _shown; // views of the tab
        std::optional<xsuite::misc::Overview> _misc; // the lines under the libraries
        xsuite::misc::Request _request; // the last one asked
        bool _miscStale = true; // to ask again when the tab is shown
        bool _miscLoading = false;
        std::vector<std::string> _problems;
        std::array<x::term::List, 2> _lists; // one per tab
        std::size_t _tab = 0;
        std::optional<x::term::Dialog> _dialog;
        x::term::Hits _hits;

        // ---------- Pre-Function -------- //
        /* state */
        void selectTab_(const std::size_t tab);
        _nodiscard std::vector<std::string> details_(void) const; // of the selected line
        _nodiscard bool askMisc_(const x::term::Event& event);
        void openChangelog_(void);
        void openPolicy_(void);
        _cold void openHelp_(void);
        _cold void toggleTheme_(void);
        /* draw */
        void drawList_(x::term::Grid& grid, const x::term::Rect& area);
        void drawDetails_(x::term::Grid& grid, const x::term::Rect& area) const;
        void drawMessage_(x::term::Grid& grid, const x::term::Rect& row) const;
        void drawHints_(x::term::Grid& grid, const x::term::Rect& row);

        // ------------ Function ---------- //
        /* state */
        _nodiscard inline std::size_t count_(void) const {return this->_shown.size() + (this->_tab == 1 && this->_misc ? this->_misc->rows.size() : 0);}; // lines of the tab

    public:
        static constexpr int WIDE = 90; // columns from which the details are beside the list

        // ---------- Pre-Function -------- //
        /* data */
        // Keeps the selection
        void update(std::vector<xsuite::status::AppView> views, std::vector<std::string> problems,
            std::map<std::string, xsuite::status::Runtime> runtimes = {},
            std::map<std::string, std::string> policies = {});
        _nodiscard const xsuite::status::AppView* selected(void) const; // nullptr: empty tab or a line of a tool
        _nodiscard const xsuite::misc::Row* selectedRow(void) const; // nullptr: not on a line of a tool
        void updateMisc(xsuite::misc::Overview overview); // keeps the selection
        /* dialog */
        void ask(std::string title, std::vector<std::string> lines); // Action::Apply when accepted
        void notice(std::string title, std::vector<std::string> lines);
        /* loop */
        _nodiscard xsuite::tty::Action handle(const x::term::Event& event);
        std::optional<x::term::Point> draw(x::term::Grid& grid);

        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline bool light(void) const        {return this->_light;};
        _nodiscard inline bool themeChanged(void) const {return this->_themeChanged;};
        _nodiscard inline bool dialogOpen(void) const   {return this->_dialog.has_value();};
        /* text */
        _nodiscard inline const x::design::Texts& texts(void) const {return this->_texts;};
        _nodiscard inline std::size_t tab(void) const               {return this->_tab;};
        _nodiscard inline const std::string& typed(void) const      {return this->_typed;};
        /* misc */
        _nodiscard inline const xsuite::misc::Request& request(void) const {return this->_request;};
        _nodiscard inline bool wantsMisc(void) const                       {return this->_tab == 1 && this->_miscStale && !this->_miscLoading;};
        inline void setMiscLoading(void)                                   {this->_miscLoading = true;};
        inline void staleMisc(void)                                        {this->_miscStale = true;};
        /* setter */
        inline void setRefreshing(const bool refreshing) {this->_refreshing = refreshing;};

        // ---------- Constructor --------- //
        _cold TtyApp(const x::design::Language language, const x::term::Capabilities& capabilities, const bool light);
};

} // namespace end

#endif /* XSUITE_TTYAPP_H */
