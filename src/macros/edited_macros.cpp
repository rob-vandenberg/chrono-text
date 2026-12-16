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
// edited_macros.cpp 0.2.111

// --- Version history ----------------------------------------------------
// v0.2.111: The name of a command with its menu
// v0.2.110: A macro has one key
// v0.2.109: Finds a wrong regular expression, and holds the last recording
// v0.2.108: Initial release

namespace chrono_text {

namespace {

const Macro *findIn(const QList<Macro> &macros, const QString &id)
{
    const auto found = std::find_if(macros.cbegin(), macros.cend(), [&id](const Macro &each) { return each.id == id; });
    return found == macros.cend() ? nullptr : &*found;
}

} // namespace

EditedMacros::EditedMacros(KeyboardCommands &commands)
    : m_commands(commands)
    , m_macros(inUse())
    , m_before(m_macros)
{
}

QList<Macro> EditedMacros::inUse() const
{
    QList<Macro> all = m_commands.macros()->all();
    if (const MacroSteps &recording = m_commands.macros()->recording(); !recording.isEmpty())
        all.prepend({{}, Macros::recordingName(), {}, recording});
    return all;
}

const Macro *EditedMacros::find(const QString &id) const
{
    return findIn(m_macros, id);
}

void EditedMacros::rename(const QString &id, const QString &name)
{
    for (Macro &macro : m_macros) {
        if (macro.id == id)
            macro.name = name;
    }
}

void EditedMacros::nameRecording()
{
    for (QList<Macro> *macros : {&m_macros, &m_before}) {
        if (!macros->isEmpty() && isRecording(macros->constFirst()))
            macros->first().name = Macros::recordingName();
    }
}

void EditedMacros::setSteps(const QString &id, const MacroSteps &steps)
{
    for (Macro &macro : m_macros) {
        if (macro.id == id)
            macro.steps = steps;
    }
}

void EditedMacros::remove(const QString &id)
{
    m_keys.remove(KeyboardCommands::macroCommand(id));
    m_macros.removeIf([&id](const Macro &each) { return each.id == id; });
}

void EditedMacros::revert()
{
    m_macros = inUse();
    m_before = m_macros;
    m_keys.clear();
}

bool EditedMacros::takeOver()
{
    const QList<Macro> now = inUse();
    QList<Macro> all;
    for (const Macro &macro : now) {
        const Macro *before = findIn(m_before, macro.id);
        const Macro *edited = find(macro.id);
        const bool isNew = before == nullptr || (isRecording(macro) && before->steps != macro.steps);
        if (isNew || (edited != nullptr && *edited == *before))
            all.append(macro);
        else if (edited != nullptr)
            all.append(*edited);
    }
    const bool isOther = all != m_macros;
    m_macros = all;
    m_before = now;
    // A key that was given to another command elsewhere stays there.
    const Keys changed = m_keys;
    const QList<Action> others = actions();
    for (auto each = changed.cbegin(); each != changed.cend(); ++each) {
        QList<QKeySequence> keys = each.value();
        for (const Action &other : others) {
            if (other.id == each.key() || changed.contains(other.id) || mayShareKey(other.id, each.key()))
                continue;
            for (const QKeySequence &taken : m_commands.keys(other.id))
                keys.removeIf([this, &taken](const QKeySequence &key) { return isInTheWay(key, taken); });
        }
        // The one key of a macro that is gone so: the key that it was to replace stays, unless another got that one here.
        if (hasOneKey(each.key()) && keys.isEmpty() && !each.value().isEmpty()) {
            keys = m_commands.keys(each.key());
            for (auto given = changed.cbegin(); given != changed.cend(); ++given) {
                if (given.key() == each.key() || mayShareKey(given.key(), each.key()))
                    continue;
                for (const QKeySequence &taken : given.value())
                    keys.removeIf([this, &taken](const QKeySequence &key) { return isInTheWay(key, taken); });
            }
        }
        const bool isThere = std::any_of(others.cbegin(), others.cend(), [&each](const Action &action) { return action.id == each.key(); });
        if (!isThere || keys == m_commands.keys(each.key()))
            m_keys.remove(each.key());
        else
            m_keys.insert(each.key(), keys);
    }
    return isOther;
}

bool EditedMacros::hasChanges() const
{
    return !m_keys.isEmpty() || m_macros != m_before;
}

QString EditedMacros::expressionError() const
{
    for (const Macro &macro : m_macros) {
        const Macro *saved = m_commands.macros()->find(macro.id);
        const MacroSteps before = isRecording(macro) ? m_commands.macros()->recording() : saved != nullptr ? saved->steps : MacroSteps();
        for (const MacroStep &step : macro.steps) {
            if (!step.search || before.contains(step))
                continue;
            if (const QString error = step.search->expressionError(); !error.isEmpty())
                return error;
        }
    }
    return {};
}

bool EditedMacros::hasRecordingName() const
{
    return std::any_of(m_macros.cbegin(), m_macros.cend(), [this](const Macro &macro) {
        if (isRecording(macro) || macro.name != Macros::recordingName())
            return false;
        const Macro *before = m_commands.macros()->find(macro.id);
        return before == nullptr || before->name != macro.name;
    });
}

void EditedMacros::keep()
{
    QList<Macro> saved = m_macros;
    const MacroSteps recording = !saved.isEmpty() && isRecording(saved.constFirst()) ? saved.takeFirst().steps : MacroSteps();
    if (recording != m_commands.macros()->recording())
        m_commands.macros()->setRecording(recording);
    m_commands.changeMacros(saved, m_keys);
    m_keys.clear();
    m_before = m_macros;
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

QString EditedMacros::fullName(const Action &action) const
{
    return m_commands.fullName(action);
}

bool EditedMacros::isSameKey(const QKeySequence &a, const QKeySequence &b) const
{
    return m_commands.isSameKey(a, b);
}

bool EditedMacros::hasOneKey(const QString &id) const
{
    return m_commands.hasOneKey(id);
}

bool EditedMacros::mayShareKey(const QString &a, const QString &b) const
{
    return m_commands.mayShareKey(a, b);
}

} // namespace chrono_text
