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

#include "toolbar/toolbar_button.h"

#include "language_switch.h"
#include "chrono/sections_window/pages/c_key_question.h"

#include <QAction>
#include <QCoreApplication>
#include <QRegularExpression>

// --- Version ------------------------------------------------------------
// toolbar_button.cpp 1.0.133

// --- Version history ----------------------------------------------------
// v1.0.133: Uses the Chrono C++ library
// v0.2.120: A key of the number pad has one name, as Ctrl+Num+ and Ctrl+Num1
// v0.2.87: Initial release

namespace chrono_text {

ToolbarButton::ToolbarButton(const QString &icon, QAction *item, const char *name, bool startsGroup, QWidget *parent)
    : QToolButton(parent)
    , m_drawing(icon)
    , m_item(item)
    , m_name(name)
    , m_startsGroup(startsGroup)
{
    setObjectName(icon);
    setAutoRaise(true);
    setFocusPolicy(Qt::NoFocus);
    if (m_item != nullptr) {
        connect(m_item, &QAction::changed, this, &ToolbarButton::follow);
        connect(this, &QToolButton::clicked, m_item, &QAction::trigger);
        connect(this, &QToolButton::clicked, this, &ToolbarButton::follow);  // a click turned it on or off by itself
    }
    showTranslated(this, [this] { follow(); });
}

QString ToolbarButton::name() const
{
    if (m_name != nullptr)
        return QCoreApplication::translate("Toolbar", m_name);
    static const QRegularExpression letterMark(QStringLiteral("&(.)"));
    // The dots of an item that opens a window, and what some items say behind their name, such as "(Ctrl+Mouse Wheel Up)".
    static const QRegularExpression behind(QStringLiteral("(\\.\\.\\.|…|\\s*\\([^()]*\\))$"));
    return m_item->text().replace(letterMark, QStringLiteral("\\1")).remove(behind);
}

void ToolbarButton::follow()
{
    const QKeySequence key = m_item == nullptr ? QKeySequence() : m_item->shortcut();
    setToolTip(key.isEmpty() ? name() : QStringLiteral("%1 (%2)").arg(name(), CKeyQuestion::text(key)));
    setAccessibleName(name());
    setEnabled(m_item != nullptr && m_item->isEnabled());
    setCheckable(m_item != nullptr && m_item->isCheckable());
    setChecked(m_item != nullptr && m_item->isChecked());
}

} // namespace chrono_text
