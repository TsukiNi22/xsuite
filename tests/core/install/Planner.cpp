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
##  @file Planner.cpp

File Description:
##  Unit tests of the plans: what would run, what is refused
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xsuite/core/status/installed.hpp"
#include "xsuite/core/install/Planner.hpp"
#include "tools/MockPackageManager.hpp"
#include "tools/samples.hpp"
#include <x/testkit/Sandbox.hpp>
#include <gtest/gtest.h>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

static xsuite::catalog::Entry packaged(const std::string& name)
{
    xsuite::catalog::Entry entry = tests::tools::make_entry(name);

    entry.universe.stable = "1.2.0";
    return entry;
}

// With a Windows archive in its release
static xsuite::catalog::Entry archived(const std::string& name)
{
    xsuite::catalog::Entry entry = packaged(name);

    entry.manifest.windowsAsset = name + "-windows-x64.zip";
    entry.releases.front().assets.push_back({entry.manifest.windowsAsset, "https://example.org/" + name + ".zip",
        std::string(64, 'a'), 10});
    return entry;
}

static xsuite::status::AppView absent(const xsuite::catalog::Entry& entry)
{
    return xsuite::status::make_view(entry, std::nullopt, std::nullopt);
}

static xsuite::status::AppView present(const xsuite::catalog::Entry& entry, const std::string& version,
    const xsuite::status::Origin origin)
{
    const std::string package = origin == xsuite::status::Origin::Package ? entry.manifest.universe : "";

    return xsuite::status::make_view(entry, std::nullopt,
        xsuite::status::Installed{version, package, xsuite::catalog::Channel::Stable, origin});
}

class PlannerTest: public ::testing::Test {
    protected:
        x::testkit::Sandbox _sandbox;
        tests::tools::MockPackageManager _packages;
        xsuite::install::Records _records{_sandbox.path("installs.json")};
        xsuite::install::Planner _planner{_packages, _records, _sandbox.path("data"), 2};
};

/* ------------------------------- Planner ------------------------------- */

TEST_F(PlannerTest, InstallsThePackage)
{
    const xsuite::install::Plan plan = this->_planner.install(absent(packaged("xnote")), false);

    EXPECT_EQ(plan.package, "xnote");
    EXPECT_EQ(plan.to, "1.2.0");
    ASSERT_EQ(plan.actions.size(), 1u);
    EXPECT_EQ(plan.actions[0].command, (std::vector<std::string>{"mock", "install", "xnote"}));
}

TEST_F(PlannerTest, BuildsFromTheSourcesInTheDataFolder)
{
    const xsuite::install::Plan plan = this->_planner.install(absent(packaged("xnote")), true);

    EXPECT_TRUE(plan.package.empty());
    EXPECT_EQ(plan.record.built, "1.2.0");
    EXPECT_EQ(plan.actions.size(), 4u);
    EXPECT_EQ(plan.cleanBefore.back(), this->_planner.builtFolder("xnote", "1.2.0"));
}

TEST_F(PlannerTest, RefusesWhatCantBeInstalled)
{
    const xsuite::catalog::Entry unpackaged = tests::tools::make_entry("xnote");

    EXPECT_THROW((void)this->_planner.install(absent(unpackaged), false), utils::exception::ErrorException);
    EXPECT_THROW((void)this->_planner.install(present(packaged("xnote"), "1.0.0", xsuite::status::Origin::Package), false),
        utils::exception::ErrorException);
}

TEST_F(PlannerTest, NeverTouchesWhatWasInstalledByHand)
{
    const xsuite::status::AppView view = present(packaged("xnote"), "1.0.0", xsuite::status::Origin::Program);

    EXPECT_FALSE(this->_planner.wantsUpdate(view));
    EXPECT_THROW((void)this->_planner.update(view), utils::exception::ErrorException);
    EXPECT_THROW((void)this->_planner.remove(view), utils::exception::ErrorException);
}

