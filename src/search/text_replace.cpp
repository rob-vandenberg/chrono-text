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
#include "search/regular_expression.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <algorithm>
#include <limits>
#include <optional>

// --- Version ------------------------------------------------------------
// text_replace.cpp 0.1.50

// --- Version history ----------------------------------------------------
// v0.1.50: Regular expressions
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

// The selections and the part in view of a text: they go along while it changes from the top down.
class MovingPlaces
{
public:
    explicit MovingPlaces(ScintillaEditBase *area)
        : m_area(area)
        , m_selections(selectionsOf(area))
        , m_main(static_cast<uptr_t>(area->send(SCI_GETMAINSELECTION)))
        , m_waiting(waitingTextPlace(area))
    {
        // Text put in right at a selection belongs to it: its start stays where it is, its end goes along.
        for (Selection &selection : m_selections) {
            m_places.push_back({&selection.anchor, selection.anchor <= selection.caret});
            m_places.push_back({&selection.caret, selection.caret <= selection.anchor});
        }
        // A tab that was not shown yet since the start still has to get its part in view.
        if (m_waiting && m_waiting->view)
            m_firstInView = m_area->send(SCI_POSITIONFROMLINE, number(m_waiting->view->firstLine));
        if (m_firstInView >= 0)
            m_places.push_back({&m_firstInView, true});
        std::sort(m_places.begin(), m_places.end(), [](const Place &left, const Place &right) {
            return *left.position != *right.position ? *left.position < *right.position : left.stays && !right.stays;
        });
    }
    // Puts the text in the place of a match, where everything before the match has already changed.
    void put(const Range &match, const QByteArray &replacement)
    {
        for (; m_next < m_places.size(); ++m_next) {
            const Place &place = m_places[m_next];
            const Position now = *place.position + m_shift;
            if (now > match.end || (now == match.end && (match.start < match.end || !place.stays)))
                break;
            *place.position = std::min(now, match.start);  // inside a match: at its start
        }
        text_replace::put(m_area, match, replacement);
        m_shift += replacement.size() - (match.end - match.start);
    }
    // How much longer the text before the next match has become.
    Position shift() const { return m_shift; }
    void finish()
    {
        for (; m_next < m_places.size(); ++m_next)
            *m_places[m_next].position += m_shift;
        showSelections(m_area, m_selections, m_main);
        if (!m_waiting)
            return;
        m_waiting->caret = m_selections[m_main].caret;
        m_waiting->anchor = m_selections[m_main].anchor;
        if (m_firstInView >= 0)
            m_waiting->view->firstLine = m_area->send(SCI_LINEFROMPOSITION, number(m_firstInView));
        setWaitingTextPlace(m_area, *m_waiting);
    }

private:
    struct Place {
        Position *position;
        bool stays;
    };
    ScintillaEditBase *m_area;
    std::vector<Selection> m_selections;
    uptr_t m_main;
    std::optional<TextPlace> m_waiting;
    Position m_firstInView = -1;
    std::vector<Place> m_places;
    std::size_t m_next = 0;
    Position m_shift = 0;
};

constexpr Position longestText = std::numeric_limits<int>::max();  // the text area counts lines and places in 31 bits

bool fits(ScintillaEditBase *area, const text_search::Query &query, const QByteArray &replacement, const std::vector<Range> &ranges)
{
    const Position length = area->send(SCI_GETLENGTH);
    Position searched = 0;
    for (const Range &range : ranges)
        searched += range.end - range.start;
    if (length + searched * replacement.size() <= longestText)
        return true;  // even when every character is a match
    Position newLength = length;
    for (const Range &range : ranges) {
        for (auto match = text_search::find(area, query, range.start, range.end); match; match = text_search::find(area, query, match->end, range.end))
            newLength += replacement.size() - (match->end - match->start);
    }
    return newLength <= longestText;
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

    MovingPlaces places(area);
    {
        const UndoStep step(area);
        for (const Range &range : ranges) {
            Position end = range.end + places.shift();
            std::optional<Range> match = text_search::find(area, query, range.start + places.shift(), end);
            while (match) {
                // The next one is found while the text before it is still the old one: a whole word stays one.
                std::optional<Range> next = text_search::find(area, query, match->end, end);
                const Position before = places.shift();
                places.put(*match, replacement);
                const Position growth = places.shift() - before;
                end += growth;
                if (next)
                    next = Range{next->start + growth, next->end + growth};
                match = next;
                ++outcome.replaced;
            }
        }
    }
    places.finish();
    return outcome;
}

Outcome replaceAllMatches(ScintillaEditBase *area, const RegularExpression &expression, const QString &codes, const std::vector<Range> &ranges,
                          const CanHold &canHold, std::optional<QDeadlineTimer> wanted)
{
    struct Found {
        int start;
        int end;
        Position textEnd;  // of its new text in `texts`
    };
    Outcome outcome;
    std::vector<Found> all;
    QByteArray texts;
    Position newLength = area->send(SCI_GETLENGTH);
    const std::u32string replacement = codes.toStdU32String();
    const text_search::TextPart text = text_search::textIn(area);
    const QDeadlineTimer until = wanted.value_or(text_search::patienceFor(text.length));
    for (const Range &range : ranges) {
        text_search::Manner manner{.until = until};
        Position from = range.start;
        while (const auto match = expression.find(text, {from, range.end}, manner, &replacement)) {
            if (until.hasExpired())
                throw text_search::TakesTooLong();
            texts += match->replacement;
            newLength += match->replacement.size() - (match->range.end - match->range.start);
            if (texts.size() > longestText) {
                outcome.isTooLarge = true;
                return outcome;
            }
            all.push_back({static_cast<int>(match->range.start), static_cast<int>(match->range.end), texts.size()});
            from = match->range.end;
            manner.mayBeEmptyAtStart = false;
        }
    }
    if (all.empty())
        return outcome;
    outcome.isTooLarge = newLength > longestText;
    outcome.isRefused = !outcome.isTooLarge && !canHold(texts);
    if (outcome.isTooLarge || outcome.isRefused)
        return outcome;

    MovingPlaces places(area);
    {
        const UndoStep step(area);
        Position textStart = 0;
        for (const Found &each : all) {
            places.put({each.start + places.shift(), each.end + places.shift()}, texts.sliced(textStart, each.textEnd - textStart));
            textStart = each.textEnd;
        }
    }
    places.finish();
    outcome.replaced = static_cast<qint64>(all.size());
    return outcome;
}

} // namespace text_replace

} // namespace chrono_text
