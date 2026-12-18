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
#include <QStringList>

#include <functional>
#include <vector>

// --- Version ------------------------------------------------------------
// merged_keys.h 1.0.133

// --- Version history ----------------------------------------------------
// v1.0.133: Uses the Chrono C++ library
// v0.2.105: Initial release

namespace chrono_text {

class KeyboardCommands;

// The keys of every command after an import of shortcuts, whatever the kind of file.
namespace merged_keys {

// A command in the file.
struct Change {
    QString id;                 // also of a custom text that isn't there yet
    QList<QKeySequence> fresh;  // the keys that the file gives it
    QList<QKeySequence> rest;   // of its own or its default keys, those that the file leaves it
    QList<QKeySequence> order;  // of all of them: the menu shows the first. Empty: the fresh ones first.
    QStringList reasons;        // why it doesn't get other keys of the file
};

struct Result {
    CShortcutProgram::Keys keys;
    qsizetype taken = 0;  // commands that got something from the file
    QStringList left;     // what isn't taken over, with the reason
};

// The keys in use.
CShortcutProgram::Keys inUse(const KeyboardCommands &commands);
// The file wins: a command in it gets exactly the keys above, and every other command loses one that is in their way. Of two commands in the file with
// the same key the first one has it. A command that gets none of its new keys stays as it is.
Result overwriting(const KeyboardCommands &commands, const CShortcutProgram::Keys &base, const std::vector<Change> &changes, const QHash<QString, QString> &names);
// No command loses a key: a key of the file comes in only when it is free, behind those that the command has.
Result adding(const KeyboardCommands &commands, const CShortcutProgram::Keys &base, const std::vector<Change> &changes, const QHash<QString, QString> &names);

// One line for each command that had a key before and hasn't now, because another command has it, or because `isUnusable` says that it does nothing.
QStringList lost(const KeyboardCommands &commands, const CShortcutProgram::Keys &before, const CShortcutProgram::Keys &after, const QHash<QString, QString> &names,
                 const std::function<bool(const QString &id, const QKeySequence &key)> &isUnusable = {});

} // namespace merged_keys

} // namespace chrono_text
