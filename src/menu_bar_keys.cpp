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

#include "menu_bar_keys.h"

#include "keyboard_commands.h"
#include "chrono/look/scaled_style.h"
#include "chrono_library.h"

#include <QApplication>
#include <QFocusEvent>
#include <QKeyEvent>
#include <QMenu>
#include <QMenuBar>

#include <algorithm>

// --- Version ------------------------------------------------------------
// menu_bar_keys.cpp 1.0.133

// --- Version history ----------------------------------------------------
// v1.0.133: Uses the Chrono C++ library
// v0.0.37: Initial release

namespace chrono_text {

namespace {

constexpr Qt::KeyboardModifiers modifiersOfAKey = Qt::ShiftModifier | Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier;

QMenu *openMenu()
{
    return qobject_cast<QMenu *>(QApplication::activePopupWidget());
}

} // namespace

MenuBarKeys::MenuBarKeys(QMenuBar *menuBar, const KeyboardCommands &commands)
    : QObject(menuBar)
    , m_menuBar(menuBar)
    , m_window(menuBar->window())
    , m_commands(commands)
{
    setStyleHintAnswer([this](QStyle::StyleHint hint, const QWidget *widget) -> std::optional<int> {
        if (hint == QStyle::SH_UnderlineShortcut && (widget == m_menuBar || qobject_cast<const QMenu *>(widget) != nullptr))
            return m_showsLetters ? 1 : 0;
        // Qt starts to wait for the release of Alt by itself, and stops when the mouse moves. Not here: it never starts.
        if (hint == QStyle::SH_MenuBar_AltKeyNavigation && m_isAltArriving)
            return 0;
        return std::nullopt;
    });
    qApp->installEventFilter(this);
    connect(qApp, &QApplication::focusChanged, this, [this](QWidget *before, QWidget *now) {
        if (now == m_menuBar && before != nullptr && before->window() == m_window)
            m_before = before;
    });
    connect(qApp, &QGuiApplication::applicationStateChanged, this, [this](Qt::ApplicationState state) {
        if (state == Qt::ApplicationActive)
            return;
        m_isAltAlone = false;
        leave();
    });
}

MenuBarKeys::~MenuBarKeys()
{
    setStyleHintAnswer({});
}

bool MenuBarKeys::showsLetters() const
{
    return m_showsLetters;
}

bool MenuBarKeys::eventFilter(QObject *watched, QEvent *event)
{
    const auto *widget = qobject_cast<QWidget *>(watched);
    if (widget == nullptr || m_isEntering)
        return false;
    const bool isOurs = widget->window() == m_window || qobject_cast<const QMenu *>(widget) != nullptr;
    switch (event->type()) {
    case QEvent::ShortcutOverride:
    case QEvent::KeyPress:
        return isOurs && keyPressed(*static_cast<const QKeyEvent *>(event), event->type() == QEvent::ShortcutOverride);
    case QEvent::KeyRelease: {
        const auto *release = static_cast<const QKeyEvent *>(event);
        if (isOurs && release->key() == Qt::Key_Alt && !release->isAutoRepeat())
            altReleased();
        return false;
    }
    case QEvent::MouseButtonPress:
    case QEvent::MouseButtonDblClick:
        m_isAltAlone = false;
        showLetters(false);
        // Once the click did its work: it may have opened a menu, or closed one.
        QMetaObject::invokeMethod(this, &MenuBarKeys::leaveWithoutMenu, Qt::QueuedConnection);
        return false;
    case QEvent::Wheel:
        m_isAltAlone = false;
        return false;
    case QEvent::WindowDeactivate:
        if (widget == m_window) {
            m_isAltAlone = false;
            // Once it is known whether a menu took the window's place.
            QMetaObject::invokeMethod(this, &MenuBarKeys::leaveWithoutMenu, Qt::QueuedConnection);
        }
        return false;
    case QEvent::FocusOut:
        if (widget == m_menuBar && static_cast<const QFocusEvent *>(event)->reason() != Qt::PopupFocusReason)
            showLetters(false);
        return false;
    default:
        return false;
    }
}

bool MenuBarKeys::keyPressed(const QKeyEvent &press, bool isBeforeShortcuts)
{
    m_isAltArriving = isBeforeShortcuts && press.key() == Qt::Key_Alt;
    if (press.isAutoRepeat())
        return false;
    const Qt::KeyboardModifiers modifiers = press.modifiers() & modifiersOfAKey;
    if (press.key() == Qt::Key_Alt) {
        // At the first event of the press: a menu closes by itself at a later one.
        if (!m_isAltAlone)
            m_isFromMenus = isInMenuBar() || openMenu() != nullptr;
        m_isAltAlone = (modifiers & ~Qt::AltModifier) == 0;
        if (m_isAltAlone && openMenu() == nullptr)
            showLetters(true);
        return false;
    }
    m_isAltAlone = false;
    const bool isF10 = press.key() == Qt::Key_F10 && modifiers == Qt::NoModifier && !m_commands.isUsedInMainWindow(QKeySequence(Qt::Key_F10));
    if (isF10) {
        m_isFromMenus = isInMenuBar() || openMenu() != nullptr;
        if (!isBeforeShortcuts)
            QMetaObject::invokeMethod(this, &MenuBarKeys::toggle, Qt::QueuedConnection);
        return !isBeforeShortcuts;
    }
    // Before the shortcuts are tried, so that the key finds the text with the focus.
    if (isBeforeShortcuts && isInMenuBar() && openMenu() == nullptr && isForTheProgram(press))
        leave();
    return false;
}

void MenuBarKeys::altReleased()
{
    if (m_isAltAlone)
        QMetaObject::invokeMethod(this, &MenuBarKeys::toggle, Qt::QueuedConnection);
    else if (!isInMenuBar() && openMenu() == nullptr)
        showLetters(false);
    m_isAltAlone = false;
}

void MenuBarKeys::toggle()
{
    if (m_isFromMenus) {
        leave();
        return;
    }
    // Alt pressed and released, as Qt's menu bar waits for it. The press is without Alt among its modifiers, as from the
    // keyboard: Qt adds the key itself.
    m_isEntering = true;
    QKeyEvent press(QEvent::ShortcutOverride, Qt::Key_Alt, Qt::NoModifier);
    QCoreApplication::sendEvent(m_window, &press);
    QKeyEvent release(QEvent::KeyRelease, Qt::Key_Alt, Qt::NoModifier);
    QCoreApplication::sendEvent(m_window, &release);
    m_isEntering = false;
    showLetters(isInMenuBar());
}

void MenuBarKeys::leave()
{
    while (QMenu *menu = openMenu()) {
        menu->close();
        if (openMenu() == menu)
            break;
    }
    if (isInMenuBar()) {
        QKeyEvent escape(QEvent::KeyPress, Qt::Key_Escape, Qt::NoModifier);
        QCoreApplication::sendEvent(m_menuBar, &escape);
        // Qt gives the focus back only while it counts the menu bar as in use, no longer after another window or Alt.
        if (isInMenuBar() && m_before != nullptr)
            m_before->setFocus();
    }
    showLetters(false);
}

void MenuBarKeys::leaveWithoutMenu()
{
    if (openMenu() == nullptr)
        leave();
}

void MenuBarKeys::showLetters(bool show)
{
    if (show == m_showsLetters)
        return;
    m_showsLetters = show;
    m_menuBar->update();
    if (QMenu *menu = openMenu(); menu != nullptr)
        menu->update();
}

bool MenuBarKeys::isForTheProgram(const QKeyEvent &press) const
{
    const Qt::KeyboardModifiers modifiers = press.modifiers() & modifiersOfAKey;
    const int key = press.key();
    if (key == Qt::Key_Shift || key == Qt::Key_Control || key == Qt::Key_Meta || key == Qt::Key_AltGr)
        return false;
    if (key >= Qt::Key_F1 && key <= Qt::Key_F35)
        return true;
    if ((modifiers & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier)) == 0)
        return false;
    const QKeySequence pressed(QKeyCombination(modifiers, static_cast<Qt::Key>(key)));
    const QList<QAction *> menus = m_menuBar->actions();
    return std::none_of(menus.cbegin(), menus.cend(), [&pressed](const QAction *menu) { return QKeySequence::mnemonic(menu->text()) == pressed; });
}

bool MenuBarKeys::isInMenuBar() const
{
    return m_window->focusWidget() == m_menuBar;
}

} // namespace chrono_text
