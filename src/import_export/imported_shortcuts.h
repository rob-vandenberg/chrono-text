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

#include "shared/sections_window/c_settings_file.h"
#include "shared/sections_window/pages/c_keyboard_shortcuts_section.h"

#include <QString>
#include <QStringList>

// --- Version ------------------------------------------------------------
// imported_shortcuts.h 0.2.104

// --- Version history ----------------------------------------------------
// v0.2.104: Initial release

namespace chrono_text {

class KeyboardCommands;

// What every import of shortcuts from another program gives back.
namespace imported_shortcuts {

// Every command with its menu in front, by its id.
QHash<QString, QString> names(const KeyboardCommands &commands);
// The keys in use with these in their place, as the values that the commands load.
CImportedSettings withKeys(const KeyboardCommands &commands, const CShortcutProgram::Keys &keys);
// How many commands got other keys, what is left out with the reason, and what is only counted.
QString note(qsizetype taken, const QStringList &left, const QStringList &counted);

} // namespace imported_shortcuts

} // namespace chrono_text
