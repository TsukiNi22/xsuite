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
##  @file app_commands.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsuite/core/catalog/catalog.hpp"
#include "xsuite/ui/cli/app_commands.hpp"
#include "xsuite/ui/cli/arguments.hpp"
#include "xsuite/ui/runtime_text.hpp"
#include "xsuite/ui/cli/common.hpp"
#include "xsuite/ui/present.hpp"
#include <x/app/settings/access.hpp>
#include <x/app/doctor/Doctor.hpp>
#include <x/term/text/layout.hpp>
#include <x/app/paths/files.hpp>
#include <x/design/Texts.hpp>
#include <x/suite/doctor.hpp>
#include <algorithm>
#include <optional>
#include <string>
#include <vector>

static constexpr int GAP = 2; // spaces between the columns

// The command line is in English, like its help
static x::design::Texts english(void)
{
    x::design::Texts texts(x::design::Language::En);

    xsuite::ui::add_texts(texts);
    xsuite::ui::add_runtime_texts(texts);
    return texts;
}

static void print_table(const std::vector<std::vector<std::string>>& rows, std::ostream& out)
{
    std::vector<int> widths;

    for (const std::vector<std::string>& row: rows) {
        widths.resize(std::max(widths.size(), row.size()), 0);
        for (std::size_t i = 0; i < row.size(); ++i)
            widths[i] = std::max(widths[i], x::term::text_width(row[i]));
    }
    for (const std::vector<std::string>& row: rows) {
        for (std::size_t i = 0; i < row.size(); ++i)
            out << (i + 1 == row.size() ? row[i] : x::term::pad_text(row[i], widths[i] + GAP));
        out << std::endl;
    }
}

static int print_views(const std::vector<xsuite::status::AppView>& views, const bool json, const std::string& nothing,
    std::ostream& out)
{
    if (json) {
        x::app::Value apps = x::app::Value::array();
        for (const xsuite::status::AppView& view: views)
            apps.push_back(xsuite::ui::view_json(view));
        out << x::app::Value({{"apps", apps}}).dump(2) << std::endl;
        return OK;
    }
    if (views.empty()) {
        out << nothing << std::endl;
        return OK;
    }

    const x::design::Texts texts = english();
    std::vector<std::vector<std::string>> rows = {{"NAME", "KIND", "INSTALLED", "LATEST", "STATE"}};
    for (const xsuite::status::AppView& view: views)
        rows.push_back({view.entry.manifest.name, xsuite::catalog::kind_name(view.entry.kind), xsuite::ui::installed_text(view),
            view.latest.empty() ? "-" : view.latest, xsuite::ui::state_text(view.state, texts)});
    print_table(rows, out);
    return OK;
}

int xsuite::cli::run_list(xsuite::ui::Context& context, const xsuite::cli::Arguments& arguments, const xsuite::cli::Streams& streams)
{
    xsuite::cli::prepare(context, streams);
    return print_views(context.hub().views(), arguments.common.json, "No application in the catalog.", streams.out);
}

int xsuite::cli::run_outdated(xsuite::ui::Context& context, const xsuite::cli::Arguments& arguments, const xsuite::cli::Streams& streams)
{
    xsuite::cli::prepare(context, streams);

    std::vector<xsuite::status::AppView> outdated;
    for (const xsuite::status::AppView& view: context.hub().views()) {
        if (view.state == xsuite::status::State::Outdated) outdated.push_back(view);
    }
    return print_views(outdated, arguments.common.json, "Everything installed is up to date.", streams.out);
}

static std::vector<std::string> status_row(const xsuite::status::AppView& view, const xsuite::status::Runtime& runtime,
    const x::design::Texts& texts)
{
    const std::string service = xsuite::ui::service_text(runtime, texts);

    return {view.entry.manifest.name, view.installed->version, texts.get(runtime.running ? "value.yes" : "value.no"),
        service.empty() ? "-" : service, runtime.size ? xsuite::ui::size_text(*runtime.size) : "-",
        std::to_string(runtime.issues.size())};
}

// Every installed application, or the named one even when it isn't
static std::vector<xsuite::status::AppView> asked_views(xsuite::ui::Context& context, const xsuite::cli::Arguments& arguments)
{
    if (!arguments.targets.empty()) return {xsuite::cli::require_view(context, arguments)};

    std::vector<xsuite::status::AppView> installed;

    for (const xsuite::status::AppView& view: context.hub().views()) {
        if (view.installed) installed.push_back(view);
    }
    return installed;
}

int xsuite::cli::run_status(xsuite::ui::Context& context, const xsuite::cli::Arguments& arguments, const xsuite::cli::Streams& streams)
{
    xsuite::cli::prepare(context, streams);

    const x::design::Texts texts = english();
    std::vector<std::vector<std::string>> rows = {{"NAME", "VERSION", "RUNNING", "SERVICE", "SIZE", "ERRORS"}};
    std::vector<std::string> issues;
    x::app::Value apps = x::app::Value::array();

    for (const xsuite::status::AppView& view: asked_views(context, arguments)) {
        const xsuite::status::Runtime runtime = context.runtime(view);
        x::app::Value value = xsuite::ui::view_json(view);

        value["status"] = xsuite::ui::runtime_json(runtime);
        apps.push_back(value);
        if (!view.installed) continue;
        rows.push_back(status_row(view, runtime, texts));
        for (const xsuite::status::Issue& issue: runtime.issues)
            issues.push_back(view.entry.manifest.name + ": " + xsuite::ui::issue_text(issue, texts));
    }
    if (arguments.common.json) {
        streams.out << x::app::Value({{"apps", apps}}).dump(2) << std::endl;
        return OK;
    }
    if (rows.size() == 1) {
        streams.out << "Nothing installed." << std::endl;
        return OK;
    }
    print_table(rows, streams.out);
    for (const std::string& line: issues)
        streams.out << line << std::endl;
    return OK;
}

