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

#include "documents/file_identity.h"

#include "files_on_disk/windows_path.h"

#include <QFile>

#include <windows.h>

// --- Version ------------------------------------------------------------
// file_identity_windows.cpp 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: A file that is open is looked at by its name: nothing stays open
// v1.2.172: Initial release: Windows

namespace chrono_text {

namespace {

std::optional<FileIdentity> identityOf(HANDLE file)
{
    BY_HANDLE_FILE_INFORMATION found{};
    FILE_BASIC_INFO times{};
    if (GetFileInformationByHandle(file, &found) == 0 || GetFileInformationByHandleEx(file, FileBasicInfo, &times, sizeof(times)) == 0)
        return std::nullopt;
    constexpr int half = 32;
    constexpr qint64 perSecond = 10'000'000;     // the system counts in steps of 100 nanoseconds
    constexpr qint64 until1970 = 11'644'473'600;  // seconds, from 1601
    const qint64 changed = times.ChangeTime.QuadPart;  // unlike the time of the last change of the text, no program sets it back by the usual way
    FileIdentity identity;
    identity.device = found.dwVolumeSerialNumber;
    identity.number = (static_cast<quint64>(found.nFileIndexHigh) << half) | found.nFileIndexLow;
    identity.size = static_cast<qint64>((static_cast<quint64>(found.nFileSizeHigh) << half) | found.nFileSizeLow);
    identity.changedSeconds = changed / perSecond - until1970;
    identity.changedNanoseconds = changed % perSecond * 100;
    identity.mode = found.dwFileAttributes;
    return identity;
}

} // namespace

bool FileIdentity::isFolder() const
{
    return (mode & FILE_ATTRIBUTE_DIRECTORY) != 0;
}

bool FileIdentity::isFile() const
{
    return !isFolder();
}

std::optional<FileIdentity> FileIdentity::of(const QString &path)
{
    // Only looked at: whoever has it open may go on writing, renaming or removing it. A folder needs the last flag.
    const HANDLE file = CreateFileW(windowsPath(path).c_str(), FILE_READ_ATTRIBUTES,
                                    FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return std::nullopt;
    const std::optional<FileIdentity> identity = identityOf(file);
    CloseHandle(file);
    return identity;
}

std::optional<FileIdentity> FileIdentity::of(const QFileDevice &openFile)
{
    // By its name: while Qt has a file open, nobody can rename or remove it, and each asked handle() would keep a number of the few there are.
    return of(openFile.fileName());
}

} // namespace chrono_text
