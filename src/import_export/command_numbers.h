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
// command_numbers.h 2.0.195

// --- Version history ----------------------------------------------------
// v2.0.195: The places of the two keys of Cut, Copy and Paste
// v0.2.97: Initial release

namespace chrono_text {

// The numbers of commands in the shortcuts file of the reference program, and the commands of Chrono Text with the same work.
namespace command_numbers {

// The command of a menu item there; empty when Chrono Text has none.
QString ofMenuItem(int number);
// The same for a command of the text area, which can be a menu item here.
QString ofTextArea(int number);
// Which of our default keys of this menu item the one at `place` there is: Cut, Copy and Paste have their two the other way round.
int placeOf(int number, int place);
} // namespace command_numbers

} // namespace chrono_text
