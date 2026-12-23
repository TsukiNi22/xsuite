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
##  @file Planner.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/core/install/Planner.hpp"
#include "xsuite/core/catalog/catalog.hpp"
#include "xsuite/core/bundle/files.hpp"
#include "xsuite/core/source/names.hpp"
#include "xsuite/core/source/build.hpp"
#include <x/suite/text.hpp>
#include <system_error>
#include <filesystem>
#include <algorithm>
#include <thread>
#include <string>
#include <vector>

[[noreturn]] static void refuse(const std::string& reason)
{
    throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, reason);
}

// What outside gave is checked before it is written in a command
static void check_target(const std::string& package, const std::string& version)
{
    if (!xsuite::source::is_package_name(package)) refuse("not a package name: " + package);
    if (!xsuite::source::is_version_text(version)) refuse("not a version: " + version);
}

static const xsuite::status::Installed& managed(const xsuite::status::AppView& view)
{
    if (!view.installed) refuse(view.entry.manifest.name + " is not installed");
    if (view.installed->origin == xsuite::status::Origin::Program)
        refuse(view.entry.manifest.name + " was installed by hand: change it the way it was installed");
    return *view.installed;
}

static void append(xsuite::source::Actions& actions, const xsuite::source::Actions& added)
{
    actions.insert(actions.end(), added.begin(), added.end());
}

// Kept here: <thread> stays out of the header
unsigned xsuite::install::build_jobs(void) // xstyle: ignore CPP-SINGLE-STATEMENT (<thread> stays out of the header)
{
    return std::max(1U, std::thread::hardware_concurrency() / 2);
}

std::string xsuite::install::Planner::package_(const xsuite::status::AppView& view) const
{
    const std::string& name = view.entry.manifest.universe;

    if (name.empty() || this->_packages.name().empty() || this->_packages.fromAssets()) return "";
    if (view.channel == xsuite::catalog::Channel::Pre) return view.entry.universe.pre.empty() ? "" : name + "-pre";
    return view.entry.universe.stable.empty() ? "" : name;
}

xsuite::install::Plan xsuite::install::Planner::start_(const xsuite::install::Operation operation,
    const xsuite::status::AppView& view) const
{
    const x::suite::Manifest& manifest = view.entry.manifest;
    xsuite::install::Plan plan;

    // The name is part of paths
    if (!xsuite::source::is_package_name(manifest.name)) refuse("not an application name: " + manifest.name);
    plan.operation = operation;
    plan.app = manifest.name;
    plan.from = view.installed ? view.installed->version : "";
    if (operation == xsuite::install::Operation::Install) return plan;
    plan.notes.push_back({"note.running", ""});
    if (!manifest.service.empty()) plan.notes.push_back({"note.service", manifest.service});
    if (manifest.name == "xcluster" && operation != xsuite::install::Operation::Remove) plan.notes.push_back({"note.xcluster", ""});
    return plan;
}

std::vector<std::filesystem::path> xsuite::install::Planner::others_(const std::filesystem::path& folder,
    const std::vector<std::string>& kept) const
{
    std::vector<std::filesystem::path> others;
    std::error_code error;

    for (std::filesystem::directory_iterator it(folder, error); !error && it != std::filesystem::directory_iterator(); it.increment(error)) {
        if (std::find(kept.begin(), kept.end(), it->path().filename().string()) == kept.end()) others.push_back(it->path());
    }
    return others;
}

void xsuite::install::Planner::versioned_(xsuite::install::Plan& plan, const std::string& version) const
{
    const std::filesystem::path work = this->_data / "build" / plan.app;

    plan.to = version;
    plan.cleanBefore = {work, this->builtFolder(plan.app, version)};
    plan.folders = {work};
    plan.cleanAfter = this->others_(this->_data / "apps" / plan.app, {version, plan.from});
    plan.cleanAfter.push_back(work);
    plan.record.built = version;
}

void xsuite::install::Planner::build_(xsuite::install::Plan& plan, const xsuite::status::AppView& view) const
{
    const xsuite::catalog::Release* release = xsuite::catalog::latest_release(view.entry, view.channel);

    if (release == nullptr) refuse(plan.app + " has no release of this channel to build");
    if (!xsuite::source::is_version_text(release->version)) refuse("not a version: " + release->version);

    const std::filesystem::path work = this->_data / "build" / plan.app;
    const xsuite::source::BuildFolders folders{work / "source", work / "build", this->builtFolder(plan.app, release->version)};

    this->versioned_(plan, release->version);
    plan.actions = xsuite::source::build_actions(view.entry.manifest.repo, release->tag, folders, this->_jobs);
    plan.notes.push_back({"note.source", ""});
}

