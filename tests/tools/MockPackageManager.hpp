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
##  @file MockPackageManager.hpp

File Description:
##  Package manager of the tests: the installed packages are given by hand
\**************************************************************/

#ifndef XSUITE_MOCKPACKAGEMANAGER_H
    #define XSUITE_MOCKPACKAGEMANAGER_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>                        // _nodiscard
    #include "xsuite/core/source/IPackageManager.hpp" // xsuite::source::IPackageManager
    #include <optional>                               // std::optional
    #include <string>                                 // std::string
    #include <map>                                    // std::map

namespace tests::tools { // namespace start

//----------------------------------------------------------------//
/* CLASS */
class MockPackageManager final: public xsuite::source::IPackageManager {
    public:
        std::map<std::string, std::string> packages; // <package, version>

        // ------------ Function ---------- //
        _nodiscard std::string name(void) const override {return "dnf";};
        _nodiscard std::optional<std::string> installed(const std::string& package) const override
            {return this->packages.contains(package) ? std::optional<std::string>{this->packages.at(package)} : std::nullopt;};
};

} // namespace end

#endif /* XSUITE_MOCKPACKAGEMANAGER_H */
