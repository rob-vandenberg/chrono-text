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

#include "highlights/partner_search.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <algorithm>
#include <string_view>

// --- Version ------------------------------------------------------------
// partner_search.cpp 0.2.95

// --- Version history ----------------------------------------------------
// v0.2.95: Initial release

namespace chrono_text {

namespace {

using Scintilla::uptr_t;
using text_search::Position;

constexpr std::string_view openers = "([{";
constexpr std::string_view closers = ")]}";
constexpr Position readAtOnce = 1 << 18;      // bytes
constexpr Position coloredAtOnce = 1 << 14;   // giving colors takes much longer

} // namespace

bool PartnerSearch::isBracket(char sign)
{
    return openers.find(sign) != std::string_view::npos || closers.find(sign) != std::string_view::npos;
}

PartnerSearch::PartnerSearch(ScintillaEditBase *area, Position place)
    : m_area(area)
    , m_place(place)
    , m_own(static_cast<char>(area->send(SCI_GETCHARAT, static_cast<uptr_t>(place))))
{
    const std::size_t closer = closers.find(m_own);
    m_isBackward = closer != std::string_view::npos;
    m_other = m_isBackward ? openers[closer] : closers[openers.find(m_own)];
    m_next = m_isBackward ? place : place + 1;
}

bool PartnerSearch::hasColors(Position end, const QDeadlineTimer &until)
{
    for (Position colored = m_area->send(SCI_GETENDSTYLED); colored < end; colored = m_area->send(SCI_GETENDSTYLED)) {
        if (until.hasExpired())
            return false;
        // A language reads whole lines.
        const Position from = m_area->send(SCI_POSITIONFROMLINE, static_cast<uptr_t>(m_area->send(SCI_LINEFROMPOSITION, static_cast<uptr_t>(colored))));
        const Position step = std::max(coloredAtOnce, colored - from);  // larger and larger in one long line, which starts again each time
        m_area->send(SCI_COLOURISE, static_cast<uptr_t>(from), std::min(colored + step, m_area->send(SCI_GETLENGTH)));
        if (m_area->send(SCI_GETENDSTYLED) <= colored)
            break;  // this text has no colors
    }
    return true;
}

bool PartnerSearch::goOn(const QDeadlineTimer &until)
{
    const Position length = m_area->send(SCI_GETLENGTH);
    while (!m_isReady) {
        if (m_style < 0) {
            if (!hasColors(m_place + 1, until))
                return false;
            m_style = m_area->send(SCI_GETSTYLEINDEXAT, static_cast<uptr_t>(m_place));
        }
        if (m_isBackward ? m_next <= 0 : m_next >= length) {
            m_isReady = true;
            break;
        }
        const text_search::Range part = m_isBackward ? text_search::Range{std::max<Position>(m_next - readAtOnce, 0), m_next}
                                                     : text_search::Range{m_next, std::min(m_next + readAtOnce, length)};
        if (!hasColors(part.end, until))
            return false;
        lookIn(part);
        m_next = m_isBackward ? part.start : part.end;
        if (!m_isReady && until.hasExpired())
            return false;
    }
    return true;
}

void PartnerSearch::lookIn(const text_search::Range &part)
{
    const char *bytes = text_search::textIn(m_area, part).bytes;
    const Position size = part.end - part.start;
    for (Position step = 0; step < size; ++step) {
        const Position at = m_isBackward ? size - 1 - step : step;
        const char sign = bytes[at];
        if (sign != m_own && sign != m_other)
            continue;
        if (m_area->send(SCI_GETSTYLEINDEXAT, static_cast<uptr_t>(part.start + at)) != m_style)
            continue;
        m_open += sign == m_own ? 1 : -1;
        if (m_open == 0) {
            m_partner = part.start + at;
            m_isReady = true;
            return;
        }
    }
}

} // namespace chrono_text
