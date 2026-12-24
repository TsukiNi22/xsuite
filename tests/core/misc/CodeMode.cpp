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
##  @file CodeMode.cpp

File Description:
##  Unit tests of the code mode part of Miscellaneous
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xsuite/core/misc/CodeMode.hpp"
#include "xsuite/core/misc/read.hpp"
#include "tools/MockPrograms.hpp"
#include <x/testkit/Sandbox.hpp>
#include <gtest/gtest.h>
#include <filesystem>
#include <algorithm>
#include <string>
#include <vector>

static constexpr const char* SECRET = "sk-secret-123456";
// What "codemode.py status --format json" writes
static constexpr const char* STATUS = R"({"version": 1, "gain": {"saved_tokens": 1200, "share": 45.0, "calls": 12},
    "servers": [
    {"name": "files", "state": "direct", "source": "claude-code user", "origin": "claude-code user",
        "gain": {"saved_tokens": 1000, "share": 50.0, "calls": 10}},
    {"name": "notes", "state": "direct", "source": "claude-desktop", "origin": "claude-desktop", "gain": null},
    {"name": "old", "state": "hidden", "source": "codemode", "origin": "claude-code user", "gain": null},
    {"name": "own", "state": "disabled", "source": "codemode", "origin": "codemode", "gain": null},
    {"name": "repo", "state": "direct", "source": "project .mcp.json", "origin": "project .mcp.json", "gain": null}]})";

class CodeModeTest: public ::testing::Test {
    protected:
        x::testkit::Sandbox _sandbox;
        xsuite::misc::Places _places = xsuite::misc::read_places(tests::tools::environment(), _sandbox.path("home"), _sandbox.path("data"));
        std::filesystem::path _script = _sandbox.path("home") / ".claude" / "skills" / "code-mode" / "scripts" / "codemode.py";
        std::vector<std::vector<std::string>> _ran; // what was asked to a program, its name first
        std::string _status = STATUS;
        int _code = 0; // of the dry runs
        bool _python = true;

        void SetUp(void) override
        {
            tests::tools::put(this->_script, "# fake\n");
            tests::tools::put(this->_script.parent_path() / "cm" / "setup.py", "STATUS_VERSION = 1\n");
            tests::tools::put(this->_places.claudeJson, std::string(R"({"mcpServers": {"codemode": {"command": "python3"},)")
                + R"( "files": {"command": "npx", "env": {"TOKEN": ")" + SECRET + R"("}}}})");
        }

        xsuite::misc::CodeMode codeMode(void)
        {
            const xsuite::source::Runner runner = [this](const std::string& program, const std::vector<std::string>& arguments) {
                std::vector<std::string> command = {program};

                command.insert(command.end(), arguments.begin(), arguments.end());
                this->_ran.push_back(command);
                if (std::find(arguments.begin(), arguments.end(), "status") != arguments.end())
                    return x::app::CommandResult{0, this->_status};
                return x::app::CommandResult{this->_code, std::string("would move files (token ") + SECRET + ")\n"};
            };
            const xsuite::misc::Finder has = [this](const std::string&) {return this->_python;};

            return {this->_places, runner, has};
        }
};

/* ------------------------------- CodeMode ------------------------------- */

TEST_F(CodeModeTest, SaysWhereEachServerIs)
{
    const xsuite::misc::Overview overview = this->codeMode().overview();
    const xsuite::misc::Row* files = xsuite::misc::find_row(overview.rows, "files");
    const xsuite::misc::Row* notes = xsuite::misc::find_row(overview.rows, "notes");
    const xsuite::misc::Row* old = xsuite::misc::find_row(overview.rows, "old");
    const xsuite::misc::Row* own = xsuite::misc::find_row(overview.rows, "own");
    const xsuite::misc::Row* total = xsuite::misc::find_row(overview.rows, "total");

    ASSERT_FALSE(overview.rows.empty());
    EXPECT_EQ(overview.rows.front().state, xsuite::misc::State::Installed);
    ASSERT_TRUE(files && notes && old && own && total);
    EXPECT_EQ(files->state, xsuite::misc::State::Direct);
    EXPECT_EQ(files->operations, (std::vector{xsuite::misc::Operation::Hide}));
    EXPECT_EQ(notes->detail, "claude-desktop");
    EXPECT_EQ(old->state, xsuite::misc::State::Hidden);
    EXPECT_EQ(old->operations, (std::vector{xsuite::misc::Operation::Show}));
    // Declared for code mode alone: nowhere to go back to
    EXPECT_TRUE(own->operations.empty());
    EXPECT_EQ(own->detail, "codemode, disabled");
    EXPECT_EQ(total->detail, "1200 tok, 45.0 %, 12 calls");
    const xsuite::misc::Row* repo = xsuite::misc::find_row(overview.rows, "repo");
    ASSERT_TRUE(repo);
    // Declared by a project: not moved from here
    EXPECT_TRUE(repo->operations.empty());
    for (const xsuite::misc::Row& row: overview.rows)
        EXPECT_EQ(row.detail.find(SECRET), std::string::npos) << row.name;
}

