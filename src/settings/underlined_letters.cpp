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

#include "settings/underlined_letters.h"

#include <QAbstractButton>
#include <QApplication>
#include <QGroupBox>
#include <QInputEvent>
#include <QKeyEvent>
#include <QLabel>
#include <QTabBar>

// --- Version ------------------------------------------------------------
// underlined_letters.cpp 0.2.112

// --- Version history ----------------------------------------------------
// v0.2.112: Initial release

namespace chrono_text {

namespace {

QPointer<UnderlinedLetters> &theOne()
{
    static QPointer<UnderlinedLetters> one;
    return one;
}

bool canHaveALetter(const QWidget *widget)
{
    return qobject_cast<const QAbstractButton *>(widget) != nullptr || qobject_cast<const QLabel *>(widget) != nullptr
           || qobject_cast<const QGroupBox *>(widget) != nullptr || qobject_cast<const QTabBar *>(widget) != nullptr;
}

} // namespace

UnderlinedLetters::UnderlinedLetters(QObject *parent)
    : QObject(parent)
{
    qApp->installEventFilter(this);
    connect(qApp, &QGuiApplication::applicationStateChanged, this, [this](Qt::ApplicationState state) {
        if (state != Qt::ApplicationActive)
            show(nullptr);
    });
}

void UnderlinedLetters::follow()
{
    if (theOne() == nullptr)
        theOne() = new UnderlinedLetters(qApp);
}

bool UnderlinedLetters::showIn(const QWidget *widget)
{
    return widget != nullptr && theOne() != nullptr && theOne()->m_window != nullptr && widget->window() == theOne()->m_window;
}

bool UnderlinedLetters::eventFilter(QObject *watched, QEvent *event)
{
    switch (event->type()) {
    case QEvent::ShortcutOverride:
    case QEvent::KeyPress:
        if (static_cast<const QKeyEvent *>(event)->key() == Qt::Key_Alt) {
            if (const auto *widget = qobject_cast<QWidget *>(watched); widget != nullptr)
                show(widget->window());
            break;
        }
        [[fallthrough]];
    // The release of Alt can go to the desktop, such as after a window was moved with Alt and the mouse: the next event tells.
    case QEvent::MouseMove:
    case QEvent::MouseButtonPress:
    case QEvent::Enter:
    case QEvent::Wheel:
        if (m_window != nullptr && event->isInputEvent() && (static_cast<const QInputEvent *>(event)->modifiers() & Qt::AltModifier) == 0)
            show(nullptr);
        break;
    case QEvent::KeyRelease:
        if (const auto *release = static_cast<const QKeyEvent *>(event); release->key() == Qt::Key_Alt && !release->isAutoRepeat())
            show(nullptr);
        break;
    case QEvent::WindowDeactivate:
        if (watched == m_window)
            show(nullptr);
        break;
    default:
        break;
    }
    return false;
}

void UnderlinedLetters::show(QWidget *window)
{
    if (window == m_window)
        return;
    const QPointer<QWidget> before = m_window;
    m_window = window;
    for (const QPointer<QWidget> &changed : {before, m_window}) {
        if (changed == nullptr)
            continue;
        const QList<QWidget *> all = changed->findChildren<QWidget *>();
        for (QWidget *widget : all) {
            if (canHaveALetter(widget) && widget->window() == changed)
                widget->update();
        }
    }
}

} // namespace chrono_text
