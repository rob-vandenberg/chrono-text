// SPDX-License-Identifier: AGPL-3.0-only
//
// Chrono Text, a text editor for Linux.
// Copyright (C) 2026 Rob Vandenberg <RobVandenberg64@gmail.com>
//
// This program is free software: you can redistribute it and/or modify it
// under the terms of the GNU Affero General Public License version 3 as
// published by the Free Software Foundation.
//
// This program is distributed in the hope that it will be useful, but
// WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU Affero
// General Public License for more details.
//
// You should have received a copy of the GNU Affero General Public License
// along with this program. If not, see <https://www.gnu.org/licenses/>.

#pragma once

#include "menu_table.h"
#include "tabs/tab_menu.h"

#include <QPointer>

#include <functional>
#include <map>
#include <utility>
#include <vector>

class QAction;

// --- Version ------------------------------------------------------------
// chosen_tabs.h 0.2.84

// --- Version history ----------------------------------------------------
// v0.2.84: Initial release

namespace chrono_text {

class Document;
class DocumentTabs;
class FileCommands;

// What the menu of a tab does with several chosen tabs at once: each one by itself, and names together in the clipboard.
class ChosenTabs
{
public:
    struct Parts {
        DocumentTabs *tabs;
        FileCommands *files;
        const std::map<Command, QAction *> &actions;
        std::function<QString(const Document &)> folderOf;
    };
    // Each with its area.
    using Tabs = std::vector<std::pair<QPointer<Document>, int>>;

    // What the menu asks for.
    static SeveralTabs menuFor(const Parts &parts, const Tabs &chosen);

private:
    ChosenTabs(const Parts &parts, const Tabs &chosen);

    // Those that are still open in their area.
    std::vector<std::pair<Document *, int>> open() const;
    std::vector<Document *> documents() const;  // each once
    bool isUsable(Command command) const;
    bool isTicked(Command command) const;
    void run(Command command) const;
    // Makes each tab the current one for a command that works on that; after it the tab of before is current again.
    void forEachTab(const std::function<void(Document *)> &run) const;
    void copy(Command command) const;
    void closeOthers() const;
    void moveWithin(bool isToStart) const;

    Parts m_parts;
    Tabs m_chosen;
};

} // namespace chrono_text
