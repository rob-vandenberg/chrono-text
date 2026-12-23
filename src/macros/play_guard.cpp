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

#include "play_guard.h"
#include "chrono/dialog/c_window_blocker.h"

#include "search/search_progress_window.h"

#include <QApplication>
#include <QKeyEvent>
#include <QWidget>
// --- Version ------------------------------------------------------------
// play_guard.cpp 1.2.156

// --- Version history ----------------------------------------------------
// v1.2.156: Our own modal in place of Qt's
// v0.2.107: Initial release

namespace chrono_text {

namespace {

bool isFromUser(QEvent::Type type)
{
    switch (type) {
    case QEvent::ShortcutOverride:
    case QEvent::KeyPress:
    case QEvent::KeyRelease:
    case QEvent::InputMethod:
    case QEvent::MouseButtonPress:
    case QEvent::MouseButtonRelease:
    case QEvent::MouseButtonDblClick:
    case QEvent::MouseMove:
    case QEvent::Wheel:
    case QEvent::ContextMenu:
    case QEvent::TouchBegin:
    case QEvent::TouchUpdate:
    case QEvent::TouchEnd:
    case QEvent::TabletPress:
    case QEvent::TabletRelease:
    case QEvent::TabletMove:
    case QEvent::DragEnter:
    case QEvent::DragMove:
    case QEvent::Drop:
    case QEvent::Close:
        return true;
    default:
        return false;
    }
}

} // namespace

PlayGuard::PlayGuard()
{
    qApp->installEventFilter(this);
}

PlayGuard::~PlayGuard()
{
    qApp->removeEventFilter(this);
}

bool PlayGuard::eventFilter(QObject *watched, QEvent *event)
{
    // What the macro itself sends is never spontaneous.
    if (!event->spontaneous() || !isFromUser(event->type()))
        return false;
    const auto *widget = qobject_cast<QWidget *>(watched);
    if (widget == nullptr || CWindowBlocker::current() != nullptr || qobject_cast<SearchProgressWindow *>(widget->window()) != nullptr)
        return false;
    const auto type = event->type();
    if ((type == QEvent::KeyPress || type == QEvent::ShortcutOverride) && static_cast<QKeyEvent *>(event)->key() == Qt::Key_Escape)
        m_isStopped = true;
    // Accepted, a key is no shortcut either; a window that may not close refuses.
    event->setAccepted(type != QEvent::Close);
    return true;
}

} // namespace chrono_text
