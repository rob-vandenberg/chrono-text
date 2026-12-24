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

#include "files_on_disk/windows_path.h"

#include <QDir>
#include <QFileInfo>

// --- Version ------------------------------------------------------------
// windows_path.cpp 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: Initial release: Windows

namespace chrono_text {

std::wstring windowsPath(const QString &path)
{
    QString native = QDir::toNativeSeparators(path);
    constexpr qsizetype longest = 240;  // less than MAX_PATH, because a folder may only have 248
    if (native.size() > longest && !native.startsWith(QLatin1String("\\\\?\\"))) {
        // Behind the sign Windows takes a path to the letter, without "." and "..".
        native = QDir::toNativeSeparators(QDir::cleanPath(QFileInfo(path).absoluteFilePath()));
        native = native.startsWith(QLatin1String("\\\\")) ? QStringLiteral("\\\\?\\UNC\\") + native.mid(2) : QStringLiteral("\\\\?\\") + native;
    }
    return native.toStdWString();
}

} // namespace chrono_text
