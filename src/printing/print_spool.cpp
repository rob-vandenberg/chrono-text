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

#include "printing/print_spool.h"

#include <QDir>
#include <QFile>
#include <QPaintEngine>
#include <QPainter>
#include <QPrinter>
#ifdef Q_OS_WIN
#include <windows.h>
#include <winspool.h>

#include <private/qprintengine_win_p.h>
#endif

// --- Version ------------------------------------------------------------
// print_spool.cpp 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: A cancelled print on Windows; a file name that is not given is a cancel
// v0.2.91: Initial release

namespace chrono_text {

namespace {

// The files in the folder for temporary files that this program has open.
QStringList openFiles()
{
    QStringList files;
    const QFileInfoList all = QDir(QStringLiteral("/proc/self/fd")).entryInfoList(QDir::Files | QDir::System | QDir::NoDotAndDotDot);
    for (const QFileInfo &each : all) {
        if (const QString file = each.symLinkTarget(); file.startsWith(QDir::tempPath() + QLatin1Char('/')))
            files << file;
    }
    return files;
}

} // namespace

bool PrintSpool::begin(QPainter &painter, QPrinter &printer)
{
    m_files = openFiles();
#ifdef Q_OS_WIN
    SetLastError(ERROR_SUCCESS);
    if (!painter.begin(&printer)) {
        m_isCancelled = GetLastError() == ERROR_CANCELLED;
        return false;
    }
#else
    if (!painter.begin(&printer))
        return false;
#endif
    QStringList now = openFiles();
    for (const QString &before : m_files)
        now.removeOne(before);
    m_files = now;
    return true;
}

void PrintSpool::breakOff(const QPrinter &printer) const
{
    if (printer.outputFormat() != QPrinter::NativeFormat)
        return;  // a file, which is removed by who asked for it
#ifdef Q_OS_WIN
    // The system keeps the pages, and drops them here.
    if (const auto *engine = dynamic_cast<const QWin32PrintEngine *>(printer.paintEngine()); engine != nullptr)
        AbortDoc(engine->getDC());
#else
    // An engine that isn't active is not ended by the painter, and only its end sends the pages.
    printer.paintEngine()->setActive(false);
#endif
    for (const QString &file : m_files) {
        QFile::resize(file, 0);
        QFile::remove(file);
    }
}

} // namespace chrono_text
