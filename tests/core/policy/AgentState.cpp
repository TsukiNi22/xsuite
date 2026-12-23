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
##  @file AgentState.cpp

File Description:
##  Unit tests of what the agent remembers
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/core/policy/AgentState.hpp"
#include <x/testkit/Sandbox.hpp>
#include <x/app/paths/files.hpp>
#include <gtest/gtest.h>
#include <chrono>
#include <string>

/* ------------------------------- AgentState ------------------------------- */

class AgentStateTest: public ::testing::Test {
    protected:
        x::testkit::Sandbox _sandbox;
        xsuite::policy::AgentState _state{_sandbox.path("agent.json")};
};

TEST_F(AgentStateTest, KnowsNothingAtFirst)
{
    const xsuite::policy::Memory memory = this->_state.get("xnote");

    EXPECT_FALSE(memory.run.has_value());
    EXPECT_TRUE(memory.notified.empty());
    EXPECT_TRUE(memory.failed.empty());
}

TEST_F(AgentStateTest, KeepsAndForgetsAnApplication)
{
    const std::chrono::local_seconds run{std::chrono::seconds{1000}};

    this->_state.set("xnote", {run, "1.2.0", "1.1.0"});
    this->_state.set("xdesk", {std::nullopt, "2.0.0", ""});

    const xsuite::policy::Memory memory = this->_state.get("xnote");

    ASSERT_TRUE(memory.run.has_value());
    EXPECT_TRUE(*memory.run == run);
    EXPECT_EQ(memory.notified, "1.2.0");
    EXPECT_EQ(memory.failed, "1.1.0");
    this->_state.forget("xnote");
    EXPECT_TRUE(this->_state.get("xnote").notified.empty());
    EXPECT_EQ(this->_state.get("xdesk").notified, "2.0.0");
}

TEST_F(AgentStateTest, KeepsAnInvalidFile)
{
    x::app::write_file(this->_sandbox.path("agent.json"), "{broken");

    EXPECT_THROW((void)this->_state.get("xnote"), utils::exception::ErrorException);
    EXPECT_THROW(this->_state.set("xnote", {}), utils::exception::ErrorException);
}
