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

#include "search/character_range.h"

#include "search/searched_characters.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

// --- Version ------------------------------------------------------------
// character_range.cpp 0.2.69

// --- Version history ----------------------------------------------------
// v0.2.69: Initial release

namespace chrono_text {

namespace {

using text_search::Position;
using text_search::Range;

class Reader
{
public:
    Reader(const text_search::TextPart &text, const CharacterRange &range)
        : m_source{text.bytes, text.bytes + text.length, QDeadlineTimer(QDeadlineTimer::Forever), nullptr, 0}
        , m_range(range)
    {
    }

    // `from` and `to` stand between two characters.
    std::optional<Range> forward(Position from, Position to)
    {
        searched_characters::Iterator here = at(from);
        while (placeOf(here) < to) {
            const Position start = placeOf(here);
            bool isFound = m_range.holds(*here);
            const bool isReturn = *here == U'\r';
            ++here;
            if (isReturn && placeOf(here) < to && *here == U'\n') {
                isFound = isFound || m_range.holds(U'\n');
                ++here;
            }
            if (isFound)
                return Range{start, placeOf(here)};
        }
        return std::nullopt;
    }
    std::optional<Range> backward(Position from, Position to)
    {
        searched_characters::Iterator here = at(from);
        while (placeOf(here) > to) {
            const Position end = placeOf(here);
            --here;
            bool isFound = m_range.holds(*here);
            if (*here == U'\n' && placeOf(here) > to) {
                searched_characters::Iterator before = here;
                --before;
                if (*before == U'\r') {
                    here = before;
                    isFound = isFound || m_range.holds(U'\r');
                }
            }
            if (isFound)
                return Range{placeOf(here), end};
        }
        return std::nullopt;
    }

private:
    searched_characters::Iterator at(Position position) { return {&m_source, m_source.begin + position}; }
    Position placeOf(const searched_characters::Iterator &here) const { return here.place() - m_source.begin; }

    searched_characters::Source m_source;
    CharacterRange m_range;
};

} // namespace

std::optional<Range> findCharacter(ScintillaEditBase *area, const CharacterRange &range, bool isBackward, bool wrapsAround, bool &isAround)
{
    const Position length = area->send(SCI_GETLENGTH);
    const Range selected = text_search::selection(area);
    Reader reader(text_search::textIn(area), range);
    std::optional<Range> found = isBackward ? reader.backward(selected.start, 0) : reader.forward(selected.end, length);
    isAround = !found && wrapsAround;
    if (isAround)
        found = isBackward ? reader.backward(length, selected.start) : reader.forward(0, selected.end);
    return found;
}

} // namespace chrono_text
