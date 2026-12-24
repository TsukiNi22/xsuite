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
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/core/install/executor.hpp"
#include "xsuite/ui/misc_text.hpp"
#include <algorithm>
#include <optional>
#include <utility>
#include <cstddef>
#include <string>
#include <vector>
#include <array>

// <key, en, fr>
static const std::array<std::array<const char*, 3>, 46> MISC_TEXTS = {{
    {"misc.title", "Miscellaneous", "Divers"},
    {"misc.load", "Show", "Afficher"},
    {"misc.reload", "Ask again", "Redemander"},
    {"misc.loading", "Asking the tools...", "Interrogation des outils..."},
    {"misc.group.tool", "Tool", "Outil"},
    {"misc.group.categories", "Categories of skills", "Catégories de skills"},
    {"misc.group.skills", "Skills", "Skills"},
    {"misc.group.context", "Context and system prompts", "Contexte et prompts système"},
    {"misc.group.plugins", "Plugins of Claude Code", "Plugins de Claude Code"},
    {"misc.group.packages", "Packages", "Paquets"},
    {"misc.group.servers", "MCP servers", "Serveurs MCP"},
    {"misc.group.gain", "Tokens saved", "Tokens économisés"},
    {"misc.group.history", "History of the changes", "Historique des changements"},
    {"misc.op.install", "Install", "Installer"},
    {"misc.op.update", "Update", "Mettre à jour"},
    {"misc.op.remove", "Remove", "Supprimer"},
    {"misc.op.hide", "Hide behind code mode", "Cacher derrière code mode"},
    {"misc.op.show", "Give back to the agents", "Rendre aux agents"},
    {"misc.op.undo", "Undo", "Annuler le changement"},
    {"misc.state.installed", "installed", "installé"},
    {"misc.state.partial", "partial", "partiel"},
    {"misc.state.missing", "not installed", "non installé"},
    {"misc.state.direct", "direct", "direct"},
    {"misc.state.hidden", "hidden", "caché"},
    {"misc.state.conflict", "other one of that name", "autre du même nom"},
    {"misc.state.unavailable", "not possible here", "impossible ici"},
    {"misc.state.undone", "undone", "annulé"},
    {"misc.writes", "Saved first, then written: {value}", "Sauvegardé avant d'être écrit : {value}"},
    {"misc.saves", "Folder saved first: {value}", "Dossier sauvegardé avant : {value}"},
    {"misc.nocommand", "No command: only files are put back.", "Aucune commande : seuls des fichiers sont remis."},
    {"misc.says", "What the tool says it would do:", "Ce que l'outil dit qu'il ferait :"},
    {"misc.undoable", "Can be undone from the history.", "Annulable depuis l'historique."},
    {"misc.note.failed", "{value} could not be asked.", "{value} n'a pas pu être interrogé."},
    {"misc.note.outdated", "Update ai-utils first: {value} does not answer in the format read here.",
        "Mettez d'abord ai-utils à jour : {value} ne répond pas dans le format lu ici."},
    {"misc.note.fetch", "The repository of ai-utils is cloned into {value}.", "Le dépôt d'ai-utils est cloné dans {value}."},
    {"misc.note.context", "The context setup writes in {value}; rtk is not installed by it.",
        "L'installation du contexte écrit dans {value} ; rtk n'est pas installé par elle."},
    {"misc.note.noundo", "An update of {value} is not undone: only the saved files come back.",
        "Une mise à jour de {value} n'est pas annulée : seuls les fichiers sauvegardés reviennent."},
    {"misc.note.twice", "The skill {value} is also installed: Claude Code would load it twice.",
        "Le skill {value} est aussi installé : Claude Code le chargerait deux fois."},
    {"misc.note.latest", "Undoing a removal installs the current version of {value}, not the removed one.",
        "Annuler une suppression installe la version actuelle de {value}, pas celle supprimée."},
    {"misc.note.apt", "The Debian packages of {value} can't be used yet.",
        "Les paquets Debian de {value} ne sont pas encore utilisables."},
    {"misc.missing.program", "{value} is missing on this computer.", "{value} manque sur cet ordinateur."},
    {"misc.missing.claude", "Claude Code ({value}) is missing: no plugins.", "Claude Code ({value}) manque : pas de plugins."},
    {"misc.missing.aiutils", "ai-utils is not there (looked in {value} and the installed skills).",
        "ai-utils n'est pas là (cherché dans {value} et les skills installés)."},
    {"misc.missing.codemode", "The script of code mode is missing: install {value} first.",
        "Le script de code mode manque : installez d'abord {value}."},
    {"misc.missing.packages", "No package of {value} for this system.", "Aucun paquet de {value} pour ce système."},
    {"misc.change", "{operation}: {value}", "{operation} : {value}"},
}};

