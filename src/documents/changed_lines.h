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

#include <functional>

class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// changed_lines.h 0.2.125

// --- Version history ----------------------------------------------------
// v0.2.125: goToNext and goToPrevious tell whether they found one
// v0.2.92: Text that comes from the file
// v0.2.70: Initial release

namespace chrono_text {

// The lines that changed since the file was opened. The text area keeps them together with what Undo can bring back.
namespace changed_lines {

// Begins anew: what Undo could bring back is gone. The state of unsaved changes is the document's.
void restart(ScintillaEditBase *area);
// Runs a change of the text that comes from the file itself, and begins anew: Undo doesn't keep a copy of that text.
void takeFromFile(ScintillaEditBase *area, const std::function<void()> &change);
// How they show in the text; they are kept in any case.
void showInText(ScintillaEditBase *area, bool isShown);
// The next or previous block of lines that changed, and on from the other side. False when there is none.
bool goToNext(ScintillaEditBase *area);
bool goToPrevious(ScintillaEditBase *area);
bool hasAny(ScintillaEditBase *area);

} // namespace changed_lines

} // namespace chrono_text
