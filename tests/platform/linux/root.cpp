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
##  @file root.cpp

File Description:
##  Unit tests of the copy and the ownership check of the root side on Linux
\**************************************************************/

#include "xsuite/platform/linux/root.hpp"
#include <x/app/paths/files.hpp>
#include <x/testkit/Sandbox.hpp>
#include <gtest/gtest.h>
#include <filesystem>
#include <sys/stat.h>
#include <fstream>
#include <string>

/* ------------------------------- copy_regular ------------------------------- */

TEST(CopyRegular, CopiesAPlainFile)
{
    const x::testkit::Sandbox sandbox;

    std::ofstream(sandbox.path("from")) << "content";

    EXPECT_TRUE(xsuite::platform::copy_regular(sandbox.path("from"), sandbox.path("to"), 7));
    EXPECT_EQ(x::app::read_file(sandbox.path("to"), 100), "content");
}

TEST(CopyRegular, RefusesWhatIsNotAPlainFileOfItsSize)
{
    const x::testkit::Sandbox sandbox;

    std::ofstream(sandbox.path("from")) << "content";
    std::filesystem::create_symlink(sandbox.path("from"), sandbox.path("link"));
    ASSERT_EQ(::mkfifo(sandbox.path("pipe").c_str(), 0600), 0);

    EXPECT_FALSE(xsuite::platform::copy_regular(sandbox.path("link"), sandbox.path("a"), 100));
    EXPECT_FALSE(xsuite::platform::copy_regular(sandbox.path("pipe"), sandbox.path("b"), 100));
    EXPECT_FALSE(xsuite::platform::copy_regular(sandbox.path(), sandbox.path("c"), 100));
    EXPECT_FALSE(xsuite::platform::copy_regular(sandbox.path("from"), sandbox.path("d"), 6));
    EXPECT_FALSE(xsuite::platform::copy_regular(sandbox.path("missing"), sandbox.path("e"), 100));
}

TEST(CopyRegular, NeverWritesOverAFile)
{
    const x::testkit::Sandbox sandbox;

    std::ofstream(sandbox.path("from")) << "content";
    std::ofstream(sandbox.path("to")) << "kept";

    EXPECT_FALSE(xsuite::platform::copy_regular(sandbox.path("from"), sandbox.path("to"), 100));
    EXPECT_EQ(x::app::read_file(sandbox.path("to"), 100), "kept");
}

/* ------------------------------- is_root_controlled ------------------------------- */

TEST(IsRootControlled, AcceptsOnlyWhatRootAloneWrites)
{
    const x::testkit::Sandbox sandbox;

    std::ofstream(sandbox.path("program")) << "x";

    // The sandbox is in a folder everyone writes: false, even for root
    EXPECT_FALSE(xsuite::platform::is_root_controlled(sandbox.path("program")));
    EXPECT_FALSE(xsuite::platform::is_root_controlled(sandbox.path("missing")));
    EXPECT_TRUE(xsuite::platform::is_root_controlled("/usr/bin"));
}
