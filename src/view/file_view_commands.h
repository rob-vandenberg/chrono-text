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
#include "chrono/localization/c_localization.h"
#include "view/browsers.h"

#include <QObject>

#include <functional>
#include <map>

class QAction;
class QWidget;

// --- Version ------------------------------------------------------------
// file_view_commands.h 1.0.133

// --- Version history ----------------------------------------------------
// v1.0.133: Uses the Chrono C++ library
// v0.2.81: Initial release

namespace chrono_text {

class DocumentTabs;
class FileCommands;

// The commands of the View menu about the file of the tab: in a browser, Summary... and Monitoring.
class FileViewCommands : public QObject
{
    Q_OBJECT

public:
    struct Parts {
        DocumentTabs *tabs;
        FileCommands *files;
        QWidget *window;
    };
    // `showMessage`: for a moment, in the bottom line.
    FileViewCommands(const Parts &parts, const std::map<Command, QAction *> &actions, std::function<void(const QString &)> showMessage, QObject *parent);

    // False for a command of another part of the program.
    bool run(Command command);
    void setLocalization(const CLocalization &localization) { m_localization = localization; }
    void setBrowsers(Browsers browsers);

private:
    void showUsable();
    void open(Browser browser);
    void showSummary();
    void monitor();

    Parts m_parts;
    std::map<Command, QAction *> m_actions;
    std::function<void(const QString &)> m_showMessage;
    CLocalization m_localization;
    Browsers m_browsers;
};

} // namespace chrono_text
