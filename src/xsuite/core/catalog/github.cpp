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
##  @file github.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xsuite/core/catalog/github.hpp"
#include <x/app/process/Command.hpp>
#include <string_view>
#include <optional>
#include <string>
#include <vector>

static constexpr std::string_view API = "https://api.github.com/";

x::suite::Fetch xsuite::catalog::github_fetch(const std::string& token, const x::suite::CurlOptions& options)
{
    const x::suite::Fetch plain = x::suite::curl_fetch(options);

    // A token is one word: anything else would add lines to the curl configuration
    if (token.empty() || token.find_first_of(" \t\r\n\"\\") != std::string::npos) return plain;
    return [plain, token, options](const std::string& url, const std::size_t limit) -> std::optional<std::string> {
        if (!url.starts_with(API)) return plain(url, limit);

        const std::string header = "header = \"Authorization: Bearer " + token + "\"\n";
        const std::vector<std::string> arguments = {"--silent", "--fail", "--location", "--proto", "=https",
            "--proto-redir", "=https", "--max-filesize", std::to_string(limit), "--config", "-", url};
        const x::app::CommandResult result = x::app::run_command(options.curl, arguments,
            {.input = header, .timeout = options.timeout, .limit = limit, .errors = x::app::ErrorOutput::Dropped});

        if (result.code != 0 || result.timedOut || result.truncated) return std::nullopt;
        return result.output;
    };
}

x::app::Value xsuite::catalog::fetch_json(const x::suite::Fetch& fetch, const std::string& url, const std::size_t limit)
{
    const std::optional<std::string> content = fetch(url, limit);

    if (!content.has_value()) return nullptr;

    x::app::Value value = x::app::Value::parse(*content, nullptr, false);

    return value.is_discarded() ? x::app::Value() : value;
}
