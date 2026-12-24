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

#include "documents/old_version.h"

#include "documents/file_attributes.h"
#include "documents/file_settings.h"

#include <QDir>
#include <QFileInfo>
#include <QSaveFile>

// --- Version ------------------------------------------------------------
// old_version.cpp 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: A name that no file can have, in one place
// v0.2.92: Initial release

namespace chrono_text {

namespace {

bool copy(const QString &from, const QString &to)
{
    QFile old(from);
    QSaveFile kept(to);  // a copy that is there goes only when this one is complete
    if (!old.open(QIODevice::ReadOnly) || !kept.open(QIODevice::WriteOnly))
        return false;
    // A drive that doesn't know them still keeps the text.
    static_cast<void>(file_attributes::take(kept, from));
    constexpr qint64 pieceSize = 1 << 22;
    while (!old.atEnd()) {
        const QByteArray piece = old.read(pieceSize);
        if (piece.isEmpty() || kept.write(piece) != piece.size()) {
            kept.cancelWriting();
            return false;
        }
    }
    const QFileInfo info(from);
    if (old.error() != QFileDevice::NoError || !kept.flush()) {
        kept.cancelWriting();
        return false;
    }
    for (const auto which : {QFileDevice::FileAccessTime, QFileDevice::FileModificationTime})
        kept.setFileTime(info.fileTime(which), which);
    return kept.commit();
}

} // namespace

OldVersionRules oldVersionRules(const FileSettings &settings)
{
    OldVersionRules rules;
    rules.kind = settings.oldVersion;
    if (settings.hasOldVersionFolder)
        rules.folder = settings.oldVersionFolder.trimmed();
    if (rules.folder == QLatin1String("~") || QDir::fromNativeSeparators(rules.folder).startsWith(QLatin1String("~/")))
        rules.folder.replace(0, 1, QDir::homePath());
    constexpr qint64 megabyte = 1024 * 1024;
    if (settings.limitsLargeFiles)
        rules.smallerThan = settings.largeFrom * megabyte;
    return rules;
}

QString keepOldVersion(const QString &path, const OldVersionRules &rules, const QDateTime &now)
{
    const QFileInfo file(path);
    if (rules.kind == OldVersionRules::Kind::None || !file.isFile() || (rules.smallerThan > 0 && file.size() >= rules.smallerThan))
        return {};
    const bool hasDate = rules.kind == OldVersionRules::Kind::WithDate;
    const QString beside = hasDate ? file.absoluteDir().filePath(QStringLiteral("chrono-text-backup")) : file.absolutePath();
    const QString folder = rules.folder.isEmpty() ? beside : QDir::cleanPath(file.absoluteDir().absoluteFilePath(rules.folder));
    const QString name = file.fileName() + (hasDate ? now.toString(QStringLiteral("'.'yyyy-MM-dd'_'HHmmss")) : QString()) + QStringLiteral(".bak");
    if (!QDir().mkpath(folder) || !copy(path, QDir(folder).filePath(name)))
        return folder;
    return {};
}

} // namespace chrono_text
