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
##  @file Records.hpp

File Description:
##  What the hub remembers of its installations: the builds in use and where to roll back
\**************************************************************/

#ifndef XSUITE_RECORDS_H
    #define XSUITE_RECORDS_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include "InstallType.hpp"  // xsuite::install::Record
    #include <filesystem>       // std::filesystem::path
    #include <optional>         // std::optional
    #include <string>           // std::string

namespace xsuite::install { // namespace start

//----------------------------------------------------------------//
/* CLASS */

// One JSON file, read each time: another hub may have written it. Throws Parser on an invalid one
class Records {
    private:
        std::filesystem::path _file;

    public:
        // ---------- Pre-Function -------- //
        _nodiscard xsuite::install::Record get(const std::string& name) const;
        void set(const std::string& name, const xsuite::install::Record& record); // an empty record is removed

        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline std::optional<std::string> built(const std::string& name) const {return this->get(name).built;};

        // ---------- Constructor --------- //
        explicit Records(std::filesystem::path file): _file{std::move(file)} { /* Nothing */ };
};

} // namespace end

#endif /* XSUITE_RECORDS_H */
