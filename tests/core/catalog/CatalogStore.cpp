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
##  @file CatalogStore.cpp

File Description:
##  Unit tests of the CatalogStore
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsuite/core/catalog/CatalogStore.hpp"
#include "xsuite/core/catalog/catalog.hpp"
#include "tools/samples.hpp"
#include <x/testkit/suite/FakeFeed.hpp>
#include <x/testkit/Sandbox.hpp>
#include <x/app/paths/files.hpp>
#include <gtest/gtest.h>
#include <cstdint>
#include <string>
#include <vector>

static constexpr const char* URL = "https://releases.test/catalog.json";
static constexpr const char* ADDED_URL = "https://releases.test/added.json";

class CatalogStoreTest: public ::testing::Test {
    protected:
        x::testkit::Sandbox _sandbox;
        x::testkit::FakeFeed _server;
        std::int64_t _now = 1500;

        xsuite::catalog::CatalogStore makeStore(const bool added = false)
        {
            std::vector<xsuite::catalog::Source> sources = {{"", URL, this->_server.publicKey()}};

            if (added) sources.push_back({"mine", ADDED_URL, this->_server.publicKey()});
            return xsuite::catalog::CatalogStore(this->_sandbox.path("catalog"), sources, this->_server.fetch(),
                [this](void) {return this->_now;});
        }

        void publish(const xsuite::catalog::Catalog& catalog, const std::string& url = URL)
        {
            tests::tools::serve_signed(this->_server, url, xsuite::catalog::write_catalog(catalog));
        }
};

/* ------------------------------- CatalogStore ------------------------------- */

TEST_F(CatalogStoreTest, IsEmptyBeforeTheFirstRefresh)
{
    const xsuite::catalog::Loaded loaded = this->makeStore().load();

    EXPECT_TRUE(loaded.empty);
    EXPECT_EQ(loaded.problems.size(), 1u);
    EXPECT_EQ(this->makeStore().fetchedAt(), 0);
}

TEST_F(CatalogStoreTest, KeepsWhatWasRefreshed)
{
    this->publish(tests::tools::make_catalog(5));
    EXPECT_TRUE(this->makeStore().refresh().empty());
    const xsuite::catalog::Loaded loaded = this->makeStore().load();

    EXPECT_FALSE(loaded.empty);
    EXPECT_FALSE(loaded.expired);
    ASSERT_EQ(loaded.catalog.entries.size(), 1u);
    EXPECT_EQ(loaded.catalog.sequence, 5u);
    EXPECT_EQ(this->makeStore().fetchedAt(), 1500);
}

TEST_F(CatalogStoreTest, ShowsAnExpiredCatalogAsSuch)
{
    this->publish(tests::tools::make_catalog(5));
    EXPECT_TRUE(this->makeStore().refresh().empty());
    this->_now = 3000;
    EXPECT_TRUE(this->makeStore().load().expired);
    EXPECT_EQ(this->makeStore().refresh().size(), 1u);
}

TEST_F(CatalogStoreTest, RefusesAnOlderCatalog)
{
    this->publish(tests::tools::make_catalog(5));
    EXPECT_TRUE(this->makeStore().refresh().empty());
    this->publish(tests::tools::make_catalog(4));
    EXPECT_EQ(this->makeStore().refresh().size(), 1u);
    EXPECT_EQ(this->makeStore().load().catalog.sequence, 5u);
}

TEST_F(CatalogStoreTest, RefusesAChangedCache)
{
    this->publish(tests::tools::make_catalog(5));
    EXPECT_TRUE(this->makeStore().refresh().empty());
    x::app::write_file(this->_sandbox.path("catalog/builtin/catalog.json"), xsuite::catalog::write_catalog(tests::tools::make_catalog(9)));
    EXPECT_TRUE(this->makeStore().load().empty);
}

TEST_F(CatalogStoreTest, AcceptsTheAnnouncedKey)
{
    x::testkit::FakeFeed next;
    xsuite::catalog::Catalog catalog = tests::tools::make_catalog(5);

    catalog.nextKey = next.publicKey();
    this->publish(catalog);
    EXPECT_TRUE(this->makeStore().refresh().empty());

    const std::string content = xsuite::catalog::write_catalog(tests::tools::make_catalog(6));
    this->_server.serve(URL, content);
    this->_server.serve(std::string(URL) + ".sig", next.sign(content));
    EXPECT_TRUE(this->makeStore().refresh().empty());
}

TEST_F(CatalogStoreTest, NeverReplacesABuiltInApplication)
{
    xsuite::catalog::Catalog added = tests::tools::make_catalog(1);

    added.entries.push_back(tests::tools::make_entry("other"));
    this->publish(tests::tools::make_catalog(5));
    this->publish(added, ADDED_URL);
    EXPECT_TRUE(this->makeStore(true).refresh().empty());
    const xsuite::catalog::Loaded loaded = this->makeStore(true).load();

    ASSERT_EQ(loaded.catalog.entries.size(), 2u);
    EXPECT_EQ(loaded.catalog.entries.front().source, "");
    EXPECT_EQ(loaded.catalog.entries.back().source, "mine");
    EXPECT_EQ(loaded.problems.size(), 1u);
}
