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
##  @file executor.cpp

File Description:
##  Unit tests of the lines shown and of an action without the rights
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/core/install/executor.hpp"
#include <gtest/gtest.h>
#include <optional>
#include <string>

/* ------------------------------- executor ------------------------------- */

TEST(Executor, ShowsTheElevationOfARootAction)
{
    const xsuite::source::Action user{{"git", "clone"}, false, false};
    const xsuite::source::Action root{{"xsuite-test-absent", "install"}, true, false};

    EXPECT_EQ(xsuite::install::shown_action(user, x::app::Elevation::Sudo), "git clone");
    EXPECT_EQ(xsuite::install::shown_action(root, std::nullopt), "sudo xsuite-test-absent install");
    // The program isn't there: still shown
    EXPECT_EQ(xsuite::install::shown_action(root, x::app::Elevation::Sudo), "sudo xsuite-test-absent install");
}

TEST(Executor, RefusesARootActionWithoutAWayToAsk)
{
    const xsuite::install::Executor executor = xsuite::install::system_executor(std::nullopt);
    const x::app::PrivilegedResult result = executor({{"xsuite-test-absent"}, true, false}, {});

    EXPECT_TRUE(result.refused);
    EXPECT_NE(result.code, 0);
}

TEST(Executor, FailsOnAProgramWhichIsntThere)
{
    const xsuite::install::Executor executor = xsuite::install::system_executor(std::nullopt);

    EXPECT_NE(executor({{"xsuite-test-absent"}, false, false}, {}).code, 0);
}
