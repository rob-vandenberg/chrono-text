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

#include "compare/compared_lines.h"

#include <QString>

#include <vector>

// --- Version ------------------------------------------------------------
// line_words.h 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Initial release

namespace chrono_text {

// The words of a line, for the likeness of two lines and for the words that differ. A word is a run of letters, digits and underscores; every other
// character is a word of its own.
class LineWords
{
public:
    // `line` is UTF-8, without its line end.
    LineWords(QByteArrayView line, const CompareTicks &ticks);

    // The characters that aren't blank.
    int size() const { return m_size; }

    // How much of two lines is equal, for the choice of partners: 0 when they aren't alike. `byLetters`: also lines whose words all differ a little.
    static double likeness(const LineWords &one, const LineWords &other, bool byLetters);
    // What likeness() can't be above, found much quicker; it only counts words.
    static double highestLikeness(const LineWords &one, const LineWords &other);
    // The words that differ, one behind the other as one part.
    static std::array<std::vector<LitPart>, 2> different(const LineWords &one, const LineWords &other);

private:
    struct Word {
        QString text;  // as it is compared
        int start = 0;  // in bytes
        int length = 0;
        bool isBlank = false;
        std::size_t hash = 0;
    };

    std::vector<Word> m_words;
    std::vector<std::pair<std::size_t, int>> m_counted;  // the words that aren't blank, sorted, with their characters
    QString m_letters;  // of all of them together
    int m_size = 0;
};

} // namespace chrono_text
