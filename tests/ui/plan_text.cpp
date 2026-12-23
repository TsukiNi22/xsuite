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
##  @file plan_text.cpp

File Description:
##  Unit tests of a plan in words
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/ui/plan_text.hpp"
#include <gtest/gtest.h>
#include <optional>
#include <string>
#include <vector>

static x::design::Texts texts_of(const x::design::Language language)
{
    x::design::Texts texts(language);

    xsuite::ui::add_plan_texts(texts);
    return texts;
}

/* ------------------------------- plan_text ------------------------------- */

TEST(PlanText, NamesTheChange)
{
    xsuite::install::Plan plan;

    plan.operation = xsuite::install::Operation::Update;
    plan.app = "xnote";
    plan.from = "1.0.0";
    plan.to = "1.2.0";
    plan.package = "xnote";
    EXPECT_EQ(xsuite::ui::plan_title(plan, texts_of(x::design::Language::En)), "Update xnote: 1.0.0 -> 1.2.0 (xnote)");
    plan.operation = xsuite::install::Operation::Remove;
    plan.to = "";
    plan.package = "";
    EXPECT_EQ(xsuite::ui::plan_title(plan, texts_of(x::design::Language::En)), "Remove xnote: 1.0.0");
}

TEST(PlanText, ShowsTheCommandsAndTheNotes)
{
    xsuite::install::Plan plan;

    plan.actions = {{{"xsuite-test-absent", "install"}, true, false}, {{"git", "fetch"}, false, true}};
    plan.notes = {{"note.service", "xnoted"}};
    const std::vector<std::string> lines = xsuite::ui::plan_lines(plan, std::nullopt, texts_of(x::design::Language::En));

    ASSERT_EQ(lines.size(), 4u);
    EXPECT_EQ(lines[1], "  sudo xsuite-test-absent install");
    EXPECT_EQ(lines[2], "  git fetch (may fail)");
    EXPECT_NE(lines[3].find("xnoted"), std::string::npos);
}

TEST(PlanText, TellsWhenNothingRuns)
{
    const xsuite::install::Plan plan;

    EXPECT_EQ(xsuite::ui::plan_lines(plan, std::nullopt, texts_of(x::design::Language::En)).size(), 1u);
}
