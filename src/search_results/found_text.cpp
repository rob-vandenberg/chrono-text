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

#include "search_results/found_text.h"

#include <algorithm>
#include <cstring>

// --- Version ------------------------------------------------------------
// found_text.cpp 1.0.139

// --- Version history ----------------------------------------------------
// v1.0.139: Localization is called Regional Formats
// v0.2.73: Find in Files; more of a long line
// v0.2.72: Initial release

namespace chrono_text {

namespace {

using text_search::Position;
using text_search::Range;

constexpr Position longestRow = 2000;   // bytes of a line that are shown
constexpr Position keepsStart = 200;   // a match up to here is in view with the start of the line
constexpr Position beforeMatch = 30;   // of them, before the match, when the start of the line is cut off

// Goes through the lines of a text, from the top down.
class Lines
{
public:
    explicit Lines(const QByteArray &text) : m_text(text) {}

    int number() const { return m_number; }
    Position start() const { return m_start; }
    Position end() const { return endFrom(m_start); }  // before its line ending
    void goTo(Position place)
    {
        for (Position end = endFrom(m_start); end < m_text.size(); end = endFrom(m_start)) {
            const bool hasTwo = m_text.at(end) == '\r' && end + 1 < m_text.size() && m_text.at(end + 1) == '\n';
            const Position next = end + (hasTwo ? 2 : 1);
            if (next > place)
                return;
            m_start = next;
            m_end = -1;
            ++m_number;
        }
    }

private:
    Position endFrom(Position start) const
    {
        if (m_end >= 0)
            return m_end;
        const char *text = m_text.constData();
        const auto *feed = static_cast<const char *>(std::memchr(text + start, '\n', static_cast<std::size_t>(m_text.size() - start)));
        m_end = feed == nullptr ? m_text.size() : feed - text;
        if (const auto *back = static_cast<const char *>(std::memchr(text + start, '\r', static_cast<std::size_t>(m_end - start))); back != nullptr)
            m_end = back - text;
        return m_end;
    }

    const QByteArray &m_text;
    Position m_start = 0;
    mutable Position m_end = -1;
    int m_number = 1;
};

bool isInsideCharacter(const QByteArray &text, Position place)
{
    return place > 0 && place < text.size() && (static_cast<unsigned char>(text.at(place)) & 0xC0) == 0x80;
}

} // namespace

void addRow(FoundText &found, const ResultManner &manner, int line, const QByteArray &shown, const std::vector<Range> &hits)
{
    const QByteArray label = manner.lineLabel.arg(manner.regionalFormats.number(line, 0)).toUtf8();
    FoundText::Row row;
    row.firstHit = found.hits();
    row.hits = static_cast<int>(hits.size());
    row.line = line;
    row.prefix = static_cast<int>(label.size()) + 2;  // the tab before it and the space behind it
    row.length = row.prefix + static_cast<int>(shown.size()) + 1;
    const qsizetype start = found.styles.size() + row.prefix;
    found.text += '\t' + label + ' ' + shown + '\n';
    found.styles += QByteArray(1, result_style::text) + QByteArray(label.size(), result_style::line) + QByteArray(shown.size() + 2, result_style::text);
    for (const Range &hit : hits) {
        if (hit.start < 0 || hit.start > shown.size()) {
            found.shownAt.push_back(-1);
            continue;
        }
        found.shownAt.push_back(row.prefix + static_cast<int>(hit.start));
        for (Position place = hit.start; place < std::min<Position>(hit.end, shown.size()); ++place)
            found.styles[start + place] = result_style::match;
    }
    found.rows.push_back(row);
}

FoundText findIn(TextInMemory &text, const text_search::Query &query, const std::vector<Range> &ranges, const ResultManner &manner,
                 const std::atomic_bool *isUnwanted)
{
    FoundText found;
    Lines lines(text.bytes());
    std::vector<Range> ofLine;  // the matches of the row that is being made
    const auto endRow = [&] {
        if (ofLine.empty())
            return;
        const Position first = ofLine.front().start;
        Position start = lines.start();
        Position end = lines.end();
        if (end - start > longestRow && std::min(ofLine.front().end, end) - start > keepsStart)
            start = std::max(start, first - beforeMatch);
        end = std::min(end, start + longestRow);
        while (isInsideCharacter(text.bytes(), start))
            --start;
        while (isInsideCharacter(text.bytes(), end))
            --end;
        const QByteArray before = start > lines.start() ? QByteArrayLiteral("...") : QByteArray();
        const QByteArray behind = end < lines.end() ? QByteArrayLiteral("...") : QByteArray();
        for (Range &hit : ofLine) {
            const bool isCutOff = hit.start > end;
            hit = isCutOff ? Range{-1, -1} : Range{hit.start - start + before.size(), std::min(hit.end, end) - start + before.size()};
        }
        addRow(found, manner, lines.number(), before + text.bytes().mid(start, std::max<Position>(end - start, 0)) + behind, ofLine);
        ofLine.clear();
    };
    try {
        text.findAll(query, ranges, [&](const Range &match) {
            if (manner.hasOneHitPerRow || (!ofLine.empty() && match.start > lines.end()))
                endRow();
            if (static_cast<int>(found.places.size() / 2) >= manner.mostHits || found.text.size() >= manner.mostText) {
                found.isStopped = true;
                return false;
            }
            if (ofLine.empty())
                lines.goTo(match.start);
            ofLine.push_back(match);
            found.places.push_back(match.start);
            found.places.push_back(match.end);
            return true;
        }, isUnwanted);
    } catch (const text_search::TakesTooLong &) {
        found.isStopped = true;
        found.tookTooLong = isUnwanted == nullptr || !*isUnwanted;  // a search that was stopped ends in the same way
    }
    endRow();
    return found;
}

} // namespace chrono_text
