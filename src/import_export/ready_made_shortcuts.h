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

#include "chrono/sections_window/pages/c_keyboard_shortcuts_section.h"

#include <QHash>
#include <QKeySequence>
#include <QList>
#include <QString>
// --- Version ------------------------------------------------------------
// ready_made_shortcuts.h 2.0.195

// --- Version history ----------------------------------------------------
// v2.0.195: Whether a file holds the whole set
// v1.0.133: Uses the Chrono C++ library
// v0.2.105: Reached only by an import
// v0.2.104: Initial release

namespace chrono_text {

class KeyboardCommands;

// The default shortcuts of another editor for the commands that both programs have. A key that it uses for something else does nothing here, so that a
// habit never does something unexpected. Every other command and the custom texts keep the keys that are left.
namespace ready_made_shortcuts {

// The keys of every command when the set is in use.
CShortcutProgram::Keys keys(const KeyboardCommands &commands);
// Whether the other editor uses the key for something, also for what Chrono Text doesn't have.
bool isUsed(const KeyboardCommands &commands, const QKeySequence &key);
bool isInUse(const KeyboardCommands &commands);
// Our command by the name that the other program gives it; empty when there is none.
QString commandOf(const QString &name);
// Whether these keys, by the names that the other program gives its commands, hold every default shortcut of the set.
bool areAllIn(const QHash<QString, QList<QKeySequence>> &keys);
} // namespace ready_made_shortcuts

} // namespace chrono_text
