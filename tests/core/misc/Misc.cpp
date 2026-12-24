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
##  @file Misc.cpp

File Description:
##  Unit tests of the Miscellaneous section
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "tools/MockPackageManager.hpp"
#include "xsuite/core/misc/Misc.hpp"
#include "tools/MockPrograms.hpp"
#include <x/testkit/Sandbox.hpp>
#include <gtest/gtest.h>
#include <string>
#include <vector>

class MiscTest: public ::testing::Test {
    protected:
        x::testkit::Sandbox _sandbox;
        tests::tools::MockPackageManager _packages;
        xsuite::settings::Settings _settings{_sandbox.path("settings.toml")};
        xsuite::install::Records _records{_sandbox.path("installs.json")};
        xsuite::install::Installer _installer{_sandbox.path("data"), _records};
        xsuite::misc::Misc _misc{
            xsuite::misc::read_places(tests::tools::environment(), _sandbox.path("home"), _sandbox.path("data")), _packages, _settings,
            [](const std::string&, const std::vector<std::string>&) {return x::app::CommandResult{1, ""};},
            [](const std::string&) {return false;}};
        bool _refused = false;

        // "mock install <package>" and "mock remove <package>" change the installed ones
        xsuite::install::Executor executor(void)
        {
            return [this](const xsuite::source::Action& action, const x::app::OutputLine&) {
                x::app::PrivilegedResult result;

                result.refused = this->_refused;
                result.code = this->_refused ? 1 : 0;
                if (this->_refused) return result;
                if (action.command.at(1) == "install") this->_packages.packages[action.command.at(2)] = "0.7.0";
                if (action.command.at(1) == "remove") (void)this->_packages.packages.erase(action.command.at(2));
                return result;
            };
        }

        xsuite::misc::Change install(void) const
            {return this->_misc.change({xsuite::misc::Tool::Libx, xsuite::misc::Operation::Install, {"libx-dev"}});};
};

/* ------------------------------- Misc ------------------------------- */

TEST_F(MiscTest, GivesTheRowsOfOneTool)
{
    const xsuite::misc::Overview overview = this->_misc.overview(xsuite::misc::Tool::Libx);

    ASSERT_FALSE(overview.rows.empty());
    for (const xsuite::misc::Row& row: overview.rows)
        EXPECT_EQ(row.tool, xsuite::misc::Tool::Libx) << row.name;
}

TEST_F(MiscTest, AChangeCanBeUndone)
{
    const xsuite::misc::Change change = this->install();

    EXPECT_EQ(change.plan.app, "misc-libx");
    ASSERT_TRUE(this->_misc.apply(change, this->_installer, this->executor()).ok);
    EXPECT_TRUE(this->_packages.packages.contains("libx-dev"));
    ASSERT_EQ(this->_misc.history().size(), 1u);

    const xsuite::misc::Change undo = this->_misc.change(
        {xsuite::misc::Tool::Libx, xsuite::misc::Operation::Undo, {this->_misc.history().front().name}});
    ASSERT_TRUE(this->_misc.apply(undo, this->_installer, this->executor()).ok);
    EXPECT_FALSE(this->_packages.packages.contains("libx-dev"));
    // The undo has its own entry, the first one is marked
    ASSERT_EQ(this->_misc.history().size(), 2u);
    EXPECT_EQ(this->_misc.history().back().state, xsuite::misc::State::Undone);
}

TEST_F(MiscTest, RefusedRightsLeaveNoEntry)
{
    this->_refused = true;
    EXPECT_TRUE(this->_misc.apply(this->install(), this->_installer, this->executor()).refused);
    EXPECT_TRUE(this->_misc.history().empty());
}

TEST_F(MiscTest, UndoesOneEntryAtATime)
{
    EXPECT_THROW((void)this->_misc.change({xsuite::misc::Tool::Libx, xsuite::misc::Operation::Undo, {}}),
        utils::exception::ErrorException);
}
