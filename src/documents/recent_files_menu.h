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

#include "documents/file_settings.h"

#include <QObject>

#include <vector>

class QAction;
class QMenu;

// --- Version ------------------------------------------------------------
// recent_files_menu.h 2.0.202

// --- Version history ----------------------------------------------------
// v2.0.202: Always in the submenu Open Recent Files..., below Open...
// v0.1.55: In a submenu, and how the files are shown
// v0.0.12: Initial release

namespace chrono_text {

class FileCommands;
class RecentFiles;

// The submenu "Open Recent Files..." of the File menu, below Open...: the numbered entries, then Restore Recent Closed
// File, Open All Recent Files and Empty Recent Files List. It is only there while the list is not empty.
class RecentFilesMenu : public QObject
{
    Q_OBJECT

public:
    // The three commands stand in the File menu itself at first: they get their names from it ("File/Restore Recent Closed
    // File"), and the kept and imported shortcuts find them by these. moveBelow() then puts all of it in its place.
    RecentFilesMenu(QMenu *fileMenu, RecentFiles *recent, FileCommands *files);
    void moveBelow(const QAction *open);

    // How a file is shown.
    void setLook(FileSettings::RecentShown shown, int length);
    QMenu *submenu() const { return m_submenu; }
    // The path in at most `length` characters: its end, with "..." in front; of a longer file name the middle gives way.
    // At least the first character of the file name stays, however low the length.
    static QString shortened(const QString &path, int length);

    // The entries' text, "&1: <path>" and so on; empty while the list is empty.
    QStringList entryTexts() const;
    QAction *restoreAction() const;
    QAction *openAllAction() const;
    QAction *emptyAction() const;

private:
    void rebuild();
    QString shownPath(const QString &path) const;

    QMenu *m_menu;
    QMenu *m_submenu;
    FileSettings::RecentShown m_shown = FileSettings::RecentShown::FullPath;
    int m_length = FileSettings().recentLength;
    RecentFiles *m_recent;
    FileCommands *m_files;
    std::vector<QAction *> m_entries;
    QAction *m_separatorAfterEntries;
    QAction *m_restore;
    QAction *m_openAll;
    QAction *m_empty;
};

} // namespace chrono_text
