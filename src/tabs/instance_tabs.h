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

#include <QJsonObject>
#include <QObject>
#include <QPoint>
#include <QString>
#include <QStringList>

#include <functional>
#include <map>
#include <optional>

class QAction;
class QDrag;
class QWidget;

// --- Version ------------------------------------------------------------
// instance_tabs.h 0.3.128

// --- Version history ----------------------------------------------------
// v0.3.128: Unsaved and new tabs go too, through a copy
// v0.3.127: Initial release

namespace chrono_text {

class Document;
class DocumentTabs;
class FileCommands;

// Tabs that go to another instance of Chrono Text: View › Move/Clone Current Document › Move to New Instance and Open in New Instance,
// and a tab dragged out of the window. Let go on another Chrono Text window, it goes there (Ctrl: it is there too); let go where no
// Chrono Text window is, it starts a new instance (Ctrl: it stays here too). A tab with unsaved changes, or a new one, goes with a copy
// of its text in the folder of the copies (SessionStore::handOver); a saved file without changes goes by its path.
class InstanceTabs : public QObject
{
    Q_OBJECT

public:
    struct Parts {
        DocumentTabs *tabs;
        FileCommands *files;
        QWidget *window;
        std::function<void()> leave;  // ends the window, as File › Exit does
        std::function<QString()> copiesFolder;  // where the unsaved changes are kept; empty: nowhere
    };
    // How a drag ended.
    struct DragEnd {
        Qt::DropAction action = Qt::IgnoreAction;  // of the Chrono Text window that took the tab; none: IgnoreAction
        bool isCancelled = false;                  // Escape
        bool isCtrlHeld = false;
        QPoint place;  // where it was let go, on the screen
    };
    // Starts a new instance with these arguments; false when it can't. Runs the drag. The tests put their own in their place.
    using Starter = std::function<bool(const QStringList &arguments)>;
    using Dragger = std::function<DragEnd(QDrag *drag)>;

    InstanceTabs(const Parts &parts, const std::map<Command, QAction *> &actions);

    // False for a command of another part of the program.
    bool run(Command command);
    void setStarter(Starter starter) { m_starter = std::move(starter); }
    void setDragger(Dragger dragger) { m_dragger = std::move(dragger); }

    // What a dragged tab carries between the instances: its file's full path.
    static QString mimeType();
    // What a dragged tab with unsaved changes, or a new one, carries instead: the path of its list (SessionStore::handOver).
    static QString movedMimeType();
    // The option of a new instance that takes such a tab: -movedTab=<list>.
    static QString movedOption();
    // Whether a tab can go to another instance: a saved file without changes always; another when there is a folder for its copy.
    bool canLeave(const Document *document) const;
    // The tab of such a list comes here, at the start of a new instance; then the list goes.
    void takeMoved(const QString &list);

    bool eventFilter(QObject *watched, QEvent *event) override;
    // Greys the commands for a tab that can't go.
    void showUsable();

private:
    void drag(Document *document, int area);
    // Starts a new instance with the file or the -movedTab option; `place`: where its window opens, on X11. Tells the user when it can't.
    bool startNew(const QString &argument, const std::optional<QPoint> &place);
    void tellNotStarted();
    // Writes the copy of a tab that can't go by its path; empty when it needs none, null when it can't be written (and says so).
    std::optional<QString> handOver(Document *document, int area);
    void forget(const QString &list) const;
    // Whether a tab of this list may come: not when its file is open here with changes of its own.
    bool mayCome(const QJsonObject &tab) const;
    void tellOpenWithChanges(const QString &path);
    void take(const QJsonObject &tab, const QByteArray &text);
    // The tab leaves this window, and the window closes when no tab is left.
    void remove(Document *document, int area);

    Parts m_parts;
    std::map<Command, QAction *> m_actions;
    Starter m_starter;
    Dragger m_dragger;
    bool m_isDroppedHome = false;  // the dragged tab was let go on its own window
};

} // namespace chrono_text
