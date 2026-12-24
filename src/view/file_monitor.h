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

#include <QByteArray>
#include <QObject>
#include <QString>
#include <QTimer>

// --- Version ------------------------------------------------------------
// file_monitor.h 1.2.172

// --- Version history ----------------------------------------------------
// v1.2.172: Asks FileIdentity which file it is
// v0.2.81: Initial release

namespace chrono_text {

class Document;

// View › Monitoring: the tab follows its file. What is added on disk comes at the end of the text at once; only that is read.
// A file that became shorter, or that is another file now, is read from its start. The file itself is never changed.
class FileMonitor : public QObject
{
    Q_OBJECT

public:
    explicit FileMonitor(Document *document);  // its child

    // False when the file can't be read.
    bool start();
    void stop();

signals:
    // The file is gone.
    void lost();

private:
    void look();
    void readOn(qint64 size);
    void restart();
    qsizetype wholePart(const QByteArray &bytes, bool isEnd) const;
    bool isHere(qint64 &size, bool &isOther);
    bool continues(const QByteArray &bytes) const;

    Document *m_document;
    QString m_path;
    QTimer m_timer;
    qint64 m_offset = 0;  // up to where the file was read
    QByteArray m_rest;    // read, but not a whole character or line yet
    quint64 m_file = 0;
    quint64 m_disk = 0;
    int m_missed = 0;
};

} // namespace chrono_text
