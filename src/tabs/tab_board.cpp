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

#include "tabs/tab_board.h"

#include "documents/document_tab_bar.h"
#include "documents/pending_changes_dot.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"

#include <QApplication>
#include <QContextMenuEvent>
#include <QHelpEvent>
#include <QKeyEvent>
#include <QLayout>
#include <QMouseEvent>
#include <QPainter>
#include <QScrollBar>
#include <QStyle>
#include <QStyleOptionTab>
#include <QStyleOptionToolButton>
#include <QToolButton>
#include <QToolTip>

#include <algorithm>
#include <utility>

// --- Version ------------------------------------------------------------
// tab_board.cpp 1.0.133

// --- Version history ----------------------------------------------------
// v1.0.133: Uses the Chrono C++ library
// v0.3.127: A tab dragged out of the window can go to another instance
// v0.2.83: A tab dragged away
// v0.2.82: Initial release

namespace chrono_text {

namespace {

constexpr int columnPadding = 8;  // pixels at 100%
constexpr int columnGap = 5;
constexpr int largestShare = 2;   // the rows take at most one half of the window, and scroll beyond that

} // namespace

TabBoard::TabBoard(DocumentTabBar *tabs, QWidget *parent)
    : QAbstractScrollArea(parent)
    , m_tabs(tabs)
{
    setFrameShape(QFrame::NoFrame);
    setFocusPolicy(Qt::TabFocus);  // as the tab bar
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    viewport()->setMouseTracking(true);
    viewport()->setAutoFillBackground(false);
    connect(m_tabs, &QTabBar::currentChanged, this, &TabBoard::placeTabs);
    connect(m_tabs, &QTabBar::tabMoved, this, &TabBoard::placeTabs);
    connect(verticalScrollBar(), &QScrollBar::actionTriggered, this, [this] { m_isScrolled = true; });
    connect(m_tabs, &DocumentTabBar::placed, this, &TabBoard::placeTabs);
}

void TabBoard::setShape(Shape shape)
{
    m_isScrolled = m_isScrolled && m_shape == shape;
    m_shape = shape;
    setMinimumHeight(0);
    setMaximumHeight(QWIDGETSIZE_MAX);
    placeTabs();
    showCurrent();
}

void TabBoard::placeTabs()
{
    if (isHidden())
        return;
    m_places.clear();
    int row = 0;  // every tab as high as the highest: that of the buttons or not
    for (int index = 0; index < m_tabs->count(); ++index)
        row = std::max(row, m_tabs->sizeOf(index).height());
    int height = 0;
    const int width = viewport()->width();
    int x = 0;
    for (int index = 0; index < m_tabs->count(); ++index) {
        const QSize size(m_shape == Shape::Column ? width : std::min(m_tabs->sizeOf(index).width(), width), row);
        if (index > 0 && (m_shape == Shape::Column || x + size.width() > width)) {
            x = 0;
            height += row;
        }
        m_places.emplace_back(QPoint(x, height), size);
        x += size.width();
    }
    height += row;
    if (m_shape == Shape::Rows) {
        const int most = std::max(row, window()->height() / largestShare);
        setFixedHeight(std::min(height, most - most % std::max(row, 1)));
    }
    verticalScrollBar()->setSingleStep(row);
    verticalScrollBar()->setPageStep(viewport()->height());
    verticalScrollBar()->setRange(0, std::max(0, height - viewport()->height()));
    viewport()->update();
}

void TabBoard::showCurrent()
{
    const int index = m_tabs->currentIndex();
    if (index < 0 || index >= static_cast<int>(m_places.size()))
        return;
    const QRect place = m_places[static_cast<std::size_t>(index)];
    QScrollBar *bar = verticalScrollBar();
    if (place.top() < bar->value())
        bar->setValue(place.top());
    else if (place.bottom() >= bar->value() + viewport()->height())
        bar->setValue(place.bottom() + 1 - viewport()->height());
}

QRect TabBoard::tabRect(int index) const
{
    if (index < 0 || index >= static_cast<int>(m_places.size()))
        return {};
    return m_places[static_cast<std::size_t>(index)].translated(0, -verticalScrollBar()->value());
}

int TabBoard::tabAt(const QPoint &place) const
{
    for (int index = 0; index < static_cast<int>(m_places.size()); ++index) {
        if (tabRect(index).contains(place))
            return index;
    }
    return -1;
}

QStyleOptionTab TabBoard::lookOf(int index) const
{
    QStyleOptionTab look = m_tabs->lookOf(index);
    look.rect = tabRect(index);
    look.position = QStyleOptionTab::OnlyOneTab;
    look.selectedPosition = QStyleOptionTab::NotAdjacent;
    look.state.setFlag(QStyle::State_HasFocus, hasFocus() && index == m_tabs->currentIndex());
    look.state.setFlag(QStyle::State_MouseOver, index == m_pointed);
    return look;
}

QRect TabBoard::sideRect(int index, bool isRight) const
{
    const QWidget *side = m_tabs->tabButton(index, isRight ? QTabBar::RightSide : QTabBar::LeftSide);
    if (side == nullptr || side->width() == 0)
        return {};
    const QRect tab = tabRect(index);
    if (m_shape == Shape::Column) {
        const int x = isRight ? tab.right() + 1 - scaledSize(columnPadding) - side->width() : tab.left() + scaledSize(columnPadding);
        return {QPoint(x, tab.top() + (tab.height() - side->height()) / 2), side->size()};
    }
    const QStyleOptionTab look = lookOf(index);
    return {m_tabs->style()->subElementRect(isRight ? QStyle::SE_TabBarTabRightButton : QStyle::SE_TabBarTabLeftButton, &look, m_tabs).topLeft(), side->size()};
}

QToolButton *TabBoard::buttonAt(int index, const QPoint &place) const
{
    const QWidget *side = index < 0 ? nullptr : m_tabs->tabButton(index, QTabBar::RightSide);
    const QRect where = side == nullptr ? QRect() : sideRect(index, true);
    if (!where.contains(place))
        return nullptr;
    for (QToolButton *button : side->findChildren<QToolButton *>()) {
        if (!button->isHidden() && button->geometry().translated(where.topLeft()).contains(place))
            return button;
    }
    return nullptr;
}

QRect TabBoard::buttonRect(int index, const QString &name) const
{
    const QWidget *side = m_tabs->tabButton(index, QTabBar::RightSide);
    const auto *button = side == nullptr ? nullptr : side->findChild<QToolButton *>(name);
    if (button == nullptr || button->isHidden())
        return {};
    return button->geometry().translated(sideRect(index, true).topLeft());
}

void TabBoard::paintEvent(QPaintEvent *event)
{
    QPainter painter(viewport());
    painter.fillRect(event->rect(), palette().color(QPalette::Window));
    for (int index = 0; index < static_cast<int>(m_places.size()) && index < m_tabs->count(); ++index) {
        const QRect tab = tabRect(index);
        if (!tab.intersects(event->rect()))
            continue;
        painter.save();
        painter.setClipRect(tab);
        const QStyleOptionTab look = lookOf(index);
        if (m_shape == Shape::Column)
            drawInColumn(painter, look, index);
        else
            m_tabs->drawTab(painter, look, index, true);
        m_tabs->drawOver(painter, tab, index, m_shape == Shape::Column ? Qt::LeftEdge : Qt::TopEdge);
        if (const auto *dot = qobject_cast<PendingChangesDot *>(m_tabs->tabButton(index, QTabBar::LeftSide)))
            dot->draw(painter, sideRect(index, false));
        drawButtons(painter, index);
        painter.restore();
    }
}

// Drawn here: a widget of the hidden tab bar can't be rendered while the window paints, Qt would give the bar its place back for that.
void TabBoard::drawButtons(QPainter &painter, int index) const
{
    const QWidget *side = m_tabs->tabButton(index, QTabBar::RightSide);
    if (side == nullptr)
        return;
    const QPoint corner = sideRect(index, true).topLeft();
    for (const QToolButton *button : side->findChildren<QToolButton *>()) {
        if (button->isHidden())
            continue;
        QStyleOptionToolButton look;
        look.initFrom(button);
        look.state = QStyle::State_Enabled | QStyle::State_AutoRaise;
        look.state.setFlag(QStyle::State_On, button->isChecked());
        look.state.setFlag(QStyle::State_MouseOver, button == m_hovered);
        look.state.setFlag(QStyle::State_Raised, button == m_hovered && button != m_pressedButton);
        look.state.setFlag(QStyle::State_Sunken, button == m_pressedButton);
        look.rect = QRect(QPoint(), button->size());
        look.icon = button->icon();
        look.iconSize = button->iconSize();
        look.toolButtonStyle = Qt::ToolButtonIconOnly;
        look.subControls = QStyle::SC_ToolButton;
        look.activeSubControls = look.state.testFlag(QStyle::State_Sunken) ? QStyle::SC_ToolButton : QStyle::SC_None;
        painter.save();
        painter.translate(corner + button->pos());
        button->style()->drawComplexControl(QStyle::CC_ToolButton, &look, &painter, button);
        painter.restore();
    }
}

// The name at the left, cut in the middle where the column is too narrow.
void TabBoard::drawInColumn(QPainter &painter, const QStyleOptionTab &look, int index) const
{
    m_tabs->drawTab(painter, look, index, false);
    const QRect left = sideRect(index, false);
    const QRect right = sideRect(index, true);
    int start = look.rect.left() + scaledSize(columnPadding);
    if (!left.isEmpty()) {
        start = left.right() + 1 + scaledSize(columnGap);
    } else if (!look.icon.isNull()) {
        const QRect icon(QPoint(start, look.rect.top() + (look.rect.height() - look.iconSize.height()) / 2), look.iconSize);
        look.icon.paint(&painter, icon);
        start = icon.right() + 1 + scaledSize(columnGap);
    }
    const int end = (right.isEmpty() ? look.rect.right() - scaledSize(columnPadding) : right.left() - scaledSize(columnGap));
    const QRect room(start, look.rect.top(), std::max(0, end - start), look.rect.height());
    QString name = m_tabs->tabText(index);
    name.replace(QStringLiteral("&&"), QStringLiteral("&"));
    painter.setPen(look.palette.color(QPalette::WindowText));
    painter.drawText(room, Qt::AlignVCenter | Qt::AlignLeft | Qt::TextSingleLine, look.fontMetrics.elidedText(name, Qt::ElideMiddle, room.width()));
    if (look.state.testFlag(QStyle::State_HasFocus)) {
        painter.setPen(look.palette.color(QPalette::Highlight));
        painter.drawRect(look.rect.adjusted(0, 0, -1, -1));
    }
}

void TabBoard::resizeEvent(QResizeEvent *event)
{
    QAbstractScrollArea::resizeEvent(event);
    placeTabs();
    if (!m_isScrolled)
        verticalScrollBar()->setValue(0);  // no further than the current tab needs
    showCurrent();
}

void TabBoard::mousePressEvent(QMouseEvent *event)
{
    const QPoint place = event->position().toPoint();
    const int index = tabAt(place);
    point(-1);
    // A click that chose the tab brought its buttons under the mouse: the second one of a double click belongs to the tab.
    QToolButton *button = event->button() == Qt::LeftButton && !m_tabs->isSecondClick(index, event) ? buttonAt(index, place) : nullptr;
    m_tabs->rememberPress(index, event);
    m_pressedAt = place;
    m_pressedButton = button;
    m_isDragged = false;
    viewport()->update();
    m_middle = event->button() == Qt::MiddleButton ? index : -1;
    m_pressedTab = event->button() == Qt::LeftButton && button == nullptr ? index : -1;
    if (m_pressedTab >= 0)
        m_tabs->setCurrentIndex(m_pressedTab);
}

void TabBoard::mouseMoveEvent(QMouseEvent *event)
{
    const QPoint place = event->position().toPoint();
    const int index = tabAt(place);
    if (event->buttons() == Qt::NoButton) {
        point(index);
        if (QToolButton *hovered = buttonAt(index, place); hovered != m_hovered) {
            m_hovered = hovered;
            viewport()->update();
        }
        return;
    }
    if (m_pressedTab < 0 || !m_tabs->isMovable())
        return;
    m_isDragged = m_isDragged || (place - m_pressedAt).manhattanLength() >= QApplication::startDragDistance();
    if (m_isDragged && m_tabs->showDrop(viewport(), event->globalPosition().toPoint())) {
        // The drag to another instance had the mouse until it was let go.
        m_isDragged = false;
        m_pressedTab = -1;
        viewport()->update();
        return;
    }
    if (!m_isDragged || index < 0 || index == m_pressedTab)
        return;
    // Past the middle of the other tab: else two tabs of different widths would change places all the time.
    const QRect other = tabRect(index);
    const bool isLater = index > m_pressedTab;
    const bool isSameRow = other.top() == tabRect(m_pressedTab).top();
    const bool isPast = m_shape == Shape::Column ? (isLater ? place.y() > other.center().y() : place.y() < other.center().y())
                                                 : !isSameRow || (isLater ? place.x() > other.center().x() : place.x() < other.center().x());
    if (isPast) {
        m_tabs->moveTab(m_pressedTab, index);
        m_pressedTab = index;
    }
}

void TabBoard::mouseReleaseEvent(QMouseEvent *event)
{
    const QPoint place = event->position().toPoint();
    const int index = tabAt(place);
    const QPointer<QToolButton> pressed = std::exchange(m_pressedButton, nullptr);
    const int middle = std::exchange(m_middle, -1);
    const int dragged = m_isDragged ? std::exchange(m_pressedTab, -1) : -1;
    m_pressedTab = -1;
    viewport()->unsetCursor();
    if (event->button() == Qt::LeftButton && dragged >= 0 && !viewport()->rect().contains(place))
        emit m_tabs->letGo(dragged, event->globalPosition().toPoint());
    if (event->button() == Qt::LeftButton && pressed != nullptr && buttonAt(index, place) == pressed)
        pressed->click();
    else if (event->button() == Qt::MiddleButton && middle >= 0 && middle == index)
        emit m_tabs->tabMiddleClicked(index);
    m_hovered = nullptr;
    viewport()->update();
}

void TabBoard::mouseDoubleClickEvent(QMouseEvent *event)
{
    const QPoint place = event->position().toPoint();
    const int index = tabAt(place);
    const bool isSecond = m_tabs->isSecondClick(index, event);
    if (event->button() == Qt::LeftButton && index < 0)
        emit m_tabs->emptyDoubleClicked();
    else if (event->button() == Qt::LeftButton && isSecond && !m_isDragged)
        emit m_tabs->tabDoubleClicked(index);
    else
        mousePressEvent(event);  // two quick clicks on a button are two clicks
}

void TabBoard::contextMenuEvent(QContextMenuEvent *event)
{
    const bool isByKey = event->reason() == QContextMenuEvent::Keyboard;
    const int index = isByKey ? m_tabs->currentIndex() : tabAt(event->pos());
    if (index >= 0)
        emit m_tabs->menuAsked(index, isByKey ? viewport()->mapToGlobal(tabRect(index).bottomLeft()) : event->globalPos());
}

void TabBoard::keyPressEvent(QKeyEvent *event)
{
    if (DocumentTabBar::isMenuKey(*event)) {
        if (m_tabs->currentIndex() >= 0)
            emit m_tabs->menuAsked(m_tabs->currentIndex(), viewport()->mapToGlobal(tabRect(m_tabs->currentIndex()).bottomLeft()));
        return;
    }
    const bool isBack = event->key() == Qt::Key_Left || event->key() == Qt::Key_Up;
    const bool isOn = event->key() == Qt::Key_Right || event->key() == Qt::Key_Down;
    if ((event->modifiers() & ~Qt::KeypadModifier) != Qt::NoModifier || (!isBack && !isOn)) {
        event->ignore();
        return;
    }
    m_tabs->setCurrentIndex(std::clamp(m_tabs->currentIndex() + (isOn ? 1 : -1), 0, m_tabs->count() - 1));
}

void TabBoard::focusInEvent(QFocusEvent *event)
{
    QAbstractScrollArea::focusInEvent(event);
    viewport()->update();
}

void TabBoard::focusOutEvent(QFocusEvent *event)
{
    QAbstractScrollArea::focusOutEvent(event);
    viewport()->update();
}

void TabBoard::point(int index)
{
    if (index == m_pointed)
        return;
    m_pointed = index;
    viewport()->update();
    emit m_tabs->pointedAt(index, index < 0 ? QRect() : QRect(viewport()->mapToGlobal(tabRect(index).topLeft()), tabRect(index).size()));
}

bool TabBoard::viewportEvent(QEvent *event)
{
    if (event->type() == QEvent::Leave || event->type() == QEvent::Hide) {
        point(-1);
        m_hovered = nullptr;
        viewport()->update();
    } else if (event->type() == QEvent::ToolTip) {
        const auto *help = static_cast<QHelpEvent *>(event);
        const int index = tabAt(help->pos());
        const QToolButton *button = buttonAt(index, help->pos());
        const QString hint = button != nullptr ? button->toolTip() : index >= 0 && m_tabs->hintsAt(index) ? m_tabs->tabToolTip(index) : QString();
        QToolTip::showText(help->globalPos(), hint, viewport());
        return true;
    }
    return QAbstractScrollArea::viewportEvent(event);
}

} // namespace chrono_text
