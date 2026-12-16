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

#include "edited_macros.h"

#include "keyboard_commands.h"

#include <algorithm>
// --- Version ------------------------------------------------------------
// edited_macros.cpp 0.2.108

// --- Version history ----------------------------------------------------
// v0.2.108: Initial release

namespace chrono_text {

EditedMacros::EditedMacros(KeyboardCommands &commands)
    : m_commands(commands)
    , m_macros(commands.macros()->all())
{
}

void EditedMacros::remove(qsizetype index)
{
    m_keys.remove(KeyboardCommands::macroCommand(m_macros[index].id));
    m_macros.removeAt(index);
}

bool EditedMacros::hasChanges() const
{
    return !m_keys.isEmpty() || m_macros != m_commands.macros()->all();
}

void EditedMacros::keep()
{
    m_commands.changeMacros(m_macros, m_keys);
    m_keys.clear();
}

QList<CShortcutProgram::Action> EditedMacros::actions() const
{
    QList<Action> all;
    for (Action action : m_commands.actions()) {
        if (KeyboardCommands::isMacro(action.id)) {
            const auto macro = std::find_if(m_macros.cbegin(), m_macros.cend(), [&action](const Macro &each) { return KeyboardCommands::macroCommand(each.id) == action.id; });
            if (macro == m_macros.cend())
                continue;  // deleted: its key is free
            action.name = macro->name;
        }
        all.append(action);
    }
    return all;
}

QList<QKeySequence> EditedMacros::keys(const QString &id) const
{
    return m_keys.contains(id) ? m_keys.value(id) : m_commands.keys(id);
}

QList<QKeySequence> EditedMacros::defaultKeys(const QString &id) const
{
    return m_commands.defaultKeys(id);
}

void EditedMacros::setKeys(const Keys &keys)
{
    for (auto each = keys.cbegin(); each != keys.cend(); ++each) {
        if (each.value() == m_commands.keys(each.key()))
            m_keys.remove(each.key());
        else
            m_keys.insert(each.key(), each.value());
    }
}

bool EditedMacros::isReserved(const QString &id, const QKeySequence &key) const
{
    return m_commands.isReserved(id, key);
}

QString EditedMacros::messageTitle() const
{
    return m_commands.messageTitle();
}

bool EditedMacros::isSameKey(const QKeySequence &a, const QKeySequence &b) const
{
    return m_commands.isSameKey(a, b);
}

bool EditedMacros::mayShareKey(const QString &a, const QString &b) const
{
    return m_commands.mayShareKey(a, b);
}

} // namespace chrono_text
