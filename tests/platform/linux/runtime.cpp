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
##  @file runtime.cpp

File Description:
##  Unit tests of the questions asked to a Linux computer
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/platform/linux/runtime.hpp"
#include "tools/MockPackageManager.hpp"
#include <gtest/gtest.h>
#include <string>
#include <vector>

// Answers the same to every command, keeps the lines asked
static xsuite::source::Runner fake(const int code, const std::string& output, std::vector<std::string>& lines)
{
    return [code, output, &lines](const std::string& program, const std::vector<std::string>& arguments) {
        std::string line = program;
        x::app::CommandResult result;

        for (const std::string& argument: arguments)
            line += " " + argument;
        lines.push_back(line);
        result.code = code;
        result.output = output;
        return result;
    };
}

/* ------------------------------- system_probes ------------------------------- */

TEST(SystemProbes, KnowsAFailedUnit)
{
    const tests::tools::MockPackageManager packages;
    std::vector<std::string> lines;

    EXPECT_TRUE(xsuite::platform::system_probes(packages, "", fake(0, "failed\n", lines)).failed("xnote"));
    EXPECT_FALSE(xsuite::platform::system_probes(packages, "", fake(1, "active\n", lines)).failed("xnote"));
    EXPECT_EQ(lines.front(), "systemctl --user is-failed xnote.service");
}

TEST(SystemProbes, ReadsTheErrorLinesOfTheJournal)
{
    const tests::tools::MockPackageManager packages;
    std::vector<std::string> lines;

    EXPECT_EQ(xsuite::platform::system_probes(packages, "", fake(0, "first\n\nsecond", lines)).errors("xnote"),
        (std::vector<std::string>{"first", "second"}));
    EXPECT_TRUE(xsuite::platform::system_probes(packages, "", fake(1, "no journal", lines)).errors("xnote").empty());
    EXPECT_NE(lines.front().find("--unit=xnote.service"), std::string::npos);
}
