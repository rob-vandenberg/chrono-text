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

#include <optional>

// --- Version ------------------------------------------------------------
// column_numbers.h 0.0.26

// --- Version history ----------------------------------------------------
// v0.0.26: Initial release

namespace chrono_text::column_numbers {

enum class Format { Decimal, Hex, Octal, Binary };
enum class Leading { None, Zeros, Spaces };

struct Sequence {
    unsigned long long initial = 0;
    unsigned long long increase = 0;
    unsigned long long repeat = 0;  // 0 counts as 1
    Leading leading = Leading::None;
    Format format = Format::Decimal;
    bool upperCase = false;  // the Hex letters A-F instead of a-f
};

// A field of the Column Editor read in `format`: an empty field is 0; nothing when a character does not belong to
// the format, or the number is too large.
std::optional<unsigned long long> read(const QString &field, Format format);

// The balloon on a field that does not read: its title, and its text naming what was entered.
QString invalidTitle();
QString invalidText(const QString &field, Format format);

// The `count` numbers to insert, in order: each used `repeat` times before it grows by `increase`, all as wide as
// the larger of the first and the last when padded.
QStringList numbers(const Sequence &sequence, int count);

} // namespace chrono_text::column_numbers
