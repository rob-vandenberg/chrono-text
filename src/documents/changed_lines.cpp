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

#include "documents/changed_lines.h"

#include "search/text_search.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

// --- Version ------------------------------------------------------------
// changed_lines.cpp 0.2.125

// --- Version history ----------------------------------------------------
// v0.2.125: goToNext and goToPrevious tell whether they found one
// v0.2.92: Text that comes from the file
// v0.2.70: Initial release

namespace chrono_text {

namespace changed_lines {

namespace {

using Scintilla::sptr_t;
using Scintilla::uptr_t;

constexpr sptr_t mask = (1 << SC_MARKNUM_HISTORY_REVERTED_TO_ORIGIN) | (1 << SC_MARKNUM_HISTORY_SAVED) | (1 << SC_MARKNUM_HISTORY_MODIFIED)
                        | (1 << SC_MARKNUM_HISTORY_REVERTED_TO_MODIFIED);
// The markers are always on: the commands find the lines by them. Whether they can be seen is up to the margin.
constexpr uptr_t always = SC_CHANGE_HISTORY_ENABLED | SC_CHANGE_HISTORY_MARKERS;

bool isChanged(ScintillaEditBase *area, sptr_t line)
{
    return (area->send(SCI_MARKERGET, static_cast<uptr_t>(line)) & mask) != 0;
}

sptr_t lineOfCaret(ScintillaEditBase *area)
{
    return area->send(SCI_LINEFROMPOSITION, static_cast<uptr_t>(area->send(SCI_GETCURRENTPOS)));
}

// The first line of a block.
bool startsBlock(ScintillaEditBase *area, sptr_t line)
{
    return isChanged(area, line) && (line == 0 || !isChanged(area, line - 1));
}

void goTo(ScintillaEditBase *area, sptr_t line)
{
    const sptr_t place = area->send(SCI_POSITIONFROMLINE, static_cast<uptr_t>(line));
    text_search::select(area, {place, place});
}

} // namespace

void restart(ScintillaEditBase *area)
{
    const auto shown = static_cast<uptr_t>(area->send(SCI_GETCHANGEHISTORY));
    area->send(SCI_EMPTYUNDOBUFFER);
    area->send(SCI_SETCHANGEHISTORY, SC_CHANGE_HISTORY_DISABLED);
    area->send(SCI_SETCHANGEHISTORY, shown | always);
}

void takeFromFile(ScintillaEditBase *area, const std::function<void()> &change)
{
    // The changed lines go first: for each change they look for its step in Undo, also when it keeps none, and the program would crash.
    const auto shown = static_cast<uptr_t>(area->send(SCI_GETCHANGEHISTORY));
    area->send(SCI_EMPTYUNDOBUFFER);
    area->send(SCI_SETCHANGEHISTORY, SC_CHANGE_HISTORY_DISABLED);
    area->send(SCI_SETUNDOCOLLECTION, 0);
    change();
    area->send(SCI_SETUNDOCOLLECTION, 1);
    area->send(SCI_EMPTYUNDOBUFFER);
    area->send(SCI_SETCHANGEHISTORY, shown | always);
}

void showInText(ScintillaEditBase *area, bool isShown)
{
    area->send(SCI_SETCHANGEHISTORY, always | (isShown ? SC_CHANGE_HISTORY_INDICATORS : 0));
}

bool goToNext(ScintillaEditBase *area)
{
    const sptr_t count = area->send(SCI_GETLINECOUNT);
    const sptr_t here = lineOfCaret(area);
    for (sptr_t step = 1; step <= count; ++step) {
        const sptr_t line = (here + step) % count;
        if (startsBlock(area, line)) {
            goTo(area, line);
            return true;
        }
    }
    return false;
}

bool goToPrevious(ScintillaEditBase *area)
{
    const sptr_t count = area->send(SCI_GETLINECOUNT);
    sptr_t here = lineOfCaret(area);
    // The block with the caret isn't the previous one.
    while (here > 0 && isChanged(area, here) && isChanged(area, here - 1))
        --here;
    for (sptr_t step = 1; step <= count; ++step) {
        const sptr_t line = (here - step + count) % count;
        if (startsBlock(area, line)) {
            goTo(area, line);
            return true;
        }
    }
    return false;
}

bool hasAny(ScintillaEditBase *area)
{
    const sptr_t count = area->send(SCI_GETLINECOUNT);
    for (sptr_t line = 0; line < count; ++line) {
        if (isChanged(area, line))
            return true;
    }
    return false;
}

} // namespace changed_lines

} // namespace chrono_text
