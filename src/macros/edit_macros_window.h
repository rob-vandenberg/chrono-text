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

#include "edited_macros.h"

#include <QDialog>
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;

// --- Version ------------------------------------------------------------
// edit_macros_window.h 0.2.108

// --- Version history ----------------------------------------------------
// v0.2.108: Initial release

namespace chrono_text {

class KeyRows;
class StepList;

// The window of Macro > Edit Macros...: the name, the keys and the steps of each saved macro. OK and Apply put the changes in use and keep them.
class EditMacrosWindow : public QDialog
{
    Q_OBJECT

public:
    EditMacrosWindow(KeyboardCommands &commands, QWidget *parent);

protected:
    void showEvent(QShowEvent *event) override;

private:
    void showMacro();
    void removeMacro();
    void orderForTab();
    void check();
    QString problem() const;

    EditedMacros m_edited;
    QListWidget *m_list;
    QPushButton *m_delete;
    QWidget *m_macro;  // everything about the chosen one
    QLineEdit *m_name;
    KeyRows *m_keys;
    StepList *m_steps;
    QLabel *m_problem;
    QPushButton *m_ok;
    QPushButton *m_cancel;
    QPushButton *m_apply;
};

} // namespace chrono_text
