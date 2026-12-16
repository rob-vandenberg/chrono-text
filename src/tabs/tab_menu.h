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

#include <QPoint>

#include <functional>
#include <map>
#include <optional>

class QAction;
class QMenu;
class QWidget;

// --- Version ------------------------------------------------------------
// tab_menu.h 0.2.84

// --- Version history ----------------------------------------------------
// v0.2.84: The same menu for several tabs
// v0.2.82: Initial release

namespace chrono_text {

class Document;

// What the menu does when more than one tab is chosen.
struct SeveralTabs {
    std::function<bool(Command)> isUsable;
    std::function<bool(Command)> isTicked;
    std::function<void(Command)> run;
    bool isPinned = false;  // every one of them
    std::function<void(bool)> pin;
};

// The menu of a tab: what the main menus can do with the current document. An item is usable when that of the main menu is.
struct TabMenuParts {
    QWidget *window;
    Document *document;
    const std::map<Command, QAction *> &actions;
    QPoint place;  // on the screen
    // Set: the menu works on several tabs. What it doesn't know is as for one.
    std::optional<SeveralTabs> several;
};
// It deletes itself when it closes.
QMenu *openTabMenu(const TabMenuParts &parts);

} // namespace chrono_text
