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

#include <QDateTime>
#include <QString>

// --- Version ------------------------------------------------------------
// old_version.h 1.2.162

// --- Version history ----------------------------------------------------
// v1.2.162: Comment: the window is called Preferences
// v0.2.92: Initial release

namespace chrono_text {

struct FileSettings;

// The old version of a file, which is kept when the file is saved (Preferences › Files › Backup).
struct OldVersionRules {
    enum class Kind { None, Simple, WithDate };
    Kind kind = Kind::None;
    QString folder;         // empty: beside the file; a name without a path is a folder there
    qint64 smallerThan = 0;  // a large file isn't kept; 0: every file is
};

OldVersionRules oldVersionRules(const FileSettings &settings);

// Copies the file as it stands on disk now, with its dates and permissions. Gives the folder where that failed; empty when the copy is there, or
// when there is nothing to keep. It can run in any thread.
QString keepOldVersion(const QString &path, const OldVersionRules &rules, const QDateTime &now);

} // namespace chrono_text
