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

#include "documents/encoding_detection.h"
#include "search/file_walk.h"
#include "search/search_options.h"
#include "search/text_search.h"

#include <QObject>
#include <QString>

#include <memory>

// --- Version ------------------------------------------------------------
// find_in_files.h 0.2.73

// --- Version history ----------------------------------------------------
// v0.2.73: Initial release

namespace chrono_text {

class DocumentTabs;
class ResultsPanel;

// Searches the files of a folder in a thread and puts the results in the panel. What a file holds on disk is searched, and of
// a tab with unsaved changes its text.
class FindInFiles : public QObject
{
    Q_OBJECT

public:
    struct Wanted {
        SearchOptions options;
        text_search::Query query;
        FilesIn where;
        bool searchesSavedFiles = false;  // never the text of a tab
        DecodeRules rules;
    };
    struct Progress {
        QString folder;
        QString file;    // empty while the files are still being looked for
        int hits = 0;
        int done = 0;
        int files = 0;   // 0: not known yet
    };
    struct Summary {
        int hits = 0;
        int files = 0;     // with hits
        int searched = 0;
        int skipped = 0;
        bool isStopped = false;
        bool tookTooLong = false;  // a regular expression did, in some file, which then counts as skipped
    };

    FindInFiles(ResultsPanel *panel, DocumentTabs *tabs, QObject *parent);
    ~FindInFiles() override;

    void start(const Wanted &wanted);
    bool isSearching() const { return m_job != nullptr; }
    Progress progress() const;
    // It ends soon; what was found stays.
    void cancel();

signals:
    void finished(const chrono_text::FindInFiles::Summary &summary);

private:
    struct Job;

    void finish();

    ResultsPanel *m_panel;
    DocumentTabs *m_tabs;
    std::unique_ptr<Job> m_job;
};

} // namespace chrono_text
