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
#include "xsuite/platform/linux/desktop.hpp"
#include "xsuite/ui/web/session.hpp"
#include "xsuite/ui/web/Api.hpp"
#include <web_pack/xsuite_web.hpp>
#include <x/net/http/Server.hpp>
#include <x/net/loop/Loop.hpp>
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
    server.listen(options);
    access.bind(server.port());

    const std::string url = "http://127.0.0.1:" + std::to_string(server.port()) + "/?ticket=" + access.issueTicket();

    if (panel.state().stale) (void)panel.refresh();
    loop.start(); // the panel is now the one of the server
    out << "xsuite web page: " << url << std::endl;
    out << "The link works once, within a minute. Ctrl+C ends the server." << std::endl;
    if (open) {
        try {
            xsuite::platform::open_url(url);
        } catch (const utils::exception::IException& e) {
            std::cerr << "xsuite: no browser opened: " << e.info() << std::endl;
        }
    }
    xsuite::platform::wait_for_interrupt();
    loop.invoke([&server](void) {server.stop();});
    loop.stop();
    if (!panel.state().task.empty()) out << "Waiting for the change under way..." << std::endl;
    panel.wait();
    return OK;
}
