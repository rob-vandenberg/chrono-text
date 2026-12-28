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

#include <QColor>
#include <QObject>

#include <cstdint>
#include <vector>

// --- Version ------------------------------------------------------------
// line_gaps.h 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Initial release

class ScintillaEditBase;
class QPainter;
class QRect;

namespace chrono_text {

// Empty space below a line of the text, as high as some lines.
struct LineGap {
    std::ptrdiff_t line = 0;
    int rows = 0;
    int plainRows = 0;  // so many of them, the last ones, look like the paper
    bool operator==(const LineGap &) const = default;
};

// The empty spaces of one text area. They are only on the screen: nothing of them is in the text, its length, its lines or its Undo, and another text
// area with the same text doesn't show them. It lives as long as they are there, at most as long as the text area.
class LineGaps : public QObject
{
    Q_OBJECT

public:
    // Null when the text area has none.
    static LineGaps *find(const ScintillaEditBase *area);
    explicit LineGaps(ScintillaEditBase *area);
    ~LineGaps() override;

    // In the order of the lines, one for a line, at most `most` rows each.
    static constexpr int most = 32000;
    void set(const std::vector<LineGap> &gaps);
    const std::vector<LineGap> &gaps() const { return m_gaps; }
    void setColors(const QColor &background, const QColor &pattern);

    // A row of the screen, counted from the start of the text, as a row of the text without the spaces, and back.
    std::int64_t textRow(std::int64_t shownRow) const;
    std::int64_t shownRow(std::int64_t textRow) const;
    // The rows of all of them.
    std::int64_t rows() const;

    void paint(QPainter &painter) const;
    // The look of such a space. `offset`: how far above the painted part the pattern starts.
    static void paint(QPainter &painter, const QRect &place, const QColor &background, const QColor &pattern, std::int64_t offset);
    // Of the whole text area, from its left edge.
    void paintAbove(QPainter &painter, const QRect &place, std::int64_t offset) const { paint(painter, place, m_background, m_pattern, offset); }

private:
    ScintillaEditBase *m_area;
    template <typename Test>
    std::size_t firstBelow(const Test &isBelow) const;

    std::vector<LineGap> m_gaps;
    std::vector<std::int64_t> m_rowsBefore;  // of the spaces above each of them, and at the end of all
    QColor m_background;
    QColor m_pattern;
};

} // namespace chrono_text
