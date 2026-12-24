/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 24/12/2026 by @author TsukiNi

File Name:
##  @file History.hpp

File Description:
##  Saved files and undo of the changes
\**************************************************************/

#ifndef XSUITE_HISTORY_H
    #define XSUITE_HISTORY_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include "MiscType.hpp"     // xsuite::misc::Change, Row
    #include <filesystem>       // std::filesystem::path
    #include <string>           // std::string
    #include <vector>           // std::vector

namespace xsuite::misc { // namespace start

//----------------------------------------------------------------//
/* CLASS */

/*
 * What each change found, to put it back: copies of the files and folders of the user, and the actions
 * which reverse it. They may hold secrets: private folders and files
*/
class History {
    private:
        std::filesystem::path _folder;

        // ---------- Pre-Function -------- //
        // Throws InvalidArgument: no entry of that id
        _nodiscard std::filesystem::path entry_(const std::string& id) const;
        _nodiscard std::vector<std::string> ids_(void) const; // the oldest first

    public:
        // ---------- Pre-Function -------- //
        // Saves what the change is about to write, returns the id of the entry. Throws Write
        _nodiscard std::string save(const xsuite::misc::Change& change);
        // How the files are once the change ran, so the undo knows what was changed since
        void finish(const std::string& id);
        void drop(const std::string& id);
        void markUndone(const std::string& id);
        // The newest first, the undone ones without operation
        _nodiscard std::vector<xsuite::misc::Row> rows(void) const;
        // The change which reverses an entry. Throws InvalidArgument: none, or already undone
        _nodiscard xsuite::misc::Change undo(const std::string& id) const;
        // The files of an entry which are still as its change left them: the only ones put back whole
        _nodiscard std::vector<std::filesystem::path> untouched(const std::string& id) const;
        // Puts those back, and the folders which are gone; returns the files left as they are
        _nodiscard std::vector<std::filesystem::path> restore(const std::string& id,
            const std::vector<std::filesystem::path>& untouched) const;

        // ------------ Function ---------- //
        _nodiscard inline std::filesystem::path folder(const std::string& id) const {return this->_folder / id;};

        // ----------- Constructor -------- //
        History(std::filesystem::path folder)
        : _folder{std::move(folder)} { /* Nothing */ };
};

} // namespace end

#endif /* XSUITE_HISTORY_H */
