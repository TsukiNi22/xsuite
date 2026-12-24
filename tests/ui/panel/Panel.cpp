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
##  @file Panel.cpp

File Description:
##  Unit tests of the panel of the window and of the page
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/ui/panel/Panel.hpp"
#include "tools/MockBackend.hpp"
#include <gtest/gtest.h>
#include <string>

/* ------------------------------- Panel ------------------------------- */

static bool contains(const std::vector<std::string>& lines, const std::string& part)
{
    for (const std::string& line: lines) {
        if (line.find(part) != std::string::npos) return true;
    }
    return false;
}

class PanelTest: public ::testing::Test {
    protected:
        tests::tools::MockBackend _backend;

        void SetUp(void) override
        {
            this->_backend.installed = {"xnote"};
        }
};

TEST_F(PanelTest, LoadsTheApplicationsAndWhatRuns)
{
    const xsuite::panel::Panel panel(this->_backend, x::design::Language::En);
    const xsuite::panel::State state = panel.state();

    ASSERT_EQ(state.views.size(), 2u);
    ASSERT_TRUE(state.runtimes.contains("xnote"));
    EXPECT_FALSE(state.runtimes.contains("xdesk"));
    EXPECT_TRUE(state.task.empty());
}

TEST_F(PanelTest, RefreshesAndKeepsTheProblems)
{
    xsuite::panel::Panel panel(this->_backend, x::design::Language::En);
    const std::uint64_t before = panel.version();

    this->_backend.found = {"no network"};
    EXPECT_TRUE(panel.refresh());
    panel.wait();
    EXPECT_TRUE(panel.state().task.empty());
    EXPECT_TRUE(contains(panel.state().problems, "no network"));
    EXPECT_GT(panel.version(), before);
}

TEST_F(PanelTest, RunsOnlyTheAcceptedProposal)
{
    xsuite::panel::Panel panel(this->_backend, x::design::Language::En);
    const xsuite::panel::Proposal proposal = panel.propose(xsuite::panel::Request::Install, "xdesk");

    ASSERT_NE(proposal.id, 0u);
    EXPECT_TRUE(contains(proposal.lines, "mock install xdesk"));
    EXPECT_FALSE(panel.accept(proposal.id + 1));
    ASSERT_TRUE(panel.accept(proposal.id));
    panel.wait();
    EXPECT_EQ(panel.state().succeeded, true);
    EXPECT_TRUE(contains(panel.state().log, "output of xdesk"));
    EXPECT_TRUE(contains(panel.state().log, "xdesk 1.2.0 is installed."));
    EXPECT_FALSE(panel.accept(proposal.id));
}

TEST_F(PanelTest, TellsAFailedChange)
{
    this->_backend.works = false;
    xsuite::panel::Panel panel(this->_backend, x::design::Language::En);

    ASSERT_TRUE(panel.accept(panel.propose(xsuite::panel::Request::Install, "xdesk").id));
    panel.wait();
    EXPECT_EQ(panel.state().succeeded, false);
    EXPECT_TRUE(contains(panel.state().log, "it failed"));
}

TEST_F(PanelTest, ForgetsADiscardedProposal)
{
    xsuite::panel::Panel panel(this->_backend, x::design::Language::En);
    const std::uint64_t id = panel.propose(xsuite::panel::Request::Remove, "xnote").id;

    panel.discard();
    EXPECT_FALSE(panel.accept(id));
    EXPECT_TRUE(this->_backend.journal.empty());
}

TEST_F(PanelTest, ProposesNothingItCanNotDo)
{
    xsuite::panel::Panel panel(this->_backend, x::design::Language::En);

    EXPECT_EQ(panel.propose(xsuite::panel::Request::Install, "nobody").id, 0u);
    this->_backend.refuses = true;
    EXPECT_TRUE(contains(panel.propose(xsuite::panel::Request::Install, "xdesk").lines, "refused here"));
    this->_backend.refuses = false;
    this->_backend.rights.reset();
    EXPECT_EQ(panel.propose(xsuite::panel::Request::Install, "xdesk").id, 0u);
    EXPECT_NE(panel.propose(xsuite::panel::Request::Build, "xdesk").id, 0u);
}

TEST_F(PanelTest, OnlyRemovesFromAnExpiredCatalog)
{
    this->_backend.outOfDate = true;
    xsuite::panel::Panel panel(this->_backend, x::design::Language::En);

    EXPECT_EQ(panel.propose(xsuite::panel::Request::Install, "xdesk").id, 0u);
    EXPECT_NE(panel.propose(xsuite::panel::Request::Remove, "xnote").id, 0u);
}

