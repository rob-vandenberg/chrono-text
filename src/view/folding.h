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
// folding.h 1.2.162

// --- Version history ----------------------------------------------------
// v1.2.162: Comment: the window is called Preferences
// v0.2.80: Initial release

namespace chrono_text {

// The parts of a text that can be folded. What these do is no change of the text.
namespace folding {

using Line = std::ptrdiff_t;

enum class Action { Fold, Unfold };

// Whether the language of the text has parts that can be folded.
bool canFold(const ScintillaEditBase *area);
void setCanFold(ScintillaEditBase *area, bool canFold);
// `isSwitch`: what is done already is undone, as Preferences › Editing › Fold commands says.
void all(ScintillaEditBase *area, Action action, bool isSwitch);
// The part around the caret.
void current(ScintillaEditBase *area, Action action, bool isSwitch);
// Every part at this depth, from 1.
void level(ScintillaEditBase *area, int depth, Action action, bool isSwitch);

// The first lines of the folded parts.
std::vector<Line> foldedLines(ScintillaEditBase *area);
void foldLines(ScintillaEditBase *area, const std::vector<Line> &lines);

} // namespace folding

} // namespace chrono_text
