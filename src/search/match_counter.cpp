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

#include "search/match_counter.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QElapsedTimer>

#include <algorithm>

// --- Version ------------------------------------------------------------
// match_counter.cpp 0.1.45

// --- Version history ----------------------------------------------------
// v0.1.45: Initial release

namespace chrono_text {

namespace {

constexpr int firstTurn = 50;                        // milliseconds: too short to notice
constexpr int nextTurns = 10;                        // between two keys
constexpr text_search::Position pieceSize = 1 << 16;  // bytes searched before the clock is read

} // namespace

MatchCounter::MatchCounter(QObject *parent)
    : QObject(parent)
{
    m_next.setSingleShot(true);
    connect(&m_next, &QTimer::timeout, this, [this] { countFor(nextTurns); });
}

void MatchCounter::start(ScintillaEditBase *area, const text_search::Query &query, std::vector<text_search::Range> ranges)
{
    stop();
    m_area = area;
    m_query = query;
    m_ranges = std::move(ranges);
    m_range = 0;
    m_position = m_ranges.empty() ? 0 : m_ranges.front().start;
    m_matches = 0;
    m_isCounting = true;
    connect(area, &ScintillaEditBase::modified, this, [this](Scintilla::ModificationFlags type) {
        if (Scintilla::FlagSet(type, Scintilla::ModificationFlags::InsertText | Scintilla::ModificationFlags::DeleteText))
            interrupt();
    });
    connect(area, &QObject::destroyed, this, &MatchCounter::interrupt);
    countFor(firstTurn);
}

void MatchCounter::stop()
{
    m_next.stop();
    if (m_area != nullptr)
        disconnect(m_area, nullptr, this, nullptr);
    m_area = nullptr;
    m_isCounting = false;
}

void MatchCounter::interrupt()
{
    stop();
    emit interrupted();
}

void MatchCounter::countFor(int milliseconds)
{
    QElapsedTimer clock;
    clock.start();
    while (m_range < m_ranges.size()) {
        if (clock.hasExpired(milliseconds)) {
            m_next.start(0);
            return;
        }
        countPiece();
    }
    const qint64 matches = m_matches;
    stop();
    emit finished(matches);
}

void MatchCounter::countPiece()
{
    const text_search::Range &range = m_ranges[m_range];
    const text_search::Position pieceEnd = std::min(m_position + pieceSize, range.end);
    // A match belongs to the piece it starts in, and may go on behind it.
    const text_search::Position searchEnd = std::min(pieceEnd + m_query.longestMatch(), range.end);
    while (m_position < pieceEnd) {
        const auto match = text_search::find(m_area, m_query, m_position, searchEnd);
        if (!match || match->start >= pieceEnd) {
            m_position = pieceEnd;
            break;
        }
        ++m_matches;
        m_position = match->end;
    }
    if (m_position >= range.end && ++m_range < m_ranges.size())
        m_position = m_ranges[m_range].start;
}

} // namespace chrono_text
