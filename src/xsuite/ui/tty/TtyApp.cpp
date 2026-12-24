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
##  @file TtyApp.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/core/catalog/CatalogType.hpp"
#include "xsuite/ui/runtime_text.hpp"
#include "xsuite/ui/tty/TtyApp.hpp"
#include "xsuite/ui/misc_text.hpp"
#include "xsuite/ui/plan_text.hpp"
#include "xsuite/ui/present.hpp"
#include <algorithm>
#include <utility>
#include <string>
#include <vector>
#include <array>
#include <map>

// The keys of the lines of the tools
static constexpr std::array<std::pair<const char*, xsuite::misc::Operation>, 6> MISC_KEYS = {{
    {"i", xsuite::misc::Operation::Install}, {"u", xsuite::misc::Operation::Update},
    {"d", xsuite::misc::Operation::Remove}, {"h", xsuite::misc::Operation::Hide},
    {"s", xsuite::misc::Operation::Show}, {"z", xsuite::misc::Operation::Undo},
}};

static x::term::Theme make_theme(const bool light, const x::term::Capabilities& capabilities)
{
    return x::term::fit_theme(light ? x::term::light_theme() : x::term::dark_theme(), capabilities);
}

_cold static void add_tty_texts(x::design::Texts& texts)
{
    xsuite::ui::add_texts(texts);
    xsuite::ui::add_runtime_texts(texts);
    xsuite::ui::add_plan_texts(texts);
    xsuite::ui::add_misc_texts(texts);
    texts.add("tab.apps", "Applications", "Applications");
    texts.add("list.empty", "Nothing to show: press r to fetch the catalog.", "Rien à afficher : r pour récupérer le catalogue.");
    texts.add("message.refreshing", "Fetching the catalog...", "Récupération du catalogue...");
    texts.add("message.outdated", "{n} update(s) available", "{n} mise(s) à jour disponible(s)");
    texts.add("message.up-to-date", "Everything installed is up to date", "Tout ce qui est installé est à jour");
    texts.add("hint.tabs", "tabs", "onglets");
    texts.add("hint.changelog", "changelog", "changelog");
    texts.add("hint.install", "install", "installer");
    texts.add("hint.update", "update", "mettre à jour");
    texts.add("hint.remove", "remove", "supprimer");
    texts.add("hint.launch", "launch", "lancer");
    texts.add("hint.hide", "hide / show a server", "masquer / montrer un serveur");
    texts.add("hint.undo", "undo", "annuler");
    texts.add("hint.refresh", "refresh", "actualiser");
    texts.add("hint.theme", "theme", "thème");
    texts.add("hint.help", "help", "aide");
    texts.add("hint.quit", "quit", "quitter");
    texts.add("help.title", "Keys", "Touches");
    texts.add("help.move", "up, down, page, home, end: choose", "haut, bas, page, début, fin : choisir");
    texts.add("help.tabs", "tab, left, right: change of tab", "tab, gauche, droite : changer d'onglet");
    texts.add("help.changelog", "enter, c: changelog of the selected one", "entrée, c : changelog de la sélection");
    texts.add("help.install", "i: install, I: build from the sources", "i : installer, I : compiler depuis les sources");
    texts.add("help.update", "u: update, U: update everything", "u : mettre à jour, U : tout mettre à jour");
    texts.add("help.remove", "d: remove, b: back to the previous version", "d : supprimer, b : revenir à la version précédente");
    texts.add("help.channel", "p: stable releases or pre-releases", "p : versions stables ou pré-versions");
    texts.add("help.policy", "o: how the updates of the selected one happen", "o : comment la sélection est mise à jour");
    texts.add("policy.ask", "{name}: manual, notify, scheduled HH:MM, triggered, automatic",
        "{name} : manual, notify, scheduled HH:MM, triggered, automatic");
    texts.add("help.launch", "l: launch the selected one", "l : lancer la sélection");
    texts.add("help.misc", "h: hide an MCP server behind code mode, s: show it again, z: undo a change",
        "h : masquer un serveur MCP derrière code mode, s : le remontrer, z : annuler une modification");
    texts.add("help.refresh", "r, F5: fetch the catalog", "r, F5 : récupérer le catalogue");
    texts.add("help.theme", "t: dark or light theme", "t : thème sombre ou clair");
    texts.add("help.quit", "q, escape: quit", "q, échap : quitter");
    texts.add("changelog.title", "Changelog of {name}", "Changelog de {name}");
    texts.add("change.done", "Press enter to go back.", "Entrée pour revenir.");
}

