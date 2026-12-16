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

#include "documents/mouse_rules.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QContextMenuEvent>
#include <QCoreApplication>
#include <QMouseEvent>


// --- Version ------------------------------------------------------------
// mouse_rules.cpp 0.2.77

// --- Version history ----------------------------------------------------
// v0.2.77: Several selections, automatic indent, and selecting between two characters
// v0.1.43: Initial release

namespace chrono_text {

MouseRules *MouseRules::of(ScintillaEditBase *area)
{
    auto *rules = area->findChild<MouseRules *>(Qt::FindDirectChildrenOnly);
    return rules != nullptr ? rules : new MouseRules(area);
}

MouseRules::MouseRules(ScintillaEditBase *area)
    : QObject(area)
    , m_area(area)
{
    area->installEventFilter(this);
    area->viewport()->installEventFilter(this);
}

void MouseRules::set(bool ctrlClickAddsCaret, bool keepsSelectionOnRightClick, const CharacterPair &pair)
{
    m_pair = pair;
    m_ctrlClickAddsCaret = ctrlClickAddsCaret;
    m_keepsSelection = keepsSelectionOnRightClick;
}

bool MouseRules::eventFilter(QObject *, QEvent *event)
{
    switch (event->type()) {
    case QEvent::MouseButtonPress:
    case QEvent::MouseButtonDblClick: {
        // Scintilla adds carets with Ctrl only while it allows several selections. It looks at that at the press alone,
        // so this one click goes without; columns and their carets need it at every other moment.
        const auto *press = static_cast<QMouseEvent *>(event);
        if (event->type() == QEvent::MouseButtonDblClick && press->button() == Qt::LeftButton && press->modifiers() == Qt::ControlModifier
            && selectBetween(press->position().toPoint()))
            return true;
        const bool isOneCaretClick = !m_ctrlClickAddsCaret && press->button() == Qt::LeftButton && press->modifiers().testFlag(Qt::ControlModifier);
        if (isOneCaretClick != m_isOneCaretClick) {
            m_isOneCaretClick = isOneCaretClick;
            m_area->send(SCI_SETMULTIPLESELECTION, isOneCaretClick ? 0 : 1);
        }
        return false;
    }
    case QEvent::MouseMove:
    case QEvent::MouseButtonRelease:
    case QEvent::ShortcutOverride:
    case QEvent::KeyPress:
    case QEvent::FocusOut:
    case QEvent::DragEnter:
        if (m_isOneCaretClick) {
            m_isOneCaretClick = false;
            m_area->send(SCI_SETMULTIPLESELECTION, 1);
        }
        return false;
    case QEvent::ContextMenu:
        return m_keepsSelection && !m_isOpeningMenu && openMenuInSelection(*static_cast<QContextMenuEvent *>(event));
    default:
        return false;
    }
}

bool MouseRules::selectBetween(const QPoint &place)
{
    Scintilla::sptr_t margins = 0;
    for (Scintilla::uptr_t margin = 0; margin < static_cast<Scintilla::uptr_t>(m_area->send(SCI_GETMARGINS)); ++margin)
        margins += m_area->send(SCI_GETMARGINWIDTHN, margin);
    if (place.x() < margins || m_pair.opening.isEmpty() || m_pair.closing.isEmpty())
        return false;
    const Scintilla::sptr_t position = m_area->send(SCI_POSITIONFROMPOINT, static_cast<Scintilla::uptr_t>(place.x()), place.y());
    const auto at = static_cast<Scintilla::uptr_t>(position);
    const text_search::Range range = betweenCharacters(m_area, m_pair, position)
                                         .value_or(text_search::Range{m_area->send(SCI_WORDSTARTPOSITION, at, 1), m_area->send(SCI_WORDENDPOSITION, at, 1)});
    m_area->send(SCI_SETSELECTION, static_cast<Scintilla::uptr_t>(range.end), range.start);
    m_area->send(SCI_CHOOSECARETX);
    return true;
}

bool MouseRules::openMenuInSelection(const QContextMenuEvent &event)
{
    const auto count = m_area->send(SCI_GETSELECTIONS);
    for (Scintilla::sptr_t index = 0; index < count; ++index) {
        const auto number = static_cast<Scintilla::uptr_t>(index);
        const auto start = m_area->send(SCI_GETSELECTIONNSTART, number);
        if (start == m_area->send(SCI_GETSELECTIONNEND, number))
            continue;
        const QPoint inside(static_cast<int>(m_area->send(SCI_POINTXFROMPOSITION, 0, start)) + 1,
                            static_cast<int>(m_area->send(SCI_POINTYFROMPOSITION, 0, start)));
        QContextMenuEvent moved(event.reason(), inside, event.globalPos(), event.modifiers());
        m_isOpeningMenu = true;
        QCoreApplication::sendEvent(m_area->viewport(), &moved);
        m_isOpeningMenu = false;
        return true;
    }
    return false;  // nothing is selected
}

} // namespace chrono_text
