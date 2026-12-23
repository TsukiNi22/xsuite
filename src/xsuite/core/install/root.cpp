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
##  @file root.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xsuite/core/catalog/catalog.hpp"
#include "xsuite/core/catalog/signed.hpp"
#include "xsuite/core/install/root.hpp"
#include "xsuite/core/bundle/files.hpp"
#include "xsuite/core/source/names.hpp"
#include <x/security/crypto/bytes.hpp>
#include <x/security/crypto/hash.hpp>
#include <system_error>
#include <filesystem>
#include <algorithm>
#include <optional>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <random>
#include <string>
#include <vector>

static constexpr std::uint64_t KEPT_LIMIT = 1024ULL * 1024 * 1024; // bytes of a kept package
static constexpr std::uint64_t SIGNATURE_LIMIT = 64; // Ed25519
static constexpr std::size_t DIGEST_SIZE = 32; // SHA-256

[[noreturn]] static void refuse(const std::string& reason)
{
    throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, reason);
}

// A new folder only root reads and writes, removed with this object
class Stage {
    private:
        std::filesystem::path _folder;

    public:
        // ------------ Function ---------- //
        _nodiscard inline const std::filesystem::path& folder(void) const {return this->_folder;};

        // ------------ Operator ---------- //
        Stage& operator=(const Stage&) = delete;

        // ---------- Constructor --------- //
        explicit Stage(const std::filesystem::path& parent);
        Stage(const Stage&) = delete;

        // ----------- Destructor --------- //
        ~Stage();
};

Stage::Stage(const std::filesystem::path& parent)
{
    std::random_device random;
    std::error_code error;

    this->_folder = parent / ("xsuite-root." + std::to_string(random()) + std::to_string(random()));
    // false: it was already there, so it isn't ours
    if (!std::filesystem::create_directory(this->_folder, error) || error)
        refuse("no private folder can be made in " + parent.string());
    std::filesystem::permissions(this->_folder, std::filesystem::perms::owner_all, error);
    if (!error) return;
    (void)std::filesystem::remove(this->_folder, error);
    refuse("no private folder can be made in " + parent.string());
}

Stage::~Stage()
{
    std::error_code error;

    (void)std::filesystem::remove_all(this->_folder, error);
}

static void say(const x::app::OutputLine& line, const std::string& text)
{
    if (line) line(text);
}

static std::filesystem::path taken(const xsuite::install::RootHost& host, const std::filesystem::path& from,
    const std::filesystem::path& folder, const std::string& name, const std::uint64_t limit)
{
    const std::filesystem::path to = folder / name;

    if (!host.copy(from, to, limit)) refuse("can't be read as a plain file of its size: " + from.string());
    return to;
}

// The first word is a program of the tools folder
static bool run(const xsuite::install::RootHost& host, std::vector<std::string> command, const x::app::OutputLine& line)
{
    command.front() = (host.tools / command.front()).string();
    return host.run({std::move(command), false, false}, line).code == 0;
}

// Only rpm: the packages of the other kinds carry no signature this side can check
static void check_signature(const xsuite::install::RootHost& host, const std::filesystem::path& file)
{
    const x::app::CommandResult result = host.query((host.tools / "rpmkeys").string(),
        {"--define", "_pkgverify_level signature", "--checksig", file.string()});

    if (result.code != 0)
        refuse(file.filename().string() + " is not signed, or signed by a key this computer does not know: nothing installed."
            " Import the key of its publisher (my-universe does), then try again");
}

// Read from a copy, and only the key of xsuite is accepted: the sources and keys of the user count for nothing
static xsuite::catalog::Catalog bundle_catalog(const xsuite::install::RootHost& host, const std::filesystem::path& bundle,
    const std::filesystem::path& folder)
{
    (void)taken(host, bundle / xsuite::catalog::DOCUMENT_FILE, folder, xsuite::catalog::DOCUMENT_FILE, XSUITE_CATALOG_LIMIT);
    (void)taken(host, bundle / xsuite::catalog::SIGNATURE_FILE, folder, xsuite::catalog::SIGNATURE_FILE, SIGNATURE_LIMIT);

    const std::optional<x::suite::SignedDocument> document = xsuite::catalog::read_signed(folder, XSUITE_CATALOG_LIMIT);

    if (!document || !xsuite::catalog::signed_by(*document, {host.key}))
        refuse("the catalog of the bundle is not signed by xsuite: nothing installed");
    return xsuite::catalog::read_catalog(document->content);
}

