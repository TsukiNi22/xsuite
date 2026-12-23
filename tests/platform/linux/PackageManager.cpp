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
##  @file PackageManager.cpp

File Description:
##  Unit tests of the questions asked to the package manager
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/platform/linux/PackageManager.hpp"
#include <x/testkit/Sandbox.hpp>
#include <gtest/gtest.h>
#include <filesystem>
#include <optional>
#include <fstream>
#include <string>
#include <vector>

// Answers the same to every command, keeps the programs asked
static xsuite::platform::PackageManager fake(const xsuite::platform::PackageTool tool, const int code,
    const std::string& output, std::vector<std::string>& programs)
{
    return xsuite::platform::PackageManager(tool,
        [code, output, &programs](const std::string& program, const std::vector<std::string>&) {
            x::app::CommandResult result;
            programs.push_back(program);
            result.code = code;
            result.output = output;
            return result;
        });
}

/* ------------------------------- PackageManager ------------------------------- */

TEST(PackageManager, ReadsTheVersionOfEachTool)
{
    std::vector<std::string> programs;

    EXPECT_EQ(fake(xsuite::platform::PackageTool::Dnf, 0, "1.2.0-1\n", programs).installed("xnote"), "1.2.0-1");
    EXPECT_EQ(fake(xsuite::platform::PackageTool::Apt, 0, "installed 1.2.0-1\n", programs).installed("xnote"), "1.2.0-1");
    EXPECT_EQ(fake(xsuite::platform::PackageTool::Pacman, 0, "xnote 1.2.0-1\n", programs).installed("xnote"), "1.2.0-1");
    EXPECT_EQ(programs, (std::vector<std::string>{"rpm", "dpkg-query", "pacman"}));
}

TEST(PackageManager, KnowsWhatIsNotInstalled)
{
    std::vector<std::string> programs;

    EXPECT_EQ(fake(xsuite::platform::PackageTool::Dnf, 1, "not installed", programs).installed("xnote"), std::nullopt);
    EXPECT_EQ(fake(xsuite::platform::PackageTool::Apt, 0, "config-files 1.2.0\n", programs).installed("xnote"), std::nullopt);
}

TEST(PackageManager, AsksNothingForAnUnsafeNameOrWithoutATool)
{
    std::vector<std::string> programs;

    EXPECT_EQ(fake(xsuite::platform::PackageTool::Dnf, 0, "1.0", programs).installed("--all"), std::nullopt);
    EXPECT_EQ(fake(xsuite::platform::PackageTool::Dnf, 0, "1.0", programs).installed(""), std::nullopt);
    EXPECT_EQ(fake(xsuite::platform::PackageTool::None, 0, "1.0", programs).installed("xnote"), std::nullopt);
    EXPECT_TRUE(programs.empty());
}

static xsuite::platform::PackageManager quiet(const xsuite::platform::PackageTool tool, const std::filesystem::path& cache)
{
    return xsuite::platform::PackageManager(tool,
        [](const std::string&, const std::vector<std::string>&) {return x::app::CommandResult{};}, cache);
}

TEST(PackageManager, ChangesPackagesAsRoot)
{
    const xsuite::platform::PackageManager dnf = quiet(xsuite::platform::PackageTool::Dnf, "cache");
    const xsuite::source::Actions install = dnf.install("xnote");

    ASSERT_EQ(install.size(), 1u);
    EXPECT_TRUE(install[0].root);
    EXPECT_EQ(install[0].command, (std::vector<std::string>{"dnf", "install", "-y", "xnote"}));
    EXPECT_EQ(dnf.replace("xnote", "xnote-pre")[0].command,
        (std::vector<std::string>{"dnf", "swap", "-y", "xnote", "xnote-pre"}));
    EXPECT_EQ(quiet(xsuite::platform::PackageTool::Apt, "cache").remove("xnote")[0].command,
        (std::vector<std::string>{"apt-get", "remove", "-y", "xnote"}));
    EXPECT_TRUE(quiet(xsuite::platform::PackageTool::None, "cache").install("xnote").empty());
}

TEST(PackageManager, KeepsTheCurrentVersionWithoutRoot)
{
    const xsuite::source::Actions keep = quiet(xsuite::platform::PackageTool::Dnf, "cache").keep("xnote", "1.0.0-1", "kept");

    ASSERT_EQ(keep.size(), 1u);
    EXPECT_FALSE(keep[0].root);
    EXPECT_TRUE(keep[0].optional);
    EXPECT_TRUE(quiet(xsuite::platform::PackageTool::Apt, "cache").keep("xnote", "1.0.0-1", "kept").empty());
}

// `trusted`: what is told of the program of xsuite, that only root writes it
static xsuite::platform::PackageManager installed_xsuite(const xsuite::platform::PackageTool tool, const bool trusted)
{
    return xsuite::platform::PackageManager(tool,
        [](const std::string&, const std::vector<std::string>&) {return x::app::CommandResult{};}, "cache", "/usr/bin/xsuite",
        [trusted](const std::filesystem::path&) {return trusted;});
}

