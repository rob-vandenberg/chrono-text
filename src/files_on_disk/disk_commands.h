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

#include "files_on_disk/desktop_opener.h"
#include "menu_table.h"

#include <QObject>

#include <map>

class QAction;
class QWidget;

// --- Version ------------------------------------------------------------
// disk_commands.h 0.2.89

// --- Version history ----------------------------------------------------
// v0.2.89: Initial release

namespace chrono_text {

class Document;
class DocumentTabs;
class FileCommands;

// The commands of the File menu for the file of the current tab: where it is, another name, and the trash.
class DiskCommands : public QObject
{
    Q_OBJECT

public:
    struct Parts {
        DocumentTabs *tabs;
        FileCommands *files;
        QWidget *window;
    };
    DiskCommands(const Parts &parts, const std::map<Command, QAction *> &actions);

    // False for a command of another part of the program.
    bool run(Command command);
    DesktopOpener &opener() { return m_opener; }

private:
    void showUsable();
    void rename(Document *document);
    QString renameTo(Document *document, const QString &name);  // what went wrong, or empty
    QString problemWith(const Document *document, const QString &name) const;
    void moveToTrash(Document *document);

    Parts m_parts;
    std::map<Command, QAction *> m_actions;
    DesktopOpener m_opener;
};

} // namespace chrono_text
