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
##  @file session.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/ui/panel/ContextBackend.hpp"
#include "xsuite/ui/gui/session.hpp"
#include "xsuite/ui/gui/Window.hpp"
#include <x/ui/widgets/controls.hpp>
#include <x/ui/widgets/keyboard.hpp>
#include <x/ui/widgets/basics.hpp>
#include <x/ui/theme/Theme.hpp>
#include <QApplication>
#include <QMessageBox>
#include <iostream>
#include <cstdlib>
#include <array>

static bool ask(QWidget* window, const x::design::Texts& texts, const xsuite::panel::Proposal& proposal, const bool danger)
{
    QStringList lines;

    for (const std::string& line: proposal.lines)
        lines.push_back(QString::fromStdString(line));
    if (proposal.id == 0) {
        (void)QMessageBox::warning(window, QString::fromStdString(proposal.title), lines.join('\n'));
        return false;
    }
    return x::ui::confirm(window, texts, QString::fromStdString(proposal.title), lines.join('\n'), danger);
}

int xsuite::gui::run_session(xsuite::ui::Context& context)
{
    #ifndef _WIN32
        // Qt aborts without a display; Windows has one without any variable saying so
        if (!std::getenv("DISPLAY") && !std::getenv("WAYLAND_DISPLAY") && !std::getenv("QT_QPA_PLATFORM")) {
            std::cerr << "xsuite: no display for the window; use 'xsuite --web' or the terminal" << std::endl;
            return KO;
        }
    #endif

    int argc = 1;
    std::array<char, 7> name = {'x', 's', 'u', 'i', 't', 'e', '\0'};
    std::array<char*, 2> argv = {name.data(), nullptr};
    QApplication app(argc, argv.data());

    QApplication::setDesktopFileName("xsuite");
    x::ui::Theme::apply(app, x::design::parse_mode(context.settings().theme()));
    x::ui::install_keyboard(app);

    xsuite::panel::ContextBackend backend(context);
    xsuite::panel::Panel panel(backend, x::design::resolve_language(context.settings().language()));
    QWidget* shown = nullptr; // of the dialogs
    const xsuite::gui::Asker asker = [&shown, &panel](const xsuite::panel::Proposal& proposal, const bool danger) {
        return ask(shown, panel.texts(), proposal, danger);
    };
    xsuite::gui::Window window(panel, asker, [&context](const x::design::Mode mode) {
        context.settings().setTheme(std::string(x::design::mode_name(mode)));
        try {
            context.settings().save();
        } catch (const utils::exception::IException& e) {
            std::cerr << "xsuite: theme not saved: " << e.info() << std::endl;
        }
    });

    shown = &window;
    if (panel.state().stale) (void)panel.refresh();
    window.show();

    const int code = QApplication::exec();

    panel.wait(); // a change under way is not left halfway
    return code == 0 ? OK : KO;
}
