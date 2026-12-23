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
#include <string_view>
#include <optional>
#include <string>

static constexpr std::string_view API = "https://api.github.com/";

x::suite::Fetch xsuite::catalog::github_fetch(const std::string& token, const x::suite::CurlOptions& options)
{
    const x::suite::Fetch plain = x::suite::curl_fetch(options);

    // A token is one word: anything else is not sent
    if (token.empty() || token.find_first_of(" \t\r\n\"\\") != std::string::npos) return plain;

    x::suite::CurlOptions authorized = options;
    authorized.headers.push_back("Authorization: Bearer " + token);

    // The headers go with every address of a fetch: only the one of the API has them
    return [plain, api = x::suite::curl_fetch(authorized)](const std::string& url, const std::size_t limit) {
        return url.starts_with(API) ? api(url, limit) : plain(url, limit);
    };
}

x::app::Value xsuite::catalog::fetch_json(const x::suite::Fetch& fetch, const std::string& url, const std::size_t limit)
{
    const std::optional<std::string> content = fetch(url, limit);

    if (!content.has_value()) return nullptr;

    x::app::Value value = x::app::Value::parse(*content, nullptr, false);

    return value.is_discarded() ? x::app::Value() : value;
}
