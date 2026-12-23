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
##  @file build.cpp

File Description:
##  Unit tests of the catalog builder
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsuite/core/catalog/catalog.hpp"
#include "xsuite/core/catalog/build.hpp"
#include "tools/samples.hpp"
#include <x/testkit/suite/FakeFeed.hpp>
#include <x/app/settings/Document.hpp>
#include <x/testkit/Sandbox.hpp>
#include <x/app/paths/files.hpp>
#include <gtest/gtest.h>
#include <filesystem>
#include <optional>
#include <cstdint>
#include <string>
#include <map>

static constexpr const char* MANIFEST_URL = "https://raw.githubusercontent.com/TsukiNi22/xnote/HEAD/xsuite.toml";
static constexpr const char* RELEASES_URL = "https://api.github.com/repos/TsukiNi22/xnote/releases?per_page=10";
static constexpr const char* COMMITS_URL = "https://api.github.com/repos/TsukiNi22/xnote/commits?per_page=1";
static constexpr const char* UNIVERSE_URL = "https://universe.test/packages.json";

static constexpr const char* MANIFEST = R"(name = "xnote"
summary = "Notes"
repo = "https://github.com/TsukiNi22/xnote"
[packages]
linux = { universe = "xnote" }
)";

static x::app::Value make_release(const std::string& tag, const bool pre, const x::app::Value& assets)
{
    return {{"tag_name", tag}, {"published_at", "2026-01-02T00:00:00Z"}, {"body", "notes"}, {"prerelease", pre},
        {"draft", false}, {"assets", assets}};
}

static x::app::Value make_asset(const std::string& name)
{
    return {{"name", name}, {"browser_download_url", "https://releases.test/" + name},
        {"digest", "sha256:" + std::string(64, 'b')}, {"size", 10U}};
}

class BuildTest: public ::testing::Test {
    protected:
        x::testkit::Sandbox _sandbox;
        x::testkit::FakeFeed _server;
        xsuite::catalog::BuildSources _sources{UNIVERSE_URL, {{"TsukiNi22", "xnote", xsuite::catalog::Kind::App}}};

        void SetUp(void) override
        {
            this->_server.serve(MANIFEST_URL, MANIFEST);
            this->_server.serve(COMMITS_URL, R"([{"sha": "abc", "commit": {"message": "feat: x\n\nbody", "committer": {"date": "2026-01-02T00:00:00Z"}}}])");
            this->_server.serve(UNIVERSE_URL, R"({"sources": [{"main": "xnote", "version": "1.2.0-1", "pre": ""}]})");
            this->_server.serve(RELEASES_URL, x::app::Value::array({make_release("v1.2.0", false,
                x::app::Value::array({make_asset("xnote.rpm"), make_asset("notes.txt")}))}).dump());
        }

        xsuite::catalog::RefreshResult refresh(const xsuite::catalog::Catalog& previous = {}, const std::int64_t now = 1000)
        {
            xsuite::catalog::RefreshOptions options;

            options.fallback = this->_sandbox.path("fallback");
            options.work = this->_sandbox.path("work");
            options.key = this->_server.publicKey();
            options.now = now;
            options.lifetime = 100;
            return xsuite::catalog::refresh_catalog(this->_sources, previous, this->_server.fetch(), options);
        }
};

/* ------------------------------- read_sources ------------------------------- */

TEST(BuildSources, ReadsTheRepositories)
{
    const xsuite::catalog::BuildSources sources = xsuite::catalog::read_sources(x::app::Value{{"universe", "https://u.test/"},
        {"source", {{{"repo", "https://github.com/TsukiNi22/libx"}, {"kind", "library"}}}}});

    ASSERT_EQ(sources.repositories.size(), 1u);
    EXPECT_EQ(sources.repositories.front().owner, "TsukiNi22");
    EXPECT_EQ(sources.repositories.front().name, "libx");
    EXPECT_EQ(sources.repositories.front().kind, xsuite::catalog::Kind::Library);
}

