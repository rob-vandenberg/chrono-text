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

#include <vector>

// --- Version ------------------------------------------------------------
// block_places.h 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Initial release

namespace chrono_text {

// Where a block of lines that only one text has can stand at more than one place, chooses the best of them.
namespace block_places {

struct Line {
    int number = 0;  // equal lines have the same
    int indent = 0;
    bool isEmpty = false;
};

// `partners` has for every line of a text the line of the other one that is equal, or -1; `others` the same for the other text. Both are changed.
void choose(const std::vector<Line> &lines, std::vector<int> &partners, std::vector<int> &others);

} // namespace block_places

} // namespace chrono_text
