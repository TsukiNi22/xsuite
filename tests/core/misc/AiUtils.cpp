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
#define _Exception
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

// What the scripts of ai-utils write with "--json"
static constexpr const char* STATUS = R"({"version": 1, "target": "/x/.claude/skills", "context": null, "skills": [
    {"name": "cpp-style", "category": "cpp", "state": "installed", "mode": "symlink"},
    {"name": "html-doc", "category": "cpp", "state": "not_installed", "mode": null}]})";
static constexpr const char* LIST = R"({"version": 1, "categories": [{"name": "cpp", "skills": ["cpp-style", "html-doc"]}],
    "skills": [{"name": "cpp-style", "category": "cpp", "description": "C++ style"},
        {"name": "html-doc", "category": "cpp", "description": "HTML docs"}]})";
static constexpr const char* CONTEXT = R"({"version": 1, "files": [{"state": "installed"}, {"state": "other_file"}],
    "settings": {"hooks": {"state": "merged"}, "deny": {"state": "missing"}}, "rtk": {"installed": false}})";

class AiUtilsTest: public ::testing::Test {
    protected:
        x::testkit::Sandbox _sandbox;
        xsuite::misc::Places _places = xsuite::misc::read_places(tests::tools::environment(), _sandbox.path("home"), _sandbox.path("data"));
        std::vector<std::string> _missing; // programs this computer does not have
        std::vector<std::vector<std::string>> _ran; // what was asked to a program, its name first
        std::string _status = STATUS; // of setup.sh
        std::string _plan = R"({"version": 1, "actions": []})"; // of its dry runs
        int _code = 0; // and their exit

        void makeClone(const bool current = true)
        {
            tests::tools::put(this->_places.skills / "setup.sh", "#!/bin/bash\n");
            tests::tools::put(this->_places.skills / "context" / "setup.sh", "#!/bin/bash\n");
            if (current) tests::tools::put(this->_places.skills / "scripts" / "setup_json.py", "# fake\n");
            tests::tools::put(this->_places.skills / ".claude-plugin" / "marketplace.json",
                R"({"plugins": [{"name": "cpp-skills"}, {"name": "git-skills"}]})");
            (void)std::filesystem::create_directories(this->_places.skills / "skills");
        }

        xsuite::misc::AiUtils aiUtils(void)
        {
            const xsuite::source::Runner runner = [this](const std::string& program, const std::vector<std::string>& arguments) {
                std::vector<std::string> command = {program};

                command.insert(command.end(), arguments.begin(), arguments.end());
                this->_ran.push_back(command);
                if (program == "claude")
                    return x::app::CommandResult{0, arguments.at(1) == "list" ? R"([{"id": "cpp-skills@tsukini-skills"}])"
                        : R"([{"name": "tsukini-skills"}])"};
                if (std::find(arguments.begin(), arguments.end(), "--dry-run") != arguments.end())
                    return x::app::CommandResult{this->_code, this->_plan};
                if (std::filesystem::path(arguments.front()).generic_string().ends_with("context/setup.sh")) return x::app::CommandResult{0, CONTEXT};
                return x::app::CommandResult{0, arguments.at(1) == "status" ? this->_status : LIST};
            };
            const xsuite::misc::Finder has = [this](const std::string& program) {return std::find(this->_missing.begin(), this->_missing.end(), program) == this->_missing.end();};

            return {this->_places, runner, has};
        }

        // The plan of a dry run, its actions as {action, path, source, to}
        std::string plan(const std::vector<std::vector<std::string>>& actions, const bool context) const
        {
            x::app::Value list = x::app::Value::array();
            x::app::Value answer = {{"version", 1}, {"target", (this->_places.home / ".claude" / "skills").string()}};

            for (const std::vector<std::string>& action: actions) {
                x::app::Value item = {{"action", action.at(0)}, {"path", action.at(1)}};
                if (action.size() > 2) item["source"] = action.at(2);
                list.push_back(std::move(item));
            }
            if (!context) answer["actions"] = list;
            else {
                answer["actions"] = x::app::Value::array();
                answer["context"] = {{"version", 1}, {"actions", list}};
            }
            return answer.dump();
        }

