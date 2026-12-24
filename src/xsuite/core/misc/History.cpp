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
##  @file History.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/core/misc/History.hpp"
#include "xsuite/core/misc/read.hpp"
#include <x/app/paths/files.hpp>
#include <system_error>
#include <filesystem>
#include <algorithm>
#include <optional>
#include <cstddef>
#include <chrono>
#include <format>
#include <string>
#include <vector>

static constexpr std::size_t ENTRIES = 50; // the older ones are dropped
static constexpr const char* MANIFEST = "manifest.json";

// What is at a path
struct Seen {
    std::string kind = "absent"; // "file", "link"
    std::string target; // of a link
    std::string content; // of what is reached
    unsigned int mode = 0600;
};

static Seen look(const std::filesystem::path& path)
{
    std::error_code error;
    Seen seen;

    if (std::filesystem::is_symlink(path, error)) {
        seen.kind = "link";
        seen.target = std::filesystem::read_symlink(path, error).string();
    } else if (std::filesystem::is_regular_file(path, error)) {
        seen.kind = "file";
    } else {
        return seen;
    }
    seen.content = x::app::read_file(path).value_or("");
    const std::filesystem::file_status status = std::filesystem::status(path, error);
    if (!error) seen.mode = static_cast<unsigned int>(status.permissions() & std::filesystem::perms::mask);
    return seen;
}

static bool same(const Seen& a, const Seen& b)
{
    return a.kind == b.kind && a.target == b.target && a.content == b.content;
}

// The state of one side of a file of an entry, its content is a copy beside the manifest
static Seen saved(const std::filesystem::path& entry, const x::app::Value& file, const std::string& side, const std::size_t index)
{
    Seen seen;

    if (!file.contains(side) || !file[side].is_object()) return seen;
    seen.kind = file[side].value("kind", "absent");
    seen.target = file[side].value("target", "");
    seen.mode = file[side].value("mode", 0600u);
    if (seen.kind != "absent") seen.content = x::app::read_file(entry / side / std::to_string(index)).value_or("");
    return seen;
}

static x::app::Value store(const std::filesystem::path& entry, const std::filesystem::path& path,
    const std::string& side, const std::size_t index)
{
    const Seen seen = look(path);
    x::app::Value value = x::app::Value::object();

    value["kind"] = seen.kind;
    value["target"] = seen.target;
    value["mode"] = seen.mode;
    if (seen.kind != "absent") x::app::write_file(entry / side / std::to_string(index), seen.content);
    return value;
}

// Puts a path back as it was
static void put_back(const std::filesystem::path& path, const Seen& before)
{
    const Seen current = look(path);
    std::error_code error;

    if (same(current, before)) return;
    if (before.kind == "absent") {
        if (current.kind != "absent") std::filesystem::remove(path);
        return;
    }
    if (before.kind == "link") {
        if (current.kind != "link" || current.target != before.target) {
            (void)std::filesystem::remove(path);
            std::filesystem::create_symlink(before.target, path);
        }
        // A linked configuration gets its content back; a linked text or script belongs to where it points
        if (path.extension() == ".json" && look(path).content != before.content) x::app::write_file(path, before.content);
    } else {
        if (current.kind == "link") (void)std::filesystem::remove(path); // never written through
        x::app::write_file(path, before.content);
    }
    std::filesystem::permissions(path, static_cast<std::filesystem::perms>(before.mode), error);
}

static x::app::Value actions_value(const xsuite::source::Actions& actions)
{
    x::app::Value list = x::app::Value::array();

    for (const xsuite::source::Action& action: actions)
        list.push_back({{"command", action.command}, {"root", action.root}, {"optional", action.optional}});
    return list;
}

static xsuite::source::Actions actions_of(const x::app::Value& data, const std::string& name)
{
    xsuite::source::Actions actions;

    if (!data.contains(name) || !data[name].is_array()) return actions;
    for (const x::app::Value& item: data[name]) {
        if (!item.is_object() || !item.contains("command") || !item["command"].is_array()) continue;
        xsuite::source::Action action{{}, item.value("root", false), item.value("optional", false)};
        for (const x::app::Value& word: item["command"])
            if (word.is_string()) action.command.push_back(word.get<std::string>());
        if (!action.command.empty()) actions.push_back(std::move(action));
    }
    return actions;
}

