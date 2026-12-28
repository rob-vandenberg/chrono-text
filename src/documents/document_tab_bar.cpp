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


#include "documents/document_tab_bar.h"

#include "chrono/look/exact_font.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "chrono/look/scaled_style.h"
#include "chrono/look/window_colours.h"
#include "tabs/tab_look.h"

#include <QApplication>
#include <QContextMenuEvent>
#include <QEvent>
#include <QGuiApplication>
#include <QHelpEvent>
#include <QHoverEvent>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPalette>
#include <QStyle>
#include <QStyleHints>

#include <algorithm>
#include <utility>

// --- Version ------------------------------------------------------------
// document_tab_bar.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Compare
// v1.3.181: Big tabs as the small ones were, small tabs 12% smaller with text 6% smaller, and a smallest width for both
// v1.1.153: The tabs in the two tab colours of the theme; the others are dimmed with their own colour
// v1.0.133: Uses the Chrono C++ library
// v0.3.127: A tab dragged out of the window can go to another instance
// v0.2.83: Whether its area is in use, and a tab dragged away
// v0.2.82: Colors, large tabs, a menu, a middle click and what is under the mouse
// v0.1.67: Nothing follows the mouse any more; the second click of a double click on a tab that got its buttons
// v0.1.54: The tab under the mouse; a double click closes a tab; the bar and the colour of the others can be off
// v0.0.37: The tab in front has its own background
// v0.0.11: Initial release

