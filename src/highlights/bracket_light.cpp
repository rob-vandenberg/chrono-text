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

#include "highlights/bracket_light.h"
#include "documents/document.h"
#include "highlights/bracket_look.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <algorithm>

// --- Version ------------------------------------------------------------
// bracket_light.cpp 0.2.101

// --- Version history ----------------------------------------------------
// v0.2.101: The look of the brackets is a class of its own
// v0.2.95: Initial release

namespace chrono_text {

namespace {

using Scintilla::uptr_t;
using text_search::Position;

constexpr int firstTurn = 5;   // milliseconds: this runs after every key
constexpr int nextTurns = 10;  // between two keys

} // namespace

BracketLight::BracketLight(Document *document, ScintillaEditBase *area)
    : QObject(area)
    , m_document(document)
    , m_area(area)
{
    m_turn.setSingleShot(true);
    connect(&m_turn, &QTimer::timeout, this, [this] { goOn(nextTurns); });
    // Told before it paints, so the light goes along with the caret.
    connect(m_area, &ScintillaEditBase::updateUi, this, &BracketLight::update);
    connect(m_area, &ScintillaEditBase::modified, this, [this](Scintilla::ModificationFlags type) {
        if (!Scintilla::FlagSet(type, Scintilla::ModificationFlags::InsertText | Scintilla::ModificationFlags::DeleteText))
            return;
        m_isKnown = false;
        m_search.reset();
        m_turn.stop();
    });
    update();
}

void BracketLight::renew()
{
    m_isKnown = false;
    update();
}

std::optional<Position> BracketLight::bracketAtCaret() const
{
    if (m_document == nullptr)
        return std::nullopt;
    if (const std::optional<LargeFileLimits> &limits = m_document->limits(); limits.has_value() && !limits->hasMatching)
        return std::nullopt;
    const auto main = static_cast<uptr_t>(m_area->send(SCI_GETMAINSELECTION));
    if (m_area->send(SCI_GETSELECTIONNCARETVIRTUALSPACE, main) != 0)
        return std::nullopt;  // behind the end of the line
    const Position caret = m_area->send(SCI_GETCURRENTPOS);
    for (const Position place : {caret - 1, caret}) {
        if (place >= 0 && place < m_area->send(SCI_GETLENGTH) && PartnerSearch::isBracket(static_cast<char>(m_area->send(SCI_GETCHARAT, static_cast<uptr_t>(place)))))
            return place;
    }
    return std::nullopt;
}

void BracketLight::update()
{
    const std::optional<Position> place = bracketAtCaret();
    const QString language = m_document == nullptr ? QString() : m_document->shownLanguage();
    const bool hasGuides = m_area->send(SCI_GETINDENTATIONGUIDES) != SC_IV_NONE;
    // Showing tells that the text area changed, which brings us here again.
    if (m_isKnown && place == m_place && language == m_language && hasGuides == m_hasGuides)
        return;
    m_isKnown = true;
    m_place = place;
    m_language = language;
    m_hasGuides = hasGuides;
    m_turn.stop();
    m_search.reset();
    if (!place) {
        clear();
        return;
    }
    m_search.emplace(m_area, *place);
    goOn(firstTurn);
}

void BracketLight::goOn(int milliseconds)
{
    if (!m_search)
        return;
    if (m_search->goOn(QDeadlineTimer(milliseconds))) {
        show();
        return;
    }
    clear();  // what belongs to another caret
    m_turn.start(0);
}

void BracketLight::show()
{
    const std::optional<Position> partner = m_search->partner();
    m_search.reset();
    m_isShown = true;
    if (partner) {
        m_area->send(SCI_SETHIGHLIGHTGUIDE, static_cast<uptr_t>(m_hasGuides ? guideFor(*m_place, *partner) : 0));
        BracketLook::of(m_area)->lightPair(*m_place, *partner);
    } else {
        m_area->send(SCI_SETHIGHLIGHTGUIDE, 0);
        BracketLook::of(m_area)->lightAlone(*m_place);
    }
}

void BracketLight::clear()
{
    if (!m_isShown)
        return;
    m_isShown = false;
    m_area->send(SCI_SETHIGHLIGHTGUIDE, 0);
    BracketLook::of(m_area)->clear();
}

// The column of the one that stands further to the left; 0: no guide stands there.
std::ptrdiff_t BracketLight::guideFor(Position one, Position other) const
{
    constexpr Position longest = 10'000;  // bytes before it in its line: no guide stands that far
    std::ptrdiff_t column = -1;
    for (const Position place : {one, other}) {
        const Position line = m_area->send(SCI_LINEFROMPOSITION, static_cast<uptr_t>(place));
        if (place - m_area->send(SCI_POSITIONFROMLINE, static_cast<uptr_t>(line)) > longest)
            continue;
        const std::ptrdiff_t its = m_area->send(SCI_GETCOLUMN, static_cast<uptr_t>(place));
        column = column < 0 ? its : std::min(column, its);
    }
    return std::max<std::ptrdiff_t>(column, 0);
}

} // namespace chrono_text
