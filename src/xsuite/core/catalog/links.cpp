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
##  @file links.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/core/catalog/links.hpp"
#include <string>
#include <vector>

static constexpr const char* UNIVERSE_PAGE = "https://tsukini22.github.io/my-universe/";

std::vector<xsuite::catalog::Link> xsuite::catalog::links(const xsuite::catalog::Entry& entry)
{
    std::vector<xsuite::catalog::Link> links;
    std::string repo = entry.manifest.repo;

    while (repo.ends_with('/')) repo.pop_back();
    if (repo.starts_with("https://")) {
        links.push_back({"repository", repo});
        links.push_back({"clone", repo + ".git"});
    }
    if (entry.manifest.docs.starts_with("https://")) links.push_back({"docs", entry.manifest.docs});
    if (!entry.manifest.changelog.empty() && repo.starts_with("https://"))
        links.push_back({"changelog", repo + "/blob/HEAD/" + entry.manifest.changelog});
    if (repo.starts_with("https://")) links.push_back({"releases", repo + "/releases"});
    if (!entry.manifest.universe.empty()) links.push_back({"packages", UNIVERSE_PAGE});
    return links;
}
