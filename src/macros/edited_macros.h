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

#pragma once

#include "macros.h"
#include "chrono/sections_window/pages/c_keyboard_shortcuts_section.h"

#include <QList>
#include <QString>
// --- Version ------------------------------------------------------------
// edited_macros.h 2.0.199

// --- Version history ----------------------------------------------------
// v2.0.199: A shortcut with Shift and a sign is kept by its key: Ctrl+Shift+8 (D-014)
// v1.0.133: Uses the Chrono C++ library
// v0.2.111: The name of a command with its menu
// v0.2.110: A macro has one key
// v0.2.109: Finds a wrong regular expression, and holds the last recording
// v0.2.108: Initial release

namespace chrono_text {

class KeyboardCommands;

// The last recording, the saved macros and the keys as the window Edit Macros has changed them, until keep() puts them in use. The questions about a key ask this
// class, so that they know the new names and keys.
class EditedMacros : public CShortcutProgram
{
public:
    explicit EditedMacros(KeyboardCommands &commands);

    // The last recording is the first, without an id, when there is one.
    const QList<Macro> &all() const { return m_macros; }
    static bool isRecording(const Macro &macro) { return macro.id.isEmpty(); }
    const Macro *find(const QString &id) const;
    void rename(const QString &id, const QString &name);
    void nameRecording();  // in the language of now, which is no change
    void setSteps(const QString &id, const MacroSteps &steps);
    void remove(const QString &id);
    bool hasChanges() const;
    void revert();
    // Takes over what was recorded, saved or deleted elsewhere meanwhile; what the user changed here stays. True when there are other macros now.
    bool takeOver();
    // Why the regular expression of a changed step is a wrong one; empty when there is none. One that was wrong already stays as it is.
    QString expressionError() const;
    // The name of a saved macro that was changed into that of the last recording.
    bool hasRecordingName() const;
    void keep();

    QList<Action> actions() const override;
    QList<QKeySequence> keys(const QString &id) const override;
    QList<QKeySequence> defaultKeys(const QString &id) const override;
    void setKeys(const Keys &keys) override;
    void saveKeys() override {}  // keep() does it
    bool isReserved(const QString &id, const QKeySequence &key) const override;
    QString messageTitle() const override;
    QString fullName(const Action &action) const override;
    bool mayShareKey(const QString &a, const QString &b) const override;
    bool hasOneKey(const QString &id) const override;

private:
    QList<Macro> inUse() const;

    KeyboardCommands &m_commands;
    QList<Macro> m_macros;
    QList<Macro> m_before;  // as they were in use when the changes began
    Keys m_keys;  // that differ from those in use, also of the commands that gave one
};

} // namespace chrono_text
