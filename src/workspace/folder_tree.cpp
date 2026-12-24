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

#include "workspace/folder_tree.h"

#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "chrono/look/toolbar_icon.h"
#include "files_on_disk/shown_path.h"

#include <QContextMenuEvent>
#include <QDir>
#include <QHeaderView>
#include <QKeyEvent>
#include <QSettings>

#include <algorithm>
#include <utility>

// --- Version ------------------------------------------------------------
// folder_tree.cpp 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: Paths are shown as Windows writes them
// v1.0.133: Uses the Chrono C++ library
// v0.2.90: Sessions
// v0.2.85: Initial release

namespace chrono_text {

namespace {

const QString rootsKey = QStringLiteral("workspace/roots");
const QString unfoldedKey = QStringLiteral("workspace/unfolded");
constexpr int kindRole = Qt::UserRole;
constexpr int pathRole = Qt::UserRole + 1;  // of a root
constexpr int goneRole = Qt::UserRole + 2;
constexpr int iconSide = 16;      // pixels at 100%
constexpr int lookEvery = 2000;   // milliseconds

// A row makes its icon, its hint and its color when they are asked: a folder can have a hundred thousand files.
class Row : public QTreeWidgetItem
{
public:
    Row(const QString &name, FolderTree::Kind kind)
        : QTreeWidgetItem(QStringList(name), Type)
    {
        setData(0, kindRole, static_cast<int>(kind));
    }

