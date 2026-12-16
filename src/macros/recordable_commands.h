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

// --- Version ------------------------------------------------------------
// recordable_commands.h 0.2.106

// --- Version history ----------------------------------------------------
// v0.2.106: Initial release

namespace chrono_text {

// Whether a macro records this command, by the name that KeyboardCommands gives it: those that work on the text, its marks and folds, and on the tabs.
// Not what opens a window, looks the same for every text, or works outside Chrono Text.
bool isRecorded(const QString &command);

} // namespace chrono_text
