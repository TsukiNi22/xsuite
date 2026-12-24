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
##  @file draw.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/ui/runtime_text.hpp"
#include "xsuite/ui/tty/TtyApp.hpp"
#include "xsuite/ui/misc_text.hpp"
#include "xsuite/ui/present.hpp"
#include <x/term/tui/widget/frame.hpp>
#include <x/term/text/layout.hpp>
#include <algorithm>
#include <string>
#include <vector>

static x::term::Border border_of(const x::term::Capabilities& capabilities)
{
    return capabilities.unicode ? x::term::Border::Rounded : x::term::Border::Ascii;
}

// A line of a tool in the list: the tool, then what it holds under it
static std::string list_label(const xsuite::misc::Row& row)
{
    if (row.group == "history") return "  " + xsuite::ui::tool_name(row.tool) + ": " + row.detail;
    return row.name.empty() ? xsuite::ui::tool_name(row.tool) : "  " + row.name;
}

std::optional<x::term::Point> xsuite::tty::TtyApp::draw(x::term::Grid& grid)
{
    const x::term::Size size = grid.size();
    const x::term::Rect body = {0, 1, size.cols, std::max(size.rows - 3, 0)};
    const std::array<std::string, 2> tabs = {this->_texts.get("tab.apps"), this->_texts.get("misc.title")};

    this->_hits.clear();
    grid.fill({0, 0, size.cols, size.rows}, this->_theme.style());
    x::term::draw_tabs(grid, {0, 0, size.cols, 1}, tabs, this->_tab, this->_theme, &this->_hits,
        [this](const std::size_t tab) {this->selectTab_(tab);});

    // Side by side on a wide terminal, one above the other else
    if (size.cols >= xsuite::tty::TtyApp::WIDE) {
        const int width = std::min(size.cols * 45 / 100, 56);
        this->drawList_(grid, {body.x, body.y, width, body.h});
        this->drawDetails_(grid, {width, body.y, size.cols - width, body.h});
    } else {
        const int height = body.h / 2;
        this->drawList_(grid, {body.x, body.y, body.w, height});
        this->drawDetails_(grid, {body.x, body.y + height, body.w, body.h - height});
    }
    this->drawMessage_(grid, {1, size.rows - 2, size.cols - 2, 1});
    this->drawHints_(grid, {0, size.rows - 1, size.cols, 1});

    if (this->_dialog) return this->_dialog->draw(grid, this->_theme, this->_texts);
    return std::nullopt;
}

void xsuite::tty::TtyApp::drawList_(x::term::Grid& grid, const x::term::Rect& area)
{
    const std::string title = this->_texts.get(this->_tab == 0 ? "tab.apps" : "misc.title");
    const x::term::Rect inside = x::term::draw_frame(grid, area, title, this->_theme, border_of(this->_capabilities),
        std::to_string(this->count_()));

    if (this->count_() == 0) {
        (void)x::term::draw_message(grid, inside, this->_texts.get("list.empty"), x::term::Tone::Muted, this->_theme);
        return;
    }
    this->_lists[this->_tab].draw(grid, inside, [this](const std::size_t i) {
        if (i < this->_shown.size()) {
            const xsuite::status::AppView& view = this->_views[this->_shown[i]];
            return x::term::ListRow{view.entry.manifest.name, xsuite::ui::version_text(view), xsuite::ui::state_tone(view.state)};
        }

        const xsuite::misc::Row& row = this->_misc->rows[i - this->_shown.size()];

        return x::term::ListRow{list_label(row), xsuite::ui::state_text(row.state, this->_texts),
            xsuite::ui::state_tone(row.state)};
    }, this->_theme);
}

