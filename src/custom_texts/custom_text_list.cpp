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

#include "custom_texts/custom_text_list.h"

#include <QAction>
#include <QGuiApplication>
#include <QKeyEvent>
#include <QScreen>

// --- Version ------------------------------------------------------------
// custom_text_list.cpp 0.1.52

// --- Version history ----------------------------------------------------
// v0.1.52: Initial release

namespace chrono_text {

CustomTextList::CustomTextList(const QList<QAction *> &items, QWidget *window)
    : QMenu(window)
{
    addActions(items);
}

void CustomTextList::openAt(const QRect &caret)
{
    const QWidget *window = parentWidget()->window();
    QRect room(window->mapToGlobal(QPoint(0, 0)), window->size());
    if (const QScreen *screen = QGuiApplication::screenAt(caret.center()); screen != nullptr)
        room = room.intersected(screen->availableGeometry());
    // It never covers the line of the caret. To the right or to the left is chosen for it, as for every menu.
    const int height = sizeHint().height();
    const bool fitsBelow = caret.bottom() + 1 + height <= room.bottom() + 1;
    const bool fitsAbove = caret.top() - height >= room.top();
    popup(QPoint(caret.left(), !fitsBelow && fitsAbove ? caret.top() - height : caret.bottom() + 1));
    setActiveAction(actions().first());
}

void CustomTextList::keyPressEvent(QKeyEvent *event)
{
    const QString text = event->text();
    const bool isModified = (event->modifiers() & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier)) != 0;
    const bool isLetter = !isModified && !text.isEmpty() && text[0].isPrint();
    if (!isLetter) {
        QMenu::keyPressEvent(event);
        return;
    }
    // Keys that follow each other make one word; after a pause a new one starts.
    constexpr qint64 pause = 1000;  // milliseconds
    if (!m_lastKey.isValid() || m_lastKey.hasExpired(pause))
        m_typed.clear();
    m_lastKey.start();
    m_typed += text;
    for (QAction *item : actions()) {
        if (QString(item->text()).replace(QStringLiteral("&&"), QStringLiteral("&")).startsWith(m_typed, Qt::CaseInsensitive)) {
            setActiveAction(item);
            return;
        }
    }
    m_typed.chop(text.size());  // no text starts so: the key counts for nothing
}

} // namespace chrono_text
