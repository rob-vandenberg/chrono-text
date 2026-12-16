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

#include "highlights/text_highlights.h"

#include "highlights/bracket_lights.h"
#include "highlights/matching_tags.h"
#include "highlights/same_word.h"
#include "highlights/text_links.h"

// --- Version ------------------------------------------------------------
// text_highlights.cpp 0.2.95

// --- Version history ----------------------------------------------------
// v0.2.95: Brackets that belong together light up
// v0.2.83: Links in both areas of tabs
// v0.2.71: Initial release

namespace chrono_text {

TextHighlights::TextHighlights(DocumentTabs *tabs, TextStyler *styler, const HighlightRules &rules, std::function<SearchOptions()> findOptions,
                               std::function<void(const QString &)> showProblem, QObject *parent)
    : QObject(parent)
    , m_sameWord(new SameWord(tabs, styler, std::move(findOptions), this))
    , m_tags(new MatchingTags(tabs, styler, this))
    , m_links(new TextLinks(tabs, styler, showProblem, this))
    , m_otherLinks(new TextLinks(tabs, styler, std::move(showProblem), this, DocumentTabs::Which::Other))
{
    new BracketLights(tabs, this);
    setRules(rules);
}

void TextHighlights::setRules(const HighlightRules &rules)
{
    m_rules = rules;
    m_sameWord->setRules(rules);
    m_tags->setRules(rules);
    m_links->setRules(rules);
    m_otherLinks->setRules(rules);
}

} // namespace chrono_text
