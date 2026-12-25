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

#include "documents/text_look.h"

#include "documents/text_area.h"
#include "documents/line_numbers.h"
#include "documents/margin_marks.h"
#include "editor_themes/part_colors.h"
#include "editor_themes/text_theme.h"
#include "highlights/bracket_look.h"
#include "view/fold_margin.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QSettings>
#include <QStringList>

#include <algorithm>
#include <array>
#include <optional>

// --- Version ------------------------------------------------------------
// text_look.cpp 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: Every part of the text area can differ per language; borders
// v1.2.164: No color of the text stands in the code: it comes from the root editor themes
// v1.2.160: Files with clear names and places
// v0.2.101: An edge that is switched off has the standard color; brackets
// v0.2.81: The empty part of Distraction Free
// v0.2.80: Word wrap, the signs to fold and the symbols
// v0.2.70: Bookmarks and changed lines
// v0.1.61: Selected text keeps its color when text is selected in another window
// v0.0.40: Initial release

namespace chrono_text {

namespace {

constexpr int mostColumnDigits = 5;
const QString currentLine = QStringLiteral("Current line background colour");

const QString selectionColorKey = QStringLiteral("editor/selected-text-own-color");
const QString caretShapeKey = QStringLiteral("editor/caret-shape");
const QString caretBlinksKey = QStringLiteral("editor/caret-blinks");
const QString blinkRateKey = QStringLiteral("editor/caret-blink-rate");
const QString highlightsLineKey = QStringLiteral("editor/current-line");
const QString frameWidthKey = QStringLiteral("editor/current-line-frame-width");
const QString wrapsNewTabsKey = QStringLiteral("editor/word-wrap");
const QString wrapIndentKey = QStringLiteral("editor/word-wrap-indent");
const QString distractionFreeKey = QStringLiteral("editor/distraction-free-part");
const QString foldSignsKey = QStringLiteral("editor/fold-signs");
const QString lineNumbersKey = QStringLiteral("editor/line-numbers");
const QString constantWidthKey = QStringLiteral("editor/line-numbers-constant-width");
const QString bookmarksKey = QStringLiteral("editor/bookmarks");
const QString changesInMarginKey = QStringLiteral("editor/changed-lines-in-margin");
const QString changesInTextKey = QStringLiteral("editor/changed-lines-in-text");
const QString edgeColumnsKey = QStringLiteral("editor/edge-columns");
const QString beyondEdgeKey = QStringLiteral("editor/edge-background");
const QString leftSpaceKey = QStringLiteral("editor/space-left");
const QString rightSpaceKey = QStringLiteral("editor/space-right");
const QString borderKey = QStringLiteral("editor/border");

int keptNumber(const QSettings &settings, const QString &key, int byDefault, int least, int most)
{
    bool isNumber = false;
    const int kept = settings.value(key, byDefault).toInt(&isNumber);
    return isNumber && kept >= least && kept <= most ? kept : byDefault;
}

Scintilla::sptr_t scintillaColour(const QColor &colour)
{
    return colour.red() | (colour.green() << 8) | (colour.blue() << 16);
}

void applyCaret(ScintillaEditBase *area, const CaretLook &look)
{
    const bool isBlock = look.shape == CaretLook::Block || look.shape == CaretLook::BlockAfter;
    Scintilla::uptr_t style = CARETSTYLE_LINE;
    if (isBlock)
        style = look.shape == CaretLook::BlockAfter ? CARETSTYLE_BLOCK | CARETSTYLE_BLOCK_AFTER : CARETSTYLE_BLOCK;
    area->send(SCI_SETCARETSTYLE, style);
    area->send(SCI_SETCARETWIDTH, static_cast<Scintilla::uptr_t>(isBlock ? CaretLook::Thin : look.shape));
    constexpr std::array<int, 3> indents{SC_WRAPINDENT_FIXED, SC_WRAPINDENT_SAME, SC_WRAPINDENT_INDENT};
    area->send(SCI_SETWRAPINDENTMODE, static_cast<Scintilla::uptr_t>(indents[static_cast<std::size_t>(look.wrapIndent)]));
    area->send(SCI_SETCARETPERIOD, static_cast<Scintilla::uptr_t>(look.blinks ? look.blinkRate : 0));
}

void applyCurrentLine(ScintillaEditBase *area, const TextTheme &theme, const CaretLook &look)
{
    // A theme that names no colour for the current line leaves it unmarked.
    const ThemeStyle *line = look.highlightsLine ? theme.global(currentLine) : nullptr;
    const std::optional<QColor> background = line == nullptr ? std::nullopt : line->background;
    const std::optional<QColor> border = line == nullptr ? std::nullopt : line->border;
    if (background || border) {
        // Also a line with a frame alone is one that Scintilla marks, so that it draws the line again when the caret leaves it.
        constexpr Scintilla::sptr_t opaque = Scintilla::sptr_t(0xFF) << 24;
        area->send(SCI_SETCARETLINELAYER, background ? SC_LAYER_BASE : SC_LAYER_UNDER_TEXT);
        area->send(SCI_SETELEMENTCOLOUR, SC_ELEMENT_CARET_LINE_BACK, background ? opaque | scintillaColour(*background) : 0);
    } else {
        area->send(SCI_SETCARETLINEVISIBLE, 0);
    }
    if (auto *own = qobject_cast<TextArea *>(area))
        own->setLineFrame(border, look.frameWidth);
}

void applySelectionColor(ScintillaEditBase *area, const TextTheme &theme, bool hasOwnColor)
{
    const ThemeStyle *selected = theme.global(QStringLiteral("Selected text colour"));
    for (const int element : {SC_ELEMENT_SELECTION_TEXT, SC_ELEMENT_SELECTION_INACTIVE_TEXT, SC_ELEMENT_SELECTION_SECONDARY_TEXT,
                              SC_ELEMENT_SELECTION_ADDITIONAL_TEXT}) {
        const auto number = static_cast<Scintilla::uptr_t>(element);
        if ((hasOwnColor || theme.hasSelectionText) && selected != nullptr && selected->foreground)
            area->send(SCI_SETELEMENTCOLOUR, number, scintillaColour(*selected->foreground) | (Scintilla::sptr_t(0xFF) << 24));
        else
            area->send(SCI_RESETELEMENTCOLOUR, number);
    }
}

void applyEdge(ScintillaEditBase *area, const TextTheme &theme, const MarginsLook &look)
{
    const QList<int> columns = edgeColumns(look.edgeColumns);
    const ThemeStyle *edge = theme.global(QStringLiteral("Edge colour"));
    const bool isOff = edge != nullptr && part_colors::isOff(*edge, part_colors::Text);
    const QColor without = isOff ? part_colors::standard(theme, edge->name, part_colors::Text) : part_colors::ofRoot(theme, QStringLiteral("Edge colour"), part_colors::Text);
    const Scintilla::sptr_t colour = scintillaColour(edge != nullptr ? edge->foreground.value_or(without) : without);
    area->send(SCI_MULTIEDGECLEARALL);
    if (columns.isEmpty()) {
        area->send(SCI_SETEDGEMODE, EDGE_NONE);
    } else if (look.colorsBeyondEdge) {
        area->send(SCI_SETEDGECOLUMN, static_cast<Scintilla::uptr_t>(columns.first()));
        area->send(SCI_SETEDGECOLOUR, static_cast<Scintilla::uptr_t>(colour));
        area->send(SCI_SETEDGEMODE, EDGE_BACKGROUND);
    } else {
        for (const int column : columns)
            area->send(SCI_MULTIEDGEADDLINE, static_cast<Scintilla::uptr_t>(column), colour);
        area->send(SCI_SETEDGEMODE, EDGE_MULTILINE);
    }
}

} // namespace

TextLook keptTextLook(const QSettings *settings)
{
    TextLook look;
    if (settings == nullptr)
        return look;
    look.hasOwnSelectionColor = settings->value(selectionColorKey, look.hasOwnSelectionColor).toBool();
    CaretLook &caret = look.caret;
    caret.shape = keptNumber(*settings, caretShapeKey, caret.shape, CaretLook::Invisible, CaretLook::BlockAfter);
    caret.blinks = settings->value(caretBlinksKey, caret.blinks).toBool();
    caret.blinkRate = keptNumber(*settings, blinkRateKey, caret.blinkRate, CaretLook::fastestBlink, CaretLook::slowestBlink);
    // Before 1.3.186 it was one of three: nothing, the background and a frame.
    constexpr int lastOfThree = 2;
    caret.highlightsLine = keptNumber(*settings, highlightsLineKey, 1, 0, lastOfThree) != 0;
    caret.frameWidth = keptNumber(*settings, frameWidthKey, caret.frameWidth, 1, CaretLook::widestFrame);
    caret.wrapsNewTabs = settings->value(wrapsNewTabsKey, caret.wrapsNewTabs).toBool();
    caret.wrapIndent = keptNumber(*settings, wrapIndentKey, caret.wrapIndent, CaretLook::AtLeft, CaretLook::Indented);
    look.symbols = keptShownSymbols(*settings);
    look.symbolsLook = keptSymbolsLook(*settings);
    MarginsLook &margins = look.margins;
    margins.showsLineNumbers = settings->value(lineNumbersKey, margins.showsLineNumbers).toBool();
    margins.hasConstantWidth = settings->value(constantWidthKey, margins.hasConstantWidth).toBool();
    margins.showsBookmarks = settings->value(bookmarksKey, margins.showsBookmarks).toBool();
    margins.showsChangesInMargin = settings->value(changesInMarginKey, margins.showsChangesInMargin).toBool();
    margins.showsChangesInText = settings->value(changesInTextKey, margins.showsChangesInText).toBool();
    margins.edgeColumns = settings->value(edgeColumnsKey, margins.edgeColumns).toString();
    margins.colorsBeyondEdge = settings->value(beyondEdgeKey, margins.colorsBeyondEdge).toBool();
    margins.leftSpace = keptNumber(*settings, leftSpaceKey, margins.leftSpace, 0, MarginsLook::widestSpace);
    margins.rightSpace = keptNumber(*settings, rightSpaceKey, margins.rightSpace, 0, MarginsLook::widestSpace);
    margins.distractionFreePart = keptNumber(*settings, distractionFreeKey, margins.distractionFreePart, MarginsLook::largestPart, MarginsLook::smallestPart);
    margins.foldSigns = keptNumber(*settings, foldSignsKey, margins.foldSigns, FoldMargin::Simple, FoldMargin::None);
    margins.border = keptNumber(*settings, borderKey, margins.border, 0, MarginsLook::widestSpace);
    return look;
}

void keepSelectionColor(QSettings &settings, const TextLook &look)
{
    settings.setValue(selectionColorKey, look.hasOwnSelectionColor);
}

void keepCaretLook(QSettings &settings, const CaretLook &look)
{
    settings.setValue(caretShapeKey, look.shape);
    settings.setValue(caretBlinksKey, look.blinks);
    settings.setValue(blinkRateKey, look.blinkRate);
    settings.setValue(highlightsLineKey, look.highlightsLine ? 1 : 0);
    settings.setValue(frameWidthKey, look.frameWidth);
    settings.setValue(wrapsNewTabsKey, look.wrapsNewTabs);
    settings.setValue(wrapIndentKey, look.wrapIndent);
}

void keepMarginsLook(QSettings &settings, const MarginsLook &look)
{
    settings.setValue(lineNumbersKey, look.showsLineNumbers);
    settings.setValue(constantWidthKey, look.hasConstantWidth);
    settings.setValue(bookmarksKey, look.showsBookmarks);
    settings.setValue(changesInMarginKey, look.showsChangesInMargin);
    settings.setValue(changesInTextKey, look.showsChangesInText);
    settings.setValue(edgeColumnsKey, look.edgeColumns);
    settings.setValue(beyondEdgeKey, look.colorsBeyondEdge);
    settings.setValue(leftSpaceKey, look.leftSpace);
    settings.setValue(rightSpaceKey, look.rightSpace);
    settings.setValue(borderKey, look.border);
    settings.setValue(foldSignsKey, look.foldSigns);
    settings.setValue(distractionFreeKey, look.distractionFreePart);
}

bool hasLineFrame(const TextTheme &theme)
{
    const auto isFramed = [](const ThemeStyle &style) { return style.name == currentLine && style.border; };
    return std::any_of(theme.globals.begin(), theme.globals.end(), isFramed)
           || std::any_of(theme.lexers.begin(), theme.lexers.end(), [&](const LexerTheme &each) { return std::any_of(each.globals.begin(), each.globals.end(), isFramed); });
}

QList<int> edgeColumns(const QString &typed)
{
    QList<int> columns;
    for (const QString &word : typed.split(QLatin1Char(' '), Qt::SkipEmptyParts)) {
        bool isNumber = false;
        const int column = word.toInt(&isNumber);
        if (isNumber && column > 0 && word.size() <= mostColumnDigits && !columns.contains(column))
            columns.append(column);
    }
    return columns;
}

void applyTextLook(ScintillaEditBase *area, const TextTheme &theme, const TextLook &look)
{
    applyCaret(area, look.caret);
    applyCurrentLine(area, theme, look.caret);
    applySelectionColor(area, theme, look.hasOwnSelectionColor);
    applyEdge(area, theme, look.margins);
    area->send(SCI_SETMARGINLEFT, 0, look.margins.leftSpace);
    area->send(SCI_SETMARGINRIGHT, 0, look.margins.rightSpace);
    LineNumbers::of(area)->show(look.margins.showsLineNumbers, look.margins.hasConstantWidth);
    MarginMarks::of(area)->show(theme, look.margins);
    FoldMargin::of(area)->show(theme, look.margins.foldSigns);
    applySymbols(area, theme, look.symbols, look.symbolsLook);
    BracketLook::of(area)->show(theme);
}

} // namespace chrono_text
