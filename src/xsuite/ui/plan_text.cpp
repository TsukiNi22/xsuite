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
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/core/install/executor.hpp"
#include "xsuite/ui/plan_text.hpp"
#include <optional>
#include <string>
#include <vector>

_cold void xsuite::ui::add_plan_texts(x::design::Texts& texts)
{
    texts.add("plan.install", "Install {value}", "Installer {value}");
    texts.add("plan.update", "Update {value}", "Mettre à jour {value}");
    texts.add("plan.remove", "Remove {value}", "Supprimer {value}");
    texts.add("plan.rollback", "Roll {value} back", "Revenir en arrière pour {value}");
    texts.add("apply.installed", "{value} is installed.", "{value} est installé.");
    texts.add("apply.absent", "{value} is not installed.", "{value} n'est pas installé.");
    texts.add("apply.unchanged", "the repository has nothing newer yet", "le dépôt n'a encore rien de plus récent");
    texts.add("plan.commands", "Commands that will run:", "Commandes qui seront lancées :");
    texts.add("plan.no-command", "No command: the build already there is used again.",
        "Aucune commande : la compilation déjà présente est réutilisée.");
    texts.add("plan.optional", "(may fail)", "(peut échouer)");
    texts.add("plan.removes", "Folder removed afterwards: {value}", "Dossier supprimé ensuite : {value}");
    texts.add("note.running", "A running instance keeps the old version until you restart it.",
        "Une instance en cours garde l'ancienne version tant que vous ne la relancez pas.");
    texts.add("note.service", "The service {value} is not restarted.", "Le service {value} n'est pas redémarré.");
    texts.add("note.xcluster", "xcluster asks by itself before it switches to the new version.",
        "xcluster demande lui-même avant de passer à la nouvelle version.");
    texts.add("note.pacman", "pacman upgrades the whole system with it: partial upgrades are not supported.",
        "pacman met à jour tout le système avec : les mises à jour partielles ne sont pas prises en charge.");
    texts.add("note.source", "Built from the sources in your folder: the code of this tag is compiled and run, its build dependencies are needed.",
        "Compilé depuis les sources dans votre dossier : le code de ce tag est compilé et exécuté, ses dépendances de compilation sont nécessaires.");
}

std::string xsuite::ui::plan_title(const xsuite::install::Plan& plan, const x::design::Texts& texts)
{
    std::string key = "plan.rollback";

    if (plan.operation == xsuite::install::Operation::Install) key = "plan.install";
    else if (plan.operation == xsuite::install::Operation::Update) key = "plan.update";
    else if (plan.operation == xsuite::install::Operation::Remove) key = "plan.remove";

    std::string title = texts.get(key, {{"value", plan.app}});
    const std::string& shown = plan.to.empty() ? plan.from : plan.to;

    if (!plan.from.empty() && !plan.to.empty()) title += ": " + plan.from + " -> " + plan.to;
    else if (!shown.empty()) title += ": " + shown;
    if (!plan.package.empty()) title += " (" + plan.package + ")";
    return title;
}

std::vector<std::string> xsuite::ui::plan_lines(const xsuite::install::Plan& plan,
    const std::optional<x::app::Elevation> elevation, const x::design::Texts& texts)
{
    std::vector<std::string> lines = {texts.get(plan.actions.empty() && plan.cleanAfter.empty() ? "plan.no-command" : "plan.commands")};

    for (const xsuite::source::Action& action: plan.actions) {
        const std::string shown = "  " + xsuite::install::shown_action(action, elevation);

        lines.push_back(action.optional ? shown + " " + texts.get("plan.optional") : shown);
    }
    for (const std::filesystem::path& folder: plan.cleanAfter)
        lines.push_back(texts.get("plan.removes", {{"value", folder.string()}}));
    for (const xsuite::install::Note& note: plan.notes)
        lines.push_back(texts.get(note.key, {{"value", note.value}}));
    return lines;
}
