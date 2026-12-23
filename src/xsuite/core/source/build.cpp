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
##  @file build.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/core/source/build.hpp"
#include "xsuite/core/source/names.hpp"
#include <algorithm>
#include <string>

xsuite::source::Actions xsuite::source::build_actions(const std::string& repo, const std::string& tag,
    const xsuite::source::BuildFolders& folders, const unsigned jobs)
{
    // The code of this address is compiled and run: https only, nothing read as an option
    if (!repo.starts_with("https://") || repo.find_first_of(" \t\r\n") != std::string::npos)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "not an https address: " + repo);
    if (!xsuite::source::is_tag(tag))
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "not a tag: " + tag);

    return {
        {{"git", "clone", "--depth", "1", "--branch", tag, "--", repo, folders.checkout.string()}, false, false},
        {{"cmake", "-S", folders.checkout.string(), "-B", folders.build.string(), "-DCMAKE_BUILD_TYPE=Optimized"}, false, false},
        {{"cmake", "--build", folders.build.string(), "--parallel", std::to_string(std::max(1U, jobs))}, false, false},
        {{"cmake", "--install", folders.build.string(), "--prefix", folders.prefix.string()}, false, false},
    };
}
