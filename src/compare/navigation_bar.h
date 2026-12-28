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
#include <QImage>
#include <QTimer>
#include <QWidget>

#include <array>
#include <cstdint>
#include <vector>

// --- Version ------------------------------------------------------------
// navigation_bar.h 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Initial release

class QSettings;

namespace chrono_text {

class CompareCommands;
class DocumentTabs;
class TextStyler;

// The differences of the whole texts that are compared, in a column for each, right of the texts: the one that stands left or above has the left column.
// A frame shows the part in view. It can be made wider at its left edge.
class NavigationBar : public QWidget
{
    Q_OBJECT

public:
    // `settings` may be null.
    NavigationBar(CompareCommands *compare, DocumentTabs *tabs, TextStyler *styler, QSettings *settings);

    // How high a row of the texts is here, in pixels.
    double rowHeight() const;
    // Where the frame is.
    QRectF frame() const;
    // The place of a column: 0 the left one.
    QRect column(int number) const;

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;

private:
    struct Piece {
        std::int64_t first = 0;
        std::int64_t end = 0;
        int color = 0;  // a mark of compare_look, or `space`
    };
    static constexpr int space = 4;
    void follow();
    void readAgain();
    void read();
    void useWidth();
    int grip() const;
    void scrollTo(double y) const;

    CompareCommands *m_compare;
    DocumentTabs *m_tabs;
    TextStyler *m_styler;
    QSettings *m_settings;
    std::array<std::vector<Piece>, 2> m_pieces;  // of the columns
    bool m_isRead = false;
    int m_width;  // at 100% scaling
    enum class Drag { None, Frame, Width };
    Drag m_drag = Drag::None;
    double m_dragStart = 0;        // where the mouse went down, and
    std::int64_t m_dragFirst = 0;  // the first row in view then, or the width
};

} // namespace chrono_text
