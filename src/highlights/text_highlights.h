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

#pragma once

#include "highlights/highlight_rules.h"
#include "search/search_options.h"

#include <QObject>

#include <functional>

// --- Version ------------------------------------------------------------
// text_highlights.h 1.2.162

// --- Version history ----------------------------------------------------
// v1.2.162: Comment: the window is called Preferences
// v0.2.83: Links in both areas of tabs
// v0.2.71: Initial release

namespace chrono_text {

class DocumentTabs;
class MatchingTags;
class SameWord;
class TextLinks;
class TextStyler;

// What lights up in the text by itself, as Preferences › Text area › Highlighting says.
class TextHighlights : public QObject
{
    Q_OBJECT

public:
    TextHighlights(DocumentTabs *tabs, TextStyler *styler, const HighlightRules &rules, std::function<SearchOptions()> findOptions,
                   std::function<void(const QString &)> showProblem, QObject *parent);

    const HighlightRules &rules() const { return m_rules; }
    void setRules(const HighlightRules &rules);
    TextLinks *links() const { return m_links; }

private:
    HighlightRules m_rules;
    SameWord *m_sameWord;
    MatchingTags *m_tags;
    TextLinks *m_links;
    TextLinks *m_otherLinks;  // in the area of tabs that isn't in use
};

} // namespace chrono_text
