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
#include "xsuite/ui/cli/catalog_commands.hpp"
#include "xsuite/ui/cli/arguments.hpp"
#include "xsuite/ui/cli/Cli.hpp"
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
    else this->_parser.help();
}
