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
#include <QtGlobal>

#include <map>

// --- Version ------------------------------------------------------------
// style_name_tables.h 0.1.64

// --- Version history ----------------------------------------------------
// v0.1.64: Initial release

namespace chrono_text {

// The plain names of the parts of the languages, by language and number of the style. Only for style_names.
namespace style_names {

// The user's own lists of words; %1 is the number of the list.
constexpr const char *ownWords = QT_TRANSLATE_NOOP("ThemeEditor", "Your own keywords, list %1");

struct Name {
    Name(const char *words, int number = 0) : text(words), list(number) {}
    const char *text;
    int list;  // 0: the name has no number
};

using Table = std::map<QString, std::map<int, Name>>;

const Table &namesFromAToE();
const Table &namesFromFToO();
const Table &namesFromPToZ();

} // namespace style_names

} // namespace chrono_text
