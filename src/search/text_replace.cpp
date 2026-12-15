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

#include "search/text_replace.h"

#include "documents/text_place.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <algorithm>
#include <limits>
#include <optional>

// --- Version ------------------------------------------------------------
// text_replace.cpp 0.1.49

// --- Version history ----------------------------------------------------
// v0.1.49: Initial release

namespace chrono_text {

namespace text_replace {

namespace {

using Scintilla::sptr_t;
using Scintilla::uptr_t;
using text_search::Position;
using text_search::Range;

uptr_t number(Position position)
{
    return static_cast<uptr_t>(position);
}

// One step for Undo, apart from what was typed before and after it.
class UndoStep
{
public:
    explicit UndoStep(ScintillaEditBase *area) : m_area(area) { m_area->send(SCI_BEGINUNDOACTION); }
    ~UndoStep() { m_area->send(SCI_ENDUNDOACTION); }
    UndoStep(const UndoStep &) = delete;
    UndoStep &operator=(const UndoStep &) = delete;

private:
    ScintillaEditBase *m_area;
};

void put(ScintillaEditBase *area, const Range &match, const QByteArray &replacement)
{
    area->send(SCI_SETTARGETRANGE, number(match.start), match.end);
    area->send(SCI_REPLACETARGET, number(replacement.size()), reinterpret_cast<sptr_t>(replacement.constData()));
}

// Places in the text that go along while it changes from the top down.
class MovingPlaces
{
public:
    void add(Position *place) { m_places.push_back(place); }
    void start()
    {
        std::sort(m_places.begin(), m_places.end(), [](const Position *left, const Position *right) { return *left < *right; });
    }
    // The match as it stands now, where everything before it has already moved by `shift`.
    void pass(const Range &match, Position shift)
    {
        for (; m_next < m_places.size() && *m_places[m_next] + shift < match.end; ++m_next)
            *m_places[m_next] = std::min(*m_places[m_next] + shift, match.start);  // inside a match: at its start
    }
    void finish(Position shift)
    {
        for (; m_next < m_places.size(); ++m_next)
            *m_places[m_next] += shift;
    }

private:
    std::vector<Position *> m_places;
    std::size_t m_next = 0;
};

struct Selection
{
    Position anchor = 0;
    Position caret = 0;
};

std::vector<Selection> selectionsOf(const ScintillaEditBase *area)
{
    std::vector<Selection> all(static_cast<std::size_t>(area->send(SCI_GETSELECTIONS)));
    for (std::size_t index = 0; index < all.size(); ++index)
        all[index] = {area->send(SCI_GETSELECTIONNANCHOR, index), area->send(SCI_GETSELECTIONNCARET, index)};
    return all;
}

void showSelections(const ScintillaEditBase *area, const std::vector<Selection> &all, uptr_t main)
{
    area->send(SCI_SETSELECTION, number(all.front().caret), all.front().anchor);
    for (std::size_t index = 1; index < all.size(); ++index)
        area->send(SCI_ADDSELECTION, number(all[index].caret), all[index].anchor);
    area->send(SCI_SETMAINSELECTION, main);
}

// The text area counts lines and places in 31 bits.
bool fits(ScintillaEditBase *area, const text_search::Query &query, const QByteArray &replacement, const std::vector<Range> &ranges)
{
    constexpr Position most = std::numeric_limits<int>::max();
    const Position length = area->send(SCI_GETLENGTH);
    Position searched = 0;
    for (const Range &range : ranges)
        searched += range.end - range.start;
    if (length + searched * replacement.size() <= most)
        return true;  // even when every character is a match
    Position newLength = length;
    for (const Range &range : ranges) {
        for (auto match = text_search::find(area, query, range.start, range.end); match; match = text_search::find(area, query, match->end, range.end))
            newLength += replacement.size() - (match->end - match->start);
    }
    return newLength <= most;
}

} // namespace

void replaceOne(ScintillaEditBase *area, const Range &match, const QByteArray &replacement)
{
    const UndoStep step(area);
    put(area, match, replacement);
}

Outcome replaceAll(ScintillaEditBase *area, const text_search::Query &query, const QByteArray &replacement, const std::vector<Range> &ranges)
{
    Outcome outcome;
    const bool isAny = std::any_of(ranges.begin(), ranges.end(), [&](const Range &range) { return text_search::find(area, query, range.start, range.end).has_value(); });
    if (!isAny)
        return outcome;
    if (!fits(area, query, replacement, ranges)) {
        outcome.isTooLarge = true;
        return outcome;
    }

    MovingPlaces places;
    std::vector<Selection> selections = selectionsOf(area);
    for (Selection &selection : selections) {
        places.add(&selection.anchor);
        places.add(&selection.caret);
    }
    const uptr_t main = static_cast<uptr_t>(area->send(SCI_GETMAINSELECTION));
    // A tab that was not shown yet since the start still has to get its part in view.
    std::optional<TextPlace> waiting = waitingTextPlace(area);
    Position firstInView = 0;
    if (waiting && waiting->view)
        firstInView = area->send(SCI_POSITIONFROMLINE, number(waiting->view->firstLine));
    const bool isFollowing = waiting && waiting->view && firstInView >= 0;
    if (isFollowing)
        places.add(&firstInView);
    places.start();

    {
        const UndoStep step(area);
        Position shift = 0;
        for (const Range &range : ranges) {
            Position end = range.end + shift;
            std::optional<Range> match = text_search::find(area, query, range.start + shift, end);
            while (match) {
                // The next one is found while the text before it is still the old one: a whole word stays one.
                std::optional<Range> next = text_search::find(area, query, match->end, end);
                places.pass(*match, shift);
                put(area, *match, replacement);
                const Position growth = replacement.size() - (match->end - match->start);
                shift += growth;
                end += growth;
                if (next)
                    next = Range{next->start + growth, next->end + growth};
                match = next;
                ++outcome.replaced;
            }
        }
        places.finish(shift);
    }

    showSelections(area, selections, main);
    if (waiting) {
        waiting->caret = selections[main].caret;
        waiting->anchor = selections[main].anchor;
        if (isFollowing)
            waiting->view->firstLine = area->send(SCI_LINEFROMPOSITION, number(firstInView));
        setWaitingTextPlace(area, *waiting);
    }
    return outcome;
}

} // namespace text_replace

} // namespace chrono_text
