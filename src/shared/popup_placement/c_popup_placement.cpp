// SPDX-License-Identifier: AGPL-3.0-only
//
// CPopupPlacement, which opens every menu and dropdown list inside its window.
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

#include "shared/popup_placement/c_popup_placement.h"

#include <QApplication>
#include <QComboBox>
#include <QContextMenuEvent>
#include <QMenu>
#include <QMenuBar>
#include <QMouseEvent>
#include <QScreen>

#include <initializer_list>

// --- Version ------------------------------------------------------------
// c_popup_placement.cpp 0.1.48

// --- Version history ----------------------------------------------------
// v0.1.48: Initial release

namespace {

// One direction of a place: a start, for a popup that is `length` long.
struct Room
{
    int first;  // the first pixel of the window
    int end;    // the one after its last
};

Room across(const QRect &room)
{
    return {room.left(), room.right() + 1};
}

Room down(const QRect &room)
{
    return {room.top(), room.bottom() + 1};
}

// The first of the wanted starts that lies in the room, else the one Qt chose.
int chosenStart(std::initializer_list<int> wanted, int length, Room room, int chosenByQt)
{
    for (const int start : wanted) {
        if (start >= room.first && start + length <= room.end)
            return start;
    }
    return chosenByQt;
}

QRect onScreen(const QWidget *widget, const QRect &part)
{
    return {widget->mapToGlobal(part.topLeft()), part.size()};
}

// The open menu that shows `menu` as its submenu; none for a menu that stands by itself.
QMenu *menuAbove(const QMenu *menu)
{
    for (QObject *holder : menu->menuAction()->associatedObjects()) {
        auto *above = qobject_cast<QMenu *>(holder);
        if (above != nullptr && above != menu && above->isVisible() && above->activeAction() == menu->menuAction())
            return above;
    }
    return nullptr;
}

struct Opener
{
    QWidget *window;
    QRect place;
};

// The word in the menu bar, or the button, that opened `menu` beside it. The same menu may also open at the mouse, far away.
std::optional<Opener> openerOf(const QMenu *menu)
{
    constexpr int nearby = 4;
    for (QObject *holder : menu->menuAction()->associatedObjects()) {
        auto *widget = qobject_cast<QWidget *>(holder);
        if (widget == nullptr || !widget->isVisible() || qobject_cast<QMenu *>(widget) != nullptr)
            continue;
        QRect part = widget->rect();
        if (const auto *bar = qobject_cast<QMenuBar *>(widget); bar != nullptr) {
            if (bar->activeAction() != menu->menuAction())
                continue;
            part = bar->actionGeometry(menu->menuAction());
        }
        const QRect place = onScreen(widget, part);
        if (place.adjusted(-nearby, -nearby, nearby, nearby).intersects(menu->geometry()))
            return Opener{widget->window(), place};
    }
    return std::nullopt;
}

} // namespace

void CPopupPlacement::install()
{
    static QPointer<CPopupPlacement> only;
    if (only == nullptr) {
        only = new CPopupPlacement(qApp);
        qApp->installEventFilter(only);
    }
}

bool CPopupPlacement::eventFilter(QObject *watched, QEvent *event)
{
    if (!watched->isWidgetType())
        return false;
    auto *widget = static_cast<QWidget *>(watched);
    const bool isPopup = widget->window()->windowType() == Qt::Popup;
    switch (event->type()) {
    case QEvent::MouseButtonPress:
    case QEvent::MouseButtonRelease:
        if (!isPopup) {
            m_mouse = static_cast<QMouseEvent *>(event)->globalPosition().toPoint();
            m_mouseWindow = widget->window();
        }
        break;
    case QEvent::ContextMenu:
        if (!isPopup) {
            m_mouse = static_cast<QContextMenuEvent *>(event)->globalPos();
            m_mouseWindow = widget->window();
        }
        break;
    case QEvent::KeyPress:
        m_mouse.reset();
        break;
    case QEvent::Show:
        // Qt has chosen the place and the size now, and nothing is on the screen yet.
        if (!widget->isWindow() || !isPopup)
            break;
        if (auto *menu = qobject_cast<QMenu *>(widget); menu != nullptr)
            placeMenu(menu);
        else if (const auto *field = qobject_cast<QComboBox *>(widget->parentWidget()); field != nullptr)
            placeList(widget, field);
        break;
    default:
        break;
    }
    return false;
}

