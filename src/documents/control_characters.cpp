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

#include "documents/control_characters.h"

#include <ScintillaEditBase.h>

#include <QAction>
#include <QCoreApplication>
#include <QInputMethodEvent>
#include <QKeyEvent>

#include <algorithm>

// --- Version ------------------------------------------------------------
// control_characters.cpp 0.1.57

// --- Version history ----------------------------------------------------
// v0.1.57: Initial release

namespace chrono_text {

ControlCharacters *ControlCharacters::of(ScintillaEditBase *area)
{
    auto *own = area->findChild<ControlCharacters *>(Qt::FindDirectChildrenOnly);
    return own != nullptr ? own : new ControlCharacters(area);
}

ControlCharacters::ControlCharacters(ScintillaEditBase *area)
    : QObject(area)
    , m_area(area)
{
    // It comes after the text area's own commands, which accept their keys.
    connect(area, &ScintillaEditBase::keyPressed, this, &ControlCharacters::take);
}

void ControlCharacters::take(QKeyEvent *event)
{
    constexpr int controlBits = 0x1F;  // what is left of a letter: Ctrl+A is 1, Ctrl+Z is 26
    if (m_isKeptOut || event->isAccepted() || event->modifiers() != Qt::ControlModifier || event->key() < Qt::Key_A || event->key() > Qt::Key_Z
        || isKeyOfCommand(event))
        return;
    // As typed: it goes to every caret, and over the next character while overtyping.
    QInputMethodEvent typed;
    typed.setCommitString(QString(QChar(event->key() & controlBits)));
    QCoreApplication::sendEvent(m_area, &typed);
    event->accept();
}

bool ControlCharacters::isKeyOfCommand(const QKeyEvent *event) const
{
    const QKeySequence key(event->keyCombination());
    const QList<QAction *> actions = m_area->window()->findChildren<QAction *>();
    return std::any_of(actions.begin(), actions.end(), [&key](const QAction *action) { return action->shortcuts().contains(key); });
}

} // namespace chrono_text
