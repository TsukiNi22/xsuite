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
##  @file Window.cpp

File Description:
##  Unit tests of the Window, drawn off screen
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/ui/gui/Window.hpp"
#include "tools/MockBackend.hpp"
#include <QCoreApplication>
#include <QPlainTextEdit>
#include <gtest/gtest.h>
#include <QApplication>
#include <QPushButton>
#include <QLineEdit>
#include <memory>
#include <array>

/* ------------------------------- Window ------------------------------- */

// One application for every test, left to the end of the process
static void start_application(void)
{
    static int argc = 1;
    static std::array<char, 11> name = {'u', 'n', 'i', 't', '_', 't', 'e', 's', 't', 's', '\0'};
    static std::array<char*, 2> argv = {name.data(), nullptr};

    if (QCoreApplication::instance()) return;
    qputenv("QT_QPA_PLATFORM", "offscreen");
    (void)new QApplication(argc, argv.data());
}

class WindowTest: public ::testing::Test {
    protected:
        tests::tools::MockBackend _backend;
        std::unique_ptr<xsuite::panel::Panel> _panel;
        std::unique_ptr<xsuite::gui::Window> _window;
        std::vector<std::string> _asked; // titles of the proposals
        bool _answer = true;

        void SetUp(void) override
        {
            start_application();
            this->_backend.installed = {"xnote"};
            this->_panel = std::make_unique<xsuite::panel::Panel>(this->_backend, x::design::Language::En);
            this->_window = std::make_unique<xsuite::gui::Window>(*this->_panel,
                [this](const xsuite::panel::Proposal& proposal, const bool) {
                    this->_asked.push_back(proposal.title);
                    return this->_answer;
                },
                [](const x::design::Mode) {});
        }

        QPushButton* button(const char* name) {return this->_window->findChild<QPushButton*>(name);};
};

TEST_F(WindowTest, ShowsTheActionsOfEachApplication)
{
    EXPECT_NE(this->button("install:xdesk"), nullptr);
    EXPECT_NE(this->button("remove:xnote"), nullptr);
    EXPECT_NE(this->button("launch:xnote"), nullptr);
    EXPECT_EQ(this->button("install:xnote"), nullptr);
}

TEST_F(WindowTest, FiltersTheApplications)
{
    this->_window->findChild<QLineEdit*>()->setText("XNOTE");
    EXPECT_EQ(this->button("install:xdesk"), nullptr);
    EXPECT_NE(this->button("remove:xnote"), nullptr);
}

TEST_F(WindowTest, AppliesAnAcceptedProposal)
{
    this->button("install:xdesk")->click();
    QCoreApplication::processEvents();
    this->_panel->wait();
    this->_window->reload();
    ASSERT_EQ(this->_asked.size(), 1u);
    ASSERT_EQ(this->_backend.journal.size(), 1u);
    EXPECT_EQ(this->_backend.journal.front(), "apply xdesk");
    EXPECT_TRUE(this->_window->findChild<QPlainTextEdit*>("log")->toPlainText().contains("output of xdesk"));
}

TEST_F(WindowTest, RunsNothingRefused)
{
    this->_answer = false;
    this->_window->change(xsuite::panel::Request::Remove, "xnote");
    this->_panel->wait();
    EXPECT_EQ(this->_asked.size(), 1u);
    EXPECT_TRUE(this->_backend.journal.empty());
}

TEST_F(WindowTest, FollowsAChannelAndLaunches)
{
    this->_window->follow("xnote", xsuite::catalog::Channel::Pre);
    this->_window->launch("xnote");
    EXPECT_EQ(this->_backend.journal, (std::vector<std::string>{"follow xnote", "launch xnote"}));
}
