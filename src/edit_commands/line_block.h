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

#include <QByteArray>

#include <cstddef>
#include <optional>
#include <vector>

class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// line_block.h 0.2.76

// --- Version history ----------------------------------------------------
// v0.2.76: Comments, inserting, clipboard, On Selection, Paste Special and Read-Only
// v0.2.75: Initial release

namespace chrono_text {

// The lines that a command of the Edit menu works on, and the way to put others in their place: one step for Undo, only what
// differs is changed, bookmarks stay with their lines, the view stays, and the selection covers the lines afterwards.
class LineBlock
{
public:
    enum class Scope { LineOfCaret, WholeText };  // without a selection
    struct Line {
        QByteArray text;
        QByteArray ending;
    };
    struct NewLine {
        QByteArray text;
        QByteArray ending;
        std::ptrdiff_t from = -1;  // the line it was; -1: a new one
        std::ptrdiff_t last = -1;  // of the lines that became this one
    };
    struct Place {
        std::ptrdiff_t line = 0;  // in the block; one past the last: where the block ends
        std::ptrdiff_t offset = 0;
    };
    struct Places {
        Place anchor;
        Place caret;
    };

    // Nothing for a block of columns, several carets, or a text that may not be changed.
    static std::optional<LineBlock> of(ScintillaEditBase *area, Scope scope);
    static LineBlock ofLines(ScintillaEditBase *area, std::ptrdiff_t first, std::ptrdiff_t count) { return {area, first, first + count - 1}; }
    // The lines of a selected block of columns, with what stands in those columns.
    static std::optional<LineBlock> ofColumns(ScintillaEditBase *area);

    const std::vector<Line> &lines() const { return m_lines; }
    const std::vector<QByteArray> &columns() const { return m_columnTexts; }  // empty: no block of columns
    bool hasSelection() const { return m_hasSelection; }
    std::ptrdiff_t first() const { return m_first; }  // in the text
    const Places &places() const { return m_places; }
    NewLine kept(std::size_t line) const;

    // `places`: where the anchor and the caret go; else they follow from the lines.
    void replace(std::vector<NewLine> lines, const std::optional<Places> &places = std::nullopt) const;
    void replaceTexts(const std::vector<QByteArray> &texts, const std::optional<Places> &places = std::nullopt) const;
    // The line at `order[n]` becomes line n.
    void reorder(const std::vector<std::ptrdiff_t> &order, const std::optional<Places> &places = std::nullopt) const;
    void keep(const std::vector<bool> &isKept) const;

private:
    struct Edit {
        std::ptrdiff_t start = 0;
        std::ptrdiff_t end = 0;
        QByteArray text;
    };
    struct Corner {
        std::ptrdiff_t line = 0;
        std::ptrdiff_t column = 0;
    };

    LineBlock(ScintillaEditBase *area, std::ptrdiff_t first, std::ptrdiff_t last);
    Place placeOf(std::ptrdiff_t position) const;
    void fitEndings(std::vector<NewLine> &lines) const;
    std::vector<Edit> editsFor(const std::vector<NewLine> &lines, bool isInPlace) const;
    Edit wholeEdit(const std::vector<NewLine> &lines) const;
    Edit editOfLine(std::size_t line, const NewLine &now) const;
    Place follow(const Place &place, const std::vector<NewLine> &lines) const;
    Places placesIn(const std::vector<NewLine> &lines) const;
    void select(const Places &places, std::ptrdiff_t count) const;

    ScintillaEditBase *m_area;
    std::ptrdiff_t m_first;
    std::ptrdiff_t m_start;  // position in the text
    QByteArray m_text;       // what `m_lines` look at
    std::vector<Line> m_lines;
    std::vector<std::ptrdiff_t> m_starts;  // of the lines in `m_text`, and its end
    bool m_hasSelection = false;
    Places m_places;
    std::vector<QByteArray> m_columnTexts;
    std::optional<Corner> m_anchorCorner;  // of a block of columns
    std::optional<Corner> m_caretCorner;
};

} // namespace chrono_text
