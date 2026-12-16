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

#include "menu_bar_view.h"

#include <QApplication>
#include <QEvent>
#include <QKeyEvent>
#include <QLayout>
#include <QMainWindow>
#include <QMenu>
#include <QMenuBar>
#include <QSettings>

#include <algorithm>
#include <utility>

// --- Version ------------------------------------------------------------
// menu_bar_view.cpp 0.2.88

// --- Version history ----------------------------------------------------
// v0.2.88: Initial release

namespace chrono_text {

namespace {

const QString shownKey = QStringLiteral("menu-bar/shown");
const QString buttonsKey = QStringLiteral("menu-bar/buttons");
const QString toldKey = QStringLiteral("menu-bar/told-how-to-get-it-back");

} // namespace

MenuBarView::MenuBarView(QMainWindow *window, QWidget *buttons, std::function<void(const QString &)> showMessage, QSettings *settings)
    : QObject(window)
    , m_window(window)
    , m_menuBar(window->menuBar())
    , m_buttons(buttons)
    , m_showMessage(std::move(showMessage))
    , m_settings(settings)
    , m_look(settings == nullptr ? MenuBarLook() : kept(*settings))
{
    m_menuBar->setCornerWidget(buttons, Qt::TopRightCorner);
    for (const QAction *item : m_menuBar->actions()) {
        if (const QMenu *menu = item->menu()) {
            connect(menu, &QMenu::aboutToHide, this, &MenuBarView::show, Qt::QueuedConnection);
        }
    }
    qApp->installEventFilter(this);
    show();
}

MenuBarLook MenuBarView::kept(const QSettings &settings)
{
    return {.isShown = settings.value(shownKey, true).toBool(), .hasButtons = settings.value(buttonsKey, true).toBool()};
}

void MenuBarView::write(QSettings &settings, const MenuBarLook &look)
{
    settings.setValue(shownKey, look.isShown);
    settings.setValue(buttonsKey, look.hasButtons);
}

void MenuBarView::setLook(const MenuBarLook &look)
{
    m_look = look;
    show();
}

void MenuBarView::keepLook()
{
    if (m_settings == nullptr)
        return;
    write(*m_settings, m_look);
    if (m_look.isShown || m_settings->value(toldKey, false).toBool())
        return;
    m_settings->setValue(toldKey, true);
    m_showMessage(tr("The menu bar is hidden. Press Alt or F10 to use it. To get it back: Settings › Preferences..., Window › Toolbar and menus."));
}

void MenuBarView::setAllowed(bool isAllowed)
{
    m_isAllowed = isAllowed;
    show();
}

void MenuBarView::giveRoom()
{
    if (m_menuBar->maximumHeight() > 0)
        return;
    m_menuBar->setMaximumHeight(QWIDGETSIZE_MAX);
    m_window->layout()->activate();
}

bool MenuBarView::opensAMenu(const QKeyEvent &press) const
{
    if (!(press.modifiers() & Qt::AltModifier) || press.key() == Qt::Key_Alt)
        return false;
    const QKeySequence key(press.keyCombination());
    const QList<QAction *> menus = m_menuBar->actions();
    return std::any_of(menus.begin(), menus.end(), [&key](const QAction *menu) { return QKeySequence::mnemonic(menu->text()) == key; });
}

void MenuBarView::show()
{
    const bool isInUse = m_menuBar->hasFocus() || qobject_cast<QMenu *>(QApplication::activePopupWidget()) != nullptr;
    // Without height, not hidden: the keys of a hidden menu bar don't work.
    m_menuBar->setMaximumHeight((m_look.isShown && m_isAllowed) || isInUse ? QWIDGETSIZE_MAX : 0);
    m_buttons->setVisible(m_look.hasButtons);
}

bool MenuBarView::eventFilter(QObject *watched, QEvent *event)
{
    // It has its room before a menu opens, not during it: a menu bar that changes its size forgets which menu was chosen.
    if (watched == m_menuBar && event->type() == QEvent::FocusIn)
        giveRoom();
    else if (watched == m_menuBar && event->type() == QEvent::FocusOut)
        QMetaObject::invokeMethod(this, &MenuBarView::show, Qt::QueuedConnection);
    else if (event->type() == QEvent::ShortcutOverride && m_menuBar->maximumHeight() == 0) {
        const auto *widget = qobject_cast<const QWidget *>(watched);
        if (widget != nullptr && widget->window() == m_window && opensAMenu(*static_cast<const QKeyEvent *>(event))) {
            giveRoom();
            QMetaObject::invokeMethod(this, &MenuBarView::show, Qt::QueuedConnection);  // another command can have the key
        }
    }
    return QObject::eventFilter(watched, event);
}

} // namespace chrono_text
