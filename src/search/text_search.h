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
#include <QDeadlineTimer>

#include <memory>
#include <optional>
#include <vector>

class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// text_search.h 0.1.57

// --- Version history ----------------------------------------------------
// v0.1.57: Backward with a regular expression
// v0.1.50: Regular expressions
// v0.1.49: The text meant by what was typed
// v0.1.45: Initial release

namespace chrono_text {

class RegularExpression;

// Searching in a text area. Nothing here changes the text, its saved state or its undo history.
namespace text_search {

using Position = std::ptrdiff_t;

struct Range {
    Position start = 0;
    Position end = 0;
    bool operator==(const Range &) const = default;
};

// What is searched, as the text area wants it, or a regular expression.
struct Query {
    QByteArray text;
    int flags = 0;
    bool dotMatchesNewline = false;
    std::shared_ptr<const RegularExpression> expression;  // null in the other modes; made of the three above
    bool isEmpty() const { return text.isEmpty(); }
    // The longest text, in bytes, that can match, but not of a regular expression: without Match case it can be longer than the text searched.
    Position longestMatch() const { return text.size() * 4; }
    bool operator==(const Query &other) const
    {
        return text == other.text && flags == other.flags && dotMatchesNewline == other.dotMatchesNewline
               && (expression == nullptr) == (other.expression == nullptr);
    }
};

// How a regular expression is searched. Without one only the ends of the search count.
struct Manner {
    bool mayBeEmptyAtStart = true;  // not directly behind the last match, or the search would stay there
    bool isOnlyAtStart = false;
    std::optional<QDeadlineTimer> until;  // without one: patienceFor() the text
};

// The part of a text that is read, and the length of the whole.
struct TextPart {
    const char *bytes = nullptr;
    Range part;
    Position length = 0;
};

// How long a regular expression may search: five seconds, and for a large text as much more as reading it takes.
inline QDeadlineTimer patienceFor(Position length)
{
    constexpr Position least = 5000;             // milliseconds
    constexpr Position bytesPerMillisecond = 10'000;
    return QDeadlineTimer(least + length / bytesPerMillisecond);
}

// Thrown when a regular expression isn't ready in time.
struct TakesTooLong {};

Query queryFor(const SearchOptions &options);
// What "Replace with" puts in, as UTF-8; not for a regular expression, whose codes differ per match.
QByteArray replacementFor(const SearchOptions &options);

// The first match from `from` to `to`; backward when `to` comes first.
std::optional<Range> find(ScintillaEditBase *area, const Query &query, Position from, Position to, const Manner &manner = {});
// The last match of a regular expression that ends at `before` or earlier, of those that a search from the start of the
// text finds one after the other. `mayBeEmptyAtEnd`: also a place without text right at `before`.
std::optional<Range> lastMatch(ScintillaEditBase *area, const RegularExpression &expression, Position before, bool mayBeEmptyAtEnd, const QDeadlineTimer &until);
// The text as a regular expression reads it, until the next change; only of a part, the text area has less to move.
TextPart textIn(ScintillaEditBase *area, const Range &part);
TextPart textIn(ScintillaEditBase *area);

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
