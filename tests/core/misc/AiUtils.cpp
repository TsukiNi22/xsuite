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
##  @file AiUtils.cpp

File Description:
##  Unit tests of the AiUtils part of Miscellaneous
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/core/misc/AiUtils.hpp"
#include "xsuite/core/misc/read.hpp"
#include "tools/MockPrograms.hpp"
#include <x/testkit/Sandbox.hpp>
#include <gtest/gtest.h>
#include <filesystem>
#include <algorithm>
#include <string>
#include <vector>

// What the scripts of ai-utils and Claude Code write
static constexpr const char* SKILLS = "Target: /x/.claude/skills\n"
    "  cpp-style            installed (symlink)\n"
    "  html-doc             not installed\n";
static constexpr const char* LIST = "Categories (install / remove <category>/ for all of it):\n"
    "  cpp/                 cpp-style html-doc\n"
    "Skills:\n"
    "  cpp-style            C++ style\n"
    "  html-doc             HTML docs\n";
static constexpr const char* CONTEXT = "Repository: /x (abc)\n"
    "  ~/.claude/CLAUDE.md                installed (symlink)\n"
    "  ~/.claude/RTK.md                   not installed\n"
    "  ~/.claude/settings.json (hooks)    merged\n"
    "  ~/.claude/settings.json (deny)     2 missing\n"
    "  code-mode hooks                    merged\n"
    "  rtk                                not installed\n";

class AiUtilsTest: public ::testing::Test {
    protected:
        x::testkit::Sandbox _sandbox;
        xsuite::misc::Places _places = xsuite::misc::read_places(tests::tools::environment(), _sandbox.path("home"), _sandbox.path("data"));
        std::vector<std::string> _missing; // programs this computer does not have

        void makeClone(void)
        {
            tests::tools::put(this->_places.skills / "setup.sh", "#!/bin/bash\n");
            tests::tools::put(this->_places.skills / "context" / "setup.sh", "#!/bin/bash\n");
            tests::tools::put(this->_places.skills / ".claude-plugin" / "marketplace.json",
                R"({"plugins": [{"name": "cpp-skills"}, {"name": "git-skills"}]})");
            (void)std::filesystem::create_directories(this->_places.skills / "skills");
        }

        xsuite::misc::AiUtils aiUtils(void)
        {
            const xsuite::source::Runner runner = [](const std::string& program, const std::vector<std::string>& arguments) {
                if (program == "claude")
                    return x::app::CommandResult{0, arguments.at(1) == "list" ? R"([{"id": "cpp-skills@tsukini-skills"}])"
                        : R"([{"name": "tsukini-skills"}])"};
                if (arguments.front().ends_with("context/setup.sh")) return x::app::CommandResult{0, CONTEXT};
                return x::app::CommandResult{0, arguments.at(1) == "status" ? SKILLS : LIST};
            };
            const xsuite::misc::Finder has = [this](const std::string& program) {return std::find(this->_missing.begin(), this->_missing.end(), program) == this->_missing.end();};

            return {this->_places, runner, has};
        }

        std::string script(void) const {return (this->_places.skills / "setup.sh").string();};
};

/* ------------------------------- AiUtils ------------------------------- */

TEST_F(AiUtilsTest, ReadsWhatIsInstalled)
{
    this->makeClone();
    const xsuite::misc::Overview overview = this->aiUtils().overview();
    const xsuite::misc::Row* category = xsuite::misc::find_row(overview.rows, "cpp/");
    const xsuite::misc::Row* skill = xsuite::misc::find_row(overview.rows, "cpp-style");
    const xsuite::misc::Row* context = xsuite::misc::find_row(overview.rows, "context");
    const xsuite::misc::Row* plugin = xsuite::misc::find_row(overview.rows, "plugin:git-skills");

    ASSERT_TRUE(category && skill && context && plugin);
    EXPECT_EQ(category->state, xsuite::misc::State::Partial);
    EXPECT_EQ(category->detail, "1/2");
    EXPECT_EQ(skill->state, xsuite::misc::State::Installed);
    EXPECT_EQ(skill->detail, "C++ style");
    // rtk and the hooks of code mode are not counted
    EXPECT_EQ(context->detail, "2/4");
    EXPECT_EQ(plugin->state, xsuite::misc::State::Missing);
}

TEST_F(AiUtilsTest, InstallsTheContextWithoutRtk)
{
    this->makeClone();
    const xsuite::misc::Change change = this->aiUtils().change(
        {xsuite::misc::Tool::AiUtils, xsuite::misc::Operation::Install, {"context"}});

    ASSERT_EQ(change.plan.actions.size(), 1u);
    EXPECT_EQ(change.plan.actions.front().command,
        (std::vector<std::string>{"bash", this->script(), "install", "context", "--no-rtk"}));
    ASSERT_EQ(change.undo.size(), 1u);
    EXPECT_EQ(change.undo.front().command, (std::vector<std::string>{"bash", this->script(), "remove", "context"}));
    EXPECT_NE(std::find(change.files.begin(), change.files.end(), this->_places.home / ".claude" / "CLAUDE.md"),
        change.files.end());
}

TEST_F(AiUtilsTest, APluginGoesThroughClaude)
{
    this->makeClone();
    const xsuite::misc::Change change = this->aiUtils().change(
        {xsuite::misc::Tool::AiUtils, xsuite::misc::Operation::Install, {"plugin:git-skills"}});

    ASSERT_EQ(change.plan.actions.size(), 1u);
    EXPECT_EQ(change.plan.actions.front().command,
        (std::vector<std::string>{"claude", "plugin", "install", "git-skills@tsukini-skills"}));
    ASSERT_EQ(change.undo.size(), 1u);
    EXPECT_EQ(change.undo.front().command.at(2), "uninstall");
    // Its skills are already there through setup.sh
    EXPECT_TRUE(std::any_of(change.plan.notes.begin(), change.plan.notes.end(),
        [](const xsuite::install::Note& note) {return note.key == "misc.note.twice";}));
}

TEST_F(AiUtilsTest, WithoutACloneOnlyFetchingItIsOffered)
{
    const xsuite::misc::Change change = this->aiUtils().change({xsuite::misc::Tool::AiUtils, xsuite::misc::Operation::Install, {}});

    ASSERT_EQ(change.plan.actions.size(), 1u);
    ASSERT_GE(change.plan.actions.front().command.size(), 3u);
    EXPECT_EQ(change.plan.actions.front().command.at(0), "git");
    EXPECT_EQ(change.plan.actions.front().command.at(1), "clone");
    EXPECT_EQ(change.plan.actions.front().command.back(), this->_places.skills.string());
}

TEST_F(AiUtilsTest, SaysWhatIsMissing)
{
    this->_missing = {"bash", "claude"};
    const xsuite::misc::Overview overview = this->aiUtils().overview();

    ASSERT_EQ(overview.rows.size(), 1u);
    EXPECT_EQ(overview.rows.front().state, xsuite::misc::State::Unavailable);
    EXPECT_TRUE(overview.rows.front().operations.empty());
    EXPECT_TRUE(std::any_of(overview.notes.begin(), overview.notes.end(),
        [](const xsuite::install::Note& note) {return note.key == "misc.missing.claude";}));
}