TEST_F(PlannerTest, KeepsTheCurrentPackageBeforeAnUpdate)
{
    const xsuite::install::Plan plan =
        this->_planner.update(present(packaged("xnote"), "1.0.0", xsuite::status::Origin::Package));

    ASSERT_EQ(plan.actions.size(), 2u);
    EXPECT_EQ(plan.actions[0].command, (std::vector<std::string>{"mock", "keep", "xnote", "1.0.0"}));
    EXPECT_EQ(plan.actions[1].command, (std::vector<std::string>{"mock", "upgrade", "xnote"}));
    ASSERT_TRUE(plan.record.previous.has_value());
    EXPECT_EQ(plan.record.previous->version, "1.0.0");
}

TEST_F(PlannerTest, RefusesAnUpdateWhenUpToDate)
{
    EXPECT_THROW((void)this->_planner.update(present(packaged("xnote"), "1.2.0", xsuite::status::Origin::Package)),
        utils::exception::ErrorException);
}

TEST_F(PlannerTest, RemovesABuildWithoutRunningAnything)
{
    const xsuite::install::Plan plan = this->_planner.remove(present(packaged("xnote"), "1.2.0", xsuite::status::Origin::Source));

    EXPECT_TRUE(plan.actions.empty());
    EXPECT_EQ(plan.cleanAfter.size(), 2u);
    EXPECT_FALSE(plan.record.built.has_value());
}

TEST_F(PlannerTest, GoesBackOnlyToAKnownVersion)
{
    const xsuite::status::AppView view = present(packaged("xnote"), "1.2.0", xsuite::status::Origin::Package);
    xsuite::install::Record record;

    EXPECT_THROW((void)this->_planner.rollback(view), utils::exception::ErrorException);
    record.previous = xsuite::install::Target{"1.1.0", "xnote"};
    this->_records.set("xnote", record);
    const xsuite::install::Plan plan = this->_planner.rollback(view);

    EXPECT_EQ(plan.to, "1.1.0");
    EXPECT_EQ(plan.actions.back().command, (std::vector<std::string>{"mock", "restore", "xnote", "1.1.0"}));
    this->_packages.restorable = false;
    EXPECT_THROW((void)this->_planner.rollback(view), utils::exception::ErrorException);
}

TEST_F(PlannerTest, GoesBackToABuildStillThere)
{
    const xsuite::status::AppView view = present(packaged("xnote"), "1.2.0", xsuite::status::Origin::Source);
    xsuite::install::Record record;

    record.built = "1.2.0";
    record.previous = xsuite::install::Target{"1.1.0", ""};
    this->_records.set("xnote", record);
    EXPECT_THROW((void)this->_planner.rollback(view), utils::exception::ErrorException);
    (void)std::filesystem::create_directories(this->_planner.builtFolder("xnote", "1.1.0"));
    const xsuite::install::Plan plan = this->_planner.rollback(view);

    EXPECT_TRUE(plan.actions.empty());
    EXPECT_EQ(plan.record.built, "1.1.0");
}

TEST_F(PlannerTest, UnpacksTheArchiveWhereThereIsNoPackage)
{
    this->_packages.assets = true;

    const xsuite::install::Plan plan = this->_planner.install(absent(archived("xnote")), false);
    const std::filesystem::path folder = this->_planner.builtFolder("xnote", "1.2.0");

    EXPECT_TRUE(plan.package.empty());
    EXPECT_EQ(plan.record.built, "1.2.0");
    ASSERT_EQ(plan.actions.size(), 1u);
    EXPECT_EQ(plan.actions[0].command[2], "xnote-windows-x64.zip");
    EXPECT_EQ(plan.actions[0].command[4], folder.string());
    EXPECT_EQ(plan.folders.back(), folder);
    EXPECT_FALSE(plan.actions[0].root);
}

TEST_F(PlannerTest, RefusesAReleaseWithoutItsArchive)
{
    this->_packages.assets = true;

    xsuite::catalog::Entry missing = archived("xnote");
    xsuite::catalog::Entry foreign = archived("xnote");

    missing.releases.front().assets.clear();
    foreign.manifest.windowsAsset = "../xnote.zip";
    EXPECT_THROW((void)this->_planner.install(absent(missing), false), utils::exception::ErrorException);
    EXPECT_THROW((void)this->_planner.install(absent(foreign), false), utils::exception::ErrorException);
    EXPECT_THROW((void)this->_planner.install(absent(packaged("xnote")), false), utils::exception::ErrorException);
}
