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
##  @file Installer.cpp

File Description:
##  Unit tests of a plan applied, its actions run by a fake
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xsuite/core/install/Installer.hpp"
#include <x/app/service/InstanceLock.hpp>
#include <x/testkit/Sandbox.hpp>
#include <gtest/gtest.h>
#include <filesystem>
#include <string>
#include <vector>

class InstallerTest: public ::testing::Test {
    protected:
        x::testkit::Sandbox _sandbox;
        xsuite::install::Records _records{_sandbox.path("installs.json")};
        xsuite::install::Installer _installer{_sandbox.path("data"), _records};
        std::vector<std::string> _ran;

        // The programs named "fail" exit 3, the ones named "refused" never run
        xsuite::install::Executor executor(void)
        {
            return [this](const xsuite::source::Action& action, const x::app::OutputLine&) {
                x::app::PrivilegedResult result;

                this->_ran.push_back(action.command.front());
                result.refused = action.command.front() == "refused";
                result.code = action.command.front() == "fail" || result.refused ? 3 : 0;
                return result;
            };
        }

        xsuite::install::Plan plan(const std::vector<std::string>& programs)
        {
            xsuite::install::Plan plan;

            plan.app = "xnote";
            plan.record.built = "1.2.0";
            for (const std::string& program: programs)
                plan.actions.push_back({{program}, false, false});
            return plan;
        }
};

/* ------------------------------- Installer ------------------------------- */

TEST_F(InstallerTest, RunsTheActionsThenRemembers)
{
    const xsuite::install::Outcome outcome = this->_installer.apply(this->plan({"a", "b"}), this->executor());

    EXPECT_TRUE(outcome.ok);
    EXPECT_EQ(this->_ran, (std::vector<std::string>{"a", "b"}));
    EXPECT_EQ(this->_records.built("xnote"), "1.2.0");
}

TEST_F(InstallerTest, StopsAtAFailureAndCleansTheHalfBuild)
{
    xsuite::install::Plan plan = this->plan({"a", "fail", "c"});
    const std::filesystem::path work = this->_sandbox.path("data/build/xnote");

    plan.cleanBefore = {work};
    plan.folders = {work};
    const xsuite::install::Outcome outcome = this->_installer.apply(plan, this->executor());

    EXPECT_FALSE(outcome.ok);
    EXPECT_FALSE(outcome.refused);
    EXPECT_NE(outcome.message.find("exit 3"), std::string::npos);
    EXPECT_EQ(this->_ran, (std::vector<std::string>{"a", "fail"}));
    EXPECT_FALSE(std::filesystem::exists(work));
    EXPECT_FALSE(this->_records.built("xnote").has_value());
}

TEST_F(InstallerTest, SaysTheLastLineOfTheProgramWhichFailed)
{
    const xsuite::install::Executor talking = [](const xsuite::source::Action&, const x::app::OutputLine&) {
        x::app::PrivilegedResult result;

        result.code = 1;
        result.output = "reading\nxsuite: the file is not signed\n\n";
        return result;
    };
    const xsuite::install::Outcome outcome = this->_installer.apply(this->plan({"a"}), talking);

    EXPECT_NE(outcome.message.find(": xsuite: the file is not signed"), std::string::npos);
    EXPECT_EQ(outcome.message.find("reading"), std::string::npos);
}

TEST_F(InstallerTest, ToldWhenTheRightsAreRefused)
{
    EXPECT_TRUE(this->_installer.apply(this->plan({"refused"}), this->executor()).refused);
}

TEST_F(InstallerTest, GoesOnAfterAnOptionalFailure)
{
    xsuite::install::Plan plan = this->plan({"fail", "b"});

    plan.actions.front().optional = true;
    EXPECT_TRUE(this->_installer.apply(plan, this->executor()).ok);
}

TEST_F(InstallerTest, RemovesNothingOutsideItsFolder)
{
    xsuite::install::Plan plan = this->plan({});
    const std::filesystem::path outside = this->_sandbox.path("outside");

    (void)std::filesystem::create_directories(outside);
    plan.cleanAfter = {outside, this->_sandbox.path("data/../outside"), this->_sandbox.path("data")};
    EXPECT_TRUE(this->_installer.apply(plan, this->executor()).ok);
    EXPECT_TRUE(std::filesystem::exists(outside));
    EXPECT_TRUE(std::filesystem::exists(this->_sandbox.path("data")));
}

TEST_F(InstallerTest, RunsOneInstallationAtATime)
{
    (void)std::filesystem::create_directories(this->_sandbox.path("data"));
    x::app::InstanceLock lock(this->_sandbox.path("data/install.lock"));

    ASSERT_TRUE(lock.tryLock());
    const xsuite::install::Outcome outcome = this->_installer.apply(this->plan({"a"}), this->executor());

    EXPECT_FALSE(outcome.ok);
    EXPECT_TRUE(this->_ran.empty());
}
