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
##  @file GuiType.hpp

File Description:
##  What a card of the window asks, and how a proposal is put to the user
\**************************************************************/

#ifndef XSUITE_GUITYPE_H
    #define XSUITE_GUITYPE_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #include "../../core/catalog/CatalogType.hpp"  // xsuite::catalog::Channel
    #include "../panel/PanelType.hpp"              // xsuite::panel::Proposal, Request
    #include <functional>                          // std::function

namespace xsuite::gui { // namespace start

//----------------------------------------------------------------//
/* TYPEDEF */

// True to run the proposal; `danger` when it removes something. Told only, when it can't run (id 0)
using Asker = std::function<bool(const xsuite::panel::Proposal& proposal, const bool danger)>;

//----------------------------------------------------------------//
/* STRUCT */
struct CardActions {
    std::function<void(const xsuite::panel::Request request)> change;
    std::function<void(const xsuite::catalog::Channel channel)> follow;
    std::function<void(void)> launch;
    std::function<void(const bool shown)> details;
    std::function<void(const std::string& policy)> policy; // "notify", "scheduled 04:00"...
};

} // namespace end

#endif /* XSUITE_GUITYPE_H */
