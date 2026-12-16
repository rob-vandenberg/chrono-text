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

#include "documents/character_pair.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QByteArrayView>

#include <algorithm>

// --- Version ------------------------------------------------------------
// character_pair.cpp 0.2.77

// --- Version history ----------------------------------------------------
// v0.2.77: Initial release

namespace chrono_text {

std::optional<text_search::Range> betweenCharacters(ScintillaEditBase *area, const CharacterPair &pair, text_search::Position place)
{
    const QByteArray opening = pair.opening.toUtf8();
    const QByteArray closing = pair.closing.toUtf8();
    if (opening.isEmpty() || closing.isEmpty())
        return std::nullopt;
    const bool isSame = opening == closing;
    text_search::Position first = 0;
    text_search::Position last = area->send(SCI_GETLENGTH);
    if (isSame || !pair.crossesLines) {
        const auto line = static_cast<Scintilla::uptr_t>(area->send(SCI_LINEFROMPOSITION, static_cast<Scintilla::uptr_t>(place)));
        first = area->send(SCI_POSITIONFROMLINE, line);
        last = area->send(SCI_GETLINEENDPOSITION, line);
    }
    const QByteArrayView text(reinterpret_cast<const char *>(area->send(SCI_GETCHARACTERPOINTER)), last);

    text_search::Position start = place;
    for (int depth = 0;; --start) {
        if (start <= first)
            return std::nullopt;
        const QByteArrayView before = text.first(start);
        if (before.endsWith(opening) && start - opening.size() >= first && depth-- == 0)
            break;
        if (!isSame && before.endsWith(closing))
            ++depth;
    }
    text_search::Position end = place;
    for (int depth = 0;; ++end) {
        if (end >= last)
            return std::nullopt;
        const QByteArrayView behind = text.sliced(end);
        if (behind.startsWith(closing) && depth-- == 0)
            break;
        if (!isSame && behind.startsWith(opening))
            ++depth;
    }
    return text_search::Range{start, end};
}

} // namespace chrono_text
