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
##  @file arguments.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#define _Arguments
#include <utils/utils.hpp>
#include "xsuite/ui/cli/arguments.hpp"
#include <x/app/cli/common.hpp>
#include <optional>
#include <utility>
#include <vector>
#include <string>

// Ids of the words of the commands, apart from the ones of their values
static const std::string WORD = "word-";

struct Command {
    std::string id; // of the usage
    std::string name; // shown by the help
    std::vector<std::string> words; // literal ones, all mandatory
    std::vector<std::pair<std::string, bool>> values; // positional id, mandatory
    std::vector<std::string> flags;
    std::string description;
};

static const std::vector<Command>& commands(void)
{
    static const std::vector<Command> list = {
        {"open", "[--tty|--gui|--web]", {}, {}, {"tty", "gui", "web", "port", "no-open", "doctor", "json", "version", "completion"},
            "Open the terminal interface, the window or the local web page"},
        {"list", "list", {"list"}, {}, {"json"}, "Applications of the catalog and what is installed"},
        {"outdated", "outdated", {"outdated"}, {}, {"json"}, "Installed applications with a newer release"},
        {"info", "info <app>", {"info"}, {{"app", true}}, {"json"}, "Versions and links of an application"},
        {"status", "status [app]", {"status"}, {{"app", false}}, {"json"},
            "Running, service, errors and disk size of the installed applications"},
        {"changelog", "changelog <app>", {"changelog"}, {{"app", true}}, {}, "What changed since the installed version"},
        {"refresh", "refresh", {"refresh"}, {}, {}, "Fetch the catalog now"},
        {"install", "install <app>", {"install"}, {{"app", true}}, {"source", "yes", "dry-run"},
            "Install an application, the commands shown first"},
        {"update", "update [app]", {"update"}, {{"app", false}}, {"all", "yes", "dry-run"},
            "Update one application, or all with --all"},
        {"remove", "remove <app>", {"remove"}, {{"app", true}}, {"yes", "dry-run"}, "Remove an application"},
        {"rollback", "rollback <app>", {"rollback"}, {{"app", true}}, {"yes", "dry-run"}, "Go back to the previous version"},
        {"channel", "channel <app> <stable|pre>", {"channel"}, {{"app", true}, {"channel", true}}, {},
            "Follow the stable releases or the pre-releases"},
        {"launch", "launch <app>", {"launch"}, {{"app", true}}, {"detach"}, "Start an installed application"},
        {"policy", "policy [app] [mode]", {"policy"}, {{"app", false}, {"mode", false}}, {"at", "yes"},
            "Show or choose how updates happen: manual, notify, scheduled, triggered, automatic"},
        {"agent-run", "agent run", {"agent", "run"}, {}, {"all"}, "One background check of the policies (timer)"},
        {"agent-watch", "agent watch", {"agent", "watch"}, {}, {}, "Keep the automatic applications up to date (service)"},
        {"source-list", "source list", {"source", "list"}, {}, {}, "Catalog sources"},
        {"source-add", "source add <name> <url> <key-file>", {"source", "add"},
            {{"source-name", true}, {"url", true}, {"key-file", true}}, {"yes"}, "Add a catalog source, signed with this key"},
        {"source-remove", "source remove <name>", {"source", "remove"}, {{"source-name", true}}, {}, "Remove an added source"},
        {"bundle-status", "bundle status", {"bundle", "status"}, {}, {}, "The offline bundle in use and what it holds"},
        {"bundle-create", "bundle create <folder>", {"bundle", "create"}, {{"folder", true}}, {"for", "apps", "limit"},
            "Put the signed catalog and the release files in a folder, to install without network"},
        {"bundle-use", "bundle use <folder>", {"bundle", "use"}, {{"folder", true}}, {}, "Install from the bundle of a folder"},
        {"bundle-forget", "bundle forget", {"bundle", "forget"}, {}, {}, "Stop using the chosen bundle, its folder kept"},
        {"misc", "misc [action] [target] [names]", {"misc"}, {{"action", false}, {"target", false}, {"names", false}},
            {"yes", "dry-run", "json"}, "Miscellaneous: ai-utils, libutils, libx and code mode, their state and changes"},
        {"manifest-check", "manifest check [file]", {"manifest", "check"}, {{"file", false}}, {"json"},
            "Check a manifest, ./xsuite.toml without a file"},
        {"catalog-refresh", "catalog refresh", {"catalog", "refresh"}, {}, {"sources", "fallback", "snapshot", "key"},
            "Read the repositories into the snapshot of the catalog (network)"},
        {"catalog-build", "catalog build", {"catalog", "build"}, {}, {"snapshot", "output", "next-key"},
            "Build the catalog of the snapshot, without network"},
        {"catalog-verify", "catalog verify <file>", {"catalog", "verify"}, {{"file", true}}, {"key"},
            "Check the signature and the content of a catalog"},
        {"asset-fetch", "asset fetch <url> <sha256> <size> <file>", {"asset", "fetch"},
            {{"url", true}, {"sha256", true}, {"size", true}, {"file", true}}, {}, "Download a release file and check it"},
        {"root-install", "root install <bundle> <app> <release>", {"root", "install"},
            {{"folder", true}, {"app", true}, {"release", true}}, {}, "Run by xsuite with root: install from a bundle"},
        {"root-restore", "root restore <folder> <current> <package> <release>", {"root", "restore"},
            {{"folder", true}, {"current", true}, {"package", true}, {"release", true}}, {},
            "Run by xsuite with root: go back to a kept package"},
    };

    return list;
}

static std::optional<std::string> any_value(const std::string&)
{
    return std::nullopt;
}

