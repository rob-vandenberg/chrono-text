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

#include "compare/compared_lines.h"

#include "compare/block_places.h"
#include "compare/line_partners.h"
#include "compare/sequence_match.h"

#include <QHash>

#include <algorithm>
#include <cstring>

// --- Version ------------------------------------------------------------
// compared_lines.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Initial release

namespace chrono_text {

namespace {

using Lines = std::vector<QByteArrayView>;

// As the text area has them: behind the last line end there is one more line.
Lines split(QByteArrayView text)
{
    Lines lines;
    qsizetype start = 0;
    for (qsizetype at = 0; at < text.size(); ++at) {
        const char sign = text[at];
        if (sign != '\n' && sign != '\r')
            continue;
        lines.push_back(text.sliced(start, at - start));
        if (sign == '\r' && at + 1 < text.size() && text[at + 1] == '\n')
            ++at;
        start = at + 1;
    }
    lines.push_back(text.sliced(start));
    return lines;
}

bool isBlank(char sign)
{
    return sign == ' ' || sign == '\t';
}

int indentOf(QByteArrayView line)
{
    constexpr int tab = 8;
    int indent = 0;
    for (const char sign : line) {
        if (sign == ' ')
            ++indent;
        else if (sign == '\t')
            indent += tab - indent % tab;
        else
            break;
    }
    return indent;
}

// Both texts as numbers: lines that count as equal have the same.
class Numbers
{
public:
    explicit Numbers(const CompareTicks &ticks) : m_ticks(ticks) {}

    int of(QByteArrayView line)
    {
        const bool isChanged = m_ticks.ignoresSpaces || m_ticks.ignoresCase;
        QByteArray counted;
        if (isChanged) {
            counted = line.toByteArray();
            if (m_ticks.ignoresSpaces)
                counted.removeIf(isBlank);
            if (m_ticks.ignoresCase)
                counted = QString::fromUtf8(counted).toCaseFolded().toUtf8();
        } else {
            counted = QByteArray::fromRawData(line.data(), line.size());  // the text outlives this
        }
        if (const auto found = m_numbers.constFind(counted); found != m_numbers.cend())
            return *found;
        const int number = static_cast<int>(m_numbers.size());
        m_numbers.insert(counted, number);
        return number;
    }

private:
    const CompareTicks &m_ticks;
    QHash<QByteArray, int> m_numbers;
};

struct Side {
    Lines lines;
    std::vector<block_places::Line> read;  // those that count
    std::vector<int> places;               // of those in the text
};

class Comparer
{
public:
    Comparer(const std::array<QByteArrayView, 2> &texts, const CompareTicks &ticks, CompareProgress &progress)
        : m_ticks(ticks)
        , m_progress(progress)
    {
        Numbers numbers(ticks);
        for (const std::size_t side : {std::size_t(0), std::size_t(1)}) {
            m_sides[side].lines = split(texts[side]);
            m_result[side].resize(m_sides[side].lines.size());
            read(side, numbers);
        }
    }

    std::optional<ComparedLines> run()
    {
        m_progress.percent = readPart;
        std::array<std::vector<int>, 2> partners;
        {
            std::array<std::vector<int>, 2> rows;
            for (const std::size_t side : {std::size_t(0), std::size_t(1)}) {
                for (const block_places::Line &line : m_sides[side].read)
                    rows[side].push_back(line.number);
            }
            partners[0] = sequence_match::find(rows[0], rows[1], m_progress.isCancelled);
        }
        if (m_progress.isCancelled)
            return std::nullopt;
        partners[1].assign(m_sides[1].read.size(), -1);
        for (std::size_t line = 0; line < partners[0].size(); ++line) {
            if (partners[0][line] >= 0)
                partners[1][static_cast<std::size_t>(partners[0][line])] = static_cast<int>(line);
        }
        block_places::choose(m_sides[0].read, partners[0], partners[1]);
        block_places::choose(m_sides[1].read, partners[1], partners[0]);
        m_progress.percent = matchedPart;
        for (std::size_t line = 0; line < partners[0].size(); ++line) {
            if (partners[0][line] >= 0)
                pair(static_cast<int>(line), partners[0][line], LineKind::Equal);
        }
        pairIgnored();
        if (m_ticks.detectsMoves)
            findMoves();
        findChanged();
        if (m_progress.isCancelled)
            return std::nullopt;
        return std::move(m_result);
    }

private:
    static constexpr int readPart = 10;  // percent
    static constexpr int matchedPart = 60;

    void read(std::size_t side, Numbers &numbers)
    {
        Side &own = m_sides[side];
        for (std::size_t line = 0; line < own.lines.size(); ++line) {
            const QByteArrayView text = own.lines[line];
            const bool hasOnlyBlanks = std::all_of(text.begin(), text.end(), isBlank);
            if (m_ticks.ignoresEmptyLines && (text.isEmpty() || (m_ticks.ignoresSpaces && hasOnlyBlanks))) {
                m_result[side][line].kind = LineKind::Ignored;
                continue;
            }
            own.read.push_back({numbers.of(text), indentOf(text), hasOnlyBlanks});
            own.places.push_back(static_cast<int>(line));
        }
    }

    // Lines are given by their place among those that count.
    ComparedLine &result(std::size_t side, int line) { return m_result[side][static_cast<std::size_t>(m_sides[side].places[static_cast<std::size_t>(line)])]; }
    bool isFree(std::size_t side, int line) { return result(side, line).partner < 0; }
    void pair(int left, int right, LineKind kind)
    {
        result(0, left).kind = kind;
        result(1, right).kind = kind;
        result(0, left).partner = m_sides[1].places[static_cast<std::size_t>(right)];
        result(1, right).partner = m_sides[0].places[static_cast<std::size_t>(left)];
    }

