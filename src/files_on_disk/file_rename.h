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

// --- Version ------------------------------------------------------------
// file_rename.h 0.2.89

// --- Version history ----------------------------------------------------
// v0.2.89: Initial release

namespace chrono_text {

enum class RenameResult { Done, Exists, Gone, Failed };

// Gives a file another name. A file that has that name already is never replaced, also not one that appears at the same moment.
RenameResult renameFile(const QString &from, const QString &to);

// Whether something has this name already, for renaming `from`. On a disk that takes capitals for small letters, a file isn't in its own way.
bool isNameTaken(const QString &from, const QString &to);

} // namespace chrono_text
