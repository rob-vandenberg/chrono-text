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
// whole_line.h 0.1.43

// --- Version history ----------------------------------------------------
// v0.1.43: Initial release

namespace chrono_text {

// Copy and Cut that take the line of the caret when nothing is selected, and a Paste that puts such a line back as a
// line of its own.
namespace whole_line {

void copy(ScintillaEditBase *textArea);
void cut(ScintillaEditBase *textArea);
// Puts a line copied as a whole above the line of the caret. False, and nothing done, when the clipboard holds
// something else or the text area has a selection or several carets.
bool paste(ScintillaEditBase *textArea);

} // namespace whole_line

} // namespace chrono_text
