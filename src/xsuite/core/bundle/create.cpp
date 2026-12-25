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
##  @file create.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsuite/core/catalog/catalog.hpp"
#include "xsuite/core/bundle/create.hpp"
#include "xsuite/core/bundle/Bundle.hpp"
#include "xsuite/core/bundle/files.hpp"
#include <x/suite/update/update.hpp>
#include <x/app/paths/files.hpp>
#include <system_error>
#include <filesystem>
#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>
#include <set>

static constexpr const char* HUB = "xsuite";
static constexpr const char* NOTICE = "README.txt";
static constexpr std::size_t DIGEST_LENGTH = 64; // sha256 in hexadecimal

// What an application puts in the bundle
struct Choice {
    std::string name;
    std::vector<x::suite::Asset> files;
    bool always = false; // the libraries and the hub
};

// A folder made here, or an empty one: nothing else is written over
static void check_folder(const std::filesystem::path& folder)
{
    std::error_code error;

    for (std::filesystem::directory_iterator it(folder, error); !error && it != std::filesystem::directory_iterator(); it.increment(error)) {
        const std::string name = it->path().filename().string();
        if (name != "files" && name != NOTICE && name != xsuite::catalog::DOCUMENT_FILE && name != xsuite::catalog::SIGNATURE_FILE)
            throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument,
                "not an empty folder nor a bundle: " + folder.string());
    }
}

static bool is_digest(const std::string& name)
{
    return name.size() == DIGEST_LENGTH && name.find_first_not_of("0123456789abcdef") == std::string::npos;
}

// The files of an older run: only the folders named by a digest, as create makes them
static std::size_t drop_former(const std::filesystem::path& folder, const std::set<std::string>& kept)
{
    std::vector<std::filesystem::path> former;
    std::size_t removed = 0;
    std::error_code error;

    for (std::filesystem::directory_iterator it(folder / "files", error); !error && it != std::filesystem::directory_iterator(); it.increment(error)) {
        const std::string name = it->path().filename().string();

        if (is_digest(name) && !kept.contains(name)) former.push_back(it->path());
    }
    for (const std::filesystem::path& path: former) {
        (void)std::filesystem::remove_all(path, error);
        if (!error) ++removed;
    }
    return removed;
}

static std::uint64_t total_size(const std::vector<x::suite::Asset>& files)
{
    std::uint64_t total = 0;

    for (const x::suite::Asset& file: files)
        total += file.size;
    return total;
}

static std::vector<Choice> choices(const xsuite::catalog::Catalog& catalog, const xsuite::bundle::Request& request)
{
    std::vector<Choice> list;

    for (const xsuite::catalog::Entry& entry: catalog.entries) {
        const xsuite::catalog::Release* release = xsuite::catalog::latest_release(entry, xsuite::catalog::Channel::Stable);
        Choice choice;

        choice.name = entry.manifest.name;
        choice.always = entry.kind == xsuite::catalog::Kind::Library || choice.name == HUB;
        if (release != nullptr) choice.files = xsuite::bundle::picked(entry, *release, request.target);
        list.push_back(std::move(choice));
    }
    return list;
}

// Throws for a named application which can't be put in
static void check_named(const std::vector<Choice>& list, const xsuite::bundle::Request& request)
{
    for (const std::string& name: request.apps) {
        const auto it = std::find_if(list.begin(), list.end(), [&name](const Choice& choice) {return choice.name == name;});

        if (it == list.end() || it->files.empty())
            throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument,
                "no file of '" + name + "' for " + xsuite::bundle::target_name(request.target));
    }
}

static bool is_wanted(const Choice& choice, const xsuite::bundle::Request& request)
{
    if (choice.files.empty()) return false;
    if (choice.always) return true;
    if (!request.apps.empty()) return std::ranges::find(request.apps, choice.name) != request.apps.end();
    return total_size(choice.files) <= request.limit;
}

// How to install the hub from the folder, on a computer without network
static std::string notice(const std::vector<Choice>& list, const xsuite::bundle::Target target)
{
    const std::string unsigned_note = "Nothing checks a signature of these files: only use a bundle you made or trust.\n"
        "Run in this folder:\n\n";
    std::string files;
    std::string text = "Offline bundle of xsuite for " + xsuite::bundle::target_name(target) + ".\n\n";

    for (const Choice& choice: list) {
        if (!choice.always) continue;
        for (const x::suite::Asset& file: choice.files)
            files += " ./" + xsuite::bundle::file_in_bundle(file).generic_string();
    }
    if (files.empty()) return text + "No package of xsuite in this bundle.\n";
    switch (target) {
        case xsuite::bundle::Target::Dnf:
            text += "Run in this folder (an unsigned package is refused):\n\n    sudo dnf install --setopt=localpkg_gpgcheck=1" + files + "\n";
            break;
        case xsuite::bundle::Target::Apt:    text += unsigned_note + "    sudo apt-get install" + files + "\n"; break;
        case xsuite::bundle::Target::Pacman: text += unsigned_note + "    sudo pacman -U" + files + "\n"; break;
        case xsuite::bundle::Target::Android: return text + "These files go in the assets of the Android application.\n";
        default:                             text += "Unpack these archives, then run xsuite.exe:\n\n   " + files + "\n"; break;
    }
    return text + "\nThen:\n\n    xsuite bundle use <this folder>\n";
}

xsuite::bundle::Report xsuite::bundle::create(const std::filesystem::path& folder, const x::suite::SignedDocument& document,
    const xsuite::catalog::Catalog& catalog, const xsuite::bundle::Request& request, const x::suite::Download& download)
{
    const std::vector<Choice> list = choices(catalog, request);
    const xsuite::bundle::Bundle bundle(folder);
    xsuite::bundle::Report report;
    std::set<std::string> kept;

    check_folder(folder);
    check_named(list, request);
    for (const Choice& choice: list) {
        if (!is_wanted(choice, request)) {
            report.skipped.push_back(choice.name);
            continue;
        }
        for (const x::suite::Asset& file: choice.files) {
            if (!bundle.holds(file)) x::suite::download_asset(file, folder / xsuite::bundle::file_in_bundle(file), download);
            kept.insert(file.sha256);
        }
        report.apps.push_back(choice.name);
        report.bytes += total_size(choice.files);
    }
    // Written last: an interrupted bundle is not taken for a whole one
    x::app::write_file(folder / NOTICE, notice(list, request.target), x::app::Access::Shared);
    x::app::write_file(folder / xsuite::catalog::SIGNATURE_FILE, document.signature, x::app::Access::Shared);
    x::app::write_file(folder / xsuite::catalog::DOCUMENT_FILE, document.content, x::app::Access::Shared);
    report.removed = drop_former(folder, kept);
    return report;
}