int xsuite::cli::run_info(xsuite::ui::Context& context, const xsuite::cli::Arguments& arguments, const xsuite::cli::Streams& streams)
{
    xsuite::cli::prepare(context, streams);
    const xsuite::status::AppView view = xsuite::cli::require_view(context, arguments);

    if (arguments.common.json) {
        streams.out << xsuite::ui::view_json(view).dump(2) << std::endl;
        return OK;
    }
    streams.out << view.entry.manifest.name << std::endl;
    const x::design::Texts texts = english();
    for (const std::string& line: xsuite::ui::detail_lines(view, texts))
        streams.out << line << std::endl;
    for (const std::string& line: xsuite::ui::runtime_lines(view, context.runtime(view), texts))
        streams.out << line << std::endl;
    return OK;
}

int xsuite::cli::run_changelog(xsuite::ui::Context& context, const xsuite::cli::Arguments& arguments, const xsuite::cli::Streams& streams)
{
    xsuite::cli::prepare(context, streams);
    for (const std::string& line: xsuite::ui::changelog_lines(xsuite::cli::require_view(context, arguments), english()))
        streams.out << line << std::endl;
    return OK;
}

int xsuite::cli::run_refresh(xsuite::ui::Context& context, const xsuite::cli::Streams& streams)
{
    xsuite::cli::print_problems(context.problems(), streams.err);
    const std::vector<std::string> problems = context.hub().refresh();

    xsuite::cli::print_problems(problems, streams.err);
    if (!problems.empty()) return KO;
    streams.out << "Catalog fetched: " << context.hub().catalog().catalog.entries.size() << " applications and libraries." << std::endl;
    return OK;
}

static int add_source(xsuite::ui::Context& context, const xsuite::cli::Arguments& arguments, const xsuite::cli::Streams& streams)
{
    const std::optional<std::string> key = x::app::read_file(arguments.targets.at(2), 4096);

    if (!key)
        throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "no key file: " + arguments.targets.at(2));
    const xsuite::catalog::Source source = {arguments.targets.at(0), arguments.targets.at(1), *key};

    context.settings().addSource(source);
    // What a source lists can be installed: it is shown, and accepted by hand
    streams.out << "New source '" << source.name << "': " << source.url << std::endl;
    streams.out << "Applications of this source are installed like the others once their catalog is signed with:" << std::endl;
    streams.out << source.key;
    if (!arguments.flags.contains("yes")) {
        if (!streams.interactive) {
            streams.err << "xsuite: not added, pass --yes to accept it" << std::endl;
            return KO;
        }
        streams.out << "Add it? [y/N] " << std::flush;
        std::string answer;
        if (!std::getline(streams.in, answer) || (answer != "y" && answer != "Y")) {
            streams.out << "Not added." << std::endl;
            return KO;
        }
    }
    context.settings().save();
    streams.out << "Added, 'xsuite refresh' reads it." << std::endl;
    return OK;
}

int xsuite::cli::run_source(xsuite::ui::Context& context, const xsuite::cli::Arguments& arguments, const xsuite::cli::Streams& streams)
{
    xsuite::cli::print_problems(context.problems(), streams.err);
    // The settings of an invalid file are not written over
    if (!context.problems().empty() && arguments.command != "source-list") return KO;
    if (arguments.command == "source-add") return add_source(context, arguments, streams);
    if (arguments.command == "source-remove") {
        const std::string& name = arguments.targets.at(0);
        if (!context.settings().removeSource(name))
            throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "no source named '" + name + "'");
        context.settings().save();
        streams.out << "Source '" << name << "' removed." << std::endl;
        return OK;
    }

    std::vector<std::vector<std::string>> rows = {{"NAME", "URL"}, {"(built in)", xsuite::catalog::builtin_source().url}};
    for (const xsuite::catalog::Source& source: context.settings().sources())
        rows.push_back({source.name, source.url});
    print_table(rows, streams.out);
    return OK;
}

int xsuite::cli::run_doctor(xsuite::ui::Context& context, const xsuite::cli::Arguments& arguments, const xsuite::cli::Streams& streams)
{
    x::app::Doctor doctor;

    x::suite::add_checks(doctor);
    doctor.add("package manager", [&context](void) {
        const std::string name = context.packages().name();
        if (name.empty())
            return x::app::CheckResult{x::app::Health::Warning, "none of dnf, apt, pacman", "installed packages can't be read"};
        return x::app::CheckResult{x::app::Health::Ok, name, ""};
    });
    doctor.add("settings", [&context](void) {
        if (!context.problems().empty()) return x::app::CheckResult{x::app::Health::Failure, context.problems().front(), "fix or remove the file"};
        return x::app::CheckResult{x::app::Health::Ok, context.settings().file().string(), ""};
    });
    doctor.add("catalog", [&context](void) {
        const xsuite::catalog::Loaded& loaded = context.hub().catalog();
        if (loaded.empty) return x::app::CheckResult{x::app::Health::Warning, "never fetched", "run 'xsuite refresh'"};
        if (loaded.expired) return x::app::CheckResult{x::app::Health::Warning, "out of date", "run 'xsuite refresh'"};
        return x::app::CheckResult{x::app::Health::Ok, std::to_string(loaded.catalog.entries.size()) + " entries", ""};
    });

    const std::vector<x::app::Finding> findings = doctor.run();
    if (arguments.common.json) streams.out << x::app::report_json(findings).dump(2) << std::endl;
    else streams.out << x::app::report_text(findings);
    return x::app::healthy(findings) ? OK : KO;
}
