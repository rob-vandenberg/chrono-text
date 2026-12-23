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

#include <QString>

#include <optional>

class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// character_pair.h 1.2.162

// --- Version history ----------------------------------------------------
// v1.2.162: Comment: the window is called Preferences
// v0.2.77: Initial release

namespace chrono_text {

// The two characters of Preferences › Editing › Typing and selecting, Select between two characters.
struct CharacterPair {
    QString opening;
    QString closing;
    bool crossesLines = false;
};

// What stands between the two around this place, without them; pairs inside are skipped. The same character twice, such as a quote: the nearest at both
// sides on the line. Nothing when there is no pair.
std::optional<text_search::Range> betweenCharacters(ScintillaEditBase *area, const CharacterPair &pair, text_search::Position place);

} // namespace chrono_text