_cold xsuite::tty::TtyApp::TtyApp(const x::design::Language language, const x::term::Capabilities& capabilities, const bool light)
: _texts{language}, _capabilities{capabilities}, _theme{make_theme(light, capabilities)}, _light{light}
{
    add_tty_texts(this->_texts);
}

void xsuite::tty::TtyApp::update(std::vector<xsuite::status::AppView> views, std::vector<std::string> problems,
    std::map<std::string, xsuite::status::Runtime> runtimes, std::map<std::string, std::string> policies)
{
    const std::string kept = this->selected() == nullptr ? "" : this->selected()->entry.manifest.name;

    this->_views = std::move(views);
    this->_problems = std::move(problems);
    this->_runtimes = std::move(runtimes);
    this->_policies = std::move(policies);
    this->selectTab_(this->_tab);
    for (std::size_t i = 0; i < this->_shown.size(); ++i) {
        if (this->_views[this->_shown[i]].entry.manifest.name == kept) this->_lists[this->_tab].select(i);
    }
}

const xsuite::status::AppView* xsuite::tty::TtyApp::selected(void) const
{
    const std::size_t index = this->_lists[this->_tab].selected();

    if (index >= this->_shown.size()) return nullptr;
    return &this->_views[this->_shown[index]];
}

const xsuite::misc::Row* xsuite::tty::TtyApp::selectedRow(void) const
{
    const std::size_t index = this->_lists[this->_tab].selected();

    if (this->_tab != 1 || !this->_misc || index < this->_shown.size() || index >= this->count_()) return nullptr;
    return &this->_misc->rows[index - this->_shown.size()];
}

void xsuite::tty::TtyApp::updateMisc(xsuite::misc::Overview overview)
{
    const xsuite::misc::Row* row = this->selectedRow();
    const std::optional<xsuite::misc::Row> kept = row == nullptr ? std::nullopt : std::optional<xsuite::misc::Row>(*row);

    this->_misc = std::move(overview);
    this->_miscStale = false;
    this->_miscLoading = false;
    this->selectTab_(this->_tab);
    if (!kept) return;
    for (std::size_t i = 0; i < this->_misc->rows.size(); ++i) {
        const xsuite::misc::Row& other = this->_misc->rows[i];

        if (other.tool == kept->tool && other.group == kept->group && other.name == kept->name)
            this->_lists[this->_tab].select(this->_shown.size() + i);
    }
}

void xsuite::tty::TtyApp::selectTab_(const std::size_t tab)
{
    const xsuite::catalog::Kind kind = tab == 0 ? xsuite::catalog::Kind::App : xsuite::catalog::Kind::Library;

    this->_tab = tab;
    this->_shown.clear();
    for (std::size_t i = 0; i < this->_views.size(); ++i) {
        if (this->_views[i].entry.kind == kind) this->_shown.push_back(i);
    }
    this->_lists[tab].resize(this->count_());
}

static xsuite::tty::Action change_of(const x::term::Event& event)
{
    static const std::array<std::pair<const char*, xsuite::tty::Action>, 8> keys = {{
        {"i", xsuite::tty::Action::Install}, {"I", xsuite::tty::Action::Build},
        {"u", xsuite::tty::Action::Update}, {"U", xsuite::tty::Action::UpdateAll},
        {"d", xsuite::tty::Action::Remove}, {"b", xsuite::tty::Action::Rollback},
        {"p", xsuite::tty::Action::Channel}, {"l", xsuite::tty::Action::Launch},
    }};

    for (const auto &[key, action]: keys) {
        if (x::term::is_key(event, key)) return action;
    }
    return xsuite::tty::Action::None;
}

bool xsuite::tty::TtyApp::askMisc_(const x::term::Event& event)
{
    const xsuite::misc::Row* row = this->selectedRow();

    if (row == nullptr) return false;
    for (const auto &[key, operation]: MISC_KEYS) {
        if (!x::term::is_key(event, key) || std::ranges::find(row->operations, operation) == row->operations.end()) continue;
        this->_request = {row->tool, operation, {}};
        if (!row->name.empty()) this->_request.names = {row->name};
        return true;
    }
    return false;
}

