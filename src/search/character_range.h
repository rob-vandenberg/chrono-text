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

#include "search/text_search.h"

#include <optional>

// --- Version ------------------------------------------------------------
// character_range.h 0.2.69

// --- Version history ----------------------------------------------------
// v0.2.69: Initial release

namespace chrono_text {

// Characters by their number, from `first` to `last`.
struct CharacterRange {
    char32_t first = 0;
    char32_t last = 0;
    bool holds(char32_t character) const { return character >= first && character <= last; }
};

// The next character of the range behind the selection, or before it. A line ending of two characters counts as one:
// it is found with the number of either. `isAround` when it came from the other side.
std::optional<text_search::Range> findCharacter(ScintillaEditBase *area, const CharacterRange &range, bool isBackward, bool wrapsAround, bool &isAround);

} // namespace chrono_text
