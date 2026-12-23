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
##  @file Bundle.cpp

File Description:
##  Unit tests of the reading of a bundle folder
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/core/bundle/Bundle.hpp"
#include "xsuite/core/bundle/files.hpp"
#include "tools/samples.hpp"
#include <x/testkit/Sandbox.hpp>
#include <x/app/paths/files.hpp>
#include <gtest/gtest.h>
#include <string>
#include <vector>

/* ------------------------------- Bundle ------------------------------- */

TEST(BundleFolder, HoldsAFileOfTheRightSize)
{
    const x::testkit::Sandbox sandbox;
    const xsuite::bundle::Bundle bundle(sandbox.path("bundle"));
    const x::suite::Asset asset{"xnote.rpm", "https://releases.test/xnote.rpm", std::string(64, 'a'), 4};
    const std::filesystem::path file = sandbox.path("bundle") / xsuite::bundle::file_in_bundle(asset);

    EXPECT_EQ(bundle.folder(), sandbox.path("bundle"));
    EXPECT_FALSE(bundle.holds(asset));
    x::app::write_file(file, "cut");
    EXPECT_FALSE(bundle.holds(asset));
    x::app::write_file(file, "data");
    EXPECT_TRUE(bundle.holds(asset));
}

TEST(BundleFolder, GivesTheFilesHereOrNone)
{
    const x::testkit::Sandbox sandbox;
    const xsuite::bundle::Bundle bundle(sandbox.path("bundle"));
    const xsuite::catalog::Entry entry = tests::tools::make_entry("xnote");
    const xsuite::catalog::Release& release = entry.releases.front();
    const std::filesystem::path file = sandbox.path("bundle") / xsuite::bundle::file_in_bundle(release.assets.front());

    EXPECT_TRUE(bundle.held(entry, release, xsuite::bundle::Target::Dnf).empty());
    x::app::write_file(file, "ten bytes!");
    const std::vector<x::suite::Asset> files = bundle.held(entry, release, xsuite::bundle::Target::Dnf);

    ASSERT_EQ(files.size(), 1u);
    EXPECT_EQ(files.front().url, file.string());
    EXPECT_EQ(files.front().sha256, release.assets.front().sha256);
}