void xsuite::tty::TtyApp::ask(std::string title, std::vector<std::string> lines)
{
    this->_dialog = x::term::Dialog::confirm(std::move(title), std::move(lines));
    this->_asking = true;
}

void xsuite::tty::TtyApp::notice(std::string title, std::vector<std::string> lines)
{
    this->_dialog = x::term::Dialog::text(std::move(title), std::move(lines));
    this->_asking = false;
}

void xsuite::tty::TtyApp::openChangelog_(void)
{
    const xsuite::status::AppView* view = this->selected();

    if (view == nullptr) return;
    this->_dialog = x::term::Dialog::text(this->_texts.get("changelog.title", {{"name", view->entry.manifest.name}}),
        xsuite::ui::changelog_lines(*view, this->_texts));
}

void xsuite::tty::TtyApp::openPolicy_(void)
{
    const xsuite::status::AppView* view = this->selected();

    if (view == nullptr) return;

    const std::map<std::string, std::string>::const_iterator policy = this->_policies.find(view->entry.manifest.name);

    if (policy == this->_policies.end()) return;
    this->_dialog = x::term::Dialog::input(this->_texts.get("policy.ask", {{"name", view->entry.manifest.name}}), policy->second);
    this->_asking = false;
    this->_typing = true;
}

_cold void xsuite::tty::TtyApp::openHelp_(void)
{
    std::vector<std::string> lines;

    for (const char* key: {"help.move", "help.tabs", "help.changelog", "help.install", "help.update", "help.remove",
            "help.channel", "help.policy", "help.launch", "help.misc", "help.refresh", "help.theme", "help.quit"})
        lines.push_back(this->_texts.get(key));
    this->_dialog = x::term::Dialog::text(this->_texts.get("help.title"), std::move(lines));
}

_cold void xsuite::tty::TtyApp::toggleTheme_(void)
{
    this->_light = !this->_light;
    this->_themeChanged = true;
    this->_theme = make_theme(this->_light, this->_capabilities);
}

xsuite::tty::Action xsuite::tty::TtyApp::handle(const x::term::Event& event)
{
    if (x::term::is_key(event, "ctrl+c") || x::term::is_key(event, "ctrl+q")) return xsuite::tty::Action::Quit;
    if (this->_dialog) {
        const x::term::Answer answer = this->_dialog->handle(event);

        if (answer == x::term::Answer::Open) return xsuite::tty::Action::None;

        const bool accepted = this->_asking && answer == x::term::Answer::Accepted;
        const bool typed = this->_typing && answer == x::term::Answer::Accepted;

        if (typed) this->_typed = this->_dialog->value();
        this->_dialog.reset();
        this->_asking = false;
        this->_typing = false;
        if (typed) return xsuite::tty::Action::Policy;
        return accepted ? xsuite::tty::Action::Apply : xsuite::tty::Action::None;
    }
    if (this->_hits.handle(event)) return xsuite::tty::Action::None;
    if (x::term::is_key(event, "q") || x::term::is_key(event, "escape")) return xsuite::tty::Action::Quit;
    if (x::term::is_key(event, "r") || x::term::is_key(event, "f5")) {
        if (this->_tab == 1) this->staleMisc();
        return xsuite::tty::Action::Refresh;
    }
    if (this->askMisc_(event)) return xsuite::tty::Action::Misc;
    if (const xsuite::tty::Action action = change_of(event); action != xsuite::tty::Action::None) return action;

    if (x::term::is_key(event, "tab") || x::term::is_key(event, "shift+tab") || x::term::is_key(event, "left")
        || x::term::is_key(event, "right") || x::term::is_key(event, "ctrl+pageup") || x::term::is_key(event, "ctrl+pagedown"))
        this->selectTab_(1 - this->_tab); // two tabs: every direction is the other one
    else if (x::term::is_key(event, "enter") || x::term::is_key(event, "c")) this->openChangelog_();
    else if (x::term::is_key(event, "o")) this->openPolicy_();
    else if (x::term::is_key(event, "?") || x::term::is_key(event, "f1")) this->openHelp_();
    else if (x::term::is_key(event, "t")) this->toggleTheme_();
    else (void)this->_lists[this->_tab].handle(event);
    return xsuite::tty::Action::None;
}
