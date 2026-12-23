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
##  @file root.cpp

File Description:
##  Unit tests of the installation done with the rights of root
\**************************************************************/

#include "xsuite/core/catalog/catalog.hpp"
#include "xsuite/core/catalog/signed.hpp"
#include "xsuite/core/bundle/files.hpp"
#include "xsuite/core/install/root.hpp"
#include "tools/samples.hpp"
#include <x/testkit/suite/FakeFeed.hpp>
#include <x/testkit/Sandbox.hpp>
#include <gtest/gtest.h>
#include <system_error>
#include <filesystem>
#include <optional>
#include <fstream>
#include <cstdint>
#include <string>
#include <vector>
#include <map>

static constexpr const char* FILE_NAME = "xnote-1.2.0-1.x86_64.rpm";

// The computer of root is made of this fixture: no program runs, nothing outside the sandbox is written
class RootTest: public ::testing::Test {
    protected:
        x::testkit::Sandbox _sandbox;
        x::testkit::FakeFeed _server;
        xsuite::catalog::Catalog _catalog = tests::tools::make_catalog(3);
        std::map<std::string, std::string> _packages; // <package, version> installed
        std::vector<std::vector<std::string>> _ran; // the programs by their file name
        std::vector<std::vector<std::string>> _queried;
        std::string _repository; // version the repositories give, empty: they fail
        std::string _local = "1.2.0-1"; // version a file gives
        std::string _named; // what `rpm -qp` reads in a file
        bool _signed = true; // signature accepted by rpm

        static std::vector<std::string> named(std::vector<std::string> command)
        {
            command.front() = std::filesystem::path(command.front()).filename().string();
            return command;
        }

        static void put(const std::filesystem::path& file, const std::string& content)
        {
            (void)std::filesystem::create_directories(file.parent_path());
            std::ofstream(file, std::ios::binary) << content;
        }

        std::filesystem::path stage(void) const {return this->_sandbox.path("stage");};

        std::filesystem::path folder(void) const {return this->_sandbox.path("bundle");};

        // catalog.json and its signature, signed by the key of `signer`
        void sign_bundle(const x::testkit::FakeFeed& signer)
        {
            const std::string document = xsuite::catalog::write_catalog(this->_catalog);

            put(this->folder() / xsuite::catalog::DOCUMENT_FILE, document);
            put(this->folder() / xsuite::catalog::SIGNATURE_FILE, signer.sign(document));
        }

        // A bundle of one application and one file, gives where the file is
        std::filesystem::path bundle(const std::string& name = FILE_NAME)
        {
            const x::suite::Asset asset = tests::tools::publish_asset(this->_server, name, "the package");
            const std::filesystem::path file = this->folder() / xsuite::bundle::file_in_bundle(asset);

            this->_catalog.entries.front().releases.front().assets = {asset};
            this->sign_bundle(this->_server);
            put(file, "the package");
            return file;
        }

        xsuite::install::RootHost host(void)
        {
            xsuite::install::RootHost host;

            (void)std::filesystem::create_directories(this->stage());
            host.tools = this->_sandbox.path("tools");
            host.stage = this->stage();
            host.key = this->_server.publicKey();
            host.installed = [this](const std::string& package) {
                return this->_packages.contains(package)
                    ? std::optional<std::string>{this->_packages.at(package)} : std::nullopt;
            };
            host.query = [this](const std::string& program, const std::vector<std::string>& args) {
                x::app::CommandResult result;
                std::vector<std::string> command = {program};

                command.insert(command.end(), args.begin(), args.end());
                this->_queried.push_back(named(command));
                const bool keys = this->_queried.back().front() == "rpmkeys";

                result.code = keys && !this->_signed ? 1 : 0;
                result.output = keys ? "" : this->_named;
                return result;
            };
            host.run = [this](const xsuite::source::Action& action, const x::app::OutputLine&) {
                x::app::PrivilegedResult result;
                const std::filesystem::path last = action.command.back();
                const bool file = last.extension() == ".rpm" || last.extension() == ".deb";

                this->_ran.push_back(named(action.command));
                // A file is installed from the private folder, which is still there
                result.code = file ? !std::filesystem::exists(last) : this->_repository.empty();
                if (result.code == 0) this->_packages["xnote"] = file ? this->_local : this->_repository;
                return result;
            };
            host.copy = [](const std::filesystem::path& from, const std::filesystem::path& to, const std::uint64_t limit) {
                std::error_code error;

                if (!std::filesystem::is_regular_file(from, error) || std::filesystem::file_size(from, error) > limit) return false;
                return std::filesystem::copy_file(from, to, error) && !error;
            };
            return host;
        }