template<std::size_t Size>
static std::optional<std::size_t> index_of(const std::array<const char*, Size>& names, const std::string_view name)
{
    const auto it = std::find(names.begin(), names.end(), name);

    if (it == names.end()) return std::nullopt;
    return static_cast<std::size_t>(it - names.begin());
}

std::optional<xsuite::misc::Tool> xsuite::ui::tool_of(const std::string_view name)
{
    const std::optional<std::size_t> index = index_of(xsuite::ui::TOOL_NAMES, name);

    if (!index) return std::nullopt;
    return static_cast<xsuite::misc::Tool>(*index);
}

std::optional<xsuite::misc::Operation> xsuite::ui::operation_of(const std::string_view key)
{
    const std::optional<std::size_t> index = index_of(xsuite::ui::OPERATION_KEYS, key);

    if (!index) return std::nullopt;
    return static_cast<xsuite::misc::Operation>(*index);
}

x::design::Tone xsuite::ui::state_tone(const xsuite::misc::State state)
{
    switch (state) {
        case xsuite::misc::State::Installed: return x::design::Tone::Ok;
        case xsuite::misc::State::Hidden: return x::design::Tone::Ok;
        case xsuite::misc::State::Partial: return x::design::Tone::Warn;
        case xsuite::misc::State::Unavailable: return x::design::Tone::Warn;
        case xsuite::misc::State::Conflict: return x::design::Tone::Danger;
        default: return x::design::Tone::Normal;
    }
}

std::string xsuite::ui::state_text(const xsuite::misc::State state, const x::design::Texts& texts)
{
    if (state == xsuite::misc::State::Info) return "";
    return texts.get("misc.state." + xsuite::ui::state_key(state));
}

_cold void xsuite::ui::add_misc_texts(x::design::Texts& texts)
{
    for (const std::array<const char*, 3>& text: MISC_TEXTS)
        texts.add(text[0], text[1], text[2]);
}

std::vector<std::string> xsuite::ui::note_lines(const std::vector<xsuite::install::Note>& notes, const x::design::Texts& texts)
{
    std::vector<std::string> lines;

    for (const xsuite::install::Note& note: notes)
        lines.push_back(texts.get(note.key, {{"value", note.value}}));
    return lines;
}

std::string xsuite::ui::change_title(const xsuite::misc::Change& change, const x::design::Texts& texts)
{
    std::string names;

    for (const std::string& name: change.request.names)
        if (!name.empty()) names += (names.empty() ? " " : ", ") + name;
    return texts.get("misc.change", {{"operation", texts.get("misc.op." + xsuite::ui::operation_key(change.request.operation))},
        {"value", xsuite::ui::tool_name(change.request.tool) + names}});
}

std::vector<std::string> xsuite::ui::change_lines(const xsuite::misc::Change& change,
    const std::optional<x::app::Elevation> elevation, const x::design::Texts& texts)
{
    std::vector<std::string> lines;

    for (const std::filesystem::path& file: change.files)
        lines.push_back(texts.get("misc.writes", {{"value", file.string()}}));
    for (const std::filesystem::path& folder: change.folders)
        lines.push_back(texts.get("misc.saves", {{"value", folder.string()}}));
    lines.push_back(texts.get(change.plan.actions.empty() ? "misc.nocommand" : "plan.commands"));
    for (const xsuite::source::Action& action: change.plan.actions) {
        const std::string shown = "  " + xsuite::install::shown_action(action, elevation);

        lines.push_back(action.optional ? shown + " " + texts.get("plan.optional") : shown);
    }
    if (!change.lines.empty()) lines.push_back(texts.get("misc.says"));
    for (const std::string& line: change.lines)
        lines.push_back("  " + line);
    for (const std::string& line: xsuite::ui::note_lines(change.plan.notes, texts))
        lines.push_back(line);
    if (!change.undo.empty()) lines.push_back(texts.get("misc.undoable"));
    return lines;
}

bool xsuite::ui::needs_root(const xsuite::misc::Change& change)
{
    return std::any_of(change.plan.actions.begin(), change.plan.actions.end(),
        [](const xsuite::source::Action& action) {return action.root;});
}