TEST(BuildSources, RefusesWhatIsNotARepository)
{
    for (const std::string repo: {"", "https://example.com/a/b", "https://github.com/only", "https://github.com/a/b/c"}) {
        EXPECT_THROW((void)xsuite::catalog::read_sources(x::app::Value{{"source", {{{"repo", repo}}}}}), utils::exception::ErrorException) << repo;
    }
    EXPECT_THROW((void)xsuite::catalog::read_sources(x::app::Value::object()), utils::exception::ErrorException);
}

/* ------------------------------- refresh_catalog ------------------------------- */

TEST_F(BuildTest, ListsTheApplicationWithItsReleases)
{
    const xsuite::catalog::RefreshResult result = this->refresh();

    EXPECT_TRUE(result.complete);
    EXPECT_TRUE(result.problems.empty());
    EXPECT_EQ(result.catalog.expires, 1100);
    ASSERT_EQ(result.catalog.entries.size(), 1u);
    const xsuite::catalog::Entry& entry = result.catalog.entries.front();
    EXPECT_EQ(entry.universe.stable, "1.2.0-1");
    EXPECT_EQ(entry.commit->title, "feat: x");
    ASSERT_EQ(entry.releases.size(), 1u);
    ASSERT_EQ(entry.releases.front().assets.size(), 1u);
    EXPECT_EQ(entry.releases.front().assets.front().name, "xnote.rpm");
    EXPECT_FALSE(entry.releases.front().signedSums);
}

TEST_F(BuildTest, TakesTheChecksumsOfTheSignedFeed)
{
    const x::app::Value asset = this->_server.publishAsset("xnote.rpm", "data");

    this->_server.publish({{"format", 1}, {"generated", 1U}, {"expires", 2U}, {"sequence", 1U},
        {"apps", x::app::Value::array({{{"name", "xnote"}, {"version", "1.2.0"}, {"assets", x::app::Value::array({asset})}}})}});
    this->_server.serve(RELEASES_URL, x::app::Value::array({make_release("v1.2.0", false,
        x::app::Value::array({make_asset("updates.json")}))}).dump());
    const xsuite::catalog::RefreshResult result = this->refresh();

    ASSERT_EQ(result.catalog.entries.front().releases.front().assets.size(), 1u);
    EXPECT_TRUE(result.catalog.entries.front().releases.front().signedSums);
    EXPECT_EQ(result.catalog.entries.front().releases.front().assets.front().sha256, asset["sha256"].get<std::string>());
}

TEST_F(BuildTest, LeavesOutTheAssetsOfABadSignature)
{
    this->_server.serve("https://releases.test/updates.json", "{}");
    this->_server.serve("https://releases.test/updates.json.sig", std::string(64, 's'));
    this->_server.serve(RELEASES_URL, x::app::Value::array({make_release("v1.2.0", false,
        x::app::Value::array({make_asset("updates.json"), make_asset("xnote.rpm")}))}).dump());
    const xsuite::catalog::RefreshResult result = this->refresh();

    EXPECT_TRUE(result.catalog.entries.front().releases.front().assets.empty());
    EXPECT_EQ(result.problems.size(), 1u);
}

TEST_F(BuildTest, KeepsTheLastStableReleaseHoweverOld)
{
    x::app::Value releases = x::app::Value::array();

    for (int i = 8; i > 1; --i)
        releases.push_back(make_release("v1." + std::to_string(i) + ".0", true, x::app::Value::array()));
    releases.push_back(make_release("v1.1.0", false, x::app::Value::array()));
    releases.push_back(make_release("nightly", false, x::app::Value::array()));
    this->_server.serve(RELEASES_URL, releases.dump());
    const xsuite::catalog::RefreshResult result = this->refresh();

    ASSERT_EQ(result.catalog.entries.front().releases.size(), 6u);
    EXPECT_EQ(result.catalog.entries.front().releases.back().version, "1.1.0");
}

TEST_F(BuildTest, ListsARepositoryWithoutAnyReleaseReadWithTheProposedManifest)
{
    this->_sources.repositories = {{"TsukiNi22", "other", xsuite::catalog::Kind::App}};
    x::app::write_file(this->_sandbox.path("fallback/other.toml"),
        "name = \"other\"\nsummary = \"Other\"\nrepo = \"https://github.com/TsukiNi22/other\"\n");
    const xsuite::catalog::RefreshResult result = this->refresh();

    ASSERT_EQ(result.catalog.entries.size(), 1u);
    EXPECT_EQ(result.catalog.entries.front().manifest.summary, "Other");
    EXPECT_TRUE(result.catalog.entries.front().releases.empty());
    EXPECT_FALSE(result.complete); // nothing was read
}

