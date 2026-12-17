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
#include "sessions/session_dialogs.h"
#include "sessions/session_file.h"

#include <QDir>
#include <QObject>
#include <QSet>
#include <QStringList>

#include <map>
#include <utility>

class QAction;
class QWidget;

// --- Version ------------------------------------------------------------
// session_commands.h 0.3.126

// --- Version history ----------------------------------------------------
// v0.3.126: The session of now, and writing it when the window closes
// v0.2.90: Initial release

namespace chrono_text {

class Document;
class DocumentTabs;
class FileCommands;
class SessionStore;
class WorkspacePanel;

// File › Load Session..., Save Session... and Restore Previous Session. They add tabs, and never change one that is open.
class SessionCommands : public QObject
{
    Q_OBJECT

public:
    struct Parts {
        DocumentTabs *tabs;
        FileCommands *files;
        WorkspacePanel *workspace;
        SessionStore *store;  // null when nothing is kept between starts
        QWidget *window;
    };
    SessionCommands(const Parts &parts, const std::map<Command, QAction *> &actions);

    // False for a command of another part of the program.
    bool run(Command command);
    void setDialogs(SessionDialogs dialogs) { m_dialogs = std::move(dialogs); }

    // Whether the settings make this file a session by its name.
    bool isSession(const QString &path) const;
    // Adds the files of a session to the tabs.
    void load(const QString &path);
    // The tabs of now, with the folders of Folder as Workspace when it has any, as the bytes of a session file.
    QByteArray bytesNow() const;
    // Whether this session file was read without fault since the window opened: only then may its window write over it at close.
    bool hasLoaded(const QString &path) const { return m_loaded.contains(QDir::cleanPath(path)); }
    // Writes them to the session of a window of its own, when it closes; tells the user when they can't be written.
    void writeAtClose(const QString &path, const QByteArray &bytes) const;

private:
    void showUsable();
    void choose();
    void save();
    void restorePrevious();
    QString extension() const;
    Document *open(const SessionTab &tab, const QString &path) const;
    void addFolders(const SessionFile &session, QStringList &missing) const;
    SessionFile sessionNow(bool withFolders, QStringList &left) const;
    void tell(const QString &title, const QString &text, bool isError) const;
    // One message with the names of the files that did not come.
    void tellMissing(const QString &title, const QStringList &missing) const;

    Parts m_parts;
    std::map<Command, QAction *> m_actions;
    SessionDialogs m_dialogs;
    QSet<QString> m_loaded;  // the session files that were read without fault
};

} // namespace chrono_text
