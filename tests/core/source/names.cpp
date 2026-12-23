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
##  @file names.cpp

File Description:
##  Unit tests of the words allowed in a command
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/core/source/names.hpp"
#include <gtest/gtest.h>
#include <string>

/* ------------------------------- names ------------------------------- */

TEST(Names, AcceptsPackagesVersionsAndTags)
{
    EXPECT_TRUE(xsuite::source::is_package_name("xnote-pre"));
    EXPECT_TRUE(xsuite::source::is_package_name("lib2.0++"));
    EXPECT_TRUE(xsuite::source::is_version_text("2:1.0~rc1^git-3.fc44"));
    EXPECT_TRUE(xsuite::source::is_tag("v1.2.0-pre"));
}

TEST(Names, RefusesWhatWouldBeReadAsSomethingElse)
{
    EXPECT_FALSE(xsuite::source::is_package_name(""));
    EXPECT_FALSE(xsuite::source::is_package_name("-y"));
    EXPECT_FALSE(xsuite::source::is_package_name("a b"));
    EXPECT_FALSE(xsuite::source::is_package_name("a;b"));
    EXPECT_FALSE(xsuite::source::is_package_name("../a"));
    EXPECT_FALSE(xsuite::source::is_package_name(std::string(129, 'a')));
    EXPECT_FALSE(xsuite::source::is_version_text("1.0 --x"));
    EXPECT_FALSE(xsuite::source::is_tag("v1..2"));
    EXPECT_FALSE(xsuite::source::is_tag("v1/x"));
}
