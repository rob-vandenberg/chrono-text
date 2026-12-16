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

#include <vector>

// --- Version ------------------------------------------------------------
// character_list.h 0.2.78

// --- Version history ----------------------------------------------------
// v0.2.78: Initial release

namespace chrono_text {

// One of the 256 values of a byte, as the Character Panel shows it.
struct ListedCharacter {
    int value = 0;
    QString character;    // empty when the encoding has none for the value
    QString shown;        // the same, or a name such as "NUL" for what can't be seen
    QString htmlName;     // "&amp;"; empty when HTML has none
    QString htmlDecimal;  // "&#38;"
    QString htmlHexadecimal;
};

// The encoding whose characters stand for the values above 127: that of the tab when each of its characters is one byte, or else Windows-1252.
QString listedEncoding(const QString &encoding);
std::vector<ListedCharacter> listedCharacters(const QString &encoding);

} // namespace chrono_text