static void add_value_flag(utils::arguments::ArgParser& parser, const std::string& name, const std::string& value,
    const std::string& description)
{
    parser.setFlag(name, {"", "", name, ""}, {{value, true, any_value}}, description);
}

void xsuite::cli::declare_commands(utils::arguments::ArgParser& parser)
{
    x::app::add_common_flags(parser, x::app::CommonFlag::Tty | x::app::CommonFlag::Gui | x::app::CommonFlag::Web | x::app::CommonFlag::Json | x::app::CommonFlag::Doctor | x::app::CommonFlag::Completion
        | x::app::CommonFlag::Version);
    parser.setFlag("yes", {"y", "", "yes", ""}, {}, "Accept without being asked");
    parser.setFlag("dry-run", {"n", "", "dry-run", ""}, {}, "Show what would run, change nothing");
    parser.setFlag("all", {"a", "", "all", ""}, {}, "Every installed application with an update");
    parser.setFlag("source", {"", "", "source", ""}, {}, "Build from the sources instead of installing a package");
    parser.setFlag("detach", {"d", "", "detach", ""}, {}, "Leave the application running on its own");
    add_value_flag(parser, "at", "time", "Time of the scheduled updates: HH:MM, or \"mon HH:MM\"");
    add_value_flag(parser, "port", "number", "Port of the web page on the loopback address (default: a free one)");
    parser.setFlag("no-open", {"", "", "no-open", ""}, {}, "Only print the address of the web page");
    add_value_flag(parser, "sources", "file", "Repositories of the catalog (default: catalog/sources.toml)");
    add_value_flag(parser, "fallback", "folder", "Manifests of the repositories which have none yet");
    add_value_flag(parser, "snapshot", "file", "Snapshot of the catalog (default: catalog/snapshot.json)");
    add_value_flag(parser, "output", "folder", "Folder of the built catalog (default: dist/catalog)");
    add_value_flag(parser, "key", "file", "Public key, PEM, instead of the built-in one");
    add_value_flag(parser, "next-key", "file", "Public key announced to replace the signing one");
    add_value_flag(parser, "for", "target", "Computer of the bundle: dnf, apt, pacman, windows or android (default: this one)");
    add_value_flag(parser, "apps", "names", "Applications of the bundle, comma separated (default: every small one)");
    add_value_flag(parser, "limit", "megabytes", "Size over which an application is left to the network (default: 20)");
    parser.setOption("folder", "folder", any_value, "A folder");
    parser.setOption("file", "file", any_value, "A file");
    parser.setOption("app", "app", any_value, "Name of an application, see 'list'");
    parser.setOption("source-name", "name", any_value, "Name of a source");
    parser.setOption("channel", "channel", any_value, "'stable' or 'pre'");
    parser.setOption("mode", "mode", any_value, "'manual', 'notify', 'scheduled', 'triggered' or 'automatic'");
    parser.setOption("url", "url", any_value, "Address of the catalog, https");
    parser.setOption("key-file", "key-file", any_value, "Public key of the source, PEM");
    parser.setOption("current", "current", any_value, "Package installed now");
    parser.setOption("package", "package", any_value, "Name of a package");
    parser.setOption("release", "version", any_value, "A version");
    parser.setOption("sha256", "sha256", any_value, "Expected digest of the file");
    parser.setOption("size", "bytes", any_value, "Expected size of the file");
    parser.setOption("action", "action", any_value,
        "Of misc: a tool, 'gain', 'history', 'install', 'update', 'remove', 'hide', 'show' or 'undo'");
    parser.setOption("target", "target", any_value,
        "Of misc: 'ai-utils', 'libutils', 'libx' or 'code-mode'; the servers of hide and show; the entry of undo");
    parser.setOption("names", "names", any_value, "Of misc: rows of the tool, comma separated");

    for (const Command& command: commands()) {
        std::vector<std::pair<std::string, bool>> ids;

        for (const std::string& word: command.words) {
            if (!parser.getOptions().contains(WORD + word)) parser.setOption(WORD + word, word);
            ids.emplace_back(WORD + word, true);
        }
        ids.insert(ids.end(), command.values.begin(), command.values.end());
        for (const std::string& flag: command.flags)
            ids.emplace_back(flag, false);
        // Unordered: the flags are accepted anywhere
        parser.setUsage(command.id, command.name, false, ids, command.description);
    }
}

xsuite::cli::Arguments xsuite::cli::read_arguments(const utils::arguments::ParsedUsages& parsed)
{
    xsuite::cli::Arguments arguments;

    if (parsed.empty()) return arguments;
    arguments.common = x::app::read_common(parsed);
    arguments.command = parsed.front().id;
    for (const auto &[id, option, values]: parsed.front().arguments) {
        if (!option) arguments.flags[id] = values.empty() ? "" : values.front();
        else if (!id.starts_with(WORD) && !values.empty()) arguments.targets.push_back(values.front());
    }
    return arguments;
}

std::string xsuite::cli::flag_value(const xsuite::cli::Arguments& arguments, const std::string& name, const std::string& fallback)
{
    const std::map<std::string, std::string>::const_iterator value = arguments.flags.find(name);

    return value == arguments.flags.end() ? fallback : value->second;
}

x::app::Completion xsuite::cli::completion_words(void)
{
    x::app::Completion completion{"xsuite", {}, {}};

    for (const Command& command: commands()) {
        if (command.words.empty()) continue;
        const std::string& first = command.words.front();
        if (completion.commands.empty() || completion.commands.back() != first) completion.commands.push_back(first);
    }
    completion.values["completion"] = {"bash", "zsh", "fish"};
    return completion;
}
