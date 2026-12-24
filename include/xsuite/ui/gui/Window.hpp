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
##  @file Window.hpp

File Description:
##  The Qt window: the applications, what changes are asked and their log
\**************************************************************/

#ifndef XSUITE_GUI_WINDOW_H
    #define XSUITE_GUI_WINDOW_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>      // _cold, _nodiscard
    #include "../panel/Panel.hpp"   // xsuite::panel::Panel
    #include "GuiType.hpp"          // xsuite::gui::Asker
    #include <x/design/colors.hpp>  // x::design::Mode
    #include <QPlainTextEdit>       // QPlainTextEdit
    #include <QPushButton>          // QPushButton
    #include <QVBoxLayout>          // QVBoxLayout
    #include <functional>           // std::function
    #include <QLineEdit>            // QLineEdit
    #include <QWidget>              // QWidget
    #include <cstdint>              // std::uint64_t
    #include <QLabel>               // QLabel
    #include <string>               // std::string
    #include <set>                  // std::set

namespace xsuite::gui { // namespace start

//----------------------------------------------------------------//
/* CLASS */

/*
 * A view of the panel, read again on a timer while the long work runs.
 * No moc: no signal nor slot of its own
*/
class Window: public QWidget {
    private:
        xsuite::panel::Panel& _panel;
        xsuite::gui::Asker _ask;
        std::uint64_t _shown = 0; // version of the panel on screen, 0: none
        std::set<std::string> _detailed; // applications with their details shown
        QLineEdit* _filter = nullptr;
        QLabel* _working = nullptr;
        QPushButton* _refresh = nullptr;
        QPushButton* _updates = nullptr;
        QVBoxLayout* _notices = nullptr;
        QVBoxLayout* _apps = nullptr;
        QPlainTextEdit* _log = nullptr;

        // ---------- Pre-Function -------- //
        void build_(void); // everything from the state of the panel
        void fillApps_(const xsuite::panel::State& state); // the applications, then the Miscellaneous section
        void fillCard_(const xsuite::status::AppView& view, const xsuite::panel::State& state);
        void fillMisc_(const xsuite::panel::State& state);
        void fillNotices_(const xsuite::panel::State& state);
        void tell_(const std::string& reason); // why a request did nothing, empty: it did

    public:
        static constexpr int PERIOD = 300; // ms between two reads of the panel

        // ---------- Pre-Function -------- //
        void reload(void); // nothing when the panel did not change
        /* requests */
        void change(const xsuite::panel::Request request, const std::string& name = ""); // asked before it runs
        void changeMisc(const xsuite::misc::Request& request); // asked before it runs
        void launch(const std::string& name);
        void choosePolicy(const std::string& name, const std::string& policy); // asked before it is kept

        // ------------ Function ---------- //
        inline void follow(const std::string& name, const xsuite::catalog::Channel channel) {this->tell_(this->_panel.follow(name, channel));};

        // ---------- Constructor --------- //
        _cold Window(xsuite::panel::Panel& panel, xsuite::gui::Asker ask,
            std::function<void(x::design::Mode)> themeSaved, QWidget* parent = nullptr);
};

} // namespace end

#endif /* XSUITE_GUI_WINDOW_H */
