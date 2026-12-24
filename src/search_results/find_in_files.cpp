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

#include "search_results/find_in_files.h"

#include "documents/document.h"
#include "documents/document_tabs.h"
#include "documents/text_file.h"
#include "files_on_disk/shown_path.h"
#include "search_results/results_panel.h"

#include <QFileInfo>
#include <QHash>


// --- Version ------------------------------------------------------------
// find_in_files.cpp 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: Paths are shown as Windows writes them
// v0.2.74: Replace in Files
// v0.2.73: Initial release

namespace chrono_text {

struct FindInFiles::SearchJob : Job {
    struct OpenText {
        std::shared_ptr<FoundFile> file;  // it follows its tab from the copy on
        QByteArray text;
        QByteArray wordCharacters;
    };
    struct Found {
        QString path;
        QString realPath;
        std::shared_ptr<FoundFile> file;  // of a tab that was searched; else null
        FoundText text;
    };

    Wanted wanted;
    ResultManner manner;
    QByteArray wordCharacters;
    QHash<QString, OpenText> open;  // the unsaved tabs, by their real path
    bool tookTooLong = false;
    int searched = 0;
    int files = 0;  // with hits
    std::vector<Found> found;

    void workOn(const QString &path) override;
};

void FindInFiles::SearchJob::workOn(const QString &path)
{
    Found here{.path = path, .realPath = {}, .file = nullptr, .text = {}};
    QByteArray text;
    QByteArray characters = wordCharacters;
    if (!open.isEmpty())
        here.realPath = QFileInfo(path).canonicalFilePath();
    if (const auto tab = open.constFind(here.realPath); tab != open.constEnd()) {
        here.file = tab->file;
        text = tab->text;
        characters = tab->wordCharacters;
    } else {
        TextFile file = readTextFile(path, wanted.rules, isUnwanted);
        if (file.state == TextFile::State::Skipped)
            ++skipped;
        if (file.state != TextFile::State::Text)
            return;
        text = std::move(file.content.text);
    }
    const qsizetype length = text.size();
    TextInMemory inMemory(std::move(text), characters);
    here.text = findIn(inMemory, wanted.query, {{0, length}}, manner, &isUnwanted);
    if (here.text.tookTooLong) {
        tookTooLong = true;
        ++skipped;
    } else {
        ++searched;
        isFull = here.text.isStopped;  // the list is full
    }
    if (here.text.rows.empty())
        return;
    ++files;
    hits += here.text.hits();
    manner.mostHits -= here.text.hits();
    manner.mostText -= here.text.text.size();
    if (here.realPath.isEmpty())
        here.realPath = QFileInfo(path).canonicalFilePath();
    found.push_back(std::move(here));
}

FindInFiles::FindInFiles(ResultsPanel *panel, DocumentTabs *tabs, QObject *parent)
    : FilesRun(parent)
    , m_panel(panel)
    , m_tabs(tabs)
{
}

void FindInFiles::start(const Wanted &wanted)
{
    auto job = std::make_unique<SearchJob>();
    job->where = wanted.where;
    job->wanted = wanted;
    job->manner = m_panel->manner();
    job->wordCharacters = wordCharactersOf(m_tabs->current()->textArea());
    for (Document *document : m_tabs->documents()) {
        if (wanted.searchesSavedFiles || document->path().isEmpty() || !document->isUnsaved() || document->isUnreachable())
            continue;
        const QString realPath = QFileInfo(document->path()).canonicalFilePath();
        if (realPath.isEmpty())
            continue;  // its file is gone
        const text_search::TextPart text = text_search::textIn(document->textArea());
        SearchJob::OpenText open{std::make_shared<FoundFile>(shownPath(document->path()), document->path()), QByteArray(text.bytes, text.length), wordCharactersOf(document->textArea())};
        open.file->follow(document, true);
        job->open.insert(realPath, open);
    }
    // The first one fills the tables that all share, which a thread may not do.
    const TextInMemory first{QByteArray(), QByteArray()};
    begin(std::move(job));
}

void FindInFiles::finish(Job &ended)
{
    auto &job = static_cast<SearchJob &>(ended);
    QHash<QString, Document *> tabs;
    for (Document *document : m_tabs->documents()) {
        if (!document->path().isEmpty())
            tabs.insert(QFileInfo(document->path()).canonicalFilePath(), document);
    }
    FoundResults results;
    results.text = job.wanted.options.text;
    results.manner = ResultList::mannerOf(job.wanted.options);
    results.searched = job.searched;
    results.skipped = job.skipped;
    results.isStopped = job.isStopped();
    results.files.reserve(job.found.size());
    for (SearchJob::Found &each : job.found) {
        if (each.file == nullptr) {
            each.file = std::make_shared<FoundFile>(shownPath(each.path), each.path);
            if (Document *document = tabs.value(each.realPath); document != nullptr)
                each.file->follow(document, false);
        }
        each.file->setPlaces(std::move(each.text.places));
        each.file->shownAt = each.text.shownAt;
        results.files.push_back({each.file, std::move(each.text)});
    }
    m_panel->add(results);
    emit finished({.hits = static_cast<int>(job.hits),
                   .files = job.files,
                   .searched = job.searched,
                   .skipped = job.skipped,
                   .isStopped = job.isStopped(),
                   .tookTooLong = job.tookTooLong});
}

} // namespace chrono_text
