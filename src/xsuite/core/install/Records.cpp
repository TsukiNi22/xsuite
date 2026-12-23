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
##  @file Records.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/core/install/Records.hpp"
#include <x/app/settings/Document.hpp>
#include <string>

xsuite::install::Record xsuite::install::Records::get(const std::string& name) const
{
    x::app::Document document(this->_file);
    xsuite::install::Record record;

    if (!document.load()) return record;
    const std::string built = document.get(name + ".built", "");
    const std::string previous = document.get(name + ".previous.version", "");

    if (!built.empty()) record.built = built;
    if (!previous.empty()) record.previous = xsuite::install::Target{previous, document.get(name + ".previous.package", "")};
    return record;
}

void xsuite::install::Records::set(const std::string& name, const xsuite::install::Record& record)
{
    x::app::Document document(this->_file);

    (void)document.load();
    (void)document.erase(name);
    if (record.built) document.set(name + ".built", *record.built);
    if (record.previous) {
        document.set(name + ".previous.version", record.previous->version);
        document.set(name + ".previous.package", record.previous->package);
    }
    document.save();
}
