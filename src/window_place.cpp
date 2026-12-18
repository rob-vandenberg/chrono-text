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

#include "window_place.h"

#include "fixed_dialog.h"
#include "settings/program_scale.h"

#include <QEvent>
#include <QGuiApplication>
#include <QScreen>
#include <QSettings>
#include <QWidget>
#include <QWindow>

#include <algorithm>

// --- Version ------------------------------------------------------------
// window_place.cpp 0.3.127

// --- Version history ----------------------------------------------------
// v0.3.127: setPlace: a window of a tab dragged out of another opens where it was let go
// v0.2.81: pause(), for a window that fills the screen for a while
// v0.1.54: A window opens where it was left: its place is given once, before it is on the screen
// v0.0.7: A maximized window keeps its normal size and place, and opens maximized again; copied from Chrono IP Scanner 1.5.148

namespace chrono_text {

namespace {

constexpr const char* pausedName = "placePaused";

QSize scaled(const QSize& atFullSize)
{
    return {scaledSize(atFullSize.width()), scaledSize(atFullSize.height())};
}

} // namespace

void takeOverGeometry(QWidget* window, QSettings& settings, const QString& oldKey, const QString& key)
{
    const QByteArray old = settings.value(oldKey).toByteArray();
    settings.remove(oldKey);
    if (old.isEmpty() || settings.contains(key + QStringLiteral("-size")) || !window->restoreGeometry(old)) {
        return;
    }
    // Kept at the scale in use now: the old value does not say which scale it was taken at.
    settings.setValue(key + QStringLiteral("-size"), QSizeF(window->size()) / (programScale() / 100.0));
    settings.setValue(key + QStringLiteral("-position"), window->pos());
}

QSize frameAround(const QWidget* window)
{
    return window->frameGeometry().size() - window->geometry().size();
}

WindowPlace::WindowPlace(QWidget* window, QSettings& settings, const QString& key, QSize first, QSize smallest)
    : QObject(window)
    , m_window(window)
    , m_settings(settings)
    , m_key(key)
    , m_first(first)
    , m_smallest(smallest)
{
    window->installEventFilter(this);
}

bool WindowPlace::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_window && event->type() == QEvent::Show && !m_placed) {
        m_placed = true;
        fitSize();
        place();
        // Some desktops tell the title bar's size only once the window is on screen: its size is fitted again then.
        QMetaObject::invokeMethod(this, &WindowPlace::fitSize, Qt::QueuedConnection);
    }
    if (watched == m_window && event->type() == QEvent::Hide && m_placed) {
        if (!m_window->property(pausedName).toBool())
            keep();
    }
    if (watched == m_window && event->type() == QEvent::DynamicPropertyChange && static_cast<const QDynamicPropertyChangeEvent*>(event)->propertyName() == pausedName
        && m_placed && m_window->property(pausedName).toBool())
        keep();
    return QObject::eventFilter(watched, event);
}

void WindowPlace::pause(QWidget* window, bool isPaused)
{
    window->setProperty(pausedName, isPaused);
}

void WindowPlace::keep()
{
    // The size at 100%, so that it scales with the program; the place as it is. A maximized window keeps the size
    // and place it had before, and that it was maximized (application-requirements.md, section 10.5 item 8).
    const double scale = programScale() / 100.0;
    const bool maximized = m_window->isMaximized();
    const QRect normal = maximized ? m_window->normalGeometry() : m_window->geometry();
    m_settings.setValue(m_key + QStringLiteral("-maximized"), maximized);
    if (normal.isValid()) {
        m_settings.setValue(m_key + QStringLiteral("-size"), QSizeF(normal.size()) / scale);
        // move() places the frame's corner: the content's corner less the frame's width and title bar.
        const QPoint frameOffset = m_window->geometry().topLeft() - m_window->pos();
        m_settings.setValue(m_key + QStringLiteral("-position"), normal.topLeft() - frameOffset);
    }
}

void WindowPlace::fitSize()
{
    const QSize frame = frameAround(m_window);
    // Never larger than the screen it opens on, so its buttons stay in reach; its smallest size neither.
    const QScreen* screen = m_window->screen();
    const QSize room = screen != nullptr ? screen->availableGeometry().size() - frame : QSize(1 << 20, 1 << 20);
    if (m_smallest.isValid()) {
        m_window->setMinimumSize((scaled(m_smallest) - frame).boundedTo(room));
    }
    const QSizeF kept = m_settings.value(m_key + QStringLiteral("-size")).toSizeF();
    if (!kept.isEmpty()) {
        m_window->resize((kept * (programScale() / 100.0)).toSize().boundedTo(room));
    } else if (m_first.isValid()) {
        m_window->resize((scaled(m_first) - frame).boundedTo(room));
    }
}

void WindowPlace::place()
{
    if (m_wanted.has_value()) {
        QPoint where = *m_wanted;
        const QScreen* screen = QGuiApplication::screenAt(where);
        if (screen == nullptr)
            screen = m_window->screen();
        if (screen != nullptr) {
            const QRect room = screen->availableGeometry();
            const QSize size = (m_window->size() + frameAround(m_window)).boundedTo(room.size());
            where.setX(std::clamp(where.x(), room.left(), room.right() + 1 - size.width()));
            where.setY(std::clamp(where.y(), room.top(), room.bottom() + 1 - size.height()));
        }
        m_window->move(where);
        m_window->windowHandle()->setFramePosition(where);
        return;
    }
    const QPoint where = m_settings.value(m_key + QStringLiteral("-position")).toPoint();
    if (m_settings.contains(m_key + QStringLiteral("-position")) && QGuiApplication::screenAt(where + QPoint(1, 1)) != nullptr) {
        m_window->move(where);
        // It is the place of the frame. The window exists already here, and move() then places its content until the size of
        // the title bar is known: on X11 it would open a title bar higher each time.
        m_window->windowHandle()->setFramePosition(where);
    } else {
        centreOnMainWindow(m_window);
    }
    if (m_settings.value(m_key + QStringLiteral("-maximized")).toBool() && !m_window->isMaximized()) {
        m_window->setWindowState(m_window->windowState() | Qt::WindowMaximized);
    }
}

} // namespace chrono_text
