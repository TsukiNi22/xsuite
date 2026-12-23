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
##  @file Planner.hpp

File Description:
##  Plans of the installations: what will run, shown before anything does
\**************************************************************/

#ifndef XSUITE_PLANNER_H
    #define XSUITE_PLANNER_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>               // _nodiscard
    #include "../source/IPackageManager.hpp" // xsuite::source::IPackageManager
    #include "../status/StatusType.hpp"      // xsuite::status::AppView
    #include "InstallType.hpp"               // xsuite::install::Plan
    #include "Records.hpp"                   // xsuite::install::Records
    #include <filesystem>                    // std::filesystem::path
    #include <string>                        // std::string
    #include <vector>                        // std::vector

namespace xsuite::install { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard unsigned build_jobs(void); // half of the processors, the computer stays usable

//----------------------------------------------------------------//
/* CLASS */

/*
 * Changes nothing. Every plan throws InvalidArgument with the reason when it can't be done.
 * An application installed by hand (Origin::Program) is never touched
*/
class Planner {
    private:
        const xsuite::source::IPackageManager& _packages;
        const xsuite::install::Records& _records;
        std::filesystem::path _data;
        unsigned _jobs;
        // ---------- Pre-Function -------- //
        _nodiscard std::string package_(const xsuite::status::AppView& view) const; // of the channel, empty: none
        _nodiscard xsuite::install::Plan start_(const xsuite::install::Operation operation, const xsuite::status::AppView& view) const;
        _nodiscard std::vector<std::filesystem::path> others_(const std::filesystem::path& folder, const std::vector<std::string>& kept) const; // the folders of the other versions
        void versioned_(xsuite::install::Plan& plan, const std::string& version) const; // one folder per version
        void build_(xsuite::install::Plan& plan, const xsuite::status::AppView& view) const;
        void asset_(xsuite::install::Plan& plan, const xsuite::status::AppView& view) const; // archive of the release
        // The package of the bundle which installs the application, empty: none
        _nodiscard std::string bundled_(const xsuite::status::AppView& view) const;
        void offline_(xsuite::install::Plan& plan, const xsuite::status::AppView& view) const; // packages of the bundle

    public:
        // ---------- Pre-Function -------- //
        /* plan */
        _nodiscard xsuite::install::Plan install(const xsuite::status::AppView& view, const bool fromSource) const;
        _nodiscard xsuite::install::Plan update(const xsuite::status::AppView& view) const;
        _nodiscard xsuite::install::Plan remove(const xsuite::status::AppView& view) const;
        _nodiscard xsuite::install::Plan rollback(const xsuite::status::AppView& view) const;
        /* query */
        _nodiscard bool wantsUpdate(const xsuite::status::AppView& view) const; // newer release, or other channel chosen

        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline std::filesystem::path builtFolder(const std::string& name, const std::string& version) const
            {return this->_data / "apps" / name / version;};

        // ---------- Constructor --------- //
        Planner(const xsuite::source::IPackageManager& packages, const xsuite::install::Records& records,
            std::filesystem::path data, const unsigned jobs = xsuite::install::build_jobs())
        : _packages{packages}, _records{records}, _data{std::move(data)}, _jobs{jobs} { /* Nothing */ };
};

} // namespace end

#endif /* XSUITE_PLANNER_H */
