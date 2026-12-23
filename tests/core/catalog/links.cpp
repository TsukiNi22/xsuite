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
##  @file links.cpp

File Description:
##  Unit tests of the links of an application
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/core/catalog/links.hpp"
#include "tools/samples.hpp"
#include <gtest/gtest.h>
#include <string>
#include <vector>

static std::string url_of(const xsuite::catalog::Entry& entry, const std::string& name)
{
    for (const xsuite::catalog::Link& link: xsuite::catalog::links(entry)) {
        if (link.name == name) return link.url;
    }
    return "";
}

/* ------------------------------- links ------------------------------- */

TEST(Links, AreBuiltFromTheManifest)
{
    xsuite::catalog::Entry entry = tests::tools::make_entry("xnote");
    entry.manifest.changelog = "CHANGELOG.md";

    EXPECT_EQ(url_of(entry, "clone"), "https://github.com/TsukiNi22/xnote.git");
    EXPECT_EQ(url_of(entry, "changelog"), "https://github.com/TsukiNi22/xnote/blob/HEAD/CHANGELOG.md");
    EXPECT_EQ(url_of(entry, "releases"), "https://github.com/TsukiNi22/xnote/releases");
    EXPECT_FALSE(url_of(entry, "packages").empty());
}

TEST(Links, KeepOnlyHttps)
{
    xsuite::catalog::Entry entry = tests::tools::make_entry("xnote");
    entry.manifest.repo = "file:///etc";
    entry.manifest.docs = "javascript:alert(1)";
    entry.manifest.universe.clear();

    EXPECT_TRUE(xsuite::catalog::links(entry).empty());
}
