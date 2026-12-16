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

#include "search_results/result_list.h"

#include <QElapsedTimer>
#include <QObject>
#include <QPointer>

#include <memory>
#include <vector>

// --- Version ------------------------------------------------------------
// find_all.h 0.2.73

// --- Version history ----------------------------------------------------
// v0.2.73: Find in Files
// v0.2.72: Initial release

namespace chrono_text {

class Document;
class ResultsPanel;

// Finds every match in one or more tabs and puts them in the panel. It searches in a copy of each text, one after the other,
// beside the program, so that the window never waits.
class FindAll : public QObject
{
    Q_OBJECT

public:
    FindAll(ResultsPanel *panel, QObject *parent);
    ~FindAll() override;

    // Starts anew. `ranges`: only these parts of the one document; empty: everything. A short search is ready before this returns.
    void start(const SearchOptions &options, const text_search::Query &query, const std::vector<Document *> &documents,
               const std::vector<text_search::Range> &ranges);
    // Stops, without results.
    void stop();
    bool isSearching() const { return m_isSearching; }

signals:
    // The results are in the list. `tookTooLong`: a regular expression did, and the search was stopped there.
    void finished(int hits, int files, int searched, bool tookTooLong);

private:
    struct Job;

    void goOn();
    void take();
    void finish();

    ResultsPanel *m_panel;
    text_search::Query m_query;
    std::vector<text_search::Range> m_ranges;
    std::vector<QPointer<Document>> m_waiting;
    std::size_t m_next = 0;
    ResultManner m_manner;
    FoundResults m_results;
    int m_hits = 0;
    qsizetype m_text = 0;
    bool m_tookTooLong = false;
    bool m_isSearching = false;
    QElapsedTimer m_clock;
    std::unique_ptr<Job> m_job;
    int m_jobNumber = 0;  // of the last one
};

} // namespace chrono_text
