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
##  @file Hub.cpp

File Description:
##  Unit tests of the hub: the catalog and what is installed
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/core/catalog/catalog.hpp"
#include "tools/MockPackageManager.hpp"
#include "xsuite/core/Hub.hpp"
#include "tools/samples.hpp"
#include <x/testkit/suite/FakeFeed.hpp>
#include <x/testkit/Sandbox.hpp>
#include <gtest/gtest.h>
#include <optional>
#include <cstdint>
#include <string>

static constexpr const char* URL = "https://releases.test/catalog.json";

class HubTest: public ::testing::Test {
    protected:
        x::testkit::Sandbox _sandbox;
        x::testkit::FakeFeed _server;
        xsuite::settings::Settings _settings{_sandbox.path("settings.toml")};
        tests::tools::MockPackageManager _packages;
        std::int64_t _now = 1500;

        xsuite::Hub makeHub(void)
        {
            const xsuite::catalog::Clock clock = [this](void) {return this->_now;};

            return xsuite::Hub(this->_settings,
                xsuite::catalog::CatalogStore(this->_sandbox.path("catalog"), {{"", URL, this->_server.publicKey()}},
                    this->_server.fetch(), clock),
                this->_packages, [](const x::suite::Manifest&) {return std::optional<std::string>{};}, clock);
        }

        void SetUp(void) override
        {
            tests::tools::serve_signed(this->_server, URL, xsuite::catalog::write_catalog(tests::tools::make_catalog(5)));
        }
};

/* ------------------------------- Hub ------------------------------- */

TEST_F(HubTest, IsStaleUntilFetchedThenAfterTheDelay)
{
    xsuite::Hub hub = this->makeHub();

    EXPECT_TRUE(hub.stale());
    EXPECT_TRUE(hub.views().empty());
    EXPECT_TRUE(hub.refresh().empty());
    EXPECT_FALSE(hub.stale());
    this->_now += 6 * 3600;
    EXPECT_TRUE(hub.stale());
}

TEST_F(HubTest, ShowsWhatIsInstalled)
{
    this->_packages.packages = {{"xnote", "1.0.0-1"}};
    xsuite::Hub hub = this->makeHub();

    EXPECT_TRUE(hub.refresh().empty());
    const std::optional<xsuite::status::AppView> view = hub.view("xnote");

    ASSERT_TRUE(view.has_value());
    EXPECT_EQ(view->state, xsuite::status::State::Outdated);
    EXPECT_EQ(view->latest, "1.2.0");
    EXPECT_FALSE(hub.view("unknown").has_value());
}

TEST_F(HubTest, ReadsTheKeptCatalogWithoutNetwork)
{
    xsuite::Hub first = this->makeHub();

    EXPECT_TRUE(first.refresh().empty());
    const std::size_t requests = this->_server.requests().size();
    const xsuite::Hub again = this->makeHub();

    EXPECT_EQ(again.views().size(), 1u);
    EXPECT_EQ(this->_server.requests().size(), requests);
}

TEST_F(HubTest, ShowsWhatWasBuiltFromTheSources)
{
    const xsuite::catalog::Clock clock = [this](void) {return this->_now;};
    xsuite::Hub hub(this->_settings,
        xsuite::catalog::CatalogStore(this->_sandbox.path("catalog"), {{"", URL, this->_server.publicKey()}},
            this->_server.fetch(), clock),
        this->_packages, [](const x::suite::Manifest&) {return std::optional<std::string>{};}, clock,
        [](const std::string&) {return std::optional<std::string>{"1.0.0"};});

    EXPECT_TRUE(hub.refresh().empty());
    const std::optional<xsuite::status::AppView> view = hub.view("xnote");

    ASSERT_TRUE(view.has_value() && view->installed.has_value());
    EXPECT_EQ(view->installed->origin, xsuite::status::Origin::Source);
    EXPECT_EQ(view->state, xsuite::status::State::Outdated);
}