static std::vector<std::string> repository_command(const xsuite::bundle::Target target, const std::string& package,
    const bool installed)
{
    switch (target) {
        case xsuite::bundle::Target::Dnf:
            if (installed) return {"dnf", "upgrade", "-y", "--refresh", package};
            return {"dnf", "install", "-y", package};
        case xsuite::bundle::Target::Apt:    return {"apt-get", "install", "-y", package};
        case xsuite::bundle::Target::Pacman: return {"pacman", "-Syu", "--noconfirm", "--needed", package};
        default:                             return {};
    }
}

static std::vector<std::string> file_command(const xsuite::bundle::Target target)
{
    switch (target) {
        case xsuite::bundle::Target::Dnf:    return {"dnf", "install", "-y", "--setopt=localpkg_gpgcheck=1"};
        case xsuite::bundle::Target::Apt:    return {"apt-get", "install", "-y"};
        case xsuite::bundle::Target::Pacman: return {"pacman", "-U", "--noconfirm", "--needed"};
        default:                             return {};
    }
}

// true: the repositories of the computer, which check their signatures, gave the package
static bool from_repositories(const xsuite::install::RootHost& host, const xsuite::catalog::Entry& entry,
    const xsuite::catalog::Release& release, const x::app::OutputLine& line)
{
    const std::string& name = entry.manifest.universe;
    const std::string& listed = release.pre ? entry.universe.pre : entry.universe.stable;

    if (listed.empty() || !xsuite::source::is_package_name(name)) return false;

    const std::string package = release.pre ? name + "-pre" : name;
    const std::optional<std::string> before = host.installed(package);

    if (run(host, repository_command(host.target, package, before.has_value()), line)) {
        const std::optional<std::string> after = host.installed(package);

        // "Nothing to do" leaves it as it was: then only the wanted version counts
        if (after && (after != before || *after == release.version || after->starts_with(release.version + "-"))) return true;
    }
    say(line, "the repositories can't give it: the files of the bundle are used");
    return false;
}

// The copies of the files of the release, each the published one
static std::vector<std::string> private_files(const xsuite::install::RootHost& host, const std::filesystem::path& bundle,
    const xsuite::catalog::Entry& entry, const xsuite::catalog::Release& release, const std::filesystem::path& folder)
{
    const std::vector<x::suite::Asset> files = xsuite::bundle::picked(entry, release, host.target);
    std::vector<std::string> copies;

    if (files.empty()) refuse("the bundle holds nothing of " + entry.manifest.name + " for this computer");
    for (const x::suite::Asset& asset: files) {
        const std::optional<x::security::Bytes> digest = x::security::from_hex(asset.sha256);

        // Both are parts of a path
        if (!digest || digest->size() != DIGEST_SIZE || asset.name.empty() || asset.name.front() == '.'
            || asset.name.find('/') != std::string::npos) refuse("not a file of a release: " + asset.name);

        const std::filesystem::path copy = taken(host, bundle / xsuite::bundle::file_in_bundle(asset), folder,
            asset.name, asset.size);
        std::error_code error;

        if (std::filesystem::file_size(copy, error) != asset.size || error || x::security::sha256_file(copy) != *digest)
            refuse(asset.name + " of the bundle is not the published file: nothing installed");
        if (host.target == xsuite::bundle::Target::Dnf) check_signature(host, copy);
        copies.push_back(copy.string());
    }
    return copies;
}

// The kept rpm of this version, first found
static std::optional<std::filesystem::path> kept_file(const std::filesystem::path& folder, const std::string& start)
{
    std::error_code error;

    for (std::filesystem::directory_iterator it(folder, error); !error && it != std::filesystem::directory_iterator(); it.increment(error)) {
        const std::string name = it->path().filename().string();
        if (name.starts_with(start) && name.ends_with(".rpm")) return it->path();
    }
    return std::nullopt;
}

