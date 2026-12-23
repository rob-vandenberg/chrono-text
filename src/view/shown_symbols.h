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

class QSettings;
class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// shown_symbols.h 1.2.162

// --- Version history ----------------------------------------------------
// v1.2.162: Comment: the window is called Preferences
// v0.2.80: Initial release

namespace chrono_text {

struct TextTheme;

// View › Show Symbol, for every tab.
struct ShownSymbols {
    bool hasSpacesAndTabs = false;
    bool hasLineEndings = false;
    bool hasNonPrinting = false;  // such as a no-break space
    bool hasControl = true;       // control characters and the line ends of Unicode
    bool hasIndentGuides = true;
    bool hasWrapSigns = false;

    bool hasAll() const { return hasSpacesAndTabs && hasLineEndings && hasNonPrinting && hasControl; }
    void setAll(bool isShown) { hasSpacesAndTabs = hasLineEndings = hasNonPrinting = hasControl = isShown; }
    bool operator==(const ShownSymbols &) const = default;
};

// How they look: Preferences › Text area › Special characters.
struct SymbolsLook {
    bool hasTextForLineEndings = false;  // CR and LF as plain text
    bool hasLineEndingColor = false;     // that of the theme
    bool hasCodePoints = false;          // U+00A0 and not NBSP
    bool hasOwnColor = false;
    bool isSameForControl = false;
    bool operator==(const SymbolsLook &) const = default;
};

ShownSymbols keptShownSymbols(const QSettings &settings);
void keepShownSymbols(QSettings &settings, const ShownSymbols &symbols);
SymbolsLook keptSymbolsLook(const QSettings &settings);
void keepSymbolsLook(QSettings &settings, const SymbolsLook &look);

// After the theme and the language.
void applySymbols(ScintillaEditBase *area, const TextTheme &theme, const ShownSymbols &symbols, const SymbolsLook &look);
// In a text with the escape sequences of colored output; in any other it does nothing.
void showEscapeSequences(ScintillaEditBase *area, bool isShown);

} // namespace chrono_text
