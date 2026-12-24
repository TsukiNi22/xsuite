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
##  @file Libraries.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/core/misc/Libraries.hpp"
#include "xsuite/core/misc/read.hpp"
#include <algorithm>
#include <optional>
#include <string>
#include <vector>

static std::string library_name(const xsuite::misc::Tool tool)
{
    return tool == xsuite::misc::Tool::Libx ? "libx" : "libutils";
}

// The packages next to the main one, without their channel
static std::vector<std::string> extras(const xsuite::misc::Tool tool)
{
    if (tool == xsuite::misc::Tool::Libx)
        return {"libx-dev", "libx-ui-dev", "libx-testkit-ui-dev", "libx-op", "libx-db", "libx-as"};
    return {"libutils-dev", "libutils-op", "libutils-db", "libutils-as"};
}

std::string xsuite::misc::Libraries::package_(const std::string& library, const std::string& name) const
{
    const bool pre = this->_settings.channel(library) == xsuite::catalog::Channel::Pre;
    const std::string chosen = pre ? name + "-pre" : name;
    const std::string other = pre ? name : name + "-pre";

    if (!this->_packages.installed(chosen) && this->_packages.installed(other)) return other;
    return chosen;
}

xsuite::misc::Overview xsuite::misc::Libraries::overview(const xsuite::misc::Tool tool) const
{
    const std::string library = library_name(tool);
    const bool possible = !this->_packages.name().empty() && !this->_packages.fromAssets();
    xsuite::misc::Overview overview;
    xsuite::misc::Row main{tool, "tool", "", xsuite::misc::State::Unavailable, "", {}};

    if (!possible) {
        overview.notes.push_back({"misc.missing.packages", library});
        overview.rows.push_back(std::move(main));
        return overview;
    }
    // Their Debian packages can't be used yet
    if (tool == xsuite::misc::Tool::Libx && this->_packages.name() == "apt") overview.notes.push_back({"misc.note.apt", library});

    const std::string package = this->package_(library, library);
    const std::optional<std::string> version = this->_packages.installed(package);

    main.state = version ? xsuite::misc::State::Installed : xsuite::misc::State::Missing;
    if (version) main.detail = package + " " + *version;
    overview.rows.push_back(std::move(main));

    for (const std::string& name: extras(tool)) {
        const std::string extra = this->package_(library, name);
        const std::optional<std::string> found = this->_packages.installed(extra);

        overview.rows.push_back({tool, "packages", extra, found ? xsuite::misc::State::Installed : xsuite::misc::State::Missing,
            found.value_or(""), found ? std::vector{xsuite::misc::Operation::Update, xsuite::misc::Operation::Remove}
                : std::vector{xsuite::misc::Operation::Install}});
    }
    return overview;
}

xsuite::misc::Change xsuite::misc::Libraries::change(const xsuite::misc::Request& request) const
{
    xsuite::misc::Change change;

    xsuite::misc::require_allowed(request, this->overview(request.tool).rows);
    change.request = request;
    for (const std::string& package: request.names) {
        const bool install = request.operation == xsuite::misc::Operation::Install;
        const bool update = request.operation == xsuite::misc::Operation::Update;
        const xsuite::source::Actions actions = install ? this->_packages.install(package)
            : update ? this->_packages.upgrade(package) : this->_packages.remove(package);

        for (const xsuite::source::Action& action: actions) {
            const bool done = std::any_of(change.plan.actions.begin(), change.plan.actions.end(),
                [&action](const xsuite::source::Action& other) {return other.command == action.command;});
            if (!done) change.plan.actions.push_back(action); // one refresh of the lists is enough
        }
        if (update) continue;
        for (const xsuite::source::Action& action: install ? this->_packages.remove(package) : this->_packages.install(package))
            change.undo.push_back(action);
    }
    if (request.operation == xsuite::misc::Operation::Update) change.plan.notes.push_back({"misc.note.noundo", this->_packages.name()});
    if (request.operation == xsuite::misc::Operation::Remove) change.plan.notes.push_back({"misc.note.latest", this->_packages.name()});
    return change;
}
