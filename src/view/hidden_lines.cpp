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

#include "view/hidden_lines.h"

#include "search/text_search.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <algorithm>

// --- Version ------------------------------------------------------------
// hidden_lines.cpp 0.2.83

// --- Version history ----------------------------------------------------
// v0.2.83: The same lines hidden in both areas of tabs
// v0.2.80: Initial release

namespace chrono_text {

namespace {

using Scintilla::sptr_t;
using Scintilla::uptr_t;

uptr_t number(sptr_t value)
{
    return static_cast<uptr_t>(value);
}

constexpr sptr_t mask = (1 << HiddenLines::beginMarker) | (1 << HiddenLines::endMarker);

} // namespace

HiddenLines *HiddenLines::of(ScintillaEditBase *area)
{
    auto *own = area->findChild<HiddenLines *>(Qt::FindDirectChildrenOnly);
    return own != nullptr ? own : new HiddenLines(area);
}

HiddenLines::HiddenLines(ScintillaEditBase *area)
    : QObject(area)
    , m_area(area)
{
    // A click on a sign to fold tells nothing, but the text is drawn after it.
    connect(area, &ScintillaEditBase::painted, this, &HiddenLines::hideAgain, Qt::QueuedConnection);
    connect(area, &ScintillaEditBase::updateUi, this, [this] {
        if (!m_hasAny)
            return;
        // The caret got there, by Undo for example.
        const Line line = m_area->send(SCI_LINEFROMPOSITION, number(m_area->send(SCI_GETCURRENTPOS)));
        show(line, line);
    });
    // The marks belong to the text: another text area with the same text hides and shows the same lines.
    connect(area, &ScintillaEditBase::modified, this, [this](Scintilla::ModificationFlags type) {
        if (m_isMarking || m_waits || !Scintilla::FlagSet(type, Scintilla::ModificationFlags::ChangeMarker))
            return;
        m_waits = true;
        QMetaObject::invokeMethod(this, &HiddenLines::takeMarks, Qt::QueuedConnection);
    });
    // A second text area, whose text has hidden lines already.
    if (!blocks().empty()) {
        m_waits = true;
        QMetaObject::invokeMethod(this, &HiddenLines::takeMarks, Qt::QueuedConnection);
    }
}

void HiddenLines::takeMarks()
{
    m_waits = false;
    const std::vector<Block> all = blocks();
    if (all.empty() && !m_hasAny)
        return;
    m_hasAny = !all.empty();
    const auto isIn = [&all](Line line) { return std::any_of(all.begin(), all.end(), [line](const Block &block) { return line >= block.first && line <= block.last; }); };
    // What was hidden before and is no longer.
    const Line count = m_area->send(SCI_GETLINECOUNT);
    for (Line line = 0; m_area->send(SCI_GETALLLINESVISIBLE) == 0 && line < count; ++line) {
        if (m_area->send(SCI_GETLINEVISIBLE, number(line)) == 0 && !isIn(line))
            unhide({line, line});
    }
    const Line caret = m_area->send(SCI_LINEFROMPOSITION, number(m_area->send(SCI_GETCURRENTPOS)));
    for (const Block &block : all) {
        if (caret >= block.first && caret <= block.last)
            m_area->send(SCI_SETEMPTYSELECTION, number(m_area->send(SCI_GETLINEENDPOSITION, number(block.first - 1))));
    }
    hideAgain();
    emit changed();
}

std::vector<HiddenLines::Block> HiddenLines::blocks() const
{
    std::vector<Block> found;
    Line begin = -1;
    for (Line line = m_area->send(SCI_MARKERNEXT, 0, mask); line >= 0; line = m_area->send(SCI_MARKERNEXT, number(line + 1), mask)) {
        const sptr_t marks = m_area->send(SCI_MARKERGET, number(line));
        if ((marks & (1 << endMarker)) != 0 && begin >= 0 && line - begin > 1)
            found.push_back({begin + 1, line - 1});
        begin = (marks & (1 << beginMarker)) != 0 ? line : -1;
    }
    return found;
}

void HiddenLines::mark(const std::vector<Block> &blocks)
{
    m_isMarking = true;
    m_area->send(SCI_MARKERDELETEALL, beginMarker);
    m_area->send(SCI_MARKERDELETEALL, endMarker);
    for (const Block &block : blocks) {
        m_area->send(SCI_MARKERADD, number(block.first - 1), beginMarker);
        m_area->send(SCI_MARKERADD, number(block.last + 1), endMarker);
    }
    m_isMarking = false;
    m_hasAny = !blocks.empty();
    emit changed();
}

void HiddenLines::hideSelected()
{
    const Line lastLine = m_area->send(SCI_GETLINECOUNT) - 1;
    std::vector<Block> all = blocks();
    const std::size_t before = all.size();
    const auto add = [&](sptr_t start, sptr_t end) {
        const Line first = std::max<Line>(1, m_area->send(SCI_LINEFROMPOSITION, number(start)));
        Line last = m_area->send(SCI_LINEFROMPOSITION, number(end));
        if (end > start && m_area->send(SCI_POSITIONFROMLINE, number(last)) == end)
            --last;  // nothing of this line is selected
        last = std::min(last, lastLine - 1);
        if (first <= last)
            all.push_back({first, last});
    };
    const std::vector<text_search::Range> selected = text_search::selections(m_area);
    for (const text_search::Range &range : selected)
        add(range.start, range.end);
    const sptr_t caret = m_area->send(SCI_GETCURRENTPOS);
    if (selected.empty())
        add(caret, caret);
    if (all.size() == before)
        return;
    // Those that touch become one.
    std::sort(all.begin(), all.end(), [](const Block &one, const Block &other) { return one.first < other.first; });
    std::vector<Block> joined;
    for (const Block &block : all) {
        if (!joined.empty() && block.first <= joined.back().last + 1)
            joined.back().last = std::max(joined.back().last, block.last);
        else
            joined.push_back(block);
    }
    mark(joined);
    hideAgain();
    // The caret goes to the line above, which can be seen.
    const Line line = m_area->send(SCI_LINEFROMPOSITION, number(caret));
    for (const Block &block : joined) {
        if (line >= block.first && line <= block.last)
            m_area->send(SCI_SETEMPTYSELECTION, number(m_area->send(SCI_GETLINEENDPOSITION, number(block.first - 1))));
    }
    if (m_area->send(SCI_GETSELECTIONEMPTY) == 0)
        m_area->send(SCI_SETEMPTYSELECTION, number(m_area->send(SCI_GETCURRENTPOS)));
}

void HiddenLines::hideAgain()
{
    if (!m_hasAny)
        return;
    const std::vector<Block> all = blocks();
    for (const Block &block : all) {
        // As many lines of the screen before them as behind them: none of them shows.
        if (m_area->send(SCI_VISIBLEFROMDOCLINE, number(block.first)) != m_area->send(SCI_VISIBLEFROMDOCLINE, number(block.last + 1)))
            m_area->send(SCI_HIDELINES, number(block.first), block.last);
    }
    if (all.empty())
        mark({});  // the lines around them are gone
}

void HiddenLines::unhide(const Block &block)
{
    // Not what is inside a folded part.
    for (Line line = block.first; line <= block.last; ++line) {
        bool isFolded = false;
        for (Line parent = m_area->send(SCI_GETFOLDPARENT, number(line)); parent >= 0 && !isFolded; parent = m_area->send(SCI_GETFOLDPARENT, number(parent)))
            isFolded = m_area->send(SCI_GETFOLDEXPANDED, number(parent)) == 0;
        if (!isFolded)
            m_area->send(SCI_SHOWLINES, number(line), line);
    }
}

bool HiddenLines::showAt(Line line)
{
    if ((m_area->send(SCI_MARKERGET, number(line)) & mask) == 0)
        return false;
    std::vector<Block> left;
    for (const Block &block : blocks()) {
        if (block.first - 1 == line || block.last + 1 == line)
            unhide(block);
        else
            left.push_back(block);
    }
    mark(left);
    return true;
}

void HiddenLines::show(Line first, Line last)
{
    if (!m_hasAny)
        return;
    std::vector<Block> left;
    const std::vector<Block> all = blocks();
    for (const Block &block : all) {
        if (block.first <= last && block.last >= first)
            unhide(block);
        else
            left.push_back(block);
    }
    if (left.size() != all.size())
        mark(left);
}

} // namespace chrono_text
