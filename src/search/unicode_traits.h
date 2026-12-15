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

#include <boost/regex.hpp>

#include <QChar>

#include <cstdint>
#include <string>

// --- Version ------------------------------------------------------------
// unicode_traits.h 0.1.50

// --- Version history ----------------------------------------------------
// v0.1.50: Initial release

namespace chrono_text {

// What the library of the regular expressions asks about characters, answered by Qt for every alphabet. Only
// regular_expression.cpp includes it.
class UnicodeTraits
{
public:
    // The names are the library's.
    using char_type = char32_t;
    using size_type = std::size_t;
    using string_type = std::u32string;
    using locale_type = int;
    using char_class_type = std::uint32_t;
    struct boost_extensions_tag {};

    static size_type length(const char_type *text) { return std::char_traits<char_type>::length(text); }
    boost::regex_constants::syntax_type syntax_type(char_type character) const
    {
        return isAscii(character) ? boost::BOOST_REGEX_DETAIL_NS::get_default_syntax_type(static_cast<char>(character))
                                  : boost::regex_constants::syntax_char;
    }
    boost::regex_constants::escape_syntax_type escape_syntax_type(char_type character) const
    {
        return isAscii(character) ? boost::BOOST_REGEX_DETAIL_NS::get_default_escape_syntax_type(static_cast<char>(character))
                                  : boost::regex_constants::escape_type_identity;
    }
    char_type translate(char_type character) const { return character; }
    char_type translate_nocase(char_type character) const
    {
        if (isAscii(character))
            return character >= U'A' && character <= U'Z' ? character + (U'a' - U'A') : character;
        return QChar::toCaseFolded(character);
    }
    char_type translate(char_type character, bool ignoresCase) const { return ignoresCase ? translate_nocase(character) : character; }
    char_type tolower(char_type character) const { return QChar::toLower(character); }
    char_type toupper(char_type character) const { return QChar::toUpper(character); }
    string_type transform(const char_type *begin, const char_type *end) const { return {begin, end}; }
    string_type transform_primary(const char_type *begin, const char_type *end) const
    {
        string_type text(begin, end);
        for (char_type &character : text)
            character = translate_nocase(character);
        return text;
    }
    char_class_type lookup_classname(const char_type *begin, const char_type *end) const
    {
        struct Named {
            const char *name;
            char_class_type group;
        };
        static constexpr Named all[] = {
            {"alnum", letter | digit}, {"alpha", letter}, {"blank", blank},   {"cntrl", control}, {"d", digit},
            {"digit", digit},          {"graph", graph},  {"h", blank},       {"l", lower},       {"lower", lower},
            {"print", print},          {"punct", sign},   {"s", space},       {"space", space},   {"u", upper},
            {"unicode", beyondLatin},  {"upper", upper},  {"v", vertical},    {"w", word},        {"word", word},
            {"xdigit", hexadecimal},
        };
        const std::string wanted = ascii(begin, end, true);
        for (const Named &each : all) {
            if (wanted == each.name)
                return each.group;
        }
        return 0;
    }
    string_type lookup_collatename(const char_type *begin, const char_type *end) const
    {
        if (end - begin == 1)
            return {begin, end};
        const std::string found = boost::BOOST_REGEX_DETAIL_NS::lookup_default_collate_name(ascii(begin, end, false));
        return {found.begin(), found.end()};
    }
    bool isctype(char_type character, char_class_type groups) const
    {
        const auto isAsked = [groups](char_class_type group) { return (groups & group) != 0; };
        const bool isVertical = (character >= U'\n' && character <= U'\r') || character == 0x85 || character == 0x2028 || character == 0x2029;
        return (isAsked(letter) && QChar::isLetter(character)) || (isAsked(digit) && character >= U'0' && character <= U'9')
               || (isAsked(lower) && QChar::isLower(character)) || (isAsked(upper) && QChar::isUpper(character))
               || (isAsked(space) && QChar::isSpace(character)) || (isAsked(sign) && (QChar::isPunct(character) || QChar::isSymbol(character)))
               || (isAsked(control) && QChar::category(character) == QChar::Other_Control)
               || (isAsked(graph) && QChar::isPrint(character) && !QChar::isSpace(character)) || (isAsked(print) && QChar::isPrint(character))
               || (isAsked(hexadecimal) && value(character, 16) >= 0)
               || (isAsked(word) && (character == U'_' || QChar::isLetterOrNumber(character) || QChar::isMark(character)))
               || (isAsked(blank) && QChar::isSpace(character) && !isVertical) || (isAsked(vertical) && isVertical)
               || (isAsked(beyondLatin) && character > 0xFF);
    }
    std::intmax_t toi(const char_type *&begin, const char_type *end, int radix) const
    {
        return boost::BOOST_REGEX_DETAIL_NS::global_toi(begin, end, radix, *this);
    }
    int value(char_type character, int radix) const
    {
        const char_type small = translate_nocase(character);
        const int found = small >= U'0' && small <= U'9'   ? static_cast<int>(small - U'0')
                          : small >= U'a' && small <= U'f' ? static_cast<int>(small - U'a') + 10
                                                           : -1;
        return found < radix ? found : -1;
    }
    locale_type imbue(locale_type locale) { return locale; }
    locale_type getloc() const { return 0; }
    std::string error_string(boost::regex_constants::error_type error) const
    {
        return boost::BOOST_REGEX_DETAIL_NS::get_default_error_string(error);
    }

private:
    enum Group : char_class_type {
        letter = 1U << 0,
        digit = 1U << 1,
        lower = 1U << 2,
        upper = 1U << 3,
        space = 1U << 4,
        sign = 1U << 5,
        control = 1U << 6,
        graph = 1U << 7,
        print = 1U << 8,
        hexadecimal = 1U << 9,
        word = 1U << 10,
        blank = 1U << 11,
        vertical = 1U << 12,
        beyondLatin = 1U << 13,
    };
    static bool isAscii(char_type character) { return character < 0x80; }
    // The names of the groups are ASCII: another character can't be part of one.
    std::string ascii(const char_type *begin, const char_type *end, bool isSmall) const
    {
        std::string text;
        for (; begin != end; ++begin)
            text += isAscii(*begin) ? static_cast<char>(isSmall ? translate_nocase(*begin) : *begin) : '?';
        return text;
    }
};

} // namespace chrono_text
