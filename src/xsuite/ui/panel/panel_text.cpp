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
##  @file panel_text.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/ui/panel/panel_text.hpp"
#include "xsuite/ui/runtime_text.hpp"
#include "xsuite/ui/present.hpp"
#include <utility>
#include <string>
#include <vector>
#include <array>

// <key, en, fr>
static const std::array<std::array<const char*, 3>, 24> PANEL_TEXTS = {{
    {"panel.refresh", "Refresh", "Actualiser"},
    {"panel.update-all", "Update all", "Tout mettre à jour"},
    {"panel.install", "Install", "Installer"},
    {"panel.build", "Build from source", "Compiler les sources"},
    {"panel.update", "Update", "Mettre à jour"},
    {"panel.remove", "Remove", "Désinstaller"},
    {"panel.rollback", "Roll back", "Revenir en arrière"},
    {"panel.launch", "Open", "Ouvrir"},
    {"panel.details", "Details and changelog", "Détails et nouveautés"},
    {"panel.filter", "Filter the applications", "Filtrer les applications"},
    {"panel.empty", "No application to show", "Aucune application à afficher"},
    {"panel.run", "Run", "Exécuter"},
    {"panel.cancel", "Cancel", "Annuler"},
    {"panel.working", "Working...", "En cours..."},
    {"panel.done", "Done", "Terminé"},
    {"panel.failed", "Something failed, see the log", "Un échec, voir le journal"},
    {"panel.policy", "Updates", "Mises à jour"},
    {"panel.manual", "manual", "manuelles"},
    {"panel.notify", "notify me", "me prévenir"},
    {"panel.scheduled", "scheduled", "planifiées"},
    {"panel.triggered", "on release", "à chaque version"},
    {"panel.automatic", "automatic", "automatiques"},
    {"panel.time", "Time: HH:MM, or mon HH:MM", "Heure : HH:MM, ou mon HH:MM"},
    {"panel.lost", "Session lost: run 'xsuite --web' again", "Session perdue : relancez 'xsuite --web'"},
}};

_cold void xsuite::panel::add_panel_texts(x::design::Texts& texts)
{
    for (const std::array<const char*, 3>& text: PANEL_TEXTS)
        texts.add(text[0], text[1], text[2]);
}

std::vector<std::string> xsuite::panel::panel_text_keys(void)
{
    std::vector<std::string> keys;

    for (const std::array<const char*, 3>& text: PANEL_TEXTS)
        keys.emplace_back(text[0]);
    return keys;
}

std::vector<std::string> xsuite::panel::card_lines(const xsuite::status::AppView& view, const xsuite::status::Runtime* runtime,
    const x::design::Texts& texts)
{
    std::vector<std::string> lines = xsuite::ui::detail_lines(view, texts);

    if (runtime) {
        for (std::string& line: xsuite::ui::runtime_lines(view, *runtime, texts))
            lines.push_back(std::move(line));
    }
    lines.emplace_back("");
    for (std::string& line: xsuite::ui::changelog_lines(view, texts))
        lines.push_back(std::move(line));
    return lines;
}
