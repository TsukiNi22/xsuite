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
##  @file AgentState.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/core/policy/AgentState.hpp"
#include <x/app/settings/Document.hpp>
#include <cstdint>
#include <string>
#include <chrono>

xsuite::policy::Memory xsuite::policy::AgentState::get(const std::string& app) const
{
    x::app::Document document(this->_file);
    xsuite::policy::Memory memory;

    if (!document.load()) return memory;

    const std::int64_t run = document.get<std::int64_t>(app + ".run", 0);

    if (run > 0) memory.run = std::chrono::local_seconds{std::chrono::seconds{run}};
    memory.notified = document.get(app + ".notified", "");
    memory.failed = document.get(app + ".failed", "");
    return memory;
}

void xsuite::policy::AgentState::set(const std::string& app, const xsuite::policy::Memory& memory)
{
    x::app::Document document(this->_file);

    (void)document.load();
    (void)document.erase(app);
    if (memory.run) document.set(app + ".run", static_cast<std::int64_t>(memory.run->time_since_epoch().count()));
    if (!memory.notified.empty()) document.set(app + ".notified", memory.notified);
    if (!memory.failed.empty()) document.set(app + ".failed", memory.failed);
    document.save();
}

void xsuite::policy::AgentState::forget(const std::string& app)
{
    x::app::Document document(this->_file);

    if (document.load() && document.erase(app)) document.save();
}