TEST_F(PanelTest, UpdatesEverythingOrSaysThereIsNothing)
{
    xsuite::panel::Panel panel(this->_backend, x::design::Language::En);

    EXPECT_NE(panel.propose(xsuite::panel::Request::UpdateAll).id, 0u);
    this->_backend.installed.clear();
    EXPECT_EQ(panel.propose(xsuite::panel::Request::UpdateAll).id, 0u);
}

TEST_F(PanelTest, LaunchesAndFollowsOrTellsWhyNot)
{
    xsuite::panel::Panel panel(this->_backend, x::design::Language::En);

    EXPECT_EQ(panel.launch("xnote"), "");
    EXPECT_EQ(panel.follow("xnote", xsuite::catalog::Channel::Pre), "");
    EXPECT_EQ(this->_backend.journal, (std::vector<std::string>{"launch xnote", "follow xnote"}));
    this->_backend.refuses = true;
    EXPECT_EQ(panel.launch("xnote"), "refused here");
    EXPECT_EQ(panel.follow("xnote", xsuite::catalog::Channel::Pre), "refused here");
    EXPECT_EQ(panel.launch("nobody"), "nobody");
}

TEST_F(PanelTest, TellsAStaleCatalog)
{
    this->_backend.old = true;
    const xsuite::panel::Panel panel(this->_backend, x::design::Language::En);

    EXPECT_TRUE(panel.state().stale);
}

TEST_F(PanelTest, KeepsOnlyTheAcceptedPolicy)
{
    xsuite::panel::Panel panel(this->_backend, x::design::Language::En);
    const xsuite::panel::Proposal proposal = panel.proposePolicy("xnote", "notify");

    ASSERT_NE(proposal.id, 0u);
    EXPECT_TRUE(contains(proposal.lines, "xnote notify"));
    EXPECT_TRUE(this->_backend.journal.empty());
    ASSERT_TRUE(panel.accept(proposal.id));
    panel.wait();
    EXPECT_EQ(this->_backend.journal, std::vector<std::string>{"policy xnote notify"});
    EXPECT_EQ(panel.state().succeeded, true);
    EXPECT_EQ(panel.state().policies.at("xnote"), "manual");
}

TEST_F(PanelTest, TellsARefusedPolicy)
{
    xsuite::panel::Panel panel(this->_backend, x::design::Language::En);

    this->_backend.refuses = true;
    EXPECT_EQ(panel.proposePolicy("xnote", "often").id, 0u);
    this->_backend.refuses = false;
    this->_backend.works = false;
    ASSERT_TRUE(panel.accept(panel.proposePolicy("xnote", "notify").id));
    panel.wait();
    EXPECT_EQ(panel.state().succeeded, false);
    EXPECT_TRUE(this->_backend.journal.empty());
}

TEST_F(PanelTest, AsksTheToolsOnlyWhenWanted)
{
    xsuite::panel::Panel panel(this->_backend, x::design::Language::En);

    EXPECT_FALSE(panel.state().misc.has_value());
    ASSERT_TRUE(panel.loadMisc());
    panel.wait();
    ASSERT_TRUE(panel.state().misc.has_value());
    ASSERT_EQ(panel.state().misc->rows.size(), 1u);
    EXPECT_EQ(panel.state().misc->rows.front().name, "figma");
}

TEST_F(PanelTest, RunsOnlyTheAcceptedChangeOfATool)
{
    xsuite::panel::Panel panel(this->_backend, x::design::Language::En);
    const xsuite::panel::Proposal proposal
        = panel.proposeMisc({xsuite::misc::Tool::CodeMode, xsuite::misc::Operation::Hide, {"figma"}});

    ASSERT_NE(proposal.id, 0u);
    EXPECT_TRUE(contains(proposal.lines, "mock misc"));
    EXPECT_TRUE(this->_backend.journal.empty());
    ASSERT_TRUE(panel.accept(proposal.id));
    panel.wait();
    EXPECT_EQ(this->_backend.journal, std::vector<std::string>{"misc figma"});
    EXPECT_EQ(panel.state().succeeded, true);
    EXPECT_TRUE(contains(panel.state().log, "output of the change"));
    EXPECT_TRUE(panel.state().misc.has_value());
}

TEST_F(PanelTest, TellsARefusedChangeOfATool)
{
    xsuite::panel::Panel panel(this->_backend, x::design::Language::En);

    this->_backend.refuses = true;

    const xsuite::panel::Proposal proposal
        = panel.proposeMisc({xsuite::misc::Tool::CodeMode, xsuite::misc::Operation::Hide, {"figma"}});

    EXPECT_EQ(proposal.id, 0u);
    EXPECT_TRUE(contains(proposal.lines, "refused here"));
}
