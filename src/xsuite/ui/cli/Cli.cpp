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
##  @file Cli.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Exception
#define _Attribute
#define _Arguments
#include <utils/utils.hpp>
#include "xsuite/ui/cli/install_commands.hpp"
#include "xsuite/ui/cli/catalog_commands.hpp"
#include "xsuite/ui/cli/bundle_commands.hpp"
#include "xsuite/ui/cli/policy_commands.hpp"
#include "xsuite/ui/cli/root_commands.hpp"
#include "xsuite/ui/cli/misc_commands.hpp"
#include "xsuite/ui/cli/app_commands.hpp"
#include "xsuite/ui/cli/arguments.hpp"
#include "xsuite/ui/web/session.hpp"
#include "xsuite/ui/tty/session.hpp"
#include "xsuite/ui/cli/Cli.hpp"
#include "xsuite/ui/agent.hpp"
#include <x/term/tui/terminal/ITerminal.hpp>
#include <x/app/cli/completion.hpp>
#include <x/app/paths/Paths.hpp>
#include <iostream>
#include <optional>
#include <charconv>
#include <cstdint>
#include <string>
#ifdef XSUITE_GUI
    #include "xsuite/ui/gui/session.hpp"
#endif

// xsuite --gui
static int run_window(_unused xsuite::ui::Context& context)
{
    #ifdef XSUITE_GUI
        return xsuite::gui::run_session(context);
    #else
        std::cerr << "xsuite: built without the window; use 'xsuite --web' or the terminal" << std::endl;
        return KO;
    #endif
}

// xsuite --web [--port <number>] [--no-open]
static int run_page(xsuite::ui::Context& context, const xsuite::cli::Arguments& arguments)
{
    const std::string text = xsuite::cli::flag_value(arguments, "port", "0");
    std::uint16_t port = 0;
    const std::from_chars_result result = std::from_chars(text.data(), text.data() + text.size(), port);

    if (result.ec != std::errc() || result.ptr != text.data() + text.size()) {
        std::cerr << "xsuite: --port takes a number from 0 to 65535, not '" << text << "'" << std::endl;
        return KO;
    }
    try {
        return xsuite::web::run_session(context, port, !arguments.flags.contains("no-open"), std::cout);
    } catch (const utils::exception::IException& e) {
        std::cerr << "xsuite: the web page can't be served: " << e.info() << std::endl;
        return KO;
    }
}

_cold void xsuite::cli::Cli::init(const int argc, const char* const argv[])
{
    xsuite::cli::declare_commands(this->_parser);
    this->_arguments = xsuite::cli::read_arguments(this->_parser.parse(argc, argv));
}

void xsuite::cli::Cli::run(void)
{
    if (this->_arguments.common.version) {
        std::cout << "xsuite " << XSUITE_VERSION << std::endl;
        return;
    }
    if (const std::optional<x::app::Shell> shell = x::app::shell_named(this->_arguments.common.completion)) {
        std::cout << x::app::completion_script(*shell, this->_parser, xsuite::cli::completion_words());
        return;
    }

    const std::string& command = this->_arguments.command;

    if (command == "manifest-check") this->_exit = xsuite::cli::run_manifest_check(this->_arguments, std::cout);
    else if (command == "catalog-refresh") this->_exit = xsuite::cli::run_catalog_refresh(this->_arguments, std::cout, std::cerr);
    else if (command == "catalog-build") this->_exit = xsuite::cli::run_catalog_build(this->_arguments, std::cout, std::cerr);
    else if (command == "catalog-verify") this->_exit = xsuite::cli::run_catalog_verify(this->_arguments, std::cout);
    else if (command == "asset-fetch") this->_exit = xsuite::cli::run_asset_fetch(this->_arguments, std::cerr);
    else if (command.starts_with("root-")) this->_exit = xsuite::cli::run_root(this->_arguments, std::cout, std::cerr);
    // It reads the computer again at each round
    else if (command == "agent-watch") this->_exit = xsuite::ui::watch_agent(x::app::Paths{"xsuite"}.data(), std::cout, std::cerr);
    else this->runApp_();
}

// The commands which read the computer and the catalog
void xsuite::cli::Cli::runApp_(void)
{
    const std::string& command = this->_arguments.command;
    const bool terminal = x::term::is_terminal();
    const bool doctor = this->_arguments.common.doctor;

    // Without a command nor a terminal there is nothing to open
    if (command == "open" && !doctor && !terminal && this->_arguments.common.interface == x::app::Interface::Auto) {
        this->_parser.help();
        return;
    }

    xsuite::ui::Context context;
    const xsuite::cli::Streams streams = {std::cin, std::cout, std::cerr, terminal};

    if (doctor) this->_exit = xsuite::cli::run_doctor(context, this->_arguments, streams);
    else if (command == "open" && this->_arguments.common.interface == x::app::Interface::Web) this->_exit = run_page(context, this->_arguments);
    else if (command == "open" && this->_arguments.common.interface == x::app::Interface::Gui) this->_exit = run_window(context);
    else if (command == "open") this->_exit = xsuite::tty::run_session(context);
    else if (command == "list") this->_exit = xsuite::cli::run_list(context, this->_arguments, streams);
    else if (command == "outdated") this->_exit = xsuite::cli::run_outdated(context, this->_arguments, streams);
    else if (command == "info") this->_exit = xsuite::cli::run_info(context, this->_arguments, streams);
    else if (command == "status") this->_exit = xsuite::cli::run_status(context, this->_arguments, streams);
    else if (command == "changelog") this->_exit = xsuite::cli::run_changelog(context, this->_arguments, streams);
    else if (command == "refresh") this->_exit = xsuite::cli::run_refresh(context, streams);
    else if (command.starts_with("bundle-")) this->_exit = xsuite::cli::run_bundle(context, this->_arguments, streams);
    else if (command.starts_with("source-")) this->_exit = xsuite::cli::run_source(context, this->_arguments, streams);
    else if (command == "install" || command == "update" || command == "remove" || command == "rollback")
        this->_exit = xsuite::cli::run_change(context, this->_arguments, streams);
    else if (command == "channel") this->_exit = xsuite::cli::run_channel(context, this->_arguments, streams);
    else if (command == "launch") this->_exit = xsuite::cli::run_launch(context, this->_arguments, streams);
    else if (command == "misc") this->_exit = xsuite::cli::run_misc(context, this->_arguments, streams);
    else if (command == "policy") this->_exit = xsuite::cli::run_policy(context, this->_arguments, streams);
    else if (command == "agent-run") this->_exit = xsuite::cli::run_agent_round(context, this->_arguments, streams);
    else this->_parser.help();
}
