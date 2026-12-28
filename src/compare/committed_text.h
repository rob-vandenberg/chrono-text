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

#include <QByteArray>
#include <QString>

#include <optional>

// --- Version ------------------------------------------------------------
// committed_text.h 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Initial release

namespace chrono_text {

// The bytes of a file as they were last committed, read from the files of the repository: nothing is run, nothing is changed, and no server is asked.
namespace committed_text {

// In HEAD of the Git repository the file is in; nothing when there is none, or the file isn't in it.
std::optional<QByteArray> ofGit(const QString &file);
// As the last update or commit left it in the SVN working copy.
std::optional<QByteArray> ofSvn(const QString &file);
// Whether the program can read SVN's list of files at all: Qt's part for that can be missing from an install.
bool canReadSvn();

} // namespace committed_text

} // namespace chrono_text
