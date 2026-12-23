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

#include <QString>

class QSettings;

// --- Version ------------------------------------------------------------
// highlight_rules.h 1.2.162

// --- Version history ----------------------------------------------------
// v1.2.162: Comment: the window is called Preferences
// v0.2.94: Mark
// v0.2.83: The same word in the other area
// v0.2.71: Initial release

namespace chrono_text {

// What lights up in the text by itself, and how: Preferences › Text area › Highlighting.
struct HighlightRules {
    static constexpr int mostLinkTypes = 1000;  // characters

    bool showsSameWord = true;
    bool sameWordMatchesCase = false;
    bool sameWordIsWhole = true;  // else any selection within one line
    bool sameWordIsAsInFind = false;  // in place of the two above
    bool sameWordIsInOther = false;   // in the other area of tabs too
    bool marksMatchCase = false;   // Search › Mark All Occurrences
    bool marksWholeWords = true;
    bool showsTags = true;
    bool showsAttributes = true;
    bool looksInZones = false;  // comments, PHP and ASP
    bool showsLinks = true;
    bool underlinesLinks = true;
    bool boxesLinks = false;
    QString extraLinkTypes;  // as "ssh: svn:"
    bool operator==(const HighlightRules &) const = default;
};

HighlightRules keptHighlightRules(const QSettings *settings);
void keepHighlightRules(QSettings &settings, const HighlightRules &rules);

} // namespace chrono_text
