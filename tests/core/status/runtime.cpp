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
##  @file runtime.cpp

File Description:
##  Unit tests of what runs of an application, its problems and its size
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/core/status/runtime.hpp"
#include "tools/MockPackageManager.hpp"
#include "tools/samples.hpp"
#include <x/testkit/Sandbox.hpp>
#include <gtest/gtest.h>
#include <system_error>
#include <filesystem>
#include <optional>
#include <fstream>
#include <string>
#include <vector>

static xsuite::status::AppView installed_view(const xsuite::status::Origin origin = xsuite::status::Origin::Package)
{
    xsuite::status::AppView view;

    view.entry = tests::tools::make_entry("xnote");
    view.entry.manifest.program = "xnote";
    view.entry.manifest.service = "xnote";
    view.entry.manifest.process = "xnote";
    view.installed = {"1.2.0", "xnote", xsuite::catalog::Channel::Stable, origin};
    return view;
}

// A running service with nothing wrong
static xsuite::status::Probes quiet_probes(void)
{
    xsuite::status::Probes probes;

    probes.state = [](const x::suite::Manifest&) {
        x::suite::Status status;
        status.running = true;
        status.service = x::suite::ServiceState::Active;
        return status;
    };
    probes.errors = [](const std::string&) {return std::vector<std::string>{};};
    probes.size = [](const xsuite::status::AppView&) {return std::optional<std::uint64_t>{42};};
    probes.version = [](const x::suite::Manifest&) {return std::optional<std::string>{"1.2.0"};};
    return probes;
}

static void write_file(const std::filesystem::path& file, const std::string& content)
{
    std::filesystem::create_directories(file.parent_path());
    std::ofstream(file) << content;
}

/* ------------------------------- read_runtime ------------------------------- */

TEST(Runtime, IsEmptyWithoutAnInstalledApplication)
{
    xsuite::status::AppView view = installed_view();
    view.installed.reset();

    const xsuite::status::Runtime runtime = xsuite::status::read_runtime(view, quiet_probes());

    EXPECT_FALSE(runtime.running);
    EXPECT_FALSE(runtime.size.has_value());
    EXPECT_TRUE(runtime.issues.empty());
}

TEST(Runtime, GivesWhatRuns)
{
    const xsuite::status::Runtime runtime = xsuite::status::read_runtime(installed_view(), quiet_probes());

    EXPECT_TRUE(runtime.running);
    EXPECT_EQ(runtime.service, x::suite::ServiceState::Active);
    EXPECT_EQ(runtime.size, 42u);
    EXPECT_TRUE(runtime.issues.empty());
}

TEST(Runtime, ReportsAFailedServiceAndItsErrors)
{
    xsuite::status::Probes probes = quiet_probes();
    probes.state = [](const x::suite::Manifest&) {
        x::suite::Status status;
        status.service = x::suite::ServiceState::Failed;
        return status;
    };
    probes.errors = [](const std::string&) {return std::vector<std::string>{"no display"};};

    const xsuite::status::Runtime runtime = xsuite::status::read_runtime(installed_view(), probes);

    EXPECT_EQ(runtime.service, x::suite::ServiceState::Failed);
    ASSERT_EQ(runtime.issues.size(), 2u);
    EXPECT_EQ(runtime.issues[0].kind, xsuite::status::IssueKind::ServiceFailed);
    EXPECT_EQ(runtime.issues[1].detail, "no display");
}

TEST(Runtime, ReportsAPackagedProgramWhichAnswersNothing)
{
    xsuite::status::Probes probes = quiet_probes();
    probes.version = [](const x::suite::Manifest&) {return std::optional<std::string>{};};

    const xsuite::status::Runtime package = xsuite::status::read_runtime(installed_view(), probes);
    const xsuite::status::Runtime source =
        xsuite::status::read_runtime(installed_view(xsuite::status::Origin::Source), probes);

    ASSERT_EQ(package.issues.size(), 1u);
    EXPECT_EQ(package.issues.front().kind, xsuite::status::IssueKind::Silent);
    EXPECT_TRUE(source.issues.empty());
}

TEST(Runtime, AsksNoJournalWithoutAService)
{
    xsuite::status::Probes probes = quiet_probes();
    int asked = 0;
    probes.state = [](const x::suite::Manifest&) {return x::suite::Status{};};
    probes.errors = [&asked](const std::string&) {++asked; return std::vector<std::string>{};};

    (void)xsuite::status::read_runtime(installed_view(), probes);

    EXPECT_EQ(asked, 0);
}

TEST(Runtime, AcceptsEmptyProbes)
{
    EXPECT_NO_THROW((void)xsuite::status::read_runtime(installed_view(), {}));
}

TEST(Runtime, NamesEveryIssue)
{
    EXPECT_EQ(xsuite::status::issue_name(xsuite::status::IssueKind::ServiceFailed), "service-failed");
    EXPECT_EQ(xsuite::status::issue_name(xsuite::status::IssueKind::Silent), "silent");
    EXPECT_EQ(xsuite::status::issue_name(xsuite::status::IssueKind::Journal), "journal");
}

/* ------------------------------- size ------------------------------- */

TEST(Size, AddsTheFilesOfAFolderWithoutItsLinks)
{
    const x::testkit::Sandbox sandbox;

    write_file(sandbox.path("build/a"), "1234");
    write_file(sandbox.path("build/sub/b"), "12");
    std::error_code error;
    std::filesystem::create_symlink(sandbox.path("build/a"), sandbox.path("build/link"), error);
    #ifndef _WIN32 // where no link can be made, the sizes are still checked
        ASSERT_FALSE(error) << error.message();
    #endif

    EXPECT_EQ(xsuite::status::folder_size(sandbox.path("build")), 6u);
    EXPECT_FALSE(xsuite::status::folder_size(sandbox.path("absent")).has_value());
}

TEST(Size, ComesFromThePackageOrTheBuild)
{
    const x::testkit::Sandbox sandbox;
    tests::tools::MockPackageManager packages;
    packages.sizes = {{"xnote", 100}};
    write_file(sandbox.path("apps/xnote/1.2.0/bin/xnote"), "123");

    EXPECT_EQ(xsuite::status::installed_size(installed_view(), packages, sandbox.path()), 100u);
    EXPECT_EQ(xsuite::status::installed_size(installed_view(xsuite::status::Origin::Source), packages, sandbox.path()), 3u);
}

TEST(Size, IsUnknownWithoutAnInstalledApplication)
{
    xsuite::status::AppView view = installed_view();
    view.installed.reset();

    EXPECT_FALSE(xsuite::status::installed_size(view, tests::tools::MockPackageManager{}, "").has_value());
}
