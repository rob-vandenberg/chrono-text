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

#include "theme_editor/sample_compare.h"
#include "theme_editor/sample_marks.h"
#include "theme_editor/sample_spot.h"

#include <QByteArray>
#include <QColor>
#include <QString>

#include <array>
#include <vector>

class QPainter;
class QWidget;
class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// sample_pieces.h 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Compare
// v1.2.155: The standard colors
// v0.2.100: Initial release

namespace chrono_text {

class CompletionList;
class ParameterBox;
class TextStyler;
struct TextTheme;

// What only the sample of All languages shows: the pieces of its text that look like a link, a mark or a match, its folded and its hidden lines, the signs
// for spaces and line ends, the edge, a wrapped line, the list of Auto-Completion and the box of the parameters.
class SamplePieces
{
public:
    struct Piece {
        QString name;  // the part of the theme; with an @: what the line is for
        int start = 0;
        int end = 0;
    };
    // Takes the pieces out of the text of a file, where they stand between ⟪ and ⟫ with their name before a |.
    static std::vector<Piece> take(QByteArray &text);

    // The text area has the text.
    SamplePieces(ScintillaEditBase *area, std::vector<Piece> pieces);

    SampleMarks::Lines markedLines() const;
    // Before the look of the text area is set: what it needs to have for that.
    void prepare();
    // The colors of the theme as it is now; the text area has its look.
    void show(const TextStyler &styler);
    // The list and the box go along with the text, and the vertical edge with its width.
    void placeWindows();

    std::vector<SampleSpot> spots() const;
    // The carets at more places, which the text area has no room for beside the selected words.
    std::vector<QRect> carets() const;
    QColor caretColor() const { return m_caretColor; }

    // What lies over the text and isn't a widget: the empty space of a comparison.
    void paint(QPainter &painter) const { m_compare.paintSpace(painter); }

    // The column of the vertical edge: in view, also in a narrow window.
    int edgeColumn() const;

private:
    int lineOf(const QString &name) const;
    void fold();
    void hide();
    void showWords(const TextStyler &styler);
    void showStandardColors(const TextTheme &theme);
    void addWindows(std::vector<SampleSpot> &spots) const;

    ScintillaEditBase *m_area;
    std::vector<Piece> m_pieces;
    SampleCompare m_compare;
    // Each in a widget that lets the mouse through, over empty lines of the sample.
    QWidget *m_listRoom;
    QWidget *m_boxRoom;
    CompletionList *m_list;
    ParameterBox *m_box;
    QColor m_caretColor;
    std::array<int, 2> m_reserved{-1, -1};  // empty lines for the list and for the box
};

} // namespace chrono_text