void xsuite::install::Planner::asset_(xsuite::install::Plan& plan, const xsuite::status::AppView& view) const
{
    const xsuite::catalog::Release* release = xsuite::catalog::latest_release(view.entry, view.channel);
    const std::string& name = view.entry.manifest.windowsAsset;

    if (release == nullptr) refuse(plan.app + " has no release of this channel");
    // A file name of the manifest, written in the work folder
    if (!x::suite::is_file_name(name) || !name.ends_with(".zip"))
        refuse(plan.app + " has no Windows archive (.zip) to install");
    if (!xsuite::source::is_version_text(release->version)) refuse("not a version: " + release->version);

    const auto it = std::find_if(release->assets.begin(), release->assets.end(),
        [&name](const x::suite::Asset& file) {return file.name == name;});

    if (it == release->assets.end()) refuse(name + " is not a file of " + plan.app + " " + release->version);

    const std::filesystem::path prefix = this->builtFolder(plan.app, release->version);

    this->versioned_(plan, release->version);
    plan.folders.push_back(prefix);
    // The copy of the bundle is checked like the downloaded one
    plan.offline = !view.offline.empty();
    plan.actions = this->_packages.unpack(plan.offline ? view.offline.front() : *it, this->_data / "build" / plan.app / name, prefix);
    plan.notes.push_back({plan.offline ? "note.bundle" : "note.asset", ""});
}

std::string xsuite::install::Planner::bundled_(const xsuite::status::AppView& view) const
{
    if (view.offline.empty() || this->_packages.fromAssets()) return "";

    const std::string package = xsuite::bundle::package_of_file(view.offline.front().name);

    return xsuite::source::is_package_name(package) ? package : "";
}

void xsuite::install::Planner::offline_(xsuite::install::Plan& plan, const xsuite::status::AppView& view) const
{
    const xsuite::catalog::Release* release = xsuite::catalog::latest_release(view.entry, view.channel);
    if (release == nullptr) refuse(plan.app + " has no release of this channel");
    if (!xsuite::source::is_version_text(release->version)) refuse("not a version: " + release->version);
    plan.package = this->bundled_(view);
    plan.to = release->version;
    // Absolute: root may not run in the same folder
    plan.actions = this->_packages.installBundle(std::filesystem::absolute(xsuite::bundle::folder_of(view.offline.front())),
        plan.app, release->version);
    if (plan.actions.empty())
        refuse("installing " + plan.app + " from a bundle needs the xsuite of a package: this one is a file the user can change");
    plan.offline = true;
    plan.notes.push_back({"note.bundle", ""});
}

xsuite::install::Plan xsuite::install::Planner::install(const xsuite::status::AppView& view, const bool fromSource) const
{
    xsuite::install::Plan plan = this->start_(xsuite::install::Operation::Install, view);

    if (view.installed) refuse(plan.app + " is already installed: " + view.installed->version);
    if (fromSource) {
        this->build_(plan, view);
        return plan;
    }
    if (view.offline.empty() && !xsuite::catalog::is_published(view.entry, view.channel, this->_packages.fromAssets())) {
        const bool buildable = xsuite::catalog::latest_release(view.entry, view.channel) != nullptr;
        refuse(plan.app + " is not released yet" + (buildable ? ": it can be built from its sources" : ""));
    }
    if (this->_packages.fromAssets()) {
        this->asset_(plan, view);
        return plan;
    }
    if (!this->bundled_(view).empty()) {
        this->offline_(plan, view);
        return plan;
    }
    plan.package = this->package_(view);
    if (plan.package.empty()) refuse(plan.app + " has no package of this channel here: it can be built from its sources");
    if (!xsuite::source::is_package_name(plan.package)) refuse("not a package name: " + plan.package);
    plan.to = view.latest;
    plan.actions = this->_packages.install(plan.package);
    if (this->_packages.name() == "pacman") plan.notes.push_back({"note.pacman", ""});
    return plan;
}

