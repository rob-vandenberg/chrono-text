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

#include "compare/line_words.h"

#include "compare/sequence_match.h"

#include <QHash>
#include <QStringDecoder>

#include <algorithm>

// --- Version ------------------------------------------------------------
// line_words.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Initial release

namespace chrono_text {

namespace {

constexpr double leastByWords = 0.4;    // of the shorter line
constexpr double leastByLetters = 0.6;  // of the longer line
constexpr std::size_t mostCells = 1000000;  // of a table for two lines

int bytesOf(char32_t character)
{
    return character < 0x80 ? 1 : character < 0x800 ? 2 : character < 0x10000 ? 3 : 4;
}

// The pairs of a longest common row, by weight; `weight(i, j)` is 0 when the two don't go together.
template <typename Weight>
std::vector<std::pair<int, int>> heaviest(int rows, int columns, const Weight &weight)
{
    const auto width = static_cast<std::size_t>(columns) + 1;
    std::vector<int> best((static_cast<std::size_t>(rows) + 1) * width, 0);  // from here to the end
    const auto place = [width](int row, int column) { return static_cast<std::size_t>(row) * width + static_cast<std::size_t>(column); };
    for (int row = rows - 1; row >= 0; --row) {
        for (int column = columns - 1; column >= 0; --column) {
            const int here = weight(row, column);
            const int without = std::max(best[place(row + 1, column)], best[place(row, column + 1)]);
            best[place(row, column)] = here > 0 ? std::max(without, here + best[place(row + 1, column + 1)]) : without;
        }
    }
    std::vector<std::pair<int, int>> pairs;
    for (int row = 0, column = 0; row < rows && column < columns;) {
        const int now = best[place(row, column)];
        if (const int here = weight(row, column); here > 0 && now == here + best[place(row + 1, column + 1)])
            pairs.emplace_back(row++, column++);
        else if (now == best[place(row + 1, column)])
            ++row;
        else
            ++column;
    }
    return pairs;
}

// Only how many characters two texts have in common, in the same order.
int commonLetters(const QString &one, const QString &other)
{
    std::vector<int> row(static_cast<std::size_t>(other.size()) + 1, 0);
    for (const QChar letter : one) {
        int diagonal = 0;
        for (qsizetype at = 0; at < other.size(); ++at) {
            const auto next = static_cast<std::size_t>(at) + 1;
            const int above = row[next];
            row[next] = letter == other[at] ? diagonal + 1 : std::max(above, row[next - 1]);
            diagonal = above;
        }
    }
    return row.back();
}

} // namespace

LineWords::LineWords(QByteArrayView line, const CompareTicks &ticks)
{
    // A byte that is no UTF-8 stays one character of one byte.
    const auto next = [&line](qsizetype at) -> std::pair<char32_t, int> {
        const auto lead = static_cast<unsigned char>(line[at]);
        const int length = lead < 0x80 ? 1 : (lead & 0xE0) == 0xC0 ? 2 : (lead & 0xF0) == 0xE0 ? 3 : (lead & 0xF8) == 0xF0 ? 4 : 1;
        if (length == 1 || at + length > line.size())
            return {lead, 1};
        const auto character = QString::fromUtf8(line.sliced(at, length)).toUcs4();
        if (character.size() != 1 || character.front() == QChar::ReplacementCharacter || bytesOf(character.front()) != length)
            return {lead, 1};
        return {character.front(), length};
    };
    for (qsizetype at = 0; at < line.size();) {
        const auto [character, length] = next(at);
        const bool isBlank = character == ' ' || character == '\t';
        const bool isLetter = character == '_' || QChar::isLetterOrNumber(character) || QChar::isMark(character);
        const bool goesOn = isLetter && !m_words.empty() && m_words.back().start + m_words.back().length == at && !m_words.back().isBlank
                            && m_words.back().hash == 1;  // the hash is 1 while a run of letters is read
        if (!goesOn) {
            m_words.push_back({{}, static_cast<int>(at), 0, isBlank, isLetter ? std::size_t(1) : std::size_t(0)});
        }
        m_words.back().text += QString::fromUcs4(&character, 1);
        m_words.back().length += length;
        at += length;
    }
    if (ticks.ignoresSpaces)
        std::erase_if(m_words, [](const Word &word) { return word.isBlank; });
    for (Word &word : m_words) {
        if (ticks.ignoresCase)
            word.text = word.text.toCaseFolded();
        word.hash = qHash(word.text);
        if (word.isBlank)
            continue;
        const int size = static_cast<int>(word.text.size());
        m_size += size;
        m_letters += word.text;
        m_counted.emplace_back(word.hash, size);
    }
    std::sort(m_counted.begin(), m_counted.end());
}

double LineWords::highestLikeness(const LineWords &one, const LineWords &other)
{
    const int shorter = std::min(one.m_size, other.m_size);
    if (shorter == 0)
        return one.m_size == other.m_size ? 1 : 0;
    int common = 0;
    for (auto left = one.m_counted.begin(), right = other.m_counted.begin(); left != one.m_counted.end() && right != other.m_counted.end();) {
        if (left->first == right->first) {
            common += left->second;
            ++left;
            ++right;
        } else {
            left->first < right->first ? static_cast<void>(++left) : static_cast<void>(++right);
        }
    }
    return static_cast<double>(common) / shorter < leastByWords ? 0 : common;
}

double LineWords::likeness(const LineWords &one, const LineWords &other, bool byLetters)
{
    const int shorter = std::min(one.m_size, other.m_size);
    const int longer = std::max(one.m_size, other.m_size);
    if (shorter == 0)
        return longer == 0 ? 1 : 0;
    if (byLetters) {
        if (static_cast<double>(shorter) / longer < leastByLetters || static_cast<std::size_t>(shorter) * static_cast<std::size_t>(longer) > mostCells)
            return 0;
        const int common = commonLetters(one.m_letters, other.m_letters);
        return static_cast<double>(common) / longer < leastByLetters ? 0 : common;
    }
    if (const double highest = highestLikeness(one, other); highest == 0 || one.m_words.size() * other.m_words.size() > mostCells)
        return highest;
    int common = 0;
    const auto weight = [&](int row, int column) {
        const Word &left = one.m_words[static_cast<std::size_t>(row)];
        const Word &right = other.m_words[static_cast<std::size_t>(column)];
        return !left.isBlank && left.hash == right.hash && left.text == right.text ? static_cast<int>(left.text.size()) : 0;
    };
    for (const auto &[row, column] : heaviest(static_cast<int>(one.m_words.size()), static_cast<int>(other.m_words.size()), weight))
        common += weight(row, column);
    // A line that is hardly longer goes before a much longer one with the same words.
    constexpr double perLetter = 0.001;
    return static_cast<double>(common) / shorter < leastByWords ? 0 : common + static_cast<double>(shorter) / longer - perLetter;
}

std::array<std::vector<LitPart>, 2> LineWords::different(const LineWords &one, const LineWords &other)
{
    const auto rows = static_cast<int>(one.m_words.size());
    const auto columns = static_cast<int>(other.m_words.size());
    std::array<std::vector<bool>, 2> isEqual{std::vector<bool>(one.m_words.size()), std::vector<bool>(other.m_words.size())};
    if (one.m_words.size() * other.m_words.size() <= mostCells) {
        // Blanks count too, but far less than letters.
        constexpr int perLetter = 1000;
        const auto weight = [&](int row, int column) {
            const Word &left = one.m_words[static_cast<std::size_t>(row)];
            const Word &right = other.m_words[static_cast<std::size_t>(column)];
            return left.hash != right.hash || left.text != right.text ? 0 : left.isBlank ? 1 : perLetter * static_cast<int>(left.text.size());
        };
        for (const auto &[row, column] : heaviest(rows, columns, weight)) {
            isEqual[0][static_cast<std::size_t>(row)] = true;
            isEqual[1][static_cast<std::size_t>(column)] = true;
        }
    } else {
        QHash<QString, int> known;
        const auto numbers = [&known](const std::vector<Word> &words) {
            std::vector<int> found;
            for (const Word &word : words)
                found.push_back(known.contains(word.text) ? known.value(word.text) : *known.insert(word.text, static_cast<int>(known.size())));
            return found;
        };
        const std::vector<int> left = numbers(one.m_words);
        const std::atomic<bool> isCancelled = false;
        const std::vector<int> partners = sequence_match::find(left, numbers(other.m_words), isCancelled);
        for (std::size_t word = 0; word < partners.size(); ++word) {
            if (partners[word] < 0)
                continue;
            isEqual[0][word] = true;
            isEqual[1][static_cast<std::size_t>(partners[word])] = true;
        }
    }
    std::array<std::vector<LitPart>, 2> lit;
    for (const std::size_t side : {std::size_t(0), std::size_t(1)}) {
        const std::vector<Word> &words = side == 0 ? one.m_words : other.m_words;
        for (std::size_t word = 0; word < words.size(); ++word) {
            if (isEqual[side][word])
                continue;
            if (!lit[side].empty() && lit[side].back().start + lit[side].back().length == words[word].start)
                lit[side].back().length += words[word].length;
            else
                lit[side].push_back({words[word].start, words[word].length});
        }
    }
    return lit;
}

} // namespace chrono_text
