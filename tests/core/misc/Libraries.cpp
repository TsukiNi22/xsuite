/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 24/12/2026 by @author TsukiNi

File Name:
##  @file Libraries.cpp

File Description:
##  Unit tests of the packages of libutils and libx
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xsuite/core/misc/Libraries.hpp"
#include "tools/MockPackageManager.hpp"
#include "xsuite/core/misc/read.hpp"
#include <x/testkit/Sandbox.hpp>
#include <gtest/gtest.h>
#include <string>
#include <vector>

class LibrariesTest: public ::testing::Test {
    protected:
        x::testkit::Sandbox _sandbox;
        tests::tools::MockPackageManager _packages;
        xsuite::settings::Settings _settings{_sandbox.path("settings.toml")};
        xsuite::misc::Libraries _libraries{_packages, _settings};
};

/* ------------------------------- Libraries ------------------------------- */

TEST_F(LibrariesTest, ShowsTheLibraryAndItsPackages)
{
    this->_packages.packages = {{"libx", "0.7.0"}, {"libx-dev", "0.7.0"}};
    const xsuite::misc::Overview overview = this->_libraries.overview(xsuite::misc::Tool::Libx);
    const xsuite::misc::Row* dev = xsuite::misc::find_row(overview.rows, "libx-dev");
    const xsuite::misc::Row* optimized = xsuite::misc::find_row(overview.rows, "libx-op");

    ASSERT_FALSE(overview.rows.empty());
    EXPECT_EQ(overview.rows.front().detail, "libx 0.7.0");
    // The library itself is installed like an application
    EXPECT_TRUE(overview.rows.front().operations.empty());
    ASSERT_NE(dev, nullptr);
    EXPECT_EQ(dev->state, xsuite::misc::State::Installed);
    ASSERT_NE(optimized, nullptr);
    EXPECT_EQ(optimized->operations, (std::vector{xsuite::misc::Operation::Install}));
}

TEST_F(LibrariesTest, KeepsTheInstalledChannel)
{
    this->_packages.packages = {{"libutils-pre", "5.0.0"}};
    EXPECT_EQ(this->_libraries.overview(xsuite::misc::Tool::Libutils).rows.front().detail, "libutils-pre 5.0.0");
}

TEST_F(LibrariesTest, AnInstallIsUndoneByItsRemoval)
{
    const xsuite::misc::Change change = this->_libraries.change(
        {xsuite::misc::Tool::Libutils, xsuite::misc::Operation::Install, {"libutils-dev"}});

    ASSERT_EQ(change.plan.actions.size(), 1u);
    EXPECT_EQ(change.plan.actions.front().command, (std::vector<std::string>{"mock", "install", "libutils-dev"}));
    ASSERT_EQ(change.undo.size(), 1u);
    EXPECT_EQ(change.undo.front().command, (std::vector<std::string>{"mock", "remove", "libutils-dev"}));
    EXPECT_TRUE(change.files.empty());
}

TEST_F(LibrariesTest, RefusesAnythingElse)
{
    EXPECT_THROW((void)this->_libraries.change({xsuite::misc::Tool::Libx, xsuite::misc::Operation::Install, {"bash"}}),
        utils::exception::ErrorException);
}

TEST_F(LibrariesTest, HasNothingWithoutPackages)
{
    this->_packages.assets = true;
    const xsuite::misc::Overview overview = this->_libraries.overview(xsuite::misc::Tool::Libx);

    ASSERT_EQ(overview.rows.size(), 1u);
    EXPECT_EQ(overview.rows.front().state, xsuite::misc::State::Unavailable);
    ASSERT_EQ(overview.notes.size(), 1u);
    EXPECT_EQ(overview.notes.front().key, "misc.missing.packages");
}
