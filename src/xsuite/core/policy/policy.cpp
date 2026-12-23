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
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/core/policy/policy.hpp"
#include <algorithm>
#include <charconv>
#include <optional>
#include <cstddef>
#include <chrono>
#include <string>
#include <vector>
#include <array>
#include <ctime>

static constexpr std::array<std::string_view, 5> MODES = {"manual", "notify", "scheduled", "triggered", "automatic"};
static constexpr std::array<std::string_view, 7> DAYS = {"sun", "mon", "tue", "wed", "thu", "fri", "sat"};
static constexpr std::array<std::string_view, 7> CALENDAR_DAYS = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};

// Two digits at most, within the limit
static std::optional<int> number(const std::string_view text, const int limit)
{
    int value = 0;

    if (text.empty() || text.size() > 2 || text.front() == '-') return std::nullopt;

    const std::from_chars_result result = std::from_chars(text.data(), text.data() + text.size(), value);

    if (result.ec != std::errc() || result.ptr != text.data() + text.size() || value > limit) return std::nullopt;
    return value;
}

static std::string two_digits(const int value)
{
    return (value < 10 ? "0" : "") + std::to_string(value);
}

std::string xsuite::policy::mode_name(const xsuite::policy::Mode mode) // xstyle: ignore CPP-SINGLE-STATEMENT (the table of the names stays private to this file)
{
    return std::string(MODES.at(static_cast<std::size_t>(mode)));
}

std::optional<xsuite::policy::Mode> xsuite::policy::parse_mode(const std::string_view name)
{
    const auto it = std::ranges::find(MODES, name);

    if (it == MODES.end()) return std::nullopt;
    return static_cast<xsuite::policy::Mode>(it - MODES.begin());
}

std::optional<xsuite::policy::Schedule> xsuite::policy::parse_schedule(const std::string_view text)
{
    xsuite::policy::Schedule schedule;
    std::string_view time = text;
    const std::size_t space = text.find(' ');

    if (space != std::string_view::npos) {
        const auto it = std::ranges::find(DAYS, text.substr(0, space));

        if (it == DAYS.end()) return std::nullopt;
        schedule.day = static_cast<int>(it - DAYS.begin());
        time = text.substr(space + 1);
    }

    const std::size_t colon = time.find(':');

    if (colon == std::string_view::npos) return std::nullopt;

    const std::optional<int> hour = number(time.substr(0, colon), 23);
    const std::optional<int> minute = number(time.substr(colon + 1), 59);

    if (!hour || !minute) return std::nullopt;
    schedule.hour = *hour;
    schedule.minute = *minute;
    return schedule;
}

std::string xsuite::policy::schedule_text(const xsuite::policy::Schedule& schedule)
{
    const std::string day = schedule.day < 0 ? "" : std::string(DAYS.at(static_cast<std::size_t>(schedule.day))) + " ";

    return day + two_digits(schedule.hour) + ":" + two_digits(schedule.minute);
}

std::string xsuite::policy::policy_text(const xsuite::policy::Policy& policy)
{
    if (policy.mode != xsuite::policy::Mode::Scheduled) return xsuite::policy::mode_name(policy.mode);
    return xsuite::policy::mode_name(policy.mode) + " " + xsuite::policy::schedule_text(policy.at);
}

std::optional<xsuite::policy::Policy> xsuite::policy::parse_policy(const std::string_view text,
    const xsuite::policy::Policy& kept)
{
    const std::size_t space = text.find(' ');
    const std::optional<xsuite::policy::Mode> mode = xsuite::policy::parse_mode(text.substr(0, space));
    xsuite::policy::Policy policy = kept;

    if (!mode) return std::nullopt;
    policy.mode = *mode;
    if (space == std::string_view::npos) return policy;

    const std::optional<xsuite::policy::Schedule> at = xsuite::policy::parse_schedule(text.substr(space + 1));

    if (!at || policy.mode != xsuite::policy::Mode::Scheduled) return std::nullopt;
    policy.at = *at;
    return policy;
}

// std::localtime: the time zone database of the standard library isn't there on every system
std::chrono::local_seconds xsuite::policy::local_now(void)
{
    const std::time_t now = std::time(nullptr);
    const std::tm* const local = std::localtime(&now);

    if (local == nullptr) return std::chrono::local_seconds{std::chrono::seconds{now}};

    const std::chrono::local_days day{std::chrono::year{local->tm_year + 1900} / (local->tm_mon + 1) / local->tm_mday};

    return day + std::chrono::hours{local->tm_hour} + std::chrono::minutes{local->tm_min} + std::chrono::seconds{local->tm_sec};
}

std::chrono::local_seconds xsuite::policy::last_occurrence(const xsuite::policy::Schedule& schedule,
    const std::chrono::local_seconds now)
{
    const std::chrono::local_days today = std::chrono::floor<std::chrono::days>(now);
    const std::chrono::seconds time = std::chrono::hours{schedule.hour} + std::chrono::minutes{schedule.minute};

    // Today, then the days before: a week always holds the chosen day
    for (std::chrono::local_days day = today; day >= today - std::chrono::days{7}; day -= std::chrono::days{1}) {
        const int weekday = static_cast<int>(std::chrono::weekday{day}.c_encoding());

        if ((schedule.day < 0 || schedule.day == weekday) && day + time <= now) return day + time;
    }
    return today - std::chrono::days{7} + time;
}

xsuite::policy::Timing xsuite::policy::needed_timing(const std::vector<xsuite::policy::Policy>& policies, const int check_hours)
{
    xsuite::policy::Timing timing;

    for (const xsuite::policy::Policy& policy: policies) {
        if (policy.mode == xsuite::policy::Mode::Automatic) timing.watch = true;
        if (policy.mode == xsuite::policy::Mode::Notify || policy.mode == xsuite::policy::Mode::Triggered)
            timing.hours = std::max(check_hours, 1);
        if (policy.mode != xsuite::policy::Mode::Scheduled) continue;

        const std::string day = policy.at.day < 0 ? "" : std::string(CALENDAR_DAYS.at(static_cast<std::size_t>(policy.at.day))) + " ";
        const std::string line = day + "*-*-* " + two_digits(policy.at.hour) + ":" + two_digits(policy.at.minute) + ":00";

        if (std::ranges::find(timing.calendar, line) == timing.calendar.end()) timing.calendar.push_back(line);
    }
    std::ranges::sort(timing.calendar);
    return timing;
}
