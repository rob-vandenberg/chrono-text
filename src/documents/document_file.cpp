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


#include "documents/document_file.h"

#include "documents/file_attributes.h"
#include "documents/replacing_file.h"
#include <QFile>
#include <QFileInfo>
#include <QStorageInfo>

#include <new>

// --- Version ------------------------------------------------------------
// document_file.cpp 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: Saving on Windows keeps the attributes and rights
// v0.2.92: A file that is too large for the memory can't be read
// v0.2.75: A file keeps its access rules and its other attributes
// v0.2.74: Replace in Files
// v0.0.11: Initial release

namespace chrono_text {

bool readWholeFile(const QString &path, QByteArray &bytes)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return false;
    try {
        bytes = file.readAll();
    } catch (const std::bad_alloc &) {
        return false;  // too large for this computer
    }
    return file.error() == QFileDevice::NoError;
}

namespace {

// Whatever the system called a failure, a disk without room for the text is what the user must hear.
bool hasRoomFor(const QString &path, const QByteArray &bytes)
{
    const QStorageInfo storage(QFileInfo(path).absolutePath());
    return !storage.isValid() || storage.bytesAvailable() >= bytes.size() + 1;
}

} // namespace

WriteResult writeWholeFile(const QString &path, const QByteArray &bytes)
{
    ReplacingFile file(path);
    // A folder that takes no new file still lets a writable file in it be saved.
    file.setDirectWriteFallback(true);
    if (file.open(QIODevice::WriteOnly)) {
        // A drive that doesn't know them doesn't keep the text from being saved.
        static_cast<void>(file_attributes::take(file, path));
        if (file.write(bytes) == bytes.size() && file.commit())
            return WriteResult::Written;
    }
    file.cancelWriting();
    return hasRoomFor(path, bytes) ? WriteResult::Failed : WriteResult::DiskFull;
}

ReplaceResult replaceWholeFile(const QString &path, const QByteArray &bytes, const TextFile &before, const std::atomic_bool &isUnwanted)
{
    const QFileInfo info(path);
    if (!info.exists())
        return ReplaceResult::Changed;
    if (!info.isWritable())
        return ReplaceResult::ReadOnly;
    ReplacingFile file(path);  // beside the old one, which it takes the place of when everything is written
    const auto failed = [&] { return hasRoomFor(path, bytes) ? ReplaceResult::Failed : ReplaceResult::DiskFull; };
    if (!file.open(QIODevice::WriteOnly))
        return failed();
    if (!file_attributes::take(file, path)) {
        file.cancelWriting();
        return ReplaceResult::Failed;
    }
    if (file.write(bytes) != bytes.size() || !file.flush()) {
        const ReplaceResult result = failed();
        file.cancelWriting();
        return result;
    }
    if (isUnwanted) {
        file.cancelWriting();
        return ReplaceResult::Unwanted;
    }
    QByteArray now;
    if (!readWholeFile(path, now) || now != before.bytes || FileIdentity::of(path) != before.identity) {
        file.cancelWriting();
        return ReplaceResult::Changed;
    }
    return file.commit() ? ReplaceResult::Written : failed();
}

} // namespace chrono_text
