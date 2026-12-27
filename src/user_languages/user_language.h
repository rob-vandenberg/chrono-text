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

#include <QColor>
#include <QString>

#include <array>
#include <cstddef>
#include <optional>

// --- Version ------------------------------------------------------------
// user_language.h 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: Initial release

namespace chrono_text {

// The parts of a text in a language of the user, by the numbers of their styles, which are those of the language files.
namespace user_style {

constexpr int normal = 0;
constexpr int comment = 1;
constexpr int lineComment = 2;
constexpr int number = 3;
constexpr int firstKeywords = 4;  // eight groups
constexpr int operators = 12;
constexpr int foldingInCode1 = 13;
constexpr int foldingInCode2 = 14;
constexpr int foldingInComment = 15;
constexpr int firstDelimiter = 16;  // eight of them
constexpr int count = 24;
constexpr int whiteSpace = 24;  // between words: looks as normal text

} // namespace user_style

// What may stand inside a comment or a delimiter: bits of UserLanguage::nesting. A bit that isn't here stays as it is.
namespace nesting {

constexpr int delimiter(int index) { return 1 << index; }
constexpr int comment = 1 << 8;
constexpr int lineComment = 1 << 9;
constexpr int keywords(int index) { return 1 << (10 + index); }
constexpr int operators1 = 1 << 24;
constexpr int operators2 = 1 << 25;
constexpr int numbers = 1 << 26;

} // namespace nesting

// A language that the user defines, as its file has it: its rules, without the look of its parts.
struct UserLanguage {
    static constexpr int groups = 8;      // of keywords
    static constexpr int delimiters = 8;
    static constexpr int longestName = 63;

    // The lists of words, in the order of the file.
    enum List : std::size_t {
        Comments,
        Prefixes1,
        Prefixes2,
        Extras1,
        Extras2,
        Suffixes1,
        Suffixes2,
        Range,
        Operators1,
        Operators2,
        Code1Open,
        Code1Middle,
        Code1Close,
        Code2Open,
        Code2Middle,
        Code2Close,
        CommentOpen,
        CommentMiddle,
        CommentClose,
        FirstKeywords,
        Delimiters = FirstKeywords + groups,
        listCount
    };
    // Where a line comment may start.
    enum LinePlace { Anywhere, AtLineStart, AfterWhiteSpace };
    enum DecimalSeparator { Dot, Comma, Both };

    QString name;
    QString extensions;  // without dots, separated by spaces
    bool isForDark = false;
    bool ignoresCase = false;
    bool foldsComments = false;
    bool foldsEmptyLines = false;
    LinePlace linePlace = Anywhere;
    DecimalSeparator decimalSeparator = Dot;
    std::array<bool, groups> hasPrefixMode{};
    std::array<QString, listCount> lists;
    std::array<int, user_style::count> nesting{};

    bool operator==(const UserLanguage &) const = default;
};

// The look of a part as a language file has it.
struct UserLanguageLook {
    std::optional<QColor> text;
    std::optional<QColor> background;
    int countedColors = 3;  // 1 the text color, 2 the background
    QString font;           // empty: none
    int size = 0;           // in points; 0: none
    int style = 0;          // 1 bold, 2 italic, 4 underline

    bool operator==(const UserLanguageLook &) const = default;
};

using UserLanguageLooks = std::array<UserLanguageLook, user_style::count>;

} // namespace chrono_text
