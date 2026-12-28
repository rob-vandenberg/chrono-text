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

#include "documents/tab_settings.h"

#include <QStyleOptionTab>
#include <QTabBar>
#include <QVariant>

#include <functional>
#include <optional>

// --- Version ------------------------------------------------------------
// document_tab_bar.h 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Compare
// v1.3.181: roomAround
// v0.3.127: A tab dragged out of the window can go to another instance
// v0.2.83: Whether its area is in use, and a tab dragged away
// v0.2.82: Colors, large tabs, a menu, a middle click and what is under the mouse; what a tab looks like, for the board
// v0.1.67: Nothing follows the mouse any more; the second click of a double click on a tab that got its buttons
// v0.1.54: The tab under the mouse; a double click closes a tab; the bar and the colour of the others can be off
// v0.0.11: Initial release

namespace chrono_text {

// The row of tabs above the text: the current tab carries a coloured bar on top, the others are drawn dimmer.
class DocumentTabBar : public QTabBar
{
    Q_OBJECT

public:
    explicit DocumentTabBar(QWidget *parent = nullptr);

    void setSettings(const TabSettings &settings);
    // Pixels at 100% between the border of a tab and what is in it, at each side and above and below; none is what the style has.
    std::optional<QSize> roomAround() const;
    // Places everything in the tabs again: their icons and buttons have another size.
    void placeTabs();
    // For a press on a button in this tab: whether it is the second click of a double click whose first one chose the tab. That click
    // brought the buttons under the mouse, so it is none on a button.
    bool isSecondClick(int index, const QMouseEvent *event) const;
    // Shift+F10; for the menu key Qt sends the event of a menu itself.
    static bool isMenuKey(const QKeyEvent &key);
    void rememberPress(int index, const QMouseEvent *event);
    // Not: the bar on the active tab is gray.
    void setIsInUse(bool isInUse);
    // Whether a tab may be let go at a place on the screen that is not on these tabs: the mouse shows it.
    void setTakesDrop(std::function<bool(const QPoint &place)> takesDrop);
    // Whether the tab at an index may leave the window for another instance of Chrono Text.
    void setMayLeave(std::function<bool(int index)> mayLeave);
    // While a tab is dragged. True when it left the window and its drag went on as a drag to another instance, which is over now: the
    // caller's own dragging ends.
    bool showDrop(QWidget *shown, const QPoint &place);
    // The color of each tab; an invalid one is none.
    void setColors(std::function<QColor(int index)> colorOf);

    // For the board, which draws the same tabs at other places.
    QStyleOptionTab lookOf(int index) const;
    QSize sizeOf(int index) const;
    // Whether the hint with the path shows there: not where the preview says it.
    bool hintsAt(int index) const { return !m_settings.hasPreviews || index == currentIndex(); }
    // The shape in the tab's color, with the name when `hasLabel`.
    void drawTab(QPainter &painter, const QStyleOptionTab &look, int index, bool hasLabel) const;
    // The bar of the current tab and the veil over the others, over the drawn tab.
    void drawOver(QPainter &painter, const QRect &tab, int index, Qt::Edge barSide) const;

signals:
    // Any button, on a tab or beside the tabs.
    void pressed();
    // On the current tab, with the left button: the user chooses it, though no other one becomes current.
    void currentPressed();
    // The tab was dragged out of the window, and may leave it: the drag to another instance runs, and is over when this returns.
    void draggedOut(int index);
    // The tab was dragged away from these tabs, and let go there.
    void letGo(int index, const QPoint &place);
    // Both clicks were on this tab.
    void tabDoubleClicked(int index);
    void tabMiddleClicked(int index);
    // Beside the tabs.
    void emptyDoubleClicked();
    void menuAsked(int index, const QPoint &place);
    // Another tab is under the mouse, at this place on the screen; -1 is none.
    void pointedAt(int index, const QRect &place);
    // Every tab was placed again.
    void placed();

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;
    bool event(QEvent *event) override;
    void tabRemoved(int index) override;
    QSize tabSizeHint(int index) const override;
    void initStyleOption(QStyleOptionTab *option, int index) const override;

private:
    TabSettings m_settings;
    QVariant m_pressed;  // the data of the tab the last click was on,
    QPointF m_pressedAt;  // its place on the screen
    quint64 m_pressedTime = 0;
    std::function<QColor(int)> m_colorOf;
    mutable int m_drawn = -1;  // the tab whose shape is drawn next
    int m_middle = -1;         // the tab the middle button went down on
    int m_pointed = -1;
    bool m_isInUse = true;
    bool m_isDragged = false;
    std::function<bool(const QPoint &)> m_takesDrop;
    std::function<bool(int)> m_mayLeave;
};

} // namespace chrono_text
