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
##  @file secrets.cpp

File Description:
##  Unit tests of the values kept out of the output
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/core/misc/secrets.hpp"
#include "xsuite/core/misc/Places.hpp"
#include "tools/MockPrograms.hpp"
#include <x/testkit/Sandbox.hpp>
#include <gtest/gtest.h>
#include <string_view>
#include <algorithm>
#include <string>
#include <vector>

static constexpr const char* HIDDEN = "(line not shown: it may hold a secret)";

/* ------------------------------- Secrets ------------------------------- */

TEST(Secrets, GathersTheValuesOfEveryServer)
{
    x::testkit::Sandbox sandbox;
    const xsuite::misc::Places places = xsuite::misc::read_places(tests::tools::environment(), sandbox.path("home"), sandbox.path("data"));

    tests::tools::put(places.claudeJson, R"({"mcpServers": {"files": {"command": "npx", "env": {"TOKEN": "sk-secret-123456"}}},
        "projects": {"/p": {"mcpServers": {"web": {"headers": {"Authorization": "Bearer abcdef"}}}}}})");
    tests::tools::put(places.codeMode / "servers.json",
        R"({"old": {"origin": "claude-code user", "config": {"env": {"KEY": "hidden-key-999"}}}})");
    const std::vector<std::string> secrets = xsuite::misc::mcp_secrets(places);

    for (const std::string value: {"sk-secret-123456", "Bearer abcdef", "hidden-key-999"})
        EXPECT_NE(std::find(secrets.begin(), secrets.end(), value), secrets.end()) << value;
    // Too short to be one
    EXPECT_EQ(std::find(secrets.begin(), secrets.end(), "npx"), secrets.end());
}

TEST(Secrets, NeverLeaveALine)
{
    const std::vector<std::string> secrets = {"sk-secret-123456"};

    EXPECT_EQ(xsuite::misc::scrubbed("token sk-secret-123456 ok", secrets), "token *** ok");
    EXPECT_EQ(xsuite::misc::scrubbed("sk-secret-123456sk-secret-123456", secrets), "******");
    EXPECT_EQ(xsuite::misc::scrubbed(R"(config: {"env": "cut)", secrets), HIDDEN);
}

TEST(Secrets, AreTakenOutOfWhatAnActionSays)
{
    std::vector<std::string> shown;
    const xsuite::install::Executor talking = [](const xsuite::source::Action&, const x::app::OutputLine& line) {
        x::app::PrivilegedResult result;

        line("moving sk-secret-123456");
        result.code = 0;
        result.output = "a sk-secret-123456\nb";
        return result;
    };
    const x::app::PrivilegedResult result = xsuite::misc::scrubbing(talking, {"sk-secret-123456"})(
        {{"program"}}, [&shown](const std::string_view text) {shown.emplace_back(text);});

    EXPECT_EQ(shown, (std::vector<std::string>{"moving ***"}));
    EXPECT_EQ(result.output, "a ***\nb\n");
}
