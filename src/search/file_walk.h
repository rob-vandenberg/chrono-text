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

#include "search/file_filters.h"

#include <QString>

#include <atomic>
#include <functional>
#include <vector>

// --- Version ------------------------------------------------------------
// file_walk.h 0.2.73

// --- Version history ----------------------------------------------------
// v0.2.73: Initial release

namespace chrono_text {

// Where files are looked for.
struct FilesIn {
    QString folder;
    FileFilters filters;
    bool isInSubFolders = true;
    bool isInHiddenFolders = false;  // those whose name starts with a dot
};

struct WalkedFiles {
    std::vector<QString> files;  // of a folder first its own, then those of the folders in it
    int skipped = 0;             // folders that may not be read
};

// Finds the files. A folder that can be reached in more ways, through links, is searched once. `report` hears of every folder.
WalkedFiles walkFiles(const FilesIn &where, const std::atomic_bool &isUnwanted, const std::function<void(const QString &)> &report);

} // namespace chrono_text
