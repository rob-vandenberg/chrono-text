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
#include <QStringList>

// --- Version ------------------------------------------------------------
// path_finder.h 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: Paths with both separators
// v0.2.79: Initial release

namespace chrono_text {

struct FoundPaths {
    qsizetype typed = 0;  // how many characters before the caret belong to the name
    QStringList names;    // folders with "/" behind them
};

// The files and folders that the path at the end of this text can become: from `folder` when it is no full path, with ~ and variables such as $HOME. A path
// with blanks is known when its folder exists.
// What ends the name of a folder: "/", and "\\" too on Windows.
bool isSeparator(QChar sign);

FoundPaths pathsFor(const QString &before, const QString &folder);

} // namespace chrono_text
