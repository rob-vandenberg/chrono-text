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
// extended_text.h 0.1.45

// --- Version history ----------------------------------------------------
// v0.1.45: Initial release

namespace chrono_text {

// The text a user means in the search mode Extended: \n \r \t \0 \\ and \xHH (2 hexadecimal digits), \dDDD (3
// decimal), \oOOO (3 octal), \bBBBBBBBB (8 binary) and \uHHHH (4 hexadecimal) become the character they stand for.
// Anything else after a backslash stays as typed.
QString extendedText(const QString &typed);

} // namespace chrono_text
