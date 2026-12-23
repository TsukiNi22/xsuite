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
##  @file PackageManager.cpp

File Description:
##  Unit tests of the questions asked to the package manager
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/platform/linux/PackageManager.hpp"
#include <gtest/gtest.h>
#include <optional>
#include <string>
#include <vector>

// Answers the same to every command, keeps the programs asked
static xsuite::platform::PackageManager fake(const xsuite::platform::PackageTool tool, const int code,
    const std::string& output, std::vector<std::string>& programs)
{
    return xsuite::platform::PackageManager(tool,
        [code, output, &programs](const std::string& program, const std::vector<std::string>&) {
            x::app::CommandResult result;
            programs.push_back(program);
            result.code = code;
            result.output = output;
            return result;
        });
}

/* ------------------------------- PackageManager ------------------------------- */

TEST(PackageManager, ReadsTheVersionOfEachTool)
{
    std::vector<std::string> programs;

    EXPECT_EQ(fake(xsuite::platform::PackageTool::Dnf, 0, "1.2.0-1\n", programs).installed("xnote"), "1.2.0-1");
    EXPECT_EQ(fake(xsuite::platform::PackageTool::Apt, 0, "installed 1.2.0-1\n", programs).installed("xnote"), "1.2.0-1");
    EXPECT_EQ(fake(xsuite::platform::PackageTool::Pacman, 0, "xnote 1.2.0-1\n", programs).installed("xnote"), "1.2.0-1");
    EXPECT_EQ(programs, (std::vector<std::string>{"rpm", "dpkg-query", "pacman"}));
}

TEST(PackageManager, KnowsWhatIsNotInstalled)
{
    std::vector<std::string> programs;

    EXPECT_EQ(fake(xsuite::platform::PackageTool::Dnf, 1, "not installed", programs).installed("xnote"), std::nullopt);
    EXPECT_EQ(fake(xsuite::platform::PackageTool::Apt, 0, "config-files 1.2.0\n", programs).installed("xnote"), std::nullopt);
}

TEST(PackageManager, AsksNothingForAnUnsafeNameOrWithoutATool)
{
    std::vector<std::string> programs;

    EXPECT_EQ(fake(xsuite::platform::PackageTool::Dnf, 0, "1.0", programs).installed("--all"), std::nullopt);
    EXPECT_EQ(fake(xsuite::platform::PackageTool::Dnf, 0, "1.0", programs).installed(""), std::nullopt);
    EXPECT_EQ(fake(xsuite::platform::PackageTool::None, 0, "1.0", programs).installed("xnote"), std::nullopt);
    EXPECT_TRUE(programs.empty());
}
