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
##  @file Scheduler.cpp

File Description:
##  Unit tests of the units of the agent, without systemd
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/platform/linux/Scheduler.hpp"
#include <x/testkit/Sandbox.hpp>
#include <x/app/paths/files.hpp>
#include <gtest/gtest.h>
#include <filesystem>
#include <string>
#include <vector>

/* ------------------------------- Scheduler ------------------------------- */

// "true" and "false" stand for systemctl: nothing of the session is touched
class SchedulerTest: public ::testing::Test {
    protected:
        x::testkit::Sandbox _sandbox;

        static xsuite::platform::Scheduler scheduler(const std::string& systemctl = "true") {return xsuite::platform::Scheduler("/opt/xsuite/xsuite", systemctl);};

        // The unit (first) or the timer (last) which the policies write
        static std::string written(const xsuite::policy::Timing& timing, const bool timer)
        {
            const std::vector<std::string> files = scheduler().preview(timing);

            scheduler().apply(timing);
            return x::app::read_file(timer ? files.back() : files.front()).value_or("");
        };
};

TEST_F(SchedulerTest, ListsWhatItWrites)
{
    EXPECT_TRUE(scheduler().preview({}).empty());
    EXPECT_EQ(scheduler().preview({6, {}, false}).size(), 2u);
    EXPECT_EQ(scheduler().preview({0, {}, true}).size(), 1u);
    EXPECT_EQ(scheduler().preview({6, {}, true}).size(), 3u);
}

TEST_F(SchedulerTest, WritesTheTimerOfThePeriodAndOfTheTimes)
{
    const std::string periodic = written({6, {}, false}, true);
    const std::string chosen = written({0, {"Mon *-*-* 04:00:00"}, false}, true);

    EXPECT_NE(written({6, {}, false}, false).find("ExecStart=/opt/xsuite/xsuite agent run"), std::string::npos);
    EXPECT_NE(periodic.find("OnStartupSec=5min"), std::string::npos);
    EXPECT_NE(periodic.find("OnUnitActiveSec=6h"), std::string::npos);
    EXPECT_EQ(periodic.find("Persistent"), std::string::npos);
    EXPECT_NE(chosen.find("OnCalendar=Mon *-*-* 04:00:00"), std::string::npos);
    EXPECT_NE(chosen.find("Persistent=true"), std::string::npos);
    EXPECT_EQ(chosen.find("OnUnitActiveSec"), std::string::npos);
}

TEST_F(SchedulerTest, WritesThenRemovesEverything)
{
    const xsuite::policy::Timing timing = {6, {}, true};
    const std::vector<std::string> files = scheduler().preview(timing);

    scheduler().apply(timing);
    for (const std::string& file: files)
        EXPECT_TRUE(std::filesystem::exists(file)) << file;
    scheduler().apply({});
    for (const std::string& file: files)
        EXPECT_FALSE(std::filesystem::exists(file)) << file;
}

TEST_F(SchedulerTest, TellsWhatIsRefused)
{
    EXPECT_THROW(scheduler("false").apply({6, {}, false}), utils::exception::ErrorException);
    EXPECT_THROW(xsuite::platform::Scheduler("xsuite", "true").apply({6, {}, false}), utils::exception::ErrorException);
}
