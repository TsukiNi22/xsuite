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
##  @file installed.cpp

File Description:
##  Unit tests of the installed versions and of the state of an application
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/core/status/installed.hpp"
#include "tools/MockPackageManager.hpp"
#include "tools/samples.hpp"
#include <gtest/gtest.h>
#include <optional>
#include <string>

static std::optional<std::string> no_program(const x::suite::Manifest&)
{
    return std::nullopt;
}

static std::optional<std::string> old_program(const x::suite::Manifest&)
{
    return "1.0.0";
}

/* ------------------------------- is_newer ------------------------------- */

TEST(Installed, ComparesTheVersions)
{
    EXPECT_TRUE(xsuite::status::is_newer("1.3.0", "1.2.0"));
    EXPECT_FALSE(xsuite::status::is_newer("1.2.0", "1.3.0"));
    EXPECT_TRUE(xsuite::status::is_newer("1.2.0", "1.2.0-pre"));
}

TEST(Installed, CountsTheBuildOnlyWhenBothHaveOne)
{
    EXPECT_FALSE(xsuite::status::is_newer("1.2.0", "1.2.0-1"));
    EXPECT_FALSE(xsuite::status::is_newer("1.2.0-1", "1.2.0"));
    EXPECT_TRUE(xsuite::status::is_newer("1.2.0-3.fc44", "1.2.0-2.fc44"));
}

/* ------------------------------- read_installed ------------------------------- */

TEST(Installed, PrefersThePackageOfThePreChannel)
{
    tests::tools::MockPackageManager packages;
    packages.packages = {{"xnote", "1.1.0-1"}, {"xnote-pre", "1.2.0-1"}};

    const std::optional<xsuite::status::Installed> found =
        xsuite::status::read_installed(tests::tools::make_entry("xnote"), packages, no_program);

    ASSERT_TRUE(found.has_value());
    EXPECT_EQ(found->package, "xnote-pre");
    EXPECT_EQ(found->channel, xsuite::catalog::Channel::Pre);
}

TEST(Installed, AsksTheProgramWithoutAPackage)
{
    xsuite::catalog::Entry entry = tests::tools::make_entry("xnote");
    const tests::tools::MockPackageManager packages;

    EXPECT_FALSE(xsuite::status::read_installed(entry, packages, old_program).has_value());
    entry.manifest.program = "xnote";
    const std::optional<xsuite::status::Installed> found = xsuite::status::read_installed(entry, packages, old_program);

    ASSERT_TRUE(found.has_value());
    EXPECT_EQ(found->version, "1.0.0");
    EXPECT_EQ(found->origin, xsuite::status::Origin::Program);
    EXPECT_FALSE(xsuite::status::read_installed(entry, packages, no_program).has_value());
}

/* ------------------------------- make_view ------------------------------- */

TEST(Installed, GivesTheStateOfAnApplication)
{
    xsuite::catalog::Entry entry = tests::tools::make_entry("xnote");
    const xsuite::status::Installed old = {"1.0.0-1", "xnote"};
    const xsuite::status::Installed current = {"1.2.0-1", "xnote"};

    EXPECT_EQ(xsuite::status::make_view(entry, std::nullopt, std::nullopt).state, xsuite::status::State::NotInstalled);
    EXPECT_EQ(xsuite::status::make_view(entry, std::nullopt, old).state, xsuite::status::State::Outdated);
    EXPECT_EQ(xsuite::status::make_view(entry, std::nullopt, current).state, xsuite::status::State::UpToDate);
    entry.releases.clear();
    EXPECT_EQ(xsuite::status::make_view(entry, std::nullopt, old).state, xsuite::status::State::Unknown);
}

TEST(Installed, NamesEveryState)
{
    EXPECT_EQ(xsuite::status::state_name(xsuite::status::State::NotInstalled), "not-installed");
    EXPECT_EQ(xsuite::status::state_name(xsuite::status::State::NotReleased), "not-released");
    EXPECT_EQ(xsuite::status::state_name(xsuite::status::State::UpToDate), "up-to-date");
    EXPECT_EQ(xsuite::status::state_name(xsuite::status::State::Outdated), "outdated");
    EXPECT_EQ(xsuite::status::state_name(xsuite::status::State::Unknown), "unknown");
}

TEST(Installed, CountsABuildOfTheHubBeforeAProgram)
{
    xsuite::catalog::Entry entry = tests::tools::make_entry("xnote");
    const tests::tools::MockPackageManager packages;

    entry.manifest.program = "xnote";
    entry.releases.front().pre = true;
    const std::optional<xsuite::status::Installed> found =
        xsuite::status::read_installed(entry, packages, old_program, "1.2.0");

    ASSERT_TRUE(found.has_value());
    EXPECT_EQ(found->origin, xsuite::status::Origin::Source);
    EXPECT_EQ(found->version, "1.2.0");
    EXPECT_EQ(found->channel, xsuite::catalog::Channel::Pre);
}
