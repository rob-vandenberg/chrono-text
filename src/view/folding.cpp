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

#include "view/folding.h"

#include "search/wait_cursor.h"
#include "view/hidden_lines.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <algorithm>

// --- Version ------------------------------------------------------------
// folding.cpp 0.2.80

// --- Version history ----------------------------------------------------
// v0.2.80: Initial release

namespace chrono_text {

namespace folding {

namespace {

using Scintilla::sptr_t;
using Scintilla::uptr_t;

uptr_t number(sptr_t value)
{
    return static_cast<uptr_t>(value);
}

// Not every language tells the text area what was set for it.
constexpr const char *canFoldName = "canFold";

// Every line has its depth only when the language has gone through the whole text.
void knowAll(ScintillaEditBase *area)
{
    if (area->send(SCI_GETENDSTYLED) < area->send(SCI_GETLENGTH))
        area->send(SCI_COLOURISE, 0, -1);
}

bool isHead(ScintillaEditBase *area, Line line)
{
    return (area->send(SCI_GETFOLDLEVEL, number(line)) & SC_FOLDLEVELHEADERFLAG) != 0;
}

bool isOpen(ScintillaEditBase *area, Line line)
{
    return area->send(SCI_GETFOLDEXPANDED, number(line)) != 0;
}

// A caret in a part that was folded goes to its first line, which can be seen.
void finish(ScintillaEditBase *area)
{
    Line line = area->send(SCI_LINEFROMPOSITION, number(area->send(SCI_GETCURRENTPOS)));
    const Line before = line;
    while (line >= 0 && area->send(SCI_GETLINEVISIBLE, number(line)) == 0)
        line = area->send(SCI_GETFOLDPARENT, number(line));
    if (line >= 0 && line != before)
        area->send(SCI_SETEMPTYSELECTION, number(area->send(SCI_POSITIONFROMLINE, number(line))));
    HiddenLines::of(area)->hideAgain();
}

// The text at the top of the window stays there as far as it can.
class SameTop
{
public:
    explicit SameTop(ScintillaEditBase *area) : m_area(area), m_line(area->send(SCI_DOCLINEFROMVISIBLE, number(area->send(SCI_GETFIRSTVISIBLELINE)))) {}
    ~SameTop()
    {
        m_area->send(SCI_SETFIRSTVISIBLELINE, number(m_area->send(SCI_VISIBLEFROMDOCLINE, number(m_line))));
        // The caret was in view or is now at the head of what was folded.
        m_area->send(SCI_SCROLLCARET);
    }
    SameTop(const SameTop &) = delete;
    SameTop &operator=(const SameTop &) = delete;

private:
    ScintillaEditBase *m_area;
    sptr_t m_line;
};

bool isLarge(ScintillaEditBase *area)
{
    constexpr sptr_t large = 5'000'000;
    return area->send(SCI_GETLENGTH) > large;
}

} // namespace

bool canFold(const ScintillaEditBase *area)
{
    return area->property(canFoldName).toBool();
}

void setCanFold(ScintillaEditBase *area, bool canFold)
{
    area->setProperty(canFoldName, canFold);
}

void all(ScintillaEditBase *area, Action action, bool isSwitch)
{
    if (!canFold(area))
        return;
    const WaitCursor cursor(isLarge(area));
    const SameTop top(area);
    knowAll(area);
    bool isFold = action == Action::Fold;
    if (isSwitch) {
        bool hasOpen = false;
        bool hasHead = false;
        const Line count = area->send(SCI_GETLINECOUNT);
        for (Line line = 0; line < count && !hasOpen; ++line) {
            const bool head = isHead(area, line);
            hasHead = hasHead || head;
            hasOpen = head && isOpen(area, line);
        }
        const bool isDone = isFold ? hasHead && !hasOpen : foldedLines(area).empty();
        isFold = isDone ? !isFold : isFold;
    }
    area->send(SCI_FOLDALL, isFold ? SC_FOLDACTION_CONTRACT | SC_FOLDACTION_CONTRACT_EVERY_LEVEL : SC_FOLDACTION_EXPAND);
    finish(area);
}

void current(ScintillaEditBase *area, Action action, bool isSwitch)
{
    if (!canFold(area))
        return;
    const Line caret = area->send(SCI_LINEFROMPOSITION, number(area->send(SCI_GETCURRENTPOS)));
    area->send(SCI_COLOURISE, number(area->send(SCI_GETENDSTYLED)), area->send(SCI_GETLINEENDPOSITION, number(caret)));
    const Line line = isHead(area, caret) ? caret : area->send(SCI_GETFOLDPARENT, number(caret));
    if (line < 0)
        return;
    const bool isFold = isSwitch ? isOpen(area, line) : action == Action::Fold;
    area->send(SCI_FOLDLINE, number(line), isFold ? SC_FOLDACTION_CONTRACT : SC_FOLDACTION_EXPAND);
    finish(area);
}

void level(ScintillaEditBase *area, int depth, Action action, bool isSwitch)
{
    if (!canFold(area))
        return;
    const WaitCursor cursor(isLarge(area));
    const SameTop top(area);
    knowAll(area);
    std::vector<Line> heads;
    const Line count = area->send(SCI_GETLINECOUNT);
    for (Line line = 0; line < count; ++line) {
        const sptr_t found = area->send(SCI_GETFOLDLEVEL, number(line));
        if ((found & SC_FOLDLEVELHEADERFLAG) != 0 && (found & SC_FOLDLEVELNUMBERMASK) - SC_FOLDLEVELBASE == depth - 1)
            heads.push_back(line);
    }
    bool isFold = action == Action::Fold;
    const auto isDone = [area, isFold](Line line) { return isOpen(area, line) != isFold; };
    if (isSwitch && std::all_of(heads.begin(), heads.end(), isDone))
        isFold = !isFold;
    for (const Line line : heads)
        area->send(SCI_FOLDLINE, number(line), isFold ? SC_FOLDACTION_CONTRACT : SC_FOLDACTION_EXPAND);
    finish(area);
}

std::vector<Line> foldedLines(ScintillaEditBase *area)
{
    std::vector<Line> lines;
    for (Line line = area->send(SCI_CONTRACTEDFOLDNEXT, 0); line >= 0; line = area->send(SCI_CONTRACTEDFOLDNEXT, number(line + 1)))
        lines.push_back(line);
    return lines;
}

void foldLines(ScintillaEditBase *area, const std::vector<Line> &lines)
{
    if (lines.empty() || !canFold(area))
        return;
    const Line count = area->send(SCI_GETLINECOUNT);
    const Line last = std::min(lines.back(), count - 1);
    if (const sptr_t end = area->send(SCI_GETLINEENDPOSITION, number(last)); area->send(SCI_GETENDSTYLED) < end)
        area->send(SCI_COLOURISE, 0, end);
    for (const Line line : lines) {
        if (line >= 0 && line < count && isHead(area, line))
            area->send(SCI_FOLDLINE, number(line), SC_FOLDACTION_CONTRACT);
    }
}

} // namespace folding

} // namespace chrono_text
