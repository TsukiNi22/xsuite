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
##  @file Api.cpp

File Description:
##  Unit tests of the Api of the local web page
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/ui/web/Api.hpp"
#include "tools/MockBackend.hpp"
#include <gtest/gtest.h>
#include <optional>
#include <string>

/* ------------------------------- Api ------------------------------- */

static std::string header_of(const x::net::Response& response, const std::string& name)
{
    for (const auto &[header, value]: response.headers) {
        if (header == name) return value;
    }
    return "";
}

// The panel reads the applications when it is made: the backend knows the installed one before it
struct XnoteInstalled: tests::tools::MockBackend {
    XnoteInstalled() {this->installed = {"xnote"};};
};

class ApiTest: public ::testing::Test {
    protected:
        XnoteInstalled _backend;
        xsuite::panel::Panel _panel{_backend, x::design::Language::En};
        x::net::Access _access{"xsuite-session"};
        x::web::Assets _assets;
        xsuite::web::Api _api{_panel, _access, _assets, "dark"};
        std::string _cookie;

        void SetUp(void) override
        {
            this->_access.bind(8080);
        }

        static x::net::Request request(const std::string& method, const std::string& path, const std::string& query = "")
        {
            x::net::Request request;

            request.method = method;
            request.path = path;
            request.query = query;
            request.headers["host"] = "127.0.0.1:8080";
            return request;
        }

        // A request of the page: its cookie, and its origin to change something
        x::net::Response send(const std::string& method, const std::string& path, const std::string& query = "")
        {
            x::net::Request asked = this->request(method, path, query);

            if (this->_cookie.empty()) this->enter();
            asked.headers["cookie"] = this->_cookie;
            if (method != "GET") asked.headers["origin"] = "http://127.0.0.1:8080";
            return this->_api.handle(asked);
        }

        void enter(void)
        {
            const x::net::Response response = this->_api.handle(this->request("GET", "/", "ticket=" + this->_access.issueTicket()));
            const std::string set = header_of(response, "Set-Cookie");

            this->_cookie = set.substr(0, set.find(';'));
        }
};

TEST_F(ApiTest, RefusesAnotherHost)
{
    x::net::Request asked = this->request("GET", "/");

    asked.headers["host"] = "evil.example:8080";
    EXPECT_EQ(this->_api.handle(asked).status, 403);
}

TEST_F(ApiTest, GivesASessionForTheTicketOnce)
{
    const std::string query = "ticket=" + this->_access.issueTicket();
    const x::net::Response first = this->_api.handle(this->request("GET", "/", query));

    EXPECT_EQ(first.status, 303);
    EXPECT_EQ(header_of(first, "Location"), "/");
    EXPECT_NE(header_of(first, "Set-Cookie").find("HttpOnly"), std::string::npos);
    EXPECT_EQ(this->_api.handle(this->request("GET", "/", query)).status, 403);
}

TEST_F(ApiTest, RefusesTheStateWithoutASession)
{
    EXPECT_EQ(this->_api.handle(this->request("GET", "/api/state")).status, 403);
}

TEST_F(ApiTest, ReadsTheApplicationsAndWhatRuns)
{
    const x::net::Response response = this->send("GET", "/api/state");

    ASSERT_EQ(response.status, 200);

    const x::app::Value state = x::app::Value::parse(response.body);

    ASSERT_EQ(state.at("apps").size(), 2u);
    EXPECT_EQ(state.at("apps")[0].at("name"), "xnote");
    EXPECT_TRUE(state.at("apps")[0].contains("runtime"));
    EXPECT_FALSE(state.at("apps")[1].contains("runtime"));
    EXPECT_EQ(state.at("theme"), "dark");
    EXPECT_EQ(state.at("labels").at("install"), "Install");
}

TEST_F(ApiTest, SaysWhenNothingChanged)
{
    const std::string version = std::to_string(this->_panel.version());
    const x::app::Value state = x::app::Value::parse(this->send("GET", "/api/state", "since=" + version).body);

    EXPECT_EQ(state.value("unchanged", false), true);
    EXPECT_FALSE(state.contains("apps"));
}

