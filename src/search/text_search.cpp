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

#include "search/text_search.h"

#include "view/hidden_lines.h"

#include "search/extended_text.h"
#include "search/regular_expression.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <algorithm>

// --- Version ------------------------------------------------------------
// text_search.cpp 0.2.80

// --- Version history ----------------------------------------------------
// v0.2.80: Lines of Hide Lines come back around what is selected
// v0.2.69: A hidden line shows when a match is in it
// v0.1.57: Backward with a regular expression
// v0.1.50: Regular expressions
// v0.1.49: The text meant by what was typed
// v0.1.45: Initial release

namespace chrono_text {

namespace text_search {

namespace {

using Scintilla::sptr_t;
using Scintilla::uptr_t;

uptr_t number(Position position)
{
    return static_cast<uptr_t>(position);
}

} // namespace

Query queryFor(const SearchOptions &options)
{
    const int matchesCase = options.matchesCase ? SCFIND_MATCHCASE : 0;
    if (options.mode == SearchMode::RegularExpression) {
        Query query{options.text.toUtf8(), matchesCase, options.dotMatchesNewline, {}};
        if (!query.isEmpty())
            query.expression = std::make_shared<const RegularExpression>(options.text, options.matchesCase, options.dotMatchesNewline);
        return query;
    }
    const QString text = options.mode == SearchMode::Extended ? extendedText(options.text) : options.text;
    return {text.toUtf8(), matchesCase | (options.isWholeWord ? SCFIND_WHOLEWORD : 0), false, {}};
}

QByteArray replacementFor(const SearchOptions &options)
{
    return (options.mode == SearchMode::Extended ? extendedText(options.replacement) : options.replacement).toUtf8();
}

std::optional<Range> find(ScintillaEditBase *area, const Query &query, Position from, Position to, const Manner &manner)
{
    if (query.isEmpty())
        return std::nullopt;
    if (query.expression != nullptr) {
        const auto match = query.expression->find(textIn(area), {from, to}, manner);
        return match ? std::optional(match->range) : std::nullopt;
    }
    area->send(SCI_SETSEARCHFLAGS, static_cast<uptr_t>(query.flags));
    area->send(SCI_SETTARGETRANGE, number(from), to);
    const sptr_t start = area->send(SCI_SEARCHINTARGET, number(query.text.size()), reinterpret_cast<sptr_t>(query.text.constData()));
    if (start < 0)
        return std::nullopt;
    return Range{start, area->send(SCI_GETTARGETEND)};
}

std::optional<Range> lastMatch(ScintillaEditBase *area, const RegularExpression &expression, Position before, bool mayBeEmptyAtEnd, const QDeadlineTimer &until)
{
    // The library only searches forward. The whole text is read, so a match that goes on behind `before` is not cut off there.
    const TextPart text = textIn(area);
    std::optional<Range> last;
    Position from = 0;
    while (const auto match = expression.find(text, {from, text.length}, {.mayBeEmptyAtStart = !last, .until = until})) {
        const bool isEmptyAtEnd = match->range.start == before && match->range.end == before;
        if (match->range.end > before || (isEmptyAtEnd && !mayBeEmptyAtEnd))
            break;
        last = match->range;
        from = match->range.end;
    }
    return last;
}

TextPart textIn(ScintillaEditBase *area, const Range &part)
{
    const auto *bytes = reinterpret_cast<const char *>(area->send(SCI_GETRANGEPOINTER, number(part.start), part.end - part.start));
    return {bytes == nullptr ? "" : bytes, part, area->send(SCI_GETLENGTH)};  // an empty text has none
}

TextPart textIn(ScintillaEditBase *area)
{
    return textIn(area, {0, area->send(SCI_GETLENGTH)});
}

Range selection(ScintillaEditBase *area)
{
    const auto main = static_cast<uptr_t>(area->send(SCI_GETMAINSELECTION));
    return {area->send(SCI_GETSELECTIONNSTART, main), area->send(SCI_GETSELECTIONNEND, main)};
}

bool hasSelection(ScintillaEditBase *area)
{
    return area->send(SCI_GETSELECTIONEMPTY) == 0;
}

std::vector<Range> selections(ScintillaEditBase *area)
{
    std::vector<Range> all;
    const sptr_t count = area->send(SCI_GETSELECTIONS);
    for (sptr_t index = 0; index < count; ++index) {
        const Range range{area->send(SCI_GETSELECTIONNSTART, number(index)), area->send(SCI_GETSELECTIONNEND, number(index))};
        if (range.start < range.end)
            all.push_back(range);
    }
    std::sort(all.begin(), all.end(), [](const Range &left, const Range &right) { return left.start < right.start; });
    return all;
}

QString textOf(ScintillaEditBase *area, const Range &range)
{
    const Position length = range.end - range.start;
    const auto *bytes = reinterpret_cast<const char *>(area->send(SCI_GETRANGEPOINTER, number(range.start), length));
    return bytes == nullptr ? QString() : QString::fromUtf8(bytes, length);
}

void select(ScintillaEditBase *area, const Range &range)
{
    const sptr_t lastLine = area->send(SCI_LINEFROMPOSITION, number(range.end));
    HiddenLines::of(area)->show(area->send(SCI_LINEFROMPOSITION, number(range.start)), lastLine);
    for (sptr_t line = area->send(SCI_LINEFROMPOSITION, number(range.start)); line <= lastLine; ++line) {
        area->send(SCI_ENSUREVISIBLE, number(line));
        if (area->send(SCI_GETLINEVISIBLE, number(line)) == 0)
            area->send(SCI_SHOWLINES, number(line), line);  // hidden, not folded
    }
    // Where it starts now, counted in lines on the screen from the first one in view.
    const sptr_t top = area->send(SCI_POINTYFROMPOSITION, 0, range.start);
    const sptr_t lineHeight = std::max<sptr_t>(area->send(SCI_TEXTHEIGHT), 1);
    const sptr_t linesInView = area->send(SCI_LINESONSCREEN);
    const sptr_t firstLine = area->send(SCI_GETFIRSTVISIBLELINE);
    const sptr_t place = top >= 0 ? top / lineHeight : -((-top + lineHeight - 1) / lineHeight);
    area->send(SCI_SETSEL, number(range.start), range.end);
    const bool wasInView = place >= 0 && place < linesInView;
    area->send(SCI_SETFIRSTVISIBLELINE, number(wasInView ? firstLine : std::max<sptr_t>(firstLine + place - linesInView / 2, 0)));
    // Sideways, and for the end of a match of several lines; the start comes first.
    area->send(SCI_SCROLLRANGE, number(range.end), range.start);
}

} // namespace text_search

} // namespace chrono_text
