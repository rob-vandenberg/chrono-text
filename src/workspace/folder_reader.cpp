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

#include "workspace/folder_reader.h"

#include <QCollator>
#include <QDateTime>
#include <QDirIterator>
#include <QFileInfo>
#include <QMutex>
#include <QThreadPool>


#include <algorithm>

// --- Version ------------------------------------------------------------
// folder_reader.cpp 1.2.172

// --- Version history ----------------------------------------------------
// v1.2.172: Asks FileIdentity whether it is a folder
// v0.2.85: Initial release

namespace chrono_text {

struct FolderReader::Link {
    QMutex mutex;
    FolderReader *reader = nullptr;
};

namespace {

// Never destroyed: a network that doesn't answer would stop the program from ending.
QThreadPool &readers()
{
    static QThreadPool *pool = [] {
        constexpr int atOnce = 8;  // a disk that doesn't answer keeps one or a few of them
        auto *made = new QThreadPool;
        made->setMaxThreadCount(atOnce);
        return made;
    }();
    return *pool;
}

FolderStamp stampOf(const QString &folder)
{
    FolderStamp stamp = FileIdentity::of(folder);
    if (!stamp.has_value() || !stamp->isFolder())
        return std::nullopt;
    // The time of a change can be coarse: after one of just now another can follow with the same time. Such a stamp is like no other,
    // so the folder is read once more.
    constexpr qint64 coarse = 2;  // seconds, the worst there is
    const qint64 ago = QDateTime::currentSecsSinceEpoch() - stamp->changedSeconds;
    if (ago >= 0 && ago <= coarse)
        stamp->changedNanoseconds = -1 - QDateTime::currentMSecsSinceEpoch();
    return stamp;
}

void sort(std::vector<FolderContent::Entry> &entries)
{
    QCollator order;
    order.setCaseSensitivity(Qt::CaseInsensitive);
    order.setNumericMode(true);  // 2 before 10
    std::sort(entries.begin(), entries.end(), [&](const FolderContent::Entry &one, const FolderContent::Entry &other) {
        if (one.isFolder != other.isFolder)
            return one.isFolder;
        const int compared = order.compare(one.name, other.name);
        return compared != 0 ? compared < 0 : one.name < other.name;
    });
}

FolderContent contentOf(const QString &folder)
{
    FolderContent content;
    content.stamp = stampOf(folder);  // before the reading: what changes meanwhile is seen at the next look
    content.isReadable = content.stamp.has_value() && QFileInfo(folder).isReadable() && QFileInfo(folder).isExecutable();
    if (!content.isReadable)
        return content;
    QDirIterator found(folder, QDir::AllDirs | QDir::Files | QDir::Hidden | QDir::NoDotAndDotDot);
    while (found.hasNext()) {
        found.next();
        const QFileInfo info = found.fileInfo();
        content.entries.push_back({info.fileName(), info.isDir(), info.isSymLink()});
    }
    sort(content.entries);
    return content;
}

} // namespace

FolderReader::FolderReader(QObject *parent)
    : QObject(parent)
    , m_link(std::make_shared<Link>())
{
    m_link->reader = this;
}

FolderReader::~FolderReader()
{
    const QMutexLocker locker(&m_link->mutex);
    m_link->reader = nullptr;
}

void FolderReader::read(const QString &folder)
{
    readers().start([link = m_link, folder] {
        FolderContent content = contentOf(folder);
        const QMutexLocker locker(&link->mutex);
        if (FolderReader *reader = link->reader; reader != nullptr)
            QMetaObject::invokeMethod(reader, [reader, folder, content = std::move(content)] { emit reader->contentRead(folder, content); }, Qt::QueuedConnection);
    });
}

void FolderReader::look(const QString &name, const QStringList &folders)
{
    readers().start([link = m_link, name, folders] {
        Stamps stamps;
        for (const QString &folder : folders)
            stamps.emplace_back(folder, stampOf(folder));
        const QMutexLocker locker(&link->mutex);
        if (FolderReader *reader = link->reader; reader != nullptr)
            QMetaObject::invokeMethod(reader, [reader, name, stamps = std::move(stamps)] { emit reader->looked(name, stamps); }, Qt::QueuedConnection);
    });
}

} // namespace chrono_text
