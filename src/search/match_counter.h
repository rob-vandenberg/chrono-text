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

#include "search/text_search.h"

#include <QObject>
#include <QPointer>
#include <QTimer>

#include <memory>

// --- Version ------------------------------------------------------------
// match_counter.h 0.2.73

// --- Version history ----------------------------------------------------
// v0.2.73: The end of a count with a regular expression is never missed
// v0.1.50: Regular expressions, in a thread of their own
// v0.1.45: Initial release

namespace chrono_text {

// Counts the matches in a text area in short pieces, so that typing and scrolling go on meanwhile.
class MatchCounter : public QObject
{
    Q_OBJECT

public:
    explicit MatchCounter(QObject *parent = nullptr);
    ~MatchCounter() override;

    // Starts anew. A short count is finished before this returns.
    void start(ScintillaEditBase *area, const text_search::Query &query, std::vector<text_search::Range> ranges);
    // Stops without an answer; nothing happens when it isn't counting.
    void stop();
    bool isCounting() const { return m_isCounting; }

signals:
    void finished(qint64 matches);
    // The regular expression takes too long: there is no answer.
    void gaveUp();
    // The text changed, or its tab was closed, before the count was finished.
    void interrupted();

private:
    struct Job;

    void interrupt();
    void startJob();
    void finishJob();
    void countFor(int milliseconds);
    void countPiece();

    QPointer<ScintillaEditBase> m_area;
    text_search::Query m_query;
    std::vector<text_search::Range> m_ranges;
    std::size_t m_range = 0;              // the one being counted
    text_search::Position m_position = 0;  // up to where
    qint64 m_matches = 0;
    bool m_isCounting = false;
    QTimer m_next;
    // A regular expression can't stop and go on: it counts in a copy of the text, beside the program.
    int m_jobNumber = 0;  // of the last one
    std::unique_ptr<Job> m_job;
};

} // namespace chrono_text
