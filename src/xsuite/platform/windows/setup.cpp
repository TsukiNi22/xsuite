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
##  @file setup.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define WIN32_LEAN_AND_MEAN // xstyle: ignore CPP-INCLUDE-ORDER (Windows headers before libutils: _unused clash)
#include <windows.h>
#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/platform/windows/setup.hpp"
#include "xsuite/core/source/names.hpp"
#include <system_error>
#include <filesystem>
#include <optional>
#include <cstdlib>
#include <cwchar>
#include <string>

// A text value of the key, empty without it
static std::wstring value(const HKEY key, const wchar_t* name)
{
    DWORD size = 0;

    if (::RegGetValueW(key, nullptr, name, RRF_RT_REG_SZ, nullptr, nullptr, &size) != ERROR_SUCCESS) return {};

    std::wstring text(size / sizeof(wchar_t), L'\0');

    if (::RegGetValueW(key, nullptr, name, RRF_RT_REG_SZ, nullptr, text.data(), &size) != ERROR_SUCCESS) return {};
    text.resize(std::wcslen(text.c_str())); // the size counts the end
    return text;
}

static std::optional<xsuite::platform::SetupEntry> entry_of(const HKEY root, const std::wstring& path)
{
    HKEY key = nullptr;

    // The 64 bits view, where the setups of the applications write
    if (::RegOpenKeyExW(root, path.c_str(), 0, KEY_READ | KEY_WOW64_64KEY, &key) != ERROR_SUCCESS) return std::nullopt;

    const std::filesystem::path version = value(key, L"DisplayVersion");
    const std::filesystem::path folder = value(key, L"InstallLocation");

    (void)::RegCloseKey(key);
    if (version.empty()) return std::nullopt;
    return xsuite::platform::SetupEntry{version.string(), folder};
}

std::optional<xsuite::platform::SetupEntry> xsuite::platform::setup_entry(const std::string& name)
{
    // A name never names another key
    if (!xsuite::source::is_package_name(name)) return std::nullopt;

    const std::wstring path = L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\" + std::wstring(name.begin(), name.end());

    if (const std::optional<xsuite::platform::SetupEntry> found = entry_of(HKEY_LOCAL_MACHINE, path)) return found;
    return entry_of(HKEY_CURRENT_USER, path);
}

std::optional<std::filesystem::path> xsuite::platform::menu_entry(const std::string& name)
{
    if (!xsuite::source::is_package_name(name)) return std::nullopt;

    // Every user, then this one
    for (const wchar_t* variable: {L"ProgramData", L"APPDATA"}) {
        const wchar_t* base = ::_wgetenv(variable);

        if (base == nullptr) continue;

        const std::filesystem::path link =
            std::filesystem::path(base) / "Microsoft" / "Windows" / "Start Menu" / "Programs" / name / (name + ".lnk");
        std::error_code error;

        if (std::filesystem::is_regular_file(link, error)) return link;
    }
    return std::nullopt;
}
