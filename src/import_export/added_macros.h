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

#include "macros/macro_step.h"

#include <QList>
#include <QString>
#include <QStringList>
#include <functional>
// --- Version ------------------------------------------------------------
// added_macros.h 0.2.107

// --- Version history ----------------------------------------------------
// v0.2.107: Initial release

namespace chrono_text {

// The macros in the shortcuts file of the reference program.
namespace added_macros {

// One step as the file has it.
struct Action {
    int type = -1;
    int message = 0;
    qint64 first = 0;
    qint64 second = 0;
    QString text;
};

struct Steps {
    MacroSteps steps;
    QStringList left;  // what Chrono Text can't do, each once
};
// `isCommand`: whether Chrono Text has a command with this id.
Steps stepsOf(const QList<Action> &actions, const std::function<bool(const QString &id)> &isCommand);

} // namespace added_macros

} // namespace chrono_text
