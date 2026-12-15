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

// --- Version ------------------------------------------------------------
// document_file.h 0.0.11

// --- Version history ----------------------------------------------------
// v0.0.11: Initial release

namespace chrono_text {

// Reads a whole file; false when it cannot be read.
bool readWholeFile(const QString &path, QByteArray &bytes);

enum class WriteResult { Written, DiskFull, Failed };

// Writes a whole file. The old content stays as it was when the writing fails, where the folder allows a new file
// beside it; otherwise the file is written in place.
WriteResult writeWholeFile(const QString &path, const QByteArray &bytes);

} // namespace chrono_text
