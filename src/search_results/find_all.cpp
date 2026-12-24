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

#include "search_results/find_all.h"

#include "documents/document.h"
#include "files_on_disk/shown_path.h"
#include "search_results/results_panel.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QThread>

#include <algorithm>
#include <atomic>

// --- Version ------------------------------------------------------------
// find_all.cpp 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: Paths are shown as Windows writes them
// v0.2.73: Find in Files
// v0.2.72: Initial release

namespace chrono_text {

namespace {

constexpr int tooShortToNotice = 50;  // milliseconds

} // namespace

struct FindAll::Job {
    std::shared_ptr<FoundFile> file;
    std::unique_ptr<TextInMemory> text;
    text_search::Query query;
    std::vector<text_search::Range> ranges;
    ResultManner manner;
    FoundText found;
    std::atomic_bool isUnwanted = false;
    std::unique_ptr<QThread> thread;

    ~Job()
    {
        isUnwanted = true;  // it looks at this all the time, so that this takes no time
        thread->wait();
    }
    void search()
    {
        found = findIn(*text, query, ranges, manner, &isUnwanted);
        text.reset();
    }
};

FindAll::FindAll(ResultsPanel *panel, QObject *parent)
    : QObject(parent)
    , m_panel(panel)
{
}

FindAll::~FindAll() = default;

void FindAll::start(const SearchOptions &options, const text_search::Query &query, const std::vector<Document *> &documents,
                    const std::vector<text_search::Range> &ranges)
{
    stop();
    m_query = query;
    m_ranges = ranges;
    m_waiting.assign(documents.begin(), documents.end());
    m_next = 0;
    m_manner = m_panel->manner();
    m_results = {};
    m_results.text = options.text;
    m_results.manner = ResultList::mannerOf(options);
    m_hits = 0;
    m_text = 0;
    m_tookTooLong = false;
    m_isSearching = true;
    m_clock.start();
    goOn();
}

void FindAll::stop()
{
    m_job.reset();
    m_waiting.clear();
    m_isSearching = false;
}

void FindAll::goOn()
{
    while (m_next < m_waiting.size() && !m_results.isStopped) {
        const Document *document = m_waiting[m_next++];
        if (document == nullptr)
            continue;  // closed meanwhile
        ++m_results.searched;
        const text_search::TextPart text = text_search::textIn(document->textArea());
        m_job = std::make_unique<Job>();
        m_job->file = std::make_shared<FoundFile>(document->isNew() ? document->displayName() : shownPath(document->path()), document->path());
        m_job->file->follow(m_waiting[m_next - 1], true);
        m_job->text = std::make_unique<TextInMemory>(QByteArray(text.bytes, text.length), wordCharactersOf(document->textArea()));
        m_job->query = m_query;
        m_job->ranges = m_ranges.empty() ? std::vector<text_search::Range>{{0, text.length}} : m_ranges;
        m_job->manner = m_manner;
        m_job->manner.mostHits -= m_hits;
        m_job->manner.mostText -= m_text;
        m_job->thread.reset(QThread::create([this, job = m_job.get(), number = ++m_jobNumber] {
            job->search();
            QMetaObject::invokeMethod(this, [this, number] {
                if (m_job == nullptr || number != m_jobNumber)
                    return;  // it was taken at once, or stopped
                take();
                goOn();
            }, Qt::QueuedConnection);
        }));
        QThread *thread = m_job->thread.get();
        thread->start();
        const auto left = std::max<qint64>(tooShortToNotice - m_clock.elapsed(), 0);
        if (!thread->wait(static_cast<unsigned long>(left)))
            return;  // it tells itself when it is ready
        take();
    }
    finish();
}

void FindAll::take()
{
    const std::unique_ptr<Job> job = std::move(m_job);
    job->thread->wait();
    m_tookTooLong = m_tookTooLong || job->found.tookTooLong;
    m_results.isStopped = m_results.isStopped || job->found.isStopped;
    if (job->found.rows.empty())
        return;
    m_hits += job->found.hits();
    m_text += job->found.text.size();
    job->file->setPlaces(std::move(job->found.places));
    job->file->shownAt = job->found.shownAt;
    m_results.files.push_back({job->file, std::move(job->found)});
}

void FindAll::finish()
{
    m_isSearching = false;
    m_waiting.clear();
    const FoundResults results = std::move(m_results);
    m_results = {};
    m_panel->add(results);
    emit finished(m_hits, static_cast<int>(results.files.size()), results.searched, m_tookTooLong);
}

} // namespace chrono_text
