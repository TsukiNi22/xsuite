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
#include "xsuite/ui/tty/session.hpp"
#include "xsuite/ui/tty/TtyApp.hpp"
#include <x/term/tui/terminal/ITerminal.hpp>
#include <x/term/tui/Loop.hpp>
#include <functional>
#include <iostream>
#include <optional>
#include <thread>
#include <atomic>
#include <chrono>
#include <string>
#include <vector>
#include <mutex>

static constexpr std::chrono::milliseconds TICK{200}; // how often a finished fetch is looked at

// What a fetch in the background gives back to the loop
struct Fetched {
    std::vector<xsuite::status::AppView> views;
    std::vector<std::string> problems;
};

static std::vector<std::string> problems_of(xsuite::ui::Context& context, std::vector<std::string> fetch)
{
    std::vector<std::string> problems = context.problems();

    problems.insert(problems.end(), fetch.begin(), fetch.end());
    problems.insert(problems.end(), context.hub().catalog().problems.begin(), context.hub().catalog().problems.end());
    return problems;
}

_cold static void save_theme(xsuite::ui::Context& context, const bool light)
{
    // The settings of an invalid file are not written over
    if (!context.problems().empty()) return;
    try {
        context.settings().setTheme(light ? "light" : "dark");
        context.settings().save();
    } catch (const utils::exception::IException& e) {
        std::cerr << "xsuite: theme not saved: " << e.info() << std::endl;
    }
}

int xsuite::tty::run_session(xsuite::ui::Context& context)
{
    const std::unique_ptr<x::term::ITerminal> terminal = x::term::make_terminal();
    const x::term::Capabilities capabilities = x::term::detect_capabilities("XSUITE_TTY");
    x::term::Loop loop(*terminal, capabilities);
    xsuite::tty::TtyApp app(x::design::resolve_language(context.settings().language()), capabilities,
        context.settings().theme() == "light");

    std::mutex lock;
    std::optional<Fetched> fetched; // guarded by lock
    std::atomic<bool> busy = false; // the hub is used by the fetch
    std::jthread worker;

    app.update(context.hub().views(), problems_of(context, {}));

    // The hub is not thread safe: the loop only shows copies while the fetch runs
    const std::function<void(void)> fetch = [&context, &app, &lock, &fetched, &busy, &worker](void) {
        if (busy.exchange(true)) return;
        app.setRefreshing(true);
        worker = std::jthread([&context, &lock, &fetched](void) {
            Fetched result;
            try {
                std::vector<std::string> problems = context.hub().refresh();
                result = {context.hub().views(), problems_of(context, std::move(problems))};
            } catch (const utils::exception::IException& e) {
                result = {{}, {e.info()}};
            } catch (const std::exception& e) {
                result = {{}, {e.what()}};
            }
            const std::lock_guard<std::mutex> guard(lock);
            fetched = std::move(result);
        });
    };

    if (context.hub().stale()) fetch();
    loop.every(TICK, [&app, &lock, &fetched, &busy](void) {
        const std::lock_guard<std::mutex> guard(lock);
        if (!fetched) return;
        // A failed fetch keeps what is shown
        if (!fetched->views.empty()) app.update(std::move(fetched->views), std::move(fetched->problems));
        app.setRefreshing(false);
        fetched.reset();
        busy = false;
    });
    loop.run([&app, &loop, &fetch](const x::term::Event& event) {
        switch (app.handle(event)) {
            case xsuite::tty::Action::Quit:    loop.quit(); break;
            case xsuite::tty::Action::Refresh: fetch(); break;
            case xsuite::tty::Action::None:    break;
        }
    }, [&app](x::term::Grid& grid) {return app.draw(grid);});

    if (worker.joinable()) {
        if (busy) std::cerr << "xsuite: waiting for the end of the catalog fetch..." << std::endl;
        worker.join();
    }
    if (app.themeChanged()) save_theme(context, app.light());
    return OK;
}
