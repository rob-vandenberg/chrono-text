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

#include "highlights/matching_tags.h"

#include "highlights/mark_look.h"
#include "documents/document.h"
#include "highlights/tag_finder.h"
#include "documents/text_styler.h"
#include "search/match_background.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QStringList>

// --- Version ------------------------------------------------------------
// matching_tags.cpp 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: Every part of the text area can differ per language; borders
// v0.2.101: Not shown when the theme has its color switched off
// v0.2.92: Not in a large file
// v0.2.83: The same text in two areas
// v0.2.71: Initial release

namespace chrono_text {

void MatchingTags::setRules(const HighlightRules &rules)
{
    m_rules = rules;
    m_place = -1;
    soon();
}

void MatchingTags::leave()
{
    clear();
    for (const int indicator : {tagIndicator, attributeIndicator})
        mark_look::hide(area(), indicator);
    m_place = -1;
}

void MatchingTags::clear()
{
    if (m_isShown) {
        mark_look::clear(area(), tagIndicator);
        mark_look::clear(area(), attributeIndicator);
    }
    m_isShown = false;
}

void MatchingTags::update()
{
    static const QStringList withTags{QStringLiteral("html"), QStringLiteral("xml"), QStringLiteral("php"), QStringLiteral("asp"), QStringLiteral("jsp")};
    for (const auto &[indicator, part] : {std::pair(tagIndicator, "Tags match highlighting"), std::pair(attributeIndicator, "Tags attribute")}) {
        mark_look::dress(area(), indicator, MarkLook::of(styler().theme(document()->shownLanguage()), QLatin1String(part)));
    }
    const QString language = document()->language();
    const text_search::Position caret = area()->send(SCI_GETCURRENTPOS);
    // Showing tells that the text area changed, which brings us here again.
    if (caret == m_place && language == m_language)
        return;
    clear();
    m_place = caret;
    m_language = language;
    if (const std::optional<LargeFileLimits> &limits = document()->limits(); limits.has_value() && !limits->hasMatching)
        return;
    if (!m_rules.showsTags || !withTags.contains(language))
        return;
    constexpr int patience = 50;  // milliseconds: this runs after every move of the caret
    const text_search::TextPart text = text_search::textIn(area());
    const tag_finder::Found found = tag_finder::at({text.bytes, static_cast<std::size_t>(text.length)}, caret,
                                                   {.isXml = language == QStringLiteral("xml"), .looksInZones = m_rules.looksInZones}, QDeadlineTimer(patience));
    if (found.tags.empty())
        return;
    m_isShown = true;
    mark_look::fill(area(), tagIndicator, found.tags);
    if (m_rules.showsAttributes)
        mark_look::fill(area(), attributeIndicator, found.attributes);
}

} // namespace chrono_text
