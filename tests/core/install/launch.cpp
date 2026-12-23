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
##  @file launch.cpp

File Description:
##  Unit tests of the command which starts an application
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xsuite/core/status/installed.hpp"
#include "xsuite/core/install/launch.hpp"
#include "tools/samples.hpp"
#include <x/testkit/Sandbox.hpp>
#include <gtest/gtest.h>
#include <filesystem>
#include <optional>
#include <fstream>
#include <string>
#include <vector>

static xsuite::status::AppView view_of(const xsuite::catalog::Entry& entry, const xsuite::status::Origin origin)
{
    return xsuite::status::make_view(entry, std::nullopt,
        xsuite::status::Installed{"1.2.0", "", xsuite::catalog::Channel::Stable, origin});
}

/* ------------------------------- launch_command ------------------------------- */

TEST(Launch, TakesTheProgramOfTheManifest)
{
    xsuite::catalog::Entry entry = tests::tools::make_entry("xnote");

    entry.manifest.program = "xnote-bin --version";
    const xsuite::install::LaunchCommand command =
        xsuite::install::launch_command(view_of(entry, xsuite::status::Origin::Package), "data", {"--tty"});

    EXPECT_EQ(command.program, "xnote-bin");
    EXPECT_EQ(command.arguments, std::vector<std::string>{"--tty"});
}

TEST(Launch, StartsTheBuildFromItsFolder)
{
    const xsuite::install::LaunchCommand command =
        xsuite::install::launch_command(view_of(tests::tools::make_entry("xnote"), xsuite::status::Origin::Source), "data");

    EXPECT_EQ(std::filesystem::path(command.program), std::filesystem::path("data/apps/xnote/1.2.0/bin/xnote"));
    EXPECT_TRUE(command.arguments.empty());
}

TEST(Launch, StartsTheProgramAtTheRootOfAnUnpackedArchive)
{
    x::testkit::Sandbox sandbox;
    const std::filesystem::path folder = sandbox.path("data") / "apps" / "xnote" / "1.2.0";

    (void)std::filesystem::create_directories(folder);
    std::ofstream(folder / "xnote.exe") << "program";

    const xsuite::install::LaunchCommand command = xsuite::install::launch_command(
        view_of(tests::tools::make_entry("xnote"), xsuite::status::Origin::Source), sandbox.path("data"));

    EXPECT_EQ(std::filesystem::path(command.program), folder / "xnote.exe");
}

TEST(Launch, RefusesALibraryAnAbsentOneAndAPath)
{
    xsuite::catalog::Entry entry = tests::tools::make_entry("xnote");

    EXPECT_THROW((void)xsuite::install::launch_command(xsuite::status::make_view(entry, std::nullopt, std::nullopt), "data"),
        utils::exception::ErrorException);
    entry.manifest.program = "/bin/anything";
    EXPECT_THROW((void)xsuite::install::launch_command(view_of(entry, xsuite::status::Origin::Package), "data"),
        utils::exception::ErrorException);
    entry.kind = xsuite::catalog::Kind::Library;
    EXPECT_THROW((void)xsuite::install::launch_command(view_of(entry, xsuite::status::Origin::Package), "data"),
        utils::exception::ErrorException);
}
