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
##  @file runtime_text.cpp

File Description:
##  Unit tests of the words of what runs
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/ui/runtime_text.hpp"
#include "tools/samples.hpp"
#include <gtest/gtest.h>
#include <string>
#include <vector>

static x::design::Texts texts_of(const x::design::Language language)
{
    x::design::Texts texts(language);

    xsuite::ui::add_runtime_texts(texts);
    return texts;
}

static xsuite::status::AppView installed_view(void)
{
    xsuite::status::AppView view;

    view.entry = tests::tools::make_entry("xnote");
    view.installed = {"1.2.0", "xnote"};
    return view;
}

/* ------------------------------- size_text ------------------------------- */

TEST(RuntimeText, WritesSizes)
{
    EXPECT_EQ(xsuite::ui::size_text(0), "0 B");
    EXPECT_EQ(xsuite::ui::size_text(1023), "1023 B");
    EXPECT_EQ(xsuite::ui::size_text(1536), "1.5 KiB");
    EXPECT_EQ(xsuite::ui::size_text(3ull * 1024 * 1024 * 1024), "3.0 GiB");
}

/* ------------------------------- runtime_lines ------------------------------- */

TEST(RuntimeText, ListsWhatRunsAndItsProblems)
{
    xsuite::status::Runtime runtime;
    runtime.running = true;
    runtime.service = x::suite::ServiceState::Active;
    runtime.failed = true;
    runtime.size = 2048;
    runtime.issues = {{xsuite::status::IssueKind::ServiceFailed, "xnote"}};

    EXPECT_EQ(xsuite::ui::runtime_lines(installed_view(), runtime, texts_of(x::design::Language::En)),
        (std::vector<std::string>{"Running: yes", "Service: failed", "Disk size: 2.0 KiB", "Errors:",
            "  the service xnote failed"}));
}

TEST(RuntimeText, SaysNothingOfAnApplicationNotInstalled)
{
    xsuite::status::AppView view = installed_view();
    view.installed.reset();

    EXPECT_TRUE(xsuite::ui::runtime_lines(view, {}, texts_of(x::design::Language::En)).empty());
}

TEST(RuntimeText, SpeaksFrench)
{
    const std::vector<std::string> lines = xsuite::ui::runtime_lines(installed_view(), {}, texts_of(x::design::Language::Fr));

    ASSERT_FALSE(lines.empty());
    EXPECT_EQ(lines.front(), "En cours: non");
}

/* ------------------------------- runtime_json ------------------------------- */

TEST(RuntimeText, GivesTheMachinesTheSameFacts)
{
    xsuite::status::Runtime runtime;
    runtime.issues = {{xsuite::status::IssueKind::Journal, "no display"}};

    const x::app::Value value = xsuite::ui::runtime_json(runtime);

    EXPECT_EQ(value["service"], "none");
    EXPECT_FALSE(value["running"].get<bool>());
    EXPECT_EQ(value["issues"][0]["detail"], "no display");
    EXPECT_FALSE(value.contains("size"));
}
