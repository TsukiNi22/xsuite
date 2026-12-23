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
##  @file Records.cpp

File Description:
##  Unit tests of what the hub remembers of its installations
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xsuite/core/install/Records.hpp"
#include <x/testkit/Sandbox.hpp>
#include <gtest/gtest.h>
#include <optional>
#include <fstream>

/* ------------------------------- Records ------------------------------- */

TEST(Records, KeepsThenForgets)
{
    const x::testkit::Sandbox sandbox;
    xsuite::install::Records records(sandbox.path("installs.json"));
    xsuite::install::Record record;

    EXPECT_FALSE(records.built("xnote").has_value());
    record.built = "1.2.0";
    record.previous = xsuite::install::Target{"1.1.0", ""};
    records.set("xnote", record);

    const xsuite::install::Record kept = xsuite::install::Records(sandbox.path("installs.json")).get("xnote");

    EXPECT_EQ(kept.built, "1.2.0");
    ASSERT_TRUE(kept.previous.has_value());
    EXPECT_EQ(kept.previous->version, "1.1.0");
    EXPECT_TRUE(kept.previous->package.empty());
    records.set("xnote", {});
    EXPECT_FALSE(records.built("xnote").has_value());
    EXPECT_FALSE(records.get("xnote").previous.has_value());
}

TEST(Records, RefusesAnInvalidFile)
{
    const x::testkit::Sandbox sandbox;

    std::ofstream(sandbox.path("installs.json")) << "not json";
    EXPECT_THROW((void)xsuite::install::Records(sandbox.path("installs.json")).get("xnote"), utils::exception::ErrorException);
}
