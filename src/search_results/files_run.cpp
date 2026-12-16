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

#include "search_results/files_run.h"

#include <QThread>

#include <algorithm>
#include <new>

// --- Version ------------------------------------------------------------
// files_run.cpp 0.2.74

// --- Version history ----------------------------------------------------
// v0.2.74: Initial release

namespace chrono_text {

FilesRun::FilesRun(QObject *parent)
    : QObject(parent)
{
}

FilesRun::~FilesRun()
{
    cancel();
    if (m_thread != nullptr)
        m_thread->wait();
}

void FilesRun::begin(std::unique_ptr<Job> job)
{
    m_job = std::move(job);
    m_progress = {};
    m_progress.folder = m_job->where.folder;
    // It tells itself that it is ready, as the last thing it does. take() waits for the thread, which then has ended or does so at once.
    m_thread.reset(QThread::create([this, job = m_job.get()] {
        run(*job);
        QMetaObject::invokeMethod(this, &FilesRun::take, Qt::QueuedConnection);
    }));
    m_thread->start(QThread::LowPriority);
}

void FilesRun::run(Job &job)
{
    const WalkedFiles walked = walkFiles(job.where, job.isUnwanted, [this](const QString &folder) { showPlace(folder, {}); });
    job.skipped = walked.skipped;
    {
        const QMutexLocker lock(&m_guard);
        m_progress.files = static_cast<int>(walked.files.size());
    }
    for (const QString &path : walked.files) {
        if (job.isStopped())
            break;
        const qsizetype slash = path.lastIndexOf(u'/');
        showPlace(path.left(std::max<qsizetype>(slash, 1)), path.mid(slash + 1));
        try {
            job.workOn(path);
        } catch (const std::bad_alloc &) {
            ++job.skipped;  // too large for this computer
        }
        const QMutexLocker lock(&m_guard);
        m_progress.hits = job.hits;
        ++m_progress.done;
    }
}

void FilesRun::take()
{
    m_thread->wait();
    m_thread.reset();
    const std::unique_ptr<Job> job = std::move(m_job);
    finish(*job);
}

void FilesRun::showPlace(const QString &folder, const QString &file)
{
    const QMutexLocker lock(&m_guard);
    m_progress.folder = folder;
    m_progress.file = file;
}

FilesRun::Progress FilesRun::progress() const
{
    const QMutexLocker lock(&m_guard);
    return m_progress;
}

void FilesRun::cancel()
{
    if (m_job != nullptr)
        m_job->isUnwanted = true;
}

} // namespace chrono_text
