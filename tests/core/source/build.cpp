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
##  @file build.cpp

File Description:
##  Unit tests of the build from the sources
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xsuite/core/source/build.hpp"
#include <gtest/gtest.h>
#include <string>
#include <vector>

static constexpr const char* REPO = "https://github.com/TsukiNi22/xnote";

static xsuite::source::BuildFolders folders(void)
{
    return {"work/source", "work/build", "apps/xnote/1.2.0"};
}

/* ------------------------------- build_actions ------------------------------- */

TEST(Build, ClonesTheTagThenBuildsWithoutRoot)
{
    const xsuite::source::Actions actions = xsuite::source::build_actions(REPO, "v1.2.0", folders(), 4);

    ASSERT_EQ(actions.size(), 4u);
    EXPECT_EQ(actions[0].command,
        (std::vector<std::string>{"git", "clone", "--depth", "1", "--branch", "v1.2.0", "--", REPO, "work/source"}));
    EXPECT_EQ(actions[2].command, (std::vector<std::string>{"cmake", "--build", "work/build", "--parallel", "4"}));
    EXPECT_EQ(actions[3].command.back(), "apps/xnote/1.2.0");
    for (const xsuite::source::Action& action: actions)
        EXPECT_FALSE(action.root);
}

TEST(Build, AsksForOneJobAtLeast)
{
    EXPECT_EQ(xsuite::source::build_actions(REPO, "v1.2.0", folders(), 0)[2].command.back(), "1");
}

TEST(Build, RefusesAnotherProtocolAndAnOptionAsATag)
{
    EXPECT_THROW((void)xsuite::source::build_actions("http://releases.test/x", "v1", folders(), 1), utils::exception::ErrorException);
    EXPECT_THROW((void)xsuite::source::build_actions("git@releases.test:x", "v1", folders(), 1), utils::exception::ErrorException);
    EXPECT_THROW((void)xsuite::source::build_actions(REPO, "--upload-pack=x", folders(), 1), utils::exception::ErrorException);
}
