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

class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// line_operations.h 0.2.75

// --- Version history ----------------------------------------------------
// v0.2.75: Initial release

namespace chrono_text {

// Edit › Line Operations, but for the order of the lines (line_order.h) and splitting (split_lines.h).
namespace line_operations {

void duplicate(ScintillaEditBase *area);
// `isOnlyNext`: only a line that is the same as the one above it.
void removeDuplicates(ScintillaEditBase *area, bool isOnlyNext);
void removeEmpty(ScintillaEditBase *area, bool isWithBlanks);
void join(ScintillaEditBase *area);
// The lines become one: each line ending between them a space.
void endingsToSpaces(ScintillaEditBase *area, bool isTrimmed);
void move(ScintillaEditBase *area, bool isDown);
void insertEmpty(ScintillaEditBase *area, bool isBelow);

} // namespace line_operations

} // namespace chrono_text
