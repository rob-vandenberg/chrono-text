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

#include <QByteArray>

#include <vector>

class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// text_replace.h 0.1.49

// --- Version history ----------------------------------------------------
// v0.1.49: Initial release

namespace chrono_text {

// Replacing in a text area.
namespace text_replace {

struct Outcome {
    qint64 replaced = 0;
    bool isTooLarge = false;  // the text would not fit any more: nothing was changed
};

// Puts `replacement` in the place of one match.
void replaceOne(ScintillaEditBase *area, const text_search::Range &match, const QByteArray &replacement);

// Replaces every match in the ranges, which go from the top down, as one step for Undo. What was put in is never searched.
// The selections cover the same text as before, with its new length, and the same text stays in view.
Outcome replaceAll(ScintillaEditBase *area, const text_search::Query &query, const QByteArray &replacement,
                   const std::vector<text_search::Range> &ranges);

} // namespace text_replace

} // namespace chrono_text
