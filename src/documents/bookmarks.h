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

#include <cstddef>

#include <vector>

class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// bookmarks.h 0.2.70

// --- Version history ----------------------------------------------------
// v0.2.70: Initial release

namespace chrono_text {

// The bookmarks of a text area: marks on its lines, which move along with them. The commands that change the text are one
// step for Undo each, and do nothing in a text that may not be changed.
namespace bookmarks {

using Line = std::ptrdiff_t;

constexpr int marker = 20;

// The lines with one, from the top down.
std::vector<Line> lines(ScintillaEditBase *area);
// These lines get one; those that the text doesn't have are left out.
void add(ScintillaEditBase *area, const std::vector<Line> &lines);
void clear(ScintillaEditBase *area);

void toggleAt(ScintillaEditBase *area, Line line);
// The line of the caret, or every line of the selections.
void toggle(ScintillaEditBase *area);
void invert(ScintillaEditBase *area);
// To the start of the next or previous line with a bookmark, and on from the other side.
void goToNext(ScintillaEditBase *area);
void goToPrevious(ScintillaEditBase *area);

// The whole lines, with their line endings. Without a bookmark the clipboard stays as it was.
void copyLines(ScintillaEditBase *area);
void cutLines(ScintillaEditBase *area);
void removeLines(ScintillaEditBase *area);
// Without any bookmark this would empty the text: then nothing happens.
void removeOtherLines(ScintillaEditBase *area);
// Each line with a bookmark becomes the text of the clipboard; its own line ending stays.
void replaceLines(ScintillaEditBase *area);

} // namespace bookmarks

} // namespace chrono_text
