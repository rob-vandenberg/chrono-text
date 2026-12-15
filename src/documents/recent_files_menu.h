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

#include <QObject>

#include <vector>

class QAction;
class QMenu;

// --- Version ------------------------------------------------------------
// recent_files_menu.h 0.0.12

// --- Version history ----------------------------------------------------
// v0.0.12: Initial release

namespace chrono_text {

class FileCommands;
class RecentFiles;

// The recent files part of the File menu, just above Exit: the numbered entries, then Restore Recent Closed File,
// Open All Recent Files and Empty Recent Files List. It is only there while the list is not empty.
class RecentFilesMenu : public QObject
{
    Q_OBJECT

public:
    RecentFilesMenu(QMenu *fileMenu, QAction *before, RecentFiles *recent, FileCommands *files);

    // The entries' text, "&1: <path>" and so on; empty while the list is empty.
    QStringList entryTexts() const;
    QAction *restoreAction() const;
    QAction *openAllAction() const;
    QAction *emptyAction() const;

private:
    void rebuild();

    QMenu *m_menu;
    QAction *m_before;
    RecentFiles *m_recent;
    FileCommands *m_files;
    std::vector<QAction *> m_entries;
    QAction *m_separatorAfterEntries;
    QAction *m_restore;
    QAction *m_openAll;
    QAction *m_empty;
    QAction *m_separatorAfterCommands;
};

} // namespace chrono_text
