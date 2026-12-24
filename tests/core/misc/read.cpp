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
##  @file read.cpp

File Description:
##  Unit tests of the reading of the answers of the tools
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xsuite/core/misc/read.hpp"
#include "tools/MockPrograms.hpp"
#include <x/testkit/Sandbox.hpp>
#include <gtest/gtest.h>
#include <string>
#include <vector>

/* ------------------------------- read ------------------------------- */

TEST(MiscRead, ABrokenConfigIsNothing)
{
    x::testkit::Sandbox sandbox;

    tests::tools::put(sandbox.path("broken.json"), "{\"mcpServers\": ");
    EXPECT_TRUE(xsuite::misc::read_json(sandbox.path("broken.json")).is_null());
    EXPECT_TRUE(xsuite::misc::read_json(sandbox.path("missing.json")).is_null());
}

TEST(MiscRead, CutsLines)
{
    EXPECT_EQ(xsuite::misc::text_lines("a\r\nb\n"), (std::vector<std::string>{"a", "b"}));
}

TEST(MiscRead, ReadsTheAnswersOfAScript)
{
    const x::app::Value answer = xsuite::misc::read_answer(R"({"version": 1, "name": "files", "size": 2.5, "items": [1]})");

    EXPECT_TRUE(xsuite::misc::known_answer(answer));
    EXPECT_EQ(xsuite::misc::read_text(answer, "name"), "files");
    EXPECT_EQ(xsuite::misc::read_text(answer, "size"), "");
    EXPECT_EQ(xsuite::misc::read_number(answer, "size"), 2.5);
    EXPECT_EQ(xsuite::misc::read_number(answer, "name"), 0);
    EXPECT_EQ(xsuite::misc::read_list(answer, "items").size(), 1u);
    EXPECT_TRUE(xsuite::misc::read_list(answer, "none").empty());
    // Text, a list or another version: not read
    EXPECT_TRUE(xsuite::misc::read_answer("installed cpp-style").is_null());
    EXPECT_TRUE(xsuite::misc::read_answer("[1]").is_null());
    EXPECT_FALSE(xsuite::misc::known_answer(xsuite::misc::read_answer(R"({"version": 2})")));
    EXPECT_FALSE(xsuite::misc::known_answer(x::app::Value()));
}

TEST(MiscRead, OnlyWhatARowAllowsCanBeAsked)
{
    const std::vector<xsuite::misc::Row> rows = {
        {xsuite::misc::Tool::Libx, "tool", "", xsuite::misc::State::Installed, "", {}},
        {xsuite::misc::Tool::Libx, "packages", "libx-dev", xsuite::misc::State::Missing, "", {xsuite::misc::Operation::Install}},
    };

    EXPECT_NO_THROW(xsuite::misc::require_allowed({xsuite::misc::Tool::Libx, xsuite::misc::Operation::Install, {"libx-dev"}}, rows));
    EXPECT_THROW(xsuite::misc::require_allowed({xsuite::misc::Tool::Libx, xsuite::misc::Operation::Remove, {"libx-dev"}}, rows),
        utils::exception::ErrorException);
    // What is typed never becomes an option of a program
    EXPECT_THROW(xsuite::misc::require_allowed({xsuite::misc::Tool::Libx, xsuite::misc::Operation::Install, {"--force"}}, rows),
        utils::exception::ErrorException);
    EXPECT_THROW(xsuite::misc::require_allowed({xsuite::misc::Tool::Libx, xsuite::misc::Operation::Install, {}}, rows),
        utils::exception::ErrorException);
}
