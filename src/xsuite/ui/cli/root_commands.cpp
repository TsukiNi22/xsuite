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
##  @file root_commands.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xsuite/ui/cli/root_commands.hpp"
#include "xsuite/platform/root.hpp"
#include <x/app/privilege/Privilege.hpp>
#include <x/suite/update/key.hpp>
#include <string_view>
#include <optional>
#include <string>

int xsuite::cli::run_root(const xsuite::cli::Arguments& arguments, std::ostream& out, std::ostream& err)
{
    if (!x::app::is_elevated()) {
        err << "xsuite: the 'root' commands are run by xsuite itself, with the rights of root" << std::endl;
        return KO;
    }

    // The built-in key only: no setting of an account is read here
    const std::optional<xsuite::install::RootHost> host = xsuite::platform::root_host(std::string(x::suite::UPDATE_PUBLIC_KEY));

    if (!host) {
        err << "xsuite: nothing is installed from a bundle with the rights of root on this computer" << std::endl;
        return KO;
    }

    const x::app::OutputLine line = [&out](const std::string_view text) {out << text << std::endl;};
    const std::vector<std::string>& targets = arguments.targets;
    const xsuite::install::Outcome outcome = arguments.command == "root-install"
        ? xsuite::install::root_bundle({targets.at(0), targets.at(1), targets.at(2)}, *host, line)
        : xsuite::install::root_restore({targets.at(0), targets.at(1), targets.at(2), targets.at(3)}, *host, line);

    if (outcome.ok) return OK;
    err << "xsuite: " << outcome.message << std::endl;
    return KO;
}
