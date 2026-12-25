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

#include "marks/text_marks.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <algorithm>
#include <utility>

// --- Version ------------------------------------------------------------
// text_marks.cpp 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: High-contrast light and dark, borders in themes
// v0.2.101: A kind without a color
// v0.2.94: Initial release

namespace chrono_text {

namespace text_marks {

namespace {

using Scintilla::sptr_t;
using Scintilla::uptr_t;

// Each kind has an indicator that isn't seen; its value is another number for every piece, so that two pieces side by side stay two, and the highest
// number at a place is the last mark there. One more indicator shows the color of that one.
constexpr int firstIndicator = 12;  // numbers that no theme names
constexpr int shownIndicator = firstIndicator + kinds;
constexpr int frameIndicator = shownIndicator + 1;

int indicatorOf(int kind)
{
    return firstIndicator + kind - 1;
}

sptr_t ask(const ScintillaEditBase *area, unsigned int message, sptr_t first = 0, sptr_t second = 0)
{
    return area->send(message, static_cast<uptr_t>(first), second);
}

int valueAt(const ScintillaEditBase *area, int indicator, Position place)
{
    return static_cast<int>(ask(area, SCI_INDICATORVALUEAT, indicator, place));
}

// Until where a value goes on; without any mark the text area answers 0.
Position endAt(const ScintillaEditBase *area, int indicator, Position place)
{
    const Position end = ask(area, SCI_INDICATOREND, indicator, place);
    return end > place ? end : ask(area, SCI_GETLENGTH);
}

void fill(ScintillaEditBase *area, int indicator, const Range &range, int value)
{
    ask(area, SCI_SETINDICATORCURRENT, indicator);
    ask(area, SCI_SETINDICATORVALUE, value);
    ask(area, SCI_INDICATORFILLRANGE, range.start, range.end - range.start);
}

void empty(ScintillaEditBase *area, int indicator, const Range &range)
{
    ask(area, SCI_SETINDICATORCURRENT, indicator);
    ask(area, SCI_INDICATORCLEARRANGE, range.start, range.end - range.start);
}

void show(ScintillaEditBase *area, const Range &range, const Look &look)
{
    for (const auto &[indicator, color] : {std::pair(shownIndicator, look.color), std::pair(frameIndicator, look.border)}) {
        if (color == noColor)
            empty(area, indicator, range);
        else
            fill(area, indicator, range, color | SC_INDICVALUEBIT);
    }
}

// Shows the last mark of each place again; `present`: the kinds that can be there.
void showAgain(ScintillaEditBase *area, const Range &range, const std::vector<int> &present, const Palette &palette)
{
    for (const int indicator : {shownIndicator, frameIndicator})
        empty(area, indicator, range);
    if (present.empty())
        return;
    for (Position place = range.start; place < range.end;) {
        Position end = range.end;
        int last = 0;
        int top = 0;
        for (const int kind : present) {
            const bool isSeen = palette.at(static_cast<std::size_t>(kind - 1)).isSeen();
            const int value = isSeen ? valueAt(area, indicatorOf(kind), place) : 0;
            end = std::min(end, endAt(area, indicatorOf(kind), place));
            if (value > last) {
                last = value;
                top = kind;
            }
        }
        if (top != 0)
            show(area, {place, end}, palette.at(static_cast<std::size_t>(top - 1)));
        place = end;
    }
}

std::vector<int> kindsIn(ScintillaEditBase *area)
{
    std::vector<int> present;
    for (int kind = 1; kind <= kinds; ++kind) {
        if (has(area, kind))
            present.push_back(kind);
    }
    return present;
}

} // namespace

int numberOf(const QColor &color)
{
    return color.isValid() ? color.red() | (color.green() << 8) | (color.blue() << 16) : noColor;
}

void setUp(ScintillaEditBase *area)
{
    ask(area, SCI_INDICSETSTYLE, shownIndicator, INDIC_FULLBOX);
    ask(area, SCI_INDICSETFLAGS, shownIndicator, SC_INDICFLAG_VALUEFORE);
    ask(area, SCI_INDICSETALPHA, shownIndicator, transparency);
    ask(area, SCI_INDICSETOUTLINEALPHA, shownIndicator, transparency);
    ask(area, SCI_INDICSETUNDER, shownIndicator, 1);
    constexpr int opaque = 255;
    ask(area, SCI_INDICSETSTYLE, frameIndicator, INDIC_FULLBOX);
    ask(area, SCI_INDICSETFLAGS, frameIndicator, SC_INDICFLAG_VALUEFORE);
    ask(area, SCI_INDICSETALPHA, frameIndicator, 0);
    ask(area, SCI_INDICSETOUTLINEALPHA, frameIndicator, opaque);
}

void add(ScintillaEditBase *area, int kind, const Range &range, const Palette &palette)
{
    if (range.start >= range.end)
        return;
    const int indicator = indicatorOf(kind);
    Range whole = range;
    if (valueAt(area, indicator, range.start) != 0)
        whole.start = std::min(whole.start, Position(ask(area, SCI_INDICATORSTART, indicator, range.start)));
    if (valueAt(area, indicator, range.end - 1) != 0)
        whole.end = std::max(whole.end, endAt(area, indicator, range.end - 1));
    static int last = 0;
    fill(area, indicator, whole, ++last);
    if (const Look &look = palette.at(static_cast<std::size_t>(kind - 1)); look.isSeen())
        show(area, whole, look);
}

void clear(ScintillaEditBase *area, int kind, const std::vector<Range> &ranges, const Palette &palette)
{
    if (!has(area, kind))
        return;
    std::vector<int> others = kindsIn(area);
    std::erase(others, kind);
    const Range whole{0, ask(area, SCI_GETLENGTH)};
    for (const Range &range : ranges.empty() ? std::vector<Range>{whole} : ranges) {
        std::vector<Range> cleared;
        if (others.empty()) {
            cleared = {range};
        } else {
            for (Position place = range.start; place < range.end;) {
                const Position end = std::min(range.end, endAt(area, indicatorOf(kind), place));
                if (valueAt(area, indicatorOf(kind), place) != 0)
                    cleared.push_back({place, end});
                place = end;
            }
        }
        empty(area, indicatorOf(kind), range);
        for (const Range &part : cleared)
            showAgain(area, part, others, palette);
    }
}

bool has(ScintillaEditBase *area, int kind)
{
    return valueAt(area, indicatorOf(kind), 0) != 0 || endAt(area, indicatorOf(kind), 0) < ask(area, SCI_GETLENGTH);
}

void recolor(ScintillaEditBase *area, const Palette &palette)
{
    if (const std::vector<int> present = kindsIn(area); !present.empty())
        showAgain(area, {0, ask(area, SCI_GETLENGTH)}, present, palette);
}

std::vector<Range> pieces(ScintillaEditBase *area, int kind)
{
    std::vector<Range> found;
    const Position length = ask(area, SCI_GETLENGTH);
    for (Position place = 0; place < length;) {
        const Position end = endAt(area, indicatorOf(kind), place);
        if (valueAt(area, indicatorOf(kind), place) != 0)
            found.push_back({place, end});
        place = end;
    }
    return found;
}

std::optional<Range> next(ScintillaEditBase *area, int kind, Position from, bool isBackward)
{
    const int indicator = indicatorOf(kind);
    const Position length = ask(area, SCI_GETLENGTH);
    if (!has(area, kind))
        return std::nullopt;
    if (isBackward) {
        for (Position place = from; place > 0;) {
            const bool isMarked = valueAt(area, indicator, place - 1) != 0;
            const Range run{ask(area, SCI_INDICATORSTART, indicator, place - 1), endAt(area, indicator, place - 1)};
            if (isMarked && run.end <= from)
                return run;
            place = run.start;
        }
        return std::nullopt;
    }
    for (Position place = from; place < length;) {
        const Position end = endAt(area, indicator, place);
        if (valueAt(area, indicator, place) != 0 && ask(area, SCI_INDICATORSTART, indicator, place) >= from)
            return Range{place, end};
        place = end;
    }
    return std::nullopt;
}

Shown shownAt(const ScintillaEditBase *area, Position place)
{
    const auto colorOf = [&](int indicator) {
        const int value = valueAt(area, indicator, place);
        return value == 0 ? std::nullopt : std::optional(value & SC_INDICVALUEMASK);
    };
    return {.color = colorOf(shownIndicator), .border = colorOf(frameIndicator), .end = std::min(endAt(area, shownIndicator, place), endAt(area, frameIndicator, place))};
}

void copy(ScintillaEditBase *area, const std::vector<int> &wanted)
{
    std::vector<Range> all;
    for (const int kind : wanted) {
        const std::vector<Range> its = pieces(area, kind);
        all.insert(all.end(), its.begin(), its.end());
    }
    if (all.empty())
        return;
    std::sort(all.begin(), all.end(), [](const Range &one, const Range &other) { return std::pair(one.start, one.end) < std::pair(other.start, other.end); });
    std::vector<Range> single;
    for (const Range &each : all) {
        if (!single.empty() && each.start < single.back().end)
            single.back().end = std::max(single.back().end, each.end);
        else
            single.push_back(each);
    }
    QByteArrayList texts;
    bool hasLineBreak = false;
    for (const Range &each : single) {
        const text_search::TextPart part = text_search::textIn(area, each);
        texts << QByteArray(part.bytes, part.part.end - part.part.start);
        hasLineBreak = hasLineBreak || texts.constLast().contains('\n') || texts.constLast().contains('\r');
    }
    const sptr_t mode = ask(area, SCI_GETEOLMODE);
    const QByteArray ending = mode == SC_EOL_CRLF ? "\r\n" : mode == SC_EOL_CR ? "\r" : "\n";
    const QByteArray text = texts.join(hasLineBreak ? ending + "----" + ending : ending);
    area->send(SCI_COPYTEXT, static_cast<uptr_t>(text.size()), reinterpret_cast<sptr_t>(text.constData()));
}

} // namespace text_marks

} // namespace chrono_text