    QVariant data(int column, int role) const override
    {
        switch (role) {
        case Qt::ToolTipRole: {
            const FolderTree::Kind kind = FolderTree::kindOf(this);
            return kind == FolderTree::Kind::Root || kind == FolderTree::Kind::File ? shownPath(FolderTree::pathOf(this)) : QVariant();
        }
        case Qt::ForegroundRole:
            return FolderTree::isGone(this) && treeWidget() != nullptr ? treeWidget()->palette().brush(QPalette::Disabled, QPalette::Text) : QVariant();
        case Qt::DecorationRole:
            return treeWidget() == nullptr ? QVariant() : treeWidget()->property(FolderTree::kindOf(this) == FolderTree::Kind::File ? "file-icon" : "folder-icon");
        default:
            return QTreeWidgetItem::data(column, role);
        }
    }
};

QString within(const QString &folder, const QString &name)
{
    return folder.endsWith(u'/') ? folder + name : folder + u'/' + name;
}

bool isInside(const QString &path, const QString &folder)
{
    return path == folder || path.startsWith(folder.endsWith(u'/') ? folder : folder + u'/');
}

} // namespace

FolderTree::FolderTree(QSettings *settings, bool followsLinks)
    : m_settings(settings)
    , m_followsLinks(followsLinks)
{
    setColumnCount(1);
    header()->hide();
    // A long name is read by scrolling sideways.
    header()->setStretchLastSection(false);
    header()->setSectionResizeMode(QHeaderView::ResizeToContents);
    setUniformRowHeights(true);
    setEditTriggers(NoEditTriggers);
    setAutoScroll(false);  // sideways, at every click on a long name
    whenScaled(this, [this] {
        setIconSize(QSize(scaledSize(iconSide), scaledSize(iconSide)));
        showIcons();
    });
    m_looks.setInterval(lookEvery);
    connect(&m_looks, &QTimer::timeout, this, &FolderTree::look);
    m_keeps.setSingleShot(true);
    connect(&m_keeps, &QTimer::timeout, this, &FolderTree::keep);
    connect(&m_reader, &FolderReader::contentRead, this, &FolderTree::takeContent);
    connect(&m_reader, &FolderReader::looked, this, &FolderTree::takeStamps);
    connect(this, &QTreeWidget::itemExpanded, this, [this](const QTreeWidgetItem *row) { takeUnfolded(row, true); });
    connect(this, &QTreeWidget::itemCollapsed, this, [this](const QTreeWidgetItem *row) { takeUnfolded(row, false); });
    connect(this, &QTreeWidget::itemDoubleClicked, this, [this](const QTreeWidgetItem *row) {
        if (kindOf(row) == Kind::File)
            emit fileChosen(pathOf(row));
    });
    if (m_settings == nullptr)
        return;
    const QStringList unfolded = m_settings->value(unfoldedKey).toStringList();
    m_unfolded = std::set<QString>(unfolded.begin(), unfolded.end());
    for (const QString &root : m_settings->value(rootsKey).toStringList()) {
        if (QDir::isAbsolutePath(root) && rootOf(root).isEmpty())
            addRoot(root);
    }
}

FolderTree::Kind FolderTree::kindOf(const QTreeWidgetItem *row)
{
    return static_cast<Kind>(row->data(0, kindRole).toInt());
}

QString FolderTree::pathOf(const QTreeWidgetItem *row)
{
    if (row == nullptr)
        return {};
    return row->parent() == nullptr ? row->data(0, pathRole).toString() : within(pathOf(row->parent()), row->text(0));
}

bool FolderTree::isGone(const QTreeWidgetItem *row)
{
    return row->data(0, goneRole).toBool();
}

QStringList FolderTree::roots() const
{
    QStringList all;
    for (int index = 0; index < topLevelItemCount(); ++index)
        all += pathOf(topLevelItem(index));
    return all;
}

QString FolderTree::rootOf(const QString &path) const
{
    if (!path.isEmpty()) {
        for (const QString &root : roots()) {
            if (isInside(path, root))
                return root;
        }
    }
    return {};
}

void FolderTree::addRoot(const QString &folder)
{
    const QString name = folder.section(u'/', -1);
    auto *row = new Row(name.isEmpty() ? folder : name, Kind::Root);
    row->setData(0, pathRole, folder);
    row->setChildIndicatorPolicy(QTreeWidgetItem::ShowIndicator);
    m_folders.insert(folder, {.row = row, .stamp = {}});
    addTopLevelItem(row);
    if (m_unfolded.contains(folder) && isVisible())
        row->setExpanded(true);
}

QString FolderTree::add(const QString &folder)
{
    const QString path = QDir::cleanPath(QDir::fromNativeSeparators(folder));
    if (holds(path)) {
        locate(path);
        return {};
    }
    for (const QString &root : roots()) {
        if (isInside(root, path))
            return root;
    }
    stopAll();
    m_unfolded.insert(path);
    addRoot(path);
    QTreeWidgetItem *row = m_folders.value(path).row;
    row->setExpanded(true);
    setCurrentItem(row);
    scrollToItem(row);
    m_keeps.start(0);
    emit rootsChanged();
    return {};
}

QStringList FolderTree::unfoldedIn(const QString &root) const
{
    QStringList folders;
    for (const QString &each : m_unfolded) {
        if (isInside(each, root) && each != root)
            folders << each;
    }
    return folders;
}

void FolderTree::unfoldLater(const QStringList &folders)
{
    for (const QString &each : folders)
        m_unfolded.insert(QDir::cleanPath(each));
}

void FolderTree::removeRoot(const QTreeWidgetItem *row)
{
    if (row == nullptr || kindOf(row) != Kind::Root)
        return;
    stopAll();
    forget(row, true);
    delete row;
    m_keeps.start(0);
    emit rootsChanged();
}

void FolderTree::removeAll()
{
    stopAll();
    m_folders.clear();
    m_unfolded.clear();
    clear();
    m_keeps.start(0);
    emit rootsChanged();
}

void FolderTree::stopAll()
{
    m_unfoldsAll = false;
    m_target.clear();
}

bool FolderTree::canUnfold(const QTreeWidgetItem *row) const
{
    const Kind kind = kindOf(row);
    return kind != Kind::File && (kind != Kind::LinkedFolder || m_followsLinks);
}

void FolderTree::setFollowsLinks(bool follows)
{
    if (std::exchange(m_followsLinks, follows) == follows)
        return;
    for (const QString &path : m_folders.keys()) {
        // A row goes with the folder it is in.
        const auto found = m_folders.constFind(path);
        if (found == m_folders.constEnd() || kindOf(found->row) != Kind::LinkedFolder)
            continue;
        QTreeWidgetItem *row = found->row;
        if (!follows) {
            row->setExpanded(false);
            for (int place = 0; place < row->childCount(); ++place)
                forget(row->child(place), true);
            qDeleteAll(row->takeChildren());
            m_folders[path].isRead = false;
            m_folders[path].stamp.reset();
        }
        row->setChildIndicatorPolicy(follows ? QTreeWidgetItem::ShowIndicator : QTreeWidgetItem::DontShowIndicator);
    }
}

void FolderTree::takeUnfolded(const QTreeWidgetItem *row, bool isUnfolded)
{
    const QString path = pathOf(row);
    if (isUnfolded) {
        m_unfolded.insert(path);
        // What is in it can have changed while it was folded, and so can the folders under it.
        m_folders.value(path).isRead ? look() : read(path);
    } else {
        m_unfolded.erase(path);
    }
    m_keeps.start(0);
}

void FolderTree::read(const QString &path)
{
    Folder &folder = m_folders[path];
    if (folder.isBeingRead)
        return;
    folder.isBeingRead = true;
    ++m_beingRead;
    m_reader.read(path);
}

void FolderTree::takeContent(const QString &path, const FolderContent &content)
{
    --m_beingRead;
    if (const auto found = m_folders.find(path); found != m_folders.end()) {
        QTreeWidgetItem *row = found->row;
        found->isBeingRead = false;
        found->isRead = true;
        found->stamp = content.stamp;
        if (isGone(row) == content.isReadable)
            row->setData(0, goneRole, !content.isReadable);
        if (content.isReadable) {
            showEntries(row, content.entries);
        } else {
            // What was unfolded is remembered, for when it is back.
            for (int place = 0; place < row->childCount(); ++place)
                forget(row->child(place), false);
            qDeleteAll(row->takeChildren());
        }
        if (m_unfoldsAll)
            unfoldUnder(row);
        goOn();
    }
    if (m_beingRead == 0)
        m_unfoldsAll = false;
}

QTreeWidgetItem *FolderTree::makeRow(const QString &folder, const FolderContent::Entry &entry)
{
    const Kind kind = !entry.isFolder ? Kind::File : entry.isLink ? Kind::LinkedFolder : Kind::Folder;
    auto *row = new Row(entry.name, kind);
    if (kind != Kind::File) {
        row->setChildIndicatorPolicy(canUnfold(row) ? QTreeWidgetItem::ShowIndicator : QTreeWidgetItem::DontShowIndicator);
        m_folders.insert(within(folder, entry.name), {.row = row, .stamp = {}});
    }
    return row;
}

void FolderTree::removeRows(QTreeWidgetItem *row, const std::vector<int> &places)
{
    for (const int place : places)
        forget(row->child(place), true);
    if (static_cast<int>(places.size()) == row->childCount()) {
        qDeleteAll(row->takeChildren());
        return;
    }
    for (auto place = places.rbegin(); place != places.rend(); ++place)
        delete row->takeChild(*place);
}

void FolderTree::showEntries(QTreeWidgetItem *row, const std::vector<FolderContent::Entry> &entries)
{
    const QString folder = pathOf(row);
    const auto kindOfEntry = [](const FolderContent::Entry &entry) { return !entry.isFolder ? Kind::File : entry.isLink ? Kind::LinkedFolder : Kind::Folder; };
    // Rows that stay keep their place, their choice and what is unfolded.
    QHash<QString, Kind> now;
    now.reserve(static_cast<qsizetype>(entries.size()));
    for (const FolderContent::Entry &entry : entries)
        now.insert(entry.name, kindOfEntry(entry));
    std::vector<int> gone;
    for (int place = 0; place < row->childCount(); ++place) {
        const QTreeWidgetItem *child = row->child(place);
        if (const auto found = now.constFind(child->text(0)); found == now.constEnd() || *found != kindOf(child))
            gone.push_back(place);
    }
    removeRows(row, gone);
    QList<QTreeWidgetItem *> unfolded;
    int place = 0;
    for (std::size_t index = 0; index < entries.size();) {
        QList<QTreeWidgetItem *> added;
        const QString next = place < row->childCount() ? row->child(place)->text(0) : QString();
        while (index < entries.size() && (next.isEmpty() || entries[index].name != next)) {
            added += makeRow(folder, entries[index]);
            if (entries[index].isFolder && m_unfolded.contains(within(folder, entries[index].name)) && canUnfold(added.constLast()))
                unfolded += added.constLast();
            ++index;
        }
        row->insertChildren(place, added);
        place += static_cast<int>(added.size()) + 1;
        ++index;  // the row that was there
    }
    for (QTreeWidgetItem *each : std::as_const(unfolded))
        each->setExpanded(true);
}

void FolderTree::forget(const QTreeWidgetItem *row, bool isGone)
{
    if (kindOf(row) == Kind::File)
        return;
    const QString path = pathOf(row);
    if (isGone) {
        m_unfolded.erase(path);
        std::erase_if(m_unfolded, [&path](const QString &each) { return isInside(each, path); });
    }
    m_folders.remove(path);
    for (int place = 0; place < row->childCount(); ++place)
        forget(row->child(place), false);  // of those inside it is forgotten already
}

void FolderTree::unfoldAll()
{
    if (topLevelItemCount() == 0)
        return;
    m_target.clear();
    m_unfoldsAll = true;
    for (int index = 0; index < topLevelItemCount() && m_unfoldsAll; ++index)
        unfoldUnder(topLevelItem(index));
    if (m_beingRead == 0)
        m_unfoldsAll = false;
}

void FolderTree::unfoldUnder(QTreeWidgetItem *row)
{
    if (!m_unfoldsAll || !canUnfold(row) || isGone(row) || isLoop(row))
        return;
    if (!row->isExpanded()) {
        if (m_unfolded.size() >= mostUnfolded) {
            m_unfoldsAll = false;
            emit unfoldingStopped();
            return;
        }
        row->setExpanded(true);
    }
    for (int place = 0; place < row->childCount() && m_unfoldsAll; ++place)
        unfoldUnder(row->child(place));
}

bool FolderTree::isLoop(const QTreeWidgetItem *row) const
{
    const FolderStamp own = m_folders.value(pathOf(row)).stamp;
    if (!own.has_value())
        return false;
    for (const QTreeWidgetItem *above = row->parent(); above != nullptr; above = above->parent()) {
        const FolderStamp stamp = m_folders.value(pathOf(above)).stamp;
        if (stamp.has_value() && stamp->device == own->device && stamp->number == own->number)
            return true;
    }
    return false;
}

void FolderTree::foldAll()
{
    stopAll();
    m_unfolded.clear();
    collapseAll();
    m_keeps.start(0);
}

void FolderTree::locate(const QString &path)
{
    m_unfoldsAll = false;
    m_target = QDir::cleanPath(path);
    m_isReadAgain = false;
    goOn();
}

void FolderTree::goOn()
{
    const QString root = m_target.isEmpty() ? QString() : rootOf(m_target);
    if (root.isEmpty())
        return;
    QTreeWidgetItem *row = m_folders.value(root).row;
    QString path = root;
    for (const QString &name : m_target.mid(root.size()).split(u'/', Qt::SkipEmptyParts)) {
        if (!canUnfold(row))
            break;
        row->setExpanded(true);
        if (const Folder folder = m_folders.value(path); !folder.isRead || folder.isBeingRead) {
            read(path);
            return;  // its content calls this again
        }
        QTreeWidgetItem *child = nullptr;
        for (int place = 0; place < row->childCount() && child == nullptr; ++place) {
            if (row->child(place)->text(0) == name)
                child = row->child(place);
        }
        if (child == nullptr) {
            // It can be new.
            if (!std::exchange(m_isReadAgain, true)) {
                read(path);
                return;
            }
            break;
        }
        row = child;
        path = within(path, name);
    }
    m_target.clear();
    setCurrentItem(row);
    scrollToItem(row, PositionAtCenter);
}

void FolderTree::collectOpen(const QTreeWidgetItem *row, QStringList &paths) const
{
    if (!row->isExpanded())
        return;
    paths += pathOf(row);
    for (int place = 0; place < row->childCount() && kindOf(row->child(place)) != Kind::File; ++place)
        collectOpen(row->child(place), paths);
}

void FolderTree::look()
{
    if (!isVisible())
        return;
    for (int index = 0; index < topLevelItemCount(); ++index) {
        const QTreeWidgetItem *row = topLevelItem(index);
        const QString root = pathOf(row);
        if (m_lookedAt.contains(root))
            continue;
        m_lookedAt.insert(root);
        QStringList paths;
        collectOpen(row, paths);
        if (paths.isEmpty())
            paths += root;
        m_reader.look(root, paths);
    }
}

void FolderTree::takeStamps(const QString &root, const FolderReader::Stamps &stamps)
{
    m_lookedAt.remove(root);
    for (const auto &[path, stamp] : stamps) {
        const auto found = m_folders.constFind(path);
        if (found == m_folders.constEnd())
            continue;
        QTreeWidgetItem *row = found->row;
        if (row->isExpanded()) {
            if (!found->isRead || found->stamp != stamp)
                read(path);
        } else if (kindOf(row) == Kind::Root && isGone(row) == stamp.has_value()) {
            row->setData(0, goneRole, !stamp.has_value());
        }
    }
}

void FolderTree::showEvent(QShowEvent *event)
{
    QTreeWidget::showEvent(event);
    for (int index = 0; index < topLevelItemCount(); ++index) {
        if (m_unfolded.contains(pathOf(topLevelItem(index))))
            topLevelItem(index)->setExpanded(true);
    }
    look();
    m_looks.start();
}

void FolderTree::hideEvent(QHideEvent *event)
{
    m_looks.stop();
    QTreeWidget::hideEvent(event);
}

void FolderTree::resizeEvent(QResizeEvent *event)
{
    // Short names too have rows as wide as the panel.
    header()->setMinimumSectionSize(viewport()->width());
    QTreeWidget::resizeEvent(event);
}

void FolderTree::changeEvent(QEvent *event)
{
    QTreeWidget::changeEvent(event);
    if (event->type() == QEvent::PaletteChange)
        showIcons();  // light and dark have their own
}

void FolderTree::showIcons()
{
    setProperty("folder-icon", toolbarIcon(QStringLiteral("folder")));
    setProperty("file-icon", toolbarIcon(QStringLiteral("file")));
    viewport()->update();
}

void FolderTree::mousePressEvent(QMouseEvent *event)
{
    m_target.clear();  // who clicks somewhere else isn't taken away from there
    QTreeWidget::mousePressEvent(event);
}

void FolderTree::contextMenuEvent(QContextMenuEvent *event)
{
    const bool isByKey = event->reason() == QContextMenuEvent::Keyboard;
    QTreeWidgetItem *row = isByKey ? currentItem() : itemAt(event->pos());
    emit menuAsked(row, isByKey && row != nullptr ? viewport()->mapToGlobal(visualItemRect(row).bottomLeft()) : event->globalPos());
}

void FolderTree::keyPressEvent(QKeyEvent *event)
{
    QTreeWidgetItem *row = currentItem();
    switch (event->key()) {
    case Qt::Key_Return:
    case Qt::Key_Enter:
        if (row == nullptr)
            return;
        if (kindOf(row) == Kind::File)
            emit fileChosen(pathOf(row));
        else if (canUnfold(row))
            row->setExpanded(!row->isExpanded());
        return;
    case Qt::Key_Delete:
        removeRoot(row);
        return;
    case Qt::Key_Escape:
        emit left();
        return;
    default:
        m_target.clear();
        QTreeWidget::keyPressEvent(event);
    }
}

void FolderTree::keep()
{
    if (m_settings == nullptr)
        return;
    m_settings->setValue(rootsKey, roots());
    m_settings->setValue(unfoldedKey, QStringList(m_unfolded.begin(), m_unfolded.end()));
}

} // namespace chrono_text
