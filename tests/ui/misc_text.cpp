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
##  @file misc_text.cpp

File Description:
##  Unit tests of the texts of Miscellaneous
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/ui/misc_text.hpp"
#include "xsuite/ui/plan_text.hpp"
#include <gtest/gtest.h>
#include <optional>
#include <string>
#include <vector>

static xsuite::misc::Change hiding(void)
{
    xsuite::misc::Change change;

    change.request = {xsuite::misc::Tool::CodeMode, xsuite::misc::Operation::Hide, {"figma"}};
    change.files = {"claude.json"};
    change.plan.actions = {{{"mock", "hide", "figma"}, false, false}};
    change.lines = {"would move figma"};
    change.undo = {{{"mock", "restore", "figma"}, false, false}};
    return change;
}

static bool contains(const std::vector<std::string>& lines, const std::string& part)
{
    for (const std::string& line: lines) {
        if (line.find(part) != std::string::npos) return true;
    }
    return false;
}

/* ------------------------------- misc texts ------------------------------- */

TEST(MiscText, ReadsBackTheNamesOfTheCommandLine)
{
    for (const xsuite::misc::Tool tool: {xsuite::misc::Tool::AiUtils, xsuite::misc::Tool::Libutils, xsuite::misc::Tool::Libx,
            xsuite::misc::Tool::CodeMode})
        EXPECT_EQ(xsuite::ui::tool_of(xsuite::ui::tool_name(tool)), tool);
    for (const xsuite::misc::Operation operation: {xsuite::misc::Operation::Install, xsuite::misc::Operation::Update,
            xsuite::misc::Operation::Remove, xsuite::misc::Operation::Hide, xsuite::misc::Operation::Show,
            xsuite::misc::Operation::Undo})
        EXPECT_EQ(xsuite::ui::operation_of(xsuite::ui::operation_key(operation)), operation);
    EXPECT_EQ(xsuite::ui::tool_of("xnote"), std::nullopt);
    EXPECT_EQ(xsuite::ui::operation_of("gain"), std::nullopt);
}

TEST(MiscText, SaysNothingOfARowWithoutState)
{
    x::design::Texts texts(x::design::Language::En);

    xsuite::ui::add_misc_texts(texts);
    EXPECT_EQ(xsuite::ui::state_text(xsuite::misc::State::Info, texts), "");
    EXPECT_EQ(xsuite::ui::state_text(xsuite::misc::State::Hidden, texts), "hidden");
    EXPECT_EQ(xsuite::ui::row_label({xsuite::misc::Tool::Libx, "tool", ""}), "libx");
    EXPECT_EQ(xsuite::ui::row_label({xsuite::misc::Tool::Libx, "packages", "libx-dev"}), "libx-dev");
}

TEST(MiscText, ShowsAChangeBeforeItIsAccepted)
{
    x::design::Texts texts(x::design::Language::En);

    xsuite::ui::add_plan_texts(texts);
    xsuite::ui::add_misc_texts(texts);

    const xsuite::misc::Change change = hiding();
    const std::vector<std::string> lines = xsuite::ui::change_lines(change, x::app::Elevation::Pkexec, texts);

    EXPECT_EQ(xsuite::ui::change_title(change, texts), "Hide behind code mode: code-mode figma");
    EXPECT_TRUE(contains(lines, "claude.json"));
    EXPECT_TRUE(contains(lines, "mock hide figma"));
    EXPECT_TRUE(contains(lines, "would move figma"));
    EXPECT_TRUE(contains(lines, "Can be undone"));
    EXPECT_FALSE(xsuite::ui::needs_root(change));
}

TEST(MiscText, TellsAChangeWhichOnlyPutsFilesBack)
{
    x::design::Texts texts(x::design::Language::En);
    xsuite::misc::Change change;

    xsuite::ui::add_plan_texts(texts);
    xsuite::ui::add_misc_texts(texts);
    change.plan.actions = {};
    EXPECT_TRUE(contains(xsuite::ui::change_lines(change, std::nullopt, texts), "No command"));
    change.plan.actions = {{{"mock", "install"}, true, false}};
    EXPECT_TRUE(xsuite::ui::needs_root(change));
}
