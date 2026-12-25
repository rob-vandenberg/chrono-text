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

#include "highlights/mark_look.h"

#include "editor_themes/text_theme.h"
#include "highlights/matching_tags.h"
#include "highlights/same_word.h"
#include "search/match_background.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

// --- Version ------------------------------------------------------------
// mark_look.cpp 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: Initial release

namespace chrono_text {

namespace {

using Scintilla::sptr_t;
using Scintilla::uptr_t;

constexpr int transparency = 100;  // of 255: the text stays readable on every colour
constexpr int opaque = 255;

sptr_t ask(const ScintillaEditBase *area, unsigned int message, sptr_t first = 0, sptr_t second = 0)
{
    return area->send(message, static_cast<uptr_t>(first), second);
}

struct Shape {
    QColor color;
    int inside = 0;
    int around = 0;
    bool isBelowText = true;
};

// Every change draws the text again, so only what differs is set.
void give(ScintillaEditBase *area, int indicator, const Shape &shape)
{
    const sptr_t color = shape.color.red() | (shape.color.green() << 8) | (shape.color.blue() << 16);
    const int style = shape.color.isValid() ? INDIC_FULLBOX : INDIC_HIDDEN;
    if (ask(area, SCI_INDICGETFORE, indicator) == color && ask(area, SCI_INDICGETSTYLE, indicator) == style)
        return;
    ask(area, SCI_INDICSETSTYLE, indicator, style);
    ask(area, SCI_INDICSETFORE, indicator, color);
    ask(area, SCI_INDICSETALPHA, indicator, shape.inside);
    ask(area, SCI_INDICSETOUTLINEALPHA, indicator, shape.around);
    ask(area, SCI_INDICSETUNDER, indicator, shape.isBelowText ? 1 : 0);
}

} // namespace

MarkLook MarkLook::of(const TextTheme &theme, const QString &part)
{
    return {MatchBackground::colourIn(theme, part), theme.borderOf(part).value_or(QColor())};
}

namespace mark_look {

int frameOf(int indicator)
{
    // Numbers that no theme names.
    switch (indicator) {
    case SameWord::indicator:
        return 22;
    case SameWord::otherIndicator:
        return 23;
    case MatchBackground::indicator:
        return 24;
    case MatchBackground::incrementalIndicator:
        return 25;
    case MatchingTags::tagIndicator:
        return 30;
    default:  // MatchingTags::attributeIndicator
        return 31;
    }
}

void dress(ScintillaEditBase *area, int indicator, const MarkLook &look)
{
    give(area, indicator, {.color = look.background, .inside = transparency, .around = transparency});
    dressFrame(area, frameOf(indicator), look.border);
}

void dressFrame(ScintillaEditBase *area, int frame, const QColor &color)
{
    give(area, frame, {.color = color, .inside = 0, .around = opaque, .isBelowText = false});
}

void hide(ScintillaEditBase *area, int indicator)
{
    for (const int each : {indicator, frameOf(indicator)})
        ask(area, SCI_INDICSETSTYLE, each, INDIC_HIDDEN);
}

void clear(ScintillaEditBase *area, int indicator)
{
    for (const int each : {indicator, frameOf(indicator)}) {
        ask(area, SCI_SETINDICATORCURRENT, each);
        ask(area, SCI_INDICATORCLEARRANGE, 0, ask(area, SCI_GETLENGTH));
    }
}

void fill(ScintillaEditBase *area, int indicator, const std::vector<text_search::Range> &ranges)
{
    for (const int each : {indicator, frameOf(indicator)}) {
        ask(area, SCI_SETINDICATORCURRENT, each);
        int value = 1;
        for (const text_search::Range &range : ranges) {
            ask(area, SCI_SETINDICATORVALUE, value);
            ask(area, SCI_INDICATORFILLRANGE, range.start, range.end - range.start);
            value = value == 1 ? 2 : 1;
        }
    }
}

} // namespace mark_look

} // namespace chrono_text
