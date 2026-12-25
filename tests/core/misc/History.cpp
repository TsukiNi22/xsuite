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
##  @file History.cpp

File Description:
##  Unit tests of the history of the changes
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xsuite/core/misc/History.hpp"
#include "tools/MockPrograms.hpp"
#include <x/testkit/Sandbox.hpp>
#include <gtest/gtest.h>
#include <filesystem>
#include <string>
#include <vector>

class HistoryTest: public ::testing::Test {
    protected:
        x::testkit::Sandbox _sandbox;
        xsuite::misc::History _history{_sandbox.path("data/misc/backups")};
        std::filesystem::path _file = _sandbox.path("home/.claude.json");

        // A change of the file, saved before and finished after
        std::string run(const std::string& after)
        {
            xsuite::misc::Change change;

            change.request = {xsuite::misc::Tool::CodeMode, xsuite::misc::Operation::Hide, {"files"}};
            change.files = {this->_file};
            change.plan.actions = {{{"mock", "do"}}};
            change.undo = {{{"mock", "undo"}}};
            const std::string id = this->_history.save(change);

            tests::tools::put(this->_file, after);
            this->_history.finish(id);
            return id;
        }
};

/* ------------------------------- History ------------------------------- */

TEST_F(HistoryTest, PutsBackWhatTheChangeFound)
{
    tests::tools::put(this->_file, "before");
    const std::string id = this->run("after");
    const xsuite::misc::Change undo = this->_history.undo(id);

    ASSERT_EQ(undo.plan.actions.size(), 1u);
    EXPECT_EQ(undo.plan.actions.front().command, (std::vector<std::string>{"mock", "undo"}));
    EXPECT_EQ(undo.request.operation, xsuite::misc::Operation::Undo);
    EXPECT_TRUE(this->_history.restore(id, this->_history.untouched(id)).empty());
    EXPECT_EQ(tests::tools::content(this->_file), "before");
}

TEST_F(HistoryTest, KeepsWhatWasChangedSince)
{
    tests::tools::put(this->_file, "before");
    const std::string id = this->run("after");

    tests::tools::put(this->_file, "mine");
    EXPECT_TRUE(this->_history.untouched(id).empty());
    EXPECT_EQ(this->_history.restore(id, {}), (std::vector<std::filesystem::path>{this->_file}));
    EXPECT_EQ(tests::tools::content(this->_file), "mine");
}

TEST_F(HistoryTest, RemovesAFileWhichWasNotThere)
{
    const std::string id = this->run("after");

    EXPECT_TRUE(this->_history.restore(id, this->_history.untouched(id)).empty());
    EXPECT_FALSE(std::filesystem::exists(this->_file));
}

TEST_F(HistoryTest, AnEntryIsUndoneOnce)
{
    const std::string id = this->run("after");

    ASSERT_EQ(this->_history.rows().size(), 1u);
    EXPECT_EQ(this->_history.rows().front().detail, "hide files");
    EXPECT_EQ(this->_history.rows().front().operations, (std::vector{xsuite::misc::Operation::Undo}));
    this->_history.markUndone(id);
    EXPECT_TRUE(this->_history.rows().front().operations.empty());
    EXPECT_THROW((void)this->_history.undo(id), utils::exception::ErrorException);
}

TEST_F(HistoryTest, OnlyKnowsItsOwnEntries)
{
    EXPECT_THROW((void)this->_history.undo("../.."), utils::exception::ErrorException);
    EXPECT_THROW(this->_history.drop("../.."), utils::exception::ErrorException);
}

TEST_F(HistoryTest, ItsFoldersArePrivate)
{
    #ifdef _WIN32
        GTEST_SKIP() << "no POSIX permissions on Windows: the folders inherit those of the user's data";
    #endif
    const std::string id = this->run("after");
    const std::filesystem::perms others = std::filesystem::perms::group_all | std::filesystem::perms::others_all;

    EXPECT_EQ(std::filesystem::status(this->_history.folder(id)).permissions() & others, std::filesystem::perms::none);
}
