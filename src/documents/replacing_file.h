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

#include <QFile>
#include <QString>
#ifndef Q_OS_WIN
#include <QSaveFile>
#endif

// --- Version ------------------------------------------------------------
// replacing_file.h 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: Initial release

namespace chrono_text {

#ifdef Q_OS_WIN

// A file that is written beside the one at `path` and takes its place in one step when everything is written, as QSaveFile. On Windows
// the system itself does that step, so that the file keeps its date of creation, its access rights, its attributes such as "hidden" and
// its other streams. Where that isn't possible (another program has the file open, or the user may change its text but not its rights),
// the new text is written into the old file, which keeps everything too.
class ReplacingFile : public QFile
{
    Q_OBJECT

public:
    explicit ReplacingFile(const QString &path);
    ~ReplacingFile() override;
    ReplacingFile(const ReplacingFile &) = delete;
    ReplacingFile &operator=(const ReplacingFile &) = delete;
    ReplacingFile(ReplacingFile &&) = delete;
    ReplacingFile &operator=(ReplacingFile &&) = delete;

    // Whether a folder that takes no new file still lets the text be written into the old file.
    void setDirectWriteFallback(bool isAllowed) { m_mayWriteDirectly = isAllowed; }
    bool open(OpenMode mode) override;
    void cancelWriting();
    bool commit();

private:
    bool openAt(const QString &path, bool isNew);
    bool writeIntoOld();
    void removeNew();

    QString m_path;  // of the file itself, also when a link was asked
    QString m_new;   // beside it; empty: none
    bool m_mayWriteDirectly = false;
    bool m_isCancelled = false;
};

#else

using ReplacingFile = QSaveFile;

#endif

} // namespace chrono_text
