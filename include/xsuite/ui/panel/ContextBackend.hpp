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
##  @file ContextBackend.hpp

File Description:
##  The panel on the hub of this computer
\**************************************************************/

#ifndef XSUITE_CONTEXTBACKEND_H
    #define XSUITE_CONTEXTBACKEND_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>                    // _cold, _nodiscard
    #include "../../core/install/executor.hpp"    // xsuite::install::system_executor
    #include "../../core/install/launch.hpp"      // xsuite::install::launch_command
    #include "../../core/policy/policy.hpp"       // xsuite::policy::policy_text
    #include "../../platform/launch.hpp"          // xsuite::platform::run_detached
    #include "../changes.hpp"                     // xsuite::ui::update_plans, follow_channel
    #include "../Context.hpp"                     // xsuite::ui::Context
    #include "../agent.hpp"                       // xsuite::ui::asked_policy, policy_proposal, set_policy
    #include "IBackend.hpp"                       // xsuite::panel::IBackend

namespace xsuite::panel { // namespace start

//----------------------------------------------------------------//
/* CLASS */
class ContextBackend: public IBackend {
    private:
        xsuite::ui::Context& _context;

    public:
        // ---------- Pre-Function -------- //
        _nodiscard std::vector<std::string> problems(void) const override;
        _nodiscard xsuite::install::Plan plan(const xsuite::install::Operation operation,
            const xsuite::status::AppView& view, const bool fromSource) const override;
        _nodiscard std::optional<x::app::Elevation> elevation(void) const override;

        // ------------ Function ---------- //
        /* catalog */
        std::vector<std::string> refresh(void) override {return this->_context.hub().refresh();};
        _nodiscard bool stale(void) const override      {return this->_context.hub().stale();};
        _nodiscard bool expired(void) const override    {return this->_context.hub().catalog().expired;};
        /* applications */
        _nodiscard std::vector<xsuite::status::AppView> views(void) const override                     {return this->_context.hub().views();};
        _nodiscard xsuite::status::Runtime runtime(const xsuite::status::AppView& view) const override {return this->_context.runtime(view);};
        /* policies */
        _nodiscard std::string policy(const std::string& name) const override                                                                               {return xsuite::policy::policy_text(this->_context.settings().policy(name));};
        _nodiscard std::vector<std::string> previewPolicy(const std::string& name, const std::string& policy, const x::design::Texts& texts) const override {return xsuite::ui::policy_proposal(this->_context, name, xsuite::ui::asked_policy(this->_context, name, policy), texts);};
        void setPolicy(const std::string& name, const std::string& policy) override                                                                         {xsuite::ui::set_policy(this->_context, name, xsuite::ui::asked_policy(this->_context, name, policy));};
        /* changes */
        _nodiscard std::vector<xsuite::install::Plan> updates(std::vector<std::string>& problems) const override {return xsuite::ui::update_plans(this->_context, problems);};

        _nodiscard xsuite::install::Outcome apply(const xsuite::install::Plan& plan, const x::app::OutputLine& line) override {return this->_context.installer().apply(plan, xsuite::install::system_executor(this->elevation()), line);};

        void follow(const xsuite::status::AppView& view, const xsuite::catalog::Channel channel) override {xsuite::ui::follow_channel(this->_context, view, channel);};
        void launch(const xsuite::status::AppView& view) override                                         {xsuite::platform::run_detached(xsuite::install::launch_command(view, this->_context.paths().data()));};

        // ---------- Constructor --------- //
        _cold explicit ContextBackend(xsuite::ui::Context& context): _context{context} { /* Nothing */ };
};

} // namespace end

#endif /* XSUITE_CONTEXTBACKEND_H */
