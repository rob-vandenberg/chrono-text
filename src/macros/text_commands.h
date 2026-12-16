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
// text_commands.h 0.2.107

// --- Version history ----------------------------------------------------
// v0.2.107: Initial release

namespace chrono_text {

// Commands of the text area that have no key and no menu item in Chrono Text. A macro of another program can have them, and plays them all the same.
namespace text_commands {

// As a step of a macro names it; empty when it is none of these.
QString ofMessage(int message);
// 0: it is none of these.
int messageOf(const QString &command);
// What it does, in the language of the program.
QString nameOf(const QString &command);

} // namespace text_commands

} // namespace chrono_text