TEST_F(BuildTest, LeavesOutAManifestOfAnotherRepository)
{
    this->_server.serve(MANIFEST_URL, "name = \"xnote\"\nsummary = \"Notes\"\nrepo = \"https://github.com/someone/xnote\"\n");
    const xsuite::catalog::RefreshResult result = this->refresh();

    EXPECT_FALSE(result.complete);
    EXPECT_TRUE(result.catalog.entries.empty());
}

TEST_F(BuildTest, KeepsWhatTheSnapshotHadWhenNothingIsRead)
{
    const xsuite::catalog::Catalog previous = this->refresh().catalog;

    this->_server.serve(RELEASES_URL, R"({"message": "API rate limit exceeded"})");
    const xsuite::catalog::RefreshResult result = this->refresh(previous, 2000);

    EXPECT_FALSE(result.complete);
    EXPECT_FALSE(result.changed);
    ASSERT_EQ(result.catalog.entries.size(), 1u);
    EXPECT_EQ(result.catalog.entries.front().releases.size(), 1u);
    EXPECT_EQ(result.catalog.entries.front().commit->title, "feat: x");
}

TEST_F(BuildTest, IsNotChangedByTheDateAlone)
{
    const xsuite::catalog::Catalog previous = this->refresh().catalog;
    const xsuite::catalog::RefreshResult result = this->refresh(previous, 2000);

    EXPECT_TRUE(result.complete);
    EXPECT_FALSE(result.changed);
    EXPECT_EQ(result.catalog.generated, 2000);
}

TEST_F(BuildTest, KeepsTheVersionsOfAnIndexWhichIsNotRead)
{
    const xsuite::catalog::Catalog previous = this->refresh().catalog;

    this->_server.serve(UNIVERSE_URL, "[]");
    const xsuite::catalog::RefreshResult result = this->refresh(previous, 2000);

    EXPECT_TRUE(result.complete);
    EXPECT_EQ(result.catalog.entries.front().universe.stable, "1.2.0-1");
    EXPECT_EQ(result.problems.size(), 1u);
}

/* ------------------------------- build_catalog ------------------------------- */

TEST(BuildCatalog, DatesTheSnapshotWithoutChangingIt)
{
    const xsuite::catalog::Catalog catalog = xsuite::catalog::build_catalog(tests::tools::make_catalog(5), {"key", 5000, 100});

    EXPECT_EQ(catalog.generated, 5000);
    EXPECT_EQ(catalog.expires, 5100);
    EXPECT_EQ(catalog.sequence, 5000u);
    EXPECT_EQ(catalog.nextKey, "key");
    ASSERT_EQ(catalog.entries.size(), 1u);
    EXPECT_EQ(catalog.entries.front().releases.size(), 1u);
}

/* ------------------------------- snapshot ------------------------------- */

// The file every build of the catalog uses, without any network
TEST(Snapshot, ListsEveryRepositoryOfTheSources)
{
    const std::filesystem::path folder = std::filesystem::path(XSUITE_SOURCE_DIR) / "catalog";
    const std::optional<std::string> content = x::app::read_file(folder / "snapshot.json", XSUITE_CATALOG_LIMIT);
    x::app::Document document(folder / "sources.toml", x::app::Format::Toml);

    ASSERT_TRUE(content.has_value());
    ASSERT_TRUE(document.load());
    const xsuite::catalog::Catalog catalog = xsuite::catalog::read_catalog(*content);
    const xsuite::catalog::BuildSources sources = xsuite::catalog::read_sources(document.values());

    EXPECT_EQ(catalog.entries.size(), sources.repositories.size());
    for (const xsuite::catalog::Repository& repository: sources.repositories) {
        EXPECT_NE(xsuite::catalog::find_entry(catalog, repository.name), nullptr) << repository.name;
    }
}
