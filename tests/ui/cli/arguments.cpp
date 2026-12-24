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
##  @file arguments.cpp

File Description:
##  Unit tests of the commands of the command line
\**************************************************************/

#define _Attribute
#define _Arguments
#define _Exception
#include <utils/utils.hpp>
#include "xsuite/ui/cli/arguments.hpp"
#include <gtest/gtest.h>
#include <string>
#include <vector>

static xsuite::cli::Arguments read(std::vector<std::string> words)
{
    utils::arguments::ArgParser parser("xsuite", "test");

    xsuite::cli::declare_commands(parser);
    words.insert(words.begin(), "xsuite");
    return xsuite::cli::read_arguments(parser.parse(words));
}

/* ------------------------------- arguments ------------------------------- */

TEST(Arguments, OpensWithoutACommand)
{
    EXPECT_EQ(read({}).command, "open");
    EXPECT_TRUE(read({"--version"}).common.version);
}

TEST(Arguments, ReadsACommandWithItsValuesAndFlags)
{
    const xsuite::cli::Arguments arguments = read({"--json", "manifest", "check", "a.toml"});

    EXPECT_EQ(arguments.command, "manifest-check");
    EXPECT_EQ(arguments.targets, std::vector<std::string>{"a.toml"});
    EXPECT_TRUE(arguments.common.json);
}

TEST(Arguments, ReadsTheValuesOfTheFlags)
{
    const xsuite::cli::Arguments arguments = read({"catalog", "refresh", "--snapshot", "s.json", "--fallback=proposed"});

    EXPECT_EQ(arguments.command, "catalog-refresh");
    EXPECT_EQ(xsuite::cli::flag_value(arguments, "snapshot", ""), "s.json");
    EXPECT_EQ(xsuite::cli::flag_value(arguments, "fallback", ""), "proposed");
    EXPECT_EQ(xsuite::cli::flag_value(arguments, "sources", "default"), "default");
    EXPECT_EQ(read({"catalog", "build", "--output", "out"}).command, "catalog-build");
}

TEST(Arguments, RefusesAnIncompleteCommand)
{
    EXPECT_THROW((void)read({"catalog", "verify"}), utils::exception::ErrorException);
    EXPECT_THROW((void)read({"manifest", "check", "--unknown"}), utils::exception::ErrorException);
}

TEST(Arguments, ReadsTheCommandsOnTheApplications)
{
    EXPECT_EQ(read({"list", "--json"}).command, "list");
    EXPECT_EQ(read({"outdated"}).command, "outdated");
    EXPECT_EQ(read({"info", "xnote"}).targets, std::vector<std::string>{"xnote"});
    EXPECT_EQ(read({"changelog", "xnote"}).command, "changelog");
    EXPECT_EQ(read({"source", "list"}).command, "source-list");
}

TEST(Arguments, ReadsTheValuesOfASourceInOrder)
{
    const xsuite::cli::Arguments arguments = read({"source", "add", "mine", "https://releases.test/catalog.json", "key.pem", "--yes"});

    EXPECT_EQ(arguments.command, "source-add");
    EXPECT_EQ(arguments.targets, (std::vector<std::string>{"mine", "https://releases.test/catalog.json", "key.pem"}));
    EXPECT_TRUE(arguments.flags.contains("yes"));
}

TEST(Arguments, ReadsTheCommandsWhichChangeTheComputer)
{
    const xsuite::cli::Arguments install = read({"install", "xnote", "--source", "--dry-run"});

    EXPECT_EQ(install.command, "install");
    EXPECT_EQ(install.targets, std::vector<std::string>{"xnote"});
    EXPECT_TRUE(install.flags.contains("source"));
    EXPECT_TRUE(install.flags.contains("dry-run"));
    EXPECT_TRUE(read({"update", "--all", "-y"}).flags.contains("yes"));
    EXPECT_EQ(read({"remove", "xnote"}).command, "remove");
    EXPECT_EQ(read({"source", "remove", "mine"}).command, "source-remove");
    EXPECT_EQ(read({"rollback", "xnote"}).command, "rollback");
    EXPECT_EQ(read({"channel", "xnote", "pre"}).targets, (std::vector<std::string>{"xnote", "pre"}));
    EXPECT_TRUE(read({"launch", "xnote", "--detach"}).flags.contains("detach"));
}

