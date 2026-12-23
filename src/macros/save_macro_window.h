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

#include "custom_texts/key_rows.h"
#include "chrono/dialog/c_dialog_window.h"
#include "chrono_library.h"

#include <QKeySequence>
#include <QString>

class QLabel;
class QLineEdit;
class QPushButton;

// --- Version ------------------------------------------------------------
// save_macro_window.h 1.2.156

// --- Version history ----------------------------------------------------
// v1.2.156: On the shared CDialogWindow
// v1.0.133: Uses the Chrono C++ library
// v0.2.119: Fills in the first free key of Ctrl+M, 1 to Ctrl+M, 9
// v0.2.106: Initial release

namespace chrono_text {

class KeyboardCommands;

// The window "Save Macro": the name and the keys of the last recording. Nothing of it is in use before the caller takes it.
class SaveMacroWindow : public CDialogWindow
{
    Q_OBJECT

public:
    SaveMacroWindow(KeyboardCommands &commands, const QString &id, QWidget *parent);

    QString name() const;
    // The first of Ctrl+M, 1 to Ctrl+M, 9 that nothing else uses, for the macro `id`; empty when all are in use.
    static QKeySequence firstFreeKey(const KeyboardCommands &commands, const QString &id);
    // The keys of the macro, and of every command that gave one to it.
    const CShortcutProgram::Keys &keys() const { return m_keys->keys(); }

private:
    void check();

    KeyboardCommands &m_commands;
    QLineEdit *m_name;
    KeyRows *m_keys;
    QLabel *m_problem;
    QPushButton *m_ok;
};

} // namespace chrono_text