// dnf says "Nothing to do" without failing: what is installed tells whether it happened
static bool went_back(const xsuite::install::RootHost& host, const std::vector<std::string>& command,
    const xsuite::install::RestoreRequest& request, const x::app::OutputLine& line)
{
    return run(host, command, line) && host.installed(request.package) == request.version;
}

static void restore(const xsuite::install::RootHost& host, const xsuite::install::RestoreRequest& request,
    const x::app::OutputLine& line)
{
    std::vector<std::string> change = {"dnf", request.current == request.package ? "downgrade" : "swap", "-y"};
    std::vector<std::string> command = change;

    if (request.current != request.package) command.push_back(request.current);
    command.push_back(request.package + "-" + request.version);
    if (went_back(host, command, request, line)) return;

    const std::optional<std::filesystem::path> kept = kept_file(request.folder, request.package + "-" + request.version + ".");

    if (!kept) refuse("the repositories don't have this version any more, and no file of it was kept");
    say(line, "the repositories can't give it: the kept file is used");

    const Stage work(host.stage);
    const std::filesystem::path copy = taken(host, *kept, work.folder(), "kept.rpm", KEPT_LIMIT);

    check_signature(host, copy);

    const x::app::CommandResult named = host.query((host.tools / "rpm").string(),
        {"-qp", "--qf", "%{NAME} %{VERSION}-%{RELEASE}", copy.string()});

    if (named.code != 0 || named.output != request.package + " " + request.version)
        refuse("the kept file is not " + request.package + " " + request.version + ": nothing installed");
    change.push_back("--setopt=localpkg_gpgcheck=1");
    if (request.current != request.package) change.push_back(request.current);
    change.push_back(copy.string());
    if (!went_back(host, change, request, line)) refuse("the package manager did not go back to " + request.version);
}

xsuite::install::Outcome xsuite::install::root_bundle(const xsuite::install::BundleRequest& request,
    const xsuite::install::RootHost& host, const x::app::OutputLine& line)
{
    xsuite::install::Outcome outcome;

    try {
        if (!xsuite::source::is_package_name(request.app) || !xsuite::source::is_version_text(request.version))
            refuse("not an application and its version");

        std::vector<std::string> command = file_command(host.target);

        if (command.empty()) refuse("a bundle is not installed with root on this computer");

        const Stage work(host.stage);
        const xsuite::catalog::Catalog catalog = bundle_catalog(host, request.bundle, work.folder());
        const xsuite::catalog::Entry* entry = xsuite::catalog::find_entry(catalog, request.app);

        if (entry == nullptr) refuse(request.app + " is not in the catalog of the bundle");

        const auto release = std::find_if(entry->releases.begin(), entry->releases.end(),
            [&request](const xsuite::catalog::Release& item) {return item.version == request.version;});

        if (release == entry->releases.end()) refuse(request.app + " " + request.version + " is not in the catalog of the bundle");
        if (!from_repositories(host, *entry, *release, line)) {
            const std::vector<std::string> copies = private_files(host, request.bundle, *entry, *release, work.folder());

            command.insert(command.end(), copies.begin(), copies.end());
            if (!run(host, command, line)) refuse("the package manager did not install the files of the bundle");
        }
        outcome.ok = true;
    } catch (const utils::exception::IException& e) {
        outcome.message = e.info();
    } catch (const std::filesystem::filesystem_error& e) {
        outcome.message = e.what();
    }
    return outcome;
}

xsuite::install::Outcome xsuite::install::root_restore(const xsuite::install::RestoreRequest& request,
    const xsuite::install::RootHost& host, const x::app::OutputLine& line)
{
    xsuite::install::Outcome outcome;

    try {
        if (!xsuite::source::is_package_name(request.current) || !xsuite::source::is_package_name(request.package)
            || !xsuite::source::is_version_text(request.version)) refuse("not packages and a version");
        if (host.target != xsuite::bundle::Target::Dnf) refuse("no kept file is installed with root on this computer");
        restore(host, request, line);
        outcome.ok = true;
    } catch (const utils::exception::IException& e) {
        outcome.message = e.info();
    } catch (const std::filesystem::filesystem_error& e) {
        outcome.message = e.what();
    }
    return outcome;
}
