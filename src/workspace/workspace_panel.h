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

#include "documents/questions.h"
#include "files_on_disk/desktop_opener.h"
#include "panels/dock_panel.h"

#include <functional>

class QMenu;
class QToolButton;
class QTreeWidgetItem;

// --- Version ------------------------------------------------------------
// workspace_panel.h 0.2.90

// --- Version history ----------------------------------------------------
// v0.2.90: Sessions
// v0.2.89: Open in Terminal
// v0.2.87: addFolder() is for the File menu too
// v0.2.85: Initial release

namespace chrono_text {

class DocumentTabs;
class FileCommands;
class FolderTree;

// View › Folder as Workspace: one or more folders with what is in them. Nothing in it changes anything on disk.
class WorkspacePanel : public DockPanel
{
    Q_OBJECT

public:
    struct Parts {
        DocumentTabs *tabs;
        FileCommands *files;
        std::function<void(const QString &folder)> findIn;           // Find in Files there
        std::function<void(const QString &message)> showMessage;  // in the status bar
    };
    // Asks for a folder, from this one on; empty when cancelled.
    using FolderChooser = std::function<QString(QWidget *parent, const QString &start)>;

    WorkspacePanel(Parts parts, QSettings *settings, QMainWindow *window);

    FolderTree *tree() const { return m_tree; }
    QToolButton *unfoldButton() const { return m_unfold; }
    QToolButton *foldButton() const { return m_fold; }
    QToolButton *locateButton() const { return m_locate; }

    // File › Open Folder as Workspace..., and Add... in the panel.
    void chooseFolder();
    // Opens the panel with the folder in it, and these in it unfolded.
    void addFolder(const QString &folder, const QStringList &unfolded = {});
    // The menu of a row, or of the empty room (null).
    QMenu *showMenu(QTreeWidgetItem *row, const QPoint &place);

    // The tests put their own in their place.
    void setDesktop(Desktop desktop) { m_opener.setDesktop(std::move(desktop)); }
    void setFolderChooser(FolderChooser chooser) { m_chooseFolder = std::move(chooser); }

protected:
    void changeEvent(QEvent *event) override;

private:
    void openFile(const QString &path);
    void tellCannotOpen(const QString &path) const;
    void toText();
    void showUsable();
    void showIcons();

    Parts m_parts;
    DesktopOpener m_opener;
    FolderChooser m_chooseFolder;
    FolderTree *m_tree;
    QToolButton *m_unfold;
    QToolButton *m_fold;
    QToolButton *m_locate;
};

} // namespace chrono_text
