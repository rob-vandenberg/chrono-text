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

#include "user_languages/language_rules.h"

#include <map>
#include <string_view>
#include <tuple>
#include <vector>

// --- Version ------------------------------------------------------------
// language_scanner.h 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: Initial release

namespace chrono_text {

// What a place in a text is inside of: comments and delimiters, each in the one around it. Every such row has a number, so that a line of a text can keep it.
class LanguageStates
{
public:
    static constexpr int unknown = 0;
    static constexpr int plain = 1;  // in none of them

    struct State {
        int around = unknown;  // what comes after its end
        int style = 0;         // user_style: a comment, a line comment or a delimiter
        std::size_t entry = 0;
    };

    int inside(int around, int style, std::size_t entry);
    const State &of(int state) const { return m_states[static_cast<std::size_t>(state)]; }
    // The style of the outermost one; 0 in plain text.
    int outermost(int state) const;

private:
    std::vector<State> m_states{{}, {}};
    std::map<std::tuple<int, int, std::size_t>, int> m_known;
};

// A line as the scanner found it.
struct ScannedLine {
    enum class Kind { Empty, Comment, Other };  // Comment: nothing but comment

    std::size_t start = 0;
    // The state at its start; unknown when what comes before it depends on what stands in it, so that nothing can start here.
    int state = LanguageStates::unknown;
    int level = 0;      // how deep it lies
    int nextLevel = 0;  // and the line after it
    bool isFoldable = false;
    bool hasFolding = false;  // a block begins or ends in it
    Kind kind = Kind::Empty;
};

struct ScannedText {
    std::vector<char> styles;  // from the start on
    std::vector<ScannedLine> lines;  // the last one may go on behind what was asked for
};

// Gives a text its styles and its levels by the rules of a language. It starts at the start of a line with a known state, and stops before `end`, the start of a
// line or the end of the text.
class LanguageScanner
{
public:
    LanguageScanner(const LanguageRules &rules, LanguageStates &states, std::string_view text);

    ScannedText scan(std::size_t start, std::size_t end, int state, int level);
    // Whether more text behind it could have made a difference.
    bool hasLookedBehind() const { return m_looked > m_text.size() || m_place >= m_text.size(); }
private:
    using Pieces = LanguageRules::Pieces;
    using Pair = LanguageRules::Pair;
    using Words = LanguageRules::Words;

    // The character at a place; 0 behind the end. Remembers how far was looked.
    char at(std::size_t place);
    char lower(std::size_t place);
    // How long the piece is that stands here; 0: it doesn't.
    std::size_t lengthOf(const LanguageRules::Piece &piece, std::size_t place);
    std::size_t lengthOf(std::string_view folded, std::size_t place);
    std::size_t firstOf(const Pieces &pieces, std::size_t place);
    bool isDigitAt(std::size_t place) { const char each = at(place); return each >= '0' && each <= '9'; }
    bool isSpaceAt(std::size_t place) { const auto each = static_cast<unsigned char>(at(place)); return place < m_text.size() && each >= 1 && each <= 32; }

    // Whether the second character of an end of a line stands here: to look at it is no look behind the line.
    bool isLineFeed(std::size_t place) const { return place < m_text.size() && m_text[place] == '\n'; }

    void settleLine();
    void step();
    void stepInside();
    // Each does what it finds here, and says whether it did.
    bool takeNumber(const std::bitset<256> &ends);
    bool takeOpen(const Pair &pair, int style);
    bool takeLineComment();
    bool takeOperator();
    bool takeFoldingInCode();
    bool takeLineEnd(const Pair::Entry &entry);
    void close(std::size_t length, bool atLineEnd);
    std::size_t numberAt(std::size_t place, const std::bitset<256> &ends);
    const std::bitset<256> &numberEndsInside(int style, std::size_t entry);
    static constexpr int lowestLevel = -1024;
    static constexpr int highestLevel = 3000;
    static constexpr std::size_t none = static_cast<std::size_t>(-1);

    bool isContinued(const Pair::Entry &entry) const;

    // The word before the place gets its look. No: it was the first of a keyword of several words, and everything went on behind them.
    bool finishWord();
    bool takeWord(const Words &words, int style, LanguageRules::Folding folding = LanguageRules::None);
    bool takeFoldingWord(const LanguageRules::FoldingWords &words, int style);
    std::size_t phraseEnd(const std::vector<Words::Phrase> &phrases, bool hasPrefixMode);

    void fold(LanguageRules::Folding folding);
    // Gives everything up to there the style.
    void advance(std::size_t to, int style);
    void startLine(std::size_t place);
    void finishLine();
    int ownStyle() const { return m_states.of(m_state).style; }

    const LanguageRules &m_rules;
    LanguageStates &m_states;
    std::string_view m_text;
    std::map<std::pair<int, std::size_t>, std::bitset<256>> m_numberEnds;

    ScannedText m_found;
    ScannedLine m_line;
    std::size_t m_place = 0;      // up to here everything has its style
    std::size_t m_wordStart = 0;  // the word that is being read
    std::size_t m_reading = 0;
    std::size_t m_looked = 0;     // the first place that wasn't looked at
    std::size_t m_numberEnd = none;  // where the last number ended: none starts there
    int m_state = LanguageStates::plain;
    int m_level = 0;
    int m_lowest = 0;
};

} // namespace chrono_text
