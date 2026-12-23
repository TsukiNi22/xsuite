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
#include <algorithm>
#include <optional>
#include <string>
#include <vector>

_cold void xsuite::ui::add_plan_texts(x::design::Texts& texts)
{
    texts.add("plan.install", "Install {value}", "Installer {value}");
    texts.add("plan.update", "Update {value}", "Mettre à jour {value}");
    texts.add("plan.remove", "Remove {value}", "Supprimer {value}");
    texts.add("plan.rollback", "Roll {value} back", "Revenir en arrière pour {value}");
    texts.add("change.title", "Apply these changes?", "Appliquer ces changements ?");
    texts.add("change.impossible", "Not possible", "Impossible");
    texts.add("change.nothing", "Everything installed is up to date", "Tout ce qui est installé est à jour");
    texts.add("change.expired", "The catalog is out of date: nothing is installed from it.",
        "Le catalogue est périmé : rien n'est installé à partir de lui.");
    texts.add("change.busy", "The catalog is being fetched, try again in a moment.",
        "Le catalogue est en cours de récupération, réessayez dans un instant.");
    texts.add("change.channel", "{name} follows the {channel} channel.", "{name} suit le canal {channel}.");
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
    texts.add("note.asset", "The archive of the release is checked against its signed checksum and unpacked in your folder, without more rights.",
        "L'archive de la version est vérifiée avec sa somme signée puis décompressée dans votre dossier, sans droits en plus.");
    texts.add("note.bundle", "From the offline bundle: its files are checked against the signed catalog before they are installed. "
        "With root, the repositories are preferred when they answer, else xsuite checks and installs a copy only root writes.",
        "Depuis le lot hors ligne : ses fichiers sont vérifiés avec le catalogue signé avant d'être installés. Avec root, les dépôts "
        "sont préférés quand ils répondent, sinon xsuite vérifie et installe une copie que seul root écrit.");
    texts.add("policy.current", "Updates: {value}", "Mises à jour : {value}");
    texts.add("policy.new", "Updates of {name}: {value}", "Mises à jour de {name} : {value}");
    texts.add("policy.runs", "What the computer will run for the policies:", "Ce que l'ordinateur lancera pour les politiques :");
    texts.add("policy.nothing", "Nothing runs in the background any more.", "Plus rien ne tourne en arrière-plan.");
    texts.add("policy.handed", "{name} updates itself and asks first: you are only told about new versions.",
        "{name} se met à jour lui-même et demande avant : vous êtes seulement prévenu des nouvelles versions.");
    texts.add("policy.sudo", "Nobody is there to type a password: without a sudo rule for the package manager, the update fails and you are told.",
        "Personne n'est là pour taper un mot de passe : sans règle sudo pour le gestionnaire de paquets, la mise à jour échoue et vous êtes prévenu.");
    texts.add("agent.available", "{name} {value} is available.", "{name} {value} est disponible.");
    texts.add("agent.updated", "{name} has been updated to {value}.", "{name} a été mis à jour en {value}.");
    texts.add("agent.failed", "{name} couldn't be updated to {value}: {reason}", "{name} n'a pas pu être mis à jour en {value} : {reason}");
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

bool xsuite::ui::needs_root(const std::vector<xsuite::install::Plan>& plans)
{
    return std::any_of(plans.begin(), plans.end(), [](const xsuite::install::Plan& plan) {
        return std::any_of(plan.actions.begin(), plan.actions.end(), [](const xsuite::source::Action& action) {return action.root;});
    });
}

std::vector<std::string> xsuite::ui::proposal_lines(const std::vector<xsuite::install::Plan>& plans,
    const std::optional<x::app::Elevation> elevation, const x::design::Texts& texts)
{
    std::vector<std::string> lines;

    for (const xsuite::install::Plan& plan: plans) {
        const std::vector<std::string> shown = xsuite::ui::plan_lines(plan, elevation, texts);

        lines.push_back(xsuite::ui::plan_title(plan, texts));
        lines.insert(lines.end(), shown.begin(), shown.end());
    }
    return lines;
}

std::string xsuite::ui::result_text(const xsuite::install::Plan& plan, const std::optional<xsuite::status::AppView>& view,
    const x::design::Texts& texts)
{
    if (!view || !view->installed) return texts.get("apply.absent", {{"value", plan.app}});
    return texts.get("apply.installed", {{"value", plan.app + " " + view->installed->version}});
}

bool xsuite::ui::is_unchanged(const xsuite::install::Plan& plan, const std::optional<xsuite::status::AppView>& view)
{
    return view && view->installed && plan.operation == xsuite::install::Operation::Update && !plan.package.empty()
        && view->installed->version == plan.from;
}