namespace chrono_text {

namespace {

constexpr int barHeight = 3;       // pixels at 100%
// A small tab is 12% smaller than a big one, its text only 6% (the owner, 24 December 2026).
constexpr QSize leastBig(140, 32);
constexpr QSize leastSmall(120, 28);
constexpr double smallText = 0.94;
constexpr int leastAround = 2;     // above and below the text
// Between the border of a small tab and what is in it. At least 6 at the sides is asked; at some scales Qt's places are rounded to one less.
constexpr QSize smallRoom(7, leastAround);
constexpr int dimmedAlpha = 90;    // of 255: how much of the tab colour lies over a tab that is not current

} // namespace

DocumentTabBar::DocumentTabBar(QWidget *parent)
    : QTabBar(parent)
{
    setMovable(true);
    setAttribute(Qt::WA_Hover);
    setDocumentMode(true);
    setExpanding(false);
    setUsesScrollButtons(true);
    setElideMode(Qt::ElideNone);
    setSelectionBehaviorOnRemove(QTabBar::SelectRightTab);
    // The tab in front stands out (the owner, decisions 64 and 65).
    setTabColour(this, [this](bool isSelected) {
        const bool isChosen = isSelected || !m_settings.othersAreDimmed;
        if (const QColor color = m_colorOf && m_drawn >= 0 ? m_colorOf(m_drawn) : QColor(); color.isValid()) {
            constexpr double half = 0.5;  // a color is there on the other tabs too, less strong
            return isChosen ? color : tab_look::mixed(color, coloursOf(this).colour(ColourRole::Tab), half);
        }
        return coloursOf(this).colour(isChosen ? ColourRole::SelectedTab : ColourRole::Tab);
    });
}

void DocumentTabBar::paintEvent(QPaintEvent *event)
{
    QTabBar::paintEvent(event);
    QPainter painter(this);
    for (int index = 0; index < count(); ++index)
        drawOver(painter, tabRect(index), index, Qt::TopEdge);
}

void DocumentTabBar::drawOver(QPainter &painter, const QRect &tab, int index, Qt::Edge barSide) const
{
    if (index == currentIndex()) {
        constexpr double half = 0.5;
        const int width = scaledSize(barHeight);
        if (m_settings.hasBar)
            painter.fillRect(barSide == Qt::TopEdge ? QRect(tab.left(), tab.top(), tab.width(), width) : QRect(tab.left(), tab.top(), width, tab.height()),
                             m_isInUse ? palette().color(QPalette::Highlight) : tab_look::mixed(palette().color(QPalette::WindowText), palette().color(QPalette::Window), half));
        return;
    }
    // Not over a color: its name would be hard to read.
    if (!m_settings.othersAreDimmed || (m_colorOf && m_colorOf(index).isValid()))
        return;
    // Over the name alone: the tab itself has this colour already.
    QColor dimmed = coloursOf(this).colour(ColourRole::Tab);
    dimmed.setAlpha(dimmedAlpha);
    painter.fillRect(tab, dimmed);
}

void DocumentTabBar::setIsInUse(bool isInUse)
{
    m_isInUse = isInUse;
    update();
}

void DocumentTabBar::setTakesDrop(std::function<bool(const QPoint &)> takesDrop)
{
    m_takesDrop = std::move(takesDrop);
}

void DocumentTabBar::setMayLeave(std::function<bool(int)> mayLeave)
{
    m_mayLeave = std::move(mayLeave);
}

bool DocumentTabBar::showDrop(QWidget *shown, const QPoint &place)
{
    // Out of the window with its title bar and frame: a slip onto the title bar while the tabs are put in order stays a drag here.
    if (m_mayLeave && !window()->frameGeometry().contains(place) && m_mayLeave(currentIndex())) {
        shown->unsetCursor();
        emit draggedOut(currentIndex());
        return true;
    }
    if (m_takesDrop && m_takesDrop(place))
        shown->setCursor(Qt::DragMoveCursor);
    else
        shown->unsetCursor();
    return false;
}

void DocumentTabBar::setColors(std::function<QColor(int)> colorOf)
{
    m_colorOf = std::move(colorOf);
    update();
}

void DocumentTabBar::initStyleOption(QStyleOptionTab *option, int index) const
{
    QTabBar::initStyleOption(option, index);
    m_drawn = index;  // the bar draws a tab right after it asked how
}

QSize DocumentTabBar::tabSizeHint(int index) const
{
    const QSize least = m_settings.isSmall ? leastSmall : leastBig;
    const int text = fontMetrics().height() + 2 * scaledSize(leastAround);
    return {std::max(QTabBar::tabSizeHint(index).width(), scaledSize(least.width())), std::max(text, scaledSize(least.height()))};
}

std::optional<QSize> DocumentTabBar::roomAround() const
{
    return m_settings.isSmall ? std::optional(smallRoom) : std::nullopt;
}

QStyleOptionTab DocumentTabBar::lookOf(int index) const
{
    QStyleOptionTab look;
    initStyleOption(&look, index);
    return look;
}

QSize DocumentTabBar::sizeOf(int index) const
{
    return tabSizeHint(index);
}

void DocumentTabBar::drawTab(QPainter &painter, const QStyleOptionTab &look, int index, bool hasLabel) const
{
    m_drawn = index;
    painter.setFont(font());
    style()->drawControl(hasLabel ? QStyle::CE_TabBarTab : QStyle::CE_TabBarTabShape, &look, &painter, this);
}

void DocumentTabBar::setSettings(const TabSettings &settings)
{
    m_settings = settings;
    setMovable(!settings.isLocked);
    // Exact: Qt draws whole pixels only, and at 100% both sizes would be 13.
    const QFont text = QApplication::font(this);
    setFont(settings.isSmall ? exactFont(text, exactPixelSize(text) * smallText) : QFont());
    update();
}

void DocumentTabBar::placeTabs()
{
    // As for another font: Qt measures every tab again and keeps the current one in view.
    QEvent measure(QEvent::FontChange);
    QTabBar::changeEvent(&measure);
    emit placed();
}

bool DocumentTabBar::isSecondClick(int index, const QMouseEvent *event) const
{
    const QStyleHints *hints = QGuiApplication::styleHints();
    return m_pressed.isValid() && tabData(index) == m_pressed
           && event->timestamp() - m_pressedTime < static_cast<quint64>(hints->mouseDoubleClickInterval())
           && (event->globalPosition() - m_pressedAt).manhattanLength() <= hints->mouseDoubleClickDistance();
}

void DocumentTabBar::tabRemoved(int index)
{
    QTabBar::tabRemoved(index);
    m_pressed.clear();
}

void DocumentTabBar::mousePressEvent(QMouseEvent *event)
{
    const int index = tabAt(event->position().toPoint());
    rememberPress(index, event);
    m_middle = event->button() == Qt::MiddleButton ? index : -1;
    emit pointedAt(-1, {});
    QTabBar::mousePressEvent(event);
}

void DocumentTabBar::rememberPress(int index, const QMouseEvent *event)
{
    m_pressed = tabData(index);
    m_pressedAt = event->globalPosition();
    m_pressedTime = event->timestamp();
    m_isDragged = false;
    const bool isCurrent = index >= 0 && index == currentIndex() && event->button() == Qt::LeftButton;
    emit pressed();
    if (isCurrent)
        emit currentPressed();
}

void DocumentTabBar::mouseMoveEvent(QMouseEvent *event)
{
    QTabBar::mouseMoveEvent(event);
    if (!event->buttons().testFlag(Qt::LeftButton) || !m_pressed.isValid() || !isMovable())
        return;
    m_isDragged = m_isDragged || (event->globalPosition() - m_pressedAt).manhattanLength() >= QApplication::startDragDistance();
    if (m_isDragged && showDrop(this, event->globalPosition().toPoint())) {
        // The drag to another instance had the mouse until it was let go: Qt's own moving of the tab ends as at a release.
        m_isDragged = false;
        m_pressed.clear();
        QMouseEvent release(QEvent::MouseButtonRelease, event->position(), event->globalPosition(), Qt::LeftButton, Qt::NoButton, event->modifiers());
        QTabBar::mouseReleaseEvent(&release);
    }
}

void DocumentTabBar::mouseReleaseEvent(QMouseEvent *event)
{
    QTabBar::mouseReleaseEvent(event);
    unsetCursor();
    if (event->button() == Qt::LeftButton && std::exchange(m_isDragged, false) && !rect().contains(event->position().toPoint()))
        emit letGo(currentIndex(), event->globalPosition().toPoint());
    const int middle = std::exchange(m_middle, -1);
    if (event->button() == Qt::MiddleButton && middle >= 0 && tabAt(event->position().toPoint()) == middle)
        emit tabMiddleClicked(middle);
}

bool DocumentTabBar::isMenuKey(const QKeyEvent &key)
{
    return key.key() == Qt::Key_F10 && key.modifiers() == Qt::ShiftModifier;
}

void DocumentTabBar::keyPressEvent(QKeyEvent *event)
{
    if (isMenuKey(*event) && currentIndex() >= 0)
        emit menuAsked(currentIndex(), mapToGlobal(tabRect(currentIndex()).bottomLeft()));
    else
        QTabBar::keyPressEvent(event);
}

void DocumentTabBar::contextMenuEvent(QContextMenuEvent *event)
{
    const bool isByKey = event->reason() == QContextMenuEvent::Keyboard;
    const int index = isByKey ? currentIndex() : tabAt(event->pos());
    if (index >= 0)
        emit menuAsked(index, isByKey ? mapToGlobal(tabRect(index).bottomLeft()) : event->globalPos());
}

bool DocumentTabBar::event(QEvent *event)
{
    if (event->type() == QEvent::HoverMove || event->type() == QEvent::HoverLeave || event->type() == QEvent::Hide) {
        const int index = event->type() == QEvent::HoverMove ? tabAt(static_cast<QHoverEvent *>(event)->position().toPoint()) : -1;
        if (index != m_pointed) {
            m_pointed = index;
            emit pointedAt(index, index < 0 ? QRect() : QRect(mapToGlobal(tabRect(index).topLeft()), tabRect(index).size()));
        }
    }
    if (event->type() == QEvent::ToolTip && !hintsAt(tabAt(static_cast<QHelpEvent *>(event)->pos())))
        return true;
    return QTabBar::event(event);
}

void DocumentTabBar::mouseDoubleClickEvent(QMouseEvent *event)
{
    // The first click can have been on another tab, which closed and let this one come under the mouse.
    const int index = tabAt(event->position().toPoint());
    const bool isSameTab = index >= 0 && m_pressed.isValid() && tabData(index) == m_pressed;
    QTabBar::mouseDoubleClickEvent(event);
    if (event->button() == Qt::LeftButton && isSameTab)
        emit tabDoubleClicked(index);
    if (event->button() == Qt::LeftButton && index < 0 && !m_pressed.isValid())
        emit emptyDoubleClicked();
}

} // namespace chrono_text
