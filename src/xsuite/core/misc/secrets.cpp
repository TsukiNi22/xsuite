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
##  @file secrets.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/core/misc/secrets.hpp"
#include "xsuite/core/misc/read.hpp"
#include <string_view>
#include <algorithm>
#include <cstddef>
#include <utility>
#include <string>
#include <vector>

static constexpr std::size_t SECRET_SIZE = 6; // shorter values are words like "-y" or "npx"
static constexpr const char* HIDDEN = "(line not shown: it may hold a secret)";

// Every string under the value
static void gather(const x::app::Value& value, std::vector<std::string>& into)
{
    if (value.is_string()) {
        const std::string text = value.get<std::string>();
        if (text.size() >= SECRET_SIZE) into.push_back(text);
        return;
    }
    if (value.is_object() || value.is_array())
        for (const x::app::Value& item: value)
            gather(item, into);
}

// The servers of a file of Claude Code or Claude Desktop, of its projects too
static void gather_servers(const x::app::Value& data, std::vector<std::string>& into)
{
    if (!data.is_object()) return;
    if (data.contains("mcpServers")) gather(data["mcpServers"], into);
    if (data.contains("projects") && data["projects"].is_object())
        for (const x::app::Value& project: data["projects"])
            if (project.is_object() && project.contains("mcpServers")) gather(project["mcpServers"], into);
}

std::vector<std::string> xsuite::misc::mcp_secrets(const xsuite::misc::Places& places)
{
    std::vector<std::string> secrets;
    const x::app::Value moved = xsuite::misc::read_json(places.codeMode / "servers.json");

    gather_servers(xsuite::misc::read_json(places.claudeJson), secrets);
    gather_servers(xsuite::misc::read_json(places.desktop), secrets);
    for (const x::app::Value& server: moved)
        if (server.is_object() && server.contains("config")) gather(server["config"], secrets);
    // The longest first: one holding another is hidden as a whole
    std::sort(secrets.begin(), secrets.end(), [](const std::string& a, const std::string& b) {return a.size() > b.size();});
    return secrets;
}

std::string xsuite::misc::scrubbed(const std::string& line, const std::vector<std::string>& secrets)
{
    // A part of a config, cut or not: no value of it can be told apart
    if (line.find('{') != std::string::npos) return HIDDEN;
    std::string clean = line;

    for (const std::string& secret: secrets)
        for (std::size_t at = clean.find(secret); at != std::string::npos; at = clean.find(secret, at + 3))
            clean.replace(at, secret.size(), "***");
    return clean;
}

xsuite::install::Executor xsuite::misc::scrubbing(xsuite::install::Executor executor, std::vector<std::string> secrets)
{
    return [executor = std::move(executor), secrets = std::move(secrets)](const xsuite::source::Action& action,
        const x::app::OutputLine& line) {
        const x::app::OutputLine filtered = [&line, &secrets](const std::string_view text) {
            if (line) line(xsuite::misc::scrubbed(std::string(text), secrets));
        };
        x::app::PrivilegedResult result = executor(action, filtered);
        std::string clean;

        for (std::size_t start = 0; start < result.output.size();) {
            const std::size_t end = std::min(result.output.find('\n', start), result.output.size());
            clean += xsuite::misc::scrubbed(result.output.substr(start, end - start), secrets) + '\n';
            start = end + 1;
        }
        result.output = std::move(clean);
        return result;
    };
}
