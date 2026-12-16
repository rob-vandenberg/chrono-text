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

#include "search/file_walk.h"

#include <QMutex>
#include <QObject>
#include <QString>

#include <atomic>
#include <memory>

class QThread;

// --- Version ------------------------------------------------------------
// files_run.h 0.2.74

// --- Version history ----------------------------------------------------
// v0.2.74: Initial release

namespace chrono_text {

// Goes through the files of a folder, one after the other, in a thread: the window never waits for it. What is done with each file
// is its Job's.
class FilesRun : public QObject
{
    Q_OBJECT

public:
    struct Progress {
        QString folder;
        QString file;    // empty while the files are still being looked for
        qint64 hits = 0;
        int done = 0;
        int files = 0;   // 0: not known yet
    };

    ~FilesRun() override;

    bool isRunning() const { return m_job != nullptr; }
    Progress progress() const;
    // It ends soon, between two files; what was done stays.
    void cancel();

protected:
    // It works in the thread, and belongs to the program again when it is ready.
    struct Job {
        FilesIn where;
        std::atomic_bool isUnwanted = false;
        bool isFull = false;  // no more files are wanted
        int skipped = 0;      // files and folders
        qint64 hits = 0;

        virtual ~Job() = default;
        virtual void workOn(const QString &path) = 0;
        bool isStopped() const { return isFull || isUnwanted; }
    };

    explicit FilesRun(QObject *parent);
    void begin(std::unique_ptr<Job> job);
    virtual void finish(Job &job) = 0;

private:
    void run(Job &job);
    void take();
    void showPlace(const QString &folder, const QString &file);

    std::unique_ptr<Job> m_job;
    std::unique_ptr<QThread> m_thread;
    mutable QMutex m_guard;  // of the progress
    Progress m_progress;
};

} // namespace chrono_text
