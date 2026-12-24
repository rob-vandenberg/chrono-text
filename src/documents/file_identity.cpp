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

#include <QFile>

#include <sys/stat.h>

// --- Version ------------------------------------------------------------
// file_identity.cpp 1.2.172

// --- Version history ----------------------------------------------------
// v1.2.172: isFolder and isFile
// v0.2.74: Initial release

namespace chrono_text {

namespace {

FileIdentity identityFrom(const struct stat &found)
{
    return {.device = found.st_dev,
            .number = found.st_ino,
            .size = found.st_size,
            .changedSeconds = found.st_ctim.tv_sec,  // unlike the time of the last change of the text, no program can set it back
            .changedNanoseconds = found.st_ctim.tv_nsec,
            .owner = found.st_uid,
            .group = found.st_gid,
            .mode = found.st_mode};
}

} // namespace

bool FileIdentity::isFolder() const
{
    return S_ISDIR(mode);
}

bool FileIdentity::isFile() const
{
    return S_ISREG(mode);
}

std::optional<FileIdentity> FileIdentity::of(const QString &path)
{
    struct stat found{};
    if (stat(QFile::encodeName(path).constData(), &found) != 0)
        return std::nullopt;
    return identityFrom(found);
}

std::optional<FileIdentity> FileIdentity::of(const QFileDevice &openFile)
{
    struct stat found{};
    if (fstat(openFile.handle(), &found) != 0)
        return std::nullopt;
    return identityFrom(found);
}

} // namespace chrono_text
