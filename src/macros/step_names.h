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

#include <QCoreApplication>
#include <QHash>
#include <QString>
// --- Version ------------------------------------------------------------
// step_names.h 0.2.108

// --- Version history ----------------------------------------------------
// v0.2.108: Initial release

namespace chrono_text {

class KeyboardCommands;

// The steps of a macro in plain words, in the language of the program.
class StepNames
{
    Q_DECLARE_TR_FUNCTIONS(StepNames)

public:
    explicit StepNames(const KeyboardCommands &commands);

    QString of(const MacroStep &step) const;
    static QString ofText(const QString &typed);

private:
    QString ofCommand(const QString &id) const;
    static QString ofPlaces(const MacroStep &step);
    static QString ofSearch(const SearchStep &search);

    QHash<QString, QString> m_commands;  // by their id
};

} // namespace chrono_text
