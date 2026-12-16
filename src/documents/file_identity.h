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

#include <sys/types.h>

#include <optional>

class QFileDevice;

// --- Version ------------------------------------------------------------
// file_identity.h 0.2.74

// --- Version history ----------------------------------------------------
// v0.2.74: Initial release

namespace chrono_text {

// Which file this is and when it was changed last: another one means that somebody wrote it.
struct FileIdentity {
    dev_t device = 0;
    ino_t number = 0;
    off_t size = 0;
    qint64 changedSeconds = 0;  // its text or its permissions
    qint64 changedNanoseconds = 0;
    uid_t owner = 0;
    gid_t group = 0;
    mode_t mode = 0;
    bool operator==(const FileIdentity &) const = default;

    static std::optional<FileIdentity> of(const QString &path);
    static std::optional<FileIdentity> of(const QFileDevice &openFile);
};

} // namespace chrono_text
