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

#include <QAbstractScrollArea>
#include <QPoint>
#include <QPointer>
#include <QRect>

#include <vector>

class QStyleOptionTab;
class QToolButton;

// --- Version ------------------------------------------------------------
// tab_board.h 0.2.82

// --- Version history ----------------------------------------------------
// v0.2.82: Initial release

namespace chrono_text {

class DocumentTabBar;

// The same tabs at other places: in as many rows as they need, or one below the other. Qt's own tab bar can do neither. The tab bar keeps the
// tabs, their order, names, icons and buttons, and says how they look; the board only places and draws them and passes the mouse on.
class TabBoard : public QAbstractScrollArea
{
    Q_OBJECT

public:
    enum class Shape { Rows, Column };

    TabBoard(DocumentTabBar *tabs, QWidget *parent);

    void setShape(Shape shape);
    // A tab came, went, moved, or has another size.
    void placeTabs();
    // Scrolls to the current tab.
    void showCurrent();
    // In the viewport; a button that doesn't show has none.
    QRect tabRect(int index) const;
    int tabAt(const QPoint &place) const;
    QRect buttonRect(int index, const QString &name) const;

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void focusInEvent(QFocusEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;
    bool viewportEvent(QEvent *event) override;

private:
    QStyleOptionTab lookOf(int index) const;
    // Where the dot and the buttons of a tab stand.
    QRect sideRect(int index, bool isRight) const;
    QToolButton *buttonAt(int index, const QPoint &place) const;
    void drawInColumn(QPainter &painter, const QStyleOptionTab &look, int index) const;
    void drawButtons(QPainter &painter, int index) const;
    void point(int index);

    DocumentTabBar *m_tabs;
    Shape m_shape = Shape::Rows;
    std::vector<QRect> m_places;  // without the scrolling
    int m_pressedTab = -1;
    QPointer<QToolButton> m_pressedButton;
    QPointer<QToolButton> m_hovered;
    int m_middle = -1;
    int m_pointed = -1;
    QPoint m_pressedAt;
    bool m_isDragged = false;
    bool m_isScrolled = false;  // by the user, in this shape
};

} // namespace chrono_text