        xsuite::install::Outcome install(const std::string& app = "xnote", const std::string& version = "1.2.0") {return xsuite::install::root_bundle({this->folder(), app, version}, this->host(), {});};

        xsuite::install::Outcome restore(const std::string& current = "xnote")
        {
            return xsuite::install::root_restore({this->_sandbox.path("kept"), current, "xnote", "1.0.0-1"},
                this->host(), {});
        }

        // The copy given to the package manager is one of the private folder, removed afterwards
        void expect_private(const std::string& copy) const
        {
            EXPECT_EQ(std::filesystem::path(copy).parent_path().parent_path(), this->stage());
            EXPECT_TRUE(std::filesystem::is_empty(this->stage()));
        }
};

/* ------------------------------- root_bundle ------------------------------- */

TEST_F(RootTest, InstallsACheckedCopyOfTheFile)
{
    (void)this->bundle();
    const xsuite::install::Outcome outcome = this->install();

    EXPECT_TRUE(outcome.ok) << outcome.message;
    ASSERT_EQ(this->_ran.size(), 1u);
    ASSERT_EQ(this->_ran[0].size(), 5u);
    EXPECT_EQ((std::vector<std::string>(this->_ran[0].begin(), this->_ran[0].end() - 1)),
        (std::vector<std::string>{"dnf", "install", "-y", "--setopt=localpkg_gpgcheck=1"}));
    this->expect_private(this->_ran[0].back());
    ASSERT_EQ(this->_queried.size(), 1u);
    EXPECT_EQ(this->_queried[0], (std::vector<std::string>{"rpmkeys", "--define", "_pkgverify_level signature",
        "--checksig", this->_ran[0].back()}));
}

TEST_F(RootTest, PrefersTheRepositories)
{
    this->_catalog.entries.front().universe.stable = "1.2.0-1";
    this->_repository = "1.2.0-1.fc44";
    (void)this->bundle();

    EXPECT_TRUE(this->install().ok);
    ASSERT_EQ(this->_ran.size(), 1u);
    EXPECT_EQ(this->_ran[0], (std::vector<std::string>{"dnf", "install", "-y", "xnote"}));
    EXPECT_TRUE(this->_queried.empty());
}

TEST_F(RootTest, UpgradesFromTheRepositories)
{
    this->_catalog.entries.front().universe.stable = "1.2.0-1";
    this->_packages["xnote"] = "1.0.0-1";
    this->_repository = "1.2.0-1";
    (void)this->bundle();

    EXPECT_TRUE(this->install().ok);
    ASSERT_EQ(this->_ran.size(), 1u);
    EXPECT_EQ(this->_ran[0], (std::vector<std::string>{"dnf", "upgrade", "-y", "--refresh", "xnote"}));
}

TEST_F(RootTest, TakesTheFilesWhenTheRepositoriesFail)
{
    this->_catalog.entries.front().universe.stable = "1.2.0-1";
    (void)this->bundle();

    EXPECT_TRUE(this->install().ok);
    ASSERT_EQ(this->_ran.size(), 2u);
    EXPECT_EQ(this->_ran[1][3], "--setopt=localpkg_gpgcheck=1");
}

TEST_F(RootTest, RefusesAnUnsignedPackage)
{
    this->_signed = false;
    (void)this->bundle();
    const xsuite::install::Outcome outcome = this->install();

    EXPECT_FALSE(outcome.ok);
    EXPECT_NE(outcome.message.find("is not signed"), std::string::npos);
    EXPECT_TRUE(this->_ran.empty());
}