static std::string operation_word(const xsuite::misc::Operation operation)
{
    switch (operation) {
        case xsuite::misc::Operation::Install: return "install";
        case xsuite::misc::Operation::Update:  return "update";
        case xsuite::misc::Operation::Remove:  return "remove";
        case xsuite::misc::Operation::Hide:    return "hide";
        case xsuite::misc::Operation::Show:    return "show";
        default:                               return "undo";
    }
}

static void save_manifest(const std::filesystem::path& entry, const x::app::Value& data)
{
    x::app::write_file(entry / MANIFEST, data.dump(4));
}

std::vector<std::string> xsuite::misc::History::ids_(void) const
{
    std::vector<std::string> ids;
    std::error_code error;

    for (const std::filesystem::directory_entry& entry: std::filesystem::directory_iterator(this->_folder, error))
        if (entry.is_directory(error)) ids.push_back(entry.path().filename().string());
    std::sort(ids.begin(), ids.end()); // they start with their date
    return ids;
}

std::filesystem::path xsuite::misc::History::entry_(const std::string& id) const
{
    const std::vector<std::string> ids = this->ids_();

    if (std::find(ids.begin(), ids.end(), id) == ids.end())
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument,
            "nothing in the history is called '" + id + "'");
    return this->_folder / id;
}

std::string xsuite::misc::History::save(const xsuite::misc::Change& change)
{
    const std::chrono::sys_seconds now = std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now());
    const std::string date = std::format("{:%Y%m%d-%H%M%S}", now);
    std::vector<std::string> ids = this->ids_();
    std::size_t number = 0;
    std::string id;

    x::app::make_private_folder(this->_folder);
    do id = std::format("{}-{:02}", date, number++);
    while (std::filesystem::exists(this->_folder / id));

    const std::filesystem::path entry = this->_folder / id;
    x::app::Value data = x::app::Value::object();

    x::app::make_private_folder(entry);
    x::app::make_private_folder(entry / "before");
    x::app::make_private_folder(entry / "after");
    data["tool"] = static_cast<int>(change.request.tool);
    data["operation"] = operation_word(change.request.operation);
    data["names"] = change.request.names;
    data["undone"] = false;
    data["files"] = x::app::Value::array();
    data["folders"] = x::app::Value::array();
    data["undo"] = actions_value(change.undo);
    data["redo"] = actions_value(change.plan.actions);

    for (std::size_t i = 0; i < change.files.size(); ++i) {
        x::app::Value file = x::app::Value::object();
        file["path"] = change.files[i].string();
        file["before"] = store(entry, change.files[i], "before", i);
        data["files"].push_back(std::move(file));
    }
    for (std::size_t i = 0; i < change.folders.size(); ++i) {
        const std::filesystem::path copy = entry / "folders" / std::to_string(i);
        x::app::make_private_folder(entry / "folders");
        std::filesystem::copy(change.folders[i], copy,
            std::filesystem::copy_options::recursive | std::filesystem::copy_options::copy_symlinks);
        data["folders"].push_back(change.folders[i].string());
    }
    save_manifest(entry, data);

    for (std::size_t i = 0; i + ENTRIES < ids.size() + 1; ++i)
        this->drop(ids[i]);
    return id;
}

void xsuite::misc::History::finish(const std::string& id)
{
    const std::filesystem::path entry = this->entry_(id);
    x::app::Value data = xsuite::misc::read_json(entry / MANIFEST);

    if (!data.is_object() || !data.contains("files")) return;
    for (std::size_t i = 0; i < data["files"].size(); ++i)
        data["files"][i]["after"] = store(entry, data["files"][i].value("path", ""), "after", i);
    save_manifest(entry, data);
}

void xsuite::misc::History::drop(const std::string& id)
{
    std::error_code error;

    (void)std::filesystem::remove_all(this->entry_(id), error);
}

void xsuite::misc::History::markUndone(const std::string& id)
{
    const std::filesystem::path entry = this->entry_(id);
    x::app::Value data = xsuite::misc::read_json(entry / MANIFEST);

    if (!data.is_object()) return;
    data["undone"] = true;
    save_manifest(entry, data);
}

