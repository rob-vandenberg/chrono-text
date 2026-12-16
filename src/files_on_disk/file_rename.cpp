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

#include <QDir>
#include <QFile>
#include <QFileInfo>

#include <cerrno>
#include <cstdio>

#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

// --- Version ------------------------------------------------------------
// file_rename.cpp 0.2.89

// --- Version history ----------------------------------------------------
// v0.2.89: Initial release

namespace chrono_text {

namespace {

// The same file under a name that differs only in its capitals, on a disk that makes no difference between them.
bool isOnlyOtherCapitals(const QString &from, const QString &to)
{
    if (from == to || from.compare(to, Qt::CaseInsensitive) != 0)
        return false;
    struct stat one{};
    struct stat other{};
    if (::lstat(QFile::encodeName(from).constData(), &one) != 0 || ::lstat(QFile::encodeName(to).constData(), &other) != 0 || one.st_dev != other.st_dev
        || one.st_ino != other.st_ino)
        return false;
    // Two names of one file look the same; then the folder has both.
    const QFileInfo wanted(to);
    return !wanted.dir().entryList(QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot).contains(wanted.fileName());
}

RenameResult failed()
{
    return errno == EEXIST ? RenameResult::Exists : errno == ENOENT ? RenameResult::Gone : RenameResult::Failed;
}

} // namespace

bool isNameTaken(const QString &from, const QString &to)
{
    struct stat found{};
    return ::lstat(QFile::encodeName(to).constData(), &found) == 0 && !isOnlyOtherCapitals(from, to);  // a link to nothing is there too
}

RenameResult renameFile(const QString &from, const QString &to)
{
    const QByteArray old = QFile::encodeName(from);
    const QByteArray wanted = QFile::encodeName(to);
    if (isOnlyOtherCapitals(from, to))
        return ::rename(old.constData(), wanted.constData()) == 0 ? RenameResult::Done : failed();
    // The disk itself refuses when the name is taken: between a check of ours and the renaming a file could appear.
    if (::renameat2(AT_FDCWD, old.constData(), AT_FDCWD, wanted.constData(), RENAME_NOREPLACE) == 0)
        return RenameResult::Done;
    if (errno != EINVAL && errno != ENOSYS && errno != ENOTSUP)
        return failed();
    // Some network disks can't do that. An empty file that only gets made when there is none takes the name, and is then replaced by ours.
    struct stat source{};
    if (::lstat(old.constData(), &source) != 0)
        return failed();
    constexpr mode_t onlyOwner = 0600;
    const int holder = ::open(wanted.constData(), O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, onlyOwner);
    if (holder < 0)
        return failed();
    ::close(holder);
    if (::rename(old.constData(), wanted.constData()) == 0)
        return RenameResult::Done;
    const RenameResult result = failed();
    ::unlink(wanted.constData());  // the empty one
    return result;
}

} // namespace chrono_text
