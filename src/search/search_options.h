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
// search_options.h 0.2.94

// --- Version history ----------------------------------------------------
// v0.2.94: Mark
// v0.2.73: Find in Files
// v0.1.66: Import and Export
// v0.1.57: Backward with a regular expression, when Settings allows it
// v0.1.50: Regular expressions
// v0.1.49: The text to put in
// v0.1.45: Initial release

namespace chrono_text {

enum class SearchMode { Normal, Extended, RegularExpression };

// What Find and Replace search, and how: the choices of their window.
struct SearchOptions {
    QString text;
    QString replacement;
    bool isInSelection = false;  // for Count and Replace All; not kept between starts
    bool isBackward = false;
    bool isWholeWord = false;
    bool matchesCase = false;
    bool wrapsAround = true;
    SearchMode mode = SearchMode::Normal;
    bool dotMatchesNewline = false;  // only with a regular expression
    // Of Find in Files.
    QString filters;
    QString folder;
    bool isInSubFolders = true;
    bool isInHiddenFolders = false;
    // Of Mark.
    bool hasBookmarks = false;  // the lines with a match get one
    bool purgesMarks = false;   // the marks of before go first
    bool mayGoBackWithExpression = false;  // from Settings, not a choice of the window
    // With a regular expression this one counts only when Settings allows it,
    bool searchesBackward() const { return isBackward && (mode != SearchMode::RegularExpression || mayGoBackWithExpression); }
    // and this one never, whatever was chosen for the other modes.
    bool searchesWholeWords() const { return isWholeWord && mode != SearchMode::RegularExpression; }
    bool operator==(const SearchOptions &) const = default;
};

// How see-through the window is, so that the text under it can be read.
struct WindowTransparency {
    static constexpr int least = 20;  // percent of the full colours; less can hardly be seen
    static constexpr int most = 100;

    bool isOn = true;
    bool isAlways = false;  // also while the window has the focus
    int opacity = 60;       // percent
    bool operator==(const WindowTransparency &) const = default;
};

// What the settings keep; a value that is missing or out of its limits is the default.
SearchOptions keptSearchOptions(const QSettings *settings);
void keepSearchOptions(QSettings &settings, const SearchOptions &options);
// The same without the texts, which are the last search and no setting.
void keepSearchChoices(QSettings &settings, const SearchOptions &options);
WindowTransparency keptTransparency(const QSettings *settings);
void keepTransparency(QSettings &settings, const WindowTransparency &transparency);

} // namespace chrono_text
