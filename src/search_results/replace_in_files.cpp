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

#include "search_results/replace_in_files.h"

#include "documents/document.h"
#include "documents/document_file.h"
#include "documents/document_tabs.h"
#include "documents/text_file.h"
#include "search_results/replace_in_text.h"
#include "search_results/text_in_memory.h"

#include <ScintillaEditBase.h>

#include <QFileInfo>
#include <QHash>
#include <QSet>

// --- Version ------------------------------------------------------------
// replace_in_files.cpp 0.2.92

// --- Version history ----------------------------------------------------
// v0.2.92: Keeps the old version of a file
// v0.2.74: Initial release

namespace chrono_text {

struct ReplaceInFiles::ReplaceJob : Job {
    Summary summary;
    QByteArray wordCharacters;
    QSet<QString> open;  // the files in the tabs, by their real path
    QSet<QString> seen;  // a file that links lead to is replaced once

    void workOn(const QString &path) override;
    void fail(const QString &path, Problem problem, const QString &encoding = {}) { summary.notReplaced.push_back({path, problem, encoding}); }
};

void ReplaceInFiles::ReplaceJob::workOn(const QString &path)
{
    // The file itself: what is a link stays one.
    const QString realPath = QFileInfo(path).canonicalFilePath();
    if (realPath.isEmpty() || seen.contains(realPath))
        return;
    seen.insert(realPath);
    if (open.contains(realPath)) {
        summary.inTabs.push_back({realPath, nullptr});
        return;
    }
    const TextFile file = readTextFile(realPath, summary.wanted.rules, isUnwanted);
    if (file.state == TextFile::State::Skipped)
        ++skipped;
    if (file.state != TextFile::State::Text)
        return;
    const ReplacedText text = replaceInText(file, summary.wanted.options, summary.wanted.query, wordCharacters, isUnwanted);
    switch (text.problem) {
    case ReplacedText::Problem::None:
        break;
    case ReplacedText::Problem::Encoding:
        fail(realPath, Problem::Encoding, file.content.encoding);
        return;
    case ReplacedText::Problem::Bytes:
        fail(realPath, Problem::Bytes, file.content.encoding);
        return;
    case ReplacedText::Problem::TooLarge:
        fail(realPath, Problem::TooLarge);
        return;
    case ReplacedText::Problem::TooLong:
        fail(realPath, Problem::TooLong);
        return;
    case ReplacedText::Problem::Unwanted:
        return;
    }
    if (text.replaced == 0)
        return;
    if (text.bytes != file.bytes) {
        if (const QString folder = keepOldVersion(realPath, summary.wanted.oldVersion, QDateTime::currentDateTime()); !folder.isEmpty()) {
            fail(realPath, Problem::OldVersion, folder);
            return;
        }
    }
    // A text that is put in the place of itself changes nothing.
    const ReplaceResult result = text.bytes == file.bytes ? ReplaceResult::Written : replaceWholeFile(realPath, text.bytes, file, isUnwanted);
    switch (result) {
    case ReplaceResult::Written:
        ++summary.files;
        hits += text.replaced;
        return;
    case ReplaceResult::ReadOnly:
        fail(realPath, Problem::ReadOnly);
        return;
    case ReplaceResult::Changed:
        fail(realPath, Problem::Changed);
        return;
    case ReplaceResult::DiskFull:
        fail(realPath, Problem::DiskFull);
        return;
    case ReplaceResult::Failed:
        fail(realPath, Problem::Failed);
        return;
    case ReplaceResult::Unwanted:
        return;
    }
}

ReplaceInFiles::ReplaceInFiles(DocumentTabs *tabs, QObject *parent)
    : FilesRun(parent)
    , m_tabs(tabs)
{
}

void ReplaceInFiles::start(const Wanted &wanted)
{
    auto job = std::make_unique<ReplaceJob>();
    job->where = wanted.where;
    job->summary.wanted = wanted;
    job->wordCharacters = wordCharactersOf(m_tabs->current()->textArea());
    for (const Document *document : m_tabs->documents()) {
        if (!document->path().isEmpty())
            job->open.insert(QFileInfo(document->path()).canonicalFilePath());
    }
    // The first one fills the tables that all share, which a thread may not do.
    const TextInMemory first{QByteArray(), QByteArray()};
    begin(std::move(job));
}

void ReplaceInFiles::finish(Job &ended)
{
    auto &job = static_cast<ReplaceJob &>(ended);
    QHash<QString, Document *> tabs;
    for (Document *document : m_tabs->documents()) {
        if (!document->path().isEmpty())
            tabs.insert(QFileInfo(document->path()).canonicalFilePath(), document);
    }
    for (InTab &each : job.summary.inTabs)
        each.document = tabs.value(each.path);
    job.summary.replaced = job.hits;
    job.summary.skipped = job.skipped;
    job.summary.isStopped = job.isStopped();
    emit finished(job.summary);
}

} // namespace chrono_text
