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

#include "search/file_walk.h"

#include <QDir>
#include <QFileInfo>
#include <QSet>

#include <deque>

// --- Version ------------------------------------------------------------
// file_walk.cpp 0.2.73

// --- Version history ----------------------------------------------------
// v0.2.73: Initial release

namespace chrono_text {

namespace {

// What the system shows there are no files on a disk; some of them never end.
bool isOfSystem(const QString &folder)
{
    return folder == QLatin1String("/proc") || folder == QLatin1String("/sys");
}

} // namespace

WalkedFiles walkFiles(const FilesIn &where, const std::atomic_bool &isUnwanted, const std::function<void(const QString &)> &report)
{
    WalkedFiles walked;
    const QString top = QDir::cleanPath(where.folder);
    const qsizetype topLength = top.endsWith(u'/') ? top.size() : top.size() + 1;
    std::deque<QString> waiting{top};
    std::deque<QString> links;  // last, so that a folder has its own name when it is here too
    QSet<QString> seen;
    while (!isUnwanted && !(waiting.empty() && links.empty())) {
        std::deque<QString> &from = waiting.empty() ? links : waiting;
        const QString folder = from.front();
        from.pop_front();
        const QFileInfo info(folder);
        const QString real = info.canonicalFilePath();
        if (real.isEmpty() || seen.contains(real) || (folder != top && isOfSystem(real)))
            continue;
        seen.insert(real);
        report(folder);
        if (!info.isReadable() || !info.isExecutable()) {
            ++walked.skipped;
            continue;
        }
        std::vector<QString> inside;
        const QFileInfoList entries = QDir(folder).entryInfoList(QDir::Files | QDir::Dirs | QDir::Hidden | QDir::NoDotAndDotDot, QDir::Name | QDir::IgnoreCase);
        for (const QFileInfo &entry : entries) {
            if (isUnwanted)
                break;
            const QString path = entry.filePath();
            if (!entry.isDir()) {
                if (where.filters.takesFile(entry.fileName()))
                    walked.files.push_back(path);
                continue;
            }
            if (!where.isInSubFolders || (!where.isInHiddenFolders && entry.fileName().startsWith(u'.')) || where.filters.leavesOutFolder(path.mid(topLength)))
                continue;
            if (entry.isSymLink())
                links.push_back(path);
            else
                inside.push_back(path);
        }
        waiting.insert(waiting.begin(), inside.begin(), inside.end());
    }
    return walked;
}

} // namespace chrono_text
