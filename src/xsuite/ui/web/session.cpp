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
##  @file session.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/ui/panel/ContextBackend.hpp"
#include "xsuite/ui/web/session.hpp"
#include "xsuite/ui/web/Api.hpp"
#include <web_pack/xsuite_web.hpp>
#include <x/net/http/Server.hpp>
#include <x/net/http/serve.hpp>
#include <x/net/loop/Loop.hpp>
#include <x/app/open.hpp>
#include <functional>
#include <iostream>
#include <chrono>
#include <string>

int xsuite::web::run_session(xsuite::ui::Context& context, const std::uint16_t port, const bool open, std::ostream& out)
{
    xsuite::panel::ContextBackend backend(context);
    xsuite::panel::Panel panel(backend, x::design::resolve_language(context.settings().language()));
    x::net::Access access("xsuite-session", std::chrono::minutes(1));
    x::web::Assets assets;

    assets.add(x::web::app::xsuite_web());
    assets.addLibrary();

    xsuite::web::Api api(panel, access, assets, context.settings().theme());
    x::net::Loop loop;
    x::net::Server server(loop);
    x::net::ServerOptions options; // the loopback address only

    options.port = port;
    server.fallback([&api](const x::net::Request& request) {return api.handle(request);});
    if (panel.state().stale) (void)panel.refresh(); // before the loop: then the panel is the one of the server

    // Once listening: the port is known
    const std::function<void(void)> started = [&access, &server, &out, open](void) {
        access.bind(server.port());

        const std::string url = "http://127.0.0.1:" + std::to_string(server.port()) + "/?ticket=" + access.issueTicket();

        out << "xsuite web page: " << url << std::endl;
        out << "The link works once, within a minute. Ctrl+C ends the server." << std::endl;
        if (!open) return;
        try {
            if (!x::app::open_url(url)) std::cerr << "xsuite: no browser opened, open the link by hand" << std::endl;
        } catch (const utils::exception::IException& e) {
            std::cerr << "xsuite: no browser opened: " << e.info() << std::endl;
        }
    };

    x::net::serve_until_signal(loop, server, options, started);
    if (!panel.state().task.empty()) out << "Waiting for the change under way..." << std::endl;
    panel.wait();
    return OK;
}
