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

#include "compare/comparison.h"

#include "compare/compare_look.h"
#include "documents/document.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <algorithm>
#include <utility>

// --- Version ------------------------------------------------------------
// comparison.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Initial release

namespace chrono_text {

namespace {

using Scintilla::sptr_t;
using Scintilla::uptr_t;

bool isMarked(const ComparedLine &line)
{
    return line.kind != LineKind::Equal && line.kind != LineKind::Ignored;
}

} // namespace

Comparison::Comparison(Kind kind, const std::array<Document *, 2> &documents, const std::array<ScintillaEditBase *, 2> &areas, QObject *parent)
    : QObject(parent)
    , m_kind(kind)
{
    m_settling.setSingleShot(true);
    m_settling.setInterval(0);
    connect(&m_settling, &QTimer::timeout, this, [this] {
        if (!std::exchange(m_hasMore, false))
            return;
        settle();
        emit changed();
    });
    for (const int side : {0, 1}) {
        const auto index = static_cast<std::size_t>(side);
        m_documents[index] = documents[index];
        m_areas[index] = areas[index];
        connect(areas[index], &ScintillaEditBase::modified, this,
                [this, side](Scintilla::ModificationFlags type, Scintilla::Position position, Scintilla::Position, Scintilla::Position linesAdded) {
                    const bool isInserted = Scintilla::FlagSet(type, Scintilla::ModificationFlags::InsertText);
                    if (isInserted || Scintilla::FlagSet(type, Scintilla::ModificationFlags::DeleteText))
                        follow(side, isInserted, position, linesAdded);
                });
    }
}

Comparison::~Comparison()
{
    for (ScintillaEditBase *area : m_areas) {
        if (area != nullptr)
            compare_look::clear(area);
    }
}

int Comparison::sideOf(const Document *document) const
{
    return document == nullptr ? -1 : m_documents[0] == document ? 0 : m_documents[1] == document ? 1 : -1;
}

std::array<LineRange, 2> Comparison::ranges() const
{
    std::array<LineRange, 2> ranges = m_ranges;
    for (const std::size_t side : {std::size_t(0), std::size_t(1)}) {
        if (!m_isPart && m_areas[side] != nullptr)
            ranges[side] = {0, static_cast<std::ptrdiff_t>(m_areas[side]->send(SCI_GETLINECOUNT))};
    }
    return ranges;
}

void Comparison::take(const ComparedLines &lines, const std::array<LineRange, 2> &ranges)
{
    m_ranges = ranges;
    m_moves = {};
    m_isOutdated = m_isBehind;
    m_isPart = false;
    for (const std::size_t side : {std::size_t(0), std::size_t(1)}) {
        ScintillaEditBase *area = m_areas[side];
        const auto count = static_cast<std::size_t>(area->send(SCI_GETLINECOUNT));
        m_isPart = m_isPart || lines[side].size() < count;
        // Outside the compared lines nothing is marked.
        ComparedLine outside;
        outside.kind = LineKind::Ignored;
        m_lines[side].assign(count, outside);
        for (std::size_t line = 0; line < lines[side].size() && line + static_cast<std::size_t>(ranges[side].first) < count; ++line) {
            ComparedLine &own = m_lines[side][line + static_cast<std::size_t>(ranges[side].first)];
            own = lines[side][line];
            if (own.partner >= 0)
                own.partner += ranges[1 - side].first;
        }
        compare_look::clear(area);
        for (std::size_t line = 0; line < count; ++line) {
            if (!isMarked(m_lines[side][line]))
                continue;
            mark(static_cast<int>(side), static_cast<std::ptrdiff_t>(line));
            const auto start = static_cast<std::ptrdiff_t>(area->send(SCI_POSITIONFROMLINE, line));
            for (const LitPart &part : m_lines[side][line].lit)
                compare_look::light(area, start + part.start, part.length);
        }
    }
    findDifferences();
    emit changed();
}

void Comparison::mark(int side, std::ptrdiff_t line) const
{
    using compare_look::Mark;
    const ComparedLine &known = lines(side)[static_cast<std::size_t>(line)];
    if (!isMarked(known))
        return;
    const Mark kind = known.kind == LineKind::Changed ? Mark::Changed : known.kind == LineKind::Moved ? Mark::Moved : side == 0 ? Mark::Removed : Mark::Added;
    compare_look::setMark(area(side), line, kind);
}

std::vector<std::array<std::ptrdiff_t, 2>> Comparison::levels() const
{
    std::vector<std::array<std::ptrdiff_t, 2>> levels;
    // Of selected lines the first ones, also when these two aren't alike.
    if (m_isPart && m_ranges[0].count > 0 && m_ranges[1].count > 0)
        levels.push_back({m_ranges[0].first, m_ranges[1].first});
    const std::vector<ComparedLine> &old = m_lines[0];
    std::ptrdiff_t last = -1;
    for (std::size_t line = 0; line < old.size(); ++line) {
        if (!old[line].isLevel() || old[line].partner <= last)
            continue;
        last = old[line].partner;
        levels.push_back({static_cast<std::ptrdiff_t>(line), last});
    }
    return levels;
}

void Comparison::findDifferences() const
{
    m_differences.clear();
    m_counts = {};
    for (const ComparedLine &line : m_lines[0]) {
        m_counts.removed += line.kind == LineKind::Alone ? 1 : 0;
        m_counts.changed += line.kind == LineKind::Changed ? 1 : 0;
        m_counts.moved += line.kind == LineKind::Moved ? 1 : 0;
    }
    for (const ComparedLine &line : m_lines[1])
        m_counts.added += line.kind == LineKind::Alone ? 1 : 0;

    std::array<std::ptrdiff_t, 2> next{};                // the first line of each text that wasn't looked at
    std::array<std::ptrdiff_t, 2> first{};               // where the difference started
    std::array<std::ptrdiff_t, 2> end{};                 // and the line behind its last one
    bool isOpen = false;
    const auto close = [&] {
        if (isOpen)
            m_differences.push_back({first, {end[0] - first[0], end[1] - first[1]}});
        isOpen = false;
    };
    const auto look = [&](std::size_t side, std::ptrdiff_t until) {
        for (; next[side] < until; ++next[side]) {
            if (!isMarked(m_lines[side][static_cast<std::size_t>(next[side])]))
                continue;
            if (!isOpen) {
                isOpen = true;
                first = next;
                end = next;
            }
            // The other text has none of it so far, or its lines go before this one's.
            if (end[side] <= first[side])
                first[side] = next[side];
            end[side] = next[side] + 1;
        }
    };
    for (const std::array<std::ptrdiff_t, 2> &level : levels()) {
        look(0, level[0]);
        look(1, level[1]);
        if (m_lines[0][static_cast<std::size_t>(level[0])].kind == LineKind::Equal)
            close();
    }
    look(0, static_cast<std::ptrdiff_t>(m_lines[0].size()));
    look(1, static_cast<std::ptrdiff_t>(m_lines[1].size()));
    close();
}

void Comparison::setOutdated()
{
    if (m_isOutdated)
        return;
    m_isOutdated = true;
    emit outdated();
}

void Comparison::setBehind(bool isBehind)
{
    m_isBehind = isBehind;
    if (isBehind)
        setOutdated();
}

void Comparison::follow(int side, bool isInserted, std::ptrdiff_t position, std::ptrdiff_t linesAdded)
{
    if (m_lines[0].empty())
        return;  // not compared yet
    setOutdated();
    if (linesAdded == 0)
        return;
    const auto own = static_cast<std::size_t>(side);
    ScintillaEditBase *text = m_areas[own];
    LineMoves &moves = m_moves[own];
    if (moves.isEmpty())
        moves.start(static_cast<std::ptrdiff_t>(m_lines[own].size()));
    const auto line = static_cast<std::ptrdiff_t>(text->send(SCI_LINEFROMPOSITION, static_cast<uptr_t>(position)));
    const bool isAtStart = text->send(SCI_POSITIONFROMLINE, static_cast<uptr_t>(line)) == position;
    const std::ptrdiff_t from = isAtStart ? line : line + 1;
    const std::ptrdiff_t count = std::abs(linesAdded);
    LineRange &range = m_ranges[own];
    if (isInserted) {
        moves.insert(from, count);
        const auto all = static_cast<std::ptrdiff_t>(text->send(SCI_GETLINECOUNT));
        if (const std::optional<LineRange> &before = m_rangesBefore[own]; before && line + count == all - 1) {
            range.first = std::min(before->first, all);
            range.count = std::min(before->count, all - range.first);
        } else if (from < range.first || (from == range.first && !isAtStart)) {
            range.first += count;
        } else if (from == range.first || from < range.first + range.count) {
            range.count += count;  // also at the start of the first line, or in place of all of them
        }
    } else {
        const std::ptrdiff_t end = std::min(from + count, moves.count());
        moves.remove(from, end);
        m_rangesBefore[own] = text->send(SCI_GETLENGTH) == 0 ? std::optional(range) : std::nullopt;
        const std::ptrdiff_t rangeEnd = range.first + range.count;
        const auto moved = [&](std::ptrdiff_t place) { return place >= end ? place - count : std::min(place, from); };
        range.first = moved(range.first);
        range.count = moved(rangeEnd) - range.first;
    }
    // One change shows at once; those that come right behind it are worked in together, or every one of them would go through all lines.
    const bool isAlone = !m_settling.isActive();
    m_settling.start();
    if (!isAlone) {
        m_hasMore = true;
        return;
    }
    settle();
    emit changed();
}

const std::vector<ComparedLine> &Comparison::lines(int side) const
{
    settle();
    return m_lines.at(static_cast<std::size_t>(side));
}

const std::vector<Comparison::Difference> &Comparison::differences() const
{
    settle();
    return m_differences;
}

const Comparison::Counts &Comparison::counts() const
{
    settle();
    return m_counts;
}

void Comparison::settle() const
{
    if (m_moves[0].isEmpty() && m_moves[1].isEmpty())
        return;
    settle(0);
    settle(1);
    findDifferences();
}

void Comparison::settle(std::size_t side) const
{
    LineMoves &moves = m_moves[side];
    ScintillaEditBase *text = m_areas[side];
    if (moves.isEmpty() || text == nullptr) {
        moves.clear();
        return;
    }
    ComparedLine unknown;
    unknown.kind = LineKind::Ignored;  // nobody compared it
    std::vector<ComparedLine> &before = m_lines[side];
    std::vector<ComparedLine> now;
    now.reserve(static_cast<std::size_t>(moves.count()));
    std::vector<std::ptrdiff_t> places(before.size(), -1);  // of the lines from before
    std::vector<bool> isTouched;
    for (const LineMoves::Run &run : moves.runs()) {
        for (std::ptrdiff_t line = 0; line < run.count; ++line) {
            const bool isKnown = run.first >= 0;
            if (isKnown) {
                places[static_cast<std::size_t>(run.first + line)] = static_cast<std::ptrdiff_t>(now.size());
                now.push_back(std::move(before[static_cast<std::size_t>(run.first + line)]));
            } else {
                now.push_back(unknown);
            }
            isTouched.push_back(!isKnown || line == 0 || line == run.count - 1);
        }
    }
    for (ComparedLine &other : m_lines[1 - side]) {
        if (other.partner >= 0)
            other.partner = other.partner < static_cast<int>(places.size()) ? static_cast<int>(places[static_cast<std::size_t>(other.partner)]) : -1;
    }
    now.resize(static_cast<std::size_t>(text->send(SCI_GETLINECOUNT)), unknown);
    before = std::move(now);
    moves.clear();
    // Scintilla leaves the marks of lines that went on the line that is there now.
    for (std::size_t line = 0; line < std::min(before.size(), isTouched.size()); ++line) {
        if (!isTouched[line])
            continue;
        compare_look::clearMark(text, static_cast<std::ptrdiff_t>(line));
        mark(static_cast<int>(side), static_cast<std::ptrdiff_t>(line));
    }
}

} // namespace chrono_text
