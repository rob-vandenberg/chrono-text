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

#include <QObject>

#include <map>

class QAction;
class QSettings;

// --- Version ------------------------------------------------------------
// view_commands.h 0.2.80

// --- Version history ----------------------------------------------------
// v0.2.80: Initial release

namespace chrono_text {

class Document;
class DocumentTabs;
class TextEditing;
class TextStyler;

// The commands of the View menu that say how the text is shown, with their ticks.
class ViewCommands : public QObject
{
    Q_OBJECT

public:
    struct Parts {
        DocumentTabs *tabs;
        TextStyler *styler;
        const TextEditing *editing;
        QSettings *settings;  // can be none
    };
    ViewCommands(const Parts &parts, const std::map<Command, QAction *> &actions, QObject *parent);

    // False for a command of another part of the program.
    bool run(Command command);

private:
    bool runSymbols(Command command);
    bool runFolding(Command command);
    void add(Document *document);
    void showTicks();

    Parts m_parts;
    std::map<Command, QAction *> m_actions;
};

} // namespace chrono_text