QRect CPopupPlacement::roomAt(const QPoint &place) const
{
    const QRect window = onScreen(m_window, m_window->rect());
    const QScreen *screen = QGuiApplication::screenAt(place);
    return window.intersected((screen != nullptr ? screen : m_window->screen())->availableGeometry());
}

void CPopupPlacement::placeMenu(QMenu *menu)
{
    const QRect byQt = menu->geometry();
    const bool isMirrored = menu->isRightToLeft();
    QPoint place;
    if (const QMenu *above = menuAbove(menu); above != nullptr) {
        if (m_window == nullptr)
            return;
        const QRect row = onScreen(above, above->actionGeometry(menu->menuAction()));
        const QRect room = roomAt(row.center());
        // On the other side it lies over the edge of its menu as far as on this side.
        const bool isRight = byQt.center().x() > above->geometry().center().x();
        const int overlap = isRight ? above->geometry().right() + 1 - byQt.left() : byQt.right() + 1 - above->geometry().left();
        const int otherSide = isRight ? above->geometry().left() + overlap - byQt.width() : above->geometry().right() + 1 - overlap;
        place.setX(chosenStart({byQt.left(), otherSide}, byQt.width(), across(room), byQt.left()));
        place.setY(chosenStart({byQt.top(), room.bottom() + 1 - byQt.height()}, byQt.height(), down(room), byQt.top()));
        // It stays beside its own row, also when that row sticks out of the window.
        if (place.y() + byQt.height() <= row.center().y())
            place.setY(byQt.top());
    } else if (const std::optional<Opener> opener = openerOf(menu); opener.has_value()) {
        m_window = opener->window;
        const QRect room = roomAt(opener->place.center());
        const int leftEdges = opener->place.left();
        const int rightEdges = opener->place.right() + 1 - byQt.width();
        place.setX(chosenStart({isMirrored ? rightEdges : leftEdges, isMirrored ? leftEdges : rightEdges}, byQt.width(), across(room), byQt.left()));
        place.setY(chosenStart({byQt.top(), opener->place.top() - byQt.height()}, byQt.height(), down(room), byQt.top()));
    } else {
        // At the mouse, or where the program asked for it. Qt may have moved it from there for the screen's edge.
        const bool isAtMouse = m_mouse.has_value() && m_mouseWindow != nullptr && byQt.adjusted(-1, -1, 1, 1).contains(*m_mouse);
        const QPoint asked = isAtMouse ? *m_mouse : byQt.topLeft();
        m_window = isAtMouse ? m_mouseWindow.data() : QApplication::activeWindow();
        if (menu->parentWidget() != nullptr && !isAtMouse)
            m_window = menu->parentWidget()->window();
        if (m_window == nullptr)
            return;
        const QRect room = roomAt(asked);
        const int toTheRight = asked.x();
        const int toTheLeft = asked.x() - byQt.width();
        place.setX(chosenStart({isMirrored ? toTheLeft : toTheRight, isMirrored ? toTheRight : toTheLeft}, byQt.width(), across(room), byQt.left()));
        place.setY(chosenStart({asked.y(), asked.y() - byQt.height()}, byQt.height(), down(room), byQt.top()));
    }
    if (place != byQt.topLeft())
        menu->move(place);
}

void CPopupPlacement::placeList(QWidget *list, const QComboBox *field)
{
    m_window = field->window();
    const QRect byQt = list->geometry();
    const QRect box = onScreen(field, field->rect());
    const QRect room = roomAt(box.center());
    const bool isMirrored = field->isRightToLeft();
    const int leftEdges = box.left();
    const int rightEdges = box.right() + 1 - byQt.width();
    const QPoint place(chosenStart({isMirrored ? rightEdges : leftEdges, isMirrored ? leftEdges : rightEdges}, byQt.width(), across(room), byQt.left()),
                       chosenStart({byQt.top(), box.bottom() + 1, box.top() - byQt.height()}, byQt.height(), down(room), byQt.top()));
    if (place != byQt.topLeft())
        list->move(place);
}
