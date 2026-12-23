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
##  @file Settings.cpp

File Description:
##  Unit tests of the settings file
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsuite/core/settings/Settings.hpp"
#include "xsuite/core/policy/policy.hpp"
#include <x/testkit/Sandbox.hpp>
#include <x/app/paths/files.hpp>
#include <gtest/gtest.h>
#include <string>

static constexpr const char* KEY = "-----BEGIN PUBLIC KEY-----\nAAAA\n-----END PUBLIC KEY-----\n";

class SettingsTest: public ::testing::Test {
    protected:
        x::testkit::Sandbox _sandbox;

        xsuite::settings::Settings makeSettings(void) {return xsuite::settings::Settings(this->_sandbox.path("settings.toml"));};
};

/* ------------------------------- Settings ------------------------------- */

TEST_F(SettingsTest, HasDefaultsWithoutAFile)
{
    xsuite::settings::Settings settings = this->makeSettings();

    EXPECT_FALSE(settings.load().has_value());
    EXPECT_EQ(settings.language(), "auto");
    EXPECT_EQ(settings.theme(), "auto");
    EXPECT_EQ(settings.refreshHours(), 6);
    EXPECT_FALSE(settings.channel("xnote").has_value());
    EXPECT_TRUE(settings.sources().empty());
}

TEST_F(SettingsTest, KeepsWhatIsSaved)
{
    xsuite::settings::Settings settings = this->makeSettings();

    settings.setChannel("xnote", xsuite::catalog::Channel::Pre);
    settings.addSource({"mine", "https://releases.test/catalog.json", KEY});
    settings.save();

    xsuite::settings::Settings again = this->makeSettings();
    EXPECT_FALSE(again.load().has_value());
    EXPECT_EQ(again.channel("xnote"), xsuite::catalog::Channel::Pre);
    ASSERT_EQ(again.sources().size(), 1u);
    EXPECT_EQ(again.sources().front().name, "mine");
    EXPECT_TRUE(again.removeSource("mine"));
    EXPECT_FALSE(again.removeSource("mine"));
    EXPECT_TRUE(again.sources().empty());
}

TEST_F(SettingsTest, RefusesAnUnsafeSource)
{
    xsuite::settings::Settings settings = this->makeSettings();

    EXPECT_THROW(settings.addSource({"mine", "http://releases.test/catalog.json", KEY}), utils::exception::ErrorException);
    EXPECT_THROW(settings.addSource({"../mine", "https://releases.test/catalog.json", KEY}), utils::exception::ErrorException);
    EXPECT_THROW(settings.addSource({"mine", "https://releases.test/catalog.json", "not a key"}), utils::exception::ErrorException);
    EXPECT_TRUE(settings.sources().empty());
}

TEST_F(SettingsTest, ReportsAnInvalidFile)
{
    x::app::write_file(this->_sandbox.path("settings.toml"), "[general\n");

    xsuite::settings::Settings settings = this->makeSettings();
    EXPECT_TRUE(settings.load().has_value());
    EXPECT_EQ(settings.theme(), "auto");
}

TEST_F(SettingsTest, KeepsThePolicyOfAnApplication)
{
    xsuite::settings::Settings settings = this->makeSettings();

    EXPECT_TRUE(settings.policy("xnote").mode == xsuite::policy::Mode::Manual);
    settings.setPolicy("xnote", {xsuite::policy::Mode::Scheduled, {1, 4, 30}});
    settings.save();

    xsuite::settings::Settings again = this->makeSettings();
    EXPECT_FALSE(again.load().has_value());
    EXPECT_EQ(xsuite::policy::policy_text(again.policy("xnote")), "scheduled mon 04:30");
}

TEST_F(SettingsTest, TakesAnUnknownPolicyAsManual)
{
    x::app::write_file(this->_sandbox.path("settings.toml"), "[apps.xnote]\npolicy = \"often\"\nat = \"99:00\"\n");

    xsuite::settings::Settings settings = this->makeSettings();
    EXPECT_FALSE(settings.load().has_value());
    EXPECT_TRUE(settings.policy("xnote").mode == xsuite::policy::Mode::Manual);
    EXPECT_EQ(settings.policy("xnote").at.hour, 4);
}

TEST_F(SettingsTest, KeepsTheFolderOfTheBundle)
{
    xsuite::settings::Settings settings = this->makeSettings();

    EXPECT_EQ(settings.bundle(), "");
    EXPECT_FALSE(settings.removeBundle());
    settings.setBundle("/media/usb/bundle");
    settings.save();

    xsuite::settings::Settings again = this->makeSettings();
    EXPECT_FALSE(again.load().has_value());
    EXPECT_EQ(again.bundle(), "/media/usb/bundle");
    EXPECT_TRUE(again.removeBundle());
}
