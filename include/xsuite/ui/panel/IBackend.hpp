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
##  @file IBackend.hpp

File Description:
##  What the panel asks the hub and the computer
\**************************************************************/

#ifndef XSUITE_IBACKEND_H
    #define XSUITE_IBACKEND_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>                    // _nodiscard
    #include "../../core/install/InstallType.hpp" // xsuite::install::Plan, Outcome, Operation
    #include "../../core/status/StatusType.hpp"   // xsuite::status::AppView, Runtime
    #include <x/app/privilege/Privilege.hpp>      // x::app::Elevation, OutputLine
    #include <x/design/Texts.hpp>                 // x::design::Texts
    #include <optional>                           // std::optional
    #include <string>                             // std::string
    #include <vector>                             // std::vector

namespace xsuite::panel { // namespace start

//----------------------------------------------------------------//
/* CLASS */

// Used by one thread at a time: the front one, or the one of a long work
class IBackend {
    public:
        // ---------- Pre-Function -------- //
        /* catalog */
        virtual std::vector<std::string> refresh(void) = 0; // fetches every source, returns the problems
        _nodiscard virtual bool stale(void) const = 0;
        _nodiscard virtual bool expired(void) const = 0;
        _nodiscard virtual std::vector<std::string> problems(void) const = 0;
        /* applications */
        _nodiscard virtual std::vector<xsuite::status::AppView> views(void) const = 0;
        _nodiscard virtual xsuite::status::Runtime runtime(const xsuite::status::AppView& view) const = 0;
        /* changes */
        // Both throw InvalidArgument with the reason when it can't be done
        _nodiscard virtual xsuite::install::Plan plan(const xsuite::install::Operation operation,
            const xsuite::status::AppView& view, const bool fromSource) const = 0;
        _nodiscard virtual std::vector<xsuite::install::Plan> updates(std::vector<std::string>& problems) const = 0;
        _nodiscard virtual std::optional<x::app::Elevation> elevation(void) const = 0; // graphical ones only
        _nodiscard virtual xsuite::install::Outcome apply(const xsuite::install::Plan& plan, const x::app::OutputLine& line) = 0;
        // Both throw InvalidArgument
        virtual void follow(const xsuite::status::AppView& view, const xsuite::catalog::Channel channel) = 0;
        virtual void launch(const xsuite::status::AppView& view) = 0; // on its own, not waited for
        /* policies: written like "notify" or "scheduled mon 04:00" */
        _nodiscard virtual std::string policy(const std::string& name) const = 0;
        // What the choice changes. Both throw InvalidArgument
        _nodiscard virtual std::vector<std::string> previewPolicy(const std::string& name, const std::string& policy,
            const x::design::Texts& texts) const = 0;
        virtual void setPolicy(const std::string& name, const std::string& policy) = 0;

        // ----------- Destructor --------- //
        virtual ~IBackend() = default;
};

} // namespace end

#endif /* XSUITE_IBACKEND_H */
