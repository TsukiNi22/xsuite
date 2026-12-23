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
##  @file names.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/core/source/names.hpp"
#include <string_view>
#include <cctype>

static constexpr std::size_t NAME_MAX_SIZE = 128;

// The checks below stay here: they are one call of this local one
// Letters, digits and the given characters, a letter or a digit first
static bool is_word(const std::string_view text, const std::string_view others)
{
    if (text.empty() || text.size() > NAME_MAX_SIZE || std::isalnum(static_cast<unsigned char>(text.front())) == 0) return false;
    for (const char c: text) {
        if (std::isalnum(static_cast<unsigned char>(c)) == 0 && others.find(c) == std::string_view::npos) return false;
    }
    return true;
}

bool xsuite::source::is_package_name(const std::string_view name) // xstyle: ignore CPP-SINGLE-STATEMENT (is_word, its character rule, stays private to this file)
{
    return is_word(name, "+-._");
}

bool xsuite::source::is_version_text(const std::string_view version) // xstyle: ignore CPP-SINGLE-STATEMENT (is_word, its character rule, stays private to this file)
{
    return is_word(version, "+-._~:^");
}

bool xsuite::source::is_tag(const std::string_view tag) // xstyle: ignore CPP-SINGLE-STATEMENT (is_word, its character rule, stays private to this file)
{
    return is_word(tag, "+-._") && tag.find("..") == std::string_view::npos;
}
