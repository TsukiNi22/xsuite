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

#define _Attribute
#define _Arguments
#include <utils/utils.hpp>
#include "xsuite/ui/cli/install_commands.hpp"
#include "xsuite/ui/cli/catalog_commands.hpp"
#include "xsuite/ui/cli/app_commands.hpp"
#include "xsuite/ui/cli/arguments.hpp"
#include "xsuite/ui/tty/session.hpp"
#include "xsuite/ui/cli/Cli.hpp"
#include <x/term/tui/terminal/ITerminal.hpp>
#include <x/app/cli/completion.hpp>
#include <iostream>
#include <optional>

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
    else if (command == "catalog-build") this->_exit = xsuite::cli::run_catalog_build(this->_arguments, std::cout, std::cerr);
    else if (command == "catalog-verify") this->_exit = xsuite::cli::run_catalog_verify(this->_arguments, std::cout);
    else this->runApp_();
}

// The commands which read the computer and the catalog
void xsuite::cli::Cli::runApp_(void)
{
    const std::string& command = this->_arguments.command;
    const bool terminal = x::term::is_terminal();
    const bool doctor = this->_arguments.common.doctor;

    // Without a command nor a terminal there is nothing to open
    if (command == "open" && !doctor && !terminal && this->_arguments.common.interface != x::app::Interface::Tty) {
        this->_parser.help();
        return;
    }

    xsuite::ui::Context context;
    const xsuite::cli::Streams streams = {std::cin, std::cout, std::cerr, terminal};

    if (doctor) this->_exit = xsuite::cli::run_doctor(context, this->_arguments, streams);
    else if (command == "open") this->_exit = xsuite::tty::run_session(context);
    else if (command == "list") this->_exit = xsuite::cli::run_list(context, this->_arguments, streams);
    else if (command == "outdated") this->_exit = xsuite::cli::run_outdated(context, this->_arguments, streams);
    else if (command == "info") this->_exit = xsuite::cli::run_info(context, this->_arguments, streams);
    else if (command == "changelog") this->_exit = xsuite::cli::run_changelog(context, this->_arguments, streams);
    else if (command == "refresh") this->_exit = xsuite::cli::run_refresh(context, streams);
    else if (command.starts_with("source-")) this->_exit = xsuite::cli::run_source(context, this->_arguments, streams);
    else if (command == "install" || command == "update" || command == "remove" || command == "rollback")
        this->_exit = xsuite::cli::run_change(context, this->_arguments, streams);
    else if (command == "channel") this->_exit = xsuite::cli::run_channel(context, this->_arguments, streams);
    else if (command == "launch") this->_exit = xsuite::cli::run_launch(context, this->_arguments, streams);
    else this->_parser.help();
}
