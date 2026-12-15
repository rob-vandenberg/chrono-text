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

#include "search/search_options.h"

#include <QByteArray>

#include <optional>
#include <vector>

class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// text_search.h 0.1.49

// --- Version history ----------------------------------------------------
// v0.1.49: The text meant by what was typed
// v0.1.45: Initial release

namespace chrono_text {

// Searching in a text area. Nothing here changes the text, its saved state or its undo history.
namespace text_search {

using Position = std::ptrdiff_t;

struct Range {
    Position start = 0;
    Position end = 0;
    bool operator==(const Range &) const = default;
};

// What is searched, as the text area wants it.
struct Query {
    QByteArray text;
    int flags = 0;
    bool isEmpty() const { return text.isEmpty(); }
    // The longest text, in bytes, that can match: without Match case it can be longer than the text searched.
    Position longestMatch() const { return text.size() * 4; }
    bool operator==(const Query &) const = default;
};

Query queryFor(const SearchOptions &options);
// What "Replace with" puts in, as UTF-8.
QByteArray replacementFor(const SearchOptions &options);

// The first match from `from` to `to`; backward when `to` comes first.
std::optional<Range> find(ScintillaEditBase *area, const Query &query, Position from, Position to);

// The main selection: of several, or of a column, the one with the caret.
Range selection(ScintillaEditBase *area);
bool hasSelection(ScintillaEditBase *area);
// Every selection with text in it, from the top down.
std::vector<Range> selections(ScintillaEditBase *area);
QString textOf(ScintillaEditBase *area, const Range &range);

// Selects the range alone, opens the folded lines around it, and scrolls to it when it is out of view: then it comes in
// the middle of the text area.
void select(ScintillaEditBase *area, const Range &range);

} // namespace text_search

} // namespace chrono_text
