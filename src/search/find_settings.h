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
// find_settings.h 1.2.162

// --- Version history ----------------------------------------------------
// v1.2.162: Comment: the window is called Preferences
// v0.2.76: Comments, inserting, clipboard, On Selection, Paste Special and Read-Only
// v0.2.73: Find in Files
// v0.2.72: The list of search results
// v0.1.57: Replacing without a question or without going on, expressions backward, and how much is remembered
// v0.1.45: Initial release

namespace chrono_text {

// What Preferences › Search, group Find, changes. Every value starts at its default.
struct FindSettings {
    static constexpr int fewestCharacters = 1;
    static constexpr int mostCharacters = 9999;
    static constexpr int mostRemembered = 30;

    bool startsWithSelection = true;
    bool startsWithWord = true;       // the word at the caret, when nothing is selected
    int longestStart = 1024;          // characters: a longer selection or word is not taken over
    int selectionToSearchIn = 1024;   // characters: from here on, a selection is searched in by itself
    bool isMonospaced = false;        // the font of the fields
    bool showsAllMatches = true;      // a background for every match, while the window is open
    bool asksBeforeReplacingInAll = true;  // in all opened documents
    bool staysAfterReplace = false;        // instead of going to the next match
    bool searchesExpressionsBackward = false;
    bool hasOneResultPerRow = true;   // in the list of results: else a line with several matches stands there once
    bool staysOpenAfterFindAll = false;
    int rememberedTexts = 10;         // of Find what; 0: none
    int rememberedReplacements = 10;  // of Replace with
    int rememberedFilters = 10;
    int rememberedFolders = 10;
    bool startsInCurrentFolder = false;  // Find in Files: that of the current file, instead of the last one
    bool searchesSavedFiles = false;     // never the unsaved text of a tab
    // Edit › On Selection › Search on Internet, in the order of the page.
    enum class SearchEngine { DuckDuckGo, Google, Yahoo, StackOverflow, OwnAddress };
    SearchEngine searchEngine = SearchEngine::Google;
    QString ownSearchAddress;  // with $(CURRENT_WORD) for the words
    bool operator==(const FindSettings &) const = default;
};

// What the settings keep; a value that is missing or out of its limits is the default.
FindSettings keptFindSettings(const QSettings *settings);
void keepFindSettings(QSettings &settings, const FindSettings &find);

} // namespace chrono_text
