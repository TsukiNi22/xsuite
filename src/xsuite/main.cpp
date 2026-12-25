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
##  @file main.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#ifdef _WIN32
    #define WIN32_LEAN_AND_MEAN
    #include <windows.h> // before libutils: both use the name _unused
#endif
#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/ui/cli/Cli.hpp"
#include <x/app/run.hpp>

_cold int main(int argc, char* argv[])
{
    // Init core class ...
    xsuite::cli::Cli core;

    #ifdef _WIN32
        (void)::SetConsoleOutputCP(CP_UTF8); // the texts written are UTF-8
    #endif
    return x::app::run_main("xsuite", [&](void) {
        // Call to the main endpoint
        core.init(argc, argv);
        core.run();
        return core.exit();
    });
}