std::vector<std::string> xsuite::tty::TtyApp::details_(void) const
{
    std::vector<std::string> lines;

    if (const xsuite::status::AppView* view = this->selected(); view != nullptr) {
        const std::string& name = view->entry.manifest.name;

        lines = xsuite::ui::detail_lines(*view, this->_texts);
        // After the summary and its empty line: the end may not fit
        if (const auto it = this->_runtimes.find(name); it != this->_runtimes.end()) {
            const std::vector<std::string> running = xsuite::ui::runtime_lines(*view, it->second, this->_texts);
            lines.insert(lines.begin() + 2, running.begin(), running.end());
        }
        if (const auto it = this->_policies.find(name); it != this->_policies.end())
            lines.insert(lines.begin() + 2, this->_texts.get("policy.current", {{"value", it->second}}));
    } else if (const xsuite::misc::Row* row = this->selectedRow(); row != nullptr) {
        lines = {xsuite::ui::tool_name(row->tool) + " - " + xsuite::ui::group_title(row->group, this->_texts), row->detail, ""};
        for (const xsuite::misc::Operation operation: row->operations)
            lines.push_back(this->_texts.get("misc.op." + xsuite::ui::operation_key(operation)));
        for (const std::string& note: xsuite::ui::note_lines(this->_misc->notes, this->_texts))
            lines.push_back(note);
    }
    return lines;
}

void xsuite::tty::TtyApp::drawDetails_(x::term::Grid& grid, const x::term::Rect& area) const
{
    const xsuite::status::AppView* view = this->selected();
    const xsuite::misc::Row* tool = this->selectedRow();
    std::string title;
    std::string note;

    if (view != nullptr) {
        title = view->entry.manifest.name;
        note = xsuite::ui::state_text(*view, this->_texts);
    } else if (tool != nullptr) {
        title = xsuite::ui::row_label(*tool);
        note = xsuite::ui::state_text(tool->state, this->_texts);
    }

    const x::term::Rect inside = x::term::draw_frame(grid, area, title, this->_theme, border_of(this->_capabilities), note);
    int row = inside.y;

    if (inside.empty()) return;
    for (const std::string& line: this->details_()) {
        for (const std::string& part: x::term::wrap_text(line, inside.w)) {
            if (row >= inside.y + inside.h) return;
            (void)grid.text(inside.x, row++, part, this->_theme.style(), inside.w);
        }
        if (line.empty()) ++row;
    }
}

void xsuite::tty::TtyApp::drawMessage_(x::term::Grid& grid, const x::term::Rect& row) const
{
    x::term::Tone tone = x::term::Tone::Muted;
    std::string message;
    const std::size_t outdated = static_cast<std::size_t>(std::count_if(this->_views.begin(), this->_views.end(),
        [](const xsuite::status::AppView& view) {return view.state == xsuite::status::State::Outdated;}));

    if (this->_refreshing) message = this->_texts.get("message.refreshing");
    else if (this->_tab == 1 && this->_miscStale) message = this->_texts.get("misc.loading");
    else if (this->_tab == 1 && this->_misc && !this->_misc->notes.empty()) {
        message = xsuite::ui::note_lines(this->_misc->notes, this->_texts).front();
        tone = x::term::Tone::Warn;
    } else if (!this->_problems.empty()) {
        message = this->_problems.front();
        tone = x::term::Tone::Warn;
    } else if (outdated > 0) {
        message = this->_texts.get("message.outdated", {{"n", std::to_string(outdated)}});
        tone = x::term::Tone::Warn;
    } else if (!this->_views.empty()) message = this->_texts.get("message.up-to-date");
    (void)grid.text(row.x, row.y, x::term::fit_text(message, row.w), this->_theme.style(tone), row.w);
}

void xsuite::tty::TtyApp::drawHints_(x::term::Grid& grid, const x::term::Rect& row)
{
    std::vector<x::term::Hint> hints = {
        {"tab", this->_texts.get("hint.tabs"), [this](void) {this->selectTab_(1 - this->_tab);}},
        {"enter", this->_texts.get("hint.changelog"), [this](void) {this->openChangelog_();}},
        {"i", this->_texts.get("hint.install"), {}},
        {"u", this->_texts.get("hint.update"), {}},
        {"d", this->_texts.get("hint.remove"), {}},
        {"l", this->_texts.get("hint.launch"), {}},
        {"r", this->_texts.get("hint.refresh"), {}},
        {"t", this->_texts.get("hint.theme"), [this](void) {this->toggleTheme_();}},
        {"?", this->_texts.get("hint.help"), [this](void) {this->openHelp_();}},
        {"q", this->_texts.get("hint.quit"), {}},
    };

    // The tools have their own keys, after "remove"
    if (this->_tab == 1)
        hints.insert(hints.begin() + 5, {{"h/s", this->_texts.get("hint.hide"), {}}, {"z", this->_texts.get("hint.undo"), {}}});
    x::term::draw_hints(grid, row, hints, this->_theme, &this->_hits);
}
