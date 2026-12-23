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
##  @file files.cpp

File Description:
##  Unit tests of the files a bundle holds and of their names
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/core/bundle/files.hpp"
#include "tools/samples.hpp"
#include <gtest/gtest.h>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

// Name of the files picked in the release
static std::vector<std::string> names(const xsuite::catalog::Entry& entry, const xsuite::bundle::Target target)
{
    std::vector<std::string> list;

    for (const x::suite::Asset& asset: xsuite::bundle::picked(entry, entry.releases.front(), target))
        list.push_back(asset.name);
    return list;
}

static xsuite::catalog::Entry with_files(const std::vector<std::string>& files)
{
    xsuite::catalog::Entry entry = tests::tools::make_entry("xnote");

    entry.releases.front().assets.clear();
    for (const std::string& file: files)
        entry.releases.front().assets.push_back({file, "https://releases.test/" + file, std::string(64, 'a'), 10});
    return entry;
}

/* ------------------------------- bundle ------------------------------- */

TEST(Bundle, NamesEveryTarget)
{
    for (const xsuite::bundle::Target target: {xsuite::bundle::Target::Dnf, xsuite::bundle::Target::Apt,
        xsuite::bundle::Target::Pacman, xsuite::bundle::Target::Windows, xsuite::bundle::Target::Android})
        EXPECT_EQ(xsuite::bundle::parse_target(xsuite::bundle::target_name(target)), target);
    EXPECT_EQ(xsuite::bundle::parse_target("brew"), std::nullopt);
    EXPECT_EQ(xsuite::bundle::parse_target(""), std::nullopt);
}

TEST(Bundle, ReadsThePackageOfAFile)
{
    EXPECT_EQ(xsuite::bundle::package_of_file("xnote-1.0.0-1.x86_64.rpm"), "xnote");
    EXPECT_EQ(xsuite::bundle::package_of_file("xnote-pre-1.0.0-1.x86_64.rpm"), "xnote-pre");
    EXPECT_EQ(xsuite::bundle::package_of_file("xnote_1.0.0-1_amd64.deb"), "xnote");
    EXPECT_EQ(xsuite::bundle::package_of_file("xnote-1.0.0-1-x86_64.pkg.tar.zst"), "xnote");
    EXPECT_EQ(xsuite::bundle::package_of_file("xnote.rpm"), "xnote");
}

TEST(Bundle, PicksTheRuntimePackageOfTheTarget)
{
    const xsuite::catalog::Entry entry = with_files({"xnote-1.2.0-1.x86_64.rpm", "xnote-devel-1.2.0-1.x86_64.rpm",
        "xnote-1.2.0-1.src.rpm", "xnote-1.2.0-1.aarch64.rpm", "xnote_1.2.0-1_amd64.deb"});

    EXPECT_EQ(names(entry, xsuite::bundle::Target::Dnf), std::vector<std::string>{"xnote-1.2.0-1.x86_64.rpm"});
    EXPECT_EQ(names(entry, xsuite::bundle::Target::Apt), std::vector<std::string>{"xnote_1.2.0-1_amd64.deb"});
    EXPECT_TRUE(names(entry, xsuite::bundle::Target::Pacman).empty());
}

TEST(Bundle, PrefersThePrePackageOfAPreRelease)
{
    xsuite::catalog::Entry entry = with_files({"xnote-1.2.0-1.x86_64.rpm", "xnote-pre-1.2.0-1.x86_64.rpm"});

    entry.releases.front().pre = true;
    EXPECT_EQ(names(entry, xsuite::bundle::Target::Dnf), std::vector<std::string>{"xnote-pre-1.2.0-1.x86_64.rpm"});
    entry.releases.front().assets.pop_back();
    EXPECT_EQ(names(entry, xsuite::bundle::Target::Dnf), std::vector<std::string>{"xnote-1.2.0-1.x86_64.rpm"});
}

TEST(Bundle, PicksTheFileNamedByTheManifest)
{
    xsuite::catalog::Entry entry = with_files({"xnote.apk", "xnote-windows-x64.zip"});

    EXPECT_TRUE(names(entry, xsuite::bundle::Target::Windows).empty());
    EXPECT_TRUE(names(entry, xsuite::bundle::Target::Android).empty());
    entry.manifest.windowsAsset = "xnote-windows-x64.zip";
    entry.manifest.androidAsset = "xnote.apk";
    EXPECT_EQ(names(entry, xsuite::bundle::Target::Windows), std::vector<std::string>{"xnote-windows-x64.zip"});
    EXPECT_EQ(names(entry, xsuite::bundle::Target::Android), std::vector<std::string>{"xnote.apk"});
}

TEST(Bundle, KeepsAFileUnderItsDigest)
{
    const x::suite::Asset asset{"xnote.rpm", "https://releases.test/xnote.rpm", std::string(64, 'b'), 1};

    EXPECT_EQ(xsuite::bundle::file_in_bundle(asset), std::filesystem::path("files") / std::string(64, 'b') / "xnote.rpm");
}
