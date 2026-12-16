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

#include "search/multi_select.h"

#include "search/wait_cursor.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <algorithm>

// --- Version ------------------------------------------------------------
// multi_select.cpp 0.2.78

// --- Version history ----------------------------------------------------
// v0.2.78: Multi-select Next first selects the word alone
// v0.2.77: Initial release

namespace chrono_text {

namespace {

using Scintilla::uptr_t;
using text_search::Position;
using text_search::Range;

// In the order in which they came: the last one is the latest.
std::vector<Range> chosen(ScintillaEditBase *area)
{
    std::vector<Range> ranges;
    for (uptr_t index = 0; index < static_cast<uptr_t>(area->send(SCI_GETSELECTIONS)); ++index)
        ranges.push_back({area->send(SCI_GETSELECTIONNSTART, index), area->send(SCI_GETSELECTIONNEND, index)});
    return ranges;
}

// Whether there is something to search: the latest selection.
bool hasText(ScintillaEditBase *area)
{
    const Range latest = chosen(area).back();
    return area->send(SCI_SELECTIONISRECTANGLE) == 0 && latest.start != latest.end;
}

// The word at the one caret.
bool selectWord(ScintillaEditBase *area)
{
    const std::vector<Range> ranges = chosen(area);
    if (ranges.size() > 1 || area->send(SCI_SELECTIONISRECTANGLE) != 0)
        return false;
    const auto caret = static_cast<uptr_t>(ranges.back().start);
    const Range word{area->send(SCI_WORDSTARTPOSITION, caret, 1), area->send(SCI_WORDENDPOSITION, caret, 1)};
    if (word.start == word.end)
        return false;
    area->send(SCI_SETSELECTION, static_cast<uptr_t>(word.end), word.start);
    return true;
}

text_search::Query queryOf(ScintillaEditBase *area, const Range &range, int way)
{
    const auto *bytes = reinterpret_cast<const char *>(area->send(SCI_GETRANGEPOINTER, static_cast<uptr_t>(range.start), range.end - range.start));
    text_search::Query query;
    query.text = QByteArray(bytes, range.end - range.start);
    query.flags = way;
    return query;
}

void showLatest(ScintillaEditBase *area)
{
    area->send(SCI_ENSUREVISIBLEENFORCEPOLICY, static_cast<uptr_t>(area->send(SCI_LINEFROMPOSITION, static_cast<uptr_t>(area->send(SCI_GETCURRENTPOS)))));
    area->send(SCI_SCROLLCARET);
    area->send(SCI_CHOOSECARETX);
}

} // namespace

bool MultiSelect::run(ScintillaEditBase *area, Command command)
{
    switch (command) {
    case Command::MultiSelectAll:
        selectAll(area, 0);
        return true;
    case Command::MultiSelectAllCase:
        selectAll(area, SCFIND_MATCHCASE);
        return true;
    case Command::MultiSelectAllWord:
        selectAll(area, SCFIND_WHOLEWORD);
        return true;
    case Command::MultiSelectAllBoth:
        selectAll(area, SCFIND_MATCHCASE | SCFIND_WHOLEWORD);
        return true;
    case Command::MultiSelectNext:
        m_way = 0;
        break;
    case Command::MultiSelectNextCase:
        m_way = SCFIND_MATCHCASE;
        break;
    case Command::MultiSelectNextWord:
        m_way = SCFIND_WHOLEWORD;
        break;
    case Command::MultiSelectNextBoth:
        m_way = SCFIND_MATCHCASE | SCFIND_WHOLEWORD;
        break;
    case Command::MultiSelectUndo:
        undoLatest(area);
        return true;
    case Command::MultiSelectSkip:
        break;
    default:
        return false;
    }
    selectNext(area, command == Command::MultiSelectSkip);
    return true;
}

void MultiSelect::selectAll(ScintillaEditBase *area, int way)
{
    if (!hasText(area) && !selectWord(area))
        return;
    m_way = way;  // Skip and Next go on in the same way
    const Range from = chosen(area).back();
    std::vector<Range> places;
    {
        constexpr Position largeFile = 1'000'000;
        const Position length = area->send(SCI_GETLENGTH);
        const WaitCursor cursor(length > largeFile);
        const text_search::Query query = queryOf(area, from, way);
        for (auto place = text_search::find(area, query, 0, length); place; place = text_search::find(area, query, place->end, length))
            places.push_back(*place);
    }
    if (places.empty())
        return;
    constexpr std::size_t many = 10'000;
    if (places.size() > many && !m_ask(static_cast<qint64>(places.size())))
        return;
    const WaitCursor cursor(places.size() > many);
    // The one the user had comes first, with the caret the view follows; the others after it, going round.
    const auto own = std::lower_bound(places.begin(), places.end(), from.start, [](const Range &place, Position start) { return place.start < start; });
    if (own != places.end())
        std::rotate(places.begin(), own, places.end());
    // All in one go: one by one takes minutes when there are many.
    QByteArray list;
    for (const Range &place : places)
        list += (list.isEmpty() ? "" : ",") + QByteArray::number(place.start) + '-' + QByteArray::number(place.end);
    const auto firstLine = area->send(SCI_GETFIRSTVISIBLELINE);
    area->send(SCI_SETSELECTIONSERIALIZED, 0, reinterpret_cast<Scintilla::sptr_t>(list.constData()));
    area->send(SCI_SETFIRSTVISIBLELINE, static_cast<uptr_t>(firstLine));
    area->send(SCI_CHOOSECARETX);
}

void MultiSelect::selectNext(ScintillaEditBase *area, bool isSkipping) const
{
    if (!hasText(area)) {
        selectWord(area);  // the next time adds a place
        return;
    }
    std::vector<Range> ranges = chosen(area);
    const Range latest = ranges.back();
    const text_search::Query query = queryOf(area, latest, m_way);
    std::sort(ranges.begin(), ranges.end(), [](const Range &one, const Range &other) { return one.start < other.start; });
    const auto isFree = [&ranges](const Range &place) {
        const auto behind = std::lower_bound(ranges.begin(), ranges.end(), place.end, [](const Range &range, Position end) { return range.start < end; });
        return behind == ranges.begin() || std::prev(behind)->end <= place.start;
    };
    const auto search = [&](Position from, Position to) {
        auto place = text_search::find(area, query, from, to);
        while (place && !isFree(*place))
            place = text_search::find(area, query, place->end, to);
        return place;
    };
    auto next = search(latest.end, area->send(SCI_GETLENGTH));
    if (!next)
        next = search(0, latest.start);
    if (!next)
        return;
    if (isSkipping && ranges.size() == 1) {
        area->send(SCI_SETSELECTION, static_cast<uptr_t>(next->end), next->start);
    } else {
        if (isSkipping)
            area->send(SCI_DROPSELECTIONN, static_cast<uptr_t>(ranges.size() - 1));
        area->send(SCI_ADDSELECTION, static_cast<uptr_t>(next->end), next->start);
    }
    showLatest(area);
}

void MultiSelect::undoLatest(ScintillaEditBase *area)
{
    const auto count = area->send(SCI_GETSELECTIONS);
    if (count < 2 || area->send(SCI_SELECTIONISRECTANGLE) != 0)
        return;
    const bool wasMain = area->send(SCI_GETMAINSELECTION) == count - 1;
    area->send(SCI_DROPSELECTIONN, static_cast<uptr_t>(count - 1));
    if (wasMain)
        showLatest(area);
}

} // namespace chrono_text
