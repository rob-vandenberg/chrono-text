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

#include "documents/bookmarks.h"
#include "documents/document.h"
#include "documents/document_tabs.h"
#include "marks/marker.h"
#include "search/finder.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

// --- Version ------------------------------------------------------------
// finder_mark.cpp 0.2.107

// --- Version history ----------------------------------------------------
// v0.2.107: The marks of a macro are recorded and played
// v0.2.94: Initial release

namespace chrono_text {

// The tab Mark of the window.

void Finder::markAll()
{
    ScintillaEditBase *text = area();
    if (text == nullptr)
        return;
    if (m_options.text.isEmpty()) {
        m_window->startTyping();
        return;
    }
    remember();
    stopSearching();
    clearResult();
    const text_search::Query query = text_search::queryFor(m_options);
    if (refusesExpression(query))
        return;
    note(SearchStep::Action::MarkAll);
    m_marker->start(m_tabs->current(), {.query = query, .ranges = chosenRanges(text), .kind = text_marks::ofFind, .hasBookmarks = m_options.hasBookmarks,
                                        .purges = m_options.purgesMarks, .palette = m_markColors()});
    if (m_marker->isMarking())
        showResult(ResultLine::Kind::Information, tr("Mark: marking... Esc stops it."));
}

void Finder::showMarked(qint64 matches)
{
    showResult(ResultLine::Kind::Information, countText(tr("Mark: %1"), matches));
}

void Finder::clearMarks()
{
    ScintillaEditBase *text = area();
    if (text == nullptr)
        return;
    note(SearchStep::Action::ClearMarks);
    stopSearching();
    clearResult();
    const bool isInSelection = m_options.isInSelection && text_search::hasSelection(text);
    const std::vector<text_search::Range> ranges = isInSelection ? text_search::selections(text) : std::vector<text_search::Range>();
    text_marks::clear(text, text_marks::ofFind, ranges, m_markColors());
    if (m_options.hasBookmarks && !isInSelection)
        bookmarks::clear(text);
    if (m_options.hasBookmarks) {
        const auto lineOf = [text](text_search::Position place) { return text->send(SCI_LINEFROMPOSITION, static_cast<Scintilla::uptr_t>(place)); };
        for (const text_search::Range &range : ranges) {
            for (bookmarks::Line line = lineOf(range.start); line <= lineOf(range.end - 1); ++line)
                text->send(SCI_MARKERDELETE, static_cast<Scintilla::uptr_t>(line), bookmarks::marker);
        }
    }
    emit m_tabs->current()->marksChanged();
}

void Finder::copyMarks()
{
    if (area() == nullptr)
        return;
    note(SearchStep::Action::CopyMarks);
    text_marks::copy(area(), {text_marks::ofFind});
}

} // namespace chrono_text
