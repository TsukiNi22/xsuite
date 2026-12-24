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
##  @file TtyApp.cpp

File Description:
##  Unit tests of the terminal interface, drawn in memory
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/core/status/installed.hpp"
#include "xsuite/ui/tty/TtyApp.hpp"
#include "tools/samples.hpp"
#include <gtest/gtest.h>
#include <optional>
#include <string>
#include <vector>

static x::term::Event key(const std::string& name)
{
    return x::term::parse_key(name).value();
}

static xsuite::status::AppView view_of(const std::string& name, const xsuite::catalog::Kind kind)
{
    xsuite::catalog::Entry entry = tests::tools::make_entry(name);

    entry.kind = kind;
    return xsuite::status::make_view(entry, std::nullopt, std::nullopt);
}

class TtyAppTest: public ::testing::Test {
    protected:
        xsuite::tty::TtyApp _app{x::design::Language::En, x::term::Capabilities{}, false};

        void SetUp(void) override
        {
            this->_app.update({view_of("xnote", xsuite::catalog::Kind::App), view_of("xdesk", xsuite::catalog::Kind::App),
                view_of("libx", xsuite::catalog::Kind::Library)}, {});
        }

        std::string screen(const int cols, const int rows)
        {
            x::term::Grid grid({cols, rows});

            (void)this->_app.draw(grid);
            return grid.plain();
        }
};

/* ------------------------------- TtyApp ------------------------------- */

TEST_F(TtyAppTest, ShowsTheApplicationsWideOrNarrow)
{
    EXPECT_NE(this->screen(120, 30).find("xnote"), std::string::npos);
    EXPECT_NE(this->screen(60, 20).find("xdesk"), std::string::npos);
    EXPECT_EQ(this->screen(120, 30).find("libx"), std::string::npos);
}

TEST_F(TtyAppTest, ChangesOfTabAndSelection)
{
    EXPECT_EQ(this->_app.handle(key("down")), xsuite::tty::Action::None);
    (void)this->screen(120, 30);
    ASSERT_NE(this->_app.selected(), nullptr);
    EXPECT_EQ(this->_app.selected()->entry.manifest.name, "xdesk");
    (void)this->_app.handle(key("tab"));
    EXPECT_EQ(this->_app.selected()->entry.manifest.name, "libx");
}

TEST_F(TtyAppTest, OpensAndClosesTheChangelog)
{
    (void)this->_app.handle(key("enter"));
    EXPECT_TRUE(this->_app.dialogOpen());
    EXPECT_NE(this->screen(120, 30).find("Changelog of xnote"), std::string::npos);
    EXPECT_EQ(this->_app.handle(key("escape")), xsuite::tty::Action::None);
    EXPECT_FALSE(this->_app.dialogOpen());
}

TEST_F(TtyAppTest, AsksToRefreshOrQuit)
{
    EXPECT_EQ(this->_app.handle(key("r")), xsuite::tty::Action::Refresh);
    EXPECT_EQ(this->_app.handle(key("q")), xsuite::tty::Action::Quit);
    EXPECT_EQ(this->_app.handle(key("ctrl+c")), xsuite::tty::Action::Quit);
}

TEST_F(TtyAppTest, RemembersAThemeChange)
{
    EXPECT_FALSE(this->_app.themeChanged());
    (void)this->_app.handle(key("t"));
    EXPECT_TRUE(this->_app.themeChanged());
    EXPECT_TRUE(this->_app.light());
}

TEST_F(TtyAppTest, SurvivesATinyOrEmptyScreen)
{
    (void)this->screen(1, 1);
    this->_app.update({}, {"no network"});
    EXPECT_EQ(this->_app.selected(), nullptr);
    EXPECT_NE(this->screen(80, 24).find("no network"), std::string::npos);
}

TEST_F(TtyAppTest, GivesTheChangeOfAKey)
{
    EXPECT_EQ(this->_app.handle(key("i")), xsuite::tty::Action::Install);
    EXPECT_EQ(this->_app.handle(key("I")), xsuite::tty::Action::Build);
    EXPECT_EQ(this->_app.handle(key("u")), xsuite::tty::Action::Update);
    EXPECT_EQ(this->_app.handle(key("U")), xsuite::tty::Action::UpdateAll);
    EXPECT_EQ(this->_app.handle(key("d")), xsuite::tty::Action::Remove);
    EXPECT_EQ(this->_app.handle(key("b")), xsuite::tty::Action::Rollback);
    EXPECT_EQ(this->_app.handle(key("p")), xsuite::tty::Action::Channel);
    EXPECT_EQ(this->_app.handle(key("l")), xsuite::tty::Action::Launch);
}

