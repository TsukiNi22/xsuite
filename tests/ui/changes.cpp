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
##  @file changes.cpp

File Description:
##  Unit tests of what needs the rights
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/ui/changes.hpp"
#include <gtest/gtest.h>

/* ------------------------------- needs_root ------------------------------- */

TEST(Changes, NeedRootWithOneRootAction)
{
    xsuite::install::Plan user;
    xsuite::install::Plan root;

    user.actions = {{{"git"}, false, false}};
    root.actions = {{{"git"}, false, false}, {{"dnf"}, true, false}};
    EXPECT_FALSE(xsuite::ui::needs_root({}));
    EXPECT_FALSE(xsuite::ui::needs_root({user}));
    EXPECT_TRUE(xsuite::ui::needs_root({user, root}));
}
