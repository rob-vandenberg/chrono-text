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

class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// word_finder.h 0.2.79

// --- Version history ----------------------------------------------------
// v0.2.79: Initial release

namespace chrono_text {

// What belongs to a word: letters, digits and "_" of every script, and what Settings adds.
class WordCharacters
{
public:
    explicit WordCharacters(ScintillaEditBase *area);
    bool has(char32_t character) const;

private:
    bool m_ascii[128] = {};
};

struct FoundWords {
    QStringList words;    // each once, in the order of the text
    bool isCut = false;   // there are more
};

struct WordQuery {
    QString beginning;
    bool ignoresCase = false;
    bool ignoresNumbers = true;  // words that start with a digit
};

// The words of the text that begin so, but not the one at the caret. In a text above 10 MB only those around the part in view, so that typing never waits.
FoundWords wordsOfText(ScintillaEditBase *area, const WordQuery &query);

} // namespace chrono_text
