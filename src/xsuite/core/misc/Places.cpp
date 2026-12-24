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
##  @file Places.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/core/misc/Places.hpp"
#include <system_error>
#include <filesystem>
#include <optional>
#include <string>

static std::filesystem::path given(const x::app::Environment& environment, const std::string& name,
    const std::filesystem::path& fallback)
{
    const std::optional<std::string> value = environment(name);

    if (!value || value->empty()) return fallback;
    return *value;
}

static bool is_clone(const std::filesystem::path& folder)
{
    std::error_code error;

    return std::filesystem::is_regular_file(folder / "setup.sh", error) && std::filesystem::is_directory(folder / "skills", error);
}

xsuite::misc::Places xsuite::misc::read_places(const x::app::Environment& environment, const std::filesystem::path& home,
    const std::filesystem::path& data, const std::filesystem::path& chosen)
{
    xsuite::misc::Places places;
    const std::optional<std::string> config = environment("CLAUDE_CONFIG_DIR");
    const std::optional<std::string> local = environment("LOCALAPPDATA"); // Windows only

    places.home = home;
    places.data = data;
    places.chosen = chosen;
    places.claude = given(environment, "CLAUDE_CONFIG_DIR", home / ".claude");
    places.claudeJson = (config && !config->empty() ? std::filesystem::path(*config) : home) / ".claude.json";
    const std::optional<std::string> roaming = environment("APPDATA"); // Windows only

    places.desktop = (roaming && !roaming->empty() ? std::filesystem::path(*roaming)
        : given(environment, "XDG_CONFIG_HOME", home / ".config")) / "Claude" / "claude_desktop_config.json";
    places.codeMode = local && !local->empty() ? std::filesystem::path(*local) / "codemode"
        : given(environment, "XDG_DATA_HOME", home / ".local" / "share") / "codemode";
    places.codeMode = given(environment, "CODEMODE_HOME", places.codeMode);
    places.skills = given(environment, "SKILLS_HOME", home / ".local" / "share" / "tsukini-skills");
    return places;
}

std::optional<std::filesystem::path> xsuite::misc::ai_utils_folder(const xsuite::misc::Places& places)
{
    std::error_code error;

    if (!places.chosen.empty()) return is_clone(places.chosen) ? std::optional(places.chosen) : std::nullopt;
    if (is_clone(places.skills)) return places.skills;
    // An installed skill is a link to <clone>/skills/<category>/<name>
    for (std::filesystem::directory_iterator it(places.home / ".claude" / "skills", error);
        !error && it != std::filesystem::directory_iterator(); it.increment(error)) {
        std::error_code broken;

        if (!it->is_symlink(broken)) continue;
        const std::filesystem::path target = std::filesystem::read_symlink(it->path(), broken);
        const std::filesystem::path clone = target.parent_path().parent_path().parent_path();
        if (!broken && is_clone(clone)) return clone;
    }
    return std::nullopt;
}