bool xsuite::install::Planner::wantsUpdate(const xsuite::status::AppView& view) const
{
    if (!view.installed || view.installed->origin == xsuite::status::Origin::Program) return false;
    if (view.state == xsuite::status::State::Outdated) return true;
    if (view.installed->channel == view.channel) return false;
    if (view.installed->origin == xsuite::status::Origin::Package) return !this->package_(view).empty();

    const xsuite::catalog::Release* release = xsuite::catalog::latest_release(view.entry, view.channel);

    return release != nullptr && release->version != view.installed->version;
}

xsuite::install::Plan xsuite::install::Planner::update(const xsuite::status::AppView& view) const
{
    const xsuite::status::Installed& installed = managed(view);
    xsuite::install::Plan plan = this->start_(xsuite::install::Operation::Update, view);

    if (!this->wantsUpdate(view)) refuse(plan.app + " is already up to date: " + installed.version);
    if (installed.origin == xsuite::status::Origin::Source) {
        if (this->_packages.fromAssets() && !view.entry.manifest.windowsAsset.empty()) this->asset_(plan, view);
        else this->build_(plan, view);
        plan.record.previous = xsuite::install::Target{installed.version, ""};
        return plan;
    }
    // The bundle upgrades the package in place, a change of channel needs the repositories
    const bool offline = this->bundled_(view) == installed.package;

    plan.package = offline ? installed.package : this->package_(view);
    if (plan.package.empty()) plan.package = installed.package; // no package of the chosen channel: the same one is upgraded
    check_target(installed.package, installed.version);
    check_target(plan.package, installed.version);

    const std::filesystem::path kept = this->_data / "rollback" / plan.app / installed.version;

    plan.to = view.latest;
    plan.folders = {kept};
    plan.actions = this->_packages.keep(installed.package, installed.version, kept);
    plan.cleanAfter = this->others_(this->_data / "rollback" / plan.app, {installed.version});
    if (offline) {
        const xsuite::source::Actions kept_actions = plan.actions;

        this->offline_(plan, view);
        plan.actions.insert(plan.actions.begin(), kept_actions.begin(), kept_actions.end());
    } else append(plan.actions, plan.package == installed.package ? this->_packages.upgrade(plan.package)
        : this->_packages.replace(installed.package, plan.package));
    if (this->_packages.name() == "pacman") plan.notes.push_back({"note.pacman", ""});
    plan.record.previous = xsuite::install::Target{installed.version, installed.package};
    return plan;
}

xsuite::install::Plan xsuite::install::Planner::remove(const xsuite::status::AppView& view) const
{
    const xsuite::status::Installed& installed = managed(view);
    xsuite::install::Plan plan = this->start_(xsuite::install::Operation::Remove, view);

    plan.cleanAfter = {this->_data / "rollback" / plan.app};
    if (installed.origin == xsuite::status::Origin::Source) {
        plan.cleanAfter.push_back(this->_data / "apps" / plan.app);
        return plan;
    }
    check_target(installed.package, installed.version);
    plan.actions = this->_packages.remove(installed.package);
    return plan;
}

xsuite::install::Plan xsuite::install::Planner::rollback(const xsuite::status::AppView& view) const
{
    const xsuite::status::Installed& installed = managed(view);
    const std::optional<xsuite::install::Target> previous = this->_records.get(view.entry.manifest.name).previous;
    xsuite::install::Plan plan = this->start_(xsuite::install::Operation::Rollback, view);
    const bool built = installed.origin == xsuite::status::Origin::Source;

    if (!previous || previous->package.empty() != built) refuse("no previous version of " + plan.app + " to go back to");
    plan.to = previous->version;
    plan.package = previous->package;
    plan.record.previous = xsuite::install::Target{installed.version, installed.package};
    if (built) {
        std::error_code error;

        if (!xsuite::source::is_version_text(previous->version)
            || !std::filesystem::is_directory(this->builtFolder(plan.app, previous->version), error))
            refuse("the build of version " + previous->version + " is gone");
        plan.record.built = previous->version; // the folder is there: nothing to run
        return plan;
    }
    check_target(installed.package, installed.version);
    check_target(previous->package, previous->version);

    const std::filesystem::path current = this->_data / "rollback" / plan.app / installed.version;
    const xsuite::source::Actions restore = this->_packages.restore(installed.package, previous->package, previous->version,
        this->_data / "rollback" / plan.app / previous->version);

    if (restore.empty()) refuse("version " + previous->version + " of " + plan.app + " can't be found again");
    plan.folders = {current};
    plan.actions = this->_packages.keep(installed.package, installed.version, current);
    append(plan.actions, restore);
    return plan;
}
