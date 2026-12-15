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

#include <QDeadlineTimer>

#include <atomic>
#include <cstddef>
#include <iterator>

// --- Version ------------------------------------------------------------
// searched_characters.h 0.1.50

// --- Version history ----------------------------------------------------
// v0.1.50: Initial release

namespace chrono_text {

// The UTF-8 text of a document as the characters that a regular expression reads.
namespace searched_characters {

struct Stopped {};  // thrown out of a search that takes too long, or that nobody waits for any more

// The bytes that are read, and how long that may take.
struct Source {
    const char *begin = nullptr;
    const char *end = nullptr;
    QDeadlineTimer until;
    const std::atomic_bool *isUnwanted = nullptr;
    unsigned steps = 0;

    // Every step through the text passes here: so an expression that never finishes stops too.
    void step()
    {
        constexpr unsigned stepsBetweenLooks = 1U << 16;  // less than a millisecond
        if (++steps % stepsBetweenLooks == 0 && (until.hasExpired() || (isUnwanted != nullptr && *isUnwanted)))
            throw Stopped();
    }
};

constexpr char32_t strayByte = 0xDC00;  // plus the byte: one that belongs to no character counts as one

inline unsigned byteAt(const char *place)
{
    return static_cast<unsigned char>(*place);
}

// How many bytes the character at `place` has.
inline int lengthAt(const char *place, const char *end)
{
    const unsigned first = byteAt(place);
    if (first < 0x80)
        return 1;
    const int length = first >= 0xC2 && first < 0xE0 ? 2 : first >= 0xE0 && first < 0xF0 ? 3 : first >= 0xF0 && first < 0xF5 ? 4 : 1;
    if (end - place < length)
        return 1;
    for (int index = 1; index < length; ++index) {
        if ((byteAt(place + index) & 0xC0) != 0x80)
            return 1;
    }
    // Written longer than needed, half of a pair, or above the last character: no character.
    const unsigned second = length > 2 ? byteAt(place + 1) : 0;
    const bool isWrong = (first == 0xE0 && second < 0xA0) || (first == 0xED && second >= 0xA0) || (first == 0xF0 && second < 0x90)
                         || (first == 0xF4 && second >= 0x90);
    return isWrong ? 1 : length;
}

class Iterator
{
public:
    using iterator_category = std::bidirectional_iterator_tag;
    using value_type = char32_t;
    using difference_type = std::ptrdiff_t;
    using pointer = const char32_t *;
    using reference = char32_t;

    Iterator() = default;
    Iterator(Source *source, const char *place) : m_source(source), m_place(place) {}
    const char *place() const { return m_place; }

    char32_t operator*() const
    {
        const unsigned first = byteAt(m_place);
        if (first < 0x80)
            return first;
        const int length = lengthAt(m_place, m_source->end);
        if (length == 1)
            return strayByte + first;
        char32_t character = first & (0x7FU >> length);
        for (int index = 1; index < length; ++index)
            character = (character << 6) | (byteAt(m_place + index) & 0x3F);
        return character;
    }
    Iterator &operator++()
    {
        m_place += lengthAt(m_place, m_source->end);
        m_source->step();
        return *this;
    }
    Iterator &operator--()
    {
        const char *previous = m_place - 1;
        for (int length = 2; byteAt(m_place - 1) >= 0x80 && length <= 4 && m_place - length >= m_source->begin; ++length) {
            if (lengthAt(m_place - length, m_source->end) == length) {
                previous = m_place - length;
                break;
            }
        }
        m_place = previous;
        m_source->step();
        return *this;
    }
    Iterator operator++(int)
    {
        const Iterator old = *this;
        ++*this;
        return old;
    }
    Iterator operator--(int)
    {
        const Iterator old = *this;
        --*this;
        return old;
    }
    bool operator==(const Iterator &other) const { return m_place == other.m_place; }
    bool operator!=(const Iterator &other) const { return m_place != other.m_place; }

private:
    Source *m_source = nullptr;
    const char *m_place = nullptr;
};

} // namespace searched_characters

} // namespace chrono_text
