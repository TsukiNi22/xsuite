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
##  @file Installer.hpp

File Description:
##  Applies an accepted plan: one installation at a time, written in the audit log
\**************************************************************/

#ifndef XSUITE_INSTALLER_H
    #define XSUITE_INSTALLER_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>         // _nodiscard
    #include "InstallType.hpp"         // xsuite::install::Plan, Outcome
    #include "executor.hpp"            // xsuite::install::Executor
    #include "Records.hpp"             // xsuite::install::Records
    #include <x/app/log/AuditLog.hpp>  // x::app::AuditLog, Level
    #include <filesystem>              // std::filesystem::path
    #include <string>                  // std::string
    #include <vector>                  // std::vector

namespace xsuite::install { // namespace start

//----------------------------------------------------------------//
/* CLASS */
class Installer {
    private:
        std::filesystem::path _data;
        xsuite::install::Records& _records;
        x::app::AuditLog* _log;
        // ---------- Pre-Function -------- //
        // Only folders inside the data one, returns what couldn't be removed
        _nodiscard std::string clean_(const std::vector<std::filesystem::path>& folders) const;
        _nodiscard xsuite::install::Outcome run_(const xsuite::install::Plan& plan, const xsuite::install::Executor& executor,
            const x::app::OutputLine& line);
        void write_(const x::app::Level level, const xsuite::install::Plan& plan, const std::string& message);

    public:
        // ---------- Pre-Function -------- //
        // Stops at the first action which fails, the record is then left as it was
        _nodiscard xsuite::install::Outcome apply(const xsuite::install::Plan& plan, const xsuite::install::Executor& executor,
            const x::app::OutputLine& line = {});

        // ---------- Constructor --------- //
        Installer(std::filesystem::path data, xsuite::install::Records& records, x::app::AuditLog* log = nullptr)
        : _data{std::move(data)}, _records{records}, _log{log} { /* Nothing */ };
};

} // namespace end

#endif /* XSUITE_INSTALLER_H */
