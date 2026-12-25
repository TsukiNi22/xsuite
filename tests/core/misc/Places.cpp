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
##  @file Places.cpp

File Description:
##  Unit tests of the folders of the tools
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/core/misc/Places.hpp"
#include "tools/MockPrograms.hpp"
#include <x/testkit/Sandbox.hpp>
#include <gtest/gtest.h>
#include <system_error>
#include <filesystem>
#include <optional>
#include <string>

class PlacesTest: public ::testing::Test {
    protected:
        x::testkit::Sandbox _sandbox;
        std::filesystem::path _home = _sandbox.path("home");

        // A folder with what makes it a clone of ai-utils
        std::filesystem::path makeClone(const std::string& name)
        {
            const std::filesystem::path clone = this->_sandbox.path(name);

            tests::tools::put(clone / "setup.sh", "#!/bin/bash\n");
            (void)std::filesystem::create_directories(clone / "skills" / "cpp" / "cpp-style");
            return clone;
        }

        xsuite::misc::Places places(const std::filesystem::path& chosen = {}) const
            {return xsuite::misc::read_places(tests::tools::environment(), this->_home, this->_sandbox.path("data"), chosen);};
};

/* ------------------------------- Places ------------------------------- */

TEST_F(PlacesTest, EverythingIsUnderTheHomeByDefault)
{
    const xsuite::misc::Places places = this->places();

    EXPECT_EQ(places.claude, this->_home / ".claude");
    EXPECT_EQ(places.claudeJson, this->_home / ".claude.json");
    EXPECT_EQ(places.desktop, this->_home / ".config" / "Claude" / "claude_desktop_config.json");
    EXPECT_EQ(places.codeMode, this->_home / ".local" / "share" / "codemode");
    EXPECT_EQ(places.skills, this->_home / ".local" / "share" / "tsukini-skills");
}

TEST_F(PlacesTest, TheVariablesOfTheToolsWin)
{
    const xsuite::misc::Places places = xsuite::misc::read_places(tests::tools::environment({{"CLAUDE_CONFIG_DIR", "/claude"},
        {"CODEMODE_HOME", "/mode"}, {"SKILLS_HOME", "/skills"}, {"XDG_CONFIG_HOME", "/config"}}), this->_home, this->_sandbox.path("data"));

    EXPECT_EQ(places.claude, "/claude");
    EXPECT_EQ(places.claudeJson, "/claude/.claude.json");
    EXPECT_EQ(places.desktop, "/config/Claude/claude_desktop_config.json");
    EXPECT_EQ(places.codeMode, "/mode");
    EXPECT_EQ(places.skills, "/skills");
}

/* ------------------------------- ai_utils_folder ------------------------------- */

TEST_F(PlacesTest, FindsTheChosenCloneOrNothing)
{
    const std::filesystem::path clone = this->makeClone("mine");

    EXPECT_EQ(xsuite::misc::ai_utils_folder(this->places(clone)), std::optional(clone));
    EXPECT_FALSE(xsuite::misc::ai_utils_folder(this->places(this->_sandbox.path("other"))).has_value());
}

TEST_F(PlacesTest, FindsTheCloneTheSkillsLinkTo)
{
    const std::filesystem::path clone = this->makeClone("work");

    EXPECT_FALSE(xsuite::misc::ai_utils_folder(this->places()).has_value());
    (void)std::filesystem::create_directories(this->_home / ".claude" / "skills");
    std::error_code error;
    std::filesystem::create_directory_symlink(clone / "skills" / "cpp" / "cpp-style", this->_home / ".claude" / "skills" / "cpp-style", error);
    #ifdef _WIN32
        if (error) GTEST_SKIP() << "no symbolic link can be made here: " << error.message();
    #endif
    ASSERT_FALSE(error) << error.message();
    EXPECT_EQ(xsuite::misc::ai_utils_folder(this->places()), std::optional(clone));
}
