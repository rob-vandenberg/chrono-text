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

#include "search/brackets.h"

#include "search/text_search.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <algorithm>
#include <optional>
#include <string_view>

// --- Version ------------------------------------------------------------
// brackets.cpp 0.2.69

// --- Version history ----------------------------------------------------
// v0.2.69: Initial release

namespace chrono_text {

namespace brackets {

namespace {

using text_search::Position;

struct Pair {
    Position here = 0;
    Position partner = 0;
};

std::optional<Pair> pairAtCaret(ScintillaEditBase *area)
{
    constexpr std::string_view signs = "()[]{}";
    const Position caret = area->send(SCI_GETCURRENTPOS);
    for (const Position place : {caret - 1, caret}) {
        if (place < 0 || place >= area->send(SCI_GETLENGTH))
            continue;
        const auto at = static_cast<Scintilla::uptr_t>(place);
        if (signs.find(static_cast<char>(area->send(SCI_GETCHARAT, at))) == std::string_view::npos)
            continue;
        // Text that was never in view has no colours yet, and then every bracket would count.
        if (const auto coloured = area->send(SCI_GETENDSTYLED); coloured < area->send(SCI_GETLENGTH))
            area->send(SCI_COLOURISE, static_cast<Scintilla::uptr_t>(coloured), -1);
        if (const Position partner = area->send(SCI_BRACEMATCH, at); partner >= 0)
            return Pair{place, partner};
    }
    return std::nullopt;
}

} // namespace

void goToPartner(ScintillaEditBase *area)
{
    if (const auto pair = pairAtCaret(area))
        text_search::select(area, {pair->partner + 1, pair->partner + 1});
}

void selectBetween(ScintillaEditBase *area)
{
    if (const auto pair = pairAtCaret(area))
        text_search::select(area, {std::min(pair->here, pair->partner), std::max(pair->here, pair->partner) + 1});
}

} // namespace brackets

} // namespace chrono_text
