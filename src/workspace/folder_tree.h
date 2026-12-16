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

#include "workspace/folder_reader.h"

#include <QHash>
#include <QIcon>
#include <QSet>
#include <QTimer>
#include <QTreeWidget>

#include <set>

class QSettings;

// --- Version ------------------------------------------------------------
// folder_tree.h 0.2.90

// --- Version history ----------------------------------------------------
// v0.2.90: Sessions
// v0.2.85: Initial release

namespace chrono_text {

// The folders of Folder as Workspace ("roots") with what is in them. A folder is read when it is unfolded, in the background. While the
// tree shows, it looks every two seconds whether an unfolded folder changed: that works on every kind of disk, also over a network.
// It never changes anything on disk.
class FolderTree : public QTreeWidget
{
    Q_OBJECT

public:
    enum class Kind { Root, Folder, LinkedFolder, File };

    // The roots and what is unfolded are kept in `settings`.
    FolderTree(QSettings *settings, bool followsLinks);

    QStringList roots() const;
    // Adds a root and goes to it. A folder inside a root is not added: the tree goes to it. One that holds a root is not added either:
    // gives that root; else it gives nothing.
    QString add(const QString &folder);
    // What is unfolded inside a root.
    QStringList unfoldedIn(const QString &root) const;
    // These are unfolded as soon as they show.
    void unfoldLater(const QStringList &folders);
    // Out of the panel; on disk nothing changes.
    void removeRoot(const QTreeWidgetItem *row);
    void removeAll();
    void unfoldAll();
    void foldAll();
    // Unfolds the way to a file or folder and selects it.
    void locate(const QString &path);
    // Whether it can be in one of the roots, by its name.
    bool holds(const QString &path) const { return !rootOf(path).isEmpty(); }
    // Whether links to folders can be unfolded.
    void setFollowsLinks(bool follows);
    // Looks at the disk now.
    void look();

    static Kind kindOf(const QTreeWidgetItem *row);
    static QString pathOf(const QTreeWidgetItem *row);
    // A root that isn't there, such as a drive that isn't connected, or a folder that may not be read.
    static bool isGone(const QTreeWidgetItem *row);

    static constexpr int mostUnfolded = 2000;  // folders, by Unfold all

signals:
    void rootsChanged();
    void fileChosen(const QString &path);
    // A right click, or the menu key; `row` is null on the empty room.
    void menuAsked(QTreeWidgetItem *row, const QPoint &place);
    // Unfold all stopped at its limit.
    void unfoldingStopped();
    // Esc: back to the text.
    void left();

protected:
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void changeEvent(QEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;

private:
    struct Folder {
        QTreeWidgetItem *row = nullptr;
        FolderStamp stamp;
        bool isRead = false;
        bool isBeingRead = false;
    };

    QString rootOf(const QString &path) const;
    void addRoot(const QString &folder);
    bool canUnfold(const QTreeWidgetItem *row) const;
    void read(const QString &path);
    void takeContent(const QString &path, const FolderContent &content);
    void takeStamps(const QString &root, const FolderReader::Stamps &stamps);
    void showEntries(QTreeWidgetItem *row, const std::vector<FolderContent::Entry> &entries);
    QTreeWidgetItem *makeRow(const QString &folder, const FolderContent::Entry &entry);
    // The rows that went: their folders are forgotten; `isGone`: also that they were unfolded.
    void forget(const QTreeWidgetItem *row, bool isGone);
    void removeRows(QTreeWidgetItem *row, const std::vector<int> &places);
    // For Unfold all.
    void unfoldUnder(QTreeWidgetItem *row);
    // A folder that is also one of those it is in, through a link.
    bool isLoop(const QTreeWidgetItem *row) const;
    // The folders that are unfolded and can be seen.
    void collectOpen(const QTreeWidgetItem *row, QStringList &paths) const;
    void goOn();  // with locate()
    void stopAll();
    void takeUnfolded(const QTreeWidgetItem *row, bool isUnfolded);
    void showIcons();
    void keep();

    QSettings *m_settings;
    bool m_followsLinks;
    FolderReader m_reader;
    QTimer m_looks;
    QTimer m_keeps;
    QSet<QString> m_lookedAt;  // the roots being looked at; one that doesn't answer doesn't stop the others
    QHash<QString, Folder> m_folders;
    std::set<QString> m_unfolded;
    int m_beingRead = 0;
    bool m_unfoldsAll = false;
    QString m_target;             // what locate() is on its way to
    bool m_isReadAgain = false;   // the last folder on that way
};

} // namespace chrono_text