TEST_F(CodeModeTest, HidingIsReadFromADryRunAndCanBeTakenBack)
{
    const xsuite::misc::Change change = this->codeMode().change(
        {xsuite::misc::Tool::CodeMode, xsuite::misc::Operation::Hide, {"files", "notes"}});

    ASSERT_EQ(change.plan.actions.size(), 1u);
    EXPECT_EQ(change.plan.actions.front().command, (std::vector<std::string>{"python3", this->_script.string(), "setup",
        "--scope", "user", "--move", "files", "--desktop", "--desktop-move", "notes"}));
    EXPECT_EQ(change.lines, (std::vector<std::string>{"would move files (token ***)"}));
    EXPECT_NE(std::find(change.files.begin(), change.files.end(), this->_places.claudeJson), change.files.end());
    ASSERT_EQ(change.undo.size(), 1u);
    EXPECT_EQ(change.undo.front().command,
        (std::vector<std::string>{"python3", this->_script.string(), "restore", "files", "notes"}));
    ASSERT_FALSE(this->_ran.empty());
    EXPECT_EQ(this->_ran.back().back(), "--dry-run");
}

TEST_F(CodeModeTest, AFailedDryRunStopsTheChange)
{
    this->_code = 1;
    EXPECT_THROW((void)this->codeMode().change({xsuite::misc::Tool::CodeMode, xsuite::misc::Operation::Hide, {"files"}}),
        utils::exception::ErrorException);
}

TEST_F(CodeModeTest, NamesTheServersWhichDidNotMove)
{
    const xsuite::misc::CodeMode codeMode = this->codeMode();

    EXPECT_EQ(codeMode.left({xsuite::misc::Tool::CodeMode, xsuite::misc::Operation::Hide, {"old", "files"}}), "files");
    EXPECT_EQ(codeMode.left({xsuite::misc::Tool::CodeMode, xsuite::misc::Operation::Show, {"old", "files"}}), "old");
    EXPECT_EQ(codeMode.left({xsuite::misc::Tool::CodeMode, xsuite::misc::Operation::Install, {}}), "");
}

TEST_F(CodeModeTest, ShowingUsesRestore)
{
    const xsuite::misc::Change change = this->codeMode().change(
        {xsuite::misc::Tool::CodeMode, xsuite::misc::Operation::Show, {"old"}});

    ASSERT_EQ(change.plan.actions.size(), 1u);
    EXPECT_EQ(change.plan.actions.front().command,
        (std::vector<std::string>{"python3", this->_script.string(), "restore", "old"}));
}

TEST_F(CodeModeTest, AnOlderCodeModeIsNotAsked)
{
    tests::tools::put(this->_script.parent_path() / "cm" / "setup.py", "# no version\n");
    const xsuite::misc::Overview overview = this->codeMode().overview();

    ASSERT_FALSE(overview.notes.empty());
    EXPECT_EQ(overview.notes.front().key, "misc.note.outdated");
    ASSERT_EQ(overview.rows.size(), 1u);
    EXPECT_TRUE(overview.rows.front().operations.empty());
    EXPECT_TRUE(this->_ran.empty());
}

TEST_F(CodeModeTest, AnUnknownVersionIsNotRead)
{
    this->_status = R"({"version": 2, "servers": []})";
    const xsuite::misc::Overview overview = this->codeMode().overview();

    ASSERT_FALSE(overview.notes.empty());
    EXPECT_EQ(overview.notes.front().key, "misc.note.outdated");
    ASSERT_EQ(overview.rows.size(), 1u);
    EXPECT_TRUE(overview.rows.front().operations.empty());
}

TEST_F(CodeModeTest, OffersNothingWithoutPython)
{
    this->_python = false;
    const xsuite::misc::Overview overview = this->codeMode().overview();

    ASSERT_FALSE(overview.notes.empty());
    EXPECT_EQ(overview.notes.front().key, "misc.missing.program");
    ASSERT_FALSE(overview.rows.empty());
    EXPECT_EQ(overview.rows.front().state, xsuite::misc::State::Unavailable);
    for (const xsuite::misc::Row& row: overview.rows)
        EXPECT_TRUE(row.operations.empty()) << row.name;
}
