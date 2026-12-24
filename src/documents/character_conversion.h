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

#include <QByteArray>

// --- Version ------------------------------------------------------------
// character_conversion.h 1.2.172

// --- Version history ----------------------------------------------------
// v1.2.172: Initial release

namespace chrono_text::encodings {

// A byte the character set does not define is held as a private character U+F700 + byte while the file is open,
// and written back as that same byte: opening and saving never changes a byte the user did not edit.
constexpr char32_t keptByteBase = 0xF700;

// Converts between UTF-8 and one of the character sets of the Encoding menu, by iconv's name for it; one of both is "UTF-8". On Linux the
// system's iconv does it. Reading a character set, a byte it does not define is kept (above); writing one, a kept byte goes back as itself, and
// any other character the set cannot hold becomes "?".
QByteArray convert(const QByteArray &input, const char *from, const char *to);

} // namespace chrono_text::encodings
