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

#include <QHash>
#include <QImage>
#include <QString>

#include <algorithm>
#include <cstdint>
#include <optional>
#include <vector>

class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// map_picture.h 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Compare
// v1.3.186: High-contrast light and dark, borders in themes
// v0.2.94: Mark
// v0.2.84: Initial release

namespace chrono_text {

// Which part of a text a map shows, and which part of that is in view in the text area. All in lines of the screen, so folding, hidden lines
// and word wrap count as they do there.
struct MapPlace {
    std::int64_t rows = 0;       // of the whole text
    std::int64_t firstRow = 0;   // in view
    std::int64_t rowsInView = 0;
    std::int64_t lastFirst = 0;  // the furthest that firstRow can be; the text can go on past its last line
    std::int64_t extent() const { return std::max(rows, lastFirst + rowsInView); }
    double top = 0;              // of the map, from the start of the text, in pixels of the picture
    int rowHeight = 1;

    // A row of the text area as one of the map, and back.
    static std::int64_t textRow(const ScintillaEditBase *area, std::int64_t shownRow);
    static std::int64_t shownRow(const ScintillaEditBase *area, std::int64_t textRow);
    static MapPlace of(const ScintillaEditBase *area, int height, int rowHeight);
    double boxTop() const { return static_cast<double>(firstRow * rowHeight) - top; }
    double boxHeight() const { return static_cast<double>(rowsInView * rowHeight); }
    std::int64_t rowAt(double y) const { return static_cast<std::int64_t>((top + y) / rowHeight); }
    // The first row in view after the box was dragged this far.
    std::int64_t dragged(std::int64_t from, double distance, int height) const;
    bool operator==(const MapPlace &) const = default;
};

// Draws a text very small, in its colors. It reads the text of the area, so that typing has nothing to do for it.
class MapPicture
{
public:
    static constexpr int columnWidth = 2;  // pixels at 100%
    // More than this in one picture, with very long lines, would be felt while typing.
    static constexpr std::int64_t mostBytes = 400'000;

    // Nothing when the lines are too long.
    std::optional<QImage> draw(const ScintillaEditBase *area, QSize size, const MapPlace &place, int width);

private:
    // A part of a line with a color behind it or a frame around it, from the end of the one before to `end`.
    struct Mark {
        std::ptrdiff_t end = 0;  // in bytes
        std::optional<QRgb> color;
        std::optional<QRgb> border;
    };
    struct Cell {
        char32_t character = 0;
        unsigned char style = 0;
        std::optional<QRgb> mark = {};
        std::optional<QRgb> border = {};
    };
    struct Glyph {
        int cells = 1;
        std::vector<float> cover;  // how much of each pixel it fills
    };

    static std::vector<Cell> cellsOf(const QByteArray &styled, int tabWidth, const std::vector<Mark> &marks);
    static std::vector<Mark> marksOf(const ScintillaEditBase *area, std::ptrdiff_t from, std::ptrdiff_t to);
    static std::vector<std::size_t> rowsOf(const std::vector<Cell> &cells, int columns, int rows);
    const Glyph &glyphOf(char32_t character, int width, int height);

    QHash<char32_t, Glyph> m_glyphs;
    QString m_font;
    int m_width = 0;
};

} // namespace chrono_text
