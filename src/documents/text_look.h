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

#include "view/shown_symbols.h"

#include <QList>
#include <QString>

class QSettings;
class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// text_look.h 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: High-contrast light and dark, borders in themes
// v1.2.162: Comment: the window is called Preferences
// v0.2.81: The empty part of Distraction Free
// v0.2.80: Word wrap, the signs to fold and the symbols
// v0.2.70: Bookmarks and changed lines
// v0.0.40: Initial release

namespace chrono_text {

struct TextTheme;

// How the text area looks apart from its theme: what the pages of Preferences › Appearance change. Every value starts at
// its default. Pixels are those of the text area, which the UI scaling leaves alone.
struct CaretLook {
    enum Shape { Invisible, Thin, Medium, Thick, Block, BlockAfter };  // the first four are the width in pixels
    static constexpr int slowestBlink = 2500;
    static constexpr int fastestBlink = 50;
    static constexpr int blinkStep = 50;
    static constexpr int widestFrame = 6;

    int shape = Thin;
    bool blinks = true;
    int blinkRate = 600;  // milliseconds
    bool highlightsLine = true;  // the line with the caret has the background and the frame of the theme
    int frameWidth = 1;
    enum WrapIndent { AtLeft, Aligned, Indented };  // where the rest of a wrapped line starts
    bool wrapsNewTabs = false;
    int wrapIndent = Aligned;
    bool operator==(const CaretLook &) const = default;
};

struct MarginsLook {
    static constexpr int widestSpace = 30;

    bool showsLineNumbers = true;
    bool hasConstantWidth = false;
    bool showsBookmarks = true;  // their margin; without it they are kept too
    bool showsChangesInMargin = true;
    bool showsChangesInText = false;
    QString edgeColumns;  // as the user typed them, separated by spaces
    bool colorsBeyondEdge = false;
    int leftSpace = 0;
    int rightSpace = 0;
    int border = 2;
    int foldSigns = 3;  // FoldMargin::Signs
    int distractionFreePart = 4;  // at each side one fourth of the width stays empty
    static constexpr int largestPart = 3;
    static constexpr int smallestPart = 9;
    bool operator==(const MarginsLook &) const = default;
};

struct TextLook {
    bool hasOwnSelectionColor = false;  // the selected text in the theme's colour, instead of keeping its own
    CaretLook caret;
    MarginsLook margins;
    ShownSymbols symbols;
    SymbolsLook symbolsLook;
    bool operator==(const TextLook &) const = default;
};

// The look the settings keep; a value that is missing or out of its limits is the default.
TextLook keptTextLook(const QSettings *settings);
void keepSelectionColor(QSettings &settings, const TextLook &look);
void keepCaretLook(QSettings &settings, const CaretLook &look);
void keepMarginsLook(QSettings &settings, const MarginsLook &look);

// The columns in what the user typed, each once, in the order typed.
QList<int> edgeColumns(const QString &typed);

// Whether the theme has a frame for the line with the caret, in any language.
bool hasLineFrame(const TextTheme &theme);

// Gives a text area the look; after the theme, whose colours it uses. Not the border, which is around the text area.
void applyTextLook(ScintillaEditBase *area, const TextTheme &theme, const TextLook &look);

} // namespace chrono_text