TEST_F(ApiTest, AppliesOnlyWhatWasProposedAndAccepted)
{
    const x::app::Value proposal = x::app::Value::parse(this->send("POST", "/api/propose", "request=install&app=xdesk").body);
    const std::uint64_t id = proposal.at("id").get<std::uint64_t>();

    ASSERT_NE(id, 0u);
    EXPECT_TRUE(this->_backend.journal.empty());
    EXPECT_EQ(this->send("POST", "/api/accept", "id=" + std::to_string(id)).status, 200);
    this->_panel.wait();
    ASSERT_EQ(this->_backend.journal.size(), 1u);
    EXPECT_EQ(this->_backend.journal.front(), "apply xdesk");
}

TEST_F(ApiTest, RefusesAChangeFromAnotherPage)
{
    x::net::Request asked = this->request("POST", "/api/launch", "app=xnote");

    this->enter();
    asked.headers["cookie"] = this->_cookie;
    asked.headers["origin"] = "http://evil.example";
    EXPECT_EQ(this->_api.handle(asked).status, 403);
    asked.headers.erase("origin");
    EXPECT_EQ(this->_api.handle(asked).status, 403);
    EXPECT_TRUE(this->_backend.journal.empty());
}

TEST_F(ApiTest, RejectsWhatItDoesNotKnow)
{
    EXPECT_EQ(this->send("POST", "/api/propose", "request=format&app=xnote").status, 400);
    EXPECT_EQ(this->send("POST", "/api/follow", "app=xnote&channel=nightly").status, 400);
    EXPECT_EQ(this->send("GET", "/api/refresh").status, 405);
    EXPECT_EQ(this->send("POST", "/api/state").status, 405);
    EXPECT_EQ(this->send("POST", "/api/nothing").status, 404);
}

TEST_F(ApiTest, FollowsAChannelAndLaunches)
{
    EXPECT_EQ(x::app::Value::parse(this->send("POST", "/api/follow", "app=xnote&channel=pre").body).at("message"), "");
    EXPECT_EQ(x::app::Value::parse(this->send("POST", "/api/launch", "app=xnote").body).at("message"), "");
    EXPECT_EQ(this->_backend.journal.size(), 2u);
}

TEST_F(ApiTest, ProposesThenKeepsAPolicy)
{
    const x::app::Value proposal = x::app::Value::parse(this->send("POST", "/api/policy", "app=xnote&policy=notify").body);
    const std::uint64_t id = proposal.at("id").get<std::uint64_t>();

    ASSERT_NE(id, 0u);
    EXPECT_TRUE(this->_backend.journal.empty());
    EXPECT_EQ(this->send("POST", "/api/accept", "id=" + std::to_string(id)).status, 200);
    this->_panel.wait();
    EXPECT_EQ(this->_backend.journal, std::vector<std::string>{"policy xnote notify"});
}

TEST_F(ApiTest, GivesTheMiscellaneousSectionOnceAsked)
{
    EXPECT_FALSE(x::app::Value::parse(this->send("GET", "/api/state").body).contains("misc"));
    EXPECT_EQ(this->send("POST", "/api/misc/load").status, 200);
    this->_panel.wait();

    const x::app::Value state = x::app::Value::parse(this->send("GET", "/api/state").body);

    ASSERT_EQ(state.at("misc").at("rows").size(), 1u);
    EXPECT_EQ(state.at("misc").at("rows")[0].at("tool"), "code-mode");
    EXPECT_EQ(state.at("misc").at("rows")[0].at("operations")[0].at("op"), "hide");
    EXPECT_EQ(state.at("labels").at("misc"), "Miscellaneous");
}

TEST_F(ApiTest, ProposesAChangeOfATool)
{
    EXPECT_EQ(this->send("POST", "/api/misc/propose", "tool=xnote&op=hide&name=figma").status, 400);
    EXPECT_EQ(this->send("POST", "/api/misc/propose", "tool=code-mode&op=erase&name=figma").status, 400);

    const x::app::Value proposal
        = x::app::Value::parse(this->send("POST", "/api/misc/propose", "tool=code-mode&op=hide&name=figma").body);

    ASSERT_NE(proposal.at("id").get<std::uint64_t>(), 0u);
    EXPECT_TRUE(this->_backend.journal.empty());
}