TEST_F(RootTest, RefusesAChangedFile)
{
    put(this->bundle(), "the trojan!"); // the same size
    const xsuite::install::Outcome outcome = this->install();

    EXPECT_FALSE(outcome.ok);
    EXPECT_NE(outcome.message.find("is not the published file"), std::string::npos);
    EXPECT_TRUE(this->_ran.empty());
}

TEST_F(RootTest, RefusesACatalogSignedByAnotherKey)
{
    const x::testkit::FakeFeed other;

    (void)this->bundle();
    this->sign_bundle(other);
    const xsuite::install::Outcome outcome = this->install();

    EXPECT_FALSE(outcome.ok);
    EXPECT_NE(outcome.message.find("not signed by xsuite"), std::string::npos);
    EXPECT_TRUE(this->_ran.empty());
}

TEST_F(RootTest, RefusesWhatTheCatalogDoesNotList)
{
    (void)this->bundle();

    EXPECT_FALSE(this->install("other").ok);
    EXPECT_FALSE(this->install("xnote", "9.9.9").ok);
    EXPECT_FALSE(this->install("--all").ok);
    EXPECT_FALSE(this->install("xnote", "1.2.0;x").ok);
    EXPECT_TRUE(this->_ran.empty());
}

TEST_F(RootTest, InstallsADebOnItsDigest)
{
    (void)this->bundle("xnote_1.2.0_amd64.deb");
    xsuite::install::RootHost host = this->host();

    host.target = xsuite::bundle::Target::Apt;
    EXPECT_TRUE(xsuite::install::root_bundle({this->folder(), "xnote", "1.2.0"}, host, {}).ok);
    ASSERT_EQ(this->_ran.size(), 1u);
    EXPECT_EQ(this->_ran[0][0], "apt-get");
    this->expect_private(this->_ran[0].back());
    EXPECT_TRUE(this->_queried.empty());
}

/* ------------------------------- root_restore ------------------------------- */

TEST_F(RootTest, GoesBackWithTheRepositoriesFirst)
{
    this->_packages["xnote"] = "1.2.0-1";
    this->_repository = "1.0.0-1";

    EXPECT_TRUE(this->restore().ok);
    ASSERT_EQ(this->_ran.size(), 1u);
    EXPECT_EQ(this->_ran[0], (std::vector<std::string>{"dnf", "downgrade", "-y", "xnote-1.0.0-1"}));
}

TEST_F(RootTest, GoesBackWithACheckedCopyOfTheKeptFile)
{
    this->_packages["xnote"] = "1.2.0-1";
    this->_local = "1.0.0-1";
    this->_named = "xnote 1.0.0-1";
    put(this->_sandbox.path("kept/xnote-1.0.0-1.x86_64.rpm"), "the old package");

    const xsuite::install::Outcome outcome = this->restore();

    EXPECT_TRUE(outcome.ok) << outcome.message;
    ASSERT_EQ(this->_ran.size(), 2u);
    EXPECT_EQ(this->_ran[1][3], "--setopt=localpkg_gpgcheck=1");
    this->expect_private(this->_ran[1].back());
    ASSERT_EQ(this->_queried.size(), 2u);
    EXPECT_EQ(this->_queried[0].front(), "rpmkeys");
}

TEST_F(RootTest, RefusesAKeptFileWhichIsNotThePackage)
{
    this->_named = "trojan 1.0.0-1";
    put(this->_sandbox.path("kept/xnote-1.0.0-1.x86_64.rpm"), "another package");

    const xsuite::install::Outcome outcome = this->restore();

    EXPECT_FALSE(outcome.ok);
    EXPECT_NE(outcome.message.find("the kept file is not"), std::string::npos);
    EXPECT_EQ(this->_ran.size(), 1u); // the repositories only
}

TEST_F(RootTest, FailsWithoutAKeptFile)
{
    EXPECT_FALSE(this->restore().ok);
    EXPECT_FALSE(this->restore("--all").ok);
    EXPECT_EQ(this->_ran.size(), 1u);
}
