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
##  @file MockBackend.hpp

File Description:
##  Panel backend in memory, records what is asked
\**************************************************************/

#ifndef XSUITE_MOCKBACKEND_H
    #define XSUITE_MOCKBACKEND_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Exception
    #include <utils/utils.hpp>                        // utils::exception::ErrorException
    #include "xsuite/core/status/installed.hpp"       // xsuite::status::make_view
    #include "xsuite/ui/panel/IBackend.hpp"           // xsuite::panel::IBackend
    #include "samples.hpp"                            // tests::tools::make_entry
    #include <optional>                               // std::optional
    #include <string>                                 // std::string
    #include <vector>                                 // std::vector

namespace tests::tools { // namespace start

//----------------------------------------------------------------//
/* CLASS */
class MockBackend: public xsuite::panel::IBackend {
    private:
        [[noreturn]] void refuse_(void) const
        {
            throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "refused here");
        }

    public:
        std::vector<std::string> names = {"xnote", "xdesk"};
        std::vector<std::string> installed; // names of the installed ones
        std::vector<std::string> journal;
        std::vector<std::string> found; // problems of refresh
        std::optional<x::app::Elevation> rights = x::app::Elevation::Pkexec;
        bool old = false; // stale
        bool outOfDate = false; // expired
        bool works = true; // apply
        bool refuses = false; // plan, follow and launch throw

        std::vector<std::string> refresh(void) override
        {
            this->journal.emplace_back("refresh");
            return this->found;
        }

        bool stale(void) const override                        {return this->old;};
        bool expired(void) const override                      {return this->outOfDate;};
        std::vector<std::string> problems(void) const override {return {};};

        std::vector<xsuite::status::AppView> views(void) const override
        {
            std::vector<xsuite::status::AppView> views;

            for (const std::string& name: this->names) {
                xsuite::status::AppView view = xsuite::status::make_view(tests::tools::make_entry(name), std::nullopt, std::nullopt);
                for (const std::string& held: this->installed) {
                    if (held == name)
                        view.installed = xsuite::status::Installed{"1.2.0", name, xsuite::catalog::Channel::Stable,
                            xsuite::status::Origin::Package};
                }
                views.push_back(view);
            }
            return views;
        }

        xsuite::status::Runtime runtime(const xsuite::status::AppView&) const override
        {
            xsuite::status::Runtime runtime;

            runtime.running = true;
            return runtime;
        }

        xsuite::install::Plan plan(const xsuite::install::Operation operation, const xsuite::status::AppView& view,
            const bool fromSource) const override
        {
            if (this->refuses) this->refuse_();

            xsuite::install::Plan plan;
            plan.operation = operation;
            plan.app = view.entry.manifest.name;
            plan.actions = {{{"mock", fromSource ? "build" : "install", plan.app}, !fromSource, false}};
            return plan;
        }

        std::vector<xsuite::install::Plan> updates(std::vector<std::string>&) const override
        {
            std::vector<xsuite::install::Plan> plans;

            for (const std::string& name: this->installed)
                plans.push_back(this->plan(xsuite::install::Operation::Update, this->views().front(), false));
            return plans;
        }

        std::optional<x::app::Elevation> elevation(void) const override {return this->rights;};

        xsuite::install::Outcome apply(const xsuite::install::Plan& plan, const x::app::OutputLine& line) override
        {
            this->journal.push_back("apply " + plan.app);
            line("output of " + plan.app);
            if (!this->works) return {false, false, "it failed"};
            this->installed.push_back(plan.app);
            return {true, false, ""};
        }

        void follow(const xsuite::status::AppView& view, const xsuite::catalog::Channel) override
        {
            if (this->refuses) this->refuse_();
            this->journal.push_back("follow " + view.entry.manifest.name);
        }

        void launch(const xsuite::status::AppView& view) override
        {
            if (this->refuses) this->refuse_();
            this->journal.push_back("launch " + view.entry.manifest.name);
        }

        std::string policy(const std::string&) const override {return "manual";};

        std::vector<std::string> previewPolicy(const std::string& name, const std::string& policy,
            const x::design::Texts&) const override
        {
            if (this->refuses) this->refuse_();
            return {name + " " + policy};
        }

        void setPolicy(const std::string& name, const std::string& policy) override
        {
            if (!this->works) this->refuse_();
            this->journal.push_back("policy " + name + " " + policy);
        }

        xsuite::misc::Overview misc(void) const override
        {
            return {{{xsuite::misc::Tool::CodeMode, "servers", "figma", xsuite::misc::State::Direct, "claude-code user",
                {xsuite::misc::Operation::Hide}}}, {}};
        }

        xsuite::misc::Change miscChange(const xsuite::misc::Request& request) const override
        {
            if (this->refuses) this->refuse_();

            xsuite::misc::Change change;
            change.request = request;
            change.plan.actions = {{{"mock", "misc"}, false, false}};
            return change;
        }

        xsuite::install::Outcome miscApply(const xsuite::misc::Change& change, const x::app::OutputLine& line) override
        {
            this->journal.push_back("misc " + (change.request.names.empty() ? std::string() : change.request.names.front()));
            line("output of the change");
            if (!this->works) return {false, false, "it failed"};
            return {true, false, ""};
        }
};

} // namespace end

#endif /* XSUITE_MOCKBACKEND_H */