TEST(Arguments, ReadsTheWebPage)
{
    const xsuite::cli::Arguments arguments = read({"--web", "--port", "8080", "--no-open"});

    EXPECT_EQ(arguments.command, "open");
    EXPECT_EQ(arguments.common.interface, x::app::Interface::Web);
    EXPECT_EQ(xsuite::cli::flag_value(arguments, "port", "0"), "8080");
    EXPECT_TRUE(arguments.flags.contains("no-open"));
}

TEST(Arguments, ReadsTheWindow)
{
    EXPECT_EQ(read({"--gui"}).common.interface, x::app::Interface::Gui);
}

TEST(Arguments, ReadsThePoliciesAndTheAgent)
{
    const xsuite::cli::Arguments policy = read({"policy", "xnote", "scheduled", "--at", "mon 04:00"});

    EXPECT_EQ(read({"policy"}).command, "policy");
    EXPECT_EQ(policy.targets, (std::vector<std::string>{"xnote", "scheduled"}));
    EXPECT_EQ(xsuite::cli::flag_value(policy, "at", ""), "mon 04:00");
    EXPECT_EQ(read({"agent", "run", "--all"}).command, "agent-run");
    EXPECT_TRUE(read({"agent", "run", "--all"}).flags.contains("all"));
    EXPECT_EQ(read({"agent", "watch"}).command, "agent-watch");
    EXPECT_EQ(read({"asset", "fetch", "https://releases.test/a.zip", std::string(64, 'a'), "10", "a.zip"}).command,
        "asset-fetch");
}

TEST(Arguments, ReadsTheCommandsOnTheBundle)
{
    const xsuite::cli::Arguments create = read({"bundle", "create", "usb", "--for", "apt", "--apps=xnote,xdesk", "--limit", "50"});

    EXPECT_EQ(create.command, "bundle-create");
    EXPECT_EQ(create.targets, std::vector<std::string>{"usb"});
    EXPECT_EQ(xsuite::cli::flag_value(create, "for", ""), "apt");
    EXPECT_EQ(xsuite::cli::flag_value(create, "apps", ""), "xnote,xdesk");
    EXPECT_EQ(xsuite::cli::flag_value(create, "limit", ""), "50");
    EXPECT_EQ(read({"bundle", "use", "usb"}).command, "bundle-use");
    EXPECT_EQ(read({"bundle", "status"}).command, "bundle-status");
    EXPECT_EQ(read({"bundle", "forget"}).command, "bundle-forget");
    EXPECT_THROW((void)read({"bundle", "use"}), utils::exception::ErrorException);
}

TEST(Arguments, ReadsTheCommandsOfRoot)
{
    const xsuite::cli::Arguments install = read({"root", "install", "/media/usb", "xnote", "1.2.0"});

    EXPECT_EQ(install.command, "root-install");
    EXPECT_EQ(install.targets, (std::vector<std::string>{"/media/usb", "xnote", "1.2.0"}));
    EXPECT_EQ(read({"root", "restore", "kept", "xnote-pre", "xnote", "1.0.0-1"}).command, "root-restore");
    EXPECT_THROW((void)read({"root", "install", "usb"}), utils::exception::ErrorException);
}

TEST(Arguments, ReadsTheCommandOfMiscellaneous)
{
    const xsuite::cli::Arguments arguments = read({"misc", "install", "ai-utils", "rtk,comments", "--dry-run"});

    EXPECT_EQ(arguments.command, "misc");
    EXPECT_EQ(arguments.targets, (std::vector<std::string>{"install", "ai-utils", "rtk,comments"}));
    EXPECT_TRUE(arguments.flags.contains("dry-run"));
    EXPECT_EQ(read({"misc"}).targets, std::vector<std::string>{});
    EXPECT_TRUE(read({"misc", "gain", "--json"}).common.json);
}
