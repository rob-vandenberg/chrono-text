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

#include "highlights/bracket_look.h"

#include "editor_themes/part_colors.h"
#include "editor_themes/text_theme.h"
#include "highlights/mark_look.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <algorithm>
#include <utility>

// --- Version ------------------------------------------------------------
// bracket_look.cpp 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: High-contrast light and dark, borders in themes
// v1.2.160: Files with clear names and places
// v0.2.101: Initial release

namespace chrono_text {

namespace {

using Scintilla::sptr_t;
using Scintilla::uptr_t;
using text_search::Position;

sptr_t ask(const ScintillaEditBase *area, unsigned int message, sptr_t first = 0, sptr_t second = 0)
{
    return area->send(message, static_cast<uptr_t>(first), second);
}

} // namespace

BracketLook *BracketLook::of(ScintillaEditBase *area)
{
    auto *own = area->findChild<BracketLook *>(Qt::FindDirectChildrenOnly);
    return own != nullptr ? own : new BracketLook(area);
}

BracketLook::BracketLook(ScintillaEditBase *area)
    : QObject(area)
    , m_area(area)
{
    // The marks are in the text, so also those of another area.
    for (const int each : {first, second, firstFrame, secondFrame})
        ask(m_area, SCI_INDICSETSTYLE, each, INDIC_HIDDEN);
    // The line with the caret is another one, the selection reaches the bracket, or the line is drawn only with the focus.
    connect(m_area, &ScintillaEditBase::updateUi, this, &BracketLook::fill);
    connect(m_area, &ScintillaEditBase::focusChanged, this, &BracketLook::fill);
    connect(m_area, &ScintillaEditBase::modified, this, [this](Scintilla::ModificationFlags type) {
        if (Scintilla::FlagSet(type, Scintilla::ModificationFlags::InsertText | Scintilla::ModificationFlags::DeleteText))
            m_isKnown = false;
    });
}

void BracketLook::show(const TextTheme &theme)
{
    const auto offIn = [&theme](const QString &part) {
        return Off{.text = part_colors::isOff(theme, part, part_colors::Text), .background = part_colors::isOff(theme, part, part_colors::Background)};
    };
    m_pair = offIn(QStringLiteral("Brace highlight style"));
    m_alone = offIn(QStringLiteral("Bad brace colour"));
    m_border = theme.borderOf(QStringLiteral("Brace highlight style")).value_or(QColor());
    mark_look::dressFrame(m_area, frame(), m_border);
    dress();
}

const BracketLook::Off &BracketLook::offOf(int look) const
{
    return look == STYLE_BRACELIGHT ? m_pair : m_alone;
}

void BracketLook::light(int look, Position place)
{
    m_lit.push_back({look, place, static_cast<int>(ask(m_area, SCI_GETSTYLEINDEXAT, place))});
}

void BracketLook::lightPair(Position one, Position other)
{
    m_lit.clear();
    light(STYLE_BRACELIGHT, one);
    light(STYLE_BRACELIGHT, other);
    ask(m_area, SCI_BRACEHIGHLIGHT, one, other);
    dress();
}

void BracketLook::lightAlone(Position place)
{
    m_lit.clear();
    light(STYLE_BRACEBAD, place);
    ask(m_area, SCI_BRACEBADLIGHT, place);
    dress();
}

void BracketLook::addAlone(Position place, int below)
{
    m_lit.push_back({STYLE_BRACEBAD, place, below});
    dress();
}

void BracketLook::clear()
{
    m_lit.clear();
    ask(m_area, SCI_BRACEBADLIGHT, -1);
    fill();
}

void BracketLook::dress()
{
    for (const int look : {STYLE_BRACELIGHT, STYLE_BRACEBAD}) {
        const auto lit = std::find_if(m_lit.begin(), m_lit.end(), [look](const Lit &each) { return each.look == look; });
        if (lit == m_lit.end())
            continue;
        const auto take = [&](bool isOff, unsigned int get, unsigned int set) {
            if (const sptr_t color = ask(m_area, get, lit->below); isOff && ask(m_area, get, look) != color)
                ask(m_area, set, look, color);
        };
        take(offOf(look).text, SCI_STYLEGETFORE, SCI_STYLESETFORE);
        take(offOf(look).background, SCI_STYLEGETBACK, SCI_STYLESETBACK);
    }
    fill();
}

bool BracketLook::isOnDrawnLine(Position place) const
{
    if (ask(m_area, SCI_GETCARETLINEVISIBLE) == 0 || ask(m_area, SCI_GETCARETLINELAYER) != SC_LAYER_BASE || (ask(m_area, SCI_GETFOCUS) == 0 && ask(m_area, SCI_GETCARETLINEVISIBLEALWAYS) == 0)
        || ask(m_area, SCI_LINEFROMPOSITION, place) != ask(m_area, SCI_LINEFROMPOSITION, ask(m_area, SCI_GETCURRENTPOS)))
        return false;
    // Those two go over the line.
    if (ask(m_area, SCI_GETEDGEMODE) == EDGE_BACKGROUND && ask(m_area, SCI_GETCOLUMN, place) >= ask(m_area, SCI_GETEDGECOLUMN))
        return false;
    for (sptr_t index = 0; index < ask(m_area, SCI_GETSELECTIONS); ++index) {
        if (place >= ask(m_area, SCI_GETSELECTIONNSTART, index) && place < ask(m_area, SCI_GETSELECTIONNEND, index))
            return false;
    }
    return true;
}

// A frame around each bracket of a pair.
void BracketLook::fillFrames()
{
    std::vector<Position> wanted;
    for (const Lit &lit : m_lit) {
        if (m_border.isValid() && lit.look == STYLE_BRACELIGHT)
            wanted.push_back(lit.place);
    }
    if (m_isKnown && wanted == m_framed)
        return;
    m_framed = wanted;
    ask(m_area, SCI_SETINDICATORCURRENT, frame());
    ask(m_area, SCI_INDICATORCLEARRANGE, 0, ask(m_area, SCI_GETLENGTH));
    int value = 0;
    for (const Position place : wanted) {
        // Another number for each, so that two brackets beside each other have a frame each.
        ask(m_area, SCI_SETINDICATORVALUE, ++value);
        ask(m_area, SCI_INDICATORFILLRANGE, place, 1);
    }
}

// The text area leaves out the color of the line behind a lit bracket: it comes back as a mark in that color.
void BracketLook::fill()
{
    std::vector<Position> wanted;
    for (const Lit &lit : m_lit) {
        if (offOf(lit.look).background && isOnDrawnLine(lit.place))
            wanted.push_back(lit.place);
    }
    if (!wanted.empty()) {
        constexpr int opaque = 255;
        const sptr_t line = ask(m_area, SCI_GETELEMENTCOLOUR, SC_ELEMENT_CARET_LINE_BACK) & 0xFFFFFF;
        if (ask(m_area, SCI_INDICGETFORE, m_indicator) != line || ask(m_area, SCI_INDICGETSTYLE, m_indicator) != INDIC_FULLBOX) {
            ask(m_area, SCI_INDICSETSTYLE, m_indicator, INDIC_FULLBOX);
            ask(m_area, SCI_INDICSETFORE, m_indicator, line);
            ask(m_area, SCI_INDICSETALPHA, m_indicator, opaque);
            ask(m_area, SCI_INDICSETOUTLINEALPHA, m_indicator, opaque);
            ask(m_area, SCI_INDICSETUNDER, m_indicator, 1);
        }
    }
    // Filling tells that the text area changed, which brings us here again.
    fillFrames();
    if (std::exchange(m_isKnown, true) && wanted == m_filled)
        return;
    m_filled = wanted;
    ask(m_area, SCI_SETINDICATORCURRENT, m_indicator);
    ask(m_area, SCI_INDICATORCLEARRANGE, 0, ask(m_area, SCI_GETLENGTH));
    ask(m_area, SCI_SETINDICATORVALUE, 1);
    for (const Position place : wanted)
        ask(m_area, SCI_INDICATORFILLRANGE, place, 1);
}

} // namespace chrono_text
