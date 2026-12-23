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
##  @file catalog.cpp

File Description:
##  Unit tests of the catalog document and its queries
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsuite/core/catalog/catalog.hpp"
#include "tools/samples.hpp"
#include <gtest/gtest.h>
#include <string>

static void expect_refused(const std::string& document)
{
    try {
        (void)xsuite::catalog::read_catalog(document);
        FAIL() << "Expected an exception";
    } catch (const utils::exception::IException& e) {
        EXPECT_EQ(e.getCode(), utils::exception::InternalCode::Parser);
    }
}

/* ------------------------------- Catalog ------------------------------- */

TEST(Catalog, ReadsWhatItWrote)
{
    xsuite::catalog::Catalog catalog = tests::tools::make_catalog(7);

    catalog.entries.front().kind = xsuite::catalog::Kind::Library;
    catalog.entries.front().commit = xsuite::catalog::Commit{"abc", "2026-01-02T00:00:00Z", "feat: x"};
    catalog.entries.front().universe = {"1.2.0-1", "1.3.0-4"};
    const xsuite::catalog::Catalog read = xsuite::catalog::read_catalog(xsuite::catalog::write_catalog(catalog));

    EXPECT_EQ(read.sequence, 7u);
    ASSERT_EQ(read.entries.size(), 1u);
    EXPECT_EQ(read.entries.front().manifest.universe, "xnote");
    EXPECT_EQ(read.entries.front().kind, xsuite::catalog::Kind::Library);
    EXPECT_EQ(read.entries.front().commit->title, "feat: x");
    EXPECT_EQ(read.entries.front().universe.pre, "1.3.0-4");
    ASSERT_EQ(read.entries.front().releases.size(), 1u);
    EXPECT_TRUE(read.entries.front().releases.front().signedSums);
    EXPECT_EQ(read.entries.front().releases.front().assets.front().size, 10u);
}

TEST(Catalog, RefusesWhatIsNotACatalog)
{
    expect_refused("");
    expect_refused("[]");
    expect_refused(R"({"format": 2, "generated": 1, "expires": 2, "sequence": 1, "apps": []})");
    expect_refused(R"({"format": 1, "generated": 2, "expires": 1, "sequence": 1, "apps": []})");
    expect_refused(R"({"format": 1, "generated": 1, "expires": 2, "sequence": 1})");
}

TEST(Catalog, RefusesAnApplicationListedTwice)
{
    xsuite::catalog::Catalog catalog = tests::tools::make_catalog(1);

    catalog.entries.push_back(tests::tools::make_entry("xnote"));
    expect_refused(xsuite::catalog::write_catalog(catalog));
}

TEST(Catalog, RefusesAnAssetOutsideHttps)
{
    xsuite::catalog::Catalog catalog = tests::tools::make_catalog(1);

    catalog.entries.front().releases.front().assets.front().url = "http://releases.test/xnote.rpm";
    expect_refused(xsuite::catalog::write_catalog(catalog));
}

TEST(Catalog, FindsTheReleaseOfAChannel)
{
    xsuite::catalog::Entry entry = tests::tools::make_entry("xnote");

    entry.releases.insert(entry.releases.begin(), {"1.3.0", "v1.3.0", "", "", true, false, {}});
    EXPECT_EQ(xsuite::catalog::latest_release(entry, xsuite::catalog::Channel::Stable)->version, "1.2.0");
    EXPECT_EQ(xsuite::catalog::latest_release(entry, xsuite::catalog::Channel::Pre)->version, "1.3.0");
    entry.releases.clear();
    EXPECT_EQ(xsuite::catalog::latest_release(entry, xsuite::catalog::Channel::Pre), nullptr);
    EXPECT_EQ(xsuite::catalog::latest_version(entry, xsuite::catalog::Channel::Stable), "");
}

TEST(Catalog, PrefersTheVersionOfTheUniverse)
{
    xsuite::catalog::Entry entry = tests::tools::make_entry("xnote");

    EXPECT_EQ(xsuite::catalog::latest_version(entry, xsuite::catalog::Channel::Stable), "1.2.0");
    entry.universe = {"1.1.0-1", "1.4.0-2"};
    EXPECT_EQ(xsuite::catalog::latest_version(entry, xsuite::catalog::Channel::Stable), "1.1.0-1");
    EXPECT_EQ(xsuite::catalog::latest_version(entry, xsuite::catalog::Channel::Pre), "1.4.0-2");
}

TEST(Catalog, TellsWhatIsPublished)
{
    xsuite::catalog::Entry entry = tests::tools::make_entry("xnote");

    // Declared packages which are not out
    EXPECT_FALSE(xsuite::catalog::is_published(entry, xsuite::catalog::Channel::Stable, false));
    entry.universe.stable = "1.2.0-1";
    EXPECT_TRUE(xsuite::catalog::is_published(entry, xsuite::catalog::Channel::Stable, false));
    EXPECT_FALSE(xsuite::catalog::is_published(entry, xsuite::catalog::Channel::Pre, false));
    entry.manifest.windowsAsset = "xnote.zip";
    EXPECT_FALSE(xsuite::catalog::is_published(entry, xsuite::catalog::Channel::Stable, true));
    entry.releases.front().assets.push_back({"xnote.zip", "https://releases.test/xnote.zip", std::string(64, 'a'), 10});
    EXPECT_TRUE(xsuite::catalog::is_published(entry, xsuite::catalog::Channel::Stable, true));
    // Nothing declared: a release is enough
    entry.manifest.universe.clear();
    EXPECT_TRUE(xsuite::catalog::is_published(entry, xsuite::catalog::Channel::Stable, false));
    entry.releases.clear();
    EXPECT_FALSE(xsuite::catalog::is_published(entry, xsuite::catalog::Channel::Stable, false));
}

TEST(Catalog, CleansTheTextsShown)
{
    EXPECT_EQ(xsuite::catalog::clean_text("a\x1b[31mb\r\n\tc", 100), "a[31mb\n\tc"); // xstyle: ignore LU-ANSI (the escape removed is what is tested)
    EXPECT_EQ(xsuite::catalog::clean_text("abcdef", 3), "abc");
    // A character cut by the limit is left out whole
    EXPECT_EQ(xsuite::catalog::clean_text("a\xc3\xa9", 2), "a");
}
