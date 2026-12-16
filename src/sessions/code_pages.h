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
// code_pages.h 0.2.90

// --- Version history ----------------------------------------------------
// v0.2.90: Initial release

namespace chrono_text {

// The numbers a session file gives to the character sets of the Encoding menu.
namespace code_pages {

constexpr int none = -1;

// None for an encoding without one, such as UTF-8 and ANSI.
int numberOf(const QString &encoding);
// Empty for a number that stands for none of them.
QString encodingOf(int number);

} // namespace code_pages

} // namespace chrono_text
