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

#include <QMetaObject>
#include <QObject>

#include <functional>

// --- Version ------------------------------------------------------------
// same_word.h 0.2.83

// --- Version history ----------------------------------------------------
// v0.2.83: The same word in the other area
// v0.2.71: Initial release

namespace chrono_text {

class DocumentTabs;
class MatchBackground;
class TextStyler;

// The word that is selected lights up at its other places in view.
class SameWord : public QObject
{
    Q_OBJECT

public:
    static constexpr int indicator = 29;  // the number the themes give this colour
    static constexpr int otherIndicator = 21;  // in the other area of tabs: it can show the same text

    // `findOptions`: the choices of Find, for who wants those.
    SameWord(DocumentTabs *tabs, TextStyler *styler, std::function<SearchOptions()> findOptions, QObject *parent);

    void setRules(const HighlightRules &rules);

private:
    void follow();
    void update();

    DocumentTabs *m_tabs;
    std::function<SearchOptions()> m_findOptions;
    MatchBackground *m_background;
    MatchBackground *m_other;  // in the area of tabs that isn't in use
    HighlightRules m_rules;
    QMetaObject::Connection m_following;
};

} // namespace chrono_text
