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
class QGridLayout;
class QLayout;
class QListWidget;
class QPushButton;

// --- Version ------------------------------------------------------------
// step_list.h 0.2.110

// --- Version history ----------------------------------------------------
// v0.2.110: Its buttons share their column with one above them
// v0.2.109: The texts of searches and replacements
// v0.2.108: Initial release

namespace chrono_text {

// The steps of a macro in plain words. A text is changed in its own line of the list, the two texts of a replacement in a small window.
class StepList : public QWidget
{
    Q_OBJECT

public:
    explicit StepList(const KeyboardCommands &commands, QWidget *parent = nullptr);

    void setSteps(const MacroSteps &steps);
    QListWidget *list() const { return m_list; }
    // Puts `field` above the list, as wide as it, with `button` above the other buttons, and `heading` under them.
    void addAbove(QLayout *field, QPushButton *button, QWidget *heading);

signals:
    // The user changed, moved or deleted one.
    void changed(const MacroSteps &steps);

private:
    void changeStep();
    void changeText(int row, const QString &text);
    void replaceStep(int row, const MacroStep &step);
    void showStep(int row);
    void move(int by);
    void removeStep();
    void showUsable();

    StepNames m_names;
    MacroSteps m_steps;
    QListWidget *m_list;
    QGridLayout *m_grid;
    QPushButton *m_change;
    QPushButton *m_up;
    QPushButton *m_down;
    QPushButton *m_delete;
};

} // namespace chrono_text
