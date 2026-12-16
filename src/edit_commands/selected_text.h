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

#include <functional>

class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// selected_text.h 0.2.76

// --- Version history ----------------------------------------------------
// v0.2.76: Initial release

namespace chrono_text {

// One character of a text in UTF-8; a byte that belongs to none has no code and stays what it is.
struct Utf8Character {
    char32_t code = 0;
    qsizetype size = 1;
    bool isKnown = false;
};
Utf8Character characterAt(const QByteArray &text, qsizetype place);

// Puts another text in the place of each selected one, in a block of columns and in several selections too, as one step for Undo. The selection and the
// bookmarks stay. `change` gets the text and the character before it, and keeps the line endings.
void changeSelected(ScintillaEditBase *area, const std::function<QByteArray(const QByteArray &text, const QByteArray &before)> &change);

// Every selected character becomes `sign`.
void redactSelected(ScintillaEditBase *area, const QByteArray &sign);

} // namespace chrono_text
