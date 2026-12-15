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

#include <vector>

class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// column_editing.h 0.1.43

// --- Version history ----------------------------------------------------
// v0.1.43: A column can also stay one caret on the moving keys
// v0.0.24: Initial release

namespace chrono_text::column_editing {

// Column selections with Alt and the mouse (also switching to one during a drag), virtual space in them only,
// several carets with Ctrl + click, typing and pasting at every caret; a column turns into one caret per row on the
// moving keys, Enter and Backspace, and Escape leaves one caret.
void setUp(ScintillaEditBase *textArea);

// Whether the moving keys, Enter and Backspace turn a column into carets (as from the start), or leave it to Scintilla.
void setBecomesCarets(ScintillaEditBase *textArea, bool becomesCarets);

// A column selection becomes one selection per row, each keeping its own part; nothing else changes.
void splitIntoCarets(ScintillaEditBase *textArea);

// Replaces what each selection holds with its text, top to bottom, as one undo step. A selection in virtual space
// gets spaces up to its column first. Afterwards each selection holds its inserted text when `selectInserted`, or
// is a caret after it.
void replaceEachSelection(ScintillaEditBase *textArea, const std::vector<QByteArray> &texts, bool selectInserted);

// Edit › Delete: with several carets, the character after each, and at a line end the whole line ending (CR LF
// too), as one undo step; otherwise Scintilla's delete.
void deleteForward(ScintillaEditBase *textArea);

// Edit › Paste: with several selections and as many clipboard lines, one line at each; otherwise Scintilla's paste.
void paste(ScintillaEditBase *textArea);

} // namespace chrono_text::column_editing
