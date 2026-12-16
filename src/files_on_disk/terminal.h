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

#include <QString>
#include <QStringList>

#include <vector>

// --- Version ------------------------------------------------------------
// terminal.h 0.2.89

// --- Version history ----------------------------------------------------
// v0.2.89: Initial release

namespace chrono_text {

// A program that shows a terminal, with what it wants before and behind the folder.
struct TerminalCommand {
    QString program;
    QStringList arguments;
};

// The terminals to try, in order: the one the user chose, the one of the desktop, and then those that are known.
std::vector<TerminalCommand> terminalCommands(const QString &folder);

// Opens a terminal in the folder; false when there is none.
bool openTerminal(const QString &folder);

} // namespace chrono_text