TEST_F(TtyAppTest, AppliesOnlyWhatIsAccepted)
{
    this->_app.ask("Apply?", {"mock install xnote"});
    EXPECT_NE(this->screen(120, 30).find("mock install xnote"), std::string::npos);
    EXPECT_EQ(this->_app.handle(key("n")), xsuite::tty::Action::None);
    EXPECT_FALSE(this->_app.dialogOpen());
    this->_app.ask("Apply?", {});
    EXPECT_EQ(this->_app.handle(key("y")), xsuite::tty::Action::Apply);
    this->_app.notice("Not possible", {"a reason"});
    EXPECT_EQ(this->_app.handle(key("enter")), xsuite::tty::Action::None);
    EXPECT_FALSE(this->_app.dialogOpen());
}

TEST_F(TtyAppTest, ShowsWhatRunsOfAnInstalledApplication)
{
    xsuite::status::AppView view = view_of("xnote", xsuite::catalog::Kind::App);
    view.installed = xsuite::status::Installed{"1.2.0", "xnote", xsuite::catalog::Channel::Stable, xsuite::status::Origin::Package};
    xsuite::status::Runtime runtime;
    runtime.running = true;
    runtime.size = 2048;

    this->_app.update({view}, {}, {{"xnote", runtime}});

    const std::string shown = this->screen(120, 40);
    EXPECT_NE(shown.find("Running: yes"), std::string::npos);
    EXPECT_NE(shown.find("Disk size: 2.0 KiB"), std::string::npos);
}

TEST_F(TtyAppTest, TakesTheTypedPolicyOfAnInstalledApplication)
{
    xsuite::status::AppView view = view_of("xnote", xsuite::catalog::Kind::App);

    // Not installed: no policy to choose
    (void)this->_app.handle(key("o"));
    EXPECT_FALSE(this->_app.dialogOpen());
    view.installed = xsuite::status::Installed{"1.2.0", "xnote", xsuite::catalog::Channel::Stable,
        xsuite::status::Origin::Package};
    this->_app.update({view}, {}, {}, {{"xnote", "notify"}});
    EXPECT_NE(this->screen(120, 30).find("notify"), std::string::npos);
    (void)this->_app.handle(key("o"));
    EXPECT_TRUE(this->_app.dialogOpen());
    EXPECT_EQ(this->_app.handle(key("enter")), xsuite::tty::Action::Policy);
    EXPECT_EQ(this->_app.typed(), "notify");
    (void)this->_app.handle(key("o"));
    EXPECT_EQ(this->_app.handle(key("escape")), xsuite::tty::Action::None);
    EXPECT_FALSE(this->_app.dialogOpen());
}

TEST_F(TtyAppTest, AsksTheToolsOnTheSecondTab)
{
    EXPECT_FALSE(this->_app.wantsMisc());
    (void)this->_app.handle(key("tab"));
    EXPECT_TRUE(this->_app.wantsMisc());
    this->_app.setMiscLoading();
    EXPECT_FALSE(this->_app.wantsMisc());
}

TEST_F(TtyAppTest, AsksOnlyWhatALineOfAToolAllows)
{
    (void)this->_app.handle(key("tab"));
    this->_app.updateMisc({{{xsuite::misc::Tool::CodeMode, "servers", "figma", xsuite::misc::State::Direct, "claude-code user",
        {xsuite::misc::Operation::Hide}}}, {}});

    // The library first: its keys are those of an application
    EXPECT_EQ(this->_app.selectedRow(), nullptr);
    (void)this->screen(120, 30);
    (void)this->_app.handle(key("down"));
    ASSERT_NE(this->_app.selectedRow(), nullptr);
    EXPECT_NE(this->screen(120, 30).find("figma"), std::string::npos);
    EXPECT_EQ(this->_app.handle(key("s")), xsuite::tty::Action::None);
    EXPECT_EQ(this->_app.handle(key("h")), xsuite::tty::Action::Misc);
    EXPECT_EQ(this->_app.request().operation, xsuite::misc::Operation::Hide);
    EXPECT_EQ(this->_app.request().names, std::vector<std::string>{"figma"});
}
