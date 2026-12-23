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
#include "xsuite/core/catalog/build.hpp"
#include <x/testkit/suite/FakeFeed.hpp>
#include <x/testkit/Sandbox.hpp>
#include <x/app/paths/files.hpp>
#include <gtest/gtest.h>
#include <optional>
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

        xsuite::catalog::BuildResult build(void)
        {
            xsuite::catalog::BuildOptions options;

            options.fallback = this->_sandbox.path("fallback");
            options.work = this->_sandbox.path("work");
            options.key = this->_server.publicKey();
            options.now = 1000;
            options.lifetime = 100;
            return xsuite::catalog::build_catalog(this->_sources, this->_server.fetch(), options);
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

/* ------------------------------- build_catalog ------------------------------- */

TEST_F(BuildTest, ListsTheApplicationWithItsReleases)
{
    const xsuite::catalog::BuildResult result = this->build();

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
    const xsuite::catalog::BuildResult result = this->build();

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
    const xsuite::catalog::BuildResult result = this->build();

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
    const xsuite::catalog::BuildResult result = this->build();

    ASSERT_EQ(result.catalog.entries.front().releases.size(), 6u);
    EXPECT_EQ(result.catalog.entries.front().releases.back().version, "1.1.0");
}

TEST_F(BuildTest, UsesTheProposedManifestOfARepositoryWithoutOne)
{
    this->_sources.repositories = {{"TsukiNi22", "other", xsuite::catalog::Kind::App}};
    x::app::write_file(this->_sandbox.path("fallback/other.toml"),
        "name = \"other\"\nsummary = \"Other\"\nrepo = \"https://github.com/TsukiNi22/other\"\n");
    const xsuite::catalog::BuildResult result = this->build();

    ASSERT_EQ(result.catalog.entries.size(), 1u);
    EXPECT_EQ(result.catalog.entries.front().manifest.summary, "Other");
    EXPECT_FALSE(result.complete); // its releases could not be read
}

TEST_F(BuildTest, IsIncompleteWithAManifestOfAnotherRepository)
{
    this->_server.serve(MANIFEST_URL, "name = \"xnote\"\nsummary = \"Notes\"\nrepo = \"https://github.com/someone/xnote\"\n");
    const xsuite::catalog::BuildResult result = this->build();

    EXPECT_FALSE(result.complete);
    EXPECT_TRUE(result.catalog.entries.empty());
}
