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
##  @file runtime_text.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/core/status/runtime.hpp"
#include "xsuite/ui/runtime_text.hpp"
#include <cstdint>
#include <cstddef>
#include <format>
#include <string>
#include <vector>
#include <array>

_cold void xsuite::ui::add_runtime_texts(x::design::Texts& texts)
{
    texts.add("field.running", "Running", "En cours");
    texts.add("field.service", "Service", "Service");
    texts.add("field.size", "Disk size", "Taille sur le disque");
    texts.add("field.errors", "Errors", "Erreurs");
    texts.add("value.yes", "yes", "oui");
    texts.add("value.no", "no", "non");
    texts.add("service.active", "active", "actif");
    texts.add("service.stopped", "stopped", "arrêté");
    texts.add("service.failed", "failed", "en échec");
    texts.add("issue.service-failed", "the service {value} failed", "le service {value} a échoué");
    texts.add("issue.silent", "{value} answers no version", "{value} ne donne pas de version");
    texts.add("issue.journal", "{value}", "{value}");
}

std::string xsuite::ui::size_text(const std::uint64_t bytes)
{
    static constexpr std::array<const char*, 4> units = {"KiB", "MiB", "GiB", "TiB"};
    static constexpr double STEP = 1024.0;

    if (bytes < 1024) return std::format("{} B", bytes);

    double value = static_cast<double>(bytes) / STEP;
    std::size_t unit = 0;

    while (value >= STEP && unit + 1 < units.size()) {
        value /= STEP;
        ++unit;
    }
    return std::format("{:.1f} {}", value, units[unit]);
}

// Name of a state, the same in the texts ("service.<name>") and in the JSON
static std::string state_name(const x::suite::ServiceState state)
{
    switch (state) {
        case x::suite::ServiceState::Active:  return "active";
        case x::suite::ServiceState::Stopped: return "stopped";
        case x::suite::ServiceState::Failed:  return "failed";
        case x::suite::ServiceState::None:    return "none";
    }
    return "none";
}

std::string xsuite::ui::service_text(const xsuite::status::Runtime& runtime, const x::design::Texts& texts)
{
    if (runtime.service == x::suite::ServiceState::None) return "";
    return texts.get("service." + state_name(runtime.service));
}

std::string xsuite::ui::issue_text(const xsuite::status::Issue& issue, const x::design::Texts& texts)
{
    return texts.get("issue." + xsuite::status::issue_name(issue.kind), {{"value", issue.detail}});
}

std::vector<std::string> xsuite::ui::runtime_lines(const xsuite::status::AppView& view, const xsuite::status::Runtime& runtime,
    const x::design::Texts& texts)
{
    std::vector<std::string> lines;

    if (!view.installed) return lines;
    lines.push_back(texts.get("field.running") + ": " + texts.get(runtime.running ? "value.yes" : "value.no"));
    if (const std::string service = xsuite::ui::service_text(runtime, texts); !service.empty())
        lines.push_back(texts.get("field.service") + ": " + service);
    if (runtime.size) lines.push_back(texts.get("field.size") + ": " + xsuite::ui::size_text(*runtime.size));
    if (runtime.issues.empty()) return lines;
    lines.push_back(texts.get("field.errors") + ":");
    for (const xsuite::status::Issue& issue: runtime.issues)
        lines.push_back("  " + xsuite::ui::issue_text(issue, texts));
    return lines;
}

x::app::Value xsuite::ui::runtime_json(const xsuite::status::Runtime& runtime)
{
    x::app::Value issues = x::app::Value::array();

    for (const xsuite::status::Issue& issue: runtime.issues)
        issues.push_back({{"kind", xsuite::status::issue_name(issue.kind)}, {"detail", issue.detail}});

    x::app::Value value = {
        {"running", runtime.running},
        {"service", state_name(runtime.service)},
        {"issues", issues},
    };

    if (runtime.size) value["size"] = *runtime.size;
    return value;
}
