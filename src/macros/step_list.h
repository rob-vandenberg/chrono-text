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

#include "macro_step.h"
#include "step_names.h"

#include <QWidget>
class QListWidget;
class QPushButton;

// --- Version ------------------------------------------------------------
// step_list.h 0.2.108

// --- Version history ----------------------------------------------------
// v0.2.108: Initial release

namespace chrono_text {

// The steps of a macro in plain words. A typed text is changed in its own line of the list.
class StepList : public QWidget
{
    Q_OBJECT

public:
    explicit StepList(const KeyboardCommands &commands, QWidget *parent = nullptr);

    void setSteps(const MacroSteps &steps);
    QListWidget *list() const { return m_list; }

signals:
    // The user changed, moved or deleted one.
    void changed(const MacroSteps &steps);

private:
    void changeText(int row, const QString &typed);
    void move(int by);
    void removeStep();
    void showUsable();

    StepNames m_names;
    MacroSteps m_steps;
    QListWidget *m_list;
    QPushButton *m_change;
    QPushButton *m_up;
    QPushButton *m_down;
    QPushButton *m_delete;
};

} // namespace chrono_text
