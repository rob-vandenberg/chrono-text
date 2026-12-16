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

#pragma once

#include "search/text_search.h"

#include <QDeadlineTimer>

#include <optional>

class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// partner_search.h 0.2.95

// --- Version history ----------------------------------------------------
// v0.2.95: Initial release

namespace chrono_text {

// Looks for the bracket that belongs to the one at a place, in turns, so that nothing waits for it in a large text. Brackets belong together as for
// Go to Matching Brace: only with the same color. The text may not change meanwhile.
class PartnerSearch
{
public:
    static bool isBracket(char sign);

    // `place`: of a bracket.
    PartnerSearch(ScintillaEditBase *area, text_search::Position place);

    // Goes on until this time; false: it isn't ready yet.
    bool goOn(const QDeadlineTimer &until);
    // Once it is ready; none: it has no partner.
    std::optional<text_search::Position> partner() const { return m_partner; }

private:
    // Gives the text up to `end` its colors; false when that takes longer.
    bool hasColors(text_search::Position end, const QDeadlineTimer &until);
    void lookIn(const text_search::Range &part);

    ScintillaEditBase *m_area;
    text_search::Position m_place;
    text_search::Position m_next;  // where the part starts that comes next, or ends when it goes back
    char m_own;
    char m_other;
    bool m_isBackward;
    std::ptrdiff_t m_style = -1;
    std::ptrdiff_t m_open = 1;  // brackets that wait for a partner
    bool m_isReady = false;
    std::optional<text_search::Position> m_partner;
};

} // namespace chrono_text
