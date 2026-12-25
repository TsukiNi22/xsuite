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
##  @file create.cpp

File Description:
##  Unit tests of the making of an offline bundle
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xsuite/core/catalog/catalog.hpp"
#include "xsuite/core/bundle/create.hpp"
#include "xsuite/core/bundle/files.hpp"
#include "tools/samples.hpp"
#include <x/testkit/suite/FakeFeed.hpp>
#include <x/testkit/Sandbox.hpp>
#include <x/app/paths/files.hpp>
#include <gtest/gtest.h>
#include <filesystem>
#include <string>
#include <vector>

class CreateTest: public ::testing::Test {
    protected:
        x::testkit::Sandbox _sandbox;
        x::testkit::FakeFeed _server;
        xsuite::catalog::Catalog _catalog = tests::tools::make_catalog(5);
        const x::suite::SignedDocument _document{"the catalog", "the signature"};

        // An application of one package, served by the feed
        xsuite::catalog::Entry entry(const std::string& name, const std::string& content)
        {
            xsuite::catalog::Entry made = tests::tools::make_entry(name);

            made.releases.front().assets = {tests::tools::publish_asset(this->_server, name + ".rpm", content)};
            return made;
        }

        xsuite::bundle::Report make(const xsuite::bundle::Request& request)
        {
            return xsuite::bundle::create(this->_sandbox.path("bundle"), this->_document, this->_catalog, request,
                this->_server.download());
        }

        bool holds(const std::string& name) const
        {
            for (const xsuite::catalog::Entry& made: this->_catalog.entries) {
                if (made.manifest.name != name) continue;
                return std::filesystem::exists(
                    this->_sandbox.path("bundle") / xsuite::bundle::file_in_bundle(made.releases.front().assets.front()));
            }
            return false;
        }

        void SetUp(void) override
        {
            this->_catalog.entries = {this->entry("xnote", "note"), this->entry("xdesk", std::string(100, 'd')),
                this->entry("libx", std::string(100, 'l')), this->entry("xsuite", std::string(100, 's'))};
            this->_catalog.entries[2].kind = xsuite::catalog::Kind::Library;
        }
};

/* ------------------------------- create ------------------------------- */

TEST_F(CreateTest, PutsTheSmallOnesTheLibrariesAndTheHub)
{
    const xsuite::bundle::Report report = this->make({xsuite::bundle::Target::Dnf, {}, 10});

    EXPECT_EQ(report.apps, (std::vector<std::string>{"xnote", "libx", "xsuite"}));
    EXPECT_EQ(report.skipped, std::vector<std::string>{"xdesk"});
    EXPECT_EQ(report.bytes, 204u);
    EXPECT_TRUE(this->holds("xnote"));
    EXPECT_FALSE(this->holds("xdesk"));
    EXPECT_EQ(x::app::read_file(this->_sandbox.path("bundle/catalog.json"), 100), "the catalog");
    EXPECT_EQ(x::app::read_file(this->_sandbox.path("bundle/catalog.json.sig"), 100), "the signature");
    EXPECT_NE(x::app::read_file(this->_sandbox.path("bundle/README.txt"), 4096).value_or("").find("sudo dnf install"),
        std::string::npos);
}

TEST_F(CreateTest, PutsANamedApplicationWhateverItsSize)
{
    const xsuite::bundle::Report report = this->make({xsuite::bundle::Target::Dnf, {"xdesk"}, 10});

    EXPECT_EQ(report.apps, (std::vector<std::string>{"xdesk", "libx", "xsuite"}));
    EXPECT_EQ(report.skipped, std::vector<std::string>{"xnote"});
}

TEST_F(CreateTest, KeepsTheFilesAlreadyThere)
{
    EXPECT_EQ(this->make({}).apps.size(), 4u);
    const std::size_t requests = this->_server.requests().size();

    EXPECT_EQ(this->make({}).apps.size(), 4u);
    EXPECT_EQ(this->_server.requests().size(), requests);
}

TEST_F(CreateTest, RemovesTheFilesOfAFormerBundle)
{
    EXPECT_EQ(this->make({}).removed, 0u);
    x::app::write_file(this->_sandbox.path("bundle/files/mine.txt"), "kept");

    const xsuite::bundle::Report report = this->make({xsuite::bundle::Target::Dnf, {}, 10});

    EXPECT_EQ(report.removed, 1u);
    EXPECT_FALSE(this->holds("xdesk"));
    EXPECT_TRUE(this->holds("xnote"));
    EXPECT_TRUE(std::filesystem::exists(this->_sandbox.path("bundle/files/mine.txt")));
}

TEST_F(CreateTest, RefusesAnApplicationWithoutAFile)
{
    EXPECT_THROW((void)this->make({xsuite::bundle::Target::Dnf, {"unknown"}}), utils::exception::ErrorException);
    EXPECT_THROW((void)this->make({xsuite::bundle::Target::Pacman, {"xnote"}}), utils::exception::ErrorException);
}

TEST_F(CreateTest, NeverWritesOverAnotherFolder)
{
    x::app::write_file(this->_sandbox.path("bundle/mine.txt"), "kept");
    EXPECT_THROW((void)this->make({}), utils::exception::ErrorException);
    EXPECT_FALSE(std::filesystem::exists(this->_sandbox.path("bundle/catalog.json")));
}

TEST_F(CreateTest, LeavesNoCatalogWhenAFileIsNotThePublishedOne)
{
    this->_server.serve("https://releases.test/xsuite.rpm", "something else");
    EXPECT_THROW((void)this->make({}), utils::exception::ErrorException);
    EXPECT_FALSE(std::filesystem::exists(this->_sandbox.path("bundle/catalog.json")));
    EXPECT_FALSE(this->holds("xsuite"));
}