TEST(PackageManager, LeavesAKeptFileToTheRootSide)
{
    const x::testkit::Sandbox sandbox;

    std::ofstream(sandbox.path("xnote-1.0.0-1.x86_64.rpm")) << "rpm";
    const xsuite::source::Actions restore = installed_xsuite(xsuite::platform::PackageTool::Dnf, true)
        .restore("xnote", "xnote", "1.0.0-1", sandbox.path());

    ASSERT_EQ(restore.size(), 1u);
    EXPECT_TRUE(restore[0].root);
    EXPECT_EQ(restore[0].command, (std::vector<std::string>{"/usr/bin/xsuite", "root", "restore",
        sandbox.path().string(), "xnote", "xnote", "1.0.0-1"}));
}

TEST(PackageManager, GoesBackWithTheRepositoriesOnlyWhenXsuiteCanBeChanged)
{
    const x::testkit::Sandbox sandbox;

    std::ofstream(sandbox.path("xnote-1.0.0-1.x86_64.rpm")) << "rpm";
    const xsuite::source::Actions restore = installed_xsuite(xsuite::platform::PackageTool::Dnf, false)
        .restore("xnote", "xnote", "1.0.0-1", sandbox.path());

    ASSERT_EQ(restore.size(), 1u);
    EXPECT_EQ(restore[0].command, (std::vector<std::string>{"dnf", "downgrade", "-y", "xnote-1.0.0-1"}));
}

TEST(PackageManager, RestoresFromTheCacheOfPacmanOnly)
{
    const x::testkit::Sandbox sandbox;
    const xsuite::platform::PackageManager pacman = quiet(xsuite::platform::PackageTool::Pacman, sandbox.path());

    EXPECT_TRUE(pacman.restore("xnote", "xnote", "1.0.0-1", "kept").empty());
    std::ofstream(sandbox.path("xnote-1.0.0-1-x86_64.pkg.tar.zst")) << "pkg";
    EXPECT_EQ(pacman.restore("xnote", "xnote", "1.0.0-1", "kept")[0].command.back(),
        sandbox.path("xnote-1.0.0-1-x86_64.pkg.tar.zst").string());
}

TEST(PackageManager, ReadsTheSizeOfEachTool)
{
    std::vector<std::string> programs;

    EXPECT_EQ(fake(xsuite::platform::PackageTool::Dnf, 0, "2048\n", programs).size("xnote"), 2048u);
    EXPECT_EQ(fake(xsuite::platform::PackageTool::Apt, 0, "2\n", programs).size("xnote"), 2048u);
}

TEST(PackageManager, MeasuresTheFilesOfPacman)
{
    const x::testkit::Sandbox sandbox;
    std::vector<std::string> programs;
    std::ofstream(sandbox.path("file")) << "1234";
    const std::string list = sandbox.path().string() + "/\n" + sandbox.path("file").string() + "\n";

    EXPECT_EQ(fake(xsuite::platform::PackageTool::Pacman, 0, list, programs).size("xnote"), 4u);
}

TEST(PackageManager, KnowsNoSizeWithoutAnAnswer)
{
    std::vector<std::string> programs;

    EXPECT_FALSE(fake(xsuite::platform::PackageTool::Dnf, 1, "not installed", programs).size("xnote").has_value());
    EXPECT_FALSE(fake(xsuite::platform::PackageTool::Dnf, 0, "many", programs).size("xnote").has_value());
    EXPECT_FALSE(fake(xsuite::platform::PackageTool::Dnf, 0, "1", programs).size("--all").has_value());
    EXPECT_FALSE(fake(xsuite::platform::PackageTool::None, 0, "1", programs).size("xnote").has_value());
}

TEST(PackageManager, HandsABundleToTheRootSideOfXsuite)
{
    const xsuite::source::Actions actions = installed_xsuite(xsuite::platform::PackageTool::Apt, true)
        .installBundle("/media/usb", "xnote", "1.2.0");

    ASSERT_EQ(actions.size(), 1u);
    EXPECT_TRUE(actions[0].root);
    EXPECT_EQ(actions[0].command,
        (std::vector<std::string>{"/usr/bin/xsuite", "root", "install", "/media/usb", "xnote", "1.2.0"}));
}

TEST(PackageManager, InstallsNoBundleWithoutATrustedXsuiteAndATool)
{
    EXPECT_TRUE(installed_xsuite(xsuite::platform::PackageTool::Dnf, false).installBundle("/media/usb", "xnote", "1.2.0").empty());
    EXPECT_TRUE(installed_xsuite(xsuite::platform::PackageTool::None, true).installBundle("/media/usb", "xnote", "1.2.0").empty());
}
