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
##  @file read.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/core/misc/read.hpp"
#include <x/app/paths/files.hpp>
#include <algorithm>
#include <optional>
#include <cstddef>
#include <sstream>
#include <string>
#include <vector>

x::app::Value xsuite::misc::read_json(const std::filesystem::path& file)
{
    try {
        const std::optional<std::string> content = x::app::read_file(file);

        if (!content) return nullptr;
        x::app::Value value = x::app::Value::parse(*content, nullptr, false);
        if (value.is_discarded()) return nullptr;
        return value;
    } catch (const utils::exception::IException&) {
        return nullptr;
    }
}

std::vector<std::string> xsuite::misc::text_lines(const std::string& text)
{
    std::vector<std::string> lines;
    std::istringstream stream(text);

    for (std::string line; std::getline(stream, line);) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        lines.push_back(std::move(line));
    }
    return lines;
}

x::app::Value xsuite::misc::read_answer(const std::string& output)
{
    x::app::Value value = x::app::Value::parse(output, nullptr, false);

    if (!value.is_object()) return nullptr;
    return value;
}

std::string xsuite::misc::read_text(const x::app::Value& object, const char* key)
{
    if (!object.is_object() || !object.contains(key) || !object[key].is_string()) return "";
    return object[key].get<std::string>();
}

double xsuite::misc::read_number(const x::app::Value& object, const char* key)
{
    if (!object.is_object() || !object.contains(key) || !object[key].is_number()) return 0.0;
    return object[key].get<double>();
}

x::app::Value xsuite::misc::read_list(const x::app::Value& object, const char* key)
{
    if (!object.is_object() || !object.contains(key) || !object[key].is_array()) return x::app::Value::array();
    return object[key];
}

const xsuite::misc::Row* xsuite::misc::find_row(const std::vector<xsuite::misc::Row>& rows, const std::string& name)
{
    for (const xsuite::misc::Row& row: rows)
        if (row.name == name) return &row;
    return nullptr;
}

void xsuite::misc::require_allowed(const xsuite::misc::Request& request, const std::vector<xsuite::misc::Row>& rows)
{
    const std::vector<std::string> whole = {""};

    // Only the names of the rows reach a program: nothing typed is ever read as an option of it
    for (const std::string& name: request.names.empty() ? whole: request.names) {
        const xsuite::misc::Row* row = xsuite::misc::find_row(rows, name);

        if (row && std::find(row->operations.begin(), row->operations.end(), request.operation) != row->operations.end()) continue;
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument,
            row ? "not possible for '" + name + "' as it is" : "nothing is called '" + name + "' here");
    }
}