    // Empty lines that don't count stand level too where both texts have one below the same equal line.
    void pairIgnored()
    {
        if (!m_ticks.ignoresEmptyLines)
            return;
        const auto isIgnored = [this](std::size_t side, std::ptrdiff_t line) {
            return line < static_cast<std::ptrdiff_t>(m_result[side].size()) && m_result[side][static_cast<std::size_t>(line)].kind == LineKind::Ignored;
        };
        const auto pairFrom = [&](std::ptrdiff_t left, std::ptrdiff_t right) {
            for (; isIgnored(0, left) && isIgnored(1, right); ++left, ++right) {
                m_result[0][static_cast<std::size_t>(left)].partner = right;
                m_result[1][static_cast<std::size_t>(right)].partner = left;
            }
        };
        pairFrom(0, 0);
        for (std::size_t line = 0; line < m_result[0].size(); ++line) {
            if (m_result[0][line].kind == LineKind::Equal)
                pairFrom(static_cast<std::ptrdiff_t>(line) + 1, m_result[0][line].partner + 1);
        }
    }

    void findMoves()
    {
        constexpr int several = -2;
        std::array<QHash<int, int>, 2> alone;  // where a line stands that comes once among those without a partner
        for (const std::size_t side : {std::size_t(0), std::size_t(1)}) {
            for (int line = 0; line < static_cast<int>(m_sides[side].read.size()); ++line) {
                if (!isFree(side, line))
                    continue;
                const int number = m_sides[side].read[static_cast<std::size_t>(line)].number;
                alone[side].insert(number, alone[side].contains(number) ? several : line);
            }
        }
        const auto goesWith = [this](int left, int right) {
            return left >= 0 && right >= 0 && left < static_cast<int>(m_sides[0].read.size()) && right < static_cast<int>(m_sides[1].read.size()) && isFree(0, left)
                   && isFree(1, right) && m_sides[0].read[static_cast<std::size_t>(left)].number == m_sides[1].read[static_cast<std::size_t>(right)].number;
        };
        for (int line = 0; line < static_cast<int>(m_sides[0].read.size()); ++line) {
            const block_places::Line &read = m_sides[0].read[static_cast<std::size_t>(line)];
            if (read.isEmpty || !isFree(0, line) || alone[0].value(read.number, several) != line)
                continue;
            const int other = alone[1].value(read.number, several);
            if (other < 0 || !isFree(1, other))
                continue;
            pair(line, other, LineKind::Moved);
            for (const int step : {-1, 1}) {
                for (int away = step; goesWith(line + away, other + away); away += step)
                    pair(line + away, other + away, LineKind::Moved);
            }
        }
    }

    void findChanged()
    {
        LinePartners partners(m_progress);
        const int left = static_cast<int>(m_sides[0].read.size());
        const int right = static_cast<int>(m_sides[1].read.size());
        const auto isEqual = [this](std::size_t side, int line) { return result(side, line).kind == LineKind::Equal; };
        for (int line = 0, other = 0; (line < left || other < right) && !m_progress.isCancelled;) {
            if (line < left && other < right && isEqual(0, line) && isEqual(1, other)) {
                ++line;
                ++other;
                continue;
            }
            std::array<std::vector<int>, 2> free;  // of the block
            for (; line < left && !isEqual(0, line); ++line) {
                if (isFree(0, line))
                    free[0].push_back(line);
            }
            for (; other < right && !isEqual(1, other); ++other) {
                if (isFree(1, other))
                    free[1].push_back(other);
            }
            pairAlike(free, partners);
            m_progress.percent = matchedPart + static_cast<int>(static_cast<double>(100 - matchedPart) * (line + other) / (left + right));
        }
    }

    void pairAlike(const std::array<std::vector<int>, 2> &free, LinePartners &partners)
    {
        if (free[0].empty() || free[1].empty())
            return;
        std::array<std::vector<LineWords>, 2> words;
        for (const std::size_t side : {std::size_t(0), std::size_t(1)}) {
            for (const int line : free[side])
                words[side].emplace_back(m_sides[side].lines[static_cast<std::size_t>(m_sides[side].places[static_cast<std::size_t>(line)])], m_ticks);
        }
        for (const auto &[first, second] : partners.find(words[0], words[1])) {
            const auto left = static_cast<std::size_t>(first);
            const auto right = static_cast<std::size_t>(second);
            pair(free[0][left], free[1][right], LineKind::Changed);
            std::array<std::vector<LitPart>, 2> lit = LineWords::different(words[0][left], words[1][right]);
            result(0, free[0][left]).lit = std::move(lit[0]);
            result(1, free[1][right]).lit = std::move(lit[1]);
        }
    }

    CompareTicks m_ticks;
    CompareProgress &m_progress;
    std::array<Side, 2> m_sides;
    ComparedLines m_result;
};

} // namespace

std::optional<ComparedLines> compareTexts(const std::array<QByteArrayView, 2> &texts, const CompareTicks &ticks, CompareProgress &progress)
{
    return Comparer(texts, ticks, progress).run();
}

bool isSame(const ComparedLines &lines)
{
    return std::all_of(lines.begin(), lines.end(), [](const std::vector<ComparedLine> &side) {
        return std::all_of(side.begin(), side.end(), [](const ComparedLine &line) { return line.kind == LineKind::Equal || line.kind == LineKind::Ignored; });
    });
}

} // namespace chrono_text
