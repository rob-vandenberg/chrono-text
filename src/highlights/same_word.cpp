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

#include "highlights/same_word.h"

#include "documents/document.h"
#include "documents/document_tabs.h"
#include "search/match_background.h"
#include "search/text_search.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

// --- Version ------------------------------------------------------------
// same_word.cpp 0.2.92

// --- Version history ----------------------------------------------------
// v0.2.92: Not in a large file
// v0.2.83: The same word in the other area
// v0.2.71: Initial release

namespace chrono_text {

namespace {

using text_search::Range;

constexpr text_search::Position longest = 2000;  // bytes: nobody looks for the same of a longer text

bool isWord(ScintillaEditBase *area, const Range &range)
{
    const auto start = static_cast<Scintilla::uptr_t>(range.start);
    return area->send(SCI_WORDENDPOSITION, start, 1) == range.end
           && area->send(SCI_WORDSTARTPOSITION, static_cast<Scintilla::uptr_t>(range.end), 1) == range.start;
}

} // namespace

SameWord::SameWord(DocumentTabs *tabs, TextStyler *styler, std::function<SearchOptions()> findOptions, QObject *parent)
    : QObject(parent)
    , m_tabs(tabs)
    , m_findOptions(std::move(findOptions))
    , m_background(new MatchBackground(tabs, styler, this, indicator, QStringLiteral("Smart Highlighting")))
    , m_other(new MatchBackground(tabs, styler, this, otherIndicator, QStringLiteral("Smart Highlighting"), DocumentTabs::Which::Other))
{
    connect(m_tabs, &DocumentTabs::currentChanged, this, &SameWord::follow);
    follow();
}

void SameWord::setRules(const HighlightRules &rules)
{
    m_rules = rules;
    update();
}

void SameWord::follow()
{
    disconnect(m_following);
    if (m_tabs->current() != nullptr)
        m_following = connect(m_tabs->current()->textArea(), &ScintillaEditBase::updateUi, this, &SameWord::update);
    update();
}

void SameWord::update()
{
    text_search::Query query;
    ScintillaEditBase *area = m_tabs->current() == nullptr ? nullptr : m_tabs->current()->textArea();
    if (m_rules.showsSameWord && area != nullptr && area->send(SCI_GETSELECTIONS) == 1) {
        const Range selected = text_search::selection(area);
        SearchOptions options;
        const SearchOptions find = m_findOptions();
        options.matchesCase = m_rules.sameWordIsAsInFind ? find.matchesCase : m_rules.sameWordMatchesCase;
        options.isWholeWord = m_rules.sameWordIsAsInFind ? find.isWholeWord : m_rules.sameWordIsWhole;
        const auto line = [area](text_search::Position place) { return area->send(SCI_LINEFROMPOSITION, static_cast<Scintilla::uptr_t>(place)); };
        if (selected.start < selected.end && selected.end - selected.start <= longest && line(selected.start) == line(selected.end)
            && (!options.isWholeWord || isWord(area, selected))) {
            options.text = text_search::textOf(area, selected);
            if (!options.text.trimmed().isEmpty())  // spaces are everywhere
                query = text_search::queryFor(options);
        }
    }
    const auto mayShow = [](const Document *document) { return document == nullptr || !document->limits().has_value() || document->limits()->hasSameWord; };
    m_background->show(mayShow(m_tabs->current()) ? query : text_search::Query());
    m_other->show(m_rules.sameWordIsInOther && mayShow(m_tabs->currentIn(1 - m_tabs->areaInUse())) ? query : text_search::Query());
}

} // namespace chrono_text
