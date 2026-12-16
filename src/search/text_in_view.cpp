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

#include "search/text_in_view.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <algorithm>

// --- Version ------------------------------------------------------------
// text_in_view.cpp 0.2.71

// --- Version history ----------------------------------------------------
// v0.2.71: Initial release

namespace chrono_text {

namespace text_search {

namespace {

constexpr Position longLine = 4096;  // bytes

} // namespace

std::vector<Range> partsInView(ScintillaEditBase *area)
{
    const auto ask = [area](unsigned int message, Position first = 0, Position second = 0) {
        return area->send(message, static_cast<Scintilla::uptr_t>(first), second);
    };
    // The parts of the text in view, from the top down: whole lines, joined when they follow each other.
    std::vector<Range> parts;
    const Position firstRow = ask(SCI_GETFIRSTVISIBLELINE);
    const Position rows = ask(SCI_LINESONSCREEN) + 1;
    const Position height = std::max<Position>(ask(SCI_TEXTHEIGHT), 1);
    const Position lineCount = ask(SCI_GETLINECOUNT);
    Position lastLine = -1;
    for (Position row = 0; row < rows; ++row) {
        const Position line = ask(SCI_DOCLINEFROMVISIBLE, firstRow + row);
        if (line >= lineCount)
            break;
        Range part{ask(SCI_POSITIONFROMLINE, line), ask(SCI_GETLINEENDPOSITION, line)};
        const bool isLong = part.end - part.start > longLine;
        if (line == lastLine && !isLong)
            continue;
        if (isLong) {
            const Position y = row * height;
            const Range seen{ask(SCI_POSITIONFROMPOINT, 0, y), ask(SCI_POSITIONFROMPOINT, area->viewport()->width(), y)};
            part = {std::max(part.start, seen.start), std::min(part.end, seen.end + 1)};
        } else if (line + 1 < lineCount) {
            part.end = ask(SCI_POSITIONFROMLINE, line + 1);  // the line ending can belong to a match
        }
        lastLine = line;
        if (!parts.empty() && part.start <= parts.back().end)
            parts.back().end = std::max(parts.back().end, part.end);
        else
            parts.push_back(part);
    }
    return parts;
}

} // namespace text_search

} // namespace chrono_text
