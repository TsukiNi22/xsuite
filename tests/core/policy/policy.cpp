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
##  @file policy.cpp

File Description:
##  Unit tests of the names, times and needs of the policies
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/core/policy/policy.hpp"
#include <gtest/gtest.h>
#include <optional>
#include <chrono>
#include <string>
#include <vector>

/* ------------------------------- policy ------------------------------- */

// Wednesday 2026-12-23 at noon
static std::chrono::local_seconds noon(void)
{
    return std::chrono::local_days{std::chrono::year{2026} / 12 / 23} + std::chrono::hours{12};
}

static std::chrono::local_seconds at(const unsigned day, const int hour)
{
    return std::chrono::local_days{std::chrono::year{2026} / 12 / day} + std::chrono::hours{hour};
}

TEST(Policy, NamesEveryModeBothWays)
{
    for (const std::string name: {"manual", "notify", "scheduled", "triggered", "automatic"}) {
        const std::optional<xsuite::policy::Mode> mode = xsuite::policy::parse_mode(name);

        ASSERT_TRUE(mode.has_value()) << name;
        EXPECT_EQ(xsuite::policy::mode_name(*mode), name);
    }
    EXPECT_FALSE(xsuite::policy::parse_mode("often").has_value());
    EXPECT_FALSE(xsuite::policy::parse_mode("").has_value());
}

TEST(Policy, ReadsATimeWithOrWithoutADay)
{
    const std::optional<xsuite::policy::Schedule> weekly = xsuite::policy::parse_schedule("mon 04:30");

    ASSERT_TRUE(weekly.has_value());
    EXPECT_EQ(weekly->day, 1);
    EXPECT_EQ(weekly->hour, 4);
    EXPECT_EQ(weekly->minute, 30);
    EXPECT_EQ(xsuite::policy::schedule_text(*weekly), "mon 04:30");
    ASSERT_TRUE(xsuite::policy::parse_schedule("23:59").has_value());
    EXPECT_EQ(xsuite::policy::parse_schedule("23:59")->day, -1);
}

TEST(Policy, RefusesATimeWhichDoesNotExist)
{
    for (const char* text: {"24:00", "12:60", "12", "", "noon", "-1:00", "xyz 04:00", "004:00"})
        EXPECT_FALSE(xsuite::policy::parse_schedule(text).has_value()) << text;
}

TEST(Policy, ReadsAPolicyAndKeepsTheTimeKnown)
{
    xsuite::policy::Policy kept;

    kept.at = {1, 3, 15};

    const std::optional<xsuite::policy::Policy> scheduled = xsuite::policy::parse_policy("scheduled", kept);
    const std::optional<xsuite::policy::Policy> changed = xsuite::policy::parse_policy("scheduled fri 22:00", kept);

    ASSERT_TRUE(scheduled.has_value());
    EXPECT_EQ(xsuite::policy::policy_text(*scheduled), "scheduled mon 03:15");
    ASSERT_TRUE(changed.has_value());
    EXPECT_EQ(xsuite::policy::policy_text(*changed), "scheduled fri 22:00");
    EXPECT_EQ(xsuite::policy::policy_text(*xsuite::policy::parse_policy("notify", kept)), "notify");
    EXPECT_FALSE(xsuite::policy::parse_policy("notify 04:00", kept).has_value());
    EXPECT_FALSE(xsuite::policy::parse_policy("scheduled 25:00", kept).has_value());
    EXPECT_FALSE(xsuite::policy::parse_policy("often", kept).has_value());
}

TEST(Policy, FindsTheLastTimeOfASchedule)
{
    EXPECT_TRUE(xsuite::policy::last_occurrence({-1, 4, 0}, noon()) == at(23, 4));
    EXPECT_TRUE(xsuite::policy::last_occurrence({-1, 13, 0}, noon()) == at(22, 13));
    EXPECT_TRUE(xsuite::policy::last_occurrence({-1, 12, 0}, noon()) == noon());
    EXPECT_TRUE(xsuite::policy::last_occurrence({1, 4, 0}, noon()) == at(21, 4));
    // The chosen day is today but the time isn't there yet: a week ago
    EXPECT_TRUE(xsuite::policy::last_occurrence({3, 13, 0}, noon()) == at(16, 13));
}

TEST(Policy, AsksNothingForManualOnes)
{
    const xsuite::policy::Timing timing = xsuite::policy::needed_timing({{}, {}}, 6);

    EXPECT_EQ(timing.hours, 0);
    EXPECT_TRUE(timing.calendar.empty());
    EXPECT_FALSE(timing.watch);
}

TEST(Policy, AsksWhatThePoliciesNeed)
{
    const xsuite::policy::Policy weekly = {xsuite::policy::Mode::Scheduled, {1, 4, 30}};
    const xsuite::policy::Policy daily = {xsuite::policy::Mode::Scheduled, {-1, 2, 0}};
    const xsuite::policy::Timing timing = xsuite::policy::needed_timing(
        {weekly, daily, weekly, {xsuite::policy::Mode::Notify, {}}, {xsuite::policy::Mode::Automatic, {}}}, 0);

    EXPECT_EQ(timing.hours, 1);
    EXPECT_EQ(timing.calendar, (std::vector<std::string>{"*-*-* 02:00:00", "Mon *-*-* 04:30:00"}));
    EXPECT_TRUE(timing.watch);
    EXPECT_EQ(xsuite::policy::needed_timing({{xsuite::policy::Mode::Triggered, {}}}, 12).hours, 12);
}
