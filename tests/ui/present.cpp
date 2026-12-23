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
##  @file present.cpp

File Description:
##  Unit tests of the lines shown by every interface
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/core/status/installed.hpp"
#include "xsuite/ui/present.hpp"
#include "tools/samples.hpp"
#include <gtest/gtest.h>
#include <algorithm>
#include <optional>
#include <string>
#include <vector>

static xsuite::status::AppView view_of(const std::optional<xsuite::status::Installed>& installed)
{
    xsuite::catalog::Entry entry = tests::tools::make_entry("xnote");

    entry.releases.push_back({"1.1.0", "v1.1.0", "2025-12-01T00:00:00Z", "older notes", false, true, {}});
    return xsuite::status::make_view(entry, std::nullopt, installed);
}

static bool has_line(const std::vector<std::string>& lines, const std::string& line)
{
    return std::ranges::find(lines, line) != lines.end();
}

/* ------------------------------- present ------------------------------- */

TEST(Present, ShowsTheUpdateOfAVersion)
{
    EXPECT_EQ(xsuite::ui::version_text(view_of(std::nullopt)), "1.2.0");
    EXPECT_EQ(xsuite::ui::version_text(view_of(xsuite::status::Installed{"1.1.0", "xnote"})), "1.1.0 -> 1.2.0");
    EXPECT_EQ(xsuite::ui::installed_text(view_of(std::nullopt)), "-");
}

TEST(Present, GivesTheNotesNewerThanTheInstalledOne)
{
    x::design::Texts texts(x::design::Language::En);
    xsuite::ui::add_texts(texts);

    const std::vector<std::string> lines =
        xsuite::ui::changelog_lines(view_of(xsuite::status::Installed{"1.0.0", "xnote"}), texts);

    EXPECT_TRUE(has_line(lines, "1.2.0 (2026-01-02)"));
    EXPECT_TRUE(has_line(lines, "older notes"));
}

TEST(Present, GivesTheLatestNotesWhenUpToDate)
{
    x::design::Texts texts(x::design::Language::En);
    xsuite::ui::add_texts(texts);

    const std::vector<std::string> lines =
        xsuite::ui::changelog_lines(view_of(xsuite::status::Installed{"1.2.0", "xnote"}), texts);

    EXPECT_TRUE(has_line(lines, "1.2.0 (2026-01-02)"));
    EXPECT_FALSE(has_line(lines, "older notes"));
}

TEST(Present, WritesAViewAsJson)
{
    const x::app::Value value = xsuite::ui::view_json(view_of(std::nullopt));

    EXPECT_EQ(value.at("name"), "xnote");
    EXPECT_EQ(value.at("state"), "not-installed");
    EXPECT_EQ(value.at("buildable"), true);
    EXPECT_FALSE(value.contains("installed"));
}
