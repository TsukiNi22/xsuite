/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 24/12/2026 by @author TsukiNi

File Name:
##  @file setup.cpp

File Description:
##  Unit tests of the applications installed by their Windows setup
\**************************************************************/

#define WIN32_LEAN_AND_MEAN // xstyle: ignore CPP-INCLUDE-ORDER (Windows headers before libutils: _unused clash)
#include <windows.h>
#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/platform/windows/runtime.hpp"
#include "xsuite/platform/windows/setup.hpp"
#include <x/testkit/Sandbox.hpp>
#include <x/app/paths/files.hpp>
#include <gtest/gtest.h>
#include <filesystem>
#include <optional>
#include <string>

static void write_value(const HKEY key, const wchar_t* name, const std::wstring& text)
{
    (void)::RegSetValueExW(key, name, 0, REG_SZ, reinterpret_cast<const BYTE*>(text.c_str()),
        static_cast<DWORD>((text.size() + 1) * sizeof(wchar_t)));
}

// An application of this run only: its key of the user is removed after the test, its menu is in the sandbox
class SetupTest: public ::testing::Test {
    protected:
        x::testkit::Sandbox _sandbox;
        const std::string _name = "xsuite-test-" + std::to_string(::GetCurrentProcessId());
        const std::wstring _key = L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\" + std::wstring(_name.begin(), _name.end());
        const std::filesystem::path _folder = _sandbox.path("program");

        void SetUp(void) override
        {
            this->_sandbox.set("APPDATA", this->_sandbox.path("roaming").string());
        }

        void TearDown(void) override
        {
            (void)::RegDeleteKeyW(HKEY_CURRENT_USER, this->_key.c_str());
        }

        // What the setup of an application writes
        void install(void) const
        {
            HKEY key = nullptr;

            ASSERT_EQ(::RegCreateKeyExW(HKEY_CURRENT_USER, this->_key.c_str(), 0, nullptr, 0, KEY_WRITE, nullptr, &key, nullptr),
                ERROR_SUCCESS);
            write_value(key, L"DisplayVersion", L"1.2.3");
            write_value(key, L"InstallLocation", this->_folder.wstring());
            (void)::RegCloseKey(key);
        }
};

/* ------------------------------- Setup ------------------------------- */

TEST_F(SetupTest, FindsNothingWithoutASetup)
{
    EXPECT_FALSE(xsuite::platform::setup_entry(this->_name).has_value());
    EXPECT_FALSE(xsuite::platform::menu_entry(this->_name).has_value());
    EXPECT_FALSE(xsuite::platform::setup_entry("..\\Run").has_value());
    EXPECT_FALSE(xsuite::platform::menu_entry("a/b").has_value());
}

TEST_F(SetupTest, GivesTheVersionAndTheFolderOfTheSetup)
{
    x::suite::Manifest manifest;

    this->install();
    manifest.name = this->_name;

    const std::optional<xsuite::platform::SetupEntry> entry = xsuite::platform::setup_entry(this->_name);

    ASSERT_TRUE(entry.has_value());
    EXPECT_EQ(entry->version, "1.2.3");
    EXPECT_EQ(entry->folder, this->_folder);
    EXPECT_EQ(xsuite::platform::program_version()(manifest), "1.2.3");
}

TEST_F(SetupTest, StartsTheProgramOfItsFolderOrItsMenuEntry)
{
    const std::filesystem::path program = this->_folder / "tool.exe";
    const std::filesystem::path shortcut = this->_sandbox.path("roaming") / "Microsoft" / "Windows" / "Start Menu" / "Programs"
        / this->_name / (this->_name + ".lnk");
    xsuite::status::AppView view;

    view.entry.manifest.name = this->_name;
    view.installed = xsuite::status::Installed{"1.2.3", "", xsuite::catalog::Channel::Stable, xsuite::status::Origin::Program};
    this->install();
    x::app::write_file(program, "");

    EXPECT_EQ(std::filesystem::path(xsuite::platform::installed_command(view, {"tool", {}}, false).program), program);
    EXPECT_EQ(std::filesystem::path(xsuite::platform::installed_command(view, {"tool", {}}, true).program), program);

    x::app::write_file(shortcut, "");

    const xsuite::install::LaunchCommand command = xsuite::platform::installed_command(view, {"tool", {}}, true);

    EXPECT_EQ(command.program, "explorer.exe");
    ASSERT_EQ(command.arguments.size(), 1U);
    EXPECT_EQ(std::filesystem::path(command.arguments.front()), shortcut);
}
