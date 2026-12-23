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
##  @file Round.cpp

File Description:
##  Unit tests of one round of the agent
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/core/policy/policy.hpp"
#include "xsuite/core/policy/Round.hpp"
#include "tools/samples.hpp"
#include <x/testkit/Sandbox.hpp>
#include <gtest/gtest.h>
#include <chrono>
#include <string>
#include <vector>
#include <map>

/* ------------------------------- Round ------------------------------- */

static const std::chrono::local_seconds NOW = std::chrono::local_days{std::chrono::year{2026} / 12 / 23}
    + std::chrono::hours{12};

static xsuite::status::AppView outdated(const std::string& name)
{
    xsuite::status::AppView view;

    view.entry = tests::tools::make_entry(name);
    view.installed = xsuite::status::Installed{"1.0.0", name, xsuite::catalog::Channel::Stable,
        xsuite::status::Origin::Package};
    view.latest = "1.2.0";
    view.state = xsuite::status::State::Outdated;
    return view;
}

class RoundTest: public ::testing::Test {
    protected:
        x::testkit::Sandbox _sandbox;
        xsuite::policy::AgentState _state{_sandbox.path("agent.json")};
        std::map<std::string, xsuite::policy::Policy> _policies;
        std::vector<std::string> _updated;
        std::string _refusal; // of the update

        std::vector<xsuite::policy::Report> round(const std::vector<std::string>& names, const bool watching = false,
            const std::chrono::local_seconds now = NOW)
        {
            const xsuite::policy::Hooks hooks = {
                [this](const std::string& name) {return this->_policies[name];},
                [](const xsuite::status::AppView&) {return true;},
                [this](const xsuite::status::AppView& view) {
                    this->_updated.push_back(view.entry.manifest.name);
                    return this->_refusal;
                },
            };
            std::vector<xsuite::status::AppView> views;

            for (const std::string& name: names)
                views.push_back(outdated(name));
            return xsuite::policy::run_round(views, hooks, this->_state, now, watching);
        }
};

TEST_F(RoundTest, LeavesTheManualOnes)
{
    EXPECT_TRUE(this->round({"xnote"}).empty());
    EXPECT_TRUE(this->_updated.empty());
}

TEST_F(RoundTest, TellsANewVersionOnce)
{
    this->_policies["xnote"] = {xsuite::policy::Mode::Notify, {}};

    const std::vector<xsuite::policy::Report> reports = this->round({"xnote"});

    ASSERT_EQ(reports.size(), 1u);
    EXPECT_TRUE(reports.front().news == xsuite::policy::News::Available);
    EXPECT_EQ(reports.front().version, "1.2.0");
    EXPECT_TRUE(this->round({"xnote"}).empty());
    EXPECT_TRUE(this->_updated.empty());
}

TEST_F(RoundTest, UpdatesOnAReleaseAndTellsAFailureOnce)
{
    this->_policies["xnote"] = {xsuite::policy::Mode::Triggered, {}};
    this->_refusal = "no space";

    const std::vector<xsuite::policy::Report> reports = this->round({"xnote"});

    ASSERT_EQ(reports.size(), 1u);
    EXPECT_TRUE(reports.front().news == xsuite::policy::News::Failed);
    EXPECT_EQ(reports.front().detail, "no space");
    // The failed version isn't tried again
    EXPECT_TRUE(this->round({"xnote"}).empty());
    EXPECT_EQ(this->_updated.size(), 1u);
}

TEST_F(RoundTest, WaitsForTheNextChosenTime)
{
    this->_policies["xnote"] = {xsuite::policy::Mode::Scheduled, {-1, 4, 0}};

    // The first round only arms the schedule
    EXPECT_TRUE(this->round({"xnote"}).empty());
    EXPECT_TRUE(this->round({"xnote"}, false, NOW + std::chrono::hours{1}).empty());

    const std::vector<xsuite::policy::Report> reports = this->round({"xnote"}, false, NOW + std::chrono::days{1});

    ASSERT_EQ(reports.size(), 1u);
    EXPECT_TRUE(reports.front().news == xsuite::policy::News::Updated);
    EXPECT_EQ(this->_updated, std::vector<std::string>{"xnote"});
}

TEST_F(RoundTest, KeepsTheAutomaticOnesForTheWatchingService)
{
    this->_policies["xnote"] = {xsuite::policy::Mode::Automatic, {}};
    this->_policies["xdesk"] = {xsuite::policy::Mode::Triggered, {}};

    EXPECT_EQ(this->round({"xnote", "xdesk"}, true).size(), 1u);
    EXPECT_EQ(this->_updated, std::vector<std::string>{"xnote"});
    EXPECT_EQ(this->round({"xnote", "xdesk"}).size(), 1u);
    EXPECT_EQ(this->_updated, (std::vector<std::string>{"xnote", "xdesk"}));
}

TEST_F(RoundTest, NeverUpdatesTheOneWhichUpdatesItself)
{
    this->_policies["xcluster"] = {xsuite::policy::Mode::Triggered, {}};

    EXPECT_TRUE(xsuite::policy::is_handed_over("xcluster"));
    EXPECT_FALSE(xsuite::policy::is_handed_over("xnote"));

    const std::vector<xsuite::policy::Report> reports = this->round({"xcluster"});

    ASSERT_EQ(reports.size(), 1u);
    EXPECT_TRUE(reports.front().news == xsuite::policy::News::Available);
    EXPECT_TRUE(this->_updated.empty());
}
