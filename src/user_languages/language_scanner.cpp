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


#include "user_languages/language_scanner.h"

#include <QChar>
#include <QString>

#include <algorithm>

// --- Version ------------------------------------------------------------
// language_scanner.cpp 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: Initial release

namespace chrono_text {

namespace {

bool isAscii(char each)
{
    return static_cast<unsigned char>(each) < 0x80;
}

char lowered(char each)
{
    return each >= 'A' && each <= 'Z' ? static_cast<char>(each - 'A' + 'a') : each;
}

// The bytes of the UTF-8 character that starts here.
std::size_t characterSize(std::string_view text, std::size_t place)
{
    std::size_t end = place + 1;
    while (end < text.size() && (static_cast<unsigned char>(text[end]) & 0xC0) == 0x80)
        ++end;
    return end - place;
}

} // namespace

int LanguageStates::inside(int around, int style, std::size_t entry)
{
    const auto [found, isNew] = m_known.try_emplace({around, style, entry}, static_cast<int>(m_states.size()));
    if (isNew)
        m_states.push_back({around, style, entry});
    return found->second;
}

int LanguageStates::outermost(int state) const
{
    int style = 0;
    for (; state != plain && state != unknown; state = of(state).around)
        style = of(state).style;
    return style;
}

LanguageScanner::LanguageScanner(const LanguageRules &rules, LanguageStates &states, std::string_view text)
    : m_rules(rules)
    , m_states(states)
    , m_text(text)
{
}

ScannedText LanguageScanner::scan(std::size_t start, std::size_t end, int state, int level)
{
    m_found = {};
    m_place = m_wordStart = m_reading = m_looked = start;
    m_state = state;
    m_level = level;
    m_numberEnd = none;
    startLine(start);
    while (m_place < end && m_reading < m_text.size()) {
        settleLine();
        m_state == LanguageStates::plain ? step() : stepInside();
    }
    if (m_reading >= m_text.size())
        finishWord();
    // The last line of the text has no end; elsewhere it is the one that comes next.
    settleLine();
    finishLine();
    m_found.styles.resize(std::min(m_found.styles.size(), end - start));
    return std::move(m_found);
}

// Everything before this line has its look, whatever stands from here on.
void LanguageScanner::settleLine()
{
    if (m_reading == m_line.start && m_wordStart == m_reading && m_looked <= m_reading)
        m_line.state = m_state;
}

char LanguageScanner::at(std::size_t place)
{
    m_looked = std::max(m_looked, place + 1);
    return place < m_text.size() ? m_text[place] : '\0';
}

char LanguageScanner::lower(std::size_t place)
{
    return m_rules.ignoresCase ? lowered(at(place)) : at(place);
}

std::size_t LanguageScanner::lengthOf(std::string_view folded, std::size_t place)
{
    std::size_t matched = 0;
    std::size_t reading = place;
    while (matched < folded.size()) {
        const char each = at(reading);
        if (reading >= m_text.size())
            return 0;
        if (each == folded[matched] || (m_rules.ignoresCase && lowered(each) == folded[matched] && isAscii(each))) {
            ++matched;
            ++reading;
            continue;
        }
        if (!m_rules.ignoresCase || isAscii(each) || (static_cast<unsigned char>(each) & 0xC0) == 0x80)
            return 0;
        const std::size_t size = characterSize(m_text, reading);
        m_looked = std::max(m_looked, reading + size);
        const std::string character = m_rules.folded(m_text.substr(reading, size));
        if (folded.substr(matched, character.size()) != character)
            return 0;
        matched += character.size();
        reading += size;
    }
    return reading - place;
}

std::size_t LanguageScanner::lengthOf(const LanguageRules::Piece &piece, std::size_t place)
{
    if (!piece.isLineEnd)
        return lengthOf(piece.text, place);
    if (at(place) == '\r')
        return isLineFeed(place + 1) ? 2 : 1;
    return at(place) == '\n' ? 1 : 0;
}

std::size_t LanguageScanner::firstOf(const Pieces &pieces, std::size_t place)
{
    for (const LanguageRules::Piece &piece : pieces) {
        if (const std::size_t length = lengthOf(piece, place); length != 0)
            return length;
    }
    return 0;
}

void LanguageScanner::startLine(std::size_t place)
{
    m_line = {};
    m_line.start = place;
    m_lowest = m_level;
}

void LanguageScanner::finishLine()
{
    m_line.level = m_lowest;
    m_line.nextLevel = m_level;
    m_line.isFoldable = m_lowest < m_level;
    m_found.lines.push_back(m_line);
}

void LanguageScanner::advance(std::size_t to, int style)
{
    const int outermost = m_states.outermost(m_state);
    const bool isComment = outermost == user_style::comment || outermost == user_style::lineComment;
    for (; m_place < to; ++m_place) {
        const char each = m_text[m_place];
        m_found.styles.push_back(static_cast<char>(style));
        if (static_cast<unsigned char>(each) > 32 || each == '\0') {
            if (!isComment)
                m_line.kind = ScannedLine::Kind::Other;
            else if (m_line.kind == ScannedLine::Kind::Empty)
                m_line.kind = ScannedLine::Kind::Comment;
        }
        const bool isEnd = each == '\n' || (each == '\r' && !isLineFeed(m_place + 1));
        // An empty line in a comment is part of it.
        if (isEnd && isComment && m_line.kind == ScannedLine::Kind::Empty)
            m_line.kind = ScannedLine::Kind::Comment;
        if (isEnd) {
            finishLine();
            startLine(m_place + 1);
        }
    }
    m_reading = std::max(m_reading, m_place);
}

void LanguageScanner::fold(LanguageRules::Folding folding)
{
    if (folding == LanguageRules::None)
        return;
    m_line.hasFolding = true;
    if (folding != LanguageRules::Open)
        m_level = std::max(m_level - 1, lowestLevel);
    if (folding != LanguageRules::Close) {
        m_lowest = std::min(m_lowest, m_level);
        m_level = std::min(m_level + 1, highestLevel);
    }
}

// Plain text.
void LanguageScanner::step()
{
    if (m_reading == m_wordStart && m_reading != m_numberEnd && takeNumber(m_rules.numberEnds))
        return;
    if (takeOpen(m_rules.comment, user_style::comment) || takeLineComment())
        return;
    for (std::size_t index = 0; index < m_rules.delimiters.size(); ++index) {
        if (takeOpen(m_rules.delimiters[index], user_style::firstDelimiter + static_cast<int>(index)))
            return;
    }
    if (takeOperator() || takeFoldingInCode())
        return;
    if (!isSpaceAt(m_reading)) {
        ++m_reading;
        return;
    }
    if (finishWord()) {
        advance(m_reading + 1, user_style::whiteSpace);
        m_wordStart = m_reading;
    }
}

// In a comment, a line comment or a delimiter.
void LanguageScanner::stepInside()
{
    const LanguageStates::State state = m_states.of(m_state);
    const bool isLineComment = state.style == user_style::lineComment;
    const bool isComment = state.style == user_style::comment;
    const Pair &pair = isComment ? m_rules.comment : isLineComment ? m_rules.lineComment : m_rules.delimiters[static_cast<std::size_t>(state.style - user_style::firstDelimiter)];
    const Pair::Entry &entry = pair.entries[state.entry];
    if (!isLineComment) {
        while (const std::size_t length = firstOf(entry.escape, m_reading)) {
            at(m_reading + length);
            m_reading = std::min(m_text.size(), m_reading + length + 1);
            if (m_reading >= m_text.size())
                return;
        }
    }
    if (const std::size_t length = firstOf(entry.close, m_reading); length != 0) {
        const char first = m_text[m_reading];
        if (finishWord())
            close(length, first == '\r' || first == '\n');
        return;
    }
    if (isLineComment && takeLineEnd(entry))
        return;
    const int allowed = m_rules.nesting[static_cast<std::size_t>(state.style)];
    for (std::size_t index = 0; index < m_rules.delimiters.size(); ++index) {
        if ((allowed & nesting::delimiter(static_cast<int>(index))) != 0 && takeOpen(m_rules.delimiters[index], user_style::firstDelimiter + static_cast<int>(index)))
            return;
    }
    if (((allowed & nesting::comment) != 0 && takeOpen(m_rules.comment, user_style::comment)) || ((allowed & nesting::lineComment) != 0 && takeLineComment())
        || ((allowed & nesting::operators1) != 0 && takeOperator()) || ((allowed & nesting::numbers) != 0 && takeNumber(numberEndsInside(state.style, state.entry))))
        return;
    if (!isSpaceAt(m_reading)) {
        ++m_reading;
        return;
    }
    if (finishWord()) {
        advance(m_reading + 1, state.style);
        m_wordStart = m_reading;
    }
}

// Whether the text right before the end of the line lets a line comment go on.
bool LanguageScanner::isContinued(const Pair::Entry &entry) const
{
    return std::any_of(entry.escape.begin(), entry.escape.end(), [this](const LanguageRules::Piece &piece) {
        const std::size_t size = piece.text.size();
        return size != 0 && m_reading >= m_line.start + size && m_rules.folded(m_text.substr(m_reading - size, size)) == piece.text;
    });
}

// The end of a line in a line comment.
bool LanguageScanner::takeLineEnd(const Pair::Entry &entry)
{
    const std::size_t length = lengthOf(LanguageRules::Piece{{}, true}, m_reading);
    if (length == 0)
        return false;
    const bool goesOn = isContinued(entry);
    if (!finishWord())
        return true;
    if (goesOn) {
        advance(m_reading + length, user_style::lineComment);
        m_wordStart = m_reading;
    } else {
        close(length, true);
    }
    return true;
}
void LanguageScanner::close(std::size_t length, bool atLineEnd)
{
    // A delimiter that ends at the end of the line also ends the line comment that it stands in.
    if (atLineEnd && ownStyle() >= user_style::firstDelimiter && m_states.of(m_states.of(m_state).around).style == user_style::lineComment)
        m_state = m_states.of(m_state).around;
    const LanguageStates::State state = m_states.of(m_state);
    advance(m_reading + length, state.style);
    m_state = state.around;
    m_wordStart = m_reading;
}

bool LanguageScanner::takeOpen(const Pair &pair, int style)
{
    if (!pair.starts.test(static_cast<unsigned char>(lower(m_reading))) && (!m_rules.ignoresCase || isAscii(at(m_reading))))
        return false;
    for (std::size_t index = 0; index < pair.entries.size(); ++index) {
        const std::size_t length = firstOf(pair.entries[index].open, m_reading);
        if (length == 0)
            continue;
        if (!finishWord())
            return true;
        m_state = m_states.inside(m_state, style, index);
        advance(m_reading + length, style);
        m_wordStart = m_reading;
        return true;
    }
    return false;
}

bool LanguageScanner::takeLineComment()
{
    if (m_rules.linePlace != UserLanguage::Anywhere) {
        const bool isAllowed = m_rules.linePlace == UserLanguage::AtLineStart
                                   ? m_reading == m_line.start
                                   : std::all_of(m_text.begin() + static_cast<std::ptrdiff_t>(m_line.start), m_text.begin() + static_cast<std::ptrdiff_t>(m_reading),
                                                 [](char each) { return static_cast<unsigned char>(each) <= 32; });
        if (!isAllowed)
            return false;
    }
    return takeOpen(m_rules.lineComment, user_style::lineComment);
}

bool LanguageScanner::takeOperator()
{
    if (isSpaceAt(m_reading))  // the end of a line keeps its look
        return false;
    const std::size_t length = firstOf(m_rules.operators1, m_reading);
    if (length == 0)
        return false;
    if (finishWord()) {
        advance(m_reading + length, user_style::operators);
        m_wordStart = m_reading;
    }
    return true;
}

bool LanguageScanner::takeFoldingInCode()
{
    const LanguageRules::FoldingPieces &code = m_rules.code1;
    for (const auto &[pieces, folding] : {std::pair{&code.open, LanguageRules::Open}, {&code.middle, LanguageRules::Middle}, {&code.close, LanguageRules::Close}}) {
        const std::size_t length = firstOf(*pieces, m_reading);
        if (length == 0)
            continue;
        if (finishWord()) {
            fold(folding);
            advance(m_reading + length, user_style::foldingInCode1);
            m_wordStart = m_reading;
        }
        return true;
    }
    return false;
}

bool LanguageScanner::takeNumber(const std::bitset<256> &ends)
{
    const std::size_t end = numberAt(m_reading, ends);
    if (end == m_reading)
        return false;
    if (!finishWord())
        return true;
    advance(end, user_style::number);
    m_wordStart = m_numberEnd = m_reading;
    return true;
}

const std::bitset<256> &LanguageScanner::numberEndsInside(int style, std::size_t entry)
{
    const auto [found, isNew] = m_numberEnds.try_emplace({style, entry});
    if (!isNew)
        return found->second;
    std::bitset<256> &ends = found->second;
    const Pair &pair = style == user_style::comment ? m_rules.comment : style == user_style::lineComment ? m_rules.lineComment : m_rules.delimiters[static_cast<std::size_t>(style - user_style::firstDelimiter)];
    for (const LanguageRules::Piece &piece : pair.entries[entry].close) {
        if (piece.isLineEnd)
            continue;  // is white space
        ends.set(static_cast<unsigned char>(piece.text.front()));
    }
    const int allowed = m_rules.nesting[static_cast<std::size_t>(style)];
    for (std::size_t index = 0; index < m_rules.delimiters.size(); ++index) {
        if ((allowed & nesting::delimiter(static_cast<int>(index))) != 0)
            ends |= m_rules.delimiters[index].starts;
    }
    if ((allowed & nesting::comment) != 0)
        ends |= m_rules.comment.starts;
    if ((allowed & nesting::lineComment) != 0)
        ends |= m_rules.lineComment.starts;
    if ((allowed & nesting::operators1) != 0)
        ends |= m_rules.operatorStarts;
    return ends;
}

std::size_t LanguageScanner::numberAt(std::size_t place, const std::bitset<256> &ends)
{
    const LanguageRules::Numbers &rules = m_rules.numbers;
    const auto isSeparator = [&](std::size_t where) { const char each = at(where); return (each == '.' && rules.hasDot) || (each == ',' && rules.hasComma); };
    const auto isSign = [this](std::size_t where) { const char each = at(where); return each == '+' || each == '-'; };
    std::size_t reading = place;
    int prefix = 0;
    bool hasExtra2 = false;
    bool hasSeparator = false;
    bool isFree = !isSign(place);
    if (!isFree)
        isFree = place == 0 || m_text[place - 1] < '0' || m_text[place - 1] > '9';

    // How it starts.
    const std::size_t start = at(place) == '-' ? place + 1 : place;
    const auto prefixAt = [&](const Pieces &prefixes, bool isSecond) -> std::size_t {
        for (const LanguageRules::Piece &each : prefixes) {
            const std::size_t length = lengthOf(each, start);
            if (length != 0 && (isDigitAt(start + length) || (isSecond && firstOf(rules.extras1, start + length) != 0)))
                return length;
        }
        return 0;
    };
    if (isSeparator(place) && isDigitAt(place + 1)) {
        reading = place + 1;
        hasSeparator = true;
    } else if (const std::size_t length = prefixAt(rules.prefixes2, true); length != 0) {
        prefix = 2;
        reading = start + length;
    } else if (const std::size_t first = prefixAt(rules.prefixes1, false); first != 0) {
        prefix = 1;
        reading = start + first;
    } else if (const std::size_t extra = firstOf(rules.extras2, start); extra != 0) {
        hasExtra2 = true;
        reading = start + extra;
    } else if (isDigitAt(place)) {
        reading = place + 1;
    } else if (isFree && isSign(place) && isDigitAt(place + 1)) {
        reading = place + 2;
    } else {
        return place;
    }

    // How it goes on.
    bool hasRange = false;
    bool isBehindRange = false;
    bool hasSuffix1 = false;
    bool hasSuffix2 = false;
    bool hasExponent = false;
    for (;;) {
        if (reading >= m_text.size() || isSpaceAt(reading) || ends.test(static_cast<unsigned char>(lower(reading)))) {
            at(reading);
            return hasExtra2 && !hasSuffix1 ? place : reading;
        }
        if (const std::size_t length = hasRange ? 0 : firstOf(rules.range, reading); length != 0) {
            if (hasExtra2 && !hasSuffix1)
                return place;
            reading += length;
            hasRange = isBehindRange = true;
            prefix = 0;
            hasExtra2 = hasSeparator = hasSuffix1 = hasSuffix2 = hasExponent = false;
            continue;
        }
        if (hasSuffix2)
            return place;
        const bool isFirst = std::exchange(isBehindRange, false);
        if (const std::size_t length = prefix == 2 && !hasExponent ? firstOf(rules.extras1, reading) : 0; length != 0) {
            reading += length;
            continue;
        }
        if (prefix == 0 && !hasSuffix1) {
            if (const std::size_t length = firstOf(rules.suffixes1, reading); length != 0) {
                reading += length;
                hasSuffix1 = true;
                continue;
            }
            if (const std::size_t length = firstOf(rules.extras2, reading); length != 0) {
                reading += length;
                hasExtra2 = true;
                continue;
            }
        }
        if (const std::size_t length = firstOf(rules.suffixes2, reading); length != 0) {
            reading += length;
            hasSuffix2 = true;
            continue;
        }
        if (isFirst) {
            if (const std::size_t second = firstOf(rules.prefixes2, reading); second != 0) {
                reading += second;
                prefix = 2;
                continue;
            }
            if (const std::size_t first = firstOf(rules.prefixes1, reading); first != 0) {
                reading += first;
                prefix = 1;
                continue;
            }
        }
        if (isDigitAt(reading)) {
            ++reading;
            continue;
        }
        const bool isBehindDigit = m_text[reading - 1] >= '0' && m_text[reading - 1] <= '9';
        if (isSeparator(reading) && !hasSeparator && isDigitAt(reading + 1) && (isBehindDigit || isFirst)) {
            ++reading;
            hasSeparator = true;
            continue;
        }
        if ((at(reading) == 'e' || at(reading) == 'E') && !hasExponent && isBehindDigit && prefix == 0 && !hasExtra2
            && (isDigitAt(reading + 1) || (isSign(reading + 1) && isDigitAt(reading + 2)))) {
            reading += isDigitAt(reading + 1) ? 1 : 2;
            hasExponent = true;
            hasSeparator = false;
            continue;
        }
        return place;
    }
}

bool LanguageScanner::finishWord()
{
    const std::size_t end = m_reading;
    if (m_wordStart >= end)
        return true;
    const bool isPlain = m_state == LanguageStates::plain;
    const int style = isPlain ? 0 : ownStyle();
    const bool isInComment = style == user_style::comment || style == user_style::lineComment;
    const int allowed = isPlain ? ~0 : m_rules.nesting[static_cast<std::size_t>(style)];
    bool isTaken = (allowed & nesting::operators2) != 0 && takeWord(m_rules.operators2, user_style::operators);
    isTaken = isTaken || (isPlain && takeFoldingWord(m_rules.code2, user_style::foldingInCode2));
    isTaken = isTaken || ((isPlain || isInComment) && takeFoldingWord(m_rules.inComment, user_style::foldingInComment));
    for (int group = 0; group < UserLanguage::groups && !isTaken; ++group)
        isTaken = (allowed & nesting::keywords(group)) != 0 && takeWord(m_rules.keywords[static_cast<std::size_t>(group)], user_style::firstKeywords + group);
    if (!isTaken)
        advance(end, isPlain ? user_style::normal : style);
    m_wordStart = m_place;
    return m_place == end;
}

bool LanguageScanner::takeFoldingWord(const LanguageRules::FoldingWords &words, int style)
{
    return takeWord(words.open, style, LanguageRules::Open) || takeWord(words.middle, style, LanguageRules::Middle) || takeWord(words.close, style, LanguageRules::Close);
}

// The word from m_wordStart to m_reading.
bool LanguageScanner::takeWord(const Words &words, int style, LanguageRules::Folding folding)
{
    if (words.isEmpty())
        return false;
    const std::string word = m_rules.folded(m_text.substr(m_wordStart, m_reading - m_wordStart));
    std::size_t end = 0;
    if (!words.phrases.empty()) {
        if (const auto found = words.phrases.find(word); found != words.phrases.end())
            end = phraseEnd(found->second, words.hasPrefixMode);
    }
    if (end == 0 && words.single.contains(word))
        end = m_reading;
    // Only beginnings that a keyword can have: a word can be a whole line without a space.
    for (std::size_t size = std::min(word.size() - 1, words.longest); end == 0 && words.hasPrefixMode && size > 0; --size) {
        if (words.single.contains(word.substr(0, size)))
            end = m_reading;
    }
    if (end == 0)
        return false;
    fold(folding);
    advance(end, style);
    return true;
}

// Where the keyword of several words ends whose first word ends at m_reading; 0: there is none.
std::size_t LanguageScanner::phraseEnd(const std::vector<Words::Phrase> &phrases, bool hasPrefixMode)
{
    for (const Words::Phrase &phrase : phrases) {
        std::size_t reading = m_reading;
        bool isHere = true;
        for (const Words::Next &next : phrase.next) {
            const std::size_t before = reading;
            while (isSpaceAt(reading) && (next.canCrossLines || at(reading) == ' ' || at(reading) == '\t'))
                ++reading;
            const std::size_t length = reading == before ? 0 : lengthOf(next.text, reading);
            isHere = length != 0;
            if (!isHere)
                break;
            reading += length;
        }
        if (!isHere)
            continue;
        const auto isEnd = [&] { return reading >= m_text.size() || isSpaceAt(reading) || m_rules.phraseEnds.test(static_cast<unsigned char>(lower(reading))); };
        at(reading);
        if (!isEnd())
            continue;
        const std::size_t end = reading;
        if (!hasPrefixMode || !isSpaceAt(reading))
            return end;
        // The word behind it gets the look too.
        while (isSpaceAt(reading))
            ++reading;
        const std::size_t next = reading;
        while (!isEnd())
            ++reading;
        at(reading);
        return reading > next ? reading : end;
    }
    return 0;
}

} // namespace chrono_text
