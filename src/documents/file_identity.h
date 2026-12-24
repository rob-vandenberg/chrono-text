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

#pragma once

#include <QString>


#include <optional>

class QFileDevice;

// --- Version ------------------------------------------------------------
// file_identity.h 1.2.172

// --- Version history ----------------------------------------------------
// v1.2.172: Numbers of Qt instead of those of Linux; isFolder and isFile
// v0.2.74: Initial release

namespace chrono_text {

// Which file this is and when it was changed last: another one means that somebody wrote it.
struct FileIdentity {
    quint64 device = 0;
    quint64 number = 0;
    qint64 size = 0;
    qint64 changedSeconds = 0;  // its text or its permissions
    qint64 changedNanoseconds = 0;
    quint32 owner = 0;
    quint32 group = 0;
    quint32 mode = 0;  // as the system has it: on Windows the attributes, without an owner and a group
    bool operator==(const FileIdentity &) const = default;

    bool isFolder() const;
    bool isFile() const;
    static std::optional<FileIdentity> of(const QString &path);
    static std::optional<FileIdentity> of(const QFileDevice &openFile);
};

} // namespace chrono_text
