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

#include "search/regular_expression.h"
#include "search/searched_characters.h"

// The library without the rest of Boost. Its own limit counts steps, also those through a large file that only take
// long; the clock of searched_characters stops a search, and this is the net under it. The blocks are the room (64 MB)
// for the places an expression can go back to.
#define BOOST_REGEX_STANDALONE
#define BOOST_REGEX_MAX_STATE_COUNT 10000000000
#define BOOST_REGEX_MAX_BLOCKS 16384
#include "search/unicode_traits.h"

#include <QCoreApplication>

#include <exception>
#include <iterator>

// --- Version ------------------------------------------------------------
// regular_expression.cpp 0.1.51

// --- Version history ----------------------------------------------------
// v0.1.51: Groups and conditions in the replacement
// v0.1.50: Initial release

namespace chrono_text {

namespace {

using searched_characters::Iterator;
using text_search::Position;
using text_search::Range;
using text_search::TextPart;

namespace constants = boost::regex_constants;

QByteArray utf8(const std::u32string &text)
{
    QByteArray bytes;
    std::u32string characters;
    const auto flush = [&] {
        bytes += QString::fromStdU32String(characters).toUtf8();
        characters.clear();
    };
    for (const char32_t character : text) {
        if (character >= searched_characters::strayByte + 0x80 && character <= searched_characters::strayByte + 0xFF) {
            flush();
            bytes += static_cast<char>(character - searched_characters::strayByte);
        } else {
            characters += character;
        }
    }
    flush();
    return bytes;
}

// What the ends of the range are in the text around it, which the library doesn't see.
constants::match_flag_type flagsFor(const TextPart &text, const Range &range)
{
    constants::match_flag_type flags = constants::match_default;
    if (text.part.start > 0)
        flags |= constants::match_not_bob;
    if (range.end < text.length) {
        flags |= constants::match_not_eob;
        const bool isKnown = range.end < text.part.end;
        const char next = isKnown ? text.bytes[range.end - text.part.start] : 'x';
        const char last = range.end > text.part.start ? text.bytes[range.end - text.part.start - 1] : 'x';
        if ((next != '\n' && next != '\r') || (next == '\n' && last == '\r'))
            flags |= constants::match_not_eol;
        if (isKnown) {
            searched_characters::Source source{.begin = text.bytes, .end = text.bytes + (text.part.end - text.part.start), .until = {}};
            const char32_t character = *Iterator(&source, text.bytes + (range.end - text.part.start));
            if (character == U'_' || QChar::isLetterOrNumber(character))
                flags |= constants::match_not_eow;
        }
    }
    return flags;
}

} // namespace

struct RegularExpression::Compiled {
    boost::basic_regex<char32_t, UnicodeTraits> expression;
};

RegularExpression::RegularExpression(const QString &expression, bool matchesCase, bool dotMatchesNewline)
    : m_compiled(std::make_unique<Compiled>())
    , m_dotMatchesNewline(dotMatchesNewline)
{
    const std::u32string characters = expression.toStdU32String();
    try {
        m_compiled->expression.assign(characters.data(), characters.data() + characters.size(),
                                      constants::perl | (matchesCase ? constants::normal : constants::icase));
    } catch (const boost::regex_error &error) {
        // Behind its reason the library repeats the expression, in which it can't write every alphabet.
        m_error = QString::fromLatin1(error.what());
        m_error = m_error.left(m_error.indexOf(QLatin1String("  The error occurred"))).trimmed();
        if (error.position() > 0)
            m_error += QLatin1Char('\n') + QCoreApplication::translate("RegularExpression", "At character %1.").arg(error.position());
    } catch (const std::exception &error) {
        m_error = QString::fromLatin1(error.what());
    }
}

RegularExpression::~RegularExpression() = default;

std::optional<RegularExpression::Match> RegularExpression::find(const TextPart &text, const Range &range, const text_search::Manner &manner,
                                                                const std::u32string *replacement, const std::atomic_bool *isUnwanted) const
{
    if (!isValid() || text.bytes == nullptr || range.end < range.start)
        return std::nullopt;
    const auto place = [&text](Position position) { return text.bytes + (position - text.part.start); };
    searched_characters::Source source{.begin = text.bytes, .end = place(text.part.end), .until = manner.until.value_or(text_search::patienceFor(text.length)), .isUnwanted = isUnwanted};
    constants::match_flag_type flags = flagsFor(text, range);
    if (!m_dotMatchesNewline)
        flags |= constants::match_not_dot_newline;
    if (!manner.mayBeEmptyAtStart)
        flags |= constants::match_not_initial_null;
    if (manner.isOnlyAtStart)
        flags |= constants::match_continuous;
    try {
        boost::match_results<Iterator> found;
        const Iterator begin(&source, text.bytes);
        const Iterator end(&source, place(range.end));
        const auto isInLineEnding = [&](const char *at) { return at > text.bytes && at < source.end && at[-1] == '\r' && *at == '\n'; };
        Iterator from(&source, place(range.start));
        while (true) {
            if (!boost::regex_search(from, end, found, m_compiled->expression, flags, begin))
                return std::nullopt;
            from = found[0].first;
            if (found[0].second != from || !isInLineEnding(from.place()))
                break;
            // Nothing is put between the two characters of a line ending: that place is none.
            flags |= constants::match_not_initial_null;
        }
        Match match;
        match.range = {text.part.start + (found[0].first.place() - text.bytes), text.part.start + (found[0].second.place() - text.bytes)};
        if (replacement != nullptr) {
            std::u32string characters;
            found.format(std::back_inserter(characters), *replacement, constants::format_all, m_compiled->expression);
            match.replacement = utf8(characters);
        }
        return match;
    } catch (const searched_characters::Stopped &) {
        throw text_search::TakesTooLong();
    } catch (const std::exception &) {
        // The library's own limits, or no memory left for an expression that goes back to too many places.
        throw text_search::TakesTooLong();
    }
}

} // namespace chrono_text
