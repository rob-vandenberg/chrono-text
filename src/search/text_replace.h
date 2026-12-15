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
#include <QDeadlineTimer>
#include <QString>

#include <functional>
#include <optional>

#include <vector>

class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// text_replace.h 0.1.50

// --- Version history ----------------------------------------------------
// v0.1.50: Regular expressions
// v0.1.49: Initial release

namespace chrono_text {

class RegularExpression;

// Replacing in a text area.
namespace text_replace {

// Whether the document can keep a text.
using CanHold = std::function<bool(const QByteArray &text)>;

struct Outcome {
    qint64 replaced = 0;
    bool isTooLarge = false;  // the text would not fit any more: nothing was changed
    bool isRefused = false;   // the document can't keep the new text: nothing was changed
};

// Puts `replacement` in the place of one match.
void replaceOne(ScintillaEditBase *area, const text_search::Range &match, const QByteArray &replacement);

// Replaces every match in the ranges, which go from the top down, as one step for Undo. What was put in is never searched.
// The selections cover the same text as before, with its new length, and the same text stays in view.
Outcome replaceAll(ScintillaEditBase *area, const text_search::Query &query, const QByteArray &replacement,
                   const std::vector<text_search::Range> &ranges);

// The same for a regular expression; `codes` is what "Replace with" holds. Every match is found, and its new text made,
// before the first change: whatever goes wrong while searching, the text is still the old one. `^` sees the old lines.
// Throws text_search::TakesTooLong.
Outcome replaceAllMatches(ScintillaEditBase *area, const RegularExpression &expression, const QString &codes,
                          const std::vector<text_search::Range> &ranges, const CanHold &canHold,
                          std::optional<QDeadlineTimer> until = {});  // for all matches together; without one: patienceFor() the text

} // namespace text_replace

} // namespace chrono_text
