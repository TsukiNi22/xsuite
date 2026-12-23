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
##  @file Cli.hpp

File Description:
##  The command line application: reads what is asked and runs it
\**************************************************************/

#ifndef CLI_H
    #define CLI_H

//----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #define _Arguments
    #define _Exception
    #include <utils/utils.hpp>  // _cold, _nodiscard, OK, utils::arguments::ArgParser
    #include "CliType.hpp"      // xsuite::cli::Arguments

namespace xsuite::cli { // namespace start

//----------------------------------------------------------------//
/* CLASS */
class Cli {
    private:
        utils::arguments::ArgParser _parser{"xsuite", "Installs, updates and launches the xsuite applications"};
        xsuite::cli::Arguments _arguments;
        int _exit = OK;

        // ---------- Pre-Function -------- //
        void runApp_(void);

    public:
        // ---------- Pre-Function -------- //
        /* entry */
        _cold void init(const int argc, const char* const argv[]);
        void run(void);

        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline int exit(void) const {return this->_exit;};
};

} // namespace end

#endif /* CLI_H */
