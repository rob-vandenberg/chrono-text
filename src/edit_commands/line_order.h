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
#include <optional>

class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// line_order.h 0.2.75

// --- Version history ----------------------------------------------------
// v0.2.75: Initial release

namespace chrono_text {

// Edit › Line Operations: the order of the lines. Equal lines keep theirs.
namespace line_order {

enum class By {
    Character,
    CharacterIgnoringCase,
    Locale,        // as the language of the desktop orders letters
    Integers,      // numbers inside the text count as numbers
    DecimalComma,  // the number each line starts with
    DecimalDot,
    Length,
};

// The lines, or by what stands in a selected block of columns. Gives the number of a line that has no number where it needs one: then nothing was
// sorted.
std::optional<std::ptrdiff_t> sort(ScintillaEditBase *area, By by, bool isDescending);
void reverse(ScintillaEditBase *area);
void randomize(ScintillaEditBase *area);

} // namespace line_order

} // namespace chrono_text
