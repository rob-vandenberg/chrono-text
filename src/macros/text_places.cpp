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

#include "text_places.h"

#include <Scintilla.h>
#include <ScintillaEditBase.h>

#include <algorithm>

// --- Version ------------------------------------------------------------
// text_places.cpp 0.2.106

// --- Version history ----------------------------------------------------
// v0.2.106: Initial release

namespace chrono_text {

namespace text_places {

namespace {

sptr_t ask(ScintillaEditBase *textArea, unsigned int message, sptr_t number)
{
    return textArea->send(message, static_cast<uptr_t>(number));
}

// Never inside a character.
sptr_t inText(ScintillaEditBase *textArea, sptr_t position)
{
    const sptr_t end = textArea->send(SCI_GETLENGTH);
    const sptr_t place = std::clamp<sptr_t>(position, 0, end);
    return place == end ? end : ask(textArea, SCI_POSITIONBEFORE, ask(textArea, SCI_POSITIONAFTER, place));
}

} // namespace

MacroStep of(ScintillaEditBase *textArea)
{
    MacroStep step;
    step.isColumn = textArea->send(SCI_SELECTIONISRECTANGLE) != 0;
    if (step.isColumn) {
        step.carets.append({textArea->send(SCI_GETRECTANGULARSELECTIONANCHOR), textArea->send(SCI_GETRECTANGULARSELECTIONCARET)});
        return step;
    }
    // The main one last: so it is the main one again.
    const sptr_t count = textArea->send(SCI_GETSELECTIONS);
    const sptr_t main = textArea->send(SCI_GETMAINSELECTION);
    for (sptr_t each = 1; each <= count; ++each) {
        const sptr_t place = (main + each) % count;
        step.carets.append({ask(textArea, SCI_GETSELECTIONNANCHOR, place), ask(textArea, SCI_GETSELECTIONNCARET, place)});
    }
    return step;
}

void show(ScintillaEditBase *textArea, const MacroStep &step)
{
    bool isFirst = true;
    for (const MacroStep::Place &place : step.carets) {
        const sptr_t anchor = inText(textArea, place.anchor);
        const sptr_t caret = inText(textArea, place.caret);
        if (step.isColumn) {
            ask(textArea, SCI_SETRECTANGULARSELECTIONANCHOR, anchor);
            ask(textArea, SCI_SETRECTANGULARSELECTIONCARET, caret);
            break;
        }
        textArea->send(isFirst ? SCI_SETSELECTION : SCI_ADDSELECTION, static_cast<uptr_t>(caret), anchor);
        isFirst = false;
    }
    textArea->send(SCI_SCROLLCARET);
    textArea->send(SCI_CHOOSECARETX);
}

} // namespace text_places

} // namespace chrono_text
