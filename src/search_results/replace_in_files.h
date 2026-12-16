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
#include "documents/old_version.h"
#include "search/search_options.h"
#include "search/text_search.h"
#include "search_results/files_run.h"

#include <QPointer>

#include <vector>

// --- Version ------------------------------------------------------------
// replace_in_files.h 0.2.92

// --- Version history ----------------------------------------------------
// v0.2.92: Keeps the old version of a file
// v0.2.74: Initial release

namespace chrono_text {

class Document;
class DocumentTabs;

// Replaces in the files of a folder, in a thread. A file that is open in a tab is left to who started it: there the text of the
// tab is replaced, and not the file.
class ReplaceInFiles : public FilesRun
{
    Q_OBJECT

public:
    struct Wanted {
        SearchOptions options;
        text_search::Query query;
        FilesIn where;
        DecodeRules rules;
        OldVersionRules oldVersion;
    };
    enum class Problem { ReadOnly, Encoding, Bytes, TooLarge, TooLong, Changed, DiskFull, Failed, OldVersion };
    struct NotReplaced {
        QString path;
        Problem problem = Problem::Failed;
        QString encoding;  // of OldVersion: the folder
    };
    struct InTab {
        QString path;
        QPointer<Document> document;  // null: closed meanwhile
    };
    struct Summary {
        Wanted wanted;
        qint64 replaced = 0;
        int files = 0;    // that were written
        int skipped = 0;  // no text, or not readable
        bool isStopped = false;
        std::vector<NotReplaced> notReplaced;
        std::vector<InTab> inTabs;  // not replaced yet
    };

    ReplaceInFiles(DocumentTabs *tabs, QObject *parent);

    void start(const Wanted &wanted);

signals:
    void finished(const chrono_text::ReplaceInFiles::Summary &summary);

private:
    struct ReplaceJob;

    void finish(Job &job) override;

    DocumentTabs *m_tabs;
};

} // namespace chrono_text
