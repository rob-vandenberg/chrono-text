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

#include "completion/word_finder.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <algorithm>
#include <string_view>
#include <unordered_set>

// --- Version ------------------------------------------------------------
// word_finder.cpp 0.2.79

// --- Version history ----------------------------------------------------
// v0.2.79: Initial release

namespace chrono_text {

namespace {

using Scintilla::sptr_t;
using Scintilla::uptr_t;

struct Decoded {
    char32_t code = 0;
    sptr_t size = 1;
};

// One character of UTF-8; a byte that belongs to none is no character of a word.
Decoded decode(const unsigned char *text, sptr_t left)
{
    const unsigned char lead = text[0];
    if (lead < 0x80)
        return {lead, 1};
    const sptr_t size = lead >= 0xF0 ? 4 : lead >= 0xE0 ? 3 : lead >= 0xC2 ? 2 : 1;
    if (size == 1 || size > left)
        return {};
    char32_t code = lead & (0xFFU >> (size + 1));
    for (sptr_t index = 1; index < size; ++index) {
        if ((text[index] & 0xC0U) != 0x80U)
            return {};
        code = (code << 6U) | (text[index] & 0x3FU);
    }
    return {code, size};
}

struct Span {
    sptr_t start = 0;
    sptr_t end = 0;
};

Span searchedPart(ScintillaEditBase *area)
{
    constexpr sptr_t wholeText = 10'000'000;
    constexpr sptr_t around = 250'000;
    const sptr_t length = area->send(SCI_GETLENGTH);
    if (length <= wholeText)
        return {0, length};
    const auto lineStart = [area](sptr_t position) {
        return area->send(SCI_POSITIONFROMLINE, static_cast<uptr_t>(area->send(SCI_LINEFROMPOSITION, static_cast<uptr_t>(position))));
    };
    const sptr_t caret = area->send(SCI_GETCURRENTPOS);
    // Not further than that from the caret, whatever the length of the lines: the text in between has to be put in one piece.
    const sptr_t start = std::max(std::max<sptr_t>(0, caret - around), lineStart(std::max<sptr_t>(0, caret - around)));
    return {area->send(SCI_POSITIONAFTER, static_cast<uptr_t>(area->send(SCI_POSITIONBEFORE, static_cast<uptr_t>(start)))), std::min(length, caret + around)};
}

} // namespace

WordCharacters::WordCharacters(ScintillaEditBase *area)
{
    QByteArray characters(static_cast<qsizetype>(area->send(SCI_GETWORDCHARS)) + 1, '\0');
    area->send(SCI_GETWORDCHARS, 0, reinterpret_cast<sptr_t>(characters.data()));
    for (const char character : characters) {
        if (character > 0)
            m_ascii[static_cast<unsigned char>(character)] = true;
    }
}

bool WordCharacters::has(char32_t character) const
{
    constexpr char32_t ascii = 128;
    return character < ascii ? m_ascii[character] : QChar::isLetterOrNumber(character) || QChar::isMark(character);
}

FoundWords wordsOfText(ScintillaEditBase *area, const WordQuery &query)
{
    constexpr std::size_t most = 5000;
    FoundWords found;
    const QByteArray beginning = query.beginning.toUtf8();
    if (beginning.isEmpty())
        return found;
    const Qt::CaseSensitivity capitals = query.ignoresCase ? Qt::CaseInsensitive : Qt::CaseSensitive;
    const bool isPlain = std::all_of(beginning.begin(), beginning.end(), [](char character) { return character > 0; });
    const WordCharacters characters(area);
    const sptr_t caret = area->send(SCI_GETCURRENTPOS);
    const Span part = searchedPart(area);
    const auto *text = reinterpret_cast<const unsigned char *>(area->send(SCI_GETRANGEPOINTER, static_cast<uptr_t>(part.start), part.end - part.start));
    const sptr_t length = part.end - part.start;
    const auto fits = [&](const char *word, sptr_t size) {
        if (isPlain)
            return size >= beginning.size() && QByteArrayView(word, beginning.size()).compare(beginning, capitals) == 0;
        return QString::fromUtf8(word, size).startsWith(query.beginning, capitals);
    };
    std::unordered_set<std::string_view> seen;
    for (sptr_t place = 0; place < length;) {
        const Decoded first = decode(text + place, length - place);
        if (!characters.has(first.code)) {
            place += first.size;
            continue;
        }
        const sptr_t start = place;
        while (place < length) {
            const Decoded next = decode(text + place, length - place);
            if (!characters.has(next.code))
                break;
            place += next.size;
        }
        const bool isAtCaret = part.start + start <= caret && caret <= part.start + place;
        if (isAtCaret || (query.ignoresNumbers && QChar::isDigit(first.code)))
            continue;
        const auto *word = reinterpret_cast<const char *>(text + start);
        if (!fits(word, place - start) || !seen.emplace(word, static_cast<std::size_t>(place - start)).second)
            continue;
        if (seen.size() > most) {
            found.isCut = true;
            break;
        }
        found.words += QString::fromUtf8(word, place - start);
    }
    return found;
}

} // namespace chrono_text