std::vector<xsuite::misc::Row> xsuite::misc::History::rows(void) const
{
    std::vector<xsuite::misc::Row> rows;
    std::vector<std::string> ids = this->ids_();

    std::reverse(ids.begin(), ids.end());
    for (const std::string& id: ids) {
        const x::app::Value data = xsuite::misc::read_json(this->_folder / id / MANIFEST);
        if (!data.is_object() || !data.contains("tool")) continue;

        std::string detail = data.value("operation", "");
        for (const x::app::Value& name: data.value("names", x::app::Value::array()))
            if (name.is_string() && !name.get<std::string>().empty()) detail += " " + name.get<std::string>();

        const bool undone = data.value("undone", false);
        rows.push_back({static_cast<xsuite::misc::Tool>(data.value("tool", 0)), "history", id,
            undone ? xsuite::misc::State::Undone : xsuite::misc::State::Info, detail,
            undone ? std::vector<xsuite::misc::Operation>{} : std::vector{xsuite::misc::Operation::Undo}});
    }
    return rows;
}

xsuite::misc::Change xsuite::misc::History::undo(const std::string& id) const
{
    const x::app::Value data = xsuite::misc::read_json(this->entry_(id) / MANIFEST);
    xsuite::misc::Change change;

    if (!data.is_object() || !data.contains("tool") || data.value("undone", false))
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument,
            "'" + id + "' can't be undone");
    change.request = {static_cast<xsuite::misc::Tool>(data.value("tool", 0)), xsuite::misc::Operation::Undo, {id}};
    change.plan.actions = actions_of(data, "undo");
    change.undo = actions_of(data, "redo");
    for (const x::app::Value& file: data.value("files", x::app::Value::array()))
        if (file.is_object()) change.files.emplace_back(file.value("path", ""));
    for (const x::app::Value& folder: data.value("folders", x::app::Value::array()))
        if (folder.is_string()) change.folders.emplace_back(folder.get<std::string>());
    return change;
}

std::vector<std::filesystem::path> xsuite::misc::History::untouched(const std::string& id) const
{
    const std::filesystem::path entry = this->entry_(id);
    const x::app::Value data = xsuite::misc::read_json(entry / MANIFEST);
    std::vector<std::filesystem::path> paths;

    if (!data.is_object() || !data.contains("files")) return paths;
    for (std::size_t i = 0; i < data["files"].size(); ++i) {
        const x::app::Value& file = data["files"][i];
        const std::filesystem::path path = file.value("path", "");
        if (file.contains("after") && same(look(path), saved(entry, file, "after", i))) paths.push_back(path);
    }
    return paths;
}

std::vector<std::filesystem::path> xsuite::misc::History::restore(const std::string& id,
    const std::vector<std::filesystem::path>& untouched) const
{
    const std::filesystem::path entry = this->entry_(id);
    const x::app::Value data = xsuite::misc::read_json(entry / MANIFEST);
    std::vector<std::filesystem::path> kept;

    if (!data.is_object() || !data.contains("files")) return kept;
    for (std::size_t i = 0; i < data["files"].size(); ++i) {
        const x::app::Value& file = data["files"][i];
        const std::filesystem::path path = file.value("path", "");
        const Seen before = saved(entry, file, "before", i);

        if (std::find(untouched.begin(), untouched.end(), path) != untouched.end()) put_back(path, before);
        else if (!same(look(path), before)) kept.push_back(path);
    }
    for (std::size_t i = 0; i < data.value("folders", x::app::Value::array()).size(); ++i) {
        const std::filesystem::path folder = data["folders"][i].get<std::string>();
        std::error_code error;

        // The link its undo made gives way to the copy which was there
        if (std::filesystem::is_symlink(folder, error)) (void)std::filesystem::remove(folder);
        if (!std::filesystem::exists(folder, error))
            std::filesystem::copy(entry / "folders" / std::to_string(i), folder,
                std::filesystem::copy_options::recursive | std::filesystem::copy_options::copy_symlinks);
    }
    return kept;
}
