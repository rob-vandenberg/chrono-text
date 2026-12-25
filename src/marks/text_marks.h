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

#include "search/text_search.h"

#include <QColor>

#include <array>
#include <optional>
#include <vector>

class QByteArray;
class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// text_marks.h 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: High-contrast light and dark, borders in themes
// v0.2.101: A kind without a color
// v0.2.94: Initial release

namespace chrono_text {

// Marked pieces of a text, in five colors and the one of Find. They move along with the text, are no change of it and no step for Undo, and a
// document shown twice has them in both places. Ranges are in bytes.
namespace text_marks {

using text_search::Position;
using text_search::Range;

constexpr int colors = 5;  // 1 to 5
constexpr int ofFind = 6;
constexpr int kinds = 6;

// What each kind looks like, as the text area has its colors: red in the lowest byte. A kind without a color and without a frame shows what is behind
// it, also another mark.
constexpr int noColor = -1;
struct Look {
    int color = noColor;
    int border = noColor;  // of its frame

    bool isSeen() const { return color != noColor || border != noColor; }
    bool operator==(const Look &) const = default;
};
using Palette = std::array<Look, kinds>;
// The number of a color; that of no color when it isn't valid.
int numberOf(const QColor &color);
constexpr int transparency = 100;  // of 255: the text stays readable

// For every text area that shows marks.
void setUp(ScintillaEditBase *area);
// On top of other kinds. What touches a piece of the same kind with a letter in common becomes one piece with it.
void add(ScintillaEditBase *area, int kind, const Range &range, const Palette &palette);
// In these ranges; without any: everywhere.
void clear(ScintillaEditBase *area, int kind, const std::vector<Range> &ranges, const Palette &palette);
bool has(ScintillaEditBase *area, int kind);
// Shows the marks in other colors.
void recolor(ScintillaEditBase *area, const Palette &palette);

std::vector<Range> pieces(ScintillaEditBase *area, int kind);
// The first piece that starts at `from` or behind it, or the last one that ends there or before it.
std::optional<Range> next(ScintillaEditBase *area, int kind, Position from, bool isBackward);

// The colors that show from a place on, and until where; none: no mark there.
struct Shown {
    std::optional<int> color;
    std::optional<int> border;
    Position end = 0;
};
Shown shownAt(const ScintillaEditBase *area, Position place);

// The pieces of these kinds in the order of the text, each on a line of its own; letters with more than one mark come once. Nothing marked: the
// clipboard stays as it was.
void copy(ScintillaEditBase *area, const std::vector<int> &wanted);

} // namespace text_marks

} // namespace chrono_text
