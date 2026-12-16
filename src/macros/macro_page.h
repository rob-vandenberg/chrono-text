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

#include <QWidget>

class QLabel;
class QLineEdit;

// --- Version ------------------------------------------------------------
// macro_page.h 0.2.109

// --- Version history ----------------------------------------------------
// v0.2.109: Initial release

namespace chrono_text {

class EditedMacros;
class KeyRows;
class KeyboardCommands;
class StepList;

// The page of one macro in Edit Macros: its name, its keys and its steps. The last recording has a fixed name, and the keys of Playback.
class MacroPage : public QWidget
{
    Q_OBJECT

public:
    MacroPage(EditedMacros &edited, const KeyboardCommands &commands, const QString &id, QWidget *parent = nullptr);

    const QString &id() const { return m_id; }
    // Shows the keys again: another page can have taken one.
    void showKeys();
    // What is wrong in one of the macros, with more about it in the hint; empty when all is well.
    void tell(const QString &problem, const QString &hint);

signals:
    void renamed(const QString &name);
    void keysChanged();
    void stepsChanged();

private:
    EditedMacros &m_edited;
    QString m_id;
    QLineEdit *m_name;
    KeyRows *m_keys;
    StepList *m_steps;
    QLabel *m_problem;
};

} // namespace chrono_text
