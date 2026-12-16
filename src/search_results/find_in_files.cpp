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
#include "search_results/results_panel.h"

#include <QFileInfo>
#include <QHash>
#include <QMutex>
#include <QThread>

#include <algorithm>
#include <atomic>
#include <new>

// --- Version ------------------------------------------------------------
// find_in_files.cpp 0.2.73

// --- Version history ----------------------------------------------------
// v0.2.73: Initial release

namespace chrono_text {

struct FindInFiles::Job {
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
    std::atomic_bool isUnwanted = false;

    std::vector<Found> found;
    Summary summary;

    mutable QMutex guard;  // of the progress
    Progress progress;
    std::unique_ptr<QThread> thread;

    ~Job()
    {
        isUnwanted = true;
        if (thread != nullptr)
            thread->wait();
    }
    void run();
    void search(const QString &path);
    void showPlace(const QString &folder, const QString &file)
    {
        const QMutexLocker lock(&guard);
        progress.folder = folder;
        progress.file = file;
    }
};

void FindInFiles::Job::run()
{
    const WalkedFiles walked = walkFiles(wanted.where, isUnwanted, [this](const QString &folder) { showPlace(folder, {}); });
    summary.skipped = walked.skipped;
    {
        const QMutexLocker lock(&guard);
        progress.files = static_cast<int>(walked.files.size());
    }
    for (const QString &path : walked.files) {
        if (isUnwanted || summary.isStopped)
            break;
        const qsizetype slash = path.lastIndexOf(u'/');
        showPlace(path.left(std::max<qsizetype>(slash, 1)), path.mid(slash + 1));
        try {
            search(path);
        } catch (const std::bad_alloc &) {
            ++summary.skipped;  // too large for this computer
        }
        const QMutexLocker lock(&guard);
        progress.hits = summary.hits;
        ++progress.done;
    }
    summary.isStopped = summary.isStopped || isUnwanted;
}

void FindInFiles::Job::search(const QString &path)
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
            ++summary.skipped;
        if (file.state != TextFile::State::Text)
            return;
        text = std::move(file.content.text);
    }
    const qsizetype length = text.size();
    TextInMemory searched(std::move(text), characters);
    here.text = findIn(searched, wanted.query, {{0, length}}, manner, &isUnwanted);
    if (here.text.tookTooLong) {
        summary.tookTooLong = true;
        ++summary.skipped;
    } else {
        ++summary.searched;
        summary.isStopped = here.text.isStopped;  // the list is full
    }
    if (here.text.rows.empty())
        return;
    ++summary.files;
    summary.hits += here.text.hits();
    manner.mostHits -= here.text.hits();
    manner.mostText -= here.text.text.size();
    if (here.realPath.isEmpty())
        here.realPath = QFileInfo(path).canonicalFilePath();
    found.push_back(std::move(here));
}

FindInFiles::FindInFiles(ResultsPanel *panel, DocumentTabs *tabs, QObject *parent)
    : QObject(parent)
    , m_panel(panel)
    , m_tabs(tabs)
{
}

FindInFiles::~FindInFiles() = default;

void FindInFiles::start(const Wanted &wanted)
{
    m_job = std::make_unique<Job>();
    m_job->wanted = wanted;
    m_job->manner = m_panel->manner();
    m_job->progress.folder = wanted.where.folder;
    m_job->wordCharacters = wordCharactersOf(m_tabs->current()->textArea());
    for (Document *document : m_tabs->documents()) {
        if (wanted.searchesSavedFiles || document->path().isEmpty() || !document->isUnsaved() || document->isUnreachable())
            continue;
        const QString realPath = QFileInfo(document->path()).canonicalFilePath();
        if (realPath.isEmpty())
            continue;  // its file is gone
        const text_search::TextPart text = text_search::textIn(document->textArea());
        Job::OpenText open{std::make_shared<FoundFile>(document->path(), document->path()), QByteArray(text.bytes, text.length), wordCharactersOf(document->textArea())};
        open.file->follow(document, true);
        m_job->open.insert(realPath, open);
    }
    // The first one fills the tables that all share, which a thread may not do.
    const TextInMemory first{QByteArray(), QByteArray()};
    // It tells itself that it is ready, as the last thing it does. finish() waits for the thread, which then has ended or does so at once.
    m_job->thread.reset(QThread::create([this, job = m_job.get()] {
        job->run();
        QMetaObject::invokeMethod(this, &FindInFiles::finish, Qt::QueuedConnection);
    }));
    m_job->thread->start(QThread::LowPriority);
}

FindInFiles::Progress FindInFiles::progress() const
{
    if (m_job == nullptr)
        return {};
    const QMutexLocker lock(&m_job->guard);
    return m_job->progress;
}

void FindInFiles::cancel()
{
    if (m_job != nullptr)
        m_job->isUnwanted = true;
}

void FindInFiles::finish()
{
    const std::unique_ptr<Job> job = std::move(m_job);
    job->thread->wait();
    QHash<QString, Document *> tabs;
    for (Document *document : m_tabs->documents()) {
        if (!document->path().isEmpty())
            tabs.insert(QFileInfo(document->path()).canonicalFilePath(), document);
    }
    FoundResults results;
    results.text = job->wanted.options.text;
    results.manner = ResultList::mannerOf(job->wanted.options);
    results.searched = job->summary.searched;
    results.skipped = job->summary.skipped;
    results.isStopped = job->summary.isStopped;
    results.files.reserve(job->found.size());
    for (Job::Found &each : job->found) {
        if (each.file == nullptr) {
            each.file = std::make_shared<FoundFile>(each.path, each.path);
            if (Document *document = tabs.value(each.realPath); document != nullptr)
                each.file->follow(document, false);
        }
        each.file->setPlaces(std::move(each.text.places));
        each.file->shownAt = each.text.shownAt;
        results.files.push_back({each.file, std::move(each.text)});
    }
    m_panel->add(results);
    emit finished(job->summary);
}

} // namespace chrono_text
