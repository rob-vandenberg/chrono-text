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

#include "files_on_disk/file_rename.h"

#include "documents/file_identity.h"

#include <QDir>

#include <windows.h>

// --- Version ------------------------------------------------------------
// file_rename_windows.cpp 1.2.172

// --- Version history ----------------------------------------------------
// v1.2.172: Initial release: Windows

namespace chrono_text {

namespace {

QString native(const QString &path)
{
    return QDir::toNativeSeparators(path);
}

const wchar_t *wide(const QString &path)
{
    return reinterpret_cast<const wchar_t *>(path.utf16());
}

// The same file under a name that differs only in its capitals.
bool isOnlyOtherCapitals(const QString &from, const QString &to)
{
    if (from == to || from.compare(to, Qt::CaseInsensitive) != 0)
        return false;
    const std::optional<FileIdentity> one = FileIdentity::of(from);
    const std::optional<FileIdentity> other = FileIdentity::of(to);
    return one.has_value() && other.has_value() && one->device == other->device && one->number == other->number;
}

} // namespace

bool isNameTaken(const QString &from, const QString &to)
{
    return GetFileAttributesW(wide(native(to))) != INVALID_FILE_ATTRIBUTES && !isOnlyOtherCapitals(from, to);
}

RenameResult renameFile(const QString &from, const QString &to)
{
    // Without the flag to replace: the system itself refuses when the name is taken.
    if (MoveFileExW(wide(native(from)), wide(native(to)), 0) != 0)
        return RenameResult::Done;
    switch (GetLastError()) {
    case ERROR_ALREADY_EXISTS:
    case ERROR_FILE_EXISTS:
        return RenameResult::Exists;
    case ERROR_FILE_NOT_FOUND:
    case ERROR_PATH_NOT_FOUND:
        return RenameResult::Gone;
    default:
        return RenameResult::Failed;
    }
}

} // namespace chrono_text