        static bool noted(const xsuite::misc::Overview& overview, const std::string& key)
        {
            return std::any_of(overview.notes.begin(), overview.notes.end(),
                [&key](const xsuite::install::Note& note) {return note.key == key;});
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
    // Two files and two parts of the settings: rtk is not counted
    EXPECT_EQ(context->detail, "2/4");
    EXPECT_EQ(plugin->state, xsuite::misc::State::Missing);
}

TEST_F(AiUtilsTest, AnOlderCloneCanOnlyBeUpdated)
{
    this->makeClone(false);
    const xsuite::misc::Overview overview = this->aiUtils().overview();

    ASSERT_FALSE(overview.rows.empty());
    EXPECT_TRUE(noted(overview, "misc.note.outdated"));
    EXPECT_EQ(overview.rows.front().operations, (std::vector{xsuite::misc::Operation::Update}));
    EXPECT_FALSE(xsuite::misc::find_row(overview.rows, "cpp-style"));
    EXPECT_FALSE(xsuite::misc::find_row(overview.rows, "context"));
    for (const std::vector<std::string>& command: this->_ran)
        EXPECT_EQ(command.front(), "claude");
}

TEST_F(AiUtilsTest, AnUnknownVersionCanOnlyBeUpdated)
{
    this->makeClone();
    this->_status = R"({"version": 2, "skills": []})";
    const xsuite::misc::Overview overview = this->aiUtils().overview();

    ASSERT_FALSE(overview.rows.empty());
    EXPECT_TRUE(noted(overview, "misc.note.outdated"));
    EXPECT_EQ(overview.rows.front().operations, (std::vector{xsuite::misc::Operation::Update}));
    EXPECT_FALSE(xsuite::misc::find_row(overview.rows, "context"));
}

TEST_F(AiUtilsTest, InstallsTheContextWithoutRtk)
{
    const std::filesystem::path claude = this->_places.home / ".claude";

    this->makeClone();
    this->_plan = this->plan({{"mkdir", claude.string()}, {"symlink", (claude / "CLAUDE.md").string(), "/x/CLAUDE.md"},
        {"write", (claude / "backups" / "settings.json.<stamp>").string()}}, true);
    const xsuite::misc::Change change = this->aiUtils().change(
        {xsuite::misc::Tool::AiUtils, xsuite::misc::Operation::Install, {"context"}});

    ASSERT_EQ(change.plan.actions.size(), 1u);
    EXPECT_EQ(change.plan.actions.front().command,
        (std::vector<std::string>{"bash", this->script(), "install", "context", "--no-rtk"}));
    ASSERT_EQ(change.undo.size(), 1u);
    EXPECT_EQ(change.undo.front().command, (std::vector<std::string>{"bash", this->script(), "remove", "context"}));
    ASSERT_FALSE(this->_ran.empty());
    EXPECT_EQ(this->_ran.back(), (std::vector<std::string>{"bash", this->script(), "install", "context", "--no-rtk",
        "--dry-run", "--json"}));
    // What is created or changed is saved, not a folder nor a file named after the date of the run
    EXPECT_EQ(change.files, (std::vector<std::filesystem::path>{claude / "CLAUDE.md"}));
    ASSERT_EQ(change.lines.size(), 3u);
    EXPECT_EQ(change.lines.at(1), "symlink " + (claude / "CLAUDE.md").string() + " <- /x/CLAUDE.md");
}

TEST_F(AiUtilsTest, ASkillCopiedByHandIsSavedBeforeItsRemoval)
{
    const std::filesystem::path skill = this->_places.home / ".claude" / "skills" / "cpp-style";

    this->makeClone();
    tests::tools::put(skill / "SKILL.md", "edited\n");
    this->_plan = this->plan({{"remove", skill.string()}}, false);
    const xsuite::misc::Change change = this->aiUtils().change(
        {xsuite::misc::Tool::AiUtils, xsuite::misc::Operation::Remove, {"cpp-style"}});

    EXPECT_EQ(change.folders, (std::vector<std::filesystem::path>{skill}));
    EXPECT_TRUE(change.files.empty());
}

TEST_F(AiUtilsTest, AFailedDryRunStopsTheChange)
{
    const xsuite::misc::Request request = {xsuite::misc::Tool::AiUtils, xsuite::misc::Operation::Install, {"context"}};

    this->makeClone();
    this->_code = 1;
    EXPECT_THROW((void)this->aiUtils().change(request), utils::exception::ErrorException);
    // A plan of another version is not read
    this->_code = 0;
    this->_plan = R"({"version": 2, "actions": []})";
    EXPECT_THROW((void)this->aiUtils().change(request), utils::exception::ErrorException);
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

TEST_F(AiUtilsTest, WithoutPythonOnlyTheUpdateIsLeft)
{
    this->makeClone();
    this->_missing = {"python3"};
    const xsuite::misc::Overview overview = this->aiUtils().overview();

    ASSERT_FALSE(overview.rows.empty());
    EXPECT_TRUE(noted(overview, "misc.missing.program"));
    EXPECT_EQ(overview.rows.front().operations, (std::vector{xsuite::misc::Operation::Update}));
    EXPECT_FALSE(xsuite::misc::find_row(overview.rows, "context"));
}
